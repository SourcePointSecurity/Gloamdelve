"""GLOAMDELVE: detailed walls, pillars, arches, floors and landmarks. Workshop: kit_hd_core.py.

blender -b --factory-startup --python-exit-code 7 --python kit_hd_world.py -- [options]
  --region NAME    halls, kelp, boiler, reef, star, ink, frost (repeatable, default all)
  --only NAMES     comma separated mesh names, e.g. SM_WallSlate_HD,SM_Pillar_HD2
  --out DIR        default Art/Export4/Hd beside the project; pictures go to its folder Textures
  --look           only build and take pictures: writes nothing but the small pictures
  --shots DIR      where the small pictures go
  --no-light       leave the light version out
  --list           write Source/Gloamdelve/GloamMeshListHd.inl from the rows here, and stop

Every rich piece SM_X_HD, SM_X_HD2, SM_X_HD3 has the size, pivot and first slots of SM_X. Its light version is SM_X_HDL, _HDL2, _HDL3.
"""
import argparse
import importlib
import json
import os
import sys
import time
import traceback

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import kit_common as kc  # noqa: E402
import kit_hd_core as hc  # noqa: E402

REGIONS = ("halls", "kelp", "boiler", "reef", "star", "ink", "frost")
LIST = os.path.join(kc.ROOT, "Source", "Gloamdelve", "GloamMeshListHd.inl")
LIST_HEAD = """// Detailed architecture, made by Tools/blender/kit_hd_world.py, which writes this file (--list). Do not edit by hand.
// Same rows as GloamMeshList.inl. Name = the old piece + _HD, _HD2, _HD3 (rich) or _HDL, _HDL2, _HDL3 (light version of the same).
// Rules/GloamHdStone.cpp chooses between them. SM_<Region>_Landmark has no older piece.
"""


def pieces(region):
    """name -> (builder, triangles of the light version, size of its pictures)"""
    return importlib.import_module("kit_hd_" + region).PIECES


def rows_for(region):
    """Rows of the mesh list for a region's pieces, taken from the old piece of the same name."""
    module = importlib.import_module("kit_hd_" + region)
    old = {r["name"]: r for r in kc.read_mesh_list()}
    out = []
    for name in module.PIECES:
        base = name.split("_HD")[0]
        if base in old:
            out.append(dict(old[base], name=name))
        else:
            size, mat, blocks = module.NEW[base]
            out.append(dict(name=name, size=size, pivot="Base", standin="None", mat=mat, collision=blocks, group="Landmarks"))
    return out


def write_list():
    lines = [LIST_HEAD]
    for region in REGIONS:
        try:
            rows = rows_for(region)
        except ModuleNotFoundError:
            continue
        lines.append(f"// Detailed {region}")
        for tail in ("_HD", "_HDL"):
            for r in rows:
                size = ", ".join(f"{s:g}" for s in r["size"])
                lines.append(f"GLOAM_MESH({r['name'].replace('_HD', tail)}, {size}, {r['pivot']}, {'None' if r['standin'] == 'None' else r['standin']}, {r['mat']}, {r['collision']})")
    with open(LIST, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("LIST", LIST, sum(l.startswith("GLOAM_MESH") for l in lines), "rows")


def one(row, make, target, picture, args):
    began = time.time()
    kc.reset_scene()
    h = hc.Hd(row, tile=row["pivot"] == "Top")
    make(h)
    obj = h.finish()
    tris = len(obj.data.polygons)
    lo, hi = h.verts.min(0), h.verts.max(0)
    facts = {row["name"]: dict(tris=tris, slots=h.mats, hulls=0, size=[round(float(b - a), 2) for a, b in zip(lo, hi)], sill=kc.SILL_DEPTH if h.sill else 0, base=row["name"].split("_HD")[0])}
    built = time.time() - began
    small = None
    if not args.no_light:
        small = h.light(target, os.path.join(args.shots if args.look else args.out, "Textures"), picture)
        facts[small.name] = dict(tris=len(small.data.polygons), slots=h.mats, hulls=0, size=facts[row["name"]]["size"], sill=facts[row["name"]]["sill"], base=facts[row["name"]]["base"],
                                 pictures=["T_" + small.name[3:] + "_N", "T_" + small.name[3:] + "_P"])
    if not args.look:
        for o in [obj] + ([small] if small else []):
            hulls = kc.add_hulls(o, dict(row, name=o.name))
            facts[o.name]["hulls"] = len(hulls)
            kc.export_fbx([o] + hulls, os.path.join(args.out, o.name + ".fbx"))
            for u in hulls:
                bpy.data.objects.remove(u)
        kc.update_manifest(args.out, facts, "manifest_hd.json")
    if args.shots:
        wall = row["size"][1] > 300 and row["size"][0] < 60
        hc.shot([obj], os.path.join(args.shots, row["name"] + "_front.png"), 24 if wall else 32, 22 if wall else 28)
        hc.shot([obj], os.path.join(args.shots, row["name"] + "_game.png"), 45 if wall else 135, 50)
        if small:
            hc.shot([small], os.path.join(args.shots, small.name + "_front.png"), 24 if wall else 32, 22 if wall else 28, samples=8)
    print(f"HD {row['name']:<24} {tris:>7} tris, light {len(small.data.polygons) if small else 0:>5}, slots {','.join(h.mats)}; built {built:.0f} s, all {time.time() - began:.0f} s. {'; '.join(h.notes)}", flush=True)


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--region", action="append", choices=REGIONS)
    ap.add_argument("--only", default="")
    ap.add_argument("--out", default=os.path.join(kc.ROOT, "Art", "Export4", "Hd"))
    ap.add_argument("--shots", default="")
    ap.add_argument("--look", action="store_true")
    ap.add_argument("--no-light", action="store_true")
    ap.add_argument("--list", action="store_true")
    args = ap.parse_args(argv)
    if args.list:
        write_list()
        return
    os.makedirs(args.out, exist_ok=True)
    if args.shots:
        os.makedirs(args.shots, exist_ok=True)
    only, bad = {n for n in args.only.split(",") if n}, []
    for region in args.region or REGIONS:
        table = pieces(region)
        for row in rows_for(region):
            if only and row["name"] not in only:
                continue
            try:
                one(row, *table[row["name"]], args)
            except Exception:
                traceback.print_exc()
                bad.append(row["name"])
    print("HD KIT DONE", "problems: " + ", ".join(bad) if bad else "no problems", flush=True)
    if bad:
        raise SystemExit(3)


main()
