"""Weapons of the harrier, the wickblade and the clockwright. See art4b_weapons_kit.py for the space they are drawn in."""
import math

import numpy as np

import kit_common as kc
import kit_hd_core as core
from art4b_weapons_kit import I4, RX, RY, RZ, SC, T, TAU, X_AXIS, Vector, Matrix, aim, arc, curve, lerp, polar, raw, wob, xz


# ---------------------------------------------------------------- Harrier: bows

def bone(P, N):
    return 0.16 * core.fbm(P * np.array([1, 1, 0.4]), 1.6, 3, 4) - 0.22 * core.sm(0.3, 0.55, core.fbm(P * np.array([1, 1, 0.3]), 2.2, 8, 2))


def tail(k, M, s):
    """The tail of a fish, s high along +Z of M: two lobes with raised rays."""
    lobe = [(0.0, -0.16), (0.10, 0.10), (0.30, 0.36), (0.66, 0.62), (0.86, 1.0), (0.52, 0.86), (0.26, 0.66), (0.0, 0.42)]
    mat = "Brass" if k.rich == 0 else k.T
    k.slab([(x * s, z * s) for x, z in lobe] + [(-x * s, z * s) for x, z in lobe[-2:0:-1]], s * 0.09, s * 0.03, M=M, mat=mat)
    for side in (-1, 1):
        for i, f in enumerate((0.25, 0.55, 0.85)):
            x, z = lerp(0.22, 0.84, f), lerp(0.56, 0.95, f ** 0.8)
            for y in (-1, 1):
                raw(k, [M @ Vector(p) for p in ((0.01 * s * side, y * s * 0.045, 0), (side * x * 0.45 * s, y * s * 0.05, z * 0.62 * s), (side * x * 0.94 * s, y * s * 0.04, z * 0.94 * s))], [s * 0.05, s * 0.036, s * 0.012], k.n(7, 4), mat=k.H if k.rich == 2 or (k.rich == 1 and i == 1) else mat)


def rib_bow(k):
    """Two ribs of something large, a fish's tail at each end."""
    trim = "Brass" if k.rich == 0 else k.T
    belly = k.vary("belly", 14, 0.2)
    ends = []
    for s in (-1, 1):
        pts = [(1, 0, s * 6), (6, 0, s * 15), (belly, 0, s * 31), (belly * 0.62, 0, s * 49), (-7, 0, s * 63), (-17, 0, s * 70), (-20, 0, s * 77)]
        line = curve(pts, 50)
        mark = k.mark()
        raw(k, line, lambda t: 4.1 * (1 - 0.60 * t) * (1 + 0.10 * math.sin(t * 21)), 12, flat=0.72, up=(0, 1, 0), mat="Bone")
        k.ball((7.4, 6.4, 9), (1.5, 0, s * 8), 12, 8, mat="Bone")
        for i in range(6):                                   # stumps where the smaller bones sat
            j = 9 + 5 * i
            d = (line[j + 1] - line[j - 1]).normalized()
            out = Vector((abs(d.z), 0, -d.x * s)).normalized() if abs(d.z) > 0.01 else Vector((1, 0, 0))
            raw(k, [line[j], line[j] + out * (4.2 - 0.25 * i), line[j] + out * (6.6 - 0.5 * i) + Vector((-1.0, 0, s * 2.2))], [1.7, 1.2, 0.5], 9, mat="Bone")
        k.sculpt(mark, 0.5, "Bone", bone, 2, 15000, 1100)
        end = line[-1]
        ends.append(end)
        nock = line[44]
        for j, w in ((7, 4.3), (22, 3.7), (36, 2.9)):
            d = (line[j + 1] - line[j - 1]).normalized()
            m = aim(d, line[j])
            if k.rich == 0:
                k.wind(-1.8, 1.8, w, 0.42, "Linen", M=m)
            else:
                k.lathe([(w * 0.86, -1.8), (w * 1.12, -1.5), (w * 1.02, 0), (w * 1.12, 1.5), (w * 0.86, 1.8)], 20, M=m, mat=trim)
        size = 13 if k.rich == 0 else 17 if k.rich == 1 else 21
        tail(k, T(*end) @ RY(-16 if s > 0 else 196), size)
        k.lathe([(1.5, -2), (2.4, -1.6), (2.0, 0.6), (2.6, 2.0), (1.2, 2.6)], 14, M=aim(line[-1] - line[-5], line[-2]), mat=trim)
        k.sweep([nock + Vector((0, 0, 0)), Vector((-27, 0, 0))], 0.42, 6, mat="Linen" if k.rich == 0 else k.H)
        k.torus(1.6, 0.5, M=T(*nock) @ RY(20 * s), seg=16, mat="Steel")
        if k.rich:
            for i in range(4 if k.rich == 1 else 6):         # fins down the back
                j = 11 + (6 if k.rich == 1 else 4) * i
                d = (line[j + 1] - line[j - 1]).normalized()
                out = Vector((d.z * s, 0, -d.x * s))
                k.leaf(aim(out, line[j] + out * 2.0) @ RZ(0 if s > 0 else 180), (9 if k.rich == 1 else 12) * (1 - 0.08 * i))
            for y in (-1, 1):
                raw(k, [p + Vector((0, y * lerp(3.2, 1.4, i / 49), 0)) for i, p in enumerate(line)][4:46], lambda t: 0.7 * (1 - 0.4 * t), k.n(6, 4), mat=k.H)
    k.grip(-6.5, 6.5, 2.5, M=T(0.4, 0, 0) @ SC(1.0, 0.85, 1))
    for s in (-1, 1):
        k.jewel(T(1.2, s * 2.6, 9.5) @ RX(-90 * s), 1.9, mat="Amber" if k.rich == 0 else k.H)
    k.ball(1.5, (-27, 0, 0), 9, 6, mat="Linen" if k.rich == 0 else k.H)
    k.sweep([(2.6, 0.2, 6.4), (5.0, 1.2, 7.2), (6.4, 0, 7.4)], [0.9, 0.7, 0.5], 7, mat=trim)
    if k.rich == 2:
        k.halo(T(-2, 0, 0) @ RX(90), 31, 200, a0=180, t=1.2, shards=0)
        for s in (-1, 1):
            for i in range(3):
                k.crystal(T(26 - 3 * i, 0, s * (24 + 9 * i)) @ RY(90 - s * 20), 1.0, 7)
    k.light(1, 0, 0)
    k.tip(14, 0, 0)
    k.facts["nock"] = (-27, 0, 0)


def harp_bow(k):
    """Taller above the hand than below it, and strung like a harp."""
    trim = "Brass" if k.rich == 0 else k.T
    top = curve([(0, 0, 5), (7, 0, 16), (13, 0, 34), (10, 0, 56), (-4, 0, 76), (-20, 0, 84), (-32, 0, 78), (-33, 0, 68), (-26, 0, 66)], 70)
    low = curve([(0, 0, -5), (6, 0, -14), (7, 0, -27), (-1, 0, -42), (-14, 0, -51), (-27, 0, -52), (-34, 0, -46), (-31, 0, -39)], 56)
    for line, w in ((top, 4.5), (low, 4.0)):
        k.sweep([line[i] for i in range(0, len(line), 2)], lambda t, w=w: w * (0.86 + 0.25 * math.sin(math.pi * min(1, t * 1.25))) * (1 - 0.55 * max(0, t - 0.62) / 0.38), 12, flat=0.66, up=(0, 1, 0), mat="Wood")
        for y in (-1, 1):                                    # an inlaid line on both flanks
            raw(k, [p + Vector((0, y * w * 0.66 * (0.95 - 0.5 * max(0, i / len(line) - 0.6)), 0)) for i, p in enumerate(line)][3:-6], 0.38, k.n(7, 4), mat=trim if k.rich == 0 else k.H)
        k.ball(5.6 if line is top else 4.8, line[-1], 14, 9, mat=trim)
    count = 7 if k.rich < 2 else 9
    count = k.pick("strings", count, count - 1, count + 1)
    for i in range(count):                                   # strings from the neck down to the lower arm
        f = i / (count - 1)
        a, b = top[int(lerp(47, 60, f))], low[int(lerp(39, 49, f))]
        glow = k.rich == 2 or (k.rich == 1 and i % 2 == 0)
        k.sweep([a, a.lerp(b, 0.5) + Vector((-1.2, 0, 0)), b], 0.36 if not glow else 0.52, 6, mat=(k.H if glow else "Linen") if k.rich else ("Linen" if i else "Steel"))
        for p in (a, b):
            k.lathe([(0.7, -3.0), (1.1, -2.6), (1.1, 2.6), (0.7, 3.0)], 10, M=T(*p) @ RX(90), mat="Steel" if k.rich == 0 else trim)
            k.box((2.6, 0.7, 1.4), (p.x, 3.5, p.z), c=0.2, mat="Steel" if k.rich == 0 else trim)
    k.grip(-6, 6, 2.6, M=SC(1.0, 0.86, 1))
    for z, r in ((9.5, 3.4), (-9.5, 3.2)):
        k.lathe([(r * 0.8, -1.4), (r * 1.06, -1.1), (r * 1.06, 1.1), (r * 0.8, 1.4)], 18, M=T(2.6, 0, z) @ RY(26 if z > 0 else -26) @ SC(1, 0.82, 1), mat=trim)
    if k.rich == 0:
        k.wind(-1.8, 1.8, 3.5, 0.45, M=aim(top[24] - top[22], top[23]) @ SC(1, 0.75, 1))
        k.leaf(T(*top[34]) @ RY(-14), 9, "scroll", mat="Wood")
    else:
        for i in range(5 if k.rich == 1 else 8):             # scrolls that climb the pillar
            j = int(lerp(10, 48, i / (4 if k.rich == 1 else 7)))
            d = (top[j + 1] - top[j - 1]).normalized()
            out = Vector((d.z, 0, -d.x))
            k.leaf(aim(out, top[j] + out * 2.4), (9 if k.rich == 1 else 12) * (0.7 + 0.4 * math.sin(math.pi * i / 6)))
        for i in range(3 if k.rich == 1 else 4):
            j = int(lerp(10, 34, i / 3))
            d = (low[j + 1] - low[j - 1]).normalized()
            out = Vector((-d.z, 0, d.x))
            k.leaf(aim(out, low[j] + out * 2.0) @ RZ(180), 7.5 if k.rich == 1 else 10)
        for y in (-1, 1):
            k.jewel(T(top[-1].x, y * 2.7, top[-1].z) @ RX(-90 * y), 2.0, "dome", k.H, 3)
            k.jewel(T(low[-1].x, y * 2.3, low[-1].z) @ RX(-90 * y), 1.7, "dome", k.H, 3)
        k.crown(T(-20, 0, 86.4), 0.5, 3, 11 if k.rich == 1 else 15, 24, a0=0)
    if k.rich == 2:
        for i in range(4):                                   # the last chord hangs in the air
            f = curve([(-40 - 5 * i, 0, 44 - 6 * i), (-43 - 5 * i, 2, 14), (-40 - 5 * i, 0, -16 + 6 * i)], k.n(16, 7))
            raw(k, f, lambda t: 0.5 * math.sin(math.pi * (0.04 + 0.92 * t)), k.n(6, 4), mat=k.H)
        k.halo(T(-20, 0, 74) @ RX(90), 19, 110, a0=-60, t=1.1)
    k.light(-18, 0, 14)
    k.tip(12, 0, 2)
    k.facts["nock"] = (-24, 0, 0)


# ---------------------------------------------------------------- Harrier: crossbows and guns
# The fist closes on a pistol grip at the origin; the barrel lies at z = 9 and points along +X.

def stock(k, x0=-34, z=6.5, mat="Wood", skeleton=False):
    trim = "Steel" if k.rich == 0 else k.T
    if skeleton:
        k.sweep(curve([(-6, 0, z + 2), (-18, 0, z + 1.4), (x0 + 1, 0, z + 1)], 9), 1.5, 9, mat="Steel")
        k.sweep(curve([(-5, 0, z - 3), (-16, 0, z - 7), (x0 + 1, 0, z - 10)], 9), 1.3, 9, mat="Steel")
        k.box((2.6, 5.4, 15), (x0, 0, z - 4.2), c=0.9, mat=mat)
        k.box((9, 3.6, 2.6), (-20, 0, z + 3.0), c=0.9, mat="Leather")
    else:
        k.slab([(-3, z - 3.4), (-3, z + 3.6), (-12, z + 3.2), (x0 + 6, z + 1.6), (x0, z + 1.2), (x0 - 1.4, z - 6), (x0 - 0.4, z - 12), (x0 + 6, z - 10.6), (-16, z - 4.6), (-8, z - 4.2)], 5.4, 1.5, mat=mat)
        k.slab([(x0 + 0.6, z + 1.8), (x0 - 1.8, z + 1.2), (x0 - 2.8, z - 6), (x0 - 1.4, z - 12.6), (x0 + 1.2, z - 11.6), (x0 + 0.2, z - 6)], 5.8, 0.6, mat=trim)
        if k.rich:
            for y in (-1, 1):
                k.scrollwork(T(x0 + 13, y * 2.8, z - 3.0) @ RX(-90 * y), 14, 7, k.T)
        else:
            k.wind(-2.2, 2.2, 3.9, 0.5, M=T(-13, 0, z - 0.4) @ X_AXIS @ SC(1.0, 0.8, 1))


def pistol(k, mat="Wood", z0=-10):
    trim = "Brass" if k.rich == 0 else k.T
    k.sweep(curve([(1.6, 0, 5.5), (0.6, 0, 1), (-1.0, 0, -5), (-3.0, 0, z0)], 9), [2.9, 2.3, 2.3, 2.7], 12, flat=0.78, up=(1, 0, 0), mat=mat)
    k.lathe([(1.4, -1.4), (2.9, -1.2), (3.0, 0.4), (1.6, 1.3), (0, 1.6)], 14, M=T(-3.2, 0, z0) @ RX(180) @ RY(-12) @ SC(1, 0.82, 1), mat=trim)
    k.sweep(curve([(3.4, 0, 4.2), (8.8, 0, 2.4), (9.6, 0, -1.6), (5.2, 0, -4.6), (0.6, 0, -4.4)], 14), 0.62, 8, flat=1.8, up=(0, 1, 0), mat=trim)
    k.sweep(curve([(5.0, 0, 4.4), (6.0, 0, 1.2), (4.8, 0, -1.4)], 7), [0.9, 0.7, 0.45], 8, mat="Steel")


def bolt(k, M, long_, r=0.8, head=1.0):
    """A bolt along +Z of M, its nock at the origin."""
    trim = "Steel" if k.rich == 0 else k.T
    k.lathe([(r, 0), (r, long_ * 0.9)], 10, M=M, mat="Wood")
    k.blade([(0, long_ * 0.82), (-2.6 * head, long_ * 0.86), (-1.6 * head, long_ * 0.95), (0, long_ * 1.10)], [(0.1, long_ * 0.82), (2.6 * head, long_ * 0.86), (1.6 * head, long_ * 0.95), (0.1, long_ * 1.10)], 1.5 * head, trim if k.rich < 2 else k.H, 16, both=True, fuller=1.2, M=M, nick=0)
    for i in range(3):
        k.plate([(r, 0.6), (r + 2.4, 0.2), (r + 2.4, 5), (r, 8)], 0.28, M=M @ RZ(120 * i + 30) @ RX(90), mat="Cloth" if k.rich == 0 else "Linen")


def jaw_arbalest(k):
    """The jaw of a deep fish does what a steel bow would."""
    trim = "Brass" if k.rich == 0 else k.T
    stock(k)
    pistol(k)
    k.box((62, 6.6, 5.4), (24, 0, 7.6), c=1.2, mat="Wood")
    k.box((60, 2.2, 1.0), (24, 0, 10.6), c=0.3, mat="Steel")
    wide = k.vary("wide", 40, 0.12)
    sides = []
    for s in (-1, 1):
        line = curve([(46, 0, 8), (50, s * 9, 8.6), (49, s * 21, 9.2), (41, s * 32, 9.0), (28, s * wide, 8.4), (22, s * (wide + 4), 8.0)], 46)
        sides.append(line)
        mark = k.mark()
        raw(k, line, lambda t: 3.7 * (1 - 0.62 * t), 12, flat=1.35, up=(0, 0, 1), mat="Bone")
        k.ball((9, 7, 9), (47, s * 3, 8), 12, 9, mat="Bone")
        k.sculpt(mark, 0.55, "Bone", bone, 2, 12000, 900)
        for i in range(9 if k.rich < 2 else 11):             # teeth look forward and in
            j = 5 + int(37 * i / (9 if k.rich < 2 else 11))
            d = (line[j + 1] - line[j - 1]).normalized()
            out = Vector((d.y * s, -d.x * s, 0)).normalized()
            size = (13.5 - 0.75 * i) * (1.0 if i % 2 == 0 else 0.72) * (1.0 if k.rich < 2 else 1.2)
            k.tongue([line[j] + out * 1.2, line[j] + out * size * 0.55 + Vector((0, 0, 0.4)), line[j] + out * size * 1.05 + Vector((0, -s * size * 0.28, 0.2))], (2.0, 1.45, 0.08), 0.7, "Shell" if k.rich < 2 else k.H if i % 2 == 0 else "Shell", up=(0, 0, 1))
        for j, w in ((14, 4.6), (28, 3.6)):
            d = (line[j + 1] - line[j - 1]).normalized()
            k.lathe([(w * 0.8, -1.5), (w, -1.2), (w, 1.2), (w * 0.8, 1.5)], 18, M=aim(d, line[j]) @ SC(1.0, 1.0, 1), mat=trim)
        end = line[-3]
        k.gear(4.0, 12, 1.6, hole=0.4, spokes=4, M=T(end.x, end.y, end.z + 0.2), mat=trim)
        for z in (9.2, 7.0):
            k.sweep([end + Vector((0, 0, z - 8.2)), (4, 0, 11.4)], 0.5, 6, mat="Linen" if k.rich == 0 else k.H)
    k.sweep(curve([(54, -4.4, 7), (66, -4.6, 6), (68, 0, 5.8), (66, 4.6, 6), (54, 4.4, 7)], 16), 1.1, 8, mat="Steel")       # stirrup
    bolt(k, T(4, 0, 12.0) @ X_AXIS, 58, 1.1, 1.6)
    k.box((7, 5, 4.4), (3, 0, 11), c=1.0, mat=trim)          # the nut
    for s in (-1, 1):                                        # windlass
        k.gear(6.6, 16, 1.5, hole=0.3, spokes=5, M=T(-10, s * 5.0, 9) @ RX(90), mat="Steel" if k.rich == 0 else k.T)
        k.sweep([(-10, s * 5.6, 9), (-10, s * 7.6, 9), (-16, s * 8.2, 13.6)], 1.0, 8, mat="Steel")
        k.lathe([(0.9, 0), (1.5, 0.5), (1.5, 4.6), (0.9, 5)], 12, M=T(-16, s * 7.6, 13.6) @ RX(-90 * s), mat="Wood")
        for x in (34, 41):
            k.bolt((x, s * 3.3, 7.4), (0, s, 0), 1.2)
    k.lathe([(2.4, -4.4), (2.4, 4.4)], 14, M=T(-10, 0, 9) @ RX(90), mat="Wood")
    k.wind(-3.4, 3.4, 2.8, 0.45, M=T(-10, 0, 9) @ RX(90))
    if k.rich == 0:
        k.rope(curve([(44, 3, 5), (47, 4.4, 11.6), (50, 0, 13), (47, -4.4, 11.6), (44, -3, 5)], 16), 0.8)
        k.jewel(T(20, 0, 5) @ RX(180), 1.6, "dome", "Amber")
    else:
        k.jewel(T(47, 0, 13.0), 3.4, "star", k.H)
        for s in (-1, 1):
            k.leaf(T(42, s * 4.4, 11) @ RZ(s * 60) @ RY(-20), 10 if k.rich == 1 else 14)
            k.glyphs(T(20, s * 3.4, 7.6) @ RX(-90 * s), 24, 4.0, w=0.3)
            raw(k, [p + Vector((0, 0, 4.0 * (1 - 0.5 * i / 45))) for i, p in enumerate(sides[(s + 1) // 2])][4:42], 0.5, k.n(7, 4), mat=k.H)
        k.crown(T(-10, 0, 13), 2.0, 3, 8, 20)
    if k.rich == 2:
        k.halo(T(59, 0, 9) @ X_AXIS, 13, 80, a0=180, t=1.0)
        k.halo(T(66, 0, 9) @ X_AXIS, 9, 80, a0=0, t=0.8, shards=0)
    k.light(47, 0, 13)
    k.tip(64, 0, 12)


def ratchet_repeater(k):
    """A box of bolts and a lever: slow to fill, quick to empty."""
    trim = "Brass" if k.rich == 0 else k.T
    pistol(k)
    stock(k, -30, skeleton=k.pick("stock", True, False))
    k.box((48, 7.4, 6.4), (18, 0, 7.4), c=1.2, mat="Wood")
    tall = k.vary("tall", 24, 0.15)
    k.box((25, 6.0, tall), (15, 0, 11 + tall / 2), c=1.0, taper=(0.92, 0.86), mat="Wood")
    for x in (3.6, 26.4):
        k.box((2.4, 7.0, tall + 1), (x - (0.6 if x > 10 else -0.6), 0, 11 + tall / 2), c=0.5, taper=(1, 0.86), mat=trim)
    for z in (12, 11 + tall):
        k.box((27, 7.2, 2.2), (15, 0, z), c=0.6, mat=trim)
    for s in (-1, 1):                                        # a window on the bolts that wait
        k.box((16, 0.8, tall * 0.62), (15, s * 2.85, 12 + tall / 2), c=0.2, mat="Slate", sh=0.4)
        for i in range(5):
            z = 14.6 + (tall - 7) * i / 4
            k.lathe([(0.8, 0), (0.8, 13), (1.4, 13.2), (0, 16)], 8, M=T(7.6, s * 3.0, z) @ X_AXIS, mat="Steel" if k.rich == 0 else k.H if i % 2 == 0 or k.rich == 2 else "Steel")
        k.gear(5.8, 16, 1.2, hole=0.3, spokes=4, M=T(-1, s * 4.4, 9) @ RX(90), mat="Steel")
        k.gear(3.4, 10, 1.2, hole=0.35, spokes=0, M=T(7.6, s * 4.4, 6.4) @ RX(90) @ RZ(9), mat=trim)
        for x in (32, 38):
            k.bolt((x, s * 3.7, 7.4), (0, s, 0), 1.1)
    span = k.vary("span", 27, 0.15)
    for z in (5.4, 8.4) if k.rich else (7,):                 # one leaf spring, or two
        for s in (-1, 1):
            line = curve([(41, s * 2, z), (43, s * 10, z), (39, s * 20, z), (31, s * span, z)], 24)
            raw(k, line, lambda t: 1.9 * (1 - 0.4 * t), k.n(10, 6), flat=0.42, up=(0, 0, 1), mat="Steel")
            raw(k, line[:15], lambda t: 1.5 * (1 - 0.3 * t), k.n(10, 6), flat=0.42, up=(0, 0, 1), M=T(-1.1, 0, 0), mat="Steel")
            k.gear(3.2, 10, 1.4, hole=0.4, spokes=0, M=T(31, s * span, z), mat=trim)
            k.sweep([(31, s * span, z), (2, 0, 9.6)], 0.4, 6, mat="Linen" if k.rich == 0 else k.H)
    k.lathe([(3.2, -3), (4.6, -2.6), (4.6, 2.6), (3.2, 3)], 16, M=T(41, 0, 7) @ X_AXIS, mat=trim)
    lever = curve([(-1, 6.4, 9), (-8, 7.4, 17), (-16, 7.4, 23)], 12)
    k.sweep(lever, [1.3, 1.0, 1.0], 8, mat="Steel")
    k.ball(4.0, lever[-1], 12, 8, mat="Wood" if k.rich == 0 else k.H)
    k.lathe([(1.2, 6.0), (2.0, 5.6), (2.0, 7.4), (0, 7.8)], 12, M=T(-1, 0, 9) @ RX(-90), mat=trim)
    bolt(k, T(8, 0, 10.6) @ X_AXIS, 40, 0.8, 1.0)
    k.box((2, 1.0, 3.4), (38, 0, 13.0), c=0.3, mat=trim)
    if k.rich == 0:
        k.wind(-2, 2, 5.0, 0.6, M=T(30, 0, 7.4) @ X_AXIS @ SC(1, 1.0, 1))
        k.tag((26, 3.6, 30), 7)
        k.jewel(T(15, 0, 12 + tall), 2.2, "dome", "Amber")
    else:
        k.jewel(T(15, 0, 12.2 + tall), 3.0, "star", k.H)
        for a in (0, 180):
            k.leaf(T(15, 0, 12 + tall) @ RZ(a) @ T(10, 0, 0) @ RY(24) @ RZ(180), 9 if k.rich == 1 else 13)
        k.leaf(T(44, 0, 8) @ RY(64), 9 if k.rich == 1 else 12, glow=False)
        for s in (-1, 1):
            k.leaf(T(33, s * span * 0.95, 8) @ RZ(90 * s) @ RY(70), 8 if k.rich == 1 else 12)
    if k.rich == 2:
        k.halo(T(15, 0, 12 + tall * 0.5) @ X_AXIS, 21, 150, a0=180, t=1.1)
    k.light(15, 0, 12 + tall)
    k.tip(50, 0, 10)


def reel_lancer(k):
    """A gun that wants its harpoon back."""
    trim = "Brass" if k.rich == 0 else k.T
    A = T(0, 0, 9.5) @ X_AXIS
    pistol(k)
    stock(k, -32, 7, skeleton=k.pick("stock", False, True))
    k.lathe([(4.6, -6), (5.6, -5.4), (5.6, 9), (4.8, 10), (4.4, 12), (3.9, 14), (3.9, 44), (4.9, 45), (5.2, 47), (5.2, 50), (4.2, 51), (2.6, 51), (2.6, 46)], 24, M=A, mat="Steel")
    for x in (18, 27, 36):
        k.lathe([(3.6, -1.1), (4.7, -0.9), (4.7, 0.9), (3.6, 1.1)], 20, closed=True, M=A @ T(0, 0, x), mat=trim)
    R = k.vary("reel", 12.5, 0.12)
    W = T(20, 0, -3.5) @ RX(90)                              # the reel under the barrel, its axle across
    for s in (-1, 1):
        k.lathe([(R * 0.78, -0.7), (R, -0.6), (R * 1.04, 0), (R, 0.6), (R * 0.78, 0.7)], 40, closed=True, M=W @ T(0, 0, s * 4.6), mat=trim)
        for i in range(6):
            k.plate([(2, -1.2), (R * 0.82, -0.8), (R * 0.82, 0.8), (2, 1.2)], 1.0, c=0.2, M=W @ T(0, 0, s * 4.6) @ RZ(60 * i), mat=trim)
        k.lathe([(0, s * 6.6), (3.0, s * 6.2), (3.2, s * 4.2), (0, s * 4.0)][::s], 18, M=W, mat="Steel")
        k.box((2.8, 1.4, 15), (20, s * 6.4, 3.4), c=0.5, mat="Steel")
        k.bolt((20, s * 7.2, -3.5), (0, s, 0), 1.5)
    turns = 6
    for row, rr in enumerate((R * 0.62, R * 0.76)):
        k.rope([W @ Vector(polar(rr, 24 * i, (-1) ** row * lerp(-3.6, 3.6, i / (15 * turns)))) for i in range(15 * turns + 1)], 0.95, mat="Linen")
    k.lathe([(R * 0.55, -4.4), (R * 0.55, 4.4)], 20, M=W, mat="Wood")
    k.sweep([(20, 7.4, -3.5), (20, 9.4, -3.5), (26, 10, -9)], 1.0, 8, mat="Steel")
    k.lathe([(1.0, 0), (1.7, 0.6), (1.7, 5.4), (1.0, 6)], 12, M=T(26, 9.6, -9) @ RX(-90), mat="Wood")
    k.rope(curve([(30, 0, 3), (40, 0, 1), (52, 0, 3), (58, 0, 8)], 18), 0.6)
    # the lance: three prongs
    k.lathe([(1.7, 44), (1.7, 62), (3.2, 63), (3.4, 66), (2.0, 68)], 16, M=A, mat="Steel")
    k.torus(2.2, 0.5, M=T(58, 0, 7.2) @ RX(90), seg=16, mat="Steel")
    for i in range(3):
        m = A @ RZ(120 * i)
        far = 5.2 if k.rich < 2 else 6.4
        k.sweep([m @ Vector(p) for p in ((1, 0, 64), (far, 0, 69), (far + 0.6, 0, 78), (far - 0.4, 0, 86))], [1.5, 1.35, 1.1, 0.8], 9, mat="Steel" if k.rich == 0 else k.T)
        k.blade([(-1.4, 82), (-2.6, 80), (-1.2, 88), (0, 95)], [(1.4, 82), (2.6, 80), (1.2, 88), (0.1, 95)], 1.5, "Steel" if k.rich < 2 else k.H, 16, both=True, fuller=1.2, M=m @ T(far - 0.4, 0, 0) @ RZ(90), nick=0.5)
        k.tongue([m @ Vector((far - 0.2, 0, 90)), m @ Vector((far + 1.6, 0, 85)), m @ Vector((far + 3.8, 0, 80.5))], (0.8, 0.7, 0.06), 0.6, "Steel")
    k.sweep([A @ Vector((0, 0, 66)), A @ Vector((0, 0, 92))], [1.5, 1.1, 0.12], 8, mat="Steel" if k.rich == 0 else k.H)
    k.lathe([(0, -9), (3.8, -8.6), (4.4, -6), (4.0, -4)], 18, M=A, mat=trim)
    k.vial(T(-3, 0, 16.2) @ X_AXIS, 2.6, 15, mat=trim)       # what drives it
    for x in (0, 9):
        k.box((1.6, 3.2, 3), (x, 0, 13.6), c=0.4, mat="Steel")
    if k.rich == 0:
        k.wind(-3, 3, 4.5, 0.55, M=A @ T(0, 0, 40))
        k.dial(T(-2, -5.2, 10) @ RX(90), 2.8, 60)
    else:
        for i in range(3):
            k.leaf(A @ RZ(120 * i + 180) @ T(4.8, 0, 48) @ RY(30) @ RZ(180), 11 if k.rich == 1 else 16)
        for s in (-1, 1):
            k.jewel(W @ (I4 if s > 0 else RX(180)) @ T(0, 0, 6.4), 3.0, "star", k.H)
            k.crown(W @ T(0, 0, s * 4.6), R * 1.0, 8 if k.rich == 1 else 12, 4.6 if k.rich == 1 else 6.5, 90, a0=10, turn=90)
        k.dress(20, 36, 3.95, M=A)
    if k.rich == 2:
        k.halo(A @ T(0, 0, 58), 13, 100, a0=0, t=1.0)
    k.light(4, 0, 16)
    k.tip(95, 0, 9.5)


def float_sling(k):
    """A forked branch, two bands and a glass float from a net."""
    trim = "Brass" if k.rich == 0 else k.T
    wide = k.vary("fork", 14, 0.15)
    mark = k.mark()
    raw(k, curve([(0, 0, -34), (0.4, 0.3, -12), (0, 0, 8), (0, 0, 24)], 24), lambda t: 2.3 + 0.7 * t, 12, mat="Wood")
    for s in (-1, 1):
        raw(k, curve([(0, 0, 21), (0.4, s * 5, 28), (1.5, s * wide * 0.95, 38), (3, s * wide, 50), (5, s * (wide - 2), 60)], 24), [2.7, 2.4, 2.1, 1.8, 1.9], 12, mat="Wood")
        raw(k, [(1.0, s * wide * 0.8, 36), (1.6, s * (wide + 4), 40), (2, s * (wide + 5.5), 44)], [1.6, 1.0, 0.7], 9, mat="Wood")
    k.sculpt(mark, 0.45, "Wood", lambda P, N: 0.26 * core.fbm(P * np.array([1, 1, 0.14]), 1.0, 4, 4) - 0.22 * core.sm(0.25, 0.5, core.fbm(P * np.array([1, 1, 0.16]), 1.5, 9, 2)), 2, 20000, 1500)
    k.grip(-9, 9, 2.75)
    k.pommel(-34, 2.3, k.pick("foot", "ball", "spike", "drum"))
    pouch = Vector((-19, 0, 40))
    for s in (-1, 1):
        for z in (46, 55):
            y = s * (wide - (0.3 if z < 50 else 1.3))
            k.lathe([(1.9, -1.4), (2.6, -1.1), (2.6, 1.1), (1.9, 1.4)], 16, M=T(2.4 if z < 50 else 4, y, z) @ RY(12), mat=trim)
        a = Vector((3, s * wide * 0.96, 51))
        b = pouch + Vector((1.5, s * 5.6, 0.6))
        k.sheet(lambda u, v, a=a, b=b: a.lerp(b, v) + Vector((0, 0, (u - 0.5) * lerp(3.4, 2.6, math.sin(v * math.pi)) - 1.4 * math.sin(v * math.pi))), 3, 12, t=0.5, mat="Leather" if k.rich < 2 else k.H)
        k.wind(-1.3, 1.3, 2.4, 0.36, M=T(3.0, s * wide * 0.99, 51) @ RY(10))
        k.leaf(T(5, s * (wide - 2), 60) @ RX(-s * 14) @ RZ(90 * s), (8, 12, 17)[k.rich], glow=k.rich == 2)
    r = 6.4
    k.ball((9.5, 13.5, 8.5), pouch + Vector((-1.8, 0, -1.6)), 16, 10, mat="Leather", bump=lambda d: 1.0 if d.x < 0.2 and d.z < 0.3 else 0.82)
    k.ball(r * 2, pouch + Vector((2.4, 0, 2.2)), 22, 14, mat="Glass" if k.rich == 0 else k.H, sh=lambda p: 0.8)
    if k.rich == 0:
        k.ball(5.5, pouch + Vector((2.4, 0, 2.2)), 10, 7, mat="Amber")
    c = T(*(pouch + Vector((2.4, 0, 2.2)))) @ RY(30)
    for i in range(4):
        k.rope([c @ RZ(90 * i + 45) @ Vector(((r + 0.25) * math.sin(b), 0, (r + 0.25) * math.cos(b))) for b in np.linspace(0.1, math.pi, 9)], 0.36)
    k.torus(r + 0.3, 0.36, M=c, seg=28, mat="Linen")
    k.wind(19, 26, 3.5, 0.6)
    for i, a in enumerate((20, 140, 250)):                   # more floats at the belt of the fork
        p = Vector(polar(5.4, a, 14 - 2.4 * i))
        k.ball(4.4 - 0.6 * i, p, 12, 8, mat="Glass" if k.rich == 0 else k.H if k.rich == 2 or i == 0 else "Glass")
        k.rope([p + Vector((0, 0, 2)), Vector(polar(3.4, a, 20))], 0.3)
    if k.rich:
        k.collar(28, 3.4, "petal", M=T(0, 0, -11))
        k.dress(-30, -13, 2.4)
        k.jewel(T(3.2, 0, 24) @ X_AXIS, 2.8, mat=k.H)
        for s in (-1, 1):
            raw(k, curve([(2.8, s * 1.5, 24), (3.0, s * 6, 29), (3.7, s * wide * 0.97, 39), (4.8, s * wide, 48)], k.n(18, 8)), 0.5, k.n(7, 4), mat=k.H if k.rich == 2 else k.T)
    if k.rich == 2:
        k.halo(T(5, 0, 51) @ RY(80), wide + 7, 190, a0=0, t=1.1, shards=6)
    k.light(-17, 0, 42)
    k.tip(8, 0, 51)


def eel_whip(k):
    """Joint behind joint, thinner and thinner, hung in two coils beside the hand."""
    trim = "Brass" if k.rich == 0 else k.T
    k.grip(-10, 9, 2.1)
    k.pommel(-12, 2.2, k.pick("foot", "claw", "ball", "spike"))
    k.lathe([(1.9, 8), (3.6, 9.4), (4.0, 12), (3.0, 15), (3.3, 17)], 18, mat=trim)
    R = k.vary("coil", 17, 0.12)
    pts = [Vector((0, 0, 14)), Vector((2, 0, 24)), Vector((10, 0, 34))]
    turns = 2.1
    for i in range(int(turns * 12) + 1):                     # coils in the plane of the knuckles, drifting outward
        a = math.radians(125 - 30 * i)
        rr = R * (1 - 0.13 * i / 12)
        pts.append(Vector((20 + rr * math.cos(a), 2.2 * math.sin(i * 0.26) + (i / 12 - 1) * 5.5, 20 + rr * 1.15 * math.sin(a))))
    pts += [Vector((36, 7, -4)), Vector((40, 6, -20)), Vector((37, 5, -36)), Vector((41, 5, -48))]
    line = curve(pts, 220)
    long_ = [0.0]
    for a, b in zip(line, line[1:]):
        long_.append(long_[-1] + (b - a).length)
    total, at, j = long_[-1], 0.0, 0
    raw(k, line[::2 if k.hi else 4], lambda t: lerp(1.7, 0.5, t), k.n(8, 5), mat="Leather", sh=0.7)
    i = 0
    while at < total - 1:                                    # the joints
        f = at / total
        r = lerp(2.75, 0.95, f ** 0.9)
        while long_[j + 1] < at:
            j += 1
        p = line[j].lerp(line[j + 1], (at - long_[j]) / max(1e-6, long_[j + 1] - long_[j]))
        d = (line[min(219, j + 2)] - line[max(0, j - 1)]).normalized()
        m = aim(d, p)
        metal = k.rich and i % 6 == 5
        kc.Kit.lathe(k, [(r * 0.55, -r * 0.60), (r * 1.10, -r * 0.42), (r * 1.18, 0), (r * 0.88, r * 0.62), (r * 0.5, r * 0.8)], k.n(14, 7), M=m, mat=trim if metal or (k.rich == 0 and i % 9 == 8) else "Leather" if k.rich < 2 else "Basalt", ang=50, wear=0.25)
        if k.rich and i % 6 == 2:
            k.torus(r * 1.02, r * 0.17, M=m @ T(0, 0, r * 0.7), seg=14, sides=5, mat=k.H)
        if k.rich and i % (6 if k.rich == 1 else 3) == 0 and 0.06 < f < 0.93:       # fins on the outer side
            out = (p - Vector((20, p.y, 20)))
            out = (out - d * out.dot(d)).normalized()
            x = d
            M2 = Matrix((( -x.x, out.cross(x).x * -1, out.x, p.x), (-x.y, out.cross(x).y * -1, out.y, p.y), (-x.z, out.cross(x).z * -1, out.z, p.z), (0, 0, 0, 1)))
            k.leaf(M2 @ T(0, 0, r * 0.8), r * (2.8 if k.rich == 1 else 3.8), glow=k.rich == 2)
        at += r * 1.42
        i += 1
    end, d = line[-1], (line[-1] - line[-6]).normalized()
    m = aim(d, end)
    k.lathe([(0.8, -2), (1.9, -1), (2.2, 1), (1.0, 2.4)], 14, M=m, mat=trim)
    if k.rich == 0:
        k.sweep([m @ Vector(p) for p in ((0, 0, 1), (0.4, 0, 6), (3.4, 0, 9), (6.2, 0, 6.4), (5.6, 0, 3.6))], [1.0, 0.9, 0.7, 0.45, 0.06], 8, mat="Steel")
        k.jewel(T(3.6, 0, 12) @ X_AXIS, 1.5, "dome", "Amber")
    else:                                                    # a lure
        k.ball((5.0, 5.0, 7.5), M=m @ T(0, 0, 5.4), seg=16, rows=11, mat=k.H)
        for a in range(5):
            k.tongue([m @ Vector(polar(1.8, 72 * a, 0.6)), m @ Vector(polar(3.4, 72 * a, 5)), m @ Vector(polar(1.2, 72 * a, 12 if k.rich == 1 else 15))], (0.8, 0.7, 0.08), 0.6, trim)
        k.crown(T(0, 0, 12), 3.2, 5, 8 if k.rich == 1 else 12, 42)
    if k.rich == 2:
        k.halo(T(20, 0, 20) @ RX(90), R + 11, 130, a0=-60, t=1.1)
    k.light(*end)
    k.tip(*(end + d * 8))


def bellmouth_gun(k):
    """Short, wide-mouthed, made to be seen from ships."""
    trim = "Steel" if k.rich == 0 else k.T
    A = T(0, 0, 9) @ X_AXIS
    flare = k.vary("flare", 11.5, 0.15)
    mark = k.mark()
    k.slab([(-6, 4.4), (-7.5, 9), (-4, 13), (6, 12.4), (24, 11), (24, 5.6), (8, 4.2)], 7.0, 2.2, mat="Wood")
    k.lathe([(3.6, -8), (4.6, -7.4), (4.6, 4), (3.9, 5.4), (3.7, 16), (4.2, 22), (5.6, 29), (8.4, 36), (flare, 41), (flare + 1.0, 42.4), (flare + 0.4, 43.6), (flare - 1.4, 42.4), (7.0, 36), (4.2, 28), (2.6, 20), (0, 20)], 36, M=A, mat="Brass")
    pistol(k)
    k.sweep(curve([(-3, 0, 6), (-10, 0, 5), (-16, 0, 0), (-18, 0, -8)], 12), [3.0, 2.8, 2.5, 2.9], 12, flat=0.8, up=(0, 1, 0), mat="Wood")
    k.lathe([(2.0, -1.6), (3.6, -1.2), (3.8, 1.0), (2.0, 2.2), (0, 2.6)], 16, M=T(-18.4, 0, -9) @ RX(180) @ RY(-10), mat=trim)
    for x in (8, 19, 30):
        r = 3.8 if x < 20 else 6.2
        k.lathe([(r - 0.4, -1.0), (r + 1.0, -0.8), (r + 1.0, 0.8), (r - 0.4, 1.0)], 24, closed=True, M=A @ T(0, 0, x), mat=trim)
    k.ball(8 if k.rich == 0 else 11, A @ Vector((0, 0, 31)), 16, 10, mat="Amber" if k.rich == 0 else k.H)
    # cock and pan
    k.sweep(curve([(-3, 4.6, 11), (-6.4, 4.8, 16), (-4, 4.8, 20.4), (0.4, 4.8, 19), (1.4, 4.8, 16.6)], 14), [1.6, 1.3, 1.1, 0.9, 0.7], 9, flat=0.7, up=(0, 1, 0), mat="Steel" if k.rich == 0 else k.T)
    k.box((2.6, 1.8, 3.4), (1.6, 4.8, 15), c=0.4, mat="Slate")
    k.lathe([(0, 0), (2.6, 0.4), (3.0, 1.8), (2.0, 2.2), (0, 1.4)], 16, M=T(4.6, 5.2, 11.6), mat=trim)
    k.ball(2.4, (4.6, 5.2, 13.4), 10, 7, mat="Amber" if k.rich == 0 else k.H)
    k.gear(3.6, 12, 1.0, hole=0.3, spokes=4, M=T(-3, 4.0, 9.6) @ RX(90), mat="Steel")
    for i in range(5):                                       # flares in loops along the side
        x = 5 + 4.2 * i
        k.lathe([(0, 0), (1.5, 0.1), (1.5, 6), (1.7, 6.2), (1.7, 7.4), (0, 7.6)], 12, M=T(x, -4.6, 5.6), mat=("Cloth", "Linen", "Cloth", "Linen", "Cloth")[i] if k.rich < 2 else k.H if i % 2 else "Cloth")
    k.box((24, 0.8, 2.0), (13.6, -5.8, 9.0), c=0.3, mat="Leather")
    if k.rich == 0:
        k.wind(-2.4, 2.4, 4.4, 0.55, M=A @ T(0, 0, 13.6))
        k.bail((-18, 0, -13), 2.0)
        k.rope(curve([(-18, 0, -14.6), (-15, 3, -20), (-12, 1, -26), (-15, -1, -31)], 12), 0.5)
    else:
        n = 8 if k.rich == 1 else 12
        k.crown(A @ T(0, 0, 41.6), flare + 0.6, n, 7 if k.rich == 1 else 11, 48, turn=180)
        for i in range(n):
            raw(k, curve([A @ Vector(polar(r, 360 * (i + 0.5) / n, z)) for r, z in ((4.4, 22), (5.9, 29), (8.7, 36), (flare + 0.2, 41))], k.n(12, 6)), 0.42, k.n(7, 4), mat=k.H if i % 2 == 0 or k.rich == 2 else k.T)
        for s in (-1, 1):
            k.scrollwork(T(-9, s * 2.6, 6.4) @ RX(-90 * s), 9, 6, k.T, False)
        k.leaf(T(-6, 0, 13) @ RY(-30), 10 if k.rich == 1 else 14)
        k.tassel((-18, 0, -12), 8)
    if k.rich == 2:
        k.halo(A @ T(0, 0, 48) @ RX(6), flare + 5, 90, a0=0, t=1.0)
        k.halo(A @ T(0, 0, 54) @ RX(-6), flare - 1, 90, a0=180, t=0.8, shards=0)
    k.light(33, 0, 9)
    k.tip(46, 0, 9)


# ---------------------------------------------------------------- Wickblade. Blades stand up along Z, their edge looks to +X.

def hilt(k, r=1.75, foot=-13, styles=("wrap", "cross", "scales", "ribs"), pom=("ball", "claw", "drum", "spike")):
    k.grip(-9, 8, r, k.pick("grip", *styles))
    k.pommel(foot + 2, r * 1.08, k.pick("foot", *pom))


def candle_sword(k):
    """The blade is the flame, and two candles keep it company."""
    trim = "Brass" if k.rich == 0 else k.T
    hilt(k, 1.8)
    w = k.vary("wide", 7.0, 0.15)
    top = k.vary("long", 78, 0.08)
    wave = lambda z, s: w * (1 - 0.62 * (max(0.0, z - 14) / (top - 14)) ** 1.6) + 1.7 * math.sin((z - 14) * 0.25) * s * (1 - 0.3 * (z - 14) / (top - 14))
    zs = list(np.linspace(13, top - 7, 15))
    left = [(-wave(z, 1), z) for z in zs] + [(0.6, top)]
    right = [(wave(z, -1), z) for z in zs] + [(0.8, top)]
    k.blade(left, right, 2.8, "Steel", 66, both=True, fuller=0.42, nick=1.0 if k.rich == 0 else 0.3)
    core_ = curve([(1.7 * math.sin((z - 14) * 0.25) * -0.9, 0, z) for z in zs[:-2]], k.n(40, 14))
    if k.rich:
        for y in (-1, 1):
            raw(k, [p + Vector((0, y * 0.75, 0)) for p in core_], lambda t: 1.15 * (1 - 0.75 * t), k.n(8, 5), flat=0.6, up=(1, 0, 0), mat=k.H)
    # drip pan
    k.lathe([(1.6, 8), (2.8, 8.6), (3.4, 9.6), (7.8, 10.6), (9.0, 12.2), (9.4, 12.4), (9.2, 13.0), (8.6, 12.8), (7.4, 11.5), (3.0, 11.0), (2.4, 13.4), (0, 13.4)], 32, mat=trim, lobe=(lambda a, t: 1 + 0.05 * math.sin(a * 8) * (t > 0.3) * (t < 0.8)) if k.rich else None)
    for s, h in ((-1, 9.5), (1, 6.0)):
        k.candle(T(s * 6.0, 0, 11.6), 1.7, h)
    if k.rich == 2:
        for a, h in ((55, 7.5), (125, 5), (235, 8), (305, 4.4)):
            k.candle(T(*polar(6.4, a, 11.6)), 1.4, h)
    for i in range(k.n(7, 4)):                               # wax that ran over the rim and on the foot of the blade
        d = k.dice("run%d" % i)
        a = d.uniform(0, 360)
        k.sweep([polar(8.4, a, 12.9), polar(9.6, a, 12.2), polar(9.7, a, 11), polar(9.5, a + 3, 11 - d.uniform(1.5, 5))], [0.6, 0.7, 0.55, 0.75], 8, mat="Linen")
    k.lathe([(0, 13), (3.2, 13), (2.8, 15), (0, 16)], 14, M=SC(1.4, 0.8, 1) @ T(0, 0, 0), mat="Linen")
    if k.rich == 0:
        k.wind(14.5, 17, 1.0, 0.3, M=SC(4.6, 1.2, 1)) if False else k.box((9.6, 2.2, 1.6), (0, 0, 16.4), c=0.4, mat="Brass")
    else:
        k.crown(T(0, 0, 11.6), 8.8, 6 if k.rich == 1 else 10, 5.4 if k.rich == 1 else 7.6, 62, turn=180, a0=18)
        k.jewel(T(0, -2.0, 15.8) @ RX(90), 2.1, mat=k.H)
        k.jewel(T(0, 2.0, 15.8) @ RX(-90), 2.1, mat=k.H)
    if k.rich == 2:
        k.edge_light(left, right, 1.5, 0.10, both=True, n=60)
        k.halo(T(0, 0, 30) @ RX(8), 11, 60, a0=90, t=0.8, shards=4)
    k.light(0, 0, 24)
    k.tip(1, 0, top)


def tide_sickle(k):
    """Nearly a full moon, with the hand below it."""
    trim = "Brass" if k.rich == 0 else k.T
    hilt(k, 1.8)
    R = k.vary("moon", 22.5, 0.1)
    c = (9.0, 33.0)
    back = [(c[0] + R * math.cos(math.radians(a)), c[1] + R * math.sin(math.radians(a))) for a in np.linspace(228, -52, 22)]
    c2, r2 = (13.6, 30.4), R * 0.64
    edge = [(c2[0] + r2 * math.cos(math.radians(a)), c2[1] + r2 * math.sin(math.radians(a))) for a in np.linspace(214, -58, 22)]
    edge[-1] = (back[-1][0] - 0.2, back[-1][1] + 0.1)
    k.blade(back, edge, 2.9, "Steel", 70, fuller=0.5, nick=1.4 if k.rich == 0 else 0.5, grow=lambda s: 1.15 - 0.35 * s)
    k.sweep(curve([(0, 0, 7), (0, 0, 13), (-2.4, 0, 18), (back[1][0] + 1, 0, back[1][1])], 12), [2.2, 2.0, 1.9, 1.3], 12, flat=0.75, up=(0, 1, 0), mat=trim if k.rich else "Steel")
    k.collar(9.6, 1.9, "castle", mat=trim)
    line = curve(xz(back), 60)
    mid = Vector((c[0], 0, c[1]))
    if k.rich == 0:
        k.wind(-1.6, 1.6, 2.3, 0.4, M=T(-1.4, 0, 16) @ RY(-28))
        for s in (-1, 1):
            k.rivet((-3.0, s * 1.2, 19.6), (0, s, 0), 0.8)
            k.rivet((-5.6, s * 1.1, 23.4), (0, s, 0), 0.8)
        k.chain(curve([(0, 1.6, -11), (4, 2.4, -14), (6, 1, -20), (4, 0, -25)], 9), 0.9)
        k.leaf(T(*line[8]) @ RY(-120), 6, "wave", mat="Brass")
    else:
        for i in range(6 if k.rich == 1 else 9):             # waves roll round the back
            p = line[int(lerp(8, 48, i / (5 if k.rich == 1 else 8)))]
            out = (p - mid).normalized()
            k.leaf(aim(out, p - out * 0.3) @ RZ(180), (6.8 if k.rich == 1 else 9.6) * (0.65 + 0.45 * math.sin(math.pi * (i + 0.6) / (7 if k.rich == 1 else 10))))
        for y in (-1, 1):
            raw(k, [(p - mid) * 0.90 + mid + Vector((1.2, y * 0.95, -0.4)) for p in line[4:46]], lambda t: 0.45 * (1 - 0.5 * t), k.n(7, 4), mat=k.H)
            k.jewel(T(-2.6, y * 1.7, 18.4) @ RX(-90 * y), 1.9, mat=k.H)
        k.dress(9.8, 13, 1.9) if False else None
    if k.rich == 2:
        k.edge_light(back, edge, 1.5, 0.15, n=70)
        k.ball(9, (c2[0] + 2, 0, c2[1]), 18, 12, mat=k.H, bump=lambda d: 1 + 0.06 * wob(d * 6, 2.0, 5))
        k.halo(T(c2[0] + 2, 0, c2[1]) @ RX(60), 8.6, 40, t=0.6, shards=0)
        k.halo(T(c[0], 0, c[1]) @ RX(90), R + 9, 170, a0=-40, t=1.0, shards=6)
    k.light(c2[0], 0, c2[1])
    k.tip(c[0] + R * 0.95, 0, c[1])


def stevedore_hook(k):
    """The bar lies across the fist and the hook comes out between the fingers."""
    trim = "Brass" if k.rich == 0 else k.T
    k.grip(-8.5, 8.5, 1.95, k.pick("grip", "ribs", "wrap", "cross"), mat="Wood" if k.pick("wood", True, False) else "Leather")
    for s in (-1, 1):
        k.lathe([(1.6, 0), (2.8, 0.6), (3.0, 2.0), (1.8, 3.4), (0, 3.8)], 14, M=T(0, 0, s * 8.6) @ (I4 if s > 0 else RX(180)), mat=trim)
    big = k.vary("hook", 1.0, 0.12)
    path = [(1, 0, 0), (12, 0, 0.6), (22, 0, 5), (34 * big, 0, 8), (45 * big, 0, 0), (46 * big, 0, -14), (36 * big, 0, -23), (25 * big, 0, -20), (21 * big, 0, -12)]
    line = curve(path, 60)
    mark = k.mark()
    raw(k, line, lambda t: 2.9 * (1 - 0.10 * t) if t < 0.72 else 2.9 * 0.93 * (1 - ((t - 0.72) / 0.28) ** 1.5) + 0.06, 12, flat=0.82, up=(0, 1, 0), mat="Steel")
    k.sculpt(mark, 0.34, "Steel", lambda P, N: 0.12 * core.facets(P, 1.8, 5, 0.2, False) + 0.07 * core.fbm(P, 1.4, 3, 3), 2, 14000, 1100)
    inner = [p for p in line[34:58]]                         # its inner side is ground sharp
    ctr = Vector((34 * big, 0, -8))
    k.blade([(p.x, p.z) for p in inner], [((p + (ctr - p).normalized() * lerp(5.4, 1.4, i / 23)).x, (p + (ctr - p).normalized() * lerp(5.4, 1.4, i / 23)).z) for i, p in enumerate(inner)], 2.2, "Steel", 30, fuller=1.0, nick=0.8)
    guard = [(0.6, 0, 9.4), (6, 0, 10.6), (9.8, 0, 6), (10.4, 0, 0), (9.8, 0, -6), (6, 0, -10.6), (0.6, 0, -9.4)]
    k.sweep(curve(guard, 22), [0.9, 1.1, 1.4, 1.5, 1.4, 1.1, 0.9], 10, flat=1.6, up=(0, 1, 0), mat=trim)
    k.lathe([(2.2, -2), (3.4, -1.6), (3.4, 1.6), (2.2, 2)], 18, M=T(11, 0, 0.5) @ X_AXIS, mat=trim)
    k.lathe([(2.1, -1.2), (2.9, -0.9), (2.9, 0.9), (2.1, 1.2)], 16, closed=True, M=T(*line[20]) @ RY(66), mat=trim)
    if k.rich == 0:
        k.wind(-3.5, 3.5, 2.5, 0.5, M=T(17, 0, 2.6) @ RY(66))
        k.rope(curve([(0, 1.5, -11), (3, 2, -16), (1, 3, -22), (4, 2, -27)], 10), 0.5)
        k.tag((17, 0, 0), 6)
    else:
        for i in range(4 if k.rich == 1 else 6):             # scrolls ride the back of the hook
            j = int(lerp(20, 42, i / (3 if k.rich == 1 else 5)))
            d = (line[j + 1] - line[j - 1]).normalized()
            out = Vector((-d.z, 0, d.x))
            k.leaf(aim(out, line[j] + out * 1.8), 7.4 if k.rich == 1 else 10)
        for s in (-1, 1):
            k.leaf(T(8.6, 0, s * 8.0) @ RY(90 - s * 38) @ RZ(90 - 90 * s), 7 if k.rich == 1 else 11, "ray")
            k.jewel(T(10.6, 0, 0) @ RX(-90 * s) @ T(0, 0, 2.4), 1.8, mat=k.H)
        for y in (-1, 1):
            raw(k, [p + Vector((0, y * 2.2, 0)) for p in line[16:46]], 0.55, k.n(7, 4), mat=k.H)
    if k.rich == 2:
        k.edge_light([(p.x, p.z) for p in inner], [((p + (ctr - p).normalized() * lerp(5.6, 1.5, i / 23)).x, (p + (ctr - p).normalized() * lerp(5.6, 1.5, i / 23)).z) for i, p in enumerate(inner)], 1.3, 0.35, n=30)
        k.halo(T(34 * big, 0, -8) @ RX(90), 24, 210, a0=210, t=1.0, shards=5)
    k.light(12, 0, 0)
    k.tip(46 * big, 0, -12)


def wick_fan(k):
    """Nine blades on one pin, half open."""
    trim = "Brass" if k.rich == 0 else k.T
    n = k.pick("blades", 9, 7, 11)
    span = 124
    pin = Vector((0, 0, -7))
    long_ = k.vary("long", 53, 0.08)
    for i in range(n):
        a = lerp(-span / 2, span / 2, i / (n - 1)) + 8
        m = T(*pin) @ RY(a) @ T(0, (i % 2) * 0.7 - 0.35, 0)
        far = long_ * (1 + 0.05 * math.sin(math.pi * i / (n - 1)))
        w = 2.7
        k.blade([(-1.2, -2), (-1.1, 14), (-w, far * 0.62), (-w * 1.05, far * 0.82), (0, far)], [(1.2, -2), (1.1, 14), (w, far * 0.62), (w * 1.05, far * 0.82), (0.1, far)], 0.95, "Steel" if k.rich < 2 or i % 2 else k.T, 26, both=True, fuller=1.25, M=m, nick=0.8, hammer=0.4)
        if k.rich:
            for y in (-1, 1):
                raw(k, [m @ Vector((0, y * 0.62, z)) for z in np.linspace(24, far * 0.88, 5)], [0.5, 0.42, 0.3, 0.2, 0.08], k.n(7, 4), mat=k.H)
            k.ball(1.5, m @ Vector((0, 0, far * 0.60)) + Vector((0, -0.8, 0)), 8, 6, mat=trim)
        if k.rich == 2:
            k.leaf(m @ T(0, 0, far * 0.93) @ RZ(0), 8, "flame")
    r0, r1 = long_ * 0.36, long_ * 0.66                      # the leaf between the blades, pleated

    def leaf(u, v):
        a = math.radians(lerp(-span / 2, span / 2, u) + 8)
        r = lerp(r0, r1 + 1.5 * math.cos(u * (n - 1) * TAU), v)
        return (r * math.sin(a), 1.0 * math.sin(u * (n - 1) * math.pi + math.pi / 2), pin.z + r * math.cos(a))
    k.sheet(leaf, (n - 1) * k.n(5, 4), 6, t=0.4, mat="Cloth" if k.rich < 2 else "Starstone", sh=lambda p: 0.75 + 0.30 * wob(p, 7, 3))
    for v, w in ((0.0, 0.42), (1.0, 0.5)):
        raw(k, [leaf(q / ((n - 1) * 6), v) for q in range((n - 1) * 6 + 1)], w, k.n(6, 4), mat=trim if k.rich < 2 else k.H)
    # two sticks that the hand holds, and the pin
    for s in (-1, 1):
        m = T(*pin) @ RY(s * span / 2 * 0.0) @ T(0, s * 1.5, 0)
        k.slab([(-1.9, -5), (1.9, -5), (2.2, 8), (1.6, 20), (0, 23), (-1.6, 20), (-2.2, 8)], 1.4, 0.45, M=m, mat="Wood" if k.rich == 0 else k.T)
        k.lathe([(0, 0), (2.0, 0.1), (2.2, 0.8), (1.2, 1.5), (0, 1.6)], 16, M=T(pin.x, s * 2.2, pin.z) @ RX(-90 * s), mat=trim)
        if k.rich:
            k.jewel(T(pin.x, s * 3.2, pin.z) @ RX(-90 * s), 1.7, mat=k.H, claws=3)
            k.glyphs(m @ T(0, s * 0.75, 7.5) @ RX(-90 * s) @ RZ(90), 14, 2.6, 5, w=0.22)
    k.grip(-5.5, 7.5, 2.3, "cross", M=SC(1.0, 0.95, 1))
    k.bail((0, 0, -13.6), 1.7, trim)
    k.tassel((0, 0, -15), 8 if k.rich else 6)
    if k.rich == 2:
        k.halo(T(*pin) @ RX(90), long_ * 1.12, 218, a0=-90 - 8, t=1.0, shards=0)
        for i in range(6):
            a = lerp(-50, 66, i / 5)
            k.flame(T(*pin) @ RY(a) @ T(0, 0, long_ * 1.17), 7)
    k.light(8, 0, 25)
    k.tip(6, 0, long_ - 7)


def trimmer_shears(k):
    """What the lamplighter's grandmother cut wicks with. The little box still catches what falls."""
    trim = "Brass" if k.rich == 0 else k.T
    gape = k.vary("gape", 15, 0.25)
    piv = Vector((0, 0, 15))
    for s in (-1, 1):
        m = T(*piv) @ RY(s * gape) @ T(0, s * 0.75, 0)
        k.blade([(-s * 2.2, -5), (-s * 2.7, 6), (-s * 2.6, 24), (-s * 1.3, 40), (s * 0.4, 50)], [(s * 2.0, -4), (s * 2.7, 6), (s * 2.2, 24), (s * 1.6, 40), (s * 0.9, 50)], 1.5, "Steel", 40, fuller=0.6, M=m, nick=1.2 if k.rich == 0 else 0.4)
        q = curve([(0, 0, -4), (s * -1.5, 0, -12), (s * -2.6, 0, -19)], 9)
        k.sweep([m @ p for p in q], [2.0, 1.4, 1.3], 10, flat=0.8, up=(0, 1, 0), mat="Steel" if k.rich == 0 else k.T)
        ring = m @ Vector((s * -4.6, 0, -25.5))
        k.torus(6.4, 1.25, M=T(*ring) @ RX(90) @ SC(0.82, 1.08, 1), seg=30, sides=9, mat=trim)
        k.torus(6.4, 1.6, M=T(*ring) @ RX(90) @ SC(0.82, 1.08, 1) @ RZ(180 if s > 0 else 0), seg=30, sides=8, mat="Leather") if k.rich == 0 and s > 0 else None
        if k.rich:
            for y in (-1, 1):
                raw(k, [m @ Vector((-s * lerp(0.6, 0.2, t), y * 0.75, lerp(4, 40, t))) for t in np.linspace(0, 1, 6)], [0.45, 0.4, 0.35, 0.2, 0.08], k.n(7, 4), mat=k.H)
            for i in range(3 if k.rich == 1 else 5):
                z = 8 + (9 if k.rich == 1 else 6.5) * i
                k.leaf(m @ T(-s * 2.5, 0, z) @ RY(-s * 62) @ RZ(0 if s > 0 else 180), 6.2 if k.rich == 1 else 9)
            k.leaf(T(*ring) @ T(-s * 5.0, 0, -3) @ RY(-s * 100) @ RZ(0 if s > 0 else 180), 6 if k.rich == 1 else 8)
    for y in (-1, 1):
        k.lathe([(0, 0), (2.8, 0.1), (3.0, 0.9), (1.9, 1.7), (0, 1.9)], 18, M=T(piv.x, y * 1.5, piv.z) @ RX(-90 * y), mat=trim)
        if k.rich:
            k.jewel(T(piv.x, y * 3.0, piv.z) @ RX(-90 * y), 2.0, mat=k.H)
        else:
            k.box((4.2, 0.5, 0.7), (piv.x, y * 3.3, piv.z), c=0, mat="Slate")
    m = T(*piv) @ RY(gape) @ T(0, 0.75, 0)                    # snuff box on one blade
    k.box((5.4, 6.4, 13), M=m @ T(-5.0, 0, 21), c=1.0, mat=trim)
    k.box((4.2, 5.0, 1.0), M=m @ T(-5.0, 0, 27.8), c=0.3, mat="Slate", sh=0.4)
    for i in range(3):
        k.box((0.6, 4.6, 1.6), M=m @ T(-7.7, 0, 17.4 + 3.6 * i), c=0, mat="Amber" if k.rich == 0 else k.H)
    k.flame(m @ T(-5.0, 0, 28), 8 if k.rich else 6)
    k.box((2.2, 2.6, 4), (0, 0, 0), c=0.4, mat="Steel")
    k.grip(-7, 6, 1.7, "wrap", M=SC(1.35, 1, 1))
    if k.rich == 0:
        k.rope(curve([(-11, 0, -14.6), (-10, 2, -20), (-6, 2.4, -22), (-4, 1, -28)], 10), 0.45)
    if k.rich == 2:
        k.halo(T(0, 0, 48) @ RY(6), 15, 60, a0=90, t=0.9)
    k.light(0, 0, 36)
    k.tip(0, 0, 60)


def tallow_punch(k):
    """A bar across the fist, a broad blade before it, and wax over everything."""
    trim = "Brass" if k.rich == 0 else k.T
    k.grip(-6, 6, 1.8, k.pick("grip", "cross", "ribs", "wrap"))
    for s in (-1, 1):
        k.sweep(curve([(-17, 0, s * 7.4), (-6, 0, s * 7.8), (0, 0, s * 7.6), (7, 0, s * 7.0), (11, 0, s * 6.4)], 14), [1.1, 1.5, 1.7, 1.6, 1.4], 10, flat=0.7, up=(0, 1, 0), mat=trim)
        k.ball(3.0, (-17.4, 0, s * 7.4), 12, 8, mat=trim)
    k.sheet(lambda u, v: (-14 + 3 * v, 5.4 * math.sin(math.pi * (u - 0.5) * 0.8) + (-0.4), (u - 0.5) * 15), 8, 3, t=0.7, mat="Leather") if False else None
    k.box((4.2, 3.4, 18.5), (12, 0, 0), c=1.2, mat=trim)
    w, L = k.vary("wide", 11.0, 0.12), k.vary("long", 66, 0.08)
    M = T(0, 0, 0) @ RY(90)                                   # the blade runs along +X: its Z becomes X
    left = [(-w * 0.86, 13), (-w, 20), (-w * 0.74, 34), (-w * 0.36, 48), (0, L)]
    right = [(w * 0.86, 13), (w, 20), (w * 0.74, 34), (w * 0.36, 48), (0.2, L)]
    k.blade(left, right, 3.0, "Steel", 44, both=True, fuller=0.45, M=M, nick=1.3 if k.rich == 0 else 0.5)
    raw(k, [Vector((14, 0, 0)), Vector((34, 0, 0)), Vector((L - 6, 0, 0))], [1.5, 1.1, 0.4], k.n(10, 6), flat=0.9, mat="Steel" if k.rich == 0 else k.H)
    # tallow: a crust over the root of the blade and long drips
    mark = k.mark()
    dice = k.dice("tallow")
    for i in range(11):                                      # one even collar of tallow, with long drips out of it
        z = lerp(-9.6, 9.6, i / 10)
        k.ball((dice.uniform(5.0, 6.4), 4.4, 3.6), (14.4 + 0.5 * math.sin(i * 2.1), 0, z), 12, 8, mat="Linen")
    for i in range(9):
        z, y = lerp(-8.6, 8.6, (i + dice.uniform(0.2, 0.8)) / 9), (-1, 1)[i % 2]
        far = dice.uniform(21, 38) if abs(z) < 7 else dice.uniform(19, 26)
        k.sweep([(14, y * 1.7, z), (18, y * 2.0, z * 0.98), (far - 2, y * 1.7, z * 0.92), (far, y * 1.7, z * 0.92)], [1.4, 0.9, 0.62, 1.15], 9, mat="Linen")
    k.sculpt(mark, 0.42, "Linen", None, 4, 11000, 900, sh=1.0)
    for z, h in ((8.6, 6), (-8.6, 5)) if k.rich < 2 else ((8.6, 7), (-8.6, 7)):
        s = 1 if z > 0 else -1
        k.candle(T(12, 0, z + s * 0.6) @ (I4 if s > 0 else RY(180)) @ RY(-s * 0 + 24 * (1 if s > 0 else -1)), 1.9, h)
    if k.rich == 0:
        k.sheet(lambda u, v: (-15.5 + 1.2 * math.sin(v * 3), lerp(-1, 1, u) * 2.2, lerp(-7.4, 7.4, v)), 3, 8, t=0.5, mat="Leather")
        for s in (-1, 1):
            k.wind(-2, 2, 2.1, 0.4, M=T(-8, 0, s * 7.8) @ X_AXIS)
    else:
        for s in (-1, 1):
            for i in range(3 if k.rich == 1 else 5):
                x = -13 + (8 if k.rich == 1 else 5) * i
                k.leaf(T(x, 0, s * 8.6) @ (I4 if s > 0 else RX(180)) @ RY(-36), 6.8 if k.rich == 1 else 10.5)
            k.jewel(T(12, s * 1.8, 0) @ RX(-90 * s), 3.2, mat=k.H)
            k.glyphs(T(30, s * 1.25, 4.0) @ RX(-90 * s), 18, 3.6, 5, w=0.25)
    if k.rich == 2:
        k.edge_light(left, right, 2.1, 0.12, both=True, M=M, n=44)
        k.halo(T(26, 0, 0) @ X_AXIS, 13, 60, a0=0, t=0.9, shards=4)
    k.light(12, 0, 0)
    k.tip(L, 0, 0)


def sawfish_blade(k):
    """The snout of a sawfish, still with its teeth."""
    trim = "Brass" if k.rich == 0 else k.T
    hilt(k, 1.85)
    L = k.vary("long", 66, 0.08)
    mark = k.mark()
    left, right = [(-5.6, 12), (-4.6, 26), (-3.8, 46), (-3.0, L - 5), (-0.6, L)], [(5.6, 12), (4.6, 26), (3.8, 46), (3.0, L - 5), (0.6, L)]
    k.blade(left, right, 4.4, "Bone", 40, both=True, fuller=0.78, nick=0, hammer=0)
    k.sculpt(mark, 0.42, "Bone", lambda P, N: 0.13 * core.fbm(P * np.array([1, 1, 0.35]), 1.3, 3, 4) - 0.18 * core.sm(0.35, 0.6, core.fbm(P * np.array([1, 1, 0.3]), 1.6, 8, 2)), 2, 14000, 1000)
    n = k.pick("teeth", 11, 9, 14)
    for i in range(n):
        z = lerp(16, L - 4.5, i / (n - 1))
        half = np.interp(z, [12, 26, 46, L - 5], [5.4, 4.5, 3.7, 3.0])
        size = lerp(7.0, 4.0, i / (n - 1)) * (1.0 if i % 3 != 1 else 0.82)
        for s in (-1, 1):
            if k.rich == 0 and (i, s) in ((3, 1), (7, -1)):   # some are gone
                k.ball(1.6, (s * half, 0, z), 8, 6, mat="Slate")
                continue
            p = Vector((s * half * 0.9, 0, z + 0.35 * s))
            mat = "Shell" if k.rich < 2 or i % 2 else k.H
            k.tongue([p, p + Vector((s * size * 0.55, 0, size * 0.16)), p + Vector((s * size * 1.1, 0, size * 0.62))], (1.25, 0.95, 0.08), 0.62, mat)
            if k.rich and i % 2 == 0:
                k.lathe([(1.0, -0.8), (1.7, -0.6), (1.6, 0.6), (1.0, 0.9)], 12, M=aim((s, 0, 0.25), p + Vector((s * 0.9, 0, 0.2))) @ SC(1, 0.8, 1), mat=trim)
    k.lathe([(1.7, 7.6), (3.2, 8.4), (3.6, 10.4), (5.0, 12.0), (5.4, 14.4), (3.4, 15.6)], 20, M=SC(1.18, 0.72, 1), mat=trim)
    for s in (-1, 1):
        k.leaf(T(s * 4.6, 0, 11.6) @ RY(s * 74) @ RZ(0 if s < 0 else 180), (8, 11, 15)[k.rich], "fin", glow=k.rich == 2)
        k.jewel(T(0, s * 3.6, 12.6) @ RX(-90 * s), 1.9, mat="Amber" if k.rich == 0 else k.H)
    if k.rich == 0:
        k.wind(17, 21, 1.0, 0.24, M=SC(5.6, 2.4, 1)) if False else k.wind(-1.8, 1.8, 5.4, 0.5, M=T(0, 0, 18.5) @ SC(1, 0.48, 1))
        k.wind(-1.2, 1.2, 4.4, 0.45, M=T(0, 0, 41) @ SC(1, 0.55, 1))
    else:
        for y in (-1, 1):
            raw(k, [Vector((0, y * lerp(1.7, 1.0, t), lerp(17, L - 6, t))) for t in np.linspace(0, 1, 8)], lambda t: 0.8 * (1 - 0.7 * t), k.n(8, 5), mat=k.H)
            k.scrollwork(T(0, y * 1.9, 22) @ RX(-90 * y), 7.5, 8, k.T, False)
        for z in (30, 48):
            w = np.interp(z, [12, 26, 46, L], [5.6, 4.6, 3.8, 2])
            k.lathe([(w * 0.94, -1.1), (w * 1.08, -0.8), (w * 1.08, 0.8), (w * 0.94, 1.1)], 24, closed=True, M=T(0, 0, z) @ SC(1, 0.5, 1), mat=trim)
    if k.rich == 2:
        k.halo(T(0, 0, 40) @ RX(10), 13.5, 60, a0=90, t=0.85, shards=4)
        k.crystal(T(0, 0, L - 0.5), 1.4, 9)
    k.light(0, 0, 13)
    k.tip(0, 0, L)


def halo_ring(k):
    """A ring that is all edge, held by the bar in its middle."""
    trim = "Brass" if k.rich == 0 else k.T
    R = k.vary("ring", 24, 0.1)
    k.grip(-8, 8, 1.8, k.pick("grip", "scales", "wrap", "cross"), M=T(0, 0, 0))
    n = 72
    out = [(R * math.sin(a), R * math.cos(a)) for a in np.linspace(0, TAU, n + 1)]
    wide = lambda a: 5.4 + 1.5 * math.cos(2 * a)
    inn = [((R - wide(a)) * math.sin(a), (R - wide(a)) * math.cos(a)) for a in np.linspace(0, TAU, n + 1)]
    tooth = (lambda s: 1.3 * abs(math.sin(s * math.pi * 12)) ** 3) if k.rich else None
    k.blade(inn, out, 2.0, "Steel", n if k.hi else 72, fuller=0.5, nick=1.3 if k.rich == 0 else 0, grow=lambda s: 1.0, teeth=tooth)
    r = R - 6.6
    k.torus(r, 1.0, M=RX(90), seg=48, sides=9, mat=trim)
    for s in (-1, 1):                                        # the bar's feet
        k.sweep(curve([(0, 0, s * 7), (0, 0, s * 10), (0, 0, s * (R - 6))], 7), [1.8, 1.5, 2.2], 12, mat=trim)
        k.collar(s * 9.4, 1.8, "castle", mat=trim)
        for a in (-38, 38):
            k.sweep(curve([(0, 0, s * 10), (4.5 * math.copysign(1, a), 0, s * 13), (r * math.sin(math.radians(a)), 0, s * r * math.cos(math.radians(a)))], 9), [1.0, 0.8, 0.9], 9, mat=trim)
    spots = [90, -90] if k.rich == 0 else [70, 110, -70, -110] if k.rich == 1 else [60, 90, 120, -60, -90, -120]
    for a in spots:                                          # candles inside the ring, upright
        x, z = r * math.sin(math.radians(a)), r * math.cos(math.radians(a))
        x2 = x - math.copysign(2.6, x)
        k.lathe([(0, -1.2), (1.4, -1.0), (2.9, 0), (3.1, 0.6), (0, 0.4)], 14, at=(x2, 0, z), mat=trim)
        k.candle(T(x2, 0, z + 0.4), 1.5, 5.4 if abs(abs(a) - 90) < 5 else 4.0)
    if k.rich == 0:
        k.wind(-2, 2, 3.4, 0.45, M=T(0.0, 0, -R + 3) @ X_AXIS @ SC(1, 0.55, 1))
        for a in range(0, 360, 45):
            for y in (-1, 1):
                k.rivet(((R - 5.2) * math.sin(math.radians(a + 22)), y * 1.0, (R - 5.2) * math.cos(math.radians(a + 22))), (0, y, 0), 0.8)
    else:
        for i in range(12):
            a = 360 * (i + 0.5) / 12
            size = (6 if k.rich == 1 else 9.5) * (1.0 if i % 3 == 1 else 0.7)
            k.leaf(RY(a) @ T(0, 0, R - 0.6) @ RY(20), size)
        for y in (-1, 1):
            raw(k, [Vector(((R - 3.9) * math.sin(a), y * 0.75, (R - 3.9) * math.cos(a))) for a in np.linspace(0, TAU, k.n(60, 28))], 0.42, k.n(7, 4), mat=k.H)
            for s in (-1, 1):
                k.jewel(T(0, y * 1.7, s * (R - 5)) @ RX(-90 * y), 1.9, mat=k.H)
    if k.rich == 2:
        for s in (0, 180):
            k.halo(RX(90) @ RZ(s), R + 10, 250, a0=0, t=0.9, shards=5)
    k.light(0, 0, 0)
    k.tip(R, 0, 0)


# ---------------------------------------------------------------- Clockwright: things for one hand, Z up, their working side to +X

def handle(k, z1, r=2.1, z0=-26, styles=("pipe", "octagon", "fluted"), mat="Steel"):
    k.shaft(z0, z1, r, k.pick("shaft", *styles), mat)
    k.grip(-10, 9, r * 1.14)
    k.pommel(z0, r)


def jaw_wrench(k):
    """An adjustable wrench for bolts the size of a head."""
    trim = "Brass" if k.rich == 0 else k.T
    wide = k.vary("jaw", 1.0, 0.12)
    k.slab([(-3.0, -24), (3.0, -24), (2.4, -12), (2.4, 12), (3.4, 28), (4.4, 34), (-4.4, 34), (-3.4, 28), (-2.4, 12), (-2.4, -12)], 3.4, 1.2, mat="Steel")
    k.grip(-9, 9, 2.6, M=SC(1.05, 0.86, 1))
    for s in (-1, 1):                                        # the long hollow in the handle
        k.slab([(-1.3, 13), (1.3, 13), (1.7, 28), (-1.7, 28)], 0.5, 0.15, M=T(0, s * 1.75, 0), mat="Slate" if k.rich == 0 else k.H)
    k.torus(4.4, 1.5, M=T(0, 0, -29) @ RX(90), seg=26, sides=9, mat="Steel")
    # head and fixed jaw in one piece, then the sliding jaw and its worm
    mark = k.mark()
    w = wide
    k.slab([(-13 * w, 35), (-6, 30), (6, 31), (17 * w, 36), (18 * w, 42), (10 * w, 45), (-1, 45), (-3.4, 48), (-3.4, 64), (-9, 68), (-16 * w, 66), (-19 * w, 58), (-18 * w, 44)], 7.4, 1.6, mat="Steel")
    k.sculpt(mark, 0.5, "Steel", lambda P, N: 0.13 * core.facets(P, 2.6, 5, 0.16, False) + 0.09 * core.fbm(P, 2.0, 3, 4), 2, 15000, 700)
    mark = k.mark()
    k.slab([(9 * w, 46.4), (18.5 * w, 46.4), (22.5 * w, 52), (22 * w, 62), (17 * w, 69), (9.5 * w, 70), (8.4 * w, 60)], 6.8, 1.5, mat="Steel" if k.rich < 2 else k.T)
    k.sculpt(mark, 0.5, "Steel" if k.rich < 2 else k.T, lambda P, N: 0.13 * core.facets(P, 2.6, 7, 0.16, False) + 0.08 * core.fbm(P, 2.0, 8, 4), 2, 10000, 500)
    for i in range(6):                                       # teeth of the two jaws
        z = 50 + 3.0 * i
        k.box((1.8, 6.6, 1.5), (-2.8, 0, z), c=0.3, M=I4, mat="Steel")
        k.box((1.8, 6.2, 1.5), (8.6 * w, 0, z + 1.2), c=0.3, mat="Steel")
    k.lathe([(3.0, -5.0)] + [(3.0 + (1.0 if i % 2 else 0.0), -4.6 + 0.84 * i) for i in range(12)] + [(3.0, 5.0)], 20, M=T(6 * w, 0, 38.4) @ X_AXIS, mat=trim)
    k.box((17 * w, 8.4, 2.0), (5.5 * w, 0, 44.0), c=0.5, mat=trim)
    for y in (-1, 1):
        k.bolt((-11 * w, y * 3.8, 52), (0, y, 0), 2.2)
        k.ticks(0, 1, (0.1, 0.1, 0.1)) if False else None
        for i in range(8):
            k.box((0.35, 0.4, 2.2 if i % 4 else 3.4), (lerp(-1, 14 * w, i / 7), y * 3.75, 34.2 + (0 if i % 4 else 0.5)), c=0, mat="Slate", sh=0.4)
    if k.rich == 0:
        k.wind(-1.8, 1.8, 3.4, 0.5, M=T(0, 0, 20) @ SC(1, 0.8, 1))
        k.box((9, 0.9, 6), M=T(-12 * w, 3.9, 61) @ RY(14), c=0.3, mat="Rust")
        k.rope(curve([(0, 1.2, -33), (3, 2, -38), (1, 1, -44)], 7), 0.5)
    else:
        for y in (-1, 1):
            k.jewel(T(14.6 * w, y * 3.6, 58) @ RX(-90 * y), 3.0, mat=k.H)
            k.scrollwork(T(-11 * w, y * 3.9, 60) @ RX(-90 * y), 11, 8, k.T, False)
            k.scrollwork(T(-10 * w, y * 3.9, 43) @ RX(-90 * y) @ RZ(180), 11, 8, k.T, False)
        for i in range(4 if k.rich == 1 else 5):
            z = 42 + (7 if k.rich == 1 else 5.6) * i
            k.leaf(T(-18 * w, 0, z) @ RY(-72), 7.6 if k.rich == 1 else 11)
        k.crown(T(0, 0, 32), 3.6, 4, 7, 60, a0=45)
        k.torus(4.4, 0.6, M=T(0, 0, -29) @ RX(90), seg=26, sides=6, mat=k.H)
    if k.rich == 2:
        k.ball(9, (3.0 * w, 0, 59), 16, 11, mat=k.H, bump=lambda d: 1 + 0.08 * wob(d * 6, 2.0, 5))
        k.halo(T(3.0 * w, 0, 59) @ RX(90), 8.0, 60, a0=90, t=0.6, shards=0)
        k.halo(T(2, 0, 55) @ RX(90), 29, 190, a0=-90, t=1.1, shards=6)
    k.light(3, 0, 58)
    k.tip(4, 0, 68)


def sprocket_saw(k):
    """A round saw at the end of an arm, a chain and a crank to turn it."""
    trim = "Brass" if k.rich == 0 else k.T
    k.shaft(-24, 36, 2.1, k.pick("shaft", "octagon", "pipe", "fluted"), "Steel")
    k.grip(-10, 9, 2.4)
    k.pommel(-24, 2.1)
    c = Vector((4, 0, 52))
    R, teeth = k.vary("saw", 18.5, 0.1), k.pick("teeth", 26, 20, 34)
    pts = []
    for i in range(teeth):                                   # raked teeth
        for f, rr in ((0.0, 0.86), (0.55, 0.985), (0.70, 1.0), (0.80, 0.90)):
            pts.append(polar(R * rr, 360 * (i + f) / teeth)[:2])
    inn = [(p[0] * 0.40 / math.hypot(*p) * R, p[1] * 0.40 / math.hypot(*p) * R) for p in pts]
    k.band(pts, inn, 1.3, 0.4, M=T(*c) @ RX(90), mat="Steel")
    for i in range(6):
        k.lathe([(0.8, -0.9), (1.4, -0.85), (1.4, 0.85), (0.8, 0.9)], 12, closed=True, M=T(*c) @ RY(60 * i) @ T(R * 0.62, 0, 0) @ RX(90), mat=trim if k.rich < 2 else k.H)
    k.gear(R * 0.44, 14, 2.6, hole=0.36, spokes=5, M=T(*c) @ RX(90), mat=trim)
    for y in (-1, 1):
        k.lathe([(0, 0), (3.0, 0.2), (3.2, 1.6), (2.0, 2.6), (0, 2.8)], 18, M=T(c.x, y * 1.9, c.z) @ RX(-90 * y), mat="Steel" if k.rich == 0 else k.T)
        k.slab([(-2.4, 30), (2.4, 30), (4.6 + c.x * 0.4, 44), (c.x + 3, c.z + 1), (c.x - 1, c.z + 3.4), (c.x - 4.4, c.z), (-1.8, 42)], 1.2, 0.35, M=T(0, y * 3.0, 0), mat="Steel")
        for z in (33, 40):
            k.bolt((0.6 + (z - 33) * 0.12, y * 3.7, z), (0, y, 0), 1.0)
        k.jewel(T(c.x, y * 4.5, c.z) @ RX(-90 * y), 2.0, "dome", "Amber" if k.rich == 0 else k.H)
    # half a hood over the back
    hood = [polar(R + 2.6, a)[:2] for a in np.linspace(100, 262, k.n(26, 12))]
    inner = [polar(R * 0.70, a)[:2] for a in np.linspace(262, 100, k.n(26, 12))]
    for y in (-1, 1):
        k.plate(hood + inner, 0.8, c=0.25, M=T(c.x, y * 2.1, c.z) @ RX(90), mat=trim if k.rich else "Rust")
        for a in (120, 150, 180, 210, 240):
            p = polar(R + 0.6, a)
            k.rivet((c.x + p[0], y * 2.5, c.z + p[1]), (0, y, 0), 0.8, mat="Steel")
    raw(k, [Vector((c.x + p[0], 0, c.z + p[1])) for p in (polar(R + 2.6, a) for a in np.linspace(98, 264, 30))], 2.4, k.n(10, 6), flat=0.4, up=(0, 1, 0), mat=trim if k.rich else "Rust")
    # chain drive on the side, crank below
    low = Vector((-1, 5.2, 17))
    k.gear(4.2, 11, 1.4, hole=0.35, spokes=4, M=T(*low) @ RX(90), mat=trim)
    hub = Vector((c.x, 5.2, c.z))
    k.gear(5.6, 14, 1.4, hole=0.35, spokes=4, M=T(*hub) @ RX(90), mat=trim)
    d = (hub - low).normalized()
    side = Vector((d.z, 0, -d.x))
    k.chain(curve([low + side * 4.4, hub + side * 5.8, hub + d * 5.8, hub - side * 5.8, low - side * 4.4, low - d * 4.4, low + side * 4.4], 70), 1.15, mat="Steel")
    k.sweep([(-1, 5.8, 17), (-1, 7.6, 17), (-7, 8.0, 13)], 0.9, 8, mat="Steel")
    k.lathe([(0.8, 0), (1.5, 0.5), (1.5, 4.4), (0.8, 5)], 12, M=T(-7, 7.6, 13) @ RX(-90), mat="Wood")
    if k.rich == 0:
        k.wind(24, 29, 2.5, 0.5)
        k.box((8, 0.7, 5), M=T(-6, 2.7, 60) @ RY(-30), c=0.2, mat="Steel")
    else:
        for i in range(5 if k.rich == 1 else 7):             # flames blow off the hood
            a = lerp(112, 250, i / (4 if k.rich == 1 else 6))
            p = polar(R + 3.0, a)
            k.leaf(T(c.x + p[0], 0, c.z + p[1]) @ RY(90 - a) @ RZ(180), (8 if k.rich == 1 else 12.5) * (0.75 + 0.3 * math.sin(math.pi * i / 5)))
        k.torus(R * 0.52, 0.45, M=T(c.x, 0.8, c.z) @ RX(90), seg=44, mat=k.H)
        k.torus(R * 0.52, 0.45, M=T(c.x, -0.8, c.z) @ RX(90), seg=44, mat=k.H)
        k.dress(20, 30, 2.1)
    if k.rich == 2:
        for i in range(teeth):                               # sparks at the teeth
            if i % 2 == 0:
                a = 360 * (i + 0.68) / teeth
                p = polar(R * 0.965, a)
                k.ball(1.5, (c.x + p[0], 0, c.z + p[1]), 8, 6, mat=k.H)
        k.halo(T(*c) @ RX(90), R + 7, 200, a0=170, t=1.0, shards=5)
    k.light(*c)
    k.tip(c.x + R, 0, c.z)


def coil_rod(k):
    """Copper wound round a pillar of insulators under a ring."""
    trim = "Steel" if k.rich == 0 else k.T
    k.shaft(-26, 10, 2.0, k.pick("shaft", "fluted", "pipe", "octagon"), "Wood")
    k.grip(-10, 9, 2.4)
    k.pommel(-26, 2.1)
    k.lathe([(2.2, 9), (5.8, 10.4), (6.6, 12), (6.6, 14.6), (5.4, 16), (3.0, 16.6)], 24, mat=trim)
    for i in range(6):
        k.bolt(polar(5.2, 60 * i, 15.4), (0, 0, 1), 0.9, mat="Brass")
    n = k.pick("discs", 4, 3, 5)
    top = 50
    prof = [(2.0, 16)]                                       # glazed insulators
    for i in range(n):
        z0, h = lerp(16, 26, i / n), 10 / n
        prof += [(3.0, z0 + h * 0.1), (5.4, z0 + h * 0.3), (5.8, z0 + h * 0.55), (3.4, z0 + h * 0.85)]
    k.lathe(prof + [(2.4, 26.6)], 24, mat="Shell")
    k.lathe([(2.9, 26), (2.9, top)], 18, mat="Slate")
    turns = k.pick("turns", 15, 11, 19)
    steps = k.n(20, 9)
    raw(k, [Vector(polar(3.9, 360 * i / steps, lerp(27.4, top - 1.2, i / (turns * steps)))) for i in range(turns * steps + 1)], 0.72, k.n(8, 4), mat="Brass")
    raw(k, [Vector(polar(8.2 - 1.6 * i / (4 * steps), 360 * i / steps, lerp(18, 27, i / (4 * steps)))) for i in range(4 * steps + 1)], 0.85, k.n(9, 5), mat="Brass" if k.rich == 0 else k.T)
    for a in (0, 120, 240):
        k.sweep([polar(6.0, a, 14), polar(8.4, a, 18), polar(7.0, a, 27)], 0.7, 8, mat="Wood")
    k.lathe([(2.6, top - 1), (4.6, top), (5.0, top + 1.6), (3.0, top + 3), (1.8, top + 4)], 20, mat=trim)
    R = k.vary("ring", 11.5, 0.12)
    zt = top + 8
    k.torus(R, 3.1, (0, 0, zt), 44, 12, mat="Steel" if k.rich == 0 else k.T)
    for i in range(4):
        k.sweep([(0, 0, top + 3), polar(R * 0.5, 90 * i + 45, zt - 1.4), polar(R - 2, 90 * i + 45, zt)], [1.6, 1.0, 0.9], 9, mat=trim)
    k.lathe([(1.6, top + 2), (1.4, zt + 5), (2.6, zt + 6)], 14, mat=trim)
    k.ball(7, (0, 0, zt + 9), 16, 11, mat="Brass" if k.rich == 0 else k.H)
    # spark gap
    for s in (-1, 1):
        k.sweep(curve([(s * 5.6, 0, 13), (s * 12, 0, 16), (s * 13.4, 0, 26), (s * 10.6, 0, 34)], 12), 0.7, 8, mat=trim)
        k.ball(3.4, (s * 10.2, 0, 35.4), 12, 9, mat="Brass" if k.rich == 0 else k.H)
    if k.rich == 0:
        k.wind(11, 14, 6.8, 0.45)
        k.dial(T(6.6, 0, 13.2) @ X_AXIS, 2.6, 30)
        k.dress(-23, -12, 2.0)
        k.flame(T(0, 0, zt + 12), 6, "Amber")
    else:
        k.crown(T(0, 0, zt + 2), R + 0.6, 6 if k.rich == 1 else 10, 7.5 if k.rich == 1 else 12, 30, turn=180)
        k.torus(R + 3.0, 0.5, (0, 0, zt), 48, 6, mat=k.H)
        k.dress(-23, -12, 2.0)
        dice = k.dice("arc")
        arcs = 2 if k.rich == 1 else 6
        for i in range(arcs):                                # frozen lightning
            a0 = 360 * i / arcs + 20
            pts = [Vector(polar(lerp(R + 2, 4.5, q / 7) + (dice.uniform(-2.2, 2.2) if 0 < q < 7 else 0), a0 + 14 * dice.uniform(-1, 1), lerp(zt - 2.4, 30, q / 7) + dice.uniform(-1, 1))) for q in range(8)]
            raw(k, pts, lambda t: 0.55 * (1 - 0.55 * t), 5, mat=k.H)
    if k.rich == 2:
        k.halo(T(0, 0, zt + 9) @ RX(16), 13, 50, a0=0, t=0.9)
        k.halo(T(0, 0, 38) @ RX(-10), 15.5, 80, a0=180, t=0.8, shards=0)
    k.light(0, 0, zt + 9)
    k.tip(0, 0, zt + 14)


def ward_cleaver(k):
    """The heavy blade of a turnkey: the back is cut like the wards of a great lock."""
    trim = "Brass" if k.rich == 0 else k.T
    k.grip(-9, 9, 2.2)
    # a bow of four small wheels at the foot
    k.lathe([(2.0, -9), (3.4, -10), (3.4, -12), (2.0, -13)], 16, mat=trim)
    for a in (0, 90, 180) if True else ():
        q = Vector((6.0 * math.cos(math.radians(a + 180)), 0, -17.5 + 6.0 * math.sin(math.radians(a + 180))))
        k.gear(4.9, 11, 1.8, hole=0.36, spokes=4, M=T(*q) @ RX(90) @ RZ(a), mat=trim)
        for y in (-1, 1):
            k.lathe([(0, 0), (1.7, 0), (1.4, 1.2), (0, 1.5)], 12, M=T(q.x, y * 1.0, q.z) @ RX(-90 * y), mat="Steel" if k.rich == 0 else k.H)
    k.ball(5, (0, 0, -16.5), 12, 8, mat=trim)
    L = k.vary("long", 64, 0.06)
    # slots like wards: each a mouth in the back that widens inside
    way = k.pick("wards", 0, 1, 2)
    z = 20.0
    back = [(-7, 14)]
    shapes = ([("T", 5.4), ("L", 5.0), ("T", 6.0), ("I", 4.2)], [("L", 5.6), ("I", 4.0), ("L", 5.6), ("T", 5.6)], [("I", 4), ("T", 7), ("I", 4), ("T", 5)])[way]
    for what, h in shapes:
        back += [(-7, z)]
        if what == "T":
            back += [(-2.5, z), (-2.5, z - 1.6), (1.2, z - 1.6), (1.2, z + h + 0.2), (-2.5, z + h + 0.2), (-2.5, z + h - 1.6), (-7, z + h - 1.6)]
        elif what == "L":
            back += [(1.0, z), (1.0, z + h), (-2.4, z + h), (-2.4, z + h - 2.4), (-7, z + h - 2.4)]
        else:
            back += [(0.4, z), (0.4, z + h - 1.4), (-7, z + h - 1.4)]
        z += h + 3.6
    back += [(-7, L - 3), (-4, L)]
    k.slab([(p[0], p[1]) for p in back] + [(6.6, L - 4), (7.4, 40), (6.6, 18), (4, 13)], 2.6, 0.55, mat="Steel")
    b2, e2 = [(5.0, 14), (6.2, 26), (6.8, 42), (6.0, L - 6), (-2.5, L - 0.8)], [(8.8, 13), (12.2, 26), (13.2, 42), (12.0, L - 8), (-3.8, L + 4.4)]
    k.blade(b2, e2, 2.7, "Steel", 46, fuller=0.92, nick=1.4 if k.rich == 0 else 0.5)
    k.box((17, 4.2, 4.4), (0.4, 0, 12.0), c=1.0, mat=trim)
    k.lathe([(2.2, 8.6), (3.2, 9.2), (3.4, 10.4), (2.6, 11)], 16, mat=trim)
    for y in (-1, 1):
        for zz in (18, 36, 54):
            k.rivet((3.6, y * 1.3, zz), (0, y, 0), 0.95, mat=trim)
        k.plate([polar(2.4, 30 * i)[:2] for i in range(12)], 0.5, M=T(4.3, y * 1.4, 27) @ RX(90), mat="Slate") if k.rich == 0 else k.jewel(T(3.8, y * 1.3, 27) @ RX(-90 * y), 2.4, mat=k.H)
        k.slab([(3.7, 25), (4.9, 25), (5.4, 20.6), (3.2, 20.6)], 0.5, 0.1, M=T(0, y * 1.35, 0), mat="Slate") if k.rich == 0 else None
    if k.rich == 0:
        k.wind(-1.6, 1.6, 6.0, 0.5, M=T(3.0, 0, 46) @ SC(1.55, 0.42, 1))
        k.chain(curve([(0, 1, -19), (4, 2, -23), (8, 1, -21), (10, 0, -27), (8, 0, -33)], 14), 0.95)
    else:
        for y in (-1, 1):
            k.glyphs(T(4.6, y * 1.4, 45) @ RX(-90 * y) @ RZ(90), 26, 4.0, 7, w=0.30)
            raw(k, curve([(e[0] - 3.6, y * 1.42, e[1]) for e in e2[:4]], k.n(24, 10)), 0.4, k.n(7, 4), mat=k.H if k.rich == 2 else k.T)
        for s in (-1, 1):
            k.leaf(T(s * 8.4, 0, 12) @ RY(s * 78) @ RZ(0 if s < 0 else 180), 7.5 if k.rich == 1 else 11)
        for zz in (17.5, 31, 44, 57) if k.rich == 2 else (17.5, 57):
            k.leaf(T(-6.6, 0, zz) @ RY(-70), 6 if k.rich == 1 else 9, "ray")
    if k.rich == 2:
        k.edge_light(b2, e2, 2.0, 0.22, n=46)
        k.halo(T(0, 0, 38) @ RX(90), 27, 230, a0=0, t=1.0, shards=0)
        for i in range(4):                                   # a lock's tumblers that follow the blade
            k.box((3.2, 2.2, 6), M=T(-15 - 1.5 * math.sin(i * 2), 0, 22 + 10 * i) @ RY(10 * math.sin(i * 3)), c=0.6, mat=k.H if i % 2 else k.T)
    k.light(4, 0, 27)
    k.tip(12, 0, L - 10)


def spring_glove(k):
    """A gauntlet with a second fist that leaves and comes back."""
    trim = "Brass" if k.rich == 0 else k.T
    A = X_AXIS
    k.grip(-5.5, 5.5, 1.7, "ribs")
    for s in (-1, 1):                                        # frame round the hand
        k.sweep(curve([(-9, 0, s * 7.8), (0, 0, s * 8.0), (7, 0, s * 7.2)], 9), 1.3, 9, flat=1.6, up=(0, 1, 0), mat=trim)
        k.lathe([(1.4, 5.0), (2.4, 5.4), (2.4, 7), (1.4, 7.4)], 14, M=I4 if s > 0 else RX(180), mat=trim)
    # sleeve
    k.lathe([(8.2, -9), (8.8, -9.8), (9.6, -14), (10.6, -22), (11.8, -28), (12.6, -29), (12.0, -30.4), (10.8, -29), (9.4, -21), (8.0, -13), (7.4, -9)], 32, closed=True, M=A, mat=trim)
    for x, r in ((-12, 9.4), (-20, 10.6)):
        k.lathe([(r - 0.4, -1.4), (r + 0.9, -1.1), (r + 0.9, 1.1), (r - 0.4, 1.4)], 32, closed=True, M=A @ T(0, 0, x), mat="Leather" if k.rich == 0 else "Steel")
        k.box((3.4, 3.4, 1.6), (x, 0, r + 1.0), c=0.5, mat="Steel")
    for i in range(12):
        k.rivet(A @ Vector(polar(12.3, 30 * i, -27.6)), A.to_3x3() @ Vector(polar(1, 30 * i)), 0.8, mat="Steel")
    # base plate, spring, rods
    k.lathe([(3, 6.4), (8.6, 6.6), (9.2, 7.6), (9.2, 9.4), (8.2, 10.2), (3, 10.4)], 32, M=A, mat="Steel")
    out = k.vary("throw", 27, 0.12)
    k.coil((10, 0, 0), (out, 0, 0), 5.6, k.pick("turns", 5, 4, 7), 1.15, mat="Steel" if k.rich < 2 else k.T)
    k.lathe([(2.2, 9), (2.2, out)], 16, M=A, mat="Steel" if k.rich == 0 else k.H)
    for i in range(3):
        k.lathe([(0.8, 9), (0.8, out)], 10, M=A @ RZ(120 * i + 60) @ T(7.6, 0, 0), mat=trim)
    # the fist: four fingers and a thumb, cast and hammered
    x = out
    body = "Steel" if k.rich < 2 else k.T
    k.lathe([(4, 0), (8.6, 0.4), (9.2, 2), (8.2, 4)], 24, M=T(x - 1, 0, 0) @ A, mat=trim)
    mark = k.mark()
    k.box((13, 15, 18), (x + 8, 0, 0), c=3.6, mat=body)
    for i in range(4):
        z = 6.9 - 4.6 * i
        k.box((8.5, 14.5, 4.5), (x + 16.6 - 0.5 * abs(i - 1), -0.6, z), c=1.9, mat=body)
        k.ball((6.0, 6.0, 4.8), (x + 19.6 - 0.5 * abs(i - 1), 4.6, z), 14, 9, mat=body)
    k.sweep([(x + 6, -8, 7), (x + 14, -10.4, 5.4), (x + 20, -8.4, 1.4)], [2.6, 2.7, 2.2], 12, mat=body)
    k.sculpt(mark, 0.55, body, lambda P, N: 0.18 * core.facets(P, 2.6, 5, 0.16, False) + 0.08 * core.fbm(P, 2.0, 3, 4), 1, 24000, 2000)
    for i in range(4):                                       # knuckle dusters
        z = 6.9 - 4.6 * i
        if k.rich == 0:
            k.bolt((x + 21.2 - 0.5 * abs(i - 1), 0.4, z), (1, 0, 0), 1.7)
        else:
            k.leaf(T(x + 20 - 0.5 * abs(i - 1), 0.6, z) @ X_AXIS, 7 if k.rich == 1 else 10, "ray", glow=False)
            k.jewel(T(x + 10, 7.6, z) @ RX(-90), 1.4, "dome", k.H, 0)
    k.dial(T(-20, 0, 12.6) @ RY(0), 3.6, 50, rim=trim) if k.rich == 0 else k.jewel(T(-20, 0, 12.0), 3.8, "star", k.H)
    k.gear(6.0, 14, 1.4, hole=0.35, spokes=5, M=T(-14, -11.0, 0) @ RX(90), mat="Steel")
    k.gear(3.8, 10, 1.4, hole=0.35, spokes=0, M=T(-4.8, -10.4, 1.0) @ RX(90), mat=trim)
    k.sweep(curve([(-22, -9, 6), (-12, -10, 10), (0, -8.4, 10.6), (7.6, -5, 7)], 14), 1.2, 9, mat="Steel" if k.rich == 0 else k.H)
    if k.rich == 0:
        k.wind(-1.6, 1.6, 11.4, 0.6, M=T(-24.6, 0, 0) @ A)
        k.jewel(T(x + 7, 7.4, 0) @ RX(-90), 2.6, "dome", "Amber")
    else:
        k.crown(A @ T(0, 0, -28), 12, 7 if k.rich == 1 else 11, 7 if k.rich == 1 else 11, 128, turn=180, motif="feather")
        k.torus(8.9, 0.6, M=T(x + 0.8, 0, 0) @ A, seg=40, mat=k.H)
    if k.rich == 2:
        k.halo(T(x + 10, 0, 0) @ A, 16, 70, a0=180, t=1.0)
        k.halo(T((10 + out) / 2, 0, 0) @ A, 10.5, 60, a0=0, t=0.7, shards=0)
    k.light(out - 6, 0, 0)
    k.tip(x + 24, 0, 0)


def drum_riveter(k):
    """Six rivets hot, forty more in the belt."""
    trim = "Brass" if k.rich == 0 else k.T
    A = T(0, 0, 10) @ X_AXIS
    pistol(k)
    R = k.vary("drum", 9.0, 0.1)
    k.box((17, 7, 5), (2, 0, 5.4), c=1.2, mat="Steel")
    for x in (-2, 17.4):
        k.lathe([(2, -1.2), (R + 0.6, -1.0), (R + 0.9, 0), (R + 0.6, 1.0), (2, 1.2)], 36, M=A @ T(0, 0, x), mat="Steel")
    k.lathe([(R - 1.6, 0), (R - 0.6, 1), (R - 0.6, 15), (R - 1.6, 16)], 12, M=A, mat=trim)
    for i in range(8):                                       # chambers round the drum
        m = A @ RZ(45 * i) @ T(R - 0.2, 0, 0)
        k.lathe([(2.0, 0.4), (2.5, 1.2), (2.5, 14), (2.0, 15)], 14, M=m, mat=trim)
        k.lathe([(0, 15), (1.6, 15), (1.9, 16.8), (1.2, 18.4), (0, 18.8)], 12, M=m, mat="Amber" if k.rich == 0 and i % 3 == 0 else "Steel" if k.rich == 0 else k.H)
    # barrel in a jacket with fins
    k.lathe([(4.6, 18), (4.6, 22), (3.5, 23), (3.5, 42), (4.8, 43), (5.4, 45), (5.4, 48), (4.4, 49.4), (2.4, 49.4), (2.4, 42)], 24, M=A, mat="Steel")
    for i in range(6):
        k.lathe([(3.4, -0.5), (6.2 - 0.25 * i, -0.4), (6.2 - 0.25 * i, 0.4), (3.4, 0.5)], 24, closed=True, M=A @ T(0, 0, 25 + 2.8 * i), mat=trim)
    k.lathe([(0, 49), (1.7, 49), (1.9, 51), (1.1, 53), (0, 53.4)], 14, M=A, mat="Amber" if k.rich == 0 else k.H)
    # boiler behind, with gauge, chimney and a pipe
    k.lathe([(0, -21), (3.6, -20.6), (6.2, -18), (6.8, -14), (6.8, -6), (5.6, -3.2), (3, -2.4)], 28, M=A, mat="Brass" if k.rich < 2 else "Steel")
    for x in (-16, -7.5):
        k.lathe([(6.5, -0.8), (7.5, -0.6), (7.5, 0.6), (6.5, 0.8)], 28, closed=True, M=A @ T(0, 0, x), mat="Steel")
        for i in range(10):
            k.rivet(A @ Vector(polar(7.5, 36 * i, x)), A.to_3x3() @ Vector(polar(1, 36 * i)), 0.65)
    k.lathe([(1.7, 15.6), (1.7, 22), (2.7, 23), (2.9, 25), (1.9, 25.4), (1.4, 23)], 16, at=(-12, 0, 0), mat="Steel" if k.rich == 0 else k.T)
    k.dial(T(-20.6, 0, 11.4) @ RY(-78), 3.2, 40, rim=trim)
    k.sweep(curve([(-8, 5.6, 14), (-4, 9.4, 17), (8, 10.4, 21), (19, 5, 16), (21, 2, 14)], 22), 1.1, 9, mat="Brass" if k.rich == 0 else k.T)
    # the belt that hangs from the drum
    line = curve([(8, -R - 1, 8), (9, -R - 4, 2), (7, -R - 3, -6), (4, -R + 1, -12), (7, -R + 3, -18)], 24)
    raw(k, line, 1.7, k.n(8, 5), flat=0.22, up=(1, 0, 0), mat="Leather")
    for i in range(1, 23, 2):
        d = (line[min(23, i + 1)] - line[i - 1]).normalized()
        out = d.cross(Vector((1, 0, 0))).normalized()
        k.lathe([(0, -2.6), (0.8, -2.5), (0.8, 2.2), (1.3, 2.4), (1.1, 3.3), (0, 3.6)], 10, M=T(*(line[i] + out * 0.6)) @ X_AXIS, mat="Steel" if k.rich == 0 or i % 4 != 1 else k.H)
    k.sweep(curve([(24, 0, 5), (27, 0, -1), (26, 0, -7)], 9), [1.9, 1.7, 2.0], 11, mat="Wood")
    k.lathe([(1.4, -1), (2.4, -0.8), (2.4, 0.6), (0, 1.4)], 12, M=T(26, 0, -7.6) @ RX(180), mat=trim)
    if k.rich == 0:
        k.wind(-1.8, 1.8, 4.0, 0.5, M=A @ T(0, 0, 40.4))
        k.box((7, 5, 0.8), M=A @ T(0, 0, -11) @ RZ(20) @ T(6.9, 0, 0) @ RY(90), c=0.2, mat="Rust")
    else:
        for i in range(3 if k.rich == 1 else 5):
            k.leaf(A @ RZ(360 * i / (3 if k.rich == 1 else 5) + 180) @ T(5.2, 0, 46) @ RY(16) @ RZ(180), 8.5 if k.rich == 1 else 12.5)
        k.leaf(T(-18, 0, 15) @ RY(-34), 9 if k.rich == 1 else 13)
        for s in (-1, 1):
            k.jewel(A @ T(0, 0, -11.6) @ RZ(90 * s) @ T(6.8, 0, 0) @ RY(90), 2.4, mat=k.H)
        for x in (-2, 17.4):
            k.torus(R + 0.9, 0.42, M=A @ T(0, 0, x), seg=48, mat=k.H)
    if k.rich == 2:
        k.halo(A @ T(0, 0, 8), R + 7, 70, a0=0, t=1.0)
        k.halo(A @ T(0, 0, 52), 9, 90, a0=180, t=0.8, shards=0)
        k.flame(T(-12, 0, 25), 9)
    k.light(50, 0, 10)
    k.tip(54, 0, 10)


def pendulum_mace(k):
    """Out of the tallest clock there was. Five rods, so that no season changes its beat."""
    trim = "Steel" if k.rich == 0 else k.T
    k.grip(-10, 9, 2.2)
    k.lathe([(2.0, -10), (3.4, -11), (2.6, -13), (1.6, -14)], 14, mat=trim)
    k.slab([(-1.0, -26), (1.0, -26), (1.6, -13), (-1.6, -13)], 0.9, 0.2, mat="Steel")          # the spring it hung from
    k.lathe([(1.0, -3.6), (2.0, -3.2), (2.0, 3.2), (1.0, 3.6)], 14, M=T(0, 0, -25) @ RX(90), mat=trim)
    k.box((15, 4.2, 4.0), (0, 0, 13), c=1.0, mat=trim)
    k.box((15, 4.2, 3.4), (0, 0, 43), c=1.0, mat=trim)
    k.lathe([(2.0, 8.4), (3.0, 9.4), (3.6, 11.4)], 16, mat=trim)
    for i, x in enumerate((-6, -3, 0, 3, 6)):
        k.lathe([(0.95, 13), (0.95, 43)], 12, at=(x, 0, 0), mat=("Steel", "Brass", "Steel", "Brass", "Steel")[i])
        for z in (22, 33):
            k.lathe([(0.8, -0.7), (1.5, -0.5), (1.5, 0.5), (0.8, 0.7)], 12, closed=True, M=T(x, 0, z), mat=trim)
    k.box((13.6, 1.1, 1.3), (0, 0, 22), c=0.3, mat=trim)
    k.box((13.6, 1.1, 1.3), (0, 0, 33), c=0.3, mat=trim)
    R = k.vary("bob", 16.5, 0.1)
    c = T(0, 0, 60)
    rays = 16

    def face(f, a):                                          # a lens of brass, engine-turned; the finer ones show a sun
        z = 5.2 * math.sqrt(max(0.0, 1 - f * f)) * 0.95
        if 0.38 < f < 0.84 and k.rich:
            z += 0.42 * math.cos(math.radians(a * rays)) * math.sin(math.pi * (f - 0.38) / 0.46)
        elif 0.38 < f < 0.84:
            z += 0.10 * math.sin(f * 90)
        return z + 0.05 * wob(polar(f * R, a), 1.6, 3)
    for s in (-1, 1):
        m = c @ RX(-90 * s)
        k.disc(m, R, face, 0.8, 26, 96, mat="Brass")
        k.lathe([(R * 0.30, 0), (R * 0.36, 0.2), (R * 0.38, 1.3), (R * 0.32, 1.9), (R * 0.28, 1.5)], 28, closed=True, M=m @ T(0, 0, 4.2), mat=trim)
        k.jewel(m @ T(0, 0, 5.4), R * 0.24, "dome" if k.rich == 0 else "star", "Amber" if k.rich == 0 else k.H, 4)
        if k.rich:
            k.torus(R * 0.86, 0.5, M=m @ T(0, 0, 2.6), seg=60, mat=k.H)
    k.lathe([(R - 1.2, -2.2), (R + 1.0, -1.8), (R + 1.6, 0), (R + 1.0, 1.8), (R - 1.2, 2.2)], 60, closed=True, M=c @ RX(90), mat=trim)
    for i in range(12):
        a = 30 * i
        k.bolt(c @ RY(a) @ Vector((R + 1.4, 0, 0)), RY(a).to_3x3() @ Vector((1, 0, 0)), 1.2) if k.rich == 0 else None
    k.lathe([(2.0, R + 60), (3.4, R + 61), (3.4, R + 63.4), (1.8, R + 64.4), (1.6, R + 67), (2.8, R + 68), (0, R + 72)], 14, mat=trim)          # rating nut
    if k.rich == 0:
        k.wind(15.5, 19, 1.0, 0.25, M=SC(7.6, 1.6, 1)) if False else k.wind(-1.6, 1.6, 7.4, 0.5, M=T(0, 0, 38) @ SC(1, 0.24, 1))
        k.tag((6, 0, 21.6), 6)
    else:
        n = 9 if k.rich == 1 else 14
        for i in range(n):
            a = lerp(-58, 238, i / (n - 1))
            if abs(a - 90) < 12:
                continue
            k.leaf(c @ RY(-a + 90) @ T(0, 0, R + 1.2), (7 if k.rich == 1 else 10) * (1.0 if i % 2 == 0 else 0.7), glow=False)
        for s in (-1, 1):
            k.scrollwork(T(0, s * 1.0, 27.5) @ RX(-90 * s), 12, 8, k.T)
            k.leaf(T(s * 7.4, 0, 43) @ RY(s * 62) @ RZ(0 if s < 0 else 180), 7 if k.rich == 1 else 10, "scroll")
    if k.rich == 2:
        for s in (-1, 1):                                    # where it was, and where it will be
            for j, a in enumerate((15, 27)):
                m = T(0, 0, -8) @ RY(s * a) @ T(0, 0, 68) @ RX(90)
                raw(k, [m @ Vector(polar(R * (1.12 - 0.1 * j), b)) for b in np.linspace(90 - s * 90 - 62 + 0, 90 - s * 90 + 62, 24)], lambda t, j=j: (0.75 - 0.25 * j) * math.sin(math.pi * (0.05 + 0.9 * t)), k.n(7, 4), mat=k.H)
    k.light(0, 0, 60)
    k.tip(0, 0, 60 + R)


def auger_drill(k):
    """For ice, for timber, for doors that will not open."""
    trim = "Brass" if k.rich == 0 else k.T
    A = T(0, 0, 9) @ X_AXIS
    pistol(k)
    k.lathe([(0, -16), (4.0, -15.6), (6.0, -13), (6.4, -9), (6.4, 5), (7.6, 6), (7.8, 10), (6.4, 12), (4.4, 15), (3.6, 18)], 28, M=A, mat="Steel")
    for x in (-8, 3):
        k.lathe([(6.0, -1), (7.2, -0.8), (7.2, 0.8), (6.0, 1)], 28, closed=True, M=A @ T(0, 0, x), mat=trim)
    # crown wheel and pinion in the open, crank on the side
    k.gear(9.0, 24, 1.6, hole=0.3, spokes=6, M=T(3, 9.0, 9) @ RX(90), mat=trim)
    k.gear(3.4, 10, 3.2, hole=0.4, spokes=0, M=T(14.6, 9.0, 9) @ RX(90) @ RZ(10), mat="Steel")
    k.lathe([(1.4, 5), (1.4, 12), (2.4, 12.2), (2.4, 13.4), (0, 13.8)], 14, M=T(3, 0, 9) @ RX(-90), mat="Steel")
    k.sweep([(3, 12.4, 9), (-4, 13.2, 15), (-9, 13.2, 19)], [1.5, 1.1, 1.2], 9, mat="Steel")
    k.lathe([(1.0, 0), (1.9, 0.8), (2.1, 3.6), (1.6, 6.6), (0, 7)], 14, M=T(-9, 12.6, 19) @ RX(-90), mat="Wood")
    # chuck
    k.lathe([(3.4, 17), (5.4, 18), (5.6, 22), (4.4, 25), (2.6, 26)], 20, M=A, mat=trim)
    for i in range(3):
        k.box((3.2, 2.2, 7), (4.0, 0, 23.4), c=0.6, M=A @ RZ(120 * i), mat="Steel")
    # auger: a flight wound round a core, thinner towards the point
    L0, L1 = 25, k.vary("long", 82, 0.08)
    turns = k.pick("turns", 6.5, 5, 8.5)
    big = k.vary("bit", 7.2, 0.12)
    k.lathe([(2.2, L0), (2.0, L1 - 14), (1.0, L1 - 2), (0, L1 + 3)], 14, M=A, mat="Steel")
    n = int(turns * k.n(30, 13))
    prof = lambda t: big * (1 - 0.08 * t) * min(1.0, (1 - t) * 5 + 0.18) * min(1.0, 0.55 + t * 6)
    for off in (0, 180):
        verts, wears = [], []
        for i in range(n + 1):
            t = i / n
            a, z, r = off + 360 * turns * t, lerp(L0 + 2, L1 - 1, t), prof(t)
            for rr, dz, w in ((1.2, -1.3, 0), (r * 0.6, -0.75, 0.0), (r, -0.32, 0.9), (r * 1.02, 0.1, 1.0), (r, 0.45, 0.9), (r * 0.6, 0.85, 0.1), (1.2, 1.3, 0)):
                verts.append(A @ Vector(polar(max(rr, 1.0), a, z + dz)))
                wears.append(w)
        faces = [(i * 7 + s, i * 7 + (s + 1) % 7, (i + 1) * 7 + (s + 1) % 7, (i + 1) * 7 + s) for i in range(n) for s in range(7)]
        faces += [tuple(range(7)), tuple(reversed(range(n * 7, (n + 1) * 7)))]
        k.put(verts, faces, "Steel" if k.rich < 2 or off else k.T, ang=40, wear=wears)
        if k.rich and off == 0 or k.rich == 2:
            raw(k, [A @ Vector(polar(prof(i / n) * 1.02, off + 360 * turns * i / n, lerp(L0 + 2, L1 - 1, i / n) + 0.1)) for i in range(n + 1)], 0.42, k.n(6, 4), mat=k.H)
    # breast plate and second handle
    k.sweep([A @ Vector((0, 0, -15)), A @ Vector((0, 0, -22))], 2.0, 12, mat="Steel")
    k.sheet(lambda u, v: (-23.4 - 2.4 * math.cos((v - 0.5) * 2.4), (u - 0.5) * 11, 9 + (v - 0.5) * 17), 6, 8, t=1.6, mat="Wood" if k.rich == 0 else k.T)
    k.sweep(curve([(12, 0, 3), (13, 0, -4), (12, 0, -9)], 8), [2.0, 1.7, 2.0], 11, mat="Wood")
    k.lathe([(1.4, -1), (2.5, -0.8), (2.5, 0.6), (0, 1.4)], 12, M=T(12, 0, -9.6) @ RX(180), mat=trim)
    k.vial(T(-10, -7.6, 6) @ X_AXIS, 2.0, 15, mat=trim)
    if k.rich == 0:
        k.wind(-1.8, 1.8, 6.7, 0.55, M=A @ T(0, 0, -3))
        k.dial(T(-3, 0, 15.6), 3.0, 80)
        k.box((6, 6, 0.8), (6, 0, 16.4), c=0.2, M=I4, mat="Rust")
    else:
        for i in range(4 if k.rich == 1 else 6):
            k.leaf(A @ RZ(360 * i / (4 if k.rich == 1 else 6) + 180) @ T(6.6, 0, 11) @ RY(34) @ RZ(180), 9 if k.rich == 1 else 13)
        k.jewel(T(-3, 0, 15.8), 3.4, "star", k.H)
        k.leaf(T(-12, 0, 14.6) @ RY(-40), 8 if k.rich == 1 else 12)
        k.jewel(T(3, 14.0, 9) @ RX(-90), 2.2, mat=k.H)
    if k.rich == 2:
        for i, (x, r) in enumerate(((42, 13), (56, 11), (70, 9))):
            k.halo(A @ T(0, 0, x) @ RX(8 * (-1) ** i), r, 100, a0=120 * i, t=0.75, shards=0)
        for i in range(6):
            k.crystal(A @ T(0, 0, 62 + 3 * i) @ RZ(97 * i) @ T(12.5 - i, 0, 0) @ RY(30), 0.9, 5)
    k.light(-3, 0, 14)
    k.tip(L1, 0, 9)


HARRIER = {"RibBow": rib_bow, "HarpBow": harp_bow, "JawArbalest": jaw_arbalest, "RatchetRepeater": ratchet_repeater, "ReelLancer": reel_lancer, "FloatSling": float_sling,
           "EelWhip": eel_whip, "BellmouthGun": bellmouth_gun}
WICKBLADE = {"CandleSword": candle_sword, "TideSickle": tide_sickle, "StevedoreHook": stevedore_hook, "WickFan": wick_fan, "TrimmerShears": trimmer_shears,
             "TallowPunch": tallow_punch, "SawfishBlade": sawfish_blade, "HaloRing": halo_ring}
CLOCKWRIGHT = {"JawWrench": jaw_wrench, "SprocketSaw": sprocket_saw, "CoilRod": coil_rod, "WardCleaver": ward_cleaver, "SpringGlove": spring_glove,
               "DrumRiveter": drum_riveter, "PendulumMace": pendulum_mace, "AugerDrill": auger_drill}
