"""Builds /Game/Textures, /Game/Materials, /Game/Meshes, /Game/Icons and /Game/Maps/L_Delve from the files in Art.

Run it through the gate, which allows one Unreal at a time (PowerShell):
  & C:\\Games\\Gloamdelve\\Tools\\unreal_gate.ps1 -Script C:\\Games\\Gloamdelve\\Tools\\ue_import.py -Log C:\\path\\import.log -More "-AllowCommandletRendering"

Optional, as environment variables or as lines "GLOAM_STEPS=meshes" in Saved/import.txt:
  GLOAM_STEPS  any of: textures,materials,ground,meshes,icons,map   (default: all, in that order)
  GLOAM_ONLY   mesh, icon, texture or material names, comma separated   (default: all)
  GLOAM_FORCE  1 = also do what has not changed

Safe to run again, and quick: Art/Export/imported.json remembers what each asset was made from, and an asset is only
made again when its source, its settings or the asset file itself changed. Any problem raises at the end.
Meshes come from GloamMeshList.inl and its three companions, facts about them from manifest.json, manifest_animals.json
and manifest_people.json. A mesh of another package whose file is not there yet is skipped with a note.
check_assets.py imports this file for its tables; nothing runs in that case.
"""
import hashlib
import json
import math
import os
import re
import sys

import unreal

sys.dont_write_bytecode = True
PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
sys.path.insert(0, os.path.join(PROJECT, "Tools"))
import ue_surfaces as surfaces  # noqa: E402
from ue_surfaces import (LIT, GLOW, VEIL, WATER, MATS, MATERIALS, SCALARS, TEXTURES, Graph, assets, make_or_load, need, pick, save,  # noqa: E402,F401
                         say)

EXPORT = os.path.join(PROJECT, "Art", "Export")
MESH_LIST = os.path.join(PROJECT, "Source", "Gloamdelve", "GloamMeshList.inl")
MESHES, ICONS, MAP = "/Game/Meshes", "/Game/Icons", "/Game/Maps/L_Delve"
LEDGER = os.path.join(EXPORT, "imported.json")
ICON_SIZE = 128
SETTINGS = 5                    # raise it when the import settings below change, to have everything imported again

MEL = unreal.MaterialEditingLibrary


# ---------------------------------------------------------------- What was made before

class Ledger:
    """asset path -> what it was made from, and the time stamp of the asset file that came out."""

    def __init__(self):
        self.data = {}
        if os.path.exists(LEDGER):
            try:
                with open(LEDGER, encoding="utf-8") as handle:
                    self.data = json.load(handle)
            except ValueError:
                say("imported.json cannot be read, so everything is made again")
        self.force = option("GLOAM_FORCE") == "1"

    @staticmethod
    def stamp(path):
        file = os.path.join(PROJECT, "Content", path[len("/Game/"):] + ".uasset")
        return [os.path.getsize(file), int(os.path.getmtime(file))] if os.path.exists(file) else None

    def fresh(self, path, source):
        known = self.data.get(path)
        return bool(known) and not self.force and known[0] == source and known[1] == self.stamp(path) and known[1] is not None

    def note(self, path, source):
        self.data[path] = [source, self.stamp(path)]

    def write(self):
        with open(LEDGER + ".part", "w", encoding="utf-8") as handle:
            json.dump(self.data, handle, indent=0, sort_keys=True)
        os.replace(LEDGER + ".part", LEDGER)


def option(name):
    text = os.environ.get(name, "").strip()
    path = os.path.join(PROJECT, "Saved", "import.txt")
    if not text and os.path.isfile(path):
        with open(path, encoding="utf-8") as handle:
            for line in handle:
                if line.strip().startswith(name + "="):
                    text = line.split("=", 1)[1].strip()
    return text


def digest(*parts):
    """A short number for files (given as paths that exist) and plain values."""
    total = hashlib.md5()
    for part in parts:
        if isinstance(part, str) and os.path.isfile(part):
            with open(part, "rb") as handle:
                total.update(handle.read())
        else:
            total.update(repr(part).encode())
    return total.hexdigest()


def mesh_tools():
    """The static mesh subsystem only exists once its module is loaded."""
    found = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) if hasattr(
        unreal, "StaticMeshEditorSubsystem") else None
    if found is None:
        unreal.load_module("StaticMeshEditor")
        found = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
    return need(found, "no StaticMeshEditorSubsystem")


def read_mesh_list():
    """Rows of the four mesh lists, as dicts: name, size, pivot, mat, collision, owner ("" = this package)."""
    row = re.compile(r"^GLOAM_MESH\((\w+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*(\w+),\s*(\w+),\s*(\w+),\s*(\w+)\)")
    rows = []
    for owner, path in (("", MESH_LIST), ("", MESH_LIST.replace(".inl", "World3.inl")), ("world4", MESH_LIST.replace(".inl", "World4.inl")), ("lands", MESH_LIST.replace(".inl", "World5.inl")), ("animals", MESH_LIST.replace(".inl", "Foes.inl")), ("people", MESH_LIST.replace(".inl", "Heroes.inl"))):
        with open(path, encoding="utf-8") as handle:
            lines = handle.readlines()
        for line in lines:
            hit = row.match(line)
            if hit:
                g = hit.groups()
                rows.append(dict(name=g[0], size=(float(g[1]), float(g[2]), float(g[3])), pivot=g[4],
                                 mat=g[6], collision=g[7], owner=owner))
    return need(rows, "no rows in " + MESH_LIST)


EXPORT4 = os.path.join(PROJECT, "Art", "Export4")             # what make_kit4.py writes: the regions of round four


def source_of(name):
    """The FBX file of a mesh, in whichever package it was made."""
    newer = os.path.join(EXPORT4, name + ".fbx")
    return newer if os.path.isfile(newer) else os.path.join(EXPORT, name + ".fbx")


def read_floors():
    """Facts of the detailed floors of round four and of the two regions of round five, whose meshes other tools import.
    Only the seamless ground asks for them here: it needs an instance for each surface a floor tile may have."""
    facts = {}
    for path in (os.path.join(EXPORT4, "Hd", "manifest_hd.json"), os.path.join(PROJECT, "Art", "Export5", "Lands", "manifest_lands.json")):
        if os.path.isfile(path):
            with open(path, encoding="utf-8") as handle:
                facts.update({n: e for n, e in json.load(handle).items() if isinstance(e, dict) and "slots" in e})
    # The town and the Sleeper came without a manifest: the skins of their tiles tell which surfaces those have.
    folder = os.path.join(PROJECT, "Content", "Materials", "Hd")
    for file in sorted(os.listdir(folder)) if os.path.isdir(folder) else []:
        hit = re.match(r"MI_([A-Za-z]+)_F_(Town|Maw)(Floor\w*)\.uasset$", file)
        if hit:
            facts.setdefault("SM_%s_%s" % (hit[2], hit[3]), dict(slots=[]))["slots"].append(hit[1])
    facts["SM_Maw_FloorGrates"] = dict(slots=["Brass", "Slate", "Teal"])           # the grates of the halls lie there as well
    return facts


def read_manifest():
    """Facts of all packages. In each entry "from" says which file it came from."""
    facts = {}
    for folder, file in ((EXPORT, "manifest.json"), (EXPORT, "manifest_animals.json"), (EXPORT, "manifest_people.json"), (EXPORT4, "manifest_world4.json")):     # the later ones win
        path = os.path.join(folder, file)
        if os.path.isfile(path):
            with open(path, encoding="utf-8") as handle:
                for name, entry in json.load(handle).items():
                    if isinstance(entry, dict) and "slots" in entry:
                        facts[name] = dict(entry, **{"from": file})
    return need(facts, "no manifest.json: run make_kit.py")


# Scenery that stands still gets the world-space materials. Everything not named here moves, or is carried or thrown.
MOVES = ("SM_SeaChestLid", "SM_SpecimenLid", "SM_ArenaGate", "SM_VaultDoor", "SM_Moor_Bell", "SM_Moor_Boat", "SM_Moor_LampString", "SM_HazardInkHand",
         "SM_HazardIcicle", "SM_HazardTram", "SM_HazardLeakJet", "SM_Carousel",
         "SM_HazardBoomArm", "SM_HazardTapRoot", "SM_SaltMillSails", "SM_RootDoorHalf", "SM_Salt_WindVaneHead")
STILL_GROUPS = ("SM_Halls_", "SM_Kelp_", "SM_Boiler_", "SM_Reef_", "SM_Star_", "SM_Ink_", "SM_Frost_", "SM_Town_", "SM_Maw_", "SM_Salt_", "SM_Root_", "SM_Moor_", "SM_Hazard")
STILL = ("SM_LanternStand", "SM_GrowthCluster", "SM_GrowthTall", "SM_SiltMound", "SM_BookPile", "SM_BrokenDial", "SM_Telescope",
         "SM_SpecimenCrate", "SM_ArrivalPlate", "SM_DescentHatch", "SM_SeaChest", "SM_SealedCabinet", "SM_UnwoundClock", "SM_VigilLamp",
         "SM_TinkersBench", "SM_MurkyFont", "SM_Pillar", "SM_CornerPost", "SM_CornerLow", "SM_BeastNest", "SM_Shrine", "SM_TraderBarge",
         "SM_Lever", "SM_OilBarrel", "SM_ChoirBell", "SM_TallMirror", "SM_ChartMark", "SM_WhaleRib", "SM_WhaleSkull", "SM_Stage", "SM_StageCurtain",
         "SM_SeatRow", "SM_Fountain", "SM_FrozenFountain", "SM_BookTower", "SM_InkVat", "SM_PressEngine", "SM_PumpEngine", "SM_IceBlock", "SM_Icicles",
         "SM_GlobeStand", "SM_AnchorFallen", "SM_DivingSuit", "SM_OrganPipes", "SM_Gears",
         "SM_ClockTower", "SM_PostTube", "SM_Bandstand", "SM_SleeperHeart", "SM_NerveHarp", "SM_SwallowedFerry", "SM_DreamPool")
GROUND = ("SM_Moor_Raft", "SM_Moor_RaftWorn")                 # walked on, but not named as floors
FROZEN = ("SM_Frost_", "SM_FrozenFountain", "SM_PumpEngine", "SM_IceBlock")      # their steel, brass and stone carry frost
SEE_THROUGH = ("Glow", "Veil", "Water")


def way_of(name):
    """Ending of the material names a mesh uses: "_F" floors, "_W" other scenery, "" everything that moves."""
    if name.startswith("SM_Floor") or name in GROUND or re.match(r"SM_[A-Z][a-z]+_Floor", name):
        return "_F"
    if name in MOVES:
        return ""
    if name in STILL or name.startswith("SM_Wall") or name.startswith(STILL_GROUPS):
        return "_W"
    return ""


def skin_name(mesh, slot):
    if slot == "Water":
        return "MI_Water_Night" if mesh == "SM_Moor_Water" else "MI_Water"
    ending = way_of(mesh)
    if ending and slot in surfaces.RIMED and mesh.startswith(FROZEN):
        ending += "_Rime"
    return "MI_" + slot + (ending if len(surfaces.expected(slot)) > 1 else "")


def wants_nanite(name, facts):
    """Solid scenery with enough triangles. See-through slots cannot be part of a Nanite mesh."""
    if any(slot in SEE_THROUGH for slot in facts["slots"]):
        return False
    return way_of(name) != "" and facts["tris"] > 600


def icon_files():
    return sorted(f[:-4] for f in os.listdir(EXPORT) if f.startswith("T_") and f.lower().endswith(".png"))


def slot_names(mesh):
    return [str(s.get_editor_property("material_slot_name")) for s in mesh.get_editor_property("static_materials")]


def hull_count(mesh):
    tools = mesh_tools()
    return tools.get_simple_collision_count(mesh) + tools.get_convex_collision_count(mesh)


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


# ---------------------------------------------------------------- Textures and materials

def import_textures(only, ledger):
    problems = []
    names = sorted(f[:-4] for f in os.listdir(surfaces.TEXTURE_FILES) if f.startswith("T_") and f.endswith(".png"))
    done = 0
    for name in names:
        source, path = surfaces.picture_file(name), TEXTURES + "/" + name       # the 2048 file where there is one
        mark = digest(source, SETTINGS)
        if (only and name not in only) or ledger.fresh(path, mark):
            continue
        try:
            made = import_file(source, TEXTURES, name, unreal.Texture2D, texture=True)
            kind = name[-1]
            made.set_editor_property("SRGB", kind == "C")
            made.set_editor_property("CompressionSettings", pick(unreal.TextureCompressionSettings, "TC_Normalmap" if kind == "N" else "TC_BC7"))
            made.set_editor_property("LODGroup", pick(unreal.TextureGroup, "TEXTUREGROUP_WorldNormalMap" if kind == "N" else "TEXTUREGROUP_World"))
            large = surfaces.TEXTURE_FILES_2K in source
            row = surfaces.texture_facts().get(name[2:-2])          # none for the patterns that shaders share
            # High needs 2.56 dots for a centimetre, and four fifths of that is enough. Finer levels are loaded at quality 2 only.
            spare = int(math.log2(max(1.0, (2048 if large else 1024) / row["size"] / (2.56 * 0.8)))) if row else 0
            made.set_editor_property("NumCinematicMipLevels", max(int(large), spare))
            save(made)
            ledger.note(path, mark)
            done += 1
        except Exception as error:
            problems.append("%s: %s" % (name, error))
            unreal.log_warning("GLOAM problem: " + problems[-1])
    say("textures: %d of %d made again" % (done, len(names)))
    return problems


def material_names():
    return [n for slot in MATS for n in surfaces.expected(slot)]


def build_materials(only, ledger):
    problems = []
    # Numbers of the instances live in the same file as the graph, so the masters are told apart by the text between two marks.
    with open(os.path.join(PROJECT, "Tools", "ue_surfaces.py"), encoding="utf-8") as handle:
        text = handle.read()
    code = digest(text[text.index("# ---------------------------------------------------------------- Graph"):text.index("def expected(slot)")],
                  surfaces.DEFAULTS)
    paths = [MATERIALS + "/" + m for m in (LIT, GLOW, VEIL, WATER)]
    if all(ledger.fresh(p, code) for p in paths):
        masters = {p.split("/")[-1]: need(assets().load_asset(p), "cannot load " + p) for p in paths}
        say("masters unchanged")
    else:
        masters = surfaces.build_masters()
        for path in paths:
            ledger.note(path, code)
        ledger.write()
    done = 0
    for name in material_names():
        path = MATERIALS + "/" + name
        mark = digest(code, surfaces.numbers_for(name))
        if (only and name not in only) or ledger.fresh(path, mark):
            continue
        try:
            surfaces.build_instance(name, masters)
            ledger.note(path, mark)
            done += 1
        except Exception as error:
            problems.append("%s: %s" % (name, error))
            unreal.log_warning("GLOAM problem: " + problems[-1])
    say("material instances: %d made again" % done)
    return problems


# ---------------------------------------------------------------- Files

def pipeline(solid, texture, nanite=False, page=False):
    """Interchange settings. Property names are the C++ ones, which Python also accepts.
    page: a picture for a page, which may have any size (the talking portraits are 300 x 400). In the world a wrong size is a mistake."""
    pipe = unreal.InterchangeGenericAssetsPipeline()
    pipe.set_editor_property("bUseSourceNameForAsset", True)
    pipe.set_editor_property("bSceneNameSubFolder", False)
    pipe.set_editor_property("bAssetTypeSubFolders", False)
    look = pipe.get_editor_property("MaterialPipeline")
    look.set_editor_property("bImportMaterials", False)
    images = look.get_editor_property("TexturePipeline")
    images.set_editor_property("bImportTextures", texture)
    images.set_editor_property("bDetectNormalMapTexture", False)
    images.set_editor_property("bAllowNonPowerOfTwo", page)
    shared = pipe.get_editor_property("CommonMeshesProperties")
    shared.set_editor_property("bRecomputeNormals", False)       # ours carry the hard and soft edges
    shared.set_editor_property("bRecomputeTangents", True)
    shape = pipe.get_editor_property("MeshPipeline")
    shape.set_editor_property("bBuildNanite", nanite)
    shape.set_editor_property("bCollision", solid)               # when on, a file without UCX would get a made-up hull
    shape.set_editor_property("bImportCollisionAccordingToMeshName", True)
    shape.set_editor_property("bOneConvexHullPerUCX", True)
    shape.set_editor_property("bGenerateLightmapUVs", False)
    return pipe


def import_file(source, folder, name, asset_class, solid=False, texture=False, nanite=False, page=False):
    need(os.path.isfile(source), "missing file " + source)
    stack = unreal.InterchangePipelineStackOverride()
    stack.add_pipeline(pipeline(solid, texture, nanite, page))
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", source)
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    task.set_editor_property("options", stack)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    made = [o for o in task.get_objects() if isinstance(o, asset_class)]
    need(len(made) == 1, "%s gave %d assets of the wanted kind" % (source, len(made)))
    want = "%s/%s.%s" % (folder, name, name)
    need(made[0].get_path_name() == want, "%s landed at %s" % (name, made[0].get_path_name()))
    return made[0]


def import_mesh(row, facts, skins):
    name, wanted = row["name"], facts["slots"]
    source = source_of(name)
    solid = facts["hulls"] > 0
    nanite = wants_nanite(name, facts)

    def fresh():
        return import_file(source, MESHES, name, unreal.StaticMesh, solid=solid, nanite=nanite)

    mesh = fresh()
    if slot_names(mesh) != wanted or hull_count(mesh) != facts["hulls"]:
        # An older version keeps its slot order and hulls, so start again from nothing.
        say("%s: starting over (slots %s, hulls %d)" % (name, slot_names(mesh), hull_count(mesh)))
        mesh = None
        need(assets().delete_asset(MESHES + "/" + name), "cannot delete old " + name)
        mesh = fresh()
    if facts["hulls"] == 0 and hull_count(mesh):
        mesh_tools().remove_collisions(mesh)
    have = slot_names(mesh)
    need(have and have[0] == wanted[0], "%s: slots are %s, wanted %s" % (name, have, wanted))
    if have != wanted:                                        # a list written a moment before or after its file
        say("%s: slots are %s, listed %s" % (name, have, wanted))
    need(hull_count(mesh) == facts["hulls"], "%s: %d hulls, wanted %d" % (name, hull_count(mesh), facts["hulls"]))
    rules = mesh_tools().get_nanite_settings(mesh)
    if rules.get_editor_property("bEnabled") != nanite:       # an import over an old mesh keeps the old choice
        rules.set_editor_property("bEnabled", nanite)
        mesh_tools().set_nanite_settings(mesh, rules, True)
    for index, slot in enumerate(have):
        mesh.set_material(index, skins(skin_name(name, slot)))
    save(mesh)


def import_meshes(only, ledger):
    manifest, problems, loaded = read_manifest(), [], {}

    def skins(name):
        if name not in loaded:
            loaded[name] = need(assets().load_asset("%s/%s" % (MATERIALS, name)), "no %s: run the materials step first" % name)
        return loaded[name]

    rows = [r for r in read_mesh_list() if not only or r["name"] in only]
    done, waiting = 0, []
    for index, row in enumerate(rows):
        name, path = row["name"], MESHES + "/" + row["name"]
        facts, source = manifest.get(name), source_of(name)
        if row["owner"] and (facts is None or not os.path.isfile(source)):
            waiting.append(name)
            continue
        try:
            need(facts is not None, "not in manifest.json: run make_kit.py")
            # The kit gives each mesh a number for its content, because an FBX file differs every time it is written.
            mark = digest(facts.get("mark") or source, facts["slots"], facts["hulls"], [skin_name(name, s) for s in facts["slots"]],
                          wants_nanite(name, facts), SETTINGS)
            if ledger.fresh(path, mark):
                continue
            import_mesh(row, facts, skins)
            ledger.note(path, mark)
            done += 1
            say("mesh %d/%d %s" % (index + 1, len(rows), name))
        except Exception as error:
            problems.append("%s: %s" % (name, error))
            unreal.log_warning("GLOAM problem: " + problems[-1])
        if done % 20 == 19:
            unreal.SystemLibrary.collect_garbage()
            ledger.write()
    say("meshes: %d of %d made again" % (done, len(rows)))
    if waiting:
        say("not there yet, from other packages: " + ", ".join(waiting))
    return problems


def import_icons(only, ledger):
    problems, names = [], [n for n in icon_files() if not only or n in only]
    done = 0
    for name in names:
        source, path = os.path.join(EXPORT, name + ".png"), ICONS + "/" + name
        mark = digest(source, SETTINGS)
        if ledger.fresh(path, mark):
            continue
        try:
            icon = import_file(source, ICONS, name, unreal.Texture2D, texture=True, page=True)
            icon.set_editor_property("CompressionSettings", pick(unreal.TextureCompressionSettings, "TC_EditorIcon"))
            icon.set_editor_property("MipGenSettings", pick(unreal.TextureMipGenSettings, "TMGS_NoMipmaps"))
            icon.set_editor_property("LODGroup", pick(unreal.TextureGroup, "TEXTUREGROUP_UI"))
            icon.set_editor_property("SRGB", True)
            icon.set_editor_property("NeverStream", True)
            save(icon)
            ledger.note(path, mark)
            done += 1
        except Exception as error:
            problems.append("%s: %s" % (name, error))
            unreal.log_warning("GLOAM problem: " + problems[-1])
    say("icons: %d of %d made again" % (done, len(names)))
    return problems


def build_map():
    """An empty level: the game spawns everything. new_level writes the file at once."""
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if assets().does_asset_exist(MAP):
        need(levels.load_level(MAP), "L_Delve exists but does not load: delete Content/Maps/L_Delve.umap and run again")
        say("map is already there")
        return
    need(levels.new_level(MAP), "cannot create " + MAP)
    say("map made")


def main():
    unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    steps = [s.strip() for s in option("GLOAM_STEPS").split(",") if s.strip()]
    only = {s.strip() for s in option("GLOAM_ONLY").split(",") if s.strip()}
    known = ("textures", "materials", "ground", "meshes", "icons", "map")
    need(all(s in known for s in steps), "GLOAM_STEPS may hold " + ", ".join(known))
    steps = steps or known
    ledger, problems = Ledger(), []
    try:
        if "textures" in steps:
            problems += import_textures(only, ledger)
        if "materials" in steps:
            problems += build_materials(only, ledger)
        if "ground" in steps:                                 # the seamless ground, a trial of round four
            import ue_ground
            problems += ue_ground.build(only, ledger, dict(read_floors(), **read_manifest()), digest)
        if "meshes" in steps:
            problems += import_meshes(only, ledger)
        if "icons" in steps:
            problems += import_icons(only, ledger)
    finally:
        ledger.write()
    if "map" in steps:
        build_map()
    if problems:
        raise RuntimeError("GLOAM IMPORT: %d problems\n  %s" % (len(problems), "\n  ".join(problems)))
    say("IMPORT OK: " + ", ".join(steps))


if __name__ != "ue_import":
    main()
