"""Round four, second half: Biscuit, Old Nan, and the four things the people hold.

  python Tools\\blender_gate.py -- --python Tools\\blender\\art4b_companions_animals.py -- <names or biscuit, nan, held, all> [draft] [look=<folder>]

Every part is drawn round its own joint: put the mesh on the joint with no offset. +X ahead, left is +Y here (-Y in Unreal).
The rest places of the joints stand in RIGS below, in Unreal's numbers, and are written into the manifest as _rigs.
draft: no export and no baking, only pictures of the rich parts.
"""
import os
import sys
import time
import traceback

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from art4b_companions_kit import *                            # noqa: E402,F401,F403
from art4b_companions_kit import Thing, GIVEN, HOME, SHEETS, fetch, H, K, kc, np, pn, fbm, sm   # noqa: E402,F401
import kit_animals as KA                                      # noqa: E402

A3 = lambda *v: np.array(v, float)


# ---------------------------------------------------------------- Biscuit

def dab(p, at, r, soft=0.35):
    """1 inside a round patch, frayed at the rim."""
    d = np.linalg.norm((p - np.array(at, float)) / np.array(r, float), axis=1) + 0.16 * pn(p, 3.0, 3)
    return sm(1 + soft, 1 - soft, d)


def furry(h, clay, count, way, marks, long=4.0, rad=0.85, seed=1, base=0.80, tris=None, keep=None, curl=0.25, lift=0.3):
    thin = (lambda p: 0.76 * rad(p)) if callable(rad) else 0.76 * rad
    """Skin and coat with the same markings. marks(p) -> cream, dark."""
    white, dark = (lambda p: marks(p)[0]), (lambda p: marks(p)[1])
    h.sculpt(clay, "BiscuitFur", shade=base, cover=lambda p: np.clip(marks(p)[1], 0, 1) - 1.0 * (marks(p)[1] < 0.05), wear=lambda p: GIVEN(white(p)), tris=tris)
    h.coat(clay, int(count * 1.7), way, long, thin, "BiscuitFur", keep=keep, wear=white, cover=dark, seed=seed, curl=curl, lift=lift, shade=(0.72, 1.0))


def saddle(p, x0=30.0, z0=4.0):
    return sm(z0 - 3.0, z0 + 4.0, p[:, 2] + 2.0 * pn(p, 7, 2)) * sm(x0, x0 - 9, p[:, 0])


def SM_BiscuitChest():
    h = Thing("SM_BiscuitChest", "BiscuitFur")
    c = Clay((-16, -17, -20), (34, 17, 24), 0.55)
    c.add(egg((8, 0, 0), (17.5, 11.8, 13.4), (0, 6, 0))).add(egg((19, 0, 1.5), (9.0, 9.6, 10.6)), 7).add(cone((-10, 0, 1), (2, 0, 1), 9.2, 10.6), 6).add(cone((17, 0, 7), (23, 0, 12), 9.2, 8.4), 5)
    for s in (-1, 1):
        c.add(egg((14, s * 8.0, -2), (7.6, 4.6, 9.6), (0, 14, 0)), 4)
    marks = lambda p: (np.maximum(sm(-3.5, -8.0, p[:, 2] + 1.4 * pn(p, 5, 6)), dab(p, (30, 0, -2), (12, 7.5, 15))), saddle(p, 21, 6.5))
    furry(h, c, 1700, lambda p: np.stack([-np.ones(len(p)), p[:, 1] * 0.03, np.where(p[:, 0] > 20, -0.9, -0.35)], 1), marks, 4.6, 0.95, 3)
    return h


def SM_BiscuitHaunch():
    h = Thing("SM_BiscuitHaunch", "BiscuitFur")
    c = Clay((-36, -16, -18), (12, 16, 18), 0.55)
    c.add(cone((4, 0, 0), (-12, 0, 0), 9.4, 9.6)).add(egg((-15, 0, 0.5), (13.5, 10.6, 11.4)), 6).add(egg((-22, 0, 2), (8.6, 8.8, 9.2)), 5)
    for s in (-1, 1):
        c.add(egg((-16, s * 7.4, -3), (9.0, 5.0, 9.4), (0, -10, 0)), 4)
    marks = lambda p: (sm(-5.0, -9.0, p[:, 2] + 1.4 * pn(p, 5, 6)), saddle(p, 60, 6.0) * sm(-31, -25, p[:, 0]))
    furry(h, c, 1500, lambda p: np.stack([-np.ones(len(p)), p[:, 1] * 0.02, np.full(len(p), -0.42)], 1), marks, 4.6, 0.95, 5)
    return h


def SM_BiscuitNeck():
    h = Thing("SM_BiscuitNeck", "BiscuitFur")
    c = Clay((-9, -15, -15), (21, 15, 15), 0.5)
    c.add(cone((-2, 0, -0.5), (12, 0, 0.5), 8.8, 7.6)).add(egg((3, 0, -3), (7, 8, 7)), 4)
    marks = lambda p: (sm(-1.5, -5.0, p[:, 2] + 1.2 * pn(p, 4, 6)), sm(3.5, 6.5, p[:, 2] + 1.6 * pn(p, 6, 2)))
    furry(h, c, 1100, lambda p: np.stack([-np.ones(len(p)), p[:, 1] * 0.05, p[:, 2] * 0.05], 1), marks, 4.6, 0.95, 7, keep=lambda p: np.abs(p[:, 0] - 3.5) > 3.0)
    # The harbour ribbon as a neckerchief: a roll, a knot behind, the cloth in front
    ring = Clay((-4, -15, -15), (13, 15, 16), 0.32)
    ang = np.linspace(0, TAU, 49)
    ring.add(path([(3.4 + 0.9 * math.cos(a), 9.7 * math.sin(a), 10.2 * math.cos(a) - 0.6) for a in ang], [1.75 + 0.35 * math.sin(3 * a) for a in ang]))
    ring.push(lambda x, y, z: 0.32 * np.sin(np.arctan2(y, z) * 3 + (x - 3.4) * 2.6) + 0.18 * K.noise(x, y, z, 3, 4))
    ring.add(egg((3.0, 0, 11.2), (2.4, 2.6, 2.1)), 0.6)
    turn = lambda p: 0.5 + 0.5 * np.sin(np.arctan2(p[:, 1], p[:, 2]) * 12 + (p[:, 0] - 3.4) * 0.9)
    band = lambda t: sm(0.44, 0.56, t)
    h.sculpt(ring, "Ribbon", 0.95, -1.0, lambda p: GIVEN(band(turn(p))))
    for s in (-1, 1):                                         # the two ends
        h.fold(lambda u, v, s=s: (3.0 - 8.5 * u + 0.8 * np.sin(u * 5 + v), s * (1.0 + 5.4 * u) + (v - 0.5) * (2.2 + 3.4 * u), 11.6 + 2.8 * np.sin(u * 2.4) + 0.5 * np.sin(v * 6)), 16, 10, "Ribbon", 0.5, 0.95, -1.0, lambda u, v: GIVEN(band(0.5 + 0.5 * np.sin(u * 15))))

    def bib(u, v):                                            # a corner over the breast, folded once
        a = (u - 0.5) * 2
        half = 9.6 * (1 - v) ** 0.85 + 0.25
        y = a * half
        out = 10.6 + 3.4 * np.sin(v * 2.2) - 0.035 * y * y * (1 - v)
        return (5.0 + 15.0 * v * 0.55 + 0.7 * np.sin(a * 5 + v * 4) * v, y, -out * 0.92 - 5.6 * v + 0.6 * np.sin(a * 6 + 1) * (0.3 + v))
    h.fold(bib, 34, 34, "Ribbon", 0.55, lambda u, v: 0.90 + 0.08 * np.cos((u - 0.5) * 10), -1.0, lambda u, v: GIVEN(band(0.5 + 0.5 * np.sin(v * 21 + 0.4))))
    h.k.ball((4.4, 4.4, 4.4), (4.6, 0, -14.2), 20, 12, mat="Brass")                                     # a small bell, so that one knows where he is
    h.k.box((5.0, 0.7, 1.2), (4.8, 0, -15.8), c=0.2, mat="Eye")
    h.k.torus(1.0, 0.35, (0, 0, 0), 14, 6, M=T(4.2, 0, -11.8) @ RX(90), mat="Brass")
    return h


def head_marks(p):
    ax = np.abs(p[:, 1])
    blaze = sm(3.0, 1.6, ax + 0.5 * pn(p, 3, 5) - 0.10 * np.clip(14 - p[:, 0], 0, 20)) * sm(3, 8, p[:, 0])
    muzzle = sm(14.0, 17.5, p[:, 0] + 0.8 * pn(p, 3, 1))
    chin = sm(-0.5, -4.0, p[:, 2] + 0.8 * pn(p, 3, 2))
    brow = dab(p * A3(1, 0, 1) + A3(0, 1, 0) * ax[:, None], (12.0, 4.4, 10.8), (3.4, 1.9, 1.7), 0.25)
    return np.clip(np.maximum(np.maximum(blaze, muzzle), np.maximum(chin, brow)), 0, 1), sm(7.0, 11.5, p[:, 2] + 1.2 * pn(p, 4, 9)) * sm(12, 6, p[:, 0]) * (1 - blaze) * (1 - brow)


def SM_BiscuitHead():
    h = Thing("SM_BiscuitHead", "BiscuitFur")
    c = Clay((-9, -13, -9), (28, 13, 18), 0.36)
    c.add(egg((4.4, 0, 5.4), (9.8, 8.9, 8.6))).add(cone((10, 0, 3.0), (20.6, 0, 1.9), 5.6, 4.0, ((0, 1, 0), 1.0)), 4.5)
    c.add(egg((20.4, 0, 3.2), (3.6, 3.5, 2.8)), 2.0)
    for s in (-1, 1):
        c.add(egg((17.2, s * 2.5, 0.2), (5.2, 2.6, 2.9)), 1.8)                 # the lips hang a little
        c.add(egg((5.6, s * 5.8, 1.2), (6.0, 3.6, 4.8)), 3.0)                  # round cheeks
        c.add(egg((11.0, s * 4.2, 9.4), (3.2, 2.5, 1.6), (0, 24, 0)), 1.8)     # brows, raised
        c.cut(egg((13.0, s * 5.0, 6.7), (2.5, 2.3, 2.4)), 0.7)
        c.cut(egg((24.0, s * 1.2, 2.9), (0.9, 0.6, 0.6)), 0.3)
    c.cut(cone((13.5, 0, -3.2), (25, 0, -2.6), 0.9, 0.5), 0.8)
    short = lambda p: np.interp(p[:, 0], (-6, 4, 12, 20), (4.4, 2.8, 1.5, 0.9))
    furry(h, c, 2300, lambda p: np.stack([-np.ones(len(p)), np.sign(p[:, 1]) * 0.35, np.where(p[:, 2] > 5, 0.10, -0.55)], 1), head_marks, short, lambda p: np.interp(p[:, 0], (-6, 6, 20), (0.95, 0.7, 0.42)), 11, 0.86,
          keep=lambda p: (np.linalg.norm(np.stack([p[:, 0] - 13.2, np.abs(p[:, 1]) - 5.0, p[:, 2] - 6.7], 1), axis=1) > 2.9) & (p[:, 0] < 21.5))
    for s in (-1, 1):
        e = Clay((9, min(s * 1.5, s * 8), 3.5), (16, max(s * 1.5, s * 8), 10), 0.2)       # clay: balls this small would be left out of the light version
        e.add(egg((12.3, s * 4.6, 6.7), (2.2, 2.05, 2.2)))
        h.sculpt(e, "Eye", 1.0, 0.0, GIVEN(0.0), tris=1200)
        h.k.ball((0.95, 0.95, 0.95), (14.05, s * 5.25, 7.75), 10, 7, mat="Linen", wear=0.0)
        lid = Clay((9, min(s * 1.5, s * 8.5), 3.5), (17, max(s * 1.5, s * 8.5), 11), 0.22)
        lid.add(egg((12.3, s * 4.6, 6.75), (2.55, 2.4, 2.55))).cut(egg((14.6, s * 5.7, 6.4), (2.6, 2.7, 2.05)), 0.3).cut(egg((12.3, s * 4.6, 6.7), (2.12, 2.0, 2.12)))
        h.sculpt(lid, "BiscuitFur", 0.42, 0.8, GIVEN(0.0))
        for i in range(3):                                    # whisker spots
            h.k.ball(0.5, (18.4 + i * 1.2, s * (4.35 - 0.35 * i), 0.8 - 0.6 * (i % 2)), 7, 5, mat="Eye")
    n = Clay((20, -4, 0.5), (28, 4, 8), 0.24)                 # the nose
    n.add(egg((24.0, 0, 4.4), (1.9, 2.5, 1.75))).add(cone((24.2, 0, 3.6), (24.2, 0, 1.8), 0.9, 0.6), 0.6)
    for s in (-1, 1):
        n.cut(egg((25.6, s * 1.15, 4.0), (0.9, 0.62, 0.6), (0, 0, s * 20)), 0.25)
    h.sculpt(n, "Eye", 1.0, 0.0, GIVEN(0.0))
    return h


def SM_BiscuitJaw():
    h = Thing("SM_BiscuitJaw", "BiscuitFur")
    c = Clay((-4, -7, -7), (17, 7, 4), 0.3)
    c.add(cone((0, 0, -1.4), (11.2, 0, -1.0), 3.7, 2.6, ((0, 0, 1), 0.75))).cut(egg((8, 0, 1.4), (7.6, 2.1, 1.5)), 0.5)
    furry(h, c, 320, lambda p: np.stack([-np.ones(len(p)), p[:, 1] * 0.0, np.full(len(p), -0.3)], 1), lambda p: (np.ones(len(p)), np.zeros(len(p))), 1.5, 0.45, 13, 0.86, keep=lambda p: p[:, 2] < -0.8)
    t = Clay((0, -3.5, -9), (18, 7, 4), 0.26)                 # the tongue has slipped out on the left
    t.add(path([(1, 0, 0.2), (7, 0.4, 0.8), (11.5, 1.6, 0.5), (13.8, 2.6, -1.8), (14.2, 3.0, -5.0)], [1.5, 1.8, 2.0, 2.1, 1.5]))
    t.both(lambda x, y, z: np.abs(np.where(x < 12.6, z - np.interp(x, (0, 7, 11.5, 13), (0.2, 0.8, 0.5, -0.4)), (x - 13.7) * 0.9)) - 0.55)
    t.push(lambda x, y, z: -0.22 * np.exp(-((y - np.interp(x, (0, 7, 11.5, 14), (0, 0.4, 1.6, 2.8))) / 0.35) ** 2))
    h.sculpt(t, "Skin", 0.95, 0.0, GIVEN(0.0))
    for s in (-1, 1):
        h.k.lathe([(0.75, 0), (0.5, 1.2), (0, 2.2)], 10, M=T(10.2, s * 1.9, 0.2), mat="Bone")
        for i in range(4):
            h.k.lathe([(0.5, 0), (0.35, 0.6), (0, 1.0)], 8, M=T(7.8 - 1.5 * i, s * 2.2, 0.2), mat="Bone")
    return h


def ear(name, side, mat_marks, bones, wide, up):
    h = Thing(name, "BiscuitFur")
    pts = np.array([tuple(q) for q in curve([tuple(q) for q in bones], 22)])
    t = np.linspace(0, 1, 22)
    w = np.interp(t, (0, 0.2, 0.5, 0.8, 1), wide)
    c = Clay(pts.min(0) - 7, pts.max(0) + 7, 0.3)
    tan = np.gradient(pts, axis=0)
    tan /= np.linalg.norm(tan, axis=1, keepdims=True)
    across = np.cross(tan, np.array(up, float))
    across /= np.linalg.norm(across, axis=1, keepdims=True)
    out = np.cross(across, tan)
    for i in range(21):                                       # a leaf of flesh, a little cupped
        for k in np.linspace(-1, 1, 7):
            a, b = pts[i] + across[i] * w[i] * k * 0.8 - out[i] * 1.1 * k * k, pts[i + 1] + across[i + 1] * w[i + 1] * k * 0.8 - out[i + 1] * 1.1 * k * k
            c.add(cone(a, b, 0.85, 0.85), 0.7)
    near = lambda p: np.argmin(np.linalg.norm(p[:, None] - pts[None], axis=2), 1)
    inner = lambda p: sm(0.2, -0.5, ((p - pts[near(p)]) * out[near(p)]).sum(1))
    h.sculpt(c, "BiscuitFur", lambda p: 0.86 - 0.36 * inner(p), lambda p: mat_marks[1] - 1.0 * (mat_marks[1] < 0.05), lambda p: GIVEN(np.full(len(p), mat_marks[0])))
    h.coat(c, 620, lambda p: tan[near(p)], 2.5, 0.62, "BiscuitFur", keep=lambda p: inner(p) < 0.4, wear=mat_marks[0], cover=mat_marks[1], seed=17 + side, shade=(0.72, 1.0))
    return h


def SM_BiscuitEarWhite():
    # His left ear, +Y: white; it stands at the root and then flops outwards, so that one sees it from above
    return ear("SM_BiscuitEarWhite", 1, (1.0, 0.0), [(0, -0.6, -1.8), (-0.6, 2.4, 3.2), (0.4, 6.4, 5.2), (2.4, 10.6, 2.6), (4.2, 12.6, -3.4)], (3.2, 4.8, 5.8, 4.8, 1.2), (-0.10, -0.15, 1.0))


def SM_BiscuitEarBrown():
    # The right ear, -Y: hangs
    return ear("SM_BiscuitEarBrown", 2, (0.0, 1.0), [(0, 0, -0.5), (-1.0, -3.2, 1.2), (-0.8, -5.6, -2.6), (0.8, -6.4, -8.0), (2.4, -6.2, -13.2)], (3.0, 4.4, 5.4, 4.8, 1.2), (0.1, -1.0, 0.25))


SOCK = lambda z0: (lambda p: (sm(z0 + 1.5, z0 - 1.5, p[:, 2] + 1.2 * pn(p, 3, 4)), np.zeros(len(p))))
DOWN = lambda p: np.stack([np.full(len(p), -0.25), np.zeros(len(p)), -np.ones(len(p))], 1)


def paw(c, x, z, s=1.0):
    c.add(egg((x, 0, z), (5.4 * s, 4.9 * s, 3.5 * s)), 2.4)
    for y in (-3.3, -1.15, 1.15, 3.3):
        c.add(egg((x + (4.2 - 0.12 * y * y) * s, y * s, z - 0.7 * s), (2.7 * s, 1.55 * s, 2.5 * s)), 0.7)


def nails(h, x, z, s=1.0):
    for y in (-3.3, -1.15, 1.15, 3.3):
        a = x + (6.4 - 0.12 * y * y) * s
        h.k.sweep([(a - 0.6, y * s, z - 0.6), (a + 0.7, y * s, z - 1.4), (a + 1.1, y * s, z - 2.3)], [0.55, 0.45, 0.12], 8, mat="Eye")


def SM_BiscuitArm():
    h = Thing("SM_BiscuitArm", "BiscuitFur")
    c = Clay((-10, -8, -24), (10, 8, 8), 0.42)
    c.add(egg((0, 0, -3), (7.0, 5.0, 8.6), (0, 10, 0))).add(cone((0, 0, -4), (0, 0, -16.5), 5.0, 4.0), 3)
    furry(h, c, 460, DOWN, lambda p: (np.zeros(len(p)), np.zeros(len(p))), 3.4, 0.8, 21)
    return h


def SM_BiscuitFore():
    h = Thing("SM_BiscuitFore", "BiscuitFur")
    c = Clay((-8, -8, -21.5), (13, 8, 6), 0.38)
    c.add(cone((0, 0, 0), (-0.3, 0, -13), 4.0, 3.3)).add(egg((0, 0, -12), (3.8, 3.6, 3.6)), 2)
    paw(c, 1.6, -16.4)
    c.both(lambda x, y, z: -19.6 - z)
    furry(h, c, 460, DOWN, SOCK(-7), 2.3, 0.62, 23, keep=lambda p: p[:, 2] > -15.5)
    nails(h, 1.6, -16.4)
    return h


def SM_BiscuitThigh():
    h = Thing("SM_BiscuitThigh", "BiscuitFur")
    c = Clay((-13, -9, -27), (13, 9, 11), 0.45)
    c.add(egg((-0.5, 0, -4), (9.0, 5.6, 10.0), (0, -10, 0))).add(cone((0, 0, -6), (0, 0, -18.5), 5.8, 4.1), 4)
    furry(h, c, 560, DOWN, lambda p: (np.zeros(len(p)), sm(-2, 3, p[:, 2]) * 0.8), 3.8, 0.85, 25)
    return h


def SM_BiscuitShank():
    h = Thing("SM_BiscuitShank", "BiscuitFur")
    c = Clay((-14, -8, -25), (12, 8, 7), 0.38)
    c.add(cone((0, 0, 0), (-5.2, 0, -10.6), 4.2, 2.9)).add(egg((-6.0, 0, -11.2), (3.0, 2.6, 3.2)), 1.6).add(cone((-5.4, 0, -11), (-1.8, 0, -18), 2.8, 2.9), 2)
    paw(c, 0.8, -19.4, 0.98)
    c.both(lambda x, y, z: -22.6 - z)
    furry(h, c, 460, DOWN, SOCK(-13), 2.3, 0.62, 27, keep=lambda p: p[:, 2] > -18.5)
    nails(h, 0.8, -19.4, 0.98)
    return h


def SM_BiscuitTail():
    h = Thing("SM_BiscuitTail", "BiscuitFur")
    pts = np.array([tuple(q) for q in curve([(2, 0, -1), (-7, 0, 1.0), (-15, 0, 6.5), (-19.0, 0, 14.5), (-15.5, 0, 22.5), (-9.5, 0, 24.5)], 24)])
    c = Clay((-30, -9, -9), (9, 9, 33), 0.4)
    c.add(path([tuple(p) for p in pts], list(np.interp(np.linspace(0, 1, 24), (0, 0.3, 0.7, 1), (2.7, 2.5, 2.3, 0.9)))))
    tan = np.gradient(pts, axis=0)
    near = lambda p: np.argmin(np.linalg.norm(p[:, None] - pts[None], axis=2), 1)
    marks = lambda p: (sm(16, 18, near(p) + 1.5 * pn(p, 3, 3)), sm(5, 2, near(p) + 1.0 * pn(p, 3, 3)) * 0.9)
    out = lambda p: tan[near(p)] / np.linalg.norm(tan[near(p)], axis=1, keepdims=True) + 0.34 * (p - pts[near(p)]) / 2.6
    furry(h, c, 900, out, marks, lambda p: np.interp(near(p), (0, 8, 16, 23), (3.6, 6.0, 7.0, 4.2)), 0.72, 29, lift=0.40)
    e = Clay((-34, -12, -12), (9, 12, 36), 0.45)              # the light one has no tufts: a brush in five flaring steps instead of the bare tail
    e.add(path([tuple(q) for q in pts], list(np.interp(np.linspace(0, 1, 24), (0, 0.2, 0.7, 1), (2.6, 3.2, 3.6, 1.2)))))
    for i, r in ((1, 3.6), (6, 4.9), (10, 5.6), (14, 5.9), (18, 5.0)):
        a, b = pts[i], pts[min(i + 5, 23)] + 0.6 * (pts[min(i + 5, 23)] - pts[min(i + 4, 22)])
        e.add(cone(tuple(a), tuple(b), 2.2, r), 0.8)
    e.add(cone(tuple(pts[20]), tuple(pts[23] + 4.5 * (pts[23] - pts[22]) / np.linalg.norm(pts[23] - pts[22])), 3.6, 0.5), 1.5)
    e.push(lambda x, y, z: 0.5 * np.sin(np.arctan2(y, z - 12 + 0.6 * x) * 7 + 0.9 * x))
    h.stand_in = e
    return h


# ---------------------------------------------------------------- Old Nan

AXIS0, AXIS1 = A3(16, 0, 7), A3(-40, 0, 37)                    # mouth of the cask and its far end, in the frame of her body
CASK = kc.aim(Vector(tuple(AXIS1 - AXIS0)), tuple(AXIS0))
LONG = float(np.linalg.norm(AXIS1 - AXIS0))
ROUND = lambda t: 27.5 + 7.5 * np.sin(np.clip(t, 0, 1) * math.pi) ** 0.8


def SM_NanShell():
    h = Thing("SM_NanShell", "OldShell")
    c = Clay((-34, -48, -26), (52, 48, 30), 0.75)
    c.add(egg((8, 0, 0), (35, 40, 17.5))).add(egg((26, 0, 3), (17, 30, 14)), 9)
    c.add(egg((-6, 0, -8), (28, 32, 12)), 8)
    for s in (-1, 1):
        c.add(egg((23, s * 23, 5), (13, 11, 10)), 7)                             # shoulders of the shell
        c.add(path([(43, s * 3, 9.5), (41, s * 12, 12.5), (34, s * 21, 12.5)], [2.6, 3.8, 2.6]), 3.0)       # the sulky brow
        c.cut(egg((43, s * 12, 5.5), (6.0, 6.4, 4.4)), 2.0)
        c.add(egg((40, s * 6.5, -5), (6.0, 5.2, 6.4), (0, 0, s * -18)), 2.5)     # cheeks
        c.cut(cone((44, s * 1.0, -4), (40, s * 1.2, -16), 0.9, 0.8), 0.9)
    c.push(lambda x, y, z: 0.9 * K.noise(x, y, z, 9, 3) + 0.5 * np.abs(K.noise(x, y, z, 4.5, 8)) + 0.75 * np.sin(np.hypot(x - 46, y * 0.8) * 0.42) * K.step01(-6, 6, z))
    lumps = np.random.default_rng(4)
    for _ in range(46):
        a, b = lumps.uniform(-2.2, 2.2), lumps.uniform(0.1, 0.9)
        q = A3(10 + 34 * math.cos(a) * math.cos(b), 39 * math.sin(a) * math.cos(b), 17 * math.sin(b))
        c.add(egg(tuple(q), (lumps.uniform(1.2, 2.6),) * 3), 1.6)
    moss = lambda p: np.clip(sm(5, 14, p[:, 2] + 6 * pn(p, 14, 2)) * sm(38, 28, p[:, 0]) * 1.1, 0, 1)
    h.sculpt(c, "OldShell", lambda p: 0.70 + 0.30 * sm(-14, 10, p[:, 2]), moss, 1.0)
    for s in (-1, 1):                                         # feelers that hang like a moustache, and the two small jaws
        for i, (y, l) in enumerate(((3.0, 17), (5.6, 14), (8.2, 10))):
            h.tube([tuple(q) for q in curve([(43.5 - i, s * y, -5), (48 - i, s * (y + 2.6), -8), (47 - i, s * (y + 5.4 + i), -8 - l * 0.6), (43 - i, s * (y + 6.6 + i), -7 - l)], 16)], [2.1, 1.8, 1.3, 0.5], 12, "OldShell", 0.08, 3.0, ribs=0, shade=0.95)
        j = Clay((36, min(0, s * 9), -20), (50, max(0, s * 9), -4), 0.4)
        j.add(egg((43, s * 3.4, -11), (3.0, 3.0, 6.0), (0, 0, s * 10)))
        h.sculpt(j, "OldShell", 0.8)
        h.tube([tuple(q) for q in curve([(44, s * 5, 7), (56, s * 13, 13), (66, s * 25, 9)], 18)], [0.9, 0.6, 0.2], 8, "OldShell", 0.1, 3.0, shade=0.8)
    h.barnacles([((q[0], q[1], q[2]), (q[0] * 0.01, q[1] * 0.02, 1), r) for q, r in ((A3(26, 29, 11), 3.2), (A3(21, 33, 9), 2.3), (A3(30, 26, 12.5), 2.0), (A3(24, -30, 11), 2.6), (A3(18, -34, 8.5), 3.4), (A3(32, -8, 15.5), 1.7))], "Shell", 18)
    return h


def A3_stack(*v):
    return np.stack(np.broadcast_arrays(*v), -1)


def SM_NanCask():
    h = Thing("SM_NanCask", "Wood")
    n = 17
    arc = TAU / n
    for i in range(n):                                        # staves
        def bend(p, i=i):
            t = p[:, 2] / LONG + 0.5
            r = ROUND(t) + p[:, 0]
            a = i * arc + p[:, 1] / 34.0
            return np.stack([r * np.cos(a), r * np.sin(a), p[:, 2] + LONG / 2], 1)
        h.plank((3.4, 34.0 * arc - 0.35, LONG + 2.0 * math.sin(i * 2.3)), CASK, "Wood", 1.35, 0.8, 0.34, 0.2, i * 1.9 + 1, 0.22, 0.86 + 0.14 * ((i * 7) % 5) / 4,
                cover=lambda p: 0.0, along=2, bow=bend)
    for t, w in ((0.05, 4.2), (0.22, 3.6), (0.78, 3.6), (0.95, 4.2)):                    # hoops, one with its rivets
        r = float(ROUND(t)) + 1.7
        z = t * LONG
        h.k.lathe([(r - 0.6, -w / 2), (r + 0.9, -w / 2 + 0.25), (r + 1.1, 0), (r + 0.9, w / 2 - 0.25), (r - 0.6, w / 2)], 72, (0, 0, z), closed=True, M=CASK, mat="Rust")
        for a in (0.4, 0.62):
            h.k.ball((1.9, 1.9, 1.9), ((r + 1.0) * math.cos(a), (r + 1.0) * math.sin(a), z), 12, 8, M=CASK, mat="Rust")
    # The far end: boards, and a round window with a light behind it and striped curtains
    R = 26.0
    ys = np.linspace(-R, R, 7)
    for i in range(6):
        y, wide = (ys[i] + ys[i + 1]) / 2, ys[1] - ys[0] - 0.4
        reach = 2 * math.sqrt(max(R * R - (max(0, abs(y) - wide / 2)) ** 2, 9))
        h.plank((reach, wide, 2.6), CASK @ T(0, y, LONG - 5.0), "Wood", 1.4, 0.6, 0.3, 0.1, 30 + i, 0.3, 0.78, along=0)
    W = CASK @ T(0, 0, LONG - 3.6)
    h.k.lathe([(11.0, -1.0), (15.4, -0.6), (16.4, 1.0), (15.4, 2.6), (12.8, 3.2), (11.0, 2.2)], 56, closed=True, M=W, mat="Brass")
    for i in range(8):
        a = TAU * (i + 0.5) / 8
        h.k.ball((2.2, 2.2, 1.6), (14.2 * math.cos(a), 14.2 * math.sin(a), 3.0), 12, 7, M=W, mat="Brass")
    h.k.lathe([(0, 0.9), (7, 0.8), (11.6, 0.2)], 40, M=W, mat="Amber", sh=0.62)
    h.k.box((23, 1.2, 1.4), (0, 0, 1.5), c=0.3, M=W, mat="Brass")
    h.k.box((1.2, 23, 1.4), (0, 0, 1.5), c=0.3, M=W, mat="Brass")
    # -X of this frame is up once the cask lies on her back
    up = np.array(W.to_3x3().inverted() @ Vector((0, 0, 1)))
    up2 = up[:2] / np.linalg.norm(up[:2])
    side = np.array([-up2[1], up2[0]])
    Wm = np.array(W)

    def curtain(s):
        def fn(u, v):
            drop = 10.5 - 15.0 * v
            wide = np.sqrt(np.maximum(10.8 ** 2 - np.clip(drop, -10.4, 10.4) ** 2, 0.5))
            x = s * (wide - u * wide * (0.62 - 0.30 * np.sin(v * math.pi)))
            z = 1.0 + 0.45 * np.sin(u * 17)
            p = np.stack([side[0] * x + up2[0] * drop, side[1] * x + up2[1] * drop, z], -1)
            return p @ Wm[:3, :3].T + Wm[:3, 3]
        return fn
    for s in (-1, 1):
        h.fold(curtain(s), 26, 20, "Ribbon", 0.3, 0.92, -1.0, lambda u, v: GIVEN(sm(0.44, 0.56, 0.5 + 0.5 * np.sin(v * 17))))
    # A stovepipe out of the upper side, a bracket for the lamp over the mouth
    top = lambda t, lift=0.0: AXIS0 + (AXIS1 - AXIS0) * t + (ROUND(t) + lift) * UP
    UP = np.cross((AXIS1 - AXIS0) / LONG, A3(0, 1, 0))
    UP = UP if UP[2] > 0 else -UP
    p = top(0.62, -1.5)
    h.k.lathe([(0, 0), (6.4, 0), (6.8, 1.2), (5.2, 2.6), (4.4, 3.6)], 32, M=kc.aim(Vector(tuple(UP)), tuple(p)), mat="Rust")
    q = p + A3(-3, 0, 17)
    h.tube([tuple(v) for v in curve([tuple(p), tuple(p + UP * 7), tuple(q - A3(0, 0, 3)), tuple(q)], 26)], [3.5, 3.5, 3.5, 3.6], 24, "Rust", 0.03, 5.0, shade=0.95)
    for t0 in (0.35, 0.75):
        r = p + UP * 7 * t0 * 1.2
        h.k.torus(3.8, 0.5, (0, 0, 0), 28, 8, M=kc.aim(Vector(tuple(UP)), tuple(r)), mat="Rust")
    h.k.lathe([(7.8, 0), (6.4, 1.6), (0, 4.6)], 28, tuple(q + A3(0, 0, 3.0)), mat="Rust")
    for a in range(3):
        h.k.box((0.6, 1.2, 3.8), (3.4, 0, 1.4), c=0.1, M=T(*q) @ RZ(120 * a), mat="Rust")
    b0, b1 = top(0.30, 0.5), top(0.02, 1.5)
    hook = NAN_LAMP
    h.tube([tuple(v) for v in curve([tuple(b0), tuple(b1 + UP * 3), tuple(b1 + A3(7, 0, 13)), tuple(hook + A3(-7, 0, 6.5)), tuple(hook + A3(0, 0, 5.4)), tuple(hook + A3(2.4, 0, 2.2)), tuple(hook + A3(0, 0, 0.2))], 46)],
           [1.9, 1.9, 1.7, 1.5, 1.2, 1.0, 0.8], 14, "Rust", 0.05, 4.0, shade=1.0)
    h.tube([tuple(v) for v in curve([tuple(b1 + UP * 1.5), tuple(b1 + A3(8, 0, 4)), tuple(b1 + A3(13, 0, 14.5))], 18)], [1.1, 1.1], 10, "Rust", 0.05, 4.0)
    # What grows on her: weed over the hoops, shells in the lee of the pipe
    Ci = np.array(CASK)
    on = lambda t, a, lift=0.0: (np.array([(float(ROUND(t)) + 1.7 + lift) * math.cos(a), (float(ROUND(t)) + 1.7 + lift) * math.sin(a), t * LONG, 1.0]) @ Ci.T)[:3]
    a_up = math.atan2(*(np.array(CASK.to_3x3().inverted() @ Vector(tuple(UP)))[[1, 0]]))
    rng = np.random.default_rng(12)
    spots = []
    for _ in range(34):
        s = 1 if rng.random() < 0.6 else -1
        t, a = np.clip(rng.normal(0.30, 0.10), 0.1, 0.9), a_up + s * abs(rng.normal(0.95, 0.22))
        spots.append((tuple(on(t, a)), tuple(on(t, a, 5) - on(t, a)), rng.uniform(1.0, 2.8)))
    h.barnacles(spots, "Shell", 14)
    for i in range(9):
        t, s = 0.13 + 0.09 * i, 1 if i % 2 else -1
        way = [tuple(on(t + 0.015 * k * math.sin(i), a_up + s * (0.25 + 0.21 * k), 0.8 + 0.4 * (k % 2))) for k in range(8)]
        h.blade(way, [1.0, 2.0, 2.3, 1.8, 1.4, 0.3], "Kelp", 5, 40, 0.30, 3.0, tuple(AXIS1 - AXIS0), 0.5, 0.95, i * 1.3)
    m = Clay(AXIS0 + (AXIS1 - AXIS0) * 0.5 - 44, AXIS0 + (AXIS1 - AXIS0) * 0.5 + 48, 1.0)               # cushions of moss on the upper side
    for _ in range(60):
        t, a = rng.uniform(0.28, 0.93), a_up + rng.normal(0, 0.55)
        r = rng.uniform(1.6, 5.4)
        m.add(egg(tuple(on(t, a, -0.8)), (r, r, r * 0.42), Matrix(np.array(kc.aim(Vector(tuple(on(t, a, 5) - on(t, a)))).to_3x3()).tolist())), 1.5)
    m.push(lambda x, y, z: 1.3 * K.noise(x, y, z, 5.0, 3) + 0.6 * K.noise(x, y, z, 2.4, 5))
    h.sculpt(m, "Moss", 1.0, 0.0, 0.5)
    return h


NAN_LAMP = A3(45, 0, 64)                                       # where the lamp hangs, in the frame of her body


def SM_NanLamp():
    h = Thing("SM_NanLamp", "Brass")
    k = h.k
    k.torus(2.2, 0.5, (0, 0, 0), 26, 9, M=T(0, 0, -1.8) @ RX(90))
    k.lathe([(0, -4.0), (1.6, -4.2), (2.0, -5.4), (4.4, -6.6), (5.0, -7.6), (8.6, -9.6), (9.4, -10.8), (9.0, -11.8), (7.4, -12.0), (0, -12.0)], 44)
    for i in range(6):                                        # vents in the cap
        a = TAU * i / 6
        k.ball((1.9, 1.9, 1.4), (6.4 * math.cos(a), 6.4 * math.sin(a), -8.6), 10, 6, mat="Eye")
    k.lathe([(0, -12.2), (4.6, -12.4), (6.4, -14.4), (6.9, -19), (6.4, -23.6), (4.8, -25.8), (0, -26)], 40, mat="Amber")
    for i in range(8):
        a = TAU * i / 8
        k.sweep([(7.6 * math.cos(a), 7.6 * math.sin(a), -11.8), (8.1 * math.cos(a), 8.1 * math.sin(a), -19), (7.6 * math.cos(a), 7.6 * math.sin(a), -26.2)], 0.5, 8)
    for z, r in ((-15.4, 7.95), (-22.6, 7.95)):
        k.torus(r, 0.42, (0, 0, z), 44, 7)
    k.lathe([(0, -26), (7.6, -26), (8.8, -26.8), (8.8, -28.4), (7.2, -29.6), (3.0, -30.4), (1.6, -32.2), (0, -32.6)], 44)
    # A bow of the harbour ribbon round the neck of it
    for s in (-1, 1):
        def loop(u, v, s=s):
            a = u * TAU
            r = 4.2 * np.abs(np.sin(a / 2)) ** 0.7
            return (3.2 + (v - 0.5) * 2.4 + 0.5 * np.sin(a), s * (0.9 + (1 - np.cos(a)) * 3.0), -4.6 + r * 0.55 * np.sin(a) * 1.4 + 0.4 * (1 - np.cos(a)))
        h.fold(loop, 40, 8, "Ribbon", 0.4, 0.95, -1.0, lambda u, v: GIVEN(sm(0.44, 0.56, 0.5 + 0.5 * np.sin(u * 32))))
        h.fold(lambda u, v, s=s: (3.6 + 1.2 * np.sin(u * 3) + 0.4 * np.sin(v * 5), s * (0.6 + 4.6 * u) + (v - 0.5) * (1.6 + 1.6 * u), -5.0 - 6.6 * u), 22, 8, "Ribbon", 0.4, 0.92, -1.0, lambda u, v: GIVEN(sm(0.44, 0.56, 0.5 + 0.5 * np.sin(u * 16))))
    b = Clay((0.5, -3, -8), (7, 3, -2), 0.26)
    b.add(egg((3.6, 0, -4.8), (1.5, 1.5, 1.6)))
    h.sculpt(b, "Ribbon", 0.95, -1.0, GIVEN(1.0))
    return h


def SM_NanEye():
    h = Thing("SM_NanEye", "OldShell")
    c = Clay((-6, -6, -4), (8, 6, 18), 0.32)
    c.add(path([(0, 0, -2), (0.6, 0, 4), (0.4, 0, 8.5)], [2.9, 2.3, 2.6])).push(lambda x, y, z: 0.25 * np.sin(z * 1.9))
    c.add(egg((0.4, 0, 12), (4.5, 4.7, 4.5)), 0.8).cut(egg((4.2, 0, 10.6), (4.3, 5.2, 2.5)), 0.4)      # the lid hangs: she has seen better days
    h.sculpt(c, "OldShell", 0.95, 0.0, 1.0)
    h.k.ball((8.0, 8.4, 8.0), (0.7, 0, 11.8), 30, 20, mat="Eye")
    h.k.ball(1.2, (4.05, 1.3, 12.3), 10, 7, mat="Linen", wear=0.0)
    return h


def shellwork(h, c, seed, low=0.72):
    c.push(lambda x, y, z: 0.40 * K.noise(x, y, z, 5, seed) + 0.28 * np.abs(K.noise(x, y, z, 2.4, seed + 2)))
    h.sculpt(c, "OldShell", lambda p: low + (1 - low) * sm(-8, 8, p[:, 2]), lambda p: 0.55 * sm(1, 6, p[:, 2] + 4 * pn(p, 7, seed)), 1.0)


def SM_NanArm():
    h = Thing("SM_NanArm", "OldShell")
    c = Clay((-9, -12, -12), (38, 12, 12), 0.5)
    c.add(egg((1, 0, 0), (7.4, 7.0, 7.0))).add(cone((4, 0, 0), (24, 0, 0), 6.2, 7.4), 3).add(egg((27, 0, 0), (6.4, 7.8, 7.8)), 2.4)
    for i in range(5):
        c.add(egg((8 + 4.6 * i, 0, 6.6 + 0.4 * i), (1.9, 1.7, 1.7)), 1.0)
    shellwork(h, c, 5)
    return h


def ivory(p, z0, z1):
    """The pale, worn tips of a claw."""
    return sm(z0, z1, p[:, 0] + 2.2 * pn(p, 5, 3))


def SM_NanClaw():
    # The right one: a great blunt claw as big as her head, with a keel, blunt knobs and molars for cracking, and a knitted cuff at the wrist
    h = Thing("SM_NanClaw", "OldShell")
    c = Clay((-8, -22, -24), (66, 22, 26), 0.55)
    c.add(cone((0, 0, 0), (7, 0, -0.5), 6.0, 7.6)).add(egg((21, 0.6, -1.5), (16.5, 13.5, 15.0), (0, -8, 0)), 5)                     # the palm, flat at the sides
    c.add(egg((13, 0, 6.5), (9.5, 9.0, 8.0)), 5)                                                                                   # the heel of the hinge
    c.add(path([(26, 0, -9.0), (38, -0.5, -12.0), (49, -1.6, -10.0), (57, -2.4, -4.0), (60.5, -2.6, 2.0)], [9.5, 8.0, 6.0, 3.6, 1.0]), 4)   # the fixed finger, bent like a sickle
    for s in (-1, 1):
        c.cut(path([(28, s * 15.5, -3), (40, s * 11.5, -9), (50, s * 8.5, -7)], [2.6, 1.8, 0.8]), 3.0)                                # hollow along the finger
        c.add(path([(8, s * 8.0, 5.0), (17, s * 13.2, 6.5), (26, s * 13.2, 4.0), (31, s * 11.0, 0.0)], [1.4, 2.2, 2.0, 1.0]), 2.4)      # rim of the hinge
    c.cut(egg((36, 0, 8.0), (15.5, 7.6, 11.0), (0, 18, 0)), 1.6)                                                                    # the gape
    for i, (x, z, r) in enumerate(((29, -2.4, 2.6), (33.6, -4.6, 3.0), (38.8, -5.6, 2.8), (43.6, -5.6, 2.3), (48, -4.6, 1.8), (52, -2.6, 1.4))):
        c.add(egg((x, -0.5 - 0.2 * i, z), (r * 0.95, r * 1.25, r), (0, 0, 0)), 0.8)                                                # molars
    for i in range(7):                                                                                                            # knobs along the keel below and at the heel
        x = 8 + 6.8 * i
        c.add(egg((x, -0.3 * i, (-14.2, -17.0, -18.2, -19.0, -19.4, -17.2, -13.2)[i]), (2.6 - 0.12 * i, 2.2, 2.6 - 0.15 * i)), 1.4)
    for i, (x, a, r) in enumerate(((12, 0.45, 2.3), (12, -0.45, 2.3), (17, 1.25, 2.1), (17, -1.25, 2.1), (24, 1.45, 1.9), (24, -1.45, 1.9), (20, 1.9, 1.7), (20, -1.9, 1.7))):
        c.add(egg((x, 13.8 * math.sin(a), 14.5 * math.cos(a) - 1), (r, r, r)), 1.2)
    c.push(lambda x, y, z: 0.35 * K.noise(x, y, z, 5, 7) + 0.25 * np.abs(K.noise(x, y, z, 2.4, 9)) + 0.35 * np.sin(np.hypot(x - 8, z - 6) * 0.75) * K.step01(14, 20, x) * K.step01(6, 10, np.abs(y)))
    tip = lambda p: ivory(p, 41, 55)
    bite = lambda p: sm(-1.5, 1.5, p[:, 2] + 0.05 * (p[:, 0] - 42) ** 2 * (p[:, 0] < 42) + 9.5) * sm(26, 30, p[:, 0]) * sm(6.5, 4.0, np.abs(p[:, 1]))
    h.sculpt(c, "OldShell", lambda p: 0.74 + 0.26 * sm(-14, 6, p[:, 2]), lambda p: 0.75 * sm(4, 12, p[:, 2] + 5 * pn(p, 8, 7)) * (1 - tip(p)) - 1.0 * (tip(p) > 0.5),
             lambda p: np.where(np.maximum(tip(p), bite(p)) > 0.08, GIVEN(0.95 * np.maximum(tip(p), bite(p))), 1.0))
    h.barnacles([((20, 13.8, -3), (0, 1, 0.1), 3.0), ((15, 13.0, -6.4), (0, 1, -0.2), 2.1), ((25, 13.2, -7.0), (0.1, 1, -0.2), 1.7), ((17, -13.2, -4), (0, -1, 0), 2.6), ((22, -13.6, -8), (0, -1, -0.2), 1.8)], "Shell", 16)
    cuff = Clay((-4, -13, -13), (12, 13, 13), 0.34)
    cuff.add(rod((2.6, 0, 0), 9.4, 4.4, (0, 90, 0), 1.6)).push(lambda x, y, z: 0.42 * np.sin(np.arctan2(y, z) * 26) + 0.2 * np.sin(x * 3.2))
    h.sculpt(cuff, "Ribbon", 0.95, -1.0, lambda p: GIVEN(sm(0.42, 0.58, 0.5 + 0.5 * np.sin(p[:, 0] * 2.1 + 0.6))))
    return h


def SM_NanPincer():
    # The finger that moves: high in the arch, so that the sky shows between the two even when it rests
    h = Thing("SM_NanPincer", "OldShell")
    c = Clay((-9, -11, -14), (44, 11, 20), 0.42)
    c.add(egg((0, 0, 0), (6.4, 7.4, 6.2))).add(path([(0, 0, 1), (10, 0, 7.0), (21, -0.6, 7.6), (30, -1.4, 3.4), (35.5, -2.0, -4.0), (36.8, -2.2, -8.2)], [6.6, 6.6, 5.6, 4.0, 2.2, 0.8]), 3)
    for s in (-1, 1):
        c.cut(path([(6, s * 8.6, 4), (18, s * 7.8, 5.6), (28, s * 6.0, 2.6)], [1.4, 1.5, 0.6]), 2.4)
    for i, (x, z, r) in enumerate(((9, -0.6, 2.2), (14, 0.6, 2.5), (19.4, 1.0, 2.4), (24.4, -0.2, 2.0), (28.6, -2.8, 1.6), (31.8, -6.0, 1.2))):
        c.add(egg((x, -0.1 * i, z), (r, r * 1.2, r * 1.05)), 0.8)
    for i, (x, z, r) in enumerate(((2, 7.0, 2.3), (8, 12.4, 2.3), (14.4, 14.4, 2.1), (21, 13.6, 1.9), (27, 10.2, 1.5))):
        c.add(egg((x, -0.1 * i, z), (r, r * 0.9, r)), 1.2)
    c.push(lambda x, y, z: 0.30 * K.noise(x, y, z, 5, 9) + 0.22 * np.abs(K.noise(x, y, z, 2.4, 11)))
    tip = lambda p: ivory(p, 21, 32)
    bite = lambda p: sm(3.4, 0.4, p[:, 2]) * sm(6, 10, p[:, 0])
    h.sculpt(c, "OldShell", lambda p: 0.74 + 0.26 * sm(-6, 6, p[:, 2]), lambda p: 0.75 * sm(5, 11, p[:, 2] + 4 * pn(p, 7, 9)) * (1 - tip(p)) - 1.0 * (tip(p) > 0.5),
             lambda p: np.where(np.maximum(tip(p), bite(p)) > 0.08, GIVEN(0.95 * np.maximum(tip(p), bite(p))), 1.0))
    return h


def SM_NanHand():
    # The left one is small and careful
    h = Thing("SM_NanHand", "OldShell")
    c = Clay((-7, -10, -11), (40, 10, 13), 0.46)
    c.add(cone((0, 0, 0), (6, 0, 0), 5.0, 6.0)).add(egg((14, 0, 0.6), (11.5, 7.6, 8.6)), 4).add(path([(21, 0, -2.4), (29, 0, -2.6), (35.5, 0, 1.4)], [4.8, 3.6, 0.9]), 3)
    for i in range(5):
        c.add(egg((23 + 2.4 * i, 0, 1.0 + 0.1 * i), (1.1, 1.4, 1.1)), 0.5)
    c.cut(egg((21, 0, 6.6), (4.4, 3.4, 3.4)), 1.2)
    shellwork(h, c, 11)
    return h


def SM_NanThumb():
    h = Thing("SM_NanThumb", "OldShell")
    c = Clay((-5, -6, -7), (24, 6, 8), 0.36)
    c.add(egg((0, 0, 0), (3.6, 3.4, 3.4))).add(path([(1, 0, 0.6), (8, 0, 2.2), (15, 0, 0.4), (18.6, 0, -3.0)], [3.3, 3.3, 2.2, 0.6]), 2)
    shellwork(h, c, 13)
    return h


def SM_NanThigh():
    h = Thing("SM_NanThigh", "OldShell")
    c = Clay((-10, -10, -37), (10, 10, 9), 0.46)
    c.add(egg((0, 0, 0), (6.2, 5.8, 6.2))).add(cone((0, 0, -3), (0, 0, -24), 5.6, 6.2), 3).add(egg((0, 0, -29), (6.2, 5.8, 5.6)), 3)
    c.push(lambda x, y, z: 0.5 * K.noise(x, y, z, 5, 15) + 0.35 * np.sin(z * 0.9))
    h.sculpt(c, "OldShell", lambda p: 0.78 + 0.22 * sm(-6, 6, p[:, 0]), lambda p: 0.7 * sm(0.0, 0.5, pn(p, 9, 3)), 1.0)
    return h


def SM_NanShin():
    h = Thing("SM_NanShin", "OldShell")
    c = Clay((-9, -9, -45), (9, 9, 8), 0.42)
    c.add(egg((0, 0, 0), (5.4, 5.2, 5.2))).add(path([(0, 0, -2), (0, 0, -16), (0.4, 0, -32), (1.2, 0, -42.6)], [5.2, 4.6, 3.2, 0.9]), 2)
    c.push(lambda x, y, z: 0.4 * K.noise(x, y, z, 4.5, 17) + 0.35 * np.sin(z * 0.8) * K.step01(-30, -8, z))
    h.sculpt(c, "OldShell", lambda p: 0.62 + 0.38 * sm(-40, -20, p[:, 2]), lambda p: 0.8 * sm(-24, -40, p[:, 2]), 1.0)
    return h


# ---------------------------------------------------------------- What the people hold

def grip_wrap(h, low, high, r, mat="Leather"):
    h.k.lathe([(r * 0.9, low), (r + 0.55, low + 0.3), (r + 0.55, high - 0.3), (r * 0.9, high)], 16, mat=mat)
    n = int((high - low) * 9.4)
    h.tube([((r + 0.25) * math.cos(i * 0.52), (r + 0.25) * math.sin(i * 0.52), low + (high - low) * i / n) for i in range(n + 1)], 0.62, 7, mat, 0.06, 2.0, flat=1.0, shade=0.95, drop=True)


def SM_WennaDoor():
    """Her own front door: round-topped, sea green, a porthole with curtains and a lit room behind it. +X is the outside."""
    h = Thing("SM_WennaDoor", "DoorPaint")
    k = h.k
    HALF, SPRING, TOP = 38.0, 29.0, 67.0
    arch = lambda y: SPRING + np.sqrt(np.maximum(HALF ** 2 - np.clip(y, -HALF, HALF) ** 2, 0))
    wide = (15.4, 14.6, 15.8, 14.8, 15.4)
    y = -sum(wide) / 2
    for i, w in enumerate(wide):
        mid = y + w / 2

        def cut(p, mid=mid):
            top = arch(p[:, 1] + mid) + 0.6
            z = np.where(p[:, 2] > 0, p[:, 2] * top / TOP, p[:, 2])
            hole = np.hypot(p[:, 1] + mid, z - 32.0)                          # room for the window
            return np.stack([np.where(hole < 13.6, np.clip(p[:, 0], -0.8, 0.8), p[:, 0]), p[:, 1], z], 1)
        h.plank((5.2, w - 0.35, 2 * TOP), T(0.25 * math.sin(i * 2.1), mid, 0), "DoorPaint", 1.15, 0.8, 0.22, 0.25, i * 2.7 + 3, 0.25, 0.92 + 0.08 * (i % 2), along=2, bow=cut, chips=0.34)
        y += w
    # Rim of iron, bent round the arch
    rim = [(0, -HALF - 0.6, -66)] + [(0, -HALF - 0.6, z) for z in np.linspace(-56, SPRING, 10)] + [(0, -(HALF + 0.6) * math.cos(a), SPRING + (HALF + 0.6) * math.sin(a)) for a in np.linspace(0.12, math.pi - 0.12, 26)] \
        + [(0, HALF + 0.6, z) for z in np.linspace(SPRING, -56, 10)] + [(0, HALF + 0.6, -66)]
    k.sweep(rim, 1.0, 4, mat="Steel", section=[(-3.8, -1.0), (3.8, -1.0), (3.8, 1.0), (-3.8, 1.0)], up=(1, 0, 0))
    for i in range(3, len(rim) - 3, 4):
        p = rim[i]
        s = 1 if p[1] > 0 else -1
        k.ball((2.4, 2.4, 2.4), (3.6, p[1] * 0.99, p[2] * 1.0), 12, 7, mat="Steel")
    k.box((8.4, 78, 5.2), (0, 0, -64.5), c=0.9, mat="Brass")                                            # kick plate
    k.box((1.0, 70, 15), (3.0, 0, -53), c=0.4, mat="Brass")
    for y1 in (-32, -16, 0, 16, 32):
        for z in (-58.6, -47.4):
            k.ball((1.4, 1.8, 1.8), (3.6, y1, z), 10, 6, mat="Brass")
    for z in (-28, 9):                                        # strap hinges with a curl at the end
        k.plate([(-34, -3.0), (4, -2.2), (20, -1.2), (24, -3.4), (29, -2.8), (31, 0), (29, 2.8), (24, 3.4), (20, 1.2), (4, 2.2), (-34, 3.0)], 1.3, c=0.4, mat="Steel", M=T(3.0, 0, z) @ RZ(90) @ RX(90))
        for y1 in (-30, -18, -4, 10):
            k.ball((1.6, 2.0, 2.0), (4.0, y1, z), 10, 6, mat="Steel")
    # Window
    X = T(0, 0, 32.0) @ RY(90)
    for side in (1, -1):
        S = X if side > 0 else T(0, 0, 32.0) @ RY(-90)
        k.lathe([(11.4, 0.5), (11.6, 2.8), (13.0, 4.4), (15.6, 4.6), (16.8, 3.4), (16.6, 1.6)], 60, M=S, mat="Brass")
        for i in range(10):
            a = TAU * (i + 0.5) / 10
            k.ball((1.7, 1.7, 1.3), (14.5 * math.cos(a), 14.5 * math.sin(a), 4.7), 10, 6, M=S, mat="Brass")
    k.lathe([(12.4, 0.4), (12.4, 1.3), (0, 1.3)], 40, M=X, mat="Amber", sh=0.85)
    k.lathe([(12.4, 0.4), (12.4, 1.3), (0, 1.3)], 40, M=T(0, 0, 32.0) @ RY(-90), mat="Amber", sh=0.55)
    k.box((1.6, 1.1, 23.4), (3.0, 0, 32), c=0.3, mat="Brass")
    k.box((1.6, 23.4, 1.1), (3.0, 0, 31), c=0.3, mat="Brass")
    for s in (-1, 1):
        def drape(u, v, s=s):
            z = 11.2 - 17.5 * v
            half = np.sqrt(np.maximum(11.6 ** 2 - np.clip(z, -11.3, 11.3) ** 2, 0.4))
            yy = s * (half - u * half * (0.70 - 0.42 * np.sin(v * math.pi * 0.9)))
            return (1.9 + 0.30 * np.sin(u * 16 + v), yy, 32 + z)
        h.fold(drape, 28, 24, "Ribbon", 0.3, 0.95, -1.0, lambda u, v: GIVEN(sm(0.44, 0.56, 0.5 + 0.5 * np.sin(v * 19))))
    # Letter flap, number, knob; two holes where the knocker was
    k.box((1.6, 22, 7.0), (3.2, 0, -8.5), c=0.6, mat="Brass")
    k.box((1.2, 16.4, 3.0), (4.2, 0, -8.8), c=0.5, mat="Brass", M=T(0.0, 0, 0))
    nine = [(4.2, 3.2 * math.cos(a), 7.2 + 3.2 * math.sin(a)) for a in np.linspace(0.1, TAU, 22)] + [(4.2, 3.2, 4.5), (4.2, 2.4, 0.9), (4.2, 0.2, -0.8), (4.2, -1.6, -0.5)]
    k.sweep([(p[0], p[1] - 24, p[2] - 13.0) for p in nine], 0.85, 10, mat="Brass", up=(1, 0, 0))
    k.lathe([(0, 0), (3.4, 0), (3.6, 0.8), (2.0, 1.6), (1.7, 3.6), (3.2, 5.0), (4.2, 7.0), (3.4, 9.0), (0, 9.8)], 30, M=T(2.4, 29, -13) @ RY(90), mat="Brass")
    for y1 in (-2.0, 2.0):
        k.ball((0.9, 1.7, 1.7), (2.75, y1, 9.5), 10, 6, mat="Eye")
    # Inside: an iron grip, a leather band for the arm, a coat hook with a list on it
    k.sweep(curve([(-2.6, 0, 9.5), (-8.2, 0, 8.4), (-9.4, 0, 5), (-9.4, 0, -5), (-8.2, 0, -8.4), (-2.6, 0, -9.5)], 30), 1.35, 14, mat="Steel")
    grip = Clay((-13, -3, -7), (-6, 3, 7), 0.3)
    grip.add(rod((-9.4, 0, 0), 2.0, 5.6)).push(lambda x, y, z: 0.22 * np.sin(z * 3.2 + np.arctan2(y, x + 9.4)))
    h.sculpt(grip, "Leather")
    h.fold(lambda u, v: (-2.8 - 8.8 * np.sin(u * math.pi) ** 0.7, -19.0 + 38 * u, -22 + (v - 0.5) * 6.0), 34, 6, "Leather", 0.7, 0.95)
    for z in (-40, 14):
        h.plank((3.4, 70, 9), T(-4.0, 0, z - 20 * (z > 0) * 0 - 2), "Wood", 1.3, 0.7, 0.3, 0.2, z + 60, 0.8, 0.8, along=1)
    h.plank((3.0, 78, 8), T(-4.4, 0, -13) @ RX(33), "Wood", 1.3, 0.7, 0.3, 0.2, 9, 0.8, 0.75, along=1)
    return h


def SM_WennaKnocker():
    """The knocker off that door, on the stump of a banister: it still says that somebody is at home."""
    h = Thing("SM_WennaKnocker", "Brass")
    k = h.k
    k.lathe([(0, -30), (2.6, -29.6), (3.4, -27.6), (2.4, -25.6), (1.7, -24.6), (1.75, -10), (1.9, 0), (2.4, 4), (3.3, 6.4), (3.3, 8.6), (2.2, 10.4), (2.6, 13), (3.4, 15), (3.0, 17)], 32, mat="Wood")
    grip_wrap(h, -22, -5, 1.75)
    k.lathe([(3.0, 14.6), (4.6, 15.4), (5.0, 17.4), (4.2, 19.6), (3.0, 20.6), (3.4, 22.4), (0, 23)], 36)
    for i in range(5):                                        # leaves round the socket
        a = TAU * i / 5
        k.sweep(curve([(3.4 * math.cos(a), 3.4 * math.sin(a), 19), (5.6 * math.cos(a), 5.6 * math.sin(a), 21.6), (6.2 * math.cos(a), 6.2 * math.sin(a), 24.6)], 12), [1.0, 1.5, 0.3], 10, flat=0.45)
    ring = Clay((-7, -15, 16), (15, 15, 50), 0.36)           # the great ring, thicker towards the ball that strikes
    ang = np.linspace(0, TAU, 60)
    ring.add(path([(0, 9.6 * math.sin(a), 33.0 + 9.6 * math.cos(a)) for a in ang], [2.1 + 0.9 * (0.5 + 0.5 * math.cos(a)) for a in ang]))
    ring.push(lambda x, y, z: 0.35 * np.sin(np.arctan2(y, z - 33) * 22 + x * 1.3) * K.step01(41, 34, z))
    ring.add(egg((0, 0, 44.0), (5.6, 5.6, 5.0)), 1.4).add(hoop((0, 0, 39.6), 3.0, 1.1), 0.6)
    ring.add(egg((0, 0, 22.8), (4.2, 5.2, 2.8)), 1.2)
    for s in (-1, 1):                                        # flats worn by twenty years of callers
        ring.cut(block((s * 8.0, 0, 44.4), (3.1, 9, 7), None, 0.6), 0.5)
    h.sculpt(ring, "Brass", 1.0, 0.0, 1.0)
    h.k.box((1.0, 1.0, 5.0), (0, 0, 40.5), c=0.2, mat="Steel")
    return h


def SM_IsoltHarpoon():
    """Two metres of ash with a cork float and a head that turns in the wound. Point at +Z, the hand at the origin."""
    h = Thing("SM_IsoltHarpoon", "Wood")
    k = h.k
    z = np.linspace(-88, 62, 60)
    h.tube(np.stack([0.35 * np.sin(z * 0.05), 0.3 * np.cos(z * 0.043), z], 1), [1.2, 1.55, 1.6, 1.5, 1.35], 18, "Wood", 0.05, 6.0, shade=1.0)
    grip_wrap(h, -11, 11, 1.6)
    k.lathe([(0, -92), (1.0, -91.6), (1.8, -89), (1.9, -84), (1.5, -82)], 24, mat="Steel")
    k.torus(2.3, 0.5, (0, 0, 0), 26, 9, M=T(0, 0, -93.6) @ RX(90), mat="Steel")
    k.lathe([(1.5, 47), (2.2, 48), (2.3, 60), (1.7, 66), (1.25, 72), (1.0, 96), (0.9, 98)], 24, mat="Steel")
    for z0 in (49.5, 57.5):
        k.torus(2.25, 0.42, (0, 0, z0), 28, 8, mat="Brass")
    # The head: a leaf with one long barb each side
    head = Clay((-6, -3, 88), (6, 3, 126), 0.24)
    head.add(cone((0, 0, 92), (0, 0, 122), 1.5, 0.15, ((0, 1, 0), 0.75))).add(cone((0, 0, 104), (0, 0, 123.5), 2.7, 0.12, ((0, 1, 0), 0.28)), 0.6)
    for s in (-1, 1):
        head.add(path([(s * 1.0, 0, 111), (s * 3.6, 0, 101.5), (s * 4.6, 0, 96)], [1.3, 0.9, 0.12]), 0.6)
    h.sculpt(head, "Steel", 1.0, 0.0, 1.0)
    cork = Clay((-6, -6, 24), (6, 6, 42), 0.32)
    cork.add(turned([(2.2, -7), (3.9, -5.4), (4.6, 0), (3.9, 5.4), (2.2, 7)], (0, 0, 33))).push(lambda x, y, z: 0.28 * K.noise(x, y, z, 1.8, 3) + 0.2 * K.noise(x, y, z, 4, 6))
    cork.cut(hoop((0, 0, 33), 4.8, 0.55), 0.2)
    h.sculpt(cork, "Cork", 1.0, 0.0, 1.0)
    # Line from the head down the shaft, made fast at the cork, a short end hanging
    h.rope([(0.9, 0.9, 95), (1.6, 1.2, 80), (2.6, 0.8, 66), (2.3, 1.2, 50), (2.4, 0.6, 42), (4.6, 0.4, 36), (4.9, 0, 33)], 0.5, "Linen", 8, 5.0)
    for i in range(6):
        k.torus(1.85, 0.42, (0, 0, 42.4 + 0.75 * i), 22, 7, mat="Linen")
        k.torus(1.55, 0.38, (0, 0, -78 + 0.7 * i), 22, 7, mat="Linen")
    h.fold(lambda u, v: (2.0 + 5.0 * u + 0.5 * np.sin(v * 5), 1.2 * np.sin(u * 7), 27.0 - 11 * u + (v - 0.5) * (2.6 + 2.0 * u) * np.sign(1)), 24, 10, "Ribbon", 0.35, 0.95, -1.0, lambda u, v: GIVEN(sm(0.44, 0.56, 0.5 + 0.5 * np.sin(u * 24))))
    k.torus(1.75, 0.6, (0, 0, 26.6), 22, 8, mat="Linen")
    return h


def SM_CorvinPole():
    """A lamplighter's pole used the other way round: the snuffer is worn bright, the lamp hardly burns."""
    h = Thing("SM_CorvinPole", "Wood")
    k = h.k
    z = np.linspace(-92, 66, 64)
    h.tube(np.stack([0.6 * np.sin(z * 0.045), 0.5 * np.cos(z * 0.036), z], 1), [1.7, 1.6, 1.75, 1.5, 1.4], 18, "Wood", 0.07, 7.0, shade=1.0)
    k.lathe([(0, -97), (1.6, -96.6), (2.4, -93), (2.3, -87), (1.7, -85)], 26, mat="Steel")
    grip_wrap(h, -12, 14, 1.75, "Linen")
    for z0, r in ((-40, 2.3), (42, 2.2), (64, 2.4)):
        k.lathe([(r * 0.7, -2.0), (r, -1.4), (r * 1.1, 0), (r, 1.4), (r * 0.7, 2.0)], 28, (0, 0, z0), mat="Brass")
    # A swan's neck of brass ahead, with the lamp
    neck = [tuple(q) for q in curve([(0, 0, 62), (0, 0, 74), (3, 0, 86), (12, 0, 91.5), (21, 0, 87), (22.5, 0, 80)], 44)]
    k.sweep(neck, [1.7, 1.5, 1.3, 1.1, 0.9], 16, mat="Brass")
    for t in (14, 24, 33):
        k.ball(3.6 - 0.02 * t, neck[t], 16, 10, mat="Brass")
    L = T(22.5, 0, 80)
    k.torus(1.6, 0.4, (0, 0, 0), 22, 8, M=L @ T(0, 0, -1.2) @ RX(90), mat="Brass")
    k.lathe([(0, -2.6), (1.4, -2.8), (2.2, -4.2), (5.6, -6.6), (6.0, -7.6), (5.0, -8.2), (0, -8.2)], 6, M=L, mat="Brass", ang=20)
    k.lathe([(5.2, -20.4), (6.0, -21), (6.0, -22.2), (4.0, -23.4), (1.2, -24.2), (0.8, -26), (0, -26.2)], 6, M=L, mat="Brass", ang=20)
    for i in range(6):
        a = TAU * i / 6
        k.sweep([(4.9 * math.cos(a), 4.9 * math.sin(a), -8), (5.4 * math.cos(a), 5.4 * math.sin(a), -20.8)], 0.42, 8, M=L, mat="Brass")
    k.lathe([(0, -20.6), (1.7, -20.6), (1.6, -15.2), (0, -15.0)], 20, M=L, mat="Bone")
    e = Clay((20, -3, 63), (25, 3, 73), 0.24)
    e.add(egg((22.5, 0, 67.2), (1.5, 1.5, 2.0))).add(cone((22.5, 0, 67.6), (22.5, 0, 71.2), 1.2, 0.2), 0.6)
    h.sculpt(e, "Amber", 0.62, 0.0, GIVEN(0.0), tris=600)
    # Behind, on a short arm, the snuffer, and a wick trimmer's hook over it
    k.sweep(curve([(0, 0, 60), (-6, 0, 63), (-12, 0, 70), (-13, 0, 75)], 26), [1.2, 1.1, 0.9], 14, mat="Brass")
    k.lathe([(5.0, 0), (4.5, 0.6), (3.2, 4.8), (1.6, 9.6), (1.0, 11.0), (1.5, 12.2), (0, 13.4)], 34, M=T(-13, 0, 74), mat="Steel")
    k.lathe([(4.6, 0), (2.8, 5), (0, 9)], 30, M=T(-13, 0, 74), mat="Eye")
    k.sweep(curve([(0, 0, 66), (-1.4, 0, 80), (-2.2, 0, 90), (2.4, 0, 97), (6.4, 0, 94)], 30), [1.0, 0.9, 0.8, 0.25], 12, mat="Steel")
    # The ribbon, and his mug on a hook
    for s in (0, 1):
        h.fold(lambda u, v, s=s: (1.9 + 2.2 * u * (1 + s) + 0.3 * np.sin(v * 6), (v - 0.5) * (2.4 + 1.8 * u) + (s - 0.5) * 3.0 * u, 40.5 - (15 + 5 * s) * u), 26, 10, "Ribbon", 0.4, 0.95, -1.0,
               lambda u, v: GIVEN(sm(0.44, 0.56, 0.5 + 0.5 * np.sin(u * 26))))
    k.torus(2.2, 0.8, (0, 0, 40.4), 26, 9, mat="Linen")
    k.sweep(curve([(-1.4, 0, 30), (-4.0, 0, 29), (-4.6, 0, 27.2), (-3.4, 0, 26.2)], 16), 0.4, 8, mat="Steel")
    k.lathe([(0, -9.6), (3.0, -9.6), (3.3, -9), (3.3, -2.6), (3.6, -2.2), (3.2, -2.0), (3.0, -2.8), (3.0, -8.8), (0, -8.9)], 30, M=T(-7.4, 0, 30.6) @ RY(14), mat="Shell")
    k.sweep(curve([(3.2, 0, -3.4), (5.4, 0, -3.6), (5.6, 0, -7.0), (3.2, 0, -7.8)], 18), 0.5, 9, M=T(-7.4, 0, 30.6) @ RY(14), mat="Shell")
    return h


# ---------------------------------------------------------------- How the parts hang together (Unreal: x ahead, y right, z up; pitch, yaw, roll)

def biscuit():
    j = [("Body", None, (0, 0, 38), (0, 0, 0), "SM_BiscuitChest", False), ("Spine1", "Body", (-6, 0, 1), (0, 0, 0), "SM_BiscuitHaunch", False),
         ("Neck", "Body", (20, 0, 8), (40, 0, 0), "SM_BiscuitNeck", False), ("Head", "Neck", (12.5, 0, 1), (-38, 0, 0), "SM_BiscuitHead", False),
         ("Jaw", "Head", (9.5, 0, -1.6), (-9, 0, 0), "SM_BiscuitJaw", False),
         ("EarL", "Head", (1.0, -6.4, 9.6), (0, 0, 0), "SM_BiscuitEarWhite", False), ("EarR", "Head", (1.0, 6.4, 10.2), (0, 0, 0), "SM_BiscuitEarBrown", False)]
    for i in range(4):
        front, right = i < 2, -1 if i in (0, 3) else 1
        j.append((f"Leg{i + 1}", "Body" if front else "Spine1", (14, 8.2 * right, -4) if front else (-16, 7.6 * right, -1), (-22 if front else 28, 0, 0), "SM_BiscuitArm" if front else "SM_BiscuitThigh", right < 0))
        j.append((f"Knee{i + 1}", f"Leg{i + 1}", (0, 0, -16 if front else -18), (28 if front else -42, 0, 0), "SM_BiscuitFore" if front else "SM_BiscuitShank", right < 0))
    j.append(("Tail1", "Spine1", (-28, 0, 6), (0, 0, 0), "SM_BiscuitTail", False))
    return j


def nan():
    j = [("Body", None, (0, 0, 40), (0, 0, 0), "SM_NanShell", False), ("Cask", "Body", (0, 0, 0), (0, 0, 0), "SM_NanCask", False),
         ("Lamp", "Cask", tuple(NAN_LAMP), (0, 0, 0), "SM_NanLamp", False)]
    for right in (-1, 1):
        n = "R" if right > 0 else "L"
        j.append(("Eye" + n, "Body", (39, 12.5 * right, 12), (-8, 8 * right, 10 * right), "SM_NanEye", right < 0))
        j.append(("Arm" + n, "Body", (28, 32 * right, -5), (6, 34 * right, 0), "SM_NanArm", right < 0))
        j.append(("Claw" + n, "Arm" + n, (29, 0, 0), (2, -64 * right, (-42 if right > 0 else -30) * right), "SM_NanClaw" if right > 0 else "SM_NanHand", right < 0))
        j.append(("Pincer" + n, "Claw" + n, (24, 0, 13) if right > 0 else (15.5, 0, 7), (10, 0, 0), "SM_NanPincer" if right > 0 else "SM_NanThumb", right < 0))
    for i in range(6):
        pair = i // 2
        right = -1 if (i % 2 == 0) == (pair % 2 == 0) else 1
        fore = 1 - pair
        j.append((f"Leg{i + 1}", "Body", (20 * fore - 4, 30 * right, -8), (0, -28 * fore * right, -108 * right), "SM_NanThigh", right < 0))
        j.append((f"Knee{i + 1}", f"Leg{i + 1}", (0, 0, -29), (0, 0, 94 * right), "SM_NanShin", right < 0))
    return j


RIGS = {"Biscuit": biscuit, "Nan": nan}
MAKERS = {f.__name__: f for f in (SM_BiscuitChest, SM_BiscuitHaunch, SM_BiscuitNeck, SM_BiscuitHead, SM_BiscuitJaw, SM_BiscuitEarWhite, SM_BiscuitEarBrown, SM_BiscuitArm, SM_BiscuitFore, SM_BiscuitThigh,
                                  SM_BiscuitShank, SM_BiscuitTail, SM_NanShell, SM_NanCask, SM_NanLamp, SM_NanEye, SM_NanArm, SM_NanClaw, SM_NanPincer, SM_NanHand, SM_NanThumb, SM_NanThigh, SM_NanShin,
                                  SM_WennaDoor, SM_WennaKnocker, SM_IsoltHarpoon, SM_CorvinPole)}
# triangles of the light version, size of its normal sheet (the paint sheet is half as large)
LIGHT = dict(SM_BiscuitChest=(1500, 512), SM_BiscuitHaunch=(1100, 512), SM_BiscuitNeck=(1500, 512), SM_BiscuitHead=(2100, 1024), SM_BiscuitJaw=(420, 256), SM_BiscuitEarWhite=(380, 256), SM_BiscuitEarBrown=(380, 256),
             SM_BiscuitArm=(330, 256), SM_BiscuitFore=(520, 256), SM_BiscuitThigh=(360, 256), SM_BiscuitShank=(540, 256), SM_BiscuitTail=(640, 256),
             SM_NanShell=(2200, 1024), SM_NanCask=(3400, 1024), SM_NanLamp=(1100, 512), SM_NanEye=(220, 256), SM_NanArm=(300, 256), SM_NanClaw=(900, 512), SM_NanPincer=(300, 256), SM_NanHand=(420, 256), SM_NanThumb=(200, 256),
             SM_NanThigh=(170, 256), SM_NanShin=(170, 256), SM_WennaDoor=(5200, 1024), SM_WennaKnocker=(1500, 512), SM_IsoltHarpoon=(1800, 512), SM_CorvinPole=(2800, 512))
GRIPS = dict(SM_WennaDoor=dict(hand="left", shift=[9.4, 0, 0]), SM_WennaKnocker=dict(hand="right", shift=[0, 0, 13], tip=[0, 0, 44]), SM_IsoltHarpoon=dict(hand="right", shift=[0, 0, 0], tip=[0, 0, 123]),
             SM_CorvinPole=dict(hand="right", shift=[0, 0, 0], tip=[22.5, 0, 64]))


def assemble(who, shapes, at=(0, 0, 0), turn=0.0):
    """Copies of the parts in their rest places."""
    r = KA.Rig()
    where = T(*at) @ RZ(turn)
    out = []
    for name, above, place, rest, mesh, left in RIGS[who]():
        r.joint(name, above, place, rest)
        o = bpy.data.objects.new(mesh, shapes[mesh].data)
        for a, b in zip(o.material_slots, shapes[mesh].material_slots):
            if b.link == "OBJECT":
                a.link, a.material = "OBJECT", b.material
        bpy.context.scene.collection.objects.link(o)
        o.matrix_world = where @ r.joints[name] @ SC(1, -1 if left else 1, 1)
        out.append(o)
    bpy.context.view_layer.update()
    return out


def bounds_of(objs):
    pts = np.concatenate([(np.array(o.matrix_world) @ np.concatenate([H.read_mesh(o.data)[0], np.ones((len(o.data.vertices), 1))], 1).T).T[:, :3] for o in objs])
    return pts.min(0), pts.max(0)


def looks_of(objs, folder, label, lamp=()):
    ground = bpy.data.meshes.new("floor")
    H.fill_mesh(ground, [(-600, -600, 0), (600, -600, 0), (600, 600, 0), (-600, 600, 0)], [np.array([[0, 1, 2, 3]])])
    ground.materials.append(H.preview("Slate"))
    g = bpy.data.objects.new("floor", ground)
    bpy.context.scene.collection.objects.link(g)
    lo, hi = bounds_of(objs)
    span = 1.12 * float(max(hi - lo))
    for view, yaw, pitch in (("front", 28, 12), ("game", 40, 52), ("back", 205, 24)):
        path_ = os.path.join(folder, "%s_%s.png" % (label, view))
        mid = Vector(tuple((lo + hi) / 2))
        g.hide_render = False
        shot_all(objs + [g], mid, path_, yaw, pitch, span, lamp)
    bpy.data.objects.remove(g)


def shot_all(objs, mid, path_, yaw, pitch, span, lamp=(), size=(560, 560), samples=24):
    H.clear_extras()
    scene = bpy.context.scene
    kc.setup_render(size[0], size[1], samples)
    scene.cycles.use_denoising = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (0.27, 0.32, 0.37, 1)
    scene.world.node_tree.nodes["Background"].inputs[1].default_value = 1.0
    for o in scene.objects:
        o.hide_render = o not in objs
    _, right, up, away = kc.ortho_camera(yaw, pitch, span)
    scene.camera.location = Vector(mid) + away * 3000
    scene.camera.data.ortho_scale = span
    kc.add_sun(-(away * 0.55 + up * 1.0 - right * 1.1), 6.2, (1.0, 0.88, 0.70), 5)
    kc.add_sun(-(right * 1.2 + up * 0.35 + away * 0.2), 1.4, (0.45, 0.72, 1.0), 14)
    for at, power, colour in lamp:
        d = bpy.data.lights.new("Lamp", "POINT")
        d.energy, d.shadow_soft_size, d.color = power, 6, colour
        o = bpy.data.objects.new("Lamp", d)
        o.location = at
        scene.collection.objects.link(o)
    scene.render.filepath = path_
    bpy.ops.render.render(write_still=True)


def main():
    words = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ["all"]
    sets = dict(biscuit=[n for n in MAKERS if "Biscuit" in n], nan=[n for n in MAKERS if "Nan" in n], held=[n for n in MAKERS if n in GRIPS], all=list(MAKERS))
    names = []
    for w in words[0].split(","):
        names += sets.get(w, [w] if w in MAKERS else [])
    draft, looks = "draft" in words, next((w[5:] for w in words if w.startswith("look=")), "")
    since = float(next((w[6:] for w in words if w.startswith("since=")), 0))
    kc.reset_scene()
    began = time.time()
    rich, small = {}, {}
    for n in names:
        t0 = time.time()
        done = os.path.join(HOME, n + ".fbx")
        if not draft and since and os.path.isfile(done) and os.path.getmtime(done) > since:      # written by a run that was cut off
            if looks:
                rich[n], small[n] = fetch(n, False), fetch(n, True)
            continue
        busy = os.path.join(HOME, "Work", n + ".busy")        # several runs may share the list
        if since:
            if os.path.isfile(busy) and time.time() - os.path.getmtime(busy) < 900:
                continue
            open(busy, "w").close()
        try:
            h = MAKERS[n]()
            if draft:
                h.sharp = 50.0
                rich[n] = h.finish(8, clamp=False, reach=30.0)
                print("MESH %-20s %6d triangles %.0f s" % (n, len(rich[n].data.polygons), time.time() - t0), flush=True)
            else:
                print("sculpted", n, "%.0f s" % (time.time() - t0), flush=True)
                rich[n], small[n] = h.deliver(LIGHT[n][0], LIGHT[n][1], 20, 30.0, 1.2 if "Biscuit" in n else 1.0, 50.0)
        except Exception:
            print("Error in", n, traceback.format_exc()[-700:], flush=True)
            continue
        if since and os.path.isfile(busy):
            os.remove(busy)
        for o in (rich.get(n), small.get(n)):
            if o:
                o.hide_render = True
    if not draft:
        write_materials()
        kc.update_manifest(HOME, {"_rigs": {who: [dict(joint=j[0], above=j[1], at=list(map(float, j[2])), rest=list(j[3]), mesh=j[4], mirrored=j[5]) for j in RIGS[who]()] for who in RIGS}, "_grips": GRIPS}, MANIFEST)
    if looks:
        for label, shapes in (("rich", rich), ("light", small)):
            if not shapes:
                continue
            if label == "light":
                for n, o in shapes.items():
                    if o.material_slots[0].material.node_tree.nodes.find("Image Texture") < 0:
                        painted(o, n)
            for who in RIGS:
                if all(j[4] in shapes for j in RIGS[who]()):
                    objs = assemble(who, shapes)
                    lo, hi = bounds_of(objs)
                    print("BODY %s %s %d triangles low %s high %s" % (who, label, sum(len(o.data.polygons) for o in objs), np.round(lo, 1), np.round(hi, 1)), flush=True)
                    looks_of(objs, looks, who + "_" + label, [((64, 0, 88), 50000, (1.0, 0.62, 0.25))] if who == "Nan" else [])
                    for o in objs:
                        bpy.data.objects.remove(o)
            held = [n for n in names if n in GRIPS and n in shapes]
            for n in held:
                o = shapes[n]
                lo, hi = bounds_of([o])
                for view, yaw, pitch in (("front", 25, 8), ("back", 200, 8)):
                    shot_all([o], Vector(tuple((lo + hi) / 2)), os.path.join(looks, "%s_%s_%s.png" % (n, label, view)), yaw, pitch, 1.08 * float(max(hi - lo)), [], (480, 640))
    print("GLOAM animals and tools done in %.0f s" % (time.time() - began), flush=True)


if __name__ == "__main__":
    main()
