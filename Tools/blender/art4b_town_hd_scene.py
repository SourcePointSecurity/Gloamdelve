"""Puts the finished pieces of Bellglass Town together from their FBX files and takes two pictures: a test that they join, and a pattern for whoever places them.
python Tools/blender_gate.py --limit 900 -- --python Tools/blender/art4b_town_hd_scene.py -- OUT_DIR [light]
"""
import json
import math
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Matrix  # noqa: E402
import kit_common as kc  # noqa: E402
import kit_hd_core as hc  # noqa: E402
import art4b_town_hd_rows as names  # noqa: E402

ARGS = sys.argv[sys.argv.index("--") + 1:]
OUT, LIGHT = ARGS[0], len(ARGS) > 1
FACTS = json.load(open(os.path.join(names.OUT, "manifest_town_hd.json"), encoding="utf-8"))
kc.reset_scene()
MESHES, OBJS = {}, []


def mesh(short):
    name = "SM_Town_" + short
    if LIGHT:
        name = name.replace("_HD", "_HDL")
    if name in MESHES:
        return MESHES[name]
    if name not in FACTS:
        print("missing", name)
        return None
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(names.OUT, name + ".fbx"))
    new = [o for o in bpy.data.objects if o not in before]
    body = [o for o in new if o.type == "MESH" and not o.name.startswith("UCX")][0]
    me = body.data
    me.transform(body.matrix_world)
    co = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get("co", co)
    co = co.reshape(-1, 3)
    size = np.ptp(co, axis=0)
    want = np.array(FACTS[name]["size"])
    k = 10.0 ** round(math.log10(want[2] / size[2]))         # only the unit of the file; light pieces are a little lower or higher than the rich ones
    if abs(k - 1) > 0.001:
        me.transform(Matrix.Scale(k, 4))
    if np.abs(size * k - want)[:2].max() > 0.5 or abs(size[2] * k - want[2]) > 3:
        print("SIZE", name, size * k, want)
    slots = [m.name.split(".")[0] for m in me.materials]
    for m in {m for m in me.materials}:
        m.name = "File_" + m.name                           # otherwise preview() would find the plain material of the file under this name
    for i, s in enumerate(slots):
        me.materials[i] = hc.preview(s)
    for o in new:
        if o is not body:
            bpy.data.objects.remove(o)
    bpy.data.objects.remove(body)
    MESHES[name] = me
    return me


def put(short, x, y, z=0, turn=0):
    me = mesh(short)
    if me:
        o = bpy.data.objects.new(short, me)
        o.matrix_world = Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(turn), 4, "Z")
        bpy.context.scene.collection.objects.link(o)
        OBJS.append(o)


for i in range(4):
    for j in range(4):
        x, y = 400 * i, 400 * j
        square = i in (1, 2) and j in (1, 2)
        kind = ("FloorAlt_HD", "FloorAlt_HD3", "FloorAlt_HD", "FloorAlt_HD2")[(i - 1) * 2 + j - 1] if square else ("FloorPath_HD", "FloorPath_HD2", "FloorPath_HD3")[(i + j) % 3] if i == 3 else ("Floor_HD", "Floor_HD2", "Floor_HD", "Floor_HD3")[(i * 3 + j) % 4]
        put(kind, x, y, 0, 0)
for j, s in enumerate(("Wall_HD", "ShopFront_HD2", "Archway_HD", "WallAlt_HD2")):
    put(s, -220, 400 * j)
for i, s in enumerate(("Wall_HD3", "ShopFront_HD", "WallAlt_HD", "Wall_HD2")):
    put(s, 400 * i, -220, 0, 90)
for i, s in enumerate(("Roofs_HD", "Roofs_HD3", "Roofs_HD2")):
    put(s, 100 + 440 * i, -445, 250, 90)
put("Roofs_HD2", -445, 0, 250, 0)
put("Balcony_HD", -150, 0, 160)
put("Balcony_HD2", 1200, -150, 160, 90)
put("Fountain_HD", 600, 640)
put("TinTree_HD", 180, 180)
put("TinTree_HD3", 960, 240)
put("Light_HD", 60, 420)
put("Light_HD2", 700, -60, 0, 90)
put("Light_HD3", 1080, 900)
put("Big_HD", 240, 1200)
put("Big_HD2", 1240, 420, 0, 90)
put("Pillar_HD", 380, 60)
put("Pillar_HD2", 60, 1060)
put("BellPost_HD", 860, 1150)
put("Low_HD", 1050, 1300)
put("Tall_HD3", 100, 660)
put("Tall_HD", 620, 1330)
put("Clutter_HD", 420, 960, 0, 40)
put("Clutter_HD2", 940, 560, 0, 10)
put("Breakable_HD", 420, 1380)
put("Breakable_HD3", 1330, 1050, 0, 30)
put("WallLow_HD", 1390, 800)
put("WallLow_HD2", 1390, 1200)
put("ClothesLine_HD2", 0, 560, 0, 0)
warm = [((72, 420, 176), 2.5e6, 12, (1, 0.62, 0.28)), ((712, -48, 176), 2.5e6, 12, (1, 0.62, 0.28)), ((1092, 900, 176), 2e6, 12, (0.45, 0.95, 0.80))]
tail = "_light" if LIGHT else ""
hc.shot(OBJS, os.path.join(OUT, f"scene_far{tail}.png"), 45, 50, 960, 640, 40, warm=warm)
hc.shot(OBJS, os.path.join(OUT, f"scene_low{tail}.png"), 38, 24, 960, 640, 40, warm=warm)
print("SCENE DONE", flush=True)
