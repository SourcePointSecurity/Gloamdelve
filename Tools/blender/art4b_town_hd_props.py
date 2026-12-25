"""Bellglass Town in detail: kiosks, lamps, stalls, tin trees, troughs, what was dropped and what can be broken."""
import numpy as np

import kit_hd_parts as parts
from art4b_town_hd_core import *  # noqa: F401,F403
import kit_hd_core as hc


def octagon_step(h, r, z0, z1, seed, mat="Slate", sides=8, turn=22.5):
    """A stone step cut from one block, eight-sided, worn."""
    def carve(P):
        a = np.arctan2(P[:, 1], P[:, 0])
        return 0
    seg = 160

    def rad(a, z):
        t = (a + math.radians(turn)) % (TAU / sides) - TAU / sides / 2
        flat = math.cos(TAU / sides / 2) / np.cos(t)
        P = np.stack([np.cos(a) * r, np.sin(a) * r, z], -1)
        q = (z - z0) / (z1 - z0)
        rnd = 1 - 0.05 * sm(0.70, 1.0, q) ** 2
        bite = np.clip(fbm(P, 15, seed, 3) - 0.18, 0, 1) * 10 * sm(0.3, 1.0, q)
        return r * flat * rnd - bite + 0.35 * fbm(P, 8, seed + 1) + 0.25 * facets(P, 9, seed + 2, 0.1, False)
    h.drum(rad, z0, z1, seg, max(6, int((z1 - z0) / 1.4)), mat=mat, top=lambda P: 0.5 * fbm(P, 14, seed + 3) - 1.6 * cracks(P, 40, seed + 4, 1.6, 0.4) - 0.8 * sm(r * 0.86, r * 0.97, np.hypot(P[:, 0], P[:, 1])))


# ---------------------------------------------------------------- Pillars

def bill(h, r, a0, z, w, hh, mat, seed, lift=0.0, tone=1.0, corner=1):
    """Paper on a round column, thick with the ones below it. A few heavy lines, no letters."""
    u, v = grid(16, 16)
    kind = seed % 4
    line = np.zeros(u.shape, bool)
    if kind == 0:
        line = ((np.abs((v * 8) % 1 - 0.5) < 0.2) & (v < 0.55) & (np.abs(u - 0.5) < 0.38)) | ((v > 0.66) & (v < 0.88) & (np.abs(u - 0.5) < 0.36))
    elif kind == 1:
        line = (np.hypot((u - 0.5) * w / hh, v - 0.62) < 0.2) | ((np.abs((v * 9) % 1 - 0.5) < 0.2) & (v < 0.3) & (np.abs(u - 0.5) < 0.4))
    elif kind == 2:
        line = (np.abs(u - 0.5) < 0.40) & (np.abs(v - 0.5) < 0.42) & ~((np.abs(u - 0.5) < 0.33) & (np.abs(v - 0.5) < 0.36)) | (np.hypot((u - 0.5) * w / hh, v - 0.5) < 0.12)
    else:
        line = (np.abs((v * 6) % 1 - 0.5) < 0.26) & (np.abs(u - 0.5) < 0.42 - 0.07 * (np.floor(v * 6) % 3))
    c = np.clip((u if corner > 0 else 1 - u) + v - 1.35, 0, 1)
    rr = r + 0.06 * lift + c * 4 + 0.35 * pn(np.stack([u * w, v * hh, 0 * u + seed], -1), 10, seed)
    a = np.radians(a0) + (u - 0.5) * w / r
    P = np.stack([np.cos(a) * rr, np.sin(a) * rr, z + v * hh - c * 3], -1)
    shell(h, P, 0.35, mat, shade=np.where(line, 0.30, tone), wear=0.1)


def kiosk(h):
    octagon_step(h, 44.5, 0, 9, 1)
    octagon_step(h, 38, 9, 16, 2)
    k = h.k

    def shaft(a, z):
        P = np.stack([np.cos(a) * 32, np.sin(a) * 32, z], -1)
        prof = np.interp(z, [16, 19, 23, 28, 33, 38, 226, 231, 236, 241, 246, 252], [36, 38, 37, 33.5, 34, 31.5, 31.5, 34.5, 33, 36.5, 38, 37])
        return prof + 0.35 * fbm(P, 22, 3) + 0.2 * facets(P, 8, 5, 0.08, False)
    h.drum(shaft, 16, 252, 120, 150, mat="Shell")
    g = h.rng
    for i in range(24):
        w, hh = g.uniform(24, 42), g.uniform(30, 56)
        bill(h, 32.0, 137.5 * i + g.uniform(-14, 14), g.uniform(42, 222 - hh), w, hh, ("Paper", "Paper", "Linen", "Cloth", "Paper", "Kelp")[i % 6], i, i, g.uniform(0.78, 1.0), g.choice((-1, 1)))
    # the hat: slates in rings, brass hips, a pointed cap
    k.lathe([(38, 249), (44.6, 251), (44.8, 254), (42, 256), (30, 262)], 64, mat="Wood", sh=0.85)
    V, F = slate_shape(h.rng, "round")
    for j in range(6):
        t = j / 6
        r1, z1 = lerp(43.4, 9, t ** 0.92), 254.5 + 46 * t ** 0.92
        n = max(8, round(TAU * r1 / 9.4))
        frames = []
        for i in range(n):
            a = 360 / n * (i + 0.5 * (j % 2))
            m = RZ(a) @ T(r1 - 12.5 * 0.72, 0, z1 + 12.5 * 0.70) @ RY(44 - 5 * t) @ RX(g.uniform(-2, 2)) @ SC(14.5, TAU * r1 / n * 1.0, 18)
            frames.append(m)
        h.scatter(V, F, frames, "Slate", (0.74, 1.0), 0.15, False)
    k.lathe([(37, 253), (24, 270), (7, 296), (0, 302)], 32, mat="Wood", sh=0.4)
    k.lathe([(11, 297), (11.6, 299), (8, 302), (5.4, 304), (5.6, 306), (0, 306)], 32, mat="Brass", ang=45)
    k.ball(12, (0, 0, 311), 26, 16, mat="Brass")
    k.lathe([(1.6, 316), (0.8, 319), (0, 319.8)], 12, mat="Brass")
    k.torus(39.5, 1.2, (0, 0, 247), seg=72, sides=8, mat="Brass")
    h.grow = lambda P: 0.6 * (1 - sm(0, 60, P[:, 2] + 14 * pn(P, 26, 3)))


def clock_pillar(h):
    """Four dials on a square shaft of stone; under each a drawer for letters; a weather fish on top."""
    k = h.k
    h.stone((-43, -43, 0), (43, 43, 13), 1.9, r=3.4, rough=1.0, bites=1.8, corners=1.2, skip=("-z",), seed=2, mat="Slate")
    h.stone((-35, -35, 13.4), (35, 35, 27), 1.7, r=2.6, rough=0.8, bites=1.4, corners=1.0, skip=("-z",), seed=3, mat="Shell")
    z = 27.4
    for i, t in enumerate((31, 27, 31, 27, 31, 19)):
        def carve(X, N, z=z, t=t, i=i):
            side = np.where(np.abs(N[:, 0]) > np.abs(N[:, 1]), X[:, 1], X[:, 0])
            d = d_box(side, X[:, 2] - z - t / 2, 14, t / 2 - 5, 3)
            return (-2.2 * sm(0.4, -1.2, d)) * (np.abs(N[:, 2]) < 0.4)
        h.stone((-25, -25, z), (25, 25, z + t - 0.8), 1.7, r=2.4, rough=0.45, bites=0.6, corners=0.7, skip=(), seed=10 + i, mat="Shell", carve=carve, crack=0.35, shade=0.94 + 0.06 * (i % 2))
        z += t
    for r, zz in ((29, z), (33, z + 5), (30, z + 10)):
        k.box((r * 2, r * 2, 5.4), (0, 0, zz + 2.4), c=1.8, mat="Shell")
    top = z + 13
    k.box((56, 56, 46), (0, 0, top + 23), c=2.4, mat="Kelp", sh=0.9)
    for q in range(4):
        m = RZ(90 * q) @ T(28.6, 0, top + 23) @ RZ(90) @ RX(90)
        clock_face(h, m, 18.5, (5.25, 5.25, 11.4, 5.25)[q], lit=q in (0, 1), deep=0.12)
        for s in (-1, 1):
            k.lathe([(2.6, 0), (3, 1), (1.8, 3), (1.8, 40), (3, 43), (2.6, 45)], 20, RZ(90 * q) @ Vector((27.5, s * 27.5, top)), mat="Brass")
        k.box((3, 20, 13), M=RZ(90 * q) @ T(25, 0, 122), c=0.8, mat="Brass")                    # slot for letters
        k.box((1.4, 13, 2.6), M=RZ(90 * q) @ T(26.6, 0, 124), c=0.3, mat="Ink", sh=0.4)
        k.ball(2.6, RZ(90 * q) @ Vector((27, 0, 118)), 12, 8, mat="Steel")
    zt = top + 46
    k.box((66, 66, 4), (0, 0, zt + 2), c=1.4, mat="Brass", sh=0.95)
    for q in range(4):                                        # steep little roof with bent sides
        u, v = grid(26, 18)
        half = 33 * (1 - v) ** 1.35 + 1.2
        P = np.stack([half, (u - 0.5) * 2 * half, zt + 4 + (319 - 27 - zt - 4) * v ** 0.85 + 0.9 * (np.abs((v * 9) % 1 - 0.5) < 0.12)], -1)
        m = np.array(RZ(90 * q))
        shell(h, P @ m[:3, :3].T, 1.2, "Slate", shade=0.8 + 0.2 * (np.floor(v * 9) % 2 * 0.5 + 0.5), wear=0.9)
        k.sweep([RZ(90 * q) @ Vector((33 * (1 - t) ** 1.35 + 1.2, 33 * (1 - t) ** 1.35 + 1.2, zt + 5 + (288 - zt) * t ** 0.85)) for t in np.linspace(0, 1, 16)], 1.2, 8, mat="Brass")
    k.lathe([(5, 288), (3, 291), (1.1, 294), (1.0, 312), (0, 313)], 20, mat="Brass")
    fish = [(-15, 0), (-9, 4), (0, 6), (8, 4.5), (13, 1), (19, 6), (18, 0), (19, -6), (13, -1), (8, -4), (0, -5), (-9, -3.4)]
    k.plate([(x, y) for x, y in fish], 1.6, M=T(0, 0, 307) @ RZ(28) @ RX(90), c=0.5, mat="Brass")
    h.grow = lambda P: 0.6 * (1 - sm(0, 70, P[:, 2] + 14 * pn(P, 26, 6)))


def vine_pillar(h):
    """Fluted stone wound with a vine of tin; under the cap a ring of small bells."""
    octagon_step(h, 44.5, 0, 12, 4)
    k = h.k

    def shaft(a, z):
        P = np.stack([np.cos(a) * 28, np.sin(a) * 28, z], -1)
        prof = np.interp(z, [12, 15, 21, 27, 31, 36, 42, 150, 244, 250, 254, 260, 270, 282], [36, 38, 38, 33, 34, 29, 28, 28.6, 26, 28, 26.5, 30, 37, 41])
        fl = 2.0 * np.abs(np.sin(a * 9)) ** 0.7 * sm(42, 50, z) * sm(244, 236, z)
        bite = np.clip(fbm(P, 20, 6, 3) - 0.3, 0, 1) * 6
        return prof - 2.0 + fl - bite + 0.3 * fbm(P, 9, 5) - 1.4 * cracks(np.stack([a * 28, z], -1), 60, 7, 1.6, 0.4)
    h.drum(shaft, 12, 282, 150, 190, mat="Shell")
    h.drum(lambda a, z: 42 + 0.8 * np.cos(a * 8) + 0.5 * fbm(np.stack([np.cos(a) * 42, np.sin(a) * 42, z], -1), 12, 9), 282, 296, 120, 10, mat="Slate", top=lambda P: 0.7 * fbm(P, 14, 3) - 1.5 * cracks(P, 40, 4, 1.8, 0.5))
    # a crown of cut stone petals and a bell on it
    k.lathe([(20, 295), (21, 298), (14, 301), (12, 304), (13, 306), (0, 306)], 48, mat="Brass", ang=45, lobe=lambda a, t: 1 + 0.05 * math.cos(8 * a))
    k.lathe([(10.6, 305), (9.4, 306), (6.4, 311), (5.2, 316), (3.6, 318), (0, 319.6)], 36, mat="Brass", ang=50)
    g = h.rng
    frames, small = [], []
    for v in range(3):
        n = 150
        t = np.linspace(0, 1, n)
        a = 2.09 * v + t * (7.2 + v) + 0.35 * pn(np.stack([t * 60, 0 * t + v, 0 * t], -1), 14, v)
        z = 12 + (246 - 26 * v) * t
        r = np.interp(z, [12, 21, 31, 42, 150, 244], [39, 39, 35, 29.6, 30.2, 28]) + 1.0
        P = np.stack([np.cos(a) * r, np.sin(a) * r, z], -1)
        h.tube(P, [2.6, 2.1, 1.5, 0.7], 10, "Steel", 0.12, 5, shade=0.85, seed=v + 1)
        for i in range(5, n):
            for _ in range(2):
                if g.random() < 0.78:
                    d = np.array([math.cos(a[i]), math.sin(a[i]), 0])
                    side = np.array([-d[1], d[0], 0]) * g.uniform(-1, 1)
                    (frames if g.random() < 0.88 else small).append(leaf_frame(P[i] + d * 0.8, d * 0.5 + side + np.array([0, 0, g.uniform(-0.7, 0.6)]), g.uniform(7, 12) * (0.6 if z[i] < 36 else 1), up=tuple(d + np.array([0, 0, 0.5]))))
    leaves(h, frames, "Kelp", wide=0.44, curl=0.5, fold=0.3, drop=False)
    leaves(h, small, "Brass", wide=0.44, curl=0.5, fold=0.3, drop=False)
    for i in range(10):
        a = 36 * i
        p = polar(38.5, a, 279)
        k.sweep([p, (p[0], p[1], 274)], 0.5, 6, mat="Steel")
        bell(h, T(p[0], p[1], 274), 4.2, seg=24)
    h.grow = lambda P: 0.7 * (1 - sm(0, 90, P[:, 2] + 14 * pn(P, 26, 8)))


# ---------------------------------------------------------------- Lamps. The middle of the flame is (12, 0, 176)

def lamp_foot(h, seed, fat=1.0):
    k = h.k

    def foot(a, z):
        P = np.stack([np.cos(a) * 20, np.sin(a) * 20, z], -1)
        r = np.interp(z, [0, 3, 6, 8, 11, 14, 20, 28, 34, 38, 41, 45, 52], [26, 26.4, 25.4, 20, 19, 14, 11, 8.6, 7, 8.6, 8.4, 6.2, 5.4])
        claw = 1 + 0.07 * np.abs(np.cos(a * 4)) ** 0.6 * sm(16, 4, z) + 0.05 * np.cos(a * 8) * sm(6, 14, z) * sm(40, 30, z)
        return np.minimum(29.8, r * claw * fat) + 0.18 * fbm(P, 6, seed)
    h.drum(foot, 0, 52, 112, 60, mat="Steel", top=lambda P: 0 * P[:, 0])
    for a in range(45, 360, 90):
        p = polar(21, a, 6.6)
        k.lathe([(2.6, 0), (2.6, 1.4), (1.2, 2.6), (0, 2.8)], 6, p, mat="Brass")


def light_crooked(h):
    lamp_foot(h, 1)
    k = h.k
    line = curve([(0, 0, 50), (0.6, 0, 86), (-0.8, 0.4, 126), (0, 0, 156), (-1, 0, 184), (-6, 0, 202), (0, 0, 215.5), (10, 0, 213.5), (12, 0, 206)], 90)
    h.tube(np.array([tuple(p) for p in line]), [5.2, 4.6, 4.2, 4.0, 3.6, 3.2, 2.4], 24, "Steel", 0.03, 8, wear=0.8)
    for z, r in ((54, 7), (58, 6), (70, 5.6), (128, 5.2), (152, 6.0)):
        k.lathe([(r * 0.8, -2.2), (r, -1.2), (r, 1.2), (r * 0.8, 2.2)], 32, (0.1, 0, z), mat="Brass" if z in (58, 152) else "Steel", ang=45)
    scroll_iron(h, T(2, 0, 186) @ RY(0), 6.0, t=1.0, tail=[(5, 0, -6), (2, 0, -16), (-1, 0, -26)])
    lantern(h, (12, 0, 176), 9.6)
    k.sweep([(12, 0, 207), (12, 0, 201)], 1.5, 10, mat="Brass")
    k.sweep([(0, -16, 142), (0, 16, 142)], 1.5, 12, mat="Steel")
    for s in (-1, 1):
        k.ball(5, (0, s * 16.5, 142), 16, 10, mat="Brass")
    sign = [(-10, 0), (8, 0), (13, 5.5), (8, 11), (-10, 11)]
    k.plate(sign, 1.6, M=T(1, 14, 126) @ RZ(80) @ RX(90), c=0.4, mat="Kelp")
    for q in (6, 20):
        k.sweep([(1, q, 142), (1, q, 136)], 0.5, 6, mat="Steel")
    k.sweep([(0.5, 8, 131), (0.5, 20, 131)], 0.6, 6, mat="Linen")


def light_basket(h):
    """A straight post with a basket of tin flowers under the lamp, wound with a ribbon that has faded."""
    lamp_foot(h, 2, 0.94)
    k = h.k

    def post(a, z):
        fl = 0.45 * np.abs(np.sin(a * 5))
        return np.interp(z, [50, 54, 140, 206], [5.4, 4.8, 4.0, 3.2]) - fl + 0.05 * np.cos(z)
    h.drum(post, 50, 208, 60, 90, mat="Steel")
    for z, r in ((52, 7.4), (60, 6), (104, 5.8), (140, 5.6), (200, 5)):
        k.lathe([(r * 0.8, -2.4), (r, -1.2), (r, 1.2), (r * 0.8, 2.4)], 32, (0, 0, z), mat="Brass", ang=45)
    k.lathe([(3.4, 206), (4.6, 208), (3, 211), (4.4, 214), (2, 217.4), (0, 219.6)], 28, mat="Brass", ang=50)
    k.sweep(curve([(0, 0, 200), (6, 0, 208), (12, 0, 209), (12, 0, 203)], 20), 1.7, 12, mat="Steel")
    lantern(h, (12, 0, 176), 9.6, ribs=8)
    scroll_iron(h, T(4, 0, 196) @ RY(180), 4.6, t=0.8)
    for s in (-1, 1):
        k.sweep(curve([(0, 0, 134), (0, s * 8, 141), (0, s * 16, 138), (0, s * 16, 134)], 16), 1.2, 9, mat="Steel")
        n = 40
        k.lathe([(0, -9), (5, -8), (8.2, -3), (9, 1), (8, 1.4), (0, 0.5)], 36, (0, s * 16, 122), mat="Leather", ang=50, lobe=lambda a, t: 1 + 0.04 * math.cos(18 * a))
        for q in range(3):
            a = TAU * q / 3
            k.sweep([(math.cos(a) * 8.6, s * 16 + math.sin(a) * 8.6, 123), (0, s * 16, 134)], 0.4, 5, mat="Brass")
        for q in range(13):
            p = polar(7.4 * math.sqrt((q + 0.5) / 13), 137.5 * q)
            tulip(h, (p[0], s * 16 + p[1], 122), h.rng.uniform(4, 9), FLOWERS[q % 6], 2.4, 2, lean=(p[0] * 0.09, p[1] * 0.09))
        frames = []
        for q in range(18):
            a = h.rng.uniform(0, TAU)
            frames.append(leaf_frame((math.cos(a) * 7.6, s * 16 + math.sin(a) * 7.6, 122.5), (math.cos(a), math.sin(a), -0.9), h.rng.uniform(6, 9.5)))
        leaves(h, frames, "Kelp", wide=0.25, curl=0.6)
    t = np.linspace(0, 1, 100)
    a = t * 24
    u = np.linspace(-1, 1, 5)
    P = np.stack([(np.cos(a) * 5.7)[:, None] + 0 * u, (np.sin(a) * 5.7)[:, None] + 0 * u, (62 + 70 * t)[:, None] + 2.0 * u], -1)
    shell(h, P, 0.3, "Cloth", shade=0.95, wear=0.1)


def light_mended(h):
    """One of those that were mended: splints and wire round the break, a glass from somewhere else, and it burns sea-green."""
    lamp_foot(h, 3)
    k = h.k
    line = curve([(0, 0, 50), (1, 0, 70), (2.4, 0, 92)], 24)
    h.tube(np.array([tuple(p) for p in line]), [5.2, 4.8], 24, "Steel", 0.03, 8)
    line = curve([(-1.6, 0, 84), (-2.6, 0, 130), (-4, 0, 170), (-7, 0, 198), (0, 0, 214), (9, 0, 213), (12, 0, 206)], 70)
    h.tube(np.array([tuple(p) for p in line]), [4.8, 4.4, 4.0, 3.2, 2.4], 24, "Steel", 0.03, 8)
    for i in range(5):                                        # wooden splints
        p = polar(6.2, 72 * i + 10)
        plank(h, (-1.3, -2.0, -23), (1.3, 2.0, 23), "Wood", i, res=1.6, r=0.7, bites=0.8, M=T(p[0] + 0.4, p[1], 89 + 3 * (i % 2)) @ RZ(72 * i + 10) @ RY(-2))
    for z in (72, 90, 106):
        t = np.linspace(0, 1, 90)
        a = t * TAU * 4.6
        k.sweep([(math.cos(q) * 8.3 + 0.4, math.sin(q) * 8.3, z + 5.4 * tt) for q, tt in zip(a, t)], 0.55, 6, mat="Brass")
    lantern(h, (12, 0, 176), 9.6, "Teal", "Steel", 5)
    k.sweep([(12, 0, 207), (12, 0, 201)], 1.5, 10, mat="Steel")
    for i, z in enumerate((166, 180)):                        # a crack in the glass held with clips
        k.box((2.2, 7, 1.4), M=T(24.6 - i * 0.2, 2 - 3 * i, z) @ RX(28), c=0.4, mat="Brass")
    # a hand-made coil at the foot, with a wire that goes up
    k.lathe([(7, 0), (7.6, 1), (7.6, 14), (6.4, 16), (0, 16)], 32, (17, 14, 5), mat="Brass", ang=45)
    for i in range(9):
        k.torus(7.9, 0.6, (17, 14, 7.4 + 1.25 * i), seg=36, sides=6, mat="Leather" if i % 2 else "Brass")
    k.ball(5, (17, 14, 23), 16, 10, mat="Teal")
    wire = curve([(17, 14, 25), (12, 8, 40), (6, 4, 62), (5.4, 3, 120), (-1, 3.6, 172), (-3, 3, 200), (4, 3, 216), (12, 2, 209)], 80)
    h.tube(np.array([tuple(p) for p in wire]), 0.9, 8, "Leather", 0.05, 6)
    k.box((1.2, 12, 16), M=T(-2.4 + 5, 0, 142) @ RX(4), c=0.4, mat="Shell")
    for q in range(3):
        k.box((1.5, 7, 1.2), M=T(-2.0 + 5, 0, 138 + 4 * q) @ RX(4), c=0.2, mat="Slate")
    h.grow = lambda P: 0.45 * (1 - sm(0, 50, P[:, 2])) * (P[:, 2] < 60)


# ---------------------------------------------------------------- Stalls

def pear(h, m, r, mat, sh=0.9):
    h.k.lathe([(0, -r * 1.0), (r * 0.5, -r * 0.94), (r * 0.92, -r * 0.45), (r, 0), (r * 0.82, r * 0.5), (r * 0.46, r * 1.05), (r * 0.34, r * 1.35), (r * 0.12, r * 1.5), (0, r * 1.4)], 18, M=m, mat=mat, sh=sh, ang=80)
    h.k.sweep([m @ Vector((0, 0, r * 1.4)), m @ Vector((r * 0.1, 0, r * 1.75)), m @ Vector((r * 0.35, 0, r * 2.0))], r * 0.07, 5, mat="Wood")


def stall_frame(h, zf, zb, rail=60):
    k = h.k
    for x, z in ((-112, zb), (112, zf)):
        for y in (-84, 84):
            def turn(a, q, x=x):
                r = np.interp(q, [0, 3, 8, 12, 56, 62, 66, 72, 78, 84, 200], [6.4, 7.2, 5, 5.4, 5.2, 6.6, 5, 6.2, 4.6, 5.0, 4.2])
                return r + 0.25 * fbm(np.stack([np.cos(a) * 14, np.sin(a) * 14, q * 0.2], -1), 5, x)
            h.drum(turn, 0, z, 36, 70, (x, y), mat="Wood")
            k.lathe([(4.6, z - 1), (6, z + 1), (3, z + 4), (4.4, z + 8), (0, z + 12)], 24, (x, y, 0), mat="Brass")
    g = h.rng
    plank(h, (-118, -89, rail - 4), (118, -29, rail + 4), "Wood", 1)
    plank(h, (-118, -28.6, rail - 4), (118, 31, rail + 4), "Wood", 2)
    plank(h, (-118, 31.4, rail - 4), (118, 89, rail + 4), "Wood", 3)
    for i in range(8):
        x = -118 + 29.5 * i
        for s in (-1, 1):
            plank(h, (x + 0.6, s * 86 - 2, 12 + g.uniform(-2, 2)), (x + 28.9, s * 86 + 2, rail - 4), "Wood", 10 + i + 20 * s, shade=g.uniform(0.82, 1.0))
    for i in range(6):
        y = -84 + 28 * i
        plank(h, (112, y + 0.5, 10 + g.uniform(-2, 2)), (116, y + 27.5, rail - 4), "Wood", 50 + i, shade=g.uniform(0.82, 1.0))
    for s in (-1, 1):
        plank(h, (-116, s * 86 - 3, 16), (116, s * 86 + 3, 21), "Wood", 70 + s, turn=0)


def stall_fruit(h):
    """Wax pears in slanting trays, scales, paper bags; a striped roof that sags between its rafters."""
    stall_frame(h, 158, 190)
    k, g = h.k, h.rng
    for y, mats in ((-58, ("Amber", "Bone")), (0, ("Cloth", "Leather")), (58, ("Kelp", "Moss"))):
        m = T(46, y, 84) @ RY(20)
        plank(h, (-56, -26, -2), (56, 26, 1.4), "Wood", y + 100, M=m)
        for s in (-1, 1):
            plank(h, (-57, s * 26 - 1.6, 0), (57, s * 26 + 1.6, 13), "Wood", y + 101 + s, M=m)
            plank(h, (s * 56 - 1.6, -26, 0), (s * 56 + 1.6, 26, 11), "Wood", y + 104 + s, M=m)
        for i in range(8):
            for j in range(4):
                for lay in range(2):
                    if lay and (g.random() < 0.45 or i > 6 or j > 2):
                        continue
                    p = m @ T(-49 + 13.6 * i + 6 * lay + g.uniform(-1, 1), -19 + 12.6 * j + 6 * lay + g.uniform(-1, 1), 7.4 + 9 * lay)
                    pear(h, p @ RZ(g.uniform(0, 360)) @ RX(g.uniform(40, 120)), g.uniform(5.4, 6.4), mats[g.random() < 0.18], g.uniform(0.75, 0.95))
    k.lathe([(12, 64), (13, 66), (6, 69), (2.4, 72), (1.8, 104), (3, 107), (0, 111)], 32, (-66, 42, 0), mat="Brass", ang=50)
    k.sweep(curve([(-66, 12, 103), (-66, 28, 108), (-66, 42, 106), (-66, 56, 110), (-66, 72, 108)], 20), [0.9, 1.5, 0.9], 10, mat="Brass")
    for y, z in ((12, 103), (72, 108)):
        for a in (0, 120, 240):
            q = polar(10, a)
            k.sweep([(-66, y, z), (-66 + q[0], y + q[1], z - 22)], 0.4, 5, mat="Steel")
        k.lathe([(0, -4), (8, -3), (11.6, 0.4), (11, 1), (7, -2), (0, -3)], 32, (-66, y, z - 22), mat="Brass")
    pear(h, T(-66, 12, 84), 5.0, "Amber")
    h.stone((-88, -66, 64), (-54, -22, 101), 1.7, r=1.8, rough=0.3, bites=0.4, corners=0.4, split=0.1, seed=6, mat="Wood", crack=0, skip=("-z",))
    k.box((36, 46, 4), (-71, -44, 103), c=1.2, mat="Brass")
    for i in range(3):
        for j in range(4):
            k.lathe([(2.2, 0), (2.4, 1.4), (0, 1.8)], 14, M=T(-54, -58 + 9 * j, 72 + 8 * i) @ RY(80), mat="Shell")
    for i in range(4):                                        # paper bags
        u, v = grid(24, 10)
        a = u * TAU
        q = 7.5 * (1 + 0.10 * np.sin(a * 5) * v)
        P = np.stack([-34 + np.cos(a) * q * (0.8 + 0.1 * v), -62 + 17 * i + np.sin(a) * q * (1 - 0.3 * v), 64 + v * 17 + np.sin(a * 6) * v], -1)
        shell(h, P[:-1], 0.5, "Paper", shade=0.8 + 0.2 * v, close=True, wear=0.2)
    for s in (-1, 1):
        plank(h, (-116, s * 84 - 2.4, -2.4), (116, s * 84 + 2.4, 2.4), "Wood", 80 + s, M=T(0, 0, 176) @ RY(7.6))
    for x, z in ((-20, 236),):
        plank(h, (x - 2.6, -94, z - 5), (x + 2.6, 94, z), "Wood", 83)
        for s in (-1, 1):
            k.ball(8, (x, s * 95, z - 2), 18, 12, mat="Brass")
            plank(h, (-2, -2, -62), (2, 2, 0), "Wood", 84 + s, M=T(x, s * 84, z - 4))
    for sx, (xe, ze) in ((1, (126, 166)), (-1, (-126, 190))):
        bands, per = 11, 6
        u, v = grid(bands * per, 40)
        q = np.clip(v / 0.86, 0, 1)
        y = mix(-98, 98, u)
        rib = np.abs(np.sin(u * bands * math.pi))
        z = mix(238.6, ze, q) - (3 + 3.5 * np.sin(u * math.pi)) * np.sin(q * math.pi) - 1.2 * rib * np.sin(q * math.pi) + 1.0 * fbm(np.stack([y, q * 110, 0 * y], -1), 40, 3)
        x = mix(-20, xe, q)
        f = np.clip((v - 0.86) / 0.14, 0, 1)
        z = z - f * (7 + 6 * np.abs(np.sin(u * bands * math.pi)) ** 0.6)
        x = x + sx * 1.0 * f * np.sin(u * bands * TAU)
        P = np.stack([x, y, z], -1)
        shell(h, P if sx > 0 else P[::-1], 0.8, stripe=[("Linen", "Cloth")[((i // per) if sx > 0 else (bands - 1 - i // per)) % 2] for i in range(bands * per)], wear=0.2, part=0.0, shade=0.97 - 0.1 * (v > 0.86))
    k.sweep([(58, 0, 190), (58, 0, 170)], 0.5, 6, mat="Steel")
    lantern(h, (58, 0, 152), 7.6)
    h.grow = lambda P: 0.4 * (1 - sm(0, 34, P[:, 2])) * (P[:, 2] < 60)


def stall_kettles(h):
    """Kettles, lamps and clocks hang under a barrel roof of painted tin."""
    stall_frame(h, 168, 168)
    k, g = h.k, h.rng
    n, m_ = 60, 44
    u, v = grid(n, m_)
    a = mix(-0.02, math.pi + 0.02, v)
    seam = np.minimum((u * 10) % 1, 1 - (u * 10) % 1) * 25
    r = 1 + 0.028 * sm(1.6, 0.6, seam) - 0.02 * np.clip(pn(np.stack([u * 256, a * 90, 0 * u], -1), 26, 5), 0, 1) * 1.2
    P = np.stack([mix(-128, 128, u), np.cos(a) * 97 * r, 170 + np.sin(a) * 60 * r], -1)
    shell(h, P, 1.4, stripe=[("Kelp", "Shell")[(i * 10 // n) % 2] for i in range(n)], wear=1.0, part=0.0, shade=0.95)
    for x in (-128, 128):
        k.sweep([(x * 0.995, math.cos(t) * 97, 170 + math.sin(t) * 60) for t in np.linspace(0, math.pi, 40)], 2.0, 12, mat="Brass")
    for s in (-1, 1):                                         # cut fringe of tin
        u, v = grid(160, 8)
        P = np.stack([mix(-128, 128, u), s * 97.6 + 0 * u, 171 - v * (6 + 7 * np.abs(np.sin(u * 12 * math.pi)) ** 0.7)], -1)
        shell(h, P, 0.8, "Brass", wear=0.8, shade=0.9)
        k.sweep([(-128, s * 97, 170), (128, s * 97, 170)], 1.6, 10, mat="Wood")
    k.lathe([(4, 228), (5, 231), (2.4, 233), (3.4, 236), (0, 239.6)], 24, mat="Brass")

    def kettle(m, r, mat):
        k.lathe([(0, 0), (r * 0.8, 0), (r, r * 0.3), (r * 0.98, r * 0.8), (r * 0.62, r * 1.25), (r * 0.42, r * 1.32), (r * 0.44, r * 1.4), (r * 0.2, r * 1.5), (r * 0.12, r * 1.6), (r * 0.18, r * 1.74), (0, r * 1.8)], 36, M=m, mat=mat, ang=50)
        k.sweep([m @ Vector(p) for p in curve([(r * 0.85, 0, r * 0.4), (r * 1.35, 0, r * 0.7), (r * 1.5, 0, r * 1.25), (r * 1.85, 0, r * 1.36)], 14)], [r * 0.2, r * 0.13, r * 0.09], 12, mat=mat)
        k.sweep([m @ Vector((math.cos(t) * r * 0.75, 0, r * 1.0 + math.sin(t) * r * 1.15)) for t in np.linspace(0.12, math.pi - 0.12, 18)], r * 0.06, 8, mat="Wood" if mat == "Brass" else mat)
    for i, (x, y, r, mat) in enumerate(((84, -58, 14, "Brass"), (92, -18, 11, "Steel"), (80, 24, 15, "Brass"), (92, 62, 11, "Kelp"), (46, -66, 12, "Steel"), (38, 60, 13, "Brass"), (50, 2, 10, "Cloth"))):
        kettle(T(x, y, 64) @ RZ(g.uniform(-60, 60)), r, mat)
    for i, (x, y) in enumerate(((100, -66), (100, -24), (100, 20), (100, 62))):
        z = 160
        k.sweep([(x, y, 178), (x, y, z)], 0.4, 5, mat="Steel")
        if i % 2:
            lantern(h, (x, y, z - 17), 6.0)
        else:
            kettle(T(x, y, z - 24), 9, "Brass")
    for i, (y, r) in enumerate(((-58, 17), (-14, 12), (24, 15), (62, 11))):
        clock_face(h, T(-20, y, 66 + r) @ RZ(90) @ RX(82), r, 5.25, rim=("Brass", "Wood", "Steel", "Brass")[i], lit=i == 2)
    for i in range(12):                                       # cups
        x, y = -90 + 13 * (i % 4), -60 + 17 * (i // 4)
        k.lathe([(3, 0), (4.4, 5), (4.8, 8), (4.3, 8), (3.6, 4), (0, 1)], 20, (x, y, 64), mat="Shell")
        k.torus(2.2, 0.6, M=T(x, y + 5.2, 68.5) @ RY(90), seg=14, sides=6, mat="Shell")
    parts.gear(h, T(-78, 50, 67) @ RY(0), 20, 20, 4, "Brass", 5)
    parts.gear(h, T(-58, 26, 72) @ RX(12), 14, 16, 4, "Steel", 5)
    k.sweep([(100, -84, 178), (100, 84, 178)], 1.4, 10, mat="Steel")
    h.grow = lambda P: 0.4 * (1 - sm(0, 34, P[:, 2])) * (P[:, 2] < 60)


def wheel_spoked(h, m, r, mat="Wood"):
    k = h.k
    k.lathe([(r - 6, -3), (r - 1, -3.2), (r - 0.4, -2.6), (r - 0.4, 2.6), (r - 1, 3.2), (r - 6, 3)], 72, M=m, closed=True, mat=mat, ang=40)
    k.lathe([(r - 0.6, -3.2), (r, -3), (r, 3), (r - 0.6, 3.2)], 72, M=m, closed=True, mat="Steel", ang=40)
    k.lathe([(4, -8), (6.4, -7), (7.4, -2), (7.4, 2), (6.4, 7), (4, 8), (2.6, 10), (0, 10.4)], 28, M=m, mat=mat, ang=50)
    for i in range(10):
        k.sweep([m @ Vector(polar(5, 36 * i)), m @ Vector(polar(r * 0.5, 36 * i)), m @ Vector(polar(r - 5, 36 * i))], [1.9, 1.4, 1.8], 10, mat=mat)


def baker_cart(h):
    """A hand cart with a small oven, loaves of wax, and a great shade of cream and leather cloth."""
    from art4b_town_hd_walls import loaf
    k, g = h.k, h.rng
    for s in (-1, 1):
        wheel_spoked(h, T(-34, s * 88, 44) @ RX(90 * s), 43)
    k.sweep([(-34, -92, 44), (-34, 92, 44)], 3.2, 14, mat="Steel")
    for i in range(5):
        y = -74 + 29.6 * i
        plank(h, (-96, y + 0.5, 62), (100, y + 29.1, 68), "Wood", i, shade=g.uniform(0.85, 1))
    for s in (-1, 1):
        plank(h, (-98, s * 74 - 3, 58), (104, s * 74 + 3, 84), "Cloth" if False else "Kelp", 10 + s)
        k.sweep(curve([(60, s * 60, 60), (100, s * 58, 62), (124, s * 52, 74), (129, s * 50, 78)], 20), [3, 2.6, 3], 12, mat="Wood")
        k.sweep([(66, s * 60, 62), (74, s * 60, 0)], 3.0, 12, mat="Wood")
        for i in range(6):                                    # painted wheels of brass on the side
            k.lathe([(6, 0), (6.4, 1), (4.6, 1.6), (0, 0.8)], 24, M=T(-78 + 32 * i, s * 77.2, 72) @ RX(-90 * s), mat="Brass", lobe=lambda a, t: 1 + 0.08 * math.cos(8 * a))
    plank(h, (98, -74, 58), (104, 74, 78), "Kelp", 14)
    plank(h, (-102, -74, 58), (-96, 74, 84), "Kelp", 15)
    # oven
    h.stone((-90, -40, 68), (-34, 40, 104), 1.9, r=3, rough=0.7, bites=1.0, corners=0.8, seed=7, mat="Slate", skip=("-z",))
    u, v = grid(40, 40)
    a = v * math.pi
    P = np.stack([mix(-90, -34, u), np.cos(a) * 40, 103 + np.sin(a) * 26 + 0.8 * pn(np.stack([u * 60, a * 40, 0 * u], -1), 14, 3)], -1)
    shell(h, P, 2.5, "Slate", shade=0.92)
    for x in (-90, -34):
        k.plate([(math.cos(t) * 39, math.sin(t) * 25) for t in np.linspace(0, math.pi, 24)], 3, M=T(x, 0, 103) @ RZ(90) @ RX(90), c=0.6, mat="Slate")
    k.plate([(math.cos(t) * 17, math.sin(t) * 15) for t in np.linspace(0, math.pi, 20)] + [(-17, -12), (17, -12)], 4, M=T(-32.5, 0, 96) @ RZ(90) @ RX(90), c=0.8, mat="Steel")
    k.plate([(math.cos(t) * 12, math.sin(t) * 10) for t in np.linspace(0, math.pi, 20)] + [(-12, -8), (12, -8)], 5, M=T(-32.0, 0, 96) @ RZ(90) @ RX(90), c=0.8, mat="Amber", sh=0.8)
    k.lathe([(6, 124), (6.4, 126), (5, 128), (5, 168), (7.4, 170), (8.4, 174), (3, 180), (0, 181)], 28, (-72, 24, 0), mat="Steel", ang=45)
    for i in range(16):
        loaf(h, (-14 + 20 * (i % 5) + g.uniform(-2, 2), -52 + 27 * (i // 5) + g.uniform(-2, 2), 68), 22, 7.4, g.uniform(-20, 20) + 90 * (i % 2), "Leather" if i % 3 else "Bone", 3, i)
    k.lathe([(17, 0), (20, 4), (24, 12), (24.6, 14), (23, 14), (18, 4), (0, 2)], 40, (66, 46, 68), mat="Linen", ang=50, lobe=lambda a, t: 1 + 0.03 * math.cos(16 * a))
    for i in range(9):
        p = polar(13 if i else 0, 45 * i, 74 + (7 if i == 0 else 0))
        k.ball((11, 11, 9), (66 + p[0], 46 + p[1], p[2] + 3), 20, 12, mat="Bone", sh=0.95)
    # shade: eight gores on a leaning pole
    c = Vector((10, 0, 226))
    k.sweep([(20, 0, 66), tuple(c)], 2.4, 14, mat="Wood")
    n = 8
    u, v = grid(n * 10, 26)
    a = u * TAU
    t = np.clip(v / 0.86, 0, 1)
    gore = np.abs(np.cos(u * n * math.pi))
    rad = 100 * t * (0.93 + 0.07 * gore)
    f = np.clip((v - 0.86) / 0.14, 0, 1)
    z = 230 - 38 * t ** 1.7 - 4 * (1 - gore) * np.sin(t * math.pi * 0.8) - f * (5 + 6 * np.abs(np.sin(u * n * 3 * math.pi)))
    P = np.stack([10 + np.cos(a) * rad * 1.14, np.sin(a) * rad * 0.97, z], -1)
    shell(h, P[:-1][::-1], 0.8, stripe=[("Linen", "Leather")[((n * 10 - 1 - i) // 10) % 2] for i in range(n * 10)], wear=0.2, part=0.0, close=True)
    for i in range(n):
        q = TAU * (i + 0.0) / n
        k.sweep([(10 + math.cos(q) * 112 * s, math.sin(q) * 95 * s, 228.4 - 38 * s ** 1.7) for s in np.linspace(0.04, 0.98, 12)], 0.8, 6, mat="Wood", sh=0.8)
        k.sweep([(16, 0, 172), (10 + math.cos(q) * 56, math.sin(q) * 48, 216)], 0.7, 6, mat="Wood", sh=0.8)
    k.lathe([(4, 228), (5, 231), (2.4, 233), (3.2, 236), (0, 239.6)], 24, (10, 0, 0), mat="Brass")
    k.sweep([(46, -30, 208), (46, -30, 176)], 0.4, 5, mat="Steel")
    lantern(h, (46, -30, 158), 6.4)
    move(h, -11.5)
    h.grow = lambda P: 0.4 * (1 - sm(0, 30, P[:, 2]))


# ---------------------------------------------------------------- Trees as tall as a door

def tub(h, r=52, tall=17, seed=1, mat="Slate"):
    h.drum(lambda a, z: np.interp(z, [0, 2, tall - 4, tall - 1, tall], [r - 1, r, r, r - 1.4, r - 3]) + 0.5 * fbm(np.stack([np.cos(a) * r, np.sin(a) * r, z], -1), 14, seed)
           - np.clip(fbm(np.stack([np.cos(a) * r, np.sin(a) * r, z], -1), 12, seed + 2, 2) - 0.25, 0, 1) * 9 - 1.4 * sm(0.94, 1.0, np.abs(np.cos(a * 5))) * 1.0, 0, tall, 150, 14, mat=mat,
           top=lambda P: np.where(np.hypot(P[:, 0], P[:, 1]) < r - 7, -3.5 + 1.2 * fbm(P, 9, seed + 4), 0.5 * fbm(P, 12, seed + 5)))
    h.k.lathe([(r - 7, tall - 3), (r * 0.5, tall - 2.2), (0, tall - 1.6)], 48, mat="Silt", ang=80, sh=0.9)


def tin_trunk(h, pts, radii, seed=1, bands=3, mat="Steel"):
    line = np.array([tuple(p) for p in curve(pts, 90)])
    h.tube(line, radii, 26, mat, 0.05, 12, seed=seed, wear=0.9, ribs=5, twist=60, shade=0.85)
    for i in range(bands):
        j = int(len(line) * (i + 1) / (bands + 1.5))
        r = np.interp(j / len(line), np.linspace(0, 1, len(radii)), radii)
        way = line[j + 1] - line[j - 1]
        h.k.lathe([(r * 1.05, -2.6), (r * 1.22, -2.0), (r * 1.22, 2.0), (r * 1.05, 2.6)], 36, M=aim(way, line[j]), mat="Brass", ang=40, closed=False)
        for q in range(8):
            h.k.rivet(aim(way, line[j]) @ Vector(polar(r * 1.22, 45 * q)), aim(way, (0, 0, 0)) @ Vector(polar(1, 45 * q)), 0.9, 8)
    return line


def winding_key(h, m, s):
    k = h.k
    k.lathe([(s * 0.14, 0), (s * 0.14, s * 0.9), (s * 0.24, s * 0.95), (s * 0.24, s * 1.1), (0, s * 1.15)], 20, M=m, mat="Brass")
    for q in (-1, 1):
        k.torus(s * 0.36, s * 0.10, M=m @ T(q * s * 0.44, 0, s * 1.25) @ RX(90), seg=30, sides=10, mat="Brass")
    k.box((s * 0.9, s * 0.16, s * 0.16), M=m @ T(0, 0, s * 1.05), c=s * 0.03, mat="Brass")


def tall_pears(h):
    tub(h)
    tin_trunk(h, [(0, 0, 10), (2, 0, 60), (-1, 1, 130), (0, 0, 200), (0, 0, 250)], [11, 8, 6.5, 5.5, 3], 1, 3)
    for (z, r, count, size) in ((112, 43, 210, 17), (176, 34, 150, 15), (230, 24, 96, 13)):
        leaf_ball(h, (0, 0, z), r, count, size, squash=0.82, seed=z)
        n = {112: 8, 176: 6, 230: 4}[z]
        for i in range(n):
            a = 360 / n * i + z
            p = polar(r * 1.02, a, z - r * 0.36 + 9 * (i % 2))
            pear(h, T(*p), 4.4, "Amber" if i % 3 else "Bone", 0.85)
    h.k.lathe([(1.8, 252), (3.4, 256), (5.6, 262), (4, 268), (1.4, 273), (0, 279.6)], 28, mat="Brass", ang=60)
    winding_key(h, T(9.5, 0, 38) @ RY(90), 13)
    h.grow = lambda P: 0.5 * (1 - sm(0, 22, P[:, 2]))


def tall_spiral(h):
    """Clipped into a screw, in a square tub with brass corners."""
    k = h.k
    h.stone((-40, -40, 0), (40, 40, 44), 2.0, r=3.0, rough=0.6, bites=1.4, corners=1.2, skip=("-z",), seed=3, mat="Shell",
            carve=lambda X, N: np.where(np.abs(N[:, 2]) < 0.4, -2.4 * sm(0.5, -1.2, d_box(np.where(np.abs(N[:, 0]) > np.abs(N[:, 1]), X[:, 1], X[:, 0]), X[:, 2] - 22, 28, 12, 3)), 0))
    k.box((88, 88, 6), (0, 0, 45), c=2, mat="Slate")
    k.box((72, 72, 2), (0, 0, 48), c=0.5, mat="Silt", sh=0.8)
    for sx in (-1, 1):
        for sy in (-1, 1):
            k.ball(9, (sx * 38, sy * 38, 52), 22, 14, mat="Brass")
    tin_trunk(h, [(0, 0, 46), (0, 0, 120), (0, 0, 268)], [7, 5, 2], 2, 2)
    frames = []
    g = h.rng
    n = 1050
    for i in range(n):
        t = (i + 0.5) / n
        a = t * TAU * 4.1
        R = 46 * (1 - t) ** 0.8 + 5
        fat = 15 * (1 - t) + 6
        q = g.uniform(0, TAU)
        c = np.array([math.cos(a) * R * 0.62, math.sin(a) * R * 0.62, 66 + 196 * t])
        d = np.array([math.cos(a) * math.cos(q), math.sin(a) * math.cos(q), math.sin(q)])
        p = c + d * fat * 0.8
        frames.append(leaf_frame(p, d + np.array([-math.sin(a), math.cos(a), 0.25]) * 0.8, g.uniform(10, 15) * (1 - 0.35 * t), g.uniform(-25, 25), up=tuple(d)))
    leaves(h, frames, "Kelp", drop=False)
    t = np.linspace(0, 1, 140)
    a = t * TAU * 4.1
    R = (46 * (1 - t) ** 0.8 + 5) * 0.62
    h.tube(np.stack([np.cos(a) * R, np.sin(a) * R, 66 + 196 * t], -1), list(9.5 * (1 - np.linspace(0, 1, 12)) + 3.0), 14, "Kelp", 0.10, 9, shade=0.4, wear=0.0)
    k.lathe([(1.8, 262), (4, 266), (5.4, 271), (2, 276), (0, 279.6)], 26, mat="Brass", ang=60)
    for i in range(16):
        q = (i + 0.5) / 16
        a = q * TAU * 4.1 + 0.3
        R = (46 * (1 - q) ** 0.8 + 5) * 0.62 + (15 * (1 - q) + 6) * 1.05
        k.ball(5.4 - 2 * q, (math.cos(a) * R, math.sin(a) * R, 66 + 196 * q), 16, 10, mat="Amber" if i % 3 else "Brass", sh=0.75)


def branches(h, rng, start, way, length, r, depth, out, mat="Steel", spread=0.75, lift=0.25, seg=14, bend=0.5):
    """Forking limbs. out collects (tip, direction)."""
    n = max(5, int(length / 6))
    pts, p, d = [np.array(start, float)], np.array(start, float), nrm(way)
    drift = np.array([rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.2, 0.6)]) * bend
    for i in range(n):
        d = nrm(d + drift / n + np.array([0, 0, lift / n]))
        p = p + d * length / n
        pts.append(p)
    h.tube(np.array(pts), [r, r * 0.62], seg, mat, 0.07, 9, seed=rng.uniform(0, 99), wear=0.9, ribs=3)
    if depth == 0:
        out.append((pts[-1], d))
        return
    k = 2 if rng.random() < 0.6 else 3
    side = nrm(np.cross(d, [0.3, 0.2, 1.0]))
    other = np.cross(d, side)
    a0 = rng.uniform(0, TAU)
    for i in range(k):
        a = a0 + TAU * i / k + rng.uniform(-0.4, 0.4)
        w = d + (side * math.cos(a) + other * math.sin(a)) * spread * rng.uniform(0.7, 1.2)
        branches(h, rng, pts[-1], w, length * rng.uniform(0.62, 0.82), r * 0.64, depth - 1, out, mat, spread, lift, max(7, seg - 3), bend)
        if depth > 1 and i == 0:
            j = len(pts) // 2
            w = d + (side * math.cos(a + 2) + other * math.sin(a + 2)) * spread * 1.4
            branches(h, rng, pts[j], w, length * 0.5, r * 0.45, 0, out, mat, spread, lift, 7, bend)


def tall_bells(h):
    """Nearly bare; the last leaves are brass, and small bells hang where the others were."""
    import random
    tub(h, 50, 15, 6, "Shell")
    rng = random.Random(12)
    tin_trunk(h, [(0, 0, 8), (3, 1, 50), (-3, 0, 100), (0, 0, 142)], [12, 8.5, 7.5], 3, 2)
    tips = []
    for i in range(4):
        a = TAU * i / 4 + 0.4
        branches(h, rng, (0, 0, 138 - 9 * i), (math.cos(a) * 0.5, math.sin(a) * 0.5, 1), 56, 5.0, 2, tips, lift=0.5, spread=0.62, bend=0.6)
    fit = lambda p: np.array([max(-46, min(46, p[0])), max(-46, min(46, p[1])), min(p[2], 270)])
    frames = []
    for i, (p, d) in enumerate(tips):
        p = fit(p)
        if i % 2 == 0:
            h.k.sweep([p, p - np.array([0, 0, 6])], 0.4, 5, mat="Steel")
            bell(h, T(p[0], p[1], p[2] - 6), 4.4 + 1.4 * (i % 3), seg=26)
        for _ in range(4):
            w = d + np.array([rng.uniform(-1, 1) for _ in range(3)])
            frames.append(leaf_frame(p, w, rng.uniform(8, 13)))
    leaves(h, frames, "Brass", drop=False)
    fallen = []
    for i in range(34):
        a, q = rng.uniform(0, TAU), rng.uniform(12, 50)
        fallen.append(leaf_frame((math.cos(a) * q, math.sin(a) * q, 13.5 if q < 43 else 15.5), (math.cos(a + 2), math.sin(a + 2), 0.12), rng.uniform(8, 12)))
    leaves(h, fallen, "Brass", drop=False)
    winding_key(h, T(9, 0, 34) @ RY(90), 12)
    h.grow = lambda P: 0.5 * (1 - sm(0, 22, P[:, 2]))


# ---------------------------------------------------------------- Troughs

def trough(h, seed, fill="Silt", level=40, r=77, tall=45, studs=True):
    """A round trough of stone, hollow, its rim worn by people who sat on it."""
    def body(a, z):
        P = np.stack([np.cos(a) * r, np.sin(a) * r, z], -1)
        q = np.interp(z, [0, 4, 9, 13, 29, 34, 39, 43, 45], [r - 4, r + 0.5, r - 1, r - 7, r - 6, r - 1, r + 1.5, r + 1, r - 2])
        n = 12
        t = (a / TAU * n) % 1
        joint = sm(1.5, 0.4, np.minimum(t, 1 - t) * TAU * r / n)
        return q - 1.8 * joint + 0.5 * fbm(P, 14, seed) + 0.3 * facets(P, 9, seed + 1, 0.1, False) - np.clip(fbm(P, 15, seed + 2, 3) - 0.24, 0, 1) * 12
    h.drum(body, 0, tall, 220, 40, mat="Shell", caps=False)
    k = h.k

    def rim(U, V):
        P = np.stack([U, V], -1)
        rho, a = np.hypot(U, V), np.arctan2(V, U)
        t = (a / TAU * 12) % 1
        joint = sm(1.5, 0.4, np.minimum(t, 1 - t) * TAU * rho / 12)
        d = np.minimum(rho - (r - 13), r - 1.5 - rho)
        i = np.floor(a / TAU * 12)
        H = tall + 0.8 - 1.8 * (1 - np.sqrt(np.clip(1 - (1 - np.clip(d / 3, 0, 1)) ** 2, 0, 1))) - 1.4 * joint + 0.5 * fbm(P, 16, seed + 3) - 1.0 * np.exp(-((np.cos(a - 1) - 1) * 6) ** 2) - 6 * (1 - sm(-2.4, 0, d))
        H = np.where(rho < r - 14.5, level + 1.6 * fbm(P, 16, seed + 4, 3) + 1.0, H)
        inside = rho < r - 13.6
        return dict(h=H, mat=np.where(inside, h.slot(fill), h.slot("Shell")), part=np.where(inside, 0.0, 0.05 + 0.075 * (i + 6)), shade=np.where(inside, 0.75 + 0.2 * sm(r - 14, r - 30, rho), 1 - 0.3 * joint), keep=rho < r + 0.5)
    h.field("z", -r - 1, r + 1, -r - 1, r + 1, 1.7, rim, "Shell")
    if studs:
        for i in range(12):
            m = RZ(30 * i + 15) @ T(r - 6.5, 0, 21)
            k.plate([(math.cos(t) * 9 * (1 + 0.12 * math.cos(4 * t)), math.sin(t) * 6 * (1 + 0.12 * math.cos(4 * t))) for t in np.linspace(0, TAU, 33)[:-1]], 2.4, M=m @ RY(90) @ RZ(90), c=0.7, mat="Slate")


def low_flowers(h):
    trough(h, 1)
    n = 46
    for i in range(n):
        q = 57 * math.sqrt((i + 0.4) / n)
        x, y, _ = polar(q, 137.5 * i)
        tulip(h, (x, y, 40.5), h.rng.uniform(10, 21) * (1 - 0.35 * q / 57), ("Cloth", "Amber", "Shell", "Cloth", "Linen", "Brass")[i % 6], 4.4, 3)
    fr = []
    for i in range(190):
        q = 59 * math.sqrt((i + 0.5) / 190)
        x, y, _ = polar(q, 137.5 * i + 40)
        a = h.rng.uniform(0, TAU)
        fr.append(leaf_frame((x, y, 40.5), (math.cos(a) * 0.8, math.sin(a) * 0.8, 1), h.rng.uniform(9, 16)))
    leaves(h, fr, "Kelp", wide=0.17, curl=0.6, fold=0.4, nu=1, nv=5, drop=False)
    h.k.sweep(curve([(54, 40, 41), (63, 47, 50), (71, 52, 47), (77, 56, 36)], 14), 0.8, 7, mat="Kelp")
    h.k.lathe([(0, 0), (3.4, 1.4), (4.8, 5), (4.2, 9), (0, 6)], 18, M=T(77, 56, 37) @ RX(160), mat="Cloth")
    h.grow = lambda P: 0.55 * (1 - sm(0, 30, P[:, 2] + 9 * pn(P, 22, 3)))


def low_bench(h):
    """A round bench of slats about the stump of a tin tree that was felled; new leaves come from the cut."""
    k, g = h.k, h.rng
    for i in range(8):                                        # iron legs with curls
        m = RZ(45 * i)
        k.sweep(curve([m @ Vector(p) for p in ((76, 0, 0), (72, 0, 8), (66, 0, 22), (70, 0, 38), (74, 0, 41))], 18), 2.0, 10, mat="Steel")
        k.sweep(curve([m @ Vector(p) for p in ((36, 0, 0), (40, 0, 16), (36, 0, 40))], 12), 1.8, 10, mat="Steel")
        k.sweep([m @ Vector((34, 0, 39.6)), m @ Vector((77, 0, 39.6))], 1.8, 10, mat="Steel")
        scroll_iron(h, m @ T(55, 0, 30), 6, t=0.9)
        k.sweep(curve([m @ Vector(p) for p in ((36, 0, 40), (31, 0, 54), (28, 0, 68))], 10), 1.6, 9, mat="Steel")
    n = 128
    for j, r in enumerate((41, 49, 57, 65, 73)):              # slats, sawn in eighths
        for i in range(8):
            if (i, j) in ((2, 3), (6, 1)):
                continue
            a = np.linspace(TAU * i / 8 + 0.012, TAU * (i + 1) / 8 - 0.012, 30)
            path = np.stack([np.cos(a) * r, np.sin(a) * r, 43 + 0 * a + 0.4 * g.uniform(-1, 1)], -1)
            k.sweep([tuple(p) for p in path], 1.0, section=[(-1.6, -3.3), (1.2, -3.3), (1.7, -2.8), (1.7, 2.8), (1.2, 3.3), (-1.6, 3.3)], mat="Wood", ang=35, sh=g.uniform(0.8, 1.0))
    for z, r in ((56, 31.6), (66, 29.6)):
        a = np.linspace(0, TAU, 97)
        k.sweep([(math.cos(q) * r, math.sin(q) * r, z) for q in a], 1.0, section=[(-3, -1.2), (3, -1.2), (3, 1.2), (-3, 1.2)], mat="Wood", ang=35)

    def stump(a, z):
        P = np.stack([np.cos(a) * 20, np.sin(a) * 20, z], -1)
        return np.interp(z, [0, 4, 14, 40, 52], [27, 24, 18, 15.5, 16]) * (1 + 0.10 * np.cos(a * 5 + 1) * sm(26, 2, z)) + 1.0 * fbm(P * np.array([1, 1, 0.3]), 8, 4) + 0.5 * np.abs(np.sin(a * 11))
    h.drum(stump, 0, 52, 130, 50, mat="Steel", top=lambda P: 1.4 * np.sin(np.hypot(P[:, 0], P[:, 1]) * 1.6) * 0.5 + 1.5 * fbm(P, 8, 3))
    k.torus(17.2, 1.3, (0, 0, 44), seg=48, sides=8, mat="Brass")
    frames = []
    for i in range(6):
        a = i * 1.05
        q = [(math.cos(a) * 9, math.sin(a) * 9, 48), (math.cos(a) * 13, math.sin(a) * 13, 53), (math.cos(a) * 15, math.sin(a) * 15, 58)]
        k.sweep(curve(q, 8), 0.7, 6, mat="Kelp")
        for p in q[1:]:
            for _ in range(3):
                frames.append(leaf_frame(p, (g.uniform(-1, 1), g.uniform(-1, 1), 0.7), g.uniform(7, 12)))
    leaves(h, frames, "Kelp", drop=False)
    u, v = grid(18, 12)                                       # a newspaper left open
    P = np.stack([-60 + (u - 0.5) * 30, 14 + (v - 0.5) * 22, 46 + 2.4 * np.abs(np.sin(u * TAU)) + 0.6 * pn(np.stack([u * 30, v * 22, 0 * u], -1), 7, 3)], -1)
    shell(h, P, 0.5, "Paper", shade=np.where((np.abs((v * 9) % 1 - 0.5) < 0.2) & (np.abs(u % 0.5 - 0.25) < 0.19), 0.45, 0.97), wear=0.1)


def low_lilies(h):
    """The trough holds water here: lily leaves of tin, a spout like a fish."""
    trough(h, 5, "Silt", 34)
    k, g = h.k, h.rng
    k.lathe([(63, 39.4), (30, 39.7), (0, 39.8)], 72, mat="Water", ang=80, wear=0.0)
    spots = []
    for i in range(60):
        r = g.uniform(6, 13)
        a, q = g.uniform(0, TAU), 54 * math.sqrt(g.random())
        x, y = math.cos(a) * q, math.sin(a) * q
        if math.hypot(x, y) + r > 62 or math.hypot(x, y) < 16 or any(math.hypot(x - a_, y - b_) < (r + c_) * 0.86 for a_, b_, c_ in spots):
            continue
        spots.append((x, y, r))
        u, v = grid(40, 7)
        t = u * (TAU - 0.5) + g.uniform(0, 6)
        rr = v * r * (1 + 0.03 * np.sin(t * 5))
        P = np.stack([x + np.cos(t) * rr, y + np.sin(t) * rr, 40.3 + 1.7 * v ** 6 + 0.35 * np.abs(np.sin(t * 5)) * v], -1)
        shell(h, P[::-1], 0.6, "Kelp", shade=0.8 + 0.2 * v, wear=0.9)
    for x, y, r in spots[::3]:
        for ring_, size, up in ((8, 7.5, 0.35), (6, 6.0, 0.9), (4, 4.6, 1.8)):
            leaves(h, [leaf_frame((x, y, 41.2), (math.cos(TAU * q / ring_ + up), math.sin(TAU * q / ring_ + up), up), size) for q in range(ring_)], "Shell", wide=0.32, curl=-0.4, fold=-0.3, drop=False)
        k.ball(2.6, (x, y, 44), 12, 8, mat="Amber")
    k.lathe([(9, 34), (10, 38), (7, 42), (5, 46), (6, 48), (4, 50)], 32, mat="Slate", ang=50)
    body = curve([(0, 0, 48), (3, 0, 55), (-1, 0, 61), (4, 0, 66)], 40)
    h.tube(np.array([tuple(p) for p in body]), [6.0, 6.6, 5.0, 3.4], 26, "Brass", 0.04, 4, wear=0.9)
    fr = [leaf_frame((0, s * 4.6, 55), (-0.6, s, 0.4), 9) for s in (-1, 1)] + [leaf_frame((-3, 0, 57), (-1, 0, 0.8), 9), leaf_frame((-2.4, 0, 62), (-1, 0, 0.5), 7)]
    leaves(h, fr, "Brass", wide=0.4, drop=False)
    k.sweep(curve([(6, 0, 66), (13, 0, 66.5), (19, 0, 55), (21, 0, 40)], 18), [1.2, 1.0, 1.5], 10, mat="Water")
    h.grow = lambda P: 0.7 * (1 - sm(0, 46, P[:, 2] + 9 * pn(P, 22, 5)))


# ---------------------------------------------------------------- Dropped on the way to the boats

def letter(h, x, y, z, w=14, hh=20, turn=0.0, seed=1, seal=True, tone=0.95):
    u, v = grid(10, 12)
    a, b = (u - 0.5) * w, (v - 0.5) * hh
    c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
    lift = 0.9 * np.clip(pn(np.stack([a, b, 0 * a + seed * 7], -1), 9, seed) + 0.25, 0, 1) * 2 + 2.2 * np.clip(u + v - 1.55, 0, 1) * 2
    line = (np.abs((v * 9) % 1 - 0.5) < 0.18) & (np.abs(u - 0.45) < 0.32 - 0.06 * (np.floor(v * 9) % 3)) & (v > 0.2)
    shell(h, np.stack([x + a * c - b * s, y + a * s + b * c, z + 0.4 + lift], -1), 0.35, "Paper", shade=np.where(line, 0.42, tone), wear=0.1)
    if seal:
        h.k.lathe([(2.0, 0), (1.9, 0.9), (1.3, 1.3), (0, 1.2)], 14, (x + 3 * s, y - 3 * c, z + 1.0), mat="Cloth", lobe=lambda a, t: 1 + 0.06 * math.cos(5 * a))


def clutter_basket(h):
    from art4b_town_hd_walls import hat
    k, g = h.k, h.rng
    m = T(-18, 10, 13.6) @ RZ(28) @ RX(80) @ SC(0.76)
    M = np.array(m)

    def weave(rows, seg=72):                                  # wicker: strands over and under
        u, v = grid(seg, rows * 4)
        a = u * TAU
        z = v * 32 - 16
        r = np.interp(z, [-16, -10, 6, 14, 16], [12.6, 14.2, 16.4, 18.6, 19.4])
        row = np.floor(v * rows * 0.999)
        r = r + 0.75 * np.sin(a * 18 + row * math.pi) + 0.5 * np.sin(v * rows * TAU)
        P = np.stack([np.cos(a) * r, np.sin(a) * r, z], -1)
        shell(h, P[:-1] @ M[:3, :3].T + M[:3, 3], 1.4, "Leather", shade=0.78 + 0.22 * np.abs(np.sin(v * rows * math.pi)), close=True, wear=0.9)
    weave(11)
    k.lathe([(0, -16.4), (12.6, -16.4), (12.6, -14.6), (0, -14.6)], 32, M=m, mat="Leather", sh=0.7)
    for off in (0, math.pi):
        k.sweep([m @ Vector((math.cos(t) * 19.4, math.sin(t) * 19.6, 16.4 + 0.8 * math.sin(t * 14 + off))) for t in np.linspace(0, TAU, 90)], 1.0, 7, mat="Leather")
    k.sweep(curve([m @ Vector(p) for p in ((-19.4, 0, 12), (-16, 0, 30), (0, 0, 38), (16, 0, 30), (19.4, 0, 12))], 30), 1.3, 9, mat="Leather")
    for i, (x, y) in enumerate(((14, -4), (25, -20), (4, -27), (35, 2), (-7, -41), (45, -34), (8, -12))):
        pear(h, T(x, y, 5.0) @ RZ(70 * i) @ RX(84), 5.2, "Amber" if i % 3 else "Kelp", 0.85)
    hat(h, (29, 35, 1.8), 2, "Linen", 13.5, 20)
    for i in range(9):
        x, y, _ = polar(g.uniform(28, 50), 40 * i + 100)
        letter(h, x, y, 0.2 * (i % 3), 13, 19, g.uniform(0, 360), i, i % 2 == 0, g.uniform(0.82, 1))
    # a ribbon along the ground
    t = np.linspace(0, 1, 70)
    u = np.linspace(-1, 1, 4)
    line = np.array([tuple(p) for p in curve([(-54, -18, 0), (-34, -34, 0), (-46, -48, 0), (-20, -55, 0), (6, -52, 0)], 70)])
    tw = np.sin(t * 13)
    P = np.stack([line[:, 0][:, None] + 0 * u, line[:, 1][:, None] + u * 1.7 * np.cos(tw)[:, None], 1.4 + 0.6 * np.sin(t * 17)[:, None] + u * 1.4 * np.sin(tw)[:, None] + 1.0], -1)
    shell(h, P, 0.3, "Cloth", wear=0.1)
    k.box((3, 4, 2), (58, -54, 1), c=0.6, mat="Brass")
    k.box((4, 3, 2), (-58, 57, 1), c=0.6, mat="Brass")


def clutter_case(h):
    """A suitcase that burst: shirts, a travelling clock, one glove."""
    k, g = h.k, h.rng
    m = T(13, 6, 0) @ RZ(14) @ SC(0.84)
    # lower half, open upwards
    for s, box_ in ((1, ((-24, -34, 0), (24, 34, 2))), (1, ((-24, -34, 0), (24, -31, 13))), (1, ((-24, 31, 0), (24, 34, 13))), (1, ((-24, -34, 0), (-21.5, 34, 13))), (1, ((21.5, -34, 0), (24, 34, 13)))):
        plank(h, *box_, "Leather", g.uniform(1, 90), M=m, grain=0.15, r=0.8, res=2.0)
    lid = m @ T(-25, 0, 2.4) @ RZ(4) @ RY(-178)
    for box_ in (((0, -34, 0), (48, 34, 2)), ((0, -34, 0), (48, -31, 9)), ((0, 31, 0), (48, 34, 9)), ((45.5, -34, 0), (48, 34, 9))):
        plank(h, *box_, "Leather", g.uniform(1, 90), M=lid @ RX(180) @ T(0, 0, -2.4), grain=0.15, r=0.8, res=2.0)
    for y in (-20, 20):
        k.sweep([m @ Vector(p) for p in ((24.8, y, 2), (24.8, y, 12.6))], 1.0, section=[(-0.6, -2.6), (0.6, -2.6), (0.6, 2.6), (-0.6, 2.6)], up=(0, 1, 0), mat="Cloth")
        k.box((2.4, 6, 5), M=m @ T(25, y, 10), c=0.6, mat="Brass")
    for sx in (-1, 1):
        for sy in (-1, 1):
            k.ball((7, 7, 6), m @ Vector((sx * 22.4, sy * 32.4, 3)), 14, 8, mat="Brass")

    def heap(cx, cy, z, w, d, tall, mat, seed, M_):
        u, v = grid(40, 40)
        x, y = (u - 0.5) * w, (v - 0.5) * d
        e = np.minimum(np.minimum(u, 1 - u) * w, np.minimum(v, 1 - v) * d)
        q = np.stack([x, y, 0 * x + seed * 9], -1)
        q2 = q + 5 * np.stack([pn(q, 13, seed + 11), pn(q, 13, seed + 12), 0 * x], -1)
        fold = np.clip(1 - np.abs(pn(q2 * np.array([1, 0.45, 1]), 9, seed)) * 3.0, 0, 1) ** 2
        zz = tall * sm(0, 7, e) * (0.62 + 0.30 * pn(q, 15, seed + 3)) + 1.7 * fold * sm(0, 4, e) + 0.8
        P = np.stack([cx + x + 3 * pn(q, 16, seed + 5), cy + y + 3 * pn(q, 16, seed + 7), z + zz], -1)
        Q = np.array(M_)
        shell(h, P @ Q[:3, :3].T + Q[:3, 3], 0.8, mat, shade=0.82 + 0.18 * fold, wear=0.2)
    heap(-4, -14, 3, 32, 34, 13, "Linen", 1, m)
    heap(5, 14, 3, 32, 34, 15, "Kelp", 2, m)
    heap(18, -4, 8, 34, 30, 7, "Shell", 3, m)
    heap(38, -38, 0, 32, 24, 5, "Linen", 5, Matrix.Identity(4))
    heap(-28, 42, 0, 30, 24, 4.4, "Cloth", 6, RZ(20))
    clock_face(h, T(46, 24, 3.4) @ RX(-8) @ RY(10), 9, 5.25, deep=0.24)
    for i in range(5):                                        # a glove
        k.sweep(curve([(44, -4, 1.6), (50 + 3 * math.cos(i - 2), -4 + 2.2 * (i - 2), 2.4), (56 - abs(i - 2) * 1.2, -4 + 3.4 * (i - 2), 1.4)], 8), [1.8, 1.3, 1.1], 9, mat="Leather")
    k.ball((12, 10, 4.4), (43, -4, 2.2), 16, 10, mat="Leather")
    for i in range(6):
        letter(h, g.uniform(-52, 0), g.uniform(-52, -40) if i % 2 else g.uniform(44, 54), 0.2, 12, 17, g.uniform(0, 360), 20 + i, False)
    k.box((3, 4, 2), (58, -57, 1), c=0.6, mat="Brass")
    k.box((4, 3, 2), (-58, 57, 1), c=0.6, mat="Brass")


def clutter_horse(h):
    """A toy horse of tin on wheels, half taken apart; the tools beside it, the spring out."""
    k, g = h.k, h.rng
    m = T(-12, 8, 0) @ RZ(-32)
    plank(h, (-26, -9, 6), (26, 9, 9.4), "Wood", 4, M=m)
    for x in (-18, 18):
        for s in (-1, 1):
            if (x, s) == (18, 1):
                continue
            wheel_spoked(h, m @ T(x, s * 11.5, 6.2) @ RX(90 * s) @ SC(0.145), 43, "Cloth")

    def horse(inner):
        at = lambda *p: np.array([tuple(q) for q in curve(p, 26)])
        inner.tube(at((-15, 0, 20), (-4, 0, 21), (10, 0, 21)), [4.6, 6.4, 6.0, 5.0], 20, rough=0.02)
        inner.tube(at((9, 0, 21), (14, 0, 25), (17.5, 0, 28.5)), [5.2, 3.6, 2.8], 18, rough=0.02)
        inner.tube(at((15.5, 0, 28.4), (20, 0, 27), (24.4, 0, 24.4)), [3.0, 2.7, 1.9], 16, rough=0.02)
        for x, s in ((-12, 1), (-12, -1), (10, 1), (10, -1)):
            inner.tube(at((x, s * 3.4, 18), (x + 1.4 * s, s * 3.6, 13), (x, s * 3.6, 9.2)), [3.4, 1.9, 1.7], 14, rough=0.02)
        for s in (-1, 1):
            inner.tube(at((15.8, s * 1.5, 29), (16.4, s * 2, 29.8)), [1.1, 0.4], 8, rough=0)
    M = np.array(m)
    h.fused(horse, 0.8, "Shell", 2, bend=lambda V: V, M=m, wear=0.9)
    for q in np.linspace(0, 1, 10):                           # mane and tail
        p = Vector((lerp(9.5, 16, q), 0, lerp(25.5, 29.4, q)))
        leaves(h, [leaf_frame(m @ p, m.to_3x3() @ Vector((-1, g.uniform(-0.6, 0.6), 0.2)), 6.5)], "Leather", drop=False)
    leaves(h, [leaf_frame(m @ Vector((-19, 0, 21)), m.to_3x3() @ Vector((-1, g.uniform(-0.35, 0.35), -0.5 + 0.2 * q)), 13) for q in range(6)], "Leather", wide=0.16, drop=False)
    k.lathe([(5.8, -4), (6.6, -3), (6.6, 3), (5.8, 4)], 28, M=m @ T(-2, 0, 21.2) @ RY(90), mat="Cloth", closed=False)
    winding_key(h, m @ T(-4, -6, 21) @ RX(90), 5.4)
    k.ball(1.1, m @ Vector((19.6, -2.6, 28)), 10, 7, mat="Ink")
    # the spring that came out
    t = np.linspace(0, 1, 160)
    a = t * TAU * 5.5
    r = 2 + 11 * t
    P = np.stack([(30 + np.cos(a) * r)[:, None] + 0 * np.zeros(4), (24 + np.sin(a) * r)[:, None] + 0 * np.zeros(4), (0.6 + 5 * (1 - t) ** 2)[:, None] + np.linspace(0, 3.4, 4)], -1)
    shell(h, P, 0.45, "Steel", wear=0.9)
    parts.gear(h, T(40, -16, 1.6), 9, 16, 2.4, "Brass", 5)
    parts.gear(h, T(27, -6, 3.0) @ RX(12), 6, 12, 2.0, "Steel", 4)
    k.lathe([(5, 0), (5.6, 1), (5.6, 6), (5, 7), (0, 7)], 26, (50, 48, 0), mat="Brass")
    wheel_spoked(h, T(8, -38, 1) @ SC(0.145), 43, "Cloth")
    for i, (x, y, turn) in enumerate(((-30, -40, 30), (2, 50, -14), (46, 10, 70))):       # driver, pliers, hammer
        q = T(x, y, 2.2) @ RZ(turn)
        k.lathe([(1.6, -11), (2.3, -9), (1.7, -4), (2.2, 0), (1.2, 1.4)], 16, M=q @ RY(90), mat="Wood")
        k.sweep([q @ Vector((1, 0, 0)), q @ Vector((13, 0, 0))], 0.7, 8, mat="Steel")
        if i == 1:
            k.box((5, 14, 4.4), M=q @ T(14, 0, 0), c=0.9, mat="Steel")
        elif i == 2:
            k.torus(3, 1.0, M=q @ T(15, 0, 0), seg=18, sides=8, mat="Steel")
    for i in range(14):
        x, y = g.uniform(-52, 54), g.uniform(-54, 54)
        k.lathe([(1.4, 0), (1.4, 0.8), (0.6, 1), (0.6, 2.4), (0, 2.6)], 8, (x, y, 0), mat="Brass")
    u, v = grid(36, 30)                                       # an oily cloth under it all
    x, y = (u - 0.5) * 74, (v - 0.5) * 52
    q = np.stack([x, y, 0 * x], -1)
    c, s = math.cos(0.3), math.sin(0.3)
    shell(h, np.stack([10 + x * c - y * s + 4 * pn(q, 24, 3), 4 + x * s + y * c + 4 * pn(q, 24, 5), 0.6 + 1.2 * np.abs(pn(q, 13, 7))], -1), 0.5, "Linen", shade=0.85, wear=0.1)
    k.box((3, 4, 2), (58, -57, 1), c=0.6, mat="Brass")
    k.box((4, 3, 2), (-58, 57, 1), c=0.6, mat="Brass")


# ---------------------------------------------------------------- Breakables

def hat_box(h, x, y, z, r, t, mat, band="Cloth", ribbon="Linen", lid=True, seed=1, stripe=None):
    k = h.k
    n = 96

    def side(a, q):
        P = np.stack([np.cos(a) * r, np.sin(a) * r, q], -1)
        dent = -2.6 * np.exp(-(((a - seed) % TAU - 2) / 0.35) ** 2 - ((q - z - t * 0.5) / 5) ** 2)
        return r - 1.2 + 0.3 * pn(P, 9, seed) + dent
    h.drum(side, z, z + t - 5, n, 14, (x, y), mat=mat)
    if stripe:
        for i in range(0, 24, 2):
            a = np.linspace(TAU * i / 24, TAU * (i + 1) / 24, 5)
            u, v = np.meshgrid(a, np.linspace(z + 0.6, z + t - 6, 5), indexing="ij")
            shell(h, np.stack([x + np.cos(u) * (r - 0.7), y + np.sin(u) * (r - 0.7), v], -1), 0.4, stripe, wear=0.1)
    if lid:
        k.lathe([(r - 0.4, 0), (r + 0.6, 0), (r + 0.7, 5.6), (r - 0.4, 6.8), (r * 0.6, 7.2), (0, 7.3)], n, (x, y, z + t - 6.4), mat=mat, ang=40)
        k.lathe([(r + 0.9, 0.8), (r + 1.2, 1.4), (r + 1.2, 3.6), (r + 0.9, 4.2)], n, (x, y, z + t - 6.4), mat=band, closed=False, ang=40)


def bow(h, at, s, mat="Linen", turn=0.0):
    m = T(*at) @ RZ(turn)
    M = np.array(m)
    for q in (-1, 1):
        u, v = grid(26, 5)
        a = u * TAU
        P = np.stack([q * (s * 0.55 - s * 0.55 * np.cos(a)), (v - 0.5) * s * 0.55 * (0.45 + 0.55 * np.sin(a / 2)), s * 0.30 * np.sin(a) * 0.9 + s * 0.30], -1)
        shell(h, P @ M[:3, :3].T + M[:3, 3], 0.35, mat, wear=0.1)
        u, v = grid(12, 4)
        P = np.stack([q * u * s * 0.75, (v - 0.5) * s * 0.42 + u * s * 0.5, s * 0.18 * np.sin(u * 5) + 0.5], -1)
        shell(h, P @ M[:3, :3].T + M[:3, 3], 0.35, mat, wear=0.1)
    h.k.ball((s * 0.3, s * 0.36, s * 0.3), M=m @ T(0, 0, s * 0.26), seg=14, rows=8, mat=mat)


def break_hats(h):
    k = h.k
    z = 0.4
    for i, (r, t, mat, band, stripe) in enumerate(((38, 26, "Paper", "Kelp", "Kelp"), (33, 20, "Cloth", "Linen", None), (35, 14, "Linen", "Leather", None))):
        x, y = (0, 0) if i == 0 else (h.rng.uniform(-2.4, 2.4), h.rng.uniform(-2.4, 2.4))
        hat_box(h, x, y, z, r, t, mat, band, seed=i + 1, stripe=stripe)
        for a in ((20, 110) if i < 2 else (55,)):             # ribbon over the box
            c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
            line = [(x + c * (r + 1.3), y + s * (r + 1.3), z + 0.5), (x + c * (r + 1.4), y + s * (r + 1.4), z + t), (x + c * (r - 1), y + s * (r - 1), z + t + 1.3), (x, y, z + t + 1.5), (x - c * (r - 1), y - s * (r - 1), z + t + 1.3), (x - c * (r + 1.4), y - s * (r + 1.4), z + t), (x - c * (r + 1.3), y - s * (r + 1.3), z + 0.5)]
            k.sweep(line, 1.0, section=[(-2.4, -0.25), (2.4, -0.25), (2.4, 0.25), (-2.4, 0.25)], up=(-s, c, 0), mat="Linen" if i == 1 else "Cloth", ang=30)
        z += t + 1.0
    x, y = 2, -3
    hat_box(h, x, y, z, 24, 15, "Paper", "Cloth", lid=False, seed=6, stripe="Kelp")
    k.lathe([(22, z + 9), (12, z + 11), (0, z + 11.6)], 40, (x, y, 0), mat="Amber", ang=80, sh=0.85)
    lid = T(x + 4, y, z + 13.0) @ RY(11)
    k.lathe([(24.4, 0), (25.4, 0), (25.5, 5), (24.4, 6), (14, 6.4), (0, 6.5)], 80, M=lid, mat="Paper", ang=40)
    k.lathe([(25.7, 0.8), (26, 1.4), (26, 3.6), (25.7, 4.2)], 80, M=lid, mat="Cloth", ang=40)
    bow(h, lid @ Vector((0, 0, 6.6)), 8, "Linen", 30)


def break_milk(h):
    """Three milk cans, a crate of bottles, straw."""
    k, g = h.k, h.rng

    def can(m, s, mat="Steel", lid=True):
        k.lathe([(0, 0), (13, 0), (14, 1.4), (13.6, 3), (14, 4), (14, 30), (14.6, 31), (14, 32), (13, 36), (8.6, 44), (8, 47), (8.6, 50), (10.4, 53), (9.6, 53.4), (7.6, 50), (0, 49)], 48, M=m @ SC(s), mat=mat, ang=40)
        if lid:
            k.lathe([(8, 51), (9.4, 53.4), (9.4, 55), (7.4, 56.2), (3, 56.8), (2.4, 60), (3.8, 61.6), (2.6, 63), (0, 63.4)], 40, M=m @ SC(s), mat=mat, ang=40)
        for q in (-1, 1):
            k.sweep(curve([m @ Vector((q * 12 * s, 0, 36 * s)), m @ Vector((q * 19 * s, 0, 40 * s)), m @ Vector((q * 18 * s, 0, 48 * s)), m @ Vector((q * 9 * s, 0, 48 * s))], 14), 1.3 * s, 9, mat=mat)
        for z in (9, 27):
            k.torus(14.1 * s, 0.7 * s, M=m @ T(0, 0, z * s), seg=48, sides=6, mat="Brass")
    can(T(-15, -14, 0), 1.36)
    can(T(19, -21, 0) @ RZ(50), 1.0)
    can(T(-18, 21, 0) @ RZ(110), 1.05, "Shell")
    m = T(18, 17, 0) @ RZ(-10)
    for zz in (2, 11, 20):
        for s in (-1, 1):
            plank(h, (-17, s * 15 - 1.2, zz), (17, s * 15 + 1.2, zz + 6.6), "Wood", zz + s, M=m, res=1.7, bites=1)
            plank(h, (s * 16 - 1.2, -15, zz), (s * 16 + 1.2, 15, zz + 6.6), "Wood", zz + s + 40, M=m, res=1.7, bites=1)
    for sx in (-1, 1):
        for sy in (-1, 1):
            plank(h, (sx * 14.4 - 2, sy * 13.4 - 2, 0), (sx * 14.4 + 2, sy * 13.4 + 2, 28), "Wood", sx + sy * 3 + 90, M=m, res=1.7)
    plank(h, (-15, -14, 1), (15, 14, 4), "Wood", 97, M=m)
    for i in range(3):
        for j in range(3):
            k.lathe([(3.9, 0), (4.3, 1), (4.3, 15), (2, 22), (1.7, 27), (2.2, 28), (0, 28)], 20, M=m @ T(-9 + 9 * i, -8.6 + 8.6 * j, 4.5), mat=("Linen", "Glass", "Linen", "Amber")[(i * 2 + j) % 4], ang=60)
            k.lathe([(2.2, 0), (2.2, 1.6), (0, 2)], 14, M=m @ T(-9 + 9 * i, -8.6 + 8.6 * j, 32), mat="Brass")
    fr = [leaf_frame(m @ Vector((g.uniform(-14, 14), g.uniform(-13, 13), g.uniform(18, 25))), (g.uniform(-1, 1), g.uniform(-1, 1), g.uniform(0, 0.8)), g.uniform(8, 15)) for _ in range(70)]
    leaves(h, fr, "Linen", wide=0.05, curl=0.3, nu=1, nv=4)
    k.box((78, 3, 1.2), (0, 0, 0.7), c=0.2, mat="Wood")
    k.box((3, 78, 1.2), (0, 0, 0.7), c=0.2, mat="Wood")
    k.box((1.2, 1.2, 1.2), (0, 0, 89), c=0.2, mat="Brass") if False else None


def parcel(h, m, sx, sy, sz, mat, seed, string="Cloth"):
    def sag(X, N):
        return 0.8 * pn(X, 13, seed) + 0.5 * np.abs(pn(X, 5, seed + 2)) - 0.9 * sm(1.6, 0.2, np.abs(X[:, 0])) * (np.abs(N[:, 1]) + np.abs(N[:, 2]) > 0.5) - 0.9 * sm(1.6, 0.2, np.abs(X[:, 1])) * (np.abs(N[:, 0]) + np.abs(N[:, 2]) > 0.5)
    h.stone((-sx / 2, -sy / 2, 0), (sx / 2, sy / 2, sz), 1.3, r=2.0, rough=0.0, bites=0, corners=0, split=0, skip=(), seed=seed, mat=mat, carve=sag, crack=0, M=m)
    k = h.k
    for a in (0, 90):
        q = m @ RZ(a)
        w = (sx if a == 0 else sy) / 2 + 0.2
        k.sweep([q @ Vector(p) for p in ((w, 0, 0.4), (w, 0, sz + 0.3), (0, 0, sz + 0.5), (-w, 0, sz + 0.3), (-w, 0, 0.4))], 0.55, 7, mat=string)
    for q in (-1, 1):
        k.torus(2.6, 0.45, M=m @ T(q * 2.6, 0, sz + 1.6) @ RX(70), seg=18, sides=6, mat=string)


def break_parcels(h):
    g = h.rng
    for i, (x, y, z, sx, sy, sz, a, mat) in enumerate(((-14, -4, 0, 44, 60, 26, 4, "Paper"), (23, 8, 0, 26, 40, 22, -8, "Leather"), (-10, 6, 27.4, 40, 42, 21, 22, "Linen"), (18, 6, 23, 24, 30, 14, -20, "Paper"), (-8, 2, 49.4, 30, 26, 17, -14, "Paper"), (-2, -22, 27, 22, 14, 10, 30, "Kelp"), (-6, 2, 67.6, 18, 20, 12, 34, "Leather"))):
        parcel(h, T(x, y, z) @ RZ(a), sx, sy, sz, mat, i * 3 + 1, "Cloth" if i % 2 else "Linen")
    k = h.k
    for i, (x, y, z, a) in enumerate(((-24, -22, 27.6, 14), (18, -2, 38.0, -20), (-6, 6, 80.6, 34))):     # labels with a stamp and a lit seal
        m = T(x, y, z) @ RZ(a)
        k.box((9, 7, 0.4), M=m, c=0.1, mat="Shell")
        k.lathe([(1.6, 0), (1.4, 0.7), (0, 0.9)], 14, M=m @ T(2.4, 1, 0.2), mat="Amber" if i == 2 else "Cloth")
    lay = T(26, -24, 0) @ RZ(35)                              # a roll that leans
    h.tube(np.array([[24, -26, 1], [18, -21, 30], [12, -17, 58]]), 4.6, 26, "Paper", 0.02, 9)
    k.torus(4.8, 0.5, M=aim((-6, 5, 28), (18, -21.2, 30)), seg=24, sides=6, mat="Cloth")
    k.torus(4.8, 0.5, M=aim((-6, 5, 28), (14.4, -18.4, 47)), seg=24, sides=6, mat="Cloth")
    bow(h, (-6, 2, 80.4), 9, "Cloth", 40)
    del lay
    k.box((78, 2, 0.8), (0, 0, 0.4), c=0.1, mat="Leather")


PIECES = {
    "SM_Town_Pillar_HD": (kiosk, 4800, 1024),
    "SM_Town_Pillar_HD2": (clock_pillar, 4800, 1024),
    "SM_Town_Pillar_HD3": (vine_pillar, 6400, 1024),
    "SM_Town_Light_HD": (light_crooked, 3400, 512),
    "SM_Town_Light_HD2": (light_basket, 4600, 512),
    "SM_Town_Light_HD3": (light_mended, 3800, 512),
    "SM_Town_Big_HD": (stall_fruit, 7800, 1024),
    "SM_Town_Big_HD2": (stall_kettles, 7800, 1024),
    "SM_Town_Big_HD3": (baker_cart, 7800, 1024),
    "SM_Town_Tall_HD": (tall_pears, 7000, 1024),
    "SM_Town_Tall_HD2": (tall_spiral, 7000, 1024),
    "SM_Town_Tall_HD3": (tall_bells, 5200, 1024),
    "SM_Town_Low_HD": (low_flowers, 6000, 1024),
    "SM_Town_Low_HD2": (low_bench, 5400, 1024),
    "SM_Town_Low_HD3": (low_lilies, 5000, 1024),
    "SM_Town_Clutter_HD": (clutter_basket, 3400, 512),
    "SM_Town_Clutter_HD2": (clutter_case, 3400, 512),
    "SM_Town_Clutter_HD3": (clutter_horse, 3800, 512),
    "SM_Town_Breakable_HD": (break_hats, 3000, 512),
    "SM_Town_Breakable_HD2": (break_milk, 4200, 512),
    "SM_Town_Breakable_HD3": (break_parcels, 2800, 512),
}
