"""Off-hands of the five classes. Drawn round their middle; X points away from the body (shields face +X), Z up."""
import math

import numpy as np

import kit_common as kc
import kit_hd_core as core
from art4b_weapons_kit import I4, RX, RY, RZ, SC, T, TAU, X_AXIS, Vector, Matrix, aim, curve, lerp, polar, raw, wob

FACE = X_AXIS @ RZ(180)                                       # XY plane of a disc -> the front of a shield: its +X is up, its Z looks away


def straps(k, wide=8.0, x=-5.0):
    """What the arm goes through."""
    for z in (-6, 6):
        k.sweep(curve([(x + 2.5, -wide, z), (x - 2.4, -wide * 0.6, z), (x - 3.6, 0, z), (x - 2.4, wide * 0.6, z), (x + 2.5, wide, z)], 14), 1.5, 8, flat=0.3, up=(0, 0, 1), mat="Leather")


# ---------------------------------------------------------------- Wizard

def pocket_orrery(k):
    trim = "Brass" if k.rich == 0 else k.T
    k.lathe([(0, -18), (8.4, -18), (9.0, -17), (8.2, -15), (4.0, -13.4), (2.0, -11), (1.5, -5), (2.4, -4), (0, -3)], 32, mat=trim)
    k.gear(7.4, 20, 1.2, hole=0.4, spokes=5, M=T(0, 0, -10), mat="Brass")
    k.gear(3.2, 9, 1.4, hole=0.4, spokes=0, M=T(9.6, 0, -10), mat="Steel")
    k.lathe([(0.8, -14), (0.8, -8.6), (0, -8.2)], 10, at=(9.6, 0, 0), mat="Steel")
    k.ball(8.4 if k.rich else 7, (0, 0, 2), 18, 12, mat="Amber" if k.rich == 0 else k.H, bump=lambda d: 1 + 0.05 * wob(d * 6, 2, 4))
    rings = [(14, 0, 0)] + ([(12, 62, 30)] if k.rich else []) + ([(17.5, -24, 10)] if k.rich == 2 else [])
    for r, tx, tz in rings:
        m = T(0, 0, 2) @ RZ(tz) @ RX(tx)
        k.lathe([(r - 0.9, -0.5), (r + 0.3, -0.7), (r + 0.6, 0), (r + 0.3, 0.7), (r - 0.9, 0.5)], 44, closed=True, M=m, mat=trim)
        k.ticks(r - 0.2, k.n(36, 12), (0.8, 0.2, 0.25), 0.75, long_every=3, M=m, mat="Slate", sh=0.4)
    k.sweep(curve([(0, 0, -9), (8, 0, -7), (14, 0, -3), (14, 0, 2)], 12), 0.7, 8, mat=trim)
    for i, (r, a, z, s, mat) in enumerate(((9.5, 40, 3, 2.6, "Slate"), (14, 200, 2, 3.8, "Shell"), (16.5, 310, 6, 2.6, "Ice"), (18, 110, -1, 3.2, "Starstone"))[: 3 + (k.rich > 0)]):
        p = Vector(polar(r, a, z))
        k.sweep([(0, 0, -6 + i), polar(r * 0.6, a, -5 + i), polar(r, a, z - 4), p], 0.34, 6, mat=trim)
        k.ball(s, p, 14, 9, mat=mat)
        if i == 1:
            k.lathe([(s * 0.7, -0.1), (s * 1.1, -0.12), (s * 1.1, 0.12), (s * 0.7, 0.1)], 26, closed=True, M=T(*p) @ RX(22), mat=trim if k.rich == 0 else k.H)
    if k.rich:
        k.crown(T(0, 0, -15.5), 7.6, 6, 5, 74, turn=180)
        k.crown(T(0, 0, 2) @ RX(90), 4.0, 8, 4.6, 90, "ray", turn=90)
    if k.rich == 2:
        k.halo(T(0, 0, 2) @ RX(14), 22, 70, t=0.9)
    k.light(0, 0, 2)
    k.tip(0, 0, 8)


def bottled_storm(k):
    trim = "Steel" if k.rich == 0 else k.T
    R = k.vary("jar", 11.5, 0.1)
    k.lathe([(0, -17.5), (R * 0.80, -17.5), (R * 0.92, -16.6), (R * 0.95, -14.6), (R * 0.8, -13.8)], 32, mat=trim)
    k.lathe([(R * 0.72, -14.4), (R * 0.95, -12), (R, -6), (R, 2), (R * 0.90, 7), (R * 0.58, 11.4), (R * 0.55, 13.4)], 36, mat="Pane")
    k.lathe([(R * 0.50, 12.4), (R * 0.68, 12.8), (R * 0.70, 15.4), (R * 0.5, 16)], 24, mat=trim)
    k.lathe([(R * 0.46, 14), (R * 0.50, 18.6), (R * 0.38, 19.6), (0, 19.8)], 16, mat="Wood")
    cloud = "Glow" if False else "Linen"
    mark = k.mark()
    dice = k.dice("cloud")
    for i in range(15):                                      # the cloud, boiling
        a = dice.uniform(0, 360)
        k.ball(dice.uniform(5, 8.6), polar(dice.uniform(0, R * 0.48), a, dice.uniform(1, 7)), 12, 8, mat=cloud)
    k.sculpt(mark, 0.6, cloud, lambda P, N: 0.8 * core.fbm(P, 3.0, 4, 3), 2, 9000, 700)
    for i in range(3 if k.rich == 0 else 5 if k.rich == 1 else 8):       # lightning into the sea below
        a0, r0 = 360 * i / 5 + 30 * i, R * 0.42
        pts = [Vector(polar(r0 * (0.6 + 0.5 * dice.random()), a0 + dice.uniform(-28, 28), lerp(2, -10.5, q / 5))) for q in range(6)]
        raw(k, pts, lambda t: 0.62 * (1 - 0.6 * t), 5, mat="Amber" if k.rich == 0 else k.H)
    k.sheet(lambda u, v: polar(R * 0.93 * max(0.02, v), 360 * u, -10.6 + 0.9 * math.sin(7 * u * TAU / 1.0 + v * 9) * v), 40, 7, t=0.6, wrap=True, mat="Water" if k.rich < 2 else k.H)
    k.lathe([(0, -14.2), (R * 0.88, -14.0), (R * 0.93, -11.6), (0, -11.4)], 28, mat="Water")
    n = 4 if k.rich == 0 else 6
    for i in range(n):
        a = 360 * i / n
        k.sweep(curve([polar(R * 0.9, a, -16), polar(R + 0.9, a, -8), polar(R + 0.9, a, 3), polar(R * 0.72, a, 12.6)], 12), 0.62, 7, mat=trim)
    k.torus(R + 0.9, 0.7, (0, 0, -3), 36, 7, mat=trim)
    if k.rich == 0:
        k.wind(12.8, 15.4, R * 0.7, 0.45)
        k.tag((R * 0.62, 0, 13), 8)
    else:
        k.crown(T(0, 0, 14), R * 0.66, 5, 7 if k.rich == 1 else 10, 40)
        k.crown(T(0, 0, -15), R * 0.92, 6, 6 if k.rich == 1 else 9, 70, turn=180)
        k.jewel(T(0, 0, 19.4), 2.8, mat=k.H)
    if k.rich == 2:
        k.halo(T(0, 0, 4) @ RX(12), R + 8, 80, t=0.9)
    k.light(0, 0, -2)
    k.tip(0, 0, 18)


def tide_mirror(k):
    trim = "Brass" if k.rich == 0 else k.T
    c = T(0, 0, 8)
    R = k.vary("glass", 12, 0.1)
    for s in (-1, 1):
        k.lathe([(0, 0), (R * 0.7, -0.1), (R * 0.98, -0.5), (R, -0.9), (0, -1.2)], 40, M=c @ X_AXIS @ (I4 if s > 0 else RX(180)) @ T(0, 0, 1.7), mat="Glass" if k.rich == 0 else k.H, sh=lambda p: 0.55 + 0.4 * wob(p, 6, 3))
    k.lathe([(R - 0.6, -1.9), (R + 1.0, -2.1), (R + 1.8, 0), (R + 1.0, 2.1), (R - 0.6, 1.9)], 44, closed=True, M=c @ X_AXIS, mat=trim)
    shells = 11
    for i in range(shells):                                  # a frame of scallops, small to great
        a = lerp(-146, 146, i / (shells - 1))
        size = lerp(7.8, 4.4, abs(a) / 146) * (1.0 + 0.12 * k.rich)
        m = c @ RX(a) @ T(0, 0, R + 1.2)
        k.sheet(lambda u, v, size=size: (0.8 * math.sin(v * 2.2) * (1 + 0.30 * abs(math.sin(u * 7 * math.pi))) - 0.2, size * v * math.sin((u - 0.5) * 2.5) * 0.72, size * v * math.cos((u - 0.5) * 2.5) * 1.0), 21, 7, t=0.8, M=m, mat="Shell" if i % 2 == 0 or k.rich == 0 else k.T)
    k.grip(-20, -10, 1.7, k.pick("grip", "wrap", "scales", "ribs"))
    k.pommel(-22, 1.7, k.pick("foot", "ball", "claw", "spike"))
    k.lathe([(1.5, -9.6), (3.0, -8.6), (2.6, -6), (1.8, -4)], 16, mat=trim)
    k.crown(T(0, 0, -7.5), 1.8, 2, (7, 9, 12)[k.rich], 62, a0=90, motif="kelp" if k.rich else "wave")
    if k.rich == 0:
        k.sweep([(1.9, -7, 15), (2.0, -2, 9), (1.9, 1, 10), (1.9, 6, 2)], 0.14, 5, mat="Slate")    # a crack
        k.wind(-12, -10, 2.0, 0.3)
    else:
        k.jewel(c @ T(1.2, 0, R + 2.6) @ X_AXIS, 2.4, mat=k.H)
        k.jewel(c @ T(-1.2, 0, R + 2.6) @ RY(-90), 2.4, mat=k.H)
        for i in range(8):
            a = 45 * i + 22
            k.ball(1.5, c @ RX(a) @ Vector((2.2, 0, R + 0.4)), 10, 7, mat="Shell")
    if k.rich == 2:
        k.halo(c @ T(4, 0, 0) @ X_AXIS, R + 8, 100, a0=180, t=0.9)
        for i in range(3):
            k.torus(R * (0.3 + 0.2 * i), 0.22, M=c @ T(2.0, 0, 0) @ X_AXIS, seg=36, sides=5, mat=k.T)
    k.light(3, 0, 8)
    k.tip(4, 0, 8)


def astrolabe(k):
    trim = "Brass" if k.rich == 0 else k.T
    R = k.vary("disc", 14.5, 0.08)
    F = T(0, 0, -2) @ X_AXIS @ RZ(180)
    k.lathe([(0, -1.0), (R - 0.4, -1.2), (R, -0.6), (R, 1.4), (R - 0.5, 1.8), (R - 1.9, 1.8), (R - 2.2, 0.8)], 64, M=F, mat="Brass")
    k.lathe([(R - 2.0, 0.2), (R - 2.0, 0.9), (0, 0.9)], 64, M=F, mat="Steel", wear=lambda p: 0.80 + 0.2 * wob(p, 3.0, 4), sh=1.25)      # a silvered plate, or the net before it is lost
    k.ticks(R - 1.1, k.n(72, 24), (1.2, 0.2, 0.25), 1.9, long_every=6, M=F, mat="Slate", sh=0.4)
    for r in (R * 0.34, R * 0.56, R * 0.76):                 # plate with its circles
        k.torus(r, 0.13, M=F @ T(0, 0, 0.9), seg=48, sides=5, mat="Slate" if k.rich == 0 else k.H)
    # the rete: an open net of curved arms with star pointers
    k.lathe([(R * 0.48, 1.6), (R * 0.56, 1.6), (R * 0.56, 2.2), (R * 0.48, 2.2)], 48, closed=True, M=F @ T(R * 0.16, 0, 0), mat=trim)
    k.lathe([(R * 0.80, 1.6), (R * 0.855, 1.6), (R * 0.855, 2.2), (R * 0.80, 2.2)], 56, closed=True, M=F, mat=trim)
    for i in range(7 if k.rich < 2 else 11):
        a = 360 * i / (7 if k.rich < 2 else 11) + 14
        p = [polar(R * 0.80, a, 1.9), polar(R * 0.66, a + 13, 2.1), polar(R * 0.62, a + 30, 2.6)]
        k.tongue(p, (0.9, 0.7, 0.05), 0.4, trim, M=F, up=(0, 0, 1))
        if k.rich:
            k.ball(1.1, F @ Vector(p[-1]), 8, 6, mat=k.H)
    k.plate([(-R * 0.93, -0.5), (0, -1.2), (R * 0.93, -0.5), (R * 0.98, 0), (R * 0.93, 0.5), (0, 1.2), (-R * 0.93, 0.5), (-R * 0.98, 0)], 0.6, c=0.15, M=F @ T(0, 0, 3.0) @ RZ(38), mat="Steel" if k.rich == 0 else k.T)
    k.lathe([(0, 2.4), (1.9, 2.6), (1.7, 4.0), (0, 4.4)], 18, M=F, mat=trim)
    k.leaf(T(0, 0, R - 2.2), 5.5, "scroll", mat=trim, glow=False)
    k.leaf(T(0, 0, R - 2.2) @ RZ(180), 5.5, "scroll", mat=trim, glow=False)
    k.lathe([(1.2, -1.4), (2.0, -1), (2.0, 1), (1.2, 1.4)], 14, M=T(0, 0, R + 0.4) @ RX(90), mat=trim)
    k.torus(3.0, 0.6, M=T(0, 0, R + 3.8) @ RZ(35) @ RX(90), seg=26, sides=8, mat=trim)
    if k.rich == 0:
        k.rope(curve([(0, 0, R + 6.6), (2, 2, R + 9), (1, 4, R + 6), (2, 5, R)], 10), 0.35)
        k.jewel(F @ T(0, 0, 4.2), 1.2, "dome", "Amber")
    else:
        k.jewel(F @ T(0, 0, 4.2), 1.9, "star", k.H)
        k.crown(F @ RX(0), R, 8 if k.rich == 1 else 12, 5 if k.rich == 1 else 8, 90, a0=15)
    if k.rich == 2:
        k.halo(F @ T(0, 0, 6), R + 6, 80, a0=0, t=0.9)
        k.halo(F @ T(0, 0, 9), R * 0.62, 100, a0=120, t=0.6, shards=0)
    k.light(4, 0, -2)
    k.tip(6, 0, -2)


# ---------------------------------------------------------------- Bellwarden

def porthole_shield(k):
    trim = "Steel" if k.rich == 0 else k.T
    R = k.vary("shield", 27, 0.06)
    k.lathe([(R * 0.52, -4.6), (R * 0.98, -4.2), (R * 1.0, -2.0), (R * 0.94, 0.6), (R * 0.90, 2.8), (R * 0.78, 3.6), (R * 0.66, 3.2), (R * 0.62, 0.8), (R * 0.52, 0.2)], 64, closed=True, M=FACE, mat="Brass")
    k.lathe([(R * 0.50, 0.4), (R * 0.62, 0.2), (R * 0.645, 3.4), (R * 0.60, 5.2), (R * 0.53, 5.0)], 56, closed=True, M=FACE, mat=trim)
    k.lathe([(0, 1.0), (R * 0.4, 1.4), (R * 0.54, 1.0), (R * 0.54, -0.2), (0, -0.4)], 44, M=FACE, mat="Glass" if k.rich == 0 else k.H, sh=lambda p: 0.55 + 0.35 * wob(p, 7, 3))
    for i in range(12):
        k.bolt(FACE @ Vector(polar(R * 0.86, 30 * i + 15, 3.2)), (1, 0, 0), 1.7, mat="Steel" if k.rich == 0 or i % 2 else k.T)
    for a in (0, 90):                                        # bars before the glass
        k.sweep([FACE @ RZ(a + 45) @ Vector((R * 0.6 * math.cos(b), 0, 4 + 3.4 * math.sin(b))) for b in np.linspace(0, math.pi, 11)], 1.1, 9, mat=trim)
    for s in (-1, 1):
        k.box((5, 6, 5), (3.4, s * R * 0.72, R * 0.60), c=1.0, M=I4, mat=trim)
        k.lathe([(1.4, -4), (1.4, 4)], 12, M=T(5.4, s * R * 0.72, R * 0.60) @ RX(90), mat="Steel")
    k.sweep([(4, 0, -R * 0.60), (6.6, 0, -R * 0.74), (6.6, 0, -R * 0.94)], [2.0, 1.6, 1.4], 10, mat="Steel")
    k.ball(4.6, (6.6, 0, -R * 0.97), 12, 8, mat="Steel")
    straps(k)
    if k.rich == 0:
        k.box((1.4, 11, 7), M=T(3.6, R * 0.55, -R * 0.52) @ RX(-42), c=0.4, mat="Rust")
        for i in range(k.n(12, 6)):
            d = k.dice("b%d" % i)
            a = d.uniform(150, 215)
            k.barnacle(FACE @ Vector(polar(R * 0.93, a, 2.0)), (1, 0, 0.2), d.uniform(1, 2.2))
        k.wind(-3, 3, 1.0, 0.3) if False else None
    else:
        n = 10 if k.rich == 1 else 14
        for i in range(n):
            k.leaf(FACE @ RZ(360 * i / n) @ T(R * 0.95, 0, 0) @ RY(90), 8 if k.rich == 1 else 12)
        k.torus(R * 0.73, 0.6, M=FACE @ T(0, 0, 3.9), seg=64, mat=k.H)
    if k.rich == 2:
        k.halo(FACE @ T(0, 0, 8), R * 0.80, 80, a0=0, t=1.1)
        k.leaf(T(4, -6, -3), 13, "wave", mat=k.T)
        k.leaf(T(4, 5, -5), 9, "wave", mat=k.T)
    k.light(4, 0, 0)
    k.tip(8, 0, 0)


def hull_shield(k):
    """The bow of a rowing boat: planks bent round a keel."""
    trim = "Steel" if k.rich == 0 else k.T
    H = k.vary("high", 94, 0.05)
    half = lambda z: 31 * (max(0.0, 1 - ((z + H * 0.02) / (H * 0.53)) ** 2) ** 0.62 if z < 0 else (1 - 0.16 * (z / (H * 0.5)) ** 2))
    deep = lambda z: 11 - 5.0 * (z / (H * 0.5)) ** 2
    at = lambda f, z: Vector((deep(z) * (1 - abs(f) ** 1.5) - 5.5, f * half(z), z))
    rows = 5
    dice = k.dice("planks")
    for s in (-1, 1):
        for i in range(rows):
            a, b = i / rows + 0.006, (i + 1.12) / rows       # each laps over the next
            lo, hi = -H * 0.47 + 3.2 * i ** 1.1 + dice.uniform(-0.8, 0.8), H * 0.47 - 1.0 * i + dice.uniform(-1.2, 1.2)
            mark = k.mark()
            k.sheet(lambda u, v, a=a, b=b, lo=lo, hi=hi, i=i, s=s: at(s * min(0.995, lerp(a, b, u)), lerp(lo, hi, v)) + Vector((1.5 * (1 - u) - 0.24 * i, 0, 0)), 4, 18, t=1.8, mat="Wood")
            if k.hi:
                k.sculpt(mark, 0.62, "Wood", lambda P, N, i=i: 0.20 * core.fbm(P * np.array([1, 1, 0.10]), 1.1, i * 3 + 1, 3) - 0.30 * core.sm(0.35, 0.6, core.fbm(P * np.array([1, 1, 0.12]), 1.6, i + 20, 2)), 1, 5200, 300)
    keel = [at(0, z) + Vector((1.4, 0, 0)) for z in np.linspace(-H * 0.5, H * 0.5, 13)]
    k.sweep(keel, [2.2, 2.6, 2.6, 2.4], 10, flat=0.8, mat="Wood")
    k.sweep([p + Vector((2.0, 0, 0)) for p in keel[1:-1]], 1.0, 8, mat=trim)
    rim = [at(-0.99, z) for z in np.linspace(H * 0.47, -H * 0.38, 16)] + [at(0, -H * 0.505)] + [at(0.99, z) for z in np.linspace(-H * 0.38, H * 0.47, 16)]
    raw(k, curve(rim, k.n(80, 34)), 1.7, k.n(10, 6), flat=1.2, mat=trim if k.rich else "Wood")
    k.sweep([at(f, H * 0.47) + Vector((0.8, 0, 0.5)) for f in np.linspace(-0.99, 0.99, 11)], 2.0, 10, mat=trim if k.rich else "Wood")
    for z in (-H * 0.20, H * 0.12, H * 0.34):                # ribs of iron over the planks, with their nails
        k.sweep([at(f, z) + Vector((2.0, 0, 0)) for f in np.linspace(-0.96, 0.96, 15)], 1.7, 8, flat=0.34, up=(0, 0, 1), mat=trim)
        for f in (-0.85, -0.6, -0.35, 0.35, 0.6, 0.85):
            k.rivet(at(f, z) + Vector((2.6, 0, 0)), (1, 0.4 * f, 0), 1.2, mat="Steel")
    straps(k, 9, -2)
    k.lathe([(4.0, -0.4), (6.0, -0.2), (6.4, 1.4), (4.4, 2.2)], 24, closed=True, M=T(6.6, 0, H * 0.12) @ X_AXIS, mat=trim)
    k.jewel(T(8.0, 0, H * 0.12) @ X_AXIS, 4.0, "dome", "Glass" if k.rich == 0 else k.H, 4)
    if k.rich == 0:
        k.box((1.4, 13, 10), M=T(4.4, 15, -14) @ RZ(22) @ RX(12), c=0.4, mat="Rust")
        k.rope(curve([(5, -28, 38), (6, -31, 28), (5, -29, 16), (7, -26, 24), (6, -22, 34)], 16), 0.9)
    else:
        for s in (-1, 1):
            for i in range(3 if k.rich == 1 else 5):
                z = lerp(-26, 34, i / (2 if k.rich == 1 else 4))
                k.leaf(T(*at(s * 0.98, z)) @ RX(-s * 58) @ RZ(90 if s > 0 else -90) , 10 if k.rich == 1 else 14)
            k.scrollwork(T(*(at(s * 0.48, H * 0.23) + Vector((2.6, 0, 0)))) @ RZ(s * 21) @ X_AXIS @ RZ(90), 15, 12, k.T, False)
        k.leaf(T(4.6, 0, H * 0.48), 16, "ray", glow=False)
        k.crown(T(4, 0, H * 0.48), 3, 2, 14, 40, a0=90)
        raw(k, [p + Vector((3.2, 0, 0)) for p in keel[2:-2]], 0.7, k.n(8, 5), mat=k.H)
    if k.rich == 2:
        k.halo(T(9.6, 0, H * 0.12) @ FACE, 17, 60, a0=0, t=1.0, style="ring")
        for s in (-1, 1):
            k.glyphs(T(*(at(s * 0.45, -H * 0.06) + Vector((2.0, 0, 0)))) @ RZ(s * 21) @ FACE @ RZ(-90), 20, 8, 3, w=0.5)
    k.light(9, 0, H * 0.12)
    k.tip(12, 0, 0)


def scallop_shield(k):
    trim = "Brass" if k.rich == 0 else k.T
    R = k.vary("shell", 28, 0.06)
    n = k.pick("flutes", 13, 11, 15)
    span = 236
    base = Vector((0, 0, -R * 0.62))

    def shell(u, v):
        a = math.radians(lerp(-span / 2, span / 2, u))
        flute = abs(math.cos((u - 0.0) * n * math.pi))
        r = R * 1.62 * v * (1 - 0.30 * (abs(a) / 2.06) ** 2.2) * (1 + 0.035 * v * flute)
        bow = 9.5 * math.sin(math.pi * min(1, v * 0.96) ** 0.72) * (1 - 0.35 * (a / 2.06) ** 2)
        rings = 0.30 * math.sin(v * 46) * v
        return (bow + 1.9 * v * flute + rings - 2.5, r * math.sin(a) * 0.86, base.z + r * math.cos(a) * 0.98)
    k.sheet(shell, n * k.n(7, 4), k.n(34, 11), t=lambda u, v: 1.5, mat="Shell", ang=60, sh=lambda p: 0.98 + 0.16 * math.sin((p - base).length * 0.42), wear=lambda p: 0.55 if (p - base).length > R * 1.45 else 0.0)
    k.lathe([(2.0, -8), (3.4, -7.4), (3.8, 0), (3.4, 7.4), (2.0, 8)], 20, M=T(1.5, 0, base.z - 1) @ RX(90), mat=trim)
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: (1.4 * math.sin(v * 6) * 0.3 + 0.5, s * (2 + 14 * v), base.z - 2 + (u - 0.5) * 9 * (1 - 0.3 * v) + 2 * v), 5, 8, t=1.6, mat="Shell")
        k.jewel(T(4.4, s * 9.0, base.z - 1) @ X_AXIS, 1.7, mat="Amber" if k.rich == 0 else k.H)
    edge = [Vector(shell(u, 1.0)) for u in np.linspace(0, 1, k.n(150, 60))]
    if k.rich:
        raw(k, edge, 1.0 if k.rich == 1 else 1.25, k.n(8, 5), up=(1, 0, 0), mat=k.T)
        for i in range(1, n):
            u = (i) / n
            line = [Vector(shell(u, v)) + Vector((1.0, 0, 0)) for v in np.linspace(0.16, 0.97, 9)]
            if k.rich == 2 or i % 2 == 0:
                raw(k, line, lambda t: 0.35 + 0.35 * t, k.n(6, 4), up=(1, 0, 0), mat=k.H if i % 2 == 0 else k.T)
            p, q = Vector(shell(u, 1.0)), Vector(shell(u, 0.9))
            if k.rich == 2 or i % 2:
                k.leaf(aim((p - q).normalized(), p) @ RZ(90 if p.y > 0 else -90), 6 if k.rich == 1 else 10)
    k.jewel(T(8.6, 0, base.z + 9) @ RY(66), 3.6, "dome", "Glass" if k.rich == 0 else k.H, 5)
    straps(k, 8, -2)
    if k.rich == 0:
        for z, y in ((8, 10), (14, 14)):                     # two staples over a crack
            k.box((1.2, 8, 1.6), M=T(7.6, y, z) @ RX(28) @ RZ(-24), c=0.3, mat="Steel")
        for i in range(k.n(12, 6)):
            d = k.dice("b%d" % i)
            p = Vector(shell(d.uniform(0.62, 0.9), d.uniform(0.35, 0.8)))
            k.barnacle(p + Vector((0.7, 0, 0)), (1, 0.2, 0), d.uniform(0.9, 2.2))
    if k.rich == 2:
        k.halo(T(9, 0, 4) @ FACE, 23, 110, a0=180, t=1.0)
    k.light(9, 0, base.z + 9)
    k.tip(10, 0, 0)


def hand_bell(k):
    from art4b_weapons_a import bell
    trim = "Steel" if k.rich == 0 else k.T
    # held by the grip above, mouth down
    k.grip(4, 17, 1.8, k.pick("grip", "ribs", "wrap", "cross"), mat="Wood")
    k.lathe([(1.4, 17), (2.6, 18), (3.0, 20), (1.8, 21.6), (0, 22.4)], 16, mat=trim)
    R = k.vary("mouth", 12.5, 0.1)
    bell(k, T(0, 0, 0), R, 21, "Brass", "Amber" if k.rich == 0 else k.H, lip=trim)
    k.lathe([(1.6, 0), (3.6, 0.6), (3.0, 3), (1.7, 4.4)], 18, mat=trim)
    if k.rich == 0:
        k.sweep([(R * 0.70, 2, -14), (R * 0.80, 1, -16.6), (R * 0.90, 3, -18.4), (R * 1.0, 2, -21)], 0.22, 5, mat="Slate")
        k.wind(3.2, 5.6, 2.2, 0.35)
        k.ribbon((0, 2, 4), 16, 4, 90)
    else:
        for i in range(6 if k.rich == 1 else 9):
            a = 360 * i / (6 if k.rich == 1 else 9)
            k.leaf(RZ(a) @ T(R * 0.60, 0, -9.5) @ RX(180) @ RY(-10) @ RZ(90), 7 if k.rich == 1 else 9)
        for i in range(k.n(24, 12)):
            k.ball(0.9, polar(R * 0.985, 360 * i / k.n(24, 12), -20.2), 7, 5, mat=k.T)
        k.crown(T(0, 0, 18), 2.0, 4, 6 if k.rich == 1 else 9, 45)
        k.jewel(T(0, 0, 21.6), 1.9, mat=k.H)
    if k.rich == 2:
        k.halo(T(0, 0, -20), R + 5, 80, t=0.9)
        k.halo(T(0, 0, -25), R + 9, 130, a0=270, t=0.7, shards=0)
    k.light(0, 0, -19)
    k.tip(0, 0, -21)


# ---------------------------------------------------------------- Harrier

def bolt_case(k):
    from art4b_weapons_b import bolt
    trim = "Brass" if k.rich == 0 else k.T
    k.box((9, 21, 38), (0, 0, -8), c=2.2, taper=(1.06, 1.14), mat="Leather")
    for z in (-24, -8, 8):
        k.box((10.4, 22.4 + (z + 24) * 0.07, 3.2), (0, 0, z), c=0.8, mat=trim if z != -8 else "Steel")
        for y in (-7, 0, 7):
            k.rivet((5.3, y, z), (1, 0, 0), 0.9, mat="Steel")
    k.lathe([(0, 0), (3.0, 0.2), (3.0, 1.6), (0, 2.2)], 16, M=T(5.0, 0, 0) @ X_AXIS, mat=trim)
    k.box((1.6, 9, 12), (5.4, 0, 5.4), c=0.6, mat="Leather")
    dice = k.dice("bolts")
    for i in range(7):                                       # tails up, a little apart
        y, x = (lerp(-8, 8, i / 3), -2) if i < 4 else (lerp(-5.6, 5.6, (i - 4) / 2), 2.0)
        h = dice.uniform(19, 28)
        m0 = T(x, y, 6) @ RX(-y * 1.5)
        k.lathe([(0.75, 0), (0.75, h)], 8, M=m0, mat="Wood")
        for a in range(3):
            k.plate([(0.6, h - 1), (2.7, h - 0.4), (2.7, h - 7.5), (0.6, h - 10)], 0.3, M=m0 @ RZ(120 * a + 40 * i) @ RX(90), mat=("Linen" if i % 3 else "Cloth") if k.rich == 0 else k.H if k.rich == 2 and i % 3 == 0 else "Linen" if i % 2 else "Cloth")
        k.lathe([(0.6, h - 0.4), (1.0, h), (0.9, h + 1.2), (0, h + 1.3)], 9, M=m0, mat=trim)
    k.sweep(curve([(-5, -8, 10), (-9, -4, 4), (-9, 4, -10), (-5, 8, -20)], 14), 1.8, 8, flat=0.25, up=(1, 0, 0), mat="Leather")
    if k.rich == 0:
        k.box((1.0, 9, 7), M=T(5.2, 4, -16) @ RX(12), c=0.3, mat="Cloth")
        k.wind(-1.5, 1.5, 1, 0.3) if False else None
    else:
        k.scrollwork(T(4.9, 0, -16) @ X_AXIS @ RZ(90), 16, 11, k.T)
        for s in (-1, 1):
            k.leaf(T(0, s * 11.6, 9) @ RX(-s * 24) @ RZ(90 * s), 10 if k.rich == 1 else 16)
            k.leaf(T(0, s * 10.4, -25) @ RX(180 + s * 40) @ RZ(90 * s), 7 if k.rich == 1 else 10)
    if k.rich == 2:
        k.halo(T(-1, 0, 30) @ RX(8), 14, 90, a0=0, t=0.9)
        for y in (-9.6, 9.6):
            raw(k, [Vector((5.0, y, -24)), Vector((5.4, y * 1.1, 8))], 0.6, k.n(7, 4), mat=k.H)
    k.light(5, 0, -16)
    k.tip(0, 0, 32)


def float_net(k):
    floats = [(0, 0, -7, 6.6), (4.5, 7, -1, 4.8), (3.5, -7.5, -2, 5.0), (0.5, 3.5, 5, 4.2)] + ([(4, -3, 6.5, 3.2)] if k.rich else [])
    trim = "Brass" if k.rich == 0 else k.T
    for i, (x, y, z, r) in enumerate(floats):
        p = Vector((x, y, z))
        k.ball(r * 2, p, 20, 13, mat="Glass" if k.rich == 0 and i else "Amber" if k.rich == 0 else k.H if k.rich == 2 or i in (0, 3) else "Glass", sh=lambda q: 0.8)
        k.lathe([(0, r * 0.94), (r * 0.26, r * 0.95), (r * 0.2, r * 1.08), (0, r * 1.1)], 10, M=T(*p) @ RY(24 * i), mat=trim)
        c = T(*p) @ RY(24 * i) @ RZ(31 * i)
        for j in range(5):                                   # its own net
            for s in (-1, 1):
                raw(k, [c @ Vector(((r + 0.15) * math.sin(b) * math.cos(math.radians(72 * j) + s * b * 0.9), (r + 0.15) * math.sin(b) * math.sin(math.radians(72 * j) + s * b * 0.9), (r + 0.15) * math.cos(b))) for b in np.linspace(0.25, 2.9, k.n(13, 7))], 0.24, k.n(6, 4), mat="Linen")
    for i in range(6):                                       # the bag they hang in
        a = 60 * i
        k.rope(curve([(0.5, 0, 14), polar(5, a, 10), polar(10.5, a, 1), polar(9.0, a + 12, -9), polar(3, a, -15.6), (0, 0, -17)], 16), 0.5)
    for z, r in ((8, 6.6), (0, 10.4), (-8, 9.6)):
        k.rope([polar(r, 24 * i, z + 0.9 * math.sin(i * 1.2)) for i in range(16)], 0.42)
    k.torus(2.4, 0.7, M=T(0, 0, 16) @ RX(90), seg=20, mat=trim)
    k.tassel((0, 0, -16), 9 if k.rich else 7, "Linen")
    for i in range(4):
        a = 90 * i + 20
        k.lathe([(0, -1.5), (1.3, -1.2), (1.6, 0), (1.3, 1.2), (0, 1.5)], 10, M=T(*polar(10.2, a, -6)), mat="Rust" if k.rich == 0 else k.T)
    if k.rich:
        k.lathe([(2.0, 11), (4.6, 11.6), (5.4, 13), (3.0, 14.6), (1.2, 15)], 20, mat=k.T)
        k.crown(T(0, 0, 12), 4.4, 5, 7 if k.rich == 1 else 11, 60)
    if k.rich == 2:
        k.halo(T(0, 0, -3) @ RX(12), 17, 80, t=0.9)
    k.light(0, 0, -7)
    k.tip(6, 0, 0)


def spyglass(k):
    trim = "Brass" if k.rich == 0 else k.T
    # lies on the hip with the wide end forward and down
    m = RY(118)
    prof = [(5.0, 4, 20), (4.1, -9, 6), (3.3, -20, -7)]
    for r, z0, z1 in prof:
        k.lathe([(r - 0.5, z0), (r, z0 + 0.3), (r, z1 - 0.3), (r - 0.5, z1)], 28, M=m, mat="Leather" if z0 == 4 else "Brass")
        for z in (z0 + 0.8, z1 - 0.8):
            k.lathe([(r - 0.4, -1.2), (r + 0.7, -1.0), (r + 0.9, 0), (r + 0.7, 1.0), (r - 0.4, 1.2)], 28, closed=True, M=m @ T(0, 0, z), mat=trim)
    k.lathe([(4.6, 19), (6.4, 20), (6.8, 23), (6.2, 24.4), (5.0, 23.6)], 32, closed=True, M=m, mat=trim)
    k.lathe([(0, 23.8), (3, 23.4), (5.2, 22.2), (5.2, 21), (0, 21)], 28, M=m, mat="Glass" if k.rich == 0 else k.H)
    k.lathe([(1.2, -22.4), (3.8, -22), (4.2, -20.6), (3.0, -19.4)], 24, M=m, mat=trim)
    k.sweep(curve([(3, 5.4, 3), (0, 6.6, 8), (-4, 5.8, 11), (-7, 0, 12), (-4, -5.8, 11), (0, -6.6, 8), (3, -5.4, 3)], 24), 1.4, 8, flat=0.3, up=(0, 1, 0), mat="Leather")
    k.box((2.6, 1.4, 3), (0, 6.8, 7), c=0.4, mat=trim)
    if k.rich == 0:
        k.wind(-2, 2, 4.3, 0.45, M=m @ T(0, 0, -1))
        k.rope(curve([(-14, 2, 9), (-12, 5, 3), (-15, 4, -3), (-12, 3, -9)], 10), 0.4)
    else:
        k.dress(6.4, 17.4, 5.0, M=m)
        for i in range(6 if k.rich == 1 else 9):
            k.leaf(m @ RZ(360 * i / (6 if k.rich == 1 else 9)) @ T(6.2, 0, 22) @ RY(20) @ RZ(180), 6 if k.rich == 1 else 9)
        k.jewel(m @ T(0, 0, -22) @ RX(180), 2.2, "dome", k.H, 3)
        k.crescent(m @ T(-5.8, 0, -1) @ RX(90), 3.6, 1.6, 1.0, k.T)
    if k.rich == 2:
        k.halo(m @ T(0, 0, 29), 8.4, 80, t=0.7)
        k.halo(m @ T(0, 0, 34), 5.6, 80, a0=250, t=0.55, shards=0)
    p = m @ Vector((0, 0, 24))
    k.light(*p)
    k.tip(*p)


def signal_flags(k):
    trim = "Brass" if k.rich == 0 else k.T
    k.box((7, 15, 17), (0, 0, -20), c=1.8, taper=(1.05, 1.1), mat="Leather")
    for z in (-26, -14):
        k.box((8.2, 16.4, 2.4), (0, 0, z), c=0.6, mat=trim)
    k.jewel(T(3.8, 0, -20) @ X_AXIS, 2.4, mat="Amber" if k.rich == 0 else k.H)
    colours = ("Cloth", "Linen", "Leather") if k.rich == 0 else ("Cloth", "Linen", "Starstone")
    for i, (y, lean, tall) in enumerate(((-4.6, 24, 58), (0, 2, 66), (4.6, -20, 54))):
        m = T(-0.5 + i * 0.5, y, -26) @ RX(lean)
        k.lathe([(1.0, 0), (0.8, tall)], 10, M=m, mat="Wood")
        k.lathe([(0.7, tall - 1), (1.7, tall), (1.5, tall + 1.6), (0.6, tall + 2.4), (0, tall + 5)], 12, M=m, mat=trim)
        W, H = 21 - 1.5 * i, 17

        def flag(u, v, i=i, W=W, H=H, tall=tall):
            wave = 2.4 * math.sin(u * 5.2 + i * 2 + v * 0.8) * u ** 0.7
            cut = 0.22 * (1 - abs(v - 0.5) * 2) * (u ** 6) if i % 2 == 0 else 0
            return (-wave - 5.0 * u * u, (-1 if i == 0 else 1) * W * u * (1 - cut) * 0.94, tall - 2 - H * v - 3.0 * u * u)
        k.sheet(flag, 16, 10, t=0.35, M=m, mat=colours[i], sh=lambda p: 0.85 + 0.2 * wob(p, 6, 3))
        n = k.n(16, 8)
        side = -1 if i == 0 else 1
        if k.rich or i == 1:                                 # a sign on each: ring, bar, wave
            for off in (0.45, -0.45):
                shape = {0: [(0.42 + 0.17 * math.cos(a), 0.5 + 0.24 * math.sin(a)) for a in np.linspace(0, TAU, n)], 1: [(0.14 + 0.62 * q / n, 0.5 + 0.18 * math.sin(q * 0.9)) for q in range(n + 1)], 2: [(0.42 + 0.23 * math.cos(a), 0.5 + 0.30 * math.sin(a)) for a in np.linspace(-2.2, 2.2, n)]}[i]
                raw(k, [m @ (Vector(flag(u, v)) + Vector((off, 0, 0))) for u, v in shape], 0.62, k.n(6, 4), up=(1, 0, 0), mat="Slate" if k.rich == 0 else k.H)
        for v in (0.02, 0.98):
            k.torus(1.3, 0.3, M=m @ T(0, 0, tall - 2 - H * v), seg=14, sides=5, mat=trim)
        if k.rich:
            raw(k, [m @ Vector(flag(u, v)) for u, v in [(q / n, 0) for q in range(n + 1)] + [(1, q / 6) for q in range(1, 6)] + [(1 - q / n, 1) for q in range(n + 1)]], 0.42, k.n(6, 4), up=(1, 0, 0), mat=k.T)
    if k.rich == 0:
        k.rope(curve([(-4, -8, -14), (-6, 0, -8), (-4, 8, -14)], 10), 0.5)
    else:
        for s in (-1, 1):
            k.leaf(T(0, s * 8.0, -14) @ RX(-s * 40) @ RZ(90 * s), 9 if k.rich == 1 else 14)
    if k.rich == 2:
        k.halo(T(-2, 0, 14) @ FACE, 24, 110, a0=180, t=1.0)
    k.light(4, 0, -20)
    k.tip(0, 0, 40)


# ---------------------------------------------------------------- Wickblade

def censer(k):
    trim = "Brass" if k.rich == 0 else k.T
    R = k.vary("bowl", 8.6, 0.1)
    fire = "Amber" if k.rich == 0 else k.H
    k.lathe([(0, -13), (3.6, -13), (4.2, -12), (2.4, -10.4), (2.6, -9.4), (R * 0.8, -7), (R, -3), (R * 1.04, -1.4), (R * 0.8, -1.2)], 36, mat="Brass")
    k.ball(R * 1.5, (0, 0, 0), 16, 11, mat=fire, sh=lambda p: 0.85)
    n = 6 if k.rich < 2 else 8                                # the pierced lid
    for i in range(n):
        for s in (-1, 1):
            k.sweep([polar(R * math.cos(b) * 1.02, 360 * i / n + s * b * 38, R * 1.12 * math.sin(b)) for b in np.linspace(0.02, 1.32, 9)], [0.75, 0.7, 0.6, 0.5], 7, mat=trim)
    k.lathe([(R * 0.94, -0.8), (R * 1.12, -0.5), (R * 1.12, 0.7), (R * 0.94, 1.0)], 40, closed=True, mat=trim)
    k.lathe([(R * 0.12, 9.0), (R * 0.36, 8.6), (R * 0.32, 10.4), (1.2, 11.4), (1.4, 13), (0, 14.6)], 18, mat=trim)
    top = 27
    for i in range(3):
        a = 120 * i + 30
        k.bail(polar(R * 1.18, a, 0.6), 1.2, trim, RZ(a))
        k.chain(curve([polar(R * 1.2, a, 1.4), polar(R * 0.75, a, 13), polar(1.6, a, top - 1)], 10), 0.95, mat=trim)
    k.lathe([(0.6, top - 1.6), (2.8, top - 1), (2.6, top + 0.6), (0.8, top + 2)], 18, mat=trim)
    k.torus(2.4, 0.55, M=T(0, 0, top + 4) @ RX(90), seg=20, mat=trim)
    dice = k.dice("smoke")
    if k.rich == 0:
        k.wind(-12, -10.8, 3.8, 0.3)
        k.sweep([(R * 0.9, -2, -4), (R * 0.72, -2.4, -7)], 0.25, 5, mat="Slate")
    else:
        k.crown(T(0, 0, 0.8), R * 1.06, 6 if k.rich == 1 else 9, 5 if k.rich == 1 else 8, 56, turn=180)
        k.crown(T(0, 0, -11.6) @ RX(180), 2.8, 4, 5.5, 40)
        k.tassel((0, 0, -13), 6)
        for i in range(2 if k.rich == 1 else 4):             # smoke that shines
            a0 = 360 * i / 4 + 40
            pts = [polar(3 + 6.5 * (q / 14) + 1.2 * math.sin(q * 0.9), a0 + 24 * q, 4 + 1.6 * q) for q in range(14)]
            raw(k, pts, lambda t: 0.8 * math.sin(math.pi * (0.06 + 0.92 * t)), k.n(7, 4), mat=k.H)
    if k.rich == 2:
        k.halo(T(0, 0, 0) @ RX(10), R + 6.5, 80, t=0.8)
    k.light(0, 0, 0)
    k.tip(0, 0, 0)


def match_bandolier(k):
    trim = "Brass" if k.rich == 0 else k.T
    lay = lambda v: Vector((3.4 * math.sin(math.pi * v) + 0.4, lerp(-12, 12, v), lerp(-21, 21, v)))       # across the breast
    k.sheet(lambda u, v: lay(v) + Vector((0, 0.87, -0.5)) * (u - 0.5) * 7.4 , 4, 22, t=0.9, mat="Leather")
    for s in (-1, 1):
        raw(k, [lay(v) + Vector((0.5, 0.87 * s * 3.4, -0.5 * s * 3.4)) for v in np.linspace(0, 1, k.n(26, 12))], 0.35, k.n(6, 4), mat="Linen" if k.rich == 0 else k.T)
    n = k.pick("matches", 8, 7, 9)
    for i in range(n):
        v = lerp(0.08, 0.92, i / (n - 1))
        p = lay(v) + Vector((1.5, 0, 0))
        m = Matrix.Translation(p) @ RX(-60)                   # stands across the strap
        wax = i % 3 == 2
        if wax:                                              # a vial with wax
            k.lathe([(0, -5), (1.7, -4.8), (1.8, 3), (1.0, 4.4), (1.0, 5.2)], 14, M=m, mat="Glass" if k.rich == 0 else k.H)
            k.lathe([(0, 4.8), (1.2, 4.9), (1.1, 6.6), (0, 7)], 12, M=m, mat="Wood")
        else:                                                # a match as long as a hand
            k.box((1.2, 1.2, 13), M=m @ RZ(12 * i), c=0.25, mat="Wood")
            k.ball((2.6, 2.6, 3.6), M=m @ T(0, 0, 7.4), seg=12, rows=8, mat="Slate" if k.rich == 0 and i % 2 else "Amber" if k.rich == 0 else k.H)
            if k.rich == 2:
                k.flame(m @ T(0, 0, 8.4), 6)
        k.lathe([(1.2, -0.9), (2.3, -0.7), (2.3, 0.7), (1.2, 0.9)], 14, closed=True, M=m @ T(0, 0, -1.4), mat="Leather" if k.rich == 0 else k.T)
    for v in (0.0, 1.0):
        q = lay(v)
        k.lathe([(1.8, -0.7), (3.0, -0.5), (3.0, 0.5), (1.8, 0.7)], 22, closed=True, M=Matrix.Translation(q) @ X_AXIS, mat=trim)
    if k.rich:
        k.jewel(T(5.2, 0.5, -1.0) @ X_AXIS, 2.6, "star", k.H)
        k.crown(T(4.8, 0.5, -1.0) @ X_AXIS, 2.8, 5 if k.rich == 1 else 8, 4.6 if k.rich == 1 else 7, 88)
        k.tassel((0.4, -12.5, -22.6), 6)
    if k.rich == 2:
        k.halo(T(7, 0, -1) @ FACE, 12, 100, a0=0, t=0.75)
    k.light(5, 0, 0)
    k.tip(6, 0, 0)


def snuffer_cone(k):
    """The thing that ends candles, large enough for lamps."""
    trim = "Steel" if k.rich == 0 else k.T
    k.grip(-14, 0, 1.7, k.pick("grip", "wrap", "ribs", "cross"), M=I4)
    k.pommel(-16, 1.7, k.pick("foot", "ball", "drum", "claw"))
    k.sweep(curve([(0, 0, 0), (0, 0, 14), (3, 0, 24), (10, 0, 29), (17, 0, 27), (19, 0, 21.4)], 18), [1.6, 1.4, 1.2, 1.1, 1.2], 10, mat=trim)
    k.volute(T(0, 0, 17) @ RX(90) @ RZ(18) @ Matrix.Diagonal((-1, 1, 1, 1)), 10, 1.25, 0.11, trim, stem=0.5)
    R = k.vary("cone", 9.0, 0.12)
    m = T(19, 0, 21)
    k.lathe([(0, 1.6), (1.8, 1.0), (2.2, -1), (3.6, -7), (R * 0.72, -14), (R, -19), (R * 1.10, -20), (R * 1.02, -20.8), (R * 0.88, -19.4), (R * 0.62, -14), (2.8, -7), (0, -4)], 36, M=m, mat="Brass")
    for z, r in ((-6.4, 3.5), (-13, R * 0.68), (-19.4, R * 1.06)):
        k.torus(r, 0.42, M=m @ T(0, 0, z), seg=36, mat=trim)
    if k.rich == 0:
        k.sweep([m @ Vector(p) for p in ((R * 0.95, 1, -19), (R * 0.75, 2, -15), (R * 0.70, 0.6, -12.6))], 0.2, 5, mat="Slate")
        k.wind(4, 9, 1.65, 0.35)
        k.ball(3.6, m @ Vector((0, 0, -17)), 10, 7, mat="Amber")
    else:
        k.flame(m @ T(0, 0, -30), 12)
        for i in range(6 if k.rich == 1 else 9):
            a = 360 * i / (6 if k.rich == 1 else 9)
            k.leaf(m @ RZ(a) @ T(R * 1.0, 0, -19.4) @ RY(118) @ RZ(180), 5 if k.rich == 1 else 8)
            raw(k, [m @ Vector(polar(r, a + 20, z)) for r, z in ((2.6, -2), (3.8, -7), (R * 0.75, -14), (R * 1.0, -18.6))], 0.36, k.n(6, 4), mat=k.H)
        k.crown(T(0, 0, 2.4), 1.7, 4, 6.5 if k.rich == 1 else 9, 40)
    if k.rich == 2:
        k.halo(m @ T(0, 0, -20), R + 5.5, 80, t=0.8)
    p = m @ Vector((0, 0, -20))
    k.light(*p)
    k.tip(*p)


def mirror_buckler(k):
    """Eight flat mirrors round a bulging ninth. What they mirror is painted in: a dark sea, a horizon, a pale sky, and in each facet it lies elsewhere."""
    trim = "Brass" if k.rich == 0 else k.T
    R = k.vary("buckler", 21, 0.06)
    k.lathe([(0, -2.4), (R * 0.9, -2.4), (R, -1.6), (R * 1.02, 0), (R * 0.96, 1.0), (R * 0.84, 1.2), (0, 1.2)], 48, M=FACE, mat="Brass", wear=0.5)

    def seen(turn, high):
        """Tone of the picture in a mirror at a point of the shield."""
        def tone(p):
            s = (p.z + turn * p.y) / R - high + 0.03 * wob(p, 3.0, 7)
            sky = 1.0 - 0.30 * min(1.0, max(0.0, s) * 1.5)
            sea = 0.42 + 0.30 * min(1.0, max(0.0, -s) * 1.6)
            q = min(1.0, max(0.0, (s + 0.035) / 0.07))
            return sea + (sky - sea) * q
        return tone
    for i in range(8):
        a0, a1 = 45 * i + 2.2, 45 * i + 42.8
        (ax, ay), (bx, by) = polar(1, a0)[:2], polar(1, a1)[:2]
        mid = polar(1, 45 * i + 22.5)[:2]

        def flat_(u, v):
            r = R * lerp(0.385, 0.955, v)
            return FACE @ Vector((r * lerp(ax, bx, u), r * lerp(ay, by, u), 5.4 - 3.0 * v))
        broken = k.rich == 0 and i == 3
        k.sheet(flat_, k.n(12, 6), k.n(16, 8), t=0.9, mat="Steel", wear=0.2 if broken else 1.0, sh=seen(0.45 * mid[1] * (1 if i % 2 else -0.6), (0.62 * mid[0]) + (0.16 if i % 2 else -0.14)), jit=0.0)
        a, b = FACE @ Vector(polar(R * 0.36, 45 * i, 6.0)), FACE @ Vector(polar(R * 0.93, 45 * i, 2.0))
        k.sweep([a, b], 0.62, 8, mat=trim)
        if k.rich == 2:
            k.sweep([a + Vector((0.55, 0, 0)), b + Vector((0.55, 0, 0))], 0.32, 6, mat=k.H)
        k.rivet(FACE @ Vector(polar(R * 0.93, 45 * i, 2.0)), (1, 0, 0), 1.4, mat=trim)
    k.lathe([(R * 0.31, 4.6), (R * 0.40, 4.8), (R * 0.41, 6.4), (R * 0.33, 7.4)], 40, closed=True, M=FACE, mat=trim)
    if k.rich:
        k.torus(R * 0.315, 0.75, M=FACE @ T(0, 0, 7.3), seg=44, sides=8, mat=k.H)
    q = [(R * 0.32 * math.cos(math.radians(w)), 5.6 + 4.6 * math.sin(math.radians(w))) for w in np.linspace(0, 90, k.n(14, 6))]
    k.lathe(q, 40, M=FACE, mat="Ice", wear=1.0, sh=seen(-0.18, 0.05), jit=0.0)
    k.torus(R * 0.985, 1.25, M=FACE @ T(0, 0, 0.8), seg=64, sides=10, mat=trim)
    straps(k, 7, -1.0)
    if k.rich == 0:                                          # one mirror is broken, and has been tied over
        for way in (((0.44, 118), (0.58, 126), (0.66, 121), (0.86, 131)), ((0.58, 126), (0.68, 136), (0.84, 141)), ((0.66, 121), (0.80, 118))):
            k.sweep([FACE @ Vector(polar(R * r, a, 5.6 - 3.0 * (r - 0.385) / 0.57)) for r, a in way], 0.17, 5, mat="Slate")
    else:
        for i in range(8 if k.rich == 1 else 16):
            a = 360 * i / (8 if k.rich == 1 else 16)
            k.leaf(FACE @ RZ(a) @ T(R * 0.99, 0, 0) @ RY(90), (6.4 if k.rich == 1 else 9.5) * (1 if i % 2 == 0 or k.rich == 1 else 0.6), glow=False)
    if k.rich == 2:
        k.halo(FACE @ T(0, 0, 10), R * 0.80, 60, t=0.9)
    k.light(6, 0, 0)
    k.tip(11, 0, 0)


# ---------------------------------------------------------------- Clockwright

def boiler_pack(k):
    trim = "Steel" if k.rich == 0 else k.T
    R = 11.5
    k.lathe([(0, -21), (6, -20.6), (10, -18.6), (R, -15), (R, 9), (10, 13), (5.6, 15.6), (0, 16.2)], 40, M=SC(0.82, 1, 1), mat="Brass")
    for z in (-14, -2, 8.4):
        k.lathe([(R - 0.6, -1.2), (R + 0.9, -1.0), (R + 0.9, 1.0), (R - 0.6, 1.2)], 40, closed=True, M=SC(0.82, 1, 1) @ T(0, 0, z), mat=trim)
        for i in range(k.n(16, 8)):
            a = 360 * i / k.n(16, 8)
            k.rivet(Vector(polar(R + 0.9, a, z)) * 1.0 if False else Vector((0.82 * (R + 0.9) * math.cos(math.radians(a)), (R + 0.9) * math.sin(math.radians(a)), z)), polar(1, a), 0.75)
    k.lathe([(3.0, 0), (6.4, 0.2), (6.8, 1.6), (5.6, 2.4), (5.2, 1.6), (0, 1.6)], 28, M=T(9.2, 0, -8) @ X_AXIS, mat=trim)       # fire door
    for i in range(5):
        k.box((0.9, 8, 0.9), (11.0, 0, -11.2 + 1.7 * i), c=0.2, mat="Amber" if k.rich == 0 else k.H)
    k.dial(T(9.6, 0, 3.4) @ RY(82), 4.2, 60, rim=trim)
    for s in (-1, 1):                                        # chimneys
        h = 27 if s > 0 else 22
        if s < 0 and k.rich == 0:
            continue
        k.lathe([(2.2, 9), (2.2, h), (3.4, h + 1), (3.6, h + 3.4), (2.6, h + 4), (1.8, h + 2)], 20, at=(-2, s * 6.4, 0), mat="Steel" if k.rich == 0 else k.T)
        k.ball(3.4, (-2, s * 6.4, h + 3.0), 10, 7, mat="Amber" if k.rich == 0 else k.H)
        k.lathe([(2.0, -0.7), (3.0, -0.5), (3.0, 0.5), (2.0, 0.7)], 18, closed=True, M=T(-2, s * 6.4, 18), mat=trim)
    for s in (-1, 1):
        k.sweep(curve([(4, s * 10, 6), (6, s * 15, 4), (5, s * 16, -6), (4, s * 13.4, -14), (3, s * 9, -18)], 20), 1.3, 9, mat="Brass" if k.rich == 0 else k.T)
        k.gear(5.0, 14, 1.2, hole=0.35, spokes=5, M=T(1, s * 13.0, -4) @ RX(90), mat="Steel")
        k.sweep(curve([(-8, s * 7, 12), (-12, s * 7.6, 6), (-12, s * 7.6, -10), (-8, s * 7, -18)], 12), 1.7, 8, flat=0.28, up=(0, 1, 0), mat="Leather")
    k.lathe([(1.0, 15), (1.0, 18), (2.6, 18.4), (2.6, 19.4), (0, 20)], 14, at=(2, 0, 0), mat="Steel")
    if k.rich == 0:
        k.box((0.9, 9, 7), M=T(8.6, -5.4, -1.0 + 14) @ RZ(-26), c=0.2, mat="Rust")
        k.wind(12, 15, 2.5, 0.4, M=T(-2, 6.4, 0))
    else:
        k.scrollwork(T(10.4, 0, 11.6) @ RY(-24) @ X_AXIS @ RZ(90), 13, 6, k.T, False)
        k.crown(T(0, 0, 13), 7.4, 6, 7 if k.rich == 1 else 11, 40)
        k.torus(5.6, 0.5, M=T(11.0, 0, -8) @ X_AXIS, seg=36, mat=k.H)
        for s in (-1, 1):
            k.vial(T(5.4, s * 9.4, -2), 1.7, 13, mat=k.T)
    if k.rich == 2:
        k.halo(T(-3, 0, 6) @ FACE, 25, 120, a0=180, t=1.1)
    k.light(12, 0, -8)
    k.tip(0, 0, 28)


def helper_arm(k):
    """A third arm, folded, that hands over tools."""
    trim = "Brass" if k.rich == 0 else k.T
    k.box((5, 26, 26), (-6, 0, -8), c=1.6, mat="Leather")
    k.lathe([(0, 0), (8, 0.2), (8.4, 2), (6, 3.4), (0, 3.8)], 32, M=T(-3.8, 0, -8) @ X_AXIS, mat="Steel")
    for i in range(8):
        k.bolt(T(-3.8, 0, -8) @ X_AXIS @ Vector(polar(7, 45 * i, 2.4)), (1, 0, 0), 1.0)
    joints = [Vector((1, 0, -8)), Vector((5, 13, 14)), Vector((9, -5, 30)), Vector((20, -9, 26))]

    def bone_(a, b, r):
        d = (b - a).normalized()
        y = d.cross(Vector((1, 0, 0))).normalized()
        for s in (-1, 1):
            k.sweep([a + y * s * r * 1.15, b + y * s * r * 0.9], [r * 0.52, r * 0.46], 10, mat="Steel")
        k.sweep([a.lerp(b, 0.12) - Vector((r * 1.3, 0, 0)), a.lerp(b, 0.86) - Vector((r * 1.1, 0, 0))], r * 0.62, 10, mat=trim)          # piston
        k.sweep([a.lerp(b, 0.5) - Vector((r * 1.3, 0, 0)), a.lerp(b, 0.97) - Vector((r * 0.9, 0, 0))], r * 0.34, 8, mat="Steel")
        k.coil(tuple(a.lerp(b, 0.2) + Vector((r * 1.2, 0, 0))), tuple(a.lerp(b, 0.8) + Vector((r * 1.1, 0, 0))), r * 0.5, 9, 0.34, mat="Steel" if k.rich < 2 else k.H)
        for f in (0.3, 0.7):
            p = a.lerp(b, f)
            k.sweep([p - y * r * 1.3, p + y * r * 1.3], r * 0.4, 8, mat=trim)
    for a, b, r in zip(joints, joints[1:], (3.0, 2.6, 2.1)):
        bone_(a, b, r)
    for p, r in zip(joints, (4.6, 4.2, 3.4)):
        k.gear(r * 1.35, 14, 1.6, hole=0.35, spokes=5, M=T(*p) @ T(r * 0.9, 0, 0) @ X_AXIS, mat=trim)
        k.lathe([(r * 0.3, -r), (r, -r * 0.8), (r, r * 0.8), (r * 0.3, r)], 22, M=T(*p) @ X_AXIS, mat="Steel")
        k.jewel(T(*p) @ T(r * 1.25, 0, 0) @ X_AXIS, r * 0.42, "dome", "Amber" if k.rich == 0 else k.H, 3)
    wrist = T(*joints[-1]) @ RY(104)
    k.lathe([(0, -2), (3.0, -1.6), (3.2, 1), (2.0, 2.4), (0, 2.8)], 20, M=wrist, mat=trim)
    for i in range(3):                                       # the claw
        m = wrist @ RZ(120 * i)
        k.sweep([m @ Vector(p) for p in ((1.8, 0, 1), (6.4, 0, 4), (7.0, 0, 9.4))], [1.2, 1.1, 1.0], 9, mat="Steel")
        k.ball(2.6, m @ Vector((7.0, 0, 9.6)), 10, 7, mat=trim)
        k.tongue([m @ Vector((7.0, 0, 9)), m @ Vector((6.2, 0, 14)), m @ Vector((1.8, 0, 17.6))], (1.2, 0.95, 0.1), 0.7, "Steel" if k.rich == 0 else k.T)
    for s in (-1, 1):
        k.sweep(curve([(-8, s * 9, 6), (-12, s * 9.6, 2), (-12, s * 9.6, -16), (-8, s * 9, -21)], 12), 1.7, 8, flat=0.28, up=(0, 1, 0), mat="Leather")
    k.sweep(curve([(-1, -8, -12), (6, -10, -2), (4, 4, 8), (6, 9, 14)], 18), 0.9, 8, mat="Brass" if k.rich == 0 else k.H)
    if k.rich == 0:
        k.wind(-1.8, 1.8, 4.2, 0.5, M=aim(joints[1] - joints[0], joints[0].lerp(joints[1], 0.5)))
    else:
        for p, q in ((0.35, 0), (0.75, 0), (0.4, 1), (0.8, 1)):
            a, b = joints[q], joints[q + 1]
            d = (b - a).normalized()
            out = Vector((0, d.z, -d.y)).normalized() * (1 if q == 0 else -1)
            k.leaf(aim(out, a.lerp(b, p) + out * 3) @ RZ(0), 7 if k.rich == 1 else 10.5)
        k.ball(5.5, wrist @ Vector((0, 0, 11)), 14, 10, mat=k.H)
    if k.rich == 2:
        k.halo(wrist @ T(0, 0, 11), 12, 80, t=0.8)
    p = wrist @ Vector((0, 0, 11))
    k.light(*p)
    k.tip(*p)


def metronome(k):
    trim = "Brass" if k.rich == 0 else k.T
    H = k.vary("tower", 31, 0.08)
    body = "Wood" if k.rich < 2 else "Starstone"
    k.box((17, 17, 3.4), (0, 0, -H / 2), c=0.9, mat=body)
    for i in range(4):                                       # three walls and an open front
        if i == 0:
            continue
        m = RZ(90 * i)
        k.plate([(-7.6, -H / 2 + 1.5), (7.6, -H / 2 + 1.5), (3.6, H / 2), (-3.6, H / 2)], 1.2, c=0.3, M=m @ T(5.4, 0, 0) @ RY(-7.4) @ X_AXIS @ RZ(90), mat=body)
    for sx in (-1, 1):
        for sy in (-1, 1):
            k.sweep([(sx * 7.6, sy * 7.6, -H / 2 + 1), (sx * 3.4, sy * 3.4, H / 2)], [1.1, 0.8], 9, mat=trim)
            k.ball(3.0, (sx * 7.6, sy * 7.6, -H / 2 - 2.4), 10, 7, mat=trim)
    k.box((8.6, 8.6, 2), (0, 0, H / 2 + 0.4), c=0.6, mat=body)
    k.lathe([(2.6, H / 2 + 1), (3.4, H / 2 + 2), (1.4, H / 2 + 4), (0, H / 2 + 7)], 16, mat=trim)
    k.box((0.6, 4.4, H * 0.72), (2.2, 0, 0), c=0.2, M=RY(-6), mat="Paper")                        # the scale
    for i in range(13):
        k.box((0.4, 3.4 if i % 3 == 0 else 2.0, 0.35), (2.7, 0, -H * 0.32 + i * H * 0.053), c=0, M=RY(-6), mat="Slate", sh=0.4)
    swing = T(6.2, 0, -H / 2 + 5) @ RX(k.pick("swing", 17, -20, 9))
    k.lathe([(0.55, 0), (0.45, H * 0.98)], 10, M=swing, mat="Steel")
    k.slab([(-3.0, 0), (3.0, 0), (2.0, 4.6), (-2.0, 4.6)], 1.8, 0.4, M=swing @ T(0, 0, H * 0.62) @ RZ(90), mat=trim)
    k.jewel(swing @ T(1.0, 0, H * 0.62 + 2.3) @ X_AXIS, 1.5, "dome", "Amber" if k.rich == 0 else k.H, 0)
    k.gear(4.8, 14, 1.2, hole=0.35, spokes=5, M=T(5.0, 0, -H / 2 + 5) @ X_AXIS, mat="Brass")
    k.gear(2.8, 9, 1.2, hole=0.35, spokes=0, M=T(5.0, 5.9, -H / 2 + 8.4) @ X_AXIS, mat="Steel")
    k.sweep([(0, -8, -H / 2 + 6), (0, -11, -H / 2 + 6)], 0.8, 8, mat="Steel")                      # winding key
    for s in (-1, 1):
        k.torus(1.8, 0.5, M=T(0, -12.4, -H / 2 + 6 + s * 1.9) @ RY(90), seg=16, mat=trim)
    if k.rich == 0:
        k.wind(-1.3, 1.3, 5.0, 0.4, M=T(0, 0, H * 0.26) @ RZ(45) @ SC(1.06, 1.06, 1)) if False else k.box((1.0, 7, 4), M=T(-6.2, 1, 2) @ RY(-7) @ RX(12), c=0.2, mat="Steel")
        k.dial(T(-7.6, 0, -8) @ RY(-97), 2.6, 60)
    else:
        for i in (1, 2, 3):
            k.scrollwork(RZ(90 * i) @ T(6.4, 0, -1) @ RY(-7.4) @ X_AXIS @ RZ(90), 7, 11, k.T)
        k.crown(T(0, 0, H / 2 + 0.6), 3.8, 4, 7 if k.rich == 1 else 11, 48, a0=45)
        k.crown(T(0, 0, -H / 2 - 0.6), 9.4, 4, 5.5 if k.rich == 1 else 8, 80, a0=45, turn=180)
    if k.rich == 2:
        for a in (-34, -17, 0) if k.pick("swing", 17, -20, 9) > 0 else (34, 17, 0):
            m = T(6.2, 0, -H / 2 + 5) @ RX(a)
            raw(k, [m @ Vector((0.4, 0, z)) for z in np.linspace(H * 0.35, H * 0.98, 5)], [0.15, 0.4, 0.5, 0.3, 0.05], k.n(6, 4), mat=k.H)
        k.halo(T(0, 0, 4) @ RX(9), 16, 90, t=0.9)
    k.light(8, 0, 6)
    k.tip(8, 0, 10)


def cog_buckler(k):
    trim = "Brass" if k.rich == 0 else k.T
    R = k.vary("cog", 21.5, 0.06)
    teeth = k.pick("teeth", 18, 14, 24)
    k.gear(R, teeth, 3.2, hole=0.36, spokes=6, M=FACE, mat="Steel")
    k.lathe([(0, -2.8), (R * 0.72, -2.4), (R * 0.72, -1.2), (0, -0.9)], 40, M=FACE, mat="Rust" if k.rich == 0 else "Starstone" if k.rich == 2 else "Slate")
    for i in range(3):                                       # three wheels in mesh on its face
        a = 120 * i + 30
        m = FACE @ T(*polar(R * 0.44, a, 3.4)) @ RZ(8 * i)
        k.gear(R * 0.30, 12, 1.8, hole=0.36, spokes=4, M=m, mat=trim if i % 2 == 0 or k.rich else "Brass")
        k.lathe([(0, 0.8), (1.8, 0.9), (1.7, 2.4), (0, 3.0)], 14, M=m, mat="Steel" if k.rich == 0 else k.H)
    k.gear(R * 0.17, 8, 2.2, hole=0.4, spokes=0, M=FACE @ T(0, 0, 3.6), mat="Steel")
    k.lathe([(1.4, 3), (3.4, 3.8), (3.0, 6.0), (1.2, 7.4), (0, 8.6)], 20, M=FACE, mat=trim)
    k.lathe([(R * 0.70, 1.2), (R * 0.80, 1.4), (R * 0.80, 2.8), (R * 0.70, 3.2)], 56, closed=True, M=FACE, mat=trim)
    for i in range(9):
        k.bolt(FACE @ Vector(polar(R * 0.75, 40 * i, 2.8)), (1, 0, 0), 1.15)
    straps(k, 7, -1.6)
    if k.rich == 0:
        k.sweep([FACE @ Vector(polar(R * f, 200 + 8 * math.sin(f * 20), 1.9)) for f in (0.74, 0.82, 0.9, 0.97)], 0.25, 5, mat="Slate")
        k.wind(-1.5, 1.5, 1.0, 0.3) if False else k.box((1.0, 6, 9), M=T(2.0, R * 0.60, R * 0.55) @ RX(-45), c=0.3, mat="Rust")
    else:
        n = teeth // 2 if k.rich == 1 else teeth
        for i in range(n):                                   # flames between the teeth
            k.leaf(FACE @ RZ(360 * (i + 0.0) / n) @ T(R * 0.88, 0, 0) @ RY(90), 8 if k.rich == 1 else 11.5 if i % 2 == 0 else 8.5, glow=False)
        k.torus(R * 0.75, 0.42, M=FACE @ T(0, 0, 3.4), seg=60, mat=k.H)
        k.jewel(FACE @ T(0, 0, 7.6), 2.4, "star", k.H, 3)
    if k.rich == 2:
        k.lathe([(R * 0.83, 3.4), (R * 0.87, 3.2), (R * 0.87, 4.4), (R * 0.83, 4.6)], 60, closed=True, M=FACE, mat=k.T)
        k.halo(FACE @ T(0, 0, 9.6), R * 0.66, 60, t=0.9)
    k.light(8, 0, 0)
    k.tip(10, 0, 0)


OFFHANDS = {"PocketOrrery": pocket_orrery, "BottledStorm": bottled_storm, "TideMirror": tide_mirror, "Astrolabe": astrolabe,
            "PortholeShield": porthole_shield, "HullShield": hull_shield, "ScallopShield": scallop_shield, "HandBell": hand_bell,
            "BoltCase": bolt_case, "FloatNet": float_net, "Spyglass": spyglass, "SignalFlags": signal_flags,
            "Censer": censer, "MatchBandolier": match_bandolier, "SnufferCone": snuffer_cone, "MirrorBuckler": mirror_buckler,
            "BoilerPack": boiler_pack, "HelperArm": helper_arm, "Metronome": metronome, "CogBuckler": cog_buckler}
