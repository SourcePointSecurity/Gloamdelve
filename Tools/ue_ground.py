"""The seamless ground of round four, a trial behind Gloam.Trial.Ground. Makes in /Game/Materials
  M_GloamGround         a floor tile that wears four layers: its own stone, soil, growth and water
  MI_<Mat>_G_<Set>      one for each surface that the floor tiles of a region have, for example MI_Slate_G_Halls

Part of ue_import.py (GLOAM_STEPS=ground, and done by default after the materials). No new textures: soil, growth and water
use those of Silt, Bone, Cinder, Ice, Kelp, Moss, Water and Ink.

Where a layer lies comes from "GroundMap", a small picture that UGloamGroundSkin paints for each floor: R soil, G growth,
B water, A distance to the walls, borders at one half. The material adds the height of the stones and of the layer itself,
so soil fills the joints first and leaves the high stones last. That makes the borders soft and uneven without a seam.

Cost of a pixel: 17 texture reads, against 13 of the old floor (9 of them for sides that a floor hardly has) and 4 more for
each layer of see-through water, which this one does without.
"""
import os
import sys

import unreal

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ue_surfaces as surfaces  # noqa: E402
from ue_surfaces import Graph, LIT, MASTER_OF, MATERIALS, MEL, RIMED, make_or_load, need, pick, picture, save, say  # noqa: E402

GROUND = "M_GloamGround"

# What lies on the ground of each region. Tints are true colours: textures have the mean 1. They are dark, because coral warning
# marks must stand out from them (see FLOOR_DIM in ue_surfaces.py).
#   (texture, tint, more: how readily it spreads, rise: how much the high stones resist it, rough, bump)
#   water: (texture, tint and how much it hides the ground, rough, bump, lines of light)
REGIONS = {
    "Halls": dict(soil=("Silt", (0.104, 0.086, 0.061), 0.00, 0.90, 0.80, 0.90), grow=("Moss", (0.042, 0.074, 0.020), -0.04, 0.80, 0.93, 0.80),
                  water=("Water", (0.022, 0.086, 0.094, 0.72), 0.05, 0.22, 0.35)),
    "Kelp": dict(soil=("Silt", (0.052, 0.051, 0.031), 0.00, 0.80, 0.72, 0.80), grow=("Kelp", (0.046, 0.104, 0.034), 0.05, 0.60, 0.46, 0.90),
                 water=("Water", (0.018, 0.092, 0.070, 0.68), 0.05, 0.22, 0.45)),
    "Boiler": dict(soil=("Cinder", (0.046, 0.039, 0.036), 0.32, 0.95, 0.90, 0.80), grow=("Moss", (0.026, 0.022, 0.020), -0.16, 0.90, 0.95, 0.60),
                   water=("Water", (0.045, 0.026, 0.014, 0.80), 0.06, 0.18, 0.10), glow=0.45),
    "Reef": dict(soil=("Bone", (0.138, 0.114, 0.088), 0.00, 0.95, 0.70, 0.70), grow=("Moss", (0.052, 0.024, 0.047), -0.05, 0.75, 0.90, 0.75),
                 water=("Water", (0.024, 0.062, 0.110, 0.62), 0.04, 0.20, 0.60)),
    "Star": dict(soil=("Silt", (0.040, 0.047, 0.080), 0.26, 0.95, 0.66, 0.60), grow=("Moss", (0.030, 0.042, 0.058), -0.20, 0.90, 0.85, 0.60),
                 water=("Water", (0.006, 0.010, 0.026, 0.88), 0.03, 0.10, 0.15)),
    "Ink": dict(soil=("Silt", (0.066, 0.055, 0.042), 0.30, 0.90, 0.88, 0.45), grow=("Moss", (0.036, 0.042, 0.027), -0.10, 0.85, 0.94, 0.70),
                water=("Ink", (0.010, 0.010, 0.026, 0.96), 0.07, 0.30, 0.30)),
    "Frost": dict(soil=("Ice", (0.112, 0.181, 0.216), 0.05, 0.70, 0.24, 0.80), grow=("Moss", (0.215, 0.262, 0.295), -0.10, 0.65, 0.84, 0.55),
                  water=("Water", (0.024, 0.078, 0.112, 0.62), 0.04, 0.18, 0.35)),
    "Town": dict(soil=("Silt", (0.112, 0.090, 0.066), 0.30, 0.95, 0.86, 0.60), grow=("Moss", (0.052, 0.066, 0.028), -0.16, 0.90, 0.93, 0.70),
                 water=("Water", (0.020, 0.074, 0.072, 0.60), 0.04, 0.16, 0.55)),
    "Maw": dict(soil=("Silt", (0.124, 0.088, 0.066), 0.04, 0.70, 0.52, 0.80), grow=("Moss", (0.070, 0.044, 0.052), -0.08, 0.70, 0.78, 0.70),
                water=("Water", (0.086, 0.060, 0.050, 0.66), 0.05, 0.14, 0.25)),
    # Round five. The Salt Stair has drifts of salt for soil and next to no growth; the Rootwell is earth and moss.
    "Salt": dict(soil=("Silt", (0.300, 0.296, 0.280), 0.10, 0.90, 0.72, 0.55), grow=("Moss", (0.176, 0.182, 0.160), -0.30, 0.90, 0.88, 0.40),
                 water=("Water", (0.060, 0.200, 0.186, 0.46), 0.03, 0.10, 0.70)),
    "Root": dict(soil=("Silt", (0.072, 0.052, 0.040), 0.12, 0.80, 0.90, 0.90), grow=("Moss", (0.050, 0.068, 0.026), 0.04, 0.75, 0.92, 0.85),
                 water=("Water", (0.016, 0.036, 0.042, 0.78), 0.04, 0.16, 0.20)),
}
# The name of a floor tile says its region; the halls have several without one.
HALLS = ("SM_FloorSlate", "SM_FloorSilt", "SM_FloorGrate", "SM_Halls_FloorWorn", "SM_Halls_FloorMosaic")


# ---------------------------------------------------------------- The master

# Soil, growth and water over the stone. High is 0 in the joints between stones and 1 on top of them.
LAYERS = """
float Deep = smoothstep(-8.0, -4.5, P.z);                       // nothing hangs in the air over a grated well
float High = 0.60 * saturate(P.z / 2.8 + 1) + 0.40 * Packed.b;
float Rag = M2.b - 0.5;

float S = (Map.r - 0.5) * 2.4 + SoilMore + Rag * 0.40 + (SoilR.b - 0.5) * 0.35 - (High - 0.5) * SoilRise;
Soil = smoothstep(-0.10, 0.18, S) * Deep;
float G = (Map.g - 0.5) * 2.4 + GrowMore + (M2.r - 0.5) * 0.50 + (GrowR.b - 0.5) * 0.55 - (High - 0.5) * GrowRise;
Growth = smoothstep(-0.06, 0.12, G) * Deep;

// Water stands level: it drowns whatever is lower than itself, so stones and mud banks stick out of its edge.
float Top = lerp(High, 0.50 + 0.35 * SoilR.b, Soil);
Top = lerp(Top, 0.70 + 0.30 * GrowR.b, Growth * 0.6);
float Under = (Map.b - 0.5) * 4.0 + Rag * 0.16 - (Top - 0.2) * 0.55;
Water = smoothstep(0.0, 0.05, Under);
float Moist = smoothstep(-0.60, -0.02, Under) * (1 - Water);

float Dark = lerp(1, Paint.r, 0.35);
float Broad = lerp(0.74, 1.16, M1.r);
float3 SoilCol = SoilTint * SoilShift * SoilC * 4 * Broad * Dark * lerp(0.42, 1, SoilR.g);
float3 GrowCol = GrowTint * GrowShift * GrowC * 4 * Broad * Dark * lerp(0.42, 1, GrowR.g);
float3 Col = lerp(lerp(Stone, SoilCol, Soil), GrowCol, Growth);
float Roughness = lerp(lerp(StoneRough, SoilRough + SoilR.r - 0.5, Soil), GrowRough + GrowR.r - 0.5, Growth);
float Metalness = StoneMetal * (1 - Soil) * (1 - Growth) * (1 - Water);
OutShade = lerp(lerp(StoneShade, SoilR.g * Dark, Soil), GrowR.g * Dark, Growth);

// Wet round the edge, then deeper and deeper water. It hides more of the ground the deeper it is.
Col *= 1 - 0.45 * Moist;
Roughness = lerp(Roughness, 0.17, Moist * 0.80 * (1 - 0.6 * Growth));
// The water itself is a sheet of its own above this (ue_water.py). Here is only the bed: wet stones, a little clouded where it is deep.
float Hide = 0.22 * WaterTint.a * saturate(0.30 + 0.62 * Under);
Col = lerp(Col, lerp(Col * 0.72, WaterTint.rgb, Hide), Water);
Roughness = lerp(Roughness, max(0.28, Roughness * 0.7), Water);

Col *= 1 - EdgeDark * (1 - smoothstep(0.05, 0.80, Map.a));

OutRough = clamp(Roughness, 0.03, 1);
OutMetal = saturate(Metalness);
OutSpec = 0.5;
float Bare = (1 - Soil) * (1 - Growth) * (1 - Hide * Water);
OutGlow = StoneGlow * Bare + SoilTint * SoilC * 4 * SoilR.a * SoilGlow * Soil * (1 - Growth) * (1 - Water) + WaterTint.rgb * Lines * 0.15 * Water;
return Col;
"""

# Rings that run out from the last steps: x, y, the time of the step, strength.
LAYER_NORMAL = """
float3 Up = float3(0, 0, 1);
float3 InSoil = normalize(lerp(N, Up, 0.85) + float3(SoilN.xy * SoilBump, 0));
float3 InGrowth = normalize(lerp(N, Up, 0.80) + float3(GrowN.xy * GrowBump, 0));
float2 Slope = (WaveA.xy + WaveB.xy) * WaterBump;
float4 Rings[3] = { RingA, RingB, RingC };
for (int Index = 0; Index < 3; ++Index)
{
	float Age = T - Rings[Index].z;
	if (Age < 0 || Age > 1.8) { continue; }
	float2 Off = P.xy - Rings[Index].xy;
	float Far = length(Off) + 0.01;
	float Behind = Far - Age * 150;
	float Fade = 1 - Age / 1.8;
	Slope += Off / Far * sin(Behind * 0.17) * exp(-abs(Behind) * 0.035) * Fade * Fade * 0.45 * Rings[Index].w;
}
return normalize(lerp(lerp(lerp(StoneN, InSoil, Soil), InGrowth, Growth), normalize(float3(Slope, 1)), 0.25 * Water));
"""


def fill_ground(graph):
    """One projection from above is enough for a floor. The rest is as in ue_surfaces.fill_lit, with the same numbers for the stone."""
    sampler = lambda kind: pick(unreal.MaterialSamplerType, kind)
    shared, held = (pick(unreal.SamplerSourceMode, s) for s in ("SSM_Wrap_WorldGroupSettings", "SSM_Clamp_WorldGroupSettings"))
    number = lambda x: graph.node("Constant", R=float(x))
    world = graph.node("TruncateLWC", {"": graph.node("WorldPosition")})
    place = graph.add(world, graph.mask(graph.vector("Shift", (0.0, 0.0, 0.0, 0.0)), "RGB"))
    ground = graph.mask(place, "RG")
    rand, normal = graph.node("PerInstanceRandom"), graph.node("VertexNormalWS")
    sorts = {"C": "SAMPLERTYPE_Color", "N": "SAMPLERTYPE_Normal", "R": "SAMPLERTYPE_LinearColor"}
    pins = {"C": "RGB", "N": "RGB", "R": "RGBA"}

    def read(kind, uv, name, first):
        return graph.node("TextureSampleParameter2D", {"UVs": uv}, ParameterName=name, Texture=picture("T_%s_%s" % (first, kind)),
                          SamplerType=sampler(sorts[kind]), SamplerSource=shared), pins[kind]

    # The tile's own surface. Boards and paper keep the direction of their mesh.
    scale = graph.scalar("Scale", 0.005)
    uv = graph.switch("MeshUV", graph.mul(graph.mul(graph.node("TextureCoordinate"), by=100.0), scale), graph.mul(ground, scale))
    colour, packed, slope = (read(k, uv, n, "Slate") for k, n in (("C", "ColourMap"), ("R", "PackedMap"), ("N", "SlopeMap")))

    def slant(u, v):
        parts = [graph.node("DotProduct", {"A": place, "B": graph.node("Constant3Vector", Constant=unreal.LinearColor(*d, 0.0))}) for d in (u, v)]
        return graph.node("AppendVector", {"A": parts[0], "B": parts[1]})
    flat, turned = slant((1.0, 0.0, 0.37), (0.0, 1.0, 0.61)), slant((0.8, -0.6, -0.07), (0.6, 0.8, 0.71))
    macro = [(graph.node("TextureSample", {"UVs": graph.mul(at, by=1.0 / size)}, Texture=picture("T_GloamMacro"), SamplerType=sampler(sorts["R"]),
                         SamplerSource=shared), "RGBA") for at, size in ((flat, 2700.0), (turned, 530.0))]

    nothing = graph.node("Constant4Vector", Constant=unreal.LinearColor(0.0, 0.0, 0.0, 0.0))
    amounts = graph.vector("Marks", (0.0, 0.0, 0.0, 0.0))
    first, last = graph.scalar("TraceFirst", 0.0), graph.scalar("TraceLast", 0.0)

    def mark(symbols, grid, shift, low, high, chance):
        spot = graph.code("Mark", 2, surfaces.MARK, {
            "P": ground, "Grid": number(grid), "Shift": number(shift), "SizeLow": number(low), "SizeHigh": number(high), "Share": chance,
            "Stain": graph.mask(amounts, "G"), "Trace": graph.mask(amounts, "B"), "First": first, "Last": last, "Symbols": number(symbols)}, (("Seen", 1),))
        level = graph.code("Mark level", 1, "return clamp(log2(max(D, 1) * 0.93 / 1600 * 256 / Size), 0, 5);",
                           {"D": graph.node("PixelDepth"), "Size": number((low + high) / 2)})
        look = graph.node("TextureSample", {"UVs": (spot, "return")}, Texture=picture("T_GloamMarks"), SamplerType=sampler(sorts["R"]),
                          SamplerSource=shared, MipValueMode=pick(unreal.TextureMipValueMode, "TMVM_MipLevel"))
        graph.link(level, look, "MipLevel")
        return graph.switch("Marked", graph.mul((look, "RGBA"), (spot, "Seen")), nothing)
    small = mark(0, 470.0, 0.0, 170.0, 330.0, graph.mask(amounts, "R"))
    large = mark(1, 1560.0, 0.37, 300.0, 400.0, (amounts, "A"))

    tint = graph.vector("Tint", (0.3, 0.3, 0.3, 1.0))
    paint = graph.whole(graph.node("VertexColor"))
    inputs = {"C": colour, "R": packed, "M1": macro[0], "M2": macro[1], "Paint": paint, "NormalWS": normal, "Rand": rand, "Tint": tint,
              "Wear": graph.whole(graph.vector("Wear", (0.3, 0.3, 0.3, 0.0))), "Cover": graph.whole(graph.vector("Cover", (0.1, 0.1, 0.1, 0.0))),
              "Rough": graph.scalar("Rough", 0.6), "Metal": graph.scalar("Metal", 0.0), "K1": small, "K2": large,
              "Sign": graph.whole(graph.vector("Sign", (0.6, 0.6, 0.55, 0.0))), "PosZ": graph.mask(world, "B"), "Foot": number(0)}
    for name in STONE_SCALARS:
        inputs[name] = graph.scalar(name, surfaces.DEFAULTS[name])
    stone = graph.code("Surface", 3, surfaces.SURFACE, inputs, (("Calm", 1), ("OutRough", 1), ("OutMetal", 1), ("OutShade", 1), ("OutGlow", 3)))
    rim = graph.mul(graph.mul(graph.node("Fresnel", {"Normal": normal}, Exponent=3.0, BaseReflectFraction=0.0), graph.scalar("Rim", 0.0)), tint)
    stone_glow = graph.add(graph.mul((stone, "OutGlow"), graph.scalar("Glow", 0.0)), rim)

    # The layers. Growth is turned, so that its pattern never runs along that of the soil.
    turned_place = graph.code("Turn", 2, "return float2(P.x * 0.819 - P.y * 0.574, P.x * 0.574 + P.y * 0.819);", {"P": ground})
    soil_uv, grow_uv = graph.mul(ground, graph.scalar("SoilScale", 0.005)), graph.mul(turned_place, graph.scalar("GrowScale", 0.008))
    soil = {k: read(k, soil_uv, "Soil" + n, "Silt") for k, n in (("C", "Colour"), ("R", "Packed"), ("N", "Slope"))}
    grow = {k: read(k, grow_uv, "Grow" + n, "Moss") for k, n in (("C", "Colour"), ("R", "Packed"), ("N", "Slope"))}

    def wave(size, x, y, kind, name):
        at = graph.node("Panner", {"Coordinate": graph.mul(ground, by=1.0 / size)}, SpeedX=x, SpeedY=y)
        source, pin = read(kind, at, name, "Water")
        return source, "A" if kind == "R" else pin
    wave_a, wave_b = wave(420.0, 0.016, 0.009, "N", "WaterSlope"), wave(290.0, -0.011, 0.017, "N", "WaterSlope")
    lines = graph.code("Lines", 1, "return A * A * Amount;", {"A": wave(360.0, -0.013, -0.008, "R", "WaterPacked"), "Amount": graph.scalar("WaterLines", 0.3)})

    # Where they lie. MapFrame turns the world into the picture of the floor, which has its middle at the origin.
    frame = graph.vector("MapFrame", (0.0001, 0.0001, 0.5, 0.5))
    map_uv = graph.add(graph.mul(graph.mask(world, "RG"), graph.mask(frame, "RG")), graph.node("AppendVector", {"A": graph.mask(frame, "B"), "B": (frame, "A")}))
    where = graph.node("TextureSampleParameter2D", {"UVs": map_uv}, ParameterName="GroundMap", Texture=picture("T_GloamMacro"),
                       SamplerType=sampler(sorts["R"]), SamplerSource=held), "RGBA"

    white = (1.0, 1.0, 1.0, 1.0)
    layers = {"P": world, "Map": where, "M1": macro[0], "M2": macro[1], "Packed": packed, "Paint": paint,
              "Stone": (stone, "return"), "StoneRough": (stone, "OutRough"), "StoneMetal": (stone, "OutMetal"), "StoneShade": (stone, "OutShade"),
              "StoneGlow": stone_glow, "SoilC": soil["C"], "SoilR": soil["R"], "GrowC": grow["C"], "GrowR": grow["R"], "Lines": lines,
              "SoilTint": graph.vector("SoilTint", white), "GrowTint": graph.vector("GrowTint", white), "WaterTint": graph.whole(graph.vector("WaterTint", (0.03, 0.1, 0.1, 0.7))),
              "SoilShift": graph.vector("SoilShift", white), "GrowShift": graph.vector("GrowShift", white)}
    for name, value in LAYER_SCALARS.items():
        layers[name] = graph.scalar(name, value)
    skin = graph.code("Layers", 3, LAYERS, layers, (("Soil", 1), ("Growth", 1), ("Water", 1), ("OutRough", 1), ("OutMetal", 1), ("OutShade", 1), ("OutSpec", 1), ("OutGlow", 3)))
    for pin, target in (("return", "MP_BaseColor"), ("OutRough", "MP_Roughness"), ("OutMetal", "MP_Metallic"), ("OutShade", "MP_AmbientOcclusion"), ("OutSpec", "MP_Specular"),
                        ("OutGlow", "MP_EmissiveColor")):
        graph.out((skin, pin), target)

    above = graph.code("Stone normal", 3, "return normalize(N + Calm * float3(S.xy, 0) * saturate(N.z));", {"N": normal, "S": slope, "Calm": (stone, "Calm")})
    along = graph.code("Mesh normal", 3, "return normalize(float3(S.xy * Calm, max(S.z, 0.1)));", {"S": slope, "Calm": (stone, "Calm")})
    along = graph.node("Transform", {"": along}, TransformSourceType=pick(unreal.MaterialVectorCoordTransformSource, "TRANSFORMSOURCE_Tangent"),
                       TransformType=pick(unreal.MaterialVectorCoordTransform, "TRANSFORM_World"))
    rings = {name: graph.whole(graph.vector(name, (0.0, 0.0, -100.0, 0.0))) for name in ("RingA", "RingB", "RingC")}
    bent = graph.code("Layer normal", 3, LAYER_NORMAL, dict(
        rings, N=normal, StoneN=graph.switch("MeshUV", along, above), SoilN=soil["N"], GrowN=grow["N"], WaveA=wave_a, WaveB=wave_b, P=world, T=graph.node("Time"),
        Soil=(skin, "Soil"), Growth=(skin, "Growth"), Water=(skin, "Water"), SoilBump=graph.scalar("SoilBump", 1.0), GrowBump=graph.scalar("GrowBump", 1.0),
        WaterBump=graph.scalar("WaterBump", 0.2)))
    graph.out(bent, "MP_Normal")


STONE_SCALARS = ("Film", "Nook", "SignMetal", "WearRough", "WearMetal", "CoverUp", "Wet", "Damp", "Macro", "Vary", "GlowMask", "MetalMask", "Bump")
LAYER_SCALARS = dict(SoilMore=0.0, SoilRise=0.9, SoilRough=0.8, SoilGlow=0.0, GrowMore=0.0, GrowRise=0.8, GrowRough=0.9, WaterRough=0.05, EdgeDark=0.12)


# ---------------------------------------------------------------- The instances

def tiles_of(region, names):
    return [n for n in names if (n in HALLS if region == "Halls" else n.startswith("SM_%s_Floor" % region))]


def expected(manifest):
    """(name, slot, region) of every instance the floor tiles need."""
    out = []
    for region in REGIONS:
        slots = sorted({slot for tile in tiles_of(region, manifest) for slot in manifest[tile]["slots"] if MASTER_OF.get(slot, LIT) == LIT})
        need(slots, "no floor tiles of %s in manifest.json" % region)
        out += [("MI_%s_G_%s" % (slot, region), slot, region) for slot in slots]
    return out


def numbers_for(slot, region):
    """vectors, scalars, switches, textures. The stone has exactly the numbers of the old floor, but fewer stray puddles:
    here only real water should look like water, since it carries volt."""
    old = "MI_%s_F%s" % (slot, "_Rime" if region == "Frost" and slot in RIMED else "")
    _, vectors, scalars, switches = surfaces.numbers_for(old)
    look, sizes = REGIONS[region], surfaces.texture_facts()
    (soil, soil_tint, soil_more, soil_rise, soil_rough, soil_bump), (grow, grow_tint, grow_more, grow_rise, grow_rough, grow_bump) = look["soil"], look["grow"]
    water, water_tint, water_rough, water_bump, lines = look["water"]
    vectors = {k: v for k, v in vectors.items() if k in ("Tint", "Wear", "Cover", "Sign", "Marks")}
    vectors.update(SoilTint=(*soil_tint, 1.0), GrowTint=(*grow_tint, 1.0), WaterTint=water_tint)
    scalars = {k: v for k, v in scalars.items() if k in (*STONE_SCALARS, "Rough", "Metal", "Glow", "Rim", "Scale", "TraceFirst", "TraceLast")}
    scalars["Wet"] *= 0.45
    scalars.update(SoilScale=1.0 / sizes[soil]["size"], SoilMore=soil_more, SoilRise=soil_rise, SoilRough=soil_rough, SoilBump=soil_bump, SoilGlow=look.get("glow", 0.0),
                   GrowScale=1.0 / sizes[grow]["size"], GrowMore=grow_more, GrowRise=grow_rise, GrowRough=grow_rough, GrowBump=grow_bump,
                   WaterRough=water_rough, WaterBump=water_bump, WaterLines=lines)
    textures = {"WaterSlope": "T_%s_N" % water, "WaterPacked": "T_%s_R" % water}
    for part, name in (("", slot), ("Soil", soil), ("Grow", grow)):
        for word, kind in (("Colour", "C"), ("Packed", "R"), ("Slope", "N")):
            textures[part + word + ("" if part else "Map")] = "T_%s_%s" % (name, kind)
    return vectors, scalars, {k: switches[k] for k in ("MeshUV", "Marked")}, textures


def build_master():
    material = make_or_load(MATERIALS, GROUND, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(material)
    material.set_editor_property("BlendMode", pick(unreal.BlendMode, "BLEND_Opaque"))
    material.set_editor_property("ShadingModel", pick(unreal.MaterialShadingModel, "MSM_DefaultLit"))
    material.set_editor_property("bTangentSpaceNormal", False)
    fill_ground(Graph(material))
    uses = [pick(unreal.MaterialUsage, word) for word in ("MATUSAGE_InstancedStaticMeshes", "MATUSAGE_Nanite")]
    for use in uses:
        MEL.set_base_material_usage(material, use, True)
    errors = [str(e) for e in MEL.recompile_material(material)]
    need(not errors, "%s does not compile: %s" % (GROUND, "; ".join(errors)))
    need(all(MEL.has_material_usage(material, use) for use in uses), GROUND + " is not marked for instances and Nanite")
    save(material)
    say("material " + GROUND)
    return material


def build_instance(name, master, numbers):
    vectors, scalars, switches, textures = numbers
    inst = make_or_load(MATERIALS, name, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.clear_all_material_instance_parameters(inst)
    MEL.set_material_instance_parent(inst, master)
    for key, value in vectors.items():
        MEL.set_material_instance_vector_parameter_value(inst, key, unreal.LinearColor(*value))
    for key, value in scalars.items():
        MEL.set_material_instance_scalar_parameter_value(inst, key, value)
    for key, value in textures.items():
        MEL.set_material_instance_texture_parameter_value(inst, key, picture(value))
    for key, value in switches.items():
        MEL.set_material_instance_static_switch_parameter_value(inst, key, value)
    MEL.update_material_instance(inst)
    for key, value in scalars.items():
        got = MEL.get_material_instance_scalar_parameter_value(inst, key)
        need(abs(got - value) < 1e-4, "%s: %s is %s, wanted %s" % (name, key, got, value))
    for key, value in textures.items():
        got = MEL.get_material_instance_texture_parameter_value(inst, key)
        need(got and got.get_name() == value, "%s: %s is %s, wanted %s" % (name, key, got.get_name() if got else None, value))
    save(inst)
    say("material " + name)


def build(only, ledger, manifest, digest):
    """Called by ue_import.py. Returns a list of problems."""
    problems, done = [], 0
    code = digest(LAYERS, LAYER_NORMAL, surfaces.SURFACE, surfaces.MARK, surfaces.DEFAULTS, LAYER_SCALARS, master_text())
    path = MATERIALS + "/" + GROUND
    if ledger.fresh(path, code):
        master = need(surfaces.assets().load_asset(path), "cannot load " + path)
    else:
        master = build_master()
        ledger.note(path, code)
        ledger.write()
    wanted = expected(manifest)
    for name, slot, region in wanted:
        path, numbers = MATERIALS + "/" + name, numbers_for(slot, region)
        mark = digest(code, numbers)
        if (only and name not in only) or ledger.fresh(path, mark):
            continue
        try:
            build_instance(name, master, numbers)
            ledger.note(path, mark)
            done += 1
        except Exception as error:
            problems.append("%s: %s" % (name, error))
            unreal.log_warning("GLOAM problem: " + problems[-1])
    say("ground: %d of %d made again" % (done, len(wanted)))
    return problems


def master_text():
    """The graph itself, so that a change to it makes the master again."""
    with open(os.path.abspath(__file__), encoding="utf-8") as handle:
        text = handle.read()
    return text[text.index("def fill_ground(graph)"):text.index("STONE_SCALARS = ")]
