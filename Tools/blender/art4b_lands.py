"""GLOAMDELVE art 4b, two regions of round five: the Salt Stair and the Rootwell. Workshop and entry. Pieces: art4b_salt.py, art4b_root.py.

Through the gate only (Tools/blender_gate.py):
  --python Tools/blender/art4b_lands.py -- [options]
  --region salt|root     default both
  --only A,B             base names, e.g. SM_Salt_Wall
  --look                 build and take pictures only, nothing is written to Art
  --no-light             leave the light version out
  --shots DIR            where the small pictures go
  --scene NAME --shots D a small room of light versions out of the exported files, seen by the camera of the game

Built on kit_hd_core.Hd (same paint in the vertex colours, same bakes). New here: grown() = voxel remesh with a skin that knows normals,
Roots = tubes that remember their course, so that bark can run along them; hull() = planked ship sides.
"""
import argparse
import json
import math
import os
import random
import sys
import time
import traceback

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Matrix, Vector  # noqa: E402
from mathutils.kdtree import KDTree  # noqa: E402

import kit_common as kc  # noqa: E402
import kit_hd_core as hc  # noqa: E402
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar  # noqa: E402,F401
from kit_hd_core import TAU, cells, facets, fbm, mix, pn, sm, terraces  # noqa: E402,F401

OUT = os.path.join(kc.ROOT, "Art", "Export5", "Lands")
MANIFEST = "manifest_lands.json"

# ---------------------------------------------------------------- Second skins, in the manner of the "_Rime" instances of ue_surfaces.py
# tint, then the worn edge and the cover. Without them the pieces still work with the ordinary materials: cream salt, brown wood.
SKINS = {
    "salt": {
        "Shell": dict(tint=(0.660, 0.660, 0.640), rough=0.56, Wear=((0.86, 0.86, 0.85), 0.65), Cover=((0.215, 0.300, 0.280), 0.62), Sheen=0.06),     # salt, not mother-of-pearl
        "Wood": dict(tint=(0.205, 0.165, 0.128), rough=0.74, Wear=((0.42, 0.365, 0.30), 0.60), Cover=((0.66, 0.66, 0.64), 0.92)),
        "Silt": dict(tint=(0.235, 0.195, 0.150), rough=0.88),
        "Rust": dict(tint=(0.170, 0.088, 0.050), Cover=((0.62, 0.62, 0.60), 0.85)),
        "Brass": dict(Cover=((0.50, 0.53, 0.48), 0.75)),
        "Steel": dict(Cover=((0.62, 0.62, 0.60), 0.8)),
        "Linen": dict(tint=(0.420, 0.375, 0.300), Cover=((0.66, 0.66, 0.64), 0.85)),
        "Bone": dict(tint=(0.360, 0.300, 0.215), Cover=((0.66, 0.66, 0.64), 0.7)),
        "Water": dict(tint=(0.060, 0.270, 0.250)),
    },
    "root": {
        "Wood": dict(tint=(0.128, 0.082, 0.064), rough=0.70, Wear=((0.36, 0.265, 0.185), 0.60), Cover=((0.235, 0.225, 0.190), 0.62)),
        "Silt": dict(tint=(0.072, 0.052, 0.040), rough=0.92),
        "Slate": dict(Cover=((0.150, 0.140, 0.105), 0.70)),
        "Bone": dict(tint=(0.365, 0.270, 0.170), Wear=((0.54, 0.44, 0.31), 0.5), Cover=((0.20, 0.17, 0.12), 0.5)),
        "Water": dict(tint=(0.016, 0.036, 0.042)),
    },
    "pale": {"Amber": dict(tint=(0.72, 0.80, 0.70))},          # light of the buds
}


def wear_skin(names):
    """Sets the preview to the ordinary materials with these skins over them."""
    global PLAIN
    if not PLAIN:
        PLAIN = dict(kc.MATS), hc.read_looks()
    kc.MATS.clear()
    kc.MATS.update(PLAIN[0])
    hc.LOOKS = {k: dict(v) for k, v in PLAIN[1].items()}
    for name in names:
        for slot, skin in SKINS[name].items():
            tint, rough, metal, glow = kc.MATS[slot]
            kc.MATS[slot] = (skin.get("tint", tint), skin.get("rough", rough), metal, glow)
            hc.LOOKS.setdefault(slot, {}).update({k: v for k, v in skin.items() if k in ("Wear", "Cover")})


PLAIN = None


# ---------------------------------------------------------------- Roots that know their course

def wander(points, n, amount, seed, scale=60.0, ends=True):
    """A smooth way through the points that never runs quite straight. ends: both ends stay where they are."""
    P = np.array([tuple(p) for p in curve(points, n)], float)
    t = np.linspace(0, 1, n)
    keep = np.sin(np.pi * t) ** 0.6 if ends else np.minimum(1, t * 5)
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))])
    off = np.stack([fbm(np.stack([s, 0 * s + seed * 7.7, 0 * s + c * 31.0], -1), scale, seed + c, 2) for c in range(3)], -1)
    return P + off * amount * keep[:, None]


class Roots:
    """Collects tubes. add() keeps line, frame and radius of each; skin() then cuts bark along them."""

    def __init__(self, seed=1):
        self.lines, self.seed = [], seed

    def add(self, pts, radii, n=None, amount=None, seed=None, seg=16, scale=60.0, ends=True, raw=False, rough=0.07):
        seed = self.seed + len(self.lines) * 1.71 if seed is None else seed
        long = sum((Vector(a) - Vector(b)).length for a, b in zip(pts, pts[1:]))
        n = n or max(10, int(long / 6))
        r0 = max(radii) if isinstance(radii, (list, tuple)) else radii
        P = np.array(pts, float) if raw else wander(pts, n, r0 * 0.9 if amount is None else amount, seed, scale, ends)
        t = np.linspace(0, 1, len(P))
        R = np.interp(t, np.linspace(0, 1, len(radii)), radii) if isinstance(radii, (list, tuple)) else np.full(len(P), float(radii))
        R = R * (1 + 0.10 * pn(np.stack([t * long, 0 * t + seed, 0 * t], -1), max(18, r0 * 3), seed + 4))
        self.lines.append(dict(P=P, R=R, seed=seed, seg=seg, rough=rough))
        return P

    def forks(self, P, R0, count, reach, seed, down=(0, 0, -1), r=0.5, spread=1.0, depth=1, lo=0.25, hi=0.95, floor=None):
        """Thinner roots that leave a line."""
        rng = np.random.default_rng(abs(int(seed * 17)) + 3)
        for i in range(count):
            k = int(lerp(lo, hi, (i + rng.random()) / count) * (len(P) - 2))
            tan = P[min(len(P) - 1, k + 2)] - P[max(0, k - 2)]
            tan = tan / max(1e-6, np.linalg.norm(tan))
            side = np.cross(tan, rng.normal(size=3))
            side = side / max(1e-6, np.linalg.norm(side))
            d = tan * 0.6 + side * spread + np.array(down, float) * 0.7
            d = d / np.linalg.norm(d)
            L = reach * rng.uniform(0.6, 1.2)
            a = P[k]
            pts = [a, a + (tan * 0.5 + side * 0.5) * L * 0.25, a + d * L * 0.62, a + d * L + np.array(down, float) * L * 0.2]
            if floor is not None:
                pts = [np.array([p[0], p[1], max(floor, p[2])]) for p in pts]
            rr = R0 * r * rng.uniform(0.7, 1.1)
            Q = self.add(pts, [rr, rr * 0.75, rr * 0.45, rr * 0.12], amount=rr * 1.3, seed=seed + i * 2.3, seg=10, ends=False)
            if depth > 1:
                self.forks(Q, rr, 2, reach * 0.5, seed * 3.1 + i, down, 0.55, spread, depth - 1, floor=floor)

    def build(self, inner):
        for q in self.lines:
            inner.tube(q["P"], list(q["R"]), q["seg"], rough=q["rough"], scale=max(6, float(q["R"].max()) * 1.2), seed=q["seed"])

    def frame(self):
        P, S, O, Tn, L, R, I = [], [], [], [], [], [], []
        for n, q in enumerate(self.lines):
            p = q["P"]
            # finer samples along the line, so that the nearest one is near
            d = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))])
            m = max(4, int(d[-1] / max(1.5, float(np.median(q["R"])) * 0.45)))
            s = np.linspace(0, d[-1], m)
            pp = np.stack([np.interp(s, d, p[:, c]) for c in range(3)], -1)
            tan = np.gradient(pp, axis=0)
            tan /= np.maximum(np.linalg.norm(tan, axis=1, keepdims=True), 1e-9)
            ref = np.array([0.31, 0.77, 0.55])
            a = np.zeros_like(pp)
            for i in range(m):
                ref = ref - tan[i] * (ref @ tan[i])
                ref = ref / max(1e-9, np.linalg.norm(ref))
                a[i] = ref
            P.append(pp), Tn.append(tan), S.append(a), O.append(np.cross(tan, a)), L.append(s), R.append(np.interp(s, d, q["R"])), I.append(np.full(m, n * 37.0))
        return [np.concatenate(x) for x in (P, S, O, Tn, L, R, I)]

    def skin(self, deep=1.0, coarse=1.0):
        """fn(V, N) -> cm: long cracked plates of bark, wrinkles across, knots."""
        P, S, O, Tn, L, R, I = self.frame()
        tree = KDTree(len(P))
        for i, p in enumerate(P):
            tree.insert(p, i)
        tree.balance()

        def fn(V, N):
            k = np.fromiter((tree.find(v)[1] for v in V), int, len(V))
            rel = V - P[k]
            a = np.arctan2((rel * O[k]).sum(1), (rel * S[k]).sum(1))
            s = L[k] + (rel * Tn[k]).sum(1)
            r = np.maximum(R[k], 1.0)
            wide = np.clip(r * 0.42, 2.6, 9.0) * coarse       # breadth of a plate of bark
            twist = a + s / np.maximum(60, r * 14)
            Q = np.stack([np.cos(twist) * r / wide, np.sin(twist) * r / wide, s / (wide * 5.5) + I[k]], -1)
            w = 0.35 * np.stack([pn(Q * 1.7, 1.0, 5), pn(Q * 1.7, 1.0, 6), 0 * s], -1)
            f1, f2, who, _ = cells(Q + w, 1.0, 11)
            plate = sm(0.03, 0.30, f2 - f1)
            fine = fbm(np.stack([Q[:, 0] * 3.2, Q[:, 1] * 3.2, Q[:, 2] * 1.6], -1), 1.0, 21, 3)
            ring_ = np.sin(s / np.clip(r * 0.16, 1.2, 3.4) + 3 * pn(Q, 1.2, 31)) * sm(0.05, 0.5, pn(np.stack([s / 40, I[k], 0 * s], -1), 1.0, 41))
            amp = np.clip(r * 0.085, 0.35, 2.4) * deep
            return amp * ((plate - 0.75) * (0.75 + 0.5 * who[:, 0]) + 0.40 * fine + 0.12 * ring_)
        return fn


# ---------------------------------------------------------------- Salt

def pop(P, scale, seed=0.0):
    """Popcorn: 0..1, round heads that press against each other."""
    f1, f2, who, _ = cells(P, scale, seed)
    return np.sqrt(np.clip(1 - (f1 / (scale * 0.78)) ** 2, 0, 1)) * (0.65 + 0.35 * who[..., 0])


def salt_skin(big=1.0, fine=1.0, run=0.0, seed=3.0, layer=0.0):
    """Skin of grown salt: heads of two sizes in patches, flutes that ran down where it is steep, thin layers."""
    def fn(V, N):
        up = np.clip(N[:, 2], -1, 1)
        patch = sm(-0.25, 0.25, pn(V, 42, seed))
        h = big * (2.1 * pop(V, 11, seed + 1) * patch + 1.0 * pop(V, 5.2, seed + 2) * (1 - 0.4 * patch))
        h = h + fine * 0.5 * fbm(V, 7, seed + 4, 3)
        if run:
            a = np.stack([V[:, 0] / 5.0, V[:, 1] / 5.0, V[:, 2] / 60.0], -1)
            f = 1 - np.abs(pn(a, 1.0, seed + 6)) * 2.2
            h = h * (0.45 + 0.55 * np.abs(up)) + run * f * (1 - np.abs(up)) ** 1.5
        if layer:
            h = h + layer * (np.sin(V[:, 2] / 2.9 + 2.2 * pn(V, 60, seed + 8)) + 0.6 * np.sin(V[:, 2] / 1.31)) * (1 - np.abs(up))
        return h - 0.8 * big
    return fn


# ---------------------------------------------------------------- The piece

class Piece(hc.Hd):
    """row["free"]: the size follows from the shape. row["boxes"]: collision boxes [(size, middle)]."""

    def add(self, V, F, mat=None, part=None, shade=1.0, cover=0.0, wear=1.0, drop=False, M=None):
        """As in the workshop, but shade and cover may also be a function of the points where they stand in the piece."""
        if callable(shade) or callable(cover):
            W = np.asarray(V, float)
            if M is not None:
                m = np.array(M)
                W = W @ m[:3, :3].T + m[:3, 3]
            shade = shade(W) if callable(shade) else shade
            cover = cover(W) if callable(cover) else cover
        super().add(V, F, mat, part, shade, cover, wear, drop, M)

    def grown(self, make, voxel=1.6, skin=None, mat=None, smooth=2, shade=1.0, cover=0.0, part=0.0, wear=1.0, M=None, bend=None, clip=None, limit=None):
        """Everything make(inner) adds grows into one body, then skin(points, normals) shapes its surface."""
        inner = Piece(self.row)
        inner.rng = self.rng
        make(inner)
        inner._take_kit()
        me = bpy.data.meshes.new("grown")
        hc.fill_mesh(me, np.concatenate(inner.V), inner.F)
        obj = bpy.data.objects.new("grown", me)
        bpy.context.scene.collection.objects.link(obj)
        mod = obj.modifiers.new("R", "REMESH")
        mod.mode, mod.voxel_size, mod.use_smooth_shade = "VOXEL", voxel, True
        if smooth:
            soft = obj.modifiers.new("S", "SMOOTH")
            soft.factor, soft.iterations = 0.5, smooth
        if limit:
            thin = obj.modifiers.new("D", "DECIMATE")
            thin.ratio = limit
        V, F, N = hc.evaluated(obj)
        bpy.data.objects.remove(obj)
        bpy.data.meshes.remove(me)
        if not len(V):
            raise RuntimeError("nothing left after the remesh")
        N = N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9)
        if skin:
            V = V + N * np.asarray(skin(V, N))[:, None]
        if bend is not None:
            V = bend(V)
        if clip is not None:
            V = np.clip(V, clip[0], clip[1])
        val = lambda x: x(V) if callable(x) else x
        self.add(V, F, mat, part, val(shade), val(cover), wear, M=M)
        return V

    def roots(self, roots, voxel=1.7, deep=1.0, mat="Wood", more=None, coarse=1.0, **kw):
        def make(inner):
            roots.build(inner)
            if more:
                more(inner)
        return self.grown(make, voxel, roots.skin(deep, coarse), mat, **kw)

    # ---- timber
    def plank(self, size, M=None, seed=None, mat="Wood", res=2.2, gnaw=1.0, shade=None, cover=0.0, r=1.2, sag=0.0, part=None):
        """A weathered board, its middle at 0. Grain runs along the longest side."""
        size = np.array(size, float)
        a = int(size.argmax())
        seed = self.parts * 1.37 + 5 if seed is None else seed
        rs = [min(res, max(0.9, s / 3)) for s in size]
        rs[a] = max(3.0, min(9.0, size[a] / 24))
        scale = np.array([2.2, 2.2, 2.2])
        scale[a] = 46
        half = size[a] / 2

        def carve(X, N):
            t = pn(X, scale, seed) + 0.6 * pn(X, scale * 0.45, seed + 2)
            end = sm(half * 0.16 + 3, 0, half - np.abs(X[:, a]))
            bitten = np.clip(pn(X * np.where(np.arange(3) == a, 0.06, 1), 2.6, seed + 5), 0, 1) * end * gnaw * 5 * (np.abs(N[:, a]) > 0.5)
            return 0.34 * t - bitten
        bend = None
        if sag:
            def bend(X):
                X = X.copy()
                X[:, 2] -= sag * (1 - (X[:, a] / half) ** 2)
                return X
        rng = np.random.default_rng(abs(int(seed * 91)) + 1)
        self.stone(-size / 2, size / 2, tuple(rs), r=min(r, size.min() * 0.4), rough=0.25, bites=0.25 * gnaw, corners=0.3 * gnaw, split=0.0, skip=(), seed=seed, mat=mat,
                   shade=rng.uniform(0.80, 1.0) if shade is None else shade, cover=cover, part=part, carve=carve, crack=0.0, M=M, bend=bend)

    def pole(self, pts, r, mat="Wood", seed=1.0, seg=20, cover=0.0, n=None, amount=0.0, shade=0.95):
        """A round spar with cracks of dryness along it."""
        P = wander(pts, n or max(12, int(sum((Vector(a) - Vector(b)).length for a, b in zip(pts, pts[1:])) / 5)), amount, seed) if amount or len(pts) > 2 else np.linspace(pts[0], pts[1], n or max(6, int((Vector(pts[0]) - Vector(pts[1])).length / 6)))
        r0 = r if not isinstance(r, (list, tuple)) else max(r)
        lines = Roots(seed)
        lines.lines.append(dict(P=P, R=np.interp(np.linspace(0, 1, len(P)), np.linspace(0, 1, len(r)), r) if isinstance(r, (list, tuple)) else np.full(len(P), float(r)), seed=seed, seg=seg, rough=0.02))
        inner_v = len(self.V)
        self.tube(P, r, max(seg, int(r0 * 2.6)), mat, 0.02, 11, seed=seed, cover=cover, shade=shade)
        V, F = self.V[inner_v], self.F[inner_v]
        t = np.linspace(0, 1, len(P))
        a = np.arange(len(V)) % max(seg, int(r0 * 2.6))
        s = np.arange(len(V)) // max(seg, int(r0 * 2.6))
        ang = a / max(seg, int(r0 * 2.6)) * TAU
        g = pn(np.stack([np.cos(ang) * r0 / 2.2, np.sin(ang) * r0 / 2.2, s * 0.12 + seed], -1), 1.0, seed)
        mid = P[np.minimum(s, len(P) - 1)]
        d = V - mid
        L = np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1e-6)
        self.V[inner_v] = V + d / L * (np.minimum(0, g) * min(1.0, r0 * 0.10))[:, None] * 1.6
        return P

    def rope(self, pts, r=1.8, mat="Linen", seed=1.0, amount=0.0, n=None, shade=0.9, cover=0.0, raw=False):
        """Laid rope: three strands that show."""
        long = sum((Vector(a) - Vector(b)).length for a, b in zip(pts, pts[1:]))
        n = n or max(8, int(long / (r * 1.3)))
        P = np.array([tuple(p) for p in pts]) if raw else wander(pts, n, amount, seed)
        if raw:                                                # even steps, short enough for the strands to turn without breaking up
            s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))])
            q = np.linspace(0, s[-1], max(8, int(s[-1] / (r * 1.0))))
            P = np.stack([np.interp(q, s, P[:, i]) for i in range(3)], -1)
        long = float(np.linalg.norm(np.diff(P, axis=0), axis=1).sum())
        k = self.k
        turns = long / (r * 13)
        seg = 12
        inner = len(self.V)
        self.tube(P, r, seg, mat, 0.0, 9, seed=seed, shade=shade, cover=cover, twist=360 * turns)
        V = self.V[inner]
        m = len(P) * seg
        a = np.arange(m) % seg / seg * TAU
        d = V[:m] - np.repeat(P, seg, 0)
        V[:m] = np.repeat(P, seg, 0) + d * (1 + 0.16 * np.cos(3 * a))[:, None]
        return P

    def coil(self, at, r, turns, thick=1.9, mat="Linen", up=0.0, seed=1.0, cover=0.0):
        n = int(turns * 40)
        t = np.linspace(0, 1, n)
        a = t * turns * TAU
        rr = r - up * 0 - t * turns * thick * (1.9 if not up else 0.0)
        P = np.stack([at[0] + rr * np.cos(a), at[1] + rr * np.sin(a), at[2] + thick + t * up + 0.5 * np.sin(a * 2.3 + seed)], -1)
        return self.rope(P, thick, mat, seed, raw=True, cover=cover)

    def cloth(self, fn, nu, nv, mat="Linen", t=0.9, shade=1.0, seed=1.0, wrinkle=1.0, cover=0.0, tears=0.0):
        """fn(U, V) -> points (.., 3). Two sides, folds from noise, a frayed and torn rim."""
        U, W = np.meshgrid(np.linspace(0, 1, nu + 1), np.linspace(0, 1, nv + 1), indexing="ij")
        P = np.asarray(fn(U, W), float)
        gu, gv = np.gradient(P, axis=0), np.gradient(P, axis=1)
        N = np.cross(gu, gv)
        N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-9)
        P = P + N * (wrinkle * (1.6 * pn(P, 26, seed) + 0.7 * pn(P, 9, seed + 1)))[..., None]
        keep = np.ones(U.shape, bool)
        if tears:
            rim = np.minimum(np.minimum(U, 1 - U), np.minimum(W, 1 - W))
            keep = (fbm(P, 30, seed + 5, 3) * 0.6 + 0.12 + rim * 2.2) > tears
        r = nv + 1
        i, j = np.meshgrid(np.arange(nu), np.arange(nv), indexing="ij")
        q = np.stack([i * r + j, (i + 1) * r + j, (i + 1) * r + j + 1, i * r + j + 1], -1).reshape(-1, 4)
        q = q[keep.reshape(-1)[q].all(1)]
        n = P.shape[0] * P.shape[1]
        e = np.concatenate([q[:, [0, 1]], q[:, [1, 2]], q[:, [2, 3]], q[:, [3, 0]]])
        key = np.minimum(e[:, 0], e[:, 1]) * n + np.maximum(e[:, 0], e[:, 1])
        _, back, cnt = np.unique(key, return_inverse=True, return_counts=True)
        lip = e[cnt[back.reshape(-1)] == 1]
        F = np.concatenate([q, q[:, ::-1] + n, np.stack([lip[:, 1], lip[:, 0], lip[:, 0] + n, lip[:, 1] + n], -1)])
        V = np.concatenate([(P + N * t / 2).reshape(-1, 3), (P - N * t / 2).reshape(-1, 3)])
        used, back = np.unique(F, return_inverse=True)
        sh = np.broadcast_to(np.asarray(shade, float), (len(V),))
        self.add(V[used], back.reshape(F.shape), mat, None, sh[used], cover(V[used]) if callable(cover) else cover, 0.6)

    def strake(self, fn, u0, u1, v0, v1, nu=40, nv=5, t=5.0, mat="Wood", seed=1.0, shade=0.9, cover=0.0, jag=(0, 0), gnaw=1.0):
        """One plank of a hull: fn(U, V) gives the outer skin. Rounded edges, grain, ends broken where jag > 0 (share of the length)."""
        U, W = np.meshgrid(np.linspace(0, 1, nu + 1), np.linspace(0, 1, nv + 1), indexing="ij")
        rg = lambda s: 0.5 + 0.5 * pn(np.stack([W * 3.1 + seed, 0 * W + s, 0 * W], -1), 0.35, seed + s)
        lo, hi = jag[0] * rg(1.0), 1 - jag[1] * rg(2.0)
        uu = u0 + (u1 - u0) * (lo + (hi - lo) * U)
        vv = v0 + (v1 - v0) * (0.02 + 0.96 * W)
        P = np.asarray(fn(uu, vv), float)
        N = np.cross(np.gradient(P, axis=0), np.gradient(P, axis=1))
        N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-9)
        long = float(np.linalg.norm(np.diff(P[:, nv // 2], axis=0), axis=1).sum())
        G = np.stack([U * long / 46, W * abs(v1 - v0) * 0 + W * 5.2 + seed * 9, 0 * U + seed], -1)
        grain = 0.42 * pn(G, 1.0, seed) + 0.25 * pn(G * np.array([2, 2.3, 1]), 1.0, seed + 2)
        edge = -1.1 * (1 - sm(0, 0.16, np.minimum(W, 1 - W)))
        worn = -1.6 * np.clip(pn(P, 21, seed + 4) - 0.25, 0, 1) * gnaw
        A = P + N * (grain + edge + worn)[..., None]
        B = P - N * t
        r = nv + 1
        n = (nu + 1) * r
        i, j = np.meshgrid(np.arange(nu), np.arange(nv), indexing="ij")
        q = np.stack([i * r + j, (i + 1) * r + j, (i + 1) * r + j + 1, i * r + j + 1], -1).reshape(-1, 4)
        a, b = np.arange(nu), np.arange(nv)
        side = [np.stack([(a + 1) * r, a * r, a * r + n, (a + 1) * r + n], -1), np.stack([a * r + nv, (a + 1) * r + nv, (a + 1) * r + nv + n, a * r + nv + n], -1),
                np.stack([b, b + 1, b + 1 + n, b + n], -1), np.stack([nu * r + b + 1, nu * r + b, nu * r + b + n, nu * r + b + 1 + n], -1)]
        F = np.concatenate([q, q[:, ::-1] + n, *side])
        V = np.concatenate([A.reshape(-1, 3), B.reshape(-1, 3)])
        self.add(V, F, mat, None, shade, cover(V) if callable(cover) else cover, 1.0)

    # ---- finish
    def finish(self, samples=20, clamp=True, reach=60.0):
        row = self.row
        self._take_kit()
        p = row["pivot"]
        if p == "Base":                                        # what lies under the ground is left out; the rest may reach 2 cm into it
            for i, F in enumerate(self.F):
                Vs = np.concatenate(self.V) if i == 0 else Vs
                keep = (Vs[F][..., 2] > -0.6).any(1)
                self.F[i], self.M[i], self.part[i], self.drop[i] = F[keep], self.M[i][keep], self.part[i][keep], self.drop[i][keep]
        used = np.zeros(self.count, bool)
        for F in self.F:
            used[F.reshape(-1)] = True
        V = np.concatenate(self.V)
        if row.get("free"):
            lo, hi = V[used].min(0), V[used].max(0)
            half = np.ceil(np.maximum(np.abs(lo), np.abs(hi)))
            sz = math.ceil(hi[2]) if p == "Base" else (math.ceil(-lo[2]) if p == "Top" else 2 * half[2])
            row["size"] = (float(2 * half[0]), float(2 * half[1]), float(sz))
        size = np.array(row["size"], float)
        lo, hi = -size / 2, size / 2
        z0 = {"Base": 0.0, "Top": -size[2], "Centre": -size[2] / 2}[p]
        lo[2], hi[2] = z0 - (2.0 if p == "Base" else 0), z0 + size[2] + (3.0 if p == "Top" and size[0] == 400 else 0)
        over = max(np.maximum(lo - V[used], 0)[:, :2].max(), np.maximum(V[used] - hi, 0).max())
        # points nobody uses would spoil the measures of the piece
        at = 0
        keep_at = V[used][0]
        for i, part_ in enumerate(self.V):
            n = len(part_)
            u = used[at:at + n]
            self.V[i] = np.where(u[:, None], np.clip(part_, lo, hi), np.clip(keep_at, lo, hi))
            at += n
        obj = super().finish(samples, False, reach)
        self.notes = [f"clamped by {over:.1f}"] if over > 1.5 else []
        return obj

    def light(self, target, pictures, size=1024, cage=3.0):
        self.obj.name = self.obj.data.name = self.name + "_HD"
        return super().light(target, pictures, size, cage)


def hulls_of(obj, row):
    """UCX boxes, from the row or as in kit_common."""
    if not row.get("boxes"):
        return kc.add_hulls(obj, dict(row, name=obj.name))
    out = []
    for i, (size, at) in enumerate(row["boxes"]):
        me = bpy.data.meshes.new(f"UCX_{obj.name}_{i:02d}")
        a = np.array([(x, y, z) for x in (-.5, .5) for y in (-.5, .5) for z in (-.5, .5)]) * np.array(size) + np.array(at)
        hc.fill_mesh(me, a, [np.array([[0, 1, 3, 2], [4, 6, 7, 5], [0, 4, 5, 1], [2, 3, 7, 6], [0, 2, 6, 4], [1, 5, 7, 3]])])
        o = bpy.data.objects.new(me.name, me)
        bpy.context.scene.collection.objects.link(o)
        out.append(o)
    return out


KIND = {                                                       # as SM_Town_*: size, pivot, stand-in, collision
    "Floor": ((400, 400, 20), "Top", "Box", "Solid"), "Floor2": ((400, 400, 20), "Top", "Box", "Solid"), "FloorAlt": ((400, 400, 20), "Top", "Box", "Solid"), "FloorPath": ((400, 400, 20), "Top", "Box", "Solid"),
    "Wall": ((40, 400, 320), "Base", "Box", "Solid"), "Wall2": ((40, 400, 320), "Base", "Box", "Solid"), "WallAlt": ((40, 400, 320), "Base", "Box", "Solid"),
    "WallLow": ((40, 400, 60), "Base", "Box", "Solid"), "Pillar": ((90, 90, 320), "Base", "Tube", "Solid"), "Light": ((60, 60, 220), "Base", "Tube", "Solid"),
    "Big": ((260, 200, 240), "Base", "Box", "Solid"), "Tall": ((110, 110, 280), "Base", "Cone", "Solid"), "Low": ((160, 160, 70), "Base", "Ball", "Solid"),
    "Clutter": ((120, 120, 30), "Base", "Ball", "Off"), "Breakable": ((80, 80, 90), "Base", "Tube", "Solid"), "Landmark": ((660, 660, 820), "Base", "None", "Off"),
}


def piece(table, name, mat, light=4000, picture=1024, size=None, pivot="Base", hit="Solid", boxes=None, pale=False, cage=3.0, water=False, what=""):
    """Decorator: puts a builder into the table of its region."""
    def keep(fn):
        kind = name.split("_")[-1]
        known = KIND.get(kind) if name.startswith(("SM_Salt_", "SM_Root_")) else None
        s, p, stand, solid = known or (size, pivot, "Box", hit)
        table[name] = dict(name=name, size=s, free=s is None, pivot=p, standin=stand, mat=mat, collision=solid if known or boxes is None else "Boxes", boxes=boxes, light=light,
                           picture=picture, pale=pale, cage=cage, water=water, make=fn, what=what or (fn.__doc__ or "").strip().split("\n")[0])
        return fn
    return keep


def one(row, region, args):
    began = time.time()
    kc.reset_scene()
    wear_skin([region] + (["pale"] if row["pale"] else []))
    row = dict(row)
    name = row["name"]
    h = Piece(row, tile=row["pivot"] == "Top" and row["size"] == (400, 400, 20))
    row["make"](h)
    rich = h.finish()
    rich.name = rich.data.name = name if row["water"] else name + "_HD"
    lo, hi = h.verts.min(0), h.verts.max(0)
    base = dict(slots=h.mats, hulls=0, size=[round(float(v), 1) for v in hi - lo], low=[round(float(v), 1) for v in lo], high=[round(float(v), 1) for v in hi], box=[float(v) for v in h.row["size"]],
                pivot=row["pivot"], standin=row["standin"], mat=row["mat"], collision=row["collision"], sill=kc.SILL_DEPTH if h.sill else 0, region=region, base=name, what=row["what"],
                skins={s: ("Pale" if row["pale"] and s == "Amber" else region.title()) for s in h.mats if s in SKINS[region] or (row["pale"] and s == "Amber")})
    facts = {rich.name: dict(base, tris=len(rich.data.polygons))}
    built = time.time() - began
    small = None
    if not (args.no_light or row["water"]):
        small = h.light(row["light"], os.path.join(args.shots if args.look else args.out, "Textures"), row["picture"], row["cage"])
        facts[small.name] = dict(base, tris=len(small.data.polygons), pictures=["T_" + small.name[3:] + "_N", "T_" + small.name[3:] + "_P"])
    if len(rich.data.polygons) > 300000:                       # the pictures of the light one are baked: now the rich one may lose what nobody sees
        mod = rich.modifiers.new("Thin", "DECIMATE")
        mod.ratio = 292000 / len(rich.data.polygons)
        hc.replace_by_result(rich)
        facts[rich.name]["tris"] = len(rich.data.polygons)
    if not args.look:
        for o in [rich] + ([small] if small else []):
            hulls = hulls_of(o, h.row)
            facts[o.name]["hulls"] = len(hulls)
            kc.export_fbx([o] + hulls, os.path.join(args.out, o.name + ".fbx"))
            for u in hulls:
                bpy.data.objects.remove(u)
        merge(args.out, facts)
    if args.shots:
        wall = h.row["size"][1] > 300 and h.row["size"][0] < 60
        hc.shot([rich], os.path.join(args.shots, name + "_front.png"), 24 if wall else 32, 22 if wall else 24, 520, 430, 24)
        hc.shot([rich], os.path.join(args.shots, name + "_game.png"), 45, 50, 520, 430, 24)
        if small:
            hc.shot([small], os.path.join(args.shots, name + "_light.png"), 24 if wall else 32, 22 if wall else 24, 520, 430, 12)
    text = (f"LANDS {name:<24} {len(rich.data.polygons):>7} tris, light {len(small.data.polygons) if small else 0:>5}, box {'x'.join('%g' % s for s in h.row['size'])}, slots {','.join(h.mats)}; "
          f"built {built:.0f} s, all {time.time() - began:.0f} s. {'; '.join(h.notes)}")
    print(text, flush=True)
    return text


def merge(out, facts):
    """Two jobs may write at the same time."""
    lock = os.path.join(out, "manifest.lock")
    for _ in range(300):
        try:
            os.close(os.open(lock, os.O_CREAT | os.O_EXCL))
            break
        except FileExistsError:
            time.sleep(0.1)
    try:
        kc.update_manifest(out, facts, MANIFEST)
    finally:
        os.remove(lock)


# ---------------------------------------------------------------- A room out of the exported files

def scene(name, args):
    import importlib
    plans = importlib.import_module("art4b_salt" if name.startswith("salt") else "art4b_root").SCENES
    plan = plans[name]
    kc.reset_scene()
    wear_skin([name.split("_")[0]])
    with open(os.path.join(args.out, MANIFEST), encoding="utf-8") as f:
        facts = json.load(f)
    stock = {}
    for piece_, x, y, yaw, *more in plan["things"]:
        if piece_ not in stock:
            rich = piece_ + "_HD" in facts
            path = os.path.join(args.out, piece_ + ("_HD" if rich else "") + ".fbx")
            if not os.path.exists(path):
                print("missing", piece_)
                continue
            before = set(bpy.data.objects)
            bpy.ops.import_scene.fbx(filepath=path)
            new = [o for o in bpy.data.objects if o not in before]
            body = next(o for o in new if not o.name.startswith("UCX_"))
            for o in new:
                if o is not body:
                    bpy.data.objects.remove(o)
            body.data.transform(body.matrix_world)            # back to centimetres, as built
            body.matrix_world = Matrix.Identity(4)
            lo = np.array([v[:] for v in body.bound_box])
            want = np.array(facts[piece_]["size"])
            s = float(np.max(want) / max(1e-6, np.max(np.ptp(lo, axis=0))))
            body.data.transform(SC(s))
            for i, slot in enumerate(facts[piece_ + ("_HD" if rich else "")]["slots"]):
                if i < len(body.material_slots):
                    body.material_slots[i].material.name = "from_fbx"      # or preview() would take the bare one for its own
                    body.material_slots[i].material = hc.preview(slot)
            stock[piece_] = body.data
            bpy.data.objects.remove(body)
        z = more[0] if more else 0
        o = bpy.data.objects.new(piece_, stock[piece_])
        o.matrix_world = T(x, y, z) @ RZ(yaw)
        bpy.context.scene.collection.objects.link(o)
    s = bpy.context.scene
    kc.setup_render(960, 600, 40)
    s.cycles.use_denoising = True
    bg = s.world.node_tree.nodes["Background"].inputs
    bg[0].default_value, bg[1].default_value = (*plan["sky"], 1), plan.get("sky_power", 0.9)
    kc.add_sun(plan["sun"], plan["sun_power"], plan["sun_colour"], 2)
    for at, power, colour in plan.get("lamps", ()):
        lamp = bpy.data.lights.new("Lamp", "POINT")
        lamp.energy, lamp.shadow_soft_size, lamp.color = power, 14, colour
        o = bpy.data.objects.new("Lamp", lamp)
        o.location = at
        s.collection.objects.link(o)
    cam = bpy.data.cameras.new("Game")
    cam.angle, cam.clip_end = math.radians(plan.get("angle", 50)), 100000
    o = bpy.data.objects.new("Game", cam)
    look, away = Vector(plan.get("at", (0, 0, 60))), Vector((math.cos(math.radians(50)), 0, math.sin(math.radians(50)))) if not plan.get("way") else Vector(plan["way"]).normalized()
    o.location = look + away * plan.get("far", 1650)
    o.rotation_mode = "QUATERNION"
    o.rotation_quaternion = (-away).to_track_quat("-Z", "Y")
    s.collection.objects.link(o)
    s.camera = o
    s.render.filepath = os.path.join(args.shots, "scene_" + name + ".png")
    bpy.ops.render.render(write_still=True)
    print("SCENE", s.render.filepath)


def take(path):
    """The next line of a list of work; many jobs may read from it."""
    lock = path + ".lock"
    for _ in range(600):
        try:
            os.close(os.open(lock, os.O_CREAT | os.O_EXCL))
            break
        except FileExistsError:
            time.sleep(0.1)
    try:
        with open(path, encoding="utf-8") as f:
            lines = [q for q in f.read().splitlines() if q.strip()]
        with open(path, "w", encoding="utf-8") as f:
            f.write("\n".join(lines[1:]) + "\n")
        return lines[0].split() if lines else None
    finally:
        os.remove(lock)


def work(args, began):
    """Lines "look|full <piece>" or "scene <name>", until the list is empty or the time is nearly over."""
    import importlib
    tables = {r: importlib.import_module("art4b_" + r).PIECES for r in ("salt", "root")}

    def say(text):
        print(text, flush=True)
        with open(args.todo + ".log", "a", encoding="utf-8") as f:
            f.write(time.strftime("%H:%M:%S ") + text + "\n")
    say(f"job {os.getpid()} begins")
    while time.time() - began < args.until:
        got = take(args.todo)
        if not got:
            break
        kind, name = got[:2]
        try:
            if kind == "scene":
                scene(name, args)
                say("scene " + name)
                continue
            region = next(r for r in tables if name in tables[r])
            args.look = kind == "look"
            args.no_light = kind == "look"
            say(one(tables[region][name], region, args))
        except Exception:
            say("FAILED " + name + "\n" + traceback.format_exc()[-900:])
    say(f"job {os.getpid()} ends after {time.time() - began:.0f} s")


def main():
    began = time.time()
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--region", action="append", choices=("salt", "root"))
    ap.add_argument("--only", default="")
    ap.add_argument("--out", default=OUT)
    ap.add_argument("--shots", default="")
    ap.add_argument("--look", action="store_true")
    ap.add_argument("--no-light", action="store_true")
    ap.add_argument("--scene", action="append", default=[])
    ap.add_argument("--todo", default="")
    ap.add_argument("--until", type=float, default=740)
    args = ap.parse_args(argv)
    for d in (args.out, args.shots):
        if d:
            os.makedirs(d, exist_ok=True)
    if args.todo:
        return work(args, began)
    if args.scene:
        for name in args.scene:
            scene(name, args)
        return
    import importlib
    only, bad = {n for n in args.only.split(",") if n}, []
    for region in args.region or ("salt", "root"):
        for name, row in importlib.import_module("art4b_" + region).PIECES.items():
            if only and name not in only:
                continue
            try:
                one(row, region, args)
            except Exception:
                traceback.print_exc()
                bad.append(name)
    print("LANDS DONE", "problems: " + ", ".join(bad) if bad else "no problems", flush=True)
    if bad:
        raise SystemExit(3)


if __name__ == "__main__":
    main()
