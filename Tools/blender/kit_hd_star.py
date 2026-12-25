"""The Star Vault in detail: dark stone with sparks in it, cut and polished once, inlaid with brass; much of it cracked since.

Tall walls share: a foot to z = 28, ribs of brass cut in half at y = -200 and 200, a frieze and a brass head from z = 292.
"""
import math

import numpy as np

import kit_hd_core as hc
import kit_hd_halls as halls
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar
from kit_hd_core import TAU, Stones, cells, cracks, d_box, d_disc, d_line, d_path, facets, fbm, mix, pn, ridge, sm, star, stone_relief
from kit_hd_parts import capital, burst, gear, shard, still_of, wheel


def slot_where(out, where, slot, h=None, part=None, shade=None):
    out["mat"] = np.where(where, slot, out["mat"])
    if h is not None:
        out["h"] = np.where(where, h, out["h"])
    if part is not None:
        out["part"] = np.where(where, part, out["part"])
    if shade is not None:
        out["shade"] = np.where(where, shade, out["shade"])


def inlay(h, out, d, w, high=1.0, mat="Brass", gone=None, base=0.0):
    """A line of metal let into the stone at distance d; where it fell out, the groove stays."""
    on = np.abs(d) < w
    lost = np.zeros(d.shape, bool) if gone is None else gone
    out["h"] = np.where(on, np.where(lost, out["h"] - 1.4, out["h"] + base + ridge(d, w, high)), np.where(np.abs(d) < w + 0.8, out["h"] - 0.8, out["h"]))
    out["mat"] = np.where(on & ~lost, h.slot(mat), out["mat"])
    out["shade"] = np.where(on & lost, 0.6, out["shade"])


def studs(h, spots, x, mats=("Crystal", "Amber")):
    """Stars: cut stones in small brass seats. spots: (y, z, r)."""
    for i, (y, z, r) in enumerate(spots):
        m = T(x, y, z) @ RY(90) @ RZ(17 * i)
        h.k.lathe([(r * 1.35, -1.5), (r * 1.4, 0.1), (r * 1.2, 0.6), (r * 0.98, 0.4)], 28, M=m, mat="Brass", ang=40)
        h.k.lathe([(r, 0), (r * 0.9, r * 0.42), (r * 0.42, r * 0.8), (0, r * 0.84)], 8, M=m, mat=mats[i % len(mats)], ang=10, sh=1.05)
        if r > 3.4:
            for a in range(0, 360, 90):
                h.k.lathe([(0, r * 1.2), (r * 0.26, r * 1.55), (0, r * 2.9)], 6, M=m @ RZ(a) @ RY(90) @ SC(0.4, 1, 1), mat="Brass", ang=10)


def shell(h, seed, change=None, courses=((28, 118, (-100, 0, 100)), (118, 236, (-100, 0, 100))), res=1.45, face=5.5, ribs=(-100, 0, 100), split=1.0):
    h.sill = "Starstone"
    h.k.box((13, 400, 296), (-13.5, 0, 148), c=0, sh=0.4, part=0.0)
    st = Stones(seed)
    for v0, v1, joints in courses:
        st.course(v0, v1, joints)
    st.course(236, 292, (-134, -40, 52, 128))
    st.course(0, 28, (-120, -20, 90))

    def fn(U, W):
        P = np.stack([U, W], -1)
        still = still_of(U)
        who, inside, own, mu, mv, rim = st.read(U, W, 0.35, 1.0, seed)
        relief, j = stone_relief(U, W, inside, own, seed, r=2.0, joint=3.2, proud=1.0, rough=0.42, chip=0.7, split=0.9 * split, crack=0.55, still=still, mu=mu, mv=mv)
        foot = W < 28
        out = dict(h=face + relief + np.where(foot, 9.5 - np.maximum(0, W - 23) * 1.1, 0), part=np.where(rim, 0.0, 0.05 + 0.9 * own[..., 0]), shade=1 - 0.4 * j, mat=np.zeros(U.shape, int))
        # The ecliptic: a slow wave of brass right along the frieze, at the same height where walls meet.
        wave = 262 + 17 * np.sin((U + 200) / 400 * TAU)
        torn = sm(0.34, 0.42, pn(P, 60, seed + 4)) * still > 0.5
        inlay(h, out, (W - wave) * 0.93, 2.2, 2.6, gone=torn, base=0.6)
        for z in (239.5, 289):
            inlay(h, out, W - z, 1.3, 1.2, base=0.4)
        tick = ((U + 200) % 10 - 5)
        inlay(h, out, np.where((W > 281) & (W < 287), tick, 9), 0.8, 0.8, base=0.2)
        if change:
            change(U, W, out, P, still)
        out["h"] = np.minimum(out["h"], 19.0)
        return out
    height = h.field("x", -200, 200, 0, 293, res, fn, skirt=-9.0)
    for y in (*ribs, -200, 200):                              # ribs: a brass bar with a groove, on a stepped foot
        half = abs(y) == 200
        w = 8.8
        sec = [(-5, -w / 2), (4, -w / 2), (6.6, -w * 0.30), (6.6, -w * 0.16), (5.0, 0), (6.6, w * 0.16), (6.6, w * 0.30), (4, w / 2), (-5, w / 2)]
        if half:
            s = 1 if y < 0 else -1
            sec = [(-5, 0), (5.0, 0), (6.6, w * 0.16), (6.6, w * 0.30), (4, w / 2), (-5, w / 2)]
            sec = sec if s > 0 else [(a, -b) for a, b in reversed(sec)]
        pts = [(9.5, y, z) for z in np.linspace(26, 294, 60)]
        h.k.sweep(pts, 1.0, section=sec, up=(0, 1, 0), mat="Brass", ang=30, part=0.0 if half else 0.5)
        yy = y + (3.2 if y == -200 else -3.2 if y == 200 else 0)
        for z, a, b in ((32, 15, 9), (232, 13, 6), (286, 13, 6)):
            h.k.box((a, 6.4 if half else 13, b), (10, yy, z), c=1.4, mat="Brass")
    rng = np.random.default_rng(seed)
    ys = [-200, -90 + rng.uniform(-14, 14), 24 + rng.uniform(-14, 14), 120 + rng.uniform(-14, 14), 200]
    for i, (a, b) in enumerate(zip(ys, ys[1:])):
        rim = (("-y",) if i == 0 else ()) + (("+y",) if i == 3 else ())
        h.stone((-20, a + (0.5 if i else 0), 292), (17.5, b - (0.5 if i < 3 else 0), 311), 2.0, r=2.4, rough=0.5, bites=1.0, corners=0.8, split=0.6, rim=rim, skip=("-z",), seed=seed + i)
    h.k.sweep([(-2, y, 315) for y in np.linspace(-200, 200, 80)], 1.0, section=[(-18, -4), (20, -4), (22, -2.4), (22, 1.0), (20, 2.4), (18.5, 5), (-18, 5)], up=(0, 0, 1), mat="Brass", part=0.0, ang=30)
    studs(h, [(-200 + 20 * i, 262 + 17 * math.sin(TAU * i / 20), 3.6 if i % 4 == 2 else 2.4) for i in range(1, 20) if i % 2 or i % 4 == 2], 9.4)
    h.grow = lambda P: 0.45 * (1 - sm(0, 70, P[:, 2] + 24 * pn(P, 40, 3))) + 0.25 * sm(0.1, 0.5, pn(P, 60, 6))
    return height


# ---------------------------------------------------------------- Walls

def chart(h, out, U, W, P, cy, cz, r, seed, still):
    """An engraved chart of the sky: rings, spokes, a zodiac of small shapes, a drawn animal of stars."""
    u, v = U - cy, W - cz
    rho, a = np.hypot(u, v), np.degrees(np.arctan2(v, u))
    disc = rho < r + 1
    out["h"] = np.where(disc, out["h"] - 1.6 * sm(r + 1, r - 1, rho), out["h"])
    gone = pn(P, 34, seed) > 0.40
    for q, w in ((1.0, 1.5), (0.82, 0.9), (0.56, 0.9), (0.30, 0.9)):
        inlay(h, out, rho - r * q, w, 1.3 * w, gone=gone, base=0.5)
    for i in range(12):
        t = math.radians(30 * i + seed * 7)
        d = d_line(u, v, (math.cos(t) * r * 0.30, math.sin(t) * r * 0.30), (math.cos(t) * r * 0.82, math.sin(t) * r * 0.82))
        inlay(h, out, d, 0.6, 0.7, gone=gone, base=0.3)
        m = math.radians(30 * i + 15 + seed * 7)              # a mark in each house, cut into the stone
        cu, cv = u - math.cos(m) * r * 0.69, v - math.sin(m) * r * 0.69
        mark = (np.abs(np.hypot(cu, cv) - r * 0.06) - 0.8) if i % 3 == 0 else (d_box(cu, cv, r * 0.055, r * 0.055) if i % 3 == 1 else np.minimum(d_line(cu, cv, (-r * .06, -r * .05), (r * .06, r * .05)), d_line(cu, cv, (-r * .06, r * .05), (r * .06, -r * .05))) - 0.7)
        out["h"] = out["h"] - 1.4 * sm(0.5, -0.5, mark)
    fine = np.abs((a / 3 + 0.5) % 1 - 0.5) * 3 * np.radians(1) * rho
    out["h"] = np.where((rho > r * 0.85) & (rho < r * 0.95), out["h"] - 0.9 * sm(0.7, 0.2, fine), out["h"])


def wall_charts(h):
    def change(U, W, out, P, still):
        chart(h, out, U, W, P, -50, 132, 42, 1, still)
        chart(h, out, U, W, P, 150, 132, 42, 3, still)
        for cy, pts in ((-150, [(-30, 60), (-14, 92), (6, 104), (26, 90), (30, 60), (8, 104), (4, 146), (-20, 176), (22, 182)]), (50, [(-34, 70), (-10, 84), (16, 74), (34, 96), (18, 126), (-8, 130), (-24, 158), (6, 178), (30, 166)])):
            inlay(h, out, d_path(U - cy, W, pts), 0.9, 1.0, gone=pn(P, 30, 9) > 0.4, base=0.3)
    shell(h, 11, change)
    for cy, pts in ((-150, [(-30, 60), (-14, 92), (6, 104), (26, 90), (30, 60), (4, 146), (-20, 176), (22, 182)]), (50, [(-34, 70), (-10, 84), (16, 74), (34, 96), (18, 126), (-8, 130), (-24, 158), (6, 178), (30, 166)])):
        studs(h, [(cy + y, z, 2.4 + 1.6 * (i % 3 == 0)) for i, (y, z) in enumerate(pts)], 6.2)
    for cy in (-50, 150):
        studs(h, [(cy, 132, 5.5)], 5.4, ("Amber",))


def wall_orrery(h):
    """A niche with the sky in it: planets on brass arms in front of a dark hollow set with stars."""
    cy, cz, R = 0, 146, 88

    def change(U, W, out, P, still):
        u, v = U - cy, W - cz
        d = np.hypot(u, v) - R
        bowl = -14 + 13 * sm(-34, 0, d) + 0.5 * fbm(P, 16, 4) + 1.0 * facets(P, 22, 5, 0.12)
        slot_where(out, d < 0, 0, bowl, 0.35, 0.62 + 0.3 * sm(-50, 0, d))
        ring_ = (d >= 0) & (d < 11)
        t = np.degrees(np.arctan2(v, u))
        tick = np.abs((t / 6 + 0.5) % 1 - 0.5) * 6 * math.radians(1) * (R + 5)
        slot_where(out, ring_, h.slot("Brass"), 9.6 + ridge(d - 2, 2, 1.8) + ridge(d - 9, 2, 1.8) + 1.0 * sm(1.0, 0.5, tick) * (np.abs(d - 5.5) < 2.4), 0.5, 1.0)
        stone = (d >= 11) & (d < 24)
        gap = np.abs((t / 22.5 + 0.5) % 1 - 0.5) * 22.5 * math.radians(1) * (R + 17)
        slot_where(out, stone, 0, 9.5 - 2.6 * sm(1.6, 0.2, gap) - 1.6 * sm(2, 0, np.minimum(d - 11, 24 - d)) + 0.5 * facets(P, 12, 6, 0.1), 0.05 + 0.9 * (np.floor(t / 22.5 + 0.5) % 7) / 7, 1.0)
    shell(h, 12, change, ribs=(), courses=((28, 118, (-128, 128)), (118, 236, (-128, 128))))
    k = h.k
    rng = np.random.default_rng(2)
    k.ball(27, (6, cy, cz), 48, 32, mat="Amber", sh=0.9)
    for i in range(12):
        k.lathe([(3.6, 0), (2.6, 6), (0, 19 if i % 2 else 12)], 8, M=T(6, cy, cz) @ RY(90) @ RZ(30 * i) @ RY(90) @ T(0, 0, 13), mat="Brass", ang=20)
    for i, (r, a, s, mat) in enumerate(((27, 40, 8, "Shell"), (42, 205, 12, "Teal"), (57, 118, 10, "Rust"), (72, 322, 18, "Bone"), (72, 20, 6, "Crystal"), (42, 80, 5, "Crystal"))):
        k.lathe([(r - 0.8, -0.8), (r + 0.8, -0.8), (r + 0.8, 0.8), (r - 0.8, 0.8)], 110, M=T(4 + i * 0.4, cy, cz) @ RY(90), closed=True, mat="Brass", ang=30)
        p = polar(r, a)
        m = T(8 + i * 0.4, cy + p[0], cz + p[1])
        h.globe(lambda D, s=s, i=i, mat=mat: dict(h=s / 2 * (1 + 0.05 * fbm(D * 20, 7, i)) - 0.6 * sm(0.3, 0.45, fbm(D * 20, 9, i + 3)), mat=np.full(D.shape[:2], h.slot(mat)), part=0.1 * i), 48, 30, M=m)
        if s == 18:
            k.lathe([(11, -0.4), (15.5, -0.4), (15.5, 0.4), (11, 0.4)], 72, M=m @ RY(60) @ RX(16), closed=True, mat="Brass", ang=30)
    studs(h, [(cy + math.cos(a) * q, cz + math.sin(a) * q, rng.uniform(1.0, 2.0)) for a, q in ((rng.uniform(0, TAU), rng.uniform(34, 80)) for _ in range(26))], -10)
    for s in (-1, 1):
        for i in range(4):
            studs(h, [(s * (146 + 16 * (i % 2)), 62 + 44 * i, 4.5)], 6.6, ("Crystal", "Amber"))
        gear(h, T(8, s * 166, 196) @ RY(90), 22, 24, 5, "Brass", 5)
        gear(h, T(8, s * 142, 170) @ RY(90), 13, 14, 5, "Brass", 4)


def wall_fallen(h):
    """Something fell through the sky here. It is still in the wall, and it is still cooling."""
    cy, cz = 30, 150
    rays = [(a, L) for a, L in ((8, 150), (47, 104), (88, 100), (131, 108), (172, 190), (214, 130), (262, 118), (305, 124), (338, 96))]

    def change(U, W, out, P, still):
        u, v = U - cy, W - cz
        rho = np.hypot(u, v)
        Q = np.stack([u + 7 * pn(P, 24, 3), v + 7 * pn(P, 24, 4)], -1)
        crack = np.zeros(U.shape)
        for a, L in rays:
            t = math.radians(a)
            along = Q[..., 0] * math.cos(t) + Q[..., 1] * math.sin(t)
            off = np.abs(-Q[..., 0] * math.sin(t) + Q[..., 1] * math.cos(t))
            wide = 8.5 * np.clip(1 - along / L, 0, 1) ** 0.8
            crack = np.maximum(crack, sm(wide, wide * 0.45, off) * (along > 0) * (along < L))
        ringed = np.abs(rho + 6 * pn(P, 22, 8) - 72)
        crack = np.maximum(crack, sm(2.6, 1.0, ringed) * (pn(P, 50, 2) > -0.15))
        pit = sm(46, 30, rho + 8 * pn(P, 18, 6))
        crack = crack * still_of(U, 34)
        lift = 6 * np.exp(-((rho - 50) / 24) ** 2) * (0.6 + facets(P, 40, 9, 0.8, False))
        out["h"] = mix(out["h"] + lift * (1 - pit), -10 + 3 * facets(P, 12, 7, 0.5), np.maximum(pit, crack * 0.85))
        hot = (crack > 0.75) & (rho < 120)
        out["mat"] = np.where(hot | (pit > 0.7), h.slot("Amber"), np.where((crack > 0.5) | (pit > 0.4), 0, out["mat"]))
        out["shade"] = out["shade"] * (1 - 0.35 * np.maximum(crack, pit) * ~hot) * (1 - 0.3 * sm(110, 40, rho))
    shell(h, 13, change, ribs=(-100,), courses=((28, 118, (-100, 14, 112)), (118, 236, (-100, -10, 90))), split=1.6)
    rng = np.random.default_rng(6)

    def fallen(D):
        P = D * 30
        f = facets(P, 17, 4, 0.7, False)
        a, b, _, _ = cells(P, 15, 7)
        vein = (b - a) < 1.6
        return dict(h=27 + 4.5 * pn(P, 26, 3) + f * 1.0 - 2.6 * vein, mat=np.where(vein, h.slot("Amber"), h.slot("Cinder")), part=0.4, shade=np.where(vein, 1.0, 0.9))
    h.globe(fallen, 150, 90, M=T(-6, cy, cz) @ SC(0.9, 1.1, 1.0))
    for i in range(12):                                       # blocks pushed out round it
        a = 30 * i + rng.uniform(-8, 8)
        p = polar(rng.uniform(46, 62), a)
        s = rng.uniform(11, 22)
        h.stone((2, cy + p[0] - s / 2, cz + p[1] - s / 2), (13 + rng.uniform(0, 5), cy + p[0] + s / 2, cz + p[1] + s / 2), 1.5, r=1.6, rough=0.6, bites=2, corners=2, turn=rng.uniform(0, 90), seed=i)
    burst(h, rng, (6, cy - 26, cz + 24), (0.8, -0.6, 0.6), 7, 24, 5.0)
    burst(h, rng, (6, cy + 30, cz - 20), (0.8, 0.6, -0.4), 7, 22, 4.6)
    for i in range(14):
        s = rng.uniform(5, 13)
        h.k.rock((s, s * 1.3, s), (rng.uniform(4, 14), cy + rng.normal(0, 52), 29 + s * 0.2), 12, mat=("Starstone", "Cinder")[i % 2])
    wheel(h, T(15, -100, 262) @ RY(90) @ SC(1, 1, 0.4), 13, 2.0, "Brass", 6, "Brass")


def window(h, seed):
    """Dark sky seen through brass: what all three lattice walls stand before."""
    h.sill = "Starstone"
    h.k.box((6, 400, 296), (-17, 0, 148), c=0, sh=0.4, part=0.0, mat="Starstone")
    ys = h.slot("Starstone")

    def fn(U, W):
        P = np.stack([U, W], -1)
        still = still_of(U)
        cloud = fbm(P, 110, seed, 5)
        a, b, who, _ = cells(P, 13, seed + 1)
        spark = (a < 0.5 + 1.0 * who[..., 0] ** 3) & (who[..., 1] < 0.35 + cloud)
        return dict(h=-13 + 2.4 * cloud * still + 1.3 * spark, mat=np.where(spark, h.slot("Crystal"), ys), shade=np.where(spark, 1.1, 0.62 + 0.5 * np.clip(cloud, -0.4, 0.5)), part=0.0)
    h.field("x", -200, 200, 24, 296, 2.0, fn, "Starstone")
    for z0, z1, x1 in ((0, 30, 17), (290, 309, 17)):
        st = [-200, -66, 74, 200]
        for i, (a, b) in enumerate(zip(st, st[1:])):
            h.stone((-20, a + (0.5 if i else 0), z0), (x1, b - (0.5 if i < 2 else 0), z1), 2.0, r=2.4, rough=0.5, bites=1, corners=1, split=0.6, mat="Starstone", rim=(("-y",) if i == 0 else ()) + (("+y",) if i == 2 else ()), seed=seed + i + z0)
    h.k.sweep([(-2, y, 314) for y in np.linspace(-200, 200, 80)], 1.0, section=[(-18, -5), (20, -5), (22, -3.4), (22, 1.0), (20, 3), (18.5, 6), (-18, 6)], up=(0, 0, 1), mat="Brass", part=0.0, ang=30)
    for y in (-196, 196):
        h.k.sweep([(9, y, z) for z in np.linspace(28, 292, 50)], 1.0, section=[(-8, -4), (6, -4), (8, -2), (8, 2), (6, 4), (-8, 4)], up=(0, 1, 0), mat="Brass", part=0.0, ang=30)
    h.grow = lambda P: 0.4 * (1 - sm(0, 60, P[:, 2] + 24 * pn(P, 40, 3))) + 0.2 * sm(0.1, 0.5, pn(P, 60, 6))


def band(h, M, r0, r1, t, seg=128, mat="Brass", marks=0, a=(0, 360), dents=0.0, seed=1):
    """A flat ring with a raised rim on both sides and marks cut between them. Can be an arc."""
    n = seg
    whole = a[1] - a[0] >= 360
    prof = [(r0, -t / 2), (r1, -t / 2), (r1, t * 0.36), (r1 - 0.5, t / 2), (r1 - 1.5, t / 2), (r1 - 1.9, t * 0.28), (r0 + 1.9, t * 0.28), (r0 + 1.5, t / 2), (r0 + 0.5, t / 2), (r0, t * 0.36)]
    if whole:
        h.k.lathe(prof, n, M=M, closed=True, mat=mat, ang=30)
    else:
        mid = (r0 + r1) / 2
        pts = [polar(mid, q, 0) for q in np.linspace(a[0], a[1], n)]
        h.k.sweep(pts, 1.0, section=[(z, -(r - mid)) for r, z in prof][::-1], up=(0, 0, 1), M=M, mat=mat, ang=30)
    for i in range(marks):
        q = 360 / marks * i
        if whole or a[0] + 1 < q < a[1] - 1:
            long = i % 5 == 0
            w = (r1 - r0 - 4) * (0.95 if long else 0.55)
            h.k.box((w, 0.9 if not long else 1.4, 0.9), M=M @ RZ(q) @ T(r1 - 2.2 - w / 2, 0, t * 0.30), c=0.15, mat="Starstone" if mat == "Brass" else "Brass", sh=0.5)


def alt_rings(h):
    window(h, 21)
    k = h.k
    for s in (-1, 1):
        m = T(8, s * 98, 160) @ RY(90)
        band(h, m, 82, 94, 9, marks=60)
        band(h, m @ T(0, 0, 3), 52, 60, 7, marks=36)
        band(h, m @ T(0, 0, 4), 22, 29, 7, marks=0)
        for i in range(6):
            k.sweep(curve([(27, 0, 4), (42, 3 * s, 7), (54, 0, 4)], 14), [2.6, 1.8, 2.6], 12, M=m @ RZ(60 * i + 15 * s), mat="Brass")
            k.sweep(curve([(58, 0, 4), (71, -3 * s, 6), (84, 0, 2)], 14), [2.6, 1.8, 2.6], 12, M=m @ RZ(60 * i + 45 + 15 * s), mat="Brass")
        k.lathe([(12, -2), (14, 0), (14, 4), (12, 6), (9, 7)], 48, M=m, mat="Brass", ang=40)
        k.ball(22, M=m @ T(0, 0, 5) @ SC(1, 1, 0.55), seg=40, rows=24, mat="Amber", sh=0.85)
        for r, a, q in ((56, 40, 5.5), (56, 190, 4.4), (88, 285, 5.2), (88, 100, 4.2)):
            p = polar(r, a * s)
            k.ball(q * 2, M=m @ T(p[0], p[1], 8), seg=28, rows=18, mat="Crystal", sh=1.05)
        for a in (45, 135, 225, 315):                         # corners: rays with leaves
            for off, L in ((0, 38), (-16, 24), (16, 24)):
                p = polar(94, a + off)
                k.sweep([(p[0], p[1], 0), (p[0] + L * math.cos(math.radians(a)), p[1] + L * math.sin(math.radians(a)), 0)], [2.2, 1.0], 10, M=m, mat="Brass")
                k.ball(5, M=m @ T(p[0] + L * math.cos(math.radians(a)), p[1] + L * math.sin(math.radians(a)), 0), seg=16, rows=10, mat="Crystal" if off == 0 else "Brass")
    k.sweep([(8, 0, z) for z in np.linspace(28, 292, 50)], 1.0, section=[(-8, -5), (6, -5), (9, -2), (7.5, 0), (9, 2), (6, 5), (-8, 5)], up=(0, 1, 0), mat="Brass", ang=30)


def alt_astrolabe(h):
    """One astrolabe as wide as the wall is high, with a rete of curled brass flames, each tip a star."""
    window(h, 22)
    k = h.k
    m = T(5, 0, 160) @ RY(90)
    band(h, m, 112, 130, 10, 200, marks=120)
    k.lathe([(104, -3), (112, -3), (112, 1), (104, 1)], 160, M=m, closed=True, mat="Starstone", ang=30)
    off = T(0, 24, 4)
    band(h, m @ off, 62, 74, 7, 150, marks=72)
    rng = np.random.default_rng(3)
    for i in range(15):                                       # star pointers
        a = 24 * i + rng.uniform(-6, 6)
        r0, r1 = (76, 100) if i % 2 else (60, 34)
        p, q = polar(r0, a), polar(r1, a + rng.choice((-15, 15)))
        mid = polar((r0 + r1) / 2, a + (7 if i % 2 else -9))
        w = m @ off if r1 < r0 else m @ T(0, 0, 4)
        base = m @ off
        pts = [(p[0], p[1], 1), (mid[0] * 1.02, mid[1] * 1.02, 3), (q[0], q[1], 2)]
        k.sweep(curve(pts, 26), [3.4, 2.6, 0.7], 12, M=base, mat="Brass")
        k.ball(5.4, M=base @ T(q[0], q[1], 3), seg=18, rows=12, mat="Crystal" if i % 3 else "Amber", sh=1.05)
    for a in (25, 115, 205, 295):
        k.sweep([polar(74, a, 1), polar(112, a, 1)], 1.0, section=[(-2, -3.4), (2, -3.4), (2, 3.4), (-2, 3.4)], M=m, mat="Brass", ang=30)
    for w, L in ((0, 122),):                                  # the rule across it all
        k.sweep([(-L, -40, 8), (0, 0, 9), (L, 40, 8)], 1.0, section=[(-1, -4), (1.6, -3), (1.6, 3), (-1, 4)], M=m, mat="Brass", ang=30)
    k.lathe([(13, 4), (13, 10), (10, 13), (6, 14), (0, 14.6)], 48, M=m, mat="Brass", ang=40)
    k.ball(11, M=m @ T(0, 0, 13), seg=24, rows=16, mat="Amber")
    for s in (-1, 1):
        for z, r, t in ((70, 30, 28), (118, 17, 16), (250, 32, 30), (204, 17, 16)):
            gear(h, T(-1 if r > 20 else 5, s * 164, z) @ RY(90) @ RZ(5), r, t, 6, "Brass", 6)
            k.ball(r * 0.3, (4 if r > 20 else 9, s * 164, z), 20, 14, mat="Crystal")




def alt_moons(h):
    """The moon's month in eight steps along an arch, and the full one in the middle, with its own tired face."""
    window(h, 23)
    k = h.k
    m = T(4, 0, 128) @ RY(90)
    band(h, m, 134, 146, 8, 170, marks=0, a=(92, 268))        # local x is down: this half points up

    def moon(U, W):
        u, v = U / 58.0, (W - 140) / 58.0
        P = np.stack([U, W], -1)
        a = np.abs(u)
        rho = np.hypot(u, v)
        dome = np.sqrt(np.clip(1 - rho ** 2, 0, 1))
        H = -13 + 28 * dome ** 0.8
        crat = np.zeros(U.shape)
        for q in range(3):
            c, _, who, _ = cells(P, (26, 14, 8)[q], 5 + q)
            s = (26, 14, 8)[q] * 0.34 * (0.5 + 0.6 * who[..., 0])
            crat = crat + (0.16 * s) * (np.exp(-((c / s - 1) / 0.22) ** 2) - 1.1 * sm(1.0, 0.5, c / s)) * (who[..., 1] > 0.45)
        eyes = 3.4 * np.exp(-(((a - 0.36) / 0.20) ** 2 + ((v - 0.12) / 0.09) ** 2) ** 1.5) - 1.6 * np.exp(-((v - 0.07 + 0.5 * (a - 0.36) ** 2) / 0.016) ** 2) * sm(0.58, 0.5, a) * sm(0.13, 0.2, a)
        socket = -4.0 * np.exp(-(((a - 0.36) / 0.27) ** 2 + ((v - 0.17) / 0.16) ** 2))
        brow = 2.6 * np.exp(-((v - 0.35 + 0.4 * (a - 0.3) ** 2) / 0.05) ** 2) * sm(0.7, 0.5, a)
        nose = 5.0 * np.exp(-(a / (0.06 + 0.06 * sm(0.1, -0.2, v))) ** 2) * sm(-0.24, -0.17, v) * sm(0.36, 0.2, v)
        lips = 2.6 * np.exp(-((v + 0.37 - 0.05 * np.cos(a * 8)) / 0.030) ** 2) * sm(0.30, 0.16, a) + 2.6 * np.exp(-((v + 0.455) / 0.034) ** 2) * sm(0.24, 0.1, a) - 1.6 * np.exp(-((v + 0.41 - 0.02 * np.cos(a * 8)) / 0.010) ** 2) * sm(0.3, 0.2, a)
        chin = 2.4 * np.exp(-((a / 0.18) ** 2 + ((v + 0.68) / 0.11) ** 2))
        H = H + (socket + eyes + brow + nose + lips + chin) * sm(1.0, 0.9, rho) + crat * 1.3 - 2.0 * cracks(P, 60, 4, 2, 0.5) + 0.4 * fbm(P, 7, 3)
        return dict(h=np.minimum(H, 19), keep=rho < 0.99, part=0.4, shade=0.82 + 0.18 * dome)
    h.field("x", -60, 60, 80, 200, 0.95, moon, "Shell")
    band(h, T(0, 0, 140) @ RY(90), 58, 66, 12, 130, marks=48)
    for i in range(12):
        k.lathe([(4.6, 0), (3.4, 6), (0, 24 if i % 2 else 15)], 10, M=T(1, 0, 140) @ RY(90) @ RZ(30 * i) @ RY(90) @ T(0, 0, 65), mat="Brass", ang=20)
    for i in range(9):
        a = math.radians(180 - 22.5 * i)
        y, z = math.cos(a) * 140, 128 + math.sin(a) * 140
        if i in (0, 8):
            z = 134
        phase = (i - 4) / 4.0
        lit, dark = h.slot("Shell"), h.slot("Starstone")

        def disc(D, phase=phase, i=i):
            e = D[..., 1] > (1 - 2 * abs(phase)) * np.sqrt(np.clip(1 - D[..., 2] ** 2, 0, 1)) * 1.0
            side = D[..., 1] if phase >= 0 else -D[..., 1]
            shine = side < (1 - 2 * abs(phase)) * np.sqrt(np.clip(1 - D[..., 2] ** 2, 0, 1))
            return dict(h=13 + 0.5 * fbm(D * 13, 5, i) + 0.6 * shine, mat=np.where(shine, lit, dark), part=0.1 * i, shade=1.0)
        h.globe(disc, 72, 44, M=T(6, y, z) @ SC(0.8, 1, 1))
        band(h, T(4, y, z) @ RY(90), 14, 18, 7, 60)
    for s in (-1, 1):
        k.sweep([(4, s * 140, z) for z in np.linspace(28, 122, 24)], 1.0, section=[(-5, -5), (4, -5), (5, -3), (5, 3), (4, 5), (-5, 5)], up=(0, 1, 0), mat="Brass", ang=30)
        studs(h, [(s * 100, 56, 5), (s * 72, 262, 3.6), (s * 168, 226, 4), (s * 168, 190, 2.8), (s * 40, 48, 3)], -9)


# ---------------------------------------------------------------- Low walls, pillars

def low_rail(h, seed, posts):
    h.sill = "Starstone"
    h.k.box((18, 398, 30), (0, 0, 24), c=0, sh=0.5, part=0.0)
    js = (-96, 12, 104)
    ys = [-200, *js, 200]
    for z0, z1, w in ((0, 13, 18.5), (47, 58, 20)):
        for i, (a, b) in enumerate(zip(ys, ys[1:])):
            h.stone((-w, a + (0.5 if i else 0), z0), (w, b - (0.5 if i < 3 else 0), z1), 1.7, r=2.2, rough=0.5, bites=1.2, corners=1.1, split=0.8, skip=("-z",), rim=(("-y",) if i == 0 else ()) + (("+y",) if i == 3 else ()), seed=seed + i + z0)
    posts()
    h.k.sweep([(0, y, 58.6) for y in np.linspace(-200, 200, 70)], 1.0, section=[(-1, -3.6), (0.8, -3.6), (1.2, -2.6), (1.2, 2.6), (0.8, 3.6), (-1, 3.6)], up=(1, 0, 0), mat="Brass", part=0.0, ang=30)
    h.grow = lambda P: 0.4 * (1 - sm(0, 36, P[:, 2] + 12 * pn(P, 30, 3))) + 0.2 * sm(0.1, 0.5, pn(P, 50, 6))


def low_balusters(h):
    def posts():
        for i in range(16):
            y = -187.5 + 25 * i
            if i == 10:
                continue
            for s in (-1, 1):
                h.k.lathe([(6.2, 0), (7.2, 1.2), (7.2, 3), (4.4, 6), (3.4, 9), (5.6, 14), (7, 18), (5.8, 23), (3.4, 27), (4.4, 30), (7.2, 32), (7.2, 34)], 36, (s * 10, y, 13), mat="Brass", ang=50, lobe=lambda a, t: 1 + 0.03 * math.cos(9 * a))
    low_rail(h, 31, posts)
    for i in range(8):
        h.k.lathe([(3.4, 0), (2.6, 0.7), (0, 1.0)], 8, (0, -175 + 50 * i, 59), mat="Crystal", sh=1.1, ang=10)


def low_phases(h):
    def posts():
        for i in range(8):
            y = -175 + 50 * i
            for s in (-1, 1):
                h.stone((s * 13 - 4, y - 23, 14), (s * 13 + 4, y + 23, 46), 1.5, r=1.6, rough=0.4, bites=1, corners=1, split=0.7, skip=("-z", "+z"), seed=i + 40 * s)
                m = T(s * 16.6, y, 30) @ RY(90 * s)
                band(h, m, 9.5, 13, 3, 60)
                e = i - 3.5
                h.globe(lambda D, e=e: dict(h=9 + 0.3 * fbm(D * 9, 4, 2), mat=np.where(D[..., 0] * s < e * 0.26, h.slot("Shell"), h.slot("Starstone")), part=0.3), 48, 30, M=m @ SC(1, 1, 0.26))
    low_rail(h, 32, posts)


def low_broken(h):
    def posts():
        rng = np.random.default_rng(4)
        for i in range(8):
            y = -175 + 50 * i
            if i in (3, 4):
                continue
            for s in (-1, 1):
                h.stone((s * 12 - 5, y - 22, 14), (s * 12 + 5, y + 22, 46), 1.5, r=1.6, rough=0.4, bites=1.6, corners=1.6, split=0.9, skip=("-z", "+z"), seed=i + 40 * s)
                h.k.sweep([(s * 17.4, y - 15, 20), (s * 17.4, y, 41), (s * 17.4, y + 15, 20), (s * 17.4, y - 15, 20)], 0.9, 8, mat="Brass")
        burst(h, rng, (0, 0, 14), (0.1, 0.1, 1), 9, 33, 7.0, spread=0.9)
        burst(h, rng, (9, -26, 14), (0.5, 0, 0.8), 6, 24, 5.0, spread=0.9)
        burst(h, rng, (-9, 28, 14), (-0.5, 0, 0.8), 6, 24, 5.0, spread=0.9)
    low_rail(h, 33, posts)


def pillar_ends(h, seed):
    capital(h, "Brass", 8, 0.62, 2.4, middle="Crystal")
    for z0, z1 in ((0, 16), (302, 318.2)):
        h.stone((-45, -45, z0), (45, 45, z1), 1.7, r=2.6, rough=0.6, bites=1.4, corners=1.2, split=0.8, skip=("-z",), seed=seed + z0, bend=lambda X: halls.octagon(X, 45, 22))
    h.k.lathe([(38, 16), (41, 17), (41.6, 19), (41, 22), (36, 26), (33, 29), (33, 32), (30, 34)], 120, mat="Brass", ang=40)
    h.k.lathe([(28, 280), (32, 283), (35, 288), (40, 292), (42, 297), (42, 300), (40, 302)], 120, mat="Brass", ang=40)
    h.k.ticks(42, 72, (1.0, 1.2, 4.4), 297, long_every=6, mat="Starstone", sh=0.5)
    h.grow = lambda P: 0.4 * (1 - sm(0, 80, P[:, 2] + 24 * pn(P, 34, 3))) + 0.2 * sm(0.1, 0.5, pn(P, 50, 6))


def pillar_spiral(h):
    pillar_ends(h, 41)
    brass = h.slot("Brass")

    def radius(a, z):
        P = np.stack([np.cos(a) * 27, np.sin(a) * 27, z], -1)
        t = (z - 34) / 246
        wind = (a / TAU - t * 2.25) % 1
        d = np.minimum(wind, 1 - wind) * 246 / 2.25
        facet = np.abs((a / TAU * 12) % 1 - 0.5) * 2
        body = 28.4 - 2.4 * np.sin(math.pi * np.clip(t, 0, 1)) - 0.9 * facet
        return body + ridge(d, 4.4, 3.6) - 1.0 * sm(6, 4.6, d) * (d > 4.4) - 2.2 * cracks(P, 64, 3, 2.0, 0.5) + 0.35 * fbm(P, 9, 4) - 6 * np.clip(fbm(P, 30, 6, 3) - 0.18, 0, 1) * (d > 6)
    n0 = len(h.M)
    P = h.drum(radius, 33, 282, 190, 200)
    f = h.F[n0] - (h.count - len(P))
    a, z = np.arctan2(P[:, 1], P[:, 0]), P[:, 2]
    wind = (a / TAU - (z - 34) / 246 * 2.25) % 1
    on = np.minimum(wind, 1 - wind) * 246 / 2.25 < 4.4
    h.M[n0] = np.where(on[np.minimum(f, len(P) - 1)].all(1), brass, h.M[n0])
    for i in range(18):
        z = 46 + 12.8 * i
        a = 360 * 2.25 * (z - 34) / 246
        m = RZ(a) @ T(31.4 - 2.4 * math.sin(math.pi * (z - 34) / 246), 0, z) @ RY(90)
        r = 4.2 if i % 3 == 0 else 2.6
        h.k.lathe([(r * 1.4, -1), (r * 1.4, 0.4), (r, 0.6)], 24, M=m, mat="Brass", ang=40)
        h.k.lathe([(r, 0), (r * 0.8, r * 0.5), (0, r * 0.9)], 8, M=m, mat="Crystal" if i % 6 else "Amber", ang=10, sh=1.05)


def pillar_open(h):
    """The shaft broke and does not know it: rings of brass hold the pieces apart, and light stands between them."""
    pillar_ends(h, 42)
    rng = np.random.default_rng(9)
    bits = ((34, 92, 0, 0), (104, 150, 2.4, 5), (162, 214, -2.2, -4), (226, 282, 0, 0))
    for i, (z0, z1, dx, lean) in enumerate(bits):
        def radius(a, z, z0=z0, z1=z1, i=i):
            P = np.stack([np.cos(a) * 27, np.sin(a) * 27, z], -1)
            facet = np.abs((a / TAU * 12) % 1 - 0.5) * 2
            v = np.minimum(z - z0, z1 - z)
            raw = (i > 0) * sm(9, 0, z - z0) + (i < 3) * sm(9, 0, z1 - z)
            return 27.5 - 0.9 * facet - 1.6 * cracks(P, 50, 3 + i, 2, 0.6) + 0.35 * fbm(P, 9, 4) - raw * (3 + 9 * np.clip(fbm(P, 14, i + 3), 0, 1)) - 5 * np.clip(fbm(P, 24, 6, 3) - 0.16, 0, 1)
        h.drum(radius, z0, z1, 150, int((z1 - z0) / 1.4), bend=lambda P, dx=dx, lean=lean, zm=(z0 + z1) / 2: P + np.stack([dx + (P[:, 2] - zm) * math.radians(lean), dx * 0.5 + 0 * P[:, 0], 0 * P[:, 0]], -1),
               top=lambda P, i=i: 2.6 * facets(P, 13, i, 0.5) * (i < 3))
    h.k.tube(7, 250, (0, 0, 33), seg=24, mat="Amber", sh=0.8)
    for z in (98, 156, 220):
        band(h, T(0, 0, z) @ RX(rng.uniform(-9, 9)) @ RY(rng.uniform(-9, 9)), 36, 42, 5, 110, marks=48)
        burst(h, rng, (0, 0, z - 3), (0.6, 0.5, 0.5), 5, 26, 4.4, spread=1.4)
        burst(h, rng, (0, 0, z - 3), (-0.6, -0.4, 0.4), 5, 26, 4.4, spread=1.4)
    for a in (50, 170, 290):
        p = polar(38.6, a)
        h.k.sweep([(p[0], p[1], z) for z in np.linspace(24, 294, 40)], 1.9, 14, mat="Brass")


# ---------------------------------------------------------------- Floors

def polished(U, V, inside, own, seed, still, chip=0.5):
    r, j = stone_relief(U, V, inside, own, seed, r=1.5, joint=2.6, proud=0.35, rough=0.32, chip=chip, split=0.7, crack=0.75, still=still, tilt=0.004)
    return r, j


def star_floor(h, fn, res=1.45):
    halls.slab_under(h, "Starstone")
    return h.field("z", -200, 200, -200, 200, res, fn)


def floor_arcs(h):
    def fn(U, V):
        P = np.stack([U, V], -1)
        still = halls.tile_calm(U, V, 30)
        cu, cv = 200 - np.abs(U), 200 - np.abs(V)             # distance from the corner of the tile
        rho = np.hypot(cu, cv)
        cross = np.minimum(np.abs(U), np.abs(V))
        inner = rho < 95
        inside = np.where(inner, 92.5 - rho, np.minimum(cross - 1.4, rho - 97.5))
        q = (U > 0) * 1 + (V > 0) * 2 + inner * 4
        own = np.random.default_rng(3).random((8, 4))[q]
        r, j = polished(U, V, inside, own, 41, still)
        out = dict(h=r - 0.5, shade=1 - 0.4 * j, part=np.where(inner, 0.0, 0.05 + 0.9 * own[..., 0]) * (still > 0), mat=np.zeros(U.shape, int))
        inlay(h, out, rho - 95, 2.3, 0.6, base=0.0)
        inlay(h, out, np.where(rho > 95, cross, 99), 1.4, 0.5, base=0.0)
        inlay(h, out, rho - 62, 0.8, 0.4, base=0.1)
        mid = np.hypot(U, V)
        s = star(U, V, 8, 15, 36)
        out["h"] = np.where(s > 0, 0.2 + 1.3 * s, out["h"])
        out["mat"] = np.where(s > 0, h.slot("Brass"), out["mat"])
        out["h"] = np.minimum(out["h"], 1.6)
        return out
    height = star_floor(h, fn)
    k = h.k
    k.lathe([(8, 0), (8, 1.6), (6, 2.2), (0, 2.4)], 8, mat="Crystal", ang=10, sh=1.05)
    for q in range(4):
        for r, a in ((62, 22), (62, 68), (30, 45)):
            p = polar(r, a)
            x, y = 200 - p[0], 200 - p[1]
            for _ in range(q):
                x, y = -y, x
            k.lathe([(3.2, -0.4), (3.2, 0.6), (2.4, 1.0), (0, 1.3)], 20, (x, y, 0), mat="Crystal" if r > 40 else "Brass", ang=30)
    halls.loose(h, height, 4, 10, (2, 5), ("Starstone", "Crystal"))


def floor_dial(h):
    halls.slab_under(h, "Starstone")
    ss = h.slot("Starstone")

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = halls.tile_calm(U, V, 26)
        rho, a = np.hypot(U, V), np.degrees(np.arctan2(V, U)) % 360
        out = dict(h=-0.6 + 0.2 * fbm(P, 30, 3) - 1.1 * cracks(P, 90, 5, 1.8, 0.5) * still, shade=np.ones(U.shape), part=np.zeros(U.shape), mat=np.full(U.shape, ss))
        for i, (r0, r1, n, spin) in enumerate(((150, 172, 24, 0), (112, 144, 12, 11), (64, 104, 8, 4), (18, 56, 6, 0))):
            seg = ((a + spin) / 360 * n) % 1
            along = np.minimum(seg, 1 - seg) * math.radians(360 / n) * rho
            d = np.minimum(np.minimum(rho - r0, r1 - rho), along - 0.8)
            on = d > 0
            tone = np.random.default_rng(i).random(n)[np.minimum(n - 1, np.floor(((a + spin) / 360 * n) % n).astype(int))]
            H = 0.3 - 1.4 * sm(1.4, 0, d) + 0.18 * fbm(P, 20, i) + 0.12 * np.sin(rho * 2.2) * sm(0.3, -0.1, pn(P, 50, 4))
            slot_where(out, on, 0, H, 0.05 + 0.9 * tone, 0.86 + 0.14 * tone)
        for r, w in ((186, 7), (147, 2.6), (108, 3.6), (60, 3.2)):
            d = np.abs(rho - r) - w
            fine = np.abs((a / 2 + 0.5) % 1 - 0.5) * 2 * math.radians(1) * rho
            H = 0.6 + ridge(np.abs(rho - r) - w + 1.1, 1.1, 0.9) - (0.9 * sm(0.9, 0.4, fine) * (w > 5) * (np.abs(rho - r) < w - 2.6))
            slot_where(out, d < 0, 0, H, 0.5, 1.0)
        s = star(U, V, 12, 9, 17)
        slot_where(out, s > 0, h.slot("Amber"), 0.4 + 1.2 * s, 0.5, 1.0)
        out["h"] = np.minimum(out["h"], 1.8)
        return out
    height = h.field("z", -200, 200, -200, 200, 1.4, fn, "Brass")
    k = h.k
    for i, (r, a, q) in enumerate(((147, 30, 5), (108, 200, 6), (60, 100, 4), (186, 250, 5), (147, 130, 4))):
        p = polar(r, a)
        k.lathe([(q * 1.5, -0.5), (q * 1.5, 0.8), (q, 1.3)], 32, (p[0], p[1], 0), mat="Brass", ang=40)
        k.lathe([(q, 0.6), (q * 0.7, 1.8), (0, 2.2)], 8, (p[0], p[1], 0), mat="Crystal", ang=10, sh=1.05)
    halls.loose(h, height, 5, 8, (2, 4), ("Starstone", "Crystal"))


SIGNS = [(-84, -150, 4), (-30, -96, 3), (40, -120, 5), (74, -40, 3), (6, -10, 6), (-62, 38, 3.4), (-18, 92, 4.4), (58, 70, 3), (80, 150, 4)]
LINES = ((0, 1), (1, 2), (2, 3), (1, 4), (4, 5), (5, 6), (6, 7), (7, 8))


def floor_signs(h):
    st = []
    for x0, x1, ys in ((-200, -110, (0,)), (-110, 110, (-67, 67)), (110, 200, (0,))):
        yy = [-200, *ys, 200]
        for a, b in zip(yy, yy[1:]):
            st.append((x0, x1, a, b))

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = halls.tile_calm(U, V, 30)
        inside, who = np.full(U.shape, -9.0), np.zeros(U.shape, int)
        for i, (x0, x1, y0, y1) in enumerate(st):
            left = np.where(x0 == -200, 1e3, U - x0)
            right = np.where(x1 == 200, 1e3, x1 - U)
            low, high = (np.full(U.shape, 1e3) if y0 == -200 and abs(x0) != 200 and x1 != 200 else V - y0), (np.full(U.shape, 1e3) if y1 == 200 and abs(x0) != 200 and x1 != 200 else y1 - V)
            d = np.minimum(np.minimum(left, right), np.minimum(low, high)) - 0.7
            who, inside = np.where(d > inside, i, who), np.maximum(inside, d)
        own = np.random.default_rng(8).random((len(st), 4))[who]
        r, j = polished(U, V, inside, own, 44, still, 0.9)
        out = dict(h=r - 0.5, shade=(1 - 0.4 * j) * (0.86 + 0.14 * own[..., 1]), part=np.where(still < 0.3, 0.0, 0.05 + 0.9 * own[..., 0]), mat=np.zeros(U.shape, int))
        gone = pn(P, 36, 4) > 0.42
        for i, q in LINES:
            d = d_line(U, V, SIGNS[i][:2], SIGNS[q][:2])
            inlay(h, out, d, 1.0, 0.5, gone=gone, base=0.15)
        for x in (-110, 110):
            inlay(h, out, U - x, 1.7, 0.5, base=0.1)
        for x, y, q in SIGNS:                                 # each star is a small sun cut into the slab
            s = star(U - x, V - y, 8, q * 1.5, q * 3.4, 0.2)
            slot_where(out, s > 0, h.slot("Brass"), 0.1 + 1.0 * s, 0.5, 1.0)
        out["h"] = np.minimum(out["h"], 1.6)
        return out
    height = star_floor(h, fn)
    for i, (x, y, q) in enumerate(SIGNS):
        h.k.lathe([(q, 0.2), (q * 0.74, 1.6), (0, 2.2)], 8, (x, y, 0), mat="Crystal" if i % 3 else "Amber", ang=10, sh=1.05)
    halls.loose(h, height, 6, 14, (2, 5), ("Starstone", "Crystal"))


# ---------------------------------------------------------------- Landmark

def landmark(h):
    """The Long Eye: the vault's telescope, eight metres high, tipped back to a sky that is no longer there."""
    k = h.k
    rng = np.random.default_rng(91)
    for step, (r0, r1, z0, z1, n) in enumerate(((210, 325, 0, 34, 24), (60, 232, 32, 70, 16))):
        for i in range(n):
            a = 360 / n * i + 5 * step
            halls.polar_block(h, r0, r1, a, a + 360 / n, z0, z1 - rng.uniform(0, 3), 5, i + 40 * step, r=4, rough=1.0, bites=1.2, corners=1.1, split=0.8, mat="Starstone")
    h.drum(lambda a, z: 72 + 0 * a, 20, 60, 90, 8, mat="Starstone", rings=30, top=lambda P: 1.6 * fbm(P, 26, 3) - 3.0 * cracks(P, 40, 4, 2.4, 0.5))
    k.lathe([(54, 58), (54, 63), (50, 65), (20, 67), (12, 66), (0, 66)], 192, mat="Brass", ang=35, lobe=lambda t, q: 0.34 + 0.66 * abs(math.cos(4 * t)) ** 2.4)
    k.ball(15, (0, 0, 66), 32, 20, mat="Crystal")
    band(h, T(0, 0, 72), 196, 228, 9, 240, "Brass", marks=144)
    band(h, T(0, 0, 72), 120, 140, 9, 200, "Brass", marks=72)
    # Two horns of stone carry the axle.
    for s in (-1, 1):
        def horn(inner, s=s):
            pts = curve([(40, s * 150, 60), (30, s * 168, 150), (0, s * 156, 260), (-10, s * 138, 360), (0, s * 132, 440)], 60)
            inner.tube(np.array([tuple(p) for p in pts]), [66, 50, 40, 36, 40], 34, rough=0.03, scale=30, flat=0.6)
            inner.tube(np.array([(0, s * 118, 430), (0, s * 164, 430)]), [58, 58], 44, rough=0.02, scale=30)
        h.fused(horn, 3.0, "Starstone", 2, rough=1.1, scale=24, layers=1.4, seed=5 + s)
        band(h, T(0, s * 170, 430) @ RX(-90 * s), 40, 62, 12, 120, marks=48)
        wheel(h, T(0, s * 186, 430) @ RX(-90 * s), 44, 6, "Brass", 8, "Brass")
        k.ball(26, (0, s * 178, 430), 40, 26, mat="Crystal")
        for q in range(3):
            studs_at = polar(238, 20 * s + 60 * q * s)
            k.lathe([(13, 0), (14, 3), (9, 10), (5, 40), (9, 56), (4, 62)], 40, (studs_at[0], studs_at[1], 70), mat="Brass", ang=50)
            k.ball(24, (studs_at[0], studs_at[1], 142), 32, 22, mat="Amber")
    # The barrel, towards +X and up.
    barrel = T(0, 0, 430) @ RY(37)

    def tube_r(a, z):
        P = np.stack([np.cos(a) * 100, np.sin(a) * 100, z], -1)
        base = np.interp(z, [-262, -250, -190, -186, -60, -54, 60, 64, 236, 240, 300, 312, 352, 360], [40, 56, 58, 74, 76, 92, 92, 84, 90, 108, 112, 124, 128, 122])
        rib = 5 * sm(5, 4, np.abs((z + 40) % 58 - 29)) * (z > -180) * (z < 236)
        t = (a * 24 / TAU + 0.5) % 1 - 0.5
        nail = np.sqrt(np.clip(1 - (np.hypot(t * 90 * TAU / 24, (z + 40) % 58 - 40) / 3.0) ** 2, 0, 1)) * 2.6 * (z > -180) * (z < 236)
        cut = 1.6 * np.cos(a * 16) * ((z > 244) & (z < 298))
        dent = -16 * np.exp(-(((a - 2.2) / 0.5) ** 2 + ((z - 120) / 46) ** 2))
        return base + rib + nail + cut + dent + 0.9 * fbm(P, 60, 3)
    h.drum(tube_r, -262, 360, 260, 380, mat="Brass", bend=lambda P, m=np.array(barrel): P @ m[:3, :3].T + m[:3, 3], shade=0.95, part=0.4)
    band(h, barrel @ T(0, 0, 362), 92, 124, 14, 200, "Brass", marks=0)

    def lens(D):
        P = D * 96
        a, b, _, _ = cells(P + 14 * pn(P, 40, 3)[..., None], 62, 8)
        line = (b - a) < 2.0
        return dict(h=96 - 3.0 * line + 0.6 * facets(P, 30, 4, 0.2), mat=np.full(D.shape[:2], h.slot("Crystal")), shade=np.where(line, 0.6, 1.0), part=0.5)
    h.globe(lens, 180, 90, M=barrel @ T(0, 0, 350) @ SC(1, 1, 0.34))
    k.lathe([(40, -262), (30, -270), (30, -300), (36, -306), (36, -316), (22, -318), (0, -316)], 80, M=barrel, mat="Brass", ang=40)
    k.lathe([(22, -317), (10, -322), (0, -323)], 40, M=barrel, mat="Amber")
    for side in (0, 180):                                     # finder and counterweight
        m = barrel @ RZ(side) @ T(106, 0, 0)
        k.lathe([(0, -120), (11, -120), (13, -116), (11, -108), (11, 90), (16, 96), (18, 120), (13, 122), (0, 118)], 48, M=m, mat="Brass", ang=40)
        for z in (-60, 40):
            k.box((26, 12, 12), M=m @ T(-14, 0, z), c=2, mat="Brass")
    gear(h, T(0, -100, 430) @ RX(90), 96, 60, 14, "Brass", 8, "Brass")
    gear(h, T(40, -100, 316) @ RX(90), 27, 17, 14, "Brass", 5, "Brass")
    for i in range(11):                                       # crystal that grew where the light was gathered
        a = rng.uniform(0, TAU)
        q = rng.uniform(60, 180)
        burst(h, rng, (math.cos(a) * q, math.sin(a) * q, 68), (math.cos(a) * 0.3, math.sin(a) * 0.3, 1), 6, 90 * rng.uniform(0.5, 1), 13, spread=0.5)
    h.grow = lambda P: 0.4 * (1 - sm(20, 160, P[:, 2] + 50 * pn(P, 80, 3)))


PIECES = {
    "SM_Star_Wall_HD": (wall_charts, 6400, 1024),
    "SM_Star_Wall_HD2": (wall_orrery, 6800, 1024),
    "SM_Star_Wall_HD3": (wall_fallen, 6400, 1024),
    "SM_Star_WallAlt_HD": (alt_rings, 7400, 1024),
    "SM_Star_WallAlt_HD2": (alt_astrolabe, 7400, 1024),
    "SM_Star_WallAlt_HD3": (alt_moons, 7400, 1024),
    "SM_Star_WallLow_HD": (low_balusters, 3600, 1024),
    "SM_Star_WallLow_HD2": (low_phases, 3600, 1024),
    "SM_Star_WallLow_HD3": (low_broken, 3400, 1024),
    "SM_Star_Pillar_HD": (pillar_spiral, 4400, 1024),
    "SM_Star_Pillar_HD2": (pillar_open, 4600, 1024),
    "SM_Star_Floor_HD": (floor_arcs, 3400, 1024),
    "SM_Star_FloorAlt_HD": (floor_dial, 4000, 1024),
    "SM_Star_FloorPath_HD": (floor_signs, 3600, 1024),
    "SM_Star_Landmark_HD": (landmark, 16000, 1024),
}
NEW = {"SM_Star_Landmark": ((660, 660, 820), "Starstone", "Off")}
