"""Harbour of round four: the tools shared by art4b_harbour_places.py and art4b_harbour_things.py.

One Piece is built twice from the same lines: hi=True gives the rich mesh (dense timber with grain, splits and broken edges,
laid rope, real leaves), hi=False the light one. Normals and paint of the rich one are baked for the light one.
Axes as everywhere: +X is the front, Blender's Y is minus Unreal's Y, 1 unit is 1 cm.
"""
import math
import os
import random
import sys
import time
import zlib

import bpy
import numpy as np
from mathutils import Matrix, Vector

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import kit_common as kc  # noqa: E402
import kit_hd_core as hc  # noqa: E402
import kit_hd_props as hp  # noqa: E402
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar, smooth01, wob  # noqa: E402,F401
from kit_hd_core import cells, fbm, mix, pn, sm  # noqa: E402,F401

TAU = math.tau
LIGHT_MOST = 7900
I4 = Matrix.Identity(4)
_preview = hc.preview


def preview(name):
    fresh = bpy.data.materials.get(name) is None
    mat = _preview(name)
    if fresh:
        bsdf = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        if name == "Pane":
            bsdf.inputs["Alpha"].default_value = 0.16
            bsdf.inputs["Roughness"].default_value = 0.12
        if name == "Amber":
            bsdf.inputs["Emission Strength"].default_value = 2.4
    return mat


hc.preview = preview


def frame(a, b, up=(0, 0, 1)):
    """X runs from a to b, Z as near to up as it can be, the origin in the middle."""
    a, b = Vector(a), Vector(b)
    x = (b - a).normalized()
    up = Vector(up)
    if abs(up.normalized().dot(x)) > 0.97:
        up = Vector((1, 0, 0)) if abs(x.x) < 0.7 else Vector((0, 1, 0))
    z = (up - x * up.dot(x)).normalized()
    y = z.cross(x)
    m = Matrix((x, y, z)).transposed().to_4x4()
    m.translation = (a + b) / 2
    return m


def closed(top, low, nu, nv, rim=False):
    """Two sheets of (nv+1) x (nu+1) points as one thin body, each side with its own points. rim closes the edge as well."""
    r = nu + 1
    i, j = np.meshgrid(np.arange(nv), np.arange(nu), indexing="ij")
    q = np.stack([i * r + j, i * r + j + 1, (i + 1) * r + j + 1, (i + 1) * r + j], -1).reshape(-1, 4)
    V = np.concatenate([top.reshape(-1, 3), low.reshape(-1, 3)])
    n = len(top.reshape(-1, 3))
    F = [q[:, ::-1], q + n]
    if rim:
        a, b = np.arange(nv), np.arange(nu)
        loop = np.concatenate([np.stack([a * r, (a + 1) * r], -1), np.stack([(a + 1) * r + nu, a * r + nu], -1), np.stack([b + 1, b], -1), np.stack([nv * r + b, nv * r + b + 1], -1)])
        F.append(np.stack([loop[:, 0], loop[:, 1], loop[:, 1] + n, loop[:, 0] + n], -1))
    return V, np.concatenate(F)


LEAVES = {  # half widths along the leaf, of a leaf 1 long; droop; fold; teeth
    "oval": ((0.02, 0.17, 0.25, 0.24, 0.16, 0.01), 0.22, 0.10, 0.0),
    "long": ((0.03, 0.07, 0.09, 0.085, 0.05, 0.005), 0.55, 0.05, 0.0),
    "round": ((0.05, 0.36, 0.48, 0.47, 0.34, 0.03), 0.16, -0.10, 0.0),
    "heart": ((0.20, 0.42, 0.42, 0.30, 0.15, 0.01), 0.30, 0.12, 0.0),
    "frond": ((0.02, 0.15, 0.19, 0.16, 0.10, 0.01), 0.65, 0.06, 0.75),
    "petal": ((0.05, 0.13, 0.24, 0.27, 0.20, 0.03), -0.35, 0.20, 0.0),
}


def leaf_shape(kind, hi, fine=1.0):
    """A leaf 1 long along +X, face up, stalk at 0."""
    wide, droop, fold, teeth = LEAVES[kind]
    nu, nv = (4, int(9 * fine) if not teeth else 30) if hi else (2, 3 if kind in ("long", "frond") else 2)
    t = np.linspace(0, 1, nv + 1)
    if not hi and nv == 2:
        t = np.array([0.0, 0.45, 1.0])
    w = np.interp(t, np.linspace(0, 1, len(wide)), wide)
    u = np.linspace(-1, 1, nu + 1)
    tt, uu = np.meshgrid(t, u, indexing="ij")
    ww = w[:, None] * (1.0 if hi else 1.15)
    if teeth and hi:
        ww = ww * (1 - teeth * (0.5 + 0.5 * np.cos(tt * 14 * TAU)) * np.abs(uu))
    x = tt - 0.18 * droop * tt ** 2 * (1 if droop > 0 else -1)
    y = uu * ww
    z = 0.10 * np.sin(tt * 2.4) - droop * tt ** 2.2 + fold * np.abs(uu) * ww * 2
    if hi:
        z = z + 0.018 * np.sin(tt * 19 + np.abs(uu) * 5) * np.abs(uu) - 0.02 * np.exp(-(uu * 5) ** 2)
    P = np.stack([x, y, z], -1)
    return closed(P + [0, 0, 0.006], P - [0, 0, 0.006], nu, nv)


class Piece(hc.Hd):
    def __init__(self, name, mat, hi, pivot="Base"):
        super().__init__(dict(name=name, mat=mat, size=(1, 1, 1), pivot=pivot, standin="Box", collision="Off"))
        self.hi, self.fine = hi, 1.0
        self.k = hp.HdKit(name, mat, hi, "Plain", {"Heart_Plain": "Amber", "Trim_Plain": "Steel"})
        self.tally = {}
        self.blocks, self.lights, self.sockets, self.spikes = [], [], {}, []

    def seed(self, *where):
        """Dice that depend on the place of a part and not on how many were thrown before, so that both versions agree."""
        flat = []
        for w in where:
            flat += [round(float(x), 2) + 0.0 for x in w] if isinstance(w, (tuple, list, Vector)) else [w]
        return random.Random(zlib.crc32(f"{self.name}{flat}".encode()))

    def add(self, V, F, *rest, **kw):
        who = sys._getframe(1).f_code.co_name
        F = np.asarray(F, int)
        self.tally[who] = self.tally.get(who, 0) + len(F) * (F.shape[1] - 2)
        super().add(V, F, *rest, **kw)

    # ---- facts for the code
    def block(self, size, at, yaw=0.0):
        """A box nobody walks through."""
        self.blocks.append((tuple(size), tuple(at), yaw))

    def socket(self, name, at, yaw=0.0):
        self.sockets[name] = (tuple(round(float(x), 1) for x in at), round(yaw, 1))

    # ---- timber
    def timber(self, a, b, w, h, mat="Wood", shade=None, up=(0, 0, 1), rough=1.0, split=1.0, bow=0.0, cover=0.0, res=1.0, c=None, seed=None):
        """A sawn plank or beam from a to b, w across and h thick."""
        rng = self.seed(a, b, w, seed)
        sh = rng.uniform(0.74, 1.0) if shade is None else shade
        M = frame(a, b, up)
        L = (Vector(b) - Vector(a)).length
        s = rng.uniform(1, 90)
        if not self.hi:
            c = (min(1.4, 0.2 * min(w, h)) if min(w, h) >= 8.5 else 0) if c is None else c
            self.k.box((L, w, h), M=M, c=c, mat=mat, sh=sh, cover=cover if not callable(cover) else 0.0)
            return M
        f = res / self.fine
        step = (max(2.2, min(8.0, L / 46)) * f, max(1.3, w / 17) * f, max(1.3, h / 6) * f)
        P, F = hc.lattice((-L / 2, -w / 2, -h / 2), (L / 2, w / 2, h / 2), step)
        half = np.array([L, w, h]) / 2
        r = min(1.3, 0.28 * min(w, h))
        q = np.clip(P, -(half - r), half - r)
        d = P - q
        n = d / np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1e-9)
        X = q + n * r
        G = P * np.array([0.045, 1.0, 0.7]) + s
        lift = 0.17 * pn(G, 1.9, s) + 0.24 * pn(G, 4.6, s + 1) - 0.62 * sm(0.15, 0.0, np.abs(pn(G, 3.9, s + 2))) * sm(-0.2, 0.25, pn(P * [0.3, 1, 1] + s, 24, s + 9))
        edge = np.sort(np.abs(d) / r, axis=1)[:, 1]
        bite = np.maximum(0, pn(P * [0.22, 1, 1] + s, 4.5, s + 5) - 0.12) + 1.6 * np.maximum(0, pn(P + s, 13, s + 6) - 0.42)
        lift = lift - edge * bite * 2.6
        flat = np.abs(n[:, 2]) > 0.55
        for end in (-1, 1):                                   # long cracks that begin at the ends
            for _ in range(int(split * rng.choice((0, 1, 1, 2)))):
                y0, far = rng.uniform(-0.36, 0.36) * w, rng.uniform(0.10, 0.34) * min(L, 240)
                gap = L / 2 - end * P[:, 0]
                off = np.abs(P[:, 1] - y0 - 1.6 * pn(P * [1, 0, 0] + s, 21, s + 7))
                inside = sm(far, far * 0.55, gap)
                lift = lift - np.where(flat, 2.2, 0.0) * sm(0.9 + 0.5 * step[1], 0.1, off) * inside
        for _ in range(rng.choice((0, 1, 1, 2)) if w > 9 else 0):      # knots
            x0, y0, rr = rng.uniform(-0.45, 0.45) * L, rng.uniform(-0.3, 0.3) * w, rng.uniform(1.6, 3.0)
            q_ = np.hypot((P[:, 0] - x0) * 0.55, P[:, 1] - y0)
            lift = lift + np.where(flat, 1.0, 0.0) * (0.55 * sm(rr * 1.5, rr * 0.6, q_) - 0.7 * np.exp(-((q_ - rr) / 0.55) ** 2))
        X = X + n * (lift * rough)[:, None]
        X[:, 0] += np.abs(n[:, 0]) * 1.0 * pn(P * [0, 1, 1] + s, 5, s + 8) * rough
        if bow:
            X[:, 2] += bow * (1 - (2 * P[:, 0] / L) ** 2)
        self.add(X, F, mat, None, sh * (1 + 0.10 * pn(P * [0.1, 1, 1] + s, 9, s)), cover, 1.0, False, M)
        return M

    def nail(self, at, way=(0, 0, 1), r=1.5):
        self.spikes.append((Vector(at), Vector(way), r))

    def deck(self, x0, x1, y0, y1, z=0.0, along="x", width=29.0, thick=6.0, beams=3, cut=0.35, hollow=0.8, nails=True, res=1.0, cover=None, ragged=3.0):
        """Uneven planks on crossbeams. z is the walking level."""
        rng = self.seed(x0, x1, y0, y1, z)
        lo, hi = (y0, y1) if along == "x" else (x0, x1)
        a0, a1 = (x0, x1) if along == "x" else (y0, y1)
        point = (lambda a, b, c: (a, b, c)) if along == "x" else (lambda a, b, c: (b, a, c))
        count = max(1, round((hi - lo) / width))
        rows = [rng.uniform(0.84, 1.16) for _ in range(count)]
        total, at = sum(rows), lo
        spots = [lerp(a0 + 14, a1 - 14, i / (beams - 1)) for i in range(beams)] if beams > 1 else [(a0 + a1) / 2]
        for i, share in enumerate(rows):
            w = share / total * (hi - lo)
            ends = [(a0 + rng.uniform(-ragged, ragged), a1 + rng.uniform(-ragged, ragged))]
            if rng.random() < cut and len(spots) > 2:
                s = rng.choice(spots[1:-1])
                ends = [(ends[0][0], s - 0.5), (s + 0.5, ends[0][1])]
            for p, q in ends:
                drop = rng.uniform(0, hollow)
                self.timber(point(p, at + w / 2, z - thick / 2 - drop), point(q, at + w / 2, z - thick / 2 - drop + rng.uniform(-0.3, 0.3)), w - rng.uniform(0.9, 2.0), thick,
                            shade=rng.uniform(0.86, 1.18), res=res, cover=rng.uniform(0, 0.22) if cover is None else cover)
                for s in spots:
                    if nails and p + 5 < s < q + 0.1 or p < s < q - 5:
                        for e in (-0.28, 0.28):
                            self.nail(point(s + rng.uniform(-2, 2) + (4 if s - p < 5 else -4 if q - s < 5 else 0), at + w * (0.5 + e), z - drop + 0.1))
            at += w
        for s in spots:
            self.timber(point(s, lo + 4, z - thick - 5.4), point(s, hi - 4, z - thick - 5.4), 13, 10, shade=0.62, res=1.5)

    def floats(self, spots, r=17.0, long_=110.0, z=-31.0, along="y"):
        """Casks under a raft, seen at its rim."""
        for i, (x, y) in enumerate(spots):
            m = T(x, y, z) @ (RX(90) if along == "y" else RY(90)) @ T(0, 0, -long_ / 2)
            prof = [(0, 3), (r * 0.74, 3), (r * 0.76, 0), (r * 0.82, 0)] + [(r * (0.82 + 0.18 * math.sin(math.pi * j / 6) ** 0.8), long_ * j / 6) for j in range(1, 6)] + [(r * 0.82, long_), (r * 0.76, long_), (r * 0.74, long_ - 3), (0, long_ - 3)]
            if self.hi:
                self.k.lathe(prof, 26, M=m, mat="Wood", sh=0.6, cover=0.6, ang=40)
                for f in (0.12, 0.32, 0.68, 0.88):
                    rr = r * (0.82 + 0.18 * math.sin(math.pi * f) ** 0.8)
                    self.k.torus(rr * 1.0, 1.1, M=m @ T(0, 0, long_ * f), seg=22, sides=5, mat="Rust", sh=0.7)
            else:
                kc.Kit.lathe(self.k, [(r * 0.8, 0), (r, long_ / 2), (r * 0.8, long_)], 8, M=m, mat="Wood", sh=0.5, cover=0.6)

    def pole(self, a, b, r, mat="Wood", shade=None, taper=0.92, rough=0.05, cover=0.0, seg=None, head=True, bend=0.0):
        """A round pile or spar, not quite straight."""
        rng = self.seed(a, b)
        sh = rng.uniform(0.82, 1.0) if shade is None else shade
        a, b = Vector(a), Vector(b)
        L = (b - a).length
        m = aim(b - a, a)
        if not self.hi:
            kc.Kit.lathe(self.k, [(r, 0), (r * taper, L - r * 0.25), (r * taper * 0.8, L)] if head and r > 3.5 else [(r, 0), (r * taper, L)], seg or (8 if r > 3 else 6), M=m, mat=mat, sh=sh, ang=50)
            return
        n = max(6, min(70, int(L / max(1.6, r * 0.45))))
        side = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), 0)) * bend
        path = [m @ (Vector((0, 0, L * i / n)) + side * math.sin(math.pi * i / n)) for i in range(n + 1)]
        rad = [r * lerp(1, taper, i / n) * (1.0 if not head or i < n - 1 else 0.93 if i == n - 1 else 0.72) for i in range(n + 1)]
        self.tube([tuple(p) for p in path], np.array(rad), max(12, min(30, int(r * 3.2))), mat, rough, max(3.0, r * 1.1), seed=rng.uniform(1, 90), shade=sh, cover=cover, wear=0.9)

    def strakes(self, fn, count, nv=70, t=2.8, lap=0.16, mat="Wood", shade=(0.76, 1.0), over=1.8, low=(1, 12), cover=0.0, M=None, skip=()):
        """A clinker hull: boards along v that overlap like tiles. fn(U, V) -> points; the side with the normal dU x dV is outside."""
        for i in range(count):
            rng = self.seed("strake", i, count, t, nv)
            s, sh = rng.uniform(1, 90), rng.uniform(*shade)
            if i in skip:
                continue
            nu, n = (7, nv) if self.hi else low
            u = np.linspace(i / count, min(1.0, (i + 1 + lap) / count), nu + 1)
            v = np.linspace(0, 1, n + 1)
            U, W = np.meshgrid(u, v)
            P = fn(U, W)
            e = 1e-3
            N = np.cross(fn(U + e, W) - fn(U - e, W), fn(U, W + e) - fn(U, W - e))
            N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-9)
            f = (U * count - i)
            up = over * (1 - f) + t / 2 if i < count / 2 else over * f + t / 2
            if self.hi:
                G = np.stack([U * count * 14, W * nv * 0.35, 0 * U + s], -1)
                up = up + 0.22 * pn(G, 2.2, s) - 0.55 * sm(0.14, 0.0, np.abs(pn(G, 4.0, s + 1))) - 1.2 * np.maximum(0, pn(G * [1, 2, 1], 7, s + 2) - 0.3) * (np.abs(f - 0.55) > 0.42)
            Q, F = closed(P + N * up[..., None] if isinstance(up, np.ndarray) else P + N * up, P + N * ((up if isinstance(up, np.ndarray) else 0) - t)[..., None], nu, n, True)
            self.add(Q, F, mat, None, sh, cover, 1.0, False, M)

    def wattle(self, a, b, h=62.0, gap=21.0, r=1.7):
        """A hurdle of rods woven between stakes, on the ground line a - b."""
        a, b = Vector((*a, 0)), Vector((*b, 0))
        L = (b - a).length
        way = (b - a) / L
        side = Vector((-way.y, way.x, 0))
        rng = self.seed("wattle", a, b)
        n = max(2, round(L / gap))
        for i in range(n + 1):
            q = a + way * L * i / n
            self.pole(q + Vector((0, 0, -6)), q + Vector((rng.uniform(-2, 2), rng.uniform(-2, 2), h * rng.uniform(1.02, 1.16))), r * 1.5, cover=0.2, head=False, seg=5)
        rows = int(h / (r * 2.15))
        for j in range(rows):
            z = r * 1.2 + j * r * 2.15 + rng.uniform(-0.4, 0.4)
            sh, ends = rng.uniform(0.7, 1.05), (rng.uniform(-9, 2), rng.uniform(-2, 9))
            if self.hi:
                m = max(8, n * 5)
                pts = []
                for i in range(m + 1):
                    t = i / m
                    x = lerp(ends[0], L + ends[1], t)
                    pts.append(a + way * x + side * (r * 1.9 * math.cos(math.pi * x / (L / n)) * (1 if j % 2 else -1)) + Vector((0, 0, z + 0.7 * wob((x, z, j), 14, 3))))
                kc.Kit.sweep(self.k, pts, [r * 0.8, r, r * 0.7], 7, mat="Wood", sh=sh, wear=0.15)
            elif j % 3 == 0:
                z += r * 2.15
                self.k.box((L, r * 2.2, r * 6.0), M=frame(a + Vector((0, 0, z)), b + Vector((0, 0, z))) , c=0, mat="Wood", sh=sh)

    # ---- rope
    def rope(self, pts, r=1.8, mat="Linen", sh=0.9):
        """Three strands laid round each other: one tube with a turning three-lobed outline."""
        pts = [Vector(q) for q in pts]
        if not self.hi:
            kc.Kit.sweep(self.k, pts, r, 5, mat=mat, sh=sh)
            return
        long_ = sum((b - a).length for a, b in zip(pts, pts[1:]))
        n = int(max(8, min(260, long_ / (r * 1.15))))
        sec = [((0.92 + 0.24 * abs(math.cos(1.5 * TAU * i / 12))) * math.cos(TAU * i / 12), (0.92 + 0.24 * abs(math.cos(1.5 * TAU * i / 12))) * math.sin(TAU * i / 12)) for i in range(12)]
        kc.Kit.sweep(self.k, curve(pts, n), r, section=sec, twist=360 * long_ / (r * 9), mat=mat, sh=sh, ang=60, wear=0.0)

    def slack(self, a, b, sag, r=1.8, n=7, **kw):
        a, b = Vector(a), Vector(b)
        self.rope([a.lerp(b, i / (n - 1)) - Vector((0, 0, sag * 4 * (i / (n - 1)) * (1 - i / (n - 1)))) for i in range(n)], r, **kw)

    def lash(self, m, r, turns=4, thick=1.6, mat="Linen"):
        rng = self.seed(m.translation)
        if self.hi:
            path = [m @ Vector(polar(r + thick * 0.55, 24 * i, thick * 1.9 * (i / 15 - turns / 2))) for i in range(15 * turns + 1)]
            kc.Kit.sweep(self.k, path, thick, 8, mat=mat, sh=rng.uniform(0.8, 1.0), wear=0.0)
        else:
            kc.Kit.lathe(self.k, [(r * 0.98, -thick * turns), (r + thick * 1.3, -thick * turns * 0.8), (r + thick * 1.3, thick * turns * 0.8), (r * 0.98, thick * turns)], 8, M=m, mat=mat, sh=0.86, ang=50)

    def coil(self, x, y, z, R=17.0, r=2.2, rounds=4, mat="Linen"):
        rng = self.seed(x, y, z)
        for i in range(rounds if self.hi else max(1, rounds // 2)):
            q = R - 1.2 * i + rng.uniform(-0.8, 0.8)
            m = T(x + rng.uniform(-1, 1), y + rng.uniform(-1, 1), z + r + r * 1.8 * i * (1 if self.hi else 2)) @ RX(rng.uniform(-3, 3))
            if self.hi:
                self.rope([m @ Vector(polar(q, 15 * j)) for j in range(25)], r, mat)
            else:
                kc.Kit.torus(self.k, q, r * (1.6 if rounds > 1 else 1), M=m, seg=12, sides=5, mat=mat, sh=0.85)
        if self.hi:
            self.rope([(x + R, y, z + r), (x + R * 1.5, y + R * 0.4, z + r), (x + R * 1.4, y + R * 1.2, z + r), (x + R * 2.0, y + R * 1.5, z + r)], r, mat)

    # ---- metal, glass
    def lantern(self, at, r=8.0, h=22.0, mat="Brass", hang=0.0, light=1.0, glow=1.0):
        """at is the middle of the light. A cage, a cap like a bell, glass drop with a live core."""
        k, (x, y, z) = self.k, at
        t = T(x, y, z)
        k.lathe([(r * 0.5, -h * 0.68), (r * 0.98, -h * 0.60), (r * 1.02, -h * 0.50), (r * 0.8, -h * 0.44), (0, -h * 0.44)], 14 if self.hi else 8, M=t, mat=mat)
        k.lathe([(r * 0.66, -h * 0.44), (r * 0.86, -h * 0.12), (r * 0.80, h * 0.20), (r * 0.5, h * 0.42)], 14 if self.hi else 7, M=t, mat="Amber", sh=glow, ang=80)
        k.lathe([(r * 1.18, h * 0.40), (r * 1.22, h * 0.47), (r * 0.92, h * 0.60), (r * 0.42, h * 0.72), (r * 0.36, h * 0.84), (r * 0.18, h * 0.90), (0, h * 0.90)], 16 if self.hi else 8, M=t, mat=mat)
        if self.hi:
            for i in range(5):
                k.sweep(curve([t @ Vector(polar(r * f, 72 * i + 20, h * g)) for f, g in ((0.94, -0.52), (1.12, 0.0), (1.04, 0.44))], 8), 0.55, 6, mat=mat)
            k.torus(r * 1.10, 0.5, (x, y, z), 22, 6, mat=mat)
            for i in range(10):
                self.nail(t @ Vector(polar(r * 1.18, 36 * i, h * 0.44)), polar(1, 36 * i), 0.7)
            k.torus(r * 0.36, 0.75, M=t @ T(0, 0, h * 1.02) @ RX(90), seg=14, sides=6, mat=mat)
        elif r > 9:
            for i in range(4):
                k.box((0.8, 0.8, h), M=t @ RZ(90 * i + 45) @ T(r * 1.02, 0, 0), c=0, mat=mat)
        if hang:
            if self.hi:
                k.chain([(x, y, z + h * 1.12), (x, y, z + h * 1.12 + hang)], 1.5, mat="Rust")
            else:
                k.box((1, 1, hang + h * 0.2), (x, y, z + h * 0.92 + hang / 2), c=0, mat="Rust")
        if light:
            self.lights.append(((round(x, 1), round(y, 1), round(z, 1)), light))

    def pane(self, corners, t=0.5):
        """A flat window of four corners, in order."""
        c = [Vector(p) for p in corners]
        n = (c[1] - c[0]).cross(c[3] - c[0]).normalized() * t / 2
        V = [tuple(p + n) for p in c] + [tuple(p - n) for p in c]
        self.add(np.array(V), np.array([(0, 1, 2, 3), (7, 6, 5, 4)]), "Pane", None, 0.9, 0, 0)

    def bar(self, a, b, r=1.4, mat="Brass", sh=1.0, sides=None):
        k = self.k
        if self.hi:
            k.sweep([a, Vector(a).lerp(Vector(b), 0.5), b], r, 8, mat=mat, sh=sh)
        else:
            m = frame(a, b)
            k.box(((Vector(b) - Vector(a)).length, r * 1.8, r * 1.8), M=m, c=0, mat=mat, sh=sh)

    # ---- turned things with a skin
    def urn(self, prof, M=I4, mat="Shell", seg=72, relief=None, sh=1.0, cover=0.0, dents=0.25, low=14, step=1.2):
        """prof: (radius, height) from the foot up and down again inside. relief(angle, height) -> cm outwards."""
        if not self.hi:
            kc.Kit.lathe(self.k, prof, low, M=M, mat=mat, sh=sh, cover=cover if not callable(cover) else 0.0, ang=50)
            return
        wide = max(q[0] for q in prof)
        seg, step = min(seg, max(26, int(wide * 2.2))), max(0.75, min(step, wide * 0.05))
        pts = [np.array(prof[0], float)]
        for a, b in zip(prof, prof[1:]):
            a, b = np.array(a, float), np.array(b, float)
            n = max(1, int(np.linalg.norm(b - a) / step))
            pts += [a + (b - a) * (i + 1) / n for i in range(n)]
        R = np.array(pts)
        for _ in range(2):
            R[1:-1] = 0.5 * R[1:-1] + 0.25 * (R[:-2] + R[2:])
        A = np.arange(seg) / seg * TAU
        aa, i = np.meshgrid(A, np.arange(len(R)))
        r, z = R[i, 0], R[i, 1]
        d = np.gradient(R, axis=0)
        n = np.stack([d[:, 1], -d[:, 0]], -1)
        n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
        P = np.stack([r * np.cos(aa), r * np.sin(aa), z], -1)
        s = self.seed(M.translation, len(prof)).uniform(1, 90)
        size = max(3.0, float(R[:, 0].max()) * 0.35)
        up = dents * (pn(P, size, s) + 0.4 * pn(P, size * 0.35, s + 1))
        if relief is not None:
            up = up + relief(aa, z)
        up = up * sm(0.0, 2.0, r)
        P = P + np.stack([n[i, 0] * np.cos(aa), n[i, 0] * np.sin(aa), n[i, 1]], -1) * up[..., None]
        a, b = np.meshgrid(np.arange(len(R) - 1), np.arange(seg), indexing="ij")
        c = (b + 1) % seg
        F = np.stack([a * seg + b, a * seg + c, (a + 1) * seg + c, (a + 1) * seg + b], -1).reshape(-1, 4)
        self.add(P.reshape(-1, 3), F, mat, None, sh * (1 + 0.08 * pn(P.reshape(-1, 3), 11, s)), cover, 1.0, False, M)

    def mound(self, cx, cy, z, rx, ry, h, mat="Silt", sh=1.0, lumps=1.0, seed=1.0, cover=0.0, seg=60, rows=16):
        """A heap: soil, straw, sand."""
        if not self.hi:
            seg, rows = 12, 3
        t = np.linspace(1, 0, rows + 1)[:-1]
        aa, tt = np.meshgrid(np.arange(seg) / seg * TAU, t)
        P = np.stack([cx + rx * tt * np.cos(aa), cy + ry * tt * np.sin(aa), z + h * (1 - tt ** 2.2)], -1)
        P[..., 2] += lumps * (pn(P, 7, seed) + 0.6 * pn(P, 2.8, seed + 1)) * sm(1.0, 0.8, tt)
        V = np.concatenate([P.reshape(-1, 3), [[cx, cy, z + h + lumps * 0.3]]])
        i, j = np.meshgrid(np.arange(rows - 1), np.arange(seg), indexing="ij")
        k = (j + 1) % seg
        q = np.stack([i * seg + j, i * seg + k, (i + 1) * seg + k, (i + 1) * seg + j], -1).reshape(-1, 4)
        F = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]], np.stack([(rows - 1) * seg + np.arange(seg), (rows - 1) * seg + (np.arange(seg) + 1) % seg, np.full(seg, len(V) - 1)], -1)])
        self.add(V, F, mat, None, sh, cover, 0.3)

    # ---- things that grow
    def leaves(self, frames, kind="oval", mat="Kelp", shade=(0.7, 1.15), cover=0.0, fine=1.0, thin=2):
        """frames place a leaf 1 long along +X. The light version keeps every thin-th one, larger."""
        if not self.hi:
            grow = 1.0 + 0.28 * (thin - 1)
            frames = [m @ SC(grow) for m in frames[::thin]]
        V, F = leaf_shape(kind, self.hi, fine)
        self.scatter(V, F, frames, mat, shade, cover, False, 0.25)

    def stalk(self, pts, r, mat="Kelp", sh=0.8, seg=7):
        if self.hi:
            path = curve(pts, max(8, len(pts) * 4))
            self.tube([tuple(p) for p in path], [r, r * 0.8, r * 0.45], seg, mat, 0.08, 4, shade=sh, wear=0.2)
        else:
            kc.Kit.sweep(self.k, pts, [r * 1.2, r * 0.6], 4, mat=mat, sh=sh)

    def rosette(self, at, count, size, kind="long", mat="Kelp", tilt=(20, 65), shade=(0.7, 1.15), seed=None, thin=2, up=(0, 0, 1)):
        """A tuft of leaves out of one point. tilt: degrees above the level."""
        rng = self.seed(at, count, size, seed)
        base = aim(up, at)
        out = []
        for i in range(count):
            t = i / max(1, count - 1)
            m = base @ RZ(137.5 * i + rng.uniform(-14, 14)) @ RY(-lerp(tilt[0], tilt[1], t) + rng.uniform(-6, 6)) @ RX(rng.uniform(-18, 18))
            out.append(m @ SC(size * lerp(1.0, 0.66, t) * rng.uniform(0.85, 1.12)))
        self.leaves(out, kind, mat, shade, thin=thin)

    def bloom(self, at, way, size, petals=6, mat="Linen", heart="Amber", rings=2, glow=1.0, open_=0.6):
        """A flower with a lit heart."""
        base = aim(way, at)
        out = []
        for ring in range(rings):
            for i in range(petals):
                out.append(base @ RZ(360 * (i + 0.5 * ring) / petals) @ RY(-lerp(70, 15, open_) - 24 * ring) @ SC(size * (1 - 0.22 * ring)))
        self.leaves(out, "petal", mat, (0.85, 1.1), thin=1)
        self.k.ball(size * 0.42, tuple(base @ Vector((0, 0, size * 0.16))), 8 if self.hi else 6, 6 if self.hi else 4, mat=heart, sh=glow)

    def straw(self, cx, cy, z, rx, ry, count, seed=None, long_=(12, 26), mat="Linen", lift=8.0, height=None):
        """Loose straws over a heap."""
        rng = self.seed(cx, cy, seed)
        s = math.sqrt(3) / 2
        V = np.array([(-0.5, 0, 0.35), (-0.5, -s * 0.35, -0.2), (-0.5, s * 0.35, -0.2), (0, 0, 0.42), (0, -s * 0.42, -0.2), (0, s * 0.42, -0.2), (0.5, 0, 0.3), (0.5, -s * 0.3, -0.2), (0.5, s * 0.3, -0.2)], float)
        F = np.array([(0, 3, 4), (0, 4, 1), (1, 4, 5), (1, 5, 2), (2, 5, 3), (2, 3, 0), (3, 6, 7), (3, 7, 4), (4, 7, 8), (4, 8, 5), (5, 8, 6), (5, 6, 3), (0, 1, 2), (6, 8, 7)])
        frames = []
        for i in range(count):
            a, q = rng.uniform(0, TAU), math.sqrt(rng.random())
            x, y = cx + rx * q * math.cos(a), cy + ry * q * math.sin(a)
            zz = (height(x, y) if height else z + lift * (1 - q ** 2.2)) + rng.uniform(0, 2.4)
            r = rng.uniform(0.9, 1.5)
            frames.append(T(x, y, zz) @ RZ(rng.uniform(0, 360)) @ RY(rng.gauss(0, 13)) @ SC(rng.uniform(*long_), r, r))
        if not self.hi:
            frames = [m @ SC(1.15, 2.6, 1.6) for m in frames[::max(1, count // 60)]]
        self.scatter(V, F, frames, mat, (0.72, 1.2), 0.0, False, 0.0)

    # ---- written things
    def writing(self, M, w, h, lines=5, mat="Ink", seed=None, thick=0.25):
        """Rows of ink on a sheet that lies in XY of M."""
        rng = self.seed(M.translation, w, seed)
        for i in range(lines):
            y = h * (0.5 - (i + 0.6) / (lines + 0.2)) * 0.86
            long_ = w * rng.uniform(0.45, 0.8)
            if self.hi or i % 2 == 0:
                self.k.box((long_, max(0.8, h / lines * 0.22), thick), M=M @ T(-w * 0.41 + long_ / 2, y, thick / 2), c=0, mat=mat)

    # ---- the end
    def done(self, samples=20):
        if self.spikes and self.hi:
            V, F = hc.turned([(1.25, -0.5), (1.2, 0.12), (0.85, 0.5), (0.0, 0.72)], 9)
            self.scatter(V, F, [aim(w, p) @ SC(r) for p, w, r in self.spikes], "Rust", (0.75, 1.0), 0.0, True, 0.8)
        if not self.hi:
            self.sharp = 30.0
        self.notes.append("kit %d" % sum(len(f) - 2 for f in self.k.f) + ", ".join(f"; {k} {v}" for k, v in sorted(self.tally.items(), key=lambda q: -q[1])[:6]))
        obj = self.finish(samples if self.hi else 32, clamp=False, reach=70.0)
        if not self.hi:
            for _ in range(3):
                have = len(obj.data.polygons)
                if have <= LIGHT_MOST:
                    break
                self.notes.append(f"light thinned from {have}")
                keep = plain_boards(obj)                      # boards stay as they are, small round things give
                mod = obj.modifiers.new("D", "DECIMATE")
                mod.ratio = LIGHT_MOST * 0.985 / have
                if 0 < keep < LIGHT_MOST * 0.5:
                    mod.vertex_group = "Round"
                hc.replace_by_result(obj)
                obj.data.validate()                            # double triangles would be dropped on import anyway
            obj.data.name = self.name
            obj.vertex_groups.clear()
        return obj


def plain_boards(obj):
    """Puts all but the plain boxes of some length into the group `Round`. Returns the triangles of those boxes."""
    me = obj.data
    root = list(range(len(me.vertices)))

    def top(i):
        while root[i] != i:
            root[i] = root[root[i]]
            i = root[i]
        return i
    for e in me.edges:
        a, b = top(e.vertices[0]), top(e.vertices[1])
        if a != b:
            root[a] = b
    tris, members = {}, {}
    for f in me.polygons:
        k = top(f.vertices[0])
        tris[k] = tris.get(k, 0) + 1
    for i in range(len(root)):
        members.setdefault(top(i), []).append(i)
    group = obj.vertex_groups.get("Round") or obj.vertex_groups.new(name="Round")
    kept = 0
    for k, vs in members.items():
        P = np.array([me.vertices[i].co[:] for i in vs])
        if tris.get(k, 0) <= 12 and np.ptp(P, axis=0).max() > 34:
            kept += tris.get(k, 0)
            group.remove(vs)
        else:
            group.add(vs, 1.0, "REPLACE")
    return kept


def join_plain(obj):
    lo = [min(v.co[a] for v in obj.data.vertices) for a in range(3)]
    hi = [max(v.co[a] for v in obj.data.vertices) for a in range(3)]
    return lo, hi


def bake(rich, small, folder, size=1024, cage=2.5):
    """Normals (object space, as Unreal sees them) and paint of the rich piece onto the light one: T_<name>_N and T_<name>_P."""
    name, obj, big = small.name, small, rich.obj
    began = time.time()
    me = obj.data
    if "Bake" not in me.uv_layers:
        me.uv_layers.new(name="Bake")
    me.uv_layers.active_index = 1
    bpy.ops.object.select_all(action="DESELECT")
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(62), island_margin=0.0025, area_weight=0.4, correct_aspect=True, scale_to_bounds=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    print(f"   unwrapped {time.time() - began:.0f} s", flush=True)
    # Glass would hide what is behind it.
    clear = big.data.materials.find("Pane")
    slots = np.zeros(len(big.data.polygons), np.int32)
    big.data.polygons.foreach_get("material_index", slots)
    paint = big.data.attributes.new("RawPaint", "FLOAT_COLOR", "CORNER")
    paint.data.foreach_set("color", rich.col.ravel().astype(np.float32))
    old = [s.material for s in obj.material_slots], [s.material for s in big.material_slots]
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device, scene.cycles.samples = "CPU", 4
    scene.render.threads_mode, scene.render.threads = "FIXED", 5
    scene.render.bake.use_selected_to_active, scene.render.bake.use_clear = True, True
    for o in scene.objects:
        o.hide_render = o not in (obj, big)
    images = {}
    for key in "NPQ":
        img = bpy.data.images.new(name + key, size, size, alpha=False, float_buffer=True, is_data=True)
        to = hc.bake_target(img)
        for s in obj.material_slots:
            s.material = to
        source = hc.bake_source(key == "Q")
        for s in big.material_slots:
            s.material = source
        bpy.ops.object.select_all(action="DESELECT")
        big.select_set(True)
        obj.select_set(True)
        bpy.context.view_layer.objects.active = obj
        kw = dict(use_selected_to_active=True, cage_extrusion=cage, max_ray_distance=cage * 2.6, margin=6)
        if key == "N":
            bpy.ops.object.bake(type="NORMAL", normal_space="OBJECT", normal_r="POS_X", normal_g="NEG_Y", normal_b="POS_Z", **kw)
        else:
            bpy.ops.object.bake(type="EMIT", **kw)
        print(f"   baked {key} {time.time() - began:.0f} s", flush=True)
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
    nrm = images["N"].copy()
    nrm[np.abs(nrm[..., :3]).sum(-1) < 0.05, :3] = (0.5, 0.5, 1.0)
    nrm[..., 3] = 1.0
    pnt = images["P"].copy()
    pnt[..., 3] = images["Q"][..., 0]
    pnt[pnt[..., :3].sum(-1) < 0.004] = (0.5, 0.5, 0.5, 0.0)
    os.makedirs(folder, exist_ok=True)
    hc.save_png(nrm, os.path.join(folder, "T_" + name[3:] + "_N.png"), False)
    hc.save_png(hc.shrink(pnt), os.path.join(folder, "T_" + name[3:] + "_P.png"), True)
    me.uv_layers.active_index = 0
    return ["T_" + name[3:] + "_N", "T_" + name[3:] + "_P"]
