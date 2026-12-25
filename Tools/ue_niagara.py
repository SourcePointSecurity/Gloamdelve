"""Builds the real particle systems of Gloamdelve and their materials in /Game/Fx/Niagara.

Run it through the gate (PowerShell), after ue_fx.py and ue_import.py (it borrows helpers and the mesh SM_FxShard):
  & C:\\Games\\Gloamdelve\\Tools\\unreal_gate.ps1 -Script C:\\Games\\Gloamdelve\\Tools\\ue_niagara.py -Log C:\\path\\niagara.log -More "-EnablePlugins=NiagaraToolsets -AllowCommandletRendering"

How: the editor's own library for Niagara stacks is C++ only, but the engine ships a plugin (NiagaraToolsets, prebuilt) that wraps it, and
its functions can be called from Python with JSON through ToolsetRegistry.execute_tool. The plugin is needed for this run only, not by the
game. Nearly everything a particle does is written here as plain expressions in "set parameters" modules, so that little depends on the
names inside engine modules. Only sparks, drops and splinters use the engine's collision module; if such a system does not compile, it is
built again without it and bounces on the floor alone.

  NS_GloamSparks   sparks that fly, bounce off walls and floor        NS_GloamShards   splinters (a mesh) that tumble and lie still
  NS_GloamEmbers   embers with lift, carried by whirls                NS_GloamLeaves   leaves that sail down, and silt
  NS_GloamSplash   drops, spray, rings on the floor                   NS_GloamSwarm    a held swarm around a point
  NS_GloamBubbles  bubbles that wobble up and pop                     NS_GloamRibbon   a held ribbon behind something that moves
  NS_GloamSmoke    lit smoke or steam, with heat inside               NS_GloamSweep    the ribbon of a blow
  NS_GloamBolt     a jagged line from here to there                   NS_GloamShock    a ring that bends the picture, and dust
  NS_GloamColumn   held motes that rise in a column (loot, fire)      NS_GloamFizz     the same with bubbles

User parameters are the same everywhere and are set by Source/Gloamdelve/Fx/GloamSparks.cpp; change them in both places.
Emitters called Mass run on the graphics card and get a count of 0 at the small level.
Safe to run again: a system is only built anew when its description here has changed. With the environment variable GLOAM_NIAGARA_FORCE=1
all are. What was made, and every complaint of Niagara, is written to Saved/GloamNiagara.json. A system that fails is not left behind, and
the game then keeps the old effect in its place.
"""
import hashlib
import json
import os
import sys

import unreal

try:
	HERE = os.path.dirname(os.path.abspath(__file__))
except NameError:
	HERE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools")
if HERE not in sys.path:
	sys.path.insert(0, HERE)
import ue_fx                                                  # Graph, need, pick, NOISE; it does nothing on import

need, pick, NOISE = ue_fx.need, ue_fx.pick, ue_fx.NOISE
MEL = unreal.MaterialEditingLibrary
FOLDER = "/Game/Fx/Niagara"
TOOLSET = "NiagaraToolsets.NiagaraToolset_System"
TEMPLATE = "/Niagara/DefaultAssets/Templates/Emitters/Minimal.Minimal"
SPLINTER = "/Game/Meshes/SM_FxShard.SM_FxShard"
TAG = "GloamBuild"

# ---------------------------------------------------------------- Materials
# C: colour of the particle, its last number is how much of it is there. D: dice, age 0..1, and two numbers of the system.

SPARK = """
float2 p = (UV - 0.5) * 2.0;
float Thin = max(1.0 - p.y * p.y, 0.0);
float w = abs(p.x) / max(0.55 * Thin, 0.03);
float a = exp(-w * w * 3.0) * Thin * smoothstep(1.0, 0.7, abs(p.x));
float Hot = exp(-w * w * 16.0) * Thin;
float3 Deep = pow(max(C.rgb, 0.0001), 1.25);
return float4((Deep * 1.2 + (Deep + max(Deep.r, max(Deep.g, Deep.b))) * 0.8 * Hot) * a * C.a * Soft, 0.0);
"""
MOTE = """
float2 p = (UV - 0.5) * 2.0;
float r2 = dot(p, p);
float a = exp(-r2 * 4.5) * (1.0 - smoothstep(0.55, 1.0, r2));
float Hot = exp(-r2 * 30.0);
float3 Deep = pow(max(C.rgb, 0.0001), 1.25);
return float4((Deep * a + (Deep * 0.7 + 0.45 * max(Deep.r, max(Deep.g, Deep.b))) * Hot) * C.a * Soft, 0.0);
"""
DROP = """
float2 p = (UV - 0.5) * 2.0;
float r = length(p * float2(1.0, 0.92));
float a = 1.0 - smoothstep(0.62, 0.80, r);
float Rim = smoothstep(0.15, 0.72, r);
float2 q = p - float2(-0.24, 0.28);
float Shine = exp(-dot(q, q) * 24.0);
float3 Col = C.rgb * (0.20 + 0.85 * Rim) + Shine * 0.9;
return float4(Col * a * C.a * Soft, a * C.a * Soft * (0.20 + 0.35 * Rim));
"""
BUBBLE = """
float2 p = (UV - 0.5) * 2.0;
float r = length(p);
float Pop = smoothstep(0.90, 1.0, D.y);
float Skin = (r - 0.74 - 0.16 * Pop) / lerp(0.085, 0.03, Pop);
float An = atan2(p.y, p.x);
float Torn = lerp(1.0, step(0.45, frac(An * 2.2 + D.x * 7.0)), Pop);
float a = exp(-Skin * Skin) * (0.55 + 0.45 * saturate(p.y - p.x)) * Torn + 0.05 * step(r, 0.74) * (1.0 - Pop);
float2 q = p - float2(-0.34, 0.36);
float2 s = p - float2(0.30, -0.36);
float Shine = (exp(-dot(q, q) * 42.0) + 0.35 * exp(-dot(s, s) * 60.0)) * (1.0 - Pop);
float3 Film = C.rgb * (0.85 + 0.25 * sin(float3(0.0, 2.1, 4.2) + An * 2.0 + D.x * 20.0 + D.y * 6.0));
return float4((Film * a + Shine * 0.8) * C.a * Soft, a * 0.25 * C.a * Soft);
"""
FOOT = """
float2 p = (UV - 0.5) * 2.0;
float r = length(p);
float Edge = (r - 0.80) / 0.07, Inner = (r - 0.52) / 0.06;
float a = (exp(-Edge * Edge) + 0.35 * exp(-Inner * Inner)) * (1.0 - smoothstep(0.92, 1.0, r));
return float4(C.rgb * a * C.a, a * C.a * 0.15);
"""
SMOKE = """
float2 p = (UV - 0.5) * 2.0;
float r2 = dot(p, p);
float2 q = p * 1.25 + D.x * 23.0 + float2(0.0, -D.y * 0.7);
float Warp = FXN_N(q * 1.7 + 4.0);
float Cloud = FXN_F(q + Warp * 0.6);
float Up = FXN_F(q + Warp * 0.6 + float2(-0.12, 0.16));
float a = smoothstep(0.20 + 0.45 * D.y, 1.02, Cloud * 0.95 + 0.60 * (1.0 - r2)) * (1.0 - smoothstep(0.40, 1.0, r2));
float Shade = 0.45 + 0.75 * saturate(0.55 + (Cloud - Up) * 3.4);
float Heat = saturate(Cloud * 1.7 - 0.40) * saturate(1.0 - r2) * D.w;
return float4(Shade, saturate(a) * C.a * Soft, Heat, 0.0);
"""
LEAF = """
float2 p = (UV - 0.5) * 2.0;
float Bend = p.x + 0.14 * sin(p.y * 3.0 + D.x * 6.0);
float w = 0.46 * (1.0 - p.y * p.y) * (0.78 - 0.22 * p.y);
float a = step(abs(Bend), w);
float Vein = 0.60 + 0.40 * smoothstep(0.0, 0.08, abs(Bend)) + 0.12 * sin(p.y * 22.0 - abs(Bend) * 18.0);
return float4(Vein, a * step(0.02, C.a), 0.0, 0.0);
"""
RIBBON = """
float y = (UV.y - 0.5) * 2.0;
float Flow = FXN_F(float2(UV.x * 5.0 - Now * 1.6, UV.y * 2.2 + D.x * 9.0));
float Body = exp(-y * y * 3.6) * (1.0 - smoothstep(0.75, 1.0, abs(y)));
float Hair = smoothstep(0.42, 0.85, Flow) * Body;
float Core = exp(-y * y * 40.0);
float3 Deep = pow(max(C.rgb, 0.0001), 1.25);
return float4((Deep * (0.35 * Body + 0.9 * Hair) + (Deep + 0.4 * max(Deep.r, max(Deep.g, Deep.b))) * Core * 0.55) * C.a, Body * C.a * 0.10);
"""
BOLT = """
float y = (UV.y - 0.5) * 2.0;
float Core = exp(-y * y * 110.0);
float Halo = exp(-abs(y) * 5.0) * (1.0 - smoothstep(0.6, 1.0, abs(y)));
float3 Deep = pow(max(C.rgb, 0.0001), 1.3);
return float4((Deep * Halo * 0.55 + (Deep * 0.6 + 0.8 * max(Deep.r, max(Deep.g, Deep.b))) * Core) * C.a, 0.0);
"""
BEND = """
float2 p = (UV - 0.5) * 2.0;
float r = length(p);
float Wave = (r - 0.78) / 0.13;
return p / max(r, 0.001) * (-Wave * exp(-Wave * Wave)) * D.w * (1.0 - smoothstep(0.90, 1.0, r)) * Soft;
"""


def pins(g, fade):
	links = dict(UV=g.node("TextureCoordinate"), C=(g.node("ParticleColor"), "RGBA"), D=(g.node("DynamicParameter"), "RGBA"))
	if fade > 0.0:
		links["Soft"] = g.node("DepthFade", FadeDistanceDefault=fade, OpacityDefault=1.0)
	return links


def unlit(code, fade=0.0, now=False, noise=False):
	def fill(g):
		links = pins(g, fade)
		if now:
			links["Now"] = g.node("Time")
		skin = g.code(code, 4, NOISE if noise else "", "draws the particle", **links)
		g.out(g.mask(skin, "rgb"), "MP_EmissiveColor")
		g.out(g.mask(skin, "a"), "MP_Opacity")
	return fill


def fill_smoke(g):
	skin = g.code(SMOKE, 4, NOISE, "draws a puff", **pins(g, 34.0))
	colour = g.mul((g.node("ParticleColor"), "RGB"), g.mask(skin, "r"))
	g.out(colour, "MP_BaseColor")
	g.out(g.node("Constant", R=1.0), "MP_Roughness")
	g.out(g.node("Constant", R=0.0), "MP_Specular")
	warm = g.mul(g.node("Constant3Vector", Constant=unreal.LinearColor(3.2, 0.95, 0.20, 0.0)), g.mask(skin, "b"))
	g.out(g.node("Add", {"A": g.mul(colour, g.node("Constant", R=0.05)), "B": warm}), "MP_EmissiveColor")
	g.out(g.mask(skin, "g"), "MP_Opacity")


def fill_leaf(g):
	skin = g.code(LEAF, 4, "", "cuts out a leaf", **pins(g, 0.0))
	colour = g.mul((g.node("ParticleColor"), "RGB"), g.mask(skin, "r"))
	g.out(colour, "MP_BaseColor")
	g.out(g.mul(colour, g.node("Constant", R=0.12)), "MP_EmissiveColor")
	g.out(g.node("Constant", R=0.7), "MP_Roughness")
	g.out(g.mask(skin, "g"), "MP_OpacityMask")


def fill_splinter(g):
	colour = g.node("ParticleColor")
	g.out(g.mul((colour, "RGB"), g.node("Constant", R=0.55)), "MP_BaseColor")
	g.out(g.mul((colour, "RGB"), (colour, "A")), "MP_EmissiveColor")
	g.out(g.node("Constant", R=0.14), "MP_Roughness")
	g.out(g.node("Constant", R=0.8), "MP_Specular")


def fill_bend(g):
	g.material.set_editor_property("RefractionMethod", pick(unreal.RefractionMode, "RM_2DOffset"))
	links = pins(g, 40.0)
	links.pop("C")
	g.out(g.code(BEND, 2, "", "bends the picture", **links), "MP_Refraction")
	g.out(g.node("Constant", R=0.0), "MP_Opacity")


SPRITE, BAND, SOLID = "MATUSAGE_NiagaraSprites", "MATUSAGE_NiagaraRibbons", "MATUSAGE_NiagaraMeshParticles"
MATERIALS = [
	# name, blend, lit, filled by, used with
	("M_NiSpark", "BLEND_AlphaComposite", False, unlit(SPARK, 8.0), SPRITE),
	("M_NiMote", "BLEND_AlphaComposite", False, unlit(MOTE, 14.0), SPRITE),
	("M_NiDrop", "BLEND_AlphaComposite", False, unlit(DROP, 6.0), SPRITE),
	("M_NiBubble", "BLEND_AlphaComposite", False, unlit(BUBBLE, 8.0), SPRITE),
	("M_NiFoot", "BLEND_AlphaComposite", False, unlit(FOOT), SPRITE),
	("M_NiSmoke", "BLEND_Translucent", True, fill_smoke, SPRITE),
	("M_NiLeaf", "BLEND_Masked", True, fill_leaf, SPRITE),
	("M_NiBend", "BLEND_Translucent", False, fill_bend, SPRITE),
	("M_NiRibbon", "BLEND_AlphaComposite", False, unlit(RIBBON, 0.0, True, True), BAND),
	("M_NiBolt", "BLEND_AlphaComposite", False, unlit(BOLT), BAND),
	("M_NiSplinter", "BLEND_Opaque", True, fill_splinter, SOLID),
]


def make_material(name, blend, lit, fill, usage_name):
	path = FOLDER + "/" + name
	store = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
	if store.does_asset_exist(path):
		material = need(store.load_asset(path), "cannot load " + path)
	else:
		material = need(unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew()), "cannot create " + path)
	MEL.delete_all_material_expressions(material)
	material.set_editor_property("BlendMode", pick(unreal.BlendMode, blend))
	material.set_editor_property("ShadingModel", pick(unreal.MaterialShadingModel, "MSM_DefaultLit" if lit else "MSM_Unlit"))
	material.set_editor_property("TwoSided", True)
	if blend == "BLEND_Translucent" and lit:
		material.set_editor_property("TranslucencyLightingMode", pick(unreal.TranslucencyLightingMode, "TLM_VolumetricNonDirectional"))
	fill(ue_fx.Graph(material))
	usage = pick(unreal.MaterialUsage, usage_name)
	MEL.set_base_material_usage(material, usage, True)
	errors = [str(e) for e in MEL.recompile_material(material)]
	need(not errors, "%s does not compile: %s" % (name, "; ".join(errors)))
	need(MEL.has_material_usage(material, usage), "%s is not marked as %s" % (name, usage_name))
	need(store.save_loaded_asset(material, False), "could not save " + name)
	unreal.log("GLOAM made " + path)


# ---------------------------------------------------------------- Talking to Niagara

NIAGARA, CORE = "/Script/Niagara.", "/Script/CoreUObject."
FLOAT, INT, POINT = NIAGARA + "NiagaraFloat", NIAGARA + "NiagaraInt32", NIAGARA + "NiagaraPosition"
VEC2, VEC3, VEC4, QUAT, COLOUR = CORE + "Vector2f", CORE + "Vector3f", CORE + "Vector4f", CORE + "Quat4f", CORE + "LinearColor"
HLSL = "/Script/NiagaraEditor.NiagaraExt_StackInputData_HlslExpression"


def ref(path):
	return {"refPath": path}


def kind(path):
	return {"classStructOrEnum": ref(path)}


def ask(tool, **values):
	"""Calls one function of the toolset. Raises what it complains about; None while its answer is not there yet."""
	result = unreal.ToolsetRegistry.execute_tool(TOOLSET, tool, json.dumps(values))
	need(result, tool + ": no answer at all")
	error = str(result.get_editor_property("error") or "")
	need(not error, "%s: %s" % (tool, error))
	text = str(result.get_editor_property("value") or "")
	if not text:
		return None
	answer = json.loads(text)
	return answer.get("returnValue", answer) if isinstance(answer, dict) else answer


def get(data, name, other=None):
	"""A field of an answer, whatever the case of its first letter."""
	if isinstance(data, dict):
		for key, value in data.items():
			if key.lower() == name.lower():
				return value
	return other


def plain(name):
	return "".join(c for c in str(name).lower() if c.isalnum())


class Builder:
	def __init__(self, name, notes):
		self.name, self.path, self.notes = name, "%s/%s.%s" % (FOLDER, name, name), notes
		ask("CreateNiagaraSystem", AssetName=name, AssetPath=FOLDER, TemplateSystem=None)
		self.users()

	def where(self, emitter, script=None, module=None, **more):
		place = {"system": ref(self.path), "emitterName": emitter}
		if script:
			place["scriptName"] = script
		if module:
			place["moduleName"] = module
		place.update(more)
		return place

	def users(self):
		variables = []
		for name, value in USERS:
			if isinstance(value, float):
				variables.append({"name": "User." + name, "type": kind(FLOAT), "defaultValue": {"struct": ref(FLOAT), "value": {"value": value}}})
			elif len(value) == 3:
				variables.append({"name": "User." + name, "type": kind(VEC3), "defaultValue": {"struct": ref(CORE + "Vector"), "value": dict(zip("xyz", value))}})
			else:
				variables.append({"name": "User." + name, "type": kind(COLOUR), "defaultValue": {"struct": ref(COLOUR), "value": dict(zip("rgba", value))}})
		try:
			ask("AddUserVariables", System=ref(self.path), VariablesToAdd=variables)
		except RuntimeError as problem:
			self.notes.append("defaults of the user parameters were refused, so they start at 0: %s" % problem)
			for one in variables:
				one.pop("defaultValue", None)
			ask("AddUserVariables", System=ref(self.path), VariablesToAdd=variables)

	def emitter(self, name, gpu):
		ask("AddEmitter", System=ref(self.path), TemplateEmitter=ref(TEMPLATE), EmitterName=name)
		if gpu:
			self.emitter_data(name, {"SimTarget": "GPUComputeSim"}, True)
			# The game gives each running system real bounds; these are for looking at it in the editor.
			self.emitter_data(name, {"CalculateBoundsMode": "Fixed"}, False)

	def emitter_data(self, name, values, must):
		try:
			ask("SetEmitterData", EmitterRef=self.where(name), EmitterData={"propertyValues": json.dumps(values)})
		except RuntimeError as problem:
			need(not must, str(problem))
			self.notes.append("%s: %s" % (name, problem))

	def topology(self, emitter, script, module):
		return ask("GetModuleTopology", ModuleRef=self.where(emitter, script, module)) or {}

	def value(self, emitter, script, module, wanted, data, must=True):
		"""Sets one input. The name is looked up among those the module has, without regard to blanks and case."""
		names = [str(get(one, "name", "")) for one in get(self.topology(emitter, script, module), "inputs", [])]
		found = [n for n in names if plain(n) == plain(wanted)] or [n for n in names if plain(n).endswith(plain(wanted))]
		try:
			need(found, "%s has no input %s, only %s" % (module, wanted, ", ".join(names)))
			ask("SetStackInputData", StackInputRef=self.where(emitter, script, module, inputNameStack=[found[0]]), InputData=data)
		except RuntimeError as problem:
			need(not must, str(problem))
			self.notes.append("%s: %s" % (emitter, problem))

	def number(self, emitter, script, module, wanted, value, must=True):
		self.value(emitter, script, module, wanted, {"struct": ref(INT), "value": {"value": value}}, must)

	def code(self, emitter, script, module, wanted, text, must=True):
		self.value(emitter, script, module, wanted, {"struct": ref(HLSL), "value": {"hlslExpression": " ".join(text.split())}}, must)

	def module(self, emitter, script, asset):
		made = ask("AddModule", ModuleLocationRef=self.where(emitter, script), ModuleAsset=ref("%s.%s" % (asset, asset.rsplit("/", 1)[1])))
		return need(str(get(made, "moduleName", "")), "no name for " + asset)

	def set(self, emitter, script, entries):
		"""One module that sets several values at once. All of them read what was there before the module."""
		made = ask("AddSetParametersModule", ModuleLocationRef=self.where(emitter, script),
			Parameters=[{"variable": {"name": "Particles." + name, "type": kind(shape)}} for name, shape, _ in entries])
		module = need(str(get(made, "moduleName", "")), "no name for a set of parameters")
		for name, _, text in entries:
			self.code(emitter, script, module, "Particles." + name, text)

	def renderer(self, emitter, class_name, steps):
		if class_name != "NiagaraSpriteRendererProperties":           # the template brings one for sprites
			ask("RemoveRenderer", RendererRef=self.where(emitter, rendererIndex=0))
			ask("AddRenderer", NewRendererLocation=self.where(emitter), RendererClass=ref(NIAGARA + class_name))
		for step, must in steps:
			try:
				ask("SetRendererData", RendererRef=self.where(emitter, rendererIndex=0), RendererData={"propertyValues": json.dumps(step)})
			except RuntimeError as problem:
				need(not must, str(problem))
				self.notes.append("%s: %s" % (emitter, problem))

	def finish(self):
		"""Compiles, saves (which waits for the compiler) and returns what Niagara complains about."""
		store = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
		ask("GetSystemCompileState", System=ref(self.path))           # asks for the compile; there is no answer before it is done
		asset = need(store.load_asset(self.path), "cannot find " + self.path)
		need(store.save_loaded_asset(asset, False), "could not save " + self.name)
		state = ask("GetSystemCompileState", System=ref(self.path))
		if state is None:
			self.notes.append("the state of the compile is not known yet; the game leaves the system out if it is not valid")
			return []
		wrong = []
		for script in get(state, "scripts", []):
			status = str(get(script, "lastCompileStatus", ""))
			events = [str(get(e, "message", "")) for e in get(script, "compileEvents", []) if str(get(e, "severity", "")).lower().endswith("error")]
			if events or status.lower().endswith("error"):
				wrong.append("%s %s: %s" % (get(script, "emitterName", ""), get(script, "scriptName", ""), "; ".join(events) or get(script, "errorSummary", status)))
		if get(state, "bHasErrors", False) and not wrong:
			wrong.append("Niagara reports errors without a text")
		return wrong


# ---------------------------------------------------------------- What the systems have in common

USERS = [
	("Tint", (1.0, 0.6, 0.25, 1.0)), ("Glow", 4.0),
	("Count", 24.0), ("Mass", 0.0),                       # bursts: how many. Held systems: how many a second
	("Way", (0.0, 0.0, 1.0)), ("Spread", 0.6), ("Speed", 500.0), ("Size", 3.0), ("Life", 0.8),
	("Pull", -980.0), ("Drag", 0.8), ("Bounce", 0.4), ("Whirl", 0.0),
	("Radius", 20.0), ("Reach", (300.0, 0.0, 0.0)), ("FloorZ", 0.0), ("Heat", 0.0), ("Degrees", 120.0),
]

ES, EU, PS, PU = "EmitterSpawnScript", "EmitterUpdateScript", "ParticleSpawnScript", "ParticleUpdateScript"
O = "Engine.Owner.Position"
DT = "Engine.DeltaTime"
AGE = "Particles.NormalizedAge"
DICE = [("GloamDice", VEC4, "float4(rand(1.0), rand(1.0), rand(1.0), rand(1.0))"), ("GloamMore", VEC4, "float4(rand(1.0), rand(1.0), rand(1.0), rand(1.0))")]
FLAT = "sqrt(max(1.0 - (2.0 * Particles.GloamDice.x - 1.0) * (2.0 * Particles.GloamDice.x - 1.0), 0.0))"
BALL = [("GloamWay", VEC3, "float3(%s * cos(6.2832 * Particles.GloamDice.y), %s * sin(6.2832 * Particles.GloamDice.y), 2.0 * Particles.GloamDice.x - 1.0)" % (FLAT, FLAT))]
THROW = "normalize(User.Way * (1.0 - User.Spread) + Particles.GloamWay * User.Spread + float3(0.0, 0.0, 0.001)) * User.Speed * (0.30 + 0.70 * Particles.GloamDice.w)"
LIFE = "User.Life * (0.55 + 0.70 * Particles.GloamMore.x)"
NEAR = O + " + Particles.GloamWay * User.Radius * Particles.GloamDice.z"
WIND = """float3(sin(Particles.Position.z * 0.011 + Engine.Time * 0.9) + cos(Particles.Position.y * 0.013 + Particles.GloamDice.x),
	sin(Particles.Position.x * 0.013 + Particles.GloamDice.y) + cos(Particles.Position.z * 0.011 - Engine.Time * 0.7),
	sin(Particles.Position.y * 0.011) + cos(Particles.Position.x * 0.012 + Engine.Time * 0.5))"""


def start(speed=THROW, place=NEAR, life=LIFE):
	return [DICE, BALL, [("Lifetime", FLOAT, life), ("Velocity", VEC3, speed), ("Position", POINT, place)]]


# Motion of our own: for the graphics card, and wherever nothing has to bounce off walls.
PUSH = [("Velocity", VEC3, "(Particles.Velocity + (float3(0.0, 0.0, User.Pull) + %s * User.Whirl) * %s) * max(1.0 - User.Drag * %s, 0.0)" % (WIND, DT, DT))]
GO = [("Position", POINT, "Particles.Position + Particles.Velocity * " + DT)]
LOW = "(step(Particles.Position.z, User.FloorZ + 1.5) * step(Particles.Velocity.z, 0.0))"
FLOOR = [("Velocity", VEC3, "Particles.Velocity * (float3(1.0, 1.0, 1.0) + float3(-0.4, -0.4, -1.0 - User.Bounce) * %s)" % LOW),
	("Position", POINT, "float3(Particles.Position.x, Particles.Position.y, max(Particles.Position.z, User.FloorZ + 1.5))")]
FALL = [PUSH, GO, FLOOR]


def seen(alpha, dynamic_z="0.0", dynamic_w="0.0", colour="User.Tint.xyz * User.Glow"):
	return [("Color", COLOUR, "float4(%s, saturate(%s) * User.Tint.w)" % (colour, alpha)),
		("DynamicMaterialParameter", VEC4, "float4(Particles.GloamDice.z, %s, %s, %s)" % (AGE, dynamic_z, dynamic_w))]


OUT = "(1.0 - %s) * 2.2" % AGE                              # full for a good half of the life, then going
OUT_SOFT = "(1.0 - {0}) * (1.0 - {0}) * min({0} * 10.0, 1.0)".format(AGE)
PACE = "sqrt(dot(Particles.Velocity, Particles.Velocity) + 1.0)"


class E:
	"""One emitter. held: goes on until it is told to stop; count and mass are then a second. solid: bounces off real walls."""
	def __init__(self, name, skin, birth, live, count, gpu=False, held=False, solid=False, look="sprite", draw=None):
		self.name, self.skin, self.birth, self.live, self.count = name, skin, birth, live, count
		self.gpu, self.held, self.solid, self.look, self.draw = gpu, held, solid, look, draw or {}

	def words(self):
		return repr((self.name, self.skin, self.birth, self.live, self.count, self.gpu, self.held, self.solid, self.look, sorted(self.draw.items())))

	def build(self, b, walls):
		b.emitter(self.name, self.gpu)
		b.number(self.name, EU, "EmitterState", "Life Cycle Mode", 1, False)      # 1: itself
		b.number(self.name, EU, "EmitterState", "Loop Behavior", 0 if self.held else 1)        # 0: for ever, 1: once
		if not self.held:
			b.value(self.name, EU, "EmitterState", "Loop Duration", {"struct": ref(FLOAT), "value": {"value": 0.25}}, False)
		if self.held:
			made = b.module(self.name, EU, "/Niagara/Modules/Emitter/SpawnRate")
			b.code(self.name, EU, made, "SpawnRate", "max(%s, 0.0)" % self.count)
		else:
			made = b.module(self.name, EU, "/Niagara/Modules/Emitter/SpawnBurst_Instantaneous")
			b.code(self.name, EU, made, "Spawn Count", "int(max(%s, 0.0) + 0.5)" % self.count)
		for entries in self.birth:
			b.set(self.name, PS, entries)
		if self.solid:
			if walls:
				made = b.module(self.name, PU, "/Niagara/Modules/Update/Forces/GravityForce")
				b.code(self.name, PU, made, "Gravity", "float3(0.0, 0.0, User.Pull)")
				made = b.module(self.name, PU, "/Niagara/Modules/Update/Forces/Drag")
				b.code(self.name, PU, made, "Drag", "User.Drag")
				made = b.module(self.name, PU, "/Niagara/Modules/Collision/Collision")
				b.code(self.name, PU, made, "Restitution", "User.Bounce", False)
				b.value(self.name, PU, made, "Friction", {"struct": ref(FLOAT), "value": {"value": 0.25}}, False)
				b.module(self.name, PU, "/Niagara/Modules/Solvers/SolveForcesAndVelocity")
				b.set(self.name, PU, FLOOR)                       # nothing falls through the floor, whatever the traces say
			else:
				for entries in FALL:
					b.set(self.name, PU, entries)
		for entries in self.live:
			b.set(self.name, PU, entries)
		skin = ref("%s/%s.%s" % (FOLDER, self.skin, self.skin))
		if self.look == "ribbon":
			b.renderer(self.name, "NiagaraRibbonRendererProperties", [({"Material": skin}, True)] + [({k: v}, False) for k, v in self.draw.items()])
		elif self.look == "mesh":
			b.renderer(self.name, "NiagaraMeshRendererProperties", [({"Meshes": [{"Mesh": ref(SPLINTER)}]}, True), ({"bOverrideMaterials": True}, True),
				({"OverrideMaterials": [{"ExplicitMat": skin}]}, True), ({"bCastShadows": False}, False)])
		else:
			b.renderer(self.name, "NiagaraSpriteRendererProperties", [({"Material": skin}, True)] + [({k: v}, True) for k, v in self.draw.items()] + [({"bCastShadows": False}, False)])


ALONG = {"Alignment": "VelocityAligned"}
LYING = {"Alignment": "CustomAlignment", "FacingMode": "CustomFacingVector"}


def streak(size, long):
	return [("SpriteSize", VEC2, "float2(1.0, 1.0 + min(%s, 1500.0) * %s) * User.Size * %s * (0.6 + 0.8 * Particles.GloamMore.y) * (1.0 - 0.6 * %s)" % (PACE, long, size, AGE))]


def dot(size, end=1.0):
	return [("SpriteSize", VEC2, "float2(1.0, 1.0) * User.Size * %s * (0.55 + 0.90 * Particles.GloamMore.y) * (1.0 + %s * %s)" % (size, end - 1.0, AGE))]


# Glow that breathes slowly. Nothing here blinks.
BREATH = "(0.75 + 0.25 * sin(Engine.Time * (2.0 + 2.0 * Particles.GloamDice.x) + 40.0 * Particles.GloamDice.y))"
LINE = "(User.Reach * Particles.GloamT)"
SIDE = "normalize(float3(-User.Reach.y, User.Reach.x, 0.0) + float3(0.0, 0.01, 0.0))"
PART = [("GloamT", FLOAT, "float(ExecIndex()) / max(User.Count - 1.0, 1.0)")]
ARC = "((Particles.GloamT - 0.5) * User.Degrees * 0.0174533)"
ACROSS = "float3(-User.Way.y, User.Way.x, 0.0)"
HEAD = "(%s * 1.9 - Particles.GloamT)" % AGE                   # how long ago the edge of the blow was here
SPIN = "(6.2832 * Particles.GloamDice.x + (1.4 + Particles.GloamDice.w) * %s)" % AGE
RISE = O + """ + float3(cos({0}) * User.Radius * (0.25 + 0.75 * sqrt(Particles.GloamDice.y)) * (1.0 - 0.55 * {1}),
	sin({0}) * User.Radius * (0.25 + 0.75 * sqrt(Particles.GloamDice.y)) * (1.0 - 0.55 * {1}), User.Reach.z * {1} * (0.45 + 0.55 * Particles.GloamDice.z))""".format(SPIN, AGE)
ORBIT = "(6.2832 * Particles.GloamDice.x + Engine.Time * (1.2 + 1.8 * Particles.GloamDice.w))"
CIRCLE = O + """ + float3(cos({0}) * User.Radius * (0.45 + 0.55 * Particles.GloamDice.y), sin({0}) * User.Radius * (0.45 + 0.55 * Particles.GloamDice.y),
	User.Radius * (0.15 + 0.50 * sin({0} * 0.7 + 6.2832 * Particles.GloamDice.z)))""".format(ORBIT)
HELD_BIRTH = [DICE, BALL, [("Lifetime", FLOAT, LIFE), ("Velocity", VEC3, "float3(0.0, 0.0, 1.0)"), ("Position", POINT, O)]]
WAFT = "min({0} * 5.0, 1.0) * min((1.0 - {0}) * 3.0, 1.0)".format(AGE)
TURN = "(Particles.GloamSpin + 6.2832 * Particles.GloamDice.z)"
LIES = "step(Particles.Position.z, User.FloorZ + 3.0)"
RINGWAY = "float3(cos(6.2832 * Particles.GloamDice.y), sin(6.2832 * Particles.GloamDice.y), 0.0)"


def column(skin):
	size = dot(1.0, 0.5)
	return [E("Rise", skin, HELD_BIRTH, [[("Position", POINT, RISE)], size, seen(WAFT + " * " + BREATH)], "User.Count", held=True),
		E("Mass", "M_NiMote", HELD_BIRTH, [[("Position", POINT, RISE)], dot(0.45, 0.5), seen(WAFT + " * 0.8")], "User.Mass", gpu=True, held=True)]


SYSTEMS = {
	"NS_GloamSparks": [
		E("Metal", "M_NiSpark", start(), [streak(1.0, 0.012), seen(OUT)], "User.Count", solid=True, draw=ALONG),
		E("Mass", "M_NiSpark", start(), FALL + [streak(0.55, 0.010), seen(OUT)], "User.Mass", gpu=True, draw=ALONG)],
	"NS_GloamEmbers": [
		E("Coals", "M_NiMote", start(), FALL + [dot(1.0, 0.35), seen(OUT + " * " + BREATH)], "User.Count"),
		E("Mass", "M_NiMote", start(), FALL + [dot(0.5, 0.3), seen(OUT + " * " + BREATH)], "User.Mass", gpu=True)],
	"NS_GloamSplash": [
		E("Drops", "M_NiDrop", start(), [streak(1.0, 0.0022), seen(OUT)], "User.Count", solid=True, draw=ALONG),
		E("Mass", "M_NiMote", start(), FALL + [streak(0.45, 0.002), seen(OUT + " * 0.45")], "User.Mass", gpu=True, draw=ALONG),
		E("Feet", "M_NiFoot", [DICE, BALL, [("Lifetime", FLOAT, "0.45 + 0.5 * Particles.GloamMore.x"), ("SpriteFacing", VEC3, "float3(0.0, 0.0, 1.0)"),
				("SpriteAlignment", VEC3, "float3(1.0, 0.0, 0.0)"), ("Velocity", VEC3, "float3(0.0, 0.0, 0.0)"),
				("Position", POINT, "float3(%s.x, %s.y, User.FloorZ + 4.0) + %s * (User.Radius + User.Speed * 0.30) * sqrt(Particles.GloamDice.w)" % (O, O, RINGWAY))]],
			[[("SpriteSize", VEC2, "float2(1.0, 1.0) * (6.0 + 30.0 * Particles.GloamMore.y) * sqrt(%s)" % AGE)], seen("min(%s * 4.0, 1.0) * (1.0 - %s) * 0.5" % (AGE, AGE))],
			"User.Count * 0.3", draw=LYING)],
	"NS_GloamBubbles": [
		E("Bubbles", "M_NiBubble", start(), FALL + [dot(1.0, 1.35), seen("min(%s * 8.0, 1.0) * min((1.0 - %s) * 14.0, 1.0)" % (AGE, AGE))], "User.Count"),
		E("Mass", "M_NiBubble", start(), FALL + [dot(0.35, 1.2), seen("min(%s * 8.0, 1.0) * min((1.0 - %s) * 10.0, 1.0) * 0.8" % (AGE, AGE))], "User.Mass", gpu=True)],
	"NS_GloamSmoke": [
		E("Puffs", "M_NiSmoke", start(), FALL + [dot(1.0, 2.8), [("SpriteRotation", FLOAT, "360.0 * Particles.GloamDice.z + 70.0 * (Particles.GloamMore.z - 0.5) * %s" % AGE)],
			seen(OUT_SOFT + " * 1.6", dynamic_w="User.Heat * (1.0 - {0}) * (1.0 - {0}) * (1.0 - {0})".format(AGE), colour="User.Tint.xyz")], "User.Count", draw={"SortMode": "ViewDistance"}),
		E("Mass", "M_NiMote", start(), FALL + [dot(0.05, 0.6), seen(OUT_SOFT + " * User.Heat", colour="float3(1.0, 0.42, 0.10) * User.Glow")], "User.Mass", gpu=True)],
	"NS_GloamBolt": [
		E("Line", "M_NiBolt", [DICE, PART, [("Lifetime", FLOAT, "User.Life"), ("Position", POINT, O + " + " + LINE), ("Velocity", VEC3, "float3(0.0, 0.0, 0.0)"), ("RibbonLinkOrder", FLOAT, "Particles.GloamT")]],
			[[("Position", POINT, O + """ + %s + (%s * (2.0 * Particles.GloamDice.x - 1.0 + 0.5 * sin(9.0 * %s + 6.2832 * Particles.GloamDice.z))
				+ float3(0.0, 0.0, 1.0) * (2.0 * Particles.GloamDice.y - 1.0) * 0.6) * User.Radius * min(Particles.GloamT * 6.0, 1.0) * min((1.0 - Particles.GloamT) * 6.0, 1.0)""" % (LINE, SIDE, AGE)),
				("RibbonWidth", FLOAT, "User.Size * (1.0 - 0.7 * %s)" % AGE)], seen("(1.0 - {0}) * (1.0 - {0} * 0.5)".format(AGE))], "User.Count", look="ribbon"),
		E("Fork", "M_NiBolt", [DICE, PART, [("Lifetime", FLOAT, "User.Life * 0.7"), ("Position", POINT, O + " + " + LINE), ("Velocity", VEC3, "float3(0.0, 0.0, 0.0)"), ("RibbonLinkOrder", FLOAT, "Particles.GloamT")]],
			[[("Position", POINT, O + """ + User.Reach * (0.15 + 0.80 * Particles.GloamT) + (%s * (1.6 * Particles.GloamT + 1.2 * (Particles.GloamDice.x - 0.5))
				+ float3(0.0, 0.0, 1.0) * (0.8 * Particles.GloamT + 1.0 * (Particles.GloamDice.y - 0.5))) * User.Radius * 1.6""" % SIDE),
				("RibbonWidth", FLOAT, "User.Size * 0.45 * (1.0 - Particles.GloamT)")], seen("(1.0 - {0}) * (1.0 - {0}) * (1.0 - Particles.GloamT)".format(AGE))], "User.Count", look="ribbon"),
		E("Mass", "M_NiSpark", start("Particles.GloamWay * User.Speed * Particles.GloamDice.w", O + " + User.Reach * Particles.GloamDice.z", "0.25 + 0.5 * Particles.GloamMore.x"),
			FALL + [streak(0.10, 0.012), seen(OUT)], "User.Mass", gpu=True, draw=ALONG)],
	"NS_GloamShards": [
		E("Glass", "M_NiSplinter", start() + [[("GloamSpin", FLOAT, "6.2832 * Particles.GloamMore.z")]],
			[[("GloamSpin", FLOAT, "Particles.GloamSpin + min(%s * 0.03, 14.0) * %s" % (PACE, DT))],
				[("MeshOrientation", QUAT, "float4(Particles.GloamWay * sin(Particles.GloamSpin * 0.5), cos(Particles.GloamSpin * 0.5))"),
				("Scale", VEC3, "float3(1.0, 1.0, 1.0) * User.Size * (0.5 + 1.0 * Particles.GloamMore.y) * min((1.0 - %s) * 5.0, 1.0)" % AGE),
				("Color", COLOUR, "float4(User.Tint.xyz, User.Glow * (1.0 - %s))" % AGE)]], "User.Count", solid=True, look="mesh"),
		E("Mass", "M_NiMote", start(), FALL + [dot(0.9, 0.4), seen(OUT + " * " + BREATH)], "User.Mass", gpu=True)],
	"NS_GloamLeaves": [
		E("Leaves", "M_NiLeaf", start() + [[("GloamSpin", FLOAT, "0.0")]], FALL + [
			[("GloamSpin", FLOAT, "Particles.GloamSpin + (3.0 + 5.0 * Particles.GloamMore.z) * (1.0 - %s) * %s" % (LIES, DT))],
			[("SpriteFacing", VEC3, "normalize(float3(sin(%s) * (1.0 - %s), cos(%s * 0.7) * (1.0 - %s) * 0.6, 0.35 + %s))" % (TURN, LIES, TURN, LIES, LIES)),
				("SpriteAlignment", VEC3, "float3(cos(6.2832 * Particles.GloamDice.x), sin(6.2832 * Particles.GloamDice.x), 0.0)")],
			[("SpriteSize", VEC2, "float2(1.0, 1.7) * User.Size * (0.6 + 0.8 * Particles.GloamMore.y) * min((1.0 - %s) * 6.0, 1.0)" % AGE)],
			seen("1.0", colour="User.Tint.xyz * (0.6 + 0.6 * Particles.GloamMore.w)")], "User.Count", draw=LYING),
		E("Mass", "M_NiMote", start(), FALL + [dot(0.35, 1.4), seen(OUT_SOFT + " * 0.5", colour="User.Tint.xyz * 0.8")], "User.Mass", gpu=True)],
	"NS_GloamSwarm": [
		E("Flies", "M_NiMote", HELD_BIRTH, [[("Position", POINT, CIRCLE)], dot(1.0), seen(WAFT + " * " + BREATH)], "User.Count", held=True),
		E("Mass", "M_NiMote", HELD_BIRTH, [[("Position", POINT, CIRCLE)], dot(0.45), seen(WAFT + " * 0.7")], "User.Mass", gpu=True, held=True)],
	"NS_GloamRibbon": [
		E("Band", "M_NiRibbon", [DICE, [("Lifetime", FLOAT, "User.Life"), ("Position", POINT, O), ("Velocity", VEC3, "float3(0.0, 0.0, 0.0)")]],
			[[("RibbonWidth", FLOAT, "User.Size * (1.0 - 0.85 * %s)" % AGE)], seen("(1.0 - {0}) * (1.0 - {0})".format(AGE))], "User.Count", held=True, look="ribbon"),
		E("Mass", "M_NiMote", start("Particles.GloamWay * User.Speed", O + " + Particles.GloamWay * User.Radius * 0.5"), FALL + [dot(0.14, 0.3), seen(OUT)], "User.Mass", gpu=True, held=True)],
	"NS_GloamSweep": [
		E("Edge", "M_NiRibbon", [DICE, PART, [("Lifetime", FLOAT, "User.Life"), ("Position", POINT, O), ("Velocity", VEC3, "float3(0.0, 0.0, 0.0)"), ("RibbonLinkOrder", FLOAT, "Particles.GloamT"),
				("RibbonFacing", VEC3, "float3(0.0, 0.0, 1.0)")]],
			[[("Position", POINT, O + " + (User.Way * cos({0}) + {1} * sin({0})) * User.Radius * (0.86 + 0.10 * {2})".format(ARC, ACROSS, AGE)),
				("RibbonWidth", FLOAT, "User.Size * (0.35 + 0.65 * saturate(1.0 - %s))" % HEAD)],
			seen("saturate({0} * 9.0) * saturate(1.0 - {0} * 1.15) * min((1.0 - {1}) * 4.0, 1.0)".format(HEAD, AGE))], "User.Count", look="ribbon", draw={"FacingMode": "Custom"}),
		E("Mass", "M_NiSpark", [DICE, BALL, [("GloamT", FLOAT, "Particles.GloamDice.z")], [("Lifetime", FLOAT, "0.2 + 0.4 * Particles.GloamMore.x"),
				("Position", POINT, O + " + (User.Way * cos({0}) + {1} * sin({0})) * User.Radius * (0.70 + 0.30 * Particles.GloamDice.w)".format(ARC, ACROSS)),
				("Velocity", VEC3, "({1} * cos({0}) - User.Way * sin({0}) + Particles.GloamWay * 0.35) * User.Speed * (0.4 + 0.6 * Particles.GloamDice.w)".format(ARC, ACROSS))]],
			FALL + [streak(0.05, 0.012), seen(OUT)], "User.Mass", gpu=True, draw=ALONG)],
	"NS_GloamShock": [
		E("Bend", "M_NiBend", [DICE, [("Lifetime", FLOAT, "User.Life"), ("Position", POINT, O), ("Velocity", VEC3, "float3(0.0, 0.0, 0.0)")]],
			# It faces the camera, a little flattened, so the picture is pushed outwards on the screen whatever way the camera turns.
			[[("SpriteSize", VEC2, "float2(2.56, 2.0) * User.Radius * (0.12 + 0.88 * %s)" % AGE)], seen("1.0", dynamic_w="User.Heat * (1.0 - {0}) * min({0} * 8.0, 1.0)".format(AGE))], "User.Count"),
		E("Mass", "M_NiMote", [DICE, BALL, [("Lifetime", FLOAT, "0.5 + 0.7 * Particles.GloamMore.x"), ("Position", POINT, "float3(%s.x, %s.y, User.FloorZ + 5.0) + %s * User.Radius * 0.12" % (O, O, RINGWAY)),
				("Velocity", VEC3, "(%s + float3(0.0, 0.0, 0.22 * Particles.GloamDice.w)) * User.Speed * (0.6 + 0.4 * Particles.GloamDice.z)" % RINGWAY)]],
			FALL + [dot(1.0, 1.6), seen(OUT_SOFT)], "User.Mass", gpu=True)],
	"NS_GloamColumn": column("M_NiMote"),
	"NS_GloamFizz": column("M_NiBubble"),
}


def build(name, emitters, notes):
	"""With walls first, and without them when that does not compile. Returns how it went."""
	store = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
	path = FOLDER + "/" + name
	print_of = hashlib.sha1("|".join([repr(USERS)] + [one.words() for one in emitters]).encode("utf-8")).hexdigest()[:16]
	if store.does_asset_exist(path) and os.environ.get("GLOAM_NIAGARA_FORCE") != "1":
		old = store.load_asset(path)
		if old and str(store.get_metadata_tag(old, TAG)) == print_of:
			return "kept"
	for walls in ((True, False) if any(one.solid for one in emitters) else (False,)):
		if store.does_asset_exist(path):
			need(store.delete_asset(path), "cannot delete the old " + path)
			unreal.SystemLibrary.collect_garbage()
		try:
			b = Builder(name, notes)
			for one in emitters:
				one.build(b, walls)
			wrong = b.finish()
		except Exception as problem:
			wrong = [str(problem)]
		if not wrong:
			made = store.load_asset(path)
			store.set_metadata_tag(made, TAG, print_of)
			need(store.save_loaded_asset(made, False), "could not save " + name)
			return "made" + (", bounces off walls" if walls else "")
		notes.append(("with walls: " if walls else "") + " | ".join(wrong))
	if store.does_asset_exist(path):
		store.delete_asset(path)                                  # the game must not find a broken one
	return "FAILED"


def main():
	need(hasattr(unreal, "ToolsetRegistry"), "the plugin NiagaraToolsets is not loaded; start with -EnablePlugins=NiagaraToolsets")
	need(unreal.ToolsetRegistry.is_available(), "the toolset registry is not available")
	report = {"materials": {}, "systems": {}}
	for job in MATERIALS:
		try:
			make_material(*job)
			report["materials"][job[0]] = "made"
		except Exception as problem:
			report["materials"][job[0]] = str(problem)
			unreal.log_warning("GLOAM problem: %s: %s" % (job[0], problem))
	bad = set(name for name, how in report["materials"].items() if how != "made")
	for name, emitters in SYSTEMS.items():
		notes = []
		missing = bad.intersection(one.skin for one in emitters)
		how = "FAILED"
		if missing:
			notes.append("no material: " + ", ".join(sorted(missing)))
		else:
			try:
				how = build(name, emitters, notes)
			except Exception as problem:
				notes.append(str(problem))
		report["systems"][name] = {"result": how, "notes": notes}
		(unreal.log_warning if how == "FAILED" else unreal.log)("GLOAM %s: %s" % (name, how))
		for note in notes:
			unreal.log_warning("GLOAM %s: %s" % (name, note))
	path = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "GloamNiagara.json")
	with open(path, "w", encoding="utf-8") as out:
		json.dump(report, out, indent=1)
	unreal.log("GLOAM the list is in " + path)
	failed = [name for name, one in report["systems"].items() if one["result"] == "FAILED"]
	need(not failed and not bad, "not all particle systems are there: " + ", ".join(sorted(bad) + failed))
	unreal.log("GLOAM particle systems are ready")


if __name__ == "__main__":
	main()
