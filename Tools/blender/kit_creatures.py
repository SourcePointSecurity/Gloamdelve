"""Wizard, foes and bosses. One function per mesh in GloamMeshList.inl; sizes are fitted afterwards.

Everything faces +X. Limbs hang down from Z = 0. Parts used on both sides are symmetric in Y, or nearly so.
BODIES at the end holds suggested joint offsets, used only for the assembled renders.
"""
import math

from mathutils import Vector

from kit_common import (RX, RY, RZ, SC, T, aim, arc_band, curve, lerp, polar, smooth01, table, wob)

XAXIS = RY(90)      # turns a lathe so that its height runs along +X


def oval(kx, ky):
    return lambda p: (p.x * kx, p.y * ky, p.z)


def cone(k, at, direction, r, h, seg=6, **kw):
    kw.setdefault("ang", 70)
    k.lathe([(r, 0), (r * 0.62, h * 0.5), (0, h)], seg, M=aim(direction, at), **kw)


def tick_band(k, r, w, h, z, n, M=None, seg=20, mat="Brass"):
    M = M or T()
    k.ring(r, w, h, M=M @ T(0, 0, z), seg=seg, c=min(w, h) * 0.2, mat=mat)
    k.ticks(r, n, (0.8, r * 0.05, h * 0.6), z, M=M, mat=mat, sh=0.5)


# ---------------------------------------------------------------- Wizard

def SM_WizTorso(k):
    k.lathe([(16, 0), (18, 3), (17.5, 14), (20, 34), (20, 46), (14, 54), (8, 58), (7, 61)], 18, warp=oval(0.80, 1.0), sh=0.85)

    def mantle(u, v):                                         # short cape with a scalloped hem
        a = u * math.tau
        r = table([7.5, 13, 20.5, 25, 26.4], v)
        z = table([60, 57, 51, 41, 31], v) + (1.8 * math.cos(a * 8) - 2.5 * abs(math.sin(a)) * 0) * v ** 3
        r *= 1 + 0.035 * math.cos(a * 8) * v
        return (r * 0.79 * math.cos(a), r * math.sin(a), z)
    k.sheet(mantle, 40, 7, t=1.6, wrap=True, sh=lambda p: 0.72 + 0.30 * smooth01((p.z - 28) / 30))
    k.sweep([(26.5 * 0.80 * (1 + 0.035 * math.cos(a * 8)) * math.cos(a), 26.7 * (1 + 0.035 * math.cos(a * 8)) * math.sin(a),
              31.2 + 1.8 * math.cos(a * 8)) for a in [math.tau * i / 48 for i in range(49)]], 1.0, 4, mat="Brass")
    # Tall split collar.
    k.sheet(lambda u, v: ((9 + 4 * v) * math.cos(math.radians(lerp(38, 322, u))) - 1,
                          (9 + 4 * v) * math.sin(math.radians(lerp(38, 322, u))), 55 + 8 * v), 14, 2, t=1.4, sh=0.95)
    k.lathe([(17.6, -3), (18.6, -2.4), (18.6, 2.4), (17.6, 3)], 20, (0, 0, 6), closed=False, warp=oval(0.82, 1.0), mat="Slate", sh=0.7)
    k.ring(5, 1.6, 2.2, M=T(15.6, 0, 6) @ XAXIS, seg=14, mat="Brass")
    k.box((1.2, 9, 1.2), (16.4, 0, 6), c=0, mat="Brass")
    for i in range(3):
        k.rivet((16.4 + 0.5 * i, 0, 14 + 7 * i), (1, 0, 0), 1.7)
    # Chart case across the back: this side faces the camera most of the time.
    m = T(-16.5, 0, 25) @ RX(42)
    k.lathe([(4.6, -23), (5, -22), (5, 22), (4.6, 23)], 10, M=m, mat="Shell", sh=0.75, ang=50)
    for z in (-21, -7, 7, 21):
        k.lathe([(5.6, -1.8), (5.6, 1.8)], 10, M=m @ T(0, 0, z), mat="Brass", sh=0.9)
    k.ball((9, 9, 5), M=m @ T(0, 0, 23), seg=10, rows=4, mat="Brass")


def SM_WizSkirt(k):
    fold = lambda a, t: 1 + 0.075 * max(0, 1 - 2.2 * abs(t - 0.42)) * math.cos(a * 9 + 0.4) + 0.02 * math.cos(a * 4)
    k.lathe([(15.5, 0), (18, -4), (20, -16), (23, -34), (27, -56), (31, -74), (31.6, -78), (29.5, -77.5), (24, -56), (17, -30),
             (0, -28)], 45, lobe=fold, warp=oval(0.94, 1.0), sh=lambda p: 0.98 - 0.25 * smooth01(-p.z / 78))
    # Hem band, sash tails front and back, hip pouch.
    k.sweep([(31.6 * 0.94 * math.cos(a) * (1 + 0.012 * math.cos(a * 9)), 31.8 * math.sin(a), -73.6)
             for a in [math.tau * i / 40 for i in range(41)]], 1.0, 4, mat="Brass", sh=0.85)
    for s, w in ((1, 11), (-1, 9)):
        k.sheet(lambda u, v, s=s, w=w: (s * (lerp(17.5, 30, v ** 1.15) + 0.4), (u - 0.5) * w * (1 + 0.35 * v),
                                        -2 - 58 * v - (3.5 if 0.2 < u < 0.8 else 0) * v), 4, 6, t=1.4, mat="Slate", sh=0.95)
        k.box((1.8, w * 1.36, 2), M=T(s * 29.8, 0, -57) @ RY(-s * 14), c=0.3, mat="Brass")
    k.box((9, 7, 11), M=T(4, -21.5, -11) @ RX(-10), c=2, sh=0.75)
    k.box((9.6, 2, 5), M=T(4, -25.4, -8.5) @ RX(-10), c=0.7, sh=0.95)
    k.rivet((4, -26.8, -10), (0, -1, 0), 1.2)
    for i in range(3):
        k.torus(3.2, 0.7, M=T(-2 + 3 * i, 21.5 + 0.4 * i, -10 - 3 * i) @ RX(80) @ RY(18 * i), seg=10, sides=4, mat="Brass")


def SM_WizHead(k):
    k.ball((25, 23, 27), (-1, 0, 19), 16, 11, sh=0.82, bump=lambda d: 1 + 0.05 * max(0, d.x) * (d.z < 0.1) - 0.05 * abs(d.y) ** 3)
    k.tube(5.5, 8, (-2, 0, 0), seg=10, sh=0.6)
    k.hull([(10, 0, 22.5), (10.5, -2.6, 14.5), (10.5, 2.6, 14.5), (15, 0, 15), (13.5, 0, 17.5), (9, 0, 13.5)], sh=0.9)
    for s in (-1, 1):
        k.torus(4.1, 0.75, M=T(10.6, s * 4.8, 20.6) @ RZ(s * 14) @ XAXIS, seg=14, sides=5, mat="Brass")
        k.lathe([(3.7, -0.4), (2.6, 0.5), (0, 0.9)], 10, M=T(10.6, s * 4.8, 20.6) @ RZ(s * 14) @ XAXIS, mat="Amber", sh=0.6)
        k.sweep(curve([(11.6, s * 1.6, 24.8), (11.2, s * 6, 26.4), (7.5, s * 10, 25)], 6), [0.9, 1.5, 0.6], 5, sh=1.0)
        k.ball((3, 2.6, 6.4), (-1, s * 12.0, 18.5), 6, 5, sh=0.8)
        k.sweep([(9.6, s * 8.8, 21), (0, s * 12.4, 21)], 0.45, 4, mat="Brass")
    # Beard: long tapering locks that meet in one point.
    for y, l, r in ((0, 12.5, 4.2), (-4.2, 9, 3.6), (4.2, 9, 3.6), (-7.6, 6, 3), (7.6, 6, 3)):
        k.sweep(curve([(7.5 - abs(y) * 0.5, y, 13.5), (11 - abs(y) * 0.55, y * 0.85, 13.5 - l * 0.45), (9.5 - abs(y) * 0.4, y * 0.45, 13.8 - l)], 6),
                [r * 0.8, r, 0.5], 6, sh=1.0, tip=True)
    k.ball((21.5, 22.5, 12.5), (-1.5, 0, 27), 14, 6, mat="Slate", sh=0.8)      # skull cap under the hood


def SM_WizHood(k):
    def cowl(u, v):
        a = math.radians(lerp(-136, 136, u))
        up = v * math.pi / 2
        r = math.cos(up) ** 0.72
        flare = 1 + 0.20 * (1 - v) ** 3
        x = -1.5 - 17 * r * math.cos(a) * flare
        side = abs(u - 0.5) * 2
        return (x + 3.0 * side ** 4 * (1 - v) + 1.5 * v, 16.6 * r * math.sin(a) * flare, 1 + 37 * math.sin(up) + 1.6 * math.cos(u * 25) * (1 - v) ** 4)
    k.sheet(cowl, 22, 11, t=1.8, sh=lambda p: 0.75 + 0.25 * smooth01(p.z / 34))
    # The point sags to the back and ends in a brass bob.
    k.sweep(curve([(6, 0, 34.5), (-3, 0, 38.5), (-14, 0, 36.5), (-20, 0, 27)], 9), [7, 7.6, 5.2, 2.2], 9, sh=0.95)
    k.ball((5, 5, 5.5), (-20.4, 0, 24.5), 8, 5, mat="Brass")
    rim = []
    for i in range(25):                                       # rolled brim round the face
        u = i / 24
        a = u * math.pi
        rim.append((10.5 + 2.4 * math.sin(a), 15.2 * math.cos(a) * (1 + 0.10 * math.sin(a * 2) ** 2), 3 + 36 * math.sin(a) ** 0.75))
    k.sweep(rim, [1.6, 2.2, 2.4, 2.2, 1.6], 6, sh=1.0)
    k.ring(3.4, 1.2, 1.2, M=T(14.6, 0, 38.6) @ RY(70), seg=12, mat="Brass")


def hand(k, z, s=1.0, mat="Shell", sh=0.9):
    """Loosely curled hand whose palm centre is at z."""
    k.ball((8 * s, 5.6 * s, 9 * s), (0.4, 0, z), 9, 6, mat=mat, sh=sh)
    for i in range(4):
        x = (-3 + 2.1 * i) * s
        k.sweep(curve([(x, 0, z - 3 * s), (x + 0.6, 1.0 * s, z - 7 * s), (x + 0.4, 0, z - 9.4 * s)], 4), [1.25 * s, 0.9 * s], 5, mat=mat, sh=sh)
    k.sweep([(3.4 * s, 0, z + 1), (5.6 * s, 0.6, z - 3 * s), (5.2 * s, 0.6, z - 6 * s)], [1.4 * s, 0.9 * s], 5, mat=mat, sh=sh)


def SM_WizArm(k):
    fold = lambda a, t: 1 + 0.05 * math.cos(a * 6) * smooth01(t * 2) * (t < 0.75)
    k.lathe([(0, 0), (5, -0.8), (7.6, -5), (7, -14), (6, -26), (7, -37), (8.8, -44.5), (8.2, -45.5), (5, -40), (0, -38)], 18, lobe=fold,
            sh=lambda p: 0.98 - 0.2 * smooth01(-p.z / 45))
    k.torus(8.7, 0.7, (0, 0, -43.2), seg=18, sides=4, mat="Brass")
    k.lathe([(3.1, -46), (3.4, -38)], 8, mat="Shell", sh=0.7)
    hand(k, -48.6, 0.98)


def SM_WizLeg(k):
    k.lathe([(0, 0), (6, -0.6), (7.6, -6), (6.6, -26), (5.6, -40), (6, -46)], 12, sh=0.75)
    k.lathe([(6.4, -40), (9.4, -42), (10, -47), (7, -51), (5.8, -60), (6.2, -70), (6.6, -74), (0, -76)], 14, mat="Slate", sh=0.85)
    k.lathe([(7.5, -53), (7.5, -50.8)], 12, mat="Brass")

    def foot(p):
        t = smooth01((p.x + 10) / 20)
        return (p.x, p.y * lerp(0.80, 1.0, t), p.z if p.z < -75 else -75 + (p.z + 75) * lerp(1.0, 0.55, t))
    k.box((20, 12.5, 10), (0, 0, -73), c=3.2, mat="Slate", warp=foot, ang=70)
    k.box((19.6, 12, 2), (0, 0, -79), c=0.6, mat="Slate", sh=0.5, warp=foot)


def lantern(k, z, h, r, seg=10, ribs=4):
    """Hero lantern hanging below z: ring, cap, glass, base."""
    k.torus(r * 0.42, r * 0.09, M=T(0, 0, z - r * 0.5) @ RX(90), seg=14, sides=5, mat="Brass")
    k.lathe([(r * 0.2, -r * 0.85), (r * 0.5, -r * 1.05), (r * 1.0, -r * 1.42), (r * 1.0, -r * 1.55), (r * 0.6, -r * 1.55)], seg + 4,
            (0, 0, z), mat="Brass")
    top, low = z - r * 1.55, z - h
    k.lathe([(r * 0.45, low + r * 0.3), (r * 0.72, low + (top - low) * 0.35), (r * 0.66, low + (top - low) * 0.7), (r * 0.4, top)], seg,
            mat="Amber", ang=80)
    k.lathe([(r * 0.55, low), (r * 0.9, low + r * 0.08), (r * 0.86, low + r * 0.34), (r * 0.5, low + r * 0.42)], seg + 4, mat="Brass", sh=0.9)
    for i in range(ribs):
        k.sweep(curve([(r * 0.8, 0, low + r * 0.3), (r * 0.97, 0, (low + top) / 2), (r * 0.86, 0, top)], 5), r * 0.075, 4,
                M=RZ(360 / ribs * i + 45), mat="Brass")


def SM_WizLantern(k):
    lantern(k, 0, 36, 11)
    k.ring(10.6, 1.2, 1.4, (0, 0, -25.5), seg=18, mat="Brass", sh=0.85)


def SM_HeldLampstaff(k):
    k.sweep([(0.7 * math.sin(i * 1.1), 0.7 * math.cos(i * 0.8), -80 + 13 * i) for i in range(10)], [2.0, 2.3, 2.1, 2.4], 8, mat="Cloth", sh=0.8)
    k.lathe([(0, -85), (1.6, -78), (2.8, -73), (2.6, -69)], 8)
    for z in (-20, 8):
        k.lathe([(2.6, -2), (3.2, 0), (2.6, 2)], 8, (0, 0, z), sh=0.9)
    k.sweep([(2.7 * math.cos(i * 0.9), 2.7 * math.sin(i * 0.9), -17 + 0.95 * i) for i in range(24)], 0.55, 4, mat="Shell", sh=0.7)
    # Head: a lamp drop inside two leaning crescents that almost close.
    k.lathe([(2.6, 34), (4.2, 38), (3.4, 42), (6.5, 46), (6, 48)], 10)
    k.lathe([(0, 46), (5.4, 50), (7.4, 57), (5.4, 66), (2, 72), (0, 74)], 12, mat="Amber", ang=80)
    for i, a in enumerate((0, 90)):
        pts = arc_band(10.6, 13, -62, 200 if i == 0 else 150, 18)
        k.plate(pts, 1.8, M=T(0, 0, 60) @ RZ(a) @ RX(90) @ RZ(0 if i == 0 else 60), c=0.4)
    k.lathe([(1.2, 72), (2.2, 75), (1, 80), (0, 85)], 8)


def SM_HeldBrassRod(k):
    k.lathe([(0, -45), (2.6, -43), (3.4, -40), (2.2, -36), (1.7, -33)], 10, sh=0.9)
    k.lathe([(1.8, -34), (2.1, -8), (1.6, 0), (1.5, 24)], 10, mat="Slate", sh=0.9)
    k.sweep([(1.9 * math.cos(i * 0.8), 1.9 * math.sin(i * 0.8), -32 + 0.72 * i) for i in range(34)], 0.45, 4)
    for z in (-8, 2, 24):
        k.lathe([(1.8, -1.6), (3.2, 0), (1.8, 1.6)], 10, (0, 0, z))
    # Three fins wrap a glowing bead.
    k.ball((5.2, 5.2, 9), (0, 0, 33), 8, 6, mat="Amber")
    for i in range(3):
        k.sweep(curve([(1.4, 0, 24), (5.4, 0, 30), (5.0, 0, 37), (0.6, 0, 43)], 8), [0.7, 1.0, 0.5], 5, M=RZ(120 * i) @ T(), flat=0.6)
    k.lathe([(1.3, 41), (0.8, 43), (0, 45)], 8)
    k.torus(5.5, 0.5, (0, 0, 33), seg=16, sides=4)


def SM_HeldTuningFork(k):
    k.lathe([(0, -55), (3.6, -52), (4.4, -48), (2.4, -44), (2, -40)], 10)
    k.lathe([(2.2, -41), (3.2, -34), (3.1, -14), (2.4, -8)], 8, mat="Cloth")
    for i in range(6):
        k.torus(3.1, 0.55, (0, 0, -36 + 4.6 * i), seg=8, sides=4, mat="Shell", sh=0.7)
    k.lathe([(2.4, -9), (4.6, -6), (4.6, -3), (3, 0)], 10)
    fork = [(0, 0), (2.8, 2), (10.4, 11), (12, 20), (11.5, 53), (9.8, 55), (8.2, 53), (8.2, 21), (6.2, 14), (0, 8.6)]
    pts = fork + [(-x, z) for x, z in reversed(fork[1:-1])]
    k.plate(pts, 5, M=RZ(90) @ RX(90), c=1.0)
    for s in (-1, 1):
        for z in (28, 34, 40, 46):
            k.box((5.8, 3.6, 1), (0, s * 10, z), c=0, sh=0.55)
    # A slack string of light between the prongs.
    k.sweep(curve([(0, -9, 24), (0, 0, 19), (0, 9, 24)], 7), 0.7, 5, mat="Amber")
    k.box((10, 3, 3), (0, 0, 4), c=0.8, sh=0.9)


def SM_HeldLens(k):
    m = T(0, 0, 9) @ XAXIS
    k.ring(18, 3, 5, M=m, seg=30, c=0.9, mat="Brass")
    k.lathe([(0, -2.6), (9, -1.8), (15.6, -0.4), (15.6, 0.4), (9, 1.8), (0, 2.6)], 24, M=m)
    for s in (-1, 1):
        k.ticks(16.4, 24, (1.8, 0.6, 0.6), s * 2.6, long_every=6, M=m, mat="Brass", sh=0.5)
    k.lathe([(2.4, -13), (3.6, -11), (3, -8.6)], 10, mat="Brass")
    k.lathe([(1.8, -26), (3.2, -23), (2.4, -17), (2.4, -12)], 10, mat="Cloth")
    k.ball((5, 5, 3.4), (0, 0, -25.2), 8, 4, mat="Brass")
    for a in (35, 145):                                       # hinged spare lenses
        p = polar(17.5, a)
        k.ring(3.6, 1, 8, M=T(0, p[0] * 0.80, 9 + p[1] * 0.80) @ XAXIS, seg=12, mat="Brass", sh=0.85)


def SM_HeldTideGlobe(k):
    k.ball(26, seg=20, rows=12, sh=0.9)
    # A standing wave runs round the glass.
    k.sheet(lambda u, v: ((13.1 + 0.9 * math.sin(v * math.pi)) * math.cos(u * math.tau) * math.cos((v - 0.5) * 0.9 - 0.25 + 0.22 * math.sin(3 * u * math.tau)),
                          (13.1 + 0.9 * math.sin(v * math.pi)) * math.sin(u * math.tau) * math.cos((v - 0.5) * 0.9 - 0.25 + 0.22 * math.sin(3 * u * math.tau)),
                          13.4 * math.sin((v - 0.5) * 0.9 - 0.25 + 0.22 * math.sin(3 * u * math.tau))), 30, 4, t=0.6, wrap=True, mat="Teal")
    k.ring(15, 1.5, 3, M=RX(90) @ RZ(0), seg=28, c=0.4, mat="Brass")
    k.ticks(15, 18, (0.5, 0.7, 1.8), M=RX(90), mat="Brass", sh=0.5)
    for s in (-1, 1):
        k.lathe([(4.4, 0), (3.4, 1.6), (0, 2.4)], 10, M=RX(90 - 90 * s) @ T(0, 0, 12.6), mat="Brass")


def SM_HeldLogbook(k):
    m = T(0, -1, 0) @ RY(90) @ RZ(90)
    k.book((28, 37, 7.6), m, 0.95)
    for s in (-1, 1):
        for y in (-1, 1):
            k.box((5, 5, 1.2), M=m @ T(11.7, y * 16.2, s * 3.9), c=0.4, mat="Brass")
    # Tide-line stain, strap and seal on both covers.
    k.box((3.6, 38, 8.6), M=m @ T(5, 0, 0), c=0.6, mat="Slate", sh=0.8)
    for s in (-1, 1):
        k.ring(5, 1.4, 1.2, M=m @ T(-3.5, 0, s * 4.2), seg=16, mat="Brass")
        k.box((1.2, 8.6, 1.0), M=m @ T(-3.5, 0, s * 4.2), c=0, mat="Brass")
        k.ball((3.4, 3.4, 1.8), M=m @ T(-3.5, 0, s * 4.1), seg=8, rows=4, mat="Amber")
    k.box((0.4, 0.4, 0.4), M=m @ T(-1, 0, 4.9), c=0, mat="Brass")
    k.box((0.4, 0.4, 0.4), M=m @ T(-1, 0, -4.9), c=0, mat="Brass")


# ---------------------------------------------------------------- Siltling

def SM_SiltlingBody(k):
    def lump(d):
        return 1 + 0.10 * wob(d, 0.55, 3) + 0.14 * max(0, d.x) * (1 - abs(d.y)) - 0.12 * max(0, -d.x) * abs(d.y)
    k.ball((66, 54, 27), (0, 0, -1), 18, 10, bump=lump, sh=lambda p: 0.72 + 0.012 * p.z, ang=50)
    # Mismatched wreckage pressed into the back in overlapping rows: shell, slate, one stray cog.
    rows = ((19, 24, 3, "Shell"), (6, 28, 4, "Slate"), (-8, 26, 3, "Shell"), (-21, 19, 3, "Slate"))
    for i, (x, half, n, mat) in enumerate(rows):
        for c in range(n):
            mid = (c - (n - 1) / 2) * 2.25 / n
            wide, slide, tilt = 1.30 / n, k.rng.uniform(-2.5, 2.5), k.rng.uniform(0.10, 0.26)

            def shard(u, v, x=x, half=half, mid=mid, wide=wide, slide=slide, tilt=tilt):
                a = mid + (u * 2 - 1) * wide * (1 - 0.45 * v ** 3)
                lift = 1 + tilt * v
                return (x + 8 + slide - (20 - 5 * (u * 2 - 1) ** 2) * v - 7 * (1 - math.cos(a)),
                        half * math.sin(a) * lift, 15.6 * math.cos(a) ** 0.8 * lift - 1.5 - 0.07 * abs(x))
            k.sheet(shard, 4, 3, t=2.4, mat=mat if (c + i) % 4 else "Silt", sh=k.rng.uniform(0.75, 1.0), ang=35)
    k.gear(8, 8, 2.6, M=T(-4, 11, 16) @ RX(-30), mat="Brass", spokes=3)
    for x, y, s in ((28.5, 0, 5.5), (25, -10, 4), (25, 10, 4)):
        k.ball((s, s, s), (x + 2, y, 8), 7, 5, mat="Teal")
        k.sheet(lambda u, v, x=x, y=y, s=s: (x + 1 + s * 0.8 * math.cos(lerp(-1.4, 1.4, u)), y + s * 0.8 * math.sin(lerp(-1.4, 1.4, u)), 8 + s * (0.25 + 0.35 * v)),
                5, 1, t=1.3)
    for s in (-1, 1):
        for x in (18, -16):
            k.ball((15, 13, 12), (x, s * 22, -2), 8, 6, sh=0.8)
        k.sweep(curve([(-26, s * 6, 2), (-34, s * 10, 7), (-38, s * 8, 13)], 5), [3, 2, 0.8], 5, mat="Shell")


def SM_SiltlingLeg(k):
    k.ball((10, 10, 9), (0, 0, -4.4), 8, 6, mat="Silt")
    k.sweep(curve([(0, 0, -3), (2.0, 0, -11), (1.6, 0, -17)], 5), [3.6, 3.2, 2.8], 7, sh=0.9)
    k.lathe([(2.2, -2.6), (3.9, 0), (2.2, 2.6)], 7, (1.6, 0, -17), sh=0.75, ang=60)
    k.sweep(curve([(1.6, 0, -17), (0.2, 0, -25), (1.0, 0, -31)], 6), [3.0, 2.0, 0.9], 6, tip=True)
    cone(k, (-0.8, 0, -20), (-1, 0, 0.5), 1.4, 4.4, 5)


def SM_SiltlingJaw(k):
    # Two hooked pincers and a glowing gullet between them.
    k.ball((15, 18, 14), (-6, 0, 0), 12, 7, sh=0.9)
    for s in (-1, 1):
        k.sweep(curve([(-9, s * 9, 0), (0, s * 15, 0.5), (9, s * 12, 0), (14, s * 3.4, -1)], 9), [4.6, 4.2, 3, 0.8], 7, mat="Shell", flat=0.8)
        for i, t in enumerate((0.45, 0.62, 0.78)):
            p = curve([(-9, s * 9, 0), (0, s * 15, 0.5), (9, s * 12, 0), (14, s * 3.4, -1)], 41)[int(t * 40)]
            cone(k, p, (-0.2, -s, 0), 1.7, 6.5 - i, 5, mat="Shell")
    for z, y in ((5, -4), (5, 4), (-5, 0)):
        cone(k, (0, y, z * 0.7), (1, 0, z * 0.05), 2, 7, 5, mat="Shell")


# ---------------------------------------------------------------- Brass Usher

def SM_UsherBody(k):
    # A boiler in a drowned waistcoat: broad above, narrow hips, coat tails behind.
    k.lathe([(12, 0), (17, 3), (17, 10), (15, 15), (20, 24), (27, 42), (29, 56), (26, 67), (15, 75), (13, 82)], 20,
            warp=oval(0.76, 1.0), sh=0.92, ang=45)
    k.lathe([(15.8, 12), (18.2, 13), (18.2, 19), (17.4, 20)], 22, warp=oval(0.80, 1.0), mat="Cloth", sh=0.9)
    m = T(20.5, 0, 48) @ RY(78)
    k.ring(12.5, 3, 5, M=m, seg=18, sh=0.95)           # furnace window with three bars
    k.lathe([(9.6, -1), (7, 1.4), (0, 2)], 16, M=m, mat="Amber", sh=0.8)
    for y in (-4.6, 0, 4.6):
        k.box((19 - abs(y) * 0.8, 1.7, 2), M=m @ T(0, y, 2.4), c=0.3, sh=0.75)
    for s in (-1, 1):
        # Lapels and a double row of studs.
        k.sheet(lambda u, v, s=s: (lerp(12, 20.5, smooth01(v)) + 1.4 * u, s * (4 + lerp(12, 8, v) * u + 5 * v), 72 - 26 * v - 5 * u), 3, 5, t=1.6,
                mat="Cloth", sh=0.95)
        for i in range(3):
            k.rivet((21 - 3.6 * i, s * 8.5, 31 - 6.5 * i), (1, 0, -0.35), 2.2)
        # Shoulder caps like upturned saucers with fringe.
        c = T(0, s * 28, 63) @ RX(-s * 18)
        k.lathe([(15, -3), (16, 0), (12, 5), (5, 8), (0, 8.6)], 16, M=c @ SC(0.95, 0.72, 1), sh=0.95)
        for i in range(7):
            a = math.radians(-90 + 30 * i) * 1.0 + (0 if s > 0 else math.pi) + math.pi / 2
            k.box((2.6, 2.6, 7), M=c @ T(14 * math.cos(a), 10 * math.sin(a), -5.5), c=0, sh=0.8)
        # Tails: heavy wet cloth, split at the back.
        k.sheet(lambda u, v, s=s: (-13 - 6 * v ** 1.4 - 2 * math.sin(u * 3.1), s * (1 + 15 * u) * (1 + 0.12 * v), 20 - 19.5 * v + 2.5 * u * v), 4, 4, t=1.8,
                mat="Cloth", sh=0.85)
    # Exhaust pipes and a pressure drum on the back, seen from the camera side.
    k.lathe([(9, -12), (10.5, -10), (10.5, 10), (9, 12)], 14, M=T(-18, 0, 50) @ RX(90), sh=0.85)
    for y in (-12.5, 12.5):
        k.ring(11.3, 3, 2.4, M=T(-18, y * 0.62, 50) @ RX(90), seg=14, sh=0.7)
        k.sweep(curve([(-18, y * 0.5, 58), (-18, y * 0.8, 69), (-20, y, 79)], 5), [2.6, 2.6, 3.4], 7, sh=0.9)
    k.lathe([(13, 77), (15.5, 78.5), (15.5, 81), (13, 82.4), (0, 82.4)], 16, sh=0.8)


def SM_UsherHead(k):
    # No face: a lantern-slotted drum under a flat brimmed cap, with a winding key above.
    k.lathe([(6, 0), (9, 2), (12, 5), (13, 9), (13, 25), (12, 28)], 18, sh=0.9)
    k.lathe([(11.6, 8), (11.6, 26)], 16, mat="Amber", sh=0.55)
    for i in range(5):                                        # tall eye slits in front
        a = -44 + 22 * i
        k.box((1.4, 2.0, 11 - abs(i - 2) * 2.2), M=RZ(a) @ T(12.8, 0, 17), c=0, mat="Amber")
        k.box((2, 1.4, 15), M=RZ(a + 11 if i < 4 else -55) @ T(13.2, 0, 17), c=0.3, sh=0.85)
    k.lathe([(13, 7), (14.6, 8), (14.6, 10), (13, 11)], 18, sh=0.75)
    k.lathe([(13, 25.5), (17, 26), (17, 27.8), (13.4, 29), (14.4, 35), (13, 37), (0, 37.6)], 20, sh=0.98)
    k.lathe([(14.4, 29), (15, 30), (15, 32.4), (14.5, 33)], 18, mat="Cloth")
    for s in (-1, 1):
        k.lathe([(5, 0), (5, 2), (3, 3.6), (0, 3.6)], 10, M=T(0, s * 12.4, 17) @ RX(-s * 90), sh=0.85)
    # The key turns on its own.
    k.tube(1.6, 5, (0, 0, 37), seg=6)
    for s in (-1, 1):
        k.ring(4, 1.6, 2, M=T(0, s * 4.3, 40.2) @ RY(90), seg=12, c=0.3)


def SM_UsherArm(k):
    k.ball((17, 17, 15), (0, 0, -7.5), 12, 8, sh=0.95)
    k.lathe([(4.6, -12), (4.6, -36)], 10, sh=0.7)
    for i in range(4):
        k.torus(5.6, 1.3, (0, 0, -16 - 5 * i), seg=12, sides=5, sh=0.85)
    k.lathe([(5, -33), (7, -35), (7, -40), (5, -42)], 12, sh=0.8)
    k.lathe([(6, -40), (9.4, -46), (9.8, -58), (8, -64), (6, -65)], 14, sh=0.95)
    k.lathe([(10, -60.5), (10, -56)], 14, mat="Cloth")        # sodden cuff
    k.rivet((9.4, 0, -50), (1, 0, 0.1), 1.8)
    k.rivet((-9.4, 0, -50), (-1, 0, 0.1), 1.8)
    # Three blunt fingers and a thumb.
    k.box((9, 11, 7), (0, 0, -67), c=2, sh=0.8)
    for y in (-3.8, 0, 3.8):
        k.box((4.4, 3.2, 7), (2.4, y, -72.6), c=0.8, sh=0.95)
        k.box((4, 3, 5), M=T(1.2, y, -77.4) @ RY(16), c=0.8, sh=0.85)
    k.box((3.4, 4, 8), M=T(-4, 0, -72.5) @ RY(-14), c=0.8)


def SM_UsherLeg(k):
    k.ball((15, 15, 13), (0, 0, -6.5), 10, 7, sh=0.9)
    k.lathe([(6, -8), (8.4, -14), (7.6, -30), (5, -36)], 12, sh=0.95)
    k.lathe([(7, -5), (7, 5)], 12, M=T(0, 0, -39) @ RX(90), sh=0.8)
    for s in (-1, 1):
        k.rivet((0, s * 5, -39), (0, s, 0), 3)
    k.lathe([(4.6, -40), (4.6, -56)], 10, sh=0.7)
    for s in (-1, 1):
        k.tube(1.5, 26, (-5.4, s * 3.4, -66), seg=6, sh=0.85)
    k.lathe([(5, -50), (8.6, -56), (9.6, -70), (10.4, -75), (9, -77)], 14, sh=0.92)   # spat
    for i in range(3):
        k.rivet((9.3 + 0.4 * i, 0, -60 - 5 * i), (1, 0, 0), 1.2)

    def shoe(p):
        return (p.x, p.y * (1.0 if p.x > 0 else 0.86), p.z if p.z < -78 else -78 + (p.z + 78) * lerp(1.0, 0.5, smooth01((p.x + 2) / 13)))
    k.box((22, 17, 11), (0, 0, -78.5), c=3.4, mat="Slate", warp=shoe, ang=70)


def SM_UsherMaul(k):
    # A door knocker the size of a bucket: slate block, brass straps, ring through the crown.
    k.sweep([(0, 0, -62), (0.6, 0, -20), (0, 0, 30)], [2.6, 2.4, 2.8], 8, mat="Brass", sh=0.85)
    k.lathe([(0, -65), (3.4, -63), (4.4, -59), (2.6, -55)], 8, mat="Brass")
    for i in range(7):
        k.torus(2.9, 0.8, (0.2, 0, -48 + 4 * i), seg=8, sides=4, mat="Cloth", sh=0.9)
    k.lathe([(3, 16), (6.5, 20), (6.5, 24), (4, 27)], 10, mat="Brass")
    k.box((36, 26, 28), (0, 0, 40), c=5, sh=0.95)
    for s in (-1, 1):
        k.box((4, 30, 31), (s * 9, 0, 40), c=1.2, mat="Brass", sh=0.9)
        k.lathe([(13, 0), (13.4, 2.6), (10, 4.4), (0, 4.4)], 12, M=T(s * 16, 0, 40) @ RY(s * 90), sh=0.8)
        for y in (-8, 8):
            k.rivet((s * 9, y * 0.9, 55.4), (0, 0, 1), 2)
        for z in (32, 48):
            k.rivet((s * 9, s * 15, z), (0, s, 0), 2)
            k.rivet((s * 9, -s * 15, z), (0, -s, 0), 2)
    k.ring(8, 2.6, 5, M=T(0, 0, 57.5) @ RX(90), seg=16, c=0.8, mat="Brass")


# ---------------------------------------------------------------- Wick Angler

def SM_AnglerBody(k):
    def fish(p):
        t = (p.x + 56) / 112
        wide = table([0.55, 0.8, 1.05, 1.0, 1.12], t)
        rise = table([4, 3, 0, -2, 1], t)
        keel = 1.0 + (0.10 if p.z < 0 else 0.0)
        return (p.x + 4 * smooth01(t) * (1 if p.z < 0 else -1) * (t > 0.8), p.y * wide, p.z * keel + rise)
    k.lathe([(0, -54), (6, -50), (11, -38), (20, -20), (28, 2), (30.5, 20), (29.5, 36), (26.5, 50), (24, 54), (21.5, 50), (20, 36), (12, 16), (0, 12)], 22,
            M=XAXIS, warp=fish, sh=lambda p: 0.70 + 0.30 * smooth01((p.z + 26) / 52))
    k.ball((26, 34, 34), (22, 0, -1), 12, 8, mat="Teal", sh=0.55)        # lit gullet
    # Teeth: uneven, leaning inward, alternately long and short.
    for i in range(20):
        a = math.radians(18 * i + 6)
        y, z = 25.0 * math.cos(a), 26 * math.sin(a) + 0.8
        cone(k, (52 - 2 * math.sin(a), y, z), (0.45, -math.cos(a) * 0.65, -math.sin(a) * 0.9), 2.3, 14 if i % 2 else 8, 5, sh=1.0)
    for s in (-1, 1):
        # Small sunk eyes under heavy brows, three gill straps, cheek studs.
        k.ball((9, 6, 9), (34, s * 30.5, 13), 9, 6, mat="Amber")
        k.sweep(curve([(24, s * 29.5, 18), (34, s * 31.5, 21), (43, s * 28, 18)], 6), [2, 3.6, 2], 6, sh=0.75)
        for i in range(3):
            x = 10 - 8.5 * i
            k.sweep(curve([(x + 2, s * (24 - 1.8 * i), 17), (x - 4, s * (32.5 - 3.4 * i), 0), (x + 1, s * (25 - 1.6 * i), -18)], 8), [1.2, 3, 1.2], 6, sh=0.62)
    # Dorsal sail of bent spines with torn skin between.
    tips = []
    for i in range(6):
        x = 22 - 12 * i
        h = (6, 9, 9, 8, 7, 5)[i]
        z0 = (27, 28, 26, 22, 17, 13)[i]
        tips.append(((x, 0, z0 - 3), (x - 9, 0, z0 + h)))
        k.sweep(curve([(x, 0, z0 - 4), (x - 2, 0, z0 + h * 0.6), (x - 9, 0, z0 + h)], 5), [2, 1.3, 0.5], 5, sh=1.0)
    k.sheet(lambda u, v: Vector(tips[min(4, int(u * 5))][0]).lerp(Vector(tips[min(4, int(u * 5))][1]), v * (0.86 - 0.28 * math.sin((u * 5 % 1) * math.pi))).lerp(
        Vector(tips[min(5, int(u * 5) + 1)][0]).lerp(Vector(tips[min(5, int(u * 5) + 1)][1]), v * (0.86 - 0.28 * math.sin((u * 5 % 1) * math.pi))), u * 5 % 1 if u < 1 else 1),
        20, 3, t=0.8, mat="Teal", sh=lambda p: 0.35 + 0.02 * max(0, p.z - 14))
    k.sweep(curve([(4, 0, -29), (-14, 0, -28), (-34, 0, -14)], 6), [2, 3.4, 1.4], 6, sh=0.7)
    for x, y in ((28, 9), (12, -14), (-6, 9), (-20, -6)):
        k.barnacle((x, y, 26 - abs(y) * 0.35 - max(0, -x) * 0.35), (0, y * 0.03, 1), 4, sh=0.8)
    k.tube(3, 2, (20, 0, 33.4), seg=8, mat="Brass")


def SM_AnglerFin(k):
    # A paddle held by four rays, root at +X. Symmetric, so it serves either side.
    k.ball((9, 15, 6), (20.5, 0, 0), 8, 5, mat="Shell", sh=0.85)

    def skin(u, v):
        a = math.radians(lerp(-40, 40, u))
        r = 42 * v * (1 - 0.10 * abs(math.cos(u * math.pi * 3)) * v)
        return (21 - r * math.cos(a) * 1.08, r * math.sin(a) * (1 - 0.18 * v), 1.4 * math.sin(v * 3.1) - 0.6 + 0.6 * math.cos(u * math.tau * 3) * v)
    k.sheet(skin, 18, 5, t=lambda u, v: lerp(2.2, 0.8, v), sh=lambda p: lerp(1.0, 0.4, smooth01((p.x + 24) / 40)))
    for i in range(4):
        a = math.radians(-40 + 80 / 3 * i)
        k.sweep(curve([(20, 0, 0), (21 - 22 * math.cos(a), 21 * math.sin(a), 1.4), (21 - 44 * math.cos(a), 35 * math.sin(a), 0.3)], 6), [2.2, 1.5, 0.6], 5,
                mat="Shell")


def SM_AnglerTail(k):
    # Stalk at +X, then a forked blade standing upright.
    k.sweep(curve([(35, 0, 0), (18, 0, 1), (4, 0, 0)], 6), [5, 4.6, 3], 8, flat=0.95, sh=0.85)
    for i in range(3):
        k.torus(5 - 0.5 * i, 1.1, M=T(28 - 9 * i, 0, 0.6) @ XAXIS, seg=10, sides=4, sh=0.7)

    def blade(u, v):
        s = u * 2 - 1
        length = 26 + 15 * abs(s) ** 1.2 - 5 * abs(math.sin(s * 7)) * v
        a = s * 0.86
        r = length * v
        return (8 - r * math.cos(a) * 1.22, 1.6 * math.sin(v * 5) * v, r * math.sin(a) * 0.86)
    k.sheet(blade, 18, 5, t=lambda u, v: lerp(3.2, 0.9, v), mat="Teal", sh=lambda p: lerp(0.95, 0.4, smooth01((p.x + 34) / 40)))
    for i in range(5):
        s = -1 + 0.5 * i
        r = 26 + 15 * abs(s)
        k.sweep(curve([(9, 0, 0), (8 - r * 0.5 * math.cos(s * 0.86) * 1.22, 0, r * 0.5 * math.sin(s * 0.86) * 0.86),
                       (8 - r * math.cos(s * 0.86) * 1.2, 0, r * math.sin(s * 0.86) * 0.86)], 6), [2.6, 1.7, 0.6], 5)


def SM_AnglerLure(k):
    # The wick: a crooked rod from the brow, a wire hoop, and a burning drop.
    k.sweep(curve([(-32, 0, -20), (-27, 0, 2), (-12, 0, 17), (8, 0, 18), (20, 0, 12)], 14), [3, 2.2, 1.7, 1.5, 1.2], 7, mat="Shell")
    for i, (x, z) in enumerate(((-29, -7), (-22, 8), (-8, 18))):
        cone(k, (x, 0, z), (-0.6, 0, 0.8), 1.4, 5, 5, mat="Shell")
    k.lathe([(2, -2), (3.4, 0), (2, 2)], 8, (20, 0, 10), mat="Brass")
    k.lathe([(0, -17), (4.6, -13), (6.4, -7), (4.6, 0), (1.6, 6), (0, 9)], 12, (22, 0, -1), ang=80)
    for i in range(4):
        k.sweep(curve([(1.4, 0, 9), (7, 0, 1), (7, 0, -8), (2, 0, -17)], 8), 0.65, 4, M=T(22, 0, -1) @ RZ(90 * i + 45), mat="Brass")
    k.torus(6.8, 0.6, (22, 0, -5), seg=14, sides=4, mat="Brass")
    cone(k, (22, 0, -17), (0, 0, -1), 1.4, 5, 6, mat="Brass")


# ---------------------------------------------------------------- Chime Tender

def SM_ChimeRobe(k):
    # The robe itself is bell shaped: a narrow waist, a great flared lip, layers like stacked cups.
    fold = lambda a, t: 1 + 0.05 * math.cos(a * 10) * smooth01(t * 1.6 - 0.2) * (t < 0.62)
    k.lathe([(9, 118), (12, 108), (13.5, 92), (15, 72), (18, 46), (23, 22), (30, 4), (31.5, 0), (28, 1), (0, 14)], 30, lobe=fold,
            sh=lambda p: 0.70 + 0.25 * smooth01(p.z / 90))
    for z0, z1, r0, r1, n, sh in ((116, 84, 10, 25, 9, 1.0), (74, 52, 15.5, 25, 11, 0.85)):
        def tier(u, v, z0=z0, z1=z1, r0=r0, r1=r1, n=n):
            a = u * math.tau
            r = lerp(r0, r1, v ** 0.8)
            return (r * math.cos(a), r * math.sin(a), lerp(z0, z1, v ** 1.35) - 3.4 * abs(math.sin(a * n / 2)) * v ** 2)
        k.sheet(tier, 32, 4, t=1.6, wrap=True, sh=lambda p, sh=sh: sh)
    for i in range(9):                                        # small bells sewn along the upper tier
        a = 40 * i + 20
        k.lathe([(0.8, 0), (2, -1.4), (2.4, -4.4), (3.2, -6), (0, -5)], 6, polar(25.4, a, 82.6), mat="Brass", ang=60)
    k.sweep([(31 * math.cos(a) * 1.0, 31 * math.sin(a), 3.4) for a in [math.tau * i / 30 for i in range(31)]], 1.0, 3, mat="Brass", sh=0.8)
    k.lathe([(9, 115), (12, 117), (12, 120), (8, 124)], 14, mat="Brass")
    # A long stole down the front with three square plates, and one down the back.
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: (s * table([13, 25.6, 26.6, 26.2, 28, 31], v), (u - 0.5) * lerp(9, 13, v), lerp(112, 10, v)), 1, 9, t=1.6, mat="Slate", sh=0.95)
        for z, x in ((70, 26.6), (50, 26.8), (30, 28)):
            k.box((1.6, 6.4, 6.4), M=T(s * (x + 1), 0, z) @ RX(45), c=0.4, mat="Brass")


def SM_ChimeHead(k):
    # A blank oval mask in a stiff crescent hood. One slit runs from brow to chin.
    k.lathe([(5, 0), (6, 3), (5, 8)], 10, sh=0.6)
    k.ball((23, 21, 27), (0.5, 0, 17), 16, 11, bump=lambda d: 1 + (0.06 * d.x if d.z < 0 else 0), sh=0.95)
    k.box((2.4, 1.7, 17), M=T(11.6, 0, 18) @ RY(0), c=0.4, mat="Amber")
    for s in (-1, 1):
        k.sweep(curve([(11.0, s * 1.7, 27), (12.4, s * 1.5, 18), (10.8, s * 1.6, 9)], 6), 0.7, 5, sh=0.75)
        for z in (12.5, 17, 21.5):
            k.box((1.2, 4.6, 1), M=T(11.0 - 0.1 * abs(z - 17), s * 5.2, z) @ RZ(s * 24), c=0, mat="Slate", sh=0.7)

    def hood(u, v):
        a = lerp(-2.35, 2.35, u)
        r = lerp(12, 15.4, v)
        return (lerp(-9, 5, v) - 1.5, r * math.sin(a), 17.5 + (r + 3.0) * math.cos(a) * (1 if math.cos(a) > 0 else 0.8))
    k.sheet(hood, 24, 3, t=1.5, mat="Cloth", sh=0.95)
    k.ball((19, 24, 26), (-5.6, 0, 18), 14, 8, mat="Cloth", sh=0.8)
    k.sweep([(4.3, 15.6 * math.sin(a), 17.5 + 18.8 * math.cos(a) * (1 if math.cos(a) > 0 else 0.8)) for a in [lerp(-2.35, 2.35, i / 22) for i in range(23)]], 0.95, 5,
            mat="Brass")
    for i in range(5):                                        # tuned rods stand on the crescent
        a = -0.62 + 0.31 * i
        k.sweep([(2, 14 * math.sin(a), 17.5 + 17.5 * math.cos(a)), (2, 15.4 * math.sin(a), 17.5 + (20.6 - abs(i - 2) * 0.3) * math.cos(a))], [0.9, 1.2], 6, mat="Brass")


def SM_ChimeArm(k):
    fold = lambda a, t: 1 + 0.05 * math.cos(a * 5) * smooth01(t * 2) * (t < 0.75)
    k.lathe([(0, 0), (4, -0.8), (5.6, -5), (4.8, -18), (5, -32), (6.6, -44), (7.9, -53), (7.2, -53.6), (4, -46), (0, -44)], 15, lobe=fold,
            sh=lambda p: 1.0 - 0.25 * smooth01(-p.z / 50))
    k.torus(7.7, 0.6, (0, 0, -51.6), seg=15, sides=4, mat="Brass")
    k.lathe([(2.0, -46), (2.4, -56)], 7, mat="Shell", sh=0.6)
    # Long thin fingers, made to hold a rope.
    k.ball((6, 4.6, 6), (0, 0, -57), 7, 5, mat="Shell", sh=0.85)
    for i in range(4):
        x = -2.2 + 1.5 * i
        k.sweep(curve([(x, 0, -58), (x * 1.3, 1.4, -62), (x * 1.2, 0.4, -65.8)], 5), [0.9, 0.55], 5, mat="Shell")
    k.sweep([(2.2, 0, -56), (4, 1, -59.5), (3.4, 1.2, -62.5)], [1.0, 0.6], 5, mat="Shell")


def SM_ChimeBell(k):
    # Eight-lobed lip, a waist cut with ticks, and a clapper shaped like a drop.
    lobe = lambda a, t: 1 + 0.045 * math.cos(a * 8) * smooth01(min(1, t * 2.2) - 0.3) * (t < 0.8)
    k.lathe([(4, -9), (9, -11), (12, -16), (13, -26), (15, -38), (20, -48), (22.4, -52), (20.5, -52.6), (15, -44), (11, -30), (8, -16), (0, -15)], 32,
            lobe=lobe, ang=60)
    k.lathe([(13.0, -22), (14.6, -23), (14.8, -27), (13.6, -28)], 24, sh=0.85)
    k.ticks(14.6, 24, (0.8, 0.9, 3.4), -25, sh=0.45)
    k.torus(21.6, 1.2, (0, 0, -50.4), seg=32, sides=5, sh=0.9)
    k.torus(5, 1.6, M=T(0, 0, -5) @ RX(90), seg=14, sides=6)
    k.box((5, 10, 4), (0, 0, -9), c=1.2, sh=0.85)
    k.tube(1, 34, (0, 0, -48), seg=6, mat="Slate")
    k.lathe([(0, -58), (3.4, -55), (3.6, -52), (1.2, -46)], 10, mat="Amber", ang=80)
    k.torus(15.4, 0.8, (0, 0, -35), seg=24, sides=4, mat="Teal", sh=0.7)


# ---------------------------------------------------------------- Swellcap

def SM_SwellcapStem(k):
    rib = lambda a, t: 1 + 0.045 * math.cos(a * 11)
    k.lathe([(13, 0), (20, 4), (23, 12), (21, 22), (15.5, 33), (14, 42), (17, 50), (16, 52)], 33, lobe=rib, sh=lambda p: 0.66 + 0.34 * smooth01(p.z / 40), ang=60)
    # Torn skirt under the cap.
    k.sheet(lambda u, v: ((15 + 8.4 * v) * math.cos(u * math.tau), (15 + 8.4 * v) * math.sin(u * math.tau),
                          42 - 10 * v ** 1.6 - 3 * abs(math.sin(u * math.tau * 5.5)) * v), 44, 3, t=1.2, wrap=True, sh=0.95)
    # No face, only an arc of lit pits.
    for a, z, r in ((-46, 15, 2.2), (-24, 20.5, 2.9), (0, 23, 3.5), (24, 20.5, 2.9), (46, 15, 2.2)):
        p = Vector(polar(21.2, a, z))
        n = Vector((*polar(1, a)[:2], 0.12))
        k.torus(r * 1.25, r * 0.42, M=aim(n, p), seg=10, sides=5, sh=0.7)
        k.ball((r * 2, r * 2, r), M=aim(n, p), seg=8, rows=4, mat="Amber")
    for a in (75, 140, 200, 265, 300):
        k.sweep(curve([polar(18, a, 9), polar(23.4, a, 5), polar(25.4, a + 6, 0.8)], 5), [3, 2, 0.8], 5, sh=0.8)


def SM_SwellcapCap(k):
    sag = lambda a, t: 1 + 0.035 * math.cos(a * 5 + 0.8) + 0.02 * math.cos(a * 9)
    k.lathe([(12, 6), (30, 5), (45, 1), (50, 2.6), (50, 9), (45, 20), (35, 33), (21, 43), (8, 47), (0, 47.6)], 36, lobe=sag,
            sh=lambda p: 0.42 + 0.45 * smooth01((p.z - 4) / 34))
    # Taut blisters that light first when it swells.
    spots = [(0, 0, 11), (24, 20, 8), (23, 95, 9), (25, 165, 7.5), (23, 235, 9), (26, 305, 8), (39, 55, 6), (39, 130, 7), (40, 200, 6), (39, 270, 6.5), (40, 345, 7)]
    for r, a, s in spots:
        z = 47 * math.sqrt(max(0, 1 - (r / 52) ** 2.1))
        n = Vector((*polar(r * 0.9, a)[:2], 44))
        k.lathe([(s * 1.25, -2), (s, 1.4), (s * 0.95, 2)], 9, M=aim(n, polar(r, a, z - 0.5)), mat="Shell", sh=0.8)
        k.ball((s * 1.7, s * 1.7, s * 1.7), polar(r, a, z + 1), 9, 6, mat="Amber", sh=0.6)
    for i in range(28):                                       # gills
        k.box((26, 0.9, 7), M=RZ(360 / 28 * i) @ T(31, 0, 2.6) @ RY(6), c=0, mat="Shell", sh=0.7)
    k.torus(49.2, 2.2, (0, 0, 3.6), seg=36, sides=5, sh=0.95)


def SM_SwellcapFoot(k):
    """A stub of stem that splits into five blunt rootlets."""
    k.lathe([(0, 0), (5.4, -0.6), (6.6, -4), (6, -8), (7.4, -12), (0, -14)], 10, (-3, 0, 0), sh=0.85, ang=70)

    def flat(p):
        return (p.x, p.y, max(-16, p.z))
    for a, l in ((0, 16), (34, 14), (-34, 14), (105, 10), (-105, 10), (180, 10)):
        k.sweep(curve([(0, 0, -8), (l * 0.5, 0, -9.5), (l * 0.85, 0, -13), (l, 0, -15)], 6), [4.2, 3.8, 1.5], 7, M=T(-3, 0, 0) @ RZ(a), warp=flat,
                tip=True, sh=0.95)


# ---------------------------------------------------------------- Glass Heron

def SM_HeronBody(k):
    # A slim brass hull, deep at the breast, with a sawn glass keel and a fan of tail rods.
    def hull(p):
        t = (p.x + 34) / 78
        return (p.x, p.y * lerp(0.62, 0.95, smooth01(t)), p.z * lerp(0.75, 1.08, smooth01(t)) + lerp(6, -1, t))
    k.lathe([(0, -34), (8, -30), (17, -14), (23, 6), (23.5, 22), (18, 36), (8, 44), (0, 46)], 18, M=XAXIS, warp=hull, sh=0.95)
    for i, x in enumerate((-20, -4, 12, 28)):                 # riveted hoops
        r = (15.2, 21.4, 24.2, 22.4)[i]
        k.ring(r, 2, 3, M=T(x, 0, 0) @ XAXIS, seg=18, warp=hull, sh=0.72)
    for s in (-1, 1):
        k.lathe([(11, -1), (12, 2), (9, 4.4), (0, 5.6)], 16, M=T(14, s * 20, 5) @ RX(-s * 84), sh=0.95)   # shoulder hub
        k.torus(7, 1.2, M=T(14, s * 24.0, 5.5) @ RX(-s * 84), seg=14, sides=5, sh=0.7)
        k.lathe([(6.5, 0), (5, 6), (3.4, 8)], 10, M=T(-4, s * 9, -17) @ RX(180), sh=0.85)                 # hips
    k.lathe([(8.4, 0), (9.4, 3), (7, 8), (6, 9)], 12, M=T(33, 0, 13) @ RY(28), sh=0.9)                    # neck collar
    for i in range(5):                                        # tail rods with glass tips
        a = -30 + 15 * i
        m = T(-28, 0, 8) @ RZ(180 + a) @ RY(-8)
        k.lathe([(1.8, 0), (1.1, 14)], 6, M=m @ XAXIS)
        k.put([(9, 0, -1.6), (9, 0, 1.6), (15, 2.8, 0), (15, -2.8, 0), (21 - abs(i - 2) * 1.5, 0, 0)],
              [(0, 2, 1), (0, 1, 3), (1, 2, 4), (2, 0, 4), (0, 3, 4), (3, 1, 4)], M=m, mat="Glass", ang=10)
    k.plate([(30, -20), (8, -24), (-14, -14), (-6, -13), (10, -20), (26, -16)], 3, M=RX(90), mat="Glass", c=0.6)
    k.lathe([(6, 0), (7, 2), (5, 3.6), (0, 3.6)], 14, M=T(43, 0, -4) @ RY(98), mat="Amber", sh=0.8)
    k.sweep(curve([(30, 0, 23), (12, 0, 25), (-8, 0, 23), (-24, 0, 18)], 8), [1.4, 2.4, 1.2], 6, sh=0.8)


def SM_HeronNeck(k):
    path = curve([(0, 0, 0), (-2.6, 0, 16), (-1.8, 0, 36), (2.4, 0, 54), (2.2, 0, 70), (0, 0, 82)], 26)
    k.sweep(path, [4.4, 3.4, 3.0, 2.8, 3.2], 8, sh=0.65)
    for i in range(1, 25, 2):                                 # stacked vertebra cups
        p, q = path[i], path[i + 1]
        r = lerp(6.4, 4.6, i / 25)
        k.lathe([(r * 0.7, -1.8), (r, 0.6), (r * 0.62, 2.4)], 10, M=aim(q - p, p), sh=0.98, ang=50)
    k.lathe([(7, 0), (8, 1.6), (6, 5)], 12, sh=0.85)
    k.lathe([(5, 77), (6, 79), (5, 82)], 12, sh=0.9)
    k.sweep([p + Vector((-4.4, 0, 0)) for p in path[1:-1:3]], 0.8, 5, mat="Glass")


def SM_HeronHead(k):
    # The head is one great lens in a brass hoop; the beak is a pair of dividers.
    m = T(-18, 0, 0) @ XAXIS
    k.lathe([(0, -9), (8, -7), (11.4, 0), (8, 6.4), (0, 9)], 20, M=m)
    k.ring(13, 2.4, 6, M=m, seg=22, c=0.7, mat="Brass")
    k.ticks(13, 16, (0.6, 1, 4), M=m, mat="Brass", sh=0.5)
    k.ball(6, (-15, 0, 0), 8, 6, mat="Amber")
    k.lathe([(6, -14), (8.4, -11), (9.4, -5), (11, -2)], 14, M=m, mat="Brass", sh=0.85)
    for s in (-1, 1):                                         # three legs of a cage meet at the bridge
        k.sweep(curve([(-16, s * 11.6, 0), (-8, s * 9.5, 1), (1, s * 2.4, 2)], 6), 1.3, 5, mat="Brass")
        k.lathe([(3, 0), (2.4, 2)], 8, M=T(-18, s * 11.4, 0) @ RX(-s * 90), mat="Brass", sh=0.8)
    k.sweep(curve([(-16, 0, 12), (-8, 0, 10), (1, 0, 3)], 6), 1.5, 5, mat="Brass")
    k.lathe([(4, -4), (4.4, 0), (4, 4)], 10, M=T(1, 0, 1.4) @ RX(90), mat="Brass", sh=0.9)
    k.sweep([(1, 0, 3), (15, 0, 2.2), (32, 0, -2)], [2.6, 1.9, 0.5], 6, mat="Brass", flat=0.8)
    k.sweep([(1, 0, -0.4), (14, 0, -2.0), (28, 0, -4.2)], [2.2, 1.5, 0.4], 6, mat="Brass", flat=0.8, sh=0.8)
    for i in range(3):                                        # swept crest
        k.sweep(curve([(-19, 0, 12.4), (-25, 0, 14 - 1.6 * i), (-32, 0, 13 - 5 * i)], 5), [1.2, 0.9, 0.4], 5, mat="Brass")


def SM_HeronLeg(k):
    k.lathe([(0, 0), (4, -1), (4.8, -5), (4, -10), (2, -16)], 10, sh=0.95)
    k.lathe([(1.9, -14), (1.6, -50)], 8, sh=0.85)
    k.tube(0.8, 34, (-2.8, 0, -50), seg=5, sh=0.7)
    k.lathe([(2.4, -3.4), (3.4, -2), (3.4, 2), (2.4, 3.4)], 10, M=T(0, 0, -52) @ RX(90))
    k.lathe([(1.4, -53), (1.2, -96)], 8, sh=0.9)
    for z in (-62, -78):
        k.lathe([(1.4, -1.2), (2.2, 0), (1.4, 1.2)], 8, (0, 0, z), sh=0.8)
    k.lathe([(1.4, -92), (2.6, -95), (2.2, -99)], 8)
    for a in (0, 120, 240):                                   # three short spread toes
        k.sweep(curve([(0.6, 0, -97), (3.2, 0, -100), (5.3 if a else 5, 0, -103.6)], 5), [1.4, 1.1, 0.5], 5, M=RZ(a))


def SM_HeronWing(k):
    # Glass panes in a brass arm, shoulder at +X, swept back to -X. Upright and symmetric in Y.
    k.sweep(curve([(32, 0, 13), (14, 0, 19), (-10, 0, 16), (-22, 0, 9)], 9), [3.6, 2.6, 2.0, 1.2], 7, mat="Brass")
    k.lathe([(6.4, -4.2), (7, -3), (7, 3), (6.4, 4.2)], 14, M=T(31, 0, 12) @ RX(90), mat="Brass")
    for s in (-1, 1):
        k.lathe([(3, 0), (2, 0.9), (0, 1)], 10, M=T(31, s * 4.4, 12) @ RX(-s * 90), mat="Amber", sh=0.7)
    for i in range(6):
        t = i / 5
        x, z = lerp(25, -20, t), table([14, 18, 17.6, 15, 10.5, 7], t)
        l, a = lerp(37, 24, abs(t - 0.4) * 1.3), lerp(-100, -156, t)
        m = T(x, 0, z) @ RY(-a) @ RZ(0)
        w = lerp(5.4, 3.8, t)
        k.put([(0, 0, -2), (0, 0, 2), (l * 0.6, 0, w), (l * 0.6, 0, -w), (l, 0, -1.4), (l * 0.5, 2.2, 0), (l * 0.5, -2.2, 0)],
              [(0, 1, 5), (1, 2, 5), (2, 4, 5), (4, 3, 5), (3, 0, 5), (1, 0, 6), (2, 1, 6), (4, 2, 6), (3, 4, 6), (0, 3, 6)], M=m, ang=8, sh=lerp(1, 0.8, t))
        k.sweep([(m @ Vector((0, 0, 0))), (m @ Vector((l * 0.55, 0, 0)))], [1.9, 0.9], 5, mat="Brass", sh=0.85)
    k.sweep([(28, 0, 14), (30, 0, 20)], [2, 0.8], 6, mat="Brass")


# ---------------------------------------------------------------- Old Meridian

def SM_MeridianCore(k):
    # A plated brass globe. The socket for the eye is on +X; ring bearings sit at the poles.
    k.ball(136, seg=40, rows=24, sh=0.62)
    for i in range(12):                                       # curved plates in three belts, open round the socket
        for lo, hi, n in ((-62, -24, 8), (-19, 19, 12), (24, 62, 8)):
            if i >= n:
                continue
            a0, a1 = 360 / n * i, 360 / n * (i + 1)
            if n == 12 and (i in (0, 11, 1, 10)):
                continue

            def shell(u, v, a0=a0, a1=a1, lo=lo, hi=hi):
                b = math.radians(lerp(lo + 1.4, hi - 1.4, v))
                p = polar(73 * math.cos(b), lerp(a0 + 1.8, a1 - 1.8, u))
                return (p[0], p[1], 73 * math.sin(b))
            k.sheet(shell, 5, 4, t=5, ang=40, sh=k.rng.uniform(0.80, 1.0))
            for u in (0.14, 0.86):
                p = Vector(shell(u, 0.86))
                k.rivet(p * 1.035, p, 2.6, sh=0.75)
    k.plate(arc_band(74, 79.4, 44, 316, 44), 9, c=1.4, sh=0.95)          # equator rail, open at the socket
    k.ticks(79.4, 45, (1.2, 1.4, 6), 0, 45, 315, long_every=5, sh=0.5)
    # Socket: stepped iris housing with six lid blades folded back.
    m = T(40, 0, 0) @ XAXIS
    k.lathe([(48, 6), (50, 16), (46, 30), (42, 37), (37, 38), (34, 30), (34, 8)], 32, M=m, sh=0.95, closed=True)
    k.lathe([(35, 7), (0, 5)], 24, M=m, mat="Slate", sh=0.35)
    k.ticks(40, 24, (4, 1.5, 1.4), 38, long_every=4, M=m, sh=0.5)
    for i in range(6):
        k.plate(arc_band(36, 49, -24, 24, 6), 4, M=m @ RZ(60 * i + 30) @ RY(16) @ T(2, 0, 42), c=1.1, sh=0.9)
    # Poles carry the rings: tall gimbal posts above and a hub for the legs below.
    k.lathe([(40, 58), (42, 63), (34, 69), (20, 72), (14, 76), (10, 80)], 24, sh=0.95)
    for i in range(4):
        k.sweep(curve([(38, 0, 60), (30, 0, 73), (12, 0, 77)], 6), 3.4, 6, M=RZ(90 * i + 45))
    k.lathe([(30, -80), (44, -78), (50, -70), (52, -60), (44, -52)], 24, sh=0.9)
    for i in range(3):
        k.lathe([(15, 0), (15, 8), (11, 11)], 14, M=RZ(120 * i + 60) @ T(48, 0, -52) @ RY(140), sh=0.85)
    # Back vents glow, so that the body reads from behind.
    for i in range(5):
        k.sheet(lambda u, v, i=i: (-77.2 * math.cos(math.radians(lerp(-22, 22, u))) * math.cos(math.radians(-15 + 7.5 * i + 3 * v)),
                                  77.2 * math.sin(math.radians(lerp(-22, 22, u))) * math.cos(math.radians(-15 + 7.5 * i + 3 * v)),
                                  77.2 * math.sin(math.radians(-15 + 7.5 * i + 3 * v))), 8, 1, t=1.6, mat="Amber", sh=0.8)


def meridian_ring(k, r, w, h, n, seg):
    k.ring(r, w, h * 0.62, seg=seg, c=2, sh=0.92)
    k.ring(r + 0.6, 4.5, h * 0.9, seg=seg, c=1.2)
    k.ring(r - w + 4, 4.5, h * 0.9, seg=seg, c=1.2, sh=0.95)
    for s in (-1, 1):
        k.ticks(r - w * 0.5, n, (w * 0.30, 1.8, 1.6), s * h * 0.31, long_every=6, sh=0.5)


def SM_MeridianRingOuter(k):
    """Hole of radius 152, so the inner ring (140) turns freely inside."""
    meridian_ring(k, 183, 30, 24, 72, 72)
    for i in range(4):                                        # cardinal weights: a drum gripped by the ring
        m = RZ(90 * i + 45)
        k.box((36, 30, 20), M=m @ T(170, 0, 0), c=4, sh=0.95)
        for s in (-1, 1):
            k.lathe([(11, 0), (11, 2.4), (8, 3.4), (7, 2), (0, 2)], 16, M=m @ T(170, 0, s * 8.6) @ RX(90 - 90 * s))
            k.ball((12, 12, 4), M=m @ T(170, 0, s * 10.2), seg=12, rows=5, mat="Amber")
    for i in range(8):                                        # pointer teeth between them
        if i % 2 == 0:
            k.plate([(-6, -12), (7, 0), (-6, 12)], 12, M=RZ(45 * i) @ T(183, 0, 0), c=1.5, sh=0.95)


def SM_MeridianRingInner(k):
    """Hole of radius 110, wider than the core and its socket."""
    meridian_ring(k, 137, 25, 20, 60, 64)
    for i in range(3):                                        # crescent counterweights and lamp studs
        m = RZ(120 * i)
        k.plate(arc_band(112, 139, -13, 13, 8), 17, M=m, c=2.5, sh=0.95)
        for s in (-1, 1):
            k.ball((10, 26, 5), M=m @ T(126, 0, s * 8), seg=12, rows=5, mat="Amber")
        for a in (-9.5, 9.5):
            k.rivet((m @ RZ(a) @ T(126, 0, 8.4)).translation, r=3.4)
            k.rivet((m @ RZ(a) @ T(126, 0, -8.4)).translation, (0, 0, -1), r=3.4)
    for i in range(3):
        k.box((30, 9, 17), M=RZ(120 * i + 60) @ T(124.5, 0, 0), c=2, mat="Slate")


def SM_MeridianLeg(k):
    # Hip drum, paired thigh pistons, hooped knee, sprung shin, three-clawed foot.
    k.lathe([(17, -19), (20, -16), (20, 16), (17, 19)], 20, M=T(0, 0, -20) @ RX(90), sh=0.95)
    for s in (-1, 1):
        k.lathe([(13, 0), (12, 3), (7, 5), (0, 5)], 16, M=T(0, s * 18.5, -20) @ RX(-s * 90), sh=0.8)
        k.lathe([(6.4, -90), (7.4, -88), (7.4, -42), (5.4, -36)], 12, (0, s * 10, 0), sh=0.95)
        k.lathe([(4, -104), (4, -84)], 10, (0, s * 10, 0), mat="Shell", sh=0.7)
        for z in (-46, -84):
            k.lathe([(8.4, -2), (8.4, 2)], 12, (0, s * 10, z), sh=0.75)
    k.box((14, 11, 66), (0, 0, -62), c=2.5, mat="Slate", sh=0.9)
    k.box((17, 27, 8), (0, 0, -66), c=2, sh=0.85)
    k.lathe([(19, -15), (22, -12), (22, 12), (19, 15)], 20, M=T(0, 0, -112) @ RX(90))
    k.ticks(22, 20, (1.4, 1.4, 8), M=T(0, 0, -112) @ RX(90), sh=0.5)
    for s in (-1, 1):
        k.lathe([(12, 0), (9, 3.4), (0, 4.4)], 14, M=T(0, s * 15, -112) @ RX(-s * 90), mat="Amber", sh=0.7)
    k.plate([(16, -96), (25, -106), (27, -120), (20, -132), (14, -124)], 24, M=RX(90), c=3, sh=0.95)       # knee guard
    k.lathe([(8, -186), (10, -180), (12, -150), (9, -126)], 14, sh=0.9)
    k.sweep([(13.4 * math.cos(i * 0.62), 13.4 * math.sin(i * 0.62), -132 - 0.86 * i) for i in range(52)], 2.2, 6, sh=0.8)
    k.lathe([(9, -178), (17, -182), (18, -190), (12, -196)], 18, sh=0.95)
    for i in range(4):
        m = RZ(90 * i)
        k.sweep(curve([(10, 0, -186), (22, 0, -188), (26, 0, -199), (27.4, 0, -208)], 8), [6, 5.4, 4, 1.4], 7, M=m)
        k.box((11, 9, 7), M=m @ T(17, 0, -184) @ RY(12), c=2, mat="Slate")
    k.lathe([(12, -206), (13, -203), (8, -194)], 14, mat="Slate", sh=0.7)
    k.box((2, 2, 2), (0, 0, -209), c=0, mat="Slate")
    k.box((2, 2, 2), (0, 0, -1), c=0)


def SM_MeridianEye(k):
    # Amber ball behind a six-leaf iris, pupil slit facing +X.
    k.ball(61, seg=28, rows=18, sh=lambda p: 0.55 + 0.45 * smooth01((p.x + 10) / 40))
    m = XAXIS
    k.lathe([(30.4, -4), (32, -2), (32, 2), (30.4, 4)], 32, M=m, mat="Brass", sh=0.9)
    for i in range(6):
        def leaf(u, v, i=i):
            a = math.radians(60 * i + lerp(-30, 30, u) + 24 * v)
            b = math.radians(lerp(84, 38, v))
            return (31.2 * math.cos(b), 31.2 * math.sin(b) * math.cos(a), 31.2 * math.sin(b) * math.sin(a))
        k.sheet(leaf, 6, 5, t=1.4, mat="Brass", ang=40, sh=0.95 if i % 2 else 0.78)
    k.ball((4, 6, 26), (30.0, 0, 0), 10, 8, mat="Slate", sh=0.4)
    k.lathe([(10, 29), (12.6, 28.6), (12.6, 30.4), (10, 31)], 20, M=m, closed=True, mat="Brass", sh=0.85)
    for i in range(3):
        k.torus(31.0 * math.sin(math.radians(24 + 20 * i)), 0.9, M=XAXIS @ T(0, 0, -31.0 * math.cos(math.radians(24 + 20 * i))), seg=28, sides=4, mat="Brass", sh=0.8)


# ---------------------------------------------------------------- The Underbloom

def SM_BloomRoot(k):
    def mound(u, v):
        a = u * math.tau
        r = 118 * v
        h = 96 * (1 - smooth01(v)) ** 0.8 + 13 * wob((math.cos(a) * v * 2, math.sin(a) * v * 2, 0), 0.5, 2) * v * (1 - v) * 4
        return (r * math.cos(a), r * math.sin(a), max(0.8, h))
    k.sheet(mound, 48, 14, t=1.4, wrap=True, sh=lambda p: 0.6 + 0.003 * p.z)
    for i in range(11):                                       # great roots plunge outward, fork, and dive
        a = 360 / 11 * i + k.rng.uniform(-7, 7)
        reach = 168 + (10 if i % 3 == 0 else 0)
        bend = k.rng.uniform(-22, 22)
        pts = [polar(26, a, 104), polar(66, a + bend * 0.2, 84 + 14 * (i % 2)), polar(106, a + bend * 0.6, 34), polar(142, a + bend, 20), polar(reach, a + bend * 1.2, 3)]
        k.sweep(curve(pts, 18), [24, 19, 14, 10, 3.5], 9, mat="Shell", sh=lambda p: 0.55 + 0.45 * smooth01(p.z / 100),
                section=[(1.15, 0), (0.7, 0.62), (0.1, 0.95), (-0.62, 0.7), (-1.0, 0.05), (-0.7, -0.68), (0, -0.95), (0.72, -0.66)], twist=140, ang=50)
        side = [polar(98, a + bend * 0.5, 38), polar(126, a + bend + (17 if i % 2 else -17), 24), polar(156, a + bend + (25 if i % 2 else -25), 2)]
        k.sweep(curve(side, 9), [9, 6.5, 2], 7, mat="Shell", sh=0.75)
    for i in range(16):                                       # glowing nodules in the hollows
        a, r = 360 / 16 * i + 9, 88 + 34 * ((i * 0.618) % 1)
        s = k.rng.uniform(11, 21)
        k.ball((s, s, s * 1.15), polar(r, a, max(3, 60 - r * 0.42)), 10, 7, mat="Teal", sh=0.9)
    for i in range(9):
        a, r = 40 * i + 20, k.rng.uniform(112, 158)
        k.rock((k.rng.uniform(20, 38), k.rng.uniform(18, 30), k.rng.uniform(14, 26)), polar(r, a, 5), 14, mat="Slate")
    k.lathe([(52, 88), (56, 98), (50, 112), (40, 120), (0, 118)], 28, mat="Shell", sh=0.75, lobe=lambda a, t: 1 + 0.05 * math.cos(a * 9))
    for a in (0, 90, 180, 270):
        k.box((3, 3, 1), polar(178.5, a, 0.5), c=0)


def SM_BloomStalk(k):
    # A rope of nine strands round a lit core.
    k.lathe([(38, 0), (32, 60), (28, 130), (30, 200), (36, 260)], 18, mat="Teal", sh=0.55)
    for i in range(9):
        pts = []
        for j in range(24):
            t = j / 23
            r = table([48, 37, 30, 31, 44], t) + 3 * math.sin(i * 2.4)
            a = 40 * i + 150 * t + 9 * math.sin(t * 6 + i)
            pts.append(polar(r, a, 258 * t + 1))
        k.sweep(pts, [16, 12.5, 10, 9.5, 11] if i % 3 else [18, 15, 12, 11.5, 13], 8, sh=lambda p: 0.62 + 0.38 * smooth01(p.z / 200), ang=60)
    for i in range(18):                                       # thorns follow the twist
        t = (i + 0.5) / 18
        a = 40 * (i * 4 % 9) + 150 * t
        r = table([60, 48, 39, 40, 52], t)
        cone(k, polar(r - 5, a, 258 * t), (*polar(1, a)[:2], 0.55), 5.5, 19, 6, sh=0.95)
    for i in range(7):                                        # shelves of growth on the lower half
        a, z = 137 * i, 26 + 24 * i
        def ear(u, v, s=24 - 1.6 * i):
            b = math.radians(lerp(-80, 80, u))
            return (s * v * math.cos(b), s * v * math.sin(b) * 1.15, 5 * v * (1 - v) * 3 - 4 * v + 1.4 * math.cos(u * 19) * v)
        k.sheet(ear, 12, 3, t=lambda u, v: lerp(4, 1.4, v), mat="Teal", M=RZ(a) @ T(table([52, 44, 36, 36, 46], z / 260), 0, z), sh=0.95)
    k.lathe([(40, 246), (52, 250), (56, 257), (44, 260)], 27, sh=0.8, lobe=lambda a, t: 1 + 0.06 * math.cos(a * 9))
    for a in (0, 90, 180, 270):
        k.box((4, 4, 6), polar(63, a, 3), c=1)


def SM_BloomCrown(k):
    """Open cup: SM_BloomHeart fits at the centre, about 70 above the base."""
    k.lathe([(40, 0), (52, 6), (62, 22), (66, 40), (60, 44), (50, 34), (30, 26), (0, 24)], 32, mat="Shell", sh=0.75, lobe=lambda a, t: 1 + 0.045 * math.cos(a * 8))

    def petal(length, width, lift, curl, notch):
        def fn(u, v):
            s = u * 2 - 1
            w = width * (math.sin(math.pi * min(1, 0.16 + 0.84 * v ** 0.8)) ** 0.75 + 0.10) * (1 - 0.25 * v)
            r = 48 + length * v - notch * v ** 6 * (1 - abs(s)) * 0.6
            z = 26 + lift * math.sin(v * curl) + 15 * abs(s) ** 1.8 * math.sin(v * math.pi) - 2.5 * math.cos(s * 9) * v
            return (r, s * w, z)
        return fn
    # Eight broad outer petals, alternately high and low, split at the tip.
    for i in range(8):
        hi = i % 2
        k.sheet(petal(108, 40, 84 if hi else 52, 2.15 if hi else 2.6, 26), 10, 12, t=lambda u, v: lerp(7, 2.0, v), M=RZ(45 * i),
                sh=lambda p: 0.30 + 0.70 * smooth01((math.hypot(p.x, p.y) - 48) / 100))
        k.sweep([Vector((48 + 108 * v, 0, 28.5 + (84 if hi else 52) * math.sin(v * (2.15 if hi else 2.6)) - 2.5 * v + 2)) for v in [j / 9 * 0.86 for j in range(10)]],
                [5, 3.4, 1.2], 6, M=RZ(45 * i), mat="Shell", sh=0.85)
    # Eight narrow inner blades stand up like a cage and hook inward.
    for i in range(8):
        m = RZ(45 * i + 22.5)
        k.sweep(curve([(54, 0, 28), (70, 0, 70), (68, 0, 118), (50, 0, 146), (34, 0, 152)], 14), [9, 8.5, 6.5, 4, 1.4], 8, flat=0.55, M=m, sh=0.9, tip=True)
        for z, r, s in ((78, 70, 9), (104, 70, 8), (126, 63, 6)):
            cone(k, (m @ Vector((r, 0, z))), m.to_3x3() @ Vector((1, 0, 0.5)), 3, 13, 5, mat="Shell")
    for i in range(16):                                       # lit stamens
        m = RZ(22.5 * i + 11)
        k.sweep(curve([(42, 0, 30), (51, 0, 50), (48 + 5 * (i % 2), 0, 64 + 9 * (i % 2))], 6), [1.8, 1.3], 5, M=m, mat="Shell")
        k.ball((7, 7, 9), M=m @ T(48 + 5 * (i % 2), 0, 67 + 9 * (i % 2)), seg=8, rows=5, mat="Amber")
    k.lathe([(1, 157), (2, 158), (0, 160)], 5, polar(34, 22.5), mat="Teal")


def SM_BloomHeart(k):
    k.ball(80, seg=24, rows=16, bump=lambda d: 1 + 0.05 * math.cos(4 * math.atan2(d.y, d.x) + 5 * d.z) * (1 - abs(d.z)), sh=lambda p: 0.75 + 0.25 * smooth01(p.z / 40 + 0.5))
    for i in range(6):                                        # veins climb the sides and knot on top
        pts = []
        for j in range(14):
            b = math.radians(lerp(-72, 80, j / 13))
            r = 43.0
            p = polar(r * math.cos(b), 60 * i + 34 * math.sin(j * 0.55) + 30 * j / 13)
            pts.append((p[0], p[1], r * math.sin(b)))
        k.sweep(pts, [5, 3.6, 2.6, 3.4], 7, mat="Teal", sh=0.8)
    k.lathe([(10, 0), (8, 4), (3, 6), (0, 6)], 10, (0, 0, 38), mat="Teal", sh=0.9)
    k.lathe([(0, 0), (12, 2), (14, 6), (10, 8)], 12, (0, 0, -45), mat="Shell", sh=0.7)


def SM_BloomVine(k):
    path = [(16 * math.sin(t * 5.6) * (0.35 + 0.65 * t), 15 * math.cos(t * 4.9) * (0.3 + 0.6 * t) - 5 * (1 - t), 268 * t) for t in [i / 26 for i in range(27)]]
    path += [(path[-1][0] + 5, path[-1][1] + 1, 279), (path[-1][0] + 14, path[-1][1] + 1, 288), (path[-1][0] + 21, path[-1][1], 282), (path[-1][0] + 20, path[-1][1], 271)]
    k.sweep(path, [15, 11, 9, 7, 5, 3], 9, sh=lambda p: 0.45 + 0.55 * smooth01(p.z / 260), ang=60, section=[(1.1, 0), (0.75, 0.6), (0.2, 1), (-0.5, 0.82), (-1, 0.2),
            (-0.8, -0.55), (-0.2, -1), (0.6, -0.8)], twist=420)
    V = [Vector(p) for p in path]
    k.sweep([V[i] + Vector(polar(table([16, 12, 10, 8.5, 6], i / 24), 34 * i)) for i in range(25)], [4.5, 3.4, 2.6, 1.2], 6, mat="Shell", sh=0.8)
    for i in range(13):                                       # hooked thorns
        j = 2 + int(i * 1.9)
        a = 100 * i
        d = Vector(polar(1, a))
        cone(k, V[j] + d * table([12, 9, 7, 5.5, 4], j / 27), d + Vector((0, 0, 0.7)), 3.6, 13, 6, mat="Shell", sh=0.95)
    for i in range(5):                                        # cupped pads
        j = 5 + 4 * i
        def pad(u, v, s=19 - 1.8 * i):
            b = math.radians(lerp(-62, 62, u))
            return (s * v * math.cos(b), s * v * math.sin(b), 9 * v * v + 3 * abs(u - 0.5) * v)
        k.sheet(pad, 8, 3, t=lambda u, v: lerp(3, 1, v), M=T(*V[j]) @ RZ(150 * i + 40) @ T(5, 0, 0), sh=0.9)
    for i in range(6):
        k.sweep(curve([(8, 0, 16), (19, 0, 6), (29, 0, 0.8)], 6), [6, 4, 1.4], 6, M=RZ(60 * i), mat="Shell", sh=0.75)
    k.ball((13, 13, 17), V[-1] + Vector((0, 0, -4)), 10, 7, mat="Amber")
    k.lathe([(7, 0), (5, 5), (3, 8)], 8, V[-1] + Vector((0, 0, 1)), mat="Shell")
    k.lathe([(1.5, 296), (0, 300)], 5, (path[27][0] + 14, path[27][1], 0))


# ---------------------------------------------------------------- Bodies put together (suggested joints)

FLIP = SC(1, -1, 1)
BODIES = {
    "Wizard": [("SM_WizLeg", T(0, 9, 80)), ("SM_WizLeg", T(3, -9, 80)), ("SM_WizSkirt", T(0, 0, 92)), ("SM_WizTorso", T(0, 0, 88)),
               ("SM_WizHead", T(1, 0, 142)), ("SM_WizHood", T(-2, 0, 140)), ("SM_WizArm", T(0, -26, 138) @ RX(-10) @ RY(-38)),
               ("SM_WizArm", T(0, 26, 138) @ RX(10) @ RY(-30)), ("SM_HeldLampstaff", T(36, -36, 98)),
               ("SM_WizLantern", T(28, 34, 92))],
    "Siltling": [("SM_SiltlingBody", T(0, 0, 32)), ("SM_SiltlingJaw", T(36, 0, 27))]
    + [("SM_SiltlingLeg", T(x, y, 31) @ RX(24 if y > 0 else -24)) for x in (18, -16) for y in (24, -24)],
    "Brass Usher": [("SM_UsherLeg", T(0, 13, 84)), ("SM_UsherLeg", T(0, -13, 84)), ("SM_UsherBody", T(0, 0, 78)), ("SM_UsherHead", T(2, 0, 156)),
                    ("SM_UsherArm", T(0, 36, 140) @ RX(8)), ("SM_UsherArm", T(0, -36, 140) @ RY(-50)), ("SM_UsherMaul", T(68, -36, 104) @ RY(35))],
    "Wick Angler": [("SM_AnglerBody", T(0, 0, 70)), ("SM_AnglerTail", T(-78, 0, 74)), ("SM_AnglerLure", T(50, 0, 118)),
                    ("SM_AnglerFin", T(-24, 38, 62) @ RX(20) @ RZ(-38)), ("SM_AnglerFin", T(-24, -38, 62) @ RX(-20) @ RZ(38))],
    "Chime Tender": [("SM_ChimeRobe", T()), ("SM_ChimeHead", T(2, 0, 120)), ("SM_ChimeArm", T(0, 17, 110) @ RX(16) @ RY(-20)),
                     ("SM_ChimeArm", T(0, -17, 110) @ RX(-16) @ RY(-52)), ("SM_ChimeBell", T(52, -28, 74))],
    "Swellcap": [("SM_SwellcapStem", T(0, 0, 14)), ("SM_SwellcapCap", T(0, 0, 58)), ("SM_SwellcapFoot", T(5, 13, 16)), ("SM_SwellcapFoot", T(5, -13, 16))],
    "Glass Heron": [("SM_HeronLeg", T(-2, 9, 104)), ("SM_HeronLeg", T(-2, -9, 104)), ("SM_HeronBody", T(0, 0, 122)), ("SM_HeronNeck", T(36, 0, 134) @ RY(14)),
                    ("SM_HeronHead", T(66, 0, 218)), ("SM_HeronWing", T(-14, 30, 120) @ RX(-8)), ("SM_HeronWing", T(-14, -30, 120) @ RX(8))],
    "Old Meridian": [("SM_MeridianLeg", RZ(60 + 120 * i) @ T(74, 0, 206) @ RY(-12)) for i in range(3)]
    + [("SM_MeridianCore", T(0, 0, 262)), ("SM_MeridianEye", T(50, 0, 262)), ("SM_MeridianRingInner", T(0, 0, 262)), ("SM_MeridianRingOuter", T(0, 0, 262))],
    "The Underbloom": [("SM_BloomRoot", T()), ("SM_BloomStalk", T(0, 0, 60)), ("SM_BloomCrown", T(0, 0, 300)), ("SM_BloomHeart", T(0, 0, 372)),
                       ("SM_BloomVine", T(0, 230, 0)), ("SM_BloomVine", T(0, -230, 0) @ RZ(130))],
}
