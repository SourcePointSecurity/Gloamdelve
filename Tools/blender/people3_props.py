"""Held things of version three: knives, keys, arrow, and what the foes and the people of the Mooring carry.

Made with the kit of the rest of the world, like the props in make_people.py, which collects them. +X is ahead, shafts run
along Z with the thumb side up. Row sizes stand in GloamMeshListHeroes.inl; grips and tips in Hero/GloamBody.cpp.
"""
import math

import kit_common as kc
from mathutils import Matrix, Vector


def grip(k, low, high, r=1.7, mat="Leather"):
    """A bound handle along Z."""
    k.sweep([(0, 0, low + (high - low) * i / 7) for i in range(8)], [r * 0.9, r * 1.12, r, r * 1.08, r * 0.92], 10, mat=mat, flat=0.8)
    n = int((high - low) * 1.1)
    k.sweep([(r * 1.1 * math.cos(i * 0.9), r * 0.9 * math.sin(i * 0.9), low + 0.6 + (high - low - 1.2) * i / n) for i in range(n + 1)], 0.36, 5, mat="Linen")


def blade(k, spine, wide, thick, mat="Steel", edge=None, up=0.0):
    """A blade along a curve in the XZ plane. spine: points on its back; wide: how far the edge lies from it, read along it."""
    n = 22
    pts = kc.curve([(x, 0, z) for x, z in spine], n)
    v, f = [], []
    for i, p in enumerate(pts):
        t = i / (n - 1)
        d = (pts[min(i + 1, n - 1)] - pts[max(i - 1, 0)]).normalized()
        out = Vector((d.z, 0, -d.x))                          # towards the edge
        w, h = kc.table(wide, t), kc.table(thick, t)
        a, b, e = p, p + out * w * 0.45, p + out * w
        v += [(a.x, h * 0.55, a.z), (b.x, h, b.z), (e.x, 0.05, e.z), (e.x, -0.05, e.z), (b.x, -h, b.z), (a.x, -h * 0.55, a.z)]
    for i in range(n - 1):
        for s in range(6):
            q = (s + 1) % 6
            f.append((i * 6 + s, i * 6 + q, (i + 1) * 6 + q, (i + 1) * 6 + s))
    f += [tuple(reversed(range(6))), tuple(range((n - 1) * 6, n * 6))]
    k.put(v, f, mat, ang=24)
    if edge:                                                 # the glowing wick laid along the edge
        line = []
        for i, p in enumerate(pts[1:]):
            d = (pts[min(i + 2, n - 1)] - pts[i]).normalized()
            line.append(p + Vector((d.z, 0, -d.x)) * (kc.table(wide, (i + 1) / (n - 1)) + 0.15))
        k.sweep(line, [0.75, 0.62, 0.5, 0.25], 6, mat=edge)


# ---- Wickblade

def SM_HeldWickKnives(k):
    grip(k, -28, -13)
    k.lathe([(0, -31), (1.8, -30.6), (2.7, -29.2), (1.7, -27.6)], 12)
    # The guard is half a lamp cap with a wick that runs out along the edge.
    k.lathe([(1.6, -13.6), (3.7, -12.8), (4.0, -11.4), (2.2, -10.2)], 14)
    k.sweep([(-3.6, 0, -12), (-6.2, 0, -10.2), (-6.8, 0, -7.4)], [1.1, 0.8, 0.5], 8)
    blade(k, [(-1.6, -11), (-3.4, 2), (-1.4, 15), (4.4, 25), (13.6, 30.6)], [5.4, 6.0, 6.8, 6.2, 3.6, 0.3], [0.75, 0.8, 0.7, 0.55, 0.2], edge="Amber")
    k.ball((3.2, 2.4, 3.2), (0.8, 0, -8.2), 10, 6, mat="Amber")
    k.torus(2.0, 0.42, (0, 0, 0), 14, 6, M=kc.T(0.8, 0, -8.2) @ kc.RX(90))
    for z in (-3, 4, 11):
        k.ball((1.3, 2.3, 1.3), (-0.5, 0, z), 8, 5)


def SM_HeldHookKnives(k):
    grip(k, -26, -11, mat="Wood")
    k.torus(2.4, 0.8, (0, 0, 0), 16, 6, M=kc.T(0, 0, -27.6) @ kc.RX(90))
    k.lathe([(1.8, -12), (3.0, -11), (3.0, -9.4), (1.8, -8.6)], 12)
    # A boat hook beaten flat: a straight back, then a full round claw.
    blade(k, [(-2.4, -9), (-3.2, 8), (-2.0, 20), (5.0, 28.4), (14, 25), (17.6, 15)], [4.8, 4.6, 4.8, 5.0, 3.6, 0.3], [1.0, 0.95, 0.9, 0.6, 0.2], edge="Amber")
    k.sweep([(-3.0, 0, 9), (-8.2, 0, 11.4), (-9.6, 0, 16.4)], [1.6, 1.0, 0.2], 8, mat="Steel", flat=0.6)
    for z in (-5, 1, 7):
        k.ball((1.7, 3.2, 1.7), (-0.4, 0, z), 8, 5, mat="Steel")


def SM_HeldGlassStilettos(k):
    grip(k, -30, -16)
    k.lathe([(0, -32), (2, -31.4), (2.4, -30), (1.4, -29)], 6, mat="Brass")
    k.lathe([(1.4, -17), (3.8, -15.6), (4.2, -14.6), (2.2, -13)], 8, mat="Brass")
    k.lathe([(0, 32), (0.7, 26), (1.7, 6), (2.6, -8), (2.4, -14)][::-1], 6, spin=15, mat="Glass")
    k.lathe([(0, 22), (0.34, 14), (0.8, -4), (0.9, -13)][::-1], 6, mat="Amber")
    for a in (0, 120, 240):
        k.sweep([(3.0 * math.cos(math.radians(a)), 3.0 * math.sin(math.radians(a)), -14), (2.6 * math.cos(math.radians(a + 30)), 2.6 * math.sin(math.radians(a + 30)), -7),
                 (1.9 * math.cos(math.radians(a + 60)), 1.9 * math.sin(math.radians(a + 60)), 0)], [0.55, 0.45, 0.1], 5, mat="Brass")


def SM_HeldSnuffLamp(k):
    k.torus(3.2, 0.5, (0, 0, 0), 16, 6, M=kc.T(0, 0, 11.6) @ kc.RX(90), mat="Steel")
    k.lathe([(0, 9.4), (3.0, 8.8), (4.6, 6.4), (7.6, 4.8), (7.8, 3.6), (6.2, 3.2)], 20)
    k.lathe([(0, -14.8), (6.8, -14.8), (7.9, -13.2), (7.7, -11), (6.2, -9.8), (5.6, -9.6)], 20)
    k.lathe([(5.0, -9.8), (5.6, -5), (5.5, 0), (4.8, 3.4)], 18, mat="Glass")
    k.lathe([(0, -9), (1.7, -7.6), (2.3, -4.4), (1.2, -0.6), (0, 2.6)], 10, mat="Amber")
    for i in range(6):
        a = kc.TAU * i / 6
        k.sweep([(7.0 * math.cos(a), 7.0 * math.sin(a), -11), (7.4 * math.cos(a), 7.4 * math.sin(a), -4), (6.8 * math.cos(a), 6.8 * math.sin(a), 4)], 0.42, 5, mat="Steel")
    # The cap that puts it out, on its own hinge.
    k.lathe([(0, 4), (2.6, 3), (3.4, -1), (4.4, -2)], 12, M=kc.T(8.6, 0, 3.4) @ kc.RY(118))
    k.sweep([(5, 0, 6), (8.4, 0, 6.6), (9.0, 0, 3.6)], 0.5, 6, mat="Steel")


def SM_HeldThrowingBelt(k):
    # A slanting strap with five sheathed knives, worn on the breast.
    k.sweep(kc.curve([(-1.4, 7.4, -19), (0.6, 3, -9), (1.0, -2, 2), (-0.8, -7.4, 18.6)], 16), 3.0, 10, mat="Leather", flat=0.2, up=(0, 0.93, 0.36))
    for i in range(5):
        t = (i + 0.5) / 5
        y, z = 6.4 - 12.6 * t, -16 + 31 * t
        M = kc.T(2.4 - 3.0 * (t - 0.5) ** 2 * 4, y, z) @ kc.RX(-62)
        k.sweep([(0, 0, -5.4), (0.3, 0, 0), (0, 0, 2.4)], [0.5, 1.5, 1.7], 8, mat="Leather", flat=0.55, up=(0, 1, 0), M=M)
        k.lathe([(1.2, 2.2), (1.8, 2.7), (1.1, 3.4)], 8, M=M)
        k.sweep([(0, 0, 3), (0.2, 0, 6.6)], [0.8, 0.95], 7, mat="Wood", M=M)
        k.ball(2.1, (0.2, 0, 7.2), 8, 5, M=M)


# ---- Clockwright

def SM_HeldWindingKey(k):
    # A key for a clock as large as a house: a bow of two loops, a shaft, a square bit with teeth.
    k.sweep([(0, 0, -30), (0, 0, 30)], [2.0, 1.8, 1.7, 1.8, 2.1], 14, mat="Steel")
    for z, r in ((-27, 3.4), (-8, 2.9), (8, 2.9), (27, 3.4)):
        k.lathe([(1.7, z - 2.2), (r, z - 1.4), (r + 0.5, z), (r, z + 1.4), (1.7, z + 2.2)], 16)
    grip(k, -6, 6, 2.2)
    for s in (-1, 1):
        ring = kc.curve([(s * 1.5, 0, 31), (s * 12, 0, 30), (s * 17.4, 0, 37.5), (s * 11, 0, 45.6), (s * 1.6, 0, 42)], 22)
        k.sweep(ring, [2.0, 2.4, 2.2, 1.9], 10, flat=0.72, up=(0, 1, 0))
        k.ball((3.4, 3.2, 3.4), (s * 16.6, 0, 37.6), 10, 6, mat="Teal")
    k.sweep([(0, 0, 29), (0, 0, 46.8)], [2.9, 2.3, 2.7], 12)
    k.ball(4.4, (0, 0, 46), 12, 7)
    k.torus(4.6, 0.7, (0, 0, 0), 18, 6, M=kc.T(0, 2.4, 37) @ kc.RX(90))
    k.gear(4.2, 10, 1.6, hole=0.3, spokes=0, M=kc.T(0, 3.4, 37) @ kc.RX(90))
    # The bit
    k.box((8.4, 8.4, 11), (0, 0, -37.6), c=1.1, mat="Steel")
    for i, (x, h) in enumerate(((11.6, 3.0), (9.4, 2.4), (12.4, 2.6))):
        for s in ((1,) if i % 2 else (1, -1)):
            k.box((x, 5.0, h), (s * (x / 2 + 3), 0, -41 + i * 4.0), c=0.6)
    k.lathe([(0, -48), (2.0, -46.8), (3.4, -44), (3.4, -42.6)], 12)


def SM_HeldRivetGun(k):
    X = kc.RY(90)
    k.lathe([(0, -14), (4.2, -14), (5.6, -12), (5.6, 4), (4.4, 7), (3.4, 9), (3.4, 26), (4.6, 27), (4.6, 31), (3.2, 32), (2.0, 28)], 20, M=kc.T(0, 0, 6) @ X, mat="Steel")
    for x in (-9, 0, 12, 20):
        k.lathe([(3.2, -1.2), (6.1 if x < 5 else 4.4, -0.7), (6.1 if x < 5 else 4.4, 0.7), (3.2, 1.2)], 20, M=kc.T(x, 0, 6) @ X)
    # A drum of rivets on top, a spring along the side, a crank behind.
    k.lathe([(0, -4.6), (6.8, -4.6), (7.4, -3.6), (7.4, 3.6), (6.8, 4.6), (0, 4.6)], 24, M=kc.T(2, 0, 12.4) @ kc.RX(90))
    for i in range(10):
        a = kc.TAU * i / 10
        for s in (-1, 1):
            k.ball((1.9, 1.2, 1.9), (2 + 5.2 * math.cos(a), s * 4.8, 12.4 + 5.2 * math.sin(a)), 7, 4, mat="Steel")
    k.sweep([(12 + i * 0.17, -5.4 + 1.7 * math.cos(i * 0.72), 6 + 1.7 * math.sin(i * 0.72)) for i in range(72)], 0.42, 5, mat="Steel")
    k.sweep([(-14, 0, 6), (-19, 0, 6), (-20, 5.4, 6), (-20, 7.6, 6)], 1.0, 7, mat="Steel")
    k.ball((2.8, 4.0, 2.8), (-20, 8.0, 6), 8, 6, mat="Wood")
    k.sweep(kc.curve([(-7, 0, 2), (-9, 0, -6), (-12, 0, -15)], 10), [3.0, 2.7, 3.1], 12, mat="Leather", flat=0.7)
    k.lathe([(0, 0), (3.2, 0.4), (3.0, 2.4)], 12, M=kc.T(-12.4, 0, -17.4))
    k.sweep(kc.curve([(-4, 0, 1), (1, 0, -4), (-1.6, 0, -8.6), (-8, 0, -8)], 12), 0.7, 6)
    k.sweep([(-4.4, 0, 1), (-3.4, 0, -4.4)], [0.9, 0.5], 6, mat="Steel")
    k.lathe([(0, 0), (2.4, 0.2), (2.8, 1.4), (2.0, 2.6)], 14, M=kc.T(-6, -5.6, 7) @ kc.RX(90), mat="Teal")


def SM_HeldSpringHammer(k):
    k.sweep([(0.4 * math.sin(i * 1.3), 0.4 * math.cos(i), -44 + 66 * i / 11) for i in range(12)], [2.0, 2.2, 1.9, 2.1], 12, mat="Wood")
    k.lathe([(0, -46), (2.4, -45), (3.2, -42.6), (2.2, -40)], 12)
    grip(k, -30, -12, 2.2)
    # A great coil between the shaft and the face, so that every blow strikes twice.
    k.box((12, 13, 14), (-5, 0, 30), c=1.8, mat="Steel")
    k.lathe([(0, 0), (8.6, 0), (9.6, 1.4), (9.6, 5.4), (8.2, 6.8), (0, 6.8)], 22, M=kc.T(12, 0, 30) @ kc.RY(90), mat="Steel")
    k.lathe([(9.4, 2.2), (10.2, 2.8), (10.2, 4.2), (9.4, 4.8)], 22, M=kc.T(12, 0, 30) @ kc.RY(90))
    k.sweep([(1 + i * 0.105, 5.8 * math.cos(i * 0.42), 30 + 5.8 * math.sin(i * 0.42)) for i in range(108)], 0.95, 6)
    k.sweep([(0, 0, 30), (14, 0, 30)], 2.4, 10, mat="Steel")
    k.gear(6.4, 12, 2.2, hole=0.3, spokes=4, M=kc.T(-5, 7.4, 30) @ kc.RX(90))
    k.gear(4.0, 9, 2.0, hole=0.3, spokes=0, M=kc.T(-5, -7.4, 32) @ kc.RX(90))
    k.box((8, 8.5, 9), (-14.6, 0, 30), c=2.0)
    k.lathe([(2.4, 18), (4.4, 19.4), (4.4, 22.4), (3, 23.6)], 14)
    k.ball((3.4, 3.4, 5), (-5, 0, 38.6), 10, 6, mat="Teal")
    k.lathe([(1.6, 40.8), (2.6, 42), (1.4, 45), (0, 46)], 10, (-5, 0, 0))


def SM_HeldToolRoll(k):
    Y = kc.RX(90)
    k.lathe([(0, -17.4), (6.6, -17.4), (7.6, -16.4), (7.9, 0), (7.6, 16.4), (6.6, 17.4), (0, 17.4)], 22, M=Y, mat="Leather", lobe=lambda a, t: 1 + 0.05 * math.sin(a * 3))
    k.sweep([((2.0 + i * 0.13) * math.cos(i * 0.42), -17.8, (2.0 + i * 0.13) * math.sin(i * 0.42)) for i in range(38)], 0.55, 5, mat="Linen")
    for y in (-9.5, 9.5):
        k.lathe([(7.4, -1.5), (8.6, -1.2), (8.6, 1.2), (7.4, 1.5)], 22, M=kc.T(0, y, 0) @ Y, mat="Leather", closed=True)
        k.box((1.6, 4.2, 4.4), (8.2, y, 1), c=0.5)
    # Tools that look out at the ends
    for i, (x, z, m) in enumerate(((3, 3, "Steel"), (-3, 2, "Wood"), (0, -4, "Steel"), (4, -2, "Brass"))):
        k.sweep([(x, 16, z), (x * 1.1, 19 - (i % 2) * 0.8, z * 1.1)], [1.1, 0.9], 7, mat=m)
    for x, z in ((-2, -3), (2.6, 1)):
        k.sweep([(x, -16, z), (x, -18.8, z)], [0.9, 1.2], 7, mat="Steel")
    k.box((9, 24, 1.2), (0, 0, 8.6), c=0.5, mat="Linen")


def SM_HeldGearCase(k):
    # A flat brass case for the back, its works seen through a round glass.
    k.box((13, 32, 40), (-2, 0, -1), c=3.0, mat="Brass")
    for z in (-15, 13):
        k.box((14.6, 33.6, 3), (-2, 0, z), c=0.8, mat="Steel")
    X = kc.RY(90)
    k.lathe([(10.6, -0.4), (13.4, 0), (13.6, 2.2), (11.4, 3.6), (10.4, 2.2)], 30, M=kc.T(4.2, 0, -1) @ X, closed=True)
    k.lathe([(0, 0), (10.6, 0)], 24, M=kc.T(4.8, 0, -1) @ X, mat="Cinder")
    k.gear(7.6, 14, 1.6, hole=0.28, spokes=4, M=kc.T(6.0, 2.0, 0.6) @ X)
    k.gear(4.6, 10, 1.6, hole=0.3, spokes=0, M=kc.T(6.8, -5.4, -4.6) @ X, mat="Steel")
    k.gear(3.2, 8, 1.4, hole=0.3, spokes=0, M=kc.T(6.8, -3.6, 5.6) @ X, mat="Steel")
    k.ball((2.4, 3.2, 3.2), (7.4, 2.0, 0.6), 10, 6, mat="Teal")
    for s in (-1, 1):
        k.sweep(kc.curve([(-1, s * 11, 19), (-1, s * 11.4, 22), (-1, s * 7, 22.6), (-1, s * 4, 20)], 10), 1.0, 7, mat="Steel")
        k.box((3, 5, 6), (5.0, s * 13.2, 14.5), c=0.8, mat="Leather")
        for z in (-17.5, 16.5):
            k.ball(2.0, (5.0, s * 13.6, z), 8, 5, mat="Steel")
    k.sweep([(0, 16, -8), (0, 18, -8)], 1.4, 8, mat="Steel")


# ---- What is drawn and carried

def SM_HeldArrow(k):
    k.sweep([(-37, 0, 0), (0, 0, 0.1), (30, 0, 0)], [0.6, 0.66, 0.6], 7, mat="Wood")
    k.lathe([(0.7, 29), (1.3, 30), (1.2, 31.6), (0.7, 32)], 8, M=kc.RY(90), mat="Brass")
    k.plate([(39.4, 0), (33, 2.4), (30.2, 3.4), (32, 0.7), (32, -0.7), (30.2, -3.4), (33, -2.4)], 0.9, c=0.3, mat="Steel")
    for a in (0, 120, 240):
        k.plate([(-37.5, 0.4), (-38.6, 3.4), (-30, 3.4), (-26, 0.4)], 0.3, c=0, mat="Bone" if a else "Teal", M=kc.RX(a))
    k.lathe([(0.8, -39), (0.8, -36.8), (0.6, -36)], 7, M=kc.RY(90), mat="Bone")


def SM_BailiffDoor(k):
    # A real door off its hinges: planks, iron bands, a barred judas hole with light behind, the old number still on it.
    wide = (15, 13.4, 14.2, 12.6, 14.6)
    y = -sum(wide) / 2 - 2
    for i, w in enumerate(wide):
        k.box((5.4, w - 0.5, 124 - (i * 7) % 5), (0.4 * math.sin(i * 2.1), y + w / 2 + i, -0.8 + 0.7 * math.sin(i * 3)), c=0.9, mat="Wood")
        y += w
    for z in (-44, 38):
        k.box((7.6, 78, 8.4), (0.4, 0, z), c=1.0, mat="Steel")
        k.plate([(-14, 4.2), (0, 6.4), (14, 4.2), (24, 0), (14, -4.2), (0, -6.4), (-14, -4.2)], 1.6, c=0.5, mat="Steel", M=kc.T(4.8, 12, z) @ kc.RY(90) @ kc.RZ(90))
        for y1 in (-34, -20, -6, 24, 34):
            k.ball((3.2, 4.2, 4.2), (4.4, y1, z), 8, 5, mat="Steel")
    for s in (-1, 1):
        k.box((8.4, 5.0, 130), (0.2, s * 38.4, 0), c=1.0, mat="Steel")
    # Judas hole
    k.box((2.0, 22, 13), (2.4, 0, 53.4), c=0.6, mat="Amber")
    for a, b in (((0, 26, 3.4), (0, 0, 61)), ((0, 26, 3.4), (0, 0, 46)), ((0, 3.4, 17), (0, 12, 53.5)), ((0, 3.4, 17), (0, -12, 53.5))):
        k.box((4.4, a[1], a[2]), (4.0, b[1], b[2]), c=0.6, mat="Brass")
    for y1 in (-6.4, 0, 6.4):
        k.sweep([(5.0, y1, 45), (5.0, y1, 62)], 1.0, 7, mat="Steel")
    # Knocker: a ring held by a knot
    k.ball((4.4, 6.4, 6.4), (5.4, 0, 18), 12, 7, mat="Brass")
    k.torus(8.4, 1.4, (0, 0, 0), 24, 8, M=kc.T(6.2, 0, 10.2) @ kc.RY(84), mat="Brass")
    k.plate([(-7, -5), (7, -5), (8, 0), (7, 5), (-7, 5), (-8, 0)], 1.2, c=0.4, mat="Brass", M=kc.T(3.8, 0, -18) @ kc.RY(90) @ kc.RZ(90))
    for y1 in (-3.2, 0.2, 3.4):
        k.box((1.0, 1.1, 5.4), (4.8, y1, -18), c=0.2, mat="Steel")
    # Handle and strap on the inner side
    k.sweep(kc.curve([(-3, 0, 10), (-9.4, 0, 8.4), (-10, 0, 0), (-9.4, 0, -8.4), (-3, 0, -10)], 16), 1.8, 10, mat="Steel")
    for z in (-60, 60):
        k.box((9.6, 80, 5), (0, 0, z), c=1.0, mat="Steel")


def SM_BailiffClub(k):
    # A staff of office cut short and shod with iron
    k.sweep([(0, 0, -38), (0, 0, 18)], [1.7, 2.1, 1.9, 2.5], 12, mat="Wood")
    grip(k, -32, -14, 2.1)
    k.lathe([(0, -41), (2.4, -40), (3.2, -37.6), (2.0, -35.6)], 12)
    k.lathe([(2.4, 12), (4.8, 14), (6.6, 20), (7.0, 30), (5.6, 36), (2.6, 38.6), (0, 39)], 18, mat="Steel")
    for i in range(6):
        a = 60 * i
        k.box((2.6, 2.0, 20), (6.8, 0, 25), c=0.7, mat="Steel", M=kc.RZ(a))
    k.torus(5.6, 0.9, (0, 0, 16), 20, 6)
    k.lathe([(2.2, 38), (2.6, 39.4), (1.4, 41), (0, 41.4)], 10)


def SM_PriestCrook(k):
    # A long lamp-lighter's pole whose end curls round a caged flame
    k.sweep([(0.5 * math.sin(i * 1.1), 0.4 * math.cos(i * 0.8), -92 + 140 * i / 13) for i in range(14)], [1.5, 1.8, 1.6, 1.8], 10, mat="Wood")
    curl = kc.curve([(0, 0, 46), (-1.5, 0, 62), (2, 0, 80), (13, 0, 90), (25, 0, 86), (29, 0, 75), (24, 0, 67)], 34)
    k.sweep(curl, [2.2, 2.1, 1.9, 1.5, 0.9], 12, flat=0.8, up=(0, 1, 0))
    for t in (4, 12, 20, 27):
        p = curl[t]
        k.ball((4.6 - t * 0.05, 5.0 - t * 0.05, 3.4), tuple(p), 10, 6)
    k.sweep([(24, 0, 67), (22, 0, 65)], 0.5, 5, mat="Steel")
    for i in range(6):
        a = kc.TAU * i / 6
        k.sweep(kc.curve([(20, 0, 66), (20 + 5.6 * math.cos(a), 5.6 * math.sin(a), 61), (20 + 6.6 * math.cos(a), 6.6 * math.sin(a), 54), (20 + 4 * math.cos(a), 4 * math.sin(a), 47.6), (20, 0, 46)], 12), 0.55, 5, mat="Steel")
    k.lathe([(0, 48), (3.0, 49.6), (4.4, 53.6), (2.6, 58.6), (0, 64)], 12, (20, 0, 0), mat="Amber")
    for z in (46, 30, -20, -70):
        k.lathe([(1.4, -1.8), (2.9, -1), (2.9, 1), (1.4, 1.8)], 12, (0, 0, z))
    k.lathe([(0, -95), (1.8, -92), (2.4, -88)], 10, mat="Steel")
    for i in range(3):                                       # strips of printed prayer
        k.sweep(kc.curve([(1.5, 0, 42 - i * 3), (4 + i, 2 - 2 * i, 32), (3 + 1.5 * i, 3 - 3 * i, 18 - 3 * i)], 10), 2.0, 6, mat="Linen", flat=0.12)


def SM_RunnerBarrel(k):
    k.lathe([(0, -28), (17.5, -28), (18.6, -26), (21.4, -12), (22.4, 0), (21.4, 12), (18.6, 26), (17.5, 28), (16.4, 28), (16.2, 26.4), (0, 26.4)], 28, mat="Wood",
            lobe=lambda a, t: 1 - 0.018 * abs(math.cos(a * 7)))
    for z, r in ((-22, 19.8), (-8.6, 22.2), (8.6, 22.2), (22, 19.8)):
        k.lathe([(r - 0.8, -1.9), (r + 0.5, -1.8), (r + 0.5, 1.8), (r - 0.8, 1.9)], 28, (0, 0, z), closed=True, mat="Steel")
        for a in (20, 200):
            k.ball((1.6, 2, 2), ((r + 0.5) * math.cos(math.radians(a)), (r + 0.5) * math.sin(math.radians(a)), z), 7, 4, mat="Steel")
    # A burning cord and a warning painted by somebody who meant it
    k.lathe([(2.4, 26), (3.4, 27), (3.0, 29), (0, 29.4)], 12, (5, 0, 0))
    k.sweep(kc.curve([(5, 0, 29), (9, 3, 30), (15, 2, 28.6), (20, 5, 24)], 14), 0.8, 6, mat="Linen")
    k.ball(4.0, (20.4, 5.2, 23.6), 10, 6, mat="Amber")
    for s in (-1, 1):
        k.sweep(kc.curve([(s * 20, 0, 14), (s * 22.6, 0, 8), (s * 22.6, 0, -4), (s * 20, 0, -12)], 12), 1.1, 7, mat="Linen")
    for a in (-38, 0, 38):
        k.box((1.2, 7.4, 3.0), (22.6, 0, 0), c=0.3, mat="Cinder", M=kc.RZ(a) @ kc.T(0, 0, 0) @ kc.RX(35))


def SM_ChoirBaton(k):
    k.sweep([(0, 0, -34), (0.3, 0, 4), (0, 0, 39)], [1.6, 1.3, 1.0, 0.45], 10, mat="Bone")
    k.lathe([(0, -42), (2.6, -41), (4.2, -37.4), (3.4, -33.6), (1.6, -31.6)], 16)
    k.lathe([(1.4, -20), (2.4, -18.6), (1.4, -17)], 12)
    k.ball(3.0, (0, 0, 39.6), 10, 6, mat="Teal")
    for i in range(18):
        a = i * 0.9
        k.ball(0.9, (1.7 * math.cos(a), 1.7 * math.sin(a), -30 + i * 0.6), 5, 3, mat="Brass")


def SM_OrlaGlass(k):
    X = kc.RY(90)
    k.lathe([(0, -20), (2.4, -20), (2.8, -19), (2.8, -8), (3.2, -7.4), (3.2, 3), (3.8, 3.6), (3.8, 16), (4.4, 16.6), (4.4, 19.4), (3.8, 20), (3.4, 18.4)], 20, M=X)
    k.lathe([(0, 18.0), (3.6, 18.2)], 16, M=X, mat="Glass")
    k.lathe([(3.1, -6.6), (3.5, -6), (3.5, 2), (3.1, 2.6)], 20, M=X, mat="Leather")
    k.lathe([(2.7, -17), (3.4, -16.6), (3.4, -15.4), (2.7, -15)], 20, M=X, mat="Steel")


def SM_BramHammer(k):
    k.sweep([(0, 0, -22), (0, 0, 14)], [1.5, 1.8, 1.5, 1.7], 10, mat="Wood")
    k.box((13, 8.4, 9), (2.6, 0, 17), c=1.4, mat="Steel")
    k.lathe([(0, 0), (4.6, 0), (5.2, 0.8), (4.8, 3.2), (0, 3.4)], 16, M=kc.T(8.6, 0, 17) @ kc.RY(90), mat="Steel")
    k.box((8, 8, 5), (-7.4, 0, 17), c=1.6, taper=(1, 1), mat="Steel")
    k.lathe([(1.5, 11), (2.6, 11.6), (2.4, 13)], 10, mat="Brass")
    k.lathe([(0, 21.4), (2.0, 21.6), (1.4, 22.8), (0, 23)], 8, mat="Brass")


def SM_PellLoupe(k):
    k.sweep([(0, 0, -15), (0, 0, -1)], [1.3, 1.6, 1.2], 10, mat="Wood")
    k.torus(7.4, 1.1, (0, 0, 0), 28, 8, M=kc.T(0, 0, 7) @ kc.RY(90), mat="Brass")
    k.lathe([(0, -0.9), (4, -0.7), (7, 0), (4, 0.7), (0, 0.9)], 24, M=kc.T(0, 0, 7) @ kc.RY(90), mat="Glass")
    k.lathe([(1.2, -2), (2.4, -1.2), (1.6, 0.4)], 10, mat="Brass")


def SM_MarrowHook(k):
    k.sweep([(0, 0, -26), (0, 0, 6)], [1.4, 1.7, 1.4], 10, mat="Wood")
    k.sweep(kc.curve([(0, 0, 4), (0, 0, 18), (5, 0, 25), (11.4, 0, 21), (12.6, 0, 13)], 20), [1.3, 1.2, 1.0, 0.2], 8, mat="Steel")
    k.sweep([(0, 0, 14), (-3, 0, 17)], [0.9, 0.2], 6, mat="Steel")
    for z in (3, 6):
        k.torus(1.7, 0.5, (0, 0, z), 12, 5)


def SM_TobitMug(k):
    k.lathe([(0, -6.2), (4.6, -6.2), (5.2, -5.4), (4.9, 3), (5.2, 6), (4.7, 6.4), (4.4, 5.6), (4.3, 3.4), (0, 3.2)], 22, mat="Steel")
    k.lathe([(0, 3.4), (4.3, 3.6)], 18, mat="Water")
    k.sweep(kc.curve([(-4.6, 0, 3.6), (-8.6, 0, 3.4), (-9.0, 0, -2), (-4.8, 0, -3.8)], 14), 0.8, 7, mat="Steel")
    k.lathe([(5.0, 4.6), (5.5, 5), (5.5, 5.8), (5.0, 6.2)], 22, closed=True)


PROPS = [SM_HeldWickKnives, SM_HeldHookKnives, SM_HeldGlassStilettos, SM_HeldSnuffLamp, SM_HeldThrowingBelt, SM_HeldWindingKey, SM_HeldRivetGun, SM_HeldSpringHammer,
         SM_HeldToolRoll, SM_HeldGearCase, SM_HeldArrow, SM_BailiffDoor, SM_BailiffClub, SM_PriestCrook, SM_RunnerBarrel, SM_ChoirBaton, SM_OrlaGlass, SM_BramHammer,
         SM_PellLoupe, SM_MarrowHook, SM_TobitMug]
