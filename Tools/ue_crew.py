"""Brings the crew of Art/Export5/Crew into Unreal: six bodies, 24 heads and what hangs on them. Written without having been run: see README.md.

  $env:GLOAM_ONLY = ""            or names, comma separated: SK_Crew_Tall,SM_CrewHead_Weir
  & <project>\\Tools\\unreal_gate.ps1 -Script <project>\\Tools\\ue_crew.py -Log C:\\path\\crew.log -Limit 3600 -More "-AllowCommandletRendering"

  SK_Crew_*                     /Game/Bodies, through the steps of ue_bodies.py, sheets T_Crew_*_C and _N, see CAP
  SM_CrewHead_*, SM_CrewGear_*  /Game/Meshes, without collision and without Nanite (M_GloamBody is masked)
  MI_<name without SM_/SK_>_<slot>, T_<name ...>_C and _N   /Game/Bodies, all on M_GloamBody
The last line of ours is GLOAM CREW OK, or a RuntimeError with the list of problems. Safe to run again.
"""
import json
import os
import sys

import unreal

sys.dont_write_bytecode = True
PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
sys.path.insert(0, os.path.join(PROJECT, "Tools"))
import ue_art4b as art  # noqa: E402    (runs nothing when imported)
import ue_bodies as bodies  # noqa: E402
import ue_import as kit  # noqa: E402

FOLDER = os.path.join(PROJECT, "Art", "Export5", "Crew")
# Colours of the two neutral slots as long as nobody sets them from code: (coat, trim) as multipliers of the grey 0.46.
PLAIN = dict(Tall=((.17, .30, .57), (.91, .78, .52)), Broad=((.35, .43, .30), (.65, .50, .28)), Small=((.65, .61, .35), (.74, .15, .10)),
             Old=((.30, .52, .35), (.78, .54, .22)), Slim=((.65, .48, .26), (.22, .37, .43)), Round=((.74, .52, .30), (.26, .41, .33)))


# How the two bones stand at rest in Unreal: place (cm), then where X and Y of the bone point. Heads and gear were made for exactly this,
# read back from the finished bodies in Blender with y turned round. It is the same on all six.
REST = dict(head=((0.0, 0.66, 162.58), (0.0, 0.0, 1.0), (0.0, 1.0, 0.0)), spine_04=((0.0, 3.72, 121.93), (0.0, -0.1641, 0.9864), (0.0, 0.9864, 0.1641)))


CAP = dict(SK=1024, CrewHead=512, CrewGear=512)                # the folk of the harbour have 1024; 0 = as fine as the file


def materials(name, facts):
    """Sheets and instances; Coat and Trim are cloth, woven like the rest."""
    numbers = dict(bodies.SLOTS, Coat=bodies.SLOTS["Cloth"], Trim=bodies.SLOTS["Cloth"])
    lent = dict(ART=FOLDER, SLOTS=numbers, SHARP=(*bodies.SHARP, name), bodies_wanted=lambda: [name])
    with art.Lent(bodies, **lent):
        bodies.step_materials()
        if name.startswith("SK_"):
            bodies.step_bodies()
    for kind in "CN":                                          # graphics memory is short: the sheets lie on the disk twice as fine as they are used
        sheet = kit.assets().load_asset("%s/T_%s_%s" % (bodies.BODIES, name[3:], kind))
        sheet.set_editor_property("max_texture_size", CAP[name.split("_")[0] if name.startswith("SK_") else name.split("_")[1]])
        bodies.save(sheet)
    tile = kit.assets().load_asset("/Game/Textures/T_Cloth_N") if kit.assets().does_asset_exist("/Game/Textures/T_Cloth_N") else None
    for i, slot in enumerate(("Coat", "Trim")):
        if slot not in facts["slots"]:
            continue
        skin = kit.assets().load_asset("%s/MI_%s_%s" % (bodies.BODIES, name[3:], slot))
        c = PLAIN[name.rsplit("_", 1)[1]][i]
        bodies.MEL.set_material_instance_vector_parameter_value(skin, "Tint", unreal.LinearColor(*c, 1.0))
        if tile:
            bodies.MEL.set_material_instance_texture_parameter_value(skin, "Weave", tile)
            bodies.MEL.set_material_instance_scalar_parameter_value(skin, "WeaveStrength", numbers[slot][3])
        bodies.MEL.update_material_instance(skin)
        bodies.save(skin)


def side(name):
    """Do the bones that carry heads and gear stand as the maker assumed? If not, every head would lie sideways."""
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, 0))
    try:
        part = actor.skeletal_mesh_component
        part.set_skeletal_mesh_asset(kit.assets().load_asset("%s/%s" % (bodies.BODIES, name)))
        for bone, (at, x, y) in REST.items():
            t = part.get_socket_transform(bone, unreal.RelativeTransformSpace.RTS_COMPONENT)
            gap = (t.translation - unreal.Vector(*at)).length()
            bodies.need(gap < 0.3, "%s: %s stands %.2f cm away from where heads and gear expect it" % (name, bone, gap))
            for axis, want in ((unreal.Vector(1, 0, 0), x), (unreal.Vector(0, 1, 0), y)):
                have = t.transform_direction(axis)
                off = (have - unreal.Vector(*want)).length()
                bodies.need(off < 0.02, "%s: %s is turned, an axis points to %s and not to %s. See README.md, How the head is attached" % (name, bone, have, want))
    finally:
        actors.destroy_actor(actor)


def hung(name, facts):
    mesh = kit.import_file(os.path.join(FOLDER, name + ".fbx"), kit.MESHES, name, unreal.StaticMesh, solid=False, nanite=False)
    if kit.hull_count(mesh):
        kit.mesh_tools().remove_collisions(mesh)
    rules = kit.mesh_tools().get_nanite_settings(mesh)
    if rules.get_editor_property("bEnabled"):
        rules.set_editor_property("bEnabled", False)
        kit.mesh_tools().set_nanite_settings(mesh, rules, True)
    for index, slot in enumerate(kit.slot_names(mesh)):
        skin = kit.assets().load_asset("%s/MI_%s_%s" % (bodies.BODIES, name[3:], slot))
        bodies.need(skin, "%s has no material for %s" % (name, slot))
        mesh.set_material(index, skin)
    # The box must be where the maker left it, in the space of the bone; y points the other way in Unreal.
    box = mesh.get_bounding_box()
    low, high = facts["low"], facts["high"]
    want = (low[0], -high[1], low[2], high[0], -low[1], high[2])
    have = (box.min.x, box.min.y, box.min.z, box.max.x, box.max.y, box.max.z)
    bodies.need(max(abs(a - b) for a, b in zip(want, have)) < 0.6, "%s lies elsewhere: box %s, wanted %s" % (name, [round(v, 1) for v in have], want))
    bodies.save(mesh)


def main():
    with open(os.path.join(FOLDER, "manifest_crew.json"), encoding="utf-8") as handle:
        rows = {k: v for k, v in json.load(handle).items() if not k.startswith("_")}
    only = [w.strip() for w in kit.option("GLOAM_ONLY").split(",") if w.strip()]
    problems, done = [], 0
    for name, facts in rows.items():
        if only and name not in only:
            continue
        try:
            materials(name, facts)
            if name.startswith("SM_"):
                hung(name, facts)
            else:
                side(name)
            done += 1
            bodies.say("crew: " + name)
        except Exception as error:
            problems.append("%s: %s" % (name, error))
            unreal.log_warning("GLOAM problem: " + problems[-1])
        if done % 6 == 0:
            unreal.SystemLibrary.collect_garbage()
    if problems:
        raise RuntimeError("GLOAM CREW: %d problems\n  %s" % (len(problems), "\n  ".join(problems)))
    bodies.say("CREW OK: %d of %d" % (done, len(rows)))


main()
