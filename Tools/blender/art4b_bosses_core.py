"""GLOAMDELVE round four, second half: the workshop behind the two bosses (art4b_mayor.py, art4b_dream.py, art4b_bosses_arena.py).

A piece is a Part: dense sheets shaped by numpy (pressed tin, folds of cloth) together with the turned and swept parts of the detailed
kit. Drawn round its joint, in centimetres, +X forward. In Blender +Y is the LEFT side; Unreal turns it round when it reads the file.
Each piece is drawn twice by the same recipe, rich (p.hi) and light, and in two states, whole and hurt (p.hurt). The light one gets a
second UV set and two pictures baked from the rich one, in the manner of kit_hd_core.py, so that Tools/ue_hd.py's rules fit.
"""
import argparse
import json
import math
import os
import random
import sys
import time
import traceback
import zlib

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bmesh  # noqa: E402,F401
import bpy  # noqa: E402
import numpy as np  # noqa: E402
import kit_common as kc  # noqa: E402
import kit_hd_core as hc  # noqa: E402
import kit_hd_props as hp  # noqa: E402
from mathutils import Euler, Matrix, Vector  # noqa: E402,F401

TAU = math.tau
OUT = os.path.join(kc.ROOT, "Art", "Export5", "Bosses")
PICTURES = os.path.join(OUT, "Textures")
SHEETS = os.path.join(kc.ROOT, "Docs", "ArtSheets")
CACHE = os.path.join(os.environ.get("TEMP", "."), "gloam_bosses_cache")
SHINING = ("Amber", "Glow", "Veil", "Teal")
FAIR = {"Amber": 2.4, "Glow": 2.4, "Shell": 1.5, "Brass": 1.1}   # what the eye looks for first
pi_golden = math.pi * (1 + 5 ** 0.5)
sm, mix, pn, fbm = hc.sm, hc.mix, hc.pn, hc.fbm


def V3(x, y, z):
    return np.stack(np.broadcast_arrays(np.asarray(x, float), np.asarray(y, float), np.asarray(z, float)), -1)


class Kit(hp.HdKit):
    def _take(self):
        pass

    def rope(self, path, r, mat="Linen", lay=5.0, sh=None, **kw):
        """The three strands have shades of their own, so sh is left out."""
        super().rope(path, r, mat, lay, **kw)


class Part(hc.Hd):
    def __init__(self, name, mat, hi=True, hurt=False, pivot="Centre"):
        row = dict(name=name, mat=mat, size=(1, 1, 1), pivot=pivot, collision="Off", standin="Box")
        super().__init__(row)
        self.hi, self.hurt = hi, hurt
        self.rng = random.Random(zlib.crc32(name.replace("_Hurt", "").encode()))
        self.k = Kit(name, mat, hi)
        self.dents = []                                       # (middle, reach, push as a vector)
        self.sharp = 40.0
        self.pivot = pivot
        self.mark_from = 0
        self.grow = 1.0                                       # everything larger by this

    def _take_kit(self):
        super()._take_kit()
        self.k = Kit(self.name, self.row["mat"], self.hi)

    def n(self, fine, light=None):
        """How many steps: fine for the rich version, light (or an eighth) for the other."""
        return int(fine) if self.hi else max(1, int(light if light is not None else round(fine / 7)))

    # ---- sheets
    def skin(self, fn, nu, nv, t=0.8, mat=None, rim=0.0, wide=1.6, lift=None, cut=None, wrap=False, shade=1.0, cover=0.0, wear=1.0, part=None, M=None, back=True, lo=None,
             inner=None, drop=False):
        """Sheet of metal, paper or cloth along fn(u, v) -> points, u and v in 0..1 as arrays. The outside is where u x v points.
        rim: height of a rolled edge, wide its width. lift(u, v, points) -> cm outwards. cut(u, v) > 0 is kept: clean outlines and holes.
        shade, cover: number or fn(u, v, points). inner: material of the inside. lo: steps of the light version."""
        if not self.hi:
            nu, nv = lo or (max(2 if not wrap else 6, round(nu / 8)), max(1, round(nv / 8)))
        nu, nv = int(nu), int(nv)
        cols = nu if wrap else nu + 1
        U, W = np.meshgrid(np.arange(cols) / nu, np.linspace(0, 1, nv + 1), indexing="ij")
        keep = np.ones(U.shape, bool)
        if cut is not None:
            e = 1e-4
            for _ in range(2):
                s = cut(U, W)
                gu, gv = (cut(U + e, W) - s) / e, (cut(U, W + e) - s) / e
                su, sv = gu / nu, gv / nv                      # per cell
                g2 = su * su + sv * sv + 1e-12
                du, dv = -s * su / g2, -s * sv / g2            # cells to walk to the outline
                near = (np.abs(du) < 0.72) & (np.abs(dv) < 0.72)
                U, W = np.where(near, U + du / nu, U), np.where(near, W + dv / nv, W)
                if not wrap:
                    U = np.clip(U, 0, 1)
                W = np.clip(W, 0, 1)
            s = cut(U, W)
            keep = s > -1e-3 * np.maximum(1, np.abs(s).max())
        P = fn(U, W)
        d = 0.35 / max(nu, nv)
        if wrap:
            Pu = fn(U + d, W) - fn(U - d, W)
        else:
            Pu = fn(np.minimum(U + d, 1), W) - fn(np.maximum(U - d, 0), W)
        Pv = fn(U, np.minimum(W + d, 1)) - fn(U, np.maximum(W - d, 0))
        N = np.cross(Pu, Pv)
        N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-9)
        h = np.zeros(U.shape)
        if rim and self.hi:
            lu = np.linalg.norm(np.diff(P, axis=0), axis=-1).sum(0).mean()
            lv = np.linalg.norm(np.diff(P, axis=1), axis=-1).sum(1).mean()
            edge = np.minimum(W, 1 - W) * lv
            if not wrap:
                edge = np.minimum(edge, np.minimum(U, 1 - U) * lu)
            h = h + rim * np.sqrt(np.clip(1 - ((edge - wide * 0.5) / (wide * 0.5)) ** 2, 0, 1))
        if lift is not None:
            h = h + lift(U, W, P)
        A = P + N * (h + t / 2)[..., None]
        B = P + N * (h * 0.85 - t / 2)[..., None]
        r = nv + 1
        i, j = np.meshgrid(np.arange(nu if wrap else nu), np.arange(nv), indexing="ij")
        ii = (i + 1) % cols
        Q = np.stack([i * r + j, ii * r + j, ii * r + j + 1, i * r + j + 1], -1).reshape(-1, 4)
        Q = Q[keep.reshape(-1)[Q].all(1)]
        look = lambda x: np.broadcast_to(np.asarray(x(U, W, P) if callable(x) else x, float), U.shape).reshape(-1)
        s, c, w = look(shade), look(cover), look(wear)
        a, b = A.reshape(-1, 3), B.reshape(-1, 3)
        part = part if part is not None else 0.02 + 0.96 * (((self.parts + 1) * 0.61803) % 1.0)
        if not back:
            self.add(a, Q, mat, part, s, c, w, drop, M)
            return P, N
        m = len(a)
        e = np.concatenate([Q[:, [0, 1]], Q[:, [1, 2]], Q[:, [2, 3]], Q[:, [3, 0]]])
        key = np.sort(e, 1)
        code = key[:, 0].astype(np.int64) * (m + 1) + key[:, 1]
        _, first, count = np.unique(code, return_index=True, return_counts=True)
        rim_e = e[first[count == 1]]
        side = np.stack([rim_e[:, 1], rim_e[:, 0], rim_e[:, 0] + m, rim_e[:, 1] + m], -1)
        if inner is None:
            self.add(np.concatenate([a, b]), np.concatenate([Q, Q[:, ::-1] + m, side]), mat, part, np.concatenate([s, s * 0.8]), np.concatenate([c, c]),
                     np.concatenate([w, w * 0.6]), drop, M)
        else:
            self.add(np.concatenate([a, b]), np.concatenate([Q, side]), mat, part, np.concatenate([s, s]), np.concatenate([c, c]), np.concatenate([w, w]), drop, M)
            self.add(b, Q[:, ::-1], inner, part, s * 0.75, c, w * 0.5, drop, M)
        return P, N

    def rivets(self, points, normals, r=1.3, mat="Brass", M=None):
        """Domed heads on a sheet. points and normals: n x 3."""
        if not self.hi or not len(points):
            return
        prof = [(1.25, -0.5), (1.22, 0.05), (1.0, 0.14), (0.88, 0.45), (0.55, 0.72), (0.0, 0.84)]
        Vv, F = hc.turned(prof, 12)
        frames = []
        for p, q in zip(np.asarray(points).reshape(-1, 3), np.asarray(normals).reshape(-1, 3)):
            m = kc.aim(Vector(q), p) @ kc.SC(r)
            frames.append((M @ m) if M is not None else m)
        self.scatter(Vv, F, frames, mat, shade=(0.9, 1.0), drop=True, wear=1.3)

    def edge_rivets(self, fn, gap=9.0, inset=2.6, r=1.1, mat="Brass", sides="uv", M=None, lift=0.4, skip=None):
        """A row of rivets along the edges of a sheet. sides: 'u' the two ends in u, 'v' the two ends in v, or one of 'u0 u1 v0 v1'."""
        if not self.hi:
            return
        want = {"uv": ("u0", "u1", "v0", "v1"), "u": ("u0", "u1"), "v": ("v0", "v1")}.get(sides, sides.split())
        line = np.linspace(0, 1, 60)
        for side in want:
            for _ in (0,):
                fixed = 0.0 if side[1] == "0" else 1.0
                run = lambda a, b: fn(np.asarray(a, float), np.asarray(b, float))
                a, b = (np.full(60, fixed), line) if side[0] == "u" else (line, np.full(60, fixed))
                pts = run(a, b)
                step = np.linalg.norm(np.diff(pts, axis=0), axis=1)
                long = step.sum()
                cross = (a * 0 + 0.5, b) if side[0] == "u" else (a, b * 0 + 0.5)
                deep = max(1.0, 2 * np.linalg.norm(run(*cross) - pts, axis=1).mean())
                k = min(0.4, inset / deep)
                off = fixed + (k if fixed == 0 else -k)
                m = max(2, int((long - 2 * inset) / gap) + 1)
                t = np.interp(np.linspace(inset, long - inset, m), np.concatenate([[0], np.cumsum(step)]), line)
                uu, vv = (np.full(m, off), t) if side[0] == "u" else (t, np.full(m, off))
                P = run(uu, vv)
                e = 1e-3
                N = np.cross(run(np.minimum(uu + e, 1), vv) - run(np.maximum(uu - e, 0), vv), run(uu, np.minimum(vv + e, 1)) - run(uu, np.maximum(vv - e, 0)))
                N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9)
                if skip is not None:
                    ok = ~skip(uu, vv)
                    P, N = P[ok], N[ok]
                self.rivets(P + N * lift, N, r, mat, M)

    def dent(self, at, reach, push):
        self.dents.append((np.array(at, float), float(reach), np.array(push, float)))

    def _bend(self, V):
        for at, reach, push in self.dents:
            d = np.linalg.norm(V - at, axis=1) / reach
            d = d * (1 + 0.22 * pn(V, reach * 0.55, at[0] * 0.1 + 3))
            deep = np.clip(1 - d * d, 0, 1) ** 1.3
            fold = 1 + 0.35 * np.sin(d * 9 + 2 * pn(V, reach * 0.4, 7)) * (d < 1)
            V = V + push * (deep * fold)[:, None]
        return V

    # ---- finish
    def mesh(self, samples=16, reach=38.0):
        """As Hd.finish(), but nothing is clamped, lights keep their brightness and dents are pressed in."""
        self._take_kit()
        P = self._bend(np.concatenate(self.V)) * self.grow
        shade, wear, cover = (np.concatenate(x) for x in (self.shade, self.wear, self.cover))
        tris = hc.triangles(self.F)
        quad = np.concatenate([np.tile(np.arange(len(f)), f.shape[1] - 2) + b for f, b in zip(self.F, np.cumsum([0] + [len(f) for f in self.F[:-1]]))])
        M, part, drop = (np.concatenate(x)[quad] for x in (self.M, self.part, self.drop))
        area = np.linalg.norm(np.cross(P[tris[:, 1]] - P[tris[:, 0]], P[tris[:, 2]] - P[tris[:, 0]]), axis=1)
        good = area > 1e-5
        tris, M, part, drop = tris[good], M[good], part[good], drop[good]
        used, back = np.unique(tris, return_inverse=True)
        tris = back.reshape(-1, 3)
        P, shade, wear, cover = P[used], shade[used], wear[used], cover[used]
        have = [i for i in range(len(self.mats)) if (M == i).any()]
        self.mats, M = [self.mats[i] for i in have], np.searchsorted(have, M)
        me = bpy.data.meshes.new(self.name)
        hc.fill_mesh(me, P, [tris])
        for m in self.mats:
            me.materials.append(hc.preview(m))
        me.polygons.foreach_set("material_index", M.astype(np.int32))
        obj = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(obj)
        me.set_sharp_from_angle(angle=math.radians(self.sharp))
        ao = hc.soft_shadow(obj, False, False, self.pivot, samples, reach) if samples else np.ones(len(P))
        n = np.zeros(len(P) * 3)
        me.vertices.foreach_get("normal", n)
        n = n.reshape(-1, 3)
        bend = hc.curvature(P, tris, n)
        noise = 0.5 + 0.5 * pn(P, 17, 4)
        found = sm(0.05, 0.24, bend) * (0.45 + 0.65 * noise)
        W = np.where(wear < 0, -1 - wear, found * np.maximum(wear, 0))
        cave = sm(0.04, 0.22, -bend)
        S = np.maximum(shade, 0) * (0.34 + 0.66 * np.clip(ao, 0, 1) ** 1.1) * (1 - 0.30 * cave)
        G = cover + 0.40 * sm(0.55, 0.12, ao) * (cover > -0.5)
        W = W * (1 - 0.6 * np.clip(G, 0, 1))
        S, W, G = np.clip(S, 0.02, 1), np.clip(W, 0, 1), np.clip(G, 0, 1)
        corner = tris.reshape(-1)
        col = np.stack([S[corner], (S * (1 - W))[corner], (S * (1 - G))[corner], np.repeat(part, 3)], -1)
        light = np.repeat(np.isin(M, [i for i, m in enumerate(self.mats) if m in SHINING]), 3)
        bright = np.clip(shade[corner], 0.0, 1)[light]
        col[light] = np.stack([bright, bright, bright, np.ones(len(bright))], -1)
        attr = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
        attr.data.foreach_set("color_srgb", col.ravel().astype(np.float32))
        me.color_attributes.active_color_index = 0
        me.color_attributes.render_color_index = 0
        hc.box_uvs(me, P, tris, M, part, self.mats)
        soft = np.repeat(np.isin(M, [i for i, m in enumerate(self.mats) if m in ("Glow", "Veil")]), 3)
        if soft.any():                                        # their first UV holds a flag and no place
            uv = np.zeros(len(me.loops) * 2, np.float32)
            me.uv_layers[0].uv.foreach_get("vector", uv)
            uv = uv.reshape(-1, 2)
            uv[soft] = (0.0, 0.5)
            me.uv_layers[0].uv.foreach_set("vector", uv.ravel())
        self.obj, self.col, self.tris, self.drops, self.slots, self.verts = obj, col, tris, drop, M, P
        return obj


def bounds(obj):
    P, _ = hc.read_mesh(obj.data)
    return P.min(0), P.max(0)


def thin(obj, target):
    """Takes triangles away until about target are left."""
    for _ in range(3):
        have = len(obj.data.polygons)
        if have <= target * 1.03:
            break
        mod = obj.modifiers.new("D", "DECIMATE")
        mod.ratio = target / have
        hc.replace_by_result(obj)


def thin_fair(obj, target):
    """The same for a piece of many loose bodies: what nobody can see goes first, the smallest bodies are left to the baked pictures,
    and every other body gets a share of the triangles by the area that is seen. Lamps, dials and the pale face get more than their share."""
    from mathutils.bvhtree import BVHTree
    me = obj.data
    V, tris = hc.read_mesh(me)
    n = len(tris)
    if n <= target:
        return
    label = np.arange(len(V))                                  # bodies: points that hang together
    while True:
        low = label[tris].min(1)
        new = label.copy()
        for c in range(3):
            np.minimum.at(new, tris[:, c], low)
        new = new[new]
        if (new == label).all():
            break
        label = new
    ids, body = np.unique(label[tris[:, 0]], return_inverse=True)
    A, B, C = V[tris[:, 0]], V[tris[:, 1]], V[tris[:, 2]]
    N = np.cross(B - A, C - A)
    area = np.linalg.norm(N, axis=1) / 2
    N = N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)
    size = float(np.linalg.norm(V.max(0) - V.min(0)))
    eps = size * 2e-4
    tree = BVHTree.FromPolygons(V.tolist(), tris.tolist())
    i = np.arange(20) + 0.5
    ph, th = np.arccos(1 - 2 * i / 20), pi_golden * i
    ways = np.stack([np.cos(th) * np.sin(ph), np.sin(th) * np.sin(ph), np.cos(ph)], 1)
    mid = (A + B + C) / 3
    spots = [mid] + [mid + 0.8 * (P - mid) for P in (A, B, C)]
    free = np.zeros(n)
    for t in range(n):
        facing = ways @ N[t]
        got = 0
        for j, d in enumerate(ways):
            if abs(facing[j]) < 0.12:
                continue
            o = spots[j % 4][t] + N[t] * (eps if facing[j] > 0 else -eps)
            if tree.ray_cast(Vector(o), Vector(d))[0] is None:
                got += 1
        free[t] = got / 20
    near = np.zeros(len(V), bool)                              # a hidden triangle stays if one beside it is seen
    near[tris[free > 0].ravel()] = True
    stay = near[tris].any(1)
    slots = np.zeros(n, np.int32)
    me.polygons.foreach_get("material_index", slots)
    worth = np.array([FAIR.get(m.name.split(".")[0], 1.0) for m in me.materials])[slots]
    seen = area * np.minimum(1, free * 3) * stay
    count = len(ids)
    have = np.bincount(body, stay, count).astype(int)
    a = np.bincount(body, seen * worth ** 1.7, count)
    order = np.argsort(-a)
    least = np.minimum(have, 10)
    kept, used = [], 0
    for b in order:
        if have[b] == 0 or a[b] < 0.0006 * a.sum() or used + least[b] > 0.62 * target:
            continue
        kept.append(b)
        used += least[b]
    kept = np.array(kept)
    w = a[kept] ** 0.58
    share, open_ = least[kept].astype(float), np.ones(len(kept), bool)
    for _ in range(12):                                        # bodies that are full or at their least leave the rest to the others
        rest = target - share[~open_].sum()
        want = rest * w / max(w[open_].sum(), 1e-12)
        full = open_ & ((want >= have[kept]) | (want <= least[kept]))
        share[open_] = np.clip(want, least[kept], have[kept])[open_]
        if not full.any():
            break
        open_ &= ~full
    share *= min(1.0, target / share.sum())
    made = []
    for b, goal in zip(kept, share):
        bm = bmesh.new()
        bm.from_mesh(me)
        bm.faces.ensure_lookup_table()
        bmesh.ops.delete(bm, geom=[bm.faces[int(t)] for t in np.nonzero(~((body == b) & stay))[0]], context="FACES")
        part = bpy.data.meshes.new("body")
        bm.to_mesh(part)
        bm.free()
        for m in me.materials:
            part.materials.append(m)
        o = bpy.data.objects.new("body", part)
        bpy.context.scene.collection.objects.link(o)
        thin(o, max(4, int(round(goal))))
        made.append(o)
    bm = bmesh.new()
    for o in made:
        bm.from_mesh(o.data)
        old = o.data
        bpy.data.objects.remove(o)
        bpy.data.meshes.remove(old)
    bmesh.ops.triangulate(bm, faces=bm.faces[:])
    bm.to_mesh(me)
    bm.free()
    me.update()
    print("FAIR %s: %d bodies, %d kept, %d of %d triangles seen, now %d" % (obj.name, count, len(kept), stay.sum(), n, len(me.polygons)), flush=True)


def light_of(rich, low, target, size, cage=3.0, fair=False, mend=0.0):
    """Pictures for the light version: normal in the piece's own space as Unreal sees it, and the paint, both baked from the rich one.
    mend: where a ray met the back of a fold, the light version keeps its own normal and a plain paint; nothing gets darker than this shade."""
    obj, name = low.obj, low.name
    keep = [m.name for m in obj.data.materials]
    if fair:
        thin_fair(obj, target)
    thin(obj, target)
    me = obj.data
    me.name = name
    V, tris = hc.read_mesh(me)
    slots = np.zeros(len(tris), np.int32)
    me.polygons.foreach_get("material_index", slots)
    me.set_sharp_from_angle(angle=math.radians(50))
    while me.uv_layers:
        me.uv_layers.remove(me.uv_layers[0])
    hc.box_uvs(me, V, tris, slots, np.zeros(len(tris)), keep)
    me.uv_layers.new(name="Bake")
    me.uv_layers.active_index = 1
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=0.004, area_weight=0.4, correct_aspect=True, scale_to_bounds=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    big = rich.obj
    paint = big.data.attributes.new("RawPaint", "FLOAT_COLOR", "CORNER")
    paint.data.foreach_set("color", rich.col.ravel().astype(np.float32))
    images = {}
    old = [s.material for s in obj.material_slots], [s.material for s in big.material_slots]
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device, scene.cycles.samples = "CPU", 4
    scene.render.threads_mode, scene.render.threads = "FIXED", 5
    for o in scene.objects:
        o.hide_render = o not in (obj, big)
    for key in "NPQO" if mend else "NPQ":
        img = bpy.data.images.new(name + key, size, size, alpha=False, float_buffer=True, is_data=True)
        to, source = hc.bake_target(img), hc.bake_source(key == "Q")
        for s in obj.material_slots:
            s.material = to
        for s in big.material_slots:
            s.material = source
        bpy.ops.object.select_all(action="DESELECT")
        big.select_set(key != "O")
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        scene.render.bake.use_clear = True
        if key == "O":
            big.hide_render = True
            bpy.ops.object.bake(type="NORMAL", normal_space="OBJECT", normal_r="POS_X", normal_g="NEG_Y", normal_b="POS_Z", use_selected_to_active=False, margin=5)
        elif key == "N":
            bpy.ops.object.bake(type="NORMAL", normal_space="OBJECT", normal_r="POS_X", normal_g="NEG_Y", normal_b="POS_Z", use_selected_to_active=True, cage_extrusion=cage,
                                max_ray_distance=cage * 2.6, margin=5)
        else:
            bpy.ops.object.bake(type="EMIT", use_selected_to_active=True, cage_extrusion=cage, max_ray_distance=cage * 2.6, margin=5)
        buf = np.zeros(size * size * 4, np.float32)
        img.pixels.foreach_get(buf)
        images[key] = buf.reshape(size, size, 4)
        bpy.data.images.remove(img)
    for s, m in zip(obj.material_slots, old[0]):
        s.material = m
    for s, m in zip(big.material_slots, old[1]):
        s.material = m
    big.data.attributes.remove(big.data.attributes["RawPaint"])
    for o in scene.objects:
        o.hide_render = False
    nrm, pnt = images["N"].copy(), images["P"].copy()
    nrm[np.abs(nrm[..., :3]).sum(-1) < 0.05, :3] = (0.5, 0.5, 1.0)
    nrm[..., 3] = 1.0
    pnt[..., 3] = images["Q"][..., 0]
    if mend:
        own = images["O"][..., :3]
        used = np.abs(own).sum(-1) > 0.05
        wrong = used & (((nrm[..., :3] * 2 - 1) * (own * 2 - 1)).sum(-1) < 0.25)
        nrm[wrong, :3] = own[wrong]
        pnt[wrong, :3] = 0.62 * np.array([1.0, 0.85, 1.0])
        dim = used & (pnt[..., 0] > 0.004) & (pnt[..., 0] < mend)
        pnt[dim, :3] *= (mend / pnt[dim, 0])[:, None]
    pnt[pnt[..., :3].sum(-1) < 0.004] = (0.5, 0.5, 0.5, 0.0)
    hc.save_png(nrm, os.path.join(PICTURES, "T_" + name[3:] + "_N.png"), False)
    hc.save_png(hc.shrink(pnt), os.path.join(PICTURES, "T_" + name[3:] + "_P.png"), True)
    near = hc.nearest(rich.verts, rich.tris, rich.col, V)     # the paint once more in the corners, for a material without pictures
    col = near[tris.reshape(-1)].astype(np.float32)
    shining = np.repeat(np.isin(slots, [i for i, m in enumerate(keep) if m in SHINING]), 3)
    if shining.any():                                         # lights keep the brightness that the light drawing gave them
        own = np.zeros(len(me.loops) * 4, np.float32)
        if "Col" in me.color_attributes:
            me.color_attributes["Col"].data.foreach_get("color_srgb", own)
            col[shining] = own.reshape(-1, 4)[shining]
    while me.color_attributes:
        me.color_attributes.remove(me.color_attributes[0])
    attr = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
    attr.data.foreach_set("color_srgb", col.ravel())
    me.color_attributes.active_color_index = 0
    me.color_attributes.render_color_index = 0
    me.uv_layers.active_index = 0
    return obj


# ---------------------------------------------------------------- Cloth

def cloth(P, quads, pin, steps=60, colliders=(), stiff=6.0, bend=0.4, shrink=0.0, wind=None, gravity=1.0, self_hit=False, thick=0.012, pressure=0.0, sew=(), mass=0.25, damp=4.0,
          drag=1.5, move=None):
    """Lets a sheet fall. P in cm. pin: 0..1 for each point (1 stays). colliders: (points, faces) in cm. move(t, points) carries pinned points.
    Returns the points after steps frames."""
    scene = bpy.context.scene
    me = bpy.data.meshes.new("cloth")
    hc.fill_mesh(me, np.asarray(P) / 100.0, [np.asarray(quads)])
    obj = bpy.data.objects.new("cloth", me)
    scene.collection.objects.link(obj)
    group = obj.vertex_groups.new(name="pin")
    pin = np.asarray(pin, float)
    for level in np.unique(np.round(pin[pin > 0], 2)):
        group.add([int(i) for i in np.nonzero(np.round(pin, 2) == level)[0]], float(level), "REPLACE")
    held = [obj]
    for cv, cf in colliders:
        cm = bpy.data.meshes.new("body")
        hc.fill_mesh(cm, np.asarray(cv) / 100.0, [np.asarray(cf)])
        co = bpy.data.objects.new("body", cm)
        scene.collection.objects.link(co)
        co.modifiers.new("C", "COLLISION")
        co.collision.thickness_outer = 0.012
        co.collision.cloth_friction = 8.0
        held.append(co)
    if move is not None:
        obj.shape_key_add(name="Basis")
        key = obj.shape_key_add(name="Goal")
        key.data.foreach_set("co", (np.asarray(move) / 100.0).astype(np.float32).ravel())
        key.value = 0.0
        key.keyframe_insert("value", frame=1)
        key.value = 1.0
        key.keyframe_insert("value", frame=int(steps * 0.55))
    mod = obj.modifiers.new("Cloth", "CLOTH")
    s = mod.settings
    s.quality = 6
    s.mass = mass
    s.tension_stiffness = s.compression_stiffness = stiff
    s.shear_stiffness = stiff * 0.6
    s.bending_stiffness = bend
    s.tension_damping = s.compression_damping = damp
    s.air_damping = drag
    s.vertex_group_mass = "pin"
    s.shrink_min = shrink
    s.effector_weights.gravity = gravity
    if pressure:
        s.use_pressure, s.uniform_pressure_force = True, pressure
    c = mod.collision_settings
    c.use_collision, c.distance_min = bool(colliders), thick
    c.collision_quality = 3
    c.use_self_collision, c.self_distance_min = self_hit, thick
    mod.point_cache.frame_start, mod.point_cache.frame_end = 1, steps
    if wind is not None:
        bpy.ops.object.effector_add(type="WIND", location=(0, 0, 0))
        w = bpy.context.object
        w.rotation_mode = "QUATERNION"
        w.rotation_quaternion = Vector((0, 0, 1)).rotation_difference(Vector(wind).normalized())
        w.field.strength, w.field.noise, w.field.seed = Vector(wind).length, 1.5, 3
        held.append(w)
    scene.gravity = (0, 0, -9.81)
    scene.use_gravity = True
    for f in range(1, steps + 1):
        scene.frame_set(f)
    graph = bpy.context.evaluated_depsgraph_get()
    done = obj.evaluated_get(graph).to_mesh()
    out = np.zeros(len(done.vertices) * 3, np.float32)
    done.vertices.foreach_get("co", out)
    for o in held:
        bpy.data.objects.remove(o)
    scene.frame_set(1)
    return out.reshape(-1, 3).astype(float) * 100.0


def grid_quads(cols, rows, wrap=False):
    """Faces for points ordered [column * rows + row]."""
    i, j = np.meshgrid(np.arange(cols if wrap else cols - 1), np.arange(rows - 1), indexing="ij")
    ii = (i + 1) % cols
    return np.stack([i * rows + j, ii * rows + j, ii * rows + j + 1, i * rows + j + 1], -1).reshape(-1, 4)


def smoother(G, wrap=False, times=1):
    """Doubles a grid of points in both ways, smoothly (Catmull-Rom)."""
    for _ in range(times):
        for axis in (0, 1):
            A = np.moveaxis(G, axis, 0)
            if wrap and axis == 0:
                a, b, c, d = np.roll(A, 1, 0), A, np.roll(A, -1, 0), np.roll(A, -2, 0)
                mid = (-a + 9 * b + 9 * c - d) / 16
                out = np.empty((2 * len(A), *A.shape[1:]))
                out[0::2], out[1::2] = A, mid
            else:
                E = np.concatenate([2 * A[:1] - A[1:2], A, 2 * A[-1:] - A[-2:-1]])
                mid = (-E[:-3] + 9 * E[1:-2] + 9 * E[2:-1] - E[3:]) / 16
                out = np.empty((2 * len(A) - 1, *A.shape[1:]))
                out[0::2], out[1::2] = A, mid
            G = np.moveaxis(out, 0, axis)
    return G


def sampled(G, wrap=False):
    """fn(u, v) that reads a grid of points, for Part.skin()."""
    n, m = G.shape[:2]
    if wrap:
        G = np.concatenate([G, G[:1]])
        n += 1

    def fn(u, v):
        u, v = np.asarray(u, float), np.asarray(v, float)
        x = (u % 1.0 if wrap else np.clip(u, 0, 1)) * (n - 1)
        y = np.clip(v, 0, 1) * (m - 1)
        i, j = np.minimum(x.astype(int), n - 2), np.minimum(y.astype(int), m - 2)
        a, b = (x - i)[..., None], (y - j)[..., None]
        return (G[i, j] * (1 - a) + G[i + 1, j] * a) * (1 - b) + (G[i, j + 1] * (1 - a) + G[i + 1, j + 1] * a) * b
    return fn


# ---------------------------------------------------------------- Making, keeping, showing

def make(name, spec, hurt, hi, samples):
    """spec: dict(draw, mat, light, size, pivot)."""
    full = name + ("_Hurt" if hurt else "") + ("_HD" if hi else "")
    p = Part(full, spec["mat"], hi, hurt, spec.get("pivot", "Centre"))
    spec["draw"](p)
    p.mesh(samples, spec.get("reach", 38.0))
    return p


def keep_blend(obj, name):
    os.makedirs(CACHE, exist_ok=True)
    bpy.data.libraries.write(os.path.join(CACHE, name + ".blend"), {obj}, fake_user=True)


def from_blend(name):
    path = os.path.join(CACHE, name + ".blend")
    if not os.path.exists(path):
        return None
    with bpy.data.libraries.load(path) as (src, dst):
        dst.objects = [n for n in src.objects if n == name] or src.objects[:1]
    obj = dst.objects[0]
    bpy.context.scene.collection.objects.link(obj)
    for i, slot in enumerate(obj.material_slots):             # this run's own preview, so that looks can be tuned
        base = slot.material.name.split(".")[0]
        old = slot.material
        if old.name != base or old.library:
            slot.material = bpy.data.materials.get(base) or hc.preview(base)
    return obj


def hull_box(obj, name, grow=0.0):
    lo, hi = bounds(obj)
    row = dict(name=name, size=tuple(hi - lo), pivot="Base", collision="Solid")
    hulls = kc.add_hulls(obj, row)
    for h in hulls:
        h.data.transform(Matrix.Translation(((lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2])))
    return hulls


def facts_of(p, obj, spec, hulls, light):
    lo, hi = bounds(obj)
    out = dict(tris=len(obj.data.polygons), slots=[m.name.split(".")[0] for m in obj.data.materials], hulls=len(hulls),
               size=[round(float(x), 1) for x in hi - lo], low=[round(float(x), 1) for x in lo], high=[round(float(x), 1) for x in hi],
               sill=0, base=p.name.replace("_HD", ""), pivot=spec.get("pivot", "Joint") if spec.get("pivot") != "Centre" else "Joint",
               collision=spec.get("collision", "Off"), nanite=not light)
    if light:
        out["pictures"] = ["T_" + p.name[3:] + "_N", "T_" + p.name[3:] + "_P"]
    return out


def run(specs, order=None):
    """Command line shared by the three scripts."""
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="", help="names (without SM_), comma separated; a word with * matches the beginning")
    ap.add_argument("--skip", default="")
    ap.add_argument("--state", default="whole", help="whole,hurt")
    ap.add_argument("--quick", action="store_true", help="no contact shadow, nothing written but the cache")
    ap.add_argument("--export", action="store_true")
    ap.add_argument("--shots", default="", help="which pictures of the assembled boss, see the script")
    ap.add_argument("--samples", type=int, default=24)
    ap.add_argument("--until", type=float, default=820.0, help="starts no further piece after so many seconds")
    ap.add_argument("--todo", action="store_true", help="leaves out what the manifest already has as new as the script")
    args = ap.parse_args(argv)
    began = time.time()
    kc.reset_scene()
    words = [w for w in args.only.split(",") if w]
    skip = [w for w in args.skip.split(",") if w]
    hit = lambda n, w: n[3:].startswith(w[:-1]) if w.endswith("*") else n[3:] == w
    chosen = [n for n in specs if words and any(hit(n, w) for w in words) and not any(hit(n, w) for w in skip)]
    facts = {}
    for name in chosen:
        spec = specs[name]
        for state in args.state.split(","):
            hurt = state == "hurt"
            if hurt and spec.get("no_hurt"):
                continue
            full = name + ("_Hurt" if hurt else "")
            if args.todo and os.path.exists(os.path.join(OUT, full + ".fbx")) and os.path.exists(os.path.join(OUT, full + "_HD.fbx")) \
                    and os.path.getmtime(os.path.join(OUT, full + ".fbx")) > spec.get("since", 0):
                continue
            if time.time() - began > args.until:
                print("LATER", full, flush=True)
                continue
            t0 = time.time()
            try:
                rich = make(name, spec, hurt, True, 0 if args.quick else 16)
            except Exception:                                 # one bad recipe shall not cost the others their turn
                print("Error in", full)
                traceback.print_exc()
                for o in [o for o in bpy.data.objects if not o.name.startswith("SM_")]:
                    bpy.data.objects.remove(o)
                continue
            keep_blend(rich.obj, rich.name)
            lo, hi = bounds(rich.obj)
            print("RICH %-30s %7d tris  %s .. %s  %.0f s  %s" % (rich.name, len(rich.obj.data.polygons), np.round(lo, 1), np.round(hi, 1), time.time() - t0, ",".join(rich.mats)), flush=True)
            if args.export:
                os.makedirs(PICTURES, exist_ok=True)
                hulls = hull_box(rich.obj, rich.name) if spec.get("collision") == "Solid" else []
                kc.export_fbx([rich.obj] + hulls, os.path.join(OUT, rich.name + ".fbx"))
                facts[rich.name] = facts_of(rich, rich.obj, spec, hulls, False)
                for h in hulls:
                    bpy.data.objects.remove(h)
                low = make(name, spec, hurt, False, 0)
                drawn = len(low.obj.data.polygons)
                light_of(rich, low, spec["light"], spec.get("size", 512), spec.get("cage", 3.0), spec.get("fair", False), spec.get("mend", 0.0))
                hulls = hull_box(low.obj, low.name) if spec.get("collision") == "Solid" else []
                kc.export_fbx([low.obj] + hulls, os.path.join(OUT, low.name + ".fbx"))
                facts[low.name] = facts_of(low, low.obj, spec, hulls, True)
                print("LIGHT %-29s %7d tris (drawn %d)  %.0f s" % (low.name, len(low.obj.data.polygons), drawn, time.time() - t0), flush=True)
                keep_blend(low.obj, low.name)
                keep_facts(facts)
                facts = {}
                for h in hulls:
                    bpy.data.objects.remove(h)
                bpy.data.objects.remove(low.obj)
            bpy.data.objects.remove(rich.obj)
            bpy.ops.outliner.orphans_purge(do_recursive=True)
    print("MADE after %.0f s" % (time.time() - began), flush=True)
    return args


def keep_facts(facts):
    """Into the manifest, one job after the other, since several can run side by side."""
    import msvcrt
    os.makedirs(CACHE, exist_ok=True)
    with open(os.path.join(CACHE, "manifest.lock"), "a+") as lock:
        for _ in range(600):
            try:
                lock.seek(0)
                msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
                break
            except OSError:
                time.sleep(0.1)
        kc.update_manifest(OUT, facts, "manifest_bosses.json")
        lock.seek(0)
        try:
            msvcrt.locking(lock.fileno(), msvcrt.LK_UNLCK, 1)
        except OSError:
            pass


def keep_joints(boss, joints, poses):
    """Art/Export5/Bosses/joints_<boss>.json: how the parts hang together, for the one who writes the code, in Unreal's axes."""
    import json
    os.makedirs(OUT, exist_ok=True)
    rows = [dict(joint=n, parent=p or "", offset=[round(float(x), 2) for x in at], roll_pitch_yaw=[round(float(x), 2) for x in rot], mesh=mesh, mirror_y=bool(m)) for n, (p, at, rot, mesh, m) in joints.items()]
    text = json.dumps(dict(boss=boss, joints=rows, poses={k: {j.rstrip("@") + (" offset" if j.endswith("@") else ""): list(v) for j, v in q.items()} for k, q in poses.items()}), indent=1)
    with open(os.path.join(OUT, "joints_%s.json" % boss.lower()), "w", encoding="utf-8") as f:
        f.write(text)


def with_pictures(obj, name):
    """The light version as the game shows it: its slots read the baked paint and the baked normal on the second UV set."""
    paths = [os.path.join(PICTURES, "T_%s_%s.png" % (name[3:], key)) for key in "PN"]
    if not all(map(os.path.exists, paths)) or "Bake" not in obj.data.uv_layers:
        print("NO PICTURES", name)
        return
    img = [bpy.data.images.load(q, check_existing=True) for q in paths]
    for m in img:
        m.colorspace_settings.name = "Non-Color"
    img[0].alpha_mode = "CHANNEL_PACKED"
    for slot in obj.material_slots:
        mat = slot.material.copy()
        slot.material = mat
        t = mat.node_tree
        uv = t.nodes.new("ShaderNodeUVMap")
        uv.uv_map = "Bake"
        tex = []
        for m in img:
            n = t.nodes.new("ShaderNodeTexImage")
            n.image = m
            t.links.new(uv.outputs[0], n.inputs[0])
            tex.append(n)
        for link in list(t.links):                             # paint: the numbers as they are, no gamma
            if link.from_node.type == "VERTEX_COLOR":
                if link.to_node.type == "GAMMA":
                    link.to_node.inputs[1].default_value = 1.0
                src = tex[0].outputs[0] if link.from_socket == link.from_node.outputs[0] else tex[0].outputs[1]
                t.links.new(src, link.to_socket)
        split, join = t.nodes.new("ShaderNodeSeparateColor"), t.nodes.new("ShaderNodeCombineColor")
        turn = t.nodes.new("ShaderNodeMath")                   # Unreal's Y looks the other way
        turn.operation = "SUBTRACT"
        turn.inputs[0].default_value = 1.0
        nm = t.nodes.new("ShaderNodeNormalMap")
        nm.space = "OBJECT"
        t.links.new(tex[1].outputs[0], split.inputs[0])
        t.links.new(split.outputs[0], join.inputs[0])
        t.links.new(split.outputs[1], turn.inputs[1])
        t.links.new(turn.outputs[0], join.inputs[1])
        t.links.new(split.outputs[2], join.inputs[2])
        t.links.new(join.outputs[0], nm.inputs["Color"])
        for n in list(t.nodes):
            if n.type == "BSDF_PRINCIPLED":
                sock = n.inputs["Normal"]
                if sock.links and sock.links[0].from_node.type == "BUMP":
                    sock = sock.links[0].from_node.inputs["Normal"]
                t.links.new(nm.outputs[0], sock)


def place(joints, state="", light=False, turn=None, scale=1.0, skip=(), swap=None):
    """Hangs the kept parts on their joints. joints: name -> (parent, (x, y, z), (roll, pitch, yaw), part, mirrored), in Unreal's axes."""
    world, out = {}, []
    turn = turn or {}
    for name, (parent, at, rot, part, mirror) in joints.items():
        r = tuple(a + b for a, b in zip(rot, turn.get(name, (0, 0, 0))))
        if name + "@" in turn:
            at = tuple(a + b for a, b in zip(at, turn[name + "@"]))
        m = kc.T(at[0], -at[1], at[2]) @ kc.RZ(-r[2]) @ kc.RY(-r[1]) @ kc.RX(r[0]) if any(r) else kc.T(at[0], -at[1], at[2])
        world[name] = (world[parent] if parent else Matrix.Identity(4)) @ m
        if (swap or {}).get(name):
            part = swap[name]
        if not part or name in skip:
            continue
        tail = "" if light else "_HD"
        obj = from_blend(part + state + tail) or from_blend(part + tail)
        if obj is None:
            print("NOT KEPT", part + state + tail)
            continue
        if light:
            with_pictures(obj, obj.name.split(".")[0])
        obj.matrix_world = Matrix.Scale(scale, 4) @ world[name] @ (Matrix.Diagonal((1, -1, 1, 1)) if mirror else Matrix.Identity(4))
        out.append(obj)
    bpy.context.view_layer.update()
    return out, world


def ground(z=0.0, mat="Slate"):
    """A plain floor of worn slabs for pictures."""
    p = Part("Ground", mat)

    def fn(U, W):
        x, y = np.abs(((U + 50) % 100) - 50), np.abs(((W + 50) % 100) - 50)
        gap = np.minimum(50 - x, 50 - y)
        return dict(h=z - 1.5 * (1 - sm(0.5, 3.0, gap)) + 0.4 * pn(V3(U, W, 0), 30, 3), shade=0.62 + 0.25 * sm(0, 4, gap))
    p.field("z", -700, 700, -700, 700, 5.0, fn, skirt=z - 5)
    return p.mesh(0)


def picture(objs, path, yaw=-45 + 180, pitch=52, width=900, height=900, samples=40, span=None, lamps=(), key=6.5, fill=1.3, sky=0.75, aim=None, skycolour=(0.16, 0.20, 0.26), sun=None):
    """yaw: compass angle from which the camera looks, in Blender's axes. A boss looks along +X, so 0 is from the front."""
    scene = bpy.context.scene
    hc.clear_extras()
    kc.setup_render(width, height, samples)
    scene.render.threads = 5
    bg = scene.world.node_tree.nodes["Background"]
    bg.inputs[0].default_value, bg.inputs[1].default_value = (*skycolour, 1), sky
    for o in scene.objects:
        o.hide_render = o not in objs
    for mat in bpy.data.materials:                             # mist as it is in the game: the paint says how thick
        if mat.name.startswith("Veil") and mat.use_nodes and "Thick" not in mat.node_tree.nodes:
            t = mat.node_tree
            col, sep, mul = t.nodes.new("ShaderNodeVertexColor"), t.nodes.new("ShaderNodeSeparateColor"), t.nodes.new("ShaderNodeMath")
            col.layer_name, mul.name, mul.operation = "Col", "Thick", "MULTIPLY"
            mul.inputs[1].default_value = 0.35
            t.links.new(col.outputs[0], sep.inputs[0])
            t.links.new(sep.outputs[0], mul.inputs[0])
            t.links.new(mul.outputs[0], next(n for n in t.nodes if n.type == "BSDF_PRINCIPLED").inputs["Alpha"])
    figure = [o for o in objs if not o.name.startswith("Ground")]
    pts = np.concatenate([(np.array(o.matrix_world)[:3, :3] @ np.array([c[:] for c in o.bound_box]).T).T + np.array(o.matrix_world)[:3, 3] for o in figure])
    _, right, up, away = kc.ortho_camera(yaw, pitch, 100)
    xs, ys = pts @ np.array(right), pts @ np.array(up)
    cam = scene.camera
    if aim is None:
        mid = right * float((xs.max() + xs.min()) / 2) + up * float((ys.max() + ys.min()) / 2)
    else:
        mid = Vector(aim) - away * Vector(aim).dot(away)
    cam.location = mid + away * 3000
    cam.data.clip_end = 20000
    cam.data.ortho_scale = span or 1.08 * max(np.ptp(xs), np.ptp(ys) * width / height)
    kc.add_sun(sun or -(away * 0.5 + up * 0.9 - right * 1.2), key, (1.0, 0.87, 0.68), 4)
    kc.add_sun(-(right * 1.2 + up * 0.3 + away * 0.2), fill, (0.50, 0.75, 1.0), 14)
    kc.add_sun(away * 0.8 - up * 0.7, fill * 0.8, (0.75, 0.80, 1.0), 10)
    for at, power, colour in lamps:
        lamp = bpy.data.lights.new("Lamp", "POINT")
        lamp.energy, lamp.shadow_soft_size, lamp.color = power, 6, colour
        o = bpy.data.objects.new("Lamp", lamp)
        o.location = at
        scene.collection.objects.link(o)
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    for o in scene.objects:
        o.hide_render = False
    print("PICTURE", path, flush=True)
