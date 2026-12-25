"""Item and spell icons: small models lit the same way and rendered to 128 x 128 PNG with a clear background.

Items share the shapes the player sees in the world. The pictures added in version two are in make_icons2.py. Spells are lit emblems in the colour of their element.
"""
import math
import os

import bpy
import numpy as np
from mathutils import Matrix, Vector

import kit_common as kc
import kit_creatures as cr
import kit_fx as fx
from kit_common import RX, RY, RZ, SC, T, aim, arc_band, curve, lerp, polar, smooth01, table

# Colours that only icons use. Volt matches nothing in the world, so it cannot be mistaken for a material.
kc.MATS.update({
    "IconVolt": ((0.62, 0.42, 1.00), 0.4, 0.0, 0.9),
    "IconForce": ((0.62, 0.82, 1.00), 0.25, 0.0, 0.55),
    "IconEmber": ((1.00, 0.50, 0.14), 0.4, 0.0, 0.9),
    "IconBrine": ((0.05, 0.72, 0.66), 0.3, 0.0, 0.5),
    "IconFelt": ((0.20, 0.24, 0.17), 0.9, 0.0, 0.0),
    "IconWax": ((0.42, 0.27, 0.10), 0.35, 0.0, 0.0),
})

SIZE = 128


# ---------------------------------------------------------------- Items

def squeeze(k, start, z, factor, thick=1.0):
    """Shorten a long shaft below z so that the head fills more of the icon."""
    def fn(p):
        return (p.x * thick, p.y * thick, z + (p.z - z) * factor if p.z < z else p.z)
    k.warp(start, fn)


def Lampstaff(k):
    cr.SM_HeldLampstaff(k)
    squeeze(k, (0, 0), 38, 0.30, 1.25)


def BrassRod(k):
    cr.SM_HeldBrassRod(k)
    squeeze(k, (0, 0), 24, 0.55, 1.5)


def TuningFork(k):
    cr.SM_HeldTuningFork(k)
    squeeze(k, (0, 0), 0, 0.62, 1.3)


def HandLens(k):
    cr.SM_HeldLens(k)


def TideGlobe(k):
    cr.SM_HeldTideGlobe(k)


def Logbook(k):
    cr.SM_HeldLogbook(k)


def ReadingHood(k):
    cr.SM_WizHood(k)
    # A reading lens swings down from the brim.
    k.sweep(curve([(15, 6, 38), (20, 9, 34), (20, 9, 27)], 6), 0.8, 5, mat="Brass")
    m = T(20, 9, 20.5) @ RY(90)
    k.ring(7.4, 1.5, 2, M=m, seg=20, mat="Brass")
    k.lathe([(0, -1), (6, 0), (0, 1)], 16, M=m, mat="Glass")


def DiversCowl(k):
    k.lathe([(12, 6), (15.5, 10), (17, 18), (16, 27), (11, 34), (4, 37), (0, 37.5)], 20, mat="Brass", sh=0.95)
    k.sheet(lambda u, v: ((13 + 11 * v) * math.cos(u * math.tau), (13 + 11 * v) * math.sin(u * math.tau) * 1.1,
                          11 - 11 * v ** 1.4 + 1.2 * math.cos(u * math.tau * 7) * v), 42, 5, t=2, wrap=True, mat="Cloth")
    k.lathe([(15.6, 7), (17.6, 8), (17.6, 11.4), (15.6, 12)], 20, mat="Brass", sh=0.75)
    for a, r in ((0, 8.4), (72, 5.4), (-72, 5.4)):
        m = RZ(a) @ T(14.2, 0, 21) @ RY(86)
        k.ring(r, 2, 6, M=m, seg=18, c=0.6, mat="Brass")
        k.lathe([(r - 1.6, 0), (r * 0.5, 1.6), (0, 2)], 14, M=m, mat="Glass", sh=0.9)
        for i in range(6):
            k.rivet((m @ T(*polar(r - 1, 60 * i, 3))).translation, m.to_3x3() @ Vector((0, 0, 1)), 0.9)
    k.sweep([(16 * math.sin(a), 0, 20.5 + 17.5 * math.cos(a)) for a in [lerp(-1.4, 0.7, i / 12) for i in range(13)]], 1.7, 6, mat="Brass", sh=0.8)
    k.torus(3.4, 1.1, M=T(0, 0, 40.5) @ RX(90), seg=12, sides=5, mat="Brass")


def garment(k, sleeve):
    """Torso and skirt with both sleeves held out, as if on a stand."""
    base = k.mark()
    cr.SM_WizSkirt(k)
    k.repeat(base, [T(0, 0, 10)], keep=False)
    cr.SM_WizTorso(k)
    for s in (-1, 1):
        k.lathe([(0, 0), (6, -1), (8, -6), (7.4, -20), (8.6, -36), (10.6, -46), (8, -45), (0, -40)], 14,
                M=T(0, s * 22, 50) @ RX(s * sleeve), mat="Cloth", sh=0.9)
        k.torus(10.3, 0.9, M=T(0, s * 22, 50) @ RX(s * sleeve) @ T(0, 0, -44), seg=14, sides=4, mat="Brass")


def OilclothRobe(k):
    garment(k, 26)


def UshersCoat(k):
    k.lathe([(17, -6), (17.5, 8), (21, 26), (23, 40), (20, 50), (12, 56), (9, 58)], 22, warp=lambda p: (p.x * 0.78, p.y, p.z), mat="Cloth", sh=0.95)
    k.sheet(lambda u, v: ((17 + 9 * v) * 0.86 * math.cos(lerp(0.55, 5.73, u)), (17 + 9 * v) * math.sin(lerp(0.55, 5.73, u)), 0 - 34 * v + 3 * math.cos(u * 25) * v),
            30, 5, t=2, mat="Cloth", sh=0.82)
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: (lerp(12, 18.8, smooth01(v)) + 1.2 * u, s * (2 + 11 * u + 5 * (1 - v)), 56 - 30 * v - 5 * u), 3, 5, t=1.8, mat="Slate")
        for i in range(4):
            k.rivet((18 - 1.0 * i, s * 7.5, 24 - 8 * i), (1, 0, 0), 2.3)
        m = T(0, s * 22, 47) @ RX(s * 24)
        k.lathe([(0, 0), (7, -1), (8, -6), (7, -22), (7.6, -40), (6, -41), (0, -38)], 14, M=m, mat="Cloth", sh=0.92)
        k.lathe([(8.3, -39), (8.7, -31), (7.6, -30)], 14, M=m, mat="Slate")
        k.lathe([(12, -2), (13, 0), (9, 4), (0, 5)], 16, M=T(0, s * 23, 49) @ RX(-s * 14) @ SC(0.9, 0.8, 1), mat="Brass")
        for i in range(8):
            k.box((1.8, 1.8, 5), M=T(0, s * 23, 49) @ RX(-s * 14) @ T(*polar(9.6, 45 * i, -4)), c=0, mat="Brass", sh=0.75)
    k.lathe([(17.6, -2), (18.8, -1), (18.8, 3), (17.6, 4)], 22, warp=lambda p: (p.x * 0.80, p.y, p.z), mat="Slate", sh=0.8)
    k.box((2, 7, 6), (15.6, 0, 1), c=0.8, mat="Brass")
    k.lathe([(9, 54), (11.5, 57), (12, 62), (10, 62), (0, 56)], 16, warp=lambda p: (p.x * 0.85, p.y, p.z), mat="Slate")


def glove(k, m, mat, cuff, wire=False):
    """Open hand, fingers up, palm facing -X."""
    b = k.mark()
    k.lathe([(6.5, -14), (8.4, -13), (6.8, -4), (5.4, 0), (0, 1)], 14, mat=cuff, sh=0.95, warp=lambda p: (p.x * 0.72, p.y, p.z))
    k.ball((8, 13.4, 15), (0, 0, 7), 12, 8, mat=mat)
    if wire:
        k.ball((7.4, 12.4, 15), (0, 0, 16), 12, 8, mat=mat)
    else:
        for i in range(4):
            y, l = -4.8 + 3.2 * i, (10, 13, 13.6, 11)[i]
            k.sweep(curve([(0, y, 11), (0.6, y * 1.10, 11 + l * 0.6), (-0.4, y * 1.14, 11 + l)], 5), [2.0, 1.9, 1.5], 7, mat=mat, tip=True)
    k.sweep(curve([(0, 5, 4), (0.8, 9.4, 8.6), (0.4, 11.4, 14)], 5), [2.8, 2.3, 1.7], 7, mat=mat, tip=True)
    k.torus(7.0, 0.8, (0, 0, -4), seg=14, sides=4, mat="Brass", warp=lambda p: (p.x * 0.74, p.y, p.z))
    if wire:
        for i in range(7):                                    # drawn wire wound round the mitt
            z = 1.5 + 3 * i
            r = 6.9 * math.sqrt(max(0.1, 1 - ((z - 11) / 14.5) ** 2))
            k.torus(r, 0.42, M=T(0, 0, z) @ RX(9 if i % 2 else -9) @ SC(0.68, 1.02, 1), seg=16, sides=4, mat="Brass")
    k.repeat(b, [m], keep=False)


def WaxedGloves(k):
    glove(k, T(0, 9, 0) @ RX(-14), "IconWax", "IconWax")
    glove(k, T(-9, -8, 1) @ RX(16) @ SC(1, -1, 1), "IconWax", "IconWax")


def WireMitts(k):
    glove(k, T(0, 9, 0) @ RX(-14), "Slate", "Cloth", True)
    glove(k, T(-9, -8, 1) @ RX(16) @ SC(1, -1, 1), "Slate", "Cloth", True)


def boot(k, m, height, mat, sole):
    b = k.mark()
    shaft = [(6, 4), (6.4, 10), (6.8, height * 0.6), (8.4, height - 1), (8.8, height), (7.6, height), (6.4, height * 0.8), (0, height * 0.75)]
    k.lathe(shaft, 14, mat=mat)
    k.sweep(curve([(-4, 0, 5), (3, 0, 5.4), (10, 0, 4.2), (16, 0, 3.6)], 9), [6.2, 6.4, 5.8, 3.4], 10, mat=mat, flat=0.95,
            warp=lambda p: (p.x, p.y, max(1.2, p.z)), tip=True)
    k.plate([(-9, -4.6), (4, -5.4), (13, -5.6), (19, -3), (20.6, 0), (19, 3), (13, 5.6), (4, 5.4), (-9, 4.6), (-11, 0)], 2.6, (0, 0, 0.6), c=0.6, mat=sole)
    k.repeat(b, [m], keep=False)


def SiltWaders(k):
    for m in (T(0, 9, 0) @ RZ(8), T(-7, -9, 0) @ RZ(-10)):
        boot(k, m, 38, "Slate", "Cloth")
        for z in (14, 24):
            k.torus(7.1, 0.9, M=m @ T(0, 0, z), seg=14, sides=4, mat="Brass")
        k.box((2, 4, 4), M=m @ T(7.6, 0, 24), c=0.6, mat="Brass")
        k.lathe([(7.3, 5), (7.4, 7.5), (6.8, 9)], 12, M=m @ T(0, 0, -1), mat="Silt", sh=1.0)


def FeltSlippers(k):
    for m in (T(0, 9, 0) @ RZ(10), T(-9, -9, 0) @ RZ(-10)):
        k.sheet(lambda u, v: (table([-11, -5, 5, 14, 19], abs(u * 2 - 1) if False else (1 - abs(u * 2 - 1))) + 0.0,
                              (1 if u < 0.5 else -1) * table([0, 6, 7.2, 6.2, 0], 1 - abs(u * 2 - 1)) * (1 - 0.18 * v),
                              0.8 + v * table([12, 10, 7.5, 9, 8], 1 - abs(u * 2 - 1))), 28, 4, t=1.6, wrap=True, mat="IconFelt", M=m)
        k.ball((19, 13.4, 9), (8.6, 0, 6), 12, 8, mat="IconFelt", M=m)
        k.sweep(curve([(14, 0, 5), (20, 0, 7), (22, 0, 12), (18.6, 0, 14)], 8), [3.4, 2.4, 1.0], 7, mat="IconFelt", M=m)
        k.ball(3.4, (18.4, 0, 14.4), 7, 5, mat="Brass", M=m)
        k.plate([(-10, -4.6), (3, -6.4), (13, -5.4), (19, 0), (13, 5.4), (3, 6.4), (-10, 4.6)], 1.8, (0, 0, 0.4), mat="Cloth", M=m)
        k.torus(3.0, 0.7, M=m @ T(8, 0, 10.4) @ RY(16), seg=12, sides=4, mat="Brass")


def chain(k, half, top, drop):
    pts = curve([(0, -half * 0.35, top), (0, -half, top - drop * 0.35), (0, -half * 0.55, top - drop * 0.8), (0, 0, top - drop),
                 (0, half * 0.55, top - drop * 0.8), (0, half, top - drop * 0.35), (0, half * 0.35, top)], 29)
    for i, (a, b) in enumerate(zip(pts, pts[1:])):
        d = b - a
        k.torus(1.6, 0.5, M=aim(d, (a + b) / 2) @ RZ(90 * (i % 2)) @ RX(90) @ SC(0.8, 1.0, 1.0) @ RZ(0), seg=8, sides=4, mat="Brass", sh=0.9)


def PlumbPendant(k):
    chain(k, 13, 33, 23)
    bob = k.mark()
    k.ring(3, 1, 1.2, M=T(0, 0, 8) @ RY(90), seg=12, mat="Brass")
    k.lathe([(0, 7), (3, 6), (3.4, 4), (7, 2), (8.4, -2), (7.4, -7), (1.6, -21), (0, -23)], 16, mat="Brass")
    k.lathe([(8.3, -3.6), (8.9, -3), (8.9, -1), (8.3, -0.4)], 16, mat="Teal")
    for i in range(4):
        k.box((0.8, 1.2, 8), M=RZ(90 * i + 45) @ T(5.6, 0, -11) @ RY(23), c=0, mat="Slate")
    k.repeat(bob, [T(0, 0, -4) @ SC(1.45, 1.45, 1.25)], keep=False)


def CordedVial(k):
    for s in (-1, 1):
        k.sweep(curve([(0, s * 3, 8), (0, s * 10, 13), (0, s * 11, 21), (0, s * 3, 27)], 12), 1.5, 6, mat="Cloth", sh=1.0)
    for i in range(3):
        k.torus(4.2, 1.0, (0, 0, 5 + 1.8 * i), seg=12, sides=5, mat="Cloth", sh=0.9)
    vial = k.mark()
    k.lathe([(3, 6), (3, 0), (6, -3), (7.6, -9), (7.4, -17), (5, -21), (0, -22)], 14, mat="IconBrine", sh=0.95)
    k.lathe([(3.4, 8), (3.6, 12), (0, 12.6)], 10, mat="Shell")
    k.lathe([(5, -21.6), (6.6, -20), (5.4, -22.6), (0, -24)], 14, mat="Brass")
    k.ball((8, 4, 7), (4.6, 0, -12), 8, 6, mat="Amber", sh=0.9)
    k.sweep([(7.6 * math.cos(a), 7.6 * math.sin(a), -4 - 2.2 * a) for a in [i * 0.42 for i in range(17)]], 0.6, 4, mat="Brass")
    k.repeat(vial, [SC(1.35, 1.35, 1.1)], keep=False)


def CogRing(k):
    m = RY(66)
    k.ring(17, 3.4, 9, M=m, seg=36, c=1.1, mat="Brass")
    for i in range(16):
        k.box((3.6, 4, 7), M=m @ RZ(22.5 * i) @ T(17.6, 0, 0), c=0.7, mat="Brass", taper=(1, 1))
    k.ring(17.4, 1, 2.4, M=m, seg=36, mat="Slate")
    j = m @ RZ(180) @ T(20, 0, 0) @ RY(90)
    k.lathe([(6.4, -1), (7, 1), (5.4, 3), (4.6, 3)], 12, M=j, mat="Brass")
    k.lathe([(4.8, 1), (3.6, 4.4), (0, 5.4)], 6, M=j, mat="Amber", ang=20)


def KelpBand(k):
    m = RY(62)
    for i in range(3):                                        # three strands plaited into a hoop
        k.sweep([m @ Vector(polar(16 + 2.0 * math.cos(6 * a + i * 2.094), math.degrees(a), 2.4 * math.sin(6 * a + i * 2.094))) for a in
                 [math.tau * j / 72 for j in range(73)]], 1.7, 6, mat="Teal" if i else "IconFelt", sh=0.95 - 0.18 * i)
    for a, s in ((176, 1), (196, -1), (158, -1)):
        k.sheet(lambda u, v: (2 + 13 * v, (u - 0.5) * 7.5 * math.sin(math.pi * min(1, 0.12 + v * 0.88)), 2.0 * math.cos(u * 13) * v + 5 * v * v), 5, 6, t=0.8,
                mat="Teal", M=m @ RZ(a) @ T(16, 0, 0) @ RX(35 * s) @ RY(-30 * s))
    k.ball(6.4, tuple(m @ Vector((-19, 0, 0))), 10, 7, mat="Shell", sh=1.0)


# ---------------------------------------------------------------- Spells

def LampDart(k):
    b = k.mark()
    fx.SM_FxDart(k)
    for j in range(b[1], len(k.fm)):                          # the emblem takes the ember colour
        k.fm[j] = k.slot("IconEmber")
        k.fs[j] = tuple(0.35 + 0.65 * s for s in k.fs[j])
    for y, x, l in ((11, -8, 26), (-11, -8, 26), (0, -30, 20)):
        k.sweep([(x, y, 0), (x - l, y, 0)], [1.5, 0.3], 6, mat="IconEmber", sh=0.8)
    k.ring(9, 1.5, 2, M=T(8, 0, 0) @ RY(90), seg=20, mat="Brass")


def GlassLance(k):
    k.put([(40, 0, 0), (12, 7, 0), (12, 0, 7), (12, -7, 0), (12, 0, -7), (-42, 0, 0)],
          [(0, 1, 2), (0, 2, 3), (0, 3, 4), (0, 4, 1), (5, 2, 1), (5, 3, 2), (5, 4, 3), (5, 1, 4)], mat="IconForce", ang=5, sh=1.0)
    for x, r in ((-4, 15), (-22, 10)):
        k.ring(r, 3, 3, M=T(x, 0, 0) @ RY(90), seg=28, mat="Brass")
    for y, z in ((9, 5), (-8, -7), (7, -9)):
        k.put([(16, y, z), (2, y + 1.6, z), (2, y, z + 1.6), (2, y - 1.6, z - 1), (-10, y, z)],
              [(0, 1, 2), (0, 2, 3), (0, 3, 1), (4, 2, 1), (4, 3, 2), (4, 1, 3)], mat="IconForce", ang=5, sh=0.8)


def TidalRing(k):
    def wave(u, v):                                           # a breaker that curls outward all the way round
        a = u * math.tau
        r = 23 + 13 * v + 1.4 * math.cos(a * 8) * v
        z = 15 * math.sin(v * 2.5) + 2.6 * math.cos(a * 8 + 1) * v
        if v > 0.8:
            z -= 26 * (v - 0.8)
        return (r * math.cos(a), r * math.sin(a), z)
    k.sheet(wave, 64, 8, t=lambda u, v: lerp(5, 1.6, v), wrap=True, mat="IconBrine", sh=lambda p: 0.45 + 0.55 * smooth01(p.z / 14))
    k.ring(17, 2, 1.5, (0, 0, 0), seg=36, mat="IconBrine", sh=0.8)
    k.lathe([(5, 0), (6, 3), (0, 9)], 8, mat="Brass", ang=20)


def VoltTether(k):
    nodes = [(0, -30, -20), (0, -4, 16), (0, 14, -12), (0, 32, 22)]
    for i, (a, b) in enumerate(zip(nodes, nodes[1:])):
        a, b = Vector(a), Vector(b)
        side = (b - a).cross(Vector((1, 0, 0))).normalized()
        zig = [a, a.lerp(b, 0.34) + side * 6, a.lerp(b, 0.52) - side * 5, a.lerp(b, 0.76) + side * 4, b]
        k.sweep(zig, [3.4, 2.4, 3.4], 6, mat="IconVolt", ang=20)
        k.sweep([p + side * (4 if j % 2 else -3) for j, p in enumerate(zig)], 0.6, 4, mat="IconVolt", sh=0.7)
    for i, n in enumerate(nodes):
        k.ball(11 - i * 1.2, n, 12, 8, mat="Brass")
        k.torus(7.4 - i * 0.8, 0.9, M=T(*n) @ RY(90), seg=18, sides=4, mat="Brass", sh=0.8)


def StillPool(k):
    k.lathe([(34, -1.5), (35, 0), (34, 1), (0, 1)], 48, mat="IconBrine", sh=0.38)
    for r, w, s in ((33, 2.4, 1.0), (22, 1.8, 0.85), (12, 1.6, 0.75)):
        k.ring(r, w, 3, (0, 0, 1), seg=48, mat="IconBrine", sh=s)
    k.lathe([(0, 11), (3.6, 13), (5.4, 18), (4, 24), (1.2, 32), (0, 36)], 14, mat="IconBrine", ang=80)
    k.lathe([(5, 1), (2.4, 3), (0, 6)], 14, mat="IconBrine", ang=80)


def LensWard(k):
    m = RY(90)
    k.lathe([(0, -6), (18, -4), (28, 0), (18, 5), (0, 8)], 36, M=m, mat="IconForce", sh=0.62, ang=80)
    for a in (20, 140, 260):
        k.plate(arc_band(30, 35, a, a + 88, 16), 7, M=m, c=1, mat="Brass")
        p = polar(33, a + 44)
        k.lathe([(5, -5), (5, 5)], 10, M=m @ T(*p), mat="Brass", sh=0.85)
    k.ring(21, 1.4, 1.4, M=m @ T(0, 0, 4.4), seg=32, mat="IconForce")
    k.box((1.2, 18, 1.6), M=T(8, -5, 8) @ RX(40), c=0, mat="IconForce")


def Lodestar(k):
    b = k.mark()
    fx.SM_FxLodestar(k)
    k.repeat(b, [SC(0.42)], keep=False)
    for i, (r, l) in enumerate(((0, 66), (14, 52), (14, 44), (14, 56), (14, 40), (14, 48))):
        a = math.radians(72 * i)
        x, y = r * math.cos(a), r * math.sin(a)
        k.sweep(curve([(x, y, 8), (x * 1.15, y * 1.15, l * 0.5), (x * 0.5, y * 0.5, l)], 8), [7 if i == 0 else 4.5, 3, 0.4], 7, mat="IconEmber", sh=0.95)


def LittleOrrery(k):
    k.lathe([(0, -10), (6, -8), (3, -3), (2, 4), (5, 8), (0, 12)], 12, mat="Brass")
    k.ball(8, (0, 0, 13), 12, 8, mat="IconForce")
    for r, tilt, a in ((17, 10, 230), (26, -8, 88), (35, 6, 315)):
        m = RX(tilt)
        k.torus(r, 1.1, M=m, seg=44, sides=5, mat="Brass", sh=0.9)
        s = k.mark()
        fx.SM_FxOrreryBall(k)
        k.repeat(s, [m @ T(*polar(r, a)) @ SC(0.26 + r * 0.0066)], keep=False)


def Slipstep(k):
    # The hero's lantern leaves three fading crescents behind.
    b = k.mark()
    cr.lantern(k, 0, 36, 11)
    k.repeat(b, [T(0, 17, 17)], keep=False)
    for i, s in enumerate((1.0, 0.7, 0.45)):
        k.plate(arc_band(17 - i * 1.5, 23 - i * 3.2, 118, 242, 14), 2.4, M=T(0, 13 - 14 * i, 0) @ RY(90) @ RZ(90) @ RZ(90), c=0.5, mat="IconForce", sh=s)


MAIN = {"HandLens": "Glass", "TideGlobe": "Glass", "ReadingHood": "Cloth", "OilclothRobe": "Cloth", "Logbook": "Cloth"}
ITEMS = {                    # name: (builder, yaw of the camera, pitch, roll of the picture in degrees)
    "Lampstaff": (Lampstaff, 25, 12, -38), "BrassRod": (BrassRod, 25, 12, -42), "TuningFork": (TuningFork, 12, 8, -32),
    "HandLens": (HandLens, 24, 10, -32), "TideGlobe": (TideGlobe, 30, 18, 12), "Logbook": (Logbook, 34, 18, -12),
    "ReadingHood": (ReadingHood, 34, 10, 0), "DiversCowl": (DiversCowl, 28, 14, 0), "OilclothRobe": (OilclothRobe, 14, 8, 0),
    "UshersCoat": (UshersCoat, 14, 8, 0), "WaxedGloves": (WaxedGloves, 10, 8, 0), "WireMitts": (WireMitts, 10, 8, 0),
    "SiltWaders": (SiltWaders, 48, 20, 0), "FeltSlippers": (FeltSlippers, 48, 34, 0), "PlumbPendant": (PlumbPendant, 16, 10, 0),
    "CordedVial": (CordedVial, 16, 10, 0), "CogRing": (CogRing, 24, 18, 0), "KelpBand": (KelpBand, 24, 18, 0),
}
SPELLS = {
    "LampDart": (LampDart, 62, 24, 38), "GlassLance": (GlassLance, 62, 18, 38), "TidalRing": (TidalRing, 20, 38, 0),
    "VoltTether": (VoltTether, 8, 6, 0), "StillPool": (StillPool, 20, 30, 0), "LensWard": (LensWard, 26, 10, 0),
    "Lodestar": (Lodestar, 20, 8, -24), "LittleOrrery": (LittleOrrery, 20, 40, 8), "Slipstep": (Slipstep, 12, 6, 0),
}


def make_icons(out, only, sheet):
    """Render T_Item_* and T_Spell_* of version one into out. The newer ones are in make_icons2.py."""
    jobs = [("T_Item_" + n, v) for n, v in ITEMS.items()] + [("T_Spell_" + n, v) for n, v in SPELLS.items()]
    jobs = [(n, (*v, MAIN.get(n[7:], "Brass"))) for n, v in jobs if not only or n in only]
    return render_icons(jobs, out, os.path.join(sheet, "sheet_icons.png") if sheet else "")


def render_icons(jobs, out, sheet, size=SIZE, samples=96, columns=9, check_edges=True):
    """jobs: list of (name, (builder, yaw, pitch, roll, main material)). Returns a list of problems.
    sheet is the path of a contact sheet, or empty."""
    bad, pictures = [], []
    for name, (fn, yaw, pitch, roll, main) in jobs:
        kc.reset_scene()
        kit = kc.Kit(name, main)
        fn(kit)
        obj = kit.finish()
        scene = kc.setup_render(size, size, samples, transparent=True, world=0.75)
        cam, right, up, away = kc.ortho_camera(yaw, pitch, 100)
        turn = Matrix.Rotation(math.radians(roll), 4, away)
        cam.rotation_quaternion = turn.to_quaternion() @ cam.rotation_quaternion
        right, up = turn.to_3x3() @ right, turn.to_3x3() @ up
        xs = [v.co.dot(right) for v in obj.data.vertices]
        ys = [v.co.dot(up) for v in obj.data.vertices]
        cam.data.ortho_scale = max(max(xs) - min(xs), max(ys) - min(ys)) * 1.09
        cam.location = right * (max(xs) + min(xs)) / 2 + up * (max(ys) + min(ys)) / 2 + away * 2000
        kc.add_sun(-(away * 0.8 + up * 1.0 - right * 0.8), 4.6, (1.0, 0.95, 0.86))
        kc.add_sun(-(right * 1.0 + up * 0.5 - away * 0.5), 3.0, (0.55, 0.85, 1.0))
        path = os.path.join(out, name + ".png")
        scene.render.filepath = path
        bpy.ops.render.render(write_still=True)
        image = bpy.data.images.load(path)
        px = np.array(image.pixels[:], dtype=np.float32).reshape(size, size, 4)
        pictures.append(px)
        cover = float((px[..., 3] > 0.5).mean())
        clear = float(px[0, :, 3].max() + px[-1, :, 3].max() + px[:, 0, 3].max() + px[:, -1, 3].max())
        print(f"ICON {name:<24} tris {len(obj.data.polygons):>5} cover {cover:.2f}")
        if cover < 0.10:
            bad.append(f"{name}: only {cover:.2f} of the icon is filled")
        if check_edges and clear > 0.05:
            bad.append(f"{name}: the picture touches the edge")
    if sheet and pictures:
        write_sheet(pictures, sheet, size, columns)
    return bad


def write_sheet(pictures, path, size, columns):
    rows = math.ceil(len(pictures) / columns)
    pad = size + 12
    page = np.zeros((rows * pad, columns * pad, 4), dtype=np.float32)
    page[...] = (0.16, 0.19, 0.22, 1.0)
    for i, px in enumerate(pictures):
        y, x = (rows - 1 - i // columns) * pad + 6, (i % columns) * pad + 6
        a = px[..., 3:4]
        spot = page[y:y + size, x:x + size, :3]
        page[y:y + size, x:x + size, :3] = px[..., :3] * a + spot * (1 - a)
    image = bpy.data.images.new("Sheet", page.shape[1], page.shape[0], alpha=True)
    image.pixels = page.ravel().tolist()
    image.filepath_raw = path
    image.file_format = "PNG"
    image.save()
