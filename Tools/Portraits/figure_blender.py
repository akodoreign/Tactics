"""Blender: thins out the parts made by figure.py, joins them and writes NAME.fig for the game, and a picture to look at.

    blender -b -P figure_blender.py -- FOLDER OUT.fig [PICTURE.png]
"""
import struct
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector

folder, out, *picture = sys.argv[sys.argv.index("--") + 1:]
folder = Path(folder)
MOST = {"skin": 2600, "hair": 5200, "body": 9000}           # triangles
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
made = []
for name, most in MOST.items():
    d = np.load(folder / f"{name}.npz")
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata((d["p"][:, [0, 2, 1]] * (1, -1, 1)).tolist(), [], d["f"].astype(int).tolist())
    corner = np.empty(len(mesh.loops), int)
    mesh.loops.foreach_get("vertex_index", corner)
    uv = d["uv"][corner].copy()
    uv[:, 1] = 1 - uv[:, 1]
    mesh.uv_layers.new().data.foreach_set("uv", uv.astype(np.float32).ravel())
    mesh.shade_smooth()
    o = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(o)
    if len(mesh.polygons) > most:
        o.modifiers.new("thin", "DECIMATE").ratio = most / len(mesh.polygons)
    made.append(o)
graph = bpy.context.evaluated_depsgraph_get()
P, N, U, F, count = [], [], [], [], 0
for o in made:
    mesh = o.evaluated_get(graph).to_mesh()
    mesh.calc_loop_triangles()
    corners = np.array([t.loops for t in mesh.loop_triangles], int)
    verts = np.empty(len(mesh.loops), int)
    mesh.loops.foreach_get("vertex_index", verts)
    co, no, uv = np.empty(len(mesh.vertices) * 3), np.empty(len(mesh.vertices) * 3), np.empty(len(mesh.loops) * 2)
    mesh.vertices.foreach_get("co", co)
    mesh.vertices.foreach_get("normal", no)
    mesh.uv_layers[0].data.foreach_get("uv", uv)
    co, no, uv = co.reshape(-1, 3), no.reshape(-1, 3), uv.reshape(-1, 2)
    # One point for each place and each place in the picture.
    keys, first, back = np.unique(np.column_stack((verts, np.round(uv * 4096).astype(int))), axis=0, return_index=True, return_inverse=True)
    P.append(co[keys[:, 0]])
    N.append(no[keys[:, 0]])
    U.append(uv[first] * (1, -1) + (0, 1))
    F.append(back.ravel()[corners] + count)
    count += len(keys)
P, N, U, F = (np.concatenate(v) for v in (P, N, U, F))
# Here +y is their left. In Unreal it is their right, which also turns the triangles round.
P, N = P * (1, -1, 1), N * (1, -1, 1)
with open(out, "wb") as file:
    file.write(struct.pack("<4sii", b"FIG1", len(P), len(F)))
    for data, kind in ((P, "<f4"), (N, "<f4"), (U, "<f4"), (F, "<i4")):
        file.write(np.ascontiguousarray(data).astype(kind).tobytes())
    file.write(np.load(folder / "hold.npy").astype("<f4").tobytes())        # the kind of blow, and where the hand is
print("FIGURE", Path(out).name, len(P), "points", len(F), "triangles, height", round(float(P[:, 2].max()), 1))

if picture:
    m = bpy.data.materials.new("sheet")
    m.use_nodes = True
    image = m.node_tree.nodes.new("ShaderNodeTexImage")
    image.image = bpy.data.images.load(str(folder / "sheet.png"))
    m.node_tree.links.new(image.outputs[0], m.node_tree.nodes["Principled BSDF"].inputs["Base Color"])
    m.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = .8
    for o in made:
        o.data.materials.append(m)
    for at, power in (((1, -.8, 1.2), 3.2), ((-.4, 1, .6), .9)):
        l = bpy.data.lights.new("sun", "SUN")
        l.energy = power
        o = bpy.data.objects.new("sun", l)
        o.rotation_euler = (-Vector(at)).to_track_quat("-Z", "Y").to_euler()
        scene.collection.objects.link(o)
    scene.world = bpy.data.worlds.new("w")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (.30, .33, .38, 1)
    scene.render.engine = "BLENDER_EEVEE" if "BLENDER_EEVEE" in {i.identifier for i in scene.render.bl_rna.properties["engine"].enum_items} else "BLENDER_EEVEE_NEXT"
    scene.view_settings.view_transform = "Standard"
    scene.render.film_transparent = True
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.resolution_x, scene.render.resolution_y = 480, 640
    camera = bpy.data.cameras.new("camera")
    camera.lens = 70
    o = bpy.data.objects.new("camera", camera)
    o.location = (235, -105, 115)
    o.rotation_euler = (Vector((2, 0, 50)) - o.location).to_track_quat("-Z", "Y").to_euler()
    scene.collection.objects.link(o)
    scene.camera = o
    scene.render.filepath = str(Path(picture[0]).resolve())
    bpy.ops.render.render(write_still=True)
