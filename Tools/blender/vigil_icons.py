"""Vigil emblems, skill routes, class pairings and achievement pins.
Run in Blender in the project root, for example
  blender -b --factory-startup -t 4 --python-exit-code 7 -P Tools/blender/vigil_icons.py -- --samples 24
Regenerates only Vigil art; UE import uses Saved/vigil_hero_icons.txt and Tools/ue_vigil.py.
"""
from pathlib import Path
import argparse
import math
import os
import sys
import json
import time

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import art4b_icons_core as C
from art4b_icons_core import T, SC, RX, RY, RZ, polar, flat, crescent, halo, clash, star, rod, mote, placed
from art4b_icons_core import BRASS, IRON, SILVER, STEEL, IVORY, PALE, AMBER, NIGHT, BONE, EMBER

ROOT = Path(C.kc.ROOT)
HEROES = ["Wizard","Bellwarden","Harrier","Wickblade","Clockwright","Tidecaller","Ashsmith","Thornkeeper","Stormrunner","Gravebinder"]
SPELLS = [
    "SaltNeedle BoreWave SoundingBell Undertow FoamMantle RimeLattice Moonwell DrowningSky".split(),
    "ForgeBlow Crucible CinderFan AnvilDrop IronApron Quench FurnaceMarch WhiteHeat".split(),
    "BriarArrow BramblePatch SeedBurst SporeFlight Barkskin RootKnot WildOrchard CanopyFall".split(),
    "ArcKnife ForkedSky Cloudburst FlashLine StaticVeil Thunderclap BallLightning SkyBreak".split(),
    "SoulThread WakeFlame BoneChime PaleRiders Shroud MourningPool LastRites FuneralPyre".split(),
]
STONES = [
    "TideTurn Breakwater Downswell".split(),
    "RedMetal SootCoat HammerSong".split(),
    "DeepRoots WildGraft GreenHarvest".split(),
    "LiveCurrent RunningStart StormEye".split(),
    "LongVigil Pallbearer BoneChorus".split(),
]
GOALS = {
    "NeedleShoal": "SaltNeedle",
    "TidePrison": "RimeLattice",
    "TideRoar": "BoreWave",
    "TideCrown": "DrowningSky",
    "CoalSweep": "CinderFan",
    "AnvilCrowd": "AnvilDrop",
    "SteamRoom": "Quench",
    "ForgeCrown": "WhiteHeat",
    "BriarRain": "BriarArrow",
    "RootLine": "RootKnot",
    "SeedGather": "SeedBurst",
    "BriarCrown": "CanopyFall",
    "ArcHunt": "ArcKnife",
    "FlashThrough": "FlashLine",
    "ForkedRoad": "ForkedSky",
    "SkyCrown": "SkyBreak",
    "SoulHunter": "SoulThread",
    "ChimeCall": "BoneChime",
    "SoulOffering": "LastRites",
    "SoulCrown": "FuneralPyre",
}
TINT = [
    (1.00, 0.66, 0.19), (0.91, 0.40, 0.06), (0.46, 0.80, 0.23), (0.98, 0.32, 0.39), (0.28, 0.80, 0.70),
    (0.02, 0.83, 0.93), (1.00, 0.22, 0.03), (0.37, 0.85, 0.08), (0.11, 0.41, 1.00), (0.77, 0.22, 1.00),
]
COL = ["Vigil" + hero for hero in HEROES]
for i, hue in enumerate(TINT):
    C.kc.MATS[COL[i]] = (hue, 0.28, 0.0, 0.65)
    C.kc.MATS["IcPlate" + HEROES[i]] = (tuple(0.023 + x * 0.10 for x in hue), 0.34, 0.22, 0.0)
    C.GLOWING.add(COL[i])


def dot(k, x, y, z, r, mat):
    k.ball(2 * r, (x, y, z), mat=mat)


def bits(k, mat, angles, radius=34, x=2):
    for i, a in enumerate(angles):
        y, z = polar(radius, a)[:2]
        star(k, 5.3 if i % 2 == 0 else 3.2, 1.3, 4, T(x, y, z), mat, thick=3.0)


def jewel(k, mat, x, y, z, size=1.0, angle=0):
    # The bevel on the front of a six-sided gem catches twice as much light as the back.
    points = [(6, 0, 0), (-4, 0, 0), (0, 0, 18), (0, 7, 2), (0, 5, -9), (0, 0, -14), (0, -6, -9), (0, -7, 2)]
    faces = []
    for i in range(6):
        a, b = 2 + i, 2 + (i + 1) % 6
        faces += [(0, b, a), (1, a, b)]
    k.put(points, faces, M=T(x, y, z) @ RX(angle) @ SC(size), mat=mat, ang=4)


def flash(k, mat, M):
    flat(k, [(9, 36), (-20, -2), (-5, -2), (-14, -35), (21, 7), (3, 6), (21, 36)],
         7, c=1.0, M=M, mat=mat)


def leaf(k, mat, M):
    # A raised rib and folded surfaces keep the leaf recognisable at HUD size.
    rim = [(0, -13, -3), (1, -9, 9), (0, 0, 22), (1, 11, 5), (0, 12, -7), (0, 0, -15)]
    faces = []
    for i in range(6):
        a, b = i + 2, (i + 1) % 6 + 2
        faces += [(0, b, a), (1, a, b)]
    k.put([(5, 0, -2), (-3, 0, -2)] + rim, faces, M=M, mat=mat, ang=8)
    k.sweep([(2, 0, -19), (5.5, 0, -3), (2, 0, 13)], [1.9, 1.2, 0.2], 7, mat=IVORY, M=M)


def shield(k, mat):
    outline = [(0, 35), (30, 25), (29, -7), (22, -24), (0, -38), (-22, -24), (-29, -7), (-30, 25)]
    flat(k, outline, 10, c=2, mat=BRASS)
    flat(k, outline, 8, M=T(4, 0, 0) @ SC(0.87), c=1.5, mat=NIGHT)
    flat(k, outline, 5, M=T(7, 0, 0) @ SC(0.72), c=1.1, mat=mat)


def hammer(k, mat):
    rod(k, (0, 0, -35), (0, 0, 22), 4.5, 'PicWood')
    for z in [-35, -27, 11, 31]:
        k.lathe([(4, 0), (6, 1), (6, 4), (4, 5)], at=(0, 0, z), mat=BRASS)
    k.box((18, 46, 22), (0, 0, 21), c=3.6, mat=IRON)
    for sign in [-1, 1]:
        k.box((21, 10, 27), (0, sign * 24, 21), c=2.0, mat=STEEL)
        k.box((20, 4, 25), (0, sign * 17, 21), c=1.0, mat=mat)
    star(k, 9, 4, 4, T(10, 0, 21), AMBER)


def anvil(k):
    flat(k, [(-39, 15), (33, 15), (33, 3), (22, 1), (13, -6), (14, -13), (24, -17), (24, -21),
             (-20, -21), (-20, -17), (-8, -12), (-8, -6), (-14, -2), (-23, -2)], 21, c=2.0, mat=STEEL)
    k.box((22, 65, 5), (0, -1, 16), c=1.2, mat=IRON)
    star(k, 9, 3, 4, T(11, 3, 1), AMBER)


def ribs(k, mat, n=3):
    for j in range(n):
        crescent(k, 21 + 9 * j, -46, 64, 5, mat, at=(1, 0, 2), thick=6)
        crescent(k, 21 + 9 * j, 118, 223, 5, mat, at=(1, 0, 2), thick=6)


def emblem(k, i, j):
    mat = COL[i]
    if i == 5:                                      # Tidecaller
        if j == 0:
            jewel(k, mat, 0, 5, 4, 2.0, -39)
            C.streaks(k, [(-7, -18, 24), (4, -13, 31), (-15, -2, 26)], 'IcIce', r=2.5, angle=-132)
            bits(k, AMBER, [79, 4, 150])
        if j == 1:
            C.wavecrest(k, SC(0.88), mat, 'IcIce')
            bits(k, mat, [48, 84, 109])
        if j == 2:
            ribs(k, mat, 3)
            placed(k, RX(-14) @ SC(0.93), C.bell)
            dot(k, 13, 0, 4, 4.5, 'IcIce')
        if j == 3:
            for a in [0, 120, 240]:
                crescent(k, 37, a + 8, a + 151, 15, mat, thick=8, lean=0.5)
            jewel(k, 'IcIce', 9, 0, 0, 1.1)
        if j == 4:
            shield(k, mat)
            C.drop(k, T(13, 0, -4) @ SC(0.83), 'IcIce')
        if j == 5:
            for q in range(-2, 3):
                jewel(k, 'IcIce' if q % 2 else mat, 4 - abs(q) * 3, q * 13, -5 * abs(q), 1.5 - abs(q) * 0.19, -q * 14)
            crescent(k, 31, 206, 336, 9, 'IcIce', at=(9, 0, 1), thick=6)
        if j == 6:
            crescent(k, 25, 76, 296, 14, 'IcIce', at=(4, 1, 8), thick=12, lean=0.55)
            star(k, 14, 4.5, 4, T(6, 14, 10), AMBER)
            C.ripples(k, [(34, 4, 1.0), (21, 3, 0.75)], -21, mat)
        if j == 7:
            C.cloud(k, [(-19, 21, 24, 0.85), (0, 27, 31, 1.0), (20, 22, 22, 0.9)], 'IcIce')
            for q in [-1, 0, 1]:
                jewel(k, mat, 6, q * 20, -8 - (q == 0) * 8, 1.0, 171)
        if j == 8:
            for a in [0, 180]:
                C.arcarrow(k, 34, a + 5, a + 165, mat, w=5, head=15)
            C.drop(k, T(2, 0, -4) @ SC(0.91), 'IcIce')
        if j == 9:
            placed(k, T(1, 0, 7) @ SC(1.05), C.anchor, SILVER)
            C.wavecrest(k, T(14, 0, -13) @ SC(0.67), mat, 'IcIce')
        if j == 10:
            C.arrow(k, (0, 35), (0, -21), 'IcIce', r=5, head=23, at=6)
            crescent(k, 38, 188, 352, 12, mat, thick=8)
            bits(k, mat, [32, 67, 119, 147])
    if i == 6:                                      # Ashsmith
        if j == 0:
            placed(k, RX(-32), hammer, mat)
            C.streaks(k, [(-13, 6, 25), (-17, -3, 24)], mat, 3, 172)
        if j == 1:
            k.lathe([(0, -27), (17, -27), (29, -4), (30, 0), (24, 2), (0, 2)], 18, mat=IRON)
            k.torus(28, 3, (0, 0, 1), mat=BRASS)
            C.flame(k, T(0, 0, 13), mat, tall=0.8)
            clash(k, (25, 0, -13), 9)
        if j == 2:
            for a in [32, 61, 90, 119, 148]:
                y, z = polar(48, a)[:2]
                mote(k, (0, y, z - 32), (0, y, z), 6.0, 42, mat, AMBER)
            clash(k, (5, 0, -30), 13, mat)
        if j == 3:
            placed(k, T(3, 0, -3), anvil)
            C.streaks(k, [(-18, 15, 20), (0, 18, 25), (16, 16, 23)], mat, 2.6, 90)
            clash(k, (9, -18, -24), 14, AMBER)
        if j == 4:
            shield(k, IRON)
            C.flame(k, T(15, 0, -4) @ SC(0.88), mat)
            for s in [-1, 1]:
                dot(k, 10, s * 21, 18, 3.8, AMBER)
        if j == 5:
            placed(k, T(1, 0, -10) @ SC(0.83), anvil)
            C.drop(k, T(11, 0, 15) @ SC(0.82), COL[5])
            for s in [-1, 1]:
                C.flame(k, T(5, 23 * s, 3) @ RX(-14 * s) @ SC(0.54), mat)
        if j == 6:
            for s in [-1, 1]:
                k.ball((9, 20, 34), (1, 13 * s, 10 * s), M=RX(s * 12), mat=AMBER)
                dot(k, 1, 13 * s, 10 * s - 23, 7, mat)
                C.flame(k, T(-3, 14 * s, 10 * s + 16) @ SC(0.69), mat)
        if j == 7:
            star(k, 44, 22, 11, T(-9, 0, 0), mat, thick=14)
            star(k, 30, 16, 8, T(-2, 0, 0), AMBER, thick=12)
            C.flame(k, T(9, 0, -4), 'IcWhite', tall=0.85, core=False)
        if j == 8:
            placed(k, T(0, 0, -7), anvil)
            C.flame(k, T(0, 1, 15) @ SC(0.89), mat)
            k.box((15, 55, 8), (6, 0, 12), c=1.6, mat=mat)
        if j == 9:
            halo(k, 32, 11, thick=7, mat=IRON)
            C.flame(k, T(4, 0, -7) @ SC(1.07), mat)
            bits(k, AMBER, [4, 46, 90, 136, 180, 225, 270, 315], 35)
        if j == 10:
            for s in [-1, 1]:
                placed(k, T(s * 6, s * 6, 0) @ RX(-s * 39) @ SC(0.83), hammer, mat)
            clash(k, (14, 0, -5), 16, AMBER)
    if i == 7:                                      # Thornkeeper
        if j == 0:
            C.bolt(k, C.across(42, size=1.58), head=mat, shaft=BRASS)
            for s in [-1, 1]:
                leaf(k, mat, T(6, s * 12, -s * 12) @ RX(-42 + s * 71) @ SC(0.67))
        if j == 1:
            for s in [-1, 1]:
                crescent(k, 29, -146 if s < 0 else -34, -14 if s < 0 else 146, 9, 'IcLeaf', thick=7)
                leaf(k, mat, T(2, 20 * s, 7) @ RX(-42 * s) @ SC(0.94))
                jewel(k, IVORY, 0, 13 * s, -19, 0.67, -19 * s)
            leaf(k, mat, T(6, 0, 0) @ SC(1.17))
        if j == 2:
            star(k, 43, 16, 9, T(0, 0, 0), EMBER)
            for a in range(0, 360, 72):
                y, z = polar(21, a + 18)[:2]
                leaf(k, mat, T(9, y, z) @ RX(a - 72) @ SC(0.67))
            dot(k, 16, 0, 0, 9, AMBER)
        if j == 3:
            for q in [-1, 0, 1]:
                mote(k, (0, 26 - 13 * abs(q), q * 22), (0, 1, q * 0.32), 8, 51, mat, AMBER)
            bits(k, IVORY, [107, 156, 210, 285, 47])
        if j == 4:
            shield(k, 'PicWood')
            for a in [-55, -18, 18, 55]:
                leaf(k, mat, T(12, 0, -3) @ RX(a) @ T(0, 0, 7) @ SC(0.80))
            dot(k, 15, 0, -11, 6, AMBER)
        if j == 5:
            for i2 in [-1, 1]:
                pts = [(5 * math.cos(q * 0.31) * i2, q, 12 * math.sin(q * 0.166) * i2) for q in range(-38, 39, 2)]
                k.sweep(pts, [0.7, 5, 5, 0.7], mat=mat if i2 < 0 else 'IcLeaf')
                leaf(k, mat, T(6, 13 * i2, 18 * i2) @ RX(-32 if i2 > 0 else 148) @ SC(0.72))
        if j == 6:
            for a in [-53, 0, 53]:
                rod(k, (-3, 0, -35), (-3, 24 * a / 53, 21), 4, 'PicWood')
                leaf(k, mat, T(3, -23 * a / 53, 13 - abs(a) / 5) @ RX(a) @ SC(0.95))
            dot(k, 7, 0, -12, 7, AMBER)
        if j == 7:
            for q in [-1, 0, 1]:
                leaf(k, mat, T(0, q * 21, 19 - 11 * abs(q)) @ RX(-72 * q) @ SC(0.82))
                C.flame(k, T(7, q * 18, -11 - 8 * abs(q)) @ SC(0.76), EMBER)
        if j == 8:
            for q in range(-2, 3):
                k.sweep([(0, 0, 12), (0, q * 7, -9), (2, q * 16, -19), (3, q * 14, -35 + abs(q) * 5)], [5, 4, 2, 0.3], mat=BRASS)
            for q in [-1, 0, 1]:
                leaf(k, mat, T(5, q * 15, 16 - 8 * abs(q)) @ RX(-55 * q) @ SC(0.9))
        if j == 9:
            C.heart(k, 1.59, mat)
            leaf(k, AMBER, T(10, 14, 19) @ RX(-45) @ SC(0.81))
            crescent(k, 34, 103, 286, 7, 'IcLeaf', thick=9)
        if j == 10:
            for a in [44, 90, 136]:
                C.bolt(k, C.across(a, size=1.35), head=mat, shaft=BRASS)
            leaf(k, mat, T(7, 0, -7) @ RX(-18) @ SC(0.9))
    if i == 8:                                      # Stormrunner
        if j == 0:
            placed(k, T(0, 0, -4) @ RX(-42) @ SC(1.22), C.knife, SILVER, mat)
            crescent(k, 37, 82, 215, 12, mat, thick=6)
            C.zig(k, (5, 29, 15), (5, 1, -26), 'IcWhite', r=2)
        if j == 1:
            for y, z in [(0, -34), (-32, -9), (31, -6)]:
                C.zig(k, (0, 0, 29), (3, y, z), mat, r=4, n=4, amp=6)
                clash(k, (3, y, z), 9, 'IcWhite', n=5)
            dot(k, 6, 0, 26, 8, AMBER)
        if j == 2:
            C.cloud(k, [(-19, 14, 25, 0.9), (1, 22, 36, 0.9), (18, 14, 24, 1.0)], 'IcIce')
            flash(k, mat, T(14, 0, -8) @ SC(0.77))
            for q in [-1, 1]:
                C.drop(k, T(0, q * 22, -20) @ SC(0.5), COL[5])
        if j == 3:
            flash(k, mat, T(6, 5, 3) @ RX(54) @ SC(1.25))
            C.streaks(k, [(-7, 13, 34), (11, -12, 39)], 'IcIce', 2.6, 181)
            clash(k, (3, 35, 0), 13, 'IcWhite', n=6)
        if j == 4:
            shield(k, mat)
            flash(k, 'IcWhite', T(14, 0, 0) @ SC(0.68))
        if j == 5:
            ribs(k, mat, 3)
            star(k, 23, 10, 7, T(10, 0, 0), 'IcWhite')
            dot(k, 12, 0, 0, 8, AMBER)
        if j == 6:
            dot(k, 1, 0, 0, 21, mat)
            for q in range(0, 360, 60):
                a = polar(19, q)
                b = polar(39, q + 15)
                C.zig(k, (11, *a[:2]), (5, *b[:2]), 'IcIce', r=2.8, n=3, amp=4.4)
            star(k, 13, 6, 5, T(20, 0, 0), 'IcWhite')
        if j == 7:
            for q in [-1, 0, 1]:
                flash(k, 'IcWhite' if q == 0 else mat, T(6 - abs(q) * 8, q * 19, -abs(q) * 4) @ RX(-q * 12) @ SC(0.85 - abs(q) * 0.19))
            crescent(k, 37, 205, 327, 8, mat, thick=8)
        if j == 8:
            for a in range(0, 360, 120):
                C.arcarrow(k, 37, a, a + 102, 'IcIce', w=4)
            flash(k, mat, T(3, 0, 0) @ SC(0.81))
        if j == 9:
            C.streaks(k, [(25, 17, 45), (14, -18, 45), (5, 1, 40)], mat, r=4, angle=180)
            for y in [-8, 17]:
                flat(k, [(y - 11, -27), (y + 14, 0), (y - 11, 27), (y - 5, 0)], 7, at=(6, 0, 0), c=1.3, mat='IcIce')
        if j == 10:
            flat(k, [(-44, 0), (-23, 16), (0, 24), (23, 16), (44, 0), (23, -16), (0, -24), (-23, -16)], 7, mat=mat)
            dot(k, 6, 0, 0, 20, NIGHT)
            flash(k, 'IcWhite', T(28, 0, 0) @ SC(0.5))
    if i == 9:                                      # Gravebinder
        if j == 0:
            for q in [-1, 1]:
                k.sweep([(3, y, q * 8 * math.sin(y / 9) + y * 0.50) for y in range(-34, 36, 2)], [2, 3, 2], mat=mat)
                dot(k, 4, q * 34, q * 17, 7, 'IcWhite')
            C.skull(k, SC(0.93), eyes=NIGHT)
        if j == 1:
            C.flame(k, T(0, 0, 7) @ SC(1.34), mat, core=False)
            C.skull(k, T(16, 0, -9) @ SC(1.1), eyes=mat)
        if j == 2:
            placed(k, RX(12) @ SC(1.07), C.bell, IVORY, False)
            C.skull(k, T(12, 0, -18) @ SC(0.84), eyes=mat)
            ribs(k, mat, 2)
        if j == 3:
            for q in [-1, 0, 1]:
                mote(k, (2, 15 - 16 * abs(q), q * 22), (0, 1, 0.1), 9.8, 40, mat, 'IcWhite')
                C.skull(k, T(11, 15 - 16 * abs(q), q * 22) @ SC(0.64), eyes=mat)
        if j == 4:
            shield(k, mat)
            C.skull(k, T(14, 0, 0) @ SC(1.04))
        if j == 5:
            C.ripples(k, [(37, 5, 1.0), (25, 5, 0.8)], -15, mat)
            C.skull(k, T(0, 0, 7) @ SC(1.23), eyes=mat)
            bits(k, 'IcIce', [151, 110, 37, 3], 31)
        if j == 6:
            C.skull(k, T(0, 0, -10) @ SC(1.42), eyes=mat)
            halo(k, 26, 5, 4, (-8, 0, 7), mat=AMBER)
            jewel(k, mat, 19, 0, 21, 1.0)
        if j == 7:
            for q in [-1, 0, 1]:
                C.flame(k, T(0, q * 19, 18 - 11 * abs(q)) @ SC(0.84), EMBER if q == 0 else mat)
            for q in [-1, 1]:
                rod(k, (-4 * q, -29, -19 + q * 9), (-4 * q, 29, -19 - q * 9), 5, BONE)
            C.skull(k, T(10, 0, -9) @ SC(1.19), eyes=mat)
        if j == 8:
            placed(k, T(0, 0, 0) @ SC(1.25), C.lamp, glow=mat)
            for i2 in range(8):
                y, z = polar(37, i2 * 45 + 22.5)[:2]
                dot(k, 0, y, z, 4.7, mat if i2 % 2 else 'IcWhite')
        if j == 9:
            C.heart(k, 1.59, mat)
            C.skull(k, T(9, 0, 0) @ SC(1.05), eyes=mat)
            bits(k, AMBER, [82, 126, 33, 7, 170, 229, 275])
        if j == 10:
            for q in [-1, 1]:
                C.skull(k, T(-4, q * 23, 9) @ RX(-q * 13) @ SC(0.83), eyes=mat)
            C.skull(k, T(4, 0, -6) @ SC(1.15), eyes=mat)
            crescent(k, 38, 203, 337, 8, mat, thick=8)


def mark(k, i):
    if i == 0:
        placed(k, SC(1.22), C.lamp, glow=COL[i])
    elif i == 1:
        placed(k, SC(1.15), C.bell)
    elif i == 2:
        C.bolt(k, C.across(47, size=1.46), head=COL[i])
        crescent(k, 32, 142, 305, 7, BRASS)
    elif i == 3:
        placed(k, RX(-41), C.knife, IVORY, COL[i])
        placed(k, RX(41), C.knife, IVORY, COL[i])
    elif i == 4:
        C.cog(k, 31, 9, mat=BRASS)
        dot(k, 7, 0, 0, 8, COL[i])
    elif i == 5:
        C.wavecrest(k, SC(0.83), COL[i], 'IcIce')
    elif i == 6:
        placed(k, RX(-33) @ SC(0.89), hammer, COL[i])
    elif i == 7:
        leaf(k, COL[i], RX(-26) @ SC(1.67))
    elif i == 8:
        flash(k, COL[i], SC(0.96))
    else:
        C.skull(k, T(0, 0, -4) @ SC(1.53), eyes=COL[i])


def pair(k, a, b):
    # The larger, left seal always belongs to the primary class.
    for who, size, x, y, z in [(a, 1.0, -9, -16, 10), (b, 0.81, 7, 21, -13)]:
        circle = [polar(34 * size, t)[:2] for t in range(0, 360, 12)]
        flat(k, circle, 7, at=(x, y, z), c=1.3, mat="IcPlate" + HEROES[who])
        halo(k, 35 * size, 4.5 * size, 7, (x + 1, y, z), mat=BRASS)
        halo(k, 31 * size, 1.9 * size, 3, (x + 4, y, z), mat=COL[who])
        placed(k, T(x + 8, y, z) @ SC(size * 0.65), mark, who)
    star(k, 8, 3, 4, T(25, -2, -6), AMBER)


def path(k, i, j, side):
    mat = COL[i]
    # Different branching silhouettes. One loop above and left, or two slashes below and right.
    placed(k, T(1, 3 if side else -3, -3 if side else 3) @ SC(0.86), emblem, i, j)
    if side:
        C.arcarrow(k, 46, 201, 373, AMBER, w=3.9, head=15, at=(9, 0, 0))
        for angle in [213, 236]:
            y, z = polar(42, angle)[:2]
            jewel(k, mat, 15, y, z, 0.47, angle)
    else:
        C.arcarrow(k, 46, 3, 169, 'IcIce', w=4, head=15, at=(9, 0, 0))
        star(k, 10, 4, 4, T(14, -1, 44), mat)


def goal(k, i, j):
    C.badge(k, HEROES[i])
    placed(k, T(6, 0, 1) @ SC(0.77), emblem, i, j)


def stone(k, i, j):
    halo(k, 43, 3.6, 6, (-9, 0, 0), mat=BRASS)
    bits(k, AMBER, [45, 135, 225, 315], 43, x=6)
    placed(k, SC(0.85), emblem, i, j + 8)


def define():
    for idx, row in enumerate(SPELLS):
        i = idx + 5
        for j, skill in enumerate(row):
            C.icon("T_Spell_" + skill, skill, pitch=18 if skill in ("Moonwell", "MourningPool") else 6)(
                lambda k, i=i, j=j: emblem(k, i, j))
            for side, suffix in enumerate("AB"):
                C.icon("T_Icon_Path_Vigil" + skill + suffix, skill + suffix, yaw=6, pitch=11)(
                    lambda k, i=i, j=j, side=side: path(k, i, j, side))
        for j, key in enumerate(STONES[idx]):
            C.icon("T_Keystone_" + key, key)(lambda k, i=i, j=j: stone(k, i, j))
    for name, skill in GOALS.items():
        i, j = next((5 + n, row.index(skill)) for n, row in enumerate(SPELLS) if skill in row)
        C.icon("T_Icon_Goal_" + name, name)(lambda k, i=i, j=j: goal(k, i, j))
    for a, leader in enumerate(HEROES):
        for b, follower in enumerate(HEROES):
            if a != b and max(a, b) >= 5:
                C.icon("T_Icon_Calling_" + leader + follower, leader + follower, yaw=2, pitch=4)(
                    lambda k, a=a, b=b: pair(k, a, b))
    assert len(C.ICONS) == 225


def main():
    args = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--out", type=Path, default=ROOT / "Art" / "Export")
    ap.add_argument("--size", type=int, default=320)
    ap.add_argument("--samples", type=int, default=24)
    ap.add_argument("--threads", type=int, default=4)
    ap.add_argument("--skip", action="store_true")
    ap.add_argument("--check", action="store_true")
    opt = ap.parse_args(args)
    define()
    opt.out.mkdir(parents=True, exist_ok=True)
    facts = {}
    started = time.time()
    for name in C.ICONS:
        if opt.only and not any(term in name for term in opt.only.split(",")):
            continue
        dest = opt.out / (name + ".png")
        if opt.skip and dest.exists():
            continue
        if opt.check:
            k = C.Kit(name, BRASS)
            C.ICONS[name][0](k)
            print("CHECK", name, flush=True)
            continue
        info = C.render(name, str(dest), size=opt.size, samples=opt.samples, threads=opt.threads)
        print("VIGIL", name, info, round(time.time() - started, 1), flush=True)
        facts[name] = info
    if not opt.only and not opt.check:
        (ROOT / "Saved" / "vigil_hero_icons.txt").write_text("\n".join(C.ICONS) + "\n", encoding="utf-8")
        (ROOT / "Saved" / "vigil_hero_icons.json").write_text(json.dumps(facts, indent=2), encoding="utf-8")


if __name__ == "__main__":
    main()
