"""Makes the harbour of round four. Run through Tools/blender_gate.py.

--only A,B       names without SM_Harbour_ (a name ending in * takes all that begin so)
--lod hd,lt      which versions (both by default; pictures are baked only when both are made)
--look DIR       pictures into DIR
--no-export      only look
--draft          quick: coarse timber, few samples
--scene NAME:N   renders the exported pieces of a place up to stage N (garden, kennel, dock, museum, all) into --look
--sheet          contact sheet of the exported pieces
--verify         reads all files back
--doc            writes the table into Docs/ART_V4B.md (no meshes)
"""
import argparse
import json
import os
import sys
import time
import traceback

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Matrix, Vector  # noqa: E402
import art4b_harbour_core as ac  # noqa: E402
from art4b_harbour_core import RZ, T, hc, kc  # noqa: E402
import art4b_harbour_places as places  # noqa: E402
import art4b_harbour_things as things  # noqa: E402

OUT = os.path.join(kc.ROOT, "Art", "Export5", "Harbour")
SHEETS = os.path.join(kc.ROOT, "Docs", "ArtSheets")
PIECES = {**places.PIECES, **things.PIECES}                    # name: (draw, main slot, pivot, what it is, look)
WORLD = (0.055, 0.085, 0.115, 1)


def hulls_of(obj, p):
    out = []
    for i, (size, at, yaw) in enumerate(p.blocks):
        me = bpy.data.meshes.new(f"UCX_{obj.name}_{i:02d}")
        import bmesh
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1.0, matrix=T(*at) @ RZ(yaw) @ Matrix.Diagonal((*size, 1.0)))
        bm.to_mesh(me)
        bm.free()
        o = bpy.data.objects.new(me.name, me)
        bpy.context.scene.collection.objects.link(o)
        out.append(o)
    return out


def shot(objs, path, yaw, pitch, width=960, height=720, samples=40, span=None, lights=(), mid=None, water=None):
    """The mood of the harbour: blue dusk, one warm low light, and the piece's own lamps."""
    scene = bpy.context.scene
    hc.clear_extras()
    kc.setup_render(width, height, samples)
    scene.render.threads = 5
    scene.cycles.use_denoising = True
    scene.cycles.sample_clamp_indirect = 3.0
    scene.render.film_transparent = False
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = WORLD
    scene.world.node_tree.nodes["Background"].inputs[1].default_value = 3.2
    for o in scene.objects:
        o.hide_render = o not in objs or o.name.startswith("UCX")
    pts = np.concatenate([np.array([(o.matrix_world @ Vector(c))[:] for c in o.bound_box]) for o in objs])
    _, right, up, away = kc.ortho_camera(yaw, pitch, 100)
    xs, ys = pts @ np.array(right), pts @ np.array(up)
    cam = scene.camera
    m = right * float((xs.max() + xs.min()) / 2) + up * float((ys.max() + ys.min()) / 2) if mid is None else Vector(mid)
    cam.location = m + away * 5000
    cam.data.ortho_scale = span or 1.06 * max(np.ptp(xs), np.ptp(ys) * width / height)
    kc.add_sun(-(away * 0.4 + up * 1.0 - right * 1.2), 4.6, (1.0, 0.80, 0.58), 4)
    kc.add_sun(-(right * 1.2 + up * 0.35 + away * 0.3), 1.5, (0.45, 0.70, 1.0), 12)
    for at, power in lights:
        lamp = bpy.data.lights.new("Lamp", "POINT")
        lamp.energy, lamp.shadow_soft_size, lamp.color = power * 1.5e5, 9, (1.0, 0.56, 0.22)
        o = bpy.data.objects.new("Lamp", lamp)
        o.location = at
        o.visible_camera = False
        scene.collection.objects.link(o)
    if water is not None:
        me = bpy.data.meshes.new("sea")
        hc.fill_mesh(me, [(-4000, -4000, water), (4000, -4000, water), (4000, 4000, water), (-4000, 4000, water)], [np.array([[0, 1, 2, 3]])])
        mat = bpy.data.materials.new("sea")
        mat.use_nodes = True
        b = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        b.inputs["Base Color"].default_value = (0.010, 0.035, 0.042, 1)
        b.inputs["Roughness"].default_value = 0.16
        me.materials.append(mat)
        o = bpy.data.objects.new("sea", me)
        scene.collection.objects.link(o)
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    for o in list(scene.objects):
        if o.name.startswith("sea"):
            bpy.data.objects.remove(o)
        else:
            o.hide_render = False


def draw(name, hi, draft):
    fn, mat, pivot, what, look = PIECES[name]
    p = ac.Piece("SM_Harbour_" + name + ("_HD" if hi else ""), mat, hi, pivot)
    p.fine = look.get("fine", 0.7) * (0.65 if draft else 1.0)
    # Both versions must roll the same dice.
    p.name = "SM_Harbour_" + name
    import random
    import zlib
    p.rng = random.Random(zlib.crc32(name.encode()))
    p.k.rng = random.Random(zlib.crc32(name.encode()))
    fn(p)
    p.name = p.row["name"]
    obj = p.done(8 if draft else 14)
    return p, obj


def one(name, args):
    began = time.time()
    kc.reset_scene()
    lods = args.lod.split(",")
    fn, mat, pivot, what, look = PIECES[name]
    print("begin", name, flush=True)
    facts, rich, rich_obj, small = {}, None, None, None
    for lod in ("hd", "lt"):
        if lod not in lods:
            continue
        p, obj = draw(name, lod == "hd", args.draft)
        lo, hi = ac.join_plain(obj)
        # Unreal's Y is minus Blender's.
        flip = lambda a: [round(a[0], 1), round(-a[1], 1) + 0.0, round(a[2], 1)]
        slots = [m.name for m in obj.data.materials]
        fact = dict(tris=len(obj.data.polygons), slots=slots, size=[round(b - a, 1) for a, b in zip(lo, hi)], low=[round(lo[0], 1), round(-hi[1], 1), round(lo[2], 1)],
                    high=[round(hi[0], 1), round(-lo[1], 1), round(hi[2], 1)], pivot="Place", hulls=len(p.blocks), collision="Own" if p.blocks else "Off", mat=mat, what=what,
                    base="SM_Harbour_" + name, nanite=lod == "hd",
                    blocks=[dict(size=list(s), at=flip(a), yaw=-y) for s, a, y in p.blocks], lights=[dict(at=flip(a), strength=s) for a, s in p.lights],
                    sockets={n: dict(at=flip(a), yaw=-y) for n, (a, y) in p.sockets.items()})
        facts[obj.name] = fact
        if lod == "hd":
            rich, rich_obj = p, obj
        else:
            small = obj
        print(f"MESH {obj.name:<34} {len(obj.data.polygons):>7} tris, slots {','.join(slots)}, size {fact['size']} low {fact['low']} {'; '.join(p.notes)}", flush=True)
    if args.look:
        os.makedirs(args.look, exist_ok=True)
        yaws = look.get("yaw", (45, -45))
        for obj in [o for o in (rich_obj, small) if o]:
            print("   looks", flush=True)
            for i, yaw in enumerate(yaws if args.draft and (obj is rich_obj or rich_obj is None) else yaws[:1]):
                shot([obj], os.path.join(args.look, f"{obj.name[11:]}_{i}.png"), yaw, look.get("pitch", 52), 800, 640, 24, lights=(rich or p).lights and [(a, s) for a, s in p.lights])
    if not args.no_export:
        if rich_obj and small and look.get("bake", 1024):
            facts[small.name]["pictures"] = ac.bake(rich, small, os.path.join(OUT, "Textures"), look.get("bake", 1024))
        for obj in (rich_obj, small):
            if obj:
                have = len(obj.data.polygons)
                if obj is rich_obj and have > 296000:          # after the bake, so that the pictures had all of it
                    mod = obj.modifiers.new("D", "DECIMATE")
                    mod.ratio = 294000 / have
                    hc.replace_by_result(obj)
                    obj.data.name = obj.name
                    facts[obj.name]["tris"] = len(obj.data.polygons)
                    print("   thinned to", len(obj.data.polygons))
                hulls = hulls_of(obj, p)
                kc.export_fbx([obj] + hulls, os.path.join(OUT, obj.name + ".fbx"))
                facts[obj.name]["bytes"] = os.path.getsize(os.path.join(OUT, obj.name + ".fbx"))
                for h in hulls:
                    bpy.data.objects.remove(h)
        kc.update_manifest(OUT, facts, "manifest_harbour.json")
    print(f"DONE {name} {time.time() - began:.0f} s", flush=True)


# ---------------------------------------------------------------- Exported pieces, looked at together

def load(name, hd=True, at=None):
    """An exported piece back in, with our own materials. at: matrix in Blender's axes."""
    full = "SM_Harbour_" + name + ("_HD" if hd else "")
    path = os.path.join(OUT, full + ".fbx")
    if not os.path.exists(path):
        print("missing", full)
        return None
    had = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    found = None
    for o in [o for o in bpy.data.objects if o not in had]:
        if o.name.startswith("UCX"):
            bpy.data.objects.remove(o)
            continue
        found = o
    bpy.context.view_layer.update()
    unit = bpy.context.scene.unit_settings.scale_length * 100.0
    me = found.data
    me.transform(Matrix.Scale(unit, 4) @ found.matrix_world)
    found.matrix_world = at or Matrix.Identity(4)
    for i, m in enumerate(list(me.materials)):
        me.materials[i] = hc.preview(m.name.split(".")[0]) if m.name.split(".")[0] in kc.MATS or m.name.startswith("Pane") else m
    if me.color_attributes:
        me.color_attributes[0].name = "Col"
    return found


def rename_materials():
    """FBX brings its own plain materials under our names: out of the way first."""
    for m in list(bpy.data.materials):
        if not m.get("ours"):
            m.name = "fbx " + m.name


def scene_of(word, args):
    facts = json.load(open(os.path.join(OUT, "manifest_harbour.json"), encoding="utf-8"))
    kc.reset_scene()
    for name in [*kc.MATS, "Pane"]:                             # ours first, so that the FBX's own get a number behind their names
        hc.preview(name).use_fake_user = True
    place, _, n = word.partition(":")
    objs, lights = [], []
    for name, at in places.assembly(place, int(n or 3)):
        print("   loads", name, flush=True)
        o = load(name, not args.light, at)
        if o is None:
            continue
        objs.append(o)
        f = facts.get("SM_Harbour_" + name + "_HD") or facts["SM_Harbour_" + name]
        for l in f["lights"]:
            a = Vector((l["at"][0], -l["at"][1], l["at"][2]))
            lights.append(((at or Matrix.Identity(4)) @ a, l["strength"]))
    os.makedirs(args.look, exist_ok=True)
    for i, yaw in enumerate([float(y) for y in args.yaw.split(",")]):
        shot(objs, os.path.join(args.look, f"scene_{place}{n}{'_light' if args.light else ''}_{i}.png"), yaw, args.pitch, args.width, args.height, 40, args.span or None, lights,
             water=-26 if place in ("garden", "kennel", "dock", "museum") else -0.6)
    print("SCENE", word, flush=True)


def verify():
    facts = json.load(open(os.path.join(OUT, "manifest_harbour.json"), encoding="utf-8"))
    bad = []
    for name in PIECES:
        for tail in ("", "_HD"):
            if "SM_Harbour_" + name + tail not in facts:
                bad.append("SM_Harbour_" + name + tail + ": not made")
    for full, f in facts.items():
        path = os.path.join(OUT, full + ".fbx")
        if not os.path.exists(path):
            bad.append(full + ": no file")
            continue
        kc.reset_scene()
        bpy.ops.import_scene.fbx(filepath=path)
        bpy.context.view_layer.update()
        o = bpy.data.objects.get(full)
        if o is None:
            bad.append(full + ": no object")
            continue
        unit = bpy.context.scene.unit_settings.scale_length * 100.0
        pts = np.array([(o.matrix_world @ v.co)[:] for v in o.data.vertices]) * unit
        lo, hi = pts.min(0), pts.max(0)
        want_lo, want_hi = np.array([f["low"][0], -f["high"][1], f["low"][2]]), np.array([f["high"][0], -f["low"][1], f["high"][2]])
        if max(np.abs(lo - want_lo).max(), np.abs(hi - want_hi).max()) > 0.3:
            bad.append(f"{full}: from {lo.round(1)} to {hi.round(1)}")
        if [m.name.split(".")[0] for m in o.data.materials] != f["slots"]:
            bad.append(full + ": slots")
        if not o.data.color_attributes or not o.data.uv_layers:
            bad.append(full + ": no paint or UVs")
        if len([x for x in bpy.data.objects if x.name.startswith("UCX_")]) != f["hulls"]:
            bad.append(full + ": hulls")
        if not full.endswith("_HD") and f["tris"] > 8000:
            bad.append(f"{full}: {f['tris']} triangles")
        if full.endswith("_HD") and f["tris"] > 300000:
            bad.append(f"{full}: {f['tris']} triangles")
        for t in f.get("pictures", ()):
            if not os.path.exists(os.path.join(OUT, "Textures", t + ".png")):
                bad.append(full + ": no picture " + t)
        if len(o.data.polygons) != f["tris"]:
            bad.append(f"{full}: {len(o.data.polygons)} triangles read, {f['tris']} listed")
    for line in bad:
        print("PROBLEM", line)
    print(f"VERIFY {len(facts)} files, {len(bad)} problems")


def write_doc():
    path = os.path.join(kc.ROOT, "Docs", "ART_V4B.md")
    facts = json.load(open(os.path.join(OUT, "manifest_harbour.json"), encoding="utf-8"))
    rows = ["| Name | What it is | Size x, y, z; lowest corner (cm, Unreal) | Triangles rich / light | Slots | Lights and sockets (cm, Unreal) |", "|---|---|---|---|---|---|"]
    for name, (_, _, _, what, _) in PIECES.items():
        a, b = facts.get("SM_Harbour_" + name + "_HD"), facts.get("SM_Harbour_" + name)
        f = b or a
        if not f:
            rows.append(f"| `SM_Harbour_{name}` | {what} | to come | | | |")
            continue
        n = lambda v: ", ".join(f"{x:g}" for x in v)
        marks = ["light (" + n(l["at"]) + ")" for l in f["lights"]] + [f"`{k}` ({n(s['at'])}){' yaw %g' % s['yaw'] if s['yaw'] else ''}" for k, s in f["sockets"].items()]
        rows.append(f"| `SM_Harbour_{name}` | {what} | {n(f['size'])}; ({n(f['low'])}) | {a['tris'] if a else '-':,} / {b['tris'] if b else '-':,} | {', '.join(f['slots'])} | {'; '.join(marks)} |")
    with open(path, encoding="utf-8") as h:
        text = h.read()
    begin, end = "<!-- HARBOUR TABLE -->", "<!-- HARBOUR TABLE END -->"
    if begin not in text:
        raise SystemExit("no place for the table")
    i, j = text.index(begin) + len(begin), text.index(end)
    with open(path, "w", encoding="utf-8", newline="\n") as h:
        h.write(text[:i] + "\n" + "\n".join(rows) + "\n" + text[j:])
    print("DOC", len(rows) - 2, "rows")


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--lod", default="hd,lt")
    ap.add_argument("--look", default="")
    ap.add_argument("--todo", default="", help="file with more names")
    ap.add_argument("--claims", default="", help="folder in which jobs mark what they have taken")
    ap.add_argument("--no-export", action="store_true")
    ap.add_argument("--draft", action="store_true")
    ap.add_argument("--scene", default="")
    ap.add_argument("--light", action="store_true")
    ap.add_argument("--yaw", default="45,-45")
    ap.add_argument("--pitch", type=float, default=52)
    ap.add_argument("--span", type=float, default=0)
    ap.add_argument("--width", type=int, default=960)
    ap.add_argument("--height", type=int, default=760)
    ap.add_argument("--verify", action="store_true")
    ap.add_argument("--doc", action="store_true")
    args = ap.parse_args(argv)
    if not args.claims and args.look and not args.no_export and os.path.exists(os.path.join(args.look, "todo.txt")):
        args.claims, args.todo = os.path.join(args.look, "claims"), os.path.join(args.look, "todo.txt")
    os.makedirs(OUT, exist_ok=True)
    print("PID", os.getpid(), flush=True)
    if args.doc or args.verify:
        if args.doc:
            write_doc()
        return verify() if args.verify else None
    if args.scene:
        for word in args.scene.split(","):
            scene_of(word, args)
        return
    names, began = [], time.time()
    for w in args.only.split(",") + (open(args.todo).read().split() if args.todo and os.path.exists(args.todo) else []):
        names += [w] if w.startswith("@") else [n for n in PIECES if n == w or w.endswith("*") and n.startswith(w[:-1]) or w == "all"]
    for name in dict.fromkeys(names):
        if args.claims and not args.no_export:                 # several jobs share one list: each piece is made by one of them
            if time.time() - began > 690:
                print("LEFT the rest to the next job")
                break
            os.makedirs(args.claims, exist_ok=True)
            mark = name.replace(":", "_")
            if name.startswith("@") and not all(os.path.exists(os.path.join(args.claims, n)) and open(os.path.join(args.claims, n)).read() == "done"
                                                for n, _ in places.assembly(name[1:].split(":")[0], int(name.split(":")[1]))):
                continue                                       # not all its pieces are there yet
            try:
                f = os.open(os.path.join(args.claims, mark), os.O_CREAT | os.O_EXCL | os.O_WRONLY)
                os.write(f, str(os.getpid()).encode())
                os.close(f)
            except FileExistsError:
                continue
        try:
            if name.startswith("@"):
                args.light = name.endswith(":light")
                args.yaw = "45"
                scene_of(name[1:].replace(":light", ""), args)
            else:
                one(name, args)
            if args.claims and not args.no_export:
                open(os.path.join(args.claims, mark), "w").write("done")
        except Exception:
            traceback.print_exc()
            print("FAILED", name, flush=True)


main()
