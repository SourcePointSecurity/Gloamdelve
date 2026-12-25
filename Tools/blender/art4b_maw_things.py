"""The Sleeper: things that stand in rooms, the landmark and the new pieces. Shapes: art4b_maw_tools.py. Runner: art4b_maw_hd.py."""
import math

import numpy as np

import kit_hd_core as hc
import kit_hd_parts as parts
from art4b_maw_tools import (TAU, RX, RY, RZ, SC, T, aim, baleen, bank, blush, bone_skin, cushion, fbm, foot, lerp, limb, line, mix, patch, pearl, pebble, pn, pod, polar, rev, rib, ring_path,
                             rng_of, round_, skin, sm, tongue)
from art4b_maw_walls import vertebra
from kit_hd_parts import clip_box


def box_of(h, less=0.2):
    x, y, z = h.row["size"]
    return clip_box((-x / 2 + less, -y / 2 + less, 0), (x / 2 - less, y / 2 - less, z - less))


def apply(M, P):
    M = np.array(M)
    return np.asarray(P, float) @ M[:3, :3].T + M[:3, 3]


def board(h, a, b, wide, thick, seed, up=(0, 0, 1), mat="Wood", rough=0.8, res=2.2, shade=0.95, bites=1.0):
    """A plank from a to b, with worn ends. up: the way its broad side looks."""
    a, b, up = np.array(a, float), np.array(b, float), np.array(up, float)
    L = np.linalg.norm(b - a)
    x = (b - a) / L
    z = up - x * (up @ x)
    z /= np.linalg.norm(z)
    y = np.cross(z, x)
    M = np.eye(4)
    M[:3, 0], M[:3, 1], M[:3, 2], M[:3, 3] = x, y, z, (a + b) / 2

    def grain(P, N):
        Q = np.stack([P[:, 0] * 0.06 + seed * 13, P[:, 1], P[:, 2]], -1)
        return 0.38 * fbm(Q, 4.2, seed, 3) - 0.8 * sm(0.03, 0.0, np.abs(pn(Q, 7, seed + 2)))
    h.stone((-L / 2, -wide / 2, -thick / 2), (L / 2, wide / 2, thick / 2), res, min(1.0, thick * 0.3), rough * 0.35, bites, bites, 0.0, skip=(), mat=mat, seed=seed + 0.5, crack=0, M=M, carve=grain, shade=shade)


def coin(h, x, y, z, seed, r=3.2):
    h.k.lathe([(r * 0.95, 0), (r, 0.3), (r, 0.9), (r * 0.92, 1.1), (r * 0.84, 0.8), (r * 0.4, 0.8), (r * 0.3, 1.0), (0, 1.05)], 26, M=T(x, y, z) @ RX(9 * math.sin(seed * 3)) @ RY(9 * math.cos(seed * 5)), mat="Brass", ang=35)


def long_bone(h, a, b, r, seed):
    a, b = np.array(a, float), np.array(b, float)
    t = np.linspace(0, 1, 30)
    side = np.cross(b - a, (0, 0, 1.0))
    side /= max(1e-6, np.linalg.norm(side))
    pts = a + (b - a) * t[:, None] + side * (np.sin(t * math.pi) * r * 0.6)[:, None]
    limb(h, pts, [r * 1.5, r * 1.1, r * 0.8, r * 0.75, r * 0.8, r * 1.1, r * 1.5], "Bone", 20, 1.0, kind="bone", seed=seed)
    for p, s in ((a, -1), (b, 1)):
        for k in (-1, 1):
            pebble(h, p + side * k * r * 0.8 + (b - a) / np.linalg.norm(b - a) * s * r * 0.4, r * 2.1, seed + k * s, "Bone")


# ---------------------------------------------------------------- Lights

def light_foot(h, r=29.5, high=20, seed=2, folds=9):
    foot(h, r, r, high, seed, folds, seg=140, rows=40, rough=0.6, slope=1.5, pads=0.14)
    for i in range(6):
        pearl(h, polar(r * 0.72, 60 * i + 12, 5.5 + (i % 2)), 2.3 + 0.7 * (i % 3), seed=i)


def light_stalk(h):
    """A stalk that nods, with three drops of light in folded hoods."""
    light_foot(h)
    limb(h, line([(0, 0, 8), (-7, 0, 80), (-9, 0, 140), (-3, 0, 194), (9, 0, 212), (17, 0, 202)], 70), [7.4, 4.6, 3.9, 3.6, 3.0, 2.6], "Coral", 28, 1.6, 1, lambda a, s, t: 0.5 * np.sin(5 * a + s * 0.10) + 0.45 * np.sin(s * 0.55) ** 3, seed=2, up=(0, 1, 0))
    for (x, y, z), s, start in (((17, 0, 176), 1.0, None), ((2, 17, 142), 0.74, (-8.6, 0, 158)), ((0, -16, 112), 0.64, (-8.6, 0, 132))):
        if start:
            limb(h, line([start, ((start[0] + x) / 2, y * 0.6, z + 26 * s + 6), (x, y, z + 25 * s)], 24), [3.0, 2.2, 1.9], "Coral", 18, 1.2, seed=x + y, up=(1, 0, 0))
        pod(h, T(x, y, z + 27 * s) @ RX(180), 14.5 * s, 50 * s, 5, 0.34, abs(y) + 1, light=0.95, fine=0.8, neck=0.10, narrow=0.52)
    h.grow = blush(30)


def light_crown(h):
    """An upright stem of ivory, and a crown of five buds."""
    light_foot(h, seed=5, folds=11)
    limb(h, line([(0, 0, 6), (3, 1, 60), (-2, -1, 120), (0, 0, 166)], 60), [6.8, 4.8, 4.2, 5.0], "Bone", 30, 1.5, kind="bone", seed=4, fn=lambda a, s, t: 0.5 * np.cos(6 * a) + 1.3 * np.exp(-((s % 32 - 16) / 2.2) ** 2))
    t = np.linspace(0, 1, 90)
    limb(h, np.stack([7.2 * np.cos(t * 13), 7.2 * np.sin(t * 13), 8 + 152 * t], -1), [3.4, 2.6, 2.2, 2.4], "Coral", 16, 1.4, seed=3)
    cushion(h, (0, 0, 160), (19, 19, 15), 3, 10)
    for i in range(5):
        a = 72 * i + 10
        p = np.array(polar(15.5, a, 176 + 4 * (i % 2)))
        limb(h, line([(0, 0, 160), polar(12, a, 160), p], 20), [3.2, 2.5, 2.2], "Coral", 16, 1.2, seed=i, up=(0, 0, 1))
        pod(h, aim(polar(0.34, a, 1), tuple(p)), 8.8, 34 + 3 * (i % 2), 4, 0.34, i + 1, light=0.80, fine=0.7)
    pod(h, T(0, 0, 166), 10.0, 50, 5, 0.40, 9, light=0.85, fine=0.8)
    h.grow = blush(30)


def light_hook(h):
    """A rib bent into a hook. One sac hangs from it, large and slow."""
    light_foot(h, seed=8, folds=10)
    rib(h, line([(-14, 0, 4), (-21, 0, 60), (-23, 0, 130), (-16, 0, 186), (-2, 0, 211), (8, 0, 209), (11, 0, 200)], 80), [7.4, 5.6, 5.2, 5.0, 4.2, 3.2, 1.8], 3, 0.70, (0, 1, 0), 30, 1.5)
    limb(h, line([(9, 0, 205), (8, 0, 196), (8, 0, 184)], 14), [3.4, 2.4, 3.0], "Coral", 18, 1.0, seed=1, up=(0, 1, 0))
    pod(h, T(8, 0, 188) @ RX(180), 22, 78, 6, 0.20, 4, light=0.95, fine=1.0, neck=0.10, narrow=0.46)
    for i in range(5):                                        # cords that hang below, with a drop at the end of each
        a = 72 * i
        p = np.array(polar(13, a)) + (8, 0, 122)
        L = 26 + 9 * (i % 3)
        limb(h, line([p, p + np.array(polar(3, a, -L * 0.5)), p + np.array(polar(1, a, -L))], 22), [1.6, 1.0, 0.8], "Coral", 10, 1.2, seed=i, up=(1, 0, 0))
        pearl(h, p + np.array(polar(1, a, -L - 2)), 2.5, seed=i)
    tongue(h, [(-14, 8, 3), (-24, 7, 34), (-26, -5, 62), (-18, -8, 88), (-17, 4, 106)], [7, 5, 3.6, 2.6, 1.0], 3, 0.6)
    h.grow = blush(30)


# ---------------------------------------------------------------- Big things

def big_bow(h):
    """The bow of a boat that went the wrong way long ago. The lining has begun to take it in."""
    keep = box_of(h)
    rng = rng_of(4)
    nose = lambda z: np.interp(z, [0, 70, 150, 240], [94, 108, 117, 127])

    def width(x, z):
        f = z / 236
        return (44 + 48 * f) * (1 - np.clip((x + 120) / (nose(z) + 120), 0, 1) ** 2.6)
    for s in (-1, 1):
        for j in range(9):
            z0, z1 = 12 + 23.6 * j, 37.4 + 23.6 * j
            cut = -118 + (0.42 * rng.random() ** 1.6 + 0.045 * j * (1.5 if s < 0 else 0.8)) * 210

            def plank(u, v, s=s, z0=z0, z1=z1, cut=cut, j=j):
                if s < 0:
                    v = 1 - v
                z = z0 + (z1 - z0) * v
                rag = cut + 9 * np.abs(np.sin(v * 7 + j * 2)) + 6 * pn(np.stack([v * 5, 0 * v + j, 0 * v], -1), 1, j)
                x = rag + (nose(z) - rag) * u
                y = np.maximum(1.4, width(x, z)) + 2.0 * (1 - v if s > 0 else 1 - v) * 0.9
                z = z + 7 * u * u * z / 236
                G = np.stack([x * 0.05, z, 0 * x + j * 9 + s], -1)
                y = y + 0.5 * fbm(G, 3.4, j, 3) - 1.0 * sm(0.03, 0, np.abs(pn(G, 6, j + 3)))
                return np.stack([x, s * y, z], -1), dict(shade=(0.80 + 0.18 * hc.nhash(np.array([j]), np.array([s]), np.array([1]), 2)[0]) * (0.75 + 0.25 * sm(0, 0.12, np.minimum(v, 1 - v))))
            # Outside is du x dv; for s > 0 the planks look to +Y, which wants u backwards.
            patch(h, (lambda u, v, f=plank: f(1 - u, v)) if s > 0 else (lambda u, v, f=plank: f(1 - u, v)), 84, 10, 3.6, "Wood", keep=keep, wear=1.0)
            for x in np.arange(cut + 16, 96, 27.0):           # nails
                z = (z0 + z1) / 2
                y = max(1.4, float(width(np.array(x), np.array(z)))) + 2.6
                h.k.rivet((x, s * y, z + 7 * ((x - cut) / (nose(z) - cut)) ** 2 * z / 236), (0, s, 0.1), 1.5, mat="Steel", seg=8)
        for x in (-92, -46, 0, 44):                           # timbers inside
            top = 168 + 18 * math.sin(x)
            pts = [(x, s * (max(2.0, float(width(np.array(x), np.array(z)))) - 4.5), z) for z in (14, 40, 80, 120, 160, top)]
            limb(h, line([(x, 0, 10)] + pts, 50), 4.6, "Wood", 14, 2.0, 0.9, seed=x, kind="bone", shade=0.8, keep=keep)
    stem = line([(94, 0, 3), (108, 0, 70), (117, 0, 150), (126, 0, 237)], 60)
    limb(h, stem, 6.4, "Wood", 16, 1.8, 0.8, lambda a, s, t: 1.4 * np.cos(4 * a), kind="bone", seed=2, up=(0, 1, 0), keep=keep)
    board(h, (92, 0, 6), (-122, 0, 6), 12, 13, 3)
    for z, w in ((214, 1.0),):                                # rail
        for s in (-1, 1):
            pts = [(x, s * (float(width(np.array(x), np.array(z))) + 2), z + 9 * ((x + 60) / 180) ** 2) for x in np.linspace(-30 if s > 0 else 34, 116, 14)]
            limb(h, line(pts, 40), 4.4, "Wood", 14, 1.8, 0.8, kind="bone", seed=s + 4, keep=keep)
    M = T(40, -float(width(np.array(40.0), np.array(160.0))) - 2, 158) @ RZ(-14) @ RX(90)   # the hawse hole, with its brass
    h.k.lathe([(9, -3), (14, -2), (15, 1), (14, 3.4), (11, 4), (9.4, 3), (9, 0)], 44, M=M, closed=True, mat="Brass", ang=40)
    h.k.lathe([(9.4, 0.4), (0, 0.6)], 30, M=M, mat="Cinder", sh=0.3)
    for i in range(8):
        h.k.rivet(tuple(apply(M, [polar(12.2, 45 * i, 3.6)])[0]), tuple(np.array(M)[:3, 2]), 1.3, mat="Brass", seg=8)
    limb(h, line([(122, 0, 216), (108, -24, 172), (76, -66, 120), (66, -84, 50), (40, -92, 6)], 90), 2.4, "Linen", 14, 1.2, 1, lambda a, s, t: 0.5 * np.sin(3 * a + s * 1.4), kind=None, seed=1, keep=keep)
    foot(h, 129, 99, 34, 6, 15, seg=300, rows=80, inner=0.45, slope=0.7, keep=keep, pads=0.14)
    for s in (-1, 1):
        for k, (x, top) in enumerate(((-70, 96), (-26, 136), (22, 170), (66, 110))):
            top = top * (1 if s > 0 else 0.86)
            w = lambda z: float(width(np.array(x + 6.0), np.array(float(z)))) + 4
            tongue(h, [(x - 14, s * 88, 6), (x - 7, s * (w(top * 0.4) + 4), top * 0.4), (x + 3, s * w(top * 0.75), top * 0.75), (x + 9, s * (w(top) - 1), top)], [17, 13, 8.5, 2.0], k + s * 5, 0.5, (0, 1, 0), keep)
    for i, (x, y, r) in enumerate(((60, -84, 7), (76, -78, 4.4), (-64, 86, 8), (100, 44, 5.4), (-100, -60, 5), (112, -30, 4))):
        pearl(h, (x, y, 14 + r * 0.4), r, seed=i)
    h.grow = lambda P: 0.55 * (1 - sm(20, 110, P[:, 2] + 26 * pn(P, 40, 3))) + 0.3 * sm(0, 0.5, pn(P, 50, 6))


def big_anchor(h):
    """An anchor taller than two people. It fell back against the folds: arms, flukes and stock show from above."""
    keep = box_of(h)
    M = T(-34, -32, 26) @ RZ(45) @ RY(33) @ RX(7)
    put = lambda pts: apply(M, pts)

    def rust(a, s, t):
        P = np.stack([np.cos(a) * 9, np.sin(a) * 9, s], -1)
        return dict(add=1.5 * np.sign(np.cos(4 * a)) * np.abs(np.cos(4 * a)) ** 0.5 + 0.8 * fbm(P, 9, 4) - 1.6 * np.clip(fbm(P, 16, 6) - 0.15, 0, 1) * 2, shade=0.95)
    limb(h, put(line([(0, 0, 36), (0, 0, 120), (0, 0, 206)], 60)), [12.5, 10, 8.4], "Rust", 40, 1.8, 0.86, rust, None, 1, up=(0, 1, 0), keep=keep)
    for s in (-1, 1):
        limb(h, put(line([(0, 0, 40), (0, s * 38, 38), (0, s * 74, 58), (0, s * 95, 98)], 50)), [13, 11.5, 9.5, 5.0], "Rust", 40, 1.8, 0.86, rust, None, 2 + s, up=(1, 0, 0), keep=keep)

        def fluke(u, v, s=s):                                  # a broad leaf of iron
            t = v
            w = 31 * np.sin(np.clip(0.16 + 0.84 * t, 0, 1) * math.pi) ** 0.8 * (1 - 0.15 * t)
            x = (2 * u - 1) * w
            y = s * (68 + 33 * t - 8 * (2 * u - 1) ** 2 * (1 - t))
            z = 62 + 64 * t
            P = np.stack([x, y, z], -1)
            return apply(M, P + np.stack([0 * x, 0.7 * fbm(P, 11, 5), 0 * x], -1)), dict(thick=5.4 - 2.8 * np.abs(2 * u - 1) ** 2, shade=0.95)
        patch(h, fluke, 30, 34, 5, "Rust", keep=keep)
    h.k.lathe([(9, -4), (13, -3.4), (13.4, 0), (13, 3.4), (9, 4)], 30, M=M @ T(0, 0, 196), mat="Steel", ang=40)
    S = M @ T(0, 0, 186) @ RZ(52)                              # the stock, slewed half way round
    board(h, apply(S, [(-66, 0, 0)])[0], apply(S, [(66, 0, 0)])[0], 18, 18, 5, up=(0, 0, 1))
    for x in (-44, -20, 20, 44):
        h.k.box((6, 21.5, 21.5), M=S @ T(x, 0, 0), c=1.4, mat="Steel")
    ring = apply(M @ T(0, 0, 219) @ RX(90) @ RZ(20), ring_path(17, 17, 0, 60))
    limb(h, ring, 3.6, "Rust", 20, 1.4, 1, None, None, 3, ends=False, keep=keep)
    # The chain falls from the ring and runs away over the folds.
    top = apply(M, [(0, 0, 232)])[0]
    way = line([tuple(top), (top[0] + 8, top[1] - 10, 120), (top[0] + 4, top[1] - 30, 62), (54, -18, 40), (22, -58, 38), (66, -80, 26), (112, -62, 12)], 160)
    parts.chain(h, way, 4.6, "Rust")
    foot(h, 127, 98, 31, 11, 14, seg=300, rows=90, inner=0.10, slope=1.0, keep=keep, pads=0.16)
    tongue(h, ((-74, 40, 16), (-54, 14, 50), (-36, -10, 72), (-6, -34, 56), (14, -56, 18)), [15, 13, 10, 8, 3], 3, 0.5, (0, 0, 1), keep)      # one strip has it by the crown
    for i in range(9):
        a = 40 * i + 14
        pearl(h, (104 * math.cos(math.radians(a)), 78 * math.sin(math.radians(a)), 14 + 3 * (i % 3)), 3.6 + 1.8 * ((i * 0.37) % 1) * 2, seed=i)
    h.grow = blush(60, 0.55)


def big_wheel(h):
    """The paddle wheel of a steamer, sunk to its hub in the lining."""
    keep = box_of(h)
    c = np.array([0, 0, 113.0])
    M = T(*c) @ RZ(8) @ RX(6)
    R = 122.0
    for s in (-1, 1):
        for q, r in ((R - 8, 4.6), (R * 0.56, 3.6)):
            a = np.linspace(0, TAU, 150)
            limb(h, apply(M, np.stack([q * np.cos(a), np.full(150, s * 38.0), q * np.sin(a)], -1)), r, "Rust", 18, 2.0, 1.5, lambda a, s_, t: 0.5 * fbm(np.stack([np.cos(a) * 5, np.sin(a) * 5, s_], -1), 8, 3), None, 1, ends=False, keep=keep, up=(0, 1, 0))
        h.k.lathe([(13, -5), (22, -4), (23, 0), (22, 4), (17, 6), (12, 11), (0, 12)], 44, M=M @ T(0, s * 38, 0) @ RX(-90 * s), mat="Rust", ang=40)
        for i in range(8):
            h.k.rivet(tuple(apply(M, [(19 * math.cos(i * TAU / 8), s * 44.6, 19 * math.sin(i * TAU / 8))])[0]), tuple(apply(M, [(0, s, 0)])[0] - c), 1.8, mat="Steel", seg=8)
    limb(h, apply(M, np.array([(0, -62, 0), (0, 0, 0), (0, 60, 0)], float)), 9, "Steel", 30, 2, 1, None, None, 2, keep=keep, up=(0, 0, 1))
    for i in range(12):
        a = TAU * i / 12 + 0.12
        d, e = np.array([math.cos(a), 0, math.sin(a)]), np.array([-math.sin(a), 0, math.cos(a)])
        for s in (-1, 1):
            board(h, apply(M, [d * 18 + (0, s * 38, 0)])[0], apply(M, [d * (R - 9) + (0, s * 38, 0)])[0], 7.5, 5, i * 2 + s, up=e, res=2.6)
        if i in (3, 8):
            continue
        if math.sin(a) > -0.55:
            for k in (0, 1):
                if i == 5 and k:
                    continue
                q = R - 14 - 19 * k
                board(h, apply(M, [d * q + (0, -46, 0)])[0], apply(M, [d * q + (0, 46 - 22 * (i == 1), 0)])[0], 17, 4.4, i * 3 + k, up=e, res=2.2)
    foot(h, 129, 99, 84, 17, 13, seg=300, rows=90, inner=0.30, slope=1.0, keep=keep, pads=0.13)
    for k, pts in enumerate((((-80, 40, 40), (-76, 44, 90), (-70, 40, 126), (-58, 38, 150)), ((70, -50, 40), (74, -46, 90), (66, -42, 120), (50, -40, 142)), ((20, 60, 60), (24, 52, 90), (20, 46, 112), (8, 44, 128)))):
        tongue(h, pts, [19, 14, 9, 2.4], k + 13, 0.5, (0, 1, 0), keep)
    for i in range(8):
        a = 45 * i + 20
        pearl(h, (112 * math.cos(math.radians(a)), 84 * math.sin(math.radians(a)), 26 + 3 * (i % 3)), 3.4 + 1.3 * (i % 4), seed=i)
    h.grow = blush(90, 0.55)


# ---------------------------------------------------------------- Tall things

def tall_fronds(h):
    keep = box_of(h)
    foot(h, 54.5, 54.5, 30, 4, 11, seg=180, rows=50, keep=keep, slope=1.1)
    rng = rng_of(6)
    for i in range(11):
        a = 360 / 11 * i + rng.uniform(-6, 6)
        ring = i % 3
        tall = (276, 238, 200)[ring] - rng.uniform(0, 12)
        out, bow = 10 + 11 * ring, rng.uniform(12, 24)
        side = (-math.sin(math.radians(a)), math.cos(math.radians(a)), 0)
        path = [np.array(polar(out + bow * (q ** 2.2), a, 14 + (tall - 14) * q)) + np.array(side) * 9 * math.sin(q * 3 + i) * q for q in (0, 0.25, 0.5, 0.75, 1.0)]
        baleen(h, path, [9, 12, 10.5, 7.5, 1.2], side, i, 26, "Shell" if i % 4 == 2 else "Bone", 8.5, 1 if i % 2 else -1, 2.4)
        limb(h, ring_path(5, 11, 0, 40) @ np.array(RZ(a))[:3, :3].T + np.array(polar(out + 0.5, a, 27 - 6 * ring)), 3.2, "Coral", 16, 1.5, seed=i, ends=False)
    for i in range(6):
        p = polar(44, 60 * i + 20, 9)
        pod(h, aim(polar(0.5, 60 * i + 20, 1), p), 6.0, 17, 4, 0.5, i, light=0.62, fine=0.5)
    h.grow = blush(30)


def tall_fingers(h):
    """Young fronds that curl in at the top like ferns. They sway when the Sleeper breathes; the light is down between their feet."""
    keep = box_of(h)
    foot(h, 54.5, 54.5, 34, 7, 12, seg=180, rows=50, keep=keep, slope=1.1)
    rng = rng_of(9)
    for i in range(10):
        a = 137.5 * i
        q = 34 * math.sqrt((i + 0.2) / 10)
        tall = 244 - 128 * (q / 36) ** 1.3 - rng.uniform(0, 20)
        r = rng.uniform(4.6, 6.0) * (1.10 - 0.25 * q / 36)
        b = math.radians(a + rng.uniform(-40, 40))
        out = np.array([math.cos(b), math.sin(b), 0])
        root = np.array(polar(q, a, 10))
        top = np.array(polar(q * 0.9, a, tall)) - out * 6
        big = 15.0 + 7 * (1 - q / 36) + rng.uniform(-1, 1)     # the curl
        t = np.linspace(0, 1, 100)
        w = math.pi - t * TAU * 1.95
        size = big * (1 - 0.90 * t ** 0.80)
        curl = top + out * big + out * (size * np.cos(w))[:, None] + np.array([0, 0, 1.0]) * (size * np.sin(w))[:, None]
        stem = line([tuple(root), tuple(root * (1.05, 1.05, 1) + (0, 0, tall * 0.35) - out * 4), tuple(root * (1, 1, 1) + (0, 0, tall * 0.68) + out * 2), tuple(curl[0] - (0, 0, 9)), tuple(curl[0])], 60)
        path = np.concatenate([stem[:-1], curl])

        def fn(an, s, t, i=i):
            rings = np.abs(np.sin(s * 0.30 + 0.5 * np.sin(an * 2)))
            return dict(add=0.55 * round_(rings, 0.8) - 0.4 + 0.5 * np.cos(4 * an) * sm(0.05, 0.3, t), shade=0.66 + 0.34 * round_(rings, 0.8))
        limb(h, path, [r * 1.6, r * 1.05, r * 0.92, r * 0.84, r * 0.70, r * 0.52, r * 0.30], "Coral", 24, 1.3, 1.25, fn, seed=i + 1, up=(-math.sin(b), math.cos(b), 0), keep=keep)
    for i in range(5):
        p = polar(43, 72 * i + 30, 10)
        pod(h, aim(polar(0.45, 72 * i + 30, 1), p), 6.4, 20, 4, 0.5, i, light=0.72, fine=0.5)
    for i in range(9):
        pearl(h, polar(45 + 3 * (i % 2), 40 * i + 8, 9), 2.4 + (i % 3), seed=i)
    h.grow = blush(60)


def tall_cage(h):
    """Seven ribs that lean together over a small light."""
    keep = box_of(h)
    foot(h, 54.5, 54.5, 40, 12, 9, seg=180, rows=50, keep=keep, slope=1.0)
    for i in range(7):
        a = 360 / 7 * i + 12
        tall = 274 - 26 * (i % 3)
        pts = [polar(38, a, 6), polar(47, a, 70), polar(43, a + 6, 150), polar(24, a + 16, 222), polar(7, a + 34, tall)]
        rib(h, line(pts, 70), [8.4, 6.6, 5.6, 4.4, 1.2], i + 1, 0.62, polar(1, a + 90), 30, keep=keep)
        limb(h, line([polar(47, a - 13, 24), polar(52, a, 40), polar(47, a + 13, 24)], 24), [3, 5, 3], "Coral", 20, 1.3, 0.7, seed=i, up=(0, 0, 1), keep=keep)
    pod(h, T(0, 0, 38), 19.5, 74, 6, 0.36, 3, light=0.74)
    for i, z in enumerate((112, 176)):
        limb(h, ring_path(44 - 8 * i, 44 - 8 * i, z, 80, 3, 7, i), 2.6, "Coral", 16, 1.6, 1, lambda a, s, t: 0.5 * np.sin(s * 0.5), seed=i, ends=False, keep=keep)
    h.grow = blush(60)


# ---------------------------------------------------------------- Low things

def low_stones(h):
    keep = box_of(h)
    foot(h, 79, 79, 13, 3, 16, seg=240, rows=60, inner=0.3, keep=keep, pads=0.16)
    spots = ((-2, 0, 27, 52), (-42, 20, 19, 40), (37, 30, 20, 42), (31, -39, 18, 39), (-33, -38, 21, 44), (3, 54, 16, 29), (-64, -9, 14, 25), (64, -5, 14, 26), (2, -64, 14, 25), (12, 14, 53, 30), (-15, -12, 51, 25))
    rng = rng_of(3)
    for i, (x, y, z, s) in enumerate(spots):
        if i % 3 == 0:
            pearl(h, (x, y, z), s / 2, seed=i)
        else:
            pebble(h, (x, y, z), (s, s * rng.uniform(0.84, 1.1), s * 0.78), i, "Slate" if i % 3 == 1 else "Basalt")
    for i in range(18):
        a, q = 137.5 * i, 34 + 38 * ((i * 0.37) % 1.0)
        r = rng.uniform(2.4, 5.2)
        pearl(h, polar(q, a, 10 + r * 0.6), r, seed=i + 20)
    h.grow = blush(20, 0.5)


def low_cushions(h):
    """Soft bodies heaped on each other like sacks. One has folded open, and there is a pearl in it."""
    keep = box_of(h)
    rows = [(-36, -30, 12, 76, 58, 34, 2, 20), (38, -34, 12, 74, 54, 36, 3, -28), (42, 30, 11, 70, 60, 32, 0, 35), (-34, 34, 12, 78, 54, 36, 2, -20), (-62, 0, 8, 46, 52, 24, 0, 0), (62, -4, 8, 40, 48, 24, 2, 10), (2, -62, 8, 54, 36, 24, 0, 5), (4, 62, 8, 52, 36, 24, 3, -8),
            (-30, 4, 28, 52, 40, 26, 2, 70), (26, -14, 29, 46, 36, 24, 0, 40)]
    for i, (x, y, z, a, b, c, n, turn) in enumerate(rows):
        cushion(h, (x, y, z), (a, b, c), i + 1, n, turn=turn, keep=keep, deep=0.16)

    def bowl(a, v):                                            # a cup of three thick lips that lie over each other
        w = 0.5 * np.sin(a + 0.6)
        lip = np.abs(np.sin(1.5 * a + w))
        f = round_(lip, 0.45)
        fine = np.abs(np.sin(14 * a + 2.2 * np.sin(3 * a) + 3 * v))
        r = 38 * np.sin(np.clip(0.20 + 0.50 * np.minimum(v / 0.6, 1), 0, 1) * math.pi) ** 0.7 * np.where(v > 0.6, 1 - 0.86 * ((v - 0.6) / 0.4) ** 1.2, 1)
        z = np.where(v < 0.6, 18 + 40 * (v / 0.6) ** 0.8, 58 - 24 * ((v - 0.6) / 0.4) ** 0.8) - 11 * (1 - f) * np.exp(-((v - 0.6) / 0.20) ** 2)
        P = np.stack([np.cos(a) * r, np.sin(a) * r, z], -1)
        return dict(r=r * (0.88 + 0.12 * f) * (1 + 0.05 * (lip - 0.5)) + skin(P, 4, 0.9), z=z, shade=(0.60 + 0.40 * f) * np.where(v > 0.6, 0.75 + 0.25 * fine, 1.0))
    rev(h, bowl, 200, 80, mat="Coral", keep=keep)
    pearl(h, (0, 0, 47), 15.5, seed=2)
    for i in range(4):
        pearl(h, polar(23, 88 * i + 9, 50), 3.0 + (i % 3), seed=i + 3)
    h.grow = blush(30)


def low_backbone(h):
    keep = box_of(h)
    foot(h, 79, 79, 15, 8, 15, seg=240, rows=60, inner=0.3, keep=keep, pads=0.16)
    for i, (M, r, high) in enumerate(((T(-20, 14, 34) @ RZ(35) @ RY(16) @ RX(8), 32, 40), (T(36, -28, 30) @ RZ(-60) @ RX(74), 25, 32))):
        n0 = len(h.V)
        vertebra(h, None, r, high, i + 3, M, seg=140, wings=0.9)
        h.V[n0] = keep(h.V[n0])
    rng = rng_of(8)
    for i in range(12):
        a, q = 137.5 * i + 30, 44 + 26 * ((i * 0.37) % 1)
        s = rng.uniform(8, 20)
        pebble(h, polar(q, a, 9 + s * 0.2), (s, s * 0.9, s * 0.72), i, ("Slate", "Bone", "Basalt")[i % 3])
    for i in range(12):
        pearl(h, polar(30 + 40 * ((i * 0.61) % 1), 97 * i, 13), rng.uniform(2.2, 4.6), seed=i)
    h.grow = blush(20, 0.5)


# ---------------------------------------------------------------- Small things on the ground

def scraps(h, seed, n=7):
    rng = rng_of(seed)
    for i in range(n):
        a = 360 / n * i + rng.uniform(-10, 10)
        cushion(h, polar(rng.uniform(43, 48), a, 1.0), (rng.uniform(20, 27), rng.uniform(15, 20), rng.uniform(6, 9)), i + seed, 5, turn=a, res=0.9)
        pearl(h, polar(rng.uniform(22, 56), a + 25, 2), rng.uniform(1.6, 3.2), seed=i)


def clutter_boot(h):
    M = T(-20, 10, 0) @ RZ(35)
    put = lambda p: apply(M, p)

    def leather(a, s, t):
        return dict(add=0.7 * np.sin(s * 0.8 + 2 * np.sin(a)) * np.exp(-((t - 0.52) / 0.16) ** 2) + 0.35 * fbm(np.stack([np.cos(a) * 9, np.sin(a) * 9, s], -1), 6, 4), shade=0.95)
    limb(h, put(line([(-31, 0, 9), (-14, 0, 9), (0, 1, 9), (7, 8, 9), (8.5, 20, 8), (8.5, 31, 6.4)], 60)), [10.4, 8.6, 7.9, 8.6, 8.8, 6.4], "Leather", 40, 1.0, 0.92, leather, None, 1)
    h.k.lathe([(10.2, 0), (11.2, 1), (11.2, 4.6), (10.4, 5.2), (8.8, 4.6), (8.4, 0.6), (0, 1.4)], 44, M=M @ T(-32, 0, 9) @ RY(90) @ SC(1, 0.94, 1), mat="Leather", sh=0.7, ang=50)
    for y, l, t in ((25, 15, 3), (3.4, 11, 5)):
        h.k.box((t, l, 14), M=M @ T(18.0 if t < 4 else 17.4, y, 8.4), c=1.2, mat="Wood", sh=0.7)
    h.k.box((2, 25, 12), M=M @ T(17.0, 15, 8), c=0.8, mat="Wood", sh=0.6)
    for i in range(4):
        limb(h, put(apply(T(-24 + 6.4 * i, 0.2 * i, 9) @ RY(90), ring_path(9.5 - 0.35 * i, 9.2 - 0.35 * i, 0, 40))), 0.75, "Linen", 8, 1.4, 1, None, None, i, ends=False)
    h.k.torus(4.2, 0.9, M=M @ T(-26, -8.6, 13) @ RX(60), seg=22, sides=8, mat="Brass")
    limb(h, line([(14, -30, 1.8), (30, -34, 3.4), (49, -30, 1.8)], 30), [0.9, 1.1, 1.6], "Steel", 12, 1.0, 0.6, None, None, 1)

    def bowl(a, v):
        r = np.where(v < 0.5, 7.4 * np.sin(v * math.pi) ** 0.6, 7.0 * np.sin((1 - v) * math.pi) ** 0.6)
        return dict(r=r, z=2.2 + np.where(v < 0.5, -2.0 + 2.6 * (v * 2) ** 2, 0.7 - 2.2 * (1 - ((1 - v) * 2) ** 2)))
    rev(h, bowl, 40, 24, M=T(9, -29, 0) @ RZ(8) @ SC(1.15, 0.78, 1), mat="Steel")
    B = T(26, 26, 7.4) @ RZ(-40) @ RY(90)
    h.k.lathe([(0, 1.4), (5, 0.4), (6.4, 0), (7.2, 0.8), (7.4, 3), (7.2, 14), (6.2, 16.6), (3.4, 19.4), (2.8, 21), (2.7, 25), (3.7, 25.4), (3.7, 27), (2.4, 27.2), (0, 27)], 40, M=B, mat="Glass", sh=0.75, ang=40)
    h.k.lathe([(2.3, 0), (2.7, 1), (2.9, 5), (2.4, 5.8), (0, 5.8)], 20, M=B @ T(0, 0, 25.4), mat="Wood")
    h.k.box((8, 9, 0.5), M=T(26, 26, 7.4) @ RZ(-40) @ T(8, 0, 7.3), c=0.1, mat="Paper")
    rng = rng_of(3)
    for i in range(14):
        p = polar(rng.uniform(12, 50), 33 * i + 5)
        coin(h, p[0], p[1], 0.3 + 0.5 * (i % 2), i)
    for i, (x, y, a, l) in enumerate(((-42, -32, 30, 30), (-12, -46, -18, 25), (46, 2, 80, 26), (-48, 40, 100, 18))):
        d = np.array(polar(l / 2, a))
        long_bone(h, np.array([x, y, 3.0]) - d, np.array([x, y, 3.0]) + d, 1.8, i)
    scraps(h, 1)
    h.grow = blush(8, 0.4)


def clutter_tea(h):
    """Somebody had just sat down to tea."""
    S = T(-16, 14, 1) @ RX(4)
    h.k.lathe([(0, 0.6), (7, 0.4), (8, 0), (9, 1.2), (15, 2.6), (19, 5), (19.2, 5.8), (18.6, 5.8), (14, 3.8), (8, 2.6), (7.4, 2.2), (0, 2.2)], 80, M=S, mat="Shell", ang=40, lobe=lambda a, t: 1 + 0.02 * math.cos(12 * a) * t)
    C = T(-13, 12, 11.4) @ RZ(30) @ RY(56)
    h.k.lathe([(0, -9.6), (4.6, -10), (5, -8.6), (8.6, -6), (10.8, -1), (11.4, 5), (12.4, 7.4), (11.8, 7.6), (10.4, 5), (9.6, -1), (7.6, -5), (0, -7)], 72, M=C, mat="Shell", ang=40)
    h.k.torus(10.9, 0.5, M=C @ T(0, 0, 2), seg=70, sides=8, mat="Brass")
    limb(h, apply(C, line([(10.6, 0, 4), (17.5, 0, 5), (18.4, 0, -1), (14, 0, -5), (9.0, 0, -5)], 30)), [1.5, 1.2, 1.2, 1.4], "Shell", 14, 0.9, 1, None, None, 2, up=(0, 1, 0))
    G = T(24, 26, 1.4) @ RZ(-25)                              # spectacles
    for s in (-1, 1):
        h.k.torus(7.4, 0.8, M=G @ T(s * 9.2, 0, 1.6) @ RX(8), seg=48, sides=10, mat="Brass")
        h.k.lathe([(7.2, 0), (0, 0.7)], 36, M=G @ T(s * 9.2, 0, 1.6) @ RX(8), mat="Glass", sh=0.8)
        limb(h, apply(G, line([(s * 16.8, 0, 2), (s * 17.6, -12, 2.4), (s * 15.0, -25, 1.6), (s * 13.4, -29, 0.8)], 26)), 0.7, "Brass", 10, 1.0, 1, None, None, 1)
    limb(h, apply(G, line([(-2.2, 0, 2), (0, 1.4, 3.4), (2.2, 0, 2)], 12)), 0.75, "Brass", 10, 0.6, 1, None, None, 1)
    K = T(18, -24, 2.2) @ RZ(20)                              # a key as long as a hand
    limb(h, apply(K, np.array([(-18, 0, 0), (0, 0, 0), (18, 0, 0)], float)), 1.7, "Brass", 18, 0.9, 1, lambda a, s, t: 0.7 * np.exp(-((s % 9 - 4.5) / 0.7) ** 2) * (t < 0.6), None, 1)
    for x, y in ((-24, 0), (-19.4, 5.2), (-19.4, -5.2)):
        h.k.torus(4.6, 1.2, M=K @ T(x, y, 0), seg=30, sides=10, mat="Brass")
    h.k.box((3, 9, 2), M=K @ T(15.6, 5.6, 0), c=0.4, mat="Brass")
    h.k.box((3, 7, 2), M=K @ T(10.4, 4.6, 0), c=0.4, mat="Brass")
    W = T(-36, -22, 1.6) @ RX(6) @ RZ(30)                     # a watch that stopped
    h.k.lathe([(0, -1), (8.6, -0.8), (10, 0.6), (10, 2.6), (9.2, 3.8), (8.4, 3.4), (8.2, 2.6), (0, 2.7)], 60, M=W, mat="Brass", ang=40)
    h.k.lathe([(8.2, 2.9), (0, 3.0)], 40, M=W, mat="Shell")
    h.k.ticks(6.6, 12, (1.6, 0.4, 0.2), 3.05, M=W, mat="Cinder", sh=0.3)
    h.k.box((5.4, 0.6, 0.3), M=W @ T(1.6, 1.4, 3.2) @ RZ(40), c=0.05, mat="Cinder", sh=0.3)
    h.k.box((3.6, 0.8, 0.3), M=W @ T(-1.0, 0.8, 3.2) @ RZ(140), c=0.05, mat="Cinder", sh=0.3)
    h.k.torus(2.4, 0.6, M=W @ T(0, 12.6, 1), seg=20, sides=8, mat="Brass")
    chain = line([tuple(apply(W, [(0, 15, 1)])[0]), (-52, -6, 1.6), (-50, 12, 1.6), (-40, 30, 1.6), (-24, 38, 1.6)], 80)
    parts.chain(h, chain, 0.62, "Brass")
    for i, (x, y, a, l) in enumerate(((44, -4, 70, 24), (-4, -48, 10, 22), (4, 48, -20, 20))):
        d = np.array(polar(l / 2, a))
        long_bone(h, np.array([x, y, 2.6]) - d, np.array([x, y, 2.6]) + d, 1.5, i + 5)
    for i in range(6):
        p = polar(20 + 32 * ((i * 0.61) % 1), 71 * i + 40)
        coin(h, p[0], p[1], 0.4, i, 2.8)
    scraps(h, 11)
    h.grow = blush(8, 0.4)


def clutter_lantern(h):
    """A ship's lantern on its side. It went out a long time ago."""
    L = T(-12, 8, 13.2) @ RZ(28) @ RY(84)
    k = h.k
    k.lathe([(0, -21), (11.6, -21), (12.6, -20), (12.6, -17.6), (10.6, -16), (10.2, -14.6), (0, -14.6)], 56, M=L, mat="Brass", ang=35)
    k.lathe([(8.8, -14.6), (9.8, -8), (9.8, 4), (8.6, 10)], 40, M=L, mat="Glass", sh=0.7)
    k.lathe([(10.4, 9.6), (11.6, 10.4), (11.4, 12.4), (8, 15), (7, 18), (8.6, 19), (6, 23), (3, 24.6), (0, 25)], 56, M=L, mat="Brass", ang=35)
    k.lathe([(3.4, -14.6), (3.0, -4), (2.2, -3), (0, -2.8)], 18, M=L, mat="Linen")
    for i in range(6):
        a = 60 * i
        limb(h, apply(L, line([polar(10.8, a, -16), polar(12.0, a, -3), polar(10.8, a, 11)], 20)), 0.85, "Brass", 10, 1.0, 1, None, None, i)
    for z in (-7, 3):
        k.torus(11.8, 0.6, M=L @ T(0, 0, z), seg=56, sides=8, mat="Brass")
    limb(h, apply(L, line([(0, -11.4, 12), (0, -16, 24), (0, 0, 33), (0, 16, 24), (0, 11.4, 12)], 40)), 0.8, "Steel", 10, 1.0, 1, None, None, 3, up=(1, 0, 0))
    t = np.linspace(0, 1, 330)                                 # rope
    a = t * TAU * 3.4
    r = 21 - 11 * t
    P = np.stack([30 + r * np.cos(a), -20 + r * np.sin(a), 2.2 + 3.6 * t + 0.6 * np.sin(a * 2.3)], -1)
    P = np.concatenate([line([(-10, -52, 2.2), (16, -50, 2.2), (40, -46, 2.2), (50, -30, 2.2), tuple(P[0])], 60)[:-1], P])
    limb(h, P, 2.0, "Linen", 16, 0.75, 1, lambda a, s, t: 0.42 * np.abs(np.sin(1.5 * a + s * 0.9)) - 0.2, None, 2)
    F = T(28, 34, 1.8) @ RZ(-15)                              # a fork
    limb(h, apply(F, line([(-20, 0, 0), (-4, 0, 1.4), (8, 0, 0.4)], 24)), [1.5, 0.9, 1.4], "Steel", 12, 1.0, 0.6, None, None, 1)
    k.box((5, 7.6, 1.2), M=F @ T(10, 0, 0.2), c=0.4, mat="Steel")
    for i in range(4):
        limb(h, apply(F, line([(12, -3 + 2 * i, 0.2), (17, -3 + 2 * i, 1.0), (23, -3 + 2 * i, 0.4)], 12)), [0.7, 0.6, 0.2], "Steel", 8, 0.9, 1, None, None, i)
    for i, (x, y, a, l) in enumerate(((-46, 0, 85, 26), (-36, -34, 20, 24), (2, 50, 5, 20))):
        d = np.array(polar(l / 2, a))
        long_bone(h, np.array([x, y, 2.8]) - d, np.array([x, y, 2.8]) + d, 1.7, i + 9)
    for i in range(7):
        p = polar(24 + 28 * ((i * 0.61) % 1), 53 * i + 10)
        coin(h, p[0], p[1], 0.4, i)
    scraps(h, 21)
    h.grow = blush(8, 0.4)


# ---------------------------------------------------------------- What breaks

def sac_foot(h, seed, high=13):
    foot(h, 39.5, 39.5, high, seed, 11, seg=160, rows=40, rough=0.8, pads=0.15)


def sac_leaves(h):
    sac_foot(h, 2)
    pod(h, T(0, 0, 5), 33.0, 84, 6, 0.10, 2, light=0.66, fine=1.6, neck=0.13)
    for i in range(6):
        pearl(h, polar(34, 60 * i + 28, 7), 2.4 + (i % 2), seed=i)
    h.grow = blush(24)


def sac_net(h):
    """A bag of thin skin in a net of cords. Something small lies curled up in it."""
    sac_foot(h, 6)
    out = lambda v: 34.0 * np.sin(math.pi * np.clip(0.14 + 0.80 * v, 0, 1)) ** 0.70

    def bag(a, v):
        z = 7 + 78 * v
        P = np.stack([np.cos(a) * 34, np.sin(a) * 34, z], -1)
        q = out(v) + 1.2 * pn(P, 24, 3) - 0.6 * sm(0.05, 0, np.abs(pn(P, 15, 5)))
        fine = np.abs(pn(P, 12, 4)) + 0.4 * np.abs(pn(P, 6, 7))
        u, w = np.abs((a + math.pi) % TAU - math.pi) * 30, z - 44
        curl = np.abs(np.hypot(u, w) - 12) - 6.5 * sm(2.9, 0.4, np.abs(np.arctan2(w, u) - 0.4))   # a comma-shaped shadow
        q_ = np.minimum(curl, np.hypot(u - 9, w - 9) - 8)
        return dict(r=q * (1 - sm(0.97, 1.0, v) * 0.7), z=z, shade=0.66 * (0.45 + 0.55 * sm(0.02, 0.2, fine)) * (1 - 0.70 * sm(3, -2, q_)) * (0.8 + 0.2 * v))
    rev(h, bag, 130, 80, mat="Amber", part=0.4, wear=0)
    n = 7
    for i in range(n):
        for s in (-1, 1):
            v = np.linspace(0.0, 0.97, 70)
            a = TAU * i / n + s * 1.5 * v
            r = out(v) + 1.7
            limb(h, np.stack([r * np.cos(a), r * np.sin(a), 7 + 78 * v], -1), [3.4, 2.0, 1.7, 1.9, 2.4], "Coral", 14, 1.3, 1, None, "skin", i * 2 + s)
    cushion(h, (0, 0, 83), (19, 19, 13), 3, 9)
    for i in range(7):
        pearl(h, polar(33, 360 / 7 * i + 12, 8), 2.4 + (i % 3) * 0.6, seed=i)
    h.grow = blush(24)


def sac_three(h):
    sac_foot(h, 9, 16)
    for i, (a, r, tall, tilt) in enumerate(((20, 21, 76, 0.16), (140, 19, 62, 0.24), (262, 16.5, 50, 0.32))):
        p = polar(15, a, 7)
        pod(h, aim(polar(tilt, a, 1), p), r, tall, 5, 0.14 + 0.08 * i, i + 3, light=0.66, fine=1.1, neck=0.12)
    for i in range(8):
        pearl(h, polar(33 - 14 * (i % 3 == 0), 45 * i, 9 + 3 * (i % 3 == 0)), 2.2 + (i % 3) * 0.8, seed=i)
    h.grow = blush(24)


# ---------------------------------------------------------------- The landmark

def cradle(h):
    """The Cradle. Ribs as high as a house lean over one great sac; the lining has risen round their feet like a tide."""
    keep = clip_box((-329, -329, 0), (329, 329, 819))
    foot(h, 329, 329, 70, 5, 23, seg=240, rows=54, inner=0.12, rough=2.2, slope=0.9, keep=keep, pads=0.12)
    foot(h, 170, 170, 62, 9, 15, (0, 0, 56), seg=170, rows=40, inner=0.1, rough=1.8, slope=1.0, keep=keep)
    n = 11
    for i in range(n):
        a = 360 / n * i + 8
        tall = 806 - 62 * (i % 3) - 20 * (i % 2)
        twist = 26
        pts = [polar(236, a, 30), polar(292, a, 150), polar(300, a + 3, 300), polar(262, a + 8, 460), polar(186, a + 15, 610), polar(98, a + twist, 716), polar(40, a + twist + 14, tall)]
        rib(h, line(pts, 130), [36, 28, 25, 23, 20, 15, 4], i + 1, 0.58, polar(1, a + 90), 26, 9.0, keep=keep)
        limb(h, line([polar(268, a - 9, 52), polar(330, a - 5, 100), polar(338, a, 118), polar(330, a + 5, 100), polar(268, a + 9, 52)], 60), [10, 20, 23, 20, 10], "Coral", 24, 6.0, 0.7, lambda q, s, t: 1.6 * np.sin(s * 0.22), seed=i, up=(0, 0, 1), keep=keep)
        # Lining stretched from rib to rib, low and in swags.
        b = a + 360 / n
        if i % 11 != 0:
            def web(u, v, a=a, b=b, i=i):
                an = np.radians(a + (b - a) * u)
                top = 210 + 60 * math.sin(i * 1.7) - 120 * np.sin(u * math.pi) ** 0.8
                z = 40 + (top - 40) * v
                r = np.interp(z, [30, 150, 300], [240, 288, 298]) - 26 * np.sin(u * math.pi) * (0.4 + 0.6 * v) + 7 * np.sin(u * 19 + 2 * v + i) * np.sin(u * math.pi) + 4 * pn(np.stack([u * 5, v * 3, 0 * u + i], -1), 1, i)
                return np.stack([r * np.cos(an), r * np.sin(an), z], -1), dict(shade=0.72 + 0.28 * np.abs(np.sin(u * 9.5 + v + i / 2)), thick=7.0)
            patch(h, web, 30, 14, 7, "Coral", keep=keep)
    # What hangs in the middle.
    pod(h, T(0, 0, 640) @ RX(180), 146, 480, 7, 0.52, 5, light=0.80, thick=8, fine=1.8, neck=0.07)
    limb(h, ring_path(74, 74, 636, 160, 9, 6), 17, "Coral", 26, 6, 0.9, lambda q, s, t: 3.4 * np.sin(s * 0.16 + 2 * np.sin(q)), seed=3, ends=False, keep=keep)
    for i in range(n):
        a = 360 / n * i + 8
        limb(h, line([polar(70, a + 10, 640), polar(120, a + 14, 668), polar(150, a + 17, 640 + 10 * (i % 3))], 40), [9, 6.5, 9], "Coral", 14, 5, 1, None, seed=i, keep=keep)
    for i in range(7):                                        # cords from the tip of the sac to the ground
        a = 360 / 7 * i
        limb(h, line([polar(16, a, 186), polar(40, a + 20, 150), polar(88, a + 30, 124), polar(140, a + 34, 84)], 60), [7, 4.6, 5, 9], "Coral", 14, 4.5, 1, None, seed=i + 30, keep=keep)
        pod(h, aim(polar(0.4, a + 60, 1), polar(150, a + 60, 100)), 20, 62, 5, 0.5, i, light=0.80, fine=0.45)
    rng = rng_of(12)
    for i in range(44):
        a, q = 137.5 * i, 196 + 104 * math.sqrt((i * 0.618) % 1)
        r = rng.uniform(5, 15)
        t = q / 329
        pearl(h, polar(q, a, 70 * math.sin(sm(0, 1, min(1, (1 - t) / 0.88)) * math.pi / 2) ** 0.9 * 0.9 + r * 0.35), r, seed=i, seg=17)
    h.grow = blush(140, 0.55, 120)


# ---------------------------------------------------------------- New pieces

def rib_arch(h):
    """Two ribs that meet at one bone of a back. Their feet stand in folds."""
    keep = box_of(h)
    for s in (-1, 1):
        for x, r, dy in ((-13, 1.0, 0), (17, 0.72, 9)):
            pts = [(x * 1.2, s * (164 + dy), 2), (x, s * (176 + dy * 0.6), 100), (x, s * (164 + dy * 0.6), 214), (x * 0.8, s * (124 + dy * 0.5), 292 + dy * 0.4), (x * 0.6, s * (62), 326 + dy * 0.5), (x * 0.4, s * 8, 332)]
            rib(h, line(pts, 110), [24 * r, 19 * r, 17 * r, 16 * r, 14 * r, 11 * r], 3 + s + x, 0.66, (1, 0, 0), 44, 2.2, keep=keep)
        for z, w in ((96, 26), (214, 24)):
            y = s * (176 if z < 100 else 166)
            ring = ring_path(32, 17.5 if z < 100 else 18.5, 0, 70) + np.array([2, y, z])
            ring[:, 2] += s * (ring[:, 1] - y) * (0.0 if z < 100 else 0.75)
            limb(h, ring, 5.6, "Coral", 24, 1.8, 0.9, lambda a, q, t: 1.3 * np.sin(q * 0.30 + 2 * np.sin(a)), seed=z + s, up=(0, 0, 1), ends=False, keep=keep)
        # Lining risen between the two ribs, a crease of light in it.
        def sail(u, v, s=s):
            z = 6 + 226 * v
            y = np.interp(z, [0, 100, 214, 240], [166, 178, 167, 156])
            x = -11 + 26 * u
            y = y + 5 * np.sin(z * 0.07 + 5 * u) - 6 * np.sin(u * math.pi)
            return np.stack([x, s * y, z], -1) if s < 0 else np.stack([x[::-1], s * y, z], -1)
        patch(h, sail, 14, 110, 6, "Coral", keep=keep, shade=0.85)
        n0 = len(h.V)
        foot(h, 39.6, 50, 66, 4 + s, 11, (0, s * 160, 0), seg=200, rows=70, slope=1.25, keep=keep)
        for i, (x, y, z, r) in enumerate(((30, 134, 12, 5.4), (24, 126, 7, 3.4), (-29, 140, 12, 4.6))):
            pearl(h, (x, s * y, z), r, seed=i)
        pod(h, aim((0.12, -0.35 * s, 1), (25, s * 176, 40)), 9, 36, 5, 0.42, 3 + s, light=0.80, fine=0.7)
    n0 = len(h.V)
    vertebra(h, None, 25, 46, 5, T(0, 0, 326) @ RX(90) @ RZ(-90), seg=160, wings=0.7, spine=0.0)
    h.V[n0] = keep(h.V[n0])
    for s in (-1, 1):
        limb(h, ring_path(23, 21, 0, 60) @ np.array(RX(90))[:3, :3].T + np.array([0, s * 27, 328]), 6.4, "Coral", 24, 1.7, 1, lambda a, q, t: 1.0 * np.sin(q * 0.4), seed=s + 9, ends=False, up=(0, 1, 0), keep=keep)
    for i, y in enumerate((-60, -34, 30, 66)):                # threads with drops, high enough to walk under
        L = 26 + 8 * (i % 3)
        limb(h, line([(4, y, 318), (6, y + 2, 318 - L * 0.5), (4, y, 318 - L)], 20), [2.4, 1.4, 1.2], "Coral", 12, 1.4, seed=i, up=(1, 0, 0))
        pearl(h, (4, y, 315 - L), 3.4, seed=i)
    h.grow = blush(90)


def fold_curtain(h):
    """Lining drawn to both sides like cloth, held by two hooks of ivory."""
    keep = box_of(h)
    hook = 142.0
    for s in (-1, 1):
        def cloth(u, v, s=s):
            z = 1 + 303 * v
            tight = np.exp(-((z - hook) / np.where(z > hook, 62, 44)) ** 2)
            inner = np.where(z > hook, 160 - 48 * sm(hook, 246, z), 160 - 36 * sm(hook, 20, z))
            inner = np.where(z > 246, 112 - 112 * sm(246, 304, z) ** 1.3, inner)
            outer = 199.5 - 9 * tight
            y = outer + (inner - outer) * u
            folds = 7.0
            phase = folds * math.pi * u + 0.7 * pn(np.stack([u * 3, z / 90, 0 * u + s], -1), 1, 3) * (1 - tight) + 0.25 * np.sin(z * 0.03)
            calm = sm(0, 0.06, u)
            x = (12.5 - 5.5 * tight) * np.sin(phase) * calm * sm(0, 0.05, 1.0 - u + 0.02) + 2.0 * np.sin(2.3 * phase + z * 0.02) * (1 - tight) + 3 * tight * u
            fine = skin(np.stack([y * 2, z, 0 * z + 40 * s], -1), 3, 0.8) * 0.8
            P = np.stack([x + fine, s * y, z], -1)
            return P, dict(shade=0.62 + 0.38 * np.abs(np.sin(phase)) ** 0.7, thick=4.6)
        patch(h, cloth if s > 0 else (lambda u, v, f=cloth: f(1 - u, v)), 132, 112, 4.6, "Coral", keep=keep)
        limb(h, line([(0, s * 189, 0), (0, s * 189, 150), (0, s * 189, 304)], 80), [15, 10.5, 9.6, 10.5, 12], "Coral", 36, 2, 1, lambda a, q, t: 1.3 * np.sin(3 * a + q * 0.03), seed=s + 3, up=(1, 0, 0), keep=keep)
        # The hook goes round the gathered folds.
        rib(h, line([(-14, s * 196, hook + 16), (-17, s * 178, hook + 3), (-9, s * 156, hook - 4), (8, s * 153, hook - 3), (17, s * 168, hook + 4), (15, s * 186, hook + 15), (5, s * 194, hook + 26)], 70), [5.6, 5.4, 4.8, 4.6, 4.8, 4.4, 1.6], s + 5, 0.7, (0, 0, 1), 26, 1.3, keep=keep)
        pearl(h, (16, s * 158, hook - 14), 5.2, seed=s + 2)
        cushion(h, (0, s * 172, 5), (39, 54, 24), 4 + s, 9, keep=keep)
    # Swags under the lintel.
    for side in (1, -1):
        for k, (y0, y1, drop) in enumerate(((-150, -52, 24), (-66, 62, 32), (50, 152, 22))):
            def swag(u, v, y0=y0, y1=y1, drop=drop, k=k, side=side):
                y = y0 + (y1 - y0) * (u if side > 0 else 1 - u)
                sag = np.sin(u * math.pi)
                z = 310 - (8 + (drop + 8) * sag) * (1 - v)
                z = np.maximum(z, 262.5)
                x = side * (13 + 4.4 * np.abs(np.sin((1 - v) * 8.5)) ** 0.6 * sag - 5 * v)
                return np.stack([x, y, z], -1), dict(shade=0.62 + 0.38 * np.abs(np.sin((1 - v) * 8.5)) ** 0.6)
            patch(h, swag, 60, 26, 3.4, "Coral", keep=keep)
    from art4b_maw_walls import crown
    crown(h, 33, (), ((0, 4, 5.4), (-9, 10, 3.0)))
    for y in (-59, 56):
        cushion(h, (15, y, 300), (12, 15, 20), y, 6, keep=keep)
        cushion(h, (-15, y, 300), (12, 15, 20), y + 1, 6, keep=keep)
    h.grow = blush(90)


def pearl_nest(h):
    keep = box_of(h)

    def ring(a, v):                                            # a wreath of folds round a hollow
        t = 1 - v
        n = 15
        P = np.stack([np.cos(a), np.sin(a), 0 * a], -1)
        w = n / 2 * a + 1.4 * t + 0.9 * pn(P, 0.6, 3)
        f = round_(np.abs(np.sin(w)), 0.85)
        own = hc.nhash(np.floor(w / math.pi), 0 * a, 0 * a, 3)
        up = np.where(t > 0.62, np.cos(np.clip((t - 0.62) / 0.38, 0, 1) * math.pi / 2) ** 0.62, 0.36 + 0.64 * np.cos(np.clip((0.62 - t) / 0.40, 0, 1) * math.pi / 2) ** 0.8)
        z = up * (50 + 12 * own) * (0.80 + 0.20 * f)
        Q = np.stack([np.cos(a) * t * 108, np.sin(a) * t * 108, z], -1)
        glow = (t > 0.10) & (t < 0.56) & (f < 0.30)
        return dict(r=108 * t * (0.90 + 0.07 * f + 0.03 * own), z=np.maximum(0, z + skin(Q, 5, 1.1) * sm(0, 0.05, v)), shade=np.where(glow, 0.55, (0.60 + 0.40 * f) * 0.95), mat=np.where(glow, h.slot("Amber"), h.slot("Coral")))
    rev(h, ring, 420, 130, keep=keep)
    pearl(h, (0, 0, 46), 29, seed=1)
    for i, (q, a, r) in enumerate(((39, 20, 14), (41, 78, 11), (39, 132, 15), (42, 190, 10.5), (38, 246, 13.5), (42, 306, 12), (30, 105, 7), (32, 340, 7.4))):
        pearl(h, polar(q, a, 26 + r * 0.7), r, seed=i + 2)
    rng = rng_of(2)
    for i in range(26):
        a = 137.5 * i
        r = rng.uniform(2, 5)
        pearl(h, polar(rng.uniform(60, 96), a, 50 - 18 * rng.random()), r, seed=i + 12)
    for i in range(5):
        a = 72 * i + 30
        rib(h, line([polar(100, a, 6), polar(106, a, 40), polar(92, a + 5, 72), polar(70, a + 10, 88)], 50), [6.4, 5.4, 4.2, 1.0], i, 0.62, polar(1, a + 90), 24, 1.7, keep=keep)
    h.grow = blush(40)


def wheel_of(h, M, R, seed, spokes=10, lost=()):
    """A cart's wheel in the plane of M: rim of felloes, iron tyre, turned hub."""
    k = h.k
    n = 120
    a = np.linspace(0, TAU, n + 1)
    limb(h, apply(M, np.stack([(R - 5) * np.cos(a), (R - 5) * np.sin(a), 0 * a], -1)), 4.6, "Wood", 14, 2.4, 0.8, lambda q, s, t: 1.0 * np.cos(4 * q) - 0.9 * sm(1.0, 0.2, np.abs((s + 15) % (TAU * (R - 5) / 6) - 15)), "bone", seed, up=tuple(np.array(M)[:3, 2]), ends=False)
    k.lathe([(R - 1.6, -4), (R + 0.2, -3.6), (R + 0.2, 3.6), (R - 1.6, 4)], 90, M=M, closed=True, mat="Rust", ang=40)
    k.lathe([(0, -14), (6, -13.6), (7.6, -9), (10.4, -6), (10.4, 6), (7.6, 9), (6, 13.6), (0, 14)], 32, M=M, mat="Wood", ang=40)
    for z in (-9.6, 9.6):
        k.lathe([(6.6, -1.4), (8.4, -1.2), (8.4, 1.2), (6.6, 1.4)], 32, M=M @ T(0, 0, z), closed=True, mat="Rust")
    for i in range(spokes):
        if i in lost:
            continue
        b = TAU * i / spokes
        limb(h, apply(M, np.array([(9 * math.cos(b), 9 * math.sin(b), 0), (R * 0.5 * math.cos(b), R * 0.5 * math.sin(b), 0), ((R - 8) * math.cos(b), (R - 8) * math.sin(b), 0)])), [3.2, 2.4, 2.6], "Wood", 12, 2.0, 0.8, None, "bone", i, up=tuple(np.array(M)[:3, 2]))


def barrel(h, M, r, tall, seed):
    def fn(a, v):
        z = tall * v
        st = np.abs(np.sin(a * 8))
        P = np.stack([np.cos(a) * r, np.sin(a) * r, z * 0.06 + np.floor(a * 16 / TAU) * 5], -1)
        q = r * (0.84 + 0.16 * np.sin(v * math.pi)) - 1.1 * sm(0.14, 0.0, st) + 0.4 * fbm(P, 3.5, seed, 3)
        return dict(r=q, z=z, shade=(0.75 + 0.25 * sm(0, 0.2, st)))
    rev(h, fn, 128, 24, M=M, mat="Wood", part=0.1 + 0.13 * seed % 0.8)
    for v in (0.06, 0.24, 0.76, 0.94):
        q = r * (0.84 + 0.16 * math.sin(v * math.pi)) + 0.4
        h.k.lathe([(q - 1, -2.2), (q + 0.9, -2.0), (q + 0.9, 2.0), (q - 1, 2.2)], 56, M=M @ T(0, 0, v * tall), closed=True, mat="Rust")
    for z in (2.6, tall - 2.6):
        h.k.lathe([(r * 0.86, z - 0.8), (r * 0.86, z + 0.8), (0, z + 0.8)] if z > 5 else [(0, z - 0.8), (r * 0.86, z - 0.8), (r * 0.86, z + 0.8)], 40, M=M, mat="Wood", sh=0.8)


def cart(h):
    """A pedlar's cart that lies on its side: whoever drew it had no time to turn round."""
    keep = box_of(h)
    M = T(-6, 14, 58) @ RZ(6) @ RX(64)                        # the bed: x along, y across, z up from its floor
    L, W = 160, 84
    for i in range(6):
        y = -W / 2 + 7 + 14 * i
        a, b = apply(M, [(-L / 2 + 3 * math.sin(i * 2), y, 0)])[0], apply(M, [(L / 2 - 4 * math.cos(i * 3), y, 0)])[0]
        board(h, a, b, 13.2, 3.6, i, up=tuple(np.array(M)[:3, 2]))
    for x in (-60, 0, 60):
        board(h, apply(M, [(x, -W / 2, -5)])[0], apply(M, [(x, W / 2, -5)])[0], 8, 7, x + 90, up=tuple(np.array(M)[:3, 2]))
    for s in (-1, 1):                                          # sides
        for j in range(2):
            if s > 0 and j == 1:
                board(h, apply(M, [(-L / 2, s * W / 2, 13 + 14 * j)])[0], apply(M, [(8, s * W / 2, 13 + 14 * j)])[0], 12, 3, 20 + j, up=tuple(np.array(M)[:3, 1]))
                continue
            board(h, apply(M, [(-L / 2, s * W / 2, 13 + 14 * j)])[0], apply(M, [(L / 2, s * W / 2, 13 + 14 * j)])[0], 12, 3, 20 + j + 4 * s, up=tuple(np.array(M)[:3, 1]))
        for x in (-72, -24, 24, 72):
            board(h, apply(M, [(x, s * (W / 2 - 3), -4)])[0], apply(M, [(x, s * (W / 2 - 3), 38)])[0], 6, 4, x + s, up=tuple(np.array(M)[:3, 1]))
    board(h, apply(M, [(-L / 2 - 1, -W / 2, 13)])[0], apply(M, [(-L / 2 - 1, W / 2, 13)])[0], 24, 3.4, 31, up=tuple(np.array(M)[:3, 0]))
    ax = apply(M, [(-22, 0, -12)])[0]
    limb(h, apply(M, np.array([(-22, -60, -12), (-22, 0, -12), (-22, 58, -12)], float)), 4.4, "Rust", 18, 2, 1, None, None, 1, keep=keep)
    wheel_of(h, M @ T(-22, 56, -12) @ RX(90), 41, 3, lost=(3,))
    wheel_of(h, M @ T(-22, -56, -12) @ RX(82), 41, 5, lost=(7, 8))
    # Hoops with what is left of the cover.
    for x in (-70, -25, 20, 66):
        t = np.linspace(0, math.pi, 40)
        limb(h, apply(M, np.stack([np.full(40, float(x)), -W / 2 * np.cos(t), 36 + 34 * np.sin(t)], -1)), 1.9, "Wood", 10, 2.4, 1, None, "bone", x)

    def cover(u, v):
        x = -72 + 94 * u + 8 * np.abs(np.sin(v * 11)) * (u > 0.96)
        t = 0.10 + (math.pi * 0.86) * v
        sag = 5.0 * np.sin(((x + 70) / 45 % 1) * math.pi)
        r = 1 - sag / 60 + 0.02 * np.sin(v * 30 + u * 9)
        P = np.stack([x, -W / 2 * np.cos(t) * r * 1.03, 36 + 35 * np.sin(t) * r + 1.6], -1)
        return apply(M, P + 0.7 * pn(P, 14, 3)[..., None]), dict(shade=(0.82 + 0.18 * np.sin(v * 30 + u * 9)) * np.where(np.floor(v * 9) % 2 == 0, 0.92, 0.52), mat=np.full(np.shape(x), h.slot("Linen")))
    patch(h, lambda u, v: cover(1 - u, v), 70, 90, 1.6, keep=keep)
    for s in (-1, 1):                                         # shafts
        limb(h, apply(M, line([(76, s * 26, -6), (108, s * 22, -8), (128, s * 18, -4)], 30)), [4.2, 3.4, 2.2], "Wood", 14, 2, 1, None, "bone", s + 3, keep=keep)
    barrel(h, T(62, -48, 16) @ RZ(35) @ RY(90) @ T(0, 0, -20), 16, 42, 2)
    barrel(h, T(96, -8, 0) @ RX(4), 15, 38, 4)
    h.stone((-14, -62, 0), (16, -34, 26), 1.8, r=1, rough=0.3, bites=0.5, corners=0.4, split=0, crack=0, skip=(), mat="Wood", seed=3)
    for x in (-13.6, 15.6):
        h.k.box((1.6, 30, 4), (x, -48, 6), c=0.4, mat="Rust")
        h.k.box((1.6, 30, 4), (x, -48, 20), c=0.4, mat="Rust")
    for i in range(9):
        p = np.array(polar(9, 47 * i)) * (0.5 + 0.5 * ((i * 0.37) % 1)) + (36, -66, 5)
        pebble(h, p, 8.4, i, "Brass" if i % 4 == 0 else "Shell")
    foot(h, 129, 84, 25, 21, 17, seg=300, rows=80, inner=0.45, slope=0.7, keep=keep, pads=0.15)
    for k, pts in enumerate((((-100, 56, 10), (-84, 62, 60), (-70, 50, 104), (-56, 34, 126)), ((-40, -66, 12), (-46, -40, 40), (-44, -24, 66), (-34, -8, 88)), ((66, 66, 10), (62, 60, 60), (52, 50, 98), (40, 36, 120)), ((112, 30, 8), (100, 18, 40), (92, 14, 62), (80, 10, 78)))):
        tongue(h, pts, [17, 12, 8, 2.2], k + 23, 0.5, (0, 1, 0), keep)
    for i in range(8):
        a = 45 * i + 10
        pearl(h, (108 * math.cos(math.radians(a)), 70 * math.sin(math.radians(a)), 15), 3.2 + 1.2 * (i % 3), seed=i)
    h.grow = lambda P: 0.5 * (1 - sm(10, 70, P[:, 2] + 26 * pn(P, 40, 3))) + 0.25 * sm(0, 0.5, pn(P, 50, 6))


def tower(h):
    """The top of a watch tower. The street it stood in must be further down."""
    keep = box_of(h)
    M = T(-8, 6, 20) @ RY(8) @ RX(-6)
    R = 98.0
    half = math.pi * R
    st = hc.Stones(5)
    z = 0.0
    rows = [30, 26, 30, 28, 30, 26, 30, 28]
    for i, q in enumerate(rows):
        st.random_course(z, z + q, 34, 62, half=half, first=(20, 50))
        z += q
    top = z
    amber = h.slot("Amber")
    wins = [(0.0, True), (math.pi / 2, False), (math.pi, True), (-math.pi / 2, False)]

    def wall(a, v):
        aa = (a + math.pi) % TAU - math.pi
        U, Z = aa * R, top * v
        who, inside, own, mu, mv, _ = st.read(U, Z, 1.0, 1.6, 4, half)
        H, open_ = hc.stone_relief(U, Z, inside, own, 4, joint=3.6, proud=1.6, chip=1.3, crack=0.4, mu=mu, mv=mv)
        shade, mat = 0.95 - 0.35 * open_, np.where(open_ > 0.6, h.slot("Silt"), 0)
        for b, lit in wins:
            u = ((aa - b + math.pi) % TAU - math.pi) * R
            d = hc.d_arch(u, Z - 118, 21, 46)
            d = np.maximum(d, 118 - Z)
            frame = (d < 9) & (d > 0)
            H = np.where(frame, 4.5 - 0.8 * np.cos(d * 1.2), H)
            mat = np.where(frame, h.slot("Shell"), mat)
            deep = d < 0
            bars = np.minimum(np.abs(u), np.abs((Z - 118) % 21 - 10.5) + 0.0)
            bar = deep & (bars < 1.7)
            H = np.where(deep, -7.0, H)
            H = np.where(bar, -3.6, H)
            mat = np.where(deep, np.where(bar, h.slot("Wood"), amber if lit else h.slot("Glass")), mat)
            shade = np.where(deep & ~bar, 0.72 if lit else 0.40, np.where(frame, 0.95, shade))
        return dict(r=R + H, z=Z, shade=shade, mat=mat)
    rev(h, wall, 360, 128, M=M, keep=keep)
    k = h.k
    for b, lit in wins:
        p = apply(M, [polar(R + 5, math.degrees(b), 114)])[0]
        board(h, apply(M @ RZ(math.degrees(b)), [(R + 5, -29, 113)])[0], apply(M @ RZ(math.degrees(b)), [(R + 5, 29, 113)])[0], 15, 8, b + 4, mat="Shell", up=tuple(np.array(M)[:3, 2]))
    # Cornice, gallery and roof.
    def cornice(a, v):
        prof = np.interp(v, [0, 0.12, 0.3, 0.42, 0.6, 0.72, 0.9, 1.0], [R - 2, R + 6, R + 8, R + 15, R + 17, R + 22, R + 22, R + 12])
        zz = np.interp(v, [0, 0.12, 0.3, 0.42, 0.6, 0.72, 0.9, 1.0], [0, 3, 6, 8, 15, 18, 26, 28])
        tooth = np.abs(np.sin(a * 20)) > 0.45
        P = np.stack([np.cos(a) * R, np.sin(a) * R, zz], -1)
        q = prof - 7 * tooth * sm(0.30, 0.40, v) * sm(0.66, 0.60, v) + 0.8 * fbm(P, 14, 3) - 5 * np.clip(fbm(P, 22, 5) - 0.20, 0, 1) * 2
        return dict(r=q, z=top + zz, shade=np.where(tooth & (v > 0.36) & (v < 0.64), 0.7, 0.95))
    rev(h, cornice, 280, 30, M=M, mat="Shell", keep=keep)

    def roof(a, v):
        ribs = np.abs(((a / TAU * 12 + 0.5) % 1) - 0.5) * 2
        seam = np.exp(-((ribs) / 0.055) ** 2)
        r = (R + 18) * np.cos(np.clip(v, 0, 1) * math.pi / 2) ** 0.86
        zz = top + 26 + 96 * np.sin(v * math.pi / 2) ** 1.15
        P = np.stack([np.cos(a) * r, np.sin(a) * r, zz], -1)
        lap = np.abs((v * 7) % 1)
        dent = 7 * np.clip(pn(P, 46, 7) - 0.16, 0, 1)
        out = 2.8 * seam - 1.2 * sm(0.10, 0.0, lap) - dent + 0.35 * fbm(P, 9, 3)
        return dict(r=np.maximum(0, r + out * (v < 0.99)), z=zz, shade=0.62 - 0.16 * sm(0.1, 0, lap) - 0.10 * pn(P, 30, 9), cover=0.62 + 0.38 * sm(-0.25, 0.2, pn(P, 40, 4)))
    rev(h, roof, 216, 64, M=M, mat="Brass", keep=keep, wear=0.35)
    k.lathe([(12, 0), (13, 3), (9, 7), (7, 10), (11, 16), (12, 22), (9, 28), (4, 31), (3, 46), (1.6, 60), (0, 62)], 48, M=M @ T(0, 0, top + 116), mat="Brass", ang=40)
    # Lining climbs it.
    foot(h, 159, 159, 96, 31, 19, seg=290, rows=76, inner=0.32, rough=1.5, slope=1.0, keep=keep, pads=0.12)
    for i, (a, up, w) in enumerate(((28, 210, 24), (64, 176, 20), (118, 236, 26), (160, 170, 20), (205, 200, 24), (248, 256, 26), (300, 190, 22), (336, 150, 18))):
        pts = [polar(136, a - 6, 50), polar(118, a - 3, 60 + up * 0.35), polar(R + 8, a + 3, up * 0.8), polar(R + 5, a + 9, up + 18)]
        P = np.array(pts, float)
        P[2:] = apply(M, P[2:] - (0, 0, 20))
        tongue(h, P, [w * 1.3, w, w * 0.62, 3], i + 41, 0.45, polar(1, a), keep)
    for i in range(11):
        a = 360 / 11 * i
        r = 5 + 4 * ((i * 0.618) % 1)
        pearl(h, polar(136 + 10 * (i % 2), a, 40), r, seed=i)
    h.grow = lambda P: 0.45 * (1 - sm(60, 230, P[:, 2] + 50 * pn(P, 70, 3))) + 0.25 * sm(0, 0.5, pn(P, 60, 6))


def gate_frame(h):
    """An ivory arch that grew on gums. The comb hangs in it."""
    keep = box_of(h)
    for s in (-1, 1):
        pts = [(0, s * 156, 0), (0, s * 160, 90), (0, s * 156, 190), (0, s * 142, 262), (0, s * 96, 296), (0, s * 40, 302), (0, s * 2, 303)]
        rib(h, line(pts, 130), [31, 25, 23, 21, 17, 15, 14.5], s + 3, 0.80, (0, 1, 0), 60, 2.2, keep=keep)
        for x in (-19, 19):                                   # the two cheeks the comb slides between
            rib(h, line([(x, s * 122, 2), (x, s * 124, 120), (x, s * 124, 232), (x * 0.9, s * 116, 268)], 80), [8.6, 7.0, 6.6, 7.6], s + x, 0.75, (0, 1, 0), 26, 2, keep=keep)
        foot(h, 29.6, 48, 70, 6 + s, 11, (0, s * 151, 0), seg=200, rows=70, slope=1.2, keep=keep)
        rib(h, line([(-4, s * 188, 4), (-4, s * 193, 120), (-4, s * 191, 230), (-4, s * 176, 306)], 90), [12, 9, 8, 6], s + 13, 0.8, (1, 0, 0), 28, 2.2, keep=keep)

        def side(u, v, s=s):                                  # lining between post and wall
            z = 2 + 306 * v
            y = 150 + 49 * u
            x = 5 * np.sin(u * 7 + z * 0.02) * np.sin(u * math.pi) + skin(np.stack([y, z, 0 * z], -1), 4, 0.8)
            return np.stack([x, s * y, z], -1), dict(shade=0.62 + 0.38 * np.abs(np.sin(u * 7 + z * 0.02)))
        patch(h, side if s > 0 else (lambda u, v, f=side: f(1 - u, v)), 30, 130, 9, "Coral", keep=keep)
        for z in (112, 214):
            limb(h, ring_path(27, 27, 0, 60) + np.array([0, s * 158, z]), 6.2, "Coral", 26, 1.8, 0.9, lambda a, q, t: 1.2 * np.sin(q * 0.34 + 2 * np.sin(a)), seed=z + s, ends=False, up=(0, 0, 1), keep=keep)
        pod(h, aim((0.05, 0, 1), (18.5, s * 160, 142)), 8, 40, 5, 0.34, s + 5, light=0.80, fine=0.7)
    limb(h, np.stack([0 * np.linspace(-1, 1, 150), np.linspace(-199, 199, 150), 306 + 4 * np.sin(np.linspace(0, 14, 150))], -1), [11, 12, 13, 13, 12, 11], "Coral", 36, 2, 1.6, lambda a, s, t: 2.0 * round_(np.abs(np.sin(s * 0.10 + 0.6 * np.sin(a))), 0.7) - 1.2, seed=4, up=(0, 0, 1), keep=keep)
    for i in range(7):                                        # short pegs along the lintel, above the opening
        y = -78 + 26 * i
        limb(h, line([(21, y, 300), (24, y, 286), (22, y, 270 + 3 * (i % 2))], 20), [6.4, 5.6, 2.6], "Bone", 24, 1.4, 1, None, "bone", i, up=(0, 1, 0), keep=keep)
        limb(h, ring_path(7, 7, 0, 30) + np.array([22, y, 296]), 2.4, "Coral", 14, 1.4, seed=i, ends=False, keep=keep)
    h.grow = blush(90)


def gate_comb(h):
    """Plates of baleen, shoulder to shoulder. Light and small fish get through."""
    keep = clip_box((-12.8, -112.8, 0.3), (12.8, 112.8, 265.8))
    limb(h, line([(0, -110, 256), (0, -40, 254), (0, 40, 254), (0, 110, 256)], 110), [8.6, 9.4, 9.6, 9.4, 8.6], "Bone", 34, 2, 0.95, None, "bone", 2, up=(0, 0, 1), keep=keep)
    limb(h, line([(0, -112, 243), (0, 0, 240), (0, 112, 243)], 120), 6.2, "Coral", 28, 1.7, 1.6, lambda a, s, t: 1.5 * round_(np.abs(np.sin(s * 0.21)), 0.7) - 0.9, seed=3, up=(0, 0, 1), keep=keep)
    n = 17
    for i in range(n):
        y = -104 + 13 * i
        low = 8 + 13 * abs(math.sin(i * 2.4)) + 10 * (i % 4 == 2)
        x = 3.6 * (-1) ** i
        baleen(h, [(x, y, 246), (x * 1.6, y + 1, 190), (x * 1.8, y + 2 * math.sin(i), 120), (x * 1.4, y, 60), (x * 0.6, y - 1, low)], [7.4, 9.0, 8.8, 7.4, 2.0], (-0.22 if i % 2 else 0.22, 1, 0), i, 22, "Shell" if i % 5 == 1 else "Bone", 7.0, 1 if i % 2 else -1, 2.2)
    for z in (182, 104):                                      # two cords woven through
        y = np.linspace(-112, 112, 160)
        limb(h, np.stack([8.6 * np.cos((y + 104) / 13 * math.pi) * -1, y, z + 2 * np.sin(y * 0.05)], -1), 2.3, "Coral", 14, 1.5, 1, None, seed=z, keep=keep)
    for i in range(6):
        pearl(h, (8.4, -90 + 36 * i, 254), 3.6, seed=i)
    h.grow = blush(20, 0.5)


def light_pods(h):
    keep = box_of(h)
    foot(h, 74.5, 74.5, 24, 14, 13, seg=230, rows=60, inner=0.15, keep=keep, pads=0.16)
    for i, (q, a, z, r, tall, open_, tilt) in enumerate(((4, 0, 58, 21, 66, 0.55, 0.0), (36, 20, 36, 16, 50, 0.65, 0.36), (38, 100, 40, 15, 46, 0.12, 0.30), (35, 172, 34, 17, 50, 0.60, 0.42), (39, 246, 42, 14.5, 44, 0.10, 0.34), (37, 310, 30, 15.5, 46, 0.62, 0.44), (50, 62, 20, 9.5, 28, 0.05, 0.5))):
        p = np.array(polar(q, a, z))
        limb(h, line([polar(q * 0.45, a, 12), polar(q * 0.75, a + 6, z * 0.6), p], 40), [6.6, 4.8, 5.6], "Coral", 24, 1.5, 1, lambda b, s, t: 0.5 * np.sin(5 * b + s * 0.12), seed=i, up=(1, 0, 0), keep=keep)
        pod(h, aim(polar(tilt, a, 1), tuple(p - (0, 0, 2))), r, tall, 6 if r > 15 else 5, open_, i + 1, light=0.85 if open_ > 0.3 else 0.45, fine=1.1)
        limb(h, apply(aim(polar(tilt, a, 1), tuple(p)), ring_path(r * 0.36, r * 0.36, 1.5, 36)), r * 0.13, "Coral", 14, 1.4, seed=i, ends=False)
    for i in range(12):
        pearl(h, polar(54 + 8 * (i % 3), 30 * i + 6, 11), 2.6 + 1.1 * (i % 3), seed=i)
    h.grow = blush(30)


def bone_stairs(h):
    """Seven thin slabs of ivory, each bowed towards who comes up, narrower the higher; the dark lining shows between them."""
    keep = box_of(h)
    run = 300 / 7
    for i in range(7):
        x0, z = -147 + run * i, 20.0 * (i + 1)
        last = i == 6
        x1 = 158 if last else x0 + run + 22
        w = 100 if last else 99 - 1.6 * i + 2.2 * math.sin(i * 2.3)

        def bowed(P, w=w, x1=x1):
            Q = P.copy()
            Q[:, 0] -= 11.0 * (1 - np.clip(np.abs(P[:, 1]) / w, 0, 1) ** 2) * np.clip((x1 - P[:, 0]) / 30, 0, 1)
            return Q

        def worn(P, N, z=z, i=i, x0=x0):
            up = N[:, 2] > 0.4
            mid = np.exp(-((P[:, 1] - 6 * math.sin(i)) / 32) ** 2) * up
            Q = np.stack([P[:, 0], P[:, 1] * 0.10 + i * 31, P[:, 2]], -1)
            chip = np.maximum(0, pn(np.stack([P[:, 1], 0 * P[:, 1] + 9 * i, 0 * P[:, 1]], -1), 13, i) - 0.10) * sm(9, 0, P[:, 0] - x0)
            return -1.7 * mid + 0.40 * fbm(Q, 4.0, i, 3) - 0.8 * sm(0.28, 0.5, fbm(P, 9, i + 4)) - 3.6 * chip
        h.stone((x0, -w, z - 8.5), (x1, w, z), 2.05, r=3.2, rough=0.35, bites=1.4, corners=2.0, split=0.0, skip=(), mat="Bone", seed=i + 2, crack=0.5, carve=worn, bend=bowed, shade=1.0)
        V = h.V[-1]                                            # light nosing, dark where the next slab lies over it
        back = V[:, 0] - (x0 - 11.0 * (1 - np.clip(np.abs(V[:, 1]) / w, 0, 1) ** 2))
        h.shade[-1][:] = np.interp(back, [0, 5, 12, run - 20, run - 9, run], [1.15, 1.12, 0.86, 0.74, 0.36, 0.16]) * (0.96 + 0.05 * math.sin(i * 1.7)) if not last else np.interp(back, [0, 6, 14], [1.12, 1.08, 0.9])
        limb(h, line([(x0 + 13, -w + 5, z - 14.5), (x0 + 3, -w * 0.5, z - 14.5), (x0 + 1, 0, z - 14.5), (x0 + 3, w * 0.5, z - 14.5), (x0 + 13, w - 5, z - 14.5)], 90), 6.4, "Coral", 20, 2, 1, lambda a, s, t: 1.6 * round_(np.abs(np.sin(s * 0.16 + i)), 0.7) - 0.8, seed=i, up=(0, 0, 1), shade=0.30, keep=keep)
        for q in range(3):                                     # little props of ivory in the gap
            y = (-0.62 + 0.62 * q + 0.09 * math.sin(3 * i + q)) * w
            limb(h, line([(x0 - 5 + 5 * abs(q - 1), y, z - 21), (x0 - 7 + 5 * abs(q - 1), y, z - 15), (x0 - 5 + 5 * abs(q - 1), y, z - 7)], 10), [3.6, 2.3, 3.8], "Bone", 14, 1.4, kind="bone", seed=q + i, up=(1, 0, 0), shade=0.8, keep=keep)
    for s in (-1, 1):
        rib(h, line([(-158, s * 110, 4), (-90, s * 113, 42), (0, s * 114, 84), (90, s * 111, 122), (150, s * 104, 128)], 120), [8, 13, 14, 13, 8], s + 5, 0.72, (0, 0, 1), 44, 2.4, keep=keep)

        def cheek(u, v, s=s):                                 # folds down the side
            x = -152 + 309 * u
            high = np.interp(x, [-152, 120, 154], [6, 124, 128])
            z = high * v
            f = round_(np.abs(np.sin(x * 0.075 + 0.6 * pn(np.stack([x, z * 0.3, 0 * x], -1), 60, 3))), 0.8)
            y = 103 + 13 * (1 - v) ** 1.3 + 6 * f * np.sin(np.clip(v, 0, 1) * math.pi) ** 0.5 + skin(np.stack([x, z, 0 * x], -1), 5)
            return np.stack([x, s * y, z], -1), dict(shade=0.62 + 0.38 * f)
        patch(h, (lambda u, v, f=cheek: f(1 - u, v)) if s > 0 else cheek, 170, 60, 5, "Coral", keep=keep)
        for i in range(4):
            x = -110 + 72 * i
            z = float(np.interp(x, [-158, -90, 0, 90, 150], [4, 42, 84, 122, 128]))
            limb(h, line([(x - 6, s * 103, z - 16), (x, s * 123, z - 8), (x + 2, s * 124, z + 4), (x + 4, s * 104, z + 15)], 30), [3, 6, 6, 3], "Coral", 22, 1.5, 0.8, seed=i, up=(1, 0, 0), keep=keep)
        for i, (x, r) in enumerate(((-140, 6), (-128, 4), (60, 7))):
            pearl(h, (x, s * 119, r * 0.9 + (0 if i < 2 else 6)), r, seed=i + s)

    def back(u, v):                                           # the high end
        y = (2 * u - 1) * (105 + 13 * (1 - v) ** 1.3)
        z = 126 * v
        f = round_(np.abs(np.sin(y * 0.08 + 0.4 * np.sin(z * 0.03))), 0.8)
        return np.stack([153 + 5 * f * np.sin(v * math.pi) ** 0.5 + skin(np.stack([y, z, 0 * y], -1), 9, 0.7), y, z], -1), dict(shade=0.62 + 0.38 * f)
    patch(h, back, 120, 60, 5, "Coral", keep=keep)
    h.grow = blush(50)


def nerve_cords(h):
    """Cords from floor to roof. Where they cross, something small thinks."""
    keep = box_of(h)
    foot(h, 58, 58, 26, 4, 14, seg=200, rows=50, keep=keep, slope=1.3)
    foot(h, 40, 40, 20, 8, 11, seg=160, rows=40, slope=1.3, keep=lambda P: np.stack([P[:, 0], -P[:, 1], 319.8 - P[:, 2]], -1))
    knots = [np.array(p, float) for p in ((-14, 8, 96), (18, -12, 164), (-10, -14, 226), (24, 22, 118), (-30, -10, 170))]
    rng = rng_of(5)
    for i in range(24):
        a, b = 15 * i + rng.uniform(-5, 5), 15 * i + rng.uniform(20, 70)
        ks = [knots[i % 5], knots[(i * 2 + 1) % 5]] if i % 3 else [knots[i % 5]]
        ks = sorted(ks, key=lambda p: p[2])
        pts = [polar(74 if i % 2 else 60, a, 1), polar(50 if i % 2 else 42, a + 5, 13), polar(30, a + 10, 46)] + [k + np.array(polar(2.5, a)) for k in ks] + [polar(18, b, 270), polar(30, b + 8, 308), polar(46 if i % 2 else 38, b + 12, 311)]
        r = rng.uniform(1.8, 3.4)
        limb(h, line([tuple(p) for p in pts], 120), [r * 1.9, r * 1.2, r, r * 0.9, r, r * 1.3, r * 1.9], "Coral" if i % 4 else "Bone", 14, 2.0, 1, lambda q, s, t, i=i: 0.35 * np.sin(s * 0.45 + i), seed=i, up=(1, 0, 0), keep=keep)
    foot(h, 50, 50, 15, 21, 12, (0, 0, 304), seg=170, rows=44, slope=0.9, keep=lambda P: np.stack([P[:, 0], P[:, 1], np.minimum(P[:, 2], 319.8)], -1), pads=0.16)
    for i, p in enumerate(knots):
        r = (13, 14.5, 12, 9.5, 9)[i]
        M = aim((0.35 * math.sin(i * 2), 0.35 * math.cos(i), 1), tuple(p)) @ T(0, 0, -r * 1.25)
        pod(h, M, r, r * 2.5, 6, 0.14, i, None, 0.80, fine=0.9, neck=0.10)
        for k in range(3):
            d = np.array(polar(1, 120 * k + 40 * i, 0.4 * math.sin(k)))
            limb(h, line([p - d * r * 0.4, p + d * r * 1.2, p + d * r * 2.3 + (0, 0, 14), p + d * r * 2.9 + (0, 0, 32)], 40), [2.8, 1.6, 1.1, 0.4], "Coral", 12, 1.6, seed=k + i * 3, keep=keep)
            pearl(h, p + d * r * 1.05 + (0, 0, 2), 2.2, seed=k)
    for i in range(8):
        pearl(h, polar(52, 45 * i + 9, 9), 2.6 + (i % 3), seed=i)
    h.grow = blush(40)


def sleeping_eye(h):
    """An eye as long as a boat, shut. It is well, and it is dreaming: a little light comes through the seam."""
    keep = box_of(h)
    amber = h.slot("Amber")

    def seam_x(y):
        return 66 - 74 * (np.abs(y) / 160) ** 2.1

    def eye(a, v):
        t = 1 - v
        c, s = np.cos(a), np.sin(a)
        X, Y = 199 * t * np.sign(c) * np.abs(c) ** 0.94, 159 * t * np.sign(s) * np.abs(s) ** 0.94
        body = np.clip(1 - t ** 2.2, 0, 1) ** 0.72
        ball = np.clip(1 - ((X + 6) / 118) ** 2 - (Y / 146) ** 2, 0, 1) ** 0.62
        z = 56 * body + 88 * ball
        d = X - seam_x(Y)                                     # < 0 upper lid, > 0 lower lid
        along = sm(158, 118, np.abs(Y))
        # Upper lid: broad soft pleats that follow the seam and grow finer towards it.
        p = -d
        ple = np.abs(np.sin(8.2 * np.log1p(np.clip(p, 0, 400) / 24) + 0.35 * pn(np.stack([X, Y], -1), 70, 3)))
        z = z + np.where(d < 0, 7.0 * round_(ple, 0.8) * along * sm(0, 14, p) * sm(190, 120, p), 0)
        z = z + along * 11 * np.exp(-((d + 13) / 11) ** 2)         # the heavy rim of the lid
        z = z + along * 9 * np.exp(-((d - 14) / 9) ** 2)
        low = np.abs(np.sin(7 * np.log1p(np.clip(d, 0, 400) / 20)))
        z = z + np.where(d > 0, 4.5 * round_(low, 0.8) * along * sm(0, 24, d) * sm(120, 60, d), 0)
        cut = np.abs(d) - 5.2 * along
        z = z - 17 * sm(4.5, -1.0, cut) * along
        # Outer folds run outwards to the ground.
        f = round_(np.abs(np.sin(11.5 * a + 0.8 * np.sin(3 * a))), 0.85)
        rimf = sm(0.62, 0.86, t)
        z = z * (1 - 0.20 * (1 - f) * rimf)
        Q = np.stack([X, Y, 0 * X], -1)
        z = np.maximum(0, z + skin(Q, 6, 1.7) * sm(0, 0.05, v) * 1.0)
        glow = (cut < -0.6) & (along > 0.25)
        tone = np.where(d < 0, 0.66 + 0.34 * round_(ple, 0.8), 0.66 + 0.34 * round_(low, 0.8))
        tone = mix(tone, 0.60 + 0.40 * f, rimf)
        return dict(r=1.0, dx=X * (0.93 + 0.07 * f * rimf + 0.07 * (1 - rimf)) - c, dy=Y * (0.93 + 0.07 * f * rimf + 0.07 * (1 - rimf)) - s, z=z, shade=np.where(glow, 0.95 * along, tone), mat=np.where(glow, amber, 0))
    rev(h, eye, 500, 130, keep=keep)
    V = h.V[-1]

    def height(x, y):
        i = np.argmin((V[:, 0] - x) ** 2 + (V[:, 1] - y) ** 2)
        return V[i, 2]
    for i in range(19):                                       # lashes
        y = -117 + 13 * i
        x = float(seam_x(np.array(float(y))))
        z = max(height(x - 9, y), height(x - 14, y)) - 2
        q = 1 - (abs(y) / 128) ** 2
        L = 26 + 44 * q
        fan = y / 128 * 0.55
        d = np.array([1, fan, 0])
        end = np.array([x, y, z]) + d * L
        floor_z = max(5.0, height(min(end[0], 190), end[1]) + 5)
        path = [(x - 8, y, z - 4), np.array([x, y, z + 3]) + d * L * 0.25 + (0, 0, 4), np.array([x, y, z]) + d * L * 0.65 + (0, 0, 0), (end[0], end[1], max(z - 30, floor_z) + 6 * q)]
        baleen(h, [tuple(p) for p in path], [3.4, 4.2, 3.2, 0.5], (-fan, 1, 0), i, 5, "Shell" if i % 4 == 1 else "Bone", 4.0, 1 if y > 0 else -1, 1.8)
    for k, (x, w, r) in enumerate(((-104, 118, 17), (-138, 128, 15), (-168, 112, 12))):   # brow
        y = np.linspace(-w, w, 90)
        px = x + 46 * (np.abs(y) / 160) ** 2
        z = np.array([height(a, b) for a, b in zip(px, y)])
        z = np.convolve(np.pad(z, 6, "edge"), np.ones(13) / 13, "valid") + 3
        limb(h, np.stack([px, y, z], -1), [4, r * 0.86, r, r * 0.86, 4], "Coral", 40, 2.3, 0.8, lambda a, s, t: 1.5 * np.sin(s * 0.13 + 1.5 * np.sin(a)), seed=k + 2, up=(0, 0, 1), keep=keep)
    for i in range(14):
        a = 360 / 14 * i + 9
        r = 4 + 4.5 * ((i * 0.618) % 1)
        x, y = 176 * math.cos(math.radians(a)), 138 * math.sin(math.radians(a))
        pearl(h, (x, y, height(x, y) + r * 0.4), r, seed=i)
    pearl(h, (float(seam_x(np.array(126.0))) + 8, 130, height(10, 130) + 5), 10, seed=3)   # one that might be a tear
    h.grow = blush(50, 0.42, 110)


PIECES = {
    "SM_Maw_Light_HD": light_stalk, "SM_Maw_Light_HD2": light_crown, "SM_Maw_Light_HD3": light_hook,
    "SM_Maw_Big_HD": big_bow, "SM_Maw_Big_HD2": big_anchor, "SM_Maw_Big_HD3": big_wheel,
    "SM_Maw_Tall_HD": tall_fronds, "SM_Maw_Tall_HD2": tall_fingers, "SM_Maw_Tall_HD3": tall_cage,
    "SM_Maw_Low_HD": low_stones, "SM_Maw_Low_HD2": low_cushions, "SM_Maw_Low_HD3": low_backbone,
    "SM_Maw_Clutter_HD": clutter_boot, "SM_Maw_Clutter_HD2": clutter_tea, "SM_Maw_Clutter_HD3": clutter_lantern,
    "SM_Maw_Breakable_HD": sac_leaves, "SM_Maw_Breakable_HD2": sac_net, "SM_Maw_Breakable_HD3": sac_three,
    "SM_Maw_Landmark_HD": cradle, "SM_Maw_RibArch_HD": rib_arch, "SM_Maw_FoldCurtain_HD": fold_curtain, "SM_Maw_PearlNest_HD": pearl_nest,
    "SM_Maw_SwallowedCart_HD": cart, "SM_Maw_SwallowedTower_HD": tower, "SM_Maw_BaleenGate_HD": gate_frame, "SM_Maw_BaleenGateComb_HD": gate_comb,
    "SM_Maw_LightPods_HD": light_pods, "SM_Maw_BoneStairs_HD": bone_stairs, "SM_Maw_NerveCords_HD": nerve_cords, "SM_Maw_SleepingEye_HD": sleeping_eye,
}
