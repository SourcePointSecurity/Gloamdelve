"""Textures and materials of the world, for ue_import.py. Nothing runs when this file is imported.

Masters in /Game/Materials
  M_GloamLit    opaque, textured on three sides, either in the piece's own space or in world space ("World")
  M_GloamGlow   additive light, M_GloamVeil  see-through light, M_GloamWater  see-through water
Instances
  MI_<Mat>      in the piece's own space: for everything that moves, and what UGloamAssets::Material returns
  MI_<Mat>_W    in world space and able to fade out: for scenery that stands still
  MI_<Mat>_W_Rime, _F_Rime    the same under frost: scenery of the Frosted Pumps
  MI_<Mat>_F    in world space with puddles, a wet film and scattered marks, always solid: for floors
All have vector Tint and scalars Rough, Metal, Glow and Flash as far as they apply.

MPC_GloamSurface  numbers that all four masters read while the game runs; Rules/GloamSurfaces.cpp writes them:
  On     0 = the look before round four, 1 = the new one (console: Gloam.Look.Surfaces)
  Level  0, 1, 2 from GloamQuality. 1 adds clear coat, light through thin things, ripples; 2 adds parallax on floors
  Count, At0.., Do0..   places the game has soaked, burnt or frozen: (middle, radius) and (wet, burnt, frozen, heat)
Textures T_GloamSoil and T_GloamGrain come from kit_textures.py like the rest.

Fading, _W only: custom primitive data 0, or per-instance custom data 0. 0 = solid, 1 = gone, dithered between.
Vertex colour: R shade, G = R x (1 - edge wear), B = R x (1 - cover), A = a number for each part. See kit_common._paint.
"""
import json
import os
import sys

import unreal

sys.dont_write_bytecode = True
PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
sys.path.insert(0, os.path.join(PROJECT, "Tools", "blender"))
from kit_mats import MATS  # noqa: E402

TEXTURE_FILES = os.path.join(PROJECT, "Art", "Textures")
MATERIALS, TEXTURES = "/Game/Materials", "/Game/Textures"
TEXTURE_FILES_2K = TEXTURE_FILES + "2K"
LIT, GLOW, VEIL, WATER = "M_GloamLit", "M_GloamGlow", "M_GloamVeil", "M_GloamWater"
COLLECTION = "MPC_GloamSurface"
SCALARS = {LIT: ("Rough", "Metal", "Glow", "Flash", "Fade"), GLOW: ("Glow", "Flash"), VEIL: ("Glow", "Flash"),
           WATER: ("Rough", "Metal", "Glow", "Flash")}
MASTER_OF = {"Glow": GLOW, "Veil": VEIL, "Water": WATER}
MEL = unreal.MaterialEditingLibrary

# What differs between the lit materials. Everything left out has the value in DEFAULTS.
#   Wear      (colour, amount), WearRough, WearMetal: the worn edge
#   Cover     (colour, amount): moss, soot or dust; CoverUp: how readily it settles on level faces
#   Wet       share of level floor under puddles, floors only. Damp: darkening round them
#   Film      floors only: share of the ground under a thin film of water, which mirrors lamps. The high spots stay drier
#   Foot      scenery only: grime and damp that climb from the floor. Nook: cover that gathers where the vertex shade is dark
#   Marks     floors only: (share of places that have one, chance of a stain, chance of a trace, share of symbols); the rest are cracks
#   Trace     (first, last) column of the traces in T_GloamMarks: 0 growth, 1 tally, 2 boots, 3 needles
#   Sign      (colour, amount) of the painted symbols, SignMetal 1 = inlaid metal
#   Macro     strength of the large-scale variation. Vary: difference between single stones and planks
#   GlowMask, MetalMask  1 = follow the mask in the texture. Rim: light at grazing angles, for crystal and glass
# Only in the look of round four:
#   Spin      how single stones and patches vary the texture: 0 not at all, 1 moved, 2 also turned half round (grain, brushing,
#             drips), 3 turned at will
#   Hue       how much warmer or colder one stone is than the next. Crisp: hollows darker, heights lighter
#   Swell     how uneven the whole ground is. Tuft: 1 = the cover stands up in cushions like moss, near 0 = a flat crust
#   Deep      depth in cm that parallax shows on floors, quality 2 only. More than the true relief, or 15 m up would hide it
#   Coats     1 = standing water is a clear coat (floors, set by the instance)
#   Through   how much light goes through, with Inside as its colour; for FUZZY ones the strength and colour of the nap
#   Sheen     colours that turn with the view: mother-of-pearl, old glass. Glint: flakes of light; GlintOnCover 1 = only on the cover
DEFAULTS = dict(Wear=((0.3, 0.3, 0.3), 0.0), WearRough=0.5, WearMetal=0.0, Cover=((0.1, 0.1, 0.1), 0.0), CoverUp=0.0, Wet=0.0,
                Damp=0.0, Macro=0.5, Vary=0.12, GlowMask=0.0, MetalMask=0.0, Rim=0.0, Bump=1.0, Film=0.0, Foot=0.45, Nook=0.25,
                Marks=(0.0, 0.0, 0.0, 0.0), TraceFirst=0.0, TraceLast=0.0, Sign=((0.6, 0.6, 0.55), 0.0), SignMetal=0.0,
                Spin=2.0, Hue=0.25, Crisp=0.30, Swell=0.10, Tuft=1.0, Deep=0.0, Coats=0.0, Through=0.0, Inside=((1.0, 1.0, 1.0), 1.0),
                Sheen=0.0, Glint=0.0, GlintOnCover=0.0)
LOOKS = {
    "Slate": dict(Wear=((0.215, 0.235, 0.255), 0.70), WearRough=0.42, Cover=((0.062, 0.078, 0.034), 0.75), CoverUp=0.10, Wet=0.21, Damp=0.6,
                  Macro=0.8, Vary=0.24, Film=0.85, Foot=0.8, Nook=0.55, Marks=(0.42, 0.42, 0.22, 0.30), TraceLast=2.0, Sign=((0.42, 0.44, 0.40), 0.55)),
    "Silt": dict(Wet=0.34, Damp=0.7, Macro=0.8, Vary=0.05, Film=0.5, Marks=(0.40, 0.45, 0.55, 0.0), TraceFirst=2.0, TraceLast=2.0),
    "Brass": dict(Wear=((0.92, 0.68, 0.33), 0.8), WearRough=0.22, WearMetal=1.0, Cover=((0.075, 0.180, 0.140), 0.7), MetalMask=1.0, Macro=0.25,
                  Damp=0.2),
    "Amber": dict(GlowMask=1.0, Macro=0.0, Vary=0.0, Rim=0.25),
    "Teal": dict(GlowMask=1.0, Macro=0.35, Rim=0.25),
    "Cloth": dict(Wear=((0.27, 0.165, 0.125), 0.35), WearRough=0.9),
    "Shell": dict(Wear=((0.58, 0.52, 0.42), 0.5), Cover=((0.06, 0.10, 0.045), 0.6)),
    "Glass": dict(GlowMask=1.0, Rim=0.6, Macro=0.0, Vary=0.05, Bump=0.6),
    "Skin": dict(Macro=0.1, Vary=0.03),
    "Leather": dict(Wear=((0.36, 0.24, 0.15), 0.6), WearRough=0.42),
    "Steel": dict(Wear=((0.72, 0.74, 0.76), 0.7), WearRough=0.22, WearMetal=1.0, Cover=((0.090, 0.040, 0.020), 0.60), MetalMask=1.0, Macro=0.25, Damp=0.3,
                  Wet=0.10, Film=0.35, Foot=0.6, Nook=0.4, Marks=(0.34, 0.75, 0.20, 0.22), TraceFirst=3.0, TraceLast=3.0, Sign=((0.55, 0.40, 0.10), 0.5)),
    "Linen": dict(),
    "Fur": dict(Macro=0.2),
    "Wood": dict(Wear=((0.27, 0.175, 0.10), 0.55), WearRough=0.6, Cover=((0.060, 0.070, 0.036), 0.48), Vary=0.28, Damp=0.45,
                 Wet=0.12, Film=0.60, Foot=0.6, Nook=0.40, Marks=(0.40, 0.70, 0.18, 0.18), TraceFirst=1.0, TraceLast=2.0, Sign=((0.50, 0.42, 0.26), 0.55)),
    "Bone": dict(Wear=((0.50, 0.44, 0.35), 0.5), WearRough=0.45, Cover=((0.13, 0.070, 0.095), 0.60), Wet=0.16, Damp=0.45, Macro=0.7, Vary=0.18,
                 Film=0.5, Foot=0.6, Nook=0.5),
    "Rust": dict(Film=0.40, Foot=0.8, Nook=0.5, Marks=(0.42, 0.80, 0.0, 0.26), Sign=((0.50, 0.40, 0.17), 0.55),
                 Wear=((0.27, 0.20, 0.155), 0.55), WearRough=0.42, WearMetal=1.0, Cover=((0.045, 0.040, 0.038), 0.8), CoverUp=0.08, MetalMask=1.0,
                 Wet=0.12, Damp=0.4, Macro=0.6, Vary=0.22),
    "Kelp": dict(Film=0.4, Wear=((0.16, 0.27, 0.085), 0.5), WearRough=0.35, Cover=((0.13, 0.085, 0.030), 0.6), Wet=0.30, Damp=0.3, Macro=0.7, Vary=0.18, Rim=0.03),
    "Basalt": dict(Film=0.85, Foot=0.9, Nook=0.65, Marks=(0.38, 0.30, 0.45, 0.16), Sign=((0.30, 0.42, 0.36), 0.5),
                   Wear=((0.115, 0.125, 0.128), 0.55), WearRough=0.4, Cover=((0.026, 0.070, 0.022), 1.0), CoverUp=0.12, Wet=0.36, Damp=0.6,
                   Macro=0.8, Vary=0.24),
    "Cinder": dict(GlowMask=1.0, Macro=0.5),
    "Coral": dict(Wear=((0.27, 0.20, 0.225), 0.50), WearRough=0.5, Cover=((0.105, 0.026, 0.078), 0.80), CoverUp=0.04, Wet=0.24, Damp=0.5,
                  Macro=0.85, Vary=0.22, Film=0.75, Foot=0.8, Nook=0.65, Marks=(0.34, 0.45, 0.30, 0.0)),
    "Crystal": dict(GlowMask=1.0, Rim=2.0, Macro=0.3, Vary=0.22, Bump=0.5, Wear=((0.92, 0.88, 1.0), 0.7), WearRough=0.06),
    "Starstone": dict(Wear=((0.085, 0.100, 0.180), 0.7), WearRough=0.2, Cover=((0.13, 0.090, 0.035), 0.5), GlowMask=1.0, Wet=0.10, Macro=0.45,
                      Vary=0.26, Film=0.3, Foot=0.35, Marks=(0.26, 0.15, 0.0, 0.34), Sign=((0.62, 0.42, 0.16), 0.85), SignMetal=1.0),
    "Paper": dict(Wear=((0.58, 0.50, 0.37), 0.4), WearRough=0.8, Cover=((0.040, 0.036, 0.052), 0.75), Wet=0.06, Damp=0.5, Macro=0.6, Vary=0.22, Film=0.2, Foot=0.7,
                  Nook=0.35, Marks=(0.40, 1.0, 0.0, 0.0)),
    "Ink": dict(GlowMask=1.0, Rim=0.10, Macro=0.3, Vary=0.0, Foot=0.0, Nook=0.0),
    "Ice": dict(Wear=((0.46, 0.58, 0.65), 0.7), WearRough=0.30, Cover=((0.34, 0.43, 0.49), 0.85), CoverUp=0.12, GlowMask=1.0, Rim=0.22, Macro=0.6, Vary=0.14,
                Bump=0.8, Film=0.35, Damp=0.15, Foot=0.5, Nook=0.3, Marks=(0.40, 0.0, 0.65, 0.0), TraceFirst=3.0, TraceLast=3.0),
    "Moss": dict(Wear=((0.17, 0.21, 0.06), 0.3), WearRough=0.9, Cover=((0.040, 0.055, 0.020), 0.4), Macro=0.7, Vary=0.12, Damp=0.4, Foot=0.0),
}
# The look of round four, on top of the table above.
FINER = {
    "Slate": dict(Spin=3.0, Hue=0.60, Crisp=0.55, Swell=0.22, Deep=3.0),
    "Silt": dict(Crisp=0.45, Swell=0.35, Deep=3.0, Glint=0.12),
    "Brass": dict(Hue=0.30, Tuft=0.30),
    "Amber": dict(Spin=3.0, Hue=0.0, Crisp=0.0, Swell=0.0, Through=0.65, Inside=((1.0, 0.52, 0.14), 1.0)),
    "Teal": dict(Spin=3.0, Hue=0.10, Through=0.45, Inside=((0.10, 1.0, 0.78), 1.0)),
    "Cloth": dict(Swell=0.12, Through=0.60, Inside=((1.0, 0.86, 0.78), 1.0)),
    "Shell": dict(Hue=0.35, Crisp=0.35, Sheen=0.55),
    "Glass": dict(Spin=3.0, Hue=0.0, Crisp=0.0, Swell=0.04, Sheen=0.70),
    "Skin": dict(Spin=3.0, Hue=0.08, Crisp=0.10, Swell=0.0, Through=0.35, Inside=((1.0, 0.34, 0.20), 1.0)),
    "Leather": dict(Spin=3.0, Swell=0.04),
    "Steel": dict(Hue=0.25, Crisp=0.35, Swell=0.10, Tuft=0.30, Deep=0.0),
    "Linen": dict(Through=0.45, Inside=((1.0, 0.94, 0.84), 1.0)),
    "Fur": dict(Swell=0.0, Through=0.70, Inside=((1.0, 0.88, 0.74), 1.0)),
    "Wood": dict(Hue=0.70, Crisp=0.40, Swell=0.05, Tuft=0.80),
    "Bone": dict(Hue=0.45, Crisp=0.45, Swell=0.16, Tuft=0.50, Deep=2.5),
    "Rust": dict(Hue=0.40, Crisp=0.45, Swell=0.18, Tuft=0.40, Deep=2.0),
    "Kelp": dict(Hue=0.45, Crisp=0.45, Swell=0.25, Deep=3.0, Through=0.32, Inside=((0.60, 1.0, 0.40), 1.0)),
    "Basalt": dict(Spin=3.0, Hue=0.50, Crisp=0.55, Swell=0.25, Deep=4.0),
    "Cinder": dict(Spin=3.0, Hue=0.20, Crisp=0.45, Swell=0.25, Deep=6.0),
    "Coral": dict(Spin=3.0, Hue=0.60, Crisp=0.45, Swell=0.25, Deep=4.0, Through=0.40, Inside=((1.0, 0.46, 0.50), 1.0), Glint=0.12),
    "Crystal": dict(Hue=0.30, Crisp=0.0, Swell=0.0, Sheen=0.30, Glint=0.80),
    "Starstone": dict(Spin=3.0, Hue=0.40, Crisp=0.30, Swell=0.10, Tuft=0.30, Deep=5.0, Sheen=0.12, Glint=0.35),
    "Paper": dict(Spin=0.0, Hue=0.70, Swell=0.05, Tuft=0.30, Through=0.30, Inside=((1.0, 0.80, 0.48), 1.0)),
    "Ink": dict(Spin=0.0, Hue=0.0, Crisp=0.0, Swell=0.0, Sheen=0.35),
    "Ice": dict(Spin=3.0, Hue=0.20, Crisp=0.20, Swell=0.18, Tuft=0.50, Deep=5.0, Through=0.45, Inside=((0.40, 0.86, 1.0), 1.0), Glint=0.55),
    "Moss": dict(Spin=3.0, Hue=0.35, Crisp=0.50, Swell=0.25, Deep=4.0, Through=0.35, Inside=((0.62, 1.0, 0.24), 1.0)),
}
FUZZY = ("Cloth", "Linen", "Fur")                            # Through is a soft nap here, and not light that goes through
VECTORS = ("Wear", "Cover", "Sign", "Inside")                # (colour, amount)
RIMED = ("Steel", "Brass", "Rust", "Slate", "Wood")          # these have a second skin with frost on it, for the Frosted Pumps
RIME = dict(Cover=((0.34, 0.43, 0.48), 0.85), CoverUp=0.16, Damp=0.15, Film=0.2, Foot=0.5, Nook=0.35, Tuft=0.55, Glint=0.75, GlintOnCover=1.0)
DRIFTS = ("Ink",)                                            # the surface wanders by itself
# The ground stays under everything that stands on it, and coral warning marks must stand out from it. 0.80 where nothing is said.
FLOOR_DIM = {"Rust": 0.58, "Wood": 0.56, "Paper": 0.50, "Cloth": 0.45, "Ice": 0.62, "Coral": 0.60, "Bone": 0.50, "Shell": 0.50}
SCENERY_DIM = {"Cloth": 0.55}                                # curtains and covers under lamps went pink
NIGHT_WATER = (0.006, 0.026, 0.040, 0.93)                    # round the Mooring: deep, so nearly black
MESH_UV = ("Wood", "Paper")                                          # same names as GRAINED in kit_common.py


def say(text):
    unreal.log("GLOAM " + text)


def need(ok, text):
    if not ok:
        raise RuntimeError(text)
    return ok


def pick(enum_class, cpp_name):
    """An enum value by its C++ name, whatever way Python splits the words."""
    want = cpp_name.replace("_", "").lower()
    for name in dir(enum_class):
        if not name.startswith("__") and name.replace("_", "").lower() == want:
            return getattr(enum_class, name)
    raise RuntimeError("%s has no value %s: %s" % (enum_class.__name__, cpp_name, [n for n in dir(enum_class) if n.isupper()]))


def assets():
    return unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)


def save(asset):
    need(assets().save_loaded_asset(asset, False), "could not save " + asset.get_path_name())


def make_or_load(folder, name, asset_class, factory):
    path = folder + "/" + name
    if assets().does_asset_exist(path):
        found = need(assets().load_asset(path), "cannot load " + path)
        need(isinstance(found, asset_class), path + " exists but is a " + found.get_class().get_name())
        return found
    made = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, asset_class, factory)
    return need(made, "cannot create " + path)


def texture_facts():
    with open(os.path.join(TEXTURE_FILES, "sizes.json"), encoding="utf-8") as handle:
        return json.load(handle)


# ---------------------------------------------------------------- Graph

class Graph:
    """A small wrapper that places nodes on a grid and stops at the first link that fails."""

    def __init__(self, material):
        self.material = material
        self.count = 0

    def node(self, kind, links=None, **values):
        """links: pin name -> node, or (node, output name). Property names are the C++ ones."""
        column, line = self.count % 8, self.count // 8
        self.count += 1
        made = MEL.create_material_expression(self.material, getattr(unreal, "MaterialExpression" + kind),
                                              -2600 + column * 260, -900 + line * 240)
        need(made, "cannot create node " + kind)
        for name, value in values.items():
            made.set_editor_property(name, value)
        for pin, source in (links or {}).items():
            self.link(source, made, pin)
        return made

    @staticmethod
    def split(source):
        return source if isinstance(source, tuple) else (source, "")

    def link(self, source, target, pin):
        node, out = self.split(source)
        if not MEL.connect_material_expressions(node, out, target, pin):
            raise RuntimeError("%s: cannot link %s.%s to %s.%s (pins are %s)" % (
                self.material.get_name(), node.get_class().get_name(), out, target.get_class().get_name(), pin,
                [str(n) for n in MEL.get_material_expression_input_names(target)]))

    def out(self, source, cpp_property):
        node, name = self.split(source)
        need(MEL.connect_material_property(node, name, pick(unreal.MaterialProperty, cpp_property)),
             "%s: cannot link %s" % (self.material.get_name(), cpp_property))

    def scalar(self, name, value, **more):
        return self.node("ScalarParameter", ParameterName=name, DefaultValue=value, **more)

    def vector(self, name, value):
        return self.node("VectorParameter", ParameterName=name, DefaultValue=unreal.LinearColor(*value))

    def shared(self, name):
        """A number that all materials read from the collection, and that the game writes."""
        return self.node("CollectionParameter", Collection=need(assets().load_asset(MATERIALS + "/" + COLLECTION), "no " + COLLECTION),
                         ParameterName=name)

    def picture_input(self, name, texture, sort):
        """A texture for a piece of HLSL. An instance can put another one in its place."""
        return self.node("TextureObjectParameter", ParameterName=name, Texture=picture(texture),
                         SamplerType=pick(unreal.MaterialSamplerType, sort))

    def shading(self, name):
        return self.node("ShadingModel", ShadingModel=pick(unreal.MaterialShadingModel, name))

    def mul(self, a, b=None, by=None):
        if b is None:
            return self.node("Multiply", {"A": a}, ConstB=by)
        return self.node("Multiply", {"A": a, "B": b})

    def add(self, a, b=None, by=None):
        if b is None:
            return self.node("Add", {"A": a}, ConstB=by)
        return self.node("Add", {"A": a, "B": b})

    def mask(self, source, channels):
        return self.node("ComponentMask", {"": source}, R="R" in channels, G="G" in channels, B="B" in channels, A="A" in channels)

    def whole(self, source):
        """All four channels of a colour."""
        return self.node("AppendVector", {"A": source, "B": (source, "A")})

    def switch(self, name, yes, no):
        return self.node("StaticSwitchParameter", {"True": yes, "False": no}, ParameterName=name, DefaultValue=False)

    def code(self, title, kind, text, inputs, outputs=()):
        """A piece of HLSL. inputs: name -> node. outputs: (name, kind) beside the main one."""
        kinds = {1: "CMOT_Float1", 2: "CMOT_Float2", 3: "CMOT_Float3", 4: "CMOT_Float4"}
        pins, extra = [], []
        for name in inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property("InputName", name)
            pins.append(pin)
        for name, size in outputs:
            pin = unreal.CustomOutput()
            pin.set_editor_property("OutputName", name)
            pin.set_editor_property("OutputType", pick(unreal.CustomMaterialOutputType, kinds[size]))
            extra.append(pin)
        made = self.node("Custom", None, Description=title, OutputType=pick(unreal.CustomMaterialOutputType, kinds[kind]), Code=text,
                         Inputs=pins, AdditionalOutputs=extra)
        for name, source in inputs.items():
            self.link(source, made, name)
        return made


# ---------------------------------------------------------------- Masters

# ---- What the lit master reads. All lookups are in here and not in nodes, so that a branch can skip those that do not count.

READ_HEAD = """
// Pos: place in tiles of this material. DxP, DyP: how it changes from pixel to pixel, made by nodes so that Nanite knows it exactly.
float3 W = pow(abs(N), 7);
W /= max(W.x + W.y + W.z, 0.0001);
float3 Dx = DxP * View.MaterialTextureDerivativeMultiply;
float3 Dy = DyP * View.MaterialTextureDerivativeMultiply;
float Cm = 1 / max(Scale, 0.00001);
float Wide = max(length(DxP), length(DyP)) * Cm;                                  // centimetres that one pixel covers

// Nothing repeats: each stone that is a part of its own gets another piece of the texture. Where the surface runs on from
// tile to tile, pieces follow the broad noise and melt into each other, the higher grain first.
float Stone = floor(Paint.a * 255 + 0.5);
float Turns = On > 0.5 ? Spin : 0;
float Moved = Turns > 0.5 ? 1 : 0;
float Cell = 0;
float Mixed = 0;
if (Moved > 0.5)
{
	if (Stones > 0.5 && Stone > 0.5 && Stone < 254.5)                               // Stones 0: a baked picture blurs the numbers
	{
		Cell = Stone + floor(Rand * 61) * 256;
	}
	else
	{
		float Along = (M1.a * 0.8 + M1.b * 0.2) * 9;
		Cell = 20000 + floor(Along);
		Mixed = smoothstep(0.62, 1.0, frac(Along));
	}
}
float3 Col = float3(0, 0, 0);
OutPack = float4(0, 0, 0, 0);
OutBend = float3(0, 0, 0);
"""

# One of the three sides, or the mesh's own UVs. {u} {v}: the two axes, {bend}: where a slope along them points.
READ_SIDE = """
[branch] if ({weight} > 0.01)
{{
	float2 At = {at};
	float2 Gx = {gx};
	float2 Gy = {gy};
	float4 H = frac(sin((Cell + {number}.0) * float4(12.9898, 78.233, 37.719, 93.989)) * 43758.5453);
	float Angle = Turns > 2.5 ? H.z * 6.2831853 : (Turns > 1.5 && H.z > 0.5 ? 3.1415927 : 0);
	float2 T = float2(cos(Angle), sin(Angle));
	float2 Uv = float2(At.x * T.x - At.y * T.y, At.x * T.y + At.y * T.x) + H.xy * Moved;
	float2 Ga = float2(Gx.x * T.x - Gx.y * T.y, Gx.x * T.y + Gx.y * T.x);
	float2 Gb = float2(Gy.x * T.x - Gy.y * T.y, Gy.x * T.y + Gy.y * T.x);
{deep}
	float4 P1 = RMap.SampleGrad(SHARED, Uv, Ga, Gb);
	float3 C1 = CMap.SampleGrad(SHARED, Uv, Ga, Gb).rgb;
	float2 S1 = NMap.SampleGrad(SHARED, Uv, Ga, Gb).rg * 2 - 1;
	S1 = float2(S1.x * T.x + S1.y * T.y, S1.y * T.x - S1.x * T.y);
	[branch] if (Mixed > 0.01)
	{{
		float4 H2 = frac(sin((Cell + 1 + {number}.0) * float4(12.9898, 78.233, 37.719, 93.989)) * 43758.5453);
		float Angle2 = Turns > 2.5 ? H2.z * 6.2831853 : (Turns > 1.5 && H2.z > 0.5 ? 3.1415927 : 0);
		float2 T2 = float2(cos(Angle2), sin(Angle2));
		float2 Uv2 = float2(At.x * T2.x - At.y * T2.y, At.x * T2.y + At.y * T2.x) + H2.xy;
		float2 Gc = float2(Gx.x * T2.x - Gx.y * T2.y, Gx.x * T2.y + Gx.y * T2.x);
		float2 Gd = float2(Gy.x * T2.x - Gy.y * T2.y, Gy.x * T2.y + Gy.y * T2.x);
		float4 P2 = RMap.SampleGrad(SHARED, Uv2, Gc, Gd);
		float Over = saturate((Mixed - 0.5) * 2.2 + 0.5 + (P2.b - P1.b) * 0.9 * (1 - abs(Mixed * 2 - 1)));
		float2 S2 = NMap.SampleGrad(SHARED, Uv2, Gc, Gd).rg * 2 - 1;
		S2 = float2(S2.x * T2.x + S2.y * T2.y, S2.y * T2.x - S2.x * T2.y);
		C1 = lerp(C1, CMap.SampleGrad(SHARED, Uv2, Gc, Gd).rgb, Over);
		P1 = lerp(P1, P2, Over);
		S1 = lerp(S1, S2, Over);
	}}
	Col += C1 * {weight};
	OutPack += P1 * {weight};
	OutBend += {bend} * {weight};
}}
"""

# Parallax: the view walks down into the relief until it meets the surface. Only at quality 2, and only on floors, where Deep is set.
READ_DEEP = """
	[branch] if (On > 0.5 && Grade > 1.5 && Deep > 0.01 && Wide < 1.8)
	{{
		float2 Slide = float2(V.{u}, V.{v}) / max(abs(V.{axis}), 0.4) * Deep * Scale * saturate(3 - Wide * 1.6);
		float2 Turned = float2(Slide.x * T.x - Slide.y * T.y, Slide.x * T.y + Slide.y * T.x);
		float Went = 1;
		float Found = 0;
		float Gap = 1;
		for (int I = 1; I <= 6; I++)
		{{
			float Now = I / 6.0;
			float Under = Now - (1 - RMap.SampleGrad(SHARED, Uv - Turned * Now, Ga, Gb).b);
			if (Under >= 0 && Found < 0.5)
			{{
				Went = Now - Under / max(Under + Gap, 0.0001) / 6.0;
				Found = 1;
			}}
			Gap = max(-Under, 0);
		}}
		At -= Slide * Went;
		Uv -= Turned * Went;
	}}
"""

# Growth, the lie of the ground, fine grain and ripples: two textures that all materials share, on the side that faces most.
READ_TAIL = """
OutSoil = float4(0, 0, 0, 0.5);
OutLie = float4(0, 0, 0, 0.5);
OutLeaf = 0.5;
OutRipple = float3(0, 0, 0);
OutWide = Wide;
[branch] if (On > 0.5)
{
	bool Flat = W.z >= W.x && W.z >= W.y;
	bool East = W.x >= W.y;
	float2 Q = (Flat ? Pos.xy : (East ? Pos.yz : Pos.xz)) * Cm;
	float2 Qx = (Flat ? Dx.xy : (East ? Dx.yz : Dx.xz)) * Cm;
	float2 Qy = (Flat ? Dy.xy : (East ? Dy.yz : Dy.xz)) * Cm;
	float3 Au = Flat || !East ? float3(1, 0, 0) : float3(0, 1, 0);
	float3 Av = Flat ? float3(0, 1, 0) : float3(0, 0, 1);

	float4 So = SoilMap.SampleGrad(SHARED, Q / 96, Qx / 96, Qy / 96);
	float2 Ss = So.rg * 2 - 1;
	OutSoil = float4(Au * Ss.x + Av * Ss.y, So.b);
	OutLeaf = So.a;
	// Turned against the axes, so that its tile never lines up with the floor's.
	float2 Qt = float2(Q.x * 0.8 - Q.y * 0.6, Q.x * 0.6 + Q.y * 0.8) / 370;
	float2 Qtx = float2(Qx.x * 0.8 - Qx.y * 0.6, Qx.x * 0.6 + Qx.y * 0.8) / 370;
	float2 Qty = float2(Qy.x * 0.8 - Qy.y * 0.6, Qy.x * 0.6 + Qy.y * 0.8) / 370;
	float4 Li = GrainMap.SampleGrad(SHARED, Qt, Qtx, Qty);
	float2 Sl = Li.rg * 2 - 1;
	Sl = float2(Sl.x * 0.8 + Sl.y * 0.6, Sl.y * 0.8 - Sl.x * 0.6);
	OutLie = float4(Au * Sl.x + Av * Sl.y, Li.b);

	// Grain that only shows when the camera comes close: arrival, talks and the hero on the satchel screen.
	float Near = saturate(1.7 - Wide * 3.4);
	[branch] if (Near > 0.01)
	{
		float4 Gr = GrainMap.SampleGrad(SHARED, Q / 23, Qx / 23, Qy / 23);
		float2 Sg = (Gr.rg * 2 - 1) * Near * 0.45;
		OutBend += FINE;
		OutPack.r += (Gr.b - 0.5) * 0.10 * Near;
	}
	// Water moves a little where there is any. Two sheets against each other, so nothing is seen to slide.
	[branch] if (Grade > 0.5 && Flat && Pond > 0.01 && M1.g * 0.74 + M2.g * 0.20 + 0.13 > 0.93 - Pond)
	{
		float2 R1 = GrainMap.SampleGrad(SHARED, Q / 90 + float2(0.031, 0.017) * Clock, Qx / 90, Qy / 90).rg * 2 - 1;
		float2 R2 = GrainMap.SampleGrad(SHARED, Q / 67 + float2(-0.023, 0.029) * Clock, Qx / 67, Qy / 67).rg * 2 - 1;
		OutRipple = Au * (R1.x + R2.x) + Av * (R1.y + R2.y);
	}
}
return Col;
"""


def read_code(flat):
    """The code of the reading node. flat: in the UVs of the mesh, for grain that has to follow a plank or a sheet."""
    if flat:
        sides = READ_SIDE.format(weight="1.0", at="Uv0", gx="Uvx * View.MaterialTextureDerivativeMultiply",
                                 gy="Uvy * View.MaterialTextureDerivativeMultiply", number=0, deep="", bend="float3(S1.x, S1.y, 0)")
        fine = "float3(Sg.x, Sg.y, 0)"
    else:
        sides = ""
        for number, (axis, u, v, bend) in enumerate((("x", "y", "z", "float3(0, S1.x, S1.y)"), ("y", "x", "z", "float3(S1.x, 0, S1.y)"),
                                                     ("z", "x", "y", "float3(S1.x, S1.y, 0)"))):
            sides += READ_SIDE.format(weight="W." + axis, at="Pos." + u + v, gx="Dx." + u + v, gy="Dy." + u + v, number=number * 37,
                                      deep=READ_DEEP.format(u=u, v=v, axis=axis), bend=bend)
        fine = "Au * Sg.x + Av * Sg.y"
    return (READ_HEAD + sides + READ_TAIL.replace("FINE", fine)).replace("SHARED", "View.MaterialTextureBilinearWrapedSampler")


# Places that the game has soaked, burnt or frozen: see Rules/GloamSurfaces.h. A: middle and radius. B: wet, burnt, frozen, heat.
SPOTS = 12
TOUCH = """
float4 Sum = float4(0, 0, 0, 0);
[branch] if (Count > 0.5)
{
	float4 A[SPOTS] = { LIST_A };
	float4 B[SPOTS] = { LIST_B };
	float Ragged = (M2.r - 0.5) * 0.55 + (Fray - 0.5) * 0.30;
	for (int I = 0; I < SPOTS; I++)
	{
		float Far = length((PosW - A[I].xyz) * float3(1, 1, 0.75)) / max(A[I].w, 1);
		float Inside = saturate((1 - Far * (1 + Ragged)) * 2.8);
		Sum = max(Sum, B[I] * Inside);
	}
}
return Sum;
"""

# The look before round four, word for word. Tools/ue_ground.py uses it as well, so its inputs and outputs stay as they are.
SURFACE = """
// Shade, wear and cover painted by the art kit. Plain grey means neither wear nor cover.
float Shade = Paint.r;
float Worn = saturate(1 - Paint.g / max(Paint.r, 0.02));
float Grown = saturate(1 - Paint.b / max(Paint.r, 0.02));
Shade = pow(max(Shade, 0.0001), 1.35);
float High = R.b;
float Tone = M1.r * 0.62 + M2.r * 0.38;

float3 Rel = C * 4;
float3 Col = Tint * Rel;
float Own = Paint.a < 0.004 ? 0 : frac(Paint.a * 5.13 + Rand * 3.71) * 2 - 1;      // 0: a stone that runs on into the next tile
Col *= 1 + Vary * Own;
Col *= lerp(1, 0.58 + 0.84 * Tone, Macro);
Col *= lerp(float3(1, 1, 1), float3(0.94, 1.0, 1.08), Macro * (M1.a * 2 - 1));
float Metalness = Metal * lerp(1, R.a, MetalMask);
float Roughness = Rough + (R.r - 0.5) + Own * Vary * 0.25 + (Tone - 0.5) * Macro * 0.2;

float W = smoothstep(0.34, 0.66, Worn * (0.40 + 0.42 * High + 0.50 * M2.r)) * Wear.a;
Col = lerp(Col, Wear.rgb * (0.70 + 0.35 * Rel.g), W);
Roughness = lerp(Roughness, WearRough, W);
Metalness = lerp(Metalness, WearMetal, W);

float Up = saturate(NormalWS.z * 1.7 - 0.6);
// Grime climbs from the floor and sits where the painted shade is dark, which is in corners and under ledges.
float Low = Foot * (1 - smoothstep(4, 130, PosZ + (M2.b - 0.5) * 110));
float Dark = Nook * saturate(1.25 - Paint.r * 1.75);
float G = smoothstep(0.34, 0.60, max(Grown * 0.95, K1.b * 1.05) + Up * CoverUp + Low * 0.42 + Dark * 0.55 + (M2.b + M1.b) * 0.42 - 0.40 - High * 0.22) * Cover.a;
Col = lerp(Col, Cover.rgb * (0.50 + 0.75 * High + 0.35 * M2.b), G);
Roughness = lerp(Roughness, 0.88, G);
Metalness *= 1 - G;

// Marks: K1 lies about everywhere, K2 are the painted symbols, few and large.
float Cut = max(K1.g, K2.g);
Col *= (1 - 0.62 * K1.r) * (1 - 0.80 * Cut);
Roughness = lerp(Roughness, 0.16, K1.a * 0.8);
float Painted = K2.b * Sign.a * (0.55 + 0.45 * High);
Col = lerp(Col, Sign.rgb * (0.75 + 0.35 * Rel.g), Painted);
Roughness = lerp(Roughness, lerp(0.7, 0.28, SignMetal), Painted);
Metalness = lerp(Metalness, SignMetal, Painted);

// Standing water in the low places, damp stone round it.
float Level = saturate(NormalWS.z * 9 - 8);
float Pool = M1.g * 0.78 + M2.g * 0.22 + (0.5 - High) * 0.07;
float Puddle = Wet > 0 ? smoothstep(1 - Wet, 1.05 - Wet, Pool) * Level : 0;
float Moist = max(Damp * smoothstep(0.60 - Wet, 1.02 - Wet, Pool), Low * 0.55 * (1 - Level));
Col *= lerp(1, 0.58, max(Puddle, Moist));
Roughness = lerp(Roughness, Roughness * 0.62, Moist);
// A film of water over the stone round the puddles: lamps stretch and break in it. Growth and the high grains stay dull.
float Wash = Film * Level * smoothstep(0.80 - 0.42 * Film - Wet, 1.02 - 0.34 * Film - Wet, M1.g * 0.72 + M2.g * 0.28) * (1 - 0.7 * G);
Roughness = lerp(Roughness, 0.11 + 0.20 * High * High, Wash);
Col *= 1 - 0.24 * Wash;
Roughness = lerp(Roughness, 0.045, Puddle);
Metalness *= 1 - Puddle;

Calm = Bump * (1 - 0.94 * Puddle) * (1 - 0.35 * G) * (1 - 0.45 * Wash);
float Hollow = lerp(R.g, 1, Puddle);
Col *= lerp(0.42, 1, Hollow) * Shade;
OutRough = clamp(Roughness, 0.03, 1);
OutMetal = saturate(Metalness);
OutShade = Hollow * Shade;
OutGlow = Tint * Rel * lerp(1, R.a, GlowMask) * Shade * (1 - G);
return Col;
"""

SURFACE_START = """
[branch] if (On < 0.5)
{
OutLight = float3(0, 0, 0);
OutLean = float3(0, 0, 0);
OutCoat = float2(0, 0);
OutThrough = float4(0, 0, 0, 1);
OutSpec = 0.5;
OutKind = 0;
"""
NEW_SURFACE = """
// ------------------------------------------------ The look of round four.
float Worn = saturate(1 - Paint.g / max(Paint.r, 0.02));
float Grown = saturate(1 - Paint.b / max(Paint.r, 0.02));
float Shade = pow(max(Paint.r, 0.0001), 1.35);
float High = R.b;
float Tone = M1.r * 0.62 + M2.r * 0.38;
float Up = saturate(NormalWS.z * 1.7 - 0.6);
float Level0 = saturate(NormalWS.z * 9 - 8);

float3 Rel = C * 4;
float3 Col = Tint * Rel;
float Own = Paint.a < 0.004 ? 0 : frac(Paint.a * 5.13 + Rand * 3.71) * 2 - 1;
float Lot = Paint.a < 0.004 ? 0 : frac(Paint.a * 11.7 + Rand * 7.13) * 2 - 1;
Col *= 1 + Vary * Own;
Col *= 1 + float3(0.10, 0.0, -0.13) * Lot * Hue;                                  // one stone warmer, the next colder
Col *= lerp(1, 0.58 + 0.84 * Tone, Macro);
Col *= lerp(float3(1, 1, 1), float3(0.94, 1.0, 1.08), Macro * (M1.a * 2 - 1));
Col *= 1 + Crisp * (High - 0.5) + Crisp * 0.35 * (Lie.w - 0.5);                   // hollows darker, so relief shows from far up
float Metalness = Metal * lerp(1, R.a, MetalMask);
float Roughness = Rough + (R.r - 0.5) + Own * Vary * 0.25 + (Tone - 0.5) * Macro * 0.2;

// Wear breaks off at the high grain first. A dark line under the bright edge makes it read as a chip.
float Chip = Worn * (0.30 + 0.46 * High + 0.34 * Soil.w + 0.24 * M2.r);
float Bare = smoothstep(0.36, 0.55, Chip) * Wear.a;
float Lip = smoothstep(0.22, 0.36, Chip) * Wear.a - Bare;
Col *= 1 - 0.40 * saturate(Lip);
Col = lerp(Col, Wear.rgb * (0.70 + 0.35 * Rel.g), Bare);
Roughness = lerp(Roughness, WearRough, Bare);
Metalness = lerp(Metalness, WearMetal, Bare);

// Growth and dirt have a height of their own. They fill the hollows first, end in single cushions, and keep a dark, damp seam.
float Low = Foot * (1 - smoothstep(4, 130, PosZ + (M2.b - 0.5) * 110));
float Dark = Nook * saturate(1.25 - Paint.r * 1.75);
float Rise = max(Grown * 0.95, K1.b * 1.05) + Up * CoverUp + Low * 0.42 + Dark * 0.55 + (M2.b + M1.b) * 0.42 - 0.56 + Soil.w * 0.42 - High * 0.30;
float G = smoothstep(0.36, 0.52, Rise) * Cover.a;
float Seam = saturate(smoothstep(0.24, 0.40, Rise) * Cover.a - G);
Col *= 1 - 0.34 * Seam;
float3 Tuft3 = Cover.rgb * (0.42 + 1.05 * Soil.w) * lerp(float3(1, 1, 1), lerp(float3(0.86, 0.98, 1.02), float3(1.32, 1.12, 0.78), Leaf), Tuft);
Col = lerp(Col, Tuft3, G);
Roughness = lerp(Roughness, 0.90, G);
Metalness *= 1 - G;

// Marks: K1 lies about everywhere, K2 are the painted symbols, few and large.
float Cut = max(K1.g, K2.g);
Col *= (1 - 0.62 * K1.r) * (1 - 0.80 * Cut);
Roughness = lerp(Roughness, 0.16, K1.a * 0.8);
float Painted = K2.b * Sign.a * (0.55 + 0.45 * High) * (1 - 0.7 * G);
Col = lerp(Col, Sign.rgb * (0.75 + 0.35 * Rel.g), Painted);
Roughness = lerp(Roughness, lerp(0.7, 0.28, SignMetal), Painted);
Metalness = lerp(Metalness, SignMetal, Painted);

// What the game did here. Fire dries, frost closes the water, so they come before it.
float Char = smoothstep(0.30, 0.62, Touched.y * 1.15 + (Soil.w - 0.5) * 0.35 - (High - 0.5) * 0.25 - 0.12) * step(0.01, Touched.y);
float Rimed = smoothstep(0.30, 0.66, Touched.z * 1.10 + (Soil.w - 0.5) * 0.45 + (High - 0.5) * 0.25 + Up * 0.12 - 0.18) * step(0.01, Touched.z);
float Soak = Touched.x * (1 - Char);

// Water finds the low places: the lie of the ground, the joints between stones and the hollows of the grain.
float Pool = M1.g * 0.74 + M2.g * 0.20 + (0.5 - Lie.w) * 0.12 + (0.5 - High) * 0.12 + (0.75 - Paint.r) * 0.10 + 0.03;
float Puddle = Wet > 0 ? smoothstep(1 - Wet, 1.035 - Wet, Pool) * Level0 : 0;
Puddle = max(Puddle, smoothstep(0.50, 0.58, Soak * 0.62 + (0.5 - Lie.w) * 0.22 + (0.5 - High) * 0.26) * Level0);
Puddle *= (1 - Char) * (1 - 0.6 * G);
float Moist = max(Damp * smoothstep(0.60 - Wet, 1.0 - Wet, Pool), Low * 0.55 * (1 - Level0));
Moist = max(Moist, Soak) * (1 - Char);
Col *= lerp(1, 0.55, max(Puddle, Moist * (1 - 0.4 * Metalness)));
float Wash = Film * Level0 * smoothstep(0.80 - 0.42 * Film - Wet, 1.02 - 0.34 * Film - Wet, M1.g * 0.72 + M2.g * 0.28) * (1 - 0.8 * G);
Wash = max(Wash, Soak * 0.9 * (1 - 0.6 * G)) * (1 - Char);
Wash *= saturate(1.25 - High * 0.75 * (1 - Puddle));                              // the highest grain stands out of the film
Col *= 1 - 0.20 * Wash;

// At quality 1 and 2 the water is a clear coat over stone that keeps its own dull shine. At quality 0 it only smooths the stone.
float Layer = max(max(Puddle, Wash * 0.85), Moist * 0.30) * Coats;
float Thin = Grade > 0.5 && Coats > 0.5 ? 1 : 0;
float Slick = lerp(lerp(lerp(Roughness, Roughness * 0.62, Moist), 0.11 + 0.20 * High * High, Wash), 0.045, Puddle);
Roughness = lerp(Slick, max(Roughness * 0.85, 0.32), Thin * saturate(Layer * 1.4));
Metalness *= 1 - Puddle * 0.7;
OutCoat = float2(Layer, lerp(lerp(0.30, 0.13 + 0.10 * High, Wash), 0.045, Puddle));

// Frost, with a dull crust and clear ice over standing water.
float Bloom = saturate(0.30 + 0.75 * Soil.w * (0.55 + 0.9 * M2.b) + (Lie.w - 0.5) * 0.8);
Col = lerp(Col, float3(0.24, 0.33, 0.39) * (0.50 + 0.70 * Bloom) * lerp(1, 0.55, Puddle), Rimed * (0.38 + 0.50 * Bloom));
Roughness = lerp(Roughness, lerp(0.52, 0.14, Puddle), Rimed);
Metalness *= 1 - Rimed;
OutCoat.x *= 1 - Rimed * 0.8;

// Char: black in the hollows, grey ash on what stands up, and coals that die down with the heat the game sends.
float Ash = smoothstep(0.55, 0.95, Soil.w * 0.7 + High * 0.35);
Col = lerp(Col, lerp(float3(0.014, 0.012, 0.012), float3(0.110, 0.104, 0.100), Ash * 0.6), Char * 0.93);
Roughness = lerp(Roughness, 0.92, Char);
Metalness *= 1 - Char;
float Vein = abs((Lie.w - 0.5) * 1.5 + (M2.b - 0.5) * 0.7 + (Soil.w - 0.6) * 0.30);
float Coal = Touched.w * Char * smoothstep(0.02 + 0.07 * Touched.w, 0.0, Vein) * saturate(1.3 - High * 0.8);      // fine veins that close as they cool

// Colours that turn with the view, as on mother-of-pearl and old glass.
float Facing = saturate(dot(NormalWS, V));
if (Sheen > 0.001)
{
	float Way = (1.15 + M2.r * 0.9 + Lie.w * 0.7 + Rel.g * 0.25) / max(Facing + 0.45, 0.45);
	float3 Film3 = 0.5 + 0.5 * cos(6.2831853 * (Way * float3(1.0, 1.21, 1.46) + float3(0.0, 0.33, 0.67)));
	float Much = Sheen * (0.35 + 0.65 * (1 - Facing)) * (1 - G) * (1 - Char) * (1 - Rimed);
	Col = lerp(Col, Film3 * (dot(Col, float3(0.3, 0.6, 0.1)) * 1.7 + 0.02), Much);
	Metalness = max(Metalness, 0.45 * Much);
}

// Frost and crystal glint: single flakes that catch the view as it passes. Soft in time, and gone before they are smaller than a pixel.
float Flakes = max(Glint * (1 - Char) * lerp(1, G, GlintOnCover), Rimed * 0.9) * (1 - Puddle);
float Sparkle = 0;
[branch] if (Flakes > 0.02 && Wide < 1.7)
{
	float3 Pl = abs(NormalWS.z) > 0.6 ? PosW.xyz : (abs(NormalWS.x) > abs(NormalWS.y) ? PosW.yzx : PosW.xzy);
	float2 Fq = Pl.xy / 3.4;
	float2 Fi = floor(Fq);
	float4 Fh = frac(sin(float4(dot(Fi, float2(127.1, 311.7)), dot(Fi, float2(269.5, 183.3)), dot(Fi, float2(419.2, 371.9)), dot(Fi, float2(73.7, 157.1)))) * 43758.5453);
	float Fd = length(Fq - Fi - 0.25 - Fh.xy * 0.5);
	float3 Fn = normalize(float3(Fh.zw * 2 - 1, frac(Fh.x * 9.7) * 1.2) + NormalWS * 0.5);
	Sparkle = pow(saturate(dot(Fn, V)), 22) * smoothstep(0.24, 0.06, Fd) * Flakes * saturate(3.4 - Wide * 2);
}

Calm = Bump * (1 - 0.94 * Puddle) * (1 - 0.55 * G) * (1 - 0.40 * Wash) * (1 - 0.45 * Rimed);
OutLean = Lie.xyz * Swell * (1 - Puddle) + Soil.xyz * max(max(G * Tuft, Rimed * 0.55), Char * 0.6) * (1 - 0.8 * Puddle) + Ripple * 0.035 * Puddle * (1 - Rimed);
float Hollow = lerp(R.g, 1, Puddle);
Hollow = lerp(Hollow, 0.55 + 0.45 * Soil.w, max(G, Char) * 0.7);
Col *= lerp(0.42, 1, Hollow) * Shade;
OutSpec = 0.5 * lerp(0.30, 1, Hollow) * (1 - 0.5 * G);
OutRough = clamp(Roughness, 0.03, 1);
OutMetal = saturate(Metalness);
OutShade = Hollow * Shade;
OutGlow = Tint * Rel * lerp(1, R.a, GlowMask) * Shade * (1 - G) * (1 - 0.85 * Char) * (1 - 0.5 * Rimed);
OutLight = float3(1.0, 0.17, 0.02) * Coal * 0.55 + float3(0.75, 0.88, 1.0) * Sparkle * 0.55;

// Which way of lighting: 0 plain, 1 clear coat, 2 light that goes through or a soft nap. Water wins over the last.
OutKind = Grade < 0.5 ? 0 : (Coats > 0.5 && Layer > 0.08 ? 1 : (Through > 0.001 && Metalness < 0.5 ? 2 : 0));
OutThrough = float4(saturate(Tint * Rel * lerp(float3(1, 1, 1), Inside, 0.7) * 1.6 * Shade) * (1 - G) * (1 - Char), saturate(1 - Through));
if (OutKind > 1.5) { OutCoat.x = Through; }                                       // the coat's place in the picture holds the nap here
return max(Col, 0);
"""
FULL_SURFACE = SURFACE_START + SURFACE + "}\n" + NEW_SURFACE

# Where a mark lies: one place per cell of a coarse grid, turned, moved and picked by the number of the cell. Pick decides the row.
MARK = """
float2 Q = P / Grid + Shift;
float2 Id = floor(Q);
float2 F = Q - Id - 0.5;
float4 H = frac(sin(float4(dot(Id, float2(127.1, 311.7)), dot(Id, float2(269.5, 183.3)), dot(Id, float2(419.2, 371.9)), dot(Id, float2(73.7, 157.1)))) * 43758.5453);
float Half = lerp(SizeLow, SizeHigh, H.y) * 0.5 / Grid;
float Turn = H.z * 6.2831853;
float2 Off = (frac(H.wx * 7.31) - 0.5) * 2 * max(0, 0.5 - Half);
float2 L = F - Off;
L = float2(L.x * cos(Turn) - L.y * sin(Turn), L.x * sin(Turn) + L.y * cos(Turn)) / Half;
float There = H.x < Share ? 1 : 0;
float Pick = frac(H.w * 5.77);
float Row = Symbols > 0.5 ? 2 : Pick < Trace ? 3 : Pick < Trace + Stain ? 1 : 0;
float Column = floor(frac(H.y * 9.13) * 3.999);
if (Row == 3) { Column = min(floor(lerp(First, Last + 0.999, frac(H.y * 9.13))), 3); }
Seen = There * smoothstep(1.0, 0.94, max(abs(L.x), abs(L.y)));
return (float2(Column, Row) + saturate(L * 0.5 + 0.5)) * 0.25;
"""

NORMAL = """
// Bend: the slopes of the three projections, already added up. Lean: growth, frost, ripples and the lie of the ground.
// Works in whatever space N is in.
return normalize(N + Calm * Bend + Lean);
"""

DITHER = """
if (Fade <= 0.001) return 1;
float2 P = Parameters.SvPosition.xy + 5.588238 * float(View.StateFrameIndexMod8);
float Noise = frac(52.9829189 * frac(dot(P, float2(0.06711056, 0.00583715))));
return Noise < 1 - Fade ? 1 : 0;
"""


def picture_file(name):
    """The file a texture is made from: the 2048 one where kit_textures.py has written it."""
    large = os.path.join(TEXTURE_FILES_2K, name + ".png")
    return large if os.path.isfile(large) else os.path.join(TEXTURE_FILES, name + ".png")


def picture(name):
    return need(assets().load_asset("%s/%s" % (TEXTURES, name)), "no texture " + name)


def fill_common(graph, tint, glow):
    colour = graph.vector("Tint", tint)
    shade = (graph.node("VertexColor"), "R")
    glow = graph.scalar("Glow", glow)
    warm = graph.node("Constant3Vector", Constant=unreal.LinearColor(2.4, 2.1, 1.7, 1.0))
    flash = graph.mul(warm, graph.scalar("Flash", 0.0))
    return colour, shade, glow, flash


def fill_lit(graph):
    transform = lambda source, a, b: graph.node(
        "Transform", {"": source}, TransformSourceType=pick(unreal.MaterialVectorCoordTransformSource, a),
        TransformType=pick(unreal.MaterialVectorCoordTransform, b))
    sampler = lambda kind: pick(unreal.MaterialSamplerType, kind)
    shared = pick(unreal.SamplerSourceMode, "SSM_Wrap_WorldGroupSettings")

    # Where on the texture: the world, so that tiles join, or the piece itself, so that nothing swims when it moves.
    rand = graph.node("PerInstanceRandom")
    world = graph.node("TruncateLWC", {"": graph.node("WorldPosition")})
    own = graph.add(graph.node("LocalPosition"), graph.mul(rand, by=970.0))
    place = graph.switch("World", world, own)
    normal_ws = graph.node("VertexNormalWS")
    normal = graph.switch("World", normal_ws, transform(normal_ws, "TRANSFORMSOURCE_World", "TRANSFORM_Instance"))
    drift = graph.mul(graph.node("Time"), graph.node("Constant3Vector", Constant=unreal.LinearColor(0.021, 0.013, -0.017, 0.0)))
    still = graph.mul(place, graph.scalar("Scale", 0.005))
    scaled = graph.switch("Drifts", graph.add(still, drift), still)
    mesh_uv = graph.mul(graph.mul(graph.node("TextureCoordinate"), by=100.0), graph.scalar("Scale", 0.005))

    # Two broad noises, on a slanted plane so that one lookup serves every side.
    # Plain nodes, not code: the compiler then knows how fast the position changes and picks the right mip.
    def slant(u, v):
        parts = [graph.node("DotProduct", {"A": place, "B": graph.node("Constant3Vector", Constant=unreal.LinearColor(*d, 0.0))})
                 for d in (u, v)]
        return graph.node("AppendVector", {"A": parts[0], "B": parts[1]})
    flat, turned = slant((1.0, 0.0, 0.37), (0.0, 1.0, 0.61)), slant((0.8, -0.6, -0.07), (0.6, 0.8, 0.71))
    macro = [(graph.node("TextureSample", {"UVs": graph.mul(uv, by=1.0 / size)}, Texture=picture("T_GloamMacro"),
                         SamplerType=sampler("SAMPLERTYPE_LinearColor"), SamplerSource=shared), "RGBA")
             for uv, size in ((flat, 2700.0), (turned, 530.0))]

    # Marks on floors. The texture level is worked out from the distance, because the places jump from cell to cell.
    nothing = graph.node("Constant4Vector", Constant=unreal.LinearColor(0.0, 0.0, 0.0, 0.0))
    amounts = graph.vector("Marks", (0.0, 0.0, 0.0, 0.0))
    ground = graph.mask(world, "RG")
    share = {"R": graph.mask(amounts, "R"), "G": graph.mask(amounts, "G"), "B": graph.mask(amounts, "B"), "A": (amounts, "A")}

    def mark(symbols, grid, shift, low, high, chance):
        number = lambda x: graph.node("Constant", R=float(x))
        spot = graph.code("Mark", 2, MARK, {
            "P": ground, "Grid": number(grid), "Shift": number(shift), "SizeLow": number(low), "SizeHigh": number(high), "Share": chance,
            "Stain": share["G"], "Trace": share["B"], "First": graph.scalar("TraceFirst", 0.0), "Last": graph.scalar("TraceLast", 0.0),
            "Symbols": number(symbols)}, (("Seen", 1),))
        level = graph.code("Mark level", 1, "return clamp(log2(max(D, 1) * 0.93 / 1600 * 256 / Size), 0, 5);",
                           {"D": graph.node("PixelDepth"), "Size": number((low + high) / 2)})
        look = graph.node("TextureSample", {"UVs": (spot, "return")}, Texture=picture("T_GloamMarks"), SamplerType=sampler("SAMPLERTYPE_LinearColor"),
                          SamplerSource=shared, MipValueMode=pick(unreal.TextureMipValueMode, "TMVM_MipLevel"))
        graph.link(level, look, "MipLevel")
        return graph.switch("Marked", graph.mul((look, "RGBA"), (spot, "Seen")), nothing)
    small = mark(0, 470.0, 0.0, 170.0, 330.0, share["R"])
    large = mark(1, 1560.0, 0.37, 300.0, 400.0, share["A"])

    # What the textures say here. How fast the place changes is worked out by nodes, because Nanite cannot see it inside of code.
    on, grade, paint, view = graph.shared("On"), graph.shared("Level"), graph.whole(graph.node("VertexColor")), graph.node("CameraVectorWS")
    maps = {"CMap": graph.picture_input("ColourMap", "T_Slate_C", "SAMPLERTYPE_Color"),
            "RMap": graph.picture_input("PackedMap", "T_Slate_R", "SAMPLERTYPE_LinearColor"),
            "NMap": graph.picture_input("SlopeMap", "T_Slate_N", "SAMPLERTYPE_Normal"),
            "SoilMap": graph.picture_input("SoilMap", "T_GloamSoil", "SAMPLERTYPE_LinearColor"),
            "GrainMap": graph.picture_input("GrainMap", "T_GloamGrain", "SAMPLERTYPE_LinearColor")}
    pond = graph.node("Max", {"A": graph.scalar("Wet", 0.0), "B": graph.mul(graph.scalar("Film", 0.0), by=0.3)})
    wants = dict(maps, Pos=scaled, DxP=graph.node("DDX", {"": scaled}), DyP=graph.node("DDY", {"": scaled}), N=normal, V=view, Paint=paint,
                 Rand=rand, M1=macro[0], M2=macro[1], On=on, Grade=grade, Stones=graph.node("Constant", R=1.0 if LIT == "M_GloamLit" else 0.0), Spin=graph.scalar("Spin", DEFAULTS["Spin"]), Deep=graph.scalar("Deep", 0.0),
                 Scale=graph.scalar("Scale", 0.005), Pond=pond, Clock=graph.node("Time"))
    gives = (("OutPack", 4), ("OutBend", 3), ("OutSoil", 4), ("OutLie", 4), ("OutLeaf", 1), ("OutRipple", 3), ("OutWide", 1))
    three = graph.code("Read three sides", 3, read_code(False), wants, gives)
    along = graph.code("Read mesh UVs", 3, read_code(True), dict(
        wants, Uv0=mesh_uv, Uvx=graph.node("DDX", {"": mesh_uv}), Uvy=graph.node("DDY", {"": mesh_uv})), gives)
    got = {name: graph.switch("MeshUV", (along, name), (three, name)) for name in ["return"] + [n for n, _ in gives]}
    touched = touched_places(graph, world, macro[1], graph.mask(got["OutSoil"], "A"))

    colour_in = graph.vector("Tint", (0.3, 0.3, 0.3, 1.0))
    glow = graph.scalar("Glow", 0.0)
    wear, cover = graph.vector("Wear", (0.3, 0.3, 0.3, 0.0)), graph.vector("Cover", (0.1, 0.1, 0.1, 0.0))
    inputs = {"C": got["return"], "R": got["OutPack"], "M1": macro[0], "M2": macro[1], "Paint": paint, "NormalWS": normal_ws,
              "Soil": got["OutSoil"], "Lie": got["OutLie"], "Leaf": got["OutLeaf"], "Ripple": got["OutRipple"], "Wide": got["OutWide"],
              "On": on, "Grade": grade, "V": view, "PosW": world, "Touched": touched, "Inside": graph.vector("Inside", (1.0, 1.0, 1.0, 1.0)),
              "Rand": rand, "Tint": colour_in, "Wear": graph.whole(wear), "Cover": graph.whole(cover),
              "Rough": graph.scalar("Rough", 0.6), "Metal": graph.scalar("Metal", 0.0),
              "K1": small, "K2": large, "Sign": graph.whole(graph.vector("Sign", (0.6, 0.6, 0.55, 0.0))), "PosZ": graph.mask(world, "B")}
    for name in ("Film", "Foot", "Nook", "SignMetal", "WearRough", "WearMetal", "CoverUp", "Wet", "Damp", "Macro", "Vary", "GlowMask", "MetalMask", "Bump",
                 "Hue", "Crisp", "Swell", "Tuft", "Coats", "Through", "Sheen", "Glint", "GlintOnCover"):
        inputs[name] = graph.scalar(name, DEFAULTS[name])
    skin = graph.code("Surface", 3, FULL_SURFACE, inputs, (
        ("Calm", 1), ("OutRough", 1), ("OutMetal", 1), ("OutShade", 1), ("OutGlow", 3), ("OutLight", 3), ("OutLean", 3), ("OutCoat", 2),
        ("OutThrough", 4), ("OutSpec", 1), ("OutKind", 1)))
    graph.out((skin, "return"), "MP_BaseColor")
    graph.out((skin, "OutRough"), "MP_Roughness")
    graph.out((skin, "OutMetal"), "MP_Metallic")
    graph.out((skin, "OutSpec"), "MP_Specular")
    graph.out((skin, "OutShade"), "MP_AmbientOcclusion")

    # The way of lighting is chosen for each pixel. An instance that never needs coat, depth or nap has none of it in its shader.
    plain, kind = graph.shading("MSM_DefaultLit"), (skin, "OutKind")
    soft = graph.switch("Fuzzy", graph.shading("MSM_Cloth"), graph.shading("MSM_Subsurface"))
    second = graph.switch("Soft", graph.node("If", {"A": kind, "AGreaterThanB": soft, "ALessThanB": plain}, ConstB=1.5), plain)
    first = graph.node("If", {"A": kind, "AGreaterThanB": second, "ALessThanB": graph.node(
        "If", {"A": kind, "AGreaterThanB": graph.shading("MSM_ClearCoat"), "ALessThanB": plain}, ConstB=0.5)}, ConstB=1.5)
    graph.out(graph.switch("Coated", first, second), "MP_ShadingModel")
    graph.out(graph.mask((skin, "OutCoat"), "R"), "MP_CustomData0")
    graph.out(graph.mask((skin, "OutCoat"), "G"), "MP_CustomData1")
    graph.out(graph.mask((skin, "OutThrough"), "RGB"), "MP_SubsurfaceColor")
    graph.out(graph.mask((skin, "OutThrough"), "A"), "MP_Opacity")

    # Growth and ripples lean on the shape after the grain of the material. Both are worked out in the space of the piece.
    calm, lean = (skin, "Calm"), (skin, "OutLean")
    bent = graph.code("Normal", 3, NORMAL, {"N": normal, "Calm": calm, "Bend": got["OutBend"], "Lean": lean})
    bent = graph.switch("World", bent, transform(bent, "TRANSFORMSOURCE_Instance", "TRANSFORM_World"))
    grain = graph.code("Mesh normal", 3, "return float3(S.xy * Calm, sqrt(max(1 - dot(S.xy, S.xy), 0.01)));", {"S": got["OutBend"], "Calm": calm})
    leant = graph.switch("World", lean, transform(lean, "TRANSFORMSOURCE_Instance", "TRANSFORM_World"))
    grain = graph.code("Mesh normal and growth", 3, "return normalize(normalize(A) + B);",
                       {"A": transform(grain, "TRANSFORMSOURCE_Tangent", "TRANSFORM_World"), "B": leant})
    graph.out(graph.switch("MeshUV", grain, bent), "MP_Normal")

    warm = graph.node("Constant3Vector", Constant=unreal.LinearColor(2.4, 2.1, 1.7, 1.0))
    rim = graph.mul(graph.node("Fresnel", Exponent=3.0, BaseReflectFraction=0.0), graph.scalar("Rim", 0.0))
    light = graph.add(graph.add(graph.mul((skin, "OutGlow"), glow), graph.mul(colour_in, rim)), (skin, "OutLight"))
    graph.out(graph.add(light, graph.mul(warm, graph.scalar("Flash", 0.0))), "MP_EmissiveColor")

    # Fade, for scenery between the camera and the hero. The shadow stays, or the light would jump.
    fade = graph.code("Fade", 1, "return max(A, B);", {
        "A": graph.scalar("Fade", 0.0, bUseCustomPrimitiveData=True, PrimitiveDataIndex=0),
        "B": graph.node("PerInstanceCustomData", ConstDefaultValue=0.0, DataIndex=0)})
    seen = graph.code("Dither", 1, DITHER, {"Fade": fade})
    whole = graph.node("Constant", R=1.0)
    graph.out(graph.node("ShadowReplace", {"Default": seen, "Shadow": whole}), "MP_OpacityMask")


def touched_places(graph, world, noise, fray):
    """Wet, burnt, frozen and heat at this point. noise, fray: what makes the edge uneven, coarse and fine."""
    spots = {**{"A%d" % i: graph.shared("At%d" % i) for i in range(SPOTS)}, **{"B%d" % i: graph.shared("Do%d" % i) for i in range(SPOTS)}}
    code = TOUCH.replace("LIST_A", ", ".join("A%d" % i for i in range(SPOTS))).replace("LIST_B", ", ".join("B%d" % i for i in range(SPOTS)))
    return graph.code("Touched places", 4, code.replace("SPOTS", str(SPOTS)), dict(spots, PosW=world, Count=graph.shared("Count"), M2=noise, Fray=fray))


# Glow and veil stay as they were on purpose: warnings and lamps are made of them, and a fade where they meet the floor would dim them.
def fill_glow(graph):
    colour, shade, glow, flash = fill_common(graph, (0.75, 0.85, 1.0, 1.0), 1.0)
    # U of the first UV set is a flag from the kit: 1 means "bright at the edge, faint in the middle".
    flag = graph.mask(graph.node("TextureCoordinate"), "R")
    edge = graph.add(graph.node("Fresnel", Exponent=2.6, BaseReflectFraction=0.0), by=0.05)
    rim = graph.node("LinearInterpolate", {"B": edge, "Alpha": flag}, ConstA=1.0)
    light = graph.mul(graph.mul(graph.mul(colour, shade), glow), rim)
    graph.out(graph.add(light, flash), "MP_EmissiveColor")


def fill_veil(graph):
    colour, shade, glow, flash = fill_common(graph, (0.75, 0.85, 1.0, 0.35), 0.6)
    graph.out(graph.add(graph.mul(colour, glow), flash), "MP_EmissiveColor")
    graph.out(graph.node("Saturate", {"": graph.mul((colour, "A"), shade)}), "MP_Opacity")


def fill_water(graph):
    """Shallow water: two sheets of ripples drifting across each other, clearer from above, with drifting lines of light."""
    colour, shade, glow, flash = fill_common(graph, (0.04, 0.15, 0.16, 0.62), 0.0)
    world = graph.node("TruncateLWC", {"": graph.node("WorldPosition")})
    place = graph.mask(world, "RG")
    linear, normal = (pick(unreal.MaterialSamplerType, k) for k in ("SAMPLERTYPE_LinearColor", "SAMPLERTYPE_Normal"))

    def sheet(size, x, y, kind, sort, pin):
        uv = graph.node("Panner", {"Coordinate": graph.mul(place, by=1.0 / size)}, SpeedX=x, SpeedY=y)
        return graph.node("TextureSample", {"UVs": uv}, Texture=picture("T_Water_" + kind), SamplerType=sort), pin
    a, b = sheet(420.0, 0.016, 0.009, "N", normal, "RGB"), sheet(290.0, -0.011, 0.017, "N", normal, "RGB")
    line_a, line_b = sheet(420.0, 0.016, 0.009, "R", linear, "A"), sheet(330.0, -0.013, -0.008, "R", linear, "A")
    # Round four: foam where the water meets something, and a skin of ice where the game has frozen it. Both 0 in the look before.
    contact = graph.node("DepthFade", {"Opacity": graph.node("Constant", R=1.0)}, FadeDistanceDefault=22.0)
    froth = graph.code("Foam and ice", 2, """
if (On < 0.5) { return float2(0, 0); }
float Ice = smoothstep(0.25, 0.60, Touched.z + (A - 0.3) * 0.25) * step(0.01, Touched.z);
float Foam = smoothstep(0.30, 0.75, (1 - Contact) * (0.55 + 1.6 * A + 0.9 * B)) * 0.55 * (1 - Ice);
return float2(Foam, Ice);
""", {"On": graph.shared("On"), "Contact": contact, "A": line_a, "B": line_b,
       "Touched": touched_places(graph, world, (line_a[0], "RGBA"), graph.node("Constant", R=0.5))})
    bent = graph.code("Ripples", 3, "return normalize(float3((A.xy + B.xy) * 0.55 * (1 - 0.85 * Froth.y), 1));", {"A": a, "B": b, "Froth": froth})
    graph.out(bent, "MP_Normal")
    lines = graph.code("Lines", 1, "return saturate(A * B * 1.6 + (A + B) * 0.04) * (1 - 0.7 * Froth.y);", {"A": line_a, "B": line_b, "Froth": froth})
    graph.out(graph.code("Water colour", 3, """
float3 Col = Tint * (0.75 + Shade * 0.25) + L * 0.22;
Col = lerp(Col, float3(0.42, 0.50, 0.50), Froth.x);
return lerp(Col, float3(0.20, 0.29, 0.34) * (0.8 + 0.8 * A), Froth.y * 0.85);
""", {"Tint": colour, "Shade": shade, "L": lines, "Froth": froth, "A": line_a}), "MP_BaseColor")
    graph.out(graph.code("Water roughness", 1, "return lerp(lerp(Rough, 0.55, Froth.x), 0.20, Froth.y);",
                         {"Rough": graph.scalar("Rough", 0.06), "Froth": froth}), "MP_Roughness")
    graph.out(graph.scalar("Metal", 0.0), "MP_Metallic")
    light = graph.code("Water light", 3, "return Tint * (Glow + L * 0.9);", {"Tint": colour, "Glow": glow, "L": lines})
    graph.out(graph.add(light, flash), "MP_EmissiveColor")
    solid = graph.code("Water depth", 1, "return saturate(max(lerp(Alpha, 0.96, F) + L * 0.25, max(Froth.x, Froth.y) * 0.9));",
                       {"Froth": froth, "Alpha": (colour, "A"), "F": graph.node("Fresnel", Exponent=4.0, BaseReflectFraction=0.04), "L": lines})
    graph.out(graph.node("DepthFade", {"Opacity": solid}, FadeDistanceDefault=14.0), "MP_Opacity")


def build_collection():
    """The numbers of MPC_GloamSurface. What is there already stays, because materials know each entry by a hidden number."""
    made = make_or_load(MATERIALS, COLLECTION, unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())
    scalars = {"On": 1.0, "Level": 0.0, "Count": 0.0}         # the new look at its cheapest, should the game never write anything
    vectors = ["At%d" % i for i in range(SPOTS)] + ["Do%d" % i for i in range(SPOTS)]
    for key, struct, wanted in (("ScalarParameters", unreal.CollectionScalarParameter, list(scalars)),
                                ("VectorParameters", unreal.CollectionVectorParameter, vectors)):
        rows = list(made.get_editor_property(key))
        have = {str(row.get_editor_property("ParameterName")) for row in rows}
        for name in wanted:
            if name not in have:
                row = struct()
                row.set_editor_property("ParameterName", name)
                row.set_editor_property("DefaultValue", scalars[name] if name in scalars else unreal.LinearColor(0.0, 0.0, 0.0, 0.0))
                rows.append(row)
        if len(rows) != len(have):
            made.set_editor_property(key, rows)
    names = {str(n) for n in made.get_scalar_parameter_names()} | {str(n) for n in made.get_vector_parameter_names()}
    need(names.issuperset([*scalars, *vectors]), "%s lacks entries: %s" % (COLLECTION, sorted(names)))
    save(made)
    say("material " + COLLECTION)


def build_master(name, blend, unlit, fill, world_normal=False, **more):
    material = make_or_load(MATERIALS, name, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(material)
    material.set_editor_property("BlendMode", pick(unreal.BlendMode, blend))
    material.set_editor_property("ShadingModel", pick(unreal.MaterialShadingModel, "MSM_Unlit" if unlit else
                                                      "MSM_FromMaterialExpression" if name == LIT else "MSM_DefaultLit"))
    material.set_editor_property("TwoSided", False)
    material.set_editor_property("bTangentSpaceNormal", not world_normal)
    for key, value in more.items():
        material.set_editor_property(key, value)
    fill(Graph(material))
    uses = ["MATUSAGE_InstancedStaticMeshes"] + (["MATUSAGE_Nanite"] if name == LIT else []) + (["MATUSAGE_SkeletalMesh"] if name == VEIL else [])     # bodies wear veils
    for word in uses:
        MEL.set_base_material_usage(material, pick(unreal.MaterialUsage, word), True)
    errors = [str(e) for e in MEL.recompile_material(material)]
    need(not errors, "%s does not compile: %s" % (name, "; ".join(errors)))
    for word in uses:
        need(MEL.has_material_usage(material, pick(unreal.MaterialUsage, word)), "%s is not marked for %s" % (name, word))
    save(material)
    say("material " + name)
    return material


def expected(slot):
    """Names and settings of the instances for one slot."""
    names = ["MI_" + slot]
    if MASTER_OF.get(slot, LIT) == LIT:
        names += ["MI_%s_W" % slot, "MI_%s_F" % slot]
        if slot in RIMED:
            names += ["MI_%s_W_Rime" % slot, "MI_%s_F_Rime" % slot]
    if slot == "Water":
        names.append("MI_Water_Night")
    return names


def numbers_for(name):
    """(master, vectors, scalars, switches) of one instance."""
    parts = name.split("_")
    slot, way = parts[1], parts[2] if len(parts) > 2 else ""
    tint, rough, metal, glow = MATS[slot]
    master = MASTER_OF.get(slot, LIT)
    alpha = {"Veil": 0.35, "Water": 0.62}.get(slot, 1.0)
    vectors, scalars, switches = {"Tint": (*tint, alpha)}, {"Glow": glow, "Flash": 0.0}, {}
    if name == "MI_Water_Night":
        vectors["Tint"] = NIGHT_WATER
    if master in (LIT, WATER):
        scalars.update(Rough=rough, Metal=metal)
    if master == LIT:
        look = dict(DEFAULTS, **{**LOOKS.get(slot, {}), **FINER.get(slot, {})})
        if name.endswith("_Rime"):
            look.update(RIME)
        for key in VECTORS:
            vectors[key] = (*look[key][0], look[key][1])
        vectors["Marks"] = look["Marks"] if way == "F" else (0.0, 0.0, 0.0, 0.0)
        scalars.update({k: v for k, v in look.items() if k not in (*VECTORS, "Marks")})
        scalars["Scale"] = 1.0 / texture_facts()[slot]["size"]
        dim = {"F": FLOOR_DIM.get(slot, 0.80), "W": SCENERY_DIM.get(slot, 1.0)}.get(way, 1.0)
        if name.endswith("_F_Rime"):
            dim = 0.62
        if dim < 1.0:
            vectors["Tint"] = (*(dim * t for t in tint), alpha)
            for key in ("Wear", "Cover"):                     # the worn and the grown over parts go down with the rest
                share = min(1.0, dim / 0.80)
                vectors[key] = (*(share * c for c in vectors[key][:3]), vectors[key][3])
        if way != "F":
            scalars["Wet"] = scalars["Film"] = 0.0
            scalars["CoverUp"] = scalars["CoverUp"] if way == "W" else 0.0
        if way == "":
            scalars["Damp"] = 0.0
            scalars["Macro"] *= 0.5
        if way != "W":
            scalars["Foot"] = 0.0
        # Water lies on floors only, and only there does the view go down into the relief. Small things have no lie of the land.
        scalars["Coats"] = 1.0 if way == "F" and max(scalars["Wet"], scalars["Film"]) > 0 else 0.0
        if way != "F":
            scalars["Deep"] = 0.0
        if way == "":
            scalars["Swell"] *= 0.4
            scalars["Crisp"] *= 0.6
        soft = scalars["Through"] > 0
        switches = {"Coated": scalars["Coats"] > 0, "Soft": soft, "Fuzzy": soft and slot in FUZZY,
                    "World": way != "", "MeshUV": slot in MESH_UV, "Marked": way == "F" and max(look["Marks"]) > 0, "Drifts": slot in DRIFTS}
    return master, vectors, scalars, switches


def build_instance(name, masters):
    master, vectors, scalars, switches = numbers_for(name)
    slot = name.split("_")[1]
    inst = make_or_load(MATERIALS, name, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.clear_all_material_instance_parameters(inst)
    MEL.set_material_instance_parent(inst, masters[master])
    for key, value in vectors.items():
        MEL.set_material_instance_vector_parameter_value(inst, key, unreal.LinearColor(*value))
    for key, value in scalars.items():
        MEL.set_material_instance_scalar_parameter_value(inst, key, value)
    if master == LIT:
        for key, kind in (("ColourMap", "C"), ("SlopeMap", "N"), ("PackedMap", "R")):
            MEL.set_material_instance_texture_parameter_value(inst, key, picture("T_%s_%s" % (slot, kind)))
        for key, value in switches.items():
            MEL.set_material_instance_static_switch_parameter_value(inst, key, value)
        rules = inst.get_editor_property("BasePropertyOverrides")
        fades = "_W" in name
        rules.set_editor_property("bOverride_BlendMode", fades)
        rules.set_editor_property("BlendMode", pick(unreal.BlendMode, "BLEND_Masked" if fades else "BLEND_Opaque"))
        inst.set_editor_property("BasePropertyOverrides", rules)
    MEL.update_material_instance(inst)
    for key, value in scalars.items():
        got = MEL.get_material_instance_scalar_parameter_value(inst, key)
        need(abs(got - value) < 1e-4, "%s: %s is %s, wanted %s" % (name, key, got, value))
    save(inst)
    say("material " + name)


def build_masters():
    build_collection()
    return {
        LIT: build_master(LIT, "BLEND_Opaque", False, fill_lit, True),
        GLOW: build_master(GLOW, "BLEND_Additive", True, fill_glow),
        VEIL: build_master(VEIL, "BLEND_Translucent", True, fill_veil),
        WATER: build_master(WATER, "BLEND_Translucent", False, fill_water, True,
                            TranslucencyLightingMode=pick(unreal.TranslucencyLightingMode, "TLM_SurfacePerPixelLighting")),
    }
