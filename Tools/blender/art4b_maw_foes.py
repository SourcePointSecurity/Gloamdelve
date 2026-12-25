"""Bodies for the foes of the Sleeper: Cling Lamprey, Pearl Digger, Dreamcalf.

python Tools\\blender_gate.py --limit 900 -- --python-exit-code 7 --python Tools\\blender\\art4b_maw_foes.py -- [options]
  --foe NAMES   lamprey, digger, calf, extra (comma separated; default all)
  --look NAMES  A,B,C (default all)
  --only WORDS  only parts whose name holds one of these words
  --quick [NAMES] rich parts only, few samples, nothing exported: for looking (all, or only these foes)
  --picture P   pictures: game, front, back, awake ... of the bodies just made, into --to
  --to FOLDER   where pictures go (default Docs/ArtSheets)
  --keep        only what is still missing, of all foes: parts first, then the pictures that are older than their parts
  --view        make nothing: read the exported files back, for checks of size and slots and for pictures (light ones with their own normals)
"""
import argparse
import json
import os
import sys
import time

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art4b_maw_core import *  # noqa: E402,F401,F403
import art4b_maw_lamprey as lamprey  # noqa: E402
FOES = {"lamprey": lamprey}
try:
    import art4b_maw_digger as digger
    FOES["digger"] = digger
except ImportError as e:
    print("no digger:", e)
try:
    import art4b_maw_calf as calf
    FOES["calf"] = calf
except ImportError as e:
    print("no calf:", e)

OUT = os.path.join(kc.ROOT, "Art", "Export5", "MawFoes")
SHEETS = os.path.join(kc.ROOT, "Docs", "ArtSheets")


def names_of(foe, looks):
    """(mesh name, maker with its look, light triangles, picture size)"""
    seen = []
    for name, row in foe.PARTS.items():
        shared = getattr(foe, "SHARED", ())
        for V in ("",) if name in shared else looks:
            seen.append((name + ("_" + V if V else ""), row[0], V, row[1], row[2]))
    return seen


def make(entry, quick):
    name, maker, V, target, size = entry
    began = time.time()
    p = maker(V) if V else maker()
    p.finish(samples=6 if quick else 14, clamp=False, reach=getattr(p, "reach", 34.0))
    lo, hi = p.verts.min(0), p.verts.max(0)
    facts = dict(tris=int(len(p.tris)), slots=[m for m in p.mats], pivot="Joint", collision="Off", hulls=0, low=[round(float(lo[0]), 1), round(float(-hi[1]), 1), round(float(lo[2]), 1)],
                 high=[round(float(hi[0]), 1), round(float(-lo[1]), 1), round(float(hi[2]), 1)], size=[round(float(x), 1) for x in hi - lo])
    if not quick:
        p.light(target, os.path.join(OUT, "Textures"), size)
        kc.export_fbx([p.obj], os.path.join(OUT, name + "_HD.fbx"))
        kc.export_fbx([p.small], os.path.join(OUT, name + ".fbx"))
        small = dict(facts, tris=len(p.small.data.polygons), nanite=False, normal=f"T_{name[3:]}_N", pictures=[f"T_{name[3:]}_N", f"T_{name[3:]}_P"], rich=name + "_HD")
        rows = {name + "_HD": dict(facts, nanite=True, light=name), name: small}
        kc.update_manifest(OUT, {**rows, "_materials": {k: dict(tint=v[0], roughness=v[1], metal=v[2], glow=v[3], fallback=v[4], look=hc.LOOKS[k]) for k, v in NEW.items()}}, "manifest_maw_foes.json")
        print(f"MADE {name}: rich {facts['tris']}, light {small['tris']}, size {facts['size']}, {time.time() - began:.0f} s", flush=True)
    else:
        print(f"LOOKED {name}: {facts['tris']} size {facts['size']} low {facts['low']} high {facts['high']} {time.time() - began:.0f} s", flush=True)
    return p


def dress(foe, V, find, at=(0, 0, 0), extra=None, more=None, turn=0.0, drop=(), lift=0.0):
    """Puts copies of the parts on their joints. find(name) -> object."""
    place = pose(foe.joints(V), extra, lift)
    out = []
    root = Matrix.Translation(at) @ kc.RZ(turn)
    for joint, name in foe.wears(V) + list(more or ()):
        if joint in drop:
            continue
        src = find(name)
        if src is None:
            continue
        o = src.copy()
        o.data = src.data
        o.matrix_world = root @ (place[joint][1 if joint[-1] == "L" or joint in getattr(foe, "LEFT", ()) else 0] if joint else Matrix.Identity(4))
        bpy.context.scene.collection.objects.link(o)
        out.append(o)
    return out


class Read:
    """A part as it lies on the disk: rich and light read back from FBX, with our own materials on their slots again."""
    def __init__(self, name):
        facts = kept()
        self.obj, self.small = self.load(name + "_HD", facts[name + "_HD"]), self.load(name, facts[name])

    def load(self, name, facts):
        for n in facts["slots"] + ["Coral"]:                   # ours first, or the plain ones from the file would take their names
            hc.preview(n)
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"))
        new = [o for o in bpy.data.objects if o not in before]
        meshes = [o for o in new if o.type == "MESH"]
        if len(meshes) != 1:
            raise RuntimeError(f"{name}: {len(meshes)} meshes in the file")
        o = meshes[0]
        o.data.transform(o.matrix_world)
        o.parent, o.matrix_world = None, Matrix.Identity(4)
        V = np.zeros(len(o.data.vertices) * 3, np.float32)
        o.data.vertices.foreach_get("co", V)
        V = V.reshape(-1, 3)
        lo, hi = V.min(0), V.max(0)
        low, high = np.array([lo[0], -hi[1], lo[2]]), np.array([hi[0], -lo[1], hi[2]])
        o.data.calc_loop_triangles()
        slots = [m.name.split(".")[0] if m else "?" for m in o.data.materials]
        worst = max(np.abs(low - facts["low"]).max(), np.abs(high - facts["high"]).max())
        wrong = [w for w, bad in (("size off by %.1f" % worst, worst > (0.3 if name.endswith("_HD") else 3.0)), ("slots %s" % slots, slots != facts["slots"]), ("triangles %d" % len(o.data.loop_triangles), len(o.data.loop_triangles) != facts["tris"]),
                                  ("no colours", "Col" not in o.data.color_attributes), ("uv sets %d" % len(o.data.uv_layers), len(o.data.uv_layers) != (1 if name.endswith("_HD") else 2)),
                                  ("turned inside out", inside_out(o.data, V))) if bad]
        print(f"READ {name}: {'; '.join(wrong) or 'as written'}", flush=True)
        for i, n in enumerate(slots):
            o.data.materials[i] = hc.preview(n) if n in kc.MATS else o.data.materials[i]
        o.name = name
        return o


def inside_out(me, V):
    t = np.zeros(len(me.loop_triangles) * 3, np.int32)
    me.loop_triangles.foreach_get("vertices", t)
    g = V[t.reshape(-1, 3)]
    return float(np.einsum("ij,ij->i", g[:, 0], np.cross(g[:, 1], g[:, 2])).sum()) < 0


def kept():
    path = os.path.join(OUT, "manifest_maw_foes.json")
    if not os.path.exists(path):
        return {}
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def with_normals(o, name):
    """The light part with its own picture of normals, as the game will show it: object space, green turned for Unreal's Y."""
    path = os.path.join(OUT, "Textures", f"T_{name[3:]}_N.png")
    if o.get("normals") or not os.path.exists(path) or "Bake" not in o.data.uv_layers:
        return o
    img = bpy.data.images.load(path)
    img.colorspace_settings.name = "Non-Color"
    for i, m in enumerate(list(o.data.materials)):
        m = m.copy()
        t = m.node_tree
        tex, uv = t.nodes.new("ShaderNodeTexImage"), t.nodes.new("ShaderNodeUVMap")
        tex.image, uv.uv_map = img, "Bake"
        t.links.new(uv.outputs[0], tex.inputs[0])
        a, b = t.nodes.new("ShaderNodeSeparateColor"), t.nodes.new("ShaderNodeCombineColor")
        t.links.new(tex.outputs[0], a.inputs[0])
        flip = t.nodes.new("ShaderNodeInvert")
        gray = t.nodes.new("ShaderNodeCombineColor")
        for k in range(3):
            t.links.new(a.outputs[1], gray.inputs[k])
        t.links.new(gray.outputs[0], flip.inputs["Color"])
        green = t.nodes.new("ShaderNodeSeparateColor")
        t.links.new(flip.outputs[0], green.inputs[0])
        for k, src in enumerate((a.outputs[0], green.outputs[1], a.outputs[2])):
            t.links.new(src, b.inputs[k])
        n = t.nodes.new("ShaderNodeNormalMap")
        n.space = "OBJECT"
        t.links.new(b.outputs[0], n.inputs["Color"])
        bsdf = next(q for q in t.nodes if q.type == "BSDF_PRINCIPLED")
        t.links.new(n.outputs[0], bsdf.inputs["Normal"])
        if os.path.exists(path[:-5] + "P.png"):                # and the paint out of its picture instead of the few corners
            pic = t.nodes.new("ShaderNodeTexImage")
            pic.image = bpy.data.images.load(path[:-5] + "P.png", check_existing=True)
            pic.image.colorspace_settings.name, pic.image.alpha_mode = "Non-Color", "CHANNEL_PACKED"
            t.links.new(uv.outputs[0], pic.inputs[0])
            for old in [q for q in t.nodes if q.type == "VERTEX_COLOR"]:
                for link in list(old.outputs[0].links):
                    if link.to_node.type == "GAMMA":          # the picture already holds the numbers that the game reads
                        for far in list(link.to_node.outputs[0].links):
                            t.links.new(pic.outputs[0], far.to_socket)
                for link in list(old.outputs[1].links):
                    t.links.new(pic.outputs[1], link.to_socket)
        o.data.materials[i] = m
    o["normals"] = 1
    return o


def ground(size, at=(0, 0, 0)):
    me = bpy.data.meshes.new("floor")
    x, y, _ = at
    hc.fill_mesh(me, [(x - size, y - size, 0), (x + size, y - size, 0), (x + size, y + size, 0), (x - size, y + size, 0)], [np.array([[0, 1, 2, 3]])])
    me.materials.append(hc.preview("Coral"))
    a = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
    a.data.foreach_set("color_srgb", np.tile([0.55, 0.55, 0.40, 0.5], (4, 1)).ravel().astype(np.float32))
    o = bpy.data.objects.new("floor", me)
    bpy.context.scene.collection.objects.link(o)
    return o


VIEWS = {"game": (0, 50), "front": (28, 14), "side": (90, 8), "back": (205, 30), "top": (0, 80)}


def picture(foe, looks, find, view, path, width=960, height=420, samples=32, gap=None, turn=-35.0, pose_more=None, **kw):
    yaw, pitch = VIEWS[view]
    gap = gap or foe.GAP
    # Side by side across the picture, whatever way the camera looks.
    r = np.array([-math.sin(math.radians(yaw)), math.cos(math.radians(yaw)), 0])
    objs = []
    for i, V in enumerate(looks):
        objs += dress(foe, V, find, tuple(r * gap * (i - (len(looks) - 1) / 2)), turn=turn if view in ("game", "top") else 0.0, extra=pose_more if pose_more is not None else getattr(foe, "REST", None), **kw)
    bpy.context.view_layer.update()
    pts = np.concatenate([np.array([(o.matrix_world @ Vector(c))[:] for c in o.bound_box]) for o in objs])
    fl = ground(900)
    scene = bpy.context.scene
    hc.clear_extras()
    kc.setup_render(width, height, samples)
    scene.cycles.use_denoising = True
    sky = scene.world.node_tree.nodes["Background"]
    sky.inputs[0].default_value, sky.inputs[1].default_value = (0.34, 0.24, 0.24, 1), 0.75
    _, right, up, away = kc.ortho_camera(yaw, pitch, 100)
    xs, ys = pts @ np.array(right), pts @ np.array(up)
    cam = scene.camera
    cam.location = right * float((xs.max() + xs.min()) / 2) + up * float((ys.max() + ys.min()) / 2) + away * 5000
    cam.data.ortho_scale = 1.05 * max(np.ptp(xs), np.ptp(ys) * width / height)
    kc.add_sun(-(away * 0.45 + up * 1.0 - right * 1.25), 5.5, (1.0, 0.84, 0.62), 4)      # honey light of the walls
    kc.add_sun(-(right * 1.2 + up * 0.35 + away * 0.3), 1.6, (0.72, 0.66, 1.0), 12)
    scene.render.filepath = path
    keep = set(o.name for o in objs + [fl])
    was = {o.name: o.hide_render for o in scene.objects}
    for o in scene.objects:
        if o.type == "MESH":
            o.hide_render = o.name not in keep
    bpy.ops.render.render(write_still=True)
    for o in scene.objects:
        o.hide_render = was.get(o.name, False)
    for o in objs + [fl]:
        bpy.data.objects.remove(o)
    print("PICTURE", path, flush=True)


def loose(foe, find, path):
    """The things that do not hang on a joint, side by side."""
    class Row:
        GAP = 0
        joints = staticmethod(lambda V: [("P", None, (0, 0, 0), (0, 0, 0))])
        wears = staticmethod(lambda V: [("P", V)])
    names = [n for n, z in foe.LOOSE if find(n)]
    if not names:
        return
    copies = {}
    for n, z in foe.LOOSE:
        if find(n):
            o = find(n).copy()
            o.data = o.data.copy()
            o.data.transform(Matrix.Translation((0, 0, z)))
            bpy.context.scene.collection.objects.link(o)
            copies[n] = o
    picture(Row, names, copies.get, os.environ.get("GLOAM_LOOSE", "front"), path, gap=165)
    for o in copies.values():
        bpy.data.objects.remove(o)


BEGAN = time.time()
ALL_VIEWS = {"lamprey": "game,front,belly", "digger": "game,front,loose", "calf": "game,front,awake,lie,loose"}


def there(name):
    """Exported whole: both files, the picture of normals and the row in the manifest."""
    return all(os.path.exists(os.path.join(OUT, f)) for f in (name + ".fbx", name + "_HD.fbx", f"Textures/T_{name[3:]}_N.png", f"Textures/T_{name[3:]}_P.png")) and name in kept()


def rest(to, looks, samples, limit=760):
    """Whatever is still missing of all three foes: parts first, then pictures older than the parts they show. Places at the gate are few."""
    import msvcrt
    busy = open(os.path.join(to, "maw_foes.busy"), "a+")
    try:
        busy.seek(0)
        msvcrt.locking(busy.fileno(), msvcrt.LK_NBLCK, 1)      # two of these at once would write the same files
    except OSError:
        print("another one is at it", flush=True)
        return
    for key, foe in FOES.items():
        for entry in names_of(foe, looks):
            if not there(entry[0]):
                if time.time() - BEGAN > limit - 60:
                    print("LATER", entry[0], flush=True)
                    continue
                p = make(entry, False)
                for o in (p.obj, p.small):
                    bpy.data.objects.remove(o)
    for key, foe in FOES.items():
        entries = [e[0] for e in names_of(foe, looks)]
        if not all(there(n) for n in entries):
            continue
        newest = max(os.path.getmtime(os.path.join(OUT, n + ".fbx")) for n in entries)
        due = [v for v in ALL_VIEWS[key].split(",") if not os.path.exists(os.path.join(to, f"{key}_{v}.png")) or os.path.getmtime(os.path.join(to, f"{key}_{v}.png")) < newest]
        if due and time.time() - BEGAN < limit - 60:
            made = {n: Read(n) for n in entries}
            pictures(key, foe, looks, made, due, to, True, samples, limit)
            for p in made.values():
                for o in (p.obj, p.small):
                    bpy.data.objects.remove(o)
    print("REST DONE", round(time.time() - BEGAN), "s", flush=True)


def pictures(key, foe, looks, made, views, to, light, samples, limit=1e9):
    facts = kept()
    for V in looks:
        sums = [sum(facts[n + end]["tris"] for _, n in foe.wears(V) if n + end in facts) for end in ("_HD", "")]
        print(f"TOGETHER {key} {V}: rich {sums[0]}, light {sums[1]}", flush=True)
    rich = lambda n: made[n].obj if n in made else None
    small = lambda n: with_normals(made[n].small, n) if n in made else None
    for view in views:
        if time.time() - BEGAN > limit:
            print("LATER", key, view, flush=True)
            return
        path = lambda end="": os.path.join(to, f"{key}_{view}{end}.png")
        if view == "loose":
            if getattr(foe, "LOOSE", None):
                if light:
                    loose(foe, small, path("_light"))
                loose(foe, rich, path())
        elif view in getattr(foe, "SPECIAL", {}):
            kw = foe.SPECIAL[view]
            picture(foe, looks, rich, kw["view"], path(), samples=samples, drop=kw.get("drop", ()), pose_more=kw.get("pose"), lift=kw.get("lift", 0.0), turn=kw.get("turn", -35.0))
        elif view in VIEWS:
            if light:
                picture(foe, looks, small, view, path("_light"), samples=samples)
            picture(foe, looks, rich, view, path(), samples=samples)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--foe", default=",".join(FOES))
    ap.add_argument("--look", default="A,B,C")
    ap.add_argument("--only", default="")
    ap.add_argument("--quick", nargs="?", const="lamprey,digger,calf", default="")
    ap.add_argument("--picture", default="")
    ap.add_argument("--to", default=SHEETS)
    ap.add_argument("--view", action="store_true")
    ap.add_argument("--keep", action="store_true")
    ap.add_argument("--samples", type=int, default=32)
    args = ap.parse_args(sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else [])
    kc.reset_scene()
    looks = args.look.split(",")
    os.makedirs(os.path.join(OUT, "Textures"), exist_ok=True)
    os.makedirs(args.to, exist_ok=True)
    if args.keep:
        return rest(args.to, looks, args.samples)
    for key in args.foe.split(","):
        foe = FOES[key]
        made = {}
        for entry in names_of(foe, looks):
            if args.only and not any(w in entry[0] for w in args.only.split(",")):
                continue
            name = entry[0]
            have = there(name)
            if args.view:
                if have and args.picture:
                    made[name] = Read(name)
                elif not have:
                    print("NOT THERE", name, flush=True)
            else:
                made[name] = make(entry, key in args.quick.split(","))
        pictures(key, foe, looks, made, [v for v in args.picture.split(",") if v], args.to, key not in args.quick.split(","), args.samples)
        for p in made.values():
            for o in (p.obj, getattr(p, "small", None)):
                if o:
                    bpy.data.objects.remove(o)


if __name__ == "__main__":
    main()
