"""Checks everything ue_import.py made against the mesh lists and the manifests in Art/Export. Changes and saves nothing.

Run it after ue_import.py, through the gate (PowerShell):
  & C:\\Games\\Gloamdelve\\Tools\\unreal_gate.ps1 -Script C:\\Games\\Gloamdelve\\Tools\\check_assets.py -Log C:\\path\\check.log -More "-AllowCommandletRendering"

Every problem is listed as one line starting with GLOAM; any problem raises at the end, so the run exits with an error.
"""
import os
import sys

import unreal

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools"))
import ue_import as kit  # noqa: E402

SIZE_SLACK_CM, SIZE_SLACK_PART = 2.0, 0.02
PROP_TRIS, BODY_TRIS = 15000, 60000                          # scenery and things; animals and people of the other packages

problems = []


def bad(text):
    problems.append(text)
    unreal.log_warning("GLOAM problem: " + text)


def load(path, asset_class):
    if not kit.assets().does_asset_exist(path):
        bad(path + " is missing")
        return None
    found = kit.assets().load_asset(path)
    if not isinstance(found, asset_class):
        bad(path + " does not load as " + asset_class.__name__)
        return None
    return found


def slack(size):
    return max(SIZE_SLACK_CM, SIZE_SLACK_PART * size)


def check_mesh(row, facts):
    name = row["name"]
    mesh = load("%s/%s" % (kit.MESHES, name), unreal.StaticMesh)
    if mesh is None:
        return
    box = mesh.get_bounding_box()
    # Walls have a sill that reaches below their pivot; the listed size is without it.
    lo, hi = (box.min.x, box.min.y, box.min.z + facts.get("sill", 0)), (box.max.x, box.max.y, box.max.z)
    if "Floor" in name and -0.5 < hi[2] < 5.5:                # pebbles and pipes may stand a little above the ground
        hi = (hi[0], hi[1], 0.0)
    for axis in range(3):
        want, got = row["size"][axis], hi[axis] - lo[axis]
        if abs(got - want) > slack(want):
            bad("%s: size %s is %.1f, listed %.1f" % (name, "XYZ"[axis], got, want))

    # Where the pivot sits, axis by axis: always in the middle of X and Y; Z depends on the list.
    height = row["size"][2]
    middle = {"Base": height / 2, "Top": -height / 2, "Centre": 0.0}[row["pivot"]]
    for axis, want in enumerate((0.0, 0.0, middle)):
        got = (hi[axis] + lo[axis]) / 2
        if abs(got - want) > slack(row["size"][axis]):
            bad("%s: pivot is off by %.1f along %s (%s)" % (name, got - want, "XYZ"[axis], row["pivot"]))

    slots = kit.slot_names(mesh)
    if not slots or slots[0] != row["mat"]:
        bad("%s: first slot is %s, listed %s" % (name, slots[:1], row["mat"]))
    if set(slots) - set(facts.get("slots", slots)):
        bad("%s: slots %s, exported %s" % (name, slots, facts.get("slots")))
    for index, slot in enumerate(slots):
        skin = mesh.get_material(index)
        want = kit.skin_name(name, slot)
        if skin is None or skin.get_name() != want:
            bad("%s: slot %s holds %s" % (name, slot, skin.get_name() if skin else None))

    hulls = kit.hull_count(mesh)
    want = {"Solid": 1, "Frame": 3, "Off": 0}[row["collision"]]
    if hulls != want:
        bad("%s: %d collision hulls, wanted %d for %s" % (name, hulls, want, row["collision"]))

    tris = mesh.get_num_triangles(0)
    if not 0 < tris <= (BODY_TRIS if row["owner"] else PROP_TRIS):
        bad("%s: %d triangles" % (name, tris))
    # Behind a Nanite mesh stands a simplified copy for ray tracing, and that is the one counted here.
    if not kit.wants_nanite(name, facts) and abs(tris - facts.get("tris", tris)) > max(4, 0.02 * tris):
        bad("%s: %d triangles, exported %d" % (name, tris, facts["tris"]))
    tools = kit.mesh_tools()
    if tools.get_nanite_settings(mesh).get_editor_property("bEnabled") != kit.wants_nanite(name, facts):
        bad(name + ": Nanite is not set as it should be")
    if row["mat"] not in ("Glow", "Veil") and not tools.has_vertex_colors(mesh):
        bad(name + ": no painted shade in the vertex colours")
    if tools.get_num_uv_channels(mesh, 0) < 1:
        bad(name + ": no UVs")


def check_meshes():
    manifest, rows, waiting = kit.read_manifest(), kit.read_mesh_list(), []
    for index, row in enumerate(rows):
        try:
            if row["name"] not in manifest:
                if row["owner"]:
                    waiting.append(row["name"])
                else:
                    bad(row["name"] + " is not in manifest.json")
                continue
            check_mesh(row, manifest.get(row["name"], {}))
        except Exception as error:
            bad("%s: %s" % (row["name"], error))
        if index % 20 == 19:
            unreal.SystemLibrary.collect_garbage()
    kit.say("looked at %d meshes" % (len(rows) - len(waiting)))
    if waiting:
        kit.say("not there yet, from other packages: " + ", ".join(waiting))


def check_textures():
    names = sorted(f[:-4] for f in os.listdir(kit.surfaces.TEXTURE_FILES) if f.startswith("T_") and f.endswith(".png"))
    for name in names:
        picture = load("%s/%s" % (kit.TEXTURES, name), unreal.Texture2D)
        if picture and picture.get_editor_property("SRGB") != name.endswith("_C"):
            bad(name + " has the wrong colour space")
    kit.say("looked at %d textures" % len(names))


def check_materials():
    lib = unreal.MaterialEditingLibrary
    usage = kit.pick(unreal.MaterialUsage, "MATUSAGE_InstancedStaticMeshes")
    for name, scalars in kit.SCALARS.items():
        master = load("%s/%s" % (kit.MATERIALS, name), unreal.Material)
        if master is None:
            continue
        errors = [str(e) for e in lib.recompile_material(master)]
        if errors:
            bad("%s does not compile: %s" % (name, "; ".join(errors)))
        if not lib.has_material_usage(master, usage):
            bad(name + " is not marked for instanced meshes")
        have = {str(n) for n in lib.get_scalar_parameter_names(master)}
        missing = [n for n in scalars if n not in have]
        if "Tint" not in {str(n) for n in lib.get_vector_parameter_names(master)}:
            missing.append("Tint")
        if missing:
            bad("%s lacks %s" % (name, ", ".join(missing)))
        kit.say("looked at " + name)
    names = kit.material_names()
    for name in names:
        inst = load("%s/%s" % (kit.MATERIALS, name), unreal.MaterialInstanceConstant)
        if inst is None:
            continue
        master = kit.surfaces.numbers_for(name)[0]
        parent = inst.get_editor_property("parent")
        if parent is None or parent.get_name() != master:
            bad("%s: parent is %s, wanted %s" % (name, parent.get_name() if parent else None, master))
        # Zero instructions means there is no finished shader behind the instance.
        try:
            if lib.get_statistics(inst).get_editor_property("num_pixel_shader_instructions") <= 0:
                bad(name + " has no compiled shader")
        except Exception as error:
            bad("%s: %s" % (name, error))
    kit.say("looked at %d material instances" % len(names))


def check_icons():
    names = kit.icon_files()
    for index,name in enumerate(names):
        icon = load("%s/%s" % (kit.ICONS, name), unreal.Texture2D)
        if icon is None:
            continue
        # The saved size: a texture that is still being built reports a 32 x 32 placeholder.
        saved = unreal.AssetRegistryHelpers.create_asset_data(icon).get_tag_value("Dimensions") or "0x0"
        size = tuple(int(part) for part in str(saved).split("x")[:2])
        if min(size) < kit.ICON_SIZE:
            bad("%s is %d x %d" % (name, size[0], size[1]))
        for prop, want in [
            ("LODGroup", kit.pick(unreal.TextureGroup, "TEXTUREGROUP_UI")),
            ("CompressionSettings", kit.pick(unreal.TextureCompressionSettings, "TC_BC7")),
            ("MipGenSettings", kit.pick(unreal.TextureMipGenSettings, "TMGS_SimpleAverage")),
            ("Filter", kit.pick(unreal.TextureFilter, "TF_Trilinear")),
            ("SRGB", True), ("LODBias", 0), ("NeverStream", True)
        ]:
            if icon.get_editor_property(prop) != want:
                bad("%s has incorrect %s" % (name,prop))
        if 0 < icon.get_editor_property("MaxTextureSize") < max(size):
            bad(name + " clamps the image below its source resolution")
        if (index + 1) % 64 == 0:
            del icon
            unreal.SystemLibrary.collect_garbage()
    kit.say("looked at %d icons" % len(names))


def check_map():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not kit.assets().does_asset_exist(kit.MAP):
        bad(kit.MAP + " is missing")
    elif not levels.load_level(kit.MAP):
        bad(kit.MAP + " does not load")
    else:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        if world is None or world.get_name() != "L_Delve":
            bad("L_Delve loads, but the open world is %s" % (world.get_name() if world else None))
    kit.say("looked at the map")


def main():
    for step in (check_textures, check_materials, check_meshes, check_icons, check_map):
        try:
            step()
        except Exception as error:
            bad("%s stopped: %s" % (step.__name__, error))
    if problems:
        raise RuntimeError("GLOAM CHECK: %d problems\n  %s" % (len(problems), "\n  ".join(problems)))
    kit.say("CHECK OK")


main()
