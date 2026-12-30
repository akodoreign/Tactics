"""Builds the game's materials in Content/Art. Run through Scripts\\MakeMaterials.ps1 after changing this file.

Everything is computed in the shader: no textures, nothing borrowed.
"""
import unreal

LIB = unreal.MaterialEditingLibrary
ASSETS = unreal.EditorAssetLibrary
FOLDER = "/Game/Art"

# Smooth value noise, shared by the surfaces below. Wrapped in a struct because a Custom node is a function body.
NOISE = """
struct FPaint
{
    float Hash(float3 P) { P = frac(P * 0.3183099 + 0.1); P *= 17.0; return frac(P.x * P.y * P.z * (P.x + P.y + P.z)); }
    float Noise(float3 X)
    {
        float3 I = floor(X); float3 F = frac(X); F = F * F * (3.0 - 2.0 * F);
        return lerp(lerp(lerp(Hash(I), Hash(I + float3(1,0,0)), F.x), lerp(Hash(I + float3(0,1,0)), Hash(I + float3(1,1,0)), F.x), F.y),
                    lerp(lerp(Hash(I + float3(0,0,1)), Hash(I + float3(1,0,1)), F.x), lerp(Hash(I + float3(0,1,1)), Hash(I + float3(1,1,1)), F.x), F.y), F.z);
    }
    float Cloud(float3 X) { return Noise(X) * 0.55 + Noise(X * 2.7 + 5.1) * 0.3 + Noise(X * 7.3 + 9.7) * 0.15; }
};
FPaint Paint;
"""

PAINTED = NOISE + """
float3 P = Where * Stretch;
float Broad = Paint.Cloud(P * 0.011);
float Fine = Paint.Cloud(P * 0.085 + 31.0);
float Tone = 1.0 + Grain * ((Broad - 0.5) * 0.75 + (Fine - 0.5) * 0.5);
// Warmer where the paint is thick, cooler where it is thin.
float3 Hue = lerp(float3(0.93, 0.98, 1.08), float3(1.07, 1.02, 0.9), saturate(Broad));
return Colour * Tone * lerp(float3(1, 1, 1), Hue, saturate(Grain));
"""

WATER_COLOUR = NOISE + """
float2 Drift = Seconds * float2(0.10, 0.06);
float A = Paint.Noise(float3(Where.xy * 0.022 + Drift, Seconds * 0.12));
float B = Paint.Noise(float3(Where.xy * 0.026 - Drift.yx * 1.3 + 7.0, Seconds * 0.15 + 3.0));
float Lines = pow(saturate(1.0 - abs(A - B) * 6.0), 5.0);
float Slow = Paint.Cloud(float3(Where.xy * 0.008 + Drift * 0.3, 2.0));
return Colour * (0.72 + 0.6 * Slow) + Lines * float3(0.16, 0.24, 0.24);
"""

WATER_NORMAL = """
float2 S = 0;
float2 W[4] = { float2(0.9, 0.35), float2(-0.5, 0.8), float2(0.3, -1.0), float2(-1.0, -0.2) };
for (int I = 0; I < 4; ++I)
{
    float F = 0.045 + 0.022 * I;
    S += W[I] * cos(dot(W[I], Where.xy) * F + Seconds * (1.1 + 0.37 * I)) * (0.075 - 0.012 * I);
}
return normalize(float3(-S, 1.0));
"""

# A rounded tile: a soft wash inside, a bright line round the edge.
MARK = """
float2 Q = abs(UV - 0.5) - 0.36;
float D = length(max(Q, 0.0)) + min(max(Q.x, Q.y), 0.0) - 0.11;
float Shape = saturate(-D * 90.0);
float Edge = saturate(1.0 - abs(D + 0.03) * 42.0);
return Shape * saturate(Fill + Edge * 0.9);
"""


def fresh(name):
    path = f"{FOLDER}/{name}"
    if ASSETS.does_asset_exist(path):
        ASSETS.delete_asset(path)
    made = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    made.set_editor_property("used_with_instanced_static_meshes", True)
    return made


def node(material, kind, x, y, **values):
    made = LIB.create_material_expression(material, kind, x, y)
    for key, value in values.items():
        made.set_editor_property(key, value)
    return made


def colour(material, value=(0.5, 0.5, 0.5), y=0):
    return node(material, unreal.MaterialExpressionVectorParameter, -900, y, parameter_name="Color", default_value=unreal.LinearColor(*value, 1.0))


def number(material, name, value, y):
    return node(material, unreal.MaterialExpressionScalarParameter, -900, y, parameter_name=name, default_value=value)


def custom(material, code, output, y, **sources):
    made = node(material, unreal.MaterialExpressionCustom, -400, y, code=code, output_type=output)
    pins = []
    for name in sources:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    made.set_editor_property("inputs", pins)
    for name, (source, output_name) in sources.items():
        if not LIB.connect_material_expressions(source, output_name, made, name):
            raise RuntimeError(f"Could not connect {name}")
    return made


def wire(source, prop, output=""):
    if not LIB.connect_material_property(source, output, prop):
        raise RuntimeError(f"Could not connect {prop}")


def position(material, y):
    """Where the surface is in the world, as plain floats: the boards are small, so no large-world precision is needed."""
    world = node(material, unreal.MaterialExpressionWorldPosition, -1200, y)
    plain = node(material, unreal.MaterialExpressionTruncateLWC, -900, y)
    LIB.connect_material_expressions(world, "", plain, "")
    return plain


def finish(material):
    LIB.recompile_material(material)
    ASSETS.save_loaded_asset(material)
    unreal.log(f"FiveBells made {material.get_name()}")


FLOAT1 = unreal.CustomMaterialOutputType.CMOT_FLOAT1
FLOAT3 = unreal.CustomMaterialOutputType.CMOT_FLOAT3
MP = unreal.MaterialProperty


def painted():
    m = fresh("M_Painted")
    c = colour(m)
    where = position(m, 200)
    stretch = node(m, unreal.MaterialExpressionVectorParameter, -900, 300, parameter_name="Stretch", default_value=unreal.LinearColor(1, 1, 1, 1))
    grain = number(m, "Grain", 0.6, 500)
    wire(custom(m, PAINTED, FLOAT3, 0, Colour=(c, ""), Where=(where, ""), Stretch=(stretch, ""), Grain=(grain, "")), MP.MP_BASE_COLOR)
    wire(number(m, "Roughness", 0.82, 600), MP.MP_ROUGHNESS)
    wire(number(m, "Metallic", 0.0, 700), MP.MP_METALLIC)
    finish(m)


def water():
    m = fresh("M_Water")
    m.set_editor_property("tangent_space_normal", False)
    c = colour(m, (0.02, 0.1, 0.16))
    where = position(m, 200)
    time = node(m, unreal.MaterialExpressionTime, -900, 300)
    wire(custom(m, WATER_COLOUR, FLOAT3, 0, Colour=(c, ""), Where=(where, ""), Seconds=(time, "")), MP.MP_BASE_COLOR)
    wire(custom(m, WATER_NORMAL, FLOAT3, 300, Where=(where, ""), Seconds=(time, "")), MP.MP_NORMAL)
    wire(number(m, "Roughness", 0.16, 500), MP.MP_ROUGHNESS)
    finish(m)


def glow():
    m = fresh("M_Glow")
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    c = colour(m, (1.0, 0.6, 0.2))
    strength = number(m, "Strength", 3.0, 200)
    out = node(m, unreal.MaterialExpressionMultiply, -400, 0)
    LIB.connect_material_expressions(c, "", out, "A")
    LIB.connect_material_expressions(strength, "", out, "B")
    wire(out, MP.MP_EMISSIVE_COLOR)
    finish(m)


def mark():
    m = fresh("M_Mark")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    c = colour(m)
    uv = node(m, unreal.MaterialExpressionTextureCoordinate, -900, 200)
    wire(c, MP.MP_EMISSIVE_COLOR)
    wire(custom(m, MARK, FLOAT1, 200, UV=(uv, ""), Fill=(number(m, "Fill", 0.4, 300), "")), MP.MP_OPACITY)
    finish(m)


for make in (painted, water, glow, mark):
    make()
unreal.log("FiveBells materials done")
