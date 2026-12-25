"""Brings all art of Art/Export5 into Unreal: town, Sleeper, foes, bosses, friends, harbour, two more lands, weapons, armour and icons.

Run it through the gate, after ue_import.py has made the textures and materials, and part by part (PowerShell):
  $env:GLOAM_ONLY = "TownFoes,MawFoes"
  & <project>\\Tools\\unreal_gate.ps1 -Script <project>\\Tools\\ue_art4b.py -Log C:\\path\\art4b.log -Limit 3600 -More "-AllowCommandletRendering"

Optional, as environment variables or as lines in Saved/import.txt:
  GLOAM_ONLY   names of parts (see PARTS), of meshes, bodies or icons, comma separated. "Armour:2/4" is the second quarter of a part.
               Without it everything is done that is new or changed.
  GLOAM_GB     gigabytes this Unreal may take before it stops by itself (default 10). It also stops when the PC has less than 4 left.
  GLOAM_FORCE  1 = also do what has not changed
The last line of ours in the log is one of these:
  GLOAM ART4B OK        everything of all parts is there
  GLOAM ART4B PART OK   what was asked for is there, and which parts are still to come
  GLOAM ART4B PAUSED    memory was running out: start the same command again, it goes on where it stopped
  a RuntimeError with the list of problems

What becomes of what
  <name>_HD, _HD2, _HD3   rich, with Nanite, unless a slot is see-through, which Nanite cannot draw, or the piece is in NO_NANITE.
  the others              light. Where the manifest names two pictures they carry the ordinary materials on the master M_GloamLitPainted of
                          ue_hd.py: normal and paint come from pictures on the second UV set. The rest have it in their vertices.
                          Nanite where the manifest does not forbid it and the piece is scenery that stands still, as in ue_import.py.
  SK_*                    bodies on the shared skeleton, made by the steps of ue_bodies.py, in /Game/Bodies
  T_Icon_*                as the other icons, in /Game/Icons
Materials come from the name of the slot. Besides those of ue_import.py and ue_hd_props.py these are made here:
  slots of their own      MI_Pearl, MI_Lining, MI_Hide, MI_Ribbon ...: numbers in "_materials" of a manifest, pictures of the slot named there
  second skins            MI_Shell_W_Salt, MI_Wood_W_Root ...: SKINS in Tools/blender/art4b_lands.py, chosen by "skins" of the manifest
A slot nobody knows gets the plain slate and a note. Safe to run again: Art/Export5/imported.json remembers what each asset was made from.
"""
import ast
import ctypes
import json
import os
import re
import sys

import unreal

sys.dont_write_bytecode = True
PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
sys.path.insert(0, os.path.join(PROJECT, "Tools"))
import ue_bodies as bodies  # noqa: E402    (none of these runs anything when imported)
import ue_hd as hd  # noqa: E402
import ue_hd_props as props  # noqa: E402
import ue_import as kit  # noqa: E402
import ue_surfaces as surfaces  # noqa: E402
from ue_surfaces import LIT, assets, need, pick, save, say  # noqa: E402

ART = os.path.join(PROJECT, "Art", "Export5")
LANDS = os.path.join(PROJECT, "Tools", "blender", "art4b_lands.py")
RECIPE = 1                                                     # raise it when the settings below change
FALLBACK_TRIS = 3000                                           # what ray tracing and Lumen see of a Nanite piece
SEE_THROUGH = (*kit.SEE_THROUGH, "Pane")
UNKNOWN = "Slate"

# part: (manifest, whether low and high in it are Blender's, whose y points the other way)
PARTS = {
    "TownFoes": ("manifest_town_foes.json", False),
    "MawFoes": ("manifest_maw_foes.json", False),
    "Bosses": ("manifest_bosses.json", True),
    "Companions": ("manifest_companions.json", True),
    "Strangers": ("manifest_strangers.json", True),
    "Harbour": ("manifest_harbour.json", False),
    "TownHd": ("manifest_town_hd.json", None),                 # None: it only has sizes
    "MawHd": ("manifest_maw_hd.json", None),
    "Lands": ("manifest_lands.json", True),
    "Side": ("manifest_side.json", True),
    "Weapons": ("manifest_weapons.json", True),
    "Arms6": ("manifest_arms6.json", True),
    "Armour": ("manifest_armour.json", True),
    "Icons": ("manifest_icons.json", None),
    "HomeThings": ("manifest_home_things.json", False),
}
# Scenery that stands still gets the world-space materials that can fade out. All other pieces are carried, thrown or move.
STILL = ("SM_Town_", "SM_Maw_", "SM_Salt_", "SM_Root_", "SM_Hazard", "SM_Harbour_", "SM_MayorArena_", "SM_DreamArena_", "SM_Home_", "SM_ShipRibs",
         "SM_SaltMill", "SM_SaltPans", "SM_DigRig", "SM_RootDoor", "SM_RootStair", "SM_WellMouth", "SM_SapPress", "SM_Side_Well", "SM_Side_Hole",
         "SM_Cabin_", "SM_Camp_", "SM_Track_", "SM_Story_", "SM_Ring_", "SM_Practice_Sign", "SM_Practice_Desk")
# In the world's space the pattern would swim over these while they turn, slide or bob.
MOVES = ("SM_Maw_BaleenGateComb", "SM_SaltMillSails", "SM_Salt_WindVaneHead", "SM_HazardBoomArm", "SM_HazardTapRoot", "SM_RootDoorHalf",
         "SM_Harbour_Kennel1_Gate", "SM_Harbour_Dock1_Boat", "SM_Harbour_Dock2_Arm", "SM_Harbour_Dock3_Lens", "SM_Harbour_Life_",
         "SM_Harbour_Token_", "SM_MayorArena_WindPostCap")
GROUND = ("SM_HazardCrust",)                                   # lies in the place of a floor tile, though it is not named as one
NO_NANITE = ("SM_Maw_BaleenGateComb",)                         # its maker asks for it


# ---------------------------------------------------------------- What was made before, and memory

class Book(kit.Ledger):
    """A ledger of ue_import.py that keeps to its own file, so that several can be open."""

    def __init__(self, path):
        self.path = path
        with Lent(kit, LEDGER=path):
            super().__init__()

    def write(self):
        os.makedirs(os.path.dirname(self.path), exist_ok=True)
        with Lent(kit, LEDGER=self.path):
            super().write()


class Lent:
    """Gives a module other values for a moment."""

    def __init__(self, module, **values):
        self.module, self.values = module, values

    def __enter__(self):
        self.old = {k: getattr(self.module, k) for k in self.values}
        for k, v in self.values.items():
            setattr(self.module, k, v)

    def __exit__(self, *_):
        for k, v in self.old.items():
            setattr(self.module, k, v)


class Paused(Exception):
    pass


class Own(ctypes.Structure):
    _fields_ = [("size", ctypes.c_ulong), ("faults", ctypes.c_ulong)] + [(n, ctypes.c_size_t) for n in (
        "peak_set", "set", "peak_paged", "paged", "peak_nonpaged", "nonpaged", "pagefile", "peak_pagefile", "private")]


class Whole(ctypes.Structure):
    _fields_ = [("size", ctypes.c_ulong), ("load", ctypes.c_ulong)] + [(n, ctypes.c_ulonglong) for n in (
        "phys", "phys_free", "commit", "commit_free", "virt", "virt_free", "ext")]


def memory():
    """Gigabytes that this Unreal has taken, and that the PC can still give."""
    own, whole = Own(), Whole()
    own.size, whole.size = ctypes.sizeof(own), ctypes.sizeof(whole)
    ask = ctypes.windll.kernel32.K32GetProcessMemoryInfo
    ask.argtypes = (ctypes.c_void_p, ctypes.c_void_p, ctypes.c_ulong)
    ctypes.windll.kernel32.GetCurrentProcess.restype = ctypes.c_void_p
    if not ask(ctypes.windll.kernel32.GetCurrentProcess(), ctypes.byref(own), own.size) or not ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(whole)):
        return 0.0, 999.0
    return own.private / 2 ** 30, whole.commit_free / 2 ** 30


def tidy(ledger):
    """After every few pieces: lets go of what is done, writes the ledger, and stops the run in good order when memory runs out."""
    unreal.SystemLibrary.collect_garbage()
    ledger.write()
    taken, left = memory()
    if taken > float(kit.option("GLOAM_GB") or 10) or left < 4:
        raise Paused("%.1f GB taken, %.1f GB left on the PC" % (taken, left))


# ---------------------------------------------------------------- Materials

def lands_skins():
    """SKINS of art4b_lands.py, which cannot be imported here because it needs Blender: region -> slot -> numbers."""
    with open(LANDS, encoding="utf-8") as handle:
        tree = ast.parse(handle.read())
    for node in tree.body:
        if isinstance(node, ast.Assign) and getattr(node.targets[0], "id", "") == "SKINS":
            found = eval(compile(ast.Expression(node.value), LANDS, "eval"), {"__builtins__": {}, "dict": dict})      # a table of plain numbers
            return {region.title(): slots for region, slots in found.items()}
    raise RuntimeError("no SKINS in " + LANDS)


def way_of(name):
    """As in ue_import.py: "_F" floors, "_W" other scenery, "" everything that moves."""
    if name.startswith(MOVES):
        return ""
    if name.startswith(GROUND) or re.match(r"SM_[A-Z][a-z]+_Floor", name):
        return "_F"
    return "_W" if name.startswith(STILL) else ""


def numbers_like(like, way, look):
    """The numbers of the ordinary instance of a slot, with another colour. look: tint, rough, metal, glow and rows as in surfaces.LOOKS."""
    tint, rough, metal, glow = surfaces.MATS[like]
    row = (tuple(look.get("tint", tint)), look.get("rough", rough), look.get("metal", metal), look.get("glow", glow))
    rows = {k: (tuple(v[0]), v[1]) if k in surfaces.VECTORS else v for k, v in look.items() if k in surfaces.DEFAULTS}
    with Lent(surfaces, MATS=dict(surfaces.MATS, **{like: row}), LOOKS=dict(surfaces.LOOKS, **{like: dict(surfaces.LOOKS.get(like, {}), **rows)}),
              FINER=dict(surfaces.FINER, **{like: dict(surfaces.FINER.get(like, {}), **rows)})):
        return surfaces.numbers_for("MI_" + like + way)


class Skins:
    """Hands out the material of a slot and makes it first where it is one of ours."""

    def __init__(self, own_slots, ledger):
        self.own, self.ledger, self.loaded, self.notes = own_slots, ledger, {}, set()
        self.regions, self.graded, self.masters, self.painted = lands_skins(), None, None, None

    def note(self, text):
        if text not in self.notes:
            self.notes.add(text)
            say("note: " + text)

    def row(self, mesh, slot, facts):
        """(name of the material, slot whose pictures it wears, its numbers, whether it is made here)"""
        way = way_of(facts.get("base", mesh))
        if slot == "Pane" or slot.startswith(("Trim_", "Heart_")):
            if self.graded is None:
                self.graded = props.skins()
            name = "MI_Pane" if slot == "Pane" else "MI_" + slot + ("_W" if way else "")
            if name in self.graded:
                return (name, *self.graded[name], False)
        look, like, ending = {}, slot, ""
        if slot in self.own:
            look, like = self.own[slot]
        elif slot not in surfaces.MATS:
            self.note("%s has a slot %s that nobody knows, it gets %s" % (mesh, slot, UNKNOWN))
            slot = like = UNKNOWN
        region = facts.get("skins", {}).get(slot)
        if region and slot in self.regions.get(region, {}):
            look, ending = self.regions[region][slot], "_" + region
        elif region:
            self.note("%s wants %s in the colours of %s, and there are none" % (mesh, slot, region))
        if surfaces.MASTER_OF.get(like, LIT) != LIT:
            way = ""
        name = "MI_" + slot + way + ending
        return name, like, numbers_like(like, way, look), bool(look)

    def load(self, name):
        if name not in self.loaded:
            path = surfaces.MATERIALS + "/" + name
            self.loaded[name] = need(assets().load_asset(path), "no %s: run ue_import.py first" % name)
        return self.loaded[name]

    def ready(self):
        """The graded skins and the painted master, both remembered in the ledgers of the scripts they belong to."""
        if self.masters is None:
            self.masters = {m: self.load(m) for m in (LIT, surfaces.GLOW, surfaces.VEIL, surfaces.WATER)}
            book = Book(os.path.join(props.FILES, "imported.json"))
            try:
                props.build_skins(book)
            finally:
                book.write()

    def paint_master(self):
        if self.painted is None:
            book = Book(os.path.join(hd.HD, "imported.json"))
            try:
                self.painted = hd.build_painted(book)
            finally:
                book.write()
        return self.painted

    def build(self, folder, name, like, numbers, masters, fades, pictures=()):
        """One instance by surfaces.build_instance, with numbers from here and the pictures of the slot it is like."""
        load = surfaces.picture
        with Lent(surfaces, MATERIALS=folder, numbers_for=lambda _: numbers, picture=lambda file: load("T_%s_%s" % (like, file.split("_")[-1]))):
            surfaces.build_instance(name, masters)
        inst = need(assets().load_asset(folder + "/" + name), "cannot load " + name)
        if numbers[0] == LIT and fades != ("_W" in name):       # build_instance goes by the letters _W, which also begin "_Wood" or "_Warden"
            rules = inst.get_editor_property("BasePropertyOverrides")
            rules.set_editor_property("bOverride_BlendMode", fades)
            rules.set_editor_property("BlendMode", pick(unreal.BlendMode, "BLEND_Masked" if fades else "BLEND_Opaque"))
            inst.set_editor_property("BasePropertyOverrides", rules)
        for key, picture in pictures:
            hd.MEL.set_material_instance_texture_parameter_value(inst, key, picture)
        hd.MEL.update_material_instance(inst)
        save(inst)
        return inst

    def plain(self, mesh, slot, facts):
        self.ready()
        name, like, numbers, ours = self.row(mesh, slot, facts)
        if ours and name not in self.loaded:
            path, mark = surfaces.MATERIALS + "/" + name, kit.digest(like, numbers, RECIPE)
            if not self.ledger.fresh(path, mark):
                self.build(surfaces.MATERIALS, name, like, numbers, self.masters, "_W" in name.replace("MI_" + slot, ""))
                self.ledger.note(path, mark)
        return self.load(name)

    def picture(self, part, name):
        source, path = os.path.join(ART, part, "Textures", name + ".png"), hd.PICTURES + "/" + name
        mark = kit.digest(source, RECIPE)
        if self.ledger.fresh(path, mark):
            return need(assets().load_asset(path), "cannot load " + path)
        made = kit.import_file(source, hd.PICTURES, name, unreal.Texture2D, texture=True)
        made.set_editor_property("SRGB", False)
        made.set_editor_property("CompressionSettings", pick(unreal.TextureCompressionSettings, "TC_BC7"))
        made.set_editor_property("LODGroup", pick(unreal.TextureGroup, "TEXTUREGROUP_World"))
        save(made)
        self.ledger.note(path, mark)
        return made

    def with_pictures(self, mesh, slot, facts, shape, paint):
        """The material of a slot once more, on the painted master and with the pictures of this mesh."""
        name, like, numbers, _ = self.row(mesh, slot, facts)
        if numbers[0] != LIT:
            return self.plain(mesh, slot, facts)
        self.ready()
        master, code = self.paint_master()
        way = way_of(facts.get("base", mesh))
        name = "MI_" + slot + (way + "_" if way else "_P") + mesh[3:].replace("_", "")
        path, mark = hd.SKINS + "/" + name, kit.digest(code, like, numbers, shape.get_path_name(), paint.get_path_name(), RECIPE)
        if self.ledger.fresh(path, mark):
            return need(assets().load_asset(path), "cannot load " + path)
        inst = self.build(hd.SKINS, name, like, numbers, {LIT: master}, way == "_W", (("ShapeMap", shape), ("PaintMap", paint)))
        self.ledger.note(path, mark)
        return inst


# ---------------------------------------------------------------- Meshes

def is_rich(name):
    return re.search(r"_HD\d?$", name) is not None


def wants_nanite(name, facts):
    base = facts.get("base", name)
    if base.startswith(NO_NANITE) or any(slot in SEE_THROUGH for slot in facts["slots"]):
        return False
    return is_rich(name) or (facts.get("nanite", True) and way_of(base) != "" and facts["tris"] > 600)


def check_size(name, facts, mesh, turned):
    """Too large means a wrong scale or axis. Smaller is mostly a note: light pieces are listed with the size of the rich one, and have lost
    thin twigs that stood out."""
    box = mesh.get_bounding_box()
    got = [(getattr(box.min, axis), getattr(box.max, axis)) for axis in "xyz"]
    if "low" in facts and turned is not None:
        low, high = list(facts["low"]), list(facts["high"])
        if turned:
            low[1], high[1] = -facts["high"][1], -facts["low"][1]
        over = max(max(a - g[0], g[1] - b) for g, a, b in zip(got, low, high))
        under = max(max(g[0] - a, b - g[1]) for g, a, b in zip(got, low, high))
    else:
        over = max(g[1] - g[0] - size for g, size in zip(got, facts["size"])) - facts.get("sill", 0)
        under = max(size - g[1] + g[0] for g, size in zip(got, facts["size"]))
    longest = max(facts["size"])
    need(over < max(4.0, 0.1 * longest) and under < max(4.0, 0.3 * longest), "%s: %.1f cm over and %.1f cm under the listed size, it is %s" % (
        name, over, under, [(round(a, 1), round(b, 1)) for a, b in got]))
    if max(over, under) > 3.0:
        say("note: %s is %.1f cm off its listed size" % (name, max(over, under)))


def import_mesh(part, name, facts, turned, skins, ledger):
    source, path = os.path.join(ART, part, name + ".fbx"), kit.MESHES + "/" + name
    need(os.path.isfile(source), "missing file " + source)
    if facts.get("pictures"):
        shape, paint = (skins.picture(part, p) for p in facts["pictures"])
        dress = {slot: skins.with_pictures(name, slot, facts, shape, paint) for slot in facts["slots"]}
    else:
        dress = {slot: skins.plain(name, slot, facts) for slot in facts["slots"]}
    nanite, solid = wants_nanite(name, facts), facts["hulls"] > 0
    mark = kit.digest(source, facts["slots"], sorted((k, v.get_path_name()) for k, v in dress.items()), facts["hulls"], nanite, RECIPE)
    if ledger.fresh(path, mark):
        return False
    before = assets().does_asset_exist(path)

    def fresh():
        return kit.import_file(source, kit.MESHES, name, unreal.StaticMesh, solid=solid, nanite=nanite)
    mesh = fresh()
    if before and (sorted(kit.slot_names(mesh)) != sorted(facts["slots"]) or kit.hull_count(mesh) != facts["hulls"]):
        mesh = None                                            # an older version keeps its slots and hulls, so start from nothing
        need(assets().delete_asset(path), "cannot delete old " + name)
        mesh = fresh()
    if not solid and kit.hull_count(mesh):
        kit.mesh_tools().remove_collisions(mesh)
    need(kit.hull_count(mesh) == facts["hulls"], "%s: %d hulls, wanted %d" % (name, kit.hull_count(mesh), facts["hulls"]))
    rules = kit.mesh_tools().get_nanite_settings(mesh)
    if nanite or rules.get_editor_property("bEnabled"):
        rules.set_editor_property("bEnabled", nanite)
        if nanite:                                             # left alone, the fallback would be the whole rich mesh
            rules.set_editor_property("FallbackTarget", unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
            rules.set_editor_property("FallbackPercentTriangles", min(1.0, max(0.004, FALLBACK_TRIS / max(1, facts["tris"]))))
        kit.mesh_tools().set_nanite_settings(mesh, rules, True)
    have = kit.slot_names(mesh)
    need(have and set(have) <= set(facts["slots"]), "%s: slots are %s, wanted %s" % (name, have, facts["slots"]))
    if len(have) < len(facts["slots"]):                        # its last triangle went when the piece was made light: Unreal leaves the slot out
        say("note: %s has no triangle left in %s" % (name, ", ".join(s for s in facts["slots"] if s not in have)))
    for index, slot in enumerate(have):
        mesh.set_material(index, dress[slot])
    check_size(name, facts, mesh, turned)
    save(mesh)
    ledger.note(path, mark)
    return True


def import_body(part, name, facts, skins, ledger):
    """Materials and mesh of one body, by the steps of ue_bodies.py."""
    folder, path = os.path.join(ART, part), bodies.BODIES + "/" + name
    numbers = dict(bodies.SLOTS)
    for slot in facts["slots"]:
        if slot not in numbers:
            skins.note("%s: ue_bodies.py has no numbers for %s, it gets those of Cloth" % (name, slot))
            numbers[slot] = numbers["Cloth"]
    files = [os.path.join(folder, file) for file in (name + ".fbx", "T_%s_C.png" % name[3:], "T_%s_N.png" % name[3:])]
    for file in files:
        need(os.path.isfile(file), "missing file " + file)
    mark = kit.digest(*files, facts["slots"], [numbers[s] for s in facts["slots"]], RECIPE)
    if ledger.fresh(path, mark):
        return False
    with Lent(bodies, ART=folder, SLOTS=numbers, SHARP=(*bodies.SHARP, name), bodies_wanted=lambda: [name]):
        bodies.step_materials()
        bodies.step_bodies()
    ledger.note(path, mark)
    return True


# ---------------------------------------------------------------- What there is to do

def read_parts():
    """part -> name -> facts, and the slots of their own that the manifests bring along: slot -> (its look, slot it is like)."""
    parts, own = {}, {}
    for part, (file, _) in PARTS.items():
        path = os.path.join(ART, part, file)
        if not os.path.isfile(path):
            say("note: no " + path)
            parts[part] = {}
            continue
        with open(path, encoding="utf-8") as handle:
            data = json.load(handle)
        parts[part] = {k: v for k, v in data.items() if not k.startswith("_")}
        for slot, row in data.get("_materials", {}).items():
            look = dict(row.get("look", {}), tint=row["tint"], rough=row.get("rough", row.get("roughness")), metal=row["metal"], glow=row["glow"])
            own[slot] = (look, row.get("like") or row["fallback"])
    return parts, own


def path_of(name):
    folder = kit.ICONS if name.startswith("T_") else bodies.BODIES if name.startswith("SK_") else kit.MESHES
    return folder + "/" + name


def chosen(parts, words):
    """part -> names, in the order of the manifests."""
    plain = {part.lower(): part for part in parts}
    out = {part: [] for part in parts}
    for word in words or parts:
        share = re.match(r"^(.*?)(?::(\d+)/(\d+))?$", word)
        part = plain.get(re.sub(r"[-_ ]", "", share.group(1)).lower())
        if part:
            names = sorted(parts[part])
            if share.group(2):
                which, of = int(share.group(2)), int(share.group(3))
                need(1 <= which <= of, "GLOAM_ONLY: %s is no share" % word)
                names = names[len(names) * (which - 1) // of:len(names) * which // of]
            out[part] += names
        else:
            homes = [p for p in parts if word in parts[p]]
            need(homes, "GLOAM_ONLY: %s is no part, mesh, body or icon. Parts are %s" % (word, ", ".join(parts)))
            out[homes[0]].append(word)
    return {part: list(dict.fromkeys(names)) for part, names in out.items() if names}


def main():
    parts, own = read_parts()
    todo = chosen(parts, [w.strip() for w in kit.option("GLOAM_ONLY").split(",") if w.strip()])
    ledger = Book(os.path.join(ART, "imported.json"))
    skins, problems, done, paused = Skins(own, ledger), [], 0, ""
    try:
        for part, names in todo.items():
            if part == "Icons":
                with Lent(kit, EXPORT=os.path.join(ART, part)):
                    problems += kit.import_icons(set(names), ledger)
                continue
            for name in names:
                try:
                    if name.startswith("SK_"):
                        made = import_body(part, name, parts[part][name], skins, ledger)
                    else:
                        made = import_mesh(part, name, parts[part][name], PARTS[part][1], skins, ledger)
                except Exception as error:
                    problems.append("%s: %s" % (name, error))
                    unreal.log_warning("GLOAM problem: " + problems[-1])
                    made = False
                if made:
                    done += 1
                    say("%s: %s" % (part, name))
                    if done % 6 == 0:
                        tidy(ledger)
            say("%s: looked at %d" % (part, len(names)))
    except Paused as why:
        paused = str(why)
    finally:
        ledger.write()
    if paused:
        say("ART4B PAUSED: %s. %d made in this run; start the same command again.%s" % (
            paused, done, " Problems so far:\n  " + "\n  ".join(problems) if problems else ""))
        return
    if problems:
        raise RuntimeError("GLOAM ART4B: %d problems\n  %s" % (len(problems), "\n  ".join(problems)))
    missing = {part: [n for n in names if path_of(n) not in ledger.data or not assets().does_asset_exist(path_of(n))] for part, names in parts.items()}
    late = {part: names for part, names in missing.items() if names or not parts[part]}
    if late:
        say("ART4B PART OK: %d made in this run. Still to come: %s" % (done, ", ".join("%s (%d of %d)" % (p, len(n), len(parts[p])) for p, n in late.items())))
    else:
        say("ART4B OK: %d assets, %d made in this run" % (sum(map(len, parts.values())), done))


if __name__ != "ue_art4b":
    main()
