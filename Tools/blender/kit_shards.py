"""Broken pieces of everything that breaks, things that hang and swing, and cracks for the floor.

blender -b --factory-startup -t 8 --python-exit-code 7 --python kit_shards.py -- [options]
  --out DIR      export folder, default Art/Export4/Shards beside the project
  --what LIST    any of shards,slabs,hang,cracks (default all)
  --only NAMES   sources without their prefix, comma separated, for example Halls_Urn,OilBarrel
  --sheet DIR    also render pictures: every source with its pieces pulled apart, seen like in the game
  --sheet-only   pictures and no files

What comes out, for Tools/ue_shards.py
  SM_Sh_<Source>_<nn>.fbx   one piece each, with one convex hull. The origin stays where the source has its own, so the game
                            puts every piece at the transform of the whole thing and it fits together
  SM_Hang_<Name>.fbx        links, lamps, pennants and fronds. Origin at the top, hanging down
  T_GloamCrack_M.png, T_GloamCrack_N.png   four crack patterns: R the gap, G how far out (0 middle), B the crumbled edge
  manifest_shards.json      triangles, slots, hulls and a number for the content

The pieces are cut out of the real meshes by a cloud of points (each piece is what lies nearest to its point), along planes that
are bent by noise. Closed parts get inner faces, open ones (jars) get a wall thickness, small parts stay whole.
"""
import argparse
import hashlib
import json
import math
import os
import random
import sys
import time
import zlib

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bmesh  # noqa: E402
import bpy  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Vector, noise  # noqa: E402

import kit_common as kc  # noqa: E402
import kit_world  # noqa: E402
import kit_world2  # noqa: E402
import kit_world3  # noqa: E402
try:
    import kit_world4  # noqa: E402  (the two newest regions, by somebody else)
except ImportError:
    kit_world4 = None
from kit_common import RX, RY, RZ, SC, T, curve, lerp, polar, smooth01, wob  # noqa: E402

GLOWS = ("Amber", "Teal", "Glow", "Veil", "Water")          # broken things must not shine like loot
TRI_MOST = 420

# How each thing breaks.
#   n       pieces wanted            inner  surface of the broken faces      thick  wall of open parts, cm
#   whole   parts smaller than this stay in one piece, cm                    jag    how far the cuts wander, cm
#   core    no pieces from round the middle, so that jars come out hollow    splinter  points of wood on the broken ends
#   flat    points in one layer (walls)                                      swap   surfaces that are replaced; None throws the part away
WALL = dict(n=22, inner="Slate", thick=8.0, whole=64.0, jag=9.0, flat=True)
BREAKS = {
    "SM_SpecimenCrate": dict(n=12, inner="Wood", thick=2.0, whole=22.0, jag=3.0, splinter=5.0),
    "SM_Halls_Urn": dict(n=10, inner="Brass", thick=1.8, whole=10.0, jag=4.0, core=True),
    "SM_Kelp_Breakable": dict(n=10, inner="Kelp", thick=2.6, whole=16.0, jag=5.0, core=True),
    "SM_Boiler_Breakable": dict(n=10, inner="Steel", thick=2.0, whole=16.0, jag=4.0, core=True),
    "SM_Reef_Breakable": dict(n=11, inner="Bone", thick=3.0, whole=15.0, jag=4.0, core=True, swap={"Crystal": "Shell"}),
    "SM_Star_Breakable": dict(n=10, inner="Brass", thick=2.0, whole=16.0, jag=4.0, core=True, swap={"Crystal": "Starstone"}),
    "SM_Ink_Breakable": dict(n=11, inner="Paper", thick=1.8, whole=18.0, jag=3.0),
    "SM_Frost_Breakable": dict(n=11, inner="Ice", thick=3.0, whole=14.0, jag=4.0),
    "SM_OilBarrel": dict(n=11, inner="Steel", thick=1.8, whole=14.0, jag=6.0, core=True),
    "SM_RollBarrel": dict(n=14, inner="Wood", thick=2.4, whole=14.0, jag=3.0, core=True, splinter=6.0),
    "SM_BookTower": dict(n=18, inner="Paper", thick=1.5, whole=90.0, jag=0.0),
    "SM_IceBlock": dict(n=16, inner="Ice", thick=4.0, whole=14.0, jag=6.0),
    "SM_Chandelier": dict(n=14, inner="Brass", thick=1.5, whole=34.0, jag=0.0, swap={"Amber": "Linen"}),
    "SM_BeastNest": dict(n=18, inner="Bone", thick=2.0, whole=46.0, jag=3.0, swap={"Amber": "Shell"}),
    "SM_SmugglerCart": dict(n=16, inner="Wood", thick=2.0, whole=26.0, jag=3.0, splinter=6.0),
    "SM_HazardIcicle": dict(n=7, inner="Ice", thick=3.0, whole=8.0, jag=4.0),
    "SM_Town_Breakable": dict(n=11, inner="Paper", thick=1.8, whole=15.0, jag=4.0, core=True),
    "SM_Maw_Breakable": dict(n=11, inner="Coral", thick=2.6, whole=15.0, jag=4.0, core=True),
    "SM_Town_Wall": dict(WALL, inner="Wood", splinter=7.0),
    "SM_Maw_Wall": dict(WALL, inner="Coral"),
    "SM_WallSlate": dict(WALL),
    "SM_Kelp_Wall": dict(WALL, inner="Basalt"),
    "SM_Boiler_Wall": dict(WALL, inner="Rust", thick=5.0),
    "SM_Reef_Wall": dict(WALL, inner="Coral"),
    "SM_Star_Wall": dict(WALL, inner="Starstone"),
    "SM_Ink_Wall": dict(WALL, inner="Wood", thick=4.0, splinter=9.0),
    "SM_Frost_Wall": dict(WALL, inner="Steel", thick=5.0),
}


def say(*words):
    print("SHARDS", *words, flush=True)


def builder(name):
    for module in (kit_world, kit_world2, kit_world3, kit_world4):
        fn = getattr(module, name, None)
        if fn:
            return fn
    raise SystemExit(f"no builder for {name}")


# ---------------------------------------------------------------- Cutting

def seeds_of(lo, hi, spec, rng):
    """Points that each own one piece, spread by always taking the candidate furthest from the others. Returns (points, core)."""
    size, mid = hi - lo, (lo + hi) / 2
    points = []
    for _ in range(spec["n"]):
        best, far = None, -1.0
        for _ in range(24):
            if spec.get("flat"):
                p = Vector((mid.x, rng.uniform(lo.y, hi.y), rng.uniform(lo.z, hi.z)))
            elif spec.get("core"):
                a = rng.uniform(0, math.tau)
                p = Vector((mid.x + math.cos(a) * size.x * 0.46, mid.y + math.sin(a) * size.y * 0.46, rng.uniform(lo.z, hi.z)))
            else:
                p = Vector([rng.uniform(lo[a], hi[a]) for a in range(3)])
            gap = min(((p - q).length for q in points), default=1e9)
            if gap > far:
                best, far = p, gap
        points.append(best)
    core = []
    if spec.get("core"):                                        # it owns the inside, and nobody will miss it
        core = [Vector((mid.x, mid.y, lerp(lo.z, hi.z, t))) for t in (0.3, 0.7)]
    return points, core


def islands(bm):
    seen, out = set(), []
    for face in bm.faces:
        if face.index in seen:
            continue
        stack, group = [face], []
        seen.add(face.index)
        while stack:
            f = stack.pop()
            group.append(f)
            for v in f.verts:
                for g in v.link_faces:
                    if g.index not in seen:
                        seen.add(g.index)
                        stack.append(g)
        out.append(group)
    return out


def part_of(source, faces):
    """A bmesh of its own for some faces of another, with all layers."""
    keep = {f.index for f in faces}
    out = source.copy()
    out.faces.ensure_lookup_table()
    bmesh.ops.delete(out, geom=[f for f in out.faces if f.index not in keep], context="FACES")
    return out


def dress_inner(bm, face, slot, rng_tone, grained):
    """Colours and texture places of a broken face: plain, a little dark, without wear or moss."""
    col, uv = bm.loops.layers.color.active, bm.loops.layers.uv.active
    face.material_index = slot
    face.smooth = False
    face.normal_update()
    axis = max(range(3), key=lambda a: abs(face.normal[a]))
    a, b = [(1, 2), (0, 2), (0, 1)][axis]
    for loop in face.loops:
        p = loop.vert.co
        g = max(0.35, min(0.95, 0.68 + 0.22 * wob(p, 9, 5)))
        loop[col] = (g, g * 0.86, g, rng_tone)
        loop[uv].uv = (p[a] / 100.0 + (rng_tone * 7.3 if grained else 0), p[b] / 100.0 + (rng_tone * 3.1 if grained else 0))
    for edge in face.edges:
        edge.smooth = False


def cut_cell(bm, mine, others, closed, inner_mark):
    """Cuts away all that lies nearer to one of the other points. False when nothing is left."""
    for other in others:
        way = other - mine
        if way.length < 1e-3:
            continue
        middle = (mine + other) / 2
        geom = list(bm.verts) + list(bm.edges) + list(bm.faces)
        done = bmesh.ops.bisect_plane(bm, geom=geom, dist=0.01, plane_co=middle, plane_no=way.normalized(), clear_outer=True, clear_inner=False)
        if not bm.faces:
            return False
        if not closed:
            continue
        rim = [e for e in done["geom_cut"] if isinstance(e, bmesh.types.BMEdge) and e.is_valid and e.is_boundary]
        if len(rim) < 3:
            continue
        made = bmesh.ops.holes_fill(bm, edges=rim, sides=0)["faces"]
        for face in made:
            face.normal_update()
            if face.normal.dot(way) < 0:
                face.normal_flip()
            face[inner_mark] = 1
    return True


def thicken(bm, thick, inner_mark):
    """Gives an open skin a wall: the same skin once more further in, and a rim round every open edge."""
    bm.normal_update()
    old = list(bm.faces)
    twin = {v: bm.verts.new(v.co - v.normal * thick) for v in list(bm.verts) if v.link_faces}
    lays = [bm.verts.layers.float[n] for n in ("ox", "oy", "oz")]
    for v, w in twin.items():
        for lay in lays:
            w[lay] = v[lay]
    rims = [e for e in bm.edges if e.is_boundary]
    for face in old:
        try:
            back = bm.faces.new([twin[v] for v in reversed(face.verts)], face)
        except ValueError:
            continue
        back[inner_mark] = 1
    for edge in rims:
        if not edge.link_faces:
            continue
        loop = next(lp for lp in edge.link_faces[0].loops if lp.edge is edge)
        a, b = loop.vert, loop.link_loop_next.vert
        try:
            wall = bm.faces.new([b, a, twin[a], twin[b]], edge.link_faces[0])
        except ValueError:
            continue
        wall[inner_mark] = 1


def splinter(bm, faces, most, rng):
    """Broken wood ends in points."""
    faces = [f for f in faces if f.is_valid]
    if not faces:
        return
    thin = bmesh.ops.triangulate(bm, faces=faces)["faces"]
    for face in thin:
        side = math.sqrt(max(face.calc_area(), 0.0))
        if side > 2.2:
            bmesh.ops.poke(bm, faces=[face], offset=min(most, side * 0.8) * rng.uniform(0.25, 1.0), center_mode="MEAN")


def cut_source(obj, name, spec):
    """List of (bmesh, slot names) for the pieces of one mesh, in the space of the source."""
    rng = random.Random(zlib.crc32(name.encode()) ^ 0x51AD)
    slots = [m.name for m in obj.data.materials]
    swap = spec.get("swap", {})
    names = [swap.get(s, None if s in GLOWS else s) for s in slots]
    if spec["inner"] not in names:
        names.append(spec["inner"])
    inner_slot = names.index(spec["inner"])
    grained = spec["inner"] in kc.GRAINED

    whole = bmesh.new()
    whole.from_mesh(obj.data)
    drop = [f for f in whole.faces if names[f.material_index] is None]
    if drop:
        bmesh.ops.delete(whole, geom=drop, context="FACES")
    # Two slots may have become one name.
    for face in whole.faces:
        face.material_index = names.index(names[face.material_index])
    inner_mark = whole.faces.layers.int.new("inner")
    lays = [whole.verts.layers.float.new(n) for n in ("ox", "oy", "oz")]
    below = [v for v in whole.verts if v.co.z < -kc.SILL_DEPTH + 0.5] if spec.get("flat") else []
    if below:                                                   # the strip under a wall stays in the floor
        bmesh.ops.delete(whole, geom=below, context="VERTS")
    jag = spec.get("jag", 0.0)
    if jag:
        long = [e for e in whole.edges if e.calc_length() > max(26.0, jag * 5)]
        if long and len(whole.faces) < 9000:
            bmesh.ops.subdivide_edges(whole, edges=long, cuts=2, use_grid_fill=True)
            bmesh.ops.triangulate(whole, faces=[f for f in whole.faces if len(f.verts) > 3])
    for v in whole.verts:
        for a in range(3):
            v[lays[a]] = v.co[a]
    lo = Vector([min(v.co[a] for v in whole.verts) for a in range(3)])
    hi = Vector([max(v.co[a] for v in whole.verts) for a in range(3)])
    if jag:
        for v in whole.verts:
            p = v.co / (jag * 3.4)
            v.co = v.co + jag * Vector((noise.noise(p), noise.noise(p + Vector((31.7, 0, 0))), noise.noise(p + Vector((0, 47.3, 0)))))
    whole.faces.index_update()
    whole.faces.ensure_lookup_table()
    points, core = seeds_of(lo, hi, spec, rng)
    everyone = points + core

    bins = [[] for _ in points]                                 # bmeshes that make up each piece
    for group in islands(whole):
        verts = {v for f in group for v in f.verts}
        a = Vector([min(v.co[k] for v in verts) for k in range(3)])
        b = Vector([max(v.co[k] for v in verts) for k in range(3)])
        near = min(range(len(points)), key=lambda i: (points[i] - (a + b) / 2).length)
        if (b - a).length < spec["whole"]:
            bins[near].append(part_of(whole, group))
            continue
        closed = all(not e.is_boundary for f in group for e in f.edges)
        base = part_of(whole, group)
        left = 0
        for i, mine in enumerate(points):
            piece = base.copy()
            mark = piece.faces.layers.int["inner"]
            if cut_cell(piece, mine, [p for p in everyone if p is not mine], closed, mark) and piece.faces:
                if not closed:
                    thicken(piece, spec["thick"], mark)
                bins[i].append(piece)
                left += 1
            else:
                piece.free()
        if not left:
            bins[near].append(base)
        else:
            base.free()
    whole.free()

    out = []
    for parts in bins:
        if not parts:
            continue
        me = bpy.data.meshes.new("tmp")
        joined = bmesh.new()
        for part in parts:
            part.to_mesh(me)
            joined.from_mesh(me)
            part.free()
        bpy.data.meshes.remove(me)
        mark = joined.faces.layers.int["inner"]
        lays = [joined.verts.layers.float[n] for n in ("ox", "oy", "oz")]
        if jag:                                                 # back to the real shape; the cuts stay bent
            for v in joined.verts:
                real = Vector([v[lays[a]] for a in range(3)])
                bent = real / (jag * 3.4)
                shift = jag * Vector((noise.noise(bent), noise.noise(bent + Vector((31.7, 0, 0))), noise.noise(bent + Vector((0, 47.3, 0)))))
                v.co = v.co - shift
        bmesh.ops.dissolve_degenerate(joined, dist=0.05, edges=list(joined.edges))
        if spec.get("splinter"):
            splinter(joined, [f for f in joined.faces if f[mark] and f.calc_area() > 6], spec["splinter"], rng)
        many = [f for f in joined.faces if len(f.verts) > 3]
        if many:
            bmesh.ops.triangulate(joined, faces=many)
        tone = rng.uniform(0.05, 0.95)
        for face in joined.faces:
            if face[mark]:
                dress_inner(joined, face, inner_slot, tone, grained)
        dead = [f for f in joined.faces if f.calc_area() < 1e-4]
        if dead:
            bmesh.ops.delete(joined, geom=dead, context="FACES")
        loose = [v for v in joined.verts if not v.link_faces]
        if loose:
            bmesh.ops.delete(joined, geom=loose, context="VERTS")
        if not joined.faces:
            joined.free()
            continue
        out.append(joined)

    # Crumbs join the piece beside them.
    def box(bm):
        a = Vector([min(v.co[k] for v in bm.verts) for k in range(3)])
        b = Vector([max(v.co[k] for v in bm.verts) for k in range(3)])
        return a, b
    out.sort(key=lambda bm: -(box(bm)[1] - box(bm)[0]).length)
    kept = []
    for bm in out:
        a, b = box(bm)
        if kept and (b - a).length < 9:
            home = min(kept, key=lambda k: ((box(k)[0] + box(k)[1]) / 2 - (a + b) / 2).length)
            me = bpy.data.meshes.new("tmp")
            bm.to_mesh(me)
            home.from_mesh(me)
            bpy.data.meshes.remove(me)
            bm.free()
        else:
            kept.append(bm)
    return kept, names


# ---------------------------------------------------------------- From a bmesh to files

def to_object(bm, name, names):
    """Only the slots that are used, in a fixed order with the main one first."""
    bm.verts.ensure_lookup_table()
    for lay in ("ox", "oy", "oz"):
        if lay in bm.verts.layers.float:
            bm.verts.layers.float.remove(bm.verts.layers.float[lay])
    if "inner" in bm.faces.layers.int:
        bm.faces.layers.int.remove(bm.faces.layers.int["inner"])
    area = {}
    for face in bm.faces:
        area[face.material_index] = area.get(face.material_index, 0) + face.calc_area()
    used = sorted(area, key=lambda i: -area[i])
    # A crumb of a third or fourth surface is not worth a draw call of its own.
    whole = sum(area.values())
    keep = [i for k, i in enumerate(used) if k < 2 or (k < 3 and area[i] > whole * 0.05)]
    for face in bm.faces:
        face.material_index = keep.index(face.material_index) if face.material_index in keep else 0
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    for i in keep:
        me.materials.append(kc.preview_material(names[i]))
    obj = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(obj)
    if len(me.polygons) > TRI_MOST:
        thin = obj.modifiers.new("Thin", "DECIMATE")
        thin.ratio = TRI_MOST / len(me.polygons)
        thin.use_collapse_triangulate = True
        graph = bpy.context.evaluated_depsgraph_get()
        small = bpy.data.meshes.new_from_object(obj.evaluated_get(graph), preserve_all_data_layers=True, depsgraph=graph)
        obj.modifiers.clear()
        obj.data = small
        small.name = name
    if obj.data.color_attributes:
        obj.data.color_attributes.active_color_index = 0
        obj.data.color_attributes.render_color_index = 0
    return obj, [names[i] for i in keep]


def add_hull(obj):
    """One convex hull of at most 26 corners; thin pieces get some body, or the physics would lose them."""
    points = [v.co.copy() for v in obj.data.vertices]
    ways = [Vector((x, y, z)).normalized() for x in (-1, 0, 1) for y in (-1, 0, 1) for z in (-1, 0, 1) if x or y or z]
    far = {max(range(len(points)), key=lambda i, w=w: points[i].dot(w)) for w in ways}
    corners = [points[i] for i in far]
    mid = sum(corners, Vector()) / len(corners)
    size = [max(p[a] for p in corners) - min(p[a] for p in corners) for a in range(3)]
    for a in range(3):
        if size[a] < 4.0:
            corners = [p + Vector([s * 2.0 if k == a else 0.0 for k in range(3)]) for p in corners for s in (-1, 1)]
    me = bpy.data.meshes.new(f"UCX_{obj.name}_00")
    bm = bmesh.new()
    for p in corners:
        bm.verts.new(mid + (p - mid) * 0.96)
    done = bmesh.ops.convex_hull(bm, input=list(bm.verts))
    rest = [g for g in done["geom_interior"] + done["geom_unused"] if isinstance(g, bmesh.types.BMVert)]
    if rest:
        bmesh.ops.delete(bm, geom=list(set(rest)), context="VERTS")
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(me)
    bm.free()
    hull = bpy.data.objects.new(me.name, me)
    bpy.context.scene.collection.objects.link(hull)
    return hull


def content_mark(obj, slots):
    total = hashlib.md5(repr(slots).encode())
    points = [0.0] * (len(obj.data.vertices) * 3)
    obj.data.vertices.foreach_get("co", points)
    total.update(repr([round(x, 2) for x in points]).encode())
    corners = [0] * len(obj.data.loops)
    obj.data.loops.foreach_get("vertex_index", corners)
    total.update(repr(corners).encode())
    if obj.data.color_attributes:
        colours = [0.0] * (len(obj.data.loops) * 4)
        obj.data.color_attributes[0].data.foreach_get("color", colours)
        total.update(repr([round(x, 2) for x in colours]).encode())
    return total.hexdigest()


def write(obj, slots, args, facts, source, solid=True):
    lo = [min(v.co[a] for v in obj.data.vertices) for a in range(3)]
    hi = [max(v.co[a] for v in obj.data.vertices) for a in range(3)]
    hull = add_hull(obj) if solid else None
    facts[obj.name] = dict(tris=len(obj.data.polygons), slots=slots, hulls=1 if solid else 0, mark=content_mark(obj, slots), source=source,
                           size=[round(hi[a] - lo[a], 1) for a in range(3)])
    if not args.sheet_only:
        kc.export_fbx([obj] + ([hull] if hull else []), os.path.join(args.out, obj.name + ".fbx"))
    if hull:
        bpy.data.objects.remove(hull)


def make_shards(args, only):
    newest = os.path.join(kc.ROOT, "Source", "Gloamdelve", "GloamMeshListWorld4.inl")
    rows = {r["name"]: r for r in kc.read_mesh_list() + (kc.read_mesh_list(newest) if os.path.exists(newest) else [])}
    facts, sheets = {}, []
    for name, spec in BREAKS.items():
        short = name[3:]
        if only and short not in only:
            continue
        if name not in rows:
            say(f"{short}: not in the mesh lists, left out")
            continue
        began = time.time()
        row = rows[name]
        kc.reset_scene()
        kit = kc.Kit(name, row["mat"])
        builder(name)(kit)
        source = kit.finish(row["size"], row["pivot"], 8)
        pieces, names = cut_source(source, name, spec)
        bpy.data.objects.remove(source)
        made = []
        for index, bm in enumerate(pieces):
            obj, slots = to_object(bm, f"SM_Sh_{short}_{index:02d}", names)
            write(obj, slots, args, facts, name)
            made.append(obj)
        tris = [len(o.data.polygons) for o in made]
        say(f"{short:<18} {len(made):>2} pieces, {sum(tris):>5} triangles, most {max(tris)}, {time.time() - began:.1f} s")
        if args.sheet:
            sheets.append((short, exploded(made, args, short)))
    if facts and not args.sheet_only:
        kc.update_manifest(args.out, facts, "manifest_shards.json")


def exploded(made, args, short):
    """A picture of the pieces pulled apart, from where the game looks."""
    mid = sum((Vector(o.bound_box[0]) + Vector(o.bound_box[6]) for o in made), Vector()) / (2 * len(made))
    for obj in made:
        own = (Vector(obj.bound_box[0]) + Vector(obj.bound_box[6])) / 2
        obj.location = (own - mid) * 0.75
    bpy.context.view_layer.update()
    path = os.path.join(args.sheet, f"shards_{short}.png")
    kc.contact_sheet([(short, made)], path, 135, 40, 1, 460, 12)
    return path


# ---------------------------------------------------------------- Slabs that a heavy blow lifts out of the floor

def make_slabs(args):
    kc.reset_scene()
    facts = {}
    rng = random.Random(77)
    for index in range(6):
        kit = kc.Kit(f"SM_Sh_Slab_{index:02d}", "Slate")
        r = (46, 40, 34, 30, 26, 22)[index]
        count = rng.randint(5, 7)
        outline = [polar(r * rng.uniform(0.72, 1.0), 360 * (i + rng.uniform(-0.25, 0.25)) / count)[:2] for i in range(count)]
        outline = [(x * 1.15, y * 0.85) for x, y in outline]
        kit.plate(outline, 11, (0, 0, -5.5), c=1.6, sh=lambda p: 0.62 + 0.3 * wob(p, 13, 2), wear=lambda p: 0.55 if p.z > -2.5 else 0.0)
        for _ in range(3):
            a = rng.uniform(0, 360)
            kit.stone((9, 7, 6), polar(r * 0.75, a, -9), r=1.6, rough=0.9, grid=7, sh=0.7)
        obj = kit.finish(None, "Top", 8)
        obj.name = obj.data.name = f"SM_Sh_Slab_{index:02d}"
        write(obj, kit.mats, args, facts, "slab")
    if not args.sheet_only:
        kc.update_manifest(args.out, facts, "manifest_shards.json")
    say("slabs", len(facts))


# ---------------------------------------------------------------- Things that hang. Origin at the top; one segment hangs 24 cm down

def link(k, z, turn, mat="Steel", r=0.95):
    oval = [(0, 4.0 * math.cos(a), z - 7.0 + 8.0 * math.sin(a)) for a in [math.tau * i / 12 for i in range(13)]]
    k.sweep([RZ(turn) @ Vector(p) for p in oval], r, 6, mat=mat, wear=lambda p: 0.7 if abs(p.z - z) < 3 else 0.2)


def hang_chain(k):
    link(k, 0.5, 0)
    link(k, -11.5, 90)


def hang_ice_chain(k):
    hang_chain(k)
    for i, (x, y, z, h) in enumerate(((2, 1, -5, 13), (-2, 2, -11, 17), (1, -3, -16, 11))):
        k.lathe([(0, -h), (0.9, -h * 0.5), (2.3, 0), (1.2, 2.5), (0, 3)], 6, (x, y, z), mat="Ice", sh=0.95)


def hang_hook(k):
    link(k, 0.5, 0)
    k.lathe([(0, -9), (3.2, -10), (3.6, -14), (2.2, -16.5), (0, -17)], 10, mat="Steel")
    k.sweep(curve([(0, 0, -16), (0, 0, -24), (0, 9, -30), (0, 7, -40), (0, -5, -42), (0, -11, -34), (0, -10, -29)], 18), [2.2, 2.4, 2.9, 2.6, 0.8], 8, mat="Steel", wear=0.35)


def hang_lamp(k):
    link(k, 0.5, 0)
    k.lathe([(0, -12), (3, -13), (4, -16), (13, -22), (15, -25), (14, -26.5), (0, -26.5)], 14, mat="Brass")
    k.lathe([(8.5, -27), (10.5, -33), (10.5, -42), (8, -48), (0, -48.5)], 14, mat="Amber", sh=lambda p: 0.6 + 0.4 * smooth01((p.z + 48) / 20))
    for i in range(6):
        k.sweep(curve([(12, 0, -26), (13.4, 0, -37), (10, 0, -49)], 7), 0.9, 5, M=RZ(60 * i), mat="Brass")
    k.lathe([(0, -55), (2.5, -53.5), (4, -51), (11, -49.5), (11.4, -47.5), (9, -47)], 14, mat="Brass")


def cloth_panel(k, width, long, mat, tail=False, trim="Linen"):
    def fn(u, v):
        x = 1.6 * math.sin(u * 9.0 + v * 2.0) + 1.1 * math.sin(v * math.pi)
        z = -long * v
        if tail:
            z -= 20 * abs(u - 0.5) * 2 * v
        return (x, lerp(-width / 2, width / 2, u) * (1 - 0.03 * v), z)
    k.sheet(fn, 9, 4, t=1.0, mat=mat, sh=lambda p: 0.8 + 0.2 * wob(p, 14, 3), cover=lambda p: 0.35 * max(0.0, wob(p, 20, 8)), ang=70)
    for s in (-1, 1):                                          # a paler seam on both edges
        k.sheet(lambda u, v, s=s: (fn(0.5 + s * 0.5, v)[0], s * (width / 2 - 5 * u) * (1 - 0.03 * v), fn(0.5 + s * (0.5 - 5 / width * u), v)[2]),
                1, 4, t=1.9, mat=trim, sh=0.9, ang=70)


def hang_flag(k):
    """One field of a signal pennant: cloth between two battens, so that a row of them bends without a seam."""
    k.tube(1.7, 66, M=T(0, -33, 0) @ RX(-90), seg=8, c=0.4, mat="Wood")
    for s in (-1, 1):
        k.ball((5, 5, 5), (0, s * 34, 0), 8, 6, mat="Brass")
    cloth_panel(k, 58, 25, "Cloth")


def hang_flag_sign(k):
    hang_flag(k)
    for s in (-1, 1):                                          # an eight pointed star, sewn on both faces
        for i in range(4):
            r = 10 if i % 2 == 0 else 7
            M = T(s * (1.9 + 0.12 * i), 0, -12.5) @ RX(45 * i)
            k.plate([(-r, 0), (0, -1.7), (r, 0), (0, 1.7)], 0.8, M=M @ RY(90) @ RZ(90), mat="Linen", sh=1.0)


def hang_flag_tail(k):
    k.tube(1.7, 66, M=T(0, -33, 0) @ RX(-90), seg=8, c=0.4, mat="Wood")
    cloth_panel(k, 58, 22, "Cloth", tail=True)
    for s in (-1, 1):
        k.lathe([(0, 1), (1.6, 0), (2.4, -5), (1.2, -7), (0, -7)], 8, (0, s * 28, -40), mat="Brass")


def frond(k, at, turn, long, wide, mat="Kelp", droop=0.5):
    def fn(u, v):
        w = wide * math.sin(math.pi * min(1, v * 0.92 + 0.08)) ** 0.7
        out = long * math.sin(v * 1.25)
        down = -long * droop * v * v - 2
        return (out, (u - 0.5) * w + 1.4 * math.sin(v * 9), down + 1.6 * math.cos((u - 0.5) * 6))
    k.sheet(fn, 3, 6, t=0.7, M=T(*at) @ RZ(turn), mat=mat, sh=lambda p: 0.8 + 0.2 * wob(p, 7, 2), ang=80)


def hang_kelp(k):
    k.sweep(curve([(0, 0, 1), (1.5, -1, -8), (-1.2, 1, -17), (0, 0, -26)], 9), [2.1, 2.4, 2.0], 7, mat="Kelp")
    for i, (z, a) in enumerate(((-3, 20), (-9, 200), (-14, 100), (-20, 290))):
        frond(k, (0, 0, z), a + 13 * i, 27 - 2 * i, 12, droop=0.65)
        if i % 2 == 0:
            k.ball((6, 6, 8), polar(4, a + 60, z - 3), 9, 7, mat="Kelp", sh=1.0)


def hang_kelp_tip(k):
    k.sweep(curve([(0, 0, 1), (1.5, 0, -8), (0, 1, -20)], 7), [2.0, 1.4, 0.5], 6, mat="Kelp")
    for i in range(5):
        frond(k, (0, 0, -3 - 4 * i), 72 * i + 20, 24 - 2 * i, 10, droop=1.2)


def hang_page(k):
    k.sweep([(0, 0, 1), (0, 0, -26)], 0.45, 5, mat="Linen")
    for i, (z, a) in enumerate(((-2, 12), (-13, 100))):
        k.sheet(lambda u, v: (2.4 * math.sin(v * 2.6) + 0.8 * math.sin(u * 5), (u - 0.5) * 25, -v * 22), 4, 5, t=0.5, M=T(0, 0, z) @ RZ(a), mat="Paper",
                sh=lambda p: 0.85 + 0.15 * wob(p, 6, 2), cover=lambda p: 0.8 if wob(p, 5, 9) > 0.15 else 0.0, ang=80)
        k.box((1.6, 4, 3), M=T(0, 0, z) @ RZ(a), c=0.5, mat="Brass")


def hang_shells(k):
    k.sweep([(0, 0, 1), (0, 0, -26)], 0.5, 5, mat="Linen")
    for i, (z, a, r) in enumerate(((-5, 10, 7.5), (-13, 130, 6), (-21, 250, 7))):
        M = T(0, 0, z) @ RZ(a) @ T(3, 0, 0) @ RY(72)
        k.lathe([(0, 2.6), (r * 0.5, 1.9), (r, 0), (r * 0.94, -0.9), (r * 0.5, 0.6), (0, 1.2)], 12, lobe=lambda an, t: 1 + 0.08 * math.cos(an * 7), M=M, mat="Bone" if i % 2 else "Shell", sh=0.95)


def hang_float(k):
    """A glass float in a net, as on fishing boats."""
    k.sweep([(0, 0, 1), (0, 0, -12)], 0.7, 6, mat="Linen")
    k.ball(25, (0, 0, -24), 18, 12, mat="Glass", sh=0.95)
    for i in range(5):
        k.sweep([Vector((0, 0, -24)) + RZ(72 * i) @ Vector((13 * math.sin(t), 2.5 * math.sin(t * 3), 13 * math.cos(t))) for t in [math.pi * j / 9 for j in range(10)]], 0.6, 5, mat="Linen", sh=0.85)


def hang_planet(k):
    link(k, 0.5, 0)
    k.ball(21, (0, 0, -25), 20, 14, mat="Brass", sh=0.95)
    k.ring(17.5, 3.2, 1.0, seg=32, M=T(0, 0, -25) @ RX(24) @ RY(10), mat="Steel")
    k.ball(6, polar(17.5, 40, -25), 10, 7, mat="Starstone")


def hang_bracket(k):
    """Wrought iron arm: the wall is at the origin, the hook 52 cm out along +X. The only one that does not swing."""
    k.box((3, 11, 30), (1.5, 0, -4), c=1.0, mat="Steel", wear=0.2)
    for z in (-15, 7):
        k.rivet((3, 0, z), (1, 0, 0), 1.8)
    k.sweep(curve([(2, 0, 4), (26, 0, 8), (48, 0, 5), (54, 0, 1)], 12), [2.4, 2.1, 1.7], 8, mat="Steel", wear=0.3)
    k.sweep(curve([(2, 0, -15), (15, 0, -12), (27, 0, 0), (30, 0, 7)], 10), 1.5, 7, mat="Steel")
    k.sweep(curve([(30, 0, 7), (24, 0, -3), (17, 0, -1), (19, 0, 5), (23, 0, 3)], 14), 1.0, 6, mat="Steel")
    k.torus(3.2, 0.9, M=T(52, 0, -2.5) @ RX(90), seg=14, sides=6, mat="Steel")


HANGS = {
    "Chain": (hang_chain, "Steel"), "IceChain": (hang_ice_chain, "Steel"), "Hook": (hang_hook, "Steel"), "Lamp": (hang_lamp, "Brass"),
    "Flag": (hang_flag, "Cloth"), "FlagSign": (hang_flag_sign, "Cloth"), "FlagTail": (hang_flag_tail, "Cloth"), "Kelp": (hang_kelp, "Kelp"),
    "KelpTip": (hang_kelp_tip, "Kelp"), "Page": (hang_page, "Paper"), "Shells": (hang_shells, "Bone"), "Float": (hang_float, "Glass"),
    "Planet": (hang_planet, "Brass"), "Bracket": (hang_bracket, "Steel"),
}


def make_hangs(args, only):
    kc.reset_scene()
    facts, made = {}, []
    for name, (fn, mat) in HANGS.items():
        if only and name not in only:
            continue
        kit = kc.Kit("SM_Hang_" + name, mat)
        fn(kit)
        obj = kit.finish(None, "Top", 8)
        write(obj, kit.mats, args, facts, "hang", solid=False)
        made.append((name, [obj]))
        say(f"hang {name:<10} {len(obj.data.polygons):>5} triangles, slots {','.join(kit.mats)}")
    if made and args.sheet:
        kc.contact_sheet(made, os.path.join(args.sheet, "hang.png"), 135, 30, 5)
    if facts and not args.sheet_only:
        kc.update_manifest(args.out, facts, "manifest_shards.json")


# ---------------------------------------------------------------- Cracks

def crack_pattern(size, seed):
    """Distance in pixels to the nearest crack over its half width there (below 1 = inside), one square."""
    rng = random.Random(seed)
    field = np.full((size, size), 9.0, np.float32)

    def line(a, b, wa, wb):
        pad = 14 + max(wa, wb) * 9
        x0, x1 = int(max(0, min(a[0], b[0]) - pad)), int(min(size, max(a[0], b[0]) + pad))
        y0, y1 = int(max(0, min(a[1], b[1]) - pad)), int(min(size, max(a[1], b[1]) + pad))
        if x1 <= x0 or y1 <= y0:
            return
        yy, xx = np.mgrid[y0:y1, x0:x1].astype(np.float32)
        dx, dy = b[0] - a[0], b[1] - a[1]
        t = np.clip(((xx - a[0]) * dx + (yy - a[1]) * dy) / max(dx * dx + dy * dy, 1e-6), 0, 1)
        far = np.hypot(xx - (a[0] + t * dx), yy - (a[1] + t * dy))
        field[y0:y1, x0:x1] = np.minimum(field[y0:y1, x0:x1], far / np.maximum(wa + (wb - wa) * t, 0.35))

    half = size / 2
    unit = size / 1024
    nodes = []

    def walk(at, way, long, wide, deep):
        steps = max(3, int(long / (30 * unit)))
        p, trail = at, [at]
        for i in range(steps):
            way += rng.uniform(-0.55, 0.55)
            home = math.atan2(p[1] - half, p[0] - half)          # always tends outward
            way += 0.35 * math.sin(home - way)
            q = (p[0] + math.cos(way) * long / steps, p[1] + math.sin(way) * long / steps)
            if math.hypot(q[0] - half, q[1] - half) > half * 0.94:
                break
            f0, f1 = 1 - i / steps, 1 - (i + 1) / steps
            line(p, q, wide * f0 ** 0.7, wide * f1 ** 0.7)
            if deep < 2 and rng.random() < 0.30:
                walk(q, way + rng.choice((-1, 1)) * rng.uniform(0.5, 1.1), long * f1 * rng.uniform(0.35, 0.7), wide * 0.6 * f0, deep + 1)
            p = q
            trail.append(q)
        if deep == 0:
            nodes.append(trail)

    arms = rng.randint(7, 9)
    for i in range(arms):
        a = math.tau * (i + rng.uniform(-0.3, 0.3)) / arms
        start = (half + math.cos(a) * 26 * unit, half + math.sin(a) * 26 * unit)
        walk(start, a, half * rng.uniform(0.62, 0.95), rng.uniform(5.0, 8.5) * unit, 0)
    for ring in (0.13, 0.27, 0.45):                              # broken circles between the arms
        for i in range(len(nodes)):
            if rng.random() > 0.95 - ring:
                continue
            def on(trail):
                return min(trail, key=lambda p: abs(math.hypot(p[0] - half, p[1] - half) - half * ring * rng.uniform(0.92, 1.08)))
            a, b = on(nodes[i]), on(nodes[(i + 1) % len(nodes)])
            mid = ((a[0] + b[0]) / 2 + rng.uniform(-14, 14) * unit, (a[1] + b[1]) / 2 + rng.uniform(-14, 14) * unit)
            wide = rng.uniform(2.2, 4.2) * unit
            line(a, mid, wide, wide * 0.8)
            line(mid, b, wide * 0.8, wide)
    return field


def make_cracks(args):
    size, big = 512, 1024
    mask = np.zeros((big, big, 4), np.float32)
    normal = np.zeros((big, big, 4), np.float32)
    rng = np.random.default_rng(5)
    for k in range(4):
        field = crack_pattern(size * 2, 900 + k)                 # drawn twice as large and averaged down
        fine = np.clip(1.25 - field, 0, 1)
        gap = np.clip(fine * 1.6, 0, 1)
        crumble = np.clip(1.0 - (field - 1.0) / 2.6, 0, 1) * (field > 0.9)
        grain = rng.random((size * 2, size * 2)).astype(np.float32)
        for _ in range(2):
            grain = (grain + np.roll(grain, 1, 0) + np.roll(grain, 1, 1) + np.roll(grain, -1, 0) + np.roll(grain, -1, 1)) / 5
        grain = np.clip((grain - 0.5) * 5 + 0.5, 0, 1)
        height = -7.0 * gap - 1.6 * crumble * (0.4 + grain)
        gy, gx = np.gradient(height)

        def down(a):
            return a.reshape(size, 2, size, 2).mean((1, 3))
        yy, xx = np.mgrid[0:size, 0:size].astype(np.float32)
        out = np.hypot(xx - size / 2 + 0.5, yy - size / 2 + 0.5) / (size / 2)
        edge = np.clip((0.97 - out) / 0.06, 0, 1)                # nothing touches the border of its square
        y0, x0 = (k // 2) * size, (k % 2) * size
        gap, crumble = down(gap) * edge, down(crumble * (0.35 + 0.65 * grain)) * edge
        mask[y0:y0 + size, x0:x0 + size, 0] = gap
        mask[y0:y0 + size, x0:x0 + size, 1] = np.clip(out, 0, 1)
        mask[y0:y0 + size, x0:x0 + size, 2] = crumble
        nx, ny = -down(gx) * edge * 0.55, -down(gy) * edge * 0.55
        nz = 1 / np.sqrt(1 + nx * nx + ny * ny)
        normal[y0:y0 + size, x0:x0 + size, 0] = nx * nz * 0.5 + 0.5
        normal[y0:y0 + size, x0:x0 + size, 1] = ny * nz * 0.5 + 0.5
        normal[y0:y0 + size, x0:x0 + size, 2] = nz * 0.5 + 0.5
    mask[..., 3] = normal[..., 3] = 1
    kc.reset_scene()
    # Rows grow downward here and upward in Blender's pictures. Unreal reads a normal map with green pointing down the picture.
    for name, data in (("T_GloamCrack_M", mask), ("T_GloamCrack_N", normal)):
        image = bpy.data.images.new(name, big, big, alpha=False, float_buffer=False)
        image.colorspace_settings.name = "Non-Color"
        image.pixels.foreach_set(np.flipud(data).ravel())
        image.filepath_raw = os.path.join(args.out, name + ".png")
        image.file_format = "PNG"
        image.save()
    say(f"cracks: four patterns, gaps cover {float((mask[..., 0] > 0.5).mean()) * 100:.1f} %")


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(kc.ROOT, "Art", "Export4", "Shards"))
    ap.add_argument("--what", default="shards,slabs,hang,cracks")
    ap.add_argument("--only", default="")
    ap.add_argument("--sheet", default="")
    ap.add_argument("--sheet-only", action="store_true")
    args = ap.parse_args(argv)
    os.makedirs(args.out, exist_ok=True)
    if args.sheet:
        os.makedirs(args.sheet, exist_ok=True)
    only = {n for n in args.only.split(",") if n}
    what = set(args.what.split(","))
    began = time.time()
    if "cracks" in what:
        make_cracks(args)
    if "slabs" in what:
        make_slabs(args)
    if "hang" in what:
        make_hangs(args, only if what == {"hang"} else set())
    if "shards" in what:
        make_shards(args, only)
    say(f"finished in {time.time() - began:.0f} s")


main()
