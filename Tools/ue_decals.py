"""Builds the marks on the floor and the ripple of the picture in /Game/Fx. All drawn by small shader functions: no textures.

Run it through the gate (PowerShell):
  & C:\\Games\\Gloamdelve\\Tools\\unreal_gate.ps1 -Script C:\\Games\\Gloamdelve\\Tools\\ue_decals.py -Log C:\\path\\decals.log -More "-AllowCommandletRendering"

  M_DecalScorch  soot with a pale rim of ash; its cracks glow for two seconds
  M_DecalFrost   ferns of ice that grow in, then melt from the rim
  M_DecalWater   a dark wet splash that mirrors lamps and dries
  M_DecalInk     a thick splash with runners and drops
  M_DecalCut     one gouge (Shape 0) or broken stone (Shape 1)
  M_DecalFork    the figure that lightning burns
  M_FxPicture    after the tone mapper: a ripple from one point, blur and colour at the edges only

Decal parameters: Life = seed, share of life 0..1, seconds since it was made, shape. Tint = colour of the element.
Long = length of the decal over its width. Picture parameters: Wave = x, y, radius, strength (shares of the height).
Edge = blur, colour, width over height. EdgeTint. Source/Gloamdelve/Hero/GloamLens.cpp writes all of them. Safe to run again.
"""
import unreal

FOLDER = "/Game/Fx"
MEL = unreal.MaterialEditingLibrary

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
// Distance to the nearest edge between cells: small on the edges.
float FXN_Crack(float2 p)
{
	float2 i = floor(p), f = frac(p);
	float a = 8.0, b = 8.0;
	for (int y = -1; y <= 1; ++y)
	{
		for (int x = -1; x <= 1; ++x)
		{
			float2 h = 0.5 + 0.42 * sin(6.2831 * FXN_H2(i + float2(x, y)));
			float d = length(float2(x, y) + h - f);
			if (d < a) { b = a; a = d; } else if (d < b) { b = d; }
		}
	}
	return b - a;
}
float2 FXN_Bent(float2 p) { return p + (float2(FXN_N(p * 1.3), FXN_N(p * 1.3 + 9.7)) - 0.5) * 1.3; }
"""

# Every kind gives one function: x = cover 0..1, y = height, z = first detail, w = second detail. p is -1..1 across the mark, r = |p|.
# The height is asked at three points for the normal, so nothing here may be dear.
SHAPES = {
	"Scorch": """
float4 FXN_Shape(float2 p, float4 Life, float Long)
{
	float r = length(p);
	float2 Way = p / max(r, 0.001);
	float s = Life.x * 37.0;
	float R = 0.62 + 0.30 * FXN_F(Way * 1.7 + s) + 0.10 * FXN_N(Way * 7.0 + s * 1.7);
	float Rays = FXN_N(float2(dot(Way, float2(3.1, 5.7)) * 3.0 + s, r * 1.4)) * smoothstep(0.35, 0.95, r) * 0.5;
	float Soot = 1.0 - smoothstep(R - 0.34, R + 0.06, r + Rays * 0.35);
	float Crack = 1.0 - smoothstep(0.02, 0.13, FXN_Crack(FXN_Bent(p * 2.6 + s)));
	Crack *= 1.0 - smoothstep(R * 0.35, R * 0.80, r);
	float Ash = exp(-FXN_Sq((r - R * 0.80) / 0.10)) * smoothstep(0.35, 0.75, FXN_F(p * 6.0 + s));
	return float4(saturate(Soot * (0.80 + 0.35 * FXN_N(p * 9.0 + s))), 0.25 * FXN_N(p * 8.0 + s) * Soot - 0.55 * Crack, Crack, Ash);
}
""",
	"Frost": """
float4 FXN_Shape(float2 p, float4 Life, float Long)
{
	float r = length(p);
	float2 Way = p / max(r, 0.001);
	float s = Life.x * 41.0;
	float Grown = saturate(Life.z * 3.2);                                       // it shoots out in a third of a second
	Grown = 1.0 - (1.0 - Grown) * (1.0 - Grown);
	float Melt = smoothstep(0.55, 1.0, Life.y);
	float R = (0.70 + 0.30 * FXN_F(Way * 2.4 + s)) * Grown * (1.0 - 0.55 * Melt);
	// Ferns: a stem in each sixth of the circle, with needles that lean forward.
	float a = atan2(p.y, p.x) / 6.28318 * 6.0 + frac(s);
	float Id = floor(a) - 6.0 * floor(floor(a) / 6.0);                          // the same number on both sides of the seam
	float Off = (frac(a) - 0.5 - 0.12 * (FXN_N(float2(r * 5.0 + Id * 7.0, s)) - 0.5)) * 1.0472 * r;
	float Stem = 1.0 - smoothstep(0.006, 0.026, abs(Off));
	float Row = frac(r * 9.0 - abs(Off) * 7.0 + 0.3 * FXN_H1(Id + s));
	float Needle = smoothstep(0.30, 0.44, Row) * (1.0 - smoothstep(0.50, 0.72, Row)) * (1.0 - smoothstep(0.03, 0.26, abs(Off)));
	float Plate = 1.0 - smoothstep(0.02, 0.10, FXN_Crack(p * 3.4 + s));
	float On = 1.0 - smoothstep(max(R - 0.16, 0.0), max(R, 0.01), r + 0.10 * (FXN_N(p * 7.0 + s) - 0.5));
	float Ice = saturate(max(Stem, Needle * 0.85) + Plate * 0.45);
	float Rime = smoothstep(0.38, 0.72, FXN_F(p * 5.0 + s));
	return float4(On * saturate(0.22 + 0.55 * Ice + 0.30 * Rime) * (1.0 - 0.5 * Melt), (0.8 * Ice + 0.25 * Rime) * On, Ice, Melt);
}
""",
	"Water": """
float4 FXN_Shape(float2 p, float4 Life, float Long)
{
	float r = length(p);
	float2 Way = p / max(r, 0.001);
	float s = Life.x * 29.0;
	float Out = 1.0 - FXN_Sq(1.0 - saturate(Life.z * 5.0));
	float Dry = smoothstep(0.25, 1.0, Life.y);
	float R = (0.50 + 0.42 * FXN_F(Way * 2.1 + s)) * Out;
	float Body = 1.0 - smoothstep(R - 0.05, R, r);
	// Drops that flew further.
	float2 g = p * 4.5 + s, i = floor(g);
	float2 h = FXN_H2(i);
	float Drop = 1.0 - smoothstep(0.10, 0.16, length(frac(g) - 0.25 - 0.5 * h) / (0.5 + h.x));
	Drop *= step(0.45, h.y) * (1.0 - smoothstep(0.75, 1.0, r)) * Out * smoothstep(R, R + 0.05, r);
	float Wet = max(Body, Drop);
	float Left = smoothstep(Dry * 1.15 - 0.20, Dry * 1.15, FXN_F(p * 2.3 + s * 1.3) + 0.25 * (1.0 - r));
	float Lip = exp(-FXN_Sq((r - R + 0.03) / 0.03)) * Body;
	return float4(Wet * Left, 0.35 * Lip + 0.12 * Drop + 0.05 * sin(r * 26.0 - Life.z * 9.0) * exp(-Life.z * 2.2) * Body, Lip, Dry);
}
""",
	"Ink": """
float4 FXN_Shape(float2 p, float4 Life, float Long)
{
	float r = length(p);
	float2 Way = p / max(r, 0.001);
	float s = Life.x * 31.0;
	float Out = 1.0 - FXN_Sq(1.0 - saturate(Life.z * 4.0));
	float R = (0.40 + 0.26 * FXN_F(Way * 2.0 + s)) * Out;
	float Body = 1.0 - smoothstep(R - 0.03, R + 0.01, r);
	// Runners that end in a bead.
	float Run = 0.0, Bead = 0.0;
	for (int k = 0; k < 7; ++k)
	{
		float a = (k + 0.7 * FXN_H1(k * 3.3 + s)) * 0.89760;
		float2 d = float2(cos(a), sin(a));
		float Far = (0.55 + 0.38 * FXN_H1(k * 5.1 + s)) * Out;
		float x = dot(p, d), y = dot(p, float2(-d.y, d.x)) + 0.05 * sin(x * 9.0 + k);
		float Thin = lerp(0.075, 0.014, saturate(x / max(Far, 0.05)));
		Run = max(Run, step(0.0, x) * step(x, Far) * (1.0 - smoothstep(Thin * 0.7, Thin, abs(y))));
		Bead = max(Bead, 1.0 - smoothstep(0.030, 0.040, length(float2(x - Far, y))));
	}
	float On = max(max(Body, Run), Bead);
	float Fade = 1.0 - smoothstep(0.70, 1.0, Life.y + 0.25 * (FXN_F(p * 3.0 + s) - 0.5));
	return float4(On * Fade, 0.5 * On + 0.15 * FXN_N(p * 4.0 + s) * Body, FXN_F(p * 2.0 + s), Bead);
}
""",
	"Cut": """
float4 FXN_Shape(float2 p, float4 Life, float Long)
{
	float s = Life.x * 43.0;
	float Deep = 0.0, Chip = 0.0;
	if (Life.w < 0.5)
	{
		// One long gouge and a thin one beside it. x runs along it.
		for (int k = 0; k < 2; ++k)
		{
			float Half = k == 0 ? 0.94 : 0.55;
			float x = (p.x - (k == 0 ? 0.0 : 0.22)) / Half;
			float Wide = (k == 0 ? 0.15 : 0.07) * pow(saturate(1.0 - x * x), 0.6) * (0.75 + 0.5 * FXN_N(float2(p.x * 7.0 * Long + s, k + s)));
			float y = p.y - (k == 0 ? 0.0 : 0.34) - 0.10 * (1.0 - x * x) - 0.06 * (FXN_N(float2(p.x * 3.0 * Long + s, s)) - 0.5);
			float On = step(abs(x), 1.0);
			Deep = max(Deep, On * (1.0 - smoothstep(Wide * 0.35, Wide + 0.004, abs(y))));
			Chip = max(Chip, On * exp(-FXN_Sq((abs(y) - Wide * 1.25) / 0.055)) * smoothstep(0.45, 0.80, FXN_N(float2(p.x * 11.0 * Long, p.y * 13.0) + s)));
		}
	}
	else
	{
		// Broken stone: a crushed middle, and cracks that run outward and fork.
		float r = length(p);
		float Net = FXN_Crack(FXN_Bent(p * 2.3 + s));
		float Reach = 1.0 - smoothstep(0.55, 0.95, r + 0.45 * (FXN_F(p * 1.6 + s) - 0.5));
		Deep = (1.0 - smoothstep(0.015, 0.075 * (1.15 - r) + 0.02, Net)) * Reach;
		float Mid = 1.0 - smoothstep(0.10, 0.34, r + 0.15 * (FXN_N(p * 6.0 + s) - 0.5));
		Deep = max(Deep, Mid * smoothstep(0.35, 0.75, FXN_F(p * 7.0 + s)));
		Chip = max(Mid * 0.8, smoothstep(0.10, 0.16, Net) * (1.0 - smoothstep(0.16, 0.26, Net)) * Reach * 0.6) * smoothstep(0.35, 0.7, FXN_N(p * 12.0 + s));
	}
	return float4(saturate(max(Deep, Chip * 0.75)), Chip * 0.35 - Deep, Deep, Chip);
}
""",
	"Fork": """
float4 FXN_Shape(float2 p, float4 Life, float Long)
{
	float r = length(p);
	float s = Life.x * 47.0;
	float Line = 0.0, Side = 0.0;
	for (int k = 0; k < 6; ++k)
	{
		float a = (k + 0.8 * FXN_H1(k * 3.1 + s)) * 1.0472;
		float2 d = float2(cos(a), sin(a));
		float x = dot(p, d), Far = 0.55 + 0.42 * FXN_H1(k * 7.7 + s);
		float Bend = ((FXN_N(float2(x * 5.0 + k * 9.0, s)) - 0.5) * 0.45 + (FXN_N(float2(x * 14.0 + k * 5.0, s * 1.7)) - 0.5) * 0.14) * saturate(x * 3.0);
		float y = dot(p, float2(-d.y, d.x)) - Bend;
		float On = step(0.0, x) * (1.0 - smoothstep(Far * 0.8, Far, x));
		Line = max(Line, On * exp(-FXN_Sq(y / (0.030 - 0.018 * saturate(x)))));
		float y1 = y - (x - Far * 0.35) * 0.60 * step(Far * 0.35, x), y2 = y + (x - Far * 0.55) * 0.75 * step(Far * 0.55, x);
		Side = max(Side, On * max(exp(-FXN_Sq(y1 / 0.012)) * step(Far * 0.35, x), exp(-FXN_Sq(y2 / 0.010)) * step(Far * 0.55, x)));
	}
	float Fig = max(Line, Side * 0.8);
	float Haze = exp(-r * r * 5.0) * 0.45 + exp(-r * r * 60.0) * 0.4;
	return float4(saturate(Fig + Haze * smoothstep(0.2, 0.7, FXN_F(p * 5.0 + s))), -0.35 * Fig, Fig, Haze);
}
""",
}

# How the four numbers of the shape S become a surface. Stay fades the whole mark out at the end of its life.
SKIN = {
	# colour, roughness (as code), glow (as code)
	"Scorch": ("lerp(float3(0.010, 0.009, 0.009), float3(0.17, 0.155, 0.14), saturate(S.w))", "0.94",
		"pow(Col, 1.6) * S.z * pow(saturate(1.0 - Life.z / 2.2), 2.0) * (0.7 + 0.6 * FXN_N(p * 5.0 + Life.z * 3.0)) * 3.2"),
	"Frost": ("lerp(float3(0.20, 0.29, 0.35), float3(0.46, 0.56, 0.62), S.z)", "lerp(0.30, 0.10, S.w)",
		"Col * S.z * pow(saturate(1.0 - Life.z / 0.9), 2.0) * 0.8"),
	"Water": ("float3(0.012, 0.018, 0.022)", "lerp(0.05, 0.32, S.w)", "Col * S.z * pow(saturate(1.0 - Life.z / 0.5), 2.0) * 0.5"),
	"Ink": ("lerp(float3(0.004, 0.003, 0.012), float3(0.016, 0.008, 0.045), S.z)", "0.16", "0.0 * Col"),
	"Cut": ("lerp(float3(0.012, 0.012, 0.013), float3(0.30, 0.28, 0.25), saturate(S.w - S.z))", "0.88", "Col * S.z * pow(saturate(1.0 - Life.z / 0.35), 2.0) * 0.9"),
	"Fork": ("float3(0.014, 0.011, 0.018)", "0.80", "pow(Col, 1.5) * S.z * pow(saturate(1.0 - Life.z / 1.3), 2.0) * 3.4"),
}
COVER = {"Scorch": 0.94, "Frost": 0.86, "Water": 0.62, "Ink": 0.96, "Cut": 0.92, "Fork": 0.80}
RELIEF = {"Scorch": 0.030, "Frost": 0.026, "Water": 0.018, "Ink": 0.022, "Cut": 0.055, "Fork": 0.018}

READ = """float2 p = (UV - 0.5) * 2.0;
float3 Col = max(Tint.rgb, 0.001);
float4 S = FXN_Shape(p, Life, Long);
"""

# The ripple. Everything outside it gets its own place back.
WARP = """
float Aspect = max(Edge.z, 0.1);
float2 d = (UV - Wave.xy) * float2(Aspect, 1.0);
float r = max(length(d), 0.0001);
float w = (r - Wave.z) / 0.050;
float Push = -w * exp(-w * w) * 2.33 * Wave.w;                 // 2.33 makes the largest shift equal to Wave.w
return clamp(UV + d / r * Push / float2(Aspect, 1.0), 0.0015, 0.9985);
"""
# How far a point lies in the margin of the picture: 0 in the middle, where all that matters happens.
RIM = """
float2 q = abs(UV - 0.5) * 2.0;
float Out = length(pow(q, 3.0));
"""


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
		mark = "Dcl%d_" % self.codes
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
		return (self.node("VectorParameter", ParameterName=name, DefaultValue=unreal.LinearColor(*value)), "RGBA")


def fresh(name):
	path = FOLDER + "/" + name
	store = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
	if store.does_asset_exist(path):
		material = need(store.load_asset(path), "cannot load " + path)
	else:
		material = need(unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew()), "cannot create " + path)
	MEL.delete_all_material_expressions(material)
	return material


def keep(material):
	errors = [str(e) for e in MEL.recompile_material(material)]
	need(not errors, "%s does not compile: %s" % (material.get_name(), "; ".join(errors)))
	need(unreal.get_editor_subsystem(unreal.EditorAssetSubsystem).save_loaded_asset(material, False), "could not save " + material.get_name())
	unreal.log("GLOAM made %s/%s" % (FOLDER, material.get_name()))


# ---------------------------------------------------------------- Marks on the floor

def make_mark(kind):
	material = fresh("M_Decal" + kind)
	material.set_editor_property("MaterialDomain", pick(unreal.MaterialDomain, "MD_DeferredDecal"))
	material.set_editor_property("BlendMode", pick(unreal.BlendMode, "BLEND_Translucent"))
	material.set_editor_property("ShadingModel", pick(unreal.MaterialShadingModel, "MSM_DefaultLit"))
	g = Graph(material)
	pins = dict(UV=g.node("TextureCoordinate"), Life=g.vector("Life", (0.3, 0.2, 3.0, 1.0)), Tint=g.vector("Tint", (0.9, 0.5, 0.2, 1.0)), Long=g.scalar("Long", 1.0))
	helpers = NOISE + SHAPES[kind]
	colour, rough, glow = SKIN[kind]
	stay = "(1.0 - smoothstep(0.78, 1.0, Life.y))"
	g.out(g.code(READ + "return %s;" % colour, 3, helpers, "colour", **pins), "MP_BaseColor")
	# Whatever the shape does, nothing may reach the edge of the square.
	g.out(g.code(READ + "float2 Side = 1.0 - smoothstep(0.93, 1.0, abs(p));\nreturn saturate(S.x) * Side.x * Side.y * %s * %.2f;" % (stay, COVER[kind]), 1, helpers, "cover", **pins), "MP_Opacity")
	g.out(g.code(READ + "return %s;" % rough, 1, helpers, "roughness", **pins), "MP_Roughness")
	g.out(g.code(READ + "return max(%s, 0.0) * %s;" % (glow, stay), 3, helpers, "glow while it is fresh", **pins), "MP_EmissiveColor")
	g.out(g.code("""float2 p = (UV - 0.5) * 2.0;
const float e = 0.018;
float a = FXN_Shape(p, Life, Long).y;
float2 Slope = float2(FXN_Shape(p + float2(e, 0.0), Life, Long).y - a, (FXN_Shape(p + float2(0.0, e), Life, Long).y - a)) / e;
return normalize(float3(-Slope.x * %.3f / max(Long, 0.1) + 0.0 * Tint.r, -Slope.y * %.3f, 1.0));""" % (RELIEF[kind] * 4.0, RELIEF[kind] * 4.0), 3, helpers, "relief", **pins), "MP_Normal")
	keep(material)


# ---------------------------------------------------------------- The picture

def make_picture():
	material = fresh("M_FxPicture")
	material.set_editor_property("MaterialDomain", pick(unreal.MaterialDomain, "MD_PostProcess"))
	material.set_editor_property("BlendableLocation", pick(unreal.BlendableLocation, "BL_SceneColorAfterTonemapping"))
	g = Graph(material)
	place = (g.node("ScreenPosition"), "ViewportUV")
	# The numbers here do nothing: without the game the picture stays as it is.
	wave, edge, tint = g.vector("Wave", (0.5, 0.5, 0, 0)), g.vector("Edge", (0, 0, 1.778, 0)), g.vector("EdgeTint", (1, 1, 1, 1))
	moved = g.code(WARP, 2, "", "the ripple", UV=place, Wave=wave, Edge=edge)

	def look(where):
		return (g.node("SceneTexture", {"Coordinates": where}, SceneTextureId=pick(unreal.SceneTextureId, "PPI_PostProcessInput0"), bFiltered=True), "Color")

	taps = {"Here": look(moved)}
	for index, step in enumerate((-2.0, -1.0, 1.0, 2.0)):
		taps["T%d" % index] = look(g.code(RIM + "return clamp(Moved + (UV - 0.5) * smoothstep(0.42, 1.15, Out) * Edge.x * %.4f, 0.0015, 0.9985);" % (step * 0.014), 2, "", "along the ray outward",
			UV=place, Moved=moved, Edge=edge))
	g.out(g.code(RIM + """float Rim = smoothstep(0.42, 1.15, Out);
float3 Mean = (Here.rgb * 2.0 + T0.rgb + T1.rgb + T2.rgb + T3.rgb) / 6.0;
float3 Now = lerp(Here.rgb, Mean, saturate(Rim * Edge.x * 3.0));
float Grey = dot(Now, float3(0.30, 0.59, 0.11));
return lerp(Now, Grey * (0.35 + EdgeTint.rgb), saturate(Rim * Edge.y));""", 3, "", "blur and colour at the edges", UV=place, Edge=edge, EdgeTint=tint, **taps), "MP_EmissiveColor")
	keep(material)


def main():
	problems = []
	jobs = [("M_Decal" + kind, lambda kind=kind: make_mark(kind)) for kind in SHAPES] + [("M_FxPicture", make_picture)]
	for name, job in jobs:
		try:
			job()
		except Exception as error:
			problems.append("%s: %s" % (name, error))
			unreal.log_warning("GLOAM problem: " + problems[-1])
	need(not problems, "marks and picture failed: " + " | ".join(problems))
	unreal.log("GLOAM marks and picture are ready")


if __name__ == "__main__":
	main()
