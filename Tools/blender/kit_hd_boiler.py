"""The Boiler Deeps in detail: riveted iron as thick as a hand, pipes that change their minds, and fire behind it all.

Every wall has a foot to z = 26, a head from z = 300 and a joint between plates at both ends.
"""
import math

import numpy as np

import kit_hd_core as hc
import kit_hd_halls as halls
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar
from kit_hd_core import TAU, cracks, d_box, d_disc, facets, fbm, mix, pn, ridge, sm, terraces
from kit_hd_parts import capital, Plates, beam, bracket, chain, coping, clip_box, flange, gauge, gear, pipe, rot_holes, still_of, wheel


def grow(low=90.0):
    return lambda P: 0.85 * (1 - sm(0, low, P[:, 2] + 24 * pn(P, 40, 3))) + 0.45 * sm(0.08, 0.5, pn(P, 62, 6))


def shell(h, seed, rows, change=None, base=5.0, mat=None, press=None, holes=0.0, top=300.0):
    """The plates of a wall. rows: (z0, z1, joints)."""
    h.sill = "Rust"
    h.k.box((13, 400, 296), (-13.5, 0, 148), c=0, sh=0.35, part=0.0, mat="Rust")
    pl = Plates(seed)
    for z0, z1, joints in rows:
        pl.band(z0, z1, joints, press=press)

    def fn(U, W):
        got = pl.read(U, W, still=still_of(U))
        P = np.stack([U, W], -1)
        own = 0 if mat is None else h.slot(mat)
        out = dict(h=base + got["h"], shade=got["shade"], part=got["part"], mat=np.where(got["nail"], h.slot("Steel"), own))
        if holes:
            hole = rot_holes(P, seed + 20, holes) * still_of(U, 40)
            out["h"] = mix(out["h"], -6.0, hole)
            out["shade"] = out["shade"] * (1 - 0.5 * hole)
        if change:
            change(U, W, out, P)
        return out
    height = h.field("x", -200, 200, 20, top, 1.45, fn, mat, skirt=-8.0)
    beam(h, 0, 26, -20, 18.5, "Rust", seed + 1, bolts=40)
    beam(h, 300, 314, -20, 20, "Rust", seed + 2, bolts=40)
    coping(h, seed + 9, "Rust", "Steel")
    h.grow = grow()
    return height


def ribs(h, ys, seed, z0=26, z1=300, w=11, x=14.5, mat=None):
    for i, y in enumerate(ys):
        h.stone((-6, y - w / 2, z0), (x - 5, y + w / 2, z1), 2.4, r=1.4, rough=0.5, bites=0.5, corners=0.3, split=0.3, crack=0, mat=mat, seed=seed + i)
        h.stone((x - 6, y - w * 0.95, z0), (x - 1.5, y + w * 0.95, z1), 2.4, r=1.2, rough=0.5, bites=0.6, corners=0.3, split=0.3, crack=0, mat=mat, seed=seed + i + 40)
        for z in np.arange(z0 + 12, z1 - 4, 21):
            for s in (-1, 1):
                h.k.rivet((x - 1.7, y + s * w * 0.62, z), (1, 0, 0), 2.0, mat="Steel", seg=14)


def fire_door(h, y, z, w, tall, seed, shut=0.0):
    """A furnace mouth: a deep glowing bed behind bars, a cast frame, and its door thrown open."""
    k = h.k

    def coals(U, W):
        P = np.stack([U, W], -1)
        a, b, who, _ = hc.cells(P, 11, seed)
        lump = 1 - a / 11
        glow = pn(P, 26, seed + 1) + 0.9 * (who[..., 0] - 0.4) + 0.5 * (z - W) / tall
        return dict(h=-9 + 7 * np.clip(lump, 0, 1) ** 0.6, mat=np.where(glow > 0.02, h.slot("Amber"), h.slot("Cinder")), shade=0.55 + 0.45 * lump, part=who[..., 1])
    h.field("x", y - w / 2, y + w / 2, z - tall / 2, z + tall / 2, 1.5, coals, "Cinder")
    n = 60
    ring = []
    for i in range(n):
        a = TAU * i / n
        c, s = math.cos(a), math.sin(a)
        q = (abs(c) ** 4.5 + abs(s) ** 4.5) ** (-1 / 4.5)
        ring.append((0, c * q, s * q))
    path = [(6.5, y + p[1] * (w / 2 + 3), z + p[2] * (tall / 2 + 3)) for p in ring + ring[:1]]
    k.sweep(path, 1.0, section=[(-7, -5), (6, -5), (8, -3), (8, 3), (6, 5), (-7, 5)], up=(1, 0, 0), mat="Steel", ang=35)
    for i in range(14):
        p = ring[int(i * n / 14)]
        k.rivet((14.4, y + p[1] * (w / 2 + 3), z + p[2] * (tall / 2 + 3)), (1, 0, 0), 2.1, mat="Rust", seg=12)
    for i in range(5):
        yy = y - w / 2 + w * (i + 0.5) / 5
        k.sweep(curve([(5, yy, z - tall / 2 - 2), (9.5, yy + h.rng.uniform(-1.2, 1.2), z), (5, yy, z + tall / 2 + 2)], 14), 1.9, 10, mat="Steel", sh=0.8)


# ---------------------------------------------------------------- Walls

ROWS = ((20, 104, (-70, 66)), (104, 206, (-128, 6, 122)), (206, 300, (-60, 76)))


def wall_furnaces(h):
    """Three furnace mouths in a row under a main that carries the steam away."""
    mouths = ((-118, 96, 74, 60), (4, 96, 74, 60), (126, 96, 74, 60))

    def change(U, W, out, P):
        for y, z, w, t in mouths:
            d = d_box(U, W, w / 2, t / 2, 10, y, z)
            out["h"] = np.where(d < 0, -14.0, out["h"])
            soot = sm(70, 0, d_box(U, W, w * 0.36, 30, 12, y, z + t * 0.9))
            out["shade"] = out["shade"] * (1 - 0.55 * soot)
        keep = np.ones(U.shape, bool)
        for y, z, w, t in mouths:
            keep &= d_box(U, W, w / 2 - 1, t / 2 - 1, 10, y, z) > 0
        out["keep"] = keep
    shell(h, 11, ((20, 150, (-57, 65)), (150, 226, (-128, 6, 122)), (226, 300, (-60, 76))), change)
    for i, (y, z, w, t) in enumerate(mouths):
        fire_door(h, y, z, w, t, 5 + i)
        h.k.box((3, 30, 9), (10, y, 151), c=1, mat="Brass")
        for q in range(4):
            h.k.box((1, 3, 5), (11.8, y - 9 + 6 * q, 151), c=0.3, mat="Cinder", sh=0.4)
    line = pipe(h, [(8, -200, 252), (8, 200, 252)], 10.5, "Rust", seed=3)
    for y in (-188, -62, 66, 188):
        flange(h, (8, y, 252), (0, 1, 0), 9.4, "Steel", 10)
    for y in (-118, 4, 126):                                  # an uptake from every fire
        pipe(h, [(9, y, 140), (9, y, 246)], 7.4, "Rust", seed=y)
        flange(h, (9, y, 172), (0, 0, 1), 7.0, "Steel", 8)
        bracket(h, (8, y + 30, 252), 10.8)
    ribs(h, (-57, 65), 60, x=15)


def wall_drum(h):
    """A boiler lies in the wall, too big for it: its belly bulges out between four iron straps."""
    straps = (-150, -50, 50, 150)

    def change(U, W, out, P):
        s = still_of(U, 44)
        v = (W - 158) / 96
        belly = np.sqrt(np.clip(1 - v * v, 0, 1))
        end = sm(0, 14, 186 - np.abs(U))
        H = -4 + 20.5 * belly * end
        P3 = P * 1.0
        lap = Plates(77).band(62, 158, (-100, 0, 100), half=186).band(158, 254, (-140, -50, 50, 140), half=186).read(U, W, still=s, dent=0.5, lap=0.5)
        H = H + lap["h"] * 0.9
        on = (belly > 0.05) & (np.abs(U) < 186)
        band = np.zeros(U.shape)
        for y in straps:
            band = np.maximum(band, sm(8.5, 7.5, np.abs(U - y)))
        H = H + 2.4 * band
        nails = np.zeros(U.shape, bool)
        for y in straps:
            for off in (-5, 5):
                d = np.hypot(U - y - off, (W % 13) - 6.5)
                H = H + 1.5 * np.sqrt(np.clip(1 - (d / 2.0) ** 2, 0, 1)) * on
                nails |= d < 2.0
        out["h"] = np.where(on, np.minimum(H, 19.6), out["h"])
        out["shade"] = np.where(on, lap["shade"] * (0.62 + 0.38 * sm(-1, 0.6, v)), out["shade"])
        out["part"] = np.where(on, np.where(band > 0.5, 0.4, lap["part"]), out["part"])
        out["mat"] = np.where(on, np.where(band > 0.5, h.slot("Steel"), np.where(lap["nail"], h.slot("Steel"), 0)), out["mat"])
    shell(h, 12, ((20, 62, (-100, 0, 100)), (62, 254, (-100, 0, 100)), (254, 300, (-60, 76))), change)
    k = h.k
    for y, z in ((-100, 158), (100, 158)):                    # sight glasses, fire behind them
        m = T(13.6, y, z) @ RY(90)
        k.lathe([(17, -3), (22, -2.6), (23, -1), (23, 1.6), (21.5, 3.6), (18, 4.4), (16, 3.4), (15.4, 0)], 60, M=m, mat="Brass", ang=40)
        k.lathe([(16, 0.4), (10, 1.8), (0, 2.6)], 48, M=m, mat="Amber", sh=0.85, ang=60)
        for i in range(10):
            p = polar(20, 36 * i)
            k.tube(1.6, 2.2, M=m @ T(p[0], p[1], 3), seg=6, c=0.4, mat="Steel")
        for a in (30, 150, 270):
            k.sweep([polar(17 * q, a, 5.6) for q in np.linspace(-1, 1, 9)] if a == 30 else [polar(17 * q, a, 5.6) for q in np.linspace(0, 1, 6)], 1.0, 8, M=m, mat="Steel")
    gauge(h, T(17.2, 0, 196) @ RY(90) @ SC(1, 1, 0.35), 15, needle=70)
    wheel(h, T(17.0, 0, 128) @ RY(90) @ SC(1, 1, 0.5), 21, 2.5)
    for y in (-176, 176):
        pipe(h, [(11, y, 26), (11, y, 300)], 6.0, "Brass", seed=y)
        for z in (60, 158, 262):
            flange(h, (11, y, z), (0, 0, 1), 5.6, "Steel", 6)


def wall_burst(h):
    """The pressure won here: iron peeled outward like petals, and behind it the fire still burns."""
    cy, cz, R = 14, 158, 78

    def ragged(U, W):
        a = np.arctan2(W - cz, U - cy)
        edge = R * (1 + 0.16 * np.cos(7 * a + 0.6) + 0.05 * np.cos(17 * a)) + 7 * pn(np.stack([U, W], -1), 14, 9)
        return np.hypot((U - cy) / 1.12, W - cz) - edge

    def change(U, W, out, P):
        d = ragged(U, W)
        bulge = 11 * np.exp(-np.clip(d, 0, 200) / 26)
        out["h"] = np.minimum(out["h"] + bulge * still_of(U, 40), 18.5)
        out["shade"] = out["shade"] * (1 - 0.45 * sm(46, 4, d))
        out["keep"] = d > 0
    shell(h, 13, ROWS, change, holes=0.02)

    def heart(U, W):
        P = np.stack([U, W], -1)
        a, b, who, _ = hc.cells(P, 17, 3)
        glow = 0.6 - np.hypot(U - cy, (W - cz + 22) * 1.2) / 90 + 0.5 * pn(P, 28, 4) + 0.5 * (who[..., 0] - 0.5)
        return dict(h=-16 + 9 * np.clip(1 - a / 17, 0, 1) ** 0.6, mat=np.where(glow > 0.12, h.slot("Amber"), h.slot("Cinder")), part=who[..., 1], shade=0.5 + 0.5 * np.clip(1 - a / 17, 0, 1))
    h.field("x", cy - 112, cy + 112, cz - 104, cz + 104, 1.9, heart, "Cinder")
    rng = np.random.default_rng(5)
    for i in range(11):                                       # petals of plate, curled back
        a = 360 / 11 * i + rng.uniform(-7, 7)
        L, w = rng.uniform(26, 44), rng.uniform(17, 25)
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        root = np.array([4, cy + c * R * 1.10, cz + s * R * 0.98])
        out = np.array([0, c, s])
        path = [root + out * 5, root - out * L * 0.15 + (6, 0, 0), root + out * L * 0.10 + (13, 0, 0), root + out * L * 0.62 + (14.5, 0, 0)]
        h.blade([tuple(p) for p in path], [w, w * 0.92, w * 0.7, w * 0.16], "Rust", 6, 22, 0.07, 1.1, side=(0, -s, c), thick=1.8, seed=i, spine=0, shade=0.9)
    for y, z, L in ((cy - 46, 236, 74), (cy + 40, 240, 112)):
        chain(h, [(11, y, z), (13, y + 2, z - L * 0.5), (12, y + 5, z - L)], 2.3)
    pipe(h, [(8, -200, 278), (8, -88, 278), (8, -84, 262)], 8, "Rust")
    pipe(h, [(8, 200, 278), (8, 96, 278), (9, 88, 270)], 8, "Rust")
    for y in (-188, -110, 118, 188):
        flange(h, (8, y, 278), (0, 1, 0), 7.4, "Steel", 8)
    for i in range(26):
        s = rng.uniform(4, 13)
        h.k.rock((s, s * 1.3, s * 0.8), (rng.uniform(4, 13), cy + rng.normal(0, 60), 26 + s * 0.2), 12, mat=("Cinder", "Rust")[i % 2])
    ribs(h, (-160, 168), 60)


def machine(h, seed, change=None):
    height = shell(h, seed, ((20, 160, (-66, 66)), (160, 300, (-66, 66))), change, mat="Steel", base=2.0, press=17)
    return height


def alt_pipes(h):
    """Pipes in three depths, no two of one mind."""
    machine(h, 21)
    runs = [([(3, -200, 262), (3, 200, 262)], 7, "Rust"), ([(3, -200, 70), (3, 200, 70)], 6, "Rust"),
            ([(11, -160, 300), (11, -160, 206), (11, -98, 206), (11, -98, 118), (11, -30, 118), (11, -30, 26)], 7, "Rust"),
            ([(12, 160, 300), (12, 160, 226), (12, 60, 226), (12, 60, 150), (12, 118, 150), (12, 118, 26)], 7, "Rust"),
            ([(9, -120, 300), (9, -120, 236), (9, 14, 236), (9, 14, 176), (9, -58, 176), (9, -58, 26)], 4.6, "Brass"),
            ([(10, 184, 300), (10, 184, 110), (10, 150, 92), (10, 150, 26)], 4.2, "Brass"),
            ([(9, 88, 300), (9, 88, 190), (9, 26, 190), (9, 26, 26)], 3.6, "Brass"), ([(8, -184, 300), (8, -184, 26)], 5.4, "Rust")]
    for i, (pts, r, mat) in enumerate(runs):
        pipe(h, pts, r, mat, seed=i + 1)
    for at, way, r in (((11, -160, 250), (0, 0, 1), 6.6), ((11, -128, 206), (0, 1, 0), 6.6), ((11, -98, 162), (0, 0, 1), 6.6), ((11, -30, 74), (0, 0, 1), 6.6), ((12, 160, 262), (0, 0, 1), 6.6), ((12, 110, 226), (0, 1, 0), 6.6),
                       ((12, 60, 188), (0, 0, 1), 6.6), ((12, 118, 88), (0, 0, 1), 6.6), ((3, -188, 262), (0, 1, 0), 6.4), ((3, 188, 262), (0, 1, 0), 6.4), ((3, -188, 70), (0, 1, 0), 5.6), ((3, 188, 70), (0, 1, 0), 5.6), ((8, -184, 160), (0, 0, 1), 5.2)):
        flange(h, at, way, r, "Rust", 8)
    for at, way, r in (((9, -58, 100), (0, 0, 1), 4.6), ((9, -40, 236), (0, 1, 0), 4.6), ((9, 26, 110), (0, 0, 1), 3.8), ((10, 184, 200), (0, 0, 1), 4.2)):
        flange(h, at, way, r, "Brass", 6)
    wheel(h, T(18.4, -98, 140) @ RY(90) @ SC(1, 1, 0.42), 17, 2.3)
    wheel(h, T(18.4, 118, 118) @ RY(90) @ SC(1, 1, 0.42), 14, 2.0, "Brass")
    gauge(h, T(12, -14, 206) @ RY(90) @ SC(1, 1, 0.6), 13, needle=20)
    gauge(h, T(9, 60, 118) @ RY(90) @ SC(1, 1, 0.6), 11, needle=120)


def alt_gauges(h):
    """The watch keeper's board: gauges, switches, fuses, and a chair-high rail polished by hands."""
    def change(U, W, out, P):
        d = d_box(U, W, 150, 76, 14, 0, 176)
        rim = ridge(np.abs(d) - 1, 6, 4.5)
        out["h"] = np.where(d < 7, np.where(d < -4, 5.0 + 0.4 * fbm(P, 7, 4) + 0.7 * pn(P, 50, 5), 5.5 + rim), out["h"])
        out["mat"] = np.where(d < 7, np.where(d < -4, 0, h.slot("Rust")), out["mat"])
        out["part"] = np.where(d < 7, np.where(d < -4, 0.3, 0.7), out["part"])
        out["shade"] = np.where(d < -4, 0.72 + 0.12 * sm(-4, -30, d), out["shade"])
    machine(h, 22, change)
    k = h.k
    for i, (y, z, r, n) in enumerate(((-104, 196, 30, 80), (-34, 214, 20, 30), (-42, 164, 17, 150), (20, 190, 34, 110), (86, 216, 18, 60), (92, 170, 21, 10), (124, 206, 12, 140), (-132, 146, 13, 100), (-6, 140, 10, 45), (58, 138, 11, 170))):
        gauge(h, T(7.6, y, z) @ RY(90) @ SC(1, 1, 0.42 if r > 20 else 0.6), r, needle=n)
        for q in range(2):                                    # thin feeds from each to the rail below
            pipe(h, [(7, y - 3 + 6 * q, z - r * 0.9), (7, y - 3 + 6 * q, 122 - 4 * (i % 3)), (7, y - 3 + 6 * q + (8 if q else -8), 114 - 4 * (i % 3))], 1.3, "Brass", seg=10)
    for i in range(9):                                        # levers
        y = -128 + 32 * i
        a = (-24, 18, 30, -10, 26, -30, 8, 22, -16)[i]
        k.box((5, 9, 34), (9, y, 88), c=1.2, mat="Brass")
        k.box((2, 2.6, 28), (12, y, 88), c=0.3, mat="Cinder", sh=0.4)
        k.sweep([(10, y, 88), (15, y, 88 + a * 0.4), (17.4, y, 88 + a)], [1.3, 1.2, 1.1], 10, mat="Steel")
        k.ball(6.4, (17.0, y, 88 + a), 18, 12, mat="Rust" if i % 3 else "Amber", sh=0.8)
    pipe(h, [(14, -190, 52), (14, 190, 52)], 3.4, "Brass", seg=20)
    for y in (-180, -90, 0, 90, 180):
        k.sweep([(2, y, 46), (10, y, 46), (14, y, 52)], [2.4, 2.0, 2.4], 12, mat="Steel")
        k.ball(8.6, (14, y, 52), 18, 12, mat="Brass")
    for s in (-1, 1):
        for i in range(6):                                    # fuses, alight
            z = 128 + 18 * i
            k.lathe([(4.2, 0), (4.2, 8), (3, 10.6), (0, 11)], 20, (8, s * 176, z), mat="Amber", sh=0.8)
            k.lathe([(5, -3), (5.4, -2), (5.4, 1), (4.2, 2)], 20, (8, s * 176, z), mat="Brass")
    pipe(h, [(9, -200, 280), (9, 200, 280)], 8, "Rust")
    for y in (-188, -60, 60, 188):
        flange(h, (9, y, 280), (0, 1, 0), 7.4, "Steel", 8)


def alt_engine(h):
    """Half an engine stands out of the wall: a great wheel, two pistons and the rods between."""
    def change(U, W, out, P):
        d = np.hypot(U - 40, W - 158)
        out["h"] = np.where(d < 118, np.where(d < 108, -9 + 0.5 * fbm(P, 9, 3), 8 + ridge(d - 113, 5.4, 4)), out["h"])
        out["shade"] = np.where(d < 108, 0.55, out["shade"])
        out["mat"] = np.where(d < 118, h.slot("Rust"), out["mat"])
        out["part"] = np.where(d < 118, 0.5, out["part"])
    machine(h, 23, change)
    k = h.k
    gear(h, T(5, 40, 158) @ RY(90), 100, 44, 11, "Rust", 6)
    gear(h, T(11, -40, 236) @ RY(90), 34, 15, 9, "Brass", 5)
    gear(h, T(10, 146, 74) @ RY(90), 36, 16, 9, "Brass", 5)
    for i in range(12):
        p = polar(82, 30 * i + 8)
        k.rivet((11.5, 40 + p[0], 158 + p[1]), (1, 0, 0), 3.0, mat="Steel", seg=16)
    for z, q in ((112, 24), (204, -16)):                      # cylinders with their glands and rods
        m = T(8, -188, z) @ RX(-90)
        k.lathe([(0, 0), (17, 0), (19, 2), (19, 9), (15.5, 11), (15.5, 62), (19, 64), (19, 72), (17, 74), (8, 76), (7, 84), (9, 86), (9, 92), (4, 94)], 60, M=m, mat="Rust", ang=40)
        for a in range(0, 360, 40):
            p = polar(16.8, a, 70)
            k.tube(1.6, 8, M=m @ T(*p), seg=6, c=0.4, mat="Steel")
        for r in range(5):
            k.lathe([(15.5, 18 + 9 * r), (17.2, 18.8 + 9 * r), (17.2, 21.2 + 9 * r), (15.5, 22 + 9 * r)], 60, M=m, mat="Rust")
        k.tube(3.2, 60 + q, M=m @ T(0, 0, 90), seg=24, c=0.6, mat="Steel")
        end = (14, -188 + 150 + q, z)
        k.lathe([(0, -4), (7, -4), (7.6, -3), (7.6, 3), (7, 4), (0, 4)], 32, M=T(*end) @ RY(90), mat="Brass", ang=40)
        far = (15, 40 + 52 * math.cos(q), 158 + 52 * math.sin(q))
        k.sweep([end, tuple(lerp(np.array(end), np.array(far), 0.5)), far], 1.0, section=[(-2.2, -5), (2.2, -5), (2.2, 5), (-2.2, 5)], up=(1, 0, 0), mat="Steel", ang=30)
        k.lathe([(0, -4), (8, -4), (8.6, -3), (8.6, 3), (8, 4), (0, 4.4)], 32, M=T(*far) @ RY(90), mat="Brass", ang=40)
    pipe(h, [(8, -200, 280), (8, 200, 280)], 7, "Rust")
    for y in (-188, 188):
        flange(h, (8, y, 280), (0, 1, 0), 6.6, "Steel", 8)


# ---------------------------------------------------------------- Low walls, pillars

def low_base(h, seed):
    h.sill = "Rust"
    h.k.box((26, 398, 24), (0, 0, 12), c=0, sh=0.4, part=0.0)
    for s in (-1, 1):
        pl = Plates(seed + s).band(5, 33, (-120, -40, 40, 120))
        got = {}

        def fn(U, W, pl=pl):
            g = pl.read(U, W, still=still_of(U), r=1.9, pitch=14, inset=5)
            return dict(h=15.6 + g["h"], shade=g["shade"], part=g["part"], mat=np.where(g["nail"], h.slot("Steel"), 0))
        before = len(h.V)
        h.field("x", -200, 200, 5, 33, 1.7, fn, skirt=0)
        if s < 0:                                             # turn the last sheet round to the other side
            for i in range(before, len(h.V)):
                h.V[i] = h.V[i] * np.array([-1, -1, 1])
        h.stone((s * 13 if s > 0 else -19, -200, 0), (19 if s > 0 else -13, 200, 7), 2.4, r=1.4, rough=0.6, rim=("-y", "+y"), skip=("-z",), crack=0, seed=seed + s)
    h.stone((-18.5, -200, 32), (18.5, 200, 38), 2.4, r=1.4, rough=0.6, rim=("-y", "+y"), skip=("-z",), crack=0, seed=seed + 5)
    h.grow = lambda P: 0.8 * (1 - sm(0, 40, P[:, 2] + 14 * pn(P, 30, 3))) + 0.4 * sm(0.1, 0.5, pn(P, 44, 6))


def low_pipe(h):
    low_base(h, 31)
    pipe(h, [(0, -200, 49), (0, 200, 49)], 8.6, "Steel")
    for y in (-190, -95, 0, 95, 190):
        flange(h, (0, y, 49), (0, 1, 0), 7.4, "Rust", 8)
    for y in (-142, -48, 48, 142):
        h.stone((-9, y - 7, 37), (9, y + 7, 46), 1.6, r=1.4, rough=0.6, crack=0, skip=("-z",))
        h.k.sweep([(-11, y, 40)] + [(math.cos(a) * -9.8, y, 49 + math.sin(a) * 9.8) for a in np.linspace(0, math.pi, 18)] + [(11, y, 40)], 1.0, section=[(-0.7, -3), (0.7, -3), (0.7, 3), (-0.7, 3)], up=(0, 1, 0), mat="Rust", ang=35)


def low_coal(h):
    """A bunker with coal heaped over its rim; some of it still glows."""
    low_base(h, 32)
    rng = np.random.default_rng(3)

    def heap(U, V):
        P = np.stack([U, V], -1)
        a, b, who, _ = hc.cells(P, 9, 4)
        lump = np.clip(1 - a / 9, 0, 1) ** 0.55
        H = 37 + (13 + 4 * pn(P, 50, 5) * sm(0, 30, 200 - np.abs(V))) * np.sqrt(np.clip(1 - (U / 17.6) ** 2, 0, 1)) + 5 * lump - 3
        return dict(h=np.minimum(H, 59.6), part=who[..., 0], shade=0.45 + 0.55 * lump, mat=np.where((who[..., 1] > 0.86) & (pn(P, 60, 7) > -0.05), h.slot("Amber"), h.slot("Cinder")))
    h.field("z", -17.4, 17.4, -199, 199, 1.35, heap, "Cinder")
    for s in (-1, 1):
        h.stone((s * 16 - 2.6, -200, 36), (s * 16 + 2.6, 200, 47), 2, r=1.2, rough=0.7, rim=("-y", "+y"), crack=0, seed=9 + s)
        for y in np.arange(-185, 200, 30):
            h.k.rivet((s * 18.6, y, 42), (s, 0, 0), 1.8, mat="Steel", seg=12)


def low_chain(h):
    """Bollards joined by a ship's chain, one of them bent by whatever went over it."""
    low_base(h, 33)
    ys = (-160, -80, 0, 80, 160)
    for i, y in enumerate(ys):
        lean = 13 if i == 3 else 0
        h.k.lathe([(9.5, 0), (10, 1), (10, 4), (7, 6), (6, 12), (7.6, 15), (8.6, 18), (7, 20.4), (0, 21)], 36, M=T(0, y, 38) @ RX(-lean), mat="Rust", ang=50)
        h.k.lathe([(6.8, 10), (7.6, 10.6), (7.6, 13), (6.8, 13.6)], 36, M=T(0, y, 38) @ RX(-lean), mat="Brass")
    chain(h, [(0, -199, 48)] + [(0, -200 + 4 * i, 50 - 7.5 * abs(math.sin(math.pi * (4 * i - 40) / 80)) + (0 if True else 0)) for i in range(1, 100)] + [(0, 199, 48)], 2.0)


def pillar_stack(h):
    k = h.k
    halls.octagon  # the corners of the old foot are cut like this
    h.stone((-45, -45, 0), (45, 45, 14), 2.0, r=3, rough=1.0, bites=1, corners=1.2, skip=("-z",), mat="Steel", bend=lambda X: halls.octagon(X, 45, 16))
    for i, (z0, z1, r) in enumerate(((14, 26, 38), (26, 98, 27.5), (98, 172, 28.5), (172, 244, 27.5), (244, 298, 28.5), (298, 308, 38))):
        def radius(a, z, z0=z0, z1=z1, r=r, i=i):
            P = np.stack([np.cos(a) * r, np.sin(a) * r, z], -1)
            v = np.minimum(z - z0, z1 - z)
            t = (a * 18 / TAU + 0.5) % 1 - 0.5
            nail = np.sqrt(np.clip(1 - (np.hypot(t * r * TAU / 18, v - 6) / 2.2) ** 2, 0, 1)) * (z1 - z0 > 30)
            seam = np.abs((a * r) % (TAU * r) - (i * 47) % 150)
            return r + 1.5 * nail - 1.0 * sm(1.2, 0, v) + 0.6 * fbm(P, 30, i) + 0.45 * terraces(fbm(P, 20, i + 4) * 3, 0.1) + 1.0 * sm(4, 3.2, seam) * (z1 - z0 > 30)
        h.drum(radius, z0, z1, 132, max(4, int((z1 - z0) / 1.6)), part=0.15 * i + 0.05, shade=0.9 + 0.04 * (i % 3))
    for z in (98, 172, 244):
        k.lathe([(27, z - 5), (30.4, z - 4), (31, z - 3), (31, z + 3), (30.4, z + 4), (27, z + 5)], 72, mat="Steel", ang=35)
    for j, a in enumerate((45, 165, 285)):
        p = polar(36.4, a)
        pipe(h, [(p[0], p[1], 20), (p[0], p[1], 300)], 5.0, "Rust" if j else "Brass", seed=j + 2)
        for z in (60 + 14 * j, 150, 262 - 10 * j):
            flange(h, (p[0], p[1], z), (0, 0, 1), 5.0, "Rust" if j else "Brass", 6)
    for a in (105, 225, 345):
        m = RZ(a) @ T(26.5, 0, 208) @ RY(90)
        k.lathe([(10, 0), (13, 1.4), (13.4, 3.4), (12, 5), (9.4, 5)], 44, M=m, mat="Brass", ang=40)
        k.lathe([(10, 2), (6, 4), (0, 4.6)], 32, M=m, mat="Amber", sh=0.85)
    capital(h, "Rust", 6, 0.5, 0.8, studs=12, turn=15)
    h.stone((-45, -45, 306), (45, 45, 318.2), 2.0, r=3, rough=1.0, bites=1, corners=1.0, skip=("-z",), mat="Steel", bend=lambda X: halls.octagon(X, 45, 16))
    h.grow = grow()


def pillar_spring(h):
    """A piston as thick as a tree in a spring as thick as an arm."""
    k = h.k
    capital(h, "Brass", 12, 0.35, 0.7, studs=6)
    for z0, z1, m in ((0, 14, "Steel"), (306, 318.2, "Steel")):
        h.stone((-45, -45, z0), (45, 45, z1), 2.0, r=3, rough=1.0, bites=1, corners=1.2, skip=("-z",), mat=m, bend=lambda X: halls.octagon(X, 45, 16))
    k.lathe([(38, 14), (40, 16), (40, 30), (34, 34), (30, 44), (30, 52), (26, 54), (17, 55), (17, 262), (26, 264), (30, 268), (32, 282), (38, 288), (40, 292), (40, 304), (38, 306)], 84, ang=35)
    n = 420
    t = np.linspace(0, 1, n)
    a = t * TAU * 8.5
    h.tube(np.stack([np.cos(a) * 27, np.sin(a) * 27, 58 + 200 * t], -1), 5.0, 18, "Steel", 0.03, 10)
    for z in (22, 298):
        for i in range(12):
            p = polar(40, 30 * i, z)
            k.tube(2.6, 3.4, M=aim((p[0], p[1], 0), p), seg=6, c=0.5, mat="Steel")
    for a in (20, 200):
        gauge(h, RZ(a) @ T(31, 0, 278) @ RY(90) @ SC(1, 1, 0.7), 10, needle=a)
    for j in range(3):
        p = polar(38.5, 120 * j + 60)
        pipe(h, [(p[0], p[1], 28), (p[0], p[1], 296)], 3.6, "Brass", seed=j)
        for z in (56, 160, 262):
            flange(h, (p[0], p[1], z), (0, 0, 1), 3.6, "Brass", 6)
    h.grow = grow()


# ---------------------------------------------------------------- Floors

def tread(U, V, step=11.0):
    """Raised strokes, each turned against the next."""
    i, j = np.floor(U / step), np.floor(V / step)
    u, v = U - (i + 0.5) * step, V - (j + 0.5) * step
    s = np.where((i + j) % 2 == 0, 1, -1)
    a, b = (u + s * v) * 0.7071, (v - s * u) * 0.7071
    return np.sqrt(np.clip(1 - (a / (step * 0.36)) ** 2 - (b / (step * 0.13)) ** 2, 0, 1))


def floor_plates(h):
    halls.slab_under(h, "Rust")
    pl = Plates(41).band(-200, 0, (-66, 78)).band(0, 200, (-66, 30))

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = halls.tile_calm(U, V)
        g = pl.read(U, V, r=2.3, pitch=26, inset=8, still=still, floor=True, dent=1.2)
        worn = sm(0.32, -0.12, pn(P, 90, 5))
        H = -0.9 + g["h"] + 0.95 * tread(U, V) * worn * sm(13, 16, g["inside"])
        hole = rot_holes(P, 47, -0.03) * still * sm(0, 24, np.hypot(U + 66, V))
        bed = -5 + 1.3 * fbm(P, 20, 9)
        H = np.maximum(mix(H, bed - 1, hole), bed)
        ash = (H <= bed + 0.05) | (g["inside"] < 0)
        return dict(h=np.minimum(H, 2.4), shade=g["shade"] * (1 - 0.3 * hole), part=np.where(ash, 0, g["part"]), mat=np.where(ash, h.slot("Cinder"), np.where(g["nail"], h.slot("Steel"), 0)))
    height = h.field("z", -200, 200, -200, 200, 1.45, fn)
    k = h.k
    k.lathe([(22, -1), (31, -1), (32, 0.4), (31, 1.5), (25, 1.7), (23, 1.0), (22, -4)], 80, (-66, 0, 0), mat="Steel", ang=35)
    k.lathe([(24, -4), (0, -4)], 40, (-66, 0, 0), mat="Cinder", sh=0.4)
    for i in range(6):
        k.box((3.4, 46 - abs(i - 2.5) * 6, 2.4), (-83.5 + 7 * i, 0, -0.6), c=0.7, mat="Steel")
    for i in range(10):
        p = polar(28, 36 * i + 9)
        k.tube(2.2, 1.5, (-66 + p[0], p[1], 1.0), seg=6, c=0.4, mat="Steel")
    halls.loose(h, height, 41, 26, (2.5, 7), ("Cinder", "Rust"))
    h.grow = lambda P: 0.5 * sm(0.0, 0.5, pn(P, 80, 4)) + 0.3 * (P[:, 2] < -2)


def floor_grating(h):
    k = h.k
    k.box((400, 400, 3), (0, 0, -18.5), c=0, mat="Rust", sh=0.2, part=0.0)

    def coals(U, V):
        P = np.stack([U, V], -1)
        a, b, who, _ = hc.cells(P, 13, 5)
        lump = np.clip(1 - a / 13, 0, 1) ** 0.6
        hot = pn(P, 70, 3) + 0.5 * (who[..., 0] - 0.5)
        return dict(h=-15 + 4.4 * lump + 1.6 * pn(P, 60, 4) * halls.tile_calm(U, V), part=who[..., 1], shade=0.5 + 0.5 * lump, mat=np.where(hot > 0.20, h.slot("Amber"), h.slot("Cinder")))
    h.field("z", -198, 198, -198, 198, 2.6, coals, "Cinder")
    for s in (-1, 1):
        h.stone((s * 193 - 7, -200, -12), (s * 193 + 7, 200, 0.2), (4, 3, 4), r=1.2, rough=0.5, crack=0, rim=("-y", "+y"), skip=("-z",), mat="Rust", part=0.0, seed=4 + s)
        h.stone((-186, s * 193 - 7, -12), (186, s * 193 + 7, 0.2), (3, 4, 4), r=1.2, rough=0.5, crack=0, skip=("-z",), mat="Rust", part=0.0, seed=8 + s)
        for i in range(10):
            for p in ((s * 193, -180 + 40 * i), (-180 + 40 * i, s * 193)):
                k.rivet((*p, 0.2), r=2.5, mat="Steel", seg=14)
    for x in (-62, 62):
        h.stone((x - 6, -186, -14), (x + 6, 186, -0.6), (3, 4, 4), r=1.0, rough=0.5, crack=0, skip=("-z",), mat="Rust", seed=x)
    rng = np.random.default_rng(7)
    bent = {9: 3.0, 10: 5.0, 11: 2.5, 22: -3.5, 23: -2}
    for i in range(33):
        x = -184 + 11.5 * i
        pts = []
        for y in np.linspace(-186, 186, 60):
            pts.append((x + bent.get(i, 0) * math.exp(-((y - 40) / 34) ** 2) * 1.6, y, -3.4 - (2.4 * math.exp(-((y - 40) / 40) ** 2) if i in bent else 0) + 0.15 * rng.uniform(-1, 1)))
        k.sweep(pts, 1.0, section=[(-1.3, -3.0), (1.3, -3.0), (1.4, 2.4), (0.9, 3.0), (-0.9, 3.0), (-1.4, 2.4)], up=(0, 0, 1), sh=rng.uniform(0.82, 1.0), ang=35)
    for j in range(13):
        y = -180 + 30 * j
        pts = [(x, y, -1.5) for x in np.linspace(-186, 186, 90)]
        k.sweep(pts, 1.15, 8, section=[(-1.1, -1.1), (1.1, -1.1), (1.1, 1.1), (-1.1, 1.1)], twist=2600, mat="Steel")


def floor_rails(h):
    halls.slab_under(h, "Rust")
    k = h.k

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = sm(0, 30, 200 - np.abs(U))
        pl = Plates(43).band(100, 200, (-100, 40)).band(-200, -100, (-40, 110)).read(U, V, r=2.4, pitch=25, inset=8, still=still, floor=True)
        out = np.abs(V) > 100
        bed = -8.5 + 1.8 * fbm(P, 34, 4) * still
        a, b, who, _ = hc.cells(P, 10, 6)
        bed = bed + 2.4 * np.clip(1 - a / 10, 0, 1) ** 0.6 * still
        H = np.where(out, -0.8 + pl["h"] + 0.9 * tread(U, V) * sm(13, 16, pl["inside"]) * sm(0.3, -0.1, pn(P, 80, 4)), bed)
        return dict(h=np.minimum(H, 2.4), shade=np.where(out, pl["shade"], 0.6 + 0.4 * np.clip(1 - a / 10, 0, 1)), part=np.where(out, pl["part"], who[..., 0] * (still > 0.5)), mat=np.where(out, np.where(pl["nail"], h.slot("Steel"), 0), h.slot("Cinder")))
    h.field("z", -200, 200, -200, 200, 1.6, fn)
    for i in range(8):
        h.stone((-187.5 + 50 * i, -97, -13), (-162.5 + 50 * i, 97, -4.6 + (i % 3) * 0.5), 2.2, r=2, rough=0.9, bites=1.4, corners=1.6, split=1.4, skip=("-z",), mat="Wood", seed=i, turn=0)
    for s in (-1, 1):
        k.sweep([(x, s * 78, -2.4) for x in np.linspace(-200, 200, 80)], 1.0, section=[(-6.4, -5), (6.4, -5), (6.4, -3.8), (1.6, -2.6), (1.4, 0.2), (3.4, 1.0), (3.6, 2.2), (2.8, 3.0), (-2.8, 3.0), (-3.6, 2.2), (-3.4, 1.0), (-1.4, 0.2), (-1.6, -2.6), (-6.4, -3.8)], up=(0, 0, 1), mat="Steel", part=0.0, wear=0.6, ang=30)
        for i in range(8):
            for q in (-1, 1):
                k.box((5, 4, 3), (-175 + 50 * i, s * 78 + q * 8, -4), c=0.8, mat="Steel", sh=0.8)
                k.tube(1.6, 2.2, (-175 + 50 * i, s * 78 + q * 8, -2.6), seg=6, c=0.4, mat="Steel")
    pipe(h, [(-200, 0, -6), (200, 0, -6)], 6.4, "Rust")
    for x in (-188, -60, 60, 188):
        flange(h, (x, 0, -6), (1, 0, 0), 5.2, "Steel", 6)


# ---------------------------------------------------------------- Landmark

def landmark(h):
    """Old Bellows: a boiler nine metres high whose maker gave it a face. Its eyes are fire doors and it breathes through three stacks."""
    k = h.k
    rng = np.random.default_rng(51)
    for i in range(20):
        halls.polar_block(h, 214, 318, 18 * i, 18 * i + 18, 0, 40 - rng.uniform(0, 6), 5, 60 + i, r=5, rough=1.6, bites=1.2, corners=1.2, mat="Basalt")
    prof = [(236, 36), (240, 46), (238, 60), (206, 78), (196, 100), (206, 170), (214, 260), (212, 350), (198, 430), (168, 500), (120, 548), (70, 570), (64, 580)]
    zs, rs = np.array([p[1] for p in prof], float), np.array([p[0] for p in prof], float)
    eyes = ((-34, 372, 30), (34, 372, 30))

    def radius(a, z):
        P = np.stack([np.cos(a) * 200, np.sin(a) * 200, z], -1)
        R = np.interp(z, zs, rs)
        d = np.degrees((a + math.pi) % TAU - math.pi)
        u, v = np.radians(d) * 208, z
        for ring in (100, 178, 262, 340, 418, 490):
            R = R + 5.5 * sm(9, 8, np.abs(z - ring))
            t = (a * 60 / TAU + 0.5) % 1 - 0.5
            for off in (-5, 5):
                R = R + 2.8 * np.sqrt(np.clip(1 - (np.hypot(t * R * TAU / 60, z - ring - off) / 3.2) ** 2, 0, 1))
        for i, (z0, z1) in enumerate(((100, 178), (178, 262), (262, 340), (340, 418), (418, 490))):
            row = (z >= z0) & (z < z1)
            t = ((a + i * 0.35) * 9 / TAU) % 1
            along = np.minimum(t, 1 - t) * TAU / 9 * R
            R = R + row * (3.0 * sm(6, 5, along) + 2.2 * np.sqrt(np.clip(1 - (np.hypot(along - 0, (z % 15) - 7.5) / 3.0) ** 2, 0, 1)))
        R = R + 5 * fbm(P, 90, 3, 3) + 1.4 * terraces(fbm(P, 40, 5) * 3, 0.1) + 0.5 * fbm(P, 8, 6)
        for y, zz, r in eyes:                                 # sockets under a heavy brow
            q = np.hypot((u - y * 2.0) / 1.25, v - zz)
            R = R - 30 * sm(r + 5, r - 2, q) + 9 * ridge(q - r - 9, 9, 1)
        brow = v - (424 - 0.0030 * (np.abs(u) - 66) ** 2)
        R = R + 20 * ridge(brow, 13, 1) * (np.abs(u) < 128) * sm(128, 108, np.abs(u))
        m = d_box(u, v, 92, 40, 26, 0, 226)                   # the mouth
        R = R - 44 * sm(3, -4, m) + 12 * ridge(m - 9, 10, 1)
        return R
    h.drum(radius, 36, 580, 620, 380, shade=0.95, part=0.3)
    # Fire in the eyes and the mouth.
    def ember(mat_seed, size, hot=0.0, out=0.0):
        def fn(U, W):
            P = np.stack([U, W], -1)
            a, b, who, _ = hc.cells(P, size, mat_seed)
            glow = pn(P, size * 2.6, mat_seed + 1) + 0.8 * (who[..., 0] - 0.36) + hot
            return dict(h=np.sqrt(np.maximum(0, 196.0 ** 2 - U ** 2)) - 12 + out + 6 * np.clip(1 - a / size, 0, 1), mat=np.where(glow > 0, h.slot("Amber"), h.slot("Cinder")), part=who[..., 1])
        return fn
    h.field("x", -108, 108, 176, 276, 3.4, ember(3, 17, 0.22, 4), "Cinder")
    for s in (-1, 1):
        h.field("x", s * 68 - 46, s * 68 + 46, 336, 408, 3.0, ember(7 + s, 14, 0.7, 9), "Amber")
        a = s * 68 / 208
        m = RZ(math.degrees(a)) @ T(203, 0, 372) @ RY(90)
        for i in range(3):                                    # shutters half down: a tired look
            k.box((4, 78 - abs(i - 2.5) * 6, 9), M=m @ T(-28 + 7.4 * i, 0, 9 - i * 0.4) @ RY(30), c=1, mat="Steel")
    for i in range(6):                                        # teeth: the grate
        a = math.degrees((-75 + 30 * i) / 212)
        k.sweep(curve([(204, 0, 188), (219, 0, 226), (206, 0, 264)], 18), [6.5, 7.5, 6.5], 14, M=RZ(a), mat="Steel")
    for z, w in ((128, 11), (300, 9), (455, 10)):             # hoops, bolted together at the sides
        R = float(np.interp(z, zs, rs)) + 9
        k.lathe([(R - 8, z - w), (R, z - w), (R + 3, z - w + 3), (R + 3, z + w - 3), (R, z + w), (R - 8, z + w)], 200, mat="Steel", ang=30)
        for i in range(40):
            a = 9 * i + 4.5
            k.rivet(polar(R + 3, a, z), polar(1, a), 4.2, mat="Brass", seg=14)
        for a in (62, 298, 180):
            k.box((16, 26, 2.6 * w), M=RZ(a) @ T(R + 6, 0, z), c=3, mat="Steel")
    gauge(h, T(214, 0, 316) @ RY(90), 25, needle=65)
    for s in (-1, 1):                                         # ears: wheels as large as a cart's
        wheel(h, RZ(90 * s) @ T(236, 0, 330) @ RY(90), 60, 7, "Rust", 6)
        k.tube(12, 40, M=RZ(90 * s) @ T(200, 0, 330) @ RY(90), seg=28, c=1.5, mat="Steel")
        line = pipe(h, [(20, s * 300, 40), (20, s * 300, 420), (20, s * 236, 480), (20, s * 130, 520)], 22, "Rust", seg=40)
        for z in (90, 200, 310, 400):
            flange(h, (20, s * 300, z), (0, 0, 1), 20, "Steel", 12)
        pipe(h, [(-90, s * 270, 40), (-90, s * 270, 560), (-60, s * 150, 610), (-40, s * 60, 610)], 14, "Brass", seg=32)
        for z in (130, 280, 430):
            flange(h, (-90, s * 270, z), (0, 0, 1), 13, "Brass", 10)
    for x, y, r, top in ((0, 0, 54, 800), (-70, 96, 36, 720), (-70, -96, 36, 690)):    # stacks
        z0 = 470 if r < 50 else 566
        def stack(a, z, r=r, top=top, z0=z0):
            P = np.stack([np.cos(a) * r, np.sin(a) * r, z], -1)
            lip = 9 * sm(top - 34, top - 22, z) + 4 * sm(7, 5, np.abs(z - (z0 + top) / 2))
            t = (a * 22 / TAU + 0.5) % 1 - 0.5
            nail = np.sqrt(np.clip(1 - (np.hypot(t * r * TAU / 22, (z - z0) % 62 - 8) / 2.8) ** 2, 0, 1)) * 2.2
            return r + lip + nail + 1.6 * fbm(P, 30, r) + 0.8 * terraces(fbm(P, 22, r + 1) * 3, 0.1) - 6 * np.clip(fbm(P, 26, r + 3) - 0.18, 0, 1) * sm(top - 90, top, z) * 6
        h.drum(stack, z0, top, 120, int((top - z0) / 3), (x, y), shade=0.9)
        k.lathe([(r + 2, top - 0.5), (r + 9, top - 2), (r + 8, top + 4), (r - 6, top + 5), (r - 9, top - 1)], 60, (x, y, 0), mat="Steel", ang=40)
        k.lathe([(r - 7, top + 1.4), (r * 0.7, top + 1.6)], 40, (x, y, 0), mat="Cinder", sh=0.35)
        k.lathe([(r * 0.7, top + 1.6), (r * 0.4, top + 4), (0, top + 5)], 40, (x, y, 0), mat="Amber", lobe=lambda t, q: 1 + 0.10 * math.cos(5 * t) + 0.06 * math.cos(11 * t + 1))
    for i in range(46):
        a, s = rng.uniform(0, TAU), rng.uniform(9, 24)
        q = rng.uniform(262, 312)
        k.rock((s * 1.4, s, s * 0.8), (math.cos(a) * q, math.sin(a) * q, 38 + s * 0.2), 12, mat=("Cinder", "Rust")[i % 2])
    h.grow = lambda P: 0.5 * sm(44, 60, P[:, 2]) * (1 - sm(60, 200, P[:, 2] + 60 * pn(P, 90, 3))) + 0.4 * sm(0.1, 0.5, pn(P, 80, 6)) * sm(44, 60, P[:, 2])


PIECES = {
    "SM_Boiler_Wall_HD": (wall_furnaces, 6000, 1024),
    "SM_Boiler_Wall_HD2": (wall_drum, 6000, 1024),
    "SM_Boiler_Wall_HD3": (wall_burst, 6400, 1024),
    "SM_Boiler_WallAlt_HD": (alt_pipes, 7000, 1024),
    "SM_Boiler_WallAlt_HD2": (alt_gauges, 7000, 1024),
    "SM_Boiler_WallAlt_HD3": (alt_engine, 7000, 1024),
    "SM_Boiler_WallLow_HD": (low_pipe, 3000, 1024),
    "SM_Boiler_WallLow_HD2": (low_coal, 3000, 1024),
    "SM_Boiler_WallLow_HD3": (low_chain, 3400, 1024),
    "SM_Boiler_Pillar_HD": (pillar_stack, 4400, 1024),
    "SM_Boiler_Pillar_HD2": (pillar_spring, 4400, 1024),
    "SM_Boiler_Floor_HD": (floor_plates, 3600, 1024),
    "SM_Boiler_FloorAlt_HD": (floor_grating, 5000, 1024),
    "SM_Boiler_FloorPath_HD": (floor_rails, 4400, 1024),
    "SM_Boiler_Landmark_HD": (landmark, 16000, 1024),
}
NEW = {"SM_Boiler_Landmark": ((660, 660, 810), "Rust", "Off")}
