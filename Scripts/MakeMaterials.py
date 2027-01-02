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

# The board is one piece of land. Map holds the kind of ground of each tile, in the order of ETerrain, and this blends them.
LAND = NOISE + """
struct FLand
{
    Texture2D<float4> Map;
    float3 S(float R, float G, float B) { return pow(float3(R, G, B) / 255.0, 2.2); }
    int2 Size() { uint W, H; Map.GetDimensions(W, H); return int2(W, H); }
    int Kind(int2 T) { return int(round(Map.Load(int3(clamp(T, int2(0, 0), Size() - 1), 0)).r * 255.0)); }
    // Tile coordinates: whole numbers are the middles of tiles.
    float2 Board(float3 W) { return float2(W.y, -W.x) / 100.0; }
    // How much of the ground here is of a kind in this set of bits, smooth across the borders.
    float Share(float2 B, int Bits, float Sharp)
    {
        float2 I = floor(B); float2 F = smoothstep(0.5 - Sharp, 0.5 + Sharp, B - I);
        float A0 = (Bits >> Kind(int2(I))) & 1; float A1 = (Bits >> Kind(int2(I) + int2(1, 0))) & 1;
        float A2 = (Bits >> Kind(int2(I) + int2(0, 1))) & 1; float A3 = (Bits >> Kind(int2(I) + int2(1, 1))) & 1;
        return lerp(lerp(A0, A1, F.x), lerp(A2, A3, F.x), F.y);
    }
};
FLand Land;
Land.Map = Map;
"""

GROUND = LAND + """
float2 B = Land.Board(Where);
float Broad = Paint.Cloud(Where * 0.010);
float Mid = Paint.Cloud(Where * 0.045 + 17.0);
float Fine = Paint.Cloud(Where * 0.16 + 31.0);
float Blade = Paint.Noise(Where * float3(0.9, 0.35, 0.5));
// Borders wander.
float2 Wander = float2(Paint.Cloud(Where * 0.030 + 3.0), Paint.Cloud(Where * 0.030 + 40.0)) - 0.5;
Wander += (float2(Paint.Noise(Where * 0.13), Paint.Noise(Where * 0.13 + 9.0)) - 0.5) * 0.22;
float2 R = B + Wander * 0.62;

float3 Grass = lerp(Land.S(70, 98, 48), Land.S(122, 142, 70), saturate(Broad * 1.5 - 0.25));
Grass = lerp(Grass, Land.S(158, 146, 88), smoothstep(0.56, 0.78, Mid) * 0.55);
Grass *= 0.80 + 0.40 * Blade;
float3 Earth = lerp(Land.S(142, 112, 76), Land.S(184, 154, 110), Mid) * (0.82 + 0.36 * Fine);
float3 Litter = lerp(Land.S(58, 66, 38), Land.S(96, 78, 48), saturate(Mid * 1.3 - 0.1)) * (0.75 + 0.5 * Fine);
float3 Dry = lerp(Land.S(134, 130, 78), Land.S(164, 148, 98), Mid) * (0.80 + 0.4 * Blade);
float3 Ash = lerp(Land.S(84, 90, 74), Land.S(122, 118, 102), Mid) * (0.8 + 0.4 * Fine);
float3 Sand = lerp(Land.S(132, 112, 82), Land.S(176, 156, 118), Mid) * (0.84 + 0.32 * Fine);
float3 Bed = lerp(Land.S(70, 84, 72), Land.S(108, 112, 88), Fine);

float3 C = Grass;
C = lerp(C, Litter, smoothstep(0.30, 0.70, Land.Share(R, 1 << 3, 0.45) + (Fine - 0.5) * 0.5));
C = lerp(C, Dry, smoothstep(0.30, 0.70, Land.Share(R, 1 << 4, 0.45)));
C = lerp(C, Ash, smoothstep(0.30, 0.70, Land.Share(R, 1 << 7, 0.45) + (Fine - 0.5) * 0.4));
C = lerp(C, lerp(Earth, Grass, 0.35), smoothstep(0.30, 0.70, Land.Share(R, (1 << 6) | (1 << 8), 0.45)));
// A road is trodden in the middle and grown over at its edges.
float Road = Land.Share(R, (1 << 1) | (1 << 2), 0.40);
C = lerp(C, Earth, smoothstep(0.42, 0.56, Road + (Fine - 0.5) * 0.45));

// Steep ground shows the rock under it, in layers. Low ground near water is sand, and then the bed.
float Steep = smoothstep(0.90, 0.70, Up.z + (Mid - 0.5) * 0.16);
float Layer = Paint.Noise(float3(Where.xy * 0.012, Where.z * 0.24 + Mid * 2.0));
float3 Rock = lerp(Land.S(92, 78, 60), Land.S(152, 134, 104), Layer) * (0.78 + 0.4 * Fine);
C = lerp(C, Rock, Steep * smoothstep(-2.0, 5.0, Where.z));
C = lerp(C, Sand, smoothstep(-1.5, -5.0, Where.z + (Mid - 0.5) * 5.0));
C = lerp(C, Bed, smoothstep(-13.0, -20.0, Where.z));

// Tile borders, for when they matter.
float2 E = abs(frac(B + 0.5) - 0.5);
float Near = min(0.5 - max(E.x, E.y), 0.5) * 100.0;
C *= 1.0 - Lines * smoothstep(1.7, 0.5, Near);
return C;
"""

WATER_COLOUR = LAND + """
float2 Drift = Seconds * float2(0.10, 0.06);
float A = Paint.Noise(float3(Where.xy * 0.022 + Drift, Seconds * 0.12));
float B = Paint.Noise(float3(Where.xy * 0.026 - Drift.yx * 1.3 + 7.0, Seconds * 0.15 + 3.0));
float Lines = pow(saturate(1.0 - abs(A - B) * 6.0), 5.0);
float Slow = Paint.Cloud(float3(Where.xy * 0.008 + Drift * 0.3, 2.0));
float2 R = Land.Board(Where) + (float2(Slow, Paint.Cloud(Where * 0.03)) - 0.5) * 0.5;
int Wet = (1 << 5) | (1 << 9) | (1 << 2);
float Deep = smoothstep(0.25, 0.80, Land.Share(R, 1 << 9, 0.5));
float Shore = Land.Share(Land.Board(Where) + (float2(A, B) - 0.5) * 0.14, Wet, 0.30);
float3 C = lerp(Land.S(70, 142, 146), Land.S(20, 66, 98), Deep) * (0.72 + 0.6 * Slow);
// Foam where it laps at the land.
float Lap = 0.5 + 0.5 * sin(Seconds * 0.9 + Paint.Cloud(Where * 0.02) * 9.0);
float Foam = smoothstep(0.80, 0.62, Shore) * smoothstep(0.35, 0.62, Shore) * (0.45 + 0.55 * Lap);
return C + Lines * float3(0.16, 0.24, 0.24) * (0.45 + 0.55 * Deep) + Foam * float3(0.34, 0.40, 0.38);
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


FIGURE_MOVES = """
float3 Out = 0;
// Which part this point belongs to, see figure.py. Only the plain colours in the lower half of the picture say so.
float Cell = UV.y > 0.5 ? frac(UV.x * 1024 / 32.0) * 32 : 16;
float Tool = Cell < 6.5, ArmR = Cell > 6.5 && Cell < 12.5, ArmL = Cell > 19.5 && Cell < 25.5, ToolL = Cell > 25.5;
float S = sin(Phase), C = cos(Phase);
if (Rides > 0.5)
{
    // The horse trots: legs across from each other swing together, and the tail is no leg.
    float W = saturate((37 - P.z) / 32) * smoothstep(-31, -28, P.x);
    float Side = clamp(P.y / 2, -1, 1) * (P.x > -3 ? 1 : -1);
    Out.x = W * Side * S * 19;
    Out.z = W * max(0, Side * C) * 8 + (1 - W) * 2.2 * cos(2 * Phase);
}
else
{
    // Left and right by turns. What is held beside a leg does not belong to it.
    float Held = max(Tool, ToolL);
    float W = saturate((46 - P.z) / 38) * (1 - Held);
    float Side = clamp(P.y / 4, -1, 1);
    Out.x = W * (Side * (S * 21 - 6.5) - 1) + max(0, P.z - 46) * 0.07;
    Out.z = W * max(0, Side * C) * 9 - (1 - W) * 2.4 * S * S;
    Out.y = (1 - W) * 0.9 * S;
}
Out *= Walk;

float Hip = 46 + 25 * Rides;
if (Blow > 0)
{
    float Kind = Hand.w;
    float Up = smoothstep(0, 0.28, Blow) * (1 - smoothstep(0.30, 0.42, Blow));      // drawing back
    float Down = smoothstep(0.30, 0.42, Blow) * (1 - smoothstep(0.55, 1, Blow));    // the blow, and its end
    float Long = smoothstep(0, 0.28, Blow) * (1 - smoothstep(0.6, 1, Blow));        // all the while
    float3 Shoulder = float3(-0.3, P.y, Hip + 20);
    float3 D = P - Shoulder;
    float Reach = saturate(-D.z / 19);
    float Right = max(Tool, ArmR), Left = max(ToolL, ArmL);
    if (Kind == 1 || Kind == 6)
    {
        float A = -1.75 * Up + 0.5 * Down;
        Out += (Kind == 6 ? max(Right, Left) : Right) * float3((cos(A) - 1) * D.x + sin(A) * D.z, 0, (cos(A) - 1) * D.z - sin(A) * D.x);
    }
    else if (Kind == 2)
    {
        float A = (Rides > 0.5 ? 0.25 : 1.35) * Long, Push = -8 * Up + 17 * Down;
        float3 H = P - Hand.xyz;
        Out += Tool * float3((cos(A) - 1) * H.x + sin(A) * H.z + Push, 0, (cos(A) - 1) * H.z - sin(A) * H.x);
        Out.x += (ArmR + 0.4 * Left) * Reach * Push;
    }
    else if (Kind == 3)
    {
        Out.x += ArmR * Reach * (-9 * Up + 3 * Down);
    }
    else if (Kind == 4)
    {
        float A = -0.95 * Long;
        float3 H = Hand.xyz - Shoulder;
        float3 Go = Tool > 0.5 ? H : D;
        Out += Right * float3((cos(A) - 1) * Go.x + sin(A) * Go.z, 0, (cos(A) - 1) * Go.z - sin(A) * Go.x);
    }
    else
    {
        float Push = -7 * Up + 15 * Down;
        Out.x += max(max(Tool, ToolL), (ArmR + ArmL) * Reach) * Push;
    }
    Out.x += max(0, P.z - Hip) * (Kind == 3 ? -0.10 * Long : -0.12 * Up + 0.24 * Down);
}
// Struck: bent back from the knees up.
Out.x -= max(0, P.z - Hip * 0.5) * 0.30 * Hit;
Out.z -= saturate(P.z / Hip) * 3.5 * Hit;
return Out;
"""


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


def tile_map(material, y):
    """The kind of ground of each tile. The game makes this picture; the one named here only stands in for it."""
    return node(material, unreal.MaterialExpressionTextureObjectParameter, -900, y, parameter_name="Map", texture=unreal.load_asset("/Engine/EngineResources/DefaultTexture"))


def ground():
    m = fresh("M_Ground")
    where = position(m, 0)
    up = node(m, unreal.MaterialExpressionVertexNormalWS, -900, 200)
    wire(custom(m, GROUND, FLOAT3, 0, Map=(tile_map(m, 400), ""), Where=(where, ""), Up=(up, ""), Lines=(number(m, "Lines", 0.0, 600), "")), MP.MP_BASE_COLOR)
    wire(number(m, "Roughness", 0.93, 700), MP.MP_ROUGHNESS)
    wire(number(m, "Specular", 0.25, 800), MP.MP_SPECULAR)
    finish(m)


def figure():
    """People: one painted sheet for face, hair and clothes."""
    m = fresh("M_Figure")
    # Legs are bent here and not by bones. Units are those of the .fig files: soles at 0, hips at 46, a horse's belly at 37.
    here = node(m, unreal.MaterialExpressionLocalPosition, -900, 900)
    moved = custom(m, FIGURE_MOVES, FLOAT3, 900, P=(here, ""), UV=(node(m, unreal.MaterialExpressionTextureCoordinate, -900, 1300), ""), Blow=(number(m, "Blow", 0.0, 1400), ""), Hit=(number(m, "Hit", 0.0, 1500), ""),
                   Hand=(node(m, unreal.MaterialExpressionVectorParameter, -900, 1600, parameter_name="Hand", default_value=unreal.LinearColor(13, -12, 48, 1)), "RGBA"), Walk=(number(m, "Walk", 0.0, 1000), ""), Phase=(number(m, "Phase", 0.0, 1100), ""), Rides=(number(m, "Rides", 0.0, 1200), ""))
    turn = node(m, unreal.MaterialExpressionTransform, -150, 900, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    LIB.connect_material_expressions(moved, "", turn, "")
    wire(turn, MP.MP_WORLD_POSITION_OFFSET)
    m.set_editor_property("two_sided", True)
    sheet = node(m, unreal.MaterialExpressionTextureSampleParameter2D, -900, 0, parameter_name="Sheet", texture=unreal.load_asset("/Engine/EngineResources/DefaultTexture"))
    shade = number(m, "Shade", 1.0, 300)
    out = node(m, unreal.MaterialExpressionMultiply, -400, 0)
    LIB.connect_material_expressions(sheet, "RGB", out, "A")
    LIB.connect_material_expressions(shade, "", out, "B")
    wire(out, MP.MP_BASE_COLOR)
    # A little light of their own, so that faces under hair and hats can be read from above.
    own = node(m, unreal.MaterialExpressionMultiply, -200, 200)
    LIB.connect_material_expressions(out, "", own, "A")
    LIB.connect_material_expressions(number(m, "Own", 0.16, 600), "", own, "B")
    wire(own, MP.MP_EMISSIVE_COLOR)
    wire(number(m, "Roughness", 0.78, 400), MP.MP_ROUGHNESS)
    wire(number(m, "Specular", 0.3, 500), MP.MP_SPECULAR)
    finish(m)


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
    where = position(m, 200)
    time = node(m, unreal.MaterialExpressionTime, -900, 300)
    wire(custom(m, WATER_COLOUR, FLOAT3, 0, Map=(tile_map(m, 700), ""), Where=(where, ""), Seconds=(time, "")), MP.MP_BASE_COLOR)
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


PORTRAIT = """
// Each place of loose hair goes as far as HairMotion.cpp says: red the fringe, green and blue the sides, grey the back. Lids lie over the eyes for a blink.
float3 W = Texture2DSample(Loose, LooseSampler, UV).rgb;
float Behind = min(W.r, min(W.g, W.b));
W -= Behind;
float2 D = Front.xy * W.r + Front.zw * W.g + Rear.xy * W.b + Rear.zw * Behind;
float4 L = Texture2DSample(Lids, LidsSampler, UV);
// The head, with loose hair on a sheet before it and the same hair on one behind it. So whatever a swing uncovers has been painted too.
float4 Head = Texture2DSample(Bare, BareSampler, UV);
Head.rgb = lerp(Head.rgb, L.rgb, L.a * Shut);
float4 Under = Texture2DSample(Back, BackSampler, saturate(UV - D));
float4 Top = Texture2DSample(Hair, HairSampler, saturate(UV - D));
float A = Head.a + Under.a * (1 - Head.a);
float3 C = (Head.rgb * Head.a + Under.rgb * Under.a * (1 - Head.a)) / max(A, 0.0001);
float All = Top.a + A * (1 - Top.a);
C = (Top.rgb * Top.a + C * A * (1 - Top.a)) / max(All, 0.0001);
return float4(C, All);
"""


def portrait():
    m = fresh("M_Portrait")
    m.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    plain = unreal.load_asset("/Engine/EngineResources/Black")
    sheets = {name: (node(m, unreal.MaterialExpressionTextureObjectParameter, -900, 300 * i, parameter_name=name, texture=plain), "") for i, name in enumerate(("Bare", "Hair", "Back", "Lids", "Loose"))}
    out = custom(m, PORTRAIT, unreal.CustomMaterialOutputType.CMOT_FLOAT4, 0, UV=(node(m, unreal.MaterialExpressionTextureCoordinate, -900, 900), ""), 
                 Front=(node(m, unreal.MaterialExpressionVectorParameter, -900, 1000, parameter_name="Front", default_value=unreal.LinearColor(0, 0, 0, 0)), "RGBA"),
                 Rear=(node(m, unreal.MaterialExpressionVectorParameter, -900, 1100, parameter_name="Rear", default_value=unreal.LinearColor(0, 0, 0, 0)), "RGBA"),
                 Shut=(number(m, "Shut", 0.0, 1200), ""), **sheets)
    light = node(m, unreal.MaterialExpressionVertexColor, -400, 500)
    for mask, prop, y in (((True, True, True, False), MP.MP_EMISSIVE_COLOR, 0), ((False, False, False, True), MP.MP_OPACITY, 400)):
        r, g, b, a = mask
        part = node(m, unreal.MaterialExpressionComponentMask, -200, y, r=r, g=g, b=b, a=a)
        LIB.connect_material_expressions(out, "", part, "")
        both = node(m, unreal.MaterialExpressionMultiply, 0, y)
        LIB.connect_material_expressions(part, "", both, "A")
        LIB.connect_material_expressions(light, "A" if a else "", both, "B")
        wire(both, prop)
    finish(m)


for make in (ground, figure, painted, water, glow, mark, portrait):
    make()
unreal.log("FiveBells materials done")
