"""Builds the world pieces of round four: the rows of GloamMeshListWorld4.inl, and nothing else. Writes to Art/Export4.

blender --background --factory-startup --python-exit-code 7 --python make_kit4.py -- [options]
  --only NAMES     comma separated mesh names, with or without SM_
  --group NAME     town, maw, use4, hazards4 (default all)
  --sheet DIR      also render contact sheets there: a front view, and a view from the game camera
  --tag NAME       name of the sheets, default the group
  --sheet-only     render without exporting
  --quick          with --sheet-only: no contact shadows
  --verify         read the FBX files back and compare them with the list; builds nothing
One Blender at a time, and only while more than 20 GB of commit memory is free.
"""
import argparse
import hashlib
import json
import os
import sys
import time

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import kit_common as kc  # noqa: E402
import kit_world4  # noqa: E402

LIST = os.path.join(kc.ROOT, "Source", "Gloamdelve", "GloamMeshListWorld4.inl")
GROUPS = {"town": "Bellglass Town", "maw": "The Sleeper", "use4": "Things to use in the new regions", "hazards4": "Hazards of round four"}
TRI_LIMIT = 15000


def mark_of(obj, slots):
    """What the mesh looks like, as a number, in the way make_kit.py does it but shorter."""
    me = obj.data
    points = [0.0] * (len(me.vertices) * 3)
    me.vertices.foreach_get("co", points)
    colours = [0.0] * (len(me.loops) * 4)
    me.color_attributes[0].data.foreach_get("color", colours)
    return hashlib.md5((repr(slots) + repr([round(x, 2) for x in points]) + repr([round(x, 2) for x in colours])).encode()).hexdigest()


def make(group, rows, args):
    kc.reset_scene()
    made, facts, bad = [], {}, []
    for row in rows:
        began = time.time()
        kit = kc.Kit(row["name"], row["mat"])
        getattr(kit_world4, row["name"])(kit)
        obj = kit.finish(row["size"], row["pivot"], 0 if args.quick else 14)
        tris = len(obj.data.polygons)
        lo, hi = kit.bounds()
        print(f"MESH {row['name']:<22} tris {tris:>5} slots {','.join(kit.mats)} {time.time() - began:.1f} s {'; '.join(kit.notes)}", flush=True)
        if tris > TRI_LIMIT:
            bad.append(f"{row['name']} has {tris} triangles")
        if kit.mats[0] != row["mat"]:
            bad.append(f"{row['name']}: first slot {kit.mats[0]}")
        hulls = kc.add_hulls(obj, row)
        if not args.sheet_only:
            kc.export_fbx([obj] + hulls, os.path.join(args.out, row["name"] + ".fbx"))
        facts[row["name"]] = dict(tris=tris, slots=kit.mats, hulls=len(hulls), mark=mark_of(obj, kit.mats),
                                  size=[round(hi[a] - lo[a], 2) for a in range(3)], sill=kc.SILL_DEPTH if kit.sill else 0)
        for hull in hulls:
            bpy.data.objects.remove(hull)
        made.append((row["name"][3:], obj))
    if not args.sheet_only:
        kc.update_manifest(args.out, facts, "manifest_world4.json")
    if args.sheet:
        rest = [o.matrix_world.copy() for _, o in made]
        items = [(name, [o]) for name, o in made]
        cols = 3 if len(items) <= 6 else 5
        tag = args.tag or group
        kc.contact_sheet(items, os.path.join(args.sheet, f"sheet_{tag}_front.png"), 32, 28, cols)
        for (_, o), m in zip(made, rest):
            o.matrix_world = m
        for o in [o for o in bpy.context.scene.objects if o.type != "MESH"]:
            bpy.data.objects.remove(o)
        kc.contact_sheet(items, os.path.join(args.sheet, f"sheet_{tag}_game.png"), 135, 52, cols)
    return bad


def verify(rows, args):
    bad = []
    with open(os.path.join(args.out, "manifest_world4.json"), encoding="utf-8") as handle:
        facts = json.load(handle)
    for row in rows:
        path = os.path.join(args.out, row["name"] + ".fbx")
        if not os.path.exists(path):
            bad.append(f"{row['name']}: no file")
            continue
        kc.reset_scene()
        bpy.ops.import_scene.fbx(filepath=path)
        bpy.context.view_layer.update()
        main = bpy.data.objects.get(row["name"])
        if main is None:
            bad.append(f"{row['name']}: object missing")
            continue
        unit = bpy.context.scene.unit_settings.scale_length * 100.0
        pts = [main.matrix_world @ v.co * unit for v in main.data.vertices]
        lo = [min(p[a] for p in pts) for a in range(3)]
        hi = [max(p[a] for p in pts) for a in range(3)]
        lo[2] += facts.get(row["name"], {}).get("sill", 0)
        if "Floor" in row["name"]:
            hi[2] = 0.0 if -0.5 < hi[2] < 5.5 else hi[2]
        for a in range(3):
            if abs(hi[a] - lo[a] - row["size"][a]) > 0.2:
                bad.append(f"{row['name']}: size {'xyz'[a]} {hi[a] - lo[a]:.2f}")
        want = {"Base": lo[2], "Top": hi[2], "Centre": (lo[2] + hi[2]) / 2}[row["pivot"]]
        if max(abs(want), abs(lo[0] + hi[0]) / 2, abs(lo[1] + hi[1]) / 2) > 0.2:
            bad.append(f"{row['name']}: pivot off")
        slots = [m.name.split(".")[0] for m in main.data.materials]
        if not slots or slots[0] != row["mat"]:
            bad.append(f"{row['name']}: slots {slots}")
        hulls = [o for o in bpy.data.objects if o.name.startswith("UCX_" + row["name"] + "_")]
        if len(hulls) != {"Solid": 1, "Frame": 3, "Off": 0}[row["collision"]]:
            bad.append(f"{row['name']}: {len(hulls)} hulls")
        if not main.data.color_attributes or not main.data.uv_layers:
            bad.append(f"{row['name']}: no vertex colours or UVs")
    print(f"VERIFY {len(rows)} meshes, {len(bad)} problems")
    return bad


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(kc.ROOT, "Art", "Export4"))
    ap.add_argument("--only", default="")
    ap.add_argument("--group", action="append", choices=list(GROUPS))
    ap.add_argument("--sheet", default="")
    ap.add_argument("--tag", default="")
    ap.add_argument("--sheet-only", action="store_true")
    ap.add_argument("--quick", action="store_true")
    ap.add_argument("--verify", action="store_true")
    args = ap.parse_args(argv)
    os.makedirs(args.out, exist_ok=True)
    if args.sheet:
        os.makedirs(args.sheet, exist_ok=True)
    only = {n if n.startswith("SM_") else "SM_" + n for n in args.only.split(",") if n}
    rows = kc.read_mesh_list(LIST)
    names = [r["name"] for r in rows]
    missing = [n for n in names if not hasattr(kit_world4, n)] + sorted(only - set(names))
    for name in missing:
        print("NOT THERE", name)
    rows = [r for r in rows if hasattr(kit_world4, r["name"]) and (not only or r["name"] in only)]
    bad = []
    for group in args.group or list(GROUPS):
        chosen = [r for r in rows if r["group"] == GROUPS[group]]
        if chosen:
            bad += verify(chosen, args) if args.verify else make(group, chosen, args)
    for line in bad:
        print("PROBLEM", line)
    if bad:
        raise SystemExit("the kit has problems")


main()
