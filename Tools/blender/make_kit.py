"""GLOAMDELVE art kit entry point. Builds meshes and icons and writes them to Art/Export.

blender --background --factory-startup --python-exit-code 7 --python make_kit.py -- [options]
  --out DIR        export folder, default Art/Export beside the project
  --group NAME     rooms, props, interactive, halls, kelp, boiler, reef, star, ink, frost, moor, use, stage, hazards3, machines, thrown,
                   critters, fx, wizard, foes, meridian, bloom, icons (repeatable, default all). Hazards and debris belong to interactive.
  --only NAMES     comma separated mesh or icon names
  --sheet DIR      also render contact sheets there: a front view, and a view from the game camera
  --sheet-only     render sheets without exporting
  --poses          with --sheet: also render the bodies put together
  --quick          with --sheet-only: no contact shadows, for a fast look at the shapes
  --verify         read the FBX files back and compare them with the mesh list; builds nothing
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
import kit_creatures  # noqa: E402
import kit_fx  # noqa: E402
import kit_icons  # noqa: E402
import kit_world  # noqa: E402
import kit_world2  # noqa: E402
import kit_world3  # noqa: E402

GROUPS = {
    "rooms": ("Rooms",), "props": ("Props",), "interactive": ("Interactive",), "fx": ("Effect shapes",),
    "halls": ("More for the Drowned Halls",), "kelp": ("Kelp",), "boiler": ("Boiler",), "reef": ("Reef",), "star": ("Star",),
    "ink": ("Ink",), "frost": ("Frost",), "moor": ("The Mooring",), "use": ("Things to use in rooms",), "stage": ("Pieces that make a room",),
    "hazards3": ("Hazards of the new regions",), "machines": ("The Clockwright's machines",),
    "thrown": ("The Wickblade's thrown things", "Lenses that lie on the floor"),
    "critters": ("Small harmless animals",),
    "wizard": ("Wizard",),
    "foes": ("Siltling", "Brass Usher", "Wick Angler", "Chime Tender", "Swellcap", "Glass Heron"),
    "meridian": ("Old Meridian (boss)",), "bloom": ("The Underbloom (boss)",),
}
TRI_LIMIT = 15000


def builder(name):
    for module in (kit_world, kit_world2, kit_world3, kit_creatures, kit_fx):
        fn = getattr(module, name, None)
        if fn:
            return fn
    raise SystemExit(f"no builder for {name}")


def build(row, rays=14):
    kit = kc.Kit(row["name"], row["mat"])
    builder(row["name"])(kit)
    return kit, kit.finish(row["size"], row["pivot"], rays)


def content_mark(obj, hulls, slots):
    """A number for what the mesh looks like. FBX files hold the time of writing, so they cannot be compared."""
    total = hashlib.md5(repr((slots, len(hulls))).encode())
    me = obj.data
    points = [0.0] * (len(me.vertices) * 3)
    me.vertices.foreach_get("co", points)
    total.update(repr([round(x, 2) for x in points]).encode())
    corners = [0] * len(me.loops)
    me.loops.foreach_get("vertex_index", corners)
    total.update(repr(corners).encode())
    flags = [False] * len(me.edges)
    me.edges.foreach_get("use_edge_sharp", flags)
    total.update(repr(flags).encode())
    slot_of = [0] * len(me.polygons)
    me.polygons.foreach_get("material_index", slot_of)
    total.update(repr(slot_of).encode())
    colours = [0.0] * (len(me.loops) * 4)
    me.color_attributes[0].data.foreach_get("color", colours)
    total.update(repr([round(x, 2) for x in colours]).encode())
    places = [0.0] * (len(me.loops) * 2)
    me.uv_layers[0].data.foreach_get("uv", places)
    total.update(repr([round(x, 2) for x in places]).encode())
    return total.hexdigest()


def read_facts(out, file="manifest.json"):
    path = os.path.join(out, file)
    if not os.path.exists(path):
        return {}
    with open(path, encoding="utf-8") as handle:
        return json.load(handle)


def run_group(group, rows, args):
    kc.reset_scene()
    made, facts, bad, before = [], {}, [], read_facts(args.out)
    for row in rows:
        began = time.time()
        kit, obj = build(row, 0 if args.quick else 14)
        tris = len(obj.data.polygons)
        lo, hi = kit.bounds()
        limit = TRI_LIMIT
        note = "; ".join(kit.notes)
        print(f"MESH {row['name']:<22} tris {tris:>5} slots {','.join(kit.mats)} {time.time() - began:.1f} s {note}", flush=True)
        if tris > limit:
            bad.append(f"{row['name']} has {tris} triangles, limit {limit}")
        hulls = kc.add_hulls(obj, row)
        mark = content_mark(obj, hulls, kit.mats)
        path = os.path.join(args.out, row["name"] + ".fbx")
        if not args.sheet_only and (before.get(row["name"], {}).get("mark") != mark or not os.path.exists(path)):
            kc.export_fbx([obj] + hulls, path)
        facts[row["name"]] = dict(tris=tris, slots=kit.mats, hulls=len(hulls), mark=mark,
                                  size=[round(hi[a] - lo[a], 2) for a in range(3)], sill=kc.SILL_DEPTH if kit.sill else 0)
        for hull in hulls:
            bpy.data.objects.remove(hull)
        made.append((row["name"][3:], obj))
    if not args.sheet_only:
        kc.update_manifest(args.out, facts)
    if args.sheet:
        rest = [o.matrix_world.copy() for _, o in made]
        items = [(name, [o]) for name, o in made]
        cols = 3 if len(items) <= 6 else 5
        tag = f"{group}_only" if args.only else group
        kc.contact_sheet(items, os.path.join(args.sheet, f"sheet_{tag}_front.png"), 32, 28, cols)
        for (_, o), m in zip(made, rest):
            o.matrix_world = m
        for o in [o for o in bpy.context.scene.objects if o.type != "MESH"]:
            bpy.data.objects.remove(o)
        # The game camera looks along Unreal +X +Y, which is Blender +X -Y, so it stands at 135 degrees.
        kc.contact_sheet(items, os.path.join(args.sheet, f"sheet_{tag}_game.png"), 135, 52, cols)
    return bad


def run_poses(args, rows):
    """Put the parts of each body together with the joint offsets suggested in kit_creatures.BODIES."""
    by_name = {r["name"]: r for r in rows}
    for tag, yaw, pitch in (("front", 32, 22), ("game", 135, 52)):
        kc.reset_scene()
        items = []
        for body, parts in kit_creatures.BODIES.items():
            objs = []
            for mesh, matrix in parts:
                obj = build(by_name[mesh])[1]
                obj.matrix_world = matrix
                objs.append(obj)
            items.append((body, objs))
        bpy.context.view_layer.update()
        kc.contact_sheet(items, os.path.join(args.sheet, f"sheet_bodies_{tag}.png"), yaw, pitch, 3, 420)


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
        main = bpy.data.objects.get(row["name"])
        hulls = [o for o in bpy.data.objects if o.name.startswith("UCX_" + row["name"] + "_")]
        if main is None:
            bad.append(f"{row['name']}: object missing")
            continue
        unit = bpy.context.scene.unit_settings.scale_length * 100.0
        pts = [main.matrix_world @ v.co * unit for v in main.data.vertices]
        lo = [min(p[a] for p in pts) for a in range(3)]
        hi = [max(p[a] for p in pts) for a in range(3)]
        lo[2] += read_facts(args.out).get(row["name"], {}).get("sill", 0)
        if "Floor" in row["name"]:                              # pebbles and pipes may stand up to 5.5 cm above the ground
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
        want_hulls = {"Solid": 1, "Frame": 3, "Off": 0}[row["collision"]]
        if len(hulls) != want_hulls:
            bad.append(f"{row['name']}: {len(hulls)} hulls, want {want_hulls}")
        if not main.data.color_attributes or not main.data.uv_layers:
            bad.append(f"{row['name']}: no vertex colours or UVs")
    print(f"VERIFY {len(rows)} meshes, {len(bad)} problems")
    return bad


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(kc.ROOT, "Art", "Export"))
    ap.add_argument("--group", action="append", choices=[*GROUPS, "icons"])
    ap.add_argument("--only", default="")
    ap.add_argument("--sheet", default="")
    ap.add_argument("--sheet-only", action="store_true")
    ap.add_argument("--quick", action="store_true")
    ap.add_argument("--poses", action="store_true")
    ap.add_argument("--verify", action="store_true")
    args = ap.parse_args(argv)
    start = time.time()
    os.makedirs(args.out, exist_ok=True)
    if args.sheet:
        os.makedirs(args.sheet, exist_ok=True)
    rows = kc.read_mesh_list()
    only = {n for n in args.only.split(",") if n}
    bad = []
    if args.verify:
        bad = verify(args, [r for r in rows if not only or r["name"] in only])
    elif args.poses:
        if not args.sheet:
            raise SystemExit("--poses needs --sheet")
        run_poses(args, rows)
    else:
        # Four meshes of version one were made again by make_animals.py; those are the ones to keep.
        newer = {n for file in ("manifest_animals.json", "manifest_people.json") for n in read_facts(args.out, file)}
        for group in args.group or [*GROUPS, "icons"]:
            if group == "icons":
                bad += kit_icons.make_icons(args.out, only, args.sheet)
                continue
            chosen = [r for r in rows if r["group"] in GROUPS[group] and (r["name"] in only if only else r["name"] not in newer)]
            if chosen:
                bad += run_group(group, chosen, args)
    print(f"KIT finished in {time.time() - start:.0f} s")
    if bad:
        for line in bad:
            print("PROBLEM", line)
        raise SystemExit("the kit has problems")


main()
