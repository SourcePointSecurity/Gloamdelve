"""Sculpt and bake the Vigil heroines and heroes on the shared Gloamdelve rig.

  blender -b --factory-startup -t 4 --python-exit-code 7 -P Tools/blender/vigil_bodies.py -- [Tidecaller Ashsmith ...]
  blender -b --factory-startup -t 4 --python-exit-code 7 -P Tools/blender/vigil_bodies.py -- --figures

Each inherits the anatomy, supporting joints and cloth simulation of its weapon family.
The mask, insignia, headdress, collar, shoulder details and fabrics follow vigil_gear.py.
"""
from pathlib import Path
import math
import os
import sys
import time
import argparse

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy
import numpy as np
from mathutils import Vector, Matrix
import kit_people as K
import make_people as P
import people3 as P3
import people3_view as V
import vigil_gear as G
from kit_people import Clay, block, cone, egg, hoop, path, rigid, dye, patina, F, noise, step01

EXPORT = Path(K.ROOT) / "Art" / "Export"
HEROES = G.HEROES
BASE = (P.wizard, P.bellwarden, P.harrier, P3.wickblade, P.wizard)
CLOTH = [(0.024, 0.24, 0.30), (0.34, 0.061, 0.016), (0.083, 0.21, 0.027), (0.036, 0.089, 0.27), (0.145, 0.033, 0.21)]
LIGHT = [(0.022, 0.76, 0.77), (1.0, 0.41, 0.04), (0.02, 0.8, 0.43), (0.37, 0.63, 1.0), (0.59, 0.19, 1.0)]
TRIM = [(0.69, 0.59, 0.39), (0.28, 0.29, 0.34), (0.29, 0.131, 0.046), (0.52, 0.58, 0.69), (0.70, 0.62, 0.47)]
OLD = (0.59, 0.356, 0.105)
TARNISH = (0.19, 0.22, 0.25)
# Rest offsets measured in the game's hand sockets.
HOLDS = [
    ("Staff_Stance", "r", (0, 0, 8)), ("Maul_Stance", "r", (0, 0, 28)),
    ("Bow_Stance", "l", (-9, 0, 0)), ("Knife_Stance", "r", (0, 0, 20)), ("Staff_Stance", "r", (0, 0, 8))
]


def fabric(i, fraction=1):
    base = tuple(v * fraction for v in CLOTH[i])

    def brocade(c, x, y, z, n, bend):
        # A sea-silk overcheck with a narrow woven geometric selvage at the hem.
        grain = np.cos((z + x * 0.48 - y * 0.68) * 4.3) * np.sin((y * 0.7 + z * 0.29 + x) * 2.3)
        border = np.abs(np.mod(z + 0.86 * np.sin(x * 0.74 + y * 0.46) + i * 1.2, 28.0) - 3.8)
        t = step01(0.75, 0.32, border) * (0.89 - 0.22 * np.cos((x + y) * 1.5))
        t *= step01(106, 95, z)
        return K.mix(c * (1 + 0.09 * grain[:, None]), np.array(OLD, F)[None], t[:, None])
    return dye(base, 1.8, 0.45, 0.21, 7, 1 + i, (25, (0.029, 0.022, 0.018), 0.62), brocade)


def finish_cloth(fig, i):
    fig.pieces = [p for p in fig.pieces if p.name not in
                  ("face", "beard", "hood", "helm", "hair", "braid", "bell", "ports", "hoses", "pin")]
    for p in fig.pieces:
        if p.mat == "Cloth":
            p.paint = fabric(i, 0.31 if p.name in ("under", "trousers", "legs") else (0.62 if p.name in ("coat", "shirt") else 1.0))
        if p.mat == "Skin":
            p.mat, p.paint = "Leather", dye((0.086, 0.045, 0.025), 1.8, 0.5, 0.26, 3)
        if p.mat in ("Amber", "Teal"):
            p.paint = dye(LIGHT[i], 1.15, 0.7, 0.08, 3)
        if p.mat == "Brass" and i == 1 and p.name not in ("clasp", "lantern", "lead"):
            p.mat = "Steel"
            p.paint = patina(TARNISH, (0.23, 0.08, 0.022), amount=0.86, seed=5.0)
        if p.name == "coat" and i == 3:
            p.paint = fabric(i, 0.6)
        if p.name == "cuirass" and i == 2:
            p.paint = dye((0.11, 0.069, 0.028), 1.6, 0.4, 0.24, 5.0)


def gem(c, x, y, z, radius, tall):
    c.add(cone((x, y, z - tall), (x, y, z - 0.15 * tall), 0.3, radius), 0.28)
    c.add(cone((x, y, z - 0.15 * tall), (x, y, z + tall), radius, 0.22), 0.18)


def mask(fig, i):
    # The smooth black visor sits behind a stitched, irregular hood opening.
    head = rigid("head")
    visor = Clay((-14, -16, 148), (14, 14, 187), 0.33)
    visor.add(egg((0, -2.4, 169.5), (9.7, 10.5, 11.8)))
    visor.add(cone((0, -1, 151), (0, -1, 165), 7.8, 6.7), 2.5)
    fig.piece("visor", "Leather", visor, 2300, dye((0.009, 0.011, 0.018), 1.3, 0.45, 0.15, 3.1), head, small=1.8)
    hood = Clay((-30, -21, 142), (30, 27, 195), 0.36)
    hood.add(egg((0, 2, 171.5), (12.6, 14.9, 14.5)))
    hood.add(egg((0, 4, 158.6), (14.5, 12.8, 12.6)), 4.0)
    hood.cut(egg((0, -12.5, 168.3), (9.5, 12.2, 12.5)), 0.9)
    hood.push(lambda x, y, z: 0.38 * noise(x, y, z, 6, 3) + 0.21 * np.sin(0.93 * x + 0.68 * z + y * 0.28))
    hood.both(lambda x, y, z: 146 - z + 1.5 * np.sin(x * 0.58))
    trim = Clay((-27, -19, 146), (27, 21, 190), 0.31)
    glow = Clay((-25, -20, 155), (25, 12, 190), 0.22)
    for s in [-1, 1]:
        p = [(0, -11.6, 181.7), (s * 6.7, -11.5, 179.1), (s * 10.1, -9.5, 174.7),
             (s * 10.0, -9.7, 166.0), (s * 11.3, -10.8, 159.2), (s * 16.5, -9.1, 151.2)]
        hood.add(path(p, [1.84, 2.19, 2.68, 2.3, 3.1, 3.95]), 2.3)
        trim.add(path([(x, y - 1.9, z) for x, y, z in p], [0.54, 0.45, 0.49, 0.57, 0.62, 0.37]))
        for n in range(3):
            trim.add(egg((s * (11.4 + n * 1.7), -13.2 + n * 0.35, 159 - n * 2.1), (0.86, 0.93, 0.86)))
        glow.add(egg((s * 3.7, -12.5, 170.5), (1.98, 1.02, 0.96), (0, -s * 6, 0)))
    trim.add(hoop((0, -13.8, 181), 2.3, 0.64, (90, 0, 0), 1.25))
    gem(glow, 0, -14.55, 181, 2.06, 3.82)
    if i == 1:
        for s in [-1, 1]:
            trim.add(hoop((s * 4.35, -13.3, 170.5), 3.88, 0.79, (90, 0, 0)))
            trim.add(block((s * 5.1, -11.8, 161.75), (2.85, 1.7, 4.72), (3, 0, s * 15), 0.77))
            trim.cut(block((s * 5.1, -13.2, 162.85), (0.67, 1.1, 2.76), None, 0.4))
            glow.add(block((s * 5.1, -13.01, 162.85), (0.4, 0.65, 2.41), None, 0.31))
        trim.add(block((0, -13.2, 170.5), (1.7, 0.75, 0.65)))
    if i == 3:
        scarf = Clay((-15, -17, 151), (15, 14, 169), 0.32)
        scarf.add(egg((0, -2.3, 163.1), (10.18, 11.2, 7.5)))
        scarf.both(lambda x, y, z: z - 167 + 0.35 * np.sin(x * 0.41))
        scarf.push(lambda x, y, z: 0.28 * np.sin(x * 0.35 + z * 2.71))
        fig.piece("wrap", "Cloth", scarf, 1140, dye((0.022, 0.118, 0.12), 1.7, 0.33), head)
    fig.piece("hood", "Cloth", hood, 6800, fabric(i, 1.12), head, small=1.3)
    fig.piece("crown", "Brass", trim, 3250, patina(OLD), head, small=1.7)
    fig.piece("gaze", "Amber", glow, 1100, dye(LIGHT[i], 1.2, 0.68, 0.12, 3), head, small=1.6)


def crown(fig, i):
    crest = Clay((-35, -15, 144), (35, 25, 203), 0.37)
    if i == 4:
        crest.add(hoop((0, 8, 174), 22.8, 0.91, (90, 0, 0)))
        for a in range(0, 360, 30):
            u = math.radians(a)
            crest.add(egg((22.8 * math.cos(u), 8, 174 + 22.8 * math.sin(u)), (1.31, 1.31, 1.31)))
    for s in [-1, 1]:
        if i in (0, 2, 4):
            crest.add(path([(s * 9, 1, 169), (s * 15, 2, 174), (s * 19, 5, 182), (s * 20, 8, 193)],
                           [3.5, 3.1, 2.11, 0.26]), 0.8)
            for j in range(1 if i == 0 else 3):
                crest.add(cone((s * (15 + 1.45 * j), 2 + j, 174 + 3 * j),
                               (s * (21.5 + j * 1.52), 6, 177 + 4 * j), 2.18, 0.25), 1.0)
            if i == 2:
                for j in [0, 1]:
                    tip = (s * (24 + j * 1.76), 8, 184 - j * 7)
                    # A stem connects each spear-shaped leaf to the antler from every viewing angle.
                    crest.add(cone((s * (18 - 3 * j), 4 - 2 * j, 179 - 5 * j),
                                   tip, 1.42, 0.87), 0.81)
                    crest.add(egg(tip, (1.97, 1.41, 5.05), (6, 33 * s, 0)), 0.59)
        if i == 1:
            crest.add(K.rod((s * 12.5, -0.2, 170), 6.0, 2.9, (0, 90, 0)))
            for j in range(4):
                crest.add(block((s * 15.4, 2.5, 164.5 + j * 3.7), (0.85, 4.47, 0.75), None, 0.5))
        if i == 3:
            for j in range(3):
                crest.add(cone((s * 9, -2, 166 + j * 4), (s * (23.5 + j * 1.6), 13, 171 + j * 7), 3.2, 0.24), 0.7)
    fig.piece("crest", ("Bone", "Steel", "Leather", "Steel", "Bone")[i], crest, 4000 if i == 4 else 2900,
              dye(TRIM[i], 1.35, 0.36, 0.23, 4), rigid("head"), small=1.24)


def regalia(fig, i):
    # A spine-mounted clasp, set at the surface of the particular cuirass.
    depth = (-21.6, -22.2, -19.4, -20.3, -21.6)[i]
    edge = Clay((-33, -31, 111), (33, 11, 162), 0.39)
    glow = Clay((-20, -30, 124), (20, 1, 159), 0.28)
    edge.add(hoop((0, depth, 137), 5.1, 0.97, (90, 0, 0), 1.19))
    edge.add(K.rod((0, depth + 2, 137), 4.88, 3.1, (90, 0, 0)))
    gem(glow, 0, depth - 1.7, 137, 3.7, 6.3)
    for s in [-1, 1]:
        edge.add(path([(0, depth, 137), (s * 10, depth + 2.4, 141), (s * 16, depth + 6, 146),
                       (s * 18, -9, 150)], [0.91, 1.13, 1.11, 1.04]))
        for j in range(3):
            edge.add(egg((s * (6.4 + 3.6 * j), depth + 1 + j * 1.43, 139 + j * 2.18), (1.54, 1.52, 1.64)))
        if i == 4:
            for j in range(3):
                h = j * 5.7
                edge.add(path([(s * 2, depth + 2.4, 133 - h), (s * 8, depth + 3.4, 131 - h),
                               (s * (16 - h * 0.25), depth + 10, 134 - h)], [1.22, 1.15, 0.41]))
    fig.piece("seal_mount", "Bone" if i == 4 else "Brass", edge, 2650, patina(OLD if i != 4 else TRIM[i]), rigid("spine_05"))
    fig.piece("seal", "Amber", glow, 480, dye(LIGHT[i]), rigid("spine_05"))
    for s, side in [(-1, "r"), (1, "l")]:
        p = Clay((-43, -27, 122), (43, 17, 159), 0.41)
        x = 25 if i == 1 else 23
        p.add(egg((s * x, -3.4, 145), (10.6, 12.7, 8.1), (0, 23 * s, 0)))
        p.both(lambda X, Y, Z: 144 - Z - 0.49 * (s * X - x))
        p.add(hoop((s * x, -3.4, 144.4), 10.25, 0.78, (0, 24 * s, 0), 1.17))
        if i == 2:
            for j in range(3):
                p.add(egg((s * (24.6 + j * 2.6), 3, 147.5 - 3.25 * j), (2.1, 7.4, 10.5), (37, 22 * s, 0)), 0.58)
        if i == 4:
            for j in range(3):
                p.add(cone((s * (18 + 4.5 * j), -2, 148 - j), (s * (19 + 7 * j), 0, 160 - 3 * j), 2, 0.42), 1.0)
        fig.piece("pauldron_" + side, ("Bone", "Steel", "Leather", "Steel", "Bone")[i], p, 1900,
                  dye(TRIM[i] if i != 2 else (0.13, 0.23, 0.042), 1.45, 0.4, 0.23, 6),
                  lambda v, r, side=side: {"clavicle_" + side: np.full(len(v), 0.75, F), "upperarm_" + side: np.full(len(v), 0.25, F)})


def build(i, size):
    hero = HEROES[i]
    started = time.time()
    K.say("Sculpt " + hero)
    fig = BASE[i]()
    fig.name = "SK_" + hero
    finish_cloth(fig, i)
    mask(fig, i)
    crown(fig, i)
    regalia(fig, i)
    fig.build(64000)
    fig.bake(size, K.ART)
    fig.export(K.ART)
    K.say(f"{hero} ready in {time.time() - started:.1f}s")


def main():
    words = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("heroes", nargs="*")
    ap.add_argument("--size", type=int, default=2048)
    ap.add_argument("--skip", action="store_true")
    ap.add_argument("--figures", action="store_true")
    args = ap.parse_args(words)
    selected = args.heroes or HEROES
    for hero in selected:
        if args.skip and Path(K.ART, "SK_" + hero + ".fbx").exists():
            continue
        if not args.figures:
            build(HEROES.index(hero), args.size)
    if args.figures:
        from vigil_figures import render
        render(selected)


if __name__ == "__main__":
    main()
