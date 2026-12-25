"""Shared shapes, surfaces and the renderer of the icons of round four, second part. See art4b_icons.py.

Emblems lie in the plane that faces the camera: +X looks at the viewer, +Y is right, +Z is up. About 100 units across.
The bare-faced delver in the short pale coat, with the teal knit cap, the lamp at the brow and the teal scarf, is always the hero;
the dark square-shouldered one always a foe. Nobody here has a dark face with glowing eyes under a hat or hood.
"""
import math
import os
import sys
import types

import bpy
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
KIT = os.environ.get("GLOAM_ICON_KIT", HERE)      # where the rest of the kit lies, when this file does not lie beside it
sys.path[:0] = [HERE, KIT] if KIT != HERE else [HERE]

import kit_common as kc  # noqa: E402
import kit_icons as ki  # noqa: E402,F401
from kit_common import RX, RY, RZ, SC, T, aim, arc_band, curve, lerp, polar, smooth01  # noqa: E402,F401


def load_old():
    """make_icons2.py renders as soon as it is imported, so its last line is left out."""
    path = next(p for p in (os.path.join(d, "make_icons2.py") for d in (HERE, KIT)) if os.path.exists(p))
    with open(path, encoding="utf-8") as handle:
        text = handle.read().rstrip()
    assert text.endswith("\nmain()")
    mod = types.ModuleType("icons2")
    mod.__file__ = path
    exec(compile(text[:-len("main()")], path, "exec"), mod.__dict__)
    return mod


m2 = load_old()
flat, crescent, halo, rod, bell, anchor, links, bolt, across = m2.flat, m2.crescent, m2.halo, m2.rod, m2.bell, m2.anchor, m2.links, m2.bolt, m2.across
gull, flame, drop, shards, coil, placed, cog, knife, lamp, arrow, windkey, hound, clapper = (
    m2.gull, m2.flame, m2.drop, m2.shards, m2.coil, m2.placed, m2.cog, m2.knife, m2.lamp, m2.arrow, m2.windkey, m2.hound, m2.clapper)
recolour, FACE = m2.recolour, m2.FACE
WHOLE = Matrix.Identity(4)


def flame(k, M=WHOLE, mat="IconEmber", tall=1.0, core=True):
    m2.flame(k, M, mat, tall, core)


kc.MATS.update({
    "IcFoe": ((0.155, 0.165, 0.235), 0.62, 0.0, 0.0),
    "IcHero": ((0.66, 0.55, 0.36), 0.8, 0.0, 0.0),
    "IcSkin": ((0.72, 0.41, 0.26), 0.6, 0.0, 0.0),
    "IcSkinDusk": ((0.40, 0.23, 0.36), 0.7, 0.0, 0.0),
    "IcHair": ((0.20, 0.075, 0.030), 0.8, 0.0, 0.0),
    "IcTrouser": ((0.085, 0.125, 0.175), 0.85, 0.0, 0.0),
    "IcHat": ((0.055, 0.25, 0.29), 0.45, 0.0, 0.0),            # the teal cloth of the hero, and of much else
    "IcKnit": ((0.050, 0.265, 0.30), 0.9, 0.0, 0.0),
    "IcHide": ((0.44, 0.235, 0.10), 0.65, 0.0, 0.0),
    "IcPuff": ((0.47, 0.49, 0.54), 0.95, 0.0, 0.10),
    "IcSkinDark": ((0.33, 0.175, 0.10), 0.55, 0.0, 0.0),
    "IcFur": ((0.33, 0.27, 0.23), 0.9, 0.0, 0.0),
    "IcEye": ((0.80, 0.95, 1.00), 0.4, 0.0, 0.75),
    "IcSilver": ((0.62, 0.67, 0.74), 0.26, 0.75, 0.0),
    "IcWax": ((0.46, 0.20, 0.045), 0.32, 0.0, 0.06),
    "IcWaxPale": ((0.74, 0.60, 0.34), 0.42, 0.0, 0.05),
    "IcIvory": ((0.70, 0.62, 0.46), 0.42, 0.0, 0.0),
    "IcVellum": ((0.62, 0.50, 0.31), 0.85, 0.0, 0.0),
    "IcInk": ((0.03, 0.035, 0.06), 0.6, 0.0, 0.0),
    "IcSlag": ((0.060, 0.060, 0.075), 0.42, 0.0, 0.0),
    "IcIce": ((0.52, 0.82, 0.95), 0.12, 0.0, 0.22),
    "IcReef": ((0.30, 0.78, 0.66), 0.10, 0.0, 0.25),
    "IcCordGreen": ((0.10, 0.27, 0.15), 0.8, 0.0, 0.0),
    "IcLeaf": ((0.13, 0.34, 0.15), 0.6, 0.0, 0.0),
    "IcShell": ((0.36, 0.30, 0.42), 0.35, 0.0, 0.0),
    "IcNacre": ((0.80, 0.78, 0.80), 0.18, 0.1, 0.12),
    "IcPlumPearl": ((0.26, 0.11, 0.24), 0.16, 0.1, 0.03),
    "IcHoney": ((1.00, 0.68, 0.22), 0.4, 0.0, 0.7),
    "IcSmokeBad": ((0.66, 0.62, 0.13), 0.95, 0.0, 0.16),
    "IcEnamel": ((0.030, 0.075, 0.105), 0.30, 0.0, 0.0),
    "IcRoof": ((0.12, 0.19, 0.25), 0.7, 0.0, 0.0),
    "IcThatch": ((0.52, 0.38, 0.16), 0.9, 0.0, 0.0),
    "IcPane": ((0.20, 0.48, 0.58), 0.55, 0.0, 0.42),
    "IcWood": ((0.33, 0.185, 0.085), 0.7, 0.0, 0.0),
    "IcRock": ((0.235, 0.27, 0.31), 0.85, 0.0, 0.0),
    "IcIron": ((0.145, 0.165, 0.19), 0.42, 0.45, 0.0),
    "IcWhite": ((0.88, 0.90, 0.92), 0.4, 0.0, 0.25),
})
BRASS, STEEL, IRON, LEATHER = "PicBrass", "PicSteel", "IcIron", "PicLeather"
FORCE, EMBER, BRINE, VOLT, AMBER = "IconForce", "IconEmber", "IconBrine", "IconVolt", "Amber"
FOE, HERO, EYE, SILVER, IVORY, ROCK, WOOD, CORD, BONE, PALE, NIGHT, SMOKE = (
    "IcFoe", "IcHero", "IcEye", "IcSilver", "IcIvory", "IcRock", "IcWood", "PicCord", "PicBone", "PicPale", "PicNight", "IcPuff")
kc.MATS["IconForce"] = ((0.42, 0.72, 1.00), 0.25, 0.0, 0.70)        # a little bluer than before: it stands beside white
kc.MATS["IconEmber"] = ((1.00, 0.46, 0.07), 0.4, 0.0, 0.9)
kc.MATS["Amber"] = ((1.00, 0.74, 0.26), 0.35, 0.0, 0.9)
kc.MATS["IconBrine"] = ((0.05, 0.80, 0.70), 0.3, 0.0, 0.8)
GLOWING = {FORCE, EMBER, BRINE, VOLT, AMBER, "IcHoney", "IcEye"}

ICONS = {}          # name without T_Icon_: (builder, yaw, pitch, roll, text)


def icon(name, text, yaw=8, pitch=6, roll=0):
    def keep(fn):
        assert name not in ICONS, name
        ICONS[name] = (fn, yaw, pitch, roll, text)
        return fn
    return keep


class Kit(kc.Kit):
    """The same kit with rounder round things: these pictures are four times as large as the old ones."""
    def ball(self, size, at=(0, 0, 0), seg=14, rows=8, bump=None, **kw):
        super().ball(size, at, max(12, round(seg * 1.7)), max(8, round(rows * 1.7)), bump, **kw)

    def lathe(self, profile, seg=16, at=(0, 0, 0), closed=False, lobe=None, spin=0.0, M=None, **kw):
        if seg >= 10 and kw.get("ang", 38) > 25:
            seg = min(72, round(seg * 1.8))
        super().lathe(profile, seg, at, closed, lobe, spin, M, **kw)

    def sweep(self, path, radius, seg=8, section=None, twist=0.0, flat=1.0, up=(0, 0, 1), tip=False, **kw):
        if section is None and seg >= 6 and kw.get("ang", 75) > 40:
            seg = round(seg * 1.6)
        super().sweep(path, radius, seg, section, twist, flat, up, tip, **kw)


# ---------------------------------------------------------------- Shapes

def foe(k, eyes=True, mat=FOE):
    """Stands on 0, 43 high, 34 wide."""
    k.lathe([(0, 0), (11, 0), (12.4, 2), (9.6, 12), (10.4, 21), (13.6, 27), (12, 31), (7, 33), (0, 33)], 18, mat=mat, warp=lambda p: (p.x * 0.78, p.y * 1.02, p.z))
    for s in (-1, 1):
        k.ball((13, 12, 11), (0, s * 12.6, 27.6), 10, 7, mat=mat)
        k.sweep([(0, s * 14.5, 26), (1, s * 17, 17), (3, s * 14.6, 8)], [4.4, 3.8, 2.6], 8, mat=mat, sh=0.9)
        k.sweep([(0, s * 4.6, 40), (-1, s * 8.4, 45), (-1, s * 8.2, 50)], [2.8, 2.0, 0.4], 7, mat=mat)
    k.ball((14, 15, 15), (1, 0, 37), 12, 8, mat=mat)
    if eyes:
        for s in (-1, 1):
            k.ball((3, 4.2, 3.0), (7.4, s * 3.3, 37.4), 8, 5, mat=EYE)


def knitcap(k, M=WHOLE, mat="IcKnit", lit=True):
    """A ribbed seaman's cap with a rolled edge, 23 wide, no brim; a small brass lamp on a strap at the brow. The head's middle is 0."""
    b = k.mark()
    k.lathe([(10.0, 4), (10.9, 8), (10.6, 12.4), (8.8, 16), (5.2, 18.6), (0, 19.4)], 44, mat=mat, lobe=lambda a, t: 1 + 0.032 * math.cos(20 * a) * (1 - 0.6 * t),
            warp=lambda p: (p.x - 0.55 * max(0, p.z - 9), p.y, p.z - 0.012 * max(0, p.z - 9) * (p.x + 9)))          # the crown leans back a little
    k.lathe([(9.4, 2.2), (11.4, 2.8), (12.2, 5.4), (11.6, 8.0), (10.0, 8.6)], 48, mat=mat, lobe=lambda a, t: 1 + 0.030 * math.cos(24 * a), sh=1.22)
    if lit:
        k.lathe([(12.4, 4.2), (12.9, 4.6), (12.9, 6.4), (12.4, 6.8)], 40, mat=LEATHER)
        m = T(11.8, 0, 6.0) @ RY(86) @ SC(0.80)
        k.lathe([(4.6, 0), (5.0, 1.0), (5.0, 3.6), (4.2, 4.4), (3.4, 4.0)], 20, M=m, mat=BRASS)
        k.ball((6.8, 6.8, 3.4), M=m @ T(0, 0, 3.4), seg=14, rows=8, mat=AMBER)
    k.repeat(b, [M], keep=False)


def face(k, M=WHOLE, skin="IcSkin", hair="IcHair", smile=1.0):
    """A plain human face that looks along +X, 17 wide: nose, dark eyes that do not glow, brows, mouth, ears, hair at the temples."""
    b = k.mark()
    k.ball((17, 17.6, 19), (0, 0, 0), 16, 10, mat=skin, sh=1.18, warp=lambda p: (p.x, p.y * (1 + 0.012 * p.z), p.z))
    k.ball((16.4, 18.6, 17), (-1.9, 0, 1.6), 14, 9, mat=hair)
    k.ball((4.6, 3.8, 4.4), (8.6, 0, -1.6), 10, 7, mat=skin, sh=1.28)
    for s in (-1, 1):
        k.ball((1.8, 2.7, 3.7), (7.6, s * 3.6, 0.8), 10, 7, mat="IcInk")
        k.sweep([(8.5, s * 1.9, 3.5), (7.6, s * 5.3, 3.7)], [0.65, 0.4], 6, mat=hair)
        k.ball((3.4, 2.6, 4.8), (0.6, s * 8.9, -0.6), 9, 6, mat=skin, sh=1.08)
        k.sweep([(3.8, s * 7.9, 4.4), (4.2, s * 7.9, -1.8)], [2.0, 0.6], 7, mat=hair)
    k.sweep(curve([(7.0, -2.2, -5.3 + 0.7 * smile), (7.2, 0, -5.9), (7.0, 2.2, -5.3 + 0.7 * smile)], 8), [0.25, 0.42, 0.25], 6, mat="IcHair")
    k.repeat(b, [M], keep=False)


def hero(k, mat=HERO, lit=True, hat="IcKnit"):
    """The delver: knit cap with a brow lamp, bare face, scarf, short coat with a rope for a belt, boots, a lantern in the hand.
    Stands on 0, 60 high, 34 wide. lit=False is the shadow of one: no lamps, dusky skin, the scarf over the mouth."""
    for s in (-1, 1):
        k.sweep([(0, s * 5, 14), (0.4, s * 5.4, 7), (0.4, s * 5.6, 3)], [5.0, 4.4, 4.2], 9, mat="IcTrouser" if lit else mat)
        k.lathe([(4.6, 1), (5.0, 2), (4.9, 7), (5.5, 7.6), (5.3, 9), (4.4, 9)], 16, (0.4, s * 5.7, 0), mat=LEATHER)
        k.ball((14, 9.6, 8), (3.4, s * 6.0, 2.6), 12, 8, mat=LEATHER, warp=lambda p: (p.x, p.y, max(0.0, p.z)))
    k.lathe([(0, 9.6), (13.2, 9.6), (13.9, 11), (11.7, 18), (11.0, 21), (12.2, 26.6), (9, 30), (0, 31)], 22, mat=mat, lobe=lambda a, t: 1 + 0.04 * math.cos(9 * a) * (1 - t), warp=lambda p: (p.x * 0.80, p.y, p.z))
    for t in (0, math.pi):                                     # a rope of two strands, its knot and its ends
        k.sweep([((12.0 + 0.8 * math.cos(11 * a + t)) * math.cos(a) * 0.84, (12.0 + 0.8 * math.cos(11 * a + t)) * math.sin(a), 19.4 + 1.1 * math.sin(11 * a + t)) for a in [math.tau * i / 88 for i in range(89)]], 1.15, 6, mat=CORD)
    k.ball((4, 5, 4.4), (10.4, -2.6, 19.2), 9, 6, mat=CORD)
    for y, l in ((-4.4, 7.6), (-1.6, 6.0)):
        k.sweep([(10.8, -2.6, 18.6), (12.2, y, 18.6 - l)], [1.2, 1.4], 6, mat=CORD)
    for s in (-1, 1):
        k.sweep([(0, s * 11, 27), (2, s * 15.4, 19), (5.4, s * 13.4, 11.6)], [4.4, 4.0, 3.6], 8, mat=mat, sh=0.94)
        k.ball((6.4, 6.0, 6.4), (6.4, s * 12.8, 9.0), 10, 7, mat="IcSkin" if lit else "IcSkinDusk")
        k.sheet(lambda u, v, s=s: (8.4 + 1.4 * v, s * (0.6 + 7 * u * (0.5 + 0.5 * v)), 21 + 8 * v), 3, 3, t=1.4, mat=mat, sh=0.8)
    head = T(0.6, 0, 39.4) @ SC(1.10)
    face(k, head, "IcSkin" if lit else "IcSkinDusk", "IcHair" if lit else mat)
    knitcap(k, head @ RY(-7), hat, lit)
    up = 0 if lit else 3.6                                     # the scarf: a thick roll, one end over the chest
    k.lathe([(7.6, 26.6), (10.8, 27.4), (11.2, 29.6), (9.8, 31.8 + up), (7.8, 32.4 + up)], 26, mat=hat, sh=1.05, lobe=lambda a, t: 1 + 0.03 * math.cos(7 * a), warp=lambda p: (p.x * 0.95 + 0.6, p.y, p.z))
    k.sheet(lambda u, v: (10.6 - 0.6 * v, 3.2 + 1.6 * v + (u - 0.5) * (4.6 + 1.6 * v), 29 - 12.5 * v), 3, 5, t=1.8, mat=hat, sh=1.15)
    if lit:
        k.ball((7, 7, 9), (11.6, 12.6, 3.6), 10, 7, mat=AMBER)
        for z in (-0.8, 8.2):
            k.lathe([(3.8, -1), (3.8, 1), (0, 1.6)], 12, (11.6, 12.6, z), mat=BRASS)


def star(k, r, ri, n, M=WHOLE, mat=AMBER, thick=8.0, turn=90.0, sh=1.0):
    """A faceted star that faces the viewer."""
    pts = [(thick / 2, 0, 0), (-thick / 2, 0, 0)]
    for i in range(2 * n):
        p = polar(r if i % 2 == 0 else ri, turn + 180 / n * i)
        pts.append((0, p[0], p[1]))
    faces = []
    for i in range(2 * n):
        a, b = 2 + i, 2 + (i + 1) % (2 * n)
        faces += [(0, a, b), (1, b, a)]
    k.put(pts, faces, M=M, mat=mat, ang=5, sh=sh)


def clash(k, at, r, mat=AMBER, n=8, turn=11):
    star(k, r, r * 0.30, n, T(*at), mat, thick=r * 0.5, turn=turn)


def arcarrow(k, r, a0, a1, mat, w=3.0, M=WHOLE, at=(0, 0, 0), head=11.0, sh=1.0):
    """An arrow along a circle in the picture plane, from a0 to a1 degrees (0 right, 90 up)."""
    sign = 1 if a1 > a0 else -1
    stop = a1 - sign * math.degrees(head * 0.75 / r)
    pts = [(at[0], at[1] + polar(r, lerp(a0, stop, i / 22))[0], at[2] + polar(r, lerp(a0, stop, i / 22))[1]) for i in range(23)]
    k.sweep(pts, [w * 0.25, w * 0.8, w, w], 8, mat=mat, M=M, sh=sh)
    p, d = polar(r, stop), polar(1, stop + 90 * sign)
    flat(k, [(p[0] - d[1] * head * 0.62, p[1] + d[0] * head * 0.62), (p[0] + d[0] * head, p[1] + d[1] * head), (p[0] + d[1] * head * 0.62, p[1] - d[0] * head * 0.62)],
         w * 2.2, at=at, c=0.8, M=M, mat=mat, sh=sh)


def zig(k, a, b, mat=VOLT, r=2.6, n=5, amp=5.0):
    """Lightning from a to b, zigzag across the picture plane."""
    a, b = Vector(a), Vector(b)
    d = b - a
    side = Vector((1, 0, 0)).cross(d).normalized()
    pts = [a]
    for i in range(1, n):
        pts.append(a + d * (i / n + 0.05 * (1 if i % 3 else -1)) + side * amp * (1 if i % 2 else -1) * (0.7 + 0.3 * (i * 7 % 3)))
    pts.append(b)
    k.sweep(pts, [r * 0.75, r, r, r * 0.6], 6, mat=mat, ang=20)


def mote(k, p, d, r, l, mat=EMBER, core=AMBER):
    """A light that flies along d and draws a tail behind it."""
    p, d = Vector(p), Vector(d).normalized()
    k.sweep([p - d * l, p - d * l * 0.4, p], [0.3, r * 0.55, r * 0.95], 10, mat=mat)
    k.ball(r * 2, tuple(p), 12, 8, mat=core)


def streaks(k, rows, mat=FORCE, r=2.2, angle=180):
    """Speed lines: (y, z, length), pointed at the far end."""
    d = polar(1, angle)
    for y, z, l in rows:
        k.sweep([(-4, y, z), (-4, y + d[0] * l, z + d[1] * l)], [r, 0.3], 7, mat=mat)


def moth(k, mat=EMBER, body="PicCord", hind=AMBER):
    """Wings spread, seen from above; 90 wide."""
    k.lathe([(0, -24), (3.4, -18), (5, -8), (4.4, 2), (5.6, 8), (4.6, 14), (0, 18)], 14, M=T(3, 0, 0), mat=body, lobe=lambda a, t: 1)
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: (5 * math.sin(v * 2.6), s * (3 + v * 42), 6 + 30 * v ** 1.3 - u * (16 + 26 * math.sin(math.pi * min(1, v * 1.02)) ** 0.8 * (1 - 0.35 * v))), 8, 12, t=1.6, mat=mat)
        k.sheet(lambda u, v, s=s: (2 + 3 * math.sin(v * 2.6), s * (2 + v * 25 * math.sin(math.radians(35 + 70 * u))), -4 - v * 33 * math.cos(math.radians(35 + 70 * u) * 0.8) + 4), 8, 8, t=1.4, mat=hind, sh=0.9)
        k.lathe([(5, 0), (5, 1.4), (0, 2)], 12, M=T(8, s * 27, 14) @ RY(90), mat="PicPlum")
        k.sweep(curve([(5, s * 2, 16), (6, s * 7, 25), (6, s * 14, 31)], 8), [1.2, 0.8], 6, mat=body)


def heart(k, s=1.0, mat=AMBER, M=WHOLE, thick=12.0):
    pts = []
    for i in range(40):
        a = math.tau * i / 40
        pts.append((s * 1.0 * 16 * math.sin(a) ** 3, s * (13 * math.cos(a) - 5 * math.cos(2 * a) - 2 * math.cos(3 * a) - math.cos(4 * a))))
    flat(k, pts, thick * 0.55, c=0.6, M=M, mat=mat)
    for f in (0.86, 0.68, 0.45):                               # swells toward the viewer
        flat(k, [(x * f, y * f + 0.6 * s * (1 - f)) for x, y in pts], thick * (0.55 + 0.42 * (1 - f) + 0.2), c=1.0 * s, M=M, mat=mat)


def skull(k, M=WHOLE, mat=BONE, eyes=NIGHT):
    b = k.mark()
    k.ball((26, 28, 26), (0, 0, 6), 16, 10, mat=mat)
    k.box((17, 17, 13), (3, 0, -8), c=3, mat=mat)
    for s in (-1, 1):
        k.ball((9, 9, 9), (10.6, s * 6.4, 4), 12, 8, mat=eyes)
    k.ball((5, 3.6, 5), (13, 0, -4), 8, 6, mat=NIGHT)
    for y in (-5, 0, 5):
        k.box((2, 1.2, 7), (12, y, -12), c=0, mat=NIGHT)
    k.repeat(b, [M], keep=False)


def ripples(k, rows, z=0, mat=BRINE, at=(0, 0)):
    for r, w, s in rows:
        k.ring(r, w, 2.6, (at[0], at[1], z), seg=48, c=0.6, mat=mat, sh=s)


def pool(k, r, z=0, mat=BRINE, sh=0.4, at=(0, 0)):
    k.lathe([(0, -1), (r - 1, -1), (r, 0), (r - 1, 1), (0, 1)], 48, (at[0], at[1], z), mat=mat, sh=sh)


def slab(k, r=44, h=7, z=0, mat=ROCK, n=9, seed=3):
    """An uneven round of floor, its top at z."""
    rng = __import__("random").Random(seed)
    pts = [polar(r * rng.uniform(0.86, 1.04), 360 / n * i + rng.uniform(-8, 8))[:2] for i in range(n)]
    k.plate(pts, h, (0, 0, z - h / 2), c=1.8, mat=mat)


def wavecrest(k, M=WHOLE, mat=BRINE, foam=FORCE):
    """One breaker that runs to the right, about 90 wide."""
    b = k.mark()
    crescent(k, 38, -8, 214, 27, mat, thick=16, lean=0.62)
    crescent(k, 26, 4, 190, 11, foam, at=(7, 3, -1), thick=6, lean=0.62)
    flat(k, [(-36, -16), (-30, -8), (-22, -12), (-8, -20), (10, -25), (30, -26), (48, -24), (52, -32), (-32, -32)], 14, c=3, mat=mat, sh=0.75)
    for y, z, r in ((44, 6, 6), (50, -6, 4), (41, -14, 4.4)):
        k.ball(r, (3, y, z), 9, 6, mat=foam)
    k.repeat(b, [M], keep=False)


def runner(k, mat=HERO, lit=True, hat="IcKnit"):
    """The hero leaning to the right, about 70 high."""
    flat(k, [(-6, -30), (3, -26), (8, -8), (14, -20), (24, -26), (27, -20), (18, -12), (11, 6), (22, 12), (32, 8), (33, 13), (22, 20), (8, 18), (-4, 8), (-10, -4),
             (-20, -14), (-26, -30), (-20, -32), (-12, -20), (-2, -12)], 9, c=2.4, mat=mat)
    k.sheet(lambda u, v: (-4, 10 - 34 * v, 16 + 3 * v - u * 20 * (1 - 0.3 * v) + 3 * math.sin(v * 6)), 4, 9, t=2.2, mat=mat, sh=0.82)
    k.sweep([(4, -3, 1), (5, 5, 10)], [5.4, 6.0], 8, mat=mat)
    for t in (0, 1):                                           # the rope round the waist
        k.sweep([(6.4, -9.5 + 2.4 * t, 0.6 - 2.6 * t), (7.6, 0.6 + 2.4 * t, 6.2 - 2.6 * t), (6.4, 10 + 1.6 * t, 10.6 - 2.6 * t)], 1.5, 7, mat=CORD)
    k.sweep([(8, 1, 4), (9, -4, -5)], [1.4, 1.6], 6, mat=CORD)
    for y, z, a in ((-23.6, -31.0, -62), (-2.0, -29.0, -14), (26.6, -23.4, 24)):     # boots
        b = k.mark()
        k.ball((11, 13.6, 7.6), (0, 2.4, 0), 12, 8, mat=LEATHER, warp=lambda p: (p.x, p.y, max(-2.2, p.z)))
        k.lathe([(4.6, 0), (5.2, 5.4), (5.4, 7), (4.4, 7.2), (0, 7)], 14, (0, -1.6, 0), mat=LEATHER)
        k.repeat(b, [T(0, y, z) @ RX(a)], keep=False)
    k.ball(7.4, (1, 33.6, 10.4), 12, 8, mat="IcSkin")
    head = T(1, 17.8, 28.6) @ RX(-14) @ RZ(42) @ SC(1.08)
    face(k, head)
    knitcap(k, head @ RY(-9), hat, lit)
    k.lathe([(7.2, -11.4), (10.0, -10.4), (10.2, -7.8), (7.4, -5.4)], 24, M=head, mat=hat, sh=1.05)
    for i in range(2):                                         # its ends fly behind
        k.sheet(lambda u, v, i=i: (4 - 5 * i, 12 - (25 - 6 * i) * v, 21 - 5 * i + 5 * v + (u - 0.5) * (6.4 - 1.0 * v) + 2.6 * math.sin(v * 6 + i)), 3, 10, t=1.8, mat=hat, sh=1.15 - 0.2 * i)


def seagull(k, tip="IcFoe"):
    """A gull in flight seen from below, beak up; 92 wide. Wings bent like a flat M."""
    k.lathe([(0, -24), (3.4, -20), (6.4, -8), (6.8, 4), (5.4, 13), (5.0, 18), (3.4, 23), (0, 25)], 16, M=T(2, 0, 0), mat="IcWhite", ang=80)
    k.sweep([(2, 0, 23), (2, 0, 32)], [2.6, 0.4], 7, mat=EMBER)
    flat(k, [(-3, -18), (3, -18), (9, -33), (0, -29), (-9, -33)], 3, c=0.6, mat="IcWhite", sh=0.9)
    for s in (-1, 1):
        k.ball(2.4, (7, s * 3, 18), 8, 5, mat=NIGHT)
        inner = [(s * 2, 10), (s * 20, 19), (s * 30, 15), (s * 27, 2), (s * 14, 0), (s * 2, -8)]
        outer = [(s * 28.5, 15.8), (s * 37, 8), (s * 47, -10), (s * 38, -4), (s * 26, 2)]
        flat(k, inner, 5, c=1.6, mat="IcWhite", sh=0.96)
        flat(k, outer, 4.4, c=1.3, mat=tip)


def hand(k, mat="IcHide", cuff="IcHide"):
    """Open palm toward the viewer, fingers up."""
    ki.glove(k, RZ(180), mat, cuff)
    k.lathe([(9, -15), (10, -14), (9.6, -9), (8.6, -8)], 16, mat=BRASS, warp=lambda p: (p.x * 0.72, p.y, p.z))


def bough(k):
    """A bow drawn to the full, arrow to the right; 96 high."""
    for s in (-1, 1):
        k.sweep(curve([(0, 14, s * 5), (0, 17, s * 16), (0, 10, s * 31), (0, -6, s * 42), (0, -15, s * 45)], 18), [5.2, 5.0, 4.2, 3.0, 2.0], 9, mat=WOOD, flat=0.85)
        for z, y in ((15, 16.4), (28, 12)):
            k.torus(5.0, 1.4, M=T(0, y, s * z) @ RX(s * (14 if z > 20 else 4)), seg=12, sides=5, mat=BRASS)
        k.sweep([(0, -13, s * 44.6), (0, -40, 0)], 1.0, 6, mat=PALE)
    k.lathe([(5.4, -9), (6.4, 0), (5.4, 9)], 14, (0, 14.4, 0), mat=LEATHER)


def turret(k):
    m2.SpitterTurret(k)


def cannon(k, at, angle, s=1.0):
    """The head of a turret, barrels along angle."""
    b = k.mark()
    k.ball((26, 26, 24), (0, 0, 0), 14, 9, mat=BRASS)
    k.torus(12.4, 1.8, M=RY(90), seg=22, sides=6, mat=IRON)
    for z in (-4.6, 4.6):
        k.lathe([(4, 9), (4, 29), (5.4, 30), (5.4, 34), (2.6, 34), (2.6, 30)], 12, M=T(3, 0, z) @ RX(-90), mat=IRON)
    k.ball(6, (12.6, -2, 0), 9, 6, mat=AMBER)
    k.repeat(b, [T(*at) @ RX(angle) @ SC(s)], keep=False)


def mouse(k, eye=EMBER):
    """A clockwork mouse seen from the side, nose to the right; about 74 long with its tail, belly at -14."""
    k.ball((26, 42, 29), (0, -2, 0), 18, 11, mat=BRASS, bump=lambda d: 1 + 0.10 * max(0, d.z))
    k.lathe([(10.5, 0), (9.4, 7), (5.6, 16), (2.6, 21), (0, 22)], 18, M=T(0, 13, -1) @ RX(-100), mat=BRASS)
    k.ball(5.6, (0, 35, -5), 9, 6, mat=NIGHT)
    k.ball(5.0, (8, 22, 2), 9, 6, mat=eye)
    for x, y in ((7, 12), (-6, 15)):
        k.lathe([(9.4, -1.6), (10, 0), (9.4, 1.6), (6.4, 1.2), (0, 0.4)], 20, M=T(x, y, 14.5) @ RZ(14) @ RY(80), mat=STEEL)
    k.sweep(curve([(0, -21, -4), (0, -32, -8), (0, -39, 2), (0, -47, 8)], 14), [2.6, 2.2, 1.2], 7, mat=CORD)
    k.torus(14.6, 1.3, M=T(0, -2, 0) @ RX(90) @ SC(0.94, 1, 1), seg=26, sides=6, mat=IRON)
    cog(k, 8, 9, at=(12, -9, 1), mat=IRON, thick=3, hub=BRASS)
    for y in (-12, 9):
        k.lathe([(6, -2), (6, 2), (0, 2.4)], 14, M=T(9, y, -13) @ RY(90), mat=IRON)


def magnet(k, polemat=STEEL, body=IRON):
    """Horseshoe, open below, 60 high."""
    pts = [(-19.5, -22)] + [(19.5 * math.cos(math.radians(a)), 10 + 19.5 * math.sin(math.radians(a))) for a in range(180, -1, -12)] + [(19.5, -22)]
    k.sweep([(0, y, z) for y, z in pts], 8.0, 12, mat=body)
    for s in (-1, 1):
        k.lathe([(8.6, -8), (8.6, 5), (0, 5)], 16, (0, s * 19.5, -23), mat=polemat)
    k.box((12, 12, 9), (0, 0, 31), c=1.4, mat=BRASS)


def post(k):
    """The coil post, 74 high, on 0."""
    k.lathe([(14, 0), (15, 4), (8, 9), (0, 9)], 18, mat=IRON)
    k.lathe([(4.4, 8), (4.4, 50), (0, 50)], 12, mat=WOOD)
    for i in range(6):
        k.torus(7.6, 2.2, (0, 0, 15 + 6 * i), seg=18, sides=7, mat=BRASS)
    k.torus(9.4, 1.6, (0, 0, 51), seg=18, sides=5, mat=IRON)
    k.ball(19, (0, 0, 60), 14, 9, mat=VOLT)


def net(k, w=70, h=60, n=7, drape=9.0, mat=CORD, M=WHOLE):
    """Cords crossed at a slant, weights at the rim; hangs over what is behind it."""
    b = k.mark()

    def at(u, v):
        return Vector((14 - drape * 2.4 * ((u - 0.5) ** 2 + (v - 0.5) ** 2) * 2, (u - 0.5) * w * (1 - 0.22 * v), (v - 0.5) * h + 6 * math.sin(math.pi * u)))
    for i in range(n + 1):
        t = i / n
        k.sweep([at(t, j / 12) for j in range(13)], 1.25, 6, mat=mat)
        k.sweep([at(j / 12, t) for j in range(13)], 1.25, 6, mat=mat)
        k.ball(6, tuple(at(t, 0)), 9, 6, mat=BRASS)
    k.repeat(b, [M], keep=False)


def candle(k, h=40, r=12, lit=True, mat="IcWaxPale", drips=True, fl=0.5):
    """Stands on 0."""
    k.lathe([(0, 0), (r, 0), (r, h - 3), (r * 0.9, h), (r * 0.6, h - 1.4), (0, h - 2.6)], 22, mat=mat)
    if drips:
        for i, (a, l) in enumerate(((10, 0.55), (62, 0.3), (-50, 0.42), (115, 0.5), (-100, 0.3))):
            p = polar(r, a)
            k.sweep([(p[0] * 0.9, p[1] * 0.9, h - 1), (p[0], p[1], h - 5), (p[0] * 1.02, p[1] * 1.02, h - h * l)], [2.0, 2.2, 3.0], 8, mat=mat)
            k.ball(6.2, (p[0] * 1.0, p[1] * 1.0, h - h * l), 9, 6, mat=mat)
    k.sweep([(0, 0, h - 3), (0, 1, h + 5)], 1.4, 6, mat=NIGHT)
    if lit:
        placed(k, T(0, 1, h + 7 + 18 * fl) @ SC(fl), flame, WHOLE)


def cloud(k, rows, mat=SMOKE, x=-6):
    """Billows: each row is one heap of small round puffs."""
    for j, (y, z, r, s) in enumerate(rows):
        k.ball((r * 0.95, r * 1.0, r * 0.9), (x, y, z), 14, 9, mat=mat, sh=s)
        for i in range(5):
            a = 72 * i + 40 * j
            q = r * (0.42 + 0.07 * (i % 3))
            k.ball(q * 1.75, (x + r * 0.10 * (i % 3), y + q * 0.98 * math.cos(math.radians(a)), z + q * 0.86 * math.sin(math.radians(a))), 12, 8, mat=mat, sh=s * (0.94 + 0.05 * (i % 3)))


def waterwall(k, r, h, mat=BRINE, waves=9, z=0):
    k.sheet(lambda u, v: ((r + 1.6 * math.cos(u * math.tau * waves) + 5 * v ** 3) * math.cos(u * math.tau), (r + 1.6 * math.cos(u * math.tau * waves) + 5 * v ** 3) * math.sin(u * math.tau),
                          z + (h + 3.4 * math.cos(u * math.tau * waves + 1)) * v), 90, 9, t=3.2, wrap=True, mat=mat, sh=lambda p: 0.42 + 0.58 * smooth01((p.z - z) / h))


def lozenge(k):
    """The ground of every trait: an iron plate on its corner."""
    flat(k, [(0, 46), (46, 0), (0, -46), (-46, 0)], 5, at=(-5, 0, 0), c=1.4, mat=SILVER)
    flat(k, [(0, 40), (40, 0), (0, -40), (-40, 0)], 5, at=(-3, 0, 0), c=0.8, mat="IcInk")


PLATE = {"All": (0.030, 0.095, 0.105), "Wizard": (0.040, 0.075, 0.150), "Bellwarden": (0.095, 0.075, 0.040), "Harrier": (0.045, 0.085, 0.045),
         "Wickblade": (0.095, 0.035, 0.080), "Clockwright": (0.085, 0.060, 0.045)}
for _who, _tint in PLATE.items():
    kc.MATS["IcPlate" + _who] = (tuple(c * 1.35 for c in _tint), 0.30, 0.0, 0.0)


def badge(k, who):
    """The ground of every goal: eight-sided enamel in a brass rim with a loop to hang it by."""
    rim = [polar(48, 22.5 + 45 * i)[:2] for i in range(8)]
    flat(k, rim, 8, at=(-7, 0, 0), c=2.0, mat=BRASS)
    flat(k, [(x * 0.87, y * 0.87) for x, y in rim], 4, at=(-3.6, 0, 0), c=0.6, mat="IcPlate" + who)
    for i in range(8):
        k.rivet((-3, *polar(45.4, 22.5 + 45 * i)[:2]), (1, 0, 0), 1.9, mat=IRON)


# ---------------------------------------------------------------- Surfaces and pictures

def surface(name):
    """Better surfaces than the flat ones of the kit: worn edges on metal, grain, a light rim on what glows."""
    mat = bpy.data.materials.get(name)
    if mat:
        return mat
    tint, rough, metal, glow = kc.MATS[name]
    mat = bpy.data.materials.new(name)
    if mat.node_tree is None:
        mat.use_nodes = True
    tree = mat.node_tree
    tree.nodes.clear()
    new, link = tree.nodes.new, tree.links.new
    out, bsdf = new("ShaderNodeOutputMaterial"), new("ShaderNodeBsdfPrincipled")
    link(bsdf.outputs[0], out.inputs[0])
    col = new("ShaderNodeVertexColor")
    col.layer_name = "Col"
    split = new("ShaderNodeSeparateColor")
    link(col.outputs["Color"], split.inputs[0])

    def maths(op, a, b, clamp=False):
        n = new("ShaderNodeMath")
        n.operation, n.use_clamp = op, clamp
        for i, x in enumerate((a, b)):
            if isinstance(x, (int, float)):
                n.inputs[i].default_value = x
            else:
                link(x, n.inputs[i])
        return n.outputs[0]

    def scale(vec, by):
        n = new("ShaderNodeVectorMath")
        n.operation = "SCALE"
        if isinstance(vec, (tuple, list)):
            n.inputs[0].default_value = vec
        else:
            link(vec, n.inputs[0])
        if isinstance(by, (int, float)):
            n.inputs["Scale"].default_value = by
        else:
            link(by, n.inputs["Scale"])
        return n.outputs[0]

    def blend(fac, a, b):
        n = new("ShaderNodeMix")
        n.data_type = "RGBA"
        if isinstance(fac, (int, float)):
            n.inputs[0].default_value = fac
        else:
            link(fac, n.inputs[0])
        for i, x in ((6, a), (7, b)):
            if isinstance(x, (tuple, list)):
                n.inputs[i].default_value = (*x[:3], 1)
            else:
                link(x, n.inputs[i])
        return n.outputs[2]
    shade = split.outputs[0]
    where = new("ShaderNodeNewGeometry")
    if name in GLOWING:
        rim = new("ShaderNodeLayerWeight")
        rim.inputs[0].default_value = 0.42
        edge = blend(rim.outputs["Facing"], tuple(min(1, c * 0.92 + 0.05) for c in tint), tuple(c * 0.55 for c in tint))
        base = scale(edge, shade)
        link(scale(base, 0.55), bsdf.inputs["Base Color"])      # little of it answers the lamp, or the hue is lost in white
        link(base, bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value = min(glow, 0.72) * 1.02
        bsdf.inputs["Roughness"].default_value = 0.35
        bsdf.inputs["Coat Weight"].default_value = 0.2
        return mat
    soft = name in ("IcPuff", "IcSmokeBad", "PicSmoke")
    grain = new("ShaderNodeTexNoise")
    stretch = new("ShaderNodeVectorMath")
    stretch.operation = "MULTIPLY"
    link(where.outputs["Position"], stretch.inputs[0])
    wooden = name in (WOOD, "PicWood", "IcThatch")
    stretch.inputs[1].default_value = (0.5, 0.5, 0.07) if wooden else (0.16, 0.16, 0.16)
    link(stretch.outputs[0], grain.inputs["Vector"])
    grain.inputs["Scale"].default_value = 1.0
    grain.inputs["Detail"].default_value = 5.0
    spot = grain.outputs[0]
    worn = maths("SUBTRACT", 1.0, maths("DIVIDE", split.outputs[1], maths("MAXIMUM", shade, 0.02)), True)
    amount = 0.06 if soft else (0.30 if metal < 0.3 else 0.22)
    base = scale(tint, maths("ADD", maths("MULTIPLY", spot, 2 * amount), 1 - amount))
    base = blend(maths("MULTIPLY", worn, 0.55 if metal > 0.2 else 0.32), base, tuple(min(1, c * 1.55 + 0.09) for c in tint))
    base = scale(base, shade)
    link(base, bsdf.inputs["Base Color"])
    link(maths("ADD", maths("MULTIPLY", spot, 0.22), max(0.05, rough - 0.11)), bsdf.inputs["Roughness"])
    bsdf.inputs["Metallic"].default_value = metal
    if glow:
        link(base, bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value = glow
    bump = new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.0 if soft else (0.10 if rough < 0.45 else 0.30)
    bump.inputs["Distance"].default_value = 1.0
    link(spot, bump.inputs["Height"])
    link(bump.outputs[0], bsdf.inputs["Normal"])
    return mat


kc.preview_material = surface


def render(name, path, size=256, samples=48, threads=5):
    """One picture. Returns what is wrong with it."""
    fn, yaw, pitch, roll, _ = ICONS[name]
    kc.reset_scene()
    kit = Kit(name, BRASS)
    fn(kit)
    obj = kit.finish(rays=10)
    scene = kc.setup_render(size, size, samples, transparent=True, world=0.62)
    scene.render.threads = threads
    scene.cycles.use_denoising = True
    scene.cycles.denoiser = "OPENIMAGEDENOISE"
    scene.render.image_settings.compression = 60
    cam, right, up, away = kc.ortho_camera(yaw, pitch, 100)
    turn = Matrix.Rotation(math.radians(roll), 4, away)
    cam.rotation_quaternion = turn.to_quaternion() @ cam.rotation_quaternion
    right, up = turn.to_3x3() @ right, turn.to_3x3() @ up
    co = np.empty(len(obj.data.vertices) * 3, dtype=np.float32)
    obj.data.vertices.foreach_get("co", co)
    co = co.reshape(-1, 3)
    xs, ys = co @ np.array(right), co @ np.array(up)
    wide, high = float(np.ptp(xs)), float(np.ptp(ys))
    cam.data.ortho_scale = max(wide, high) * 1.07
    cam.location = right * float(xs.max() + xs.min()) / 2 + up * float(ys.max() + ys.min()) / 2 + away * 2000
    kc.add_sun(-(away * 0.85 + up * 1.0 - right * 0.8), 4.7, (1.0, 0.95, 0.86))         # the one light
    kc.add_sun(-(right * 1.0 + up * 0.45 - away * 0.55), 3.4, (0.55, 0.85, 1.0))        # its cold answer along the far edge
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    img = bpy.data.images.load(path)
    px = np.array(img.pixels[:], dtype=np.float32).reshape(size, size, 4)
    cover = float((px[..., 3] > 0.5).mean())
    lum = float((px[..., :3] @ np.array((0.21, 0.72, 0.07), dtype=np.float32))[px[..., 3] > 0.5].mean())
    bad = []
    if cover < 0.16:
        bad.append(f"thin, fills {cover:.2f}")
    if lum < 0.22:
        bad.append(f"dark, {lum:.2f}")
    if max(px[0, :, 3].max(), px[-1, :, 3].max(), px[:, 0, 3].max(), px[:, -1, 3].max()) > 0.05:
        bad.append("touches the edge")
    return dict(tris=len(obj.data.polygons), cover=round(cover, 3), light=round(lum, 3), shape=round(wide / max(1, high), 2), bad=bad)
