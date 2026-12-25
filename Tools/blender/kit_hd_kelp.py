"""The Kelp Gardens in detail: broken basalt columns, moss, and kelp as thick as an arm.

Where walls meet (y = -200, 200) there is always a joint between two columns; nothing passes it.
"""
import math

import numpy as np

import kit_hd_core as hc
import kit_hd_halls as halls
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar
from kit_hd_core import cells, cracks, d_box, d_disc, facets, fbm, mix, pn, ridge, sm, terraces


def six(a, spin=0.0, soft=0.06):
    """Radius of a hexagon with slightly round corners, 1 at the corners."""
    t = (a - spin) % (math.pi / 3) - math.pi / 6
    return math.cos(math.pi / 6) / np.cos(t) * (1 - soft * sm(0.36, 0.52, np.abs(t)))


def basalt(h, x, y, r, z0, z1, seed, mat="Basalt", spin=0.0, joints=True, seg=66, res=2.4, rough=1.0, lean=(0, 0), cover=0.0, shade=1.0, sides=1.0):
    """A column that cooled in six sides, cracked across, its top a shallow dish."""
    rng = np.random.default_rng(int(seed * 13) + 1)
    side = 1 + rng.uniform(-0.07, 0.07, 7) * sides
    cuts, z = [], z0
    while joints and z1 - z > 74:
        z += rng.uniform(34, 70)
        cuts.append((z, rng.uniform(-1.2, 1.2), rng.uniform(0, 6)))
    rows = max(3, int((z1 - z0) / res))

    def radius(a, zz):
        P = np.stack([x + np.cos(a) * r, y + np.sin(a) * r, zz], -1)
        k = np.interp(((a - spin) % hc.TAU) / hc.TAU * 6, np.arange(7), np.append(side[:6], side[0]))
        R = r * six(a, spin) * k
        for c, off, p in cuts:
            line = c + 1.6 * np.sin(a + p) + 1.0 * pn(P, 14, seed + p)
            R = R + np.where(zz > line, off, 0) - 2.4 * sm(2.0, 0.3, np.abs(zz - line))
        bite = np.clip(fbm(P, 24, seed + 3, 3) - 0.06, 0, 1) * 9 + np.clip(fbm(P, 9, seed + 4, 2) - 0.2, 0, 1) * 5
        edge = sm(8, 0, z1 - zz) * (1.2 + 2.0 * np.clip(pn(P, 12, seed + 5), 0, 1))
        return R - (bite * sm(0, 60, zz - z0 + 40) + edge) * rough + (0.5 * fbm(P, 11, seed + 6) + 0.6 * facets(np.stack([a * r, zz], -1), 13, seed + 7, 0.08)) * rough
    h.drum(radius, z0, z1, seg, rows, (x, y), mat, None, shade * rng.uniform(0.86, 1.0), cover, bend=(lambda P: P + np.stack([(P[:, 2] - z0) * lean[0], (P[:, 2] - z0) * lean[1], 0 * P[:, 2]], -1)) if any(lean) else None,
           top=lambda P: -1.6 * np.clip(1 - np.hypot(P[:, 0] - x, P[:, 1] - y) / r, 0, 1) + 0.8 * fbm(P, 9, seed + 9) + 0.5 * facets(P, 11, seed + 10, 0.12))


def rank(h, seed, tops, depth=None, x=5.0, w=40.0, r=21.6, mat="Basalt", rows=True):
    """Ten columns side by side. tops: height of each. depth: how far each stands back."""
    rng = np.random.default_rng(seed)
    for i, top in enumerate(tops):
        y = -200 + w * (i + 0.5)
        back = (depth[i] if depth else 0) + rng.uniform(0, 3.5)
        basalt(h, x - back - 3.0, y, r + rng.uniform(-0.6, 0.6), 0, top, seed + i * 1.7, mat, spin=rng.uniform(-0.07, 0.07))
        if rows and i < 9:                                    # a second row shows in the gaps and above
            basalt(h, -11, y + w / 2, r * 0.92, max(0, top - 150), min(320, max(top, tops[i + 1]) + rng.uniform(4, 40)), seed + 50 + i, mat, spin=0.05, seg=48, res=3.4)


def weeds(h, seed, places, mat="Kelp", x=9.0):
    """Leaves that hang from (y, z), each a long one with a ruffled rim. places: (y, z, length, half width)."""
    rng = np.random.default_rng(seed)
    for y, z, L, w in places:
        s = rng.uniform(-14, 14)
        out = rng.uniform(15.5, 18.2)
        h.blade([(-6, y, min(z + 1, 318)), (x + 4, y + s * 0.1, min(z + 5, 318.5)), (out, y + s * 0.5, z - L * 0.24), (out - 1.5, y + s, z - L * 0.62), (out + 0.5, y + s * 0.7 + rng.uniform(-8, 8), z - L)],
                [w * 0.4, w * 0.9, w, w * 0.8, w * 0.12], mat, 5, max(18, int(L / 5)), 0.16, L / 60, shade=rng.uniform(0.66, 1.0), seed=rng.uniform(0, 50), thick=0.9)


def pods(h, spots, mat="Amber"):
    """Floats: bladders with a stalk and a small crown, a light in each."""
    for (x, y, z), r in spots:
        h.k.lathe([(0, -1.2), (0.62, -0.98), (0.94, -0.42), (1.0, 0.1), (0.82, 0.62), (0.42, 0.95), (0.2, 1.2), (0, 1.25)], 24, M=T(x, y, z) @ SC(r), mat=mat, ang=80)
        h.k.lathe([(0.3, 0.86), (0.52, 1.02), (0.24, 1.3), (0.14, 1.9), (0, 1.95)], 12, M=T(x, y, z) @ SC(r), mat="Kelp")
        for i in range(5):
            m = T(x, y, z) @ SC(r) @ RZ(72 * i)
            h.k.sweep(curve([(0.3, 0, 1.0), (0.92, 0, 0.66), (1.06, 0, 0.0), (0.8, 0, -0.66)], 9), [0.10, 0.09, 0.05], 6, M=m, mat="Kelp")


def boulders(h, seed, spots, mat="Basalt"):
    """Fallen lengths of column at the foot of the wall: (y, size)."""
    rng = np.random.default_rng(seed)
    for i, (y, s) in enumerate(spots):
        def radius(a, z, i=i, s=s):
            return s * 0.52 * six(a, 0.3) - 3 * np.clip(fbm(np.stack([np.cos(a) * s, np.sin(a) * s, z + i * 90], -1), s * 0.7, i), 0, 1) + 0.5 * facets(np.stack([a * s, z], -1), 9, i, 0.12)
        m = np.array(T(18.5 - s * 0.52, y - s * 0.4, s * 0.42) @ RX(-90 + rng.uniform(-14, 14)) @ RY(rng.uniform(-10, 10)))
        h.drum(radius, 0, s * rng.uniform(0.8, 1.2), 42, 14, mat=mat, bend=lambda P, m=m: P @ m[:3, :3].T + m[:3, 3], top=lambda P: 1.0 * fbm(P, 9, 4))


def mossy(low=140.0, top=250.0, much=0.95):
    return lambda P: np.maximum(much * (1 - sm(0, low, P[:, 2] + 34 * pn(P, 46, 3))), 0.85 * sm(top, top + 60, P[:, 2] + 30 * pn(P, 40, 6))) + 0.35 * sm(0.15, 0.5, pn(P, 52, 9))


def ground_strip(h):
    h.sill = "Basalt"
    h.k.box((8, 400, 286), (-16, 0, 143), c=0, sh=0.32, part=0.0, mat="Basalt")


# ---------------------------------------------------------------- Walls

def wall_organ(h):
    """Columns broken at every height, like the pipes of an organ. Leaves hang over the low ones."""
    ground_strip(h)
    tops = [300, 268, 318, 296, 236, 262, 312, 320, 284, 304]
    rank(h, 11, tops)
    weeds(h, 12, [(-150, 270, 190, 11), (-138, 268, 120, 9), (-28, 238, 170, 12), (-14, 240, 200, 10), (6, 262, 150, 11), (20, 262, 90, 9), (128, 285, 210, 12), (146, 285, 140, 10), (-60, 296, 90, 9), (60, 310, 110, 9), (178, 303, 120, 9)])
    pods(h, [((15, -20, 196), 5.5), ((16, 4, 214), 4.2), ((15.4, 136, 236), 5.2), ((14.5, -146, 226), 4.6)])
    boulders(h, 13, [(-164, 26), (-104, 34), (-66, 22), (44, 30), (92, 24), (160, 34)])
    h.grow = mossy()


def wall_face(h):
    """Someone cut a sleeping face over six of the columns, long before the garden grew."""
    ground_strip(h)
    rank(h, 21, [306, 320, 300, 306, 312, 316, 304, 298, 318, 298], [0, 0, 8, 25, 26, 26, 25, 8, 0, 0], rows=False)

    def fn(U, W):
        u, v = U / 88.0, (W - 166) / 122.0
        P = np.stack([U, W], -1)
        a = np.abs(u)
        d = np.hypot(u / 1.0, np.where(v > 0, v / 0.98, v / 1.06))
        dome = np.sqrt(np.clip(1 - d ** 2, 0, 1))
        H = -4 + 13.5 * dome ** 0.62
        brow = 8.0 * np.exp(-((v - 0.30 - 0.16 * (1 - a) + 0.35 * a * a) / 0.085) ** 2) * sm(0.92, 0.5, a)
        socket = -8.5 * np.exp(-(((a - 0.40) / 0.23) ** 2 + ((v - 0.12) / 0.13) ** 2) ** 1.4)
        lid = 6.4 * np.exp(-(((a - 0.40) / 0.19) ** 2 + ((v - 0.10) / 0.082) ** 2) ** 1.6)
        slit = -2.6 * np.exp(-((v - 0.055 + 0.20 * (a - 0.40) ** 2 * 4) / 0.012) ** 2) * sm(0.62, 0.55, a) * sm(0.18, 0.25, a)
        nose = 10.5 * np.exp(-(a / (0.085 + 0.09 * sm(0.2, -0.22, v))) ** 2) * sm(-0.27, -0.19, v) * sm(0.44, 0.22, v)
        wing = 5.0 * np.exp(-(((a - 0.13) / 0.065) ** 2 + ((v + 0.17) / 0.06) ** 2))
        cheek = 4.0 * np.exp(-(((a - 0.50) / 0.20) ** 2 + ((v + 0.14) / 0.17) ** 2))
        lips = 5.2 * np.exp(-((v + 0.40 + 0.05 * np.cos(u * 9)) / 0.042) ** 2) * sm(0.36, 0.20, a) + 5.6 * np.exp(-((v + 0.50) / 0.052) ** 2) * sm(0.30, 0.10, a)
        mouth = -3.4 * np.exp(-((v + 0.447 + 0.02 * np.cos(u * 9)) / 0.012) ** 2) * sm(0.34, 0.26, a)
        chin = 4.6 * np.exp(-((a / 0.21) ** 2 + ((v + 0.76) / 0.13) ** 2))
        band = 3.6 * (np.abs(v - 0.60 + 0.12 * a * a) < 0.085) * dome ** 0.3
        beads = 2.6 * np.clip(1 - (np.hypot((U + 200) % 11 - 5.5, (v - 0.60 + 0.12 * a * a) * 108) / 4.2) ** 2, 0, 1) ** 0.5 * (d < 0.93)
        hair = 1.9 * np.sin((np.arctan2(v - 0.2, u)) * 34 + 2 * pn(P, 40, 2)) * sm(0.70, 0.76, v) * dome ** 0.4
        H = H + 1.35 * (brow + socket + lid + slit + nose + wing + cheek + lips + mouth + chin + band + beads + hair) * sm(1.0, 0.93, d)
        # The joints of the columns run on through the face; pieces have dropped out of it.
        joint = np.abs((U + 200) % 40 - 20 + 1.4 * pn(P, 30, 5))
        H = H - 1.7 * sm(1.8, 0.5, np.abs(20 - joint)) - 2.0 * cracks(P, 120, 7, 2.2, 0.4)
        bite = np.clip(fbm(P, 44, 23, 3) - 0.10, 0, 1) * 24 * sm(0.55, 0.95, d) + np.clip(fbm(P, 15, 24, 2) - 0.24, 0, 1) * 5
        H = H - bite + 0.35 * facets(P, 12, 25, 0.09) + 0.4 * fbm(P, 8, 26)
        return dict(h=np.minimum(H, 19.4), part=0.31, shade=0.9 + 0.1 * dome, keep=(d < 0.985))
    h.field("x", -90, 90, 42, 290, 1.2, fn, "Basalt")
    weeds(h, 22, [(-150, 318, 230, 11), (-168, 308, 130, 9), (-100, 296, 150, 10), (104, 298, 200, 11), (126, 306, 120, 9), (160, 316, 180, 12), (-66, 300, 90, 8), (66, 296, 78, 8)])
    for i, (y, L) in enumerate(((-44, 40), (30, 52), (44, 34))):   # tears of moss under the eyes
        h.blade([(16.5, y, 160), (18.2, y + 2, 150), (17.6, y + 1, 160 - L)], [2.2, 3.6, 0.6], "Moss", 3, 14, 0.2, 1.4, seed=i)
    pods(h, [((14.6, -112, 214), 5), ((15.5, 118, 190), 5.4), ((14, 164, 236), 4.4)])
    boulders(h, 23, [(-172, 28), (-118, 22), (74, 26), (112, 34), (174, 24)])
    h.grow = mossy(120)


def claw(inner, seed, y, z, arms, reach, r, x=8.0, down=1.0):
    """A holdfast: many fingers from one place, each gripping the wall."""
    rng = np.random.default_rng(seed)
    for i in range(arms):
        a = math.radians(-90 + (i / (arms - 1) - 0.5) * 250 * down + rng.uniform(-12, 12))
        L = reach * rng.uniform(0.6, 1.05)
        pts = [(x + 6, y, z), (x + 8, y + math.cos(a) * L * 0.25, z + math.sin(a) * L * 0.25), (x + 5 + rng.uniform(-3, 2), y + math.cos(a) * L * 0.6, z + math.sin(a) * L * 0.6 - 5), (x - 1, y + math.cos(a + 0.2) * L, z + math.sin(a) * L - 9)]
        path = np.array([tuple(p) for p in curve(pts, 24)])
        path[:, 1] = np.clip(path[:, 1], -193, 193)
        path[:, 2] = np.maximum(path[:, 2], 2)
        inner.tube(path, [r * 0.8, r * 0.62, r * 0.42, r * 0.16], 12, rough=0.14, scale=9)


def wall_holdfast(h):
    """A stem as thick as a man has split the columns. Its claws hold what it broke."""
    ground_strip(h)
    rank(h, 31, [310, 296, 320, 280, 244, 232, 286, 316, 300, 312], [0, 0, 2, 9, 15, 15, 8, 0, 0, 0])

    def make(inner):
        for s, lean, r in ((0, 0, 12), (1, 9, 9), (2, -10, 8.5)):
            path = np.array([tuple(p) for p in curve([(5, 0 + lean, 70), (8, 6 * (s - 1) + lean * 0.6, 130), (7, 10 * math.sin(s * 2.1) + lean, 190), (6, -6 * (s - 1) + lean * 1.3, 250), (0, lean * 2.2, 312)], 50)])
            inner.tube(path, [r * 1.1, r, r * 0.9, r * 0.95, r * 0.8], 16, rough=0.10, scale=20)
        claw(inner, 5, 0, 92, 11, 96, 11.5, 6.0, 1.05)
        claw(inner, 6, 8, 64, 7, 74, 9, 7.0, 0.8)
    h.fused(make, 1.5, "Kelp", 2, 0.92, 0.12, rough=0.9, scale=9, layers=0.5, seed=3, wear=0.8, bend=lambda P: np.stack([np.clip(P[:, 0], -20, 19.4), P[:, 1], P[:, 2]], -1))
    weeds(h, 32, [(-30, 300, 140, 11), (28, 296, 170, 12), (-52, 314, 110, 10), (62, 312, 90, 10), (-150, 300, 170, 10), (150, 306, 190, 11), (112, 314, 100, 9)])
    pods(h, [((16.5, -24, 178), 6), ((16.8, 30, 208), 6.6), ((16, 20, 160), 4.6), ((15, -36, 236), 5), ((14.6, 150, 200), 4.6)])
    boulders(h, 33, [(-160, 30), (-120, 22), (110, 24), (158, 32)])
    h.grow = mossy(150)


def curtain_back(h, seed, low=0):
    h.sill = "Basalt"
    h.k.box((8, 400, 286), (-16, 0, 143), c=0, sh=0.32, part=0.0, mat="Basalt")
    rng = np.random.default_rng(seed)
    rank(h, seed, [rng.uniform(286, 318) - low for _ in range(10)], [4] * 10, rows=False)


def curtain_long(h):
    """Leaf over leaf from the top to the floor, with floats alight behind them."""
    curtain_back(h, 41)
    rng = np.random.default_rng(42)
    ps = []
    for i in range(34):
        y = -188 + 376 * ((i * 0.618034) % 1.0)
        ps.append((y, rng.uniform(292, 316), rng.uniform(140, 290), rng.uniform(9, 15)))
    weeds(h, 43, ps, x=4)
    for i in range(12):
        y = -182 + 364 * ((i * 0.38197) % 1.0)
        H = rng.uniform(60, 150)
        h.blade([(4, y, 0), (15, y + 5, H * 0.45), (17.5, y - 6, H * 0.8), (13, y - 10, H)], [6, 12, 9, 1], "Kelp", 5, 26, 0.16, 2, seed=i, shade=0.9)
    pods(h, [((17, -188 + 376 * ((i * 0.7549 + 0.2) % 1.0), rng.uniform(80, 270)), rng.uniform(4, 6.6)) for i in range(11)])
    h.grow = mossy(110, 270)


def curtain_braid(h):
    """Stems plaited into a net between the columns, by hands or by the tide."""
    curtain_back(h, 51)

    def make(inner):
        for s in (-1, 1):
            for k in range(7):
                t = np.linspace(0, 1, 90)
                y = np.clip(-190 + 63 * k + s * 58 * np.sin(t * math.pi * 1.6 + k * 0.4) * 0.9, -190, 190)
                z = 312 - 304 * t
                x = 11 + 4.2 * s * np.sin(t * math.pi * 7 + k)
                inner.tube(np.stack([x, y, z], -1), [5.2, 4.2, 4.6, 3.6, 5.5], 12, rough=0.10, scale=14)
        for z in (292, 206, 118):
            t = np.linspace(-191, 191, 130)
            inner.tube(np.stack([12 + 2.6 * np.sin(t * 0.13), t, z - 14 * np.cos(t / 191 * math.pi / 2) + 5 * np.sin(t * 0.05)], -1), 4.4, 12, rough=0.12, scale=12)
    h.fused(make, 2.1, "Kelp", 2, 0.95, 0.1, rough=0.7, scale=8, seed=5, wear=0.8, bend=lambda P: np.stack([np.clip(P[:, 0], -20, 19.6), P[:, 1], P[:, 2]], -1))
    rng = np.random.default_rng(52)
    weeds(h, 53, [(-184 + 368 * ((i * 0.618 + 0.1) % 1.0), rng.choice((296, 208, 122)), rng.uniform(50, 110), rng.uniform(6, 10)) for i in range(22)], x=8)
    pods(h, [((17.4, -180 + 360 * ((i * 0.7549 + 0.4) % 1.0), (286, 200, 112)[i % 3]), rng.uniform(4.4, 7)) for i in range(9)])
    h.grow = mossy(110, 270)


def curtain_shells(h):
    """Great fluted clams have settled in the leaves. In two of them something shines."""
    curtain_back(h, 61, 8)
    rng = np.random.default_rng(62)
    weeds(h, 63, [(-186 + 372 * ((i * 0.618 + 0.3) % 1.0), rng.uniform(284, 314), rng.uniform(110, 260), rng.uniform(9, 13)) for i in range(20)], x=3)
    for i, (y, z, r, turn, glow) in enumerate(((-104, 112, 46, 14, True), (-24, 62, 34, -20, False), (62, 148, 52, -8, True), (138, 76, 40, 18, False), (-160, 44, 26, 30, False), (118, 214, 28, -26, False))):
        for lid in (-1, 1):
            def fn(U, V, lid=lid, r=r):                      # a half shell: ribs from the hinge to a wavy lip
                a, rho = (U - 0.5) * math.pi * 0.94, V
                rib = np.cos((U - 0.5) * 34)
                R = r * rho * (1 + 0.075 * rib * rho ** 2)
                up = r * (0.50 * np.sin(np.clip(rho, 0, 1) * math.pi * 0.62) + 0.055 * rib * rho)
                return np.stack([up, R * np.sin(a), R * np.cos(a)], -1)
            n, m = 84, 26
            U, V = np.meshgrid(np.linspace(0, 1, n + 1), np.linspace(0.02, 1, m + 1), indexing="ij")
            A = fn(U, V)
            B = A - np.array([2.0, 0, 0]) * (1.1 - 0.6 * V[..., None])
            open_ = 24 if lid > 0 else -4
            q, w = np.meshgrid(np.arange(n), np.arange(m), indexing="ij")
            k = m + 1
            f = np.stack([q * k + w, (q + 1) * k + w, (q + 1) * k + w + 1, q * k + w + 1], -1).reshape(-1, 4)
            N = (n + 1) * k
            lip = np.stack([np.arange(n) * k + m, np.arange(1, n + 1) * k + m, np.arange(1, n + 1) * k + m + N, np.arange(n) * k + m + N], -1)
            F = np.concatenate([f, f[:, ::-1] + N, lip])
            M = T(4 + 5 * lid, y, z) @ RX(turn) @ RY(-open_ if lid > 0 else open_)
            if lid < 0:
                M = M @ SC(-0.5, 1, 1)
            ring = 0.86 + 0.14 * np.cos(np.concatenate([V, V]).reshape(-1) * 40)
            h.add(np.concatenate([A.reshape(-1, 3), B.reshape(-1, 3)]), F, "Shell", None, ring * (0.75 + 0.25 * np.concatenate([V, V]).reshape(-1)), 0.1, 1.0, M=M)
        if glow:
            h.k.ball(r * 0.26, tuple((T(4, y, z) @ RX(turn) @ T(8, 0, r * 0.45)).translation), 24, 16, mat="Amber" if i else "Teal")
    pods(h, [((16.6, -186 + 372 * ((i * 0.7549 + 0.1) % 1.0), rng.uniform(150, 280)), rng.uniform(4, 5.6)) for i in range(5)])
    h.grow = mossy(110, 260)


# ---------------------------------------------------------------- Low walls, pillars

def stumps(h, seed, tall, weed=(), fast=None):
    """A row of column stumps with thinner ones between, seen from all sides and above."""
    h.sill = "Basalt"
    h.k.box((20, 398, 20), (0, 0, 10), c=0, sh=0.3, part=0.0, mat="Basalt")
    rng = np.random.default_rng(seed)
    for i in range(10):
        y = -180 + 40 * i
        a, b = rng.uniform(*tall), rng.uniform(*tall)
        if i in (0, 9):
            a, b = 52 + (a % 6), 46 + (b % 6)
        basalt(h, rng.uniform(-0.6, 0.6), y, 19.8, 0, min(60, a), seed + i, spin=math.pi / 6 + rng.uniform(-0.09, 0.09), joints=False, seg=84, res=1.9, sides=0.5)
        if i < 9:                                             # thinner ones stand in the gaps
            for s, q in ((1, b), (-1, rng.uniform(*tall))):
                basalt(h, s * 9.6, y + 20 + rng.uniform(-1.5, 1.5), 9.6, 0, min(58, q * rng.uniform(0.55, 1.0)), seed + 20 + i + s * 0.3, spin=rng.uniform(0, 1), joints=False, seg=48, res=2.0, sides=0.6)
    for y, s, L in weed:
        h.blade([(-s * 4, y, 50), (s * 6, y + 2, 57), (s * 17.5, y + 5, 44), (s * 18.6, y + 3, 44 - L)], [3, 8, 8.5, 1], "Kelp", 5, 24, 0.16, 2, seed=y, thick=0.9)
    if fast:
        h.fused(fast, 1.5, "Kelp", 2, 0.95, 0.12, rough=0.7, scale=8, seed=seed, wear=0.8, bend=lambda P: np.clip(P, (-19.8, -199, 0), (19.8, 199, 59.8)))
    h.grow = lambda P: 0.95 * (1 - sm(0, 50, P[:, 2] + 18 * pn(P, 34, 3))) + 0.6 * sm(-0.05, 0.4, pn(P, 44, 6)) * sm(20, 40, P[:, 2])


def low_a(h):
    stumps(h, 71, (36, 60), [(-150, 1, 30), (-138, 1, 22), (-60, -1, 34), (-46, -1, 26), (40, 1, 36), (52, 1, 24), (130, -1, 30), (142, 1, 28)])


def low_b(h):
    def make(inner):
        t = np.linspace(0, 1, 120)
        inner.tube(np.stack([9 * np.sin(t * 9), -188 + 376 * t, 50 + 4 * np.sin(t * 17)], -1), [4, 6.4, 5.4, 6.6, 4], 14, rough=0.12, scale=14)
        inner.tube(np.stack([-9 * np.sin(t * 8 + 0.6), -170 + 340 * t, 49 + 5 * np.cos(t * 13)], -1), [2, 4.4, 5, 3.4, 2], 12, rough=0.12, scale=14)
        for i in range(9):
            y, s = -160 + 40 * i, 1 if i % 2 else -1
            inner.tube(np.array([tuple(p) for p in curve([(0, y, 50), (s * 12, y + 5, 50), (s * 17.6, y + 9, 32), (s * 18, y + 14, 4)], 22)]), [3.6, 3.2, 2.4, 1.4], 10, rough=0.14, scale=8)
    stumps(h, 72, (32, 54), [(-100, 1, 30), (20, -1, 30), (112, 1, 26)], make)


def low_c(h):
    stumps(h, 73, (22, 60), [(-20, 1, 24), (88, -1, 34), (100, -1, 24)])
    pods(h, [((x, y, 60 - r * 1.4), r) for x, y, r in ((6, -96, 5.5), (-5, -84, 4.4), (4, 62, 5.6), (-7, 76, 4.2), (3, 150, 4.8))])
    h.barnacles([((h.rng.choice((-1, 1)) * 18.4, h.rng.uniform(-190, 190), h.rng.uniform(3, 34)), (h.rng.choice((-1, 1)) * 0 + 1, 0, 0.3), h.rng.uniform(1.5, 4)) for _ in range(0)])


def bundle(h, seed, cut):
    basalt(h, 0, 0, 19, 0, 320, seed, spin=0.2)
    for i in range(6):
        p = polar(27.5, 60 * i + 14)
        basalt(h, p[0], p[1], 16.2, 0, 320 - cut[i], seed + 1 + i, spin=0.24 + i * 0.02)
    rng = np.random.default_rng(seed)
    for i in range(7):
        p, s = polar(35, 51 * i + 9), rng.uniform(13, 21)
        h.stone((p[0] - s / 2, p[1] - s / 2, 0), (p[0] + s / 2, p[1] + s / 2, s * 0.8), 1.8, r=3, rough=1.4, bites=3, corners=3, skip=("-z",), mat="Basalt", turn=rng.uniform(-20, 20))


def climb(inner, a0, turns, r0, z0, z1, R=(43, 39, 37), seed=1):
    t = np.linspace(0, 1, 110)
    a = np.radians(a0 + 360 * turns * t + 16 * pn(np.stack([t * 100, t * 0, t * 0], -1), 15, seed))
    r = np.interp(t, np.linspace(0, 1, len(R)), R)
    inner.tube(np.stack([np.cos(a) * r, np.sin(a) * r, z0 + (z1 - z0) * t], -1), [r0, r0 * 0.8, r0 * 0.6, r0 * 0.25], 12, rough=0.12, scale=12)
    return np.stack([np.cos(a) * r, np.sin(a) * r, z0 + (z1 - z0) * t], -1)


def round_leaves(h, path, step, seed, w=8):
    rng = np.random.default_rng(seed)
    for i in range(8, len(path) - 4, step):
        p = path[i]
        d = np.array([p[0], p[1], 0]) / math.hypot(p[0], p[1])
        k = min(1.0, (44.6 - math.hypot(p[0], p[1])) / 6)
        L = rng.uniform(24, 52)
        h.blade([p, p + d * 4 * k + (0, 0, 7), p + d * 6.5 * k - (0, 0, L * 0.4), p + d * 4 * k - (0, 0, L)], [2, w, w * 0.8, 0.8], "Kelp", 4, 18, 0.16, 1.6, side=(-d[1], d[0], 0), seed=i, shade=rng.uniform(0.75, 1.0))


def pillar_a(h):
    bundle(h, 81, (0, 24, 8, 44, 4, 30))
    keep = []
    h.fused(lambda inner: keep.append(climb(inner, 20, 1.6, 5.2, 4, 306)), 1.4, "Kelp", 2, 0.95, 0.1, rough=0.6, scale=8, seed=4, wear=0.8)
    round_leaves(h, keep[0], 9, 82)
    pods(h, [((-26, 31, 196), 5), ((30, -26, 128), 5.6), ((8, -38, 238), 4.4)])
    h.grow = mossy(150, 270)


def pillar_b(h):
    """The columns are gone from sight: stems grown together, with a hollow and a light in it."""
    basalt(h, 0, 0, 24, 0, 316, 91, spin=0.2)

    def make(inner):
        for i in range(9):
            climb(inner, 40 * i, 0.55 + 0.1 * (i % 3), 8.2 - (i % 3), 2, 318, (35, 27, 25, 28, 36), i + 2)
        for i in range(10):
            a = 36 * i + 8
            p, q = polar(26, a), polar(42, a + 10)
            inner.tube(np.array([tuple(v) for v in curve([(p[0], p[1], 40), (q[0] * 0.86, q[1] * 0.86, 22), (q[0], q[1], 3)], 14)]), [7, 5.5, 3], 10, rough=0.14)
            q = polar(43, a - 8)
            inner.tube(np.array([tuple(v) for v in curve([(p[0], p[1], 282), (q[0] * 0.84, q[1] * 0.84, 304), (q[0], q[1], 317)], 14)]), [5.5, 4.6, 3], 10, rough=0.14)
    h.fused(make, 1.6, "Kelp", 1, 0.95, 0.12, rough=0.8, scale=9, layers=0.4, seed=6, wear=0.9)
    pods(h, [((33, -6, 150), 7), ((-20, 30, 206), 5.6), ((10, 34, 108), 5), ((-28, -20, 164), 5.4)])
    for i in range(12):
        a = 30 * i
        p = np.array(polar(33, a, 300 - 60 * (i % 3)))
        round_leaves(h, np.repeat(p[None], 14, 0), 9, 92 + i, 9)
    h.grow = mossy(130, 280)


# ---------------------------------------------------------------- Floors

def floor_a(h):
    import random
    seed = 101
    height = halls.paved(h, seed, halls.rim_spots(random.Random(11), 15, 66), sink=1.3, proud=1.4, chip=1.5, bed="Moss", joint=5.2, wander=1.5, split=0.6)
    halls.loose(h, height, seed, 20, (3, 9), ("Basalt", "Shell"))
    h.grow = lambda P: np.where(P[:, 2] < -2.0, 0.9, 0.55 * sm(0.0, 0.5, pn(P, 70, 5)))


def floor_leaves(h):
    seed = 102
    halls.slab_under(h, "Basalt")

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = halls.tile_calm(U, V, 40)
        # Old leaves pressed flat, layer on layer: long scales that lie in every direction.
        mat_ = np.zeros(U.shape)
        for k in range(5):
            a = 0.63 * k + 0.35 * pn(P, 120, 20 + k)
            u, v = U * np.cos(a) + V * np.sin(a), -U * np.sin(a) + V * np.cos(a)
            c, _, _, _ = cells(np.stack([u / 5.2, v], -1), 11, 30 + k)
            mat_ = np.maximum(mat_, (1 - np.clip(c / 7.5, 0, 1) ** 2) * (0.55 + 0.45 * pn(P, 50, 40 + k)))
        H = -3.4 + still * (1.7 * fbm(P, 80, 3) + 0.4) + 1.9 * mat_ * (0.35 + 0.65 * still)
        return dict(h=H, part=0.0, shade=0.60 + 0.26 * mat_ + 0.1 * pn(P, 40, 5))
    height = h.field("z", -200, 200, -200, 200, 2.2, fn, "Kelp")
    rng = np.random.default_rng(7)
    for i in range(58):
        q = 172 * math.sqrt((i + 0.5) / 58)
        x, y = np.clip(q * 1.1 * math.cos(2.4 * i), -150, 150), np.clip(q * 1.1 * math.sin(2.4 * i), -150, 150)
        a, L, w = rng.uniform(0, hc.TAU), rng.uniform(50, 112), rng.uniform(8, 15)
        c, s = math.cos(a), math.sin(a)
        bend = rng.uniform(-24, 24)
        pts = [(x + c * L * t - s * bend * math.sin(math.pi * (t + 0.5)), y + s * L * t + c * bend * math.sin(math.pi * (t + 0.5)), float(height(np.array(np.clip(x + c * L * t, -199, 199)), np.array(np.clip(y + s * L * t, -199, 199)))) + 0.5 + (i % 4) * 0.45) for t in (-0.6, -0.2, 0.2, 0.6)]
        h.blade([(np.clip(p[0], -186, 186), np.clip(p[1], -186, 186), min(p[2], 2.4)) for p in pts], [1, w * 0.8, w, 1], "Kelp", 5, 26, 0.05, 2.2, side=(-s, c, 0), thick=0.6, seed=i, shade=rng.uniform(0.78, 1.0))
    halls.loose(h, height, seed, 22, (4, 16), ("Basalt", "Shell", "Basalt"))
    pods(h, [((x, y, 0.4), 3.4) for x, y in ((-60, 80), (90, -30), (-20, -110))])


def floor_columns(h):
    """Heads of close-set columns, each at its own height, moss between."""
    halls.slab_under(h, "Basalt")
    spots = []
    rng = np.random.default_rng(9)
    for j in range(-3, 4):
        for i in range(-3, 4):
            x, y = i * 49 + (24.5 if j % 2 else 0), j * 42.5
            if max(abs(x), abs(y)) < 122:
                spots.append((x + rng.uniform(-3, 3), y + rng.uniform(-3, 3)))
    import random
    spots = halls.rim_spots(random.Random(1), 0, 1, spots)
    S = np.array(spots)

    def dish(U, V, out, P, still):
        d2 = np.stack([np.hypot(U - s[0], V - s[1]) for s in S], 0).min(0)
        out["h"] = out["h"] - 1.1 * np.clip(1 - d2 / 24, 0, 1) * still
    height = halls.paved(h, 103, spots, sink=1.2, proud=1.7, chip=0.8, bed="Moss", joint=5.0, wander=0.3, split=0.3, tilt=0.02, change=dish)
    halls.loose(h, height, 103, 10, (3, 7), ("Basalt", "Shell"))
    h.grow = lambda P: np.where(P[:, 2] < -2.2, 0.85, 0.35 * sm(0.1, 0.5, pn(P, 60, 5)))


# ---------------------------------------------------------------- Landmark

def landmark(h):
    """The Old Stipe: the mother of the garden, nine metres of plaited stems on a hill of basalt, floats alight in its crown."""
    rng = np.random.default_rng(111)
    for ring, count, r0, tall in ((0, 1, 0, (120, 170)), (1, 8, 66, (120, 210)), (2, 13, 122, (70, 190)), (3, 18, 178, (24, 150)), (4, 22, 232, (12, 96)), (5, 24, 278, (8, 44))):
        for i in range(count if ring else 1):
            a = 360 / count * i + ring * 11
            p = polar(r0 + rng.uniform(-7, 7), a)
            if ring == 0:
                p = (0, 0, 0)
            top = lerp(*tall, rng.random() ** 1.7)
            basalt(h, p[0], p[1], 40 - 1.5 * ring, 0, top, 120 + ring * 40 + i, spin=0.1 + rng.uniform(-0.1, 0.1), seg=48, res=5.0, rough=1.6, joints=ring < 4, lean=(p[0] * 0.0005, p[1] * 0.0005))
    tips = []

    def make(inner):
        for i in range(9):
            t = np.linspace(0, 1, 120)
            a = np.radians(40 * i + 300 * t * (1 if i % 2 else 0.8) + 14 * pn(np.stack([t * 100, t * 0 + i, t * 0], -1), 26, i))
            r = np.interp(t, [0, 0.12, 0.35, 0.7, 0.88, 1], [150, 84, 52, 46, 84, 176 + 34 * (i % 3)])
            z = np.interp(t, [0, 0.12, 0.35, 0.7, 0.88, 1], [30, 170, 330, 560, 690, 806 - 66 * (i % 3)])
            path = np.stack([np.cos(a) * r, np.sin(a) * r, z], -1)
            for _ in range(3):
                path[1:-1] = (path[:-2] + path[1:-1] * 2 + path[2:]) / 4
            inner.tube(path, [17, 25, 22, 19, 14, 6], 18, rough=0.10, scale=34)
            tips.append(path)
        for i in range(17):
            a = 360 / 17 * i + rng.uniform(-6, 6)
            R = rng.uniform(170, 262)
            pts = [polar(40, a, 190), polar(88, a + 9, 168), polar(R * 0.66, a + 16, 108), polar(R, a + 13, rng.uniform(14, 40))]
            inner.tube(np.array([tuple(p) for p in curve(pts, 40)]), [16, 13, 9, 4], 14, rough=0.13, scale=20)
    h.fused(make, 3.0, "Kelp", 2, 0.95, 0.1, rough=1.8, scale=18, layers=1.0, seed=8, wear=0.9)
    for i, path in enumerate(tips):
        for j in range(8):
            k = 92 + int(j * 3.7) + (i % 3)
            p = path[min(k, 119)]
            d = np.array([p[0], p[1], 0]) / max(1.0, math.hypot(p[0], p[1]))
            a = rng.uniform(-0.9, 0.9)
            d = np.array([d[0] * math.cos(a) - d[1] * math.sin(a), d[0] * math.sin(a) + d[1] * math.cos(a), 0])
            L, out = rng.uniform(110, 250) * (1.35 if j == 3 else 1.0), rng.uniform(80, 150)
            reach = min(out, 316 - math.hypot(p[0], p[1]))
            h.blade([p, p + d * reach * 0.5 + (0, 0, min(58, 832 - p[2])), p + d * reach - (0, 0, L * 0.3), p + d * reach * 0.96 - (0, 0, L * 0.7), p + d * reach * 0.8 - (0, 0, L)], [4, 15, 19, 14, 1], "Kelp", 5, 40, 0.15, 4, side=(-d[1], d[0], 0), seed=i * 9 + j, thick=1.6,
                    shade=rng.uniform(0.72, 1.0))
    spots = []
    for i in range(34):
        path = tips[i % 9]
        p = path[int(rng.uniform(70, 119))] + np.array([*rng.uniform(-22, 22, 2), rng.uniform(-34, 6)])
        spots.append((tuple(p), rng.uniform(10, 19)))
    for i in range(15):                                       # one light above the other inside of the plait
        z = 200 + 27 * i
        a = 2.4 * i
        spots.append(((13 * math.cos(a), 13 * math.sin(a), z), 17 - 0.3 * i))
    for i in range(12):                                       # strings of small floats hang from the crown
        a = math.radians(30 * i + 11)
        r, z0 = 200 + 62 * (i % 3) / 2, 640 - 60 * (i % 2)
        n = 5 + i % 4
        h.k.sweep([(r * math.cos(a) * 0.86, r * math.sin(a) * 0.86, z0 + 70), (r * math.cos(a), r * math.sin(a), z0 + 20), (r * math.cos(a), r * math.sin(a), z0 - 44 * n)], 2.2, 8, mat="Kelp")
        spots += [((r * math.cos(a) + 5 * (-1) ** j, r * math.sin(a), z0 - 44 * j - 20), 12.5 - 1.1 * j) for j in range(n)]
    pods(h, spots)
    h.grow = lambda P: 0.85 * (1 - sm(0, 100, P[:, 2] + 60 * pn(P, 90, 3))) + 0.3 * sm(0.1, 0.5, pn(P, 80, 9))


PIECES = {
    "SM_Kelp_Wall_HD": (wall_organ, 6000, 1024),
    "SM_Kelp_Wall_HD2": (wall_face, 6400, 1024),
    "SM_Kelp_Wall_HD3": (wall_holdfast, 6400, 1024),
    "SM_Kelp_WallAlt_HD": (curtain_long, 7000, 1024),
    "SM_Kelp_WallAlt_HD2": (curtain_braid, 7000, 1024),
    "SM_Kelp_WallAlt_HD3": (curtain_shells, 7000, 1024),
    "SM_Kelp_WallLow_HD": (low_a, 3000, 1024),
    "SM_Kelp_WallLow_HD2": (low_b, 3400, 1024),
    "SM_Kelp_WallLow_HD3": (low_c, 3000, 1024),
    "SM_Kelp_Pillar_HD": (pillar_a, 4400, 1024),
    "SM_Kelp_Pillar_HD2": (pillar_b, 4400, 1024),
    "SM_Kelp_Floor_HD": (floor_a, 3600, 1024),
    "SM_Kelp_FloorAlt_HD": (floor_leaves, 4200, 1024),
    "SM_Kelp_FloorPath_HD": (floor_columns, 3600, 1024),
    "SM_Kelp_Landmark_HD": (landmark, 16000, 1024),
}
NEW = {"SM_Kelp_Landmark": ((640, 640, 840), "Kelp", "Off")}
