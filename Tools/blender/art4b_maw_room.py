"""The Sleeper: a room put together from the EXPORTED files, to see whether variants join and whether rich and light versions look alike.

python Tools\\blender_gate.py --limit 900 -- --python Tools\\blender\\art4b_maw_room.py -- --to DIR [--light] [--samples 32]
"""
import argparse
import math
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
from mathutils import Matrix  # noqa: E402
import art4b_maw_rows as names  # noqa: E402
import kit_common as kc  # noqa: E402
import kit_hd_core as hc  # noqa: E402

W, A, F = "Wall_HD", "WallAlt_HD", "Floor_HD"
# name, x, y, turn. Walls face +X (turn 0) and +Y (turn 90); the camera looks from +X +Y.
PLAN = [(W, -600, -400, 0), (A + "3", -600, 0, 0), (W + "3", -600, 400, 0), (A, -600, 800, 0),
        (W + "2", -400, -600, 90), (A + "2", 0, -600, 90), (W, 400, -600, 90), (W + "3", 800, -600, 90),
        ("Pillar_HD", -590, -590, 0), ("Pillar_HD2", 200, 200, 0), ("Pillar_HD3", 200, -200, 0),
        ("WallLow_HD", 1000, -400, 0), ("WallLow_HD2", 1000, 0, 0), ("WallLow_HD3", 1000, 400, 0),
        ("Light_HD", -520, 200, 0), ("Light_HD2", 200, -520, 90), ("Big_HD3", -420, -420, 40), ("PearlNest_HD", 620, -430, 0), ("Tall_HD2", -540, 580, 0), ("Low_HD2", 560, 540, 0),
        ("SleepingEye_HD", -330, 330, 0), ("LightPods_HD", 640, 60, 0), ("Clutter_HD2", 330, 420, 0), ("Breakable_HD3", 60, 640, 0), ("Tall_HD3", 880, -520, 0)]
FLOORS = [[F, "FloorAlt_HD", F + "2", F], [F + "2", F, "FloorPath_HD", "FloorPath_HD2"], [F + "3", F + "2", F, "FloorAlt_HD2"], [F, "FloorAlt_HD3", F + "2", F]]


def main():
    argv = sys.argv[sys.argv.index("--") + 1:]
    ap = argparse.ArgumentParser()
    ap.add_argument("--to", required=True)
    ap.add_argument("--light", action="store_true")
    ap.add_argument("--samples", type=int, default=32)
    args = ap.parse_args(argv)
    kc.reset_scene()
    plan = list(PLAN)
    for i, row in enumerate(FLOORS):
        for j, n in enumerate(row):
            plan.append((n, -400 + 400 * i, -400 + 400 * j, 0))   # paths run along their own +X or +Y as made
    known, objs, looks = {}, [], {}
    for n, x, y, turn in plan:
        name = "SM_Maw_" + (n.replace("_HD", "_HDL") if args.light else n)
        if name not in known:
            before = set(bpy.data.objects)
            bpy.ops.import_scene.fbx(filepath=os.path.join(names.OUT, name + ".fbx"))
            new = [o for o in bpy.data.objects if o not in before]
            o = next(o for o in new if o.type == "MESH" and not o.name.startswith("UCX"))
            o.data.transform(o.matrix_world)
            for s in o.material_slots:
                slot = s.material.name.split(".")[0]
                if not slot.startswith("import "):
                    if "Preview " + slot not in looks:
                        s.material.name = "import " + slot      # the file's own bare material must not be taken for ours
                        looks["Preview " + slot] = hc.preview(slot)
                    s.material = looks["Preview " + slot]
            known[name] = o.data
            print("ROOM", name, [round(d, 1) for d in o.dimensions], [a.name for a in o.data.color_attributes])
            for q in new:
                bpy.data.objects.remove(q)
        o = bpy.data.objects.new(f"{name}_{len(objs)}", known[name])
        o.matrix_world = Matrix.Translation((x, y, 0)) @ Matrix.Rotation(math.radians(turn), 4, "Z")
        bpy.context.scene.collection.objects.link(o)
        objs.append(o)
    bpy.context.view_layer.update()
    os.makedirs(args.to, exist_ok=True)
    warm = [((-480, 180, 190), 1.1e6, 30, (1, 0.72, 0.38)), ((200, -480, 210), 1.1e6, 30, (1, 0.72, 0.38)), ((640, 60, 150), 0.8e6, 30, (1, 0.72, 0.38))]
    hc.shot(objs, os.path.join(args.to, "room_light.png" if args.light else "room.png"), 45, 50, 960, 720, args.samples, warm=warm)
    print("ROOM DONE", len(objs))


main()
