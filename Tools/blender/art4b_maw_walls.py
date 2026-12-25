"""The Sleeper: walls, low walls, pillars and floors in detail. Shapes: art4b_maw_tools.py. Runner: art4b_maw_hd.py.

Joining up. A wall meets the next one at y = -200 and 200 in a crease 4 cm before its middle plane, its crown in one round profile;
a floor meets the next one in a level groove. Whatever is random fades out there, so any variant stands beside any other.
"""
import math

import numpy as np

import kit_hd_core as hc
from art4b_maw_tools import (TAU, RX, RY, RZ, SC, T, aim, baleen, bank, blush, bone_skin, cells, cushion, fbm, foot, limb, line, lobes, mix, patch, pearl, pebble, pn, pod, polar, rev, rib,
                             ring_path, rng_of, round_, skin, sm, tongue, vein_map, veins)
from kit_hd_parts import clip_box

WALL = clip_box((-20, -199.8, 0), (19.8, 199.8, 320))
EDGE = 4.0


def lens(U, W, cu, cv, high, wide, lean=0.0, bow=0.0):
    """An almond shape: < 0 inside, about cm outside. high and wide are halves."""
    t = (W - cv) / high
    u = U - cu - lean * t - bow * (t * t - 0.3)
    half = wide * np.clip(1 - t * t, 0, 1) ** 0.8
    return np.where(np.abs(t) < 1, np.abs(u) - half, np.hypot(u, (np.abs(t) - 1) * high))


def glow_sheet(h, H, U, W, d, light, web, level):
    """A sheet of light that fills the part of a wall where d < 0. It follows the outline of the opening, row by row."""
    along_w = np.ptp(W[d < 0]) >= np.ptp(U[d < 0]) if (d < 0).any() else True
    a, b = (W, U) if along_w else (U, W)
    ok = d < 0
    lo, hi = a[ok].min(), a[ok].max()
    ts = np.linspace(lo + 0.4, hi - 0.4, 15)
    first, last, mid = [], [], []
    for t in ts:
        near = ok & (np.abs(a - t) < 1.6)
        first.append(b[near].min() - 1.0)
        last.append(b[near].max() + 1.0)
    first, last = (np.convolve(np.pad(np.array(x), 1, "edge"), (0.25, 0.5, 0.25), "valid") for x in (first, last))

    def fn(u, v):
        k = (v if along_w else u) * 14
        i = np.clip(k.astype(int), 0, 13)
        f = k - i
        x0, x1 = first[i] * (1 - f) + first[i + 1] * f, last[i] * (1 - f) + last[i + 1] * f
        s_ = u if along_w else v
        y = x0 + (x1 - x0) * s_
        t = lo + (hi - lo) * k / 14
        P = np.stack([y, t], -1)
        dome = 1 - (2 * s_ - 1) ** 2
        fine = np.abs(pn(P, 13, light * 50)) + 0.4 * np.abs(pn(P, 6, light * 70))
        tone = light * (0.60 + 0.40 * sm(0.03, 0.20, fine)) * (0.55 + 0.45 * dome * np.sin(np.clip(0.08 + 0.84 * k / 14, 0, 1) * math.pi) ** 0.5)
        Y, Z = (y, t) if along_w else (t, y)
        return np.stack([level + 0.9 * dome, Y, Z], -1), dict(shade=tone)
    patch(h, fn, 6 if along_w else 28, 28 if along_w else 6, 0.8, "Amber", 0.4, wear=0.0)


def slit(out, h, U, W, still, cu, cv, high, wide, lean=0.0, bow=0.0, deep=5.0, light=0.62, seed=0.0, lip=6.0, up=3.5):
    """A crease that parts, with honey light behind thin skin and two soft lips."""
    d = lens(U, W, cu, cv, high, wide, lean, bow)
    P = np.stack([U, W], -1)
    web = np.abs(pn(P, 13, seed + 1)) + 0.4 * np.abs(pn(P, 6, seed + 2))
    inside = d < 0
    lips = np.exp(-((d - lip * 0.55) / (lip * 0.62)) ** 2)
    out["h"] = np.where(inside, out["h"] - deep * sm(0, -3.0, d), out["h"] + up * lips)
    out["shade"] = np.where(inside, 0.45, out["shade"] * (1 + 0.10 * lips))
    hit = (d < -0.45 * wide) & inside                         # the light is a sheet of its own: thinning cannot tear it
    level = float(np.median(out["h"][hit])) + 1.1 if hit.any() else 0.0
    glow_sheet(h, out["h"], U, W, d, light, web, level)


def lining_wall(h, seed, height_fn, change=(), top=305.0, res=1.4, foot_out=3.5):
    """height_fn(U, W, P) -> (0..1 swell, number) or a dict; the sheet stands EDGE cm out at both ends."""
    h.sill = "Coral"
    h.k.box((9, 400, 304), (-15.5, 0, 152), c=0, sh=0.35, part=0.0, mat="Coral")

    def fn(U, W):
        P = np.stack([U, W], -1)
        still = sm(0, 18, 200 - np.abs(U))
        f, own, deep = height_fn(U, W, P)
        low = foot_out * sm(46, 0, W + 8 * pn(P, 40, seed + 8)) + 2.0 * sm(270, 304, W)
        H = EDGE + still * (deep * f + 2.2 * pn(P, 90, seed + 7) + low + skin(P, seed + 11))
        out = dict(h=H, shade=0.60 + 0.40 * mix(0.5, f, still), mat=np.zeros(U.shape, int), part=np.where(still < 0.7, 0.0, 0.05 + 0.9 * own))
        for c in change:
            c(U, W, P, out, still)
        out["h"] = np.clip(out["h"], -10.8, 19.3)
        return out
    return h.field("x", -200, 200, 0, top, res, fn, skirt=-9.0)


def crown(h, seed, ribs=(), pearls=()):
    """The upper side, which the camera sees most: lining gathered into short folds across the wall, a deep crease on either side."""
    def fn(a, y):
        still = sm(0, 26, 200 - np.abs(y))
        c = np.cos(a)
        P = np.stack([y, c * 20], -1)
        w = y + 9 * pn(P, 46, seed) * still + 7 * c * np.sin(y * 0.05 + seed) * still
        f = round_(np.abs((w / 33.3 + 0.5) % 1 - 0.5) * 2, 0.8)
        who = np.floor(w / 33.3 + 0.5)
        own = hc.nhash(who, 0 * who, 0 * who, seed)
        lip = np.exp(-((np.abs(c) - 0.62) / 0.10) ** 2)
        mid = np.exp(-((c + 0.05 + 0.10 * np.sin(y * 0.09 + seed) * still) / 0.13) ** 2)
        add = still * (0.6 + 3.6 * f * (0.6 + 0.6 * own) - 3.0) - 2.2 * mid + 1.3 * lip + still * skin(np.stack([y, c * 24], -1) + 90, seed + 2, 0.8)
        return dict(add=add, shade=(0.70 + 0.30 * mix(0.6, f, still)) * (1 - 0.25 * mid), part=np.where(still < 0.8, 0.0, 0.05 + 0.9 * own))
    bank(h, 299, 19.0, fn, 19.6, power=0.55)
    for y, lean in ribs:                                      # the head of a rib comes through
        rib(h, line([(15, y, 292), (13, y + lean, 308), (4, y + lean, 316.5), (-8, y + lean, 316.0), (-15, y + lean, 307)], 40), [6.5, 7.6, 7.0, 6.2, 4.0], y, 0.62, (0, 1, 0), 26, keep=WALL, groove=False)
        for x in (-13, 15):
            cushion(h, (x * 0.9, y + lean, 306), (13, 27, 18), y + x, 6, keep=WALL)
    for y, x, r in pearls:
        pearl(h, (x, y, 316.2), r, seed=y)


def clamp(h, y, z, seed, wide=36.0, x=9.0, tall=17.0, turn=0.0):
    """Where the lining holds a rib."""
    limb(h, line([(1, y - wide / 2, z - 3), (13, y - wide * 0.27, z), (17.0, y, z + 1), (13, y + wide * 0.27, z), (1, y + wide / 2, z + 3)], 40), [2.6, 5.4, 5.8, 5.4, 2.6], "Coral", 24, 1.2, 0.62, lambda a, s, t: 0.5 * np.sin(s * 0.7 + a), seed=seed,
         up=(0, 0, 1), shade=0.95, keep=WALL)


# ---------------------------------------------------------------- Walls

def wall_folds(h):
    """Folds from top to bottom, two ribs through them, light in the creases."""
    def folds(U, W, P):
        f, own = lobes(U, W, 3, 40, 6.0, 13)
        g, _ = lobes(U, W, 9, 17, 6.0, 8)
        return f * (0.86 + 0.14 * g), own, 11.5
    spots = ((-160, 122, 34, 7.5, 4, 5), (-44, 196, 44, 9.0, -6, 7), (22, 92, 32, 7.0, 5, -5), (54, 236, 24, 5.5, -3, 4), (160, 176, 40, 8.5, 6, -6))

    def lights(U, W, P, out, still):
        for i, (y, z, hh, ww, lean, bow) in enumerate(spots):
            slit(out, h, U, W, still, y, z, hh, ww, lean, bow, seed=i * 3)
    lining_wall(h, 3, folds, (lights,))
    for i, (y, lean) in enumerate(((-102, 13), (102, -11))):
        rib(h, line([(2, y - lean, -2), (10.5, y - lean * 1.6, 70), (10.5, y - lean * 0.6, 170), (9, y + lean, 262), (3, y + lean * 1.6, 306)], 60), [15, 12.5, 11, 10.5, 12], i + 1, 0.66, (0, 1, 0), 40, keep=WALL)
        for j, z in enumerate((58 + 10 * i, 146 - 8 * i, 238 + 6 * i)):
            clamp(h, y + lean * (z - 110) / 150, z, i * 5 + j)
    crown(h, 3, ((-91, 0), (93, 0)))
    h.grow = blush()


def wall_drape(h):
    """Folds gathered in three knots, as curtains are."""
    knots = ((-126, 188), (4, 150), (130, 204))

    def folds(U, W, P):
        best, own = np.zeros(U.shape), np.zeros(U.shape)
        lo = -200.0
        for i, (ky, kz) in enumerate(knots):
            hi = 200.0 if i == 2 else (ky + knots[i + 1][0]) / 2
            hit = (U >= lo) & (U <= hi)
            s = np.where(U < ky, (U - ky) / (ky - lo), (U - ky) / (hi - ky))
            squeeze = np.exp(-((W - kz) / np.where(W > kz, 78, 60)) ** 2)
            p = 1 - 0.62 * squeeze
            q = np.sign(s) * np.abs(s) ** p + 0.16 * pn(np.stack([U, W * 0.45], -1), 50, i + 4) * (1 - np.abs(s)) * (1 - 0.7 * squeeze)
            n = 4.0
            f = round_(np.abs((q * n / 2 + 0.5) % 1 - 0.5) * 2, 0.8)
            f = f * (1 - 0.55 * squeeze * sm(1.0, 0.5, np.abs(s))) + 0.35 * np.exp(-((np.abs(W - kz) - 70) / 40) ** 2) * (1 - s * s) * sm(0, 0.4, f)
            best = np.where(hit, f, best)
            own = np.where(hit, hc.nhash(np.floor(q * n / 2 + 0.5), 0 * U + i, 0 * U, 3), own)
            lo = hi
        g, _ = lobes(U, W, 12, 13, 5.0, 6)
        return best * (0.86 + 0.14 * g), own, 12.0

    def lights(U, W, P, out, still):
        for i, (ky, kz) in enumerate(knots):
            slit(out, h, U, W, still, ky + (-1) ** i * 9, kz - 74, 36, 7.0, 3, 5, seed=i, light=0.60)
            slit(out, h, U, W, still, ky - (-1) ** i * 12, kz + 62, 26, 5.0, -3, -4, seed=i + 7, light=0.55)
    lining_wall(h, 8, folds, (lights,))
    for i, (ky, kz) in enumerate(knots):
        def knot(D, i=i):                                     # folds that turn into one another round a pearl
            a = np.arctan2(D[..., 2], D[..., 1]) + 0.9 * D[..., 0]
            f = np.abs(np.sin(5 * a + i)) ** 0.6
            q = np.hypot(D[..., 1], D[..., 2])
            hole = sm(0.55, 0.25, q) * (D[..., 0] > 0)
            return dict(h=20 * (0.84 + 0.16 * f - 0.35 * hole) + skin(D * 20, i, 0.6), shade=0.66 + 0.34 * f, mat=np.full(D.shape[:2], h.slot("Coral")))
        n0 = len(h.V)
        h.globe(knot, 130, 66, M=T(4.0, ky, kz) @ SC(0.72, 1.42, 1.22))
        h.V[n0] = WALL(h.V[n0])
        pearl(h, (11.2, ky, kz), 8.0 + i % 2, seed=i)
        for j, a in enumerate((205, 335, 250)):
            r = 32 + 3 * j
            pearl(h, (13 - j, ky + r * math.cos(math.radians(a)), kz + r * 0.9 * math.sin(math.radians(a))), 2.8 + 0.7 * (j % 2), seed=i * 3 + j)
    crown(h, 8, (), ((-126, 3, 5.0), (-116, 9, 3.4), (4, 5, 5.4), (130, 2, 4.6), (139, 8, 3.2)))
    h.grow = blush()


def wall_level(h):
    """Level folds, one hanging over the other. Light stands in four long creases, and pearls have come to rest on the folds in rows."""
    seams = ((-112, 246, 62, 0.8), (70, 212, 88, 1.0), (-70, 142, 96, 1.0), (104, 78, 66, 0.8))

    def fall(U):
        return 13 * np.sin(U * 0.031 + 0.8) * sm(0, 50, 200 - np.abs(U))

    def folds(U, W, P):
        sag = W + fall(U) + 9 * pn(P, 80, 4)
        f, own = lobes(U, sag * 1.12, 6, 40, 4.6, 9, along="u")
        g, _ = lobes(U, sag, 13, 15, 6.0, 5, along="u")
        return f * (0.84 + 0.16 * g), own, 10.5

    def light(U, W, P, out, still):
        for i, (y, z, half, much) in enumerate(seams):
            t = (U - y) / half
            d = W + fall(U) + 4 * pn(P, 60, 8) - z - fall(np.array(float(y)))
            wide = 4.6 * np.clip(1 - t * t, 0, 1) ** 0.7
            near_ = sm(1.12, 0.80, np.abs(t))
            roll = np.exp(-((np.abs(d) - 10.0) / 5.0) ** 2) * np.where(d > 0, 0.30, 1.0)   # the fold above lies flat, or it would hide the light from a camera up there
            m = near_ * np.where(d > 0, sm(34, 14, d), sm(-21, -13, d))
            out["h"] = mix(out["h"], 3 + 11 * roll, m)
            out["shade"] = mix(out["shade"], 0.62 + 0.38 * roll, m)
            deep = np.abs(d) < wide
            out["h"] = np.where(deep, 1.0, out["h"])
            out["shade"] = np.where(deep, 0.4, out["shade"])
            tt = np.linspace(-0.97, 0.97, 41)
            # Where the crease runs: solved on the grid, column by column.
            mids = []
            for q in tt:
                near = (np.abs(U - (y + q * half)) < 1.6) & (np.abs(W - z) < 45)
                mids.append(W[near][np.argmin(np.abs(d[near]))])
            mids = np.convolve(np.pad(np.array(mids), 3, "edge"), np.ones(7) / 7, "valid")

            def strip(u, v, y=y, half=half, much=much, mids=mids):
                q = -0.97 + 1.94 * u
                Z = np.interp(q, tt, mids) + (2 * v - 1) * (4.6 * np.clip(1 - q * q, 0, 1) ** 0.7 + 0.8)
                return np.stack([2.4 + 1.4 * (1 - (2 * v - 1) ** 2), y + q * half, Z], -1), dict(shade=much * 0.72 * (0.40 + 0.60 * np.clip(1 - q * q, 0, 1)) * (0.7 + 0.3 * sm(0.02, 0.2, np.abs(pn(np.stack([q * half, Z], -1), 12, y)))))
            patch(h, strip, 60, 6, 0.8, "Amber", 0.4, wear=0.0)
    lining_wall(h, 12, folds, (light,))
    rng = rng_of(7)
    for y, z, half, _ in seams:                                # pearls that lie on the fold below the light
        for k in range(3):
            u = y + half * (-0.62 + 0.30 * k + rng.uniform(-0.05, 0.05)) * (1 if z > 150 else -1)
            pearl(h, (11.5, u, z + float(fall(np.array(float(y)))) - float(fall(np.array(float(u)))) - 7.0), (4.6, 3.2, 2.4)[k], seed=k + z)
    crown(h, 15, (), ((-60, 4, 4.4), (92, 3, 5.0), (100, 9, 3.0)))
    h.grow = blush()


# ---------------------------------------------------------------- Walls, second kind

def oval_ring(cy, cz, ry, rz, x, wave=1.5, waves=5, seed=0.0, n=170):
    a = np.linspace(0, TAU, n)
    return np.stack([x + wave * np.sin(waves * a + seed), cy + ry * np.cos(a), cz + rz * np.sin(a)], -1)


def pane(h, out, U, W, P, cy, cz, ry, rz, net, seed, light=0.50, bulge=7.0, base=2.0, shadow=None):
    """Thin skin over an opening: light, a web of veins, darker towards the rim."""
    q = np.hypot((U - cy) / ry, (W - cz) / rz)
    inside = q < 1
    line_ = vein_map(U, W, net) if net else np.zeros(U.shape)
    fine = np.abs(pn(P, 17, seed)) + 0.45 * np.abs(pn(P, 8, seed + 1))
    glow = light * (0.40 + 0.60 * sm(0.02, 0.16, fine)) * (0.30 + 0.70 * sm(1.0, 0.30, q + 0.14 * pn(P, 60, seed + 2)))
    if shadow is not None:
        glow = glow * (1 - 0.72 * sm(3.5, -3.5, shadow))
    glow = glow * (1 - 0.86 * line_ ** 0.8)
    face = base + bulge * np.clip(1 - q * q, 0, 1) ** 0.7 + 2.6 * line_ + 0.8 * pn(P, 34, seed + 5) - 0.5 * sm(0.05, 0.0, np.abs(pn(P, 26, seed + 6)))
    out["h"] = np.where(inside, face, mix(out["h"], np.maximum(out["h"], 6.0), sm(1.25, 1.0, q)))
    thick = line_ > 0.55
    out["mat"] = np.where(inside & ~thick, h.slot("Amber"), out["mat"])
    out["shade"] = np.where(inside, np.where(thick, 0.62, glow), out["shade"])


def rim(h, cy, cz, ry, rz, seed, r=7.5, x=11.0):
    def fn(a, s, t):
        return dict(add=1.5 * np.abs(np.sin(s * 0.105 + 1.4 * np.sin(a))) ** 0.6 - 0.7, shade=0.80 + 0.20 * np.abs(np.sin(s * 0.105 + 1.4 * np.sin(a))) ** 0.6)
    limb(h, oval_ring(cy, cz, ry, rz, x, 1.2, 5, seed), r, "Coral", 34, 1.6, 0.86, fn, seed=seed, up=(1, 0, 0), keep=WALL, ends=False)


def alt_window(h):
    """A thin place: an oval of skin as high as two people, with light behind it."""
    def folds(U, W, P):
        f, own = lobes(U, W, 23, 42, 5.5, 14)
        return f, own, 10.5
    net = veins(5, (-104, 104), 34, 190, 5, 5.0, 3, 32) + veins(9, (118, 226), 196, 120, 4, 3.6, 2, 36)

    def win(U, W, P, out, still):
        pane(h, out, U, W, P, 6, 170, 122, 104, net, 3, 0.56)
    lining_wall(h, 23, folds, (win,), res=1.35)
    rim(h, 6, 170, 123, 105, 1, 8.0)
    rim(h, 6, 169, 136, 117, 4, 4.6, 7.5)
    for i, y in enumerate((-172, 175)):
        rib(h, line([(2, y, -2), (12, y + 3, 80), (11, y - 2, 200), (4, y, 306)], 50), [12, 10, 9.4, 10.5], i + 11, 0.62, (0, 1, 0), 30, keep=WALL)
        for j, z in enumerate((66, 232)):
            clamp(h, y, z + 8 * i, i * 5 + j + 3, 32)
    crown(h, 23, ((-172, 0), (175, 0)))
    h.grow = blush()


def alt_lantern(h):
    """Ribs, and thin skin stretched from one to the next."""
    ys = [-168 + 56 * i for i in range(7)]
    lean = [7 * math.sin(i * 1.9) for i in range(7)]

    def folds(U, W, P):
        f, own = lobes(U, W, 31, 30, 5.0, 9)
        return f, own, 9.0

    def skins(U, W, P, out, still):
        t = np.clip(W / 300, 0, 1)
        for i in range(6):
            left = ys[i] + lean[i] * np.sin(t * math.pi) + 5
            right = ys[i + 1] + lean[i + 1] * np.sin(t * math.pi) - 5
            mid, half = (left + right) / 2, (right - left) / 2
            z0, z1 = 44 + 18 * math.sin(i * 2.1), 268 + 12 * math.sin(i * 1.3 + 1)
            u = (U - mid) / half
            v = (W - (z0 + z1) / 2) / ((z1 - z0) / 2)
            q = (np.abs(u) ** 5 + np.abs(v) ** 7) ** (1 / 5.5)
            inside = q < 0.93
            pull = np.abs(np.sin(W * 0.105 + 0.7 * u * u + i + 1.5 * pn(P, 60, i))) ** 0.7
            fine = np.abs(pn(P * np.array([1, 0.35]), 26, i + 3))
            dark = i in (1, 4)
            glow = (0.20 if dark else 0.52) * (0.55 + 0.45 * pull) * (0.62 + 0.38 * sm(0.0, 0.10, fine)) * (0.40 + 0.60 * sm(0.93, 0.25, q))
            face = 1.0 + 4.5 * u * u - 2.0 * (1 - pull) + 0.6 * pn(P, 20, i)
            out["h"] = np.where(inside, face, np.where(q < 1.12, np.maximum(out["h"], 8.5), out["h"]))
            out["mat"] = np.where(inside, h.slot("Amber"), out["mat"])
            out["shade"] = np.where(inside, glow, out["shade"])
    lining_wall(h, 31, folds, (skins,), res=1.35)
    for i, y in enumerate(ys):
        t = np.linspace(0, 1, 60)
        path = np.stack([3 + 8.2 * np.sin(np.clip(t * 1.1, 0, 1) * math.pi) ** 0.6, y + lean[i] * np.sin(t * math.pi), -2 + 310 * t], -1)
        rib(h, path, [10.4, 8.4, 7.4, 7.8, 9.6], i + 21, 0.75, (0, 1, 0), 28, keep=WALL)
    for z, s in ((40, 1), (282, 2)):                          # two hems into which all of them run
        limb(h, np.stack([np.full(120, 9.0) - 5.5 * sm(0.93, 1.0, np.abs(np.linspace(-1, 1, 120))), np.linspace(-199, 199, 120), z + 5 * np.sin(np.linspace(0, 11, 120) + s) * sm(1.0, 0.85, np.abs(np.linspace(-1, 1, 120)))], -1), 8.0, "Coral", 30, 1.7, 0.95,
             lambda a, s, t: 1.6 * np.abs(np.sin(s * 0.085 + 0.8 * np.sin(a))) ** 0.6 - 0.8, seed=s, up=(1, 0, 0), keep=WALL)
    crown(h, 31, [(y, 0) for y in ys[1::2]])
    h.grow = blush()


def fish(U, W, cu, cv, L):
    """Outline of a fish asleep: < 0 inside, cm."""
    u, v = (U - cu) / L, (W - cv) / L
    body = np.abs(v + 0.05 * np.sin(u * 3)) - 0.24 * np.clip(1 - (u * 1.25) ** 2, 0, 1) ** 0.75
    tail = np.where((u > 0.66) & (u < 1.05), np.abs(v) - 0.62 * (u - 0.66) - 0.02 + 0.5 * np.clip(u - 0.92, 0, 1) * (np.abs(v) < 0.1), 9)
    fin = np.where((u > -0.2) & (u < 0.35), np.abs(v - 0.24 - 0.10 * (0.35 - u)) - 0.12 * np.clip(0.35 - u, 0, 1), 9)
    return np.minimum(np.minimum(np.where(np.abs(u) < 0.8, body, 9), tail), fin) * L


def alt_rounds(h):
    """Three round windows. A shadow swims in the largest."""
    wins = ((-122, 196, 58, 56), (18, 176, 72, 74), (140, 214, 42, 40))

    def folds(U, W, P):
        f, own = lobes(U, W, 41, 38, 5.0, 16)
        return f, own, 10.0
    nets = [veins(2, (-172, 160), 38, 84, 4, 3.4, 2, 36), veins(3, (74, 226), 205, 60, 3, 3.0, 2, 30), veins(4, (176, 236), 205, 60, 4, 2.6, 2, 36)]

    def win(U, W, P, out, still):
        for i, (cy, cz, a, b) in enumerate(wins):
            pane(h, out, U, W, P, cy, cz, a, b, nets[i], i * 5 + 2, 0.56, 5.0, 2.0, fish(U, W, 8, 168, 50) if i == 1 else None)
        for y, z, hh in ((-52, 72, 26), (88, 74, 30), (-168, 82, 22)):
            slit(out, h, U, W, still, y, z, hh, 5.6, 3, 4, seed=y, light=0.55)
    lining_wall(h, 41, folds, (win,), res=1.5)
    for i, (cy, cz, a, b) in enumerate(wins):
        rim(h, cy, cz, a + 1, b + 1, i + 1, 6.8 - 0.8 * (i == 2))
        rim(h, cy, cz - 1, a + 11, b + 10, i + 5, 3.8, 7.0)
    k = 0
    for y0, n, L in ((-56, 5, 150), (100, 6, 170), (-188, 2, 120)):
        for i in range(n):
            y = y0 + 7.4 * i
            q = L * (1 - 0.32 * abs(i - n / 2) / n) * (0.92 + 0.08 * math.sin(i * 2.4))
            baleen(h, [(5, y, 304), (14.5, y + 1, 284), (15.5, y + 3 * math.sin(i), 300 - q * 0.6), (12.5, y + 2, 300 - q)], [5.4, 5.6, 4.6, 1.4], (0.5, 1, 0), k, 12, "Shell" if k % 4 == 1 else "Bone", 5.5, 1 if k % 2 else -1, 1.0)
            k += 1
    crown(h, 41, (), ((18, 4, 5.0), (27, 9, 3.2), (-120, 5, 3.8)))
    h.grow = blush()


# ---------------------------------------------------------------- Low walls

LOW = clip_box((-19.9, -199.8, 0), (19.9, 199.8, 59.8))


def low_body(h, seed, high=43.0, folds=33.3, deep=3.4, still_high=None):
    h.sill = "Coral"
    h.k.box((20, 399, 20), (0, 0, 10), c=0, sh=0.5, part=0.0)

    def fn(a, y):
        still = sm(0, 26, 200 - np.abs(y))
        c = np.cos(a)
        P = np.stack([y, a * 22], -1)
        w = y + (8 * pn(P, 50, seed) + 9 * np.sin(y * 0.031 + seed) * np.abs(c)) * still
        f = round_(np.abs((w / folds + 0.5) % 1 - 0.5) * 2, 0.8)
        own = hc.nhash(np.floor(w / folds + 0.5), 0 * w, 0 * w, seed)
        crease = np.exp(-((np.sin(a) - 0.52 - 0.06 * np.sin(y * 0.07) * still) / 0.06) ** 2)
        return dict(add=still * (deep * f * (0.6 + 0.6 * own) - deep * 0.8) - 2.0 * crease + still * skin(P, seed, 0.9), shade=(0.66 + 0.34 * mix(0.6, f, still)) * (1 - 0.2 * crease),
                    part=np.where(still < 0.8, 0.0, 0.05 + 0.9 * own), high=1 + 0.06 * still * pn(np.stack([y, 0 * y], -1), 60, seed + 3))
    return bank(h, 0, high, fn, 19.8, 1.5)


def peg(h, at, r, high, seed, lean=(0, 0)):
    """A blunt tooth of ivory, worn flat, stained round its foot."""
    def fn(a, v):
        t = np.clip(v / 0.72, 0, 1)
        top = np.clip((v - 0.72) / 0.28, 0, 1)
        q = r * (1.0 + 0.06 * np.sin(t * 3) - 0.24 * t ** 2.4) * np.cos(top * math.pi / 2) ** 0.75
        add = bone_skin(t * high, a, seed, r) * 0.55 * (1 - top * 0.6)
        z = high * (0.86 * t + 0.14 * np.sin(top * math.pi / 2)) + 0.8 * pn(np.stack([np.cos(a) * q, np.sin(a) * q, 0 * a], -1), 7, seed) * top
        return dict(r=np.maximum(0, (q + add * (top < 0.98)) * (1 + 0.05 * np.cos(4 * a + seed))) * (v < 0.9999), z=z, shade=0.72 + 0.28 * sm(0, 0.35, t))
    M = T(*at) @ RX(lean[0]) @ RY(lean[1]) @ SC(0.88, 1.2, 1)
    rev(h, fn, 44, 30, M=M, mat="Bone", keep=None)


def low_pegs(h):
    """A soft ridge with blunt pegs along its back, some worn down, one gone."""
    top = low_body(h, 2, 36)
    rng = rng_of(3)
    for i in range(10):
        y = -180 + 40 * i
        z = top(y) - 4
        r = rng.uniform(8.2, 10.0)
        limb(h, ring_path(r * 0.98, r * 1.32, 0, 60) + np.array([0, y, z + 2.5]), 3.4, "Coral", 18, 1.3, 1, lambda a, s, t: 0.8 * np.sin(s * 0.9), seed=i, shade=0.95, ends=False, up=(0, 0, 1), keep=LOW)
        if i == 6:
            continue
        peg(h, (rng.uniform(-1.5, 1.5), y, z - 1), r, min(59.2 - z, rng.uniform(15, 23)), i, (rng.uniform(-7, 7), rng.uniform(-6, 6)))
    h.grow = blush(26)


def low_rolls(h):
    """Two rolls of lining twisted over each other, pearls where they part."""
    low_body(h, 5, 24, deep=1.4)
    for j in range(2):
        y = np.linspace(-199, 199, 190)
        still = sm(0, 44, 200 - np.abs(y))
        p = y / 400 * TAU * 2.5 + math.pi * j
        path = np.stack([9.0 * np.cos(p) * still, y, 31 + 9.5 * np.sin(p) * still], -1)
        limb(h, path, [15.6, 12.8, 12.4, 13.2, 12.2, 12.8, 15.6], "Coral", 46, 1.6, 1.0, lambda a, s, t, j=j: dict(add=1.5 * round_(np.abs(np.sin(2 * a + s * 0.055 + j)), 0.7) - 1.2, shade=0.72 + 0.28 * round_(np.abs(np.sin(2 * a + s * 0.055 + j)), 0.7)), seed=j + 4, keep=LOW,
             part=0.0, ends=False)
    for e in (-1, 1):                                         # both rolls end in the same round, closed by one cap
        a = np.arange(40) / 40 * TAU
        cap = np.stack([15.3 * np.cos(a), np.full(40, e * 199.2), 31 + 15.3 * np.sin(a)], -1)
        i = np.arange(40)
        f = np.stack([i, (i + 1) % 40, np.full(40, 40)], -1)
        h.add(LOW(np.concatenate([cap, [[0, e * 199.2, 31]]])), f if e < 0 else f[:, ::-1], "Coral", 0.0, 0.62)
    for i, (y, x, r) in enumerate(((-120, 13, 4.8), (-112, 15, 3.0), (-40, -13, 5.0), (-38, 13, 3.8), (40, 14, 5.4), (50, 15.5, 3.2), (121, -13, 4.4), (122, 13.4, 4.6), (113, 15, 2.8))):
        pearl(h, (x, y, 32 + 2 * math.sin(i)), r, seed=i)
    h.grow = blush(26)


def low_rib(h):
    """Cushions in a row, and one long rib that came to lie along them."""
    h.sill = "Coral"
    h.k.box((20, 399, 22), (0, 0, 11), c=0, sh=0.5, part=0.0)
    ys = [-200] + [-164 + 41 * i for i in range(9)] + [200]
    rng = rng_of(9)
    for i, y in enumerate(ys):
        ends = i in (0, len(ys) - 1)
        s = (40, 54, 52) if ends else (40, rng.uniform(46, 56), rng.uniform(44, 56))
        n0 = len(h.V)
        cushion(h, (0, y, 19 if ends else rng.uniform(15, 22)), s, 3.0 if ends else i + 1.0, (3, 0, 5)[i % 3], turn=0 if ends else rng.uniform(0, 40), deep=0.10)
        h.V[n0] = LOW(h.V[n0])
        if ends:
            h.part[n0][:] = 0
    path = line([(4, -150, 40), (3, -104, 47), (-1, -40, 49.5), (-4, 36, 49.0), (-2, 100, 46), (3, 146, 38)], 90)
    rib(h, path, [8.2, 6.6, 5.6, 5.4, 5.6, 4.4], 3, 0.62, (1, 0, 0), 34, keep=LOW)
    for i, y in enumerate((-70, 62)):
        limb(h, line([(17, y - 3, 20), (13, y, 42), (0, y + 1, 54), (-14, y, 42), (-17, y - 2, 20)], 40), [3.0, 4.4, 5.0, 4.4, 3.0], "Coral", 24, 1.2, 0.8, seed=i + 5, up=(0, 1, 0), keep=LOW)
    for i, (y, x) in enumerate(((-128, 14), (-18, 15), (104, 14), (-90, -15), (20, -15))):
        pearl(h, (x, y, 34), 3.4 + 0.9 * (i % 3), seed=i)
    h.grow = blush(26)


# ---------------------------------------------------------------- Pillars

ROUND = clip_box((-45, -45, 0), (45, 45, 320))


def roof(h, r, seed, folds=11, z=320.0, low=24.0, heart=True):
    """The upper end of a pillar, which the camera of the game looks down on: a thick roll outside, inside it folds that turn in to a small light."""
    r = r - 0.6

    def fn(a, v):
        t = 1 - v
        P1 = np.stack([np.cos(a), np.sin(a), 0 * a], -1)
        w = 0.35 * pn(P1, 0.7, seed)
        outer = round_(np.abs(np.sin(folds / 2 * a + w)), 0.8)
        turn = (folds - 2) / 2 * a + 3.4 * (0.6 - np.minimum(t, 0.6)) + w
        inner = round_(np.abs(np.sin(turn)), 0.8)
        k = np.clip((t - 0.60) / 0.40, 0, 1)
        roll = np.sqrt(np.clip(1 - (2 * k - 1) ** 2, 0, 1))
        rim_ = sm(0.80, 1.0, t)
        out_z = z - 7.5 + 7.2 * roll - low * rim_ ** 2.2 - 3.0 * (1 - outer) * roll
        q = np.clip(t / 0.60, 0, 1)
        in_z = z - 7.0 + 6.0 * np.sin(q * math.pi) ** 0.8 * (0.62 + 0.38 * inner) - 2.6 * (1 - inner) * sm(0.05, 0.4, q)
        zz = np.where(t > 0.60, out_z, in_z)
        P = np.stack([np.cos(a) * t * r, np.sin(a) * t * r], -1)
        tone = np.where(t > 0.60, 0.62 + 0.38 * outer * (0.4 + 0.6 * roll), 0.60 + 0.40 * inner * np.sin(q * math.pi) ** 0.5)
        return dict(r=r * t * np.where(t > 0.6, 0.955 + 0.045 * outer, 1.0) * (1 - 0.03 * sm(0.96, 1.0, t)), z=np.minimum(zz + skin(P, seed, 0.7) * 0.7, z), shade=tone)
    rev(h, fn, 200, 70, mat="Coral", keep=ROUND)
    if heart:
        pod(h, T(0, 0, z - 10) @ RZ(seed * 20), 8.4, 11, 5, 0.75, seed, None, 0.8, fine=0.6)
        for i in range(5):
            pearl(h, polar(11.6, 72 * i + seed * 20 + 36, z - 5.0), 2.0 + 0.7 * (i % 2), seed=i)


def pillar_cords(h):
    """Five cords twisted round each other, wide where they grow into floor and roof."""
    for j in range(5):
        t = np.linspace(0, 1, 110)
        q = 14.5 + 20 * np.abs(2 * t - 1) ** 3.2
        a = np.radians(72 * j + 160 * t)
        path = np.stack([q * np.cos(a), q * np.sin(a), 2 + 306 * t], -1)
        if j % 2:
            limb(h, path, [15, 11.6, 10.6, 10.6, 11.6, 15], "Coral", 44, 1.7, 1, lambda a, s, t: 1.0 * np.sin(3 * a + s * 0.05), seed=j + 1, keep=ROUND)
        else:
            rib(h, path, [13.5, 10.6, 9.4, 9.4, 10.6, 13.5], j + 1, 0.86, (1, 0, 0), 40, keep=ROUND)
    rev(h, lambda a, v: dict(r=11.5, z=24 + 270 * v, shade=0.60 * (0.4 + 0.6 * sm(0.02, 0.2, np.abs(pn(np.stack([np.cos(a) * 11, np.sin(a) * 11, v * 270], -1), 12, 3))))), 60, 120, mat="Amber", part=0.4, wear=0)
    for z, tilt, s in ((102, 7, 1), (212, -6, 2)):
        ring = ring_path(27.5, 27.5, 0, 120, 1.6, 4, s)
        ring[:, 2] += z + np.sin(np.radians(tilt)) * ring[:, 0]
        limb(h, ring, 6.4, "Coral", 28, 1.5, 0.8, lambda a, s, t: 1.0 * np.sin(s * 0.36 + 2 * np.sin(a)), seed=s + 7, up=(0, 0, 1), ends=False, keep=ROUND)
    foot(h, 45, 45, 24, 5, 11, seg=180, rows=40, keep=ROUND)
    roof(h, 45, 5)
    h.grow = blush()


def vertebra(h, at, r, high, seed, M=None, wings=1.0, seg=96, spine=1.0):
    """One bone of a back: drawn-in waist, two wings, one spine, a hollow in its upper side."""
    def fn(a, v):
        body = np.clip((v - 0.06) / 0.70, 0, 1)
        top = np.clip((v - 0.76) / 0.24, 0, 1)
        k = 2 * body - 1
        P = np.stack([np.cos(a) * r, np.sin(a) * r, body * high + seed * 40], -1)
        near = lambda b, w: np.exp(-((np.abs((a - b + math.pi) % TAU - math.pi)) / w) ** 2)
        horn = np.exp(-((k + 0.05) / 0.42) ** 2)
        q = r * (0.70 + 0.30 * np.abs(k) ** 2.4) + wings * r * (0.95 * near(1.35, 0.20) + 0.95 * near(-1.35, 0.20) + spine * 0.90 * near(math.pi, 0.18)) * horn
        q = q + 0.5 * fbm(P, 6, seed) - 1.6 * np.clip(fbm(P, 12, seed + 3) - 0.16, 0, 1) + 0.05 * r * sm(0.80, 0.94, np.abs(k))
        z = high * (body - 0.5) - (top > 0) * 0.16 * r * np.sin(top * math.pi / 2) ** 1.4 * sm(0, 0.3, top) - (v < 0.06) * 0
        r_ = np.where(v < 0.06, q * v / 0.06, q * (1 - top))
        return dict(r=r_, z=z, shade=(0.70 + 0.30 * k * k) * (1 - 0.30 * sm(0.2, 0.8, top)))
    rev(h, fn, seg, 52, at if M is None else (0, 0, 0), M, mat="Bone")


def pillar_spine(h):
    """A backbone that carries the roof."""
    for i in range(6):
        z = 58 + 41 * i
        M = T(2.5 * math.sin(i * 1.7), 2.5 * math.cos(i * 1.3), z) @ RZ(22 * i) @ RX(2.5 * math.sin(i * 2.2))
        n0 = len(h.V)
        vertebra(h, None, 23.5 + 1.2 * math.cos(i), 33, i + 1, M)
        h.V[n0] = ROUND(h.V[n0])
        rev(h, lambda a, v, i=i: dict(r=17.0 * np.sin(np.clip(v, 0.02, 0.98) * math.pi) ** 0.3, z=-7 + 14 * v, shade=0.55 * (0.5 + 0.5 * sm(0.02, 0.2, np.abs(pn(np.stack([np.cos(a) * 17, np.sin(a) * 17, v * 14 + i * 9], -1), 8, i))))), 60, 14, (0, 0, z + 20.5), mat="Amber", part=0.4, wear=0)
    foot(h, 45, 45, 46, 9, 9, seg=180, rows=60, keep=ROUND, slope=1.3)
    # The roof end hangs down round the last bone.
    def fn(a, v):
        f = round_(np.abs(np.sin(4.5 * a + 0.7 * np.sin(2 * a))), 0.8)
        z = 262 + 44 * v
        P = np.stack([np.cos(a) * 34, np.sin(a) * 34, z], -1)
        return dict(r=26 + 14 * sm(0, 1, v) ** 1.2 + 2.6 * f * sm(0, 0.2, v) + skin(P, 4, 0.8), z=z + 7 * (1 - v) * (1 - f), shade=0.64 + 0.36 * f)
    rev(h, fn, 180, 34, mat="Coral", keep=ROUND)
    roof(h, 45, 9, 9)
    for i in range(4):
        a = 90 * i + 30
        t = np.linspace(0, 1, 50)
        ang = np.radians(a + 150 * t + 14 * np.sin(t * 9 + i))
        q = 25.5 + 12.5 * np.abs(2 * t - 1) ** 3 + 2.2 * np.sin(t * 21 + i)
        limb(h, np.stack([q * np.cos(ang), q * np.sin(ang), 14 + 282 * t], -1), [6.4, 4.0, 3.0, 3.2, 4.0, 6.4], "Coral", 20, 1.6, 1, lambda a, s, t: 0.6 * np.sin(s * 0.4 + 2 * np.sin(a)), seed=i, keep=ROUND)
    h.grow = blush()


SLITS = ((0.5, 92), (2.55, 222), (4.6, 96), (0.75, 232), (4.9, 226), (2.6, 88))


def pillar_trunk(h):
    """A trunk of folds, drawn in at the waist by a ring, with three lit slits."""
    def fn(a, v):
        z = 306 * v
        k = np.abs(2 * v - 1)
        tw = a + 0.9 * (v - 0.5)
        n = 11
        P = np.stack([np.cos(a) * 28, np.sin(a) * 28, z], -1)
        w = tw + 0.16 * pn(P * np.array([1, 1, 0.3]), 26, 4)
        f = round_(np.abs(np.sin(n / 2 * w)), 0.8)
        q = 23.5 + 12.0 * k ** 3 + 4.4 * f * (0.45 + 0.55 * k) - 3.0 * np.exp(-((z - 158) / 20) ** 2) + 2.0 * pn(P, 60, 6) + skin(P, 5, 0.9)
        shade = 0.62 + 0.38 * f
        for i, (b, c) in enumerate(SLITS):
            t = (z - c) / 38
            half = 5.6 * np.clip(1 - t * t, 0, 1) ** 0.8
            u = ((a - b - 0.06 * t + math.pi) % TAU - math.pi) * 27
            inside = np.abs(u) < half
            lip = np.exp(-((np.abs(u) - half - 3) / 3) ** 2) * (np.abs(t) < 1.1)
            q = np.where(inside, q - 5 * sm(0, 2.5, half - np.abs(u)), q + 2.6 * lip)
            shade = np.where(inside, 0.45, shade)
        return dict(r=q, z=z, shade=shade)
    rev(h, fn, 230, 210, mat="Coral", keep=ROUND)
    for i, (b, c) in enumerate(SLITS):

        def pane(u, v, b=b, c=c, i=i):
            t = -0.98 + 1.96 * v
            half = 5.6 * np.clip(1 - t * t, 0, 1) ** 0.8 + 0.5
            a = b + 0.06 * t + (2 * u - 1) * half / 27
            z = c + 38 * t
            q = fn(np.full(a.shape, b) + 0.06 * t, z / 306)["r"]
            q = np.convolve(np.pad(q[0], 3, "edge"), np.ones(7) / 7, "valid")[None, :] + 1.0 + 0.9 * (1 - (2 * u - 1) ** 2)
            tone = 0.70 * (0.55 + 0.45 * sm(0.02, 0.2, np.abs(pn(np.stack([a * 27, z], -1), 11, i)))) * (0.6 + 0.4 * (1 - t * t))
            return np.stack([q * np.cos(a), q * np.sin(a), z], -1), dict(shade=tone)
        patch(h, pane, 6, 28, 0.8, "Amber", 0.4, wear=0.0, keep=ROUND)
    ring = ring_path(26, 26, 158, 120, 1.6, 3)
    limb(h, ring, 7.0, "Coral", 30, 1.4, 0.9, lambda a, s, t: 1.3 * np.sin(s * 0.42 + 2 * np.sin(a)), seed=3, up=(0, 0, 1), ends=False, keep=ROUND)
    ring[:, 2] += 9
    rib(h, ring, 4.4, 5, 0.8, (0, 0, 1), 20, 1.5, keep=ROUND, groove=False)
    for i in range(7):
        pearl(h, polar(32.5, 51.4 * i + 9, 153 + 3 * math.sin(i * 2)), 3.2 + 0.8 * (i % 2), seed=i)
    foot(h, 45, 45, 26, 3, 11, seg=180, rows=40, keep=ROUND)
    roof(h, 45, 3)
    h.grow = blush()


# ---------------------------------------------------------------- Floors

GROOVE = -3.3
TONE = 0.64                                                   # the ground is the darkest thing in the region, so that warnings stand out


def soft(d, w):
    """Like round_, with a slope that small squares can follow."""
    e = np.clip(np.asarray(d, float) / w, 0, 1)
    return 1 - (1 - e) ** 2.4


def rose(P, seed, amount=0.42):
    return amount * sm(-0.05, 0.75, pn(P, 95, seed + 5) + 0.35 * pn(P, 30, seed + 6))


def under(h):
    h.k.box((400, 400, 12), (0, 0, -14), c=0, sh=0.3, mat="Coral", part=0.0)


def pads(U, V, seed, count, bend, wander=1.0):
    """Cushions on a grid that has been pushed about. Returns (0..1, number). The rim of the tile is a crease all round."""
    P = np.stack([U, V], -1)
    inner = sm(0, 62, 200 - np.maximum(np.abs(U), np.abs(V)))
    x = U + bend * inner * (pn(P, 95, seed) + 0.45 * pn(P, 40, seed + 1))
    y = V + bend * inner * (pn(P, 95, seed + 3) + 0.45 * pn(P, 40, seed + 4))
    s = 400 / count
    i, j = np.floor((x + 200) / s), np.floor((y + 200) / s)
    fx, fy = (x + 200) / s - i, (y + 200) / s - j
    ex, ey = np.minimum(fx, 1 - fx) * s, np.minimum(fy, 1 - fy) * s
    d = 14 - np.hypot(np.maximum(14 - ex, 0), np.maximum(14 - ey, 0))
    d = np.where((ex > 14) & (ey > 14), np.minimum(ex, ey), d)
    edge = (i <= 0) | (j <= 0) | (i >= count - 1) | (j >= count - 1)
    return np.clip(d, 0, None), np.where(edge, 0.0, 0.03 + 0.95 * hc.nhash(i, j, 0 * i, seed)), inner


def ground(h, seed, fn, res=1.6, high=2.2):
    under(h)

    def sheet(U, V):
        out = fn(U, V, np.stack([U, V], -1))
        out["h"] = np.clip(out["h"], -7.5, high)
        out.setdefault("cover", rose(out["P"] if "P" in out else np.stack([U, V], -1), seed) * (np.asarray(out.get("mat", 0 * U)) == h.slot("Coral")))
        out.pop("P", None)
        return out
    height = h.field("z", -200, 200, -200, 200, res, sheet)
    return height


def pad_floor(U, V, P, seed, count, bend, high, wide, tone=TONE):
    d, own, inner = pads(U, V, seed, count, bend)
    f = soft(d, wide)
    level = (own - 0.5) * 0.9 * inner * (own > 0)
    H = GROOVE + f * (high + level) + skin(P, seed) * 0.8 * sm(0, 6, d) + 0.7 * pn(P, 70, seed + 6) * inner
    return d, own, inner, f, dict(h=H, shade=tone * (0.60 + 0.40 * f), part=own, mat=np.zeros(U.shape, int))


def floor_pads(h):
    def fn(U, V, P):
        return pad_floor(U, V, P, 2, 4, 34, 3.7, 20)[4]
    ground(h, 2, fn)


def floor_swells(h):
    """A few long, broad swells that lie beside each other, like sand under a slow tide."""
    def fn(U, V, P):
        inner = sm(0, 54, 200 - np.maximum(np.abs(U), np.abs(V)))
        w = (0.42 * U + 0.90 * V) / 66 + 0.62 * pn(P, 150, 4) + 0.10 * pn(P, 60, 5)
        f = soft(np.abs((w + 0.5) % 1 - 0.5) * 2, 0.95)
        ripple = np.sin(w * TAU * 3 + 2 * pn(P, 45, 9))
        H = GROOVE + inner * (4.4 * f + 0.35 * ripple * f + 0.6 * pn(P, 60, 8)) + skin(P, 7) * 0.8 * inner
        return dict(h=H, shade=TONE * (0.56 + 0.44 * mix(0.35, f, inner)), part=0.0, cover=rose(P, 3))
    ground(h, 3, fn)


def floor_rosette(h):
    """Pads round one place where all folds meet."""
    def fn(U, V, P):
        d, own, inner, f, out = pad_floor(U, V, P, 14, 5, 30, 3.4, 18)
        x, y = U - 14, V + 10
        q, a = np.hypot(x, y) * (1 + 0.05 * pn(P, 50, 2)), np.arctan2(y, x)
        n = 17
        g = soft(np.abs(np.sin(n / 2 * a + q * 0.030 + 0.5 * pn(P, 40, 6))), 0.95)
        rose = GROOVE + 1.0 + (2.9 * g + 1.0) * sm(5, 30, q) * sm(92, 78, q) + 1.2 * np.exp(-((q - 26) / 10) ** 2) + skin(P, 6) * 0.7
        m = sm(92, 86, q)
        out["h"] = mix(out["h"] - 0.0, rose, m) - 2.0 * np.exp(-((q - 90) / 3.5) ** 2)
        out["shade"] = mix(out["shade"], TONE * (0.58 + 0.42 * g * sm(3, 24, q)), m)
        out["part"] = np.where(m > 0.5, 0.42, out["part"])
        return out
    ground(h, 14, fn)


def alt_pearls(h):
    """Small pads, and pearls in the joints where something has lain long enough."""
    def fn(U, V, P):
        return pad_floor(U, V, P, 7, 7, 24, 3.5, 14)[4]
    height = ground(h, 7, fn, 1.55)
    rng = rng_of(7)
    made = 0
    for i in range(900):
        x, y = rng.uniform(-168, 168, 2)
        z = float(height(np.array(x), np.array(y)))
        if z > -2.6 or rng.random() < 0.25 + 0.5 * (math.sin(x * 0.02 + 1) * math.cos(y * 0.017) < 0):
            continue
        r = rng.uniform(1.6, 4.2)
        pearl(h, (x, y, min(1.4 - r, z + r * 0.55)), r, rng.uniform(0.8, 1), i)
        made += 1
        if made > 54:
            break


def alt_nacre(h):
    """Plates of mother of pearl that grew in the lining, level with it."""
    rng = rng_of(21)
    spots = [(rng.uniform(-135, 135), rng.uniform(-135, 135), rng.uniform(15, 40)) for _ in range(120)]
    keep = []
    for s in spots:
        if len(keep) < 17 and all(math.hypot(s[0] - q[0], s[1] - q[1]) > 0.86 * (s[2] + q[2]) for q in keep) and math.sin(s[0] * 0.022 + 0.6) * math.cos(s[1] * 0.019) > -0.25:
            keep.append(s)

    def fn(U, V, P):
        d, own, inner, f, out = pad_floor(U, V, P, 22, 5, 30, 3.4, 18)
        for i, (x, y, r) in enumerate(keep):
            a = np.arctan2(V - y, U - x)
            q = np.hypot(U - x, V - y) * (1 + 0.30 * pn(np.stack([np.cos(a), np.sin(a), 0 * a + i], -1), 0.8, i)) + 2.0 * pn(P, 14, i + 3)
            t = q / r
            way = (U - x) * math.cos(i * 2.4) + (V - y) * math.sin(i * 2.4)
            rings = np.sin(way * 0.55 + 2.2 * pn(P, 26, i))
            step = hc.terraces(way / 11 + 1.2 * pn(P, 25, i), 0.10) / 6
            plate = 0.3 - 0.8 * step + 0.16 * rings + 0.5 * pn(P, 40, i)
            e = r - q
            out["h"] = np.where(e > 0, mix(-3.0, plate, sm(0, 2.6, e)), np.where(e > -9, np.maximum(out["h"], GROOVE + 4.6 * np.sin(np.clip(-e / 9, 0, 1) * math.pi) ** 0.7), out["h"]))
            out["mat"] = np.where(e > 0.8, h.slot("Shell"), out["mat"])
            out["shade"] = np.where(e > 0.8, 0.52 + 0.04 * rings + 0.14 * hc.nhash(np.array([i]), np.array([1]), np.array([2]), 3)[0], out["shade"])
            out["part"] = np.where(e > 0.8, (0.07 + 0.11 * i) % 0.9, out["part"])
        return out
    ground(h, 22, fn)


def alt_coil(h):
    """A coil of ivory flush in the ground, as if a shell had opened out."""
    def fn(U, V, P):
        d, own, inner, f, out = pad_floor(U, V, P, 27, 6, 24, 3.4, 16)
        x, y = U + 8, V - 12
        rho, a = np.hypot(x, y) + 1e-6, np.arctan2(y, x)
        R, turns = 118.0, 3.4
        s = (rho / R) ** 0.72 * turns - a / TAU
        k = np.floor(s)
        t = s - k
        way = np.clip((k + a / TAU) / turns, 0, 2)
        band = round_(np.minimum(t - 0.10, 0.80 - t) * 40 * (0.45 + 0.6 * rho / R), 9)
        on = (t > 0.10) & (t < 0.80) & (way < 0.93) & (way > 0.03) & (rho < R * 1.1)
        cut = np.abs(np.sin(np.clip(k + a / TAU, 0, 9) ** 1.35 * 16))
        bone = -0.6 + 1.9 * band - 1.1 * sm(0.22, 0.0, cut) + 0.6 * bone_skin(s * 60, t * 3, 5, 9)
        near = sm(R * 1.12, R * 1.0, rho)
        out["h"] = np.where(on, bone, mix(out["h"], np.minimum(out["h"], -2.0 + 0.5 * pn(P, 14, 3)), near))
        out["mat"] = np.where(on, h.slot("Bone"), out["mat"])
        out["shade"] = np.where(on, (0.50 + 0.22 * band) * (0.7 + 0.3 * sm(0, 0.25, cut)), out["shade"])
        out["part"] = np.where(on, 0.05 + 0.9 * hc.nhash(np.floor(np.clip(k + a / TAU, 0, 9) ** 1.35 * 16 / math.pi), 0 * k, 0 * k, 4), out["part"])
        return out
    height = ground(h, 27, fn)
    pearl(h, (-8, 12, -1.2), 4.4, seed=2)


def path_base(U, V, P, seed, half=140.0):
    """Trough in the middle, a roll at each side, small pads beyond. Everything comes round again after 400 along X."""
    still = sm(0, 24, 200 - np.abs(U))
    v = np.abs(V)
    edge = sm(200, 190, v)
    roll = np.sqrt(np.clip(1 - ((v - half - 4) / 11) ** 2, 0, 1))
    beat = np.abs(np.sin(math.pi * U / 33.333 + math.pi / 2))
    H = GROOVE - 1.6 * sm(half + 4, half - 6, v) + 0.7 * pn(P, 30, seed) * still
    H = H + roll * (3.4 + 1.2 * beat) * 1.0
    e = np.minimum(v - half - 16, 199 - v)
    k = np.floor(U / 33.333)
    ex = np.minimum((U / 33.333) % 1, 1 - (U / 33.333) % 1) * 33.33
    pad = round_(np.minimum(e, ex), 13) * (e > 0)
    H = H + 3.4 * pad + skin(P, seed) * 0.7 * still * edge
    shade = TONE * (0.55 + 0.45 * np.maximum(roll, pad))
    return H, shade, still, v


def path_slats(h):
    """Twelve slats of ivory to a tile, each worn in the middle by the feet of whoever came before."""
    def fn(U, V, P):
        H, shade, still, v = path_base(U, V, P, 3)
        k = np.floor((U + 200) / 33.333)
        own = [hc.nhash(k, 0 * k, 0 * k, s) for s in (1, 2, 3, 4)]
        lean = (own[1] - 0.5) * 9 * still
        u = (U + 200) - (k + 0.5) * 33.333 - lean * V / 140 - 2.0 * np.sin(V / 60 + own[2] * 6) * still
        long = 129 + 8 * own[0]
        q = v / long
        half = 14.2 * np.clip(1 - np.clip(q, 0, 1) ** 9, 0, 1) ** 0.5 * (0.86 + 0.14 * np.cos(q * 2.6) ** 2 + 0.05 * pn(P, 40, 5))
        e = half - np.abs(u)
        on = (e > 0) & (q < 1)
        t = u / np.maximum(half, 1)
        top = -0.5 + 0.8 * (own[3] - 0.5) * still - 1.0 * np.exp(-(V / 60) ** 2) + 1.8 * round_(e, 6) - 1.0 + 0.8 * bone_skin(V, t * 1.5 + k, 3, 14)
        nick = np.clip(fbm(P, 16, 9, 3) - 0.22, 0, 1) * 9 * still
        on = on & (e > nick)
        return dict(h=np.where(on, top, H), mat=np.where(on, h.slot("Bone"), h.slot("Coral")), shade=np.where(on, (0.60 + 0.18 * own[0] * still) * (0.75 + 0.25 * sm(0, 4, e)), shade), part=np.where(on & (still > 0.98), 0.05 + 0.9 * own[1], 0.0))
    ground(h, 3, fn, 1.45, 1.9)


def path_spine(h):
    """A back, lying flat: eight broad bones to a tile, wing beside wing."""
    def fn(U, V, P):
        H, shade, still, v = path_base(U, V, P, 13)
        k = np.floor((U + 200) / 50)
        own = [hc.nhash(k, 0 * k, 0 * k, s) for s in (5, 6, 7)]
        u = (U + 200) - (k + 0.5) * 50 - (own[0] - 0.5) * 0.05 * V * still
        body = 30 - np.hypot(u / 0.80, V)
        reach = 118 + 12 * own[1]
        w = np.clip((v - 18) / (reach - 18), 0, 1)
        half = 14.5 - 5.5 * np.sin(w * math.pi) ** 0.8 + 6.0 * sm(0.72, 0.96, w)
        half = half * np.clip(1 - np.clip((v - reach + 10) / 11, 0, 1) ** 2, 0, 1) ** 0.5
        wing = half - np.abs(u - 6 * w * w + 3)
        wing = np.where(v < 14, -9, wing)
        e = -hc.smin(-body, -wing, 7.0)
        nick = np.clip(fbm(P, 15, 19, 3) - 0.22, 0, 1) * 9 * still
        e = e - nick
        on = e > 0
        dish = -1.5 * sm(20, 8, np.hypot(u / 0.8, V)) + 0.8 * np.exp(-((np.hypot(u / 0.8, V) - 22) / 4) ** 2)
        ridge = 0.9 * np.exp(-((u - 6 * w * w + 3) / 3.2) ** 2) * sm(24, 40, v)
        top = -1.5 + 2.1 * round_(e, 8) + dish + ridge + 0.8 * bone_skin(V + k * 60, u * 0.1, 7, 12)
        return dict(h=np.where(on, top, H), mat=np.where(on, h.slot("Bone"), h.slot("Coral")), shade=np.where(on, (0.58 + 0.16 * own[2]) * (0.72 + 0.28 * sm(0, 5, e)), shade), part=np.where(on, 0.05 + 0.9 * own[1], 0.0))
    ground(h, 13, fn, 1.45, 1.9)


def path_planks(h):
    """Decks of ships that came this way, plank by plank, pressed in by the lining."""
    wood = h.slot("Wood")

    def fn(U, V, P):
        H, shade, still, v = path_base(U, V, P, 23)
        n, w = 6, 44.0
        k = np.floor((V + n * w / 2) / w)
        on = (k >= 0) & (k < n)
        joint = np.array([-60, 70, -120, 20, 120, -30.0])[np.clip(k, 0, n - 1).astype(int)]
        second = np.where(np.abs(joint) < 50, 9999, joint * -0.45)
        right = (U > joint).astype(float) + (U > second)
        own = [hc.nhash(k, 0 * k, 0 * k, s) for s in (5, 6, 7)]
        bit = [hc.nhash(k, right, 0 * k, s) for s in (8, 9)]
        c = (k + 0.5) * w - n * w / 2
        y = V - c - 2.0 * pn(P, 90, 4) * still
        e = np.minimum(np.minimum(w / 2 - 2.2 - np.abs(y), np.abs(U - joint) - 1.6), np.abs(U - second) - 1.6)
        nick = np.clip(fbm(P * np.array([0.5, 1]), 14, 29, 3) - 0.20, 0, 1) * 10 * still
        e = e - nick
        hole = np.hypot((U - 46) / 26, (V - 66) / 13) + 0.35 * pn(P, 16, 3)
        e = np.where((hole < 1.25) & on, np.minimum(e, (hole - 1) * 16), e)
        on = on & (e > 0)
        grain = 0.42 * fbm(P * np.array([0.07, 1]) + k[..., None] * 31, 5, 6, 4) + 0.3 * np.sin(y * 1.1 + 5 * pn(P * np.array([0.25, 1]), 24, 8))
        warp = 0.7 * (bit[0] - 0.5) * still + 0.5 * (y / w * 2) ** 2
        near = np.minimum(np.abs(np.abs(U - joint) - 9), np.abs(np.abs(U - second) - 9))
        nail = np.hypot(near, np.abs(np.abs(y) - 11))
        head = 1.0 * np.sqrt(np.clip(1 - (nail / 2.1) ** 2, 0, 1))
        top = -1.4 + 1.5 * round_(e, 3.0) + warp + grain * sm(0, 3, e) - 0.7 * sm(3.6, 2.2, nail) * (head <= 0) + head
        return dict(h=np.where(on, top, H), mat=np.where(on, np.where(head > 0.1, h.slot("Steel"), wood), h.slot("Coral")), shade=np.where(on, (0.72 + 0.28 * bit[1] * still) * (0.7 + 0.3 * sm(0, 3, e)), shade),
                    part=np.where(on & (still > 0.98), 0.05 + 0.9 * own[0], 0.0))
    ground(h, 23, fn, 1.45, 1.9)
    for i, (x, y, l) in enumerate(((40, 60, 1), (56, 74, -1))):
        cushion(h, (x, y, -5.2), (40, 24, 11), i + 3, 0, res=0.8)


PIECES = {
    "SM_Maw_Wall_HD": wall_folds, "SM_Maw_Wall_HD2": wall_drape, "SM_Maw_Wall_HD3": wall_level,
    "SM_Maw_WallAlt_HD": alt_window, "SM_Maw_WallAlt_HD2": alt_lantern, "SM_Maw_WallAlt_HD3": alt_rounds,
    "SM_Maw_WallLow_HD": low_pegs, "SM_Maw_WallLow_HD2": low_rolls, "SM_Maw_WallLow_HD3": low_rib,
    "SM_Maw_Pillar_HD": pillar_cords, "SM_Maw_Pillar_HD2": pillar_spine, "SM_Maw_Pillar_HD3": pillar_trunk,
    "SM_Maw_Floor_HD": floor_pads, "SM_Maw_Floor_HD2": floor_swells, "SM_Maw_Floor_HD3": floor_rosette,
    "SM_Maw_FloorAlt_HD": alt_pearls, "SM_Maw_FloorAlt_HD2": alt_nacre, "SM_Maw_FloorAlt_HD3": alt_coil,
    "SM_Maw_FloorPath_HD": path_slats, "SM_Maw_FloorPath_HD2": path_spine, "SM_Maw_FloorPath_HD3": path_planks,
}
