"""Brings the detailed architecture into Unreal: Art/Export4/Hd to /Game/Meshes, /Game/Textures/Hd and /Game/Materials/Hd.

Run it through the gate after ue_import.py has made the textures and materials (PowerShell):
  & <project>\\Tools\\unreal_gate.ps1 -Script <project>\\Tools\\ue_hd.py -Log C:\\path\\hd.log -More "-AllowCommandletRendering"
Optional, as in ue_import.py: GLOAM_ONLY (mesh names, comma separated), GLOAM_FORCE=1.

SM_X_HD, _HD2, _HD3      50 000 to 300 000 triangles, Nanite, with the ordinary materials: all their detail is shape and vertex paint.
SM_X_HDL, _HDL2, _HDL3   a few thousand triangles. Their detail sits in two textures: T_X_HDL_N (normal in the piece's own space) and
                         T_X_HDL_P (the paint that otherwise is in the vertex colours, soft shadow included). M_GloamLitPainted is
                         M_GloamLit built a second time with these two in place of vertex normal and vertex colour, so every change
                         to ue_surfaces.py reaches it as soon as this script runs again.
Safe to run again: Art/Export4/Hd/imported.json remembers what each asset was made from.
"""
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
from ue_surfaces import assets, need, pick, save, say  # noqa: E402

HD = os.path.join(PROJECT, "Art", "Export4", "Hd")
LIST = os.path.join(PROJECT, "Source", "Gloamdelve", "GloamMeshListHd.inl")
PAINTED = "M_GloamLitPainted"
PICTURES, SKINS = "/Game/Textures/Hd", "/Game/Materials/Hd"
RECIPE = 1                                                     # raise it when the import settings below change
FALLBACK_TRIS = 3000                                           # what ray tracing and Lumen see of a rich piece
MEL = unreal.MaterialEditingLibrary


class PaintedGraph(surfaces.Graph):
    """The graph of M_GloamLit, in which two nodes are answered by pictures instead of by the mesh."""

    def __init__(self, material):
        super().__init__(material)
        self.answers = {}

    def _picture(self, name):
        uv = super().node("TextureCoordinate", CoordinateIndex=1)
        # Any linear picture will do in the master; every instance brings its own.
        return super().node("TextureSampleParameter2D", {"UVs": uv}, ParameterName=name, Texture=surfaces.picture("T_Slate_R"),
                            SamplerType=pick(unreal.MaterialSamplerType, "SAMPLERTYPE_LinearColor"),
                            SamplerSource=pick(unreal.SamplerSourceMode, "SSM_Wrap_WorldGroupSettings"))

    def node(self, kind, links=None, **values):
        if kind == "VertexColor":
            if kind not in self.answers:
                self.answers[kind] = self._picture("PaintMap")
            return self.answers[kind]
        if kind == "VertexNormalWS":
            if kind not in self.answers:
                own = self.code("Baked normal", 3, "return normalize(P * 2 - 1);", {"P": (self._picture("ShapeMap"), "RGB")})
                turned = super().node("Transform", {"": own}, TransformSourceType=pick(unreal.MaterialVectorCoordTransformSource, "TRANSFORMSOURCE_Instance"),
                                      TransformType=pick(unreal.MaterialVectorCoordTransform, "TRANSFORM_World"))
                self.answers[kind] = self.code("Baked normal in the world", 3, "return normalize(N);", {"N": turned})
            return self.answers[kind]
        return super().node(kind, links, **values)


class Swapped:
    """Lets a function of ue_surfaces.py work with other names for a moment."""

    def __init__(self, **values):
        self.values = values

    def __enter__(self):
        self.old = {k: getattr(surfaces, k) for k in self.values}
        for k, v in self.values.items():
            setattr(surfaces, k, v)

    def __exit__(self, *_):
        for k, v in self.old.items():
            setattr(surfaces, k, v)


def rows():
    row = re.compile(r"^GLOAM_MESH\((\w+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*(\w+),\s*(\w+),\s*(\w+),\s*(\w+)\)")
    with open(LIST, encoding="utf-8") as handle:
        return [row.match(line).group(1) for line in handle if row.match(line)]


def build_painted(ledger):
    with open(os.path.join(PROJECT, "Tools", "ue_surfaces.py"), encoding="utf-8") as handle:
        text = handle.read()
    with open(os.path.abspath(__file__), encoding="utf-8") as handle:
        mine = handle.read()
    code = kit.digest(text, mine[mine.index("class PaintedGraph"):mine.index("class Swapped")], RECIPE)
    path = surfaces.MATERIALS + "/" + PAINTED
    if ledger.fresh(path, code):
        return need(assets().load_asset(path), "cannot load " + path), code
    with Swapped(Graph=PaintedGraph, LIT=PAINTED):             # LIT, so that it gets the shading model and the Nanite mark of the lit master
        made = surfaces.build_master(PAINTED, "BLEND_Opaque", False, surfaces.fill_lit, True)
    ledger.note(path, code)
    return made, code


def import_picture(name, ledger):
    source, path = os.path.join(HD, "Textures", name + ".png"), PICTURES + "/" + name
    mark = kit.digest(source, RECIPE)
    if not ledger.fresh(path, mark):
        made = kit.import_file(source, PICTURES, name, unreal.Texture2D, texture=True)
        made.set_editor_property("SRGB", False)
        made.set_editor_property("CompressionSettings", pick(unreal.TextureCompressionSettings, "TC_BC7"))
        made.set_editor_property("LODGroup", pick(unreal.TextureGroup, "TEXTUREGROUP_World"))
        save(made)
        ledger.note(path, mark)
        return made
    return need(assets().load_asset(path), "cannot load " + path)


def light_skin(mesh, slot, plain, painted, code, shape, paint, ledger):
    """The ordinary instance once more, on the painted master and with the pictures of this mesh."""
    if surfaces.MASTER_OF.get(slot, surfaces.LIT) != surfaces.LIT:
        return need(assets().load_asset(surfaces.MATERIALS + "/" + plain), "no " + plain)
    parts = plain.split("_")                                   # MI, slot, W or F, perhaps Rime
    name = "_".join(parts[:3]) + "_" + mesh[3:].replace("_", "") + ("Rime" if parts[-1] == "Rime" else "")
    path = SKINS + "/" + name
    numbers = surfaces.numbers_for(plain)
    mark = kit.digest(code, numbers, shape.get_path_name(), paint.get_path_name())
    if ledger.fresh(path, mark):
        return need(assets().load_asset(path), "cannot load " + path)
    with Swapped(MATERIALS=SKINS, numbers_for=lambda _: numbers):
        surfaces.build_instance(name, {surfaces.LIT: painted})
    inst = need(assets().load_asset(path), "cannot load " + path)
    MEL.set_material_instance_texture_parameter_value(inst, "ShapeMap", shape)
    MEL.set_material_instance_texture_parameter_value(inst, "PaintMap", paint)
    MEL.update_material_instance(inst)
    save(inst)
    ledger.note(path, mark)
    return inst


def import_piece(name, facts, painted, code, ledger):
    source, path, base = os.path.join(HD, name + ".fbx"), kit.MESHES + "/" + name, facts["base"]
    light = "pictures" in facts
    plain = [kit.skin_name(base, slot) for slot in facts["slots"]]
    pictures = [import_picture(p, ledger) for p in facts.get("pictures", ())]
    skins = [light_skin(name, slot, p, painted, code, *pictures, ledger) if light else need(assets().load_asset(surfaces.MATERIALS + "/" + p), "no %s: run ue_import.py first" % p)
             for slot, p in zip(facts["slots"], plain)]
    nanite = kit.way_of(base) != ""                            # what moves, like a gate, is drawn the old way
    mark = kit.digest(source, facts["slots"], [s.get_path_name() for s in skins], nanite, RECIPE)
    if ledger.fresh(path, mark):
        return False
    solid = facts["hulls"] > 0

    def fresh():
        return kit.import_file(source, kit.MESHES, name, unreal.StaticMesh, solid=solid, nanite=nanite)
    mesh = fresh()
    if sorted(kit.slot_names(mesh)) != sorted(facts["slots"]) or kit.hull_count(mesh) != facts["hulls"]:
        mesh = None
        need(assets().delete_asset(path), "cannot delete old " + name)
        mesh = fresh()
    if not solid and kit.hull_count(mesh):
        kit.mesh_tools().remove_collisions(mesh)
    rules = kit.mesh_tools().get_nanite_settings(mesh)
    rules.set_editor_property("bEnabled", nanite)
    # Ray tracing and Lumen's cards see the fallback. Left alone, it would be the whole rich mesh for a 1 % error.
    rules.set_editor_property("FallbackTarget", unreal.NaniteFallbackTarget.PERCENT_TRIANGLES)
    rules.set_editor_property("FallbackPercentTriangles", min(1.0, max(0.004, FALLBACK_TRIS / max(1, facts["tris"]))))
    kit.mesh_tools().set_nanite_settings(mesh, rules, True)
    have = kit.slot_names(mesh)
    need(have and set(have) <= set(facts["slots"]), "%s: slots are %s, wanted %s" % (name, have, facts["slots"]))
    if len(have) < len(facts["slots"]):                        # a slot whose last triangle went when the piece was made light: Unreal leaves it out
        say("%s has no triangle left in %s" % (name, ", ".join(s for s in facts["slots"] if s not in have)))
    for index, slot in enumerate(have):
        mesh.set_material(index, skins[facts["slots"].index(slot)])
    save(mesh)
    ledger.note(path, mark)
    return True


def main():
    need(os.path.isfile(LIST), "no GloamMeshListHd.inl: run kit_hd_world.py -- --list")
    kit.LEDGER = os.path.join(HD, "imported.json")
    only = {s.strip() for s in kit.option("GLOAM_ONLY").split(",") if s.strip()}
    with open(os.path.join(HD, "manifest_hd.json"), encoding="utf-8") as handle:
        manifest = json.load(handle)
    ledger, problems, done, waiting = kit.Ledger(), [], 0, []
    try:
        painted, code = build_painted(ledger)
        for name in rows():
            if only and name not in only:
                continue
            if name not in manifest or not os.path.isfile(os.path.join(HD, name + ".fbx")):
                waiting.append(name)
                continue
            try:
                if import_piece(name, manifest[name], painted, code, ledger):
                    done += 1
                    say("detailed piece " + name)
            except Exception as error:
                problems.append("%s: %s" % (name, error))
                unreal.log_warning("GLOAM problem: " + problems[-1])
            if done % 8 == 7:
                unreal.SystemLibrary.collect_garbage()
                ledger.write()
    finally:
        ledger.write()
    if waiting:
        say("not made yet: " + ", ".join(waiting))
    if problems:
        raise RuntimeError("GLOAM HD: %d problems\n  %s" % (len(problems), "\n  ".join(problems)))
    say("HD OK: %d pieces made again" % done)


if __name__ != "ue_hd":                                   # ue_art4b.py borrows from here
    main()
