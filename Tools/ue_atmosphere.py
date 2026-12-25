"""Builds the materials of light and air in /Game/Fx. Everything is drawn by small shader functions, so there are no textures.

Run it through the gate (PowerShell):
  & C:\\Games\\Gloamdelve\\Tools\\unreal_gate.ps1 -Script C:\\Games\\Gloamdelve\\Tools\\ue_atmosphere.py -Log C:\\path\\air.log -More "-AllowCommandletRendering"

  M_AirBank    mist that drifts through the volumetric fog around the hero, thinner close by.
  M_AirGobo    what light looks like after it came through water, leaves, panes or ice. A light function.
  M_AirBeam    the beam of a shaft of light, with dust in it.
  M_AirMatter  what floats: near the camera, far below the floor, and in a storm. One instance is one particle.

Parameter names, the numbers of the shapes and the order of the per-instance numbers are read by
Source/Gloamdelve/World/GloamAtmosphere.cpp. Change them in both places. Safe to run again.
"""
import unreal

FOLDER = "/Game/Fx"
MEL = unreal.MaterialEditingLibrary

# ---------------------------------------------------------------- Shader code
# FXA_ is replaced by a different prefix for every node, because two nodes may not define the same function.

BASE = """
float FXA_H3(float3 p)
{
	p = frac(p * float3(0.1031, 0.1130, 0.0973));
	p += dot(p, p.yzx + 33.33);
	return frac((p.x + p.y) * p.z);
}
float2 FXA_H2(float2 p, float s) { return float2(FXA_H3(float3(p, s + 1.7)), FXA_H3(float3(p.yx, s + 9.2))); }
float FXA_N2(float2 p)
{
	float2 i = floor(p), f = frac(p);
	f = f * f * (3.0 - 2.0 * f);
	return lerp(lerp(FXA_H3(float3(i, 3.0)), FXA_H3(float3(i + float2(1, 0), 3.0)), f.x),
		lerp(FXA_H3(float3(i + float2(0, 1), 3.0)), FXA_H3(float3(i + float2(1, 1), 3.0)), f.x), f.y);
}
"""

BANK_HELP = BASE + """
float FXA_N3(float3 p)
{
	float3 i = floor(p), f = frac(p);
	f = f * f * (3.0 - 2.0 * f);
	float a = lerp(lerp(FXA_H3(i), FXA_H3(i + float3(1, 0, 0)), f.x), lerp(FXA_H3(i + float3(0, 1, 0)), FXA_H3(i + float3(1, 1, 0)), f.x), f.y);
	float b = lerp(lerp(FXA_H3(i + float3(0, 0, 1)), FXA_H3(i + float3(1, 0, 1)), f.x), lerp(FXA_H3(i + float3(0, 1, 1)), FXA_H3(i + float3(1, 1, 1)), f.x), f.y);
	return lerp(a, b, f.z);
}
"""

# How much mist there is at W. One unit of the result is a hundredth per cm.
BANK = """
float3 P = (W + Shift) / max(Size, 50.0);
P.z *= 1.7;
float n = FXA_N3(P + 512.0);
if (Detail > 0.5) { n = n * 0.68 + FXA_N3(P * 2.37 + 517.3) * 0.32; }
if (Detail > 1.5) { n = n * 0.86 + FXA_N3(P * 5.1 + 531.9) * 0.14; }
float Wisps = smoothstep(lerp(0.40, 0.18, Storm), lerp(0.86, 0.74, Storm), n);
float Height = W.z < 0.0 ? 1.0 + 0.7 * saturate(-W.z / 250.0) : exp(-W.z / max(Low, 20.0));
float Away = length(W.xy - Focus.xy);
float Open = lerp(Gap, 1.0, smoothstep(Clear * 0.4, Clear * 1.5, Away));
float Rim = 1.0 - smoothstep(1500.0, 1900.0, max(abs(W.x - Focus.x), abs(W.y - Focus.y)));
return Thick * (0.22 + 1.35 * Wisps) * Height * Open * Rim;
"""

GOBO_HELP = BASE + """
// Distance to the nearest and the second nearest of moving points, and a number for the nearest. Repeats after n cells.
float3 FXA_Cells(float2 p, float n, float t, float s)
{
	p = frac(p) * n;
	float2 i = floor(p), f = p - i;
	float a = 8.0, b = 8.0, id = 0.0;
	for (int y = -1; y <= 1; ++y)
	{
		for (int x = -1; x <= 1; ++x)
		{
			float2 g = float2(x, y);
			float2 c = fmod(i + g + n, n);
			float2 h = FXA_H2(c, s);
			float d = length(g + 0.5 + 0.40 * sin(t + 6.2831 * h) - f);
			if (d < a) { b = a; a = d; id = h.x; }
			else if (d < b) { b = d; }
		}
	}
	return float3(a, b, id);
}
// Soft noise that repeats after n cells.
float FXA_Tile(float2 p, float n, float s)
{
	p = frac(p) * n;
	float2 i = floor(p), f = p - i;
	f = f * f * (3.0 - 2.0 * f);
	float2 j = fmod(i + 1.0, n);
	return lerp(lerp(FXA_H3(float3(i, s)), FXA_H3(float3(j.x, i.y, s)), f.x), lerp(FXA_H3(float3(i.x, j.y, s)), FXA_H3(float3(j, s)), f.x), f.y);
}
float FXA_Web(float2 p, float n, float t, float s, float Line)
{
	float3 c = FXA_Cells(p, n, t, s);
	return 1.0 - smoothstep(0.0, Line, c.y - c.x);
}
"""

# The pattern repeats on 0..1, because the sun lays it over the whole floor. Shape numbers: see EGobo in GloamAtmosphere.cpp.
GOBO = """
float2 p = frac(UV);
float t = Now;
float v = 1.0;
float2 Warp = 0.018 * float2(sin(6.2831 * p.y + t * 0.7) + sin(12.5662 * p.x - t * 0.5), sin(6.2831 * p.x - t * 0.6) + sin(12.5662 * p.y + t * 0.4));
if (Kind < 0.5)
{
	// Water: two webs of bright lines that slide over each other.
	float a = FXA_Web(p + Warp, 4.0, t, Seed, 0.34);
	float b = FXA_Web(p - Warp + float2(0.37, 0.61), 7.0, t * 1.3 + 2.0, Seed + 5.0, 0.42);
	v = 0.15 + 0.75 * a * a + 0.35 * b * b * (0.4 + a);
}
else if (Kind < 1.5)
{
	// Hot air over a grating: bars that swim a little.
	float2 q = abs(frac((p + Warp * 0.55) * 5.0) - 0.5);
	float Bars = smoothstep(0.02, 0.13, q.x) * smoothstep(0.02, 0.13, q.y);
	v = Bars * (0.62 + 0.5 * FXA_Tile(p + Warp * 2.0, 4.0, Seed));
}
else if (Kind < 2.5)
{
	// Crystals overhead: flat facets with bright edges.
	float3 c = FXA_Cells(p, 5.0, t * 0.22, Seed);
	v = 0.25 + 0.55 * frac(c.z * 7.3) + 0.6 * (1.0 - smoothstep(0.0, 0.11, c.y - c.x));
}
else if (Kind < 3.5)
{
	// A pierced dome: round spots of starlight of many sizes.
	float2 q = p * 5.0;
	float2 i = floor(q);
	float2 h = FXA_H2(i, Seed), k = FXA_H2(i, Seed + 11.0);
	float r = lerp(0.14, 0.44, k.x * k.x);
	float d = length(q - i - 0.5 - (h - 0.5) * (0.9 - 2.0 * r));
	v = 0.34 + (1.0 - smoothstep(r * 0.55, r, d)) * (0.55 + 0.25 * sin(t * (0.5 + k.y) + k.y * 30.0));
}
else if (Kind < 4.5)
{
	// Tall windows, and something that drifts past them outside.
	float2 q = abs(frac(p * float2(4.0, 2.0)) - 0.5);
	float Panes = smoothstep(0.03, 0.09, q.x) * smoothstep(0.02, 0.06, q.y);
	float2 g = p + float2(t * 0.021, sin(t * 0.063) * 0.1);
	float Past = smoothstep(0.42, 0.66, FXA_Tile(g + Warp, 5.0, Seed) * 0.62 + FXA_Tile(g - Warp, 11.0, Seed + 2.0) * 0.38);
	v = Panes * (1.0 - 0.55 * Past);
}
else if (Kind < 5.5)
{
	// A roof of ice with a slow band of light behind it.
	float3 c = FXA_Cells(p + Warp * 0.3, 6.0, 1.0, Seed);
	float Band = 0.5 + 0.5 * sin(6.2831 * (p.x + p.y) + t * 0.45 + 1.4 * sin(6.2831 * p.y + t * 0.2));
	v = 0.30 + 0.35 * smoothstep(0.0, 0.5, c.y - c.x) + 0.55 * Band * (0.6 + 0.4 * frac(c.z * 5.1));
}
else if (Kind < 6.5)
{
	// Long ripples of moonlit water.
	float w = sin(6.2831 * (3.0 * p.x + p.y) + t * 0.9 + 1.2 * sin(6.2831 * p.y + t * 0.3)) + sin(6.2831 * (2.0 * p.y - 2.0 * p.x) - t * 0.7);
	v = 0.45 + 0.55 * pow(saturate(0.5 + 0.25 * w), 3.0);
}
else
{
	// Kelp: water light, and the shade of fronds that sway.
	float a = FXA_Web(p + Warp, 5.0, t * 0.9, Seed, 0.36);
	float2 q = p + float2(0.05 * sin(6.2831 * p.y + t * 0.5), 0.0);
	float Leaf = sin(12.5662 * q.x + 1.7 * sin(6.2831 * p.y + Seed)) + 0.9 * sin(6.2831 * (3.0 * q.x + p.y) + 1.2 * sin(12.5662 * p.y + t * 0.3)) + 1.6 * (FXA_Tile(q, 7.0, Seed + 3.0) - 0.5);
	float Frond = smoothstep(0.15, 1.05, Leaf);
	v = (0.30 + 0.70 * a * a) * (1.0 - 0.72 * Frond);
}
v = lerp(1.0, saturate(v), Depth);

// What the light comes through, for a single lamp overhead. Zero: the whole sky.
float2 c0 = (UV - 0.5) * 2.0;
float r0 = length(c0);
float o = 1.0;
if (Open > 0.5 && Open < 1.5)
{
	// A round eye with a ring and four bars.
	o = 1.0 - smoothstep(0.78, 0.92, r0);
	o *= lerp(0.12, 1.0, smoothstep(0.03, 0.07, min(abs(c0.x), abs(c0.y)) + saturate(0.34 - r0)));
	o *= lerp(0.2, 1.0, smoothstep(0.02, 0.06, abs(r0 - 0.42)));
}
else if (Open > 1.5 && Open < 2.5)
{
	// A grate.
	float g = abs(frac(c0.x * 4.0) - 0.5);
	o = lerp(0.08, 1.0, smoothstep(0.10, 0.20, g)) * lerp(0.3, 1.0, smoothstep(0.03, 0.08, abs(c0.y)));
	o *= (1.0 - smoothstep(0.66, 0.78, abs(c0.x))) * (1.0 - smoothstep(0.66, 0.78, abs(c0.y)));
}
else if (Open > 2.5 && Open < 3.5)
{
	// Six panes.
	float2 g = abs(frac(c0 * float2(1.5, 1.0) + float2(0.5, 0.0)) - 0.5);
	o = lerp(0.06, 1.0, smoothstep(0.03, 0.08, 0.5 - g.x) * smoothstep(0.03, 0.08, 0.5 - g.y));
	o *= (1.0 - smoothstep(0.60, 0.68, abs(c0.x))) * (1.0 - smoothstep(0.80, 0.88, abs(c0.y)));
}
else if (Open > 3.5 && Open < 4.5)
{
	// A crack.
	float Edge = 0.08 + 0.07 * sin(c0.y * 5.0 + Seed) + 0.20 * FXA_N2(float2(c0.y * 7.0 + Seed, Seed));
	o = (1.0 - smoothstep(Edge, Edge + 0.14, abs(c0.x + 0.16 * sin(c0.y * 3.0 + Seed * 2.0)))) * (1.0 - smoothstep(0.70, 0.95, abs(c0.y)));
}
else if (Open > 4.5)
{
	// The wide blades of a slow fan.
	float s1, k1;
	sincos(Turn * 6.2831, s1, k1);
	float2 q = float2(c0.x * k1 - c0.y * s1, c0.x * s1 + c0.y * k1);
	float Blade = q.x * q.y / max(r0 * r0, 0.001) * 2.0;
	o = lerp(0.34, 1.0, smoothstep(-0.55, 0.35, Blade)) * smoothstep(0.10, 0.17, r0) * (1.0 - smoothstep(0.80, 0.92, r0));
}
return saturate(v * o);
"""

BEAM = """
float h = saturate(W.z / 900.0);
float Seed = I.w;
float Wide = lerp(0.95, 0.42, h);
float x = (UV.y - 0.5) * 2.0 / Wide;
float Body = saturate(1.0 - abs(x));
Body = Body * Body * (3.0 - 2.0 * Body);
float Rays = FXA_N2(float2(x * 3.2 + Seed * 61.0 + Now * 0.03, h * 0.7)) * 0.6 + FXA_N2(float2(x * 8.5 + Seed * 23.0 - Now * 0.05, h * 1.4 + 9.0)) * 0.4;
float Dust = FXA_N2(float2(x * 11.0 + sin(h * 5.0 + Now * 0.2), h * 16.0 + Now * 0.22 + Seed * 7.0));
Dust = smoothstep(0.72, 0.95, Dust);
float Ends = smoothstep(0.0, 0.10, h) * (1.0 - smoothstep(0.42, 0.98, h));
float Near = saturate((Far - 420.0) / 520.0);
float Slow = 0.86 + 0.14 * sin(Now * 0.35 + Seed * 6.2831);
return I.rgb * (Body * lerp(0.35, 1.25, Rays) + 0.35 * Body * Dust) * Ends * Near * Slow * Soft * Glow;
"""

# Where a particle is. Edge falls to zero where it must not be seen: at the rim of its box, and between the camera and the hero.
PLACE = BASE + """
float4 FXA_Place(float3 A, float S, float Now, float4 Box, float3 Drift, float3 Focus, float3 Eye, float Share, float Clear)
{
	float2 R = frac(A.xy + (Drift.xy - Focus.xy) / Box.x) - 0.5;
	float H = frac(A.z + Drift.z / Box.y);
	float Edge = saturate((0.5 - max(abs(R.x), abs(R.y))) * 9.0) * saturate(H * 7.0) * saturate((1.0 - H) * 7.0);
	Edge *= smoothstep(S * 0.9, S * 0.9 + 0.1, Share);
	float3 P = float3(Focus.xy + R * Box.x, Box.z + H * Box.y);
	P += float3(sin(Now * 0.43 + S * 41.0), cos(Now * 0.37 + S * 67.0), 0.6 * sin(Now * 0.51 + S * 23.0)) * 22.0;
	float3 To = normalize(Focus + float3(0, 0, 80) - Eye);
	float3 Q = P - Eye;
	float Along = dot(Q, To);
	Edge *= smoothstep(Clear, Clear * 1.9 + 1.0, length(Q - To * Along)) * saturate((Along - 220.0) / 260.0);
	return float4(P, Edge);
}
"""

PLACE_CALL = "float4 M = FXA_Place(A, S, Now, Box, Drift, Focus, Eye, Share, Clear);\n"

# The mesh is a cube so that each instance has real bounds; only its top face is used and the rest folds away.
MATTER_MOVE = PLACE_CALL + """
if (N.z < 0.5 || M.w <= 0.002) { return Focus - Here; }
float2 Corner = (UV - 0.5) * 2.0;
float3 Right = ResolvedView.ViewRight, Up = ResolvedView.ViewUp, Ahead = ResolvedView.ViewForward;
float3 X, Y;
float Long = 1.0;
if (Wind.w > 0.01)
{
	float3 Way = Wind.xyz - Ahead * dot(Wind.xyz, Ahead);
	Y = length(Way) > 0.01 ? normalize(Way) : Up;
	X = normalize(cross(Y, Ahead));
	Long = 1.0 + Wind.w;
}
else
{
	float s1, c1;
	sincos(S * 6.2831 + Now * (S - 0.5) * 1.1, s1, c1);
	X = Right * c1 + Up * s1;
	Y = Up * c1 - Right * s1;
}
return M.xyz + (X * Corner.x + Y * Corner.y * Long) * Box.w * (0.45 + 1.1 * frac(S * 7.13)) - Here;
"""

MATTER_CARRY = PLACE_CALL + "return float2(M.w, S);\n"

MATTER_SKIN = """
float2 q = (UV - 0.5) * 2.0;
float r = length(q);
float a;
if (Shape < 0.5) { a = (1.0 - smoothstep(0.80, 1.0, r)) * (0.50 + 0.50 * smoothstep(0.45, 0.90, r)); }
else if (Shape < 1.5) { a = exp(-r * r * 4.5) * saturate(1.0 - r) * 1.4; }
else if (Shape < 2.5) { a = (1.0 - smoothstep(0.75, 1.0, length(q * float2(2.3 + 0.5 * q.y, 1.0)))) * lerp(0.7, 1.0, smoothstep(0.02, 0.10, abs(q.x))); }
else if (Shape < 3.5) { a = exp(-q.x * q.x * 10.0) * saturate(1.0 - q.y * q.y) * saturate(1.0 - q.y * q.y); }
else { float2 k = abs(q); a = (1.0 - smoothstep(0.78, 0.92, max(k.x, k.x * 0.5 + k.y * 0.87))) * (0.55 + 0.45 * smoothstep(0.4, 0.85, r)); }
a = saturate(a * I.x * Soft * Cover * (0.55 + 0.45 * frac(I.y * 13.7)));
float Slow = 0.82 + 0.18 * sin(Now * (0.4 + I.y) + I.y * 50.0);
return float4(Tint * a * Slow, a * Body);
"""


# ---------------------------------------------------------------- Unreal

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
	"""As in ue_fx.py; this file stands alone so that both can change."""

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
		mark = "Gair%d_" % self.codes
		inputs = []
		for name in links:
			one = unreal.CustomInput()
			one.set_editor_property("InputName", name)
			inputs.append(one)
		# The translator may paste one node more than once, so its helpers need a guard.
		guard = "#ifndef %sREADY\n#define %sREADY\n%s\n#endif" % (mark, mark, helpers.replace("FXA_", mark)) if helpers else ""
		made = self.node("Custom", Code=text.replace("FXA_", mark), Preamble=guard, Description=note,
			OutputType=pick(unreal.CustomMaterialOutputType, "CMOT_Float%d" % size), Inputs=inputs)
		for name, source in links.items():
			self.link(source, made, name)
		return made

	def scalar(self, name, value):
		return self.node("ScalarParameter", ParameterName=name, DefaultValue=value)

	def vector(self, name, value):
		"""All four numbers of a vector parameter."""
		return (self.node("VectorParameter", ParameterName=name, DefaultValue=unreal.LinearColor(*value)), "RGBA")

	def triple(self, name, value):
		return self.mask(self.vector(name, tuple(value) + (0,)), "rgb")

	def mask(self, source, channels):
		return self.node("ComponentMask", {"": source}, R="r" in channels, G="g" in channels, B="b" in channels, A="a" in channels)

	def world(self):
		return self.node("TruncateLWC", {"": self.node("WorldPosition")})


def make(name, domain, blend, lit, fill, instanced):
	path = FOLDER + "/" + name
	store = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
	if store.does_asset_exist(path):
		material = need(store.load_asset(path), "cannot load " + path)
	else:
		material = need(unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew()), "cannot create " + path)
	MEL.delete_all_material_expressions(material)
	material.set_editor_property("MaterialDomain", pick(unreal.MaterialDomain, domain))
	material.set_editor_property("BlendMode", pick(unreal.BlendMode, blend))
	material.set_editor_property("ShadingModel", pick(unreal.MaterialShadingModel, "MSM_DefaultLit" if lit else "MSM_Unlit"))
	if domain == "MD_Surface":
		material.set_editor_property("TwoSided", True)
	if domain == "MD_LightFunction":
		# Then all lights with it share one small picture, and fog, mirrors and MegaLights see it too.
		material.set_editor_property("bForceCompatibleWithLightFunctionAtlas", True)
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


def fill_bank(g):
	thick = g.code(BANK, 1, BANK_HELP, "mist that drifts", W=g.world(), Shift=g.triple("Shift", (0, 0, 0)), Focus=g.triple("Focus", (0, 0, 0)),
		Size=g.scalar("Size", 420.0), Detail=g.scalar("Detail", 1.0), Storm=g.scalar("Storm", 0.0), Low=g.scalar("Low", 260.0),
		Clear=g.scalar("Clear", 620.0), Gap=g.scalar("Gap", 0.45), Thick=g.scalar("Thick", 0.04))
	g.out(g.triple("Tint", (0.7, 0.8, 0.8)), "MP_BaseColor")
	g.out(thick, "MP_SubsurfaceColor")                        # the extinction of a volume
	g.out(g.node("Multiply", {"A": thick, "B": g.triple("Own", (0, 0, 0))}), "MP_EmissiveColor")


def fill_gobo(g):
	g.out(g.code(GOBO, 1, GOBO_HELP, "what light came through", UV=g.node("TextureCoordinate"), Now=g.scalar("Now", 0.0), Kind=g.scalar("Kind", 0.0),
		Open=g.scalar("Open", 0.0), Depth=g.scalar("Depth", 0.5), Seed=g.scalar("Seed", 0.0), Turn=g.scalar("Turn", 0.0)), "MP_EmissiveColor")


def fill_beam(g):
	g.material.set_editor_property("bUseTranslucencyVertexFog", False)
	carry = g.node("VertexInterpolator", {"": g.code("return float4(Tint, Seed);", 4, "", "colour and seed",
		Tint=g.node("PerInstanceCustomData3Vector", DataIndex=0), Seed=g.node("PerInstanceCustomData", DataIndex=3))})
	g.out(g.code(BEAM, 3, BASE, "draws the beam", UV=g.node("TextureCoordinate"), W=g.world(), I=carry, Now=g.scalar("Now", 0.0),
		Far=g.node("PixelDepth"), Soft=g.node("DepthFade", FadeDistanceDefault=70.0, OpacityDefault=1.0), Glow=g.scalar("Glow", 0.1)), "MP_EmissiveColor")


def fill_matter(g):
	g.material.set_editor_property("bUseTranslucencyVertexFog", False)
	here = g.node("WorldPosition", WorldPositionShaderOffset=pick(unreal.WorldPositionIncludedOffsets, "WPT_ExcludeAllShaderOffsets"))
	now = g.scalar("Now", 0.0)
	pins = dict(
		A=g.node("PerInstanceCustomData3Vector", DataIndex=0),
		S=g.node("PerInstanceCustomData", DataIndex=3),
		Now=now,
		Box=g.vector("Box", (2600, 600, 0, 8)),            # width, height, lowest z, size
		Drift=g.triple("Drift", (0, 0, 0)),
		Focus=g.triple("Focus", (0, 0, 0)),
		Eye=g.triple("Eye", (-650, -650, 1180)),
		Share=g.scalar("Share", 1.0),
		Clear=g.scalar("Clear", 0.0))
	g.out(g.code(MATTER_MOVE, 3, PLACE, "moves the particle", Here=g.node("TruncateLWC", {"": here}), N=g.node("VertexNormalWS"), UV=g.node("TextureCoordinate"),
		Wind=g.vector("Wind", (0, 0, 0, 0)), **pins), "MP_WorldPositionOffset")
	carry = g.node("VertexInterpolator", {"": g.code(MATTER_CARRY, 2, PLACE, "what the pixels need", **pins)})
	skin = g.code(MATTER_SKIN, 4, "", "draws the particle", UV=g.node("TextureCoordinate"), I=carry, Now=now,
		Soft=g.node("DepthFade", FadeDistanceDefault=45.0, OpacityDefault=1.0), Shape=g.scalar("Shape", 1.0), Cover=g.scalar("Cover", 0.3),
		Body=g.scalar("Body", 0.6), Tint=g.triple("Tint", (0.5, 0.6, 0.6)))
	g.out(g.mask(skin, "rgb"), "MP_EmissiveColor")
	g.out(g.mask(skin, "a"), "MP_Opacity")


def main():
	unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
	jobs = [
		("M_AirBank", "MD_Volume", "BLEND_Additive", True, fill_bank, False),
		("M_AirGobo", "MD_LightFunction", "BLEND_Opaque", False, fill_gobo, False),
		("M_AirBeam", "MD_Surface", "BLEND_Additive", False, fill_beam, True),
		("M_AirMatter", "MD_Surface", "BLEND_AlphaComposite", False, fill_matter, True),
	]
	problems = []
	for name, domain, blend, lit, fill, instanced in jobs:
		try:
			make(name, domain, blend, lit, fill, instanced)
		except Exception as error:
			problems.append("%s: %s" % (name, error))
			unreal.log_warning("GLOAM problem: " + problems[-1])
	need(not problems, "materials of the air failed: " + " | ".join(problems))
	unreal.log("GLOAM light and air are ready")


if __name__ == "__main__":
	main()
