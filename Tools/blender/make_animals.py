"""Builds the creatures of version two and writes them to Art/Export with manifest_animals.json.

blender -t 8 --background --factory-startup --python-exit-code 7 --python make_animals.py -- [options]
  --out DIR        export folder, default Art/Export beside the project
  --only NAMES     comma separated mesh names
  --parts DIR      also render every part by itself there
  --sheet FILE     render the assembled creatures to this picture; exports nothing
  --bodies NAMES   with --sheet: comma separated bodies (start of the name is enough)
  --view NAME      with --sheet: front (default) or game, the camera of the game
  --cell PIXELS    with --sheet: size of one cell, default 420
  --verify         read the FBX files back and compare them with the mesh list

Run it after make_kit.py: both write SM_SiltlingBody, SM_AnglerBody, SM_SwellcapStem and SM_SwellcapCap, and these are the newer ones.
"""
import argparse
import os
import sys
import time

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import kit_animals as ka  # noqa: E402
import kit_common as kc  # noqa: E402
import kit_creatures  # noqa: E402

LIMIT = 15000


def build(row, rays=14):
    kit = kc.Kit(row["name"], row["mat"])
    maker = getattr(ka, row["name"], None) or getattr(kit_creatures, row["name"])
    maker(kit)
    return kit, kit.finish(row["size"], row["pivot"], rays)


def mine(rows):
    return [r for r in rows if callable(getattr(ka, r["name"], None))]


def export(args, rows):
    kc.reset_scene()
    facts, bad, made = {}, [], []
    for row in rows:
        began = time.time()
        kit, obj = build(row)
        tris = len(obj.data.polygons)
        lo, hi = kit.bounds()
        print(f"MESH {row['name']:<22} tris {tris:>5} slots {','.join(kit.mats)} {time.time() - began:.1f} s {'; '.join(kit.notes)}", flush=True)
        if tris > LIMIT:
            bad.append(f"{row['name']} has {tris} triangles, limit {LIMIT}")
        kc.export_fbx([obj], os.path.join(args.out, row["name"] + ".fbx"))
        facts[row["name"]] = dict(tris=tris, slots=kit.mats, hulls=0, size=[round(hi[a] - lo[a], 2) for a in range(3)])
        made.append((row["name"][3:], [obj]))
    kc.update_manifest(args.out, facts, "manifest_animals.json")
    if args.parts:
        os.makedirs(args.parts, exist_ok=True)
        kc.contact_sheet(made, os.path.join(args.parts, "parts.png"), 32, 28, 6, 260, 12)
    return bad


def sheet(args, rows):
    by_name = {r["name"]: r for r in rows}
    wanted = [w.strip().lower() for w in args.bodies.split(",") if w.strip()]
    kc.reset_scene()
    items, shapes = [], {}
    for label, rig in ka.BODIES.items():
        if wanted and not any(label.lower().startswith(w) for w in wanted):
            continue
        began, objs = time.time(), []
        for mesh, matrix in rig().parts:
            if mesh not in shapes:
                shapes[mesh] = build(by_name[mesh], 10)[1]
                shapes[mesh].hide_render = True
            copy = bpy.data.objects.new(mesh, shapes[mesh].data)
            bpy.context.scene.collection.objects.link(copy)
            copy.matrix_world = matrix
            objs.append(copy)
        items.append((label, objs))
        print(f"BODY {label}: {sum(len(o.data.polygons) for o in objs)} triangles, {len(objs)} parts, {time.time() - began:.1f} s", flush=True)
    bpy.context.view_layer.update()
    yaw, pitch = (135, 52) if args.view == "game" else (-38, 20)
    path = os.path.abspath(args.sheet)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    kc.contact_sheet(items, path, yaw, pitch, min(args.columns, len(items)), args.cell, 20)
    return []


def verify(args, rows):
    bad = []
    for row in rows:
        path = os.path.join(args.out, row["name"] + ".fbx")
        if not os.path.exists(path):
            bad.append(f"{row['name']}: no file")
            continue
        kc.reset_scene()
        bpy.ops.import_scene.fbx(filepath=path)
        bpy.context.view_layer.update()
        obj = bpy.data.objects.get(row["name"])
        if obj is None:
            bad.append(f"{row['name']}: object missing")
            continue
        unit = bpy.context.scene.unit_settings.scale_length * 100.0
        pts = [obj.matrix_world @ v.co * unit for v in obj.data.vertices]
        lo, hi = [min(p[a] for p in pts) for a in range(3)], [max(p[a] for p in pts) for a in range(3)]
        for a in range(3):
            if abs(hi[a] - lo[a] - row["size"][a]) > 0.2:
                bad.append(f"{row['name']}: size {'xyz'[a]} {hi[a] - lo[a]:.2f}")
        want = {"Base": lo[2], "Top": hi[2], "Centre": (lo[2] + hi[2]) / 2}[row["pivot"]]
        if max(abs(want), abs(lo[0] + hi[0]) / 2, abs(lo[1] + hi[1]) / 2) > 0.2:
            bad.append(f"{row['name']}: pivot off")
        slots = [m.name.split(".")[0] for m in obj.data.materials]
        if not slots or slots[0] != row["mat"]:
            bad.append(f"{row['name']}: slots {slots}")
        if not obj.data.color_attributes or not obj.data.uv_layers:
            bad.append(f"{row['name']}: no vertex colours or UVs")
    print(f"VERIFY {len(rows)} meshes, {len(bad)} problems")
    return bad


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(kc.ROOT, "Art", "Export"))
    ap.add_argument("--only", default="")
    ap.add_argument("--parts", default="")
    ap.add_argument("--sheet", default="")
    ap.add_argument("--bodies", default="")
    ap.add_argument("--view", default="front", choices=("front", "game"))
    ap.add_argument("--cell", type=int, default=420)
    ap.add_argument("--columns", type=int, default=6)
    ap.add_argument("--verify", action="store_true")
    args = ap.parse_args(argv)
    start = time.time()
    os.makedirs(args.out, exist_ok=True)
    rows = kc.read_mesh_list()
    only = {n for n in args.only.split(",") if n}
    chosen = [r for r in mine(rows) if not only or r["name"] in only]
    if args.sheet:
        bad = sheet(args, rows)
    elif args.verify:
        bad = verify(args, chosen)
    else:
        bad = export(args, chosen)
    print(f"ANIMALS finished in {time.time() - start:.0f} s")
    if bad:
        for line in bad:
            print("PROBLEM", line)
        raise SystemExit("the animals have problems")


main()
