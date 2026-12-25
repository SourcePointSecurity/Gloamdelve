"""The Frosted Pumps in detail: bolted steel, brass bands and scales, pipes that burst long ago, and the ice that came out of them.

Tall walls share: a skirting to z = 26, a rib cut in half at y = -200 and 200, a cornice from z = 294.
"""
import math

import numpy as np

import kit_hd_core as hc
import kit_hd_halls as halls
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar
from kit_hd_core import TAU, cells, cracks, d_box, d_line, facets, fbm, mix, pn, ridge, sm, terraces
from kit_hd_parts import capital, Plates, beam, bracket, burst, chain, coping, clip_box, flange, fringe, gauge, gear, icicle, pipe, shard, still_of, wheel


def grow(foot=70.0):
    return lambda P: 0.8 * (1 - sm(0, foot, P[:, 2] + 24 * pn(P, 40, 3))) + 0.6 * sm(232, 296, P[:, 2] + 20 * pn(P, 40, 4)) + 0.4 * sm(0.05, 0.45, pn(P, 48, 6))


def ribs(h, ys, seed, z0=26, z1=295, x=14.0):
    for i, y in enumerate((*ys, -200, 200)):
        w = 15.0
        lo, hi = (y, y + w / 2) if y == -200 else (y - w / 2, y) if y == 200 else (y - w / 2, y + w / 2)
        rim = ("-y",) if y == -200 else ("+y",) if y == 200 else ()
        part = 0.0 if rim else None
        h.stone((-8, lo, z0), (x - 4, hi, z1), 2.0, r=1.4, rough=0.4, bites=0.5, corners=0.4, split=0.3, crack=0, rim=rim, part=part, seed=seed + i)
        mid = (max(lo, y - 4.4), min(hi, y + 4.4))
        h.stone((x - 5, mid[0], z0 + 8), (x, mid[1], z1 - 8), 2.0, r=1.2, rough=0.4, bites=0.5, corners=0.4, split=0.3, crack=0, rim=rim, part=part, seed=seed + i + 20)
        h.stone((-8, lo, z0), (x + 3, hi, z0 + 12), 1.8, r=1.6, rough=0.5, bites=0.8, corners=0.6, split=0.3, crack=0, rim=rim, part=part, seed=seed + i + 40)
        for z in np.arange(z0 + 24, z1 - 14, 26):
            if not rim:
                h.k.rivet((x, y, z), (1, 0, 0), 2.4, mat="Brass", seg=16)


def shell(h, seed, rows=((26, 150, (-100, 0, 100)), (166, 294, (-100, 0, 100))), change=None, band=True, rib=(-100, 0, 100), base=2.0, main=None, press=15, dent=1.0):
    h.sill = "Steel"
    h.k.box((13, 400, 296), (-13.5, 0, 148), c=0, sh=0.35, part=0.0, mat="Steel")
    pl = Plates(seed)
    for z0, z1, joints in rows:
        pl.band(z0, z1, joints, press=press)
    steel, brass = h.slot("Steel"), h.slot("Brass")

    def fn(U, W):
        P = np.stack([U, W], -1)
        still = still_of(U)
        g = pl.read(U, W, r=2.1, pitch=19, inset=7.5, still=still, dent=dent)
        out = dict(h=base + g["h"], shade=g["shade"], part=g["part"], mat=np.full(U.shape, steel))
        if band:                                              # the brass scale at eye height
            v = W - 158
            on = np.abs(v) < 8
            tick = np.abs((U + 200) % 8 - 4)
            long = np.floor((U + 200) / 8) % 5 == 0
            H = 9.5 + ridge(np.abs(v) - 6.4, 1.6, 2.0) - 1.3 * sm(1.0, 0.4, tick) * (np.abs(v + np.where(long, 0, 2)) < np.where(long, 4.6, 2.4)) + 0.5 * pn(P, 24, 5) * still
            out["h"], out["mat"], out["part"], out["shade"] = np.where(on, H, out["h"]), np.where(on, brass, out["mat"]), np.where(on, 0.0, out["part"]), np.where(on, 1.0, out["shade"])
        if change:
            change(U, W, out, P, still)
        out["h"] = np.minimum(out["h"], 19.4)
        return out
    height = h.field("x", -200, 200, 22, 296, 1.6, fn, main or "Steel", skirt=-9.0)
    beam(h, 0, 26, -20, 17.5, "Steel", seed + 1, r=2.4, bolts=50)
    h.k.box((3, 400, 3.4), (17, 0, 27), c=1.0, mat="Brass", part=0.0)
    beam(h, 294, 307, -20, 14, "Steel", seed + 3, r=2.0)
    beam(h, 306, 314, -20, 20, "Steel", seed + 5, r=2.6)
    coping(h, seed + 9, "Steel", "Brass", ice="Ice")
    ribs(h, rib, seed + 60)
    h.grow = grow()
    return height


def ice_mass(h, make, voxel=1.5, seed=1, smooth=3, bend=None, rough=0.55, scale=7.0):
    """Ice that grew together: soft swellings, small dimples as in old melted ice, white where it is thin."""
    def skin(V):
        a, _, _, _ = cells(V, 7.5, seed + 2)
        return 0.80 + 0.20 * np.clip(a / 7.5, 0, 1)
    return h.fused(make, voxel, "Ice", smooth, skin, 0.0, rough=rough, scale=scale, seed=seed, wear=0.8, bend=bend or clip_box((-20, -199.6, 0), (19.8, 199.6, 320)))


def lobes(inner, spots, flat=0.7):
    for i, (x, y, z, s) in enumerate(spots):
        inner.globe(lambda D, s=s, i=i: dict(h=s / 2 * (1 + 0.16 * pn(D * s, s * 0.55, i))), 30, 20, M=T(x, y, z) @ SC(flat, 1, 0.8))


def flow(inner, rng, x, y, z0, z1, r0, r1, sway=5.0, seg=14):
    """One frozen trickle from z0 down to z1."""
    n = max(8, int(abs(z0 - z1) / 5))
    t = np.linspace(0, 1, n)
    P = np.stack([t * 60, t * 0 + y, t * 0], -1)
    path = np.stack([x + 1.6 * pn(P, 14, y), y + sway * pn(P, 22, y + 3), z0 + (z1 - z0) * t], -1)
    r = r0 + (r1 - r0) * t + 0.5 * r0 * np.clip(pn(P, 9, y + 5), -0.5, 1)
    inner.tube(path, list(np.maximum(0.5, r)), seg, rough=0.08, scale=8)


def drift(inner, y, w, tall, x=11.5, deep=12.0):
    inner.globe(lambda D: dict(h=1 + 0.14 * pn(D * 3, 1.2, y)), 48, 28, M=T(x, y, 0) @ SC(deep, w / 2, tall))


# ---------------------------------------------------------------- Walls

def wall_main(h):
    """The cold main runs below the cornice, bearded with ice."""
    shell(h, 11)
    pipe(h, [(8, -200, 272), (8, 200, 272)], 11, "Steel", seed=3)
    for y in (-188, -50, 50, 188):
        flange(h, (8, y, 272), (0, 1, 0), 10, "Brass", 10)
    for y in (-120, 120):
        bracket(h, (8, y, 272), 11.4)
    rng = np.random.default_rng(3)

    def ice(inner):
        lobes(inner, [(8, -124, 276, 40), (9, -96, 273, 34), (6, -146, 274, 28), (8, 12, 277, 42), (9, -14, 274, 34), (7, 36, 274, 28), (8, 130, 277, 38), (8, 152, 274, 26)])
        for y in np.linspace(-150, -82, 11):
            flow(inner, rng, 11, y, 270, 270 - rng.uniform(20, 92), 4.6, 0.6)
        for y in np.linspace(-28, 48, 12):
            flow(inner, rng, 11, y, 270, 270 - rng.uniform(24, 118), 4.8, 0.6)
        for y in np.linspace(114, 160, 7):
            flow(inner, rng, 11, y, 270, 270 - rng.uniform(16, 66), 4.4, 0.6)
        drift(inner, -112, 104, 34)
        drift(inner, 12, 120, 42)
        drift(inner, 138, 70, 24)
    ice_mass(h, ice, 1.7, 4)
    fringe(h, rng, 16.5, -192, 192, 306, 17, 34, 2.0, depth=1.0)
    for y0, y1, L, n in ((-188, -160, 34, 5), (62, 104, 36, 6), (164, 190, 26, 4)):
        fringe(h, rng, 11, y0, y1, 262, L, n, 3.0)


def wall_pump(h):
    """A pump the height of the wall: two cylinders and a flywheel, all of it stopped in the same second."""
    def change(U, W, out, P, still):
        d = np.hypot(U - 104, W - 152)
        pit = d < 82
        out["h"] = np.where(pit, np.where(d < 74, -10 + 0.4 * fbm(P, 9, 3), 7 + ridge(d - 78, 4.4, 3.6)), out["h"])
        out["mat"] = np.where(pit, np.where(d > 74, h.slot("Brass"), out["mat"]), out["mat"])
        out["shade"] = np.where(d < 74, 0.55, out["shade"])
        out["part"] = np.where(pit, 0.4, out["part"])
    shell(h, 12, ((26, 294, (-150, -10, 40)),), change, band=False, rib=(), press=16)
    k = h.k
    gear(h, T(2, 104, 152) @ RY(90), 71, 34, 11, "Steel", 6, "Brass")
    for y, q in ((-116, 26), (-46, -18)):                     # the cylinders
        m = T(2, y, 60) @ SC(0.66, 1, 1)
        k.lathe([(0, 0), (23, 0), (25, 2), (25, 12), (20, 14), (20, 34), (21.4, 35), (21.4, 41), (20, 42), (20, 78), (21.4, 79), (21.4, 85), (20, 86), (20, 116), (25, 118), (25, 128), (23, 130), (11, 132), (9, 142), (12, 144), (12, 152), (6, 154)], 80, M=m, mat="Steel", ang=38)
        for z in (38, 82):
            k.lathe([(20.4, z - 7), (22.6, z - 6), (22.6, z + 6), (20.4, z + 7)], 80, M=m, mat="Brass", ang=38)
        for a in range(0, 360, 30):
            for z in (7, 123):
                p = polar(22, a, z)
                k.tube(2, 9, M=m @ T(p[0], p[1], p[2] - 4.5), seg=6, c=0.5, mat="Brass")
        k.tube(4.2, 74 + q, M=m @ T(0, 0, 150), seg=32, c=0.8, mat="Steel")
        k.lathe([(0, -5), (9, -5), (9.6, -4), (9.6, 4), (9, 5), (0, 5)], 36, M=T(7, y, 236 + q * 0.6) @ RY(90), mat="Brass", ang=40)
        gauge(h, T(17.4, y, 128) @ RY(90) @ SC(1, 1, 0.4), 10, needle=20 + q)
    # The beam above, that once rocked.
    k.sweep([(6, -160, 262), (6, -80, 268), (6, 20, 262), (6, 86, 234)], 1.0, section=[(-3, -13), (3, -13), (4.4, -11), (4.4, -8), (2.4, -7), (2.4, 7), (4.4, 8), (4.4, 11), (3, 13), (-3, 13)], up=(1, 0, 0), mat="Steel", ang=30)
    k.sweep([(12, 84, 236), (13, 92, 190), (13, 104 + 26, 152 + 18)], 1.0, section=[(-2, -5), (2, -5), (2, 5), (-2, 5)], up=(1, 0, 0), mat="Brass", ang=30)
    k.lathe([(0, -5), (12, -5), (13, -4), (13, 4), (12, 5), (0, 6)], 44, M=T(9, -80, 266) @ RY(90), mat="Brass", ang=40)
    pipe(h, [(5, -200, 48), (5, -116, 48), (5, -46, 48), (5, 8, 48), (5, 24, 64), (5, 24, 296)], 8, "Steel")
    pipe(h, [(5, 200, 48), (5, 176, 48), (5, 168, 34), (5, 168, 24)], 7, "Steel")
    for at, way in (((5, -188, 48), (0, 1, 0)), ((5, -80, 48), (0, 1, 0)), ((5, 24, 120), (0, 0, 1)), ((5, 24, 230), (0, 0, 1)), ((5, 188, 48), (0, 1, 0))):
        flange(h, at, way, 7.4, "Brass", 8)
    wheel(h, T(17.4, 24, 172) @ RY(90) @ SC(1, 1, 0.45), 17, 2.2, "Brass")
    rng = np.random.default_rng(5)

    def ice(inner):
        lobes(inner, [(8, -118, 214, 46), (8, -44, 206, 40), (7, 60, 262, 38), (6, 24, 256, 30), (8, 116, 84, 44), (8, 84, 92, 34)])
        for y in np.linspace(-142, -92, 9):
            flow(inner, rng, 13, y, 212, 212 - rng.uniform(24, 110), 4.8, 0.6)
        for y in np.linspace(-66, -24, 8):
            flow(inner, rng, 14, y, 204, 204 - rng.uniform(20, 90), 4.6, 0.6)
        for y in np.linspace(70, 150, 13):
            flow(inner, rng, 11, y, 222 - abs(y - 104) * 0.8, 60 + rng.uniform(-20, 60), 4.2, 0.8)
        drift(inner, -80, 160, 38)
        drift(inner, 108, 130, 58)
    ice_mass(h, ice, 1.8, 8)
    fringe(h, rng, 11, -160, 84, 252, 40, 22, 2.8, depth=1.6)
    fringe(h, rng, 16.5, -192, 192, 306, 16, 34, 2.0, depth=1.0)


def wall_split(h):
    """Water froze between the plates and forced them apart; it stands in the wound now, clear as glass."""
    def crackline(U, W):
        P = np.stack([U, W], -1)
        c = -30 + (W - 150) * 0.42 + 26 * pn(np.stack([0 * U, W], -1), 40, 3) + 5 * pn(P, 11, 4)
        half = 30 * np.exp(-((W - 142) / 82) ** 2) + 5
        return np.abs(U - c) - half

    def change(U, W, out, P, still):
        d = crackline(U, W)
        out["h"] = out["h"] + 12 * np.exp(-np.clip(d, 0, 99) / 17) * still - 0.6 * (d < 30) * sm(0.3, 0.6, pn(P, 9, 7))
        out["shade"] = out["shade"] * (1 - 0.3 * sm(24, 0, d))
        out["keep"] = d > 0
    shell(h, 13, change=change, rib=(-100, 100), dent=1.6)

    def glass(U, W):
        P = np.stack([U, W], -1)
        f = np.abs(facets(P, 26, 5, 0.9, True))
        return dict(h=np.minimum(4 + 9 * sm(12, -18, crackline(U, W)) + 0.7 * f + 1.2 * pn(P, 18, 6), 17), shade=0.75 + 0.25 * sm(0, 6, f), part=0.4, keep=crackline(U, W) < 9)
    h.field("x", -150, 96, 26, 294, 1.5, glass, "Ice")
    rng = np.random.default_rng(6)
    for i in range(24):
        z = rng.uniform(60, 236)
        c = -30 + (z - 150) * 0.42 + 26 * float(pn(np.array([[0, z]]), 40, 3)[0])
        side = rng.choice((-1, 1))
        shard(h, (3, c + rng.uniform(-16, 16), z), (0.8, side * rng.uniform(0.2, 0.9), rng.uniform(-0.3, 0.7)), rng.uniform(15, 30), rng.uniform(4, 8), "Ice", i, 5 + i % 2)
    for i in range(9):                                        # rivets that flew, plates that hang
        y, z = -30 + rng.normal(0, 46), rng.uniform(26, 30)
        h.k.lathe([(1.2, 0), (1.2, 5), (2.6, 5.4), (2.0, 7), (0, 7.6)], 14, M=T(rng.uniform(10, 16), y, z + 2) @ RX(rng.uniform(50, 130)), mat="Brass")
    h.k.lathe([(0, 0), (0, 0.1)], 6, mat="Brass") if False else None

    def ice(inner):
        drift(inner, -52, 150, 54)
        drift(inner, 70, 90, 26)
        for y in np.linspace(-84, 20, 12):
            flow(inner, rng, 12, y, 120 + rng.uniform(-30, 40), 26, 3.8, 5.5)
    ice_mass(h, ice, 1.5, 9)
    pipe(h, [(9, -200, 276), (9, -100, 276)], 8, "Steel")
    pipe(h, [(9, 200, 276), (9, 100, 276)], 8, "Steel")
    for y in (-188, -114, 114, 188):
        flange(h, (9, y, 276), (0, 1, 0), 7.6, "Brass", 8)
    fringe(h, rng, 11, -176, -120, 270, 56, 8, 3.4)
    fringe(h, rng, 11, 118, 180, 270, 64, 9, 3.4)
    fringe(h, rng, 16.5, -192, 192, 306, 17, 34, 2.0, depth=1.0)


def ice_back(h, seed, rows=((26, 294, (-120, 0, 120)),)):
    h.slot("Ice")
    return shell(h, seed, rows, band=False, rib=(), base=0.0)


def alt_fall(h):
    """The main burst: a frozen fall pours out of the torn pipe."""
    ice_back(h, 21)
    k = h.k
    rng = np.random.default_rng(7)
    for s in (-1, 1):
        def torn(a, z, s=s):
            P = np.stack([np.cos(a) * 13, np.sin(a) * 13, z], -1)
            return 13 + 0.4 * fbm(P, 9, 4) + 7 * sm(120, 146, z) * (0.5 + 0.5 * np.cos(5 * a + s))
        m = np.array(T(5, s * 200, 262) @ RX(90 * s))
        ph = 5

        def rip(P, m=m):
            a = np.arctan2(P[:, 1], P[:, 0])
            over = np.clip((P[:, 2] - 118) / 28, 0, 1)
            Q = P.copy()
            Q[:, 2] = np.where(over > 0, 118 + (P[:, 2] - 118) * (0.55 + 0.45 * np.cos(5 * a + 1)), P[:, 2])
            return Q @ m[:3, :3].T + m[:3, 3]
        h.drum(torn, 0, 146, 90, 80, mat="Steel", caps=False, bend=lambda P, rip=rip: clip_box((-20, -200, 0), (19.8, 200, 320))(rip(P)), part=0.3)
        for y in (188, 110):
            flange(h, (5, s * y, 262), (0, 1, 0), 11.6, "Brass", 10)

    def ice(inner):
        for i in range(27):
            t = -1 + 2 * i / 26
            half0, half1 = 44, 150
            y0, y1 = t * half0, t * half1 * (0.8 + 0.2 * abs(t))
            n = 60
            v = np.linspace(0, 1, n)
            y = y0 + (y1 - y0) * v ** 1.5 + 4 * pn(np.stack([v * 50, v * 0 + i, v * 0], -1), 17, i)
            x = 3 + 9 * (1 - abs(t) ** 3) * np.sin(np.clip(v * 1.4 + 0.12, 0, 1) * math.pi / 2) + 2.2 * pn(np.stack([v * 60, v * 0 + i, v * 0], -1), 12, i + 40)
            z = 268 - 262 * v ** 0.94
            r = rng.uniform(6.5, 9.5) * (1 - 0.25 * abs(t)) * (0.75 + 0.35 * v)
            inner.tube(np.stack([x, y, z], -1), r, 16, rough=0.10, scale=11)
        lobes(inner, [(6, y, 270, 34) for y in (-34, -8, 20, 42)] + [(11, y, 10, 44) for y in range(-140, 150, 22)])
    ice_mass(h, ice, 1.8, 3, 2)
    for y0, y1, z, L, n in ((-192, -84, 300, 62, 14), (84, 192, 300, 58, 14), (-184, -72, 250, 80, 12), (72, 184, 250, 90, 12), (-60, 60, 252, 44, 11)):
        fringe(h, rng, 12, y0, y1, z, L, n, 3.6)


def alt_curtain(h):
    """Ice from end to end: a hall of pillars, thick as arms and thin as reeds."""
    ice_back(h, 22)
    rng = np.random.default_rng(9)

    def ice(inner):
        for i in range(30):
            y = -188 + 376 * i / 29 + rng.uniform(-4, 4)
            big = i % 4 == 1
            r = rng.uniform(8.5, 12) if big else rng.uniform(4, 7)
            full = big or rng.random() < 0.45
            if full:
                v = np.linspace(0, 1, 70)
                waist = 1 - 0.45 * np.sin(math.pi * v) ** 0.7
                path = np.stack([5 + 3 * pn(np.stack([v * 60, v * 0 + i, v * 0], -1), 20, i), y + 4 * pn(np.stack([v * 60, v * 0 + i, v * 0], -1), 22, i + 9), 300 - 296 * v], -1)
                inner.tube(path, list(r * waist * (1.15 + 0.12 * np.sin(v * 60 + i))), 18, rough=0.09, scale=10)
            else:
                top = rng.uniform(60, 190)
                flow(inner, rng, 7, y, 300, 300 - top, r, 0.8, 4, 16)
                inner.tube(np.array([(6, y, 2), (6, y, rng.uniform(16, 60))]), [r * 1.5, r * 0.5], 16, rough=0.1)
        lobes(inner, [(11, y, 7, rng.uniform(34, 50)) for y in np.linspace(-182, 182, 17)] + [(5, y, 298, rng.uniform(24, 34)) for y in np.linspace(-182, 182, 13)])
    ice_mass(h, ice, 2.0, 5, 2)
    fringe(h, rng, 14, -192, 192, 306, 40, 40, 2.6, depth=2.5)


def alt_sentinel(h):
    """A diver stands in the ice up to his collar, one glove on a valve he never closed."""
    ice_back(h, 23)
    k = h.k
    m = T(3, 0, 190)
    # Helmet, with three windows and a crest.
    k.lathe([(0, 34), (7, 33.4), (16, 30), (24, 23), (28, 13), (29, 2), (27, -10), (22, -20), (20, -24), (26, -27), (31, -28), (33, -32), (33, -38), (30, -40)], 90, M=m @ SC(0.5, 1, 1), mat="Brass", ang=45)
    for y, z, r in ((0, 2, 13), (-23, 3, 8), (23, 3, 8)):
        x = 14 if y == 0 else 8.6
        q = m @ T(x, y, z) @ RY(90) @ RX(-y * 1.6)
        k.lathe([(r * 0.86, -2), (r * 1.06, -1.6), (r * 1.1, 0.6), (r, 1.8), (r * 0.86, 1.4), (r * 0.82, 0)], 56, M=q, mat="Brass", ang=40)
        k.lathe([(r * 0.84, 0.2), (r * 0.5, 1.4), (0, 1.8)], 40, M=q, mat="Teal" if y == 0 else "Ice", sh=0.8)
        for i in range(8 if y == 0 else 0):
            p = polar(r * 0.97, 45 * i + 22)
            k.tube(1.2, 1.4, M=q @ T(p[0], p[1], 1.4), seg=6, c=0.2, mat="Steel")
        for s in (-1, 0, 1):
            if y == 0:
                k.sweep([(s * 5, -r * 0.8, 1.6), (s * 5, 0, 3.4), (s * 5, r * 0.8, 1.6)], 0.8, 8, M=q, mat="Brass")
    k.sweep([(3 + 0, -1, 190 + 33), (9, 0, 218), (16, 0, 206)], [2.4, 2.8, 2.0], 12, mat="Brass")
    for s in (-1, 1):
        for i in range(3):
            k.rivet((3 + 14 - i * 3.6, s * (10 + 9 * i), 156), (1, s * 0.3 * i, 0), 2.0, mat="Steel", seg=12)

    def suit(inner):
        inner.tube(np.array([(2, 0, 158), (3, 0, 120), (2, 0, 84)]), [36, 38, 31], 40, rough=0.05, scale=16, flat=0.36, up=(0, 1, 0))
        for s, path in ((-1, [(4, -30, 146), (8, -50, 122), (12, -48, 96), (13, -40, 80)]), (1, [(4, 30, 146), (8, 56, 134), (11, 78, 146), (12, 92, 160)])):
            inner.tube(np.array([tuple(p) for p in curve(path, 40)]), [14, 12.5, 11, 9, 8], 24, rough=0.08, scale=7)
            e = path[-1]
            inner.globe(lambda D: dict(h=10 + 0 * D[..., 0]), 26, 18, M=T(e[0], e[1], e[2]) @ SC(0.7, 1, 1.1))
        for s in (-1, 1):
            inner.tube(np.array([(2, s * 15, 92), (4, s * 18, 56), (3, s * 18, 20)]), [16, 14, 14], 26, rough=0.07, scale=9, flat=0.8, up=(0, 1, 0))
    h.fused(suit, 1.4, "Leather", 3, 0.9, rough=0.35, scale=9, layers=0.25, seed=5, bend=clip_box((-20, -199, 0), (17, 199, 320)))
    for z in (96, 100.5):
        k.sweep([(16 - 0.010 * y * y, y, z) for y in np.linspace(-33, 33, 40)], 1.5, 10, mat="Leather")
    k.box((3, 13, 11), (17, 0, 98), c=1, mat="Brass")
    pipe(h, [(5, 200, 164), (5, 150, 164), (5, 104, 164), (5, 104, 296)], 8, "Steel")
    for at, way in (((5, 188, 164), (0, 1, 0)), ((5, 104, 214), (0, 0, 1))):
        flange(h, at, way, 7.6, "Brass", 8)
    wheel(h, T(16, 104, 164) @ RY(90) @ SC(1, 1, 0.45), 17, 2.4, "Brass")
    line = np.array([tuple(p) for p in curve([(8, -8, 224), (12, -40, 246), (10, -90, 226), (11, -140, 250), (6, -170, 296)], 120)])
    h.tube(line, 3.4 + 0.0, 16, "Leather", 0.05, 6, ribs=0)
    rng = np.random.default_rng(8)

    def ice(inner):
        for y in np.linspace(-188, 188, 25):
            top = 96 + 74 * math.exp(-((abs(y) - 74) / 48) ** 2) + rng.uniform(-22, 22)
            if abs(y) < 38:
                top = rng.uniform(44, 88)
            r = rng.uniform(9, 14)
            inner.tube(np.array([(4, y, 0), (6, y + rng.uniform(-4, 4), top * 0.5), (4 if abs(y) > 38 else 11, y + rng.uniform(-5, 5), top)]), [r * 1.2, r, r * 0.3], 18, rough=0.12, scale=12)
        lobes(inner, [(11, y, 8, 44) for y in range(-180, 190, 24)] + [(9, -34, 168, 24), (9, 34, 166, 26), (9, -58, 128, 24), (7, 0, 226, 26), (9, 104, 184, 28), (8, 150, 172, 34)])
        for y in np.linspace(-40, 40, 9):
            flow(inner, rng, 12, y, 164, 164 - rng.uniform(12, 50), 3.4, 0.6)
        for y in np.linspace(132, 172, 6):
            flow(inner, rng, 10, y, 160, 160 - rng.uniform(24, 74), 4, 0.6)
    ice_mass(h, ice, 1.95, 6, 2)
    for i in range(9):
        shard(h, (2, rng.choice((-1, 1)) * rng.uniform(60, 180), rng.uniform(90, 140)), (0.6, rng.uniform(-0.5, 0.5), 0.9), rng.uniform(26, 48), rng.uniform(6, 10), "Ice", i)
    fringe(h, rng, 14, -192, 192, 306, 52, 34, 3.0, depth=2.5)


# ---------------------------------------------------------------- Low walls, pillars

LOW = clip_box((-19.8, -199.6, 0), (19.8, 199.6, 59.9))


def low_foot(h, seed):
    h.sill = "Steel"
    h.stone((-19, -200, 0), (19, 200, 9), 2.0, r=2.0, rough=0.6, bites=0.8, corners=0.6, split=0.4, crack=0, rim=("-y", "+y"), skip=("-z",), seed=seed)
    h.grow = lambda P: 0.6 * (1 - sm(0, 30, P[:, 2] + 10 * pn(P, 26, 3))) + 0.5 * sm(34, 58, P[:, 2]) + 0.3 * sm(0.1, 0.5, pn(P, 40, 6))


def low_pipes(h):
    low_foot(h, 31)
    for s in (-1, 1):
        pipe(h, [(s * 9.4, -200, 21), (s * 9.4, 200, 21)], 8.6, "Steel", seed=s + 3)
        for y in (-150, -30, 90):
            flange(h, (s * 9.4, y + 20 * s, 21), (0, 1, 0), 7.0, "Brass", 8)
    pipe(h, [(0, -200, 45), (0, 200, 45)], 9.6, "Steel", seed=8)
    for y in (-100, 0, 100):
        h.stone((-17, y - 3, 8), (17, y + 3, 40), 1.6, r=1.2, rough=0.4, bites=0.6, corners=0.6, split=0, crack=0, seed=y)
        flange(h, (0, y, 45), (0, 1, 0), 8.6, "Brass", 8)
    rng = np.random.default_rng(3)

    def ice(inner):
        lobes(inner, [(0, -146, 52, 36), (2, -120, 50, 30), (0, 40, 52, 44), (-3, 68, 50, 30), (0, 160, 52, 32)], 0.95)
        for y0, y1 in ((-166, -104), (22, 84), (146, 176)):
            for y in np.linspace(y0, y1, int((y1 - y0) / 7)):
                for s in (-1, 1):
                    flow(inner, rng, s * 12, y, 48, rng.uniform(6, 34), 3.4, 0.7, 3)
    ice_mass(h, ice, 1.25, 4, 2, LOW)


def low_tanks(h):
    """Pressure bottles in a rack, one without its head."""
    low_foot(h, 32)
    for i in range(10):
        y = -180 + 40 * i
        r = 15.6
        off = i == 6
        h.k.lathe([(0, 0), (r - 2, 0), (r, 2), (r, 30), (r - 1, 36), (r - 5, 41), (r - 10, 43.6)] + ([(6, 44), (5, 47), (0, 47)] if not off else [(9, 40), (8, 30), (0, 28)]), 64, (0, y, 8), mat="Steel", ang=50)
        for z in (16, 34):
            h.k.lathe([(r - 0.2, z - 2.4), (r + 0.9, z - 1.8), (r + 0.9, z + 1.8), (r - 0.2, z + 2.4)], 64, (0, y, 8), mat="Brass", ang=40)
        if not off:
            wheel(h, T(0, y, 57), 7.4, 1.3, "Brass", 5)
        for s in (-1, 1):
            gauge(h, T(s * 16.2, y, 34) @ RY(90 * s) @ SC(1, 1, 0.4), 4.4, needle=i * 30) if i % 3 == 1 else None
    for s in (-1, 1):
        for z in (15, 45):
            h.k.box((2.4, 400, 4), (s * 17.6, 0, z), c=0.6, mat="Steel", part=0.0)
        for y in np.arange(-160, 200, 40):
            h.k.box((2.6, 5, 48), (s * 17.8, y, 32), c=0.7, mat="Steel")
    rng = np.random.default_rng(5)

    def ice(inner):
        lobes(inner, [(0, 60, 42, 32), (0, 84, 30, 30), (0, -60, 52, 26), (2, -140, 50, 28)], 0.95)
        for y in np.linspace(40, 104, 9):
            for s in (-1, 1):
                flow(inner, rng, s * 15, y, 42, rng.uniform(4, 20), 3.4, 1.2, 3)
    ice_mass(h, ice, 1.25, 4, 2, LOW)
    for x, y in ((3, 60), (-4, 68)):
        burst(h, rng, (x, y, 36), (0.1, 0.1, 1), 6, 23, 4.6, "Ice", 0.6)


def low_ice(h):
    """The pipe is somewhere under there."""
    low_foot(h, 33)
    pipe(h, [(0, -200, 40), (0, 200, 40)], 11, "Steel")
    for y in (-186, -20, 186):
        flange(h, (0, y, 40), (0, 1, 0), 10, "Brass", 8)
    rng = np.random.default_rng(6)

    def ice(inner):
        for y in np.linspace(-164, 164, 15):
            if abs(y + 20) < 16:
                continue
            lobes(inner, [(rng.uniform(-3, 3), y, rng.uniform(36, 46), rng.uniform(32, 42)), (rng.uniform(-6, 6), y, 12, rng.uniform(34, 44))], 1.0)
        for y in np.linspace(-168, 168, 44):
            if abs(y + 20) < 16:
                continue
            for s in (-1, 1):
                flow(inner, rng, s * 13.5, y, 48, rng.uniform(2, 26), 3.6, 1.6, 3)
    ice_mass(h, ice, 1.35, 7, 2, LOW)
    for i, y in enumerate((-124, 44, 130)):
        burst(h, rng, (0, y, 40), (0.1, 0.1, 1), 6, 20, 4.6, "Ice", 0.7)


PIL = clip_box((-45, -45, 0), (45, 45, 320))


def pillar_ends(h, seed):
    capital(h, "Brass", 6, 0.72, 3.0, studs=6, middle="Ice")
    for z0, z1, m in ((0, 14, "Slate"), (304, 318.2, "Steel")):
        h.stone((-45, -45, z0), (45, 45, z1), 1.9, r=2.6, rough=0.8, bites=1.2, corners=1.0, split=0.5, crack=0.2, skip=("-z",), mat=m, seed=seed + z0, bend=lambda X: halls.octagon(X, 45, 16))
    h.grow = lambda P: 0.75 * (1 - sm(0, 110, P[:, 2] + 26 * pn(P, 34, 3))) + 0.6 * sm(256, 304, P[:, 2]) + 0.3 * sm(0.1, 0.5, pn(P, 40, 6))


def pillar_riser(h):
    pillar_ends(h, 41)
    k = h.k

    def jacket(a, z):
        P = np.stack([np.cos(a) * 30, np.sin(a) * 30, z], -1)
        t = (a / TAU * 16) % 1
        gap = np.minimum(t, 1 - t) * TAU / 16 * 30
        i = np.floor(a / TAU * 16).astype(int) % 16
        own = hc.nhash(i, (z > 146).astype(int), 0 * i, 4)
        split = np.minimum(np.abs(z - 146), 99)
        return 30.4 + 1.0 * own - 1.6 * sm(1.4, 0.2, gap) - 1.2 * sm(1.4, 0, split) + 0.5 * fbm(P, 30, 3) + 0.4 * terraces(fbm(P, 20, 5) * 3, 0.1)
    h.drum(jacket, 32, 284, 200, 160, mat="Steel", part=0.3)
    k.lathe([(38, 14), (40, 16), (40, 26), (35, 30), (31, 33)], 96, ang=40, mat="Steel")
    for i in range(12):
        p = polar(36, 30 * i + 15, 27)
        k.tube(2.8, 5, p, 6, mat="Brass", c=0.6)
    for z in (52, 112, 186, 264):
        k.lathe([(31, -5), (34, -4), (34.6, -3), (34.6, 3), (34, 4), (31, 5)], 96, (0, 0, z), mat="Brass", ang=35)
        k.box((7, 9, 13), M=RZ(20) @ T(35.5, 0, z), c=1.4, mat="Brass")
        k.tube(1.8, 13, M=RZ(20) @ T(36, 7, z) @ RX(90), seg=6, c=0.4, mat="Steel")
    k.lathe([(31, 140), (38, 144), (39, 146), (39, 162), (38, 164), (31, 168)], 96, ang=40, mat="Steel")
    for a in (0, 120, 240):
        gauge(h, RZ(a) @ T(38, 0, 154) @ RY(90) @ SC(1, 1, 0.6), 12, needle=a / 2 + 20)
    k.lathe([(30, 282), (36, 289), (42, 298), (43, 305)], 96, ang=50, mat="Steel")
    rng = np.random.default_rng(3)

    def ice(inner):
        def foot(a, z):
            P = np.stack([np.cos(a) * 40, np.sin(a) * 40, z], -1)
            return np.interp(z, [0, 8, 26, 48, 74, 92], [44, 43, 38, 35, 33, 29]) + 2.6 * pn(P, 22, 4) + 1.4 * np.sin(4 * a + z * 0.05)
        inner.drum(foot, 0, 92, 90, 40)
        for i in range(26):
            a = math.radians(360 / 26 * i + rng.uniform(-4, 4))
            r = rng.uniform(36, 41)
            L = 20 + 78 * rng.random() ** 1.6
            n = 14
            v = np.linspace(0, 1, n)
            inner.tube(np.stack([np.cos(a) * (r - 3 * v), np.sin(a) * (r - 3 * v), 304 - L * v], -1), list(np.maximum(0.6, 5.2 * (1 - v) ** 0.8)), 12, rough=0.08)
        for i in range(9):
            a = math.radians(40 * i)
            inner.globe(lambda D, i=i: dict(h=12 + 2 * pn(D * 9, 6, i)), 24, 16, M=T(math.cos(a) * 34, math.sin(a) * 34, 302))
    ice_mass(h, ice, 1.35, 5, 2, PIL)


def pillar_ice(h):
    """The pipe inside is as thin as a wrist now. The ice does the carrying."""
    pillar_ends(h, 42)
    pipe(h, [(0, 0, 14), (0, 0, 304)], 13, "Steel", seg=36)
    for z in (90, 190):
        flange(h, (0, 0, z), (0, 0, 1), 15, "Brass", 10)
    rng = np.random.default_rng(4)

    def ice(inner):
        for i in range(15):
            a0 = 24 * i
            v = np.linspace(0, 1, 70)
            z = 306 - 304 * v
            wave = 0.5 + 0.5 * np.cos(v * TAU)
            r = 17 + 18 * wave ** 1.5 + 2 * pn(np.stack([v * 60, v * 0 + i, v * 0], -1), 14, i)
            a = np.radians(a0 + 26 * v + 8 * pn(np.stack([v * 60, v * 0 + i, v * 0], -1), 18, i + 30))
            q = rng.uniform(5.5, 8)
            inner.tube(np.stack([np.cos(a) * r, np.sin(a) * r, z], -1), list(q * (0.75 + 0.5 * wave)), 16, rough=0.09, scale=10)
        for i in range(10):
            a = math.radians(36 * i + 10)
            inner.globe(lambda D, i=i: dict(h=14 + 2.4 * pn(D * 10, 7, i)), 24, 16, M=T(math.cos(a) * 31, math.sin(a) * 31, 8))
    ice_mass(h, ice, 1.4, 6, 2, PIL)
    for i in range(16):
        a = math.radians(22.5 * i + rng.uniform(-6, 6))
        icicle(h, (math.cos(a) * 40, math.sin(a) * 40, 305), 24 + 60 * rng.random() ** 1.5, 3.6, "Ice", i)
    for i in range(5):
        a = math.radians(72 * i + 20)
        burst(h, rng, (math.cos(a) * 30, math.sin(a) * 30, 12), (math.cos(a) * 0.35, math.sin(a) * 0.35, 1), 4, 46, 7, "Ice", 0.4)


# ---------------------------------------------------------------- Floors

def ice_over(P, seed, still, level=-0.4):
    """Sheets of ice in the low places: (where, height)."""
    f = fbm(P, 78, seed, 4)
    edge = f - 0.10
    H = level + 1.1 * sm(0.0, 0.05, edge) + 0.35 * pn(P, 26, seed + 3) - 0.9 * cracks(P, 46, seed + 4, 1.3, 0.6)
    return (edge > 0) & (still > 0.3), H, edge


def floor_plates(h):
    halls.slab_under(h, "Steel")
    pl = Plates(51).band(-200, 66, (0,)).band(66, 200, (-90, 84))
    steel, ice = h.slot("Steel"), h.slot("Ice")

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = halls.tile_calm(U, V)
        g = pl.read(U, V, r=2.2, pitch=25, inset=8, still=still, floor=True, dent=1.2)
        i, j = np.floor(U / 14), np.floor(V / 14)             # a tread of small lozenges
        u, v = np.abs(U - (i + 0.5) * 14), np.abs(V - (j + 0.5) * 14)
        loz = np.sqrt(np.clip(1 - ((u / 5.0 + v / 2.4)) ** 2, 0, 1)) * ((i + j) % 2 == 0)
        H = -0.9 + g["h"] + 0.8 * loz * sm(13, 16, g["inside"]) * sm(0.34, -0.1, pn(P, 80, 5))
        on, Hi, edge = ice_over(P, 3, still, -0.3)
        on = on & (Hi > H - 0.2)
        gap = g["inside"] < 0
        return dict(h=np.minimum(np.where(on, np.maximum(Hi, H + 0.05), H), 2.2), mat=np.where(on, ice, np.where(gap, h.slot("Ice"), np.where(g["nail"], h.slot("Brass"), steel))), part=np.where(on | gap, 0.0, g["part"]), shade=np.where(on, 0.78 + 0.22 * sm(0.0, 0.12, edge), g["shade"]))
    height = h.field("z", -200, 200, -200, 200, 1.45, fn)
    k = h.k
    k.lathe([(22, 0.4), (32, 0.4), (33, 0.0), (33, 1.0), (31, 1.8), (24, 1.8), (22, 1.0), (20, 0.8), (0, 0.8)], 90, (-104, -72, 0), mat="Brass", ang=35)
    for i in range(8):
        p = polar(27.5, 45 * i)
        k.tube(2.2, 1.6, (-104 + p[0], -72 + p[1], 1.5), seg=6, c=0.4, mat="Steel")
    for i in range(6):
        k.box((13, 1.6, 0.8), M=T(-104, -72, 1.1) @ RZ(60 * i) @ T(11, 0, 0), c=0.3, mat="Brass")
    halls.loose(h, height, 5, 26, (2.5, 8), ("Ice",))
    h.grow = lambda P: 0.55 * sm(-0.1, 0.45, pn(P, 72, 4))


def floor_sheet(h):
    """Sheet ice, broken once and frozen together again."""
    import random
    halls.slab_under(h, "Steel")
    spots = halls.rim_spots(random.Random(7), 13, 72, rim=56.0)

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = halls.tile_calm(U, V, 40)
        who, inside, mid = hc.paving(U, V, spots, wander=0.5, seed=8)
        own = np.random.default_rng(8).random((len(spots), 4))[who]
        rim = np.abs(mid).max(-1) > 140
        tilt = ((U - mid[..., 0]) * (own[..., 0] - 0.5) + (V - mid[..., 1]) * (own[..., 1] - 0.5)) * 0.045 * ~rim
        press = 1.5 * np.exp(-((inside - 2.6) / 1.6) ** 2) * (0.4 + 0.6 * own[..., 2]) * sm(-0.2, 0.3, pn(P, 50, 4))
        fine = cracks(P, 40, 9, 1.0, 0.7)
        a, _, _, _ = cells(P, 9, 11)
        H = -0.8 + (own[..., 3] - 0.5) * 1.3 * ~rim + tilt + press - 2.0 * sm(1.6, 0.0, inside) - 0.8 * fine * still + 0.35 * np.clip(a / 9, 0, 1) + 0.6 * pn(P, 60, 12) * still
        snow = pn(P, 60, 13) + 0.3 * pn(P, 15, 14)
        drift_ = 0.9 * sm(0.2, 0.6, snow) * still
        return dict(h=np.minimum(H + drift_, 2.3), part=np.where(rim, 0.0, 0.05 + 0.9 * own[..., 1]), shade=(0.74 + 0.26 * sm(0, 8, inside)) * (1 - 0.16 * fine), cover=0.8 * sm(0.2, 0.6, snow))
    height = h.field("z", -200, 200, -200, 200, 1.5, fn, "Ice")
    rng = np.random.default_rng(9)
    for x, y in ((-60, 40), (88, -70), (30, 118)):
        burst(h, rng, (x, y, -2), (0.3, 0.2, 1), 5, 6.4, 3.4, "Ice", 1.1)
    halls.loose(h, height, 6, 34, (2.5, 9), ("Ice",))


def floor_gangway(h):
    """The gangway: a grating between brass rails, a frosted pipe sunk to each side."""
    k = h.k
    k.box((400, 400, 4), (0, 0, -18), c=0, sh=0.3, part=0.0, mat="Steel")

    def bed(U, V):
        P = np.stack([U, V], -1)
        still = sm(0, 34, 200 - np.abs(U))
        return dict(h=-11 + (2.4 * fbm(P, 50, 3) + 0.6 * np.clip(cells(P, 9, 4)[0] / 9, 0, 1)) * still, shade=0.7)
    h.field("z", -200, 200, -168, 168, 2.8, bed, "Ice", skirt=-16)
    pl = {s: Plates(61 + s).band(-200, 200, ()) for s in (-1, 1)}
    for s in (-1, 1):
        q = Plates(63 + s)
        q.rows = [dict(a=a, b=b, c=166.0, d=200.0) for a, b in ((-200, -70), (-70, 60), (60, 200))]

        def edge(U, V, q=q):
            P = np.stack([U, V], -1)
            still = sm(0, 26, 200 - np.abs(U))
            g = q.read(U, np.abs(V), r=2.2, pitch=22, inset=7, still=still, floor=True)
            on, Hi, e = ice_over(P, 7, still, -0.5)
            H = -0.9 + g["h"]
            on = on & (Hi > H)
            return dict(h=np.minimum(np.where(on, Hi, H), 2.2), part=np.where(on, 0, g["part"]), shade=np.where(on, 0.9, g["shade"]), mat=np.where(on, h.slot("Ice"), np.where(g["nail"], h.slot("Brass"), h.slot("Steel"))))
        h.field("z", -200, 200, s * 183 - 17, s * 183 + 17, 1.6, edge, "Steel", skirt=-12)
        k.sweep([(x, s * 100, -3) for x in np.linspace(-200, 200, 70)], 1.0, section=[(-2.6, -8), (2.6, -8), (3.2, 2.0), (2.4, 3.2), (-2.4, 3.2), (-3.2, 2.0)], up=(0, 0, 1), mat="Brass", part=0.0, ang=30)
        pipe(h, [(-200, s * 134, -7.4), (200, s * 134, -7.4)], 8.6, "Steel", seed=s + 4)
        for x in (-188, -64, 64, 188):
            flange(h, (x, s * 134, -7.6), (1, 0, 0), 6.6, "Brass", 6)
    for y in (-62, 0, 62):
        k.box((400, 5, 9), (0, y, -8), c=0.8, mat="Steel", part=0.0)
    rng = np.random.default_rng(4)
    for i in range(34):
        x = -194 + 11.76 * i
        dz = rng.uniform(-0.25, 0.25)
        k.sweep([(x, y, -2.4 + dz + 0.10 * math.sin(y * 0.3 + i)) for y in np.linspace(-97, 97, 40)], 1.0, section=[(-1.2, -3.2), (1.2, -3.2), (1.4, 2.2), (0.9, 2.8), (-0.9, 2.8), (-1.4, 2.2)], up=(0, 0, 1), mat="Steel", sh=rng.uniform(0.82, 1.0), ang=35)
    for y in np.linspace(-84, 84, 7):
        k.sweep([(x, y, -0.8) for x in np.linspace(-199, 199, 90)], 1.0, section=[(-0.9, -0.9), (0.9, -0.9), (0.9, 0.9), (-0.9, 0.9)], twist=2800, mat="Steel", part=0.0)

    def ice(inner):
        for x, y, s in ((-96, 34, 58), (-70, 22, 40), (104, -46, 56), (128, -34, 40)):
            inner.globe(lambda D, x=x: dict(h=1 + 0.2 * pn(D * 3, 1.0, x)), 48, 24, M=T(x, y, -2.8) @ SC(s * 0.6, s * 0.42, 4.2))
        for x, sgn in ((-10, 1), (150, -1), (-160, -1), (24, 1)):
            inner.globe(lambda D, x=x: dict(h=1 + 0.2 * pn(D * 3, 1.0, x)), 48, 24, M=T(x, sgn * 134, -3.6) @ SC(24, 13, 5.2))
    ice_mass(h, ice, 1.1, 5, 2, clip_box((-199, -199, -20), (199, 199, 2.4)), 0.35)
    h.grow = lambda P: 0.45 * sm(0.0, 0.45, pn(P, 66, 4))


# ---------------------------------------------------------------- Landmark

def landmark(h):
    """The Wave That Stayed: a paddle wheel eight metres high, and round it the breaker that was meant to drive it, frozen as it fell."""
    k = h.k
    rng = np.random.default_rng(121)
    for i in range(20):
        halls.polar_block(h, 190, 318, 18 * i, 18 * i + 18, 0, 34 - rng.uniform(0, 4), 5, i, r=4, rough=1.4, bites=1.3, corners=1.2, mat="Slate")
    h.drum(lambda a, z: 196 + 0 * a, 0, 20, 160, 6, mat="Slate", rings=60, top=lambda P: 3 * fbm(P, 50, 3) - 4 * cracks(P, 70, 4, 3.0, 0.8))
    mid = 432.0
    hub = T(0, 0, mid) @ RX(90)
    for s in (-1, 1):                                         # two rims, spokes, rivets
        m = hub @ T(0, 0, s * 72)
        k.lathe([(286, -10), (312, -10), (315, -7), (315, 7), (312, 10), (286, 10), (283, 7), (283, -7)], 220, M=m, closed=True, mat="Steel", ang=30)
        k.lathe([(292, s * 11 - 1.6), (306, s * 11 - 1.6), (306, s * 11 + 1.6), (292, s * 11 + 1.6)], 220, M=m, closed=True, mat="Brass", ang=30)
        k.lathe([(150, -6), (166, -6), (168, -4), (168, 4), (166, 6), (150, 6), (148, 4), (148, -4)], 150, M=m, closed=True, mat="Steel", ang=30)
        for i in range(12):
            a = 30 * i + 7
            k.sweep([polar(34, a), polar(150, a + 1.4), polar(288, a)], 1.0, section=[(-5, -9), (5, -9), (6, -6), (3, -4), (3, 4), (6, 6), (5, 9), (-5, 9), (-6, 6), (-3, 4), (-3, -4), (-6, -6)], up=(0, 0, 1), M=m, mat="Steel", ang=30)
            for r in (52, 136, 178, 270):
                p = polar(r, a)
                k.rivet((p[0], p[1], 5.4 * s), (0, 0, s), 4.4, M=m, mat="Brass", seg=14) if False else k.lathe([(4.4, 0), (3.6, 2.4), (0, 3.6)], 14, M=m @ T(p[0], p[1], s * 5) @ (RX(0) if s > 0 else RX(180)), mat="Brass")
        k.lathe([(0, -16), (40, -16), (44, -12), (44, 12), (40, 16), (22, 18), (20, 30), (0, 31)] if s > 0 else [(0, -31), (20, -30), (22, -18), (40, -16), (44, -12), (44, 12), (40, 16), (0, 16)], 90, M=m, mat="Brass", ang=38)
    k.lathe([(15, -190), (15, 190)], 48, M=hub, mat="Steel")
    for i in range(24):                                       # paddles: planks, some broken
        a = 15 * i + 7
        m = hub @ RZ(a) @ T(286, 0, 0)
        for q in range(2):
            if rng.random() < 0.12:
                continue
            L = 74 if rng.random() > 0.2 else rng.uniform(20, 60)
            h.stone((-34 + 34 * q + 1, -3.6, -74), (34 * q - 1, 3.6, -74 + 74 + L), 3.4, r=1.8, rough=0.8, bites=1.6, corners=2.0, split=0.6, crack=0, skip=(), mat="Wood", M=m @ T(4, 0, 0), seed=i * 2 + q)
    for s in (-1, 1):                                         # trestles that hold the axle
        for t in (-1, 1):
            k.sweep([(t * 150, s * 170, 34), (t * 78, s * 170, 230), (t * 14, s * 170, mid - 6)], 1.0, section=[(-9, -13), (9, -13), (11, -10), (5, -7), (5, 7), (11, 10), (9, 13), (-9, 13), (-11, 10), (-5, 7), (-5, -7), (-11, -10)], up=(0, 1, 0), mat="Steel", ang=30)
        k.sweep([(-96, s * 170, 186), (96, s * 170, 186)], 1.0, section=[(-6, -9), (6, -9), (6, 9), (-6, 9)], up=(0, 1, 0), mat="Steel", ang=30)
        k.lathe([(0, -20), (30, -20), (34, -16), (34, 16), (30, 20), (0, 21)], 72, M=T(0, s * 170, mid) @ RX(90), mat="Brass", ang=38)
        gauge(h, T(0, s * 192, mid) @ RX(-90 * s), 24, needle=130)

    def wave(inner):
        for i in range(46):                                   # sheets of water thrown over the wheel
            y = -148 + 296 * i / 45
            t = np.linspace(0, 1, 100)
            e = 1 - 0.22 * (y / 148) ** 2
            a = np.radians(np.interp(t, [0, 1], [196 + 8 * math.sin(i * 0.7), 372 - 36 * abs(y / 148) ** 2 + 16 * math.sin(i * 1.3)]))
            r = np.interp(t, [0, 0.25, 0.6, 0.86, 1], [344, 326, 330, 322, 300]) * 0.97 + 7 * pn(np.stack([t * 90, t * 0 + i * 5, t * 0], -1), 24, 3)
            x = -np.cos(a - math.pi) * r * 0.98
            z = mid - np.sin(a - math.pi) * r * -1.0
            z = mid + np.sin(a - math.pi) * r * 1.0
            x = np.clip(x, -324, 324)
            q = 10.5
            inner.tube(np.stack([x, y * e + 7 * pn(np.stack([t * 90, t * 0 + i, t * 0], -1), 30, i), np.minimum(z, 806)], -1), [q * 1.5, q * 1.3, q * 1.1, q, q * 0.75, 1.5], 12, rough=0.12, scale=20)
        for i in range(60):                                   # the foot of it, piled up
            a = rng.uniform(100, 260)
            p = polar(rng.uniform(170, 306), a)
            inner.globe(lambda D, i=i: dict(h=rng.uniform(26, 58) * (1 + 0.2 * pn(D * 30, 18, i))), 24, 16, M=T(p[0], p[1], rng.uniform(20, 90)) @ SC(1, 1, 0.8))
        for i in range(30):                                   # and what came down on the other side
            y = rng.uniform(-120, 120)
            x = rng.uniform(210, 316)
            L = rng.uniform(80, 300)
            z0 = mid + math.sqrt(max(0, 330 ** 2 - x ** 2)) * 0.9
            v = np.linspace(0, 1, 26)
            inner.tube(np.stack([x + 4 * np.sin(v * 9 + i), y + 5 * np.sin(v * 7 + i * 2), z0 - L * v], -1), list(np.maximum(1.0, 11 * (1 - v) ** 0.8)), 12, rough=0.1, scale=14)
        for i in range(24):
            p = polar(rng.uniform(210, 300), rng.uniform(-80, 80))
            inner.globe(lambda D, i=i: dict(h=rng.uniform(20, 40) * (1 + 0.2 * pn(D * 30, 18, i))), 24, 16, M=T(p[0], p[1], 34) @ SC(1, 1, 0.6))
    ice_mass(h, wave, 3.2, 12, 1, clip_box((-328, -328, 0), (328, 328, 818)), 1.8, 18)
    for i in range(26):                                       # crest and foot in splinters
        if i < 14:
            a = math.radians(rng.uniform(60, 128))
            at, d = (math.cos(a) * 316, rng.uniform(-130, 130), min(790, mid + math.sin(a) * 316)), (math.cos(a) + 0.5, rng.uniform(-0.3, 0.3), math.sin(a) * 0.4)
        else:
            p = polar(rng.uniform(220, 290), rng.uniform(0, 360))
            at, d = (p[0], p[1], 32), (p[0] / 600, p[1] / 600, 1)
        burst(h, rng, at, d, 4, rng.uniform(40, 86), rng.uniform(9, 15), "Ice", 0.6)
    h.grow = lambda P: 0.6 * (1 - sm(20, 160, P[:, 2] + 50 * pn(P, 80, 3))) + 0.4 * sm(0.05, 0.45, pn(P, 70, 6))


PIECES = {
    "SM_Frost_Wall_HD": (wall_main, 6600, 1024),
    "SM_Frost_Wall_HD2": (wall_pump, 7000, 1024),
    "SM_Frost_Wall_HD3": (wall_split, 6600, 1024),
    "SM_Frost_WallAlt_HD": (alt_fall, 7000, 1024),
    "SM_Frost_WallAlt_HD2": (alt_curtain, 7000, 1024),
    "SM_Frost_WallAlt_HD3": (alt_sentinel, 7400, 1024),
    "SM_Frost_WallLow_HD": (low_pipes, 3400, 1024),
    "SM_Frost_WallLow_HD2": (low_tanks, 3800, 1024),
    "SM_Frost_WallLow_HD3": (low_ice, 3400, 1024),
    "SM_Frost_Pillar_HD": (pillar_riser, 4600, 1024),
    "SM_Frost_Pillar_HD2": (pillar_ice, 4600, 1024),
    "SM_Frost_Floor_HD": (floor_plates, 3400, 1024),
    "SM_Frost_FloorAlt_HD": (floor_sheet, 3400, 1024),
    "SM_Frost_FloorPath_HD": (floor_gangway, 4600, 1024),
    "SM_Frost_Landmark_HD": (landmark, 18000, 1024),
}
NEW = {"SM_Frost_Landmark": ((660, 660, 820), "Steel", "Off")}
