"""Builds the effect materials in /Game/Fx. Everything is drawn by small shader functions, so there are no textures.

Run it through the gate (PowerShell):
  & C:\\Games\\Gloamdelve\\Tools\\unreal_gate.ps1 -Script C:\\Games\\Gloamdelve\\Tools\\ue_fx.py -Log C:\\path\\fx.log -More "-AllowCommandletRendering"

  M_FxMote   small particles, unlit. One instance is one particle; the vertex shader moves it.
  M_FxSmoke  the same motion, lit by the room: dust, smoke, steam.
  M_FxMark   flat shapes on the floor: shock rings, warnings, pools, scars, sweeps, the lock mark, the light under loot.
  M_FxBeam   a ribbon that crackles, and the beam above loot.
  M_FxBurst  one square that faces the camera: fire and smoke, a splash, forked light or a blow of dust.
  M_FxHaze   hot air: bends the picture behind it and draws nothing itself.

Parameter names and the order of the per-instance numbers are read by Source/Gloamdelve/Rules/GloamMotes.cpp and GloamFx.cpp.
Change them in both places. Safe to run again.
"""
import unreal

FOLDER = "/Game/Fx"
MEL = unreal.MaterialEditingLibrary

# ---------------------------------------------------------------- Shader code
# FXN_ is replaced by a different prefix for every node, because two nodes may not define the same function.

NOISE = """
float FXN_Sq(float x) { return x * x; }
float FXN_H1(float n) { return frac(sin(n * 12.9898) * 43758.5453); }
float2 FXN_H2(float2 p) { return frac(sin(float2(dot(p, float2(127.1, 311.7)), dot(p, float2(269.5, 183.3)))) * 43758.5453); }
float FXN_N(float2 p)
{
	float2 i = floor(p), f = frac(p);
	f = f * f * (3.0 - 2.0 * f);
	return lerp(lerp(FXN_H2(i).x, FXN_H2(i + float2(1, 0)).x, f.x), lerp(FXN_H2(i + float2(0, 1)).x, FXN_H2(i + float2(1, 1)).x, f.x), f.y);
}
float FXN_F(float2 p) { return FXN_N(p) * 0.52 + FXN_N(p * 2.13 + 7.1) * 0.29 + FXN_N(p * 4.31 + 3.7) * 0.19; }
// Distance to the nearest edge between cells: thin where cracks or caustics should be.
float FXN_Crack(float2 p, float Move)
{
	float2 i = floor(p), f = frac(p);
	float a = 8.0, b = 8.0;
	for (int y = -1; y <= 1; ++y)
	{
		for (int x = -1; x <= 1; ++x)
		{
			float2 h = FXN_H2(i + float2(x, y));
			h = 0.5 + 0.42 * sin(Move + 6.2831 * h);
			float d = length(float2(x, y) + h - f);
			if (d < a) { b = a; a = d; } else if (d < b) { b = d; }
		}
	}
	return b - a;
}
// The same net pulled out of shape, so that water does not look like a honeycomb.
float FXN_Web(float2 p, float Move)
{
	float2 q = p + (float2(FXN_N(p * 1.3 + Move * 0.15), FXN_N(p * 1.3 + 9.7 - Move * 0.12)) - 0.5) * 1.5;
	return FXN_Crack(q, Move);
}
"""

# Where a particle is and how it is turned. Data (per instance): A = birth, life, seed; V = velocity; Size.
# In weather the same slots are A = place in the box (x, y), seed; V.x = height in the box, V.y = pace.
MOTION = """
struct FXN_Mote { float3 P; float3 R; float3 U; float Size; float Long; float Age; float Edge; float Shade; };
FXN_Mote FXN_Move(float3 C, float Now, float3 A, float3 V, float Size, float4 Motion, float4 Look, float4 More, float4 Box, float3 Drift, float3 Focus)
{
	FXN_Mote M;
	float Seed = A.z;
	float Mode = More.x;
	float3 Vel = V;
	float T = Now;
	M.Size = Size;
	M.Edge = 1.0;
	bool bFlat = false;
	if (Mode < 0.5)
	{
		// A burst: thrown, slowed by the air, pulled down.
		T = Now - A.x;
		M.Age = T / max(A.y, 0.01);
		if (T < 0.0 || M.Age >= 1.0) { M.Edge = 0.0; M.Age = 0.0; }
		float Drag = max(Motion.y, 0.02);
		float E = exp(-Drag * T);
		float3 Term = float3(0, 0, Motion.x / Drag);
		M.P = C + (V + Term) * (1.0 - E) / Drag - Term * T;
		Vel = (V + Term) * E - Term;
		M.P += Motion.z * saturate(T * 1.5) * float3(sin(T * 2.1 + Seed * 40.0) - sin(Seed * 40.0), cos(T * 1.7 + Seed * 70.0) - cos(Seed * 70.0), 0.5 * sin(T * 1.3 + Seed * 90.0));
		if (Motion.w >= 0.0 && M.P.z < Motion.w)
		{
			float Under = Motion.w - M.P.z;
			M.P.z = Motion.w + max(0.0, Under * 0.4 * (1.0 - Under / 70.0));     // one small hop, then it lies still
			Vel = float3(Vel.xy * 0.3, 0.0);
		}
		M.Size *= lerp(1.0, Look.y, 1.0 - (1.0 - M.Age) * (1.0 - M.Age));
		M.Edge *= saturate(M.Age / max(More.w, 0.001)) * saturate((1.0 - M.Age) / max(More.z, 0.001));
	}
	else if (Mode < 1.5 || Mode > 3.5)
	{
		// Drifts through a box that follows the view. A particle keeps its place in the world and wraps at the far side.
		float3 Rel = float3(A.x * Box.x, A.y * Box.x, V.x * Box.y) + Drift * Now * V.y;
		Rel.xy += Motion.z * float2(sin(Now * 0.43 * V.y + Seed * 40.0), cos(Now * 0.37 * V.y + Seed * 70.0));
		float2 W = frac((Rel.xy - Focus.xy) / Box.x + 0.5);
		float H = frac(Rel.z / max(Box.y, 1.0));
		M.P = float3(Focus.xy + (W - 0.5) * Box.x, Box.z + H * Box.y);
		float2 Out = abs(W - 0.5);
		M.Edge = 1.0 - smoothstep(0.38, 0.5, max(Out.x, Out.y));
		Vel = Drift;
		M.Age = frac(Now * Box.w * V.y + Seed * 7.3);
		if (Mode > 3.5) { bFlat = true; M.P.z = Box.z; M.Edge *= sin(M.Age * 3.14159); }
		else { M.Edge *= smoothstep(0.0, 0.12, H) * (1.0 - smoothstep(0.85, 1.0, H)); }
	}
	else
	{
		// Drops that fall now and then (2), and the rings they make on the floor (3). Both work out the same place.
		float Beat = Now * Box.w * V.y + Seed * 17.0;
		float Turn = floor(Beat);
		float Part = frac(Beat);
		float2 Spot = FXN_H2(float2(Turn * 0.71 + Seed * 31.0, Seed * 57.0 + Turn * 0.13));
		float2 W = frac(Spot - Focus.xy / Box.x + 0.5);
		M.P = float3(Focus.xy + (W - 0.5) * Box.x, Box.z);
		float2 Out = abs(W - 0.5);
		M.Edge = 1.0 - smoothstep(0.38, 0.5, max(Out.x, Out.y));
		if (Mode < 2.5)
		{
			float Fall = Part / 0.30;
			M.P.z += Box.y * (1.0 - Fall * Fall);
			M.Edge *= Fall < 1.0 ? saturate(Fall * 6.0) : 0.0;
			M.Age = saturate(Fall);
			Vel = float3(0, 0, -900.0);
		}
		else
		{
			float Grow = (Part - 0.30) / 0.30;
			bFlat = true;
			M.Edge *= Grow > 0.0 && Grow < 1.0 ? 1.0 - Grow : 0.0;
			M.Age = saturate(Grow);
			M.Size *= 0.15 + Grow;
		}
	}

	float3 Right = ResolvedView.ViewRight, Up = ResolvedView.ViewUp, Ahead = ResolvedView.ViewForward;
	M.Long = 1.0;
	M.Shade = 1.0;
	if (bFlat)
	{
		float S0, C0;
		sincos(Seed * 6.2831, S0, C0);
		M.R = float3(C0, S0, 0);
		M.U = float3(-S0, C0, 0);
	}
	else if (Look.z > 0.0)
	{
		float3 Way = Vel - Ahead * dot(Vel, Ahead);
		float Speed = length(Way);
		M.U = Speed > 1.0 ? Way / Speed : Up;
		M.R = normalize(cross(M.U, Ahead));
		M.Long = 1.0 + Look.z * min(Speed, 1400.0) / 300.0;
	}
	else if (Look.w > 0.0)
	{
		// Leaves, chips and feathers turn over as they go, and catch the light when they face it.
		float3 Axis = normalize(float3(FXN_H1(Seed * 31.0), FXN_H1(Seed * 57.0), FXN_H1(Seed * 83.0)) - 0.5 + float3(0, 0, 0.01));
		float Slow = Mode < 0.5 ? (1.0 - exp(-1.6 * T)) / 1.6 : T;
		float S1, C1;
		sincos(Seed * 6.2831 + Slow * Look.w * (FXN_H1(Seed * 19.0) - 0.5) * 2.0, S1, C1);
		float3 X = float3(1, 0, 0), Y = float3(0, 1, 0);
		M.R = X * C1 + cross(Axis, X) * S1 + Axis * dot(Axis, X) * (1.0 - C1);
		M.U = Y * C1 + cross(Axis, Y) * S1 + Axis * dot(Axis, Y) * (1.0 - C1);
		M.Shade = 0.35 + 0.75 * abs(dot(cross(M.R, M.U), normalize(float3(-0.35, -0.2, 0.9))));
	}
	else
	{
		float S2, C2;
		sincos(Seed * 6.2831 + T * (Seed - 0.5) * 0.9, S2, C2);
		M.R = Right * C2 + Up * S2;
		M.U = Up * C2 - Right * S2;
	}
	return M;
}
"""

MOVE_CALL = "FXN_Mote M = FXN_Move(C, Now, A, V, Size, Motion, Look, More, Box, Drift, Focus);\n"

# The mesh is a cube so that each instance has real bounds; only its top face is used and the rest folds away.
OFFSET = MOVE_CALL + """
if (N.z < 0.5 || M.Edge <= 0.0 || M.Size <= 0.0) { return C - Here; }
float2 Corner = (UV - 0.5) * 2.0;
return M.P + (M.R * Corner.x + M.U * Corner.y * M.Long) * M.Size - Here;
"""

CARRY = MOVE_CALL + "return float4(M.Edge, M.Age, A.z, M.Shade);\n"

# Draws one particle. Returns colour already multiplied by its cover, and the cover in the last number.
MOTE_SKIN = """
float2 p = (UV - 0.5) * 2.0;
float r = length(p);
float Edge = I.x, Age = I.y, Seed = I.z;
float3 Col = (Glow > 2.0 ? pow(max(Tint, 0.001), 1.5) : Tint) * I.w;     // bright ones start deeper, the film curve washes them out
float a = 0.0;
float Hot = 0.0;
int Kind = (int)(Shape + 0.5);
if (Kind == 0) { a = exp(-r * r * 4.5) * (1.0 - smoothstep(0.75, 1.0, r)); Hot = exp(-r * r * 26.0); }
else if (Kind == 1)
{
	float Taper = saturate((p.y + 1.0) * 0.62);
	float w = abs(p.x) / max(0.10 + 0.42 * Taper, 0.02);
	a = exp(-w * w * 3.2) * Taper * Taper * (1.0 - smoothstep(0.70, 1.0, p.y)) * 1.6;
	Hot = exp(-w * w * 14.0) * Taper * (1.0 - smoothstep(0.55, 0.95, p.y));
}
else if (Kind == 3)
{
	a = 1.0 - smoothstep(0.62, 0.78, r);
	Hot = exp(-dot(p - float2(-0.25, 0.3), p - float2(-0.25, 0.3)) * 22.0);
	Col *= 0.35 + 0.65 * smoothstep(0.2, 0.75, r);
}
else if (Kind == 4)
{
	float Skin = (r - 0.72) / 0.10;
	a = exp(-Skin * Skin) * (0.55 + 0.45 * saturate(-p.x + p.y)) + 0.06 * (r < 0.72 ? 1.0 : 0.0);
	Hot = exp(-dot(p - float2(-0.35, 0.38), p - float2(-0.35, 0.38)) * 40.0);
}
else if (Kind == 5)
{
	float Star = exp(-abs(p.x) * 18.0 - abs(p.y) * 2.6) + exp(-abs(p.y) * 18.0 - abs(p.x) * 2.6);
	a = (Star * 0.8 + exp(-r * r * 16.0)) * (1.0 - smoothstep(0.7, 1.0, r)) * (0.35 + 0.65 * abs(sin(Age * 14.0 + Seed * 30.0)));
	Hot = exp(-r * r * 60.0);
}
else if (Kind == 6)
{
	float An = atan2(p.y, p.x);
	float Rim = 0.62 + 0.17 * sin(An * 3.0 + Seed * 30.0) + 0.12 * sin(An * 5.0 + Seed * 71.0);
	a = 1.0 - smoothstep(Rim - 0.05, Rim, r);
	Col *= 0.65 + 0.6 * FXN_N(p * 2.5 + Seed * 40.0);
}
else if (Kind == 7)
{
	float w = 0.20 * (1.0 - abs(p.y)) + 0.05 * sin(p.y * 9.0 + Seed * 20.0) * (1.0 - abs(p.y));
	a = 1.0 - smoothstep(w - 0.04, w, abs(p.x));
	Col *= 0.6 + 0.6 * FXN_N(float2(p.x * 14.0, p.y * 1.5 + Seed * 9.0));
}
else if (Kind == 8)
{
	float Bend = p.x + 0.18 * p.y * p.y - 0.09;
	float w = 0.34 * sqrt(saturate(1.0 - p.y * p.y)) * (0.7 + 0.3 * p.y);
	a = (1.0 - smoothstep(w - 0.06, w, abs(Bend))) * (0.55 + 0.45 * sin(p.y * 34.0 + abs(Bend) * 30.0));
	a = max(a, 1.0 - smoothstep(0.015, 0.05, abs(Bend)));
}
else if (Kind == 9)
{
	float Bend = p.x + 0.12 * sin(p.y * 3.0 + Seed * 6.0);
	float w = 0.44 * (1.0 - p.y * p.y) * (0.75 - 0.25 * p.y);
	a = 1.0 - smoothstep(w - 0.05, w, abs(Bend));
	Col *= 0.55 + 0.45 * smoothstep(0.0, 0.10, abs(Bend)) + 0.25 * sin(p.y * 22.0 - abs(Bend) * 18.0);
}
else if (Kind == 10)
{
	a = exp(-r * r * 9.0) + 0.7 * (exp(-abs(p.x) * 24.0 - abs(p.y) * 3.0) + exp(-abs(p.y) * 24.0 - abs(p.x) * 3.0));
	a *= 1.0 - smoothstep(0.7, 1.0, r);
	Hot = exp(-r * r * 45.0);
}
else if (Kind == 11)
{
	float w = (r - 0.86) / 0.07, w2 = (r - 0.55) / 0.06;
	a = exp(-w * w) + 0.45 * exp(-w2 * w2);
}
else if (Kind == 13)
{
	// A page: a bent sheet with lines of writing nobody can read.
	float2 b = float2(p.x + 0.10 * sin(p.y * 2.6 + Seed * 9.0), p.y);
	float Cut = 0.03 * FXN_N(float2(p.y * 9.0 + Seed * 13.0, Seed * 5.0));
	a = (1.0 - smoothstep(0.58 - Cut, 0.62 - Cut, abs(b.x))) * (1.0 - smoothstep(0.80, 0.84, abs(b.y)));
	float Row = step(0.52, frac(b.y * 6.5 + 0.2)) * step(abs(b.x), 0.44) * step(abs(b.y), 0.66) * step(0.30, FXN_N(float2(b.x * 11.0 + Seed * 31.0, floor(b.y * 6.5 + 0.2) * 7.3)));
	Col *= (0.80 + 0.30 * sin(b.x * 2.2 + Seed * 6.0)) * (1.0 - 0.55 * Row);
}
else if (Kind == 14)
{
	// Frost: a flake with six arms.
	float An = atan2(p.y, p.x) / 6.2831 * 6.0;
	float Off = abs(frac(An) - 0.5) * 6.2831 / 6.0;                   // 0 in the middle of an arm
	float Far = r * cos(Off), Aside = r * sin(Off);
	float Arm = exp(-FXN_Sq(Aside / 0.055)) * (1.0 - smoothstep(0.82, 0.95, Far));
	float Barb = exp(-FXN_Sq((Aside - abs(frac(Far * 3.6 + Seed) - 0.5) * 0.34) / 0.05)) * smoothstep(0.18, 0.35, Far) * (1.0 - smoothstep(0.62, 0.80, Far));
	a = saturate(Arm + 0.7 * Barb + exp(-r * r * 22.0));
	Hot = exp(-r * r * 30.0) * 0.6;
}
else if (Kind == 15)
{
	// Ash: a thin torn flake whose edge still glows while it is young.
	float An = atan2(p.y, p.x);
	float Rim = 0.56 + 0.20 * sin(An * 2.0 + Seed * 30.0) + 0.16 * FXN_N(p * 3.0 + Seed * 50.0);
	a = 1.0 - smoothstep(Rim - 0.10, Rim, r);
	float Ember = smoothstep(Rim - 0.30, Rim - 0.05, r) * saturate(1.0 - Age * 2.4);
	Col = Col * (0.6 + 0.7 * FXN_N(p * 4.0 + Seed * 17.0)) + float3(3.4, 0.95, 0.16) * Ember;
}
else if (Kind == 16)
{
	// Coal: a dark lump with heat in its cracks, which goes out.
	float An = atan2(p.y, p.x);
	float Rim = 0.66 + 0.13 * sin(An * 3.0 + Seed * 30.0) + 0.09 * sin(An * 5.0 + Seed * 71.0);
	a = 1.0 - smoothstep(Rim - 0.05, Rim, r);
	float Heat = saturate(1.15 - Age * 1.25);
	float Split = 1.0 - smoothstep(0.03, 0.30, FXN_Crack(p * 1.9 + Seed * 23.0, 0.0));
	Col = Col * (0.5 + 0.6 * FXN_N(p * 3.0 + Seed * 40.0)) + float3(4.6, 1.15, 0.16) * (Split + 0.25) * Heat * Heat;
}
else if (Kind == 12)
{
	float Web = 1.0 - smoothstep(0.02, 0.30, FXN_Crack(p * 5.5 + Seed * 17.0 + 0.25 * sin(p.yx * 7.0 + Now * 0.7), Now * 0.9 + Seed * 6.0));
	a = Web * Web * (1.0 - smoothstep(0.35, 1.0, r));
}
else
{
	float Cloud = FXN_F(p * 1.6 + Seed * 23.0 + float2(0.0, -Age * 0.8));
	a = smoothstep(0.20 + 0.45 * Age, 0.95, Cloud + 0.62 * (1.0 - r * r)) * (1.0 - smoothstep(0.6, 1.0, r));
}
a = saturate(a) * Edge * Soft;
float3 Light = (Col + (0.6 * Col + 0.4 * max(Col.x, max(Col.y, Col.z))) * Hot * 1.6) * Glow;
return float4(Light * a, a * Body);
"""

# Colour share (x), cover (y) and inner heat (z) of a puff.
SMOKE_SKIN = """
float2 p = (UV - 0.5) * 2.0;
float r2 = dot(p, p);
float Age = I.y, Seed = I.z;
float2 q = p * 1.35 + Seed * 23.0 + float2(0.0, -Age * 0.9);
float Warp = FXN_N(q * 1.7 + 4.0);
float Cloud = FXN_F(q + Warp * 0.55);
float Up = FXN_F(q + Warp * 0.55 + float2(-0.12, 0.16));
float a = smoothstep(0.18 + 0.50 * Age, 1.02, Cloud * 0.95 + 0.60 * (1.0 - r2)) * (1.0 - smoothstep(0.45, 1.0, r2));
float Shade = saturate(0.62 + (Cloud - Up) * 3.2) * (0.75 + 0.25 * p.y);
float Heat = pow(saturate(1.0 - Age * 1.8), 3.0) * saturate(Cloud * 1.6 - 0.35) * (1.0 - r2);
return float3(0.35 + 0.75 * Shade, saturate(a) * I.x * Soft * Cover, saturate(Heat));
"""

# Flat shapes. The quad is 1.2 times as wide as the shape, so there is room for a glow outside the edge.
# Params: Shape, Part (0..1), Seed, Element. Extra: aspect (length / width), half angle of a sweep, spare, 1 = needs no floor below.
MARK_SKIN = """
float2 p = (UV - 0.5) * 2.4;
float r = length(p);
float An = atan2(p.y, p.x);
int Kind = (int)(Params.x + 0.5);
int Element = (int)(Params.w + 0.5);
float Part = Params.y, Seed = Params.z;
float3 Col = pow(max(Tint.rgb, 0.001), 1.7);     // the film curve washes bright colours out, so they start deeper
float3 Light = 0;
float Dark = 0;
float2 Dir = p / max(r, 0.001);
float3 White = Element == 1 ? float3(1.0, 0.66, 0.24) : float3(1, 1, 1);     // the hottest part of fire is yellow
if (Kind == 0)
{
	// Shock ring. Its front stands at 0.97, whatever it is made of.
	float Torn = FXN_F(Dir * 3.2 + Seed * 9.0 + Part * 1.5);
	float Wake = smoothstep(0.35, 0.97, r) * step(r, 0.97);
	float Halo = exp(-abs(r - 0.97) * 14.0) * 0.24;
	float Front, More;
	if (Element == 1)
	{
		// Fire: tongues that lick over the edge, cinders behind them.
		float Tongue = FXN_F(Dir * 6.5 + Seed * 5.0 - Part * 2.5);
		float Edge = 0.80 + 0.36 * Tongue;
		Front = smoothstep(Edge - 0.24, Edge - 0.05, r) * (1.0 - smoothstep(Edge - 0.04, Edge + 0.03, r)) * (0.35 + 1.2 * Tongue);
		More = smoothstep(0.56, 0.80, FXN_F(p * 5.5 + Seed * 11.0 - Dir * Part * 4.0)) * Wake * 1.1;
		Dark = Wake * 0.24;
	}
	else if (Element == 2)
	{
		// Water: a round crest, foam that stays behind, a second small wave.
		Front = exp(-FXN_Sq((r - 0.945 + 0.03 * Torn) / 0.040)) * (0.55 + 0.7 * Torn);
		float Foam = 1.0 - smoothstep(0.02, 0.20, FXN_Web(p * 5.0 + Seed * 7.0, Now * 1.8));
		More = Foam * smoothstep(0.50, 0.95, r) * step(r, 0.95) * 0.75 + exp(-FXN_Sq((r - 0.70) / 0.022)) * 0.5 * Torn;
		Dark = Wake * 0.24;
	}
	else if (Element == 3)
	{
		// Volt: the front is a wire that jumps, with forks behind it.
		float Beat = floor(Now * 24.0);
		float Jag = (FXN_N(Dir * 8.0 + Beat * 1.7) - 0.5) * 0.15 + (FXN_N(Dir * 23.0 + Beat * 3.1) - 0.5) * 0.08;
		float Jag2 = (FXN_N(Dir * 7.0 + Beat * 2.3 + 40.0) - 0.5) * 0.24;
		float d = abs(r - 0.95 - Jag), d2 = abs(r - 0.92 - Jag2);
		Front = exp(-FXN_Sq(d / 0.014)) * 1.25 + exp(-d * 24.0) * 0.30 + exp(-FXN_Sq(d2 / 0.010)) * 0.6;
		float Fork = FXN_N(Dir * 12.0 + Beat * 0.9 + r * 0.8);
		More = Fork * Fork * Fork * Fork * Fork * 2.0 * smoothstep(0.35, 0.92, r) * step(r, 0.95);
		Dark = Wake * 0.10;
	}
	else
	{
		// Force: a thin torn line, dust drawn along in streaks, spokes ahead of it.
		Front = exp(-FXN_Sq((r - 0.97) / (0.016 + 0.026 * Torn))) * (0.55 + 0.8 * Torn);
		float Streak = FXN_N(Dir * 17.0 + Seed * 5.0);
		More = smoothstep(0.45, 0.85, FXN_F(Dir * 9.0 + r * 1.5 - Part * 2.0 + Seed * 11.0)) * Wake * 0.6 + pow(Streak, 5.0) * smoothstep(0.65, 1.0, r) * (1.0 - smoothstep(1.0, 1.18, r)) * 1.6;
		Dark = Wake * 0.12;
	}
	Light = Col * (Front * 1.5 + More * 0.75 + Halo) + White * min(Front * Front, 1.0) * 0.28;
}
else if (Kind == 1)
{
	// Warning circle: the full reach at once, and a front that arrives with the blow. It reads on any floor, orange ones
	// too, because the floor under it goes dark first and the rim is a pale line between two dark ones.
	float Inside = 1.0 - smoothstep(0.985, 1.0, r);
	float Rim = smoothstep(0.930, 0.945, r) * Inside;
	float Pale = exp(-FXN_Sq((r - 0.968) / 0.012));
	float Outer = exp(-max(r - 1.0, 0.0) * 20.0) * step(1.0, r) * 0.35;
	float Moat = (1.0 - smoothstep(1.02, 1.13, r)) * step(1.0, r);
	float Fill = (1.0 - smoothstep(Part - 0.015, Part, r)) * Inside;
	float Front = exp(-FXN_Sq((r - Part) / 0.026)) * Inside;
	float Teeth = smoothstep(0.78, 0.82, r) * smoothstep(0.92, 0.90, r) * step(0.55, frac((An + Now * 0.5) * 24.0 / 6.2831));
	float Late = smoothstep(0.80, 1.0, Part);
	float Hatch = smoothstep(0.42, 0.50, abs(frac((p.x - p.y) * 3.5 - Now * 0.35) - 0.5)) * Fill;
	Light = Col * (Rim * 2.3 + Outer + Fill * (0.30 + 0.45 * Late) + Front * 1.3 + Teeth * 1.0 + Hatch * 0.35) + float3(1.0, 0.80, 0.76) * (Pale * (0.75 + 0.5 * Late) + Front * 0.22);
	Dark = max(Inside * 0.66 * (1.0 - 0.35 * Late), Moat * 0.60);
}
else if (Kind == 2)
{
	// Warning line: x runs from the attacker to the end. Arrow marks move the way the blow will go.
	float x = p.x * 0.5 + 0.5, y = p.y;
	float InX = smoothstep(0.0, 0.006, x) * (1.0 - smoothstep(0.994, 1.0, x));
	float Inside = InX * (1.0 - smoothstep(0.96, 1.0, abs(y)));
	float Side = smoothstep(0.80, 0.86, abs(y)) * Inside;
	float Pale = exp(-FXN_Sq((abs(y) - 0.91) / 0.035)) * InX;
	float Moat = (1.0 - smoothstep(1.02, 1.18, abs(y))) * step(0.98, abs(y)) * InX;
	float Fill = (1.0 - smoothstep(Part - 0.01, Part, x)) * Inside;
	float Tip = exp(-abs(x - Part) * Extra.x * 4.0) * Inside;
	float Arrow = frac(x * Extra.x * 0.55 + abs(y) * 0.38 - Now * 1.1);
	Arrow = smoothstep(0.62, 0.68, Arrow) * (1.0 - smoothstep(0.90, 0.96, Arrow)) * step(abs(y), 0.70) * Inside;
	float Late = smoothstep(0.80, 1.0, Part);
	Light = Col * (Side * 2.1 + Fill * (0.30 + 0.45 * Late) + Tip * 1.2 + Arrow * 0.9) + float3(1.0, 0.80, 0.76) * (Pale * (0.65 + 0.5 * Late) + Tip * 0.20);
	Dark = max(Inside * 0.64 * (1.0 - 0.35 * Late), Moat * 0.55);
}
else if (Kind == 3)
{
	// Pools: each element moves in its own way.
	float Wobble = 0.03 * sin(An * 5.0 + Now * 0.9 + Seed * 9.0) + 0.025 * sin(An * 9.0 - Now * 0.7);
	float Inside = 1.0 - smoothstep(0.96 + Wobble, 1.0 + Wobble, r);
	float w = (r - 0.96 - Wobble) / 0.030;
	float Rim = exp(-w * w);
	if (Element == 1)
	{
		// Burning ground: embers in the cracks, and flames that lean away from the camera, so they seem to stand up.
		float Hot = 1.0 - smoothstep(0.03, 0.26, FXN_Web(p * 3.0 + Seed * 13.0, Now * 0.35));
		float Flare = FXN_F(p * 2.6 + float2(Seed * 7.0, -Now * 0.55));
		float2 Tall2 = float2(dot(p, float2(-0.7071, 0.7071)), dot(p, float2(0.7071, 0.7071)));
		float Fire = 0.0, Warm = 0.0;
		for (int k = 0; k < 3; ++k)
		{
			float Cell = 0.46 - 0.10 * k;
			float2 Shift = k * 3.3 + Seed * 7.0;
			float2 g = Tall2 / Cell + Shift;
			for (int j = 0; j < 6; ++j)
			{
				float2 i = floor(g) - float2(j % 2 == 0 ? 0.0 : (frac(g.x) > 0.5 ? -1.0 : 1.0), (float)(j / 2));
				float2 h = FXN_H2(i + k * 17.0);
				float2 Foot = i + float2(0.2 + 0.6 * h.x, 0.15 + 0.4 * h.y);
				if (frac(h.x * 7.3 + h.y * 3.1) > 0.62 || length((Foot - Shift) * Cell) > 0.86) { continue; }
				float2 d = g - Foot;
				float Live = frac(Now * (0.8 + 0.7 * h.y) + h.x * 7.0);
				float High = (0.9 + 1.2 * h.x) * saturate(Live * 5.0);
				float y = d.y / High;
				if (y < -0.12 || y > 1.0) { continue; }
				float Bend = d.x - (0.16 * sin(Now * 7.0 + h.x * 40.0 - d.y * 5.0) + 0.10 * sin(Now * 11.0 + h.y * 60.0 - d.y * 9.0)) * max(y, 0.0);
				float Wide = 0.30 * pow(1.0 - max(y, 0.0), 0.8) * smoothstep(-0.12, 0.22, y) + 0.002;
				float Eaten = FXN_N(float2(d.x * 6.0 + h.x * 30.0, d.y * 3.0 - Now * 4.0));
				float One = saturate(1.15 - abs(Bend) / Wide) * saturate(1.5 - y * 1.1 - Eaten * 0.75) * (1.0 - smoothstep(0.70, 1.0, Live));
				Fire = max(Fire, One);
				Warm = max(Warm, One * (1.0 - 0.8 * max(y, 0.0)));
			}
		}
		Light = (Col * Hot * (0.5 + 1.0 * Flare) + Col * smoothstep(0.45, 0.85, Flare) * 0.30) * Inside + Col * Rim * 0.7;
		float Seen = smoothstep(0.10, 0.45, Fire);
		Light = lerp(Light, Col * float3(1.0, 0.75, 0.6) * lerp(0.35, 2.0, saturate(Fire * 1.1)) + float3(1.0, 0.55, 0.14) * pow(saturate(Warm * 1.05), 5.0) * 1.2, Seen);
		Dark = max(0.66 * Inside, Seen * 0.60);
	}
	else if (Element == 2)
	{
		// Freezing ground: clear dark water in the middle, ice that grows in from the rim in ferns.
		float Grown = saturate(0.62 + 0.10 * sin(Now * 0.7 + Seed * 9.0));
		float Iced = smoothstep(1.0 - Grown - 0.10, 1.0 - Grown + 0.32, r + 0.35 * (FXN_F(p * 3.0 + Seed * 5.0) - 0.5));
		float Web = 1.0 - smoothstep(0.02, 0.24, FXN_Web(p * 2.6 + Seed * 13.0, Now * 1.1));
		float Waves = pow(0.5 + 0.5 * sin(r * 16.0 - Now * 2.6 + 2.0 * FXN_N(p * 2.0 + Now * 0.2)), 6.0);
		float Plate = 1.0 - smoothstep(0.02, 0.10, FXN_Crack(p * 3.1 + Seed * 23.0, 0.0));
		float Fern = 1.0 - smoothstep(0.02, 0.16, FXN_Crack(float2(An * 7.0, r * 4.0) + 0.6 * FXN_N(p * 9.0), 0.0));
		Light = Col * (0.16 + Web * 0.60 + Waves * 0.30 * r) * (1.0 - 0.8 * Iced);
		Light += (Col * 0.45 + 0.10) * Iced * (0.35 + 0.9 * Plate + 0.7 * Fern);
		Light = Light * Inside + (Col + 0.12) * Rim * 1.2;
		Dark = lerp(0.46, 0.62, Iced) * Inside;
	}
	else if (Element == 3)
	{
		float2 q = p * 2.4 + Seed * 13.0;
		float Beat = floor(Now * 9.0);
		float Bolt = 1.0 - smoothstep(0.0, 0.045, abs(FXN_F(q + Beat * 3.7) - 0.5));
		// Now and then a longer arc runs from the middle to the rim.
		float Aim = FXN_H1(floor(Now * 5.0) + Seed * 31.0) * 6.2831;
		float2 Way = float2(cos(Aim), sin(Aim));
		float Off = dot(p, float2(-Way.y, Way.x)) - (FXN_N(float2(dot(p, Way) * 6.0, Beat * 1.3)) - 0.5) * 0.30 * saturate(r * 3.0);
		float Leap = exp(-FXN_Sq(Off / 0.018)) * step(0.0, dot(p, Way)) * step(frac(Now * 5.0), 0.55);
		Light = (Col * (0.14 + Bolt * 1.9 + Leap * 2.4) + Leap * 0.35) * Inside + Col * Rim * 1.5;
		Dark = 0.36 * Inside;
	}
	else
	{
		float s1, c1;
		sincos(r * 2.4 - Now * 0.8, s1, c1);                          // dust that turns with the middle ahead of the rim
		float2 q = float2(p.x * c1 - p.y * s1, p.x * s1 + p.y * c1);
		float Swirl = smoothstep(0.48, 0.78, FXN_F(q * float2(2.0, 5.5) + Seed * 11.0)) * smoothstep(0.05, 0.4, r);
		Light = Col * (0.10 + Swirl * 0.60) * Inside + Col * Rim * 1.5;
		Dark = 0.24 * Inside;
	}
}
else if (Kind == 4)
{
	// Scars fade slowly. Part 0 is fresh.
	float Ragged = 0.70 + 0.26 * FXN_F(float2(An * 1.6 + Seed * 21.0, Seed * 5.0)) + 0.10 * FXN_N(float2(An * 9.0, Seed * 3.0));
	float Inside = 1.0 - smoothstep(Ragged - 0.22, Ragged, r);
	float Cracks = 1.0 - smoothstep(0.02, 0.11, FXN_Web(p * (Element == 2 ? 2.0 : 2.7) + Seed * 19.0, 0.0));
	float Spokes = 0.0;
	for (int b = 0; b < 6 && Element == 3; ++b)
	{
		float Aim = (b + 0.8 * FXN_H1(b * 3.1 + Seed * 50.0)) * 1.0472;
		float2 Way = float2(cos(Aim), sin(Aim));
		float x = dot(p, Way);
		float Bend = ((FXN_N(float2(x * 5.0 + b * 9.0, Seed * 40.0)) - 0.5) * 0.45 + (FXN_N(float2(x * 14.0 + b * 5.0, Seed * 70.0)) - 0.5) * 0.14) * saturate(x * 3.0);
		float Far = 0.55 + 0.45 * FXN_H1(b * 7.7 + Seed * 20.0);
		float d = dot(p, float2(-Way.y, Way.x)) - Bend;
		float d2 = d - (x - Far * 0.4) * (b % 2 == 0 ? 0.6 : -0.6) * step(Far * 0.4, x);
		float On = step(0.0, x) * (1.0 - smoothstep(Far * 0.7, Far, x));
		Spokes = max(Spokes, On * max(exp(-FXN_Sq(d / (0.030 - 0.018 * x))), 0.7 * exp(-FXN_Sq(d2 / 0.014))));
	}
	float Stay = 1.0 - smoothstep(0.55, 1.0, Part);
	float Fresh = pow(saturate(1.0 - Part * 1.7), 2.0);
	if (Element == 1) { Dark = Inside * (0.72 + 0.2 * Cracks); Light = Col * Cracks * Inside * Fresh * 2.6; }
	else if (Element == 2) { Dark = Inside * 0.42; Light = Col * smoothstep(0.55, 0.8, FXN_F(p * 4.0 + Seed)) * Inside * Fresh * 0.5; }
	else if (Element == 3) { Dark = max(Spokes, Inside * 0.35) * 0.7; Light = Col * Spokes * Fresh * 2.4; }
	else { Dark = max(Cracks * Inside * 0.85, Inside * 0.16); Light = Col * Cracks * Inside * Fresh * 0.9; }
	Dark *= Stay;
}
else if (Kind == 5)
{
	// A melee sweep: a crescent, fat in the middle and thin at both ends, drawn by a bright edge that runs ahead.
	float Half = Extra.y;
	float Turn = (An + Half) / max(2.0 * Half, 0.01);          // 0..1 across the sector
	float On = step(0.0, Turn) * step(Turn, 1.0);
	float Behind = Part * 1.45 - Turn;
	float Trail = On * step(0.0, Behind) * exp(-max(Behind, 0.0) * 3.4);
	float Fat = pow(saturate(sin(saturate(Turn) * 3.14159)), 0.55);
	float Inner = lerp(0.93, 0.40, Fat);
	float Lick = 0.0, Hair, Core = 0.0;
	if (Element == 1)
	{
		Hair = 0.25 + 1.3 * smoothstep(0.30, 0.75, FXN_F(float2(r * 6.0 - Behind * 5.0, Turn * 9.0 + Seed * 9.0)));
		Lick = 0.16 * FXN_F(float2(Turn * 16.0 + Seed * 5.0, Behind * 5.0)) * saturate(Behind * 4.0);
		Dark = 0.34;
	}
	else if (Element == 2)
	{
		float Foam = 1.0 - smoothstep(0.02, 0.22, FXN_Web(float2(r * 8.0 + Behind * 2.0, Turn * Half * 3.2) + Seed * 11.0, Now * 2.0));
		Hair = 0.25 + 0.55 * Foam + 0.75 * FXN_N(float2(r * 22.0 + Seed * 7.0, Turn * 2.0));
		Dark = 0.30;
	}
	else if (Element == 3)
	{
		float Beat = floor(Now * 26.0);
		float Jag = abs(r - lerp(Inner, 0.95, 0.55) - 0.22 * (FXN_N(float2(Turn * 14.0, Beat * 1.7)) - 0.5));
		Core = exp(-FXN_Sq(Jag / 0.016)) * Trail;
		Hair = 0.30 + 0.5 * FXN_N(float2(r * 20.0, Beat));
		Dark = 0.18;
	}
	else
	{
		Hair = 0.30 + 0.95 * FXN_F(float2(r * 26.0 + Seed * 9.0, Turn * 2.5 + Seed));     // fine lines along the blow
		Dark = 0.22;
	}
	float Band = smoothstep(Inner, lerp(Inner, 1.0, 0.8), r) * (1.0 - smoothstep(0.965 + Lick, 0.995 + Lick, r));
	float Outer = exp(-FXN_Sq((r - 0.958) / 0.020)) * (0.25 + 0.75 * Fat);
	float Lead = saturate((r - Inner) / max(1.0 - Inner, 0.05));
	float Blade = exp(-FXN_Sq(Behind / 0.030)) * On * Lead * Lead * (1.0 - smoothstep(0.97, 1.0, r));
	Light = Col * (Trail * (Band * Hair * 1.25 + Outer * 1.9) + Blade * 1.7 + Core * 2.0) + White * (Trail * Outer * 0.8 + Blade + Core) * 0.38;
	Dark *= saturate(Trail * Band * 1.6);
}
else if (Kind == 7)
{
	// The lock: four brackets that turn around the foe, and a thin ring. Pale, so it is never taken for a warning.
	float Ring = exp(-FXN_Sq((r - 0.86) / 0.014)) * 0.45;
	float Spot = abs(frac(An * 4.0 / 6.2831 + Now * 0.10) - 0.5);           // 0 in the middle of a bracket
	float Bow = exp(-FXN_Sq((r - 0.97) / 0.030)) * (1.0 - smoothstep(0.17, 0.19, Spot));
	float Barb = (1.0 - smoothstep(0.0, 0.012, Spot - (0.96 - r) * 0.22)) * smoothstep(0.80, 0.82, r) * step(r, 0.97);
	Light = Col * (Ring + Bow * 2.0 + Barb * 1.5) + (Bow + Barb * 0.5) * 0.30;
	Dark = max(exp(-FXN_Sq((r - 0.95) / 0.09)) * 0.50, 0.0);
}
else if (Kind == 8)
{
	// Under something worth picking up: a pool of light with slow rays.
	float Pool0 = exp(-r * r * 4.0) * (1.0 - smoothstep(0.7, 1.1, r));
	float RayA = pow(0.5 + 0.5 * cos(An * 5.0 + Now * 0.45 + Seed * 6.0), 10.0), RayB = pow(0.5 + 0.5 * cos(An * 7.0 - Now * 0.30), 14.0);
	float Rays = (RayA + 0.7 * RayB) * smoothstep(0.08, 0.25, r) * (1.0 - smoothstep(0.25, 1.05, r));
	float Ring = exp(-FXN_Sq((r - 0.42 - 0.02 * sin(Now * 2.0)) / 0.018));
	Light = Col * (Pool0 * 0.8 + Rays * 0.7 + Ring * 0.9);
	Dark = Pool0 * 0.15;
}
else
{
	float Soft0 = exp(-r * r * 3.2) * (1.0 - smoothstep(0.7, 1.1, r));      // a pool of light on the floor
	Light = Col * Soft0;
}
return float4(Light * Glow * Tint.a, saturate(Dark) * Tint.a);
"""

# A ribbon: x runs along it. Params: Element, Part, Seed, length / width.
BEAM_SKIN = """
float x = UV.x, y = (UV.y - 0.5) * 2.0;
int Element = (int)(Params.x + 0.5);
float Part = Params.y, Seed = Params.z, Long = max(Params.w, 0.5);
float Ends = smoothstep(0.0, 0.04, x) * (1.0 - smoothstep(0.96, 1.0, x));
float Pin = saturate(min(x, 1.0 - x) * Long * 0.8);                 // the ends stay on the line
if (Element == 4)
{
	// A column of light: x runs from the floor up. It thins out toward the top, and motes climb in it.
	float Wide = lerp(0.36, 0.16, x);
	float Glow0 = exp(-FXN_Sq(y / Wide)) * pow(1.0 - x, 1.4) * smoothstep(0.0, 0.03, x);
	float Line = exp(-FXN_Sq(y / 0.045)) * pow(1.0 - x, 0.9);
	float Veil = 0.55 + 0.75 * FXN_F(float2(y * 2.2 + Seed * 9.0, x * 3.0 - Now * 0.5));
	float2 g = float2(y * 3.0, x * Long * 1.4 - Now * 0.9);
	float2 h = FXN_H2(floor(g) + Seed * 13.0);
	float Mote = exp(-dot(frac(g) - 0.2 - 0.6 * h, frac(g) - 0.2 - 0.6 * h) * 160.0) * step(0.45, h.x) * (1.0 - x) * step(abs(y), 0.55);
	float3 Deep = pow(max(Tint.rgb, 0.001), 1.5);
	return float4((Deep * (Glow0 * Veil * 1.15 + Line * 1.7 + Mote * 2.2) + (Line * 0.22 + Mote * 0.5)) * Glow * Tint.a, saturate(Glow0 * 0.10) * Tint.a);
}
float Sum = 0.0, Core = 0.0;
float Beat = floor(Now * 26.0);
for (int k = 0; k < 4; ++k)
{
	float s = Seed * 31.0 + k * 7.7;
	float Off, Thin;
	if (Element == 3) { Off = (FXN_N(float2(x * Long * 1.1 + s, Beat * 1.31 + s)) - 0.5) * 1.15 + (FXN_N(float2(x * Long * 4.3 + s, Beat * 2.1)) - 0.5) * 0.45; Thin = k == 0 ? 0.055 : 0.028; }
	else if (Element == 1) { Off = (FXN_F(float2(x * Long * 0.9 - Now * 5.0 + s, s)) - 0.5) * 1.0; Thin = 0.10; }
	else if (Element == 2) { Off = 0.42 * sin(x * Long * 1.7 - Now * 11.0 + k * 1.571); Thin = 0.075; }
	else { Off = k == 0 ? 0.0 : 0.30 * sin(x * Long * 1.2 + k * 2.1 - Now * 8.0) * (1.0 - Part); Thin = k == 0 ? 0.13 : 0.030; }
	float d = abs(y - Off * Pin) / (Thin * (1.15 - 0.75 * Part));
	float One = 1.0 / (1.0 + d * d);
	Sum += One * (k == 0 ? 1.0 : 0.55);
	Core += k == 0 ? exp(-d * d) : 0.35 * exp(-d * d);
}
float Halo = exp(-y * y * 5.0) * 0.16 * sqrt(Pin);
float Flick = Element == 3 ? 0.65 + 0.7 * FXN_H1(Beat + Seed * 13.0) : 1.0;
float Shut = pow(saturate(1.0 - y * y), 1.6);
float a = (Sum * 0.8 + Halo) * Shut * Ends * Flick;
float3 Light = pow(max(Tint.rgb, 0.001), 1.7) * a * 1.7 + (0.5 + 0.5 * Tint.rgb) * Core * Shut * Ends * Flick;
return float4(Light * Glow * Tint.a, saturate(a * 0.25) * Tint.a);
"""

# A burst is one square turned to the camera; its own radius is 1 and the square reaches to 1.6. Params: Element, Part, Seed,
# radius in cm. What is thrown out, the body of the burst and its flash are drawn together, so they fit.
BURST_SKIN = """
float2 p = (UV - 0.5) * 3.2;
float r = length(p);
float2 Dir = p / max(r, 0.001);
int Element = (int)(Params.x + 0.5);
float Part = Params.y, Seed = Params.z;
float Out = 1.0 - FXN_Sq(1.0 - Part) * (1.0 - Part);
float3 Col = pow(max(Tint.rgb, 0.001), 1.7);
float3 Light = 0;
float Dark = 0;
float Streaks = 0.0;
float Round = atan2(p.y, p.x) / 6.2831 + 0.5;
for (int k = 0; k < 2; ++k)
{
	// One thing in each slice of the circle, each with its own speed and its own length of tail.
	float Many = 13.0 + k * 10.0;
	float a = Round * Many;
	float Id = floor(a) + k * 31.0 + floor(Seed * 97.0);
	float h1 = FXN_H1(Id * 1.31), h2 = FXN_H1(Id * 2.17 + 7.7);
	float Aside = (frac(a) - 0.3 - 0.4 * h2) * 6.2831 / Many * r;
	float Far = (0.35 + 1.15 * h1) * Out;
	float Tail = max(lerp(0.46, 0.10, Part) * (0.45 + h2), 0.05);
	float Along = (r - Far) / Tail;
	float Thin = (Element == 2 ? 0.024 : 0.013) * (1.0 - 0.45 * Part) * (0.7 + 0.6 * h2) * lerp(0.35, 1.0, saturate(Along + 1.0));
	Streaks = max(Streaks, step(0.38, frac(h1 * 5.7 + h2 * 3.3)) * exp(-FXN_Sq(Aside / Thin)) * smoothstep(-1.0, 0.0, Along) * (1.0 - smoothstep(0.0, 0.14, Along)));
}
if (Element == 1)
{
	// Fire that boils outward, cools from yellow to red and leaves as dark smoke.
	float R = lerp(0.34, 1.02, Out);
	float2 q = p / R;
	float Warp = FXN_F(q * 1.4 + Seed * 23.0 + Part * 0.8);
	float Cloud = FXN_F(q * 2.0 + Warp * 1.7 + Seed * 11.0 - Dir * Part * 1.4);
	float Body = saturate(1.10 - dot(q, q) + (Cloud - 0.5) * 1.7);
	float Mass = smoothstep(0.05, 0.40, Body) * smoothstep(Part * 1.05 - 0.38, Part * 1.05 + 0.02, Cloud + 0.10);
	float Lit = saturate(0.5 + (Cloud - FXN_F(q * 2.0 + Warp * 1.7 + Seed * 11.0 - Dir * Part * 1.4 + float2(0.10, 0.14))) * 4.0);
	float Heat = saturate(Body * 1.25 + (Cloud - 0.5) * 1.6 - Part * 1.75);
	Light = (Col * 1.7 * Heat + float3(1.0, 0.60, 0.20) * Heat * Heat * Heat * 1.3 + float3(0.085, 0.070, 0.066) * (0.35 + Lit) * (1.0 - Heat)) * Mass;
	Dark = Mass * lerp(0.80, 0.62, Part);
}
else if (Element == 2)
{
	// A splash: a torn sheet of water with a bright lip, opening until it is only drops.
	float Lobe = FXN_F(Dir * 2.8 + Seed * 9.0);
	float R = Out * (0.66 + 0.60 * Lobe);
	float Hole = smoothstep(Part * 1.25 - 0.30, Part * 1.25 + 0.02, FXN_F(p * 2.6 / max(Out, 0.2) + Seed * 5.0) + 0.12);
	float Sheet = (1.0 - smoothstep(R - 0.06, R, r)) * Hole;
	float Lip = exp(-FXN_Sq((r - R) / (0.020 + 0.035 * Lobe))) * (0.35 + 0.8 * Hole);
	float Web = 1.0 - smoothstep(0.02, 0.24, FXN_Web(p * 3.0 / max(Out, 0.2) + Seed * 7.0, Part * 5.0));
	Light = Col * (Lip * 0.95 + Sheet * (0.16 + 0.60 * Web)) + (Lip * Lip + Sheet * Web * 0.5) * 0.24;
	Dark = Sheet * 0.42 + Lip * 0.15;
}
else if (Element == 3)
{
	// Forked light from the middle, never the same for two beats.
	float Beat = floor(Now * 28.0);
	float Bolt = 0.0, Core = 0.0;
	for (int k = 0; k < 7; ++k)
	{
		float Aim = (k + 0.8 * FXN_H1(k * 3.1 + Seed * 50.0 + floor(Beat * 0.5))) * 0.8976;
		float2 Way = float2(cos(Aim), sin(Aim));
		float x = dot(p, Way), y = dot(p, float2(-Way.y, Way.x));
		float Far = (0.70 + 0.65 * FXN_H1(k * 7.7 + Beat)) * saturate(Out * 1.4);
		float Bend = ((FXN_N(float2(x * 5.0 + k * 9.0, Beat * 1.3)) - 0.5) * 0.42 + (FXN_N(float2(x * 15.0 + k * 5.0, Beat * 2.7)) - 0.5) * 0.14) * saturate(x * 3.0);
		float Fork = Bend + (x - Far * 0.45) * (k % 2 == 0 ? 0.55 : -0.55) * step(Far * 0.45, x);
		float On = step(0.0, x) * (1.0 - smoothstep(Far * 0.75, Far, x));
		float d = abs(y - Bend), d2 = abs(y - Fork);
		Bolt += On * (exp(-d * 17.0) * 0.24 + exp(-FXN_Sq(d2 / 0.012)) * 0.5);
		Core += On * exp(-FXN_Sq(d / 0.017));
	}
	float Ball = exp(-r * r * 10.0) * (1.0 - Part);
	Light = Col * (Bolt * 1.6 + Core * 1.5 + Ball * 1.3) + min(Core + Ball, 1.0) * 0.45;
	Dark = exp(-r * r * 2.5) * 0.30;
}
else
{
	// A blow: a thin front, and dust that is torn outward in rags.
	float Front = exp(-FXN_Sq((r - Out * 0.98) / 0.030)) * (0.4 + 0.9 * FXN_F(Dir * 3.0 + Seed * 9.0));
	float2 q = p / max(Out, 0.25);
	float Warp = FXN_F(q * 1.5 + Seed * 23.0);
	float Rag = FXN_F(q * 2.2 + Warp * 1.6 + Seed * 13.0 - Dir * Part * 1.6);
	float Dust = smoothstep(0.30 + 0.38 * Part, 0.66 + 0.25 * Part, Rag + 0.10) * (1.0 - smoothstep(Out * 0.62, Out * 1.02, r + 0.35 * (Warp - 0.5)));
	float Lit = saturate(0.55 + (Rag - FXN_F(q * 2.2 + Warp * 1.6 + Seed * 13.0 - Dir * Part * 1.6 + float2(0.12, 0.16))) * 4.0);
	Light = Col * Front * 0.30 + float3(0.40, 0.36, 0.31) * Dust * (0.25 + 0.75 * Lit);
	Dark = Dust * 0.78;
}
float Flash = exp(-r * r * 6.0) * FXN_Sq(saturate(1.0 - Part * 4.0));
float3 White = Element == 1 ? float3(1.0, 0.66, 0.24) : float3(1, 1, 1);
Light += Col * Streaks * 2.6 + White * Streaks * Streaks * 0.55 + (Col * 1.1 + 0.30) * Flash;
float End = (1.0 - smoothstep(0.72, 1.0, Part)) * (1.0 - smoothstep(1.35, 1.6, r)) * Soft;
return float4(Light * Glow * Tint.a * End, saturate(Dark) * Tint.a * End);
"""

# Hot air: how far the picture behind is pushed, in shares of the screen. Params: Part, Seed, strength.
HAZE_SKIN = """
float2 p = (UV - 0.5) * 2.0;
float2 q = p * 2.6 + Params.y * 20.0 + float2(0.0, Now * 1.3);
float2 Push = float2(FXN_F(q), FXN_F(q * 1.1 + float2(5.2, 1.3))) - 0.5;
float Shown = 1.0 - smoothstep(0.30, 1.0, length(p));
return Push * Shown * Params.z * Soft;
"""


# ---------------------------------------------------------------- Helpers

def need(ok, text):
	if not ok:
		raise RuntimeError(text)
	return ok


def pick(enum_class, cpp_name):
	want = cpp_name.replace("_", "").lower()
	for name in dir(enum_class):
		if not name.startswith("__") and name.replace("_", "").lower() == want:
			return getattr(enum_class, name)
	raise RuntimeError("%s has no value %s" % (enum_class.__name__, cpp_name))


class Graph:
	def __init__(self, material):
		self.material, self.count, self.codes = material, 0, 0

	def node(self, kind, links=None, **values):
		column, line = self.count % 7, self.count // 7
		self.count += 1
		made = MEL.create_material_expression(self.material, getattr(unreal, "MaterialExpression" + kind), -2000 + column * 260, -600 + line * 230)
		need(made, "cannot create node " + kind)
		for name, value in values.items():
			made.set_editor_property(name, value)
		for pin, source in (links or {}).items():
			self.link(source, made, pin)
		return made

	def link(self, source, target, pin):
		node, out = source if isinstance(source, tuple) else (source, "")
		need(MEL.connect_material_expressions(node, out, target, pin), "%s: cannot link to %s.%s (pins %s)" % (
			self.material.get_name(), target.get_class().get_name(), pin, [str(n) for n in MEL.get_material_expression_input_names(target)]))

	def out(self, source, cpp_property):
		node, name = source if isinstance(source, tuple) else (source, "")
		need(MEL.connect_material_property(node, name, pick(unreal.MaterialProperty, cpp_property)), "cannot link " + cpp_property)

	def code(self, text, size, helpers, note, **links):
		self.codes += 1
		mark = "Gfx%d_" % self.codes
		inputs = []
		for name in links:
			one = unreal.CustomInput()
			one.set_editor_property("InputName", name)
			inputs.append(one)
		# The translator may paste one node more than once, so its helpers need a guard.
		guard = "#ifndef %sREADY\n#define %sREADY\n%s\n#endif" % (mark, mark, helpers.replace("FXN_", mark)) if helpers else ""
		made = self.node("Custom", Code=text.replace("FXN_", mark), Preamble=guard, Description=note,
			OutputType=pick(unreal.CustomMaterialOutputType, "CMOT_Float%d" % size), Inputs=inputs)
		for name, source in links.items():
			self.link(source, made, name)
		return made

	def scalar(self, name, value):
		return self.node("ScalarParameter", ParameterName=name, DefaultValue=value)

	def vector(self, name, value):
		"""All four numbers of a vector parameter."""
		node = self.node("VectorParameter", ParameterName=name, DefaultValue=unreal.LinearColor(*value))
		return (node, "RGBA")

	def mask(self, source, channels):
		return self.node("ComponentMask", {"": source}, R="r" in channels, G="g" in channels, B="b" in channels, A="a" in channels)

	def mul(self, a, b):
		return self.node("Multiply", {"A": a, "B": b})


def make(name, blend, lit, fill, instanced, two_sided=True):
	path = FOLDER + "/" + name
	store = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
	if store.does_asset_exist(path):
		material = need(store.load_asset(path), "cannot load " + path)
	else:
		material = need(unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew()), "cannot create " + path)
	MEL.delete_all_material_expressions(material)
	material.set_editor_property("BlendMode", pick(unreal.BlendMode, blend))
	material.set_editor_property("ShadingModel", pick(unreal.MaterialShadingModel, "MSM_DefaultLit" if lit else "MSM_Unlit"))
	material.set_editor_property("TwoSided", two_sided)
	if lit:
		material.set_editor_property("TranslucencyLightingMode", pick(unreal.TranslucencyLightingMode, "TLM_VolumetricNonDirectional"))
	fill(Graph(material))
	usage = pick(unreal.MaterialUsage, "MATUSAGE_InstancedStaticMeshes")
	if instanced:
		MEL.set_base_material_usage(material, usage, True)
	errors = [str(e) for e in MEL.recompile_material(material)]
	need(not errors, "%s does not compile: %s" % (name, "; ".join(errors)))
	if instanced:
		need(MEL.has_material_usage(material, usage), name + " is not marked for instanced meshes")
	need(store.save_loaded_asset(material, False), "could not save " + name)
	unreal.log("GLOAM made " + path)
	return material


# ---------------------------------------------------------------- Materials

def soft_edges(g):
	"""Fades where a particle meets something solid. Flat ones instead fade where there is no floor right below them."""
	touch = g.node("DepthFade", FadeDistanceDefault=22.0, OpacityDefault=1.0)
	return g.code("float Gap = Scene - Mine;\nreturn lerp(Touch, 1.0 - saturate((Gap - 14.0) / 22.0), saturate(Flat));", 1, "", "soft where it touches",
		Touch=touch, Scene=g.node("SceneDepth"), Mine=g.node("PixelDepth"), Flat=g.scalar("Flat", 0.0))


def move(g):
	"""The vertex shader half: sets the position and hands I (edge, age, seed, shade), the tint and the soft edge on."""
	centre = g.node("TransformPosition", {"": g.node("Constant3Vector", Constant=unreal.LinearColor(0, 0, 0, 0))},
		TransformSourceType=pick(unreal.MaterialPositionTransformSource, "TRANSFORMPOSSOURCE_Instance"),
		TransformType=pick(unreal.MaterialPositionTransformSource, "TRANSFORMPOSSOURCE_World"))
	here = g.node("WorldPosition", WorldPositionShaderOffset=pick(unreal.WorldPositionIncludedOffsets, "WPT_ExcludeAllShaderOffsets"))
	pins = dict(
		C=g.node("TruncateLWC", {"": centre}),
		Now=g.scalar("Now", 0.0),
		A=g.node("PerInstanceCustomData3Vector", DataIndex=0),
		V=g.node("PerInstanceCustomData3Vector", DataIndex=3),
		Size=g.node("PerInstanceCustomData", DataIndex=6),
		Motion=g.vector("Motion", (0, 1, 0, -1)),          # gravity, drag, sway in cm, height it rests at (below 0: never)
		Look=g.vector("Look", (0, 1, 0, 0)),               # spare, size at the end, stretch along the way, tumbling per second
		More=g.vector("More", (0, 0, 0.5, 0.05)),          # mode, spare, share of life fading out, share fading in
		Box=g.vector("Box", (3000, 700, 0, 0.1)),          # width, height, lowest z, beats per second
		Drift=g.mask(g.vector("Drift", (0, 0, 0, 0)), "rgb"),
		Focus=g.mask(g.vector("Focus", (0, 0, 0, 0)), "rgb"))
	g.out(g.code(OFFSET, 3, NOISE + MOTION, "moves the particle", Here=g.node("TruncateLWC", {"": here}), N=g.node("VertexNormalWS"),
		UV=g.node("TextureCoordinate"), **pins), "MP_WorldPositionOffset")
	carry = g.node("VertexInterpolator", {"": g.code(CARRY, 4, NOISE + MOTION, "what the pixels need", **pins)})
	tint = g.node("VertexInterpolator", {"": g.node("PerInstanceCustomData3Vector", DataIndex=7)})
	return carry, tint, soft_edges(g)


def fill_mote(g):
	carry, tint, soft = move(g)
	paint_mote(g, carry, tint, soft)


def paint_mote(g, carry, tint, soft):
	skin = g.code(MOTE_SKIN, 4, NOISE, "draws the particle", UV=g.node("TextureCoordinate"), I=carry, Tint=tint, Soft=soft, Now=g.scalar("Now", 0.0),
		Shape=g.scalar("Shape", 0.0), Glow=g.scalar("Glow", 1.0), Body=g.scalar("Body", 0.0))
	g.out(g.mask(skin, "rgb"), "MP_EmissiveColor")
	g.out(g.mask(skin, "a"), "MP_Opacity")


def fill_smoke(g):
	carry, tint, soft = move(g)
	skin = g.code(SMOKE_SKIN, 3, NOISE, "draws a puff", UV=g.node("TextureCoordinate"), I=carry, Soft=soft, Cover=g.scalar("Cover", 0.6))
	colour = g.mul(tint, g.mask(skin, "r"))
	g.out(colour, "MP_BaseColor")
	g.out(g.node("Constant", R=1.0), "MP_Roughness")
	g.out(g.node("Constant", R=0.0), "MP_Specular")
	# A little light of its own, so it can be seen in dark corners, and heat inside while it is young.
	warm = g.mul(g.mask(g.vector("Heat", (0, 0, 0, 0)), "rgb"), g.mask(skin, "b"))
	g.out(g.node("Add", {"A": g.mul(colour, g.scalar("Glow", 0.06)), "B": warm}), "MP_EmissiveColor")
	g.out(g.mask(skin, "g"), "MP_Opacity")


def fill_mark(g):
	g.material.set_editor_property("bUseTranslucencyVertexFog", False)       # a warning must not sink into the mist
	extra = g.vector("Extra", (1, 1, 1, 0))
	soft = g.code("return max(1.0 - saturate((Scene - Mine - 30.0) / 40.0), saturate(Extra.w));", 1, "", "no floor, no mark, unless it hangs in the air",
		Scene=g.node("SceneDepth"), Mine=g.node("PixelDepth"), Extra=extra)
	skin = g.code(MARK_SKIN, 4, NOISE, "draws the mark", UV=g.node("TextureCoordinate"), Now=g.scalar("Now", 0.0), Tint=g.vector("Tint", (1, 1, 1, 1)),
		Params=g.vector("Params", (0, 0.5, 0, 0)), Extra=extra, Glow=g.scalar("Glow", 1.0))
	shown = g.mul(skin, soft)
	g.out(g.mask(shown, "rgb"), "MP_EmissiveColor")
	g.out(g.mask(shown, "a"), "MP_Opacity")


def fill_beam(g):
	g.material.set_editor_property("bUseTranslucencyVertexFog", False)
	skin = g.code(BEAM_SKIN, 4, NOISE, "draws the beam", UV=g.node("TextureCoordinate"), Now=g.scalar("Now", 0.0), Tint=g.vector("Tint", (1, 1, 1, 1)),
		Params=g.vector("Params", (0, 0.5, 0, 8)), Glow=g.scalar("Glow", 1.0))
	g.out(g.mask(skin, "rgb"), "MP_EmissiveColor")
	g.out(g.mask(skin, "a"), "MP_Opacity")


def fill_burst(g):
	"""Stands upright in the middle of the burst, so the floor cuts through it. It is drawn over everything that is not
	clearly nearer to the camera than its own radius."""
	g.material.set_editor_property("bUseTranslucencyVertexFog", False)
	g.material.set_editor_property("bDisableDepthTest", True)
	params = g.vector("Params", (0, 0.3, 0, 150))
	soft = g.code("float Size = max(Params.w, 10.0);\nreturn 1.0 - saturate((Mine - Scene - Size * 1.0) / (Size * 0.4));", 1, "", "hidden by walls in front",
		Scene=g.node("SceneDepth"), Mine=g.node("PixelDepth"), Params=params)
	skin = g.code(BURST_SKIN, 4, NOISE, "draws the burst", UV=g.node("TextureCoordinate"), Soft=soft, Now=g.scalar("Now", 0.0),
		Tint=g.vector("Tint", (1, 1, 1, 1)), Params=params, Glow=g.scalar("Glow", 1.0))
	g.out(g.mask(skin, "rgb"), "MP_EmissiveColor")
	g.out(g.mask(skin, "a"), "MP_Opacity")


def fill_haze(g):
	g.material.set_editor_property("RefractionMethod", pick(unreal.RefractionMode, "RM_2DOffset"))
	push = g.code(HAZE_SKIN, 2, NOISE, "bends the picture", UV=g.node("TextureCoordinate"), Now=g.scalar("Now", 0.0),
		Soft=g.node("DepthFade", FadeDistanceDefault=60.0, OpacityDefault=1.0), Params=g.vector("Params", (0, 0.3, 0.012, 0)))
	g.out(push, "MP_Refraction")
	g.out(g.node("Constant", R=0.0), "MP_Opacity")


def main():
	unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
	jobs = [
		("M_FxMote", "BLEND_AlphaComposite", False, fill_mote, True),
		("M_FxSmoke", "BLEND_Translucent", True, fill_smoke, True),
		("M_FxMark", "BLEND_AlphaComposite", False, fill_mark, False),
		("M_FxBeam", "BLEND_AlphaComposite", False, fill_beam, False),
		("M_FxBurst", "BLEND_AlphaComposite", False, fill_burst, False),
		("M_FxHaze", "BLEND_Translucent", False, fill_haze, False),
	]
	problems = []
	for name, blend, lit, fill, instanced in jobs:
		try:
			make(name, blend, lit, fill, instanced)
		except Exception as error:
			problems.append("%s: %s" % (name, error))
			unreal.log_warning("GLOAM problem: " + problems[-1])
	need(not problems, "effect materials failed: " + " | ".join(problems))
	unreal.log("GLOAM effect materials are ready")


if __name__ == "__main__":
	main()
