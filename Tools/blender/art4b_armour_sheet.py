"""Whole figures and contact sheets of the armour, from the exported files: what is seen is what the game gets.

  art4b_armour.py -- sets <folder> heroes [pose] [light|rich]    five classes in light, middle and heavy armour, one picture per class
  art4b_armour.py -- sets <folder> sheet                         Docs/ArtSheets/art4b_armour.jpg out of the pictures in the folder
  art4b_armour.py -- sets <folder> cells <kind>                  the pieces of a kind, three grades each
"""
import os
import time
import traceback

import art4b_armour_kit as A
from art4b_armour_kit import H, bpy, kc, np

M = None
OUTFITS = [                                                     # head, shoulder, chest, glove, boot, belt, back, lantern and the grade
    ("Light", 0, "ReadingHood Rope Quilted Waxed Felt Rope CloakTorn Storm"),
    ("Light", 1, "StormHat Pages Oilcloth Wire Gullfoot Books CloakStar Jar"),
    ("Light", 2, "MothMask Feather Usher Feather Gullfoot Vials CloakFeather Star"),
    ("Middle", 0, "NetCoif Floats Net Linesman Wader Tools Bedroll Candles"),
    ("Middle", 1, "GullVisor Lames Scale Scale Scale Bells Fins Nautilus"),
    ("Middle", 2, "DiverCowl Dial Harness WristDial Spring Keys Quiver Orrery"),
    ("Heavy", 0, "BarnacleHelm Anchor Lames Hauler Lead LeadWeights CloakLong Bell"),
    ("Heavy", 1, "BellHelm Bell Ribs Fluke Greave Gauge TwinTanks Bullseye"),
    ("Heavy", 2, "DomeHelm Fluted Dial Piston Boiler Gauge Boiler Orrery"),
    ("Heavy", 2, "LanternHelm Porthole Boiler Hauler Boiler LeadWeights CloakLong Bell"),
    ("Light", 1, "WickCap Candle Usher Waxed Felt Charts CloakHalf Candles"),
    ("Light", 2, "OrreryHat Pages Oilcloth Wire Felt Books CloakStar Star"),
    ("Middle", 2, "PortHelm Nautilus Net Reel Cork Pouches Buoys Nautilus"),
    ("Light", 2, "PorcelainMask Feather Quilted Feather Gullfoot Bells CloakLong Jar"),
    ("Middle", 1, "NetCoif Floats Scale Linesman Buckle Pouches ChartRack Storm"),
]
WHO = ("Wizard", "Bellwarden", "Harrier", "Wickblade", "Clockwright")
KINDS = ("Head", "Shoulder", "Chest", "Glove", "Boot", "Belt", "Back", "Lantern")


def load(name):
    """One exported mesh, its slots in our preview colours."""
    before = set(bpy.data.objects)
    known = set(bpy.data.materials)
    bpy.ops.import_scene.fbx(filepath=os.path.join(A.OUT, name + ".fbx"))
    o = next(x for x in bpy.data.objects if x not in before and x.type == "MESH")
    for m in list(bpy.data.materials):                          # the file brings bare materials of the same names: out of the way with them
        if m not in known:
            m.name = "file_" + m.name
    for i, m in enumerate(o.data.materials):
        o.data.materials[i] = H.preview(m.name.replace("file_", "").split(".")[0])
    a = next((c for c in o.data.color_attributes), None)
    if a is not None:
        a.name = "Col"
    o.data.transform(o.matrix_world)
    return o


def dress(who, outfit, spot, pose, rich):
    weight, grade, text = outfit
    b = M.hero(who, pose)
    M.SPOT[b.name] = spot
    names = [k + n for k, n in zip(KINDS, text.split())]
    names += ["Hand" + dict(Light="Strap", Middle="Plate", Heavy="Knuckles")[weight], "Foot" + dict(Light="Strap", Middle="Plate", Heavy="Sole")[weight]]
    for n in names:
        if who == "Wizard" and n.startswith("Boot"):            # the robe hides his shins; the game leaves them out too
            continue
        try:
            o = load("SM_Gear%s_%s%s" % (n, A.GRADES[grade], "_HD" if rich else ""))
        except Exception:
            print("NOT THERE", n, grade)
            continue
        M.SPOT[M.put(o, who, n, pose).name] = spot
        if M.ROWS[n]["bone"].endswith("_l"):
            M.SPOT[M.put(o, who, n, pose, side=-1).name] = spot
        bpy.data.objects.remove(o)


def heroes(folder, pose="stance", rich="rich", first="0", views="game,front,back", classes=None):
    for i, who in enumerate(classes.split(",") if classes else WHO):
        t = time.time()
        M.clear()
        M.SPOT.clear()
        k = (WHO.index(who) + int(first)) % 5
        for j, row in enumerate((k % 3 + 0, 3 + k % 3, 6 + k % 4, 10 + k)):                          # a light, a middle, a heavy one and one more
            dress(who, OUTFITS[row], (j, 84), pose, rich == "rich")
        for v in views.split(","):
            yaw, pitch = dict(game=(24, 52), front=(14, 6), back=(200, 40))[v]
            M.picture(os.path.join(folder, "set_%s_%s_%s.png" % (who, pose, v)), 960, 620, 32, yaw, pitch)
        print("SET %s %.1f s" % (who, time.time() - t), flush=True)


def cells(folder, kind):
    """Every piece of a kind by itself: three grades side by side, as the game's camera sees it."""
    names = [n for n in M.ROWS if M.ROWS[n].get("kind", "Head") == kind]
    M.clear()
    for n in names:
        path = os.path.join(folder, "cell_%s.png" % n)
        M.clear()
        M.SPOT.clear()
        wide = 0
        for g in range(3):
            o = load("SM_Gear%s_%s_HD" % (n, A.GRADES[g]))
            if kind in ("Glove", "Boot"):
                o.data.transform(__import__("mathutils").Matrix.Rotation(np.pi, 4, "X"))
            wide = max(wide, o.dimensions.x * 1.12, o.dimensions.y * 0.6)
            M.SPOT[o.name] = (g, wide)
        for key in M.SPOT:
            M.SPOT[key] = (M.SPOT[key][0], wide)
        M.picture(path, 450, 170, 24, 200 if kind == "Back" else 24, 38)
        print("CELL", n, flush=True)


def sheet(folder):
    """All cells and the five figures on one page."""
    names = [n for n in M.ROWS if os.path.exists(os.path.join(folder, "cell_%s.png" % n))]
    tops = [os.path.join(folder, "set_%s_stance_game.png" % w) for w in WHO]

    def read(f):
        img = bpy.data.images.load(f)
        w, h = img.size
        a = np.zeros(w * h * 4, np.float32)
        img.pixels.foreach_get(a)
        bpy.data.images.remove(img)
        return a.reshape(h, w, 4)[..., :3]
    width = 450 * 6
    rows = []
    line = [read(f) for f in tops if os.path.exists(f)]
    if line:
        page = np.concatenate([x[::1, ::1] for x in line], 1)
        k = width / page.shape[1]
        hh = int(page.shape[0] * k)
        yi, xi = (np.arange(hh) / k).astype(int), (np.arange(width) / k).astype(int)
        rows.append(page[yi][:, xi])
    for i in range(0, len(names), 6):
        part = [read(os.path.join(folder, "cell_%s.png" % n)) for n in names[i:i + 6]]
        part += [np.zeros_like(part[0])] * (6 - len(part))
        rows.append(np.concatenate(part, 1))
        print("ROW", i // 6 + 1, ", ".join(names[i:i + 6]))
    page = np.concatenate(rows[::-1], 0)
    img = bpy.data.images.new("sheet", page.shape[1], page.shape[0])
    img.pixels.foreach_set(np.concatenate([page, np.ones((*page.shape[:2], 1), np.float32)], 2).ravel())
    s = bpy.context.scene
    s.render.image_settings.file_format = "JPEG"
    s.render.image_settings.color_mode = "RGB"
    s.render.image_settings.quality = 88
    s.view_settings.view_transform = "Standard"
    img.save_render(os.path.join(kc.ROOT, "Docs", "ArtSheets", "art4b_armour.jpg"), scene=s)
    print("sheet", page.shape)


def run(main, folder, what="heroes", *rest):
    global M
    M = main
    os.makedirs(folder, exist_ok=True)
    try:
        dict(heroes=heroes, cells=cells, sheet=sheet)[what](folder, *rest)
    except Exception:
        traceback.print_exc()
