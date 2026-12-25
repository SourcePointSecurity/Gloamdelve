"""The Rootwell: roots as thick as houses go down into dark wells to drink.

Shape language: everything grips, bends and goes down. Dark bark with long cracked plates, pale cut wood with rings, bare hair roots, black water.
No leaf and no green growth (that is the Kelp Gardens). The light is pale: buds. What people left is slate well masonry and brass that measures depth.
"""
import math
import random

import numpy as np

import kit_hd_core as hc
import kit_hd_halls as halls
from art4b_lands import SC, RX, RY, RZ, T, TAU, Roots, Vector, aim, cells, curve, facets, fbm, lerp, mix, piece, pn, polar, sm, wander
from art4b_salt import lamp
from kit_hd_parts import chain, gauge, wheel

PIECES = {}
add = lambda name, mat="Wood", light=4000, **kw: piece(PIECES, name, mat, light, **kw)


# ---------------------------------------------------------------- Shared

def soil_skin(big=1.0, seed=5.0):
    def fn(V, N):
        f1, f2, who, _ = cells(V, 9.0, seed)
        clod = np.sqrt(np.clip(1 - (f1 / 7.2) ** 2, 0, 1)) * (who[:, 0] > 0.45)
        return big * (1.3 * fbm(V, 26, seed + 1, 3) + 1.5 * clod + 0.5 * fbm(V, 5, seed + 2, 2) - 0.6)
    return fn


def soil(h, balls, voxel=2.2, big=1.0, clip=None, seed=5.0, shade=1.0):
    def make(inner):
        for x, y, z, a, b, c in balls:
            inner.k.ball((a, b, c), (x, y, z), 20, 12)
    return h.grown(make, voxel, soil_skin(big, seed), "Silt", 2, shade, 0.0, clip=clip)


def boulder(h, at, size, seed=1.0, mat="Slate", voxel=2.0, cover=0.2, M=None):
    def make(inner):
        inner.k.ball(size, at, 26, 16)
    return h.grown(make, voxel, lambda V, N: max(size) * (0.075 * pn(V, max(size) * 0.40, seed) + 0.045 * np.abs(pn(V, max(size) * 0.22, seed + 3))) + 1.5 * fbm(V, 14, seed + 1, 4) - 2.0 * hc.cracks(V, 46, seed + 2, 2.2, 0.5), mat, 2, 1.0, lambda P: cover + 0.5 * sm(0.0, 0.4, pn(P, 30, seed)) * cover * 2, M=M)


def hair(h, at, count, reach, down=1.0, r=0.8, seed=1, spread=0.5, mat="Linen", shade=0.8):
    """Bare threads that hang from a place."""
    rng = np.random.default_rng(seed)
    for i in range(count):
        d = np.array([rng.normal() * spread, rng.normal() * spread, -down])
        L = reach * rng.uniform(0.45, 1.1)
        a = np.array(at, float) + rng.normal(size=3) * np.array([1, 1, 0.3]) * r * 3
        pts = [a, a + d * L * 0.4 + rng.normal(size=3) * L * 0.06, a + d * L * 0.75 + rng.normal(size=3) * L * 0.09, a + np.array([d[0] * 0.8, d[1] * 0.8, d[2]]) * L]
        h.tube(np.array([tuple(p) for p in curve(pts, 14)]), [r, r * 0.7, r * 0.25], 6, mat, 0.08, 5, shade=shade * rng.uniform(0.8, 1.0), seed=i)


def rings(h, M, r, thick=4.0, seed=1.0, mat="Bone", cover=0.15, bark=True):
    """A sawn end, facing local +Z: rings of the years, a crack from the heart."""
    m = np.array(M)

    def fn(U, V):
        rho, a = np.hypot(U, V), np.arctan2(V, U)
        P = np.stack([U, V], -1)
        R = r * (1 + 0.05 * np.sin(3 * a + seed) + 0.03 * np.sin(7 * a + seed))
        q = rho / R
        w = rho + 2.4 * pn(P, r * 0.7, seed)
        H = 0.15 * np.sin(w * TAU / np.clip(r * 0.085, 1.7, 4)) + 0.25 * fbm(P, 5, seed + 1) - 2.6 * sm(1.4 + 2.0 * q, 0.2, np.abs(np.abs(((a - seed + math.pi) % TAU) - math.pi) * rho)) * (q < 0.85) - 1.2 * sm(1.2, 0.2, np.abs(np.abs(((a - seed - 2.3 + math.pi) % TAU) - math.pi) * rho)) * (q < 0.6)
        return dict(h=H, keep=q < 1.0, shade=0.80 + 0.2 * np.sin(w * TAU / np.clip(r * 0.17, 3.4, 8)) * 0.5 + 0.1 * (q < 0.5), cover=cover * sm(0.0, 0.5, pn(P, r * 0.6, seed + 4)), part=0.37)
    n = len(h.V)
    res = max(0.8, r / 34)
    h.field("z", -r * 1.1, r * 1.1, -r * 1.1, r * 1.1, res, fn, mat, skirt=None)
    for i in range(n, len(h.V)):
        h.V[i] = h.V[i] @ m[:3, :3].T + m[:3, 3]


def bud(h, at, s=1.0, way=(0, 0, 1), open_=0.0, seed=1, petals=6, stalk=0.0):
    """A pale bud: petals like thin shell, light between them. open_ 0..1."""
    M = aim(Vector(way), at) @ RZ(seed * 40)
    m = np.array(M)
    k = h.k
    top = 25.5 - 11 * open_                                    # shut: a glow between the tips of the petals; open: a crown of threads with lit heads
    k.lathe([(0, 2 * s), (3.6 * s, 4 * s), (4.6 * s, 8 * s), (3.4 * s, (top - 5) * s), (2.0 * s, (top - 1) * s), (0, top * s)], 22, M=M, mat="Amber", ang=80)
    for i in range(11 if open_ > 0.2 else 0):
        a, q = 137.5 * i, (3.5 + 6.5 * ((i * 0.618) % 1)) * (0.5 + 0.6 * open_)
        tip = polar(q * s, a, (15 + 6 * math.sin(i * 1.9)) * s)
        k.sweep(curve([M @ Vector(polar(1.5 * s, a, 5 * s)), M @ Vector(polar(q * 0.6 * s, a, 11 * s)), M @ Vector(tip)], 8), 0.38 * s, 6, mat="Shell")
        k.ball(2.6 * s, M @ Vector(tip), 10, 7, mat="Amber")
    for layer in range(2):
        for i in range(petals):
            a0 = TAU * (i + 0.5 * layer) / petals

            def fn(U, V, a0=a0, layer=layer):
                w = 0.98 * np.sin(np.pi * np.clip(0.10 + 0.88 * V, 0, 1)) ** 0.7
                a = a0 + (U - 0.5) * w * TAU / petals * 1.45
                R = s * (3 + (8.6 + layer * 1.4) * np.sin(np.pi * np.clip(0.06 + V * (0.86 - 0.42 * open_), 0, 1)) + open_ * 21 * V ** 1.7 * (0.7 + 0.3 * layer))
                z = s * (1 + 29 * V * (1 - 0.42 * open_ * V) - 1.2 * layer)
                R = R - s * 1.5 * (np.abs(U - 0.5) * 2) ** 2 * (1 - 2 * open_)
                return np.stack([R * np.cos(a), R * np.sin(a), z], -1) @ m[:3, :3].T + m[:3, 3]
            h.cloth(fn, 12, 18, "Shell", 0.55 * s, np.tile((0.62 + 0.38 * np.linspace(0, 1, 19))[None, :].repeat(13, 0).reshape(-1), 2), seed + i, 0.10 * s)
    for i in range(5):                                         # cup of dark scales
        a = 72 * i
        k.sweep(curve([M @ Vector(polar(1.5 * s, a, -3 * s)), M @ Vector(polar(7.4 * s, a, 1 * s)), M @ Vector(polar((10.4 + 4 * open_) * s, a, 8 * s)), M @ Vector(polar((9.4 + 8 * open_) * s, a, 14 * s))], 10), [3.2 * s, 2.8 * s, 1.8 * s, 0.4 * s], 8, flat=1.0, mat="Wood", sh=0.9)


# ---------------------------------------------------------------- Floors

HUMP = 70.0                                                    # roots cross the rim of every tile here, with radius RIM
RIM = 11.0


def way(points, n=70):
    P = np.array([tuple(p) for p in curve([(x, y, 0) for x, y in points], n)])[:, :2]
    s = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))])
    return P, s


def rootmap(U, V, paths, still, top=1.9, seed=1.0, dive=0.12):
    """Roots half sunk in a floor. paths: (points, radii). Returns (height, inside 0..1, shade)."""
    H = np.full(U.shape, -40.0)
    Sh = np.ones(U.shape)
    for i, (points, radii) in enumerate(paths):
        P, s = way(points)
        R = np.interp(np.linspace(0, 1, len(P)), np.linspace(0, 1, len(radii)), radii)
        d2 = np.full(U.shape, 1e9)
        k = np.zeros(U.shape, int)
        for j, p in enumerate(P):
            q = (U - p[0]) ** 2 + (V - p[1]) ** 2
            near = q < d2
            d2 = np.where(near, q, d2)
            k = np.where(near, j, k)
        tan = np.gradient(P, axis=0)
        tan /= np.maximum(np.linalg.norm(tan, axis=1, keepdims=True), 1e-9)
        lat = -(U - P[k, 0]) * tan[k, 1] + (V - P[k, 1]) * tan[k, 0]
        along = s[k] + (U - P[k, 0]) * tan[k, 0] + (V - P[k, 1]) * tan[k, 1]
        r = R[k]
        r = r * (1 + 0.16 * pn(np.stack([along, 0 * U + i * 30.0], -1), 34, seed + i) * still)
        cap = np.sqrt(np.clip(r * r - d2, 0, None))
        z = top - r * 0.92 + cap + (r - RIM) * np.where(r < RIM, dive, 0.12)
        wide = np.clip(r * 0.36, 2.2, 6)
        Q = np.stack([lat / wide, along / (wide * 5.5), 0 * U + i * 9.0], -1)
        Q = Q + 0.3 * np.stack([pn(Q, 0.7, 5), pn(Q, 0.7, 6), 0 * U], -1)
        f1, f2, who, _ = cells(Q, 1.0, 11 + i)
        bark = sm(0.03, 0.30, f2 - f1)
        z = np.where(d2 < r * r, z + still * np.clip(r * 0.10, 0.3, 1.1) * ((bark - 0.75) + 0.35 * pn(Q, 0.4, 7)), -40)
        take = z > H
        H = np.where(take, z, H)
        Sh = np.where(take, 0.72 + 0.28 * bark * still + 0.28 * (1 - still), Sh)
    return H, Sh


def edge_calm(U, V, reach):
    return sm(0, reach, 200 - np.maximum(np.abs(U), np.abs(V)))


E = {(a, s): p for (a, s), p in {("E", 1): (200, HUMP), ("E", -1): (200, -HUMP), ("W", 1): (-200, HUMP), ("W", -1): (-200, -HUMP), ("N", 1): (HUMP, 200), ("N", -1): (-HUMP, 200), ("S", 1): (HUMP, -200), ("S", -1): (-HUMP, -200)}.items()}
INWARD = {"E": (-1, 0), "W": (1, 0), "N": (0, -1), "S": (0, 1)}


def link(a, b, *mid, r=(RIM, 13, RIM)):
    """From one place on the rim to another; both ends square to it."""
    p, q = E[a], E[b]
    d, e = INWARD[a[0]], INWARD[b[0]]
    return [(p[0] - d[0] * 30, p[1] - d[1] * 30), p, (p[0] + d[0] * 34, p[1] + d[1] * 34), *mid, (q[0] + e[0] * 34, q[1] + e[1] * 34), q, (q[0] - e[0] * 30, q[1] - e[1] * 30)], [RIM, RIM, *r, RIM, RIM]


def stub(a, *mid, r=(9, 5, 1.5)):
    p, d = E[a], INWARD[a[0]]
    return [(p[0] - d[0] * 30, p[1] - d[1] * 30), p, (p[0] + d[0] * 34, p[1] + d[1] * 34), *mid], [RIM, RIM, *r]


def earth(U, V, seed, still):
    P = np.stack([U, V], -1)
    f1, f2, who, _ = cells(P, 26, seed, True)
    clods = np.sqrt(np.clip(1 - (f1 / 17) ** 2, 0, 1)) * (who[..., 0] > 0.72)
    return -2.0 + still * (0.9 * fbm(P, 60, seed + 1, 3) + 0.35 * fbm(P, 9, seed + 2, 3) + 0.7 * clods) - 0.9 * hc.cracks(P, 70, seed + 3, 2.6, 0.4) * still, P


def root_floor(h, paths, seed, small=(), base=None, low=-8.6, dive=0.12, dry=False):
    """Earth with roots in it. small: thin ones on top. base(U, V, P, H, still) may change the earth. dive: how fast a root goes under when it gets thin."""
    def tone(P, S, far):                                       # damp and dry places, the same everywhere along the rim
        return 0.92 - far * (0.26 * sm(-0.15, 0.4, pn(P, 95, seed + 31)) - (0.34 * sm(1.0, 0.78, np.hypot((P[..., 0] + 6) / 104, (P[..., 1] + 12) / 84) + 0.20 * pn(P, 60, 4)) - 0.55 * sm(-3.4, -4.8, S) if dry else 0))

    def fn(U, V):
        near, far = edge_calm(U, V, 14), edge_calm(U, V, 60)
        S, P = earth(U, V, seed, near)
        if base:
            S = base(U, V, P, S, far)
        R, Sh = rootmap(U, V, paths, near, seed=seed, dive=dive)
        R2, Sh2 = rootmap(U, V, small, near, 1.0, seed + 20, 0.0 if dive > 0.2 else 0.12) if small else (R * 0 - 40, Sh)
        Sh = np.where(R2 > R, Sh2, Sh)
        R = np.maximum(R, R2)
        wood = R > S
        bank = 0.9 * np.exp(-np.clip(S - R, 0, 30) / 3.0)     # earth lies up against the root
        H = np.where(wood, R, S + np.where(R > -30, bank, 0))
        return dict(h=np.minimum(H, 2.7), mat=np.where(wood, h.slot("Wood"), h.slot("Silt")), part=np.where(wood, 0.3, 0.0), shade=np.where(wood, Sh, tone(P, S, far) - 0.30 * sm(4, 0, S - R)), cover=np.where(wood, 0.5 * sm(0.1, 0.5, pn(P, 40, 6)), 0))
    return h.field("z", -200, 200, -200, 200, 1.7, fn, "Silt")


def pebbles(h, height, seed, count, mats=("Slate", "Bone", "Slate")):
    halls.loose(h, height, seed, count, (3, 9), mats, 170)


@add("SM_Root_Floor", "Silt", light=4200)
def floor(h):
    """Trodden earth. One root crosses it; the others come in from the next tile, fork and go down."""
    halls.slab_under(h, "Silt")
    paths = [link(("W", -1), ("E", 1), (-104, -36), (-44, -58), (22, -8), (92, 34), r=(12, 8.5, 14, 12)),
             stub(("W", 1), (-122, 92), (-84, 84), (-58, 104), r=(9, 6, 1.5)), stub(("N", -1), (-54, 116), (-22, 86), (-14, 48), r=(9, 6, 1.5)), stub(("N", 1), (86, 126), (126, 112), (150, 84), r=(10, 6, 1.5)),
             stub(("S", 1), (56, -126), (92, -96), (90, -58), r=(9, 7, 1.5)), stub(("S", -1), (-92, -126), (-132, -112), r=(9, 5, 1.5)), stub(("E", -1), (138, -58), (116, -22), r=(8, 5, 1.5))]
    small = [([(-30, -48), (-26, -86), (-2, -112), (0, -140)], [6, 4, 2.4, 1]), ([(18, -10), (30, 26), (62, 40), (70, 78)], [7, 4.5, 3, 1]), ([(-24, 88), (10, 96), (34, 122)], [5, 3, 1]), ([(-90, 84), (-104, 52), (-92, 22), (-112, 4)], [5, 3.4, 2, 1]),
             ([(92, -92), (128, -104), (150, -134)], [5, 3, 1]), ([(-98, -122), (-70, -100), (-62, -84)], [4.4, 3, 1])]
    height = root_floor(h, paths, 3, small, dive=0.34)
    for i, (x, y, a, w) in enumerate(((-136, -4, 14, 34), (132, 6, -20, 17))):        # a street was here once
        flag(h, height, x, y, a, w, i + 3)
    pebbles(h, height, 4, 18)


def flag(h, height, x, y, a, w, seed, shade=0.62):
    """A broken paving stone, sunk so far that only its face shows."""
    q = np.array([w, w * 0.8, 5])
    h.stone(-q / 2, q / 2, 1.8, r=2.2, rough=0.6, bites=2, corners=4, split=0.6, skip=("-z",), seed=seed, mat="Slate", crack=0.5, cover=0.75, shade=shade, M=T(x, y, float(height(np.array(x), np.array(y))) - 2.3 + 0.4 * (seed % 2)) @ RZ(a) @ RX(1.6 * (-1) ** seed))


@add("SM_Root_Floor2", "Silt", light=4200)
def floor2(h):
    """The quieter second floor: hardly a root, dried mud that has cracked and curled, broken paving under it, hair roots."""
    halls.slab_under(h, "Silt")
    paths = [stub(("W", -1), (-132, -84), (-104, -110), r=(8, 5, 1.5)), stub(("W", 1), (-128, 60), (-96, 74), (-78, 60), r=(9, 5, 1.5)), stub(("N", -1), (-74, 134), (-104, 122), r=(8, 5, 1.5)), stub(("N", 1), (66, 126), (40, 104), (36, 76), r=(9, 6, 1.5)),
             stub(("S", 1), (74, -134), (104, -124), r=(8, 5, 1.5)), stub(("S", -1), (-62, -130), (-30, -118), (-18, -96), r=(9, 5, 1.5)), stub(("E", 1), (134, 76), (112, 104), r=(8, 5, 1.5)), stub(("E", -1), (130, -64), (98, -56), (82, -76), r=(9, 5, 1.5))]
    small = [([(-78, 60), (-50, 66), (-30, 50)], [3, 2, 0.8]), ([(36, 80), (58, 58), (52, 34)], [3.4, 2, 0.8]), ([(-104, -106), (-88, -132), (-96, -150)], [3, 2, 0.8]), ([(84, -72), (56, -84), (48, -108)], [3, 2, 0.8])]

    def base(U, V, P, S, far):
        # a puddle that dried: plates with their rims turned up
        q = np.hypot((U + 6) / 104, (V + 12) / 84) + 0.20 * pn(P, 60, 4)
        bed = sm(1.0, 0.80, q) * far
        f1, f2, who, _ = cells(P + np.stack([4 * pn(P, 20, 7), 4 * pn(P, 20, 8)], -1), 31, 12, True)
        d = f2 - f1
        plates = -2.7 + 2.3 * np.exp(-((d - 4.6) / 3.6) ** 2) - 2.6 * sm(3.4, 0.8, d) + 0.7 * (who[..., 0] - 0.5) + 0.25 * fbm(P, 7, 3, 2)
        return mix(S, plates, bed)
    height = root_floor(h, paths, 13, small, base, dive=0.34, dry=True)
    for i, (x, y, a, w) in enumerate(((-132, 14, 8, 44), (-104, -28, 31, 24), (118, 14, -14, 38), (8, 128, 40, 26))):
        flag(h, height, x, y, a, w, i + 11)
    rng = np.random.default_rng(8)
    for i in range(12):                                        # threads that lie on the ground
        x, y = rng.uniform(-150, 150, 2)
        a, L = rng.uniform(0, TAU), rng.uniform(16, 34)
        pts = []
        for t in (0, 0.35, 0.7, 1.0):
            px, py = x + L * t * math.cos(a + 1.2 * t), y + L * t * math.sin(a + 1.2 * t)
            pts.append((px, py, float(height(np.array(px), np.array(py))) + (0.5 if 0 < t < 1 else -0.8)))
        h.tube(np.array([tuple(p) for p in curve(pts, 14)]), [1.3, 1.0, 0.3], 7, "Linen", 0.1, 5, seed=i, shade=0.62, drop=True)
    pebbles(h, height, 14, 26)


@add("SM_Root_FloorAlt", light=5000)
def floor_alt(h):
    """A net of roots over dark water. SM_Root_FloorAlt_Water belongs under it."""
    h.k.box((400, 400, 4), (0, 0, -18), c=0, sh=0.3, mat="Silt", part=0.0)
    paths = [link(("W", 1), ("E", -1), (-84, 40), (20, -6), (104, -64), r=(14, 17, 14)), link(("W", -1), ("N", -1), (-122, -34), (-104, 40), (-78, 112)), link(("S", -1), ("E", 1), (-52, -110), (20, -60), (100, 34), r=(13, 15, 14)), link(("S", 1), ("N", 1), (88, -110), (70, 0), (64, 100), r=(12, 14, 12)),
             ([(-84, 40), (-30, 96), (30, 110), (64, 100)], [9, 8, 9]), ([(-110, 0), (-60, -30), (-52, -110)], [8, 7, 9]), ([(100, 34), (130, 90), (120, 140), (64, 150)], [9, 8, 8]), ([(20, -6), (-10, 40), (-30, 96)], [9, 7, 7]), ([(-150, -84), (-110, -130), (-66, -150)], [8, 8, 8]), ([(104, -64), (130, -120), (84, -150)], [9, 8, 8])]

    def base(U, V, P, S, far):
        a = (np.abs(U) ** 3.2 + np.abs(V) ** 3.2) ** (1 / 3.2)      # a bank with round corners that wanders, not a square
        d = 200 - a - 24 - (20 * pn(P, 70, 7) + 7 * pn(P, 22, 8)) * sm(0, 24, 200 - np.maximum(np.abs(U), np.abs(V)))
        return mix(S, -15.5 + 1.2 * pn(P, 20, 3), sm(0, 13, d))
    height = root_floor(h, paths, 6, (), base)
    rng = np.random.default_rng(3)
    for i in range(14):                                        # threads that reach into the water
        x, y = rng.uniform(-130, 130, 2)
        z = float(height(np.array(x), np.array(y)))
        if z > -2:
            a = rng.uniform(0, TAU)
            pts = [(x, y, z - 0.6), (x + 12 * math.cos(a), y + 12 * math.sin(a), 0.6), (x + 26 * math.cos(a + 0.4), y + 26 * math.sin(a + 0.4), -6), (x + 34 * math.cos(a + 0.8), y + 34 * math.sin(a + 0.8), -13)]
            h.tube(np.array([tuple(p) for p in curve(pts, 14)]), [2.2, 1.6, 0.5], 7, "Linen", 0.1, 5, seed=i, shade=0.8)


@add("SM_Root_FloorAlt_Water", "Water", size=(400, 400, 20), pivot="Top", hit="Off", water=True)
def floor_alt_water(h):
    """Dark water for SM_Root_FloorAlt, same origin."""
    h.k.box((392, 392, 0.6), (0, 0, -7.2), c=0, mat="Water")
    h.k.box((2, 2, 1), (0, 0, -19), c=0, mat="Water")


DISCS = [(-152, 10, 37), (-84, -24, 32), (-20, 18, 39), (54, -16, 33), (118, 22, 34), (166, -28, 22), (-104, 42, 17), (-48, -52, 15), (12, -40, 14), (92, 54, 14), (30, 66, 13)]


@add("SM_Root_FloorPath", light=4600)
def floor_path(h):
    """Stepping stones of sawn root, along X, in trodden earth."""
    halls.slab_under(h, "Silt")
    paths = [link(("W", 1), ("N", -1), (-140, 90), (-96, 118)), link(("E", 1), ("N", 1), (138, 98), (96, 130)), link(("W", -1), ("S", -1), (-134, -94), (-92, -126)), link(("E", -1), ("S", 1), (132, -90), (92, -126)), ([(-96, 118), (0, 104), (60, 122), (96, 130)], [8, 7, 8]), ([(-92, -126), (-20, -104), (40, -118), (92, -126)], [8, 7, 8])]
    bone, wood, silt = h.slot("Bone"), h.slot("Wood"), h.slot("Silt")

    def fn(U, V):
        near = edge_calm(U, V, 14)
        S, P = earth(U, V, 8, near)
        S = S - 0.9 * sm(66, 30, np.abs(V)) * near            # worn by feet
        R, Sh = rootmap(U, V, paths, near, seed=9)
        H = np.maximum(S, R)
        slot = np.where(R > S, wood, silt)
        shade = np.where(R > S, Sh, 0.9)
        for i, (x, y, r) in enumerate(DISCS):
            u, v = U - x, V - y
            rho, a = np.hypot(u, v), np.arctan2(v, u)
            q = rho / (r * (1 + 0.05 * np.sin(3 * a + i) + 0.03 * np.sin(8 * a + i * 2)))
            w = rho + 2.2 * pn(P, 26, i)
            tone = np.sin(w * TAU / 3.4)
            crack = sm(1.0 + 1.6 * q, 0.2, np.abs(((a - i * 1.9 + math.pi) % TAU - math.pi) * rho)) * (q < 0.9)
            top = 1.5 - 0.5 * (i % 3) * 0.7 + 0.34 * tone - 2.0 * crack - 0.7 * sm(0.7, 0.0, q) + u * 0.006 * ((i * 7) % 5 - 2) - 1.6 * sm(0.965, 1.0, q)
            on = q < 1
            bark = q > 0.90
            H = np.where(on, np.maximum(H * 0 - 9, top + 0.5 * bark), H - 0.9 * sm(1.14, 1.0, q) * (rho < r * 1.3))
            slot = np.where(on, np.where(bark, wood, bone), slot)
            shade = np.where(on, np.where(bark, 0.85, 0.82 + 0.12 * tone - 0.4 * crack), shade)
        return dict(h=np.minimum(H, 2.7), mat=slot, part=0.0, shade=shade, cover=0.30 * sm(0.0, 0.5, pn(P, 44, 6)) * (slot != silt) * near)
    height = h.field("z", -200, 200, -200, 200, 1.6, fn, "Silt")
    pebbles(h, height, 8, 10)


# ---------------------------------------------------------------- Walls

SEAM = ((5, 96, 10.5), (4, 232, 12.5), (-1, 303, 15.5))        # roots that cross the end of every wall: x, z, radius


def seam_roots(R, seed, mids, top=True):
    """The three that run through all walls. mids: for the lower two a list of (y, dz) on the way."""
    for n, (x, z, r) in enumerate(SEAM):
        if n == 2 and not top:
            continue
        way_ = mids[n] if n < len(mids) else [(-90, -4), (0, 3), (90, -2)]
        pts = [(x, -222, z), (x, -200, z), (x, -178, z)] + [(x + 2.5 * math.sin(y), y, z + dz) for y, dz in way_] + [(x, 178, z), (x, 200, z), (x, 222, z)]
        n_ = 90
        P = np.array([tuple(p) for p in curve(pts, n_)])
        rr = r * (1 + 0.16 * pn(np.stack([P[:, 1], 0 * P[:, 1] + n * 9.0], -1), 60, seed) * sm(0, 40, 200 - np.abs(P[:, 1])))
        R.lines.append(dict(P=P, R=rr, seed=seed + n, seg=20, rough=0.0))


def bank(h, seed, change=None, bed="Silt"):
    """Dark earth behind the roots, with stones in it."""
    h.sill = "Silt"
    h.k.box((6, 400, 308), (-17, 0, 154), c=0, sh=0.4, part=0.0, mat="Silt")

    def fn(U, W):
        P = np.stack([U, W], -1)
        s = sm(0, 26, 200 - np.abs(U))
        f1, f2, who, _ = cells(P, 34, seed, True)
        r = 10 + 8 * who[..., 1]
        stone = (who[..., 0] > 0.60) & (f1 < r) & (s > 0.99)
        H = -5.5 + 5.5 * (1 - W / 320) + s * (3.2 * fbm(P, 60, seed + 1, 3) + 0.9 * fbm(P, 10, seed + 2, 3)) - 1.6 * hc.cracks(P, 80, seed + 3, 3, 0.4) * s
        H = np.where(stone, H + 5.2 * np.sqrt(np.clip(1 - (f1 / r) ** 2, 0, 1)) + 1.0 * facets(P, 13, seed + 4, 0.14), H)
        out = dict(h=H, mat=np.where(stone, h.slot("Slate"), h.slot(bed)), part=np.where(stone, 0.05 + 0.9 * who[..., 2], 0.0), shade=np.where(stone, 1.0, 0.9), cover=np.where(stone, 0.3, 0.0))
        if change:
            change(U, W, out, s)
        return out
    return h.field("x", -200, 200, 0, 304, 2.2, fn, bed, skirt=-14)


def squeeze(V):
    """What stands out of a wall is pressed back softly, instead of being cut flat."""
    V = V.copy()
    x = V[:, 0]
    V[:, 0] = np.where(x > 8, 8 + 11.4 * np.tanh((x - 8) / 11.4), x)
    return V


WALL_CLIP = ((-19.8, -200, -1), (19.7, 200, 319.8))


@add("SM_Root_Wall", light=7200)
def wall(h):
    """Earth held by roots as thick as a man; they come from above and go under the floor."""
    height = bank(h, 3)
    R = Roots(4)
    seam_roots(R, 5, [[(-120, 14), (-40, -20), (40, 16), (120, -10)], [(-110, -22), (-30, 16), (60, -10), (130, 12)]])
    for y0, y1, y2, r in ((-150, -128, -166, 15), (-62, -84, -44, 18), (34, 58, 18, 16), (132, 112, 150, 19)):
        P = R.add([(0, y0, 312), (3, lerp(y0, y1, 0.7), 226), (3, y1, 140), (4, lerp(y1, y2, 0.6), 60), (6, y2, -14)], [r * 1.05, r, r * 0.9, r * 1.05, r * 1.35], amount=8)
        for g in (-1, 1):                                      # it spreads before it goes under
            R.add([(4, y2 + (y1 - y2) * 0.4, 58), (8, y2 + g * 18, 26), (10, y2 + g * 42, 6), (9, y2 + g * 58, -9)], [r * 0.6, r * 0.55, r * 0.4, r * 0.2], amount=3)
        R.forks(P, r, 3, 76, y0, (0.02, 0, -1), 0.42, 1.0, 2)
    h.roots(R, 2.0, 1.15, bend=squeeze, clip=WALL_CLIP, cover=lambda P: 0.55 * sm(0.05, 0.45, pn(P, 44, 3)) + 0.4 * sm(300, 318, P[:, 2]))
    for i, (y, z) in enumerate(((-106, 210), (4, 262), (84, 190), (172, 214), (-20, 110))):
        hair(h, (12, y, z), 9, 60, 1, 0.8, i, 0.22)


def niche_hollow(cy, cz, w, t, deep=11):
    def change(U, W, out, s):
        d = hc.d_arch(U, W, w, t, 0.0, cy)
        d = np.maximum(d, cz - W)
        inside = sm(1.5, -2, d)
        out["h"] = mix(out["h"], -14.0 + 0.6 * pn(np.stack([U, W], -1), 14, 3), inside)
        out["shade"] = out["shade"] * mix(1, 0.72, inside)
    return change


@add("SM_Root_Wall2", light=7600)
def wall2(h):
    """An old niche with a lamp in it. The roots went round it and left it open."""
    cy, z0, w, t = 6, 84, 44, 168
    bank(h, 8, niche_hollow(cy, z0, w, t))
    n = 11
    for i in range(n):                                         # voussoirs
        a = math.pi * (i + 0.5) / n
        M = T(1, cy + (w + 9) * math.cos(a), t + (w + 9) * math.sin(a)) @ RX(math.degrees(a) - 90)
        s = np.array([25, (w + 9) * math.pi / n - 1.2, 19 if i != n // 2 else 24])
        h.stone(-s / 2, s / 2, 1.6, r=2.4, rough=0.8, bites=1.5, corners=1, seed=i + 5, mat="Slate", M=M, cover=0.2)
    for s in (-1, 1):
        for j in range(4):
            q = np.array([25, 19 + 3 * (j % 2), 20])
            h.stone(-q / 2, q / 2, 1.6, r=2.4, rough=0.8, bites=1.5, corners=1, seed=j + 30 + s, mat="Slate", M=T(1, cy + s * (w + 9 + 1.5 * (j % 2)), z0 + 11 + 21 * j), cover=0.2)
    q = np.array([33, 2 * w + 44, 13])
    h.stone(-q / 2, q / 2, 2.0, r=3, rough=0.8, bites=2, corners=2, seed=61, mat="Slate", M=T(1.5, cy, z0 - 6), cover=0.35)
    lamp(h, (3, cy - 4, z0 + 15), 1.12, 0)
    k = h.k
    for i, (y, s) in enumerate(((cy - 27, 1.0), (cy + 20, 0.8), (cy + 31, 1.2))):       # what people left: cups and candle ends
        k.lathe([(4 * s, 0), (4.4 * s, 1), (5 * s, 9 * s), (4.4 * s, 9 * s), (3.6 * s, 2), (0, 2)], 20, (3 + 3 * (i % 2), y, z0 + 0.5), mat=("Brass", "Shell", "Slate")[i])
    R = Roots(14)
    seam_roots(R, 9, [[(-110, -26), (-50, -48), (20, -52), (90, -30)], [(-120, 14), (-60, 30), (10, 40), (80, 26)]])
    for y0, y1, y2, r in ((-54, -92, -76, 17), (78, 100, 82, 18), (-156, -146, -170, 15), (160, 172, 146, 15)):
        P = R.add([(0, y0, 312), (3, lerp(y0, y1, 0.8), 236), (4, y1, 150), (5, lerp(y1, y2, 0.6), 62), (6, y2, -14)], [r, r, r * 0.95, r * 1.1, r * 1.4], amount=6)
        R.forks(P, r, 3, 70, y0 + 3, (0.02, 0, -1), 0.42, 1.0, 2)
    R.add([(9, -86, 186), (12, -52, 208), (13, -12, 243), (12, 40, 236), (9, 92, 190)], [6, 8, 7, 7, 5], amount=4)
    R.add([(9, -84, 90), (14, -50, 66), (14, 0, 56), (13, 60, 68), (9, 86, 96)], [6, 8, 8, 8, 5], amount=4)
    h.roots(R, 2.0, 1.15, bend=squeeze, clip=WALL_CLIP, cover=lambda P: 0.55 * sm(0.05, 0.45, pn(P, 44, 3)) + 0.4 * sm(300, 318, P[:, 2]))
    hair(h, (10, 4, 236), 12, 38, 1, 0.7, 3, 0.45)
    for i, (y, z) in enumerate(((-130, 226), (134, 236))):
        hair(h, (12, y, z), 9, 60, 1, 0.8, i + 9, 0.22)


@add("SM_Root_WallAlt", "Slate", light=7600)
def wall_alt(h):
    """Old well masonry. Roots have forced their way in to the overflow and drink there."""
    h.sill = "Slate"
    h.k.box((6, 400, 308), (-17, 0, 154), c=0, sh=0.4, part=0.0)
    S = hc.Stones(12)
    zs = [0, 44, 82, 124, 160, 202, 238, 276, 306]
    for i, (a, b) in enumerate(zip(zs, zs[1:])):
        S.random_course(a, b, 52, 92, first=(30, 76))
    oy, oz, big = 44, 176, 40

    def fn(U, W):
        P = np.stack([U, W], -1)
        s = sm(0, 26, 200 - np.abs(U))
        who, inside, own, mu, mv, rim = S.read(U, W, 1.0, 1.6, 5)
        relief, joint = hc.stone_relief(U, W, inside, own, 7, r=4.2, joint=5, proud=2.4, rough=1.0, chip=1.3, split=0.8, crack=0.5, still=s, pillow=1.6, mu=mu, mv=mv)
        H = 2.2 + relief - 3.4 * s * np.clip(fbm(P, 120, 9, 2), -0.2, 1)
        d = np.hypot(U - oy, W - oz)
        H = mix(H, -13.5, sm(big - 6, big - 10, d))
        wet = sm(26, 8, np.abs(U - oy) + 7 * pn(P, 20, 4)) * sm(oz - 10, oz - 50, W)
        return dict(h=H, part=np.where(rim > 0, 0.0, 0.05 + 0.9 * own[..., 0]), shade=(1 - 0.4 * joint) * mix(1, 0.62, wet), cover=0.7 * wet + 0.55 * sm(100, 0, W + 30 * pn(P, 40, 3)) * s)
    h.field("x", -200, 200, 0, 306, 1.6, fn, "Slate", skirt=-14)
    k = h.k
    m = T(0, oy, oz) @ RY(90)
    k.lathe([(big - 12, -4), (big - 11, 8), (big - 8, 12), (big, 14), (big + 5, 11), (big + 7, 4), (big + 7, -2)], 72, M=m, mat="Brass", ang=40, lobe=lambda a, t: 1 + 0.012 * math.cos(12 * a))
    for i in range(12):
        k.lathe([(3.0, 0), (2.6, 2.6), (0, 3.4)], 14, M=m @ RZ(30 * i + 15) @ T(big + 0.5, 0, 12.5), mat="Steel")
    k.lathe([(big - 11, -9), (0, -9)], 40, M=m, mat="Silt", sh=0.12)
    for i in range(4):                                         # bars, one is bent out by a root
        y = oy - 21 + 14 * i
        half = math.sqrt(max(1, (big - 10) ** 2 - (y - oy) ** 2))
        k.sweep(curve([(3, y, oz - half), (3 + (12 if i == 1 else 0), y - (7 if i == 1 else 0), oz), (3, y, oz + half)], 14), 1.9, 9, mat="Rust")
    R = Roots(22)
    seam_roots(R, 11, [[(-110, 20), (-30, -14), (50, 6), (120, 22)], [(-120, 6), (-50, 26), (30, 36), (100, 14)]])
    for y0, y1, y2, r in ((-140, -118, -150, 15), (-96, -60, -92, 12), (138, 126, 150, 17)):
        P = R.add([(0, y0, 312), (7, lerp(y0, y1, 0.8), 236), (9, y1, 150), (9, lerp(y1, y2, 0.6), 62), (8, y2, -14)], [r, r * 0.95, r * 0.8, r * 0.85, r * 1.2], amount=8)
        R.forks(P, r, 4, 80, y0 + 3, (0.02, 0, -1), 0.40, 1.1, 2)
    for i, (y0, z0, r) in enumerate(((-54, 262, 9), (96, 268, 10), (10, 300, 8), (132, 150, 7))):     # drinkers
        a = math.atan2(z0 - oz, y0 - oy)
        R.add([(5, y0, z0), (12, oy + math.cos(a) * 62, oz + math.sin(a) * 62), (15, oy + math.cos(a) * 34, oz + math.sin(a) * 34 + 3), (4, oy + math.cos(a) * 16, oz + math.sin(a) * 12 - 4), (-12, oy + 4, oz - 12)], [r, r * 0.9, r * 0.75, r * 0.6, r * 0.5], amount=3)
    h.roots(R, 2.0, 1.1, bend=squeeze, clip=WALL_CLIP, cover=lambda P: 0.55 * sm(0.05, 0.45, pn(P, 44, 3)) + 0.4 * sm(300, 318, P[:, 2]))
    hair(h, (15, oy + 2, oz - 22), 16, 66, 1, 0.8, 5, 0.18)


@add("SM_Root_WallLow", light=4600)
def wall_low(h):
    """One long root with knees, half out of the earth."""
    h.sill = "Silt"
    rng = random.Random(4)
    soil(h, [(0, y, 0, 42, 70, 34) for y in (-206, 206)] + [(rng.uniform(-3, 3), -172 + 31 * i, 0, 38, rng.uniform(44, 64), rng.uniform(22, 40)) for i in range(12)], 2.2, 0.8, ((-20, -200, -1), (20, 200, 40)))
    R = Roots(31)
    P = np.array([tuple(p) for p in curve([(0, -224, 26), (0, -200, 26), (0, -176, 26), (3, -110, 36), (-4, -50, 24), (3, 20, 38), (-3, 90, 28), (2, 140, 36), (0, 176, 26), (0, 200, 26), (0, 224, 26)], 110)])
    rr = 16.5 * (1 + 0.14 * pn(np.stack([P[:, 1], 0 * P[:, 1]], -1), 46, 3) * sm(0, 40, 200 - np.abs(P[:, 1])))
    R.lines.append(dict(P=P, R=rr, seed=3, seg=22, rough=0.0))
    R.add([(-6, -168, 20), (4, -140, 48), (8, -96, 49), (2, -60, 16)], [8, 9, 8.5, 7], amount=3)
    R.add([(8, -20, 14), (2, 20, 50), (-7, 66, 50), (-8, 108, 16)], [7, 9, 8, 7], amount=3)
    for i, y in enumerate((-150, -80, -24, 40, 92, 154)):
        g = 1 if i % 2 else -1
        R.add([(0, y, 34), (g * 11, y + 8, 27), (g * 16, y + 16, 9), (g * 15, y + 24, -8)], [7, 6, 4.4, 3], amount=2)
    h.roots(R, 1.7, 1.1, clip=((-19.8, -200, -1), (19.8, 200, 59.8)), cover=lambda P: 0.5 * sm(0.05, 0.45, pn(P, 40, 3)) + 0.4 * sm(46, 58, P[:, 2]))


# ---------------------------------------------------------------- Pillar, light, things that stand about

@add("SM_Root_Pillar", light=5000)
def pillar(h):
    """A tap root of many strands, wrung like a cloth."""
    R = Roots(40)
    for i in range(6):
        t = np.linspace(0, 1, 70)
        a = TAU * i / 6 + 2.6 * t + 0.2 * np.sin(t * 9 + i)
        r = np.interp(t, [0, 0.10, 0.3, 0.6, 0.88, 1], [36, 26, 16, 14, 22, 33])
        P = np.stack([r * np.cos(a), r * np.sin(a), -12 + (314 + 7 * math.sin(i * 2.1)) * t], -1)
        R.lines.append(dict(P=P, R=np.interp(t, [0, 0.15, 0.5, 0.85, 1], [10, 13, (12, 9, 13, 10, 12, 8)[i], 12.5, 7]), seed=i * 3.1, seg=18, rough=0.05))
    for i in range(7):
        a = 360 / 7 * i + 14
        R.add([polar(20, a, 66), polar(33, a + 12, 32), polar(42, a + 22, 6), polar(44, a + 28, -10)], [8, 7, 5, 3.4], amount=2)
    for i in range(5):
        a = 72 * i + 40
        R.add([polar(20, a, 262), polar(33, a - 14, 292), polar(43, a - 24, 316)], [7, 6, 4], amount=2)
    h.roots(R, 1.8, 1.15, clip=((-44.8, -44.8, -1), (44.8, 44.8, 320)), cover=lambda P: 0.55 * sm(0.05, 0.45, pn(P, 40, 3)))
    soil(h, [(0, 0, 292, 66, 66, 40), (12, 8, 304, 34, 30, 22), (-14, -4, 302, 30, 34, 18)], 2.0, 1.2, ((-44, -44, 250), (44, 44, 319)))
    for i in range(5):
        h.k.rock((9 + 2 * i, 8 + i, 7), polar(8 + 4 * i, 100 * i, 311), 14, mat="Slate")
    for i, (a, z) in enumerate(((30, 226), (150, 176), (260, 238))):
        hair(h, polar(27, a, z), 7, 44, 1, 0.7, i, 0.2)


@add("SM_Root_Light", light=5000, pale=True)
def light(h):
    """A root that bends over and holds its buds under a brass hood. People hung the hood there."""
    R = Roots(50)
    P = R.add([(-12, 0, -8), (-15, 2, 60), (-13, -2, 130), (-6, 0, 186), (7, 0, 201), (14, 0, 190)], [7.4, 6, 5.2, 4.6, 3.6, 2.4], amount=3, seg=16)
    R.add([(-14, 0, 40), (-4, 8, 90), (-14, 9, 150), (-6, 1, 188)], [3.6, 3, 2.6, 2], amount=3)
    for i in range(6):
        a = 60 * i + 10
        R.add([(-13, 0, 24), (-13 + 8 * math.cos(math.radians(a)), 9 * math.sin(math.radians(a)), 12), (-10 + 19 * math.cos(math.radians(a)), 24 * math.sin(math.radians(a)), 2), (-9 + 20 * math.cos(math.radians(a)), 28 * math.sin(math.radians(a)), -7)], [5, 4.4, 3, 1.6], amount=2)
    h.roots(R, 1.15, 1.2, clip=((-29.8, -29.8, -1), (29.8, 29.8, 219.8)), cover=lambda P: 0.45 * sm(0.05, 0.45, pn(P, 26, 3)))
    k = h.k
    k.lathe([(0, 203), (2.6, 202), (3.2, 199), (6, 196), (12, 188), (15.2, 180), (15.8, 177), (14.8, 176.6), (11.4, 186), (5, 193), (0, 194)], 44, M=T(13, 0, 203) @ SC(0.62) @ T(0, 0, -203), mat="Brass", ang=40, lobe=lambda a, t: 1 + 0.025 * math.cos(8 * a))
    k.torus(2.4, 0.6, M=T(13, 0, 205) @ RX(90), seg=18, sides=7, mat="Brass")
    for i, (x, y, z, s, w, o) in enumerate(((13, 0, 190, 0.66, (0.15, 0, -1), 0.5), (10, 11, 176, 0.62, (0.35, 0.75, 0.62), 0.75), (15, -11, 166, 0.66, (0.55, -0.6, 0.62), 0.8), (-6, 9, 142, 0.48, (0.2, 0.8, 0.7), 0.7), (-3, -8, 120, 0.42, (0.5, -0.8, 0.6), 0.5))):
        bud(h, (x, y, z), s, w, o, i + 1)                      # they look up and out, so that their light is seen from above
        if i in (1, 2):
            k.sweep(curve([(12, 0, 192), (lerp(13, x, 0.6), y * 0.5, 180), (x, y, z)], 12), [1.6, 1.2, 1.6], 8, mat="Wood")
        k.ball(9 * s, tuple(Vector((x, y, z)) + Vector(w).normalized() * 11 * s), 14, 10, mat="Amber")
    soil(h, [(-8, 0, 0, 42, 46, 18)], 1.6, 0.6, ((-29.8, -29.8, -1), (29.8, 29.8, 30)))


@add("SM_Root_Big", light=6000)
def big(h):
    """A knee of roots that lifted a boulder out of the ground and keeps it."""
    boulder(h, (6, 0, 128), (138, 122, 104), 4, voxel=2.4)
    R = Roots(60)
    for i, (a0, r) in enumerate(((10, 25), (78, 20), (128, 23), (196, 26), (252, 19), (310, 23))):
        a1 = a0 + 34
        sx, sy = 1.18, 0.88
        q = lambda rr, a, z: ((6 + rr * math.cos(math.radians(a)) * sx) * 0.96, rr * math.sin(math.radians(a)) * sy, z)
        R.add([q(80, a0 - 6, -20), q(80, a0, 22), q(74, a0 + 8, 70), q(72, a0 + 18, 122), q(52, a1, 176), q(20, a1 + 24, 196 - 4 * i)], [r * 0.9, r, r * 0.8, r * 0.66, r * 0.52, r * 0.2], amount=7)
        for g in (-1, 1):
            R.add([q(80, a0, 30), q(90, a0 + g * 11, 14), q(98, a0 + g * 18, 2), q(100, a0 + g * 22, -12)], [r * 0.6, r * 0.42, r * 0.28, r * 0.14], amount=3)
    R.add([(-20, 10, 190), (-34, 6, 216), (-30, -2, 236), (-14, -8, 238)], [11, 8, 5, 2], amount=3)
    R.add([(66, -40, 100), (80, 10, 116), (56, 58, 108), (0, 74, 100)], [9, 10, 9, 5], amount=5)
    h.roots(R, 2.3, 1.2, clip=((-129.8, -99.8, -1), (129.8, 99.8, 239.8)), cover=lambda P: 0.55 * sm(0.05, 0.45, pn(P, 50, 3)) + 0.35 * sm(170, 210, P[:, 2]))
    rng = random.Random(3)
    soil(h, [(lerp(-70, 80, i / 5), (-1) ** i * rng.uniform(20, 56), 0, rng.uniform(60, 90), rng.uniform(50, 70), rng.uniform(20, 38)) for i in range(6)], 2.6, 1.2, ((-129, -99, -1), (129, 99, 60)))
    hair(h, (30, 40, 86), 14, 70, 1, 0.9, 3, 0.25)
    hair(h, (-40, -36, 84), 12, 66, 1, 0.9, 4, 0.25)


@add("SM_Root_Tall", light=5200)
def tall(h):
    """Roots that came up again to breathe: blunt spikes with pale tips."""
    rng = random.Random(7)
    R = Roots(70)
    tips = []
    for i, (a, q, z, r, cut) in enumerate(((0, 0, 276, 15, 0), (40, 18, 204, 12.5, 0), (120, 20, 236, 13, 0), (200, 21, 170, 13, 1), (285, 19, 196, 12.5, 0), (70, 36, 122, 10, 0), (158, 37, 88, 9.5, 1), (236, 36, 138, 10.5, 0), (328, 37, 100, 10, 0), (8, 39, 62, 8.4, 0), (195, 42, 46, 8, 1))):
        x, y, _ = polar(q, a)
        w = 7 * math.sin(i * 2.6)                              # knees: each has a bend, and narrows to a point
        P = R.add([(x * 0.8, y * 0.8, -10), (x * 0.95, y * 0.95, z * 0.28), (x * 1.0 + w, y * 1.0 - w * 0.6, z * 0.58), (x * 1.06 - w * 0.5, y * 1.06 + w * 0.5, z * 0.80), (x * 1.1, y * 1.1, z)],
                  [r * 1.25, r, r * 0.72, r * 0.50, r * (0.46 if cut else 0.14)], amount=r * 0.6, ends=True)
        if cut:
            tips.append((P[-1], P[-1] - P[-4], r * 0.46))
    for i in range(9):
        a = 40 * i + 12
        R.add([polar(18, a, 16), polar(32, a + 10, 14), polar(46, a + 16, 4), polar(52, a + 18, -8)], [8, 7, 5, 3], amount=3)
    h.roots(R, 1.7, 1.1, clip=((-54.8, -54.8, -1), (54.8, 54.8, 279.8)), cover=lambda P: 0.5 * sm(0.05, 0.45, pn(P, 40, 3)))
    for i, (p, d, r) in enumerate(tips):                       # sawn off by the wardens
        rings(h, aim(Vector(tuple(d)), tuple(p + d / np.linalg.norm(d) * 1.4)), r * 1.08, seed=i)
    for i in range(7):
        q = polar(rng.uniform(22, 40), 51 * i, rng.uniform(40, 120))
        hair(h, q, 5, 34, 1, 0.6, i, 0.25)
    soil(h, [(0, 0, 0, 88, 88, 24)], 2.0, 1.0, ((-54.8, -54.8, -1), (54.8, 54.8, 40)))


@add("SM_Root_Low", light=4600)
def low(h):
    """A hollow burl, water standing in it."""
    R = Roots(80)
    a = np.linspace(0, TAU, 80)
    for n, (r, z, t) in enumerate(((44, 40, 15), (47, 24, 18), (40, 53, 9))):
        rr = r * (1 + 0.07 * np.sin(3 * a + n * 2) + 0.04 * np.sin(5 * a))
        R.lines.append(dict(P=np.stack([rr * np.cos(a), rr * np.sin(a) * 0.94, z + 4 * np.sin(2 * a + n)], -1), R=t * (1 + 0.16 * np.sin(4 * a + n)), seed=n * 4.0, seg=20, rough=0.1))
    for i in range(9):
        q = 40 * i + 6
        R.add([polar(40, q, 46), polar(58, q + 8, 28), polar(70, q + 18, 8), polar(76, q + 24, -8)], [10, 10, 7, 4], amount=4)

    def knots(inner):
        for i in range(8):
            inner.k.ball(24 + 8 * (i % 3), polar(54, 45 * i + 20, 30 + 9 * (i % 2)), 16, 10)
        inner.k.lathe([(0, 4), (50, 4), (50, 26), (0, 26)], 30)
    h.roots(R, 1.7, 1.2, more=knots, clip=((-79.8, -79.8, -1), (79.8, 79.8, 69.8)), cover=lambda P: 0.5 * sm(0.05, 0.45, pn(P, 34, 3)))


@add("SM_Root_Low_Water", "Water", hit="Off", water=True)
def low_water(h):
    """Water for SM_Root_Low, same origin."""
    h.k.lathe([(42, 46), (20, 46.2), (0, 46.3)], 44, mat="Water")


def tag(h, M, r=6, mat="Brass"):
    """A warden's brass tag with notches for a depth."""
    k = h.k
    k.lathe([(1.6, -0.5), (r, -0.5), (r + 0.3, 0), (r, 0.5), (1.6, 0.5)], 30, M=M, closed=True, mat=mat, ang=40)
    for i in range(3):
        k.box((0.7, r * 0.5, 0.5), M=M @ RZ(20 * i - 20) @ T(r * 0.62, 0, 0.6), c=0.1, mat=mat, sh=0.5)


@add("SM_Root_Clutter", light=3600, pale=False)
def clutter(h):
    """Hair roots, seeds in their caps, a warden's tag on its chain."""
    rng = np.random.default_rng(3)
    for i in range(22):
        a, q = rng.uniform(0, TAU), rng.uniform(6, 34)
        x, y = q * math.cos(a), q * math.sin(a)
        b = a + rng.uniform(-1, 1)
        L = rng.uniform(26, 48)
        pts = [(x, y, 2 + 5 * rng.random()), (x + L * 0.4 * math.cos(b), y + L * 0.4 * math.sin(b), 4 + 8 * rng.random()), (x + L * 0.8 * math.cos(b + 0.6), y + L * 0.8 * math.sin(b + 0.6), 2), (np.clip(x + L * math.cos(b + 1), -59, 59), np.clip(y + L * math.sin(b + 1), -59, 59), 0.6)]
        h.tube(np.array([tuple(p) for p in curve(pts, 18)]), [1.9, 1.5, 1.0, 0.3], 8, "Linen" if i % 3 else "Wood", 0.08, 5, seed=i, shade=rng.uniform(0.6, 0.95))
    for i, (x, y, s) in enumerate(((-30, -26, 1.0), (22, -34, 0.8), (40, 18, 1.1), (-6, 36, 0.9), (-44, 20, 0.75))):
        M = T(x, y, 6.5 * s) @ RZ(70 * i) @ RX(76) @ SC(s)
        h.k.lathe([(0, -10), (4, -8.6), (7, -3), (7.2, 3), (6, 5)], 26, M=M, mat="Bone", ang=80)
        h.k.lathe([(6.4, 2.6), (8.4, 3), (8, 7), (4, 10), (1.4, 11), (1.2, 16), (0, 16)], 26, M=M, mat="Wood", ang=60, lobe=lambda a, t: 1 + 0.03 * math.cos(13 * a))
    tag(h, T(36, -8, 2.2) @ RY(8), 8)
    chain(h, curve([(28, -8, 1.8), (12, -14, 1.6), (6, -2, 1.6), (18, 8, 1.6), (30, 6, 1.6)], 30), 0.8, "Brass")
    R = Roots(90)
    R.add([(-56, -44, 5), (-30, -52, 9), (4, -48, 7), (30, -56, 5)], [5, 6, 5, 3], amount=3)
    R.add([(-52, 48, 4), (-30, 54, 7), (0, 50, 5)], [4, 5, 3], amount=3)
    h.roots(R, 1.3, 1.0, cover=0.2, clip=((-59.8, -59.8, -1), (59.8, 59.8, 29.8)))
    rings(h, aim(Vector((-1, 0.25, 0.1)), (-57, -44, 5.4)), 4.6, seed=2)


@add("SM_Root_Breakable", "Shell", light=4600, pale=True)
def breakable(h):
    """A clay jar in the grip of roots; pale light comes through its cracks."""
    prof = [(0, 1), (17, 1), (20, 4), (29, 22), (31, 38), (28, 54), (18, 68), (14, 73), (15, 78), (19, 82)]
    Z = np.array([p[1] for p in prof[1:]], float)
    Rr = np.array([p[0] for p in prof[1:]], float)

    def radius(a, z):
        P = np.stack([np.cos(a) * 30, np.sin(a) * 30, z], -1)
        r = np.interp(z, Z, Rr)
        c = hc.cracks(np.stack([a * 28, z], -1), 40, 5, 3.0, 0.7)
        return r + 0.5 * np.sin(z * 1.5) * (z < 60) + 0.3 * fbm(P, 9, 3) - 4.0 * c + 1.0 * np.exp(-((z - 58) / 2.0) ** 2)
    h.drum(radius, 1, 82, 150, 60, mat="Shell", shade=0.85, caps=False, cover=lambda P: 0.55 * sm(0.0, 0.4, pn(P, 22, 4)))
    h.drum(lambda a, z: np.interp(z, Z, Rr) - 1.7, 4, 76, 48, 20, mat="Amber", part=0.4)
    h.k.lathe([(21, 76), (20.6, 80), (20, 83), (14, 85.4), (0, 86)], 40, mat="Linen", sh=0.8, lobe=lambda a, t: 1 + 0.035 * math.cos(13 * a) * (t < 0.5))
    h.rope([polar(16.6, 24 * i, 73.4 + 0.12 * i) for i in range(32)], 1.1, seed=2, raw=True)
    R = Roots(95)
    for i in range(6):
        a = 60 * i
        R.add([polar(38, a - 20, -7), polar(35, a - 8, 8), polar(34.5, a + 14, 34), polar(30, a + 44, 58), polar(18, a + 72, 72)], [5, 5.6, 4.4, 3.2, 1.0], amount=2.4)
        R.add([polar(33.6, a + 10, 30), polar(33.5, a - 14, 42), polar(29.5, a - 34, 58)], [3, 2.4, 0.8], amount=1.6)
    h.roots(R, 1.25, 1.1, clip=((-39.8, -39.8, -1), (39.8, 39.8, 89.8)), cover=0.25)
    soil(h, [(0, 0, 0, 74, 74, 14)], 1.8, 0.7, ((-39.8, -39.8, -1), (39.8, 39.8, 30)))


# ---------------------------------------------------------------- Hazards

def hooks(R, P, r, every, seed):
    """Short blunt hooks along a snare."""
    rng = np.random.default_rng(seed)
    for k in range(6, len(P) - 6, every):
        t = P[k + 1] - P[k - 1]
        n = np.cross(t, rng.normal(size=3))
        n /= max(1e-6, np.linalg.norm(n))
        n[2] = abs(n[2]) + 0.3
        a = P[k]
        R.add([a, a + n * r * 1.5, a + n * r * 2.2 + t / max(1e-6, np.linalg.norm(t)) * r * 0.9], [r * 0.5, r * 0.34, r * 0.08], n=9, amount=0, seg=8)


@add("SM_HazardSnare", light=4600, hit="Off")
def snare(h):
    """A root laid in a loop, its two ends in the ground, hooks inwards."""
    R = Roots(100)
    a = np.linspace(-0.25, TAU + 0.35, 100)
    q = 54 * (1 + 0.05 * np.sin(3 * a))
    P = np.stack([q * np.cos(a), q * np.sin(a), 7 + 5 * np.sin(a * 2 + 1) + np.where(a > TAU - 0.2, (a - TAU + 0.2) * 16, 0)], -1)
    R.lines.append(dict(P=P, R=np.interp(np.linspace(0, 1, 100), [0, 0.5, 1], [6.4, 5.4, 6.8]), seed=3, seg=16, rough=0.06))
    hooks(R, P, 5.4, 7, 4)
    R.add([tuple(P[0]), (60, -30, 13), (76, -48, 8), (84, -62, -8)], [6.4, 7.4, 8, 8], amount=1.5)
    R.add([tuple(P[-1]), (44, 40, 21), (62, 58, 16), (74, 72, -8)], [6.8, 7.4, 8, 8.4], amount=1.5)
    for i in range(4):
        P2 = R.add([polar(46, 90 * i + 40, 8), polar(62, 90 * i + 52, 9), polar(74, 90 * i + 60, 2), polar(80, 90 * i + 64, -6)], [3.4, 3, 2, 1], amount=2)
    h.roots(R, 1.35, 1.15, cover=lambda P: 0.35 * sm(0.05, 0.45, pn(P, 26, 3)))
    soil(h, [(80, -58, 0, 34, 34, 16), (72, 68, 0, 36, 34, 16)], 1.8, 0.8)


@add("SM_HazardSnareShut", light=4600, hit="Off")
def snare_shut(h):
    """The same root pulled tight, wound two and a half times round a foot."""
    R = Roots(101)
    a = np.linspace(-0.25, TAU * 2.6, 170)
    t = np.linspace(0, 1, 170)
    q = np.interp(t, [0, 0.1, 0.5, 1], [30, 22, 18.5, 16])
    P = np.stack([q * np.cos(a), q * np.sin(a), 7 + 40 * t + 1.6 * np.sin(a * 3)], -1)
    R.lines.append(dict(P=P, R=np.interp(t, [0, 0.4, 0.9, 1], [7.4, 6.4, 4.4, 1.2]), seed=3, seg=16, rough=0.06))
    hooks(R, P, 5.0, 11, 5)
    R.add([tuple(P[0]), (40, -20, 15), (62, -40, 12), (80, -58, -8)], [7.4, 7.6, 8, 8], amount=1.5)
    R.add([(18, 6, 10), (36, 34, 18), (56, 54, 14), (74, 72, -8)], [6, 7.4, 8, 8.4], amount=1.5)
    h.roots(R, 1.25, 1.15, cover=lambda P: 0.35 * sm(0.05, 0.45, pn(P, 26, 3)))
    soil(h, [(80, -58, 0, 34, 34, 18), (72, 68, 0, 36, 34, 18), (0, 0, 0, 70, 70, 12)], 1.8, 0.8)


@add("SM_HazardTap", "Silt", light=4200, size=(260, 260, 20), hit="Off")
def tap(h):
    """Ring of torn earth where a tap root will come down."""
    def fn(U, V):
        P = np.stack([U, V], -1)
        r, a = np.hypot(U, V), np.arctan2(V, U)
        R = 74 + 6 * np.sin(4 * a + 1) + 4 * np.sin(9 * a)
        f1, f2, who, _ = cells(P, 21, 4, True)
        clod = np.sqrt(np.clip(1 - (f1 / 14) ** 2, 0, 1))
        wall_ = np.exp(-((r - R - 10) / 15) ** 2)
        H = wall_ * (9 + 6 * who[..., 0] * clod + 2.5 * fbm(P, 9, 5)) + sm(4, -20, r - R) * (1.5 + 0.8 * fbm(P, 11, 6))
        rays = np.abs(np.sin(a * 6.5 + 1.2 * pn(P, 40, 7)))
        H = H + 3.4 * sm(128, 96, r) * sm(R, R + 20, r) * (1 - 0.8 * sm(0.22, 0.05, rays)) - 0.6
        return dict(h=np.clip(H, -2, 19.5), keep=(H > -0.5) & (r < 129), part=0.0, shade=mix(0.55, 1.0, sm(-14, 8, r - R)))
    h.field("z", -130, 130, -130, 130, 1.5, fn, "Silt")
    rng = np.random.default_rng(5)
    R = Roots(110)
    for i in range(13):
        a = 360 / 13 * i + rng.uniform(-8, 8)
        q = rng.uniform(70, 80)
        R.add([polar(q + 22, a, 1), polar(q + 6, a + 4, 13), polar(q - 12, a + 8, 13), polar(q - 30, a + 10 + rng.uniform(-9, 9), 3)], [4.4, 4, 3, 0.8], amount=2)
    h.roots(R, 1.5, 1.0, clip=((-130, -130, -1), (130, 130, 19.8)), cover=0.1)
    for i in range(9):
        a = 40 * i + 11
        rk = rng.uniform(9, 15)
        h.k.rock((rk * 1.3, rk, rk * 0.8), polar(rng.uniform(92, 114), a, 3), 14, mat="Slate")


@add("SM_HazardTapRoot", light=6000, hit="Off", cage=4.0)
def tap_root(h):
    """The tap root, point down at 0, wrung out of five strands."""
    R = Roots(120)
    t = np.linspace(0, 1, 120)
    for i in range(5):
        a = TAU * i / 5 + 5.2 * t
        q = np.interp(t, [0, 0.05, 0.25, 0.6, 1], [0, 2, 14, 27, 34])
        R.lines.append(dict(P=np.stack([q * np.cos(a), q * np.sin(a), 6 + 640 * t], -1), R=np.interp(t, [0, 0.05, 0.25, 0.6, 1], [2, 7, 15, 23, 27]) * (1, 0.8, 0.95, 0.75, 0.9)[i], seed=i * 2.7, seg=20, rough=0.05))
    rng = np.random.default_rng(4)
    for i in range(16):
        z = 90 + 33 * i
        a = 137.5 * i
        q = float(np.interp(z / 640, [0, 0.25, 0.6, 1], [4, 26, 46, 58]))
        R.add([polar(q * 0.8, a, z), polar(q + 8, a + 8, z + 14), polar(q + 17, a + 14, z + 42), polar(min(74, q + 18), a + 18, z + 66)], [6, 4.4, 2.8, 0.7], amount=3, ends=False)
    h.roots(R, 2.6, 1.3, clip=((-75, -75, 0), (75, 75, 640)), cover=lambda P: 0.4 * sm(0.05, 0.45, pn(P, 60, 3)))
    h.k.lathe([(0, 0), (3.4, 9), (6.4, 26), (7.0, 40)], 24, mat="Bone", ang=80)


# ---------------------------------------------------------------- Room pieces

@add("SM_RootDoor", light=8000, size=(90, 400, 320), cage=4.0, hit="Solid", boxes=[((80, 90, 320), (0, 155, 160)), ((80, 90, 320), (0, -155, 160)), ((80, 220, 56), (0, 0, 292))])
def door(h):
    """Frame of a root door: two sheaves of roots that meet overhead, and a brass dial that counts to the next change."""
    R = Roots(130)
    for s in (-1, 1):
        for i, (x, y, r) in enumerate(((-20, 128, 17), (20, 130, 18), (-22, 164, 19), (18, 170, 20), (0, 192, 16))):
            top = 30 * i
            R.add([(x * 1.1, s * (y + 6), -16), (x, s * y, 60), (x * 0.8, s * (y + 4 * math.sin(i)), 160), (x * 0.9, s * (y - 6 + 2 * i), 236), (x * 0.8, s * (y - 40 - 4 * i), 284 + 3 * (i % 3)), (x * 0.6, s * (y - 100 - 6 * i), 298 - 3 * (i % 2)), (x * 0.5, s * max(-20, y - 164), 290 + 4 * (i % 3))], [r * 1.25, r, r * 0.9, r * 0.92, r * 0.8, r * 0.62, r * 0.4], amount=6)
        for i in range(5):
            R.add([(-26 + 13 * i, s * 150, 50), (-34 + 17 * i, s * (128 + 14 * i), 18), (-38 + 19 * i, s * (124 + 17 * i), -10)], [9, 7, 4], amount=3)
        P = R.add([(30, s * 196, 92), (34, s * 160, 120), (30, s * 122, 150), (4, s * 114, 176), (-26, s * 124, 196)], [9, 10, 9, 8, 5], amount=4)
    h.roots(R, 2.4, 1.2, clip=((-44.8, -199.8, -1), (44.8, 199.8, 319.8)), cover=lambda P: 0.5 * sm(0.05, 0.45, pn(P, 46, 3)) + 0.35 * sm(290, 316, P[:, 2]))
    k = h.k
    for face in (1, -1):                                       # the dial, on both sides
        m = T(face * 27, 0, 286) @ RZ(0 if face > 0 else 180) @ RY(90)
        k.lathe([(25, -6), (30, -4), (31, 2), (29, 6), (25, 7), (24, 3)], 56, M=m, mat="Brass", ang=40)
        k.lathe([(25, 2), (0, 2.6)], 40, M=m, mat="Shell", sh=0.85)
        k.ticks(21, 18, (4.4, 1.2, 0.8), 3.0, M=m, long_every=6, mat="Rust", sh=0.5)
        k.box((22, 2.2, 1.0), M=m @ T(0, 0, 4.4) @ RZ(205) @ T(8, 0, 0), c=0.3, mat="Rust")
        k.lathe([(3, 3), (3, 5.6), (0, 6.4)], 16, M=m, mat="Brass")
        for q in range(6):
            k.rivet(m @ Vector(polar(28, 60 * q + 10, 5.4)), (face, 0, 0), 1.7, seg=10)
    for s in (-1, 1):
        hair(h, (18, s * 84, 278), 12, 46, 1, 0.8, 4 + s, 0.3)
        hair(h, (-16, s * 60, 280), 10, 40, 1, 0.8, 7 + s, 0.3)


@add("SM_RootDoorHalf", light=6000, hit="Solid")
def door_half(h):
    """One half of a shut root door, for the side of +Y. Its fingers reach a little past the middle."""
    R = Roots(140)
    for i in range(9):                                         # fingers from the side to the middle
        z = 16 + 28 * i
        x = 11 * (1 if i % 2 else -1)
        R.add([(x * 0.7, 124, z + 10 * math.sin(i * 2)), (x, 92, z + 4), (-x * 0.9, 54, z + 9 * math.sin(i)), (x * 0.9, 20, z - 2), (0, -9 if i % 2 else 4, z + 4)], [10, 9.4, 8, 6, 1.8], amount=5)
    for i, y in enumerate((106, 72, 40)):                      # and some that climb through them
        x = 11 * (-1 if i % 2 else 1)
        R.add([(x, y + 6, -14), (-x, y - 6, 50), (x, y + 5, 108), (-x, y - 5, 166), (x * 0.8, y + 4, 246 - 14 * i)], [11, 9, 8.4, 7.6, 3], amount=4)
    h.roots(R, 2.0, 1.2, clip=((-26, -12, -1), (26, 126, 256)), cover=lambda P: 0.45 * sm(0.05, 0.45, pn(P, 40, 3)))
    for i, (y, z) in enumerate(((60, 180), (34, 120), (88, 96))):
        hair(h, (13, y, z), 7, 36, 1, 0.7, i, 0.25)


STAIR = [(214, -86, -34), (150, -104, 2), (60, -104, 52), (-50, -78, 108), (-128, -8, 164), (-116, 78, 216), (-34, 116, 262), (50, 104, 300)]


@add("SM_RootStair", light=8000, picture=2048, cage=5.0, boxes=[((90, 90, 30), (130, -100, 15)), ((110, 90, 80), (30, -100, 40)), ((110, 100, 140), (-70, -56, 70)), ((90, 110, 196), (-122, 34, 98)), ((120, 90, 262), (-40, 104, 131))])
def stair(h):
    """A root that curls up like a stair: steps sawn into it, a rope to hold on to."""
    k = h.k
    R = Roots(150)
    n = 120
    P = np.array([tuple(p) for p in curve(STAIR, n)])
    rr = np.interp(np.linspace(0, 1, n), [0, 0.2, 0.6, 0.9, 1], [50, 50, 46, 40, 34])
    R.lines.append(dict(P=P - np.array([0, 0, 1.0]) * rr[:, None] * 0.86, R=rr, seed=3, seg=34, rough=0.04))
    for i, (u, dx, dy, r) in enumerate(((0.30, 10, -30, 20), (0.42, -16, -34, 24), (0.54, -46, 6, 26), (0.66, -40, 30, 26), (0.78, 4, 46, 24), (0.90, 20, 44, 20), (0.60, 40, 20, 22), (0.80, 30, -36, 20))):
        q = P[int(u * (n - 1))]
        z = q[2] - 40
        R.add([(q[0], q[1], z), (q[0] + dx * 0.5, q[1] + dy * 0.5, z * 0.62), (q[0] + dx * 0.9, q[1] + dy * 0.9, z * 0.24), (q[0] + dx * 1.35, q[1] + dy * 1.35, -14)], [r * 0.9, r * 0.8, r * 0.85, r * 1.1], amount=6)
    R.add([(56, 104, 286), (92, 88, 306), (112, 60, 322), (108, 30, 326)], [20, 15, 9, 3], amount=5)
    for i in range(6):                                         # small ones that ride on its sides
        u = 0.1 + 0.13 * i
        j = int(u * (n - 1))
        tan = P[j + 6] - P[j]
        side = np.array([-tan[1], tan[0], 0]) / max(1e-6, np.hypot(tan[0], tan[1])) * (1 if i % 2 else -1)
        a, b, c = P[j], P[min(n - 1, j + 14)], P[min(n - 1, j + 30)]
        R.add([a + side * 46 - (0, 0, 40), b + side * 50 - (0, 0, 34), c + side * 44 - (0, 0, 44)], [8, 9, 5], amount=5)
    h.roots(R, 3.0, 1.25, cover=lambda P: 0.45 * sm(0.05, 0.45, pn(P, 60, 3)))
    steps = 15
    posts = []
    for i in range(steps):
        u = 0.115 + 0.84 * i / (steps - 1)
        j = int(u * (n - 1))
        q = P[j]
        tan = P[min(n - 1, j + 3)] - P[max(0, j - 3)]
        yaw = math.degrees(math.atan2(tan[1], tan[0]))
        w = 74 - 12 * u
        M = T(q[0], q[1], q[2] + 1.5) @ RZ(yaw)
        s = np.array([34, w, 13])

        def saw(X, N):                                         # end grain shows in long rings
            e = np.hypot(X[:, 0] * 0.55, X[:, 1] + 60)
            return (0.45 * np.sin(e * 1.5 + 2 * pn(X, 20, 5)) - 1.5 * np.exp(-((X[:, 0] + 2) / 13) ** 2) * np.exp(-(X[:, 1] / 22) ** 2)) * (N[:, 2] > 0.5)
        h.stone(-s / 2, s / 2, (1.6, 1.8, 2.2), r=2.6, rough=0.5, bites=1.4, corners=1.6, split=0.2, skip=(), seed=i + 7, mat="Bone", M=M, crack=0.3, carve=saw, shade=0.95)
        if i % 2 == 0:
            m = M @ T(0, -(w / 2 - 3), 0)
            b = m @ Vector((0, 0, 58))
            h.pole([m @ Vector((0, 0, -10)), b], [2.8, 2.4, 2.2], "Wood", i, 9)
            k.lathe([(2.6, 0), (3.4, 2), (3.0, 5), (0, 7)], 14, M=T(*b), mat="Brass")
            posts.append(b)
    for a, b in zip(posts, posts[1:]):
        h.rope([a - Vector((0, 0, 4)), (a + b) / 2 - Vector((0, 0, 13)), b - Vector((0, 0, 4))], 1.7, seed=a.x)
    lamp(h, tuple(posts[3] + Vector((0, 0, 16))), 1.0, 0)
    soil(h, [(176, -92, 0, 90, 110, 26), (120, -60, 0, 60, 40, 16), (-120, 40, 0, 120, 120, 22), (-30, 128, 0, 120, 60, 18)], 3.0, 1.3)


@add("SM_WellMouth", "Slate", light=8000, picture=2048, cage=5.0, boxes=[((330, 330, 60), (0, 0, 30))])
def well(h):
    """A round well with a worn rim. Three roots bend down into it to drink; a brass scale shows how low the water stands."""
    k = h.k
    n = 15
    for j in range(3):
        z0, z1 = (0, 22, 42)[j], (21.4, 41.4, 62)[j]
        r0, r1 = (118, 118, 112)[j], (160, 157, 166)[j]
        for i in range(n):
            if j == 2 and i == 4:
                continue
            a = 360 / n
            halls.polar_block(h, r0, r1 + 3 * math.sin(i * 2.4 + j), a * (i + 0.5 * (j % 2)) + 0.4, a * (i + 1 + 0.5 * (j % 2)) - 0.4, z0, z1 + (1.4 * math.sin(i * 1.7) if j == 2 else 0), 2.7, 7 + i + 20 * j, mat="Slate", cover=0.25)
    A = np.linspace(0, TAU, 121)
    aa, zz = np.meshgrid(A, np.linspace(0, 1, 8), indexing="ij")
    V = np.stack([(120 - 4 * zz) * np.cos(aa), (120 - 4 * zz) * np.sin(aa), 46 - 44 * zz], -1).reshape(-1, 3)
    i, j = np.meshgrid(np.arange(120), np.arange(7), indexing="ij")
    h.add(V, np.stack([i * 8 + j, i * 8 + j + 1, (i + 1) * 8 + j + 1, (i + 1) * 8 + j], -1).reshape(-1, 4), "Slate", 0.0, 0.4, 0.5)
    k.lathe([(119, 2), (0, 2)], 40, mat="Silt", sh=0.15)
    R = Roots(160)
    for q, (a, r, zt) in enumerate(((20, 26, 214), (142, 22, 176), (254, 24, 238))):
        c = lambda rho, da, z: (rho * math.cos(math.radians(a + da)), rho * math.sin(math.radians(a + da)), z)
        P = R.add([c(186, -8, -26), c(190, -5, 40), c(180, 0, zt * 0.72), c(136, 5, zt), c(82, 10, zt * 0.8), c(56, 15, 88), c(46, 20, 8)], [r * 1.15, r * 1.1, r, r * 0.9, r * 0.75, r * 0.6, r * 0.3], amount=6)
        for g in (-1, 0, 1):
            R.add([c(190, -5, 48), c(203, -5 + g * 9, 18), c(210, -5 + g * 15, -12)], [r * 0.6, r * 0.42, r * 0.18], amount=3)
        for g in range(5):                                     # it divides over the water
            R.add([P[int(len(P) * 0.74)], c(60 - 5 * g, 12 + 12 * (g - 2), 78), c(48 + 8 * (g % 3), 20 + 19 * (g - 2), 40), c(52 + 9 * (g % 2), 24 + 24 * (g - 2), 6)], [r * 0.34, r * 0.28, r * 0.18, r * 0.07], amount=5)
        R.forks(P[:int(len(P) * 0.7)], r, 3, 70, a, (0, 0, -1), 0.3, 1.0, 1)
        hair(h, c(96, 9, zt * 0.84), 14, 80, 1, 0.9, q, 0.25)
    h.roots(R, 2.6, 1.2, cover=lambda P: 0.45 * sm(0.05, 0.45, pn(P, 50, 3)), clip=((-222, -222, -1), (222, 222, 262)))
    m = T(*polar(140, 200, 60)) @ RZ(200)                      # the scale
    k.box((6, 13, 86), M=m @ T(-24, 0, 22), c=1.2, mat="Brass")
    for i in range(13):
        k.box((1, 9 if i % 3 == 0 else 5, 1.2), M=m @ T(-27.4, 0, -12 + 6 * i), c=0.2, mat="Rust", sh=0.5)
    k.lathe([(8, 0), (9, 1), (9, 5), (7, 7), (0, 8)], 26, M=m @ T(-24, 0, 65), mat="Brass")
    for s in (-1, 1):
        k.box((36, 4, 4), M=m @ T(-6, s * 6, 3), c=0.8, mat="Brass")
    soil(h, [(*polar(q, a, 0), 96, 96, 24) for a in (12, 134, 246) for q in (178, 204)], 3.0, 1.2, ((-222, -222, -1), (222, 222, 40)))
    boulder(h, (*polar(196, 96)[:2], 10), (44, 36, 26), 9)


@add("SM_WellMouth_Water", "Water", hit="Off", water=True)
def well_water(h):
    """Water for SM_WellMouth, same origin."""
    h.k.lathe([(118, 33), (60, 33.2), (0, 33.3)], 60, mat="Water")


@add("SM_SapPress", "Wood", light=8000, cage=4.0, boxes=[((130, 220, 110), (-30, 0, 55)), ((70, 90, 110), (90, 0, 55))])
def press(h):
    """A tap engine on a felled root: saddle of brass, pressure dial, hand wheel, a jar of sap that glows."""
    k = h.k
    R = Roots(170)
    t = np.linspace(-1, 1, 60)
    R.lines.append(dict(P=np.stack([-34 + 5 * np.sin(t * 3), 106 * t, 62 + 3 * np.cos(t * 4)], -1), R=52 * (1 + 0.05 * np.sin(t * 6)), seed=2, seg=44, rough=0.05))
    for i, (y, g) in enumerate(((-70, 1), (-40, -1), (62, 1), (30, -1), (80, -1))):
        R.add([(-34 + g * 30, y, 34), (-34 + g * 56, y + 6, 18), (-34 + g * 78, y + 12, -10)], [18, 14, 9], amount=4)
    P = R.add([(-40, 40, 108), (-52, 50, 146), (-40, 40, 186), (-14, 34, 202)], [15, 10, 6, 2], amount=4)
    h.roots(R, 2.2, 1.2, clip=((-140, -106, -1), (140, 106, 262)), cover=lambda P: 0.45 * sm(0.05, 0.45, pn(P, 50, 3)))
    for s in (-1, 1):
        rings(h, aim(Vector((0, s, 0)), (-34 + 5 * math.sin(3 * s), s * 107, 62 + 3 * math.cos(4))), 49, seed=3 + s, cover=0.25)
    for y in (-30, 26):                                        # saddle
        a = np.linspace(-0.62, math.pi + 0.62, 60)
        k.sweep([(-34 + 57 * math.cos(q), y, 62 + 56 * math.sin(q)) for q in a], 1.0, section=[(-2.4, -8), (2.4, -8), (2.4, 8), (-2.4, 8)], up=(0, 1, 0), mat="Brass", ang=35)
        for q in np.linspace(0, math.pi, 7):
            k.rivet((-34 + 59.6 * math.cos(q), y, 62 + 58.6 * math.sin(q)), (math.cos(q), 0, math.sin(q)), 2.6, mat="Steel", seg=12)
    h.plank((26, 90, 8), T(-34, -2, 122), seed=3, mat="Rust", r=1.4)
    k.lathe([(17, 0), (18, 3), (15, 8), (13, 10), (13, 46), (16, 49), (16, 55), (11, 60), (5, 62)], 44, (-34, -2, 126), mat="Brass", ang=40)
    k.tube(4.2, 62, (-34, -2, 184), seg=20, mat="Steel")
    for i in range(16):
        k.torus(4.4, 0.7, (-34, -2, 188 + 2.9 * i), seg=20, sides=6, mat="Steel")
    wheel(h, T(-34, -2, 240), 27, 2.6, "Rust", 5, "Brass")
    gauge(h, T(-14, -2, 152) @ RY(90), 11, needle=70)
    pipe_ = curve([(18, -2, 62), (44, -2, 62), (62, -2, 72), (74, -2, 88), (92, -2, 92), (98, -2, 84), (98, -2, 72)], 40)
    k.sweep(pipe_, [6, 6, 5.4, 5], 18, mat="Brass")
    for x in (24, 40):
        k.lathe([(6, -2), (9, -2), (9.4, 0), (9, 2), (6, 2)], 28, M=T(x, -2, 62) @ RY(90), closed=True, mat="Brass", ang=40)
    wheel(h, T(70, -2, 104) @ RY(-20), 9, 1.4, "Rust", 4, "Steel")
    k.tube(1.8, 18, (70, -2, 86), seg=12, mat="Steel")
    k.lathe([(23, 8), (24, 10), (24, 48), (20, 56), (11, 60), (11, 66), (13, 68)], 40, (98, -2, 0), mat="Glass", ang=60)          # jar
    k.lathe([(0, 10), (22, 10), (22.6, 12), (22.6, 36), (0, 37)], 36, (98, -2, 0), mat="Amber", ang=50, sh=0.7)
    for z in (11, 47):
        k.lathe([(23.6, -1.8), (25.6, -1.8), (25.6, 1.8), (23.6, 1.8)], 40, (98, -2, z), mat="Brass", ang=40)
    k.lathe([(28, 0), (29, 2), (29, 6), (26, 8), (0, 8)], 40, (98, -2, 0), mat="Rust", ang=40)
    for i in range(4):
        k.sweep([(98 + 25.4 * math.cos(q), -2 + 25.4 * math.sin(q), z) for z, q in ((8, math.pi / 2 * i + 0.8), (48, math.pi / 2 * i + 0.8))], 1.0, 8, mat="Brass")
    for i, (x, y) in enumerate(((92, 60), (112, 72), (80, 82))):       # empty ones wait
        k.lathe([(9, 0), (10, 2), (10, 22), (5, 28), (5, 32), (6, 33)], 28, (x, y, 0), mat="Glass", ang=60)
        k.lathe([(5, 32), (4.6, 36), (0, 37)], 18, (x, y, 0), mat="Wood")
    soil(h, [(-34, 0, 0, 170, 210, 26)], 3.0, 1.2, ((-140, -109, -1), (140, 109, 40)))


# ---------------------------------------------------------------- Landmark

@add("SM_Root_Landmark", light=8000, picture=2048, cage=9.0)
def landmark(h):
    """The Drinker: a fist of roots that tore a lamp tower out of its street and drinks from the well below it."""
    k = h.k
    tilt = T(8, -6, 352) @ RX(-7) @ RY(9)
    m = np.array(tilt)
    S = hc.Stones(5)
    half = math.pi * 72
    zs = [0, 32, 62, 96, 126, 160, 190, 222, 250]
    for i, (a, b) in enumerate(zip(zs, zs[1:])):
        c = -half + (28 if i % 2 else 0)
        S.course(a, b, [c + 2 * half / 8 * (j + (0 if i % 2 else 1)) for j in range(8 if i % 2 else 7)], half)

    def radius(a, z):
        U = np.where(a > math.pi, a - TAU, a) * 72
        who, inside, own, mu, mv, rim = S.read(U, z, 0.8, 1.6, 4, half)
        relief, joint = hc.stone_relief(U, z, inside, own, 6, r=4, joint=5, proud=2.2, rough=1.0, chip=1.3, split=0.7, crack=0.5, still=sm(0, 20, half - np.abs(U)), pillow=1.2, mu=mu, mv=mv)
        torn = 12 * sm(30, 0, z) * np.clip(0.5 + pn(np.stack([U, 0 * U], -1), 30, 3), 0, 1.4)
        return 74 - 6 * z / 250 + relief - torn
    h.drum(radius, 0, 250, 210, 110, mat="Slate", bend=lambda P: P @ m[:3, :3].T + m[:3, 3], cover=0.25, part=0.2)
    k.lathe([(68, 246), (82, 250), (84, 254), (84, 262), (78, 266), (0, 266)], 56, M=tilt, mat="Slate", ang=40)          # gallery
    for i in range(16):
        a = 22.5 * i
        if i in (5, 6):
            continue
        k.sweep([polar(80, a, 266), polar(80, a, 290)], 1.6, 8, M=tilt, mat="Rust")
    a = np.linspace(math.radians(158), math.radians(158 + 300), 70)
    k.sweep([(80 * math.cos(q), 80 * math.sin(q), 290) for q in a], 2.2, 9, M=tilt, mat="Rust")
    k.lathe([(44, 266), (44, 326), (0, 326)], 8, M=tilt, mat="Amber", ang=30, spin=22.5)            # lamp room
    for i in range(8):
        k.sweep([polar(45.5, 45 * i + 22.5, 266), polar(45.5, 45 * i + 22.5, 328)], 2.6, 9, M=tilt, mat="Brass")
    for z in (268, 296, 326):
        k.lathe([(43, -2), (48, -2), (48, 2), (43, 2)], 8, M=tilt @ T(0, 0, z), closed=True, mat="Brass", ang=30, spin=22.5)
    cone = [(60, 324), (61, 328), (46, 346), (28, 366), (12, 384), (4, 392), (4, 398), (7, 402), (5, 408), (0, 412)]
    k.lathe(cone, 64, M=tilt, mat="Brass", ang=30, lobe=lambda a, t: 1 + 0.02 * math.cos(16 * a) * (t < 0.6))
    for i in range(16):
        k.sweep([polar(r * 1.02, 22.5 * i, z + 1) for r, z in ((60, 328), (46, 346), (28, 366), (12, 384))], 1.3, 7, M=tilt, mat="Brass")
    for a, z, w, hh in ((8, 40, 15, 62), (98, 120, 11, 40), (196, 60, 11, 40), (300, 134, 11, 40), (40, 172, 10, 34), (250, 180, 10, 34)):    # door and windows
        M = tilt @ RZ(a) @ T(71 - 6 * z / 250, 0, z)
        pts = [(-w, 0), (w, 0)] + [(w * math.cos(math.pi * i / 10), hh - w + w * math.sin(math.pi * i / 10)) for i in range(11)]
        face = M @ RZ(90) @ RX(90)
        k.plate([(x * 1.32, y * 1.10 - 2) for x, y in pts], 9, M=face @ T(0, 0, 1), c=1.6, mat="Slate", sh=0.95)
        k.plate(pts, 9, M=face @ T(0, 0, 2.6), c=0.4, mat="Amber", sh=0.72)
        k.box((3, 2.2, hh), M=M @ T(7.6, 0, hh / 2), c=0.4, mat="Wood")
        k.box((3, 2 * w, 2.2), M=M @ T(7.6, 0, hh * 0.5), c=0.4, mat="Wood")
    # The fist.
    R = Roots(180)
    c = lambda rho, a, z: (rho * math.cos(math.radians(a)), rho * math.sin(math.radians(a)), z)
    on = lambda rho, a, z: tuple(tilt @ Vector(polar(rho, a, z)))
    bigs = []
    for i in range(9):
        a = 40 * i + 6 * math.sin(i * 2.3)
        r = (34, 26, 30, 36, 25, 31, 27, 35, 28)[i]
        top = (150, 210, 96, 230, 176, 120, 236, 160, 110)[i]
        P = R.add([c(298, a - 14, -26), c(266, a - 10, 60), c(206, a - 4, 178), c(150, a + 2, 268), c(104, a + 10, 336), on(84, a + 26, 30), on(82, a + 48, top * 0.55), on(80, a + 74, top)], [r * 1.35, r * 1.1, r, r * 0.92, r * 0.8, r * 0.62, r * 0.45, r * 0.10], amount=12)
        bigs.append(P)
        for g in (-1, 1):
            R.add([c(272, a - 10, 54), c(296, a - 11 + g * 7, 22), c(316, a - 12 + g * 11, -14)], [r * 0.62, r * 0.5, r * 0.3], amount=4)
        if i % 3 == 1:                                         # a free arm that looks for the light
            R.add([on(82, a + 30, 60), c(170, a + 34, 520), c(196, a + 44, 640), c(150, a + 58, 748), c(96, a + 72, 800)], [r * 0.5, r * 0.46, r * 0.36, r * 0.22, r * 0.05], amount=14)
    for i in range(8):                                         # the drinkers: down into the well
        a = 45 * i + 20
        R.add([c(118, a, 330), c(74, a + 20, 262), c(42, a + 50, 170), c(34, a + 78, 90), c(40, a + 92, 6)], [15, 17, 15, 10, 4], amount=9)
    h.roots(R, 5.6, 1.6, clip=((-329, -329, -1), (329, 329, 819)), cover=lambda P: 0.45 * sm(0.05, 0.45, pn(P, 90, 3)) + 0.3 * sm(500, 700, P[:, 2]), coarse=1.1)
    for i in range(16):                                        # the ring of the well
        halls.polar_block(h, 92, 128, 22.5 * i + 0.4, 22.5 * i + 22.1, 0, 30 + 2 * math.sin(i * 2), 4.0, 50 + i, mat="Slate", cover=0.3)
    k.lathe([(94, 3), (0, 3)], 40, mat="Silt", sh=0.12)
    rng = random.Random(3)
    for i in range(12):
        P = bigs[i % 9]
        p = P[int(len(P) * (0.42 + 0.04 * (i % 4)))]
        hair(h, p - np.array([0, 0, 22]), 9, 120, 1, 1.5, i, 0.18)
    for i in range(9):
        P = bigs[i]
        p = P[int(len(P) * 0.30)]
        d = np.array([p[0], p[1], 0]) / np.hypot(p[0], p[1])
        bud(h, tuple(p + d * 32 + np.array([0, 0, 14])), 1.5, (d[0], d[1], 0.9), 0.25 * (i % 3), i)
    for i in range(7):                                         # rubble of the street
        q = polar(rng.uniform(170, 240), 51 * i + 24, 8)
        boulder(h, q, (rng.uniform(34, 60), rng.uniform(30, 44), rng.uniform(22, 34)), i + 3, voxel=3.0)
    soil(h, [(*polar(262, 40 * i, 0), 130, 120, 40) for i in range(9)], 4.5, 2.0, ((-329, -329, -1), (329, 329, 80)))


@add("SM_Root_Landmark_Water", "Water", hit="Off", water=True)
def landmark_water(h):
    """Water for SM_Root_Landmark, same origin."""
    h.k.lathe([(93, 15), (50, 15.2), (0, 15.3)], 50, mat="Water")


# ---------------------------------------------------------------- Props

def staves(h, M, r0, r1, hh, n=14, t=2.4, seed=1, cover=0.2):
    """Bucket: straight staves, wider above."""
    m = np.array(M)
    for i in range(n):
        def fn(U, V, i=i):
            a = TAU * (i + V) / n
            R = (r0 + (r1 - r0) * U) * math.cos(math.pi / n) / np.cos((V - 0.5) * TAU / n)
            return np.stack([R * np.cos(a), R * np.sin(a), hh * U], -1) @ m[:3, :3].T + m[:3, 3]
        h.strake(fn, 0, 1 - 0.03 * ((i * 7) % 3) / 3, 1, 0, 18, 3, t, seed=seed + i * 1.3, shade=0.78 + 0.22 * ((i * 0.618) % 1), cover=cover, gnaw=0.4)
    h.k.lathe([(r0 - 1, 2), (0, 2)], 24, M=M, mat="Wood", sh=0.5)


@add("SM_Root_Bucket", light=4000)
def p_bucket(h):
    """A well bucket with its rope, set down for good; hair roots have found it."""
    M = T(0, 0, 0) @ RY(4)
    staves(h, M, 19, 24, 40, seed=2)
    k = h.k
    for q in (0.14, 0.52, 0.88):
        r = lerp(19, 24, q)
        k.lathe([(r - 1, -2), (r + 1.0, -2), (r + 1.2, 2), (r - 1, 2)], 44, M=M @ T(0, 0, 40 * q), mat="Rust", ang=40)
    for s in (-1, 1):
        k.box((3, 7, 14), M=M @ T(0, s * 25, 38) @ RZ(90), c=0.8, mat="Rust")
    k.sweep(curve([M @ Vector(p) for p in ((0, -26, 41), (14, -20, 54), (22, 0, 60), (14, 20, 54), (0, 26, 41))], 24), 1.4, 10, mat="Rust")
    h.coil((34, 26, 0), 17, 3.0, 1.9, seed=3)
    h.rope([(24, 0, 58), (32, 4, 40), (38, 16, 8), (40, 34, 2), (30, 42, 1.9)], 1.9, seed=4)
    R = Roots(200)
    for i in range(4):
        a = 90 * i + 30
        R.add([polar(38, a, -5), polar(26, a + 12, 7), polar(25.5, a + 40, 20), polar(26, a + 62, 34), polar(18, a + 70, 40)], [3.6, 3.2, 2.2, 1.4, 0.5], amount=1.5)
    h.roots(R, 1.1, 1.0, cover=0.2)


def bud_plant(h, open_):
    R = Roots(210)
    P = R.add([(0, 0, -8), (4, 2, 14), (-2, 0, 32), (0, 0, 46)], [9, 7, 5.6, 6.4], amount=2)
    for i in range(7):
        a = 360 / 7 * i
        R.add([polar(5, a, 14), polar(20, a + 10, 11), polar(34, a + 18, 3), polar(42, a + 22, -6)], [6.4, 5, 3.4, 1.8], amount=3)
    h.roots(R, 1.25, 1.15, cover=lambda P: 0.4 * sm(0.05, 0.45, pn(P, 26, 3)))
    bud(h, (0, 0, 46), 1.75, (0.10, 0, 1), open_, 2, 7)
    for i, (a, q, z, s) in enumerate(((40, 30, 12, 0.62), (170, 32, 11, 0.7), (290, 31, 12, 0.55))):
        bud(h, polar(q, a, z), s, (math.cos(math.radians(a)) * 0.5, math.sin(math.radians(a)) * 0.5, 1), open_ * 0.8, i + 3)
    soil(h, [(0, 0, 0, 74, 70, 14)], 1.8, 0.8)


@add("SM_Root_BudShut", light=4600, pale=True, hit="Off")
def p_bud(h):
    """A healing bud, still shut."""
    bud_plant(h, 0.0)


@add("SM_Root_BudOpen", light=4600, pale=True, hit="Off")
def p_bud_open(h):
    """The same bud, open."""
    bud_plant(h, 1.0)


@add("SM_Root_Shelf", light=7600)
def p_shelf(h):
    """A fallen length of root with shelves of pale fungus."""
    R = Roots(220)
    P = R.add([(-78, -10, 22), (-26, 4, 25), (30, -4, 24), (76, 8, 20)], [21, 23, 20, 17], amount=4, seg=30)
    R.add([(20, 6, 34), (34, 30, 48), (44, 52, 34)], [9, 7, 4], amount=3)
    R.add([(-40, -12, 24), (-46, -36, 14), (-40, -56, -6)], [9, 7, 4], amount=3)
    ends = [(P[0], (P[0] - P[1]) / np.linalg.norm(P[0] - P[1])), (P[-1], (P[-1] - P[-2]) / np.linalg.norm(P[-1] - P[-2]))]

    def sawn(V):                                               # both ends are cut flat before the discs go on
        for p, d in ends:
            near = np.linalg.norm(V - p, axis=1) < 34
            V = V - np.where(near, np.maximum(0, (V - p) @ d), 0)[:, None] * d
        return V
    h.roots(R, 1.7, 1.2, cover=lambda V: 0.55 * sm(0.0, 0.4, pn(V, 34, 3)), bend=sawn)
    for i, (p, d) in enumerate(ends):
        rings(h, aim(Vector(tuple(d)), tuple(p + d * 3.0)), float(R.lines[0]["R"][-i]) * 0.98, seed=1 + 2 * i, cover=0.1)
    rng = random.Random(4)
    for tier in range(6):                                      # brackets one over the other, thin, banded, their rims light
        u = (0.12, 0.24, 0.33, 0.52, 0.71, 0.84)[tier]
        q = P[int(u * (len(P) - 1))]
        g = 1 if tier % 2 else -1
        for lay in range((3, 2, 2, 3, 3, 1)[tier]):
            el = (58, 30, 2)[lay] + rng.uniform(-6, 6)
            s = (13, 19, 25)[lay] * rng.uniform(0.86, 1.15)
            n = Vector((0, g * math.cos(math.radians(el)), math.sin(math.radians(el))))
            M = T(*(Vector(tuple(q)) + Vector((rng.uniform(-7, 7), 0, 0)) + n * 17)) @ RZ(90 * g + rng.uniform(-16, 16)) @ RY(rng.uniform(4, 11))
            m = np.array(M)

            def fn(D, s=s, m=m, i=tier * 3 + lay):
                a = np.arctan2(D[..., 1], D[..., 0])
                r = s * (1 + 0.07 * np.sin(5 * a + i) + 0.04 * np.sin(11 * a + 2 * i)) * np.where(D[..., 0] < 0, 0.5, 1)
                rho = np.hypot(D[..., 0], D[..., 1])
                up = D[..., 2] > 0
                out = r / np.sqrt(rho ** 2 + (D[..., 2] / np.where(up, 0.16, 0.10)) ** 2)
                far = np.clip(out * rho / np.maximum(r, 1), 0, 1)      # 0 at the root of the shelf, 1 at its rim
                band = 0.5 + 0.5 * np.sin(far * 21 + 0.6 * np.sin(4 * a + i))
                return dict(h=out * (1 + 0.02 * band * up), shade=np.where(up, 0.42 + 0.22 * band * (1 - far) + 0.55 * sm(0.62, 0.97, far), 0.5), part=0.03 * (tier * 3 + lay), cover=0.0)
            n0 = len(h.V)
            h.globe(fn, 44, 26)
            h.M[-1][:] = h.slot("Shell")
            h.V[n0] = h.V[n0] @ m[:3, :3].T + m[:3, 3]
    soil(h, [(0, 0, 0, 170, 60, 14)], 2.2, 0.8)


@add("SM_Root_Ladder", light=4200)
def p_ladder(h):
    """Rungs tied between two roots, leaning to -X."""
    R = Roots(230)
    at = lambda z, y: (34 - 74 * z / 280, y, z)
    for s in (-1, 1):
        P = R.add([(38, s * 24, -10), at(60, s * 22), at(140, s * 24), at(210, s * 21), at(280, s * 23)], [5.4, 4.6, 4.2, 3.8, 3.4], amount=3)
        R.add([at(262, s * 23), (-44, s * 30, 290), (-60, s * 36, 284)], [3.4, 2.6, 1], amount=2)
    h.roots(R, 1.3, 1.1, cover=0.25)
    for i in range(9):
        z = 24 + 29 * i
        p, q = Vector(at(z, -30)), Vector(at(z + 2 * math.sin(i * 2), 30))
        if i == 5:
            q = p.lerp(q, 0.55) - Vector((0, 0, 10))
        h.pole([p, q], [2.6, 2.9, 2.5], "Bone", i, 12, shade=0.9)
        for s in (-1, 1):
            if i == 5 and s > 0:
                continue
            c = Vector(at(z, s * 23))
            h.rope([c + Vector((6.4 * math.cos(a), 1.6 * math.sin(a * 0.5) * s, 5.0 * math.sin(a))) for a in np.linspace(0, 3 * TAU, 60)], 0.9, seed=i, raw=True)


@add("SM_Root_HangLamp", light=4000, pivot="Top", hit="Off")
def p_hang(h):
    """A brass lamp that a root has taken in its fingers. Hangs from its origin."""
    R = Roots(240)
    P = R.add([(0, 0, 8), (4, 2, -30), (-3, -2, -62), (0, 0, -90)], [6, 4.6, 4, 4.6], amount=2, seg=14)
    for i in range(6):
        a = 60 * i
        R.add([(0, 0, -84), polar(9, a, -96), polar(16, a + 12, -114), polar(15.5, a + 30, -136), polar(6, a + 48, -150)], [3.4, 3.0, 2.4, 1.8, 0.5], amount=1.4)
    h.roots(R, 1.0, 1.1, cover=0.25)
    lamp(h, (0, 0, -120), 1.35, 0)
    hair(h, (0, 0, -146), 9, 44, 1, 0.6, 3, 0.2)
    hair(h, (3, 2, -34), 6, 30, 1, 0.6, 4, 0.35)


@add("SM_Root_Cocoon", "Linen", light=4600)
def p_cocoon(h):
    """A spindle of threads as tall as a man, held up by roots. Something long lies in it."""
    def radius(a, z):
        t = (z - 8) / 170
        r = 31 * np.clip(np.sin(np.pi * np.clip(0.05 + 0.92 * t, 0, 1)), 0, 1) ** 0.62 * (1 - 0.10 * t)
        P = np.stack([np.cos(a) * 30, np.sin(a) * 30, z], -1)
        w = z + 9 * np.sin(a + 1) + 5 * np.sin(2 * a)
        w2 = z - 13 * np.sin(a + 2.4)
        r = r + 1.1 * np.abs(np.sin(w * 0.55 + pn(P, 20, 3) * 2)) + 0.9 * np.abs(np.sin(w2 * 0.8 + 2 * pn(P, 14, 5))) + 2.4 * pn(P, 34, 6)
        return np.maximum(r, 0.8)
    h.drum(radius, 8, 178, 150, 130, mat="Linen", shade=lambda P: 0.72 + 0.28 * sm(-0.3, 0.3, pn(P, 12, 4)), cover=0.2)
    R = Roots(250)
    for i in range(5):
        a = 72 * i
        R.add([polar(52, a - 16, -8), polar(46, a - 6, 30), polar(38, a + 8, 84), polar(33, a + 26, 134), polar(14, a + 52, 176), polar(8, a + 80, 198)], [7.4, 6.4, 5, 4, 3, 1], amount=3)
    h.roots(R, 1.6, 1.15, cover=0.25)
    rng = np.random.default_rng(3)
    for i in range(18):
        a = rng.uniform(0, 360)
        z = rng.uniform(30, 160)
        b = a + rng.uniform(24, 60)
        h.tube(np.array([tuple(p) for p in curve([polar(27, a, z), polar(38, (a + b) / 2, z + rng.uniform(-18, 18)), polar(42, b, z + rng.uniform(-30, 30))], 12)]), [0.6, 0.45, 0.6], 6, "Linen", 0.0, 5)
    soil(h, [(0, 0, 0, 90, 90, 16)], 2.0, 0.9)


@add("SM_Root_Pump", "Brass", light=4600)
def p_pump(h):
    """A hand pump of the wardens on a slab; a root has grown up its spout."""
    q = np.array([74, 62, 11])
    h.stone(-q / 2, q / 2, 1.8, r=3, rough=0.8, bites=2, corners=2, skip=(), seed=3, mat="Slate", M=T(0, 0, 5.5), cover=0.3)
    k = h.k
    k.lathe([(17, 11), (18, 13), (16, 17), (11, 20), (10, 26), (10, 78), (13, 81), (14, 88), (12, 92), (11, 96), (7, 104), (3.4, 107), (3.4, 114)], 48, mat="Brass", ang=40)
    for z in (34, 62):
        k.torus(10.4, 1.3, (0, 0, z), seg=40, sides=8, mat="Brass")
    k.sweep(curve([(9, 0, 72), (24, 0, 74), (34, 0, 68), (36, 0, 56)], 24), [5.4, 5, 5, 5.8], 18, mat="Brass")
    k.lathe([(4.4, 0), (6.6, 0), (6.8, 3), (4.4, 3)], 24, (36, 0, 53), closed=True, mat="Brass", ang=40)
    h.pole([(0, 0, 104), (0, 0, 126)], 1.9, "Steel", 3, 8)
    k.sweep(curve([(4, 0, 125), (-14, 0, 127), (-40, 0, 112), (-54, 0, 84), (-58, 0, 60)], 30), [2.8, 2.6, 2.4, 2.2, 3.2], 12, mat="Rust")
    k.box((10, 7, 10), (0, 0, 126), c=1.6, mat="Rust")
    k.box((5, 5, 30), (-15, 0, 108), c=1, mat="Rust")
    gauge(h, T(0, 11, 70) @ RX(-90), 7, needle=150)
    for i in range(4):
        k.lathe([(3, 11), (3, 14), (1.6, 15), (0, 15)], 6, (*polar(26, 90 * i + 45)[:2], 0), mat="Steel")
    R = Roots(260)
    R.add([(44, 26, -8), (42, 14, 18), (36, 2, 42), (36, 0, 60)], [6, 5, 4, 3], amount=2)
    R.add([(-30, 30, -6), (-14, 18, 14), (6, 14, 30), (13, -2, 50), (0, -13, 70), (-12, -2, 86)], [5, 4.4, 3.6, 3, 2, 0.6], amount=1.6)
    h.roots(R, 1.15, 1.1, cover=0.2)
    soil(h, [(0, 0, -2, 104, 92, 14)], 2.0, 0.8)


@add("SM_Root_Stake", light=3400)
def p_stake(h):
    """Depth marker of the wardens: a post with brass plates, one for each level, and a bell."""
    k = h.k
    h.pole([(0, 0, -4), (2, 0, 80), (0, 0, 168)], [7, 6.4, 5.8], "Wood", 4, 34, amount=1.2, cover=0.2)
    for i, z in enumerate((46, 84, 122)):
        k.lathe([(5.6, -7), (7.4, -7), (7.6, 7), (5.6, 7)], 32, (1.4, 0, z), mat="Brass", ang=40)
        for j in range(i + 1):
            k.box((1.0, 2.0, 9), (9.0, -4 + 4 * j - 2 * i + 4 - 0, z), c=0.3, mat="Rust", sh=0.5)
        k.plate([(-13, -6), (9, -6), (16, 0), (9, 6), (-13, 6)], 1.8, M=T(1, 0, z + 14) @ RZ((40, 160, 285)[i]) @ T(18, 0, 0) @ RX(90), c=0.4, mat="Brass")
    k.sweep(curve([(0, 0, 160), (14, 0, 172), (24, 0, 168), (24, 0, 158)], 16), [1.8, 1.6, 1.4], 9, mat="Rust")
    k.lathe([(0, 157), (3, 156), (4.4, 151), (6.4, 144), (9, 141), (8.2, 140.6), (5, 146), (0, 150)], 30, (24, 0, 0), mat="Brass", ang=50)
    k.ball(3, (24, 0, 140), 12, 8, mat="Rust")
    h.rope([polar(7.2, 26 * i, 20 + 0.24 * i) for i in range(70)], 1.2, seed=2, raw=True)
    R = Roots(270)
    for i in range(5):
        R.add([polar(8, 72 * i, 24), polar(13, 72 * i + 16, 10), polar(24, 72 * i + 26, 2), polar(30, 72 * i + 32, -5)], [3.4, 3.4, 2.4, 1], amount=2)
    h.roots(R, 1.1, 1.0, cover=0.2)
    soil(h, [(0, 0, 0, 52, 50, 14)], 1.7, 0.8)


@add("SM_Root_Barrow", light=4600)
def p_barrow(h):
    """A barrow of cut root, its load rolled out; the wheel is a disc of the same wood."""
    k = h.k
    tilt = T(0, 0, 4) @ RY(-3)
    for s in (-1, 1):
        h.pole([tilt @ Vector((-88, s * 25, 40)), tilt @ Vector((-20, s * 21, 27)), tilt @ Vector((60, s * 9, 18))], [2.8, 3.6, 3], "Wood", 4 + s, 24, amount=0.8)
        h.plank((6, 6, 30), tilt @ T(-34, s * 23, 14) @ RX(-s * 8), seed=s + 3)
        for j in range(3):
            h.plank((84 - 6 * j, 3.4, 10.4), tilt @ T(-6, s * (23 + 3.2 * j), 36 + 10.5 * j) @ RX(-s * 17), seed=j * 2 + s + 20)
    for j in range(5):
        h.plank((80, 8.6, 3.4), tilt @ T(-8, -18 + 9 * j, 31), seed=j + 40)
    for x, a in ((-47, -10), (33, 14)):
        for j in range(3):
            h.plank((3.4, 46 + 6 * j, 10.4), tilt @ T(x + (3 if x > 0 else -2) * j, 0, 36 + 10.5 * j) @ RY(a), seed=j + x)
    m = tilt @ T(62, 0, 13) @ RX(90)
    k.lathe([(17, -4.6), (18, -3.6), (18, 3.6), (17, 4.6)], 44, M=m, mat="Rust", ang=40)
    rings(h, m @ T(0, 0, 4.4), 16.6, seed=3, cover=0.1)
    rings(h, m @ RX(180) @ T(0, 0, 4.4), 16.6, seed=5, cover=0.1)
    k.tube(2.0, 26, M=m @ T(0, 0, -13), seg=14, mat="Rust")
    R = Roots(280)
    lens = []
    for i, (x, y, z, a, L, r) in enumerate(((-20, -10, 44, 8, 60, 8), (-10, 8, 44, -6, 66, 9), (-14, 0, 58, 14, 58, 7.6), (28, -48, 8, 50, 56, 8.4), (-24, 52, 7, 20, 48, 7.4))):
        d = np.array([math.cos(math.radians(a)), math.sin(math.radians(a)), 0]) * L / 2
        P = R.add([np.array([x, y, z]) - d, np.array([x, y, z + 1.5]), np.array([x, y, z]) + d], [r, r * 0.95, r * 0.9], amount=1.5)
        lens.append((P, r))
    h.roots(R, 1.4, 1.1, cover=0.2)
    for i, (P, r) in enumerate(lens):
        for s, p, d in ((1, P[-1], P[-1] - P[-2]), (-1, P[0], P[0] - P[1])):
            rings(h, aim(Vector(tuple(d)), tuple(p + d / np.linalg.norm(d) * 1.0)), r * 0.86, seed=i + s, cover=0.0)


@add("SM_Root_Curtain", "Linen", light=4600, pivot="Top", hit="Off")
def p_curtain(h):
    """Hair roots that hang down like a curtain. Origin in the middle of the upper edge, hangs along Y."""
    R = Roots(290)
    R.add([(0, -88, 2), (3, -40, -6), (-3, 10, -3), (2, 88, 1)], [6, 8, 7, 5], amount=3, n=40)
    P = R.lines[0]["P"]
    rng = np.random.default_rng(5)
    for i in range(12):
        y = -80 + 14.4 * i
        L = 130 + 110 * abs(math.sin(i * 1.9))
        R.add([(0, y, -6), (rng.uniform(-5, 5), y + rng.uniform(-7, 7), -L * 0.35), (rng.uniform(-6, 6), y + rng.uniform(-9, 9), -L * 0.7), (rng.uniform(-5, 5), y + rng.uniform(-10, 10), -L)], [3.4, 2.6, 1.8, 0.5], amount=4, seg=10)
    h.roots(R, 1.35, 1.0, cover=0.3)
    for i in range(96):
        y = -84 + 168 * ((i * 0.618034) % 1.0)
        L = rng.uniform(80, 262)
        x = rng.uniform(-5, 5)
        s = rng.uniform(-9, 9)
        pts = [(x * 0.3, y, -5), (x, y + s * 0.3, -L * 0.3), (x * 1.4, y - s * 0.4, -L * 0.65), (x + rng.uniform(-4, 4), y + s, -L)]
        h.tube(np.array([tuple(p) for p in curve(pts, 30)]), [0.95, 0.75, 0.55, 0.2], 6, "Linen", 0.06, 6, seed=i, shade=rng.uniform(0.55, 1.0))


@add("SM_Root_Stump", light=4600)
def p_stump(h):
    """The stump of a root, sawn flat, a wedge and a long saw left in it."""
    R = Roots(300)
    R.add([(0, 0, -10), (2, 0, 20), (0, 2, 50)], [46, 38, 36], amount=2, seg=40)
    for i in range(8):
        a = 45 * i + 8 * math.sin(i)
        R.add([polar(26, a, 34), polar(48, a + 4, 16), polar(66, a + 10, 2), polar(76, a + 14, -10)], [14, 12, 8, 4], amount=4)

    h.roots(R, 1.8, 1.25, clip=((-90, -90, -1), (90, 90, 49)), cover=lambda P: 0.5 * sm(0.05, 0.45, pn(P, 34, 3)))
    rings(h, T(0, 1, 50.2), 36, seed=2, cover=0.25)
    k = h.k
    k.plate([(0, 0), (13, 0), (9, 20), (4, 20)], 6, M=T(8, -12, 52) @ RZ(25) @ RX(90), c=0.6, mat="Steel")
    teeth = [(-52, 12)] + [(-52 + 3.6 * i, 0 + (2.6 if i % 2 else 0) - 5 * math.sin(math.pi * i / 29)) for i in range(30)] + [(52, 12)]
    k.plate(teeth, 0.9, M=T(-10, 8, 52) @ RZ(-38) @ RX(82), c=0.15, mat="Steel")
    for s in (-1, 1):
        k.lathe([(2, 0), (2.6, 2), (2.0, 10), (2.7, 18), (0, 20)], 14, M=T(-10, 8, 52) @ RZ(-38) @ T(s * 52, -1, 8), mat="Wood")
    soil(h, [(0, 0, 0, 130, 130, 14)], 2.2, 0.9)


# ---------------------------------------------------------------- Rooms to look at

LAMPS = [((-860, 6, 130), 2.2e6, (1.0, 0.62, 0.28)), ((-520, 160, 170), 1.6e6, (0.75, 0.88, 0.82)), ((210, -190, 170), 1.6e6, (0.75, 0.88, 0.82)), ((-300, 260, 60), 0.5e6, (0.75, 0.88, 0.82))]
SCENES = {
    "root_room": dict(sky=(0.16, 0.22, 0.25), sky_power=0.9, sun=(0.35, 0.45, -0.82), sun_power=1.9, sun_colour=(0.70, 0.84, 0.92), at=(-330, 0, 40), far=1900, angle=52, lamps=LAMPS, things=[
        *[(("SM_Root_FloorPath" if j == 0 else "SM_Root_FloorAlt" if (i, j) in ((1, 1), (-1, -1), (0, 1)) else "SM_Root_Floor2" if (i * 2 + j) % 3 == 0 else "SM_Root_Floor"), 400 * i, 400 * j, 0 if j == 0 else 90 * ((i * 3 + j * 5) % 4)) for i in (-2, -1, 0, 1) for j in (-2, -1, 0, 1, 2)],
        *[("SM_Root_FloorAlt_Water", 400 * i, 400 * j, 0) for i, j in ((1, 1), (-1, -1), (0, 1))],
        *[(("SM_Root_Wall", "SM_Root_WallAlt", "SM_Root_Wall2", "SM_Root_Wall", "SM_Root_WallAlt")[j], -1020, -800 + 400 * j, 0) for j in range(5)],
        ("SM_Root_WallLow", 620, -400, 0), ("SM_Root_WallLow", 620, -800, 0), ("SM_Root_Pillar", -960, -200, 0), ("SM_Root_Pillar", -960, 200, 40), ("SM_Root_Light", -540, 160, 0), ("SM_Root_Light", 200, -190, 90),
        ("SM_Root_Big", -640, 520, 0), ("SM_Root_Tall", -760, -560, 0), ("SM_Root_Tall", -640, -680, 120), ("SM_Root_Low", -180, -560, 0), ("SM_Root_Low_Water", -180, -560, 0), ("SM_Root_Clutter", -120, -230, 0), ("SM_Root_Breakable", -300, 260, 0),
        ("SM_HazardSnare", 60, 250, 0), ("SM_HazardSnareShut", 260, 60, 0), ("SM_Root_BudOpen", 60, -330, 0), ("SM_Root_BudShut", 180, -420, 0), ("SM_Root_Stump", 360, -560, 0), ("SM_Root_Stake", -330, -170, 0), ("SM_Root_Cocoon", 330, -240, 0)]),
    "root_rooms": dict(sky=(0.16, 0.22, 0.25), sky_power=1.0, sun=(0.35, 0.45, -0.82), sun_power=2.2, sun_colour=(0.70, 0.84, 0.92), at=(-150, 0, 60), far=2300, angle=50, lamps=[((-460, 0, 300), 5e6, (1.0, 0.66, 0.32)), ((220, 480, 120), 2e6, (1.0, 0.66, 0.32)), ((-300, -460, 200), 2e6, (0.75, 0.88, 0.82))], things=[
        *[("SM_Root_Floor2" if (i * 2 + j * 3 + i * j) % 5 in (0, 2) else "SM_Root_Floor", 400 * i, 400 * j, 90 * ((i * 3 + j * 5 + i * j) % 4)) for i in (-3, -2, -1, 0, 1, 2) for j in (-3, -2, -1, 0, 1, 2, 3)],
        ("SM_Root_Landmark", -760, 0, 0), ("SM_Root_Landmark_Water", -760, 0, 0), ("SM_RootStair", 40, -640, 0), ("SM_WellMouth", 0, 560, 0), ("SM_WellMouth_Water", 0, 560, 0), ("SM_SapPress", 300, -60, 0), ("SM_RootDoor", -1000, 720, 0), ("SM_RootDoorHalf", -1000, 720, 0), ("SM_RootDoorHalf", -1000, 720, 180),
        ("SM_HazardTap", -180, -330, 0), ("SM_HazardTapRoot", -180, -330, 0, 60), ("SM_Root_Pump", 360, 260, 200), ("SM_Root_Barrow", -240, 260, 70), ("SM_Root_Bucket", 240, 420, 30), ("SM_Root_Shelf", 420, -420, 30), ("SM_Root_Cocoon", -520, -640, 0), ("SM_Root_Ladder", -560, 560, 0)]),
}
