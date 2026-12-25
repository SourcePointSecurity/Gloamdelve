"""GLOAMDELVE: forty kinds of weapon and twenty off-hands in three grades of richness, and as many brothers of each as wanted.

python Tools/blender_gate.py --limit 900 -- --python Tools/blender/art4b_weapons.py -- [options]
  --only WORDS     kinds, comma separated: whole names, or a class (Wizard, Bellwarden, Harrier, Wickblade, Clockwright, Off)
  --grade WORDS    Plain, Fine, Wondrous (default all)
  --seeds 1        numbers of the brothers: 1, or 2-9, or 3,7,20. Seed 1 is the hand-picked one and has no number in its name;
                   the others are called SM_Held<Kind>_<Grade>_s07
  --motif NAME     other ornament: wave, ray, fin, flame, feather, kelp, scroll (default: the one of the kind; brothers draw one)
  --sheet PATH     picture of what was made (jpg or png); --view front,game,top (%v in the path); --cols N; --rows N (%p in the path); --cell 240x300; --same CM (one scale for all)
  --lod hd,lt      which versions. HD: <name>_HD. LT: <name>, at most 8000 triangles, with the shading normals of the rich one
  --dry            no export
  --quick          no contact shadows
  --skin RARITY    pictures only: put the metal and light of that rarity on everything
  --jobs FILE      (alone) a file with one order of options a line, all done by one Blender
  --files          pictures out of the finished files instead of drawing everything anew
  --missing        leave out what is there already and younger than its script: goes on where a stopped run ended
  --verify         read the files back and compare them with the manifest
"""
import argparse
import json
import math
import os
import sys
import time

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import numpy as np  # noqa: E402
import kit_common as kc  # noqa: E402
from art4b_weapons_kit import GRADES, I4, MOTIFS, RX, RY, RZ, SKIN, T, WKit, Matrix, Vector, look, sheet  # noqa: E402
import art4b_weapons_a as part_a  # noqa: E402

CLASSES = {"Wizard": part_a.WIZARD, "Bellwarden": part_a.BELLWARDEN}
try:
    import art4b_weapons_b as part_b  # noqa: E402
    CLASSES.update(Harrier=part_b.HARRIER, Wickblade=part_b.WICKBLADE, Clockwright=part_b.CLOCKWRIGHT)
    import art4b_weapons_off as part_off  # noqa: E402
    CLASSES.update(Off=part_off.OFFHANDS)
except ModuleNotFoundError as missing:
    print("part not there yet:", missing)

OUT = os.path.join(kc.ROOT, "Art", "Export5", "Weapons")
LIMIT = 7800

# kind: (main slot, motif, place on the body, hands, stand-in shape, what it is)
KINDS = {
    "TideCrook": ("Wood", "wave", "RightHand", "Staff", "Tube", "driftwood that bends over like a breaking wave, a drop of light in its curl"),
    "OrreryStaff": ("Brass", "ray", "RightHand", "Staff", "Tube", "staff with an armillary sphere, small worlds on arms of wire"),
    "LanternPole": ("Wood", "scroll", "RightHand", "Staff", "Tube", "pole with a wrought davit and a ship's lantern on a chain"),
    "CagedMoon": ("Brass", "feather", "RightHand", "Staff", "Ball", "short sceptre, a pitted moon behind bars"),
    "ChainedAlmanac": ("Cloth", "kelp", "RightHand", "Staff", "Box", "rod with an open floating book on four chains"),
    "QuillWand": ("Bone", "feather", "RightHand", "Staff", "Box", "pen as long as an arm, ink glass at the hand"),
    "LensWand": ("Brass", "ray", "RightHand", "Staff", "Tube", "rail with glasses in a row, each smaller than the last"),
    "NautilusStaff": ("Shell", "fin", "RightHand", "Staff", "Tube", "staff with a shell grown round its own light"),
    "WardenOar": ("Wood", "wave", "RightHand", "Maul", "Box", "oar with a blade shod in metal"),
    "TollPole": ("Brass", "scroll", "RightHand", "Maul", "Tube", "pole with a yoke, a bell on one side and a weight on the other"),
    "GrapnelAnchor": ("Steel", "fin", "RightHand", "Maul", "Tube", "grapnel with four palms on a long shaft"),
    "PileMaul": ("Steel", "ray", "RightHand", "Maul", "Box", "square pile driver, its face runs on four springs"),
    "BollardClub": ("Steel", "kelp", "RightHand", "Maul", "Tube", "mooring post with horns and cable"),
    "RudderCleaver": ("Wood", "wave", "RightHand", "Maul", "Box", "rudder of boards with a steel edge"),
    "CapstanMaul": ("Wood", "flame", "RightHand", "Maul", "Tube", "capstan drum with its bars standing out like a star"),
    "GongStaff": ("Brass", "flame", "RightHand", "Maul", "Tube", "gong in an open frame, beater clipped to the shaft"),
    "RibBow": ("Bone", "fin", "LeftHand", "Bow", "Box", "bow of two ribs with a fish's tail at each end"),
    "HarpBow": ("Wood", "scroll", "LeftHand", "Bow", "Box", "tall uneven bow with a harp's strings"),
    "JawArbalest": ("Steel", "flame", "RightHand", "Gun", "Box", "heavy crossbow, its prod a jaw with teeth, wound by a windlass"),
    "RatchetRepeater": ("Wood", "ray", "RightHand", "Gun", "Box", "small crossbow with an upright magazine and a lever"),
    "ReelLancer": ("Steel", "wave", "RightHand", "Gun", "Box", "harpoon gun with a great line reel and a three-pronged head"),
    "FloatSling": ("Wood", "kelp", "RightHand", "Tool", "Tube", "staff sling, a glass float in its cradle"),
    "EelWhip": ("Leather", "fin", "RightHand", "Tool", "Tube", "whip of joints that hangs in coils, a lamp or barb at its end"),
    "BellmouthGun": ("Brass", "feather", "RightHand", "Gun", "Cone", "short flare gun with a mouth like a bell"),
    "CandleSword": ("Steel", "flame", "RightHand", "Knives", "Box", "waved blade out of a drip pan with burning candles"),
    "TideSickle": ("Steel", "wave", "RightHand", "Knives", "Box", "sickle whose blade is nearly a full moon"),
    "StevedoreHook": ("Steel", "scroll", "RightHand", "Knives", "Box", "docker's hook, its shank between the fingers, with a guard"),
    "WickFan": ("Steel", "feather", "RightHand", "Knives", "Box", "folding fan with nine blades"),
    "TrimmerShears": ("Steel", "scroll", "RightHand", "Knives", "Box", "wick trimmer, two blades half open with the snuff box"),
    "TallowPunch": ("Steel", "ray", "RightHand", "Knives", "Box", "punch blade before the fist, running with wax"),
    "SawfishBlade": ("Bone", "fin", "RightHand", "Knives", "Box", "saw of a sawfish on a hilt"),
    "HaloRing": ("Brass", "flame", "RightHand", "Knives", "Tube", "ring blade held by a bar, candles on its rim"),
    "JawWrench": ("Steel", "scroll", "RightHand", "Tool", "Box", "adjustable wrench as long as an arm"),
    "SprocketSaw": ("Steel", "flame", "RightHand", "Tool", "Tube", "round saw driven by a chain along the handle"),
    "CoilRod": ("Brass", "ray", "RightHand", "Tool", "Tube", "copper coil on a pillar of insulators under a ring"),
    "WardCleaver": ("Steel", "scroll", "RightHand", "Tool", "Box", "broad blade cut like the wards of a lock"),
    "SpringGlove": ("Brass", "ray", "RightHand", "Tool", "Box", "gauntlet that throws a second fist on a spring"),
    "DrumRiveter": ("Steel", "flame", "RightHand", "Gun", "Box", "rivet gun with a turning drum and a boiler"),
    "PendulumMace": ("Brass", "ray", "RightHand", "Tool", "Tube", "clock pendulum of five rods with a heavy bob"),
    "AugerDrill": ("Steel", "wave", "RightHand", "Gun", "Cone", "hand drill with an auger as long as a forearm"),
    # off-hands: place, hands Count (they do not change the pose)
    "PocketOrrery": ("Brass", "ray", "LeftPalm", "Count", "Ball", "table orrery that turns over the palm"),
    "BottledStorm": ("Glass", "wave", "LeftPalm", "Count", "Tube", "jar with a storm in it"),
    "TideMirror": ("Shell", "kelp", "LeftPalm", "Count", "Box", "hand mirror in a frame of shell"),
    "Astrolabe": ("Brass", "ray", "LeftPalm", "Count", "Tube", "disc with rete, rule and ring"),
    "PortholeShield": ("Brass", "wave", "Forearm", "Count", "Tube", "round shield that was a ship's window"),
    "HullShield": ("Wood", "wave", "Shoulder", "Count", "Box", "shield of planks with a keel, the bow of a boat"),
    "ScallopShield": ("Shell", "fin", "Forearm", "Count", "Tube", "great scallop with a metal hinge"),
    "HandBell": ("Brass", "scroll", "LeftHand", "Count", "Cone", "bell with a grip, held mouth up or down"),
    "BoltCase": ("Leather", "feather", "Back", "Count", "Box", "flat case with nine bolts"),
    "FloatNet": ("Linen", "kelp", "Hip", "Count", "Ball", "net with glass floats at the belt"),
    "Spyglass": ("Brass", "scroll", "Hip", "Count", "Tube", "three-draw spyglass in its strap"),
    "SignalFlags": ("Cloth", "feather", "Back", "Count", "Box", "three signal flags in a holder"),
    "Censer": ("Brass", "flame", "Side", "Count", "Tube", "pierced censer on three chains"),
    "MatchBandolier": ("Leather", "flame", "Breast", "Count", "Box", "strap with great matches and wax vials"),
    "SnufferCone": ("Brass", "scroll", "LeftHand", "Count", "Cone", "candle snuffer with a long handle"),
    "MirrorBuckler": ("Steel", "ray", "Forearm", "Count", "Tube", "small buckler with a mirror in eight facets"),
    "BoilerPack": ("Brass", "scroll", "Pack", "Count", "Tube", "boiler with a chimney, gauge and pipes"),
    "HelperArm": ("Steel", "scroll", "Pack", "Count", "Box", "folded third arm with a claw"),
    "Metronome": ("Wood", "ray", "LeftPalm", "Count", "Cone", "clockwork beat in a wooden tower"),
    "CogBuckler": ("Brass", "flame", "Forearm", "Count", "Tube", "buckler of cogs that turn into each other"),
}
# Where the middle of an off-hand lies as seen from its place on the body, as FHeldRow::Shift reads it. Weapons: always 0.
SHIFT = {"PocketOrrery": (2, 4, 4), "BottledStorm": (2, 4, 3), "TideMirror": (0, 0, 2), "Astrolabe": (2, 4, 4), "Metronome": (2, 4, 2), "HullShield": (12, 0, -4), "PortholeShield": (8, 0, 0),
         "ScallopShield": (8, 0, 0), "MirrorBuckler": (8, 0, 0), "CogBuckler": (8, 0, 0), "BoltCase": (12, 0, 2), "SignalFlags": (12, 0, 2), "FloatNet": (9, 0, -9), "Spyglass": (8, 0, -9)}


FACING = ("GongStaff", "FloatSling", "ChainedAlmanac")


def drawer(kind):
    for name, group in CLASSES.items():
        if kind in group:
            return name, group[kind]
    return None, None


def build(kind, rich, hi, seed, motif, rays):
    main, own, *_ = KINDS[kind]
    k = WKit(kind, main, hi, rich, own, seed)
    if motif:
        k.motif = motif
    elif seed != 1:
        k.motif = k.dice("motif").choice((own, own) + MOTIFS)
    drawer(kind)[1](k)
    if seed != 1:
        k.brother(KINDS[kind][3])
    name = "SM_Held%s_%s" % (kind, GRADES[rich]) + ("" if seed == 1 else "_s%02d" % seed) + ("_HD" if hi else "")
    if not hi:
        fewer(k)
    used = sorted(set(k.fm))                                  # a first slot that nothing uses would be an empty one in Unreal
    k.mats, k.fm = [k.mats[i] for i in used], [used.index(i) for i in k.fm]
    k.name = name
    return k, k.finish(None, "Centre", rays)


LIKE = {"Ink": ("Slate",), "Rust": ("Steel", "Brass"), "Paper": ("Linen", "Shell", "Bone"), "Slate": ("Steel",), "Crystal": ("Ice", "Glass"), "Ice": ("Glass",), "Linen": ("Bone", "Shell", "Leather"), "Bone": ("Shell",),
        "Heart_Plain": ("Amber",), "Amber": ("Heart_Plain",), "Cloth": ("Leather",), "Water": ("Glass",), "Starstone": ("Slate",), "Basalt": ("Slate",), "Wood": ("Leather",)}


def fewer(k, most=6):
    """The light version draws with few materials: the least used ones give way to one that is like them."""
    while len(set(k.fm)) > most:
        have = {}
        for i in k.fm:
            have[k.mats[i]] = have.get(k.mats[i], 0) + 1
        for name in sorted(have, key=lambda x: have[x] + (10**6 if x == "Wood" else 0)):
            other = next((x for x in LIKE.get(name, ()) if x in have), None)
            if other and name != k.mats[0]:
                a, b = k.mats.index(name), k.mats.index(other)
                k.fm = [b if i == a else i for i in k.fm]
                break
        else:
            return


def lighter(obj, rich_obj):
    """At most LIMIT triangles, and the shading of the rich piece on them."""
    if len(obj.data.polygons) > LIMIT:
        thin = obj.modifiers.new("thin", "DECIMATE")
        thin.ratio = LIMIT / len(obj.data.polygons)
    if rich_obj is not None:
        give = obj.modifiers.new("normals", "DATA_TRANSFER")
        give.object = rich_obj
        give.use_loop_data = True
        give.data_types_loops = {"CUSTOM_NORMAL"}
        give.loop_mapping = "NEAREST_POLYNOR"
        give.use_max_distance, give.max_distance = True, 0.5
    graph = bpy.context.evaluated_depsgraph_get()
    bpy.context.view_layer.update()
    me = bpy.data.meshes.new_from_object(obj.evaluated_get(graph), depsgraph=graph)
    old = obj.data
    obj.modifiers.clear()
    obj.data = me
    bpy.data.meshes.remove(old)
    me.validate()                                             # doubled faces would vanish on the way into Unreal
    if rich_obj is not None:                                  # where the rich piece says something quite different, trust the light one
        n = len(me.loops)
        got, own = np.zeros(n * 3, np.float32), np.zeros(len(me.polygons) * 3, np.float32)
        me.corner_normals.foreach_get("vector", got)
        me.polygon_normals.foreach_get("vector", own)
        total = np.zeros(len(me.polygons), np.int32)
        me.polygons.foreach_get("loop_total", total)
        face = np.repeat(own.reshape(-1, 3), total, axis=0)
        got = got.reshape(-1, 3)
        wrong = (got * face).sum(1) < 0.35
        got[wrong] = face[wrong]
        me.normals_split_custom_set([tuple(float(x) for x in v) for v in got])
    return obj


def part_list(kind):
    """Each class keeps a list of its own while it is made, so that two runs do not write into one; merge() joins them."""
    return "manifest_weapons_%s.part" % drawer(kind)[0]


def merge():
    parts = [os.path.join(OUT, f) for f in sorted(os.listdir(OUT)) if f.startswith("manifest_weapons_") and f.endswith(".part")]
    for path in parts:
        with open(path, encoding="utf-8") as handle:
            kc.update_manifest(OUT, json.load(handle), "manifest_weapons.json")


def ready(name, lods, kind):
    """Both versions are there, are listed, and are younger than the script that draws them."""
    module = {"Wizard": part_a, "Bellwarden": part_a, "Off": part_off}.get(drawer(kind)[0]) or part_b
    born = max(os.path.getmtime(module.__file__), os.path.getmtime(sys.modules["art4b_weapons_kit"].__file__))
    try:
        with open(os.path.join(OUT, part_list(kind)), encoding="utf-8") as handle:
            listed = json.load(handle)
    except (OSError, ValueError):
        return False
    for lod in lods:
        full = name + ("_HD" if lod == "hd" else "")
        path = os.path.join(OUT, full + ".fbx")
        if full not in listed or not os.path.exists(path) or os.path.getmtime(path) < born:
            return False
    return True


def fetch(name):
    """A finished piece from its file, with the materials of the pictures."""
    path = os.path.join(OUT, name + ".fbx")
    if not os.path.exists(path):
        print("PROBLEM no file", name)
        return None
    was = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    bpy.context.view_layer.update()
    o = next(x for x in bpy.data.objects if x not in was)
    o.data.transform(Matrix.Scale(bpy.context.scene.unit_settings.scale_length * 100.0, 4) @ o.matrix_world)
    o.matrix_world = I4
    o.name = name
    names = [m.name.split(".")[0] for m in o.data.materials]
    for i, m in enumerate(o.data.materials):                  # out of the way, or look() would take it for its own
        m.name = "file " + names[i]
    for i, n in enumerate(names):
        o.data.materials[i] = look(n)
    print("FILE", name, len(o.data.polygons), flush=True)
    return o


def pose_for(view):
    def pose(o):
        kind = o.name.split("_")[1][4:]
        hands, where = KINDS[kind][3], KINDS[kind][2]
        if view == "game":                                    # as a hero holds it, seen from the camera of the game
            if hands in ("Staff", "Maul", "Tool", "Knives"):  # walks across the picture, the weapon leaning forward
                return RZ(-60 if kind not in FACING else -130) @ RY(46)
            return RZ(-60) if hands in ("Bow", "Gun") else RZ(20)
        if kind == "GongStaff":                               # the face that looks up, as the game sees it
            return RY(38) @ RZ(-114)
        if kind in FACING:                                    # flat towards the knuckles, not towards the side
            return RY(38) @ RZ(-62)
        if hands in ("Staff", "Maul", "Tool", "Knives"):
            return RY(38) @ RZ(8)
        if hands == "Bow":
            return RY(16) @ RZ(8)
        if hands == "Gun":
            return RY(-14) @ RZ(16)
        return RZ(-50)
    return pose


def numbers(text):
    out = []
    for bit in text.split(","):
        a, _, b = bit.partition("-")
        out += list(range(int(a), int(b or a) + 1))
    return out


def main(argv=None):
    argv = argv if argv is not None else sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    if argv[:1] == ["--jobs"]:                                # one Blender for a list of orders, one a line
        with open(argv[1], encoding="utf-8") as handle:
            lines = [line.split() for line in handle if line.strip() and not line.startswith("#")]
        for line in lines:
            try:
                main(line)
            except Exception:
                import traceback
                traceback.print_exc()
                print("PROBLEM with order", line, flush=True)
        return
    ap = argparse.ArgumentParser()
    for flag, usual in (("--only", ""), ("--grade", ""), ("--seeds", "1"), ("--motif", ""), ("--sheet", ""), ("--view", "front"), ("--cell", "240x300"), ("--lod", "hd,lt"), ("--skin", "")):
        ap.add_argument(flag, default=usual)
    ap.add_argument("--cols", type=int, default=0)
    ap.add_argument("--rows", type=int, default=0)
    ap.add_argument("--same", type=float, default=0)
    ap.add_argument("--samples", type=int, default=32)
    for flag in ("--dry", "--quick", "--verify", "--light", "--missing", "--files"):
        ap.add_argument(flag, action="store_true")
    args = ap.parse_args(argv)
    os.makedirs(OUT, exist_ok=True)
    if args.verify:
        return verify()
    words = [w for w in args.only.split(",") if w]
    kinds = [k for name, group in CLASSES.items() for k in group if not words or k in words or name in words]
    grades = [i for i, g in enumerate(GRADES) if not args.grade or g in args.grade.split(",")]
    lods = args.lod.split(",")
    began, facts, shown, bad = time.time(), {}, [], []
    if args.missing and args.sheet and os.path.exists(args.sheet.replace("%p", "1").replace("%v", args.view.split(",")[0])):
        print("picture is there:", args.sheet, flush=True)
        return
    kc.reset_scene()
    if args.files:
        for kind in kinds:
            for seed in numbers(args.seeds):
                for rich in grades:
                    o = fetch("SM_Held%s_%s" % (kind, GRADES[rich]) + ("" if seed == 1 else "_s%02d" % seed) + ("" if args.light else "_HD"))
                    if o:
                        shown.append((o.name[7:].replace("_HD", ""), o))
        kinds = []
    for kind in kinds:
        for seed in numbers(args.seeds):
            for rich in grades:
                if args.missing and ready("SM_Held%s_%s" % (kind, GRADES[rich]) + ("" if seed == 1 else "_s%02d" % seed), lods, kind):
                    continue
                rich_obj = None
                for lod in ("hd", "lt"):
                    if lod not in lods:
                        continue
                    t0 = time.time()
                    try:
                        k, obj = build(kind, rich, lod == "hd", seed, args.motif, 0 if args.quick else 7)
                    except Exception:
                        import traceback
                        traceback.print_exc()
                        print("PROBLEM", kind, GRADES[rich], lod, flush=True)
                        bad.append("%s %s %s" % (kind, GRADES[rich], lod))
                        continue
                    drawn = len(obj.data.polygons)
                    if lod == "lt":
                        lighter(obj, rich_obj)
                    P = np.array([v.co[:] for v in obj.data.vertices])
                    lo, hh = P.min(0), P.max(0)
                    tris = len(obj.data.polygons)
                    print("MESH %-38s tris %6d%s size %s slots %s %.1f s" % (k.name, tris, "" if tris == drawn else " of %d" % drawn, [round(float(x), 1) for x in hh - lo], ",".join(k.mats), time.time() - t0), flush=True)
                    main_, motif, where, hands, standin, what = KINDS[kind]
                    turn = lambda p: [round(float(p[0]), 1), round(-float(p[1]), 1), round(float(p[2]), 1)]      # Blender's y points the other way
                    far = [round(float(max(abs(lo[a]), abs(hh[a]))), 1) for a in range(3)]
                    fact = dict(tris=tris, slots=[m.name for m in obj.data.materials], old=k.name.replace("_HD", ""), kind=kind, grade=GRADES[rich], seed=seed, motif=k.motif, **{"class": drawer(kind)[0]}, pivot="Grip" if kind not in SHIFT else "Centre",
                                collision="Off", hulls=0, standin=standin, mat=main_, low=[round(float(x), 2) for x in lo], high=[round(float(x), 2) for x in hh],
                                size=[round(float(x), 1) for x in hh - lo], reach=far, where=where, hands=hands, shift=list(SHIFT.get(kind, (0, 0, 0))),
                                sockets={key: turn(p) for key, p in k.facts.items()}, nanite=lod == "hd")
                    if not args.dry:
                        path = os.path.join(OUT, k.name + ".fbx")
                        kc.export_fbx([obj], path)
                        fact["bytes"] = os.path.getsize(path)
                        facts[k.name] = fact
                    show = args.sheet and lod == ("hd" if "hd" in lods and not args.light else "lt")
                    if show:
                        shown.append((k.name[7:].replace("_HD", ""), obj))
                    if lod == "hd":
                        rich_obj = obj
                    elif not show:
                        me = obj.data
                        bpy.data.objects.remove(obj)
                        bpy.data.meshes.remove(me)
                if rich_obj is not None and not args.sheet:
                    me = rich_obj.data
                    bpy.data.objects.remove(rich_obj)
                    bpy.data.meshes.remove(me)
                if facts:                                    # after every piece, so that a stop loses little
                    kc.update_manifest(OUT, facts, part_list(kind))
                    facts = {}
    if args.sheet and shown:
        if args.skin:
            for _, o in shown:
                for i, m in enumerate(o.data.materials):
                    if m.name.startswith(("Trim_", "Heart_")):
                        o.data.materials[i] = look(m.name.split("_")[0] + "_" + args.skin)
        w, h = (int(x) for x in args.cell.split("x"))
        for view in args.view.split(","):
            angles = {"front": (-72, 20), "game": (45, 52), "top": (0, 80)}[view]
            path = args.sheet.replace("%v", view)
            cols = args.cols or min(len(shown), max(1, 960 // w))
            most = cols * args.rows if args.rows else len(shown)
            for page in range(math.ceil(len(shown) / most)):
                file = path.replace("%p", str(page + 1))
                sheet(shown[page * most:(page + 1) * most], file, angles, cols, (w, h), args.samples, args.same or None, pose_for(view))
                print("SHEET", file, flush=True)
    print("WEAPONS finished %d pieces in %.0f s, %d problems %s" % (len(kinds) * len(grades) * len(numbers(args.seeds)), time.time() - began, len(bad), bad))


def verify():
    merge()
    with open(os.path.join(OUT, "manifest_weapons.json"), encoding="utf-8") as handle:
        data = json.load(handle)
    bad = []
    for name, f in data.items():
        path = os.path.join(OUT, name + ".fbx")
        if not os.path.exists(path):
            bad.append(name + ": no file")
            continue
        kc.reset_scene()
        bpy.ops.import_scene.fbx(filepath=path)
        bpy.context.view_layer.update()
        o = bpy.data.objects.get(name)
        if o is None:
            bad.append(name + ": object missing")
            continue
        unit = bpy.context.scene.unit_settings.scale_length * 100.0
        P = np.array([(o.matrix_world @ v.co * unit)[:] for v in o.data.vertices])
        if np.abs(P.min(0) - f["low"]).max() > 0.2 or np.abs(P.max(0) - f["high"]).max() > 0.2:
            bad.append("%s: box %s %s, listed %s %s" % (name, P.min(0).round(1), P.max(0).round(1), f["low"], f["high"]))
        have = [m.name.split(".")[0] for m in o.data.materials]
        if have != f["slots"]:
            bad.append("%s: slots %s, listed %s" % (name, have, f["slots"]))
        used = np.zeros(len(o.data.polygons), np.int32)
        o.data.polygons.foreach_get("material_index", used)
        if len(set(used.tolist())) != len(have):
            bad.append(name + ": a slot without triangles")
        if len(o.data.polygons) != f["tris"] or (not name.endswith("_HD") and f["tris"] > 8000):
            bad.append("%s: %d triangles, listed %d" % (name, len(o.data.polygons), f["tris"]))
        if not o.data.color_attributes or not o.data.uv_layers:
            bad.append(name + ": no colours or UVs")
    for line in bad:
        print("PROBLEM", line)
    print("VERIFY %d files, %d problems" % (len(data), len(bad)))


if __name__ == "__main__":
    main()
