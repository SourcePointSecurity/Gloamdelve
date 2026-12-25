"""GLOAMDELVE: the Mayor of Tin, a clockwork mayor in parts for the puppet system. See Docs/ART_V4B.md, section Bosses.

python Tools\\blender_gate.py --limit 900 -- --python Tools\\blender\\art4b_mayor.py -- --only Mayor_* --state whole,hurt --export
  --quick          no contact shadow (for looking at shapes)
  --shots a,b,c    pictures of the assembled mayor from the kept parts: game, front, back, open, hurt, light, parts
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art4b_bosses_core import *  # noqa: E402,F401,F403
import art4b_bosses_core as bc  # noqa: E402
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar, smooth01, wob  # noqa: E402

SPECS = {}
cos, sin, pi = np.cos, np.sin, math.pi


def piece(name, mat, light, size=512, **kw):
    def deco(fn):
        SPECS["SM_" + name] = dict(draw=fn, mat=mat, light=light, size=size, **{"fair": True, **kw})
        return fn
    return deco


# ---------------------------------------------------------------- The coat: one surface that everything on the breast is laid on

def _table(rows):
    rows = np.array(rows, float)
    z = np.linspace(rows[0, 0], rows[-1, 0], 400)
    out = [z]
    for c in range(1, rows.shape[1]):
        v = np.interp(z, rows[:, 0], rows[:, c])
        g = np.exp(-np.linspace(-2, 2, 41) ** 2)
        out.append(np.convolve(np.pad(v, 20, "edge"), g / g.sum(), "valid"))
    return out


#            z    deep  wide  forward
COAT = _table([(-34, 64, 80, 2), (-20, 62, 76, 2), (0, 64, 75, 4), (22, 71, 80, 7), (46, 76, 85, 9), (70, 73, 86, 7), (95, 63, 85, 3), (116, 53, 82, 0), (128, 47, 74, -1), (138, 41, 60, -1),
               (146, 35, 42, 0), (156, 29, 31, 1)])
FAT = 2.35
DOOR_Y, DOOR_LO, DOOR_HI = 47.0, -4.0, 90.0
HINGE = (72.0, 47.0, 40.0)                                     # in Blender's axes, for the left door


def coat(th, z, g=0.0):
    a, b, cx = (np.interp(z, COAT[0], c) for c in COAT[1:])
    c, s = cos(th), sin(th)
    r = (np.abs(c) ** FAT + np.abs(s) ** FAT) ** (-1 / FAT)
    return V3(cx + (a + g) * r * c, (b + g) * r * s, z)


def breast(y, z, g=0.0):
    """The front of the same surface, by how far to the side."""
    a, b, cx = (np.interp(z, COAT[0], c) for c in COAT[1:])
    return V3(cx + (a + g) * np.maximum(1e-4, 1 - np.minimum(0.999, np.abs(y) / (b + g)) ** FAT) ** (1 / FAT), y, z)


def _solve(y, z):
    y, z = np.broadcast_arrays(np.asarray(y, float), np.asarray(z, float))
    lo, hi = np.zeros(y.shape), np.full(y.shape, pi / 2)
    for _ in range(26):
        mid = (lo + hi) / 2
        less = coat(mid, z)[..., 1] < np.abs(y)
        lo, hi = np.where(less, mid, lo), np.where(less, hi, mid)
    return (lo + hi) / 2


def rosette(x, y, r, petals=8, deep=1.0):
    """Pressed flower: height in cm at x, y from its middle."""
    q, a = np.hypot(x, y), np.arctan2(y, x)
    out = r * (0.62 + 0.38 * np.abs(cos(a * petals / 2)) ** 0.7)
    leaf = np.clip(1 - q / out, 0, 1) ** 0.55 * (0.55 + 0.45 * np.abs(cos(a * petals / 2)))
    line = np.exp(-((q - out * 1.10) / 0.75) ** 2)
    dome = np.sqrt(np.clip(1 - (q / (r * 0.24)) ** 2, 0, 1))
    return deep * (0.85 * leaf + 0.6 * line + 0.7 * dome)


def scrolls(x, y, w, h, deep=0.8):
    """Pressed frame with a curl in each corner."""
    dx, dy = w / 2 - np.abs(x), h / 2 - np.abs(y)
    edge = np.minimum(dx, dy)
    frame = np.exp(-((edge - 4.2) / 0.7) ** 2) * (np.minimum(dx, dy) > 2.6)
    cx, cy = dx - 9.5, dy - 9.5
    q, a = np.hypot(cx, cy), np.arctan2(cy, cx)
    curl = np.exp(-(((q / 1.75 - a / math.tau + 0.15) % 1.0 - 0.5) / 0.20) ** 2) * (q < 4.9)
    return deep * np.maximum(frame, 0.9 * curl)


def tin_plate(p, u0, u1, z0, z1, g=0.0, step=0.95, motif="rose", mat="Steel", bolts=True, flare=2.2, hurt=0.0, cover=0.12, seed=0, mirror=1):
    """One plate of the coat. u0, u1: angles, numbers or fn(z). hurt: 0 whole, up to 1 torn and pushed in."""
    f0, f1 = (x if callable(x) else (lambda z, x=x: np.full(np.shape(z), float(x))) for x in (u0, u1))

    def fn(u, v):
        z = z0 + (z1 - z0) * v
        th = f0(z) + (f1(z) - f0(z)) * u
        if hurt:
            z = z + hurt * 3.0 * pn(V3(u * 3, v * 3, seed), 0.8, seed)
        q = coat(mirror * th, z, g + flare * (1 - v) ** 1.6)
        return q
    mid = (z0 + z1) / 2
    ends = coat(np.linspace(float(f0(mid)), float(f1(mid)), 24), mid, g)
    w, h = np.linalg.norm(np.diff(ends, axis=0), axis=1).sum(), z1 - z0

    def lift(u, v, P):
        x, y = (u - 0.5) * w, (v - 0.5) * h
        edge = np.minimum((np.minimum(u, 1 - u)) * w, np.minimum(v, 1 - v) * h)
        out = -1.7 * (1 - sm(0.0, 1.0, edge)) + 0.55 * np.exp(-((edge - 1.6) / 0.6) ** 2)
        out = out + scrolls(x, y, w, h, 0.7)
        if motif == "rose":
            out = out + rosette(x, y, min(w, h) * 0.27, 8, 1.15)
        elif motif == "bars":
            out = out + 0.8 * np.exp(-(((x / 4.6) % 1.0 - 0.5) / 0.18) ** 2) * sm(6, 8, edge)
        out = out + 0.30 * pn(P, 13, seed + 2) + 0.10 * pn(P, 4, seed)
        if hurt:
            out = out - hurt * 5.0 * np.clip(pn(P, 17, seed + 9) + 0.05, 0, 1) + hurt * 0.8 * pn(P, 5, seed + 4)
        return out
    cut = None
    if hurt > 0.5:
        def cut(u, v):
            n = pn(V3(u * w / 10, v * h / 10, seed), 1.0, seed + 5) + 0.5 * pn(V3(u * w / 10, v * h / 10, seed), 0.35, seed + 6)
            return 0.42 - hurt * 0.55 * n - 0.62 * np.exp(-(((u - 0.5) / 0.5) ** 2 + ((v - 0.12) / 0.45) ** 2))
    F = (lambda u, v: fn(1 - u, v)) if mirror < 0 else fn
    L = lift if mirror > 0 else (lambda u, v, P: lift(1 - u, v, P))
    C = None if cut is None else (cut if mirror > 0 else (lambda u, v: cut(1 - u, v)))
    p.skin(F, max(8, w / step), max(6, h / step), 0.5, mat, lift=L if p.hi else (lambda u, v, P: 0 * u), cut=C, back=hurt > 0.5, shade=lambda u, v, P: 0.80 + 0.20 * sm(0, 0.25, v),
           cover=lambda u, v, P: cover + 0.35 * sm(0.1, 0.5, pn(P, 26, seed + 11)) + 0.25 * sm(0.25, 0.0, v), wear=1.2, lo=(3, 2))
    if bolts:
        gone = None if not hurt else (lambda a, b: pn(V3(a * 9, b * 9, seed), 1.1, 3) > 0.05)
        p.edge_rivets(F, 7.6, 2.4, 1.05, "Brass", "v0 v1", skip=gone, lift=0.5)
    return F


def door_edge(z):
    return _solve(DOOR_Y, z)


def strip(p, path, wide, t=1.0, mat="Brass", up=(0, 0, 1), **kw):
    """Flat band of metal along a path; wide across up."""
    p.k.sweep([Vector(q) for q in path], 1.0, 8, section=[(wide / 2 * a, t / 2 * b) for a, b in ((-1, -1), (-0.86, -1.25), (0.86, -1.25), (1, -1), (1, 1), (0.86, 1.25), (-0.86, 1.25), (-1, 1))],
              up=up, mat=mat, ang=40, **kw)


def spring(p, at, way, r=5.0, turns=5, t=0.55, bow=(0, 0, 0)):
    """A spring that has jumped out."""
    a, w = Vector(at), Vector(way)
    n = int(turns * (16 if p.hi else 7))
    side = w.normalized().orthogonal().normalized()
    other = w.normalized().cross(side)
    pts = []
    for i in range(n + 1):
        s = i / n
        rr = r * (1 - 0.35 * s)
        pts.append(a + w * s + Vector(bow) * s * s + (side * math.cos(TAU * turns * s) + other * math.sin(TAU * turns * s)) * rr)
    kc.Kit.sweep(p.k, pts, t, 8 if p.hi else 4, mat="Steel", wear=0.35)


# ---------------------------------------------------------------- Torso

@piece("Mayor_Torso", "Steel", 1500, 1024)
def torso(p):
    k, H = p.k, p.hurt
    rows = [(-30, 8), (2, 50), (44, 92), (86, 124)]
    lost = {(1, 1, 1), (2, -1, 0)} if H else set()            # plates that are gone: row, side, column
    torn = {(2, 1, 1): 0.9, (3, 1, 0): 0.55, (1, -1, 2): 0.75, (0, 1, 1): 0.5, (3, -1, 2): 0.45, (0, -1, 0): 0.4, (1, -1, 1): 0.35} if H else {}
    for r, (z0, z1) in enumerate(rows):
        for side in (1, -1):
            start = door_edge if r in (1, 2) else (lambda z, r=r: np.full(np.shape(z), 0.0 if r == 0 else 0.62))
            cuts = [0.0, 0.34, 0.68, 1.0]
            for c in range(3):
                if (r, side, c) in lost:
                    continue
                a = lambda z, f=cuts[c], s=start: s(z) + (pi - s(z)) * f + (0.012 if f else 0.016)
                b = lambda z, f=cuts[c + 1], s=start: s(z) + (pi - s(z)) * f - (0.012 if f < 1 else 0.02)
                tin_plate(p, a, b, z0, z1, g=0.9 * r, motif="rose" if (r + c) % 2 else "bars" if r == 0 else "rose", hurt=torn.get((r, side, c), 0.10 if H else 0.0), seed=r * 7 + c * 3 + side,
                          mirror=side, flare=2.6 if r else 4.5)
    # Seam straps in brass over the joints.
    if p.hi:
        for r, (z0, z1) in enumerate(rows[:3]):
            for side in (1, -1):
                for f in (0.34, 0.68):
                    if H and (r, side) in ((1, 1), (2, 1), (2, -1)):
                        continue
                    z = np.linspace(z0 + 1, z1 - 4, 14)
                    s = door_edge(z) if r in (1, 2) else 0.0
                    th = s + (pi - s) * f
                    q = coat(side * th, z, 0.9 * r + 1.4)
                    strip(p, q, 3.4, 0.9, "Brass", up=tuple(np.cross(q[7] - [0, 0, q[7][2]], (0, 0, 1))))
    # The inside: a dark barrel with hoops.
    p.skin(lambda u, v: coat(np.where(True, 0.60 + (TAU - 1.20) * u, 0), -26 + 150 * v, -7.0), 90, 46, 1.0, "Rust", back=True, shade=0.34, cover=0.35, wear=0.5, lo=(12, 3),
           lift=lambda u, v, P: 1.6 * np.exp(-(((v * 5) % 1.0 - 0.5) / 0.09) ** 2))
    p.skin(lambda u, v: coat(np.full(np.shape(u), 0.0) + TAU * u, -22 + 0 * v, 0) * V3(v, v, np.ones(np.shape(v))) * 0.97 + V3(0, 0, 0 * v), 60, 10, 1.0, "Rust", wrap=True, back=True, shade=0.4, lo=(14, 1))
    # Door frame: a brass surround with hinges.
    for side in (1, -1):
        z = np.linspace(DOOR_LO - 3, DOOR_HI + 3, 26)
        strip(p, breast(np.full(26, side * (DOOR_Y + 1.8)), z, 2.2), 4.2, 2.2, "Brass", up=(0, 1, 0))
        for hz in (12, 40, 68):
            m = breast(side * (DOOR_Y + 0.6), hz, 3.6)
            k.tube(2.3, 13, (m[0], m[1], hz - 6.5), 12, c=0.5, mat="Steel")
            k.ball(5.0, (m[0], m[1], hz + 7.0), 12, 8, mat="Brass")
    y = np.linspace(-DOOR_Y - 2, DOOR_Y + 2, 40)
    strip(p, breast(y, DOOR_HI + 3.0, 2.4), 4.6, 2.4, "Brass")
    # Belt with the town's wheel for a buckle.
    th = np.linspace(-pi, pi, 80)
    if p.hi:
        p.skin(lambda u, v: coat(TAU * u, DOOR_LO - 9 + 8 * v, 3.6), 180, 9, 1.4, "Leather", rim=0.5, wrap=True, shade=0.9)
        for e in (-9.4, -0.8):
            strip(p, coat(th, DOOR_LO + e, 4.4), 1.0, 1.2, "Brass")
    else:
        p.skin(lambda u, v: coat(TAU * u, DOOR_LO - 9 + 8 * v, 4.0), 180, 9, 1.4, "Leather", wrap=True, lo=(16, 1))
    m = T(*breast(0.0, DOOR_LO - 5.0, 5.5)) @ RY(90)
    k.gear(10.5, 14, 2.4, M=m, mat="Brass", spokes=6)
    k.ball((9, 9, 5), M=m @ T(0, 0, 1.0), mat="Shell", sh=1.0)
    # Shirt front, a bow of tin and two lapels.
    p.skin(lambda u, v: breast((u - 0.5) * mix(116, 84, v), 83 + 46 * v, -1.8), 40, 16, 0.8, "Slate", back=False, lo=(6, 1), shade=0.9)
    p.skin(lambda u, v: breast((u - 0.5) * mix(66, 38, v), 90 + 52 * v, -0.4 + 1.5 * cos((u - 0.5) * pi)), 46, 34, 0.8, "Shell", back=False, lo=(4, 2), wear=-1.6,
           lift=lambda u, v, P: 0.7 * np.exp(-((((u - 0.5) * 9) % 1.0 - 0.5) / 0.16) ** 2) * (np.abs(u - 0.5) > 0.10))
    for z in (100, 111, 122):
        q = breast(0.0, float(z), 1.6)
        k.ball((4, 4.6, 4.6), tuple(q), 12, 8, mat="Brass")
    for side in (1, -1):
        def lapel(u, v, side=side):                           # v up, u from the inner edge outwards
            inner = mix(20, 15, v) + 6 * sin(v * pi)
            outer = np.interp(v, (0, 0.30, 0.60, 0.68, 0.70, 0.86, 1), (22, 47, 55, 53, 40, 45, 31))
            yy = mix(inner, np.maximum(outer, inner + 1), u)
            z = 93 + 52 * v
            return breast(side * yy, z, 3.0 + 3.6 * sin(u * pi * 0.5) + 1.5 * u)
        F = lapel if side > 0 else (lambda u, v: lapel(1 - u, v))
        p.skin(F, 30, 48, 1.3, "Slate", rim=0.6, wide=1.8, inner=None, lo=(2, 5), shade=0.92, wear=1.3, lift=lambda u, v, P: 0.25 * pn(P, 9, 4))
        if p.hi:
            v = np.linspace(0.02, 0.98, 60)
            strip(p, lapel(np.full(60, 1.0), v), 1.6, 1.5, "Brass", up=(1, 0, 0.4))
        # The bow under his chin.
        def bow(u, v, side=side):
            f = 6.0 + 7.5 * u ** 0.8 * (1 - 0.25 * u ** 6)
            bulge = 3.6 * sin(np.clip(u, 0, 1) * pi * 0.9 + 0.2)
            return V3(47 + bulge - 2.5 * u, side * (3 + 21 * u), 137 + (v - 0.5) * 2 * f * (0.42 + 0.75 * u))
        p.skin(bow if side > 0 else (lambda u, v: bow(1 - u, v)), 26, 26, 1.2, "Cloth", rim=0.6, back=True, lo=(2, 2), shade=1.0,
               lift=lambda u, v, P: 0.9 * np.exp(-(((v * 5) % 1.0 - 0.5) / 0.25) ** 2))
    k.ball((9, 8, 11), (50, 0, 137), 16, 10, mat="Brass")
    # Shoulders closed on top, and a high collar open in front.
    p.skin(lambda u, v: coat(TAU * u, 120 + 34 * v, 0.8 * (1 - v)), 150, 30, 1.0, "Steel", wrap=True, back=False, lo=(16, 3), cover=0.12, wear=1.1,
           lift=lambda u, v, P: 0.8 * np.exp(-(((u * 24) % 1.0 - 0.5) / 0.12) ** 2) * sm(0.1, 0.25, v) * sm(0.98, 0.8, v) + 0.25 * pn(P, 11, 5))
    def collar(u, v):
        th = 0.52 + (TAU - 1.04) * u
        r = 31 + 8 * v ** 1.5 + 3 * v * np.exp(-((u - 0.0) / 0.10) ** 2) + 3 * v * np.exp(-((u - 1.0) / 0.10) ** 2)
        return V3(2 + r * cos(th), r * 1.06 * sin(th), 149 + 17 * v * (1 - 0.15 * cos(th)))
    p.skin(collar, 96, 22, 1.5, "Slate", rim=0.7, wide=2.0, lo=(12, 1), wear=1.3)
    if p.hi:
        u = np.linspace(0, 1, 70)
        strip(p, collar(u, np.ones(70)), 1.5, 1.8, "Brass")
    # Neck: a bellows.
    k.lathe([(17, 140)] + [q for i in range(6) for q in ((21, 144 + 3.4 * i), (16.5, 145.7 + 3.4 * i))] + [(18, 166)], 22, mat="Leather", ang=60, sh=0.8)
    # In the small of his back: the hole for his own key.
    m = T(*coat(pi, 62.0, 3.4)) @ RY(-90) @ RZ(180)
    k.lathe([(17, -2.5), (17.5, 1.2), (15.5, 2.8), (9.5, 2.0), (9.0, 0.4), (0, 0.2)], 36, M=m, mat="Brass")
    k.box((7, 7, 9), (0, 0, 3.5), c=0.9, M=m, mat="Steel")
    k.ticks(13.4, 24, (1.8, 0.7, 0.8), 2.4, M=m, long_every=6, mat="Slate", sh=0.4)
    for i in range(6):
        q = polar(15.4, 60 * i + 30, 2.4)
        k.bolt(m @ Vector(q), m.to_3x3() @ Vector((0, 0, 1)), 1.3)
    if H:
        for hole, way in (((1, 1, 1), 1.75), ((2, -1, 0), -1.35)):
            at = coat(way, (rows[hole[0]][0] + rows[hole[0]][1]) / 2, -6.0)
            out = Vector((at[0], at[1], 0)).normalized()
            m = aim(out, at)
            k.gear(13, 14, 2.6, M=m @ T(-3, 5, 1), mat="Brass")
            k.gear(8, 10, 2.4, M=m @ T(9, -7, 3), mat="Steel", spokes=3)
            spring(p, Vector(at) + out * 2, out * 24 + Vector((0, 0, -9)), 4.6, 6, 0.6, bow=(0, 0, -10))
        p.dent((30, 72, 112), 34, (-3, -12, -7))
        p.dent((-60, -30, 20), 30, (10, 5, 0))


# ---------------------------------------------------------------- What is behind the doors

@piece("Mayor_Works", "Brass", 760, 512)
def works(p):
    k, H = p.k, p.hurt
    fast = 1 if p.hi else 0
    for x in (-16,):                                         # two plates like those of a clock
        out = [(sx * 40 * (0.80 if abs(sz) > 0.9 else 1.0), sz * 41) for sx, sz in ((-1, -1), (1, -1), (1, -0.55), (0.93, 0), (1, 0.55), (1, 1), (-1, 1), (-1, 0.55), (-0.93, 0), (-1, -0.55))]
        k.plate(out, 2.0, c=0.6, M=T(x, 0, 0) @ RY(90) @ RZ(90), mat="Slate" if x < 0 else "Rust", sh=0.62 if x < 0 else 0.85)
    # The fire behind it all: seen through the wheels when the doors are open.
    k.plate([(-33, -36), (33, -36), (31, 0), (33, 36), (-33, 36), (-31, 0)], 1.6, c=0.4, M=T(-12.5, 0, 0) @ RY(90) @ RZ(90), mat="Amber", sh=0.80 if not H else 0.55)
    if p.hi:                                                   # with a grate before it
        for i in range(9):
            k.box((1.4, 1.6, 74), (-9.5, -32 + 8 * i, 0), c=0.3, mat="Slate", sh=0.5)
    for y in (-31, 31):
        for z in (-35, 35):
            k.tube(2.4, 34, M=T(-20, y, z) @ RY(90), seg=12, c=0.5, mat="Brass")
            k.bolt((15, y, z), (1, 0, 0), 2.2, "Steel", 12)
    # The train of wheels, each driving the next.
    train = [((-24, -20), 15.5, 22, 9.5, "Brass"), ((-9, 13), 21, 30, 12.5, "Steel"), ((23, 24), 13, 18, 9.5, "Brass"), ((26, -4), 14.5, 20, 13.5, "Brass"), ((-28, 12), 8, 12, 13.5, "Steel")]
    for (y, z), r, teeth, x, mat in train:
        turn = 7 if not H else 7 + r
        slip = (0, 0, 0) if not (H and mat == "Steel") else (3, 3, -4)
        k.gear(r, teeth, 2.6, M=T(x + slip[0], y + slip[1], z + slip[2]) @ RY(90 + (14 if H and mat == "Steel" else 0)) @ RZ(turn), mat=mat, spokes=5)
        k.tube(1.7, 16, M=T(x - 9, y, z) @ RY(90), seg=10, c=0.4, mat="Steel")
        k.ball(5.0, (x + 4.0, y, z), 12, 8, mat="Brass")
    # Barrel with the mainspring seen from the front.
    k.lathe([(18, -8), (19, -7), (19, 7), (17.4, 8.4), (16.6, 7), (16.6, -6), (0, -6)], 40, M=T(6, 12, -21) @ RY(90), mat="Brass")
    n = 150 if p.hi else 26
    k_turns = 5.0 if not H else 2.7
    pts = [T(6, 12, -21) @ RY(90) @ Vector((*polar(2.6 + 13.4 * (i / n) ** (1.0 if not H else 0.7), 360 * k_turns * i / n)[:2], 2.5 + (6 * (i / n) if H else 0))) for i in range(n + 1)]
    kc.Kit.sweep(p.k, pts, 1.0, section=[(-3.6, -0.32), (3.6, -0.32), (3.6, 0.32), (-3.6, 0.32)], up=(1, 0, 0), mat="Steel", ang=30, wear=0.3)
    # His voice: a paper roll with holes, running over two rollers.
    for y0, z in ((-37, -36.5),):
        k.tube(5.2, 30, M=T(12, -36, -30) @ RX(-90), seg=18, c=0.5, mat="Paper")
        k.tube(2.2, 36, M=T(12, -39, -30) @ RX(-90), seg=10, c=0.4, mat="Brass")
        k.tube(3.4, 30, M=T(14, -36, -10) @ RX(-90), seg=14, c=0.5, mat="Wood")
    def roll(u, v):
        t = v * (1.0 if not H else 1.25)
        return V3(17.5 + 1.2 * sin(v * 7) + 9 * np.clip(t - 0.62, 0, 1) ** 1.2 * 3, -35 + 27 * u, -27 + 24 * np.minimum(t, 0.62) / 0.62 * 0.9 - 40 * np.clip(t - 0.62, 0, 1) ** 1.5)
    holes = None
    if p.hi:
        def holes(u, v):
            a, b = (u * 9) % 1.0 - 0.5, (v * 22) % 1.0 - 0.5
            on = pn(V3(np.floor(u * 9), np.floor(v * 22), 0) * 3.17, 1.0, 5) > 0.08
            inside = (np.abs(u - 0.5) < 0.44) & (v > 0.04) & (v < 0.95)
            return np.where(on & inside, np.hypot(a, b * 1.1) - 0.27, 1.0)
    p.skin(roll, 100, 130, 0.35, "Paper", cut=holes, back=True, lo=(1, 5), wear=0.3)
    frame = [(sy * 38, sz * 40) for sy, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    for (y0, z0), (y1, z1) in zip(frame, frame[1:] + frame[:1]):
        k.box((3.0, max(6.5, abs(y1 - y0) + 6), max(6.5, abs(z1 - z0) + 6)), (7, (y0 + y1) / 2, (z0 + z1) / 2), c=0.9, mat="Brass")
    # The lamp that keeps him going, in a cage.
    k.lathe([(0, -9), (6.5, -8), (9.0, -2), (8.4, 5), (4.5, 9.5), (0, 10.5)], 24, M=T(21, 0, 14) @ SC(1.55), mat="Amber", sh=1.0 if not H else 0.75)
    for i in range(8):
        a = 45 * i
        k.sweep([T(21, 0, 14) @ SC(1.55) @ Vector(polar(r, a, z)) for r, z in ((4, -11), (9.5, -7), (11, 0), (9.6, 6), (4, 12.5))], 0.75, 8, mat="Brass")
    k.lathe([(5.5, 11), (5.8, 13.2), (3, 15), (0, 15.4)], 18, M=T(21, 0, 14) @ SC(1.55), mat="Brass")
    k.lathe([(0, -14), (5.4, -13.4), (6, -11), (4.6, -9.6), (0, -9.4)], 18, M=T(21, 0, 14) @ SC(1.55), mat="Brass")
    # Pipes of the little organ that does his cheering.
    for i in range(7):
        h = 15 + 2.6 * (3 - abs(i - 3))
        k.lathe([(1.0, 0), (1.9, 3), (1.9, h - 1), (2.2, h), (1.5, h), (1.5, h - 4), (0, h - 4)], 12, (10.5, -24 + 4.6 * i * 0.9 - 4, 24), mat="Steel" if i % 2 else "Brass")
    k.box((7, 34, 5), (10.5, -15.5, 23), c=1.0, mat="Wood")
    if H:
        spring(p, (18, 26, 26), (24, 10, 10), 4.6, 7, 0.55, (0, 0, -14))
        spring(p, (16, -16, -18), (20, -8, -12), 3.6, 6, 0.5, (0, 0, -8))
        k.gear(9, 12, 2.4, M=T(26, 20, -34) @ RY(40) @ RX(25), mat="Brass")


@piece("Mayor_Wheel", "Brass", 260, 256)
def wheel(p):
    """The balance wheel: turns about its own Z."""
    k, H = p.k, p.hurt
    r = 28.0
    k.lathe([(r - 4.2, -2), (r, -2), (r + 0.6, 0), (r, 2), (r - 4.2, 2), (r - 4.6, 0)], 72, closed=True, mat="Brass")
    k.lathe([(0, -4), (5.6, -4), (6.2, 0), (5.6, 4.4), (3, 6), (0, 6.4)], 24, mat="Brass")
    for i in range(5):
        if H and i == 3:
            k.sweep([polar(5, 72 * i, 0), polar(11, 72 * i, 1), polar(15, 72 * i + 14, 5)], [1.7, 1.4, 0.8], 10, mat="Brass")
            continue
        a = 72 * i
        m = RZ(a)
        k.sweep([m @ Vector(q) for q in ((4.5, 0, 0), (11, 3.6, 0), (18, 3.2, 0), (r - 2.5, 0, 0))], [1.9, 1.35, 1.2, 1.9], 10, mat="Brass", flat=0.7)
    for i in range(10):                                       # weights that trim it
        q = polar(r + 1.2, 36 * i + 18)
        k.lathe([(1.0, -1.5), (2.1, 0), (2.1, 3.0), (1.6, 4.0), (0, 4.2)], 12, M=aim(Vector(q), q), mat="Steel" if i % 2 else "Brass")
    if p.hi:
        n = 160
        kc.Kit.sweep(k, [Vector((*polar(6.4 + 11 * i / n, 360 * 4 * i / n)[:2], 3.2)) for i in range(n + 1)], 0.42, 6, mat="Steel")
    if H:
        p.dent((r, 0, 0), 22, (-5, 0, 6))


# ---------------------------------------------------------------- Doors: the two halves of his waistcoat

def door(p, side):
    """side +1: his left half (Blender's +Y), with the buttons. -1: the right half, with the watch pocket."""
    k, H = p.k, p.hurt
    hy = side * HINGE[1]
    O = np.array([HINGE[0], hy, HINGE[2]])
    y1 = side * (DOOR_Y - 0.8)
    y0 = side * (0.4 if side > 0 else -2.6)                    # the button half lies over the other one
    g = 2.6 if side < 0 else 4.0

    def fn(u, v):
        y = y0 + (y1 - y0) * u
        return breast(y, DOOR_LO + 1.5 + (DOOR_HI - DOOR_LO - 3) * v, g) - O
    F = fn if side > 0 else (lambda u, v: fn(1 - u, v))
    w, h = 47.0, DOOR_HI - DOOR_LO

    def lift(u, v, P):
        uu = u if side > 0 else 1 - u
        x, y = (uu - 0.5) * w, (v - 0.5) * h
        edge = np.minimum(np.minimum(uu, 1 - uu) * w, np.minimum(v, 1 - v) * h)
        up, across = (y + x * 0.35) / 12.0, (x - 2) / 12.0
        # Tulips in rows, like cloth that was printed; here it is pressed tin.
        cellx, celly = (across + 0.5 * (np.floor(up) % 2)) % 1.0 - 0.5, up % 1.0 - 0.5
        X, Y = cellx * 12, celly * 12
        cup = np.clip(1 - np.hypot(X / 3.0, (Y - 1.6) / 3.4), 0, 1) ** 0.5 * (1 - 0.6 * np.exp(-((np.abs(X) - 1.3) / 0.45) ** 2) * (Y > 1.5))
        stem = np.exp(-(X / 0.5) ** 2) * (Y < 0) * (Y > -5)
        leaf = np.exp(-(((np.abs(X) - 1.9 - 0.14 * (Y + 4) ** 2 * 0.6) / 0.6) ** 2)) * (Y < -0.6) * (Y > -5)
        out = 1.15 * np.maximum(cup, np.maximum(0.7 * stem, 0.6 * leaf)) * sm(5.0, 6.5, edge)
        out = out + 0.7 * np.exp(-((edge - 3.8) / 0.6) ** 2) - 1.5 * (1 - sm(0, 1.0, edge))
        if H:
            out = out - 4.5 * np.clip(pn(P, 15, side + 4), 0, 1) + 0.7 * pn(P, 5, 2)
        return out
    cut = None
    if H:
        def cut(u, v):
            uu = u if side > 0 else 1 - u
            n = pn(V3(uu * 5, v * 9, side), 1.0, 3) + 0.5 * pn(V3(uu * 5, v * 9, side), 0.35, 8)
            c = (0.35, 0.30) if side > 0 else (0.15, 0.93)
            return np.hypot((uu - c[0]) * w, (v - c[1]) * h) - (13 if side > 0 else 21) - 7 * n
    p.skin(F, 62, 118, 0.6, "Shell", lift=lift if p.hi else None, cut=cut, inner="Rust", lo=(4, 6), shade=lambda u, v, P: 0.96, wear=lambda u, v, P: -1.42 - 0.22 * pn(P, 9, 6), cover=lambda u, v, P: 0.1 + 0.3 * sm(0.1, 0.5, pn(P, 22, 3)))
    if p.hi:                                                   # brass binding round the edge
        t = np.linspace(0.0, 1.0, 40)
        for a, b in ((t, 0 * t), (t, 0 * t + 1), (0 * t, t), (0 * t + 1, t)):
            q = F(a, b)
            if H:
                ok = cut(a, b) > 0
                if ok.sum() < 4:
                    continue
                q = q[ok]
            strip(p, q, 2.4, 1.5, "Brass", up=(0, 0, 1) if a is t else (0, 1, 0))
    for hz in (-28, 0, 28):                                    # hinge leaves; the middle of the pin is the pivot
        q = breast(side * (DOOR_Y - 7), HINGE[2] + hz, g + 1.4) - O
        k.box((1.6, 12, 7), tuple(q), c=0.5, mat="Steel", M=None)
        for dy in (-3, 2.5):
            r = breast(side * (DOOR_Y - 7 + dy), HINGE[2] + hz, g + 2.4) - O
            k.bolt(tuple(r), (1, 0.25 * side, 0), 1.2, "Brass")
    if side > 0:                                               # six buttons: little tram bells
        for i in range(6):
            if H and i in (2, 4):
                continue
            q = Vector(breast(4.0, DOOR_LO + 8 + 15.6 * i, g + 1.0) - O)
            m = aim(Vector((1, 0.04, 0.05)), q)
            k.lathe([(4.7, 0), (4.7, 0.8), (4.0, 2.4), (2.4, 3.6), (1.0, 4.0), (1.0, 5.0), (0, 5.2)], 24, M=m, mat="Brass")
    else:                                                      # a pocket with a watch on a chain
        a = Vector(breast(-24.0, 46.0, g + 1.6) - O)
        m = aim(Vector((1, -0.42, 0.1)), a)
        k.lathe([(9.5, -1.2), (10.4, 0), (10.2, 2.0), (8.6, 3.0), (8.2, 2.2), (0, 2.2)], 36, M=m, mat="Brass")
        k.lathe([(8.2, 2.3), (7.2, 2.35), (5, 2.4), (2.5, 2.45), (0, 2.5)], 30, M=m, mat="Shell", wear=0.8)
        k.ticks(6.6, 12, (1.4, 0.5, 0.4), 2.6, M=m, long_every=3, mat="Slate", sh=0.3)
        k.box((5.4, 0.7, 0.4), (2.4, 0, 3.0), c=0, M=m @ RZ(118), mat="Slate", sh=0.3)
        k.box((3.8, 0.9, 0.4), (1.6, 0, 3.0), c=0, M=m @ RZ(32), mat="Slate", sh=0.3)
        end = Vector(breast(-6.0, 62.0, g + 2.0) - O)
        lowp = Vector(breast(-15.0, 47.0, g + 4.0) - O)
        if not H:
            k.chain([a + Vector((2, 3, 9)), lowp, end], 1.5, "Brass")
        else:
            k.chain([a + Vector((2, 3, 9)), a + Vector((5, 6, -8)), a + Vector((4, 6, -26))], 1.5, "Brass")
    if H:
        p.dent((4, -side * 26, -16), 26, (-9, 0, 0))


@piece("Mayor_DoorL", "Shell", 340, 512)
def door_l(p):
    door(p, 1)


@piece("Mayor_DoorR", "Shell", 340, 512)
def door_r(p):
    door(p, -1)


# ---------------------------------------------------------------- Chain of office

def chain_line(th):
    """Where the chain lies, seen from the Chain joint (z 132 over the hips)."""
    z = 146 - 47 * (0.5 + 0.5 * cos(th)) ** 3.2
    z = np.where(np.abs(np.abs(th) - pi / 2) < 9, z, z)
    lay = 6.4 + 3.0 * np.exp(-((np.abs(th) - 0.75) / 0.35) ** 2)
    q = coat(th, z, lay)
    q[..., 2] -= 132
    return q


@piece("Mayor_Chain", "Brass", 800, 512)
def chain(p):
    k, H = p.k, p.hurt
    dense = np.linspace(-pi, pi, 721)
    P = chain_line(dense)
    run = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))])
    count = 26
    at = np.interp((np.arange(count) + 0.5) / count * run[-1], run, dense)
    for i, th in enumerate(at):
        q = Vector(chain_line(np.array(th)))
        e = 0.01
        along = (Vector(chain_line(np.array(th + e))) - Vector(chain_line(np.array(th - e)))).normalized()
        c = Vector((3, 0, -20))
        out = (q - c)
        out = (out - along * out.dot(along)).normalized()
        if q.z > 6:
            out = (out + Vector((0, 0, 0.9))).normalized()
            out = (out - along * out.dot(along)).normalized()
        m = Matrix.Translation(q) @ Matrix((along, out.cross(along), out)).transposed().to_4x4()
        front = abs(th) < 0.16
        if front:
            continue
        if i % 2 == 0:                                         # a bell: a low dome with a button
            if H and i in (6, 18):
                continue
            tilt = m @ (RX(0) if not H else RX(20 * math.sin(i * 5.1)))
            r = 8.6
            k.lathe([(r * 0.62, -0.6), (r * 0.98, -0.5), (r, 0.6), (r * 0.94, 2.4), (r * 0.70, 4.8), (r * 0.34, 6.2), (r * 0.24, 6.4), (r * 0.24, 7.4), (0, 8.0)], 30, M=tilt, mat="Brass")
            if p.hi:
                k.torus(r * 0.80, 0.42, seg=26, sides=6, M=tilt @ T(0, 0, 3.7), mat="Brass")
                k.lathe([(r * 1.16, -1.4), (r * 1.16, -0.6), (r * 0.7, -0.6)], 26, M=tilt, mat="Steel")
        else:                                                  # a plate with the town's wheel
            m2 = m if not (H and i in (7, 17)) else m @ RX(38) @ T(0, 0, 2)
            k.plate([(6.2, 0), (4.6, 3.3), (0, 4.8), (-4.6, 3.3), (-6.2, 0), (-4.6, -3.3), (0, -4.8), (4.6, -3.3)], 1.5, c=0.45, M=m2, mat="Steel")
            if p.hi:
                k.gear(3.6, 10, 1.0, M=m2 @ T(0, 0, 1.1), mat="Brass", spokes=4)
        for s in (-1, 1):                                      # rings between
            if H and i in (5, 6, 7, 17, 18, 19) and s > 0:
                continue
            if p.hi:
                k.torus(2.3, 0.62, seg=12, sides=6, M=m @ T(s * 8.0, 0, -0.2) @ RX(90 if i % 2 else 35), mat="Brass")
    # Under the bells a ribbon that carries them.
    for a, b in ((-pi, -0.12), (0.12, pi)):
        th = np.linspace(a, b, 60 if p.hi else 18)
        q = chain_line(th)
        up = tuple(np.cross(q[len(q) // 2] - q[len(q) // 2 - 1], (0, 0, 1)))
        c = np.array([3.0, 0, -30])
        inward = (q - c)
        inward /= np.linalg.norm(inward, axis=1, keepdims=True)
        q = q - inward * 2.2
        G = np.stack([q + np.array([0, 0, 1.0]) * 4.6 * (1 - np.abs(inward[:, 2:3])) + np.stack([inward[:, 0], inward[:, 1], 0 * inward[:, 0]], -1) * -4.6 * np.clip(inward[:, 2:3], 0, 1),
                      q - np.array([0, 0, 1.0]) * 4.6 * (1 - np.abs(inward[:, 2:3])) + np.stack([inward[:, 0], inward[:, 1], 0 * inward[:, 0]], -1) * 4.6 * np.clip(inward[:, 2:3], 0, 1)], 1)[:, ::-1]
        p.skin(sampled(G), 110, 8, 0.9, "Cloth", rim=0.35, wide=1.2, lo=(16, 1), wear=0.8)
    # The clasp in front that holds the great bell: the pivot of HangBell.
    m = T(77, 0, -31) @ RY(78)
    k.lathe([(9.8, -1.5), (10.6, 0), (9.6, 1.8), (7.4, 2.2), (6.6, 1.2), (0, 1.0)], 40, M=m, mat="Brass")
    k.lathe([(6.2, 1.2), (5.2, 3.0), (2.6, 4.2), (0, 4.6)], 24, M=m, mat="Amber", sh=0.9)
    for i in range(12):
        k.ball(1.7, tuple(m @ Vector(polar(8.6, 30 * i, 2.2))), 8, 6, mat="Steel")
    k.torus(3.0, 0.9, seg=16, sides=8, M=T(79, 0, -40) @ RX(90), mat="Brass")


@piece("Mayor_ChainBell", "Brass", 260, 256)
def chain_bell(p):
    k, H = p.k, p.hurt
    if p.hi or True:
        k.torus(3.2, 0.95, seg=16, sides=8, M=T(0, 0, -2.6) @ RZ(90) @ RX(90), mat="Brass")
    prof = [(0, -5.2), (4.2, -5.6), (7.0, -7.4), (9.2, -11), (10.2, -17), (11.4, -23), (14.0, -28.5), (17.2, -32), (17.8, -33.4), (16.8, -34.4), (14.6, -33.2), (11.0, -28), (8.8, -20), (6.0, -11), (0, -9)]
    k.lathe(prof, 56, mat="Brass", lobe=(lambda a, t: 1 + 0.006 * math.cos(a * 24) * (0.2 < t < 0.55)) if p.hi else None)
    if p.hi:
        for z, r, t in ((-12.5, 9.7, 0.45), (-14.2, 10.0, 0.3), (-24.5, 12.1, 0.5), (-26.2, 12.9, 0.35)):
            k.torus(r, t, (0, 0, z), 40, 6, mat="Brass")
        for i in range(8):                                     # tulips round the waist
            q = polar(10.9, 45 * i, -19)
            m = T(*q) @ RZ(45 * i) @ RY(82)
            k.sweep([m @ Vector(v) for v in ((3.6, 0, 0), (0.5, 0, 0.35), (-1.6, 0, 0.2))], [0.35, 0.4, 0.3], 6, mat="Steel")
            k.ball((3.4, 2.8, 1.3), M=m @ T(-2.6, 0, 0.1), seg=10, rows=6, mat="Steel")
    k.sweep([(0, 0, -9), (0.6, 0, -26)], 0.9, 8, mat="Steel")
    k.ball(6.2, (1.0, 0, -31.5), 16, 10, mat="Steel")
    if H:
        p.dent((14, 6, -28), 13, (-6, -2, 2))
        k.sweep([(9.6, 7.5, -14), (11.0, 7.3, -20), (12.2, 9, -25), (14.2, 9.2, -31)], [0.3, 0.6, 0.7, 0.9], 6, mat="Slate", sh=0.15)


# ---------------------------------------------------------------- Coat tails

@piece("Mayor_Tail", "Steel", 330, 512)
def tail(p):
    """Drawn for his right side: Blender's -Y. Hangs from the pivot, curved outwards and back."""
    H = p.hurt
    lens = [(4, -30, 21, 21), (-24, -58, 20.5, 18), (-52, -92, 17.5, 7)]
    for i, (z0, z1, w0, w1) in enumerate(lens):
        def fn(u, v, z0=z0, z1=z1, w0=w0, w1=w1, i=i):       # v from the bottom up
            t = np.clip(1 - v, 0, 1)
            z = z0 + (z1 - z0) * t
            w = w0 + (w1 - w0) * t ** (1.0 if i < 2 else 1.7)
            y = (u - 0.5) * 2 * w
            tip = -7 * (np.abs(u - 0.5) * 2) ** 2 * t * (1 if i == 2 else 0.35)
            z = z - tip * (1 if i == 2 else -0.6)
            s = np.maximum(-z, 0) / 92
            x = -6 - 17 * s ** 1.3 + 0.0115 * y * y - (2 - i) * 1.4 - 2.6 * t
            return V3(x, -(y * 1.0) - 3 * s, z)
        torn = H and i > 0
        cut = None
        if torn:
            def cut(u, v, i=i):
                n = pn(V3(u * 4, v * 4, i), 0.9, i + 2) + 0.4 * pn(V3(u * 4, v * 4, i), 0.3, 6)
                return v - (0.18 + 0.16 * i) - 0.42 * n * (1 if i == 2 else 0.7) - 0.25 * np.exp(-((u - 0.3) / 0.13) ** 2)
        h = z0 - z1

        def lift(u, v, P, w0=w0, h=h, i=i):
            x, y = (u - 0.5) * 2 * w0, (v - 0.5) * h
            edge = np.minimum(np.minimum(u, 1 - u) * 2 * w0, np.minimum(v, 1 - v) * h)
            out = -1.5 * (1 - sm(0, 1.0, edge)) + 0.5 * np.exp(-((edge - 1.6) / 0.6) ** 2) + 0.7 * np.exp(-((edge - 4.0) / 0.6) ** 2)
            out = out + (rosette(x, y, 7.5, 8, 1.0) if i < 2 else rosette(x, y - 4, 5.5, 6, 0.9)) + 0.25 * pn(P, 11, i)
            return out - (4 * np.clip(pn(P, 13, i + 3), 0, 1) if H else 0)
        p.skin(fn, 46, 40, 0.7, "Steel", lift=lift if p.hi else None, cut=cut, inner="Cloth", lo=(3, 3), wear=1.2, cover=lambda u, v, P: 0.12 + 0.35 * sm(0.1, 0.5, pn(P, 20, 5)))
        p.edge_rivets(fn, 6.5, 2.3, 1.0, "Brass", "u0 u1", skip=(lambda a, b, c=cut: c(a, b) < 0.08) if torn else None)
        if p.hi and not torn:
            u = np.linspace(0, 1, 40)
            strip(p, fn(u, 0 * u), 2.0, 1.6, "Brass", up=(0, 0, 1))
    k = p.k
    k.lathe([(6.6, -1), (6.8, 1), (5.2, 3), (2.4, 4.2), (0, 4.4)], 26, M=T(-11, 0, 0) @ RY(-90), mat="Brass")
    k.box((3, 34, 6), (-6, 0, 3), c=1.0, mat="Brass")


# ---------------------------------------------------------------- Head

@piece("Mayor_Head", "Shell", 900, 512)
def head(p):
    k, H = p.k, p.hurt
    size = np.array([29.0, 31.0, 32.0])
    c = np.array([1.0, 0.0, 25.0])
    steel, shell, dark = p.slot("Steel"), p.slot("Shell"), p.slot("Slate")

    def face(D):
        x, y, z = D[..., 0], D[..., 1], D[..., 2]
        r = 1.0 / (np.abs(x) ** 2.5 + np.abs(y) ** 2.5 + np.abs(z) ** 2.5) ** (1 / 2.5)
        Q = D * r[..., None] * size
        X, Y, Z = Q[..., 0], Q[..., 1], Q[..., 2]
        front = sm(2, 14, X)
        d = 0 * X
        for s in (-1, 1):
            d = d - 5.0 * np.exp(-(((Y - s * 12) / 7.5) ** 2 + ((Z - 6.5) / 6.5) ** 2) ** 1.5) * front       # sockets
            d = d + 4.2 * np.exp(-(((Y - s * 16) / 8.5) ** 2 + ((Z + 7) / 7.5) ** 2)) * front               # round cheeks
            d = d + 1.0 * np.exp(-((np.hypot((Y - s * 16), (Z + 7)) - 6.8) / 0.7) ** 2) * front            # with a pressed ring
        d = d + 2.6 * np.exp(-((Z - 15) / 3.2) ** 2) * front * (np.abs(Y) < 26)
        d = d - 9.0 * np.exp(-(((Y) / 14) ** 4 + ((Z + 21) / 7) ** 4)) * front                               # the mouth, behind the jaw
        mouth = np.exp(-(((Y) / 14) ** 4 + ((Z + 21) / 7) ** 4)) * front > 0.45
        seam = np.abs(X - 1.0)
        d = d - 0.9 * np.exp(-(seam / 0.8) ** 2)
        d = d + 0.35 * pn(Q, 9, 4)
        if H:
            d = d - 5.5 * np.clip(pn(Q, 13, 8) + 0.1, 0, 1) * (X < 22)
        h = r * np.linalg.norm(D * size, axis=-1) / 1.0
        return dict(h=np.linalg.norm(Q, axis=-1) + d, mat=np.where(mouth, dark, np.where(X > 1.0, shell, steel)), part=np.where(X > 1.0, 0.35, 0.7), shade=np.where(mouth, 0.15, 0.95),
                    cover=0.06 + 0.3 * sm(0.15, 0.5, pn(Q, 14, 2)) * (X < 4), wear=np.where(X > 1.0, -1.58 - 0.12 * pn(Q, 6, 3), 1.2))
    # A ball whose points are spread evenly over the box shape.
    seg, rows = (150, 92) if p.hi else (18, 10)
    p.globe(face, seg, rows, tuple(c))
    # Band over the seam, with ears that are wound up.
    if p.hi:
        a = np.linspace(-0.62 * pi, 0.62 * pi, 60)
        rr = (np.abs(sin(a)) ** 2.5 + np.abs(cos(a)) ** 2.5) ** (-1 / 2.5)
        strip(p, V3(2.0, (size[1] + 1.2) * rr * sin(a), c[2] + (size[2] + 1.2) * rr * cos(a)), 3.4, 1.4, "Brass", up=(1, 0, 0))
    for s in (-1, 1):
        m = T(0, s * 31.5, 26) @ RX(-90 * s)
        k.lathe([(9.5, -2), (10, 1.5), (8.2, 3.4), (4.0, 3.0), (3.4, 5.6), (0, 6.2)], 32, M=m, mat="Brass")
        k.gear(7.4, 12, 1.6, M=m @ T(0, 0, 4.4), mat="Steel", spokes=0)
    # Nose.
    k.sweep([(27, 0, 37), (31, 0, 31), (35, 0, 26), (36.5, 0, 23)], [2.6, 3.6, 5.0, 5.4], 14, mat="Shell", sh=0.98, wear=0.6)
    k.ball((11, 12.6, 11), (36.5, 0, 23), 22, 14, mat="Shell", wear=0.35)
    for s in (-1, 1):
        k.ball((6.5, 6.5, 6.0), (33.5, s * 5.6, 21.8), 14, 10, mat="Shell")
    # Eyes: an old lamp behind a lid on his right, a monocle with a wide lens on his left.
    for s in (-1, 1):
        at = Vector((27.0, s * 12, 32))
        m = aim(Vector((1, 0.16 * s, 0.26)), at)
        k.lathe([(8.2, -2), (8.6, 0.6), (7.2, 1.8), (6.0, 0.6), (6.0, -2)], 28, M=m, mat="Slate", sh=0.35)
        if s < 0:
            k.ball((10.5, 10.5, 9), M=m, seg=20, rows=12, mat="Amber", sh=lambda q: 1.0)
            k.ball((4.4, 4.4, 3.4), M=m @ T(0, 0, 3.6), seg=12, rows=8, mat="Slate", sh=0.1)
            p.skin(lambda u, v: V3(6.4 * sin(v * 1.35) * cos(pi * (1 - u)) * 1.0, 6.4 * cos(v * 1.35) * 0 + 6.4 * cos(pi * (1 - u)) * 0, 0 * u), 2, 2, 0.1, "Steel") if False else None
            lid = lambda u, v: V3(6.3 * cos(v * 1.25) * 0 + 6.2 * sin(pi * u) * cos(v * 1.2) + 0.2, 6.2 * -cos(pi * u), 6.2 * sin(pi * u) * sin(v * 1.2) + 0.2)
            G = lambda u, v: (np.array(RZ(180).to_3x3()) @ lid(u, v)[..., None])[..., 0]
            p.skin(G, 26, 14, 0.7, "Steel", rim=0.4, wide=1.0, M=m, lo=(5, 2))
        elif not H:
            k.lathe([(9.8, 1.0), (10.8, 2.4), (10.4, 4.4), (8.8, 4.8), (8.2, 3.2), (8.6, 1.4)], 40, closed=True, M=m, mat="Brass")
            k.lathe([(8.6, 2.4), (7.4, 4.0), (4.6, 5.4), (0, 6.0)], 30, M=m, mat="Amber", sh=lambda q: 1.0)
            k.ball((4.0, 4.0, 1.4), M=m @ T(0, 0, 5.7), seg=14, rows=8, mat="Slate", sh=0.12)
            k.chain([m @ Vector((-2, 10, 3)), Vector((22, 32, 18)), Vector((12, 36, 6)), Vector((2, 33, 14))], 1.15, "Brass")
        else:                                                  # the lens is gone; a spark in an empty ring
            k.lathe([(9.8, 1.0), (10.8, 2.4), (10.4, 4.4), (8.8, 4.8), (8.2, 3.2), (8.6, 1.4)], 40, closed=True, M=m @ RX(9), mat="Brass")
            k.ball(3.4, M=m @ T(0, 0, -0.5), seg=12, rows=8, mat="Amber", sh=0.9)
            for i in range(3):
                k.plate([(0, 0), (4.6, -1.2), (6.8, 1.6)], 0.5, M=m @ RZ(40 + 125 * i) @ T(2.2, 0, 3.4), mat="Glass", sh=0.8)
            spring(p, m @ Vector((0, -3, 0)), m.to_3x3() @ Vector((3, -4, 14)), 2.4, 6, 0.4, (0, 0, -8))
        # Eyebrows of folded tin.
        rise = 4.5 if s > 0 else 0.5
        for j in range(3 if p.hi else 1):
            q = [(31.5 - j * 0.6, s * 3.5, 40.0 + j * 1.7), (33.0 - j * 0.6, s * 11, 42.5 + rise + j * 2.0), (28.5 - j, s * 21, 41.5 + rise * 0.8 + j * 1.4), (22 - j, s * 27, 36.5 + rise * 0.6 + j * 0.6)]
            k.tongue([Vector(v) for v in q], (1.4, 2.5, 2.1, 0.5), 0.8, "Steel", up=(0, 0, 1), sh=0.62)
    # The moustache: bundles of brass wire, waxed into scrolls.
    wires = 7 if p.hi else 1
    for s in (-1, 1):
        for j in range(wires):
            a = TAU * j / 7
            o = Vector((1.5 * math.cos(a), 0, 1.9 * math.sin(a))) if p.hi and j < 6 else Vector((0, 0, 0))
            path = []
            n = 46 if p.hi else 12
            for i in range(n + 1):
                t = i / n
                if t < 0.6:
                    f = t / 0.6
                    b = Vector((36 - 13 * f ** 1.6, 1.5 + 38 * f, 15.5 - 6.5 * math.sin(f * 2.3) + 8.0 * f ** 3))
                else:
                    f = (t - 0.6) / 0.4
                    turn = -1.0 + f * TAU * (1.15 if not (H and s > 0) else 0.35)
                    r = 9.0 * (1 - f) ** 0.8 + 1.4
                    b = Vector((23 - 1.5 * f, 39.5 + 1.0 + r * math.cos(turn) - 9.0 * 0.54 + 4 * f, 17.6 + 8.0 + r * math.sin(turn) + (f * -10 if H and s > 0 else 0)))
                thick = math.sin(min(1.0, t * 5 + 0.25) * pi / 2) * (1 - 0.62 * t)
                tw = 0.9 * t * 5
                oo = Vector((o.x * math.cos(tw) - o.z * math.sin(tw), 0, o.x * math.sin(tw) + o.z * math.cos(tw)))
                b = b + oo * thick * 1.5
                path.append(Vector((b.x, s * b.y, b.z)))
            kc.Kit.sweep(k, path, (lambda t: (1.75 if p.hi else 4.6) * (1 - 0.62 * t) * math.sin(min(1, 0.35 + t * 4) * pi / 2)), 9 if p.hi else 6, mat="Brass", wear=0.4)
        k.ball(4.2, (22.5, s * 40.0, 25.0), 12, 8, mat="Brass")
    k.torus(3.4, 1.4, seg=18, sides=8, M=T(35.5, 0, 14.5) @ RX(90), mat="Steel")
    # Whiskers in front of the ears: springs, wound tight.
    for s in (-1, 1):
        for i in range(3):
            spring(p, (15 - 5.5 * i, s * (30.5 + 0.4 * i), 20), (1.5, s * 2.0, -15 - 2 * i), 2.5, 7, 0.55)
    # Teeth of the works behind the jaw.
    for i in range(7):
        k.box((3, 3.0, 5.5), (27.0 - 0.10 * (i - 3) ** 2, (i - 3) * 3.5, 8.5), c=0.6, mat="Bone" if not (H and i in (2, 5)) else "Slate")
    if H:
        k.sweep([(25, -14, 44), (30, -17, 36), (30.5, -13, 30), (31, -20, 22), (28, -21, 15)], [0.4, 0.8, 0.6, 0.9, 0.3], 6, mat="Slate", sh=0.12)


@piece("Mayor_Jaw", "Shell", 230, 256)
def jaw(p):
    """Pivot between the ears, 12 above the neck joint."""
    k, H = p.k, p.hurt

    def fn(u, v):                                              # u from ear to ear, v from the lip down and under the chin
        th = (u - 0.5) * 2 * 1.62
        low = np.exp(-(th / 0.9) ** 2)
        z = 1.5 - 5 * np.abs(np.sin(th)) ** 3 * 0 - v * (9 + 9 * low) + 2.5 * (1 - low)
        push = 1 + 0.03 * sin(v * pi) + 0.05 * low * np.sin(v * pi * 0.8)
        under = sm(0.72, 1.0, v)
        rx, ry = 31.5 * push * (1 - 0.30 * under), 32.8 * (1 - 0.22 * under)
        rr = (np.abs(cos(th)) ** 2.5 + np.abs(sin(th)) ** 2.5) ** (-1 / 2.5)
        return V3(-3 + rx * rr * cos(th), ry * rr * sin(th), z)
    G = lambda u, v: fn(u, 1 - v)
    p.skin(G, 92, 34, 1.6, "Shell", rim=0.6, wide=1.8, lo=(10, 3), inner="Slate", wear=-1.58, lift=lambda u, v, P: 1.6 * np.exp(-(((u - 0.5) / 0.05) ** 2 + ((v - 0.45) / 0.25) ** 2)) + 0.3 * pn(P, 7, 2)
           - (4 * np.clip(pn(P, 11, 5), 0, 1) if H else 0))
    for i in range(7):
        if H and i in (1, 4):
            continue
        k.box((3, 3.0, 5.0), (25.5 - 0.10 * (i - 3) ** 2, (i - 3) * 3.5, 1.5), c=0.6, mat="Bone")
    # Beard: a small bell with a tuft of wire.
    k.lathe([(0, 0), (2.6, -0.4), (3.6, -3), (4.3, -7), (6.2, -10), (6.0, -11), (4.4, -10.4), (0, -5)], 24, (29.5, 0, -14.5), mat="Brass")
    k.ball(3.0, (29.5, 0, -25.5), 10, 8, mat="Steel")
    for s in (-1, 1):
        k.lathe([(5.6, -1.2), (5.8, 1), (3.0, 2.6), (0, 2.8)], 22, M=T(0, s * 33.0, 0) @ RX(-90 * s), mat="Brass")


# ---------------------------------------------------------------- The hat: a clock tower

def octagon(th):
    """Radius factor of a softened octagon whose flat sides look to 0, 45, 90 ..."""
    a = (th + pi / 8) % (pi / 4) - pi / 8
    return np.minimum(1.0 / cos(a), 1.055)


@piece("Mayor_Hat", "Slate", 1000, 1024)
def hat(p):
    k, H = p.k, p.hurt
    ax, by = 41.0, 53.0

    def brim(u, v):                                            # u round, v from the crown outwards
        th = TAU * u
        rx, ry = mix(30, ax, v), mix(31, by, v)
        y = ry * sin(th)
        curl = 11.0 * np.clip((np.abs(y) - 31) / 22, 0, 1) ** 1.7 - 2.4 * np.abs(cos(th)) ** 3 * v
        return V3(rx * cos(th), y, 1.0 + curl)
    p.skin(brim, 150, 26, 2.4, "Slate", rim=1.0, wide=2.6, wrap=True, lo=(20, 1), wear=1.4, shade=0.95,
           lift=lambda u, v, P: 0.3 * pn(P, 8, 2) - (3.5 * np.clip(pn(P, 16, 6), 0, 1) if H else 0),
           cut=(lambda u, v: 1.05 - v - 0.55 * np.exp(-((u - 0.86) / 0.035) ** 2) - 0.10 * pn(V3(u * 40, v, 0), 1.0, 3)) if H else None)
    if p.hi:
        th = np.linspace(0, 1, 120)
        e = brim(th, np.ones(120))
        if H:
            e = e[(th < 0.79) | (th > 0.93)]
            e = np.concatenate([e[(np.arange(len(e)) >= int(0.79 * 120))], e[:int(0.79 * 120)]])
        strip(p, e, 1.8, 2.8, "Brass")
    # Crown: eight walls that lean outwards.
    wall = lambda z: 29.5 + 6.5 * (z / 74) ** 1.3

    def crown(u, v):
        th, z = TAU * u, 2 + 72 * v
        return V3(wall(z) * octagon(th) * cos(th), wall(z) * octagon(th) * sin(th), z)

    def stones(u, v, P):
        th = TAU * u
        n = np.floor((th + pi / 8) / (pi / 4))
        a = (th + pi / 8) % (pi / 4) - pi / 8
        side = np.tan(a) * wall(P[..., 2])                     # cm from the middle of the wall
        z = P[..., 2]
        out = 0 * z
        corner = np.abs(side) - 0.80 * wall(z) * math.tan(pi / 8)
        row = np.floor(z / 7.0)
        long = np.where(row % 2 == 0, 0.0, 2.2)
        q = corner + long
        out = out + 1.1 * sm(-0.4, 0.4, q) * (1 - 0.9 * np.exp(-(((z / 7.0) % 1.0) / 0.07) ** 2) - 0.9 * np.exp(-((1 - (z / 7.0) % 1.0) / 0.07) ** 2))
        out = out + 0.22 * pn(P, 5, 3) + 0.25 * pn(P, 14, 5)
        dial = np.hypot(side, z - 47)
        main = n % 2 == 0
        out = np.where(main, out - 1.6 * sm(13.6, 12.8, dial), out)
        win = np.maximum(np.abs(side) - 5.2, np.where(z > 50, np.hypot(side, z - 50) - 5.2, np.abs(z - 40) - 15))
        win = np.where(z > 50, np.hypot(side, z - 50) - 5.2, np.maximum(np.abs(side) - 5.2, 25 - z))
        out = np.where(~main, out - 2.6 * sm(0.4, -0.6, win) + 0.9 * np.exp(-((win - 1.2) / 0.8) ** 2), out)
        return out
    p.skin(crown, 224, 84, 1.2, "Slate", lift=stones if p.hi else None, wrap=True, back=False, lo=(8, 2), wear=1.25, shade=0.96,
           cover=lambda u, v, P: 0.10 + 0.5 * sm(0.0, 0.5, pn(P, 17, 3)) * sm(0.8, 0.1, v))
    # Four dials with light behind them.
    for q in range(4):
        m = RZ(90 * q) @ T(wall(47) - 0.2, 0, 47) @ RY(90 + 6.5)
        dead = H and q in (1,)
        k.lathe([(10.8, 0.0), (12.6, 0.2), (13.6, 1.4), (13.2, 2.8), (11.8, 3.0), (10.8, 1.8)], 48, closed=True, M=m, mat="Brass")
        k.lathe([(11.0, 0.6), (0, 0.9)], 40, M=m, mat="Amber" if not dead else "Shell", sh=0.62 if not dead else 0.35)
        k.ticks(9.2, 12, (1.7, 0.75, 0.6), 1.0, M=m, long_every=3, mat="Slate", sh=0.15)
        if p.hi:
            k.torus(6.6, 0.28, seg=30, sides=5, M=m @ T(0, 0, 1.0), mat="Slate", sh=0.2)
        for turn, long, wide in ((-62, 8.6, 0.8), (143, 5.8, 1.1)):
            k.plate([(-1.8, -wide * 0.6), (long * 0.72, -wide * 0.55), (long * 0.80, -wide * 1.5), (long, 0), (long * 0.80, wide * 1.5), (long * 0.72, wide * 0.55), (-1.8, wide * 0.6)], 0.5, (0, 0, 1.6),
                    M=m @ RZ(turn + 40 * q), mat="Slate", sh=0.12)
        k.lathe([(1.5, 1.0), (1.4, 2.3), (0, 2.7)], 12, M=m, mat="Brass")
        # Window between the dials, with louvres and a lamp behind.
        m = RZ(90 * q + 45) @ T(wall(40) - 4.8, 0, 0) @ RY(6.5)
        k.box((0.8, 10, 30), (-2.0, 0, 39), c=0, mat="Amber", sh=0.55 if not (H and q == 2) else 0.15)if False else k.box((0.8, 10, 30), (-2.6, 0, 40), c=0, M=m, mat="Amber", sh=0.5 if not (H and q == 2) else 0.12)
        for i in range(8 if p.hi else 4):
            z = 27 + (3.7 if p.hi else 7) * i
            k.box((3.2, 10.4, 0.8), M=m @ T(-0.8, 0, z) @ RY(38), c=0.2, mat="Brass")
        if p.hi:
            k.box((2.6, 13.6, 1.8), (0.4, 0, 23.2), c=0.5, M=m, mat="Slate")
    # Hat band with a buckle and a tin tulip stuck into it.
    band = lambda u, v: V3((wall(8) * octagon(TAU * u) + 1.6) * cos(TAU * u), (wall(8) * octagon(TAU * u) + 1.6) * sin(TAU * u), 4.5 + 11 * v)
    p.skin(band, 150, 12, 1.0, "Cloth", rim=0.4, wrap=True, back=False, lo=(8, 1), shade=1.0, lift=lambda u, v, P: 0.35 * sin(v * 40) + 0.3 * pn(P, 6, 4))
    for z in (4.6, 15.6):
        th = np.linspace(0, TAU, 97)
        r = (wall(8) * octagon(th) + 2.0)
        if p.hi:
            strip(p, V3(r * cos(th), r * sin(th), z), 1.3, 1.1, "Brass")
    if not H:
        m = RZ(-52) @ T(34, 0, 9) @ RY(8)
        k.sweep([m @ Vector(q) for q in ((1, 0, -3), (2.0, 0, 8), (5, -1, 20), (4.2, -2, 31))], [0.8, 0.8, 0.7, 0.6], 8, mat="Kelp")
        k.tongue([m @ Vector(q) for q in ((1.5, 0, 4), (6, 5, 12), (9, 9, 21))], (0.6, 2.6, 0.2), 0.25, "Kelp", up=(0, 0, 1))
        for i in range(6):
            b = m @ T(4.2, -2, 31) @ RZ(60 * i) @ RY(8)
            k.tongue([b @ Vector(q) for q in ((0.6, 0, -1), (4.4, 0, 3), (4.6, 0, 8), (2.6 + (i % 2), 0, 13))], (0.8, 3.0, 2.8, 0.3), 0.24, "Shell", up=(0, 1, 0))
    # Cornice: the flare of a top hat, on little brackets.
    k.lathe([(35.5, 70), (38, 71), (39, 73.5), (42.5, 75.5), (43.4, 77.4), (43.0, 79.6), (40, 80), (34, 80), (33, 76)], 8 if not p.hi else 72, closed=True, mat="Brass", spin=22.5 if not p.hi else 0,
            lobe=(lambda a, t: float(octagon(np.array(a)))) if p.hi else None)
    if p.hi:
        for i in range(32):
            a = 360 / 32 * i + 5.6
            r = float(37.2 * octagon(np.array(math.radians(a))))
            k.box((5.0, 2.2, 5.4), M=RZ(a) @ T(r, 0, 70.5) @ RY(20), c=0.6, mat="Slate", taper=(1.4, 1))
    # Floor of the loft under the lid, with the seat of the spring.
    k.lathe([(35, 74), (35, 75.5), (0, 75.5)], 24, mat="Wood", sh=0.6)
    k.lathe([(31.5, 75.4), (31, 76.4), (0, 76.6)], 40, mat="Amber", sh=0.72 if not H else 0.4)      # light comes up through a pane; on it stands his carillon
    k.torus(32, 1.3, (0, 0, 76.4), 44, 8, mat="Brass")
    for i in range(8):
        if H and i in (2, 5):
            continue
        m = T(*polar(23, 45 * i + 10, 76.4))
        b = 0.78 + 0.05 * i
        k.lathe([(0, 9.6 * b), (1.6 * b, 9.4 * b), (3.0 * b, 7.6 * b), (3.7 * b, 3.4 * b), (5.2 * b, 1.0 * b), (4.8 * b, 0.8 * b), (0, 3 * b)], 24, M=m @ T(0, 0, 2.4), mat="Brass")
        k.sweep([polar(14, 45 * i + 10, 77), polar(15, 45 * i + 10, 84), polar(18.5, 45 * i + 10, 84.5)], 0.7, 6, mat="Steel")
        k.ball(2.2, polar(18.6, 45 * i + 10, 84.5), 10, 8, mat="Steel")
    k.lathe([(9, 76), (9, 78.6), (6, 79.4), (0, 79.4)], 24, mat="Brass")
    # The hinge.
    k.tube(2.0, 26, M=T(-41, -13, 80) @ RX(-90), seg=12, c=0.4, mat="Steel")
    if H:
        for a, z, s in ((-100, 30, 9), (30, 62, 7)):
            m = RZ(a) @ T(wall(z) + 0.5, 0, z) @ RY(90)
            k.rock((s * 1.3, s, 3), n=12, M=m, mat="Slate", sh=0.12)
        p.dent((20, -34, 60), 26, (-6, 9, -5))
        p.dent((38, 30, 78), 18, (-7, -4, -5))


@piece("Mayor_HatLid", "Slate", 520, 512)
def hat_lid(p):
    """Pivot in the hinge at the back; the middle of the lid is 41 in front of it."""
    k, H = p.k, p.hurt
    C = T(41, 0, 0)
    # A low roof of slates round a dial that looks at the sky.
    def roof(u, v):
        th = TAU * u
        r = mix(43.5, 30.5, v) * octagon(th) ** (1 - 0.7 * v)
        return V3(41 + r * cos(th), r * sin(th), 1.5 + 10.0 * v ** 0.85)

    def slates(u, v, P):
        row = v * 4.0
        f = row % 1.0
        n = u * 48 + 0.5 * (np.floor(row) % 2)
        g = np.minimum(n % 1.0, 1 - n % 1.0)
        lost = pn(V3(np.floor(n) * 1.7, np.floor(row) * 2.3, 0), 1.0, 4) > (0.25 if H else 0.75)
        return 1.5 * (1 - f) * np.where(lost, 0.1, 1) - 0.8 * np.exp(-(g / 0.07) ** 2) * np.where(lost, 0, 1) + 0.35 * pn(V3(np.floor(n), np.floor(row), 1) * 3.1, 1.0, 2)
    p.skin(roof, 240, 34, 1.6, "Slate", lift=slates if p.hi else None, wrap=True, lo=(16, 1), wear=1.3, shade=0.95, cover=lambda u, v, P: 0.15 + 0.4 * sm(0.1, 0.5, pn(P, 13, 7)), inner="Wood")
    for i in range(8):
        a = 45 * i + 22.5
        f0, f1 = float(octagon(np.array(math.radians(a)))), 1.02
        k.sweep([C @ Vector(polar(r, a, z)) for r, z in ((44.5 * f0, 1.8), (38 * (f0 + f1) / 2, 7.6), (31, 12.6))], [1.5, 1.2, 1.2], 8, mat="Brass")
        k.ball(4.4, tuple(C @ Vector(polar(45.4 * f0, a, 2.8))), 12, 8, mat="Brass")
    k.lathe([(27.5, 9.5), (30.4, 9.5), (32.4, 11.5), (32.0, 14.4), (29.8, 15.4), (28.2, 14.4), (27.5, 12)], 72, closed=True, M=C, mat="Brass")
    k.lathe([(28.2, 11.2), (0, 12.2)], 64, M=C, mat="Amber", sh=(lambda q: 0.66 - 0.16 * smooth01((math.hypot(q.x, q.y) - 6) / 20)) if not H else (lambda q: 0.42 + 0.2 * wob(q, 9)))
    if p.hi:
        for r, t in ((25.8, 0.4), (17.5, 0.35)):
            k.torus(r, t, (0, 0, 12.2), 60, 6, M=C, mat="Slate", sh=0.2)
        k.ticks(23.4, 60, (1.8, 0.45, 0.6), 12.4, M=C, mat="Slate", sh=0.18)
    for i in range(12):                                       # hours: tulip buds in black enamel
        m = C @ RZ(30 * i) @ T(20.6, 0, 12.4)
        big = 1.35 if i % 3 == 0 else 1.0
        if p.hi:
            k.plate([(-3.4 * big, 0), (-1.5 * big, -0.9 * big), (0.9 * big, -1.7 * big), (3.0 * big, -1.5 * big), (2.0 * big, -0.5 * big), (3.7 * big, 0), (2.0 * big, 0.5 * big), (3.0 * big, 1.5 * big),
                     (0.9 * big, 1.7 * big), (-1.5 * big, 0.9 * big)], 0.7, M=m, mat="Slate", sh=0.14)
        else:
            k.box((6 * big, 2.0 * big, 0.6), M=m, c=0, mat="Slate", sh=0.14)
    if p.hi:                                                   # tracery between the middle and the hours
        for i in range(12):
            q = [C @ RZ(30 * i + 15) @ Vector(v) for v in ((3.5, 0, 12.5), (8, 2.4, 12.6), (13, 1.8, 12.6), (17, 0, 12.5))]
            k.sweep(q, 0.4, 6, mat="Slate", sh=0.2)
            q = [C @ RZ(30 * i + 15) @ Vector(v) for v in ((3.5, 0, 12.5), (8, -2.4, 12.6), (13, -1.8, 12.6), (17, 0, 12.5))]
            k.sweep(q, 0.4, 6, mat="Slate", sh=0.2)
    k.lathe([(4.2, 11.8), (4.0, 13.0), (1.7, 13.4), (1.7, 17.6), (0, 17.8)], 24, M=C, mat="Brass")
    # Underneath: the crier on his spring.
    spring(p, C @ Vector((0, 0, 1)), (0, 0, -9), 6.5, 4, 0.8)
    k.lathe([(0, -9), (7.5, -9.4), (7.8, -10.6), (0, -11)], 22, M=C, mat="Brass")
    m = C @ T(0, 0, -11) @ RX(180)
    k.lathe([(4.6, 0), (5.4, 1), (3.4, 7), (2.6, 9.5), (0, 10)], 18, M=m, mat="Kelp")
    k.ball(5.6, M=m @ T(0, 0, 12), seg=14, rows=10, mat="Shell")
    k.lathe([(4.6, 13.8), (4.8, 14.4), (2.6, 14.6), (2.7, 18), (0, 18.2)], 16, M=m, mat="Slate")
    k.lathe([(0.6, 0), (0.9, 5), (3.0, 8), (2.6, 8), (0.4, 5)], 14, M=m @ T(2.5, 0, 11.6) @ RY(70), mat="Brass")
    if H:
        p.dent((62, -16, 10), 24, (-2, 3, -8))
        k.sweep([C @ Vector(v) for v in ((26, -10, 12.4), (14, -8, 12.9), (8, -1, 13.0), (-6, 4, 13.0), (-14, 12, 12.7), (-26, 9, 12.3))], [0.3, 0.6, 0.7, 0.6, 0.5, 0.2], 6, mat="Slate", sh=0.1)
        k.sweep([C @ Vector(v) for v in ((8, -1, 13.0), (12, 10, 12.8), (9, 24, 12.3))], [0.6, 0.5, 0.2], 6, mat="Slate", sh=0.1)


def clock_hand(p, long, wide):
    k = p.k
    k.plate([(-long * 0.22, -wide * 0.9), (-long * 0.10, -wide * 0.45), (long * 0.58, -wide * 0.42), (long * 0.66, -wide * 1.5), (long * 0.80, -wide * 1.15), (long, 0), (long * 0.80, wide * 1.15), (long * 0.66, wide * 1.5),
             (long * 0.58, wide * 0.42), (-long * 0.10, wide * 0.45), (-long * 0.22, wide * 0.9), (-long * 0.27, 0)], 1.1, c=0.35, mat="Slate", sh=0.35)
    k.lathe([(wide * 1.5, -0.7), (wide * 1.6, 0.4), (wide * 1.1, 1.0), (wide * 0.7, 1.0), (wide * 0.7, -0.7)], 20, closed=True, mat="Brass")
    if p.hurt:
        p.dent((long, 0, 0), long * 0.6, (0, 0, 5))


@piece("Mayor_HandHour", "Slate", 60, 128)
def hand_hour(p):
    clock_hand(p, 17.0, 2.0)


@piece("Mayor_HandMinute", "Slate", 60, 128)
def hand_minute(p):
    clock_hand(p, 26.0, 1.5)


# ---------------------------------------------------------------- Arms

@piece("Mayor_UpperArm", "Steel", 440, 512)
def upper_arm(p):
    """Drawn for his right side, outwards is -Y."""
    k, H = p.k, p.hurt
    for i in range(3):                                        # lames
        z0, z1, r0, r1 = -14 - 14 * i, -32 - 13.5 * i, 20.5 - 1.3 * i, 21.0 - 1.4 * i

        def fn(u, v, z0=z0, z1=z1, r0=r0, r1=r1):
            th = TAU * u
            r = mix(r1, r0, v)
            return V3(r * 0.98 * cos(th), r * sin(th), mix(z1, z0, v) + 1.4 * cos(2 * th) * (1 - v))
        p.skin(fn, 84, 18, 0.8, "Steel", rim=0.5, wide=1.6, wrap=True, lo=(10, 1), wear=1.2, cover=0.18, lift=lambda u, v, P: 0.5 * np.exp(-((v - 0.32) / 0.05) ** 2) + 0.2 * pn(P, 8, 3)
               - (3.0 * np.clip(pn(P, 10, 4), 0, 1) if H else 0), cut=(lambda u, v: 0.9 - 1.1 * np.exp(-(((u - 0.72) / 0.09) ** 2 + ((v - 0.3) / 0.4) ** 2)) - 0.2 * pn(V3(u * 12, v * 3, 0), 1.0, 2)) if H and i == 1 else None)
        if p.hi:
            u = np.linspace(0, 1, 13)[:-1]
            q = fn(u, np.full(12, 0.12))
            p.rivets(q + 0.4 * q * [1 / 20, 1 / 20, 0], q * [1, 1, 0] / np.linalg.norm(q * [1, 1, 0], axis=1, keepdims=True), 1.0)
    k.tube(8.5, 50, (0, 0, -58), 14, mat="Rust", sh=0.6)
    k.ball(23, (0, 0, -60), 22, 14, mat="Brass")
    k.torus(12.4, 1.2, seg=30, sides=8, M=T(0, 0, -60) @ RX(90), mat="Steel")
    k.ball(30, (0, 0, -2), 20, 12, mat="Rust", sh=0.6)
    # Epaulette: a pressed dome with a fringe of little bells.
    def dome(u, v):
        th = TAU * u
        a = v * pi / 2
        x, y = 27.5 * cos(a) ** 0.72 * cos(th), 28.5 * cos(a) ** 0.72 * sin(th)
        return V3(x, y - 2.5, 3.0 + 18.5 * sin(a) + 0.10 * (y + 0) * 1.0)
    m = RX(14)
    p.skin(dome, 132, 40, 1.2, "Steel", rim=0.8, wide=2.2, wrap=True, M=m, lo=(14, 3), wear=1.25, cover=0.10,
           lift=(lambda u, v, P: 1.5 * np.abs(cos(u * TAU * 8)) ** 0.6 * sm(0.10, 0.2, v) * sm(0.80, 0.62, v) + 0.9 * np.exp(-((v - 0.14) / 0.03) ** 2) - (6 * np.clip(pn(P, 14, 5), 0, 1) if H else 0)) if p.hi else None)
    k.lathe([(8.5, 21.0), (8.8, 22.6), (6, 24.6), (3, 25), (2.6, 27.4), (0, 28)], 28, M=m @ T(0, -2.5, 0), mat="Brass")
    if p.hi:
        th = np.linspace(0, TAU, 90)
        strip(p, [m @ Vector((28.6 * math.cos(a), 29.6 * math.sin(a) - 2.5, 3.0 + 2.96 * math.sin(a) - 0.3)) for a in th], 3.0, 2.2, "Brass")
    count = 26 if p.hi else 9
    for i in range(count):
        a = -pi / 2 + (i / (count - 1) - 0.5) * 1.35 * pi
        if H and i % 7 in (2, 3):
            continue
        q = m @ Vector((28.8 * math.cos(a), 29.8 * math.sin(a) - 2.5, 0.6 + 2.96 * math.sin(a)))
        way = Vector((0.12 * math.cos(a), 0.12 * math.sin(a), -1))
        mm = aim(-way, q)
        wide = 1.0 if p.hi else 2.4
        k.lathe([(0, 0.6), (0.9 * wide, 0), (1.15 * wide, -4), (1.4 * wide, -8.4), (2.3 * wide, -11.0), (2.1 * wide, -11.4), (0, -9.5)], 12 if p.hi else 5, M=mm, mat="Brass")


@piece("Mayor_ForeArm", "Steel", 330, 512)
def fore_arm(p):
    k, H = p.k, p.hurt
    def sleeve(u, v):
        th = TAU * u
        r = mix(17.5, 15.5, v)
        return V3(r * cos(th), r * sin(th), mix(-38, -8, v))
    p.skin(sleeve, 84, 30, 0.8, "Steel", rim=0.5, wrap=True, lo=(10, 1), wear=1.2, cover=0.16, lift=lambda u, v, P: 0.6 * np.exp(-(((v * 4) % 1.0 - 0.5) / 0.08) ** 2) + 0.2 * pn(P, 8, 5)
           - (3.4 * np.clip(pn(P, 9, 6), 0, 1) if H else 0))
    def cuff(u, v):                                            # turned back, open in a notch on the outside
        th = -pi / 2 + 0.13 + (TAU - 0.26) * u
        r = mix(20.5, 27.5, v ** 0.8)
        return V3(r * cos(th), r * sin(th), mix(-55, -29, v) + 5.0 * v * np.exp(-((np.abs(u - 0.5) - 0.5) / 0.08) ** 2))
    p.skin(cuff, 110, 28, 1.5, "Slate", rim=0.8, wide=2.2, lo=(12, 1), wear=1.3, lift=lambda u, v, P: 0.2 * pn(P, 9, 1),
           cut=(lambda u, v: 1.0 - v - 0.75 * np.exp(-((u - 0.3) / 0.07) ** 2) + 0.05 - 0.1 * pn(V3(u * 14, v, 0), 1.0, 4)) if H else None)
    if p.hi and not H:
        u = np.linspace(0, 1, 90)
        strip(p, cuff(u, np.ones(90)), 1.9, 2.2, "Brass")
        strip(p, cuff(u, np.full(90, 0.72)), 1.2, 2.4, "Brass", up=(0, 0, 1))
    p.skin(lambda u, v: V3(mix(17, 21, v) * cos(TAU * u), mix(17, 21, v) * sin(TAU * u), -55 + 0.4 * v), 40, 3, 0.8, "Slate", wrap=True, lo=(10, 1), shade=0.7)
    for i in range(3):
        a = -90 + 20 + 17 * i
        q = polar(25.2, a, -42)
        k.lathe([(3.4, -0.6), (3.5, 0.8), (2.4, 2.2), (0, 2.8)], 18, M=aim(Vector((*polar(1, a)[:2], 0.25)), q), mat="Brass")
    k.lathe([(17.5, -49), (18, -52), (15, -55), (12.5, -57), (11.5, -61), (0, -61)], 30, mat="Brass")
    k.ball(20, (0, 0, -1), 20, 12, mat="Rust", sh=0.7)


@piece("Mayor_Glove", "Shell", 520, 512)
def glove(p):
    """His left hand (Blender's +Y is outwards), shut round the baton that lies along X at z -20."""
    H = p.hurt
    k = p.k
    fingers = []
    for i in range(4):
        x = 10.8 - 7.2 * i
        s = (0.96, 1.06, 1.0, 0.86)[i]
        path = [(x * 0.9, 6.5, -5), (x, 10.5 * s, -11.5), (x, 12.5 * s, -20), (x, 8.0 * s, -28.5 * s ** 0.3), (x, -0.5, -30.5 * s ** 0.3), (x, -7.8, -27), (x, -9.2, -20.5)]
        fingers.append((path, [4.4, 4.7, 4.3, 4.1, 3.9, 3.7, 3.1]))
    thumb = ([(9, -7, -5), (13, -10.5, -10), (13.5, -9.0, -17), (12, -2, -13.5), (8.5, 4.0, -12)], [4.6, 4.8, 4.3, 3.9, 3.2])
    if p.hi:
        def grow(q):
            for path, r in fingers + [thumb]:
                q.tube([tuple(v) for v in curve(path, 40)], r, 18, rough=0.0)
            q.k.ball((34, 24, 25), (0, 1.0, -8), 28, 18)
            q.k.ball((22, 20, 14), (0, 0, 2), 24, 14)
        p.fused(grow, 0.62, "Shell", 4, rough=0.16, scale=5, part=0.4, wear=1.1, shade=0.97)
        for path, r in fingers:                                # joints of the gauntlet: brass bands across each finger
            line = [Vector(v) for v in curve(path, 40)]
            for t in (10, 21, 30):
                a, b = line[t], line[t + 1]
                rr = kc.table(r, t / 39) + 0.35
                k.torus(rr, 0.55, seg=20, sides=6, M=aim(b - a, a), mat="Brass")
        for i in range(3):                                     # three pressed darts on the back
            x = -8 + 8 * i
            k.sweep([(x, 9.5, 4), (x, 13.0, -3), (x * 0.96, 13.2, -10)], [0.4, 0.9, 0.4], 8, mat="Steel")
    else:
        for path, r in fingers + [thumb]:
            k.sweep([Vector(v) for v in path], r, 6, mat="Shell")
        k.ball((34, 24, 25), (0, 1.0, -8), 10, 6, mat="Shell")
    k.lathe([(11.5, 4), (15.5, 3), (16.5, 0), (15.6, -2.4), (12, -3)], 32, mat="Brass", closed=False)
    if H:
        p.dent((4, 13, -12), 13, (0, -5, 0))


@piece("Mayor_Baton", "Wood", 330, 512)
def baton(p):
    """His staff of office. Along X, the pivot where the hand holds it."""
    k, H = p.k, p.hurt
    p.grow = 1.28
    M = RY(90)                                                 # drawn upright
    k.lathe([(0, -30), (3.0, -29.5), (4.6, -27), (4.6, -24.6), (3.2, -23.4), (3.6, -21), (2.7, -19)], 24, M=M, mat="Brass")
    prof = [(2.7, -20), (2.9, -10), (2.9, 10), (2.7, 30), (2.6, 60)]
    k.lathe(prof, 20, M=M, mat="Wood", wear=0.3)
    n = 120 if p.hi else 16
    for ph in range(2 if p.hi else 0):
        kc.Kit.sweep(k, [M @ Vector((*polar(3.0, 360 * 5 * i / n + 180 * ph)[:2], 14 + 46 * i / n)) for i in range(n + 1)], 0.55, 6, mat="Brass", wear=0.5)
    for z in (-14, 12, 60):
        k.lathe([(2.9, z - 1.8), (4.0, z - 1.0), (4.0, z + 1.0), (2.9, z + 1.8)], 24, closed=True, M=M, mat="Brass")
    # Head: a crowned bell with four lit windows.
    k.lathe([(3, 60), (6.6, 62), (7.4, 64), (5.0, 65.5), (5.2, 68), (9.4, 70), (11.2, 73), (11.4, 84), (13.6, 87), (13.8, 89), (11.2, 90), (8.0, 96), (3.4, 99.5), (2.2, 101), (3.6, 104), (2.4, 107.5), (0, 109)], 48, M=M, mat="Brass",
            lobe=(lambda a, t: 1 + 0.02 * math.cos(8 * a) * (0.35 < t < 0.7)) if p.hi else None)
    for i in range(4):
        m = M @ RZ(90 * i + 45) @ T(11.0, 0, 78.5) @ RY(90)
        k.plate([(-4.6, -2.8), (2.4, -2.8), (4.8, 0), (2.4, 2.8), (-4.6, 2.8)], 1.4, c=0.3, M=m @ RZ(180), mat="Amber", sh=0.8 if not (H and i == 1) else 0.15)
        k.tongue([M @ RZ(90 * i) @ Vector(v) for v in ((12.5, 0, 86), (17.5, 0, 91), (16.0, 0, 99), (18.5, 0, 104))], (1.2, 2.2, 1.6, 0.3), 0.5, "Brass", up=(0, 1, 0))
    if p.hi:
        for i in range(24):
            k.ball(1.8, tuple(M @ Vector(polar(13.6, 15 * i, 88))), 8, 6, mat="Steel")
    if H:
        p.dent((60, 0, 0), 60, (0, 7, -5))
        p.dent((82, 8, 8), 12, (0, -5, -5))


@piece("Mayor_KeySocket", "Brass", 260, 256)
def key_socket(p):
    k, H = p.k, p.hurt
    k.lathe([(11.5, 4), (15.8, 3), (17.0, 0), (17.0, -5), (14.6, -6.6), (13.4, -9), (13.4, -13), (15.0, -14.6), (15.0, -18.4), (12.5, -20.6), (8.6, -21), (8.6, -14), (0, -14)], 44, mat="Brass")
    k.gear(20.5, 22, 3.6, (0, 0, -3), hole=0.0 + 0.3, spokes=0, mat="Steel")
    for i in range(6):
        k.bolt(polar(13.6, 60 * i, -11), Vector(polar(1, 60 * i)), 1.7, "Steel", 30)
    # The pawl that lets it turn one way only.
    k.sweep([(24, 0, 9), (26.5, 0, 3), (25, 0, -2), (21.0, 0, -3.5)], [2.0, 2.4, 2.0, 1.0], 10, mat="Brass", flat=0.7)
    spring(p, (22, 4, 10), (3.0, -2, -8), 1.7, 5, 0.4)
    k.torus(15.4, 0.9, (0, 0, -16.5), 40, 8, mat="Steel")
    if H:
        p.dent((-12, -10, -8), 13, (5, 4, 0))


@piece("Mayor_Key", "Brass", 460, 512)
def key(p):
    """The great winding key. Turns about Z; the wings lie along Y, the square end points down."""
    k, H = p.k, p.hurt
    k.lathe([(0, 0), (6.4, -0.4), (7.0, -2.6), (5.2, -5), (5.0, -16), (7.6, -19), (8.4, -22), (7.6, -25)], 30, mat="Brass")
    # Two wings, each a leaf with a heart cut out of it.
    def wing(u, v, s):                                         # u round the loop, v across the band
        a = TAU * u
        cx, rx, rz = 31.0, 26.0, 20.5
        y = cx + rx * cos(a) * (1.0 + 0.10 * cos(a))
        z = rz * sin(a) * (0.80 + 0.26 * (0.5 + 0.5 * cos(a))) + 3.0 * cos(a) ** 2
        t = 0.47 + 0.53 * v
        return V3(0 * a, s * (cx - 3 + (y - cx + 3) * t), -36 + z * t)
    for s in (-1, 1):
        for face in (1, -1):
            def fn(u, v, s=s, face=face):
                q = wing(u, v, s)
                q[..., 0] = face * (2.6 + 3.0 * sin(np.clip(v, 0, 1) * pi) ** 0.7) * np.where((v <= 0) | (v >= 1), 0.35, 1)
                return q
            flip = s * face < 0
            F = (lambda u, v, fn=fn: fn(1 - u, v)) if not flip else fn
            p.skin(F, 132, 24, 0.3, "Brass", wrap=True, back=False, lo=(16, 2), wear=1.2,
                   lift=(lambda u, v, P: 0.8 * np.exp(-((v - 0.24) / 0.05) ** 2) + 0.8 * np.exp(-((v - 0.78) / 0.05) ** 2) + 0.55 * np.exp(-((((u * 26) % 1.0) - 0.5) / 0.16) ** 2) * np.exp(-((v - 0.51) / 0.13) ** 2)
                         + 0.15 * pn(P, 5, 3)) if p.hi else None,
                   cut=(lambda u, v, s=s: np.where(s > 0, 1.15 - 0.9 * np.exp(-((np.abs((u + 0.0) % 1.0 - 0.10)) / 0.055) ** 2) * (0.6 + 0.9 * v) - 0.15 * pn(V3(u * 30, v * 3, 0), 1.0, 2) - 0.25, 1.0)) if H else None)
        k.ball((13, 13, 17), (0, s * 7.5, -36), 18, 12, mat="Brass")
        # A tulip in the hollow of each wing.
        c = Vector((0, s * 30, -36))
        k.sweep([c + Vector((0, -s * 14, 0)), c + Vector((0, -s * 6, 0.5)), c], [1.4, 1.1, 1.0], 8, mat="Steel")
        for j in (-1, 0, 1):
            k.tongue([c + Vector((0, -s * 1, 0)), c + Vector((0, s * 4.5, j * 3.6)), c + Vector((0, s * 11, j * 4.4))], (0.9, 2.6, 0.3), 0.6, "Steel", up=(1, 0, 0))
    k.ball((15, 15, 22), (0, 0, -36), 24, 16, mat="Brass")
    for face in (1, -1):
        k.lathe([(5.6, 0), (5.8, 1.4), (3.4, 3.2), (0, 3.8)], 24, M=T(face * 6.6, 0, -36) @ RY(90 * face), mat="Amber", sh=0.9)
        k.torus(6.0, 0.9, seg=26, sides=8, M=T(face * 6.8, 0, -36) @ RY(90), mat="Steel")
    # Shank with rings, and the hollow square end.
    k.lathe([(7.0, -45), (5.6, -47), (5.0, -51), (6.4, -52.6), (6.4, -54.4), (5.0, -56), (4.8, -70), (6.8, -72), (8.4, -74), (8.4, -76), (7.6, -77)], 28, mat="Brass")
    for i in range(4):
        k.box((12.6, 3.0, 19), M=RZ(90 * i) @ T(0, 4.9, -85.5), c=0.7, mat="Steel")
    if H:
        p.dent((0, -52, -30), 24, (9, 4, 2))


# ---------------------------------------------------------------- Legs

@piece("Mayor_Thigh", "Steel", 200, 256)
def thigh(p):
    k, H = p.k, p.hurt
    def tube(u, v):
        th = TAU * u
        r = mix(15.0, 19.0, v) + 1.6 * sin(v * pi)
        return V3(r * 1.02 * cos(th), r * sin(th), mix(-44, 6, v))
    p.skin(tube, 90, 46, 0.9, "Slate", rim=0.5, wrap=True, lo=(9, 2), wear=1.2, shade=0.95,
           lift=lambda u, v, P: 0.8 * np.exp(-(((u * 14) % 1.0 - 0.5) / 0.12) ** 2) + 0.2 * pn(P, 9, 2) - (4 * np.clip(pn(P, 11, 3), 0, 1) if H else 0))
    if p.hi:
        z = np.linspace(-42, 2, 16)
        strip(p, [(0, -(float(np.interp(q, (-44, 6), (15, 19))) + 1.9 + 1.6 * math.sin((q + 44) / 50 * pi)), q) for q in z], 4.4, 1.2, "Brass", up=(1, 0, 0))
    k.ball(24, (0, 0, -46), 22, 14, mat="Brass")
    k.lathe([(9.5, -1.5), (9.8, 1), (7, 3), (0, 3.4)], 26, M=T(11.5, 0, -46) @ RY(90), mat="Brass")
    k.ball(28, (0, 0, 2), 16, 10, mat="Rust", sh=0.6)
    if H:
        spring(p, (8, -10, -36), (12, -12, 4), 3.0, 5, 0.5, (0, 0, -8))


@piece("Mayor_Shin", "Shell", 340, 512)
def shin(p):
    """Trouser leg, white spat with buttons, polished shoe. The sole is 58 under the knee."""
    k, H = p.k, p.hurt
    def leg(u, v):
        th = TAU * u
        r = mix(15.5, 13.5, v)
        return V3(r * cos(th), r * sin(th), mix(-30, -5, v))
    p.skin(leg, 84, 24, 0.9, "Slate", rim=0.5, wrap=True, lo=(9, 1), wear=1.2, lift=lambda u, v, P: 0.7 * np.exp(-(((u * 12) % 1.0 - 0.5) / 0.12) ** 2) + 0.2 * pn(P, 9, 2))
    def spat(u, v):                                            # over the ankle and the instep
        th = TAU * u
        low = 1 - v
        fx = mix(14.0, 25.0, low ** 1.5) * np.where(cos(th) > 0, 1, 0.72 + 0.28 * v)
        x = fx * cos(th) + 5.0 * low ** 2
        y = mix(14.0, 16.0, low) * sin(th)
        z = mix(-49 + 6.0 * np.clip(cos(th), 0, 1) ** 2, -27, v)
        return V3(x, y, z)
    p.skin(spat, 100, 34, 1.0, "Shell", rim=0.6, wide=1.8, wrap=True, lo=(10, 2), wear=1.3, lift=lambda u, v, P: 0.22 * pn(P, 7, 5) + 0.6 * np.exp(-(((u - 0.72) % 1.0 - 0.0) / 0.012) ** 2)
           - (4 * np.clip(pn(P, 9, 7), 0, 1) if H else 0))
    for i in range(5):
        if H and i in (1, 3):
            continue
        v = 0.12 + 0.19 * i
        q = spat(np.array(0.79), np.array(v))
        k.ball(3.4, tuple(q + [0, -0.8, 0]), 12, 8, mat="Brass")
    def shoe(u, v):                                            # u round, v from the sole up over the toe
        th = TAU * u
        up = v
        f = np.sqrt(np.clip(1 - (up * 0.98) ** 2.6, 0, 1))
        cx = 8.0 + 2.0 * up
        x = cx + (np.where(cos(th) > 0, 29.0, 24.0) * f) * np.sign(cos(th)) * np.abs(cos(th)) ** 0.9
        y = 14.5 * f * np.sign(sin(th)) * np.abs(sin(th)) ** 0.85 * (1 + 0.10 * np.clip(cos(th), 0, 1))
        return V3(x, y, -55 + 15.0 * up * (1 - 0.15 * np.clip(cos(th), 0, 1)))
    p.skin(shoe, 90, 26, 0.8, "Slate", wrap=True, back=False, lo=(12, 2), wear=1.5, shade=0.75, lift=lambda u, v, P: 0.7 * np.exp(-((P[..., 0] - 24) / 0.7) ** 2))
    out = [(8 + (30.5 if math.cos(a) > 0 else 25.5) * math.copysign(abs(math.cos(a)) ** 0.9, math.cos(a)), 16.0 * math.copysign(abs(math.sin(a)) ** 0.85, math.sin(a))) for a in np.linspace(0, TAU, 33)[:-1]]
    k.plate(out if p.hi else out[::3], 3.0, (0, 0, -56.4), c=0.7, mat="Leather", sh=0.7)
    k.box((14, 26, 5), (-11, 0, -55.5), c=1.0, mat="Leather", sh=0.6)
    k.lathe([(9, -1), (9.4, 1), (6, 2.6), (0, 3.0)], 24, M=T(37.5, 0, -49.5) @ RY(70), mat="Steel", sh=0.95)
    k.ball(22, (0, 0, -1), 18, 12, mat="Rust", sh=0.7)


# ---------------------------------------------------------------- Joints, in Unreal's axes: parent, offset, (roll, pitch, yaw), part, mirrored

J = {
    "Body": (None, (0, 0, 112), (0, 0, 0), "SM_Mayor_Torso", False),
    "Works": ("Body", (22, 0, 44), (0, 0, 0), "SM_Mayor_Works", False),
    "SpinWheel": ("Works", (32, 0, 14), (0, -90, 0), "SM_Mayor_Wheel", False),
    "DoorL": ("Body", (72, -47, 40), (0, 0, 0), "SM_Mayor_DoorL", False),
    "DoorR": ("Body", (72, 47, 40), (0, 0, 0), "SM_Mayor_DoorR", False),
    "Chain": ("Body", (0, 0, 132), (0, 0, 0), "SM_Mayor_Chain", False),
    "HangBell": ("Chain", (79, 0, -42), (0, 0, 0), "SM_Mayor_ChainBell", False),
    "TailL": ("Body", (-56, -30, 4), (0, 0, 14), "SM_Mayor_Tail", True),
    "TailR": ("Body", (-56, 30, 4), (0, 0, -14), "SM_Mayor_Tail", False),
    "Head": ("Body", (4, 0, 158), (0, 6, 0), "SM_Mayor_Head", False),
    "Jaw": ("Head", (3, 0, 14), (0, 0, 0), "SM_Mayor_Jaw", False),
    "Hat": ("Head", (-4, 0, 47), (0, 7, 0), "SM_Mayor_Hat", False),
    "HatLid": ("Hat", (-41, 0, 80), (0, 0, 0), "SM_Mayor_HatLid", False),
    "HandHour": ("HatLid", (41, 0, 14.5), (0, 0, 52), "SM_Mayor_HandHour", False),
    "HandMinute": ("HatLid", (41, 0, 16.2), (0, 0, -78), "SM_Mayor_HandMinute", False),
    "ArmL": ("Body", (0, -86, 114), (10, 18, 0), "SM_Mayor_UpperArm", True),
    "ArmR": ("Body", (0, 86, 114), (-14, 8, 0), "SM_Mayor_UpperArm", False),
    "ElbowL": ("ArmL", (0, 0, -60), (0, 58, 0), "SM_Mayor_ForeArm", True),
    "ElbowR": ("ArmR", (0, 0, -60), (0, 46, 0), "SM_Mayor_ForeArm", False),
    "WristL": ("ElbowL", (0, 0, -60), (0, 0, 0), "SM_Mayor_Glove", False),
    "Baton": ("WristL", (0, 0, -20), (0, 0, 0), "SM_Mayor_Baton", False),
    "WristR": ("ElbowR", (0, 0, -60), (0, 0, 0), "SM_Mayor_KeySocket", False),
    "Key": ("WristR", (0, 0, -20), (0, 0, 20), "SM_Mayor_Key", False),
    "LegL": ("Body", (0, -34, -8), (0, 0, -8), "SM_Mayor_Thigh", True),
    "LegR": ("Body", (0, 34, -8), (0, 0, 8), "SM_Mayor_Thigh", False),
    "KneeL": ("LegL", (0, 0, -46), (0, 0, 0), "SM_Mayor_Shin", True),
    "KneeR": ("LegR", (0, 0, -46), (0, 0, 0), "SM_Mayor_Shin", False),
}
OPEN = {"DoorL": (0, 0, 118), "DoorR": (0, 0, -118), "Works@": (36, 0, 5), "Works": (0, 24, 0), "HatLid": (0, 62, 0), "Head": (0, 10, 0), "Jaw": (0, -20, 0), "ArmL": (24, 10, 0), "ArmR": (-30, 14, 0), "ElbowL": (0, -30, 0),
        "HangBell": (74, 0, 0)}
STRIKE = {"ArmR": (0, 96, 0), "ElbowR": (0, -30, 0), "Key": (0, 0, 60), "Body": (0, -7, 14), "ArmL": (18, -30, 0), "Jaw": (0, -14, 0), "TailL": (0, 14, 0), "TailR": (0, 10, 0)}


def main():
    args = bc.run(SPECS)
    bc.keep_joints("Mayor", J, dict(open=OPEN, strike=STRIKE))
    shots = [s for s in args.shots.split(",") if s]
    if not shots:
        return
    tmp = os.environ.get("GLOAM_SHOTS", bc.CACHE)
    os.makedirs(tmp, exist_ok=True)
    floor = bc.ground()
    table = {
        "game": dict(yaw=-38, pitch=52), "front": dict(yaw=-24, pitch=18), "back": dict(yaw=150, pitch=42), "open": dict(yaw=-22, pitch=40, pose=OPEN), "strike": dict(yaw=-40, pitch=52, pose=STRIKE),
        "hurt": dict(yaw=-34, pitch=44, state="_Hurt"), "hurtopen": dict(yaw=-22, pitch=40, state="_Hurt", pose=OPEN), "hurtback": dict(yaw=140, pitch=42, state="_Hurt"),
        "lighthurtopen": dict(yaw=-22, pitch=40, state="_Hurt", light=True, pose=OPEN), "light": dict(yaw=-38, pitch=52, light=True), "far": dict(yaw=-45, pitch=52, span=1500, width=960, height=600), "head": dict(yaw=-20, pitch=30, span=170, aim=(20, 0, 330)),
    }
    for shot in shots:
        how = dict(table[shot])
        objs, _ = bc.place(J, how.pop("state", ""), how.pop("light", False), how.pop("pose", None))
        bc.picture(objs + [floor], os.path.join(tmp, "mayor_" + shot + ".png"), samples=args.samples, lamps=[((60, 0, 175), 60000, (1, 0.6, 0.25))] if "open" in shot else (), **how)
        for o in objs:
            bpy.data.objects.remove(o)


if __name__ == "__main__":
    main()
