"""GLOAMDELVE detailed architecture: the workshop behind kit_hd_world.py.

A piece is an Hd: dense surfaces shaped by numpy (fields of dressed stones, chipped blocks, roots, barnacles) plus the smooth brass
parts of the ordinary kit in more segments. Everything is drawn in its final place, in centimetres, +X forward, and only clamped to
the listed size. finish() paints the same vertex colours as kit_common does (R shade, G wear, B cover, A stone number), so the
materials of the game need no change. light() makes the light version: fewer triangles, a second UV set, and two baked pictures.

Joining up. A wall ends at y = -200 and 200, a floor on all four sides. calm(...) is 0 there and 1 a hand's breadth further in; every
random shift is multiplied by it, so any two variants meet without a step.
"""
import math
import os
import random
import sys
import zlib

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit_common as kc  # noqa: E402

TAU = math.tau
U32 = np.uint32


# ---------------------------------------------------------------- Noise, for whole arrays at once

def nhash(ix, iy, iz, seed):
    """Three integers to a number in 0..1."""
    with np.errstate(over="ignore"):
        h = (ix.astype(np.int64).astype(U32) * U32(0x8DA6B343)) ^ (iy.astype(np.int64).astype(U32) * U32(0xD8163841)) \
            ^ (iz.astype(np.int64).astype(U32) * U32(0xCB1AB31F)) ^ (U32(int(seed * 977) & 0xFFFFFFFF) * U32(0x9E3779B1))
        h ^= h >> U32(15)
        h *= U32(0x2C1B3C6D)
        h ^= h >> U32(12)
        h *= U32(0x297A2D39)
        h ^= h >> U32(15)
    return h.astype(np.float64) / 4294967295.0


GRADS = np.array([(1, 1, 0), (-1, 1, 0), (1, -1, 0), (-1, -1, 0), (1, 0, 1), (-1, 0, 1), (1, 0, -1), (-1, 0, -1), (0, 1, 1), (0, -1, 1), (0, 1, -1), (0, -1, -1)], float)


def as3(P):
    P = np.asarray(P, float)
    return P if P.shape[-1] == 3 else np.concatenate([P, np.zeros((*P.shape[:-1], 1))], -1)


def pn(P, scale, seed=0.0):
    """Gradient noise, about -1..1. scale: one number or one for each axis."""
    Q = as3(P) / scale + np.array([seed * 0.713 + 0.31, seed * 1.37 + 0.77, seed * 0.219 + 0.13])
    I = np.floor(Q)
    f = Q - I
    w = f * f * f * (f * (f * 6 - 15) + 10)
    I = I.astype(np.int64)
    out = 0.0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1):
                g = GRADS[(nhash(I[..., 0] + a, I[..., 1] + b, I[..., 2] + c, seed) * 11.999).astype(int)]
                dot = g[..., 0] * (f[..., 0] - a) + g[..., 1] * (f[..., 1] - b) + g[..., 2] * (f[..., 2] - c)
                k = (w[..., 0] if a else 1 - w[..., 0]) * (w[..., 1] if b else 1 - w[..., 1]) * (w[..., 2] if c else 1 - w[..., 2])
                out = out + k * dot
    return out * 1.5


def fbm(P, scale, seed=0.0, octaves=4, gain=0.5):
    P = as3(P)
    out, amp, total = 0.0, 1.0, 0.0
    for i in range(octaves):
        out = out + amp * pn(P, np.asarray(scale) / (2.03 ** i), seed + 3.1 * i)
        total += amp
        amp *= gain
    return out / total


def cells(P, scale, seed=0.0, flat=False):
    """Scattered points. Returns distance to the nearest, to the second, three random numbers of the nearest, and the way from it."""
    Q = as3(P) / scale
    I = np.floor(Q).astype(np.int64)
    f1 = np.full(Q.shape[:-1], 9.0)
    f2 = f1.copy()
    who = np.zeros(Q.shape)
    way = np.zeros(Q.shape)
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            for c in ((0,) if flat else (-1, 0, 1)):
                J = I + np.array([a, b, c])
                r = np.stack([nhash(J[..., 0], J[..., 1], J[..., 2], seed + s) for s in (0.1, 7.3, 13.9)], -1)
                at = J + 0.12 + 0.76 * r
                if flat:
                    at[..., 2] = Q[..., 2]
                d = Q - at
                L = np.sqrt((d * d).sum(-1))
                near = L < f1
                f2 = np.where(near, f1, np.minimum(f2, L))
                f1 = np.where(near, L, f1)
                who = np.where(near[..., None], r, who)
                way = np.where(near[..., None], d, way)
    return f1 * np.max(scale), f2 * np.max(scale), who, way * np.max(scale)


def sm(a, b, x):
    """Smooth step from 0 at a to 1 at b; also downwards when a > b."""
    t = np.clip((np.asarray(x, float) - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    return a + (b - a) * t


def smin(a, b, k):
    h = np.clip(0.5 + 0.5 * (b - a) / k, 0, 1)
    return mix(b, a, h) - k * h * (1 - h)


def terraces(x, sharp=0.18):
    """Steps with narrow slopes between them: stone that splits in layers."""
    i = np.floor(x)
    f = x - i
    return i + sm(0.5 - sharp, 0.5 + sharp, f)


def facets(P, scale, seed=0.0, tilt=0.12, flat=True):
    """Flat strokes of a broad chisel: every cell leans its own way."""
    _, _, who, way = cells(P, scale, seed, flat)
    return way[..., 0] * (who[..., 0] - 0.5) * 2 * tilt + way[..., 1] * (who[..., 1] - 0.5) * 2 * tilt + (who[..., 2] - 0.5) * tilt * np.max(scale) * 0.5


def cracks(P, scale, seed=0.0, wide=1.6, share=0.5):
    """0..1: 1 in the middle of a crack. Only in part of the places, so that it does not become a net."""
    W = as3(P) + 9 * np.stack([pn(P, 34, seed + 5), pn(P, 34, seed + 6), pn(P, 34, seed + 7)], -1)
    a, b, _, _ = cells(W, scale, seed, True)
    where = sm(1 - share - 0.25, 1 - share + 0.15, 0.5 + 0.9 * pn(P, scale * 1.5, seed + 2))
    return (1 - sm(0.0, wide, b - a)) * where


# ---------------------------------------------------------------- Flat distances for carving. u, v in cm; negative = inside

def d_disc(u, v, r, cu=0.0, cv=0.0):
    return np.hypot(u - cu, v - cv) - r


def d_box(u, v, hu, hv, r=0.0, cu=0.0, cv=0.0):
    a, b = np.abs(u - cu) - hu + r, np.abs(v - cv) - hv + r
    return np.hypot(np.maximum(a, 0), np.maximum(b, 0)) + np.minimum(np.maximum(a, b), 0) - r


def d_line(u, v, a, b):
    ax, ay = a
    dx, dy = b[0] - ax, b[1] - ay
    t = np.clip(((u - ax) * dx + (v - ay) * dy) / max(1e-9, dx * dx + dy * dy), 0, 1)
    return np.hypot(u - ax - t * dx, v - ay - t * dy)


def d_path(u, v, pts):
    out = d_line(u, v, pts[0], pts[1])
    for a, b in zip(pts[1:], pts[2:]):
        out = np.minimum(out, d_line(u, v, a, b))
    return out


def d_arch(u, v, w, spring, point=0.0, cu=0.0):
    """Doorway shape: half width w, straight up to spring, then a round head, or a pointed one with point > 0."""
    u = np.abs(u - cu)
    r = w * (1 + point)
    head = np.hypot(u + w * point, v - spring) - r
    return np.where(v > spring, head, u - w)


def ridge(d, w, h):
    """A rounded band of half width w and height h along a line at distance d."""
    return h * np.sqrt(np.clip(1 - (d / w) ** 2, 0, 1))


def star(u, v, points, r0, r1, spin=0.0):
    """Faceted star: height 0..1 falling from the middle to the outline, each ray with a ridge."""
    a = np.arctan2(v, u) + spin
    rho = np.hypot(u, v)
    step = TAU / points
    t = np.abs((a + step / 2) % step - step / 2)
    x, y = rho * np.cos(t), rho * np.sin(t)
    qx, qy = r0 * math.cos(step / 2), r0 * math.sin(step / 2)
    ex, ey = r1 - qx, -qy                                     # edge from the notch to the tip
    n = np.array([-ey, ex]) / math.hypot(ex, ey)
    inside = -((x - qx) * n[0] + (y - qy) * n[1])
    if (0 - qx) * n[0] + (0 - qy) * n[1] > 0:
        inside = -inside
    top = abs((0 - qx) * n[0] + (0 - qy) * n[1])
    return np.clip(inside / top, 0, 1)


def scroll(u, v, r, turns=2.1, arm=0.5):
    """A coil, as in running-wave borders: 1 on the band, 0 between."""
    rho = np.hypot(u, v) / r
    a = np.arctan2(v, u) / TAU
    s = (rho * turns - a) % 1.0
    return sm(0.0, 0.16, s) * (1 - sm(arm, arm + 0.16, s)) * (1 - sm(0.94, 1.0, rho))


def shell_spiral(u, v, r, chambers=16):
    """Relief of a sliced chambered shell, 0..1, inside radius r."""
    rho, a = np.hypot(u, v) + 1e-6, np.arctan2(v, u)
    grow = math.log(3.0) / TAU                                # three times wider with each turn
    base = np.log(rho / r) / grow
    turn = np.ceil((base - a) / TAU)
    outer = r * np.exp(grow * (a + TAU * turn))
    t = rho / outer                                           # 1 at the outer wall of this turn, 1/3 at the inner one
    whole = a + TAU * turn
    wall = 1 - sm(0.0, 0.075, 1 - t)
    inner = 1 - sm(0.0, 0.06, t - 1 / 3)
    cut = whole * chambers / TAU + (t - 0.33) * 1.5
    c = np.abs(cut % 1.0 - 0.5) * 2
    rib = sm(0.80, 0.93, c)
    keep = (rho < r) & (outer <= r * 1.0001) | (rho < r / 3)
    bowl = 0.30 + 0.22 * np.sin(np.clip((t - 0.33) / 0.67, 0, 1) * math.pi)
    return np.where(outer <= r * 1.35, np.maximum(np.maximum(wall, inner), np.maximum(rib * 0.8, bowl)), 0) * (whole <= 0.0001)


# ---------------------------------------------------------------- Fields of stones

class Stones:
    """Dressed stones on a plane. For each point: which stone, how far inside its outline, and its random numbers."""

    def __init__(self, seed=1):
        self.rng = random.Random(seed)
        self.rows = []                                        # (u0, u1, v0, v1, rim_low, rim_high)

    def course(self, v0, v1, joints, half=200.0, across=False):
        """One course from -half to half. across: the outer stones run on into the next tile."""
        us = [-half, *joints, half]
        for i, (a, b) in enumerate(zip(us, us[1:])):
            self.rows.append((a, b, v0, v1, across and i == 0, across and i == len(us) - 2))
        return self

    def random_course(self, v0, v1, low, high, across=False, half=200.0, first=(40, 80)):
        joints, u = [], -half + self.rng.uniform(*first)
        while u < half - low * 0.55:
            joints.append(u)
            u += self.rng.uniform(low, high)
        if half - joints[-1] < low * 0.5:
            joints.pop()
        return self.course(v0, v1, joints, half, across)

    def read(self, U, V, wander=1.0, gap=1.4, seed=0.0, half=200.0):
        """(number, inside, own random numbers x4, middle u, middle v)"""
        P = np.stack([U, V], -1)
        still = sm(0, 26, half - np.abs(U))
        u = U + wander * still * (1.5 * pn(P, 46, seed + 1) + 0.7 * pn(P, 15, seed + 2))
        v = V + wander * still * (1.2 * pn(P, 52, seed + 3) + 0.7 * pn(P, 14, seed + 4))
        best = np.full(U.shape, -1e9)
        who = np.zeros(U.shape, int)
        for i, (a, b, c, d, rl, rh) in enumerate(self.rows):
            left = u - a if not rl else np.full(U.shape, 1e3)
            right = b - u if not rh else np.full(U.shape, 1e3)
            lo, hi = np.minimum(left, right), np.minimum(v - c, d - v)
            deep = np.minimum(lo, hi)
            near = (lo < 7) & (hi < 7)                        # corners are knocked round
            deep = np.where(near, 7 - np.hypot(np.minimum(lo - 7, 0), np.minimum(hi - 7, 0)), deep)
            hit = deep > best
            best = np.where(hit, deep, best)
            who = np.where(hit, i, who)
        r = np.random.default_rng(int(seed * 101) + 5)
        own = r.random((len(self.rows), 4))
        mid = np.array([((a + b) / 2, (c + d) / 2) for a, b, c, d, *_ in self.rows])
        rims = np.array([rl or rh for *_, rl, rh in self.rows])
        return who, best - gap / 2, own[who], mid[who][..., 0], mid[who][..., 1], rims[who]


def stone_relief(U, V, inside, own, seed=0.0, r=3.2, joint=3.6, proud=2.0, rough=1.0, chip=1.0, split=1.0, crack=0.45, still=1.0, pillow=0.0, tilt=0.03, mu=0.0, mv=0.0):
    """Height of a field of stones above its plane: worn round edges, bitten corners, layers that came off, chisel marks, cracks.
    Returns (height, how deep in a joint 0..1)."""
    P = np.stack([U, V, own[..., 0] * 400], -1)               # each stone has its own piece of the noise
    G = np.stack([U, V, np.zeros_like(U)], -1)
    # Bites eat into the outline, wide ones and narrow ones.
    bite = np.clip(fbm(G, 30, seed + 11, 3) - 0.10, 0, 1) * 15 + np.clip(fbm(G, 11, seed + 12, 2) - 0.18, 0, 1) * 7
    d = inside - bite * chip * still
    e = np.clip(d / r, 0, 1)
    edge = -r * 0.85 * (1 - np.sqrt(np.clip(1 - (1 - e) ** 2, 0, 1)))
    body = (own[..., 1] - 0.5) * 2 * proud * still
    body = body + ((U - mu) * (own[..., 2] - 0.5) + (V - mv) * (own[..., 3] - 0.5)) * tilt * 2 * still
    if pillow:
        body = body + pillow * (sm(0, 22, d) - 0.6)
    layer = fbm(P * np.array([1, 1.25, 1]), 58, seed + 21, 4, 0.55) * 4.2 + own[..., 2] * 3
    plates = (terraces(layer, 0.10) - own[..., 2] * 3) * 0.85 * split
    marks = facets(P, 13, seed + 31, 0.085) + 0.35 * fbm(P, 9, seed + 33, 2)
    line = cracks(P, 74, seed + 41, 2.5, crack)
    h = body + edge + (plates * sm(0, 5, d) + marks * sm(-1, 4, d)) * rough * still - 2.4 * line * still
    low = -joint + 0.9 * fbm(G, 13, seed + 51, 3) * still
    open_ = sm(1.2, -0.6, d)
    return mix(h, np.minimum(low, h), open_), open_


def paving(U, V, spots, half=200.0, wander=1.0, seed=0.0):
    """Irregular paving from a list of middles: (number, inside, middle). Exact distance to the nearest joint."""
    P = np.stack([U, V], -1)
    still = sm(0, 34, half - np.maximum(np.abs(U), np.abs(V)))
    Q = P + wander * still[..., None] * np.stack([4 * pn(P, 60, seed + 1) + 1.6 * pn(P, 18, seed + 2), 4 * pn(P, 60, seed + 3) + 1.6 * pn(P, 18, seed + 4)], -1)
    S = np.array(spots, float)
    d2 = np.stack([((Q - s) ** 2).sum(-1) for s in S], 0)
    who = d2.argmin(0)
    a = S[who]
    inside = np.full(U.shape, 1e9)
    for i, s in enumerate(S):
        w = s - a
        L = np.sqrt((w * w).sum(-1))
        d = np.where(L > 1e-6, ((a + w / 2 - Q) * w).sum(-1) / np.maximum(L, 1e-6), 1e9)
        inside = np.minimum(inside, d)
    return who, inside, a


# ---------------------------------------------------------------- The piece

def lattice(lo, hi, res, skip=()):
    """Closed box of small squares: points, faces, and the outward normals of the flat sides' own faces are not needed."""
    lo, hi = np.array(lo, float), np.array(hi, float)
    res = np.array(res if isinstance(res, (tuple, list)) else (res,) * 3, float)
    n = np.maximum(1, np.round((hi - lo) / res)).astype(int)
    keys, quads, base = [], [], 0
    for a in range(3):
        u, w = (a + 1) % 3, (a + 2) % 3
        for sign, end in (("-", 0), ("+", n[a])):
            if sign + "xyz"[a] in skip:
                continue
            I, J = np.meshgrid(np.arange(n[u] + 1), np.arange(n[w] + 1), indexing="ij")
            K = np.zeros((I.size, 3), int)
            K[:, a], K[:, u], K[:, w] = end, I.ravel(), J.ravel()
            row = n[w] + 1
            i, j = np.meshgrid(np.arange(n[u]), np.arange(n[w]), indexing="ij")
            q = np.stack([i * row + j, (i + 1) * row + j, (i + 1) * row + j + 1, i * row + j + 1], -1).reshape(-1, 4)
            quads.append((q if sign == "+" else q[:, ::-1]) + base)
            keys.append(K)
            base += len(K)
    keys = np.concatenate(keys)
    code = keys[:, 0] * 4000003 + keys[:, 1] * 2003 + keys[:, 2]
    _, first, back = np.unique(code, return_index=True, return_inverse=True)
    K = keys[first]
    return lo + K / n * (hi - lo), back.reshape(-1)[np.concatenate(quads)]


class Hd:
    def __init__(self, row, tile=False, sides=False):
        self.row, self.name = row, row["name"]
        self.k = kc.Kit(self.name, row["mat"])
        self.rng = random.Random(zlib.crc32(self.name.encode()))
        self.mats = [row["mat"]]
        self.V, self.F, self.M = [], [], []                   # per add(): points, faces (n x 3 or n x 4), slot per face
        self.shade, self.wear, self.cover, self.part, self.drop = [], [], [], [], []
        self.count = 0
        self.tile, self.sides = tile, sides                   # neighbours to cast soft shadows: four, or two
        self.grow = None                                      # fn(points) -> 0..1
        self.sill = None
        self.parts = 0
        self.sharp = 42.0
        self.notes = []

    def slot(self, mat):
        if mat not in self.mats:
            self.mats.append(mat)
        return self.mats.index(mat)

    def add(self, V, F, mat=None, part=None, shade=1.0, cover=0.0, wear=1.0, drop=False, M=None):
        """shade, cover, wear: one value or one per point. wear scales what the shape gives. mat: a name, or one name index per face
        (see slot). part: 0 for a stone that runs on into the next tile. drop: too small for the light version."""
        V = np.asarray(V, float)
        F = np.asarray(F, int)
        if M is not None:
            M = np.array(M)
            V = V @ M[:3, :3].T + M[:3, 3]
            if np.linalg.det(M[:3, :3]) < 0:
                F = F[:, ::-1]
        self.parts += 1
        if part is None:
            part = 0.02 + 0.96 * ((self.parts * 0.61803) % 1.0)
        n = len(V)
        full = lambda x: np.broadcast_to(np.asarray(x, float), (n,)).copy()
        self.V.append(V)
        self.F.append(F + self.count)
        self.count += n
        self.M.append(np.full(len(F), self.slot(mat or self.row["mat"])) if not isinstance(mat, np.ndarray) else mat)
        self.shade.append(full(shade))
        self.wear.append(full(wear))
        self.cover.append(full(cover))
        self.part.append(np.broadcast_to(np.asarray(part, float), (len(F),)).copy())
        self.drop.append(np.full(len(F), drop))

    # ---- surfaces
    def field(self, axis, u0, u1, v0, v1, res, fn, mat=None, skirt=None):
        """A sheet of small squares. axis "x": u = y, v = z, facing +X (a wall). axis "z": u = x, v = y, facing up (a floor).
        fn(U, V) gives a dict: h (height along the axis) and, if wanted, part, shade, cover, wear (per point), mat (name index per point),
        keep (points without it leave a hole). skirt: depth to which the two ends at u0 and u1 are closed."""
        nu, nv = max(1, round((u1 - u0) / res)), max(1, round((v1 - v0) / res))
        U, W = np.meshgrid(np.linspace(u0, u1, nu + 1), np.linspace(v0, v1, nv + 1), indexing="ij")
        got = fn(U, W)
        H = got["h"]
        P = np.stack([H, U, W] if axis == "x" else [U, W, H], -1).reshape(-1, 3)
        i, j = np.meshgrid(np.arange(nu), np.arange(nv), indexing="ij")
        r = nv + 1
        q = np.stack([i * r + j, (i + 1) * r + j, (i + 1) * r + j + 1, i * r + j + 1], -1).reshape(-1, 4)
        flat = lambda key, other: np.broadcast_to(np.asarray(got.get(key, other)), U.shape).reshape(-1)
        if "keep" in got:
            q = q[flat("keep", True)[q].all(1)]
        # A square on a steep slope is split along its better diagonal; that keeps carved outlines clean.
        d1 = np.linalg.norm(P[q[:, 0]] - P[q[:, 2]], axis=1)
        d2 = np.linalg.norm(P[q[:, 1]] - P[q[:, 3]], axis=1)
        a = np.where((d1 <= d2)[:, None], q[:, [0, 1, 2]], q[:, [0, 1, 3]])
        b = np.where((d1 <= d2)[:, None], q[:, [0, 2, 3]], q[:, [1, 2, 3]])
        F = np.stack([a, b], 1).reshape(-1, 3)
        part = flat("part", 0.0)[F[:, 0]]
        slots = flat("mat", self.slot(mat or self.row["mat"]))
        self.add(P, F, slots[F].min(1) if "mat" in got else mat, part, flat("shade", 1.0), flat("cover", 0.0), flat("wear", 1.0))

        if skirt is None and axis == "z" and u1 - u0 > 399:    # floors: their sides show where a floor ends at water
            skirt = -17.0 if "keep" in got else -8.6
        if skirt is not None:
            deep = 0 if axis == "x" else 2
            whole = P.reshape(nu + 1, nv + 1, 3)
            ends = [(whole[0], False), (whole[nu], True)] + ([(whole[:, 0], True), (whole[:, nv], False)] if axis == "z" else [])
            for edge, turn in ends:
                base = edge.copy()
                base[:, deep] = np.minimum(skirt, edge[:, deep])
                n = len(edge)
                a = np.arange(n - 1)
                f = np.stack([a, a + 1, n + a + 1, n + a], -1)
                self.add(np.concatenate([edge, base]), f[:, ::-1] if turn else f, mat, 0.0, 0.6, 0.0, 0.0, True)

        def height(u, v):                                     # where the sheet is, for things that lie on it
            x = np.clip((np.asarray(u, float) - u0) / (u1 - u0) * nu, 0, nu - 1e-6)
            y = np.clip((np.asarray(v, float) - v0) / (v1 - v0) * nv, 0, nv - 1e-6)
            i0, j0 = x.astype(int), y.astype(int)
            s, t = x - i0, y - j0
            return (H[i0, j0] * (1 - s) + H[i0 + 1, j0] * s) * (1 - t) + (H[i0, j0 + 1] * (1 - s) + H[i0 + 1, j0 + 1] * s) * t
        return height

    def stone(self, lo, hi, res=2.0, r=3.0, rough=1.0, bites=1.0, corners=1.0, split=1.0, skip=("-x",), rim=(), seed=None, mat=None, shade=1.0, cover=0.0,
              part=None, carve=None, crack=0.4, M=None, turn=0.0, wear=1.0, proud=0.0, bend=None, drop=False):
        """One block with worn edges and pieces broken out. rim: sides that run on into the next tile, e.g. ("-y",).
        carve(points, outward) -> cm to move outwards."""
        lo, hi = np.array(lo, float), np.array(hi, float)
        seed = self.parts * 1.37 + 3 if seed is None else seed
        rng = random.Random(int(seed * 1000) + 17)
        P, F = lattice(lo, hi, res, tuple(skip))          # the ends that run on are closed too: a gap would let light through
        a0, b0 = lo.copy(), hi.copy()
        still = np.ones(len(P))
        for side in rim:
            a = "xyz".index(side[1])
            (a0 if side[0] == "-" else b0)[a] += -60 if side[0] == "-" else 60
            still *= sm(0, 24, P[:, a] - lo[a] if side[0] == "-" else hi[a] - P[:, a])
        for side in skip:                                     # hidden sides stay square
            a = "xyz".index(side[1])
            (a0 if side[0] == "-" else b0)[a] += -2 * r if side[0] == "-" else 2 * r
        mid, half = (a0 + b0) / 2, (b0 - a0) / 2
        r = min(r, *(half * 0.9))
        q = np.clip(P - mid, -(half - r), half - r)
        d = P - mid - q
        L = np.linalg.norm(d, axis=1, keepdims=True)
        n = d / np.maximum(L, 1e-9)
        X = mid + q + n * r
        size = hi - lo
        # Shells of stone broken from the edges: everything inside a ball beside the edge is pushed back to the ball.
        run = float(size.sum())
        for _ in range(int(bites * run / 38 + rng.random())):
            a = rng.choices((0, 1, 2), weights=[max(1.0, s) for s in size])[0]
            c = np.array([rng.choice((lo[i], hi[i])) for i in range(3)], float)
            if any((("-" if c[i] == lo[i] else "+") + "xyz"[i]) in tuple(skip) + tuple(rim) for i in range(3) if i != a):
                continue
            c[a] = rng.uniform(lo[a], hi[a])
            R = rng.uniform(5, 9) * (1.9 if rng.random() < 0.22 else 1.0)
            out = np.sign(c - mid)
            out[a] = rng.uniform(-0.5, 0.5)
            out = out / np.linalg.norm(out)
            C = c + out * R * rng.uniform(0.42, 0.72)
            w = X - C
            dist = np.linalg.norm(w, axis=1)
            near = dist < R * 1.3
            if near.any():
                RR = R * (1 + 0.16 * pn(X[near], 7, seed + 3) + 0.10 * pn(X[near], 3.2, seed + 4))
                go = np.maximum(0, RR - dist[near]) * still[near]
                X[near] += w[near] / np.maximum(dist[near], 1e-6)[:, None] * go[:, None]
        for _ in range(int(corners * 2.2 + rng.random())):    # corners knocked off in one flat break
            c = np.array([rng.choice((lo[i], hi[i])) for i in range(3)], float)
            if any((("-" if c[i] == lo[i] else "+") + "xyz"[i]) in tuple(skip) + tuple(rim) for i in range(3)):
                continue
            out = np.sign(c - mid) * np.array([rng.uniform(0.35, 1) for _ in range(3)])
            out /= np.linalg.norm(out)
            deep = rng.uniform(3, 9) * min(1.0, float(size.min()) / 26)
            over = (X - c) @ out + deep + 1.1 * pn(X, 8, seed + 6)
            X -= out * (np.maximum(over, 0) * still)[:, None]
        N = n
        T = X + rng.uniform(0, 300)
        layer = fbm(T * np.array([1, 1, 1.4]), 52, seed + 21, 4, 0.55) * 3.6
        lift = (terraces(layer, 0.12) - layer.mean()) * 0.7 * split + facets(T, 13, seed + 31, 0.08, False) + 0.35 * fbm(T, 8, seed + 33, 2)
        if crack:
            Tc = T[:, [1, 2, 0]] if size[0] < size[1] else T[:, [0, 2, 1]]
            lift = lift - 2.4 * cracks(Tc, 66, seed + 41, 1.0 + 1.5 * float(np.max(res)), crack)
        X = X + N * (lift * rough * still)[:, None]
        X[:, 0] += proud * still
        if carve:
            X = X + N * np.broadcast_to(carve(X, N), (len(X),))[:, None]
        if turn:
            m = np.array(Matrix.Rotation(math.radians(turn), 3, "X"))
            X = (X - mid) @ m.T + mid
        if bend:
            X = bend(X)
        self.add(X, F, mat, (0.0 if rim else None) if part is None else part, shade, cover, wear, drop, M)
        return X

    def drum(self, radius, z0, z1, seg, rows, at=(0, 0), mat=None, part=None, shade=1.0, cover=0.0, wear=1.0, caps=True, bend=None, top=None, rings=5):
        """Upright turned body: radius(angle, z) for whole arrays. For shafts, bases and vessels with carving on them.
        top(points) -> cm: how uneven the upper end is, for stumps and columns seen from above."""
        A = np.arange(seg) / seg * TAU
        Z = np.linspace(z0, z1, rows + 1)
        aa, zz = np.meshgrid(A, Z, indexing="ij")
        R = np.broadcast_to(radius(aa, zz), aa.shape)
        if top is not None:                                   # further rings towards the middle of the upper end
            inner = np.array([0.93, 0.78, 0.58, 0.38, 0.18]) if rings == 5 else np.linspace(1, 0, rings + 1)[:-1] * 0.98
            R = np.concatenate([R, R[:, -1:] * inner], 1)
            aa = np.concatenate([aa, np.repeat(aa[:, :1], rings, 1)], 1)
            zz = np.concatenate([zz, np.full((seg, rings), float(z1))], 1)
        P = np.stack([at[0] + R * np.cos(aa), at[1] + R * np.sin(aa), zz], -1).reshape(-1, 3)
        if top is not None:
            upper = np.zeros(aa.shape, bool)
            upper[:, rows:] = True
            upper = upper.reshape(-1)
            P[upper, 2] += top(P[upper])
            rows += rings
        i, j = np.meshgrid(np.arange(seg), np.arange(rows), indexing="ij")
        ii, r = (i + 1) % seg, rows + 1
        F = np.stack([i * r + j, ii * r + j, ii * r + j + 1, i * r + j + 1], -1).reshape(-1, 4)
        F = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])
        if caps:
            n = len(P)
            P = np.concatenate([P, [(at[0], at[1], z0), (at[0], at[1], z1 if top is None else P[rows::r, 2].mean())]])
            a = np.arange(seg)
            b = (a + 1) % seg
            F = np.concatenate([F, np.stack([b * r, a * r, np.full(seg, n)], -1), np.stack([a * r + rows, b * r + rows, np.full(seg, n + 1)], -1)])
        if bend:
            P = bend(P)
        self.add(P, F, mat, part, shade(P) if callable(shade) else shade, cover(P) if callable(cover) else cover, wear)
        return P

    def globe(self, fn, seg, rows, at=(0, 0, 0), M=None):
        """Ball seen through fn(directions) -> dict as in field(), h = radius."""
        A = np.arange(seg) / seg * TAU
        B = np.linspace(0.0, math.pi, rows + 1)
        aa, bb = np.meshgrid(A, B, indexing="ij")
        D = np.stack([np.sin(bb) * np.cos(aa), np.sin(bb) * np.sin(aa), -np.cos(bb)], -1)
        got = fn(D)
        P = (D * np.asarray(got["h"])[..., None] + np.array(at, float)).reshape(-1, 3)
        i, j = np.meshgrid(np.arange(seg), np.arange(rows), indexing="ij")
        ii, r = (i + 1) % seg, rows + 1
        F = np.stack([i * r + j, ii * r + j, ii * r + j + 1, i * r + j + 1], -1).reshape(-1, 4)
        F = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])
        flat = lambda key, other: np.broadcast_to(np.asarray(got.get(key, other)), aa.shape).reshape(-1)
        self.add(P, F, flat("mat", 0)[F].min(1) if "mat" in got else None, flat("part", 0.0)[F[:, 0]], flat("shade", 1.0), flat("cover", 0.0), flat("wear", 1.0), M=M)

    def tube(self, path, radius, seg=14, mat=None, rough=0.12, scale=7.0, twist=0.0, flat=1.0, shade=1.0, cover=0.0, seed=1.0, drop=False, end=True, part=None, ribs=0,
             wear=1.0, up=(0, 0, 1)):
        """Root, rope or limb along a path of points. radius: number, list along the way, or one per point. rough: share of the radius."""
        path = np.asarray(path, float)
        n = len(path)
        t = np.linspace(0, 1, n)
        R = np.interp(t, np.linspace(0, 1, len(radius)), radius) if isinstance(radius, (list, tuple)) else np.broadcast_to(radius, (n,))
        tan = np.gradient(path, axis=0)
        tan /= np.maximum(np.linalg.norm(tan, axis=1, keepdims=True), 1e-9)
        ref = np.array(up, float)
        if abs(ref @ tan[0]) > 0.9:
            ref = np.array([1.0, 0, 0]) if abs(tan[0][0]) < 0.8 else np.array([0, 1.0, 0])
        S = np.zeros((n, 3))
        s = ref
        for i in range(n):
            s = s - tan[i] * (s @ tan[i])
            s = s / max(1e-9, np.linalg.norm(s))
            S[i] = s
        O = np.cross(tan, S)
        A = np.arange(seg) / seg * TAU
        ang = A[None, :] + np.radians(twist) * t[:, None]
        ring = S[:, None, :] * np.cos(ang)[..., None] + O[:, None, :] * (np.sin(ang) * flat)[..., None]
        P = path[:, None, :] + ring * R[:, None, None]
        k = 1 + rough * (1.4 * pn(P, scale, seed) + 0.8 * pn(P, scale * 0.4, seed + 2))
        if ribs:
            k = k + 0.10 * np.cos(A * ribs)[None, :]
        P = path[:, None, :] + ring * (R[:, None] * k)[..., None]
        V = P.reshape(-1, 3)
        i, j = np.meshgrid(np.arange(n - 1), np.arange(seg), indexing="ij")
        jj = (j + 1) % seg
        F = np.stack([i * seg + j, i * seg + jj, (i + 1) * seg + jj, (i + 1) * seg + j], -1).reshape(-1, 4)
        tris = [np.stack([F[:, 0], F[:, 1], F[:, 2]], -1), np.stack([F[:, 0], F[:, 2], F[:, 3]], -1)]
        if end:
            V = np.concatenate([V, [path[0] - tan[0] * R[0] * 0.5, path[-1] + tan[-1] * R[-1] * 0.9]])
            a = np.arange(seg)
            b = (a + 1) % seg
            tris += [np.stack([b, a, np.full(seg, len(V) - 2)], -1), np.stack([(n - 1) * seg + a, (n - 1) * seg + b, np.full(seg, len(V) - 1)], -1)]
        self.add(V, np.concatenate(tris), mat, part, shade, cover, wear, drop)

    def blade(self, path, width, mat="Kelp", nu=6, nv=36, ruffle=0.10, waves=3.0, side=(0, 1, 0), thick=0.8, shade=1.0, seed=1.0, cover=0.0, spine=1.0, drop=False, teeth=0.0):
        """A long leaf along a path: a raised rib, a ruffled rim. width: half widths along the way."""
        pts = np.array([tuple(p) for p in kc.curve(path, nv + 1)])
        t = np.linspace(0, 1, nv + 1)
        w = np.interp(t, np.linspace(0, 1, len(width)), width)
        tan = np.gradient(pts, axis=0)
        tan /= np.maximum(np.linalg.norm(tan, axis=1, keepdims=True), 1e-9)
        S = np.array(side, float) - tan * (tan @ np.array(side, float))[:, None]
        S /= np.maximum(np.linalg.norm(S, axis=1, keepdims=True), 1e-9)
        N = np.cross(S, tan)
        u = np.linspace(-1, 1, nu * 2 + 1)
        tt, uu = np.meshgrid(t, u, indexing="ij")
        long = np.linalg.norm(np.diff(pts, axis=0), axis=1).sum()
        cut = 1 - teeth * np.abs(np.sin(tt * waves * 11)) * np.abs(uu) ** 3
        roll = ruffle * w.max() * np.abs(uu) ** 1.8 * np.sin(tt * waves * TAU + seed * 3 + np.sign(uu) * 1.3) + 0.35 * pn(np.stack([uu * 4, tt * long / 7, tt * 0 + seed], -1), 2.5, seed) * w.max() * 0.10
        rib = spine * 0.09 * w.max() * np.exp(-(uu * 5) ** 2)
        P = pts[:, None] + S[:, None] * (uu * w[:, None] * cut)[..., None] + N[:, None] * roll[..., None]
        half = thick * (0.35 + 0.65 * (1 - uu ** 2)) / 2
        A = P + N[:, None] * (half + rib)[..., None]
        B = P - N[:, None] * half[..., None]
        r = nu * 2 + 1
        n = (nv + 1) * r
        i, j = np.meshgrid(np.arange(nv), np.arange(r - 1), indexing="ij")
        q = np.stack([i * r + j, i * r + j + 1, (i + 1) * r + j + 1, (i + 1) * r + j], -1).reshape(-1, 4)
        a = np.arange(nv)
        e1 = np.stack([a * r, (a + 1) * r, (a + 1) * r + n, a * r + n], -1)
        e2 = np.stack([a * r + r - 1, a * r + r - 1 + n, (a + 1) * r + r - 1 + n, (a + 1) * r + r - 1], -1)
        F = np.concatenate([q, q[:, ::-1] + n, e1[:, ::-1], e2[:, ::-1]])
        self.add(np.concatenate([A.reshape(-1, 3), B.reshape(-1, 3)]), F, mat, None, np.tile((shade * (0.72 + 0.28 * np.abs(uu))).reshape(-1), 2), cover, 0.6, drop)

    def scatter(self, V, F, frames, mat, shade=(0.85, 1.0), cover=0.0, drop=True, wear=1.0):
        """Many copies of one small shape. frames: list of 4 x 4 matrices."""
        if not len(frames):
            return
        M = np.array([np.array(m) for m in frames])
        n = len(V)
        P = (np.einsum("kij,nj->kni", M[:, :3, :3], V) + M[:, None, :3, 3]).reshape(-1, 3)
        F = (F[None] + (np.arange(len(M)) * n)[:, None, None]).reshape(-1, F.shape[1])
        part = np.repeat(0.02 + 0.96 * ((np.arange(len(M)) * 0.61803) % 1.0), len(F) // len(M))
        dark = np.repeat([self.rng.uniform(*shade) for _ in M], n)
        self.add(P, F, mat, part, dark, cover, wear, drop)

    def barnacles(self, spots, mat="Shell", seg=12, cover=0.15):
        """spots: (point, outward, radius). Ribbed cones with an open mouth."""
        prof = [(1.0, -0.35), (0.98, 0.0), (0.80, 0.42), (0.58, 0.80), (0.44, 0.86), (0.34, 0.60), (0.0, 0.42)]
        V, F = turned(prof, seg, lambda a, i: 1 + (0.11 if i < 4 else 0.03) * np.cos(a * seg / 2))
        frames = []
        for p, way, r in spots:
            w = Vector(way) + Vector([self.rng.uniform(-0.25, 0.25) for _ in range(3)])
            frames.append(kc.aim(w, p) @ kc.RZ(self.rng.uniform(0, 360)) @ kc.SC(r, r * self.rng.uniform(0.8, 1.1), r * self.rng.uniform(0.8, 1.35)))
        self.scatter(V, F, frames, mat, cover=cover)

    def colony(self, height, u0, u1, v0, v1, count, size=(1.6, 5.2), groups=5, axis="x", keep=None, mat="Shell"):
        """Barnacles in groups on a sheet made by field(): large in the middle of a group, small outside."""
        spots, taken = [], []
        for _ in range(groups):
            cu, cv = self.rng.uniform(u0, u1), v0 + (v1 - v0) * self.rng.random() ** 1.7
            wide = self.rng.uniform(12, 30)
            for _ in range(max(1, count // groups)):
                a, q = self.rng.uniform(0, TAU), self.rng.random() ** 0.8
                u, v = cu + math.cos(a) * wide * q * 1.3, cv + math.sin(a) * wide * q * 0.8
                r = kc.lerp(size[1], size[0], min(1, q * 1.1)) * self.rng.uniform(0.7, 1.1)
                if not (u0 < u < u1 and v0 < v < v1) or any(math.hypot(u - x, v - y) < (r + s) * 0.82 for x, y, s in taken) or (keep and not keep(u, v)):
                    continue
                taken.append((u, v, r))
                e = 2.0
                h = lambda x, y: float(height(np.array(x), np.array(y)))
                c = h(u, v)
                gu, gv = (h(u + e, v) - h(u - e, v)) / (2 * e), (h(u, v + e) - h(u, v - e)) / (2 * e)
                if abs(gu) + abs(gv) > 2.2:
                    continue
                p, way = ((c - r * 0.1, u, v), (1, -gu, -gv)) if axis == "x" else ((u, v, c - r * 0.1), (-gu, -gv, 1))
                spots.append((p, way, r))
        self.barnacles(spots, mat)

    def root(self, height, start, length, r0, way=-90.0, seed=0, mat="Wood", sway=1.0, forks=2, drop=0.0, seg=12, lift=0.45, cover=0.35, depth=0):
        """A root that creeps over a wall made by field(). way: degrees in the plane of the wall, -90 is down."""
        rng = random.Random(seed)
        u, v = start
        a = way
        pts, step = [], 3.2
        n = max(6, int(length / step))
        bends = [rng.uniform(-1, 1) for _ in range(n // 6 + 3)]
        for i in range(n):
            t = i / (n - 1)
            f = i / 6
            b = kc.lerp(bends[int(f)], bends[int(f) + 1], f % 1.0)
            a += b * 15 * sway + (way - a) * 0.08
            pts.append((u, v))
            u += math.cos(math.radians(a)) * step
            v += math.sin(math.radians(a)) * step
            u = max(-199, min(199, u))
            if v < 1:
                break
        pts = np.array(pts)
        t = np.linspace(0, 1, len(pts))
        R = r0 * (1 - 0.82 * t ** 1.2)
        x = height(pts[:, 0], pts[:, 1])
        for _ in range(4):                                    # it spans the joints and does not sink into them
            x = np.maximum(x, np.convolve(np.pad(x, 2, "edge"), np.ones(5) / 5, "valid"))
        x = np.convolve(np.pad(x, 2, "edge"), np.ones(5) / 5, "valid")
        self.tube(np.stack([np.minimum(x + R * lift + drop, 19.2 - R * 0.6), pts[:, 0], pts[:, 1]], -1), list(R), seg, mat, 0.16, 6.0, seed=seed * 1.3 + 1, cover=cover, ribs=3, twist=length * 1.2,
                  shade=0.92, wear=0.6)
        if depth < 2:
            for i in range(forks):
                at = int(len(pts) * rng.uniform(0.2, 0.75))
                self.root(height, tuple(pts[at]), length * rng.uniform(0.3, 0.55), R[at] * 0.62, way + rng.choice((-1, 1)) * rng.uniform(25, 55), seed * 7 + i + 1, mat, sway, max(0, forks - 1), drop, max(7, seg - 3), lift,
                          cover, depth + 1)

    def fused(self, make, voxel=1.6, mat=None, smooth=2, shade=1.0, cover=0.0, part=0.0, rough=0.0, scale=9.0, layers=0.0, seed=1.0, wear=1.0, M=None, bend=None):
        """Everything that make(inner) adds to an empty Hd grows together into one skin (voxel remesh), then gets its own fine surface."""
        inner = Hd(self.row)
        inner.rng = self.rng
        make(inner)
        inner._take_kit()
        me = bpy.data.meshes.new("fused")
        fill_mesh(me, np.concatenate(inner.V), inner.F)
        obj = bpy.data.objects.new("fused", me)
        bpy.context.scene.collection.objects.link(obj)
        mod = obj.modifiers.new("R", "REMESH")
        mod.mode, mod.voxel_size, mod.use_smooth_shade = "VOXEL", voxel, True
        if smooth:
            soft = obj.modifiers.new("S", "SMOOTH")
            soft.factor, soft.iterations = 0.5, smooth
        V, F, N = evaluated(obj)
        bpy.data.objects.remove(obj)
        bpy.data.meshes.remove(me)
        if rough or layers:
            h = rough * (fbm(V, scale, seed, 4) + 0.5 * facets(V, scale * 1.2, seed + 3, 0.12, False))
            if layers:
                h = h + layers * (terraces(fbm(V * np.array([1, 1, 1.8]), 46, seed + 7, 3) * 3.4, 0.12))
            V = V + N * h[:, None]
        if bend is not None:
            V = bend(V)
        if len(V) == 0:
            raise RuntimeError("nothing left after the remesh")
        self.add(V, F, mat, part, shade(V) if callable(shade) else shade, cover(V) if callable(cover) else cover, wear, M=M)
        return V

    # ---- finish
    def _take_kit(self):
        """The smooth parts of the ordinary kit, with its own idea of worn edges."""
        k = self.k
        if not k.f:
            return
        slots = [self.slot(m) for m in k.mats]
        me = bpy.data.meshes.new("kit")
        me.from_pydata([tuple(p) for p in k.v], [], k.f)
        bm = bmesh.new()
        bm.from_mesh(me)
        bm.faces.ensure_lookup_table()
        w = bm.loops.layers.float.new("wear")
        index = bm.faces.layers.int.new("was")
        for i, face in enumerate(bm.faces):
            face[index] = i
            given = k.fw[i] if i < len(k.fw) else None
            for n, loop in enumerate(face.loops):
                loop[w] = -1.0 if given is None or given[n] is None else given[n]
        bmesh.ops.recalc_face_normals(bm, faces=[f for i, f in enumerate(bm.faces) if not k.fo[i]])
        kc.Kit._find_wear(bm, w)
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
        bm.faces.ensure_lookup_table()
        V = np.array([v.co[:] for v in bm.verts]).reshape(-1, 3)
        F = np.array([[v.index for v in f.verts] for f in bm.faces])
        was = np.array([f[index] for f in bm.faces])
        worn = np.zeros(len(V))
        shade = np.ones(len(V))
        cover = np.zeros(len(V))
        for f in bm.faces:
            i = f[index]
            for loop in f.loops:
                j = loop.vert.index
                worn[j] = max(worn[j], loop[w])
        for i, face in enumerate(k.f):
            for n, j in enumerate(face):
                shade[j] = k.fs[i][n]
                if k.fc[i]:
                    cover[j] = k.fc[i][n]
        bm.free()
        bpy.data.meshes.remove(me)
        mats = np.array(slots)[np.array(k.fm)[was]]
        part = np.array(k.fp)[was]
        # Small separate bits are left out of the light version.
        size = np.zeros(len(V))
        boss = islands(len(V), F)
        lo, hi = np.full((len(V), 3), 1e9), np.full((len(V), 3), -1e9)
        np.minimum.at(lo, boss, V)
        np.maximum.at(hi, boss, V)
        size = np.linalg.norm(hi - lo, axis=1)[boss]
        self.V.append(V)
        self.F.append(F + self.count)
        self.count += len(V)
        self.M.append(mats)
        self.shade.append(shade)
        self.wear.append(-1.0 - worn)                         # negative: given, not found by shape
        self.cover.append(cover)
        self.part.append(part)
        self.drop.append(size[F[:, 0]] < 7.5)
        self.k = kc.Kit(self.name, self.row["mat"])

    def finish(self, samples=24, clamp=True, reach=60.0):
        row = self.row
        if self.sill:
            self.k.box((39.6, 400, 1.6 + kc.SILL_DEPTH), (0.2, 0, (1.6 - kc.SILL_DEPTH) / 2), c=0, mat=self.sill, sh=0.62, wear=0.0, part=0.0)
        self._take_kit()
        V, shade, wear, cover = (np.concatenate(x) for x in (self.V, self.shade, self.wear, self.cover))
        M, part, drop = (np.concatenate(x) for x in (self.M, self.part, self.drop))
        size = np.array(row["size"], float)
        lo, hi = V.min(0), V.max(0)
        want_lo, want_hi = -size / 2, size / 2
        z0 = {"Base": 0.0, "Top": -size[2], "Centre": -size[2] / 2}[row["pivot"]]
        want_lo[2], want_hi[2] = z0, z0 + size[2]
        if self.sill:
            want_lo[2] = -kc.SILL_DEPTH
        if row["pivot"] == "Top":
            want_hi[2] = 5.0                                  # pebbles may stand on a floor
        over = np.maximum(want_lo - lo, 0).max(), np.maximum(hi - want_hi, 0).max()
        short = np.maximum(lo - want_lo, 0), np.maximum(want_hi - hi, 0)
        if max(over) > 1.5:
            self.notes.append(f"clamped by {max(over):.1f}")
        if max(short[0].max(), short[1][:2].max()) > 2.5:
            self.notes.append(f"short by {np.round(short[0], 1)} {np.round(short[1], 1)}")
        if clamp:
            V = np.clip(V, want_lo, want_hi)
        tris = triangles(self.F)
        # Which triangle came from which face.
        counts = [len(f) * (f.shape[1] - 2) for f in self.F]
        quad = np.concatenate([np.tile(np.arange(len(f)), f.shape[1] - 2) + b for f, b in zip(self.F, np.cumsum([0] + [len(f) for f in self.F[:-1]]))])
        M, part, drop = M[quad], part[quad], drop[quad]
        area = np.linalg.norm(np.cross(V[tris[:, 1]] - V[tris[:, 0]], V[tris[:, 2]] - V[tris[:, 0]]), axis=1)
        good = area > 1e-5
        tris, M, part, drop = tris[good], M[good], part[good], drop[good]
        me = bpy.data.meshes.new(self.name)
        fill_mesh(me, V, [tris])
        for m in self.mats:
            me.materials.append(preview(m))
        me.polygons.foreach_set("material_index", M.astype(np.int32))
        obj = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(obj)
        me.set_sharp_from_angle(angle=math.radians(self.sharp))
        ao = soft_shadow(obj, self.tile, self.sides or self.sill is not None, row["pivot"], samples, reach)
        n = np.zeros(len(V) * 3)
        me.vertices.foreach_get("normal", n)
        n = n.reshape(-1, 3)
        bend = curvature(V, tris, n)
        noise = 0.5 + 0.5 * pn(V, 23, 4)
        found = sm(0.05, 0.24, bend) * (0.45 + 0.65 * noise)
        W = np.where(wear < 0, -1 - wear, found * np.maximum(wear, 0))
        cave = sm(0.04, 0.22, -bend)
        S = shade * (0.36 + 0.64 * np.clip(ao, 0, 1) ** 1.15) * (1 - 0.30 * cave)
        G = cover + 0.55 * sm(0.62, 0.15, ao) * (cover > -0.5)
        if self.grow is not None:
            G = np.maximum(G, self.grow(V) * (0.55 + 0.75 * (1 - ao) + 0.45 * np.clip(n[:, 2], 0, 1)))
        W = W * (1 - 0.6 * np.clip(G, 0, 1))
        S, W, G = np.clip(S, 0.02, 1), np.clip(W, 0, 1), np.clip(G, 0, 1)
        corner = tris.reshape(-1)
        col = np.stack([S[corner], (S * (1 - W))[corner], (S * (1 - G))[corner], np.repeat(part, 3)], -1)
        attr = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
        attr.data.foreach_set("color_srgb", col.ravel().astype(np.float32))
        me.color_attributes.active_color_index = 0
        me.color_attributes.render_color_index = 0
        box_uvs(me, V, tris, M, part, self.mats)
        self.obj, self.col, self.tris, self.drops, self.slots, self.verts = obj, col, tris, drop, M, V
        return obj

    def light(self, target, pictures, size=1024, cage=3.0):
        """The light version: loose bits dropped, the rest thinned out, a second UV set, normals and paint baked from the rich one.
        Pictures: T_<name>_N holds the normal in the piece's own space as Unreal sees it, T_<name>_P the paint (as in the vertex colours)."""
        name = self.name.replace("_HD", "_HDL")
        keep = ~self.drops
        me = bpy.data.meshes.new(name)
        tris = self.tris[keep]
        used, back = np.unique(tris, return_inverse=True)
        fill_mesh(me, self.verts[used], [back.reshape(-1, 3)])
        for m in self.mats:
            me.materials.append(preview(m))
        me.polygons.foreach_set("material_index", self.slots[keep].astype(np.int32))
        obj = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(obj)
        for _ in range(2):                                    # one pass can stop early at seams between slots
            have = len(obj.data.polygons)
            if have <= target * 1.05:
                break
            mod = obj.modifiers.new("D", "DECIMATE")
            mod.ratio = target / have
            replace_by_result(obj)
        me = obj.data
        me.name = name
        V, tris = read_mesh(me)
        slots = np.zeros(len(tris), np.int32)
        me.polygons.foreach_get("material_index", slots)
        # Paint: the nearest corner of the rich piece.
        tree_pts = self.verts
        me.set_sharp_from_angle(angle=math.radians(55))
        while me.uv_layers:
            me.uv_layers.remove(me.uv_layers[0])
        box_uvs(me, V, tris, slots, np.zeros(len(tris)), self.mats)
        me.uv_layers.new(name="Bake")
        me.uv_layers.active_index = 1
        bpy.ops.object.select_all(action="DESELECT")
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.uv.smart_project(angle_limit=math.radians(62), island_margin=0.0025, area_weight=0.4, correct_aspect=True, scale_to_bounds=False)
        bpy.ops.object.mode_set(mode="OBJECT")
        # Bake.
        rich = self.obj
        paint = rich.data.attributes.new("RawPaint", "FLOAT_COLOR", "CORNER")
        paint.data.foreach_set("color", self.col.ravel().astype(np.float32))
        images = {}
        old = [s.material for s in obj.material_slots], [s.material for s in rich.material_slots]
        scene = bpy.context.scene
        scene.render.engine = "CYCLES"
        scene.cycles.device, scene.cycles.samples = "CPU", 4
        scene.render.threads_mode, scene.render.threads = "FIXED", 8
        bake = scene.render.bake
        bake.use_selected_to_active, bake.cage_extrusion, bake.max_ray_distance, bake.margin, bake.use_clear = True, cage, cage * 2.6, 6, True
        for o in scene.objects:
            o.hide_render = o not in (obj, rich)
        for key, kind in (("N", "NORMAL"), ("P", "EMIT"), ("Q", "EMIT")):
            img = bpy.data.images.new(name + key, size, size, alpha=False, float_buffer=True, is_data=True)
            target_mat = bake_target(img)
            for s in obj.material_slots:
                s.material = target_mat
            source = bake_source(key == "Q")
            for s in rich.material_slots:
                s.material = source
            bpy.ops.object.select_all(action="DESELECT")
            rich.select_set(True)
            obj.select_set(True)
            bpy.context.view_layer.objects.active = obj
            if kind == "NORMAL":
                bpy.ops.object.bake(type="NORMAL", normal_space="OBJECT", normal_r="POS_X", normal_g="NEG_Y", normal_b="POS_Z", use_selected_to_active=True, cage_extrusion=cage, max_ray_distance=cage * 2.6,
                                    margin=6)
            else:
                bpy.ops.object.bake(type="EMIT", use_selected_to_active=True, cage_extrusion=cage, max_ray_distance=cage * 2.6, margin=6)
            buf = np.zeros(size * size * 4, np.float32)
            img.pixels.foreach_get(buf)
            images[key] = buf.reshape(size, size, 4)
            bpy.data.images.remove(img)
        for s, m in zip(obj.material_slots, old[0]):
            s.material = m
        for s, m in zip(rich.material_slots, old[1]):
            s.material = m
        rich.data.attributes.remove(rich.data.attributes["RawPaint"])
        for o in scene.objects:
            o.hide_render = False
        nrm = images["N"].copy()
        empty = np.abs(nrm[..., :3]).sum(-1) < 0.05
        nrm[empty, :3] = (0.5, 0.5, 1.0)
        nrm[..., 3] = 1.0
        pnt = images["P"].copy()
        pnt[..., 3] = images["Q"][..., 0]
        pnt[pnt[..., :3].sum(-1) < 0.004] = (0.5, 0.5, 0.5, 0.0)
        save_png(nrm, os.path.join(pictures, "T_" + name[3:] + "_N.png"), False)
        save_png(shrink(pnt), os.path.join(pictures, "T_" + name[3:] + "_P.png"), True)
        white = np.ones((len(tris) * 3, 4), np.float32)      # the picture carries the paint; plain grey for a material that does not know it
        near = nearest(self.verts, self.tris, self.col, V)
        white[:] = near[tris.reshape(-1)]
        attr = obj.data.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
        attr.data.foreach_set("color_srgb", white.ravel())
        obj.data.color_attributes.active_color_index = 0
        obj.data.color_attributes.render_color_index = 0
        obj.data.uv_layers.active_index = 0
        self.small = obj
        return obj


# ---------------------------------------------------------------- Mesh helpers

def turned(prof, seg, lobe=None):
    """Turned shape around Z from (radius, z) pairs, unit size; radius 0 closes it."""
    V, rings = [], []
    A = np.arange(seg) / seg * TAU
    for i, (r, z) in enumerate(prof):
        if r <= 1e-9:
            rings.append(None if False else (len(V), 1))
            V.append((0, 0, z))
            continue
        k = lobe(A, i) if lobe else np.ones(seg)
        rings.append((len(V), seg))
        V += [(r * kk * math.cos(a), r * kk * math.sin(a), z) for a, kk in zip(A, np.broadcast_to(k, (seg,)))]
    F = []
    for (a, n), (b, m) in zip(rings, rings[1:]):
        for s in range(seg):
            t = (s + 1) % seg
            if n > 1 and m > 1:
                F += [(a + s, a + t, b + t), (a + s, b + t, b + s)]
            elif n > 1:
                F.append((a + s, a + t, b))
            elif m > 1:
                F.append((a, b + t, b + s))
    return np.array(V, float), np.array(F, int)


def islands(n, F):
    """Number of the connected part for every point."""
    label = np.arange(n)
    F = np.asarray(F)
    while True:
        low = label[F].min(1)
        new = label.copy()
        for c in range(F.shape[1]):
            np.minimum.at(new, F[:, c], low)
        new = new[new]
        if (new == label).all():
            return label
        label = new


def triangles(faces):
    out = []
    for F in faces:
        if F.shape[1] == 3:
            out.append(F)
        else:
            out.append(np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]]))
    return np.concatenate(out)


def fill_mesh(me, V, faces):
    V = np.asarray(V, np.float32)
    counts = np.concatenate([np.full(len(F), F.shape[1], np.int32) for F in faces])
    loops = np.concatenate([np.asarray(F, np.int32).ravel() for F in faces])
    me.vertices.add(len(V))
    me.vertices.foreach_set("co", V.ravel())
    me.loops.add(len(loops))
    me.loops.foreach_set("vertex_index", loops)
    me.polygons.add(len(counts))
    me.polygons.foreach_set("loop_start", np.concatenate([[0], np.cumsum(counts)[:-1]]).astype(np.int32))
    me.update(calc_edges=True)


def read_mesh(me):
    V = np.zeros(len(me.vertices) * 3)
    me.vertices.foreach_get("co", V)
    me.calc_loop_triangles()
    T = np.zeros(len(me.loop_triangles) * 3, np.int32)
    me.loop_triangles.foreach_get("vertices", T)
    return V.reshape(-1, 3), T.reshape(-1, 3)


def evaluated(obj):
    graph = bpy.context.evaluated_depsgraph_get()
    done = obj.evaluated_get(graph)
    me = done.to_mesh()
    V, T = read_mesh(me)
    N = np.zeros(len(V) * 3)
    me.vertices.foreach_get("normal", N)
    done.to_mesh_clear()
    return V, T, N.reshape(-1, 3)


def replace_by_result(obj):
    graph = bpy.context.evaluated_depsgraph_get()
    me = bpy.data.meshes.new_from_object(obj.evaluated_get(graph))
    old = obj.data
    obj.modifiers.clear()
    obj.data = me
    bpy.data.meshes.remove(old)


def curvature(V, tris, N):
    """How far each point stands out from its neighbours, per cm of distance: above 0 on edges, below 0 in hollows."""
    e = np.concatenate([tris[:, [0, 1]], tris[:, [1, 2]], tris[:, [2, 0]]])
    n = len(V)
    a, b = np.concatenate([e[:, 0], e[:, 1]]), np.concatenate([e[:, 1], e[:, 0]])
    w = np.bincount(a, minlength=n).astype(float)
    w[w == 0] = 1
    mean = np.stack([np.bincount(a, V[b, c], n) / w for c in range(3)], -1)
    far = np.bincount(a, np.linalg.norm(V[a] - V[b], axis=1), n) / w
    k = ((V - mean) * N).sum(1) / np.maximum(far, 1e-3)
    return 0.5 * k + 0.5 * np.bincount(a, k[b], n) / w


def nearest(V, tris, col, points):
    """Paint of the closest point of the rich piece for each given point."""
    from mathutils.kdtree import KDTree
    step = max(1, len(V) // 60000)
    ids = np.arange(0, len(V), step)
    tree = KDTree(len(ids))
    for i in ids:
        tree.insert(V[i], int(i))
    tree.balance()
    paint = np.zeros((len(V), 4))
    paint[tris.reshape(-1)] = col
    return np.array([paint[tree.find(p)[1]] for p in points])


def box_uvs(me, V, tris, slots, part, mats):
    """1 per metre from the side that a face looks to most; grained things run along their longest side."""
    P = V[tris]
    n = np.cross(P[:, 1] - P[:, 0], P[:, 2] - P[:, 0])
    axis = np.abs(n).argmax(1)
    uv = np.zeros((len(tris), 3, 2))
    pairs = {0: (1, 2), 1: (0, 2), 2: (0, 1)}
    for a, (u, w) in pairs.items():
        hit = axis == a
        uv[hit, :, 0], uv[hit, :, 1] = P[hit][:, :, u] / 100, P[hit][:, :, w] / 100
    grained = np.isin(slots, [i for i, m in enumerate(mats) if m in kc.GRAINED])
    if grained.any():
        for p in np.unique(part[grained]):
            hit = grained & (part == p)
            span = np.ptp(P[hit].reshape(-1, 3), axis=0)
            g = int(span.argmax())
            for a in range(3):
                h = hit & (axis == a)
                u, w = [x for x in range(3) if x != g] if a == g else (next(x for x in range(3) if x not in (a, g)), g)
                uv[h, :, 0], uv[h, :, 1] = P[h][:, :, u] / 100 + p * 7.3, P[h][:, :, w] / 100 + p * 3.1
    lay = me.uv_layers.new(name="UVMap")
    lay.uv.foreach_set("vector", uv.ravel().astype(np.float32))


def soft_shadow(obj, tile, sides, pivot, samples, reach):
    """Open sky seen from every point, 0..1, with the neighbours and the floor there."""
    scene = bpy.context.scene
    extra = []
    ways = [(400, 0), (-400, 0), (0, 400), (0, -400)] if tile else ([(0, 400), (0, -400)] if sides else [])
    for x, y in ways:
        o = bpy.data.objects.new("next", obj.data)
        o.location = (x, y, 0)
        scene.collection.objects.link(o)
        extra.append(o)
    if pivot == "Base":
        me = bpy.data.meshes.new("ground")
        fill_mesh(me, [(-900, -900, 0), (900, -900, 0), (900, 900, 0), (-900, 900, 0)], [np.array([[0, 1, 2, 3]])])
        o = bpy.data.objects.new("ground", me)
        scene.collection.objects.link(o)
        extra.append(o)
    me = obj.data
    attr = me.color_attributes.new("AO", "FLOAT_COLOR", "POINT")
    me.color_attributes.active_color = attr
    if scene.world is None:
        scene.world = bpy.data.worlds.new("Sky")
    scene.world.light_settings.distance = reach
    scene.render.engine = "CYCLES"
    scene.cycles.device, scene.cycles.samples = "CPU", samples
    scene.render.threads_mode, scene.render.threads = "FIXED", 8
    scene.render.bake.use_selected_to_active = False
    scene.render.bake.target = "VERTEX_COLORS"
    others = [o for o in scene.objects if o.type == "MESH" and o is not obj and o not in extra]
    for o in others:
        o.hide_render = True
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.bake(type="AO")
    out = np.zeros(len(me.vertices) * 4, np.float32)
    me.color_attributes["AO"].data.foreach_get("color", out)
    me.color_attributes.remove(me.color_attributes["AO"])
    for o in others:
        o.hide_render = False
    for o in extra:
        data = o.data
        bpy.data.objects.remove(o)
        if data is not me:
            bpy.data.meshes.remove(data)
    scene.render.bake.target = "IMAGE_TEXTURES"
    ao = out.reshape(-1, 4)[:, 0].astype(float)
    # A little smoothing takes the grain out.
    V, T = read_mesh(me)
    e = np.concatenate([T[:, [0, 1]], T[:, [1, 2]], T[:, [2, 0]]])
    a, b = np.concatenate([e[:, 0], e[:, 1]]), np.concatenate([e[:, 1], e[:, 0]])
    w = np.maximum(np.bincount(a, minlength=len(ao)), 1)
    return 0.5 * ao + 0.5 * np.bincount(a, ao[b], len(ao)) / w


# ---------------------------------------------------------------- Pictures

def bake_target(img):
    mat = bpy.data.materials.new("bake to")
    if mat.node_tree is None:
        mat.use_nodes = True
    node = mat.node_tree.nodes.new("ShaderNodeTexImage")
    node.image = img
    mat.node_tree.nodes.active = node
    return mat


def bake_source(alpha):
    name = "bake from " + ("A" if alpha else "RGB")
    mat = bpy.data.materials.get(name)
    if mat:
        return mat
    mat = bpy.data.materials.new(name)
    if mat.node_tree is None:
        mat.use_nodes = True
    t = mat.node_tree
    t.nodes.clear()
    a = t.nodes.new("ShaderNodeAttribute")
    a.attribute_name = "RawPaint"
    e = t.nodes.new("ShaderNodeEmission")
    o = t.nodes.new("ShaderNodeOutputMaterial")
    t.links.new(a.outputs["Alpha" if alpha else "Color"], e.inputs[0])
    t.links.new(e.outputs[0], o.inputs[0])
    return mat


def shrink(a):
    return (a[0::2, 0::2] + a[1::2, 0::2] + a[0::2, 1::2] + a[1::2, 1::2]) / 4


def save_png(a, path, alpha):
    """Writes numbers as they are, 8 bits, no colour management. Blender's rows start at the bottom."""
    import struct
    d = (np.clip(a[::-1, :, :4 if alpha else 3], 0, 1) * 255 + 0.5).astype(np.uint8)
    h, w, c = d.shape
    # Each row as the difference to the one above: packs smooth pictures well.
    up = d.copy()
    up[1:] = d[1:] - d[:-1]
    raw = np.concatenate([np.full((h, 1), 2, np.uint8), up.reshape(h, -1)], 1).tobytes()
    chunk = lambda kind, data: struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6 if alpha else 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def read_looks():
    """Colours of worn edges and growth, out of ue_surfaces.py, which cannot be imported here."""
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "ue_surfaces.py")
    with open(path, encoding="utf-8") as f:
        text = f.read()
    a = text.index("LOOKS = {")
    b = text.index("\n}\n", a) + 2
    space = {"dict": dict}
    exec(text[a:b], {"__builtins__": {}, "dict": dict}, space)
    return space["LOOKS"]


LOOKS = None


def preview(name):
    """Slot material for our own pictures: the game's reading of the paint, with a grain in place of its textures."""
    global LOOKS
    mat = bpy.data.materials.get(name)
    if mat:
        return mat
    if LOOKS is None:
        LOOKS = read_looks()
    tint, rough, metal, glow = kc.MATS[name]
    look = LOOKS.get(name, {})
    mat = bpy.data.materials.new(name)
    if mat.node_tree is None:
        mat.use_nodes = True
    t = mat.node_tree
    t.nodes.clear()
    def N(kind, **values):
        made = t.nodes.new(kind)
        for key, value in values.items():
            setattr(made, key, value)
        return made
    out, bsdf = N("ShaderNodeOutputMaterial"), N("ShaderNodeBsdfPrincipled")
    t.links.new(bsdf.outputs[0], out.inputs[0])

    def math_(op, a, b=None, clamp=False):
        n = N("ShaderNodeMath", operation=op, use_clamp=clamp)
        for i, x in enumerate((a, b)):
            if x is None:
                continue
            if isinstance(x, (int, float)):
                n.inputs[i].default_value = x
            else:
                t.links.new(x, n.inputs[i])
        return n.outputs[0]

    def blend(a, b, f):
        n = N("ShaderNodeMix", data_type="RGBA")
        for i, x in ((6, a), (7, b), (0, f)):
            if x is None:
                continue
            if isinstance(x, tuple):
                n.inputs[i].default_value = (*x, 1)
            elif isinstance(x, (int, float)):
                n.inputs[i].default_value = x
            else:
                t.links.new(x, n.inputs[i])
        return n.outputs[2]
    attr = N("ShaderNodeVertexColor", layer_name="Col")
    raw = N("ShaderNodeGamma")                                # back to the numbers that the game reads
    raw.inputs[1].default_value = 1 / 2.2
    t.links.new(attr.outputs[0], raw.inputs[0])
    rgb = N("ShaderNodeSeparateColor")
    t.links.new(raw.outputs[0], rgb.inputs[0])
    R, G, B = rgb.outputs
    worn = math_("SUBTRACT", 1.0, math_("DIVIDE", G, math_("MAXIMUM", R, 0.02)), True)
    grown = math_("SUBTRACT", 1.0, math_("DIVIDE", B, math_("MAXIMUM", R, 0.02)), True)
    geo = N("ShaderNodeNewGeometry")
    grain = N("ShaderNodeTexNoise")
    grain.inputs["Scale"].default_value, grain.inputs["Detail"].default_value = 0.11, 6
    t.links.new(geo.outputs["Position"], grain.inputs["Vector"])
    broad = N("ShaderNodeTexNoise")
    broad.inputs["Scale"].default_value = 0.012
    t.links.new(geo.outputs["Position"], broad.inputs["Vector"])
    own = math_("MULTIPLY", math_("SUBTRACT", math_("FRACT", math_("MULTIPLY", attr.outputs[1], 5.13)), 0.5), 2 * look.get("Vary", 0.12))
    tone = math_("ADD", 0.62, math_("MULTIPLY", broad.outputs[0], 0.5))
    tone = math_("ADD", tone, math_("MULTIPLY", math_("SUBTRACT", grain.outputs[0], 0.5), 0.9))
    tone = math_("MULTIPLY", tone, math_("ADD", 1.0, own))
    dark = N("ShaderNodeVectorMath", operation="SCALE")
    dark.inputs[0].default_value = tint
    t.links.new(tone, dark.inputs["Scale"])
    base = dark.outputs[0]
    wc, wa = look.get("Wear", ((0.3, 0.3, 0.3), 0.0))
    w = math_("MULTIPLY", math_("MULTIPLY", math_("SUBTRACT", math_("MULTIPLY", worn, math_("ADD", 0.6, grain.outputs[0])), 0.25), 3.0, True), wa)
    base = blend(base, wc, math_("MINIMUM", w, 1.0))
    cc, ca = look.get("Cover", ((0.1, 0.1, 0.1), 0.0))
    g = math_("MULTIPLY", math_("MULTIPLY", math_("SUBTRACT", math_("ADD", grown, math_("MULTIPLY", math_("SUBTRACT", grain.outputs[0], 0.5), 0.8)), 0.30), 3.0, True), ca)
    base = blend(base, cc, math_("MINIMUM", g, 1.0))
    shade = math_("POWER", R, 1.35)
    fin = N("ShaderNodeVectorMath", operation="SCALE")
    t.links.new(base, fin.inputs[0])
    t.links.new(shade, fin.inputs["Scale"])
    t.links.new(fin.outputs[0], bsdf.inputs["Base Color"])
    t.links.new(fin.outputs[0], bsdf.inputs["Emission Color"])
    bsdf.inputs["Emission Strength"].default_value = min(glow, 1.4)
    t.links.new(math_("MULTIPLY", metal, math_("SUBTRACT", 1.0, g)), bsdf.inputs["Metallic"])
    bsdf.inputs["Roughness"].default_value = max(0.3, rough)
    bump = N("ShaderNodeBump")
    bump.inputs["Strength"].default_value, bump.inputs["Distance"].default_value = 0.35, 1.0
    t.links.new(grain.outputs[0], bump.inputs["Height"])
    t.links.new(bump.outputs[0], bsdf.inputs["Normal"])
    if name in ("Veil", "Glow", "Glass", "Water"):
        bsdf.inputs["Alpha"].default_value = 0.6
    mat.diffuse_color = (*tint, 1)
    return mat


def clear_extras():
    for o in [o for o in bpy.context.scene.objects if o.type != "MESH"]:
        bpy.data.objects.remove(o)


def shot(objs, path, yaw, pitch, width=520, height=430, samples=20, span=None, warm=None):
    """One picture of some objects, seen from the side of the game camera or any other."""
    scene = bpy.context.scene
    clear_extras()
    kc.setup_render(width, height, samples)
    scene.cycles.use_denoising = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (0.10, 0.16, 0.20, 1)
    scene.world.node_tree.nodes["Background"].inputs[1].default_value = 0.9
    for o in scene.objects:
        o.hide_render = o not in objs
    pts = np.concatenate([(np.array(o.matrix_world)[:3, :3] @ np.array([c[:] for c in o.bound_box]).T).T + np.array(o.matrix_world)[:3, 3] for o in objs])
    _, right, up, away = kc.ortho_camera(yaw, pitch, 100)
    xs, ys = pts @ np.array(right), pts @ np.array(up)
    cam = scene.camera
    mid = right * float((xs.max() + xs.min()) / 2) + up * float((ys.max() + ys.min()) / 2)
    cam.location = mid + away * 5000
    cam.data.ortho_scale = span or 1.06 * max(np.ptp(xs), np.ptp(ys) * width / height)
    kc.add_sun(-(away * 0.45 + up * 1.0 - right * 1.25), 7.5, (1.0, 0.86, 0.66), 3)
    kc.add_sun(-(right * 1.2 + up * 0.35 + away * 0.3), 1.6, (0.45, 0.75, 1.0), 12)
    for at, power, reach, colour in warm or ():
        lamp = bpy.data.lights.new("Lamp", "POINT")
        lamp.energy, lamp.shadow_soft_size, lamp.color = power, reach, colour
        o = bpy.data.objects.new("Lamp", lamp)
        o.location = at
        scene.collection.objects.link(o)
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    for o in scene.objects:
        o.hide_render = False


def montage(files, labels, path, columns):
    """Puts small pictures into one sheet, with their names."""
    ims = []
    for f in files:
        img = bpy.data.images.load(f)
        w, h = img.size
        a = np.zeros(w * h * 4, np.float32)
        img.pixels.foreach_get(a)
        ims.append(a.reshape(h, w, 4))
        bpy.data.images.remove(img)
    h, w = ims[0].shape[:2]
    rows = math.ceil(len(ims) / columns)
    out = np.zeros((rows * h, columns * w, 4), np.float32)
    out[..., 3] = 1
    for i, a in enumerate(ims):
        r, c = rows - 1 - i // columns, i % columns
        out[r * h:r * h + h, c * w:c * w + w] = a
    save_png(out, path, False)
