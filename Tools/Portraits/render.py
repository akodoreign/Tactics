"""Blender: turns the files of bust.py into one picture, drawn like a painted cel: flat light and shade, and dark outlines.

    blender -b -P render.py -- FOLDER OUT.png WIDTH HEIGHT [turn in degrees] [loose | bare | front | back]

The game moves loose hair, so that is drawn apart. "bare" is everything else, "front" the hair as it is seen, and "back" the hair alone, with
nobody in front of it. "loose" draws how freely each bit of hair hangs, in a colour for its place.
"""
import sys
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from guides import places

folder, out, wide, high, *more = sys.argv[sys.argv.index("--") + 1:]
folder, turn, part = Path(folder), float(more[0]) if more else 24., more[1] if len(more) > 1 else ""
loose = part == "loose"
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene


def cel(name, shade, edges, image=None, metal=False):
    """Colour times two or three steps of light."""
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    tree = m.node_tree
    tree.nodes.clear()
    new = tree.nodes.new
    if image:
        color = new("ShaderNodeTexImage")
        color.image = bpy.data.images.load(str(image))
    else:
        color = new("ShaderNodeVertexColor")
        color.layer_name = "color"
    light = new("ShaderNodeBsdfDiffuse")
    light.inputs["Color"].default_value = (1, 1, 1, 1)
    grey = new("ShaderNodeShaderToRGB")
    ramp = new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position, ramp.color_ramp.elements[0].color = edges[0], (*shade, 1)
    ramp.color_ramp.elements[1].position, ramp.color_ramp.elements[1].color = edges[1], (1, 1, 1, 1)
    times = new("ShaderNodeMix")
    times.data_type, times.blend_type = "RGBA", "MULTIPLY"
    times.inputs["Factor"].default_value = 1
    glow, end = new("ShaderNodeEmission"), new("ShaderNodeOutputMaterial")
    link = tree.links.new
    link(light.outputs[0], grey.inputs[0])
    link(grey.outputs[0], ramp.inputs[0])
    link(color.outputs[0], times.inputs[6])
    link(ramp.outputs[0], times.inputs[7])
    link(times.outputs[2], glow.inputs[0])
    link(glow.outputs[0], end.inputs[0])
    return m


def outline(color):
    m = bpy.data.materials.new("outline")
    m.use_nodes = True
    m.use_backface_culling = True
    tree = m.node_tree
    tree.nodes.clear()
    glow, end = tree.nodes.new("ShaderNodeEmission"), tree.nodes.new("ShaderNodeOutputMaterial")
    glow.inputs[0].default_value = (*color, 1)
    tree.links.new(glow.outputs[0], end.inputs[0])
    return m


def flat():
    m = bpy.data.materials.new("flat")
    m.use_nodes = True
    tree = m.node_tree
    tree.nodes.clear()
    color, glow, end = tree.nodes.new("ShaderNodeVertexColor"), tree.nodes.new("ShaderNodeEmission"), tree.nodes.new("ShaderNodeOutputMaterial")
    color.layer_name = "color"
    tree.links.new(color.outputs[0], glow.inputs[0])
    tree.links.new(glow.outputs[0], end.inputs[0])
    return m


def freedom(p):
    """Held at the crown, free at the tips: red the fringe, green and blue the sides, grey what hangs behind."""
    far = np.linalg.norm((p - (-.5, 109.4, 0)) * (1, .9, 1), axis=1)
    hang = np.clip(np.maximum((113.5 - p[:, 1]) / 13, (far - 9.6) / 7), 0, 1)[:, None]
    at = places(p)
    return hang * np.clip(at[:, :3] + at[:, 3:], 0, 1)


def nothing():
    """Hides what is behind it, and is not there itself."""
    m = bpy.data.materials.new("nothing")
    m.use_nodes = True
    tree = m.node_tree
    tree.nodes.clear()
    hold, end = tree.nodes.new("ShaderNodeHoldout"), tree.nodes.new("ShaderNodeOutputMaterial")
    tree.links.new(hold.outputs[0], end.inputs[0])
    return m


def model(name, material, ink, width):
    d = dict(np.load(folder / f"{name}.npz"))
    if name != "hair" and part in ("loose", "back"):
        return None
    hidden = name != "hair" and part == "front"
    if hidden:
        material = nothing()
    if loose:
        d = {"p": d["p"], "f": d["f"], "c": freedom(d["p"]) ** (1 / 2.2) * 255}
        material, width = flat(), .001
    if name == "hair" and part == "bare":                   # what hangs is cut off well below where the other sheets begin
        hang = freedom(d["p"]).max(1)
        d["f"] = d["f"][hang[d["f"].astype(int)].min(1) < .20]
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata((d["p"][:, [0, 2, 1]] * (1, -1, 1)).tolist(), [], d["f"].astype(int).tolist())
    corner = np.empty(len(mesh.loops), int)
    mesh.loops.foreach_get("vertex_index", corner)
    if "uv" in d:
        uv = d["uv"][corner].copy()
        uv[:, 1] = 1 - uv[:, 1]
        mesh.uv_layers.new().data.foreach_set("uv", uv.astype(np.float32).ravel())
    else:
        c = (d["c"] / 255) ** 2.2
        layer = mesh.color_attributes.new("color", "FLOAT_COLOR", "POINT")
        layer.data.foreach_set("color", np.column_stack((c, np.ones(len(c)))).astype(np.float32).ravel())
    mesh.shade_smooth()
    if "n" in d:
        mesh.normals_split_custom_set_from_vertices((d["n"][:, [0, 2, 1]] * (1, -1, 1)).tolist())
    o = bpy.data.objects.new(name, mesh)
    scene.collection.objects.link(o)
    mesh.materials.append(material)
    mesh.materials.append(nothing() if hidden else outline(ink))
    shell = o.modifiers.new("outline", "SOLIDIFY")
    shell.thickness, shell.offset, shell.use_flip_normals, shell.material_offset, shell.use_rim = width, 1, True, 1, False
    return o


model("skin", cel("skin", (.82, .55, .49), (.10, .36), folder / "skin.png"), (.10, .025, .02), .045)
model("hair", cel("hair", (.50, .42, .52), (.16, .30), folder / "hair.png"), (.006, .004, .006), .035)
if (folder / "chest.npz").exists():
    model("chest", cel("chest", (.82, .55, .49), (.10, .36)), (.10, .025, .02), .01)
model("body", cel("body", (.50, .38, .44), (.14, .32)), (.03, .012, .012), .05)

middle = Vector((-.6, 0, 104.6))
angle = np.radians(turn)


def sun(at, strength, color=(1, 1, 1), soft=.16):
    l = bpy.data.lights.new("sun", "SUN")
    l.energy, l.color, l.angle = strength, color, soft
    o = bpy.data.objects.new("sun", l)
    o.rotation_euler = (-Vector(at)).to_track_quat("-Z", "Y").to_euler()
    scene.collection.objects.link(o)


sun((1.0, -.75, 1.0) if turn < 0 else (1.0, .75, 1.0), 2.6)
scene.world = bpy.data.worlds.new("w")
scene.world.use_nodes = True
scene.world.node_tree.nodes["Background"].inputs[0].default_value = (.10, .10, .10, 1)
scene.render.engine = "BLENDER_EEVEE" if "BLENDER_EEVEE" in {i.identifier for i in scene.render.bl_rna.properties["engine"].enum_items} else "BLENDER_EEVEE_NEXT"
scene.view_settings.view_transform = "Standard"
scene.render.film_transparent = not loose
if loose:
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (0, 0, 0, 1)
scene.eevee.taa_render_samples = 128
scene.render.resolution_x, scene.render.resolution_y = int(wide), int(high)
scene.render.image_settings.color_mode = "RGBA"
camera = bpy.data.cameras.new("camera")
camera.lens = 92
o = bpy.data.objects.new("camera", camera)
o.location = (100 * np.cos(angle), 100 * np.sin(angle), 105)
o.rotation_euler = (middle - o.location).to_track_quat("-Z", "Y").to_euler()
scene.collection.objects.link(o)
scene.camera = o
scene.render.filepath = str(Path(out).resolve())
bpy.ops.render.render(write_still=True)
