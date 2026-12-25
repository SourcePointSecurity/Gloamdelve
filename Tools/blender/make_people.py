"""Makes the skinned people of GLOAMDELVE: Art/Bodies/SK_*.fbx, and with "clips" our own acts, A_*.fbx.

  blender --background --factory-startup -t 8 --python-exit-code 7 --python Tools/blender/make_people.py -- SK_Wizard [look <folder>]
  ... -- poses [SK_Names]                   Art/Bodies/Work/poses.json for the art sheet, after the bodies
  ... -- props [picture.png] [SM_Names]     held things, hound and gull: Art/Export and manifest_people.json, or only a picture

Each figure is our own design on the engine's skeleton; see kit_people.py. "look" renders the rest pose to a folder.
"""
import os
import random
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit_people import *                                     # noqa: F401,F403
import kit_people as K
import kit_common as kc
import people3_props as P3
from people3_moves import moves3


def arr(*v):
    return np.array(v, F)


def side_of(s):
    return 1.0 if s == "l" else -1.0


# Skirt bones, from the waist down: z, radius, centre y, squash along y.
LONG = [(97, 17, -1.5, 0.80), (68, 22, -0.6, 0.86), (39, 27, 0.4, 0.92), (9, 31, 1.0, 0.94)]
SHORT = [(97, 17.5, -1.5, 0.80), (75, 21.5, -0.6, 0.86), (53, 25, 0.2, 0.92)]


def head_only(p, rig):
    return rig.skin(p, only=("head", "neck", "spine_05"))


def limbs(p, rig):
    return rig.skin(p, never=("index", "middle", "ring", "pinky", "thumb"))


def sleeve_weights(p, rig):
    """Cloth that hangs under the wrist follows its own bone."""
    w = rig.skin(p, never=("index", "middle", "ring", "pinky", "thumb", "hand"))
    t = np.zeros(len(p), F)
    out = {"sleeve_l_1": np.zeros(len(p), F), "sleeve_r_1": np.zeros(len(p), F)}
    for s in "lr":
        el, wr = rig.at["lowerarm_" + s], rig.at["hand_" + s]
        d = (wr - el) / np.linalg.norm(wr - el)
        along = (p - el) @ d / np.linalg.norm(wr - el)
        axis = el + np.outer(np.clip(along, 0, 1.2), wr - el)
        below = (axis - p)[:, 2]
        k = step01(0.35, 0.95, along) * step01(1.5, 9.0, below) * (p[:, 0] * side_of(s) > 0)
        out["sleeve_%s_1" % s] = k.astype(F)
        t = np.maximum(t, k)
    return blend_weights(w, {n: a / np.maximum(t, 1e-4) for n, a in out.items()}, t.astype(F))


def hide_sleeve(c, J):
    """An under-sleeve is only there at the cuff. Further up a bent elbow would push it through the sleeve above it."""
    s, x, y, z = c.axes()
    for side in "lr":
        e, w = J["lowerarm_" + side], J["hand_" + side]
        d = w - e
        t = ((x - e[0]) * d[0] + (y - e[1]) * d[1] + (z - e[2]) * d[2]) / float(d @ d)
        c.f = np.where((x * side_of(side) > 25) & (z > 78) & (t < 0.62), c.FAR, c.f).astype(F)


def add_lantern(fig, rig, at, bone, s=1.0):
    """A caged lamp that hangs from the belt. at is the top of its ring."""
    x, y, z = at
    c = Clay((x - 8 * s, y - 8 * s, z - 24 * s), (x + 8 * s, y + 8 * s, z + 3), 0.3)
    c.add(hoop((x, y, z - 1.6 * s), 1.5 * s, 0.35 * s, (90, 0, 0)))
    c.add(turned([(0.6 * s, -6.5 * s), (4.6 * s, -6.0 * s), (4.8 * s, -5.2 * s), (2.2 * s, -3.4 * s), (0.8 * s, -2.6 * s)], (x, y, z)))
    c.add(turned([(4.2 * s, -21.0 * s), (4.9 * s, -20.2 * s), (4.6 * s, -18.6 * s), (3.4 * s, -18.0 * s)], (x, y, z)))
    for i in range(6):
        a = math.tau * i / 6
        c.add(cone((x + math.cos(a) * 4.1 * s, y + math.sin(a) * 4.1 * s, z - 5.6 * s),
                   (x + math.cos(a) * 4.1 * s, y + math.sin(a) * 4.1 * s, z - 19.0 * s), 0.38 * s))
    c.add(hoop((x, y, z - 12 * s), 4.1 * s, 0.34 * s))
    fig.piece("lantern", "Brass", c, 1700, patina(amount=0.4), rigid(bone))
    g = Clay((x - 5 * s, y - 5 * s, z - 20 * s), (x + 5 * s, y + 5 * s, z - 4 * s), 0.4)
    g.add(turned([(2.6 * s, -18.6 * s), (3.3 * s, -15 * s), (3.3 * s, -9 * s), (2.4 * s, -6 * s)], (x, y, z)))
    fig.piece("flame", "Amber", g, 300, dye((1.0, 0.50, 0.14), spots=0.3, scale=4), rigid(bone))


def belt(J, z, r, wide=1.0, thick=1.0, squash=0.76, y=-1.6):
    c = Clay((-r - 6, -r - 6, z - 8), (r + 6, r + 6, z + 8), 0.45)
    c.add(hoop((0, y, z), r, 1.0 * thick, (4, 0, 0), squash, 2.6 * wide))
    return c


# ---------------------------------------------------------------- The Wizard

def wizard():
    """A keeper of lamps: long layered robe, shoulder mantle, deep hood, short grey beard, lantern at the hip."""
    rig = Rig()
    J = rig.at
    fig = Figure("SK_Wizard", rig)
    ring_chains(rig, "robe", 8, LONG)
    for s in "lr":
        w, e = J["hand_" + s], J["lowerarm_" + s]
        rig.chain("sleeve_" + s, "lowerarm_" + s, [mix(e, w, 0.92) + arr(0, 0, -2), mix(e, w, 0.92) + arr(0, 0, -15)])
    rig.chain("hood", "head", [(0, 9, 176), (0, 17, 171), (0, 21, 162)])
    rig.chain("lantern", "pelvis", [(17.5, -9.5, 98), (18.5, -11.5, 76)])
    rig.chain("sash", "pelvis", [(-9.0, -14.5, 98), (-10.5, -19, 76), (-11.5, -23, 52)])
    WINE, INK, GOLD = (0.125, 0.024, 0.026), (0.026, 0.044, 0.056), (0.40, 0.235, 0.065)

    base = torso(J, 0.97)

    # Head and hands
    face = Face(J, age=0.55)
    fig.piece("face", "Skin", face.clay, 6500, face.paint((0.50, 0.31, 0.22), (0.30, 0.28, 0.26), (0.20, 0.30, 0.34), 0.5), head_only, small=2.2)
    beard = Clay((-9, -19, 147), (9, 2, 170), 0.3)

    def strands(x, y, z):
        return 0.30 * np.sin(x * 4.2 + 1.2 * noise(x, y, z, 4)) * step01(168, 162, z) + 0.35 * noise(x * 2, y, z * 0.5, 2.2, 3)
    beard.add(egg((0, -8.6, 160.6), (4.6, 3.6, 3.6))).add(cone((0, -10.2, 159), (0.4, -12.2, 151.5), 3.0, 0.9), 2)
    for k in (1, -1):
        beard.add(cone((5.9 * k, -2.6, 166.5), (4.2 * k, -7.4, 161.2), 1.0, 2.0), 1.5)
        beard.add(cone((0.4 * k, -11.7, 164.35), (3.1 * k, -9.9, 162.2), 0.75, 0.45), 0.5)
    beard.cut(egg((0, -11.8, 162.75), (2.2, 2.2, 0.62)), 0.4)
    beard.push(strands)
    fig.piece("beard", "Fur", beard, 1800, dye((0.30, 0.28, 0.255), 1.6, 0.4, 0.25, 2.0), head_only, small=1.6)
    for s in "lr":
        fig.piece("hand_" + s, "Skin", hand(J, s), 2300, dye((0.47, 0.28, 0.20), 1.15, 0.7, 0.10, 3), lambda p, r: r.skin(p), small=1.5)

    # Boots
    for s in "lr":
        fig.piece("boot_" + s, "Leather", foot(J, s, 1.05), 900, dye((0.055, 0.035, 0.026), 1.8, 0.5, 0.2, 8), limbs)

    # Under-robe: dark, close to the body, with a full skirt
    under = Clay((-62, -45, 4), (62, 45, 160), 0.62)
    b = torso(J, 0.97, h=0.62)
    s0, x, y, z = under.axes((-62, -42, 88), (62, 36, 158))
    pts_fold = lambda x, y, z: 0.5 * noise(x, y, z * 0.4, 7, 2)
    trunk = Clay((-62, -45, 4), (62, 45, 160), 0.62)
    trunk.f[:] = resample(b, trunk)
    trunk.grow(1.0).push(pts_fold)
    hide_sleeve(trunk, J)
    trunk.both(lambda x, y, z: 93 - z)
    skirt = flare([(6, 25.0), (30, 23.0), (62, 19.2), (88, 16.6), (98, 15.0)], (10, 0.45, 9), 2.0)
    under.add(skirt)
    under.shell(1.0)
    under.both(lambda x, y, z: 7.5 + 0.8 * np.sin(np.arctan2(x, y) * 7) - z)
    under.merge(trunk, 3)
    fig.piece("under", "Cloth", under, 9000, dye(INK, 1.7, 0.5, 0.25, 10, dirt=(26, (0.075, 0.062, 0.045), 0.8)),
              lambda p, r: robe_weights(p, r, LONG))

    # Shoulder mantle
    mantle = Clay((-40, -30, 112), (40, 30, 162), 0.55)
    lift = Clay((-40, -30, 112), (40, 30, 162), 0.55)
    for s in "lr":
        k = side_of(s)
        a, e = J["upperarm_" + s], J["lowerarm_" + s]
        lift.add(cone((0, 0.6, 150), a + arr(0.5 * k, 0, -0.5), 9.6, 9.0), 6)
        lift.add(cone(a, mix(a, e, 0.62), 9.4, 10.8), 6)
    lift.add(egg((0, -2.0, 132), (22, 17.5, 24)), 9)
    lift.add(cone((0, 1.4, 148), (0, 1.2, 156), 9.5, 8.6), 5)
    lift.push(lambda x, y, z: 1.0 * np.sin(np.arctan2(x, -y) * 11 + 2 * noise(x, y, z, 14, 3)) * step01(150, 126, z) * step01(4, 14, np.sqrt(x * x + y * y)))
    SOLID = lift.copy()
    for s in "lr":
        SOLID.add(cone(J["upperarm_" + s], J["hand_" + s], 10.6, 13.0), 2)
    lift.shell(1.3)
    low = lambda x, y, z: 124.5 - 0.10 * np.abs(x) + 5.5 * step01(12, 0, np.abs(x)) * np.sign(y) * 0.6 + 0.8 * np.sin(np.arctan2(x, y) * 9)
    lift.both(lambda x, y, z: low(x, y, z) - z)
    mantle.f = lift.f

    # Over-robe: heavy wine cloth, open down the front, gold band along the edges
    over = Clay((-62, -45, 10), (62, 45, 160), 0.62)
    over.add(flare([(12, 32.0), (34, 28.8), (62, 24.0), (86, 19.8), (99, 17.2)], (8, 1.35, 11), 5.0))
    slit = lambda x, y, z: 2.2 + step01(98, 12, z) * 10.0
    top = Clay((-62, -45, 10), (62, 45, 160), 0.62)
    top.f[:] = resample(b, top)
    top.add(egg((0, -2.4, 113), (16.0, 11.6, 13)), 6)         # the robe hangs over the belt a little
    top.grow(2.2).push(lambda x, y, z: 0.9 * noise(x, y, z * 0.35, 8, 6) + 0.35 * np.sin(z * 0.55 + x * 0.3 + 3 * noise(x, y, z, 12, 4)))
    # Wide sleeves
    for s in "lr":
        k, e, w = side_of(s), J["lowerarm_" + s], J["hand_" + s]
        m = mix(e, w, 0.93)
        top.add(cone(mix(e, w, 0.02), m, 6.2, 8.6), 4)
        top.add(cone(mix(e, w, 0.55) + arr(0, 0, -3), m + arr(0, 0, -7.5), 5.2, 7.4), 5)
    top.push(lambda x, y, z: 0.55 * np.sin(np.abs(x) * 0.8 + z * 0.35 + 2.5 * noise(x, y, z, 10, 8)) * step01(26, 36, np.abs(x)))
    top.both(lambda x, y, z: 95 - z + 30 * step01(24, 27, np.abs(x)) * -1.0)
    over.merge(top, 3)
    tuck(over, SOLID, low, 1.9)
    over.shell(1.15)
    for s in "lr":                                           # open the cuffs
        e, w = J["lowerarm_" + s], J["hand_" + s]
        d = (w - e) / np.linalg.norm(w - e)
        q = mix(e, w, 0.97)
        over.f = np.where((over.axes()[1] * side_of(s) > 30) & (over.axes()[3] > 78), np.maximum(over.f, (over.axes()[1] - q[0]) * d[0] + (over.axes()[2] - q[1]) * d[1]
                          + (over.axes()[3] - q[2]) * d[2]), over.f).astype(F)
    over.both(lambda x, y, z: 12.5 + 1.0 * np.sin(np.arctan2(x, y) * 5 + 1) - z)
    over.both(lambda x, y, z: np.where((z < 101) & (y < 0), slit(x, y, z) - np.abs(x + 0.6 * np.sin(z * 0.09)), -9))

    def trim(c, x, y, z, n, bend):
        a = np.arctan2(x, y)
        hem = 12.5 + np.sin(a * 5 + 1)
        band = step01(6.4, 5.8, z - hem) * step01(0.8, 1.4, z - hem)
        front = step01(3.6, 3.2, np.abs(x + 0.6 * np.sin(z * 0.09)) - slit(x, y, z)) * (y < 0) * (z < 101)
        cuff = np.zeros(len(x), F)
        for s in "lr":
            e, w = J["lowerarm_" + s], J["hand_" + s]
            d = (w - e) / np.linalg.norm(w - e)
            al = (np.stack([x, y, z], 1) - mix(e, w, 0.97)) @ d
            cuff = np.maximum(cuff, step01(-3.8, -3.4, al) * (x * side_of(s) > 30) * (z > 78))
        t = np.maximum(np.maximum(band, front), cuff)
        knots = 0.75 + 0.25 * np.sin(a * 60) * np.sin(z * 2.2)
        return mix(c, np.array(GOLD, F)[None] * knots[:, None] * (1 + 0.5 * np.clip(bend, -1, 1))[:, None], t[:, None])
    fig.piece("over", "Cloth", over, 14000, dye(WINE, 1.7, 0.45, 0.22, 11, 3, (30, (0.07, 0.05, 0.04), 0.55), trim),
              lambda p, r: robe_weights(p, r, LONG, True))

    def edge(c, x, y, z, n, bend):
        q = z - low(x, y, z)
        t = step01(4.6, 4.2, q) * step01(0.9, 1.3, q)
        dots = 0.8 + 0.2 * np.sin(np.arctan2(x, y) * 70)
        return mix(c, np.array(GOLD, F)[None] * dots[:, None] * (1 + 0.5 * bend)[:, None], t[:, None])
    fig.piece("mantle", "Cloth", mantle, 6500, dye((0.115, 0.026, 0.027), 1.8, 0.45, 0.2, 9, 8, None, edge), mantle_weights)

    # Hood, up, with a drooping point
    hood = Clay((-17, -18, 146), (17, 28, 190), 0.45)
    hood.add(egg((0, 0.6, 171.5), (11.0, 12.8, 13.4)))
    hood.add(egg((0, 2.8, 158.5), (11.8, 11.2, 9.5)), 5)
    hood.add(path([(0, 7, 178), (0, 15, 174.5), (0, 20, 168), (0, 21.5, 161)], [8.5, 5.6, 3.4, 1.2]), 5)
    hood.push(lambda x, y, z: 0.6 * np.sin(y * 0.9 - z * 0.5 + 2.2 * noise(x, y, z, 9, 2)) * step01(-6, 4, y) + 0.35 * noise(x, y, z, 5, 7))
    hood.shell(1.2)
    hood.cut(egg((0, -13.5, 167.6), (7.4, 10.5, 10.6)), 1.0)
    hood.both(lambda x, y, z: 151 - z)

    def rim(c, x, y, z, n, bend):
        d = np.sqrt((x / 7.4) ** 2 + ((y + 13.5) / 10.5) ** 2 + ((z - 167.6) / 10.6) ** 2)
        return mix(c, np.array(GOLD, F)[None] * (1 + 0.4 * bend)[:, None], (step01(1.24, 1.19, d))[:, None])
    fig.piece("hood", "Cloth", hood, 5200, dye(WINE, 1.7, 0.4, 0.2, 8, 9, None, rim), hood_weights)

    # Belt, sash, pouches, lantern
    b1 = belt(J, 101, 19.3, 1.0, 1.2, 0.80, -1.9)
    fig.piece("belt", "Leather", b1, 1500, dye((0.10, 0.052, 0.026), 1.9, 0.5, 0.2, 5), limbs)
    m = Clay((-22, -28, 90), (24, 6, 112), 0.35)
    m.add(hoop((0, -18.3, 101), 3.3, 0.75, (86, 0, 0))).add(cone((0, -19.0, 98.4), (0, -19.0, 103.6), 0.45))
    for x0 in (-13.5, -9.5, 9.0, 13.0):
        m.add(egg((x0, -1.9 - math.sqrt(max(0, 1 - (x0 / 20.4) ** 2)) * 16.4, 101), (0.9, 0.9, 0.9)))
    fig.piece("buckle", "Brass", m, 1200, patina(), limbs)
    p1 = Clay((-26, -16, 84), (-10, 8, 104), 0.4)
    p1.add(block((-20.6, -5.5, 95.5), (2.7, 4.3, 5.0), (0, 0, 14), 1.8)).add(block((-22.2, -5.9, 98.4), (1.9, 4.5, 2.6), (0, 0, 14), 1.0), 0.4)
    fig.piece("pouch", "Leather", p1, 700, dye((0.16, 0.085, 0.04), 1.8, 0.5, 0.2, 4), rigid("pelvis"))
    sash = Clay((-20, -32, 46), (0, -8, 104), 0.45)
    sash.add(path([(-8.6, -18.2, 101), (-9.6, -20.6, 88), (-10.4, -23.6, 66), (-11.5, -27.4, 50)], [2.4, 2.8, 3.4, 3.8]))
    sash.both(lambda x, y, z: np.abs(y - np.interp(z, (50, 66, 88, 101), (-27.4, -23.6, -20.6, -18.2)) - 0.5 * np.sin(x * 1.9)) - 0.55)
    sash.both(lambda x, y, z: 50.5 + 0.7 * np.abs((x * 2) % 2 - 1) - z)

    def sash_w(p, r):
        t = step01(98, 90, p[:, 2])
        q = step01(82, 70, p[:, 2])
        return {"pelvis": 1 - t, "sash_1": t * (1 - q), "sash_2": t * q}

    def stripes(c, x, y, z, n, bend):
        return mix(c, np.array((0.045, 0.16, 0.16), F)[None], (step01(0.2, 0.5, np.sin(z * 0.55)) * step01(72, 68, z))[:, None])
    fig.piece("sash", "Cloth", sash, 900, dye(GOLD, 1.5, 0.5, 0.2, 6, 3, None, stripes), sash_w)
    add_lantern(fig, rig, (19.0, -12.6, 97), "lantern_1", 1.05)
    return fig


def cloth(base, grow, fold=0.5, seed=1.0, h=0.62, lo=(-62, -45, 0), hi=(62, 45, 160), shapes=(), k=5.0, crease=0.4):
    """A garment: the body grown by some centimetres, with soft folds and creases that gather at the joints."""
    c = Clay(lo, hi, h)
    c.f[:] = resample(base, c)
    for q in shapes:
        c.add(q, k)
    c.grow(grow)
    c.push(lambda x, y, z: fold * noise(x, y, z * 0.45, 7.5, seed) + crease * np.sin(z * 0.75 + np.abs(x) * 0.5 + 3.2 * noise(x, y, z, 11, seed + 2)))
    return c


def bolts(c, points, r=0.9, k=0.0):
    for q in points:
        c.add(egg(q, (r, r, r)), k)
    return c


def around(n, r, at, oval=1.0, rot=None, spin=0.0):
    R = K._turn(rot)
    out = []
    for i in range(n):
        a = math.tau * (i + spin) / n
        q = np.array([math.cos(a) * r, math.sin(a) * r * oval, 0], F)
        out.append((R @ q if R is not None else q) + np.array(at, F))
    return out


# ---------------------------------------------------------------- The Bellwarden

def bellwarden():
    """A keeper of drowned bells: open diving helm, brass corselet, one shoulder under half a bell, lead belt, air bells on the back."""
    rig = Rig()
    J = rig.at
    fig = Figure("SK_Bellwarden", rig)
    ring_chains(rig, "robe", 8, SHORT)
    rig.chain("lantern", "pelvis", [(-21.5, -8.0, 96), (-23.5, -9.5, 74)])
    CANVAS, HIDE = (0.040, 0.058, 0.085), (0.115, 0.058, 0.028)
    body = torso(J, 1.17, 1.06, belly=2.0)

    face = Face(J, age=0.25, wide=1.06)
    fig.piece("face", "Skin", face.clay, 6000, face.paint((0.43, 0.24, 0.16), (0.12, 0.045, 0.02), (0.16, 0.22, 0.14), 0.75), head_only, small=2.2)
    beard = Clay((-10, -19, 148), (10, 2, 170), 0.3)
    beard.add(egg((0, -7.6, 160.2), (5.6, 4.6, 4.2)))
    for k in (1, -1):
        beard.add(cone((6.3 * k, -2.4, 167), (4.6 * k, -7.2, 160.5), 1.0, 2.4), 1.5)
        beard.add(cone((0.4 * k, -11.8, 164.4), (4.4 * k, -9.6, 161.4), 0.95, 0.6), 0.6)
    beard.cut(egg((0, -12.2, 162.6), (2.1, 2.2, 0.6)), 0.4)
    beard.push(lambda x, y, z: 0.32 * np.sin(x * 3.4 + 2.0 * noise(x, y, z, 4)) * step01(168, 162, z) + 0.4 * noise(x * 2, y, z * 0.6, 2.4, 3))
    fig.piece("beard", "Fur", beard, 1700, dye((0.17, 0.058, 0.022), 1.7, 0.4, 0.25, 2.0), head_only, small=1.5)

    # Canvas suit
    suit = cloth(body, 1.3, 0.9, 3.0, crease=0.75)
    suit.both(lambda x, y, z: 17 - z)
    chest = Clay((-36, -28, 118), (36, 28, 166), 0.6)        # nothing may poke out of the corselet
    chest.add(egg((0, -1.0, 137), (23.0, 17.6, 16)))
    tuck(suit, chest, lambda x, y, z: 129 + 5 * step01(10, 24, np.abs(x)), 1.9)
    hips = Clay((-45, -45, 40), (45, 45, 110), 0.7)
    hips.add(flare([(50, 26.0), (74, 23.0), (92, 20.2), (101, 18.8)], (4, 0.35, 9), 1.0))
    tuck(suit, hips, lambda x, y, z: 56 + 100 * (z > 97), 2.6)
    for s in "lr":
        slim = Clay((-62, -45, 80), (62, 45, 160), 0.8)
        slim.add(cone(J["lowerarm_" + s], J["hand_" + s], 7.6, 7.0))
        e, w = J["lowerarm_" + s], J["hand_" + s]
        c = resample(slim, suit)
        q = suit.axes()
        along = ((q[1] - e[0]) * (w - e)[0] + (q[2] - e[1]) * (w - e)[1] + (q[3] - e[2]) * (w - e)[2]) / float((w - e) @ (w - e))
        suit.f = np.maximum(suit.f, np.where((along > 0.16) & (along < 1.1) & (c < 8), c + 2.4, -9)).astype(F)
    patch = lambda c, x, y, z, n, b: c * (1 - 0.45 * np.maximum(seams(x - 13 * np.sign(x), 200, 0.22), 0) * (z < 95))[:, None]
    fig.piece("suit", "Cloth", suit, 9500, dye(CANVAS, 1.8, 0.45, 0.25, 9, 2, (24, (0.07, 0.062, 0.045), 0.7), patch), limbs)

    # Boots with brass caps, gloves, vambraces, knees
    for s in "lr":
        k = side_of(s)
        fig.piece("boot_" + s, "Leather", foot(J, s, 1.24), 1100, dye((0.070, 0.040, 0.024), 1.9, 0.45, 0.2, 7), limbs)
        b = J["ball_" + s]
        cap = foot(J, s, 1.32)
        cap.both(lambda x, y, z: np.maximum(y - b[1] + 2.0 + z * 0.25, 1.2 - z))
        a = J["foot_" + s]
        cap.add(hoop((a[0], a[1] + 0.6, 19), 7.4, 0.8, None, 1.05, 2.2))
        fig.piece("cap_" + s, "Brass", cap, 900, patina(), limbs)
        fig.piece("hand_" + s, "Leather", hand(J, s, 1.32), 2000, dye((0.095, 0.050, 0.026), 1.8, 0.5, 0.2, 4), lambda p, r: r.skin(p), small=1.2)
        e, w = J["lowerarm_" + s], J["hand_" + s]
        d = Vector(w - e)
        rot = Vector((0, 0, 1)).rotation_difference(d).to_matrix()
        L = d.length
        v = Clay(np.minimum(e, w) - 12, np.maximum(e, w) + 12, 0.4)
        v.add(turned([(6.9, L * 0.16), (7.6, L * 0.24), (6.3, L * 0.55), (5.4, L * 0.80), (6.6, L * 0.93)], e, rot))
        v.shell(1.1)
        for t, r in ((0.24, 7.5), (0.55, 6.4), (0.88, 6.0)):
            v.add(hoop(e + (w - e) * t, r, 0.6, rot), 0.4)
        bolts(v, around(7, 7.6, e + (w - e) * 0.31, 1, rot), 0.6)
        fig.piece("vambrace_" + s, "Brass", v, 1700, patina(), lambda p, r, s=s: r.skin(p, only=("lowerarm_twist_01_" + s, "lowerarm_twist_02_" + s, "lowerarm_" + s)))
        kn = J["calf_" + s]
        g = Clay(kn - 12, kn + 12, 0.4)
        g.add(egg(kn + arr(0.6 * k, -4.4, 1), (6.4, 4.6, 7.4))).shell(1.2)
        g.both(lambda x, y, z: y - kn[1] + 3.2)
        g.add(hoop(kn + arr(0.6 * k, -7.8, 1), 2.7, 0.55, (90, 0, 0)), 0.3)
        fig.piece("knee_" + s, "Brass", g, 700, patina(), lambda p, r, s=s: {"calf_" + s: np.full(len(p), 0.55, F), "thigh_twist_02_" + s: np.full(len(p), 0.45, F)})

    # Leather skirt in heavy panels
    kilt = Clay((-45, -45, 46), (45, 45, 104), 0.5)
    kilt.add(flare([(50, 26.0), (74, 23.0), (92, 20.2), (101, 18.8)], (4, 0.35, 9), 1.0))
    kilt.shell(1.5)

    def panel(x, y, z):
        a = np.arctan2(x, -y) / math.tau * 8
        return np.abs((a + 0.5) % 1 - 0.5)
    kilt.push(lambda x, y, z: -3.5 * step01(0.475, 0.5, panel(x, y, z) + 0 * z) * step01(92, 88, z))
    kilt.both(lambda x, y, z: 51 + 4.5 * (panel(x, y, z) * 2) ** 2 - z)

    def studs(c, x, y, z, n, b):
        q = panel(x, y, z)
        low = z - 51 - 4.5 * (q * 2) ** 2
        line = np.maximum(step01(2.6, 2.2, low), step01(0.405, 0.42, q)) * (z < 92)
        return mix(c, np.array((0.045, 0.028, 0.018), F)[None], (line * 0.85)[:, None])
    fig.piece("kilt", "Leather", kilt, 4200, dye(HIDE, 1.9, 0.45, 0.25, 8, 4, None, studs), lambda p, r: robe_weights(p, r, SHORT))

    # Lead belt
    lead = belt(J, 102, 20.4, 1.1, 1.2, 0.86, -1.6)
    fig.piece("belt", "Leather", lead, 1200, dye((0.05, 0.030, 0.02), 1.9, 0.5, 0.2, 5), limbs)
    w = Clay((-30, -28, 88), (30, 26, 114), 0.45)
    for i in range(10):
        a = math.tau * (i + 0.5) / 10
        w.add(block((math.sin(a) * 21.6, -1.6 - math.cos(a) * 18.6, 102), (3.3, 1.5, 4.1), (0, 0, math.degrees(a)), 0.7))
    fig.piece("lead", "Steel", w, 1700, dye((0.20, 0.21, 0.22), 1.5, 0.4, 0.2, 4), limbs)
    m = Clay((-8, -28, 92), (8, -14, 112), 0.35)
    m.add(turned([(5.2, -0.9), (5.6, 0), (4.4, 1.2), (3.0, 1.6), (0.8, 2.2)], (0, -21.0, 102), (90, 0, 0)))
    bolts(m, around(8, 4.6, (0, -21.8, 102), 1, (90, 0, 0)), 0.55)
    fig.piece("clasp", "Brass", m, 700, patina(), limbs)

    # Corselet
    cor = Clay((-36, -28, 118), (36, 28, 166), 0.5)
    cor.add(egg((0, -1.0, 137), (23.0, 17.6, 16)))
    cor.add(cone((0, 0.6, 146), (0, 0.4, 155), 16.5, 12.4), 5)
    for s in "lr":
        cor.add(cone((0, 0.6, 148), J["upperarm_" + s] + arr(-2.0 * side_of(s), 0, 1.5), 9.8, 8.4), 5)
    cor.shell(1.4)
    cor.cut(cone((0, 0.4, 150), (0, 0.4, 170), 11.4))
    cor.both(lambda x, y, z: 126 + 5 * step01(10, 24, np.abs(x)) - 3.5 * step01(12, 0, np.abs(x)) * (y < 0) - z)
    cor.add(hoop((0, 0.4, 155.5), 12.6, 1.25, None, 1.0, 1.4), 0.6)
    bolts(cor, around(12, 13.4, (0, 0.4, 154.4), 1, None, 0.5), 0.95)
    rim_z = lambda x, y: 126 + 5 * step01(10, 24, np.abs(x)) - 3.5 * step01(12, 0, np.abs(x)) * (y < 0)
    cor.push(lambda x, y, z: 0.7 * step01(3.4, 2.6, z - rim_z(x, y)))
    for i in range(-3, 4):
        x = i * 5.2
        yy = -1.0 - math.sqrt(max(0, 1 - (x / 23.0) ** 2 - ((131 - 137) / 16) ** 2)) * 17.6
        cor.add(egg((x, yy, 130.2 + 0.03 * x * x), (0.95, 0.95, 0.95)))
    cor.add(cone((0, -18.4, 126), (0, -17.0, 146), 0.8, 0.8), 1.0)
    for k in (1, -1):                                        # cast ripples on the breast
        cor.add(path([(2.5 * k, -18.2, 141), (9 * k, -16.8, 143), (15.5 * k, -12.6, 140), (18.5 * k, -9.6, 134)], [0.7, 0.8, 0.8, 0.5]), 0.7)

    def green(p, r):
        return r.skin(p, only=("spine_04", "spine_05", "clavicle"))
    fig.piece("corselet", "Brass", cor, 7000, patina(amount=0.85), green)

    # Helm
    helm = Clay((-22, -24, 152), (22, 22, 200), 0.42)
    helm.add(egg((0, -0.2, 171.5), (14.4, 14.6, 15.4)))
    helm.add(cone((0, 0.3, 156), (0, 0.3, 162), 11.4, 12.4), 2)
    helm.shell(1.3)
    helm.cut(rod((0, -14, 168.0), 9.3, 10, (90, 0, 0)))
    helm.add(hoop((0, -11.4, 168.0), 9.6, 1.3, (90, 0, 0), 1.0, 1.7), 0.5)
    bolts(helm, around(10, 9.9, (0, -13.7, 168.0), 1, (90, 0, 0), 0.5), 0.8)
    for k in (1, -1):
        helm.add(hoop((14.0 * k, -1.0, 172), 4.8, 1.0, (0, 90, 0), 1, 1.6), 0.5)
    helm.add(hoop((0, 0.3, 157.5), 12.2, 1.1, None, 1, 1.6), 0.5)
    helm.add(path([(0, -9.5, 184.2), (0, -4, 187.2), (0, 3, 187.6), (0, 9.8, 184.0), (0, 13.6, 177), (0, 14.6, 168)], [1.0, 1.7, 2.1, 1.9, 1.5, 1.0]), 1.0)
    helm.add(rod((0, 1.0, 190), 2.2, 2.6, None, 0.6), 0.6)
    helm.add(cone((-4.6, 1.0, 191), (4.6, 1.0, 191), 0.8), 0.3)
    fig.piece("helm", "Brass", helm, 6500, patina(amount=0.75, seed=5), rigid("head"), small=1.2)
    lens = Clay((-18, -8, 164), (18, 6, 180), 0.45)
    for k in (1, -1):
        lens.add(egg((13.2 * k, -1.0, 172), (1.8, 4.4, 4.4)))
    fig.piece("ports", "Amber", lens, 300, dye((0.85, 0.42, 0.12), spots=0.3, scale=4), rigid("head"))

    # Shoulders: half a bell on the left, lames on the right
    a, e = J["upperarm_l"], J["lowerarm_l"]
    axis = Vector((0.62, -0.02, -0.78))
    rot = Vector((0, 0, 1)).rotation_difference(axis).to_matrix()
    bell = Clay((8, -22, 118), (48, 24, 166), 0.45)
    bell.add(turned([(2.5, -11.5), (7.2, -9.8), (9.6, -5.5), (10.4, 0), (11.8, 5.5), (14.6, 11.0), (15.8, 12.6)], a + arr(0.5, 0, 0.5), rot)).shell(1.3)
    at = lambda t: np.array(a, F) + arr(0.5, 0, 0.5) + np.array(axis, F) * t
    bell.add(hoop(at(11.6), 15.2, 0.85, rot), 0.6)
    bell.add(hoop(at(4.6), 11.8, 0.55, rot), 0.4)
    bell.add(hoop(at(-9.8), 7.2, 0.6, rot), 0.4)
    bell.add(hoop(at(-14.0), 2.6, 0.9, (90, 0, 0)), 0.8)

    def runes(c, x, y, z, n, b):
        q = (np.stack([x, y, z], 1) - at(8.0)) @ np.array(axis, F)
        g = np.arctan2(y - a[1], (x - a[0]) * 0.78 + (z - a[2]) * 0.62)
        band = step01(1.9, 1.6, np.abs(q)) * step01(0.05, 0.35, np.sin(g * 18) * np.sin(g * 7 + 1) + 0.5 * np.sin(q * 3 + g * 9))
        return mix(c, np.array((0.05, 0.17, 0.14), F)[None], (band * 0.8)[:, None])
    pt = patina(amount=0.9, seed=8)
    fig.piece("bell", "Brass", bell, 4200, lambda v, n, b: runes(pt(v, n, b), v[:, 0], v[:, 1], v[:, 2], n, b),
              lambda p, r: {"clavicle_l": np.full(len(p), 0.45, F), "upperarm_l": np.full(len(p), 0.55, F)})
    a, e = J["upperarm_r"], J["lowerarm_r"]
    axis2 = Vector((-0.58, 0.0, -0.81))
    rot = Vector((0, 0, 1)).rotation_difference(axis2).to_matrix()
    for i, (t, r) in enumerate(((-3.5, 10.4), (2.5, 10.0), (8.5, 9.2))):
        lame = Clay((-46, -20, 116), (-8, 22, 162), 0.45)
        lame.add(turned([(r * 0.55, -6.0), (r * 0.86, -3.6), (r, 0), (r * 1.10, 4.6)], np.array(a, F) + np.array(axis2, F) * t, rot)).shell(1.1)
        lame.add(hoop(np.array(a, F) + np.array(axis2, F) * (t + 4.2), r * 1.08, 0.55, rot), 0.4)
        f = 0.25 + 0.3 * i
        fig.piece("lame_%d" % i, "Brass", lame, 1100, patina(seed=3 + i), lambda p, r, f=f: {"clavicle_r": np.full(len(p), 1 - f, F), "upperarm_r": np.full(len(p), f, F)})

    # Two air bells on the back, with hoses to the helm
    air = Clay((-20, 8, 104), (20, 36, 162), 0.5)
    for k in (1, -1):
        air.add(turned([(6.0, 0), (7.4, 1.5), (7.0, 6), (6.2, 22), (4.8, 29), (2.2, 32), (1.8, 35)], (8.0 * k, 20.5, 112)))
        air.add(hoop((8.0 * k, 20.5, 118.5), 7.0, 0.7), 0.4)
        air.add(hoop((8.0 * k, 20.5, 132), 6.6, 0.7), 0.4)
    air.add(cone((-8, 20.5, 126), (8, 20.5, 126), 1.6))
    fig.piece("air", "Brass", air, 2600, patina((0.42, 0.30, 0.14), amount=1.0, seed=11), rigid("spine_04"))
    hose = Clay((-22, -4, 140), (22, 34, 182), 0.45)
    for k in (1, -1):
        pts = [(8 * k, 20.5, 146), (9.5 * k, 23.5, 154), (11.5 * k, 19, 163), (11.5 * k, 9.0, 167.5)]
        q = [np.array(v) for v in pts]
        fine = [((1 - t) ** 3) * q[0] + 3 * t * (1 - t) ** 2 * q[1] + 3 * t * t * (1 - t) * q[2] + t ** 3 * q[3] for t in np.linspace(0, 1, 9)]
        hose.add(path(fine, [1.5] * 9))
    hose.push(lambda x, y, z: 0.22 * np.sin((y + z) * 3.0))
    fig.piece("hoses", "Leather", hose, 900, dye((0.03, 0.028, 0.026), 1.8, 0.5, 0.1, 4),
              lambda p, r: blend_weights({"spine_04": np.ones(len(p), F)}, {"head": np.ones(len(p), F)}, step01(152, 167, p[:, 2]).astype(F)))
    add_lantern(fig, rig, (-22.6, -8.6, 96), "lantern_1", 1.0)
    return fig


# ---------------------------------------------------------------- The Harrier

def harrier():
    """A hunter: moss coat split for running, hide cuirass, short feathered cape, cowl down, copper braid, tall boots."""
    rig = Rig()
    J = rig.at
    fig = Figure("SK_Harrier", rig)
    ring_chains(rig, "robe", 8, SHORT)
    for i, x in enumerate((-13, 0, 13)):
        rig.chain("cape_%d" % i, "spine_05", [(x * 0.75, 10.5 - abs(x) * 0.12, 146), (x, 15.5 - abs(x) * 0.15, 125), (x * 1.15, 18.5 - abs(x) * 0.15, 104), (x * 1.25, 20.5 - abs(x) * 0.15, 84)])
    rig.chain("hair", "head", [(0, 9.5, 171), (-1, 13.5, 160), (-2, 16, 146), (-2.5, 17.5, 132)])
    rig.chain("lantern", "pelvis", [(21.6, 3.4, 92), (23.6, 3.8, 72)])
    MOSS, HIDE, DARK = (0.050, 0.078, 0.036), (0.165, 0.080, 0.034), (0.030, 0.032, 0.036)
    body = torso(J, 0.90, 0.94, fem=0.9)

    face = Face(J, fem=1.0)
    fig.piece("face", "Skin", face.clay, 6500, face.paint((0.52, 0.32, 0.225), (0.10, 0.035, 0.014), (0.10, 0.24, 0.12), 0.0, 0.8), head_only, small=2.4)
    hair = Clay((-13, -13, 154), (13, 17, 187), 0.3)
    hair.add(egg((0, 1.9, 173.4), (8.7, 10.0, 9.4)))
    hair.cut(egg((0, -11.6, 166.6), (6.9, 8.0, 7.6)), 1.6)
    hair.both(lambda x, y, z: 163.5 + 0.55 * (y - 4) * (y < 4) * -1 - z)
    hair.add(egg((0, 10.2, 171.5), (4.2, 3.6, 4.2)), 1.5)
    for k in (1, -1):
        hair.add(path([(6.6 * k, -4.8, 174), (7.8 * k, -4.2, 168), (7.6 * k, -3.2, 161)], [1.2, 1.0, 0.4]), 0.8)
        hair.add(path([(0.8 * k, -7.6, 179.6), (4.6 * k, -8.4, 176.6), (7.0 * k, -6.0, 172)], [0.6, 0.7, 0.5]), 2.2)
    comb = lambda x, y, z: (0.13 * np.sin(np.arctan2(x, z - 168) * 26 + 2.4 * noise(x, y, z, 6)) + 0.07 * np.sin(np.arctan2(x, z - 168) * 61 + 2 * noise(x, y, z, 4)) + 0.22 * noise(np.arctan2(x, z - 168) * 9, y * 0.25, z * 0.1, 1.6, 4)) * step01(-9.5, -3, y)
    hair.push(comb)
    HAIR = (0.190, 0.058, 0.018)
    fig.piece("hair", "Fur", hair, 3200, dye(HAIR, 1.9, 0.35, 0.22, 3.0), head_only, small=1.5)
    braid = Clay((-9, 7, 126), (8, 23, 172), 0.32)
    pts = [np.array(v, F) for v in ((0, 10.5, 170), (-0.4, 13.0, 162), (-1.2, 14.8, 153), (-2, 16.2, 144), (-2.4, 17.3, 135.5))]
    n = 13
    for i in range(n):                                       # plaits: eggs that lean left and right in turn
        t = i / (n - 1) * (len(pts) - 1)
        j = min(int(t), len(pts) - 2)
        q = mix(pts[j], pts[j + 1], t - j)
        r = 2.5 * (1 - 0.35 * i / n)
        braid.add(egg(q + arr(0.75 * (1 if i % 2 else -1), 0, 0), (r * 0.92, r * 0.80, r * 1.15), (0, 38 * (1 if i % 2 else -1), 0)), 0.35)
    braid.add(cone(pts[-1], pts[-1] + arr(-0.4, 0.4, -7), 1.5, 0.5), 0.5)
    braid.push(lambda x, y, z: 0.14 * np.sin(x * 7 + z * 2.4))

    def braid_w(p, r):
        a, b, c = step01(168, 162, p[:, 2]), step01(158, 150, p[:, 2]), step01(145, 137, p[:, 2])
        return {"head": 1 - a, "hair_1": a * (1 - b), "hair_2": a * b * (1 - c), "hair_3": a * b * c}
    fig.piece("braid", "Fur", braid, 1700, dye(HAIR, 1.9, 0.35, 0.2, 3.0), braid_w, small=1.3)

    # Legs and tall boots
    legs = cloth(body, 0.7, 0.45, 5.0, crease=0.35)
    legs.both(lambda x, y, z: np.maximum(z - 101, 30 - z))
    fig.piece("legs", "Cloth", legs, 3800, dye(DARK, 1.7, 0.5, 0.2, 8), limbs)
    for s in "lr":
        k = side_of(s)
        kn, an = J["calf_" + s], J["foot_" + s]
        bt = Clay((min(kn[0], an[0]) - 12, -28, -2), (max(kn[0], an[0]) + 12, 14, 58), 0.45)
        bt.f[:] = resample(foot(J, s, 0.98), bt)
        bt.add(cone(an + arr(0, 0, 4), mix(an, kn, 0.55) + arr(0, 1.6, 0), 4.7, 6.3), 3)
        bt.add(cone(mix(an, kn, 0.55) + arr(0, 1.6, 0), mix(an, kn, 0.97), 6.3, 7.0), 3)
        bt.push(lambda x, y, z: 0.5 * np.sin(z * 0.9 + 2 * noise(x, y, z, 8, 3)) * step01(30, 14, z) * step01(6, 10, z))
        bt.both(lambda x, y, z: z - 50 - 3.5 * step01(0, -6, y))
        cuff = lambda z: step01(39.5, 40.5, z)
        bt.push(lambda x, y, z: 0.9 * cuff(z))
        for z0 in (14, 22, 30):
            bt.add(hoop(mix(an, kn, (z0 - 8) / 42) + arr(0, 0.9, 0), 6.0 + (z0 - 14) * 0.055, 0.55, None, 1.02, 1.8), 0.3)
        fig.piece("boot_" + s, "Leather", bt, 2400, dye(HIDE, 1.9, 0.45, 0.22, 7, 2, (16, (0.05, 0.04, 0.03), 0.7)), limbs)

    # Shirt sleeves and coat
    shirt = cloth(body, 0.8, 0.6, 7.0, crease=0.55)
    shirt.both(lambda x, y, z: 94 - z)
    vest = cloth(body, 1.7, 0.0, 2.0, crease=0.0, h=0.8, lo=(-24, -24, 90), hi=(24, 22, 158))
    shirt.f = np.maximum(shirt.f, np.where(np.abs(shirt.axes()[1]) < 15.5, resample(vest, shirt) + 1.3, -9)).astype(F)
    fig.piece("shirt", "Cloth", shirt, 4200, dye((0.200, 0.165, 0.115), 1.4, 0.5, 0.18, 7), limbs)
    coat = Clay((-45, -45, 46), (45, 45, 106), 0.55)
    coat.add(flare([(52, 26.5), (74, 22.6), (92, 18.6), (104, 15.0)], (7, 0.85, 9), 3.0))
    coat.shell(1.0)
    gap = lambda z: 2.5 + step01(102, 52, z) * 15.0
    coat.both(lambda x, y, z: np.where(y < 0, gap(z) - np.abs(x), 0.4 + step01(84, 52, z) * 3.2 - np.abs(x) - 60 * (z > 84)))
    coat.both(lambda x, y, z: 53 - 4.0 * step01(0, 20, y) + 0.7 * np.sin(np.arctan2(x, y) * 9) - z)

    def coat_trim(c, x, y, z, n, b):
        e = np.minimum(np.where(y < 0, np.abs(x) - gap(z), 99), z - 53 + 4 * step01(0, 20, y))
        return mix(c, np.array((0.16, 0.10, 0.035), F)[None] * (1 + 0.2 * np.sin(z * 3 + x * 3))[:, None], (step01(2.4, 2.0, e) * step01(0.5, 0.9, e))[:, None])
    fig.piece("coat", "Cloth", coat, 4800, dye(MOSS, 1.8, 0.45, 0.25, 9, 4, None, coat_trim), lambda p, r: robe_weights(p, r, SHORT))

    # Hide cuirass, laced at the sides, with straps
    hide = cloth(body, 1.7, 0.18, 2.0, crease=0.0, h=0.5, lo=(-24, -24, 90), hi=(24, 22, 158))
    hide.both(lambda x, y, z: np.maximum(np.abs(x) - np.interp(z, (100, 118, 134, 141, 152), (19, 16.8, 16.2, 13.0, 11.0)), np.maximum(97 + 2.0 * np.cos(x * 0.35) - z, z - 149 + 6.5 * step01(9, 0, np.abs(x)) * (y < 0))))
    hide.push(lambda x, y, z: -0.32 * seams(z - 118 + 0.02 * x * x, 9.0, 0.35) * (z < 136) - 0.35 * seams(x, 200, 0.35) * (y < 0))

    def tool(c, x, y, z, n, b):
        q = np.sin(np.sqrt(x * x + (z - 139) ** 2) * 1.5) * (y < 0) * step01(126, 130, z) * step01(2, 4, np.abs(x))
        return c * (1 - 0.25 * step01(0.7, 0.9, q))[:, None]
    fig.piece("cuirass", "Leather", hide, 4800, dye(HIDE, 1.9, 0.45, 0.22, 7, 6, None, tool), lambda p, r: r.skin(p, only=("spine", "pelvis", "clavicle")))
    strap = Clay((-24, -24, 90), (24, 24, 156), 0.42)
    ring = [(math.sin(a) * 17.2, -1.8 - math.cos(a) * 13.2, 101 + 45 * (0.5 + 0.5 * math.sin(a - 0.5))) for a in np.linspace(0, math.tau, 33)]
    strap.f[:] = resample(hide, strap)
    strap.grow(0.75)
    strap.both(lambda x, y, z: np.abs((z - 124) * 0.62 + x * 0.95 * np.where(y < 0, 1, -1)) - 2.0)
    fig.piece("strap", "Leather", strap, 1500, dye((0.065, 0.034, 0.018), 1.9, 0.5, 0.2, 5), lambda p, r: r.skin(p, only=("spine", "pelvis", "clavicle")))
    b1 = belt(J, 100, 16.6, 1.0, 1.0, 0.79, -1.5)
    fig.piece("belt", "Leather", b1, 1100, dye((0.060, 0.032, 0.018), 1.9, 0.5, 0.2, 5), limbs)
    m = Clay((-22, -24, 88), (24, 22, 132), 0.35)
    m.add(hoop((0, -15.2, 100), 2.7, 0.65, (86, 0, 0), 1.2)).add(cone((0, -15.8, 97.4), (0, -15.8, 102.6), 0.4))
    m.add(hoop((1.6, -14.9, 123), 2.3, 0.55, (96, 0, 0)))
    fig.piece("buckle", "Brass", m, 900, patina(), limbs)
    p1 = Clay((-26, -18, 80), (-8, 14, 104), 0.4)
    for i, (x, y, r) in enumerate(((-16.8, -6.0, 38), (-17.8, 3.6, -8))):
        p1.add(block((x, y, 93.5), (2.4, 3.6, 4.3), (0, 0, r), 1.5)).add(block((x - 1.0, y, 96.2), (1.9, 3.8, 2.2), (0, 0, r), 0.9), 0.4)
    fig.piece("pouch", "Leather", p1, 1100, dye((0.13, 0.066, 0.03), 1.8, 0.5, 0.2, 4), rigid("pelvis"))

    # Gloves: hide bracers, bare fingers on the right
    for s in "lr":
        fig.piece("hand_" + s, "Leather" if s == "l" else "Skin", hand(J, s, 1.10 if s == "l" else 0.90), 2000,
                  dye((0.10, 0.052, 0.026) if s == "l" else (0.50, 0.30, 0.21), 1.5, 0.55, 0.15, 4), lambda p, r: r.skin(p), small=1.4)
        e, w = J["lowerarm_" + s], J["hand_" + s]
        d = Vector(w - e)
        rot = Vector((0, 0, 1)).rotation_difference(d).to_matrix()
        L = d.length
        v = Clay(np.minimum(e, w) - 9, np.maximum(e, w) + 9, 0.38)
        v.add(turned([(5.3, L * 0.30), (5.7, L * 0.38), (4.6, L * 0.70), (3.9, L * 0.96)], e, rot))
        for t in (0.42, 0.58, 0.74, 0.9):
            v.add(hoop(e + (w - e) * t, 5.6 - (t - 0.4) * 2.7, 0.42, rot), 0.25)
        fig.piece("bracer_" + s, "Leather", v, 1100, dye(HIDE, 1.9, 0.45, 0.2, 5), lambda p, r, s=s: r.skin(p, only=("lowerarm_twist_01_" + s, "lowerarm_twist_02_" + s, "lowerarm_" + s)))

    # Cape with rows of feathers, and the cowl
    cape = Clay((-32, -20, 74), (32, 34, 158), 0.5)

    def sheet(x, y, z):
        t = np.clip((148 - z) / 66, 0, 1)
        back = 9.6 + 11.5 * t ** 0.7 - (np.abs(x) / (22 + 6 * t)) ** 2 * (7.0 - 2 * t)
        back = back + 0.9 * np.sin(x * 0.5 + 1.4 * noise(x, y * 0, z * 0.5, 14, 3)) * t
        half = 12.5 + 8.5 * step01(150, 136, z) + 3.0 * t
        return np.maximum(np.abs(y - back) - 0.75, np.maximum(np.abs(x) - half, np.maximum(z - 150, 80 - z)))
    s0, x, y, z = cape.axes()
    cape.f = np.broadcast_to(sheet(x, y, z), cape.f.shape).astype(F).copy()

    def feathers(x, y, z, a=1):
        row = np.floor(z / 7.0)
        u = (x / 5.0 + 0.5 * (row % 2)) % 1 - 0.5
        v = (z / 7.0) % 1
        tip = np.sqrt((u * 1.9) ** 2 + np.maximum(0.45 - v, 0) ** 2 * 4.2)
        return u, v, tip
    cape.push(lambda x, y, z: 0.75 * step01(1.02, 0.80, feathers(x, y, z)[2]) * (1.1 - 0.75 * feathers(x, y, z)[1]) * step01(146, 142, z))
    cape.both(lambda x, y, z: 82 + 5.0 * np.abs((x / 5.0) % 1 - 0.5) * 2 - z)

    def quills(c, x, y, z, n, b):
        u, v, tip = feathers(x, y, z)
        row = np.floor(z / 7.0)
        tone = 0.75 + 0.5 * noise(row * 3.1, np.floor(x / 5.0 + 0.5 * (row % 2)) * 2.3, 0 * x, 2.0, 3)
        c = c * tone[:, None]
        c = c * (1 - 0.35 * step01(0.05, 0.02, np.abs(u)))[:, None] * (1 - 0.22 * step01(0.2, 0.6, np.sin(v * 26 + np.abs(u) * 22)))[:, None]
        return mix(c, np.array((0.30, 0.17, 0.05), F)[None], (step01(0.80, 0.98, tip) * step01(1.12, 1.0, tip) * 0.55 * (z < 142))[:, None])

    def cape_w(p, r):
        u = np.clip((p[:, 0] / np.interp(p[:, 2], (84, 104, 125, 146), (16.3, 15, 13, 9.8)) + 1), 0, 2)
        side = [np.clip(1 - np.abs(u - i), 0, 1) for i in range(3)]
        a, b, c = step01(146, 137, p[:, 2]), step01(131, 119, p[:, 2]), step01(110, 98, p[:, 2])
        out = {"spine_05": (1 - a) * 0.8, "spine_04": (1 - a) * 0.2}
        for i in range(3):
            for j, q in enumerate((a * (1 - b), a * b * (1 - c), a * b * c)):
                out["cape_%d_%d" % (i, j + 1)] = (side[i] * q).astype(F)
        return out
    fig.piece("cape", "Cloth", cape, 6500, dye((0.052, 0.064, 0.050), 1.8, 0.45, 0.18, 6, 3, None, quills), cape_w)
    cowl = Clay((-24, -22, 134), (24, 24, 168), 0.45)
    cowl.add(hoop((0, 0.4, 151.2), 10.4, 4.0, (13, 0, 0), 1.02, 1.05))
    cowl.add(egg((0, 12.0, 149), (10.5, 5.6, 7.0), (-18, 0, 0)), 4)
    for s in "lr":
        cowl.add(cone((4 * side_of(s), 1.5, 148), J["upperarm_" + s] + arr(-2 * side_of(s), 0.5, 3.0), 6.5, 7.0), 4)
    cowl.push(lambda x, y, z: 0.9 * np.sin(z * 0.9 - 0.35 * np.abs(x) + 2.6 * noise(x, y, z, 9, 6)) + 0.4 * noise(x, y, z, 5, 2))
    cowl.cut(cone((0, 0, 146), (0, -0.6, 170), 7.4, 9.4), 1.0)
    fig.piece("cowl", "Cloth", cowl, 3600, dye(MOSS, 1.9, 0.4, 0.22, 7, 5), lambda p, r: mantle_weights(p, r))
    pin = Clay((-6, -22, 138), (6, -8, 152), 0.3)
    pin.add(egg((0, -15.4, 145), (2.6, 1.2, 2.6))).add(hoop((0, -15.8, 145), 2.7, 0.5, (90, 0, 0)))
    fig.piece("pin", "Brass", pin, 400, patina(), rigid("spine_05"))
    add_lantern(fig, rig, (21.6, 3.4, 92), "lantern_1", 0.82)
    return fig


# ---------------------------------------------------------------- The drowned folk

def along(a, b):
    """Turn that takes z to the way from a to b, and the length."""
    d = Vector(np.asarray(b, F) - np.asarray(a, F))
    return Vector((0, 0, 1)).rotation_difference(d).to_matrix(), d.length


def tube_at(fig, name, mat, a, b, profile, tris, paint, weigh, wall=1.2, h=0.45, bands=(), extra=None):
    """A turned shell round a limb from a to b. profile: (radius, share of the length)."""
    a, b = np.array(a, F), np.array(b, F)
    rot, L = along(a, b)
    big = max(r for r, _ in profile) + 5
    c = Clay(np.minimum(a, b) - big, np.maximum(a, b) + big, h)
    c.add(turned([(r, t * L) for r, t in profile], a, rot))
    if wall:
        c.shell(wall)
    for t, r, w in bands:
        c.add(hoop(a + (b - a) * t, r, w, rot), 0.4)
    if extra:
        extra(c, a, b, rot, L)
    fig.piece(name, mat, c, tris, paint, weigh)


def barnacles(c, spots, seed=1):
    """Little craters that grow on what has lain in the water. spots: (point, outward, radius)."""
    for q, n, r in spots:
        q, n = np.array(q, F), np.array(n, F) / np.linalg.norm(n)
        c.add(cone(q - n * r * 0.5, q + n * r * 0.75, r, r * 0.55), 0.35)
        c.cut(cone(q + n * r * 0.5, q + n * r * 1.4, r * 0.24, r * 0.42), 0.15)
    return c


def crust(clay, count, box, sizes=(0.8, 1.9), seed=3, turn=None):
    """Places for barnacles, found on the clay itself, in clumps."""
    rng = random.Random(seed)
    lo, hi = box
    out = []
    pts, _ = clay.surface()
    keep = np.all((pts > np.array(lo)) & (pts < np.array(hi)), axis=1)
    pts = pts[keep]
    if len(pts) == 0:
        return out
    n = noise(pts[:, 0], pts[:, 1], pts[:, 2], 9.0, seed)
    pts = pts[n > 0.05]
    for _ in range(count):
        q = pts[rng.randrange(len(pts))]
        out.append((q, clay.slope(q[None])[0], rng.uniform(*sizes)))
    return out


def grow_barnacles(fig, clay, count, box, tris, weigh, name="barnacles", seed=3, sizes=(0.8, 1.9)):
    spots = crust(clay, count, box, sizes, seed)
    c = Clay(clay.lo, clay.lo + (clay.n - 1) * clay.h, 0.4)
    barnacles(c, spots)
    fig.piece(name, "Bone", c, tris, dye((0.40, 0.36, 0.30), 1.5, 0.35, 0.3, 3, seed), weigh)


def weed(fig, rig, name, bone, points, wide, tris=260, colour=(0.035, 0.070, 0.028)):
    """A strap of kelp on its own swinging bones."""
    pts = [np.array(q, F) for q in points]
    rig.chain(name, bone, [tuple(q) for q in pts])
    c = Clay(np.min(pts, 0) - wide * 2 - 2, np.max(pts, 0) + wide * 2 + 2, 0.4)
    fine = [Vector(q) for q in kc.curve([tuple(q) for q in pts], 12)]
    c.add(path([tuple(q) for q in fine], [wide * (0.7 + 0.3 * math.sin(i * 1.7)) * (1 - 0.6 * (i / 11) ** 3) for i in range(12)]))
    zs, ys = np.array([q.z for q in fine], F)[::-1], np.array([q.y for q in fine], F)[::-1]
    c.both(lambda x, y, z: np.abs(y - np.interp(z, zs, ys) - 0.6 * np.sin(x * 1.3 + z * 0.4)) - 0.5)
    n = len(pts) - 1

    def weigh(v, r):
        out = {}
        for i in range(n):
            up = 1.0 if i == 0 else step01(pts[i][2] + 3, pts[i][2] - 3, v[:, 2])
            down = 0.0 if i == n - 1 else step01(pts[i + 1][2] + 3, pts[i + 1][2] - 3, v[:, 2])
            out["%s_%d" % (name, i + 1)] = np.clip(up - down, 0, 1).astype(F) * np.ones(len(v), F)
        return out
    fig.piece(name, "Cloth", c, tris, dye(colour, 1.8, 0.4, 0.3, 4), weigh)


def side_only(s, *bones):
    return lambda p, r: r.skin(p, only=tuple(b + "_" + s for b in bones))


def diver():
    """Drowned diver: a barnacled suit gone pale, a great round copper helm with one cold port, a torn hose that trails, kelp."""
    rig = Rig()
    J = rig.at
    fig = Figure("SK_Diver", rig)
    PALE, HIDE, GREEN = (0.215, 0.185, 0.120), (0.075, 0.046, 0.028), dict(base=(0.34, 0.20, 0.10), green=(0.060, 0.205, 0.165), amount=1.1, old=0.55)
    body = torso(J, 1.13, 1.0, belly=1.5)
    suit = cloth(body, 2.0, 1.2, 5.0, crease=0.95)
    suit.both(lambda x, y, z: 14 - z)
    chest = Clay((-34, -28, 126), (34, 28, 166), 0.6)
    chest.add(egg((0, 0, 147), (20.5, 17.5, 11)))
    tuck(suit, chest, lambda x, y, z: 141 + 60 * step01(15.5, 17.5, np.sqrt(x * x + y * y * 1.3)), 1.6)
    stitch = lambda c, x, y, z, n, b: c * (1 - 0.5 * np.maximum(seams(z - 0.10 * np.abs(x), 27, 0.3), seams(x - 14 * np.sign(x), 200, 0.25)))[:, None]
    fig.piece("suit", "Cloth", suit, 9000, dye(PALE, 1.5, 0.35, 0.35, 10, 2, (62, (0.045, 0.060, 0.036), 0.85), stitch), limbs)
    grow_barnacles(fig, suit, 110, ((-34, -30, 40), (34, 30, 146)), 4200, limbs, seed=6, sizes=(0.7, 2.1))
    for s in "lr":
        k = side_of(s)
        a = J["foot_" + s]
        fig.piece("boot_" + s, "Leather", foot(J, s, 1.32), 900, dye(HIDE, 1.9, 0.45, 0.25, 7), limbs)
        sole = foot(J, s, 1.42)
        sole.both(lambda x, y, z: z - 3.4)
        toe = foot(J, s, 1.40)
        b = J["ball_" + s]
        toe.both(lambda x, y, z: y - b[1] + 1.0 + z * 0.2)
        sole.merge(toe, 0.4)
        sole.add(hoop((a[0], a[1] + 0.5, 15), 8.0, 0.8, None, 1.05, 1.8))
        fig.piece("lead_" + s, "Steel", sole, 900, dye((0.14, 0.115, 0.095), 1.7, 0.45, 0.4, 5), limbs)
        fig.piece("hand_" + s, "Leather", hand(J, s, 1.42), 1900, dye((0.060, 0.040, 0.027), 1.8, 0.45, 0.25, 4), lambda p, r: r.skin(p), small=1.1)
        e, w = J["lowerarm_" + s], J["hand_" + s]
        tube_at(fig, "cuff_" + s, "Brass", mix(e, w, 0.70), mix(e, w, 0.97), [(6.0, 0), (6.6, 0.3), (6.2, 0.7), (7.4, 1)], 700, patina(**GREEN), side_only(s, "lowerarm", "lowerarm_twist_01"),
                bands=((0.1, 6.5, 0.6), (0.55, 6.7, 0.5)))
        kn = J["calf_" + s]
        c = Clay(kn - 13, kn + 13, 0.45)
        c.add(egg(kn + arr(0.4 * k, -4.6, 0.5), (7.6, 5.2, 8.6))).shell(1.6)
        c.both(lambda x, y, z: y - kn[1] + 3.4)
        fig.piece("knee_" + s, "Leather", c, 500, dye(HIDE, 1.9, 0.45, 0.25, 5), lambda p, r, s=s: {"calf_" + s: np.full(len(p), 0.55, F), "thigh_twist_02_" + s: np.full(len(p), 0.45, F)})
    # Rope belt with lead weights and a knife
    rope = Clay((-30, -28, 84), (30, 26, 112), 0.42)
    for z, tilt in ((101, 5), (98, 2), (95.2, -2)):
        rope.add(hoop((0, -1.6, z), 19.4, 1.35, (tilt, 0, 0), 0.86))
    rope.push(lambda x, y, z: 0.35 * np.sin(np.arctan2(x, y) * 52 + z * 2.2))
    rope.add(egg((7, -18.6, 98), (3.4, 2.6, 3.0)), 1)
    rope.add(path([(7, -19.4, 97), (8.0, -21, 88), (7.6, -21.6, 79)], [1.3, 1.25, 1.5]), 0.5)
    fig.piece("rope", "Cloth", rope, 2000, dye((0.20, 0.145, 0.075), 1.7, 0.35, 0.25, 4), limbs)
    w = Clay((-32, -28, 82), (32, 28, 112), 0.45)
    for a in (-1.1, -0.45, 1.0, 1.7, 2.6, -2.2):
        w.add(block((math.sin(a) * 21.8, -1.6 - math.cos(a) * 19.2, 97), (3.6, 1.7, 5.2), (0, 0, math.degrees(a)), 0.9))
    fig.piece("weights", "Steel", w, 900, dye((0.15, 0.135, 0.12), 1.6, 0.4, 0.35, 4), limbs)
    # Corselet plate
    cor = Clay((-34, -28, 126), (34, 28, 168), 0.5)
    cor.add(egg((0, 0, 147), (20.5, 17.5, 11))).add(cone((0, 0.6, 148), (0, 0.4, 156), 15.5, 13.2), 4)
    cor.shell(1.4)
    cor.cut(cone((0, 0.4, 151), (0, 0.4, 172), 11.8))
    cor.both(lambda x, y, z: 139.5 + 1.2 * np.cos(np.arctan2(x, y) * 8) - z)
    cor.add(hoop((0, 0.4, 157), 13.6, 1.5, None, 1.0, 1.2), 0.5)
    bolts(cor, around(12, 14.6, (0, 0.4, 155.4), 1, None, 0.5), 1.05)
    bolts(cor, [(math.sin(a) * 20.2, -math.cos(a) * 17.2, 143.8) for a in np.linspace(0, math.tau, 15)[:-1]], 1.0)
    fig.piece("corselet", "Brass", cor, 4200, patina(seed=4, **GREEN), lambda p, r: r.skin(p, only=("spine_04", "spine_05", "clavicle")))
    # The helm: far too large, a globe on a drowned man
    helm = Clay((-26, -28, 152), (26, 26, 208), 0.45)
    helm.add(egg((0, 0, 176.5), (18.2, 18.2, 18.6))).add(cone((0, 0.3, 157), (0, 0.3, 164), 12.6, 14.5), 2)
    helm.shell(1.4)
    helm.cut(rod((0, -17, 175.5), 9.4, 9, (90, 0, 0)))
    helm.add(hoop((0, -15.8, 175.5), 9.8, 1.9, (90, 0, 0), 1.0, 1.5), 0.5)
    bolts(helm, around(8, 10.0, (0, -18.6, 175.5), 1, (90, 0, 0), 0.5), 1.15)
    for x in (-3.6, 3.6):                                     # guard bars across the port
        helm.add(cone((x, -18.0, 167), (x, -18.0, 184), 0.75))
    for k in (1, -1):
        helm.add(hoop((17.4 * k, -1.5, 176), 5.4, 1.3, (0, 90, 0), 1, 1.3), 0.5)
        helm.add(cone((17.8 * k, -1.5, 171), (17.8 * k, -1.5, 181), 0.7))
        bolts(helm, around(6, 5.6, (18.9 * k, -1.5, 176), 1, (0, 90, 0)), 0.8)
    helm.add(rod((0, -9, 193.2), 4.4, 1.6, (28, 0, 0), 0.6), 0.5)
    helm.add(rod((0, 1.5, 196), 2.6, 3.0, None, 0.6), 0.8)
    helm.add(hoop((0, 1.5, 200.6), 2.6, 0.7, (90, 0, 0)), 0.3)
    helm.add(rod((4, 16.5, 182), 3.0, 4.0, (62, 0, 0), 0.6), 0.6)
    helm.push(lambda x, y, z: 0.5 * noise(x, y, z, 9, 4) - 1.2 * np.exp(-((x + 12) ** 2 + (y + 6) ** 2 + (z - 189) ** 2) / 14))   # dents
    fig.piece("helm", "Brass", helm, 6500, patina(seed=5, **GREEN), rigid("head"), small=1.2)
    grow_barnacles(fig, helm, 60, ((-26, -14, 158), (26, 26, 199)), 2800, rigid("head"), "helm_barnacles", 9, (0.9, 2.3))
    port = Clay((-20, -22, 164), (20, 8, 188), 0.45)
    port.add(egg((0, -13.0, 175.5), (9.2, 4.4, 9.2)))
    for k in (1, -1):
        port.add(egg((16.4 * k, -1.5, 176), (1.8, 5.0, 5.0)))
    fig.piece("port", "Teal", port, 500, dye((0.06, 0.75, 0.62), spots=0.45, scale=5), rigid("head"))
    # Torn air hose and weed
    hose = [(4, 19, 183), (5, 27, 178), (6, 30.5, 160), (6.5, 31.5, 134), (7, 33, 106)]
    rig.chain("hair_hose", "head", hose)
    c = Clay((-4, 10, 100), (16, 42, 190), 0.4)
    c.add(path([tuple(q) for q in kc.curve(hose, 22)], [2.1] * 22))
    c.push(lambda x, y, z: 0.35 * np.sin(z * 2.6))

    def hose_w(v, r):
        z = v[:, 2]
        n = [1 - step01(181, 175, z), step01(181, 175, z) * (1 - step01(163, 157, z)), step01(163, 157, z) * (1 - step01(137, 131, z)), step01(137, 131, z)]
        return {"hair_hose_%d" % (i + 1): a.astype(F) for i, a in enumerate(n)}
    fig.piece("hose", "Leather", c, 900, dye((0.035, 0.030, 0.026), 1.8, 0.5, 0.1, 4), hose_w)
    weed(fig, rig, "cape_weed", "spine_05", [(-17, -9, 150), (-19, -15.5, 136), (-19.5, -18, 116)], 2.6)
    weed(fig, rig, "cape_strap", "spine_05", [(13, 13, 151), (14.5, 18.5, 134), (15, 20.5, 108)], 3.0)
    weed(fig, rig, "sash_weed", "pelvis", [(-14, -14, 97), (-15.5, -20, 78), (-16, -23, 58)], 2.6)
    return fig


def cantor():
    """Tide Cantor: pale robes to the floor, a stole of shells, a tall narrow shell for a hood and a mask of bone."""
    rig = Rig()
    J = rig.at
    fig = Figure("SK_Cantor", rig)
    ring_chains(rig, "robe", 8, LONG)
    for s in "lr":
        w, e = J["hand_" + s], J["lowerarm_" + s]
        rig.chain("sleeve_" + s, "lowerarm_" + s, [mix(e, w, 0.92) + arr(0, 0, -2), mix(e, w, 0.92) + arr(0, 0, -24)])
    PALE, SEA, BONE = (0.36, 0.345, 0.290), (0.030, 0.105, 0.110), (0.52, 0.46, 0.35)
    base = torso(J, 0.90)
    for s in "lr":
        fig.piece("hand_" + s, "Skin", hand(J, s, 0.92), 2000, dye((0.36, 0.39, 0.36), 1.2, 0.55, 0.15, 3), lambda p, r: r.skin(p), small=1.3)
        fig.piece("boot_" + s, "Leather", foot(J, s, 0.98), 500, dye((0.05, 0.05, 0.045), 1.7, 0.5, 0.2, 8), limbs)
    under = Clay((-62, -45, 3), (62, 45, 160), 0.65)
    under.add(flare([(4, 23.0), (30, 20.2), (62, 16.6), (88, 14.0), (98, 13.0)], (12, 0.4, 9), 2.0)).shell(1.0)
    t0 = Clay((-62, -45, 3), (62, 45, 160), 0.65)
    t0.f[:] = resample(base, t0)
    t0.grow(1.0).both(lambda x, y, z: 93 - z)
    hide_sleeve(t0, J)
    under.merge(t0, 3)
    under.both(lambda x, y, z: 5.5 + 0.9 * np.sin(np.arctan2(x, y) * 6) - z)
    fig.piece("under", "Cloth", under, 5500, dye(SEA, 1.7, 0.45, 0.25, 10, 2, (22, (0.03, 0.045, 0.03), 0.8)), lambda p, r: robe_weights(p, r, LONG))
    # Pale over-robe with hanging sleeves
    over = Clay((-62, -45, 8), (62, 45, 162), 0.62)
    over.add(flare([(10, 29.5), (34, 26.4), (62, 21.6), (86, 17.6), (99, 15.4)], (9, 0.95, 11), 3.0))
    top = Clay((-62, -45, 8), (62, 45, 162), 0.62)
    top.f[:] = resample(base, top)
    top.add(cone((0, 1.4, 146), (0, 1.0, 158), 9.6, 8.0), 5)
    top.grow(2.0).push(lambda x, y, z: 0.7 * noise(x, y, z * 0.3, 7, 6) + 0.3 * np.sin(z * 0.5 + x * 0.4 + 3 * noise(x, y, z, 12, 4)))
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        m = mix(e, w, 0.94)
        top.add(cone(mix(e, w, 0.0), m, 5.4, 7.8), 4)
        for q in (0.45, 0.65, 0.82, 0.94):                   # a long drop of cloth under the wrist
            a = mix(e, w, q)
            top.add(cone(a, a + arr(0, 0, -27 * (q - 0.3)), 4.6, 2.6, ((0, 1, 0), 0.8)), 3)
    top.both(lambda x, y, z: 95 - z - 30 * step01(24, 27, np.abs(x)))
    over.merge(top, 3)
    over.shell(1.1)
    ax = over.axes()
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        d = (w - e) / np.linalg.norm(w - e)
        q = mix(e, w, 0.985)
        d2 = np.array([d[0], d[1], 0], F) / math.hypot(d[0], d[1])
        over.f = np.where((ax[1] * side_of(s) > 30) & (ax[3] > 60), np.maximum(over.f, (ax[1] - q[0]) * d2[0] + (ax[2] - q[1]) * d2[1]), over.f).astype(F)
    over.both(lambda x, y, z: 10.5 + 1.1 * np.sin(np.arctan2(x, y) * 7 + 1) - z)
    over.both(lambda x, y, z: np.where((z < 90) & (y < 0), 1.6 + step01(90, 10, z) * 6.0 - np.abs(x), -9))

    def waves(c, x, y, z, n, b):
        a = np.arctan2(x, y)
        hem = z - 10.5 - 1.1 * np.sin(a * 7 + 1)
        t = step01(13.0, 12.2, hem) * step01(0.5, 0.9, np.abs(np.sin(a * 11 + 0.0)) * 5 - (hem - 3) * 0.55 + 1.2 * np.sin(hem * 1.6))
        t = np.maximum(t, step01(1.6, 1.2, hem))
        return mix(c, np.array(SEA, F)[None] * (1 + 0.5 * np.clip(b, -1, 1))[:, None], (0.9 * t * (np.abs(x) < 34))[:, None])
    fig.piece("over", "Cloth", over, 12000, dye(PALE, 1.3, 0.35, 0.22, 11, 3, (30, (0.10, 0.11, 0.075), 0.7), waves), lambda p, r: robe_weights(p, r, LONG, True))
    # Narrow mantle of overlapping shell plates
    for i, (z, r, tilt) in enumerate(((133, 25.5, 0), (141.5, 22.0, 0), (150, 16.5, 0))):
        c = Clay((-36, -28, z - 11), (36, 28, z + 9), 0.45)
        c.add(turned([(r + 2.6, -8), (r + 1.6, -4), (r - 2.5, 2), (r - 7, 6)], (0, 0.4, z), None, 0.76)).shell(1.2)
        n = 15 - 2 * i
        c.both(lambda x, y, z1, n=n, z=z, i=i: z - 6.6 + 3.2 * np.abs(np.sin(np.arctan2(x, y + 0.4) * n / 2 + i)) ** 0.7 * -1 + 3.0 - z1)
        c.push(lambda x, y, z1, n=n, i=i: 0.35 * np.sin(np.arctan2(x, y) * n * 4))
        fig.piece("scales_%d" % i, "Bone", c, 1700, dye(BONE, 1.35, 0.35, 0.2, 5, 4 + i), mantle_weights)
    # Stole
    st = Clay((-16, -34, 40), (16, -6, 152), 0.45)
    for k in (1, -1):
        st.add(path([(6.6 * k, -13.5, 148), (7.2 * k, -15.4, 130), (7.0 * k, -15.8, 104), (7.8 * k, -20.6, 78), (8.6 * k, -26.0, 48)], [3.0, 3.1, 3.2, 3.5, 3.9]))
    mid = lambda z: np.interp(z, (48, 78, 104, 130, 148), (-26.0, -20.6, -16.4, -15.8, -14.2)).astype(F)
    st.both(lambda x, y, z: np.abs(y - mid(z) + 0.4) - 0.6)
    st.both(lambda x, y, z: np.maximum(48 + 0.8 * np.abs(np.abs(x) - 8.6) - z, z - 134))

    def signs(c, x, y, z, n, b):
        q = np.abs(np.abs(x) - np.interp(z, (48, 78, 104, 148), (8.6, 7.8, 7.0, 6.6)))
        ring = np.abs(np.sqrt(q ** 2 + ((z % 11) - 5.5) ** 2) - 1.9)
        t = np.maximum(step01(0.55, 0.3, ring), step01(2.7, 2.9, q))
        return mix(c, np.array((0.62, 0.50, 0.26), F)[None], (t * 0.9)[:, None])
    fig.piece("stole", "Cloth", st, 1500, dye(SEA, 1.6, 0.5, 0.15, 5, 3, None, signs), lambda p, r: robe_weights(p, r, LONG))
    # Shell hood: a long spire that leans back, ribbed, open to the mask
    hood = Clay((-18, -20, 148), (18, 36, 226), 0.45)
    hood.add(egg((0, 0.6, 171), (10.6, 12.0, 13.6)))
    hood.add(path([(0, 2, 176), (0, 6.0, 190), (0, 12.5, 203), (0, 20.5, 213), (0, 28, 219)], [9.6, 7.8, 5.4, 3.2, 0.9]), 5)
    hood.add(cone((0, 2, 152), (0, 1, 162), 10.6, 9.6), 4)
    hood.push(lambda x, y, z: 0.75 * np.abs(np.sin(np.arctan2(x, y - np.interp(z, (165, 190, 203, 219), (1, 6, 12.5, 28))) * 5.0)) - 0.3 + 0.28 * np.sin(z * 1.15 + y * 0.6))
    hood.shell(1.3)
    hood.cut(egg((0, -13.0, 168.5), (7.9, 11.4, 11.8)), 1.0)
    hood.both(lambda x, y, z: 151 + 1.4 * np.abs(np.sin(np.arctan2(x, y) * 5)) - z)

    def bands(c, x, y, z, n, b):
        t = step01(0.35, 0.8, np.sin((z + y * 0.5) * 0.42)) * step01(176, 186, z)
        return mix(c, np.array((0.20, 0.105, 0.075), F)[None], (t * 0.65)[:, None])
    fig.piece("hood", "Bone", hood, 5000, dye(BONE, 1.35, 0.30, 0.25, 7, 9, None, bands), hood_only_head)
    # Mask: long, still, two slits
    mask = Clay((-11, -18, 152), (11, 4, 184), 0.32)
    mask.add(egg((0, -2.5, 169), (7.2, 9.4, 12.2))).add(cone((0, -9.4, 166), (0, -10.4, 156.5), 3.6, 1.7), 3)
    mask.add(cone((0, -11.4, 176), (0, -12.6, 163.5), 0.7, 0.9), 1.4)
    for k in (1, -1):
        mask.add(cone((1.2 * k, -11.2, 173.4), (5.8 * k, -8.0, 175.2), 0.8, 0.5), 1.0)
        for z in (161.4, 159.6):
            mask.cut(cone((0.8 * k, -13.4, z), (2.0 * k, -12.8, z + 0.5), 0.26), 0.15)
    mask.shell(1.4)
    for k in (1, -1):
        mask.cut(cone((1.7 * k, -11.6, 170.2), (4.9 * k, -9.2, 171.4), 1.15, 0.8), 0.35)
    fig.piece("mask", "Bone", mask, 3000, dye((0.62, 0.58, 0.48), 1.2, 0.22, 0.10, 4), rigid("head"), small=1.8)
    eyes = Clay((-8, -13, 166), (8, 0, 176), 0.4)
    for k in (1, -1):
        eyes.add(egg((3.2 * k, -8.9, 170.8), (2.5, 1.2, 1.4), (0, 0, 32 * k)))
    fig.piece("eyes", "Teal", eyes, 200, dye((0.10, 0.80, 0.62), spots=0.2, scale=3), rigid("head"))
    # Cord with hanging shells
    b = belt(J, 101, 17.2, 0.55, 1.1, 0.80, -1.9)
    b.push(lambda x, y, z: 0.3 * np.sin(np.arctan2(x, y) * 40 + z * 2))
    fig.piece("cord", "Cloth", b, 1100, dye((0.42, 0.31, 0.13), 1.6, 0.4, 0.2, 4), limbs)
    rig.chain("sash_shells", "pelvis", [(-13, -13, 100), (-14.5, -17.5, 84), (-15.5, -21, 66)])
    c = Clay((-24, -30, 58), (-6, -6, 104), 0.38)
    c.add(path([(-13, -14, 100), (-14.5, -18.6, 84), (-15.5, -22, 68)], [0.5, 0.5, 0.5]))
    for i, q in enumerate(((-13.6, -16.4, 92), (-14.6, -19.0, 83), (-15.2, -20.8, 75), (-15.6, -22.4, 66))):
        r = 2.4 + 0.45 * i
        c.add(cone(arr(*q) + arr(0, 0, r), arr(*q) - arr(0, 0, r * 1.2), 0.6, r, ((0, 1, 0), 0.6)), 0.3)
    fig.piece("shells", "Bone", c, 900, dye((0.55, 0.42, 0.33), 1.4, 0.35, 0.2, 4), lambda p, r: {"sash_shells_1": 1 - step01(87, 81, p[:, 2]), "sash_shells_2": step01(87, 81, p[:, 2])})
    return fig


def hood_only_head(p, rig):
    low = step01(161, 153, p[:, 2])
    one = np.ones(len(p), F)
    return blend_weights({"head": one}, {"spine_05": one * 0.5, "neck_01": one * 0.5}, low)


def usher():
    """Brass Usher: a clockwork doorman, drowned at its post. Drum body, lamp-slit cylinder for a head, the rags of a uniform coat."""
    rig = Rig()
    J = rig.at
    fig = Figure("SK_Usher", rig)
    ring_chains(rig, "robe", 8, SHORT)
    PT = patina(amount=1.0, seed=6, old=0.34)
    DARK = dye((0.105, 0.105, 0.110), 1.8, 0.4, 0.3, 5)
    COAT, TRIM = (0.090, 0.022, 0.030), (0.45, 0.30, 0.10)
    # Dark frame: limbs as rods, joints as balls
    frame = Clay((-62, -42, 2), (62, 36, 160), 0.5)
    frame.add(cone((0, 0, 98), (0, 1, 128), 7.0, 8.5)).add(egg((0, 0, 95), (15.5, 10.5, 8)), 2)
    frame.add(cone((0, 1, 146), (0, 0.6, 160), 5.2, 4.6), 1)
    for z in (104, 108, 112, 116):
        frame.add(hoop((0, 0, z), 9.0, 1.5, None, 0.9))
    for s in "lr":
        q = {n: J[n + "_" + s] for n in ("upperarm", "lowerarm", "hand", "thigh", "calf", "foot")}
        frame.add(cone(q["upperarm"], q["lowerarm"], 3.0)).add(cone(q["lowerarm"], q["hand"], 2.7))
        frame.add(cone(q["thigh"], q["calf"], 3.6)).add(cone(q["calf"], q["foot"], 3.0))
        for n, r in (("upperarm", 7.4), ("lowerarm", 5.2), ("hand", 3.7), ("thigh", 8.0), ("calf", 6.4), ("foot", 5.0)):
            frame.add(egg(q[n], (r, r, r)))
        frame.add(cone((0, 1, 143), q["upperarm"], 4.0))
    fig.piece("frame", "Steel", frame, 5200, DARK, limbs)
    for s in "lr":
        k = side_of(s)
        q = {n: J[n + "_" + s] for n in ("upperarm", "lowerarm", "hand", "thigh", "calf", "foot", "ball")}
        ring = lambda *ts: tuple((t, r, 0.6) for t, r in ts)
        tube_at(fig, "arm_" + s, "Brass", mix(q["upperarm"], q["lowerarm"], 0.22), mix(q["upperarm"], q["lowerarm"], 0.86), [(5.0, 0), (6.6, 0.12), (6.8, 0.75), (5.0, 1)], 900, PT,
                side_only(s, "upperarm", "upperarm_twist_01", "upperarm_twist_02"), bands=ring((0.14, 6.7), (0.74, 6.9)))
        tube_at(fig, "fore_" + s, "Brass", mix(q["lowerarm"], q["hand"], 0.14), mix(q["lowerarm"], q["hand"], 0.93), [(5.4, 0), (7.2, 0.14), (6.4, 0.6), (6.0, 0.86), (7.4, 1)], 1100, PT,
                side_only(s, "lowerarm", "lowerarm_twist_01", "lowerarm_twist_02"), bands=ring((0.15, 7.2), (0.62, 6.5), (0.96, 7.3)))
        tube_at(fig, "thighcan_" + s, "Brass", mix(q["thigh"], q["calf"], 0.24), mix(q["thigh"], q["calf"], 0.88), [(7.0, 0), (8.8, 0.1), (8.0, 0.8), (6.0, 1)], 900, PT,
                side_only(s, "thigh", "thigh_twist_01", "thigh_twist_02"), bands=ring((0.12, 8.8), (0.78, 8.1)))
        tube_at(fig, "shin_" + s, "Brass", mix(q["calf"], q["foot"], 0.13), mix(q["calf"], q["foot"], 0.90), [(6.0, 0), (7.8, 0.12), (6.8, 0.55), (7.0, 0.8), (9.0, 1)], 1100, PT,
                side_only(s, "calf", "calf_twist_01", "calf_twist_02"), bands=ring((0.14, 7.8), (0.56, 6.9), (0.97, 9.0)))
        b = foot(J, s, 1.34)
        b.both(lambda x, y, z, a=q["foot"]: z - 13.5)
        b.push(lambda x, y, z: 0.5 * step01(0.75, 0.95, np.sin(y * 0.9)))
        fig.piece("boot_" + s, "Brass", b, 1100, PT, limbs)
        fig.piece("hand_" + s, "Steel", hand(J, s, 1.34), 1900, dye((0.15, 0.145, 0.14), 1.8, 0.4, 0.2, 3), lambda p, r: r.skin(p))
        # Epaulette with a fringe
        e = Clay(q["upperarm"] - 17, q["upperarm"] + 17, 0.42)
        o = q["upperarm"] + arr(1.6 * k, 0, 1.0)
        e.add(egg(o, (11.0, 11.4, 9.0))).shell(1.5)
        e.both(lambda x, y, z: o[2] + 1.0 - 0.28 * (x - o[0]) * k - z)
        e.add(hoop(o + arr(0, 0, 1.4), 11.2, 0.9, (0, 16 * k, 0), 1.03), 0.4)
        e.add(egg(o + arr(0, 0, 9.2), (2.2, 2.2, 1.8)), 0.4)
        fig.piece("epaulette_" + s, "Brass", e, 1200, patina((0.62, 0.42, 0.14), amount=0.4), lambda p, r, s=s: {"clavicle_" + s: np.full(len(p), 0.6, F), "upperarm_" + s: np.full(len(p), 0.4, F)})
        f = Clay(q["upperarm"] - 19, q["upperarm"] + 19, 0.42)
        for i in range(22):
            a = math.tau * i / 22
            pt = o + arr(11.2 * math.cos(a), 11.5 * math.sin(a), 0.6 - 0.28 * 11.2 * math.cos(a) * k)
            f.add(cone(pt, pt + arr(1.6 * math.cos(a), 1.6 * math.sin(a), -6.2), 1.05, 0.85))
        fig.piece("fringe_" + s, "Cloth", f, 1500, dye(TRIM, 1.6, 0.4, 0.2, 3), lambda p, r, s=s: {"clavicle_" + s: np.full(len(p), 0.4, F), "upperarm_" + s: np.full(len(p), 0.6, F)})
    # Drum of a chest: riveted boiler with a pressure dial
    drum = Clay((-28, -24, 112), (28, 26, 160), 0.48)
    drum.add(turned([(10, 118), (16.4, 121), (18.6, 128), (19.0, 141), (16.0, 149), (9.6, 153)], (0, 0, 0), None, 0.86)).shell(1.6)
    for z, r in ((123, 17.6), (141, 19.2), (149, 16.2)):
        drum.add(hoop((0, 0, z), r, 1.0, None, 0.86), 0.4)
    bolts(drum, [(math.sin(a) * 19.2, -math.cos(a) * 16.6, 138.3) for a in np.linspace(0, math.tau, 21)[:-1]], 0.9)
    drum.add(hoop((0, -16.8, 131), 6.0, 1.2, (90, 0, 0), 1, 1.2), 0.5)
    for k in (1, -1):
        drum.add(path([(7 * k, 13, 150), (8.5 * k, 20, 145), (8.5 * k, 20.5, 128), (7 * k, 14, 121)], [1.7] * 4), 0.5)
    drum.add(hoop((0, 0.4, 153.5), 8.4, 1.4, None, 1, 1.3), 0.5)
    fig.piece("drum", "Brass", drum, 4800, PT, lambda p, r: r.skin(p, only=("spine_03", "spine_04", "spine_05")))
    dial = Clay((-8, -20, 123), (8, -11, 139), 0.35)
    dial.add(egg((0, -16.2, 131), (5.6, 1.6, 5.6)))
    hand_ = lambda c, x, y, z, n, b: mix(c, np.array((0.01, 0.01, 0.01), F)[None], np.maximum(step01(0.55, 0.35, np.abs((x) * 0.8 + (z - 131) * 0.6)) * ((x * -0.6 + (z - 131) * 0.8) > -1),
                                         step01(0.6, 0.35, np.abs(np.sqrt(x * x + (z - 131) ** 2) - 4.4)) * (np.sin(np.arctan2(x, z - 131) * 12) > 0.2))[:, None])
    fig.piece("dial", "Amber", dial, 300, dye((0.95, 0.50, 0.16), spots=0.15, scale=4, extra=hand_), rigid("spine_04"))
    # Head: a slotted cylinder with a flat doorman's cap
    head = Clay((-20, -22, 154), (20, 20, 204), 0.42)
    head.add(turned([(8.2, 158), (10.6, 160), (10.8, 185), (10.0, 187)], (0, -0.5, 0))).shell(1.4)
    for i in range(5):                                       # upright slits in front
        a = (i - 2) * 0.33
        head.cut(block((math.sin(a) * 10.6, -0.5 - math.cos(a) * 10.6, 171), (0.85, 2.4, 6.6), (0, 0, math.degrees(a)), 0.5), 0.2)
    head.add(hoop((0, -0.5, 162.2), 10.8, 0.8), 0.3).add(hoop((0, -0.5, 180.4), 10.9, 0.8), 0.3)
    for k in (1, -1):
        head.add(rod((11.6 * k, -0.5, 171), 3.2, 1.8, (0, 90, 0), 0.6), 0.4).add(egg((13.8 * k, -0.5, 171), (1.3, 1.3, 1.3)))
    fig.piece("head", "Brass", head, 3400, patina(amount=0.6, seed=9), rigid("head"), small=1.4)
    cap = Clay((-20, -24, 180), (20, 20, 206), 0.42)
    cap.add(turned([(11.4, 183), (11.7, 186), (11.9, 192.5), (12.6, 195), (12.0, 196.4)], (0, -0.5, 0)))
    cap.add(egg((0, -11.0, 184.4), (10.0, 7.0, 1.1), (14, 0, 0)), 0.5)

    def cap_band(c, x, y, z, n, b):
        t = np.maximum(step01(0.5, 0.2, np.abs(z - 188) - 1.0), step01(0.4, 0.2, np.abs(z - 195.4) - 0.5))
        return mix(c, np.array(TRIM, F)[None], t[:, None])
    fig.piece("cap", "Cloth", cap, 1500, dye(COAT, 1.7, 0.45, 0.2, 6, 3, None, cap_band), rigid("head"), small=1.2)
    glow = Clay((-10, -10, 160), (10, 9, 184), 0.5)
    glow.add(turned([(8.0, 163), (8.6, 171), (8.0, 180)], (0, -0.5, 0)))
    fig.piece("glow", "Amber", glow, 300, dye((1.0, 0.46, 0.12), spots=0.35, scale=6), rigid("head"))
    # What is left of the coat: a torn skirt, open in front, and its belt
    coat = Clay((-45, -45, 44), (45, 45, 106), 0.52)
    coat.add(flare([(48, 27.0), (74, 23.4), (92, 20.0), (102, 18.0)], (9, 1.15, 9), 1.0)).shell(1.2)
    coat.both(lambda x, y, z: 53 + 5.0 * noise(np.arctan2(x, y) * 6, 0 * x, 0 * x, 1.0, 4) + 3 * np.abs(np.sin(np.arctan2(x, y) * 8)) - z)
    coat.both(lambda x, y, z: np.where((y < 0), 4.0 + step01(100, 50, z) * 13.0 - np.abs(x), -9))
    coat.cut(cone((14, 20, 62), (18, 24, 44), 2.2, 4.0), 0.4)

    def braid(c, x, y, z, n, b):
        front = np.abs(x) - (4.0 + step01(100, 50, z) * 13.0)
        return mix(c, np.array(TRIM, F)[None], (step01(2.6, 2.2, front) * (y < 0) * step01(0.4, 0.8, front))[:, None])
    fig.piece("coat", "Cloth", coat, 4000, dye(COAT, 1.7, 0.4, 0.3, 8, 4, (70, (0.035, 0.045, 0.030), 0.7), braid), lambda p, r: robe_weights(p, r, SHORT))
    fig.piece("belt", "Leather", belt(J, 102, 18.6, 1.2, 1.2, 0.86, -1.0), 1000, dye((0.05, 0.030, 0.02), 1.9, 0.5, 0.2, 5), limbs)
    keys = Clay((-28, -20, 70), (-14, 0, 104), 0.35)
    rig.chain("lantern_keys", "pelvis", [(-19.5, -8.5, 100), (-21.5, -10, 78)])
    keys.add(hoop((-20.0, -9.6, 94), 4.2, 0.55, (0, 70, 20)))
    for i in range(4):
        x, y = -20.6 - 0.4 * i, -13.2 + 2.0 * i
        keys.add(cone((x, y, 90), (x - 0.6, y, 78 + 1.5 * i), 0.55)).add(block((x - 0.6, y + 1.0, 79.5 + 1.5 * i), (0.4, 1.3, 1.6)), 0.1).add(hoop((x, y, 91), 1.4, 0.45, (0, 90, 0)))
    fig.piece("keys", "Steel", keys, 900, dye((0.26, 0.24, 0.20), 1.6, 0.4, 0.2, 3), rigid("lantern_keys_1"))
    return fig


def chime():
    """Chime Tender: a small stooped ringer in a round cloak, a smooth shell where a face should be, bells hung from a yoke."""
    rig = Rig()
    J = rig.at
    fig = Figure("SK_Chime", rig)
    ring_chains(rig, "robe", 8, LONG)
    for s in "lr":
        w, e = J["hand_" + s], J["lowerarm_" + s]
        rig.chain("sleeve_" + s, "lowerarm_" + s, [mix(e, w, 0.92) + arr(0, 0, -2), mix(e, w, 0.92) + arr(0, 0, -13)])
    MOSS, RUST, BONE = (0.055, 0.095, 0.085), (0.30, 0.115, 0.035), (0.56, 0.47, 0.36)
    base = torso(J, 1.0, belly=3.0)
    for s in "lr":
        fig.piece("hand_" + s, "Skin", hand(J, s, 1.02), 1900, dye((0.33, 0.36, 0.34), 1.2, 0.55, 0.15, 3), lambda p, r: r.skin(p), small=1.2)
        fig.piece("boot_" + s, "Leather", foot(J, s, 1.08), 500, dye((0.06, 0.045, 0.03), 1.7, 0.5, 0.2, 8), limbs)
    robe = Clay((-62, -45, 5), (62, 45, 160), 0.62)
    robe.add(flare([(8, 32.0), (34, 29.5), (62, 25.0), (86, 20.0), (99, 17.2)], (9, 1.15, 11), 4.0))
    top = Clay((-62, -45, 5), (62, 45, 160), 0.62)
    top.f[:] = resample(base, top)
    top.grow(2.0).push(lambda x, y, z: 0.8 * noise(x, y, z * 0.35, 8, 6) + 0.35 * np.sin(z * 0.55 + 3 * noise(x, y, z, 12, 4)))
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        top.add(cone(e, mix(e, w, 0.93), 6.0, 8.4), 4).add(cone(mix(e, w, 0.6) + arr(0, 0, -3), mix(e, w, 0.93) + arr(0, 0, -6.5), 5.0, 6.6), 5)
    top.both(lambda x, y, z: 95 - z - 30 * step01(24, 27, np.abs(x)))
    robe.merge(top, 3)
    ROUND = Clay((-42, -34, 104), (42, 36, 166), 0.55)
    for s in "lr":
        a, e = J["upperarm_" + s], J["lowerarm_" + s]
        ROUND.add(cone((0, 0.6, 149), a, 10.0, 10.2), 6).add(cone(a, mix(a, e, 0.66), 10.2, 12.4), 6)
    ROUND.add(egg((0, 2.5, 128), (23, 20.5, 26)), 9).add(cone((0, 2.0, 148), (0, 1.0, 156), 10.5, 9.2), 5)
    ROUND.add(egg((0, -2.5, 131), (20, 17.5, 22)), 7)
    ROUND.push(lambda x, y, z: 1.0 * np.sin(np.arctan2(x, -y) * 9 + 2 * noise(x, y, z, 14, 3)) * step01(150, 122, z))
    under_cloak = ROUND.copy()
    for s in "lr":                                           # the sleeves below it stay as they are
        under_cloak.add(cone(J["upperarm_" + s], J["hand_" + s], 11.5, 14.0), 2)
    tuck(robe, under_cloak, lambda x, y, z: 119 + 0 * x, 2.0)
    robe.shell(1.2)
    ax = robe.axes()
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        d = (w - e) / np.linalg.norm(w - e)
        q = mix(e, w, 0.97)
        robe.f = np.where((ax[1] * side_of(s) > 30) & (ax[3] > 78), np.maximum(robe.f, (ax[1] - q[0]) * d[0] + (ax[2] - q[1]) * d[1] + (ax[3] - q[2]) * d[2]), robe.f).astype(F)
    robe.both(lambda x, y, z: 8.0 + 1.4 * np.sin(np.arctan2(x, y) * 6 + 1) + 1.0 * np.sin(np.arctan2(x, y) * 17) - z)

    def patches(c, x, y, z, n, b):
        a = np.arctan2(x, y)
        q = step01(0.35, 0.42, noise(a * 3, z / 16, 0 * z, 1.0, 5))
        c = mix(c, np.array((0.085, 0.070, 0.040), F)[None] * (1 + 0.3 * b)[:, None], (q * (z < 96) * 0.85)[:, None])
        return mix(c, np.array(RUST, F)[None], (step01(5.0, 4.4, np.abs(z - 21)) * step01(0.0, 0.3, np.sin(a * 22 + np.sign(z - 21) * 1.5)))[:, None])
    fig.piece("robe", "Cloth", robe, 11000, dye(MOSS, 1.6, 0.4, 0.28, 11, 3, (24, (0.035, 0.035, 0.022), 0.8), patches), lambda p, r: robe_weights(p, r, LONG, True))
    # Round cloak and hood
    cloak = ROUND
    cloak.shell(1.3)
    low = lambda x, y, z: 118 - 0.05 * np.abs(x) + 1.6 * np.sin(np.arctan2(x, y) * 13)
    cloak.both(lambda x, y, z: low(x, y, z) - z)
    hem = lambda c, x, y, z, n, b: mix(c, np.array(RUST, F)[None] * (1 + 0.4 * b)[:, None], (step01(3.6, 3.1, z - low(x, y, z)))[:, None])
    fig.piece("cloak", "Cloth", cloak, 5000, dye((0.075, 0.060, 0.040), 1.7, 0.4, 0.25, 9, 8, None, hem), mantle_weights)
    hood = Clay((-19, -20, 148), (19, 26, 194), 0.45)
    hood.add(egg((0, 1.6, 171), (12.6, 13.6, 14.4))).add(egg((0, 2.6, 158), (13.2, 12.2, 9.5)), 5)
    hood.push(lambda x, y, z: 0.6 * np.sin(y * 0.9 - z * 0.5 + 2.2 * noise(x, y, z, 9, 2)) * step01(-6, 4, y))
    hood.shell(1.3)
    hood.cut(egg((0, -14.5, 169.0), (9.4, 11.0, 11.4)), 1.0)
    hood.both(lambda x, y, z: 151 - z)
    fig.piece("hood", "Cloth", hood, 3200, dye((0.075, 0.060, 0.040), 1.7, 0.4, 0.2, 8, 9), hood_only_head)
    # A scallop without eyes, one seam of light across it
    mask = Clay((-13, -20, 154), (13, 4, 186), 0.35)
    mask.add(egg((0, -4.5, 169.5), (9.2, 9.4, 11.6)))
    mask.push(lambda x, y, z: 0.55 * np.abs(np.cos(np.arctan2(x, z - 156.0) * 11)) * step01(158, 163, z) + 0.12 * np.sin(np.sqrt(x * x + (z - 156) ** 2) * 2.4))
    mask.shell(1.4)
    mask.cut(path([(-8.0, -9.4, 168.2), (-4, -12.4, 170.6), (0, -13.6, 171.4), (4, -12.4, 170.6), (8.0, -9.4, 168.2)], [0.5, 0.7, 0.8, 0.7, 0.5]), 0.2)
    mask.both(lambda x, y, z: y + 1.0)
    rays = lambda c, x, y, z, n, b: mix(c, np.array((0.36, 0.14, 0.09), F)[None], (0.5 * step01(0.2, 0.9, np.sin(np.sqrt(x * x + (z - 156) ** 2) * 0.95)))[:, None])
    fig.piece("mask", "Bone", mask, 3200, dye(BONE, 1.25, 0.25, 0.12, 4, 5, None, rays), rigid("head"), small=1.6)
    seam = Clay((-10, -15, 164), (10, -2, 175), 0.4)
    seam.add(path([(-7.0, -8.0, 168.4), (-3.6, -10.6, 170.4), (0, -11.9, 171.4), (3.6, -10.6, 170.4), (7.0, -8.0, 168.4)], [1.0] * 5))
    fig.piece("seam", "Amber", seam, 160, dye((1.0, 0.52, 0.16), spots=0.2, scale=3), rigid("head"))
    # Yoke across the shoulders, a bell swinging from each end and a row of small ones between
    yoke = Clay((-44, 0, 140), (44, 30, 176), 0.45)
    ends = [(-37, 14.0, 160), (-18, 16.5, 158), (0, 17.2, 157), (18, 16.5, 158), (37, 14.0, 160)]
    yoke.add(path([tuple(q) for q in kc.curve(ends, 16)], [1.9 + 0.7 * math.sin(math.pi * i / 15) for i in range(16)]))
    yoke.add(cone((-6, 15, 157), (-7, 9, 151), 1.5), 1).add(cone((6, 15, 157), (7, 9, 151), 1.5), 1)
    yoke.push(lambda x, y, z: 0.25 * noise(x * 0.3, y, z, 2.5, 3))
    fig.piece("yoke", "Leather", yoke, 900, dye((0.13, 0.078, 0.040), 1.8, 0.4, 0.3, 4), lambda p, r: r.skin(p, only=("spine_05", "spine_04")))
    def bell_at(name, x, y, z, k, bone):
        rig.chain(name, bone, [(x, y, z), (x, y, z - 15 * k)])
        c = Clay((x - 9 * k, y - 9 * k, z - 21 * k), (x + 9 * k, y + 9 * k, z + 3), 0.34 if k > 0.7 else 0.3)
        c.add(cone((x, y, z), (x, y, z - 6 * k), 0.5 * max(k, 0.7)))
        c.add(turned([(7.4 * k, -18 * k), (7.0 * k, -16.6 * k), (5.0 * k, -12.5 * k), (4.2 * k, -8 * k), (3.0 * k, -5.4 * k), (0.8 * k, -4.4 * k)], (x, y, z)))
        c.cut(turned([(6.2 * k, -19 * k), (5.8 * k, -16.6 * k), (3.9 * k, -12.5 * k), (3.0 * k, -8 * k), (1.0 * k, -6.6 * k)], (x, y, z)))
        c.add(hoop((x, y, z - 15.4 * k), 6.3 * k, 0.45 * k), 0.2).add(egg((x, y, z - 17.6 * k), (1.5 * k,) * 3)).add(cone((x, y, z - 7 * k), (x, y, z - 17 * k), 0.4 * k))
        fig.piece(name, "Brass", c, int(1300 * k), patina((0.62, 0.40, 0.13), amount=0.45), rigid(name + "_1"))
    bell_at("chain_bell_a", -36, 14.0, 158.5, 1.05, "spine_05")
    bell_at("chain_bell_b", 36, 14.0, 158.5, 1.05, "spine_05")
    for i, x in enumerate((-25, 25)):
        bell_at("chain_small_%d" % i, x, 16.0, 157.0, 0.62, "spine_05")
    b = belt(J, 100, 19.6, 0.9, 1.1, 0.88, -2.4)
    fig.piece("belt", "Leather", b, 1000, dye((0.11, 0.058, 0.028), 1.9, 0.5, 0.2, 5), limbs)
    return fig


def lampwright():
    """The Lampwright: a giant smith of lamps. Great bare arms, a scorched apron, chains, and a burning cage where his head was."""
    rig = Rig()
    J = rig.at
    fig = Figure("SK_Lampwright", rig)
    ring_chains(rig, "robe", 8, SHORT)
    HIDE, SKIN, SOOT = (0.105, 0.052, 0.024), (0.245, 0.165, 0.125), (0.020, 0.018, 0.017)
    body = torso(J, 1.42, 1.16, belly=6.0)
    for s in "lr":
        a, e, w = J["upperarm_" + s], J["lowerarm_" + s], J["hand_" + s]
        body.add(egg(a + arr(1.5 * side_of(s), 0, 0.5), (11.6, 11.2, 11.6)), 5).add(egg(mix(e, w, 0.35) + arr(0, 0, 0.6), (9.0, 7.6, 7.4)), 5)
    body.add(egg((0, 9, 148), (17, 9.5, 10)), 8)              # a hump of muscle behind the neck
    bare = body.copy()
    bare.both(lambda x, y, z: np.where(np.abs(x) < 27, 118 - z, np.where(z < 80, 9, -9)))
    bare.push(lambda x, y, z: 0.35 * noise(x, y, z, 5, 3) + 0.22 * np.sin(np.arctan2(y, z - 140) * 9 + x * 0.4) * step01(24, 34, np.abs(x)))

    def burns(c, x, y, z, n, b):
        t = step01(26, 62, np.abs(x)) * 0.75 + 0.35 * np.clip(fbm(x, y, z, 9, 4), 0, 1)
        c = mix(c, np.array(SOOT, F)[None], np.clip(t, 0, 0.9)[:, None])
        scar = step01(0.10, 0.04, np.abs(noise(x, y, z, 10, 8))) * step01(0.1, 0.4, noise(x, y, z, 22, 2))
        return mix(c, np.array((0.42, 0.13, 0.07), F)[None], (scar * 0.7)[:, None])
    fig.piece("bare", "Skin", bare, 8000, dye(SKIN, 1.35, 0.45, 0.25, 9, 2, None, burns), limbs)
    legs = cloth(body, 1.6, 1.1, 4.0, crease=0.9)
    legs.both(lambda x, y, z: np.maximum(np.maximum(15 - z, z - 121), np.where(z > 84, np.abs(x) - 27, -9)))
    fig.piece("legs", "Cloth", legs, 5000, dye((0.040, 0.036, 0.034), 1.7, 0.45, 0.25, 9, 3, (40, (0.055, 0.045, 0.030), 0.7)), limbs)
    for s in "lr":
        k = side_of(s)
        fig.piece("boot_" + s, "Leather", foot(J, s, 1.55), 1100, dye((0.050, 0.032, 0.022), 1.9, 0.45, 0.25, 7), limbs)
        a = J["foot_" + s]
        toe, b = foot(J, s, 1.64), J["ball_" + s]
        toe.both(lambda x, y, z: np.maximum(y - b[1] + 1.0 + z * 0.3, 1.0 - z))
        toe.add(hoop((a[0], a[1] + 0.6, 17), 9.4, 1.0, None, 1.05, 2.4))
        fig.piece("toe_" + s, "Steel", toe, 900, dye((0.13, 0.115, 0.105), 1.8, 0.4, 0.3, 5), limbs)
        fig.piece("hand_" + s, "Leather", hand(J, s, 1.72), 2200, dye((0.075, 0.042, 0.024), 1.9, 0.45, 0.25, 4), lambda p, r: r.skin(p), small=1.1)
        e, w = J["lowerarm_" + s], J["hand_" + s]
        tube_at(fig, "gauntlet_" + s, "Leather", mix(e, w, 0.42), mix(e, w, 1.0), [(9.4, 0), (8.4, 0.35), (7.0, 0.85), (6.4, 1.0)], 1300, dye((0.085, 0.046, 0.025), 1.9, 0.45, 0.3, 6),
                side_only(s, "lowerarm", "lowerarm_twist_01", "lowerarm_twist_02"), wall=1.6)
        tube_at(fig, "irons_" + s, "Steel", mix(e, w, 0.46), mix(e, w, 0.92), [(9.8, 0), (9.6, 0.1), (9.3, 0.18)], 900, dye((0.17, 0.155, 0.14), 1.8, 0.4, 0.3, 4),
                side_only(s, "lowerarm", "lowerarm_twist_01", "lowerarm_twist_02"), wall=1.0, bands=((0.10, 9.6, 1.0), (0.62, 8.5, 1.0), (0.98, 7.6, 1.0)))
    # Apron: bib and skirt
    bib = Clay((-34, -44, 92), (34, 34, 162), 0.6)
    bib.f[:] = resample(body, bib)
    bib.grow(3.4).push(lambda x, y, z: 0.5 * noise(x, y, z, 8, 3)).shell(1.7)
    bib.both(lambda x, y, z: np.maximum(np.maximum(y + 1.0, 94 - z), np.maximum(z - 146 + 0.004 * x * x, np.abs(x) - 17.5 + 0.10 * (z - 100))))
    scorch = lambda c, x, y, z, n, b: mix(c, np.array(SOOT, F)[None], np.clip(0.9 * step01(0.05, 0.5, fbm(x, y, z, 14, 6)) + step01(4.0, 3.0, np.abs(z - 60)) * 0, 0, 0.85)[:, None])
    fig.piece("bib", "Leather", bib, 2600, dye(HIDE, 1.9, 0.45, 0.25, 9, 4, None, scorch), limbs)
    straps = Clay((-34, -36, 118), (34, 36, 168), 0.6)
    straps.f[:] = resample(body, straps)
    straps.grow(3.0).shell(1.6)
    straps.both(lambda x, y, z: np.maximum(np.abs(np.abs(x) - 13.5 - 0.10 * (z - 145)) - 2.9, 122 - z))
    fig.piece("straps", "Leather", straps, 1500, dye((0.060, 0.034, 0.020), 1.9, 0.45, 0.2, 6), limbs)
    skirt = Clay((-48, -48, 34), (48, 48, 106), 0.55)
    skirt.add(flare([(38, 31.5), (62, 28.5), (92, 25.2), (102, 23.6)], (5, 0.9, 11), 1.0)).shell(1.8)
    skirt.both(lambda x, y, z: 40 + 2.5 * noise(np.arctan2(x, y) * 5, 0 * x, 0 * x, 1, 2) + 14 * (y > 8) - z)
    skirt.both(lambda x, y, z: np.where(y > 6, 3.0 + step01(98, 40, z) * 10 - np.abs(x), -9))
    fig.piece("skirt", "Leather", skirt, 3800, dye(HIDE, 1.9, 0.42, 0.28, 9, 5, (56, SOOT, 0.7), scorch), lambda p, r: robe_weights(p, r, SHORT))
    b = belt(J, 102, 25.4, 1.6, 1.5, 0.92, -2.6)
    fig.piece("belt", "Leather", b, 1300, dye((0.045, 0.028, 0.018), 1.9, 0.5, 0.2, 5), limbs)
    m = Clay((-12, -36, 90), (12, -20, 114), 0.4)
    m.add(hoop((0, -27.4, 102), 6.2, 1.3, (90, 0, 0), 1, 1.2)).add(cone((0, -28, 96), (0, -28, 108), 0.9))
    fig.piece("buckle", "Brass", m, 700, patina(), limbs)
    # Chains crossed over the back and breast
    links = Clay((-40, -44, 96), (40, 40, 168), 0.5)
    ring = [(-20, -13, 154), (-9, -26.5, 138), (6, -29, 121), (21, -19, 107), (27, 1, 103), (17, 21, 111), (0, 26.5, 126), (-14, 25, 143), (-22, 9, 156)]
    loop = kc.curve([tuple(q) for q in ring + ring[:1]], 49)
    for i in range(48):
        q, d = loop[i], (loop[i + 1] - loop[max(i - 1, 0)]).normalized()
        g = float(body.sample(np.array([tuple(q)], F))[0])
        if g < 4.6:                                          # lie on the apron, not in it
            q = q + Vector(body.slope(np.array([tuple(q)], F))[0]) * (4.6 - g)
        out = Vector(body.slope(np.array([tuple(q)], F))[0])
        side = d.cross(out).normalized()
        t = side if i % 2 else out
        a1, a2 = q - d * 1.9, q + d * 1.9
        links.add(path([tuple(a1 + t * 1.6), tuple(a2 + t * 1.6), tuple(a2 - t * 1.6), tuple(a1 - t * 1.6), tuple(a1 + t * 1.6)], [0.75] * 5))
    fig.piece("links", "Steel", links, 6000, dye((0.20, 0.18, 0.16), 1.7, 0.35, 0.25, 4), limbs)
    # Collar and the cage
    col = Clay((-24, -22, 146), (24, 26, 170), 0.5)
    col.add(turned([(17.5, 150), (17.0, 153), (12.5, 158), (12.0, 162)], (0, 2.0, 0), None, 0.92)).shell(1.8)
    col.add(hoop((0, 2.0, 162), 12.2, 1.6), 0.5)
    bolts(col, around(10, 15.6, (0, 2.0, 155.5), 0.92), 1.2)
    fig.piece("collar", "Steel", col, 1800, dye((0.13, 0.12, 0.115), 1.8, 0.4, 0.3, 5), lambda p, r: r.skin(p, only=("spine_05", "neck_01")))
    cage = Clay((-22, -20, 158), (22, 24, 216), 0.45)
    cage.add(turned([(6, 160), (12.4, 162), (13.0, 165), (10, 167)], (0, 1.5, 0)))
    for i in range(8):
        a = math.tau * (i + 0.5) / 8
        dirx, diry = math.sin(a), math.cos(a)
        cage.add(path([(dirx * r, 1.5 + diry * r, z) for r, z in ((11.6, 165), (14.6, 172), (15.4, 181), (13.8, 190), (9.0, 197))], [1.15, 1.1, 1.1, 1.1, 1.0]))
    cage.add(hoop((0, 1.5, 173), 14.9, 0.9)).add(hoop((0, 1.5, 187), 14.7, 0.9))
    cage.add(turned([(13.0, 195), (13.8, 197), (9.0, 202), (5.0, 204), (4.4, 208), (6.0, 209.5), (0.5, 212)], (0, 1.5, 0)), 0.5)
    fig.piece("cage", "Brass", cage, 4200, patina((0.36, 0.23, 0.10), amount=0.5, seed=7), rigid("head"), small=1.1)
    fire = Clay((-14, -12, 162), (14, 16, 200), 0.5)
    fire.add(egg((0, 1.5, 175), (7.6, 7.6, 8.4))).add(cone((0, 1.5, 180), (1.4, 0.5, 193), 5.0, 0.8), 4).add(cone((3.5, 3, 176), (5.4, 4, 188), 3.0, 0.6), 2).add(cone((-3.8, 0, 176), (-5.8, -1, 186), 2.8, 0.6), 2)
    hot = lambda c, x, y, z, n, b: mix(c, np.array((1.0, 0.24, 0.05), F)[None], step01(176, 191, z)[:, None])
    fig.piece("fire", "Amber", fire, 900, dye((1.0, 0.66, 0.26), spots=0.2, scale=5, extra=hot), rigid("head"))
    # Lamps and tools at the belt
    for i, (x, y) in enumerate(((-26.0, -9.5), (26.5, -4.0))):
        rig.chain("lantern_%s" % "ab"[i], "pelvis", [(x, y, 98), (x * 1.08, y * 1.1, 76)])
        lamp_names = len(fig.pieces)
        add_lantern(fig, rig, (x * 1.04, y, 97), "lantern_%s_1" % "ab"[i], 1.15)
        for q in fig.pieces[lamp_names:]:
            q.name += "_" + "ab"[i]
    return fig


def tuck(under, solid, low, gap):
    """Keeps a lower layer this far beneath an upper one, wherever the upper one covers it."""
    cover = resample(solid, under)
    s, x, y, z = under.axes()
    under.f = np.maximum(under.f, np.where((z > low(x, y, z) + 0.8) & (cover < solid.FAR - 1), cover + gap, -9)).astype(F)


def resample(src, dst):
    """The field of one clay on the grid of another."""
    s, x, y, z = dst.axes()
    x, y, z = np.broadcast_arrays(x, y, z)
    out = np.empty(dst.f.shape, F)
    for i in range(dst.f.shape[0]):
        out[i] = src.sample(np.stack([x[i].ravel(), y[i].ravel(), z[i].ravel()], 1)).reshape(dst.f.shape[1:])
    return out


def robe_weights(p, rig, rows, sleeves=False):
    """Trunk and sleeves as the body moves, skirt on its own bones."""
    arms = np.abs(p[:, 0]) > np.interp(p[:, 2], (60, 100, 125, 146), (99, 36, 24, 14))
    body = sleeve_weights(p, rig) if sleeves else limbs(p, rig)
    skirt = skirt_weights(rig, "robe", 8, rows)(p, rig)
    t = step01(101, 97, p[:, 2]) * (~arms)
    return blend_weights(body, skirt, t.astype(F))


def mantle_weights(p, rig):
    """Shoulder cloth: goes up with the arms, but only in part, so it does not fold into them."""
    w = rig.skin(p, only=("spine_04", "spine_05", "clavicle", "upperarm", "neck_01"))
    give = {}
    for n in list(w):
        if n.startswith("upperarm"):
            s = n[-1]
            give["clavicle_" + s] = give.get("clavicle_" + s, 0) + w[n] * 0.35
            w[n] = w[n] * 0.65
    for n, a in give.items():
        w[n] = w.get(n, 0) + a
    return w


def hood_weights(p, rig):
    low = step01(163, 153, p[:, 2])
    tip = step01(8, 14, p[:, 1]) * step01(156, 160, p[:, 2])
    far = step01(15.5, 19, p[:, 1])
    one = np.ones(len(p), F)
    top = {"head": one * (1 - tip), "hood_1": tip * (1 - far), "hood_2": tip * far}
    return blend_weights(top, {"spine_05": one * 0.6, "neck_01": one * 0.4}, low)


# ---------------------------------------------------------------- Our own moves

STAFF = dict(grip=(27, 14, 107), axis=(0.10, 0.14, 1), left=(-25, 24, 110), laxis=(0.35, 0.55, 0.75), pel=(0, 0, -2.5), hip=(-10, 0, 0),
             spine=(6, 4, 0), lfoot=(-2, 7, 0, 4), rfoot=(3, -8, 0, -22))
MAUL = dict(grip=(17, 26, 116), axis=(0.45, 0.38, 0.80), two=(1,), haft=(-31,), pel=(0, 0, -6), hip=(-14, 2, 0), spine=(-6, 9, 0),
            lfoot=(-5, 11, 0, 6), rfoot=(6, -11, 0, -28))
BOW = dict(grip=(19, 20, 104), axis=(-0.45, 0.45, 0.7), left=(-30, 23, 106), laxis=(0.10, 0.30, 0.95), lcurl=(1,), rcurl=(0.45,), pel=(0, 0, -5),
           hip=(-20, 0, 0), spine=(4, 6, 0), lfoot=(-3, 12, 0, 4), rfoot=(5, -11, 0, -34))
GUN = dict(grip=(19, 13, 106), axis=(0, 0.10, 1), point=(1,), left=(4, 47, 104), laxis=(0.10, 1, 0.12), lcurl=(0.8,), pel=(0, 0, -5), hip=(-20, 0, 0),
           spine=(4, 6, 0), lfoot=(-3, 12, 0, 4), rfoot=(5, -11, 0, -34), lpole=(-0.5, -0.2, -0.9))
SPEAR = dict(grip=(25, 6, 98), axis=(-0.32, 0.86, 0.42), two=(1,), haft=(42,), pel=(0, 4, -9), hip=(-18, 8, 0), spine=(0, 24, 5), look=(0, 2),
             lfoot=(-3, 16, 0, 2), rfoot=(4, -12, 0, -30))
LAMP = dict(grip=(38, 28, 122), axis=(0.05, 0.0, 1), left=(-34, 20, 92), pel=(0, 4, -8), hip=(0, 6, 0), spine=(-6, 20, 4), look=(0, 4),
            lfoot=(-8, 8, 0, 8), rfoot=(9, -6, 0, -18), lcurl=(0.5,))
FREE = dict(pel=(0, 0, -2), rcurl=(0.3,))


def moves(poser):
    def M(name, sec, stance, *keys, **kw):
        body = [(0.0, {})] + [k for k in keys]
        if not kw.get("loop"):
            body.append((1.0, dict(Move.BASE, **stance)))
        return Move("A_" + name, sec, stance, body, **kw)
    still = lambda name, st: M(name, 3.0, st, loop=True)
    return [
        still("Staff_Stance", STAFF), still("Maul_Stance", MAUL), still("Bow_Stance", BOW), still("Gun_Stance", GUN),
        still("Spear_Stance", SPEAR), still("Lamp_Stance", LAMP),
        # ---- Staff. Strike at 0.45 unless said otherwise.
        M("Staff_CastOneA", 1.0, STAFF,
          (0.26, dict(spine=(-34, -5, 5), hip=(-24, 0, 0), grip=(35, -8, 118), axis=(0.30, -0.55, 0.9), left=(-13, 32, 130), pel=(0, -5, -4))),
          (0.45, dict(spine=(30, 14, -4), hip=(8, 5, 0), grip=(12, 47, 128), axis=(-0.06, 0.92, 0.52), left=(-37, -10, 104), pel=(0, 10, -8), lfoot=(-3, 20, 0, 2))),
          (0.60, dict(spine=(33, 16, -4), grip=(10, 49, 124), axis=(-0.08, 1.0, 0.38)))),
        M("Staff_CastOneB", 1.0, STAFF,
          (0.27, dict(spine=(36, 2, -4), hip=(14, 0, 0), grip=(-4, 27, 122), axis=(-0.75, 0.05, 0.8), left=(-34, 2, 100), pel=(0, -3, -4))),
          (0.45, dict(spine=(-20, 12, 2), hip=(-14, 4, 0), grip=(26, 46, 126), axis=(0.20, 0.92, 0.5), left=(-30, 16, 128), pel=(0, 8, -7), lcurl=(0,))),
          (0.60, dict(spine=(-27, 12, 3), grip=(35, 40, 122), axis=(0.55, 0.80, 0.42)))),
        M("Staff_CastBoth", 1.0, STAFF,
          (0.34, dict(spine=(-40, -8, 6), hip=(-26, -2, 0), two=(1,), haft=(-36,), grip=(26, 0, 142), axis=(0.25, -0.62, 0.78), pel=(0, -8, -6), rfoot=(5, -16, 0, -30))),
          (0.47, dict(spine=(22, 18, 0), hip=(6, 6, 0), grip=(7, 47, 126), axis=(0.0, 0.97, 0.22), pel=(0, 15, -13), lfoot=(-3, 28, 0, 0))),
          (0.68, dict(spine=(24, 20, 0), grip=(6, 48, 122), axis=(0.0, 1.0, 0.12)))),
        M("Staff_CastUp", 1.0, STAFF,
          (0.30, dict(spine=(0, 26, 0), grip=(22, 28, 92), axis=(0.0, 0.35, 0.9), left=(-20, 30, 84), pel=(0, 0, -16), look=(0, 14))),
          (0.47, dict(spine=(0, -15, 0), grip=(17, 14, 180), axis=(0.05, 0.05, 1), left=(-37, 10, 172), laxis=(0.6, -0.5, 0.6), lcurl=(0,), pel=(0, 0, 1), look=(0, -26))),
          (0.74, dict(spine=(0, -17, 0), grip=(17, 13, 182), left=(-40, 8, 170)))),
        M("Staff_Place", 1.0, STAFF,
          (0.30, dict(spine=(-14, -6, 0), grip=(28, 8, 134), axis=(0.12, -0.10, 1), left=(-30, 4, 146), pel=(0, -4, -2))),
          (0.47, dict(spine=(8, 30, 0), hip=(4, 8, 0), grip=(19, 38, 106), axis=(0.05, -0.10, 1), left=(-16, 50, 92), laxis=(0.9, 0.2, 0.1), lcurl=(0,), pel=(0, 7, -20), look=(0, 22), lfoot=(-3, 18, 0, 2))),
          (0.68, dict(left=(-22, 48, 90)))),
        M("Staff_Slam", 1.0, STAFF,
          (0.36, dict(spine=(0, -14, 0), two=(1,), haft=(-34,), grip=(9, 22, 178), axis=(0.0, -0.20, 1), pel=(0, -2, 3), look=(0, -12))),
          (0.47, dict(spine=(0, 32, 0), hip=(0, 10, 0), grip=(5, 38, 107), axis=(0.0, 0.05, 1), pel=(0, 6, -27), look=(0, 20), lfoot=(-8, 12, 0, 10), rfoot=(9, -14, 0, -26))),
          (0.70, dict(spine=(0, 33, 0)))),
        M("Staff_Fling", 1.0, STAFF,
          (0.28, dict(spine=(42, -4, 0), hip=(12, 0, 0), left=(-33, -26, 132), laxis=(-0.2, 0.2, 1), pel=(0, -5, -4))),
          (0.45, dict(spine=(-32, 14, 0), hip=(-16, 4, 0), left=(-6, 55, 132), laxis=(0.8, 0.3, 0.5), lcurl=(0,), pel=(0, 9, -8))),
          (0.60, dict(left=(4, 50, 118)))),
        M("Staff_Guard", 1.0, STAFF,
          (0.30, dict(spine=(0, 8, 0), grip=(17, 34, 124), axis=(-0.55, 0.08, 0.84), left=(-12, 46, 138), laxis=(0.75, 0.1, 0.6), lcurl=(0,), pel=(0, -2, -10))),
          (0.75, dict(pel=(0, -3, -11)))),
        M("Staff_SwingA", 1.0, STAFF,
          (0.32, dict(spine=(-48, 0, 5), hip=(-24, 0, 0), two=(1,), haft=(-34,), grip=(28, 2, 128), axis=(0.60, -0.68, 0.45))),
          (0.45, dict(spine=(0, 14, 0), hip=(2, 4, 0), grip=(9, 44, 116), axis=(0.25, 1.0, 0.02), pel=(0, 9, -8), lfoot=(-3, 18, 0, 2))),
          (0.58, dict(spine=(42, 12, 0), hip=(18, 4, 0), grip=(-16, 34, 112), axis=(-0.92, 0.35, 0.02)))),
        # ---- Maul
        M("Maul_SwingA", 1.0, MAUL,
          (0.33, dict(spine=(-52, 2, 8), hip=(-32, 0, 0), grip=(31, 2, 126), axis=(0.62, -0.68, 0.40), pel=(3, -8, -8), look=(6, 2))),
          (0.45, dict(spine=(-4, 18, 0), hip=(0, 6, 0), grip=(10, 45, 104), axis=(0.22, 0.98, -0.10), pel=(0, 9, -13), lfoot=(-5, 24, 0, 2))),
          (0.55, dict(spine=(46, 16, -4), hip=(26, 5, 0), grip=(-15, 35, 104), axis=(-0.94, 0.30, -0.04))),
          (0.70, dict(spine=(54, 12, -6), hip=(30, 4, 0), grip=(-20, 25, 110), axis=(-0.82, -0.55, 0.12), pel=(-3, 7, -10)))),
        M("Maul_SwingB", 1.0, MAUL,
          (0.30, dict(spine=(52, 4, -6), hip=(26, 0, 0), grip=(-15, 24, 118), axis=(-0.82, -0.50, 0.30), pel=(-3, -3, -8), look=(-6, 2))),
          (0.45, dict(spine=(6, 18, 0), hip=(2, 6, 0), grip=(8, 45, 104), axis=(-0.18, 0.98, -0.08), pel=(0, 9, -13), rfoot=(6, 6, 0, -14))),
          (0.55, dict(spine=(-42, 14, 6), hip=(-26, 4, 0), grip=(29, 28, 106), axis=(0.94, 0.30, -0.02))),
          (0.70, dict(spine=(-52, 8, 8), hip=(-32, 2, 0), grip=(31, 14, 112), axis=(0.80, -0.55, 0.20), pel=(3, 5, -9)))),
        M("Maul_SwingC", 1.0, MAUL,
          (0.36, dict(spine=(-14, -20, 0), hip=(-10, -4, 0), grip=(13, 2, 170), axis=(0.12, -0.92, 0.34), pel=(0, -7, 2), look=(0, -6))),
          (0.47, dict(spine=(6, 44, 0), hip=(4, 14, 0), grip=(4, 46, 64), axis=(0.0, 0.93, -0.36), pel=(0, 14, -28), look=(0, 16), lfoot=(-6, 32, 0, 2), rfoot=(7, -16, 0, -30))),
          (0.68, dict(spine=(6, 45, 0), grip=(4, 46, 62)))),
        M("Maul_Slam", 1.0, MAUL,
          (0.20, dict(spine=(0, 26, 0), pel=(0, 0, -22), grip=(12, 26, 92), axis=(0.2, 0.75, 0.6))),
          (0.40, dict(spine=(0, -18, 0), grip=(5, 8, 182), axis=(0.0, -0.80, 0.60), pel=(0, 2, 16), lfoot=(-6, 6, 18, 8), rfoot=(7, -8, 16, -20), look=(0, -8))),
          (0.50, dict(spine=(0, 50, 0), hip=(0, 16, 0), grip=(2, 42, 48), axis=(0.0, 0.96, -0.24), pel=(0, 8, -40), lfoot=(-13, 16, 0, 18), rfoot=(14, -8, 0, -26), look=(0, 14))),
          (0.72, dict(spine=(0, 51, 0), grip=(2, 42, 46)))),
        M("Maul_Spin", 0.5, dict(MAUL, spine=(10, -10, 0), hip=(0, -6, 0), grip=(12, 47, 114), axis=(0.10, 1.0, 0.02), pel=(0, -5, -14), lfoot=(-14, 4, 0, 14), rfoot=(15, -4, 0, -20)), loop=True),
        M("Maul_Charge", 0.5, dict(MAUL, spine=(-40, 34, 0), hip=(-14, 12, 0), grip=(24, 4, 96), axis=(0.50, -0.55, 0.45), pel=(0, 4, -14), look=(0, 0)), loop=True),
        M("Maul_Throw", 1.0, MAUL,
          (0.33, dict(spine=(48, 2, -5), hip=(18, 0, 0), two=(0,), grip=(30, 12, 100), axis=(0.45, 0.45, 0.80), left=(-32, -34, 116), laxis=(-0.3, 0.3, 0.9), lcurl=(1,), pel=(0, -7, -9))),
          (0.45, dict(spine=(-34, 20, 4), hip=(-20, 6, 0), left=(-8, 57, 128), laxis=(0.7, 0.4, 0.6), lcurl=(0,), pel=(0, 12, -13), grip=(38, -8, 100))),
          (0.62, dict(left=(2, 50, 112)))),
        M("Maul_Guard", 1.0, dict(MAUL, spine=(0, 14, 0), hip=(0, 4, 0), grip=(21, 38, 124), axis=(0.97, 0.05, 0.22), haft=(-44,), pel=(0, -3, -15), lfoot=(-9, 9, 0, 12), rfoot=(10, -10, 0, -26)), loop=True),
        M("Maul_Shout", 1.0, MAUL,
          (0.30, dict(spine=(0, 36, 0), grip=(17, 30, 92), axis=(0.45, 0.55, 0.7), pel=(0, 0, -22), look=(0, 22), two=(0,), left=(-12, 32, 92), lcurl=(1,))),
          (0.45, dict(spine=(0, -22, 0), hip=(0, -4, 0), grip=(54, 4, 150), axis=(0.45, -0.25, 0.85), left=(-55, 6, 150), laxis=(-0.3, 0.1, 0.95), pel=(0, 4, -4), look=(0, -28))),
          (0.76, dict(spine=(0, -24, 0), grip=(55, 2, 152), left=(-56, 4, 152)))),
        # ---- Bow: the bow is in the left hand
        # The string is drawn to the jaw, the elbow behind it in line with the arrow; after the loose the hand slides back to the ear.
        M("Bow_Shoot", 0.7, BOW,
          (0.14, dict(spine=(-24, 2, 0), hip=(-30, 0, 0), left=(-2, 54, 140), laxis=(0.10, 0.0, 1), grip=(6, 36, 141), axis=(-0.25, 0.0, 0.97), rpole=(0.5, -0.8, -0.2), rcurl=(0.8,), look=(0, 0))),
          (0.36, dict(spine=(-36, 0, 2), left=(3, 60, 143), grip=(8, 15, 144), rpole=(0.75, -1, 0.10))),
          (0.40, dict(grip=(8, 14, 144))),
          (0.46, dict(spine=(-42, -2, 3), left=(2, 59, 141), grip=(16, 4, 144), rcurl=(0.1,))),
          (0.66, dict(left=(0, 57, 138), grip=(18, 4, 140)))),
        M("Bow_Volley", 0.9, BOW,
          (0.14, dict(spine=(-22, 10, 0), hip=(-30, 0, 0), left=(-4, 52, 120), laxis=(0.93, 0.0, 0.35), grip=(4, 36, 122), axis=(0.55, 0.1, 0.85), rpole=(0.6, -0.8, 0), rcurl=(0.8,), pel=(0, -2, -14))),
          (0.36, dict(spine=(-36, 8, 3), left=(1, 58, 123), grip=(13, 13, 126), rpole=(0.75, -1, 0.05))),
          (0.42, dict(spine=(-44, 6, 4), grip=(24, 3, 126), rcurl=(0.1,), left=(-2, 58, 123))),
          (0.64, dict(grip=(26, 3, 122)))),
        M("Bow_Up", 1.0, BOW,
          (0.18, dict(spine=(-32, -6, 0), hip=(-32, -4, 0), left=(-8, 38, 168), laxis=(0.10, -0.60, 0.8), grip=(2, 32, 162), axis=(-0.5, -0.5, 0.6), rcurl=(0.8,), look=(0, -30))),
          (0.42, dict(spine=(-46, -14, 2), left=(-7, 38, 182), grip=(17, 8, 142), rpole=(1, -0.5, -0.4))),
          (0.47, dict(spine=(-50, -14, 2), grip=(28, -4, 134), rcurl=(0,))),
          (0.70, dict(left=(-8, 38, 180)))),
        M("Bow_Place", 1.0, BOW,
          (0.28, dict(spine=(-8, 24, 0), pel=(0, 0, -18), grip=(16, 24, 86), rcurl=(1,))),
          (0.47, dict(spine=(10, 52, 0), hip=(0, 18, 0), pel=(0, 2, -42), grip=(9, 52, 22), axis=(-0.8, 0.5, 0.2), left=(-36, 14, 74), look=(0, 36), lfoot=(-4, 22, 0, 4), rfoot=(6, -24, 7, -20))),
          (0.64, dict(rcurl=(0,), grip=(10, 50, 24)))),
        M("Bow_Throw", 1.0, BOW,
          (0.32, dict(spine=(-46, -8, 5), hip=(-26, 0, 0), grip=(34, -24, 156), axis=(-0.4, 0.4, 0.8), rcurl=(1,), pel=(0, -8, -6), left=(-20, 40, 128))),
          (0.45, dict(spine=(32, 20, -4), hip=(8, 6, 0), grip=(5, 55, 142), rcurl=(0,), pel=(0, 12, -10), left=(-38, 0, 100), rfoot=(5, 2, 0, -18))),
          (0.62, dict(spine=(38, 24, -4), grip=(-10, 44, 108)))),
        M("Bow_Call", 1.0, BOW,
          (0.28, dict(spine=(4, -8, 0), grip=(4, 18, 157), axis=(-0.8, 0.1, 0.5), rcurl=(0.7,), look=(0, -14), left=(-44, 16, 128), rpole=(1, 0.2, -0.3))),
          (0.72, dict(spine=(2, -10, 0), left=(-46, 14, 130)))),
        # ---- Things that shoot from the right hand
        M("Gun_Shoot", 0.8, GUN,
          (0.24, dict(spine=(-24, 6, 3), hip=(-26, 0, 0), grip=(12, 24, 134), axis=(0, 0.0, 1), left=(3, 60, 131), pel=(0, 2, -8))),
          (0.42, dict(grip=(12, 25, 135))),
          (0.47, dict(spine=(-34, -4, 5), grip=(14, 12, 142), axis=(0, -0.45, 0.9), left=(3, 46, 146), pel=(0, -6, -6))),
          (0.66, dict(spine=(-26, 4, 3), grip=(13, 20, 134), axis=(0, -0.05, 1), left=(3, 54, 131)))),
        M("Gun_Up", 1.0, GUN,
          (0.30, dict(spine=(-24, -8, 3), hip=(-26, -4, 0), grip=(13, 22, 146), axis=(0, -0.70, 0.75), point=(1,), left=(3, 46, 170), laxis=(0.1, 0.75, 0.7), look=(0, -28))),
          (0.47, dict(spine=(-30, -14, 4), grip=(14, 14, 142), left=(3, 38, 166))),
          (0.68, dict(spine=(-25, -8, 3), grip=(13, 20, 146), left=(3, 44, 170)))),
        # ---- Foes
        M("Spear_Thrust", 1.0, SPEAR,
          (0.36, dict(spine=(-46, 8, 6), hip=(-32, 2, 0), grip=(30, -22, 112), axis=(-0.18, 1.0, 0.06), pel=(0, -10, -10))),
          (0.47, dict(spine=(30, 30, 0), hip=(6, 10, 0), two=(0,), left=(-36, -14, 104), grip=(9, 50, 116), axis=(-0.04, 1.0, -0.06), pel=(0, 18, -18), lfoot=(-3, 34, 0, 0), lcurl=(0.5,))),
          (0.64, dict(grip=(9, 51, 114)))),
        M("Spear_Throw", 1.0, SPEAR,
          (0.36, dict(spine=(-48, -6, 6), hip=(-30, 0, 0), two=(0,), left=(-14, 46, 138), lcurl=(0,), grip=(30, -20, 160), axis=(0.0, 1.0, 0.20), pel=(0, -9, -6))),
          (0.47, dict(spine=(34, 26, -4), hip=(8, 8, 0), left=(-38, -8, 104), grip=(6, 54, 146), axis=(0.0, 1.0, -0.10), rcurl=(0,), pel=(0, 14, -14), rfoot=(4, 4, 0, -12))),
          (0.66, dict(grip=(-10, 42, 104), axis=(-0.4, 0.9, -0.3)))),
        M("Staff_Sing", 1.6, STAFF,
          (0.22, dict(spine=(0, 22, 0), grip=(24, 26, 100), axis=(0.1, 0.1, 1), left=(-22, 28, 92), look=(0, 18), pel=(0, 0, -10))),
          (0.45, dict(spine=(-6, -16, 3), grip=(38, 18, 156), axis=(0.15, -0.05, 1), left=(-42, 20, 164), laxis=(0.4, -0.3, 0.9), lcurl=(0,), look=(0, -30), pel=(2, 0, 0))),
          (0.65, dict(spine=(7, -18, -3), grip=(36, 16, 160), left=(-44, 18, 160), pel=(-2, 0, 0))),
          (0.85, dict(spine=(-5, -16, 3), grip=(38, 18, 156), left=(-42, 20, 165), pel=(2, 0, 0)))),
        M("Lamp_SwingA", 1.0, LAMP,
          (0.34, dict(spine=(-56, 8, 8), hip=(-30, 2, 0), grip=(50, -20, 140), axis=(-0.70, 0.55, 0.55), left=(-24, 34, 112), pel=(4, -8, -8))),
          (0.46, dict(spine=(0, 24, 0), hip=(0, 6, 0), grip=(18, 57, 128), axis=(-0.15, -0.82, 0.55), pel=(0, 10, -14), lfoot=(-8, 22, 0, 4))),
          (0.57, dict(spine=(50, 20, -4), hip=(24, 5, 0), grip=(-34, 42, 124), axis=(0.85, -0.35, 0.45), left=(-46, -8, 104))),
          (0.72, dict(spine=(58, 18, -5), grip=(-38, 32, 120), axis=(0.75, 0.10, 0.75)))),
        M("Lamp_SwingB", 1.0, LAMP,
          (0.32, dict(spine=(56, 12, -6), hip=(26, 2, 0), grip=(-30, 32, 132), axis=(0.80, 0.30, 0.50), left=(-46, -6, 104), pel=(-4, -5, -8))),
          (0.46, dict(spine=(2, 24, 0), hip=(0, 6, 0), grip=(12, 57, 128), axis=(0.15, -0.82, 0.55), pel=(0, 10, -14), rfoot=(9, 10, 0, -10))),
          (0.57, dict(spine=(-48, 18, 5), hip=(-26, 5, 0), grip=(50, 26, 126), axis=(-0.85, -0.25, 0.45), left=(-26, 32, 104))),
          (0.72, dict(spine=(-56, 14, 6), grip=(52, 10, 122), axis=(-0.70, 0.15, 0.75)))),
        M("Lamp_Slam", 1.0, LAMP,
          (0.38, dict(spine=(-10, -22, 0), grip=(20, 0, 198), axis=(0.0, 0.85, -0.30), pel=(0, -8, 0), left=(-16, 26, 172), look=(0, -8))),
          (0.48, dict(spine=(6, 50, 0), hip=(0, 14, 0), grip=(4, 58, 92), axis=(0.0, -0.72, 0.62), pel=(0, 14, -28), left=(-24, 42, 78), look=(0, 12), lfoot=(-10, 28, 0, 6))),
          (0.72, dict(grip=(4, 58, 90)))),
        # ---- For everybody
        Move("A_Roll", 0.6, FREE, [(0.0, dict(rcurl=(1,), lcurl=(1,))),
          (0.16, dict(spine=(0, 40, 0), pel=(0, 8, -34), tumble=(24,), look=(0, 40), grip=(18, 26, 92), left=(-18, 26, 92))),
          (0.36, dict(spine=(0, 78, 0), pel=(0, 10, -44), tumble=(122,), look=(0, 62), grip=(15, 28, 96), left=(-15, 28, 96), lfoot=(0, 14, 18, 0), rfoot=(0, 14, 18, 0))),
          (0.56, dict(pel=(0, 6, -66), tumble=(236,))),
          (0.80, dict(spine=(0, 44, 0), pel=(0, 4, -42), tumble=(348,), look=(0, 20), lfoot=(-2, 12, 0, 0), rfoot=(3, -14, 0, -10))),
          (1.0, dict(spine=(0, 8, 0), pel=(0, 0, -6), tumble=(360,), look=(0, 0), grip=(26, 14, 100), left=(-26, 14, 96)))]),
        Move("A_FallBack", 1.4, FREE, [(0.0, {}),
          (0.14, dict(spine=(8, -22, 6), pel=(0, -12, -8), look=(0, -18), grip=(48, 14, 128), left=(-46, 20, 132), lfoot=(0, 10, 0, 0), rcurl=(0.2,))),
          (0.34, dict(spine=(10, -4, 4), pel=(2, -34, -46), tumble=(-34,), look=(0, -10), lie=(0.25,), grip=(50, 8, 120), lfoot=(-4, 26, 0, 8), rfoot=(6, 14, 0, -16))),
          (0.52, dict(spine=(4, 0, 2), pel=(4, -48, -81), tumble=(-84,), look=(10, -84), lie=(1,), grip=(58, 4, 118), left=(-56, 12, 130), lfoot=(-12, 22, 26, 14), rfoot=(12, 14, 10, -24))),
          (0.62, dict(pel=(4, -50, -79), look=(14, -80), left=(-58, 6, 124), lfoot=(-13, 18, 18, 16))),
          (0.76, dict(pel=(4, -50, -82), tumble=(-88,), look=(24, -86), grip=(60, -2, 116), left=(-60, -2, 122), lfoot=(-14, 2, 14, 24), rfoot=(13, 0, 2, -30))),
          (1.0, dict(look=(26, -87)))]),
        Move("A_FallFront", 1.4, FREE, [(0.0, {}),
          (0.14, dict(spine=(-8, 30, 6), pel=(0, 2, -14), look=(0, 26), grip=(12, 26, 112), left=(-14, 26, 108), rcurl=(0.6,))),
          (0.36, dict(spine=(-6, 38, 6), hip=(4, 6, 0), pel=(0, 10, -48), look=(0, 40), lfoot=(-3, -26, 6, 0), rfoot=(4, -30, 6, -8), grip=(24, 40, 92), left=(-26, 42, 90))),
          (0.58, dict(spine=(0, 6, 0), pel=(2, 34, -78), tumble=(80,), look=(30, 82), lie=(1,), lfoot=(-8, -14, 8, 8), rfoot=(9, -6, 4, -14), grip=(46, 24, 150), left=(-40, 26, 156))),
          (0.72, dict(pel=(2, 36, -80), tumble=(88,), look=(48, 86), spine=(0, -5, 0), rcurl=(0.2,), lfoot=(-9, -2, 10, 12), rfoot=(10, -4, 2, -16))),
          (1.0, dict(look=(50, 88)))]),
        M("Stagger", 1.5, FREE,
          (0.10, dict(spine=(14, -24, 8), pel=(0, -10, -6), look=(6, -22), grip=(46, 6, 122), left=(-46, 14, 128), rfoot=(6, -22, 0, -20))),
          (0.26, dict(spine=(-8, 36, 6), hip=(0, 8, 0), pel=(0, -6, -20), look=(-4, 42), grip=(26, 26, 74), left=(-14, 34, 70), lfoot=(-6, 8, 0, 8))),
          (0.52, dict(spine=(6, 42, -5), pel=(2, -6, -23), look=(6, 46), grip=(24, 28, 70))),
          (0.80, dict(spine=(-6, 38, 5), pel=(-2, -6, -21), look=(-4, 40)))),
        M("Drink", 1.0, FREE,
          (0.30, dict(left=(-5, 18, 157), laxis=(0.75, -0.2, 0.6), lcurl=(1,), look=(4, -6), spine=(6, -2, 0), lpole=(-1, 0.1, -0.5))),
          (0.46, dict(left=(-4, 17, 162), laxis=(0.75, -0.55, 0.35), look=(4, -26), spine=(6, -12, 0))),
          (0.72, dict(left=(-4, 17, 163)))),
        M("Use", 1.0, FREE,
          (0.40, dict(spine=(-14, 26, 0), hip=(-6, 6, 0), left=(-6, 54, 108), laxis=(0.75, 0.2, 0.6), lcurl=(0,), pel=(0, 5, -10), look=(0, 14))),
          (0.62, dict(lcurl=(0.8,)))),
    ] + moves3(poser, BOW, STAFF, MAUL, FREE)


FIGURES = dict(SK_Wizard=wizard, SK_Bellwarden=bellwarden, SK_Harrier=harrier, SK_Diver=diver, SK_Cantor=cantor, SK_Usher=usher, SK_Chime=chime,
               SK_Lampwright=lampwright)


# Several of a kind stand in a room at once, so the foes make do with fewer triangles than the heroes.
BUDGET = dict(SK_Diver=30000, SK_Cantor=28000, SK_Usher=30000, SK_Chime=26000, SK_Lampwright=46000, SK_Bailiff=28000, SK_Priest=26000, SK_Runner=26000, SK_Choirmaster=46000,
              SK_Orla=26000, SK_Bram=26000, SK_Pell=26000, SK_Marrow=26000, SK_Tobit=26000)


# The first five foes and heroes were painted at 2048; graphics memory is short, so who came later makes do with half of that.
ONE_K = ("SK_Bailiff", "SK_Priest", "SK_Runner", "SK_Choirmaster", "SK_Orla", "SK_Bram", "SK_Pell", "SK_Marrow", "SK_Tobit")


def look(fig, folder):
    studio((620, 760), 10)
    floor()
    for name, yaw, pitch, dist, at in (("front", 25, 8, 560, (0, 0, 92)), ("back", 205, 12, 560, (0, 0, 92)),
                                       ("game", 35, 52, 560, (0, 0, 85)), ("face", 20, 5, 130, (0, -4, 166))):
        shoot(os.path.join(folder, "%s_%s.png" % (fig.name, name)), at, yaw, pitch, dist, 60)


# ---------------------------------------------------------------- Things in the hand, the hound and the gull
# Unskinned, made with the kit of the rest of the world and imported by ue_import.py. +X is ahead, the shaft runs along Z.
# Row sizes stand in GloamMeshListHeroes.inl; grips and tips in GloamBody.cpp.

def lump(k, clay, tris, mat=None, sh=1.0, **kw):
    """Sculpted clay as one part of a kit."""
    obj = thin(*clay.surface(), tris, "lump")
    v = [tuple(p.co) for p in obj.data.vertices]
    f = [tuple(q.vertices) for q in obj.data.polygons]
    bpy.data.objects.remove(obj)
    kw.setdefault("ang", 70)
    k.put(v, f, mat, sh, **kw)


def haft(k, low, high, r, mat="Wood", bands=(), wrap=None):
    k.sweep([(0.5 * math.sin(i * 1.3), 0.5 * math.cos(i * 0.9), low + (high - low) * i / 11) for i in range(12)], [r * 0.95, r * 1.1, r * 0.98, r * 1.08], 10, mat=mat)
    for z in bands:
        k.lathe([(r * 0.9, -2.2), (r * 1.35, -1.6), (r * 1.45, 0), (r * 1.35, 1.6), (r * 0.9, 2.2)], 12, (0, 0, z), mat="Brass")
    if wrap:
        a, b = wrap
        n = int((b - a) * 1.6)
        k.sweep([((r * 1.12) * math.cos(i * 0.95), (r * 1.12) * math.sin(i * 0.95), a + (b - a) * i / n) for i in range(n + 1)], 0.95, 6, mat="Leather", flat=0.6)


def rivets(k, r, z, count, size=1.2, mat="Steel"):
    for i in range(count):
        a = kc.TAU * i / count
        k.ball(size * 2, (r * math.cos(a), r * math.sin(a), z), 8, 5, mat=mat)


def SM_HeldClapperMaul(k):
    haft(k, -84, 44, 2.3, bands=(-78, -58, -30, 30), wrap=(-54, -34))
    k.lathe([(0, -86), (2.2, -85), (3.6, -81), (2.4, -77)], 12, mat="Steel")
    # A bell clapper as large as a keg: a waist, a swollen belly, a struck face at both ends.
    M = kc.T(0, 0, 63) @ kc.RY(90)
    k.lathe([(0, -23), (13, -23), (16.5, -20.5), (17.5, -16), (13.5, -12), (11.5, -5), (11, 0), (11.5, 5), (13.5, 12), (17.5, 16), (16.5, 20.5), (13, 23), (0, 23)], 28, M=M)
    for z in (-15.8, 15.8):
        k.lathe([(17.4, -1.8), (18.9, -1.2), (18.9, 1.2), (17.4, 1.8)], 28, (0, 0, z), closed=True, M=M, mat="Steel")
    for z in (-6.5, 6.5):
        k.torus(12.1, 0.9, (0, 0, z), 28, 6, M=M)
    # Two bronze straps clamp it to the shaft, with a lamp slit burning in each side.
    for s in (-1, 1):
        k.box((9, 2.2, 34), (0, s * 12.6, 58), c=0.8, mat="Steel")
        k.box((4.2, 1.6, 13), (0, s * 13.8, 63), c=0.5, mat="Amber")
        for z in (46, 73):
            k.ball(3.2, (0, s * 14, z), 8, 5)
    k.lathe([(5.8, 34), (7.6, 37), (6.4, 42), (8.4, 47), (8, 52)], 16)
    k.lathe([(7, 74), (8.4, 77), (5, 81), (2.4, 83.5), (0, 86)], 16)


def SM_HeldAnchorHook(k):
    haft(k, -78, 46, 2.2, "Steel", bands=(-70, -52, -24), wrap=(-49, -28))
    k.torus(5.6, 1.5, (0, 0, 0), 20, 8, M=kc.T(0, 0, -74) @ kc.RX(90), mat="Steel")
    # One great fluke ahead, a short one behind, both beaten to an edge.
    for s, reach, tall in ((1, 46, 50), (-1, 28, 34)):
        pts = kc.curve([(0, 0, 64), (s * reach * 0.42, 0, 63), (s * reach * 0.84, 0, 50), (s * reach * 0.96, 0, 64 - tall)], 16)
        k.sweep(pts, [5.4, 5.2, 4.2, 3.0], 10, mat="Steel", flat=0.62)
        tip = pts[-1]
        k.plate([(0, 9), (7.5 if s > 0 else 5.5, -5), (0, -13), (-7.5 if s > 0 else -5.5, -5)], 3.4, c=1.2, mat="Steel",
                M=kc.T(tip.x, 0, tip.z + 3) @ kc.RY(8 * s) @ kc.RX(90) @ kc.RZ(180))
    k.box((16, 11, 15), (0, 0, 63), c=2.6, mat="Steel")
    k.lathe([(4.6, 0), (6.4, 2), (6.4, 7), (4, 10)], 16, (0, 0, 44))
    k.lathe([(3.4, 70), (5, 72), (3.2, 76), (0, 80)], 14)
    # The stock crosses the shaft, bound with rope and brass.
    k.sweep([(0, -8.8, 50), (0, 0, 50.6), (0, 8.8, 50)], [2, 2.6, 2], 10, mat="Wood")
    for y in (-7.6, 7.6):
        k.ball((5, 3.4, 5), (0, y, 50), 10, 6)
    for i in range(7):
        k.torus(3.4, 0.9, (0, 0, 22 + 2.0 * i), 12, 6, mat="Linen")
    rivets(k, 5.7, 48.5, 6, 0.9)
    for s in (-1, 1):
        k.ball((2.4, 1.6, 7), (0, s * 5.6, 63), 8, 6, mat="Amber")


def SM_HeldBellHammer(k):
    haft(k, -76, 34, 2.3, bands=(-68, -50, -22, 24), wrap=(-47, -26))
    k.lathe([(0, -78), (3, -76), (3.8, -72), (2.4, -68)], 12)
    # The bell lies on its side, mouth ahead: that is the face that strikes. A lamp burns inside it.
    M = kc.T(-9, 0, 53) @ kc.RY(90)
    bell = [(0, -14), (6, -14), (10.5, -11), (12.6, -5), (13.4, 4), (15, 14), (18.6, 24), (23.4, 31), (24, 33.5), (22, 34),
            (17, 27), (12.4, 16), (10.8, 4), (8, -6), (0, -8)]
    k.lathe(bell, 32, M=M)
    for z, r in ((-4, 12.8), (9, 14.3), (22, 18.2)):
        k.torus(r, 0.85, (0, 0, z), 32, 6, M=M)
    k.lathe([(0, 2), (4.5, 6), (6.8, 14), (5, 22), (0, 27)], 16, M=M, mat="Amber")
    for i in range(3):
        k.box((1.4, 1.4, 26), (9.4 * math.cos(kc.TAU * i / 3), 9.4 * math.sin(kc.TAU * i / 3), 17), c=0.3, mat="Steel", M=M)
    # Behind it a square iron poll.
    k.box((17, 15, 17), (-28, 0, 53), c=2.4, mat="Steel")
    k.box((6, 19, 20), (-37.6, 0, 53), c=2.2, mat="Steel")
    k.box((10, 10, 28), (-14, 0, 51), c=1.6, mat="Steel")
    k.lathe([(4, 0), (6.2, 3), (6.2, 8), (4.4, 12)], 14, (0, 0, 30))
    k.lathe([(5, 66), (6, 69), (3.4, 73), (0, 78)], 14, (-2, 0, 0))


def SM_HeldTowerPlate(k):
    def dome(y, z):
        return 7.5 - 0.0058 * y * y - 0.0016 * z * z
    edge = [(-23, 44), (-11, 46), (0, 46.5), (11, 46), (23, 44), (30.5, 36), (32, 10), (29, -16), (19, -34), (0, -46), (-19, -34), (-29, -16), (-32, 10), (-30.5, 36)]
    edge = [tuple(q[:2]) for q in kc.curve([(a, b, 0) for a, b in edge + edge[:1]], 57)][:-1]

    def at(u, v, lift=0.0):
        """u goes round, v from the middle outwards."""
        f = (u % 1.0) * len(edge)
        i = int(f) % len(edge)
        a, b = edge[i], edge[(i + 1) % len(edge)]
        y, z = a[0] + (b[0] - a[0]) * (f - int(f)), a[1] + (b[1] - a[1]) * (f - int(f))
        y, z = y * v, z * v
        return (dome(y, z) + lift, y, z)
    k.sheet(lambda u, v: at(-u, 0.02 + 0.96 * v), 52, 9, 2.2, wrap=True)
    k.sweep([at(i / 52, 0.975) for i in range(53)], 1.7, 8, mat="Steel")
    # A ring of ribs like a bell seen from below, and a ship's lamp for a boss.
    for i in range(8):
        a = i / 8 + 0.03
        k.sweep([at(a, 0.28 + 0.62 * j / 5, 1.3) for j in range(6)], [2.0, 1.5, 1.2], 6, mat="Steel")
    for v, thick in ((0.62, 1.3), (0.8, 0.8)):
        k.sweep([at(i / 56, v, 1.2) for i in range(57)], thick, 6)
    M = kc.T(7.6, 0, 0) @ kc.RY(90)
    k.lathe([(12, -1), (13, 0.6), (11, 2.6), (9, 3)], 28, M=M, mat="Steel")
    k.lathe([(9.4, 1), (8.6, 4), (5.4, 6.8), (0, 8.2)], 24, M=M, mat="Amber")
    for a in (0, 90):
        k.sweep([(9.8 * math.cos(t), 0, 1.4 + 8.4 * math.sin(t)) for t in [math.pi * i / 10 for i in range(11)]], 0.75, 6, M=M @ kc.RZ(a), mat="Steel")
    for i in range(13):
        x, y, z = at((i + 0.5) / 13, 0.87)
        k.ball(2.6, (x + 1.1, y, z), 8, 5, mat="Steel")
    for z in (-14, 12):
        k.sweep([(3.6, -17, z), (-6.5, -9, z), (-7.6, 0, z), (-6.5, 9, z), (3.6, 17, z)], 1.6, 8, mat="Leather", flat=0.35)


def SM_HeldBrassBuckler(k):
    M = kc.RY(90)
    k.lathe([(23.4, -3.4), (24, -2.6), (22.4, 0.4), (17, 2.4), (10, 3.6), (8, 3.6), (8, 2), (16, 0.6), (21.4, -1.6), (22.6, -3.6)], 40, M=M, closed=True)
    k.torus(23, 1.2, (0, 0, -2.8), 40, 6, M=M, mat="Steel")
    k.torus(15.6, 0.8, (0, 0, 2.9), 36, 6, M=M)
    k.lathe([(9.6, 2), (10, 4.4), (8.8, 5.4), (7.6, 5)], 28, M=M, mat="Steel")
    k.lathe([(8.2, 3), (7.2, 6.6), (4.2, 8.6), (0, 9.4)], 22, M=M, mat="Teal")
    k.lathe([(0, -1), (8.6, -1), (8.6, 3), (0, 3)], 22, M=M, mat="Steel")
    for i in range(8):
        a = kc.TAU * i / 8
        k.ball((2.4, 2.8, 2.8), (2.0, 19.2 * math.cos(a), 19.2 * math.sin(a)), 8, 5, mat="Steel")
        b = a + kc.TAU / 16
        k.sweep([(4.2 - 0.0, 11 * math.cos(b), 11 * math.sin(b)), (3.4, 14.4 * math.cos(b), 14.4 * math.sin(b))], [1.0, 0.6], 6, mat="Steel")
    k.sweep([(-1, -13, 0), (-4.2, -7, 0), (-4.6, 0, 0), (-4.2, 7, 0), (-1, 13, 0)], 1.8, 8, mat="Leather", flat=0.4)


def SM_HeldReelBow(k):
    # Whalebone and ash limbs that curl forward at the ends, and a brass fishing reel under the grip.
    for s in (-1, 1):
        limb = [(9, 0, s * 9), (15.5, 0, s * 26), (12, 0, s * 47), (-3, 0, s * 64), (-7, 0, s * 71), (-1, 0, s * 74.4)]
        k.sweep(kc.curve(limb, 26), [2.7, 2.6, 2.0, 1.4, 1.0], 10, mat="Wood", flat=0.62, up=(0, 1, 0))
        k.sweep([(x + 1.5, y, z) for x, y, z in kc.curve(limb[:4], 18)], [1.5, 1.4, 0.9], 8, mat="Bone", flat=0.6, up=(0, 1, 0))
        for t in (4, 9, 15):
            p = kc.curve(limb, 26)[t]
            k.ball((6.2, 6, 3.2), tuple(p), 10, 6)
        k.ball(3.6, (-6.6, 0, s * 69.5), 8, 6)
        k.sweep([(-6.6, 0, s * 69.5), (-19.2, 0, s * 1.0)], 0.42, 5, mat="Linen", ang=80)
    k.sweep(kc.curve([(9, 0, -12), (12, 0, -6), (12.4, 0, 0), (12, 0, 6), (9, 0, 12)], 14), [2.7, 2.5, 2.2, 2.5, 2.7], 10, mat="Leather")
    for z in (-12, 12):
        k.lathe([(2.6, -2), (4, -1.2), (4, 1.2), (2.6, 2)], 12, (9.2, 0, z))
    M = kc.T(14.6, 0, -17.5) @ kc.RX(90)
    k.lathe([(0, -4.6), (6.2, -4.6), (6.6, -3.8), (6.2, -3), (3.4, -2.8), (3.4, 2.8), (6.2, 3), (6.6, 3.8), (6.2, 4.6), (0, 4.6)], 22, M=M)
    k.lathe([(4.8, -2.4), (5.2, 0), (4.8, 2.4)], 18, M=M, mat="Linen", closed=False)
    k.sweep([(14.6, 5, -17.5), (14.6, 5.8, -21.4)], 0.8, 6, mat="Steel")
    k.ball(2.2, (14.6, 5.9, -21.6), 8, 5, mat="Bone")
    k.sweep(kc.curve([(16.5, 0, -12), (19.4, 0, 2), (17, 0, 13)], 10), 0.5, 5, mat="Linen")


def SM_HeldHarpoonGun(k):
    X = kc.RY(90)                                          # lathes along the barrel
    k.lathe([(0, -20), (4.6, -20), (5.4, -17), (5.2, 8), (4.2, 14), (3.8, 40), (4.8, 43), (4.8, 46), (3.4, 47), (2.6, 44)], 20, M=kc.T(0, 0, 5) @ X, mat="Steel")
    for x in (-14, 4, 16, 32):
        k.lathe([(4.4, -1.6), (6, -1), (6, 1), (4.4, 1.6)], 20, (0, 0, x), M=kc.T(0, 0, 5) @ X)
    # The harpoon lies ready.
    k.lathe([(1.3, 30), (1.3, 52)], 8, M=kc.T(0, 0, 5) @ X, mat="Steel")
    k.lathe([(1.4, 50), (3.4, 53), (2.2, 58), (0, 66)], 10, M=kc.T(0, 0, 5) @ X, mat="Steel")
    for a in (0, 120, 240):
        k.sweep([(55, 0, 0), (50, 3.6, 0), (47.5, 5.4, 0)], [1.3, 0.9, 0.3], 6, M=kc.T(0, 0, 5) @ kc.RX(a + 30), mat="Steel")
    # Air flask above, coil of line below, stock and grip behind.
    k.lathe([(0, -17), (3.4, -16), (4.6, -13), (4.6, 7), (3.4, 10), (1.6, 11), (1.6, 14), (0, 14)], 18, M=kc.T(-6, 0, 13) @ X)
    k.sweep([(7, 0, 13), (11, 0, 12), (11, 0, 9)], 1.0, 8)
    k.lathe([(0, -6.4), (7.4, -6.4), (7.8, -5.6), (7.4, -4.8), (4, -4.6), (4, 4.6), (7.4, 4.8), (7.8, 5.6), (7.4, 6.4), (0, 6.4)], 22, M=kc.T(16, 0, -5.5) @ kc.RX(90))
    for y in (-3, -1, 1, 3):
        k.torus(5.6, 0.95, (0, 0, y), 18, 6, M=kc.T(16, 0, -5.5) @ kc.RX(90), mat="Linen")
    k.sweep(kc.curve([(-18, 0, 4), (-28, 0, 4), (-42, 0, 0), (-57, 0, -5)], 14), [4.4, 4.2, 4.6, 6.0], 12, mat="Wood", flat=0.55, up=(0, 0, 1))
    k.box((3.4, 5.4, 15), (-57.6, 0, -5.4), c=1.0)
    k.sweep([(-27, 0, 2), (-29.5, 0, -6), (-32, 0, -13.5)], [3.1, 2.9, 3.3], 10, mat="Leather", flat=0.72)
    k.sweep(kc.curve([(-22, 0, 0), (-21, 0, -6), (-25, 0, -8), (-28.5, 0, -6)], 12), 0.7, 6)
    k.sweep([(-24.5, 0, 0), (-24, 0, -4.6)], [0.9, 0.5], 6, mat="Steel")
    k.box((14, 9.6, 8), (-20, 0, 4.6), c=1.6, mat="Steel")
    for s in (-1, 1):
        k.box((26, 1.6, 4.4), (22, s * 5.0, -1), c=0.5, mat="Steel")
        k.ball((4.6, 1.8, 4.6), (-20, s * 5.2, 4.8), 10, 6, mat="Teal")
        k.sweep([(-6, s * 4.4, 5), (4, s * 9.4, 5), (12, s * 10.6, 3)], [1.1, 0.9, 0.7], 6)
    k.box((2, 1.4, 5), (38, 0, 10.4), c=0.4)


def SM_HeldTwinCrossbow(k):
    # Two bows one over the other on one tiller, each with its own bolt.
    k.sweep(kc.curve([(-43, 0, -5), (-30, 0, -2), (-12, 0, 0), (30, 0, 1)], 18), [5.4, 3.8, 3.6, 3.2], 12, mat="Wood", flat=0.7, up=(0, 0, 1))
    k.box((3, 6, 11), (-43, 0, -5), c=1)
    k.sweep([(-24, 0, -1), (-26, 0, -8), (-28.5, 0, -14)], [2.9, 2.7, 3.0], 10, mat="Leather", flat=0.72)
    k.sweep(kc.curve([(-19, 0, -3), (-18, 0, -8), (-22, 0, -9.5), (-25, 0, -8)], 12), 0.65, 6)
    for z, w, x0 in ((2.6, 41.5, 28), (8.4, 34, 24)):
        for s in (-1, 1):
            limb = kc.curve([(x0, 0, z), (x0 + 3, s * w * 0.36, z), (x0 - 2, s * w * 0.74, z), (x0 - 14, s * w, z)], 16)
            k.sweep(limb, [2.3, 2.1, 1.5, 0.9], 8, mat="Steel", flat=0.6)
            k.ball(3, (x0 - 13.6, s * (w - 0.6), z), 8, 6)
            k.sweep([(x0 - 14, s * w, z), (-10, 0, z + 0.8)], 0.42, 5, mat="Linen")
        k.sweep([(-10, 0, z + 1), (34 if z < 5 else 28, 0, z + 1)], 0.75, 8, mat="Wood")
        k.lathe([(1.0, 0), (2.2, 2.6), (0, 10)], 8, M=kc.T(33.6 if z < 5 else 27.6, 0, z + 1) @ kc.RY(90), mat="Steel")
        for a in (90, 210, 330):
            k.box((8, 0.4, 2.6), (-5, 0, 2), c=0, mat="Bone", M=kc.T(0, 0, z + 1) @ kc.RX(a - 90))
    k.box((11, 8.6, 13), (26, 0, 4.6), c=1.8)
    k.box((15, 7, 10), (-12, 0, 3.4), c=1.6)
    k.gear(4.6, 10, 2.0, hole=0.3, spokes=0, M=kc.T(-14, 4.6, 5) @ kc.RX(90))
    k.sweep([(-14, 6, 5), (-14, 8.2, 5), (-19, 8.8, 5)], 0.8, 6, mat="Steel")
    k.ball((3.2, 1.4, 3.2), (-12, -4, 4), 10, 6, mat="Teal")
    k.torus(3.4, 0.8, (0, 0, 0), 14, 6, M=kc.T(38.5, 0, 1.6) @ kc.RY(90), mat="Steel")


def SM_HeldBarbQuiver(k):
    k.lathe([(0, -37), (5.4, -36.4), (7.4, -33), (7.8, -12), (8.8, 9), (9.4, 13), (8.4, 13.4), (7.6, 8), (0, 6)], 22, lobe=lambda a, t: 1 + 0.02 * math.sin(3 * a), mat="Leather")
    for z, r in ((-33, 7.7), (-10, 8.2), (11, 9.6)):
        k.lathe([(r - 0.4, -1.6), (r + 0.7, -1), (r + 0.7, 1), (r - 0.4, 1.6)], 22, (0, 0, z))
    for i in range(9):
        a = kc.TAU * i / 9
        k.sweep([(8.0 * math.cos(a), 8.0 * math.sin(a), -30), (8.4 * math.cos(a), 8.4 * math.sin(a), -12)], 0.4, 4, mat="Linen")
    # Bolts with grey and teal flights, and a little lamp that shows which one is lit.
    spots = [(0, 0), (4.4, 0.5), (-4.2, 1), (0.6, 4.4), (-0.8, -4.5), (3.4, 4), (-3.4, -3.8), (4, -3.6)]
    for i, (x, y) in enumerate(spots):
        top = 24 + (i * 5) % 11
        lean = (x * 0.22, y * 0.22)
        k.sweep([(x * 0.8, y * 0.8, 0), (x + lean[0], y + lean[1], top)], 0.6, 6, mat="Wood")
        for a in (0, 60, 120):
            k.box((4.4, 0.5, 9.5), (x + lean[0], y + lean[1], top - 5), c=0, mat="Bone" if i % 3 else "Teal", M=kc.T(x + lean[0], y + lean[1], 0) @ kc.RZ(a + i * 20) @ kc.T(-x - lean[0], -y - lean[1], 0))
        k.ball(1.9, (x + lean[0], y + lean[1], top + 0.6), 6, 4, mat="Brass")
    k.sweep(kc.curve([(-7.6, 0, -30), (-10, 0, -16), (-10, 0, 0), (-9, 0, 10)], 12), 1.5, 8, mat="Leather", flat=0.35)
    k.lathe([(0, 0), (2.2, 1), (2.6, 4), (1.6, 7), (0, 8)], 12, (3, 9.2, -8), mat="Amber")
    k.torus(2.6, 0.5, (3, 9.2, -7.4), 12, 5)
    k.torus(2.4, 0.5, (3, 9.2, -0.8), 12, 5)


def SM_HeldHuntersHorn(k):
    pts = kc.curve([(-18.5, 0, 9), (-12, 0, 1), (-3, 0, -6), (6, 0, -7), (12.5, 0, -1), (14, 0, 8)], 26)
    k.sweep(pts, [1.2, 2.0, 2.9, 3.9, 4.8, 5.4], 16, mat="Bone")
    for t, r in ((3, 2.0), (10, 3.1), (17, 4.3)):
        p, q = pts[t], pts[t + 1]
        M = Matrix.Translation(p) @ (q - p).to_track_quat("Z", "X").to_matrix().to_4x4()
        k.lathe([(r - 0.5, -1.3), (r + 0.7, -0.9), (r + 0.7, 0.9), (r - 0.5, 1.3)], 16, M=M)
    end = Matrix.Translation(pts[-1]) @ (pts[-1] - pts[-2]).to_track_quat("Z", "X").to_matrix().to_4x4()
    k.lathe([(5.0, -1.6), (6.4, 0.4), (6.0, 1.6), (4.9, 1.2), (4.0, -1.4), (0, -4)], 18, M=end)
    lip = Matrix.Translation(pts[0]) @ (pts[0] - pts[1]).to_track_quat("Z", "X").to_matrix().to_4x4()
    k.lathe([(1.2, -1), (1.4, 1.4), (2.4, 3.4), (2.2, 4), (1, 3.2), (0, 1)], 12, M=lip)
    k.sweep(kc.curve([(-14, 0, 4), (-7, 1.4, 12), (4, 1.6, 15), (12, 0, -1)], 18), 0.6, 6, mat="Leather")


# ---- Hound: a tall, narrow running dog in a diver's collar

def fur(clay, seed, way=(1, 0, 0), deep=0.7):
    """Tufts that lie along the way the coat grows."""
    a, b, c = way
    return clay.push(lambda x, y, z: deep * fbm(x * (1 - 0.72 * a), y * (1 - 0.72 * b), z * (1 - 0.72 * c), 3.0, seed, 2))


def locks(k, roots, seed=1):
    """Pointed tufts of hair: (root, tip, radius at the root), each bent a little."""
    rng = random.Random(seed)
    for a, b, rad in roots:
        a, b = Vector(a), Vector(b)
        sag = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1.6, 0.2))) * (b - a).length * 0.12
        pts = kc.curve([a, a.lerp(b, 0.5) - sag, b], 4)
        k.sweep(pts, [rad * 0.8, rad, rad * 0.45], 5, mat="Fur", sh=rng.uniform(0.78, 1.0), flat=0.55, tip=True, cover=0.0)


def SM_HoundBody(k):
    c = Clay((-56, -20, -26), (56, 20, 26), 0.55)
    c.add(egg((17, 0, -2), (29, 13.5, 19), (0, 8, 0)), 0)                # deep chest
    c.add(egg((-12, 0, 5), (30, 9.5, 10.5), (0, -6, 0)), 11)             # drawn up belly
    c.add(egg((-34, 0, 4), (17, 11.5, 14)), 9)                          # croup
    c.add(cone((36, 0, 7), (47, 0, 14), 10.5, 8), 9)                     # root of the neck
    c.add(cone((-44, 0, 8), (-50, 0, 11), 5, 3.4), 6)
    for s in (-1, 1):
        c.add(egg((31, s * 9, -5), (11, 5.4, 15), (0, 18, 0)), 5)        # shoulder
        c.add(egg((-36, s * 9, -3), (12, 5.6, 14), (0, -16, 0)), 5)      # thigh
    c.push(lambda x, y, z: 1.2 * np.exp(-((y / 2.2) ** 2)) * (z > 6) * step01(-46, -30, x) * (1 - step01(24, 40, x)))   # spine
    c.push(lambda x, y, z: 0.45 * np.sin((x + 0.55 * z) * 1.15) * step01(4, 8, np.abs(y)) * step01(-14, -4, x) * (1 - step01(18, 28, x)) * (1 - step01(4, 12, z)))   # ribs
    lump(k, fur(c, 3), 5200, "Fur", lambda p: 0.72 + 0.28 * min(1, max(0, (p[2] + 20) / 30)))
    rng = random.Random(4)
    tufts = []
    for i in range(34):                                     # ridge along the back
        x = 26 - i * 2.1
        z = 16.5 - 0.0045 * (x + 12) ** 2 * (0.5 if x > -12 else 0.35) + (1.6 if x > 0 else 0)
        for y in (-2.6, 0.2, 2.8):
            a = (x + rng.uniform(-1, 1), y + rng.uniform(-0.6, 0.6), z - 2.4 - abs(y) * 0.3)
            tufts.append((a, (a[0] - rng.uniform(6, 9), a[1] * 1.7, a[2] + rng.uniform(1.6, 3.8)), rng.uniform(1.0, 1.5)))
    for i in range(46):                                     # ruff on the breast and shoulders
        a = math.radians(rng.uniform(100, 260) + 0)
        x = rng.uniform(24, 38)
        r0 = 10.5
        p = (x, r0 * math.sin(a) * 1.05, -3 + r0 * math.cos(a) * 1.35)
        tufts.append((p, (p[0] - rng.uniform(4, 8), p[1] * 1.22, p[2] - rng.uniform(4, 8)), rng.uniform(1.2, 1.8)))
    for i in range(30):                                     # fringe under the belly and behind the thighs
        x = rng.uniform(-28, 18)
        s = rng.choice((-1, 1))
        z = -17.5 if x > 4 else -17.5 + (4 - x) * 0.42
        tufts.append(((x, s * rng.uniform(0.5, 5), z + 3.5), (x - rng.uniform(3, 6), s * rng.uniform(0.5, 5), z - rng.uniform(2.5, 5)), rng.uniform(1.0, 1.4)))
    for i in range(20):
        s = 1 if i % 2 else -1
        z = rng.uniform(-13, 6)
        tufts.append(((-43.5 - 0.1 * z, s * rng.uniform(4, 11), z), (-51 + rng.uniform(-2, 1), s * rng.uniform(5, 12), z - rng.uniform(4, 7)), rng.uniform(1.1, 1.6)))
    locks(k, tufts, 9)
    # Collar and back harness
    M = kc.T(41, 0, 9.5) @ kc.RY(58)
    k.lathe([(11.4, -3.4), (12.6, -2.4), (12.9, 0), (12.6, 2.4), (11.4, 3.4), (10.4, 0)], 28, closed=True, M=M)
    for i in range(10):
        k.ball(2.0, (13.0 * math.cos(kc.TAU * i / 10), 13.0 * math.sin(kc.TAU * i / 10), 0), 8, 5, M=M, mat="Steel")
    pts = [(12 + 2.5 * math.cos(a), 14.9 * math.sin(a), -1.6 + 20.8 * math.cos(a)) for a in [kc.TAU * i / 28 for i in range(29)]]
    k.sweep(pts, 1.9, 8, mat="Leather", flat=0.4)
    k.box((20, 9, 2.4), (6, 0, 19.0), c=0.9, mat="Leather", M=kc.RY(4))
    k.lathe([(3, 0), (3.8, 1), (3.4, 2.6)], 14, (10, 0, 19.4))
    k.lathe([(2.8, 0), (3.2, 2.6), (2, 5.4), (0, 6)], 14, (10, 0, 21), mat="Amber")


def SM_HoundHead(k):
    c = Clay((-28, -14, -20), (28, 14, 20), 0.42)
    c.add(cone((-19, 0, -9), (-5, 0, 2), 9.8, 6.9), 0)                   # neck
    c.add(egg((-1, 0, 4.6), (9.5, 6.6, 7)), 6)                          # skull
    c.add(cone((4, 0, 3), (22, 0, -1), 5.0, 2.7, ((0, 1, 0), 0.82)), 4)  # long muzzle
    c.add(cone((2, 0, -2.4), (18.5, 0, -4.4), 3.0, 1.8), 2.4)            # jaw
    c.add(egg((22.6, 0, -0.2), (2.2, 2.0, 1.9)), 1.2)
    for s in (-1, 1):
        c.add(egg((5.8, s * 4.4, 7.2), (3.4, 1.6, 1.5), (0, 18, 0)), 1.8)            # brow
        c.cut(egg((7.4, s * 5.2, 5.2), (1.9, 1.4, 1.5)), 0.7)
        c.add(egg((1, s * 5.4, 0.4), (5, 2.2, 4)), 3)                                # cheek
        c.add(cone((-4, s * 4.6, 9.6), (-10.5, s * 7.8, 14.6), 2.6, 0.9, ((0.4, s * 0.8, 0.3), 0.45)), 1.6)  # ears, laid back
        c.cut(cone((-3.4, s * 6.0, 10.4), (-9, s * 8.8, 14), 1.2, 0.4), 0.8)
        c.cut(cone((9, s * 4.3, -2.2), (21, s * 2.4, -2.4), 0.45, 0.3), 0.5)          # lips
        c.cut(egg((24, s * 1.0, 0.1), (0.8, 0.5, 0.45)), 0.3)
    lump(k, fur(c, 11, deep=0.3), 5200, "Fur", lambda p: 0.55 if p[0] > 21 else 0.95)
    rng = random.Random(8)
    tufts = []
    for i in range(54):                                     # ruff round the neck, combed back
        a = kc.TAU * i / 54 * 3 + rng.uniform(-0.15, 0.15)
        t = (i // 18) / 2.0
        c0 = Vector((-3.5, 0, 1.6)).lerp(Vector((-13, 0, -4)), t)
        out = Vector((0.28, 0, 0)) + Vector((-0.5, 0, 0.86)) * math.cos(a) + Vector((0, 1, 0)) * math.sin(a)
        rr = 5.6 + 2.2 * t
        p = c0 + out * rr
        tufts.append((p, p + Vector((-8.5, 0, -4.5)) * rng.uniform(0.8, 1.15) + out * rng.uniform(2.0, 4.2), rng.uniform(1.2, 1.7)))
    for i in range(9):                                      # brush between the ears
        tufts.append(((2 - i * 1.0, rng.uniform(-1.6, 1.6), 10.3 - i * 0.25), (-5 - i * 1.0, rng.uniform(-2, 2), 13.6 - i * 0.35), 1.1))
    for s in (-1, 1):
        for i in range(4):
            tufts.append(((1 - i * 1.4, s * 6.3, -2 + i * 0.8), (-6 - i * 1.4, s * 9.6, -6 + i * 1.4), 1.2))
    locks(k, tufts, 12)
    k.ball((3.4, 3.4, 2.8), (22.9, 0, 0.5), 10, 7, mat="Leather", sh=0.35)
    for s in (-1, 1):
        k.ball((2.6, 2.2, 2.4), (7.0, s * 4.4, 5.2), 10, 7, mat="Amber")
        k.lathe([(0.9, 0), (0.55, 1.6), (0, 3)], 6, M=kc.T(17.4, s * 1.9, -2.0) @ kc.RX(180), mat="Bone")
        k.sweep([(-1.5, s * 6.8, -2), (3, s * 5.6, 0.5), (9.6, s * 4.6, 1)], 0.8, 6, mat="Leather", flat=0.4)
    k.sweep([(9.8 + 0.3 * abs(math.sin(a)), 4.5 * math.sin(a), 0.2 + 4.9 * math.cos(a)) for a in [kc.TAU * i / 20 for i in range(21)]], 0.95, 6, mat="Leather", flat=0.45)


def SM_HoundLegF(k):
    c = Clay((-12, -10, -58), (14, 10, 6), 0.45)
    c.add(cone((0, 0, -4), (-3.4, 0, -20), 6.4, 3.9, ((0, 1, 0), 0.8)), 0)
    c.add(egg((-1.5, 0, -3), (8.6, 5.6, 9), (0, 14, 0)), 3)
    c.add(cone((-3.4, 0, -20), (-0.6, 0, -42), 3.5, 2.1), 3)
    c.add(egg((-0.8, 0, -38.5), (2.7, 2.4, 3)), 2)
    c.add(cone((-0.6, 0, -42), (2.4, 0, -50), 2.1, 2.4), 2)
    c.add(egg((4.2, 0, -51.4), (5.4, 3.9, 2.7)), 2)
    for y in (-2.5, -0.8, 0.9, 2.6):
        c.add(egg((7.6 - abs(y) * 0.6, y, -51.8), (2.6, 1.05, 2.0)), 0.7)
    lump(k, fur(c, 21, (0, 0, 1), 0.35), 2600, "Fur", lambda p: 0.7 + 0.3 * min(1, max(0, (p[2] + 54) / 40)))
    locks(k, [((-3.6 - 0.12 * (z0 - 6), y, -z0), (-8.4, y * 1.2, -z0 - 7), 1.15) for z0, y in ((5, -2.4), (7, 2.2), (10, 0), (13, -1.6), (16, 1.4), (19, 0), (23, 0.7), (26, -0.6))], 6)
    for y in (-2.5, -0.8, 0.9, 2.6):
        k.sweep([(9.2 - abs(y) * 0.6, y, -51.8), (11 - abs(y) * 0.6, y, -53.4)], [0.55, 0.15], 5, mat="Bone")
    k.lathe([(3.0, -4), (3.5, -3), (3.3, 3), (2.8, 4)], 14, (-1.4, 0, -33), mat="Leather")


def SM_HoundLegB(k):
    c = Clay((-20, -10, -58), (18, 10, 6), 0.45)
    c.add(cone((0, 0, -4), (5.6, 0, -20), 7.6, 4.4, ((0, 1, 0), 0.75)), 0)
    c.add(egg((0.5, 0, -5), (10, 5.8, 11), (0, -14, 0)), 3)
    c.add(cone((5.6, 0, -20), (-8.4, 0, -36), 4.0, 2.2), 3.4)
    c.add(egg((-9, 0, -36.6), (2.7, 2.1, 2.9)), 1.8)
    c.add(cone((-8.4, 0, -37), (-4.4, 0, -50), 2.0, 2.1), 1.8)
    c.add(egg((-1.4, 0, -51.4), (5.6, 3.8, 2.7)), 2)
    for y in (-2.4, -0.8, 0.8, 2.4):
        c.add(egg((2.4 - abs(y) * 0.6, y, -51.8), (2.5, 1.0, 2.0)), 0.7)
    lump(k, fur(c, 31, (0, 0, 1), 0.35), 2800, "Fur", lambda p: 0.7 + 0.3 * min(1, max(0, (p[2] + 54) / 40)))
    locks(k, [((-1.5 - 0.25 * z0 * 0.1, y, -z0), (-5.5, y * 1.2, -z0 - 7), 1.2) for z0, y in ((6, -3), (8, 2.6), (11, 0), (14, -2), (16, 1.6), (19, 0))]
          + [((-9.4, y, -z0), (-13.4, y, -z0 - 5.5), 0.85) for z0, y in ((34, 0.8), (36.5, -0.8), (39, 0.4))], 5)
    for y in (-2.4, -0.8, 0.8, 2.4):
        k.sweep([(4.0 - abs(y) * 0.6, y, -51.8), (5.8 - abs(y) * 0.6, y, -53.4)], [0.55, 0.15], 5, mat="Bone")


def SM_HoundTail(k):
    c = Clay((-30, -8, -12), (30, 8, 12), 0.4)
    pts = [tuple(p) for p in kc.curve([(26, 0, 4), (12, 0, 0), (-4, 0, -4.5), (-18, 0, -4), (-26, 0, 1.5)], 14)]
    c.add(path(pts, list(np.interp(np.linspace(0, 1, 14), [0, 0.35, 0.8, 1], [2.6, 2.9, 2.2, 0.8]))), 0)
    c.push(lambda x, y, z: 1.1 * np.clip(noise(x * 0.35, y * 1.4, z * 0.9, 2.4, 5), 0, 1))
    lump(k, c, 1200, "Fur", 0.75)
    rng = random.Random(15)
    tufts = []
    for i in range(64):                                     # the plume
        t = rng.uniform(0.12, 1.0)
        p = Vector(pts[min(13, int(t * 13))])
        a = rng.uniform(0, kc.TAU)
        out = Vector((0, math.sin(a), math.cos(a)))
        wide = math.sin(math.pi * min(1, t * 0.85)) * 1.0
        q = p + out * 2.0
        tufts.append((q, q + Vector((-9.5, 0, 0.6 + 4 * t)) * rng.uniform(0.7, 1.1) + out * Vector((0, 2.2, 3.8)).dot(Vector((0, abs(out.y), abs(out.z)))) * wide, rng.uniform(1.1, 1.6)))
    locks(k, tufts, 16)


def SM_Gull(k):
    # Wings held flat and a little raised at the wrist; brass ribs with linen between them.
    k.lathe([(0, -21), (1.4, -19), (3.4, -13), (5.6, -4), (6.0, 4), (4.8, 11), (3.2, 15), (0, 17)], 18, M=kc.T(0, 0, -2) @ kc.RY(90))
    for x in (-10, -3, 4, 10):
        r = 6.2 if abs(x) < 6 else (4.6 if x < 0 else 5.4)
        k.torus(r, 0.45, (0, 0, x), 18, 5, M=kc.T(0, 0, -2) @ kc.RY(90), mat="Steel")
    k.ball((9.4, 7.2, 7.4), (18, 0, 2.4), 14, 9)
    k.sweep([(21, 0, 2.4), (26, 0, 1.8), (28.6, 0, -0.4)], [2.0, 1.3, 0.4], 8, mat="Bone")
    for s in (-1, 1):
        k.ball(2.6, (19.6, s * 3.2, 3.6), 10, 6, mat="Teal")
        k.torus(1.6, 0.35, (0, 0, 0), 10, 5, M=kc.T(19.8, s * 3.6, 3.6) @ kc.RX(90), mat="Steel")
        front = kc.curve([(6, s * 3, 1.6), (13, s * 20, 7.4), (9, s * 38, 6.4), (-9, s * 57.6, 2)], 18)
        k.sweep(front, [1.5, 1.3, 1.0, 0.5], 8)
        back = kc.curve([(-9, s * 4, 0.8), (-7, s * 20, 5.4), (-9, s * 36, 4.4), (-14, s * 55, 1.4)], 18)
        k.sheet(lambda u, v, f=front, b=back: Vector(f[min(17, int(round(u * 17)))]).lerp(b[min(17, int(round(u * 17)))], v) + Vector((0, 0, -0.9 * math.sin(math.pi * v) * (0.4 + 0.6 * abs(math.sin(u * math.pi * 5))))),
                17, 4, 0.5, mat="Linen")
        for i in (4, 7, 10, 13, 15):
            a, b = front[i], back[i]
            k.sweep([a, a.lerp(b, 0.5) + Vector((0, 0, 0.8)), b + (b - a) * 0.35], [0.7, 0.55, 0.25], 6)
        k.gear(2.6, 9, 1.2, hole=0.3, spokes=0, M=kc.T(3, s * 5.6, 0.8) @ kc.RX(90), mat="Steel")
    for y in (-5, 0, 5):
        k.plate([(0, -1.6), (-13, -2.8), (-14.6, 0), (-13, 2.8), (0, 1.6)], 0.7, M=kc.T(-15, y * 0.35, -2 + 0.2 * abs(y)) @ kc.RZ(y * -3.2), mat="Brass", c=0.2)
    k.lathe([(1.5, 0), (2.1, 0.8), (1.5, 1.8)], 10, (-3, 0, 4.0), mat="Steel")
    k.torus(2.4, 0.5, (0, 0, 0), 14, 6, M=kc.T(-3, 0, 7.6) @ kc.RX(90), mat="Steel")
    k.ball((4, 3, 2.4), (2, 0, -7.6), 10, 6, mat="Amber")


PROPS = [SM_HeldClapperMaul, SM_HeldAnchorHook, SM_HeldBellHammer, SM_HeldTowerPlate, SM_HeldBrassBuckler, SM_HeldReelBow, SM_HeldHarpoonGun,
         SM_HeldTwinCrossbow, SM_HeldBarbQuiver, SM_HeldHuntersHorn, SM_HoundBody, SM_HoundHead, SM_HoundLegF, SM_HoundLegB, SM_HoundTail, SM_Gull] + P3.PROPS


def make_props(names, picture=None):
    """Writes the FBX files and manifest_people.json for ue_import.py, or only a picture."""
    rows = {r["name"]: r for r in kc.read_mesh_list()}
    out = os.path.join(kc.ROOT, "Art", "Export")
    kc.reset_scene()
    facts, items, bad = {}, [], []
    for maker in PROPS:
        name = maker.__name__
        if names and name not in names:
            continue
        k = kc.Kit(name, rows[name]["mat"])
        maker(k)
        obj = k.finish(rows[name]["size"], rows[name]["pivot"], 10)
        tris = sum(len(q.vertices) - 2 for q in obj.data.polygons)
        lo, hi = k.bounds()
        say("%s %d triangles, %s %s" % (name, tris, k.mats, "; ".join(k.notes)))
        if tris > 15000:
            bad.append(name)
        if not picture:
            kc.export_fbx([obj], os.path.join(out, name + ".fbx"))
            facts[name] = dict(tris=tris, slots=k.mats, hulls=0, size=[round(hi[a] - lo[a], 2) for a in range(3)])
        items.append((name[3:], [obj]))
    if picture:
        dog = {n: objs[0] for n, objs in items if n.startswith("Hound")}
        if len(dog) == 5:                                    # joints as in GloamHound.cpp, y turned round for Blender
            joints = [("HoundBody", (0, 0, 0), 0), ("HoundHead", (65, 0, 22), 0), ("HoundTail", (-72, 0, 12), 0), ("HoundLegF", (34, 11, -11), 0),
                      ("HoundLegF", (34, -11, -11), 1), ("HoundLegB", (-37, 11, -10), 0), ("HoundLegB", (-37, -11, -10), 1)]
            whole = []
            for part, at, flip in joints:
                copy = bpy.data.objects.new("dog", dog[part].data)
                bpy.context.scene.collection.objects.link(copy)
                copy.matrix_world = kc.T(at[0], at[1], at[2] + 66) @ kc.SC(1, -1 if flip else 1, 1)
                whole.append(copy)
            items.append(("Hound", whole))
        kc.contact_sheet(items, picture, -40, 24, min(6, len(items)), 340, 16)
    else:
        kc.update_manifest(out, facts, "manifest_people.json")
    if bad:
        raise SystemExit("too many triangles: " + ", ".join(bad))


# ---------------------------------------------------------------- Poses for the art sheet
# The springs of the clothes run in the game (Hero/GloamBodyAnim.cpp). For pictures they are worked out here by the same rules,
# and ue_bodies.py "sheet" sets the bones from Art/Bodies/Work/poses.json. Change one, change the other.

CLOTH = {"robe_": (160, 18, 420, .86, 30, "L", 4), "cape_": (55, 6.5, 420, .72, 80, "B", 3), "sleeve_": (90, 8, 620, .8, 65, "", 0),
         "hood_": (190, 13, 120, .86, 28, "", 0), "hair_": (70, 6, 520, .74, 80, "B", 4), "beard_": (170, 12, 200, .86, 35, "", 0),
         "sash_": (70, 10, 700, .84, 50, "L", 7), "lantern_": (60, 5, 900, .84, 50, "L", 7), "chain_": (40, 3.5, 620, .72, 70, "L", 5)}
SWAY = dict(Knife=(.35, .25, .25), Key=(.45, .8, .2), Shield=(.3, 0, .3), Barrel=(.25, 0, 0), Staff=(.35, .75, .12), Maul=(.3, 0, 0), Bow=(.35, .15, .55), Gun=(.3, 0, 0), Spear=(.25, 0, 0), Lamp=(.4, .6, .05))

# body: right hand, left hand, and four of (label, clip of the legs or None, speed, our clip, second)
SHEET = dict(
    SK_Wizard=("SM_HeldLampstaff", "SM_HeldTideGlobe", [("Staff_Stance", None, 0, 1.2), ("Staff_Stance", "MF_Unarmed_Jog_Fwd", 348, 1.35), ("Staff_CastOneA", None, 0, 0.46), ("Staff_CastUp", None, 0, 0.47)]),
    SK_Bellwarden=("SM_HeldClapperMaul", "SM_HeldTowerPlate", [("Maul_Stance", None, 0, 1.2), ("Maul_Stance", "MF_Unarmed_Jog_Fwd", 348, 1.35), ("Maul_SwingA", None, 0, 0.33), ("Maul_Slam", None, 0, 0.42)]),
    SK_Harrier=("SM_HeldBarbQuiver", "SM_HeldReelBow", [("Bow_Stance", None, 0, 1.2), ("Bow_Stance", "MF_Unarmed_Jog_Fwd", 348, 1.35), ("Bow_Shoot", None, 0, 0.26), ("Bow_Volley", None, 0, 0.32)]),
    SK_Diver=("SM_DiverHarpoon", None, [("Spear_Stance", None, 0, 1.2), ("Spear_Stance", "MF_Unarmed_Walk_Fwd", 230, 1.35), ("Spear_Thrust", None, 0, 0.47), ("Spear_Throw", None, 0, 0.36)]),
    SK_Cantor=("SM_CantorReed", None, [("Staff_Stance", None, 0, 1.2), ("Staff_Stance", "MF_Unarmed_Walk_Fwd", 230, 1.35), ("Staff_Sing", None, 0, 0.60), ("Staff_CastUp", None, 0, 0.47)]),
    SK_Usher=("SM_UsherMaul", None, [("Maul_Stance", None, 0, 1.2), ("Maul_Stance", "MF_Unarmed_Walk_Fwd", 230, 1.35), ("Maul_SwingC", None, 0, 0.36), ("Maul_Slam", None, 0, 0.50)]),
    SK_Chime=("SM_ChimeBell", None, [("Staff_Stance", None, 0, 1.2), ("Staff_Stance", "MF_Unarmed_Walk_Fwd", 230, 1.35), ("Staff_CastUp", None, 0, 0.47), ("Staff_Place", None, 0, 0.47)]),
    SK_Lampwright=(None, None, [("Lamp_Stance", None, 0, 1.2), ("Lamp_Stance", "MF_Unarmed_Walk_Fwd", 230, 1.35), ("Lamp_SwingA", None, 0, 0.34), ("Lamp_Slam", None, 0, 0.42)]),
    SK_Wickblade=("SM_HeldWickKnives", "SM_HeldSnuffLamp", [("Knife_Stance", None, 0, 1.2), ("Knife_Stance", "MF_Unarmed_Jog_Fwd", 348, 1.35), ("Knife_CutA", None, 0, 0.26), ("Knife_Fan", None, 0, 0.36)]),
    SK_Clockwright=("SM_HeldWindingKey", "SM_HeldGearCase", [("Key_Stance", None, 0, 1.2), ("Key_Stance", "MF_Unarmed_Jog_Fwd", 348, 1.35), ("Key_Swing", None, 0, 0.36), ("Key_Build", None, 0, 0.26)]),
    SK_Bailiff=("SM_BailiffClub", "SM_BailiffDoor", [("Shield_Stance", None, 0, 1.2), ("Shield_Stance", "MF_Unarmed_Walk_Fwd", 230, 1.35), ("Shield_Bash", None, 0, 0.36), ("Shield_Club", None, 0, 0.40)]),
    SK_Priest=("SM_PriestCrook", None, [("Staff_Stance", None, 0, 1.2), ("Staff_Stance", "MF_Unarmed_Walk_Fwd", 230, 1.35), ("Staff_CastBoth", None, 0, 0.42), ("Staff_CastUp", None, 0, 0.47)]),
    SK_Runner=("SM_RunnerBarrel", None, [("Barrel_Stance", None, 0, 1.2), ("Barrel_Run", "MF_Unarmed_Jog_Fwd", 348, 1.35), ("Barrel_Run", "MF_Unarmed_Jog_Fwd", 348, 1.6), ("Barrel_Toss", None, 0, 0.34)]),
    SK_Choirmaster=("SM_ChoirBaton", None, [("Conduct", None, 0, 0.6), ("Conduct", "MF_Unarmed_Walk_Fwd", 230, 1.35), ("Conduct", None, 0, 1.3), ("Conduct_Crash", None, 0, 0.44)]),
    SK_Orla=("SM_OrlaGlass", None, [("Talk_A", None, 0, 1.0), ("Fidget_A", None, 0, 1.0), ("Talk_B", None, 0, 1.4), ("Use", None, 0, 0.4)]),
    SK_Bram=("SM_BramHammer", None, [("Talk_B", None, 0, 1.0), ("Free_Hammer", None, 0, 0.3), ("Free_Hammer", None, 0, 0.5), ("Cheer", None, 0, 0.6)]),
    SK_Pell=("SM_PellLoupe", None, [("Free_Polish", None, 0, 1.0), ("Talk_C", None, 0, 1.0), ("Fidget_B", None, 0, 1.0), ("Cheer", None, 0, 0.6)]),
    SK_Marrow=("SM_MarrowHook", None, [("Talk_C", None, 0, 1.0), ("Talk_A", None, 0, 1.4), ("Kneel", None, 0, 0.6), ("Fidget_A", None, 0, 1.0)]),
    SK_Tobit=("SM_TobitMug", None, [("Sit", None, 0, 1.0), ("Sit", None, 0, 2.0), ("Talk_A", None, 0, 1.0), ("Fidget_B", None, 0, 1.0)]))


def drape(poser, arm, move, legs_clip, speed, when):
    """The whole figure at one moment, clothes and all: {bone: matrix in the armature's space}."""
    bones = arm.data.bones
    order = [b.name for b in bones]
    par = {b.name: (b.parent.name if b.parent else None) for b in bones}
    rest = {b.name: b.matrix_local.copy() for b in bones}
    own = {n: (rest[par[n]].inverted() @ rest[n]) if par[n] else rest[n].copy() for n in order}
    strands = {}
    for n in order:
        pre = next((k for k in CLOTH if n.startswith(k)), None)
        if not pre:
            continue
        kid = next((c for c in order if par[c] == n), None)
        here = rest[n].translation
        end = rest[kid].translation if kid else (here * 2 - rest[par[n]].translation if par[n].startswith(pre) else here - Vector((0, 0, 20)))
        strands[n] = dict(row=CLOTH[pre], end=rest[n].inverted() @ end, now=None, dev=Vector(), beside=[])
    for n, q in strands.items():
        if n.startswith("robe_"):
            _, i, k = n.split("_")
            q["beside"] = [strands[m] for m in ("robe_%d_%s" % ((int(i) + d) % 8, k) for d in (1, 7)) if m in strands]
    walk = poser.read(legs_clip) if legs_clip else None

    def under(n, top):
        while n and n != top:
            n = par[n]
        return n == top
    sway = SWAY.get(move.name[2:].split("_")[0], (.5, .7, .7))
    share = {n: sway[1] if under(n, "clavicle_l") else sway[2] if under(n, "clavicle_r") else 0.15 if under(n, "neck_01") else sway[0] if under(n, "spine_01") else 1.0
             for n in order}

    def turn_of(L, n):
        q = L[n].to_quaternion()
        while par[n]:
            n = par[n]
            q = L[n].to_quaternion() @ q
        return q
    mixed = lambda A, B, k: Matrix.Translation(A.translation.lerp(B.translation, k)) @ A.to_quaternion().slerp(B.to_quaternion(), k).to_matrix().to_4x4()
    dt, wait = 1 / 60, 0.8 if not legs_clip else 0.0          # stand first, so that the cloth has come to rest
    place, G = Vector(), {}
    still = move.pose(poser, 0.0, 0.0).local
    for f in range(int((when + wait) * 60) + 1):
        if not walk:
            t = min(max(0.0, f * dt - wait), move.seconds)
            P = move.pose(poser, t / move.seconds, t).local
            L = {n: (P[n] if n in P else own[n]).copy() for n in order}
        else:
            x = (f * dt * 30) % (len(walk) - 1)
            W, W2 = walk[int(x)], walk[int(x) + 1]
            L = {}
            for n in order:
                L[n] = own[n].copy() if n not in still or n == "root" else mixed(still[n], mixed(W[n], W2[n], x - int(x)), share[n])
            back = turn_of({**own, **still}, "spine_01").slerp(turn_of({**own, **W}, "spine_01"), sway[0])
            L["spine_01"] = Matrix.Translation(L["spine_01"].translation) @ (turn_of(L, "pelvis").inverted() @ back).to_matrix().to_4x4()
        place = place + Vector((0, -speed * dt, 0))
        here = Matrix.Translation(place)
        G = {}
        for n in order:
            G[n] = (G[par[n]] @ L[n]) if par[n] else L[n]
        if walk and any(n.startswith("robe_") and (rest[n] @ q["end"]).z < 25 for n, q in strands.items()):
            for s in "lr":                                   # in a long robe nobody kicks his heels up, see TuckHeels in GloamBodyAnim.cpp
                A, B, C = (G[k + s] for k in ("thigh_", "calf_", "foot_"))
                a, b, c = A.translation.copy(), B.translation.copy(), C.translation.copy()
                over = (c.z - 17) * step01(-4.0, 14.0, c.y - G["pelvis"].translation.y)
                if over <= 0:
                    continue
                goal = c - Vector((0, 0, over * 0.75))
                la, lb = (b - a).length, (c - b).length
                far = min(max((goal - a).length, abs(la - lb) + 0.5), la + lb - 0.3)
                now = (goal - a).normalized()
                pole = (c - a).rotation_difference(now) @ (b - a)
                pole = (pole - now * pole.dot(now)).normalized()
                along = (la * la + far * far - lb * lb) / (2 * far)
                b2, c2 = a + now * along + pole * math.sqrt(max(la * la - along * along, 0)), a + now * far
                r1, r2 = (b - a).rotation_difference(b2 - a), (c - b).rotation_difference(c2 - b2)
                new = {"thigh_" + s: Matrix.Translation(a) @ (r1.to_matrix() @ A.to_3x3()).to_4x4(), "calf_" + s: Matrix.Translation(b2) @ (r2.to_matrix() @ B.to_3x3()).to_4x4(),
                       "foot_" + s: Matrix.Translation(c2) @ C.to_3x3().to_4x4()}
                for n in order:
                    if n in new:
                        G[n] = new[n]
                    elif n not in strands and under(n, "thigh_" + s):
                        G[n] = G[par[n]] @ L[n]
        at = lambda n: here @ G[n].translation
        legs = [(at("thigh_" + s), at("calf_" + s), 11.5) for s in "lr"] + [(at("calf_" + s), at("foot_" + s), 7.5) for s in "lr"]
        legs += [(at("foot_" + s), at("ball_" + s) + (at("ball_" + s) - at("foot_" + s)) * 0.35, 11) for s in "lr"]
        heel = lambda s: here @ G["foot_" + s] @ (rest["foot_" + s].inverted() @ Vector((rest["foot_" + s].translation.x, rest["foot_" + s].translation.y + 5, 3)))
        legs += [(at("foot_" + s), heel(s), 7.5) for s in "lr"]
        trunk = [(at("spine_02"), at("spine_05"), 13), (at("neck_01"), at("head"), 8)]
        mid = at("pelvis")

        def off(p, a, b):
            d = b - a
            return p - (a + d * min(1, max(0, (p - a).dot(d) / d.dot(d))))
        for n, q in strands.items():
            stiff, damp, weight, drag, most, guard, thick = q["row"]
            M = G[par[n]] @ L[n]
            J, R = here @ M.translation, here @ (M @ q["end"])
            if q["now"] is None:
                q.update(now=R.copy(), v=Vector(), j=J.copy(), was=R.copy())
            out = J - mid
            out.z = 0
            out.normalize()
            carry = (R - q["was"]) / dt
            tug = sum((m["dev"] for m in q["beside"]), Vector()) * 0.3
            for k in (1, 2):
                h, goal, old, sl = q["j"].lerp(J, k / 2), q["was"].lerp(R, k / 2) + tug, q["now"], dt / 2
                q["v"] = q["v"] + ((goal - old) * stiff + (carry * drag - q["v"]) * damp - Vector((0, 0, weight))) * sl
                p, push = old + q["v"] * sl, Vector()
                if guard == "L" and G["pelvis"].translation.z > 40:
                    for a, b, r in legs:
                        d = off(p, a, b)
                        ahead = d.dot(out)
                        room = (r + thick) ** 2 - (d - out * ahead).length_squared * 0.35
                        if room > 0 and ahead < math.sqrt(room):
                            push += out * (math.sqrt(room) - ahead)
                            p = p + out * (math.sqrt(room) - ahead)
                        d = off(h.lerp(p, 0.6), a, b)        # and the middle of the panel
                        ahead = d.dot(out)
                        room = r ** 2 - (d - out * ahead).length_squared * 0.35
                        if room > 0 and ahead < math.sqrt(room):
                            shove = out * min(math.sqrt(room) - ahead, 8)
                            push += shove
                            p = p + shove
                elif guard == "B":
                    for a, b, r in trunk:
                        d = off(p, a, b)
                        if 0.01 < d.length < r + thick:
                            p = p + d * ((r + thick - d.length) / d.length)
                p.z = max(p.z, 1.5)
                want, have = (goal - h).normalized(), (p - h).normalized()
                angle = want.angle(have, 0)
                limit = math.radians(most)
                if angle > limit:
                    have = Quaternion().slerp(want.rotation_difference(have), limit / angle) @ want
                q["now"] = h + have * (R - J).length
                q["v"] = (q["now"] - push - old) / sl
            q["j"], q["was"], q["dev"] = J.copy(), R.copy(), q["now"] - R
            swing = (R - J).normalized().rotation_difference((q["now"] - J).normalized())
            G[n] = Matrix.Translation(M.translation) @ (swing.to_matrix() @ M.to_3x3()).to_4x4()
    return {n: G[n] @ rest[n].inverted() for n in order}


def make_poses(names):
    """Work/poses.json: how far every bone has moved from the rest pose, in Unreal's axes."""
    out_path = os.path.join(K.WORK, "poses.json")
    data = {}
    if names and os.path.isfile(out_path):
        with open(out_path, encoding="utf-8") as handle:
            data = json.load(handle)
    flip = Matrix.Diagonal((1, -1, 1, 1))
    for body, (right, left, shots) in SHEET.items():
        if names and body not in names:
            continue
        bpy.ops.wm.read_factory_settings(use_empty=True)
        rig = Rig()
        poser = Poser(rig)
        table = {m.name[2:]: m for m in moves(poser)}
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=os.path.join(ART, body + ".fbx"), automatic_bone_orientation=False)
        arm = next(o for o in bpy.data.objects if o not in before and o.type == "ARMATURE")
        rows = []
        for clip, walk, speed, when in shots:
            moved = drape(poser, arm, table[clip], walk, speed, when)
            rows.append(dict(clip=clip, walk=walk, bones={n: [round(v, 5) for row in (flip @ m @ flip) for v in row] for n, m in moved.items()}))
        data[body] = dict(right=right, left=left, shots=rows)
        say("poses of %s" % body)
    with open(out_path, "w", encoding="utf-8", newline="\n") as handle:
        json.dump(data, handle)


def bare_rig():
    """The skeleton alone, for clips."""
    rig = Rig()
    return rig


def make_clips(names):
    rig = bare_rig()
    poser = Poser(rig)
    for m in moves(poser):
        if not names or m.name in names:
            m.bake(poser)
            say("clip %s %.2f s" % (m.name, m.seconds))


def main():
    args = sys.argv[sys.argv.index("--") + 1:]
    if args[0] == "props":                                   # props [picture.png] [names]
        picture = args[1] if len(args) > 1 and args[1].endswith(".png") else None
        make_props([a for a in args[1:] if a.startswith("SM_")], picture)
        return
    if args[0] == "view":                                    # view <picture.png> <yaw> <pitch> [folder=] [zoom=] SK_X:Clip@0.45 ...
        import people3_view
        people3_view.view(args[1:], drape, moves)
        return
    if args[0] == "faces":                                   # faces <picture.png>: heads alone, side by side, to work on them
        import people3
        people3.face_lab(args[1])
        return
    if args[0] == "poses":
        make_poses(args[1:])
        return
    if args[0] == "clips":
        make_clips(args[1:])
        return
    if args[0] not in FIGURES:                               # the people of version three have a module of their own
        import people3
        FIGURES.update(people3.FIGURES)
    fig = FIGURES[args[0]]()
    fig.build(BUDGET.get(args[0]))
    draft = "draft" in args
    fig.bake(1024 if draft or args[0] in ONE_K else 2048, args[2] if draft else ART)
    fig.export(args[2] if draft else ART)
    if "look" in args:
        look(fig, args[2])


if __name__ == "__main__":
    main()
