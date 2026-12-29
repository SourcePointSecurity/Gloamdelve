"""Materials of the living water, World/GloamWaterSkin.cpp. Runs inside Unreal, safe to run again:

  powershell -File Tools\\unreal_gate.ps1 -Script Tools\\ue_water.py -Log Saved\\water.log -More "-AllowCommandletRendering"

Needs the textures T_Water_N, T_Water_R and T_GloamMacro, so ue_import.py has to have run once. Makes in /Game/Materials
  M_GloamWaterStep   one step of the height field. Never seen: it is drawn from one render target into the other
                     R height in cm, G its change in one step, B foam where there is water and wetness where there is not
  M_GloamLiveWater   the surface: depth, refraction, foam, flow, ripples, and films of ice, oil and running volt
  M_GloamDamp        a decal over the dry ground: prints, drips and the damp edge along a shore

The picture "Shore" is painted by UGloamWaterSkin::PaintMap, a dot is a metre:
  R distance to the shore, one half on it, 1 when 200 cm or more out in the water. G distance to the walls. BA flow, 128 = still
Numbers that all share
  Frame   (corner x, corner y, 1 / width, 1 / height) of the floor.  Window  (corner x, corner y, side in cm, dots) of the height field
If one of these names changes, change it in GloamWaterSkin.cpp too: a name that is not found is silently passed over there.
"""
import os
import sys

import unreal

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools"))
from ue_surfaces import MATERIALS, MEL, Graph, make_or_load, need, pick, save, say  # noqa: E402

DROPS, FILMS = 16, 8                    # as MostDrops and FilmPlaces in GloamWaterSkin.cpp
NONE = (0.0, 0.0, 0.0, 0.0)

# ---------------------------------------------------------------- The height field

STEP = """
const float Fine = 1.0 / Window.w;
float2 At = UV + Shift.xy;                                      // where this place was in the last picture
float2 Ground = UV * Window.z;                                  // cm from the corner
float2 MapUV = (Window.xy + Ground - Frame.xy) * Frame.zw;
float2 MapStep = Fine * Window.z * Frame.zw;
float4 Here = Texture2DSampleLevel(Shore, ShoreSampler, MapUV, 0);
bool bWater = Here.r > 0.47 && Here.g > 0.004;

float3 Was = 0;
if (all(At > 0) && all(At < 1)) { Was = Texture2DSampleLevel(State, StateSampler, At, 0).rgb; }

float High = 0;
float Speed = 0;
float Mark = Was.b;
if (bWater)
{
    // A shore and a wall throw waves back: a neighbour that is no water counts as being as high as this place.
    const float2 Ways[4] = { float2(1, 0), float2(-1, 0), float2(0, 1), float2(0, -1) };
    float Pull = 0;
    for (int Way = 0; Way < 4; ++Way)
    {
        float2 Beside = At + Ways[Way] * Fine;
        float4 There = Texture2DSampleLevel(Shore, ShoreSampler, MapUV + Ways[Way] * MapStep, 0);
        if (There.r > 0.47 && There.g > 0.004 && all(Beside > 0) && all(Beside < 1))
        {
            Pull += Texture2DSampleLevel(State, StateSampler, Beside, 0).r - Was.r;
        }
    }
    Speed = (Was.g + Pull * Laws.x) * Laws.y;
    High = (Was.r + Speed + Pull * 0.012) * 0.9985;

    float2 Flow = Here.ba * 255.0 - 128.0;
    Flow *= step(1.5, abs(Flow)) / 127.0;                          // 128 and its rounding are still water
    float2 Upstream = At - Flow * 20.0 * StepSeconds / Window.z;
    if (all(Upstream > 0) && all(Upstream < 1)) { Mark = Texture2DSampleLevel(State, StateSampler, Upstream, 0).b; }
    Mark = Mark * Laws.z + saturate(abs(Speed) / max(StepSeconds, 0.001) / 90.0 - 0.6) * 15.0 * StepSeconds;
}
else { Mark *= Laws.w; }

float4 Falls[DROPCOUNT] = { DROPLIST };
int Many = min((int)(Count + 0.5), DROPCOUNT);
for (int One = 0; One < Many; ++One)
{
    float4 Fall = Falls[One];
    float Far = length(Ground - Fall.xy) / max(abs(Fall.z), 1.0);
    if (Far > 3.0) { continue; }
    if (Fall.z > 0 && bWater)
    {
        float Bell = exp(-Far * Far);
        High -= Fall.w * (1 - Far * Far) * Bell;                // what is pressed down in the middle stands up around it
        Mark += saturate((abs(Fall.w) - 0.25) * 0.07) * Bell;
    }
    else if (Fall.z < 0 && !bWater) { Mark = max(Mark, Fall.w * smoothstep(1.0, 0.55, Far)); }
}

float2 Rim2 = min(UV, 1 - UV);
float Rim = saturate(min(Rim2.x, Rim2.y) * 14.0);               // waves run out at the edge of the picture
High *= lerp(0.90, 1.0, Rim);
Speed *= lerp(0.90, 1.0, Rim);
return float3(clamp(High, -14.0, 14.0), clamp(Speed, -8.0, 8.0), saturate(Mark));
"""

# ---------------------------------------------------------------- The surface

# Everything that does not need the picture behind the water. Levels of the textures are worked out from the distance and not by the
# graphics card, because rays that hit the water run this too.
SHAPE = """
float Cm = Depth * 2.0 / max(View.ViewSizeAndInvSize.x * View.ViewToClip[0][0], 1.0);          // that one pixel covers
float2 P = Place.xy;
float4 Map = Texture2DSampleLevel(Shore, ShoreSampler, (P - Frame.xy) * Frame.zw, 0);
bool bMapped = Deep.x < 0.5 || Deep.w > 0.5;                    // water in a chasm is not in the picture of the floor
float Broad = Texture2DSampleLevel(Macro, MacroSampler, P / 610.0, max(0, log2(Cm * 1024.0 / 610.0))).r;
float Small = Texture2DSampleLevel(Macro, MacroSampler, P / 97.0 + 0.37, max(0, log2(Cm * 1024.0 / 97.0))).b;
// The picture has detail down to its last dot. Edges and films need the slow part only, or they fray into specks.
float Slow = saturate((Texture2DSampleLevel(Macro, MacroSampler, P / 520.0 + 0.17, 4.5).r - 0.5) * 1.6 + 0.5);
float Knobs = saturate((Texture2DSampleLevel(Macro, MacroSampler, P / 210.0 + 0.61, 5.0).b - 0.5) * 2.6 + 0.5);

// ---- The height field
float High = 0, Curve = 0, Churn = 0;
float2 Slope = 0;
float2 UV = (P - Window.xy) / max(Window.z, 1.0);
float2 Rim = min(UV, 1 - UV);
float Inside = Awake * saturate(min(Rim.x, Rim.y) * 14.0);
if (Inside > 0)
{
    float Fine = 1.0 / Window.w;
    float Wide = Window.z / Window.w;
    float3 C = Texture2DSampleLevel(State, StateSampler, UV, 0).rgb;
    float R = Texture2DSampleLevel(State, StateSampler, UV + float2(Fine, 0), 0).r;
    float L = Texture2DSampleLevel(State, StateSampler, UV - float2(Fine, 0), 0).r;
    float D = Texture2DSampleLevel(State, StateSampler, UV + float2(0, Fine), 0).r;
    float U = Texture2DSampleLevel(State, StateSampler, UV - float2(0, Fine), 0).r;
    High = C.r * Inside;
    Slope = float2(R - L, D - U) / (2.0 * Wide) * Inside;
    Curve = (R + L + D + U - 4.0 * C.r) / (Wide * Wide) * Inside;
    Churn = C.b * Inside;
}

// ---- Films. Each: middle, radius, and 0 ice, 1 oil, 2 live water plus how strong it is
float4 Films[FILMCOUNT] = { FILMLIST };
float3 Lies = 0;
for (int One = 0; One < FILMCOUNT; ++One)
{
    float4 Film = Films[One];
    float Strong = saturate(frac(Film.w) / 0.99);
    if (Strong <= 0.001) { continue; }
    float Far = length(P - Film.xy);
    float Reach = Film.z * (0.78 + 0.30 * Slow + 0.14 * Knobs);
    if (Film.w < 1.0) { Lies.x = max(Lies.x, Strong * saturate((Reach - Far) / 22.0)); }
    else if (Film.w < 2.0) { Lies.y = max(Lies.y, Strong * saturate((Reach - Far) / 40.0)); }
    else { Lies.z = max(Lies.z, Strong * saturate((Reach - Far) / max(Film.z * 0.5, 20.0))); }
}

// ---- The shore. It wanders a little, and laps with the waves
float Out = bMapped ? (Map.r - 0.5) * 400.0 : 200.0;            // cm from the edge into the water
float Lap = sin(Now * 0.8976 + Broad * 9.0) * 2.5 + High * 2.2;
float Edge = Out + (Knobs - 0.5) * 20.0 + (Slow - 0.5) * 16.0 + (Small - 0.5) * 5.0 + Lap;
float Seen = Deep.x > 0.5 ? 1.0 : saturate(Edge / 9.0);
float Rime = Deep.x > 0.5 ? 0.0 : Move.w * saturate((26.0 + Knobs * 34.0 - Edge) / 14.0);
Lies.x = max(Lies.x, Rime);

// ---- Small waves, carried by the flow in two turns so that they never stretch
float2 Flow = Map.ba * 255.0 - 128.0;
Flow *= step(1.5, abs(Flow)) / 127.0;                          // 128 and its rounding are still water
Flow = (Deep.x > 0.5 ? Deep.yz : Flow) * Move.y;                // cm in a second
float Turn = Now * 0.25 + Broad;
float2 Phase = frac(float2(Turn, Turn + 0.5));
float2 Weight = 1 - abs(Phase * 2 - 1);
float Mip = max(0, log2(Cm * 1024.0 / 420.0));
float2 PlaceA = (P - Flow * (Phase.x - 0.5) * 4.0) / 420.0;
float2 PlaceB = (P - Flow * (Phase.y - 0.5) * 4.0) / 420.0 + 0.43;
float2 Drift = float2(0.011, 0.007) * Now;
float2 WaveA = Texture2DSampleLevel(Skin, SkinSampler, PlaceA + Drift, Mip).rg * 2 - 1;
float2 WaveB = Texture2DSampleLevel(Skin, SkinSampler, PlaceB + Drift, Mip).rg * 2 - 1;
float2 WaveC = Texture2DSampleLevel(Skin, SkinSampler, P / 173.0 - Drift.yx * 1.7, Mip + 1.28).rg * 2 - 1;
float2 Waves = (WaveA * Weight.x + WaveB * Weight.y + WaveC * 0.55) * Move.x * (1 + 0.8 * length(Flow) / 20.0);
if (Deep.x > 0.5)
{
    // Long swell of deep water.
    float2 Swell = Texture2DSampleLevel(Skin, SkinSampler, P / 1500.0 + Drift * 0.6, max(0, Mip - 1.8)).rg * 2 - 1;
    Waves += Swell * Move.x * 0.9;
}
float Frozen = saturate(Lies.x);
Waves *= (1 - 0.8 * Frozen) * (1 - 0.6 * Lies.y);
Slope *= (1 - 0.75 * Frozen) * (1 - 0.35 * Lies.y);
float2 Tilt = clamp(Waves + Slope * 1.7, -1.3, 1.3);
Normal = normalize(float3(-Slope * 1.7 + Waves, 1));

// ---- How far the picture behind is moved, as a share of the screen
float Strength = (Deep.x > 0.5 ? 46.0 : 22.0) * (1 - 0.6 * Frozen);
float3 Move3 = float3(Normal.xy * Strength, 0);
Bend = float2(dot(Move3, View.ViewRight) * View.ViewToClip[0][0], -dot(Move3, View.ViewUp) * View.ViewToClip[1][1]) * 0.5 / max(Depth, 50.0);
Bend = clamp(Bend, -0.04, 0.04);

// ---- Lines of light on the bed: slow ones that cross, and those that ripples gather
float LineA = Texture2DSampleLevel(Lines, LinesSampler, PlaceA * 1.31 + Drift + Tilt * 0.05, Mip + 0.4).a;
float LineB = Texture2DSampleLevel(Lines, LinesSampler, P / 330.0 - Drift.yx + Tilt * 0.05, Mip + 0.4).a;
Caustic = saturate(LineA * LineB * 1.8 + (LineA + LineB) * 0.10) + saturate(-Curve * 26.0);
Caustic *= 1 - 0.8 * Frozen;

// ---- Foam: along the shore, where the water was churned, on fast water
float AtShore = bMapped ? saturate(1 - abs(Edge - 9.0) / 17.0) * (Deep.x > 0.5 ? 0.0 : 0.55) : 0.0;
float AtWall = bMapped && Deep.x < 0.5 ? saturate(1 - Map.g * 300.0 / 26.0) * 0.40 : 0.0;
Foam = saturate(max(max(AtShore, AtWall), Churn * 1.25) + saturate(High * 0.10 - 0.18)) * FoamTint.a * (1 - Frozen);

Lying = float4(Lies, Small);
Water = float2(Out, LineB);
return Seen;
"""

CHOOSE = """
// What stands in front of the water must not be drawn into it.
return Behind > Depth + 1.0 ? Bend : float2(0, 0);
"""

COMPOSE = """
float Thick = max((Behind > Depth + 1.0 ? Behind : Straight) - Depth, 0);
// Water to wade through is 5 cm deep in truth. It looks deeper, and more so away from the shore, so that legs seem to stand in it.
float Down = Deep.x > 0.5 ? Thick : saturate(Thick / 6.3) * Absorb.a * (0.20 + 0.80 * smoothstep(0, 150, Water.x));
float3 Left = exp(-Absorb.rgb * Down * 0.01);                   // what is left of the light from below
float Gone = 1 - dot(Left, 0.3333);

float Broken = Lying.w * 0.55 + Water.y * 0.45;                 // foam is made of threads and patches
float Contact = Deep.x > 0.5 ? saturate(1 - Thick / 26.0) * 0.7 * FoamTint.a : 0;             // round rafts and pillars in deep water
float Much = saturate(max(Foam, Contact));
float White = smoothstep(1 - Much, 1 - Much + 0.42, Broken + 0.12) * saturate(Much * 4);

float3 Bed = max(Scene, 0) * Left * (1 + Caustic * Move.z * exp(-Down * 0.006));
float3 Body = Murk.rgb * (0.35 + 0.65 * Gone);
Light = Bed + Murk.rgb * Murk.a * Gone + FoamTint.rgb * White * Murk.a * 6.0;
Light *= 1 - 0.80 * White;
Body = lerp(Body, FoamTint.rgb, White * 0.85);
Rough = lerp(0.055, 0.55, White);
Shine = 0.38;

// ---- Ice: clear blue plates, white where it broke and where it is thin at the rim
float Ice = Lying.x;
if (Ice > 0.001)
{
    float2 P = Place.xy + (Texture2DSampleLevel(Macro, MacroSampler, Place.xy / 330.0, 5.0).rb - 0.5) * 46.0;
    float2 Home = floor(P / 78.0), In = P / 78.0 - Home;
    float Near = 9, Next = 9, Own = 0;                          // the nearest two middles: where both are as far, plates meet
    for (int Y = -1; Y <= 1; ++Y)
    {
        for (int X = -1; X <= 1; ++X)
        {
            float2 Cell = Home + float2(X, Y);
            float3 Dice = frac(sin(float3(dot(Cell, float2(127.1, 311.7)), dot(Cell, float2(269.5, 183.3)), dot(Cell, float2(97.3, 157.9)))) * 4373.5);
            float2 Way = float2(X, Y) + 0.12 + 0.76 * Dice.xy - In;
            float Off = length(Way);
            if (Off < Near) { Next = Near; Near = Off; Own = Dice.z; } else { Next = min(Next, Off); }
        }
    }
    float Seam = 1 - smoothstep(0.015, 0.070, Next - Near);
    float Haze = Texture2DSampleLevel(Macro, MacroSampler, Place.xy / 260.0 + 0.2, 4.0).a;
    float Rimed = (1 - smoothstep(0.25, 1.0, Ice)) * smoothstep(0.0, 0.2, Ice);
    float Snowy = saturate(Seam * 0.75 + Rimed * 0.55 + smoothstep(0.55, 0.95, Haze) * 0.35);
    float3 Clear = float3(0.045, 0.150, 0.205) * (0.75 + 0.50 * Own);
    float Lay = saturate(Ice * 1.6);
    Body = lerp(Body, lerp(Clear, float3(0.50, 0.66, 0.74), Snowy), Lay);
    Light = lerp(Light, Light * float3(0.30, 0.46, 0.52) * (1 - 0.7 * Snowy) + float3(0.002, 0.008, 0.012), Lay);
    Rough = lerp(Rough, lerp(0.10 + 0.08 * Own, 0.55, Snowy), Lay);
    Shine = lerp(Shine, 0.5, Lay);
}

// ---- Oil: nearly black, smooth, with broad slow bands of colour that lie closer together where the skin is thin
float Oil = Lying.y * (1 - Ice);
if (Oil > 0.001)
{
    float2 P = Place.xy;
    float Swirl = Texture2DSampleLevel(Macro, MacroSampler, P / 640.0 + float2(0.0035, 0.002) * Now, 4.5).r
                + 0.45 * Texture2DSampleLevel(Macro, MacroSampler, P / 300.0 - float2(0.003, 0.005) * Now, 5.0).a;
    float Skin = Swirl * 1.5 + Oil * 0.9 + dot(Normal.xy, float2(0.5, 0.35));
    float3 Hues = 0.5 + 0.5 * cos(6.2832 * (Skin + float3(0.0, 0.33, 0.67)));
    Hues = lerp(dot(Hues, 0.3333), Hues, 0.62) * smoothstep(0.15, 0.85, frac(Swirl * 1.3) < 0.5 ? frac(Swirl * 1.3) * 2 : 2 - frac(Swirl * 1.3) * 2);
    float Lay = smoothstep(0.0, 0.45, Oil);
    Light = lerp(Light, Light * 0.10 + Hues * float3(0.016, 0.013, 0.020), Lay);
    Body = lerp(Body, float3(0.010, 0.009, 0.008) + Hues * 0.045, Lay);
    Rough = lerp(Rough, 0.09, Lay);
    Shine = lerp(Shine, 0.70, Lay);
}

// ---- Volt that runs over the water: a net of veins that wanders slowly. They never flicker
float Live = Lying.z;
if (Live > 0.001)
{
    float2 P = Place.xy + (Texture2DSampleLevel(Macro, MacroSampler, Place.xy / 120.0, 5.0).ra - 0.5) * 22.0;    // jagged
    float2 Slip = float2(0.043, -0.031) * Now;
    float One = Texture2DSampleLevel(Macro, MacroSampler, P / 430.0 + Slip, 4.5).r;
    float Two = Texture2DSampleLevel(Macro, MacroSampler, P / 510.0 - Slip.yx + 0.31, 4.5).g;
    // Separate the forked discharge from white ice and foam. A slow pulse travels along
    // the veins. The wide, low-energy halo stays visible between pulses and at the rim.
    float Thread = saturate(1 - abs(One + Two - 1));
    float Fork = saturate(1 - abs(One - Two));
    float Vein = max(pow(Thread, 32), 0.62 * pow(Fork, 40));
    float Halo = max(pow(Thread, 7), 0.54 * pow(Fork, 10));
    float Wave = 0.5 + 0.5 * sin(0.037 * P.x - 0.024 * P.y + (One + Two) * 5.0 - Now * 3.3);
    float Charge = smoothstep(0.0, 0.52, Live);
    Light = lerp(Light, Light * float3(0.51, 0.28, 0.68), Charge);
    Light += Charge * (float3(0.16, 0.018, 0.48) * (Halo + 0.08)
                    + float3(0.35, 0.125, 1.0) * Vein * (0.54 + 0.38 * Wave)
                    + float3(0.28, 0.50, 0.91) * pow(Vein, 4) * Wave);
    Body = lerp(Body, float3(0.07, 0.025, 0.17), 0.3 * Charge);
}
return Body;
"""

# ---------------------------------------------------------------- The wet ground

DAMP = """
float2 P = Place.xy;
float2 UV = (P - Window.xy) / max(Window.z, 1.0);
float2 Rim = min(UV, 1 - UV);
float Edge = saturate(min(Rim.x, Rim.y) * 14.0);
float4 Map = Texture2DSampleLevel(Shore, ShoreSampler, (P - Frame.xy) * Frame.zw, 0);
float Small = Texture2DSampleLevel(Macro, MacroSampler, P / 97.0 + 0.37, 1).b;
float Out = (Map.r - 0.5) * 400.0;
float Dry = 1 - smoothstep(10, 34, Out);                        // under the water itself there is nothing to do
float Wet = Awake > 0.5 ? Texture2DSampleLevel(State, StateSampler, UV, 0).b * smoothstep(0.0, 0.6, 1 - saturate((Map.r - 0.45) * 12)) : 0;
Wet = smoothstep(0.05, 0.75, Wet * (0.78 + 0.44 * Small));
float Band = BandOn * saturate(1 + (Out - Small * 26.0) / 46.0) * step(0.004, Map.r) * 0.70;
return saturate(max(Wet, Band)) * Dry * Edge * 0.66;
"""


def look_up(graph, name, texture, sort="SAMPLERTYPE_LinearColor"):
    return graph.picture_input(name, texture, sort)


def fill_step(graph):
    inputs = {"UV": graph.node("TextureCoordinate"),
              "State": look_up(graph, "State", "T_GloamMacro"), "Shore": look_up(graph, "Shore", "T_GloamMacro"),
              "Window": whole(graph, "Window", (0.0, 0.0, 2560.0, 256.0)), "Frame": whole(graph, "Frame", (0.0, 0.0, 0.0001, 0.0001)),
              "Shift": whole(graph, "Shift", NONE), "Laws": whole(graph, "Laws", (0.13, 0.98, 0.985, 0.998)),
              "Count": graph.scalar("Count", 0.0), "StepSeconds": graph.scalar("StepSeconds", 1.0 / 60.0)}
    names = ["Drop%d" % i for i in range(DROPS)]
    for name in names:
        inputs[name] = whole(graph, name, NONE)
    text = STEP.replace("DROPCOUNT", str(DROPS)).replace("DROPLIST", ", ".join(names))
    graph.out(graph.code("One step of the water", 3, text, inputs), "MP_EmissiveColor")


def whole(graph, name, value):
    """A vector parameter with all four numbers."""
    return graph.whole(graph.vector(name, value))


def fill_water(graph):
    place = graph.node("TruncateLWC", {"": graph.node("WorldPosition")})
    depth = graph.node("PixelDepth")
    now, awake = graph.scalar("Now", 0.0), graph.scalar("Awake", 0.0)
    frame, window = whole(graph, "Frame", (0.0, 0.0, 0.0001, 0.0001)), whole(graph, "Window", (0.0, 0.0, 2560.0, 256.0))
    murk, absorb = whole(graph, "Murk", (0.02, 0.085, 0.095, 0.02)), whole(graph, "Absorb", (3.2, 1.1, 0.95, 40.0))
    foam, move = whole(graph, "FoamTint", (0.6, 0.72, 0.7, 0.85)), whole(graph, "Move", (0.2, 20.0, 0.75, 0.0))
    deep, macro = whole(graph, "Deep", NONE), look_up(graph, "Macro", "T_GloamMacro")
    inputs = {"Place": place, "Depth": depth, "Now": now, "Awake": awake, "Frame": frame, "Window": window, "FoamTint": foam, "Move": move,
              "Deep": deep, "Macro": macro, "Shore": look_up(graph, "Shore", "T_GloamMacro"), "State": look_up(graph, "State", "T_GloamMacro"),
              "Skin": look_up(graph, "Skin", "T_Water_N", "SAMPLERTYPE_Normal"), "Lines": look_up(graph, "Lines", "T_Water_R")}
    names = ["Film%d" % i for i in range(FILMS)]
    for name in names:
        inputs[name] = whole(graph, name, NONE)
    text = SHAPE.replace("FILMCOUNT", str(FILMS)).replace("FILMLIST", ", ".join(names))
    shape = graph.code("Shape of the water", 1, text, inputs,
                       (("Normal", 3), ("Bend", 2), ("Foam", 1), ("Caustic", 1), ("Lying", 4), ("Water", 2)))

    by_share = pick(unreal.MaterialSceneAttributeInputMode, "OffsetFraction")
    straight = graph.node("SceneDepth")
    behind = graph.node("SceneDepth", {"": (shape, "Bend")}, InputMode=by_share)
    chosen = graph.code("Bend or not", 2, CHOOSE, {"Behind": behind, "Depth": depth, "Bend": (shape, "Bend")})
    scene = graph.node("SceneColor", {"": chosen}, InputMode=by_share)
    skin = graph.code("Colour of the water", 3, COMPOSE,
                      {"Scene": (scene, "RGB"), "Behind": behind, "Straight": straight, "Depth": depth, "Place": place, "Now": now,
                       "Normal": (shape, "Normal"), "Foam": (shape, "Foam"), "Caustic": (shape, "Caustic"), "Lying": (shape, "Lying"),
                       "Water": (shape, "Water"), "Murk": murk, "Absorb": absorb, "FoamTint": foam, "Move": move, "Deep": deep, "Macro": macro},
                      (("Light", 3), ("Rough", 1), ("Shine", 1)))
    graph.out(skin, "MP_BaseColor")
    graph.out((skin, "Light"), "MP_EmissiveColor")
    graph.out((skin, "Rough"), "MP_Roughness")
    graph.out((skin, "Shine"), "MP_Specular")
    graph.out(graph.node("Constant", R=0.0), "MP_Metallic")
    graph.out((shape, "Normal"), "MP_Normal")
    graph.out(shape, "MP_Opacity")


def fill_damp(graph):
    inputs = {"Place": graph.node("TruncateLWC", {"": graph.node("WorldPosition")}), "Awake": graph.scalar("Awake", 0.0),
              "BandOn": graph.scalar("Band", 0.0), "Frame": whole(graph, "Frame", (0.0, 0.0, 0.0001, 0.0001)),
              "Window": whole(graph, "Window", (0.0, 0.0, 2560.0, 256.0)), "Shore": look_up(graph, "Shore", "T_GloamMacro"),
              "State": look_up(graph, "State", "T_GloamMacro"), "Macro": look_up(graph, "Macro", "T_GloamMacro")}
    graph.out(graph.code("How wet the ground is", 1, DAMP, inputs), "MP_Opacity")
    graph.out(graph.node("Constant3Vector", Constant=unreal.LinearColor(0.010, 0.012, 0.014, 0.0)), "MP_BaseColor")
    graph.out(graph.node("Constant", R=0.05), "MP_Roughness")
    graph.out(graph.node("Constant", R=0.45), "MP_Specular")


def build(name, fill, uses=(), **settings):
    material = make_or_load(MATERIALS, name, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(material)
    for key, value in settings.items():
        material.set_editor_property(key, value)
    fill(Graph(material))
    for word in uses:
        MEL.set_base_material_usage(material, pick(unreal.MaterialUsage, word), True)
    errors = [str(e) for e in MEL.recompile_material(material)]
    need(not errors, "%s does not compile: %s" % (name, "; ".join(errors)))
    for word in uses:
        need(MEL.has_material_usage(material, pick(unreal.MaterialUsage, word)), "%s is not marked for %s" % (name, word))
    save(material)
    say("material " + name)


def main():
    lit, unlit = (pick(unreal.MaterialShadingModel, k) for k in ("MSM_DefaultLit", "MSM_Unlit"))
    clear, solid = (pick(unreal.BlendMode, k) for k in ("BLEND_Translucent", "BLEND_Opaque"))
    live_only = os.environ.get("GLOAM_LIVE_WATER_ONLY") == "1"
    if not live_only:
        build("M_GloamWaterStep", fill_step, BlendMode=solid, ShadingModel=unlit, bAllowNegativeEmissiveColor=True)
    build("M_GloamLiveWater", fill_water, ("MATUSAGE_InstancedStaticMeshes",), BlendMode=clear, ShadingModel=lit, TwoSided=False,
          bTangentSpaceNormal=False, bScreenSpaceReflections=True, bUseTranslucencyVertexFog=False,
          TranslucencyLightingMode=pick(unreal.TranslucencyLightingMode, "TLM_SurfacePerPixelLighting"),
          TranslucencyPass=pick(unreal.MaterialTranslucencyPass, "MTP_BeforeDOF"))      # everything that warns is drawn later, over it
    if not live_only:
        build("M_GloamDamp", fill_damp, MaterialDomain=pick(unreal.MaterialDomain, "MD_DeferredDecal"), BlendMode=clear, ShadingModel=lit)
    say("water materials are ready")


if __name__ == "__main__":
    main()
