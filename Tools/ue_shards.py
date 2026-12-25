"""Brings Art/Export4/Shards into the game: broken pieces and hanging things into /Game/Meshes/Shards, the crack pictures into
/Game/Textures and their decal material M_GloamCrack into /Game/Materials.

Make the files first with Tools/blender/kit_shards.py, and the ordinary materials with ue_import.py. Then, through the gate (PowerShell):
  & <project>\\Tools\\unreal_gate.ps1 -Script <project>\\Tools\\ue_shards.py -Log C:\\path\\shards.log -More "-AllowCommandletRendering"

Safe to run again: Art/Export4/Shards/imported.json remembers what each asset was made from, and is written after every 40 assets, so a run
that was cut off goes on where it stopped. GLOAM_FORCE=1 makes everything again. All problems are listed at the end and raise.
"""
import json
import os
import sys

import unreal

sys.dont_write_bytecode = True
PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
sys.path.insert(0, os.path.join(PROJECT, "Tools"))
import ue_import as base  # noqa: E402  (imports its tables and helpers; it runs nothing then)
from ue_surfaces import MATERIALS, MEL, TEXTURES, Graph, assets, make_or_load, need, pick, save, say  # noqa: E402

SOURCE = os.path.join(PROJECT, "Art", "Export4", "Shards")
SHARDS = "/Game/Meshes/Shards"
LEDGER = os.path.join(SOURCE, "imported.json")
CRACK = "M_GloamCrack"
SETTINGS = 1

# Patterns lie in a two by two sheet; Which picks one. Grow runs from the middle outwards, Fade lets it go again.
PLACE = "float2 Corner = float2(fmod(floor(Which), 2), floor(fmod(floor(Which), 4) / 2)); return (clamp(UV, 0.006, 0.994) + Corner) * 0.5;"
SHOW = """
float Reach = smoothstep(M.g - 0.02, M.g + 0.10, Grow * 1.15);
float Gap = saturate(M.r * 1.25);
float Dust = M.b * (1 - Gap);
// The crumbled edge goes first, then the thin ends, and the wide middle last.
float Left = saturate(Fade * 1.6 - M.g * 0.6);
Cover = saturate(Gap * 0.96 * Left + Dust * 0.62 * saturate(Fade * 1.4 - 0.4)) * Reach;
return lerp(Pale.rgb, Deep.rgb, Gap);
"""


def digest(*parts):
    return base.digest(*parts)


def load_ledger():
    if os.path.exists(LEDGER):
        try:
            with open(LEDGER, encoding="utf-8") as handle:
                return json.load(handle)
        except ValueError:
            say("shards: imported.json cannot be read, so everything is made again")
    return {}


def write_ledger(data):
    with open(LEDGER, "w", encoding="utf-8") as handle:
        json.dump(data, handle, indent=1)


def import_piece(name, facts, skins):
    source, solid = os.path.join(SOURCE, name + ".fbx"), facts["hulls"] > 0

    def fresh():
        return base.import_file(source, SHARDS, name, unreal.StaticMesh, solid=solid)

    mesh = fresh()
    if base.slot_names(mesh) != facts["slots"] or base.hull_count(mesh) != facts["hulls"]:
        mesh = None                                           # an older version keeps its slots and hulls
        need(assets().delete_asset(SHARDS + "/" + name), "cannot delete old " + name)
        mesh = fresh()
    if not solid and base.hull_count(mesh):
        base.mesh_tools().remove_collisions(mesh)
    have = base.slot_names(mesh)
    need(set(have) <= set(facts["slots"]) and have, "%s: slots are %s, wanted %s" % (name, have, facts["slots"]))
    need(base.hull_count(mesh) == facts["hulls"], "%s: %d hulls, wanted %d" % (name, base.hull_count(mesh), facts["hulls"]))
    for index, slot in enumerate(have):
        mesh.set_material(index, skins("MI_" + slot))          # in their own space: the pattern must stay on the piece while it flies
    save(mesh)


def import_pictures(ledger, force):
    for name, normal in (("T_GloamCrack_M", False), ("T_GloamCrack_N", True)):
        source, path = os.path.join(SOURCE, name + ".png"), TEXTURES + "/" + name
        mark = digest(source, SETTINGS)
        if not force and ledger.get(path) == mark and assets().does_asset_exist(path):
            continue
        made = base.import_file(source, TEXTURES, name, unreal.Texture2D, texture=True)
        made.set_editor_property("SRGB", False)
        made.set_editor_property("CompressionSettings", pick(unreal.TextureCompressionSettings, "TC_Normalmap" if normal else "TC_BC7"))
        made.set_editor_property("LODGroup", pick(unreal.TextureGroup, "TEXTUREGROUP_WorldNormalMap" if normal else "TEXTUREGROUP_World"))
        save(made)
        ledger[path] = mark
        say("shards: picture " + name)


def build_crack():
    """A decal that goes under the light like the floor itself: colour, slope and roughness, and no light of its own."""
    material = make_or_load(MATERIALS, CRACK, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(material)
    material.set_editor_property("MaterialDomain", pick(unreal.MaterialDomain, "MD_DeferredDecal"))
    material.set_editor_property("BlendMode", pick(unreal.BlendMode, "BLEND_Translucent"))
    graph = Graph(material)
    uv = graph.code("Which pattern", 2, PLACE, {"UV": graph.node("TextureCoordinate"), "Which": graph.scalar("Which", 0.0)})

    def picture(name, sort, parameter):
        image = need(assets().load_asset(TEXTURES + "/" + name), "no texture " + name)
        return graph.node("TextureSampleParameter2D", {"UVs": uv}, ParameterName=parameter, Texture=image,
                          SamplerType=pick(unreal.MaterialSamplerType, sort))

    mask = picture("T_GloamCrack_M", "SAMPLERTYPE_LinearColor", "CrackMap")
    slope = picture("T_GloamCrack_N", "SAMPLERTYPE_Normal", "CrackSlope")
    look = graph.code("Crack", 3, SHOW, {
        "M": (mask, "RGB"), "Grow": graph.scalar("Grow", 1.0), "Fade": graph.scalar("Fade", 1.0),
        "Pale": graph.vector("Pale", (0.105, 0.105, 0.100, 1.0)), "Deep": graph.vector("Deep", (0.006, 0.007, 0.008, 1.0))}, (("Cover", 1),))
    graph.out(look, "MP_BaseColor")
    graph.out((look, "Cover"), "MP_Opacity")
    graph.out((slope, "RGB"), "MP_Normal")
    graph.out(graph.node("Constant", R=0.93), "MP_Roughness")
    graph.out(graph.node("Constant", R=0.15), "MP_Specular")
    errors = [str(e) for e in MEL.recompile_material(material)]
    need(not errors, "%s does not compile: %s" % (CRACK, "; ".join(errors)))
    save(material)
    say("shards: material " + CRACK)


def main():
    unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    with open(os.path.join(SOURCE, "manifest_shards.json"), encoding="utf-8") as handle:
        manifest = json.load(handle)
    force, ledger, loaded, problems = base.option("GLOAM_FORCE") == "1", load_ledger(), {}, []

    def skins(name):
        if name not in loaded:
            loaded[name] = need(assets().load_asset("%s/%s" % (MATERIALS, name)), "no %s: run ue_import.py first" % name)
        return loaded[name]

    try:
        import_pictures(ledger, force)
        path, mark = MATERIALS + "/" + CRACK, digest(PLACE, SHOW, SETTINGS)
        if force or ledger.get(path) != mark or not assets().does_asset_exist(path):
            build_crack()
            ledger[path] = mark
    except Exception as error:                                # the pieces are worth having without the cracks
        problems.append("cracks: %s" % error)
        unreal.log_warning("GLOAM problem: " + problems[-1])

    done = 0
    for name, facts in sorted(manifest.items()):
        path, mark = SHARDS + "/" + name, digest(facts["mark"], facts["slots"], facts["hulls"], SETTINGS)
        if not force and ledger.get(path) == mark and assets().does_asset_exist(path):
            continue
        try:
            import_piece(name, facts, skins)
            ledger[path] = mark
            done += 1
        except Exception as error:
            problems.append("%s: %s" % (name, error))
            unreal.log_warning("GLOAM problem: " + problems[-1])
        if done % 40 == 39:
            write_ledger(ledger)
            say("shards: %d so far" % (done + 1))
    write_ledger(ledger)
    say("shards: %d of %d meshes made again" % (done, len(manifest)))
    if problems:
        raise RuntimeError("GLOAM SHARDS: %d problems\n  %s" % (len(problems), "\n  ".join(problems)))
    say("SHARDS OK")


main()
