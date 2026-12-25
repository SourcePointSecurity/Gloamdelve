"""The Salt Stair: a dry sea bed in steps, white under the sun, with stranded ships.

Shape language: salt grows in heads, lips and polygons, never in icicles or crystals of colour (that is the Frosted Pumps and the Glass Reef).
What people left is silver-grey timber, rust, rope and sailcloth. Lamplight only inside of lanterns and behind ship windows.
"""
import math
import random

import numpy as np

import kit_hd_core as hc
from art4b_lands import SC, RX, RY, RZ, T, TAU, Roots, Vector, aim, cells, curve, facets, fbm, lerp, mix, piece, pn, polar, pop, salt_skin, sm, wander
from kit_hd_parts import chain

PIECES = {}
add = lambda name, mat="Shell", light=4000, **kw: piece(PIECES, name, mat, light, **kw)


# ---------------------------------------------------------------- Shared

def lamp(h, at, s=1.0, hang=8.0, M=None, foot=True):
    """A ship's lantern: brass roof and foot, four bars, amber glass."""
    k = h.k
    m = (M or T()) @ T(*at) @ SC(s)
    k.lathe([(0, 15), (3.0, 14.6), (3.4, 12.5), (6.5, 11), (8.8, 8.0), (9.2, 7.2), (8.0, 7.0), (0, 7.0)], 28, M=m, mat="Brass", ang=40)
    k.lathe([(6.2, 7), (6.8, 3), (6.8, -4), (6.0, -8), (0, -8)], 24, M=m, mat="Amber", ang=70)
    k.lathe([(0, -8), (7.6, -8), (8.2, -9), (8.2, -11), (6.4, -12.4), (0, -12.6)], 28, M=m, mat="Brass", ang=40)
    for i in range(4):
        k.sweep([polar(7.4, 90 * i, -8.5), polar(8.0, 90 * i, -1), polar(7.4, 90 * i, 7.4)], 0.65, 7, M=m, mat="Brass")
    k.torus(7.9, 0.6, M=m @ T(0, 0, -1), seg=28, sides=7, mat="Brass")
    k.torus(2.6, 0.55, M=m @ T(0, 0, 17) @ RX(90), seg=16, sides=7, mat="Brass")
    if hang:
        k.sweep([(0, 0, 19), (0, 0, 19 + hang / s)], 0.5, 6, M=m, mat="Steel")


def anchor(h, M, s=1.0, mat="Rust", cover=0.2, stock=True):
    """Shank along Z with the ring on top, arms in YZ, crown at 0. About 150 s high."""
    m = np.array(M @ SC(s))
    at = lambda P: np.asarray(P, float) @ m[:3, :3].T + m[:3, 3]
    t = np.linspace(0, 1, 40)
    h.tube(at(np.stack([0 * t, 0 * t, 132 * t], -1)), [7.5 * s, 5.4 * s, 4.6 * s], 16, mat, 0.05, 9, cover=cover, seed=2)
    a = np.radians(np.linspace(-68, 68, 60))
    h.tube(at(np.stack([0 * a, 62 * np.sin(a), 62 - 66 * np.cos(a)], -1)), [2.5 * s, 5 * s, 8 * s, 5 * s, 2.5 * s], 16, mat, 0.05, 9, cover=cover, seed=3, up=(1, 0, 0))
    for q in (-1, 1):                                          # flukes
        c, d = math.sin(math.radians(50 * q)), math.cos(math.radians(50 * q))
        from mathutils import Matrix
        F = Matrix(((1, 0, 0, 0), (0, d * q, -c * 1.0, 57 * c), (0, c * q, d, 62 - 60 * d), (0, 0, 0, 1)))
        h.k.plate([(-7, -14), (7, -14), (15, -2), (12, 12), (0, 27), (-12, 12), (-15, -2)], 3.6, M=M @ SC(s) @ F, c=0.8, mat=mat)
    a = np.linspace(0, TAU, 40)
    h.tube(at(np.stack([0 * a, 11 * np.sin(a), 143 + 11 * np.cos(a)], -1)), 1.9 * s, 10, mat, 0.05, 8, end=False, up=(1, 0, 0))
    if stock:
        h.pole([at([(-44, 0, 120)])[0], at([(44, 0, 120)])[0]], [3.4 * s, 5.4 * s, 3.4 * s], "Wood", 4, cover=cover)
        for x in (-16, 16):
            h.k.torus(5.4 * s, 0.9 * s, M=M @ SC(s) @ T(x, 0, 120) @ RY(90) @ SC(1 / s), seg=20, sides=6, mat=mat)


CUBE = (np.array([(x, y, z) for x in (-.5, .5) for y in (-.5, .5) for z in (0, 1)], float),
        np.array([[0, 1, 3], [0, 3, 2], [4, 6, 7], [4, 7, 5], [0, 4, 5], [0, 5, 1], [2, 3, 7], [2, 7, 6], [1, 5, 7], [1, 7, 3]]))


def crystals(h, spots, mat="Shell"):
    """Small cubes of salt, grown into each other. spots: (x, y, z, size)."""
    frames = []
    for x, y, z, s in spots:
        for _ in range(h.rng.choice((2, 3, 4))):
            q = s * h.rng.uniform(0.5, 1.0)
            frames.append(T(x + h.rng.uniform(-s, s) * 0.6, y + h.rng.uniform(-s, s) * 0.6, z - q * 0.25) @ RZ(h.rng.uniform(0, 90)) @ RX(h.rng.uniform(-24, 24)) @ RY(h.rng.uniform(-24, 24)) @ SC(q))
    h.scatter(*CUBE, frames, mat, shade=(0.9, 1.0))


def block(h, size, M, seed=1.0, shade=1.0, mat="Shell"):
    """A sawn block of salt: flat sides with the lines of the saw, corners rubbed off."""
    s = np.array(size, float)

    def saw(X, N):
        return 0.35 * np.sin(X[:, 0] * 0.62 + X[:, 2] * 0.9 + 1.5 * pn(X, 30, seed)) * (np.abs(N[:, 1]) + np.abs(N[:, 2]) * 0.4) - 0.9 * np.clip(pn(X, 7, seed + 2) - 0.25, 0, 1)
    h.stone(-s / 2, s / 2, max(1.5, float(s.min()) / 14), r=2.4, rough=0.55, bites=1.2, corners=1.3, split=0.5, skip=(), seed=seed, mat=mat, shade=shade, crack=0.25, carve=saw, M=M)


def heap(h, balls, voxel=2.0, big=1.0, run=0.0, clip=None, seed=3.0, cover=0.0, layer=0.0, shade=1.0, fine=1.0, part=0.0):
    """Salt that has grown over a place. balls: (x, y, z, size x, y, z)."""
    rng = random.Random(int(seed * 31) + len(balls))

    def make(inner):
        for x, y, z, a, b, c in balls:
            if c > 0.8 * max(a, b) and c > 26:                 # a tall one is a cluster, not a gumdrop
                inner.k.ball((a * 1.35, b * 1.35, c * 0.95), (x, y, z), 22, 14, mat="Shell")
                for i in range(6):
                    w, t = rng.uniform(0, TAU), (i + 0.5) / 6
                    q = (1.02 - 0.75 * t) * 0.5
                    f = rng.uniform(0.34, 0.56)
                    inner.k.ball((a * f * 1.25, b * f * 1.25, max(a, b) * f * 1.5), (x + a * q * math.cos(w), y + b * q * math.sin(w), z + c * 0.62 * t), 16, 10, mat="Shell")
            else:
                inner.k.ball((a, b, c), (x, y, z), 22, 14, mat="Shell")
    return h.grown(make, voxel, salt_skin(big, fine, run, seed, layer), "Shell", 2, shade, cover, part, clip=clip)


def drift(h, humps, box, seed=3.0, res=1.6):
    """Loose salt blown against something: low, with a long run-out and wind ripples. humps: (x, y, spread x, spread y, height). box: x0, x1, y0, y1."""
    def fn(U, V):
        P = np.stack([U, V], -1)
        W = P + np.stack([9 * pn(P, 34, seed), 9 * pn(P, 34, seed + 1)], -1)
        H = 0
        for x, y, a, b, c in humps:
            q = ((W[..., 0] - x) / a) ** 2 + ((W[..., 1] - y) / b) ** 2
            H = np.maximum(H, c * np.exp(-1.5 * q)) + 0.25 * np.minimum(H, c * np.exp(-1.5 * q))
        rim = np.minimum(np.minimum(U - box[0], box[1] - U), np.minimum(V - box[2], box[3] - V))
        H = H * sm(2, 34, rim + 12 * pn(P, 26, seed + 6))
        t = (0.8 * W[..., 0] + 0.6 * W[..., 1]) / 11.0
        f = t - np.floor(t)
        ripple = np.where(f < 0.7, f / 0.7, (1 - f) / 0.3)
        on = sm(1.5, 5, H)
        return dict(h=H - 1.6 + on * (0.9 * ripple * sm(30, 8, H) + 1.2 * fbm(P, 17, seed + 3, 3) + 0.5 * fbm(P, 5, seed + 4, 2)), keep=H > 1.3, shade=0.90 + 0.10 * ripple, part=0.0)
    return h.field("z", *box, res, fn, "Shell")


def ring_heap(rng, r, count, size, high, z=0.0, squash=1.0):
    out = []
    for i in range(count):
        a = 360 / count * i + rng.uniform(-9, 9)
        q = r * rng.uniform(0.9, 1.1)
        s = size * rng.uniform(0.75, 1.2)
        out.append((q * math.cos(math.radians(a)), q * squash * math.sin(math.radians(a)), z, s, s, high * rng.uniform(0.7, 1.2)))
    return out


def broken(h, r, z0, z1, n=13, seed=1, M=None):
    """The torn end of a mast: staves of splinters of different height."""
    m = np.array(M) if M is not None else np.eye(4)
    for i in range(n):
        def fn(U, V, i=i):
            a = TAU * (i + V) / n + 0.05 * U * math.sin(i * 2.1)
            q = r * (1 - 0.10 * U + 0.09 * U * math.sin(i * 1.7))
            return np.stack([q * np.cos(a), q * np.sin(a), z0 + (z1 - z0) * U], -1) @ m[:3, :3].T + m[:3, 3]
        h.strake(fn, 0, 0.42 + 0.58 * abs(math.sin(i * 2.3 + seed)), 1, 0, 22, 5, r * 0.42, seed=seed + i * 1.9, shade=0.82 + 0.18 * ((i * 0.618) % 1), jag=(0, 0.42), gnaw=1.5)


def rust_bolts(h, spots, way=(1, 0, 0), r=1.5):
    for p in spots:
        h.k.rivet(p, way, r, mat="Rust", seg=10)


# ---------------------------------------------------------------- Floors

EDGE = [(s * 200.0, t) for s in (-1, 1) for t in (-200.0, -100.0, 0.0, 100.0, 200.0)] + [(t, s * 200.0) for s in (-1, 1) for t in (-100.0, 0.0, 100.0)]


def spots_for(seed, count, space):
    """Middles of the polygons. Those on the rim are the same on every tile, so a polygon runs on into the next one."""
    rng, out = random.Random(seed), []
    for _ in range(6000):
        q = (rng.uniform(-122, 122), rng.uniform(-122, 122))
        if len(out) < count and all(math.hypot(q[0] - x, q[1] - y) > space for x, y in out) and all(math.hypot(q[0] - x, q[1] - y) > 80 for x, y in EDGE):
            out.append(q)
    return EDGE + out


def quiet(U, V, reach):
    return sm(0, reach, 200 - np.maximum(np.abs(U), np.abs(V)))


def polygons(U, V, spots, seed, high=2.9, dish=1.0, grain=1.0, wide=3.6):
    """Salt polygons: (height, distance to the seam, number, rim cell?)."""
    P = np.stack([U, V], -1)
    who, d, _ = hc.paving(U, V, spots, wander=2.6, seed=seed)
    far, near = quiet(U, V, 60), quiet(U, V, 9)
    tall = 0.92 + far * (0.75 * pn(P, 44, seed + 3) + 0.2)
    crag = 0.5 + 0.5 * pop(P, 6.5, seed + 4)
    lip = np.exp(-((d - 2.8) / wide) ** 2)
    r = lip * high * tall * mix(0.86, 0.55 + 0.6 * crag, near)
    split = -2.1 * sm(1.3, 0.2, d) * mix(1, 0.6 + 0.6 * sm(-0.2, 0.3, pn(P, 26, seed + 5)), near)
    body = -1.35 * dish * sm(3, 26, d)
    skin = near * grain * (0.55 * pop(P, 9, seed + 6) * sm(34, 6, d) + 0.28 * fbm(P, 8, seed + 7, 3) + 0.30 * np.abs(pn(P, 17, seed + 8)))
    return -0.45 + r + split + body + skin, d, who, who < len(EDGE)


def bare(h, height, seed, count):
    rng = np.random.default_rng(seed)
    for i in range(count):
        x, y = rng.uniform(-170, 170, 2)
        s = rng.uniform(3, 8)
        z = float(height(np.array(x), np.array(y)))
        h.k.rock((s * 1.3, s, s * 0.7), (x, y, min(z + s * 0.12, 3.6 - s * 0.3)), 14, mat="Shell", sh=rng.uniform(0.86, 1.0))


@add("SM_Salt_Floor", light=3600)
def floor(h):
    """Dry salt in polygons, their rims pushed up where the plates press."""
    spots = spots_for(3, 9, 74)
    hc_under(h)
    own = np.random.default_rng(3).random(len(spots))

    def fn(U, V):
        H, d, who, rim = polygons(U, V, spots, 11)
        P = np.stack([U, V], -1)
        damp = 0.55 * sm(0.1, 0.5, pn(P, 90, 9)) * quiet(U, V, 70) * sm(4, 20, d)
        return dict(h=np.minimum(H, 2.6), part=np.where(rim, 0.0, 0.05 + 0.9 * own[who]), shade=0.80 + 0.20 * sm(0, 3, d), cover=damp)
    height = h.field("z", -200, 200, -200, 200, 1.7, fn)
    bare(h, height, 5, 9)
    crystals(h, [(x, y, float(height(np.array(x), np.array(y))), h.rng.uniform(2.0, 3.4)) for x, y in ((-62, 30), (48, -84), (96, 60), (-110, -96), (10, 120))])


@add("SM_Salt_Floor2", light=3600)
def floor2(h):
    """The quieter second floor: three broad plates, and loose salt that the wind laid over them in ripples."""
    spots = spots_for(17, 4, 104)
    hc_under(h)
    own = np.random.default_rng(5).random(len(spots))

    def fn(U, V):
        H, d, who, rim = polygons(U, V, spots, 11)
        P = np.stack([U, V], -1)
        a = 0.86 * U + 0.51 * V                                # down the wind
        b = -0.51 * U + 0.86 * V
        far = quiet(U, V, 64)
        lie = sm(-0.10, 0.22, pn(np.stack([a / 1.9, b], -1), 74, 23) + 0.20) * far
        t = (a + 9 * pn(P, 60, 25) + 3 * pn(P, 22, 26)) / 17.0
        f = t - np.floor(t)
        ripple = np.where(f < 0.72, f / 0.72, (1 - f) / 0.28) * (0.55 + 0.45 * sm(-0.3, 0.3, pn(P, 40, 27)))
        drift = 0.30 + 1.75 * ripple + 0.12 * fbm(P, 6, 28, 2)
        H = mix(H, np.maximum(drift, H - 1.2), lie)
        return dict(h=np.minimum(H, 2.6), part=np.where(rim, 0.0, 0.05 + 0.9 * own[who]), shade=mix(0.80 + 0.20 * sm(0, 3, d), 0.70 + 0.30 * ripple, lie), cover=0.5 * sm(0.1, 0.5, pn(P, 90, 9)) * quiet(U, V, 70) * sm(4, 20, d) * (1 - lie))
    height = h.field("z", -200, 200, -200, 200, 1.7, fn)
    bare(h, height, 9, 6)
    crystals(h, [(x, y, float(height(np.array(x), np.array(y))), h.rng.uniform(2.4, 4.6)) for x, y in ((-104, 78), (-92, 88), (-112, 92), (118, -64), (30, -120))])


def hc_under(h, mat="Silt"):
    h.k.box((400, 400, 12), (0, 0, -14), c=0, sh=0.4, mat=mat, part=0.0)


def thin(U, V, seed=21, spots=None):
    """The crust that does not carry: smooth, damp, low seams, round eyes where gas came up."""
    P = np.stack([U, V], -1)
    A, d0, _, _ = polygons(U, V, spots, seed)
    B, d, who, rim = polygons(U, V, spots, seed, 1.0, 0.45, 0.25, 2.4)
    s = quiet(U, V, 44)
    H = mix(A, B, s)
    rng = np.random.default_rng(seed)
    eye = np.full(U.shape, 99.0)
    for i in range(26):
        q = 150 * math.sqrt((i + 0.5) / 26)
        x, y, r = q * math.cos(2.4 * i) + rng.uniform(-9, 9), q * math.sin(2.4 * i) + rng.uniform(-9, 9), rng.uniform(4, 13)
        eye = np.minimum(eye, np.hypot(U - x, V - y) - r * (1 + 0.12 * pn(P, 11, i)))
    H = H + s * (0.9 * np.exp(-((eye - 1.2) / 1.5) ** 2) - 1.3 * sm(0.5, -1.2, eye) + 0.35 * np.cos(np.clip(eye, 0, 16) * 1.15) * sm(16, 3, eye) * (eye > 0))
    cover = s * (0.62 + 0.25 * pn(P, 50, 3)) + s * 0.5 * sm(1.0, -1, eye)
    shade = mix(0.80 + 0.2 * sm(0, 3, d0), 0.80 - 0.42 * sm(0.4, -1.4, eye), s)
    return dict(h=np.minimum(H, 2.5), part=0.0, shade=shade, cover=cover)


THIN = spots_for(8, 5, 100)


@add("SM_Salt_FloorAlt", light=3600)
def floor_alt(h):
    """Thin crust: damp, smooth, with round eyes of brine. The cell that may break."""
    hc_under(h)
    h.field("z", -200, 200, -200, 200, 1.7, lambda U, V: thin(U, V, 21, THIN))


HIT = (6.0, -8.0)
RAYS = 9


def star_cracks(U, V, seed=5):
    """One blow in the middle: rays that run out, and straight breaks between them. Returns the distance to the nearest crack,
    ring 0..3 (3 = still whole), number of the plate, way from the middle, angle from the middle of the sector."""
    P = np.stack([U, V], -1)
    u, v = U + 5 * pn(P, 30, 71) + 1.3 * pn(P, 8, 72) - HIT[0], V + 5 * pn(P, 30, 73) + 1.3 * pn(P, 8, 74) - HIT[1]
    rng = np.random.default_rng(seed)
    rays = np.sort((np.arange(RAYS) + rng.uniform(-0.22, 0.22, RAYS)) * TAU / RAYS)
    long = np.array([168, 128, 156, 140, 172, 126, 160, 134, 150.0])
    a, r = np.arctan2(v, u) % TAU, np.hypot(u, v)
    k = (np.searchsorted(rays, a) - 1) % RAYS
    lo, hi = rays[k], rays[(k + 1) % RAYS] + TAU * (k == RAYS - 1)
    aa = np.where(a < lo, a + TAU, a)
    mid, half = (lo + hi) / 2, (hi - lo) / 2
    da = aa - mid
    side = r * np.sin(np.clip(half - np.abs(da), 0, 1.5))      # to the nearer ray
    mine = np.where(da < 0, long[k], long[(k + 1) % RAYS])
    d = side + np.maximum(0, r - mine) * 0.5
    x = r * np.cos(da)                                         # breaks are straight lines across the sector
    cut = np.stack([R * (0.84 + 0.32 * hc.nhash(k, 0 * k + i, 0 * k, seed)) for i, R in enumerate((30, 72, 116))], -1)
    has = hc.nhash(k, 0 * k, 0 * k + 7, seed) > 0.34           # the outer break is not there in every sector
    cut[..., 2] = np.where(has, cut[..., 2], 999)
    for i in range(3):
        d = np.minimum(d, np.abs(x - cut[..., i]))
    ring = (x[..., None] > cut).sum(-1) + (~has & (x > cut[..., 1])) * 1
    return d, np.minimum(ring, 3), k, r, da


@add("SM_HazardCrust", light=5600, size=(400, 400, 20), pivot="Top")
def crust(h):
    """Thin crust after the first step: one star of cracks, its plates sink towards the middle, where the first ones are gone and brine stands."""
    hc_under(h)

    def fn(U, V):
        out = thin(U, V, 21, THIN)
        d, ring, k, r, da = star_cracks(U, V)
        s = quiet(U, V, 26)
        P = np.stack([U, V], -1)
        own = lambda n: hc.nhash(k, ring, 0 * k + n, 9)
        gone = (ring == 0) & (own(1) > 0.38) | (ring == 1) & (own(1) > 0.88)
        sink = np.select([ring == 0, ring == 1, ring == 2], [3.6, 2.3, 0.9], 0.0) * (0.7 + 0.6 * own(2))
        tip = np.select([ring == 0, ring == 1, ring == 2], [0.05, 0.055, 0.030], 0.0) * (r - np.select([ring == 0, ring == 1, ring == 2], [18, 52, 94], 0))      # inner side lower
        roll = np.where(ring < 3, (own(3) - 0.5) * 0.07 * r * np.sin(da), 0)
        wide = np.interp(r, [0, 60, 170], [3.4, 2.0, 0.7])
        gap = sm(wide, wide * 0.45, d) * sm(178, 150, r)
        lip = np.exp(-((d - wide - 1.2) / 1.3) ** 2) * (ring < 3) * 0.7
        H = np.minimum(out["h"], np.where(ring < 3, 0.4, 9)) + s * (np.maximum(tip, -4) - sink + roll + lip)
        H = np.where(gone, -7.2 + 0.3 * pn(P, 12, 3), H)
        H = mix(H, np.minimum(H, -6.6), gap * s)
        out["h"] = np.clip(H, -7.6, 2.6)
        wet = np.maximum(gone * 1.0, gap)
        out["shade"] = np.where(ring < 3, 0.98, out["shade"]) * (1 - 0.72 * s * wet) * (1 - 0.10 * s * (ring < 3) * own(4))
        out["shade"] = np.where(gone, 0.34 + 0.08 * pn(P, 14, 8), out["shade"])
        out["cover"] = mix(np.where(ring < 3, 0.12, out["cover"]) + s * 0.6 * np.exp(-np.clip(d - wide, 0, 30) / 4.0) * (ring < 3), 1.0, wet * s)
        out["mat"] = np.where(gone, h.slot("Silt"), h.slot("Shell"))      # dark, wet silt where plates are missing
        out["cover"] = np.where(gone, 0.35, out["cover"])
        return out
    h.field("z", -200, 200, -200, 200, 1.4, fn)


def hole(a):
    """Radius of the hole for an angle."""
    return 124 + 17 * np.sin(3 * a + 1) + 11 * np.sin(7 * a + 2.2) + 6 * np.sin(13 * a)


@add("SM_HazardCrustSunk", light=5600, size=(400, 400, 60), pivot="Top", boxes=[((400, 60, 20), (0, 170, -10)), ((400, 60, 20), (0, -170, -10)), ((60, 280, 20), (170, 0, -10)), ((60, 280, 20), (-170, 0, -10))])
def crust_sunk(h):
    """The crust after the third step: an open hole, plates tipped into it, brine below."""
    def fn(U, V):
        out = thin(U, V, 21, THIN)
        r, a = np.hypot(U, V), np.arctan2(V, U)
        gap = r - hole(a)
        out["h"] = np.minimum(out["h"] - 6 * sm(26, 0, gap) ** 2, 2.5)
        out["keep"] = gap > 0
        out["shade"] = out["shade"] * mix(1, 0.8, sm(6, 0, gap))
        return out
    h.field("z", -200, 200, -200, 200, 1.7, fn, skirt=-20)
    A = np.linspace(0, TAU, 241)
    Z = np.linspace(0, 1, 26)
    aa, zz = np.meshgrid(A, Z, indexing="ij")                 # layers of salt and silt in the wall of the hole
    R = hole(aa) + 2.5 + 11 * zz - 3.2 * hc.terraces(zz * 6 + 0.6 * np.sin(aa * 5), 0.12) + 2.2 * pn(np.stack([np.cos(aa) * 20, np.sin(aa) * 20, zz * 6], -1), 3, 5) * sm(0, 0.1, zz)
    z = -4.4 - 53.5 * zz
    V = np.stack([R * np.cos(aa), R * np.sin(aa), z], -1).reshape(-1, 3)
    i, j = np.meshgrid(np.arange(240), np.arange(25), indexing="ij")
    F = np.stack([i * 26 + j, i * 26 + j + 1, (i + 1) * 26 + j + 1, (i + 1) * 26 + j], -1).reshape(-1, 4)
    slot = np.where((zz.reshape(-1)[F[:, 0]] * 6 + 0.6 * np.sin(aa.reshape(-1)[F[:, 0]] * 5)) % 2 < 1.1, h.slot("Shell"), h.slot("Silt"))
    h.add(V, F, slot, 0.0, np.interp(zz.reshape(-1), [0, 1], [0.9, 0.42]), 0.5 * zz.reshape(-1))
    h.k.box((330, 330, 3), (0, 0, -58.4), c=0, mat="Silt", sh=0.35, part=0.0)
    for n, (deg, out, tip, w, l, turn) in enumerate(((20, 106, 38, 74, 62, 6), (82, 98, 58, 60, 74, -12), (140, 112, 30, 82, 58, 10), (205, 102, 52, 66, 70, -5), (262, 104, 34, 78, 60, 14), (318, 94, 64, 56, 80, -9), (50, 48, 14, 50, 46, 30), (230, 30, 20, 58, 44, 70))):
        deep = -13 - (0.55 * l * math.sin(math.radians(tip))) if n < 6 else -45
        M = T(*polar(out * 0.86, deg, deep)) @ RZ(deg + turn) @ RY(-tip)
        s = np.array([l, w, 5.6])
        h.stone(-s / 2, s / 2, 1.7, r=1.6, rough=0.8, bites=5, corners=3.4, split=0.5, skip=(), seed=n + 40, mat="Shell", crack=0.8, M=M, cover=0.25, carve=lambda X, N: 0.6 * pop(X, 8, 5) * (N[:, 2] > 0.5))


@add("SM_HazardCrustSunk_Water", "Water", size=(340, 340, 60), pivot="Top", hit="Off", water=True)
def crust_water(h):
    """Brine in the hole of SM_HazardCrustSunk, same origin."""
    h.k.lathe([(162, -46), (80, -45.6), (0, -45.4)], 60, mat="Water", lobe=lambda a, t: float(hole(np.array(a))) / 146 if t < 0.2 else 1)


@add("SM_Salt_FloorPath", "Wood", light=5200)
def floor_path(h):
    """Deck boards laid across the salt, sunk, with rope along both sides."""
    spots = EDGE + [(x, s * y) for s in (-1, 1) for x, y in ((-104, 116), (0, 104), (108, 118))]

    def fn(U, V):
        H, d, who, rim = polygons(U, V, spots, 31)
        lane = sm(112, 96, np.abs(V) + 5 * pn(np.stack([U, V], -1), 30, 2) * quiet(U, V, 30))
        H = mix(H, -4.2 + 0.5 * pn(np.stack([U, V], -1), 14, 4) * quiet(U, V, 12), lane) + 2.4 * np.exp(-((np.abs(V) - 108) / 9) ** 2) * (0.75 + 0.35 * pn(np.stack([U, V], -1), 22, 6) * quiet(U, V, 14))
        return dict(h=np.minimum(H, 2.6), part=0.0, shade=0.84 + 0.16 * sm(0, 3, d))
    hc_under(h)
    h.field("z", -200, 200, -200, 200, 2.0, fn, "Shell")
    for s in (-1, 1):
        h.k.box((400, 10, 4), (0, s * 62, -4.4), c=0.6, mat="Wood", sh=0.6, part=0.0)
    rng = np.random.default_rng(6)
    n = 16
    for i in range(n):
        x = -200 + 400 / n * (i + 0.5)
        w, L = 400 / n - rng.uniform(1.6, 3.0), 186 + rng.uniform(-15, 13)
        rim = i in (0, n - 1)
        M = T(x, 0 if rim else rng.uniform(-5, 5), -1.3 - (0 if rim else rng.uniform(0, 0.9))) @ RZ(0 if rim else rng.uniform(-1.6, 1.6)) @ RX(0 if rim else rng.uniform(-0.5, 0.5))
        if i in (5, 11):                                       # two of them broke
            for s, l in ((-1, 74 + 18 * (i == 5)), (1, 70)):
                h.plank((w, l, 4.4), M @ T(0, s * (94 - l / 2), 0) @ RX(-s * 1.2), seed=i + s * 0.3, gnaw=3, cover=0.1)
        else:
            h.plank((w, L, 4.4), M, seed=i * 1.7 + 1, cover=lambda P: 0.55 * sm(58, 96, np.abs(P[:, 1])) + 0.45 * sm(0.15, 0.5, pn(P, 46, 3)))
        rust_bolts(h, [(x + q * w * 0.25, s * 62, 0.9) for q in (-1, 1) for s in (-1, 1)], (0, 0, 1), 1.3)


# ---------------------------------------------------------------- Walls

STEPS = np.array([0, 62, 92, 164, 196, 276, 322.0])
BACK = np.array([13.8, 11.4, 7.6, 6.0, 1.8, 0.4])


def cliff(h, seed, hollow=None, top=True, res=1.6):
    """Layers of salt that step back upwards. Each has a lip with short curtains below it."""
    h.sill = "Shell"
    h.k.box((10, 400, 306), (-15, 0, 153), c=0, sh=0.5, part=0.0)

    def fn(U, W):
        P = np.stack([U, W], -1)
        s = sm(0, 34, 200 - np.abs(U))
        z = W + s * (26 * pn(P * np.array([1, 0.35]), 118, seed) + 9 * pn(P * np.array([1, 0.5]), 44, seed + 1) + 2.0 * pn(P, 15, seed + 1))
        i = np.clip(np.searchsorted(STEPS, z, side="right") - 1, 0, 5)
        lo, hi = STEPS[i], STEPS[i + 1]
        t = (z - lo) / (hi - lo)
        own = hc.nhash(i, 0 * i, 0 * i, seed)
        away = (hi - z)                                        # cm below the lip
        some = 0.25 + 0.95 * sm(-0.28, 0.3, pn(np.stack([U, i * 60.0], -1), 62, seed + 12))      # a lip comes and goes along its course
        lip = 6.6 * np.exp(-((away - 5) / 6.5) ** 2) * mix(0.7, some * (0.55 + 0.7 * np.abs(np.sin(U / (19 + 7 * own) + 5 * own + 1.4 * pn(P, 40, seed + 2)))), s)
        under = -3.4 * sm(7, 0.5, z - lo) * (i > 0)
        flow = 1 - np.abs(pn(np.stack([U / 5.4, W / 62, i * 7.0], -1), 1.0, seed + 3)) * 2.3
        curtain = 3.4 * np.clip(flow, -0.3, 1) * sm(70, 8, away * (0.7 + 0.8 * hc.nhash(np.floor(U / 27).astype(int), i, 0 * i, seed))) * some * s
        heads = 1.9 * pop(np.stack([U, W, 0 * U], -1), 10, seed + 4) * sm(0.62, 0.9, t) * s
        rough = 0.6 * fbm(P, 9, seed + 5, 3) * s
        fall = np.clip(pn(np.stack([U, W * 0.16], -1), 46, seed + 13) - 0.08, 0, 1) * 15             # whole curtains that run over several steps
        bulge = (3.4 * pn(P, 88, seed + 6) + fall) * s
        H = BACK[i] + lip + under + curtain + heads + rough + bulge
        dirt = np.where(own > 0.5, 0.52, 0.02) * (0.7 + 0.6 * pn(P * np.array([0.5, 1]), 22, seed + 7) * s) * sm(0.9, 0.55, t)
        out = dict(h=np.minimum(H, 19.5), part=0.0, shade=0.74 + 0.26 * sm(0.0, 0.25, t), cover=np.where(s > 0, dirt * s, 0))
        if hollow:
            hollow(U, W, out, s)
        return out
    height = h.field("x", -200, 200, 0, 312, res, fn, skirt=-12)
    if top:
        rng = random.Random(seed)
        balls = [(-6, y, 300, 34, 52, 30) for y in (-206, 206)] + [(rng.uniform(-9, -3), -178 + 27.4 * i, 300 + rng.uniform(-3, 5), rng.uniform(26, 38), rng.uniform(36, 58), rng.uniform(20, 36)) for i in range(14)]
        heap(h, balls + [(-4, 0, 298, 33, 460, 34)], 2.0, 1.1, 0.8, clip=((-20, -200, 284), (15, 200, 319.8)), seed=seed + 2)
    return height


def foot(h, seed, spots, high=26):
    rng = random.Random(seed)
    balls = [(8, y, 0, 24, w, high * rng.uniform(0.6, 1.2)) for y, w in spots]
    heap(h, balls, 1.9, 0.9, 0.4, clip=((-19, -199.5, 0), (19.8, 199.5, 60)), seed=seed)


@add("SM_Salt_Wall", light=6000)
def wall(h):
    """Cliff of salt in steps; each lip has let down short curtains."""
    cliff(h, 5)
    foot(h, 6, [(-150, 44), (-118, 30), (24, 52), (60, 34), (166, 40)])


@add("SM_Salt_Wall2", light=7000)
def wall2(h):
    """The same cliff with a rib of a ship and an anchor locked in it."""
    def hollow(U, W, out, s):
        d = np.hypot((U + 84) / 1.05, (W - 128) * 0.80) - 62
        out["h"] = out["h"] - 9.0 * sm(10, -12, d) * (0.8 + 0.4 * pn(np.stack([U, W], -1), 20, 5))
        out["cover"] = np.maximum(out["cover"], 0.45 * sm(8, -14, d))
    cliff(h, 9, hollow)
    anchor(h, T(9.5, -84, 62) @ RX(14), 0.92, cover=0.45, stock=False)
    for n, (y, lean, r) in enumerate(((62, 14, 8.5), (112, 6, 9.5), (158, -10, 8))):
        pts = [(2, y + lean, 0), (13.5, y + lean * 0.5, 80), (12.6, y - lean * 0.4, 170), (6, y - lean, 262 - 40 * (n % 2))]
        h.strake(lambda U, V, pts=pts, r=r: np.stack([np.interp(U, [0, .3, .65, 1], [p[0] for p in pts]) + 2.6 * np.sin(np.pi * V), np.interp(U, [0, .3, .65, 1], [p[1] for p in pts]) + (V - 0.5) * 2 * r, U * pts[-1][2]], -1),
                 0, 1, 1, 0, 60, 6, 9, seed=n + 60, cover=lambda P: 0.75 * sm(0.1, 0.4, pn(P, 40, 4)) + 0.8 * sm(60, 10, P[:, 2]), jag=(0, 0.16), gnaw=2)
        rust_bolts(h, [(17.6, y - 1, z) for z in (70, 140, 205)], r=1.7)
    foot(h, 12, [(-168, 40), (-84, 70), (62, 40), (112, 46), (160, 38)], 34)


@add("SM_Salt_WallAlt", "Wood", light=7600)
def wall_alt(h):
    """Side of a stranded ship: a hole in the planks, ribs and lamplight behind it."""
    h.sill = "Shell"
    k = h.k
    k.box((3, 400, 312), (-18.4, 0, 156), c=0, mat="Wood", sh=0.22, part=0.0)
    N = 12
    z0, z1 = 0, 306
    cy, cz, ry, rz = 46, 150, 66, 58

    def skin(U, V):                                            # U along y, V height
        return np.stack([4.0 + 9.5 * np.sin(np.pi * np.clip(V, 0, 1) ** 0.8) ** 0.8 + 0 * U, -200 + 400 * U, z0 + (z1 - z0) * V], -1)
    rng = random.Random(4)
    for i in range(N):
        v0, v1 = i / N, (i + 1) / N
        mid = lerp(z0, z1, (v0 + v1) / 2)
        q = 1 - ((mid - cz) / rz) ** 2
        cuts = [-200, *sorted(rng.sample((-150, -110, -40, 0, 70, 120, 160), 2)), 200] if q <= 0 else [-200, cy - ry * math.sqrt(q), cy + ry * math.sqrt(q), 200]
        for j, (a, b) in enumerate(zip(cuts, cuts[1:])):
            if q > 0 and j == 1:
                continue
            jag = (0, 0) if q <= 0 else ((0, 0.10) if j == 0 else (0.13, 0))
            lift = 1.3 * (i % 2)
            h.strake(lambda U, V, lift=lift: skin(U, V) + np.array([lift, 0, 0]), (a + 200.0) / 400, (b + 200.0) / 400, v0, v1, max(8, int((b - a) / 5)), 6, 4.0, seed=i * 3.3 + j, shade=rng.uniform(0.78, 1.0),
                     cover=lambda P: 0.95 * sm(118, 20, P[:, 2] + 40 * pn(P, 40, 7)) + 0.35 * sm(0.2, 0.5, pn(P, 34, 8)) + 0.7 * sm(276, 306, P[:, 2]), jag=jag, gnaw=2.0 if q > 0 else 0.6)
            if b - a > 60:
                rust_bolts(h, [(float(skin(np.array((y + 200) / 400), np.array((v0 + v1) / 2))[0]) + 1.4 + lift, y, mid) for y in np.arange(max(a, -190) + 12, min(b, 190) - 8, 42)], r=1.3)
    for y in (-8, 34, 76, 112):                                # frames inside
        h.plank((8, 12, 190), T(-9, y, 150) @ RX(2), seed=y, shade=0.6)
    h.plank((8, 160, 12), T(-11, cy, 112), seed=3, shade=0.6)
    lamp(h, (-4, 52, 160), 1.0, 26)
    k.box((1.0, 150, 130), (-16.2, cy, 150), c=0, mat="Amber", sh=0.16)
    for y in (-150, -84):                                      # round windows
        x = float(skin(np.array(0.2), np.array(196 / 306))[0]) + 1.6
        m = T(x, y, 196) @ RY(90)
        k.lathe([(19, -4), (20, 0), (19, 2.6), (15.5, 3.4), (13.6, 2.0), (13.6, -3)], 40, M=m, mat="Brass", ang=40)
        k.lathe([(13.4, -5), (14.2, 1.0), (10, 3.4), (5, 4.6), (0, 5.0)], 30, M=m, mat="Amber", sh=0.8)
        for a in range(8):
            k.rivet(m @ Vector(polar(17.4, 45 * a + 20, 3.0)), (1, 0, 0), 1.2, seg=8)
    for i, (y0, y1) in enumerate(((-200, -70), (-70, 66), (66, 200))):     # rail
        h.plank((37, y1 - y0 - (0 if i != 1 else 1.2), 11), T(-0.6, (y0 + y1) / 2, 312.6), seed=i + 70, r=2.4, cover=lambda P: 0.8 * sm(0.0, 0.4, pn(P, 44, 12)), gnaw=0.0, part=0.0)
    rng = random.Random(8)
    balls = [(8, y, 0, 26, 60, 34) for y in (-204, 204)] + [(9, -180 + 30 * i, 0, 24, rng.uniform(34, 62), rng.uniform(30, 96) * (1.5 if i in (0, 1, 9, 10) else 1)) for i in range(13)]
    heap(h, balls, 1.9, 1.0, 1.4, clip=((-19, -200, 0), (19.8, 200, 200)), seed=14)
    h.rope([(15, -130, 306), (18.4, -128, 250), (18, -118, 216), (18.4, -52, 208), (18.2, -14, 262), (15, -10, 306)], 2.0, seed=3)


@add("SM_Salt_WallLow", light=5000)
def wall_low(h):
    """Plates of the crust that pushed each other up into a ridge."""
    h.sill = "Shell"
    rng = random.Random(21)
    balls = [(0, y, 4, 40, 70, 44) for y in (-206, 206)] + [(rng.uniform(-3, 3), -170 + 28 * i, 4, 34, rng.uniform(40, 60), rng.uniform(24, 50)) for i in range(13)]
    heap(h, balls, 1.9, 1.0, 0.5, clip=((-20, -200, 0), (20, 200, 59.8)), seed=7)
    for i in range(17):
        y = -178 + 22.3 * i
        s = 1 if i % 2 else -1
        L, w = rng.uniform(44, 62), rng.uniform(30, 54)
        size = np.array([L, w, rng.uniform(5, 8)])
        M = T(s * 7.5, y, rng.uniform(20, 27)) @ RZ(rng.uniform(-10, 10)) @ RX(rng.uniform(-13, 13)) @ RY(s * rng.uniform(58, 72))
        h.stone(-size / 2, size / 2, 1.7, r=1.8, rough=0.8, bites=5, corners=3, split=0.6, skip=(), seed=i + 3, crack=0.6, M=M, cover=0.10 + 0.4 * (i % 3 == 0), carve=lambda X, N: 0.7 * pop(X, 9, 5) * (N[:, 2] > 0.4))


# ---------------------------------------------------------------- Pillar, light, things that stand about

@add("SM_Salt_Pillar", "Wood", light=4800)
def pillar(h):
    """A mast that broke off, hooped with iron, its foot in salt."""
    h.pole([(0, 0, 0), (0, 0, 268)], [19.5, 18.5, 17.5], "Wood", 3, 60, cover=lambda P: 0.9 * sm(130, 50, P[:, 2] + 30 * pn(P, 30, 3)) + 0.4 * sm(0.15, 0.5, pn(P, 40, 4)))
    rng = random.Random(3)
    broken(h, 18.2, 256, 319, 13, 2)
    k = h.k
    for z in (104, 186, 262):
        k.lathe([(19, -5), (21.4, -5), (21.8, -4), (21.8, 4), (21.4, 5), (19, 5)], 44, (0, 0, z), mat="Rust", ang=40)
        for a in range(6):
            k.rivet(polar(21.6, 60 * a + z, z), polar(1, 60 * a + z), 1.8, mat="Rust", seg=10)
    k.lathe([(20, 140), (33, 141), (35, 143), (35, 148), (33, 150), (20, 150)], 44, mat="Wood", ang=40)     # pin rail
    for i in range(10):
        a = 36 * i + 8
        p = polar(29.5, a)
        k.lathe([(0, 128), (1.6, 129), (2.0, 140), (1.8, 151), (3.0, 158), (2.4, 166), (0, 168)], 12, p, mat="Wood")
        if i % 3 == 0:
            h.rope([(p[0] * 1.12, p[1] * 1.12, 154), (p[0] * 1.28, p[1] * 1.28, 136), (p[0] * 1.2, p[1] * 1.2, 112), (p[0] * 1.0, p[1] * 1.0, 116), (p[0] * 1.05, p[1] * 1.05, 150)], 1.7, seed=i)
    h.rope([polar(20.6 + 0.4 * (i % 2), 24 * i, 206 + 30 * i / 120) for i in range(121)], 2.0, seed=4, raw=True)
    balls = ring_heap(rng, 22, 9, 24, 84) + ring_heap(rng, 14, 6, 24, 165) + [(0, 0, 0, 78, 78, 50)]
    heap(h, balls, 1.9, 1.1, 1.8, clip=((-44.8, -44.8, 0), (44.8, 44.8, 320)), seed=5)


@add("SM_Salt_Light", "Wood", light=4200)
def light(h):
    """A storm lantern on an oar that somebody drove into the salt."""
    h.pole([(-3, 0, 6), (-1, 0, 110), (3, 0, 206)], [3.6, 3.2, 2.8], "Wood", 5)
    m = T(4, 0, 188) @ RY(3)                                   # the blade is up, so the lamp hangs from it
    h.cloth(lambda U, V: np.stack([2 + 0 * U, (U - 0.5) * 15 * np.sin(np.pi * np.clip(0.2 + 0.8 * V, 0, 1)) ** 0.5, 168 + 50 * V], -1), 14, 40, "Wood", 2.6, 0.95, 4, 0.12)
    h.rope([(3 + 3.4 * math.cos(i * 0.6), 3.4 * math.sin(i * 0.6), 150 + 0.32 * i) for i in range(48)], 1.2, seed=6, raw=True)
    h.k.sweep(curve([(2, 0, 172), (12, 0, 182), (21, 0, 178), (21, 0, 170)], 16), [1.5, 1.4, 1.2], 9, mat="Rust")
    lamp(h, (21, 0, 146), 1.25, 0)
    h.k.sweep([(21, 0, 167), (21, 0, 172)], 0.7, 6, mat="Steel")
    h.cloth(lambda U, V: np.stack([-2 - 22 * V * (1 + 0.0 * U), 7 * np.sin(V * 5) * V + 1.5, 140 - 13 * U + 5 * U * V - 9 * V * V], -1), 14, 26, "Ink", 0.7, 0.95, 5, 0.5, tears=0.10)
    rng = random.Random(9)
    heap(h, [(0, 0, 0, 40, 38, 44)] + ring_heap(rng, 14, 7, 24, 30), 1.4, 0.8, 0.9, clip=((-29.8, -29.8, 0), (29.8, 29.8, 80)), seed=6)
    crystals(h, [(16, 14, 8, 3), (-12, 18, 7, 2.6), (8, -19, 7, 3)])


def ship_side(L, B, D, s, tight=2.6, soft=0.75, M=None, sheer=0.0, stern=0.0):
    """fn(U, V): skin of half a hull. U 0..1 from the after end to the stem, V 0..1 from keel to rail; keel along X, z up."""
    m = np.array(M) if M is not None else np.eye(4)

    def fn(U, V):
        q = np.clip(U, 0, 1)
        b = B * np.clip(1 - q ** tight, 0, 1) ** soft * (1 - stern * (1 - q) ** 2)
        phi = np.clip(V, 0, 1) * 1.72
        y = s * np.maximum(b, 0.6) * np.clip(np.sin(np.minimum(phi, 1.6)), 0, 1) ** 0.72 * (1 - 0.06 * sm(1.5, 1.72, phi))
        z = D * (1 - np.cos(phi)) / (1 - math.cos(1.72)) + sheer * q ** 2 * V + D * 0.12 * q ** 4 * (1 - V)
        x = L * q + 0.16 * D * V * q ** 3
        P = np.stack([x, y, z], -1)
        return P @ m[:3, :3].T + m[:3, 3]
    return fn


def planked(h, fn, u0, u1, rows, v0=0.04, v1=1.0, gaps=0.12, seed=1, t=5.0, cover=0.3, cut=None, nu=56, flip=False, nv=4):
    """Strakes on a hull, some of them short or lost. cut(row) -> list of (u0, u1, jag0, jag1)."""
    rng = random.Random(seed)
    for i in range(rows):
        a, b = lerp(v0, v1, i / rows), lerp(v0, v1, (i + 1) / rows)
        parts = cut(i) if cut else None
        if parts is None:
            j = sorted(rng.uniform(u0 + 0.2, u1 - 0.12) for _ in range(1))
            ends = [u0, *j, u1]
            parts = [(p, q, 0.10 * rng.random() if n == 0 else 0, 0) for n, (p, q) in enumerate(zip(ends, ends[1:])) if rng.random() > gaps]
        for n, (p, q, j0, j1) in enumerate(parts):
            vv = (a, b) if not flip else (b, a)
            h.strake(fn, p, q, *vv, max(10, int(nu * (q - p))), nv, t, seed=seed + i * 2.3 + n, shade=rng.uniform(0.74, 1.0), cover=cover, jag=(j0, j1))


def ribs(h, fns, us, w=11, t=9, inset=7, v0=0.0, v1=1.0, seed=1, cover=0.2):
    """Frames inside a hull."""
    for n, u in enumerate(us):
        for s, fn in fns:
            top = v1(u, s) if callable(v1) else v1
            V = np.linspace(v0, top, 34)
            P = np.asarray(fn(np.full(34, u), V))
            e = np.asarray(fn(np.full(34, min(1, u + 0.01)), V)) - np.asarray(fn(np.full(34, max(0, u - 0.01)), V))
            tan = np.gradient(P, axis=0)
            N = np.cross(tan, e)
            N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-9)
            heart = np.mean([np.asarray(f(np.full(9, u), np.linspace(0.3, 1, 9))).mean(0) for _, f in fns], 0)
            N *= np.where(((heart - P) * N).sum(1).sum() > 0, 1.0, -1.0)             # towards the inside of the hull
            mid = P + N * (inset + t / 2)
            h.k.sweep([tuple(p) for p in mid], 1.0, section=[(-t / 2, -w / 2), (t / 2, -w / 2), (t / 2, w / 2), (-t / 2, w / 2)], up=tuple(e[17] / np.linalg.norm(e[17])), mat="Wood", sh=0.72 + 0.2 * ((n * 0.618) % 1), cover=cover, ang=35)


@add("SM_Salt_Big", "Wood", light=7600)
def big(h):
    """The stern of a small ship, listing, its windows still lit."""
    k = h.k
    tilt = T(0, 0, -13) @ RX(5) @ RY(-4) @ SC(0.9)
    front = 84
    width = lambda z: 58 + 26 * np.sin(np.clip(z / 226, 0, 1) * 2.0) ** 0.9 - 6 * sm(150, 226, z)
    cov = lambda P: 0.95 * sm(86, 20, P[:, 2] + 26 * pn(P, 30, 7)) + 0.4 * sm(0.1, 0.5, pn(P, 40, 8))
    wins = ((-44, 142), (0, 146), (44, 142))
    for i in range(15):                                        # transom
        z = 8 + 15 * i
        w = float(width(np.array(z)))
        hit = 116 < z < 176
        spans = [(-w, w)] if not hit else [(-w, -62), (-26, -18), (18, 26), (62, w)]
        for n, (a, b) in enumerate(spans):
            h.plank((6, b - a, 14.2), tilt @ T(front - 0.06 * z + 1.2 * (i % 2), (a + b) / 2, z), seed=i * 2 + n, cover=cov, gnaw=0.5)
    for y, z in wins:
        m = tilt @ T(front - 0.06 * z, y, z)
        k.box((2, 34, 58), M=m @ T(-3, 0, 0), c=0, mat="Amber", sh=0.95)
        for s in (-1, 1):
            k.box((9, 4.5, 64), M=m @ T(2, s * 18.4, 0), c=1, mat="Wood", sh=0.95)
            k.box((9, 41, 4.5), M=m @ T(2, 0, s * 31), c=1, mat="Wood", sh=0.95)
        for q in (-6, 6):
            k.box((3, 1.8, 58), M=m @ T(1, q, 0), c=0.4, mat="Wood", sh=0.8)
        for q in (-15, 0, 15):
            k.box((3, 34, 1.8), M=m @ T(1, 0, q), c=0.4, mat="Wood", sh=0.8)
        k.lathe([(13, 0), (15, 1), (14, 3.5), (3, 6), (0, 6.4)], 40, M=m @ T(4.5, 0, 33) @ RY(90) @ RZ(180) @ SC(1, 1, 0.9), mat="Brass", ang=50, lobe=lambda a, t: 1 + 0.10 * abs(math.cos(5 * a)))
    h.plank((13, 172, 9), tilt @ T(front - 8, 0, 181), seed=84, r=3, cover=cov)
    h.plank((26, 186, 7), tilt @ T(front + 2, 0, 104), seed=81, r=2, cover=cov)      # gallery
    for i in range(12):
        y = -84 + 15.3 * i
        k.lathe([(2.4, 0), (1.4, 4), (2.8, 10), (1.5, 16), (2.2, 22)], 12, M=tilt @ T(front + 10, y, 78), mat="Wood")
    h.plank((8, 184, 6), tilt @ T(front + 10, 0, 76), seed=83)
    side = [(s, ship_side(-196, 84, 226, s, 2.2, 0.55, M=tilt @ T(front - 6, 0, 0))) for s in (-1, 1)]
    for s, fn in side:
        def cut(i, s=s):
            u = 0.16 + 0.70 * (1 - i / 13) ** 1.2 + 0.07 * math.sin(i * 2.3 + s)
            return [(0.0, u, 0, 0.16)]
        planked(h, fn, 0, 1, 13, 0.10, 1.0, seed=5 + s, cover=cov, cut=cut, nu=60, flip=s > 0)
    ribs(h, side, (0.10, 0.26, 0.42, 0.56, 0.68), 10, 9, 6, 0.1, lambda u, s: 0.98 - 0.45 * u, cover=0.4)
    for i in range(6):
        h.plank((13, 146 - 4 * i, 5), tilt @ T(front - 14 - 14 * i, 0, 186 - 0.8 * i), seed=i + 90, cover=0.35)
    h.plank((12, 178, 9), tilt @ T(front - 6, 0, 228), seed=95, r=3, cover=cov)
    for y in (-80, 0, 80):
        if y:
            k.lathe([(5, 0), (6, 3), (3, 8), (5, 13), (0, 17)], 16, M=tilt @ T(front - 6, y, 230), mat="Brass")
        else:
            lamp(h, (front - 5, 0, 243), 0.95, 0, tilt)
    rng = random.Random(4)
    balls = [(-64, 0, 0, 150, 130, 90), (30, 0, 0, 170, 180, 44)] + [(rng.uniform(-116, 100), s * rng.uniform(56, 84), 0, rng.uniform(40, 70), rng.uniform(30, 40), rng.uniform(40, 110)) for s in (-1, 1) for _ in range(7)] + [(100, -50 + 34 * i, 0, 50, 46, rng.uniform(36, 76)) for i in range(4)]
    heap(h, balls, 2.6, 1.6, 1.6, clip=((-130, -100, 0), (130, 100, 150)), seed=8)


@add("SM_Salt_Tall", light=5200)
def tall(h):
    """Chimneys that brine built drop by drop, each with an open mouth."""
    rng = random.Random(6)

    def make(inner):
        inner.k.ball((104, 104, 60), (0, 0, 0), 24, 14)
        for x, y, r, z1, lx, ly in ((0, 4, 21, 268, 6, -8), (-26, -14, 15, 190, -10, -6), (25, -16, 14, 150, 12, -6), (18, 27, 12, 116, 8, 8), (-24, 26, 11, 84, -8, 6)):
            n = int(z1 / 13)
            for i in range(n):
                t = i / n
                q = r * (1.35 - 0.62 * t) * rng.uniform(0.86, 1.14)
                inner.k.ball((2 * q, 2 * q, 26), (x + lx * t + rng.uniform(-2, 2), y + ly * t + rng.uniform(-2, 2), 6 + z1 * t), 18, 10)
            q = r * 0.86
            inner.k.lathe([(q * 0.8, -12), (q * 1.1, 0), (q * 1.16, 5), (q * 0.9, 8), (q * 0.62, 3), (q * 0.5, -10)], 28, (x + lx, y + ly, z1), closed=True)
    h.grown(make, 1.9, salt_skin(1.2, 1, 1.6, 9, 0.5), "Shell", 2, 1.0, lambda P: 0.45 * sm(0.0, 0.5, pn(P * np.array([1, 1, 0.5]), 44, 5)), clip=((-54.8, -54.8, 0), (54.8, 54.8, 279.8)))
    crystals(h, [(*polar(rng.uniform(34, 46), 47 * i, 14 + rng.uniform(-6, 2)), rng.uniform(3, 6)) for i in range(9)])


# ---------------------------------------------------------------- Stepped pools

def rim_of(pool, a):
    x, y, r, z, seed = pool
    return r * (1 + 0.055 * np.abs(np.sin(a * (3 + seed % 3) + seed)) + 0.045 * np.sin(a * 2 + seed * 1.7) + 0.02 * np.sin(a * 11 + seed))


def rimstone(h, pools, hx, hy, res=1.5, seed=1.0, slope=2.4, extra=None, deep=9.0, cover=0.0):
    """Pools with scalloped rims, one above the other. pools: (x, y, radius, height of the rim, seed)."""
    def fn(U, V):
        P = np.stack([U, V], -1)
        H = np.full(U.shape, -60.0)
        wet = np.zeros(U.shape)
        for p in sorted(pools, key=lambda p: p[3]):
            x, y, r, z, s = p
            q, a = np.hypot(U - x, V - y), np.arctan2(V - y, U - x)
            R = rim_of(p, a)
            d = q - R
            lip = z + 1.4 * pn(P, 12, s) + 1.8 * pop(P, 8, s + 1)
            fall = d * slope + 3.4 * np.sin(np.clip(d, 0, 60) * 0.42 + a * 3) * sm(3, 9, d)
            flute = 3.6 * np.abs(pn(np.stack([a * r / 5.5, d / 40, 0 * a], -1), 1.0, s + 3)) * sm(2, 10, d)
            outside = lip - fall - flute
            inside = z - deep + 2.0 * pn(P, 16, s + 5)
            own = np.where(d > 0, outside, mix(inside, lip, sm(-5.5, -1.0, d)))
            take = own > H if False else np.where(d < 0, z > H - 6, own > H)
            H = np.where(take, own, H)
            wet = np.where(take, sm(-2, -5, d), wet)
        if extra:
            H = np.maximum(H, extra(U, V, P))
        H = H + 0.5 * fbm(P, 9, seed, 3)
        return dict(h=np.maximum(H, -2.0), keep=H > -9.0, part=0.0, shade=1 - 0.22 * wet, cover=np.maximum(0.65 * wet, cover * sm(0.1, 0.5, pn(P, 50, seed + 9))))
    return h.field("z", -hx, hx, -hy, hy, res, fn, "Shell", skirt=None)


def pool_water(h, pools, down=2.6):
    for p in pools:
        h.k.lathe([(p[2] - 0.5, 0), (p[2] * 0.5, 0.2), (0, 0.3)], 60, (p[0], p[1], p[3] - down), mat="Water", lobe=lambda a, t, p=p: float(rim_of(p, np.array(a))) / p[2])


BASIN = [(-6, 4, 40, 62, 2.0), (22, -26, 34, 42, 3.1), (-32, 34, 31, 34, 4.4), (34, 32, 28, 24, 5.2), (-40, -34, 27, 18, 6.7)]


@add("SM_Salt_Low", light=5200)
def low(h):
    """Small basins of salt, one running over into the next."""
    rimstone(h, BASIN, 79.5, 79.5, 1.15, 2)


@add("SM_Salt_Low_Water", "Water", hit="Off", water=True)
def low_water(h):
    """Brine for SM_Salt_Low, same origin."""
    pool_water(h, BASIN)


@add("SM_Salt_Clutter", light=3400)
def clutter(h):
    """A coil of rope, sawn blocks, a tin cup, fish bones."""
    h.coil((-22, 12, 0), 24, 3.2, 1.8, seed=2)
    h.coil((-23, 12, 2.6), 20, 2.4, 1.8, seed=5)
    h.rope([(1, 14, 1.8), (16, 22, 1.8), (30, 14, 1.8), (44, 26, 1.8), (57, 20, 1.8)], 1.8, seed=3)
    for i, (x, y, s, a) in enumerate(((26, -22, 21, 20), (46, -8, 14, 64), (36, -44, 12, 10))):
        block(h, (s * 1.25, s, s * 0.8), T(x, y, s * 0.4) @ RZ(a), i + 3)
    k = h.k
    m = T(2, -10, 6.2) @ RZ(70) @ RY(86)
    k.lathe([(6, -7), (6.2, 7), (6.6, 7.4), (6.0, 7.4), (5.5, -6), (0, -6)], 26, M=m, mat="Steel", ang=40)
    k.sweep(curve([(6, 0, 4), (11, 0, 3), (11, 0, -4), (6, 0, -5)], 12), 0.8, 7, M=m, mat="Steel")
    fish(h, T(-32, -40, 1.2) @ RZ(-10), 0.38, flat=True)
    rng = random.Random(2)
    crystals(h, [(rng.uniform(-50, 50), rng.uniform(-50, 50), 0, rng.uniform(2, 5)) for _ in range(12)])
    k.box((2, 3, 2), (0, 58, 1), c=0.4, sh=0.9)
    k.box((2, 3, 2), (-58, 0, 1), c=0.4, sh=0.9)


def fish(h, M, s=1.0, flat=False, n=15):
    """Bones of a fish, nose to +X: skull, spine, ribs, tail."""
    k = h.k
    m = M @ SC(s)
    t = np.linspace(0, 1, 40)
    spine = [m @ Vector((-60 + 96 * q, 7 * math.sin(q * 3.2), 4 + 3 * math.sin(q * 5))) for q in t]
    k.sweep(spine, [0.7 * s, 1.8 * s, 2.4 * s], 9, mat="Bone")
    for i in range(n):
        q = 0.22 + 0.72 * i / n
        c = Vector((-60 + 96 * q, 7 * math.sin(q * 3.2), 4 + 3 * math.sin(q * 5)))
        L = 24 * math.sin(math.pi * (0.16 + 0.78 * i / n)) + 4
        k.lathe([(2.6, -1.6), (3.6, 0), (2.6, 1.6)], 10, M=m @ T(*c) @ RY(90), mat="Bone")
        for g in (-1, 1):
            if flat:
                pts = [c, c + Vector((-3, g * L * 0.5, 2.4)), c + Vector((-9, g * L, -c.z + 1.4))]
            else:
                pts = [c, c + Vector((-2, g * L * 0.42, L * 0.16)), c + Vector((-6, g * L * 0.62, -L * 0.10)), c + Vector((-10, g * L * 0.5, -min(c.z - 1, L * 0.5)))]
            k.sweep(curve([m @ p for p in pts], 12), [1.2 * s, 0.9 * s, 0.4 * s], 7, mat="Bone", sh=0.95)
    head = m @ T(44, 5, 6)
    k.ball((34, 15, 15), M=head @ T(1, 0, 1.5) @ RY(8), seg=24, rows=14, mat="Bone")
    k.sweep(curve([head @ Vector(p) for p in ((-14, 0, 8), (-2, 0, 11.5), (12, 0, 7.5), (22, 0, 2))], 16), [0.8 * s, 1.7 * s, 1.5 * s, 0.9 * s], 9, mat="Bone")
    k.sweep(curve([head @ Vector(p) for p in ((4, -6, -1), (18, -3.6, -1), (25, 0, -1.4), (18, 3.6, -1), (4, 6, -1))], 16), [1.6 * s, 1.5 * s, 1.6 * s], 9, mat="Bone")
    k.sweep(curve([head @ Vector(p) for p in ((-8, -6, -4), (12, -4.6, -6), (24, 0, -6.4), (12, 4.6, -6), (-8, 6, -4))], 18), 1.5 * s, 9, mat="Bone")
    for g in (-1, 1):
        k.ball(4.4 * s, head @ Vector((6, g * 5.6, 4.0)), 14, 9, mat="Bone", sh=0.16)
        k.torus(2.1 * s, 0.55 * s, M=head @ T(6, g * 6.5, 4.2) @ RX(-90 * g + 14 * g), seg=20, sides=7, mat="Bone")
    for a in (-34, -17, 0, 17, 34):
        k.sweep([m @ Vector((-58, 0, 4)), m @ Vector((-58 - 26 * math.cos(math.radians(a)), 26 * math.sin(math.radians(a)), 2.4))], [1.4 * s, 0.5 * s], 6, mat="Bone")


def cask(h, M, r=26, hh=74, seed=1, cover=0.3, lid=True, gone=()):
    """A cask of staves with iron hoops, standing on 0."""
    m = np.array(M)
    n = 16
    rng = random.Random(seed)
    for i in range(n):
        if i in gone:
            continue
        def fn(U, V, i=i):
            a = TAU * (i + V) / n
            R = r * (0.86 + 0.14 * np.sin(np.pi * U)) * (math.cos(math.pi / n) / np.cos((V - 0.5) * TAU / n))
            P = np.stack([R * np.cos(a), R * np.sin(a), hh * U], -1)
            return P @ m[:3, :3].T + m[:3, 3]
        h.strake(fn, 0, 1, 1, 0, 26, 3, 2.6, seed=seed * 7 + i * 1.3, shade=rng.uniform(0.76, 1.0), cover=cover, gnaw=0.4)
    for q in (0.08, 0.27, 0.73, 0.92):
        R = r * (0.86 + 0.14 * math.sin(math.pi * q))
        h.k.lathe([(R - 1, -2.6), (R + 0.9, -2.6), (R + 1.3, 0), (R + 0.9, 2.6), (R - 1, 2.6)], 48, M=M @ T(0, 0, hh * q), mat="Rust", ang=40)
    for z, up in ((3.5, -1), (hh - 3.5, 1)):
        if z > 10 and not lid:
            continue
        for j in range(5):
            y = (j - 2) * r * 0.335
            w = 2 * math.sqrt(max(4, (r * 0.86) ** 2 - y * y)) - 2
            h.plank((w, r * 0.325, 2.4), M @ T(0, y, z), seed=j + seed, cover=cover, r=0.6, gnaw=0)


@add("SM_Salt_Breakable", "Wood", light=4400)
def breakable(h):
    """A cask that salt has begun to close in; the lid is loose and shines."""
    cask(h, T(0, 0, 0) @ RZ(8), 29, 78, 3, cover=lambda P: 0.95 * sm(46, 6, P[:, 2] + 16 * pn(P, 24, 4)) + 0.3 * sm(0.1, 0.5, pn(P, 20, 5)), lid=False)
    h.k.lathe([(24, 70), (12, 74), (0, 75)], 26, mat="Amber", sh=0.8)
    for j in range(5):
        y = (j - 2) * 9.3
        h.plank((2 * math.sqrt(26 ** 2 - y * y), 8.8, 2.8), T(-5, 3, 83) @ RY(-9) @ RZ(24) @ T(0, y, 0), seed=j + 8)
    h.plank((10, 46, 2.4), T(-5, 3, 86) @ RY(-9) @ RZ(24), seed=30)
    rng = random.Random(3)
    heap(h, [(0, 0, 0, 72, 72, 20)] + [(27 * math.cos(a), 27 * math.sin(a), 0, 15, 15, z) for a, z in ((0.3, 60), (1.2, 40), (2.4, 84), (3.0, 100), (3.6, 70), (4.7, 36), (5.6, 52))], 1.5, 0.9, 1.1, clip=((-39.8, -39.8, 0), (39.8, 39.8, 70)), seed=4)
    crystals(h, [(*polar(33, 40 * i, 10), rng.uniform(3, 5)) for i in range(7)])


# ---------------------------------------------------------------- Hazard: the boom

@add("SM_HazardBoom", "Wood", light=4600, hit="Solid")
def boom(h):
    """Stump of a mast with an iron collar; the wind swings its boom round."""
    h.pole([(0, 0, 0), (0, 0, 266)], [16, 15, 13.5], "Wood", 8, 52, cover=lambda P: 0.9 * sm(64, 16, P[:, 2] + 20 * pn(P, 30, 3)))
    rng = random.Random(2)
    broken(h, 14.4, 250, 318, 11, 5)
    k = h.k
    for z in (64, 92):
        k.lathe([(14, -4), (20, -4), (21, -3), (21, 3), (20, 4), (14, 4)], 44, (0, 0, z), mat="Rust", ang=40)
    k.lathe([(15.4, 68), (17.4, 68.4), (17.4, 87.6), (15.4, 88)], 40, mat="Steel", ang=40)         # rubbed bright
    for z in (150, 240):
        k.lathe([(12, -3), (17, -3), (17.4, 0), (17, 3), (12, 3)], 40, (0, 0, z), mat="Rust", ang=40)
    h.rope([polar(15.6, 26 * i, 196 + 0.32 * i) for i in range(98)], 1.9, seed=4, raw=True)
    heap(h, ring_heap(rng, 28, 9, 38, 44) + [(0, 0, 0, 88, 88, 40)], 1.9, 1.0, 1.2, seed=5, clip=((-60, -60, 0), (60, 60, 90)))


@add("SM_HazardBoomArm", "Wood", light=5000, pivot="Centre", hit="Off")
def boom_arm(h):
    """The boom, to +X, a rag of sail lashed along it, an iron-shod end. Origin on the mast's axis."""
    k = h.k
    h.pole([(24, 0, 0), (170, 0, 2), (322, 0, 0)], [8.5, 9.5, 7], "Wood", 12, 34, amount=1.5)
    k.lathe([(17.6, -9), (23, -9), (24, -7), (24, 7), (23, 9), (17.6, 9)], 44, closed=True, mat="Rust", ang=40)
    for s in (-1, 1):                                          # jaws that hold the mast
        k.sweep(curve([(-6, s * 23, 0), (14, s * 21, 0), (34, s * 9, 0), (58, s * 8, 0)], 20), 1.0, section=[(-7, -3), (7, -3), (7, 3), (-7, 3)], up=(0, 1, 0), mat="Rust", ang=40)
    for x in (62, 150, 236):
        k.lathe([(9, -3), (11.2, -3), (11.6, 0), (11.2, 3), (9, 3)], 36, M=T(x, 0, 1) @ RY(90), closed=True, mat="Rust", ang=40)
    k.lathe([(8, 0), (10.5, 1), (11.5, 8), (11, 26), (8, 34), (0, 36)], 32, M=T(302, 0, 0) @ RY(90), mat="Rust", ang=40)
    for i in range(6):
        k.lathe([(2.4, 0), (1.6, 5), (0, 9)], 10, M=T(320, 0, 0) @ RX(60 * i) @ T(0, 0, 10), mat="Rust")
    h.cloth(lambda U, V: np.stack([70 + 215 * U, 6 * np.sin(U * 9 + V * 2) * V, -8 - (34 + 14 * np.sin(U * 7)) * V * np.sin(np.pi * np.clip(U * 0.94 + 0.04, 0, 1)) ** 0.4], -1), 110, 26, "Linen", 1.0, 0.95, 4, 1.0, tears=0.20)
    h.pole([(76, 0, 13), (176, 0, 14), (280, 0, 12)], [5.0, 6.4, 4.6], "Linen", 15, 22, amount=1.8, shade=0.95)
    for i in range(11):
        h.rope([(78 + 20 * i + 3 * math.sin(a), 10.6 * math.sin(a), 5.2 + 15.8 * math.cos(a)) for a in np.linspace(0, TAU, 30)], 1.1, seed=i, raw=True)
    chain(h, [(300, 0, -10), (300, 2, -22), (302, 3, -38)], 1.6, "Rust")


# ---------------------------------------------------------------- Room pieces

@add("SM_ShipRibs", "Wood", light=8000, picture=2048, cage=5.0, boxes=[((700, 36, 200), (0, 148, 100)), ((250, 36, 200), (-225, -148, 100)), ((220, 36, 200), (240, -148, 100))])
def ship_ribs(h):
    """The hull of a stranded ship along X, like a nave: open at both ends and at one broken side."""
    L = 700

    def side(s):
        def fn(U, V):                                          # U -1..1 along X, V 0..1 up
            b = 150 * (1 - 0.30 * np.abs(U) ** 2.6)
            z = -6 + 330 * V * (1 + 0.05 * U * U)
            y = s * (b * (0.90 + 0.17 * np.sin(np.pi * np.clip(V, 0, 1) * 0.86)) - 24 * sm(0.55, 1.0, V))
            return np.stack([U * L / 2, y, z], -1)
        return fn
    cov = lambda P: 0.95 * sm(96, 14, P[:, 2] + 34 * pn(P, 40, 7)) + 0.4 * sm(0.1, 0.5, pn(P, 44, 8))
    rng = random.Random(7)
    rows = 11
    for s in (-1, 1):
        fn = side(s)
        for i in range(rows):
            v0, v1 = 0.02 + 0.80 * i / rows, 0.02 + 0.80 * (i + 1) / rows
            reach = 0.98 - 0.32 * max(0, i - 4) / 7
            ends = [(-reach + rng.uniform(0, 0.10), reach - rng.uniform(0, 0.14))]
            if s < 0:                                          # the way in through the side
                g0, g1 = -0.27 - 0.05 * math.sin(i * 1.9), 0.36 + 0.06 * math.sin(i * 1.3)
                ends = [(ends[0][0], g0), (g1, ends[0][1])] if i < 8 else ends
            if i >= 8 and s > 0:
                ends = [(-0.6 - 0.06 * i % 0.2, -0.12), (0.2, 0.62)]
            if i == 6:
                ends = [(a, b) for a, b in ends if a > -0.3 or s > 0]
            for n, (a, b) in enumerate(ends):
                cut = rng.uniform(a * 0.4 + b * 0.6, a * 0.6 + b * 0.4) if b - a > 0.9 else None
                for p, q, j0, j1 in ([(a, cut, 0.07, 0), (cut, b, 0, 0.07)] if cut is not None else [(a, b, 0.10, 0.10)]):
                    vv = (v0, v1) if s < 0 else (v1, v0)
                    h.strake(fn, p, q, *vv, max(8, int((q - p) * 40)), 4, 6, seed=i * 3 + n + s * 0.4 + 50, shade=rng.uniform(0.74, 1.0), cover=cov, jag=(j0, j1), gnaw=1.2)
        for n in range(12):                                    # frames
            u = -0.93 + 1.86 * n / 11
            if s < 0 and n in (5, 6):
                top = 0.13
            else:
                top = (0.98, 0.94, 1.0, 0.9, 0.99, 0.96)[n % 6] - 0.12 * (abs(u) > 0.85)
            V = np.linspace(0, top, 40)
            P = np.asarray(fn(np.full(40, u), V))
            y0 = P[:, 1] - s * 13
            def rib(U, W, P=P, y0=y0, u=u, s=s, top=top):
                y = np.interp(U, np.linspace(0, 1, 40), y0)
                z = np.interp(U, np.linspace(0, 1, 40), P[:, 2])
                return np.stack([u * L / 2 + (W - 0.5) * 17 * s, y, z], -1)
            h.strake(rib, 0, 1, 0, 1, 60, 6, 13, seed=n + 90 + s, shade=rng.uniform(0.8, 1.0), cover=cov, jag=(0, 0.05), gnaw=1.6)
            rust_bolts(h, [(u * L / 2, float(np.interp(z, P[:, 2], P[:, 1])) - s * 13.6, z) for z in np.arange(60, 330 * top - 20, 54)], (0, -s, 0), 2.0)
    for n, x in enumerate((-262, -64, 200)):                   # three beams are left of the deck, high above the heads
        w = float(np.asarray(side(1)(np.array(x / 350), np.array(0.86)))[1]) - 9
        h.plank((17, 2 * w, 17), T(x, 0, 284) @ RX((0, 2, -1)[n]), seed=n + 200, r=3, cover=cov, gnaw=1)
        for s in (-1, 1):                                      # knees under them
            h.k.sweep(curve([(x, s * (w - 4), 226), (x, s * (w - 8), 254), (x, s * (w - 24), 270), (x, s * (w - 56), 276)], 14), [6, 8, 6], 10, mat="Wood", sh=0.85)
    for j, y in enumerate((-9, 9)):
        h.plank((178, 16, 5), T(-164, y * 2.2 + 30, 295) @ RZ(3 * j), seed=j + 220, cover=cov, gnaw=3)
    for s in (-1, 1):                                          # bilge planks along the floor inside
        h.plank((560, 20, 9), T(0, s * 112, 3), seed=s + 230, cover=0.7)
    lamp(h, (-64, 20, 250), 1.35, 10)
    lamp(h, (200, -14, 252), 1.15, 8)
    h.rope([(-262, -60, 293), (-240, -40, 230), (-180, -10, 214), (-110, 10, 238), (-64, 30, 293)], 2.4, seed=8)
    h.cloth(lambda U, V: np.stack([-250 + 180 * U, 66 + 8 * np.sin(U * 8) * V, 292 - 74 * V * (0.7 + 0.3 * np.sin(U * 5 + 1))], -1), 70, 34, "Linen", 1.0, 0.95, 7, 1.2, tears=0.18)
    balls = []
    for s in (-1, 1):
        for i in range(20):
            x = -342 + 36 * i
            if s < 0 and -90 < x < 128:
                continue
            y = float(np.asarray(side(s)(np.array(x / 350), np.array(0.1)))[1])
            balls.append((x, y + s * 4, 0, rng.uniform(50, 76), rng.uniform(40, 52), rng.uniform(40, 130)))
    heap(h, balls, 3.0, 1.7, 1.8, clip=((-360, -170, 0), (360, 170, 160)), seed=11)
    for i, (x, y, a) in enumerate(((-20, -150, 10), (46, -152, -24), (14, -128, 60))):
        h.plank((86 - 18 * i, 17, 5), T(x, y, 3 + 2 * i) @ RZ(a), seed=i + 240, cover=0.6, gnaw=3)


@add("SM_SaltMill", "Wood", light=8000, cage=4.0, boxes=[((190, 190, 60), (0, 0, 30)), ((90, 90, 380), (0, 0, 190))])
def mill(h):
    """Wind pump of the salt workers: four legs, a wheelhouse, a brass pump that lifts brine into a trough."""
    k = h.k
    leg = lambda sx, sy, z: Vector((sx * lerp(92, 30, z / 330), sy * lerp(92, 30, z / 330), z))
    cov = lambda P: 0.95 * sm(90, 10, P[:, 2] + 26 * pn(P, 30, 7)) + 0.3 * sm(0.15, 0.5, pn(P, 40, 8))
    for sx in (-1, 1):
        for sy in (-1, 1):
            h.pole([leg(sx, sy, 0), leg(sx, sy, 334)], [8.5, 7, 6], "Wood", sx + 2 * sy + 5, 22, cover=cov)
    corners = ((1, 1), (-1, 1), (-1, -1), (1, -1))
    for n, z in enumerate((70, 160, 244)):
        for q in range(4):
            a, b = leg(*corners[q], z), leg(*corners[(q + 1) % 4], z)
            d = b - a
            h.plank((d.length + 14, 5, 11), T(*((a + b) / 2)) @ RZ(math.degrees(math.atan2(d.y, d.x))), seed=n * 4 + q, cover=cov)
            if n < 2:
                c = leg(*corners[(q + 1) % 4], (160, 244)[n])
                d = c - a
                h.plank((d.length + 4, 4, 9), aim(d, (a + c) / 2) @ RY(90), seed=n * 4 + q + 30, cover=cov)
            rust_bolts(h, [a + Vector((corners[q][0] * 7, corners[q][1] * 7, 0))], (corners[q][0], corners[q][1], 0), 2.2)
    for i in range(6):                                         # platform
        h.plank((15, 100, 5), T(-41 + 16.4 * i, 0, 252), seed=i + 50, cover=0.15)
    for i in range(7):                                         # house of the shaft
        for s in (-1, 1):
            h.plank((74, 4, 13.6), T(0, s * 30, 316 + 13.8 * i), seed=i * 2 + s + 60, cover=0.1)
        h.plank((4, 58, 13.6), T(-35, 0, 316 + 13.8 * i), seed=i + 80, cover=0.1)
        if i not in (2, 3):
            h.plank((4, 58, 13.6), T(35, 0, 316 + 13.8 * i), seed=i + 90, cover=0.1)
    for s in (-1, 1):                                          # roof
        for j in range(4):
            h.plank((92, 13.5, 3.6), T(0, s * (7 + 10.4 * j), 432 - 8.6 * j) @ RX(-s * 39), seed=j + s * 7 + 100, cover=0.5)
    h.pole([(-30, 0, 352), (64, 0, 352)], 5.5, "Steel", 4, 26)
    k.lathe([(6, 0), (12, 0), (13, 3), (13, 9), (6, 10)], 30, M=T(38, 0, 352) @ RY(90), mat="Brass", ang=40)
    # Tail that turns it into the wind.
    h.plank((84, 4, 8), T(-74, 0, 372) @ RY(-6), seed=120)
    h.cloth(lambda U, V: np.stack([-118 + 40 * U - 14 * V, 2 * np.sin(U * 6), 346 + 58 * V], -1), 26, 34, "Linen", 1.2, 0.95, 4, 0.5, tears=0.10)
    # Pump.
    k.lathe([(26, 0), (27, 3), (24, 7), (15, 10), (14, 14), (14, 74), (17, 77), (17, 83), (13, 86), (5, 88), (3.4, 96)], 44, mat="Brass", ang=40)
    for z in (30, 58):
        k.lathe([(13.6, -2), (16, -2), (16, 2), (13.6, 2)], 40, (0, 0, z), mat="Brass", ang=40)
    h.pole([(0, 0, 90), (0, 0, 344)], 2.6, "Steel", 6, 14)
    for z in (150, 236):
        k.box((9, 9, 12), (0, 0, z), c=1.4, mat="Rust")
    k.sweep(curve([(12, 0, 62), (34, 0, 66), (44, 0, 58), (45, 0, 46)], 20), [6, 6, 6.6], 16, mat="Brass")
    for s in (-1, 1):                                          # trough
        h.plank((96, 4, 20), T(74, s * 16, 34) @ RY(3), seed=130 + s, cover=0.75)
    h.plank((96, 34, 4), T(74, 0, 25) @ RY(3), seed=133, cover=0.8)
    for x in (40, 104):
        h.plank((7, 40, 7), T(x, 0, 18), seed=x, cover=0.8)
        for s in (-1, 1):
            h.plank((6, 6, 20), T(x, s * 15, 9), seed=x + s, cover=0.8)
    lamp(h, (30, -30, 236), 1.1, 4)
    rng = random.Random(3)
    balls = [(sx * 92, sy * 92, 0, 60, 60, 62) for sx, sy in corners] + ring_heap(rng, 40, 8, 40, 26) + [(116, 0, 0, 44, 60, 40), (108, 14, 26, 24, 24, 20)]
    heap(h, balls, 2.4, 1.2, 1.2, seed=6, clip=((-125, -125, 0), (138, 125, 80)))


@add("SM_SaltMillSails", "Wood", light=5000, pivot="Centre", hit="Off")
def sails(h):
    """Six sails of the pump, turning about X."""
    k = h.k
    k.lathe([(6, -12), (15, -11), (17, -8), (17, 8), (15, 11), (8, 14), (4, 20), (0, 21)], 36, M=RY(90), mat="Rust", ang=40)
    n = 6
    for i in range(n):
        m = RX(360 / n * i)
        h.pole([m @ Vector((2, 0, 12)), m @ Vector((2, 0, 170))], [4.6, 3.6, 2.6], "Wood", i + 3, 14)
        for z in (52, 160):
            h.plank((3.4, 46 if z < 100 else 60, 5), m @ T(2, 20 if z < 100 else 26, z) @ RZ(14), seed=i * 2 + z)
        mm = np.array(m)

        def sail(U, V, mm=mm, i=i):
            z = 46 + 122 * V
            w = lerp(40, 54, 1) * (0.72 + 0.28 * V)
            y = 1 + w * U
            x = -2 + 13 * np.sin(np.pi * U) * np.sin(np.pi * (0.15 + 0.7 * V)) + 12 * U
            return np.stack([x, y, z], -1) @ mm[:3, :3].T
        h.cloth(sail, 26, 54, "Linen", 1.0, 0.97 if i != 2 else 0.72, i * 3.1, 0.5, tears=0.07 if i % 3 else 0.17)
        for z in (62, 92, 122, 150):
            h.rope([m @ Vector((2 + 5 * math.sin(a), 5 * math.cos(a) + 1, z)) for a in np.linspace(0, TAU, 16)], 0.9, seed=z, raw=True)
    pts = [polar(168, 360 / n * i) for i in range(n + 1)]
    for a, b in zip(pts, pts[1:]):
        h.rope([(2, a[0], a[1]), (2, (a[0] + b[0]) * 0.48, (a[1] + b[1]) * 0.48), (2, b[0], b[1])], 1.0, seed=a[0])


PANS = [(-150, -100, 74, 70, 1.3), (-20, -128, 70, 56, 2.4), (-112, 62, 82, 44, 3.5), (68, 4, 86, 32, 4.1), (22, 150, 66, 18, 5.6)]


@add("SM_SaltPans", light=8000, picture=2048, cage=5.0, hit="Solid", boxes=[((150, 150, 64), (-150, -100, 32)), ((140, 140, 52), (-20, -128, 26)), ((160, 160, 40), (-112, 62, 20)), ((168, 168, 28), (68, 4, 14))])
def pans(h):
    """Five pans, each a step lower, brine running from one into the next through a sluice."""
    rimstone(h, PANS, 229, 229, 2.0, 5, 1.9, deep=12)
    k = h.k
    for (x, y, z, a, L) in ((-86, -112, 64, -12, 60), (22, -66, 50, 62, 66), (-28, 26, 42, -18, 60), (48, 88, 30, 106, 60)):
        m = T(x, y, z) @ RZ(a) @ RY(9)
        h.plank((L, 20, 3.4), m, seed=x, cover=0.6)
        for s in (-1, 1):
            h.plank((L, 3.4, 11), m @ T(0, s * 10, 4), seed=x + s, cover=0.4)
        k.box((3, 17, 15), M=m @ T(-L * 0.25, 0, 8), c=0.6, mat="Brass")
        k.lathe([(1.4, 0), (1.4, 12), (4, 14), (4, 16), (0, 17)], 12, M=m @ T(-L * 0.25, 0, 15), mat="Brass")
    h.pole([(58, -40, 34), (120, 30, 76), (150, 64, 96)], [2.2, 2.4, 2.2], "Wood", 4)          # a rake left lying
    h.plank((6, 52, 9), T(54, -44, 31) @ RZ(48), seed=9, cover=0.8)
    for x, y, r, zz in ((-118, 92, 26, 44), (110, 22, 22, 32)):                                # raked heaps in the pans
        heap(h, [(x, y, zz - 8, 2 * r, 2 * r, r * 1.7), (x + r * 0.7, y + 4, zz - 10, r * 1.4, r * 1.3, r)], 1.7, 0.5, 0, seed=x)
    for x, y, z in ((-66, -160, 60), (120, -80, 36)):
        h.pole([(x, y, 4), (x + 2, y, z + 74)], 3.2, "Wood", x, 12, cover=0.4)
        lamp(h, (x + 3, y + 9, z + 48), 1.0, 0)
        k.sweep(curve([(x + 2, y, z + 70), (x + 3, y + 9, z + 74), (x + 3, y + 9, z + 66)], 9), 0.9, 7, mat="Rust")


@add("SM_SaltPans_Water", "Water", hit="Off", water=True)
def pans_water(h):
    """Brine for SM_SaltPans, same origin."""
    pool_water(h, PANS, 3.4)


def slabs_round(h, spots, seed=1):
    """Broken plates of crust that lie or lean. spots: (x, y, z, size, turn, tip)."""
    rng = random.Random(seed)
    for i, (x, y, z, s, a, tip) in enumerate(spots):
        q = np.array([s, s * rng.uniform(0.6, 0.95), s * 0.12 + 2.5])
        h.stone(-q / 2, q / 2, max(1.7, s / 34), r=1.8, rough=0.8, bites=4.5, corners=3.4, split=0.6, skip=(), seed=seed + i * 1.9, crack=0.6, M=T(x, y, z) @ RZ(a) @ RY(tip), cover=0.12, carve=lambda X, N: 0.7 * pop(X, 9, 5) * (N[:, 2] > 0.4))


@add("SM_DigRig", light=8000, cage=4.0, boxes=[((40, 40, 120), (130, 0, 60)), ((40, 40, 120), (-65, 113, 60)), ((40, 40, 120), (-65, -113, 60)), ((110, 110, 30), (0, 0, 15))])
def dig_rig(h):
    """A three-legged hoist over a cut in the crust. Something of brass looks out of the silt below."""
    k = h.k

    def fn(U, V):
        P = np.stack([U, V], -1)
        r, a = np.hypot(U, V), np.arctan2(V, U)
        R = 62 + 6 * np.sin(3 * a + 1) + 4 * np.sin(8 * a)
        bank = 30 * np.exp(-((r - R - 24) / 21) ** 2) * (0.8 + 0.35 * pn(P, 40, 3)) + 3.5 * pop(P, 11, 4) * sm(150, 90, r)
        cut = sm(4, -5, r - R)
        H = mix(bank, 2.0 + 2.2 * pn(P, 24, 6) + 1.2 * pn(P, 7, 7), cut) - 2.5 * sm(118, 150, r)
        return dict(h=np.maximum(H, 0), keep=(H > 0.25) | (r < R), mat=np.where(cut > 0.5, h.slot("Silt"), 0), part=0.0, shade=mix(1, 0.7, cut), cover=0.4 * sm(0.0, 0.5, pn(P, 36, 9)) * (1 - cut))
    h.field("z", -150, 150, -150, 150, 1.7, fn, "Shell")
    slabs_round(h, [(*polar(R, a, z), s, a + 20, t) for R, a, z, s, t in ((84, 24, 26, 56, -24), (92, 78, 24, 44, 18), (80, 150, 27, 60, -30), (94, 196, 22, 40, 24), (86, 250, 26, 52, -20), (90, 318, 24, 48, 28), (120, 100, 7, 36, 6), (118, 222, 6, 40, -6))], 4)
    top = Vector((0, 0, 318))
    for i in range(3):
        a = 120 * i
        b = Vector(polar(134, a, 4))
        q = Vector(polar(-14, a, 338))
        h.pole([b, q], [7, 6, 5], "Wood", i + 3, 34, cover=lambda P: 0.9 * sm(50, 8, P[:, 2] + 14 * pn(P, 20, 3)))
        c = Vector(polar(96, a, 96))
        d = Vector(polar(96, a + 120, 96))
        h.rope([c, (c + d) / 2 - Vector((0, 0, 7)), d], 1.7, seed=i)
    for j in range(4):
        h.rope([(11 * math.cos(a), 11 * math.sin(a), 308 + 4.4 * j + 2.2 * a / TAU) for a in np.linspace(0, TAU, 44)], 2.2, seed=j, raw=True)
    for z in (276, 128):                                       # blocks
        for s in (-1, 1):
            k.ball((4, 20, 28), (s * 5, 0, z), 20, 12, mat="Wood")
        k.lathe([(8, -3), (9, -3), (7.6, 0), (9, 3), (8, 3), (0, 3)], 26, M=T(0, 0, z) @ RY(90), mat="Brass", ang=40)
        k.torus(5, 1.2, M=T(0, 0, z + 18) @ RX(90), seg=20, sides=8, mat="Rust")
    for x in (-3, 3):
        h.rope([(x, 8, 270), (x * 0.8, 8, 134)], 1.5, seed=x)
    h.rope([(3, -8, 276), (40, -30, 190), (Vector(polar(60, 0, 196)) + Vector((36, 0, -80)))[:] and (112, 2, 62)], 1.6, seed=9)
    k.lathe([(0, -9), (4, -9), (4, 9), (0, 9)], 16, M=T(104, 0, 66) @ RX(90), mat="Rust")
    k.sweep(curve([(0, 0, 110), (0, 0, 100), (7, 0, 92), (2, 0, 84), (-5, 0, 89)], 16), [2, 2, 1.8, 1], 10, mat="Rust")
    cask_like = T(0, 0, 44)
    k.lathe([(15, 0), (17, 1), (21, 30), (22.4, 31), (22.4, 34), (20.6, 34), (16, 3), (0, 3)], 36, M=cask_like, mat="Wood", ang=40)      # bucket
    for z, r in ((6, 18), (26, 21.4)):
        k.lathe([(r - 1, -1.6), (r + 0.6, -1.6), (r + 0.6, 1.6), (r - 1, 1.6)], 36, M=cask_like @ T(0, 0, z), mat="Rust", ang=40)
    k.sweep(curve([(0, -21, 76), (0, -16, 92), (0, 0, 99), (0, 16, 92), (0, 21, 76)], 18), 1.1, 8, mat="Rust")
    m = T(-20, 18, 2) @ RZ(28) @ RX(22) @ RY(-16)              # corner of a chest
    h.plank((52, 36, 26), m @ T(0, 0, 4), seed=11, r=2, shade=0.8)
    for x in (-24, 24):
        k.box((5, 38, 28), M=m @ T(x, 0, 4), c=1.2, mat="Brass")
    k.box((54, 38, 3), M=m @ T(0, 0, 10), c=0.8, mat="Brass")
    h.pole([(30, -26, 4), (54, -52, 74)], 2.1, "Wood", 14, 12)  # spade
    k.plate([(-9, 0), (9, 0), (8, 20), (0, 27), (-8, 20)], 1.6, M=aim(Vector((-24, 26, -70)), (30, -26, 10)) @ RX(90) @ T(0, -4, 0), c=0.4, mat="Steel")
    lamp(h, (-52, 92, 130), 1.1, 6)


# ---------------------------------------------------------------- Landmark

@add("SM_Salt_Landmark", light=8000, picture=2048, cage=9.0)
def landmark(h):
    """The Upright Ship: a bow standing on end in a hill of salt steps, lanterns on it, lamplight behind its hatches."""
    k = h.k
    pools = [(150, -96, 66, 74, 1.4), (62, -196, 58, 58, 2.2), (-150, -128, 62, 66, 3.7), (-206, 40, 60, 46, 4.3), (-90, 190, 66, 62, 5.1), (100, 168, 62, 48, 6.6), (222, 44, 58, 36, 7.2), (190, -218, 46, 24, 8.8), (-30, -270, 40, 26, 9.1), (-250, -120, 44, 26, 3.1), (20, 268, 44, 24, 2.9)]

    def hill(U, V, P):
        r, a = np.hypot(U, V), np.arctan2(V, U)
        w = r + 16 * np.sin(a * 5 + 1) + 22 * pn(P, 110, 4) + 7 * np.abs(np.sin(a * 13))
        q = np.clip(1 - w / 318, 0, 1)
        t = hc.terraces(q * 7.5, 0.10) / 7.5
        flute = 5 * np.abs(pn(np.stack([a * r / 9, r / 60, 0 * a], -1), 1.0, 8))
        return 236 * t ** 0.92 - flute * (q > 0.02) + 3.2 * pop(P, 13, 5) - 6
    rimstone(h, pools, 329, 329, 3.1, 6, 1.5, hill, 10, 0.5)
    L, B, D = 612, 150, 186
    # Ship frame: length to world up, deck side to +X; it leans back, so the game's camera looks onto the deck.
    M = T(46, 6, 104) @ RX(-7) @ RY(-13) @ np_to_m(((0, 0, 1), (0, -1, 0), (1, 0, 0)))
    cov = lambda P: 0.95 * sm(330, 210, P[:, 2] + 60 * pn(P, 60, 7)) + 0.45 * sm(0.05, 0.45, pn(P, 60, 8))
    sides = [(s, ship_side(L, B, D, s, 2.5, 0.72, M=M, sheer=26)) for s in (-1, 1)]
    for s, fn in sides:
        def cut(i, s=s):
            low = 0.0 if i > 3 else 0.05
            hole_ = [(0.0, 0.20 + 0.04 * math.sin(i * 3), 0, 0.2), (0.40 + 0.05 * math.sin(i * 2.1), 1.0, 0.09, 0)] if (3 <= i <= 6 and s > 0) or (7 <= i <= 9 and s < 0) else [(low, 0.46 + 0.1 * math.sin(i), 0, 0), (0.46 + 0.1 * math.sin(i), 1.0, 0, 0)]
            return hole_
        planked(h, lambda U, V, fn=fn: fn(U, V), 0, 1, 13, 0.02, 1.0, seed=21 + s, t=7, cover=cov, cut=cut, nu=74, flip=s < 0, nv=4)
        for v, w in ((0.60, 6.5), (0.80, 7.5)):               # wales
            for a, b in (((0.02, 0.36), (0.46, 0.985)) if v < 0.7 else ((0.02, 0.985),)):
                h.tube(np.asarray(fn(np.linspace(a, b, 70), np.full(70, v))), w, 10, "Wood", 0.05, 14, cover=0.35, shade=0.8, seed=v + s)
    ribs(h, sides, (0.10, 0.2, 0.3, 0.4, 0.5, 0.62), 13, 11, 8, 0.0, 0.98, cover=0.3)
    at = lambda x, y, z: M @ Vector((x, y, z))
    P = np.array([tuple(at(L * u + 0.16 * D * 0 * u, 0, D * 0.12 * u ** 4 - 4)) for u in np.linspace(0, 1, 40)] + [tuple(at(L + 0.16 * D * v * 1.0, 0, D * (0.12 * (1 - v) + v) + 26 * v)) for v in np.linspace(0.05, 1.12, 24)])
    h.tube(P, 9, 14, "Wood", 0.04, 12, cover=0.3, seed=4)      # keel and stem
    beam_ = lambda u: B * max(0.0, 1 - u ** 2.5) ** 0.72
    z_deck = lambda u: D * 0.86 + 26 * u * u
    n = 34
    for i in range(n):                                         # deck planks across; hatches stay open
        u = 0.05 + 0.87 * i / n
        w = beam_(u) * 0.97 - 5
        if w < 6:
            continue
        x = L * u + 0.14 * D * u ** 3
        gaps = [(-26, 26)] if i in (5, 6, 7, 8) else ([(-20, 20)] if i in (17, 18, 19) else [])
        spans = [(-w, w)] if not gaps else [(-w, gaps[0][0]), (gaps[0][1], w)]
        for q, (a, b) in enumerate(spans):
            h.plank((L * 0.87 / n - 1.4, b - a, 5), M @ T(x, (a + b) / 2, z_deck(u)) @ RY(-4 * u), seed=i * 2 + q + 300, cover=0.25, gnaw=0.6, shade=h.rng.uniform(0.72, 1.0))
    for u, hw, hl in ((0.05 + 0.87 * 6.5 / n, 27, 34), (0.05 + 0.87 * 18 / n, 21, 26)):         # hatches with light in them
        x, z = L * u + 0.14 * D * u ** 3, z_deck(u)
        k.box((hl * 2, hw * 2, 2), M=M @ T(x, 0, z - 12), c=0, mat="Amber", sh=0.62)
        for s in (-1, 1):
            h.plank((hl * 2 + 12, 7, 16), M @ T(x, s * (hw + 2), z + 4), seed=s + x)
            h.plank((7, hw * 2 + 12, 16), M @ T(x + s * (hl + 2), 0, z + 4), seed=s + x + 9)
        for q in (-0.33, 0.33):
            k.box((hl * 2, 3, 4), M=M @ T(x, q * hw * 2, z + 4), c=0.6, mat="Rust")
    for s, fn in sides:                                        # rail
        R = np.asarray(fn(np.linspace(0.0, 0.995, 80), np.full(80, 1.0)))
        h.tube(R, 6.5, 12, "Wood", 0.05, 12, cover=0.3, seed=s + 3)
    a, b = at(L * 0.95, 0, D * 1.1), at(L * 1.07, 0, D * 1.52)
    h.pole([a, b], [10, 8, 5], "Wood", 9, 30)                  # bowsprit
    mast0, mast1 = at(L * 0.52, 0, D * 0.86), at(L * 0.50, 0, D * 0.86 + 178)
    h.pole([mast0, mast1], [12, 11, 9], "Wood", 12, 40)
    for i in range(9):
        q = mast1 + (mast1 - mast0).normalized() * 6
        h.plank((4, 5, 34), aim(mast1 - mast0, q) @ RZ(40 * i) @ T(5, 0, 0) @ RY(5), seed=i + 400, gnaw=8, r=0.9)
    yard = [at(L * 0.50, -128, D * 0.86 + 104), at(L * 0.55, 112, D * 0.86 + 116)]
    h.pole(yard, [4, 6.5, 4], "Wood", 14, 30)
    y0, y1 = np.array(yard[0]), np.array(yard[1])

    def sail(U, V):
        p = y0 + (y1 - y0) * (0.02 + 0.46 * U)[..., None]
        fall = 170 * V * (0.72 + 0.28 * np.sin(U * 5 + 0.6))
        return p + np.stack([16 * np.sin(V * 2.4) + 8 * np.sin(U * 9), 0 * U, -fall], -1)
    h.cloth(sail, 90, 60, "Linen", 1.4, 0.97, 6, 1.6, tears=0.17)
    for q, (p0, p1) in enumerate(((mast1, at(L * 0.93, 0, D * 1.12)), (mast1, at(L * 0.12, -beam_(0.12) + 4, D)), (mast1, at(L * 0.12, beam_(0.12) - 4, D)))):
        h.rope([p0, (Vector(p0) + Vector(p1)) / 2 - Vector((0, 0, 12)), p1], 2.2, seed=q)
    for (u, y, dz) in ((0.72, -52, -34), (0.72, 58, -40), (0.36, -112, -36), (0.30, 116, -34)):
        p = at(L * u, y * 1.0, D * 1.03 + 14)
        lamp(h, (p.x, p.y, p.z + dz), 1.9, 34)
    lamp(h, tuple(b + Vector((0, 0, -34))), 2.1, 24)
    anchor(h, T(196, 126, 58) @ RZ(35) @ RX(68) @ RY(20), 1.15, cover=0.5)
    ch = curve([at(L * 0.80, -46, D * 0.9), at(L * 0.62, -140, D * 1.0), Vector((150, -40, 210)), Vector((206, 60, 96)), Vector((190, 90, 74))], 60)
    chain(h, ch, 3.2, "Rust")
    rng = random.Random(5)                                     # salt that climbed the hull
    fnp, fnm = sides[1][1], sides[0][1]
    balls = []
    for i in range(30):
        s, fn = sides[i % 2]
        u = 0.02 + 0.30 * rng.random() ** 1.6
        v = rng.uniform(0.25, 1.0)
        p = np.asarray(fn(np.array(u), np.array(v)))
        q = rng.uniform(46, 84) * (1.2 - 1.2 * u)
        balls.append((*p, q, q, q * rng.uniform(1.1, 2.0)))
    for i in range(10):
        a = 36 * i
        balls.append((*polar(96, a, 158), 90, 90, 90))
    heap(h, balls, 5.2, 2.4, 3.0, seed=17, clip=((-329, -329, 0), (329, 329, 460)))


def np_to_m(rows):
    from mathutils import Matrix
    return Matrix(rows).to_4x4()


@add("SM_Salt_Landmark_Water", "Water", hit="Off", water=True)
def landmark_water(h):
    """Brine for SM_Salt_Landmark, same origin."""
    pool_water(h, [(150, -96, 66, 74, 1.4), (62, -196, 58, 58, 2.2), (-150, -128, 62, 66, 3.7), (-206, 40, 60, 46, 4.3), (-90, 190, 66, 62, 5.1), (100, 168, 62, 48, 6.6), (222, 44, 58, 36, 7.2), (190, -218, 46, 24, 8.8), (-30, -270, 40, 26, 9.1), (-250, -120, 44, 26, 3.1), (20, 268, 44, 24, 2.9)], 3.0)


# ---------------------------------------------------------------- Props

@add("SM_Salt_Anchor", "Rust", light=4000)
def p_anchor(h):
    """An anchor taller than a man, half sunk, its chain running into the salt."""
    M = T(-4, 0, -26) @ RZ(18) @ RY(16) @ RX(20)
    anchor(h, M, 1.35, cover=0.35)
    a = M @ (Vector((0, -7, 137)) * 1.35)
    chain(h, curve([a, a + Vector((7, -5, -60)), a + Vector((14, -4, -112)), Vector((a.x + 30, a.y + 12, 6)), Vector((a.x + 52, a.y + 8, 3)), Vector((112, -20, 1))], 60), 3.0, "Rust")
    rng = random.Random(4)
    heap(h, ring_heap(rng, 34, 8, 46, 40) + [(0, 0, 0, 110, 120, 34), (112, -18, 0, 44, 40, 20)], 2.0, 1.1, 0.8, seed=6)


@add("SM_Salt_Sledge", "Wood", light=4600)
def p_sledge(h):
    """The salt workers' sledge, loaded with sawn blocks."""
    for s in (-1, 1):
        h.k.sweep(curve([(-82, s * 32, 5), (0, s * 32, 5), (62, s * 32, 6), (86, s * 32, 18), (94, s * 32, 34)], 40), 1.0, section=[(-5, -3.5), (5, -3.5), (5, 3.5), (-5, 3.5)], up=(0, 1, 0), mat="Wood", ang=35)
        h.k.sweep(curve([(-82, s * 32, 0.6), (0, s * 32, 0.6), (62, s * 32, 1.4), (88, s * 32, 13)], 30), 1.0, section=[(-0.6, -4), (0.6, -4), (0.6, 4), (-0.6, 4)], up=(0, 1, 0), mat="Rust", ang=35)
        for x in (-60, 0, 54):
            h.plank((7, 6, 20), T(x, s * 32, 17), seed=x + s)
    for i in range(8):
        h.plank((17, 82, 4.4), T(-70 + 19.4 * i, 0, 28), seed=i + 5, cover=0.3)
    h.pole([(92, -36, 33), (92, 36, 33)], 3.2, "Wood", 3, 12)
    rng = random.Random(6)
    for i, (x, y, z) in enumerate(((-54, -19, 0), (-54, 19, 0), (-16, -19, 0), (-16, 19, 0), (22, -19, 0), (22, 19, 0), (-44, -8, 1), (-6, 10, 1), (-24, 0, 2))):
        block(h, (35, 35, 25), T(x, y, 43.5 + 25.5 * z) @ RZ(rng.uniform(-5, 5)), i + 2, rng.uniform(0.92, 1.0))
    for x in (-42, 8):
        h.rope([(x, -42, 28), (x + 1, -40, 58), (x + 2, -28, 80 if x > 0 else 82), (x, 0, 84 if x > 0 else 108), (x + 2, 28, 82), (x, 40, 58), (x, 42, 28)], 1.6, seed=x)
    h.rope([(92, -30, 34), (128, -10, 14), (140, 4, 2), (128, 16, 2), (92, 30, 34)], 1.9, seed=8)


@add("SM_Salt_Blocks", light=3800)
def p_blocks(h):
    """Sawn blocks stacked for a fetch that never came."""
    rng = random.Random(8)
    for i, (x, y, z, a) in enumerate(((-36, -20, 0, 2), (2, -21, 0, -3), (40, -18, 0, 4), (-35, 19, 0, -2), (3, 20, 0, 3), (-18, -18, 1, 4), (20, -19, 1, -2), (-20, 18, 1, 6), (-2, -16, 2, 12), (56, 34, 0, 38))):
        block(h, (36, 38, 27), T(x, y, 13.5 + 27.4 * z) @ RZ(a) @ RX(0 if i < 9 else 0), i + 3, rng.uniform(0.90, 1.0))
    h.cloth(lambda U, V: np.stack([-60 + 74 * U, -46 + 52 * V, 58 + 0 * U + 27 * sm(0.40, 0.55, U) * sm(1.0, 0.8, U + 0.0) - 46 * sm(0.22, 0.0, V) - 40 * sm(0.18, 0.0, U)], -1), 50, 44, "Linen", 1.0, 0.95, 5, 0.6, tears=0.08)
    crystals(h, [(rng.uniform(-60, 70), rng.uniform(-52, 56), 0, rng.uniform(3, 7)) for _ in range(12)])


@add("SM_Salt_Cone", light=3000)
def p_cone(h):
    """A cone of raked salt, higher than the knee, a rake's marks round it."""
    def fn(U, V):
        P = np.stack([U, V], -1)
        r, a = np.hypot(U, V), np.arctan2(V, U)
        w = r * (1 + 0.05 * np.sin(3 * a + 1) + 0.03 * np.sin(7 * a))
        H = 74 * np.clip(1 - w / 78, 0, 1) ** 1.12
        H = H + 0.55 * np.sin(a * 46 + 5 * pn(P, 26, 2)) * sm(-0.2, 0.25, pn(P, 50, 9)) * sm(8, 26, w) * sm(82, 66, w) + 1.6 * pop(P, 8, 3) * sm(84, 60, w) + 1.0 * fbm(P, 7, 5) - 3.5 * np.exp(-((a - 0.7) / 0.35) ** 2) * sm(74, 40, w) * sm(8, 26, w)
        return dict(h=np.maximum(H - 1.0, 0), keep=H > 0.6, part=0.0, cover=0.35 * sm(0.1, 0.5, pn(P, 34, 6)))
    h.field("z", -88, 88, -88, 88, 1.3, fn, "Shell")
    crystals(h, [(*polar(70 + 9 * math.sin(i * 3), 37 * i, 0), 3 + i % 3) for i in range(10)])
    h.pole([(20, -10, 40), (52, -34, 120)], 1.9, "Wood", 3, 14)
    h.plank((3, 34, 7), T(18, -8, 38) @ RZ(-40) @ RX(10), seed=4, cover=0.6)


@add("SM_Salt_WindVane", "Wood", light=3400)
def p_vane(h):
    """Post for the wind arrow, with a ring of the compass."""
    k = h.k
    h.pole([(0, 0, 0), (0, 0, 200)], [5.5, 4.8, 4.2], "Wood", 5, 18, cover=lambda P: 0.9 * sm(40, 8, P[:, 2] + 12 * pn(P, 20, 3)))
    k.lathe([(6, 194), (7, 196), (5, 202), (3, 206), (2.2, 212)], 26, mat="Brass", ang=40)
    k.torus(26, 1.6, (0, 0, 186), seg=60, sides=8, mat="Brass")
    for i in range(4):
        k.sweep([polar(4, 90 * i, 186), polar(26, 90 * i, 186)], 1.0, 8, mat="Brass")
        k.lathe([(3.2, 0), (1.6, 7), (0, 12)], 12, M=T(*polar(27, 90 * i, 186)) @ RZ(90 * i) @ RY(90), mat="Brass")
    h.rope([polar(5.6, 25 * i, 120 + 0.27 * i) for i in range(80)], 1.4, seed=5, raw=True)
    heap(h, ring_heap(random.Random(3), 13, 6, 26, 30) + [(0, 0, 0, 40, 40, 34)], 1.5, 0.8, 0.8, seed=6)


@add("SM_Salt_WindVaneHead", "Brass", light=2600, pivot="Centre", hit="Off")
def p_vane_head(h):
    """Wind arrow with a sock of sailcloth. Origin on the post's axis; the sock flies to +X."""
    k = h.k
    k.lathe([(4.4, -5), (5, -3), (5, 4), (3, 8), (0, 9)], 24, mat="Brass", ang=40)
    k.sweep([(-46, 0, 0), (34, 0, 0)], 1.6, 10, mat="Brass")
    k.plate([(-46, -9), (-62, 0), (-46, 9), (-49, 0)], 1.4, M=RX(90), c=0.3, mat="Brass")
    k.torus(12, 1.2, M=T(34, 0, 0) @ RY(90), seg=36, sides=8, mat="Brass")
    for a in (45, 165, 285):
        k.sweep([(20, 0, 0), (34, 12 * math.cos(math.radians(a)), 12 * math.sin(math.radians(a)))], 0.7, 6, mat="Brass")

    def sock(U, V):
        a = V * TAU
        r = 12 * (1 - 0.45 * U) * (1 + 0.07 * np.sin(U * 14))
        return np.stack([34 + 74 * U, r * np.cos(a) + 5 * np.sin(U * 4) * U, r * np.sin(a) * (1 - 0.2 * U) - 9 * U ** 2], -1)
    for i, mat in enumerate(("Linen", "Ink", "Linen", "Ink")):
        h.cloth(lambda U, V, i=i: sock((i + U) / 4, V), 18, 56, mat, 0.8, 0.98, 3 + i, 0.35, tears=0.0 if i < 3 else 0.10)


@add("SM_Salt_Cask", "Wood", light=4000)
def p_cask(h):
    """Two casks, one fallen and burst, salt running out of it."""
    cask(h, T(-30, -8, 0) @ RZ(12), 26, 76, 4, cover=lambda P: 0.8 * sm(30, 5, P[:, 2] + 10 * pn(P, 20, 4)))
    cask(h, T(-4, 38, 25.5) @ RZ(-24) @ RY(90), 24, 70, 6, cover=0.2, lid=False, gone=(3, 4))
    heap(h, [(72, 8, 0, 62, 50, 30), (54, 16, 4, 40, 34, 34), (94, 0, 0, 44, 40, 14), (-30, -8, 0, 66, 60, 12)], 1.6, 0.6, 0, seed=5)
    crystals(h, [(80 + 8 * math.sin(i * 2), 4 + 26 * math.cos(i * 1.7), 2, 4) for i in range(8)])


@add("SM_Salt_Tools", "Wood", light=3600)
def p_tools(h):
    """Rake, long saw and basket, leaning where they were put down."""
    k = h.k
    for i, (a, b) in enumerate((((-34, 6, 0), (-8, -4, 158)), ((36, 8, 0), (9, 2, 152)), ((4, -36, 0), (0, -2, 150)))):
        h.pole([a, b], 2.3, "Wood", i + 2, 18)
    h.rope([(6 * math.cos(a), 6 * math.sin(a), 138 + 1.5 * a / TAU * 2) for a in np.linspace(0, 3 * TAU, 90)], 1.3, seed=2, raw=True)
    m = aim(Vector((26, -10, 158)), (-8, -4, 158))
    h.plank((52, 6, 7), T(-6, -4, 162) @ RZ(20), seed=3)
    for i in range(9):
        k.lathe([(1.1, 0), (0.9, 8), (0, 12)], 9, M=T(-6, -4, 164) @ RZ(20) @ T(-23 + 5.8 * i, 0, 0), mat="Rust")
    s = T(36, 8, 6) @ RZ(-10) @ RY(-10)
    teeth = [(0, 0), (12, 0)] + [(12 + (2.4 if i % 2 else 0), 4 + 3.2 * i) for i in range(28)] + [(10, 96), (0, 90)]
    k.plate(teeth, 1.0, M=T(33, 9, 10) @ RZ(12) @ RY(-10) @ RX(90) @ SC(1.15), c=0.2, mat="Steel")
    # Basket woven of rope yarn.
    for j in range(13):
        r = 20 + 0.62 * j
        h.rope([(-16 + r * math.cos(a), 34 + r * math.sin(a), 2.0 + 2.5 * j + 0.8 * math.sin(a * 12 + math.pi * (j % 2))) for a in np.linspace(0, TAU, 90)], 1.5, "Linen", seed=j, raw=True, shade=0.92 if j % 2 else 0.8)
    for g in (-1, 1):
        h.rope([(-16 + g * 27, 28, 32), (-16 + g * 33, 34, 44), (-16 + g * 27, 40, 32)], 1.7, seed=g)
    heap(h, [(-16, 34, 22, 50, 50, 40)], 1.5, 0.6, 0, seed=4)
    heap(h, [(0, 0, 0, 92, 74, 12), (36, 10, 0, 34, 30, 16)], 1.7, 0.7, 0, seed=7)


@add("SM_Salt_Figurehead", "Wood", light=5200)
def p_figurehead(h):
    """A ship's figurehead standing slanted in the salt: a heron with laid back wings, a lantern in its beak."""
    M = T(-10, 0, 30) @ RY(-30)
    line = lambda pts, n: np.array([tuple(p) for p in curve(pts, n)])
    tip = (57, 0, 58)

    def make(inner):
        k = inner.k
        inner.tube(line([(4, 0, -64), (4, 0, -34), (6, 0, -4), (5, 0, 22), (1, 0, 42)], 44), [15, 21, 23, 20, 12.5], 28, rough=0.02, flat=0.84)
        inner.tube(line([(0, 0, 34), (-9, 0, 56), (-7, 0, 76), (6, 0, 90), (22, 0, 90)], 44), [13.5, 9.5, 7.2, 6.8, 7.4], 22, rough=0.0)
        k.ball((25, 16.5, 16.5), (25, 0, 87), 26, 16, M=None)
        inner.tube(line([(29, 0, 87), (43, 0, 74), tip], 26), [6.6, 4.0, 1.5], 16, rough=0.0)
        inner.tube(line([(27, 0, 80), (38, 0, 70), (50, 0, 61)], 20), [4.6, 3.2, 1.3], 14, rough=0.0)
        for s in (0,):                                         # one long plume behind the head
            inner.tube(line([(20, s * 4, 94), (4, s * 5, 101 - 2 * abs(s)), (-14, s * 6, 101 - 5 * abs(s)), (-36 + 7 * abs(s), s * 7, 94 - 9 * abs(s))], 26), [3.2, 4.6, 4.0, 1.0], 12, rough=0.0)
        for i in range(9):                                     # breast feathers, carved in long tongues
            a = math.radians(-66 + 132 / 8 * i)
            inner.tube(line([(3 + 13 * math.cos(a), 12 * math.sin(a), 36), (7 + 20.5 * math.cos(a), 17 * math.sin(a), 8), (6 + 20 * math.cos(a), 17.4 * math.sin(a), -22), (5 + 15 * math.cos(a), 14 * math.sin(a), -46 - 6 * (i % 2))], 24), [1.6, 3.4, 3.2, 1.2], 9, rough=0.0)
        for s in (-1, 1):
            k.ball((26, 15, 34), (-3, s * 16, 24), 20, 14)     # shoulder
            for i in range(8):                                 # flight feathers, spread like a hand
                f = i / 7
                root = np.array([-2 - 2 * f, s * (17 - 2 * f), 36 - 36 * f])
                end = np.array([-66 + 14 * f, s * (47 - 17 * f), 46 - 80 * f])
                bow = np.array([-4, s * 9, 7])
                inner.tube(line([root, root * 0.62 + end * 0.38 + bow, root * 0.25 + end * 0.75 + bow * 0.8, end], 26), [4.4, 6.4, 6.6, 2.0], 14, rough=0.0, flat=0.34)
            for i in range(6):                                 # the row over them
                f = i / 5
                root = np.array([2, s * (20 - f), 38 - 30 * f])
                end = np.array([-32 + 7 * f, s * (36 - 9 * f), 40 - 52 * f])
                bow = np.array([0, s * 10, 4])
                inner.tube(line([root, root * 0.5 + end * 0.5 + bow, end + bow * 0.35], 20), [4.6, 6.4, 2.2], 14, rough=0.0, flat=0.42)
        for s in (-1, 1):                                      # scrolls where it sat on the bow
            a = np.linspace(0, 2.1 * TAU, 60)
            q = 13 * (1 - 0.36 * a / a[-1] * 2.1)
            inner.tube(np.stack([-15 - q * np.cos(a), 0 * a + s * 12, -34 + q * np.sin(a)], -1), 3.6, 10, rough=0.0)
    head = np.array(tuple(M @ Vector((26, 0, 84))))
    h.grown(make, 1.15, lambda V, N: 0.30 * pn(V, (3, 3, 40), 3) - 1.6 * np.clip(pn(V, 15, 5) - 0.32, 0, 1) + 0.15 * fbm(V, 5, 4), "Wood", 1, 1.0,
            lambda P: np.clip(0.75 * sm(0.0, 0.4, pn(P, 26, 6)) * sm(-0.2, 0.5, pn(P, 60, 2)) * sm(16, 40, np.linalg.norm(P - head, axis=1)) + 0.5 * sm(34, 8, P[:, 2]), 0, 1), M=M)
    k = h.k
    for s in (-1, 1):                                          # eyes, and the collar that held it
        k.lathe([(0, 1.0), (1.8, 0.8), (2.0, 0), (3.4, 0), (3.4, 0.9), (2.4, 1.5), (0, 1.8)], 20, M=M @ T(29, s * 7.2, 89) @ RX(-90 * s), mat="Brass", ang=50)
    k.lathe([(9.6, -3), (11, -2.4), (11.2, 2.4), (9.6, 3)], 44, M=M @ T(-8.2, 0, 58) @ RY(-8), closed=True, mat="Brass", ang=40)
    at = M @ Vector((tip[0] - 5, 0, tip[2] + 3))
    lamp(h, (at.x, 0, at.z - 26), 1.15, 9)
    drift(h, [(16, 0, 42, 40, 30), (-28, 8, 48, 34, 20), (46, 10, 34, 30, 13)], (-92, 92, -58, 58), 7, 1.2)


@add("SM_Salt_Tent", "Linen", light=4800, hit="Off")
def p_tent(h):
    """A shelter: a sail over an oar, a bedroll, a lamp. Open to +X."""
    k = h.k
    h.pole([(74, -58, 0), (62, -8, 128)], 2.8, "Wood", 2, 16)
    h.pole([(74, 58, 0), (62, 8, 128)], 2.8, "Wood", 3, 16)
    h.pole([(80, 0, 120), (-86, 0, 66)], [2.8, 3.2, 2.6], "Wood", 4, 18)
    h.rope([(63 + 5 * math.cos(a), 6 * math.sin(a), 116 + 0.9 * a) for a in np.linspace(0, 3 * TAU, 80)], 1.4, seed=1, raw=True)

    def sail(U, V):
        x = 70 - 158 * U
        ridge = 118 - 52 * U
        s = V * 2 - 1
        w = 78 - 20 * U
        y = w * s
        z = ridge * (1 - np.abs(s) ** 0.86) + 6 * np.sin(U * 9) * np.abs(s) * (1 - np.abs(s)) - 7 * np.sin(np.pi * U) * (1 - np.abs(s))
        return np.stack([x + 6 * np.sin(s * 6) * (U < 0.02), y, np.maximum(z + 3, 1.5)], -1)
    h.cloth(sail, 76, 84, "Linen", 1.2, 0.96, 4, 1.0, cover=lambda P: 0.8 * sm(26, 4, P[:, 2]), tears=0.07)
    for x, y in ((60, -84), (60, 84), (-60, -68), (-60, 68)):
        edge = math.copysign(78 - 20 * (70 - x) / 158, y)
        out = math.copysign(17, y)
        h.pole([(x, edge + out * 0.85, 0), (x, edge + out * 1.1, 14)], 1.7, "Wood", x, 6)
        h.rope([(x, edge * 0.96, 6), (x, edge + out, 10)], 1.1, seed=y)
    for i in range(5):                                         # bedroll
        h.pole([(20 - 60, -14 + 7 * i, 5), (44, -14 + 7 * i + 2, 5)], 4.4, "Leather", i + 20, 14, amount=0.6)
    h.pole([(-38, -20, 13), (-38, 18, 13)], 7, "Linen", 31, 16)
    lamp(h, (66, 0, 92), 1.0, 6)
    block(h, (30, 26, 20), T(46, 36, 10) @ RZ(20), 3)
    heap(h, [(-74, 0, 0, 40, 110, 22), (0, 72, 0, 90, 26, 14), (4, -72, 0, 90, 26, 14)], 2.0, 0.9, 0, seed=5)


@add("SM_Salt_FishBones", "Bone", light=4000)
def p_fish(h):
    """Bones of a fish as long as a boat, bleached, half buried."""
    fish(h, T(6, 0, 20) @ RZ(8) @ RY(-4), 2.0, n=17)
    heap(h, [(-70, 4, 0, 130, 60, 22), (40, 6, 0, 110, 54, 26), (90, 26, 0, 46, 34, 18), (0, -30, 0, 70, 40, 14)], 2.0, 1.0, 0, seed=8)


@add("SM_Salt_Dinghy", "Wood", light=5000)
def p_dinghy(h):
    """A small boat lying on its side, a hole in it, salt in the hollow."""
    M = T(-92, 14, 6) @ RX(38)
    sides = [(s, ship_side(196, 44, 50, s, 3.0, 0.7, M=M, sheer=12)) for s in (-1, 1)]
    for s, fn in sides:
        planked(h, fn, 0, 1, 6, 0.0, 1.0, 0, 3 + s, 2.6, 0.35, cut=(lambda i, s=s: [(0, 0.32, 0, 0.2), (0.56, 1.0, 0.14, 0)] if s < 0 and i in (2, 3) else [(0, 1, 0, 0)]), nu=54, flip=s < 0)
        R = np.asarray(fn(np.linspace(0, 0.99, 40), np.full(40, 1.0)))
        h.tube(R, 2.6, 10, "Wood", 0.04, 8, cover=0.2)
    ribs(h, sides, (0.14, 0.3, 0.46, 0.62, 0.78), 4, 3.4, 2.4, 0, 0.98)
    for u, w in ((0.0, 0), (0.34, 40), (0.62, 32)):
        if w:
            h.plank((17, 2 * w, 3.2), M @ T(196 * u, 0, 36), seed=u * 9, cover=0.2)
    for i in range(4):                                         # transom
        h.plank((3.4, (40, 66, 78, 82)[i], 12), M @ T(1, 0, 7 + 12.4 * i), seed=i + 30, cover=0.3)
    h.pole([(-60, -58, 2), (70, -52, 5)], [2, 2, 1.8], "Wood", 8)
    h.cloth(lambda U, V: np.stack([70 + 40 * U, -52 + (V - 0.5) * 15 * np.sin(np.pi * (0.25 + 0.7 * U)), 5 + 0 * U], -1), 24, 10, "Wood", 2.4, 0.95, 6, 0.1)
    drift(h, [(-44, 20, 60, 34, 34), (28, 26, 54, 30, 29), (-10, -30, 70, 24, 17), (62, 0, 30, 34, 15)], (-114, 114, -70, 72), 9, 1.3)


@add("SM_Salt_DigMound", light=4000)
def p_mound(h):
    """Something lies under this crust: a lifted plate, a strap of brass, a marker of cloth."""
    k = h.k
    heap(h, [(0, 0, 0, 150, 130, 46), (-34, 22, 0, 80, 70, 54), (40, -26, 0, 70, 60, 34)], 2.0, 1.2, 0.4, seed=4)
    slabs_round(h, [(22, 14, 30, 60, 20, -38), (-10, -36, 24, 46, 100, 24), (-46, 6, 30, 40, 200, 20), (54, -30, 12, 34, 40, 10)], 6)
    m = T(6, 2, 27) @ RZ(24) @ RX(12) @ RY(18)
    h.plank((44, 30, 20), m, seed=3, r=2, shade=0.75)
    for x in (-16, 16):
        k.box((5, 32, 22), M=m @ T(x, 0, 0), c=1.4, mat="Brass")
    k.lathe([(5, 0), (5.6, 1), (5.2, 4), (0, 5)], 20, M=m @ T(0, 0, 10), mat="Brass")
    h.pole([(-40, -30, 6), (-46, -34, 104)], 2.2, "Wood", 4, 12)
    h.cloth(lambda U, V: np.stack([-46 + 40 * U, -34 + 5 * np.sin(U * 6) * U, 102 - 20 * V + 2 * np.sin(U * 5) - 7 * U * U], -1), 30, 18, "Ink", 0.8, 0.98, 4, 0.4, tears=0.09)
    crystals(h, [(*polar(52, 60 * i, 12), 5) for i in range(6)])


# ---------------------------------------------------------------- Rooms to look at

SCENES = {
    "salt_room": dict(sky=(0.62, 0.78, 0.92), sky_power=0.34, sun=(0.55, 0.62, -0.62), sun_power=2.5, sun_colour=(1.0, 0.90, 0.74), at=(-330, 0, 40), far=1900, angle=52, things=[
        *[(("SM_Salt_FloorPath" if j == 0 else "SM_Salt_FloorAlt" if (i, j) in ((1, 1), (-1, -1)) else "SM_HazardCrust" if (i, j) == (0, -1) else "SM_Salt_Floor2" if (i * 2 + j) % 3 == 0 else "SM_Salt_Floor"), 400 * i, 400 * j, 0 if j == 0 else 90 * ((i * 3 + j * 5) % 4)) for i in (-2, -1, 0, 1) for j in (-2, -1, 0, 1, 2) if (i, j) != (1, 1)],
        ("SM_HazardCrustSunk", 400, 400, 0), ("SM_HazardCrustSunk_Water", 400, 400, 0),
        *[(("SM_Salt_Wall", "SM_Salt_Wall2", "SM_Salt_WallAlt", "SM_Salt_Wall", "SM_Salt_Wall2")[j], -1020, -800 + 400 * j, 0) for j in range(5)],
        ("SM_Salt_WallLow", 620, -400, 0), ("SM_Salt_WallLow", 620, -800, 0), ("SM_Salt_Pillar", -960, -200, 0), ("SM_Salt_Pillar", -960, 200, 40), ("SM_Salt_Light", -560, 160, 0), ("SM_Salt_Light", 200, -190, 90),
        ("SM_Salt_Big", -640, 520, 0), ("SM_Salt_Tall", -760, -560, 0), ("SM_Salt_Tall", -640, -660, 120), ("SM_Salt_Low", -420, -520, 0), ("SM_Salt_Low_Water", -420, -520, 0), ("SM_Salt_Clutter", -120, -300, 0), ("SM_Salt_Breakable", -300, 260, 0),
        ("SM_Salt_Anchor", 140, -620, 200), ("SM_Salt_Sledge", 60, 240, 30), ("SM_Salt_Cone", -300, 620, 0), ("SM_Salt_WindVane", -180, 420, 0), ("SM_Salt_WindVaneHead", -180, 420, 50, 212), ("SM_Salt_DigMound", 360, -480, 20)]),
    "salt_rooms": dict(sky=(0.62, 0.78, 0.92), sky_power=0.34, sun=(0.55, 0.62, -0.62), sun_power=2.5, sun_colour=(1.0, 0.90, 0.74), at=(-150, 0, 60), far=2300, angle=50, things=[
        *[("SM_Salt_Floor2" if (i * 2 + j * 3 + i * j) % 5 in (0, 2) else "SM_Salt_Floor", 400 * i, 400 * j, 90 * ((i * 3 + j * 5 + i * j) % 4)) for i in (-3, -2, -1, 0, 1, 2) for j in (-3, -2, -1, 0, 1, 2, 3)],
        ("SM_Salt_Landmark", -760, 0, 0), ("SM_Salt_Landmark_Water", -760, 0, 0), ("SM_ShipRibs", 40, -640, 60), ("SM_SaltMill", -420, 720, 0), ("SM_SaltMillSails", -358, 720, 0, 352), ("SM_SaltPans", 120, 520, 0), ("SM_SaltPans_Water", 120, 520, 0), ("SM_DigRig", 260, -40, 0),
        ("SM_HazardBoom", -260, -300, 0), ("SM_HazardBoomArm", -260, -300, 30, 78), ("SM_Salt_Dinghy", 420, 260, 200), ("SM_Salt_FishBones", -200, 330, 70), ("SM_Salt_Tent", -540, -640, 30), ("SM_Salt_Blocks", 440, -330, 0), ("SM_Salt_Figurehead", -340, 60, 20), ("SM_Salt_Cask", 340, -560, 0), ("SM_Salt_Tools", -80, 60, 0)]),
}
