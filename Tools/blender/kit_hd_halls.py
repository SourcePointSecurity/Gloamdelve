"""The Drowned Halls in detail: weathered slate courses, a graduated brass rule, running waves under the coping.

What all tall walls share where they meet (y = -200, 200): foot 0-46, courses at 50, 96, 140, 188, 228, brass rule 228-246, wave frieze 246-286,
coping 286-320. The courses 96-140 and 188-228, the foot and the coping run on into the next wall without a joint.
"""
import math

import numpy as np
from mathutils import Matrix, Vector

import kit_hd_core as hc
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar
from kit_hd_core import (Stones, cells, cracks, d_arch, d_box, d_disc, d_line, d_path, facets, fbm, mix, pn, ridge, scroll, shell_spiral, sm, star,
                         stone_relief, terraces)

FACE = 8.0                                                    # where the plain courses stand


def calm(U, reach=26.0):
    return sm(0, reach, 200 - np.abs(U))


def wave_frieze(U, W, v0, v1, step=50.0):
    """Running waves: a coil in every step, thrown forward, on a hollow ground. 0..1."""
    u = (U + 200) % step - step * 0.46
    v = W - (v0 + v1) / 2
    r = (v1 - v0) * 0.44
    coil = scroll(u, v + 1.0, r, 1.75, 0.52)
    back = sm(1.0, -1.0, np.abs(v + r * 0.86 + 2.5 * np.cos((U + 200) / step * hc.TAU)) - 2.4)
    return np.maximum(coil, back)


def courses(h, seed, rich=1.0):
    st = Stones(seed)
    for v0, v1, across in ((50, 96, False), (96, 140, True), (140, 188, False), (188, 228, True)):
        st.random_course(v0, v1, 62, 104, across, first=(44, 92))
    foot = Stones(seed + 50).random_course(0, 47, 88, 140, True, first=(60, 110))
    top = Stones(seed + 90).random_course(246, 286, 120, 170, True, first=(70, 120))

    def base(U, W):
        still = calm(U)
        who, inside, own, mu, mv, rim = st.read(U, W, 1.0, 1.6, seed)
        relief, joint = stone_relief(U, W, inside, own, seed, r=4.2, joint=5.0, proud=2.6, rough=1.25, chip=1.0, still=still, mu=mu, mv=mv)
        H = FACE + relief
        part = np.where(rim, 0.0, 0.05 + 0.9 * own[..., 0])
        shade = 1 - 0.45 * joint
        # Foot, with a weathered slope on top.
        whof, inf, ownf, fu, fv, rimf = foot.read(U, W, 1.0, 1.8, seed + 7)
        rf, jf = stone_relief(U, W, inf, ownf, seed + 9, r=4.5, joint=4.5, proud=1.0, rough=1.2, chip=1.15, still=still, mu=fu, mv=fv)
        F = 17.4 + rf - np.maximum(0, W - 38) * 1.05
        low = (F > H) & (W < 52)
        H = np.where(low, F, H)
        part = np.where(low, np.where(rimf, 0.0, 0.05 + 0.9 * ownf[..., 0]), part)
        shade = np.where(low, 1 - 0.45 * jf, shade)
        # Frieze.
        whot, int_, ownt, tu, tv, rimt = top.read(U, W, 0.5, 1.2, seed + 3)
        rt, jt = stone_relief(U, W, int_, ownt, seed + 13, r=2.0, joint=3.0, proud=0.5, rough=0.55, chip=0.8, still=still, mu=tu, mv=tv)
        waves = wave_frieze(U, W, 246, 286)
        rub = 1 - 0.75 * sm(0.10, 0.45, pn(np.stack([U, W], -1), 48, seed + 60)) * still
        Fr = 9.5 + rt + 4.6 * waves * rub
        up = W > 245.5
        H = np.where(up, Fr, H)
        part = np.where(up, np.where(rimt, 0.0, 0.05 + 0.9 * ownt[..., 0]), part)
        shade = np.where(up, (1 - 0.4 * jt) * (0.72 + 0.28 * waves), shade)
        return dict(h=H, part=part, shade=shade, mat=np.zeros(U.shape, int))
    return base


def brass_rule(h, U, W, out, seed, gone=()):
    """The observatory's rule, let into the stone: two rails, long and short marks, dents. gone: places (from, to) where it was torn off."""
    v = W - 237
    band = np.abs(v) < 9
    rail = np.maximum(ridge(np.abs(v) - 7.2, 1.9, 2.6), 0)
    a = (U + 200) % 12.5 - 6.25
    long = (np.floor((U + 200) / 12.5) % 4) == 0
    mark = sm(1.5, 0.7, np.abs(a)) * sm(0.3, -0.5, np.abs(v + np.where(long, 0.0, 2.6)) - np.where(long, 5.2, 2.6))
    dent = 0.9 * np.clip(pn(np.stack([U, W], -1), 17, seed + 70), -1, 0) * calm(U)
    H = 12.4 + rail + 1.0 * mark + dent
    torn = np.zeros(U.shape, bool)
    for a0, a1 in gone:
        edge = 5 * pn(np.stack([U, W], -1), 9, seed + 71)
        torn |= (U > a0 + edge) & (U < a1 + edge)
    groove = 5.5 + 1.2 * fbm(np.stack([U, W], -1), 10, seed + 72)
    out["h"] = np.where(band, np.where(torn, groove, H), out["h"])
    out["mat"] = np.where(band & ~torn, h.slot("Brass"), out["mat"])
    out["part"] = np.where(band, 0.0, out["part"])
    out["shade"] = np.where(band, np.where(torn, 0.6, 1 - 0.35 * mark), out["shade"])
    return out


def coping(h, seed, lost=(), z0=285.0, z1=320.0, joints=None, res=2.0):
    """Heavy cap stones; the outer ones run on into the next wall. lost: numbers of the stones that fell."""
    rng = np.random.default_rng(seed)
    joints = joints or [-118 + rng.uniform(-14, 14), -30 + rng.uniform(-14, 14), 58 + rng.uniform(-14, 14), 128 + rng.uniform(-8, 8)]
    ys = [-200, *joints, 200]
    for i, (a, b) in enumerate(zip(ys, ys[1:])):
        rim = (("-y",) if i == 0 else ()) + (("+y",) if i == len(ys) - 2 else ())
        if i in lost:
            continue
        ga, gb = 0 if i == 0 else 0.8, 0 if i == len(ys) - 2 else 0.8

        def groove(X, N):                                     # a drip line cut along the front, and a rounded roll above it
            return -2.6 * sm(1.6, 0.4, np.abs(X[:, 2] - (z0 + 9))) * (N[:, 0] > 0.8)
        h.stone((-20, a + ga, z0), (20, b - gb, z1), res, r=5.5, rough=1.15, bites=1.5, corners=1.0, skip=("-z",), rim=rim, seed=seed + i * 3.1, carve=groove,
                shade=0.94 + 0.06 * (i % 2), crack=0.55)


def back(h, top=290.0):
    h.k.box((13, 400, top), (-13.5, 0, top / 2), c=0, sh=0.4, part=0.0)


def moss(top=95.0, much=0.95):
    """Growth climbs from the floor, and sits on what lies level high up."""
    return lambda P: much * (1 - sm(0, top, P[:, 2] + 26 * pn(P, 44, 3))) + 0.45 * sm(0.1, 0.5, pn(P, 60, 9)) * sm(250, 300, P[:, 2])


def finish_wall(h, seed, base, change=None, gone=(), lost=(), colony=130, groups=6, res=1.3):
    """Everything the tall walls share."""
    h.sill = "Slate"
    back(h)

    def whole(U, W):
        out = brass_rule(h, U, W, base(U, W), seed, gone)
        if change:
            change(U, W, out)
        return out
    height = h.field("x", -200, 200, 0, 287, res, whole, skirt=-9.0)
    coping(h, seed + 5, lost)
    if colony:
        h.colony(height, -196, 196, 2, 104, colony, (1.7, 5.4), groups)
    h.grow = moss()
    return height


def drips(h, height, places, seed=0):
    """Lime that ran down from the coping and hardened: thin fused curtains."""
    rng = np.random.default_rng(seed)

    def make(inner):
        for u, v, long, r in places:
            for _ in range(5):
                x = u + rng.normal() * r * 1.4
                L = long * rng.uniform(0.45, 1.0)
                n = 14
                z = np.linspace(v, v - L, n)
                y = x + np.cumsum(rng.normal(size=n)) * 0.5
                H = height(y, z)
                for _ in range(3):
                    H = np.maximum(H, np.convolve(np.pad(H, 1, "edge"), np.ones(3) / 3, "valid"))
                inner.tube(np.stack([H + 0.4, y, z], -1), [r * 0.8, r * 0.55, r * 0.7, r * 0.3], 10, rough=0.1)
    h.fused(make, 1.0, "Shell", 3, 0.95, 0.25, rough=0.25, scale=5, wear=0.4)


# ---------------------------------------------------------------- Plain walls

def wall_lamp(h):
    """A lamp in a shell-headed niche, with a carved frame."""
    seed, cu = 11, -14.0
    base = courses(h, seed)

    def niche(U, W, out):
        u = U - cu
        d = d_arch(u, W, 31, 158, 0.0)
        inside = d < 0
        a = np.arctan2(W - 158, np.abs(u))
        rho = np.hypot(u, W - 158)
        deep = np.sqrt(np.clip(1 - (u / 31.5) ** 2, 0, 1)) * 17   # round in plan
        head = np.sqrt(np.clip(1 - (rho / 31.5) ** 2, 0, 1)) * 17
        flute = 2.6 * np.abs(np.sin(a * 6.5)) * sm(4, 26, rho)
        inner = np.where(W > 158, FACE + 2 - head - flute * 0.8 + 1.2, FACE + 2 - deep) + 0.5 * fbm(np.stack([U, W], -1), 16, 3)
        floor = W < 98
        frame = np.maximum(ridge(d - 5.0, 3.4, 4.6), ridge(d - 10.6, 1.7, 2.4))
        frame = frame * ((W > 98) | (d > 200))
        ground = np.minimum(out["h"], FACE + 0.6)
        d = np.where(W < 88, 1e3, d)
        inside = d < 0
        H = np.where(d < 13.4, np.maximum(ground, FACE + 1.4 + frame), out["h"])
        H = np.where(inside & ~floor, inner, H)
        # Sill with a little frieze of beads.
        sill = d_box(u, W, 50, 7.5, 2, 0, 90.5)
        bead = ridge(np.hypot((u + 4) % 8 - 4, W - 87.5), 2.7, 2.6)
        H = np.where(sill < 0, 14.6 + 1.8 * sm(0, -3, sill) - 2.4 * sm(83, 81, W) + np.where((W > 84) & (W < 91), bead - 1.6, 0) + 0.6 * fbm(np.stack([U, W], -1), 14, 9), H)
        # Keystone: a wedge with a half-shut eye.
        key = np.maximum(np.abs(u) - (7 + (W - 184) * 0.16), np.abs(W - 197) - 15)
        lid = d_disc(u, W, 8.4, 0, 190.5)
        eye = np.maximum(lid, d_disc(u, W, 8.4, 0, 199.5))
        H = np.where(key < 0, 15.2 + 1.6 * sm(0, -2.5, key) + np.where(eye < 0, 1.6 * sm(0, -3, eye) - 1.4 * sm(0.9, 0.2, np.abs(W - 195 + 0.03 * u * u)), -1.6 * sm(1.8, 0.4, np.abs(eye))), H)
        near = (d < 13.4) | (sill < 0) | (key < 0)
        out["h"] = H
        out["part"] = np.where(near, 0.42, out["part"])
        out["shade"] = np.where(inside & ~floor, 0.74, np.where(near, 1.0, out["shade"]))
    height = finish_wall(h, seed, base, niche, colony=150)
    k = h.k
    m = T(2.5, cu, 98)
    k.lathe([(11, 0), (11.5, 1.5), (10, 3), (6, 4), (3.2, 6), (2.6, 12), (4.4, 14), (3, 16), (7, 19), (9, 21.5), (9.4, 24), (8, 24)], 36, M=m, mat="Brass", ang=50)
    k.lathe([(0, 23), (6.4, 24.5), (8.6, 32), (7.6, 42), (4.4, 50), (2.0, 53), (0, 53.4)], 28, M=m, mat="Amber", ang=80)
    for a in range(0, 360, 60):
        k.sweep(curve([polar(8.8, a, 23), polar(10.4, a, 34), polar(8.2, a, 46), polar(2.2, a, 56)], 12), 0.75, 8, mat="Brass", M=m)
    k.lathe([(0, 55), (4, 55.4), (4.8, 57), (2.4, 59.5), (1.0, 62), (1.6, 63.4), (0, 65)], 20, M=m, mat="Brass", ang=60)
    h.root(height, (92, 283), 210, 4.2, -96, 21, sway=1.2)
    h.root(height, (150, 283), 120, 3.0, -84, 23, forks=1)


def wall_arcade(h):
    """Two blind arches on small columns. In one a chambered shell, in the other the star of the compass."""
    seed = 12
    base = courses(h, seed)
    mids, w, spring = (-86.0, 86.0), 62.0, 142.0

    def arches(U, W, out):
        P = np.stack([U, W], -1)
        H, part, shade = out["h"], out["part"], out["shade"]
        for i, cu in enumerate(mids):
            u = U - cu
            d = d_arch(u, W, w, spring)
            zone = (d < 17) & (W > 58)
            a = np.arctan2(W - spring, u)
            # Wedge stones round the head.
            n = 15
            t = (np.clip(a, 0, math.pi) / math.pi * n) % 1.0
            gap = np.minimum(t, 1 - t) * (np.hypot(u, W - spring) * math.pi / n)
            turn = np.floor(np.clip(a, 0, math.pi - 1e-6) / math.pi * n)
            proud = 0.9 * (hc.nhash(turn.astype(int), np.full(U.shape, i), np.full(U.shape, 3), 4) - 0.5) + np.where(turn == 7, 2.6, 0)
            wedge = 11.4 + proud + 2.2 * sm(16.5, 11, d) * sm(0.5, 4, d) - 3.4 * sm(1.6, 0.2, gap) + 0.8 * facets(P, 10, 5 + i, 0.1) + 0.7 * fbm(P, 15, 8)
            H = np.where(zone & (W > spring) & (d > 0), wedge, H)
            part = np.where(zone & (W > spring) & (d > 0), 0.05 + 0.06 * turn, part)
            H = np.where((d > 0) & (d < 17) & (W > 58) & (W <= spring), np.minimum(H, 7.0), H)
            # The panel.
            panel = -8.5 + 0.9 * fbm(P, 30, 21 + i) + 0.6 * facets(P, 15, 31, 0.08) - 1.8 * cracks(P, 80, 41 + i, 2.0, 0.7)
            v = W - 134
            if i == 0:
                r = 53.0
                c, s = math.cos(0.5), math.sin(0.5)
                x, y = (u + 2) * c + (v + 5) * s, -(u + 2) * s + (v + 5) * c
                rel = shell_spiral(x, y, r)
                out_ring = sm(2.2, 0, np.abs(np.hypot(u + 2, v + 5) - 58))
                rise = 8.2 * rel * sm(0, 6, r + 2 - np.hypot(u + 2, v + 5)) + 1.5 * out_ring
            else:
                big, small_ = star(u, v, 8, 14, 52), star(u, v, 8, 14, 34, math.pi / 8)
                rho = np.hypot(u, v)
                rise = np.maximum(np.maximum(9.5 * big, 6.5 * small_), 2.4 * sm(2.4, 1.0, np.abs(rho - 55)))
                rise = np.maximum(rise, 7.8 * sm(9, 7, rho) - 3.4 * sm(6, 0, rho))
                tick = np.abs((np.arctan2(v, u) / hc.TAU * 48) % 1 - 0.5) * rho * hc.TAU / 48
                rise = np.maximum(rise, 1.6 * sm(1.6, 0.8, tick) * (np.abs(rho - 48) < 3.6))
            worn = 1 - 0.55 * sm(0.0, 0.5, pn(P, 34, 51 + i))
            inner = panel + rise * worn
            sill = W < 66
            d = np.where(W < 58, 1e3, d)
            out["mat"] = np.where((d < 0) & ~sill & (rise > 1.6), h.slot("Shell" if i == 0 else "Brass"), out["mat"])
            H = np.where((d < 0) & (W > 58), np.where(sill, np.maximum(4 - (W - 58) * 1.3, panel), inner), H)
            part = np.where(d < 0, 0.33 + 0.3 * i, part)
            shade = np.where(d < 0, 0.85 + 0.15 * np.clip(rise / 7, 0, 1), shade)
        out.update(h=H, part=part, shade=shade)
    height = finish_wall(h, seed, base, arches, colony=120)
    k = h.k
    for cu, both in ((0, True), (-158, False), (158, False)):
        def shaft(a, z):
            t = (z - 74) / 60
            return 6.4 - 0.7 * t - 0.75 * np.abs(np.sin(a * 5 + z * 0.075)) ** 0.6 + 0.35 * pn(np.stack([np.cos(a) * 6, np.sin(a) * 6 + cu, z], -1), 9, 3)
        h.drum(shaft, 74, 130, 72, 44, (9.5, cu), shade=0.98)
        k.lathe([(9.5, 58), (9.8, 63), (8.8, 64.5), (9.4, 67), (8.6, 69), (7.0, 70), (7.6, 72.5), (6.6, 75)], 40, (9.5, cu, 0), ang=50)
        k.lathe([(5.8, 129), (7, 130.5), (6.2, 132.5), (7.6, 137), (10, 140.5), (10, 146), (9, 147.5)], 40, (9.5, cu, 0), ang=50, lobe=lambda a, t: 1 + 0.05 * math.cos(8 * a) * (0.3 < t < 0.9))
    for s in (-1, 1):                                         # rosettes above the columns
        m = T(13.0, 0, 196) @ RY(90)
    k.lathe([(12, 0), (12.5, 2), (10.5, 3.6), (9, 2.2), (0, 2.2)], 40, M=m, mat="Brass", ang=40)
    for a in range(0, 360, 45):
        k.ball((9.6, 4.2, 3.4), M=m @ RZ(a) @ T(5.2, 0, 2.4), seg=14, rows=8, mat="Brass")
    k.ball((5, 5, 5), M=m @ T(0, 0, 3), seg=16, rows=10, mat="Amber")
    h.root(height, (30, 284), 90, 2.6, -70, 31, forks=1)


def wall_breach(h):
    """The facing has burst: rubble and roots behind it, a cap stone gone, the brass rule hanging in the hole."""
    seed = 13
    base = courses(h, seed)

    def hole(U, W, out):
        P = np.stack([U, W], -1)
        edge = 20 * fbm(P, 60, 61, 3) + 6 * facets(P, 20, 62, 0.3)
        d = np.minimum(np.hypot((U - 28) / 1.18, (W - 176) / 0.92) - 66, np.hypot((U - 62) / 0.8, (W - 262) / 1.0) - 40) + edge
        f1, f2, who, way = cells(P, 26, 63, True)
        lump = np.sqrt(np.clip(1 - (f1 / 18) ** 2, 0, 1))
        f3, f4, who2, _ = cells(P + 40, 9, 64, True)
        rubble = -15.5 + 12.5 * lump * (0.45 + 0.7 * who[..., 0]) + 2.6 * np.sqrt(np.clip(1 - (f3 / 6.5) ** 2, 0, 1)) + 1.0 * facets(P, 8, 65, 0.35)
        # Broken layers step down to the rubble.
        lip = sm(0, 15, d)
        broken = out["h"] * lip + (1 - lip) * (rubble + 1.5) + terraces(lip * 3 + 0.6 * fbm(P, 12, 66), 0.12) * 1.0 - lip * 3.0
        H = np.where(d < 0, rubble, np.where(d < 15, np.minimum(out["h"], broken), out["h"]))
        out["h"] = H
        out["shade"] = np.where(d < 0, 0.30 + 0.50 * lump, out["shade"])
        out["part"] = np.where(d < 0, 0.05 + 0.9 * who[..., 1], out["part"])
        gone = d < 4
        out["mat"] = np.where(gone, np.where((d < 0) & (who[..., 2] > 0.80), h.slot("Silt"), 0), out["mat"])
    height = finish_wall(h, seed, base, hole, gone=((-6, 104),), lost=(3,), colony=110)
    for i, (y, z, a, s) in enumerate(((44, 292, 9, 20), (76, 290, -14, 24), (102, 291, 22, 17))):   # what is left of the cap
        h.stone((-16, y - s / 2, z - 9), (15 - i * 3, y + s / 2, z + 6 + i * 2), 1.6, r=4, rough=1.6, bites=3, corners=3, skip=("-z",), turn=a)
    # The torn end of the rule.
    k = h.k
    for s, y0, pts in ((1, -10, [(13.5, -12, 237), (15, 4, 236), (17.5, 18, 226), (17, 25, 205), (13, 27, 184)]), (-1, 108, [(13.5, 110, 237), (16, 98, 238), (18, 90, 246)])):
        k.sweep(curve(pts, 18), 1.0, section=[(-1.0, -7.6), (1.0, -7.6), (1.0, 7.6), (-1.0, 7.6)], up=(1, 0, 0), mat="Brass", sh=0.95, ang=40)
    for i, (y, long, r, way) in enumerate(((20, 190, 5.0, -100), (48, 230, 6.0, -88), (70, 170, 4.0, -74), (0, 120, 3.2, -120), (88, 130, 3.4, -60))):
        h.root(height, (y, 236 - 9 * (i % 3)), long, r, way, 40 + i, sway=1.25, forks=3 if i < 2 else 2)
    for i, (y, s, a) in enumerate(((-34, 25, 12), (8, 33, -20), (44, 28, 34), (84, 22, -8), (112, 17, 20))):        # what fell lies at the foot
        h.stone((4, y - s / 2, 0), (19.6, y + s / 2, s * 0.72), 1.7, r=3.5, rough=1.5, bites=3, corners=2, skip=("-x",), turn=a * 0.6)


# ---------------------------------------------------------------- Walls with pipes

def main_pipe(h, z, r, y0=-176.0, y1=176.0, x=13.0, collars=(-90, 0, 90), mat="Brass"):
    """A pipe that comes out of the stone, runs along the wall and goes back in, so that it needs no neighbour."""
    k = h.k
    k.sweep(curve([(-6, y0 - 8, z), (x - 4, y0 - 3, z), (x, y0 + 10, z), (x, y0 + 40, z), (x, 0, z), (x, y1 - 40, z), (x, y1 - 10, z), (x - 4, y1 + 3, z), (-6, y1 + 8, z)], 70), r, 24, mat=mat)
    for y in (y0 - 6, y1 + 6):
        k.lathe([(r * 1.9, 0), (r * 2.0, 1.4), (r * 1.7, 2.8), (r * 1.2, 3.2)], 32, M=T(FACE + 0.5, y, z) @ RY(90), mat=mat, ang=40)
        for a in range(0, 360, 60):
            k.rivet((FACE + 3.4, y + math.cos(math.radians(a)) * r * 1.55, z + math.sin(math.radians(a)) * r * 1.55), (1, 0, 0), 1.0, seg=8, mat=mat)
    for y in collars:
        k.lathe([(r, -3.4), (r * 1.34, -3.0), (r * 1.34, -0.5), (r * 1.24, -0.3), (r * 1.24, 0.3), (r * 1.34, 0.5), (r * 1.34, 3.0), (r, 3.4)], 28, M=T(x, y, z) @ RX(90), mat=mat, ang=40)
        for a in range(0, 360, 45):
            q = polar(r * 1.18, a)
            k.tube(0.9, 8.2, M=T(x, y, z) @ RX(90) @ T(q[0], q[1], -4.1), seg=6, mat=mat)


def clamp_block(h, y, z0, z1, seed, x=17.0, w=13.0):
    h.stone((-2, y - w / 2, z0), (x, y + w / 2, z1), 1.3, r=2.2, rough=0.6, bites=1.4, corners=1, skip=("-x",), seed=seed)


def pipes_valve(h):
    """Two lines, a wheel to shut them, a gauge that still trembles."""
    import kit_world2 as w2
    seed = 21
    height = finish_wall(h, seed, courses(h, seed), colony=130)
    k = h.k
    main_pipe(h, 208, 6.4, collars=(-104, -8, 96))
    main_pipe(h, 188, 4.4, -168, 120, 12.0, collars=(-128, -36, 60))
    for i, y in enumerate((-60, 44, 140)):
        clamp_block(h, y, 178 if y < 100 else 196, 220, seed + i)
    # The branch that goes down, its valve and its gauge.
    k.sweep(curve([(13, -104, 208), (13, -104, 160), (13, -104, 116), (13, -98, 96), (13, -80, 90), (13, -30, 90), (13, 26, 90)], 56), 5.4, 24, mat="Brass")
    for at, d in (((13, -104, 190), (0, 0, 1)), ((13, -104, 122), (0, 0, 1)), ((13, -72, 90), (0, 1, 0)), ((13, 8, 90), (0, 1, 0))):
        w2.flange(k, at, d, 5.4, "Brass", 8)
    k.lathe([(0, -9), (6, -8), (9.5, -3), (9.5, 3), (6, 8), (0, 9)], 28, (13, -104, 156), mat="Brass", ang=50)
    m = T(19.0, -104, 156) @ RY(90)
    w2.wheel(k, m, 17, 1.7, 6, "Brass")
    m = T(12, 30, 92) @ RY(90)
    k.lathe([(20, -8), (21.5, -2), (21, 3), (18.6, 5.2), (17.4, 4.8), (17.4, 2.8), (0, 2.8)], 48, M=m, mat="Brass", ang=40)
    k.lathe([(17.2, 2.9), (17.2, 3.5), (0, 3.5)], 40, M=m, mat="Shell")
    k.ticks(14, 21, (3.4, 0.9, 0.6), 3.7, -40, 235, long_every=5, M=m, mat="Slate", sh=0.35)
    k.box((13, 1.5, 0.8), M=m @ RZ(68) @ T(4.5, 0, 4.4), c=0.25, mat="Amber")
    k.lathe([(2.6, 3), (2.4, 5.2), (0, 6)], 16, M=m, mat="Brass")
    drips(h, height, [(-8, 178, 70, 1.6), (96, 200, 100, 2.2)], 3)


def pipes_vessel(h):
    """A riveted pressure vessel half sunk in the wall, with a round window and light behind it."""
    import kit_world2 as w2
    seed = 22
    base = courses(h, seed)

    def pocket(U, W, out):
        d = d_box(U + 6, W - 136, 104, 47, 26)
        P = np.stack([U, W], -1)
        n = np.floor((np.arctan2(W - 136, U + 6) / hc.TAU) * 22)
        gap = np.abs(((np.arctan2(W - 136, U + 6) / hc.TAU) * 22) % 1 - 0.5) * 2
        rimmed = (d >= 0) & (d < 13)
        H = np.where(rimmed, 12.2 + 1.2 * (hc.nhash(n.astype(int), n.astype(int) * 0, n.astype(int) * 0, 3) - 0.5) - 3.0 * sm(0.86, 0.97, gap) + 0.8 * fbm(P, 13, 5) - 2.5 * sm(2.4, 0, d) - 2.5 * sm(10.5, 13, d), out["h"])
        H = np.where(d < 0, -14.0, H)
        out["h"] = H
        out["part"] = np.where(rimmed, 0.05 + 0.04 * (n + 11), np.where(d < 0, 0.2, out["part"]))
        out["shade"] = np.where(d < 0, 0.5, np.where(rimmed, 1.0, out["shade"]))
    height = finish_wall(h, seed, base, pocket, colony=120)
    k = h.k
    turn = T(-20, -106, 136) @ RX(-90)                        # the vessel lies along Y

    def skin(a, z):
        end = np.minimum(z, 200 - z)
        dome = np.sqrt(np.clip(1 - np.clip(1 - end / 26, 0, 1) ** 2, 0.0, 1))
        P = np.stack([np.cos(a) * 38, np.sin(a) * 38, z], -1)
        dents = -1.6 * np.clip(pn(P, 30, 4), 0, 1) - 0.5 * np.clip(pn(P, 11, 5) - 0.1, 0, 1)
        lap = np.where(np.abs(z - 100) < 34, 0.8, 0.0)
        return 38 * dome + dents + lap
    h.drum(skin, 0.6, 199.4, 128, 120, mat="Brass", bend=lambda P: P @ np.array(turn)[:3, :3].T + np.array(turn)[:3, 3], caps=False)
    for z in (28, 66, 134, 172):
        k.lathe([(37.6, -3.4), (39.6, -3), (39.6, 3), (37.6, 3.4)], 72, M=turn @ T(0, 0, z), closed=False, mat="Brass", ang=30, sh=0.92)
        for a in range(-60, 61, 10):
            q = turn @ T(0, 0, z) @ Vector((39.4 * math.sin(math.radians(a + 90)), 39.4 * -math.cos(math.radians(a + 90)), 0))
            c = turn @ T(0, 0, z) @ Vector((0, 0, 0))
            k.rivet(q, q - c, 1.35, seg=8)
    m = T(17.4, -6, 138) @ RY(90)
    k.lathe([(21, -9), (23, -2), (22.4, 1.2), (19.4, 1.8), (15.6, 0.6), (15.6, -4)], 48, M=m, mat="Brass", ang=40)
    for a in range(0, 360, 30):
        q = polar(19.8, a, 1.4)
        k.rivet(m @ Vector(q), (1, 0, 0), 1.3, seg=8)
    k.ball((31, 31, 9), M=m @ T(0, 0, -3), seg=32, rows=12, mat="Amber", sh=0.85)
    for a in (0, 90):
        k.box((33, 1.8, 1.6), M=m @ RZ(a + 20) @ T(0, 0, 1.4), c=0.4, mat="Brass")
    for y0, y1, z in ((-190, -116, 150), (104, 190, 122)):
        s = -1 if y0 < 0 else 1
        a, b = (y0, y1) if s < 0 else (y1, y0)
        k.sweep(curve([(-8, a, 208), (11, a + 4 * -s, 206), (12.5, a + 9 * -s, 190), (12.5, a + 10 * -s, z + 14), (12.5, a + 22 * -s, z), (11, b, z), (0, b + 12 * -s, z)], 46), 5.4, 24, mat="Brass")
        w2.flange(k, (12.5, a + 9.5 * -s, 182), (0, 0, 1), 5.4, "Brass", 8)
        w2.flange(k, (11.4, b + 6 * s, z), (0, 1, 0), 5.4, "Brass", 8)
    w2.gauge(k, T(12, 146, 196) @ RY(90), 13)
    k.sweep(curve([(10, 146, 183), (11, 146, 170), (11, 140, 160), (6, 130, 152)], 16), 1.8, 14, mat="Brass")
    drips(h, height, [(70, 96, 40, 1.8), (-70, 95, 36, 1.4)], 5)
    h.root(height, (-150, 283), 120, 3.0, -86, 71)


def pipes_clock(h):
    """The wall is open on a works of wheels: it once told the keepers how high the sea stood."""
    seed = 23
    base = courses(h, seed)
    cy, cz, R = 12.0, 142.0, 68.0

    def well(U, W, out):
        u, v = U - cy, W - cz
        rho, a = np.hypot(u, v), np.arctan2(v, u)
        P = np.stack([U, W], -1)
        t = (a / hc.TAU * 24) % 1.0
        n = np.floor(a / hc.TAU * 24).astype(int)
        gap = np.minimum(t, 1 - t) * rho * hc.TAU / 24
        rim = (rho > R) & (rho < R + 17)
        H = np.where(rim, 13.0 + 1.0 * (hc.nhash(n, n * 0, n * 0, 7) - 0.5) - 3.0 * sm(1.5, 0.2, gap) + 0.7 * fbm(P, 12, 6) - 3 * sm(3, 0, rho - R) - 3 * sm(14, 17, rho - R), out["h"])
        back_ = -13 + 0.8 * fbm(P, 20, 8) - 2 * cracks(P, 50, 9, 2, 0.6)
        out["h"] = np.where(rho < R, back_, H)
        out["part"] = np.where(rim, 0.05 + 0.035 * (n + 12), np.where(rho < R, 0.7, out["part"]))
        out["shade"] = np.where(rho < R, 0.55, np.where(rim, 1.0, out["shade"]))
        line = (np.abs(rho - R - 8.5) < 2.1)
        out["mat"] = np.where(line, h.slot("Brass"), out["mat"])
        out["h"] = np.where(line, 13.6 + 0.6 * sm(1.6, 0.6, np.abs((a / hc.TAU * 96) % 1 - 0.5) * rho * hc.TAU / 96), out["h"])
    height = finish_wall(h, seed, base, well, colony=110)
    import kit_world3 as w3
    k = h.k
    at = lambda x, y, z: T(x, cy + y, cz + z) @ RY(90)
    for x, y, z, r, teeth, t, spokes, mat in ((-5, -18, 10, 44, 36, 6, 6, "Brass"), (3, 34, 24, 24, 20, 5, 5, "Brass"), (2, 24, -32, 29, 24, 5, 5, "Steel"), (10, -26, -30, 20, 16, 4, 4, "Brass"), (9, -18, 10, 15, 12, 5, 4, "Steel")):
        w3.toothed(k, at(x, y, z), r, teeth, t, spokes, mat)
    # Hands over the works, on a carrying bar.
    k.box((3.4, 2 * R + 10, 7), (12.4, cy, cz + 10), c=1.0, mat="Brass", M=None)
    k.box((3.4, 7, 2 * R + 6), (12.4, cy - 18, cz), c=1.0, mat="Brass")
    m = at(15.6, -18, 10)
    k.lathe([(9, 0), (9, 1.4), (6, 2.6), (0, 3.0)], 32, M=m, mat="Brass")
    for a, L in ((35, 46), (160, 32)):
        k.plate([(0, -2.6), (L * 0.62, -4.2), (L, 0), (L * 0.62, 4.2), (0, 2.6), (-10, 1.8), (-10, -1.8)], 1.3, M=m @ RZ(a) @ T(0, 0, 1.8), c=0.4, mat="Amber" if L < 40 else "Brass")
    # A burst pipe: lime has run down from it for a hundred years.
    k.sweep(curve([(-6, -178, 206), (9, -172, 206), (12.5, -158, 205), (12.5, -130, 204), (13, -112, 203)], 30), 6.0, 24, mat="Brass")
    k.lathe([(6.0, 0), (7.4, 1.5), (8.4, 5), (7.2, 5.2), (5.2, 1)], 28, M=aim((0.1, 1, -0.06), (13, -112, 203)), mat="Brass", ang=50, lobe=lambda a, t: 1 + 0.16 * math.sin(5 * a) * t)
    drips(h, height, [(-106, 200, 150, 3.2), (-92, 196, 110, 2.0)], 7)
    h.root(height, (160, 284), 190, 3.6, -92, 81)


# ---------------------------------------------------------------- Low wall, arch, corners

def low_wall(h, seed, joints, caps, change=None, top_change=None):
    """What two low walls share where they meet: block 0-33, 34 deep, and cap 33-60, 40 deep, both without a joint there."""
    h.sill = "Slate"
    for i, (a, b) in enumerate(zip([-200, *joints], [*joints, 200])):
        rim = (("-y",) if i == 0 else ()) + (("+y",) if i == len(joints) else ())
        h.stone((-17, a + (0.8 if i else 0), 0), (17, b - (0.8 if i < len(joints) else 0), 34), 1.8, r=4, rough=1.2, bites=1.4, skip=("-z", "+z"), rim=rim, seed=seed + i, carve=change)
    for i, (a, b) in enumerate(zip([-200, *caps], [*caps, 200])):
        rim = (("-y",) if i == 0 else ()) + (("+y",) if i == len(caps) else ())
        if top_change and top_change(i) is None:
            continue

        def inlay(X, N):                                      # a channel for the brass rule along the top
            return -2.2 * sm(6.6, 5.4, np.abs(X[:, 0])) * (N[:, 2] > 0.9)
        h.stone((-20, a + (0.8 if i else 0), 33.5), (20, b - (0.8 if i < len(caps) else 0), 60), 1.6, r=5, rough=1.1, bites=1.6, corners=1.0, skip=("-z",), rim=rim, seed=seed + 40 + i * 2.7, carve=inlay, crack=0.5)


def low_rule(h, y0=-200, y1=200):
    k = h.k
    k.box((9.6, y1 - y0, 1.6), (0, (y0 + y1) / 2, 58.4), c=0.0 if (y0, y1) == (-200, 200) else 0.4, mat="Brass", sh=0.9)
    for s in (-1, 1):
        k.box((1.3, y1 - y0, 1.0), (s * 4.2, (y0 + y1) / 2, 59.3), c=0.3, mat="Brass")
    n = int((y1 - y0) / 12.5)
    for i in range(n):
        y = y0 + (y1 - y0) * (i + 0.5) / n
        k.box((6.6 if i % 4 == 0 else 3.6, 1.6, 0.9), (0, y, 59.4), c=0.25, mat="Brass", sh=1.0)


def low_plain(h):
    low_wall(h, 31, [-104, 14, 118], [-92, 38, 130])
    low_rule(h)
    h.grow = lambda P: 0.9 * (1 - sm(0, 38, P[:, 2] + 14 * pn(P, 30, 3))) + 0.4 * sm(0.1, 0.5, pn(P, 50, 9))


def low_waves(h):
    """Running waves cut into both sides of the block."""
    def carve(X, N):
        w = wave_frieze(X[:, 1], X[:, 2], 3, 31, 40.0)
        return 3.0 * (w - 1.0) * (np.abs(N[:, 0]) > 0.8) * calm(X[:, 1], 14)
    low_wall(h, 32, [-60, 74], [-120, -8, 104], change=carve)
    low_rule(h)
    h.grow = lambda P: 0.8 * (1 - sm(0, 30, P[:, 2] + 14 * pn(P, 30, 3)))


def low_broken(h):
    """One cap has gone over the edge. A root lies across the gap."""
    low_wall(h, 33, [-130, -12, 104], [-86, -12, 68, 140], top_change=lambda i: None if i == 2 else 1)
    low_rule(h, -200, -10)
    low_rule(h, 70, 200)
    k = h.k
    k.sweep(curve([(0, -11, 58.4), (0, -2, 57), (3, 6, 50), (6, 9, 42)], 12), 1.0, section=[(-0.8, -4.8), (0.8, -4.8), (0.8, 4.8), (-0.8, 4.8)], up=(0, 0, 1), mat="Brass", ang=40)
    P = np.random.default_rng(3)
    for i in range(9):
        s = P.uniform(9, 19)
        y, x = P.uniform(-2, 60), P.uniform(-9, 9)
        h.stone((x - s / 2, y - s / 2, 31), (x + s / 2, y + s * 0.5, 34 + s * 0.6), 1.4, r=2.5, rough=1.4, bites=3, corners=3, skip=("-z",), turn=P.uniform(-20, 20))
    path = curve([(-19, -30, 2), (-19.0, -22, 28), (-14, -6, 44), (-4, 14, 44), (6, 34, 46), (15, 60, 47), (18.6, 76, 32), (18.4, 82, 4)], 60)
    h.tube(np.array([tuple(p) for p in path]), [4.6, 4.2, 3.6, 2.6, 1.4], 14, "Wood", 0.18, 6, ribs=3, twist=300, cover=0.4)
    h.tube(np.array([tuple(p) for p in curve([(-4, 14, 45), (-12, 30, 45), (-18.4, 44, 34), (-18.6, 50, 8)], 34)]), [2.8, 2.2, 1.0], 12, "Wood", 0.18, 6, ribs=3, twist=200, cover=0.4)
    h.grow = lambda P: 0.95 * (1 - sm(0, 44, P[:, 2] + 16 * pn(P, 30, 3))) + 0.4 * sm(0.1, 0.5, pn(P, 50, 9))


def arch(h, seed, face):
    """Gate of the halls: 220 wide and 260 high inside. Wedge stones, a key with a carved face, lamps in the piers."""
    rng = np.random.default_rng(seed)
    for s in (-1, 1):
        zs = [0, 42, 98, 144, 200, 258]
        for i, (a, b) in enumerate(zip(zs, zs[1:])):
            deep = (20, 16.4, 17.6, 16.2, 19.4)[i]
            y0, y1 = 111 if i else 110.4, 200

            def recess(X, N, i=i, s=s):                       # a sunk field in the tall blocks
                if i in (0, 4):
                    return 0.0
                d = d_box(X[:, 1] - s * 158, X[:, 2] - (zs[i] + zs[i + 1]) / 2, 25, (zs[i + 1] - zs[i]) / 2 - 9, 3)
                return -2.6 * sm(0, -1.6, d) * (np.abs(N[:, 0]) > 0.8)
            lo, hi = (y0, y1) if s > 0 else (-y1, -y0)
            h.stone((-deep, lo, a + 0.6), (deep, hi, b - 0.6), 2.1, r=3.6, rough=1.1, bites=1.4, corners=0.8, skip=("-z", "+z"), seed=seed + i * 2 + s * 7, carve=recess)
        for f in (-1, 1):                                     # a slender shaft on each corner of the opening
            def shaft(a, z):
                return 5.6 - 0.8 * np.abs(np.sin(a * 4 + z * 0.05)) ** 0.6 + 0.3 * pn(np.stack([np.cos(a) * 6, np.sin(a) * 6, z], -1), 9, seed)
            h.drum(shaft, 52, 242, 56, 76, (f * 14.2, s * 117), shade=0.97)
            h.k.lathe([(6.0, 42), (6.2, 47), (5.4, 49), (6, 51), (5.0, 54)], 32, (f * 13.6, s * 117.6, 0), ang=50)
            h.k.lathe([(5, 240), (6, 242), (5.4, 244), (6.2, 250), (6.4, 258), (6, 259)], 32, (f * 13.6, s * 117.6, 0), ang=50)
            m = T(f * 18.8, s * 158, 229) @ RY(90 * f)
            h.k.lathe([(17, 0), (17.5, 1.0), (14, 1.2), (11.5, 0.2), (0, 0.2)], 40, M=m, mat="Brass", ang=40)
            h.k.ball((19, 19, 2.4), M=m, seg=28, rows=10, mat="Amber")
    # Wedge stones: made straight, then bent into the arch.
    n = 9
    cuts = np.linspace(-200, 200, n + 1)
    low = lambda y: 259.5 + 15 * np.clip(1 - (y / 112) ** 2, 0, 1)
    for i in range(n):
        key = i == n // 2
        a, b = cuts[i], cuts[i + 1]
        deep = 20 if key else (17.4 if i % 2 else 18.6)
        top = 304.0

        def bend(X):
            Y = X.copy()
            t = X[:, 2] / 40
            y = X[:, 1] * (1 + 0.16 * (t - 0.5) * (np.abs(X[:, 1]) < 180))
            z0 = low(y)
            Y[:, 1] = np.clip(y, -200, 200)
            Y[:, 2] = z0 + t * (top - z0)
            return Y
        carve = None
        if key:
            def carve(X, N):
                u, v = X[:, 1], (X[:, 2] - 20) * 0.75
                return face(u, v) * (np.abs(N[:, 0]) > 0.8)
        h.stone((-deep, a + 0.6, 0), (deep, b - 0.6, 40), 1.3 if key else 2.0, r=3.4, rough=1.0, bites=1.4, corners=0.6, skip=(), seed=seed + 60 + i, bend=bend, carve=carve, shade=rng.uniform(0.9, 1.0))
    cs = [-200, -104 + rng.uniform(-9, 9), rng.uniform(-9, 9), 96 + rng.uniform(-9, 9), 200]
    for i, (a, b) in enumerate(zip(cs, cs[1:])):
        h.stone((-20, a + 0.5, 303), (20, b - 0.5, 320), 1.9, r=4.5, rough=1.1, bites=1.6, skip=("-z",), seed=seed + 80 + i)
    h.grow = lambda P: 0.95 * (1 - sm(0, 80, P[:, 2] + 24 * pn(P, 40, 3))) + 0.45 * sm(0.1, 0.5, pn(P, 50, 9)) * sm(296, 312, P[:, 2])
    spots = []
    for _ in range(90):
        s, f, y, z = h.rng.choice((-1, 1)), h.rng.choice((-1, 1)), h.rng.uniform(128, 196), 2 + 70 * h.rng.random() ** 1.6
        spots.append(((f * (18.6 if z < 42 else 14.6), s * y, z), (f, 0, 0.2), h.rng.uniform(1.6, 4.2)))
    h.barnacles(spots)


def arch_eye(h):
    def face(u, v):
        lid = np.maximum(d_disc(u, v, 15, 0, -6), d_disc(u, v, 15, 0, 6))
        ball = np.sqrt(np.clip(1 - (np.hypot(u, v) / 8.2) ** 2, 0, 1)) * 3.2
        rays = 1.6 * sm(0.55, 0.9, np.abs(np.cos(np.arctan2(v, u) * 8))) * sm(8, 11, np.hypot(u, v)) * (lid > 1.5)
        return np.where(lid < 0, -2.6 + ball, 0.6 * sm(3, 0, lid) + rays - 0.4)
    arch(h, 41, face)


def arch_shell(h):
    def face(u, v):
        rho, a = np.hypot(u, v + 11), np.arctan2(v + 11, u)
        fan = sm(26, 24, rho) * (v > -12)
        return -1.6 + 4.2 * fan * (0.35 + 0.65 * np.abs(np.cos(a * 6.5)) ** 0.7) * (0.4 + 0.6 * rho / 26)
    arch(h, 42, face)
    k = h.k
    for s, y in ((1, -60), (-1, 74)):                         # roots that hang from the cap, clear of the way through
        path = curve([(s * 8, y - 14, 318), (s * 18.6, y - 6, 317), (s * 19, y + 2, 296), (s * 18, y + 14, 280), (s * 17, y + 34, 272), (s * 17.6, y + 60 * (1 if y > 0 else 0.4), 266)], 50)
        h.tube(np.array([tuple(p) for p in path]), [3.4, 3.0, 2.2, 1.0], 12, "Wood", 0.18, 6, ribs=3, twist=260, cover=0.4)


def octagon(X, half, cut):
    """Presses a square block into eight sides: cut is how much of each corner goes."""
    Y = X.copy()
    over = np.abs(X[:, 0]) + np.abs(X[:, 1]) - (2 * half - cut)
    push = np.maximum(over, 0) / 2
    Y[:, 0] -= np.sign(X[:, 0]) * push
    Y[:, 1] -= np.sign(X[:, 1]) * push
    return Y


def corner_post(h):
    seed = 51
    for i, (half, z0, z1) in enumerate(((28, 0, 47), (23.5, 47.8, 97), (24.6, 97.8, 140), (23.4, 140.8, 188), (24.2, 188.8, 228), (23.4, 246, 270), (25.5, 270.6, 288), (28, 288.8, 314))):
        def carve(X, N, half=half, z0=z0, z1=z1, i=i):
            if i not in (1, 3):
                return 0.0
            side = np.where(np.abs(N[:, 0]) > np.abs(N[:, 1]), X[:, 1], X[:, 0])
            d = d_box(side, X[:, 2] - (z0 + z1) / 2, 9.5, (z1 - z0) / 2 - 7, 2.5)
            return (-2.4 * sm(0, -1.4, d) + 2.0 * star(side, X[:, 2] - (z0 + z1) / 2, 4, 3, 10) * (d < -1.5)) * (np.abs(N[:, 2]) < 0.4)
        h.stone((-half, -half, z0), (half, half, z1), 1.6, r=3.6 if i else 4.5, rough=0.95, bites=1.2, corners=0.5, skip=() if i else ("-z",), seed=seed + i, carve=carve, bend=lambda X, half=half: octagon(X, half, 13), crack=0.4)
    k = h.k
    import kit_world as w1
    k.plate(w1.octo(51, 11), 18, (0, 0, 237), c=1.0, mat="Brass", sh=0.92)
    for z in (229.8, 244.2):
        k.plate(w1.octo(54, 11.6), 3.4, (0, 0, z), c=1.1, mat="Brass")
    for q in range(4):
        for y in (-10, -3.5, 3, 9.5):
            k.box((1.2, 1.5, 9 if y in (-10, 3) else 5.4), M=RZ(90 * q) @ T(25.9, y, 237), c=0.3, mat="Brass", sh=1.0)
    k.lathe([(20, 312), (20, 314), (17.6, 316.4), (12, 317.4), (8, 318.6), (6.4, 320.4), (8.6, 322.4), (8.2, 325), (4.4, 327.6), (0, 330)], 48, mat="Brass", ang=40, lobe=lambda a, t: 1 + 0.03 * math.cos(8 * a) * (t < 0.45))
    spots = []
    for _ in range(46):
        q, z = h.rng.randrange(4), 2 + 60 * h.rng.random() ** 1.6
        a = math.radians(90 * q)
        n = Vector((math.cos(a), math.sin(a), 0))
        spots.append((n * (27.4 if z < 45 else 23) + Vector((-n.y, n.x, 0)) * h.rng.uniform(-13, 13) + Vector((0, 0, z)), n, h.rng.uniform(1.5, 3.8)))
    h.barnacles(spots)
    h.grow = moss(85)


def corner_low(h):
    for i, (half, z0, z1) in enumerate(((28, 0, 34), (25, 34, 44), (28, 44.6, 62))):
        h.stone((-half, -half, z0), (half, half, z1), 1.5, r=4, rough=1.0, bites=1.4, corners=0.6, skip=("-z",) if i == 0 else (), seed=61 + i, bend=lambda X, half=half: octagon(X, half, 14))
    h.k.lathe([(21, 61), (21, 62.6), (18.4, 64), (13, 64.8), (7.4, 65.6), (6.8, 67), (8.4, 68), (5, 69.4), (0, 70)], 48, mat="Brass", ang=40)
    h.grow = lambda P: 0.9 * (1 - sm(0, 40, P[:, 2] + 16 * pn(P, 30, 3)))


# ---------------------------------------------------------------- Pillars

def pillar_ends(h, seed):
    h.stone((-45, -45, 0), (45, 45, 21), 1.8, r=4.5, rough=1.2, bites=1.6, corners=1.2, skip=("-z",), seed=seed, bend=lambda X: octagon(X, 45, 16))
    P3 = lambda a, z, R=36: np.stack([np.cos(a) * R, np.sin(a) * R, z], -1)

    def base(a, z):
        t = (z - 21) / 17
        r = np.interp(t, [0, 0.12, 0.35, 0.5, 0.58, 0.75, 0.9, 1], [40, 43, 43, 39, 36, 38.5, 37, 33.5])
        rope = 0.9 * np.sin(a * 26 + z * 1.1) * sm(0.05, 0.2, t) * sm(0.5, 0.35, t)
        return r + rope - 1.4 * np.clip(fbm(P3(a, z), 14, seed + 1) - 0.05, 0, 1) * 3 + 0.4 * fbm(P3(a, z), 7, seed + 2)
    h.drum(base, 21, 38, 160, 14, shade=0.98)

    def head(a, z):                                           # shells side by side carry the cap
        t = (z - 262) / 37
        r = 32 + 12.0 * t ** 1.6
        n = 8
        x = ((a / hc.TAU * n) % 1 - 0.5) * 2
        fan = np.sqrt(np.clip(1 - x * x, 0, 1))
        ribs = 0.5 + 0.5 * np.abs(np.cos(np.arctan2(x, 0.35 + t) * 5.5))
        return r + 3.2 * fan * sm(0.02, 0.5, t) * ribs - 1.2 * (1 - fan) + 0.4 * fbm(P3(a, z), 9, seed + 4) - 2.6 * np.clip(fbm(P3(a, z), 17, seed + 5) - 0.12, 0, 1)
    h.drum(head, 262, 299.5, 224, 26, shade=lambda P: 0.86 + 0.14 * sm(262, 292, P[:, 2]))
    h.stone((-45, -45, 299), (45, 45, 320), 1.8, r=5, rough=1.2, bites=1.7, corners=1.4, skip=(), seed=seed + 9, bend=lambda X: octagon(X, 45, 15))
    k = h.k
    k.lathe([(33, 253), (35.4, 254), (36.4, 256.4), (35.4, 258.6), (34, 259.4), (35, 261.4), (33, 263)], 72, mat="Brass", ang=40)


def pillar_barnacles(h, seed, n=70, r=33.0):
    spots = []
    for _ in range(n):
        a = h.rng.choice((40, 150, 265)) + h.rng.gauss(0, 24)
        z = 40 + 75 * h.rng.random() ** 1.7
        p = polar(r, a, z)
        spots.append((p, (p[0], p[1], 5), h.rng.uniform(1.6, 5.0)))
    h.barnacles(spots)
    h.grow = moss(125)


def flutes(a, z, n=14, deep=3.8):
    return -deep * np.abs(np.sin(a * n / 2)) ** 0.7


def pillar_fluted(h):
    seed = 71
    pillar_ends(h, seed)

    def shaft(a, z):
        P = np.stack([np.cos(a) * 34, np.sin(a) * 34, z], -1)
        ends = sm(0, 5, z - 38) * sm(0, 5, 253 - z) * sm(2, 6, np.abs(z - 178))
        r = 35.0 - 1.4 * (z - 38) / 215
        bite = np.clip(fbm(P, 26, seed + 3) - 0.02 - 0.12 * sm(40, 220, z), 0, 1)
        r = r + flutes(a, z) * ends * (1 - 0.7 * sm(0.05, 0.3, bite)) - bite * 9
        r = r - 2.0 * cracks(np.stack([a * 34, z], -1), 80, seed + 5, 2.0, 0.6) + 0.35 * fbm(P, 7, seed + 6)
        for j in (98, 163):                                   # joints between the drums
            r = r - 2.2 * sm(1.4, 0.3, np.abs(z - j - 0.6 * np.sin(a * 3)))
        return r
    h.drum(shaft, 37, 254, 288, 144)
    k = h.k
    k.lathe([(33.4, 170), (36.4, 171), (37.6, 173.4), (36.4, 175.4), (36.4, 182), (37.6, 184), (36.4, 186.4), (33.4, 187.4)], 72, mat="Brass", ang=40)
    k.ticks(36.6, 32, (1.6, 1.5, 5), 178.6, long_every=4, mat="Brass", sh=0.75)
    pillar_barnacles(h, seed)


def pillar_wound(h):
    """A band of waves winds up the shaft. It tells of a flood, and was cut before there was one."""
    seed = 72
    pillar_ends(h, seed)

    def shaft(a, z):
        P = np.stack([np.cos(a) * 34, np.sin(a) * 34, z], -1)
        pitch = 44.0
        t = ((z - 38) / pitch - a / hc.TAU)
        v = (t % 1.0 - 0.5) * pitch
        run = (np.floor(t) + a / hc.TAU) * hc.TAU * 34
        waves = wave_frieze(run - 200, v, -17, 17, hc.TAU * 34 / 5)
        cord = ridge(np.abs(v) - 19.6, 2.0, 2.2)
        worn = 1 - 0.8 * sm(0.0, 0.4, pn(P, 40, seed + 1))
        r = 32.0 + (3.2 * waves * (np.abs(v) < 17) + cord) * worn
        bite = np.clip(fbm(P, 24, seed + 3) - 0.12, 0, 1)
        return r - bite * 10 - 1.8 * cracks(np.stack([a * 34, z], -1), 84, seed + 5, 2.0, 0.5) + 0.35 * fbm(P, 7, seed + 6)
    h.drum(shaft, 37, 254, 300, 168)
    pillar_barnacles(h, seed, 60)


def pillar_broken(h):
    """A great bite is gone from the shaft. Brass straps hold what is left, and a root has moved in."""
    seed = 73
    pillar_ends(h, seed)
    mid = np.array([30.0, -26.0, 168.0])

    def shaft(a, z):
        P = np.stack([np.cos(a) * 34, np.sin(a) * 34, z], -1)
        ends = sm(0, 5, z - 38) * sm(0, 5, 253 - z)
        r = 35.0 - 1.4 * (z - 38) / 215 + flutes(a, z) * ends + 0.35 * fbm(P, 7, seed + 6)
        d = np.linalg.norm((P - mid) / np.array([1, 1, 1.55]), axis=-1) + 9 * fbm(P, 22, seed + 7) + 5 * facets(P, 14, seed + 8, 0.35, False)
        deep = sm(38, 26, d)
        core = 19 + 5 * facets(P, 11, seed + 9, 0.4, False) + 2.2 * fbm(P, 9, seed + 10)
        bite = np.clip(fbm(P, 26, seed + 3) - 0.02, 0, 1) * 9
        return np.minimum(r - bite, mix(r - bite, core, deep)) - 2.2 * cracks(np.stack([a * 34, z], -1), 64, seed + 5, 2.4, 0.9)
    h.drum(shaft, 37, 254, 288, 150)
    k = h.k
    for z, tilt in ((104, 2.5), (226, -2)):
        k.lathe([(35.4, -5), (37.2, -4.4), (37.2, 4.4), (35.4, 5)], 72, M=T(0, 0, z) @ RY(tilt), mat="Brass", ang=40)
        for a in range(0, 360, 20):
            p = polar(37.0, a, z)
            k.rivet((p[0], p[1], z - 0.044 * tilt * p[0] * 0.4), (p[0], p[1], 0), 1.2, seg=8)
    for a0, turns, r0, zs, sd in ((-70, 1.25, 4.8, (6, 246), 1), (150, 0.8, 3.4, (4, 190), 2), (20, -0.7, 2.8, (4, 150), 3)):
        n = 90
        t = np.linspace(0, 1, n)
        a = np.radians(a0 + 360 * turns * t + 18 * pn(np.stack([t * 100, t * 0, t * 0], -1), 14, sd))
        z = zs[0] + (zs[1] - zs[0]) * t
        r = np.interp(t, [0, 0.10, 0.16, 1], [43, 42, 37.5, 35.4])
        h.tube(np.stack([np.cos(a) * r, np.sin(a) * r, z], -1), [r0, r0 * 0.8, r0 * 0.55, 0.8], 12, "Wood", 0.18, 6, ribs=3, twist=500, seed=sd, cover=0.4)
    pillar_barnacles(h, seed, 60)


# ---------------------------------------------------------------- Floors

def rim_spots(rng, count, space, inner=(), rim=48.0):
    """Middles of paving stones. Those along the rim are the same on every side and every tile (see kit_world.crazy)."""
    e = 200 - rim
    spots = {}
    for s in (-1, 1):
        for t in (-e, -e / 3, e / 3, e):
            spots[(round(s * e, 3), round(t, 3))] = 1
            spots[(round(t, 3), round(s * e, 3))] = 1
    spots = list(spots) + list(inner)
    for _ in range(4000):
        if count <= 0:
            break
        q = (rng.uniform(-e + 34, e - 34), rng.uniform(-e + 34, e - 34))
        if all(math.hypot(q[0] - x, q[1] - y) > space for x, y in spots):
            spots.append(q)
            count -= 1
    return spots


def tile_calm(U, V, reach=34.0):
    return sm(0, reach, 200 - np.maximum(np.abs(U), np.abs(V)))


def slab_under(h, mat="Slate"):
    h.k.box((400, 400, 12), (0, 0, -14), c=0, sh=0.3, mat=mat, part=0.0)


def paved(h, seed, spots, sink=1.2, proud=1.0, chip=1.0, bed="Silt", missing=0.0, change=None, joint=4.0, wander=1.0, res=1.7, split=1.0, tilt=0.012, base=None):
    """A floor of slabs with silt between them."""
    slab_under(h, base or h.row["mat"])
    r = np.random.default_rng(seed)
    own_ = r.random((len(spots), 4))
    gone = (r.random(len(spots)) < missing) & (np.abs(np.array(spots)).max(1) < 120)

    def fn(U, V):
        still = tile_calm(U, V)
        who, inside, mid = hc.paving(U, V, spots, wander=wander, seed=seed)
        own = own_[who]
        relief, j = stone_relief(U, V, inside - 1.0, own, seed, r=3.4, joint=joint, proud=proud, rough=0.85, chip=chip, split=split, crack=0.6, still=still, tilt=tilt, mu=mid[..., 0], mv=mid[..., 1])
        H = relief - sink * still - 0.3
        P = np.stack([U, V], -1)
        mud = -3.6 + (2.0 * fbm(P, 56, seed + 61) + 0.5 * fbm(P, 13, seed + 62)) * still + 0.25 * np.sin(U * 0.5 + 3 * pn(P, 40, 5)) * still
        lost = gone[who]
        H = np.where(lost, mud + 1.0, H)
        silt = mud > H - 0.15
        H = np.maximum(H, mud)
        rimmed = np.abs(np.array(spots)[who]).max(-1) > 150
        out = dict(h=np.minimum(H, 2.6), part=np.where(rimmed | silt, 0.0, 0.05 + 0.9 * own[..., 1]), shade=np.where(silt, 0.92, 1 - 0.35 * j), mat=np.where(silt, h.slot(bed), 0))
        if change:
            change(U, V, out, P, still)
        return out
    return h.field("z", -200, 200, -200, 200, res, fn)


def loose(h, height, seed, count, size=(4, 12), mats=("Slate", "Slate", "Shell"), reach=180, keep=None):
    rng = np.random.default_rng(seed)
    for i in range(count):
        x, y = rng.uniform(-reach, reach, 2)
        if keep and not keep(x, y):
            continue
        s = rng.uniform(*size)
        z = float(height(np.array(x), np.array(y)))
        h.k.rock((s * rng.uniform(1, 1.5), s, s * 0.6), (x, y, min(z + s * 0.08, 3.4 - s * 0.3)), 14, mat=mats[i % len(mats)], sh=rng.uniform(0.82, 1.0))


def floor_slate(h):
    import random
    seed = 81
    spots = rim_spots(random.Random(5), 13, 74)
    height = paved(h, seed, spots)
    loose(h, height, seed, 16)
    k = h.k                                                   # the surveyors' mark
    k.tube(6, 1.2, (-30, -60, -1.2), seg=28, c=0.4, mat="Brass", sh=0.85)
    for a in (90, 210, 330):
        k.box((11, 2, 1.0), M=T(-30, -60, -0.8) @ RZ(a) @ T(13, 0, 0), c=0.3, mat="Brass", sh=0.8)


def floor_slate2(h):
    """One slab carries the coil of the halls, nearly walked away."""
    import random
    seed = 82
    spots = rim_spots(random.Random(9), 9, 78, inner=((10, 6),))

    def coil(U, V, out, P, still):
        u, v = U - 10, V - 6
        rho = np.hypot(u, v)
        w = scroll(u, v, 34, 2.4, 0.5) * sm(0.35, -0.2, pn(P, 40, 3))
        ring_ = sm(1.8, 0.8, np.abs(rho - 37.5))
        out["h"] = out["h"] - 1.5 * w - 1.3 * ring_
        out["shade"] = out["shade"] * (1 - 0.25 * np.maximum(w, ring_))
    height = paved(h, seed, spots, change=coil, chip=1.2)
    loose(h, height, seed, 14)


def floor_worn(h):
    """After the flood: slabs sunk, tipped or gone, silt with ripples over them, roots between."""
    import random
    seed = 83
    spots = rim_spots(random.Random(14), 14, 66)
    height = paved(h, seed, spots, sink=1.6, proud=2.4, chip=1.9, missing=0.42, joint=4.6, tilt=0.05)
    loose(h, height, seed, 46, (3, 15))
    for i, (x, y, a) in enumerate(((-120, -100, 40), (90, 110, 200), (60, -130, 120))):
        t = np.linspace(0, 1, 60)
        b = np.radians(a + 70 * pn(np.stack([t * 60, t * 0 + i, t * 0], -1), 17, i + 3))
        px, py = np.clip(x + np.cumsum(np.cos(b)) * 3, -176, 176), np.clip(y + np.cumsum(np.sin(b)) * 3, -176, 176)
        r = 3.0 * (1 - 0.8 * t)
        z = height(px, py)
        for _ in range(3):
            z = np.maximum(z, np.convolve(np.pad(z, 1, "edge"), np.ones(3) / 3, "valid"))
        h.tube(np.stack([px, py, np.minimum(z + r * 0.15, 4.6 - r)], -1), [3.0, 2.2, 1.4, 0.6], 12, "Wood", 0.18, 6, ribs=3, twist=200, cover=0.3)
    h.colony(height, -170, 170, -170, 170, 60, (1.2, 3.2), 5, "z")


def floor_silt(h):
    """Wet silt in ripples, drowned slabs that show through, shells the tide left."""
    slab_under(h, "Silt")
    seed = 84
    slabs = [(-95, 70, 104, 78, 14), (112, -84, 82, 92, -22), (40, 128, 62, 50, 8), (-60, -110, 74, 58, 31)]

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = tile_calm(U, V, 40)
        w = U + 30 * pn(P, 120, 1)
        rip = np.sin(w * 0.23 + 0.9 * pn(P, 50, 2) * 6 + V * 0.05)
        H = -3.0 + still * (1.5 + 1.5 * fbm(P, 90, 4) + 0.85 * (1 - np.abs(rip)) ** 0.8 * sm(-0.5, 0.3, pn(P, 80, 6)))
        mat = np.full(U.shape, 0)
        part, shade = np.zeros(U.shape), 0.88 + 0.05 * rip * still
        for i, (x, y, a, b, t) in enumerate(slabs):
            c, s = math.cos(math.radians(t)), math.sin(math.radians(t))
            u, v = (U - x) * c + (V - y) * s, -(U - x) * s + (V - y) * c
            d = -d_box(u, v, a / 2, b / 2, 3)
            own = np.broadcast_to(np.array([0.1 + 0.2 * i, 0.5, 0.2 + 0.2 * i, 0.4]), (*U.shape, 4))
            r, j = stone_relief(u, v, d, own, seed + i, r=3, joint=9, proud=0, rough=0.9, chip=2.0)
            z = r - 0.7 + u * 0.022 * (-1) ** i + v * 0.012
            up = z > H
            H, mat, part, shade = np.where(up, z, H), np.where(up, h.slot("Slate"), mat), np.where(up, 0.1 + 0.2 * i, part), np.where(up, 1.0, shade)
        return dict(h=np.minimum(H, 2.6), mat=mat, part=part, shade=shade)
    height = h.field("z", -200, 200, -200, 200, 1.6, fn)
    loose(h, height, seed, 40, (3, 11), ("Slate", "Shell", "Slate"))
    for i in range(7):                                        # cockles
        x, y = h.rng.uniform(-160, 160), h.rng.uniform(-160, 160)
        z = float(height(np.array(x), np.array(y)))
        h.k.lathe([(0, 2.2), (2.4, 2.0), (4.6, 0.9), (5.4, -0.5), (0, -0.7)], 28, M=T(x, y, z + 0.4) @ RZ(50 * i) @ RX(12) @ SC(1, 1.15, 1), mat="Shell", lobe=lambda a, t: 1 + 0.05 * math.cos(14 * a), ang=60)
    h.colony(height, -150, 150, -150, 150, 26, (1.2, 2.6), 3, "z")


def floor_grate(h):
    """The round well under its grating, in a ring of fitted stones; far down, a glint."""
    seed = 85
    h.k.box((400, 400, 3), (0, 0, -18.5), c=0, mat="Slate", sh=0.22, part=0.0)

    def fn(U, V):
        P = np.stack([U, V], -1)
        rho, a = np.hypot(U, V), np.arctan2(V, U)
        still = tile_calm(U, V, 26)
        n = 20
        t = a / hc.TAU * n + 0.5
        gap = np.abs((t % 1) - 0.5) * 2
        gap = (1 - gap) * 0.5 * rho * hc.TAU / n
        ring_ = rho < 186
        inside = np.where(ring_, np.minimum(gap, np.minimum(rho - 150, 185 - rho)), np.minimum(rho - 186, np.minimum(np.abs(U), np.abs(V)) + 0.0))
        i = np.where(ring_, np.floor(t), 40 + (U > 0) + 2 * (V > 0)).astype(int)
        own = np.stack([hc.nhash(i, i * 0, i * 0, s) for s in (1, 2, 3, 4)], -1)
        r, j = stone_relief(U, V, inside, own, seed, r=2.8, joint=4.4, proud=0.7, rough=0.7, chip=0.9, still=still, tilt=0.0)
        return dict(h=r - 0.9 * still - 0.2, part=np.where(ring_, 0.05 + 0.9 * own[..., 0], 0.0), shade=1 - 0.35 * j, keep=rho > 150.5)
    h.field("z", -200, 200, -200, 200, 1.7, fn, "Slate")
    k = h.k
    k.lathe([(152, -18), (152, -0.6), (149, 0.2), (144, 0.2), (141.6, -0.8), (141, -4), (141, -11), (144, -12)], 128, mat="Brass", ang=40)
    k.ticks(146.6, 96, (5, 1.3, 0.7), 0.3, long_every=8, mat="Brass", sh=0.8)
    for r, w in ((112, 6.4), (82, 6), (54, 6)):
        k.lathe([(r - w, -9.6), (r, -9.6), (r + 0.5, -2.6), (r - 0.7, -1.6), (r - w + 0.7, -1.6), (r - w - 0.5, -2.6)], 96, closed=True, mat="Brass", ang=40)
    for i in range(24):
        a0 = 15 * i
        r0 = 50 if i % 2 == 0 else 80
        p = [polar(kr, a0 + (kr - r0) * 0.10) for kr in np.linspace(r0, 143, 14)]     # the bars curl a little, like a wheel of water
        k.sweep([(q[0], q[1], -5.6) for q in p], 1.0, section=[(-3.6, -2.0), (3.0, -2.2), (3.8, -1.2), (3.8, 1.2), (3.0, 2.2), (-3.6, 2.0)], up=(0, 0, 1), mat="Brass", sh=0.95, ang=40)
        for q in (p[0], p[-1]):
            k.rivet((q[0], q[1], -2.0), r=2.1, seg=10, mat="Brass")
    k.lathe([(50, -9), (50, -2), (48, -0.8), (44, -0.4), (41, -1.4), (38, -1.4), (36, -0.4), (0, -0.2)], 96, mat="Brass", ang=40)

    def eye(U, V):
        rho = np.hypot(U, V)
        s = 1.6 * star(U, V, 8, 11, 32) + 0.9 * sm(1.4, 0.5, np.abs(rho - 34.4))
        return dict(h=-0.4 + s - 0.5 * np.clip(pn(np.stack([U, V], -1), 18, 4), 0, 1), keep=rho < 36.4)
    h.field("z", -37, 37, -37, 37, 0.9, eye, "Brass")
    for i in range(10):
        p = polar(h.rng.uniform(20, 128), h.rng.uniform(0, 360), -15.5)
        k.ball((5, 5, 3), p, 12, 6, mat="Teal", sh=0.8)


def floor_mosaic(h):
    """The rose of the observatory in cut slate, shell and brass. Every small stone was laid by hand, and some are missing."""
    seed = 86
    slab_under(h, "Silt")

    def fn(U, V):
        P = np.stack([U, V], -1)
        rho, a = np.hypot(U, V), np.arctan2(V, U)
        still = tile_calm(U, V, 22)
        # Small stones laid in rings; near the rim larger corner stones.
        ring_ = np.floor((rho - 24) / 7.0)
        n = np.maximum(6, np.round(hc.TAU * (24 + ring_ * 7 + 3.5) / 8.2))
        t = a / hc.TAU * n + 0.37 * ring_
        cu = (0.5 - np.abs(t % 1 - 0.5)) * hc.TAU * rho / n
        cv = (0.5 - np.abs(((rho - 24) / 7.0) % 1 - 0.5)) * 7.0
        d = np.minimum(cu, cv)
        idx = np.floor(t).astype(int)
        luck = hc.nhash(idx, ring_.astype(int), idx * 0, 5)
        luck2 = hc.nhash(idx, ring_.astype(int), idx * 0, 9)
        # The rose decides the colour.
        big, half_, small_ = star(U, V, 4, 26, 150), star(U, V, 4, 24, 124, math.pi / 4), star(U, V, 8, 40, 100, math.pi / 8)
        side = np.sin(a * 8) > 0
        kind = np.zeros(U.shape, int)                         # 0 slate, 1 shell, 2 brass
        kind = np.where(small_ > 0.0, np.where(np.sin(a * 16) > 0, 1, 0), kind)
        kind = np.where(half_ > 0.0, np.where(np.sin((a + math.pi / 4) * 4) > 0, 1, 0), kind)
        kind = np.where(big > 0.0, np.where(np.sin(a * 4) > 0, 2, 1), kind)
        band = (rho > 164) & (rho < 178)
        kind = np.where(band, np.where((idx // 3) % 2 == 0, 1, 0), kind)
        outer = rho > 188
        inside = np.where(outer, np.minimum(rho - 188, np.minimum(np.abs(U), np.abs(V)) * 1.0), d)
        gone = (luck < 0.035 + 0.35 * sm(0.42, 0.7, pn(P, 70, 6) + 0.2 * pn(P, 14, 7))) & ~outer & (rho > 24)
        own = np.stack([luck, luck2, luck, luck2], -1)
        big_r, big_j = stone_relief(U, V, inside, own * 0 + 0.4, seed, r=3, joint=4.0, proud=0, rough=0.8, chip=1.0, still=still, tilt=0)
        e = np.clip((d - 0.45) / 1.3, 0, 1)
        tess = -1.9 * (1 - np.sqrt(np.clip(1 - (1 - e) ** 2, 0, 1))) + 0.9 * (luck2 - 0.5) - 1.0 + 0.8 * fbm(P, 60, 8)
        H = np.where(outer, big_r - 0.9 * still - 0.1, np.where(gone, -4.2 + 0.7 * fbm(P, 14, 3), tess))
        brass, shell, silt = h.slot("Brass"), h.slot("Shell"), h.slot("Silt")
        mat = np.where(outer, 0, np.where(gone | (d < 0.5), silt, np.where(kind == 2, brass, np.where(kind == 1, shell, 0))))
        return dict(h=H, mat=mat, part=np.where(outer, 0.0, 0.05 + 0.9 * luck), shade=np.where(outer, 1 - 0.3 * big_j, np.where(gone, 0.7, 0.62 + 0.38 * e)), wear=np.where(outer, 1.0, 0.45))
    height = h.field("z", -200, 200, -200, 200, 1.35, fn)
    k = h.k
    k.lathe([(180, -6), (180, 0.3), (181.4, 0.9), (186.6, 0.9), (188, 0.3), (188, -6)], 144, mat="Brass", ang=40)
    k.ticks(181.6, 96, (4.6, 1.4, 0.7), 1.0, long_every=8, mat="Brass", sh=0.75)
    k.lathe([(160, -6), (160, 0.1), (161, 0.6), (163, 0.6), (164, 0.1), (164, -6)], 128, mat="Brass", ang=40)
    k.lathe([(24.6, -4), (24.6, 0.2), (22.6, 1.0), (17.4, 1.0), (16, 0.3), (0, 0.3)], 64, mat="Brass", ang=40)
    k.lathe([(12, 0.2), (9, 1.6), (0, 2.2)], 40, mat="Amber", sh=0.7)
    for i in range(8):
        k.box((5.4, 1.4, 0.8), M=RZ(45 * i) @ T(20, 0, 1.2), c=0.3, mat="Brass")
    loose(h, height, seed, 12, (3, 7), ("Slate", "Shell"))


# ---------------------------------------------------------------- Landmark

def polar_block(h, r0, r1, a0, a1, z0, z1, res, seed, **kw):
    """One stone of a round step: made straight, then bent round the middle. Angles in degrees."""
    mid = (r0 + r1) / 2
    L = math.radians(a1 - a0) * mid

    def bend(X):
        a = math.radians((a0 + a1) / 2) + X[:, 1] / mid
        return np.stack([X[:, 0] * np.cos(a), X[:, 0] * np.sin(a), X[:, 2]], -1)
    h.stone((r0, -L / 2 + 0.7, z0), (r1, L / 2 - 0.7, z1), res, seed=seed, bend=bend, skip=("-z",), **kw)


def landmark(h):
    """The Drowned Armillary: the keepers' model of the sky, nine metres high, its stone globe split and still alight inside."""
    seed = 91
    k = h.k
    rng = np.random.default_rng(seed)
    for step, (r0, r1, z0, z1, n) in enumerate(((236, 320, 0, 40, 22), (168, 250, 38, 82, 17), (60, 184, 80, 122, 11))):
        for i in range(n):
            if step == 0 and i in (5, 6):
                continue                                      # two blocks have slid away
            a = 360 / n * i + step * 7
            drop = -rng.uniform(0, 5)
            polar_block(h, r0, r1 + rng.uniform(-4, 0), a, a + 360 / n, z0, z1 + drop, 4.6, seed + i + step * 30, r=6, rough=2.0, bites=1.3, corners=1.2, shade=rng.uniform(0.88, 1.0))
    for i, (x, y, s, t) in enumerate(((60, 262, 62, 18), (6, 280, 44, -24), (104, 250, 36, 33))):
        h.stone((x - s / 2, y - s / 2, -4), (x + s / 2, y + s / 2, s * 0.62), 3.4, r=6, rough=2.2, bites=3, corners=3, skip=(), turn=t)

    def brass_band(U, W):
        return 0
    k.lathe([(186, 100), (189, 101), (189, 116), (186, 117)], 144, mat="Brass", ang=30)
    k.ticks(189, 120, (2.4, 1.8, 7), 108.5, long_every=10, mat="Brass", sh=0.85)
    # Four arms like breaking waves carry the globe.
    mid = 470.0

    def arms(inner):
        for q in range(4):
            a = 45 + 90 * q
            c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
            pts = curve([(150, 0, 96), (176, 0, 160), (190, 0, 240), (176, 0, 322), (140, 0, 372), (112, 0, 362), (110, 0, 338), (124, 0, 330)], 60)
            path = np.array([(p.x * c, p.x * s, p.z) for p in pts])
            inner.tube(path, [46, 40, 33, 27, 20, 14, 9, 5], 26, rough=0.05, scale=30, flat=0.72, up=(c, s, 0))
            for d in (-1, 1):                                 # ribs along the back
                off = np.array([-s, c, 0]) * d * 17
                inner.tube(path[:46] + off * np.linspace(1, 0.35, 46)[:, None] + np.array([c, s, 0]) * np.linspace(24, 14, 46)[:, None], [9, 8, 5, 3], 12, rough=0.05)
            foot = path[0]
            inner.tube(np.array([foot + (c * 26, s * 26, -20), foot + (0, 0, 22)]), [58, 44], 24, rough=0.06, scale=24)
    h.fused(arms, 3.2, None, 2, 1.0, rough=1.6, scale=18, layers=1.4, seed=seed)

    split = np.array([0.80, 0.42, 0.40])
    split /= np.linalg.norm(split)

    def globe(D):
        P = D * 128
        lat, lon = np.arcsin(np.clip(D[..., 2], -1, 1)), np.arctan2(D[..., 1], D[..., 0])
        grid = np.minimum(np.abs((np.degrees(lat) / 20 + 0.5) % 1 - 0.5) * 20, np.abs((np.degrees(lon) / 20 + 0.5) % 1 - 0.5) * 20 * np.maximum(np.cos(lat), 0.05))
        land = fbm(P, 74, seed + 1, 4)
        coast = sm(0.04, 0.09, land)
        R = 128 + 5.0 * coast + coast * 5 * np.clip(fbm(P, 22, seed + 2), 0, 1) - 2.0 * sm(0.9, 0.3, grid) + 0.5 * fbm(P, 9, seed + 3)
        ang = np.degrees(np.arccos(np.clip(D @ split, -1, 1))) + 13 * fbm(P, 46, seed + 5) + 7 * facets(P, 30, seed + 6, 0.3, False)
        line, _, _, _ = cells(P + 12 * pn(P, 30, 9)[..., None], 86, seed + 7)
        _, f2, _, _ = cells(P + 12 * pn(P, 30, 9)[..., None], 86, seed + 7)
        crackle = sm(4.5, 1.0, f2 - line) * sm(75, 38, ang)
        hole = sm(36, 31, ang)
        core = 86 + 8 * facets(P, 26, seed + 8, 0.35, False)
        R = mix(R - 16 * crackle, core, hole)
        lit = (hole > 0.75) | (crackle > 0.72)
        return dict(h=R, mat=np.where(lit, h.slot("Amber"), 0), shade=np.where(lit, 0.9, 1 - 0.4 * np.maximum(hole, crackle)), part=np.where(coast > 0.5, 0.62, 0.21), wear=1.0)
    h.globe(globe, 360, 190, (0, 0, mid))
    # Rings of brass. One has torn open.
    for r, w, t, m, gap in ((168, 20, 9, T(0, 0, mid) @ RX(24) @ RY(10), None), (204, 22, 10, T(0, 0, mid) @ RY(66) @ RX(16), None), (240, 24, 11, T(0, 0, mid) @ RX(-58) @ RY(-20), (150, 205))):
        if gap is None:
            k.lathe([(r - w, -t / 2 + 1.5), (r - w + 1.5, -t / 2), (r - 1.5, -t / 2), (r, -t / 2 + 1.5), (r, t / 2 - 1.5), (r - 1.5, t / 2), (r - w + 1.5, t / 2), (r - w, t / 2 - 1.5)], 160, M=m, closed=True, mat="Brass", ang=30)
        else:
            a0, a1 = gap[1], gap[0] + 360
            pts = [polar(r - w / 2 + 22 * max(0, 1 - (a - a0) / 30) ** 2, a, 26 * max(0, 1 - (a1 - a) / 26) ** 2) for a in np.linspace(a0, a1, 150)]
            k.sweep(pts, 1.0, section=[(-t / 2, -w / 2), (t / 2, -w / 2), (t / 2, w / 2), (-t / 2, w / 2)], up=(0, 0, 1), M=m, mat="Brass", ang=30)
        for f in (-1, 1):
            count = 96
            for i in range(count):
                a = 360 / count * i
                if gap and gap[0] - 6 < a < gap[1] + 12:
                    continue
                long = i % 8 == 0
                k.box((w * (0.62 if long else 0.34), 2.0, 1.4), M=m @ RZ(a) @ T(r - w * (0.36 if long else 0.24), 0, f * (t / 2 + 0.5)), c=0.3, mat="Brass", sh=0.95)
        for a in (20, 200):
            if gap and a == 200:
                continue
            k.ball((24, 24, 24), M=m @ T(*polar(r + 3, a)), seg=28, rows=18, mat="Brass")
    for a, tag in ((90, 1), (270, 1)):                        # the axis through the globe
        pass
    k.lathe([(9, mid + 124), (10, mid + 132), (6, mid + 138), (5, mid + 250), (8, mid + 256), (14, mid + 268), (10, mid + 282), (4, mid + 292), (0, mid + 330)], 40, mat="Brass", ang=50)
    k.lathe([(30, 118), (34, 128), (22, 142), (12, 160), (10, 250), (14, 300), (26, 336), (34, 350)], 64, ang=60, lobe=lambda a, t: 1 + 0.05 * math.cos(8 * a), mat="Slate")
    m = T(0, 0, mid + 268)
    for a in range(0, 360, 45):
        k.lathe([(0, 0), (3.4, 8), (0, 34)], 10, M=m @ RZ(a) @ RY(90) @ T(0, 0, 10), mat="Brass")
    # Roots up one side, barnacles on the steps.
    for i in range(7):
        a0 = 150 + 17 * i
        n = 110
        t = np.linspace(0, 1, n)
        a = np.radians(a0 + 60 * pn(np.stack([t * 100, t * 0 + i * 9, t * 0], -1), 34, i + 2) + 25 * t)
        z = np.interp(t, [0, 0.10, 0.2, 0.30, 0.42, 1], [4, 42, 44, 86, 124, 124 + (60 + 34 * (i % 3))])
        r = np.interp(t, [0, 0.10, 0.2, 0.30, 0.42, 0.7, 1], [326, 316, 262, 246, 178, 160, 150])
        R0 = 9.5 - 0.9 * (i % 4)
        h.tube(np.stack([np.cos(a) * r, np.sin(a) * r, z + R0 * 0.3], -1), [R0, R0 * 0.8, R0 * 0.6, 1.5], 16, "Wood", 0.18, 12, ribs=3, twist=420, seed=i + 1, cover=0.5)
    spots = []
    for _ in range(260):
        a = h.rng.choice((30, 80, 200, 300)) + h.rng.gauss(0, 17)
        st_ = h.rng.random()
        r, z, way = (316, h.rng.uniform(3, 34), None) if st_ < 0.6 else (246, h.rng.uniform(44, 76), None)
        p = polar(r, a, z)
        spots.append((p, (p[0], p[1], 50), h.rng.uniform(3, 9)))
    h.barnacles(spots)
    h.grow = lambda P: 0.95 * (1 - sm(20, 190, P[:, 2] + 60 * pn(P, 90, 3)))


# ---------------------------------------------------------------- Table

PIECES = {
    "SM_WallSlate_HD": (wall_lamp, 5200, 1024),
    "SM_WallSlate_HD2": (wall_arcade, 5200, 1024),
    "SM_WallSlate_HD3": (wall_breach, 5600, 1024),
    "SM_WallPipes_HD": (pipes_valve, 6000, 1024),
    "SM_WallPipes_HD2": (pipes_vessel, 6000, 1024),
    "SM_WallPipes_HD3": (pipes_clock, 6400, 1024),
    "SM_WallLow_HD": (low_plain, 2600, 1024),
    "SM_WallLow_HD2": (low_waves, 2600, 1024),
    "SM_WallLow_HD3": (low_broken, 3000, 1024),
    "SM_WallArch_HD": (arch_eye, 5200, 1024),
    "SM_WallArch_HD2": (arch_shell, 5200, 1024),
    "SM_CornerPost_HD": (corner_post, 2600, 512),
    "SM_CornerLow_HD": (corner_low, 1200, 512),
    "SM_Pillar_HD": (pillar_fluted, 3600, 1024),
    "SM_Pillar_HD2": (pillar_wound, 3600, 1024),
    "SM_Pillar_HD3": (pillar_broken, 4000, 1024),
    "SM_FloorSlate_HD": (floor_slate, 3600, 1024),
    "SM_FloorSlate_HD2": (floor_slate2, 3600, 1024),
    "SM_FloorSilt_HD": (floor_silt, 3600, 1024),
    "SM_FloorGrate_HD": (floor_grate, 6000, 1024),
    "SM_Halls_FloorWorn_HD": (floor_worn, 4200, 1024),
    "SM_Halls_FloorMosaic_HD": (floor_mosaic, 14000, 1024),
    "SM_Halls_Landmark_HD": (landmark, 14000, 1024),
}
# Pieces that have no older one: size, main slot, collision. Collision "Off": whoever places a landmark also blocks its ground.
NEW = {"SM_Halls_Landmark": ((660, 660, 820), "Slate", "Off")}
