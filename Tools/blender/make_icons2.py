"""Pictures added in versions two and three: skills, gear, classes, keystones, side goals, stats, lenses, omens, tabs and contracts.

    blender --background --factory-startup --python-exit-code 7 -t 8 --python make_icons2.py -- [options]
  --out DIR      where the PNG files go (default Art/Export; package 9's importer takes every T_*.png there)
  --only NAMES   comma separated, with or without the T_ prefix
  --kind KINDS   comma separated: spell, item, class, keystone, bounty, stat, lens, omen, tab, contract, portrait (default all)
  --sheet FILE   also write a contact sheet

Emblems are drawn in the plane that faces the camera: +X looks at the viewer, +Y is right, +Z is up.
"""
import argparse
import math
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from mathutils import Matrix, Vector  # noqa: E402

import kit_common as kc  # noqa: E402
import kit_creatures as cr  # noqa: E402
import kit_icons as ki  # noqa: E402
from kit_common import RX, RY, RZ, SC, T, aim, arc_band, curve, lerp, polar, smooth01  # noqa: E402

# Icon colours. They carry their own names so that no change to the world's surfaces can alter an icon.
kc.MATS.update({
    "PicBrass": ((0.60, 0.40, 0.14), 0.36, 0.7, 0.0),
    "PicSteel": ((0.30, 0.34, 0.38), 0.34, 0.6, 0.0),
    "PicIron": ((0.085, 0.10, 0.12), 0.5, 0.3, 0.0),
    "PicLeather": ((0.19, 0.085, 0.045), 0.7, 0.0, 0.0),
    "PicOlive": ((0.13, 0.16, 0.075), 0.85, 0.0, 0.0),
    "PicCord": ((0.46, 0.36, 0.20), 0.8, 0.0, 0.0),
    "PicBone": ((0.62, 0.55, 0.42), 0.55, 0.0, 0.0),
    "PicWood": ((0.23, 0.12, 0.055), 0.65, 0.0, 0.0),
    "PicFur": ((0.17, 0.15, 0.14), 0.9, 0.0, 0.0),
    "PicStone": ((0.13, 0.155, 0.18), 0.8, 0.0, 0.0),
    "PicCoral": ((0.95, 0.20, 0.15), 0.4, 0.0, 0.35),
    "PicSmoke": ((0.42, 0.41, 0.43), 0.95, 0.0, 0.05),
    "PicNight": ((0.012, 0.015, 0.02), 0.9, 0.0, 0.0),
    "PicSkin": ((0.50, 0.29, 0.19), 0.6, 0.0, 0.0),
    "PicAuburn": ((0.40, 0.125, 0.035), 0.8, 0.0, 0.0),
    "PicRobe": ((0.075, 0.13, 0.17), 0.85, 0.0, 0.0),
    # The clothes of the five as their bodies wear them (make_people.py, people3.py): the same hues, brighter by one factor, because these pictures are small
    "PicWine": ((0.230, 0.030, 0.031), 0.85, 0.0, 0.0),          # Wizard, WINE
    "PicGilt": ((0.560, 0.330, 0.091), 0.7, 0.0, 0.0),           # Wizard, GOLD
    "PicMoss": ((0.095, 0.150, 0.068), 0.85, 0.0, 0.0),          # Harrier, MOSS
    "PicSoot": ((0.052, 0.046, 0.048), 0.75, 0.0, 0.0),          # Wickblade, hair
    "PicAsh": ((0.40, 0.38, 0.35), 0.8, 0.0, 0.0),               # Wickblade, the lock
    "PicSlate": ((0.090, 0.108, 0.138), 0.85, 0.0, 0.0),         # Wickblade, SLATE
    "PicScarf": ((0.560, 0.140, 0.033), 0.8, 0.0, 0.0),          # Wickblade, EMBER
    "PicBrown": ((0.330, 0.170, 0.100), 0.6, 0.0, 0.0),          # Clockwright, skin
    "PicCurl": ((0.215, 0.205, 0.20), 0.9, 0.0, 0.0),            # Clockwright, hair
    "PicCream": ((0.50, 0.43, 0.31), 0.85, 0.0, 0.0),            # Clockwright, CREAM
    "PicVest": ((0.028, 0.143, 0.152), 0.8, 0.0, 0.0),           # Clockwright, TEAL
    "PicLens": ((0.16, 0.75, 0.62), 0.2, 0.0, 0.25),             # Clockwright, lenses
})
BRASS, STEEL, IRON, LEATHER = "PicBrass", "PicSteel", "PicIron", "PicLeather"
FORCE, EMBER, BRINE, VOLT, AMBER = "IconForce", "IconEmber", "IconBrine", "IconVolt", "Amber"
FACE = RZ(90) @ RX(90)              # a shape drawn in XY turns to face the viewer: x goes right, y goes up


# ---------------------------------------------------------------- Shared parts

def flat(k, outline, thick=4.0, at=(0, 0, 0), c=1.0, M=None, **kw):
    """A cut-out that faces the viewer. outline is (right, up); at is (towards the viewer, right, up)."""
    k.plate(outline, thick, M=(M or Matrix.Identity(4)) @ T(*at) @ FACE, c=c, **kw)


def crescent(k, r, a0, a1, wide, mat, M=None, thick=4.0, at=(0, 0, 0), n=22, lean=1.0, sh=1.0):
    """A sickle that faces the viewer: thickest in the middle, pointed at both ends. Angles as on a clock face
    would be too clever: 0 is right, 90 is up."""
    outer = [polar(r, lerp(a0, a1, i / n))[:2] for i in range(n + 1)]
    inner = [polar(r - wide * math.sin(math.pi * (i / n) ** lean), lerp(a0, a1, i / n))[:2] for i in range(1, n)]
    # The middle strip is built from quads, because a long thin outline triangulates badly.
    base = (M or Matrix.Identity(4)) @ T(*at) @ FACE
    verts, faces = [], []
    rows = []
    for i in range(n + 1):
        o = outer[i]
        q = outer[i] if i in (0, n) else inner[i - 1]
        rows.append(len(verts))
        t = thick * (0.25 + 0.75 * math.sin(math.pi * i / n)) / 2
        verts += [(o[0], o[1], 0), ((o[0] + q[0]) / 2, (o[1] + q[1]) / 2, t), (q[0], q[1], 0), ((o[0] + q[0]) / 2, (o[1] + q[1]) / 2, -t)]
    for a, b in zip(rows, rows[1:]):
        for j in range(4):
            faces.append((a + j, a + (j + 1) % 4, b + (j + 1) % 4, b + j))
    k.put(verts, faces, mat=mat, M=base, ang=40, sh=sh)


def halo(k, r, wide, thick=3.0, at=(0, 0, 0), mat=BRASS, seg=48, **kw):
    kw.setdefault("c", 0.6)
    k.ring(r, wide, thick, M=T(*at) @ RY(90), seg=seg, mat=mat, **kw)


def rod(k, a, b, r, mat, seg=8, **kw):
    k.sweep([a, b], r, seg, mat=mat, **kw)


def clapper(k, haft=IRON):
    """The Bellwarden's weapon, upright: a bell's tongue on a long haft."""
    k.lathe([(0, -52), (3.4, -51), (4.4, -48), (3.0, -44), (2.4, -41)], 10, mat=BRASS)
    k.lathe([(2.5, -42), (2.8, -20), (2.5, 0), (2.8, 10)], 10, mat=haft)
    for i in range(7):
        k.torus(2.8, 0.7, (0, 0, -37 + 3.6 * i), seg=10, sides=4, mat="PicCord", sh=0.9)
    k.lathe([(3, 6), (5, 8), (5, 11), (3.6, 13)], 12, mat=BRASS)
    k.lathe([(3.6, 12), (5.2, 17), (9.0, 25), (13.5, 34), (15, 41), (13.6, 47), (8, 51), (3, 52), (0, 52)], 20, mat=BRASS)
    k.lathe([(14.4, 36.5), (16.4, 38), (16.4, 42.5), (14.6, 44)], 20, mat=IRON)
    for i in range(8):
        a = 45 * i + 10
        k.rivet(polar(16.2, a, 40.2), polar(1, a), 1.5, mat=BRASS)
    k.lathe([(5.4, 17), (6.8, 18.6), (6.8, 20.4), (6.6, 21)], 14, mat=IRON)


def bell(k, mat=BRASS, tongue=True):
    k.lathe([(0, 24), (5, 23.6), (9.6, 21), (12, 15), (13, 6), (14.8, -5), (18, -13), (23, -18), (23.4, -20.4), (21, -20.6),
             (16, -16), (12, -8), (0, -6)], 28, mat=mat)
    for r, z in ((13.3, 5), (14.2, -1), (20.2, -14.6)):
        k.torus(r, 0.75, (0, 0, z), seg=28, sides=5, mat=mat, sh=0.75)
    k.torus(4.4, 1.5, M=T(0, 0, 27) @ RY(90), seg=14, sides=6, mat=mat)
    k.lathe([(3.6, 22), (3.6, 25), (0, 26)], 10, mat=IRON)
    if tongue:
        k.sweep([(0, 0, -6), (0, 0, -19)], 1.6, 6, mat=IRON)
        k.ball(8, (0, 0, -22), 12, 8, mat=IRON)


def anchor(k, mat=BRASS):
    k.sweep([(0, 0, -22), (0, 0, 20)], [3.8, 3.0, 2.6], 8, mat=mat)
    k.torus(5.6, 1.6, M=T(0, 0, 26) @ RY(90), seg=18, sides=6, mat=mat)
    k.sweep([(0, -14, 14), (0, 14, 14)], 2.0, 8, mat=IRON)
    for s in (-1, 1):
        k.ball(5.4, (0, s * 14.6, 14), 9, 6, mat=mat)
        k.sweep(curve([(0, 0, -25), (0, s * 11, -22.5), (0, s * 20, -13), (0, s * 24, -3)], 10), [4.2, 3.8, 3.2, 2.2], 8, mat=mat)
        flat(k, [(s * 31, -8), (s * 25.5, 7), (s * 15.5, -5)], 5, c=1.2, mat=mat)
    k.lathe([(0, -30), (3.4, -27), (4.4, -22), (3.6, -18)], 8, mat=mat)


def links(k, pts, mat=BRASS, r=2.3):
    pts = [Vector(p) for p in pts]
    for i, (a, b) in enumerate(zip(pts, pts[1:])):
        k.torus(r, r * 0.32, M=aim(b - a, (a + b) / 2) @ RZ(90 * (i % 2)) @ RX(90) @ SC(0.72, 1.25, 1), seg=12, sides=5, mat=mat)


def bolt(k, M, head=STEEL, shaft="PicWood", long=30.0):
    """A barbed bolt that flies along +X of M."""
    b = k.mark()
    k.sweep([(-long, 0, 0), (12, 0, 0)], 1.25, 7, mat=shaft)
    k.put([(30, 0, 0), (12, 4.6, 0), (12, 0, 2.0), (12, -4.6, 0), (12, 0, -2.0), (9, 7.6, 0), (9, -7.6, 0), (14, 0, 0)],
          [(0, 1, 2), (0, 2, 3), (0, 3, 4), (0, 4, 1), (1, 5, 2), (1, 4, 5), (3, 2, 6), (3, 6, 4), (2, 5, 4), (2, 4, 6)], mat=head, ang=10)
    k.lathe([(2.2, 0), (2.4, 2), (1.6, 5)], 8, M=T(8, 0, 0) @ RY(90), mat=BRASS)
    for a in (0, 90, 180, 270):
        k.plate([(-long, 0.8), (-long + 11, 0.8), (-long + 7, 4.6), (-long - 4, 5.4)], 0.8, M=RX(a), c=0, mat=EMBER if head == EMBER else "PicBone")
    k.repeat(b, [M], keep=False)


def across(angle, at=(0, 0, 0), size=1.0):
    """Frame for things that point along +X: lies in the picture plane, 0 is right, 90 is up."""
    return T(*at) @ RX(angle) @ RZ(90) @ SC(size)


def hound_outline(s=1.0):
    pts = [(-20, -24), (-23, -8), (-21, 6), (-17, 13), (-20, 25), (-14, 31), (-6, 20), (2, 17.5), (8, 12), (18, 8.5), (27, 5.5), (30, 1.5), (28.5, -2.5),
           (22, -4), (17, -5), (25, -8.5), (23, -11.5), (12, -11), (4, -11.5), (-1, -16), (-2, -24)]
    return [(x * s, y * s) for x, y in pts]


def hound(k, mat="PicFur", eye=AMBER):
    """Head of the hound in profile, looking right, with a brass collar."""
    pts = hound_outline()
    flat(k, pts, 9, c=2.4, mat=mat)
    flat(k, [(-18, 12), (-20.5, 27), (-13.5, 34), (-7, 20), (-9, 9)], 5, at=(5.5, 0, 0), c=1.4, mat=mat, sh=0.72)                 # near ear
    flat(k, [(-6, 18), (3, 16), (14, 8), (6, 2), (-8, 2)], 3, at=(4.6, 0, 0), c=1.2, mat=mat, sh=1.25)                            # brow and cheek
    k.ball((4, 5.6, 4.4), (5.6, 5.4, 9.4), 10, 6, mat=eye)
    k.ball((7, 5, 4.6), (0, 29, 3.6), 10, 6, mat="PicNight")
    for x, z in ((21.5, -4.6), (17, -5.4)):
        flat(k, [(x - 1.6, z + 1), (x + 1.6, z + 1), (x, z - 5.2)], 3, at=(3.2, 0, 0), c=0.4, mat="PicBone")
    flat(k, [(-23.5, -12), (-1.5, -20), (-2.5, -27), (-24, -20)], 13, c=1.6, mat=BRASS)
    for i in range(3):
        k.rivet((6.6, -19.6 + 7.4 * i, -17.4 - 2.4 * i), (1, 0, 0), 1.9, mat=IRON)


def gull(k, M, mat="PicSteel"):
    """A clockwork gull seen from below and in front, wings raised."""
    b = k.mark()
    k.sweep(curve([(-20, 0, 1), (-8, 0, 0), (6, 0, 2), (14, 0, 5)], 9), [1.0, 4.2, 5.0, 3.0], 10, mat="PicBone")
    k.ball((9, 7, 7), (16, 0, 6.4), 10, 7, mat="PicBone")
    k.sweep([(19, 0, 6.4), (26, 0, 4.6)], [2.0, 0.6], 6, mat=EMBER)
    for s in (-1, 1):
        k.ball(1.9, (18.4, s * 2.8, 8), 6, 4, mat=AMBER)
        k.sheet(lambda u, v, s=s: (8 - 13 * u - 9 * v * v + 6 * v * (1 - u), s * (3 + 40 * v), 3 + 20 * math.sin(v * 1.9) - 8 * v * v - 1.5 * u), 4, 9, t=1.4, mat=mat)
        for v in (0.25, 0.5, 0.75):
            k.sweep([(7 - 9 * v * v + 6 * v, s * (3 + 40 * v), 4.4 + 20 * math.sin(v * 1.9) - 8 * v * v),
                     (-5 - 9 * v * v, s * (3 + 40 * v), 3 + 20 * math.sin(v * 1.9) - 8 * v * v)], 0.7, 5, mat=BRASS)
    k.plate([(-18, 0), (-30, 8), (-27, 0), (-30, -8)], 1.4, mat=mat)
    k.repeat(b, [M], keep=False)


def flame(k, M, mat=EMBER, tall=1.0, core=True):
    b = k.mark()
    k.lathe([(0, -20), (7, -18), (12, -10), (12.4, -2), (9, 9), (4.6, 20), (1.6, 28), (0, 34)], 16, mat=mat, ang=80,
            warp=lambda p: (p.x * 0.72, p.y + 5.0 * math.sin((p.z + 20) / 15.0) * smooth01((p.z + 16) / 30), p.z * tall))
    for s, h in ((-1, 0.62), (1, 0.5)):
        k.lathe([(0, -18), (4.6, -15), (6, -8), (4, 2), (1.2, 12), (0, 17)], 12, mat=mat, ang=80, sh=0.85,
                warp=lambda p, s=s, h=h: (p.x * 0.8 - 2, p.y + s * (10 + 0.13 * (p.z + 18)), (p.z + 18) * h * 1.5 - 18))
    if core:
        k.lathe([(0, -17), (5, -14), (6.4, -8), (3.4, 2), (0, 11)], 12, M=T(8, 0, 0), mat=AMBER, ang=80, warp=lambda p: (p.x, p.y, p.z))
    k.repeat(b, [M], keep=False)


def drop(k, M, mat=BRINE):
    k.lathe([(0, -16), (7, -14.6), (11.4, -9), (12.4, -2), (9.6, 7), (4.6, 17), (1.4, 25), (0, 29)], 20, M=M, mat=mat, ang=80)


def shards(k, points, mat, r=4.0):
    """Spikes along lines: (from, to) pairs."""
    for a, b in points:
        k.sweep([a, tuple(Vector(a).lerp(Vector(b), 0.4)), b], [r * 0.6, r, 0.3], 5, mat=mat, ang=18)


def zigzag(k, pts, mat, r=2.6):
    k.sweep(pts, [r * 0.7, r, r * 0.8, r * 0.35], 6, mat=mat, ang=20)


def coil(k, r, mat, turns=5, M=None, t=1.2, wide=8.0):
    pts = []
    for i in range(turns * 16 + 1):
        a = math.tau * i / 16
        pts.append((r * math.cos(a), r * math.sin(a), lerp(-wide / 2, wide / 2, i / (turns * 16))))
    k.sweep(pts, t, 6, mat=mat, M=M)


def medal(k, inner=False):
    """The frame of every keystone: a toothed ring with four pins, so they read as one family."""
    halo(k, 40, 5.4, 7, c=1.4)
    for i in range(24):
        k.box((5, 4.4, 4), M=RX(15 * i) @ T(0, 0, 41), c=0.8, mat=BRASS, taper=(0.8, 0.8))
    halo(k, 35.4, 1.4, 4.4, mat=IRON)
    k.lathe([(0, -3), (35, -3), (35, -1.4), (0, -1.4)], 40, M=RY(90), mat="PicNight")
    for a in (45, 135, 225, 315):
        k.lathe([(4.4, 0), (4.4, 5), (2.6, 7), (0, 7.4)], 10, M=RX(a) @ T(0, 0, 37.4) @ RY(90), mat=BRASS)
    if inner:
        halo(k, 29, 1.2, 2, mat=BRASS, sh=0.8)


# ---------------------------------------------------------------- Skills of the Bellwarden

def MaulSwing(k):
    b = k.mark()
    clapper(k)
    k.repeat(b, [T(4, 6, -4) @ RX(-38)], keep=False)
    crescent(k, 52, 62, 196, 17, FORCE, at=(-6, 2, -8), thick=7)
    crescent(k, 39, 84, 178, 7, FORCE, at=(-9, 2, -8), thick=4, sh=0.65)
    shards(k, [((6, 36, 40), (8, 50, 52)), ((6, 40, 30), (8, 57, 32)), ((6, 26, 45), (8, 32, 60))], FORCE, 3.0)


def AnchorToss(k):
    b = k.mark()
    anchor(k)
    k.repeat(b, [T(0, 12, 12) @ RX(136) @ SC(1.05)], keep=False)
    links(k, curve([(0, -7, -9), (3, -18, -14), (0, -26, -28), (0, -40, -30), (0, -47, -44)], 13), r=3.4)
    crescent(k, 40, -58, 24, 7, BRINE, at=(-8, 6, 6))
    crescent(k, 34, 66, 144, 6, BRINE, at=(-8, 6, 6))


def BellSlam(k):
    b = k.mark()
    bell(k, tongue=False)
    k.repeat(b, [T(0, 0, 14) @ SC(1.15)], keep=False)
    for r, w, s in ((34, 4.6, 1.0), (47, 3.4, 0.75)):
        k.ring(r, w, 3, (0, 0, -10 - (r - 34) * 0.1), seg=48, mat=FORCE, sh=s)
    for i in range(10):
        a = 36 * i + 8
        p, q = Vector(polar(37, a, -8)), Vector(polar(51, a, 2 if i % 2 else 7))
        k.sweep([p, q], [2.6, 0.3], 5, mat=FORCE, ang=20)


def BreakerCharge(k):
    b = k.mark()
    ki.DiversCowl(k)
    k.repeat(b, [T(0, 20, 2) @ RX(-16) @ RZ(74) @ T(0, 0, -20) @ SC(1.0)], keep=False)
    for i, (y, s) in enumerate(((-8, 1.0), (-24, 0.8), (-39, 0.6))):
        h = 25 - i * 4
        flat(k, [(y, h), (y + 8, h), (y + 22, 0), (y + 8, -h), (y, -h), (y + 13, 0)], 5, at=(-10, 0, 0), c=1.2, mat=FORCE, sh=s)


def BrassGuard(k):
    k.lathe([(0, -4), (30, -3), (33, 0), (31, 3.5), (24, 6), (0, 11)], 44, M=RY(90), mat=BRASS)
    halo(k, 34, 4, 7, mat=IRON, c=1)
    for i in range(12):
        k.rivet((3.6, *polar(31.6, 30 * i)[:2]), (1, 0, 0), 2.0)
    k.lathe([(9, 9), (11, 11), (8, 16), (0, 19)], 24, M=RY(90), mat=IRON)
    k.lathe([(5.4, 17), (4, 20), (0, 21)], 16, M=RY(90), mat=FORCE)
    for a in range(0, 360, 90):
        flat(k, [(-3.4, 12), (3.4, 12), (2.2, 27), (-2.2, 27)], 4, c=1, M=RX(a + 45) @ T(8.4, 0, 0), mat=IRON)
    for a in (18, 108, 198, 288):
        crescent(k, 46, a, a + 54, 6, FORCE)


def Riptide(k):
    for i in range(3):
        m = RX(120 * i)
        crescent(k, 44, 12, 168, 20, BRINE, M=m, thick=9, lean=0.62, at=(0, 0, 0))
        crescent(k, 27, -10, 96, 8, FORCE, M=m, thick=6, lean=0.7, at=(4, 0, 0), sh=0.85)
    b = k.mark()
    clapper(k)
    k.repeat(b, [T(9, 0, 0) @ RX(-46) @ SC(0.62) @ T(0, 0, -6)], keep=False)


def DeepToll(k):
    b = k.mark()
    bell(k)
    k.repeat(b, [RX(10) @ SC(1.1)], keep=False)
    for s in (0, 180):
        for r, w, c in ((37, 5.6, 1.0), (49, 4.6, 0.75)):
            crescent(k, r, s - 44, s + 44, w, VOLT, at=(-3, 0, -2), sh=c)


def FaultLine(k):
    # Two slabs of floor torn apart along a glowing seam that runs away from the viewer.
    crack = [(-2, -46), (7, -32), (-6, -18), (5, -4), (-4, 10), (6, 24), (0, 42)]
    left = [(x - 5 - 2.5 * (i % 2), y) for i, (x, y) in enumerate(crack)] + [(-22, 40), (-34, 26), (-31, 8), (-40, -12), (-33, -34), (-20, -47)]
    right = [(x + 5 + 2.5 * ((i + 1) % 2), y) for i, (x, y) in enumerate(crack)] + [(20, 41), (33, 25), (30, 4), (39, -14), (34, -36), (22, -46)]
    for pts, tilt in ((left, -9), (right, 9)):
        k.plate(pts, 9, M=RX(tilt) @ RZ(90), c=1.8, mat="PicStone")
    k.sweep([(-y, x, -2) for x, y in crack], [5, 8, 8, 8, 8, 7, 4], 6, mat=EMBER, ang=20)
    shards(k, [((38, 0, 0), (44, -4, 20)), ((26, -4, 0), (28, 8, 33)), ((8, 2, 0), (8, -9, 44)), ((-8, 0, 0), (-10, 9, 40)), ((-24, -2, 0), (-28, -7, 32)), ((-38, 0, 0), (-44, 3, 22))], EMBER, 6.4)


# ---------------------------------------------------------------- Skills of the Harrier

def BarbShot(k):
    bolt(k, across(42, (0, 4, 3), 1.0) @ SC(1.35, 2.3, 2.3), head=FORCE)
    for d in (-14, 14):
        a = math.radians(40)
        o = Vector((-4, -d * math.sin(a), d * math.cos(a)))
        along = Vector((0, math.cos(a), math.sin(a)))
        k.sweep([o - along * 6, o - along * 34], [2.8, 0.3], 6, mat=FORCE, sh=0.8)


def FanVolley(k):
    for a in (-52, -26, 0, 26, 52):
        bolt(k, T(-abs(a) * 0.12, 0, -30) @ RX(90 + a) @ RZ(90) @ T(40, 0, 0) @ SC(1.0, 1.7, 1.7), head=FORCE, long=16)
    crescent(k, 21, 18, 162, 6, BRASS, at=(4, 0, -30))


def ReelSnare(k):
    k.ring(36, 6, 5, seg=44, c=1.4, mat=IRON)
    for i in range(14):
        a = 360 / 14 * i
        k.put([(33, -4.2, 2), (33, 4.2, 2), (38, 0, 2), (27, 0, 19)], [(0, 1, 3), (1, 2, 3), (2, 0, 3), (1, 0, 2)], M=RZ(a), mat=STEEL, ang=10)
    coil(k, 17, "PicCord", 4, t=2.1, wide=11, M=T(0, 0, 1))
    k.lathe([(12, -5), (12, 5), (9, 8), (0, 9)], 20, mat=BRASS)
    k.lathe([(6.4, 8), (5.4, 11.4), (0, 12.6)], 14, mat=BRINE)
    k.sweep(curve([(17, 0, 5), (30, -12, 5), (44, -10, 0), (52, -26, -2)], 12), 1.7, 6, mat="PicCord")
    k.ring(27, 2.2, 2, (0, 0, 0), seg=40, mat=BRINE)


def HoundCall(k):
    hound(k)
    for r, w, s in ((14, 3.6, 1.0), (22, 3.8, 0.85), (30, 3.8, 0.65)):
        crescent(k, r, -34, 34, w, FORCE, at=(-1, 26, -2), sh=s)


def SmokeLamp(k):
    for (y, z, r), s in zip(((-28, -12, 27), (27, -14, 29), (-17, -26, 25), (15, -28, 26), (-33, 9, 19), (34, 9, 18), (-22, 25, 15), (24, 26, 14)),
                            (0.9, 0.8, 1.1, 1.0, 0.75, 0.7, 0.6, 0.55)):
        k.ball((r * 1.1, r * 1.25, r), (-9 if z > 0 else 3, y * 0.82, z), 16, 11, mat="PicSmoke", bump=lambda d: 1 + 0.13 * kc.wob(d, 0.35, 4), sh=s)
    b = k.mark()
    cr.lantern(k, 0, 52, 17)
    k.repeat(b, [T(8, 0, 33)], keep=False)


def PinningHarpoon(k):
    k.sweep([(0, 0, 44), (0, 0, -14)], 2.4, 9, mat="PicWood")
    k.torus(5, 1.5, M=T(0, 0, 47) @ RY(90), seg=14, sides=6, mat=BRASS)
    for z in (30, 2, -12):
        k.lathe([(2.6, -2.4), (4.2, 0), (2.6, 2.4)], 10, (0, 0, z), mat=BRASS)
    flat(k, [(0, -44), (5.4, -22), (13, -12), (9, -13), (4.4, -15.5), (3, -10), (-3, -10), (-4.4, -15.5), (-9, -13), (-13, -12), (-5.4, -22)], 6, c=1.8, mat=STEEL)
    k.ring(24, 3.4, 3, (0, 0, -34), seg=40, mat=VOLT, M=T(0, 0, 0))
    for s in (-1, 1):
        zigzag(k, [(5, s * 8, -28), (6, s * 17, -14), (4, s * 13, -6), (6, s * 26, 10)], VOLT, 2.6)
        zigzag(k, [(9, s * 14, -34), (8, s * 25, -29), (8, s * 28, -36), (6, s * 41, -26)], VOLT, 2.4)


def GullFlock(k):
    gull(k, T(8, -6, -8) @ RZ(52) @ RX(-10) @ RY(-14) @ SC(1.05))
    gull(k, T(-14, 27, 25) @ RZ(48) @ RX(12) @ SC(0.55), "PicSteel")
    gull(k, T(-14, -28, 32) @ RZ(56) @ RX(-16) @ SC(0.46), "PicSteel")


def BarbRain(k):
    for y, z, s in ((-27, 6, 0.86), (-8, -6, 1.0), (12, 10, 0.92), (29, -2, 0.8)):
        bolt(k, across(-72, (0, y, z), s), head=EMBER, long=30)
        k.sweep([(-3, y - 7.6 * s, z + 23 * s), (-3, y - 14 * s, z + 48 * s)], [2.4, 0.3], 6, mat=EMBER, sh=0.8)
    k.ring(43, 3.6, 3, (0, 0, -38), seg=48, mat=EMBER)
    k.ring(27, 2.2, 3, (0, 0, -38), seg=48, mat=EMBER, sh=0.75)


# ---------------------------------------------------------------- Gear

def ClapperMaul(k):
    b = k.mark()
    clapper(k)
    k.warp(b, lambda p: (p.x * 1.12, p.y * 1.12, p.z if p.z > 6 else 6 + (p.z - 6) * 0.72))


def AnchorHook(k):
    k.sweep([(0, 0, -46), (0, 0, 30)], [2.6, 2.8, 2.4], 9, mat="PicWood")
    for i in range(6):
        k.torus(3.0, 0.75, (0, 0, -40 + 3.8 * i), seg=10, sides=4, mat="PicCord")
    k.lathe([(0, -50), (4, -48), (4, -45), (2.6, -43)], 10, mat=BRASS)
    k.lathe([(3, 14), (5, 16), (5, 32), (3.4, 36), (0, 37)], 12, mat=IRON)
    k.sweep(curve([(0, 1, 26), (0, 17, 34), (0, 29, 26), (0, 32, 10), (0, 26, -2)], 16), [4.6, 5.0, 4.4, 3.2, 1.6], 10, mat=STEEL)
    flat(k, [(33, -2), (20, 6), (22, -14)], 5, c=1.3, mat=STEEL)
    k.sweep([(0, -2, 26), (0, -17, 26)], [3.6, 1.2], 8, mat=STEEL)
    links(k, curve([(0, 0, 36), (0, -9, 41), (0, -17, 34), (0, -15, 22)], 9), r=2.3)


def BellHammer(k):
    k.sweep([(0, 0, -48), (0, 0, 26)], [2.6, 2.6, 3.0], 9, mat=IRON)
    for i in range(7):
        k.torus(2.9, 0.75, (0, 0, -42 + 3.4 * i), seg=10, sides=4, mat="PicLeather")
    k.lathe([(0, -52), (4, -50), (4, -47), (2.6, -45)], 10, mat=BRASS)
    b = k.mark()
    bell(k, tongue=False)
    k.repeat(b, [T(0, 9, 27) @ RX(90) @ SC(0.92)], keep=False)
    k.lathe([(7, 0), (9.6, 3), (9.6, 10), (6, 13), (0, 14)], 14, M=T(0, -9, 27) @ RX(90), mat=IRON)
    k.lathe([(3.4, 20), (5.6, 22), (5.6, 32), (3, 36), (0, 38)], 12, mat=IRON)


def TowerPlate(k):
    def slab(u, v):
        y = (u - 0.5) * 46 * (1 - 0.16 * smooth01((v - 0.72) / 0.28) - 0.10 * smooth01((0.2 - v) / 0.2))
        z = lerp(-44, 44, v) + (5 * (1 - (2 * u - 1) ** 2) * (1 if v > 0.5 else -1) * abs(2 * v - 1) ** 4)
        return (8 * (1 - (2 * u - 1) ** 2), y, z)
    k.sheet(slab, 16, 16, t=3.6, mat=BRASS)
    for v in (0.04, 0.33, 0.67, 0.96):
        k.sweep([Vector(slab(u / 12, v)) + Vector((2.4, 0, 0)) for u in range(13)], 2.0, 6, mat=IRON)
        for u in (0.08, 0.36, 0.64, 0.92):
            k.rivet(Vector(slab(u, v)) + Vector((4.0, 0, 0)), (1, (u - 0.5), 0), 1.7)
    for u in (0.02, 0.98):
        k.sweep([Vector(slab(u, v / 14)) + Vector((1.4, 0, 0)) for v in range(15)], 2.1, 6, mat=IRON)
    m = T(9.6, 0, 21) @ RY(90)
    k.ring(9.4, 2.6, 4, M=m, seg=24, c=0.8, mat=IRON)
    k.lathe([(7.4, 0), (4, 2), (0, 2.6)], 18, M=m, mat=AMBER, sh=0.8)
    k.sweep([(10.6, -4, -8), (10.6, 0, 6), (10.6, 4, -8)], 1.2, 5, mat=IRON)


def BrassBuckler(k):
    k.lathe([(0, -3), (27, -2), (30, 1), (27, 4), (17, 7), (0, 10)], 40, M=RY(90), mat=BRASS)
    halo(k, 30, 4, 6, mat=IRON, c=1)
    halo(k, 18.6, 2, 3, at=(7.4, 0, 0), mat=IRON)
    k.lathe([(9.4, 7), (10, 12), (6, 18), (2.4, 24), (0, 27)], 20, M=RY(90), mat=STEEL)
    for i in range(8):
        a = 45 * i
        k.sweep([(7, *polar(11, a)[:2]), (3.6, *polar(26, a)[:2])], [1.6, 1.0], 6, mat=IRON)
        k.rivet((4.4, *polar(27.6, a + 22.5)[:2]), (1, 0, 0), 1.9)


def bow(k, grip="PicLeather", limb="PicWood"):
    for s in (-1, 1):
        k.sweep(curve([(0, 0, s * 6), (0, 6, s * 18), (0, 3, s * 32), (0, -9, s * 41), (0, -8, s * 47)], 16), [5.0, 5.0, 4.2, 3.0, 2.2], 8, mat=limb, flat=0.8)
        for z, y in ((14, 4.4), (27, 5.2)):
            k.torus(5.0, 1.3, M=T(0, y, s * z) @ RX(-s * 6), seg=12, sides=4, mat=BRASS)
        k.lathe([(1.4, 0), (2.2, 2), (0, 6)], 8, M=T(0, -8.4, s * 45) @ RX(0 if s > 0 else 180), mat="PicBone")
        k.sweep([(0, -8, s * 44), (0, -19, 0)], 0.9, 5, mat="PicBone")
    k.lathe([(4.6, -9), (5.6, 0), (4.6, 9)], 12, mat=grip)


def ReelBow(k):
    bow(k)
    m = T(7, 6, 0) @ RY(90)
    k.gear(14, 14, 3.8, M=m, mat=BRASS, hole=0.32, spokes=5)
    k.lathe([(6.4, -3), (6.4, 3)], 16, M=m, mat="PicCord")
    k.lathe([(2.6, 1), (2.6, 4.6), (0, 5.4)], 10, M=m, mat=AMBER)
    k.sweep([(11, 6, 0), (12.4, 17, -5)], 1.3, 6, mat=IRON)
    k.ball(4.4, (12.6, 17.6, -5.4), 9, 6, mat="PicWood")


def HarpoonGun(k):
    b = k.mark()
    # Along Y: muzzle to the right.
    k.sweep([(0, -20, 0), (0, 24, 0)], [6, 5.6, 5.0], 14, mat=BRASS)
    for y in (-14, 2, 20):
        k.torus(6.0, 1.3, M=T(0, y, 0) @ RX(90), seg=18, sides=5, mat=IRON)
    k.sweep([(0, 20, 0), (0, 46, 0)], 1.7, 7, mat=STEEL)
    flat(k, [(62, 0), (46, 5), (40, 11), (42, 3), (42, -3), (40, -11), (46, -5)], 4, c=1.2, mat=STEEL)
    k.sweep(curve([(0, -18, -1), (0, -30, -5), (0, -42, -14), (0, -50, -20)], 9), [5, 4.4, 5.6, 6.4], 10, mat="PicWood", flat=0.6)
    k.sweep(curve([(0, -14, -5), (0, -17, -15), (0, -21, -22)], 6), [3.4, 3.2, 3.4], 8, mat="PicWood")
    k.torus(5.4, 1.0, M=T(0, -7, -8.6) @ RY(90), seg=14, sides=5, mat=IRON)
    coil(k, 8.4, "PicCord", 4, M=T(0, 11, -12) @ RY(90), t=1.5, wide=8)
    k.lathe([(4.4, -6), (4.4, 6)], 12, M=T(0, 11, -12) @ RY(90), mat=IRON)
    k.sweep(curve([(0, 17, -9), (0, 28, -10), (0, 34, -2)], 7), 0.9, 5, mat="PicCord")
    k.ball(8, (0, -20, 5), 10, 7, mat=AMBER)
    k.repeat(b, [SC(1, 1, 1.15)], keep=False)


def TwinCrossbow(k):
    k.box((8, 62, 7), (0, -2, 0), c=1.6, mat="PicWood")
    k.sweep(curve([(0, -28, -1), (0, -40, -7), (0, -48, -14)], 6), [4.4, 5, 6.4], 9, mat="PicWood", flat=0.6)
    k.sweep(curve([(0, -14, -3), (0, -17, -14), (0, -20, -20)], 6), [3.2, 3.0, 3.2], 8, mat=LEATHER)
    for y, h, back in ((20, 30, 20), (8, 23, -2)):
        for s in (-1, 1):
            k.sweep(curve([(s * 2, y, 3), (s * 14, y + 3, 4), (s * (h - 6), y - 2, 4), (s * h, y - 10, 4)], 10), [2.8, 2.6, 1.8, 1.2], 7, mat=STEEL)
            k.sweep([(s * h, y - 10, 4), (0, back - 18, 5)], 0.6, 5, mat="PicBone")
    for z in (4.6,):
        bolt(k, T(0, 14, z) @ RZ(90) @ SC(0.9), head=STEEL, long=20)
    k.box((9.4, 5, 8.4), (0, 27, 0), c=1.2, mat=BRASS)
    k.box((9.4, 5, 8.4), (0, -8, 0), c=1.2, mat=BRASS)


def BarbQuiver(k):
    b = k.mark()
    k.lathe([(0, -40), (7, -39), (9.4, -34), (11.4, 0), (13, 20), (13.6, 22), (12, 22), (0, 16)], 20, mat=LEATHER, warp=lambda p: (p.x * 0.7, p.y, p.z))
    for z, r in ((-33, 9.9), (-6, 11.6), (19, 13.4)):
        k.lathe([(r, -2.4), (r + 1.4, -1.4), (r + 1.4, 1.4), (r, 2.4)], 20, (0, 0, z), mat=BRASS, warp=lambda p: (p.x * 0.72, p.y, p.z))
    for i, (x, y, h) in enumerate(((3, -7, 40), (-3, -3, 45), (3, 1, 42), (-2, 5, 46), (3, 8, 38))):
        k.sweep([(x, y * 0.7, 10), (x, y * 1.2, h)], 1.1, 6, mat="PicWood")
        for a in (0, 60, 120):
            k.box((0.8, 6.4, 13), M=T(x, y * 1.14, h - 6) @ RZ(a), c=0, mat=(EMBER if i == 3 else "PicBone"), taper=(1, 0.5))
    k.sweep(curve([(4, 13, 18), (6, 24, 8), (6, 22, -14), (3, 11, -31)], 12), 1.9, 6, mat=LEATHER, flat=0.45)
    k.box((3, 7, 7), (7, 22.6, -4), c=0.9, mat=BRASS)
    k.repeat(b, [RX(16)], keep=False)


def HuntersHorn(k):
    path = curve([(0, -34, 16), (0, -28, -4), (0, -10, -17), (0, 12, -14), (0, 27, 4), (0, 31, 22)], 26)
    k.sweep(path, [1.6, 3.0, 5.0, 7.4, 9.6, 12.4], 14, mat="PicBone")
    k.lathe([(12, -1), (15, 1), (15.6, 4), (13, 5), (9, 1), (0, -3)], 20, M=aim(path[-1] - path[-2], path[-1]), mat=BRASS)
    for i, r in ((5, 3.8), (11, 6.0), (18, 9.0)):
        k.torus(r, 1.5, M=aim(path[i + 1] - path[i - 1], path[i]), seg=18, sides=6, mat=BRASS)
    k.lathe([(2.4, -4), (3.4, -5), (3.0, -8), (0, -8.4)], 10, M=aim(path[1] - path[0], path[0]) @ T(0, 0, 3), mat=BRASS)
    k.sweep(curve([(0, -26, -5), (0, -22, 22), (0, 2, 36), (0, 20, 26), (0, 23, 3)], 18), 1.2, 6, mat=LEATHER)
    k.ball(4.6, (0, 2, 36), 8, 6, mat=EMBER)


def recolour(k, start, change):
    """Swap surfaces of everything built since start = k.mark()."""
    for j in range(start[1], len(k.fm)):
        new = change.get(k.mats[k.fm[j]])
        if new:
            k.fm[j] = k.slot(new)


def WickCap(k):
    # A soft cap that has kept its candle.
    k.lathe([(17, 0), (18, 2), (18.4, 9), (17, 13)], 24, mat=LEATHER)
    k.sheet(lambda u, v: ((17.4 * math.cos(v * 1.5) ** 0.6 + 1.0 * math.cos(u * 38) * (1 - v)) * math.cos(u * math.tau),
                          (17.4 * math.cos(v * 1.5) ** 0.6 + 1.0 * math.cos(u * 38) * (1 - v)) * math.sin(u * math.tau), 12 + 15 * math.sin(v * 1.5)), 40, 8, t=1.6, wrap=True, mat="PicOlive")
    k.lathe([(9, 25), (10, 27), (8, 29), (0, 29)], 16, mat=BRASS)
    k.lathe([(4.4, 28), (4.4, 42), (5.2, 44), (3.6, 44.6), (0, 43)], 14, mat="PicBone", warp=lambda p: (p.x, p.y, p.z))
    k.lathe([(0, 44), (3.4, 47), (3.6, 50), (1.6, 56), (0, 60)], 12, mat=EMBER, ang=80)
    k.lathe([(5, 0), (5, 2.4), (0, 3)], 12, M=T(17.6, 0, 6) @ RY(90), mat=BRASS)
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: (6 - 9 * u + 1, s * (18.4 + 1.4 * v), 5 - 18 * v), 4, 5, t=1.8, mat=LEATHER)


def BarnacleHelm(k):
    k.lathe([(17, 3), (18.4, 8), (18, 18), (14.6, 28), (7, 34), (0, 35)], 24, mat=IRON)
    k.lathe([(18.4, 2), (21, 3), (21, 6.6), (18.4, 8)], 24, mat=BRASS)
    k.sweep([(18.6 * math.cos(a), 0, 7 + 29 * math.sin(a)) for a in [math.pi * i / 14 for i in range(15)]], 2.4, 6, mat=BRASS)
    k.box((4, 5, 20), (19.4, 0, 0), c=1.2, mat=BRASS, taper=(1, 0.8))
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: (17.4 * math.cos(lerp(0.7, 1.7, u)), s * 18.4 * math.sin(lerp(0.7, 1.7, u)), 6 - 19 * v), 6, 5, t=2.4, mat=IRON, sh=0.9)
    rng = k.rng
    for a, z, r in ((38, 21, 5.4), (54, 13, 4.0), (24, 28, 3.6), (66, 24, 4.4), (-44, 25, 4.8), (-62, 15, 3.4), (-26, 31, 3.0), (40, 11, 3.0)):
        t = math.radians(a)
        o = 18.0 * math.sqrt(max(0.05, 1 - (max(0, z - 8) / 27) ** 2))
        d = Vector((math.cos(t), math.sin(t), max(0, z - 8) / 26))
        k.lathe([(r, -2), (r * 0.8, r * 0.5), (r * 0.42, r * 1.0), (r * 0.30, r * 0.7), (0, r * 0.4)], 9, M=aim(d, (o * math.cos(t), o * math.sin(t), z)) @ RZ(rng.uniform(0, 90)), mat="PicBone", ang=25)


def NetmendersVest(k):
    k.lathe([(17, -20), (18, -6), (18, 8), (21, 26), (22, 40), (18, 51), (11, 56), (9.6, 57)], 24, warp=lambda p: (p.x * 0.74, p.y, p.z), mat="PicOlive")
    for s in (-1, 1):                                         # crossed cords in front
        for i in range(6):
            z = -17 + 11 * i
            k.sweep([(13.4 + 0.05 * z, -s * 15, z), (16.0 + 0.035 * z, 0, z + 7), (13.4 + 0.05 * z, s * 15, z + 14)], 0.9, 5, mat="PicCord")
        k.torus(7.8, 2.0, M=T(0, s * 21, 43) @ RX(90 - s * 14), seg=18, sides=6, mat=LEATHER)
        k.box((5, 11, 10), (14.6, s * 9.4, -9), c=1.4, mat=LEATHER)
        k.rivet((17.4, s * 9.4, -8), (1, 0, 0), 1.8)
    k.lathe([(17.8, 0), (19.2, 1), (19.2, 5), (17.8, 6)], 24, warp=lambda p: (p.x * 0.77, p.y, p.z), mat=LEATHER)
    k.box((3, 8, 8), (15.4, 0, 3), c=1, mat=BRASS)
    k.torus(10.6, 2.2, (0, 0, 55), seg=20, sides=6, mat="PicCord", warp=lambda p: (p.x * 0.8, p.y, p.z))
    for y, z in ((-11, 24), (12, 30)):
        k.lathe([(0, -4), (3.2, -2), (3.2, 2), (0, 4)], 10, M=T(16.4, y, z) @ RX(30), mat="PicCoral")


def BoilerplateCoat(k):
    k.lathe([(18, -20), (19, -4), (19, 10), (22.6, 28), (23.4, 42), (18, 51), (11, 54)], 26, warp=lambda p: (p.x * 0.76, p.y, p.z), mat=IRON)
    for z, r in ((-18, 18.6), (-3, 19.4), (12, 19.8), (28, 22.9)):
        k.lathe([(r, -2.2), (r + 1.5, -1.2), (r + 1.5, 1.2), (r, 2.2)], 26, (0, 0, z), warp=lambda p: (p.x * 0.78, p.y, p.z), mat=BRASS)
        for a in range(-60, 61, 20):
            t = math.radians(a)
            k.rivet(((r + 1.6) * 0.78 * math.cos(t), (r + 1.6) * math.sin(t), z), (math.cos(t), math.sin(t), 0), 1.3, mat=BRASS)
    m = T(17.4, 0, 39) @ RY(84)
    k.ring(8.6, 2.4, 4, M=m, seg=22, c=0.7, mat=BRASS)
    k.lathe([(7, 0), (4, 1.6), (0, 2.2)], 16, M=m, mat=AMBER, sh=0.9)
    for s in (-1, 1):
        k.lathe([(12, -5), (13.6, -2), (11, 5), (5, 8.4), (0, 9)], 18, M=T(0, s * 23, 45) @ RX(-s * 18), mat=BRASS)
        k.lathe([(0, 0), (6.4, -1), (7.4, -6), (7, -20), (0, -20)], 14, M=T(0, s * 23, 44) @ RX(s * 16), mat=LEATHER)
    k.lathe([(10, 52), (13, 55), (13, 60), (11, 60), (0, 55)], 18, warp=lambda p: (p.x * 0.85, p.y, p.z), mat=BRASS)


def pair_gloves(k, mat, cuff, extra):
    for m in (T(0, 9, 0) @ RX(-14), T(-9, -8, 1) @ RX(16) @ SC(1, -1, 1)):
        ki.glove(k, m, mat, cuff)
        extra(m)


def LinesmansGrips(k):
    def extra(m):
        b = k.mark()
        k.sweep([(4.8, -6, 10), (5.6, 0, 11), (4.8, 6, 10)], 1.6, 6, mat="PicCord")
        k.sweep([(4.8, -6, 5), (5.4, 0, 6), (4.6, 5, 5)], 1.6, 6, mat="PicCord")
        for i in range(4):
            y = -4.8 + 3.2 * i
            k.torus(2.2, 0.6, M=T(0.5, y * 1.09, 17.5) @ RX(-y * 1.2), seg=10, sides=4, mat="PicCord")
        k.repeat(b, [m], keep=False)
    pair_gloves(k, LEATHER, "PicOlive", extra)


def HaulersGauntlets(k):
    def extra(m):
        b = k.mark()
        k.lathe([(7.6, -3), (8.6, -4), (10.6, -16), (11.6, -17), (10, -17.4), (0, -16)], 16, mat=IRON, warp=lambda p: (p.x * 0.8, p.y, p.z))
        k.lathe([(10.4, -14), (11.8, -13), (11.4, -10.6), (9.8, -10)], 16, mat=BRASS, warp=lambda p: (p.x * 0.8, p.y, p.z))
        k.sheet(lambda u, v: (5.0 + 1.4 * math.sin(math.pi * u), lerp(-7, 7, u), lerp(0.5, 11.5, v)), 8, 3, t=1.8, mat=IRON)
        for i in range(4):
            y = -5.0 + 3.3 * i
            k.ball((4.4, 3.5, 4), (3.4, y, 13), 8, 6, mat=BRASS)
            k.ball((3.6, 3.2, 4.4), (2.6, y * 1.08, 18.4), 8, 6, mat=IRON)
        for y in (-4.4, 0, 4.4):
            k.rivet((7.2, y, 3), (1, 0, 0), 1.0, mat=BRASS)
        k.repeat(b, [m], keep=False)
    pair_gloves(k, LEATHER, LEATHER, extra)


def LeadSoles(k):
    for m in (T(0, 11, 0) @ RZ(8), T(-7, -11, 0) @ RZ(-10)):
        ki.boot(k, m @ T(0, 0, 8), 24, LEATHER, IRON)
        b = k.mark()
        k.plate([(-11, -7), (4, -8), (14, -8), (21, -5), (23, 0), (21, 5), (14, 8), (4, 8), (-11, 7), (-13, 0)], 8.6, (0, 0, 4.6), c=1.6, mat=STEEL)
        k.ball((15, 13.4, 9), (14, 0, 13), 12, 8, mat=BRASS)
        for z in (20, 28):
            k.torus(7.3, 1.4, (0, 0, z), seg=14, sides=4, mat=BRASS)
            k.box((2.6, 5, 4.6), (7.8, 0, z), c=0.7, mat=BRASS)
        for x in (-8, 0, 8, 16):
            for s in (-1, 1):
                k.rivet((x, s * 7.9, 4.6), (0, s, 0), 1.3, mat=BRASS)
        k.repeat(b, [m], keep=False)


def GullfootBoots(k):
    for m in (T(0, 10, 0) @ RZ(8), T(-7, -10, 0) @ RZ(-10)):
        ki.boot(k, m @ T(0, 0, 1), 31, "PicBone", EMBER)
        b = k.mark()
        k.lathe([(8.8, 30), (10.4, 31), (10, 26), (8, 25)], 14, mat=LEATHER)
        for i in range(3):                                    # webbed toes
            k.sweep([(12, 0, 2), (25, (i - 1) * 8.6, 1.4)], [2.0, 1.2], 6, mat=EMBER)
        k.plate([(10, -4), (24, -8.6), (22, -4), (25.6, 0), (22, 4), (24, 8.6), (10, 4)], 1.2, (0, 0, 0.7), c=0, mat=EMBER, sh=0.85)
        for i in range(3):                                    # a small wing at the ankle
            for s in (-1, 1):
                k.plate([(0, 0), (-7, 3.6), (-17 + 3 * i, 2.4), (-9, -2)], 1.0, M=T(-3, s * (7.4 + 0.6 * i), 13 + 4.6 * i) @ RZ(-s * 14) @ RX(90) @ RZ(-24), c=0.2, mat="PicSteel" if i != 1 else "PicBone")
        k.torus(7.2, 1.0, (0, 0, 18), seg=14, sides=4, mat=BRASS)
        k.repeat(b, [m], keep=False)


def HawserRing(k):
    m = RY(64)
    for i in range(3):                                        # rope laid into a hoop
        k.sweep([m @ Vector(polar(18 + 2.4 * math.cos(9 * a + i * 2.094), math.degrees(a), 2.8 * math.sin(9 * a + i * 2.094))) for a in
                 [math.tau * j / 108 for j in range(109)]], 2.4, 6, mat="PicCord", sh=(1, 0.84, 0.7)[i])
    for a in (128, 232):
        k.torus(5.4, 1.5, M=m @ RZ(a) @ T(18, 0, 0) @ RX(90), seg=16, sides=6, mat=BRASS)
    b = k.mark()
    k.lathe([(7, -1), (8, 1), (7, 4), (5, 5), (0, 5.4)], 8, mat=BRASS, ang=20)
    k.lathe([(4.4, 5), (4.4, 6), (0, 9)], 8, mat="PicCoral", ang=20)
    k.repeat(b, [m @ RZ(180) @ T(20, 0, 0) @ RY(90)], keep=False)


# ---------------------------------------------------------------- Classes: a head each, so they work at 28 pixels

def eyes(k, x, y, z, brow, s=1.0):
    """Two plain eyes that do not glow, white with a dark middle, and their brows."""
    for m in (-1, 1):
        k.ball((3.0 * s, 4.2 * s, 2.7 * s), (x, m * y, z), 12, 8, mat="PicBone", sh=1.35)
        k.ball((1.8 * s, 1.9 * s, 2.4 * s), (x + 1.1 * s, m * (y - 0.1), z), 9, 6, mat="PicNight")
        k.sweep([(x + 1.4, m * (y - 2.4 * s), z + 2.3 * s), (x + 0.6, m * (y + 2.6 * s), z + 2.9 * s)], [1.1 * s, 0.6 * s], 6, mat=brow)


def head_wizard(k):
    b = k.mark()
    cr.SM_WizHood(k)
    bob = False                                                # red cloth; the brim, which comes after the bob, is gilt as on the body
    for j in range(b[1], len(k.fm)):
        if k.mats[k.fm[j]] == "Brass":
            bob = True
        else:
            k.fm[j] = k.slot("PicGilt" if bob else "PicWine")
    k.ball((15, 25, 33), (0, 0, 20), 16, 10, mat="PicNight")                             # the shade inside the hood, behind the face
    k.ball((18, 20, 27), (2.4, 0, 20), 18, 12, mat="PicSkin", sh=1.45)
    eyes(k, 10.6, 4.1, 22.4, "PicSmoke", 1.3)
    k.sweep([(11, 0, 22), (13.6, 0, 16.6)], [1.3, 2.0], 8, mat="PicSkin", sh=1.55)
    for s in (-1, 1):                                          # a grey beard down to the clasp
        k.sweep(curve([(11.8, 0, 14.4), (12.0, s * 4, 12.8), (10.6, s * 7, 9)], 8), [2.0, 2.2, 0.8], 7, mat="PicSmoke", sh=1.5)
    k.lathe([(0, -1), (3.0, 2), (6.6, 8), (8.6, 14), (8.8, 18), (7.4, 19)], 24, (3.6, 0, 0), mat="PicSmoke", sh=1.25, lobe=lambda a, t: 1 + 0.05 * math.cos(13 * a), warp=lambda p: (p.x if p.x < 6 else p.x, p.y, p.z - (max(0, 4 - abs(p.y)) if p.z > 13 else 0)))
    k.sheet(lambda u, v: (-2 - 8 * v + 12 * math.cos((u - 0.5) * 2.7), (18 + 15 * v) * math.sin((u - 0.5) * 2.9), 6 - 15 * v), 20, 4, t=3, mat="PicWine", sh=0.85)
    k.lathe([(5, -2), (6.4, 0), (5, 2), (0, 3)], 14, M=T(13.6, 0, -1) @ RY(76), mat=BRASS)
    k.lathe([(3.4, 2), (0, 4.4)], 12, M=T(13.6, 0, -1) @ RY(76), mat=AMBER)


def head_bellwarden(k):
    b = k.mark()
    ki.DiversCowl(k)
    recolour(k, b, {"Cloth": IRON, "Brass": BRASS})
    m = T(15.4, 0, 21) @ RY(86)
    k.ring(10.4, 2.6, 6, M=m, seg=24, c=0.8, mat=BRASS)
    k.lathe([(8, 1.4), (6, 3.4), (0, 4.4)], 18, M=m, mat=EMBER, sh=0.9)
    for y in (-3, 3):
        k.sweep([(20.4, y, 13), (22, y, 21), (20.4, y, 29)], 1.0, 6, mat=IRON)


def head_harrier(k):
    """Short auburn hair, bare-headed as in the game, a leather band with a gull's feather, a green scarf."""
    hair = "PicAuburn"
    k.ball((20, 18, 27), (0, 0, 14), 18, 12, mat="PicSkin", sh=1.5)
    k.ball((24, 22.4, 24), (-2.6, 0, 18.4), 18, 11, mat=hair)
    k.ball((15, 17.6, 21), (4.6, 0, 14.0), 18, 12, mat="PicSkin", sh=1.5)
    for row, (x0, z0, up) in enumerate(((8.6, 25.2, 8.4), (3.4, 28.4, 7.6), (-3.4, 29.0, 6.2))):       # short tufts, swept up and to the side
        for i in range(6 - row):
            y = (i - (5 - row) / 2) * 3.7
            k.sweep(curve([(x0 - 0.05 * y * y, y, z0 - 0.055 * y * y), (x0 - 1 - 0.05 * y * y, y * 1.16 + 0.8, z0 + up * 0.6 - 0.05 * y * y), (x0 - 5, y * 1.24 + 3.4 + (i % 2), z0 + up * (0.92 + 0.12 * (i % 2)) - 0.05 * y * y)], 7), [3.0, 2.5, 0.3], 7, mat=hair, sh=(1.2, 0.95, 1.08)[(i + row) % 3])
    for s in (-1, 1):
        k.sweep([(6.6, s * 9.0, 22), (6.0, s * 9.2, 12.6)], [2.2, 0.6], 7, mat=hair)
        k.ball((3.4, 2.6, 5), (0.6, s * 10.4, 14.6), 9, 6, mat="PicSkin", sh=1.45)
    eyes(k, 10.5, 3.9, 16.2, hair, 1.1)
    k.sweep([(11.4, 0, 16.6), (13.4, 0, 11.8)], [1.1, 1.7], 7, mat="PicSkin", sh=1.6)
    k.lathe([(9.6, 10.4), (12.4, 8), (13.4, 3), (12, -3), (9, -5)], 22, mat="PicMoss", sh=0.95, warp=lambda p: (p.x * 1.06, p.y, p.z + 1.4 * p.x / 12))       # scarf
    k.lathe([(13, 0), (14.6, -2), (13.4, -6), (10, -7)], 22, mat="PicMoss", sh=0.75, warp=lambda p: (p.x * 1.04, p.y, p.z))
    k.lathe([(12.0, 21.6), (12.9, 22.2), (12.9, 25.2), (12.0, 25.8)], 28, mat=LEATHER, sh=1.5, warp=lambda p: (p.x * 0.98 - 1.4, p.y * 0.94, p.z + 0.10 * p.x))
    k.sheet(lambda u, v: (1 - 8 * v, 11.6 + 9 * v + (u - 0.5) * 9 * math.sin(math.pi * min(1, 0.1 + 0.9 * v)), 22 + 27 * v), 4, 8, t=0.9, mat="PicBone")
    k.sweep([(2, 11.6, 22), (-6, 20, 47)], 0.8, 5, mat=BRASS)
    k.lathe([(3.4, 0), (3.4, 2), (0, 3)], 12, M=T(2.4, 11.0, 23.4) @ RX(-90) @ RY(16), mat=BRASS)


def shoulders(k, mat, wide=33.0, deep=15.0, low=-34.0):
    k.lathe([(9, 0), (0.62 * wide, -5), (0.92 * wide, -12), (wide, -21), (wide * 0.98, low), (0, low)], 28, mat=mat, warp=lambda p: (p.x * deep / wide, p.y, p.z))


def ClassWizard(k):
    head_wizard(k)


def ClassBellwarden(k):
    head_bellwarden(k)


def ClassHarrier(k):
    head_harrier(k)
    k.sheet(lambda u, v: (-2 - 6 * v + 13 * math.cos((u - 0.5) * 2.6), (12 + 15 * v) * math.sin((u - 0.5) * 3.0), -2 - 11 * v), 20, 4, t=3, mat="PicMoss", sh=0.7)


# Portraits: the same heads on their shoulders, with the first weapon in view.

def PortraitWizard(k):
    head_wizard(k)
    shoulders(k, "PicWine", 31, 17)
    k.sheet(lambda u, v: (-1 + (17 + 3 * v) * math.cos((u - 0.5) * 2.7), (22 + 12 * v) * math.sin((u - 0.5) * 2.9), 1 - 24 * v + 1.4 * math.cos(u * 40) * v), 40, 6, t=2.4, mat="PicWine", sh=0.8)
    k.sweep([(-1 + 20.2 * math.cos((u - 0.5) * 2.7), 34.2 * math.sin((u - 0.5) * 2.9), -23 + 1.4 * math.cos(u * 40)) for u in [i / 60 for i in range(61)]], 1.5, 6, mat="PicGilt")        # the gilt hem
    for i in range(5):
        k.lathe([(1.8, 0), (1.4, 1.4), (0, 1.8)], 8, M=T(17.6 - 0.1 * i, 0, -8 - 5.4 * i) @ RY(90), mat=BRASS)
    b = k.mark()                                               # staff with its lamp
    k.sweep([(0, 0, -36), (0, 0.6, 0), (0, 0, 40)], 2.0, 9, mat="PicWood")
    k.lathe([(2.6, 36), (4.4, 38), (4.4, 41), (2, 43)], 12, mat=BRASS)
    k.sweep(curve([(0, 0, 42), (0, 9, 52), (0, 1, 61), (0, -8, 54)], 14), [2.0, 1.8, 1.4, 1.0], 7, mat=BRASS)
    s = k.mark()
    cr.lantern(k, 0, 17, 6.4)
    k.repeat(s, [T(0, -8, 45)], keep=False)
    k.repeat(b, [T(13, 32, -4) @ RX(-4)], keep=False)
    k.ball((9, 10, 8), (14, 31, -20), 12, 8, mat=LEATHER)
    for i in range(4):
        k.ball((5, 8, 3.4), (18.4, 32, -24.4 + 3.4 * i), 9, 6, mat=LEATHER)


def PortraitBellwarden(k):
    head_bellwarden(k)
    shoulders(k, IRON, 34, 19)
    k.lathe([(22, -3), (26, -5), (30, -12), (30, -15), (25, -14)], 28, mat=BRASS, warp=lambda p: (p.x * 0.66, p.y, p.z))
    for a in range(-60, 61, 24):
        t = math.radians(a)
        k.rivet((28.6 * 0.68 * math.cos(t), 28.6 * math.sin(t), -9), (math.cos(t), math.sin(t), 0.6), 1.6, mat=IRON)
    for s in (-1, 1):
        k.lathe([(15, -9), (17, -5), (14.4, 4), (7, 9.4), (0, 10)], 20, M=T(0, s * 33, -13) @ RX(-s * 26), mat=BRASS)
        k.lathe([(16.4, -8.6), (18, -6.4), (17, -4)], 20, M=T(0, s * 33, -13) @ RX(-s * 26), mat=IRON)
    k.torus(8, 1.7, M=T(17.6, 0, -22) @ RY(84), seg=20, sides=6, mat=BRASS)
    k.lathe([(7, 0), (0, 2)], 16, M=T(17.4, 0, -22) @ RY(84), mat=IRON)
    b = k.mark()
    clapper(k)
    k.repeat(b, [T(-14, 27, 20) @ RX(-26) @ SC(0.86)], keep=False)


def PortraitHarrier(k):
    head_harrier(k)
    shoulders(k, "PicMoss", 28, 15)
    k.sheet(lambda u, v: (-1 + (14 + 3 * v) * math.cos((u - 0.5) * 2.6), (18 + 12 * v) * math.sin((u - 0.5) * 3.0), -2 - 17 * v), 26, 5, t=2.4, mat=LEATHER)
    k.sweep(curve([(12, -22, -8), (18, -6, -17), (18, 8, -26), (12, 18, -34)], 9), 2.2, 6, mat="PicCord", flat=0.5)
    b = k.mark()
    bow(k)
    k.repeat(b, [T(-10, 25, 2) @ RX(-30) @ SC(0.86)], keep=False)
    b = k.mark()                                               # the hound looks past the knee
    hound(k)
    k.repeat(b, [T(20, -24, -17) @ RZ(26) @ SC(0.72, -0.72, 0.72)], keep=False)


# ---------------------------------------------------------------- Keystones

def Everburning(k):
    medal(k)
    flame(k, T(6, 0, -4) @ SC(0.98))


def DeepCurrent(k):
    medal(k)
    for i in range(2):
        crescent(k, 29, 20, 196, 15, BRINE, M=RX(180 * i), at=(5, 0, 0), thick=8, lean=0.6)
    drop(k, T(9, 0, -3) @ SC(0.62), FORCE)


def GlassMind(k):
    medal(k)
    k.lathe([(0, -4), (13, -2), (18, 1), (13, 5), (0, 8)], 36, M=T(4, 0, 2) @ RY(90), mat=FORCE, sh=0.7, ang=80)
    halo(k, 20.6, 3, 6, at=(5, 0, 2), mat=BRASS)
    for i in range(12):
        a = 30 * i
        k.sweep([(4, *polar(23, a)[:2]), (4, *polar(30.5 if i % 3 else 33, a)[:2])], [1.7, 0.3], 5, mat=FORCE)
    flat(k, [(-8, 7), (-3, 11), (5, 1), (0, -3)], 1.4, at=(11, 0, 2), c=0.2, mat=FORCE)


def Unmoved(k):
    medal(k)
    b = k.mark()
    anchor(k)
    k.repeat(b, [T(6, 0, 1) @ SC(0.96)], keep=False)


def Resonance(k):
    medal(k)
    b = k.mark()
    bell(k)
    k.repeat(b, [T(6, 0, 1) @ RX(-14) @ SC(0.8)], keep=False)
    for s in (0, 180):
        crescent(k, 30, s - 34, s + 34, 5, VOLT, at=(5, 0, 0))


def HighWater(k):
    medal(k)
    k.plate(arc_band(20, 29, 215, 15, 24), 3, M=T(3, 0, -3) @ FACE, c=0.6, mat=IRON)
    k.plate(arc_band(20, 29, 45, -20, 12), 4, M=T(4, 0, -3) @ FACE, c=0.6, mat=BRINE)
    for i in range(9):
        a = lerp(212, -18, i / 8)
        k.box((2, 1.4, 5), M=T(6, 0, -3) @ RX(a - 90) @ T(0, 0, 26), c=0, mat="PicBone")
    k.sweep([(9, -4, -5), (9, 0, -3), (9, 21, 9)], [2.6, 2.6, 0.7], 7, mat="PicCoral")
    k.lathe([(5, 5), (5, 10), (0, 12)], 16, M=T(0, 0, -3) @ RY(90), mat=BRASS)
    k.sweep(curve([(6, -20, -22), (7, -10, -18), (6, 0, -22), (7, 10, -18), (6, 20, -22)], 17), 2.4, 7, mat=BRINE)


def PackBond(k):
    medal(k)
    for y, z, s in ((0, -9, 1.0),):
        k.ball((9, 25, 20), (4, y, z), 16, 10, mat="PicFur", bump=lambda d: 1 + 0.10 * max(0, -d.z) * abs(d.y) * 3 - 0.10 * max(0, d.z))
        for dy, dz, tilt in ((-16.6, 5, 22), (-6.4, 14.4, 8), (6.4, 14.4, -8), (16.6, 5, -22)):
            k.ball((8, 9.4, 13.4), M=T(4, y + dy, z + dz) @ RX(tilt), seg=12, rows=8, mat="PicFur")
            k.sweep([(5, y + dy * 1.1, z + dz + 6), (7, y + dy * 1.26, z + dz + 13)], [2.0, 0.3], 6, mat="PicBone")
    k.ball((5, 12, 9), (8, 0, -9), 14, 8, mat=AMBER)


def ColdPatience(k):
    medal(k)
    bolt(k, T(8, 0, 1) @ RX(90) @ RZ(90) @ SC(0.86), head=FORCE)
    for i in range(6):                                        # frost behind the held bolt
        m = T(4, 0, 0) @ RX(60 * i + 30)
        k.sweep([(0, 0, 5), (0, 0, 29)], [2.0, 1.0], 6, M=m, mat=FORCE, sh=0.7, ang=20)
        for s in (-1, 1):
            k.sweep([(0, 0, 17), (0, s * 7, 25)], [1.5, 0.5], 5, M=m, mat=FORCE, sh=0.7)


def QuickReel(k):
    medal(k)
    m = T(5, 0, 0) @ RY(90)
    k.ring(17, 3.4, 7, M=m, seg=30, c=0.8, mat=BRASS)
    coil(k, 11.6, "PicCord", 4, M=m, t=1.7, wide=8)
    k.lathe([(6, -5), (6, 5), (3, 6), (0, 6.4)], 14, M=m, mat=IRON)
    for a in (20, 200):
        crescent(k, 30.4, a, a + 116, 6, FORCE, at=(5, 0, 0), lean=0.55)
        p = Vector((5, *polar(27.6, a + 122)[:2]))
        flat(k, [(7, -5.4), (7.4, 6), (-6, 0)], 5, c=1, M=T(*p) @ RX(a + 122 - 90), mat=FORCE)


# ---------------------------------------------------------------- Side goals

def FellFoes(k):
    k.ball((26, 30, 30), (0, 0, 8), 18, 12, mat="PicBone", bump=lambda d: 1 + 0.05 * kc.wob(d, 0.6, 2))
    k.box((18, 19, 14), (5, 0, -10), c=3, mat="PicBone", taper=(1, 1.2))
    for s in (-1, 1):
        k.ball((9, 9.4, 10), (10.6, s * 6.6, 5), 12, 8, mat="PicNight")
        k.ball(3, (14.6, s * 6.6, 4.6), 8, 6, mat="PicCoral")
    flat(k, [(-2.4, -3), (2.4, -3), (0, 2.4)], 3, at=(13.4, 0, 0), c=0.2, mat="PicNight")
    for i in range(4):
        k.box((3, 0.9, 7), (14, -5.4 + 3.6 * i, -13), c=0, mat="PicNight")
    for s in (-1, 1):
        bolt(k, across(90 + s * 48, (-14, 0, 0), 1.25), head=STEEL)


def FellElites(k):
    b = k.mark()
    FellFoes(k)
    k.repeat(b, [T(0, 0, -8) @ SC(0.9)], keep=False)
    k.ring(14.5, 3, 7, (-2, 0, 14), seg=28, c=0.7, mat=BRASS)
    for i in range(7):
        a = 360 / 7 * i
        k.put([(13.6, -4.6, 0), (13.6, 4.6, 0), (10.8, 0, 0), (15, 0, 16 if i % 2 == 0 else 12)], [(0, 1, 3), (1, 2, 3), (2, 0, 3), (1, 0, 2)],
              M=T(-2, 0, 17) @ RZ(a), mat=BRASS, ang=15)
        k.ball(3.6, tuple(T(-2, 0, 15) @ Vector(polar(14.8, a + 25, 0))), 8, 6, mat="PicCoral")


def SmashThings(k):
    b = k.mark()
    for y in (-11, 0, 11):
        k.box((30, 9.6, 3), (0, y, -15), c=0.5, mat="PicWood", sh=0.8)
    for i, z in enumerate((-9, 0, 9)):
        k.box((3, 32 - 7 * i, 8), (15, -3.4 * i, z), c=0.6, mat="PicWood")
        k.box((30, 3, 8), (0, 16, z), c=0.6, mat="PicWood") if i < 2 else None
        k.box((30, 3, 8), (0, -16, z), c=0.6, mat="PicWood")
    for y in (-15, 15):
        k.box((5, 5, 34 if y < 0 else 20), (15, y, 0 if y < 0 else -7), c=0.8, mat=IRON)
    k.repeat(b, [T(0, -4, -8) @ RZ(28)], keep=False)
    for y, z, a, l in ((18, 14, 40, 22), (4, 26, 80, 18), (29, 1, 12, 16), (-14, 27, 118, 15)):
        k.box((3, l, 6), M=T(8, y, z) @ RX(a) @ RZ(20), c=0.5, mat="PicWood")
    shards(k, [((12, 8, 6), (16, 26, 28)), ((12, 0, 8), (16, 0, 40)), ((12, 12, 0), (16, 38, 12)), ((12, -8, 8), (16, -26, 38))], EMBER, 2.4)


def OpenChests(k):
    k.box((26, 44, 20), (0, 0, -8), c=2, mat="PicWood")
    b = k.mark()
    k.sweep([(0, -22, 0), (0, 22, 0)], 13, section=[(math.cos(a), math.sin(a)) for a in [math.pi * i / 10 for i in range(11)]], mat="PicWood", ang=40, up=(1, 0, 0))
    for y in (-19, 19):
        k.sweep([(0, y - 2.4, 0), (0, y + 2.4, 0)], 14.4, section=[(math.cos(a), math.sin(a)) for a in [math.pi * i / 10 for i in range(11)]], mat=BRASS, ang=40, up=(1, 0, 0))
    k.repeat(b, [T(-13, 0, 3) @ RY(-62) @ T(13, 0, 0)], keep=False)
    for y in (-19, 19):
        k.box((28, 5, 21.4), (0, y, -8), c=0.8, mat=BRASS)
    k.box((4, 9, 9), (13.6, 0, -3), c=1, mat=BRASS)
    k.ball((24, 40, 14), (0, 0, 2), 18, 8, mat=AMBER, bump=lambda d: 1 + 0.10 * kc.wob(d, 0.25, 3))
    for i in range(12):
        k.lathe([(3.4, -0.8), (3.4, 0.8)], 10, M=T(k.rng.uniform(-6, 9), k.rng.uniform(-15, 15), k.rng.uniform(7, 10)) @ RX(k.rng.uniform(-50, 50)) @ RY(k.rng.uniform(-50, 50)), mat=BRASS)


def BeastHunt(k):
    b = k.mark()
    hound(k, eye="PicCoral")
    k.repeat(b, [T(4, -1, 1) @ SC(0.92)], keep=False)
    halo(k, 41, 3.6, 4, at=(-8, 0, 0), mat="PicCoral")
    for a in (0, 90, 180, 270):
        k.sweep([(-8, *polar(33, a)[:2]), (-8, *polar(50, a)[:2])], [1.4, 2.4], 6, mat="PicCoral")


def SwiftDescent(k):
    for z in (-34, 34):
        k.lathe([(17, -2.6), (19, 0), (17, 2.6)], 24, (0, 0, z), mat=BRASS)
    for a in (45, 135, 225, 315):
        k.sweep([polar(15, a, -32), polar(15, a, 32)], 1.5, 7, mat=BRASS)
    k.lathe([(13.6, 31), (14, 24), (10, 12), (2, 1), (2, -1), (10, -12), (14, -24), (13.6, -31)], 22, mat="Glass", sh=0.75)
    b = k.mark()
    flat(k, [(-6, 17), (6, 17), (6, 1), (15, 1), (0, -19), (-15, 1), (-6, 1)], 6, c=1.4, mat=EMBER)
    k.repeat(b, [T(19, 0, 1) @ SC(1.0)], keep=False)


# ---------------------------------------------------------------- Stats, for the mastery board

def StatPower(k):
    k.ball(19, seg=16, rows=10, mat=AMBER)
    for i in range(8):
        l = 38 if i % 2 == 0 else 27
        k.sweep([(0, 0, 13), (0, 0, l)], [3.4, 0.4], 6, M=RX(45 * i), mat=BRASS, ang=20)
    halo(k, 15, 2.4, 5, mat=BRASS)


def StatWeapon(k):
    b = k.mark()
    clapper(k)
    k.repeat(b, [RX(-40) @ SC(0.8)], keep=False)
    bolt(k, across(48, (10, 0, 0), 1.3), head=STEEL)


def StatForce(k):
    k.put([(0, 0, 38), (12, 0, 0), (0, 17, 0), (-12, 0, 0), (0, -17, 0), (0, 0, -38)],
          [(0, 1, 2), (0, 2, 3), (0, 3, 4), (0, 4, 1), (5, 2, 1), (5, 3, 2), (5, 4, 3), (5, 1, 4)], mat=FORCE, ang=5)
    for s in (-1, 1):
        k.put([(0, s * 24, 19), (6, s * 24, 0), (0, s * 32, 0), (-6, s * 24, 0), (0, s * 16, 0), (0, s * 24, -19)],
              [(0, 1, 2), (0, 2, 3), (0, 3, 4), (0, 4, 1), (5, 2, 1), (5, 3, 2), (5, 4, 3), (5, 1, 4)], mat=FORCE, ang=5, sh=0.75)


def StatEmber(k):
    flame(k, Matrix.Identity(4))


def StatBrine(k):
    crescent(k, 36, 30, 246, 20, BRINE, thick=9, lean=0.75)
    crescent(k, 22, 24, 210, 11, BRINE, thick=7, lean=0.75, at=(4, 6, -4), sh=0.8)
    k.sweep(curve([(3, -34, -28), (4, -16, -22), (3, 2, -28), (4, 20, -22), (3, 38, -28)], 17), [2, 4, 4, 2], 7, mat=BRINE)
    for y, z, r in ((22, 16, 7), (32, 4, 5), (30, 27, 4)):
        k.ball(r, (4, y, z), 10, 7, mat=BRINE)


def StatVolt(k):
    flat(k, [(8, 42), (-20, -4), (-3, -4), (-10, -42), (21, 8), (4, 8), (18, 42)], 9, c=2, mat=VOLT)


def StatCrit(k):
    halo(k, 31, 5, 6, mat=BRASS, c=1)
    halo(k, 15, 3, 5, mat=IRON)
    for a in (0, 90, 180, 270):
        k.sweep([(0, *polar(21, a)[:2]), (0, *polar(40, a)[:2])], [1.4, 3.0], 6, mat=BRASS)
    k.put([(8, 0, 13), (13, 0, 0), (8, 7, 0), (8, -7, 0), (8, 0, -13), (2, 0, 0)], [(0, 1, 2), (0, 3, 1), (4, 2, 1), (4, 1, 3), (0, 2, 5), (0, 5, 3), (4, 5, 2), (4, 3, 5)],
          mat="PicCoral", ang=5)


def StatHaste(k):
    for i, s in enumerate((1.0, 0.75, 0.5)):
        y = 14 - 17 * i
        flat(k, [(y - 9, 29), (y + 3, 29), (y + 24, 0), (y + 3, -29), (y - 9, -29), (y + 11, 0)], 7, c=1.6, mat=FORCE if i == 0 else BRASS, sh=s)


def StatCooldown(k):
    halo(k, 36, 5, 8, mat=BRASS, c=1.2)
    k.lathe([(0, -2), (32, -2), (32, 0), (0, 0)], 36, M=RY(90), mat="PicNight")
    k.plate([(0, 0)] + [polar(26, lerp(90, -30, i / 10))[:2] for i in range(11)], 2, M=T(1.4, 0, 0) @ FACE, c=0, mat=FORCE)
    for i in range(12):
        k.box((3, 2.2, 6 if i % 3 == 0 else 3.4), M=RX(30 * i) @ T(1.6, 0, 27), c=0, mat="PicBone")
    k.sweep([(4, 0, -5), (4, 0, 25)], [2.4, 1.0], 6, mat=BRASS)
    k.sweep([(5, 0, 0), (5, 16, -9)], [2.6, 1.2], 6, mat=BRASS)
    k.lathe([(4, 3), (4, 8), (0, 9)], 12, M=RY(90), mat=BRASS)


def StatHealth(k):
    # A lamp glass in the shape of a heart: two round cheeks and a pointed belly.
    pts = []
    for i in range(33):
        t = math.tau * (i + 0.0) / 32 - math.pi
        pts.append((32 * math.sin(t) ** 3, 26 * math.cos(t) - 10 * math.cos(2 * t) - 4 * math.cos(3 * t) - 2 * math.cos(4 * t)))
    def dome(u, v):                                           # the outline, shrinking towards a high middle
        x, y = pts[min(32, int(round(u * 32)))]
        return (13 * math.sqrt(max(0.0, 1 - v * v)), x * v, (y - 4) * v + 4)
    k.sheet(dome, 32, 10, t=1.0, mat="PicCoral")
    k.sweep([(1, p[0] * 1.05, p[1] * 1.04) for p in pts], 2.1, 6, mat=BRASS)
    k.lathe([(5, 0), (5, 5), (3, 7), (3, 12), (0, 12)], 12, M=T(0, 0, 13), mat=BRASS)


def StatArmour(k):
    out = [(0, 38), (12, 33), (30, 31), (29, 6), (21, -16), (0, -38), (-21, -16), (-29, 6), (-30, 31), (-12, 33)]
    flat(k, out, 8, c=2.4, mat=IRON)
    flat(k, [(x * 0.80, y * 0.80 + 0.4) for x, y in out], 10, c=2.4, mat=BRASS)
    flat(k, [(-3, 24), (3, 24), (3, -22), (0, -26), (-3, -22)], 13, c=1, mat=IRON)
    flat(k, [(-19, 9), (19, 9), (18, 3), (-18, 3)], 13, c=1, mat=IRON)


def StatMana(k):
    drop(k, T(0, 0, -5) @ SC(1.3), FORCE)
    crescent(k, 38, 200, 340, 6, BRASS, at=(0, 0, 0))


def StatMove(k):
    b = k.mark()
    ki.boot(k, Matrix.Identity(4), 38, LEATHER, IRON)
    for z in (15, 25):
        k.torus(7.2, 1.0, (0, 0, z), seg=14, sides=4, mat=BRASS)
    k.repeat(b, [T(0, 2, -14) @ RZ(78) @ SC(1.05)], keep=False)
    for z, l in ((16, 24), (3, 30), (-9, 20)):
        k.sweep([(-4, -12, z), (-4, -12 - l, z)], [2.4, 0.3], 6, mat=FORCE)


def StatDodge(k):
    ki.Slipstep(k)


def StatLuck(k):
    # A scallop with a pearl: found money, in a drowned place.
    def shell(u, v):
        a = lerp(-78, 78, u)
        r = 6 + 34 * v * (1 - 0.10 * abs(math.sin(math.radians(a * 6.0))))
        return (9 * math.sin(v * 2.6) + 1.8 * math.cos(math.radians(a * 12)) * v, r * math.sin(math.radians(a)), r * math.cos(math.radians(a)) - 18)
    k.sheet(shell, 52, 10, t=2.6, mat="PicBone")
    k.box((7, 18, 7), (2, 0, -17), c=2, mat="PicBone", sh=0.85)
    k.ball(15, (15, 0, -5), 18, 12, mat=AMBER)
    halo(k, 9.6, 2, 3, at=(12, 0, -5), mat=BRASS)


def StatRanks(k):
    k.book((26, 38, 9), T(0, 0, 0) @ RY(90) @ RZ(90), 1.0, mat=LEATHER)
    flat(k, [(0, 14), (4, 4.6), (14, 4), (6, -2.4), (9, -12), (0, -6.4), (-9, -12), (-6, -2.4), (-14, 4), (-4, 4.6)], 3, at=(6, 0, 0), c=0.6, mat=AMBER)


# ================================================================ Version three
# Lenses, omens, tabs and contracts, the Wickblade and the Clockwright.

kc.MATS.update({
    "PicPlum": ((0.13, 0.035, 0.075), 0.85, 0.0, 0.0),
    "PicRose": ((0.95, 0.24, 0.38), 0.4, 0.0, 0.5),
    "PicCanvas": ((0.33, 0.21, 0.085), 0.85, 0.0, 0.0),
    "PicTeal": ((0.06, 0.62, 0.52), 0.35, 0.0, 0.55),
    "PicGlassDark": ((0.035, 0.085, 0.105), 0.18, 0.1, 0.0),
    "PicWater": ((0.03, 0.20, 0.27), 0.25, 0.1, 0.12),
    "PicPale": ((0.80, 0.76, 0.66), 0.5, 0.0, 0.12),
    "PicPaper": ((0.66, 0.56, 0.38), 0.85, 0.0, 0.0),
})
PLUM, ROSE, CANVAS, TEAL, WATER, PALE, NIGHT, CORAL = "PicPlum", "PicRose", "PicCanvas", "PicTeal", "PicWater", "PicPale", "PicNight", "PicCoral"
WHOLE = Matrix.Identity(4)


def placed(k, M, build, *args, **kw):
    """Builds something and moves it into place."""
    b = k.mark()
    build(k, *args, **kw)
    k.repeat(b, [M], keep=False)


def cog(k, r, teeth, at=(0, 0, 0), mat=BRASS, thick=6.0, turn=0.0, hub=IRON, spokes=4):
    """A gear that faces the viewer."""
    m = T(*at) @ RX(turn)
    halo_r = r * 0.80
    k.ring(halo_r, r * 0.24, thick, M=m @ RY(90), seg=40, c=0.8, mat=mat)
    for i in range(teeth):
        k.box((thick, r * 2.6 / teeth, r * 0.26), M=m @ RX(360 / teeth * i) @ T(0, 0, r * 0.90), c=0.7, mat=mat, taper=(0.9, 0.7))
    for i in range(spokes):
        k.box((thick * 0.6, r * 0.16, r * 0.66), M=m @ RX(360 / spokes * i) @ T(0, 0, r * 0.38), c=0.5, mat=mat, sh=0.85)
    k.lathe([(r * 0.24, -thick * 0.6), (r * 0.24, thick * 0.6), (r * 0.14, thick * 0.8), (0, thick * 0.8)], 16, M=m @ RY(90), mat=hub)


def knife(k, blade=STEEL, edge=EMBER, long=40.0, curl=8.0):
    """A hooked knife, point up. The edge burns."""
    back = [(-3.4 + curl * (i / 10) ** 2.2, long * i / 10) for i in range(11)]
    front = [(4.2 + curl * 0.9 * (i / 10) ** 2.0 - 3.6 * (i / 10) ** 3, long * 0.96 * i / 10) for i in range(10)]
    flat(k, back + front[::-1], 3.4, c=1.0, mat=blade)
    if edge:
        flat(k, [(x + 2.6, y) for x, y in front] + [(x - 0.6, y) for x, y in front[::-1]], 4.6, c=0.6, mat=edge)
    k.box((6, 15, 3.4), (0, 0.4, -1), c=1, mat=BRASS)
    k.lathe([(2.6, -20), (3.4, -14), (3.0, -8), (3.4, -2)], 10, mat=LEATHER)
    for i in range(4):
        k.torus(3.3, 0.7, (0, 0, -16 + 4 * i), seg=10, sides=4, mat="PicCord")
    k.lathe([(0, -26), (3.4, -24.4), (4, -21.6), (2.6, -19)], 10, mat=BRASS)


def lamp(k, size=1.0, glow=AMBER):
    """The small lamp the Wickblade throws: a cage of brass round a light."""
    k.ball((22 * size, 22 * size, 26 * size), (0, 0, 0), 16, 10, mat=glow)
    for a in (20, 80, 140, 200, 260, 320):
        k.sweep(curve([polar(6 * size, a, -16 * size), polar(13.4 * size, a, 0), polar(6 * size, a, 16 * size)], 9), 1.3 * size, 6, mat=BRASS)
    for s in (-1, 1):
        k.lathe([(8 * size, -2 * size), (9 * size, 0), (6 * size, 3 * size), (0, 4 * size)], 16, M=T(0, 0, s * 16 * size) @ RX(0 if s > 0 else 180), mat=BRASS)
    k.torus(4.4 * size, 1.2 * size, M=T(0, 0, 24 * size) @ RY(90), seg=14, sides=5, mat=BRASS)


def arrow(k, a, b, mat, r=2.6, head=9.0, at=0.0):
    """From a to b in the picture plane, with a broad head."""
    pa, pb = Vector((at, *a)), Vector((at, *b))
    along = (pb - pa).normalized()
    side = Vector((0, -along.z, along.y))
    neck = pb - along * head
    k.sweep([pa, neck + along], r, 8, mat=mat)
    tip = [neck + side * head * 0.72, pb, neck - side * head * 0.72]
    outline = [(p.y, p.z) for p in tip]
    if (outline[1][0] - outline[0][0]) * (outline[2][1] - outline[0][1]) - (outline[1][1] - outline[0][1]) * (outline[2][0] - outline[0][0]) < 0:
        outline.reverse()
    flat(k, outline, r * 2.4, at=(at, 0, 0), c=0.8, mat=mat)


# ---------------------------------------------------------------- Lenses: ground glass in a plain brass hoop

def glass(k, rim=BRASS):
    k.lathe([(0, -4), (34, -2.4), (34, 0), (24, 2.6), (12, 4.0), (0, 4.6)], 44, M=RY(90), mat="PicGlassDark", ang=80)
    halo(k, 34, 6, 9, c=1.8, mat=rim)
    for a in (0, 90, 180, 270):                                # four claws that hold the glass
        k.box((11, 9, 7), M=RX(a + 45) @ T(1, 0, 36), c=1.4, mat=IRON)
    crescent(k, 29, 108, 162, 3.0, "PicPale", at=(4.4, 0, 0), thick=1.4)


def LensBroad(k):
    glass(k)
    crescent(k, 25, 30, 150, 13, FORCE, at=(8, 0, -8), thick=6)
    for s in (-1, 1):
        arrow(k, (s * 4, -11), (s * 25, -11), FORCE, 2.4, 9, 8)


def LensLong(k):
    glass(k)
    arrow(k, (-18, -18), (22, 22), FORCE, 3.2, 14, 8)
    for t in (0.12, 0.34, 0.56):
        p = (lerp(-18, 22, t), lerp(-18, 22, t))
        k.sweep([(8, p[0] - 5, p[1] + 5), (8, p[0] + 5, p[1] - 5)], 1.6, 6, mat=BRASS)


def LensSplit(k):
    glass(k)
    k.sweep([(8, 0, -25), (8, 0, -6)], 3.4, 8, mat=FORCE)
    arrow(k, (0, -8), (0, 25), FORCE, 2.8, 11, 8)
    for s in (-1, 1):
        arrow(k, (0, -8), (s * 20, 15), FORCE, 2.8, 11, 8)


def LensSwift(k):
    glass(k)
    for i, s in enumerate((0.7, 1.0)):
        y = -15 + 17 * i
        flat(k, [(y - 5, 19), (y + 4, 19), (y + 19, 0), (y + 4, -19), (y - 5, -19), (y + 9, 0)], 6, at=(8, 0, 0), c=1.2, mat=TEAL, sh=s)


def LensHeavy(k):
    glass(k)
    k.lathe([(0, -20), (17, -20), (18.4, -17), (12.6, 5), (10, 8), (0, 8)], 26, M=T(8, 0, -2) @ SC(0.6, 1, 1), mat=BRASS)
    k.torus(6.6, 2.4, M=T(8, 0, 12) @ RY(90), seg=18, sides=6, mat=IRON)
    flat(k, [(-9, -3), (9, -3), (10.6, -9), (-10.6, -9)], 3, at=(18.4, 0, -2), c=0.6, mat=IRON)


def LensThrifty(k):
    glass(k)
    drop(k, T(8, -7, -1) @ SC(0.74), TEAL)
    k.sweep([(9, 9, 1), (9, 25, 1)], 3.2, 8, mat=BRASS)
    halo(k, 29, 1.4, 2, at=(5, 0, 0), mat=IRON)


def LensHungry(k):
    glass(k)
    for s in (1, -1):                                          # an open mouth full of needles
        crescent(k, 26, 20 if s > 0 else 200, 160 if s > 0 else 340, 9, CORAL, at=(8, 0, 0), thick=6)
        for i in range(5):
            y = -14 + 7 * i
            h = 20 - 0.045 * y * y
            flat(k, [(y - 3, s * h), (y, s * (h - 13)), (y + 3, s * h)][:: -s], 3, at=(9, 0, 0), c=0.4, mat="PicBone")
    k.ball(7, (10, 0, 0), 12, 8, mat=CORAL)


def LensEcho(k):
    glass(k)
    k.ball(13, (9, -17, 0), 14, 9, mat=AMBER)
    for r, w, sh in ((17, 5.0, 1.0), (28, 5.0, 0.9), (39, 4.8, 0.78)):
        crescent(k, r, -38, 38, w, AMBER, at=(8, -18, 0), thick=5, sh=sh)


def LensEmber(k):
    glass(k)
    flame(k, T(8, 0, -5) @ SC(0.86))


def LensBrine(k):
    glass(k)
    for i in range(3):
        k.sweep(curve([(8, -24 + 3 * abs(i - 1), 12 - 13 * i), (9, -12, 17 - 13 * i), (8, 0, 12 - 13 * i), (9, 12, 17 - 13 * i), (8, 24 - 3 * abs(i - 1), 12 - 13 * i)], 17),
                [1.4, 3.6, 3.6, 3.6, 1.4], 7, mat=BRINE, sh=(1.0, 0.85, 0.7)[i])


def LensVolt(k):
    glass(k)
    flat(k, [(6, 27), (-14, -3), (-2, -3), (-7, -27), (14, 5), (3, 5), (12, 27)], 7, at=(8, 0, 0), c=1.4, mat=VOLT)


# Brass casts on dark glass. All relief is made in 3D and stays readable in a 64px tray.
kc.MATS.update({
    "CastIce": ((0.18, 0.72, 1.0), .22, .20, .44),
    "CastLime": ((0.47, 0.88, 0.07), .29, .05, .33),
    "CastPlum": ((.63, .19, 1.0), .32, .16, .42),
    "CastGilt": ((1., .65, .04), .24, .27, .55),
    "CastOchre": ((.79, .29, .063), .43, .15, .17),
    "CastJade": ((.09, .91, .53), .27, .12, .41),
})


def LensForce(k):
    glass(k)
    # Striking mallet, leather handle and a sunken brass pin.
    turn = RX(-38)
    k.box((5, 6.8, 39), M=turn @ T(8, 0, -7), c=1.1, mat=PALE)
    k.box((8, 11, 5), M=turn @ T(8, 0, -23), c=1., mat=BRASS)
    k.box((10, 34, 15), M=turn @ T(9, 0, 12), c=2, mat=FORCE)
    for side in [-1, 1]:
        k.box((12, 6, 19), M=turn @ T(9, 17*side, 12), c=1.5, mat=PALE)
    k.box((12, 9, 18), M=turn @ T(9, 0, 12), c=1.5, mat=BRASS)
    k.ball(3.2, turn @ Vector((15, 0, 12)), 9, 6, mat=FORCE)


def LensFrost(k):
    glass(k)
    for a in range(0, 360, 60):
        turn = RX(a)
        k.box((5, 4.6, 25), M=turn @ T(8, 0, 14), c=1, mat="CastIce")
        for s in (-1, 1):
            k.box((4, 3.8, 13), M=turn @ T(8, s*4.4, 16) @ RX(-s*46), c=.9, mat=FORCE)
    k.ball(8, (10, 0, 0), 6, 4, mat="CastIce", ang=10)
    k.ball(4, (15, 0, 0), 6, 4, mat=FORCE, ang=10)


def LensVenom(k):
    glass(k)
    # A hollowed green skull with three prominent teeth.
    k.ball((17, 38, 32), (9, 0, 5), 20, 12, mat="CastLime", ang=40)
    for s in (-1, 1):
        k.ball((4, 10, 11), (16, s*7.8, 6.5), 12, 8, mat=NIGHT)
    flat(k, [(-3.5, -7), (3.5, -7), (0, .5)], 4, at=(15.5, 0, 0), c=.7, mat=IRON)
    for j in (-1, 0, 1):
        k.box((12, 5.8, 14), M=T(10, j*7.3, -14 + abs(j)*2), c=1.1, mat="CastLime")


def LensShade(k):
    glass(k)
    crescent(k, 24, 66, 350, 13.5, "CastPlum", thick=7, at=(8, 2, 1), n=40)
    for h, v, r in [(10, 10, 12), (3, -5, 5.6), (21, -3, 4.5)]:
        flat(k, [(0, r), (-.19*r, .24*r), (-.75*r, 0), (-.19*r, -.24*r),
                 (0, -r), (.19*r, -.24*r), (.75*r, 0), (.19*r, .24*r)],
             4, at=(10, h, v), c=.38, mat=FORCE)


def LensRadiance(k):
    glass(k)
    for a in range(0, 360, 30):
        flat(k, [(-3.9, 13), (3.9, 13), (0, 28 if a % 60 == 0 else 22)], 5,
             M=RX(a), at=(8, 0, 0), c=.7, mat="CastGilt")
    k.ball((13, 20, 20), (9, 0, 0), 18, 12, mat="CastGilt")
    k.ball(8.4, (13, 0, 0), 12, 8, mat=PALE)


def LensEarth(k):
    glass(k)
    # Two overlapping mountains, with a split face and an inset snowy cap.
    for x, y, z, r in [(7, 10, -13, 15), (12, -6, -13, 20)]:
        flat(k, [(-r, 0), (r, 0), (0, 1.55*r)], 5, at=(x, y, z), c=.8, mat="CastOchre")
        flat(k, [(0, .8), (r-1, .8), (0, 1.55*r-1)], 4, at=(x+1.2, y, z), c=.6, mat=BRASS)
        flat(k, [(-.44*r, .89*r), (0, 1.01*r), (.44*r, .89*r), (0, 1.55*r)], 4,
             at=(x+2.4, y, z), c=.5, mat=PALE)
    k.box((5, 33, 4.6), M=T(9, 0, -19), c=1, mat="CastOchre")


def LensWind(k):
    glass(k)
    for length, r, z, sign, mat in [(12, 8, 12, 1, "CastJade"), (8, 7, -11, -1, "PicLens")]:
        # Coiled tips and a long tapered tail in relief.
        path = [(8, -25, z-sign*r), (9, -13, z-sign*r), (9, 0, z-sign*r)]
        for j in range(25):
            t = j / 24
            a = math.radians(-90 + t*307)
            rad = r*(1-.44*t)
            path.append((9, length + math.cos(a)*rad, z + sign*math.sin(a)*rad))
        k.sweep(path, [1., 3.1, 3.4] + [3.4-1.65*(j/24)**3 for j in range(25)], 9, mat=mat)


def LensGather(k):
    glass(k)
    k.ball(12, (9, 0, 0), 14, 9, mat=FORCE)
    for a in (45, 135, 225, 315):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        arrow(k, (28 * c, 28 * s), (9 * c, 9 * s), FORCE, 2.4, 10, 8)


def LensShatter(k):
    glass(k)
    k.ball(9, (9, 0, 0), 8, 5, mat=AMBER, ang=10)
    for i in range(9):
        a = 40 * i + 6
        r = 27 if i % 2 == 0 else 21
        flat(k, [(7, -2.8), (r, 0), (8, 3.4)], 5, at=(8, 0, 0), c=0.8, M=RX(a), mat=EMBER if i % 2 else AMBER)


def LensGuard(k):
    glass(k)
    out = [(0, 25), (9, 21), (20, 20), (19, 3), (13, -13), (0, -26), (-13, -13), (-19, 3), (-20, 20), (-9, 21)]
    flat(k, out, 6, at=(7, 0, 0), c=1.6, mat=BRASS)
    flat(k, [(x * 0.70, y * 0.70 + 0.6) for x, y in out], 9, at=(7, 0, 0), c=1.6, mat=FORCE)


# ---------------------------------------------------------------- Omens: a dark drowned moon with something across it

def omen(k, light="PicSteel"):
    k.lathe([(0, -3), (39, -3), (39, -1.4), (0, -1.4)], 44, M=RY(90), mat=NIGHT)
    k.ring(39.6, 2.6, 5, M=RY(90), seg=52, c=0.9, mat=light)
    for i in range(3):                                         # three nails, unlike the toothed hoop of a keystone
        k.sweep([(0, *polar(39, 90 + 120 * i)[:2]), (0, *polar(50, 90 + 120 * i)[:2])], [2.8, 0.4], 6, mat=light)


def OmenFloodedFloor(k):
    omen(k)
    k.box((8, 30, 22), (3, 0, 11), c=1, mat="PicStone")
    k.plate([(-9, -12), (9, -12), (9, 2), (6, 8), (0, 10), (-6, 8), (-9, 2)], 3, M=T(8, 0, 12) @ FACE, c=0.5, mat=AMBER)
    for i in range(3):
        w = (33, 35, 27)[i]
        k.sweep(curve([(9 + i, -w, -4 - 10 * i), (12 + i, -w / 2, 1 - 10 * i), (10 + i, 0, -4 - 10 * i), (12 + i, w / 2, 1 - 10 * i), (9 + i, w, -4 - 10 * i)], 21),
                [2.4, 5.2, 5.2, 5.2, 2.4], 8, mat=BRINE, sh=(1.0, 0.75, 0.55)[i])


def OmenLongNight(k):
    omen(k)
    crescent(k, 30, 60, 300, 19, PALE, at=(5, 5, 0), thick=8, lean=1.0)
    for y, z, r in ((14, 15, 5.4), (23, -2, 3.8), (9, -13, 3.6)):
        for a in (0, 45, 90, 135):
            l = r if a % 90 == 0 else r * 0.5
            k.sweep([(7, *(Vector(polar(l, a)[:2]) + Vector((y, z)))), (7, *(Vector(polar(l, a + 180)[:2]) + Vector((y, z))))], [0.4, 1.7, 0.4], 6, mat=AMBER)


def OmenSwarming(k):
    omen(k)
    for y, z, s, a in ((-15, 14, 0.95, 20), (14, 17, 0.8, -30), (0, -3, 1.2, 0), (-20, -14, 0.8, 50), (19, -14, 0.95, -40)):
        b = k.mark()
        k.ball((8, 13, 17), (0, 0, -3), 12, 8, mat=IRON)
        k.ball((8, 9, 8), (0.4, 0, 8), 10, 7, mat=IRON)
        for sd in (-1, 1):
            k.ball(2.8, (4.4, sd * 2.4, 9), 7, 5, mat=CORAL)
            for j in range(3):
                k.sweep([(0, sd * 5, 2 - 5 * j), (1, sd * 11, 5 - 5 * j), (0, sd * 13, -1 - 6 * j)], [1.2, 1.0, 0.5], 5, mat=STEEL)
        k.repeat(b, [T(6, y, z) @ RX(a) @ SC(s)], keep=False)


def OmenGlassBones(k):
    omen(k)
    for a in (45, -45):
        m = T(5, 0, 0) @ RX(a)
        k.sweep([(0, 0, -20), (0, 0, 20)], [4.4, 3.4, 4.4], 10, M=m, mat=FORCE)
        for s in (-1, 1):
            for d in (-1, 1):
                k.ball((8, 11, 11), M=m @ T(0, d * 4.4, s * 24), seg=12, rows=8, mat=FORCE)
    zigzag(k, [(13, -9, 15), (14, 1, 7), (14, -5, -1), (14, 6, -9), (13, 2, -17)], NIGHT, 2.0)
    shards(k, [((12, 14, 0), (14, 30, 3)), ((12, -14, 0), (14, -31, -3))], PALE, 2.6)


def OmenHungryDark(k):
    omen(k)
    for s in (1, -1):
        crescent(k, 35, 14 if s > 0 else 194, 166 if s > 0 else 346, 13, "PicStone", at=(5, 0, 0), thick=8)
        for i in range(7):
            y = -21 + 7 * i
            h = 24.5 - 0.027 * y * y
            flat(k, [(y - 3.4, s * h), (y, s * (h - (17 if i % 2 else 12))), (y + 3.4, s * h)][:: -s], 4, at=(8, 0, 0), c=0.5, mat="PicBone")
    for s in (-1, 1):
        k.ball((3, 7, 3.4), (9, s * 7, 0), 9, 6, mat=AMBER)


def OmenIronShoal(k):
    omen(k)
    for y, z, s in ((-2, 14, 1.0), (4, -1, 1.15), (-6, -16, 0.9)):
        b = k.mark()
        flat(k, [(27, 0), (16, 6.4), (2, 7.4), (-12, 3), (-23, 9), (-20, 0), (-23, -9), (-12, -3), (2, -7.4), (16, -6.4)], 6, c=1.6, mat=STEEL)
        flat(k, [(9, 6), (0, 13), (-6, 5)], 3, c=0.6, mat=IRON)
        for x in (8, 2, -4):
            k.sweep([(3.6, x, 5), (4, x - 2.4, 0), (3.6, x, -5)], 0.8, 5, mat=IRON)
        k.ball(3.2, (3.4, 17, 1.6), 8, 6, mat=CORAL)
        k.repeat(b, [T(6, y, z) @ SC(s)], keep=False)


def OmenSwiftTide(k):
    omen(k)
    crescent(k, 31, 14, 250, 20, BRINE, at=(5, -2, -2), thick=9, lean=0.65)
    crescent(k, 19, 0, 220, 10, FORCE, at=(8, 2, -4), thick=6, lean=0.65)
    for z, l in ((17, 13), (24, 9), (10, 10)):
        k.sweep([(8, 15, z), (8, 15 + l, z)], [2.2, 0.4], 6, mat=PALE)


def OmenQuietBells(k):
    omen(k)
    placed(k, T(6, 0, 0) @ SC(0.98), bell, tongue=False)
    for i in range(4):                                         # rope wound round it, so that it cannot ring
        z = -13 + 7.6 * i
        r = (21.6, 17.6, 15.6, 14.4)[i]
        k.torus(r, 1.9, M=T(6, 0, z) @ RX(10 if i % 2 else -10), seg=26, sides=6, mat="PicCord")
    k.sweep(curve([(27, 4, -12), (30, 9, -20), (27, 5, -29), (28, 11, -36)], 9), 1.9, 6, mat="PicCord")


# ---------------------------------------------------------------- Tabs: one plain thing each, readable at 40 pixels

def TabSatchel(k):
    k.box((20, 62, 46), (0, 0, -10), c=5, mat=LEATHER)
    flat(k, [(-33, 18), (33, 18), (31, -8), (16, -16), (-16, -16), (-31, -8)], 5, at=(12, 0, 0), c=1.6, mat=LEATHER, sh=1.35)
    k.sweep(curve([(0, -28, 10), (0, -22, 36), (0, 0, 43), (0, 22, 36), (0, 28, 10)], 15), 3.2, 8, mat=LEATHER)
    for y in (-15, 15):
        k.box((4, 7, 24), (15.4, y, -8), c=0.8, mat="PicCord")
        k.box((6, 11, 9), (16.4, y, -13), c=1, mat=BRASS)


def TabSpells(k):
    k.book((44, 58, 15), T(0, 0, 0) @ RY(90) @ RZ(90), 1.0, mat="PicRobe")
    for a in range(0, 360, 45):
        flat(k, [(4, -3), (20 if a % 90 == 0 else 13, 0), (4, 3)], 4, at=(10, 0, 0), c=0.6, M=RX(a), mat=AMBER)
    k.ball(9, (11, 0, 0), 12, 8, mat=AMBER)


def TabLenses(k):
    k.lathe([(0, -4), (26, -2.4), (26, 0), (14, 4), (0, 5.4)], 36, M=T(0, -7, 8) @ RY(90), mat=FORCE, sh=0.55, ang=80)
    k.ring(28, 6, 9, M=T(0, -7, 8) @ RY(90), seg=44, c=1.8, mat=BRASS)
    k.sweep([(0, 14, -13), (0, 38, -37)], [4.6, 5.2, 4.2], 10, mat="PicWood")
    k.sweep([(0, 12, -11), (0, 19, -18)], 5.6, 10, mat=BRASS)
    crescent(k, 20, 105, 170, 4, PALE, at=(6, -7, 8), thick=2)


def TabAttributes(k):
    k.ball((22, 27, 29), (0, 0, 26), 16, 10, mat=BRASS)
    k.lathe([(0, 13), (8, 12), (10, 8), (21, 2), (27, -10), (28, -38), (0, -38)], 26, mat=BRASS, warp=lambda p: (p.x * 0.55, p.y, p.z))
    k.lathe([(9, 0), (9, 3), (6, 5), (0, 5.6)], 18, M=T(14, 0, -14) @ RY(90), mat=AMBER)
    halo(k, 11, 3, 4, at=(15, 0, -14), mat=IRON)


def TabMasteries(k):
    for a, b in (((0, -36), (0, -8)), ((0, -8), (-26, 12)), ((0, -8), (26, 12)), ((0, -8), (0, 34))):
        k.sweep([(0, *a), (0, *b)], 3.0, 8, mat=BRASS)
    for y, z, r, mat in ((0, -8, 11, AMBER), (-27, 13, 10, TEAL), (27, 13, 10, TEAL), (0, 35, 12, AMBER), (0, -37, 8, IRON)):
        k.ball(r * 1.7, (2, y, z), 14, 9, mat=mat)
        halo(k, r + 1.4, 3, 6, at=(2, y, z), mat=BRASS)


def TabBench(k):
    k.box((26, 62, 15), (0, 0, -20), c=2.4, mat=IRON)
    k.box((22, 34, 14), (0, 0, -33), c=2, mat=IRON, sh=0.8)
    k.put([(8, 30, -13), (8, 30, -25), (-8, 30, -25), (-8, 30, -13), (0, 50, -13)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4), (0, 3, 2, 1)], mat=IRON, ang=20)
    b = k.mark()
    k.sweep([(0, 0, -26), (0, 0, 22)], 3.2, 8, mat="PicWood")
    k.box((15, 34, 15), (0, 0, 24), c=2, mat=STEEL)
    k.box((17, 8, 17), (0, 0, 24), c=1, mat=BRASS)
    k.repeat(b, [T(6, -4, 8) @ RX(-52)], keep=False)
    shards(k, [((12, 14, -8), (14, 22, 12)), ((12, 20, -9), (14, 36, 4)), ((12, 6, -8), (14, 4, 9))], EMBER, 2.6)


def TabTrader(k):
    k.ball((40, 58, 54), (0, 0, -14), 18, 12, mat=CANVAS, bump=lambda d: 1 + 0.05 * kc.wob(d, 0.5, 7) - 0.12 * max(0, d.z))
    k.lathe([(9, 9), (8, 15), (15, 28), (12, 27), (5, 17)], 14, mat=CANVAS, lobe=None, warp=lambda p: (p.x, p.y + 1.6 * math.sin(p.z), p.z))
    k.torus(9, 2.6, (0, 0, 14), seg=18, sides=6, mat="PicCord")
    k.lathe([(12, 0), (12, 3), (9, 4.4), (0, 4.4)], 20, M=T(19, 0, -14) @ RY(90), mat=AMBER)
    for i, (y, z) in enumerate(((26, -37), (36, -33), (31, -28))):
        k.lathe([(9, -1.6), (9, 1.6), (0, 2.2)], 16, M=T(14, y, z) @ RY(70) @ RX(10 * i), mat=BRASS)


def TabLensGrinder(k):
    k.lathe([(0, -7), (30, -7), (32, -5), (32, 5), (30, 7), (0, 7)], 40, M=T(0, -4, -4) @ RY(90), mat="PicStone")
    halo(k, 20, 1.8, 2, at=(7.4, -4, -4), mat="PicStone", sh=0.6)
    k.lathe([(8, 6), (8, 10), (4, 13), (0, 13.6)], 16, M=T(0, -4, -4) @ RY(90), mat=BRASS)
    k.sweep([(12, -4, -4), (13, -20, -16)], 2.8, 8, mat=IRON)
    k.sweep([(12, -20, -16), (22, -20, -16)], 3.4, 8, mat="PicWood")
    k.lathe([(0, -3), (15, -1), (15, 1), (0, 5)], 26, M=T(10, 26, 25) @ RY(90), mat=FORCE, sh=0.8, ang=80)
    halo(k, 16, 3.4, 6, at=(10, 26, 25), mat=BRASS)
    shards(k, [((12, 14, 20), (14, -6, 41)), ((12, 14, 22), (14, 4, 47)), ((12, 11, 16), (14, -17, 36))], EMBER, 2.4)


def TabBell(k):
    """The diving bell with its window, on a chain."""
    k.lathe([(0, 25), (12, 24), (21, 17), (25, 5), (27, -20), (30, -25), (30, -29), (24, -29), (0, -26)], 30, mat=BRASS)
    for r, z in ((25.4, 4), (27.4, -19)):
        k.torus(r, 1.5, (0, 0, z), seg=30, sides=5, mat=IRON)
    halo(k, 11.4, 4, 5, at=(27, 0, -7), mat=IRON)
    k.lathe([(9.6, 0), (6, 2), (0, 3)], 18, M=T(26.4, 0, -7) @ RY(90), mat=AMBER)
    links(k, [(0, 0, 26), (0, 0, 34), (0, 0, 42), (0, 0, 50)], mat=IRON, r=4.4)
    for y in (-20, 0, 20):
        k.sweep([(6, y, -33), (6, y, -44)], [2.4, 0.5], 6, mat=BRINE)


def TabStash(k):
    k.box((34, 66, 34), (0, 0, -16), c=2.4, mat="PicWood")
    lid = k.mark()                                             # the arch hangs down as it is swept, so it is turned over
    k.sweep([(0, -33, -1), (0, 33, -1)], 17, section=[(math.cos(a), math.sin(a)) for a in [math.pi * i / 10 for i in range(11)]], mat="PicWood", ang=40, up=(1, 0, 0))
    for y in (-26, 26):
        k.sweep([(0, y - 3.5, -1), (0, y + 3.5, -1)], 18.8, section=[(math.cos(a), math.sin(a)) for a in [math.pi * i / 10 for i in range(11)]], mat=BRASS, ang=40, up=(1, 0, 0))
    k.repeat(lid, [RX(180)], keep=False)
    for y in (-26, 26):
        k.box((37, 7, 36), (0, y, -16), c=0.8, mat=BRASS)
    k.box((38, 68, 4), (0, 0, 1), c=0.8, mat=IRON)
    k.box((6, 15, 17), (19, 0, -3), c=1.6, mat=BRASS)
    k.ball(5, (22, 0, -1), 10, 7, mat=NIGHT)
    k.box((2, 2.4, 8), (22.6, 0, -5), c=0, mat=NIGHT)


def paper(k, lines=3):
    """A sheet with rolled ends, a few lines and a seal."""
    k.sheet(lambda u, v: (3 + 3 * math.sin(v * 5), (u - 0.5) * 50, lerp(-30, 30, v)), 6, 12, t=2, mat="PicPaper")
    for z in (-32, 32):
        k.sweep([(3, -29, z), (3, 29, z)], 5.4, 12, mat="PicPaper", sh=0.85)
        for y in (-31, 31):
            k.ball(7, (3, y, z), 10, 7, mat=BRASS)
    for i in range(lines):
        k.box((2, 34 - 8 * (i % 2), 3), (8, -4 * (i % 2), 17 - 10 * i), c=0, mat=NIGHT)


def TabContracts(k):
    paper(k)
    k.lathe([(11, 0), (12.4, 2), (10, 4), (0, 4.6)], 12, M=T(8, 11, -18) @ RY(90), mat=CORAL, ang=20)
    flat(k, [(-6, 0), (6, 0), (8, -17), (0, -11), (-8, -17)], 2, at=(7, 11, -22), c=0.3, mat=CORAL, sh=0.7)


def ContractFindSecrets(k):
    """A broken wall with a light behind it."""
    k.ball((8, 30, 40), (-4, 0, -2), 14, 10, mat=AMBER)
    for row in range(5):
        z = -34 + 17 * row
        for i in range(-2, 3):
            y = i * 23 + (11.5 if row % 2 else 0)
            if abs(y) > 42 or (abs(y) < (15 if abs(row - 2) < 2 else 0)):
                continue
            k.box((13, 21.6, 15.4), M=T(2, y, z) @ RX(k.rng.uniform(-3, 3)), c=2.2, mat="PicStone", sh=k.rng.uniform(0.85, 1.25))
    for y, z, a in ((-10, -41, 20), (11, -39, -30)):
        k.box((9, 12, 9), M=T(14, y, z) @ RX(a) @ RZ(20), c=2, mat="PicStone")


def ContractBossWithoutTonic(k):
    """A tonic struck out."""
    k.lathe([(0, -30), (15, -29), (18, -24), (18, -4), (13, 6), (6, 12), (6, 24), (8, 25), (8, 28), (0, 28)], 22, mat="Glass", sh=0.8)
    k.lathe([(0, -28), (14.6, -27), (17.2, -23), (17.2, -7), (0, -7)], 22, M=SC(1.03), mat=EMBER)
    k.lathe([(5, 27), (6, 35), (0, 36)], 12, mat="PicCord")
    halo(k, 42, 5.4, 6, at=(6, 0, 0), mat=CORAL)
    k.sweep([(24, -29, 29), (24, 29, -29)], 3.6, 8, mat=CORAL)


# ---------------------------------------------------------------- Skills of the Wickblade

def WickCut(k):
    crescent(k, 48, 10, 150, 14, EMBER, at=(-8, -4, -14), thick=7)
    crescent(k, 36, 24, 140, 7, AMBER, at=(-5, -4, -14), thick=5)
    placed(k, T(4, 2, -2) @ RX(-44) @ SC(1.15), knife)
    placed(k, T(0, -6, -10) @ RX(52) @ SC(0.95, -0.95, 0.95), knife)


def FlickerStep(k):
    for i, (y, s, mat) in enumerate(((-30, 0.72, "PicStone"), (-10, 0.88, PLUM), (14, 1.0, ROSE))):
        b = k.mark()                                           # a leaning runner, three times
        flat(k, [(-6, -30), (3, -26), (8, -8), (14, -20), (24, -26), (27, -20), (18, -12), (11, 6), (22, 12), (32, 8), (33, 13), (22, 20), (8, 18), (-4, 8), (-10, -4), (-20, -14), (-26, -30), (-20, -32), (-12, -20), (-2, -12)],
             5, c=1.0, mat=mat)
        k.ball((9, 14, 15), (0, 17, 28), 12, 8, mat=mat)
        k.repeat(b, [T(-8 + 8 * i, y, 0) @ SC(s)], keep=False)
    for z in (22, 6, -10):
        k.sweep([(-10, -22, z), (-10, -50, z)], [2.2, 0.3], 6, mat=FORCE)


def LampToss(k):
    placed(k, T(6, 9, 8) @ RX(-22) @ SC(1.15), lamp)
    crescent(k, 44, 20, 190, 9, EMBER, at=(-6, 4, 2), thick=6)
    crescent(k, 44, 214, 330, 7, EMBER, at=(-6, 4, 2), thick=5, sh=0.7)
    for y, z in ((-24, -28), (-34, -36), (-13, -23)):
        k.ball(5, (4, y, z), 8, 6, mat=AMBER)


def HeelTurn(k):
    for a in (-52, -26, 0, 26, 52):
        b = k.mark()
        flat(k, [(-3.4, 0), (3.4, 0), (4.4, 16), (0, 32), (-4.4, 16)], 4, c=1.1, mat=STEEL)
        k.box((5, 10, 3), (0, 0, -1), c=0.6, mat=BRASS)
        k.sweep([(0, 0, -2), (0, 0, -12)], 2.0, 7, mat=LEATHER)
        k.repeat(b, [T(-abs(a) * 0.08, 0, -30) @ RX(-a) @ T(0, 0, 32)], keep=False)
    crescent(k, 23, 205, 345, 8, FORCE, at=(4, 0, -20), thick=6)


def GutterOut(k):
    k.lathe([(0, -42), (17, -41), (18, -36), (13, -33), (13, -8), (10, -5), (0, -7)], 22, mat="PicBone")
    k.sweep(curve([(0, 0, -7), (0, 1, 0), (0, 3, 4)], 5), 1.6, 6, mat=NIGHT)
    k.ball(4, (0, 3, 5), 8, 6, mat=EMBER)
    for s, y in ((1.0, 0), (0.7, 9)):
        k.sweep(curve([(0, 3 + y * 0.3, 8), (0, 10 + y, 17), (0, -5 + y, 27), (0, 6 + y, 38), (0, -2 + y, 49)], 21), [1.0, 4.4 * s, 4.8 * s, 3.8 * s, 0.6], 8, mat=VOLT, sh=s)
    crescent(k, 40, 130, 236, 8, VOLT, at=(-6, 0, -2), thick=5, sh=0.6)


def HookAndPull(k):
    b = k.mark()
    k.sweep(curve([(0, 0, -4), (0, 0, 12), (0, 11, 25), (0, 24, 16), (0, 22, 3)], 17), [4.6, 4.8, 4.6, 3.8, 1.0], 9, mat=STEEL)
    flat(k, [(17, 8), (29, 6), (21, -8)], 5, c=1, mat=STEEL)
    k.lathe([(6, -8), (7, -5), (5, -1), (0, 0)], 12, mat=BRASS)
    k.repeat(b, [T(4, 13, 10) @ RX(-24) @ SC(1.15)], keep=False)
    links(k, curve([(0, 9, 2), (0, -5, -8), (0, -12, -22), (0, -28, -27), (0, -44, -42)], 11), r=4.0, mat=IRON)
    crescent(k, 42, -40, 60, 7, BRINE, at=(-8, 2, 4))
    crescent(k, 42, 90, 170, 6, BRINE, at=(-8, 2, 4), sh=0.75)


def ThousandWicks(k):
    for i, (a, r) in enumerate(((20, 45), (75, 41), (128, 46), (-20, 40), (165, 42))):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        off = (i - 2) * 4.0
        p = [Vector((i * 2 - 4, -r * c - off * s, -r * s + off * c)), Vector((i * 2 - 2, 3 * s - off * s, -3 * c + off * c)), Vector((i * 2 - 4, r * c - off * s, r * s + off * c))]
        k.sweep(curve(p, 11), [0.4, 3.6, 4.0, 3.2, 0.4], 6, mat=EMBER if i % 2 == 0 else AMBER, ang=30)
    for y, z in ((34, 22), (-33, -19), (-24, 34), (30, -22)):
        placed(k, T(6, y, z) @ SC(0.32), flame, WHOLE)
    k.ball(12, (8, 0, 0), 12, 8, mat=PALE)


def LastLight(k):
    k.ball(23, (6, 0, 0), 16, 10, mat=AMBER)
    for i in range(12):
        a = 30 * i
        k.sweep([(4, *polar(13, a)[:2]), (4, *polar(46 if i % 3 == 0 else 32, a)[:2])], [4.0, 0.3], 6, mat=EMBER, ang=20)
    halo(k, 25, 2.6, 4, at=(0, 0, 0), mat=ROSE)
    for a in (45, 135, 225, 315):
        flat(k, [(27, -4), (39, 0), (27, 4)], 5, c=0.8, M=RX(a), mat=ROSE)


# ---------------------------------------------------------------- Skills of the Clockwright

def RivetShot(k):
    for y, z, s in ((14, 13, 1.25), (-15, 20, 0.7), (12, -21, 0.75)):
        b = k.mark()
        k.lathe([(0, 16), (6, 15), (10.6, 10), (11.4, 4), (10.6, 3), (5, 3), (5, -15), (3.6, -17), (0, -17)], 18, mat=BRASS)
        k.repeat(b, [T(4, y, z) @ RX(-48) @ SC(s)], keep=False)
        d = Vector((0, -math.sin(math.radians(48)), -math.cos(math.radians(48))))
        for off in (-6, 0, 6):
            o = Vector((0, y, z)) + d * 20 * s + Vector((0, d.z, -d.y)) * off * s
            k.sweep([o, o + d * 24 * s], [2.2 * s, 0.3], 6, mat=FORCE)


def SpitterTurret(k):
    for a in (90, 210, 330):
        k.sweep([(0, 0, -8), polar(27, a, -42)], [4.2, 2.8], 7, mat=IRON)
        k.ball((8, 8, 5), polar(27, a, -42), 8, 5, mat=BRASS)
    k.lathe([(11, -13), (13, -9), (11, -4), (0, -4)], 18, mat=BRASS)
    b = k.mark()
    k.ball((34, 30, 28), (0, 0, 0), 16, 10, mat=BRASS)
    k.torus(15, 1.8, M=RX(90), seg=26, sides=6, mat=IRON)
    for z in (-5, 5):
        k.lathe([(4.6, 10), (4.6, 36), (6, 37), (6, 41), (3, 41), (3, 36)], 12, M=T(0, 0, z) @ RY(90), mat=IRON)
    k.ball(9, (12, -9, 6), 10, 7, mat=AMBER)
    k.repeat(b, [T(0, 0, 9) @ RZ(52) @ RY(-10)], keep=False)
    k.sweep([(-4, -6, 20), (-6, -8, 31)], 1.8, 6, mat=BRASS)
    k.torus(5, 1.8, M=T(-6, -8, 35) @ RY(90), seg=12, sides=5, mat=BRASS)
    shards(k, [((26, 32, 16), (28, 48, 21)), ((26, 31, 20), (28, 42, 32))], FORCE, 2.8)


def ClockworkMice(k):
    for y, z, s in ((4, -14, 1.0), (-21, 15, 0.66), (25, 19, 0.6)):
        b = k.mark()
        k.ball((24, 46, 29), (0, 0, 0), 18, 11, mat=BRASS, bump=lambda d: 1 + 0.10 * d.y)
        k.ball((14, 20, 15), (0, 23, -3), 12, 8, mat=BRASS)
        k.ball(4.4, (0, 33.6, -4), 8, 6, mat=IRON)
        for x in (-5, 6):
            k.lathe([(7, -1), (7.4, 0), (5, 1.4), (0, 0.8)], 14, M=T(x, 17, 10) @ RZ(20) @ RY(80), mat=STEEL)
        k.ball(4, (6.6, 26, 0), 8, 6, mat=EMBER)
        k.sweep(curve([(0, -21, -4), (0, -32, -9), (0, -38, 2), (0, -47, 1)], 11), [2.2, 1.6, 0.8], 6, mat="PicCord")
        cog(k, 9, 9, at=(12, -3, 1), mat=IRON, thick=3, hub=BRASS)
        for yy in (-11, 9):
            k.lathe([(6, -2), (6, 2), (0, 2.4)], 12, M=T(8, yy, -14) @ RY(90), mat=IRON)
        k.repeat(b, [T(0, y, z) @ RX(6) @ SC(s)], keep=False)


def CoilPost(k):
    for y, h in ((-24, 1.0), (24, 1.0)):
        b = k.mark()
        k.lathe([(12, -42), (13, -38), (7, -33), (0, -33)], 16, mat=IRON)
        k.lathe([(4, -34), (4, 12), (0, 12)], 12, mat="PicWood")
        for i in range(6):
            k.torus(6.6, 2.0, (0, 0, -26 + 6 * i), seg=18, sides=6, mat=BRASS)
        k.ball(17, (0, 0, 19), 14, 9, mat=VOLT)
        k.torus(8.4, 1.4, (0, 0, 13), seg=18, sides=5, mat=IRON)
        k.repeat(b, [T(0, y, 2)], keep=False)
    zigzag(k, [(4, -18, 23), (6, -8, 34), (5, -3, 21), (6, 8, 33), (4, 18, 22)], VOLT, 3.4)
    zigzag(k, [(5, -15, 15), (6, -4, 7), (5, 3, 15), (4, 15, 13)], VOLT, 2.4)


def windkey(k, mat=BRASS):
    """A winding key, bow on top."""
    for s in (-1, 1):
        k.torus((10), 3.4, M=T(0, s * 11, 28) @ RY(90), seg=24, sides=7, mat=mat)
    k.ball(8, (0, 0, 24), 10, 7, mat=mat)
    k.lathe([(3.4, -30), (3.4, 20), (5, 21), (5, 24), (0, 24)], 12, mat=mat)
    for z in (-2, 12):
        k.torus(4.0, 1.3, (0, 0, z), seg=14, sides=5, mat=IRON)
    flat(k, [(0, -32), (15, -32), (15, -25), (10, -25), (10, -21), (15, -21), (15, -14), (0, -14)], 5, c=0.8, mat=mat)


def Overwind(k):
    placed(k, T(6, 0, -2) @ RX(-24) @ SC(1.0), windkey)
    for a in (20, 200):
        crescent(k, 44, a, a + 118, 8, FORCE, at=(-4, 0, 0), lean=0.55)
        p = Vector((-4, *polar(40.5, a + 126)[:2]))
        flat(k, [(9, -7), (9, 7), (-8, 0)], 5, c=1, M=T(*p) @ RX(a + 126 - 90), mat=FORCE)


def WalkingEngine(k):
    k.box((26, 38, 28), (0, 0, 8), c=5, mat=BRASS)
    k.box((29, 41, 5), (0, 0, 2), c=1, mat=IRON)
    halo(k, 9, 3.4, 5, at=(14, 0, 14), mat=IRON)
    k.lathe([(7.4, 0), (4, 2), (0, 2.6)], 16, M=T(13.4, 0, 14) @ RY(90), mat=AMBER)
    k.lathe([(5, 20), (4.4, 38), (6, 39), (6, 42), (0, 42)], 12, (-4, 11, 0), mat=IRON)
    for r, y, z in ((6, 14, 49), (4.4, 22, 53)):
        k.ball(r * 2, (-4, y, z - 3), 10, 7, mat="PicSmoke")
    for s in (-1, 1):
        k.sweep([(0, s * 14, -5), (6, s * 19, -20), (-2, s * 18, -38)], [5.2, 4.6, 4.0], 8, mat=IRON)
        k.ball(9, (6, s * 19, -20), 10, 7, mat=BRASS)
        k.box((25, 14, 7), (4, s * 18, -41), c=1.6, mat=BRASS)
        k.sweep([(4, s * 20, 14), (12, s * 32, 5), (20, s * 30, -8)], [4.6, 4.2, 3.6], 8, mat=IRON)
        k.ball(14, (21, s * 30, -11), 12, 8, mat=BRASS)


def MagnetCrank(k):
    pts = [(-13, -24)] + [(13 * math.cos(math.radians(a)), 8 + 13 * math.sin(math.radians(a))) for a in range(180, -1, -15)] + [(13, -24)]
    b = k.mark()
    k.sweep([(0, y * 1.5, z * 1.25) for y, z in pts], 7.4, 10, mat=IRON)
    for s in (-1, 1):
        k.lathe([(7.8, -6), (7.8, 4), (0, 4)], 14, (0, s * 19.5, -30), mat=STEEL)
    k.box((10, 10, 8), (0, 0, 32), c=1, mat=BRASS)
    k.repeat(b, [T(0, 0, 14) @ SC(0.9)], keep=False)
    for y in (-14, 0, 14):
        arrow(k, (y * 1.9, -46), (y * 0.8, -21), BRINE, 2.4, 10, 6)
    crescent(k, 46, 200, 250, 6, BRINE, at=(-6, 0, 6), sh=0.8)
    crescent(k, 46, 290, 340, 6, BRINE, at=(-6, 0, 6), sh=0.8)


def GreatOrrery(k):
    k.ball(22, (0, 0, 0), 16, 10, mat=AMBER)
    for r, tilt, a, size, mat in ((22, 14, 30, 9, BRASS), (34, -10, 200, 12, VOLT), (46, 6, 320, 14, BRASS)):
        m = RX(tilt) @ RY(18)
        k.ring(r, 1.8, 2.4, M=m, seg=52, mat=BRASS if mat == VOLT else IRON)
        k.ball(size, tuple(m @ Vector(polar(r, a))), 12, 8, mat=mat)
        k.ball(size * 0.7, tuple(m @ Vector(polar(r, a + 150))), 10, 7, mat=VOLT)
    k.sweep([(0, 0, -11), (0, 0, -38)], [3, 2.4], 8, mat=BRASS)
    k.lathe([(12, -43), (12, -40), (3, -36), (0, -36)], 16, mat=BRASS)


# ---------------------------------------------------------------- Gear of the two

def crossed(k, build, spread=30.0, size=1.0, low=-6.0):
    placed(k, T(-3, 0, low) @ RX(spread) @ SC(size, -size, size), build)
    placed(k, T(4, 0, low) @ RX(-spread) @ SC(size), build)


def WickKnives(k):
    crossed(k, knife, 32, 1.12)


def HookKnives(k):
    def one(k):
        k.sweep(curve([(0, 0, 0), (0, -1, 20), (0, 5, 36), (0, 18, 38), (0, 23, 26)], 17), [3.6, 4.0, 4.2, 3.4, 0.5], 8, mat=STEEL, flat=0.7)
        k.box((6, 14, 3.4), (0, 0, -1), c=1, mat=IRON)
        k.lathe([(2.8, -20), (3.6, -13), (3.0, -2)], 10, mat="PicCord")
        k.torus(4.4, 1.5, M=T(0, 0, -25) @ RY(90), seg=14, sides=5, mat=IRON)
    crossed(k, one, 26, 1.08, -8)


def GlassStilettos(k):
    def one(k):
        k.put([(0, 0, 46), (3.4, 0, 6), (0, 5.4, 6), (-3.4, 0, 6), (0, -5.4, 6), (0, 0, 0)],
              [(0, 1, 2), (0, 2, 3), (0, 3, 4), (0, 4, 1), (5, 2, 1), (5, 3, 2), (5, 4, 3), (5, 1, 4)], mat=FORCE, ang=5, sh=0.8)
        k.lathe([(8, -2), (9, 0), (4, 2.4), (0, 2.4)], 14, mat=BRASS)
        k.lathe([(2.2, -22), (3, -12), (2.4, -2)], 10, mat=IRON)
        k.ball(7, (0, 0, -24), 10, 7, mat=FORCE)
    crossed(k, one, 28, 1.05, -6)


def WindingKey(k):
    windkey(k)
    k.lathe([(5, -8), (6, -6), (6, 6), (5, 8)], 12, mat=LEATHER)


def RivetGun(k):
    k.lathe([(9, -20), (10, -17), (10, 6), (7, 9), (5.4, 10), (5.4, 36), (7, 37), (7, 42), (3, 42), (3, 36)], 18, M=T(0, -6, 12) @ RX(-90), mat=BRASS)
    for y in (-20, -8, 2):
        k.torus(10.2, 1.4, M=T(0, y, 12) @ RX(90), seg=20, sides=5, mat=IRON)
    k.sweep(curve([(0, -14, 5), (0, -17, -12), (0, -24, -28)], 8), [5, 5.4, 5.8], 10, mat="PicWood", flat=0.7)
    k.torus(6, 1.4, M=T(0, -7, -4) @ RY(90), seg=16, sides=5, mat=IRON)
    k.lathe([(9, -5), (9, 5), (6, 6.4), (0, 6.4)], 18, M=T(0, 6, -3) @ RY(90), mat=IRON)            # drum of rivets
    for i in range(6):
        k.ball(3, (6.6, *(Vector((6, -3)) + Vector(polar(5.4, 60 * i)[:2]))), 7, 5, mat=BRASS)
    k.sweep([(0, -26, 12), (0, -34, 20)], 2.4, 7, mat=IRON)
    k.ball(6, (0, -35, 21), 9, 6, mat="PicWood")


def SpringHammer(k):
    k.sweep([(0, 0, -48), (0, 0, 20)], [3.0, 3.0, 3.4], 9, mat="PicWood")
    for i in range(5):
        k.torus(3.3, 0.8, (0, 0, -42 + 4 * i), seg=10, sides=4, mat="PicCord")
    k.lathe([(0, -52), (4.4, -50), (4, -46)], 10, mat=BRASS)
    k.box((15, 13, 17), (0, 0, 27), c=2, mat=BRASS)
    coil(k, 7.4, STEEL, 5, M=T(0, 15, 27) @ RX(90), t=1.8, wide=17)
    k.sweep([(0, 6, 27), (0, 24, 27)], 3, 8, mat=IRON)
    k.box((21, 12, 23), (0, 29, 27), c=2.4, mat=IRON)
    k.lathe([(7, 0), (7, 9), (4, 12), (0, 12)], 14, M=T(0, -6, 27) @ RX(90), mat=IRON)
    k.torus(3.6, 1.4, M=T(9, 0, 27) @ RY(90), seg=12, sides=5, mat=AMBER)


def SnuffLamp(k):
    placed(k, T(0, 0, -9) @ SC(1.35), lamp, 1.0, ROSE)
    b = k.mark()                                               # a snuffer hangs beside the flame
    k.lathe([(9, -9), (8, -4), (2, 7), (0, 8)], 16, mat=IRON)
    k.sweep(curve([(0, 0, 7), (0, 4, 18), (0, -10, 26), (0, -24, 21)], 11), 1.6, 6, mat=IRON)
    k.repeat(b, [T(12, 24, 12) @ RX(-12)], keep=False)


def ThrowingBelt(k):
    ring = [(17 * math.cos(a), 36 * math.sin(a), -9 * math.cos(a)) for a in [math.tau * i / 40 for i in range(41)]]
    k.sweep(ring, 6.2, 8, mat=LEATHER, flat=0.32, up=(1, 0, 0))
    k.box((5, 13, 14), (18, 0, -9), c=1.2, mat=BRASS)
    k.box((6, 7, 8), (18.6, 0, -9), c=0.6, mat=IRON)
    for a in (-62, -38, 38, 62):
        t = math.radians(a)
        b = k.mark()
        flat(k, [(-3, 0), (3, 0), (3.6, -17), (0, -29), (-3.6, -17)][::-1], 3, c=0.8, mat=STEEL)
        k.box((5, 9, 3), (0, 0, 1), c=0.5, mat=BRASS)
        k.sweep([(0, 0, 2), (0, 0, 13)], 2, 7, mat="PicWood")
        k.repeat(b, [T(19 * math.cos(t) + 3, 37 * math.sin(t), 2 - 9 * math.cos(t)) @ RX(-a * 0.10)], keep=False)


def ToolRoll(k):
    k.sheet(lambda u, v: (1.6 * math.sin(u * 14), (u - 0.5) * 72, lerp(-30, 24, v)), 30, 5, t=3, mat=CANVAS)
    k.sheet(lambda u, v: (4.4 + 1.8 * math.sin(u * 14), (u - 0.5) * 72, lerp(-31, -4, v)), 30, 4, t=2.4, mat=LEATHER)
    for y, build in ((-27, 0), (-13, 1), (1, 2), (15, 3), (28, 0)):
        if build == 0:                                         # screwdriver
            k.lathe([(3.6, 14), (4.6, 20), (4.4, 30), (0, 32)], 10, (4, y, 0), mat="PicWood")
            k.sweep([(4, y, -10), (4, y, 14)], 1.6, 6, mat=STEEL)
        elif build == 1:                                       # spanner
            flat(k, [(-2.4, -10), (2.4, -10), (2.6, 18), (7, 24), (6.4, 33), (2.4, 34), (2.4, 27), (-2.4, 27), (-2.4, 34), (-6.4, 33), (-7, 24), (-2.6, 18)], 4, at=(4, y, 0), c=0.8, mat=STEEL)
        elif build == 2:                                       # file
            flat(k, [(-2.8, -10), (2.8, -10), (3.4, 26), (0, 36), (-3.4, 26)], 3, at=(4, y, 0), c=0.4, mat=IRON)
        else:                                                  # small hammer
            k.sweep([(4, y, -10), (4, y, 28)], 1.8, 7, mat="PicWood")
            k.box((7, 16, 8), (4, y, 29), c=1, mat=STEEL)
    k.sweep([(9, -37, -17), (9, 37, -17)], 1.6, 6, mat="PicCord")


def GearCase(k):
    k.box((24, 60, 46), (-4, 0, -4), c=3, mat="PicWood")
    k.box((4, 52, 38), (8, 0, -4), c=1, mat=NIGHT)
    for y in (-28, 28):
        k.box((27, 6, 48), (-4, y, -4), c=1, mat=BRASS)
    cog(k, 17, 12, at=(12, -8, -3), thick=5)
    cog(k, 10.5, 8, at=(13, 15.4, 5), mat=STEEL, thick=5, turn=22, hub=BRASS)
    cog(k, 7, 7, at=(13, 13, -15), mat=BRASS, thick=4)
    k.torus(9, 2, M=T(-4, 0, 21) @ RY(90), seg=20, sides=6, mat=IRON)


# ---------------------------------------------------------------- Their heads

def head_wickblade(k):
    """Black hair brushed up, with one ashen lock, amber eyes, an orange scarf."""
    k.ball((20, 18, 27), (0, 0, 14), 18, 12, mat="PicSkin", sh=1.2)
    k.ball((24.6, 23, 25), (-2.8, 0, 18.6), 18, 11, mat="PicSoot")
    k.ball((15, 17.6, 21), (4.6, 0, 14.0), 18, 12, mat="PicSkin", sh=1.2)
    for row, (x0, z0, up) in enumerate(((8.4, 25.0, 8.6), (3.0, 28.0, 9.2), (-3.8, 28.6, 8.6))):    # tall tufts, brushed up
        for i in range(6 - row):
            y = (i - (5 - row) / 2) * 3.8
            tip = 0.92 + 0.16 * ((i + row) % 2)
            k.sweep(curve([(x0 - 0.05 * y * y, y, z0 - 0.055 * y * y), (x0 - 0.4 - 0.05 * y * y, y * 1.12 - 0.8, z0 + up * 0.66 - 0.05 * y * y), (x0 - 6.5, y * 1.2 - 3.4 - (i % 2), z0 + up * tip - 0.06 * y * y)], 7), [3.3, 2.9, 0.4], 7,
                    mat="PicAsh" if i == 3 - (row > 1) and row < 2 else "PicSoot", sh=(1.25, 0.95, 1.1)[(i + row) % 3])
    for s in (-1, 1):
        for i in range(3):                                     # rough at the sides
            k.sweep([(4 - 4 * i, s * 9.4, 24 - 2 * i), (3 - 5 * i, s * 11.4, 19.6 - 3 * i), (1 - 5 * i, s * 11.0, 15.4 - 3 * i)], [2.6, 2.2, 0.4], 6, mat="PicSoot", sh=1.1)
        k.ball((3.4, 2.6, 5), (0.8, s * 10.2, 14.4), 9, 6, mat="PicSkin", sh=1.15)
    for m in (-1, 1):                                          # amber eyes that do not glow
        k.ball((3.3, 4.6, 3.0), (10.5, m * 3.9, 16.2), 12, 8, mat="PicBone", sh=1.35)
        k.ball((2.0, 2.4, 2.6), (11.6, m * 3.8, 16.2), 9, 6, mat="PicGilt", sh=1.1)
        k.ball((1.4, 1.2, 1.5), (12.6, m * 3.8, 16.2), 8, 5, mat="PicNight")
        k.sweep([(12.0, m * 1.3, 18.5), (11.1, m * 6.8, 19.9)], [1.3, 0.7], 6, mat="PicSoot")
    k.sweep([(11.4, 0, 16.6), (13.4, 0, 11.8)], [1.1, 1.7], 7, mat="PicSkin", sh=1.3)
    k.sweep([(11.5, -2.8, 7.8), (12.2, 0, 7.5), (11.5, 3.0, 8.4)], [0.4, 0.7, 0.4], 6, mat=LEATHER, sh=0.7)
    k.lathe([(9.0, 5.4), (11.8, 4.6), (13.4, 1.4), (12.4, -3.4), (9, -5)], 24, mat="PicScarf", warp=lambda p: (p.x * 1.06, p.y, p.z + 0.12 * p.x + 0.7 * math.sin(0.5 * p.y + p.z)))
    k.lathe([(12, 0), (15.6, -3), (15, -8), (10, -10)], 24, mat="PicScarf", sh=0.8, warp=lambda p: (p.x * 1.05, p.y, p.z + 1.2 * math.sin(p.y)))
    for s in (0, 1):                                           # the ends of the scarf fly behind
        k.sheet(lambda u, v, s=s: (-9 - 7 * v, 10 + 15 * v, 1 - 8 * s + (u - 0.5) * 7 * (1 - 0.5 * v) + 4 * math.sin(v * 5 + s)), 3, 9, t=1.3, mat="PicScarf", sh=0.95 - 0.2 * s)


def head_clockwright(k):
    """Grey curls, goggles pushed up over the brow, brown skin, a cream collar."""
    skin = "PicBrown"
    k.ball((21, 20, 27), (0, 0, 14), 18, 12, mat=skin)
    k.ball((23, 22.6, 21), (-3.4, 0, 20.6), 16, 10, mat="PicCurl", sh=0.8)
    for i in range(64):                                        # curls over the skull, none before the brow
        t = (i + 0.5) / 64
        a, z = i * 2.39996, 1 - 1.15 * t
        r = math.sqrt(max(0.0, 1 - z * z))
        x, y = r * math.cos(a), r * math.sin(a)
        if x > 0.50 and z < 0.62 or z < 0.05 and x > 0.1:
            continue
        k.ball(5.4 + 1.5 * math.sin(i * 3.7), (-3.0 + 11.4 * x, 11.4 * y, 20.4 + 11.4 * z), 9, 6, mat="PicCurl", sh=(0.85, 1.1, 1.35)[i % 3])
    for s in (-1, 1):
        k.ball((3.4, 2.8, 5.2), (0.6, s * 10.8, 14.0), 9, 6, mat=skin)
        k.ball((3.3, 4.5, 3.0), (10.7, s * 4.0, 15.4), 12, 8, mat="PicBone", sh=1.35)
        k.ball((2.0, 2.2, 2.5), (11.8, s * 3.9, 15.4), 9, 6, mat="PicNight")
        k.sweep([(12.2, s * 1.7, 18.2), (12.0, s * 4.4, 19.1), (10.6, s * 7.0, 18.2)], [0.8, 1.1, 0.5], 6, mat="PicCurl", sh=0.75)
        m = T(11.4, s * 6.4, 25.4) @ RZ(s * 14) @ RY(72)        # goggles
        k.ring(5.4, 2.0, 7, M=m, seg=24, c=0.7, mat=BRASS)
        k.lathe([(4.4, 2.0), (2.4, 3.2), (0, 3.6)], 16, M=m, mat="PicLens")
        k.sweep(curve([(9.4, s * 11.6, 25.0), (2, s * 13.8, 23.4), (-9, s * 11.6, 21.8)], 8), 1.7, 6, mat=LEATHER)
    k.sweep([(14.2, -1.8, 26), (14.2, 1.8, 26)], 1.5, 6, mat=BRASS)
    k.sweep(curve([(11.6, 0, 15.4), (14.8, 0, 10.6), (12.4, 0, 9.4)], 6), [1.4, 2.4, 1.6], 8, mat=skin, sh=1.12)
    k.sweep(curve([(11.4, -3.8, 6.6), (12.4, 0, 5.2), (11.4, 3.8, 6.6)], 6), [0.4, 0.8, 0.4], 6, mat=LEATHER, sh=0.6)
    k.lathe([(9, 1), (13.4, -1), (14.4, -6), (10, -8)], 24, mat="PicCream", warp=lambda p: (p.x * 1.0, p.y, p.z - (3.0 if p.x > 9 and abs(p.y) < 4 else 0)))


def ClassWickblade(k):
    head_wickblade(k)


def ClassClockwright(k):
    head_clockwright(k)


def PortraitWickblade(k):
    head_wickblade(k)
    shoulders(k, "PicSlate", 26, 14)
    k.sweep(curve([(10, -20, -7), (16, -6, -16), (16, 6, -25), (11, 14, -34)], 9), 2.8, 6, mat=LEATHER, flat=0.5)
    for i in range(3):                                         # small knives on the strap
        placed(k, T(18, -8 + 7 * i, -15 - 7 * i) @ RX(-140) @ SC(0.26), knife, STEEL, None)
    for s in (-1, 1):
        k.lathe([(11, -7), (12, -3), (9, 3), (0, 5)], 16, M=T(0, s * 24, -11) @ RX(-s * 26), mat=LEATHER)
    placed(k, T(15, 31, -12) @ RX(-14) @ SC(0.95), knife)
    placed(k, T(17, -30, -16) @ RX(20) @ SC(0.95, -0.95, 0.95), knife)
    for s, y, z in ((1, 29, -22), (-1, -28, -26)):
        k.ball((9, 9, 8), (17, y, z), 12, 8, mat=LEATHER)


def PortraitClockwright(k):
    head_clockwright(k)
    shoulders(k, "PicCream", 32, 18)
    vest = lambda y, z: 19.6 * math.sqrt(max(0.0, 1 - (y / 33.5) ** 2)) * min(1.0, 0.60 + 0.030 * (-5 - z)) + 1.2
    for s in (-1, 1):                                          # the teal vest, open over the shirt, with its circles
        k.sheet(lambda u, v, s=s: (lambda y, z: (vest(y, z), y, z))(s * lerp(lerp(12.5, 1.6, min(1, v * 1.25)), 23, u), lerp(-7.5 - 2.5 * u, -34.4, v)), 10, 12, t=1.6, mat="PicVest")
        for y, z in ((17.6, -13.5), (11.2, -19.0), (19.6, -22.0), (8.4, -28.6), (16.4, -30.0)):
            k.torus(2.3, 0.45, M=T(vest(y, z) + 1.0, s * y, z) @ RZ(s * 24) @ RY(88), seg=16, sides=5, mat="PicGilt")
    for z in (-24, -31):
        k.lathe([(1.6, 0), (1.2, 1.2), (0, 1.5)], 8, M=T(vest(0, z) + 1.0, 0, z) @ RY(90), mat=BRASS)
    placed(k, T(13, 34, 4) @ RX(-10) @ SC(0.92), windkey)
    k.ball((9, 10, 9), (15, 33, -16), 12, 8, mat="PicBrown")
    b = k.mark()                                               # one of the mice sits on the other shoulder
    ClockworkMouse(k)
    k.repeat(b, [T(7, -24, -4) @ RX(-18) @ SC(0.40)], keep=False)


def ClockworkMouse(k):
    k.ball((24, 42, 29), (0, 0, 0), 18, 11, mat=BRASS)
    k.ball((14, 20, 15), (2, 21, 2), 12, 8, mat=BRASS)
    k.ball(4.4, (3, 31.6, 1), 8, 6, mat=IRON)
    for x in (-5, 6):
        k.lathe([(7, -1), (7.4, 0), (5, 1.4), (0, 0.8)], 14, M=T(x, 14, 14) @ RZ(20) @ RY(80), mat=STEEL)
    k.ball(4.6, (8.6, 24, 5), 8, 6, mat=EMBER)


# ---------------------------------------------------------------- Their keystones

def BleedingLight(k):
    medal(k)
    drop(k, T(6, 0, -5) @ SC(0.95), ROSE)
    flame(k, T(15, 0, -9) @ SC(0.42), AMBER, core=False)


def Afterimage(k):
    medal(k)
    for y, mat, x in ((-12, "PicStone", 2), (-3, PLUM, 5), (8, ROSE, 9)):
        k.ball((6, 12, 14), (x, y, 13), 12, 8, mat=mat)
        flat(k, [(y - 11, -21), (y + 11, -21), (y + 9, -2), (y + 4, 5), (y - 4, 5), (y - 9, -2)], 5, at=(x, 0, 0), c=1.6, mat=mat)


def NeverTheSame(k):
    medal(k)
    halo(k, 21, 1.6, 2, at=(3, 0, 0), mat=IRON)
    for i, mat in enumerate((EMBER, BRINE, VOLT, FORCE, ROSE)):
        y, z = polar(21, 90 - 72 * i)[:2]
        k.ball(11, (6, y, z), 12, 8, mat=mat)
    for a in range(0, 360, 60):
        flat(k, [(2, -2.6), (13, 0), (2, 2.6)], 4, at=(7, 0, 0), c=0.6, M=RX(a + 30), mat=AMBER)


def SecondShift(k):
    medal(k)
    cog(k, 17, 11, at=(6, 0, 0), thick=6)
    for a in (30, 210):
        crescent(k, 30, a, a + 112, 5.6, TEAL, at=(5, 0, 0), lean=0.55)
        p = Vector((5, *polar(27.4, a + 120)[:2]))
        flat(k, [(6.4, -5), (6.4, 5), (-6, 0)], 5, c=0.8, M=T(*p) @ RX(a + 120 - 90), mat=TEAL)


def TightSpring(k):
    medal(k)
    pts = []
    for i in range(97):                                        # a mainspring, wound to its limit
        a = math.tau * i / 24
        pts.append((6, (4 + 5.2 * i / 24) * math.cos(a), (4 + 5.2 * i / 24) * math.sin(a)))
    k.sweep(pts, 1.9, 6, mat=AMBER, flat=0.8)
    k.sweep([(6, 24.8, 0), (6, 30, -4)], 2.4, 6, mat=BRASS)
    k.lathe([(4, 4), (4, 10), (0, 11)], 12, M=RY(90), mat=IRON)


def CommonCentre(k):
    medal(k)
    k.ball(15, (8, 0, 0), 14, 9, mat=AMBER)
    for i in range(6):
        a = 60 * i + 30
        y, z = polar(25, a)[:2]
        k.sweep([(5, *polar(6, a)[:2]), (5, y, z)], 1.4, 6, mat=BRASS)
        cog(k, 7, 7, at=(6, y, z), thick=4, mat=BRASS if i % 2 else STEEL)


# ---------------------------------------------------------------- What goes where

SPELL2 = {                   # name: (builder, yaw of the camera, pitch, roll of the picture)
    "MaulSwing": (MaulSwing, 10, 8, 0), "AnchorToss": (AnchorToss, 12, 8, 0), "BellSlam": (BellSlam, 14, 26, 0), "BreakerCharge": (BreakerCharge, 10, 8, 0),
    "BrassGuard": (BrassGuard, 20, 12, 0), "Riptide": (Riptide, 10, 14, 0), "DeepToll": (DeepToll, 10, 2, 0), "FaultLine": (FaultLine, 0, 42, 0),
    "BarbShot": (BarbShot, 12, 10, 0), "FanVolley": (FanVolley, 6, 8, 0), "ReelSnare": (ReelSnare, 12, 42, 0), "HoundCall": (HoundCall, 14, 6, 0),
    "SmokeLamp": (SmokeLamp, 14, 8, 0), "PinningHarpoon": (PinningHarpoon, 12, 20, 0), "GullFlock": (GullFlock, 8, 4, 0), "BarbRain": (BarbRain, 8, 22, 0),
}
ITEM2 = {
    "ClapperMaul": (ClapperMaul, 20, 10, -38), "AnchorHook": (AnchorHook, 18, 8, -24), "BellHammer": (BellHammer, 22, 10, -30),
    "TowerPlate": (TowerPlate, 30, 10, 0), "BrassBuckler": (BrassBuckler, 34, 14, 0), "ReelBow": (ReelBow, 22, 8, -24),
    "HarpoonGun": (HarpoonGun, 18, 10, 26), "TwinCrossbow": (TwinCrossbow, 24, 52, 24), "BarbQuiver": (BarbQuiver, 16, 8, 0),
    "HuntersHorn": (HuntersHorn, 18, 8, 0),
    "WickCap": (WickCap, 28, 12, 0), "BarnacleHelm": (BarnacleHelm, 30, 10, 0), "NetmendersVest": (NetmendersVest, 16, 8, 0),
    "BoilerplateCoat": (BoilerplateCoat, 16, 8, 0), "LinesmansGrips": (LinesmansGrips, 10, 8, 0), "HaulersGauntlets": (HaulersGauntlets, 10, 8, 0),
    "LeadSoles": (LeadSoles, 48, 22, 0), "GullfootBoots": (GullfootBoots, 46, 24, 0), "HawserRing": (HawserRing, 24, 18, 0),
}
CLASS2 = {"Wizard": (ClassWizard, 24, 6, 0), "Bellwarden": (ClassBellwarden, 20, 6, 0), "Harrier": (ClassHarrier, 24, 6, 0)}
KEYSTONE2 = {n: (f, 12, 6, 0) for n, f in (("Everburning", Everburning), ("DeepCurrent", DeepCurrent), ("GlassMind", GlassMind), ("Unmoved", Unmoved),
             ("Resonance", Resonance), ("HighWater", HighWater), ("PackBond", PackBond), ("ColdPatience", ColdPatience), ("QuickReel", QuickReel))}
PORTRAIT2 = {"Wizard": (PortraitWizard, 20, 5, 0), "Bellwarden": (PortraitBellwarden, 18, 5, 0), "Harrier": (PortraitHarrier, 16, 4, 0)}
BOUNTY2 = {"FellFoes": (FellFoes, 14, 4, 0), "FellElites": (FellElites, 14, 10, 0), "SmashThings": (SmashThings, 16, 20, 0), "OpenChests": (OpenChests, 26, 24, 0),
           "BeastHunt": (BeastHunt, 10, 4, 0), "SwiftDescent": (SwiftDescent, 14, 10, 0)}
STAT2 = {n: (f, 16, 8, 0) for n, f in (("Power", StatPower), ("Weapon", StatWeapon), ("Force", StatForce), ("Ember", StatEmber), ("Brine", StatBrine),
         ("Volt", StatVolt), ("Crit", StatCrit), ("Haste", StatHaste), ("Cooldown", StatCooldown), ("Health", StatHealth), ("Armour", StatArmour),
         ("Mana", StatMana), ("Move", StatMove), ("Dodge", StatDodge), ("Luck", StatLuck), ("Ranks", StatRanks))}
LENS3 = {n: (globals()["Lens" + n], 14, 8, 0) for n in ("Broad", "Long", "Split", "Swift", "Heavy", "Thrifty", "Hungry", "Echo", "Ember", "Brine", "Volt",
         "Gather", "Shatter", "Guard", "Force", "Frost", "Venom", "Shade", "Radiance", "Earth", "Wind")}
OMEN3 = {n: (globals()["Omen" + n], 10, 6, 0) for n in ("FloodedFloor", "LongNight", "Swarming", "GlassBones", "HungryDark", "IronShoal", "SwiftTide", "QuietBells")}
TAB3 = {"Satchel": (TabSatchel, 16, 10, 0), "Spells": (TabSpells, 18, 8, 0), "Lenses": (TabLenses, 12, 6, 0), "Attributes": (TabAttributes, 16, 6, 0),
        "Masteries": (TabMasteries, 10, 4, 0), "Bench": (TabBench, 20, 14, 0), "Trader": (TabTrader, 14, 12, 0), "LensGrinder": (TabLensGrinder, 16, 8, 0),
        "Bell": (TabBell, 12, 6, 0), "Stash": (TabStash, 24, 18, 0), "Contracts": (TabContracts, 14, 6, 0)}
CONTRACT3 = {"FindSecrets": (ContractFindSecrets, 12, 8, 0), "BossWithoutTonic": (ContractBossWithoutTonic, 12, 6, 0)}
SPELL2.update({n: (globals()[n], *view) for n, view in {
    "WickCut": (12, 8, 0), "FlickerStep": (8, 4, 0), "LampToss": (14, 8, 0), "HeelTurn": (8, 8, 0), "GutterOut": (14, 8, 0), "HookAndPull": (12, 8, 0),
    "ThousandWicks": (8, 4, 0), "LastLight": (8, 4, 0), "RivetShot": (12, 8, 0), "SpitterTurret": (12, 14, 0), "ClockworkMice": (14, 12, 0), "CoilPost": (10, 8, 0),
    "Overwind": (14, 8, 0), "WalkingEngine": (18, 10, 0), "MagnetCrank": (14, 6, 0), "GreatOrrery": (10, 14, 0)}.items()})
ITEM2.update({"WickKnives": (WickKnives, 16, 8, 0), "HookKnives": (HookKnives, 16, 8, 0), "GlassStilettos": (GlassStilettos, 18, 8, 0), "WindingKey": (WindingKey, 20, 8, -34),
              "RivetGun": (RivetGun, 20, 8, 0), "SpringHammer": (SpringHammer, 22, 8, -30), "SnuffLamp": (SnuffLamp, 18, 8, 0), "ThrowingBelt": (ThrowingBelt, 10, 18, 0),
              "ToolRoll": (ToolRoll, 14, 8, 0), "GearCase": (GearCase, 20, 12, 0)})
CLASS2.update({"Wickblade": (ClassWickblade, 24, 6, 0), "Clockwright": (ClassClockwright, 22, 6, 0)})
KEYSTONE2.update({n: (f, 12, 6, 0) for n, f in (("BleedingLight", BleedingLight), ("Afterimage", Afterimage), ("NeverTheSame", NeverTheSame),
                  ("SecondShift", SecondShift), ("TightSpring", TightSpring), ("CommonCentre", CommonCentre))})
PORTRAIT2.update({"Wickblade": (PortraitWickblade, 18, 4, 0), "Clockwright": (PortraitClockwright, 16, 5, 0)})
KINDS = {"spell": ("T_Spell_", SPELL2), "item": ("T_Item_", ITEM2), "class": ("T_Class_", CLASS2), "keystone": ("T_Keystone_", KEYSTONE2),
         "bounty": ("T_Bounty_", BOUNTY2), "stat": ("T_Stat_", STAT2),
         "lens": ("T_Lens_", LENS3), "omen": ("T_Omen_", OMEN3), "tab": ("T_Tab_", TAB3), "contract": ("T_Contract_", CONTRACT3)}
PORTRAIT_SIZE = 512


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=os.path.join(kc.ROOT, "Art", "Export"))
    ap.add_argument("--only", default="")
    ap.add_argument("--kind", default="")
    ap.add_argument("--sheet", default="")
    ap.add_argument("--samples", type=int, default=96)
    args = ap.parse_args(argv)
    start = time.time()
    os.makedirs(args.out, exist_ok=True)
    only = {n for n in args.only.split(",") if n}
    kinds = [n for n in args.kind.split(",") if n] or [*KINDS, "portrait"]
    jobs = []
    portraits = [("T_Portrait_" + n, (*v, BRASS)) for n, v in PORTRAIT2.items() if not only or "T_Portrait_" + n in only] if "portrait" in kinds else []
    for kind in kinds:
        if kind == "portrait":
            continue
        prefix, rows = KINDS[kind]
        jobs += [(prefix + n, (*v, BRASS)) for n, v in rows.items() if not only or n in only or prefix + n in only]
    bad = ki.render_icons(jobs, args.out, args.sheet, samples=args.samples, columns=10) if jobs else []
    if portraits:
        extra = args.sheet.replace(".png", "_portraits.png") if args.sheet else ""
        bad += ki.render_icons(portraits, args.out, extra, size=PORTRAIT_SIZE, samples=args.samples, columns=3)
    print(f"ICONS2 {len(jobs) + len(portraits)} pictures in {time.time() - start:.0f} s")
    for line in bad:
        print("PROBLEM", line)
    if bad:
        raise SystemExit("some icons have problems")


main()
