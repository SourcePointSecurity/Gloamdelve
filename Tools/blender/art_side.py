"""GLOAMDELVE round five: doors and side delves. Nine pieces of GloamMeshListSide.inl, each as SM_Side_X_HD (rich) and SM_Side_X (light).

Through the team's gate only, one job at a time:
  python C:/Games/Gloamdelve/Ahead/Tools/low.py --limit 2400 -- "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b --factory-startup -t 4 --python <this file> -- [options]
  --only Gate,Well       pieces, without SM_Side_. Default: all
  --look                 build the rich one and take pictures only, nothing is exported
  --shots DIR            where the check pictures go (default: Shots beside this file)
  --room                 a small room out of the exported files, seen by the camera of the game (perspective, 1800 away, 50 degrees)

The workshop is that of the lands: art4b_lands.py, kit_hd_core.py, kit_common.py in KIT, which are only read, never written.
Units are centimetres, +X is the front, Blender's (x, y, z) becomes Unreal's (x, -y, z).

The game's camera never turns: it stands towards Unreal's (-X, -Y), which is Blender's (-x, +y), and looks down by 52 degrees. SM_Side_Hole and
SM_Side_Well are never turned by the code either. Both use that: what lies under the floor is drawn on their dark ground as the camera would see it.
"""
import argparse
import json
import math
import os
import random
import sys
import time
import traceback

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
KIT = os.environ.get("GLOAM_KIT", r"C:\Games\GloamdelveTrial4\Gloamdelve\Tools\blender")
sys.path.insert(0, KIT)

import bpy  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Matrix, Vector  # noqa: E402

import kit_common as kc  # noqa: E402
import kit_hd_core as hc  # noqa: E402
import kit_hd_halls as halls  # noqa: E402
import art4b_lands as lands  # noqa: E402
from art4b_lands import RX, RY, RZ, SC, T, TAU, aim, cells, curve, fbm, lerp, pn, polar, sm  # noqa: E402
from kit_hd_parts import chain  # noqa: E402

MANIFEST = "manifest_side.json"
PITCH = math.radians(52)
AWAY = np.array([1.0, -1.0]) / math.sqrt(2)                    # over the ground, away from the camera, in Blender's axes
PIECES = {}


def add(name, size, pivot, mat, light, picture=1024, cage=2.0, stretch=1.0, water=False, standin="Box", sink=0.0):
    def keep(fn):
        PIECES[name] = dict(name="SM_Side_" + name, size=size, pivot=pivot, standin=standin, mat=mat, collision="Off", light=light, picture=picture, cage=cage,
                            stretch=stretch, sink=sink, water=water, make=fn, what=(fn.__doc__ or "").strip().split("\n")[0])
        return fn
    return keep


# ---------------------------------------------------------------- Shared

def moss(high, amount=0.75, seed=3.0):
    """Growth that climbs from the foot."""
    return lambda W: amount * sm(high, high * 0.15, W[:, 2] + 0.45 * high * pn(W, 26, seed))


def limpets(h, spots, rng, lo=1.2, hi=3.4):
    """Groups of barnacles. spots: (point, outward, how wide, how many)."""
    out = []
    for p, way, wide, count in spots:
        w = Vector(way).normalized()
        u = w.orthogonal().normalized()
        v = w.cross(u)
        taken = []
        for _ in range(count * 3):
            a, q = rng.uniform(0, TAU), rng.random() ** 0.7
            x, y, r = wide * q * math.cos(a), wide * q * math.sin(a), lerp(hi, lo, q) * rng.uniform(0.7, 1.1)
            if len(taken) >= count or any(math.hypot(x - s, y - t) < 0.85 * (r + z) for s, t, z in taken):
                continue
            taken.append((x, y, r))
            out.append((Vector(p) + u * x + v * y - w * r * 0.15, w, r))
    h.barnacles(out)


def iron(h, size, M, mat="Steel", seed=1.0, res=1.2, r=0.7, dents=0.12, cover=0.0, shade=0.95):
    """A forged bar: soft edges, hammer marks, pits."""
    s = np.array(size, float)

    def carve(X, N):
        return dents * (1.1 * pn(X, 5.5, seed) + 0.7 * pn(X, 2.4, seed + 3)) - dents * 3.0 * np.clip(pn(X, 3.1, seed + 7) - 0.42, 0, 1)
    rs = [min(res, max(0.45, v / 3)) for v in s]
    rs[int(s.argmax())] = max(1.6, min(4.0, s.max() / 40))
    h.stone(-s / 2, s / 2, tuple(rs), r=min(r, s.min() * 0.42), rough=0.0, bites=0.0, corners=0.0, split=0.0, skip=(), seed=seed, mat=mat, shade=shade, cover=cover, carve=carve, crack=0.0, M=M)


def bolt(h, at, way, r=1.4, mat="Steel", square=False):
    if square:
        h.k.box((r * 1.8, r * 1.8, r * 1.0), M=aim(way, at) @ T(0, 0, r * 0.35) @ RZ(17), c=r * 0.25, mat=mat)
    else:
        h.k.lathe([(r, -0.4 * r), (r, 0.12 * r), (r * 0.78, r * 0.48), (r * 0.4, r * 0.68), (0, r * 0.74)], 14, M=aim(way, at), ang=60, mat=mat)


def spiral(r0, r1, turns, n=60, start=0.0):
    t = np.linspace(0, 1, n)
    a = start + t * turns * TAU
    r = r0 + (r1 - r0) * t ** 0.85
    return r * np.cos(a), r * np.sin(a)


# ---------------------------------------------------------------- What lies under the floor, drawn as the camera sees it

def seen(X, plane):
    """Points under the plane go to where the camera sees them on it. The nearer ones stay a hair above those behind them."""
    X = np.array(X, float)
    d = np.maximum(0, plane + 1.0 - X[:, 2])
    far = X[:, :2] @ AWAY * math.cos(PITCH) - X[:, 2] * math.sin(PITCH)
    flat = X[:, :2] - AWAY * (d / math.tan(PITCH))[:, None]
    z = np.where(d > 0, plane + 1.0 - 0.0075 * np.clip(far + 90, 0, 260) * sm(0, 6, d), X[:, 2])
    return np.stack([flat[:, 0], flat[:, 1], z], -1)


# ---------------------------------------------------------------- The door

@add("DoorLeaf", (14, 200, 270), "Base", "Wood", 5200, 1024, 2.4)
def door(h):
    """A leaf of tarred boards in a frame, iron straps from edge to edge, a brass port and a rope ring in the middle. The same from both sides and with the hinge on either edge."""
    k, rng = h.k, random.Random(5)
    foot = moss(74, 0.8)
    y, i = -99.4, 0
    wide = [27, 31, 25.5, 32, 28.5, 26, 28.8]
    for i, w in enumerate(wide):                               # the boards
        top = 262.5 + (2.8, 0.4, 3.4, 1.2, 2.4, 0.0, 3.0)[i]
        h.plank((5.0, w - 0.9, top - 0.6), T(rng.uniform(-0.25, 0.25), y + w / 2, top / 2 + 0.6) @ RX(rng.uniform(-0.10, 0.10)), seed=3 + i * 2.1, res=1.5, gnaw=1.7, r=0.9,
                shade=(0.40, 0.56, 0.44, 0.62, 0.48, 0.66, 0.42)[i], cover=foot, sag=0)
        y += w
    for s in (-1, 1):
        m = RZ(0 if s > 0 else 180)
        for e in (-1, 1):                                      # stiles
            h.plank((2.5, 14, 262), m @ T(3.7, e * 92.4, 131), seed=30 + s + e * 3, res=1.2, gnaw=0.8, r=0.7, shade=0.62, cover=foot)
        for j, (z, high) in enumerate(((44, 20), (128, 17), (238, 21))):
            h.plank((2.5, 170, high), m @ T(3.7, 0, z), seed=41 + s + j * 5, res=1.2, gnaw=0.5, r=0.7, shade=0.70 - 0.05 * j, cover=foot)
        # Straps on the upper and the lower rail, with an eye for the pin at both edges.
        for z in (44, 238):
            for e in (-1, 1):
                pts = [(-1, 3.4), (12, 3.6), (52, 3.0), (66, 5.6), (74, 6.6), (82, 5.2), (92, 1.4), (97, 0.0)]
                out = [(a, b) for a, b in pts] + [(a, -b) for a, b in reversed(pts[:-1])]
                k.plate(out, 0.95, M=m @ T(5.35, e * 98.4, z) @ RZ(90) @ RX(90) @ RZ(0 if e < 0 else 180), c=0.28, mat="Steel")
                for a in (8, 24, 40, 74):
                    bolt(h, m @ Vector((5.8, e * (98.4 - a), z)), m.to_3x3() @ Vector((1, 0, 0)), 1.35, "Steel", a == 74)
            bolt(h, m @ Vector((5.0, 0, z)), m.to_3x3() @ Vector((1, 0, 0)), 1.8, "Steel", True)
        # Port: thick greenish glass behind a cross of brass.
        at = m @ T(0, 0, 184) @ RY(90)
        k.lathe([(15.0, 2.4), (21.0, 2.4), (21.6, 3.0), (21.6, 4.6), (20.6, 5.6), (17.8, 6.5), (16.0, 6.3), (15.0, 5.4)], 64, M=at, closed=True, mat="Brass", ang=35)
        k.lathe([(15.6, 2.6), (15.6, 3.7), (10, 4.5), (5, 4.9), (0, 5.0)], 48, M=at, mat="Glass", ang=70)
        for q in (0, 90):
            k.box((31, 2.1, 1.5), M=at @ RZ(q + 45) @ T(0, 0, 5.5), c=0.5, mat="Brass")
        k.ball((5.4, 5.4, 2.4), M=at @ T(0, 0, 5.7), seg=20, rows=10, mat="Brass")
        for q in range(8):
            bolt(h, at @ Vector(polar(19.2, 45 * q + 22.5, 6.0)), at.to_3x3() @ Vector((0, 0, 1)), 1.15, "Brass")
        # Limpet boss with a ring of rope to pull.
        at = m @ T(0, 0, 128) @ RY(90)
        k.lathe([(10.5, 4.6), (10.6, 5.1), (7.4, 5.9), (4.0, 6.6), (1.6, 6.95), (0, 7.0)], 60, M=at, lobe=lambda a, t: 1 + 0.055 * math.cos(13 * a) * (1 - t), mat="Brass", ang=45)
        a = np.linspace(-0.12, TAU + 0.12, 74)
        h.rope([m @ Vector((5.75 + 0.35 * math.cos(q), 9.6 * math.sin(q), 118.5 + 9.6 * math.cos(q))) for q in a], 1.15, seed=6 + s, raw=True, shade=0.95)
        k.box((2.2, 3.4, 4.6), M=m @ T(5.6, 0, 128.6), c=0.7, mat="Brass")
        # Kick plate: a rusted sheet, eaten away at the foot.

        def eaten(U, V):
            P = np.stack([U, V], -1)
            hole = V < 2.5 + 5.5 * (0.5 + pn(P, 19, 8.0 + s)) + 2.0 * pn(P, 5, 9.0)
            return dict(h=5.25 + 0.5 * fbm(P, 17, 4 + s, 3) + 0.35 * np.sin(U * 0.5) * 0, keep=~hole & (np.abs(U) < 97), cover=0.35 * sm(26, 2, V), shade=0.92)
        V0 = len(h.V)
        h.field("x", -98, 98, 0.5, 27, 1.5, eaten, "Rust")
        if s < 0:
            for i in range(V0, len(h.V)):
                h.V[i] = h.V[i] * np.array([-1, -1, 1])
        for a in range(-88, 89, 22):
            bolt(h, m @ Vector((5.5, a, 23.5)), m.to_3x3() @ Vector((1, 0, 0)), 1.2, "Rust")
        limpets(h, [(m @ Vector((5.6, e * lerp(40, 88, rng.random()), rng.uniform(8, 34))), m.to_3x3() @ Vector((1, 0, 0)), 9, 11) for e in (-1, 1)], rng, 0.7, 1.7)
    for e in (-1, 1):                                          # eyes for the pin
        for z in (44, 238):
            k.lathe([(1.7, -7), (3.3, -7), (3.6, -6.4), (3.6, 6.4), (3.3, 7), (1.7, 7)], 24, (0, e * 96.2, z), closed=True, mat="Steel", ang=40)
            k.lathe([(1.7, -7.6), (1.7, 7.6), (2.6, 7.8), (2.4, 9.4), (0, 9.9)], 20, (0, e * 96.2, z), mat="Steel", ang=40)
    # Sheet of lead over the end grain: that is what the camera sees most of.

    def cap(U, V):
        x, y_ = (V - 0.5) * 2, (U - 0.5) * 199
        a = np.clip(np.abs(x) * 1.35, 0, 1.35)
        side = np.minimum(1, a)
        drop = np.maximum(0, a - 1)
        P = np.stack([y_, x * 9, 0 * x], -1)
        return np.stack([np.sign(x) * (side * 6.0 + 0.35 * drop), y_, 268.0 + 0.8 * fbm(P, 15, 6, 3) - 1.0 * side ** 4 - 15 * drop * (1 + 0.35 * pn(P * np.array([1, 0, 0]), 13, 5))], -1)
    h.cloth(cap, 130, 26, "Steel", 0.6, 0.72, 3, 0.10, cover=0.12)
    for e in range(-90, 91, 30):
        for s in (-1, 1):
            bolt(h, (s * 5.9, e + s * 4, 265.4), (s, 0, 0.1), 0.8, "Steel")


# ---------------------------------------------------------------- The gate

@add("Gate", (30, 400, 280), "Base", "Steel", 7600, 1024, 2.4)
def gate(h):
    """A water gate that comes up out of the floor: forged bars with fish-spear heads, a rail of running waves, a brass lock case whose bolts reach to both sides. One can see through it."""
    k, rng = h.k, random.Random(9)
    foot = moss(70, 0.7, 5)
    stain = lambda W: 0.62 * sm(0.0, 0.5, pn(W, np.array([20, 20, 34]), 6) + 0.35 * pn(W, 6, 8)) + 0.4 * sm(90, 30, W[:, 2])      # rust that runs down the steel
    # Sill of tarred timber, shod with iron.
    h.plank((21, 398, 22), T(0, 0, 11), seed=4, res=2.0, gnaw=0.6, r=1.6, shade=0.78, cover=foot)
    for y in (-150, -52, 52, 150):
        for s in (-1, 1):
            iron(h, (1.3, 9, 21), T(s * 11.0, y, 11.5), "Rust", y + s, cover=0.15)
        iron(h, (24, 9, 1.3), T(0, y, 22.4), "Rust", y + 7)
        for s in (-1, 1):
            bolt(h, (s * 11.6, y, 14), (s, 0, 0), 1.7, "Rust")
    bars = [-168, -126, -84, -42, 42, 84, 126, 168]
    # Outer posts.
    for e in (-1, 1):
        iron(h, (13, 12, 238), T(0, e * 193.5, 139), "Steel", 3 + e, 1.8, 1.6, 0.2, cover=stain, shade=0.68)
        k.lathe([(8.2, 0), (8.8, 1), (8.8, 4), (7.2, 5.4), (5.2, 7), (5.0, 9), (6.4, 11.5), (6.8, 14), (5.8, 17), (3.2, 19.6), (0, 20.6)], 30, (0, e * 191, 255), mat="Brass", ang=45)
    # Bars: square, twisted between the second and the third rail, a spear head on each.
    for i, y in enumerate(bars + [0]):
        high = 238 + (10 if i % 2 else 0) + (10 if y == 0 else 0)
        z = np.linspace(20, high, 90)
        lean = 1.1 * math.sin(i * 2.4)
        twist = 360 * sm(92, 116, z)
        sec = np.array([(-1, -1), (0, -1.06), (1, -1), (1.06, 0), (1, 1), (0, 1.06), (-1, 1), (-1.06, 0)])
        V = []
        for zz, tw in zip(z, twist):
            a = math.radians(tw)
            g = 2.7 * (1 + 0.05 * math.sin(zz * 0.31 + i) + 0.04 * math.sin(zz * 0.83 + 2 * i))
            V += [(g * (c * math.cos(a) - d * math.sin(a)), y + lean * math.sin(zz / 50) + g * (c * math.sin(a) + d * math.cos(a)), zz) for c, d in sec]
        n = len(sec)
        F = [(j * n + q, j * n + (q + 1) % n, (j + 1) * n + (q + 1) % n, (j + 1) * n + q) for j in range(len(z) - 1) for q in range(n)]
        if y != 0:
            h.add(np.array(V), np.array(F), "Steel", None, 0.78, cover=stain, wear=1.0)
        else:                                                  # the middle one only above the lock
            keep = [f for f in F if f[0] // n >= 58]
            h.add(np.array(V), np.array(keep), "Steel", None, 0.78, cover=stain)
        top = y + lean * math.sin(high / 50)
        m = T(0, top, high)
        k.lathe([(3.0, -4), (4.4, -3.2), (4.4, -1), (3.2, 0.4), (2.6, 3)], 20, M=m, mat="Brass" if y == 0 or i % 2 else "Steel", ang=45)
        big = 1.18 if y == 0 else 1.0
        blade = [(-1.6, 0), (-2.4, 5), (-8.4, 1.5), (-9.6, 3.5), (-7.4, 9.5), (-3.6, 13.0), (-3.0, 17), (0, 26), (3.0, 17), (3.6, 13.0), (7.4, 9.5), (9.6, 3.5), (8.4, 1.5), (2.4, 5), (1.6, 0)]
        mk = k.mark()
        k.plate([(a * big, b * big) for a, b in blade], 2.6, M=m @ RZ(90) @ RX(90), c=0.9, mat="Steel")
        k.warp(mk, lambda p, t=top: p)
    # Rails.
    for j, z in enumerate((84, 170, 214)):
        iron(h, (7.6, 376, 9.0 if j < 2 else 6.5), T(0, 0, z), "Steel", 20 + j * 3, 1.4, 1.0, 0.2, cover=stain, shade=0.72)
        for s in (-1, 1):
            for y in bars:
                bolt(h, (s * 3.8, y, z), (s, 0, 0), 2.3, "Brass" if j == 1 else "Steel")
    # Running waves between the two upper rails.
    for y0, y1 in zip([-187, *bars[:3]], bars[:4]):
        for e in (-1, 1):
            mid, half = (y0 + y1) / 2, (y1 - y0) / 2
            u, v = spiral(2.8, 16.6, 1.42, 70, 0.5)
            s = half / 21
            line = [(0, e * (mid + a * min(1, s)), 192.4 + b) for a, b in zip(u, v)]
            k.sweep(line, 1.0, section=[(-2.4, -1.35), (2.4, -1.35), (2.4, 1.35), (-2.4, 1.35)], up=(1, 0, 0), mat="Brass", ang=35)
    # Lower panel: an embossed sheet, waves in it, rust eats its foot.
    for s in (-1, 1):
        def sheet(U, V, s=s):
            P = np.stack([U, V], -1)
            w = V - 53 + 4.5 * np.sin(U * TAU / 84.0)
            wave = 1.5 * np.sqrt(np.clip(1 - (((w + 9) % 18 - 9) / 4.2) ** 2, 0, 1)) * sm(0, 7, V - 28) * sm(0, 7, 78 - V)
            eaten = sm(0.42, 0.62, fbm(P, 24, 3.0, 3) * 0.9 + 0.5 * sm(42, 22, V))        # blistered and black, not through: a hole would have saw teeth
            return dict(h=0.9 + wave * (1 - 0.6 * eaten) + 0.4 * fbm(P, 30, 7, 2) + eaten * (0.9 * fbm(P, 4, 8, 2) - 0.7), cover=0.5 * sm(60, 22, V + 9 * pn(P, 20, 2)), shade=0.9 - 0.55 * eaten)
        V0 = len(h.V)
        h.field("x", -187, 187, 22, 81, 1.7, sheet, "Rust")
        if s < 0:
            for i in range(V0, len(h.V)):
                h.V[i] = h.V[i] * np.array([-1, -1, 1])
    # Lock case in the middle, bolts into both posts.
    iron(h, (15, 58, 66), T(0, 0, 122), "Brass", 5, 1.3, 2.2, 0.16)
    for s in (-1, 1):
        m = T(s * 7.5, 0, 122) @ RZ(0 if s > 0 else 180)
        k.lathe([(21, 0), (21.6, 0.6), (21.4, 2.0), (18.6, 2.8), (17.4, 2.0), (16.8, 1.5), (0, 1.5)], 60, M=m @ RY(90), mat="Steel", ang=35)
        for q in range(9):                                     # scallop: ribs that rise from the keyhole
            a = -84 + 21 * q
            k.sweep([m @ (RX(a) @ Vector((1.6, 0, 7))), m @ (RX(a) @ Vector((3.0, 0, 12))), m @ (RX(a) @ Vector((2.0, 0, 17.4)))], [0.9, 2.1, 2.6], 10, mat="Brass")
        k.plate([(-6.5, 5.5), (-7.6, 0), (-6.6, -10), (-4.6, -15.6), (0, -17), (4.6, -15.6), (6.6, -10), (7.6, 0), (6.5, 5.5), (0, 8)], 2.6, M=m @ T(2.4, 0, 0) @ RZ(90) @ RX(90), c=0.7, mat="Brass")
        k.plate([(3.0, 2.2), (1.4, 3.6), (-1.4, 3.6), (-3.0, 2.2), (-3.5, 0), (-2.8, -2.2), (-1.7, -3.2), (-3.0, -12), (3.0, -12), (1.7, -3.2), (2.8, -2.2), (3.5, 0)], 0.9, M=m @ T(3.7, 0, 0) @ RZ(90) @ RX(90), mat="Rust", sh=0.03, wear=0.0)
        for a in (-1, 1):
            for b in (-1, 1):
                bolt(h, (s * 7.5, a * 24, 122 + b * 28), (s, 0, 0), 2.4, "Steel", True)
    for e in (-1, 1):
        k.sweep([(0, e * 27, 122), (0, e * 188, 122)], 3.7, 18, mat="Steel", wear=0.35)
        for y in bars:
            if y * e > 0:                                      # staples that guide the bolt
                k.lathe([(3.9, -3), (5.6, -3), (5.9, -2.2), (5.9, 2.2), (5.6, 3), (3.9, 3)], 26, M=T(0, y, 122) @ RX(90), closed=True, mat="Steel", ang=40)
        k.lathe([(5, -2), (6, -1), (6, 1), (5, 2), (0, 2.2)], 24, M=T(0, e * 62, 122) @ RX(90), mat="Brass", ang=40)
        iron(h, (15.5, 16, 17), T(0, e * 191, 122), "Steel", 9 + e, 1.2, 1.4, 0.2)
    chain(h, [(6.2, -27, 98), (7.6, -40, 74), (7.2, -52, 70), (6.4, -66, 86)], 1.15, "Steel")
    limpets(h, [((s * rng.uniform(9, 11), rng.uniform(-185, 185), rng.uniform(6, 24)), (s, 0, 0.3), 12, 13) for s in (-1, 1, -1, 1, 1)] +
            [((s * 6.6, e * 193, rng.uniform(34, 66)), (s, 0, 0), 5, 9) for s in (-1, 1) for e in (-1, 1)], rng, 0.8, 2.4)
    for i, y in enumerate((-140, -76, 28, 104, 156)):          # weed that caught in the bars
        s = 1 if i % 2 else -1
        x = s * 6.0
        h.blade([(x, y, 88), (x + s * 2, y + 3, 70), (x + s * 3.4, y - 2, 48), (x + s * 5, y + 4, 27 + 4 * (i % 3))], [1.2, 3.2, 3.6, 2.4, 0.4], "Kelp", 3, 22, 0.22, 2.0, (0, 1, 0), 0.5, seed=i * 1.3, shade=0.9)


# ---------------------------------------------------------------- The press

@add("Press", (430, 430, 110), "Base", "Steel", 7800, 1024, 3.0, standin="Tube")
def press(h):
    """The foot of a stamping mill: an iron shoe with a brass rim, eight ribs, tarred blocks wedged between them, and the stump of its screw. It falls on people, so its outline is a plain bright ring."""
    k, rng = h.k, random.Random(3)

    def side(a, z):
        P = np.stack([210 * np.cos(a), 210 * np.sin(a), z], -1)
        lug = np.abs(((a / TAU * 24) % 1.0) - 0.5) * 2         # wear plates round the edge
        out = 2.6 * sm(0.24, 0.16, np.abs(lug - 0.0) * 0.5) * sm(3, 6, z) * sm(33, 30, z)
        return 209.5 - 5.5 * sm(5, 0, z) + out + 0.7 * pn(P, 16, 4) - 1.3 * np.clip(pn(P, 7, 6) - 0.3, 0, 1)
    h.drum(side, 0, 38, 420, 24, mat="Rust", caps=False, shade=0.9, cover=lambda P: 0.35 * sm(16, 0, P[:, 2]))
    k.lathe([(209.5, 34), (211.8, 35.6), (212.4, 38), (212.0, 44), (209.5, 46), (200, 46), (200, 34)], 160, closed=True, mat="Rust", ang=40, sh=0.8)
    # The tyre: sixteen thick plates, each bolted down, worn bright where they strike.
    for i in range(16):
        halls.polar_block(h, 164, 211.5, 22.5 * i + 0.35, 22.5 * (i + 1) - 0.35, 39, 63 + 1.2 * math.sin(i * 2.6), 2.6, 11 + i, mat="Steel", r=3.0, rough=0.22, bites=0.5, corners=0.35, split=0.0, crack=0.0,
                          shade=0.60 + 0.22 * ((i * 0.618) % 1.0), cover=lambda W: 0.75 * sm(-0.05, 0.45, pn(W, 30, 5) + 0.4 * pn(W, 9, 8)))
        for r, a in ((174, 5), (201, 5), (174, 17.5), (201, 17.5)):
            bolt(h, polar(r, 22.5 * i + a, 63), (0, 0, 1), 3.2, "Rust", True)
    k.lathe([(163, 30), (166, 30), (166, 62), (165, 66.4), (161, 68), (156, 67.4), (153, 64.5), (152, 58), (152, 30)], 150, closed=True, mat="Brass", ang=40, wear=0.35)
    k.lathe([(168, 26), (60, 26)], 96, mat="Rust", sh=0.35)
    # Ribs: high at the hub, low at the rim.
    for i in range(8):
        m = RZ(45 * i)
        k.plate([(40, 24), (170, 24), (182, 63), (182, 69), (150, 71), (120, 73), (82, 80), (40, 92)], 13, M=m @ RX(90), c=1.8, mat="Steel", sh=0.7)
        line = [m @ Vector(p) for p in curve([(44, 0, 91.5), (82, 0, 80.6), (120, 0, 73.8), (152, 0, 71.6), (186, 0, 69)], 26)]
        k.sweep(line, 1.0, section=[(-2.4, -11.5), (2.4, -11.5), (2.4, 11.5), (-2.4, 11.5)], up=(0, 0, 1), mat="Steel", ang=35, wear=0.3, sh=0.8, cover=0.25)
        for r, z in ((92, 80.3), (126, 75.4), (176, 72.2)):
            for s in (-1, 1):
                bolt(h, m @ Vector((r, s * 7.6, z)), m.to_3x3() @ Vector((0.12, 0, 1)), 2.4, "Rust", True)
    # Blocks of tarred wood between the ribs, wedged tight and sunk; they take the blow.
    for i in range(8):
        for j, (r0, r1) in enumerate(((64, 93), (94, 123), (124, 152))):
            a = 22.5 + 45 * i
            mid = (r0 + r1) / 2
            L = 2 * (r0 + 3) * math.tan(math.radians(22.5)) - 15
            top = 46 + 3.0 * math.sin(i * 2.3 + j * 1.9)
            m = RZ(a) @ T(mid, 0, top / 2 + 13)
            if (i, j) == (6, 1):                               # one has split and sunk
                m = m @ T(0, 0, -7) @ RX(5) @ RY(-4)
            h.plank((r1 - r0 - 1.2, L, top - 24), m, seed=5 + i * 4 + j * 1.7, res=2.4, gnaw=1.0, r=2.2, shade=0.42 + 0.24 * ((i * 0.382 + j * 0.618) % 1.0), cover=0.22)
    # Hub, collar, and the stump of the screw it hangs on.
    k.lathe([(72, 26), (70, 40), (66, 66), (62, 82), (64, 84), (64, 92), (60, 95), (38, 95)], 96, mat="Steel", ang=35, sh=0.75, cover=0.2)
    k.lathe([(45, 92), (53, 93), (54, 95.5), (53.4, 98.6), (49, 101), (42, 101), (39, 98)], 80, mat="Brass", ang=40)
    for i in range(8):
        bolt(h, polar(58, 45 * i + 22.5, 95), (0, 0, 1), 3.0, "Rust", True)
    k.lathe([(34, 90), (34, 107), (32, 109.4), (20, 109.8), (17, 107.4), (16, 97), (0, 97)], 64, mat="Steel", ang=35)
    thread = [(34.6 * math.cos(a), 34.6 * math.sin(a), 93 + 5.0 * a / TAU) for a in np.linspace(0, TAU * 2.4, 170)]
    k.sweep(thread, 2.4, 8, mat="Steel", wear=0.5)
    k.box((30, 8, 6), (0, 0, 101.5), c=1.2, M=RZ(20), mat="Rust", sh=0.6)
    # Four chains from the rim to the hub: it is hauled up by them.
    for i in range(4):
        m = RZ(90 * i + 45)
        k.torus(7.0, 2.0, M=m @ T(172, 0, 78) @ RX(90), seg=26, sides=10, mat="Rust")
        k.torus(5.4, 1.7, M=m @ T(50, 0, 102.5) @ RX(90), seg=26, sides=10, mat="Rust")
        chain(h, [m @ Vector((x, 0, z)) for x, z in ((166, 82), (130, 81), (90, 89), (55, 103))], 2.5, "Rust")
    limpets(h, [(polar(208, a, rng.uniform(8, 26)), polar(1, a), 13, 16) for a in (20, 74, 128, 160, 215, 262, 318)], rng, 1.0, 3.0)


# ---------------------------------------------------------------- Glass Nave: the pane and the hole it leaves

HALF = 194.0
FOLD = np.array([-HALF, HALF])                                 # the corner nearest to the camera: the shell opens from there
RAYS = np.radians(np.linspace(-90, 0, 9))
RINGS = (96.0, 186.0, 276.0, 366.0)


def scallop(a, r):
    """Radius of a ring of the shell: bowed outwards between two rays."""
    t = (np.asarray(a) - RAYS[0]) / (RAYS[1] - RAYS[0])
    return r + r * 0.075 * np.abs(np.sin(np.pi * t))


def inside(p, rim=HALF - 9):
    return abs(p[0]) <= rim and abs(p[1]) <= rim


def leads():
    """The lines of lead between the glasses, as lists of points."""
    out = []
    for i, a in enumerate(RAYS[1:-1]):
        d = np.array([math.cos(a), math.sin(a)])
        start = 40 if i % 2 else 96 * 1.0
        out.append([FOLD + d * r for r in np.linspace(start, 560, 90) if inside(FOLD + d * r)])
    for r in RINGS:
        run = []
        for a in np.linspace(RAYS[0], RAYS[-1], 150):
            p = FOLD + scallop(a, r) * np.array([math.cos(a), math.sin(a)])
            if inside(p):
                run.append(p)
            elif run:
                out.append(run)
                run = []
        out.append(run)
    out.append([FOLD + 40 * np.array([math.cos(a), math.sin(a)]) for a in np.linspace(RAYS[0], RAYS[-1], 30) if inside(FOLD + 40 * np.array([math.cos(a), math.sin(a)]))])
    return [o for o in out if len(o) > 2]


@add("Pane", (388, 388, 6), "Top", "Glass", 5600, 1024, 1.2)
def pane(h):
    """A glass one walks on: a scallop of thick old glasses in lead, a brass frame round it, hairline cracks from one corner. It holds for one breath."""
    k = h.k

    def glass(U, V):
        P = np.stack([U, V], -1)
        x, y = U - FOLD[0], V - FOLD[1]
        a, r = np.arctan2(y, x), np.hypot(x, y)
        ray = np.clip(((a - RAYS[0]) / (RAYS[1] - RAYS[0])).astype(int), 0, 7)
        bow = scallop(a, 1.0)
        ring = sum((r > q * bow).astype(int) for q in RINGS)
        who = ray * 7 + ring * 31 + 5
        own = np.random.default_rng(12).random((400, 4))[who]
        mid = 0.5 * np.sin(((a - RAYS[0]) / (RAYS[1] - RAYS[0]) % 1.0) * math.pi)      # each glass swells a little, as cast ones do
        crack = 9.0
        for s, (p0, way, L) in enumerate((((150, -168), 118, 150), ((150, -168), 152, 120), ((96, -70), 80, 70), ((60, -108), 190, 70))):
            pts = [np.array(p0, float)]
            w = math.radians(way)
            for q in range(9):
                w += 0.55 * math.sin(q * 2.7 + s * 1.9)
                pts.append(pts[-1] + L / 9 * np.array([math.cos(w), math.sin(w)]))
            crack = np.minimum(crack, hc.d_path(U, V, pts))
        H = -2.3 + 0.75 * mid + (own[..., 1] - 0.5) * 0.5 + 0.28 * fbm(P, 24, 5, 3) + 0.12 * pn(P, 6, 8) - 0.5 * sm(2.8, 0.2, crack)
        shade = (0.46 + 0.36 * own[..., 2]) * (0.72 + 0.56 * mid) - 0.22 * sm(2.2, 0.2, crack)
        ice = h.slot("Ice")
        mat = np.where(own[..., 0] < 0.26, ice, 0)
        return dict(h=H, shade=shade, part=(who * 0.61803) % 1.0 * 0.96 + 0.02, mat=mat, wear=0.0, cover=0.0)
    h.field("z", -HALF + 5, HALF - 5, -HALF + 5, HALF - 5, 1.9, glass, "Glass", skirt=None)
    h.add(np.array([(-190, -190, -5.9), (190, -190, -5.9), (190, 190, -5.9), (-190, 190, -5.9)], float), np.array([[3, 2, 1, 0]]), "Glass", None, 0.6)
    for i, line in enumerate(leads()):
        P = np.array(line)
        k.sweep([(p[0], p[1], -1.75) for p in P], 1.0, section=[(-1.0, -2.3), (0.9, -2.3), (1.6, -1.2), (1.75, 0), (1.6, 1.2), (0.9, 2.3), (-1.0, 2.3)], up=(0, 0, 1), mat="Steel", ang=50, wear=0.4)
    for r in RINGS:
        for a in RAYS[1:-1]:
            p = FOLD + scallop(a, r) * np.array([math.cos(a), math.sin(a)])
            if inside(p, HALF - 12):
                k.ball((8.5, 8.5, 3.6), (p[0], p[1], -1.7), 18, 8, mat="Steel", wear=0.5)
    frame(h, whole=True)


def frame(h, whole=True):
    """The brass rim. Broken: bent, with gaps."""
    k = h.k
    for q in range(4):
        m = RZ(90 * q)
        if whole:
            iron(h, (9.5, 388 - 0.6, 5.9), m @ T(HALF - 4.9, 0, -2.96), "Brass", 3 + q, 1.3, 1.1, 0.10)
            k.box((2.0, 366, 0.7), m @ Vector((0, 0, 0)), M=m @ T(HALF - 10.2, 0, -0.9), c=0.3, mat="Brass")
            for y in np.linspace(-166, 166, 9):
                k.lathe([(1.9, -0.6), (1.8, -0.15), (1.1, 0.0), (0, 0.02)], 14, M=m @ T(HALF - 4.9, y, -0.05), mat="Steel", ang=60)


@add("Hole", (388, 388, 3), "Top", "Ink", 6400, 1024, 1.2)
def hole(h):
    """Where a pane was: a shaft of slate courses that goes down to black water, the rest of the brass frame round it, teeth of glass still in the lead."""
    k, rng = h.k, random.Random(8)
    rim = HALF - 8
    ink = 0
    slate = h.slot("Slate")

    def shaft(U, V):
        # The line of sight through a point of the plane goes on until it meets one of the two far walls, +x or -y.
        tx = (rim - U) / AWAY[0]
        ty = (-rim - V) / AWAY[1]
        t = np.minimum(tx, ty)
        deep = t * math.tan(PITCH)
        along = np.where(tx < ty, V + AWAY[1] * t, U + AWAY[0] * t + 700)
        course = np.floor(deep / 30.0)
        off = (course % 2) * 24 + 7 * np.sin(course * 3.1)
        stone = np.floor((along + off) / 52.0)
        own = np.random.default_rng(4).random(4096)[((course * 57 + stone * 13).astype(int)) % 4096]
        jz = np.minimum(deep % 30.0, 30.0 - deep % 30.0)
        ja = np.minimum((along + off) % 52.0, 52.0 - (along + off) % 52.0)
        P = np.stack([along, deep, 0 * deep], -1)
        joint = sm(2.6, 0.7, np.minimum(jz, ja) + 1.1 * pn(P, 9, 3))
        light = np.where(tx < ty, 1.0, 0.74) * 1.25 * np.exp(-np.maximum(deep, 0) / 74.0) * sm(204, 60, deep) * sm(0, 9, deep + 5)
        shade = light * (0.70 + 0.30 * own + 0.35 * fbm(P, 16, 5, 3)) * (1 - 0.72 * joint)
        corner = sm(16, 0, np.abs(tx - ty)) * 0.35
        black = deep > 205
        water = 0.05 + 0.10 * np.clip(pn(np.stack([U * 0.7 + V * 0.7, (U - V) * 0.22, 0 * U], -1), 26, 6), 0, 1)
        return dict(h=-2.35 - 0.25 * joint * light + 0.25 * fbm(P, 20, 9, 2) * light, shade=np.where(black, water, np.clip(shade * (1 - corner), 0.02, 1)), wear=0.0,
                    cover=np.where(black, 0, 0.42 * sm(0.1, 0.5, pn(P, 44, 12)) * sm(120, 20, deep)), mat=np.where(black, ink, slate), part=(own * 0.9 + 0.05))
    # Three sheets with edges of their own, so that thinning out for the light version cannot shift the line where the wall ends.
    e, far = HALF - 1, 205 / math.tan(PITCH)
    x, y = rim - AWAY[0] * far, -rim - AWAY[1] * far

    def part(own):
        def fn(U, V):
            out = shaft(U, V)
            flat = np.minimum(np.abs(U - x), np.abs(V - y))
            return dict(out, h=lerp(-2.35, out["h"], sm(0, 4, flat)), mat=np.full(U.shape, own))
        return fn
    h.field("z", -e, x, y, e, 1.9, part(ink), "Ink")
    h.field("z", x, e, -e, e, 1.9, part(slate), "Slate")
    h.field("z", -e, x, -e, y, 1.9, part(slate), "Slate")
    # What is left of the frame.
    for q, runs in enumerate((((-194, -62), (-22, 194)), ((-194, 194),), ((-194, 70), (108, 194)), ((-194, -120), (-88, 194)))):
        m = RZ(90 * q)
        for a, b in runs:
            bent = 1.6 * math.sin(q * 2 + a)
            iron(h, (8.6, b - a - 0.6, 2.9), m @ T(HALF - 4.6, (a + b) / 2, -1.5) @ RZ(0.0 * bent), "Brass", 7 + q + a * 0.1, 1.2, 0.9, 0.12)
            for e, end in ((-1, a), (1, b)):
                if abs(end) < 190:                             # the torn end curls inwards
                    iron(h, (7, 15, 1.6), m @ T(HALF - 9.5, end + e * 4, -1.0) @ RZ(e * 34), "Brass", 9 + end, 1.0, 0.5, 0.2)
    # Teeth of glass, long ones in the corners, all pointing to the middle.
    for q in range(4):
        m = RZ(90 * q)
        y = -176.0
        while y < 166:
            w = rng.uniform(9, 44)
            deep = rng.uniform(7, 26) * (1.9 if rng.random() < 0.22 else 1.0) * (1.25 if abs(y + w / 2) > 130 else 0.85)
            if rng.random() < 0.24:
                y += w
                continue
            tip = rng.uniform(0.15, 0.85)
            x = HALF - 7
            out = [(x, y), (x, min(178, y + w)), (x - deep * rng.uniform(0.25, 0.6), y + w * lerp(tip, 1, 0.6)), (x - deep, y + w * tip), (x - deep * rng.uniform(0.2, 0.55), y + w * tip * 0.45)]
            k.plate(out, 1.3, (0, 0, 0), M=m @ T(0, 0, (-0.75, -1.25, -0.85, -1.4)[q]), c=0.35, mat="Ice" if rng.random() < 0.3 else "Glass", sh=rng.uniform(0.75, 1.0), wear=0.6)
            y += w * rng.uniform(0.8, 1.05)
    # Ends of lead that hang in the opening.
    for line in leads():
        P = np.array(line)
        for part, way in ((P, 1), (P[::-1], -1)):
            if len(part) < 14 or max(abs(part[0])) < HALF - 14:
                continue
            n = rng.randint(4, 9)
            d = part[:n] * 1.0
            side = np.array([-(d[-1] - d[0])[1], (d[-1] - d[0])[0]])
            side = side / max(1e-6, np.linalg.norm(side)) * rng.uniform(-9, 9)
            line3 = [(*(p + side * (i / n) ** 2), -0.9 - 0.8 * (i / n) ** 2) for i, p in enumerate(d)]
            k.sweep(line3, [1.0, 0.95, 0.5], section=[(-0.6, -1.8), (0.6, -1.8), (0.6, 1.8), (-0.6, 1.8)], up=(0, 0, 1), mat="Steel", ang=40, wear=0.5)


# ---------------------------------------------------------------- Water of the Sluice

WAVES = [(1, 2, 0.4, 0.30), (2, -1, 2.0, 0.28), (3, 1, 4.1, 0.20), (-2, 4, 1.2, 0.16), (4, 3, 5.0, 0.13), (5, -3, 0.8, 0.10), (-3, 6, 3.3, 0.08), (7, 2, 2.6, 0.06), (6, 6, 1.0, 0.045), (-8, 5, 4.4, 0.035)]


def swell(U, V):
    """Waves that go on in the next tile without a step, -1..1 or so."""
    x, y = U / 400 * TAU, V / 400 * TAU
    a, b = x + 0.30 * np.sin(y + 1) + 0.12 * np.sin(2 * x - y), y + 0.30 * np.sin(x + 2) + 0.12 * np.sin(x + 3 * y)
    out = 0
    for i, j, p, w in WAVES:
        s = np.sin(i * a + j * b + p)
        out = out + w * (1 - 2 * np.abs(s) ** 1.4) * 1.0
    return out


def water(h, res, foam):
    H = lambda U, V: np.clip(-2.0 + 1.75 * swell(U, V), -3.9, -0.12)
    n = round(400 / res)

    def fn(U, V):
        z = H(U, V)
        return dict(h=z, shade=0.86 + 0.14 * sm(-3.5, -0.5, z), part=0.0, wear=0.0)
    h.field("z", -200, 200, -200, 200, 400 / n, fn, "Water", skirt=-3.95)
    # The skirts between two tiles would show as lines: they go.
    for name in ("V", "F", "M", "shade", "wear", "cover", "part", "drop"):
        setattr(h, name, getattr(h, name)[:1])
    h.count = len(h.V[0])
    # Foam: bubbles that lie against each other in threads, each a thin wet ring. It is packed across the rim, so that the threads go on.
    rng = np.random.default_rng(6)
    pts = rng.uniform(-200, 200, (26000, 2))
    x, y = pts[:, 0] / 400 * TAU, pts[:, 1] / 400 * TAU
    a, b = x + 0.5 * np.sin(2 * y + 0.6) + 0.25 * np.sin(3 * x + y), y + 0.5 * np.sin(x * 2 + 2.2) + 0.25 * np.sin(4 * y - x)
    thread = np.minimum(np.abs(np.sin(a + 2 * b + 0.4)), np.abs(np.sin(2 * a - b + 1.9)))
    where = 0.5 + 0.5 * np.sin(2 * x - y + 0.7) * np.sin(x + 2 * y + 1.4)
    good = (thread < 0.03 + 0.15 * where ** 2) & (where > 0.42)
    pts, where, thread = pts[good], where[good], thread[good]
    first = np.argsort(-where + 0.35 * rng.random(len(where)))      # thick where threads meet, single ones at the ends
    pts, where, thread = pts[first], where[first], thread[first]
    got = []
    for p, w, q in zip(pts, where, thread):
        if len(got) >= foam:
            break
        r = (1.1 + 5.2 * w * rng.random() ** 2.2) * (1 - 2.2 * q)
        d = [math.hypot((p[0] - u + 200) % 400 - 200, (p[1] - v + 200) % 400 - 200) - s_ - r for u, v, s_ in got]
        if r < 0.6 or (d and min(d) < -0.12 * r) or np.abs(p).max() + r * 1.2 > 199.5:
            continue
        got.append((*p, r))
    m = 10 if h.rich else 7
    A = np.arange(m) / m * TAU
    V, F = [], []
    for i, (u, v, r) in enumerate(got):
        lobe = 1 + 0.10 * np.sin(2 * A + i) + 0.06 * np.sin(3 * A + 2.3 * i)
        thick = min(0.55 * r, 0.28 + 0.10 * r)
        for rr, up in ((r, 0.0), (r - thick * 0.45, 0.34), (max(0.02, r - thick), 0.02)):
            X, Y = u + rr * lobe * np.cos(A), v + rr * lobe * np.sin(A)
            V.append(np.stack([X, Y, np.minimum(-0.05, H(X, Y) + 0.06 + up)], -1))
        o = i * 3 * m
        j, k_ = np.arange(m), (np.arange(m) + 1) % m
        for e in (0, m):
            F.append(np.stack([o + e + j, o + e + k_, o + e + m + k_, o + e + m + j], -1))
    h.add(np.concatenate(V), np.concatenate(F), "Ice", 0.5, 1.0, 0.0, 0.0)


@add("Water", (400, 400, 4), "Top", "Water", 0, water=True)
def flood(h):
    """The flood of the Sluice: one tile of moving water with threads of foam. It joins itself on all four sides."""
    water(h, 8.0 if h.rich else 20.0, 420 if h.rich else 150)


# ---------------------------------------------------------------- The well

@add("Well", (210, 210, 90), "Base", "Slate", 7600, 1024, 3.0, standin="Tube")
def well(h):
    """A way down: a kerb of slate, two brass rails to hold on to, steps that wind down inside, a lamp hung over them and black below."""
    k, rng = h.k, random.Random(4)
    R, plane = 70.0, 3.0
    lamp_a = math.atan2(AWAY[1], AWAY[0]) + math.radians(8)
    lamp_at = np.array([(R - 11) * math.cos(lamp_a), (R - 11) * math.sin(lamp_a), 34.0])
    glow = lambda W, k_=1.0: np.exp(-np.linalg.norm(W - lamp_at, axis=-1) / 58.0) * k_
    mossy = moss(46, 0.85, 7)
    for j, (r0, r1, z0, z1, n, spin) in enumerate(((R + 1, 103, -1, 28, 13, 0), (R + 0.5, 99, 28, 55, 12, 9), (R - 3, 104.6, 55, 70, 11, 4))):
        for i in range(n):
            a = 360 / n
            up = 1.6 * math.sin(i * 2.1 + j) if j == 2 else 0
            out = 1.6 * math.sin(i * 1.7 + j * 2)
            if (j, i) == (2, 7):                               # one coping stone has broken: its outer half is gone
                r1_, up = r1 - 14, -3
            else:
                r1_ = r1 + min(0, out)
            halls.polar_block(h, r0, r1_, a * i + spin + 0.3, a * (i + 1) + spin - 0.3, z0, z1 + up - 0.5, 1.6, 11 + i + 20 * j, mat="Slate", r=1.7 if j < 2 else 2.4, rough=0.9, split=1.5, bites=1.3, corners=1.1, crack=0.35,
                              shade=0.74 + 0.26 * ((i * 0.618 + j * 0.3) % 1.0), cover=mossy if j < 2 else 0.12)

    def shaft(U, V):
        b = U * AWAY[0] + V * AWAY[1]
        c = np.minimum(U * U + V * V - R * R, 0)
        t = -b + np.sqrt(np.maximum(b * b - c, 0))
        deep = t * math.tan(PITCH)
        x, y, z = U + AWAY[0] * t, V + AWAY[1] * t, plane - deep
        a = np.arctan2(y, x)
        course = np.floor(deep / 19.0)
        s = a * 11 / TAU + 0.5 * (course % 2) + 0.13 * np.sin(course * 2.2)
        stone = np.floor(s)
        own = np.random.default_rng(3).random(4096)[((course * 57 + stone * 13 + 999).astype(int)) % 4096]
        P = np.stack([a * R, deep, 0 * a], -1)
        joint = sm(2.4, 0.6, np.minimum(np.minimum(deep % 19, 19 - deep % 19), np.minimum(s % 1.0, 1 - s % 1.0) * 40) + 0.9 * pn(P, 8, 2))
        W = np.stack([x, y, z], -1)
        light = 0.04 + 0.95 * np.exp(-deep / 55.0) + 1.3 * glow(W)
        shade = np.clip(light, 0, 1) * (0.72 + 0.28 * own + 0.3 * fbm(P, 13, 5, 3)) * (1 - 0.7 * joint)
        black = deep > 150
        return dict(h=plane - 0.9 - 0.25 * joint, keep=np.hypot(U, V) < R + 4, shade=np.where(black, 0.04, np.maximum(0.03, shade)), wear=0.0, cover=np.where(black, 0, 0.35 * own * sm(60, 0, deep)),
                    mat=np.where(black, h.slot("Ink"), 0), part=own * 0.9 + 0.05)
    h.field("z", -R - 5, R + 5, -R - 5, R + 5, 1.5, shaft, "Slate")
    # Steps: they begin under the rails on the left of the picture and wind down along the far wall.
    start, turn, drop = 62.0, 25.0, 15.5
    for i in range(7):
        a0, z1 = start - turn * (i + 1) + 1.5, 66 - drop * (i + 1)
        r0, r1 = 38, R + 3
        mid, L = (r0 + r1) / 2, math.radians(turn - 1.0) * (r0 + r1) / 2

        def bend(X, a0=a0, mid=mid):
            a = math.radians(a0 + turn / 2) + X[:, 1] / mid
            return seen(np.stack([X[:, 0] * np.cos(a), X[:, 0] * np.sin(a), X[:, 2]], -1), plane)
        top = z1
        mid_at = np.array([mid * math.cos(math.radians(a0 + turn / 2)), mid * math.sin(math.radians(a0 + turn / 2)), top])
        lit = float(np.clip(0.30 + 0.80 * math.exp(-max(0, 45 - top) / 60.0) + 1.3 * glow(mid_at[None])[0], 0, 1))
        h.stone((r0, -L / 2, z1 - 7), (r1, L / 2, z1), 1.6, r=1.5, rough=0.5, bites=1.0, corners=0.8, crack=0.2, skip=(), seed=50 + i, mat="Slate", bend=bend, shade=lit, cover=0.10)
    # The lamp on a bracket at the far wall.
    c, s = math.cos(lamp_a), math.sin(lamp_a)
    m = T(*lamp_at) @ RZ(math.degrees(lamp_a)) @ SC(0.92)
    k.lathe([(0, 13), (2.4, 12.6), (3.0, 10.6), (5.6, 9.0), (7.6, 6.4), (7.4, 5.6), (0, 5.6)], 28, M=m, mat="Brass", ang=40)
    k.lathe([(5.0, 5.6), (5.8, 2), (5.8, -4), (4.8, -8), (0, -8)], 24, M=m, mat="Amber", ang=70)
    k.lathe([(0, -8), (6.4, -8), (7.0, -9), (7.0, -10.6), (5.0, -12), (0, -12.4)], 28, M=m, mat="Brass", ang=40)
    for q in range(4):
        k.sweep([polar(6.2, 90 * q + 45, -8.4), polar(6.7, 90 * q + 45, -1), polar(6.2, 90 * q + 45, 5.8)], 0.55, 7, M=m, mat="Brass")
    k.torus(2.4, 0.5, M=m @ T(0, 0, 15) @ RX(90), seg=16, sides=7, mat="Brass")
    k.sweep(curve([m @ Vector(p) for p in ((14, 0, 6), (13, 0, 17), (7, 0, 22), (0, 0, 21), (-1.2, 0, 17.4), (0.6, 0, 16.2))], 26), 0.95, 9, mat="Rust")
    # Rails: bent brass tube, over the kerb and down into the shaft.
    for a in (74, 47):
        P = [polar(100.0, a, 40), polar(100.4, a, 56), polar(100.0, a, 73), polar(96.5, a, 83.5), polar(87, a, 87.6), polar(76, a, 86.6), polar(66.5, a, 78), polar(64.8, a, 60), polar(64.6, a, 40), polar(64.6, a, 18)]
        k.sweep(curve(P, 70), 1.95, 16, mat="Brass", wear=lambda p: 0.75 * float(sm(76, 86, p.z)))
        for r, z, way in ((100.0, 44, 1), (65.6, 44, -1)):
            k.lathe([(4.8, -1.6), (4.8, 0.4), (3.2, 1.6), (0, 1.8)], 24, M=aim(Vector(polar(way, a)), polar(r + (1.0 if way > 0 else 3.0), a, z)), mat="Brass", ang=40)
        k.torus(2.5, 0.8, M=T(*polar(100.2, a, 70.5)), seg=20, sides=8, mat="Steel")
    # A rope made fast to one rail, that goes down into the dark.
    at = Vector(polar(100.2, 74, 74))
    coil = [at + Vector((2.9 * math.cos(q), 2.9 * math.sin(q), -1 + 2.3 * q / TAU)) for q in np.linspace(0, TAU * 3.3, 60)]
    h.rope(coil, 1.15, seed=2, raw=True)
    h.rope([coil[-1], polar(97, 79, 75.5), polar(88, 85, 71.8), polar(76, 90, 72.0), polar(66.5, 93, 69), polar(64, 94, 56), polar(64, 95, 36), polar(64, 96, 8)], 1.25, seed=3, n=130)
    # Weed and shells at the foot.
    limpets(h, [(polar(101.5 if z < 28 else 98, a, z), polar(1, a, 0.1), 12, 15) for a, z in ((12, 14), (96, 20), (140, 40), (165, 12), (214, 22), (262, 15), (300, 40), (338, 18))], rng, 0.9, 2.8)
    for i, a in enumerate((120, 128, 154, 176, 182, 232, 240, 280, 20)):
        r = 98.5
        h.blade([polar(r - 4, a, 54), polar(r + 2, a + 1, 46), polar(r + 3.8, a + 3, 28), polar(min(104, r + 5.0), a - 1, 6 + 9 * (i % 3))], [1.0, 3.4, 3.9, 2.8, 0.4], "Kelp", 3, 24, 0.2, 2.0, (-math.sin(math.radians(a)), math.cos(math.radians(a)), 0), 0.5, seed=i * 1.7)


# ---------------------------------------------------------------- The purse

@add("Purse", (28, 28, 30), "Base", "Leather", 6400, 1024, 0.6, standin="Ball", sink=2.0)
def purse(h):
    """A fat purse of soft leather, a rope through its neck, a pearl button, coins that have run out of it."""
    k, rng = h.k, random.Random(12)

    def body(inner):
        inner.k.ball((21.5, 20.5, 15), (0, 0, 7.0), 40, 24)
        inner.k.ball((17.5, 17, 16), (-0.6, 0.4, 12.0), 36, 22)
        inner.k.ball((9.5, 9.0, 11), (0.2, 0.3, 19.0), 30, 18)

    def folds(V, N):
        a, z = np.arctan2(V[:, 1] - 0.3, V[:, 0]), V[:, 2]
        up = sm(9, 20.5, z)
        pleat = np.sin(a * 11 + 1.1 * np.sin(a * 3) + 0.05 * z)
        lump = np.sqrt(np.clip(1 - (cells(V, 4.4, 5)[0] / 3.4) ** 2, 0, 1)) * sm(13, 5, z) * 0.55     # coins press through
        return 0.85 * pleat * up + 0.55 * pn(V, 6.5, 3) + lump + 0.10 * pn(V, 1.6, 4) - 0.25
    h.grown(body, 0.42, folds, "Leather", 3, shade=lambda V: 0.86 + 0.14 * pn(V, 7, 2), clip=((-13.6, -13.6, -0.4), (13.6, 13.6, 24)))

    def mouth(U, V):                                           # the frill over the neck
        a = U * TAU
        r = 3.6 + 5.8 * V ** 0.8 + (0.35 + 1.25 * V) * np.sin(a * 11 + 1.1 * np.sin(a * 3))
        z = 21.4 + 6.6 * V ** 0.75 + 0.9 * V * np.sin(a * 3 + 1.0) - 1.6 * V ** 3
        return np.stack([0.2 + r * np.cos(a), 0.3 + r * np.sin(a), z], -1)
    h.cloth(mouth, 200, 14, "Leather", 0.45, 0.95, 2, 0.05)
    k.lathe([(5.6, 23.6), (4.2, 23.0), (2.4, 22.3), (0.9, 21.7), (0, 21.5)], 88, lobe=lambda q, t: 1 + 0.10 * math.cos(11 * q), mat="Leather", ang=60, sh=0.30, wear=0.0)      # drawn shut
    a = np.linspace(0, TAU * 2.15, 110)
    h.rope(np.stack([0.2 + 4.9 * np.cos(a), 0.3 + 4.9 * np.sin(a), 20.6 + 1.5 * a / TAU], -1), 0.72, seed=3, raw=True)
    for s, way in ((1, -30), (-1, 25)):                        # two ends with knots
        d = np.array([math.cos(math.radians(135 + way)), math.sin(math.radians(135 + way))])
        P = curve([(d[0] * 4.8, d[1] * 4.8, 21.6), (d[0] * 7.6, d[1] * 7.6, 20.5), (d[0] * 9.3, d[1] * 9.3, 16.5), (d[0] * 11.0, d[1] * 11.0, 11.0 + s)], 40)
        h.rope(P, 0.55, seed=5 + s, raw=True)
        k.ball((2.4, 2.4, 2.8), tuple(P[-1]), 16, 10, mat="Linen")
    k.ball((3.4, 3.4, 3.4), (-4.9, 4.4, 21.4), 22, 14, mat="Shell")

    def coin(M, r=2.35):
        k.lathe([(0, 0), (r * 0.93, 0), (r, 0.10), (r, 0.42), (r * 0.93, 0.52), (r * 0.78, 0.52), (r * 0.74, 0.40), (0, 0.40)], 60, M=M, lobe=lambda q, t: 1 + 0.025 * math.cos(10 * q), mat="Brass", ang=40, wear=0.5)
        k.ball((r * 0.7, r * 0.42, 0.34), M=M @ T(0, 0, 0.42), seg=10, rows=6, mat="Brass", wear=0.7)
    lie = []
    for a, r, tilt, size in ((118, 11.4, 0, 2.4), (141, 11.5, 0, 2.4), (129, 11.0, 5, 2.4), (164, 11.4, 0, 2.3), (94, 11.5, 0, 2.4), (178, 11.6, 5, 2.4), (152, 11.0, -6, 2.4), (140, 11.2, 4, 2.3), (106, 11.2, -5, 2.3),
                             (232, 11.5, 0, 2.4), (246, 11.5, 6, 2.3), (30, 11.6, 0, 2.3), (52, 11.5, 0, 2.4), (320, 11.5, 0, 2.4)):
        x, y, _ = polar(r, a)                                  # each lies on those that were there before
        z = sum(0.5 for u, v in lie if math.hypot(u - x, v - y) < 4.2)
        lie.append((x, y))
        coin(T(x, y, z) @ RZ(a) @ RY(tilt) @ RZ(rng.uniform(0, 90)), size)
    coin(T(*polar(11.6, 108, 2.2)) @ RZ(108) @ RY(64), 2.4)    # one leans against the leather
    for i in range(9):                                         # a mended tear
        z = 6.5 + i * 0.95
        r = 10.6 - 0.045 * (z - 6) ** 2
        k.sweep([polar(r - 0.1, 196 - 3.4, z), polar(r + 0.42, 196, z + 0.25), polar(r - 0.1, 196 + 3.4, z + 0.5)], 0.24, 6, mat="Linen")


# ---------------------------------------------------------------- The beam

@add("Beam", (70, 200, 60), "Centre", "Wood", 7800, 1024, 3.0, stretch=3.0)
def beam(h):
    """A baulk across a canal that sweeps the deck: tarred timber bound with iron, a shoe of steel with blunt studs on the side that strikes, tow rope, weed. Always used three times as long as it is, and drawn for that."""
    k, rng = h.k, random.Random(6)
    hew = lambda X, N: 0.9 * hc.facets(X * np.array([1, 0.35, 1]), 15, 3.0, 0.10, False)
    h.stone((-25, -297, -23), (25, 297, 23), (2.4, 4.2, 2.4), r=4.2, rough=0.45, bites=2.2, corners=1.2, split=0.0, skip=(), seed=8, mat="Wood", shade=0.56, crack=0.0,
            cover=lambda W: 0.55 * sm(2, -22, W[:, 2] + 9 * pn(W, 30, 2)),
            carve=lambda X, N: 1.1 * pn(X, np.array([3.4, 90, 3.4]), 2) + 0.6 * pn(X, np.array([1.6, 40, 1.6]), 5) - 3.4 * sm(0.75, 0.2, np.abs(pn(X, np.array([15, 260, 15]), 9)) * 14) + 0.7 * np.asarray(hew(X, N)))
    for i, y in enumerate((-286, -176, -58, 66, 182, 286)):    # iron bands
        w = 15 if abs(y) > 280 else 10
        for s in (-1, 1):
            iron(h, (1.9, w, 52), T(s * 26.2, y, 0), "Rust", 3 + i + s, 1.3, 0.7, 0.16)
            iron(h, (54, w, 1.9), T(0, y, s * 24.4), "Rust", 13 + i + s, 1.3, 0.7, 0.16)
            for z in (-13, 13):
                bolt(h, (s * 27.0, y, z), (s, 0, 0), 2.6, "Rust", True)
        for x in (-14, 14):
            bolt(h, (x, y, 25.2), (0, 0, 1), 2.6, "Rust", True)
    # The shoe that strikes, towards -X, and a plain one behind.
    iron(h, (3.0, 588, 19), T(-28.4, 0, 2), "Steel", 21, 1.3, 1.0, 0.25, shade=1.0)
    for i in range(12):
        y = -270 + 49 * i
        k.lathe([(5.6, -0.5), (5.4, 1.4), (4.0, 3.6), (2.0, 4.6), (0, 4.9)], 26, M=aim((-1, 0, 0), (-29.9, y, 2)), mat="Steel", ang=50, wear=0.55)
    iron(h, (2.0, 560, 9), T(26.6, 0, 2), "Steel", 23, 1.3, 0.8, 0.2)
    # Tow rope: three lashings, one end torn.
    for j, (y, n) in enumerate(((-118, 7), (6, 5), (124, 8))):
        pts = []
        corner = [(-29.6, -26), (-29.6, 26.4), (29.2, 26.4), (29.2, -26)]
        for i in range(n * 4 + 1):
            c, d = corner[i % 4], corner[(i + 1) % 4]
            for t in np.linspace(0, 1, 16, endpoint=False):
                x, z = lerp(c[0], d[0], t), lerp(c[1], d[1], t)
                q = 1 - 0.10 * abs(2 * t - 1) ** 5
                pts.append((x * q, y + (i + t) / 4 * 4.5 - n * 2.2 + 0.5 * math.sin(i * 2.2), z * q))
        h.rope(pts, 2.15, seed=4 + j, raw=True, shade=1.0)
        end = pts[-1]
        h.rope([end, (24, end[1] + 6, 28), (8, end[1] + 15, 27.6), (-8, end[1] + 12, 27.4), (-16, end[1] + 24, 27.0)], 1.9, seed=9 + j, amount=1.0)
    # An eye and a few links of the chain it once hung by.
    for y in (-236, 236):
        k.torus(5.0, 1.6, M=T(0, y, 26.5) @ RY(90) @ RX(0), seg=24, sides=9, mat="Rust")
        chain(h, [(0, y, 27), (7, y + 8, 28), (17, y + 11, 27), (25, y + 20, 27)], 1.7, "Rust")
    limpets(h, [((-26.2, y, z), (-1, 0, 0), 13, 15) for y, z in ((-228, -15), (-96, -14), (40, -16), (154, 17), (232, -14))] + [((26.2, y, z), (1, 0, 0), 13, 14) for y, z in ((-210, -14), (98, 14), (240, -12))]
            + [((x, y, 23.4), (0, 0, 1), 14, 15) for x, y in ((12, -214), (-10, 92), (13, 216))], rng, 1.2, 3.4)
    for i, y in enumerate((-262, -208, -146, -86, -30, 40, 96, 158, 214, 262)):
        s = -1 if i % 3 else 1
        h.blade([(s * 20, y, 25.2), (s * 30.5, y + 3, 21), (s * 32.4, y + 6, 2), (s * 31.5, y - 3, -29)], [1.6, 4.4, 4.8, 3.6, 0.5], "Kelp", 3, 26, 0.25, 2.2, (0, 1, 0), 0.6, seed=i * 1.9)


# ---------------------------------------------------------------- Making one

def squash(obj, by):
    """Along Y, after all paint and pictures are done at true length."""
    V = np.zeros(len(obj.data.vertices) * 3)
    obj.data.vertices.foreach_get("co", V)
    V = V.reshape(-1, 3)
    V[:, 1] /= by
    obj.data.vertices.foreach_set("co", V.ravel())
    obj.data.update()


def bent_normals(by):
    """The normal picture of a piece that is stretched along Y in the game: the material carries normals with the stretch, so it is taken out here."""
    real = hc.save_png

    def save(a, path, alpha):
        if path.endswith("_N.png"):
            a = a.copy()
            n = a[..., :3] * 2 - 1
            n[..., 1] /= by
            n /= np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-6)
            a[..., :3] = n * 0.5 + 0.5
        real(a, path, alpha)
    return real, save


def solid_glass():
    """Glass is an opaque material in the game, unlike in the colleague's previews."""
    real = hc.preview

    def preview(name):
        mat = real(name)
        if name == "Glass":
            for n in mat.node_tree.nodes:
                if n.type == "BSDF_PRINCIPLED":
                    n.inputs["Alpha"].default_value = 1.0
                    n.inputs["Roughness"].default_value = 0.14
        return mat
    hc.preview = preview


def build(row, rich=True):
    size = list(row["size"])
    size[1] *= row["stretch"]
    h = lands.Piece(dict(row, size=tuple(size)), tile=row["name"] == "SM_Side_Water")
    h.rich = rich
    row["make"](h)
    return h


def one(key, args):
    began = time.time()
    kc.reset_scene()
    row = PIECES[key]
    name, by = row["name"], row["stretch"]
    h = build(row)
    rich = h.finish()
    rich.name = rich.data.name = name + "_HD"
    if h.notes:
        print("note", name, h.notes)

    def facts_of(V, obj, mats, **more):
        lo, hi = V.min(0), V.max(0)
        return dict(slots=list(mats), hulls=0, size=[round(float(v), 1) for v in hi - lo], low=[round(float(v), 1) for v in lo], high=[round(float(v), 1) for v in hi], box=[float(v) for v in row["size"]],
                    pivot=row["pivot"], standin=row["standin"], mat=row["mat"], collision="Off", sill=0, region="side", base=name, what=row["what"], skins={}, tris=len(obj.data.polygons), **more)
    small = None
    real, save = bent_normals(by)
    if not args.look:
        if row["water"]:
            low = build(row, False)
            small = low.finish()
            small.name = small.data.name = name
        else:
            hc.save_png = save if by != 1 else real
            small = h.light(row["light"], os.path.join(args.out, "Textures"), row["picture"], row["cage"])
            hc.save_png = real
    facts = {}
    for o in [rich] + ([small] if small else []):
        if by != 1:
            squash(o, by)
        if row["sink"]:                                        # the code seats it that much over the floor
            o.data.transform(T(0, 0, -row["sink"]))
        V, _ = hc.read_mesh(o.data)
        more = {} if o is rich or row["water"] else {"pictures": ["T_" + name[3:] + "_N", "T_" + name[3:] + "_P"]}
        facts[o.name] = facts_of(V, o, h.mats, **more)
        if not args.look:
            kc.export_fbx([o], os.path.join(args.out, o.name + ".fbx"))
    if not args.look:
        kc.update_manifest(args.out, facts, MANIFEST)
    pictures(key, rich, "", args)
    if small:
        pictures(key, small, "_light", args)
    print(f"SIDE {name:<20} {len(rich.data.polygons):>7} tris, light {len(small.data.polygons) if small else 0:>5}, size {'x'.join('%g' % s for s in facts[rich.name]['size'])}, slots {','.join(h.mats)}; {time.time() - began:.0f} s", flush=True)


# ---------------------------------------------------------------- Check pictures

def plain(name, colour, rough=0.8):
    mat = bpy.data.materials.get(name) or bpy.data.materials.new(name)
    if mat.node_tree is None:
        mat.use_nodes = True
    b = next(n for n in mat.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    b.inputs["Base Color"].default_value, b.inputs["Roughness"].default_value = (*colour, 1), rough
    return mat


def helper(name, make, colour):
    """A plain body for scale: figure, ground, wall."""
    k = kc.Kit(name, "Slate")
    make(k)
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(p) for p in k.v], [], k.f)
    me.materials.append(plain("helper " + name, colour))
    for p in me.polygons:
        p.use_smooth = name == "figure"
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    return o


def figure(at, yaw=0):
    """180 cm tall, in the colours of nobody."""
    def make(k):
        for s in (-1, 1):
            k.sweep([(0, s * 9, 0), (0, s * 10, 45), (0, s * 9, 88)], [6, 7.5, 9.5], 12)
            k.box((24, 9, 7), (5, s * 9, 3.5), c=2)
            k.sweep([(0, s * 21, 145), (2, s * 27, 118), (10, s * 25, 92)], [6, 5, 4], 10)
        k.sweep([(0, 0, 84), (0, 0, 110), (0, 0, 138), (0, 0, 150)], [16, 15, 19, 9], 16)
        k.ball((20, 18, 25), (1, 0, 167.5), 20, 12)
    o = helper("figure", make, (0.30, 0.30, 0.32))
    o.matrix_world = T(*at) @ RZ(yaw)
    return o


def ground(size=1600, tiles=True, z=0.0):
    def make(k):
        n = 8 if tiles else 1
        s = 400
        for i in range(-2, 3):
            for j in range(-2, 3):
                k.box((s - 2, s - 2, 20), (i * s, j * s, z - 10), c=1.2)
    return helper("ground", make, (0.075, 0.085, 0.095))


def copies(obj, places):
    out = []
    for m in places:
        o = bpy.data.objects.new(obj.name + " copy", obj.data)
        o.matrix_world = m
        bpy.context.scene.collection.objects.link(o)
        out.append(o)
    return out


def shoot(path, target, span, yaw=135, pitch=52, width=760, height=560, samples=28, hide=(), lens=None, lamps=()):
    """Orthographic, from where the game's camera stands (Blender 135), or with a lens like the game's."""
    scene = bpy.context.scene
    hc.clear_extras()
    kc.setup_render(width, height, samples)
    scene.cycles.use_denoising = True
    bg = scene.world.node_tree.nodes["Background"].inputs
    bg[0].default_value, bg[1].default_value = (0.10, 0.16, 0.20, 1), 0.85
    for o in scene.objects:
        o.hide_render = o in hide
    cam, right, up, away = kc.ortho_camera(yaw, pitch, span, target)
    if lens:
        cam.data.type, cam.data.angle = "PERSP", math.radians(lens[0])
        cam.location = Vector(target) + away * lens[1]
    kc.add_sun(-(away * 0.45 + up * 1.0 + right * 1.1), 6.0, (1.0, 0.86, 0.66), 4)
    kc.add_sun(-(right * -1.2 + up * 0.35 + away * 0.3), 1.6, (0.45, 0.75, 1.0), 14)
    for at, power, colour in lamps:
        lamp = bpy.data.lights.new("Lamp", "POINT")
        lamp.energy, lamp.shadow_soft_size, lamp.color = power, 12, colour
        o = bpy.data.objects.new("Lamp", lamp)
        o.location = at
        scene.collection.objects.link(o)
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    for o in scene.objects:
        o.hide_render = False


def pictures(key, obj, tail, args):
    """_game: as it stands in the game, seen from its camera, with a figure of 180 cm. _near: the piece alone, close."""
    scene = bpy.context.scene
    others = [o for o in scene.objects if o is not obj]
    I = Matrix.Identity(4)
    S = PIECES[key]["stretch"]
    stage, man, at, span = [I], (150, 0, 0), (0, 0, 40), 620
    extra = []
    if key == "DoorLeaf":                                      # shut, as AGloamDoors hangs them, one opened by 100 degrees
        stage = [T(0, -100, 0), T(0, 200, 0) @ RZ(-62) @ T(0, -100, 0)]
        man, at, span = (-120, 60, 0), (0, 0, 110), 640
        extra = [(0, -230, 160, 40, 60, 320), (0, 230, 160, 40, 60, 320)]
    elif key == "Gate":
        man, at, span = (-130, 40, 0), (0, 0, 110), 640
        extra = [(0, -230, 160, 40, 60, 320), (0, 230, 160, 40, 60, 320)]
    elif key == "Press":
        stage, man, at, span = [I], (-90, 290, 0), (0, 40, 40), 720
    elif key == "Pane":
        stage = [T(400 * i, 400 * j, 6) for i, j in ((0, 0), (-1, 0), (0, 1))]
        man, at, span = (60, -60, 6), (-60, 60, 30), 1050
    elif key == "Hole":
        stage, man, at, span = [T(0, 0, 4)], (-260, 0, 0), (-40, 20, 30), 720
    elif key == "Water":
        stage = [T(400 * i, 400 * j, 14) for i in (0, -1) for j in (0, 1)]
        man, at, span = (-200, 200, 0), (-180, 180, 30), 1150
    elif key == "Well":
        man, at, span = (-60, -170, 0), (0, -30, 60), 480
    elif key == "Purse":
        stage, man, at, span = [T(0, 0, 2)], (60, -60, 0), (20, -20, 60), 330
    elif key == "Beam":
        stage, man, at, span = [T(0, 0, 120) @ SC(1, S, 1)], (-150, 0, 0), (0, 0, 80), 860
    men = [figure(man, 135)]
    floor = ground()
    walls = [helper("wall%d" % i, lambda k, e=e: k.box((e[3], e[4], e[5]), (e[0], e[1], e[2]), c=2), (0.10, 0.11, 0.12)) for i, e in enumerate(extra)]
    set_ = copies(obj, stage)
    shoot(os.path.join(args.shots, key + tail + "_game.png"), at, span, hide=others + [obj])
    for o in men + walls:
        bpy.data.objects.remove(o)
    near = {"DoorLeaf": (330, 172, 14), "Gate": (420, 160, 22), "Press": (470, 160, 38), "Pane": (440, 135, 60), "Hole": (440, 135, 52), "Water": (300, 135, 40), "Well": (250, 150, 44), "Purse": (54, 140, 34), "Beam": (300, 118, 34)}[key]
    aim_at = {"DoorLeaf": (0, -100, 138), "Gate": (0, 0, 140), "Press": (0, 0, 40), "Well": (0, 0, 35), "Purse": (0, 0, 13), "Beam": (0, -140, 120)}.get(key, (0, 0, 0))
    if not tail:
        shoot(os.path.join(args.shots, key + "_near.png"), aim_at, near[0], near[1], near[2], hide=others + [obj])
    for o in set_ + [floor]:
        bpy.data.objects.remove(o)


# ---------------------------------------------------------------- A room out of the exported files

def bring(name, args, stock={}):
    if name not in stock:
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=os.path.join(args.out, name + ".fbx"))
        body = next(o for o in bpy.data.objects if o not in before)
        body.data.transform(body.matrix_world)
        with open(os.path.join(args.out, MANIFEST), encoding="utf-8") as f:
            facts = json.load(f)[name]
        V, _ = hc.read_mesh(body.data)
        body.data.transform(SC(max(facts["size"]) / float(np.ptp(V, axis=0).max())))
        V, _ = hc.read_mesh(body.data)
        off = max(np.abs(V.min(0) - np.array(facts["low"])).max(), np.abs(V.max(0) - np.array(facts["high"])).max())
        names = [s.name.split(".")[0] for s in body.material_slots]
        print(f"FBX {name}: slots {'as listed' if names == facts['slots'] else names}, {off:.2f} cm off the manifest, {len(body.data.polygons)} faces, uv sets {len(body.data.uv_layers)}")
        for i, slot in enumerate(names):
            body.material_slots[i].material.name = "from_fbx"
            body.material_slots[i].material = hc.preview(slot)
        stock[name] = body.data
        bpy.data.objects.remove(body)
    return stock[name]


def room(args, tail):
    kc.reset_scene()
    put = []

    def lay(key, m):
        o = bpy.data.objects.new(key, bring("SM_Side_" + key + tail, args))
        o.matrix_world = m
        bpy.context.scene.collection.objects.link(o)
        put.append(o)
    ground()
    for i, j in ((0, -1), (0, 0), (-1, 0), (0, 1)):
        lay("Hole" if (i, j) == (0, 0) else "Pane", T(400 * i, 400 * j, 4 if (i, j) == (0, 0) else 6))
    lay("Well", T(-400, 400, 0))
    lay("Purse", T(-330, 235, 2))
    lay("Press", T(-400, -400, 0))
    lay("Gate", T(200, 400, 0))
    lay("DoorLeaf", T(200, -500, 0))
    lay("DoorLeaf", T(200, -300, 0))
    lay("Beam", T(-800, 0, 120) @ SC(1, 3, 1))
    for i in (-2, -1, 0):
        lay("Water", T(400 * i, 800, 14))
    figure((-230, 330, 0), 135)
    figure((-190, -160, 6), 60)
    shoot(os.path.join(args.shots, "room" + tail + ".png"), (-190, 90, 60), 1000, width=1280, height=800, samples=40, lens=(50, 1800), lamps=[((-400, 400, 170), 9e5, (0.45, 0.95, 0.75)), ((-200, -200, 260), 1.6e6, (1, 0.7, 0.4))])


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--out", default=HERE)
    ap.add_argument("--shots", default=os.path.join(HERE, "Shots"))
    ap.add_argument("--look", action="store_true")
    ap.add_argument("--room", action="store_true")
    args = ap.parse_args(argv)
    os.makedirs(args.shots, exist_ok=True)
    solid_glass()
    bad = []
    for key in ([] if args.room and not args.only else PIECES):
        if args.only and key not in args.only.split(","):
            continue
        try:
            one(key, args)
        except Exception:
            traceback.print_exc()
            bad.append(key)
    if args.room:
        for tail in ("_HD", ""):
            room(args, tail)
    print("SIDE DONE", "problems: " + ", ".join(bad) if bad else "no problems", flush=True)
    if bad:
        raise SystemExit(3)


if __name__ == "__main__":
    main()
