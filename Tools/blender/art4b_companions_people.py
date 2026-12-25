"""Round four, second half: the three people among the companions, as whole skinned bodies on the engine's skeleton.

  python Tools\\blender_gate.py -- --python Tools\\blender\\art4b_companions_people.py -- [SK_Wenna,SK_Isolt,SK_Corvin] [draft] [look=<folder>]

One sculpt gives both versions: SK_X_HD (more triangles, sheets of 2048) and SK_X (at most 12 000 triangles, sheets of 1024 whose normals
come from the same sculpt). Built with the kit of the people of the Mooring; nothing in that kit is changed. Out: Art/Export5/Companions.
All three wear the harbour ribbon, cream and sea green, which no foe has.
"""
import json
import os
import sys
import time

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit_people as K                                        # noqa: E402

HOME = os.path.join(K.ROOT, "Art", "Export5", "Companions")
K.ART, K.WORK = HOME, os.path.join(HOME, "Work")
from people3 import *                                         # noqa: E402,F401,F403
import people3 as Q                                           # noqa: E402
import make_people as P                                       # noqa: E402

CREAM, SEA = (0.56, 0.51, 0.39), (0.030, 0.235, 0.185)
KNEE = [(97, 18.5, -1.5, 0.84), (74, 22.5, -0.6, 0.88), (50, 26, 0.2, 0.92)]
FULL = [(97, 15.6, -1.5, 0.82), (68, 20.0, -0.6, 0.88), (39, 24.5, 0.2, 0.93), (13, 28.0, 0.6, 0.96)]


def calm(q, times=16):
    """Takes the shiver out of a line that was laid on folds."""
    for _ in range(times):
        q[1:-1] = 0.5 * q[1:-1] + 0.25 * (q[:-2] + q[2:])
    return q


def laid(on, points, wide, lift, thick, n=54, h=0.42, stop=None):
    """A flat band that lies on a clay the whole way: points of its middle, half its width."""
    q = calm(onto(on, [tuple(p) for p in kc.curve([tuple(p) for p in points], n)], lift))
    c = Clay(q.min(0) - wide - 3, q.max(0) + wide + 3, h)
    c.add(path([tuple(v) for v in q], [wide] * n))
    c.f = np.maximum(c.f, np.abs(P.resample(on, c) - lift) - thick).astype(F)
    if stop:
        c.both(stop)
    return c


def girdle(on, z, tall, lift, thick=0.9, h=0.45):
    """A belt that lies on a clay."""
    c = Clay((-30, -30, z - tall - 2), (30, 30, z + tall + 2), h)
    c.f = np.maximum(np.abs(P.resample(on, c) - lift) - thick, np.abs(c.axes()[3] - z) - tall).astype(F)
    c.both(lambda x, y, z: np.abs(x) - 25)
    return c


def stripes(t, wide=2.6):
    """Cream and sea green, in bands of this many centimetres."""
    s = step01(-0.12, 0.12, np.sin(np.asarray(t) * math.pi / wide))
    return mix(np.array(CREAM, F)[None], np.array(SEA, F)[None], s[:, None])


def ribbon(along, wide=2.6):
    """Paint of the harbour ribbon; along(x, y, z) says how far one has gone along it."""
    return dyes((0.5, 0.5, 0.5), 1.5, 0.45, 0.10, 4, extra=lambda c, x, y, z, n, b: stripes(along(x, y, z), wide) * (c / 0.5))


def glad(face, much=1.0, crow=0.0):
    """A friend's face: the line of the mouth runs on into the cheeks and turns up, the cheeks rise, the eyes narrow from below. Returns the face;
    its paint knows the longer line. much: 1 a warm smile; crow: lines beside the eyes."""
    c, w, o = face.clay, face.w, face.o[2]
    p = lambda x, y, z: (x * w, y, z + o)
    low = 162.6 + face.smile * 0.55
    ends_ = lambda k: [p(1.35 * k, -11.15, low + 0.02), p(2.3 * k, -10.55, low + 0.30 * much), p(3.15 * k, -9.75, low + 0.95 * much), p(3.55 * k, -9.15, low + 1.55 * much)]
    for k in (1, -1):
        c.add(egg(p(3.75 * k, -8.15, 166.15), (1.75, 1.25 + 0.35 * much, 1.45), (0, 0, 0)), 2.2)                    # the cheek that rises
        c.add(egg(p(2.5 * k, -9.75, low + 1.45), (1.1, 0.75, 0.9)), 1.4)                                           # the lip drawn wide over the teeth
        c.cut(path(ends_(k), [0.09, 0.12, 0.13, 0.04]), 0.30)
        c.cut(path([p(2.2 * k, -10.35, 165.5), p(3.7 * k, -9.3, 164.9), p(4.45 * k, -8.6, 163.6)], [0.03, 0.10, 0.02]), 0.9)      # the fold round it
        c.add(cone(p(1.9 * k, -8.95, 168.12), p(4.5 * k, -8.2, 168.25), 0.30, 0.24), 0.7)                           # the lower lid pushed up
        for i in range(3 if crow else 0):
            c.cut(cone(p(5.35 * k, -7.0, 169.3 + 0.1 * i), p(6.5 * k, -5.6, 170.3 - 0.75 * i), 0.05 * crow, 0.02), 0.35)
    plain = face.paint

    def paint(*a, **kw):
        first = plain(*a, **kw)

        def fn(v, n, bend):
            col = np.array(first(v, n, bend))
            x, y, z = np.abs(v[:, 0]) / w, v[:, 1], v[:, 2] - o
            line = np.interp(x, [1.35, 2.3, 3.15, 3.55], [low, low + 0.30 * much, low + 0.95 * much, low + 1.55 * much])
            on = step01(1.3, 1.7, x) * step01(3.7, 3.3, x) * step01(-7.6, -8.6, y)
            col = col * (1 - 0.62 * np.exp(-((z - line) / 0.15) ** 2) * on)[:, None]
            rose = 0.55 * np.exp(-((x - 3.9) ** 2 / 2.6 + (z - 166.1) ** 2 / 2.2)) * step01(-5, -7, y)
            return col * (1 + rose[:, None] * np.array([0.16, -0.12, -0.12], F))
        return fn
    face.paint = paint
    return face


def pebble(c, at, r, k=0.4):
    c.add(egg(at, r), k)


# ---------------------------------------------------------------- Wenna Tarrow

def wenna():
    """A bailiff who gave back her badge: broad, fifty, dry. Her coat of office is dyed green now; where the badge sat the cloth is paler."""
    rig, J, fig, body = start("SK_Wenna", 1.14, 1.07, 0.85, 2.6, rows=KNEE)
    rig.chain("chain_knobs", "pelvis", [(-20.5, -8.0, 98), (-22.4, -9.6, 84), (-23.2, -10.4, 70)])
    skin, GREEN, RUST, BROWN = (0.47, 0.265, 0.175), (0.054, 0.128, 0.078), (0.255, 0.125, 0.050), (0.090, 0.060, 0.040)
    face = Face(J, fem=0.95, age=0.35, wide=1.06, jaw=0.25, nose=1.0, gaunt=-0.75, bags=0.15, smile=0.45, open_=1.10, lips=0.82)
    glad(face, 1.0)
    fig.piece("face", "Skin", face.clay, 4600, face.paint(skin, (0.10, 0.085, 0.075), (0.16, 0.22, 0.10), brow=1.0), P.head_only, small=2.1)

    # Curls to the jaw, a white lock over the left brow
    hair = cap_hair(161.0, -6.6, (8.8, 10.4, 9.9), (0.2, 2.1, 172.8))
    hair.add(egg((0, 4.6, 166.0), (9.8, 8.4, 11.0)), 1.0)
    rng = K_random(21)
    for i in range(150):
        a, z = rng.uniform(-2.5, 2.5), rng.uniform(154.5, 184.5)
        r = math.sqrt(max(0.10, 1 - ((z - 170.0) / 16.0) ** 2))
        x, y = math.sin(a) * 11.0 * r, 2.6 + math.cos(a) * 11.4 * r
        if y < -4.0 and z < 176:
            continue
        s = rng.uniform(1.9, 2.9)
        hair.add(egg((x, y, z), (s, s, s * 1.1)), 0.7)
    for x, z, y in ((-5.8, 178.4, -6.6), (-3.0, 180.6, -7.0), (0.2, 181.2, -7.2), (3.4, 180.4, -7.2), (6.2, 177.6, -6.4), (7.6, 173.8, -4.6), (-7.6, 173.6, -4.4)):
        hair.add(egg((x, y, z), (2.0, 1.8, 1.9)), 0.6)
    hair.push(lambda x, y, z: 0.20 * np.sin(x * 2.3 + z * 1.6 + 3 * noise(x, y, z, 6, 2)) + 0.16 * np.sin(y * 2.4 - z * 1.9 + 3 * noise(x, y, z, 5, 5)))

    def streak(c, x, y, z, n, b):
        white = step01(2.8, 1.2, np.abs(x - 4.4 - 0.10 * (y + 8))) * step01(8, -2, y) * step01(168, 174, z)
        some = step01(0.42, 0.70, noise(x, y, z, 4.5, 13)) * 0.45
        return mix(c, np.array((0.52, 0.50, 0.46), F)[None] * (1 + 0.4 * np.clip(b, -1, 1))[:, None], np.clip(np.maximum(white, some), 0, 0.9)[:, None])
    fig.piece("hair", "Fur", hair, 6400, dyes((0.115, 0.066, 0.040), 1.8, 0.35, 0.2, 3, extra=streak), P.head_only, small=1.4)

    hands(fig, J, skin, 1.14, tris=1700, small=1.15)
    arms(fig, body, J, skin, 2200, 1.02)
    for s in "lr":                                            # straps round the wrists: a door pulls at them
        e, w = J["lowerarm_" + s], J["hand_" + s]
        P.tube_at(fig, "strap_" + s, "Leather", mix(e, w, 0.76), mix(e, w, 1.05), [(4.7, 0), (4.2, 0.5), (4.3, 1.0)], 460, dyes((0.120, 0.062, 0.030), 1.9, 0.5, 0.2, 5), lambda p, r: r.skin(p, never=FINGERS + ["thumb"]), 0, 0.34,
                  extra=lambda c, a, b, rot, L, s=s: c.push(lambda x, y, z: 0.30 * np.sin(forearm(J, s, x, y, z) * 44)))
    trousers(fig, body, BROWN, 1.4, 18, 101, 0.9, 0.7, 2600)
    boots(fig, J, (0.120, 0.062, 0.030), 1.16, 33, 8.0, 1500, 0.55, (14, 27))
    shirt = P.cloth(body, 1.1, 0.4, 6.0, crease=0.4)
    shirt.both(lambda x, y, z: np.maximum(96 - z, np.abs(x) - 24))
    shirt.cut(cone((0, -5.0, 150), (0, -9.0, 163), 5.2, 7.6), 0.8)
    shirt.both(lambda x, y, z: z - 152.5 - 0.25 * y)          # ends under the coat's collar, else slivers stand up at the neck
    fig.piece("shirt", "Cloth", shirt, 1500, dyes((0.52, 0.47, 0.36), 1.25, 0.45, 0.15, 6), P.limbs)
    vest = P.cloth(body, 1.9, 0.25, 9.0, crease=0.25, h=0.55, lo=(-34, -32, 88), hi=(34, 26, 158))
    vest.both(lambda x, y, z: np.maximum(np.maximum(np.abs(x) - 24, 94 - z), z - 142 + 0.55 * np.abs(x) * (y < 0)))
    vest.push(lambda x, y, z: -0.35 * seams(x, 200, 0.35) * (y < 0))
    check = lambda c, x, y, z, n, b: c * (1 - 0.30 * step01(0.82, 0.92, np.sin(x * 1.05)) - 0.30 * step01(0.82, 0.92, np.sin(z * 1.05)))[:, None]
    fig.piece("vest", "Cloth", vest, 2000, dyes(RUST, 1.6, 0.45, 0.2, 7, extra=check), trunk_only)
    but = Clay((-4, -34, 96), (4, -10, 150), 0.34)
    for q in onto(vest, [(1.6, -26, z) for z in (102, 109, 116, 123, 130, 136)], 0.2):
        pebble(but, q, (1.05, 0.7, 1.05))
    fig.piece("buttons", "Brass", but, 400, patina(**OLD_BRASS), trunk_only)

    # The coat: sleeves rolled above the elbow, open, a wide collar
    coat = P.cloth(body, 2.9, 0.7, 4.0, crease=0.6)
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        sh = J["upperarm_" + s]
        coat.add(hoop(mix(e, w, 0.10), 6.9, 1.7, P.along(e, w)[0], 1.0, 1.5), 0.8).add(hoop(mix(e, w, -0.02), 7.0, 1.2, P.along(sh, e)[0], 1.0, 1.4), 0.6)
    sleeves(coat, J, -9, 0.20)
    coat.both(lambda x, y, z: 95 - z)
    gape = lambda x, z: np.abs(x) - 5.0 - 6.4 * step01(100, 147, z)
    coat.shell(1.5)
    coat.both(lambda x, y, z: np.where((y < 0) & (np.abs(x) < 23), -gape(x, z), -9))
    badge = onto(coat, [(-13.2, -26, 131.5)], 0.0)[0]

    def was(c, x, y, z, n, b):                                # a shield of unfaded cloth, its stitch holes, and trim in thread
        d = np.maximum(np.abs(x - badge[0]) - (4.2 - 0.10 * np.clip(133 - z, 0, 9) ** 1.7), np.abs(z - badge[2]) - 4.4)
        on = (y < -6) * step01(0.35, 0.0, d)
        hole = (y < -6) * step01(0.45, 0.15, np.abs(d + 0.55)) * step01(0.2, 0.7, np.sin((x + z) * 4.4))
        c = mix(c, np.array((0.235, 0.340, 0.215), F)[None], (0.95 * on)[:, None])
        c = mix(c, np.array((0.02, 0.04, 0.03), F)[None], (0.8 * hole)[:, None])
        trim = (y < 0) * (np.abs(x) < 24) * step01(2.0, 1.6, gape(x, z)) * step01(0.8, 1.1, gape(x, z))
        return mix(c, np.array((0.46, 0.33, 0.13), F)[None], (0.8 * trim)[:, None])
    fig.piece("coat", "Cloth", coat, 6000, dyes(GREEN, 2.1, 0.45, 0.24, 9, 3, None, was), P.limbs)
    hem = lambda c, x, y, z, n, b: mix(c, np.array((0.46, 0.33, 0.13), F)[None], (0.75 * step01(0.6, 0.3, np.abs(z - 53.5 - 1.0 * np.sin(np.arctan2(x, y) * 7))))[:, None])
    skirt(fig, "tails", "Cloth", GREEN, [(50, 33.0), (68, 29.4), (88, 25.4), (104, 22.6)], KNEE, (8, 1.1, 10), 4.0, 1.4,
          lambda x, y, z: np.where(y < 0, 5.0 + step01(102, 50, z) * 13 - np.abs(x), -9), lambda x, y, z: 51 + 1.0 * np.sin(np.arctan2(x, y) * 7), 3800, dyes(GREEN, 2.1, 0.42, 0.24, 10, 4, (62, (0.075, 0.066, 0.045), 0.5), hem))
    coll = Clay((-24, -22, 138), (24, 20, 166), 0.42)
    coll.add(turned([(15.5, 144), (11.6, 151), (12.4, 159)], (0, 1.0, 0), None, 0.92)).shell(1.5)
    coll.both(lambda x, y, z: np.where(y < 0, 4.6 + 0.55 * (z - 146) + 0.05 * y - np.abs(x), -9))
    fig.piece("collar", "Cloth", coll, 900, dyes((0.036, 0.105, 0.072), 2.2, 0.45, 0.2, 9), P.mantle_weights)

    # A quilted pad where the door rests, and the ribbon under it
    a, e = J["upperarm_l"], J["lowerarm_l"]
    rot, L = P.along(a, e)
    pad = Clay((2, -20, 118), (44, 22, 172), 0.5)
    pad.add(turned([(5.0, -10.5), (10.4, -8.0), (12.0, -1.5), (12.2, 5.0), (12.8, 9.5)], a, rot)).shell(1.8)
    pad.both(lambda x, y, z: -x + 0.5 * (z - 150) + 10.0)
    ax = lambda x, y, z: (x - a[0]) * (e - a)[0] / L + (y - a[1]) * (e - a)[1] / L + (z - a[2]) * (e - a)[2] / L
    turn = lambda x, y, z: np.arctan2(y - a[1], z - a[2]) * 11
    pad.push(lambda x, y, z: -0.45 * np.maximum(seams(ax(x, y, z) + turn(x, y, z), 6.0, 0.45), seams(ax(x, y, z) - turn(x, y, z), 6.0, 0.45)))
    fig.piece("pad", "Leather", pad, 1500, dyes((0.205, 0.108, 0.050), 1.9, 0.45, 0.24, 6), lambda p, r: {"clavicle_l": np.full(len(p), 0.4, F), "upperarm_l": np.full(len(p), 0.6, F)})
    band = Clay((14, -18, 100), (52, 20, 152), 0.42)
    band.add(turned([(9.6, L * 0.44), (9.9, L * 0.58), (9.7, L * 0.74)], a, rot)).shell(1.2)
    knot = mix(a, e, 0.60) + arr(6.4, -5.0, 6.4)
    band.add(egg(knot, (2.3, 1.9, 2.0)), 0.6)
    for d in ((3.0, -3.4, -7.0), (5.4, 1.0, -7.6)):
        band.add(path([tuple(knot), tuple(knot + arr(*d) * 0.5 + arr(1.2, 0, 0.6)), tuple(knot + arr(*d))], [0.9, 1.5, 1.7]), 0.4)
    fig.piece("armband", "Cloth", band, 900, ribbon(lambda x, y, z: ax(x, y, z) - 0.6, 2.1), P.side_only("l", "upperarm", "upperarm_twist_01", "upperarm_twist_02"), small=1.2)

    fig.piece("belt", "Leather", P.belt(J, 101, 21.9, 1.6, 1.3, 0.90, -2.4), 900, dyes((0.120, 0.060, 0.028), 1.9, 0.5, 0.2, 5), P.limbs)
    m = Clay((-10, -34, 92), (10, -12, 110), 0.38)
    m.add(block((0, -23.6, 101), (4.0, 1.1, 3.5), None, 0.8)).cut(block((0, -24.6, 101), (2.4, 1.2, 1.9), None, 0.4))
    fig.piece("buckle", "Brass", m, 360, patina(**OLD_BRASS), P.limbs)
    # What she took home instead of the badge: door knobs, three of them, no two alike
    c, white = Clay((-32, -20, 58), (-14, 0, 102), 0.34), Clay((-32, -20, 58), (-14, 0, 102), 0.34)
    c.add(hoop((-21.4, -8.8, 93), 3.4, 0.6, (90, 0, 60)))
    for (x, y, z), r, t in (((-22.2, -9.6, 80), 2.9, c), ((-24.8, -11.8, 74), 3.1, white), ((-20.6, -9.0, 69), 2.6, c)):
        c.add(cone((-21.4, -8.8, 90), (x, y, z + r), 0.32)).add(turned([(1.0, r * 0.7), (1.7, r * 1.0), (0.9, r * 1.6)], (x, y, z)), 0.3)
        t.add(egg((x, y, z), (r, r, r * 0.9)), 0.3)
    sway = lambda p, r: {"chain_knobs_1": 1 - step01(86, 80, p[:, 2]), "chain_knobs_2": step01(86, 80, p[:, 2])}
    fig.piece("knobs", "Brass", c, 900, patina(**OLD_BRASS), sway)
    fig.piece("knob", "Bone", white, 260, dyes((0.62, 0.60, 0.54), 1.2, 0.5, 0.1, 3), sway)
    # Writs torn in half, kept as notepaper, stick out of a pocket
    w = Clay((8, -36, 100), (24, -8, 122), 0.4)
    q = onto(coat, [(15.5, -26, 110)], 0.6)[0]
    for i, tilt in enumerate((-8, 5, 16)):
        w.add(block(q + arr(i * 1.0 - 1, -0.4 * i, 1.6 + i * 0.8), (2.4, 0.35, 4.4), (0, tilt, 28), 0.15))
    stout = Clay((8, -36, 100), (24, -8, 122), 0.4)            # light version: as thick as few triangles can hold
    for i, tilt in enumerate((-8, 5, 16)):
        stout.add(block(q + arr(i * 1.0 - 1, -0.5 - 0.5 * i, 1.6 + i * 0.8), (2.4, 0.9, 4.4), (0, tilt, 28), 0.15))
    fig.plain = {"notes": (stout, stout, 2.2)}
    fig.piece("notes", "Cloth", w, 260, dyes((0.58, 0.50, 0.36), 1.2, 0.5, 0.2, 4), trunk_only)
    return fig


# ---------------------------------------------------------------- Isolt Fenn

def isolt():
    """A harpooner who does not trust floors: cork under her boots, a line over the shoulder, spare harpoons on her back."""
    rig, J, fig, body = start("SK_Isolt", 0.93, 0.98, 0.8, rows=KNEE)
    rig.chain("chain_float", "pelvis", [(17.5, 5.0, 98), (20.0, 6.6, 84), (21.0, 7.6, 72)])
    skin, WOOL, OIL, HAIR = (0.185, 0.092, 0.055), (0.56, 0.50, 0.385), (0.060, 0.098, 0.112), (0.030, 0.024, 0.022)
    face = Face(J, fem=0.92, gaunt=0.12, nose=1.02, hook=0.05, brow=0.0, jaw=-0.05, lips=1.0, open_=1.12, smile=0.45)
    glad(face, 1.0)
    fig.piece("face", "Skin", face.clay, 4600, face.paint(skin, HAIR, (0.16, 0.085, 0.035), brow=1.0, lip=(0.200, 0.075, 0.060)), P.head_only, small=2.1)
    hair = cap_hair(165.0, -7.6, (8.1, 9.8, 9.2))
    comb(hair, 26, 0.18)
    hair.add(egg((0, 10.6, 167.5), (3.6, 3.0, 3.4)), 1.6)
    fig.piece("hair", "Fur", hair, 1300, dyes(HAIR, 2.0, 0.4, 0.2, 3), P.head_only, small=1.1)
    tress(fig, rig, "hair", "head", [(0.6, 12.4, 166.5), (3.4, 16.6, 152), (6.6, 18.0, 136), (8.4, 18.4, 119), (9.0, 18.6, 103)], 2.7, 1.5, HAIR, 1600, 0.85)
    ties = Clay((-4, 8, 92), (18, 26, 172), 0.34)
    for x, y, z, r in ((1.2, 13.6, 162.5, 2.7), (9.0, 18.6, 104.5, 1.9)):
        for i in range(4):
            ties.add(hoop((x, y, z + i * 0.9), r, 0.5, (14, 0, 0)))
    for d in (-1.0, 0.8):
        ties.add(cone((9.0, 18.6, 104), (9.0 + d * 1.6, 19.2, 97), 0.7, 1.1), 0.4)
    fig.piece("ties", "Fur", ties, 700, dyes((0.42, 0.33, 0.19), 1.5, 0.4, 0.2, 3), lambda p, r: {"head": step01(150, 156, p[:, 2]), "hair_4": step01(156, 150, p[:, 2])})

    # The ribbon as a headscarf, knotted behind, its ends flying
    wrap = Clay((-14, -16, 162), (14, 28, 192), 0.36)
    wrap.add(egg((0, 1.3, 174.0), (8.9, 10.7, 9.7)))
    wrap.both(lambda x, y, z: 173.6 - 0.40 * np.clip(y + 8, 0, 20) - z)
    wrap.push(lambda x, y, z: 0.28 * np.sin(z * 1.1 + 0.55 * y + 2 * noise(x, y, z, 8, 3)) * step01(-12, 0, y) + 0.2 * noise(x, y, z, 5, 4))
    wrap.cut(egg((0, 0.6, 171.6), (7.9, 9.5, 9.6)), 0.3)
    wrap.add(egg((0, 11.8, 167.6), (2.6, 2.2, 2.2)), 0.8)
    for k, z1 in ((1, 157), (-1, 159.5)):
        pts = [tuple(p) for p in kc.curve([(0.6 * k, 12.2, 167.4), (3.4 * k, 16.0, 166.6), (6.4 * k, 18.6, 162.4), (8.0 * k, 21.0, z1)], 10)]
        wrap.add(path(pts, [1.0, 1.5, 1.9, 2.2, 2.5, 2.7, 2.8, 2.9, 2.9, 2.6]), 0.3)
    ys = lambda z: np.interp(z, (156, 162.4, 166.6, 167.6), (21.4, 18.6, 16.0, 12.2))
    wrap.f = np.where((wrap.axes()[2] > 13.6), np.maximum(wrap.f, np.abs(wrap.axes()[2] - ys(wrap.axes()[3]) - 0.5 * np.sin(wrap.axes()[1] * 0.9)) - 0.65), wrap.f).astype(F)
    fig.piece("scarf", "Cloth", wrap, 2400, ribbon(lambda x, y, z: z + 0.40 * y, 2.3), P.head_only, small=1.5)

    hands(fig, J, skin, 0.96, tris=1700, small=1.15)
    for s in "lr":                                            # palms bound against the line
        e, w = J["lowerarm_" + s], J["hand_" + s]
        P.tube_at(fig, "bound_" + s, "Cloth", mix(e, w, 0.80), mix(e, w, 1.13), [(4.0, 0), (3.5, 0.6), (3.9, 1.0)], 500, dyes((0.40, 0.31, 0.19), 1.5, 0.4, 0.25, 4), lambda p, r: r.skin(p, never=FINGERS + ["thumb"]), 0, 0.34,
                  extra=lambda c, a, b, rot, L, s=s: c.push(lambda x, y, z: 0.32 * np.sin(forearm(J, s, x, y, z) * 60)))

    # Jumper: cables down the breast and along the sleeves
    wool = P.cloth(body, 1.9, 0.10, 6.0, crease=0.10, h=0.45)
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        wool.add(cone(mix(e, w, 0.45), mix(e, w, 0.66), 5.0, 5.3), 3).add(hoop(mix(e, w, 0.74), 4.7, 1.0, P.along(e, w)[0], 1.0, 2.0), 0.7)
    sleeves(wool, J, -9, 0.80)
    wool.both(lambda x, y, z: 95 - z)

    smooth = wool.copy()

    def cable(u, v, wide=6.4):                                # two strands that cross; u across, v along
        w0 = np.abs((u / wide + 0.5) % 1 - 0.5) * wide
        q = (u / wide + 0.5) % 1 - 0.5
        a = np.exp(-((q * wide - 1.25 * np.sin(v * 0.50)) / 0.95) ** 2)
        b = np.exp(-((q * wide + 1.25 * np.sin(v * 0.50)) / 0.95) ** 2)
        return np.maximum(a * (0.65 + 0.35 * np.cos(v * 0.50)), b * (0.65 - 0.35 * np.cos(v * 0.50))) - 0.45 * np.exp(-((w0 - wide * 0.46) / 0.35) ** 2)

    low = lambda x, y, z: np.where(y < 0, 131 - 0.030 * x * x - z, 112 + 0.5 * np.clip(6 - np.abs(x), 0, 6) - z)

    def knit(x, y, z):
        trunk = step01(27, 24, np.abs(x)) * step01(2, -2, low(x, y, z))
        out = 1.05 * cable(np.arctan2(x, np.abs(y) + 2) * 13.5, z) * trunk
        for s in "lr":
            t = forearm(J, s, x, y, z)
            on = step01(25, 28, x * side_of(s))
            along = (x * side_of(s)) * 0.75 - z * 0.66
            out = out + 0.85 * cable(np.arctan2(y - J["lowerarm_" + s][1], (z - J["lowerarm_" + s][2]) * 0.75 + (x * side_of(s) - J["lowerarm_" + s][0] * side_of(s)) * 0.66) * 7.2, along) * on * (t < 0.68)
        return out
    wool.push(knit)
    wool.cut(cone((0, 0.4, 150), (0, 0, 172), 5.6, 7.0), 0.4)
    roll = Clay(wool.lo, wool.lo + (wool.n - 1) * wool.h, wool.h)
    roll.add(hoop((0, 0.6, 152.6), 7.6, 1.8, (8, 0, 0), 1.06, 1.3)).add(hoop((0, 0.4, 155.6), 7.3, 1.6, (8, 0, 0), 1.06, 1.3), 0.8)
    roll.push(lambda x, y, z: 0.22 * np.sin(np.arctan2(x, y) * 26))
    wool.merge(roll, 0.8)
    fig.piece("jumper", "Cloth", wool, 6800, dyes(WOOL, 1.25, 0.42, 0.14, 9, 3), P.limbs, small=1.15)

    # Waders: a bib to the breast, straps, legs like stove pipes
    wade = P.cloth(body, 3.7, 0.7, 5.0, crease=0.6)
    for s in "lr":
        kn, an = J["calf_" + s], J["foot_" + s]
        wade.add(cone(kn, mix(kn, an, 0.6), 7.8, 8.4), 4)
    wade.both(lambda x, y, z: np.maximum(-low(x, y, z), np.maximum(26 - z, np.where(z > 104, np.abs(x) - 20.5, -9))))
    shine = lambda c, x, y, z, n, b: mix(c, np.array((0.20, 0.17, 0.11), F)[None], (0.5 * step01(1.6, 1.2, np.abs(low(x, y, z) - 2.0)) + 0.55 * step01(0.36, 0.40, noise(x, y, z, 13, 9)) * (z < 90))[:, None])
    fig.piece("waders", "Leather", wade, 5200, dyes(OIL, 2.0, 0.45, 0.22, 9, 4, (44, (0.10, 0.085, 0.055), 0.5), shine), P.limbs)
    for k in (1, -1):
        st = laid(smooth, [(10.0 * k, -16, 126), (11.5 * k, -9, 145), (11 * k, 4, 151), (6 * k, 15, 138), (1.5 * k, 16, 114)], 1.7, 1.7, 0.6, 40)
        fig.piece("strap_%d" % (k > 0), "Leather", st, 450, dyes((0.175, 0.090, 0.042), 1.9, 0.45, 0.22, 6), trunk_only)
    clip = Clay((-14, -30, 122), (14, -8, 134), 0.36)
    for q in onto(wade, [(10.0, -20, 127.5), (-10.0, -20, 127.5)], 0.7):
        clip.add(block(q, (1.8, 0.8, 1.9), None, 0.5))
    fig.piece("clips", "Brass", clip, 300, patina(**OLD_BRASS), trunk_only)
    boots(fig, J, (0.085, 0.070, 0.055), 1.10, 42, 8.6, 1900, 0.5, (13,))
    for s in "lr":                                            # boot tops turned down, and soles of cork
        kn, an = J["calf_" + s], J["foot_" + s]
        c = Clay((min(kn[0], an[0]) - 14, -16, 28), (max(kn[0], an[0]) + 14, 18, 50), 0.45)
        at = mix(kn, an, 0.18)
        c.add(turned([(9.6, -6.5), (10.2, -1.0), (9.2, 4.0)], (at[0], at[1] + 0.8, 40.5))).shell(1.4)
        fig.piece("top_" + s, "Leather", c, 600, dyes((0.175, 0.100, 0.052), 1.9, 0.45, 0.22, 6), P.limbs)
        sole = Clay((min(an[0], J["ball_" + s][0]) - 11, -30, -1), (max(an[0], J["ball_" + s][0]) + 11, 13, 9), 0.42)
        sole.f[:] = P.resample(foot(J, s, 1.20), sole)
        sole.both(lambda x, y, z: z - 4.4)
        sole.push(lambda x, y, z: 0.3 * noise(x, y, z, 2.2, 3))
        fig.piece("sole_" + s, "Bone", sole, 500, dyes((0.40, 0.26, 0.135), 1.4, 0.45, 0.3, 2), P.limbs)

    # A coil of line from the left shoulder to the right hip
    rope = Clay((-30, -32, 86), (30, 32, 168), 0.4)
    for i in range(3):
        d = (i - 1) * 2.5
        pts = [(13.5 + 0.5 * d, -2, 156), (12.5 + 0.8 * d, -15, 146), (2 + d, -21, 126 + 0.5 * d), (-11 + d, -20, 108 + 0.6 * d), (-22, -4, 99 + d), (-16 + 0.4 * d, 14, 105 + d), (-2 + d, 20, 126 + 0.5 * d), (10 + 0.8 * d, 15, 147), (13.5 + 0.5 * d, -2, 156)]
        q = onto(smooth, [tuple(p) for p in kc.curve(pts, 60)], 2.4)
        for _ in range(3):
            q[1:-1] = 0.5 * q[1:-1] + 0.25 * (q[:-2] + q[2:])
        rope.add(path([tuple(v) for v in q], [1.25] * 60))
    rope.push(lambda x, y, z: 0.26 * np.sin((x - z + 0.6 * y) * 2.4))
    fig.piece("line", "Cloth", rope, 4600, dyes((0.44, 0.34, 0.19), 1.6, 0.35, 0.22, 4), trunk_only)

    # Three spare harpoons in a frame, fanned so that they show from above
    wood, iron, cork = (Clay((-42, 8, 78), (44, 36, 214), 0.42) for _ in range(3))
    tie = Clay((-20, 6, 100), (20, 30, 152), 0.42)
    for i, (lean, y) in enumerate(((-17, 21.5), (1.0, 24.0), (18, 21.8))):
        a = arr(-lean * 0.55, y, 92)
        b = arr(lean * 1.45, y + 1.0, 190 - abs(lean) * 0.35)
        up = (b - a) / np.linalg.norm(b - a)
        side = arr(up[2], 0, -up[0])
        wood.add(cone(a, b, 1.25, 1.1))
        iron.add(cone(b - up * 8, b, 1.6, 1.4)).add(cone(b, b + up * 17, 0.95, 0.12), 0.4)
        for k in (1, -1):
            iron.add(cone(b + up * 13, b + up * 5.6 + side * 4.2 * k, 0.5, 0.75), 0.3)
        cork.add(egg(mix(a, b, 0.80), (2.9, 2.9, 4.2), (0, math.degrees(math.atan2(up[0], up[2])), 0)))
        cork.cut(hoop(mix(a, b, 0.80), 3.1, 0.35, (0, math.degrees(math.atan2(up[0], up[2])), 0)), 0.2)
    for z in (108, 140):
        tie.add(path([(-15, 14, z), (-13, 23, z), (0, 26.5, z + 1), (13, 23, z), (15, 14, z)], [1.3] * 5), 0.4)
    tie.add(block((0, 19.6, 124), (4.2, 1.5, 19), None, 0.8), 0.6)
    fig.piece("shafts", "Fur", wood, 900, dyes((0.260, 0.145, 0.068), 1.6, 0.45, 0.25, 4), rigid("spine_04"))
    fig.piece("irons", "Steel", iron, 1200, dyes((0.36, 0.36, 0.35), 1.9, 0.4, 0.25, 4), rigid("spine_04"))
    fig.piece("corks", "Bone", cork, 700, dyes((0.44, 0.27, 0.135), 1.4, 0.45, 0.3, 2.2), rigid("spine_04"))
    fig.piece("frame", "Leather", tie, 900, dyes((0.150, 0.078, 0.036), 1.9, 0.45, 0.22, 6), rigid("spine_04"))
    fig.piece("belt", "Leather", girdle(P.cloth(body, 3.7, 0.15, 7.0, crease=0.1), 100, 1.8, 1.1), 900, dyes((0.150, 0.078, 0.036), 1.9, 0.5, 0.2, 5), P.limbs)
    fl, net = Clay((12, -2, 58), (30, 18, 100), 0.4), Clay((12, -2, 58), (30, 18, 100), 0.4)
    for (x, y, z), r in (((20.6, 7.0, 82), 4.0), ((21.6, 8.4, 73), 3.3)):
        fl.add(egg((x, y, z), (r, r, r)))
        for t in ((0, 0, 0), (90, 0, 0), (0, 90, 0), (45, 45, 0), (-45, 45, 0)):
            net.add(hoop((x, y, z), r + 0.1, 0.38, t))
    net.add(cone((18.4, 5.6, 98), (20.6, 7.0, 86), 0.5))
    hang = lambda p, r: {"chain_float_1": 1 - step01(81, 75, p[:, 2]), "chain_float_2": step01(81, 75, p[:, 2])}
    fig.piece("floats", "Brass", fl, 500, dyes((0.10, 0.30, 0.27), 1.2, 0.6, 0.2, 4), hang)
    fig.piece("net", "Cloth", net, 900, dyes((0.42, 0.33, 0.19), 1.5, 0.4, 0.2, 4), hang)
    return fig


# ---------------------------------------------------------------- Corvin Thrupp

def corvin():
    """A priest of the wick who stopped believing in it and is sorry for the trouble. The candle on his hat is out."""
    rig, J, fig, body = start("SK_Corvin", 0.80, 0.92, 0.15, rows=FULL)
    rig.chain("sash_l", "spine_05", [(6.2, -12.4, 146), (7.2, -14.6, 126), (7.8, -16.6, 104)])
    rig.chain("sash_r", "spine_05", [(-6.2, -12.4, 146), (-7.2, -14.6, 126), (-7.8, -16.6, 104)])
    skin, WHITE, PALE, KNIT, FELT = (0.56, 0.37, 0.285), (0.60, 0.585, 0.55), (0.40, 0.365, 0.295), (0.130, 0.150, 0.062), (0.115, 0.082, 0.058)
    face = Face(J, fem=0.35, age=0.45, gaunt=0.15, nose=1.12, hook=0.25, bags=0.3, smile=0.45, ears=1.25, brow=0.0, jaw=-0.3, lips=0.75, open_=1.12)
    glad(face, 1.1, 1.0)
    fig.piece("face", "Skin", face.clay, 4600, face.paint(skin, WHITE, (0.13, 0.25, 0.32), brow=1.0), P.head_only, small=2.1)
    glasses(fig, 2.45)
    hair = cap_hair(163.0, -3.6, (8.5, 10.0, 8.8), (0, 2.2, 171.6))
    rng = K_random(8)
    for i in range(46):                                       # tufts over the ears, never quite combed
        k = 1 if i % 2 else -1
        y, z = rng.uniform(-2.0, 9.0), rng.uniform(163, 173.5)
        x = 8.4 * math.sqrt(max(0.05, 1 - ((y - 2.2) / 10.4) ** 2))
        hair.add(path([(x * k, y, z), ((x + 1.7) * k, y + 1.4, z - 1.0), ((x + 2.5 + rng.uniform(-0.6, 0.9)) * k, y + 2.6, z - rng.uniform(2.2, 4.6))], [1.6, 1.2, 0.2]), 0.8)
    hair.both(lambda x, y, z: z + 0.24 * y - 177.2)            # nothing may stand up through the hat
    comb(hair, 30, 0.2)
    fig.piece("hair", "Fur", hair, 2200, dyes(WHITE, 1.35, 0.45, 0.18, 2.5), P.head_only, small=1.2)

    # The hat: flat, broad, a little sat upon; the harbour ribbon where a cord of the order was
    back = 0.24                                               # tipped back, so that one sees his face from above
    lean = lambda shape: (lambda x, y, z: shape[0](x, y, z + back * y), shape[1] - arr(0, 0, 7), shape[2] + arr(0, 0, 7))
    hat = Clay((-26, -26, 164), (26, 28, 198), 0.42)
    bend = lambda x, y: 1.5 * np.sin(np.arctan2(x, y) * 2 + 0.9) * step01(8, 21, np.hypot(x, y)) + 0.7 * np.sin(np.arctan2(x, y) * 5 + 2) * step01(12, 21, np.hypot(x, y))
    brim = turned([(17.9, 175.4), (18.6, 176.1), (18.0, 176.9)], (0, 0.8, 0))
    hat.add(lean((lambda x, y, z: brim[0](x, y, z - bend(x, y)), brim[1] - 4, brim[2] + 4)))
    hat.add(lean(turned([(9.9, 175.0), (9.9, 180.0), (9.6, 182.4)], (0, 0.8, 0))), 1.8).add(lean(egg((0, 0.8, 181.6), (9.4, 9.4, 4.4))), 1.6)
    hat.cut(egg((0, 0.8, 171.4), (8.6, 10.0, 8.4)), 0.3)
    hat.push(lambda x, y, z: 0.35 * noise(x, y, z, 7, 3) - 0.5 * step01(182, 186, z) * np.exp(-((x - 1.5) / 3.2) ** 2))
    fig.piece("hat", "Cloth", hat, 2600, dyes(FELT, 1.9, 0.45, 0.25, 6), rigid("head"), small=1.25)
    tape = Clay((-15, -15, 168), (15, 30, 190), 0.34)
    tape.add(lean(turned([(10.7, 177.0), (10.6, 181.4)], (0, 0.8, 0)))).shell(0.9)
    tape.add(lean(egg((9.2, 7.2, 179.4), (1.8, 1.8, 2.0))), 0.5)
    for d in ((2.6, 5.4, -1.4), (-1.4, 7.4, -0.6)):
        tape.add(lean(path([(9.4, 7.6, 179.4), (9.4 + d[0] * 0.6, 7.6 + d[1] * 0.6, 179.8), (9.4 + d[0] * 1.3, 7.6 + d[1] * 1.3, 179.0 + d[2])], [0.8, 1.5, 1.7])), 0.4)
    tape.both(lambda x, y, z: 8.8 - np.hypot(x, y - 0.8))     # only the ring: its lid showed through the crown
    fig.piece("band", "Cloth", tape, 900, ribbon(lambda x, y, z: np.arctan2(x, y - 0.8) * 11, 2.6), rigid("head"), small=1.3)
    cx, cy, up = -11.6, -5.6, 4.2
    wax = Clay((cx - 8, cy - 8, 172), (cx + 8, cy + 8, 200), 0.32)            # the candle: cold wax, a black wick, dribbles over the brim
    wax.add(cone((cx, cy, 175 + up), (cx - 0.4, cy, 186 + up), 2.4, 2.0)).add(egg((cx, cy, 175.8 + up), (3.8, 4.4, 1.6)), 1.4).cut(egg((cx - 0.4, cy, 186.9 + up), (1.4, 1.4, 1.2)), 0.4)
    for a, z in ((0.4, 180), (1.7, 182), (3.0, 178.6), (4.3, 181), (5.4, 179.4)):
        wax.add(path([(cx - 0.3 + 2.1 * math.cos(a), cy + 2.1 * math.sin(a), 185.5 + up), (cx + 2.4 * math.cos(a), cy + 2.4 * math.sin(a), z)], [0.4, 0.85]), 0.5)
    wax.both(lambda x, y, z: 176.1 + bend(x, y) - back * y - z)   # nothing of it under the brim
    fig.piece("candle", "Bone", wax, 800, dyes((0.66, 0.60, 0.46), 1.15, 0.55, 0.12, 5), rigid("head"))
    wk = Clay((cx - 4, cy - 4, 182 + up), (cx + 4, cy + 4, 194 + up), 0.26)
    wk.add(path([(cx - 0.4, cy, 185 + up), (cx - 0.3, cy, 188.4 + up), (cx + 0.8, cy, 190 + up)], [0.55, 0.5, 0.3]))
    fig.piece("wick", "Fur", wk, 90, dyes((0.02, 0.016, 0.014)), rigid("head"))

    hands(fig, J, skin, 0.90, tris=1700, small=1.1)
    for s in "lr":
        fig.piece("boot_" + s, "Leather", foot(J, s, 0.98), 520, dyes((0.085, 0.048, 0.028), 1.9, 0.5, 0.2, 8), P.limbs)

    def scorch(c, x, y, z, n, b):                             # an old burn at the hem, darned with green wool
        a = np.arctan2(x, y)
        burnt = step01(3.0, 0.0, z - 15 - 5 * np.clip(noise(a * 5, 0 * z, 0 * z, 1.0, 4), 0, 1))
        c = mix(c, np.array((0.13, 0.085, 0.055), F)[None], (0.75 * burnt)[:, None])
        return c
    skirt(fig, "cassock", "Cloth", PALE, [(8, 27.0), (36, 23.0), (64, 18.4), (90, 14.8), (103, 13.2)], FULL, (11, 0.8, 9), 2.0, 1.1, None, lambda x, y, z: 9 + 0.9 * np.sin(np.arctan2(x, y) * 9), 5200, dyes(PALE, 1.4, 0.42, 0.18, 10, 4, None, scorch))
    gown = P.cloth(body, 1.2, 0.3, 6.0, crease=0.35)
    gown.both(lambda x, y, z: np.where(np.abs(x) < 24, 96 - z, -9))
    P.hide_sleeve(gown, J)
    gown.add(turned([(7.6, 149), (6.9, 154), (6.7, 158)], (0, 0.4, 0), None, 0.98), 1.0)
    fig.piece("gown", "Cloth", gown, 1500, dyes(PALE, 1.35, 0.42, 0.16, 6), P.limbs)
    but = Clay((-3, -32, 20), (3, -6, 152), 0.32)
    for q in onto(gown, [(0, -18, z) for z in range(106, 149, 5)], 0.2):
        q = arr(0, q[1], 106 + 5 * round((q[2] - 106) / 5))
        pebble(but, q, (0.8, 0.6, 0.8))
    fig.piece("buttons", "Bone", but, 420, dyes((0.10, 0.06, 0.04), 1.8), trunk_only)

    # The cardigan: thick rib, too long in the sleeve, leather at the elbows
    card = P.cloth(body, 2.4, 0.25, 3.0, crease=0.3, h=0.45)
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        card.add(cone(mix(e, w, 0.2), mix(e, w, 0.80), 5.4, 6.2), 3).add(hoop(mix(e, w, 0.93), 5.0, 1.2, P.along(e, w)[0], 1.0, 2.0), 0.9)
    sleeves(card, J, -9, 1.0)
    card.both(lambda x, y, z: 88 - z)
    card.add(hoop((0, -1.4, 91), 18.0, 1.9, None, 0.86, 2.0), 1.5)
    open_ = lambda x, z: np.abs(x) - 3.0 - 7.0 * step01(106, 148, z) - 3.0 * step01(104, 88, z)
    smooth = card.copy()
    card.push(lambda x, y, z: np.where(np.abs(x) < 24, 0.36 * np.sin(np.arctan2(x, -y) * 38), 0.32 * np.sin(np.arctan2(y + 1, z - 130 + 0.9 * (np.abs(x) - 24)) * 18)))
    slit = lambda x, y, z: np.where((y < 0) & (np.abs(x) < 23), -open_(x, z), -9)
    ribbed = card.copy()                                      # light version: solid and without ribs in the mesh, they stay in its normals
    ribbed.both(slit)
    bare = smooth.copy()
    bare.both(slit)
    card.shell(1.7)
    card.both(slit)
    fig.plain = {"cardigan": (ribbed, bare, 1.0)}

    def wear(c, x, y, z, n, b):
        out = np.zeros(len(x), F)
        for s in "lr":
            e = J["lowerarm_" + s]
            d = np.hypot(x - e[0], (z - e[2]) * 0.9) + 60 * (y < e[1] + 1)
            out = np.maximum(out, step01(5.6, 5.0, d))
        c = mix(c, np.array((0.19, 0.095, 0.045), F)[None], (0.95 * out)[:, None])
        edge = (y < 0) * (np.abs(x) < 23) * step01(3.0, 2.6, open_(x, z))
        return mix(c, np.array((0.215, 0.225, 0.100), F)[None], (0.7 * edge)[:, None])
    fig.piece("cardigan", "Cloth", card, 7000, dyes(KNIT, 1.55, 0.42, 0.22, 7, 3, None, wear), P.limbs, small=1.1)
    odd = Clay((-16, -34, 88), (0, -8, 128), 0.32)
    marks = onto(smooth, [(-9.0, -24, 92), (-8.4, -24, 98.5), (-8.2, -24, 105), (-8.6, -24, 111.5)], 0.5)
    for i, q in enumerate(marks):
        pebble(odd, q, (1.5 if i % 2 else 1.2, 0.8, 1.5 if i % 2 else 1.2))
    fig.piece("odd", "Brass", odd, 340, patina(**OLD_BRASS), trunk_only)

    # A stole whose flames he has unpicked: the marks still show
    for k, name in ((1, "l"), (-1, "r")):
        c = laid(smooth, [(5.4 * k, 3, 155.5), (5.9 * k, -8, 151.5), (6.4 * k, -13.4, 143), (7.0 * k, -15.6, 126), (7.4 * k, -17.6, 100)], 3.3, 1.5, 0.7, 34, 0.36, lambda x, y, z: 103 - z)
        ghost = lambda x, y, z: mix(np.array((0.175, 0.140, 0.105), F)[None], np.array((0.330, 0.280, 0.200), F)[None],
                                    (0.9 * step01(0.6, 0.2, np.abs(np.hypot((np.abs(x) - 7) * 1.5, (z % 11) - 5) - 2.4)))[:, None])
        rim = lambda c_, x, y, z, n, b, g=ghost: mix(g(x, y, z) * (c_ / 0.5), np.array(CREAM, F)[None], (0.9 * step01(107.0, 106.4, z) * step01(0, 0.4, np.sin(z * 3.4)))[:, None])
        nm = "sash_" + name

        def hang(p, r, nm=nm):
            a = step01(146, 138, p[:, 2])
            b = step01(130, 122, p[:, 2])
            base = r.skin(p, only=("spine_05", "clavicle", "neck"))
            return blend_weights(base, {nm + "_1": 1 - b, nm + "_2": b}, a)
        fig.piece("stole_" + name, "Cloth", c, 900, dyes((0.5, 0.5, 0.5), 1.5, 0.45, 0.1, 5, 4, None, rim), hang)

    # The bag: tea, matches he does not use, candles he cannot throw away
    bag = Clay((10, -14, 72), (30, 14, 104), 0.42)
    bag.add(block((19.5, 0.5, 86), (3.4, 9.0, 8.4), (0, 0, 8), 2.0)).add(block((21.0, 0.6, 90.5), (3.2, 9.4, 4.6), (0, 0, 8), 1.4), 0.4)
    bag.push(lambda x, y, z: 0.4 * noise(x, y, z, 6, 4))
    fig.piece("bag", "Leather", bag, 900, dyes((0.205, 0.110, 0.052), 1.9, 0.45, 0.24, 6), rigid("pelvis"))
    sticks = Clay((12, -12, 88), (28, 12, 112), 0.36)
    for i, (y, z) in enumerate(((-6.4, 103), (-3.0, 106), (0.6, 102.5), (4.2, 105), (7.0, 101.6))):
        sticks.add(cone((18.8 + 0.5 * (i % 2), y, 90), (19.4 + 0.7 * (i % 3), y * 1.06, z), 1.35, 1.15)).add(cone((19.4 + 0.7 * (i % 3), y * 1.06, z), (19.5 + 0.7 * (i % 3), y * 1.08, z + 1.8), 0.3))
    fig.piece("sticks", "Bone", sticks, 700, dyes((0.66, 0.60, 0.46), 1.2, 0.5, 0.15, 5), rigid("pelvis"))
    strap = laid(smooth, [(19, -3, 97), (15, -14, 107), (4, -19, 122), (-6, -16, 138), (-11, -6, 151), (-10, 7, 148), (-2, 16, 130), (10, 14, 110), (18.6, 5, 97)], 1.5, 2.9, 0.6, 70)
    fig.piece("strap", "Leather", strap, 1100, dyes((0.205, 0.110, 0.052), 1.9, 0.45, 0.22, 6), trunk_only)
    return fig


FIGURES = dict(SK_Wenna=wenna, SK_Isolt=isolt, SK_Corvin=corvin)
LIGHT = 11900                                                  # triangles of the light version


def grade(fig, name, budget, size):
    """The same sculpt as another mesh: name, triangles, size of its sheets."""
    one = K.Figure(name, fig.rig)
    total = sum(p.tris for p in fig.pieces)
    for p in fig.pieces:                                       # heads keep more of their share when there is little to give
        share = budget / total
        if budget < total and p.name in ("face", "hat", "hair", "scarf"):
            share *= 1.25
        clay = p.clay
        if budget < total and p.name in getattr(fig, "plain", {}):  # thin cloth tears when thinned out: mesh from the plain clay, normals and paint from the fine one
            fine, plain, more = fig.plain[p.name]
            clay = fine.copy()
            clay.surface = plain.surface
            share *= more
        q = K.Piece(p.name, p.mat, clay, max(24, int(p.tris * share)), p.paint, p.weigh, p.small)
        one.pieces.append(q)
    one.build()
    one.bake(size, HOME)
    return one


def look(fig, folder):
    K.studio((460, 720), 16)
    K.floor()
    for name, yaw, pitch, dist, at, wide in (("front", 25, 8, 900, (0, 0, 98), 222), ("back", 205, 12, 900, (0, 0, 98), 222), ("game", 35, 52, 900, (0, 0, 92), 222), ("face", 14, 4, 118, (0, -4, 167), None)):
        K.shoot(os.path.join(folder, "%s_%s.png" % (fig.name, name)), at, yaw, pitch, dist, 60, wide)


def main():
    words = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    wanted = [n for n in words[0].split(",") if n in FIGURES] if words else list(FIGURES)
    draft = "draft" in words
    only = next((w[5:] for w in words if w.startswith("only=")), "")      # one of the two at a time, where a run may not take long
    looks = next((w[5:] for w in words if w.startswith("look=")), "")
    for name in wanted:
        began = time.time()
        fig = FIGURES[name]()
        K.say("%s sculpted in %.0f s, %d pieces, %d triangles asked" % (name, time.time() - began, len(fig.pieces), sum(p.tris for p in fig.pieces)))
        facts = {}
        for suffix, budget, size in (("", LIGHT, 1024),) if draft else (("", LIGHT, 1024), ("_HD", 78000, 2048)):
            if only and only != ("rich" if suffix else "light"):
                continue
            one = grade(fig, name + suffix, budget if not draft else 40000, size)
            if not draft:
                one.export(HOME)
            me = one.obj.data
            v = K.verts_of(me)
            facts[name + suffix] = dict(tris=len(me.loop_triangles), slots=[m.name.split(".")[0] for m in me.materials], hulls=0, size=[round(float(x), 1) for x in v.max(0) - v.min(0)],
                                        kind="skinned", pivot="Base", collision="Off", bones=len(fig.rig.arm.data.bones), pictures=["T_%s_C" % (name + suffix)[3:], "T_%s_N" % (name + suffix)[3:]],
                                        extra_bones=sorted(fig.rig.extra))
            if looks:
                look(one, looks) if suffix == "_HD" or draft else None
            if suffix == "" and not draft:
                one.obj.hide_render = True
                bpy.data.objects.remove(one.obj)
        if not draft:
            kc.update_manifest(HOME, facts, "manifest_companions.json")
        K.say("%s done in %.0f s" % (name, time.time() - began))


if __name__ == "__main__":
    main()
