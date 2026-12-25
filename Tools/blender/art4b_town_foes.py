"""GLOAMDELVE town foes: Tin Warden, Shutterback, Wax Dancers, as parts for GloamPuppet.

python Tools\\blender_gate.py --limit 900 -- --python Tools\\blender\\art4b_town_foes.py -- --foe TinWarden [--draft] [--only SM_A,SM_B] [--view name]
Draft: rich pieces only, little shading, pictures into --pics, no files. Without it: FBX, pictures for the light versions, manifest.
Everything is drawn in Unreal's axes (+X forward, +Y right) and turned over to Blender's at the end.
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

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit_common as kc  # noqa: E402
import kit_hd_core as hc  # noqa: E402
from kit_common import RX, RY, RZ, SC, T, aim, curve  # noqa: E402
from kit_hd_core import fbm, mix, pn, sm  # noqa: E402
import art4b_town_foes_rig as rig  # noqa: E402

TAU, PI = math.tau, math.pi
arr = np.array


# ---------------------------------------------------------------- A piece in Unreal's axes

class Piece(hc.Hd):
    def __init__(self, name, mat):
        super().__init__(dict(name=name + "_HD", size=(1, 1, 1), pivot="Centre", mat=mat))
        self.seed = zlib.crc32(name.encode()) % 97 / 7.0
        self.beaten = 0.0                                     # hand-beaten unevenness of everything, cm
        self.bend = None
        self.stretch = 9.0
        self.reach = 26.0                                     # how far soft shadows look

    def close(self, samples):
        self._take_kit()
        V = np.concatenate(self.V)
        if self.beaten:
            V = V + self.beaten * np.stack([pn(V, self.stretch, self.seed + i) for i in range(3)], -1)
        if self.bend:
            V = self.bend(V)
        V = V * arr([1.0, -1.0, 1.0])
        at, out = 0, []
        for part in self.V:
            out.append(V[at:at + len(part)])
            at += len(part)
        self.V = out
        self.F = [f[:, ::-1] for f in self.F]
        obj = self.finish(samples, clamp=False, reach=self.reach)
        return obj


def smooth_table(z, zs, vs):
    """Smooth curve through (zs, vs) for whole arrays."""
    zs, vs = arr(zs, float), arr(vs, float)
    m = np.gradient(vs, zs)
    z = np.clip(z, zs[0], zs[-1])
    i = np.clip(np.searchsorted(zs, z, side="right") - 1, 0, len(zs) - 2)
    h = zs[i + 1] - zs[i]
    t = (z - zs[i]) / h
    return (2 * t ** 3 - 3 * t ** 2 + 1) * vs[i] + (t ** 3 - 2 * t ** 2 + t) * h * m[i] + (-2 * t ** 3 + 3 * t ** 2) * vs[i + 1] + (t ** 3 - t ** 2) * h * m[i + 1]


def grid(nu, nv, wrap):
    u = np.arange(nu) / nu if wrap else np.linspace(0, 1, nu)
    return np.meshgrid(u, np.linspace(0, 1, nv), indexing="ij")


def skin(h, P, t=1.0, wrap=False, mat=None, slots=None, **kw):
    """A sheet P[u, v] with thickness and closed rims. slots: a slot number per point, in place of mat."""
    nu, nv = P.shape[:2]
    du = np.roll(P, -1, 0) - np.roll(P, 1, 0) if wrap else np.gradient(P, axis=0)
    dv = np.gradient(P, axis=1)
    N = np.cross(du, dv)
    L = np.linalg.norm(N, axis=-1, keepdims=True)
    N = np.where(L > 1e-9, N / np.maximum(L, 1e-9), [0, 0, 1.0])
    half = (np.broadcast_to(np.asarray(t, float), (nu, nv)) / 2)[..., None]
    V = np.concatenate([(P + N * half).reshape(-1, 3), (P - N * half).reshape(-1, 3)])
    n = nu * nv
    i, j = np.meshgrid(np.arange(nu if wrap else nu - 1), np.arange(nv - 1), indexing="ij")
    ii = (i + 1) % nu
    q = np.stack([i * nv + j, ii * nv + j, ii * nv + j + 1, i * nv + j + 1], -1).reshape(-1, 4)
    a = np.arange(nu if wrap else nu - 1)
    b = (a + 1) % nu
    e = nv - 1
    F = [q, q[:, ::-1] + n, np.stack([a * nv, a * nv + n, b * nv + n, b * nv], -1), np.stack([b * nv + e, b * nv + e + n, a * nv + e + n, a * nv + e], -1)]
    if not wrap:
        c = np.arange(nv - 1)
        k = (nu - 1) * nv
        F += [np.stack([c, c + 1, c + 1 + n, c + n], -1), np.stack([k + c + n, k + c + 1 + n, k + c + 1, k + c], -1)]
    F = np.concatenate(F)
    for key in ("shade", "cover", "wear"):
        if key in kw and np.ndim(kw[key]) == 2:
            kw[key] = np.tile(np.asarray(kw[key]).reshape(-1), 2)
    if slots is not None:
        mat = np.tile(np.asarray(slots, int).reshape(-1), 2)[F].min(1)
    h.add(V, F, mat, **kw)


def fuse(h, make, voxel=0.8, smooth=3, disp=None, mat=None, slot_of=None, cut=None, wall=1.2, shade=1.0, cover=0.0, wear=1.0, part=0.3):
    """What make(kit) draws grows together into one skin. disp(V, N) -> cm outwards. cut(V) -> bool: what is broken out."""
    inner = hc.Hd(dict(name="inner", size=(1, 1, 1), pivot="Centre", mat="Shell"))
    make(inner.k)
    inner._take_kit()
    me = bpy.data.meshes.new("fused")
    hc.fill_mesh(me, np.concatenate(inner.V), inner.F)
    obj = bpy.data.objects.new("fused", me)
    bpy.context.scene.collection.objects.link(obj)
    mod = obj.modifiers.new("R", "REMESH")
    mod.mode, mod.voxel_size = "VOXEL", voxel
    if smooth:
        soft = obj.modifiers.new("S", "SMOOTH")
        soft.factor, soft.iterations = 0.5, smooth
    V, F, N = hc.evaluated(obj)
    bpy.data.objects.remove(obj)
    bpy.data.meshes.remove(me)
    if disp is not None:
        V = V + N * np.asarray(disp(V, N))[:, None]
    if cut is not None:
        F = F[~cut(V)[F].all(1)]
        used, back = np.unique(F, return_inverse=True)
        V, N = V[used], N[used]
        me = bpy.data.meshes.new("cut")
        hc.fill_mesh(me, V, [back.reshape(-1, 3)])
        obj = bpy.data.objects.new("cut", me)
        bpy.context.scene.collection.objects.link(obj)
        solid = obj.modifiers.new("W", "SOLIDIFY")
        solid.thickness, solid.offset = wall, -1
        V, F, N = hc.evaluated(obj)
        bpy.data.objects.remove(obj)
        bpy.data.meshes.remove(me)
    if slot_of is not None:
        mat = np.asarray(slot_of(V), int)[F].min(1)
    ask = lambda x: x(V) if callable(x) else x
    h.add(V, F, mat, part, ask(shade), ask(cover), ask(wear))
    return V, N


def tufts(h, V, N, count, flow, long=(6, 11), wide=1.6, lift=0.5, mat="Fur", keep=None, seed=1, drop=True, shade=(0.88, 1.0), curl=0.9):
    """Locks of hair that lie along flow(points, normals)."""
    rng = np.random.default_rng(seed)
    ids = np.arange(len(V)) if keep is None else np.nonzero(keep(V, N))[0]
    if not len(ids):
        return
    at = ids[rng.integers(0, len(ids), count)]
    p, n = V[at], N[at]
    d = np.asarray(flow(p, n), float) + rng.normal(0, 0.28, p.shape)
    d = d - n * (d * n).sum(1, keepdims=True)
    d /= np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1e-6)
    s = np.cross(n, d)
    L = rng.uniform(*long, count)[:, None]
    W = wide * rng.uniform(0.7, 1.3, count)[:, None]
    rings = []
    for t, w in ((0.0, 0.75), (0.32, 1.0), (0.68, 0.62)):
        c = p + d * L * t + n * (L * lift * (t - curl * t * t) - 0.5)
        rings += [c + s * W * w, c + n * W * w * 0.5, c - s * W * w, c - n * W * w * 0.45]
    rings.append(p + d * L + n * (L * lift * (1 - curl) - 0.5))
    P = np.stack(rings, 1)                                    # count x 13 x 3
    f = []
    for r in (0, 4):
        for k in range(4):
            a, b = r + k, r + (k + 1) % 4
            f += [(a, a + 4, b + 4), (a, b + 4, b)]
    f += [(8 + k, 12, 8 + (k + 1) % 4) for k in range(4)]
    f = arr(f)
    F = (f[None] + (np.arange(count) * 13)[:, None, None]).reshape(-1, 3)
    tone = np.repeat(rng.uniform(*shade, count), 13) * np.tile(np.repeat([0.84, 0.95, 1.0, 1.0], [4, 4, 4, 1]), count)
    h.add(P.reshape(-1, 3), F, mat, np.repeat(0.02 + 0.96 * rng.random(count), len(f)), tone, 0.0, 0.0, drop)


def can(h, a, b, prof, seg=48, squash=1.0, **kw):
    """Turned tin between two points: prof = (radius, share of the way)."""
    a, b = Vector(a), Vector(b)
    L = (b - a).length
    h.k.lathe([(r, t * L) for r, t in prof], seg, M=aim(b - a, a) @ SC(1, squash, 1), **{"ang": 40, **kw})


def bead(h, at, way, r, t=0.7, seg=48, sides=8, mat="Brass", ry=None, **kw):
    h.k.torus(r, t, seg=seg, sides=sides, M=aim(way, at) @ SC(1, (ry or r) / r, 1), mat=mat, **kw)


def bellows(h, a, b, r, count, mat="Steel", deep=0.75, seg=40, **kw):
    prof = []
    for i in range(count):
        t0, t1 = i / count, (i + 1) / count
        prof += [(r * deep, t0 + 0.02), (r * 0.95, mix(t0, t1, 0.35)), (r, mix(t0, t1, 0.5)), (r * 0.95, mix(t0, t1, 0.65)), (r * deep, t1 - 0.02)]
    can(h, a, b, prof, seg, mat=mat, **kw)


def strand(h, pts, r, mat, seg=12, n=None, **kw):
    h.tube(arr([tuple(p) for p in curve(pts, n or 8 * len(pts))]), r, seg, mat, kw.pop("rough", 0.03), **kw)


def ball(h, size, at, mat, seg=32, rows=20, **kw):
    h.k.ball(size, at, seg, rows, mat=mat, **kw)


def bump(d, w):
    return np.exp(-(d / w) ** 2)


def around(a, b):
    """Shortest angle between, for arrays."""
    return (np.asarray(a) - b + PI) % TAU - PI


# ---------------------------------------------------------------- Tin Warden

COAT = {"A": "Kelp", "B": "Shell", "C": "Rust"}
TRIM = {"A": "Steel", "B": "Brass", "C": "Steel"}
CZ = [-3, 4, 12, 25, 38, 47, 53, 56]
CX = [11.6, 12.0, 13.4, 16.2, 15.6, 12.8, 9.0, 7.0]
CY = [13.6, 14.4, 16.4, 20.6, 22.6, 19.6, 11.0, 7.2]


def coat_at(a, z, off=0.0):
    """Point on the tin chest at an angle (0 = front, +90 = right) and height."""
    rx, ry = smooth_table(z, CZ, CX) + off, smooth_table(z, CZ, CY) + off
    c, s = np.cos(a), np.sin(a)
    k = (np.abs(c) ** 2.5 + np.abs(s) ** 2.5) ** (-1 / 2.5)   # a little square, as folded tin is
    return np.stack([rx * k * c, ry * k * s, np.broadcast_to(z, np.shape(a) if np.ndim(a) else np.shape(z))], -1)


def coat_frame(a, z, off=0.0):
    e = 0.02
    p = coat_at(arr(a), arr(float(z)), off)
    n = np.cross(coat_at(arr(a + e), arr(float(z)), off) - coat_at(arr(a - e), arr(float(z)), off), coat_at(arr(a), arr(z + 0.3), off) - coat_at(arr(a), arr(z - 0.3), off))
    return Vector(p), Vector(n / np.linalg.norm(n))


def rivets(h, spots, r=0.7, mat="Brass", drop=True):
    V, F = hc.turned([(1.0, -0.3), (0.95, 0.25), (0.6, 0.62), (0.0, 0.8)], 10)
    h.scatter(V, F, [aim(n, p) @ SC(r) for p, n in spots], mat, drop=drop)


def warden_torso(h, v):
    coat, trim = COAT[v], TRIM[v]
    h.beaten, h.stretch = {"A": 0.35, "B": 0.25, "C": 0.7}[v], 8.0
    seams = [0.38, 1.75, 2.75, -2.75, -1.75]
    U, W = grid(260, 130, True)
    a, z = U * TAU, mix(-3.0, 55.0, W)
    P = coat_at(a, z)
    lift = np.zeros_like(a)
    for s in seams:                                           # folded seams between the sheets
        lift += 0.75 * bump(around(a, s) * 16, 0.75) - 0.25 * bump(np.abs(around(a, s)) * 16 - 1.8, 0.7)
    lap = sm(-0.50, -0.46, around(a, 0)) * sm(0.38, 0.34, around(a, 0))      # the front sheet lies over the others
    lift += 0.9 * lap * sm(48, 44, z)
    N = np.stack([np.cos(a), np.sin(a) * 0.8, 0 * a], -1)
    P = P + N * lift[..., None]
    skin(h, P, 1.4, True, coat, cover=0.15 if v != "C" else 0.35)

    def band(z0, z1, off, mat, a0=0.0, a1=TAU, wrap=True, **kw):
        U, W = grid(160, 9, wrap)
        aa, zz = mix(a0, a1, U), mix(z0, z1, W)
        skin(h, coat_at(aa, zz, off + 0.35 * np.sqrt(np.clip(1 - (2 * W - 1) ** 2, 0, 1))), 0.8, wrap, mat, **kw)
    band(-3.6, 2.2, 1.5, "Leather" if v != "C" else "Steel")
    # Buckle: a crescent over a wave.
    p, n = coat_frame(0.0, -0.6, 2.6)
    h.k.plate(kc.round_rect(8.5, 9.5, 2.0, 5), 1.4, M=aim(n, p), c=0.5, mat="Brass")
    h.k.torus(2.6, 0.5, seg=28, sides=7, M=aim(n, p + n * 0.8), mat="Brass")
    # Skirts of the coat, open in front and behind.
    for side in (1, -1):
        U, W = grid(110, 60, False)
        a = side * mix(mix(0.10, 0.42, W), mix(2.42, 2.30, W), U)
        zz = mix(-1.0, -26.0, W) + 1.0 * np.sin(U * PI) * W
        flare = smooth_table(W, [0, 0.3, 0.7, 1.0], [0, 1.6, 5.4, 8.8])
        pleat = 1.0 * W * np.cos(a * 9 + 0.6) + 0.5 * W * np.cos(a * 17)
        c, s = np.cos(a), np.sin(a)
        rx, ry = 11.9 + flare * 0.85 + pleat, 13.9 + flare + pleat
        skin(h, np.stack([rx * c, ry * s, zz], -1), 1.1, False, coat, cover=0.2 * W)
        hem = np.stack([rx * c, ry * s, zz], -1)
        h.tube(hem[:, -1], 0.85, 10, trim, 0.0)
        h.tube(hem[0], 0.7, 8, trim, 0.0)
        rivets(h, [(Vector(hem[i, -6]) + Vector((c[i, 0], s[i, 0], 0.3)) * 0.6, (c[i, 0], s[i, 0], 0.3)) for i in range(6, 106, 9)], 0.75, trim)
    ball(h, (19, 22, 20), (0, 0, -7), "Steel", 32, 20, sh=0.7)
    # Buttons, two rows.
    for i in range(5):
        zz = 9 + 8.0 * i
        for a in (-0.36 - 0.02 * i, 0.27 + 0.02 * i):
            p, n = coat_frame(a, zz, 1.7)
            h.k.lathe([(1.0, 0), (1.9, 0.3), (2.0, 0.9), (1.6, 1.3), (1.2, 1.1), (0, 1.5)], 20, M=aim(n, p), mat="Brass")
    spots = []
    for s in seams[1:]:
        for zz in np.arange(6, 46, 4.2):
            for d in (-0.10, 0.10):
                p, n = coat_frame(s + d, zz, 0.8)
                spots.append((p, n))
    rivets(h, spots, 0.62, trim)
    # Neck and shoulder rings.
    bellows(h, (0, 0, 53), (1.6, 0, 62.5), 7.6, 4, "Steel", 0.78)
    can(h, (0, 0, 52.4), (0.3, 0, 54.8), [(9.6, 0), (10.4, 0.2), (10.4, 0.8), (9.0, 1.0)], 56, mat="Brass")
    for s in (1, -1):
        can(h, (0, s * 17.5, 46), (0, s * 23.5, 47), [(8.2, 0), (8.2, 0.7), (7.4, 0.95), (4.0, 1.0)], 40, mat="Steel", sh=0.85)
    # Escutcheon of the key.
    p, n = coat_frame(PI, 26, 0.9)
    h.k.lathe([(7.0, -0.8), (7.0, 0.6), (6.2, 1.3), (4.2, 1.4), (3.6, 2.4), (2.4, 2.6), (2.2, 0.4), (0, 0.4)], 40, M=aim(n, p), mat="Brass")
    rivets(h, [(p + Matrix.Rotation(i * PI / 3, 3, n) @ (n.orthogonal().normalized() * 5.2) + n * 1.2, n) for i in range(6)], 0.6, "Steel")

    if v == "A":                                              # cape of overlapping tin scallops
        for layer, (z0, z1, r1, o) in enumerate(((53.5, 38.5, 1.0, 0.0), (54.6, 45.0, 0.72, 0.16))):
            U, W = grid(220, 34, True)
            a = U * TAU
            scallop = np.abs(np.sin(a * 8 + o * 10)) ** 0.6
            zz = mix(z0, z1, W ** 1.25) + 2.4 * (1 - scallop) * W ** 4
            ex = W ** 0.75
            rx, ry = mix(8.8, mix(13, 19.6, r1), ex), mix(9.4, mix(17, 30.0, r1), ex)
            g = 0.55 * bump(np.sin(a * 8 + o * 10), 0.10) * W
            skin(h, np.stack([(rx + g) * np.cos(a), (ry + g) * np.sin(a), zz - 2.2 * np.abs(np.cos(a)) * W], -1), 1.0, True, coat, shade=mix(0.8, 1.0, W), cover=0.1)
            hem = np.stack([(rx + 0.2) * np.cos(a), (ry + 0.2) * np.sin(a), zz - 2.2 * np.abs(np.cos(a)) * W], -1)[:, -1]
            h.tube(np.concatenate([hem, hem[:2]]), 0.6, 8, "Brass", 0.0, end=False)
        # A small clock on the left breast, stopped at evening.
        p, n = coat_frame(-0.72, 30, 1.2)
        M = aim(n, p) @ RZ(90)
        h.k.lathe([(5.2, -1), (5.4, 0.9), (4.7, 1.7), (4.2, 1.2), (4.1, 0.7), (0, 0.7)], 44, M=M, mat="Brass")
        h.k.tube(4.1, 0.25, (0, 0, 0.7), 40, M=M, mat="Shell")
        h.k.ticks(3.4, 12, (0.7, 0.28, 0.2), 1.0, M=M, mat="Ink")
        for ang, L in ((35, 3.1), (190, 2.1)):
            h.k.box((L, 0.42, 0.24), M=M @ RZ(ang) @ T(L / 2 - 0.4, 0, 1.25), c=0, mat="Ink")
    elif v == "B":                                            # short cloak of real cloth, thrown back over the right shoulder
        U, W = grid(230, 70, False)
        a = mix(0.35, TAU - 1.05, U) + PI * 0.0
        a = -a                                                # from the front over the left side to the back and the right
        fold = np.sin(a * 11 + 1.3 * np.sin(a * 3)) * 0.5 + np.sin(a * 5 + 0.7) * 0.5
        long = 33 - 9 * sm(0.72, 1.0, U) + 1.5 * np.sin(a * 5)
        zz = 54.5 - 1.5 * W - long * W ** 1.5
        rx = mix(8.6, 18.8, sm(0, 0.55, W)) + 1.9 * W * fold + 2.6 * W
        ry = mix(9.0, 27.6, sm(0, 0.50, W)) + 1.9 * W * fold + 1.0 * W
        P = np.stack([rx * np.cos(a), ry * np.sin(a), zz], -1)
        P = P + 0.35 * np.stack([pn(P, 6, 3 + i) for i in range(3)], -1)
        skin(h, P, 0.9, False, "Cloth", shade=np.clip(0.80 + 0.26 * fold, 0.5, 1.0), wear=0.3)
        h.tube(P[:, -1], 0.7, 8, "Linen", 0.05)
        U, W = grid(120, 14, True)
        a = U * TAU
        skin(h, np.stack([(9.4 + 2.2 * W) * np.cos(a), (10.0 + 2.2 * W) * np.sin(a), 53.5 + 4.6 * W - 1.0 * np.cos(a)], -1), 0.9, True, "Cloth", shade=0.95)
        p, n = Vector((13.6, -5.5, 50.0)), Vector((0.85, -0.35, 0.4))
        h.k.lathe([(3.0, 0), (3.2, 0.8), (2.4, 1.6), (1.0, 1.3), (0, 1.9)], 24, M=aim(n, p), mat="Brass")
        U, W = grid(90, 8, False)                             # strap across the chest, with a pouch
        a = mix(0.9, -1.25, U)
        zz = mix(47, 7, U)
        skin(h, coat_at(a, zz + (W - 0.5) * 4.2, 1.9), 0.8, False, "Leather")
        p, n = coat_frame(-1.35, 3.5, 3.4)
        h.stone((-3.2, -4.5, -5), (3.2, 4.5, 5), 0.7, 1.4, 0.25, 0, 0, 0, skip=(), mat="Leather", crack=0, M=T(*p) @ RZ(math.degrees(-1.35)))
        h.k.box((1.0, 9.6, 4.4), (3.4, 0, 2.6), c=0.4, M=T(*p) @ RZ(math.degrees(-1.35)), mat="Leather", sh=0.85)
    else:                                                     # shoulder cans, a gauge, patches
        for s in (1, -1):
            U, W = grid(90, 30, False)
            a = mix(-1.75, 1.75, U)
            bow = W * PI * 0.55
            R = 11.5 + 1.2 * (s < 0)
            P = np.stack([R * np.sin(a) * np.sin(bow + 0.25), s * (16 + (R + 1.5) * np.cos(a) * np.sin(bow + 0.25)), 44 + R * 0.95 * np.cos(bow + 0.25) - 2], -1)
            skin(h, P if s < 0 else P, 1.1, False, "Steel" if s > 0 else "Rust", cover=0.4)
            for j in (12, 29):
                h.tube(P[:, j], 0.6, 8, "Brass" if j == 29 else "Steel", 0.0)
        p, n = coat_frame(0.72, 30, 1.0)
        M = aim(n, p)
        h.k.lathe([(5.6, -1), (5.8, 1.6), (5.0, 2.4), (4.6, 1.4), (0, 1.4)], 44, M=M, mat="Brass")
        h.k.tube(4.6, 0.2, (0, 0, 1.3), 40, M=M, mat="Paper")
        h.k.ticks(3.7, 9, (0.8, 0.3, 0.2), 1.6, 200, 520, M=M, mat="Ink")
        h.k.box((4.2, 0.45, 0.25), M=M @ RZ(70) @ T(1.4, 0, 1.8), c=0, mat="Ink")
        strand(h, [Vector(p) - Vector((0, 0, 5.5)), Vector(p) + Vector((2.5, 1, -10)), coat_frame(0.5, 12, 1.6)[0]], 0.9, "Brass")
        for a0, z0, w, hh, m in ((-0.95, 18, 0.42, 9, "Steel"), (2.2, 33, 0.40, 11, "Steel"), (-2.3, 14, 0.5, 8, "Brass")):
            U, W = grid(30, 24, False)
            skin(h, coat_at(a0 + (U - 0.5) * 2 * w * (1 - 0.12 * W), z0 + (W - 0.5) * hh * 2 * (1 - 0.15 * U), 1.15), 0.7, False, m, cover=0.25)
            rivets(h, [coat_frame(a0 + x * w * 0.84, z0 + y * hh * 0.84, 1.6) for x, y in ((-1, -1), (0, -1), (1, -1), (1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0))], 0.7, "Brass")


def ellipse_brim(h, z, rx, ry, wide, mat, front=1.4, drop=(3.0, 1.0), at=(0, 0), t=0.9, seg=150):
    """Brim of a hat. drop: how far the rim hangs in front and at the sides."""
    U, W = grid(seg, 14, True)
    a = U * TAU
    ff = sm(0.1, 1.0, np.cos(a))
    w = wide * (1 + (front - 1) * ff)
    low = mix(drop[1], drop[0], ff)
    P = np.stack([at[0] + (rx + w * W) * np.cos(a), at[1] + (ry + w * W) * np.sin(a), z - low * W ** 1.6 + 0.8 * W ** 6], -1)
    skin(h, P, t, True, mat)
    return P[:, -1]


def bezel(h, x0, x1, r, mat="Brass", z=17.0):
    """Mouth of the lamp, with screws. The lens stands in it."""
    h.k.lathe([(r - 3.2, 0), (r - 0.6, 0), (r, 0.8), (r, x1 - x0 - 1.4), (r - 1.0, x1 - x0), (r - 2.4, x1 - x0), (r - 2.9, x1 - x0 - 1.2), (r - 2.9, 2.0), (0, 2.0)], 64, M=T(x0, 0, z) @ RY(90), mat=mat)
    rivets(h, [((x1 - 0.2, (r - 1.6) * math.cos(a), z + (r - 1.6) * math.sin(a)), (1, 0, 0)) for a in [TAU * i / 8 + 0.39 for i in range(8)]], 0.75, "Steel")


def warden_head(h, v):
    coat, trim = COAT[v], TRIM[v]
    h.beaten = {"A": 0.3, "B": 0.15, "C": 0.6}[v]
    can(h, (0, 0, -1.5), (0, 0, 6), [(6.4, 0), (7.4, 0.12), (7.8, 0.3), (9.6, 0.62), (12.4, 1.0)], 56, mat="Steel")
    if v == "A":
        prof = [(0, 0), (6.5, 0.01), (10.5, 0.05), (13.6, 0.16), (15.2, 0.34), (15.6, 0.62), (15.4, 0.8), (15.9, 0.82), (15.9, 0.90), (15.2, 0.92), (15.2, 1.0), (0, 1.0)]
        can(h, (-16, 0, 17), (16, 0, 17), prof, 88, mat=coat)
        bezel(h, 14, 22.5, 16.2)
        for s in (1, -1):                                     # hinges of the lamp, and slits for its heat
            h.k.lathe([(4.6, -1), (4.6, 1.2), (3.6, 2.4), (1.8, 2.6), (1.6, 4.2), (0, 4.4)], 32, M=aim((0, s, 0), (0, s * 15.3, 17)), mat="Brass")
            for i in range(4):
                h.k.box((1.5, 1.6, 9 - abs(i - 1.5)), (-6.2 - 2.6 * i, s * (14.7 - 0.55 * i), 17), c=0.5, mat="Steel", M=None)
        # Helmet: high dome of eight sheets, comb, badge.
        U, W = grid(240, 80, True)
        a, b = U * TAU, W * PI / 2
        rr = np.cos(b) ** 0.72
        panel = np.abs(np.sin(a * 4))
        k = 1 + 0.022 * panel ** 0.5 - 0.02
        P = np.stack([-1.0 + 17.4 * rr * k * np.cos(a), 16.8 * rr * k * np.sin(a), 24.5 + 24.5 * np.sin(b) ** 0.95], -1)
        skin(h, P[:, :-1], 1.0, True, coat, cover=0.1)
        for i in range(8):
            q = P[(i * 30) % 240, :-3]
            h.tube(q, 0.55, 8, "Brass" if i % 4 else "Steel", 0.0)
        rim = ellipse_brim(h, 25.2, 17.0, 16.4, 5.2, coat, 0.03, (0.4, 1.6), (-1, 0))        # nothing in front: there it would cut through the lamp
        h.tube(np.concatenate([rim, rim[:2]]), 0.75, 8, "Brass", 0.0, end=False)
        U, W = grid(120, 9, True)
        a = U * TAU
        skin(h, np.stack([-1 + (17.9 + 0.4 * np.sin(W * PI)) * np.cos(a), (17.3 + 0.4 * np.sin(W * PI)) * np.sin(a), 25.6 + 3.4 * W], -1), 0.7, True, "Leather")
        t = np.linspace(-0.98, 1.0, 40)                       # comb from brow to nape
        top = np.stack([-1 + 17.6 * np.sin(t * PI / 2), 0 * t, 25.5 + 24 * np.cos(t * PI / 2) ** 0.9], -1)
        up = np.stack([0.75 * np.sin(t * PI / 2), 0 * t, np.cos(t * PI / 2) ** 0.8], -1)
        high = 1.2 + 4.6 * np.cos(t * PI / 2) ** 0.7 * (1 + 0.10 * np.cos(np.arange(40) * PI))
        U, W = grid(40, 8, False)
        C = top[:, None] + up[:, None] * (W * high[:, None])[..., None]
        skin(h, C, 1.6 - 0.9 * W, False, "Steel")
        h.tube(C[:, -1], 0.7, 8, "Brass", 0.0)
        # Badge: a bell glass over a wave.
        M = T(15.6, 0, 34.5) @ RY(66) @ RZ(90)
        h.k.plate([(-4.6, -5), (4.6, -5), (4.8, -1), *[(4.8 * math.cos(x), 5.4 * math.sin(x)) for x in np.linspace(0.05, PI - 0.05, 14)], (-4.8, -1)], 1.0, M=M, c=0.35, mat="Brass")
        h.k.plate([(-2.6, -3.4), (2.6, -3.4), *[(2.7 * math.cos(x), 0.4 + 2.9 * math.sin(x)) for x in np.linspace(0.0, PI, 10)]], 1.8, M=M, c=0.4, mat="Steel")
        for s in (1, -1):                                     # chin strap of brass scales
            for i in range(9):
                t = i / 8
                p = (3.5 + 5 * math.sin(t * 2.6), s * (16.2 - 5.5 * t ** 2), 24 - 21 * t)
                h.k.ball((2.6, 1.4, 2.8), p, 12, 8, mat="Brass")
    elif v == "B":
        h.k.box((29, 29, 3.4), (-1, 0, 5.6), c=1.1, mat="Brass")
        h.k.box((25, 25, 2.2), (-1, 0, 33.2), c=0.6, mat="Brass")
        for x, y in ((-1, -1), (-1, 1), (1, -1), (1, 1)):
            can(h, (-1 + 12.4 * x, 12.4 * y, 6), (-1 + 12.4 * x, 12.4 * y, 34), [(1.9, 0), (1.9, 0.06), (1.2, 0.10), (1.2, 0.46), (1.7, 0.5), (1.2, 0.54), (1.2, 0.90), (1.9, 0.94), (1.9, 1)], 20, mat="Brass")
        h.k.box((23, 23, 26), (-1, 0, 20), c=0.5, mat="Amber", sh=0.42)
        for s in (1, -1):                                     # bars before the panes
            h.k.box((23, 1.0, 1.4), (-1, s * 12.2, 20), c=0.3, mat="Brass")
            h.k.box((1.4, 1.0, 26), (-1, s * 12.2, 20), c=0.3, mat="Brass")
        h.k.box((1.0, 23, 26), (-12.9, 0, 20), c=0.4, mat=coat)
        h.k.box((2.4, 25, 27), (11.6, 0, 20), c=0.8, mat=coat)
        bezel(h, 11, 22.5, 14.8, "Brass")
        # Peaked roof with a vent under it.
        U, W = grid(4 * 44, 46, True)
        a = U * TAU
        sq = 1 / np.maximum(np.abs(np.cos(a)), np.abs(np.sin(a)))
        sq = np.minimum(sq, 1.34)
        R = 19.5 * (1 - W) ** 1.0 + 3.0 * W
        R = R + 1.8 * (1 - W) ** 7
        zz = 34 + 16.5 * W ** 1.25
        P = np.stack([-1 + R * sq * np.cos(a), R * sq * np.sin(a), zz], -1)
        skin(h, P, 1.0, True, "Steel", cover=0.15)
        for i in range(4):
            q = P[22 + 44 * i]
            h.tube(q, 0.8, 8, "Brass", 0.0)
        e = P[:, 0]
        h.tube(np.concatenate([e, e[:2]]), 0.8, 8, "Brass", 0.0, end=False)
        for i in range(4):                                    # standing seams
            for d in (-13, 13):
                q = P[(44 * i + d) % 176, 1:34]
                h.tube(q + arr([0, 0, 0.6]), 0.45, 6, "Steel", 0.0, drop=True)
        can(h, (-1, 0, 49), (-1, 0, 57), [(3.8, 0), (3.8, 0.30), (5.8, 0.34), (5.4, 0.46), (3.0, 0.72), (1.2, 0.86), (1.4, 0.93), (0, 1)], 36, mat="Brass")
        h.k.torus(5.0, 0.75, seg=40, sides=10, M=T(-1, 0, 60.5) @ RX(90) @ RZ(0), mat="Steel")
        # A peak over the eye, and side flaps like a coachman's.
        U, W = grid(70, 14, False)
        a = mix(-1.05, 1.05, U)
        P = np.stack([12 + (13.5 * W) * np.cos(a * 0.75), (15.5 + 2.5 * W) * np.sin(a) * 1.05, 33.4 - 3.8 * W ** 1.5 - 1.8 * np.abs(np.sin(a)) ** 2], -1)
        skin(h, P, 1.1, False, "Leather")
        h.tube(P[:, -1], 0.7, 8, "Brass", 0.0)
    else:
        prof = [(12.6, 0), (14.4, 0.03), (14.4, 0.10), (13.6, 0.13), (13.8, 0.55), (14.1, 0.80), (15.4, 0.84), (15.4, 0.92), (13.0, 0.97), (9.5, 1.0)]
        can(h, (-1, 0, 4), (-1, 0, 34), prof, 80, mat="Rust")
        bezel(h, 10, 22.5, 15.0)
        for s in (1, -1):
            h.k.box((9, 1.4, 12), (-4, s * 13.6, 17), c=0.5, mat="Steel", M=None)
            rivets(h, [((-4 + x * 3.6, s * 14.5, 17 + z * 5), (0, s, 0)) for x in (-1, 1) for z in (-1, 0, 1)], 0.7, "Brass")
        # Crooked pipe: three joints, each a little off.
        spine = [(-1, 0, 33), (-2.5, 1.0, 44), (-0.5, 3.5, 54), (-4.5, 4.8, 63)]
        for i, (p, q) in enumerate(zip(spine, spine[1:])):
            r = 9.4 - 0.5 * i
            can(h, p, q, [(r + 1.0, 0), (r + 1.2, 0.05), (r + 1.0, 0.12), (r, 0.15), (r - 0.1, 0.9), (r + 0.5, 0.97), (r + 0.3, 1.05)], 56, mat=("Rust", "Steel", "Rust")[i], cover=0.35)
        d = (Vector(spine[-1]) - Vector(spine[-2])).normalized()
        c = Vector(spine[-1]) + d * 6.5
        can(h, c - d * 1.5, c + d * 7, [(15.5, 0), (15.9, 0.06), (15.2, 0.16), (9, 0.52), (3, 0.82), (1.6, 0.9), (1.8, 1.0), (0, 1.12)], 56, mat="Steel", cover=0.4)
        for i in range(4):
            o = Matrix.Rotation(i * PI / 2 + 0.5, 3, d) @ d.orthogonal().normalized() * 9.2
            strand(h, [Vector(spine[-1]) + o * 0.98 - d * 2, c + o * 1.1], 0.55, "Brass", 8, 6)
        U, W = grid(70, 12, False)                            # sheet nailed on as a brow, hanging on one side
        a = mix(-1.15, 1.15, U)
        P = np.stack([10 + 13 * W * np.cos(a * 0.6), 15.5 * np.sin(a) * (1 + 0.1 * W), 32.8 - 4 * W ** 1.4 - 2.4 * np.sin(a) * W], -1)
        skin(h, P, 1.0, False, "Steel", cover=0.3)
        rivets(h, [((11.5, 13 * math.sin(a), 33.4), (0.2, 0, 1)) for a in np.linspace(-1, 1, 6)], 0.75, "Brass")


def warden_lens(h, v):
    prof = [(12.6, 0), (12.6, 1.6)]
    for i in range(1, 6):                                     # rings, as in the lamp of a lighthouse
        r0, r1 = 12.6 - 1.75 * (i - 1), 12.6 - 1.75 * i
        z = 1.6 + 4.4 * (1 - (r0 / 12.6) ** 2)
        prof += [(r0 - 0.35, z + 0.9), (r1 + 0.1, z + 0.35)]
    prof += [(3.4, 6.6), (2.2, 7.3), (0, 7.6)]
    h.k.lathe(prof, 72, M=T(15.5, 0, 17) @ RY(90), mat="Amber", ang=30)


def grip(h, mat, x=10.0, z=-63.0, r=2.2, ring=None):
    """A closed tin fist round a rod along X."""
    for i in range(4):
        fx = x - 4.4 + 2.9 * i
        k = r + 1.35
        strand(h, [(fx - 0.3, 1.0, z + k + 2.4), (fx, k, z + 1.4), (fx, k - 0.3, z - 1.6), (fx, 0.3, z - k), (fx, -k + 0.2, z - 1.2), (fx, -k + 0.4, z + 0.9)], [1.45, 1.55, 1.4, 1.2], mat, 12, 26)
        for q, w in (((fx, k + 0.1, z + 1.6), (0, 1, 0.4)), ((fx, k - 1.0, z - 2.6), (0, 0.7, -1))):
            h.k.torus(1.55, 0.35, seg=16, sides=6, M=aim((0, 0.2, -1) if q[2] > z else (0, -1, -0.5), q), mat="Brass") if ring else None
    strand(h, [(x - 5, -1.6, z + 5.4), (x - 1.5, -3.6, z + 3.8), (x + 3.2, -3.4, z + 2.6)], [1.7, 1.6, 1.2], mat, 12, 16)
    h.k.ball((13, 7.6, 8.6), (x - 0.4, 0.4, z + 5.6), 28, 18, mat=mat)


def warden_arm(h, v):
    coat, trim = COAT[v], TRIM[v]
    h.beaten = {"A": 0.2, "B": 0.15, "C": 0.45}[v]
    ball(h, (14.5, 14.5, 15), (0, 0, -0.5), "Steel")
    can(h, (0, 0, -3), (0, 1.2, -28), [(6.6, 0), (7.6, 0.06), (7.8, 0.2), (7.0, 0.7), (6.4, 0.92), (6.9, 0.95), (6.9, 1.0), (4, 1.0)], 56, mat=coat, cover=0.1)
    bead(h, (0, 0.2, -6.6), (0, 0.05, -1), 7.9, 0.6, mat=trim)
    bead(h, (0, 1.15, -27), (0, 0.05, -1), 6.9, 0.7, mat=trim)
    bellows(h, (0, 1.2, -27.5), (1.6, 1.2, -35.5), 6.1, 4, "Steel")
    can(h, (1.2, 1.2, -34.5), (8.0, 0.3, -56), [(5.0, 0), (6.0, 0.05), (5.6, 0.35), (6.0, 0.6), (8.4, 0.95), (8.9, 1.0), (7.6, 1.0), (5.0, 0.86)], 56, mat=coat if v != "C" else "Steel", cover=0.15)
    way = Vector((6.8, -0.9, -21.5)).normalized()
    bead(h, Vector((8.0, 0.3, -56)) - way * 0.4, way, 8.6, 0.75, mat="Brass")
    bead(h, Vector((1.2, 1.2, -34.5)) + way * 1.2, way, 6.1, 0.6, mat=trim)
    q = way.orthogonal().normalized()
    rivets(h, [(Vector((8.0, 0.3, -56)) - way * 3.6 + (Matrix.Rotation(TAU * i / 9, 3, way) @ q) * 8.1, Matrix.Rotation(TAU * i / 9, 3, way) @ q) for i in range(9)], 0.7, "Brass")
    if v == "A":                                              # chevrons on the sleeve
        for i in range(2):
            strand(h, [(-4.5, 6.6, -14 - 4 * i), (0, 8.0, -18 - 4 * i), (4.5, 6.6, -14 - 4 * i)], 0.7, "Brass", 8, 14)
    if v == "B":
        U, W = grid(70, 10, True)
        a = U * TAU
        skin(h, np.stack([(7.5 + 0.5 * np.sin(a * 9)) * np.cos(a), 0.7 + (7.5 + 0.5 * np.sin(a * 9)) * np.sin(a), -18 - 4 * W], -1), 0.8, True, "Cloth")
    if v == "C":
        U, W = grid(24, 20, False)
        a = mix(0.6, 2.4, U)
        skin(h, np.stack([7.7 * np.cos(a), 0.6 + 7.7 * np.sin(a), mix(-10, -21, W)], -1), 0.7, False, "Brass", cover=0.3)
    grip(h, "Leather" if v == "B" else "Steel", ring=v != "B")


def warden_baton(h, v):
    M = RY(90)
    if v == "A":
        h.k.lathe([(0, -10), (2.4, -9.8), (3.0, -8.8), (2.4, -7.6), (1.8, -7.2), (1.8, -6.4)], 32, M=M, mat="Brass")
        prof = [(1.9, -6.6)]
        for i in range(9):
            prof += [(2.15, -6.0 + 1.5 * i), (1.8, -5.2 + 1.5 * i)]
        h.k.lathe(prof, 32, M=M, mat="Leather")
        h.k.lathe([(2.2, 7.2), (3.5, 7.4), (3.7, 8.2), (3.5, 9.0), (2.6, 9.2)], 36, M=M, mat="Brass")
        h.k.lathe([(2.3, 9), (2.6, 12), (3.2, 26), (3.5, 38), (3.4, 42), (2.6, 44.6), (1.2, 45.8), (0, 46)], 40, M=M, mat="Wood")
        for x in (16, 33):
            h.k.lathe([(3.05 + (x - 16) * 0.025, x), (3.45 + (x - 16) * 0.025, x + 0.3), (3.5 + (x - 16) * 0.025, x + 2.3), (3.1 + (x - 16) * 0.025, x + 2.6)], 36, M=M, mat="Steel")
        strand(h, [(-8.5, 0, 0), (-10, 1, -6), (-7, 2, -13), (-4, 0.5, -8), (-6.5, 0, -1.5)], 0.45, "Leather", 8, 34)
    elif v == "B":                                            # watchman's rattle: a box that turns round a toothed wheel
        h.k.lathe([(0, -9), (2.2, -8.8), (2.5, -7), (1.9, -4), (2.2, 2), (1.8, 7), (2.6, 8.4), (2.0, 9.6), (1.5, 10), (1.5, 24), (0, 24)], 32, M=M, mat="Wood")
        h.k.gear(5.0, 12, 4.4, M=T(15, 0, 0) @ RY(90), mat="Brass")
        for x, w in ((10.8, 1.5), (20.2, 1.5)):
            h.k.box((w, 9, 34), (x, 0, 12.5), c=0.7, mat="Wood")
        h.k.box((10.9, 9, 2.2), (15.5, 0, 28.6), c=0.7, mat="Wood")
        h.k.box((8.2, 1.4, 25), (15.5, 1.5, 15.5), c=0.5, mat="Wood", sh=0.85)
        for x in (10.8, 20.2):
            for z in (-1.5, 26.5):
                h.k.box((2.0, 9.6, 2.4), (x, 0, z), c=0.5, mat="Brass")
    else:                                                     # lamplighter's hook
        h.k.lathe([(0, -26), (1.4, -25.5), (1.7, -24), (1.5, -20), (1.5, 44), (2.4, 45), (2.4, 48), (1.3, 49), (1.3, 58), (0, 58.4)], 28, M=M, mat="Wood")
        for x in (-7, 6.5):
            h.k.lathe([(1.5, x), (2.3, x + 0.3), (2.3, x + 1.5), (1.5, x + 1.8)], 28, M=M, mat="Brass")
        strand(h, [(56, 0, 0), (62, 0, 0.5), (68, 0, 4), (69, 0, 11), (63, 0, 15), (57, 0, 12.5), (57, 0, 9)], [1.6, 1.7, 1.5, 0.5], "Steel", 14, 50)
        strand(h, [(50, 0, 0), (53, 0, -5), (59, 0, -8), (66, 0, -8)], [1.1, 1.1, 1.2], "Brass", 12, 24)
        ball(h, (6, 4, 4), (69, 0, -8), "Amber", 20, 14)


def warden_thigh(h, v):
    h.beaten = 0.15
    ball(h, (13, 13, 13), (0, 0, 0), "Steel")
    can(h, (0, 0, -2), (0, 0, -36), [(5.6, 0), (6.8, 0.04), (7.0, 0.2), (6.2, 0.75), (5.8, 0.93), (6.4, 0.96), (6.2, 1.0), (4, 1.0)], 52, mat="Steel", cover=0.15)
    bead(h, (0, 0, -34.4), (0, 0, -1), 6.3, 0.6)
    bead(h, (0, 0, -9), (0, 0, -1), 7.1, 0.5)
    for a in (0.6, -0.6, 2.5, -2.5):
        strand(h, [(6.9 * math.cos(a), 6.9 * math.sin(a), -9), (6.2 * math.cos(a), 6.2 * math.sin(a), -33)], 0.35, "Steel", 8, 10)


def warden_shin(h, v):
    h.beaten = 0.15
    ball(h, (12.5, 12.5, 12.5), (0, 0, 0), "Steel")
    h.k.lathe([(6.8, -1), (6.8, 0.6), (5.8, 1.8), (3.4, 2.2), (0, 3.2)], 40, M=aim((1, 0, 0.1), (4.2, 0, 0.2)), mat="Brass")          # knee cap
    U, W = grid(120, 60, True)
    a, z = U * TAU, mix(-4.5, -34, W)
    calf = 6.2 + 1.6 * bump(W - 0.28, 0.22) - 1.6 * W
    ridge = 0.9 * bump(around(a, 0), 0.22)
    skin(h, np.stack([-0.8 * bump(W - 0.3, 0.3) + (calf + ridge) * np.cos(a), calf * np.sin(a), z], -1), 1.0, True, "Steel", cover=0.2 * W)
    bead(h, (-0.2, 0, -4.8), (0, 0, -1), 6.5, 0.65)
    bead(h, (0, 0, -33.6), (0, 0, -1), 4.8, 0.7)
    for zz in (-13, -23):
        bead(h, (-0.6, 0, zz), (0, 0, -1), 7.2 if zz > -20 else 6.0, 0.55, mat="Leather")
        h.k.box((1.4, 3.2, 2.8), (6.6 if zz > -20 else 5.6, 0, zz), c=0.4, mat="Brass")
    ball(h, (8.6, 8.6, 8.6), (0, 0, -37), "Steel")


def warden_boot(h, v):
    def make(k):
        k.lathe([(5.6, 3), (5.8, 0), (6.4, -5), (0, -6)], 30)
        k.ball((16, 11.5, 11), (2, 0, -3), 24, 14)
        k.ball((18, 12.5, 9.5), (10.5, 0.3, -4.2), 24, 14)
        k.ball((12, 11, 8.5), (-3, 0, -4), 24, 14)
    fuse(h, make, 0.45, 5, lambda V, N: 0.35 * fbm(V, (3, 6, 3), 3, 3) * sm(9, 2, V[:, 0]) + np.where(V[:, 2] < -6.4, -0.0, 0), "Leather")
    out = [(14 * math.cos(a) * 1.02 + 5.2, 6.8 * math.sin(a) * (1 + 0.10 * math.cos(a))) for a in np.linspace(0, TAU, 48, endpoint=False)]
    h.k.plate(out, 1.8, (0, 0.2, -7.1), c=0.4, mat="Wood", sh=0.7)
    h.k.box((8, 10, 2.6), (-4.4, 0, -6.4), c=0.6, mat="Wood", sh=0.7)
    U, W = grid(50, 26, False)                                # toe cap
    a, b = mix(-1.5, 1.5, U), mix(0.02, 1.35, W)
    skin(h, np.stack([10.8 + 9.2 * np.cos(a) * np.cos(b), 0.3 + 6.9 * np.sin(a) * np.cos(b) ** 0.8, -6.3 + 6.6 * np.sin(b)], -1), 0.7, False, "Brass")
    bead(h, (0, 0, 2.8), (0, 0, 1), 5.9, 0.7)
    for i in range(3):
        strand(h, [(5.0 + 2.0 * i, -4.6, 0.4 - 1.0 * i), (6.3 + 2.0 * i, 0, 2.0 - 1.1 * i), (5.0 + 2.0 * i, 4.6, 0.4 - 1.0 * i)], 0.45, "Linen", 8, 14, drop=True)


def warden_tail(h, v):
    coat, trim = COAT[v], TRIM[v]
    h.beaten = 0.3
    U, W = grid(60, 80, False)
    y = mix(-7.6 + 1.0 * W, 8.0 + 3.8 * W, U)
    z = -46.0 * W * (1 - 0.13 * (1 - U) ** 2) + 1.0
    pleat = 1.1 * W * np.sin(U * TAU * 1.5 + 0.5)
    x = -1.5 - 7.5 * W + 3.8 * W * W - 0.035 * (y - 1) ** 2 * -1 + pleat - 1.2
    P = np.stack([x, y, z], -1)
    skin(h, P, 1.0, False, coat, cover=0.25 * W)
    skin(h, P + arr([1.1, 0, 0.4]), 0.5, False, "Cloth" if v != "C" else "Steel", shade=0.7, wear=0.2)
    h.tube(np.concatenate([P[0], P[1:, -1], P[-1, -2::-1]]), 0.75, 8, trim, 0.0)
    rivets(h, [(P[8 + 11 * i, 74] + arr([-0.6, 0, 0]), (-1, 0, 0.1)) for i in range(5)], 0.7, "Brass")
    h.k.lathe([(1.0, 0), (1.9, 0.3), (2.0, 0.9), (1.2, 1.1), (0, 1.5)], 20, M=aim((-1, 0, 0.1), P[30, 6] + arr([-0.4, 0, 0])), mat="Brass")


def warden_whistle(h, v):
    for i in range(8):
        h.k.torus(0.95, 0.26, seg=16, sides=6, M=T(0.3, 0, -0.6 - 1.45 * i) @ RX(90) @ RY(90 * (i % 2)) @ SC(1, 1.3, 1), mat="Brass")
    h.k.torus(1.3, 0.35, seg=20, sides=8, M=T(0.3, 0, -12.6) @ RX(90), mat="Steel")
    h.k.ball((6.6, 4.6, 6.6), (0.3, 0, -17), 32, 20, mat="Brass")
    h.k.box((7, 3.9, 2.8), (4.6, 0, -15.1), c=0.7, mat="Brass")
    h.k.box((1.6, 3.0, 1.2), (3.2, 0, -13.7), c=0.2, mat="Ink")


def warden_key(h, v):
    h.k.lathe([(1.7, 0), (1.7, 9), (2.6, 9.4), (2.9, 10.8), (2.2, 12), (1.8, 12.6), (1.8, 15), (0, 15)], 32, mat="Brass")
    for s in (1, -1):
        a = np.linspace(0, TAU, 60)
        loop = np.stack([s * (7.2 + 5.6 * np.cos(a)), 0 * a, 19.5 + 5.0 * np.sin(a) - 1.2 * np.cos(a)], -1)
        h.tube(np.concatenate([loop, loop[1:3]]), 1.5, 14, "Brass", 0.02, flat=0.72, up=(0, 1, 0))
    h.k.ball((7, 3.6, 6), (0, 0, 17), 28, 18, mat="Brass")
    h.k.ball((3.2, 4.6, 3.2), (0, 0, 17), 20, 14, mat="Steel")


# ---------------------------------------------------------------- Shutterback

def board_wall(h, a, b, z0, z1, thick, mat, n, seed, out=1, axis="x", at=0.0, shade=1.0, upright=False):
    """Wall of boards that overlap, between a and b along the other axis, its face at `at`."""
    rng = random.Random(seed)
    count = max(1, round((b - a if upright else z1 - z0) / n))
    for i in range(count):
        t0, t1 = i / count, (i + 1) / count
        if upright:
            lo, hi = (a + (b - a) * t0 + 0.15, z0), (a + (b - a) * t1 - 0.15, z1)
        else:
            lo, hi = (a, z0 + (z1 - z0) * t0), (b, z0 + (z1 - z0) * t1 + 0.6)
        d = rng.uniform(-0.35, 0.35)
        x0, x1 = sorted((at + out * d, at - out * thick))
        L, H = ((x0, lo[0], lo[1]), (x1, hi[0], hi[1])) if axis == "x" else ((lo[0], x0, lo[1]), (hi[0], x1, hi[1]))
        h.stone(L, H, 2.4, 0.9, 0.35, 0.35, 0.3, 0.4, skip=(), seed=rng.uniform(1, 90), mat=mat, crack=0.25, shade=shade * rng.uniform(0.86, 1.0), cover=0.2 * (z0 < 20))


def dark_inside(h, x0, x1, y, z1):
    """Black cloth inside, so that nothing shows through the gaps."""
    for s in (1, -1):
        h.k.box((x1 - x0, 1, z1 - 2), ((x0 + x1) / 2, s * y, z1 / 2 + 1), c=0, mat="Slate", sh=0.18, wear=0.0)


def roof_slate(h, M, w, L, seed, mat="Slate", t=1.5, res=2.2, drop=False):
    h.stone((-w / 2, -L / 2, -t / 2), (w / 2, L / 2, t / 2), (res, res, t), 0.5, 0.45, 0.9, 0.9, 0.6, skip=(), seed=seed, mat=mat, crack=0.2, M=M, cover=0.35, drop=drop, shade=0.72 + 0.28 * ((seed * 7.7) % 1.0))


def crooked(lean=0.05, sway=2.0, twist=0.05, top=140.0):
    """The house stands a little askew the higher one looks. Up to 60 above the floor it is straight, for the shutters."""
    def go(V):
        t = np.clip((V[:, 2] - 88) / (top - 88), 0, 1.3)
        a = twist * t
        x, y = V[:, 0], V[:, 1]
        c, s = np.cos(a), np.sin(a)
        return np.stack([x * c - y * s - lean * 40 * t * t, x * s + y * c + sway * 4 * t * t, V[:, 2]], -1)
    return go


def shutter_house(h, v):
    rng = random.Random(5 + ord(v))
    if v == "A":
        h.bend = crooked(0.06, 1.4, 0.06)
        wall = "Shell"
        # Plinth, step, walls.
        for s in (1, -1):
            for i in range(4):
                h.stone((-55 + 27 * i, s * 52 - 5, 0), (-28.6 + 27 * i, s * 52 + 7 * (s > 0) + 5 * (s < 0) - (2 if s < 0 else 0), 10), 2.2, 1.6, 0.7, 0.8, 0.8, 0.8, skip=(), seed=i * 3.1 + s, mat="Slate", cover=0.4)
            h.stone((46, s * 44 - 13, 0), (56, s * 44 + 13, 10), 2.2, 1.6, 0.7, 0.8, 0.8, 0.8, skip=(), seed=21 + s, mat="Slate", cover=0.4)
            h.stone((-57, s * 38 - 18, 0), (-48, s * 38 + 18, 10), 2.4, 1.6, 0.7, 0.8, 0.8, 0.8, skip=(), seed=27 + s, mat="Slate", cover=0.4)
            board_wall(h, -52, 50, 9, 90, 4, wall, 9.5, 31 + s, s, "y", s * 55)
            board_wall(h, s * 31 if s > 0 else -54, 54 if s > 0 else -31, 9, 92, 4, wall, 9.5, 41 + s, 1, "x", 53)
            board_wall(h, 19 if s > 0 else -54, 54 if s > 0 else -19, 9, 92, 4, wall, 9.5, 51 + s, -1, "x", -53)
            for x in (-53, 52):
                h.stone((x - 3.2, s * 54 - 3.2, 4), (x + 3.2, s * 54 + 3.2, 92), 2.2, 0.8, 0.4, 0.8, 0.4, 0.6, skip=(), seed=61 + x + s, mat="Wood")
        board_wall(h, -20, 20, 70, 92, 4, wall, 8, 71, -1, "x", -53)
        dark_inside(h, -48, 47, 50, 90)
        h.stone((44, -36, 0), (68, 36, 5), 1.8, 1.8, 0.8, 1.2, 1.0, 1.0, skip=(), seed=81, mat="Slate", carve=lambda X, N: -1.5 * bump(X[:, 1], 16) * (N[:, 2] > 0.6), cover=0.25)
        # Door case with pilasters, lintel and a fan of glass.
        for s in (1, -1):
            h.k.box((7, 7, 82), (54.5, s * 35.2, 46), c=0.9, mat="Linen")
            for i in range(3):
                h.k.box((1.4, 1.1, 66), (58.2, s * (33.4 + 1.8 * i), 46), c=0.4, mat="Linen", sh=0.95)
            h.k.box((9, 9.4, 6), (54.8, s * 35.2, 8), c=1.2, mat="Linen")
            h.k.box((9, 9.4, 5), (54.8, s * 35.2, 88), c=1.2, mat="Linen")
        h.k.box((9, 82, 6), (55, 0, 92.5), c=1.4, mat="Linen")
        h.k.box((13, 88, 3), (56, 0, 96.5), c=1.0, mat="Slate")
        # Front and back gable, a round window, barge boards.
        for x, o in ((52, 1), (-50, -1)):
            for i in range(9):
                z0 = 92 + 5.2 * i
                w = 56 * (1 - (z0 - 86) / 56)
                if w > 3:
                    h.stone((x - 3, -w, z0), (x + 1.5, w, z0 + 5.6), 2.4, 0.7, 0.35, 0.3, 0.2, 0.4, skip=(), seed=90 + i + o, mat=wall, crack=0.2, shade=rng.uniform(0.85, 1))
        h.k.lathe([(11.5, 0), (11.5, 3.6), (10.5, 4.6), (8.8, 4.2), (8.4, 1.6), (0, 1.6)], 56, M=T(53, 0, 112) @ RY(90), mat="Brass")
        h.k.tube(8.5, 0.6, (0, 0, 1.4), 48, M=T(53, 0, 112) @ RY(90), mat="Amber", sh=0.8)
        for a in (0, 90):
            h.k.box((1.2, 17, 1.2), M=T(55.6, 0, 112) @ RX(a), c=0.3, mat="Brass")
        # Roof: slates in rows on both sides.
        E, R = Vector((0, 67, 82)), Vector((0, 0, 141))       # eave and ridge
        slope = (R - E)
        L = slope.length
        ang = math.degrees(math.atan2(slope.z, -slope.y))
        rows = 9
        for s in (1, -1):
            h.k.box((124, L, 2), M=T(-1, s * 33.4, 110) @ RX(-s * ang), c=0.3, mat="Slate", sh=0.42)
            for j in range(rows):
                x = -64 + (7 if j % 2 else 0)
                while x < 60:
                    w = rng.uniform(11.5, 16)
                    t = (j + 0.45) / rows
                    p = E.lerp(R, t)
                    if x + w < 66 and rng.random() > 0.02:
                        roof_slate(h, T(x + w / 2, s * p.y, p.z + 2.6) @ RX(-s * (ang - 5 + rng.uniform(-2, 2))) @ RZ(rng.uniform(-3, 3)), w + 0.4, 17.5, rng.uniform(1, 99), t=1.8)
                    x += w
            for x, o in ((60.5, 1), (-62.5, -1)):             # barge boards with a wavy edge
                U, W = grid(90, 8, False)
                yy, zz = mix(E.y, 0, U) * s, mix(E.z, R.z, U) - 1
                d = 5.5 + 1.8 * np.abs(np.sin(U * PI * 7))
                skin(h, np.stack([x + 0 * U, yy, zz - d * W + 1.5], -1), 1.8, False, "Kelp")
        for i in range(8):                                    # ridge
            U, W = grid(18, 18, False)
            a = mix(-1.15, 1.15, U)
            r = 6.8 + 0.9 * (W > 0.86)
            skin(h, np.stack([-63 + 16.1 * (i + W * 1.05), r * np.sin(a), 137.5 + r * np.cos(a) + rng.uniform(-0.4, 0.4)], -1), 1.3, False, "Steel", cover=0.4, shade=0.72)
        # Chimney, askew, with a pot and a cowl.
        C = T(-34, -24, 118) @ RX(5) @ RY(-4)
        for j in range(5):
            for i, (x, y) in enumerate(((-5, -5), (5, -5), (5, 5), (-5, 5))):
                h.stone((x - 4.9, y - 4.9, 6.2 * j), (x + 4.9, y + 4.9, 6.2 * j + 5.8), 2.0, 1.0, 0.5, 0.8, 0.8, 0.5, skip=(), seed=200 + 7 * j + i, mat="Rust" if (i + j) % 3 else "Slate", M=C @ RZ(6 * (j % 2)))
        h.stone((-12, -12, 31), (12, 12, 35), 2.0, 1.2, 0.5, 1, 1, 0.6, skip=(), seed=240, mat="Slate", M=C)
        h.k.lathe([(5.8, 34), (6.2, 36), (4.8, 38), (4.6, 46), (5.6, 47), (5.6, 49), (4.2, 49), (3.8, 40), (0, 40)], 40, M=C, mat="Shell")
        # Lantern beside the door, window at the side, letter box.
        strand(h, [(54, 45, 74), (61, 45, 78), (65, 45, 74)], 0.9, "Steel", 10, 16)
        h.k.lathe([(1, 0), (4.6, -2.4), (4.8, -3.4), (3.8, -3.6)], 28, (65, 45, 74), mat="Steel")
        h.k.lathe([(3.4, -3.6), (3.8, -7), (2.4, -11), (0, -12)], 28, (65, 45, 74), mat="Amber")
        for s in (1, -1):
            h.k.box((34, 2.4, 40), (-4, s * 56, 52), c=0.8, mat="Linen")
            for i in (-1, 1):
                h.k.box((14.4, 2.2, 34), (-4 + 7.8 * i, s * 57.4, 52), c=0.7, mat="Kelp")
                for j in range(9):
                    h.k.box((11.6, 1.5, 2.2), M=T(-4 + 7.8 * i, s * 58.7, 38.5 + 3.4 * j) @ RX(-s * 34), c=0.3, mat="Kelp", sh=0.92)
            h.k.box((0.9, 2.6, 33), (-4, s * 57.2, 52), c=0, mat="Amber", sh=0.7)
            h.k.box((40, 6, 3), (-4, s * 58, 30.5), c=0.9, mat="Linen")
        h.k.box((1.4, 9, 6), (54.4, -45, 62), c=0.4, mat="Brass")
        h.k.box((1.0, 7, 1.2), (55.3, -45, 63.5), c=0.2, mat="Ink")
    elif v == "B":
        h.bend = crooked(0.03, 1.0, 0.10, 150)

        def box(r, z0, z1, at, mat, stripes, tilt=(0, 0), lid=None, gaps=(), lidh=9.0, rim=2.2, seed=1, smat="Kelp"):
            M = T(at[0], at[1], z0) @ RX(tilt[0]) @ RY(tilt[1])
            H = z1 - z0
            spans = [(0.0, TAU, True)] if not gaps else [(gaps[0], PI - gaps[1], False), (PI + gaps[1], TAU - gaps[0], False)]
            for a0, a1, wrap in spans:
                U, W = grid(260 if wrap else 130, 34, wrap)
                a = mix(a0, a1, U)
                P = np.stack([np.cos(a), np.sin(a), 0 * a], -1)
                sag = 0.8 * fbm(P * 40, 26, seed, 3) - 0.9 * np.sin(W * PI) * np.abs(np.sin(a * 2 + seed)) ** 4
                band = (np.floor(a / TAU * stripes * 2) % 2 == 0) if stripes else np.zeros_like(a, bool)
                pts = P * (r + sag + 0.12 * band)[..., None]
                pts[..., 2] = W * H
                slots = np.where(band, h.slot(smat), h.slot(mat))
                h_add_skin(h, pts, 1.4, wrap, slots, M, cover=0.18 * (1 - W), part=0.2 + 0.1 * seed)
            lm = lid or mat
            h.k.lathe([(r + 0.4, H - lidh), (r + rim, H - lidh - 0.2), (r + rim + 0.4, H - lidh + 0.8), (r + rim + 0.3, H + 1.2), (r + rim - 0.8, H + 2.4), (r - 3, H + 2.9), (r * 0.6, H + 3.3), (0, H + 3.4)], 128, M=M, mat=lm, cover=0.1)
            h.k.lathe([(r + rim + 0.35, H - lidh + 1.4), (r + rim + 0.9, H - lidh + 1.8), (r + rim + 0.9, H - lidh + 3.4), (r + rim + 0.35, H - lidh + 3.8)], 128, M=M, mat="Cloth" if lm != "Cloth" else "Linen")
            return M
        front, back = math.asin(31 / 64), math.asin(20 / 64)
        box(63, 5, 68, (0, 0), "Paper", 18, gaps=(front, back), lidh=12, seed=1)
        h.k.lathe([(58, 0), (64.6, 0), (65, 0.8), (65, 5.0), (64.2, 5.8), (58, 5.8)], 128, closed=True, mat="Paper", sh=0.9)
        for s in (1, -1):                                     # stiffeners beside the two openings
            for a, m in ((s * front, "Brass"), (PI + s * back, "Brass")):
                h.k.box((2.6, 2.2, 52), M=RZ(math.degrees(a)) @ T(63, 0, 31), c=0.6, mat=m)
        U, W = grid(120, 20, True)                            # dark paper inside
        a = U * TAU
        keep = np.abs(around(a, 0)) > front + 0.04
        Q = np.stack([57 * np.cos(a), 57 * np.sin(a), 6 + 48 * W], -1)
        lo = int(120 * (front + 0.05) / TAU) + 1
        back0 = int(120 * (PI - back - 0.05) / TAU)
        skin(h, Q[lo:back0], 0.6, False, "Slate", shade=0.18, wear=0.0)
        skin(h, Q[120 - back0:120 - lo + 1], 0.6, False, "Slate", shade=0.18, wear=0.0)
        M2 = box(51, 71.5, 103, (-4, 5), "Cloth", 0, (1.5, -2), "Linen", seed=2)
        M3 = box(39, 107, 130, (3, -4), "Linen", 14, (-3, 3), "Paper", lidh=8, seed=3, smat="Cloth")
        box(17, 71.5, 87, (33, -44), "Kelp", 0, (4, 5), "Linen", lidh=5, rim=1.2, seed=4)
        # Lid ajar with tissue under it, a bowler on top.
        U, W = grid(120, 20, True)
        a = U * TAU
        r = 33 + 7.5 * W + 1.6 * np.sin(a * 9 + 2 * np.sin(a * 4)) * W
        h_add_skin(h, np.stack([r * np.cos(a), r * np.sin(a), 24 + 6.0 * W + 1.5 * np.sin(a * 13) * W], -1), 0.5, True, np.full(a.shape, h.slot("Linen")), M3, wear=0.0)
        H = T(-2, -6, 137.0) @ RX(9) @ RY(-7)
        h.k.lathe([(0, -1), (15.8, -1), (16.4, 0.4), (15.4, 9), (12.6, 14.4), (7, 17.4), (0, 18.2)], 72, M=H, mat="Leather", ang=60)
        h.k.lathe([(16.4, 0.2), (17.2, 0.4), (17.2, 4.2), (16.3, 4.5)], 72, M=H, mat="Cloth")
        P = np.stack([(16 + 9 * W) * np.cos(a), (16 + 7.5 * W) * np.sin(a), 0.2 + 3.4 * W ** 3 * (0.35 + np.abs(np.sin(a)))], -1)
        h_add_skin(h, P, 1.0, True, np.full(a.shape, h.slot("Leather")), H)
        # Ribbons that hold the pile, and a bow.
        for ang, m in ((38, "Cloth"), (128, "Linen")):
            c, s = math.cos(math.radians(ang)), math.sin(math.radians(ang))
            for g in (1, -1):
                prof = [(65.2, 5), (65.2, 30), (65.0, 55), (67.4, 58), (67.6, 69), (62, 72.8), (56.5, 73.6), (53.6, 78), (52.8, 92), (55, 95), (54.4, 106)]
                pts = curve([(g * c * r + (-4 * max(0, (z - 72) / 34)), g * s * r + 5 * max(0, (z - 72) / 34), z) for r, z in prof], 70)
                U, W = grid(70, 7, False)
                Q = arr([tuple(p) for p in pts])[:, None] + arr([-s, c, 0])[None, None] * ((W - 0.5) * 7.0)[..., None]
                skin(h, Q, 0.7, False, m, shade=0.95)
        B = Vector((48, 38, 73.5))
        for g in (1, -1):
            strand_pts = curve([(0, 0, 0), (g * 9, g * -3, 5.5), (g * 17, g * -5, 4), (g * 15, g * -4, 0.4), (g * 3, 0, -0.4)], 40)
            U, W = grid(40, 9, False)
            Q = arr([tuple(p) for p in strand_pts])[:, None] + arr([0.55, 0.75, 0.2])[None, None] * ((W - 0.5) * 8.5)[..., None] + arr(B)
            skin(h, Q, 0.7, False, "Cloth")
            Q2 = arr([tuple(p) for p in curve([(0, 0, 0), (g * 6 + 5, 6, -3), (g * 9 + 12, 9, -15), (g * 8 + 11, 8, -27)], 30)])[:, None] + arr([-0.6, 0.6, 0])[None, None] * (np.linspace(-0.5, 0.5, 8)[None, :, None] * 7) + arr(B)
            skin(h, Q2, 0.7, False, "Cloth")
        ball(h, (8, 8, 6), B, "Cloth", 28, 18)
        # A label.
        U, W = grid(20, 14, False)
        a = mix(0.80, 1.08, U)
        skin(h, np.stack([64.4 * np.cos(a), 64.4 * np.sin(a), 26 + 13 * W], -1), 0.5, False, "Linen")
        for i in range(3):
            a = np.linspace(0.84, 1.04 - 0.05 * i, 12)
            h.tube(np.stack([64.9 * np.cos(a), 64.9 * np.sin(a), 0 * a + 35.5 - 3.2 * i], -1), 0.35, 6, "Ink", 0.0, drop=True)
    else:
        h.bend = crooked(0.0, -1.2, -0.05, 150)
        wall = "Wood"
        for s in (1, -1):
            h.k.box((112, 8, 9), (0, s * 53, 4.5), c=1.4, mat="Slate")
            h.k.box((8, 24, 9), (52, s * 44, 4.5), c=1.4, mat="Slate")
            h.k.box((8, 36, 9), (-53, s * 38, 4.5), c=1.4, mat="Slate")
            board_wall(h, -53, 52, 8, 32, 4, wall, 7, 101 + s, s, "y", s * 55, upright=True)
            board_wall(h, 32 if s > 0 else -53, 53 if s > 0 else -32, 8, 96, 4, wall, 7, 111 + s, 1, "x", 53, upright=True)
            board_wall(h, 19 if s > 0 else -54, 54 if s > 0 else -19, 8, 96, 4, wall, 8, 121 + s, -1, "x", -53, upright=True)
            for x in (-53, 53):
                can(h, (x, s * 53.5, 6), (x, s * 53.5, 98), [(4.6, 0), (4.6, 0.05), (3.4, 0.08), (3.6, 0.5), (3.2, 0.9), (4.8, 0.94), (4.8, 1)], 28, mat="Wood")
            # Shop window along the side: hats before the light.
            h.k.box((98, 3, 52), (0, s * 50, 64), c=0, mat="Amber", sh=0.5)
            h.k.box((104, 9, 4), (0, s * 55, 35), c=1.1, mat="Wood")
            h.k.box((104, 7, 5), (0, s * 54.5, 91), c=1.1, mat="Wood")
            for i in range(5):
                h.k.box((2.6, 3.4, 54), (-48 + 24 * i, s * 55.5, 63), c=0.6, mat="Wood")
            h.k.box((100, 2.4, 2), (0, s * 55.5, 76), c=0.5, mat="Wood")
            for i, m in enumerate(("Leather", "Slate", "Cloth", "Kelp")):
                x, r = -36 + 24 * i, (8, 6.6, 8.6, 7)[i]
                h.k.tube(0.8, 14 + 4 * (i % 2), (x, s * 53, 37), 12, mat="Brass")
                h.k.lathe([(r * 1.35, 0), (r * 1.4, 0.8), (r * 0.8, 1.6), (r * 0.8, (7, 13, 6, 9)[i]), (r * 0.6, (8.6, 13.8, 8, 11)[i]), (0, (8.8, 14, 8.2, 11.2)[i])], 32, (x, s * 53, 51 + 4 * (i % 2)), M=None, mat=m)
        h.k.box((6, 40, 26), (-53, 0, 84), c=1, mat="Wood")
        dark_inside(h, -48, 47, 47.5, 92)
        h.stone((46, -36, 0), (66, 36, 5), 1.8, 1.8, 0.7, 1, 0.8, 1, skip=(), seed=131, mat="Slate", cover=0.25)
        for s in (1, -1):
            can(h, (55.5, s * 34.4, 5), (55.5, s * 34.4, 92), [(3.4, 0), (3.4, 0.05), (2.2, 0.08), (2.6, 0.45), (2.0, 0.9), (3.4, 0.94), (3.4, 1)], 28, mat="Brass")
        h.k.box((8, 78, 14), (54, 0, 97), c=1.4, mat="Wood")
        h.k.box((2, 62, 9), (58, 0, 97), c=0.7, mat="Linen")
        for i in range(7):
            h.k.ball((1.4, 2.6 + (i % 2), 3.6), (59.2, -21 + 7 * i, 97), 14, 9, mat="Brass")
        # Cornice, and a zinc roof like a bell with standing seams.
        U, W = grid(300, 80, True)
        a = U * TAU
        c, s = np.cos(a), np.sin(a)
        n = mix(6.0, 2.0, sm(0.05, 0.8, W))
        sq = (np.abs(c) ** n + np.abs(s) ** n) ** (-1 / n)
        r = smooth_table(W, [0, 0.10, 0.3, 0.55, 0.8, 0.93, 1.0], [64, 61, 50, 40, 27, 14, 5])
        z = smooth_table(W, [0, 0.10, 0.3, 0.55, 0.8, 0.93, 1.0], [99, 103, 109, 120, 136, 144, 147])
        seam = 1.5 * bump(np.sin(a * 10), 0.13) * sm(1.0, 0.85, W)
        P = np.stack([(r + seam) * sq * c - 1, (r * 0.98 + seam) * sq * s, z + 0.4 * seam], -1)
        P = P + 0.5 * np.stack([pn(P, 12, 5 + i) for i in range(3)], -1)
        skin(h, P, 1.4, True, "Steel", cover=0.35 * sm(0.5, 0.0, W))
        h.tube(np.concatenate([P[:, 0], P[:2, 0]]), 1.7, 12, "Wood", 0.02, end=False)
        rivets(h, [(Vector(P[i, 4]) + Vector((0, 0, 1)), (c[i, 0] * 0.4, s[i, 0] * 0.4, 1)) for i in range(4, 300, 10)], 1.1, "Brass")
        # A tin hat on a stand as the finial.
        F = T(-1, 0, 146) @ RX(6)
        h.k.lathe([(6.5, -1), (6.8, 0.6), (3.6, 2.2), (2.0, 5), (2.8, 7), (1.6, 8.4), (0, 8.6)], 40, M=F, mat="Brass")
        h.k.lathe([(0, 9), (13.5, 9), (14, 9.8), (8.2, 11), (7.8, 12), (8.4, 24), (7.4, 25.4), (0, 25.8)], 56, M=F, mat="Slate", ang=50)
        h.k.lathe([(8.0, 12), (8.6, 12.2), (8.7, 15), (8.0, 15.2)], 56, M=F, mat="Cloth")
        # Awning.
        U, W = grid(270, 60, False)
        y = mix(-47, 47, U)
        down = np.clip(W * 1.3, 0, 1)
        x = mix(55, 74, down) + 0.9 * np.sin(U * PI * 9) ** 2 * down
        flap = np.clip((W - 0.77) / 0.23, 0, 1)
        z = mix(108, 95, down ** 1.2) - flap * (6.0 + 3.0 * np.abs(np.sin(U * PI * 9))) + 1.3 * np.sin(U * PI * 9) ** 2 * down * (1 - flap) - 2.4 * np.sin(U * PI) * down * (1 - flap)
        slots = np.where(np.floor(U * 0.9999 * 9) % 2 == 0, h.slot("Cloth"), h.slot("Linen"))
        skin(h, np.stack([x, y, z], -1), 0.8, False, None, slots, wear=0.0)
        for s in (1, -1):
            strand(h, [(55, s * 46, 82), (66, s * 46.4, 86), (74, s * 46.6, 95)], 0.8, "Steel", 10, 20)


def h_add_skin(h, P, t, wrap, slots, M, **kw):
    """skin() for a sheet that is turned by a matrix."""
    M = arr(M)
    skin(h, P @ M[:3, :3].T + M[:3, 3], t, wrap, None, slots, **kw)


HOLE = (-22.0, 32.0, 6.4)                                      # y, z, radius of the peep hole in a leaf


def holed(h, y0, y1, z0, z1, t, mat, hole=HOLE, x=0.0, curved=None, stripes=None):
    """Board with a round hole: a ring sheet from the hole to the outline."""
    U, W = grid(160, 26, True)
    a = U * TAU
    cy, cz, r = hole
    c, s = np.cos(a), np.sin(a)
    big = 1e9
    ry = np.where(c > 1e-6, (y1 - cy) / np.maximum(c, 1e-6), np.where(c < -1e-6, (y0 - cy) / np.minimum(c, -1e-6), big))
    rz = np.where(s > 1e-6, (z1 - cz) / np.maximum(s, 1e-6), np.where(s < -1e-6, (z0 - cz) / np.minimum(s, -1e-6), big))
    R = np.minimum(ry, rz)
    rho = mix(r, R, W)
    y, z = cy + rho * c, cz + rho * s
    xx = np.full_like(y, x) if curved is None else curved(y)
    slots = np.full(y.shape, h.slot(mat)) if stripes is None else stripes(y, z)
    P = np.stack([xx, y, z], -1)
    skin(h, P[::1], t, True, None, slots)


def shutter_leaf(h, v):
    if v == "A":
        H, w = 85.0, 30.6
        for y in (-2.4, -w + 2.4):
            h.stone((-1.9, y - 2.4, 0), (1.9, y + 2.4, H), (1.6, 1.6, 2.4), 0.6, 0.25, 0.5, 0.4, 0.5, skip=(), seed=3 + y, mat="Kelp", crack=0.2)
        for z in (3, 21.5, 43, H - 3):
            h.stone((-1.7, -w + 4.6, z - 2.6), (1.7, -4.6, z + 2.6), (1.6, 2.0, 1.6), 0.6, 0.25, 0.4, 0.2, 0.5, skip=(), seed=13 + z, mat="Kelp", crack=0.2)
        holed(h, -w + 4.4, -4.4, 23, 41.5, 1.6, "Kelp")
        for z0, z1 in ((6.5, 18), (46.5, H - 6.5)):
            n = round((z1 - z0) / 3.5)
            for i in range(n):
                h.k.box((4.2, w - 9, 0.9), M=T(0, -w / 2, z0 + (i + 0.5) * (z1 - z0) / n) @ RY(38), c=0.3, mat="Kelp", sh=0.93)
        h.k.torus(HOLE[2] + 0.4, 0.8, seg=48, sides=10, M=T(0.9, HOLE[0], HOLE[1]) @ RY(90), mat="Brass")
        for z in (12, 72):
            h.k.box((1.1, 15, 2.6), (2.2, -7.5, z), c=0.4, mat="Steel")
            can(h, (0.6, 0.4, z - 3), (0.6, 0.4, z + 3), [(1.4, 0), (1.4, 1)], 18, mat="Steel")
        h.k.ball((3, 3, 3), (3.2, -w + 3, 52), 18, 12, mat="Brass")
    elif v == "B":
        H, w, R = 51.5, 31.0, 64.0
        bow = lambda y: np.sqrt(R * R - np.clip(31 + y, 0, 60) ** 2) - 56.0
        band = lambda y, z: np.where(np.floor(np.arcsin(np.clip((31 + y) / R, -1, 1)) / TAU * 36 + 0.5) % 2 == 0, h.slot("Kelp"), h.slot("Paper"))
        holed(h, -w + 0.4, -0.6, 0.6, H - 0.6, 1.5, "Paper", curved=bow, stripes=band)
        edge = [(-w + 0.4, 0.6), (-0.6, 0.6), (-0.6, H - 0.6), (-w + 0.4, H - 0.6)]
        pts = []
        for (a, b), (c, d) in zip(edge, edge[1:] + edge[:1]):
            for t in np.linspace(0, 1, 14, endpoint=False):
                pts.append((float(bow(arr(mix(a, c, t)))), mix(a, c, t), mix(b, d, t)))
        h.tube(arr(pts + pts[:2]), 0.8, 10, "Cloth", 0.0, end=False)
        x = float(bow(arr(HOLE[0])))
        h.k.torus(HOLE[2] + 0.3, 0.7, seg=48, sides=10, M=T(x + 0.6, HOLE[0], HOLE[1]) @ RZ(8) @ RY(90), mat="Brass")
        for z in (10, 42):
            h.k.box((1.2, 5, 4), (0.8, -2.4, z), c=0.4, mat="Cloth")
        strand(h, [(6.6, -w + 2, 24), (9.5, -w + 1.6, 20), (8.6, -w + 2.4, 13)], [0.9, 0.7, 0.9], "Linen", 10, 18)
    else:
        H, w = 85.0, 30.6
        h.k.box((2.6, 4.6, H), (0, -2.3, H / 2), c=0.6, mat="Wood")
        h.k.box((2.6, 4.6, H), (0, -w + 2.3, H / 2), c=0.6, mat="Wood")
        for z in (3, 21.5, 43, H - 3):
            h.k.box((2.4, w - 8, 5.6), (0, -w / 2, z), c=0.6, mat="Wood")
        holed(h, -w + 4.4, -4.4, 23, 41.5, 1.4, "Wood")
        h.k.torus(HOLE[2] + 0.4, 1.1, seg=48, sides=10, M=T(0.8, HOLE[0], HOLE[1]) @ RY(90), mat="Brass")
        h.k.box((1.4, w - 11, 11), (0.2, -w / 2, 12.2), c=0.5, mat="Wood", sh=0.9)
        h.k.box((1.2, w - 9, 34), (-0.4, -w / 2, 63), c=0, mat="Amber", sh=0.45)
        for y in (-w / 2,):
            h.k.box((2.2, 1.6, 34), (0.2, y, 63), c=0.4, mat="Wood")
        for z in (57, 69):
            h.k.box((2.2, w - 9, 1.6), (0.2, -w / 2, z), c=0.4, mat="Wood")
        strand(h, [(1.4, -w + 2.6, 44), (4.6, -w + 2.6, 46), (4.6, -w + 2.6, 56), (1.4, -w + 2.6, 58)], 0.8, "Brass", 12, 26)


def shutter_backdoor(h, v):
    H, w = (60.0, 37.0) if v != "B" else (47.0, 37.0)
    mat = {"A": "Kelp", "B": "Paper", "C": "Wood"}[v]
    if v == "B":
        U, W = grid(60, 30, False)
        y = mix(-w, -0.4, U)
        skin(h, np.stack([-(np.sqrt(64.0 ** 2 - (19 + y) ** 2) - 61.1), y, mix(0, H, W)], -1), 1.3, False, None, np.where(np.floor(U * 6) % 2 == 0, h.slot("Kelp"), h.slot("Paper")))
        h.k.box((1.0, w - 3, 3), (-3.2, -w / 2, H * 0.5), c=0.4, mat="Cloth")
    else:
        for i in range(5):
            y0 = -w + i * w / 5
            h.stone((-1.4, y0 + 0.15, 0), (1.4, y0 + w / 5 - 0.15, H + (i % 2) * 0.5), (1.4, 1.8, 2.6), 0.6, 0.35, 0.8, 0.5, 0.5, skip=(), seed=7 * i + ord(v), mat=mat, crack=0.3)
        for z in (9, H - 9):
            h.k.box((1.6, w - 3, 5), (-2.0, -w / 2, z), c=0.5, mat="Wood")
            h.k.box((1.0, 16, 2.4), (-3.0, -8, z), c=0.4, mat="Steel")
        L = math.hypot(w - 6, H - 24)
        h.k.box((1.5, L, 4.4), M=T(-2.0, -w / 2, H / 2) @ RX(-math.degrees(math.atan2(H - 24, w - 6))), c=0.5, mat="Wood")
    h.k.torus(2.6, 0.55, seg=30, sides=8, M=T(-3.4, -w + 5, H * 0.45) @ RY(90), mat="Brass")


def fur_flow(back=1.0, down=0.7):
    return lambda p, n: np.stack([np.full(len(p), -back), 0.25 * np.sign(p[:, 1]) * np.ones(len(p)), np.full(len(p), -down)], -1)


def shutter_body(h, v):
    def make(k):
        k.ball((100, 94, 58), (-4, 0, -4), 40, 24)
        k.ball((56, 82, 54), (26, 0, -5), 36, 22)
        k.ball((48, 80, 50), (-34, 0, -6), 36, 22)
        k.ball((34, 50, 44), (38, 0, -4), 30, 18)
        k.ball((22, 34, 26), (-50, 0, -4), 26, 16)
    V, N = fuse(h, make, 1.4, 5, lambda V, N: 1.1 * fbm(V * arr([0.45, 1, 0.8]), 9, 3, 3), "Fur", shade=0.85)
    out = lambda V, N: (V[:, 0] > 24) | (V[:, 0] < -40) | (V[:, 2] < -12)

    def inside(V):                                            # nothing may stick through the walls of any of the three houses
        d = V[:, :2] - arr([-6.0, 0])
        r = np.linalg.norm(d, axis=1)
        d = d * np.where(r > 48, (48 + 6 * np.tanh((r - 48) / 6)) / np.maximum(r, 1e-6), 1)[:, None]
        d[:, 1] = np.where(np.abs(d[:, 1]) > 42, np.sign(d[:, 1]) * (42 + 4 * np.tanh((np.abs(d[:, 1]) - 42) / 4)), d[:, 1])
        return np.concatenate([d + arr([-6.0, 0]), V[:, 2:]], 1)
    h.bend = inside
    tufts(h, V, N, 260, fur_flow(0.6, 1.0), (13, 20), 3.6, 0.35, keep=out, seed=4, drop=False)
    tufts(h, V, N, 2600, fur_flow(0.6, 1.0), (7, 14), 1.9, 0.45, keep=out, seed=5)


HEAD_FUR = {"A": "Fur", "B": "Fur", "C": "Fur"}


def shutter_head(h, v):
    def make(k):
        k.ball((40, 46, 36), (10, 0, 3), 36, 22)
        k.ball((38, 44, 23), (29, 0, -1), 36, 22)              # broad flat muzzle
        k.ball((24, 36, 18), (41, 0, 0), 32, 20)
        k.ball((26, 40, 40), (-6, 0, 0), 32, 20)
        for s in (1, -1):
            k.ball((24, 18, 26), (10, s * 19, -4), 28, 18)     # cheeks
            k.ball((14, 14, 11), (22, s * 12.5, 15.0), 24, 16)   # brows
            k.ball((18, 16, 15), (43, s * 10, -3), 24, 16)     # lips

    def shape(V, N):
        d = 0.7 * fbm(V * arr([0.5, 1, 1]), 7, 5, 3)
        for s in (1, -1):                                     # sockets
            r = np.linalg.norm((V - arr([31.5, s * 12.5, 10.5])) / arr([6.5, 6.5, 5]), axis=1)
            d = d - 3.2 * bump(r, 0.85)
        d = d - 1.6 * bump(V[:, 1], 1.4) * sm(38, 46, V[:, 0]) * sm(6, 0, V[:, 2])           # groove under the nose
        for i in range(3):                                    # folds over the muzzle
            d = d + 0.8 * bump(V[:, 0] - 33 - 4.0 * i + 0.012 * V[:, 1] ** 2, 1.1) * sm(4, 9, V[:, 2])
        return d
    V, N = fuse(h, make, 0.9, 4, shape, "Fur", shade=1.0)
    # Nose, lids, whiskers.
    fuse(h, lambda k: (k.ball((11, 21, 9), (51.5, 0, 6.5), 28, 18), k.ball((9, 8, 7), (52, 6.5, 5), 20, 14), k.ball((9, 8, 7), (52, -6.5, 5), 20, 14)), 0.45, 3,
         lambda V, N: -1.9 * (bump(np.linalg.norm(V - arr([56, 6, 5]), axis=1), 2.4) + bump(np.linalg.norm(V - arr([56, -6, 5]), axis=1), 2.4)) + 0.2 * fbm(V, 1.6, 2, 2), "Leather", shade=0.7)
    for s in (1, -1):
        U, W = grid(30, 14, False)                            # sleepy upper lid
        a, b = mix(-1.5, 1.5, U), mix(0.15, 1.5, W)           # drawn back, so that the eye is seen from high up too
        D = np.stack([np.cos(a) * np.cos(b), np.sin(a) * np.cos(b), np.sin(b)], -1) @ arr(RY(-52).to_3x3()).T
        skin(h, D * 6.4 + arr([31.5, s * 12.5, 11.5]), 1.0, False, "Leather", shade=0.8)
    face = lambda V, N: (V[:, 0] < 22) & (V[:, 2] > -18)
    tufts(h, V, N, 130, fur_flow(1.0, 0.35), (11, 18), 3.2, 0.5, keep=face, seed=8, drop=False)
    tufts(h, V, N, 2100, fur_flow(1.0, 0.35), (6, 11), 1.5, 0.45, keep=face, seed=9)
    tufts(h, V, N, 900, fur_flow(1.0, 0.2), (3, 5), 0.9, 0.35, keep=lambda V, N: (V[:, 0] >= 20) & (V[:, 0] < 44) & (V[:, 2] > 3), seed=10)
    rng = random.Random(ord(v))

    def lock(pts, r, mat, **kw):
        pts = [tuple(q + rng.uniform(-0.55, 0.55) * min(i, 2) for q in p) for i, p in enumerate(pts)]   # no two hairs alike, or it looks like a comb
        strand(h, pts, [q * rng.uniform(0.85, 1.25) for q in r], mat, 9, 16, rough=0.05, ribs=2, **kw)
    if v == "A":                                              # a porter's moustache, and small round ears
        for s in (1, -1):
            for i in range(26):
                t = i / 25
                x0, y0 = 51 - 15 * t, s * (2.5 + 17 * t)
                L = 17 + 9 * math.sin(t * 2.6) + rng.uniform(-2, 2)
                lock([(x0, y0, -1.5), (x0 + 6 - 3 * t, y0 + s * L * 0.42, -4 + rng.uniform(-1, 1)), (x0 + 3 - 6 * t, y0 + s * L * 0.82, -13 - 3 * t), (x0 + 1 - 9 * t, y0 + s * L * 1.12, -10 + 3 * t)], [1.7, 2.0, 1.2, 0.25], "Linen")
            fuse(h, lambda k: k.ball((7, 14, 15), (3, s * 21, 18), 24, 16), 0.6, 2, lambda V, N: -2.6 * bump(np.linalg.norm(V - arr([7, s * 21, 18]), axis=1), 4.2), "Fur")
    elif v == "B":                                            # long lop ears like loose ribbons, two short tusks
        for s in (1, -1):
            pts = arr([tuple(p) for p in curve([(0, s * 17, 18), (-3, s * 29, 20), (0, s * 37, 8), (5, s * 38, -9), (8, s * 34, -21)], 60)])
            w = np.interp(np.linspace(0, 1, 60), [0, 0.25, 0.6, 0.9, 1], [4.5, 8, 9.5, 7, 1.5])
            U, W = grid(60, 16, False)
            side = arr([1.0, 0, 0.15])
            cup = (2 * W - 1) ** 2 * w[:, None] * 0.35
            P = pts[:, None] + side * ((2 * W - 1) * w[:, None])[..., None] + arr([0, s * 1.0, 0]) * cup[..., None]
            skin(h, P, 2.0, False, None, np.full(U.shape, h.slot("Fur")), shade=0.95)
            skin(h, P[4:-4, 3:-3] + arr([0, s * 1.6, 0.3]), 0.5, False, "Skin", shade=0.7)
            mid = P.reshape(-1, 3)
            tufts(h, mid, np.tile(arr([[0, s * 1.0, 0.2]]), (len(mid), 1)), 330, lambda p, n: np.tile([[0.1, 0, -1.0]], (len(p), 1)), (4, 8), 1.2, 0.3, seed=20)
            strand(h, [(44, s * 13, -7), (49, s * 17, -4), (51, s * 18.5, 4), (49, s * 18, 10)], [2.6, 2.4, 1.7, 0.5], "Bone", 14, 26)
            for i in range(9):
                t = i / 8
                lock([(46 - 10 * t, s * (6 + 12 * t), -3), (49 - 12 * t, s * (13 + 17 * t), -6), (46 - 14 * t, s * (19 + 20 * t), -14)], [1.0, 0.8, 0.15], "Bone", drop=i % 2 == 0)
    else:                                                     # pegs of horn, great brows, side whiskers
        for s in (1, -1):
            strand(h, [(8, s * 13, 17), (8, s * 19, 27), (12, s * 23, 34), (19, s * 23, 38)], [5.0, 4.2, 3.2, 2.0], "Bone", 20, 40, ribs=5, rough=0.06)
            ball(h, (6.4, 6.4, 6.4), (20, s * 23, 38.6), "Brass", 24, 16)
            for i in range(4):
                p = curve([(8, s * 13, 17), (8, s * 19, 27), (12, s * 23, 34), (19, s * 23, 38)], 20)[6 + 3 * i]
                h.k.torus(4.2 - 0.35 * i, 0.5, seg=28, sides=7, M=aim(((i - 1) * 0.25 + 0.1, s * 0.5, 1), p), mat="Bone")
            for i in range(15):                               # brows
                t = i / 14
                lock([(29 - 2 * t, s * (4 + 15 * t), 16), (35 - 3 * t, s * (6 + 17 * t), 20 + 2 * rng.random()), (39 - 5 * t, s * (9 + 21 * t), 14 - 3 * t)], [1.5, 1.6, 0.2], "Linen")
            for i in range(20):                               # whiskers down the cheeks
                t = i / 19
                a = (24 - 22 * t, s * (22 + 3 * math.sin(t * 3)), 4 - 10 * abs(t - 0.4))
                lock([a, (a[0] - 1, a[1] + s * 9, a[2] - 4), (a[0] - 4, a[1] + s * 11, a[2] - 17 - 4 * math.sin(t * 3))], [2.0, 2.2, 0.25], "Linen")


def shutter_eyes(h, v):
    for s in (1, -1):
        ball(h, (11, 11, 11), (32, s * 12.5, 11.8), "Amber", 32, 20)


def shutter_peep(h, v):
    for s in (1, -1):                                         # half-closed: the lid is the straight upper edge
        pts = [(5.6 * math.cos(a), 5.6 * math.sin(a) if math.sin(a) < 0.35 else 2.0) for a in np.linspace(0, TAU, 56, endpoint=False)]
        h.k.plate(pts, 1.6, M=T(-0.6, s * 9, 0) @ RZ(0) @ RY(90) @ RZ(90), c=0.5, mat="Amber")


def shutter_jaw(h, v):
    def make(k):
        k.ball((34, 36, 13), (17, 0, -5), 32, 18)
        k.ball((22, 32, 13), (29, 0, -4.5), 30, 18)
        k.ball((16, 40, 14), (3, 0, -4), 28, 16)
    V, N = fuse(h, make, 0.8, 4, lambda V, N: 0.6 * fbm(V, 6, 4, 3) - 3.6 * sm(-2.5, 0.5, V[:, 2]) * bump(np.hypot((V[:, 0] - 20) / 15, V[:, 1] / 14), 0.95), None,
                slot_of=lambda V: np.where((V[:, 2] > -3.2) & (np.hypot((V[:, 0] - 20) / 17, V[:, 1] / 15) < 1), h.slot("Skin"), h.slot("Fur")), shade=0.85)
    tufts(h, V, N, 500, lambda p, n: np.tile([[0.4, 0, -1.0]], (len(p), 1)), (5, 10), 1.6, 0.4, keep=lambda V, N: V[:, 2] < -5, seed=3)
    tufts(h, V, N, 40, lambda p, n: np.tile([[0.4, 0, -1.0]], (len(p), 1)), (10, 14), 2.6, 0.4, keep=lambda V, N: V[:, 2] < -6, seed=4, drop=False)
    for i in range(11):                                       # blunt teeth along the front
        a = mix(-1.25, 1.25, i / 10)
        p = (21 + 15.5 * math.cos(a), 14.6 * math.sin(a), 0.2)
        h.k.lathe([(1.9, -2), (2.0, 1.6), (1.4, 3.4), (0, 4.0)], 16, p, mat="Bone")
    U, W = grid(24, 40, False)                                # tongue: a door mat
    y = (U - 0.5) * 18 * (1 - 0.25 * W ** 3)
    skin(h, np.stack([4 + 27 * W, y, 1.0 + 1.8 * np.sin(W * PI) - 0.02 * y * y], -1), 2.2, False, "Skin", shade=0.9)


def paw(k, x, z, r=1.0):
    k.ball((27 * r, 24 * r, 14 * r), (x + 3, 0, z + 6.5 * r), 28, 16)
    for i in (-1, 0, 1):
        k.ball((13 * r, 9.5 * r, 10 * r), (x + 14 * r, i * 7.6 * r, z + 4.8 * r), 20, 14)


def shutter_limb(h, make, seed, claws=None, long=(6, 11)):
    V, N = fuse(h, make, 0.9, 4, lambda V, N: 0.8 * fbm(V * arr([1, 1, 0.5]), 6, seed, 3), "Fur", shade=0.88)
    low = min(p[2] for p in V)
    keep = (lambda V, N: V[:, 2] > low + 7) if claws else None
    tufts(h, V, N, 60, fur_flow(0.35, 1.0), (10, 15), 2.6, 0.35, keep=keep, seed=seed, drop=False)
    tufts(h, V, N, 900, fur_flow(0.35, 1.0), long, 1.5, 0.4, keep=keep, seed=seed + 1)
    for p in claws or ():
        strand(h, [p, (p[0] + 4, p[1], p[2] + 0.4), (p[0] + 7.5, p[1], p[2] - 2.6)], [2.1, 1.8, 0.4], "Bone", 12, 16)


def shutter_arm(h, v):
    shutter_limb(h, lambda k: (k.ball((29, 25, 30), (0, 0, -3), 28, 18), k.sweep([(0, 0, 0), (0, 0, -27)], [12, 10.5, 8.5], 20), k.ball((18, 17, 18), (0, 0, -26), 24, 16)), 31)


def shutter_fore(h, v):
    # The sole is turned by hand so that it lies flat with the rest turns of the joints (10 degrees in all).
    M = RY(10)
    k0 = lambda k: (k.ball((18, 17, 18), (0, 0, 0), 24, 16), k.sweep([(0, 0, 0), (1, 0, -17)], [8.4, 8.0, 9.5], 20), foot(k, M, 23.1))
    shutter_limb(h, k0, 41, [tuple(M @ Vector((20 - 4, i * 7.6, -23.1 + 4.2))) for i in (-1, 0, 1)], (4, 8))


def foot(k, M, L):
    mark = k.mark()
    paw(k, 0, -L)
    k.warp(mark, lambda p: M @ Vector(p))


def shutter_thigh(h, v):
    shutter_limb(h, lambda k: (k.ball((38, 27, 36), (-2, 0, -5), 28, 18), k.sweep([(0, 0, -4), (0, 0, -29)], [14, 11, 8.5], 20), k.ball((18, 17, 18), (0, 0, -28), 24, 16)), 51)


def shutter_shank(h, v):
    M = RY(-14)
    k0 = lambda k: (k.ball((18, 17, 18), (0, 0, 0), 24, 16), k.sweep([(0, 0, 0), (-1, 0, -19)], [8.4, 7.6, 9.0], 20), foot(k, M, 25.5))
    shutter_limb(h, k0, 61, [tuple(M @ Vector((20 - 4, i * 7.6, -25.5 + 4.2))) for i in (-1, 0, 1)], (4, 8))


def shutter_tail(h, v):
    n = 90
    t = np.linspace(0, 1, n)
    mid = np.stack([-34 * t, 1.5 * np.sin(t * 5), -5 * np.sin(t * 2.2)], -1)
    for i in range(3):                                        # twisted cord
        a = t * 26 + TAU * i / 3
        h.tube(mid + 1.35 * np.stack([0 * a, np.cos(a), np.sin(a)], -1), 1.55, 10, "Cloth" if i else "Linen", 0.04)
    e = Vector(mid[-1])
    h.k.lathe([(1.6, -1), (3.4, 0), (4.0, 2), (3.4, 4), (2.4, 4.6), (2.8, 5.4), (3.6, 6), (3.2, 7), (0, 7)], 36, M=aim((-1, 0, -0.25), e), mat="Brass")
    rng = random.Random(4)
    for i in range(34):
        a, r = i * 2.4, 2.9 * math.sqrt((i + 0.5) / 34)
        o = Vector((0, math.cos(a) * r, math.sin(a) * r))
        q = e + Vector((-6, 0, -1.5)) + o
        strand(h, [q, q + Vector((-6, 0, -2)) + o * 0.7, q + Vector((-12 + rng.uniform(-1.5, 1.5), 0, -5)) + o * 0.9], [0.8, 0.9, 0.6], "Cloth", 7, 10, drop=i % 3 != 0)
    for i in range(3):
        h.k.torus(3.2, 0.55, seg=30, sides=7, M=aim((-1, 0, -0.28), e + Vector((-7.6 - 0.9 * i, 0, -2 - 0.25 * i))), mat="Linen")


def shutter_slate(h, v):
    if v == "A":
        h.stone((-14, -10, -0.9), (14, 10, 0.9), (0.6, 0.6, 0.6), 0.6, 0.7, 2.0, 1.6, 1.4, skip=(), seed=8, mat="Slate", crack=0.6, cover=0.2)
    elif v == "B":
        h.k.lathe([(0, -2.6), (13.2, -2.6), (13.4, -2.9), (14.2, -2.9), (14.4, -2.2), (14.4, 2.2), (13.6, 3.0), (8, 3.4), (0, 3.5)], 80, mat="Paper")
        h.k.lathe([(14.3, -1.2), (14.9, -1.0), (14.9, 0.8), (14.3, 1.0)], 80, mat="Cloth")
        for a in (20, 110):
            h.k.box((27.6, 3.6, 0.6), M=RZ(a) @ T(0, 0, 3.6), c=0.2, mat="Cloth")
        h.k.ball((5, 5, 2.4), (0, 0, 4.4), 20, 12, mat="Brass")
    else:
        U, W = grid(60, 40, False)
        x, y = (W - 0.5) * 28, (U - 0.5) * 20
        z = 1.2 * np.cos(U * PI * 2) + 1.8 * (W > 0.93) * (W - 0.93) / 0.07 + 0.5 * pn(np.stack([x, y, 0 * x], -1), 8, 3)
        cut = np.where(W > 0.7, np.abs(U - 0.5) * 6 * (W - 0.7), 0)
        skin(h, np.stack([x - cut, y, z], -1), 1.0, False, "Steel", cover=0.3)
        rivets(h, [((-11, s * 7, 1.2), (0, 0, 1)) for s in (-1, 0, 1)], 1.0, "Brass")


# ---------------------------------------------------------------- Wax Dancers

WAX = {"A": "Shell", "B": "Shell", "C": "Bone"}


def runs(V, N=None, amount=0.35, seed=1.0, scale=2.6):
    """Wax that ran down: ridges along Z, fatter towards the lower end."""
    s = pn(V * arr([1, 1, 0.13]), scale, seed)
    return amount * (np.maximum(s, -0.2) * 1.8 + 0.5 * pn(V * arr([1, 1, 0.3]), scale * 0.45, seed + 2))


def drips(h, spots, mat, r=(0.7, 1.3), long=(3, 9), seed=1, drop=False):
    """Hanging drops: (point, outward)."""
    rng = random.Random(seed)
    for p, o in spots:
        L, R = rng.uniform(*long), rng.uniform(*r)
        p, o = Vector(p), Vector(o).normalized()
        h.tube(arr([tuple(q) for q in curve([p - o * R * 0.6 + Vector((0, 0, R)), p + o * R * 0.35, p + o * R * 0.3 - Vector((0, 0, L * 0.6)), p + o * R * 0.3 - Vector((0, 0, L))], 16)]), [R * 1.1, R * 0.8, R * 0.62, R * 1.05, R * 1.15], 10, mat, 0.03, drop=drop)


def drip_cap(h, at, r, high, mat, count, seed, long, thick=1.3, nu=230):
    """Wax poured over something round: a smooth dome whose rim runs down in drops. r: half widths along X and Y."""
    U, W = grid(nu, 40, True)
    a = U * TAU
    b = np.clip(W * 1.35, 0, 1) * PI / 2
    low = np.clip((W - 0.70) / 0.30, 0, 1)
    k = np.sin(b) + 0.02
    hem = drip_hem(U, count, seed, long[0], long[1], 0.42)
    P = np.stack([at[0] + (r[0] * k + 0.5 * low) * np.cos(a), at[1] + (r[1] * k + 0.5 * low) * np.sin(a), at[2] + high * np.cos(b) - hem * low ** 1.3], -1)
    skin(h, P, thick * (1 + 0.6 * low * sm(1, 4, hem)), True, mat)


def drip_hem(u, count, seed, low=1.0, high=7.0, wide=0.35):
    """Length of the drops along a hem that closes, for u in 0..1: thin runs of unequal length with a shallow bow between them."""
    rng = random.Random(seed)
    out = np.zeros_like(u)
    for i in range(count):
        c = (i + rng.uniform(-0.32, 0.32)) / count
        d = np.abs((u - c + 0.5) % 1 - 0.5) * count
        L = low + (high - low) * rng.random() ** 1.5
        w = wide * rng.uniform(0.42, 0.85)
        out = np.maximum(out, 0.86 * L * np.exp(-(d / w) ** 4) + 0.14 * L * np.exp(-(d / (w * 2.4)) ** 2))
    return out


def face(k, she):
    k.ball((19.5, 16.0, 20), (-0.5, 0, 17), 36, 24)
    k.ball((15, 13.0, 16), (2.2, 0, 10), 32, 20)
    k.ball((6.5, 6.5, 6) if she else (7.5, 8, 6.4), (6.0, 0, 4.6), 24, 16)     # chin
    k.sweep([(-0.4, 0, -4), (-0.2, 0, 3), (0, 0, 8)], [4.4, 4.0, 5.0] if she else [5.2, 4.9, 5.6], 24)
    k.sweep(curve([(8.7, 0, 17.6), (10.2, 0, 13.6), (11.3, 0, 11.4), (9.4, 0, 10.2)], 12), [0.8, 1.05, 1.5, 0.9], 14)       # nose
    for s in (1, -1):
        k.ball((5, 5.6, 4.4), (6.6, s * 4.6, 10.8), 20, 14)    # cheekbones
        k.ball((9, 7.5, 9), (3.6, s * 3.6, 8.6), 20, 14)
        k.ball((4.6, 5.4, 3.4), (7.3, s * 3.7, 14.8), 20, 14)  # closed lids
        k.ball((3.6, 2.2, 5.4), (-0.6, s * 8.2, 13), 16, 12)   # ears
    k.ball((3.2, 4.4, 1.5), (9.0, 0, 7.6), 20, 12)
    k.ball((3.0, 3.6, 1.5), (8.8, 0, 6.3), 20, 12)


def face_relief(V, N):
    d = np.zeros(len(V))
    for s in (1, -1):
        y = s * V[:, 1]
        d -= 0.65 * bump(V[:, 2] - 13.7 + 0.08 * (y - 3.6) ** 2, 0.34) * sm(1.2, 2.0, y) * sm(6.6, 5.6, y) * (V[:, 0] > 5)                      # line of the lashes
        d += 0.55 * bump(V[:, 2] - 17.7 + 0.06 * (y - 3.4) ** 2, 0.55) * sm(0.9, 1.8, y) * sm(7.2, 5.8, y) * (V[:, 0] > 5)                      # brow
    d -= 0.55 * bump(V[:, 2] - 6.95, 0.28) * sm(2.7, 1.9, np.abs(V[:, 1])) * (V[:, 0] > 7)
    return d + 0.10 * fbm(V, 3.0, 4, 2)


def wax_head(h, v, she):
    h.reach = 7.0
    wax = WAX[v]
    melt = 0.5 if v == "C" else 0.16
    fuse(h, lambda k: face(k, she), 0.42, 3, lambda V, N: face_relief(V, N) + runs(V, N, melt, 3 + ord(v)) * sm(12, -2, V[:, 0]) * (V[:, 2] > 2) + (runs(V, N, 0.35, 9) * sm(2, 8, np.abs(V[:, 1])) if v == "C" else 0), wax)
    rng = random.Random(ord(v) + 50 * she)

    def coil(pts, r, mat=wax, n=44, seg=14, **kw):
        strand(h, pts, r, mat, seg, n, rough=0.06, ribs=4, **kw)

    def candle(at, r, H, seed=1, mat=wax):
        U, W = grid(72, 40, True)
        a = U * TAU
        run = drip_hem(U, 9, seed, 0.3, 0.95, 0.42)
        rr = r * (1 + 0.10 * np.cos(a * 5 + seed) * W) + 0.9 * sm(0.0, 0.10, W - (1 - run)) * sm(1.0, 0.94, W)
        P = np.stack([at[0] + rr * np.cos(a), at[1] + rr * np.sin(a), at[2] + H * W + 0.6 * np.cos(a * 3 + seed) * W], -1)
        skin(h, P, 1.0, True, mat)
        h.k.tube(r * 0.94, 0.8, (at[0], at[1], at[2] + H - 1.8), 32, mat=mat, sh=0.9)
        strand(h, [(at[0], at[1], at[2] + H - 1.5), (at[0] + 0.3, at[1], at[2] + H + 1.2), (at[0] + 0.1, at[1], at[2] + H + 2.6)], 0.42, "Ink", 8, 8)
    def locks(rows, extra=None, seed=7):
        """Hair poured of wax: broad locks that melt together, with a few soft strands drawn along them, not a bundle of ropes."""
        def make(k):
            if extra:
                extra(k)
            for pts, r in rows:
                k.sweep(curve(pts, 26), list(np.interp(np.linspace(0, 1, 26), np.linspace(0, 1, len(r)), r)), 16)
        fuse(h, make, 0.42, 2, lambda V, N: 0.16 * fbm(V, 2.2, seed) + runs(V, N, 0.16, seed, 3.0), wax)

    def ringlet(top, s, long, r0=2.0, turns=2.6, r=1.15):
        """A curl like a corkscrew."""
        t = np.linspace(0, 1, 46)
        g = TAU * turns * t
        w = r0 * (0.35 + 0.65 * np.sin(np.clip(t * 1.25 + 0.12, 0, 1) * PI) ** 0.6)
        pts = np.stack([top[0] + w * np.cos(g), top[1] + s * (0.6 + w * np.sin(g)), top[2] - long * t], -1)
        h.tube(pts, list(np.interp(np.linspace(0, 1, 46), (0, 0.15, 0.8, 1), (r * 0.7, r, r * 0.85, 0.2))), 12, wax, 0.02)

    if not she and v == "A":                                  # a wave of wax that breaks backwards
        rows = []
        for i in range(7):                                    # from the brow up and over; each lock ends in a curl of its own
            c = (i - 3) / 3
            a, up, out = abs(c), rng.uniform(-0.8, 0.8), rng.uniform(-0.5, 0.5)
            rows.append(([(8.4 - 4.0 * a * a, 6.6 * c, 20.2 - 5 * a * a), (8.6 - 5.5 * a, 7.6 * c + out, 27.0 - 4.5 * a * a), (1.5, 7.6 * c + out, 33.0 - 6.5 * a * a + up), (-7.5, 7.6 * c, 31.0 - 5.5 * a * a), (-12.2, 7.4 * c, 23.0 - 4 * a), (-13.6, 6.4 * c, 15.5), (-16.4 - a, 6.0 * c, 12.6 + up), (-17.2, 5.8 * c, 15.4 + up)],
                         [0.9, 2.4, 3.1, 3.0, 2.7, 2.0, 1.4, 0.5]))
        for s in (1, -1):                                     # whiskers down to the jaw
            rows.append(([(3.0, s * 7.8, 19), (4.0, s * 8.9, 13), (4.6, s * 8.2, 7.5), (6.4, s * 7.0, 5.4)], [1.3, 1.7, 1.3, 0.4]))
        rows.append(([(8.0, 1.5, 21), (11.4, 2.4, 22.6), (12.2, 0.4, 19.4), (10.6, -0.4, 18.8)], [1.6, 1.3, 0.9, 0.3]))      # the lock that fell on his brow
        locks(rows, lambda k: (k.ball((21, 17, 18), (-2, 0, 21), 28, 18), k.lathe([(6, 26), (4.6, 33), (3.0, 38.4), (0, 38.6)], 24, (-2, 0, 0))))
        strand(h, [(-2, 0, 38), (-1.8, 0, 41), (-2, 0, 42)], 0.45, "Ink", 8, 8)
        for s in (1, -1):                                     # collar with wings
            U, W = grid(30, 14, False)
            a = s * mix(0.15, 2.9, U)
            skin(h, np.stack([(6.4 + 0.9 * W) * np.cos(a) - 0.3, (6.2 + 0.9 * W) * np.sin(a), -3 + 6.2 * W + 1.6 * bump(U, 0.2) * W], -1), 0.5, False, "Linen", wear=0.0)
    elif not she and v == "B":                                # top hat, its brim run down
        U, W = grid(180, 22, True)
        a = U * TAU
        sagg = 5.2 * sm(0.2, 1.0, W) * (0.35 + 0.65 * np.abs(np.sin(a + 0.35)) ** 2) + drip_hem(U, 13, 3, 0, 4.2, 0.4) * W ** 5
        P = np.stack([-0.5 + (9.6 + 8.6 * W) * np.cos(a), (8.6 + 8.0 * W) * np.sin(a), 22.6 - sagg], -1)
        skin(h, P, 1.0 + 0.7 * sm(0.8, 1.0, W), True, "Leather", shade=0.95)
        U, W = grid(120, 60, True)
        a = U * TAU
        lean = arr([-2.2, 1.4])
        r = 9.4 + 1.2 * sm(0.3, 1.0, W) - 0.7 * bump(W - 0.45, 0.25) + 0.25 * np.sin(a * 3 + W * 5)
        P = np.stack([-0.5 + r * np.cos(a) + lean[0] * W ** 2, r * 0.92 * np.sin(a) + lean[1] * W ** 2, 22 + 23.5 * W + 0.8 * np.cos(a) * W], -1)
        skin(h, P, 0.9, True, "Leather")
        h.k.lathe([(10.4, -0.4), (10.2, 0.6), (4.5, 0.2), (3.4, 1.6), (2.6, 3.6), (0, 3.8)], 48, M=T(-2.5, 1.3, 45.2) @ RY(-3), mat=wax)
        U, W = grid(120, 8, True)
        a = U * TAU
        skin(h, np.stack([-0.5 + 10.0 * np.cos(a), 9.25 * np.sin(a), 23 + 4.4 * W], -1), 0.7, True, "Cloth")
        spots = []
        for i in range(16):
            a = TAU * i / 16 + rng.uniform(-0.1, 0.1)
            spots.append(((-2.5 + 10.8 * math.cos(a), 1.3 + 10.0 * math.sin(a), 45), (math.cos(a), math.sin(a), 0)))
        drips(h, spots, wax, (0.8, 1.3), (4, 14), 6)
        strand(h, [(-1.6, 1.0, 48), (-1.2, 0.4, 50), (-1, 0, 51)], 0.45, "Ink", 8, 8)
        for s in (1, -1):
            coil([(3, s * 7.6, 18), (3.6, s * 9.2, 13), (2.4, s * 8.8, 8), (3.8, s * 8.0, 5)], [1.6, 1.7, 1.2, 0.4])
            U, W = grid(30, 14, False)
            a = s * mix(0.15, 2.9, U)
            skin(h, np.stack([(6.4 + 0.9 * W) * np.cos(a) - 0.3, (6.2 + 0.9 * W) * np.sin(a), -3 + 6.2 * W + 1.6 * bump(U, 0.2) * W], -1), 0.5, False, "Linen", wear=0.0)
    elif not she:                                             # burnt down to a cup; what ran off stands round it like a crown
        U, W = grid(200, 70, True)
        a = U * TAU
        low = drip_hem(U, 15, 5, 5, 21, 0.42) * (1 - 0.72 * bump(around(a, 0), 0.75))
        top = 27.5 + 3.4 * np.sin(a * 4 + 1) + 5.0 * np.abs(np.sin(a * 3.5)) ** 3
        z = mix(top, 21.0 - low, W)
        over = 1 + 0.22 * np.sin(np.clip(W * 1.2, 0, 1) * PI) ** 0.7
        rx = np.where(z > 17, 9.0, 9.4 - 0.035 * np.maximum(17 - z, 0) ** 1.4) * over
        ry = np.where(z > 17, 8.0, 8.2 - 0.028 * np.maximum(17 - z, 0) ** 1.4) * over
        skin(h, np.stack([-0.8 + rx * np.cos(a), ry * np.sin(a), z], -1), 1.6 + 1.2 * sm(0.85, 1, W), True, wax)
        h.k.lathe([(9, 25.5), (5, 26), (2.6, 28), (1.6, 34), (1.0, 35.6), (0, 35.8)], 40, (-0.6, 0, 0), mat=wax, sh=0.9)
        strand(h, [(-0.5, 0, 35), (0.2, 0, 37.4), (0, 0, 39)], 0.45, "Ink", 8, 8)
        for s in (1, -1):
            h.k.torus(5.3, 0.6, seg=36, sides=8, M=T(-0.4, 0, -1.4 + 1.9 * (s > 0)), mat="Brass")
    elif v == "A":                                            # hair piled up, three stubs in it
        rows = []
        for i in range(8):                                    # swept up from the brow and the neck, broad and smooth
            t = (i - 3.5) / 3.5
            a = abs(t)
            rows.append(([(8.0 - 5.5 * a * a, 7.2 * t, 19.6 - 6 * a * a), (7.0 - 5.5 * a, 9.0 * t, 25.5 - 5 * a), (0.0 - 2 * a, 8.6 * t, 30.6 - 4 * a), (-6, 5.0 * t, 33.4 - 2 * a), (-6, 1.6 * t, 35.0)], [0.8, 2.3, 2.7, 2.2, 1.0]))
            rows.append(([(-11.6, 6.0 * t, 11.0), (-14.0, 7.0 * t, 18.0), (-13.6, 6.6 * t, 25.5), (-10, 4.4 * t, 31.0), (-6, 1.6 * t, 34.0)], [0.7, 2.0, 2.4, 2.1, 1.0]))
        g = np.linspace(0, TAU * 2.35, 9)                       # the knot: one thick rope wound upwards
        rows.append(([(-4.6 + (7.2 - 0.42 * x) * math.cos(x), (7.2 - 0.42 * x) * math.sin(x), 31.6 + 0.52 * x) for x in g], [1.4, 2.7, 2.9, 2.8, 2.6, 2.4, 2.1, 1.7, 0.8]))
        locks(rows, lambda k: (k.ball((21.6, 18.8, 19), (-3, 0, 21.5), 28, 18), k.ball((13.0, 13.0, 13), (-5, 0, 32), 28, 18)))
        candle((-4, 0, 33), 2.5, 9.5, 1)
        for s in (1, -1):
            candle((-6, s * 8, 28), 2.0, 7.6, 2 + s)
            ringlet((3.6, s * 8.6, 17.5), s, 17)
            ringlet((0.2, s * 9.2, 16.0), s, 12, 1.6, 2.1, 0.95)
            ball(h, (2.2, 2.2, 2.8), (6.2, s * 7.6, 6.6), "Brass", 16, 12)
        for i in range(9):
            a = mix(0.5, 2.64, i / 8)
            ball(h, (2.2, 2.2, 2.2), (-3.6 + 11.6 * math.sin(a), 10.6 * math.cos(a), 28.6), "Brass", 16, 12, sh=1.0)
    elif v == "B":                                            # wide hat with wax flowers
        fuse(h, lambda k: k.ball((20, 17.5, 18), (-2.4, 0, 20), 28, 18), 0.6, 3, lambda V, N: runs(V, N, 0.4, 5), wax)
        for s in (1, -1):
            coil([(3, s * 8.0, 18), (4.8, s * 9.8, 11), (2.6, s * 9.6, 4), (5.0, s * 9.0, -2), (3.4, s * 8.6, -6)], [1.6, 1.8, 1.4, 1.1, 0.35])
        tilt = T(-1, 0, 25) @ RX(-9) @ RY(-6)
        U, W = grid(220, 30, True)
        a = U * TAU
        wave = 2.0 * np.sin(a * 3 + 0.6) + 1.0 * np.sin(a * 5)
        P = np.stack([(8 + 17.5 * W) * np.cos(a), (8 + 17.5 * W) * np.sin(a), 2.4 * np.sin(W * PI * 0.8) + wave * W ** 2 - 3.5 * W ** 2], -1)
        h_add_skin(h, P, 0.9, True, np.full(a.shape, h.slot("Cloth")), tilt, wear=0.2)
        M = arr(tilt)
        rim = P[:, -1] @ M[:3, :3].T + M[:3, 3]
        h.tube(np.concatenate([rim, rim[:2]]), 0.7, 8, "Linen", 0.0, end=False)
        h.k.lathe([(9.4, 0), (9.2, 5), (8.2, 9), (5, 11), (0, 11.4)], 60, M=tilt, mat="Cloth", ang=60)
        h.k.lathe([(9.5, 0.8), (10.1, 1.0), (10.0, 4.2), (9.3, 4.4)], 60, M=tilt, mat="Linen")
        for i in range(5):                                    # flowers
            a = 0.35 + 0.5 * i
            c = tilt @ Vector((11.6 * math.cos(a), 11.6 * math.sin(a), 4.0))
            for j in range(6):
                b = TAU * j / 6
                h.k.ball((4.0, 2.8, 1.3), M=T(*c) @ RZ(math.degrees(a)) @ RY(35) @ RZ(math.degrees(b)) @ T(2.0, 0, 0.4) @ RY(-28), seg=14, rows=8, mat=wax)
            h.k.ball((2.2, 2.2, 1.8), tuple(c + Vector((0.4 * math.cos(a), 0.4 * math.sin(a), 0.8))), 14, 9, mat="Brass")
        candle((-1, 0, 34.0), 3.0, 4.6, 5)
    else:                                                     # knot of hair, a tall comb of brass
        for i in range(15):
            t = (i - 7) / 7
            a = abs(t)
            coil([(8.2 - 5.5 * a * a, 7.4 * t, 20.5 - 6 * a * a), (3, 8.6 * t, 26 - 4 * a), (-7, 6.0 * t, 25 - a), (-12, 2.0 * t, 22)], [1.0, 1.8, 1.9, 0.9])
        for i in range(9):
            a = TAU * i / 9
            coil([(-13 + 1.5 * math.cos(a), 5.2 * math.cos(a), 22 + 5.2 * math.sin(a)), (-15.5, 4.6 * math.cos(a + 0.9), 22 + 4.6 * math.sin(a + 0.9)), (-17, 1.5 * math.cos(a + 2), 22 + 1.5 * math.sin(a + 2))], [1.4, 2.0, 0.8], n=24)
        fuse(h, lambda k: (k.ball((21.4, 18.8, 18.6), (-3, 0, 20.4), 28, 18), k.lathe([(6.5, 24), (4.4, 29), (3.0, 36.5), (0, 37)], 28, (-3, 0, 0))), 0.55, 3, lambda V, N: runs(V, N, 0.55, 4), wax)
        strand(h, [(-3, 0, 36), (-2.6, 0, 39), (-3, 0, 41)], 0.45, "Ink", 8, 8)
        for i in range(7):
            a = mix(-0.95, 0.95, i / 6)
            p = Vector((-9, 9 * math.sin(a), 25))
            strand(h, [p, p + Vector((-1.5, 4.5 * math.sin(a), 11 * math.cos(a * 0.8)))], [0.55, 0.45], "Brass", 8, 10)
            ball(h, (2.0, 2.0, 2.0), p + Vector((-1.5, 4.5 * math.sin(a), 11 * math.cos(a * 0.8))), "Brass", 14, 10)
        a = np.linspace(-1.05, 1.05, 30)
        h.tube(np.stack([0 * a - 9, 9.6 * np.sin(a), 25.5 + 0 * a], -1), 0.8, 10, "Brass", 0.0)
        for s in (1, -1):
            coil([(4, s * 7.8, 17), (5.5, s * 9.0, 10), (4.0, s * 8.8, 3)], [0.8, 1.1, 0.3])


def torso_shape(k, she):
    if she:
        k.ball((15, 24, 21), (0, 0, 27), 32, 20)
        k.ball((13.5, 18, 20), (0.4, 0, 14), 30, 18)
        k.ball((14, 17, 14), (0, 0, 0), 30, 18)
        for s in (1, -1):
            k.ball((10, 10, 10), (5.0, s * 5.0, 24), 24, 16)
            k.ball((10.5, 11, 10), (0, s * 13, 34.5), 24, 16)
        k.sweep([(0, 0, 32), (0, 0, 46)], [7, 4.8, 4.4], 24)
    else:
        k.ball((18, 31, 26), (0, 0, 33), 32, 20)
        k.ball((16, 23, 24), (0, 0, 16), 30, 18)
        k.ball((17, 21, 16), (0, 0, -1), 30, 18)
        for s in (1, -1):
            k.ball((13, 13, 12.5), (0, s * 16.5, 40.5), 24, 16)
        k.sweep([(0, 0, 40), (0, 0, 55)], [8, 5.8, 5.2], 24)


def lead_coat(z, she=False):
    return smooth_table(z, [-6, 2, 12, 24, 34, 41, 46, 50], [10.2, 9.4, 9.8, 11.2, 11.4, 9.8, 7.8, 6.6]), smooth_table(z, [-6, 2, 12, 24, 34, 41, 46, 50], [12.4, 12.0, 13.4, 16.8, 18.6, 18.2, 12.0, 7.6])


def lead_body(h, v):
    h.reach = 12.0
    wax = WAX[v]
    if v == "C":                                              # one side of the chest has run off: brass hoops and a spring inside
        gone = lambda V: (np.linalg.norm((V - arr([9, 7, 27])) / arr([14, 11, 15]), axis=1) + 0.22 * fbm(V, 7, 3, 3) < 1) | (np.linalg.norm((V - arr([-10, -9, 14])) / arr([9, 9, 9]), axis=1) + 0.2 * fbm(V, 6, 5, 2) < 1)
        fuse(h, lambda k: torso_shape(k, False), 0.55, 4, lambda V, N: runs(V, N, 0.75, 4, 3.4) + 0.5 * bump(V[:, 1], 0.8) * (V[:, 0] > 0), wax, cut=gone, wall=1.6)
        for i, z in enumerate((14, 19.5, 25, 30.5, 36)):
            rx, ry = lead_coat(arr(float(z)))
            h.k.torus(1, 0.09, seg=60, sides=9, M=T(0, 0, z) @ SC(float(rx) * 0.66, float(ry) * 0.72, 9), mat="Brass")
        a = np.linspace(0, TAU * 9, 320)
        h.tube(np.stack([3.2 * np.cos(a), 3.2 * np.sin(a), 4 + 38 * np.linspace(0, 1, 320)], -1), 0.7, 8, "Steel", 0.0)
        can(h, (0, 0, -6), (0, 0, 48), [(1.3, 0), (1.3, 1)], 20, mat="Brass")
        ball(h, (6, 6, 7), (2.0, 4.0, 27), "Amber", 24, 16)     # the heart is a wick that still glows
        spots = [((0.5 + 11.0 * math.cos(a), 7 + 9.5 * math.sin(a) * 0.9, 19 + 2 * math.sin(3 * a)), (math.cos(a), math.sin(a), 0)) for a in np.linspace(-0.7, 0.9, 7)]
        drips(h, spots, wax, (0.8, 1.4), (5, 13), 5)
        U, W = grid(160, 26, True)                            # what ran down lies round the hips
        a = U * TAU
        z = mix(2, -6, W) - drip_hem(U, 14, 8, 1, 8, 0.4) * W ** 2
        skin(h, np.stack([(9.8 + 1.8 * np.sin(W * PI * 0.6)) * np.cos(a), (12.0 + 1.8 * np.sin(W * PI * 0.6)) * np.sin(a), z], -1), 1.6, True, wax)
        for s in (1, -1):
            h.k.torus(6.0, 0.8, seg=40, sides=9, M=aim((0, s, 0.25), (0, s * 19, 42)), mat="Brass")
        return
    coat = "Cloth" if v == "A" else "Kelp"
    fuse(h, lambda k: torso_shape(k, False), 0.9, 4, None, None, slot_of=lambda V: np.where(V[:, 2] > 45, h.slot(wax), np.where(V[:, 2] > 2, h.slot("Linen"), h.slot("Leather"))))
    # Tail coat: open over the shirt, cut away at the waist.
    U, W = grid(230, 110, False)
    z = mix(49.0, -7.0, W)
    open_ = smooth_table(W, [0, 0.12, 0.45, 0.62, 0.78, 1.0], [0.52, 0.55, 0.42, 0.30, 0.62, 1.45])
    a = mix(open_, TAU - open_, U)
    rx, ry = lead_coat(z)
    fold = 0.35 * np.sin(z * 0.9 + 2.5 * np.sin(a * 2)) * bump(W - 0.62, 0.16) + 0.5 * bump(around(a, PI) * 9, 0.5) * sm(0.15, 0.4, W)
    P = np.stack([(rx + 1.3 + fold) * np.cos(a), (ry + 1.3 + fold) * np.sin(a), z], -1)
    P = P + 0.25 * np.stack([pn(P, 4.5, 3 + i) for i in range(3)], -1)
    skin(h, P, 1.0, False, coat, shade=0.96, wear=0.5)
    h.tube(np.concatenate([P[0], P[:, -1], P[-1, ::-1]]), 0.5, 8, "Brass" if v == "B" else coat, 0.0)
    for s in (1, -1):                                         # lapels, collar, buttons
        U, W = grid(16, 60, False)
        zz = mix(47.5, 13.0, W)
        o = smooth_table((49 - zz) / 56, [0, 0.12, 0.45, 0.62, 0.78, 1.0], [0.52, 0.55, 0.42, 0.30, 0.62, 1.45])
        wide = smooth_table(W, [0, 0.25, 0.42, 0.44, 0.7, 1], [0.25, 0.42, 0.52, 0.36, 0.26, 0.02])
        aa = o - 0.02 + wide * U
        rx, ry = lead_coat(zz)
        Q = np.stack([(rx + 2.4 + 0.5 * U) * np.cos(aa), s * (ry + 2.4 + 0.5 * U) * np.sin(aa), zz], -1)
        skin(h, Q, 0.8, False, "Leather" if v == "A" else "Linen", shade=0.95)
        for i in range(3):
            a0 = 0.62 - 0.05 * i
            rx, ry = lead_coat(arr(24.0 - 7 * i))
            h.k.lathe([(1.2, 0), (1.4, 0.5), (0.8, 1.0), (0, 1.1)], 18, M=aim((math.cos(a0), s * math.sin(a0) * 0.7, 0), ((float(rx) + 1.8) * math.cos(a0), s * (float(ry) + 1.8) * math.sin(a0), 24 - 7 * i)), mat="Brass")
        drip_cap(h, (0, s * 18.6, 45.0), (7.8, 9.4), 3.6, wax, 12, 7 + s, (2, 12))
    U, W = grid(150, 16, True)
    a = U * TAU
    skin(h, np.stack([(7.0 + 1.0 * W) * np.cos(a) - 0.3, (7.6 + 1.2 * W) * np.sin(a), 48.0 + 4.0 * W + 1.4 * np.cos(a + PI) * W], -1), 1.0, True, coat)
    U, W = grid(90, 80, False)                                # shirt with pleats, and a waistcoat over it
    z = mix(48, -6, W)
    a = mix(-0.8, 0.8, U)
    rx, ry = lead_coat(z)
    P = np.stack([(rx + 0.75 + 0.22 * np.cos(a * 62)) * np.cos(a), (ry + 0.75) * np.sin(a), z], -1)
    skin(h, P, 0.5, False, "Linen", wear=0.0)
    U, W = grid(90, 60, False)
    a = mix(-0.9, 0.9, U)
    top = 30 - 13 * (1 - np.minimum(np.abs(a) / 0.5, 1)) - 0.0
    z = mix(top, -8.0 + 3.5 * (np.abs(a) / 0.9), W)
    rx, ry = lead_coat(z)
    skin(h, np.stack([(rx + 1.25) * np.cos(a), (ry + 1.2) * np.sin(a), z], -1), 0.6, False, "Leather" if v == "B" else "Kelp", shade=0.95)
    for i in range(5):
        zz = 15.0 - 4.0 * i
        ball(h, (1.7, 1.7, 1.7), (float(lead_coat(arr(zz))[0]) + 1.7, 0, zz), "Brass", 14, 10)
    for i, (w, L, z0) in enumerate(((15, 9, 44), (12, 6.5, 45.5))):   # cravat: two soft falls and a knot
        U, W = grid(90, 40, False)
        wave = np.cos(U * TAU * 1.5)
        x = lead_coat(z0 - L * W)[0] + 1.4 + 1.6 * i + 1.7 * np.sin(np.clip(W * 1.15, 0, 1) * PI * 0.75) + 0.8 * wave * W
        skin(h, np.stack([x, (U - 0.5) * w * (0.35 + 0.65 * W ** 0.6), z0 - L * W - 1.6 * np.cos((U - 0.5) * PI) * W], -1), 0.5, False, "Linen", wear=0.0)
    ball(h, (5.0, 6.4, 5.0), (9.6, 0, 46.4), "Linen", 24, 16)
    ball(h, (2.2, 2.6, 2.6), (12.0, 0, 46.2), "Brass", 20, 14)
    drips(h, [((lead_coat(arr(46.0))[0] * math.cos(a) + 1, lead_coat(arr(46.0))[1] * math.sin(a), 50), (math.cos(a), math.sin(a), 0)) for a in (0.9, 1.7, 2.6, 3.5, 4.4, 5.3)], wax, (0.7, 1.1), (3, 10), 2)


def wax_hand(k, z=-54.0, spread=1.0):
    k.ball((5.2, 6.4, 8.0), (9.4, 0, z + 1.5), 24, 16)
    for i, y in enumerate((-2.5, -0.9, 0.8, 2.4)):
        L = (7.4, 8.4, 8.0, 6.4)[i]
        k.sweep(curve([(10, y, z - 1), (11.4 + 0.4 * i, y * 1.25 * spread, z - 1 - L * 0.5), (13.2 + 0.5 * i, y * 1.4 * spread, z - 1 - L)], 10), [1.15, 1.0, 0.75], 14)
        k.ball(1.6, (13.2 + 0.5 * i, y * 1.4 * spread, z - 1 - L), 12, 8)
    k.sweep(curve([(9.5, -2.6, z + 3), (13, -4.8, z + 0.6), (15.4, -5.0, z - 2.4)], 10), [1.4, 1.15, 0.8], 14)
    k.ball(1.7, (15.4, -5.0, z - 2.4), 12, 8)


ARM_PATH = [(0, 0, 0), (-1.6, 1.6, -13), (-2, 2.0, -26), (2.4, 1.0, -38), (7, 0, -47.5), (9, 0, -52)]


def lead_arm(h, v):
    wax = WAX[v]
    bare = v == "C"
    path = curve(ARM_PATH, 30)
    fuse(h, lambda k: (wax_hand(k), k.sweep(path, [4.6, 4.3, 3.7, 3.9, 2.9, 2.6], 22), k.ball((11, 11, 11), (0, 0, 0), 24, 16)), 0.45, 3, lambda V, N: runs(V, N, 0.5 if bare else 0.16, 6) * (V[:, 2] > -50), wax)
    if bare:
        h.k.torus(4.5, 0.8, seg=40, sides=9, M=aim((0.1, 0, -1), (-2, 2, -25)), mat="Brass")
        h.k.torus(4.5, 0.8, seg=40, sides=9, M=aim((0.2, 0, -1), (-1.6, 2, -28)), mat="Brass")
        h.k.lathe([(2.4, -6), (2.8, -5), (2.8, 5), (2.4, 6)], 28, M=T(-1.8, 2, -26.5) @ RX(90), mat="Brass")
        drips(h, [((-1 + 4.2 * math.cos(a), 1.5 + 4.2 * math.sin(a), -22), (math.cos(a), math.sin(a), 0)) for a in np.linspace(0, TAU, 8)[:-1]], wax, (0.6, 1.0), (2, 6), 3)
        drips(h, [((8 + 1.6 * math.cos(a), 2.4 * math.sin(a), -51), (math.cos(a), math.sin(a), 0)) for a in (1.2, 2.4, 3.6, 5.0)], wax, (0.5, 0.8), (3, 7), 4)
        return
    coat = "Cloth" if v == "A" else "Kelp"
    pts = arr([tuple(p) for p in curve(ARM_PATH, 80)])[:66]
    t = np.linspace(0, 1, 66)
    U, W = grid(70, 66, True)
    tan = np.gradient(pts, axis=0)
    tan /= np.linalg.norm(tan, axis=1, keepdims=True)
    S = np.cross(tan, arr([0, 1.0, 0]))
    S /= np.linalg.norm(S, axis=1, keepdims=True)
    O = np.cross(tan, S)
    r = np.interp(t, [0, 0.10, 0.35, 0.6, 0.86, 1.0], [6.2, 6.1, 4.9, 4.5, 3.8, 4.0])
    a = U * TAU
    fold = 0.45 * np.sin(W * 48 + 2.2 * np.sin(a)) * bump(W - 0.56, 0.13) + 0.3 * np.sin(W * 30 + 2 * np.sin(a + 1)) * bump(W - 0.18, 0.12)
    R = r[None] + fold
    P = pts[None] + S[None] * (R * np.cos(a))[..., None] + O[None] * (R * np.sin(a))[..., None]
    skin(h, P[:, ::-1], 0.8, True, coat, wear=0.5)
    end, way = Vector(pts[-1]), Vector(tan[-1])
    h.k.lathe([(4.0, -7.5), (5.2, -7.4), (5.4, -6.6), (5.6, 0.2), (5.0, 0.6), (4.2, 0.4)], 48, M=aim(way, end), mat="Leather" if v == "A" else "Linen", ang=50)
    for i in range(3):
        d = Matrix.Rotation(1.2 + 0.0 * i, 3, way) @ way.orthogonal().normalized()
        h.k.ball((1.7, 1.7, 1.7), tuple(end - way * (5.8 - 2.2 * i) + d * 5.5), 14, 10, mat="Brass")
    for j in range(2):                                        # ruffle at the wrist
        U, W = grid(120, 12, True)
        a = U * TAU
        wave = np.sin(a * 9 + j)
        rr = 2.8 + (3.4 - 0.5 * j) * W + 0.7 * wave * W
        Q = np.stack([rr * np.cos(a), rr * np.sin(a), 0.2 + 2.0 * j + 3.8 * W + 0.3 * wave * W], -1)
        h_add_skin(h, Q, 0.4, True, np.full(a.shape, h.slot("Linen")), aim(way, end), wear=0.0)


def lead_thigh(h, v):
    """Dark breeches, full at the hip and gathered into a cuff over the knee; without them he looked plucked."""
    U, W = grid(120, 90, True)
    a = U * TAU
    z = mix(3.5, -39.5, W)
    r = smooth_table(W, [0, 0.12, 0.35, 0.75, 0.93, 1.0], [7.0, 8.9, 9.0, 7.6, 6.3, 5.9])
    pull = 0.55 * np.sin(z * 0.62 + 2.6 * np.sin(a + 0.6) + 1.2 * np.sin(a * 2)) * (bump(W - 0.86, 0.16) + 0.8 * bump(W - 0.12, 0.14)) + 0.30 * np.sin(a * 17 + 2 * np.sin(a * 3)) * sm(0.80, 0.95, W)
    seam = -0.5 * bump(np.abs(around(a, PI / 2)) * 8, 0.35)
    skin(h, np.stack([(r + pull + seam) * np.cos(a), (r * 0.95 + pull + seam) * np.sin(a), z], -1)[:, ::-1], 1.0, True, "Leather", shade=0.62, wear=0.5)
    ball(h, (14.6, 14.4, 14.4), (0, 0, 0), "Leather", 30, 18, sh=0.62)
    strand(h, [(0.3, 8.7, -1), (0.2, 9.1, -14), (0, 7.7, -31), (0, 6.6, -38)], 0.55, "Brass", 8, 20)      # stripe of the dance floor's master
    h.k.lathe([(5.4, -38.4), (6.7, -38.6), (6.8, -41.2), (5.5, -41.6)], 44, mat="Leather", sh=0.55)
    for i in range(3):
        ball(h, (1.7, 1.7, 1.7), (1.6 - 1.6 * i, 6.8 - 0.3 * abs(1 - i), -40.0 + 0.0 * i), "Brass", 14, 10)
    h.k.sweep([(0, 0, -36), (0, 0, -44)], [4.6, 4.9], 24, mat="Linen")


def lead_shin(h, v):
    def make(k):
        k.ball((11, 11, 11), (0, 0, 0), 24, 16)
        k.sweep(curve([(0, 0, 0), (-1.8, 0, -13), (-0.8, 0, -28), (0, 0, -40)], 24), [5.2, 5.8, 4.2, 3.0], 24)
    fuse(h, make, 0.55, 3, lambda V, N: 0.18 * np.sin(np.arctan2(V[:, 1], V[:, 0]) * 14) * (V[:, 2] < -7), "Linen", wear=0.0)
    h.k.lathe([(5.2, -4.4), (6.3, -4.2), (6.4, -7.2), (5.4, -7.6)], 44, (-0.6, 0, 0), mat="Leather")
    h.k.box((1.6, 3.4, 3.2), (5.6, 0, -5.8), c=0.4, mat="Brass")
    M = RY(-6)                                                 # flat on the floor with the rest turns

    def shoe(k):
        m = k.mark()
        k.ball((11, 8.0, 7.6), (-1.0, 0, -42.0), 24, 14)
        k.ball((17, 8.4, 5.6), (6.5, 0, -43.0), 24, 14)
        k.ball((9, 5.4, 4.0), (14.5, 0, -43.8), 20, 12)
        k.warp(m, lambda p: M @ Vector(p))
    fuse(h, shoe, 0.4, 3, None, "Leather", shade=0.8)
    out = [(M @ Vector((6.2 + 11.6 * math.cos(a), 4.5 * math.sin(a) * (1 + 0.25 * math.cos(a) - 0.35 * max(0, math.cos(a)) ** 3), 0))) for a in np.linspace(0, TAU, 44, endpoint=False)]
    h.k.plate([(p.x, p.y) for p in out], 0.9, M=M @ T(0, 0, -46.0), c=0.25, mat="Wood", sh=0.7)
    h.k.box((6, 6.4, 3.0), M=M @ T(-3.6, 0, -45.0), c=0.5, mat="Wood", sh=0.7)
    h.k.torus(2.4, 0.5, seg=28, sides=8, M=M @ T(7.4, 0, -40.0) @ RY(14) @ SC(1, 1.15, 1), mat="Brass")
    drips(h, [((-0.6 + 6.2 * math.cos(a), 6.2 * math.sin(a), -4), (math.cos(a), math.sin(a), 0)) for a in (0.7, 1.9, 2.8, 4.0, 5.2)], "Shell", (0.6, 1.0), (4, 11), 4)


def lead_tail(h, v):
    wax = WAX[v]
    U, W = grid(70, 90, False)
    y = mix(-6.2 + 1.5 * W, 7.0 - 1.0 * W ** 2, U)
    z = 1 - mix(47, 38, U) * W - (drip_hem(U * 0.98, 6, 5, 2, 8, 0.45) * W ** 3 if v == "C" else 0)
    x = -1.0 - 6 * W + 2.5 * W ** 2 + 1.5 * W * np.sin(U * TAU * 1.2 + 0.4) - 0.02 * (y - 2) ** 2 * (1 - W) * -1
    P = np.stack([x, y, z], -1)
    mat = {"A": "Cloth", "B": "Kelp", "C": wax}[v]
    skin(h, P, 1.0 if v != "C" else 1.5, False, mat, wear=0.5)
    if v != "C":
        skin(h, P + arr([1.0, 0, 0.2]), 0.4, False, "Linen", shade=0.8, wear=0.0)
        h.tube(np.concatenate([P[0], P[1:, -1], P[-1, -2::-1]]), 0.5, 8, "Brass" if v == "B" else "Leather", 0.0)
        h.k.lathe([(1.4, 0), (1.6, 0.5), (0.8, 1.0), (0, 1.1)], 18, M=aim((-1, 0, 0), P[34, 5] + arr([-0.4, 0, 0])), mat="Brass")
        drips(h, [(tuple(P[i, -2]), (-1, 0, 0)) for i in range(6, 70, 11)], wax, (0.6, 1.0), (2, 6), 8)


def partner_body(h, v):
    h.reach = 12.0
    wax = WAX[v]
    fuse(h, lambda k: torso_shape(k, True), 0.5, 4, lambda V, N: runs(V, N, 0.30, 5) * (V[:, 2] < 40) * (0.4 if v == "B" else 1), None,
         slot_of=lambda V: np.where((V[:, 2] < 28.5 + 0.10 * V[:, 1] ** 2 * (V[:, 0] > 0)) & (V[:, 2] > -5), h.slot({"A": wax, "B": "Cloth", "C": "Leather"}[v]), h.slot(wax)))
    ry = lambda z: smooth_table(arr(float(z)), [-6, 0, 6, 14, 24, 30], [8.8, 8.8, 8.6, 9.3, 12.0, 12.3])
    rx = lambda z: smooth_table(arr(float(z)), [-6, 0, 6, 14, 24, 30], [7.4, 7.3, 7.0, 7.4, 9.6, 8.0])
    # Neckline of drops over the bodice.
    U, W = grid(200, 22, True)
    a = U * TAU
    top = 31.0 + 2.6 * np.abs(np.sin(a)) + 1.5 * np.cos(a + PI)
    z = top - (2.5 + drip_hem(U, 17, 3 + ord(v), 1.5, 8.5, 0.42)) * W
    skin(h, np.stack([(4.8 + (3.8 + 2.4 * bump(a - 0, 0.9) + 2.4 * bump(a - TAU, 0.9)) * sm(0, 0.3, W) + 0.7 * np.sin(W * PI)) * np.cos(a), (8.5 + 4.9 * sm(0, 0.3, W) + 0.7 * np.sin(W * PI)) * np.sin(a), z], -1), 1.2, True, wax if v != "A" else "Linen")
    if v == "A":
        for s in (1, -1):                                     # puffs at the shoulders
            fuse(h, lambda k: k.ball((13, 11, 11), (0, s * 15, 35.5), 26, 16), 0.5, 2, lambda V, N: 0.8 * np.abs(np.sin(np.arctan2(V[:, 0], V[:, 2] - 35) * 5)) + runs(V, N, 0.2, 2), wax)
        h.k.torus(1, 0.09, seg=56, sides=9, M=T(0, 0, 1) @ SC(8.1, 9.5, 12), mat="Brass")
    elif v == "B":
        for i in range(6):                                    # lacing in front
            z = 3 + 4.2 * i
            for s in (1, -1):
                strand(h, [(rx(z) + 0.6, s * 3.0, z), (rx(z) + 1.7 + 0.12 * i, 0, z + 2.1), (rx(z + 4) + 0.6, -s * 3.0, z + 4.2)], 0.4, "Linen", 8, 12)
                h.k.torus(0.75, 0.25, seg=14, sides=6, M=aim((1, s * 0.3, 0), (rx(z) + 0.5, s * 3.2, z)), mat="Brass")
        U, W = grid(150, 14, True)
        a = U * TAU
        skin(h, np.stack([(7.9 + 0.5 * np.sin(W * PI)) * np.cos(a), (9.4 + 0.5 * np.sin(W * PI)) * np.sin(a), -2 + 5.4 * W], -1), 0.8, True, "Linen")
        for s in (1, -1):
            U, W = grid(60, 20, True)
            a = U * TAU
            r = 5.6 + 1.2 * np.sin(W * PI) + 0.4 * np.sin(a * 9)
            h_add_skin(h, np.stack([r * np.cos(a), r * np.sin(a), 7 * W], -1), 0.8, True, np.full(a.shape, h.slot("Cloth")), aim((0, s * 0.8, -1), (0, s * 13.0, 38)))
    else:
        for i in range(9):                                    # stays of brass
            a = TAU * i / 9 + 0.2
            pts = [((rx(z) + 0.5) * math.cos(a), (ry(z) + 0.5) * math.sin(a), z) for z in (-3, 4, 12, 20, 26)]
            strand(h, pts, 0.55, "Brass", 8, 24)
        for z in (-2.5, 25.5):
            h.k.torus(1, 0.08, seg=56, sides=9, M=T(0, 0, z) @ SC(float(rx(z)) + 0.6, float(ry(z)) + 0.6, 9), mat="Brass")
    drips(h, [((4.6 * math.cos(a), 4.6 * math.sin(a), 41), (math.cos(a), math.sin(a), 0)) for a in (0.8, 2.0, 3.0, 4.2, 5.4)], wax, (0.6, 0.9), (3, 7), 6)


def gown_tier(h, z0, z1, r0, r1, mat, seed, folds=11, deep=0.055, drop=9.0, thick=1.4, count=26, a0=None, a1=None, shade=1.0, nu=460, nv=42):
    wrap = a0 is None
    U, W = grid(nu if wrap else nu * 2 // 3, nv, wrap)
    a = U * TAU if wrap else mix(a0, a1, U)
    hem = drip_hem((a / TAU) % 1.0, count, seed, 1.0, drop, 0.42)
    z = mix(z0, z1, W) - hem * sm(0.62, 1.0, W) ** 1.5
    r = mix(r0, r1, sm(-0.25, 1.0, W) * 1.12 - 0.12 * (1 - W)) * mix(0.66, 1.0, sm(0, 0.07, W))
    fold = np.cos(a * folds + 0.9 * np.sin(a * 3 + seed)) * deep * W ** 0.8 + 0.02 * np.cos(a * folds * 2 + seed) * W
    P = np.stack([r * (1 + fold) * np.cos(a), r * (1 + fold) * np.sin(a), z], -1)
    P = P * 1.0 + np.stack([np.cos(a), np.sin(a), 0 * a], -1) * runs(P, None, 0.26, seed, 5.0)[..., None]
    if not wrap:                                              # burnt edges
        for side in (0, 1):
            k = bump(U - side, 0.05)
            P[..., 2] += k * (1.8 * np.sin(W * 21 + side) + 0.0)
    skin(h, P, thick * (0.8 + 1.5 * sm(0.80, 0.97, W) * sm(1, 5, hem)), wrap, mat, shade=np.clip(shade * (0.86 + 2.2 * fold), 0.4, 1.0), wear=0.6)
    return P


def partner_skirt(h, v):
    wax = WAX[v]
    if v == "A":
        U, W = grid(420, 60, True)                            # green silk under it
        a = U * TAU
        fold = np.cos(a * 22 + 0.8 * np.sin(a * 5))
        k = (smooth_table(W, [0, 0.3, 0.7, 1.0], [8, 29, 40, 45.5]) * (1 + 0.05 * fold * W))
        P = np.stack([k * np.cos(a), k * np.sin(a), 0.5 - 94 * W], -1)
        skin(h, P, 0.9, True, "Kelp", shade=np.clip(0.88 + 0.20 * fold, 0.5, 1.0), wear=0.2)
        rim = P[:, -2]
        h.tube(np.concatenate([rim, rim[:2]]), 0.8, 8, "Brass", 0.0, end=False)
        gown_tier(h, 2, -62, 9.4, 41, wax, 3, 13, 0.055, 19, 1.7, 30)
        gown_tier(h, 2.6, -41, 9.8, 34.5, wax, 2, 11, 0.055, 15, 1.7, 25)
        gown_tier(h, 3.2, -20, 10.2, 25.5, wax, 1, 9, 0.05, 13, 1.7, 18)
        rng = random.Random(3)
        for i in range(9):                                    # beads of brass where the tiers are gathered
            a = TAU * i / 9
            for z, r in ((-19, 26.0), (-40, 34.8)):
                ball(h, (3.0, 3.0, 3.0), ((r + 1) * math.cos(a), (r + 1) * math.sin(a), z), "Brass", 16, 12)
    elif v == "B":
        U, W = grid(468, 60, True)
        a = U * TAU
        fold = np.abs(((a / TAU * 26) % 1.0) - 0.5) * 2
        r = smooth_table(W, [0, 0.08, 0.3, 0.6, 0.85, 1.0], [9, 15, 28, 37, 42, 45.5])
        z = 2 - 95 * W + 1.6 * np.cos(a * 26) * W ** 3 * 0.4
        R = r * (1 - 0.11 * fold * sm(0.02, 0.3, W))
        P = np.stack([R * np.cos(a), R * np.sin(a), z], -1)
        skin(h, P, 0.9, True, "Cloth", shade=np.clip(1.05 - 0.45 * fold, 0.4, 1), wear=0.3)
        rim = P[:, -3]
        h.tube(np.concatenate([rim, rim[:2]]) + 0, 1.0, 8, "Brass", 0.0, end=False)
        gown_tier(h, 3.0, -30, 10.5, 33, wax, 7, 8, 0.035, 26, 1.6, 17)
        gown_tier(h, 3.6, -11, 10.8, 21, "Linen", 9, 8, 0.05, 9, 1.4, 15)
    else:
        # Half the gown is left; under it hoops, ribbons of brass and the spindle of a music box on three castors.
        P = gown_tier(h, 1.5, -80, 10.0, 42, wax, 5, 13, 0.06, 13, 1.7, 26, 0.95, 5.0)
        gown_tier(h, 2.4, -40, 10.4, 32, "Bone", 6, 11, 0.055, 18, 1.7, 18, 0.55, 5.35)
        for i, (z, r) in enumerate(((-16, 20), (-36, 29), (-56, 35.5), (-76, 39.5), (-89, 41.5))):
            h.k.torus(r, 0.95, (0, 0, z), 140, 10, mat="Brass")
        for i in range(10):
            a = TAU * i / 10
            pts = [(r * math.cos(a), r * math.sin(a), z) for z, r in ((0, 8), (-16, 20), (-36, 29), (-56, 35.5), (-76, 39.5), (-89, 41.5))]
            q = arr([tuple(p) for p in curve(pts, 50)])
            U, W = grid(50, 5, False)
            skin(h, q[:, None] + arr([-math.sin(a), math.cos(a), 0]) * ((W - 0.5) * 2.4)[..., None], 0.5, False, "Leather")
        can(h, (0, 0, 2), (0, 0, -84), [(6, 0), (6, 0.03), (2.4, 0.06), (2.4, 0.28), (4.4, 0.32), (5.0, 0.36), (4.4, 0.40), (2.2, 0.44), (2.2, 0.62), (9.5, 0.64), (9.5, 0.84), (2.4, 0.86), (2.4, 1.0)], 56, mat="Brass")
        rng = random.Random(6)
        spots = []
        for i in range(150):                                  # pins of the drum
            a, z = rng.uniform(0, TAU), rng.uniform(-71.5, -54.5)
            spots.append(((9.5 * math.cos(a), 9.5 * math.sin(a), z), (math.cos(a), math.sin(a), 0)))
        rivets(h, spots, 0.8, "Steel")
        h.k.gear(15, 28, 2.2, (0, 0, -47), mat="Steel")
        for i in range(3):
            a = TAU * i / 3 + 0.3
            c, s = math.cos(a), math.sin(a)
            strand(h, [(0, 0, -82), (12 * c, 12 * s, -80), (22 * c, 22 * s, -84), (25 * c, 25 * s, -88)], 1.6, "Brass", 12, 24)
            h.k.torus(3.6, 1.2, seg=32, sides=10, M=T(26 * c, 26 * s, -89.5) @ RZ(math.degrees(a)) @ RX(90), mat="Steel")


def partner_arm(h, v):
    wax = "Shell"
    path = curve(ARM_PATH, 30)
    fuse(h, lambda k: (wax_hand(k, spread=1.15), k.sweep(path, [3.9, 3.5, 3.0, 3.1, 2.3, 2.1], 22), k.ball((9.6, 9.6, 9.6), (0, 0, 0), 24, 16)), 0.42, 3, lambda V, N: runs(V, N, 0.22, 8) * (V[:, 2] > -50), wax)
    U, W = grid(120, 26, True)
    a = U * TAU
    z = 3.0 - 7 * W - drip_hem(U, 10, 3, 1, 9, 0.42) * W ** 2
    skin(h, np.stack([(5.4 + 0.5 * np.sin(W * PI)) * np.cos(a) - 0.6 * W, (5.4 + 0.5 * np.sin(W * PI)) * np.sin(a) + 0.8 * W, z], -1), 1.0, True, wax)
    for q, r in (((5.8, 0.3, -45), 3.3), ((6.7, 0.1, -47), 3.2)):
        h.k.torus(r, 0.55, seg=36, sides=9, M=aim((0.42, 0, -1), q), mat="Brass")
    drips(h, [((4.5 + 2.8 * math.cos(a), 0.6 + 2.8 * math.sin(a), -43), (math.cos(a), math.sin(a), 0)) for a in (0.6, 1.8, 3.0, 4.2, 5.4)], wax, (0.5, 0.8), (2, 5), 9)


def wax_flame(h, v):
    U, W = grid(48, 44, True)
    a = U * TAU
    r = 2.3 * np.sin(np.clip(W, 0, 1) ** 0.62 * PI) ** 0.9 * (1 - 0.35 * W) + 0.05
    sway = 0.8 * np.sin(W * 3.0) * W
    P = np.stack([r * np.cos(a) - sway, r * np.sin(a), 0.6 + 11.5 * W], -1)
    nu, nv = U.shape
    i, j = np.meshgrid(np.arange(nu), np.arange(nv - 1), indexing="ij")
    ii = (i + 1) % nu
    F = np.stack([i * nv + j, ii * nv + j, ii * nv + j + 1, i * nv + j + 1], -1).reshape(-1, 4)
    h.add(P.reshape(-1, 3), F, "Amber", 0.0, wear=0.0)
    strand(h, [(0, 0, -1.2), (0.1, 0, 1), (0, 0, 2)], 0.4, "Ink", 8, 8)


def wax_puddle(h, v):
    U, W = grid(260, 60, True)
    a = U * TAU
    out = 43 + 7 * np.sin(a * 3 + 0.5) + 4 * np.sin(a * 7 + 2) + 5 * np.maximum(0, np.sin(a * 11)) ** 3
    r = out * W + 0.01
    P = np.stack([r * np.cos(a) * 1.02, r * np.sin(a) * 0.98, 0 * a], -1)
    top = 3.0 * np.sqrt(np.clip(1 - W ** 6, 0, 1)) + 0.7 * fbm(P, 16, 3, 3) * (1 - W ** 4) + 0.9 * bump((W * 5 + 0.2 * np.sin(a * 5)) % 1.0 - 0.5, 0.12) * (1 - W)
    P[..., 2] = np.maximum(top, 0.0) - 0.15
    nu, nv = U.shape
    i, j = np.meshgrid(np.arange(nu), np.arange(nv - 1), indexing="ij")
    ii = (i + 1) % nu
    F = np.stack([i * nv + j, i * nv + j + 1, ii * nv + j + 1, ii * nv + j], -1).reshape(-1, 4)[:, ::-1]
    F = F if np.cross(P[1, 5] - P[0, 5], P[0, 6] - P[0, 5])[2] > 0 else F[:, ::-1]
    h.add(P.reshape(-1, 3), F, "Shell", 0.3, wear=0.3)
    fuse(h, lambda k: (k.ball((14, 12, 7), (8, -14, 1.5), 24, 14), k.sweep(curve([(8, -14, 2), (15, -10, 4.5), (21, -8, 1)], 12), [2.4, 2.0, 1.4], 14), k.ball((20, 15, 6), (-14, 10, 1.4), 24, 14)), 0.6, 3, lambda V, N: runs(V, N, 0.2, 4), "Shell")
    strand(h, [(-13, 10, 3.6), (-12.4, 10, 6), (-10.4, 10.6, 7.6)], 0.5, "Ink", 8, 10)
    for x, y, r in ((52, 12, 5), (-34, -40, 6), (20, 48, 4.4), (-52, 8, 3.6)):
        h.k.lathe([(r, 0), (r * 0.96, 0.7), (r * 0.6, 1.5), (0, 1.8)], 28, (x, y, 0), mat="Shell", ang=70)


# ---------------------------------------------------------------- List

W_, S_ = "SM_Warden", "SM_Shutter"
# name without the letter: (function, slot by letter or one, triangles of the light version)
MAKERS = {
    W_ + "Torso": (warden_torso, COAT, 3200), W_ + "Head": (warden_head, {"A": "Kelp", "B": "Shell", "C": "Rust"}, 2200), W_ + "Lens": (warden_lens, "Amber", 260),
    W_ + "Arm": (warden_arm, COAT, 1000), W_ + "Baton": (warden_baton, "Wood", 360), W_ + "Thigh": (warden_thigh, "Steel", 300), W_ + "Shin": (warden_shin, "Steel", 520),
    W_ + "Boot": (warden_boot, "Leather", 360), W_ + "Tail": (warden_tail, COAT, 360), W_ + "Whistle": (warden_whistle, "Brass", 220), W_ + "Key": (warden_key, "Brass", 420),
    S_ + "Body": (shutter_body, "Fur", 700), S_ + "House": (shutter_house, {"A": "Shell", "B": "Paper", "C": "Wood"}, 4600), S_ + "Leaf": (shutter_leaf, {"A": "Kelp", "B": "Paper", "C": "Wood"}, 460),
    S_ + "BackDoor": (shutter_backdoor, {"A": "Kelp", "B": "Paper", "C": "Wood"}, 260), S_ + "Head": (shutter_head, "Fur", 1900), S_ + "Eyes": (shutter_eyes, "Amber", 160),
    S_ + "Peep": (shutter_peep, "Amber", 60), S_ + "Jaw": (shutter_jaw, "Fur", 460), S_ + "Arm": (shutter_arm, "Fur", 300), S_ + "Fore": (shutter_fore, "Fur", 360),
    S_ + "Thigh": (shutter_thigh, "Fur", 300), S_ + "Shank": (shutter_shank, "Fur", 360), S_ + "Tail": (shutter_tail, "Cloth", 300), S_ + "Slate": (shutter_slate, {"A": "Slate", "B": "Paper", "C": "Steel"}, 240),
    "SM_WaxLeadBody": (lead_body, {"A": "Cloth", "B": "Kelp", "C": "Bone"}, 3000), "SM_WaxLeadHead": (lambda h, v: wax_head(h, v, False), WAX, 2000), "SM_WaxLeadArm": (lead_arm, {"A": "Cloth", "B": "Kelp", "C": "Bone"}, 900),
    "SM_WaxLeadThigh": (lead_thigh, "Linen", 340), "SM_WaxLeadShin": (lead_shin, "Linen", 620), "SM_WaxLeadTail": (lead_tail, {"A": "Cloth", "B": "Kelp", "C": "Bone"}, 420),
    "SM_WaxPartnerBody": (partner_body, WAX, 1900), "SM_WaxPartnerHead": (lambda h, v: wax_head(h, v, True), WAX, 2300), "SM_WaxPartnerSkirt": (partner_skirt, {"A": "Shell", "B": "Cloth", "C": "Bone"}, 4600),
    "SM_WaxPartnerArm": (partner_arm, "Shell", 850), "SM_WaxFlame": (wax_flame, "Amber", 140), "SM_WaxPuddle": (wax_puddle, "Shell", 700),
}


def split(name):
    return (name[:-2], name[-1]) if name[-2] == "_" else (name, "")


def build(name, samples):
    base, v = split(name)
    make, mat, _ = MAKERS[base]
    h = Piece(name, mat[v] if isinstance(mat, dict) else mat)
    make(h, v)
    obj = h.close(samples)
    return h, obj


# ---------------------------------------------------------------- Standing together

def turn_matrix(pitch, yaw, roll):
    """FRotator as a matrix (columns = axes), exactly as Unreal has it."""
    p, y, r = (math.radians(x) for x in (pitch, yaw, roll))
    sp, cp, sy, cy, sr, cr = math.sin(p), math.cos(p), math.sin(y), math.cos(y), math.sin(r), math.cos(r)
    X = (cp * cy, cp * sy, sp)
    Y = (sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp)
    Z = (-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp)
    return Matrix(((X[0], Y[0], Z[0], 0), (X[1], Y[1], Z[1], 0), (X[2], Y[2], Z[2], 0), (0, 0, 0, 1)))


FLIP = Matrix.Diagonal((1, -1, 1, 1))


def stand(foe, v, objs, at, yaw=0.0, pose=None, hide=(), mix_=None):
    """Copies of the parts, put together by the table of the rig. pose: joint -> (offset or None, turn or None)."""
    f = rig.FOES[foe]
    pose = pose or {}
    where = {None: T(*at) @ turn_matrix(0, yaw, 0)}
    for j, parent, off, rest, _ in f["joints"]:
        off = f.get("shift", {}).get(j, {}).get(v, off)
        o, r = pose.get(j, (None, None))
        where[j] = where[parent] @ T(*(o or off)) @ turn_matrix(*(r or rest))
    out = []

    def place(mesh, M, mirror=False):
        if mesh not in objs or mesh in hide:
            return
        o = bpy.data.objects.new("Stand", objs[mesh].data)
        bpy.context.scene.collection.objects.link(o)
        o.matrix_world = FLIP @ M @ (Matrix.Diagonal((1, -1, 1, 1)) if mirror else Matrix.Identity(4)) @ FLIP
        out.append(o)
    for j, mesh, mirror in f["parts"]:
        if j in hide or mesh == "SM_WaxFlame":
            continue
        place(mesh.replace("{v}", (mix_ or {}).get(j, v)), where[j], mirror)
    for i, p in enumerate(f.get("flames", {}).get(v, [])):
        place("SM_WaxFlame", where["Head"] @ T(*p) @ SC(0.7 if i else 1.0))
    return out


OPEN = {"Peep"}
SHUT = {"Body": ((0, 0, 36), None), "Neck": ((-14, 0, -4), None), "ShutterL": (None, (0, 0, 0)), "ShutterR": (None, (0, 0, 0))}
LEGS = {"Leg1", "Leg2", "Leg3", "Leg4", "Knee1", "Knee2", "Knee3", "Knee4"}


def floor_plane():
    mat = bpy.data.materials.new("Setts")
    if mat.node_tree is None:
        mat.use_nodes = True
    b = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    b.inputs["Base Color"].default_value = (0.115, 0.115, 0.135, 1)
    b.inputs["Roughness"].default_value = 0.8
    me = bpy.data.meshes.new("Setts")
    hc.fill_mesh(me, [(-3000, -3000, 0), (3000, -3000, 0), (3000, 3000, 0), (-3000, 3000, 0)], [arr([[0, 1, 2, 3]])])
    me.materials.append(mat)
    o = bpy.data.objects.new("Setts", me)
    bpy.context.scene.collection.objects.link(o)
    return o


def picture(objs, path, yaw, pitch, span, target, size=(960, 480), samples=32):
    """Evening sun from one side, plum shade, as in the town."""
    scene = bpy.context.scene
    hc.clear_extras()
    for o in scene.objects:
        o.hide_render = o not in objs
    ground = floor_plane()
    kc.setup_render(size[0], size[1], samples)
    scene.cycles.use_denoising = True
    bg = scene.world.node_tree.nodes["Background"]
    bg.inputs[0].default_value, bg.inputs[1].default_value = (0.42, 0.40, 0.58, 1), 0.75
    _, right, up, away = kc.ortho_camera(yaw, pitch, span, target)
    kc.add_sun((-0.55, -0.75, -0.75), 5.2, (1.0, 0.80, 0.56), 3)
    kc.add_sun((0.6, 0.5, -0.5), 0.9, (0.55, 0.62, 1.0), 20)
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    bpy.data.objects.remove(ground)


def gallery(foe, objs, pics, tag, samples):
    """All three looks from the game's camera and from the side."""
    made = []
    for o in bpy.context.scene.objects:
        o.hide_render = True
    groups = {}
    if foe == "Shutterback":
        groups["open"] = [o for i, v in enumerate("ABC") for o in stand(foe, v, objs, (0, 185 * (i - 1), 0), 20, hide=OPEN)]
        groups["shut"] = [o for i, v in enumerate("ABC") for o in stand(foe, v, objs, (0, 185 * (i - 1), 0), 20, SHUT, LEGS)]
        span = 640
    else:
        groups["stand"] = [o for i, v in enumerate("ABC") for o in stand(foe, v, objs, (0, 125 * (i - 1), 0), 12)]
        span = 440
    for key, group in groups.items():
        for view, yaw, pitch in (("game", 0, 52), ("front", 8, 14), ("back", 180, 30)):
            if key == "shut" and view == "back":
                continue
            path = os.path.join(pics, f"{tag}_{foe}_{key}_{view}.png")
            picture(group, path, yaw, pitch, span, (0, 0, 70 if foe == "Shutterback" else 92), samples=samples)
            made.append(path)
            print("PICTURE", path, flush=True)
    return made


# ---------------------------------------------------------------- Run

def facts(obj, slots):
    V, F = hc.read_mesh(obj.data)
    V = V * arr([1, -1, 1])
    lo, hi = V.min(0), V.max(0)
    used = np.zeros(len(obj.data.polygons), np.int32)
    obj.data.polygons.foreach_get("material_index", used)
    r = lambda x: [round(float(a), 2) for a in x]
    return dict(tris=len(F), slots=[slots[i] for i in sorted(set(used.tolist()))], low=r(lo), high=r(hi), size=r(hi - lo), axes="Unreal: +Y right", pivot="Joint", collision="Off", hulls=0)


def tidy_slots(obj):
    """Takes out slots without a triangle."""
    used = np.zeros(len(obj.data.polygons), np.int32)
    obj.data.polygons.foreach_get("material_index", used)
    keep = sorted(set(used.tolist()))
    mats = [obj.data.materials[i] for i in keep]
    obj.data.materials.clear()
    for m in mats:
        obj.data.materials.append(m)
    obj.data.polygons.foreach_set("material_index", arr([keep.index(i) for i in used], np.int32))
    return [m.name for m in mats]


CACHE = os.path.join(os.environ.get("TEMP", rig.OUT), "gloam_town_foes")   # finished meshes, for the pictures


def keep_mesh(obj, key):
    os.makedirs(CACHE, exist_ok=True)
    bpy.data.libraries.write(os.path.join(CACHE, key + ".blend"), {obj.data}, compress=True)


def repaint(rich, low):
    """Vertex colours of the light version once more: from the nearest point of the rich one that faces the same way and is of the same stuff.
    (The nearest point alone can lie on the dark inside of a thin wall.)"""
    from mathutils.kdtree import KDTree
    A, B = rich.data, low.data

    def read(me):
        n, m = len(me.vertices), len(me.loops)
        co, vi, nn, mi = np.zeros(n * 3), np.zeros(m, np.int64), np.zeros(m * 3, np.float32), np.zeros(len(me.polygons), np.int64)
        me.vertices.foreach_get("co", co)
        me.loops.foreach_get("vertex_index", vi)
        me.corner_normals.foreach_get("vector", nn)
        me.polygons.foreach_get("material_index", mi)
        return co.reshape(-1, 3), vi, nn.reshape(-1, 3), np.repeat(mi, 3)
    co, vi, nn, mi = read(A)
    col = np.zeros(len(vi) * 4, np.float32)
    A.color_attributes["Col"].data.foreach_get("color_srgb", col)
    col = col.reshape(-1, 4)
    n = len(co)
    many = np.maximum(np.bincount(vi, minlength=n), 1)[:, None]
    vc = np.stack([np.bincount(vi, col[:, i], n) for i in range(4)], -1) / many
    vn = np.stack([np.bincount(vi, nn[:, i], n) for i in range(3)], -1) / many
    vm = np.zeros(n, np.int64)
    vm[vi] = mi
    tree = KDTree(n)
    for i, p in enumerate(co):
        tree.insert(p, i)
    tree.balance()
    same = {m.name.split(".")[0]: i for i, m in enumerate(A.materials)}
    to = [same.get(m.name.split(".")[0], -1) for m in B.materials]
    co2, vi2, nn2, mi2 = read(B)
    # The corners of a big triangle often lie in a joint between two boards, where it is black: each corner looks a third of the way
    # towards the middle of its triangle, and takes the middle one of a dozen fitting points.
    corner = co2[vi2]
    look = corner + 0.34 * (corner.reshape(-1, 3, 3).mean(1).repeat(3, 0) - corner)
    out = np.ones((len(vi2), 4), np.float32)
    for i in range(len(vi2)):
        found = tree.find_n(look[i], 90)
        ids = np.array([f[1] for f in found])
        far = np.array([f[2] for f in found]) + 6 * (vn[ids] @ nn2[i] < 0.25) + 4 * (vm[ids] != to[mi2[i]])
        best = ids[np.argsort(far)[:11]]
        out[i] = vc[best[np.argsort(vc[best, 0])[5]]]
    B.color_attributes["Col"].data.foreach_set("color_srgb", out.ravel())


def fetch(key):
    path = os.path.join(CACHE, key + ".blend")
    if not os.path.exists(path):
        return None
    with bpy.data.libraries.load(path) as (src, dst):
        dst.meshes = list(src.meshes)
    me = dst.meshes[0]
    for i, m in enumerate(me.materials):
        me.materials[i] = hc.preview(m.name.split(".")[0])
    o = bpy.data.objects.new(key, me)
    bpy.context.scene.collection.objects.link(o)
    return o


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--foe", required=True)
    p.add_argument("--only", default="", help="starts of names; these are made again even if they are there")
    p.add_argument("--draft", action="store_true")
    p.add_argument("--sheet", action="store_true", help="only pictures, from what is finished")
    p.add_argument("--paint", action="store_true", help="only the vertex colours of the light versions again, from what is finished")
    p.add_argument("--kinds", default="rich,light")
    p.add_argument("--pics", default=os.path.join(CACHE, "pics"))
    a = p.parse_args(sys.argv[sys.argv.index("--") + 1:])
    os.makedirs(a.pics, exist_ok=True)
    kc.reset_scene()
    began = time.time()
    foes, only = a.foe.split(","), [x for x in a.only.split(",") if x]
    names = [n for foe in foes for n in rig.names(foe)]

    def sheets():
        for kind in a.kinds.split(","):
            for o in list(bpy.data.objects):
                bpy.data.objects.remove(o)
            objs = {n: fetch(n + ("_HD" if kind == "rich" else "")) for n in names + ["SM_WaxFlame"]}
            print(kind, "missing:", [n for n, o in objs.items() if o is None], flush=True)
            for foe in foes:
                if time.time() - began < 780:
                    gallery(foe, {n: o for n, o in objs.items() if o}, a.pics, kind, 32)
    def paint_again(some):
        for name in some:
            rich, low = fetch(name + "_HD"), fetch(name)
            if rich is None or low is None:
                continue
            repaint(rich, low)
            low.name = low.data.name = name
            kc.export_fbx([low], os.path.join(rig.OUT, name + ".fbx"))
            keep_mesh(low, name)
            for o in list(bpy.data.objects):
                bpy.data.objects.remove(o)
            for me in list(bpy.data.meshes):
                bpy.data.meshes.remove(me)
        print("painted", len(some), f"{time.time()-began:.0f}", flush=True)
    if a.paint:
        paint_again(names)
    if a.sheet:
        sheets()
    if a.sheet or a.paint:
        return
    if a.draft:
        rich = {}
        for name in names:
            if only and not any(name.startswith(x) for x in only):
                continue
            try:
                t0 = time.time()
                h, rich[name] = build(name, 6)
                lo, hi = h.verts.min(0), h.verts.max(0)
                print(f"{name}: {len(h.tris)} in {time.time()-t0:.1f} s, x {lo[0]:.1f}..{hi[0]:.1f}, y {-hi[1]:.1f}..{-lo[1]:.1f}, z {lo[2]:.1f}..{hi[2]:.1f}", flush=True)
            except Exception:
                traceback.print_exc()
                print("BROKEN", name, flush=True)
        if "SM_WaxFlame" not in rich and "Wax" in a.foe:
            rich["SM_WaxFlame"] = build("SM_WaxFlame", 4)[1]
        for foe in foes:
            gallery(foe, rich, a.pics, "draft", 24)
        print(f"DONE {a.foe} in {time.time()-began:.0f} s")
        return
    for name in names:
        base, v = split(name)
        forced = any(name.startswith(x) for x in only)
        if (only and not forced) or (not only and all(os.path.exists(os.path.join(CACHE, k + ".blend")) for k in (name, name + "_HD"))):
            continue
        if time.time() - began > 760:
            print("LEFT OVER from", name)
            break
        t0 = time.time()
        try:
            h, obj = build(name, 20)
            h.name = name                                     # light() names its result after this
            low = h.light(MAKERS[base][2], os.path.join(rig.OUT, "Textures"), 1024 if MAKERS[base][2] > 1500 else 512, 1.2)
            entries = {}
            repaint(obj, low)
            for o, key in ((obj, name + "_HD"), (low, name)):
                tidy_slots(o)
                o.name = key + "_"
                o.data.name = key
            for o, key in ((obj, name + "_HD"), (low, name)):
                o.name = key
                kc.export_fbx([o], os.path.join(rig.OUT, key + ".fbx"))
                entries[key] = facts(o, [m.name for m in o.data.materials])
                keep_mesh(o, key)
            entries[name]["pictures"] = ["T_" + name[3:] + "_N", "T_" + name[3:] + "_P"]
            entries[name + "_HD"]["light"] = name
            kc.update_manifest(rig.OUT, entries, "manifest_town_foes.json")
            print(f"{name}: {entries[name + '_HD']['tris']} rich, {entries[name]['tris']} light in {time.time()-t0:.1f} s ({time.time()-began:.0f})", flush=True)
        except Exception:
            traceback.print_exc()
            print("BROKEN", name, flush=True)
        for o in list(bpy.data.objects):
            bpy.data.objects.remove(o)
        for me in list(bpy.data.meshes):
            bpy.data.meshes.remove(me)
    if only and time.time() - began < 700:
        paint_again([n for n in names if not any(n.startswith(x) for x in only)])
    if time.time() - began < 640:                             # a place in the queue is dear: pictures in the same run
        sheets()
    print(f"DONE {a.foe} in {time.time()-began:.0f} s")


main()
