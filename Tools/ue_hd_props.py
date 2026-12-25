"""Brings the detailed chests, weapons and things of rooms into Unreal: Art/Export4/HdProps to /Game/Meshes and /Game/Materials.

Run it through the gate after ue_import.py has made the textures and materials (PowerShell):
  & <project>\\Tools\\unreal_gate.ps1 -Script <project>\\Tools\\ue_hd_props.py -Log C:\\path\\hdprops.log -More "-AllowCommandletRendering"
Optional, as in ue_import.py: GLOAM_ONLY (mesh names, comma separated).

Pieces are made by Tools/blender/kit_hd_props.py. Besides the ordinary slots they have these, whose instances are made here:
  Trim_<Grade>    metal of a rarity: the brass skin with other numbers     MI_Trim_<Grade>, and _W for what stands still and fades
  Heart_<Grade>   light of a rarity: the amber skin in its colour          MI_Heart_<Grade>, and _W
  Pane            clear glass before something: the veil master            MI_Pane
Safe to run again: Art/Export4/HdProps/imported.json remembers what each asset was made from.
"""
import ast
import json
import os
import re
import sys

import unreal

sys.dont_write_bytecode = True
PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
sys.path.insert(0, os.path.join(PROJECT, "Tools"))
import ue_import as kit  # noqa: E402    (runs nothing when imported)
import ue_surfaces as surfaces  # noqa: E402
from ue_surfaces import assets, need, save, say  # noqa: E402

FILES = os.path.join(PROJECT, "Art", "Export4", "HdProps")
MAKER = os.path.join(PROJECT, "Tools", "blender", "kit_hd_props.py")
RECIPE = 1                                                     # raise it when the settings below change
FALLBACK_TRIS = 3000                                           # what ray tracing and Lumen see of a Nanite piece
MANY = ("SM_SpecimenLid",)                                     # moves, but forty of them stand on a floor
# How green or dark the hollows of each metal are: (colour, amount).
HOLLOWS = {"Plain": ((0.16, 0.075, 0.035), 0.75), "Etched": ((0.060, 0.260, 0.185), 0.85), "Gilded": ((0.120, 0.060, 0.018), 0.45), "Moonlit": ((0.075, 0.060, 0.140), 0.50),
           "Storied": ((0.050, 0.022, 0.012), 0.70), "Matched": ((0.020, 0.050, 0.095), 0.60), "Abyssal": ((0.012, 0.004, 0.006), 0.65)}


def tables():
    """TRIMS, HEARTS and PANE of kit_hd_props.py, which cannot be imported here because it needs Blender."""
    with open(MAKER, encoding="utf-8") as handle:
        tree = ast.parse(handle.read())
    found = {}
    for node in tree.body:
        if isinstance(node, ast.Assign) and getattr(node.targets[0], "id", "") in ("TRIMS", "HEARTS", "PANE"):
            found[node.targets[0].id] = ast.literal_eval(node.value)
    need(len(found) == 3, "TRIMS, HEARTS or PANE is not in " + MAKER)
    return found


class Borrowed:
    """Lets ue_surfaces.build_instance make one instance with numbers from here and the pictures of another slot."""

    def __init__(self, numbers, slot):
        self.numbers, self.slot = numbers, slot

    def __enter__(self):
        self.old = surfaces.numbers_for, surfaces.picture
        load, slot = surfaces.picture, self.slot
        surfaces.numbers_for = lambda _: self.numbers
        surfaces.picture = lambda name: load("T_%s_%s" % (slot, name.split("_")[-1]))

    def __exit__(self, *_):
        surfaces.numbers_for, surfaces.picture = self.old


def skins():
    """name of an instance -> (slot it borrows from, its numbers)."""
    data, out = tables(), {}
    for way in ("", "_W"):
        for grade, (tint, rough, metal, worn) in data["TRIMS"].items():
            master, vectors, scalars, switches = surfaces.numbers_for("MI_Brass" + way)
            vectors, scalars = dict(vectors), dict(scalars)
            vectors.update(Tint=(*tint, 1.0), Wear=(*worn, 0.8), Cover=(*HOLLOWS[grade][0], HOLLOWS[grade][1]))
            scalars.update(Rough=rough, Metal=metal, WearRough=max(0.14, rough - 0.16), WearMetal=1.0)
            out["MI_Trim_%s%s" % (grade, way)] = ("Brass", (master, vectors, scalars, switches))
        for grade, (tint, glow) in data["HEARTS"].items():
            master, vectors, scalars, switches = surfaces.numbers_for("MI_Amber" + way)
            vectors, scalars = dict(vectors), dict(scalars)
            vectors.update(Tint=(*tint, 1.0), Inside=(*tint, vectors["Inside"][3]))
            scalars.update(Glow=glow)
            out["MI_Heart_%s%s" % (grade, way)] = ("Amber", (master, vectors, scalars, switches))
    tint, alpha, glow = data["PANE"]
    out["MI_Pane"] = ("Veil", (surfaces.VEIL, {"Tint": (*tint, alpha)}, {"Glow": glow, "Flash": 0.0}, {}))
    return out


def build_skins(ledger):
    masters = {name: need(assets().load_asset(surfaces.MATERIALS + "/" + name), "no %s: run ue_import.py first" % name) for name in (surfaces.LIT, surfaces.VEIL)}
    for name, (slot, numbers) in skins().items():
        path = surfaces.MATERIALS + "/" + name
        mark = kit.digest(slot, numbers, RECIPE)
        if ledger.fresh(path, mark):
            continue
        with Borrowed(numbers, slot):
            surfaces.build_instance(name, masters)
        ledger.note(path, mark)


def skin_for(old, slot):
    if slot == "Pane":
        return "MI_Pane"
    if slot.startswith(("Trim_", "Heart_")):
        return "MI_" + slot + ("_W" if kit.way_of(old) else "")
    return kit.skin_name(old, slot)


def import_piece(name, facts, ledger):
    source, path, old = os.path.join(FILES, name + ".fbx"), kit.MESHES + "/" + name, facts["old"]
    names = {slot: skin_for(old, slot) for slot in facts["slots"]}
    see_through = any(slot in kit.SEE_THROUGH or slot == "Pane" for slot in facts["slots"])
    nanite = (bool(kit.way_of(old)) or old in MANY) and not see_through          # what moves is drawn the old way, like in ue_import.py
    mark = kit.digest(source, facts["slots"], sorted(names.items()), nanite, RECIPE)
    if ledger.fresh(path, mark):
        return False
    solid = facts["hulls"] > 0

    def fresh():
        return kit.import_file(source, kit.MESHES, name, unreal.StaticMesh, solid=solid, nanite=nanite)
    mesh = fresh()
    if sorted(kit.slot_names(mesh)) != sorted(facts["slots"]) or kit.hull_count(mesh) != facts["hulls"]:
        mesh = None                                            # an older version keeps its slots and hulls, so start from nothing
        need(assets().delete_asset(path), "cannot delete old " + name)
        mesh = fresh()
    if not solid and kit.hull_count(mesh):
        kit.mesh_tools().remove_collisions(mesh)
    rules = kit.mesh_tools().get_nanite_settings(mesh)
    if nanite or rules.get_editor_property("bEnabled"):
        rules.set_editor_property("bEnabled", nanite)
        if nanite:
            rules.set_editor_property("FallbackTarget", unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
            rules.set_editor_property("FallbackPercentTriangles", min(1.0, max(0.004, FALLBACK_TRIS / max(1, facts["tris"]))))
        kit.mesh_tools().set_nanite_settings(mesh, rules, True)
    have = kit.slot_names(mesh)
    need(have and set(have) <= set(facts["slots"]), "%s: slots are %s, wanted %s" % (name, have, facts["slots"]))
    if len(have) < len(facts["slots"]):                        # a slot whose last triangle went when the piece was made light: Unreal leaves it out
        say("%s has no triangle left in %s" % (name, ", ".join(s for s in facts["slots"] if s not in have)))
    for index, slot in enumerate(have):
        mesh.set_material(index, need(assets().load_asset(surfaces.MATERIALS + "/" + names[slot]), "%s: no %s, run ue_import.py first" % (name, names[slot])))
    box = mesh.get_bounding_box()                              # Blender's y points the other way
    for axis, low, high in (("x", facts["low"][0], facts["high"][0]), ("y", -facts["high"][1], -facts["low"][1]), ("z", facts["low"][2], facts["high"][2])):
        need(abs(getattr(box.min, axis) - low) < 0.6 and abs(getattr(box.max, axis) - high) < 0.6,
             "%s: %s from %.1f to %.1f, wanted %.1f to %.1f" % (name, axis, getattr(box.min, axis), getattr(box.max, axis), low, high))
    save(mesh)
    ledger.note(path, mark)
    return True


def main():
    kit.LEDGER = os.path.join(FILES, "imported.json")
    only = {s.strip() for s in kit.option("GLOAM_ONLY").split(",") if s.strip()}
    with open(os.path.join(FILES, "manifest.json"), encoding="utf-8") as handle:
        manifest = json.load(handle)
    ledger, problems, done = kit.Ledger(), [], 0
    try:
        build_skins(ledger)
        for name, facts in manifest.items():
            if (only and name not in only) or not re.search(r"_(HD|LT)$", name):
                continue
            try:
                if import_piece(name, facts, ledger):
                    done += 1
                    say("detailed piece " + name)
                    if done % 8 == 0:
                        unreal.SystemLibrary.collect_garbage()
                        ledger.write()
            except Exception as error:
                problems.append("%s: %s" % (name, error))
                unreal.log_warning("GLOAM problem: " + problems[-1])
    finally:
        ledger.write()
    if problems:
        raise RuntimeError("GLOAM HD props: %d problems\n  %s" % (len(problems), "\n  ".join(problems)))
    say("HD PROPS OK: %d pieces made again" % done)


if __name__ != "ue_hd_props":                                   # ue_art4b.py borrows from here
    main()
