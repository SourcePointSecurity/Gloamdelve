"""Garden, kennel, dock and museum, three stages each. All pieces of one place are drawn round the same pivot: the middle of its raft, on deck level.
Coordinates here are Blender's: +X is the front, +Y is the LEFT of somebody who stands in the place and looks out (Unreal: -Y)."""
import math
import random

import numpy as np
from mathutils import Matrix, Vector

from art4b_harbour_core import (I4, RX, RY, RZ, SC, T, TAU, aim, cells, curve, fbm, frame, hc, kc, lerp, pn, polar, sm, smooth01, wob)

V3 = Vector


# ---------------------------------------------------------------- Shared by the places

def damp(low=-34.0, high=26.0, much=0.9, patch=60.0, over=0.5, seed=3.0):
    """Green at the waterline, and in patches where feet do not go."""
    return lambda V: np.clip(much * sm(high, low + 14, V[:, 2]) + over * sm(0.12, 0.6, pn(V * [1, 1, 0.3], patch, seed)), 0, 1)


def raft(p, x0, x1, y0, y1, along="y", beams=4, res=1.25, floats=True, block=True, **kw):
    p.deck(x0, x1, y0, y1, along=along, beams=beams, res=res, **kw)
    if floats:
        spots = []
        n = max(2, round((y1 - y0) / 190))
        for i in range(n):
            y = lerp(y0 + 62, y1 - 62, i / (n - 1))
            spots += [(x0 + 22, y), (x1 - 22, y)]
        p.floats(spots, 15, 104, -31)
    for s, x in ((-1, x0 + 1), (1, x1 - 1)):                   # a tarred rope round the rim
        p.rope([(x + s * 1.5, y0 + 8 + (y1 - y0 - 16) * i / 12, -5.5 - 2.0 * math.sin(math.pi * (i % 3) / 3)) for i in range(13)], 2.6)
    if block:
        p.block((x1 - x0, y1 - y0, 40), ((x0 + x1) / 2, (y0 + y1) / 2, -20))


def rail(p, pts, h=74.0, r=5.2, ropes=(0.92, 0.52), block=True, sag=7.0, caps=None):
    """Crooked posts and slack ropes along a line of points on the deck."""
    rng = random.Random(repr([tuple(q) for q in pts]))
    tops = []
    for x, y in pts:
        hh = h * rng.uniform(0.92, 1.08)
        a, b = V3((x, y, -12)), V3((x + rng.uniform(-3, 3), y + rng.uniform(-3, 3), hh))
        p.pole(a, b, r * rng.uniform(0.9, 1.1), cover=0.25)
        tops.append((a, b))
        for f in ropes:
            p.lash(aim(b - a, a.lerp(b, (f * h + 12) / (hh + 12))), r * 0.96, 3, 1.5)
        if caps:
            p.k.lathe([(r * 1.12, 0), (r * 1.18, 1.4), (r * 0.7, 3.4), (0, 4)], 10, M=aim(b - a, b - V3((0, 0, 2))), mat=caps)
    for (a, b), (c, d) in zip(tops, tops[1:]):
        for f in ropes:
            t = (f * h + 12) / (h + 12)
            p.slack(a.lerp(b, t), c.lerp(d, t), rng.uniform(0.7, 1.3) * sag, 1.7)
        if block:
            q, w = (a + c) / 2, c - a
            p.block((w.to_2d().length, 14, 110), (q.x, q.y, 55), math.degrees(math.atan2(w.y, w.x)))


def crook(p, x, y, h=235.0, reach=48.0, way=0.0, r=5.4, lamp=13.0):
    """A bent post with a lantern on a hook."""
    w = V3(polar(1, way))
    foot = V3((x, y, 0))
    p.pole(foot + V3((0, 0, -10)), foot + V3((0, 0, h * 0.84)), r, cover=0.2, head=False)
    path = [foot + V3((0, 0, h * 0.80)), foot + V3((0, 0, h * 0.95)) + w * reach * 0.12, foot + V3((0, 0, h * 1.02)) + w * reach * 0.5, foot + V3((0, 0, h * 0.99)) + w * reach * 0.88, foot + V3((0, 0, h * 0.945)) + w * reach]
    p.k.sweep(curve(path, 14), [r * 0.62, r * 0.5, r * 0.34], 8, mat="Rust")
    p.lash(T(x, y, h * 0.8), r, 5, 1.5)
    p.lash(T(x, y, h * 0.70), r, 3, 1.5)
    end = foot + V3((0, 0, h * 0.945)) + w * reach
    p.lantern((end.x, end.y, end.z - lamp * 3.1), lamp, lamp * 2.7, light=1.0)


def sack(p, x, y, z, w, d, h, turn=0.0, mat="Linen", seed=1.0, tied=True):
    m = T(x, y, z + h * 0.5) @ RZ(turn)
    p.k.ball((w, d, h), M=m, seg=20 if p.hi else 9, rows=12 if p.hi else 5, mat=mat, sh=0.8,
             bump=lambda q: 1 + 0.10 * wob(q, 0.5, seed) + 0.05 * abs(wob(q, 0.17, seed + 2)) + (0.10 if q.z < -0.55 else 0))
    if tied:
        p.k.lathe([(3, 0), (2.4, 2), (5.5, 8), (4.4, 8.6), (0, 6)], 12 if p.hi else 6, M=m @ T(0, 0, h * 0.46), mat=mat, sh=0.9, lobe=lambda a, t: 1 + 0.14 * math.sin(5 * a))
        p.k.torus(2.8, 0.8, M=m @ T(0, 0, h * 0.46 + 2), seg=10, sides=5, mat="Rust")


def crate(p, x, y, z, sx, sy, h, turn=0.0, seed=0, fill=None):
    """An open box of slats."""
    m = T(x, y, z) @ RZ(turn)
    at = lambda a, b, c: m @ V3((a, b, c))
    n = max(2, round(h / 15))
    for i in range(n):
        zz = h * (i + 0.5) / n
        for s in (-1, 1):
            p.timber(at(-sx / 2, s * sy / 2, zz), at(sx / 2, s * sy / 2, zz), h / n - 1.4, 2.4, up=m.to_3x3() @ V3((0, 1, 0)), res=0.8)
            p.timber(at(s * sx / 2, -sy / 2, zz), at(s * sx / 2, sy / 2, zz), h / n - 1.4, 2.4, up=m.to_3x3() @ V3((1, 0, 0)), res=0.8)
    for a in (-1, 1):
        for b in (-1, 1):
            p.timber(at(a * (sx / 2 - 3), b * (sy / 2 - 3), 0), at(a * (sx / 2 - 3), b * (sy / 2 - 3), h + 2), 5, 5, res=1.2)
    p.k.box((sx - 3, sy - 3, 2), M=m @ T(0, 0, 2), c=0, mat="Wood", sh=0.5)
    if fill:
        p.mound(0, 0, 0, 1, 1, 0) if False else None
        c = m @ V3((0, 0, 0))
        p.mound(c.x, c.y, z + h * 0.6, sx * 0.5, sy * 0.5, h * 0.36, fill, seed=seed)


def bottle(p, x, y, z, r, h, mat="Teal", glow=0.6, cork=True):
    k = p.k
    k.lathe([(r * 0.86, 0), (r, h * 0.06), (r, h * 0.52), (r * 0.38, h * 0.72), (r * 0.34, h * 0.92), (r * 0.46, h * 0.95), (r * 0.44, h), (0, h)], 14 if p.hi else 6, (x, y, z), mat=mat, sh=glow, ang=60)
    if cork and p.hi:
        k.lathe([(r * 0.3, 0), (r * 0.34, r * 0.6), (0, r * 0.62)], 8, (x, y, z + h * 0.98), mat="Leather")


def pot(p, x, y, r, h, mat="Shell", style=0, turn=0.0, z=0.0, soil=0.92, sh=1.0):
    """A big jar for a plant. style: how it is ornamented."""
    prof = [[(0, 0), (r * 0.62, 0), (r * 0.66, h * 0.05), (r * 0.60, h * 0.09), (r * 0.86, h * 0.34), (r * 0.98, h * 0.62), (r * 0.90, h * 0.84), (r * 0.86, h * 0.88), (r * 1.02, h * 0.92), (r * 1.04, h * 0.99), (r * 0.94, h), (r * 0.84, h * 0.97), (r * 0.80, h * 0.84), (0, h * 0.84)],
            [(0, 0), (r * 0.80, 0), (r * 0.84, h * 0.06), (r * 0.74, h * 0.10), (r * 0.90, h * 0.80), (r * 1.04, h * 0.84), (r * 1.06, h * 0.98), (r * 0.94, h), (r * 0.84, h * 0.96), (r * 0.82, h * 0.84), (0, h * 0.84)],
            [(0, 0), (r * 0.50, 0), (r * 0.56, h * 0.05), (r * 0.46, h * 0.12), (r * 0.80, h * 0.26), (r * 1.02, h * 0.50), (r * 0.98, h * 0.70), (r * 0.72, h * 0.88), (r * 0.84, h * 0.97), (r * 0.76, h), (r * 0.66, h * 0.95), (r * 0.66, h * 0.84), (0, h * 0.84)]][style % 3]

    def relief(a, zz):
        t = zz / h
        out = 0.0
        if style == 0:                                         # waves round the belly, two cords
            w = np.abs(((a * 7 / TAU + 0.18 * np.sin(t * 9)) % 1.0) - 0.5)
            out = 1.7 * sm(0.30, 0.20, np.abs(t - 0.58 - 0.09 * np.cos(a * 7)) * 6) * sm(0.02, 0.10, w)
            for c in (0.40, 0.76):
                out = out + 1.5 * sm(0.022, 0.008, np.abs(t - c)) * (0.7 + 0.3 * np.sin(a * 44))
        elif style == 1:                                       # staves pressed into the clay
            out = 1.4 * np.abs(np.sin(a * 9)) ** 0.5 * sm(0.12, 0.20, t) * sm(0.80, 0.72, t) + 1.4 * sm(0.03, 0.012, np.abs(t - 0.46))
        else:                                                  # shells in a row
            u = (a * 9 / TAU) % 1.0 - 0.5
            q = np.hypot(u * 1.0, (t - 0.52) * 3.6)
            out = 2.0 * sm(0.40, 0.30, q) * (0.75 + 0.25 * np.cos(np.arctan2(u, t - 0.40) * 11))
        glaze = sm(0.02, -0.02, t - 0.80 - 0.05 * np.sin(a * 5) - 0.03 * np.sin(a * 13 + 1))        # glaze that has run down from the rim
        return out * glaze + 0.55 * (1 - glaze) * sm(0.6, 0.7, t)
    p.urn(prof, T(x, y, z) @ RZ(turn), mat, 96, relief, sh, dents=0.35, low=12)
    p.mound(x, y, z + h * 0.86, r * (0.82 if style != 2 else 0.68), r * (0.82 if style != 2 else 0.68), h * 0.06, "Silt", 0.8, 0.7, x * 0.1 + y)
    return z + h * 0.92


# ---------------------------------------------------------------- Plants with names. Each stands on a point and has a size.

def lampbloom(p, at, size=60.0, heads=5, petal="Cloth", heart="Amber", seed=0):
    """Tall stalks that carry lit flowers: the red brew."""
    rng = random.Random(f"bloom{seed}{at}")
    at = V3(at)
    p.rosette(at, 13, size * 0.62, "oval", "Kelp", (12, 58), thin=2)
    for i in range(heads):
        a = 360 * i / heads + rng.uniform(-20, 20)
        out, h = size * rng.uniform(0.20, 0.52), size * rng.uniform(0.80, 1.25)
        top = at + V3(polar(out, a, h))
        p.stalk([at, at + V3(polar(out * 0.25, a, h * 0.55)), top - V3((0, 0, h * 0.06)), top], 1.3)
        p.bloom(top, V3(polar(0.55, a, 1.0)), size * 0.27, 6, petal, heart, 2, 1.0, 0.62)
        for j in range(2):
            q = at + V3(polar(out * 0.4, a, h * (0.45 + 0.2 * j)))
            p.leaves([T(*q) @ RZ(a + 90 + 180 * j) @ RY(-25) @ SC(size * 0.30)], "oval", "Kelp", thin=1)


def tideleaf(p, at, size=60.0, seed=0):
    """Broad leaves with beads of blue light: the blue brew."""
    rng = random.Random(f"tide{seed}{at}")
    at = V3(at)
    p.rosette(at, 11, size * 0.95, "heart", "Kelp", (22, 66), thin=1)
    p.rosette(at, 9, size * 0.70, "long", "Moss", (40, 80), thin=2)
    for i in range(7):
        a = 51.4 * i + rng.uniform(-14, 14)
        out, h = size * rng.uniform(0.25, 0.55), size * rng.uniform(0.70, 1.15)
        top = at + V3(polar(out, a, h))
        p.stalk([at, at + V3(polar(out * 0.3, a, h * 0.7)), top + V3((0, 0, size * 0.08)), top], 1.1)
        for j in range(3):
            q = top + V3(polar(size * 0.05, 120 * j + a, -size * 0.045 * j))
            p.k.ball(size * (0.15 - 0.025 * j), tuple(q), 10 if p.hi else 5, 8 if p.hi else 4, mat="Teal", sh=0.95)


def stillbell(p, at, size=60.0, seed=0):
    """Hanging pale bells, hardly moving: the still brew."""
    rng = random.Random(f"still{seed}{at}")
    at = V3(at)
    p.rosette(at, 16, size * 0.8, "long", "Moss", (24, 74), thin=2)
    for i in range(5):
        a = 72 * i + rng.uniform(-14, 14)
        h, out = size * rng.uniform(0.95, 1.35), size * rng.uniform(0.38, 0.60)
        pts = [at, at + V3(polar(out * 0.15, a, h * 0.7)), at + V3(polar(out * 0.55, a, h)), at + V3(polar(out, a, h * 0.86))]
        p.stalk(pts, 1.2)
        line = curve(pts, 12)
        for j, f in enumerate((8, 10, 11)):
            q, r = line[f], size * (0.075 + 0.012 * j)
            p.k.lathe([(0, 0), (r * 0.5, -r * 0.15), (r * 0.9, -r * 0.9), (r * 1.0, -r * 1.7), (r * 1.35, -r * 2.2), (r * 1.2, -r * 2.15), (r * 0.8, -r * 1.4), (0, -r * 0.8)], 12 if p.hi else 6, tuple(q), mat="Linen", sh=1.15, ang=70,
                      lobe=lambda b, t: 1 + 0.10 * t * math.cos(6 * b))
            if p.hi:
                p.k.ball(r * 0.5, (q.x, q.y, q.z - r * 1.9), 8, 6, mat="Amber", sh=0.8)


def fern(p, at, size=50.0, count=13, mat="Kelp"):
    p.rosette(at, count, size, "frond", mat, (18, 76), thin=2)


def reeds(p, at, size=90.0, count=11, seed=0):
    rng = random.Random(f"reed{seed}{at}")
    at = V3(at)
    for i in range(count):
        a, out = 137.5 * i, size * 0.05 * math.sqrt(i)
        h = size * rng.uniform(0.7, 1.15)
        lean = V3(polar(size * rng.uniform(0.02, 0.16), a + rng.uniform(-30, 30)))
        foot = at + V3(polar(out, a))
        top = foot + lean + V3((0, 0, h))
        p.stalk([foot, foot + lean * 0.3 + V3((0, 0, h * 0.5)), top], 0.9, "Moss", seg=6)
        if i % 3 == 0:
            p.k.lathe([(0, 0), (size * 0.022, size * 0.02), (size * 0.024, size * 0.13), (0, size * 0.16)], 9 if p.hi else 5, tuple(top - V3((0, 0, size * 0.12))), mat="Leather")
    p.rosette(at, count, size * 0.8, "long", "Moss", (50, 82), thin=2)


def vine(p, path, size=13.0, every=9.0, r=1.5, seed=0, buds=0.0, out=(1, 0, 0), thin=2):
    """A climbing stem with heart leaves. out: where the leaves look."""
    rng = random.Random(f"vine{seed}")
    long_ = sum((V3(b) - V3(a)).length for a, b in zip(path, path[1:]))
    n = max(3, int(long_ / every))
    line = curve(path, n + 1)
    p.stalk(path, r, "Wood", 0.8)
    frames, lit = [], []
    for i in range(1, n + 1):
        d = (line[i] - line[i - 1]).normalized()
        for s in (-1, 1):
            way = (V3(out) * rng.uniform(0.4, 1.0) + d.cross(V3(out)) * s * rng.uniform(0.5, 1.1) - V3((0, 0, rng.uniform(0.0, 0.6)))).normalized()
            m = frame(line[i], line[i] + way, V3(out) + V3((0, 0, 0.6)))
            m.translation = line[i]
            frames.append(m @ SC(size * rng.uniform(0.7, 1.25)))
        if rng.random() < buds:
            lit.append(line[i] + V3(out) * 3)
    p.leaves(frames, "heart", "Kelp", thin=thin)
    for q in lit:
        p.k.ball((3.4, 3.4, 4.4), tuple(q), 8 if p.hi else 5, 6 if p.hi else 3, mat="Amber", sh=0.8)


# ---------------------------------------------------------------- Garden

POTS = (("Red", -62.0, 158.0), ("Blue", -62.0, 0.0), ("Still", -62.0, -158.0))


def watering_can(p, x, y, z, turn=0.0, s=1.0):
    m = T(x, y, z) @ RZ(turn) @ SC(s)
    k = p.k
    k.lathe([(0, 0), (12, 0), (13, 1.5), (11.5, 3), (10.5, 17), (11.4, 19), (10, 19.6), (9, 18), (9, 12), (0, 12)], 18 if p.hi else 9, M=m, mat="Brass")
    k.sweep(curve([m @ V3(q) for q in ((9, 0, 5), (18, 0, 8), (24, 0, 18), (29, 0, 24))], 10), [2.6 * s, 1.8 * s, 1.5 * s], 9 if p.hi else 5, mat="Brass")
    k.lathe([(1.6, -1), (4.6, 3), (4.8, 4), (0, 4.6)], 12 if p.hi else 6, M=m @ T(29, 0, 24) @ RY(50), mat="Brass")
    k.sweep(curve([m @ V3(q) for q in ((-10, 0, 5), (-20, 0, 9), (-20, 0, 19), (-9, 0, 22), (6, 0, 28), (9, 0, 18))], 16), 1.2 * s, 8 if p.hi else 4, mat="Brass")


def beds(p):
    """Two raised beds in the front corners: greens in rows, a bean tent, a scarecrow made of an oar and an oilskin hat."""
    rng = random.Random(77)
    for x0, x1, y0, y1, kind in ((104, 226, 190, 256, 0), (60, 150, -262, -196, 1)):
        cx, cy, w, d = (x0 + x1) / 2, (y0 + y1) / 2, x1 - x0, y1 - y0
        for z in (7, 20):
            for y in (y0, y1):
                p.timber((x0 - 3, y, z), (x1 + 3, y, z), 12.4, 4.4, up=(0, 1, 0), res=0.9)
            for x in (x0, x1):
                p.timber((x, y0 + 3, z), (x, y1 - 3, z), 12.4, 4.4, up=(1, 0, 0), res=0.9)
        for x in (x0, x1):
            for y in (y0, y1):
                p.pole((x, y, -2), (x, y, 33), 4.0, seg=6)
        p.mound(cx, cy, 16, w / 2 - 1, d / 2 - 1, 9, "Silt", 0.8, 1.6, cx * 0.01, 4)
        p.block((w + 8, d + 8, 50), (cx, cy, 25))
        nx = int(w // 24)
        for i in range(nx):
            for j in range(3):
                x, y = lerp(x0 + 13, x1 - 13, i / (nx - 1)), lerp(y0 + 13, y1 - 13, j / 2)
                s = rng.uniform(13, 18)
                what = (i + kind) % 3
                if what == 0:                                   # cabbages
                    p.rosette((x, y, 22), 9 if p.hi else 6, s, "round", "Moss", (12, 78), thin=2)
                    p.k.ball(s * 0.8, (x, y, 26), 12 if p.hi else 6, 8 if p.hi else 4, mat="Moss", sh=1.4)
                elif what == 1:
                    p.rosette((x, y, 22), 11, s * 1.5, "long", "Kelp", (40, 84), thin=2)
                else:
                    p.rosette((x, y, 22), 8, s * 1.2, "heart", "Kelp", (15, 70), thin=2)
                    for q in range(3):
                        a = polar(s * 0.6, 120 * q + 40 * i)
                        p.k.ball(4.4, (x + a[0], y + a[1], 25), 10 if p.hi else 5, 7 if p.hi else 3, mat="Amber", sh=0.7)
    tip = V3((105, -229, 128))                                  # bean tent
    for i in range(4):
        q = V3((105 + (34 if i % 3 == 0 else -34), -229 + (22 if i < 2 else -22), 16))
        p.pole(q, tip + (tip - q) * 0.10, 1.5, seg=5)
        vine(p, [q, q.lerp(tip, 0.35) + V3(polar(4, 90 * i)), q.lerp(tip, 0.7) + V3(polar(4, 90 * i + 180)), tip], 13, 8, 0.8, 20 + i, 0.3, tuple(V3((q.x - 105, q.y + 229, 20)).normalized()))
    p.lash(T(105, -229, 122), 3.4, 4, 1.4)


def Garden1(p):
    raft(p, -320, 320, -280, 280, "y", 5, 1.3)
    rail(p, [(312, 268), (170, 272), (20, 270), (-140, 272), (-310, 268), (-312, 130), (-310, 0), (-312, -132), (-310, -268), (-140, -272), (20, -270), (170, -272), (312, -268)], h=62)
    for i, (name, x, y) in enumerate(POTS):
        top = pot(p, x, y, 47, 74, "Shell", i, 20 * i)
        p.block((88, 88, 90), (x, y, 45))
        p.socket("Pot_" + name, (x, y, 90))
        for a in range(3):                                     # wedges under the foot
            q = polar(33, 120 * a + 30)
            p.timber((x + q[0], y + q[1], 1.6), (x + q[0] * 1.5, y + q[1] * 1.5, 1.6), 9, 4, res=0.8)
    lampbloom(p, (-62, 158, 66), 76, 8)
    tideleaf(p, (-62, 0, 66), 72)
    stillbell(p, (-62, -158, 66), 76)
    for (name, x, y), mat in zip(POTS, ("Cloth", "Teal", "Linen")):     # a slate with a painted sign leans on each
        m = T(x + 53, y + 8, 12) @ RY(-20) @ RZ(0)
        p.k.box((2, 20, 24), M=m, c=0.5, mat="Slate")
        f = m @ T(1.2, 0, 0) @ RY(90) @ RZ(90)
        if name == "Red":
            p.k.plate([polar(r, a) for r, a in zip((8, 4) * 5, range(0, 360, 36))], 0.6, M=f, mat=mat, sh=1.6)
        elif name == "Blue":
            p.k.plate([(0, 8), (4.6, 0), (4, -5), (0, -7), (-4, -5), (-4.6, 0)], 0.6, M=f, mat=mat)
        else:
            p.k.ring(7, 2, 0.6, M=f, mat=mat, seg=18)
    # Brewing table at the back.
    for y in (105, 215):
        for x in (-268, -218):
            p.pole((x, y, -4), (x, y, 66), 4.4, head=False)
        p.timber((-272, y, 50), (-214, y, 50), 8, 6)
    for i in range(3):
        p.timber((-263 + 20 * i, 92, 69), (-263 + 20 * i, 229, 69), 19, 5, res=0.8)
    p.block((70, 140, 80), (-243, 160, 40))
    p.k.lathe([(13, 0), (15, 1), (15, 5), (11, 6), (11, 12), (13, 13), (0, 13)], 18 if p.hi else 8, (-245, 195, 71.5), mat="Rust")
    p.k.lathe([(6, 0), (8, 4), (0, 9)], 10 if p.hi else 6, (-245, 195, 74), mat="Amber", sh=0.9)
    p.urn([(0, 0), (11, 0), (17, 5), (18, 13), (13, 21), (9, 24), (10, 26), (8, 27), (3, 31), (3, 34), (0, 35)], T(-245, 195, 85), "Brass", 48, None, 1.0, dents=0.4, low=10)
    p.k.sweep(curve([(-229, 195, 96), (-220, 195, 101), (-214, 195, 110)], 7), [3, 1.8], 8 if p.hi else 5, mat="Brass")
    p.k.sweep(curve([(-245, 178, 106), (-245, 180, 122), (-245, 210, 122), (-245, 212, 106)], 12), 1.1, 7 if p.hi else 4, mat="Rust")
    for i, (y, x, r, h, mat) in enumerate(((168, -262, 5, 17, "Teal"), (157, -258, 4.4, 14, "Amber"), (146, -264, 5, 20, "Linen"), (126, -240, 4.2, 14, "Amber"), (115, -248, 5, 17, "Teal"))):
        bottle(p, x, y, 71.5, r, h, mat)
    p.k.box((22, 28, 1), M=T(-232, 136, 72) @ RZ(12), c=0, mat="Paper")
    p.writing(T(-232, 136, 72.4) @ RZ(102), 26, 20, 5)
    p.urn([(0, 0), (6, 0), (9, 4), (10, 9), (8, 9.4), (7, 5), (0, 3)], T(-226, 112, 71.5), "Slate", 30, low=8)
    p.k.sweep([(-224, 114, 77), (-216, 119, 90)], [1.8, 1.2], 7 if p.hi else 4, mat="Bone")
    # Rain butt, soil, tools.
    import kit_world3 as w3
    w3.cask(p.k, T(-262, -222, 0) @ RZ(20), 33, 70, 16 if p.hi else 9, bung=False, hoops=(0.14, 0.5, 0.86))
    p.k.lathe([(0, 0), (25, 0)][::-1], 20 if p.hi else 10, (-262, -222, 65), mat="Water")
    p.block((66, 66, 80), (-262, -222, 40))
    crate(p, 190, -222, 0, 88, 62, 34, 6, fill="Silt")
    p.block((92, 66, 50), (190, -222, 25), 6)
    p.pole((176, -216, 40), (232, -198, 92), 1.9, head=False)
    p.k.plate([(-7, -10), (7, -10), (8, 6), (0, 13), (-8, 6)], 1.0, M=frame((176, -216, 40), (232, -198, 92)) @ T(-42, 0, 0) @ RZ(90), c=0.3, mat="Steel")
    sack(p, 262, -160, 0, 40, 34, 30, 20)
    sack(p, 270, -122, 0, 34, 30, 26, 70, seed=4)
    watering_can(p, 34, 92, 0, 150, 1.25)
    p.coil(250, 214, 0, 19, 2.3, 4)
    for x, y, s, st, mat in ((262, 160, 14, 1, "Slate"), (240, 130, 10, 0, "Shell"), (120, -250, 12, 2, "Slate"), (-170, 252, 13, 1, "Shell"), (-140, -246, 12, 0, "Slate")):
        t = pot(p, x, y, s, s * 1.5, mat, st)
        (fern(p, (x, y, t), s * 2.0, 11) if st else p.rosette((x, y, t), 11, s * 1.7, "oval", "Kelp", (15, 70)))
    crook(p, 300, 236, 226, 46, 215)
    crook(p, -296, 20, 206, 44, 0)
    beds(p)
    p.grow = damp()


def Garden2(p):
    """The glasshouse: frame, sides and back. The front stays open."""
    X0, X1, Y, H, RIDGE, XR = -292.0, 44.0, 250.0, 172.0, 284.0, -124.0
    p.sockets["Brew"] = ((-236.0, -120.0, 90.0), 0.0)
    for y in (-Y, Y):                                          # corner posts with brass shoes
        for x in (X0, XR, X1):
            p.timber((x, y, 0), (x, y, H), 11, 11, up=(1, 0, 0), res=1.2)
            p.k.box((15, 15, 9), (x, y, 4.5), c=1.2, mat="Brass")
            p.k.box((14, 14, 7), (x, y, H - 5), c=1.2, mat="Brass")
        p.timber((X0 - 8, y, H + 4), (X1 + 8, y, H + 4), 12, 10, res=1.2)
        for i in range(5):                                     # boards below the glass
            z = 7 + 12.4 * i
            for a, b in ((X0 + 6, XR - 6), (XR + 6, X1 - 6)):
                p.timber((a, y, z), (b, y, z), 12, 3.4, up=(0, 1, 0), res=1.1)
        for a, b in ((X0, XR), (XR, X1)):                      # gable and side panes between brass bars
            p.timber((a + 5, y, 67), (b - 5, y, 67), 12, 5, res=1.2)
            n = 4
            for j in range(1, n):
                x = lerp(a, b, j / n)
                p.bar((x, y, 69), (x, y, H), 1.5)
            p.bar((a + 5, y, 120), (b - 5, y, 120), 1.5)
            for j in range(n):
                x0, x1 = lerp(a, b, j / n), lerp(a, b, (j + 1) / n)
                for z0, z1 in ((69, 120), (120, H)):
                    if (j, z0, y > 0) == (2, 120, True) and a == X0:   # a ship's window where a pane broke
                        m = T((x0 + x1) / 2, y, (z0 + z1) / 2) @ RX(90)
                        p.k.box((x1 - x0, 3, z1 - z0), ((x0 + x1) / 2, y, (z0 + z1) / 2), c=0.6, mat="Wood")
                        p.k.lathe([(12, -3), (12, 4), (15, 5.5), (18, 3), (18, -3)], 24 if p.hi else 10, M=m, closed=True, mat="Brass")
                        p.k.lathe([(12.4, 1), (0, 1.4)], 20 if p.hi else 9, M=m, mat="Amber", sh=0.5)
                    elif (j, z0, y > 0) == (1, 69, False) and a == XR:       # and a board where another did
                        p.timber((x0 + 1, y - 2, z0 + 16), (x1 - 1, y - 2, z0 + 30), 20, 2.4, up=(0, 1, 0))
                        p.timber((x0 + 1, y - 2, z0 + 38), (x1 - 1, y - 2, z0 + 34), 16, 2.4, up=(0, 1, 0))
                    else:
                        p.pane(((x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)))
        # The gable's sunburst.
        for j in range(5):
            x = lerp(X0, X1, (j + 0.5) / 5 if False else j / 4)
            if 0 < j < 4:
                zt = H + (RIDGE - H) * (1 - abs(x - XR) / 168)
                p.bar((x, y, H + 8), (x, y, zt - 4), 1.5)
        slope = lambda x: H + 3 + (RIDGE - H - 6) * (1 - abs(x - XR) / 168)
        for x0, x1 in ((X0 + 6, -208), (-208, XR), (XR, -40), (-40, X1 - 6)):
            p.pane(((x0, y, H + 6), (x1, y, H + 6), (x1, y, max(H + 7, slope(x1))), (x0, y, max(H + 7, slope(x0)))))
        p.timber((X0 - 4, y, H + 7), (XR, y, RIDGE - 2), 10, 9, up=(0, 1, 0), res=1.2)
        p.timber((X1 + 4, y, H + 7), (XR, y, RIDGE - 2), 10, 9, up=(0, 1, 0), res=1.2)
        p.k.lathe([(0, -2), (10, -2), (12, 0), (10, 2), (0, 2)], 16 if p.hi else 8, M=T(XR, y, H + 10) @ RX(90), mat="Brass")
        p.block((X1 - X0, 14, 180), ((X0 + X1) / 2, y, 90))
    p.block((14, 2 * Y, 180), (X0, 0, 90))
    for z, a in ((H + 4, X0), (H + 4, X1)):
        p.timber((a, -Y - 8, z), (a, Y + 8, z), 12, 10, res=1.3)
    for i in range(5):                                         # the back wall
        p.timber((X0, -Y + 6, 7 + 12.4 * i), (X0, Y - 6, 7 + 12.4 * i), 12, 3.4, up=(1, 0, 0), res=1.2)
    p.timber((X0, -Y + 5, 67), (X0, Y - 5, 67), 13, 5, res=1.2)
    for j in range(1, 10):
        y = lerp(-Y, Y, j / 10)
        p.bar((X0, y, 69), (X0, y, H), 1.5)
    p.bar((X0, -Y, 120), (X0, Y, 120), 1.5)
    for j in range(10):
        y0, y1 = lerp(-Y, Y, j / 10), lerp(-Y, Y, (j + 1) / 10)
        for z0, z1 in ((69, 120), (120, H)):
            if (j, z0) != (3, 69):
                p.pane(((X0, y0, z0), (X0, y1, z0), (X0, y1, z1), (X0, y0, z1)))
    # Braces and hanging pots along the open front.
    for s in (-1, 1):
        p.timber((X1, s * (Y - 4), H - 44), (X1, s * (Y - 50), H), 8, 7, up=(1, 0, 0))
        p.k.volute(T(X1, s * (Y - 62), H - 8) @ RY(90) @ RZ(90 if s > 0 else -90), 17, 1.3, 0.12, "Brass", stem=0.4)
    for i, y in enumerate((-172, -84, 84, 172)):
        z = H - 58 - 8 * (i % 2)
        p.urn([(0, 0), (8, 1), (15, 8), (16, 16), (17.5, 17), (15, 18), (13, 13), (0, 13)], T(X1, y, z), "Shell", 40, None, 0.9, low=9)
        for a in range(3):
            q = polar(15.5, 120 * a + 30)
            p.bar((X1 + q[0], y + q[1], z + 16), (X1, y, H - 2), 0.6, "Linen")
        p.rosette((X1, y, z + 14), 15, 30, "long" if i % 2 else "oval", "Kelp" if i % 2 else "Moss", (-30, 60), thin=2)
        if i in (1, 2):
            for a in range(3):
                q = polar(11, 120 * a, 0)
                p.vine_drop = None
                vine(p, [(X1 + q[0], y + q[1], z + 16), (X1 + q[0] * 1.8, y + q[1] * 1.8, z + 6), (X1 + q[0] * 1.9, y + q[1] * 1.9, z - 22)], 8, 7, 0.7, i * 5 + a, 0.35, tuple(V3(q).normalized()))
    p.lantern((X1 - 6, 0, H - 36), 10, 27, hang=6, light=1.1)
    # Shelves with seedlings at the back, on the right.
    for z in (76, 112):
        p.timber((X0 + 24, -228, z), (X0 + 24, -20, z), 30, 3.4, res=0.8)
        for y in (-222, -124, -26):
            p.bar((X0 + 6, y, z - 20), (X0 + 34, y, z - 2), 1.4, "Rust")
    rng = random.Random(7)
    for z in (77.7, 113.7):
        for i in range(8):
            y = -214 + 26 * i
            r = rng.uniform(6.5, 9)
            t = pot(p, X0 + 24, y, r, r * 1.5, rng.choice(("Shell", "Slate", "Shell")), i, z=z)
            if p.hi or i % 2 == 0:
                p.rosette((X0 + 24, y, t), 9, r * rng.uniform(1.7, 2.6), rng.choice(("oval", "long", "heart", "round")), rng.choice(("Kelp", "Moss")), (15, 75), thin=2)
            if i % 3 == 0:
                p.k.ball(4, (X0 + 26, y, t + r * 1.6), 8 if p.hi else 5, 6 if p.hi else 4, mat="Amber" if i % 2 else "Teal", sh=0.9)
    # The still: two coppers and a worm between them. This is where the second brew comes from.
    for s, r, y in ((0, 24, -72), (1, 17, -8)):
        p.k.lathe([(r * 0.95, 0), (r * 1.05, 2), (r * 1.05, 20), (r * 0.9, 24), (0, 24)], 18 if p.hi else 9, (-214, y, 0), mat="Slate")
        p.k.box((3, r * 0.8, 12), (-214 + r * 1.03, y, 11), c=0.4, mat="Amber", sh=0.9)
        p.urn([(0, 0), (r * 0.8, 0), (r * 1.0, r * 0.35), (r * 1.02, r * 1.1), (r * 0.72, r * 1.6), (r * 0.36, r * 1.85), (r * 0.42, r * 1.95), (r * 0.36, r * 2.05), (r * 0.5, r * 2.4), (r * 0.3, r * 2.8), (0, r * 2.9)], T(-214, y, 24), "Brass", 56,
              lambda a, z: 0.35 * np.cos(a * 3) + 0.7 * sm(0.9, 0.4, np.abs(z - 14)), dents=0.45, low=12)
        p.lights.append(((-214 + r * 1.4, float(y), 14.0), 0.35))
    p.k.sweep(curve([(-214, -72, 92), (-214, -62, 106), (-214, -30, 100), (-214, -8, 82)], 18), [4.4, 2.6], 10 if p.hi else 6, mat="Brass")
    worm = [(-176 + 9 * math.cos(i * 0.6), 24 + 9 * math.sin(i * 0.6), 66 - 1.05 * i) for i in range(46)]
    p.k.sweep([(-214, 2, 66), (-196, 14, 72)] + worm[:: 1 if p.hi else 3] + [(-164, 34, 16), (-152, 36, 14)], 1.7, 8 if p.hi else 4, mat="Brass")
    p.k.lathe([(13, 0), (14, 2), (14, 24), (12.6, 24), (12.6, 4), (0, 4)], 18 if p.hi else 9, (-176, 24, 0), mat="Wood")
    bottle(p, -148, 38, 0, 6.5, 17, "Teal", 0.9, False)
    p.block((64, 130, 90), (-204, -28, 45))
    # Creepers at two corners.
    vine(p, [(X1 + 8, Y + 6, 4), (X1 + 9, Y - 2, 60), (X1 + 8, Y + 5, 120), (X1 + 6, Y - 6, 176), (X1 + 4, Y - 60, 182), (X1 + 6, Y - 120, 180)], 17, 9, 2.2, 3, 0.16, (1, 0.2, 0))
    vine(p, [(X0 - 8, -Y + 8, 4), (X0 - 9, -Y + 20, 60), (X0 - 8, -Y + 4, 110), (X0 - 8, -Y + 30, 172)], 16, 9, 2.0, 4, 0.1, (-1, -0.2, 0))
    p.grow = damp(-10, 30, 0.7, 50, 0.35)


def Garden2_Roof(p):
    X0, X1, Y, H, RIDGE, XR = -292.0, 44.0, 250.0, 177.0, 288.0, -124.0
    p.timber((XR, -Y - 16, RIDGE + 2), (XR, Y + 16, RIDGE + 2), 13, 11, res=1.2)
    n = 8
    sides = ((X0 - 10, H - 1), (X1 + 10, H - 1))
    for i in range(n + 1):
        y = lerp(-Y, Y, i / n)
        for x, z in sides:
            if i % 2 == 0:
                p.timber((x, y, z + 4), (XR, y, RIDGE), 7, 7, res=1.4)
            else:
                p.bar((x, y, z + 6), (XR, y, RIDGE + 3), 1.7)
    for x, z in sides:
        for f in (0.03, 0.36, 0.69):
            a = V3((x, 0, z + 7)).lerp(V3((XR, 0, RIDGE + 4)), f)
            p.bar((a.x, -Y, a.z), (a.x, Y, a.z), 1.4)
        for i in range(n):
            y0, y1 = lerp(-Y, Y, i / n), lerp(-Y, Y, (i + 1) / n)
            for f0, f1 in ((0.0, 0.36), (0.36, 0.69), (0.69, 1.0)):
                a, b = V3((x, 0, z + 6)).lerp(V3((XR, 0, RIDGE + 3)), f0), V3((x, 0, z + 6)).lerp(V3((XR, 0, RIDGE + 3)), f1)
                if x > XR and i == 5 and f0 == 0.36:            # a vent stands open on its stay
                    p.pane(((a.x + 5, y0 + 2, a.z + 26), (a.x + 5, y1 - 2, a.z + 26), (b.x, y1 - 2, b.z + 2), (b.x, y0 + 2, b.z + 2)))
                    for q in (y0 + 2, y1 - 2):
                        p.bar((a.x + 5, q, a.z + 26), (b.x, q, b.z + 2), 1.5)
                    p.bar((a.x + 5, y0 + 2, a.z + 26), (a.x + 5, y1 - 2, a.z + 26), 1.5)
                    p.bar((a.x, (y0 + y1) / 2, a.z), (a.x + 5, (y0 + y1) / 2, a.z + 26), 1.0, "Rust")
                    continue
                if x > XR and i == 1 and f0 == 0.0:             # sailcloth over a hole
                    p.k.sheet(lambda u, v, a=a, b=b, y0=y0, y1=y1: (lerp(a.x, b.x, v), lerp(y0 - 4, y1 + 4, u), lerp(a.z, b.z, v) + 2 - 5 * math.sin(math.pi * u) * math.sin(math.pi * v) + 0.8 * math.sin(u * 17 + v * 5)), 12, 9, t=0.8, mat="Linen")
                    continue
                p.pane(((a.x, y0, a.z), (a.x, y1, a.z), (b.x, y1, b.z), (b.x, y0, b.z)))
    for i in range(17):                                        # cresting: small waves of brass along the ridge
        y = lerp(-Y - 8, Y + 8, i / 16)
        if p.hi:
            p.k.volute(T(XR, y, RIDGE + 15) @ RY(90) @ RZ(90), 11, 1.15, 0.13, "Brass", stem=0.6)
        else:
            p.k.box((1.6, 9, 13), (XR, y, RIDGE + 13), c=0, taper=(1, 0.3), mat="Brass")
    p.bar((XR, -Y - 14, RIDGE + 9), (XR, Y + 14, RIDGE + 9), 1.5)
    for s in (-1, 1):
        p.k.lathe([(5, 0), (6.5, 2), (3, 6), (5, 11), (6.4, 16), (4, 21), (1.6, 25), (1, 40), (0, 42)], 16 if p.hi else 8, (XR, s * (Y + 12), RIDGE + 6), mat="Brass")
    m = T(XR, Y + 12, RIDGE + 52) @ RZ(24)                      # a fish that turns with the wind
    p.bar((XR, Y + 12, RIDGE + 40), (XR, Y + 12, RIDGE + 56), 0.9)
    p.k.plate([(-24, 9), (-15, 1.5), (-5, 6.5), (6, 8), (16, 5), (23, 0), (16, -5), (6, -7), (-5, -5.5), (-15, -1.5), (-24, -9), (-20, 0)], 1.6, M=m @ RX(90), c=0.4, mat="Brass")
    vine(p, [(X1 + 12, Y - 20, H + 4), (X1 - 30, Y - 44, H + 32), (X1 - 80, Y - 30, H + 64), (X1 - 120, Y - 70, H + 90)], 19, 9, 2.0, 8, 0.14, (0.5, 0, 1))
    vine(p, [(X0 - 8, -Y + 30, H + 4), (X0 + 40, -Y + 60, H + 34), (X0 + 90, -Y + 40, H + 68)], 18, 9, 2.0, 9, 0.1, (-0.5, 0, 1))
    p.grow = lambda V: 0.5 * sm(0.1, 0.6, pn(V, 40, 2))


TREE = (20.0, 452.0)


def tree_paths():
    """Trunk, limbs and twigs: (points, radius at both ends, order)."""
    rng = random.Random(41)
    cx, cy = TREE
    out = [([(cx, cy, 22), (cx + 9, cy - 8, 70), (cx - 10, cy - 2, 120), (cx + 3, cy + 10, 172), (cx + 14, cy + 2, 214)], (25, 13), 0)]
    tips = []

    def grow(at, way, length, r, order):
        way = way.normalized()
        pts, q, w = [at], at.copy(), way.copy()
        steps = 4
        for i in range(steps):
            w = (w + V3((rng.uniform(-0.42, 0.42), rng.uniform(-0.42, 0.42), rng.uniform(-0.10, 0.34)))).normalized()
            q = q + w * length / steps
            pts.append(q.copy())
        out.append(([tuple(x) for x in pts], (r, r * 0.42), order))
        if order < 3:
            for i in range(3 if order == 1 else 2):
                f = rng.choice(pts[2:])
                side = V3((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-0.1, 0.6)))
                grow(f.copy(), w * 0.6 + side, length * rng.uniform(0.48, 0.68), r * 0.5, order + 1)
        tips.append((pts[-1], w))
        tips.append((pts[-2], w))
        if order > 1:
            tips.append((pts[2], w))
    for i in range(8):
        a = 45 * i + rng.uniform(-12, 12)
        base = V3(curve(out[0][0], 12)[7 + i % 5])
        if i == 0:                                              # the limb that carries the lamp
            tip = V3((cx + 78, cy - 74, 252))
            out.append(([tuple(base), tuple(base.lerp(tip, 0.4) + V3((0, 0, 14))), tuple(base.lerp(tip, 0.8) + V3((0, 0, 9))), tuple(tip), tuple(tip + V3((22, -18, 14)))], (8.6, 3.0), 1))
            tips.append((tip + V3((22, -18, 14)), V3((1, -1, 0.5)).normalized()))
            tips.append((tip + V3((-12, 10, 8)), V3((0, 0, 1))))
        grow(base, V3(polar(1, a, rng.uniform(0.35, 0.95))), rng.uniform(96, 128), 7.4, 1)
    return out, tips


def Garden3(p):
    """A round raft with a ring of stones, and an old small tree with a lamp in it."""
    cx, cy = TREE
    R = 182.0
    p.k.lathe([(R - 22, -34), (R - 6, -32), (R - 4, -10), (R - 14, -8)], 48 if p.hi else 18, (cx, cy, 0), closed=False, mat="Wood", sh=0.5)
    planks = 24
    for i in range(planks):                                    # planks like the slices of a wheel
        a = 360 * i / planks
        q0, q1 = polar(86, a, -3.4 - 0.6 * (i % 3)), polar(R + (i * 7 % 5) - 2, a, -3.4 - 0.6 * (i % 3))
        w = TAU * (R - 4) / planks
        c = V3((cx, cy, 0))
        if p.hi:
            p.fine, was = p.fine * 0.8, p.fine
            before = len(p.V)
            p.timber(c + V3(q0), c + V3(q1), w - 1.6, 6, res=1.0)
            V = p.V[before]                                    # narrower towards the middle
            d = np.hypot(V[:, 0] - cx, V[:, 1] - cy)
            u = np.array(polar(1, a)[:2])
            along = (V[:, 0] - cx) * u[0] + (V[:, 1] - cy) * u[1]
            side = -(V[:, 0] - cx) * u[1] + (V[:, 1] - cy) * u[0]
            side = side * np.clip(along / (R - 4), 0.2, 1.05)
            V[:, 0], V[:, 1] = cx + along * u[0] - side * u[1], cy + along * u[1] + side * u[0]
            p.fine = was
        else:
            m = T(cx, cy, 0) @ RZ(a)
            p.k.plate([(84, -10.6), (R, -w / 2 + 0.8), (R, w / 2 - 0.8), (84, 10.6)], 6, (0, 0, -3.5), M=m, mat="Wood", sh=0.75 + 0.05 * (i % 5))
    p.rope([(cx + (R + 1) * math.cos(TAU * i / 48), cy + (R + 1) * math.sin(TAU * i / 48), -6) for i in range(49)][:: 1 if p.hi else 3], 2.8)
    stones = 15
    rng = random.Random(5)
    for i in range(stones):
        a = 360 * i / stones
        w = TAU * 84 / stones - 1.5
        h = rng.uniform(27, 35)
        m = T(cx, cy, 0) @ RZ(a) @ T(82, 0, 0) @ RZ(rng.uniform(-4, 4))
        if p.hi:
            p.stone((-12, -w / 2, 0), (12, w / 2, h), 1.6, 3.4, 0.8, 0.8, 1.0, 0.8, (), seed=i + 2.5, mat="Slate", M=m, shade=rng.uniform(0.8, 1.05), cover=0.25)
        else:
            p.k.box((24, w, h), M=m @ T(0, 0, h / 2), c=3, mat="Slate", sh=rng.uniform(0.8, 1.0))
    p.mound(cx, cy, 14, 76, 76, 16, "Silt", 0.8, 2.0, 5)
    p.mound(cx + 30, cy - 26, 20, 40, 34, 10, "Moss", 1.0, 1.4, 8)
    p.mound(cx - 40, cy + 20, 18, 30, 42, 10, "Moss", 1.0, 1.4, 9)
    p.block((2 * R - 50, 2 * R - 50, 40), (cx, cy, -20))
    p.block((2 * R - 50, 2 * R - 50, 40), (cx, cy, -20), 45)
    p.block((150, 150, 90), (cx, cy, 45))
    p.block((150, 150, 90), (cx, cy, 45), 45)
    paths, _ = tree_paths()
    roots = []
    for i in range(7):
        a = 51 * i + rng.uniform(-10, 10)
        far = rng.uniform(58, 100)
        q = [(cx + 6 * math.cos(math.radians(a)), cy + 6 * math.sin(math.radians(a)), 56), (cx + 26 * math.cos(math.radians(a)), cy + 26 * math.sin(math.radians(a)), 33),
             (cx + 0.7 * far * math.cos(math.radians(a + 10)), cy + 0.7 * far * math.sin(math.radians(a + 10)), 29 if far < 80 else 34), (cx + far * math.cos(math.radians(a + 4)), cy + far * math.sin(math.radians(a + 4)), 20 if far < 80 else 30)]
        if far > 86:
            q.append((cx + 104 * math.cos(math.radians(a)), cy + 104 * math.sin(math.radians(a)), 6))
        roots.append((q, (11, 3.0), 0))
    limbs = [x for x in paths if x[2] <= 1] + roots
    if p.hi:
        def make(inner):
            for i, (pts, (r0, r1), order) in enumerate(limbs):
                line = curve(pts, 40)
                inner.tube([tuple(q) for q in line], list(np.linspace(1, 0, 8) ** 0.8 * (r0 - r1) + r1), 18, "Wood", 0.05, 16, 90 if order == 0 else 30, seed=i + 1)
        p.fused(make, 1.7, "Wood", 2, 0.95, lambda V: 0.55 * sm(0.0, 0.5, pn(V, 26, 3)) * sm(180, 60, V[:, 2]), 0.4, 0.0, bend=None)
        V = p.V[-1]                                            # bark: long furrows that wind with the trunk
        a = np.arctan2(V[:, 1] - cy, V[:, 0] - cx)
        mid = np.array([curve(limbs[0][0], 40)[min(39, max(0, int((z - 22) / 192 * 39)))][:] for z in V[:, 2]])
        d = V - mid
        d[:, 2] = 0
        near = np.linalg.norm(d, axis=1)
        body = sm(34, 24, near) * sm(18, 40, V[:, 2])
        a = np.arctan2(d[:, 1], d[:, 0]) + V[:, 2] * 0.011
        wind = 0.5 * pn(np.stack([np.cos(a) * 9, np.sin(a) * 9, V[:, 2] * 0.22], -1), 6.0, 4)
        ridge = np.abs(np.sin(a * 6.5 + wind * 3.0))            # 0 in a furrow
        cross = sm(0.10, 0.0, np.abs(pn(np.stack([np.cos(a) * 14, np.sin(a) * 14, V[:, 2] * 0.55], -1), 5.0, 9)))
        V += d / np.maximum(near, 1e-3)[:, None] * (body * (1.3 - 3.4 * (1 - ridge) ** 2.2 - 0.9 * cross * ridge))[:, None]
    else:
        for pts, (r0, r1), order in limbs:
            kc.Kit.sweep(p.k, curve(pts, 7 if order == 0 and r0 > 12 else 5), [r0, r1], 9 if r0 > 20 else 6, mat="Wood", ang=80)
    # The bench round it, its lamp, small things that grow at its foot.
    for i in range(5):
        a = -160 + 32 * i
        q0, q1 = polar(120, a - 15), polar(120, a + 15)
        c = V3((cx, cy, 0))
        for dr in (-9, 4):
            p.timber(c + V3(polar(120 + dr, a - 15.5, 38)), c + V3(polar(120 + dr, a + 15.5, 38)), 12, 4.4, res=0.8)
        for b in (-13, 13):
            p.timber(c + V3(polar(118, a + b, 0)), c + V3(polar(118, a + b, 36)), 14, 6, up=polar(1, a + b))
    p.block((60, 220, 60), (cx - 116, cy - 40, 30))
    branch = V3((cx + 78, cy - 74, 208))
    p.k.sweep(curve([branch + V3((0, 0, 40)), branch + V3((0, 0, 20)), branch], 6), 0.9, 6 if p.hi else 4, mat="Linen")
    p.lantern((branch.x, branch.y, branch.z - 34), 14, 38, light=1.6)
    p.socket("Lamp", (branch.x, branch.y, branch.z - 34))
    fern(p, (cx + 58, cy + 30, 28), 34, 13)
    fern(p, (cx - 26, cy - 56, 28), 30, 11)
    lampbloom(p, (cx + 26, cy + 58, 27), 24, 4, "Linen")
    lampbloom(p, (cx - 58, cy - 12, 27), 22, 4, "Linen", seed=3)
    p.rosette((cx + 60, cy - 30, 28), 12, 22, "round", "Moss", (10, 50))
    for i in range(9):                                          # mushrooms with a faint light
        a, q = rng.uniform(0, 360), rng.uniform(34, 70)
        x, y, r = cx + q * math.cos(math.radians(a)), cy + q * math.sin(math.radians(a)), rng.uniform(2.6, 5)
        p.k.lathe([(r * 0.3, 0), (r * 0.26, r * 1.8), (r, r * 1.7), (r * 0.8, r * 2.3), (0, r * 2.7)], 12 if p.hi else 6, (x, y, 27), mat="Shell" if i % 3 else "Teal", sh=1.0)
    p.timber((-30, 262, 3), (-30, 300, 3), 40, 5)               # the step over from the garden raft
    p.timber((20, 262, 3.4), (20, 300, 3), 44, 5)
    p.timber((68, 262, 3), (68, 300, 3.4), 40, 5)
    p.grow = lambda V: np.clip(0.9 * sm(24, -20, V[:, 2]) * sm(R - 60, R, np.hypot(V[:, 0] - cx, V[:, 1] - cy)) + 0.35 * sm(0.1, 0.6, pn(V, 40, 3)) * sm(120, 40, V[:, 2]), 0, 1)


def Garden3_Crown(p):
    cx, cy = TREE
    paths, tips = tree_paths()
    for i, (pts, (r0, r1), order) in enumerate(paths):
        if order > 1:
            if p.hi:
                p.tube([tuple(q) for q in curve(pts, 16)], [r0, r1], 9, "Wood", 0.12, 6, seed=i + 1)
            elif order == 2:
                kc.Kit.sweep(p.k, curve(pts, 3), [r0 * 1.2, r1], 3, mat="Wood")
    rng = random.Random(12)
    sets = {"Kelp": [], "Moss": []}
    lit = []
    for n, (at, w) in enumerate(tips):
        for j in range(12):
            d = V3((rng.gauss(0, 1), rng.gauss(0, 1), rng.gauss(0.45, 0.7))).normalized()
            q = V3(at) + d * rng.uniform(4, 30)
            m = frame(q, q + (d + V3((0, 0, -0.25))).normalized(), V3((d.x * 0.4, d.y * 0.4, 1)))
            m.translation = q
            sets["Moss" if (n + j) % 4 == 0 else "Kelp"].append(m @ SC(rng.uniform(15, 25)))
        if n % 6 == 0:
            lit.append(V3(at) + V3((rng.uniform(-8, 8), rng.uniform(-8, 8), -8)))
    for mat, frames in sets.items():
        p.leaves(frames, "oval", mat, (0.55, 1.35), thin=4)
    for q in lit:                                               # fruit like small lamps
        p.k.sweep([q + V3((0, 0, 14)), q + V3((0, 0, 4))], 0.5, 5 if p.hi else 3, mat="Wood")
        p.k.ball((7, 7, 9), tuple(q), 12 if p.hi else 6, 8 if p.hi else 4, mat="Amber", sh=0.85)
    for q in lit[::4]:
        p.lights.append(((round(q.x, 1), round(q.y, 1), round(q.z, 1)), 0.3))


# ---------------------------------------------------------------- Kennel

def paw(p, M, s, mat="Linen", sh=1.2):
    """A paw, as a child would paint it."""
    p.k.plate([(x * s, y * s) for x, y in ((-0.5, -0.45), (0.0, -0.32), (0.5, -0.45), (0.62, -0.1), (0.30, 0.22), (0, 0.34), (-0.30, 0.22), (-0.62, -0.1))], 0.7, M=M, c=0.2, mat=mat, sh=sh)
    for x, y in ((-0.72, 0.36), (-0.27, 0.74), (0.27, 0.74), (0.72, 0.36)):
        p.k.lathe([(0.20 * s, -0.35), (0.20 * s, 0.35), (0, 0.5)], 14 if p.hi else 6, M=M @ T(x * s, y * s, 0) @ SC(0.85, 1.2, 1), mat=mat, sh=sh)


def bowl(p, x, y, r, fill, mat="Brass", z=0.0):
    p.urn([(0, 0), (r * 0.85, 0), (r, r * 0.12), (r * 0.86, r * 0.52), (r * 0.93, r * 0.6), (r * 0.80, r * 0.56), (r * 0.72, r * 0.36), (0, r * 0.36)], T(x, y, z), mat, 44, None, 1.0, low=10)
    if fill == "Water":
        p.k.lathe([(r * 0.78, 0), (0, 0)], 20 if p.hi else 8, (x, y, z + r * 0.44), mat="Water")
    elif fill:
        rng = random.Random(f"{x}{y}")
        for i in range(16 if p.hi else 5):
            q = polar(r * 0.55 * math.sqrt(rng.random()), rng.uniform(0, 360))
            p.k.ball((r * 0.30, r * 0.24, r * 0.2), (x + q[0], y + q[1], z + r * 0.46 + rng.uniform(0, r * 0.12)), 8 if p.hi else 5, 6 if p.hi else 3, mat=fill, sh=rng.uniform(0.7, 1.1))


def bone(p, M, s=10.0):
    p.k.sweep([M @ V3((x * s, 0, 0)) for x in (-1, 0, 1)], [s * 0.17, s * 0.12, s * 0.17], 9 if p.hi else 5, mat="Bone")
    for x in (-1, 1):
        for y in (-1, 1):
            p.k.ball(s * 0.46, tuple(M @ V3((x * s * 1.05, y * s * 0.18, 0))), 10 if p.hi else 6, 7 if p.hi else 4, mat="Bone")


def tufts(p, spots, size=13.0, count=9, mat="Moss", kind="long"):
    for x, y, z in spots:
        p.rosette((x, y, z), count, size, kind, mat, (28, 84), thin=2)


def cushion(p, x, y, z, w, d, h, turn, mat="Cloth", seed=1.0, hollow=0.3):
    """A stuffed cushion with a seam and a hollow where somebody always lies."""
    m = T(x, y, z) @ RZ(turn)

    def skin(u, v):
        a, b = u * TAU, v
        q = (abs(math.cos(a)) ** 4 + abs(math.sin(a)) ** 4) ** -0.25
        r = math.sin(math.pi * b) ** 0.55 * q
        zz = -math.cos(math.pi * b)
        zz = zz * h / 2 * (1 - hollow * math.exp(-(r * 1.7) ** 2) * (zz > 0)) + h / 2
        k = 1 + 0.035 * math.sin(a * 9 + seed) * (1 - abs(b - 0.5) * 2)
        return (r * k * math.cos(a) * w / 2, r * k * math.sin(a) * d / 2, zz + 0.5 * wob((u * 9, v * 9, seed), 1.1, seed))
    p.k.sheet(skin, 34 if p.hi else 9, 16 if p.hi else 5, t=0.7, wrap=True, M=m, mat=mat)
    if p.hi:
        pts = [m @ V3((*(V3(skin(i / 48, 0.5)).to_2d() * 1.01), h / 2)) for i in range(49)]
        p.rope(pts, 0.8)
        for sx in (-1, 1):
            for sy in (-1, 1):
                p.k.ball(2.6, tuple(m @ V3((sx * w * 0.46, sy * d * 0.46, h / 2))), 8, 6, mat="Linen")


def hull_points(half, long_, high, bow=1.0, keel=0.0):
    """An upturned boat: u from gunwale over the keel to gunwale, v from stern to bow."""
    def fn(U, W):
        t = W * 2 - 1
        full = np.where(t > 0, np.maximum(0, 1 - np.abs(t) ** 2.7) ** 0.72, 1 - 0.30 * np.abs(t) ** 2.2)
        a = (U * 2 - 1) * np.pi / 2
        x = half * full * np.sin(a) * (1 + 0.05 * np.cos(a * 2))
        z = high * (0.70 + 0.30 * full) * np.maximum(np.cos(a), 0) ** 0.78 - keel * np.maximum(t, 0) ** 3
        return np.stack([x, t * long_ / 2, z], -1)
    return fn


def Kennel1(p):
    raft(p, -320, 320, -280, 280, "x", 5, 1.3)
    # Hurdles round it, with a way in at the front (the gate hangs there) and one on the left, where the run comes later.
    for a, b in (((-306, -268), (306, -268)), ((-306, -262), (-306, 262)), ((306, -262), (306, -62)), ((306, 62), (306, 262)), ((-306, 268), (-98, 268)), ((62, 268), (306, 268))):
        n = max(1, round(math.dist(a, b) / 210))
        for i in range(n):
            q = lambda t: (lerp(a[0], b[0], t), lerp(a[1], b[1], t))
            p.wattle(q(i / n), q((i + 1) / n), 58)
        c = q(0.5)
        p.block((abs(b[0] - a[0]) + 12, abs(b[1] - a[1]) + 12, 100), (c[0], c[1], 50))
    for x, y in ((306, -62), (306, 62)):                        # gate posts, with floats as knobs
        p.pole((x, y, -12), (x, y, 118), 7.5, cover=0.2)
        p.lash(T(x, y, 84), 7.4, 5, 1.7)
        p.k.ball(17, (x, y, 124), 18 if p.hi else 8, 12 if p.hi else 6, mat="Shell")
        p.k.torus(8.7, 1.0, (x, y, 124), 18 if p.hi else 8, 5, mat="Linen")
    p.timber((306, -84, 156), (306, 84, 156), 26, 5, up=(1, 0, 0), bow=0)      # the board over the gate
    for y in (-62, 62):
        p.pole((306, y, 110), (306, y, 176), 4.4, head=True)
        p.lash(T(306, y, 158), 5.5, 3, 1.5)
    for y in (-46, 0, 46):
        paw(p, T(309.4, y, 156) @ RX(12 if y else -8) @ RY(90) @ RZ(90), 8.5)
    p.socket("Gate", (306, -54, 0))
    # The shelter: a boat, keel up, on short posts; higher at the front.
    M = T(-176, 0, 74) @ RY(-9)
    fn = hull_points(122, 430, 104)
    p.strakes(fn, 13, 74, 3.2, low=(1, 9), M=M, shade=(0.70, 1.0))
    keel = [M @ V3(fn(np.array(0.5), np.array(v)).tolist()) + V3((0, 0, 4)) for v in np.linspace(0.01, 0.985, 22)]
    p.k.sweep(keel[:: 1 if p.hi else 4], 1.0, section=[(-6, -5), (6, -5), (4.4, 7), (-4.4, 7)], up=(1, 0, 0), mat="Wood", sh=0.9)
    p.k.sweep(curve([keel[-1], keel[-1] + V3((0, 12, -12)), M @ V3((0, 224, 4))], 9), 1.0, section=[(-6, -5), (6, -5), (4.4, 7), (-4.4, 7)], up=(1, 0, 0), mat="Wood", sh=0.9)
    for s in (0, 1):                                            # gunwales
        rim = [M @ V3(fn(np.array(float(s)), np.array(v)).tolist()) for v in np.linspace(0.0, 0.99, 26)]
        p.k.sweep(rim[:: 1 if p.hi else 4], 1.0, section=[(-3.4, -4), (3.4, -4), (3.4, 4), (-3.4, 4)], up=(0, 0, 1), mat="Wood", sh=1.0)
    def shell(u, v, out):                                       # a place on the hull, a little outside it
        c, e = V3(fn(np.array(u), np.array(v)).tolist()), 1e-3
        n = (V3(fn(np.array(u + e), np.array(v)).tolist()) - V3(fn(np.array(u - e), np.array(v)).tolist())).cross(V3(fn(np.array(u), np.array(v + e)).tolist()) - V3(fn(np.array(u), np.array(v - e)).tolist())).normalized()
        n = n if n.z > 0 else -n
        return M @ (c + n * out), M.to_3x3() @ n
    for a, b in ((0.085, 0.135), (0.865, 0.915)):               # what is left of her paint: a pale stripe on either side
        p.k.sheet(lambda u, v, a=a, b=b: shell(lerp(a, b, u), lerp(0.01, 0.95, v), 4.6 - 0.5 * math.sin(v * 31))[0], 3 if p.hi else 1, 60 if p.hi else 9, t=0.8, mat="Linen", sh=1.05)
    c, n = shell(0.76, 0.42, 5.0)                               # and a new coat of arms
    paw(p, frame(c, c + V3((0, 1, 0)), n), 24, "Linen", 1.25)
    q = [M @ V3(fn(np.array(u), np.array(0.004)).tolist()) for u in np.linspace(0, 1, 15 if p.hi else 7)]          # its stern, closed with boards
    for i in range(6):
        t = (i + 0.5) / 6
        z1 = [c for c in q]
        y = q[0].y + 3
        x = lerp(q[0].x, q[-1].x, t)
        top = min((c for c in q), key=lambda c: abs(c.x - x)).z
        foot = lerp(q[0].z, q[-1].z, t)
        p.timber((x, y, foot), (x, y, top - 2), abs(q[-1].x - q[0].x) / 6 - 1, 3, up=(0, 1, 0))
    for v in (0.24, 0.5, 0.76):                                  # patches: tin, sailcloth
        c = M @ V3(fn(np.array(0.30 if v != 0.5 else 0.68), np.array(v)).tolist())
        n = (c - M @ V3((0, fn(np.array(0.5), np.array(v)).tolist()[1], 10))).normalized()
        m = aim(n, c + n * 1.4) @ RZ(14)
        p.k.box((34, 28, 1.0), M=m, c=0.3, mat="Rust" if v != 0.5 else "Linen", sh=0.9)
        for sx in (-1, 0, 1):
            for sy in (-1, 1):
                p.nail(m @ V3((sx * 14, sy * 11, 0.5)), n, 1.4)
    for y in (-190, -64, 64, 176):
        p.pole((-72 if abs(y) < 100 else -96, y, -10), (-72 if abs(y) < 100 else -96, y, 92), 6.4, cover=0.2)
        p.lash(T(-72 if abs(y) < 100 else -96, y, 80), 6.2, 4, 1.7)
        p.pole((-284 if abs(y) < 100 else -262, y, -10), (-284 if abs(y) < 100 else -262, y, 60), 6, cover=0.2)
    for i in range(3):                                           # low boards behind
        p.timber((-288, -186, 10 + 18 * i), (-288, 176, 10 + 18 * i), 17, 3, up=(1, 0, 0))
    p.block((210, 400, 170), (-190, 0, 85))
    # Straw, blankets, a basket for the cats.
    heap = lambda x, y: 2 + 17 * max(0.0, 1 - ((x + 176) / 100) ** 2 * 0.9 - (y / 190) ** 4)
    p.mound(-172, 0, 0, 108, 186, 18, "Linen", 0.62, 2.4, 3)
    p.straw(-166, 0, 2, 122, 196, 1500, lift=18, sh=None) if False else p.straw(-166, 0, 2, 122, 196, 1500, lift=18)
    p.straw(-20, 20, 0.6, 80, 170, 170, seed=2, lift=0.5)
    cushion(p, -110, -96, 16, 74, 62, 18, 12, "Cloth", 1)
    cushion(p, -104, 88, 15, 66, 78, 17, -9, "Leather", 2)
    for i in range(9 if p.hi else 3):                            # a wicker basket
        f = i / (8 if p.hi else 2)
        p.k.torus(25 + 3 * f, 2.0 if p.hi else 4, (-94, -4, 15 + 15 * f), 26 if p.hi else 9, 7 if p.hi else 4, mat="Wood", sh=0.9 + 0.15 * (i % 2))
    cushion(p, -94, -4, 16, 44, 44, 10, 20, "Linen", 4, 0.4)
    # Bowls, a bone, a float to play with, a name slate.
    bowl(p, 50, -190, 19, "Water")
    bowl(p, 98, -204, 15, "Shell", "Slate")
    bone(p, T(74, -110, 2.6) @ RZ(35), 10)
    p.k.ball(20, (150, 96, 10), 20 if p.hi else 8, 14 if p.hi else 6, mat="Cloth", sh=1.2)
    for a in (0, 90):
        p.k.torus(10.2, 0.9, M=T(150, 96, 10) @ RX(a) @ RY(24), seg=20 if p.hi else 8, sides=5, mat="Linen")
    import kit_world3 as w3
    w3.cask(p.k, T(250, -216, 0) @ RZ(10), 28, 66, 14 if p.hi else 8, bung=False, hoops=(0.14, 0.5, 0.86))
    p.k.lathe([(0, 0), (22, 0)][::-1], 16 if p.hi else 8, (250, -216, 58), mat="Shell", sh=0.8)
    p.block((60, 60, 80), (250, -216, 40))
    p.pole((-60, -236, 0), (-94, -254, 150), 2.0, head=False)      # a pitchfork
    for s in (-1, 0, 1):
        p.k.sweep(curve([(-94, -254, 150), (-94 + 7 * s, -254 + 5 * s, 156), (-98 + 8 * s, -256 + 6 * s, 184)], 7), [1.1, 0.5], 6 if p.hi else 3, mat="Steel")
    sack(p, 206, -226, 0, 44, 36, 34, 30, seed=2)
    crook(p, -40, 236, 222, 50, -60)
    crook(p, 282, -236, 214, 46, 130)
    p.lantern((-58, 0, 128), 9, 24, light=0.7)
    p.grow = damp(over=0.4)


def Kennel1_Gate(p):
    """A little gate; the hinge is at 0, it closes along +Y (Unreal -Y), 108 wide."""
    for i in range(6):
        y = 9 + 18 * i
        h = 74 + 12 * math.sin(math.pi * (i + 0.5) / 6)
        p.timber((0, y, 6), (0, y, h), 15, 3.2, up=(1, 0, 0), res=0.7)
    for z in (20, 58):
        p.timber((3, 1, z), (3, 107, z), 9, 3, up=(1, 0, 0), res=0.7)
        p.k.box((1.4, 34, 5), (5.2, 16, z), c=0.4, mat="Rust")
        for y in (6, 18, 29):
            p.nail((5.8, y, z), (1, 0, 0), 1.4)
        p.k.lathe([(2.6, -6), (2.6, 6)], 12 if p.hi else 6, (3, 0, z), mat="Rust")
    p.timber((4.4, 10, 22), (4.4, 98, 56), 8, 2.6, up=(1, 0, 0), res=0.7)
    paw(p, T(-1.9, 54, 44) @ RY(-90) @ RZ(-90), 9)
    p.k.sweep(curve([(4, 100, 62), (9, 104, 64), (10, 98, 68), (5, 96, 66)], 9), 1.0, 7 if p.hi else 4, mat="Brass")
    p.block((8, 108, 100), (0, 54, 50))


def Kennel2(p):
    """The run, on a raft of its own to the left of the first: ramp, cask to run through, hoop, poles, a place to dig."""
    y0, y1 = 280, 610
    raft(p, -320, 320, y0 + 2, y1, "y", 5, 1.3)
    for a, b in (((-306, y1 - 12), (306, y1 - 12)), ((-306, y0 + 8), (-306, y1 - 14)), ((306, y0 + 8), (306, y1 - 14))):
        n = max(1, round(math.dist(a, b) / 210))
        for i in range(n):
            q = lambda t: (lerp(a[0], b[0], t), lerp(a[1], b[1], t))
            p.wattle(q(i / n), q((i + 1) / n), 58)
        c = q(0.5)
        p.block((abs(b[0] - a[0]) + 12, abs(b[1] - a[1]) + 12, 100), (c[0], c[1], 50))
    p.mound(70, y0 + 205, -2, 200, 96, 7, "Moss", 1.0, 1.6, 2, seg=90, rows=30)               # a lawn
    rng = random.Random(3)
    spots = []
    for i in range(64):
        a, q = rng.uniform(0, TAU), math.sqrt(rng.random())
        spots.append((70 + 190 * q * math.cos(a), y0 + 205 + 90 * q * math.sin(a), 4 - 5 * q ** 3))
    tufts(p, spots[:: 1 if p.hi else 3], 13, 8)
    for i, (x, y, z) in enumerate(spots[::6]):
        p.k.lathe([(0, 0), (2.8, 0.6), (3.4, 1.6), (0, 2.4)], 8 if p.hi else 5, (x + 5, y, z + 8), mat="Linen" if i % 2 else "Shell", sh=1.2)
    # Ramp over a cask.
    import kit_world3 as w3
    w3.cask(p.k, T(-196, y0 + 90, 34) @ RX(90) @ T(0, 0, -48), 34, 96, 18 if p.hi else 9, bung=False)
    for s in (-1, 1):
        q0, q1 = V3((-196 + s * 14, 0, 72)), V3((-196 + s * 132, 0, 5))
        for j in range(3):
            y = y0 + 66 + 24 * j
            p.timber((q0.x, y, q0.z), (q1.x, y, q1.z), 22.6, 4)
        for j in range(5):
            q = q0.lerp(q1, (j + 0.7) / 5.4)
            p.k.box((4, 66, 3), M=T(q.x, y0 + 90, q.z + 3) @ RY(s * 29.6), c=0.6, mat="Linen", sh=0.8)
    p.timber((-214, y0 + 66, 73), (-178, y0 + 66, 73), 24, 4)
    p.timber((-214, y0 + 90, 73), (-178, y0 + 90, 73), 24, 4)
    p.timber((-214, y0 + 114, 73), (-178, y0 + 114, 73), 24, 4)
    p.block((250, 76, 60), (-196, y0 + 90, 30))
    # A cask to run through: staves and hoops, no ends.
    m = T(96, y0 + 92, 41) @ RZ(8) @ RY(90)
    for i in range(16):
        a = 360 * i / 16
        w = TAU * 38 / 16
        f = lambda z: (m @ RZ(a)) @ V3((37 + 5 * math.cos(z / 62 * math.pi / 2), 0, z))
        p.timber(f(-62), f(62), w - 0.4, 3.2, up=(m @ RZ(a)).to_3x3() @ V3((1, 0, 0)), res=0.8, bow=4.5)
    for z in (-54, -22, 22, 54):
        rr = 37 + 5 * math.cos(z / 62 * math.pi / 2) + (2.6 if p.hi else 1.4)
        p.k.lathe([(rr, -3), (rr + 1.2, -3), (rr + 1.2, 3), (rr, 3)], 40 if p.hi else 12, M=m @ T(0, 0, z), closed=True, mat="Rust")
    for s in (-1, 1):
        for q in (-1, 1):
            p.timber((96 + 40 * s, y0 + 92 + 44 * q, 5), (96 + 40 * s, y0 + 92 + 18 * q, 9), 11, 10)
    p.straw(100, y0 + 92, 4, 50, 18, 70, lift=0.5)
    p.block((130, 84, 80), (96, y0 + 92, 40), 8)
    # A hoop to jump through and poles to run between.
    for s in (-1, 1):
        p.pole((-40, y0 + 218 + s * 42, 0), (-40, y0 + 218 + s * 42, 104), 4, cover=0.2)
        p.timber((-62, y0 + 218 + s * 42, 4), (-18, y0 + 218 + s * 42, 4), 12, 7)
        p.lash(T(-40, y0 + 218 + s * 42, 64), 4, 4, 1.5)
    p.k.torus(36, 3.2, M=T(-40, y0 + 218, 64) @ RY(90), seg=44 if p.hi else 16, sides=9 if p.hi else 5, mat="Rust")
    for i in range(10):
        q = polar(36, 36 * i)
        p.k.lathe([(3.4, -4), (4.4, -3.6), (4.4, 3.6), (3.4, 4)], 12 if p.hi else 6, M=T(-40, y0 + 218 + q[0], 64 + q[1]) @ RX(36 * i) @ RZ(0), closed=True, mat="Cloth" if i % 2 else "Linen")
    for i in range(6):
        x, y = 40 + 38 * i, y0 + 232 + (9 if i % 2 else -9)
        p.pole((x, y, -4), (x, y, 76), 2.6, seg=5)
        p.k.sheet(lambda u, v, x=x, y=y: (x + 2 + 17 * u, y + 2.4 * math.sin(u * 5 + v * 2), 72 - 13 * v - 4 * u - 5 * v * u), 6, 4, t=0.6, mat=("Cloth", "Linen", "Leather")[i % 3])
        for z in (30, 46):
            p.k.lathe([(2.9, -3), (3.1, 0), (2.9, 3)], 9 if p.hi else 5, (x, y, z), mat="Linen")
    # A box of sand with things in it, a trough, the second hut out of a cask.
    crate(p, 236, y0 + 74, 0, 104, 76, 20, 3, fill="Silt", seed=4)
    bone(p, T(222, y0 + 66, 24) @ RZ(70) @ RY(24), 9)
    p.k.ball((13, 13, 8), (252, y0 + 88, 25), 14 if p.hi else 7, 8 if p.hi else 4, mat="Shell")
    p.block((106, 78, 34), (236, y0 + 74, 17))
    m = T(-244, y0 + 246, 0) @ RZ(-24)
    for s in (-1, 1):
        p.timber(m @ V3((-46, s * 13, 14)), m @ V3((46, s * 13, 14)), 22, 4, up=m.to_3x3() @ V3((0, s, 0.35)))
        p.timber(m @ V3((s * 40, -20, 4)), m @ V3((s * 40, 20, 4)), 10, 8)
        p.timber(m @ V3((s * 44, -14, 15)), m @ V3((s * 44, 14, 15)), 20, 4, up=m.to_3x3() @ V3((1, 0, 0)))
    p.k.box((84, 25, 2), M=m @ T(0, 0, 17), c=0, mat="Water")
    p.block((100, 40, 50), (-244, y0 + 246, 25), -24)
    p.timber((-90, y0 - 16, 2.4), (-90, y0 + 24, 2.4), 40, 4)
    p.timber((-46, y0 - 16, 2.8), (-46, y0 + 24, 2.6), 42, 4)
    p.timber((0, y0 - 16, 2.2), (0, y0 + 24, 2.6), 42, 4)
    p.timber((44, y0 - 16, 2.6), (44, y0 + 24, 2.4), 40, 4)
    # Lamps on a line along the outer fence.
    line = lambda x: 176 - 30 * (1 - (x / 300) ** 2)
    for x in (-300, 300):
        p.pole((x, y1 - 14, -8), (x, y1 - 14, 184), 6, cover=0.2)
        p.lash(T(x, y1 - 14, 172), 5.6, 4, 1.6)
    p.rope([(300 * (i / 8 - 1), y1 - 14, line(300 * (i / 8 - 1))) for i in range(17)], 1.5)
    for i, x in enumerate((-200, -70, 70, 200)):
        p.lantern((x, y1 - 14, line(x) - 28), 10 + (i % 2) * 2, 25 + 4 * (i % 2), hang=2, light=0.7)
    p.grow = damp(over=0.4)


ROOST = (-250.0, -196.0)


def Kennel3(p):
    """The roost: a tall pile behind the shelter with an eight-sided house for gulls, perches, a ladder and a lamp."""
    x, y = ROOST
    for a, dx, dy in ((0, 0, 0),):
        p.pole((x, y, -20), (x, y, 372), 14, cover=0.15, taper=0.86, head=False)
    for a in (45, 135, 225, 315):                               # legs that hold it
        q = polar(56, a)
        p.pole((x + q[0] * 0.92, y + q[1] * 0.92, -6), (x + q[0] * 0.12, y + q[1] * 0.12, 178), 6.4, cover=0.25)
        p.timber((x + q[0] * 0.5, y + q[1] * 0.5, 84), (x + q[0] * 0.1, y + q[1] * 0.1, 84), 8, 7)
    for z, n in ((168, 5), (70, 4), (300, 4)):
        p.lash(T(x, y, z), 14, n, 2.1)
    R, z0, z1 = 62.0, 336.0, 432.0
    for i in range(8):                                          # floor, struts, walls with arched doors
        a = 45 * i + 22.5
        c, d = V3(polar(R, a - 22.5)), V3(polar(R, a + 22.5))
        o = V3((x, y, 0))
        p.timber(o + V3(polar(10, a, z0)), o + V3(polar(R + 26, a, z0)), 26, 5)
        p.pole(o + V3(polar(12, a - 22.5, z0 - 62)), o + V3(polar(R + 12, a - 22.5, z0 - 4)), 3.4, head=False, seg=5)
        p.timber(o + c + V3((0, 0, z0)), o + c + V3((0, 0, z1)), 9, 9, up=polar(1, a - 22.5))
        mid = o + (c + d) / 2
        side = (d - c).normalized()
        out = V3(polar(1, a))
        w = (d - c).length
        for s in (-1, 1):                                       # boards beside the door
            p.timber(mid + side * s * (w / 2 - 8) + V3((0, 0, z0 + 3)), mid + side * s * (w / 2 - 8) + V3((0, 0, z1 - 4)), 13, 3.4, up=out)
        for j in range(3):                                      # above it
            p.timber(mid - side * w * 0.42 + V3((0, 0, z1 - 9 - 11 * j)), mid + side * w * 0.42 + V3((0, 0, z1 - 9 - 11 * j)), 10.4, 3.2, up=out)
        p.k.sweep([mid + out * 2.4 + side * 13 * math.cos(math.pi * t / 8) + V3((0, 0, z0 + 40 + 13 * math.sin(math.pi * t / 8))) for t in range(9)], 1.9, 7 if p.hi else 4, mat="Brass")
        p.k.box((3, w * 0.9, z1 - z0 - 6), M=T(*(mid - out * 9)) @ RZ(a) @ T(0, 0, (z0 + z1) / 2), c=0, mat="Slate", sh=0.12)
        if i % 2 == 0:                                          # a perch with straw behind it
            p.pole(mid + out * 2 + V3((0, 0, z0 + 14)), mid + out * 30 + V3((0, 0, z0 + 17)), 2.0, seg=5)
            q = mid - out * 2
            p.straw(q.x, q.y, z0 + 5, 13, 13, 60, seed=i, long_=(8, 17), lift=6)
    def tier(rr, zz, up, count, seed, wide=1.0):                # shingles
        n = count
        for i in range(n):
            a = 360 * (i + 0.5 * (seed % 2)) / n
            q0, q1 = V3(polar(rr, a, zz)), V3(polar(rr - 25, a, zz + up))
            o = V3((x, y, 0))
            p.timber(o + q0, o + q1, TAU * rr / n * 0.98 * wide, 2.6, up=V3(polar(up / 25, a, 1.0)), mat="Slate", shade=random.Random(i * 7 + seed).uniform(0.72, 1.1), res=0.9, split=0, seed=seed)
    if p.hi:
        for j in range(5):
            tier(R + 28 - 17 * j, z1 - 4 + 16.5 * j, 25, 26 - 4 * j, j)
    p.k.lathe([(R + 24, z1 - 7), (8, z1 + 76), (0, z1 + 77)] if p.hi else [(R + 28, z1 - 6), (8, z1 + 80), (0, z1 + 81)], 26 if p.hi else 16, (x, y, 0), mat="Slate", sh=0.6 if p.hi else 0.9)
    p.k.lathe([(12, 0), (13, 2), (7, 7), (9, 13), (10, 18), (5, 24), (2, 28), (1.2, 46), (0, 47)], 18 if p.hi else 8, (x, y, z1 + 74), mat="Brass")
    m = T(x, y, z1 + 112) @ RZ(35)                              # a gull as a wind vane
    p.k.plate([(26, 2), (18, 6), (8, 5), (2, 9), (-6, 21), (-9, 20), (-5, 8), (-12, 4), (-25, 5), (-26, 1), (-10, -3), (8, -3), (18, 0)], 1.6, M=m @ RX(90), c=0.4, mat="Brass")
    # Lower perches with a nest, ladder, lamp, a basket on a line that carries what was found.
    for z, a in ((214, 20), (252, 110)):
        q = V3(polar(62, a))
        p.pole((x - q.x, y - q.y, z), (x + q.x, y + q.y, z), 4.2)
        p.lash(T(x, y, z), 13, 2, 1.8)
    q = V3((x, y, 0)) + V3(polar(50, 20, 219))
    for i in range(3 if p.hi else 1):
        p.k.torus(15 + 1.4 * i, 4.4, (q.x, q.y, 219 + 4 * i), 20 if p.hi else 9, 7 if p.hi else 4, mat="Linen", sh=0.55)
    p.straw(q.x, q.y, 219, 18, 18, 150, seed=5, long_=(12, 24), lift=8)
    for a in (0, 130, 240):
        w = polar(5, a)
        p.k.ball((7, 7, 9.4), (q.x + w[0], q.y + w[1], 226), 12 if p.hi else 6, 9 if p.hi else 4, mat="Shell", sh=1.2)
    foot, top = V3((x + 96, y + 6, 0)), V3((x + 58, y + 6, z0 + 6))
    for s in (-1, 1):
        p.pole(foot + V3((0, s * 17, 0)), top + V3((0, s * 15, 10)), 3.6)
    for i in range(12):
        c = foot.lerp(top, (i + 0.8) / 12.4)
        p.pole(c + V3((0, -19, 0)), c + V3((0, 19, 0)), 2.4, seg=5)
    p.lantern((x + 96, y - 34, z0 - 40), 14, 36, hang=12, light=1.3)
    p.pole((x + 20, y - 34, z0 + 14), (x + 100, y - 34, z0 + 18), 3.2, seg=6)
    b = V3((x + 36, y + 92, 150))
    p.pole((x + 14, y + 20, z0 + 2), (x + 38, y + 96, z0 + 4), 3.2, seg=6)
    p.rope([(b.x, b.y, z0 + 2), (b.x, b.y, 240), (b.x, b.y, 186)], 1.3)
    p.urn([(0, 0), (15, 0), (19, 4), (22, 24), (24, 27), (21, 27), (18, 8), (0, 6)], T(b.x, b.y, 142), "Wood", 48, lambda a, z: 1.2 * np.sign(np.sin(a * 14) * np.sin(z * 0.9)), low=9)
    for i in range(3):
        w = polar(20, 120 * i, 168)
        p.bar(b + V3((w[0], w[1], 18)), b + V3((0, 0, 40)), 0.8, "Linen")
    p.k.ball((13, 9, 9), (b.x + 4, b.y, 166), 12 if p.hi else 6, 8 if p.hi else 4, mat="Brass")
    p.k.ball((10, 10, 10), (b.x - 7, b.y + 5, 167), 12 if p.hi else 6, 8 if p.hi else 4, mat="Teal", sh=0.6)
    p.socket("Find", (b.x, b.y, 170))
    p.socket("Gull_1", (x + 58, y + 21, 219))
    p.socket("Gull_2", tuple(V3((x, y, 0)) + V3(polar(56, 110, 257))), 110)
    p.socket("Gull_3", (x, y, z1 + 124))
    p.block((40, 40, 300), (x, y, 150))
    p.grow = lambda V: np.clip(0.8 * sm(60, 0, V[:, 2]) + 0.4 * sm(0.1, 0.6, pn(V, 46, 5)), 0, 1)


# ---------------------------------------------------------------- Dock

def moored(half, long_, sheer=74.0):
    """An upright boat: u from one gunwale under the keel to the other, v from stern to bow."""
    def fn(U, W):
        t = W * 2 - 1
        w = half * np.where(t > 0, np.maximum(0, 1 - np.abs(t) ** 2.6) ** 0.8, 1 - 0.34 * np.abs(t) ** 2.4)
        top = sheer + 34 * np.maximum(0, t) ** 2.4 + 14 * np.maximum(0, -t) ** 2
        keel = 26 * np.maximum(0, t) ** 5
        a = (U * 2 - 1) * np.pi / 2
        return np.stack([t * long_ / 2 + 8 * np.maximum(0, t) ** 3 * np.abs(U * 2 - 1), w * np.sign(a) * np.abs(np.sin(a)) ** 0.8, keel + (top - keel) * np.maximum(0, 1 - np.cos(a)) ** 1.05], -1)
    return fn


def at_of(fn, u, v):
    return V3(fn(np.array(float(u)), np.array(float(v))).tolist())


def bollard(p, x, y, r=11.0, h=44.0):
    p.urn([(0, 0), (r * 1.5, 0), (r * 1.5, 3), (r, 6), (r * 0.94, h * 0.6), (r * 1.05, h * 0.72), (r * 1.35, h * 0.80), (r * 1.35, h * 0.92), (r * 1.0, h), (0, h)], T(x, y, 0), "Rust", 48, None, 1.0, dents=0.5, low=10)
    p.lash(T(x, y, h * 0.36), r * 0.98, 4, 2.3)
    p.block((r * 2.4, r * 2.4, 60), (x, y, 30))


def Dock1(p):
    x0, x1, w = -380, 340, 126
    raft(p, x0, x1, -w, w, "y", 4, 1.2, floats=False)
    for x in (-352, -200, -48, 104, 256):                       # piles on both sides, wrapped and mossy
        for s in (-1, 1):
            tall = 74 if (x, s) not in ((-352, 1), (256, -1)) else 30
            a, b = V3((x, s * (w + 9), -60)), V3((x + 3 * s, s * (w + 11), tall))
            p.pole(a, b, 13, head=True)
            p.lash(aim(b - a, a.lerp(b, 0.72)), 12.8, 5, 2.4)
            p.block((28, 28, 110), (x, s * (w + 10), 40))
    for s in (-1, 1):                                           # long beams along the sides, slack ropes between the piles
        p.timber((x0 + 6, s * (w + 1), -13), (x1 - 6, s * (w + 1), -13), 15, 12, res=1.3)
        for a, b in ((-352, -200), (-200, -48), (104, 256)) if s > 0 else ((-352, -200), (-48, 104)):
            p.slack((a, s * (w + 2), 52), (b, s * (w + 2), 52), 13, 2.4)
    p.sockets["Boat"] = ((-40.0, 216.0, -34.0), 0.0)
    p.sockets["Arm"] = ((-120.0, -258.0, 0.0), 0.0)
    p.sockets["Lens"] = ((-510.0, 0.0, 556.0), 0.0)
    bollard(p, -120, 100)
    bollard(p, 60, 100)
    p.slack((60, 104, 20), (96, 170, 34), 8, 2.2)
    p.slack((-120, 104, 20), (-182, 168, 32), 8, 2.2)
    for i in range(6):                                          # steps down to the boat
        p.timber((-60, w + 4 + 1.0 * i, -8 - 11 * i), (4, w + 4 + 1.0 * i, -8 - 11 * i), 12, 4)
    for x in (-62, 6):
        p.pole((x, w + 4, 34), (x, w + 12, -72), 3.6)
    p.coil(-286, 66, 0, 24, 3.0, 5)
    p.coil(196, -84, 0, 19, 2.6, 4)
    # Crab pots, a heap of net with floats, oars.
    for i, (x, y, z, t) in enumerate(((-230, -78, 0, 8), (-178, -86, 0, -6), (-206, -82, 34, 22))):
        m = T(x, y, z) @ RZ(t)
        p.k.box((46, 34, 3), M=m @ T(0, 0, 1.5), c=0.4, mat="Wood")
        for sx in (-1, 0, 1):
            arch = [m @ V3((sx * 21, 16 * math.cos(math.pi * j / 10), 3 + 29 * math.sin(math.pi * j / 10) ** 0.7)) for j in range(11)]
            p.k.sweep(arch[:: 1 if p.hi else 2], 1.6, 7 if p.hi else 4, mat="Wood")
        if p.hi:
            for j in range(11):
                a = math.pi * (j + 0.5) / 11
                p.bar(m @ V3((-21, 16 * math.cos(a), 3 + 29 * math.sin(a) ** 0.7)), m @ V3((21, 16 * math.cos(a), 3 + 29 * math.sin(a) ** 0.7)), 0.7, "Linen", 0.7)
            for j in range(9):
                x_ = -19 + 4.8 * j
                p.k.sweep([m @ V3((x_, 15.4 * math.cos(math.pi * q / 10), 3 + 28.4 * math.sin(math.pi * q / 10) ** 0.7)) for q in range(11)], 0.6, 5, mat="Linen", sh=0.7)
        else:
            p.k.sheet(lambda u, v, m=m: m @ V3((lerp(-20, 20, v), 15 * math.cos(math.pi * u), 3 + 28 * math.sin(math.pi * u) ** 0.7)), 6, 1, t=0.6, mat="Linen", sh=0.5)
    p.block((110, 50, 70), (-204, -82, 35))
    heap = lambda x, y: 30 * max(0.0, 1 - ((x - 60) / 62) ** 2 - ((y + 74) / 44) ** 2) ** 0.6
    p.mound(60, -74, -2, 62, 44, 30, "Linen", 0.45, 3.5, 6)
    rng = random.Random(8)
    for i in range(26 if p.hi else 6):                          # cords over the net
        a = rng.uniform(0, math.pi)
        o = rng.uniform(-0.8, 0.8)
        pts = []
        for j in range(17):
            t = lerp(-1, 1, j / 16)
            x, y = t * math.cos(a) - o * math.sin(a), t * math.sin(a) + o * math.cos(a)
            q = math.hypot(x, y)
            if q < 1:
                pts.append((60 + 62 * x, -74 + 44 * y, heap(60 + 62 * x, -74 + 44 * y) + 1.0))
        if len(pts) > 3:
            p.k.sweep(pts[:: 1 if p.hi else 2], 1.1, 5 if p.hi else 3, mat="Linen", sh=rng.uniform(0.8, 1.1))
    for i in range(8):
        a, q = rng.uniform(0, TAU), rng.uniform(0.2, 0.9)
        x, y = 60 + 62 * q * math.cos(a), -74 + 44 * q * math.sin(a)
        p.k.ball(rng.uniform(13, 19), (x, y, heap(x, y) + 5), 14 if p.hi else 6, 10 if p.hi else 5, mat=("Glass", "Cloth", "Glass", "Leather")[i % 4])
    for i in range(3):                                          # oars against a pile
        p.pole((270 + 7 * i, -98 + 12 * i, 0), (262 + 5 * i, -138, 170 - 6 * i), 2.6, head=False, seg=5)
        m = frame((270 + 7 * i, -98 + 12 * i, 0), (262 + 5 * i, -138, 170 - 6 * i))
        p.k.plate([(40, -2), (52, -7), (92, -7.5), (96, 0), (92, 7.5), (52, 7), (40, 2)], 2.2, M=m, c=0.7, mat="Wood", sh=1.05)
    # A stand where fish dry.
    for x in (150, 250):
        for s in (-1, 1):
            p.pole((x + 9 * s, 96, -2), (x - 3 * s, 96, 118), 3.2, head=False, seg=5)
        p.lash(T(x, 96, 104), 5, 3, 1.6)
    p.pole((136, 96, 106), (264, 96, 106), 3.0, seg=5)
    for i in range(6):
        x = 158 + 17 * i
        m = T(x, 96, 80) @ RZ(90 + rng.uniform(-24, 24)) @ RY(90)
        p.k.sweep([m @ V3((-24, 0, 0)), m @ V3((-14, 0, 0)), m @ V3((0, 0, 0)), m @ V3((13, 0, 0)), m @ V3((21, 0, 0))], [1.2, 5.0, 6.2, 3.6, 1.0], 12 if p.hi else 6, flat=0.45, mat="Steel")
        p.k.plate([(0, -1), (9, -8), (7, 0), (9, 8), (0, 1)], 1.0, M=m @ T(20, 0, 0) @ RX(90), mat="Steel", sh=0.8)
        p.bar(m @ V3((-24, 0, 0)), (x, 96, 107), 0.5, "Linen")
    p.block((130, 20, 100), (200, 96, 50))
    crook(p, 304, 92, 238, 52, 180)
    crook(p, -340, -104, 238, 52, 60)
    p.grow = lambda V: np.clip(1.0 * sm(-6, -40, V[:, 2]) + 0.45 * sm(0.1, 0.6, pn(V * [1, 1, 0.3], 60, 3)), 0, 1)


def Dock1_Boat(p):
    """The second boat: clinker built, a furled sail on a short mast, cushions, a lamp at the stern. +X is the bow. z 0 is the keel, the waterline lies at 26."""
    L = 520
    fn = moored(88, L)
    p.strakes(fn, 14, 90, 2.8, low=(1, 10), shade=(0.72, 1.0), over=1.6)
    for s in (-1, 1):                                           # two painted stripes under the gunwale
        for u0, u1, mat in ((0.012, 0.070, "Linen"), (0.083, 0.125, "Cloth")):
            def stripe(u, v, s=s, u0=u0, u1=u1):
                q = lerp(u0, u1, u)
                c = at_of(fn, q if s < 0 else 1 - q, lerp(0.004, 0.975, v))
                return c + V3((1.0 * max(0, v - 0.8), s * 3.9, -0.6))
            p.k.sheet(stripe, 3 if p.hi else 1, 70 if p.hi else 9, t=0.8, mat=mat, sh=1.15)
    for s in (0, 1):
        rim = [at_of(fn, s, v) for v in np.linspace(0.0, 0.992, 32 if p.hi else 9)]
        p.k.sweep(rim, 1.0, section=[(-4, -4.4), (4, -4.4), (4, 3.6), (-4, 3.6)], up=(0, 0, 1), mat="Wood", sh=1.05)
        p.rope([q + V3((0, (1 if s else -1) * 4.4, -7)) for q in rim[1:-1]], 2.4)
    stem = [at_of(fn, 0.5, v) + V3((0, 0, -3)) for v in np.linspace(0.0, 0.985, 24 if p.hi else 7)]
    p.k.sweep(stem + [V3((L / 2 + 7, 0, 70)), V3((L / 2 + 14, 0, 128)), V3((L / 2 + 6, 0, 142))], 1.0, section=[(-5, -4), (5, -4), (5, 5), (-5, 5)], up=(0, 1, 0), mat="Wood", sh=0.95)
    w = at_of(fn, 1, 0.002)
    for i in range(6):                                          # transom
        z = lerp(10, w.z + 8, (i + 0.5) / 6)
        a = math.acos(max(-1, min(1, 1 - (min(z, w.z) / w.z) ** (1 / 1.05))))
        half = w.y * math.sin(a) ** 0.8 - 1
        p.timber((-L / 2 + 2, -half, z), (-L / 2 + 2, half, z), (w.z - 2) / 6 + 0.6, 4.4, up=(1, 0, 0))
    for v in np.linspace(0.08, 0.90, 11):                       # ribs, floor, seats
        pts = [at_of(fn, u, v) for u in np.linspace(0.03, 0.97, 21 if p.hi else 7)]
        mid = V3((pts[0].x, 0, 60))
        p.k.sweep([q + (mid - q).normalized() * 3.4 for q in pts], 2.6, 7 if p.hi else 3, mat="Wood", sh=0.72)
    for i in range(5):
        p.timber((-218, -36 + 18 * i, 15), (150, -36 + 18 * i, 15), 17, 3, shade=0.75)
    for x in (-170, -40, 90):
        half = abs(at_of(fn, 1, x / L + 0.5).y)
        for dx in (-9, 10):
            p.timber((x + dx, -half * 0.94, 50), (x + dx, half * 0.94, 50), 18, 4.6)
    cushion(p, -170, 0, 52, 40, 88, 10, 0, "Cloth", 1)
    cushion(p, -40, -34, 52, 38, 44, 9, 4, "Linen", 2)
    # Mast, yard, sail rolled up on it.
    p.pole((40, 0, 8), (40, 0, 300), 6.4, taper=0.7)
    p.lash(T(40, 0, 60), 6.4, 4, 1.8)
    p.lash(T(40, 0, 246), 5.4, 5, 1.8)
    a, b = V3((-96, -22, 214)), V3((150, 26, 262))
    p.pole(a, b, 4.2)
    line = lambda t: a.lerp(b, t) + V3((0, 0, -9 - 5 * math.sin(math.pi * t)))
    fat = lambda t: 9.5 * (0.45 + 0.55 * math.sin(math.pi * min(1, max(0, t))) ** 0.6)
    n = 90 if p.hi else 9
    def roll(u, v):
        c, q = line(0.05 + 0.9 * v), u * TAU
        pinch = 1 - 0.34 * math.exp(-((v * 7) % 1.0 - 0.5) ** 2 / 0.012) if p.hi else 0.9
        rr = fat(v) * pinch * (1 + 0.13 * math.sin(q * 5 + v * 40) + 0.08 * wob((u * 6, v * 30, 1), 1.0, 2) if p.hi else 1)
        return c + V3((-0.19 * rr * math.cos(q), rr * math.cos(q), rr * math.sin(q)))
    p.k.sheet(roll, 26 if p.hi else 6, 62 if p.hi else 8, t=0.8, wrap=True, mat="Linen", sh=1.05)
    for i in range(7):
        c = line(0.05 + 0.9 * (i + 0.5) / 7)
        p.k.torus(fat((i + 0.5) / 7) * 0.76, 1.1, M=T(*c) @ RZ(11) @ RY(90), seg=16 if p.hi else 6, sides=6 if p.hi else 3, mat="Leather")
    for q in ((232, 0, 112), (-240, 74, 88), (-240, -74, 88)):
        p.rope([(40, 0, 292), V3((40, 0, 292)).lerp(V3(q), 0.5) - V3((0, 0, 5)), q], 1.3)
    p.k.sheet(lambda u, v: (40 - 44 * u, 3.4 * math.sin(u * 6) * u, 298 - 20 * v * (1 - u * 0.86) - 5 * u), 12, 5, t=0.7, mat="Cloth")
    for s in (-1, 1):                                           # oars, rowlocks
        p.pole((-120, s * 54, 60), (176, s * 40, 74), 2.6, head=False, seg=5)
        p.k.plate([(-148, -2), (-138, -7), (-104, -7.5), (-98, 0), (-104, 7.5), (-138, 7), (-148, 2)], 2.2, M=frame((-120, s * 54, 60), (176, s * 40, 74)) @ T(-60, 0, 0), c=0.7, mat="Wood", sh=1.05)
        for x in (-104, 26):
            q = at_of(fn, 1 if s > 0 else 0, x / L + 0.5)
            p.k.sweep(curve([q + V3((-5, 0, 14)), q + V3((-4, 0, 6)), q + V3((0, 0, 4)), q + V3((4, 0, 6)), q + V3((5, 0, 14))], 9), 1.2, 7 if p.hi else 3, mat="Brass")
    p.k.sweep(curve([(-250, 0, 92), (-262, 0, 128), (-248, 0, 152), (-232, 0, 150)], 11), 2.2, 8 if p.hi else 4, mat="Rust")
    p.lantern((-230, 0, 122), 13, 32, light=1.0)
    p.k.sweep(curve([(218, 26, 88), (244, 0, 118), (218, -26, 88)], 9), 0.8, 5 if p.hi else 3, mat="Rust")
    p.coil(180, 0, 22, 18, 2.4, 4)
    crate(p, 126, 24, 17, 40, 34, 24, 10, fill="Shell")
    # Round eyes at the bow, as boats have them that want to find their way: a compass star on each side.
    for s in (0, 1):
        c, e = at_of(fn, 0.10 if s == 0 else 0.90, 0.86), at_of(fn, 0.10 if s == 0 else 0.90, 0.90)
        o = V3((0.25, -1 if s == 0 else 1, 0.05)).normalized()
        m = aim(o, c + o * 2.5)
        p.k.lathe([(15, -1), (15, 0.8), (13.4, 1.4), (0, 1.4)], 26 if p.hi else 10, M=m, mat="Brass")
        p.k.plate([polar(12.4 if i % 2 == 0 else 4.2, 45 * i / 1) for i in range(8)], 1.2, M=m @ T(0, 0, 1.8), c=0.3, mat="Linen", sh=1.2)
    p.grow = lambda V: np.clip(1.0 * sm(34, 14, V[:, 2]), 0, 1)
    p.block((L - 60, 150, 90), (0, 0, 45))


CRANE = (-120.0, -258.0)


def Dock2(p):
    """Beside the pier: a raft with the foot of the crane, its winch, and everything Tobit needs to go down."""
    cx, cy = CRANE
    raft(p, cx - 170, cx + 170, cy - 130, cy + 118, "x", 4, 1.2)
    p.pole((cx, cy, -20), (cx, cy, 330), 17, taper=0.86, cover=0.2)
    for a in (35, 145, 215, 325):                               # legs with iron shoes
        q = V3((cx, cy, 0)) + V3(polar(104, a))
        p.timber(q, V3((cx, cy, 128)) + V3(polar(13, a)), 17, 15, res=1.2)
        p.k.box((26, 24, 14), M=T(q.x, q.y, 5) @ RZ(a), c=2, mat="Rust")
        for d in (-7, 7):
            p.k.bolt(T(q.x, q.y, 12) @ RZ(a) @ V3((9, d, 0)), (0, 0, 1), 2.0)
    p.k.lathe([(17, 0), (30, 0), (30, 7), (24, 10), (17, 10)], 36 if p.hi else 12, (cx, cy, 124), closed=True, mat="Rust")
    p.lash(T(cx, cy, 146), 17, 5, 2.4)
    p.k.lathe([(15, 0), (18, 1), (18, 8), (9, 14), (0, 15)], 24 if p.hi else 9, (cx, cy, 326), mat="Brass")
    p.block((44, 44, 200), (cx, cy, 100))
    for a in (35, 145, 215, 325):
        q = polar(74, a)
        p.block((66, 22, 80), (cx + q[0], cy + q[1], 40), a)
    # Winch.
    wx, wy = cx + 96, cy + 48
    for s in (-1, 1):
        p.k.plate([(-26, 0), (26, 0), (9, 58), (-9, 58)], 6, M=T(wx, wy + 32 * s, 0) @ RX(90), c=1, mat="Rust")
        p.k.sweep(curve([(wx, wy + s * 40, 48), (wx, wy + s * 47, 48), (wx + 20, wy + s * 48, 66), (wx + 21, wy + s * 60, 67)], 12), 2.0, 8 if p.hi else 4, mat="Steel")
    m = T(wx, wy, 48) @ RX(90)
    p.k.lathe([(12, -29), (17, -28), (17, -25), (12, -24), (12, 24), (17, 25), (17, 28), (12, 29)], 26 if p.hi else 9, M=m, mat="Wood")
    if p.hi:
        p.rope([m @ V3(polar(14, 30 * i, -22 + 44 * i / 168)) for i in range(169)], 1.9)
    else:
        p.k.lathe([(13.5, -23), (14.5, 0), (13.5, 23)], 9, M=m, mat="Linen")
    p.k.gear(25, 26, 4, M=m @ T(0, 0, 37), mat="Rust", spokes=6)
    p.k.gear(9, 10, 4, M=T(wx + 30, wy, 60) @ RX(90) @ T(0, 0, 37), mat="Brass", spokes=0)
    p.block((60, 90, 80), (wx, wy, 40))
    p.rope([(wx - 6, wy, 61), (cx + 40, cy + 14, 200), (cx + 12, cy + 4, 318)], 1.9)
    # Air pump: two wheels, a chest, a gauge.
    ax, ay = cx - 100, cy + 62
    p.timber((ax - 36, ay, 6), (ax + 36, ay, 6), 44, 10)
    p.k.box((66, 38, 44), (ax, ay, 34), c=2.4, mat="Brass")
    for z in (15, 53):
        p.k.box((69, 41, 5), (ax, ay, z), c=1, mat="Rust")
    for dx in (-16, 16):
        p.k.lathe([(9, 0), (10, 2), (10, 26), (6, 30), (6, 34), (0, 35)], 20 if p.hi else 8, (ax + dx, ay, 55), mat="Brass")
        p.k.lathe([(2, 0), (2, 24), (0, 25)], 10 if p.hi else 5, (ax + dx, ay, 86), mat="Steel")
    p.timber((ax - 40, ay, 111), (ax + 40, ay, 113), 8, 6)
    for s in (-1, 1):
        g = T(ax + 6, ay + s * 27, 48) @ RX(90)
        p.k.torus(29, 3.0, M=g, seg=40 if p.hi else 14, sides=8 if p.hi else 4, mat="Rust")
        for i in range(5):
            p.bar(g @ V3(polar(3, 72 * i)), g @ V3(polar(28, 72 * i)), 1.7, "Rust")
        p.k.lathe([(5, -4), (5, 4)], 12 if p.hi else 6, M=g, mat="Brass")
    p.k.dial(T(ax + 34, ay, 40) @ RY(90) @ RZ(90), 9.5, 30)
    p.block((84, 70, 110), (ax, ay, 55))
    hose = [(ax - 30, ay - 22, 26), (ax - 44, ay - 40, 10), (ax - 20, ay - 62, 4)] + [(cx - 108 + (32 - i * 0.28) * math.cos(i * 0.5), cy - 46 + (32 - i * 0.28) * math.sin(i * 0.5), 4 + 5.6 * int(i / 12.6)) for i in range(4, 62)]
    if p.hi:
        p.tube([tuple(q) for q in curve(hose, 260)], 3.1, 11, "Leather", 0.02, 5, ribs=0, wear=0.3)
    else:
        kc.Kit.sweep(p.k, hose[:4], 3.4, 4, mat="Leather")
        for j in range(4):
            p.k.torus(27 - 2.4 * j, 3.6, (cx - 108, cy - 46, 4 + 5.6 * j), 12, 4, mat="Leather")
    # The suit: helmet on a stand, boots, a belt of weights, a lamp for below.
    hx, hy = cx + 74, cy - 84
    p.pole((hx, hy, -2), (hx, hy, 84), 4.4, head=False)
    p.timber((hx, hy - 32, 88), (hx, hy + 32, 88), 9, 7)
    for i in range(3):
        q = polar(22, 120 * i + 20)
        p.timber((hx + q[0], hy + q[1], 3), (hx, hy, 16), 7, 6)
    suit = lambda u, v: (hx + (8 + 5 * v + 2.0 * math.sin(u * TAU * 5 + v * 2)) * math.cos(u * TAU), hy + (24 - 6 * v + 2.6 * math.sin(u * TAU * 4 + 1 + v * 3)) * math.sin(u * TAU), 92 - 62 * v)
    p.k.sheet(suit, 40 if p.hi else 9, 18 if p.hi else 3, t=1.2, wrap=True, mat="Leather", sh=1.1)
    for s in (-1, 1):
        p.k.sweep(curve([(hx, hy + s * 24, 86), (hx + 4, hy + s * 38, 70), (hx + 6, hy + s * 40, 46)], 8), [8, 7, 5.5], 12 if p.hi else 5, mat="Leather", sh=1.05)
        p.k.lathe([(5.4, 0), (6.4, 1), (6.4, 4), (0, 5)], 14 if p.hi else 6, M=T(hx + 6, hy + s * 40, 47) @ RX(180), mat="Brass")
    helm(p, T(hx, hy, 104) @ RZ(35), 21)
    for s in (-1, 1):
        k = T(hx + 24, hy + 10 + 13 * s, 0) @ RZ(12 * s)
        p.k.box((30, 12, 6), M=k @ T(4, 0, 3), c=2, mat="Steel")
        p.k.lathe([(7, 0), (6.4, 10), (7.4, 22), (6, 22.6), (5.4, 12), (0, 12)], 16 if p.hi else 7, M=k @ T(-3, 0, 6), mat="Leather")
        p.k.ball((20, 13, 11), tuple(k @ V3((9, 0, 8))), 14 if p.hi else 7, 9 if p.hi else 4, mat="Leather")
    p.block((70, 80, 120), (hx, hy, 60))
    crate(p, cx - 10, cy - 96, 0, 66, 46, 30, -5)
    rng = random.Random(4)
    for i in range(12):                                         # what he brought up last time
        q = (cx - 10 + rng.uniform(-24, 24), cy - 96 + rng.uniform(-15, 15), 20 + rng.uniform(0, 8))
        if i % 3 == 0:
            p.k.gear(8, 10, 2.4, M=T(*q) @ RX(rng.uniform(-40, 40)) @ RY(rng.uniform(-40, 40)), mat="Brass", spokes=4)
        elif i % 3 == 1:
            p.k.ball((13, 10, 8), q, 12 if p.hi else 6, 8 if p.hi else 4, mat="Shell")
        else:
            p.k.box((12, 8, 6), M=T(*q) @ RZ(rng.uniform(0, 180)) @ RX(20), c=1, mat="Rust")
    p.block((68, 48, 50), (cx - 10, cy - 96, 25))
    crook(p, cx + 154, cy - 114, 232, 50, 130)
    for x in (cx - 60, cx, cx + 60):                             # boards over to the pier
        p.timber((x, cy + 104, 2.6), (x + 4, cy + 142, 2.8), 44, 4)
    p.grow = damp(over=0.4)


def helm(p, m, r):
    """A diver's helmet that looks along +X."""
    p.k.lathe([(r * 1.15, -r * 0.95), (r * 1.25, -r * 0.8), (r * 0.86, -r * 0.55), (r * 0.98, -r * 0.1), (r * 0.94, r * 0.4), (r * 0.62, r * 0.84), (r * 0.2, r * 1.02), (0, r * 1.04)], 32 if p.hi else 11, M=m, mat="Brass", ang=60)
    for a, q in ((0, 0.50), (80, 0.36), (-80, 0.36)):
        w = m @ RZ(a) @ T(r * 0.93, 0, 0) @ RY(90)
        p.k.lathe([(r * q * 0.82, 0), (r * q, 0), (r * q * 1.02, r * 0.16), (r * q * 0.82, r * 0.16)], 24 if p.hi else 8, M=w, closed=True, mat="Brass")
        p.k.lathe([(r * q * 0.84, r * 0.08), (0, r * 0.10)], 20 if p.hi else 8, M=w, mat="Slate", sh=0.3)
        for s in (-0.33, 0.33) if p.hi else (0,):
            p.k.box((r * 0.05, r * q * 1.7, r * 0.05), M=w @ T(r * q * s, 0, r * 0.18), c=0, mat="Brass")
        if p.hi:
            for i in range(8):
                p.nail(w @ V3(polar(r * q * 0.92, 45 * i, r * 0.17)), w.to_3x3() @ V3((0, 0, 1)), r * 0.05)


def Dock2_Arm(p):
    """The crane's arm, along +X. Pivot: foot of the mast at deck level; turn it round Z. A small diving bell hangs from the hook."""
    p.k.lathe([(19, 0), (24, 0), (24, 16), (19, 16)], 30 if p.hi else 10, (0, 0, 150), closed=True, mat="Rust")
    p.k.lathe([(17, 0), (22, 0), (22, 14), (17, 14)], 30 if p.hi else 10, (0, 0, 292), closed=True, mat="Rust")
    foot, tip = V3((24, 0, 160)), V3((306, 0, 352))
    for s in (-1, 1):
        p.timber(foot + V3((0, s * 13, 0)), tip + V3((0, s * 5, 0)), 13, 9, up=(-0.5, 0, 1), res=1.2)
    for i in range(5):
        c = foot.lerp(tip, (i + 0.6) / 5.4)
        w = lerp(13, 5, (i + 0.6) / 5.4)
        p.timber(c + V3((0, -w - 7, 5)), c + V3((0, w + 7, 5)), 9, 5)
    top = V3((0, 0, 306))
    for s in (-1, 1):
        p.rope([top + V3((8, s * 16, 0)), top.lerp(tip, 0.5) + V3((0, s * 11, -5)), tip + V3((-14, s * 6, 2))], 2.3)
    wheel = T(306, 0, 356) @ RX(90)
    p.k.lathe([(6, -3), (13, -4), (10.4, -1.4), (10.4, 1.4), (13, 4), (6, 3)], 28 if p.hi else 10, M=wheel, closed=True, mat="Brass")
    for s in (-1, 1):
        p.k.plate([(-15, -9), (15, -14), (18, 0), (12, 13), (-9, 11)], 2.6, M=wheel @ T(0, 0, 6 * s), c=0.6, mat="Rust")
        p.k.bolt(wheel @ V3((0, 0, 7.6 * s)), wheel.to_3x3() @ V3((0, 0, s)), 3)
    p.rope([(12, 2, 316), (150, 1, 352), (300, 0, 370)], 1.8)
    X = 317.0
    if p.hi:
        p.k.chain([(X, 0, 352), (X, 0, 270), (X, 0, 214)], 4.6, mat="Rust")
    else:
        p.k.box((4, 4, 140), (X, 0, 283), c=0, mat="Rust")
    p.k.sweep(curve([(X, 0, 222), (X + 9, 0, 210), (X + 8, 0, 196), (X - 4, 0, 192), (X - 9, 0, 200)], 14), [3.6, 3.2, 1.2], 9 if p.hi else 4, mat="Rust")
    p.k.torus(8, 1.8, M=T(X, 0, 190) @ RX(90), seg=20 if p.hi else 8, sides=7 if p.hi else 4, mat="Brass")
    p.urn([(42, 70), (45, 72), (46, 78), (43, 82), (44, 110), (40, 140), (30, 164), (15, 178), (9, 181), (9, 186), (0, 187)], T(X, 0, 0), "Brass", 84, lambda a, z: 0.9 * sm(0.03, 0.012, np.abs(((a / TAU * 6) % 1.0) - 0.5)) * -1 + 1.2 * sm(2.2, 1.0, np.abs(z - 124)), dents=0.6, low=14)
    p.k.lathe([(43, 72), (0, 74)], 26 if p.hi else 12, (X, 0, 0), mat="Slate", sh=0.15)
    for i in range(4):
        w = T(X, 0, 104) @ RZ(90 * i + 45) @ T(42.6, 0, 0) @ RY(90)
        p.k.lathe([(8.4, 0), (12, 0), (12, 4), (8.4, 4.6)], 22 if p.hi else 8, M=w, closed=True, mat="Rust")
        p.k.lathe([(9, 2), (0, 2.6)], 18 if p.hi else 8, M=w, mat="Amber", sh=0.9)
        for j in range(6 if p.hi else 0):
            p.nail(w @ V3(polar(10.3, 60 * j, 4.4)), w.to_3x3() @ V3((0, 0, 1)), 1.2)
    for i in range(3):                                          # shot weights on chains
        q = polar(47, 120 * i, 74)
        p.k.ball((13, 13, 15), (X + q[0], q[1], 60), 14 if p.hi else 6, 10 if p.hi else 4, mat="Rust")
        p.bar((X + q[0], q[1], 66), (X + q[0] * 0.96, q[1] * 0.96, 80), 1.2, "Rust")
    p.lights.append(((X, 0.0, 104.0), 0.5))
    p.socket("Hook", (X, 0, 190))
    p.grow = lambda V: 0.5 * sm(0.1, 0.6, pn(V, 40, 2))


MAST = (-510.0, 0.0)


def Dock3(p):
    """An eight-sided head at the pier's end and the mast light on it, with ladder, look-out, stays and signal cloths."""
    cx, cy = MAST
    R = 146.0
    o = V3((cx, cy, 0))
    for i in range(8):
        a = 45 * i
        for j in range(5):                                      # boards laid in rings
            r0 = 34 + 24 * j
            w = 23
            h = (r0 + w / 2) * math.tan(math.pi / 8)
            q = V3(polar(r0 + w / 2 - 8, a))
            t = V3(polar(1, a + 90))
            p.timber(o + q - t * (h - 1) + V3((0, 0, -3.2 - 0.5 * ((i + j) % 2))), o + q + t * (h - 1) + V3((0, 0, -3.2)), w - 1.2, 6)
        q = V3(polar(R - 4, a + 22.5))
        p.timber(o + V3(polar(12, a + 22.5, -12)), o + q + V3((0, 0, -12)), 11, 10, shade=0.62)
        tall = 70
        if i not in (7, 0) and True:
            p.pole(o + q + V3((0, 0, -60)), o + q + V3((0, 0, tall)), 11)
            p.lash(T(cx + q.x, cy + q.y, 50), 10.6, 4, 2.2)
    for i in range(0, 6):
        a, b = V3(polar(R - 6, 45 * i + 67.5 - 0, 50)), V3(polar(R - 6, 45 * i + 112.5, 50))
        if i < 5:
            p.slack(o + a, o + b, 9, 2.2)
            c = (a + b) / 2
            p.block((100, 14, 110), (cx + c.x, cy + c.y, 55), 45 * i + 180)
    p.block((230, 230, 40), (cx, cy, -20))
    p.k.lathe([(20, 0), (52, 0), (54, 5), (50, 10), (34, 16), (30, 30), (24, 34), (20, 34)], 40 if p.hi else 12, (cx, cy, 0), closed=True, mat="Slate")
    p.pole((cx, cy, -10), (cx, cy, 480), 19, taper=0.62, cover=0.1, head=False)
    p.block((70, 70, 200), (cx, cy, 100))
    for z, n in ((60, 5), (190, 5), (310, 4)):
        p.lash(T(cx, cy, z), 19 - z * 0.015, n, 2.4)
    for s in (-1, 1):                                           # ladder on the side of the pier
        p.pole((cx + 33, cy + s * 16, 4), (cx + 17, cy + s * 14, 432), 3.4)
    for i in range(17):
        z = 30 + 23.4 * i
        x = lerp(33, 17, z / 432)
        p.pole((cx + x, cy - 18, z), (cx + x, cy + 18, z), 2.2, seg=5)
    # Look-out.
    Z = 428.0
    for i in range(12):
        a = 30 * i
        p.timber(o + V3(polar(12, a, Z)), o + V3(polar(64, a, Z)), 24 if not p.hi else 26, 5)
        if i % 2 == 0:
            p.pole(o + V3(polar(13, a, Z - 60)), o + V3(polar(54, a, Z - 5)), 3.6, head=False, seg=5)
            p.pole(o + V3(polar(60, a, Z)), o + V3(polar(63, a, Z + 44)), 3.2, seg=5)
    for z, rr in ((Z + 40, 62.6), (Z + 22, 61.6)):
        p.rope([o + V3(polar(rr, 15 * i, z)) for i in range(3, 25)], 1.9)
    # The lamp house: brass foot, six bars, a cap like a bell with a star on top. The lens itself is a piece of its own.
    L = 556.0
    p.k.lathe([(12, 474), (30, 478), (44, 486), (46, 494), (40, 498), (0, 498)], 40 if p.hi else 12, (cx, cy, 0), mat="Brass")
    for i in range(6):
        a = 60 * i + 30
        p.k.sweep(curve([o + V3(polar(42, a, 496)), o + V3(polar(48, a, L)), o + V3(polar(42, a, 614))], 11), 2.4, 9 if p.hi else 4, mat="Brass")
    p.k.lathe([(48, 610), (52, 614), (50, 620), (36, 636), (20, 646), (16, 656), (18, 662), (12, 668), (5, 676), (0, 677)], 44 if p.hi else 12, (cx, cy, 0), mat="Brass", lobe=(lambda a, t: 1 + 0.02 * math.cos(12 * a)) if p.hi else None)
    st = T(cx, cy, 706) @ RZ(45) @ RX(90)
    p.k.plate([polar((24 if i % 4 == 0 else 15) if i % 2 == 0 else 5.6, 22.5 * i + 90) for i in range(16)], 2.6, M=T(cx, cy, 706) @ RZ(-45) @ RX(90), c=0.7, mat="Brass")
    p.bar((cx, cy, 674), (cx, cy, 690), 1.8)
    p.k.plate([polar((24 if i % 4 == 0 else 15) if i % 2 == 0 else 5.6, 22.5 * i + 90) for i in range(16)], 2.6, M=st, c=0.7, mat="Brass")
    p.lights.append(((cx, cy, L), 3.0))
    p.socket("Lens", (cx, cy, L))
    # Stays, and cloths on the one that runs to the pier.
    for a in (112.5, 157.5, 202.5, 247.5):
        p.rope([(cx, cy, 470), o + V3(polar(R * 0.55, a, 262)), o + V3(polar(R - 6, a, 56))], 1.7)
    line = [V3((cx, cy, 476)), V3((-460, 34, 380)), V3((-404, 72, 250)), V3((-352, 135, 82))]
    path = curve(line, 60)
    p.rope(line, 1.6)
    for i in range(9):
        q, d = path[6 + 6 * i], (path[7 + 6 * i] - path[5 + 6 * i]).normalized()
        w, h = 33, 30
        mat = ("Cloth", "Linen", "Leather", "Linen", "Cloth", "Shell")[i % 6]
        p.k.sheet(lambda u, v, q=q, d=d, i=i: q + d * w * (u - 0.5) + V3((3.4 * math.sin(u * 5 + v * 3 + i) * v, 4 * math.sin(v * 4 + u * 4 + i) * v, -h * v * ((1 - 0.75 * abs(u - 0.5) * 2) if i % 2 else 1.0) - 1)), 9 if p.hi else 3, 7 if p.hi else 2, t=0.7, mat=mat, sh=1.05)
        if i % 3 == 1:                                          # a sign sewn on
            p.k.sheet(lambda u, v, q=q, d=d, i=i: q + d * 9 * (u - 0.5) + V3((3.4 * math.sin((u * 0.35 + 0.33) * 5 + (v * 0.4 + 0.25) * 3 + i) * (v * 0.4 + 0.25), 1.0 + 4 * math.sin((v * 0.4 + 0.25) * 4 + (u * 0.35 + 0.33) * 4 + i) * (v * 0.4 + 0.25), -h * (v * 0.4 + 0.2) - 1)), 4, 4, t=0.7, mat="Cloth")
    # At its foot: a chest for oil, cans, a seat.
    p.k.box((54, 34, 30), (cx + 40, cy - 84, 15), c=2, mat="Wood")
    p.k.box((58, 38, 5), (cx + 40, cy - 84, 32), c=1.6, mat="Wood", sh=1.05)
    for x in (-18, 18):
        p.k.box((5, 39, 34), (cx + 40 + x, cy - 84, 17.4), c=0.6, mat="Rust")
    p.block((60, 40, 50), (cx + 40, cy - 84, 25))
    for x, y, q in ((-56, -74, 1.0), (-78, -48, 0.8), (-70, 60, 0.9)):
        p.k.lathe([(0, 0), (13 * q, 0), (14 * q, 2), (14 * q, 26 * q), (5 * q, 35 * q), (4 * q, 41 * q), (0, 42 * q)], 22 if p.hi else 8, (cx + x, cy + y, 0), mat="Brass" if q != 0.8 else "Rust")
        p.k.sweep(curve([(cx + x + 9 * q, cy + y, 27 * q), (cx + x + 19 * q, cy + y, 34 * q), (cx + x + 23 * q, cy + y, 46 * q)], 7), 1.6, 7 if p.hi else 4, mat="Brass")
    p.coil(cx + 30, cy + 92, 0, 20, 2.6, 4)
    p.timber((cx + 120, -52, 2.4), (cx + 142, -52, 2.4), 74, 4, up=(0, 0, 1))
    p.timber((cx + 118, 40, 2.4), (cx + 144, 40, 2.4), 78, 4, up=(0, 0, 1))
    p.grow = lambda V: np.clip(1.0 * sm(-6, -40, V[:, 2]) + 0.35 * sm(0.1, 0.6, pn(V * [1, 1, 0.3], 60, 3)) * sm(120, 20, V[:, 2]), 0, 1)


def Dock3_Lens(p):
    """The lens: a live core, four bull's eyes of ringed glass in a brass frame. Pivot is its middle; turn it round Z, slowly."""
    p.k.lathe([(0, -30), (10, -28), (13, -12), (12, 6), (6, 22), (0, 28)], 24 if p.hi else 8, mat="Amber", sh=1.1, ang=80)
    for s in (-1, 1):
        p.k.lathe([(0, s * 44 - 3), (30, s * 44 - 3), (34, s * 44 - 1), (34, s * 44 + 2), (28, s * 44 + 4), (0, s * 44 + 4)], 36 if p.hi else 8, mat="Brass")
    for i in range(4):
        m = RZ(90 * i) @ T(25, 0, 0) @ RY(90)
        for j, r in enumerate((20.5, 16.5, 12.6, 8.8) if p.hi else (17,)):
            p.k.lathe([(r - 1.7, -0.6), (r + 1.7, -0.6), (r + 1.6, 0.6), (r - 1.5, 2.8 + 0.5 * j)], 40 if p.hi else 8, M=m, closed=True, mat="Glass", sh=1.1)
        p.k.lathe([(6.6, 0), (5.6, 2.6), (3, 4.6), (0, 5.2)], 24 if p.hi else 6, M=m, mat="Amber", sh=0.95)
        p.k.lathe([(22.6, -1.6), (25.4, -1.6), (25.4, 2.4), (22.6, 2.4)], 44 if p.hi else 10, M=m, closed=True, mat="Brass")
        q = RZ(90 * i + 45) @ V3((33, 0, 0))
        p.k.box((3.4, 3.4, 86), M=RZ(90 * i + 45) @ T(32, 0, 0), c=0.8, mat="Brass")
        for z in (-32, 32):
            for y in (-14, 0, 14):
                p.k.box((1.2, 9, 14), M=RZ(90 * i) @ T(25, y, z), c=0.3, mat="Glass", sh=0.9)
    p.lights.append(((0.0, 0.0, 0.0), 3.0))


# ---------------------------------------------------------------- Museum

def shingles(p, a, b, c, d, rows, wide=26.0, mat="Slate", lift=1.6):
    """A slope of scales. a, b: ends of the eave, c, d: ends of the upper edge above b and above a."""
    a, b, c, d = V3(a), V3(b), V3(c), V3(d)
    n = (b - a).cross(d - a).normalized()
    if n.z < 0:
        n = -n
    rng = p.seed("shingles", a, b)
    if not p.hi:                                               # single slates here too: one tilted face and its lower edge each
        for i in range(rows):
            f0, f1 = i / rows, (i + 1) / rows
            q0, q1, r0, r1 = a.lerp(d, f0), b.lerp(c, f0), a.lerp(d, f1), b.lerp(c, f1)
            count = max(1, round((q1 - q0).length / wide))
            half = 0.5 / count if i % 2 else 0
            for j in range(count + (i % 2)):
                u0, u1 = max(0, j / count - half) + 0.0012, min(1, (j + 1) / count - half) - 0.0012
                if u1 - u0 < 0.2 / count:
                    continue
                up, dn = rng.uniform(3.6, 6.0), rng.uniform(-0.10, 0.05)
                lo = [q0.lerp(q1, u) + (r0.lerp(r1, u) - q0.lerp(q1, u)) * dn for u in (u0, u1)]
                hi = [r0.lerp(r1, u) for u in (u1, u0)]
                V = [lo[0] + n * up, lo[1] + n * (up + rng.uniform(-0.8, 0.8)), hi[0] + n * 1.4, hi[1] + n * 1.4, lo[0] - n * 0.5, lo[1] - n * 0.5]
                F = [(0, 1, 2, 3), (4, 5, 1, 0)]
                if (V[1] - V[0]).cross(V[3] - V[0]).dot(n) < 0:
                    F = [f[::-1] for f in F]
                p.add(np.array([v[:] for v in V]), np.array(F), mat, None, rng.uniform(0.66, 1.12), 0, 0.4)
    if p.hi:
        shapes = []
        for s in range(4):
            nu, nv = 7, 9
            t, u = np.meshgrid(np.linspace(0, 1, nv + 1), np.linspace(-1, 1, nu + 1), indexing="ij")
            w = 0.49 * np.sqrt(np.clip(1 - ((0.34 - t) / 0.36) ** 2 * (t < 0.34), 0.03, 1))
            P = np.stack([u * w, t, 0.10 * (1 - t) + 0.02 * pn(np.stack([u * 3, t * 5, 0 * t], -1), 1.3, s + 2) + 0.028 * u * (s - 1.5)], -1)
            shapes.append(closed_(P + [0, 0, 0.05], P - [0, 0, 0.05], nu, nv))
        lots = [[] for _ in shapes]
        long_ = ((d - a) + (c - b)).length / 2 / rows
        for i in range(rows):
            f = i / rows
            q0, q1 = a.lerp(d, f), b.lerp(c, f)
            up = ((d - a).normalized() + (c - b).normalized()).normalized()
            way = (q1 - q0).normalized()
            up = (up - way * up.dot(way)).normalized()
            count = max(1, round((q1 - q0).length / wide))
            w = (q1 - q0).length / count
            for j in range(count + (i % 2)):
                t = j + (0 if i % 2 else 0.5)
                o = q0 + way * w * min(count - 0.18, max(0.18, t)) + n * rng.uniform(0, 0.8) + up * rng.uniform(-1.6, 1.6)
                if rng.random() < 0.012:
                    continue
                m = Matrix((way * w * 0.97, up * long_ * 1.55, n * 20)).transposed().to_4x4()
                m.translation = o + n * lift
                lots[rng.randrange(4)].append(m @ RZ(rng.uniform(-2, 2)))
        for (V, F), frames in zip(shapes, lots):
            p.scatter(V, F, frames, mat, (0.70, 1.12), 0.0, False, 1.0)
    V = np.array([(q - n * 1.0)[:] for q in (a, b, c, d)] + [(q - n * 5.0)[:] for q in (a, b, c, d)])
    F = np.array([(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1)])
    if V3(V[1] - V[0]).cross(V3(V[3] - V[0])).dot(n) < 0:
        F = F[:, ::-1]
    p.add(V, F, "Wood", None, 0.5, 0, 0)


def closed_(top, low, nu, nv):
    from art4b_harbour_core import closed
    V, F = closed(top, low, nu, nv, True)
    return V, F[:, ::-1]                                       # here u runs along X and v along Y


def drawing(p, M, w, h, kind, frame_mat="Wood"):
    """A page behind a frame: some lines, one little picture. M: X right, Y up, Z out of the wall."""
    k = p.k
    k.box((w, h, 1.0), M=M @ T(0, 0, 1.6), c=0, mat="Paper", sh=1.7)
    M = M @ T(0, 0, 1.2)
    for s in (-1, 1):
        k.box((w + 5, 3.4, 3.4), M=M @ T(0, s * (h / 2 + 1), 1), c=0.7 if p.hi else 0, mat=frame_mat)
        k.box((3.4, h + 5, 3.4), M=M @ T(s * (w / 2 + 1), 0, 1), c=0.7 if p.hi else 0, mat=frame_mat)
    c = M @ T(0, h * 0.13, 1.1)
    r = min(w, h) * 0.30
    if kind == 0:
        k.plate([(x * r, y * r) for x, y in ((-1.1, 0.5), (-0.7, 0.06), (-0.2, 0.42), (0.5, 0.40), (1.1, 0), (0.5, -0.40), (-0.2, -0.42), (-0.7, -0.06), (-1.1, -0.5), (-0.95, 0))], 0.4, M=c, mat="Ink")
    elif kind == 1:
        k.plate([polar(r * (1.0 if i % 2 == 0 else 0.42), 36 * i + 90) for i in range(10)], 0.4, M=c, mat="Ink")
    elif kind == 2:
        for q in (0.95, 0.6, 0.28):
            k.ring(r * q, r * 0.10, 0.4, M=c, seg=24 if p.hi else 8, mat="Ink")
    elif kind == 3:
        k.plate([(x * r, y * r) for x, y in ((-0.9, -0.7), (0.9, -0.7), (0.66, -0.4), (0.55, 0.4), (0.2, 0.85), (-0.2, 0.85), (-0.55, 0.4), (-0.66, -0.4))], 0.4, M=c, mat="Ink")
    else:
        for i in range(4):
            k.sweep([c @ V3((r * (t / 5 - 1), r * (0.5 - 0.33 * i) + r * 0.12 * math.sin(t * 1.3 + i), 0.2)) for t in range(11)][:: 1 if p.hi else 3], r * 0.05, 4 if p.hi else 3, mat="Ink")
    if p.hi:
        p.writing(M @ T(0, -h * 0.30, 0.9), w * 0.9, h * 0.30, 3)


def armillary(p, m, r):
    """Rings within rings round a small lit globe."""
    for i, (a, b, f) in enumerate(((0, 0, 1.0), (90, 0, 0.93), (66, 90, 0.86), (24, 40, 0.79), (118, 10, 0.72))):
        p.k.lathe([(r * f - r * 0.05, -r * 0.05), (r * f, -r * 0.05), (r * f, r * 0.05), (r * f - r * 0.05, r * 0.05)], 56 if p.hi else 14, M=m @ RZ(b) @ RX(a), closed=True, mat="Brass" if i % 2 == 0 else "Steel")
    p.k.ball(r * 0.44, tuple(m.translation), 20 if p.hi else 8, 14 if p.hi else 6, mat="Teal", sh=0.55)
    p.bar(m @ V3((0, 0, -r)), m @ V3((0, 0, r)), r * 0.03, "Brass")


def Museum1(p):
    """One room: raft, three walls, the pages of the field-book on them, a desk with the book, two great ribs as a gate."""
    raft(p, -360, 360, -400, 400, "x", 6, 1.45, width=31)
    XB, XF, Y, H = -338.0, -20.0, 372.0, 262.0
    for i in range(24):                                         # upright boards of the back wall
        y = lerp(-Y, Y, (i + 0.5) / 24)
        p.timber((XB, y, -2), (XB, y, H + random.Random(i).uniform(-3, 2)), 2 * Y / 24 - 0.8, 6, up=(1, 0, 0), res=1.5)
    for s in (-1, 1):
        for i in range(10):
            x = lerp(XB, XF, (i + 0.5) / 10)
            p.timber((x, s * Y, -2), (x, s * Y, H), (XF - XB) / 10 - 0.8, 6, up=(0, 1, 0), res=1.5)
        for i in range(8):                                      # the low wall in front, with a rail
            x = lerp(XF + 10, 262, (i + 0.5) / 8)
            p.timber((x, s * Y, -2), (x, s * Y, 58), 32, 5, up=(0, 1, 0), res=1.4)
        p.timber((XF, s * Y, 62), (270, s * Y, 62), 15, 6)
        for x, h, r in ((XB, H + 6, 12), (XF, H + 6, 13), (268, 88, 11)):
            p.pole((x, s * Y, -30), (x, s * Y, h), r, cover=0.1)
            p.lash(T(x, s * Y, h * 0.82), r * 0.97, 4, 2.2)
        p.timber((XB, s * (Y - 5), 30), (XF, s * (Y - 5), 30), 14, 5, up=(0, 1, 0))
        p.timber((XB, s * Y, H + 2), (XF + 6, s * Y, H + 2), 15, 13)
        p.block((XF - XB, 20, 280), ((XB + XF) / 2, s * Y, 140))
        p.block((290, 18, 110), (125, s * Y, 55))
        bollard(p, 318, s * 330, 9, 34)
    p.block((20, 2 * Y, 280), (XB, 0, 140))
    p.timber((XB, -Y, H + 2), (XB, Y, H + 2), 15, 13)
    p.timber((XF, -Y - 12, H + 4), (XF, Y + 12, H + 4), 18, 16)  # the beam over the opening
    p.timber((XB + 5, -Y, 30), (XB + 5, Y, 30), 15, 5, up=(1, 0, 0))
    p.timber((XB + 5, -Y, 92), (XB + 5, Y, 92), 9, 5, up=(1, 0, 0))
    W = T(XB + 4, 0, 0) @ RY(90) @ RZ(90)                      # X to the left of who enters... Y up, Z into the room
    p.socket("Pages", (XB + 6, 0, 150))
    # A round window of coloured glass, and the pages left and right of it.
    c = W @ T(0, 168, 0)
    p.k.lathe([(50, -3), (60, -3), (62, 3), (57, 7), (50, 6)], 60 if p.hi else 18, M=c, closed=True, mat="Brass")
    p.k.lathe([(51, 0.4), (0, 0.8)], 48 if p.hi else 18, M=c, mat="Amber", sh=0.55)
    for i in range(8):
        p.bar(c @ V3(polar(14, 45 * i, 2)), c @ V3(polar(51, 45 * i, 2)), 1.6, "Brass")
        if p.hi:
            p.k.bolt(c @ V3(polar(56, 45 * i + 22, 6)), c.to_3x3() @ V3((0, 0, 1)), 2.4, mat="Rust")
    p.k.lathe([(10, 1), (15, 1), (15, 4), (10, 4)], 28 if p.hi else 8, M=c, closed=True, mat="Brass")
    p.k.lathe([(11, 1.6), (0, 2.6)], 20 if p.hi else 8, M=c, mat="Teal", sh=0.9)
    p.lights.append(((XB + 40.0, 0.0, 168.0), 0.8))
    rng = random.Random(21)
    for s in (-1, 1):
        for i in range(4):
            for j in range(2):
                w, h = rng.uniform(40, 50), rng.uniform(48, 56)
                drawing(p, W @ T(s * (104 + 66 * i), 128 + 72 * j, 0) @ RZ(rng.uniform(-3, 3)), w, h, rng.randrange(5), "Wood" if (i + j) % 2 else "Brass")
    for s in (-1, 1):                                           # side walls: pages and shelves
        m = T(0, s * (Y - 4), 0) @ RX(90 * s) @ (RZ(180) if s < 0 else I4)
        for i in range(3):
            x = -270 + 84 * i
            f = Matrix(((1 if s < 0 else -1, 0, 0), (0, 0, -s), (0, 1, 0))).to_4x4()
            f.translation = V3((x, s * (Y - 4), 196))
            drawing(p, f, 48, 54, (i + (s > 0)) % 5, "Brass" if i % 2 else "Wood")
        for z in (86, 128):
            p.timber((-318, s * (Y - 22), z), (-42, s * (Y - 22), z), 32, 4, res=1.1)
            for x in (-300, -180, -60):
                p.bar((x, s * (Y - 5), z - 22), (x, s * (Y - 34), z - 2), 1.8, "Rust")
        for z in (88, 130):
            for i in range(9):
                if not p.hi and (i + int(z)) % 2:
                    continue
                x, y = -304 + 31 * i, s * (Y - 21)
                what = (i * 3 + int(z) + (s > 0) * 2) % 6
                if what == 0:
                    bottle(p, x, y, z, 8, 25, rng.choice(("Teal", "Amber", "Linen")), 0.55)
                elif what == 1:                                 # a snail's house
                    pts = [V3((x + (1.5 + t * 1.15) * math.cos(t * 1.1), y - s * (8 - t) * 0.8, z + 11 + (1.5 + t * 1.15) * math.sin(t * 1.1))) for t in np.linspace(0, 8, 34 if p.hi else 9)]
                    p.k.sweep(pts, [0.8, 5.4], 10 if p.hi else 4, mat="Shell", sh=1.15)
                elif what == 2:
                    w3tome(p, x, y, z, rng)
                elif what == 3:                                 # a skull with a beak
                    p.k.ball((18, 13, 13), (x, y, z + 8), 14 if p.hi else 7, 10 if p.hi else 4, mat="Bone")
                    p.k.sweep([(x, y - s * 5, z + 7), (x, y - s * 15, z + 5), (x, y - s * 22, z + 2)], [4, 2.4, 0.7], 8 if p.hi else 4, mat="Bone")
                elif what == 4:
                    t = pot(p, x, y, 8, 12, "Shell", i, z=z)
                    p.rosette((x, y, t), 8, 15, "round", "Moss", (10, 60), thin=2)
                else:
                    p.k.gear(10, 12, 3, M=T(x, y, z + 11) @ RX(90 - 14 * s), mat="Brass", spokes=5)
                    p.k.box((12, 9, 2), (x, y, z + 1), c=0.4, mat="Slate")
        p.block((290, 40, 150), (-180, s * (Y - 24), 75))
    for s in (-1, 1):                                           # lamps on the back wall
        for y in (71, 338):
            p.k.sweep(curve([(XB + 4, s * y, 206), (XB + 16, s * y, 214), (XB + 27, s * y, 210), (XB + 28, s * y, 202)], 11), 1.8, 8 if p.hi else 4, mat="Brass")
            p.k.lathe([(0, 0), (7, 0.6), (7.6, 2), (0, 3)], 18 if p.hi else 7, M=T(XB + 4, s * y, 206) @ RY(90), mat="Brass")
            p.lantern((XB + 28, s * y, 180), 9, 23, light=0.7)
    # The desk with the field-book.
    dx = -196.0
    p.urn([(0, 0), (34, 0), (36, 4), (30, 9), (16, 14), (12, 26), (14, 52), (22, 66), (26, 74), (0, 74)], T(dx, 0, 0), "Wood", 64, lambda a, z: 1.0 * np.abs(np.sin(a * 5)) * sm(10, 20, z) * sm(68, 58, z), low=12)
    m = T(dx, 0, 84) @ RY(-24)
    p.timber(m @ V3((-34, 0, 0)), m @ V3((34, 0, 0)), 98, 5, up=m.to_3x3() @ V3((0, 0, 1)))
    p.k.box((4, 98, 7), M=m @ T(-33, 0, 4), c=1, mat="Brass")
    book = m @ T(0, 0, 3.4)
    for s in (-1, 1):
        def leaf(u, v, s=s):
            y = s * lerp(1, 40, u)
            return book @ V3((lerp(-26, 27, v), y, 7.5 * math.sin(math.pi * min(1.0, u * 1.25)) ** 0.7 * (1 - 0.45 * u) + 1.4))
        p.k.sheet(leaf, 14 if p.hi else 5, 4 if p.hi else 1, t=2.0, mat="Paper", sh=1.15)
        for i in range(7 if p.hi else 3):
            x = 20 - (6.2 if p.hi else 13) * i
            if s > 0 and i < 3:
                continue
            ln = rng.uniform(0.55, 0.9)
            p.k.sweep([V3(leaf(lerp(0.12, 0.12 + 0.8 * ln, q / 6), 0)) - (V3(leaf(0.5, 0)) - V3(leaf(0.5, 1))) * ((x + 26) / 53) + book.to_3x3() @ V3((0, 0, 1.3)) for q in range(7)][:: 1 if p.hi else 3], 0.55, 4 if p.hi else 3, mat="Ink")
        p.k.box((57, 42, 2), M=book @ T(0, s * 21.5, -0.4), c=0.5, mat="Leather")
    p.k.plate([polar(11 if i % 2 == 0 else 4.4, 45 * i) for i in range(8)], 0.6, M=book @ T(13, 22, 8.8) @ RX(-7), mat="Ink")
    p.k.sheet(lambda u, v: book @ V3((-26 - 20 * v, 2 + 4 * (u - 0.5) + 2 * math.sin(v * 5), 9 - 9 * v)), 3, 7, t=0.4, mat="Cloth", sh=1.4)
    for s in (-1, 1):
        p.k.sweep(curve([(dx + 30, s * 50, 96), (dx + 38, s * 60, 122), (dx + 26, s * 58, 142), (dx + 14, s * 52, 142)], 12), 1.7, 8 if p.hi else 4, mat="Brass")
        p.lantern((dx + 12, s * 51, 122), 8, 20, light=0.6)
    p.block((90, 104, 110), (dx, 0, 55))
    p.socket("Book", (dx, 0, 100))
    # Runner with borders, worn down the middle.
    if not p.hi:
        for w, z, mat, n in ((150, 1.8, "Linen", 1), (128, 3.6, "Slate", 1), (86, 4.6, "Linen", 1), (78, 5.6, "Slate", 1)):
            p.k.box((474, w, 1.4), (109, 0, z), c=0, mat=mat, sh=1.1 if mat == "Linen" else 1.35)
    for w, z, mat in ((150, 1.3, "Linen"), (128, 1.9, "Slate"), (86, 2.4, "Linen"), (78, 2.9, "Slate")) if p.hi else ():
        p.k.sheet(lambda u, v, w=w, z=z: (lerp(-128, 346, v), (u - 0.5) * w * (1 + 0.012 * math.sin(v * 23)), z + 0.5 * wob((u * 40, v * 120, 1), 9, 2) + 1.6 * math.exp(-((v - 0.62) / 0.02) ** 2)), 8 if p.hi else 2, 46 if p.hi else 7, t=0.7, mat=mat, sh=1.1 if mat == "Linen" else 1.35)
    for i in range(24 if p.hi else 0):
        p.bar((346, -73 + 6.3 * i, 1.4), (354, -73 + 6.3 * i + rng.uniform(-1, 1), 1.0), 0.7, "Linen")
    # The gate: two ribs of something very large, tied at the top, a lamp between them.
    for s in (-1, 1):
        pts = [(300, s * 306, -10), (302, s * 326, 90), (298, s * 292, 210), (292, s * 196, 318), (290, s * 70, 374), (290, s * -14, 384)]
        if p.hi:
            p.tube([tuple(q) for q in curve(pts, 120)], [17, 19, 17, 14, 10, 6], 26, "Bone", 0.06, 13, flat=0.62, seed=3 + s, cover=0.0, up=(1, 0, 0))
        else:
            kc.Kit.sweep(p.k, curve(pts, 11), [17, 19, 17, 14, 10, 6], 7, flat=0.62, up=(1, 0, 0), mat="Bone")
        m = T(301, s * 316, 0)
        for i in range(6):
            q = polar(24, 60 * i)
            p.k.rock((26, 22, 24), (301 + q[0], s * 316 + q[1], 8), 12, mat="Slate", sh=rng.uniform(0.7, 1.0))
        p.lash(T(302, s * 324, 96) @ RX(4 * s), 18, 6, 2.2)
        p.block((50, 50, 200), (301, s * 316, 100))
    p.lash(T(290, 0, 380) @ RX(90), 12, 8, 2.4)
    p.lantern((290, 0, 318), 17, 44, hang=16, light=1.5)
    for s in (-1, 1):                                           # words on a board under it: the museum's sign, an open shell
        p.rope([(290, s * 88, 366), (290, s * 84, 344)], 1.4)
    p.grow = damp(over=0.3)


def w3tome(p, x, y, z, rng):
    import kit_world3 as w3
    for i in range(3):
        t = 6 + 2 * ((i * 5) % 3)
        w3.tome(p.k, T(x, y, z + t / 2) @ RZ(8 * i - 9), 20, 27, t - 0.3, sh=0.95, bands=1)
        z += t


def Museum1_Roof(p):
    """Hipped roof of slate scales over the back half, cut off level at the top, where a skylight sits until the dome comes."""
    X0, X1, Y, H, TOP, XC = -372.0, 8.0, 406.0, 262.0, 372.0, -182.0
    R = 118.0
    low = [(X0, -Y, H), (X1, -Y, H), (X1, Y, H), (X0, Y, H)]
    top = [(XC - R, -R, TOP), (XC + R, -R, TOP), (XC + R, R, TOP), (XC - R, R, TOP)]
    for i in range(4):
        a, b, c, d = low[i], low[(i + 1) % 4], top[(i + 1) % 4], top[i]
        shingles(p, a, b, c, d, 13 if i % 2 == 0 else 8, 30)
        p.timber(V3(a) + V3((0, 0, 4)), V3(d) + V3((0, 0, 7)), 15, 8, res=1.4)               # hips
        p.timber(V3(a) + V3((0, 0, -4)), V3(b) + V3((0, 0, -4)), 11, 13, res=1.5)              # eaves
        n = 13 if i % 2 else 7
        for j in range(1, n):                                    # rafter ends
            q = V3(a).lerp(V3(b), j / n)
            o = ((V3(b) - V3(a)).normalized()).cross(V3((0, 0, 1)))
            p.timber(q + V3((0, 0, -7)) - o * 14, q + V3((0, 0, -10)) + o * 11, 8, 8)
        p.timber(V3(d) + V3((0, 0, 3)), V3(c) + V3((0, 0, 3)), 15, 14)
        p.k.ball(15, (a[0], a[1], H + 13), 16 if p.hi else 7, 12 if p.hi else 5, mat="Brass")
    # Skylight.
    n = 8
    z0, z1, r0 = TOP + 6, TOP + 40, 104.0
    p.k.lathe([(r0 - 8, z0 - 4), (r0 + 6, z0 - 4), (r0 + 6, z0 + 6), (r0 - 4, z0 + 9), (r0 - 8, z0 + 6)], 48 if p.hi else 16, (XC, 0, 0), closed=True, mat="Brass")
    for i in range(10):                                         # a flat walk of boards round the skylight
        y = lerp(-R, R, (i + 0.5) / 10)
        p.timber((XC - R + 5, y, z0 - 6), (XC + R - 5, y, z0 - 6), R / 5 - 0.8, 4, res=1.4)
    for i in range(4):
        q = V3((XC, 0, z0 - 2)) + V3(polar(R * 1.24, 90 * i + 45))
        p.k.lathe([(0, 0), (9, 0), (10, 2), (5, 5), (3, 12), (6, 18), (3, 24), (0, 26)], 20 if p.hi else 7, tuple(q), mat="Brass")
    for i in range(n):
        q0, q1 = V3(polar(r0 - 3, 45 * i, z0 + 6)), V3(polar(r0 - 3, 45 * i + 45, z0 + 6))
        o = V3((XC, 0, 0))
        t0, t1 = V3(polar(10, 45 * i, z1)), V3(polar(10, 45 * i + 45, z1))
        p.pane((o + q0, o + q1, o + t1, o + t0))
        p.bar(o + q0, o + t0, 2.2)
        p.bar(o + q0.lerp(t0, 0.5), o + q1.lerp(t1, 0.5), 1.4)
    p.k.lathe([(12, z1 - 3), (14, z1), (8, z1 + 6), (10, z1 + 13), (5, z1 + 20), (0, z1 + 24)], 20 if p.hi else 8, (XC, 0, 0), mat="Brass")
    p.k.lathe([(74, z0 - 2), (0, z0 - 1)], 24 if p.hi else 10, (XC, 0, 0), mat="Amber", sh=0.4)
    p.lights.append(((XC, 0.0, TOP + 20.0), 0.6))
    p.grow = lambda V: np.clip(0.95 * sm(0.06, 0.5, pn(V, 70, 4)) * sm(TOP, H, V[:, 2]) + 0.35 * sm(0.0, 0.4, pn(V, 24, 6)), 0, 1)


CASES = (("MeridianEye", 44.0, 1), ("BloomHeart", 144.0, 1), ("LampwrightsKey", 238.0, 1), ("NacrePearl", 44.0, -1), ("EbbsBaton", 144.0, -1), ("OrphanValve", 238.0, -1))


def Museum2(p):
    """The hall in front gets its cases: steps for them, rope on brass posts, cloths, and the bones of a long fish overhead."""
    for name, x, s in CASES:
        y = s * 306.0
        p.timber((x - 41, y - s * 0, 5), (x + 41, y - s * 0, 5), 80, 10, res=1.2)
        for dx in (-36, 36):
            for dy in (-34, 34):
                p.k.box((9, 9, 11.4), (x + dx, y + dy, 5.7), c=1.2, mat="Brass")
        p.socket("Case_" + name, (x, y, 10), -90 * s)
        p.k.box((30, 1.6, 9), M=T(x, y - s * 41, 5.5), c=0.4, mat="Brass")
        p.block((86, 86, 130), (x, y, 65))
    for s in (-1, 1):                                           # posts with a slack cord before the cases
        xs = (-8, 94, 192, 282)
        for x in xs:
            p.k.lathe([(0, 0), (13, 0), (14, 2), (11, 5), (3, 8), (2.4, 30), (3.4, 33), (2.4, 36), (2.4, 66), (4, 69), (5.6, 74), (4, 79), (0, 81)], 24 if p.hi else 7, (x, s * 240, 0), mat="Brass")
        for a, b in zip(xs, xs[1:]):
            pts = [V3((lerp(a, b, t / 10), s * 240, 68 - 17 * 4 * (t / 10) * (1 - t / 10))) for t in range(11)]
            p.rope(pts, 2.4, "Cloth", 1.3)
    # Long cloths on the front posts of the hall, with a star, a wave and a shell sewn on.
    for s in (-1, 1):
        y = s * 236.0
        def banner(u, v, y=y, s=s):
            return (-6 + 5 * math.sin(u * 9 + v * 2 + s) * (0.25 + v) + 2 * math.sin(v * 7), y + (u - 0.5) * 78 * (1 - 0.10 * math.sin(math.pi * v)), 246 - 142 * v - (14 * (1 - abs(u - 0.5) * 2) if v > 0.99 else 0))
        p.k.sheet(banner, 24 if p.hi else 6, 26 if p.hi else 5, t=0.9, mat="Slate", sh=1.35)
        p.pole((-6, y - 48, 250), (-6, y + 48, 250), 2.8, "Brass", head=False)
        for f, r in ((0.30, 20), (0.62, 14)):
            c = V3(banner(0.5, f)) + V3((5.6, 0, 0))
            p.k.plate([polar((r if i % 2 == 0 else r * 0.40), 180 / 7 * i + 90) for i in range(14)] if f < 0.5 else [polar(r, 20 * i) for i in range(18)], 0.9, M=T(*c) @ RY(90) @ RZ(90), mat="Linen", sh=1.2)
            if f > 0.5:
                p.k.plate([polar(r * 0.72, 30 * i) for i in range(12)], 0.9, M=T(*(c + V3((0.8, 0, 2)))) @ RY(90) @ RZ(90), mat="Slate", sh=1.3)
        for v0 in (0.10, 0.88):
            p.k.sweep([V3(banner(u, v0)) + V3((1.0, 0, 0)) for u in np.linspace(0.02, 0.98, 25 if p.hi else 7)], 1.5, 5 if p.hi else 3, flat=0.4, mat="Linen", sh=1.2)
        p.lantern((150, s * 330, 176), 12, 31, light=0.9)
        p.pole((150, s * 366, 40), (150, s * 366, 214), 4.4, cover=0.1)
        p.k.sweep(curve([(150, s * 366, 200), (150, s * 356, 222), (150, s * 338, 222), (150, s * 330, 210)], 10), 1.9, 8 if p.hi else 4, mat="Rust")
    # Strings of little cloths from the beam of the hall to the gate.
    rng = random.Random(3)
    for s in (-1, 1):
        for y0, y1, z1 in ((s * 330, s * 268, 226), (s * 120, s * 96, 356)):
            line = curve([(-10, y0, 262), (140, lerp(y0, y1, 0.5), lerp(262, z1, 0.5) - 34), (290, y1, z1)], 46)
            p.rope(line, 1.0)
            for i in range(2, 44, 4):
                a, b = V3(line[i]), V3(line[i + 2])
                w = rng.uniform(-3, 3)
                p.k.sheet(lambda u, v, a=a, b=b, w=w: a.lerp(b, u * (1 - v) + 0.5 * v) + V3((0, w * v + 1.6 * math.sin(u * 4 + v * 3), -19 * v)), 5 if p.hi else 1, 5 if p.hi else 1, t=0.5, mat=("Cloth", "Linen", "Leather", "Linen")[(i // 4) % 4], sh=1.3)
    # The long fish: a spine with ribs, a skull, hung from the beam of the hall and the ribs of the gate.
    spine = curve([(276, 10, 330), (236, 70, 336), (180, 60, 318), (128, -30, 312), (70, -96, 320), (20, -60, 334), (-14, 40, 338), (-40, 120, 330)], 60)
    p.k.sweep(spine[2:], [5.4, 5.2, 4.6, 3.6, 2.6, 1.2], 8 if p.hi else 5, mat="Bone")
    for i in range(3, 58, 1 if p.hi else 3):
        q, d = spine[i], (spine[i + 1] - spine[i - 1]).normalized()
        t = i / 59
        big = 1 - 0.75 * t
        m = aim(d, q)
        if p.hi:
            p.k.lathe([(3, -2.4), (7.6 * big + 1.4, -2.0), (5.6 * big + 1, 0), (7.6 * big + 1.4, 2.0), (3, 2.4)], 12, M=m, mat="Bone")
        side = d.cross(V3((0, 0, 1))).normalized()
        p.k.sweep([q, q + V3((0, 0, 12 * big + 3)), q + V3((0, 0, 20 * big + 4)) - d * 6], [1.8 * big + 0.4, 0.5], 5 if p.hi else 3, mat="Bone")
        if i < 44:
            for s in (-1, 1):
                p.k.sweep(curve([q, q + side * s * 21 * big + V3((0, 0, -5)), q + side * s * 27 * big + V3((0, 0, -26 * big)), q + side * s * 15 * big + V3((0, 0, -44 * big)) - d * 5], 9 if p.hi else 4), [2.2 * big + 0.4, 1.6 * big + 0.3, 0.5], 6 if p.hi else 3, mat="Bone")
    h = frame(spine[4], spine[0] + (spine[0] - spine[4]) * 0.6)  # skull: long, with a row of teeth
    h.translation = spine[0]
    for s in (-1, 1):
        p.k.sweep(curve([h @ V3(q) for q in ((-20, s * 5, 2), (-4, s * 13, 3), (18, s * 11, 1), (46, s * 5, -1), (64, s * 0.6, -2))], 14 if p.hi else 6), [4.6, 6.4, 5.4, 3.6, 1.6], 9 if p.hi else 5, mat="Bone")
        p.k.sweep(curve([h @ V3(q) for q in ((-14, s * 12, -8), (6, s * 13, -17), (30, s * 8, -16), (56, s * 1.4, -13))], 12 if p.hi else 5), [2.4, 3.8, 3.0, 1.2], 8 if p.hi else 4, mat="Bone")
        for i in range(9 if p.hi else 0):
            q = h @ V3((8 + 6 * i, s * (11.6 - 1.15 * i), -3))
            p.k.tongue([q, q + h.to_3x3() @ V3((1, 0, -4)), q + h.to_3x3() @ V3((0, 0, -8))], (1.6, 1.0, 0.1), 0.8, "Bone")
    p.k.ball((34, 22, 14), tuple(h @ V3((-4, 0, 5))), 18 if p.hi else 8, 12 if p.hi else 5, mat="Bone")
    for i, z in ((6, 382), (24, 376), (42, 268), (56, 268)):
        q = spine[i]
        to = {6: (290, 30, 378), 24: (290, -40, 376), 42: (-20, -40, 268), 56: (-20, 110, 270)}[i]
        p.rope([q + V3((0, 0, 4)), V3(q).lerp(V3(to), 0.5), to], 1.1)
    armillary(p, T(-262, 236, 96) @ RX(20), 38)
    p.k.lathe([(0, 0), (22, 0), (23, 3), (12, 8), (6, 14), (5, 44), (9, 52), (0, 54)], 26 if p.hi else 8, (-262, 236, 0), mat="Wood")
    p.block((70, 70, 130), (-262, 236, 65))
    p.grow = lambda V: 0.0 * V[:, 2]


def Museum3(p):
    """The dome: a drum with lit windows, ribs of brass, slate and glass between them, a slit with the long glass looking out of it."""
    cx, z0 = -182.0, 364.0
    o = T(cx, 0, 0)
    R, zd, H = 138.0, 420.0, 128.0
    p.k.lathe([(R - 6, z0), (R + 14, z0), (R + 15, z0 + 8), (R + 5, z0 + 12), (R + 5, zd - 12), (R + 13, zd - 8), (R + 14, zd - 1), (R + 2, zd + 3), (R - 6, zd + 3)], 72 if p.hi else 24, M=o, closed=True, mat="Slate")
    for i in range(12):
        m = o @ RZ(30 * i + 15) @ T(R + 4.6, 0, (z0 + zd) / 2) @ RY(90) @ RZ(90)
        p.k.lathe([(11, -1), (15, -1), (15, 3), (11, 3.4)], 26 if p.hi else 8, M=m, closed=True, mat="Brass")
        p.k.lathe([(11.6, 1), (0, 1.4)], 20 if p.hi else 8, M=m, mat="Amber", sh=0.95)
        p.k.box((23, 1.8, 1.6), M=m @ T(0, 0, 2.2), c=0, mat="Brass")
        q = o @ RZ(30 * i) @ T(R + 6, 0, 0)
        p.k.box((9, 13, zd - z0 - 18), M=q @ T(0, 0, (z0 + zd) / 2), c=1.4, mat="Slate", sh=0.9)
    prof = lambda f: (R * math.cos(f * math.pi / 2) ** 0.92, zd + H * math.sin(f * math.pi / 2))
    n, slit = 16, (0,)
    top = 0.93
    for i in range(n):
        a = 360 * i / n
        rib = [o @ V3(polar(prof(f)[0] + 1.5, a - 360 / n / 2, prof(f)[1])) for f in np.linspace(0, top, 18 if p.hi else 6)]
        p.k.sweep(rib, 1.0, section=[(-3.4, -3.4), (3.4, -3.4), (3.4, 2.4), (1.6, 4.2), (-1.6, 4.2), (-3.4, 2.4)], up=tuple(V3(polar(1, a - 360 / n / 2 + 90))), mat="Brass")
        if i in slit:
            continue
        glass = i % 4 == 2
        nu, nv = (10, 26) if p.hi else (1, 5)
        if glass:
            nv = 5
        U, W = np.meshgrid(np.linspace(-0.5, 0.5, nu + 1), np.linspace(0, top, nv + 1))
        rr, zz = R * np.cos(W * np.pi / 2) ** 0.92, zd + H * np.sin(W * np.pi / 2)
        an = np.radians(a + U * 360 / n)
        P = np.stack([cx + rr * np.cos(an), rr * np.sin(an), zz], -1)
        N = np.stack([np.cos(an) * np.cos(W * np.pi / 2), np.sin(an) * np.cos(W * np.pi / 2), np.sin(W * np.pi / 2)], -1)
        if p.hi and not glass:                                  # scales, pressed into copper gone green and dark
            row = np.floor(W / top * 9)
            f = W / top * 9 - row
            P = P + N * (2.2 * (1 - f) + 0.5 * pn(P, 9, i))[..., None]
        from art4b_harbour_core import closed
        V, F = closed(P + N * 1.2, P - N * 1.2, nu, nv)
        p.add(V, F[:, ::-1], "Pane" if glass else "Slate", None, 0.9 if glass else 0.85 + 0.12 * (i % 3), 0.0, 0.5)
        if glass:
            for f in (0.2, 0.42, 0.66):
                p.k.sweep([o @ V3(polar(prof(f)[0], a + u * 360 / n, prof(f)[1])) for u in np.linspace(-0.5, 0.5, 6 if p.hi else 3)], 1.5, 6 if p.hi else 3, mat="Brass")
    p.k.lathe([(100, zd + 4), (0, zd + 5)], 30 if p.hi else 12, M=o, mat="Amber", sh=0.32)
    r1, z1 = prof(top)
    p.k.lathe([(r1 + 6, z1 - 5), (r1 + 8, z1 - 1), (r1 + 4, z1 + 5), (9, z1 + 10), (6, z1 + 18), (10, z1 + 25), (6, z1 + 33), (2, z1 + 38), (0, z1 + 38)], 36 if p.hi else 10, M=o, mat="Brass")
    m = o @ T(0, 0, z1 + 62) @ RZ(45)                           # finial: a star inside a ring
    p.k.torus(25, 1.9, M=m @ RX(90), seg=44 if p.hi else 14, sides=8 if p.hi else 4, mat="Brass")
    p.k.plate([polar((24 if i % 4 == 0 else 14) if i % 2 == 0 else 5, 22.5 * i + 90) for i in range(16)], 3, M=m @ RX(90), c=0.8, mat="Brass")
    p.k.plate([polar((24 if i % 4 == 0 else 14) if i % 2 == 0 else 5, 22.5 * i + 90) for i in range(16)], 3, M=m @ RZ(90) @ RX(90), c=0.8, mat="Brass")
    p.k.ball(9, tuple(m.translation), 14 if p.hi else 7, 10 if p.hi else 5, mat="Amber", sh=1.1)
    # Slit doors pushed apart, and the long glass.
    for s in (-1, 1):
        pts = [o @ V3(polar(prof(f)[0] + 5, s * 15, prof(f)[1])) for f in np.linspace(0.02, 0.86, 18 if p.hi else 6)]
        p.k.sweep(pts, 1.0, section=[(-11, -1.6), (11, -1.6), (11, 1.6), (-11, 1.6)], up=tuple(V3(polar(1, s * 15 + 90))), mat="Brass", sh=0.9)
    way = V3((0.80, 0, 0.60)).normalized()
    c = V3((cx + 34, 0, zd + 40))
    g = aim(way, c)
    p.k.lathe([(8, -40), (12, -38), (12, -10), (14, -8), (14, 0), (12.4, 2), (12.4, 60), (17, 64), (17, 70), (15, 72), (15, 128), (19, 132), (20, 150), (17, 152), (16, 140), (0, 140)], 40 if p.hi else 10, M=g, mat="Brass")
    p.k.lathe([(16, 144), (8, 146.5), (0, 147)], 28 if p.hi else 8, M=g, mat="Glass", sh=1.2)
    for z in (20, 100):
        p.k.lathe([(12, -3), (18.4, -3), (18.4, 3), (12, 3)], 32 if p.hi else 8, M=g @ T(0, 0, z), closed=True, mat="Leather", sh=1.2)
    p.k.gear(24, 30, 3, M=T(cx + 34, 17, zd + 42) @ RX(90), mat="Brass", spokes=6)
    # A walk round the foot of the dome.
    for i in range(24):
        q = o @ V3(polar(R + 15, 15 * i, z0 + 10))
        e = o @ V3(polar(R + 17, 15 * i, z0 + 34))
        p.bar(q, e, 1.3, "Brass")
    for z, rr in ((z0 + 34, R + 17), (z0 + 22, R + 16)):
        p.k.torus(rr, 1.3, M=o @ T(0, 0, z), seg=72 if p.hi else 24, sides=6 if p.hi else 3, mat="Brass")
    p.lights.append(((cx, 0.0, zd + 30.0), 1.6))
    p.lights.append(((cx + 170.0, 0.0, z0 + 40.0), 0.5))
    p.sockets["Stand"] = ((96.0, 0.0, 3.0), 0.0)
    p.grow = lambda V: 0.6 * sm(0.05, 0.5, pn(V, 44, 4)) * sm(zd + H, zd, V[:, 2])


def Museum3_Stand(p):
    """The stand for the one Storied thing: steps like a shell, three brass arms that hold it in the light."""
    p.urn([(0, 0), (58, 0), (60, 3), (58, 9), (47, 10), (46, 19), (36, 20), (35, 28), (0, 28)], I4, "Slate", 96, lambda a, z: -1.4 * sm(0.10, 0.02, np.abs(((a * 16 / TAU) % 1.0) - 0.5)) * sm(0, 2, z), dents=0.3, low=20)
    for r, z in ((59, 10), (46.6, 20)):
        p.k.torus(r, 1.4, (0, 0, z - 0.6), 60 if p.hi else 20, 7 if p.hi else 3, mat="Brass")
    p.urn([(0, 28), (22, 28), (24, 31), (15, 38), (12, 52), (16, 66), (27, 74), (30, 78), (28, 81), (20, 79), (0, 78)], I4, "Brass", 72, lambda a, z: 1.0 * np.abs(np.sin(a * 6)) * sm(34, 44, z) * sm(74, 64, z), low=14)
    p.k.lathe([(20, 79.6), (12, 82), (0, 83)], 28 if p.hi else 10, mat="Amber", sh=0.9)
    for i in range(3):
        a = 120 * i + 60
        p.k.sweep(curve([V3(polar(27, a, 78)), V3(polar(42, a + 12, 98)), V3(polar(40, a + 30, 128)), V3(polar(24, a + 46, 146)), V3(polar(19, a + 50, 140))], 26 if p.hi else 8), [3.4, 2.8, 2.2, 1.2], 10 if p.hi else 5, mat="Brass")
        p.k.ball(7, polar(18.6, a + 50, 139), 12 if p.hi else 6, 8 if p.hi else 4, mat="Teal", sh=0.9)
        p.k.volute(RZ(a) @ T(36, 0, 32) @ RX(90), 16, 1.2, 0.13, "Brass", stem=0.4)
    p.k.box((3, 34, 14), M=T(52, 0, 24) @ RY(-30), c=0.6, mat="Brass")
    p.writing(T(53.6, 0, 25) @ RY(60) @ RZ(90), 28, 9, 2)
    p.socket("Item", (0, 0, 112))
    p.lights.append(((0.0, 0.0, 92.0), 0.7))
    p.block((84, 84, 110), (0, 0, 55))
    p.block((84, 84, 110), (0, 0, 55), 45)


PIECES = {
    "Garden1": (Garden1, "Wood", "Top", "raft 640 x 560 with rope rail (open at the front), three great pots with the plants of the Red, Blue and Still brew, brewing table, rain butt, soil, lamp", dict(fine=0.5, yaw=(45, -135), bake=2048)),
    "Garden2": (Garden2, "Wood", "Base", "glasshouse over the back half: frame, glass sides, shelves of seedlings, copper still, hanging pots; front open 480 wide, 172 high", dict(yaw=(45, -135), bake=2048)),
    "Garden2_Roof": (Garden2_Roof, "Wood", "Centre", "its glass roof with an open vent, brass cresting and a wind fish", dict(yaw=(45, -135))),
    "Garden3": (Garden3, "Wood", "Top", "round raft on the garden's left side (Unreal -Y) with a stone ring, bench and an old small tree: trunk, limbs and the hanging lamp", dict(yaw=(45, -135), bake=2048)),
    "Garden3_Crown": (Garden3_Crown, "Kelp", "Centre", "twigs, leaves and lit fruit of the tree", dict(yaw=(45, -135))),
    "Kennel1": (Kennel1, "Wood", "Top", "raft 640 x 560 with woven hurdles, an upturned boat as shelter, straw, cushions, basket, bowls; ways in at the front (gate, 108 wide) and on the left (Unreal -Y) for the run", dict(fine=0.5, yaw=(45, -45), bake=2048)),
    "Kennel1_Gate": (Kennel1_Gate, "Wood", "Base", "the gate. Pivot is the hinge; put it at socket `Gate` of Kennel1; it closes along Unreal -Y, turn it by +100 degrees or so to open", dict(yaw=(30,), bake=512)),
    "Kennel2": (Kennel2, "Wood", "Top", "the run: second raft 640 x 330 on the left (Unreal -Y) with ramp, cask to run through, hoop, poles, lawn, sand box, trough, lamps", dict(yaw=(45, -45), bake=2048)),
    "Kennel3": (Kennel3, "Wood", "Base", "roost, 550 high, in the back corner of raft one: eight-sided gull house on a pile, ladder, perch with a nest, a basket on a line for what the gull brings", dict(yaw=(45, -45), pitch=40, bake=2048)),
    "Dock1": (Dock1, "Wood", "Top", "pier 720 x 252 on piles; +X end joins the harbour. Bollards, steps down on the left (Unreal -Y), crab pots, net, drying fish, two lamps", dict(yaw=(45, 135), bake=2048)),
    "Dock1_Boat": (Dock1_Boat, "Wood", "Centre", "the second boat, 520 long, bow +X. Put it at socket `Boat` of Dock1 (keel at its z 0, water at 26); it may rock", dict(yaw=(45, 135), bake=2048)),
    "Dock2": (Dock2, "Wood", "Top", "raft on the pier's right side (Unreal +Y) with the crane's mast, winch, air pump, diving suit, a crate of finds", dict(yaw=(-45, 45), bake=2048)),
    "Dock2_Arm": (Dock2_Arm, "Wood", "Centre", "the arm, along +X, with a small diving bell on its hook (320 out). Put it at socket `Arm` of Dock1 and turn it round Z; over the water is yaw 90 to 200", dict(yaw=(45, -20), pitch=30)),
    "Dock3": (Dock3, "Wood", "Top", "eight-sided pier head with the mast light, 730 high: ladder, look-out, lamp house, stays, signal cloths", dict(yaw=(45, 135), pitch=36, bake=2048)),
    "Dock3_Lens": (Dock3_Lens, "Brass", "Centre", "the lens. Pivot its middle; put it at socket `Lens` and turn it slowly round Z", dict(yaw=(30,), pitch=20, bake=512)),
    "Museum1": (Museum1, "Wood", "Top", "raft 720 x 800 with one room: three walls 262 high at the back, pages of the field-book, round window, desk with the book, shelves of finds, runner, a gate of two great ribs (opening 560)", dict(fine=0.5, yaw=(45, -45), bake=2048)),
    "Museum1_Roof": (Museum1_Roof, "Slate", "Centre", "hipped roof of slate scales over the back half, with a skylight", dict(yaw=(45, -45), bake=2048)),
    "Museum2": (Museum2, "Wood", "Base", "steps for six cases, cords on brass posts, banners, lamps, the bones of a long fish overhead, an armillary", dict(yaw=(45, -45), pitch=45)),
    "Museum3": (Museum3, "Slate", "Centre", "the dome: it stands on the roof and hides the skylight. Lit windows, brass ribs, slit with the long glass", dict(yaw=(45, -45), pitch=40, bake=2048)),
    "Museum3_Stand": (Museum3_Stand, "Slate", "Base", "stand for the one Storied item; put it at socket `Stand` of Museum3, the item at its socket `Item`", dict(yaw=(45,), bake=1024)),
}


def assembly(place, stage):
    """Names and transforms (Blender's axes) of what stands there at a stage."""
    if place == "garden":
        return [(n, None) for n in ["Garden1"] + ["Garden2", "Garden2_Roof"] * (stage > 1) + ["Garden3", "Garden3_Crown"] * (stage > 2)]
    if place == "kennel":
        return [("Kennel1", None), ("Kennel1_Gate", T(306, -54, 0) @ RZ(-70))] + [("Kennel2", None)] * (stage > 1) + [("Kennel3", None)] * (stage > 2)
    if place == "dock":
        a, b, c = T(-40, 216, -34), T(-120, -258, 0) @ RZ(222), T(-510, 0, 556) @ RZ(20)
        return [("Dock1", None), ("Dock1_Boat", a)] + [("Dock2", None), ("Dock2_Arm", b)] * (stage > 1) + [("Dock3", None), ("Dock3_Lens", c)] * (stage > 2)
    if place == "museum":
        out = [("Museum1", None), ("Museum1_Roof", None)]
        if stage > 1:
            out.append(("Museum2", None))
            for name, x, s in CASES:
                m = T(x, s * 306.0, 10) @ RZ(-90 * s)
                out += [("Case_" + name, m), ("Token_" + name, m)]
        return out + [("Museum3", None), ("Museum3_Stand", T(96, 0, 3))] * (stage > 2)
    import art4b_harbour_things as things
    return things.assembly(place)
