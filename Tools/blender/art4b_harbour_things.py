"""Single things of the harbour: cases and tokens of the museum, chart table and sheet, noticeboard, calling ring with its signs,
air bell, gull roost, pots, plants, small life. Blender's axes: +X is the front."""
import math
import random

import numpy as np
from mathutils import Matrix, Vector

import art4b_harbour_places as pl
from art4b_harbour_core import (I4, RX, RY, RZ, SC, T, TAU, aim, closed, curve, fbm, frame, hc, kc, leaf_shape, lerp, pn, polar, sm, smooth01, wob)

V3 = Vector


def star(n, r0, r1, a0=90.0):
    return [polar(r0 if i % 2 == 0 else r1, 180 / n * i + a0) for i in range(2 * n)]


# ---------------------------------------------------------------- Cases of the museum. Token level: where the thing rests.

LEVEL = {"MeridianEye": 62.0, "BloomHeart": 60.0, "LampwrightsKey": 50.0, "NacrePearl": 58.0, "EbbsBaton": 78.0, "OrphanValve": 60.0}


def plinth(p, w, d, h, sides=4, panel=True):
    """Panelled foot with brass corners and a name plate."""
    k = p.k
    k.box((w + 6, d + 6, 7), (0, 0, 3.5), c=1.6, mat="Slate")
    k.box((w, d, h - 12), (0, 0, 6 + (h - 12) / 2), c=1.2, mat="Wood", sh=0.8)
    k.box((w + 5, d + 5, 5), (0, 0, h - 4.5), c=1.6, mat="Wood")
    k.box((w + 1, d + 1, 2.4), (0, 0, h - 1.0), c=0.6, mat="Brass")
    for a in range(4):
        ww, dd = (w, d) if a % 2 == 0 else (d, w)
        m = RZ(90 * a) @ T(ww / 2, 0, 0)
        n = 4
        for i in range(n):                                      # upright boards inside a frame
            y = lerp(-dd / 2 + 7, dd / 2 - 7, (i + 0.5) / n)
            p.timber(m @ V3((0.2, y, 11)), m @ V3((0.2, y, h - 10)), (dd - 14) / n - 0.5, 2.6, up=m.to_3x3() @ V3((1, 0, 0)), res=0.7)
        for z in (10, h - 9):
            k.box((3.4, dd - 4, 5), M=m @ T(1.2, 0, z), c=0.8, mat="Wood", sh=1.05)
        k.box((5, 5, h - 9), M=m @ T(-0.6, dd / 2 - 0.6, h / 2 - 0.5), c=1.0, mat="Brass")
        if p.hi:
            for z in (12, h - 12):
                p.nail(m @ V3((2.2, dd / 2 - 0.6, z)), m.to_3x3() @ V3((1, 0, 0)), 1.0)
    k.box((1.6, 22, 7), (w / 2 + 3, 0, h * 0.62), c=0.5, mat="Brass")
    p.writing(T(w / 2 + 3.9, 0, h * 0.62) @ RY(90) @ RZ(90), 20, 6, 2)


def glass_box(p, w, d, z0, z1, bars=1.6, roof=0.0, mat="Brass"):
    c = [(sx * w / 2, sy * d / 2) for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1))]
    for i in range(4):
        (x0, y0), (x1, y1) = c[i], c[(i + 1) % 4]
        p.bar((x0, y0, z0), (x0, y0, z1), bars, mat)
        for z in (z0, z1):
            p.bar((x0, y0, z), (x1, y1, z), bars, mat)
        p.k.ball(bars * 3.4, (x0, y0, z1), 12 if p.hi else 6, 8 if p.hi else 4, mat=mat)
        p.pane(((x0, y0, z0), (x1, y1, z0), (x1, y1, z1), (x0, y0, z1)))
        if roof:
            p.bar((x0, y0, z1), (x0 * 0.2, y0 * 0.2, z1 + roof), bars, mat)
            p.pane(((x0, y0, z1), (x1, y1, z1), (x1 * 0.2, y1 * 0.2, z1 + roof), (x0 * 0.2, y0 * 0.2, z1 + roof)))
    if roof:
        p.k.lathe([(w * 0.16, z1 + roof - 1), (w * 0.17, z1 + roof + 1), (w * 0.06, z1 + roof + 5), (w * 0.09, z1 + roof + 9), (0, z1 + roof + 14)], 18 if p.hi else 7, mat=mat)
    else:
        p.pane([(x, y, z1) for x, y in c])


def glass_dome(p, r, z0, h, knob=True):
    prof = [(r, z0)] + [(r * math.cos(a) ** 0.7 if a else r, z0 + h * (0.45 + 0.55 * math.sin(a))) for a in np.linspace(0, math.pi / 2 * 0.97, 9)] + [(0, z0 + h)]
    kc.Kit.lathe(p.k, prof, 48 if p.hi else 14, mat="Pane", ang=80, sh=0.9, wear=0.0)
    p.k.lathe([(r - 1, z0), (r + 3, z0), (r + 3, z0 + 3), (r + 0.4, z0 + 5), (r - 1, z0 + 5)], 52 if p.hi else 16, closed=True, mat="Brass")
    if knob:
        p.k.lathe([(5, h + z0 - 1), (5.6, z0 + h), (2, z0 + h + 2), (3.6, z0 + h + 6), (2, z0 + h + 9), (0, z0 + h + 9.6)], 16 if p.hi else 7, mat="Brass")


def finish_case(p, name, w, d):
    p.socket("Token", (0, 0, LEVEL[name]))
    p.lights.append(((0.0, 0.0, LEVEL[name] + 34.0), 0.35))
    p.block((w, d, 140), (0, 0, 70))


def Case_MeridianEye(p):
    """Round: a turned foot like a sundial, a tall bell of glass."""
    p.urn([(0, 0), (38, 0), (40, 3), (38, 8), (30, 10), (20, 16), (17, 26), (19, 36), (32, 44), (36, 48), (36, 54), (33, 56), (0, 56)], I4, "Wood", 80, lambda a, z: 1.2 * np.abs(np.sin(a * 8)) ** 0.6 * sm(12, 18, z) * sm(42, 34, z), low=16)
    for r, z in ((40.4, 5.5), (36.6, 51)):
        p.k.lathe([(r - 2, z - 2.4), (r + 0.8, z - 2.4), (r + 0.8, z + 2.4), (r - 2, z + 2.4)], 52 if p.hi else 16, closed=True, mat="Brass")
    p.k.lathe([(33, 56), (33.6, 57.6), (0, 57.8)], 44 if p.hi else 14, mat="Slate")
    p.k.ticks(28, 24, (5, 1.1, 0.8), 58.2, long_every=6, mat="Brass") if p.hi else p.k.ring(28, 2, 0.8, (0, 0, 58), 14, mat="Brass")
    p.k.lathe([(9, 57.6), (12, 58), (8, 62), (0, 62)], 24 if p.hi else 8, mat="Brass")
    glass_dome(p, 31, 57, 66)
    p.k.box((1.6, 24, 7), M=T(38.4, 0, 30) @ RY(-14), c=0.5, mat="Brass")
    p.writing(T(39.4, 0, 30) @ RY(76) @ RZ(90), 22, 6, 2)
    finish_case(p, "MeridianEye", 76, 76)


def Case_BloomHeart(p):
    """A little glasshouse of its own, with moss."""
    plinth(p, 62, 62, 48)
    p.k.box((60, 60, 7), (0, 0, 51), c=1, mat="Brass")
    p.mound(0, 0, 53, 29, 29, 6, "Moss", 1.0, 1.4, 3, seg=48, rows=14)
    glass_box(p, 59, 59, 54, 108, 1.5, 24)
    for x, y, s in ((-20, -18, 15), (-21, 19, 13), (19, -21, 11)):
        pl.fern(p, (x, y, 56), s, 9)
    for i in range(6):
        q = polar(21, 60 * i + 11)
        p.k.rock((8, 7, 5), (q[0], q[1], 56), 9, mat="Slate")
    finish_case(p, "BloomHeart", 72, 72)


def Case_LampwrightsKey(p):
    """Tall and narrow, like a lantern."""
    plinth(p, 54, 54, 42)
    p.k.box((48, 48, 3), (0, 0, 43.5), c=0.6, mat="Slate", sh=0.7)
    glass_box(p, 50, 50, 45, 128, 2.0, 18, "Rust")
    p.k.lathe([(0, 44), (13, 44), (14, 46), (6, 50), (0, 50)], 26 if p.hi else 8, mat="Brass")
    p.k.torus(6, 1.4, M=T(0, 0, 166) @ RX(90), seg=20 if p.hi else 8, sides=7 if p.hi else 4, mat="Rust")
    for a in range(4):
        q = RZ(90 * a) @ V3((25, 25, 0))
        p.k.volute(T(q.x, q.y, 48) @ RZ(90 * a + 45) @ RX(90), 11, 1.2, 0.14, "Rust", stem=0.3)
    finish_case(p, "LampwrightsKey", 66, 66)


def Case_NacrePearl(p):
    """The foot is a great shell, the glass a low dome."""
    n = 16

    def shell(u, v):
        a, t = u * TAU, v
        r = lerp(9, 41, t ** 0.8) * (1 + 0.06 * abs(math.cos(a * n / 2)) * t)
        return (r * math.cos(a), r * math.sin(a), 8 + 44 * t ** 1.7 + 2.2 * t * abs(math.cos(a * n / 2)))
    p.k.sheet(shell, 96 if p.hi else 16, 22 if p.hi else 4, t=3.0, wrap=True, mat="Shell", sh=1.1)
    p.urn([(0, 0), (30, 0), (32, 3), (28, 7), (16, 10), (13, 20), (18, 30), (0, 30)], I4, "Slate", 60, None, low=14)
    p.k.lathe([(33.6, 47), (35, 48), (35, 52), (31, 54), (0, 54)], 56 if p.hi else 16, mat="Brass")
    p.k.lathe([(29, 53.6), (22, 55.6), (8, 57), (0, 57.4)], 40 if p.hi else 12, mat="Cloth", sh=1.35, lobe=(lambda a, t: 1 + 0.03 * math.sin(11 * a)) if p.hi else None)
    glass_dome(p, 32, 53, 50)
    p.k.box((1.6, 22, 7), M=T(33.6, 0, 26) @ RY(34), c=0.5, mat="Brass")
    p.writing(T(34.5, 0, 25.6) @ RY(124) @ RZ(90), 20, 6, 2)
    finish_case(p, "NacrePearl", 78, 78)


def Case_EbbsBaton(p):
    """Long and slanted like a music stand."""
    for s in (-1, 1):
        p.urn([(0, 0), (13, 0), (14, 3), (8, 6), (5, 12), (6, 30), (9, 36), (5, 42), (6, 54), (9, 58), (0, 58)], T(0, s * 24, 0), "Wood", 40, low=9)
        p.k.volute(T(8, s * 24, 47) @ RX(90), 14, 1.3, 0.13, "Brass", stem=0.4)
    p.timber((0, -24, 14), (0, 24, 14), 9, 6)
    p.k.box((50, 78, 8), (0, 0, 61), c=1.6, mat="Wood")
    p.k.box((46, 74, 3), (0, 0, 66), c=0.5, mat="Cloth", sh=1.35)
    p.k.box((52, 80, 2.4), (0, 0, 64), c=0.6, mat="Brass")
    glass_box(p, 46, 74, 66, 94, 1.5)
    for s in (-1, 1):                                           # rests
        p.k.sweep(curve([(-6, s * 20, 78), (-5, s * 20, 74), (0, s * 20, 72.6), (5, s * 20, 74), (6, s * 20, 78)], 11), 1.2, 8 if p.hi else 4, mat="Brass")
        p.bar((0, s * 20, 66), (0, s * 20, 73), 1.3)
    p.k.box((1.6, 26, 6), (26.8, 0, 60), c=0.5, mat="Brass")
    for i in range(5):                                          # five lines of music cut into the cloth
        p.k.box((0.7, 66, 0.4), (10 + 2.6 * i, 0, 67.6), c=0, mat="Brass")
    finish_case(p, "EbbsBaton", 56, 84)


def Case_OrphanValve(p):
    """Iron, bolted, with a pipe that goes nowhere."""
    k = p.k
    k.box((68, 68, 8), (0, 0, 4), c=1.4, mat="Rust")
    for a in range(4):
        q = RZ(90 * a) @ V3((28, 28, 0))
        p.k.box((9, 9, 48), (q.x, q.y, 30), c=1.4, mat="Rust")
        p.k.bolt((q.x + 0, q.y, 54), (0, 0, 1), 3, mat="Steel")
        m = RZ(90 * a)
        p.k.box((3, 50, 40), M=m @ T(27, 0, 29), c=0.6, mat="Steel", sh=0.7)
        for y in (-20, 0, 20):
            for z in (14, 44):
                p.k.bolt(m @ V3((28.6, y, z)), m.to_3x3() @ V3((1, 0, 0)), 1.6, mat="Rust")
    pl_pipe(p, [(30, 14, 22), (40, 14, 22), (41, 14, 34), (41, 4, 40), (41, -12, 40), (30, -14, 40)], 4.2)
    k.dial(T(30, 0, 27) @ RY(90) @ RZ(90), 8, 70)
    k.box((66, 66, 6), (0, 0, 55), c=1.4, mat="Rust")
    k.box((56, 56, 2), (0, 0, 58.6), c=0.4, mat="Slate", sh=0.8)
    glass_box(p, 58, 58, 58, 112, 2.2, 0, "Rust")
    for a in range(4):
        m = RZ(90 * a)
        k.box((4, 58, 5), M=m @ T(29, 0, 114), c=0.8, mat="Rust")
    finish_case(p, "OrphanValve", 72, 72)


def pl_pipe(p, pts, r, mat="Brass"):
    path = curve(pts, 30 if p.hi else 9)
    p.k.sweep(path, r, 12 if p.hi else 6, mat=mat)
    for a, b in ((path[0], path[1]), (path[-1], path[-2])):
        p.k.lathe([(r * 0.9, 0), (r * 1.6, 0), (r * 1.6, r * 0.7), (r * 0.9, r * 0.9)], 18 if p.hi else 7, M=aim((b - a).normalized(), a), closed=True, mat="Rust")


# ---------------------------------------------------------------- What bosses leave behind. Same pivot as their case.

def Token_MeridianEye(p):
    z = LEVEL["MeridianEye"] + 24
    m = T(0, 0, z) @ RY(-16)
    p.k.ball(34, (0, 0, z), 40 if p.hi else 14, 28 if p.hi else 10, mat="Shell", sh=1.15)
    e = m @ RY(90)
    p.k.lathe([(13.4, 9.4), (15.4, 10.6), (14.6, 13.6), (11.4, 14.6)], 48 if p.hi else 14, M=e, closed=True, mat="Brass")
    p.k.lathe([(12, 13.4), (8, 15.8), (0, 16.6)], 36 if p.hi else 12, M=e, mat="Teal", sh=0.6)
    for i in range(18 if p.hi else 6):                          # the iris is a dial
        p.k.box((6.4, 0.7, 0.8), M=e @ RZ(360 * i / (18 if p.hi else 6)) @ T(8.4, 0, 15.8) @ RY(22), c=0, mat="Brass")
    p.k.ball((4.4, 9, 9), tuple(e @ V3((0, 0, 16.4))), 16 if p.hi else 8, 10 if p.hi else 5, mat="Ink", M=None)
    for a, b, r in ((90, 0, 21), (72, 62, 23)):                 # meridian rings with degrees
        w = T(0, 0, z) @ RZ(b) @ RX(a)
        p.k.lathe([(r - 1.6, -1), (r, -1), (r, 1), (r - 1.6, 1)], 64 if p.hi else 18, M=w, closed=True, mat="Brass")
        if p.hi:
            p.k.ticks(r - 0.8, 36, (1.0, 0.4, 2.6), 0, M=w, mat="Rust")
    p.bar((0, 0, LEVEL["MeridianEye"] - 2), (0, 0, z - 20), 2.2)
    p.lights.append(((18.0, 0.0, z), 0.3))


def Token_BloomHeart(p):
    z = LEVEL["BloomHeart"]
    for ring, (n, s, op) in enumerate(((6, 27, 58), (5, 25, 74), (4, 22, 85))):
        fr = [T(0, 0, z + 5) @ RZ(360 * (i + 0.5 * ring) / n) @ T(3, 0, 0) @ RY(-op) @ SC(s) for i in range(n)]
        p.leaves(fr, "petal", ("Cloth", "Linen", "Cloth")[ring], (1.5, 1.9), fine=2.0, thin=1)
    p.k.ball((15, 14, 20), (0, 0, z + 21), 26 if p.hi else 10, 18 if p.hi else 7, mat="Teal", sh=0.95, bump=lambda d: 1 + 0.10 * math.cos(5 * math.atan2(d.y, d.x)) * (1 - d.z * d.z))
    for i in range(6):                                          # vessels that hold it
        a = 60 * i
        p.k.sweep(curve([V3(polar(3, a, z + 6)), V3(polar(8.6, a + 14, z + 14)), V3(polar(8.4, a + 30, z + 24)), V3(polar(3, a + 44, z + 32))], 14 if p.hi else 5), [1.3, 1.1, 0.4], 7 if p.hi else 3, mat="Kelp")
    p.rosette((0, 0, z + 2), 9, 24, "oval", "Kelp", (4, 26), thin=1)
    p.lights.append(((0.0, 0.0, z + 22.0), 0.35))


def Token_LampwrightsKey(p):
    z = LEVEL["LampwrightsKey"]
    k = p.k
    k.lathe([(0, z), (3.4, z), (3.4, z + 4), (2.6, z + 5), (2.6, z + 36), (4.4, z + 38), (4.4, z + 42), (3, z + 44), (0, z + 44)], 20 if p.hi else 8, mat="Brass")
    for i, (h, w) in enumerate(((4, 15), (9.6, 10), (15.2, 13))):  # the bit, cut like waves
        k.box((3, w, 4.2), (0, w / 2 + 1, z + h + 2), c=0.6, mat="Brass")
        k.box((3.2, 3.2, 7), (0, w - 0.4, z + h + 2.6), c=0.6, mat="Brass")
    for y in (-1, 1):                                           # the bow is a lamp between two scrolls
        k.sweep(curve([(0, 0, z + 43), (0, y * 12, z + 49), (0, y * 14, z + 61), (0, y * 5, z + 71), (0, y * 1.5, z + 67)], 24 if p.hi else 8), [2.4, 2.2, 1.2], 9 if p.hi else 5, mat="Brass")
    k.lathe([(0, z + 47), (4.4, z + 48), (6.6, z + 54), (5.4, z + 60), (2, z + 65), (0, z + 66)], 22 if p.hi else 8, mat="Amber", sh=1.05, ang=80)
    for a in range(4):
        k.sweep(curve([V3(polar(4.8, 90 * a + 45, z + 47)), V3(polar(7.4, 90 * a + 45, z + 54)), V3(polar(3, 90 * a + 45, z + 65))], 9), 0.6, 6 if p.hi else 3, mat="Rust")
    k.torus(4.4, 1.0, M=T(0, 0, z + 76) @ RX(90), seg=22 if p.hi else 8, sides=7 if p.hi else 4, mat="Brass")
    p.lights.append(((0.0, 0.0, z + 56.0), 0.4))


def Token_NacrePearl(p):
    z = LEVEL["NacrePearl"]
    for low in (1, 0):                                          # two halves of its shell, ajar
        m = T(-15, 0, z + (1 if low else 3)) @ RY(0 if low else -58)

        def half(u, v, low=low):
            a = lerp(-78, 78, u)
            t = v ** 0.85
            r = 36 * t * (1 - 0.10 * abs(a / 78) ** 3)
            q = polar(r, a)
            rib = 0.8 * abs(math.cos(u * 11 * math.pi)) * t
            dish = 6.5 * math.sin(math.pi * min(1, t * 0.98))
            return m @ V3((q[0], q[1] * 0.92, (-dish - rib if low else dish + rib) + (7 if low else 0)))
        p.k.sheet(half, 66 if p.hi else 12, 20 if p.hi else 4, t=1.6, mat="Shell", sh=1.0)
    p.k.ball(22, (3, 0, z + 14), 44 if p.hi else 14, 30 if p.hi else 10, mat="Shell", sh=1.7)
    p.k.ball(22.5, (3, 0, z + 14), 30 if p.hi else 10, 20 if p.hi else 7, mat="Veil", sh=0.5)
    for i in range(7):
        q = polar(16 + 3 * (i % 2), -84 + 28 * i)
        p.k.ball(3.6 + (i % 3), (q[0] - 2, q[1], z + 5.6), 12 if p.hi else 6, 8 if p.hi else 4, mat="Shell", sh=1.5)
    p.lights.append(((6.0, 0.0, z + 30.0), 0.3))


def Token_EbbsBaton(p):
    z = LEVEL["EbbsBaton"]
    k = p.k
    m = T(0, 0, z) @ RX(-90)                                    # Z of m runs along Y
    k.lathe([(0, -32), (2.2, -31.4), (3.4, -29), (2.4, -26), (1.6, -25), (2.3, -14), (2.7, -9), (1.9, -7), (3.0, -5.6), (1.5, -4), (1.2, 10), (0.7, 29), (0, 31)], 22 if p.hi else 7, M=m, mat="Bone")
    for s in (0, 180):                                          # a wave that winds round the grip
        k.sweep([m @ V3(polar(2.9 + 0.5 * math.sin(i * 0.5), 26 * i + s, -25 + 17 * i / 40)) for i in range(0, 41, 1 if p.hi else 4)], 0.6, 7 if p.hi else 3, mat="Brass")
    k.ball(6.4, tuple(m @ V3((0, 0, -33))), 18 if p.hi else 8, 12 if p.hi else 5, mat="Teal", sh=0.85)
    for i in range(5):                                          # crest breaking from the top of the grip
        k.tongue([m @ V3(polar(2, 72 * i, -5)), m @ V3(polar(6, 72 * i + 16, -7)), m @ V3(polar(8.4, 72 * i + 44, -3)), m @ V3(polar(6.6, 72 * i + 66, 0))], (1.5, 1.2, 0.2), 0.6, "Brass")
    k.ball(2.6, tuple(m @ V3((0, 0, 31))), 12 if p.hi else 6, 8 if p.hi else 4, mat="Teal", sh=1.0)


def Token_OrphanValve(p):
    z = LEVEL["OrphanValve"]
    k = p.k
    k.lathe([(8, z), (12, z), (12, z + 3), (7, z + 4), (6, z + 9), (9, z + 14), (9.4, z + 20), (5, z + 25), (3, z + 27), (3, z + 32), (0, z + 32)], 30 if p.hi else 9, mat="Rust")
    for s in (-1, 1):
        k.lathe([(5.6, 0), (5.6, 9), (9, 9.4), (9, 12.6), (5, 13)], 24 if p.hi else 8, M=T(0, 0, z + 16) @ RX(90 * s) @ T(0, 0, 5), mat="Rust")
        for i in range(6 if p.hi else 0):
            w = T(0, 0, z + 16) @ RX(90 * s) @ T(0, 0, 17.6)
            k.bolt(w @ V3(polar(7.6, 60 * i, 0)), w.to_3x3() @ V3((0, 0, 1)), 0.9)
    w = T(0, 0, z + 32) @ RY(12)
    k.torus(17, 2.2, M=w, seg=52 if p.hi else 14, sides=10 if p.hi else 5, mat="Brass")
    for i in range(5):
        k.sweep(curve([w @ V3(polar(2, 72 * i, 0)), w @ V3(polar(9, 72 * i + 12, 1.2)), w @ V3(polar(16.6, 72 * i, 0))], 9 if p.hi else 4), 1.3, 8 if p.hi else 4, mat="Brass")
        k.ball(4.8, tuple(w @ V3(polar(19, 72 * i + 36, 0))), 12 if p.hi else 6, 8 if p.hi else 4, mat="Brass")
    k.lathe([(4.6, -2), (5, 0), (4, 2.4), (0, 3)], 18 if p.hi else 8, M=w, mat="Steel")
    k.ball((9, 9, 11), (9.4, 0, z + 17), 16 if p.hi else 8, 11 if p.hi else 5, mat="Amber", sh=0.8)
    k.lathe([(3.8, 0), (6.4, 0), (6.4, 2.4), (3.8, 3)], 22 if p.hi else 8, M=T(9, 0, z + 17) @ RY(90), closed=True, mat="Brass")
    p.lights.append(((16.0, 0.0, z + 18.0), 0.25))


# ---------------------------------------------------------------- Chart table and its sheet

TOPZ = 90.0


def ChartTable(p):
    """Made from a ship's hatch: two carved trestles, a rack of rolls below, brass rail, lamps on arms at the back corners."""
    for s in (-1, 1):
        y = s * 104.0
        for sx in (-1, 1):
            p.timber((sx * 62, y, 6), (sx * 30, y, 80), 15, 14, up=(0, 1, 0))
            p.k.volute(T(sx * 66, y, 26) @ RX(90) @ SC(sx, 1, 1), 22, 1.3, 0.15, "Wood", stem=0.4)
        p.timber((-84, y, 6), (84, y, 6), 18, 12)
        p.timber((-50, y, 44), (50, y, 44), 14, 9)
        p.timber((-82, y, 78), (82, y, 78), 16, 10)
        p.k.gear(17, 16, 4, M=T(0, y + s * 9, 58) @ RX(90), mat="Brass", spokes=6)
    p.timber((0, -104, 30), (0, 104, 30), 16, 10)
    n = 7
    for i in range(n):
        x = -96 + 192 * (i + 0.5) / n
        p.timber((x, -150 + 2 * (i % 3), TOPZ - 4.5), (x, 150 - 2 * ((i + 1) % 3), TOPZ - 4.5), 192 / n - 0.9, 7, res=0.9)
    for s in (-1, 1):                                           # iron bands and corners
        p.k.box((198, 7, 1.6), (0, s * 122, TOPZ - 0.6), c=0.4, mat="Rust")
        for i in range(8):
            p.nail((-90 + 25.7 * i, s * 122, TOPZ + 0.2), (0, 0, 1), 1.6)
        for sx in (-1, 1):
            p.k.box((18, 18, 10), (sx * 91, s * 144, TOPZ - 4.6), c=1.4, mat="Brass")
            p.k.lathe([(3.4, 0), (2.6, 3), (3.8, 8), (2.4, 11), (0, 12)], 16 if p.hi else 7, (sx * 92, s * 145, TOPZ), mat="Brass")
    p.k.sweep([(-92, -145, TOPZ + 8), (-92, 0, TOPZ + 8), (-92, 145, TOPZ + 8)], 1.4, 9 if p.hi else 4, mat="Brass")       # rail at the back
    for y in (-96, -48, 0, 48, 96):
        p.bar((-92, y, TOPZ), (-92, y, TOPZ + 8), 1.4)
    import kit_world3 as w3
    rng = random.Random(6)
    for z, count in ((40, 6), (52, 5), (63, 4)):                # rolls below
        for i in range(count):
            y = -86 + 172 / 6 * (i + 0.5 + 0.5 * (6 - count))
            w3.scroll(p.k, T(rng.uniform(-6, 6), y * 0.52, z) @ RZ(rng.uniform(-3, 3)), 6.4, 104, 14 if p.hi else 7, sh=rng.uniform(0.75, 1.0), tie=i % 2 == 0)
    for s in (-1, 1):
        p.pole((-72, s * 72, 35), (72, s * 72, 35), 3.4, seg=5)
    for s in (-1, 1):                                           # lamps on arms
        x, y = -84, s * 136
        p.k.lathe([(9, 0), (10, 1), (6, 4), (3, 6), (2.4, 30), (4, 32), (2.4, 34), (2.2, 46), (0, 46)], 20 if p.hi else 7, (x, y, TOPZ), mat="Brass")
        p.k.sweep(curve([(x, y, TOPZ + 44), (x + 6, y - s * 2, TOPZ + 58), (x + 26, y - s * 10, TOPZ + 62), (x + 42, y - s * 16, TOPZ + 54)], 14), [2.2, 1.6], 9 if p.hi else 4, mat="Brass")
        p.lantern((x + 42, y - s * 16, TOPZ + 32), 9, 23, light=0.9)
    # Things on the rim that the sheet leaves free.
    zt = TOPZ - 0.6
    w3.pile(p.k, -66, 8, zt, 3, 24, twist=10, drift=1)
    p.k.lathe([(0, 0), (7, 0), (8, 2), (7, 9), (4, 11), (4.6, 13), (0, 12)], 20 if p.hi else 8, (-74, -52, zt), mat="Slate")
    pl_feather(p, T(-74, -52, zt + 11) @ RY(-64) @ RZ(30), 30)
    armi = T(-70, 78, zt + 21)
    pl.armillary(p, armi @ RX(18), 15)
    p.k.lathe([(0, 0), (9, 0), (10, 1.4), (4, 4), (2, 7), (0, 7)], 20 if p.hi else 8, (-70, 78, zt), mat="Brass")
    p.block((196, 300, 110), (0, 0, 55))
    p.socket("Sheet", (0, 0, 0))
    p.grow = pl.damp(-20, 22, 0.6, 50, 0.2)


def pl_feather(p, m, size, mat="Linen"):
    p.k.sweep([m @ V3((size * t, 0, size * 0.10 * math.sin(t * 2.4))) for t in (0, 0.25, 0.5, 0.75, 1.0)], [size * 0.022, size * 0.006], 6 if p.hi else 3, mat="Bone")
    for s in (-1, 1):
        def vane(u, v, s=s):
            t = lerp(0.28, 1.0, u)
            w = size * 0.13 * math.sin(math.pi * min(1, (u + 0.06) * 0.94)) ** 0.6
            return m @ V3((size * t - v * size * 0.05, s * w * v * (1 - 0.15 * (math.sin(u * 40) > 0.93)), size * 0.10 * math.sin(t * 2.4) - 0.3 * v))
        p.k.sheet(vane, 26 if p.hi else 4, 3 if p.hi else 1, t=0.35, mat=mat)


ROADS = ((-34.0, -62.0), (-46.0, -20.0), (-46.0, 24.0), (-34.0, 66.0))


def ChartSheet(p):
    """The big sheet that lies on the table: coast and depths, the harbour at the near edge, four roads down to the far one."""
    z0 = TOPZ + 0.7
    p.fine *= 1.0

    def paper(x, y):
        """Height of the sheet at a place; the ends roll up."""
        e = max(0.0, abs(y) - 104) / 20
        return z0 + 0.9 * wob((x, y, 0), 34, 3) * (1 if abs(y) < 104 else 0.4) + 0.9

    def skin(u, v):
        y = lerp(-124, 124, v)
        x = lerp(-56, 80, u) + 1.2 * wob((y, u * 3, 5), 9, 2) * (1 if u in (0.0, 1.0) else 0)
        e = max(0.0, abs(y) - 106) / 18
        if e > 0:                                               # a roll of 4 cm
            a = min(1.0, e) * 4.6
            r = 4.2 - 1.2 * e
            return (x, math.copysign(106 + r * math.sin(a), y), paper(x, 104) + r * (1 - math.cos(a)))
        return (x, y, paper(x, y))
    p.k.sheet(skin, 30 if p.hi else 6, 74 if p.hi else 20, t=0.5, mat="Paper", sh=1.05, wear=0.0)
    q = lambda x, y, h=0.55: V3((x, y, paper(x, y) + h))
    k = p.k

    def line(pts, r, mat="Ink", n=None, dash=False, sh=1.0):
        c = curve([V3((x, y, 0)) for x, y in pts], n or (40 if p.hi else 10))
        run = [q(a.x, a.y) for a in c]
        if dash:
            for i in range(0, len(run) - 2, 4):
                k.sweep(run[i:i + 3], r, 5 if p.hi else 3, flat=0.45, mat=mat, sh=sh)
        else:
            k.sweep(run, r, 6 if p.hi else 3, flat=0.45, mat=mat, sh=sh)
    line([(74, -100), (74, 0), (74, 100)], 0.5, n=9)            # border
    line([(-50, -100), (-50, 0), (-50, 100)], 0.5, n=9)
    for s in (-1, 1):
        line([(74, s * 100), (12, s * 100), (-50, s * 100)], 0.5, n=9)
    rng = random.Random(31)
    for i in range(7 if p.hi else 4):                           # depth lines, one below the other
        x = 48 - (13 if p.hi else 25) * i
        line([(x + rng.uniform(-3, 3) + 4 * math.sin(j * 1.1 + i), -98 + 196 * j / 9) for j in range(10)], 0.32, n=60 if p.hi else 12, sh=0.8)
    # The harbour: a ring of rafts and a bell.
    for r in (13, 10.6):
        k.sweep([q(56 + r * math.cos(TAU * i / 40), r * math.sin(TAU * i / 40)) for i in range(0, 41, 1 if p.hi else 4)], 0.7, 6 if p.hi else 3, flat=0.5, mat="Brass")
    k.plate([(5, -5), (3.6, -3.4), (3, 2), (0, 5), (-3, 2), (-3.6, -3.4), (-5, -5)], 0.7, M=T(*q(56, 0)) @ RZ(90), mat="Brass")
    # Four roads. The code can light the ones that are on offer: their ends are sockets.
    for i, (x, y) in enumerate(ROADS):
        pts = [(43, y * 0.13), (30, y * 0.34 + 4 * (-1) ** i), (12, y * 0.72 - 5 * (-1) ** i), (-8, y * 0.92 + 5 * (-1) ** i), (x + 12, y)]
        line(pts, 1.1, "Cloth", 46 if p.hi else 13, dash=True, sh=1.3)
        for j, f in enumerate((0.3, 0.55, 0.8)):
            c = curve([V3((a, b, 0)) for a, b in pts], 41)[int(40 * f)]
            k.lathe([(2.1, -0.2), (2.0, 0.6), (0, 0.8)], 14 if p.hi else 6, tuple(q(c.x, c.y, 0.2)), mat="Ink")
        k.lathe([(10.4, 0), (10.8, 0.8), (9.0, 1.0), (8.8, 0.4), (0, 0.4)], 36 if p.hi else 10, tuple(q(x, y, 0)), mat="Brass")
        k.lathe([(8.6, 0.5), (0, 0.6)], 26 if p.hi else 8, tuple(q(x, y, 0)), mat="Paper", sh=0.7)
        p.socket(f"Road_{i + 1}", (x, y, paper(x, y) + 2))
    c = T(*q(38, 74, 0.2))                                      # compass rose
    for r in (17, 14):
        k.sweep([c @ V3(polar(r, 9 * i)) for i in range(0, 41, 1 if p.hi else 4)], 0.45, 5 if p.hi else 3, flat=0.5, mat="Ink")
    k.plate(star(4, 16, 3.4, 0), 0.7, M=c, mat="Ink")
    k.plate(star(4, 9, 2.6, 45), 0.9, M=c, mat="Brass")
    c = T(*q(40, -72, 0.2))                                     # a beast in the margin: long, coiled, friendly
    k.sweep([c @ V3((lerp(-20, 22, t / 30), 7 * math.sin(t * 0.55), 0.3)) for t in range(0, 31, 1 if p.hi else 3)], [2.6, 2.4, 1.6, 0.5], 7 if p.hi else 4, flat=0.4, mat="Ink")
    k.ball((9, 6.4, 2), tuple(c @ V3((-22, 0, 0.5))), 14 if p.hi else 6, 6 if p.hi else 4, mat="Ink")
    for x, y in ((66, -92), (66, 92), (-44, -92), (-44, 92)):   # weights
        k.lathe([(0, 0), (6, 0), (6.6, 1), (6.6, 4), (4, 6), (2.6, 8), (4, 10), (3, 12.6), (0, 13)], 22 if p.hi else 8, tuple(q(x, y, 0)), mat="Brass" if x > 0 else "Rust")
    d = T(*q(22, 40, 1)) @ RZ(35)                               # dividers, on their way
    for s in (-1, 1):
        k.sweep([d @ V3((s * 12, 0, 0)), d @ V3((s * 5, 0, 12)), d @ V3((0, 0, 20))], [0.4, 1.3, 1.5], 7 if p.hi else 4, mat="Brass")
    k.ball(4.4, tuple(d @ V3((0, 0, 21))), 12 if p.hi else 6, 8 if p.hi else 4, mat="Brass")


# ---------------------------------------------------------------- Noticeboard

def Noticeboard(p):
    """Two posts under half a dinghy, boards full of slips, four little pictures of the places, a lamp and a bell."""
    for s in (-1, 1):
        p.pole((0, s * 128, -8), (0, s * 124, 240), 9.5, cover=0.15)
        p.timber((-34, s * 128, 5), (34, s * 128, 5), 15, 11)
        p.timber((28, s * 128, 8), (4, s * 127, 62), 9, 8, up=(0, 1, 0))
        p.timber((-28, s * 128, 8), (-4, s * 127, 62), 9, 8, up=(0, 1, 0))
        p.lash(T(0, s * 126, 74), 9.4, 5, 2.0)
        p.lash(T(0, s * 125, 204), 9.0, 5, 2.0)
        p.block((40, 30, 200), (0, s * 126, 100))
    p.block((24, 230, 160), (0, 0, 130))
    for i in range(6):
        z = 82 + 21.4 * i
        p.timber((0, -122 + 3 * (i % 2), z), (0, 122 - 3 * ((i + 1) % 2), z), 20.4, 5.5, up=(1, 0, 0), res=0.9)
    for z in (68, 203):
        p.timber((3, -126, z), (3, 126, z), 9, 11, up=(1, 0, 0))
    # The roof: a dinghy cut in half along its keel.
    fn = pl.hull_points(31, 300, 34)
    M = T(-9, 0, 226)
    p.strakes(fn, 9, 60, 2.6, low=(1, 9), M=M, shade=(0.72, 1.0))
    keel = [M @ V3(fn(np.array(0.5), np.array(v)).tolist()) + V3((0, 0, 3)) for v in np.linspace(0.01, 0.985, 20)]
    p.k.sweep(keel[:: 1 if p.hi else 4], 1.0, section=[(-3.4, -4), (3.4, -4), (2.6, 4), (-2.6, 4)], up=(1, 0, 0), mat="Wood", sh=0.95)
    for s in (0, 1):
        rim = [M @ V3(fn(np.array(float(s)), np.array(v)).tolist()) for v in np.linspace(0, 0.99, 22)]
        p.k.sweep(rim[:: 1 if p.hi else 4], 1.0, section=[(-2.4, -3), (2.4, -3), (2.4, 3), (-2.4, 3)], mat="Wood", sh=1.05)
    F = Matrix(((0, 0, 1), (1, 0, 0), (0, 1, 0))).to_4x4()       # X right for the reader, Y up, Z towards him
    at = lambda y, z, h=3.2, a=0.0: T(h, y, z) @ F @ RZ(a)
    # Four pictures of the places in a row; their next stage is what the screen asks for.
    for i, name in enumerate(("Garden", "Kennel", "Dock", "Museum")):
        y = -84 + 56 * i
        m = at(y, 112, 5.4)
        p.k.box((44, 44, 1.2), M=m @ T(0, 0, 0.6), c=0, mat="Paper", sh=1.1)
        for s in (-1, 1):
            p.k.box((50, 4.4, 4), M=m @ T(0, s * 23.6, 1.4), c=0.9 if p.hi else 0, mat="Brass")
            p.k.box((4.4, 50, 4), M=m @ T(s * 23.6, 0, 1.4), c=0.9 if p.hi else 0, mat="Brass")
        d = m @ T(0, -2, 1.6)
        if name == "Garden":
            p.k.plate([(-9, -15), (9, -15), (11, -4), (-11, -4)], 0.8, M=d, mat="Leather", sh=1.3)
            p.k.sweep([d @ V3((0, -4, 0.3)), d @ V3((1, 6, 0.3)), d @ V3((0, 14, 0.3))], 0.9, 5 if p.hi else 3, mat="Kelp")
            p.leaves([d @ T(0, 2 + 4.4 * j, 0.6) @ RZ(90 + s * 58) @ SC(14 - 1.4 * j) for j in range(3) for s in (-1, 1)], "oval", "Kelp", (1.2, 1.6), thin=1)
        elif name == "Kennel":
            pl.paw(p, d @ T(0, -2, 0), 13, "Leather", 1.4)
        elif name == "Dock":
            p.k.plate([(-17, -6), (-11, -14), (11, -14), (17, -5), (0, -7)], 0.8, M=d, mat="Leather", sh=1.3)
            p.k.plate([(1.5, -4), (1.5, 16), (14, -2)], 0.8, M=d, mat="Cloth", sh=1.4)
            p.k.plate([(-1.5, -4), (-1.5, 11), (-11, -3)], 0.8, M=d, mat="Cloth", sh=1.4)
        else:
            p.k.plate([(-16, -14), (16, -14), (16, -10), (-16, -10)], 0.8, M=d, mat="Leather", sh=1.3)
            for x in (-12, -4, 4, 12):
                p.k.box((3, 11, 0.8), M=d @ T(x, -4.6, 0), c=0, mat="Leather", sh=1.3)
            p.k.plate([(-17, 1), (17, 1)] + [polar(13, a)[:2] and (13 * math.cos(math.radians(a)), 3 + 13 * math.sin(math.radians(a))) for a in range(0, 181, 15)], 0.8, M=d, mat="Leather", sh=1.3)
        p.socket(name, (8, y, 112))
    rng = random.Random(17)
    for i in range(24):                                         # slips over slips, pinned
        y, z = -108 + 216 * ((i * 0.381966) % 1.0), rng.uniform(155, 186) if i % 5 else rng.uniform(84, 92)
        w, h = rng.uniform(18, 34), rng.uniform(20, 32)
        m = at(y, z, 3.1 + 0.22 * i, rng.uniform(-9, 9))
        curl = rng.uniform(0.5, 4.5)
        p.k.sheet(lambda u, v, m=m, w=w, h=h, curl=curl: m @ V3(((u - 0.5) * w, (0.5 - v) * h, 0.4 + curl * v ** 3 * abs(u * 2 - 1) ** 1.5)), 7 if p.hi else 2, 8 if p.hi else 2, t=0.35, mat="Paper" if i % 6 else "Linen", sh=rng.uniform(0.8, 1.2))
        if p.hi or i % 2 == 0:
            p.writing(m @ T(0, h * 0.08, 0.6), w * 0.86, h * 0.62, rng.randint(3, 5), seed=i)
        pin = m @ V3((0, h * 0.42, 1.0))
        p.k.ball(2.8, tuple(pin), 9 if p.hi else 5, 6 if p.hi else 3, mat=("Brass", "Cloth", "Steel")[i % 3], sh=1.3)
    # What hangs beside it.
    p.k.sweep(curve([(4, -124, 196), (16, -128, 212), (34, -130, 210), (42, -131, 198)], 12), 1.9, 8 if p.hi else 4, mat="Rust")
    p.lantern((42, -131, 172), 11, 28, light=1.1)
    p.k.sweep(curve([(4, 124, 192), (14, 128, 202), (28, 130, 200)], 10), 1.7, 8 if p.hi else 4, mat="Rust")
    p.urn([(0, 9), (4, 8), (7, 4), (8.4, -3), (10, -9), (12.4, -12), (11, -12.4), (8, -6), (0, 2)], T(28, 130, 184), "Brass", 40, low=9)
    p.rope([(28, 130, 184), (28, 130, 166), (30, 130, 148)], 1.1)
    # At its foot: a bench plank with a pot of brushes and a sleeping coil.
    for s in (-1, 1):
        p.timber((30, s * 66, 0), (30, s * 66, 34), 24, 7, up=(0, 1, 0))
    p.timber((23, -88, 37), (23, 88, 37), 14, 5)
    p.timber((38, -88, 37), (38, 88, 37), 14, 5)
    p.block((40, 180, 50), (30, 0, 25))
    t = pl.pot(p, 30, 58, 9, 14, "Slate", 1, z=39.6)
    for i in range(4):
        q = V3((30, 58, t))
        p.pole(q, q + V3((3 - 2 * i, 4 * (i % 2) - 2, 17 + 2 * i)), 0.8, seg=4)
    p.coil(32, -52, 39.6, 12, 1.8, 3)
    p.grow = pl.damp(-20, 30, 0.7, 50, 0.3)


# ---------------------------------------------------------------- Calling: a ring round the fire, and the signs of the five

SIGN_AT = (72.5, 17.5, 127.5, -37.5)                             # degrees in Unreal; the seats stand between them


def CallingRing(p):
    """Lies flat round SM_Moor_FirePit (free middle of 200): slate segments, a channel of live coals, a brass line of stars, four feet for the signs."""
    rng = random.Random(9)
    n = 24
    for i in range(n):
        a = 360 * i / n
        for r0, r1, h, s in ((104, 128, 9, 0), (146, 176, 8, 1)):
            aa = a + (7.5 if s else 0)
            rm, w = (r0 + r1) / 2, TAU * (r0 + r1) / 2 / n - 1.0
            m = RZ(aa) @ T(rm, 0, 0)
            sh = rng.uniform(0.75, 1.05)
            if p.hi:
                p.stone((-(r1 - r0) / 2, -w / 2, 0), ((r1 - r0) / 2, w / 2, h), 1.5, 2.4, 0.55, 0.8, 0.8, 0.8, (), seed=i + 40 * s + 1.5, mat="Slate", M=m, shade=sh)
            else:
                p.k.box((r1 - r0, w, h), M=m @ T(0, 0, h / 2), c=1.6, mat="Slate", sh=sh)
    p.k.lathe([(126, 0), (126, 3.4), (148, 3.4), (148, 0)], 72 if p.hi else 24, closed=True, mat="Cinder", sh=0.8)
    if p.hi:
        for i in range(330):
            a, r = rng.uniform(0, 360), rng.uniform(130, 144)
            s = rng.uniform(4, 8)
            q = polar(r, a, 4 + rng.uniform(0, 2.4))
            live = i % 6 == 0
            p.k.rock((s, s * 0.9, s * 0.8), tuple(q), 8, mat="Amber" if live else "Cinder", sh=rng.uniform(0.25, 0.6) if live else rng.uniform(0.6, 1.2))
    else:
        for i in range(22):
            p.k.box((7, 5, 4), M=RZ(16.3 * i) @ T(130 + 14 * ((i * 0.618) % 1), 0, 4) @ RZ(40 * i), c=0, mat="Amber", sh=0.45)
    p.k.lathe([(150, 7.4), (152.4, 9.6), (155, 7.4)], 96 if p.hi else 30, closed=True, mat="Brass")
    p.k.lathe([(168, 7.0), (170, 9.0), (172, 7.0)], 96 if p.hi else 30, closed=True, mat="Brass")
    for i in range(16):
        p.k.plate(star(4, 7.4, 2.4, 0), 1.8, M=RZ(22.5 * i) @ T(161.5, 0, 9.0), c=0.3, mat="Brass")
    for i, a in enumerate(SIGN_AT):
        b = -a                                                  # Blender turns the other way
        q = polar(196, b)
        p.k.lathe([(0, 0), (30, 0), (31, 2), (28, 7), (20, 9), (12, 12), (0, 12)], 40 if p.hi else 12, (q[0], q[1], 0), mat="Slate")
        p.k.torus(24.4, 1.3, (q[0], q[1], 8.4), 40 if p.hi else 12, 7 if p.hi else 3, mat="Brass")
        p.k.box((26, 8, 7), M=RZ(b) @ T(180, 0, 4.6), c=1, mat="Brass")
        p.socket(f"Sign_{i + 1}", (q[0], q[1], 12), 0)
        l = polar(137, b)
        p.lights.append(((l[0], l[1], 22.0), 0.5))
    p.grow = lambda V: 0.35 * sm(0.1, 0.5, pn(V, 50, 3))


def sign_post(p, trim="Brass"):
    """The staff under every sign; its disc looks along +X at 128 high."""
    p.urn([(0, 0), (15, 0), (16, 2), (11, 5), (6, 8), (4.4, 14), (4, 40), (5.6, 44), (4, 48), (3.6, 82), (6, 88), (8, 92), (4, 95), (0, 95)], I4, "Wood", 40, lambda a, z: 0.35 * np.cos(a * 6) * sm(14, 18, z) * sm(82, 78, z), low=9, step=1.5)
    for z, r in ((3, 15.6), (44, 5.8), (91, 8)):
        p.k.torus(r, 1.1, (0, 0, z), 30 if p.hi else 9, 7 if p.hi else 3, mat=trim)
    D = T(0, 0, 128) @ Matrix(((0, 0, 1, 0), (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))       # X right for who looks at it, Y up, Z towards him
    p.k.lathe([(30, -3), (34, -3), (35, 0), (34, 3), (30, 3)], 64 if p.hi else 18, M=D, closed=True, mat=trim)
    p.k.lathe([(31, -1.6), (31, 0.4), (0, 0.8)], 48 if p.hi else 16, M=D, mat="Slate", sh=0.55)
    p.k.lathe([(31, -1.2), (31, -2.0), (0, -2.2)][::-1], 48 if p.hi else 16, M=D, mat="Wood")
    if p.hi:
        for i in range(16):
            p.nail(D @ V3(polar(32.2, 22.5 * i, 3.1)), (1, 0, 0), 1.2)
    p.k.lathe([(6, 0), (4, 3), (0, 9)], 14 if p.hi else 6, (0, 0, 162), mat=trim)
    p.block((34, 60, 170), (0, 0, 85))
    p.socket("Glow", (14, 0, 128))
    return D @ T(0, 0, 1.2)


def Sign_Wizard(p):
    """A lens with a live point, two orbits round it."""
    d = sign_post(p)
    p.k.lathe([(9.6, 0), (12.4, 0), (12.8, 3), (9.6, 4)], 40 if p.hi else 12, M=d, closed=True, mat="Brass")
    p.k.lathe([(10.4, 1), (8, 4.6), (0, 6.4)], 32 if p.hi else 10, M=d, mat="Teal", sh=0.9)
    for a, r, w in ((24, 24, 9), (-38, 26, 11)):
        path = [d @ RZ(a) @ V3((r * math.cos(TAU * i / 48), w * math.sin(TAU * i / 48), 4 + 5 * math.sin(TAU * i / 48))) for i in range(0, 49, 1 if p.hi else 4)]
        p.k.sweep(path, 1.1, 8 if p.hi else 4, mat="Brass")
        p.k.ball(6, tuple(path[len(path) // 7]), 14 if p.hi else 7, 10 if p.hi else 5, mat="Amber", sh=1.0)
    for i in range(3):
        p.k.plate(star(4, 4.6, 1.4, 90), 1.6, M=d @ T(*polar(22, 100 + 34 * i, 0.6)), c=0.3, mat="Linen", sh=1.2)


def Sign_Bellwarden(p):
    """A bell over two waves."""
    d = sign_post(p)
    prof = [(0, 17), (4, 16.6), (8, 13), (9.6, 5), (11.4, -3), (15.4, -8), (15.4, -10.4), (0, -10.4)]
    p.k.lathe([(r, z) for r, z in reversed(prof)], 40 if p.hi else 12, M=d @ RX(-90) @ SC(1, 0.55, 1) @ T(0, 0, 0), mat="Brass")
    p.k.lathe([(12.0, -4), (13.4, -3), (12.4, -1)], 40 if p.hi else 10, M=d @ RX(-90) @ SC(1, 0.56, 1), closed=True, mat="Rust")
    p.k.ball((7, 7, 6), tuple(d @ V3((0, -13.4, 3))), 14 if p.hi else 6, 10 if p.hi else 4, mat="Amber", sh=0.95)
    p.k.torus(3.4, 1.2, M=d @ T(0, 19.6, 1), seg=20 if p.hi else 8, sides=7 if p.hi else 4, mat="Brass")
    for j in range(2):
        p.k.sweep([d @ V3((-22 + 44 * i / 40, -18 - 5 * j + 1.9 * math.sin(i * 0.62 + j * 1.5), 1.2)) for i in range(0, 41, 1 if p.hi else 4)], [0.5, 1.5, 0.5], 7 if p.hi else 4, mat="Teal", sh=0.55)


def Sign_Harrier(p):
    """A barbed bolt with a line, and a gull's wing."""
    d = sign_post(p)
    m = d @ RZ(38)
    p.k.sweep([m @ V3((-22, 0, 3)), m @ V3((16, 0, 3))], 1.7, 10 if p.hi else 5, mat="Wood", sh=1.1)
    p.k.plate([(12, 0), (9, 7), (15, 4), (27, 0), (15, -4), (9, -7)], 2.6, M=m @ T(0, 0, 3), c=0.7, mat="Steel", sh=1.2)
    for s in (-1, 1):
        p.k.plate([(-24, s * 1.4), (-28, s * 7), (-18, s * 7), (-13, s * 1.4)], 1.4, M=m @ T(0, 0, 3), c=0.3, mat="Linen", sh=1.2)
    p.k.sweep([m @ V3((-20 + 0.45 * i + 0, 6.4 * math.sin(i * 0.19), 2.4 + 2.2 * math.cos(i * 0.4))) for i in range(0, 61, 1 if p.hi else 5)], 0.8, 6 if p.hi else 3, mat="Linen")
    for i in range(5):
        a = 112 + 15 * i
        p.leaves([d @ T(-3, -4, 2.2 + 0.5 * i) @ RZ(a) @ SC(25 - 1.6 * i, 20, 14)], "long", "Linen", (1.1, 1.3), thin=1)
    p.k.ball(5, tuple(d @ V3((16, -15, 3))), 12 if p.hi else 6, 9 if p.hi else 4, mat="Amber", sh=0.95)


def Sign_Wickblade(p):
    """A flame between two crossed knives."""
    d = sign_post(p)
    for s in (-1, 1):
        m = d @ T(0, -4, 2.4 + s * 0.9) @ RZ(90 + 42 * s)
        p.k.plate([(-6, -2.6), (18, -2.2), (27, 0.4), (17, 2.6), (-6, 2.6)], 1.7, M=m, c=0.7, mat="Steel", sh=1.25)
        p.k.box((3, 11, 3.4), M=m @ T(-7, 0, 0), c=0.8, mat="Brass")
        p.k.lathe([(1.8, 0), (2.3, 5), (1.8, 11), (2.8, 13), (0, 14.6)], 14 if p.hi else 6, M=m @ T(-8, 0, 0) @ RY(-90), mat="Leather")
    for (dx, dy, h, w, a) in ((0, -8, 27, 7.4, 0), (-6, -9, 17, 5, 14), (6, -9, 19, 5, -12)):
        m = d @ T(dx, dy, 4.4) @ RZ(a)
        p.k.tongue([m @ V3((0, 0, 0)), m @ V3((w * 0.22, h * 0.3, 1.2)), m @ V3((-w * 0.16, h * 0.62, 1.4)), m @ V3((w * 0.12, h * 0.92, 0.6))], (w * 0.5, w * 0.86, w * 0.5, w * 0.12), 0.5, "Amber", up=tuple(d.to_3x3() @ V3((1, 0, 0))), sh=0.7)


def Sign_Clockwright(p):
    """A cog with a key in it, two small wheels."""
    d = sign_post(p)
    p.k.gear(19, 14, 4, hole=0.42, spokes=5, M=d @ T(-4, 3, 2.4), mat="Brass")
    p.k.gear(9, 10, 3, hole=0.4, spokes=4, M=d @ T(17, -14, 2.2) @ RZ(9), mat="Rust")
    p.k.gear(7, 9, 3, hole=0.4, spokes=0, M=d @ T(-20, -16, 2.0) @ RZ(4), mat="Steel")
    m = d @ T(-4, 3, 6)
    p.k.lathe([(3, -4), (3.4, 0), (2.4, 5), (0, 5.4)], 18 if p.hi else 7, M=m, mat="Steel")
    for s in (-1, 1):
        p.k.torus(5.2, 1.5, M=m @ T(s * 6.6, 0, 4) @ RX(12 * s), seg=26 if p.hi else 9, sides=8 if p.hi else 4, mat="Steel")
    p.k.ball(4.4, tuple(m @ V3((0, 0, 5.6))), 12 if p.hi else 6, 8 if p.hi else 4, mat="Amber", sh=1.0)


# ---------------------------------------------------------------- Air bell, gull roost

def AirBell(p):
    """Stands on drowned floors: a bell of brass ribs and glass on three legs. One walks in under it. The air in it glows."""
    R, zb = 128.0, 196.0
    for i in range(3):
        a = 120 * i + 60
        foot, head = V3(polar(150, a, 0)), V3(polar(R + 2, a, zb + 4))
        p.k.sweep(curve([foot + V3((0, 0, 8)), V3(polar(156, a, 70)), V3(polar(148, a, 140)), head], 22 if p.hi else 6), [9, 7.4, 6.4], 14 if p.hi else 6, mat="Brass")
        p.k.lathe([(0, 0), (24, 0), (25, 3), (20, 9), (12, 13), (9, 17), (0, 17)], 32 if p.hi else 9, tuple(foot), mat="Rust")
        for j in range(3):                                      # toes like a crab's
            b = a + (j - 1) * 48
            q = foot + V3(polar(18, b, 7))
            p.k.sweep(curve([q, q + V3(polar(12, b, 3)), q + V3(polar(22, b, -7))], 8 if p.hi else 4), [6, 4.4, 1.6], 10 if p.hi else 5, mat="Rust")
        p.k.lathe([(8, -4), (11, -4), (11, 4), (8, 4)], 22 if p.hi else 8, M=aim(head - foot, V3(polar(155, a, 84))), closed=True, mat="Rust")
        p.block((40, 40, 190), (foot.x, foot.y, 95))
        pts = [V3(polar(152 - 7, a + 5, 40)), V3(polar(146, a + 9, 110)), V3(polar(R + 6, a + 10, zb + 8))]
        p.k.sweep(curve(pts, 16 if p.hi else 5), 2.6, 9 if p.hi else 4, mat="Leather")
    p.k.lathe([(R - 6, zb - 8), (R + 7, zb - 8), (R + 9, zb), (R + 6, zb + 9), (R - 4, zb + 9)], 84 if p.hi else 26, closed=True, mat="Brass")
    p.k.lathe([(R + 8, zb - 3), (R + 11, zb - 3), (R + 11, zb + 2), (R + 8, zb + 2)], 84 if p.hi else 26, closed=True, mat="Rust")
    prof = [(R * math.cos(f) ** 0.85, zb + 6 + 104 * math.sin(f)) for f in np.linspace(0, 1.30, 12)]
    n = 12
    for i in range(n):
        a = 360 * i / n
        rib = [V3(polar(r, a, z)) for r, z in (prof if p.hi else prof[::3] + prof[-1:])]
        p.k.sweep(rib, 2.8, 8 if p.hi else 4, mat="Brass")
        if p.hi:
            for j in range(1, 11):
                w = V3(polar(1, a, 0.3 + j * 0.1)).normalized()
                p.nail(rib[j * (len(rib) - 1) // 11] + w * 2.6, w, 1.3)
    kc.Kit.lathe(p.k, prof, 48 if p.hi else n, mat="Pane", ang=80, sh=0.9, wear=0.0)
    r1, z1 = prof[-1]
    for j in (4, 8):
        p.k.torus(prof[j][0] + 0.6, 2.0, (0, 0, prof[j][1]), 72 if p.hi else 18, 7 if p.hi else 3, mat="Brass")
    p.k.lathe([(r1 + 5, z1 - 4), (r1 + 8, z1), (r1 + 4, z1 + 6), (16, z1 + 10), (13, z1 + 18), (18, z1 + 24), (15, z1 + 32), (6, z1 + 36), (0, z1 + 36)], 44 if p.hi else 12, mat="Rust")
    p.k.torus(12, 3.2, M=T(0, 0, z1 + 45) @ RX(90), seg=36 if p.hi else 10, sides=10 if p.hi else 4, mat="Brass")
    k = p.k                                                     # the pump at the top, a gauge, a lamp in the middle
    k.dial(T(30, 0, z1 + 5) @ RY(40) @ RZ(90), 10, 60)
    p.lantern((0, 0, z1 - 34), 13, 32, hang=0, light=1.6, glow=1.1)
    p.bar((0, 0, z1 - 4), (0, 0, z1 - 20), 1.4)
    rng = random.Random(2)
    for i in range(46 if p.hi else 12):                         # bubbles under the glass
        a, r = rng.uniform(0, 360), rng.uniform(20, 104)
        s = rng.uniform(3, 11)
        k.ball(s, polar(r, a, zb + 8 + rng.uniform(0, 1) * 72 * math.cos(r / 118 * 1.4)), 14 if p.hi else 6, 10 if p.hi else 4, mat="Pane", sh=1.4)
    for i in range(3):                                          # benches of coral-free stone: a ring on the floor that says where the air is
        k.lathe([(108, 0), (114, 0), (114, 2.4), (108, 2.4)], 80 if p.hi else 24, closed=True, mat="Brass") if i == 0 else None
    for i in range(24 if p.hi else 0):
        k.plate(star(4, 5, 1.6, 0), 1.2, M=RZ(15 * i) @ T(102, 0, 1.0), c=0.2, mat="Teal", sh=0.8)
    spots = [(V3(polar(150 + rng.uniform(-6, 9), 120 * j + 60 + rng.uniform(-5, 5), rng.uniform(16, 60))), V3(polar(1, 120 * j + 60 + rng.uniform(-60, 60), 0.2)), rng.uniform(2, 4)) for j in range(3) for _ in range(9)]
    if p.hi:
        p.barnacles(spots)
    for i in range(3):
        q = polar(166, 120 * i + 74)
        pl.reeds(p, (q[0], q[1], 0), 58, 6, i)
    p.socket("Air", (0, 0, 60))
    p.grow = lambda V: np.clip(0.9 * sm(90, 10, V[:, 2]) + 0.5 * sm(0.1, 0.5, pn(V, 40, 3)) * sm(260, 180, V[:, 2]), 0, 1)


def GullRoost(p):
    """A crooked post with three perches, a cask on its side as a nest box, and a cartwheel on top with the great nest."""
    p.pole((0, 0, -10), (6, -4, 262), 9, bend=6, cover=0.2)
    for i in range(3):
        a = 120 * i + 25
        q = polar(34, a)
        p.timber((q[0], q[1], 4), (0, 0, 52), 9, 8)
        p.timber((0, 0, 5), (q[0] * 1.2, q[1] * 1.2, 5), 11, 9)
    p.block((60, 60, 160), (0, 0, 80))
    perches = ((232, 20, 66), (168, 150, 58), (112, 40, 50))
    for i, (z, a, l) in enumerate(perches):
        w = V3(polar(l, a))
        c = V3((5 * z / 262, -4 * z / 262, z))
        p.pole(c - w * 0.8, c + w, 3.2)
        p.lash(T(c.x, c.y, z), 8.6, 3, 1.8)
        p.socket(f"Gull_{i + 1}", tuple(c + w * 0.8 + V3((0, 0, 4))), a + 90)
        p.socket(f"Gull_{i + 4}", tuple(c - w * 0.62 + V3((0, 0, 4))), a - 90)
    for z, a, r, L in ((150, 318, 21, 46),):                   # a cask on its side with one end out: the nest box
        m = T(5 * z / 262, -4 * z / 262, z) @ RZ(a) @ T(9, 0, 0) @ RY(83)
        swell = lambda f: 0.82 + 0.18 * math.sin(math.pi * f) ** 0.8
        prof = [(0, 0), (r * 0.82, 0)] + [(r * swell(f / 8), L * f / 8) for f in range(1, 9)] + [(r * 0.72, L), (r * 0.76, L * 0.5), (r * 0.72, 5), (0, 5)]
        p.k.lathe(prof, 48 if p.hi else 12, M=m, mat="Wood", sh=0.95, ang=40, lobe=(lambda a_, t: 1 - 0.035 * (abs(math.sin(8 * a_)) < 0.16)) if p.hi else None)
        for f in (0.10, 0.34, 0.68, 0.93):
            p.k.torus(r * swell(f) + 0.3, 1.5, M=m @ T(0, 0, L * f), seg=44 if p.hi else 12, sides=8 if p.hi else 3, mat="Rust")
        w = T(5 * z / 262, -4 * z / 262, z - r - 3) @ RZ(a)
        p.timber(w @ V3((-12, 0, 0)), w @ V3((56, 0, 0)), 13, 5, res=0.8)          # the bracket under it, a landing board in front
        p.pole(w @ V3((4, 0, -34)), w @ V3((40, 0, -4)), 3.0)
        q = w @ V3((38, 0, 7))
        p.straw(q.x, q.y, q.z, 13, 13, 70, seed=int(z), long_=(10, 22), lift=6)
        p.shade[-1][:] *= 2.1
        for y in (-5, 4):
            p.k.ball((7, 7, 9), tuple(w @ V3((44, y, 13))), 14 if p.hi else 6, 10 if p.hi else 4, mat="Shell", sh=1.2)
    c = V3((6, -4, 262))                                       # a wheel on top with the great nest
    p.k.lathe([(31, -2.4), (36, -2.2), (36.4, 2.2), (31, 2.6)], 60 if p.hi else 16, tuple(c), closed=True, mat="Wood", ang=40)
    p.k.lathe([(36.2, -1.6), (37.6, -1.4), (37.6, 1.4), (36.2, 1.6)], 60 if p.hi else 16, tuple(c), closed=True, mat="Rust", ang=40)
    for i in range(6):
        p.timber(c, c + V3(polar(33, 60 * i + 10)), 5.4, 3.6, res=0.7)
    p.k.torus(18, 9, tuple(c + V3((0, 0, 7))), 44 if p.hi else 12, 14 if p.hi else 5, mat="Linen", sh=1.5)
    p.k.lathe([(17, 5), (0, 3)], 24 if p.hi else 10, tuple(c), mat="Linen", sh=1.1)
    for r, n, lift in ((27, 100, 4), (20, 80, 12)):
        p.straw(c.x, c.y, c.z + 1, r, r, n, seed=r, long_=(16, 34), lift=lift, height=lambda x, y, r=r: c.z + 7 + math.sqrt(max(0, 81 - (math.hypot(x - c.x, y - c.y) - 18) ** 2)) + 0.4)
        p.shade[-1][:] *= 2.1
    for i in range(3):
        q = c + V3(polar(6, 120 * i, 11))
        p.k.ball((9.5, 9.5, 12.5), tuple(q), 16 if p.hi else 7, 12 if p.hi else 5, mat="Shell", sh=1.25)
    p.rope([(10, -8, 118), (30, -14, 104), (32, -15, 66)], 1.1)          # one float on a string
    p.k.ball(19, (32, -15, 58), 26 if p.hi else 9, 18 if p.hi else 6, mat="Glass")
    p.coil(27, -20, 0, 13, 2.0, 3)
    p.grow = lambda V: np.clip(0.8 * sm(50, 0, V[:, 2]) + 0.3 * sm(0.1, 0.6, pn(V, 46, 5)), 0, 1)


# ---------------------------------------------------------------- Pots and plants

def Pot_Round(p):
    pl.pot(p, 0, 0, 34, 56, "Shell", 0)
    p.socket("Soil", (0, 0, 50))
    p.block((60, 60, 70), (0, 0, 35))


def Pot_Tall(p):
    pl.pot(p, 0, 0, 27, 84, "Slate", 2)
    for s in (-1, 1):
        p.k.sweep(curve([(0, s * 22, 70), (0, s * 34, 66), (0, s * 36, 50), (0, s * 27, 42)], 14), [3.6, 3.0, 3.6], 10 if p.hi else 5, mat="Slate")
    p.socket("Soil", (0, 0, 75))
    p.block((52, 52, 90), (0, 0, 45))


def Pot_Trough(p):
    """A trough cut from a ship's timber, with iron bands."""
    for s in (-1, 1):
        p.timber((s * 17, -58, 20), (s * 17, 58, 20), 30, 6, up=(1, 0, 0.12 * s))
        p.timber((-20, s * 56, 20), (20, s * 56, 20), 30, 6, up=(0, 1, 0))
        p.timber((-20, s * 38, 3), (20, s * 38, 3), 12, 6)
        for sx in (-1, 1):
            p.k.box((1.8, 6, 30), (sx * 21, s * 38, 20), c=0.4, mat="Rust")
            p.nail((sx * 22, s * 38, 28), (sx, 0, 0), 1.6)
            p.nail((sx * 22, s * 38, 12), (sx, 0, 0), 1.6)
    p.k.box((30, 108, 4), (0, 0, 8), c=0, mat="Wood", sh=0.5)
    for y in (-28, 0, 28):
        p.mound(0, y, 27, 15.6, 28, 4, "Silt", 0.8, 0.9, y)
    p.socket("Soil", (0, 0, 31))
    p.block((46, 120, 50), (0, 0, 25))


def Pot_Hanging(p):
    """Hangs: the pivot is the hook at the top."""
    p.urn([(0, -78), (9, -77), (17, -70), (20, -58), (19, -52), (21, -51), (20.6, -49), (17, -49), (16, -55), (0, -55)], I4, "Shell", 60, lambda a, z: 0.9 * np.abs(np.sin(a * 6)) * sm(-76, -70, z) * sm(-54, -58, z), low=10)
    for i in range(3):
        q = polar(19.4, 120 * i)
        p.rope([(q[0], q[1], -50), (q[0] * 0.5, q[1] * 0.5, -25), (0, 0, -4)], 0.9)
    p.k.torus(3.4, 0.9, M=T(0, 0, -2) @ RX(90), seg=16 if p.hi else 7, sides=6 if p.hi else 3, mat="Rust")
    p.mound(0, 0, -56, 16, 16, 4, "Silt", 0.8, 0.6, 1)
    p.rosette((0, 0, -53), 18, 30, "long", "Moss", (-20, 70), thin=2)
    p.rosette((0, 0, -53), 9, 20, "oval", "Kelp", (0, 60), thin=2)
    for i in range(4):
        q = V3(polar(17, 90 * i + 40))
        pl.vine(p, [q + V3((0, 0, -50)), q * 1.4 + V3((0, 0, -62)), q * 1.45 + V3((0, 0, -96 - 9 * i))], 9, 7, 0.7, i, 0.25, tuple(q.normalized()))


def Plant_Fern(p):
    pl.fern(p, (0, 0, 0), 74, 21)
    pl.fern(p, (6, 4, 0), 44, 11, "Moss")


def Plant_Lampbloom(p):
    pl.lampbloom(p, (0, 0, 0), 88, 7)
    p.lights.append(((0.0, 0.0, 86.0), 0.4))


def Plant_Reed(p):
    pl.reeds(p, (0, 0, 0), 128, 21)


def Plant_Tideleaf(p):
    pl.tideleaf(p, (0, 0, 0), 76)


def Plant_Cushion(p):
    """Low cushions of moss with pale flowers: for edges and gaps."""
    for x, y, r, h in ((0, 0, 34, 17), (27, 17, 21, 12), (-22, 23, 19, 11), (9, -28, 18, 10)):
        p.mound(x, y, -1, r, r * 0.92, h, "Moss", 1.0, 1.5, x + 3, seg=54, rows=16)
    rng = random.Random(4)
    for i in range(15):
        a, q = rng.uniform(0, 360), rng.uniform(4, 34)
        c = polar(q, a, max(3.0, 15.5 - 0.30 * q))
        p.stalk([c, (c[0], c[1], c[2] + 5), (c[0] + 1, c[1], c[2] + 9)], 0.5)
        p.bloom((c[0] + 1, c[1], c[2] + 9), (rng.uniform(-0.3, 0.3), rng.uniform(-0.3, 0.3), 1), 6.4, 5, "Linen", "Amber", 1, 0.9, 0.8)
    p.leaves([T(*polar(rng.uniform(5, 36), rng.uniform(0, 360), 7)) @ RZ(rng.uniform(0, 360)) @ RY(-40) @ SC(rng.uniform(7, 12)) for _ in range(60)], "round", "Kelp", thin=3)


# ---------------------------------------------------------------- Small life

def feathers(p, spots, mat="Linen", thin=2):
    """spots: (point, outward, backward, size)."""
    fr = []
    for at, out, back, s in spots:
        m = frame(at, V3(at) + V3(back) + V3(out) * 0.10, out)
        m.translation = V3(at) + V3(out) * 0.3
        fr.append(m @ SC(s, s * 0.95, s * 0.6))
    p.leaves(fr, "oval", mat, (0.86, 1.18), thin=thin)


def Life_Gull(p):
    """A harbour gull, sitting tall on one leg's rest. 34 high, looks along +X."""
    body = lambda u: curve([(-15, 0, 15), (-8, 0, 17), (0, 0, 18), (7, 0, 20), (10, 0, 25), (10.6, 0, 30)], 41)[int(u * 40)]
    rad = lambda u: kc.table([2.2, 6.0, 7.6, 7.0, 4.6, 3.9], u)
    p.k.sweep(curve([body(i / 20) for i in range(21)], 30 if p.hi else 8), lambda u: rad(u), 22 if p.hi else 8, mat="Linen", sh=1.15, ang=80)
    p.k.ball((10.4, 8.6, 8.8), (12, 0, 31.6), 24 if p.hi else 9, 16 if p.hi else 6, mat="Linen", sh=1.25)
    p.k.sweep(curve([(16, 0, 31.4), (20, 0, 31.2), (23.2, 0, 30.2), (24, 0, 28.6)], 10 if p.hi else 4), [1.9, 1.5, 0.5], 12 if p.hi else 5, flat=0.75, mat="Amber", sh=0.6)
    for s in (-1, 1):
        p.k.ball(1.5, (14.6, s * 3.05, 32.9), 12 if p.hi else 5, 8 if p.hi else 3, mat="Ink")
        p.k.torus(0.85, 0.2, M=T(14.7, s * 3.45, 32.9) @ RX(90) @ RY(14), seg=16 if p.hi else 6, sides=5 if p.hi else 3, mat="Leather")

        def wing(u, v, s=s, out=0.8):
            """Lies on the body: u from the back down the flank, v from the shoulder to the tip."""
            x = lerp(6.5, -23.5, v)
            r_ = max(2.4, float(np.interp(x, (-15, -8, 0, 7), (2.4, 6.0, 7.6, 7.0)))) + out
            cz = float(np.interp(x, (-23.5, -15, -8, 0, 7), (17.2, 16.2, 17, 18, 19.6)))
            wide = math.sin(math.pi * min(1.0, 0.16 + 0.80 * v)) ** 0.6
            a = math.radians(lerp(34 + 34 * wide, 34 - 62 * wide, u))
            return (x, s * r_ * math.cos(a), cz + r_ * math.sin(a))
        p.k.sheet(wing, 10 if p.hi else 3, 22 if p.hi else 6, t=0.8, mat="Slate", sh=2.4)
        p.k.sheet(lambda u, v, s=s: V3(wing(0.2 + u * 0.6, 0.74 + 0.30 * v, s, 1.5)), 6 if p.hi else 1, 8 if p.hi else 2, t=0.6, mat="Slate", sh=0.5)
        rows = []
        for j in range(5):
            for i in range(9):
                f = 0.06 + 0.17 * j, 0.08 + 0.075 * i + 0.035 * (j % 2)
                q, in_ = V3(wing(*f, s, 1.1)), V3(wing(*f, s, 0.0))
                rows.append((q, (q - in_).normalized(), (-1, 0, -0.06), 5.6))
        feathers(p, rows, "Shell", 3)
        for x, up in ((-1.5, 1), (2, 0)) if s > 0 else ((1.0, 0),):
            if up:
                continue
            p.k.sweep([(x, s * 2.6, 12), (x + 0.6, s * 2.8, 6), (x + 0.4, s * 2.8, 0.6)], [1.1, 0.7, 0.8], 9 if p.hi else 4, mat="Amber", sh=0.55)
            for a in (-32, 0, 32):
                t = V3((x + 0.4, s * 2.8, 0.7))
                p.k.sweep([t, t + V3(polar(5.4, a, -0.2))], [0.8, 0.45], 7 if p.hi else 3, mat="Amber", sh=0.55)
            p.k.plate([(0, 0), polar(5.2, -32), polar(4.4, -16), polar(5.4, 0), polar(4.4, 16), polar(5.2, 32)], 0.3, M=T(x + 0.4, s * 2.8, 0.5), mat="Amber", sh=0.45)
    for i in range(5):
        p.leaves([T(-14, 0, 16) @ RZ(180 + 9 * (i - 2)) @ RY(6) @ SC(13, 11, 6)], "oval", "Linen", (1.0, 1.2), thin=1)


def animal(p, make_parts, voxel, mat, rough=0.25, shade=1.0, lo=None):
    """A body grown together from balls and tubes. make_parts(add_ball, add_limb)."""
    if p.hi:
        def make(inner):
            make_parts(lambda size, at, M=None: inner.k.ball(size, at, 22, 16, M=M), lambda pts, rad: inner.k.sweep(curve(pts, 14), rad, 14))
        p.fused(make, voxel, mat, 5, shade, 0.0, 0.3, rough, 1.6, wear=0.2)
    else:
        make_parts(lambda size, at, M=None: p.k.ball(size, at, 9, 6, M=M, mat=mat, sh=shade if not callable(shade) else 1.0), lambda pts, rad: p.k.sweep(curve(pts, 4), rad, 5, mat=mat, sh=shade if not callable(shade) else 1.0))


def kitten(p, m, s, mat, awake, seed):
    """Lying curled; awake ones look up."""
    up = 1 if awake else 0
    head = V3((7.4, 3.6, 7.0 + 4.6 * up))

    def parts(ball, limb):
        g = lambda q: m @ (V3(q) * s)
        limb([g((-7, -3, 4)), g((-3, -6, 5.4)), g((3, -5, 5.6)), g((7, 0, 5.4))], [4.6 * s, 5.6 * s, 5.2 * s, 4.0 * s])
        ball(8.8 * s, tuple(g((-6, -1, 4.8))))
        limb([g((6, 0, 6)), g(head * 0.96)], [3.4 * s, 3.4 * s])
        ball(8.4 * s, tuple(g(head)))
        ball(4.2 * s, tuple(g(head + V3((2.9, 1.2, -1.2)))))
        for q in ((2.0, -0.6), (-0.4, 3.2)):                    # ears
            b = head + V3((q[0] * 0.2, q[1] * 0.9 - 0.4 + (1.6 if q[1] > 0 else -2.4), 2.8))
            limb([g(b), g(b + V3((-0.4, 0.5 if q[1] > 0 else -0.5, 3.6)))], [1.9 * s, 0.4 * s])
        limb([g((4, 1, 2.0)), g((8, 5, 1.6)), g((11, 5.4, 1.5))], [2.0 * s, 1.6 * s, 1.7 * s])
        limb([g((-9, -1, 3)), g((-10.4, 5, 2.2)), g((-5, 9, 2)), g((1, 9.6, 2.2))], [1.7 * s, 1.5 * s, 1.4 * s, 0.9 * s])
    animal(p, parts, 0.55 * s, mat, 0.16, 1.15)
    g = lambda q: m @ (V3(q) * s)
    for y in (-1.0, 2.6):
        e = head + V3((3.1, y, 0.9))
        if awake:
            p.k.ball(1.5 * s, tuple(g(e)), 10 if p.hi else 5, 7 if p.hi else 3, mat="Amber", sh=0.8)
            p.k.ball((0.8 * s, 0.6 * s, 1.2 * s), tuple(g(e + V3((0.5, 0, 0)))), 8 if p.hi else 4, 6 if p.hi else 3, mat="Ink")
        elif p.hi:
            p.k.sweep([g(e + V3((0.45, -0.8, 0))), g(e + V3((0.8, 0, -0.45))), g(e + V3((0.45, 0.8, 0)))], 0.22 * s, 5, mat="Ink")
    p.k.ball(1.1 * s, tuple(g(head + V3((4.9, 1.0, -0.7)))), 8 if p.hi else 4, 6 if p.hi else 3, mat="Skin")


def Life_Kittens(p):
    """Three kittens in a coil of rope. 60 wide."""
    for i in range(4 if p.hi else 2):
        r = 23 + 1.4 * math.sin(i * 2.0)
        z = 2.6 + (3.9 if p.hi else 7) * i
        if p.hi:
            p.rope([(r * math.cos(TAU * j / 32), r * 0.94 * math.sin(TAU * j / 32), z + 0.4 * math.sin(j * 0.6 + i)) for j in range(33)], 2.7)
        else:
            p.k.torus(r, 4.4, (0, 0, z + 2), 14, 5, mat="Linen")
    p.rope([(23, 0, 3), (31, 8, 3), (34, 20, 2.8), (26, 28, 2.8)], 2.7)
    p.mound(0, 0, 1, 21, 20, 5, "Cloth", 1.3, 1.6, 3)
    kitten(p, T(-4, -7, 6) @ RZ(-20), 1.0, "Fur", False, 1)
    kitten(p, T(3, 8, 6.4) @ RZ(150), 0.95, "Shell", False, 2)
    kitten(p, T(9, -5, 8.4) @ RZ(35), 0.92, "Slate", True, 3)


def Life_Crab(p):
    """A shore crab with a bottle cap for a hat. 40 wide, looks along +X."""
    def back(u, v):
        a = u * TAU
        t = math.sin(math.pi * 0.5 * v)
        r = 1 + 0.05 * abs(math.sin(a * 6)) * (math.cos(a) > 0)
        return (8.6 * t * r * math.cos(a) + 0.6, 12.4 * t * r * math.sin(a), 9.5 + 4.4 * math.cos(math.pi * 0.5 * v) ** 0.8 + (0.5 * wob((u * 9, v * 6, 2), 1.0, 4) if v > 0.05 else 0))
    p.k.sheet(back, 48 if p.hi else 12, 16 if p.hi else 4, t=1.0, wrap=True, mat="Leather", sh=1.5)
    p.k.ball((16, 23, 8), (0.6, 0, 9), 22 if p.hi else 9, 12 if p.hi else 5, mat="Shell", sh=0.9)
    for s in (-1, 1):
        for i in range(4):
            a = s * (52 + 30 * i)
            h, kn, ft = V3(polar(9, a, 8.4)), V3(polar(16.5, a, 13)), V3(polar(22, a + s * 6, 0.4))
            p.k.sweep(curve([h, kn, kn.lerp(ft, 0.5) + V3((0, 0, 1)), ft], 12 if p.hi else 4), [1.7, 1.6, 1.1, 0.25], 9 if p.hi else 4, mat="Leather", sh=1.4)
        el = V3((12, s * 13, 9))
        p.k.sweep(curve([(6, s * 9, 9), el, (17, s * 10, 9)], 9 if p.hi else 4), [2.0, 2.6, 2.2], 11 if p.hi else 5, mat="Leather", sh=1.45)
        big = 1.25 if s > 0 else 0.9
        p.k.ball((9 * big, 6.4 * big, 6 * big), (20, s * 8.6, 9.4), 16 if p.hi else 7, 11 if p.hi else 5, mat="Leather", sh=1.55)
        for q in (-1, 1):
            p.k.sweep(curve([(22, s * 8.6 + q * 1.6 * big, 9.6), (26 * 1.0, s * 8.6 + q * 3.0 * big, 10), (29.6, s * 8.6 + q * 0.7 * big, 10)], 9 if p.hi else 4), [2.0 * big, 1.5 * big, 0.3], 9 if p.hi else 4, mat="Shell", sh=1.1)
        p.k.sweep([(7.6, s * 3, 11), (9.4, s * 3.4, 15)], [0.7, 0.6], 7 if p.hi else 3, mat="Leather")
        p.k.ball(2.2, (9.5, s * 3.4, 15.8), 10 if p.hi else 5, 8 if p.hi else 4, mat="Ink")
    p.k.lathe([(5.4, 0), (5.6, 2.6), (4.8, 3.6), (0, 3.8)], 28 if p.hi else 10, M=T(-0.6, 1, 13.4) @ RX(-9), mat="Brass", lobe=(lambda a, t: 1 + 0.06 * math.cos(14 * a) * (t < 0.5)) if p.hi else None)


def Life_Snail(p):
    """A lamp snail: its house lets a little light through. 30 long."""
    def parts(ball, limb):
        limb([(-13, 0, 1.2), (-6, 0, 2.2), (4, 0, 2.6), (10, 0, 4.6), (12.6, 0, 8.4)], [0.8, 3.4, 3.8, 3.2, 2.6])
        ball((6.4, 5.4, 5.4), (13.2, 0, 9))
    animal(p, parts, 0.5, "Skin", 0.10, 0.85)
    n = 260 if p.hi else 48
    pts, rad = [], []
    lean = T(-3.2, 0, 10.6) @ RX(-34) @ RY(-14)                  # the house leans over, so that its coil shows from above
    for i in range(n + 1):
        t = i / n * 3.0
        g = math.exp(0.60 * (t - 3.0))
        w = t * 21 % 1                                         # growth steps: slow swell, sharp rim
        pts.append(lean @ V3((9.4 * g * math.cos(TAU * t + 0.35), -2.6 * (1 - g), 9.4 * g * math.sin(TAU * t + 0.35))))
        rad.append((4.35 * g + 0.25) * (1 + (0.11 * w ** 3 if p.hi else 0)))
    kc.Kit.sweep(p.k, pts, rad, 22 if p.hi else 9, mat="Shell", sh=1.2, ang=80)
    p.k.ball(3.0, tuple(lean @ V3((0, -2.3, 0))), 16 if p.hi else 6, 12 if p.hi else 4, mat="Shell", sh=1.3)      # the first room, in the middle
    p.k.torus(rad[-1] * 0.98, 0.9, M=aim(pts[-1] - pts[-2], pts[-1]), seg=30 if p.hi else 8, sides=8 if p.hi else 3, mat="Shell", sh=1.5)
    side = lean.to_3x3() @ V3((0, -1, 0))
    k0 = int(n * 0.34)                                         # a dark thread in the seam between the coils
    seam = [pts[i] + (pts[i] - lean.translation).normalized() * rad[i] * -0.98 + side * rad[i] * 0.30 for i in range(k0, n + 1, 3 if p.hi else 2)]
    p.k.sweep(seam, [0.35, 0.55, 0.75], 7 if p.hi else 3, mat="Ink", sh=0.9)
    for i in range(13 if p.hi else 6):                         # small lit panes along the open side
        j = int(n * (0.56 + 0.40 * i / (12 if p.hi else 5)))
        out = (pts[j] - lean.translation).normalized()
        q = pts[j] + (side * 0.80 + out * 0.45).normalized() * rad[j] * 0.80
        p.k.ball(rad[j] * 0.62, tuple(q), 12 if p.hi else 5, 8 if p.hi else 3, mat="Amber", sh=1.0)
    for s in (-1, 1):
        p.k.sweep(curve([(14, s * 1.5, 11), (16, s * 2.8, 14.6), (17.4, s * 3.4, 17.4)], 8 if p.hi else 3), [0.7, 0.45], 7 if p.hi else 3, mat="Skin")
        p.k.ball(1.6, (17.5, s * 3.5, 17.9), 9 if p.hi else 4, 7 if p.hi else 3, mat="Ink")
    p.lights.append(((-3.0, -3.0, 12.0), 0.08))


def Life_Bucket(p):
    """A bucket with a small octopus that has decided to live there. 44 wide."""
    k = p.k
    n = 14
    for i in range(n):
        a = 360 * i / n
        p.timber(polar(14.6, a, 0), polar(18.6, a, 32), TAU * 17 / n, 2.2, up=polar(1, a), res=0.6, rough=0.25, split=0.4)
    for z, r in ((6, 16.6), (24, 18.9)):
        k.lathe([(r, -1.8), (r + 0.9, -1.8), (r + 0.9, 1.8), (r, 1.8)], 40 if p.hi else 14, (0, 0, z), closed=True, mat="Rust")
    k.lathe([(16.6, 27), (0, 27)], 26 if p.hi else 10, mat="Water")
    k.lathe([(14, 2), (0, 2)], 14 if p.hi else 8, mat="Wood", sh=0.4)
    k.sweep(curve([(0, -19, 30), (-10, -17, 38), (-24, 0, 40), (-10, 17, 38), (0, 19, 30)], 24 if p.hi else 7), 1.0, 7 if p.hi else 3, mat="Rust")

    def parts(ball, limb):
        ball((15, 14, 17), (-1, 0, 38))
        ball((13, 12, 9), (2.4, 0, 31))
        for i in range(6):
            a = -100 + 40 * i
            c = lambda r, da, z: tuple(polar(r, a + da, z))
            if i in (1, 3, 4):
                limb([c(4, 0, 30), c(13, 4, 31), c(20.4, 10, 33.6), c(23.4, 16, 28), c(22.4, 30 + 4 * i, 18), c(25, 40 + 5 * i, 14)], [2.8, 2.4, 2.0, 1.7, 1.2, 0.4])
            else:
                limb([c(4, 0, 30), c(10, 14, 30), c(14, 34, 28.6), c(15, 52, 28)], [2.8, 2.2, 1.6, 0.8])
    animal(p, parts, 0.6, "Skin", 0.22, lambda V: 0.75 + 0.35 * sm(-0.2, 0.3, pn(V, 4, 2)))
    for s in (-1, 1):
        k.ball((3.6, 3.6, 3.0), (6.4, s * 4.4, 35), 14 if p.hi else 6, 10 if p.hi else 4, mat="Shell", sh=1.2)
        k.box((0.8, 2.6, 0.9), (8.2, s * 4.6, 35), c=0.2, mat="Ink")
    k.sweep([(-7, 5, 30), (-15, 11, 37), (-18, 14, 44)], [2.2, 3.0, 0.8], 10 if p.hi else 5, flat=0.5, mat="Steel")
    k.plate([(0, -0.8), (6, -5), (4.6, 0), (6, 5), (0, 0.8)], 0.7, M=frame((-18, 14, 43.6), (-18.3, 14.3, 44.6), (1, 1, 0)), mat="Steel")
    p.block((44, 44, 40), (0, 0, 20))


def Life_Moth(p):
    """A lamp moth at rest on level ground, wings spread. 34 wide, looks along +X. Can also hang on a wall."""
    k = p.k
    k.sweep(curve([(-10, 0, 2), (-4, 0, 2.8), (2, 0, 3.4), (6.6, 0, 3.4)], 16 if p.hi else 5), [0.9, 2.4, 2.7, 1.9], 16 if p.hi else 6, mat="Fur", sh=1.4, ang=80)
    k.ball(4.0, (8.4, 0, 3.6), 14 if p.hi else 6, 10 if p.hi else 4, mat="Fur", sh=1.5)
    for s in (-1, 1):
        k.ball(1.5, (9.6, s * 1.4, 4), 9 if p.hi else 4, 7 if p.hi else 3, mat="Ink")
        k.sweep(curve([(9.6, s * 0.8, 5), (13, s * 3, 6.4), (15, s * 6.4, 6)], 14 if p.hi else 4), [0.35, 0.2], 5 if p.hi else 3, mat="Bone")
        if p.hi:
            for i in range(9):
                q = V3((10.4 + 0.52 * i, s * (1.3 + 0.55 * i), 5.4 + 0.1 * i))
                for t in (-1, 1):
                    k.sweep([q, q + V3((0.9 * t + 0.3, s * (0.9 - 0.7 * t) * 0.8, 0))], [0.18, 0.08], 4, mat="Bone")

        def upper(u, v, s=s):
            x = lerp(5.6, -3.6, u) + v * (6.6 - 9 * v * u) - 1.2 * math.sin(u * math.pi) * v
            c = 1.0 + 5.4 * v
            x = c + (x - c) * (1 - 0.72 * v ** 5) - 1.4 * v ** 4
            return (x, s * (1.6 + 15.6 * v * (1 - 0.10 * u)), 3.2 + 2.2 * math.sin(v * 2.2) + 0.25 * math.sin(v * 22) * (u > 0.8))

        def lower(u, v, s=s):
            c, x = -4.2 - 3.0 * v, lerp(0, -8.5, u) - 5.4 * v * u
            return (c + (x - c) * (1 - 0.6 * v ** 5), s * (1.4 + 11 * v * (1 - 0.25 * u * u)), 2.4 + 1.2 * math.sin(v * 2.0) + 0.3 * math.sin(v * 17 + 1) * (u > 0.8))
        k.sheet(upper, 20 if p.hi else 4, 26 if p.hi else 5, t=0.35, mat="Linen", sh=lambda q: 1.15 if int(abs(q.y) / 2.7) % 2 else 0.72)
        k.sheet(lower, 16 if p.hi else 3, 20 if p.hi else 4, t=0.35, mat="Leather", sh=lambda q: 1.7 if int(abs(q.y) / 2.4) % 2 else 1.1)
        c = V3(upper(0.5, 0.62))
        k.lathe([(2.7, 0), (2.7, 0.35), (0, 0.45)], 22 if p.hi else 7, tuple(c + V3((0, 0, 0.2))), mat="Ink")
        k.lathe([(1.5, 0.2), (1.4, 0.6), (0, 0.8)], 18 if p.hi else 6, tuple(c + V3((0, 0, 0.2))), mat="Amber", sh=0.6)
        for i in range(3):
            k.sweep(curve([(5 - 3 * i, s * 1.8, 2.6), (6.4 - 4 * i, s * 5, 3.0), (7 - 5 * i, s * 7, 0.2)], 7 if p.hi else 3), 0.3, 5 if p.hi else 3, mat="Fur")
    if p.hi:                                                    # a ruff
        fr = [T(5.6, 0, 3.4) @ RX(137.5 * i) @ T(0, 0, 1.7) @ RZ(180 + 20 * math.sin(i)) @ RY(-24) @ SC(3.6, 2.6, 2) for i in range(46)]
        p.leaves(fr, "oval", "Fur", (1.2, 1.8))


D = dict
PIECES = {
    "Case_MeridianEye": (Case_MeridianEye, "Wood", "Base", "museum case, round, tall glass bell", D(yaw=(30,), bake=1024)),
    "Case_BloomHeart": (Case_BloomHeart, "Wood", "Base", "museum case like a small glasshouse, with moss and ferns", D(yaw=(30,), bake=1024)),
    "Case_LampwrightsKey": (Case_LampwrightsKey, "Wood", "Base", "museum case like a tall lantern", D(yaw=(30,), bake=1024)),
    "Case_NacrePearl": (Case_NacrePearl, "Shell", "Base", "museum case on a great shell, low glass dome", D(yaw=(30,), bake=1024)),
    "Case_EbbsBaton": (Case_EbbsBaton, "Wood", "Base", "long low museum case like a music stand", D(yaw=(30,), bake=1024)),
    "Case_OrphanValve": (Case_OrphanValve, "Rust", "Base", "bolted iron museum case with a pipe that goes nowhere", D(yaw=(30,), bake=1024)),
    "Token_MeridianEye": (Token_MeridianEye, "Shell", "Centre", "an eye with a dial for an iris, in meridian rings", D(yaw=(30,), bake=0)),
    "Token_BloomHeart": (Token_BloomHeart, "Leather", "Centre", "a lit bulb held by petals", D(yaw=(30,), bake=0)),
    "Token_LampwrightsKey": (Token_LampwrightsKey, "Brass", "Centre", "a key whose bow is a burning lamp", D(yaw=(30,), bake=0)),
    "Token_NacrePearl": (Token_NacrePearl, "Shell", "Centre", "a pearl in its open shell", D(yaw=(30,), bake=0)),
    "Token_EbbsBaton": (Token_EbbsBaton, "Bone", "Centre", "a conductor's baton with a breaking wave at the grip", D(yaw=(30,), bake=0)),
    "Token_OrphanValve": (Token_OrphanValve, "Rust", "Centre", "a valve that belongs to nothing, with a lit sight glass", D(yaw=(30,), bake=0)),
    "ChartTable": (ChartTable, "Wood", "Base", "Orla's great table, 196 x 300, 90 high: trestles, rack of rolls, two lamps, armillary. The reader stands at +X", D(yaw=(35, -45), bake=2048)),
    "ChartSheet": (ChartSheet, "Paper", "Centre", "the big sheet (136 x 230) with four roads; same transform as the table. `Road_1` to `Road_4` are the ends of the roads", D(yaw=(20, -45), bake=1024)),
    "Noticeboard": (Noticeboard, "Wood", "Base", "board under half a dinghy: four pictures of the places in a row at 112 high (sockets `Garden`, `Kennel`, `Dock`, `Museum`), slips above, lamp, bell, bench. Front +X", D(yaw=(35, -45), bake=2048)),
    "CallingRing": (CallingRing, "Slate", "Base", "lies flat round `SM_Moor_FirePit` (free middle 200): slates, live coals, brass stars, four feet for signs between the seats", D(yaw=(45,), bake=1024)),
    "Sign_Wizard": (Sign_Wizard, "Wood", "Base", "sign of the Wizard: lens and orbits. Stands on a foot of the ring, front +X", D(yaw=(25,), pitch=30, bake=0)),
    "Sign_Bellwarden": (Sign_Bellwarden, "Wood", "Base", "sign of the Bellwarden: bell over waves", D(yaw=(25,), pitch=30, bake=0)),
    "Sign_Harrier": (Sign_Harrier, "Wood", "Base", "sign of the Harrier: barbed bolt, line and wing", D(yaw=(25,), pitch=30, bake=0)),
    "Sign_Wickblade": (Sign_Wickblade, "Wood", "Base", "sign of the Wickblade: flame between two knives", D(yaw=(25,), pitch=30, bake=0)),
    "Sign_Clockwright": (Sign_Clockwright, "Wood", "Base", "sign of the Clockwright: cog and key", D(yaw=(25,), pitch=30, bake=0)),
    "AirBell": (AirBell, "Brass", "Base", "air bell for drowned floors: glass dome on three legs, 196 clear under the rim, one walks in; ring on the floor shows where the air is (radius 114)", D(yaw=(45, 0), bake=2048)),
    "GullRoost": (GullRoost, "Wood", "Base", "crooked post with three perches, a cask on its side as a nest box, a cartwheel on top with the great nest; six places for gulls", D(yaw=(35, -45), bake=1024)),
    "Pot_Round": (Pot_Round, "Shell", "Base", "big round pot with waves; plants go to socket `Soil`", D(yaw=(35,), bake=1024)),
    "Pot_Tall": (Pot_Tall, "Slate", "Base", "tall jar with shells and two ears", D(yaw=(35,), bake=1024)),
    "Pot_Trough": (Pot_Trough, "Wood", "Base", "trough from ship's timber", D(yaw=(35,), bake=1024)),
    "Pot_Hanging": (Pot_Hanging, "Shell", "Top", "hanging pot with its plants; pivot is the hook", D(yaw=(35,), pitch=30, bake=0)),
    "Plant_Fern": (Plant_Fern, "Kelp", "Base", "large fern", D(yaw=(35,), bake=0)),
    "Plant_Lampbloom": (Plant_Lampbloom, "Kelp", "Base", "tall stalks with lit flowers (plant of the Red brew)", D(yaw=(35,), bake=0)),
    "Plant_Reed": (Plant_Reed, "Moss", "Base", "reeds with cat-tails", D(yaw=(35,), bake=0)),
    "Plant_Tideleaf": (Plant_Tideleaf, "Kelp", "Base", "broad leaves with beads of blue-green light (plant of the Blue brew)", D(yaw=(35,), bake=0)),
    "Plant_Cushion": (Plant_Cushion, "Moss", "Base", "low moss with pale flowers", D(yaw=(35,), bake=0)),
    "Life_Gull": (Life_Gull, "Linen", "Base", "sitting gull, 36 high. The flying one stays `SM_CritterGull`", D(yaw=(35,), pitch=30, bake=0)),
    "Life_Kittens": (Life_Kittens, "Fur", "Base", "three kittens in a coil of rope", D(yaw=(35,), bake=0)),
    "Life_Crab": (Life_Crab, "Leather", "Base", "shore crab with a bottle cap for a hat", D(yaw=(35,), pitch=40, bake=0)),
    "Life_Snail": (Life_Snail, "Skin", "Base", "snail with a house that glows a little", D(yaw=(-55,), pitch=30, bake=0)),
    "Life_Bucket": (Life_Bucket, "Wood", "Base", "bucket with a small octopus that lives there, and a fish that does not", D(yaw=(35,), pitch=40, bake=0)),
    "Life_Moth": (Life_Moth, "Fur", "Base", "resting lamp moth", D(yaw=(35,), bake=0)),
}


def assembly(place):
    """Rows to look at things beside each other."""
    if place == "cases":
        out = []
        for i, name in enumerate(LEVEL):
            m = T(0, -250 + 100 * i, 0)
            out += [("Case_" + name, m), ("Token_" + name, m)]
        return out
    if place == "calling":
        out = [("CallingRing", None)]
        for n, a in zip(("Wizard", "Bellwarden", "Harrier", "Clockwright"), SIGN_AT):
            q = polar(196, -a)
            out.append(("Sign_" + n, T(q[0], q[1], 12)))
        return out
    if place == "chart":
        return [("ChartTable", None), ("ChartSheet", None)]
    if place == "life":
        return [("Life_" + n, T(0, -125 + 50 * i, 0)) for i, n in enumerate(("Gull", "Kittens", "Crab", "Snail", "Bucket", "Moth"))]
    if place == "plants":
        names = ["Pot_Round", "Pot_Tall", "Pot_Trough", "Plant_Fern", "Plant_Lampbloom", "Plant_Reed", "Plant_Tideleaf", "Plant_Cushion"]
        return [(n, T(0 if i % 2 else -90, -420 + 120 * i, 0)) for i, n in enumerate(names)]
    return []
