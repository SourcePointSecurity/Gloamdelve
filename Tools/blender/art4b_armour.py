"""Armour of round four: builds the pieces, puts them on the five heroes for a look, exports them.

  blender_gate.py -- --python art4b_armour.py -- look  <folder> <pieces> [class,..] [grades] [light|rich] [pose] [views]
  blender_gate.py -- --python art4b_armour.py -- make  <pieces>             writes Art/Export5/Armour and the manifest
  blender_gate.py -- --python art4b_armour.py -- sets  <folder>             whole figures from the exported files
pieces: names without SM_Gear, or beginnings of names, with commas. Body data come from art4b_armour_fit.py (folder in GLOAM_FIT).
"""
import importlib
import os
import sys
import time
import traceback

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import art4b_armour_kit as A  # noqa: E402
import art4b_armour_wear as W  # noqa: E402
from art4b_armour_kit import H, bpy, json, kc, np  # noqa: E402

FIT = os.environ.get("GLOAM_FIT", "")
ROWS = {}
for part in ("heads", "trunk", "limbs", "backs"):
    if os.path.exists(os.path.join(os.path.dirname(os.path.abspath(__file__)), "art4b_armour_%s.py" % part)):
        ROWS.update(importlib.import_module("art4b_armour_" + part).ROWS)


def pick(text):
    want = text.split(",")
    return [n for n in ROWS if text == "all" or any(n.startswith(w) for w in want)]


def make(name, grade, rich):
    r = ROWS[name]
    g = A.Gear("SM_Gear%s_%s" % (name, A.GRADES[grade]), grade, r["at"], r.get("basis"))
    r["make"](g)
    return g, g.build(rich)


def run_make(text):
    log = {}
    for name in pick(text):
        r = ROWS[name]
        for grade in range(3):
            t = time.time()
            try:
                g = A.Gear("SM_Gear%s_%s" % (name, A.GRADES[grade]), grade, r["at"], r.get("basis"))
                r["make"](g)
                both = [(True, g.build(True)), (False, None)]
                facts = dict(g.facts)
                extra = dict(weight=r["weight"], grade=A.GRADES[grade], bone=r["bone"], anchor=[round(float(x), 3) for x in r["at"]], old=g.name, standin="None", mat=facts["slots"][0], kind=r.get("kind", "Head"), says=r["say"], mirror=r["bone"].endswith("_l"), basis=np.round(np.array(r.get("basis", np.eye(4)))[:3, :3], 5).tolist())
                log[both[0][1].name] = A.export(both[0][1], facts, dict(extra, rich=True))
                rich = facts["tris"]
                o = g.build(False)
                log[o.name] = A.export(o, dict(g.facts), dict(extra, rich=False))
                print("MADE %s rich %d light %d, %.1f s" % (g.name, rich, g.facts["tris"], time.time() - t), flush=True)
                if g.facts["tris"] > 8000:
                    print("HEAVY light version of", g.name, g.facts["tris"])
            except Exception:
                print("FAILED", name, grade)
                traceback.print_exc()
            if log:                                            # after every grade: a job may be stopped for time
                A.note(log)
                log = {}
            for o in list(bpy.data.objects):
                bpy.data.objects.remove(o)
            for m in list(bpy.data.meshes):
                bpy.data.meshes.remove(m)


# ---------------------------------------------------------------- Looking

FACTS = None


def hero(who, pose="stance", at=(0, 0, 0)):
    global FACTS
    if FACTS is None:
        with open(os.path.join(FIT, "bodies.json")) as f:
            FACTS = json.load(f)
    d = np.load(os.path.join(FIT, "body_%s.npz" % who))
    V, T = d["V_" + pose] + np.array(at, np.float32), d["T"]
    me = bpy.data.meshes.new(who)
    H.fill_mesh(me, V, [T])
    me.uv_layers.new(name="UVMap").uv.foreach_set("vector", d["uv"].ravel().astype(np.float32))
    me.polygons.foreach_set("use_smooth", np.ones(len(T), bool))
    m = bpy.data.materials.get("Hero_" + who)
    if m is None:
        m = bpy.data.materials.new("Hero_" + who)
        m.use_nodes = True
        t = m.node_tree
        b = next(n for n in t.nodes if n.type == "BSDF_PRINCIPLED")
        i = t.nodes.new("ShaderNodeTexImage")
        i.image = bpy.data.images.load(os.path.join(FIT, "src", "T_%s_C.png" % who))
        t.links.new(i.outputs[0], b.inputs["Base Color"])
        b.inputs["Roughness"].default_value = 0.7
    me.materials.append(m)
    o = bpy.data.objects.new(who, me)
    bpy.context.scene.collection.objects.link(o)
    return o


def put(obj, who, name, pose="stance", at=(0, 0, 0), side=1):
    """A piece as the game hangs it: scale and offset of the class at rest, then the bone's move from rest to the pose."""
    r = ROWS[name]
    kind = r.get("kind", "Head")
    s, off = W.fit(who, kind, name)
    anchor = np.array(r["at"], float) * (side, 1, 1)
    X = np.diag([side, 1.0, 1.0])
    L = np.eye(4)
    L[:3, :3] = X @ np.array(r.get("basis", np.eye(4)))[:3, :3] @ np.diag(s)
    L[:3, 3] = anchor + np.array(off, float) * (side, 1, 1)
    bone = r["bone"] if side > 0 else r["bone"].replace("_l", "_r")
    M = np.eye(4) if pose == "rest" else np.array(FACTS[who]["moves"][pose][bone])
    if pose != "rest" and kind == "Shoulder":                                                     # between collar bone and arm
        M = W.between(np.array(FACTS[who]["moves"][pose][bone.replace("upperarm", "clavicle")]), M, anchor, W.SHOULDER)
    P = np.eye(4)
    P[:3, 3] = at
    from mathutils import Matrix
    o = bpy.data.objects.new(obj.name + who, obj.data)
    o.matrix_world = Matrix((P @ M @ L).tolist())
    bpy.context.scene.collection.objects.link(o)
    for slot in o.material_slots:
        if slot.material and slot.material.name in ("Cloth", "Linen"):
            m = lead(slot.material.name, who)
            slot.link = "OBJECT"
            slot.material = m
    return o


def lead(name, who):
    """Cloth and linen in the colour of the class, as the game does it."""
    i = ("Cloth", "Linen").index(name)
    key = name + "_" + who
    m = bpy.data.materials.get(key)
    if m is None:
        old = kc.MATS[name]
        kc.MATS[key] = (W.LIVERY[who][i], *old[1:])
        H.LOOKS[key] = dict(H.LOOKS.get(name, {}), Wear=(tuple(1.9 * x + 0.02 for x in W.LIVERY[who][i]), 0.35))
        m = H.preview(key)
    return m


SPOT = {}


def picture(path, width=960, height=620, samples=36, yaw=0.0, pitch=52.0, span=None, warm=True):
    """Orthographic, yaw 0 looks at the faces, pitch 52 is the game's camera. Figures stand side by side in the picture."""
    s = bpy.context.scene
    objs = [o for o in s.objects if o.type == "MESH"]
    H.clear_extras()
    kc.setup_render(width, height, samples)
    s.cycles.use_denoising = True
    s.view_settings.view_transform = "AgX"
    bg = s.world.node_tree.nodes["Background"]
    bg.inputs[0].default_value, bg.inputs[1].default_value = (0.075, 0.095, 0.115, 1), 1.5
    _, right, up, away = kc.ortho_camera(270 + yaw, pitch, 100)
    R, U = np.array(right), np.array(up)
    pts = []
    for o in objs:
        i, step = SPOT.get(o.name, (0, 0))
        m = o.matrix_world.copy()
        m.translation = m.translation + right * (i * step)
        o.matrix_world = m
        M = np.array(m)
        pts.append(np.array([c[:] for c in o.bound_box]) @ M[:3, :3].T + M[:3, 3])
    pts = np.concatenate(pts)
    xs, ys = pts @ R, pts @ U
    cam = s.camera
    cam.location = right * float((xs.max() + xs.min()) / 2) + up * float((ys.max() + ys.min()) / 2) + away * 5000
    cam.data.ortho_scale = span or 1.03 * max(np.ptp(xs), np.ptp(ys) * width / height)
    kc.add_sun(-(away * 0.55 + up * 1.0 + right * 0.9), 5.5, (1.0, 0.88, 0.70), 4)
    kc.add_sun(-(right * -1.2 + up * 0.35 - away * 0.25), 2.6, (0.45, 0.72, 1.0), 10)
    kc.add_sun(-(away * 1.0 + up * 0.1), 0.9, (0.85, 0.9, 1.0), 30)
    s.render.filepath = path
    bpy.ops.render.render(write_still=True)
    for o in objs:                                                                                 # back to the row's origin for the next view
        i, step = SPOT.get(o.name, (0, 0))
        m = o.matrix_world.copy()
        m.translation = m.translation - right * (i * step)
        o.matrix_world = m


def clear():
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o)
    for m in list(bpy.data.meshes):
        if m.users == 0:
            bpy.data.meshes.remove(m)


def run_look(folder, text, classes="Wizard,Harrier", grades="012", rich="rich", pose="stance", views="game,front"):
    os.makedirs(folder, exist_ok=True)
    began = time.time()
    for name in pick(text):
        if time.time() - began > 830:
            print("LEFT OUT for time:", name)
            continue
        try:
            look_at(folder, name, classes.split(","), [int(x) for x in grades], rich == "rich", pose, views.split(","))
        except Exception:
            print("FAILED", name, flush=True)
            traceback.print_exc()


def look_at(folder, name, who, grades, rich, pose, views):
    clear()
    SPOT.clear()
    t = time.time()
    low = ROWS[name].get("kind", "Head")
    step = 46 if low == "Head" else 52 if low in ("Boot", "Foot") else 78
    for j, k in enumerate(grades):
        g, o = make(name, k, rich)
        print("LOOK %s %d tris %d size %s slots %s" % (name, k, g.facts["tris"], g.facts["size"], g.facts["slots"]), flush=True)
        for i, w in enumerate(who):
            at, spot = (0, 0, 0), (j * len(who) + i, step)
            b = hero(w, pose, at)
            SPOT[b.name] = spot
            crop(b, *dict(Head=(140, 999), Shoulder=(108, 999), Chest=(72, 999), Glove=(80, 170), Hand=(80, 170), Belt=(66, 140), Boot=(-5, 64), Foot=(-5, 64), Lantern=(66, 130)).get(low, (-5, 999)))
            SPOT[put(o, w, name, pose, at).name] = spot
            if ROWS[name]["bone"].endswith("_l"):
                SPOT[put(o, w, name, pose, at, -1).name] = spot
        bpy.data.objects.remove(o)
    for v in views:
        yaw, pitch = dict(game=(24, 52), front=(20, 8), back=(204, 34), side=(80, 10), top=(0, 80))[v]
        if low == "Back":
            yaw += 180 if v in ("game", "front") else 0
        picture(os.path.join(folder, "%s_%s.png" % (name, v)), 960, 420 if low in ("Head", "Glove", "Boot", "Belt", "Lantern", "Foot", "Hand") else 520, 32, yaw, pitch)
    print("SEEN %s %.1f s" % (name, time.time() - t), flush=True)


def crop(o, z, high=999):
    """Only what is between two heights, so that small things are seen large."""
    if z < 0 and high > 900:
        return
    import bmesh
    bm = bmesh.new()
    bm.from_mesh(o.data)
    bmesh.ops.delete(bm, geom=[v for v in bm.verts if v.co.z < z or v.co.z > high], context="VERTS")
    bm.to_mesh(o.data)
    bm.free()


# ---------------------------------------------------------------- A list of things to do, for whichever job gets a place first

BEGAN = time.time()
PARTS = ("kit", "wear", "heads", "trunk", "limbs", "backs", "sheet")


def _files():
    here = os.path.dirname(os.path.abspath(__file__))
    return {n: os.path.getmtime(os.path.join(here, "art4b_armour_%s.py" % n)) for n in PARTS if os.path.exists(os.path.join(here, "art4b_armour_%s.py" % n))}


AGES = _files()


def fresh():
    """Reads the parts again when a script was changed after this job began."""
    global AGES
    now = _files()
    if now == AGES:
        return
    first = min(PARTS.index(n) for n in now if now[n] != AGES.get(n)) if now["kit"] == AGES["kit"] else 0
    for n in PARTS[first:]:
        module = sys.modules.get("art4b_armour_" + n)
        if module:
            importlib.reload(module)
            ROWS.update(getattr(module, "ROWS", {}))
    AGES = now
    print("read again from", PARTS[first], flush=True)


def run_work(folder, until=770):
    """Takes one file after the other out of the folder: a line of arguments as for this script."""
    for f in os.listdir(folder):                               # what a stopped job had in hand goes back
        if f.endswith(".taken") and time.time() - os.path.getmtime(os.path.join(folder, f)) > 1000:
            os.replace(os.path.join(folder, f), os.path.join(folder, f[:-6] + ".todo"))
    while time.time() - BEGAN < float(until):
        for name in sorted(f for f in os.listdir(folder) if f.endswith(".todo")):
            path = os.path.join(folder, name)
            try:
                os.rename(path, path[:-5] + ".taken")
            except OSError:
                continue
            break
        else:
            return
        os.utime(path[:-5] + ".taken")
        with open(path[:-5] + ".taken", encoding="utf-8") as f:
            line = f.read().split()
        print("TAKEN", name, " ".join(line), flush=True)
        try:
            fresh()
            JOBS[line[0]](*line[1:])
            os.replace(path[:-5] + ".taken", path[:-5] + ".done")
        except Exception:
            traceback.print_exc()


JOBS = dict(look=run_look, make=run_make, work=run_work, sets=lambda *a: importlib.import_module("art4b_armour_sheet").run(sys.modules["__main__"], *a))

if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1:]
    kc.reset_scene()
    JOBS[args[0]](*args[1:])
    if FIT and args[0] != "work" and os.path.isdir(os.path.join(FIT, "todo")):
        run_work(os.path.join(FIT, "todo"))
