"""Round four, second half: a place at the harbour for each of the five companions.

  python Tools\\blender_gate.py -- --python Tools\\blender\\art4b_companions_homes.py -- <SM_Home_X[,..] or all> [draft] [look=<folder>]

Pivot Base, the open side looks along +X. Only planks, turned parts and clay of the workshop in art4b_companions_kit.py.
"""
import os
import sys
import time
import traceback

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from art4b_companions_kit import *                            # noqa: E402,F401,F403
from art4b_companions_kit import Thing, GIVEN, HOME, SHEETS, H, K, kc, np, pn, fbm, sm   # noqa: E402,F401
from art4b_companions_animals import shot_all, bounds_of       # noqa: E402

A3 = lambda *v: np.array(v, float)
BAND = lambda k, off=0.0: (lambda u, v: GIVEN(sm(0.44, 0.56, 0.5 + 0.5 * np.sin(v * k + off))))
BANDU = lambda k, off=0.0: (lambda u, v: GIVEN(sm(0.44, 0.56, 0.5 + 0.5 * np.sin(u * k + off))))
STRAW_V = np.array([(-0.5, 0, 0.4), (-0.5, -0.35, -0.2), (-0.5, 0.35, -0.2), (0.5, 0, 0.4), (0.5, -0.35, -0.2), (0.5, 0.35, -0.2)], float)
STRAW_F = np.array([(0, 3, 4), (0, 4, 1), (1, 4, 5), (1, 5, 2), (2, 5, 3), (2, 3, 0), (0, 1, 2), (3, 5, 4)])


def straw(h, at, r, count, lift=8.0, long_=(12, 26), seed=3, light=60, bare=None):
    rng = np.random.default_rng(seed)
    a, q = rng.uniform(0, TAU, count), np.sqrt(rng.random(count))
    fr = [T(at[0] + r[0] * q[i] * math.cos(a[i]), at[1] + r[1] * q[i] * math.sin(a[i]), at[2] + lift * (1 - q[i] ** 2.2) + rng.uniform(0, 2.2)) @ RZ(rng.uniform(0, 360)) @ RY(rng.normal(0, 13)) @ SC(rng.uniform(*long_), rng.uniform(0.9, 1.5), rng.uniform(0.9, 1.5)) for i in range(count)]
    if bare:                                                  # nothing on the rug
        fr = [m for m in fr if not bare(m.translation.x, m.translation.y)]
    h.scatter(STRAW_V, STRAW_F, fr[light:], "Cork", (1.0, 1.4), 0.0, True, 0.0)
    h.scatter(STRAW_V, STRAW_F, [m @ SC(1.1, 1.6, 1.3) for m in fr[:light]], "Cork", (1.0, 1.4), 0.0, False, 0.0)


def lamp(h, at, lit=True, s=1.0):
    """A small ship's lamp that hangs from the point at."""
    M = T(*at) @ SC(s)
    k = h.k
    k.torus(2.2, 0.5, (0, 0, 0), 20, 7, M=M @ T(0, 0, -1.8) @ RX(90), mat="Brass")
    k.lathe([(0, -4), (2, -4.4), (4.4, -6.6), (8.2, -9.6), (8.8, -11.4), (0, -11.6)], 28, M=M, mat="Brass")
    k.lathe([(0, -11.8), (4.8, -12.2), (6.4, -16), (6.4, -21.5), (4.8, -25), (0, -25)], 24, M=M, mat="Amber" if lit else "Eye")
    for i in range(6):
        a = TAU * i / 6
        k.sweep([(7.4 * math.cos(a), 7.4 * math.sin(a), -11.2), (7.4 * math.cos(a), 7.4 * math.sin(a), -26)], 0.55, 6, M=M, mat="Brass")
    k.lathe([(0, -25.4), (8.2, -25.4), (8.4, -28), (5, -29.6), (0, -30)], 28, M=M, mat="Brass")


def bow(h, M, s=1.0):
    """A bow of the harbour ribbon, facing +X of M."""
    put = lambda P: np.moveaxis(np.moveaxis(np.stack(np.broadcast_arrays(*P), -1), -1, -1) @ np.array(M)[:3, :3].T * 1.0 + np.array(M)[:3, 3], -1, 0)
    for k in (-1, 1):
        h.fold(lambda u, v, k=k: put((s * ((v - 0.5) * 3.4 + 1.5), s * k * (1.0 + (1 - np.cos(u * TAU)) * 5.0), s * (3.6 * np.sin(u * TAU) + 0.8 * (1 - np.cos(u * TAU))))), 32, 6, "Ribbon", 0.5 * s, 0.95, -1.0, BANDU(30))
        h.fold(lambda u, v, k=k: put((s * (1.4 + 1.6 * np.sin(u * 3.0)), s * (k * (0.8 + 6.0 * u) + (v - 0.5) * (2.6 + 2.6 * u)), s * -13.0 * u)), 22, 6, "Ribbon", 0.5 * s, 0.92, -1.0, BANDU(16))
    h.k.ball((4.4 * s, 4.8 * s, 4.4 * s), (1.6 * s, 0, 0), 14, 9, M=M, mat="Ribbon")


def a_door(h, M, w, tall, kind, mat, seed, knob=1):
    """A door in the YZ plane of M, its foot on z = 0, +X outside. kinds: planks, panels, window, hatch, stable."""
    k = h.k
    res = 2.5
    if kind == "hatch":                                       # iron, round-cornered, off a ship
        r = 20.0
        out = [(w / 2 - r + r * math.cos(a), tall - r + r * math.sin(a)) for a in np.linspace(0, math.pi / 2, 7)] + [(-w / 2 + r - r * math.sin(a), tall - r + r * math.cos(a)) for a in np.linspace(0, math.pi / 2, 7)] \
            + [(-w / 2 + r - r * math.cos(a), r - r * math.sin(a)) for a in np.linspace(0, math.pi / 2, 7)] + [(w / 2 - r + r * math.sin(a), r - r * math.cos(a)) for a in np.linspace(0, math.pi / 2, 7)]
        F = M @ Matrix(((0, 0, 1, 0), (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)))
        k.plate(out, 5, c=1.2, mat="Rust", M=F)
        k.sweep([(p[0] * 0.90, tall / 2 + (p[1] - tall / 2) * 0.95, 3.4) for p in out + out[:1]], 1.7, 8, mat="Rust", M=F)
        for i in range(0, 28, 2):
            k.ball(3.0, (out[i][0] * 0.96, tall / 2 + (out[i][1] - tall / 2) * 0.98, 2.6), 8, 6, mat="Rust", M=F)
        k.torus(12, 1.6, (0, tall * 0.52, 8), 28, 8, M=F, mat="Brass")
        for a in (0, 60, 120):
            k.box((23, 1.8, 1.8), (0, 0, 0), c=0.4, M=F @ T(0, tall * 0.52, 8) @ RZ(a), mat="Brass")
        k.lathe([(0, 0), (3.6, 0), (3.4, 9), (0, 9.6)], 14, M=F @ T(0, tall * 0.52, 0), mat="Steel")
        return
    P = M @ T(0, 0, tall / 2)
    if kind in ("planks", "stable"):
        n = 5
        for i in range(n):
            y = w * ((i + 0.5) / n - 0.5)
            if kind == "stable":                              # two halves
                h.plank((5, w / n - 0.4, tall * 0.55 - 1), P @ T(0, y, -tall * 0.225), mat, res, 0.8, 0.3, 0.3, seed + i, 1.0, 0.92 + 0.08 * (i % 2), along=2, chips=0.32)
                h.plank((5, w / n - 0.4, tall * 0.45 - 1), P @ T(0, y, tall * 0.275), mat, res, 0.8, 0.3, 0.3, seed + i + 9, 1.0, 0.92 + 0.08 * (i % 2), along=2, chips=0.32)
            else:
                h.plank((5, w / n - 0.4, tall), P @ T(0, y, 0), mat, res, 0.8, 0.3, 0.35, seed + i, 1.0, 0.92 + 0.08 * (i % 2), along=2, chips=0.32)
        for z in (-0.36, -0.02, 0.36):
            h.plank((3, w - 6, 13), P @ T(3.4, 0, z * tall), mat, res, 0.8, 0.3, 0.3, seed + 20 + z, 0.8, 0.96, along=1, chips=0.40)
            k.plate([(-w * 0.46, -2.6), (w * 0.05, -1.6), (w * 0.12, 0), (w * 0.05, 1.6), (-w * 0.46, 2.6)], 1.2, c=0.3, mat="Rust", M=P @ T(5.4, 0, z * tall) @ RZ(90) @ RX(90))
    else:
        for s in (-1, 1):
            h.plank((6, 13, tall), P @ T(0, s * (w / 2 - 6.6), 0), mat, res, 0.9, 0.25, 0.2, seed + s, 1.0, 1.0, along=2, chips=0.30)
        for z in ((-0.5, 0.08, 0.5) if kind == "window" else (-0.5, -0.08, 0.5)):
            h.plank((6, w - 26, 15), P @ T(0, 0, z * (tall - 15)), mat, res, 0.9, 0.25, 0.2, seed + 3 + z, 0.3, 1.0, along=1, chips=0.30)
        low, high = ((-0.5, 0.08) if kind == "window" else (-0.5, -0.08))
        for a, b, glass in ((low, high, False), (high, 0.5, kind == "window")):
            z0, z1 = a * (tall - 15) + 7.5, b * (tall - 15) - 7.5
            mid, hh = (z0 + z1) / 2, z1 - z0
            if glass:
                k.box((0.8, w - 26, hh), (-0.6, 0, mid), M=P, mat="Amber", sh=0.55)
                k.box((2.6, 2.6, hh), (0.4, 0, mid), c=0.5, M=P, mat="PaintPale")
                k.box((2.6, w - 26, 2.6), (0.4, 0, mid), c=0.5, M=P, mat="PaintPale")
                Mm = np.array(P)
                for s in (-1, 1):
                    def fn(u, v, s=s):
                        half = (w - 26) / 2
                        y = s * (half - u * half * (0.75 - 0.45 * np.sin(v * math.pi * 0.95)))
                        q = np.stack(np.broadcast_arrays(0.2 + 0.4 * np.sin(u * 15), y, mid + hh * (0.5 - v)), -1) @ Mm[:3, :3].T + Mm[:3, 3]
                        return np.moveaxis(q, -1, 0)
                    h.fold(fn, 18, 14, "Ribbon", 0.4, 0.95, -1.0, BAND(26))
            else:
                h.plank((2.6, w - 27, hh), P @ T(-0.5, 0, mid), mat, res, 0.4, 0.25, 0.1, seed + 11, 0.0, 0.80, along=2, chips=0.22)
                h.plank((3.4, w - 41, hh - 14), P @ T(1.0, 0, mid), mat, res, 1.4, 0.25, 0.1, seed + 12, 0.0, 0.92, along=2, chips=0.32)
    if knob:
        k.box((0.8, 5, 15), (4.0 if kind in ("planks", "stable") else 3.4, knob * (w / 2 - 7), tall * 0.47), c=0.3, M=M, mat="Brass")
        k.lathe([(1.4, 0), (1.3, 3), (3.2, 4.4), (3.6, 6.4), (2.4, 8.2), (0, 8.6)], 16, M=M @ T(3.6, knob * (w / 2 - 7), tall * 0.49) @ RY(90), mat="Brass")


def ground_stones(h, spots, mat="Slate"):
    for i, (x, y, sx, sy, sz, turn) in enumerate(spots):
        h.stone((-sx / 2, -sy / 2, -3), (sx / 2, sy / 2, sz), 3.4, 4.0, 1.2, 1.0, skip=("-z",), seed=i * 1.9 + x * 0.01 + 2, mat=mat, M=T(x, y, 0) @ RZ(turn), cover=0.25, shade=0.92)


# ---------------------------------------------------------------- Wenna

def SM_Home_Wenna():
    """A hut whose walls are doors: every one she found standing without a house."""
    h = Thing("SM_Home_Wenna", "DoorPaint", True)
    X, Y, TALL = 124.0, 122.0, 196.0
    k = h.k
    for i in range(9):                                        # floor on sleepers
        h.plank((2 * X + 22, 27, 7), T(4, (i - 4) * 28.2, 10), "Wood", 3.4, 0.9, 0.35, 0.3, i + 40, 1.0, 0.86 + 0.05 * (i % 3), lambda p: 0.35 * sm(0.1, 0.6, pn(p, 40, 5)), along=0)
    for x in (-105, 0, 105):
        h.plank((16, 2 * Y + 10, 13), T(x, 0, 3.5), "Wood", 4.5, 1.5, 0.4, 0.4, x + 3, 1.0, 0.7, 0.5, along=1)
    for sx in (-1, 1):                                        # corner posts
        for sy in (-1, 1):
            h.plank((13, 13, 222), T(sx * X, sy * Y, 118), "Wood", 3.4, 1.2, 0.4, 0.8, sx * 3 + sy + 70, 1.0, 0.9, along=2)
    # The front: open doorway in the middle (the door that belongs there is on her arm)
    a_door(h, T(X, -80, 14) @ RY(-1), 66, 192, "window", "DoorPaint", 1, 1)
    a_door(h, T(X, 80, 14) @ RY(-1), 66, 186, "panels", "PaintPale", 2, -1)
    for s in (-1, 1):
        h.plank((12, 11, 196), T(X + 1, s * 41, 112), "PaintPale", 3.0, 1.0, 0.3, 0.3, s + 9, 1.0, 1.0, along=2, chips=0.35)
    for z in (52, 168):                                       # hinges that hold nothing
        k.box((1.4, 5, 13), (X + 8, -38, z), c=0.3, mat="Rust")
        k.lathe([(0, -7), (1.6, -7), (1.6, 7), (0, 7)], 10, (X + 8, -35, z), mat="Rust")
    h.plank((13, 96, 13), T(X + 1, 0, 214), "PaintPale", 3.0, 1.0, 0.3, 0.3, 14, 1.0, 1.0, along=1, chips=0.35)
    k.box((2, 72, 190), (40, 0, 110), mat="Eye")               # the dark of the room
    k.box((1.0, 60, 150), (41.5, 0, 96), mat="Amber", sh=0.30)
    # A curtain, half drawn, until the door comes home
    h.fold(lambda u, v: (X - 6 + 2.6 * np.sin(u * 26 + v * 1.4) * (0.5 + v), 35 - 44 * u * (1 - 0.35 * np.sin(v * math.pi * 0.9) ** 2), 205 - 183 * v + 2 * np.sin(u * 9) * v), 70, 40, "Ribbon", 0.9, lambda u, v: 0.85 + 0.15 * np.cos(u * 26 + v * 1.4), -1.0, BAND(78))
    # Sides and back, three doors each
    sides = [(T(-82, Y, 14) @ RZ(90), 74, 194, "planks", "PaintSlate"), (T(0, Y + 2, 14) @ RZ(90), 78, 188, "hatch", "Rust"), (T(82, Y, 14) @ RZ(90), 74, 196, "window", "PaintPale"),
             (T(82, -Y, 14) @ RZ(-90), 74, 194, "stable", "DoorPaint"), (T(0, -Y - 1, 14) @ RZ(-90), 76, 190, "panels", "PaintSlate"), (T(-82, -Y, 14) @ RZ(-90), 74, 196, "planks", "PaintPale"),
             (T(-X, 82, 14) @ RZ(180), 72, 192, "panels", "Wood"), (T(-X, 0, 14) @ RZ(180), 80, 196, "stable", "PaintPale"), (T(-X, -82, 14) @ RZ(180), 72, 190, "window", "PaintSlate")]
    for i, (M, w, tall, kind, mat) in enumerate(sides):
        a_door(h, M @ RY((-1) ** i * 0.8), w, tall, kind, mat, 20 + 7 * i, 1 if i % 2 else -1)
    # Roof: two barn doors on each slope, ridge along X, with laths across
    PITCH = 33.0
    slope = 176.0
    for s in (-1, 1):
        R = T(0, 0, 306) @ RX(-s * PITCH) @ SC(1, s, 1)
        for part, (x0, x1, mat) in enumerate(((-150, -4, "PaintSlate" if s > 0 else "DoorPaint"), (0, 152, "DoorPaint" if s > 0 else "Wood"))):
            n = 7
            wide = (x1 - x0) / n
            for i in range(n):
                h.plank((wide - 0.6, slope + 5 * math.sin(i * 2.7 + part), 5.4), R @ T(x0 + wide * (i + 0.5), slope / 2 - 3, 0), mat, 3.2, 1.0, 0.35, 0.7, 60 + i + 9 * part + 30 * s, 1.0, 0.86 + 0.07 * (i % 3), lambda p: 0.7 * sm(0.1, 0.6, pn(p, 34, 8)), along=1, chips=0.40)
            for y in (26, 88, 150):
                h.plank((x1 - x0 - 8, 13, 4.5), R @ T((x0 + x1) / 2, y, 4.6), mat, 3.2, 1.0, 0.3, 0.4, 90 + y + part, 1.0, 0.95, along=0, chips=0.42)
        # gable, filled with boards
    for sx in (-1, 1):
        for i in range(9):
            y = (i - 4) * 27.0
            top = 296 - abs(y) * math.tan(math.radians(PITCH))
            low = 212
            if top - low > 6:
                h.plank((5, 26, top - low), T(sx * (X - 1), y, (top + low) / 2 - 2), "Wood", 3.2, 0.9, 0.35, 0.3, 130 + i + sx, 0.7, 0.88, along=2,
                        bow=lambda p, y=y, tall=top - low: p + np.stack([p[:, 0] * 0, p[:, 0] * 0, -math.tan(math.radians(PITCH)) * (np.abs(p[:, 1] + y) - abs(y)) * sm(-tall / 2, tall / 2, p[:, 2])], 1))
    k.lathe([(9.5, 0), (12.8, 0.2), (13.6, 2), (12.4, 3.8), (9.5, 3.2)], 32, M=T(X + 2, 0, 252) @ RY(90), closed=True, mat="Brass")                       # a round eye in the gable
    k.lathe([(0, 2.6), (7, 2.4), (10, 1.2), (10, -2)][::-1], 24, M=T(X + 3, 0, 252) @ RY(90), mat="Amber", sh=0.6)
    h.k.sweep([(-152, 0, 311), (154, 0, 311)], 5.0, 10, mat="Rust")
    # Stovepipe with an elbow and a hat
    h.tube([tuple(q) for q in curve([(-60, 46, 262), (-60, 46, 300), (-60, 46, 332)], 20)], 7.5, 22, "Rust", 0.05, 8.0)
    k.lathe([(15, 0), (13, 2.6), (0, 9)], 26, (-60, 46, 336), mat="Rust")
    for z in (284, 312):
        k.torus(7.9, 1.0, (-60, 46, z), 26, 8, mat="Rust")
    # Step, mat, knobs in a row, the lamp and the ribbon
    h.plank((34, 86, 9), T(X + 27, 0, 4.5), "Wood", 3.0, 1.2, 0.4, 0.3, 7, 1.0, 0.9, along=1)
    h.fold(lambda u, v: (X + 12 + 28 * u, (v - 0.5) * 62, 10.6 + 0.4 * np.sin(v * 40)), 14, 40, "Cork", 1.4, 0.9)
    for i in range(7):
        y = -34 + i * 11.3
        mat = ("Brass", "Shell", "Steel", "Brass", "Bone", "Brass", "Rust")[i]
        k.lathe([(3.0, 0), (1.6, 1.4), (1.5, 3.6), (3.6, 5.6), (3.8, 7.8), (2.0, 9.6), (0, 10)], 16, M=T(X + 7, y, 214) @ RY(90), mat=mat)
    k.sweep(curve([(X, 62, 232), (X + 18, 62, 238), (X + 26, 62, 232), (X + 26, 62, 228)], 18), 1.4, 8, mat="Rust")
    lamp(h, (X + 26, 62, 229), True, 1.15)
    bow(h, T(X + 9, -40, 176), 1.4)
    return h


# ---------------------------------------------------------------- Isolt

def boat(L, B, D, sheer=16.0, transom=0.0):
    """Half beam, keel height and rail height over t = -1..1. transom: how wide the stern at t = -1 stays."""
    beam = lambda t: B * np.maximum(1 - np.abs(t) ** 2.5, 0) ** 0.8 * np.where(t < 0, 1, 1) + transom * B * sm(-0.35, -1.0, t)
    rail = lambda t: D + sheer * t * t
    keel = lambda t: 13.0 * np.abs(t) ** 3.2 * (1 if not transom else np.where(t < 0, 0.4, 1.0))
    return beam, rail, keel


def hull(h, L, B, D, put, strakes=6, mat="PaintSlate", t0=-1.0, t1=1.0, top="DoorPaint", transom=0.0, nu=70, thick=2.4, inner=0.8):
    """Lapped planks. put(points) moves the boat from its own frame (x along, z up from the keel)."""
    beam, rail, keel = boat(L, B, D, transom=transom)

    def skin(t, q):                                           # q 0 at the keel .. 1 at the rail
        a = q * math.pi / 2 * 0.94
        y = beam(t) * np.sin(a) ** 0.80 * (1 + 0.03 * np.sin(q * 3))
        z = keel(t) + (rail(t) - keel(t)) * (1 - np.cos(a) ** 1.05) / (1 - math.cos(math.pi / 2 * 0.94) ** 1.05)
        return y, z
    for s in (-1, 1):
        for i in range(strakes):
            q0, q1 = i / strakes, (i + 1.18) / strakes

            def fn(u, v, s=s, q0=q0, q1=q1, i=i):
                t = t0 + (t1 - t0) * u
                y, z = skin(t, np.minimum(q0 + (q1 - q0) * v, 1.02))
                out = 1.7 * (1 - v) * 1.4 + 0.35 * pn(np.stack([u * 60, v * 5, 0 * u + i], -1).reshape(-1, 3), np.array([14, 1.2, 3.0]), i + 3).reshape(u.shape)
                P = np.stack([t * L / 2, s * (y + out * np.minimum(1, beam(t) / 12)), z - out * 0.5], 0)
                return put(P)
            m = top if i == strakes - 1 else mat
            chip = lambda u, v, i=i: GIVEN(sm(0.72, 1.02, 0.5 + 0.7 * pn(np.stack([(t0 + (t1 - t0) * u) * L / 2, v * 14, 0 * u + i * 7], -1).reshape(-1, 3), np.array([17, 6, 5]), i + 2).reshape(u.shape) + 0.5 * pn(np.stack([(t0 + (t1 - t0) * u) * L / 2, v * 14, 0 * u + i * 7 + 3], -1).reshape(-1, 3), np.array([7, 3, 5]), i + 5).reshape(u.shape) + 0.28 * (np.abs(v - 0.5) > 0.42)))
            h.fold(fn, nu, 10, m, thick, lambda u, v: 0.90 + 0.10 * v, lambda u, v: 0.4 * (1 - v) * (i < 3), chip)
        rim = [tuple(put(np.array([t * L / 2, s * (skin(np.array(t), 1.0)[0] + 1.2), skin(np.array(t), 1.0)[1] + 0.8], float)[:, None])[:, 0]) for t in np.linspace(t0, t1, 40)]
        h.tube(rim, 3.0, 10, "Wood", 0.08, 8.0)
    line = [tuple(put(np.array([t * L / 2, 0.0, float(keel(np.array(t))) - 2.0])[:, None])[:, 0]) for t in np.linspace(t0, t1, 40)]
    h.tube(line, 3.4, 10, "Wood", 0.08, 8.0)
    return skin, beam, rail, keel


def SM_Home_Isolt():
    """She does not sleep on anything that is nailed down: a skiff between two posts, slung where the wind can move it."""
    h = Thing("SM_Home_Isolt", "PaintSlate", True)
    k = h.k
    LOW = 104.0
    # The boat lies along Y; put(): own frame -> home
    tip = math.radians(5)

    def put(P):
        x, y, z = P[0], P[1], P[2]
        return np.stack([y * math.cos(tip) + (z - 40) * math.sin(tip), x, (z - 40) * math.cos(tip) - y * math.sin(tip) + 40 + LOW], 0)
    skin, beam, rail, keel = hull(h, 330, 62, 58, put, 6, "PaintSlate", top="DoorPaint", nu=100)
    for t in np.linspace(-0.78, 0.78, 11):                    # ribs
        pts = []
        for q in np.linspace(-1, 1, 15):
            y, z = skin(np.array(t), abs(q))
            pts.append(tuple(put(np.array([t * 165, math.copysign(max(float(y) - 2.6, 0), q), float(z) + 1.6])[:, None])[:, 0]))
        h.tube(pts, 1.8, 8, "Wood", 0.05, 5.0, drop=True)
    for t, w in ((-0.62, 16), (0.60, 18)):                    # thwarts
        b = float(beam(np.array(t))) * 0.93
        h.plank((w, 2 * b, 4), T(*put(np.array([t * 165, 0, 46.0])[:, None])[:, 0]), "Wood", 2.6, 0.9, 0.3, 0.2, t * 9, 0.8, 0.95, along=0)
    # Bed: a mattress, a pillow, a blanket that hangs over the rail
    m = Clay((-52, -86, 122), (52, 86, 166), 1.1)
    m.add(block((0, 0, 138), (38, 74, 9), None, 7)).push(lambda x, y, z: 1.3 * K.noise(x, y, z, 15, 3) + 0.8 * np.cos(x * 0.25) * np.cos(y * 0.25))
    h.sculpt(m, "Linen", 0.92, 0.1, 0.4)
    m = Clay((-34, 40, 138), (34, 84, 166), 0.9)
    m.add(block((0, 60, 152), (24, 12, 6), (8, 0, 0), 6)).push(lambda x, y, z: 0.9 * K.noise(x, y, z, 9, 5))
    h.sculpt(m, "Ribbon", 0.95, -1.0, lambda p: GIVEN(sm(0.44, 0.56, 0.5 + 0.5 * np.sin(p[:, 0] * 0.7))))

    def blanket(u, v):
        s = -46 + 150 * u
        x = np.where(s < 60, s, 60 + 7 * (1 - np.exp(-(s - 60) / 9.0)))
        z = np.where(s < 34, 151.0, np.where(s < 60, 151 + 16 * sm(34, 60, s), 167 - (s - 60) * 0.98))
        y = -62 + 92 * v + 4 * np.sin(u * 5)
        return (x + 1.6 * np.sin(v * 22) * u, y, z + 1.6 * np.sin(y * 0.22 + s * 0.1) * (s < 50) + 1.0)
    h.fold(blanket, 60, 44, "Cloth", 1.4, lambda u, v: 0.88 + 0.12 * np.sin(v * 22), 0.0, 0.8)
    # Posts with feet and struts, and a beam
    for s in (-1, 1):
        h.tube([(0, s * 186, -4), (1.5, s * 187, 120), (0, s * 185, 332)], [10.5, 9.5, 8.0], 20, "Wood", 0.07, 14.0, cover=0.15)
        for sx in (-1, 1):
            h.tube([(sx * 62, s * 188, 2), (sx * 30, s * 187, 62), (sx * 6, s * 186, 118)], [6.0, 5.6, 5.0], 14, "Wood", 0.07, 12.0)
        h.stone((-26, s * 187 - 24, -4), (26, s * 187 + 24, 12), 3.6, 4, 1.2, 1.2, skip=("-z",), seed=3 + s, mat="Slate", cover=0.2)
        for z in (112, 298, 322):
            for i in range(5):
                k.torus(10.6 if z < 200 else 9.6, 1.3, (0.6, s * 186, z + 2.4 * i), 24, 7, mat="Linen")
        end = put(np.array([s * 163.0, 0, float(rail(np.array(0.98))) - 5])[:, None])[:, 0]
        h.rope([tuple(end), tuple(end + A3(0, s * 7, 60)), (0, s * 178, 296)], 1.9, "Linen", 8)
        for sx in (-1, 1):
            q = put(np.array([s * 0.55 * 165, sx * float(beam(np.array(0.55))) * 1.0, float(rail(np.array(0.55)))])[:, None])[:, 0]
            h.rope([tuple(q), tuple((q + A3(0, s * 170, 304)) / 2 + A3(0, 0, -3)), (0, s * 172, 304)], 1.4, "Linen", 8)
    h.tube([(0, -206, 330), (0, 0, 326), (0, 206, 331)], [6.4, 7.2, 6.4], 18, "Wood", 0.06, 14.0, cover=0.1)

    # An awning over the beam: an old sail, with one patch and a striped hem
    def awning(u, v):
        s = -1 + 1.46 * u
        y = -170 + 340 * v
        sag = 9 * np.sin(v * math.pi * 3) ** 2 * np.abs(s) + 10 * np.sin(v * math.pi) * (1 - np.abs(s)) * 0.3
        x = s * 104
        return (x + 1.5 * np.sin(y * 0.11 + s * 3), y * (1 - 0.05 * np.abs(s)), 333 - np.sqrt((s * 62) ** 2 + 30) + 5 - sag * 0.6 - 4 * np.sin(np.abs(s) * math.pi))
    h.fold(awning, 56, 90, "Linen", 1.1, lambda u, v: 0.92 + 0.08 * np.sin(v * 38), lambda u, v: 0.45 * sm(0.15, 0.6, pn(np.stack([u * 200, v * 340, 0 * u], -1).reshape(-1, 3), 46, 3).reshape(u.shape)), 0.5)
    for s in (-1, 1):
        def hem(u, v, s=s):
            top = awning(np.full_like(u, 0.5 + 0.5 * s), v)
            drop = (15 + 4 * np.abs(np.sin(v * math.pi * 11))) * u
            return (top[0] + s * (0.8 + 2.4 * u * np.sin(v * 60)), top[1], top[2] - drop)
        h.fold(hem, 7, 110, "Ribbon", 0.9, 0.95, -1.0, BAND(68))
        if s > 0:
            roll = [tuple(float(q) for q in awning(np.array(1.0), np.array(v))) for v in np.linspace(0.0, 1.0, 30)]
            h.tube([(x + 1, y, z + 1.5) for x, y, z in roll], 5.4, 16, "Linen", 0.14, 7.0, shade=0.95)
            for v in range(3, 30, 6):
                k.torus(5.9, 0.9, (0, 0, 0), 18, 7, M=T(roll[v][0] + 1, roll[v][1], roll[v][2] + 1.5) @ RX(90), mat="Linen")
            for v in (0, 29):
                h.rope([roll[v], (roll[v][0] * 0.55, math.copysign(180, roll[v][1]), 262), (8, math.copysign(186, roll[v][1]), 232)], 1.1, "Linen", 7)
            continue
        for v in (0.02, 0.98):                                # guys to the ground
            c = [float(q) for q in awning(np.array(0.0), np.array(v))]
            h.rope([tuple(c), (s * 112, c[1] * 1.12, 130), (s * 116, c[1] * 1.18, 4)], 1.1, "Linen", 7)
            k.lathe([(0, 0), (2.6, 4), (3.0, 16), (0, 18)], 10, (s * 116, c[1] * 1.18, -4), mat="Wood")
    # Rope ladder at the front
    for s in (-1, 1):
        h.rope([(66, -98 + s * 15, 164), (74, -98 + s * 15, 150), (76, -98 + s * 15.5, 80), (80, -98 + s * 16, 6)], 1.5, "Linen", 8)
    for i in range(6):
        z = 18 + i * 25
        h.tube([(79.5 - 0.02 * z, -118, z), (79.5 - 0.02 * z, -78, z + 1.0)], 2.3, 12, "Wood", 0.06, 6.0)
    # Harpoons in a rack at the right-hand post, floats, a lamp
    for i, y in enumerate((150, 160, 171)):
        a, b = A3(26 + 3 * i, y, 0), A3(14, y + 3, 232 - 9 * i)
        up = (b - a) / np.linalg.norm(b - a)
        h.tube([tuple(a), tuple(b)], 1.7, 10, "Wood", 0.05, 8.0)
        k.lathe([(1.9, -12), (1.4, 0), (1.0, 18), (2.4, 20), (0, 34)], 10, M=kc.aim(Vector(tuple(up)), tuple(b)), mat="Steel")
        q = tuple(a + (b - a) * 0.80)
        k.lathe([(1.6, -7), (4.6, -4), (5.0, 0), (4.6, 4), (1.6, 7)], 16, M=kc.aim(Vector(tuple(up)), q), mat="Cork")
    h.plank((7, 46, 9), T(16, 162, 150), "Wood", 2.6, 1.0, 0.3, 0.2, 5, 1.0, 0.9, along=1)
    for i, (y, r) in enumerate(((-150, 9), (-138, 7), (-160, 6.5))):
        z = 250 - 15 * i
        k.ball(2 * r, (16, y, z), 22, 14, mat="Teal", sh=0.55)
        for t in ((0, 0), (90, 0), (0, 90)):
            k.torus(r + 0.2, 0.6, (0, 0, 0), 24, 6, M=T(16, y, z) @ RX(t[0]) @ RY(t[1]), mat="Linen")
        h.rope([(8, y, 324), (15, y, 290), (16, y, z + r)], 0.8, "Linen", 6)
    k.sweep(curve([(0, 128, 318), (44, 128, 309), (64, 128, 296), (66, 128, 288)], 18), 1.5, 8, mat="Rust")
    lamp(h, (66, 128, 286), True, 1.3)
    # Under it: a crate as a table with a coil of line, boots
    for i in range(4):
        h.plank((44, 10.4, 3.6), T(-6, -16.5 + 11 * i, 40), "Wood", 2.6, 0.8, 0.3, 0.2, 30 + i, 1.0, 0.92, along=0)
    for sx in (-1, 1):
        for z in (8, 21, 33):
            h.plank((3, 44, 10), T(-6 + sx * 20, 0, z), "Wood", 2.6, 0.8, 0.3, 0.2, 40 + z + sx, 1.0, 0.86, along=1)
    for s in (-1, 1):
        for z in (8, 21, 33):
            h.plank((42, 3, 10), T(-6, s * 20.5, z), "Wood", 2.6, 0.8, 0.3, 0.2, 50 + z + s, 1.0, 0.86, along=0)
    for i in range(4):
        h.rope([(-6 + (12.6 - 0.8 * i) * math.cos(a), (12.6 - 0.8 * i) * math.sin(a), 43.6 + 2.6 * i) for a in np.linspace(0, TAU, 30)], 1.5, "Linen", 7)
    for y in (52, 68):
        b = Clay((14, y - 8, -1), (52, y + 8, 44), 0.7)
        b.add(cone((24, y, 8), (22, y, 40), 5.6, 7.0)).add(cone((25, y, 5), (42, y, 4.4), 5.2, 5.6, ((0, 0, 1), 0.85)), 3).cut(cone((22.4, y, 26), (22, y, 44), 4.4, 5.8), 0.4)
        b.both(lambda x, yy, z: 0.4 - z)
        h.sculpt(b, "Leather", 0.95)
    return h


# ---------------------------------------------------------------- Corvin

def SM_Home_Corvin():
    """The lamp room of a lighthouse that nobody needs any more. He keeps the lamp out and the kettle on."""
    h = Thing("SM_Home_Corvin", "Slate", True)
    k = h.k
    R = 112.0
    N = 8
    # A drum of eight stones a course, three courses; steps in front
    rng = np.random.default_rng(6)
    for c in range(3):
        r = R + 11 - 4 * c
        for i in range(12):
            a = TAU * (i + 0.5 * (c % 2)) / 12
            w = 2 * r * math.tan(math.pi / 12) - 1.0
            h.stone((r - 24, -w / 2, 0), (r + rng.uniform(-1.5, 1.5), w / 2, 21.2), 3.8, 3.4, 1.0, 1.0, skip=("-x",), seed=c * 13 + i + 1.3, mat="Slate", M=RZ(math.degrees(a)) @ T(0, 0, c * 22.0 - (3 if c == 0 else 0)), cover=0.35 if c == 0 else 0.12, shade=0.90 + 0.10 * rng.random())
    k.lathe([(0, 62), (R - 6, 62), (R - 6, 66), (0, 66)], 48, mat="Slate")
    for i in range(3):
        h.stone((R - 8, -34, -3), (R + 50 - 15 * i, 34, 20.5 * (i + 1)), 3.8, 3.4, 1.0, 1.2, skip=("-z", "-x"), seed=71 + i, mat="Slate", cover=0.15)
    k.lathe([(R - 10, 65), (R + 4, 65), (R + 5, 68), (R + 1, 71), (R - 10, 71)], 64, closed=True, mat="Brass")
    # Mullions, sills and the panes between; the one ahead is the open door
    r, z0, z1 = R - 4, 70.0, 262.0
    P = lambda a, z, rr=r: (rr * math.cos(a), rr * math.sin(a), z)
    for i in range(N):
        a0, a1 = TAU * (i - 0.5) / N, TAU * (i + 0.5) / N
        k.box((7, 7, z1 - z0), (r, 0, (z0 + z1) / 2), c=1.2, M=RZ(math.degrees(a0)), mat="Brass")
        face = RZ(math.degrees((a0 + a1) / 2)) @ T(r * math.cos(math.pi / N), 0, 0)
        w = 2 * r * math.sin(math.pi / N) - 7
        for z in (z0 + 2, z1 - 2):
            k.box((8, w + 6, 6), (0, 0, z), c=1.0, M=face, mat="Brass")
        if i == 0:                                            # the door frame, and the door swung open at the side
            D = face @ T(0, w / 2, 0) @ RZ(62)
            for y, z, sy, sz in ((-w + 3, 164, 5, 180), (-3, 164, 5, 180), (-w / 2, 76, w, 6), (-w / 2, 252, w, 6), (-w / 2, 150, w, 4)):
                k.box((4, sy, sz), (0, y, z), c=0.8, M=D, mat="Brass")
            k.box((1, w - 8, 98), (0, -w / 2, 202), M=D, mat="Eye")
            h.plank((3, w - 8, 70), D @ T(0, -w / 2, 113), "DoorPaint", 2.8, 0.8, 0.3, 0.2, 3, 0.4, 1.0, along=2, chips=0.34)
            k.ball(6.0, (3.5, -w + 5, 150), 14, 10, M=D, mat="Brass")
            continue
        for z in (134, 198):
            k.box((4.4, w, 3.4), (0, 0, z), c=0.7, M=face, mat="Brass")
        k.box((4.4, 3.4, z1 - z0), (0, 0, (z0 + z1) / 2), c=0.7, M=face, mat="Brass")
        cells = [(s, z) for z in ((74, 132), (136, 196), (200, 258)) for s in (-1, 1)]
        for j, (s, z) in enumerate(cells):
            code = (i * 7 + j * 5) % 11
            mid, tall, wide = (z[0] + z[1]) / 2, z[1] - z[0], w / 2 - 2
            if code == 0:                                     # boarded up
                for q in (-1, 0, 1):
                    h.plank((3, wide + 7, tall / 3 - 1), face @ T(3.2, s * w / 4, mid + q * tall / 3) @ RX(rng.uniform(-4, 4)), "Wood", 2.8, 0.8, 0.3, 0.2, i + j + q, 1.0, 0.92, along=1)
            elif code == 3 or code == 8:                      # linen instead of glass, glowing a little from the hearth
                h.fold(lambda u, v, s=s, mid=mid, tall=tall, wide=wide, face=face: np.moveaxis(np.stack(np.broadcast_arrays(1.2 * np.sin(u * 8 + v * 3), s * w / 4 + (u - 0.5) * wide, mid + (v - 0.5) * tall), -1) @ np.array(face)[:3, :3].T + np.array(face)[:3, 3], -1, 0),
                       12, 14, "Linen", 0.6, 0.9, 0.2, 0.3)
            else:
                k.box((0.8, wide, tall), (0, s * w / 4, mid), M=face, mat="Amber" if (code in (1, 6) and z[0] < 190) else "Eye", sh=0.55)
    # Roof: a copper dome gone green, with ribs, a gutter, a ball vent and no light
    dome = lambda q: (R + 13) * np.cos(q * math.pi / 2) ** 0.72 + 9
    zt = lambda q: 272 + 82 * np.sin(q * math.pi / 2)
    k.lathe([(R - 6, 262), (R + 12, 264), (R + 18, 269), (R + 18, 274), (R + 13, 276), (R - 6, 272)], 64, closed=True, mat="Brass")
    seg, rows = 240, 60
    A, Qq = np.meshgrid(np.arange(seg) / seg * TAU, np.linspace(0, 0.97, rows + 1), indexing="ij")
    rr = dome(Qq) + 0.8 * pn(np.stack([np.cos(A) * 60, np.sin(A) * 60, Qq * 70], -1).reshape(-1, 3), 24, 4).reshape(A.shape)
    V = np.stack([rr * np.cos(A), rr * np.sin(A), zt(Qq)], -1).reshape(-1, 3)
    i, j = np.meshgrid(np.arange(seg), np.arange(rows), indexing="ij")
    q4 = np.stack([i * (rows + 1) + j, ((i + 1) % seg) * (rows + 1) + j, ((i + 1) % seg) * (rows + 1) + j + 1, i * (rows + 1) + j + 1], -1).reshape(-1, 4)
    h.add(V, q4, "PaintSlate", 0.0, 0.95, 0.35 * sm(0.0, 0.5, pn(V, 30, 7)), GIVEN(0.45 * sm(0.2, 0.7, pn(V * A3(1, 1, 0.3), 11, 9))))
    for i in range(16):
        a = TAU * i / 16
        k.sweep([(float(dome(q)) * math.cos(a) * 1.006, float(dome(q)) * math.sin(a) * 1.006, float(zt(q)) + 0.6) for q in np.linspace(0, 0.96, 14)], 1.7, 8, mat="Brass")
    k.lathe([(27, 349), (27, 353), (18, 355.5), (11, 358), (9, 366), (14, 369), (20, 378), (20.5, 385), (15, 395), (6, 400), (3, 404), (2, 418), (0, 420)], 40, mat="Brass")
    for i in range(8):
        a = TAU * i / 8
        k.ball((3.4, 3.4, 6), (10.0 * math.cos(a), 10.0 * math.sin(a), 362), 8, 6, mat="Eye")
    # Inside, seen through the door: the great lens, dark, with a cloth over it
    k.lathe([(0, 66), (26, 66), (27, 72), (14, 78), (12, 108), (24, 114), (26, 118), (0, 118)], 32, (-14, 0, 0), mat="Brass")
    k.lathe([(0, 118), (20, 119)] + [(24 + 10 * math.sin(t * math.pi) + (1.6 if n % 2 else 0), 119 + 80 * t) for n, t in enumerate(np.linspace(0, 1, 19))] + [(18, 200), (0, 201)], 32, (-14, 0, 0), mat="Eye")
    h.fold(lambda u, v: (-14 + (4 + 36 * np.minimum(v * 1.4, 1) ** 0.6 + 2.2 * np.sin(u * TAU * 9) * v) * np.cos(u * TAU), (4 + 36 * np.minimum(v * 1.4, 1) ** 0.6 + 2.2 * np.sin(u * TAU * 9) * v) * np.sin(u * TAU), 206 - 58 * v ** 1.7 - 4 * np.sin(u * 7) * v), 90, 22, "Linen", 0.9, 0.95, 0.1, 0.5)
    # The tea table beside the steps
    tx, ty = 142.0, 88.0
    k.lathe([(0, 56), (27, 56), (29, 57.5), (29, 60), (27, 61), (0, 61)], 44, (tx, ty, 0), mat="Wood")
    k.lathe([(0, 4), (5, 4), (4, 12), (3, 26), (5, 34), (3.4, 48), (7, 56)], 20, (tx, ty, 0), mat="Wood")
    for i in range(3):
        a = TAU * i / 3 + 0.5
        k.sweep(curve([(tx + 3 * math.cos(a), ty + 3 * math.sin(a), 14), (tx + 14 * math.cos(a), ty + 14 * math.sin(a), 9), (tx + 21 * math.cos(a), ty + 21 * math.sin(a), 1.6)], 12), [2.4, 2.0, 2.6], 10, mat="Wood")
    h.fold(lambda u, v: (tx + (3 + 26 * v) * np.cos(u * TAU) + 0.0, ty + (3 + 26 * v) * np.sin(u * TAU), 61.8 - 9 * sm(0.86, 1.0, v) * (0.8 + 0.5 * np.sin(u * TAU * 6))), 72, 14, "Ribbon", 0.5, 0.95, -1.0, BAND(30))
    pot = Clay((tx - 24, ty - 16, 60), (tx + 24, ty + 16, 92), 0.55)
    pot.add(egg((tx, ty, 71.5), (10.5, 10.5, 9.5))).add(turned([(7.5, 62), (6.0, 64)], (tx, ty, 0)), 1).add(egg((tx, ty, 81), (6, 6, 2.0)), 1.0).add(egg((tx, ty, 84.6), (2, 2, 2)), 0.6)
    pot.add(path([(tx + 8, ty, 68), (tx + 15, ty, 72), (tx + 19, ty, 80)], [3.0, 2.2, 1.4]), 1.5).add(path([(tx - 9, ty, 77), (tx - 17, ty, 78), (tx - 18, ty, 70), (tx - 10, ty, 66)], [1.2] * 4), 0.8)
    h.sculpt(pot, "Shell", 1.0, 0.0, 0.6)
    for x, y in ((tx + 13, ty - 15), (tx - 8, ty - 18), (tx - 12, ty + 16)):
        k.lathe([(0, 61.8), (6.4, 61.8), (7.4, 63), (0, 62.8)], 24, (x, y, 0), mat="Shell")
        k.lathe([(0, 63.4), (2.8, 63.4), (4.4, 67), (4.7, 70.2), (4.2, 70.2), (3.8, 67), (0, 66.4)], 24, (x, y, 0), mat="Shell")
        k.torus(1.7, 0.5, (0, 0, 0), 14, 6, M=T(x, y + 5.6, 67) @ RY(90), mat="Shell")
    # Two stools that do not match
    for x, y, tall, m in ((tx - 4, ty + 52, 40, "Wood"), (tx + 48, ty + 4, 36, "PaintPale")):
        k.lathe([(0, tall), (15, tall), (16.4, tall + 1.6), (15.6, tall + 4), (0, tall + 4.6)], 32, (x, y, 0), mat=m)
        for i in range(3):
            a = TAU * i / 3 + x
            h.tube([(x + 9 * math.cos(a), y + 9 * math.sin(a), tall + 1), (x + 14 * math.cos(a), y + 14 * math.sin(a), 0)], [2.2, 1.8], 10, m, 0.05, 6.0, wear=GIVEN(0.2))
    # Candles that have been put out, along the ledge, and a lamp by the door, small
    for i, a in enumerate((0.55, 0.66, 0.78, 0.86, -0.56, -0.70, -0.80)):
        x, y, tall = (R + 1) * math.cos(a), (R + 1) * math.sin(a), 8 + 5 * (i * 5 % 4)
        k.lathe([(4.6, 71), (3.4, 72.4), (2.6, 74), (2.4, 71 + tall), (1.0, 70 + tall), (0, 70 + tall)], 14, (x, y, 0), mat="Bone")
        k.sweep([(x, y, 70 + tall), (x + 0.6, y, 73 + tall)], 0.4, 6, mat="Eye")
    k.sweep(curve([(R + 2, -52, 236), (R + 22, -54, 244), (R + 28, -55, 236)], 14), 1.3, 8, mat="Brass")
    lamp(h, (R + 28, -55, 234), True, 0.95)
    bow(h, T(R + 9, -45, 206) @ RZ(-20), 1.35)
    return h


# ---------------------------------------------------------------- Biscuit

def SM_Home_Biscuit():
    """The front half of a dinghy, keel up, on straw. The boot is Corvin's."""
    h = Thing("SM_Home_Biscuit", "PaintPale", True)
    k = h.k
    L, B, D = 264.0, 62.0, 66.0
    HIGH = 112.0

    def put(P):                                               # turned over: the bow at the back, the cut end ahead
        x, y, z = P
        return np.stack([46 - x + 0 * z, y * 1.0, HIGH - z * 1.55 + 2.0 * np.sin(x * 0.02)], 0)
    skin, beam, rail, keel = hull(h, L, B, D, put, 7, "PaintPale", 0.0, 1.0, "DoorPaint", nu=84, thick=3.0)
    for t in (0.02, 0.24, 0.46, 0.66):
        pts = []
        for q in np.linspace(-1, 1, 19):
            y, z = skin(np.array(t), abs(q))
            pts.append(tuple(put(np.array([t * L / 2, math.copysign(max(float(y) - 3.4, 0), q), float(z) + 2.0])[:, None])[:, 0]))
        h.tube(pts, 2.6 if t > 0.1 else 3.4, 9, "Wood", 0.06, 6.0)
    # Sawn end: rough boards to left and right of the way in, and his name over it
    h.plank((5, 74, 19), T(50, 0, 99) @ RX(-3), "DoorPaint", 2.2, 1.2, 0.35, 0.3, 4, 1.0, 1.0, along=1, chips=0.36)
    for s in (-1, 1):
        h.plank((4.5, 14, 74), T(48.5, s * 49, 36) @ RX(s * 4), "Wood", 2.2, 1.0, 0.35, 0.3, 8 + s, 1.0, 0.92, along=2)
        k.ball((2, 3, 3), (53, s * 31, 99 + s * 1.6), 10, 6, mat="Rust")
    paw = lambda y, z, s: [k.lathe([(r * s * 1.05, -2.0), (r * s * 1.05, 1.2), (r * s * 0.8, 2.2), (0, 2.6)], 12, M=T(52.8, y + dy * s, z + dz * s) @ RY(90) @ SC(1.0, 1.15, 1), mat="PaintPale") for dy, dz, r in ((0, -1.2, 3.2), (-3.8, 2.0, 1.5), (-1.4, 4.2, 1.6), (1.4, 4.2, 1.6), (3.8, 2.0, 1.5))]
    for y in (-19, 0, 19):
        paw(y, 98.5 + 0.05 * y, 1.0)
    # Stones under the rail, straw, a blanket that was striped once
    ground_stones(h, [(30, 66, 30, 22, 10, 12), (-6, 63, 26, 20, 12, -8), (-40, 50, 30, 20, 11, -28), (-72, 28, 24, 22, 10, -46), (30, -66, 30, 22, 11, -9), (-8, -62, 27, 20, 10, 6), (-42, -49, 28, 20, 12, 30), (-74, -26, 24, 22, 11, 50), (-86, 0, 20, 26, 12, 0)])
    m = Clay((-74, -56, -6), (76, 56, 20), 1.5)
    m.add(egg((0, 0, -2), (66, 47, 13))).push(lambda x, y, z: 1.8 * K.noise(x, y, z, 12, 3) - 3.4 * np.exp(-((x - 8) ** 2 + y ** 2) / 900.0))
    h.sculpt(m, "Cork", 0.95, 0.1, 0.2, tris=6000)
    straw(h, (4, 0, 5), (74, 52, 1), 1700, 7.0, light=70, bare=lambda x, y: -34 < x < 72 and abs(y) < 33)

    def rug(u, v):
        x, y = -26 + 92 * u, (v - 0.5) * 60 * (1 - 0.15 * u)
        return (x + 3 * np.sin(v * 7), y + 4 * np.sin(u * 5), 14.0 - 11.5 * sm(0.55, 1.0, u) + 1.9 * np.sin(u * 13 + v * 5) * (0.4 + 0.6 * np.sin(v * 9) ** 2))
    h.fold(rug, 60, 44, "Ribbon", 1.6, lambda u, v: 0.86 + 0.1 * np.sin(u * 13 + v * 5), -1.0, BANDU(34))
    # The stolen boot, chewed, a bone, a bowl
    b = Clay((56, 14, -1), (100, 48, 36), 0.6)
    b.add(cone((66, 28, 8), (63, 26, 30), 5.6, 7.6)).add(cone((67, 28.5, 5.4), (84, 34, 4.8), 5.4, 6.0, ((0, 0, 1), 0.85)), 3).cut(cone((64, 26.6, 18), (62.8, 25.8, 34), 4.6, 6.4), 0.4)
    b.both(lambda x, y, z: 0.2 - z)
    b.cut(egg((56, 24, 31), (6, 5, 5)), 0.8).cut(egg((70, 22, 30), (4, 4, 5)), 0.8).cut(egg((91, 37, 9), (3.4, 4, 3)), 0.6)
    b.push(lambda x, y, z: 0.35 * K.noise(x, y, z, 5, 4))
    h.sculpt(b, "Leather", 0.95, 0.1, 1.0)
    b = Clay((58, -52, -1), (96, -20, 9), 0.5)
    b.add(cone((66, -42, 3.4), (86, -32, 3.4), 2.3, 2.3))
    for x, y in ((64.6, -44.6), (63.4, -40.4), (88.2, -33.4), (86.8, -29.4)):
        b.add(egg((x, y, 3.4), (3.4, 3.2, 3.0)), 1.6)
    h.sculpt(b, "Bone", 1.0, 0.2, 1.0)
    k.lathe([(0, 1), (11, 0.4), (12.6, 1.6), (14, 9.6), (13.2, 10.4), (12.4, 9.6), (11, 3), (0, 2.6)], 40, (74, -8 - 58, 0), mat="PaintSlate")
    k.lathe([(12.2, 3.4), (12.2, 6.2), (11, 6.8), (0, 6.8)], 30, (74, -66, 0), mat="Eye")
    bow(h, T(54, 40, 96) @ RZ(6), 1.2)
    return h


# ---------------------------------------------------------------- Old Nan

def SM_Home_Nan():
    """A copper bath let into the quay, warm from somewhere, under a roof of driftwood; round it everything that people have lost."""
    h = Thing("SM_Home_Nan", "Slate", True)
    k = h.k
    # The bath: long axis along Y, one high end
    A, Bb = 88.0, 60.0                                         # half axes at the rim
    ring = lambda z: np.interp(z, (0, 10, 34, 40), (0.80, 0.88, 0.99, 1.0))
    high = lambda a: 34 + 12 * sm(0.3, 1.0, np.sin(a))
    seg = 96
    ang = np.arange(seg) / seg * TAU
    rows = [(-6 + (6 + high(ang)) * q, ring(40 * q) + 0.0) for q in np.linspace(0, 1, 12)] + [(high(ang) + 2.2, 1.02)]
    inner = [((-2 + (2 + high(ang)) * q), ring(40 * q) - 0.035) for q in np.linspace(1, 0.25, 8)]
    V = np.concatenate([np.stack([Bb * s * np.cos(ang) * np.ones(seg), A * s * np.sin(ang) * np.ones(seg), z * np.ones(seg)], 1) for z, s in rows + inner])
    n = len(rows) + len(inner)
    i, j = np.meshgrid(np.arange(n - 1), np.arange(seg), indexing="ij")
    F = np.stack([i * seg + j, i * seg + (j + 1) % seg, (i + 1) * seg + (j + 1) % seg, (i + 1) * seg + j], -1).reshape(-1, 4)
    dents = pn(V, 26, 3)
    V[:, :2] *= (1 + 0.012 * dents)[:, None]
    h.add(V, F, "Rust", 0.0, 0.95, 0.5 * sm(0.1, 0.5, pn(V, 18, 6)) * (V[:, 2] < 24), 1.0)
    rim = [(Bb * 1.02 * math.cos(a), A * 1.02 * math.sin(a), float(high(np.array(a))) + 1.0) for a in ang]
    k.sweep(rim + rim[:1], 3.0, 12, mat="Brass")
    # Wet sand in it with a hollow of her size; weed over the rim
    m = Clay((-62, -90, 4), (62, 90, 36), 1.5)
    m.add((lambda x, y, z: (np.hypot(x / (Bb * 0.93), y / (A * 0.93)) - 1) * 55, A3(-60, -88, 2), A3(60, 88, 36)))
    m.both(lambda x, y, z: z - (24 - 11 * np.exp(-((x / 34) ** 2 + (y / 48) ** 2) ** 1.5) + 1.6 * K.noise(x, y, 0 * z, 14, 3)))
    m.both(lambda x, y, z: 6 - z)
    h.sculpt(m, "Silt", lambda p: 0.75 + 0.02 * (p[:, 2] - 14), 0.3, 0.5, tris=9000)
    for i in range(9):
        a = 0.9 + i * 0.62
        o = A3(math.cos(a), math.sin(a), 0)
        p = A3(Bb * 0.86 * o[0], A * 0.90 * o[1], 24)
        h.blade([tuple(p), tuple(p + o * 7 + A3(0, 0, 16 + 8 * (a > 5.0) + 6 * float(sm(0.3, 1.0, math.sin(a))))), tuple(p + o * 17 + A3(0, 0, 14)), tuple(p + o * 20 + A3(0, 0, -6)), tuple(p + o * 23 + A3(0, 0, -20))], [1.6, 3.4, 3.8, 2.8, 0.5], "Kelp", 5, 40, 0.30, 2.6, (-o[1], o[0], 0), 0.7, 1.0, i * 1.7)
    # Stones round it
    spots = []
    for i in range(17):
        a = TAU * i / 17 + 0.1
        if abs(math.atan2(math.sin(a), math.cos(a))) < 0.34:   # the way in
            continue
        spots.append((math.cos(a) * (Bb + 19), math.sin(a) * (A + 16), 26 + 6 * math.sin(i * 2.2), 30 + 5 * math.sin(i * 1.3), 17 + 7 * math.sin(i * 3.1), math.degrees(math.atan2(math.sin(a) / A, math.cos(a) / Bb)) + 6 * math.sin(i)))
    ground_stones(h, spots)
    h.stone((62, -30, -3), (104, 30, 13), 3.6, 4, 1.1, 1.0, skip=("-z",), seed=5.5, mat="Slate", cover=0.2)
    # Roof: three crooked posts, two beams, driftwood laid across, weed and one good plate on top
    posts = [((-74, -104, 0), (-70, -98, 100), (-76, -92, 150)), ((-78, 100, 0), (-72, 96, 104), (-74, 90, 156)), ((56, 112, 0), (54, 106, 90), (60, 98, 166)), ((58, -114, 0), (60, -106, 96), (56, -98, 160))]
    for i, p in enumerate(posts):
        h.tube([tuple(q) for q in curve(list(p), 30)], [6.4, 5.6, 5.0], 14, "Wood", 0.10, 10.0, seed=i + 1, shade=1.0)
    for y0, y1, x, z in ((-122, 118, 58, 163), (-118, 112, -75, 153)):
        h.tube([tuple(q) for q in curve([(x, y0, z - 3), (x + 3, 0, z + 4), (x - 2, y1, z + 1)], 30)], [4.6, 5.4, 4.4], 14, "Wood", 0.10, 11.0, seed=x)
    rng = np.random.default_rng(9)
    for i in range(17):
        y = -112 + i * 13.6 + rng.uniform(-2, 2)
        r = rng.uniform(3.6, 6.2)
        a, b = -98 + rng.uniform(-9, 9), 84 + rng.uniform(-8, 12)
        h.tube([tuple(q) for q in curve([(a, y + rng.uniform(-5, 5), 160), (-20, y + rng.uniform(-4, 4), 168 + rng.uniform(-2, 3)), (40, y + rng.uniform(-4, 4), 171), (b, y + rng.uniform(-5, 5), 173 + rng.uniform(-2, 3))], 26)], [r * 0.7, r, r * 0.95, r * 0.55], 13, "Wood", 0.12, 10.0, seed=i + 20, shade=0.9 + 0.1 * (i % 2), cover=0.25 * (i % 3 == 0))
    m = Clay((-88, -110, 162), (74, 110, 190), 1.6)
    for _ in range(64):
        x, y, r = rng.uniform(-74, 50), rng.uniform(-94, 92), rng.uniform(4, 14)
        m.add(egg((x, y, 171 + x * 0.03), (r, r * 1.1, 4.4)), 5)
    m.push(lambda x, y, z: 2.2 * K.noise(x, y, z, 7, 3) + 1.0 * K.noise(x, y, z, 3.4, 5))
    h.sculpt(m, "Moss", 1.0, 0.0, 0.5, tris=16000)
    # The hoard: spoons in a jar, a bell, a kettle, plates, bottles, a clock without hands, one left shoe buckle
    def bottle(x, y, z, s, mat, lean=0):
        k.lathe([(0, 0), (4.6, 0), (5.2, 1), (5.2, 13), (4.0, 16.6), (1.8, 18.6), (1.7, 23), (2.4, 23.4), (2.4, 25), (0, 25)], 20, M=T(x, y, z) @ RX(lean) @ SC(s), mat=mat, sh=0.6 if mat == "Teal" else 1.0)
    for x, y, s, mt in ((72, 74, 1.0, "Teal"), (84, 66, 0.8, "Eye"), (66, 86, 1.25, "Eye"), (90, 80, 0.65, "Teal"), (-94, 40, 1.1, "Teal")):
        bottle(x, y, 0, s, mt)
    bottle(96, 58, 4, 0.9, "Teal", 90)
    k.lathe([(0, 0)] + [q for i in range(6) for q in ((9.0, 0.2 + 2.1 * i), (13 + 0.5 * math.sin(i * 2.3), 1.5 + 2.1 * i), (13 + 0.5 * math.sin(i * 2.3), 2.1 + 2.1 * i))] + [(8, 11.6), (0, 11.4)], 32, (82, -72, 0), mat="Shell")      # plates
    k.lathe([(0, 12), (4.4, 12), (5.2, 19), (4.8, 19.4), (4.2, 14), (0, 13.6)], 20, (82, -72, 0), mat="Shell")
    k.lathe([(0, 0), (9, 0), (10, 2), (9.4, 17), (7.4, 20), (8, 21.6), (0, 21.6)], 26, (74, -96, 0), mat="Brass")                # jar of spoons
    for i in range(8):
        a, l = i * 0.8, 15 + 3 * math.sin(i * 2.1)
        o = A3(math.cos(a), math.sin(a), 0)
        q = A3(74, -96, 18) + o * 3
        e = q + o * 7 + A3(0, 0, l)
        k.sweep([tuple(q), tuple(e)], 0.75, 7, mat="Brass" if i % 2 else "Steel")
        k.ball((5.4, 5.4, 7.4), tuple(e + o * 1.0 + A3(0, 0, 2.6)), 12, 8, mat="Brass" if i % 2 else "Steel")
    kettle = Clay((84, -50, -1), (128, -14, 34), 0.6)
    kettle.add(egg((104, -34, 9.6), (13, 13, 10.4))).both(lambda x, y, z: 0.4 - z).add(egg((104, -34, 20), (6.4, 6.4, 2)), 1).add(egg((104, -34, 23), (1.9, 1.9, 1.9)), 0.5).add(path([(113, -31, 9), (120, -28, 13), (123, -27, 20)], [3.2, 2.3, 1.6]), 1.6)
    kettle.add(path([(95, -38, 18), (97, -37, 29), (104, -34, 32), (111, -31, 29), (113, -30, 18)], [1.1] * 5), 0.5)
    kettle.push(lambda x, y, z: 0.4 * K.noise(x, y, z, 8, 2))
    h.sculpt(kettle, "Rust", 1.0, 0.0, 1.0)
    k.lathe([(0, 0), (11, 0), (12, 1.4), (12, 5), (11, 6.4), (0, 6.4)], 36, M=T(92, 44, 11) @ RZ(24) @ RY(66), mat="Brass")             # a clock face
    k.lathe([(10.2, 5.0), (10.2, 7.4), (9.4, 8.0), (0, 8.2)], 30, M=T(92, 44, 11) @ RZ(24) @ RY(66), mat="PaintPale", sh=0.9)
    for i in range(12):
        a = TAU * i / 12
        k.box((1.9, 0.6, 0.3), (8.2 * math.cos(a), 8.2 * math.sin(a), 8.3), M=T(92, 44, 11) @ RZ(24) @ RY(66) @ T(8.2 * math.cos(a), 8.2 * math.sin(a), 8.3) @ RZ(math.degrees(a)) @ T(-8.2 * math.cos(a), -8.2 * math.sin(a), -8.3), mat="Eye")
    # A bell, things on strings under the eaves, the lamp, the ribbon
    for i, (y, mt) in enumerate(((-84, "Brass"), (-58, "Shell"), (-32, "Steel"), (30, "Shell"), (56, "Brass"))):
        z = 152 - 9 * (i % 3)
        h.rope([(64, y, 166), (66, y, 158), (66, y, z)], 0.6, "Linen", 6)
        if mt == "Shell":
            k.lathe([(0, 0), (3.6, -1.6), (5.6, -6), (5.0, -7.6), (0, -5.0)], 18, (66, y, z), mat="Shell")
        elif mt == "Steel":
            k.sweep([(66, y, z), (66, y, z - 15)], 0.8, 7, mat="Steel")
            k.ball((2.2, 5.4, 7.4), (66, y, z - 17), 12, 8, mat="Steel")
        else:
            k.lathe([(0, 0), (2.4, -0.6), (3.6, -4), (4.4, -9), (6.4, -11.6), (5.6, -12), (0, -9)], 22, (66, y, z), mat="Brass")
            k.ball(2.6, (66, y, z - 12.4), 10, 7, mat="Rust")
    lamp(h, (68, 0, 164), True, 1.0)
    bow(h, T(66, 98, 140), 1.3)
    return h


MAKERS = {f.__name__: f for f in (SM_Home_Wenna, SM_Home_Isolt, SM_Home_Corvin, SM_Home_Biscuit, SM_Home_Nan)}
LIGHT = dict(SM_Home_Wenna=7900, SM_Home_Isolt=7900, SM_Home_Corvin=7900, SM_Home_Biscuit=6500, SM_Home_Nan=7900)


def main():
    words = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ["all"]
    names = list(MAKERS) if words[0] == "all" else [w for w in words[0].split(",") if w in MAKERS]
    draft, looks = "draft" in words, next((w[5:] for w in words if w.startswith("look=")), "")
    kc.reset_scene()
    for n in names:
        t0 = time.time()
        try:
            h = MAKERS[n]()
        except Exception:
            print("Error in", n, traceback.format_exc()[-700:], flush=True)
            continue
        print("%s built in %.0f s" % (n, time.time() - t0), flush=True)
        if draft:
            h.sharp = 42.0
            rich, small = h.finish(6, clamp=False, reach=70.0), None
            print("MESH %s %d triangles" % (n, len(rich.data.polygons)), flush=True)
        else:
            rich, small = h.deliver(LIGHT[n], 2048, 16, 70.0, 3.0, 42.0)
            write_materials()
        if looks:
            for o, label in ((rich, "rich"), (small, "light")):
                if not o:
                    continue
                if label == "light":
                    painted(o, n)
                lo, hi = bounds_of([o])
                ground = bpy.data.meshes.new("floor")
                H.fill_mesh(ground, [(-1500, -1500, 0), (1500, -1500, 0), (1500, 1500, 0), (-1500, 1500, 0)], [np.array([[0, 1, 2, 3]])])
                ground.materials.append(H.preview("Slate"))
                g = bpy.data.objects.new("floor", ground)
                bpy.context.scene.collection.objects.link(g)
                mid = Vector(tuple((lo + hi) / 2))
                for view, yaw, pitch in (("front", 28, 14), ("game", 38, 52)) + ((("back", 212, 24),) if label == "rich" else ()):
                    shot_all([o, g], mid, os.path.join(looks, "%s_%s_%s.png" % (n, label, view)), yaw, pitch, 1.18 * float(max(hi - lo)), [], (640, 640), 20)
                bpy.data.objects.remove(g)
        for o in (rich, small):
            if o:
                bpy.data.objects.remove(o)
        print("GLOAM %s done in %.0f s" % (n, time.time() - t0), flush=True)


if __name__ == "__main__":
    main()
