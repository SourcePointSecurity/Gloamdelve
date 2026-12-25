"""The bodies of version three: the Wickblade and the Clockwright, four new foes, and the five people of the Mooring.

Called through make_people.py, whose helpers they use. All original; the notes in Docs/DESIGN_V3.md say who they are.
"""
from kit_people import *                                     # noqa: F401,F403
import kit_people as K
import kit_common as kc
import make_people as P

arr, side_of, dyes = P.arr, P.side_of, dye
SKIN = lambda p, r: r.skin(p)
TAIL = [(97, 17, -1.5, 0.80), (72, 21.5, -0.6, 0.86), (46, 26, 0.2, 0.92)]
OLD_BRASS = dict(base=(0.44, 0.27, 0.10), amount=0.55)


# ---------------------------------------------------------------- What several of them share

def start(name, girth, broad=1.0, fem=0.0, belly=0.0, rows=None):
    rig = Rig()
    if rows:
        ring_chains(rig, "robe", 8, rows)
    return rig, rig.at, Figure(name, rig), torso(rig.at, girth, broad, fem=fem, belly=belly)


def forearm(J, s, x, y, z):
    """How far along the forearm a place lies: 0 elbow, 1 wrist."""
    e, w = J["lowerarm_" + s], J["hand_" + s]
    d = w - e
    return ((x - e[0]) * d[0] + (y - e[1]) * d[1] + (z - e[2]) * d[2]) / float(d @ d)


def sleeves(c, J, low=-9.0, high=9.0):
    """Keeps only the part of the arms between two shares of the forearm; the trunk stays."""
    s0, x, y, z = c.axes()
    for s in "lr":
        t = forearm(J, s, x, y, z)
        L = float(np.linalg.norm(J["hand_" + s] - J["lowerarm_" + s]))
        cut = np.maximum((t - high) * L, (low - t) * L)
        c.f = np.where((x * side_of(s) > 24) & (z > 72), np.maximum(c.f, cut), c.f).astype(F)
    return c


def arms(fig, body, J, colour, tris=2600, high=1.0, extra=None, near=23.0):
    """Bare arms, from the shoulder to the wrist."""
    c = body.copy()
    c.both(lambda x, y, z: np.where(np.abs(x) < 23.5, np.maximum(near - np.abs(x), 124 - z), np.where(z < 74, 9, -9)))
    sleeves(c, J, -1.2, high)
    fig.piece("arms", "Skin", c, tris, dyes(colour, 1.2, 0.6, 0.14, 6, extra=extra), P.limbs, small=1.1)


def hands(fig, J, colour, thick=1.0, mat="Skin", tris=2100, small=1.35, paint=None):
    for s in "lr":
        fig.piece("hand_" + s, mat, hand(J, s, thick), tris, paint or dyes(colour, 1.25, 0.6, 0.12, 3), SKIN, small=small)


def boots(fig, J, colour, size=1.0, top=30.0, wide=6.0, tris=1700, folds=0.5, buckles=(), dirt=0.7):
    for s in "lr":
        kn, an = J["calf_" + s], J["foot_" + s]
        c = Clay((min(kn[0], an[0]) - 13, -30, -2), (max(kn[0], an[0]) + 13, 15, top + 8), 0.45)
        c.f[:] = P.resample(foot(J, s, size), c)
        share = min((top + 4 - an[2]) / (kn[2] - an[2]), 1.0)
        c.add(cone(an + arr(0, 0, 4), mix(an, kn, share) + arr(0, 1.4, 0), wide * 0.80, wide), 3)
        c.push(lambda x, y, z: folds * np.sin(z * 0.85 + 2.2 * noise(x, y, z, 8, 3)) * step01(6, 11, z))
        c.both(lambda x, y, z: z - top - 1.2 * np.sin(y * 0.4))
        for z0 in buckles:
            c.add(hoop(mix(an, kn, (z0 - an[2]) / (kn[2] - an[2])) + arr(0, 0.9, 0), wide * (0.86 + 0.14 * z0 / top) + 0.2, 0.6, None, 1.02, 2.0), 0.3)
        fig.piece("boot_" + s, "Leather", c, tris, dyes(colour, 1.9, 0.45, 0.22, 7, 2, (15, (0.05, 0.04, 0.03), dirt)), P.limbs)


def trousers(fig, body, colour, grow=1.0, low=20.0, high=101.0, fold=0.8, crease=0.6, tris=3800, mat="Cloth", seed=5.0, extra=None):
    c = P.cloth(body, grow, fold, seed, crease=crease)
    c.both(lambda x, y, z: np.maximum(z - high, low - z))
    fig.piece("legs", mat, c, tris, dyes(colour, 1.7, 0.5, 0.2, 8, extra=extra), P.limbs)
    return c


def skirt(fig, name, mat, colour, profile, rows, folds=(7, 0.85, 9), seed=3.0, wall=1.1, gap=None, hem=None, tris=4600, paint=None, h=0.55, low=None):
    lo = profile[0][0]
    c = Clay((-48, -48, lo - 6), (48, 48, profile[-1][0] + 2), h)
    c.add(flare(profile, folds, seed))
    c.shell(wall)
    if gap:
        c.both(gap)
    if hem:
        c.both(lambda x, y, z: hem(x, y, z) - z)
    fig.piece(name, mat, c, tris, paint or dyes(colour, 1.8, 0.45, 0.25, 9, 4), lambda p, r: P.robe_weights(p, r, rows))
    return c


def onto(clay, points, lift=0.3):
    """Lays points on the surface of a clay."""
    q = np.array(points, F)
    for _ in range(12):
        q = q - clay.slope(q) * np.clip(clay.sample(q) - lift, -3, 3)[:, None]
    return q


def line_on(c, clay, points, r=0.5, n=24, lift=0.2):
    """A cord along the surface of a clay."""
    fine = [tuple(q) for q in kc.curve([tuple(p) for p in points], n)]
    q = onto(clay, fine, lift)
    c.add(path([tuple(p) for p in q], [r] * n))


def curls(c, rng, spots, size=(1.5, 2.6), k=0.8):
    for q in spots:
        r = rng.uniform(*size)
        c.add(egg(q, (r, r * rng.uniform(0.8, 1.1), r * rng.uniform(0.8, 1.1))), k)


def cap_hair(low=164.0, front=-7.4, size=(8.3, 9.9, 9.3), back=(0.4, 1.9, 173.2)):
    """Hair that covers the skull and leaves the face free."""
    c = Clay((-15, -15, 150), (15, 19, 192), 0.32)
    c.add(egg(back, size))
    c.cut(egg((0, -12.4, 166.2), (6.6, 8.2, 8.4)), 1.4)
    c.both(lambda x, y, z: np.maximum(low + 0.62 * np.clip(4 - y, 0, 9) - z, front - y - 0.0 * x))
    return c


def comb(c, count=24, deep=0.16, seed=4.0, at=(0, 168)):
    c.push(lambda x, y, z: (deep * np.sin(np.arctan2(x, z - at[1]) * count + 2.4 * noise(x, y, z, 6)) + deep * 0.5 * np.sin(np.arctan2(x, z - at[1]) * count * 2.3 + 2 * noise(x, y, z, 4))
                            + 0.22 * noise(np.arctan2(x, z - at[1]) * 9, y * 0.25, z * 0.1, 1.6, seed)) * step01(-9.5, -3, y))


def patch_on(c, u, z, seed, colours, share=0.5, size=(11.0, 12.0), thread=(0.40, 0.33, 0.22)):
    """Square patches with a running stitch, set a little askew. u runs around, z up."""
    q, v = u / size[0], z / size[1] + 0.37 * seed
    i, j = np.floor(q), np.floor(v)
    rnd = lambda k: np.abs(np.sin(i * 12.9898 + j * 78.233 + seed * 3.7 + k * 41.3) * 43758.5453) % 1.0
    tilt = (rnd(1) - 0.5) * 0.7
    a, b = (q - i - 0.5) * size[0], (v - j - 0.5) * size[1]
    a, b = a * np.cos(tilt) - b * np.sin(tilt), a * np.sin(tilt) + b * np.cos(tilt)
    d = np.maximum(np.abs(a) - size[0] * (0.24 + 0.12 * rnd(2)), np.abs(b) - size[1] * (0.24 + 0.12 * rnd(3)))
    on = (rnd(4) < share) * step01(0.15, -0.15, d)
    which = np.minimum((rnd(5) * len(colours)).astype(int), len(colours) - 1)
    c = mix(c, (np.array(colours, F)[which] * (0.85 + 0.3 * rnd(6))[:, None]).astype(F), (0.92 * on)[:, None])
    stitch = (rnd(4) < share) * step01(0.32, 0.18, np.abs(d + 0.75)) * step01(-0.1, 0.3, np.sin((a + b) * 3.6))
    return mix(c, np.array(thread, F)[None], (0.8 * stitch)[:, None])


def trunk_only(p, r):
    return r.skin(p, only=("spine", "pelvis", "clavicle"))


# ---------------------------------------------------------------- The Wickblade

def wickblade():
    """A thief of lamps: lean, soot black, a tailed coat stitched with burning wick, one ragged shoulder cape, an ember scarf."""
    rig, J, fig, body = start("SK_Wickblade", 0.88, 0.97, 0.15, rows=TAIL)
    SOOT, SLATE, EMBER = (0.030, 0.030, 0.036), (0.060, 0.072, 0.092), (0.34, 0.085, 0.020)
    for i, x in enumerate((-3.0, 3.6)):                      # the two ends of the scarf
        rig.chain("cape_%d" % i, "spine_05", [(x, 10.5, 150), (x * 1.6, 15.0, 131 - 2 * i), (x * 2.4, 18.0, 110 - 5 * i), (x * 3.0, 20.0, 91 - 9 * i)])
    rig.chain("lantern", "pelvis", [(20.4, -5.4, 95), (22.0, -6.2, 76)])
    rig.chain("chain_vial", "pelvis", [(20.4, 5.5, 95), (22.0, 6.4, 80)])
    face = Face(J, fem=0.35, gaunt=0.35, hook=0.25, jaw=-0.3, smile=0.16, open_=0.92)
    fig.piece("face", "Skin", face.clay, 7000, face.paint((0.40, 0.225, 0.145), (0.015, 0.012, 0.012), (0.50, 0.25, 0.04), 0.12, kohl=0.7), P.head_only, small=2.4)
    hair = cap_hair(165.5, -8.6, (8.2, 9.8, 9.4))
    for i, x in enumerate(np.linspace(-6.4, 6.4, 11)):       # swept back and up, badly cut
        z, y = 182.4 - 0.11 * x * x + 0.8 * math.sin(i * 2.3), -5.6 + 0.05 * x * x
        hair.add(path([(x * 0.9, y - 2.0, z - 4.2), (x * 1.05, y + 0.6, z), (x * 1.15 + 0.6 * math.sin(i * 1.7), y + 6, z + 1.3), (x * 1.2 + math.sin(i * 2.9), y + 11 + 1.5 * math.cos(i), z - 0.6)], [0.6, 1.15, 1.1, 0.15]), 0.7)
    for k in (1, -1):
        hair.add(path([(7.2 * k, -3.6, 174), (8.2 * k, -1.4, 169), (7.9 * k, 0.4, 164.4)], [1.5, 1.3, 0.4]), 0.9)
    for x in (-5, -1.8, 1.6, 4.8):
        hair.add(path([(x, 9.4, 172), (x * 1.1, 11.4, 166), (x * 1.2, 11.0 + abs(x) * 0.1, 160.5)], [2.6, 2.1, 0.5]), 1.2)
    comb(hair, 34, 0.17)
    hair.push(lambda x, y, z: 0.16 * np.sin(x * 5.2 + 1.5 * noise(x, y, z, 5, 2)) * step01(176, 179, z))
    ash = lambda c, x, y, z, n, b: mix(c, np.array((0.36, 0.34, 0.31), F)[None], (step01(1.6, 0.9, np.abs(x + 3.2 - 0.12 * (z - 178))) * step01(176, 179, z + 0.3 * np.clip(-y, 0, 9)))[:, None])
    fig.piece("hair", "Fur", hair, 3400, dyes((0.026, 0.022, 0.022), 1.9, 0.4, 0.2, 3, extra=ash), P.head_only, small=1.5)
    hands(fig, J, (0.38, 0.21, 0.135), 0.92, small=1.5)
    trousers(fig, body, SLATE, 0.6, 24, 101, 0.4, 0.45)
    boots(fig, J, SOOT, 0.97, 44, 6.7, 2600, 0.45, (13, 24, 35))

    # Coat: black hide, close, the collar up
    coat = P.cloth(body, 1.9, 0.35, 7.0, h=0.55, crease=0.45)
    coat.add(cone((0, 1.0, 149), (0, 0.6, 156), 9.6, 8.6), 3)
    collar = Clay(coat.lo, coat.lo + (coat.n - 1) * coat.h, coat.h)
    collar.f[:] = coat.FAR
    collar.add(turned([(9.6, 149), (10.0, 154), (11.2, 161)], (0, 1.2, 0), None, 0.96)).shell(1.1)
    collar.both(lambda x, y, z: np.where(y < 0, 5.0 + 0.45 * (z - 150) - np.abs(x), -9))
    sleeves(coat, J, -9, 0.66)
    coat.both(lambda x, y, z: 95 - z)
    coat.cut(cone((0, 0.6, 150), (0, 0.4, 172), 7.0, 7.6), 0.5)
    coat.merge(collar, 0.8)
    coat.push(lambda x, y, z: -0.35 * seams(x - 0.6, 200, 0.4) * (y < 0) - 0.28 * seams(z - 121 - 0.02 * x * x, 200, 0.35))
    fig.piece("coat", "Leather", coat, 8200, dyes(SOOT, 2.6, 0.5, 0.22, 8, 6), P.limbs)
    tails = skirt(fig, "tails", "Leather", SOOT, [(40, 27.5), (60, 24.6), (80, 21.0), (94, 18.4), (103, 15.8)], TAIL, (6, 0.9, 10), 2.0, 1.1,
                  lambda x, y, z: np.where(y < 0, 5.0 + step01(102, 60, z) * 16.0 - np.abs(x), 0.5 + step01(92, 42, z) * 4.5 - np.abs(x) - 60 * (z > 90)),
                  lambda x, y, z: 41 + 26 * step01(9, -7, y) + 1.6 * np.sin(np.arctan2(x, y) * 13) + 1.1 * np.sin(np.arctan2(x, y) * 31), 5200, dyes(SOOT, 2.6, 0.45, 0.25, 9, 4, (54, (0.05, 0.045, 0.040), 0.5)))
    # Wick sewn along the seams, alight
    wick = Clay((-62, -45, 38), (62, 45, 166), 0.42)
    for k in (1, -1):
        s = "l" if k > 0 else "r"
        sh, el, wr = J["upperarm_" + s], J["lowerarm_" + s], J["hand_" + s]
        line_on(wick, coat, [(2.2 * k, 12, 146), (6.5 * k, 13, 138), (8.5 * k, 12, 124), (5.0 * k, 12, 110), (2.0 * k, 13, 98)], 0.42, 30)
        line_on(wick, coat, [sh + arr(-3 * k, 1.0, 7), sh + arr(4 * k, 1.5, 6), mix(sh, el, 0.6) + arr(3 * k, 2, 5), el + arr(2 * k, 3, 5), mix(el, wr, 0.55) + arr(2 * k, 3, 5)], 0.42, 34)
        line_on(wick, tails, [(4.6 * k, 16, 92), (6.4 * k, 20, 78), (8.6 * k, 24, 62), (11.0 * k, 26, 47)], 0.42, 22)
        line_on(wick, coat, [(3.6 * k, -13, 146), (4.6 * k, -14, 134), (4.4 * k, -13, 118), (3.8 * k, -13, 102)], 0.38, 26)
    fig.piece("wick", "Amber", wick, 3000, dyes((1.0, 0.42, 0.10), spots=0.35, scale=3), lambda p, r: P.robe_weights(p, r, TAIL))
    # Bound forearms
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        P.tube_at(fig, "bound_" + s, "Cloth", mix(e, w, 0.52), mix(e, w, 1.04), [(4.9, 0), (4.3, 0.45), (3.5, 0.95), (3.4, 1.0)], 1100, dyes((0.26, 0.225, 0.17), 1.5, 0.4, 0.25, 4), lambda p, r: r.skin(p, never=FINGERS + ["thumb"]), 0, 0.34,
                  extra=lambda c, a, b, rot, L, s=s: c.push(lambda x, y, z: 0.32 * np.sin(forearm(J, s, x, y, z) * 38 + 1.2 * np.sin(np.arctan2(y, z - 100) + x))))
        P.tube_at(fig, "cuff_" + s, "Leather", mix(e, w, 0.40), mix(e, w, 0.68), [(6.0, 0), (6.0, 0.2), (5.5, 0.85), (5.9, 1.0)], 800, dyes((0.13, 0.062, 0.028), 1.9, 0.45, 0.2, 5), P.side_only(s, "lowerarm", "lowerarm_twist_01", "lowerarm_twist_02"), 1.0, 0.38,
                  bands=((0.28, 6.0, 0.55), (0.72, 5.8, 0.55)))
    # Ragged cape over the left shoulder only
    a, e = J["upperarm_l"], J["lowerarm_l"]
    shroud = Clay((-22, -30, 96), (46, 32, 164), 0.5)
    shroud.add(cone((0, 0.8, 149), a, 10.0, 9.8), 6).add(cone(a, mix(a, e, 0.92), 10.0, 11.0), 6).add(egg((8, 1.5, 132), (15.5, 16.5, 22)), 8)
    shroud.push(lambda x, y, z: 1.35 * np.sin(np.arctan2(x - 6, -y) * 11 + 2.4 * noise(x, y, z, 13, 3)) * step01(152, 122, z) + 0.4 * noise(x, y, z, 5, 8) + 0.5 * np.sin(z * 0.7 + x * 0.35 + 3 * noise(x, y, z, 9, 4)) * step01(136, 150, z))
    shroud.shell(1.0)
    rag = lambda x, y: 118 - 0.30 * x + 3.0 * noise(np.arctan2(x - 6, y) * 6, 0 * x, 0 * x, 1.0, 2) + 2.0 * np.abs(np.sin(np.arctan2(x - 6, y) * 8))
    shroud.both(lambda x, y, z: np.maximum(rag(x, y) - z, -9.0 - x + 0.35 * (150 - z) * -1))


    def edge(c, x, y, z, n, b):                              # patched with other people's coats, stitched, singed at the hem
        a = np.arctan2(x - 6, y)
        c = patch_on(c, a * 14, z, 4, ((0.105, 0.046, 0.028), (0.026, 0.052, 0.060)), 0.45)
        return mix(c, np.array((0.012, 0.010, 0.010), F)[None], (0.9 * step01(5.0, 0.5, z - rag(x, y)))[:, None])
    fig.piece("shroud", "Cloth", shroud, 4600, dyes((0.062, 0.060, 0.066), 1.9, 0.4, 0.28, 8, 7, None, edge), P.mantle_weights)
    # Scarf
    scarf = Clay((-20, -22, 138), (20, 22, 166), 0.4)
    scarf.add(hoop((0, 0.6, 152.8), 9.3, 3.0, (9, 0, 0), 1.02, 1.1)).add(hoop((0.6, 0.2, 156.6), 8.6, 2.2, (15, 5, 0), 1.02, 1.0), 0.5)
    scarf.add(egg((0, 11.0, 150), (6.6, 3.8, 4.2)), 2)
    scarf.push(lambda x, y, z: 0.6 * np.sin(z * 1.2 - 0.3 * np.abs(x) + 2.6 * noise(x, y, z, 8, 6)) + 0.3 * noise(x, y, z, 4, 2))
    scarf.cut(cone((0, 0, 148), (0, -0.6, 170), 6.6, 7.8), 0.8)
    fig.piece("scarf", "Cloth", scarf, 3000, dyes(EMBER, 1.9, 0.4, 0.22, 6, 5), P.mantle_weights)
    for i, x in enumerate((-3.0, 3.6)):
        pts = [arr(x, 11.6, 151), arr(x * 1.6, 16.2, 131 - 2 * i), arr(x * 2.4, 19.2, 110 - 5 * i), arr(x * 3.0, 21.2, 91 - 9 * i)]
        ends = Clay((-18, 4, 74), (20, 28, 158), 0.4)
        ends.add(path([tuple(q) for q in kc.curve([tuple(p) for p in pts], 14)], [2.6 + 1.5 * j / 13 for j in range(14)]))
        zs, ys = [p[2] for p in pts][::-1], [p[1] for p in pts][::-1]
        ends.both(lambda x1, y, z, zs=zs, ys=ys: np.abs(y - np.interp(z, zs, ys) - 0.7 * np.sin(x1 * 1.1 + z * 0.12)) - 0.55)
        ends.both(lambda x1, y, z, i=i: 90 - 9 * i + 1.6 * np.abs(np.sin(x1 * 1.7)) - z)
        burnt = lambda c, x1, y, z, n, b, i=i: mix(c, np.array((0.02, 0.012, 0.010), F)[None], step01(104 - 9 * i, 92 - 9 * i, z + 2 * noise(x1, y, z, 3, 2))[:, None])

        def weigh(p, r, i=i, pts=pts):
            zz = [q[2] for q in pts]
            a, b, c1 = step01(zz[0] + 1, zz[0] - 7, p[:, 2]), step01(zz[1] + 5, zz[1] - 5, p[:, 2]), step01(zz[2] + 5, zz[2] - 5, p[:, 2])
            return {"spine_05": 1 - a, "cape_%d_1" % i: a * (1 - b), "cape_%d_2" % i: a * b * (1 - c1), "cape_%d_3" % i: a * b * c1}
        fig.piece("end_%d" % i, "Cloth", ends, 1100, dyes(EMBER, 1.8, 0.4, 0.22, 6, 5 + i, None, burnt), weigh)
    # Belt, buckle, sheaths crossed behind, stolen lamps
    fig.piece("belt", "Leather", P.belt(J, 100, 17.0, 1.1, 1.1, 0.80, -1.5), 1100, dyes((0.115, 0.055, 0.026), 1.9, 0.5, 0.2, 5), P.limbs)
    m = Clay((-22, -24, 88), (24, 24, 152), 0.35)
    m.add(hoop((0, -15.6, 100), 2.6, 0.7, (86, 0, 0))).add(egg((0, -16.2, 100), (1.3, 0.8, 1.3)))
    m.add(egg((5.4, -13.6, 147), (2.0, 1.0, 2.0))).add(hoop((5.4, -13.9, 147), 2.2, 0.45, (90, 0, 0)))
    fig.piece("buckle", "Brass", m, 700, patina(**OLD_BRASS), P.limbs)
    sh = Clay((-26, 8, 84), (26, 27, 122), 0.4)
    for k in (1, -1):
        sh.add(cone((13 * k, 15.0 + k * 0.8, 112), (-10 * k, 17.0 + k * 0.8, 93), 2.1, 1.5, ((0, 1, 0), 0.55)))
        sh.add(hoop(tuple(mix(arr(13 * k, 15.0 + k * 0.8, 112), arr(-10 * k, 17.0 + k * 0.8, 93), 0.06)), 2.0, 0.6, (0, 50 * k, 0)), 0.3)
    fig.piece("sheaths", "Leather", sh, 900, dyes((0.13, 0.062, 0.028), 1.9, 0.45, 0.2, 5), P.rigid("pelvis"))
    P.add_lantern(fig, rig, (20.4, -5.4, 95), "lantern_1", 0.80)
    v = Clay((15, 0, 76), (28, 12, 98), 0.3)
    for i, (x, y, z) in enumerate(((20.6, 4.0, 86), (22.2, 7.2, 82.5))):
        v.add(cone((20.4, 5.5, 95), (x, y, z + 3), 0.35)).add(turned([(0.6, 3.4), (1.0, 2.6), (1.9, 0.6), (2.0, -2.2), (1.2, -3.2)], (x, y, z)), 0.2)
    fig.piece("vials", "Amber", v, 400, dyes((0.80, 0.30, 0.07), spots=0.3, scale=3), rigid("chain_vial_1"))
    return fig


# ---------------------------------------------------------------- The Clockwright

def shape_vest(vest, deep=15.0, wide=1.0):
    """Arm holes, a neck and a neckline in front."""
    vest.both(lambda x, y, z: np.maximum(np.maximum(np.abs(x) - np.interp(z, (96, 118, 134, 143, 152), (24, 22, 19.0, 15.0, 12.5)) * wide, 96 - z), z - 151 + np.where(y < 0, deep * step01(9.5, 0, np.abs(x)), 0)))
    vest.cut(cone((0, -1.0, 146), (0, -3.0, 172), 8.2, 9.0), 0.4)


def clockwright():
    """She keeps the great orrery going: broad, fifty, goggles in her hair, a brass brace on the working arm, an apron full of tools."""
    rig, J, fig, body = start("SK_Clockwright", 1.05, 1.0, 0.85, 3.0, rows=SHORT3)
    rig.chain("chain_keys", "pelvis", [(-14.5, -14.0, 98), (-16.0, -17.0, 82), (-16.8, -19.5, 68)])
    rig.chain("chain_plumb", "pelvis", [(19.4, -6.5, 97), (21.4, -8.0, 78)])
    TEAL, CREAM, HIDE = (0.018, 0.092, 0.098), (0.42, 0.36, 0.26), (0.150, 0.072, 0.030)
    skin = (0.31, 0.170, 0.105)
    face = Face(J, fem=0.95, age=0.35, wide=1.05, gaunt=-0.4, nose=1.06, bags=0.35, jaw=0.2)
    fig.piece("face", "Skin", face.clay, 7000, face.paint(skin, (0.05, 0.045, 0.045), (0.10, 0.06, 0.03), grime=0.25, brow=0.9), P.head_only, small=2.4)
    rng = K_random(5)
    hair = cap_hair(165.0, -9.2, (8.8, 10.2, 9.8))
    spots = []
    for i in range(110):
        a, t = rng.uniform(0, math.tau), rng.uniform(-0.35, 1.0)
        q = arr(0.4 + 9.0 * math.cos(a) * math.sqrt(1 - t * t * 0.96), 2.2 + 10.2 * math.sin(a) * math.sqrt(1 - t * t * 0.96), 173.4 + 9.8 * t)
        if not (q[1] < -3.0 and q[2] < 177.5 and abs(q[0]) < 7.6) and q[2] > 165 + 0.6 * max(0, 4 - q[1]):
            spots.append(q)
    curls(hair, rng, spots, (1.3, 2.3), 0.7)
    curls(hair, rng, [arr(3.6 * math.cos(a) * math.cos(b), 11.5 + 3.4 * math.sin(a) * math.cos(b), 181.5 + 3.4 * math.sin(b)) for a in np.linspace(0, 6.0, 8) for b in (-0.7, 0.0, 0.7, 1.4)], (1.6, 2.2), 0.7)
    grey = lambda c, x, y, z, n, b: mix(c, np.array((0.30, 0.285, 0.27), F)[None], (0.75 * step01(0.0, 0.5, noise(x, y, z, 3.4, 7)))[:, None])
    fig.piece("hair", "Fur", hair, 4200, dyes((0.050, 0.044, 0.042), 2.0, 0.3, 0.25, 2.5, extra=grey), P.head_only, small=1.4)
    pin = Clay((-14, 4, 172), (14, 20, 192), 0.3)            # a clock key holds the bun
    pin.add(cone((-9.5, 10.6, 178.4), (10.0, 12.6, 185.6), 0.6)).add(hoop((11.6, 12.8, 186.2), 1.7, 0.5, (90, 20, 0))).add(block((-9.2, 10.6, 177.2), (1.0, 0.4, 1.4), None, 0.2))
    fig.piece("hairpin", "Brass", pin, 400, patina(**OLD_BRASS), rigid("head"))
    gog = Clay((-13, -15, 170), (13, 14, 186), 0.3)
    band = Clay((-13, -15, 170), (13, 14, 186), 0.3)
    band.add(hoop((0, 1.6, 177.0), 9.6, 1.1, (-14, 0, 0), 1.10, 1.5))
    fig.piece("strap", "Leather", band, 700, dyes((0.085, 0.045, 0.024), 1.9, 0.5, 0.2, 5), rigid("head"))
    lens = Clay((-9, -15, 172), (9, -4, 186), 0.3)
    for k in (1, -1):
        c0, c1 = arr(3.3 * k, -7.2, 178.4), arr(3.7 * k, -11.0, 180.2)
        gog.add(cone(c0, c1, 3.0, 2.9)).cut(cone(mix(c0, c1, 0.75), mix(c0, c1, 1.6), 2.1), 0.2)
        gog.add(hoop(c1, 2.7, 0.6, (64, 0, 10 * k)), 0.2)
        lens.add(egg(mix(c0, c1, 0.9), (2.2, 1.0, 2.2), (-24, 0, 0)))
    gog.add(cone((-1.2, -9.6, 179.4), (1.2, -9.6, 179.4), 0.6), 0.4)
    fig.piece("goggles", "Brass", gog, 1300, patina(**OLD_BRASS), rigid("head"), small=1.2)
    fig.piece("lenses", "Teal", lens, 300, dyes((0.16, 0.75, 0.62), spots=0.25, scale=3), rigid("head"))
    hands(fig, J, skin, 1.02)
    smudge = lambda c, x, y, z, n, b: mix(c, np.array((0.03, 0.026, 0.022), F)[None], np.clip(0.8 * fbm(x, y, z, 7, 9) - 0.15, 0, 0.6)[:, None])
    arms(fig, body, J, skin, 2600, 1.02, smudge)
    trousers(fig, body, (0.055, 0.050, 0.046), 1.6, 20, 101, 1.0, 0.8, 4000)
    boots(fig, J, (0.10, 0.050, 0.025), 1.10, 30, 7.4, 1900, 0.5, (14, 24))
    # Shirt with the sleeves rolled over the elbow
    shirt = P.cloth(body, 1.5, 0.9, 6.0, crease=0.7)
    for s in "lr":
        sh, el, wr = J["upperarm_" + s], J["lowerarm_" + s], J["hand_" + s]
        shirt.add(cone(mix(sh, el, 0.25), mix(sh, el, 0.9), 7.4, 7.8), 4)
        rot, L = P.along(sh, wr)
        shirt.add(hoop(mix(el, wr, 0.02), 6.4, 1.6, P.along(el, wr)[0], 1.0, 1.7), 1.2)
    shirt.push(lambda x, y, z: 0.5 * np.sin(np.abs(x) * 0.9 + 2.5 * noise(x, y, z, 9, 8)) * step01(22, 30, np.abs(x)))
    sleeves(shirt, J, -9, 0.10)
    shirt.both(lambda x, y, z: 95 - z)
    shirt.cut(cone((0, -1.0, 150), (0, -3.0, 172), 6.4, 7.6), 0.6)
    vest = P.cloth(body, 2.6, 0.2, 2.0, crease=0.15, h=0.5, lo=(-28, -28, 88), hi=(28, 26, 160))
    whole = P.resample(vest, shirt)
    shape_vest(vest)
    shirt.f = np.maximum(shirt.f, np.where(P.resample(vest, shirt) < 0.7, whole + 1.6, -9)).astype(F)
    fig.piece("shirt", "Cloth", shirt, 6200, dyes(CREAM, 1.25, 0.45, 0.16, 7, extra=lambda c, x, y, z, n, b: mix(c, np.array((0.10, 0.075, 0.05), F)[None], np.clip(0.7 * fbm(x, y, z, 9, 12) - 0.25, 0, 0.5)[:, None])), P.limbs)
    vest.push(lambda x, y, z: -0.4 * seams(x, 200, 0.35) * (y < 0) + 0.25 * step01(1.8, 1.2, np.abs(np.abs(x) - 4.4)) * (y < 0))

    def brocade(c, x, y, z, n, b):                            # fine rings and spokes woven in, for those who come close
        u, v = (x * 0.5 + (np.floor(z / 5.2) % 2) * 1.3) % 2.6 - 1.3, (z % 5.2) / 2.6 - 1.0
        r = np.sqrt(u * u + (v * 1.3) ** 2)
        t = np.maximum(step01(0.16, 0.08, np.abs(r - 0.85)), step01(0.3, 0.2, r))
        return mix(c, np.array((0.34, 0.22, 0.07), F)[None], (0.55 * t)[:, None])
    fig.piece("vest", "Cloth", vest, 5200, dyes(TEAL, 1.8, 0.45, 0.2, 8, 3, None, brocade), trunk_only)
    # Apron from the waist down, with pockets
    apron = Clay((-40, -44, 40), (40, 30, 108), 0.5)
    apron.add(flare([(44, 26.5), (66, 23.8), (88, 21.2), (104, 19.0)], (5, 0.55, 10), 1.0)).shell(1.3)
    for k in (1, -1):
        apron.add(egg((9.5 * k, -21.5, 80), (5.4, 3.0, 6.4)), 1.4)
    apron.both(lambda x, y, z: np.maximum(y - 5 + 0.10 * (104 - z), 46 + 3.0 * (np.abs(x) / 24) ** 2 + 1.0 * np.sin(x * 0.5) - z))
    fig.piece("apron", "Leather", apron, 3600, dyes(HIDE, 1.9, 0.42, 0.28, 8, 5, None, lambda c, x, y, z, n, b: c * (1 - 0.5 * np.clip(fbm(x, y, z, 11, 4), 0, 1))[:, None]), lambda p, r: P.robe_weights(p, r, SHORT3))
    over = skirt(fig, "skirt", "Cloth", (0.070, 0.058, 0.050), [(38, 27.4), (62, 24.4), (88, 21.8), (103, 20.2)], SHORT3, (9, 0.8, 9), 5.0, 1.0,
                 lambda x, y, z: np.where(y < -4, 13 + step01(100, 40, z) * 6 - np.abs(x), -9), lambda x, y, z: 40 + 1.1 * np.sin(np.arctan2(x, y) * 9), 4200)
    fig.piece("belt", "Leather", P.belt(J, 101, 20.8, 1.3, 1.2, 0.84, -1.9), 1200, dyes((0.070, 0.036, 0.019), 1.9, 0.5, 0.2, 5), P.limbs)
    tools = Clay((-28, -30, 74), (28, 26, 116), 0.36)
    tools.add(hoop((0, -20.4, 101), 3.2, 0.8, (86, 0, 0)))
    for x, y, w in ((8.4, -23.6, 1.0), (10.6, -22.8, 0.8), (-9.0, -23.6, 0.9)):       # handles that look out of the pockets
        tools.add(cone((x, y, 80), (x * 1.03, y + 2.0, 92.5), w)).add(egg((x * 1.03, y + 2.0, 92.8), (w * 1.7, w * 1.2, w * 1.4)), 0.3)
    fig.piece("tools", "Steel", tools, 900, dyes((0.24, 0.23, 0.22), 1.6, 0.4, 0.3, 4), lambda p, r: P.robe_weights(p, r, SHORT3))
    # Brace: rods, a geared elbow and a toothed shoulder on the right arm
    s, k = "r", -1
    sh, el, wr = J["upperarm_r"], J["lowerarm_r"], J["hand_r"]
    brass = patina(base=(0.52, 0.32, 0.115), amount=0.5, seed=5)
    rot, L = P.along(sh, el)
    pad = Clay((-46, -22, 116), (-6, 24, 168), 0.42)
    at = lambda t: sh + (el - sh) * t
    pad.add(turned([(3.0, -8.6), (8.6, -6.6), (10.6, -2.0), (11.0, 3.0), (11.8, 6.2)], at(0.0), rot)).shell(1.2)
    pad.both(lambda x, y, z: x + 0.45 * (z - 150) + 8.0)
    out = (sh + arr(-9.0, 0, 5.4))
    face_out = P.along((0, 0, 0), (-0.86, 0, 0.51))[0]
    pad.add(rod(out, 6.4, 0.9, face_out, 0.3)).cut(rod(out + arr(-0.8, 0, 0.5), 4.6, 0.7, face_out), 0.2)
    for q in P.around(12, 6.8, out, 1.0, face_out):
        pad.add(egg(q, (1.15, 1.15, 1.15)), 0.2)
    pad.add(rod(out, 1.7, 1.6, face_out, 0.3))
    fig.piece("shoulder", "Brass", pad, 2800, brass, lambda p, r: {"clavicle_r": np.full(len(p), 0.4, F), "upperarm_r": np.full(len(p), 0.6, F)}, small=1.1)
    rot, L = P.along(el, wr)
    side = np.array(rot @ Vector((1, 0, 0)), F)
    br = Clay(np.minimum(el, wr) - 12, np.maximum(el, wr) + 12, 0.36)
    for t, r in ((0.24, 5.9), (0.62, 5.0), (0.95, 4.1)):
        br.add(hoop(mix(el, wr, t), r, 0.75, rot, 1.0, 1.9))
    for a in (0, 90, 180, 270):
        d = np.array(rot @ Vector((math.cos(math.radians(a)), math.sin(math.radians(a)), 0)), F)
        br.add(cone(mix(el, wr, 0.10) + d * 6.6, mix(el, wr, 0.96) + d * 4.3, 0.62), 0.3)
    fig.piece("brace", "Brass", br, 1700, brass, P.side_only("r", "lowerarm", "lowerarm_twist_01", "lowerarm_twist_02"))
    gear = Clay(el - 12, el + 12, 0.34)
    for k1 in (1, -1):
        o = el + arr(0, 6.6 * k1, 0)
        gear.add(rod(o, 4.2, 0.7, (90, 0, 0), 0.2)).add(rod(o, 1.4, 1.5, (90, 0, 0), 0.3))
        for q in P.around(10, 4.5, o, 1.0, (90, 0, 0)):
            gear.add(egg(q, (0.95, 0.8, 0.95)), 0.15)
    fig.piece("elbow", "Brass", gear, 1300, brass, lambda p, r: {"lowerarm_r": np.full(len(p), 0.5, F), "upperarm_twist_01_r": np.full(len(p), 0.5, F)})
    # Her watch: a dial on the breast that glows
    dial = Clay((2, -28, 126), (16, -8, 142), 0.3)
    dc = onto(vest, [(8.4, -16, 134)], 0.7)[0]
    dn = vest.slope(dc[None])[0]
    dr = P.along((0, 0, 0), dn)[0]
    dial.add(rod(dc, 3.5, 0.8, dr, 0.3)).cut(rod(dc + dn * 0.8, 2.7, 0.5, dr), 0.1)
    fig.piece("watch", "Brass", dial, 500, brass, trunk_only)
    glow = Clay((2, -28, 126), (16, -8, 142), 0.3)
    glow.add(rod(dc + dn * 0.35, 2.7, 0.35, dr, 0.1))
    hand_at = lambda c, x, y, z, n, b: mix(c, np.array((0.01, 0.03, 0.03), F)[None], np.maximum(step01(0.45, 0.25, np.abs(x - dc[0])) * (z > dc[2] - 0.3), step01(0.45, 0.25, np.abs(z - dc[2])) * (x > dc[0] - 0.3))[:, None])
    fig.piece("dial", "Teal", glow, 160, dyes((0.20, 0.85, 0.68), spots=0.1, scale=3, extra=hand_at), trunk_only)
    chainlet = Clay((-14, -28, 116), (16, -8, 142), 0.34)
    line_on(chainlet, vest, [(8.4, -16, 131), (4, -16, 122), (-3, -16, 121), (-7.5, -16, 128)], 0.42, 22, 0.4)
    fig.piece("watch_chain", "Brass", chainlet, 500, brass, trunk_only)
    # Keys and a plumb bob that swing
    c = Clay((-24, -28, 62), (-8, -8, 102), 0.32)
    c.add(hoop((-14.5, -15.6, 95.5), 2.4, 0.45, (90, 0, 20)))
    for i, (x, y, z) in enumerate(((-13.4, -17.0, 88), (-15.2, -17.4, 84), (-17.0, -17.0, 87))):
        c.add(cone((-14.6, -16.0, 94), (x, y, z + 4), 0.35)).add(hoop((x, y, z + 3), 1.4, 0.45, (90, 0, 15))).add(cone((x, y, z + 1.6), (x * 1.01, y - 0.6, z - 8), 0.5)).add(block((x * 1.01 - 1.0, y - 0.6, z - 7), (1.3, 0.35, 1.1), None, 0.2))
    fig.piece("keys", "Steel", c, 900, dyes((0.26, 0.24, 0.21), 1.7, 0.4, 0.3, 4), lambda p, r: {"chain_keys_1": 1 - step01(86, 80, p[:, 2]), "chain_keys_2": step01(86, 80, p[:, 2])})
    c = Clay((14, -14, 70), (28, -1, 100), 0.32)
    c.add(cone((19.4, -7.0, 97), (20.8, -7.6, 84), 0.35)).add(turned([(0.2, -11), (1.9, -5), (2.6, -1), (1.6, 1.4), (0.7, 2.4)], (20.8, -7.6, 83)))
    fig.piece("plumb", "Brass", c, 400, brass, rigid("chain_plumb_1"))
    return fig


# ---------------------------------------------------------------- The Bailiff

def bailiff():
    """Shield Bailiff: a debt collector for the drowned. A coat like a wardrobe, a helm that is one great lock, light in the keyhole."""
    rig, J, fig, body = start("SK_Bailiff", 1.26, 1.10, 0.0, 4.5, rows=SHORT3)
    rig.chain("chain_ring", "pelvis", [(-22.0, -9.0, 98), (-24.0, -11.0, 80), (-25.0, -12.0, 66)])
    TAR, IRON, RUST = (0.036, 0.034, 0.038), (0.150, 0.140, 0.130), (0.20, 0.075, 0.028)
    iron = dyes(IRON, 1.8, 0.4, 0.3, 5, 4, None, lambda c, x, y, z, n, b: mix(c, np.array(RUST, F)[None], np.clip(fbm(x, y, z, 7, 6) * 0.9 - 0.12, 0, 0.7)[:, None]))
    trousers(fig, body, (0.060, 0.050, 0.044), 1.4, 16, 101, 1.0, 0.8, 3000)
    boots(fig, J, (0.045, 0.030, 0.022), 1.34, 33, 8.8, 1300, 0.5, (15, 28))
    hands(fig, J, (0.060, 0.036, 0.022), 1.46, "Leather", 1500, 1.0)
    coat = P.cloth(body, 2.6, 0.9, 4.0, crease=0.7)
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        coat.add(cone(mix(e, w, 0.55), mix(e, w, 0.90), 7.4, 8.2), 3)
    sleeves(coat, J, -9, 0.93)
    coat.both(lambda x, y, z: 95 - z)
    facing = lambda c, x, y, z, n, b: mix(c, np.array((0.095, 0.030, 0.022), F)[None], ((y < 0) * step01(8.4, 7.9, np.abs(x)) * (z < 144) * step01(0.0, 0.6, np.abs(x) - 0.7))[:, None])
    fig.piece("coat", "Cloth", coat, 6400, dyes(TAR, 2.4, 0.45, 0.25, 9, 3, None, facing), P.limbs)
    skirt(fig, "tails", "Cloth", TAR, [(36, 33.0), (60, 29.6), (86, 26.0), (104, 23.4)], SHORT3, (7, 1.0, 10), 4.0, 1.4,
          lambda x, y, z: np.where(y < 0, 1.4 + step01(102, 40, z) * 9 - np.abs(x), -9), lambda x, y, z: 37 + 1.2 * np.sin(np.arctan2(x, y) * 7), 4200,
          dyes(TAR, 2.4, 0.45, 0.25, 9, 4, (52, (0.055, 0.050, 0.036), 0.7), facing))
    but = Clay((-20, -36, 96), (20, -8, 146), 0.4)
    for k in (1, -1):
        for z in (106, 115, 124, 133, 141):
            q = onto(coat, [(9.4 * k, -20, z)], 0.4)[0]
            but.add(egg(q, (1.6, 1.0, 1.6)))
    fig.piece("buttons", "Brass", but, 900, patina(**OLD_BRASS), P.limbs)
    fig.piece("belt", "Leather", P.belt(J, 102, 25.0, 1.8, 1.4, 0.90, -2.4), 900, dyes((0.050, 0.030, 0.018), 1.9, 0.5, 0.2, 5), P.limbs)
    m = Clay((-10, -36, 92), (10, -18, 112), 0.4)
    m.add(block((0, -26.0, 102), (4.6, 1.2, 4.0), None, 0.8)).cut(block((0, -27.2, 102), (2.8, 1.2, 2.2), None, 0.4))
    fig.piece("buckle", "Brass", m, 400, patina(**OLD_BRASS), P.limbs)
    # Shoulder plates: hinges as long as a hand
    for s in "lr":
        k = side_of(s)
        a, e = J["upperarm_" + s], J["lowerarm_" + s]
        rot, L = P.along(a, e)
        c = Clay((min(-6 * k, 46 * k), -24, 112), (max(-6 * k, 46 * k), 24, 170), 0.5)
        c.add(turned([(5.0, -11), (11.2, -8.4), (13.0, -2.0), (13.2, 5.0), (14.4, 9.0)], a, rot)).shell(1.4)
        c.both(lambda x, y, z, k=k: -k * x + 0.5 * (z - 150) + 9.0)
        c.add(hoop(mix(a, e, 0.27), 13.9, 0.9, rot), 0.4)
        P.bolts(c, P.around(9, 13.4, mix(a, e, 0.10), 1, rot), 1.1)
        fig.piece("plate_" + s, "Steel", c, 1700, iron, lambda p, r, s=s: {"clavicle_" + s: np.full(len(p), 0.4, F), "upperarm_" + s: np.full(len(p), 0.6, F)})
    gor = Clay((-26, -26, 138), (26, 24, 168), 0.5)
    gor.add(turned([(20.0, 140), (18.6, 145), (13.6, 152), (12.4, 160)], (0, 0.4, 0), None, 0.86)).shell(1.6)
    gor.add(hoop((0, 0.4, 160), 12.6, 1.1, None, 0.88, 1.3), 0.4)
    fig.piece("gorget", "Steel", gor, 1500, iron, lambda p, r: r.skin(p, only=("spine_05", "neck_01")))
    # The lock
    helm = Clay((-18, -20, 154), (18, 20, 206), 0.42)
    helm.add(block((0, 0.4, 172), (10.6, 11.4, 13.4), None, 3.0)).add(cone((0, 0.6, 158), (0, 0.4, 164), 9.6, 10.6), 2)
    helm.push(lambda x, y, z: 0.35 * step01(1.2, 0.7, np.abs(np.abs(x) - 9.0)) + 0.35 * step01(1.4, 0.8, np.abs(z - 183.5)) + 0.35 * step01(1.4, 0.8, np.abs(z - 160.5)))
    helm.shell(1.6)
    helm.cut(rod((0, -12, 174.6), 3.1, 5, (90, 0, 0)), 0.2)
    helm.cut(path([(0, -12, 173.5), (0, -12, 164.5)], [1.4, 2.4]), 0.2)
    helm.add(hoop((0, -11.6, 174.6), 4.1, 0.8, (90, 0, 0)), 0.2)
    P.bolts(helm, [(x, -11.2, z) for x in (-8.4, 8.4) for z in (161, 168, 175, 182)], 0.95)
    helm.add(path([(-7.4, 0.5, 184), (-7.8, 0.5, 192), (-4.6, 0.5, 198.4), (0, 0.5, 200.4), (4.6, 0.5, 198.4), (7.8, 0.5, 192), (7.4, 0.5, 184)], [2.1] * 7), 0.6)
    fig.piece("helm", "Steel", helm, 5200, iron, rigid("head"), small=1.3)
    eye = Clay((-6, -12, 160), (6, -2, 182), 0.45)
    eye.add(egg((0, -7.6, 174.0), (3.8, 1.6, 3.8))).add(cone((0, -7.6, 172), (0, -7.6, 164), 2.0, 2.8), 1)
    fig.piece("keyhole", "Amber", eye, 260, dyes((1.0, 0.44, 0.12), spots=0.3, scale=4), rigid("head"))
    # A ring of keys that he will not need
    c = Clay((-34, -24, 56), (-12, 2, 104), 0.36)
    c.add(hoop((-22.6, -10.6, 90), 5.4, 0.75, (90, 0, 60))).add(cone((-22.0, -9.4, 98), (-22.4, -10.4, 94.6), 0.7))
    for i in range(5):
        a = -0.9 + 0.45 * i
        q = arr(-22.6 + math.sin(a) * 2.6, -10.6 - math.sin(a) * 4.6, 90 - math.cos(a) * 5.4)
        L = 13 + 3 * math.sin(i * 2.4)
        c.add(hoop(q + arr(0, 0, -1.6), 1.7, 0.55, (90, 0, 30 * i))).add(cone(q + arr(0, 0, -3), q + arr(0, 0, -L), 0.7)).add(block(q + arr(1.2, -0.6, -L + 1.2), (1.6, 0.5, 1.5), (0, 0, -30), 0.2))
    fig.piece("keys", "Steel", c, 1500, iron, lambda p, r: {"chain_ring_1": 1 - step01(84, 78, p[:, 2]), "chain_ring_2": step01(84, 78, p[:, 2])})
    # Writs nailed to the breast
    w = Clay((-14, -34, 108), (16, -12, 146), 0.4)
    for x, z, tilt in ((-14.5, 132, 8), (14.0, 128, -10)):
        q = onto(coat, [(x, -20, z)], 0.7)[0]
        d = coat.slope(q[None])[0]
        w.add(block(q, (3.2, 0.45, 5.4), (0, tilt, math.degrees(math.atan2(-d[0], -d[1])) * -1), 0.2))
    fig.piece("writs", "Cloth", w, 260, dyes((0.46, 0.38, 0.25), 1.2, 0.5, 0.2, 4, extra=lambda c, x, y, z, n, b: c * (1 - 0.7 * step01(0.2, 0.5, np.sin(z * 4.4)) * step01(-0.5, 0.1, noise(x, y, z, 1.5, 3)))[:, None]), trunk_only)
    return fig


# ---------------------------------------------------------------- The Priest

def priest():
    """Wick Priest: a tall candle of a man. Wax has run over head and shoulders and set; the wick still burns."""
    rig, J, fig, body = start("SK_Priest", 0.94, 1.0, rows=P.LONG)
    for s in "lr":
        w, e = J["hand_" + s], J["lowerarm_" + s]
        rig.chain("sleeve_" + s, "lowerarm_" + s, [mix(e, w, 0.90) + arr(0, 0, -2), mix(e, w, 0.90) + arr(0, 0, -17)])
    rig.chain("sash", "pelvis", [(0, -16.0, 98), (0, -20.5, 74), (0, -25.0, 48)])
    ASH, WAX, INK = (0.050, 0.036, 0.034), (0.66, 0.54, 0.36), (0.16, 0.045, 0.030)
    hands(fig, J, (0.52, 0.44, 0.32), 0.94, tris=1600, small=1.1)
    for s in "lr":
        fig.piece("boot_" + s, "Leather", foot(J, s, 1.0), 420, dyes((0.05, 0.04, 0.035), 1.7, 0.5, 0.2, 8), P.limbs)
    robe = Clay((-62, -45, 4), (62, 45, 160), 0.62)
    robe.add(flare([(5, 29.0), (34, 24.6), (62, 20.4), (86, 17.2), (99, 15.4)], (12, 0.8, 10), 4.0))
    top = Clay((-62, -45, 4), (62, 45, 160), 0.62)
    top.f[:] = P.resample(body, top)
    top.grow(1.9).push(lambda x, y, z: 0.7 * noise(x, y, z * 0.35, 8, 6) + 0.3 * np.sin(z * 0.55 + 3 * noise(x, y, z, 12, 4)))
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        top.add(cone(e, mix(e, w, 0.93), 5.8, 9.0), 4).add(cone(mix(e, w, 0.55) + arr(0, 0, -4), mix(e, w, 0.92) + arr(0, 0, -11), 4.8, 6.4), 5)
    top.both(lambda x, y, z: 95 - z - 30 * step01(24, 27, np.abs(x)))
    solid = top.copy()
    robe.merge(top, 3)
    robe.shell(1.2)
    ax = robe.axes()
    for s in "lr":
        t = forearm(J, s, ax[1], ax[2], ax[3])
        robe.f = np.where((ax[1] * side_of(s) > 30) & (ax[3] > 66), np.maximum(robe.f, (t - 0.97) * 26), robe.f).astype(F)
    robe.both(lambda x, y, z: 6.5 + 1.0 * np.sin(np.arctan2(x, y) * 7 + 1) - z)

    def singe(c, x, y, z, n, b):                             # hem and cuffs smoulder; rows of small print run round the skirt
        a = np.arctan2(x, y)
        line = step01(0.55, 0.8, np.sin(z * 1.9)) * step01(-0.15, 0.25, noise(a * 26, np.floor(z / 3.3), 0 * z, 1.0, 5)) * step01(16, 18, z) * step01(52, 48, z)
        c = mix(c, np.array((0.36, 0.27, 0.15), F)[None], (0.55 * line * (np.abs(x) < 36))[:, None])
        return mix(c, np.array((0.95, 0.26, 0.04), F)[None], (step01(2.4, 0.6, z - 6.5 - np.sin(a * 7 + 1)) * step01(0.0, 0.5, noise(x, y, z, 4, 8)))[:, None])
    fig.piece("robe", "Cloth", robe, 8600, dyes(ASH, 2.1, 0.45, 0.25, 11, 3, None, singe), lambda p, r: P.robe_weights(p, r, P.LONG, True))
    # Wax over the shoulders: a mantle with long drips
    wax = Clay((-42, -30, 98), (42, 32, 168), 0.5)
    for s in "lr":
        a, e = J["upperarm_" + s], J["lowerarm_" + s]
        wax.add(cone((0, 0.6, 150), a, 9.6, 9.4), 6).add(cone(a, mix(a, e, 0.55), 9.4, 9.8), 6)
    wax.add(egg((0, -0.5, 134), (19.5, 16.0, 19)), 8).add(cone((0, 1.0, 148), (0, 0.8, 156), 9.6, 8.4), 5)
    under = P.resample(solid, wax) - 1.7                     # never thinner than what it lies on
    q = wax.axes()
    wax.f = np.minimum(wax.f, np.where((np.abs(q[1]) < 31) & (q[3] > 108), under, 9)).astype(F)
    rough = lambda x, y, z: 0.45 * noise(x, y, z * 0.35, 5, 3) + 0.35 * noise(x * 1.6, y * 1.6, z * 0.2, 3, 9)
    wax.push(rough)
    wax.shell(1.4)
    ang = lambda x, y: np.arctan2(x, -y)
    drip = lambda x, y: 127.5 - 0.10 * np.abs(x) - 11.0 * np.clip(noise(ang(x, y) * 9, 0 * x, 0 * x, 1.0, 4), 0, 1) ** 0.8 - 7.0 * np.clip(noise(ang(x, y) * 17, 0 * x, 0 * x, 1.0, 12), 0, 1)
    wax.both(lambda x, y, z: drip(x, y) - z)
    waxen = dyes(WAX, 1.15, 0.55, 0.12, 9, 6, None, lambda c, x, y, z, n, b: mix(c, np.array((0.42, 0.25, 0.10), F)[None], np.clip(0.55 * step01(8, 0, z - drip(x, y)) + 0.3 * noise(x, y, z, 9, 2), 0, 0.6)[:, None]))
    fig.piece("mantle", "Bone", wax, 5600, waxen, P.mantle_weights)
    # Head: a candle that has burnt down to a face
    head = Clay((-15, -18, 150), (15, 18, 210), 0.40)
    head.add(egg((0, 0.4, 170), (9.4, 10.8, 13.0))).add(cone((0, 0.8, 176), (0, 1.4, 193), 8.8, 6.4), 4).add(cone((0, 1.0, 154), (0, 0.8, 164), 8.0, 8.8), 3)
    rng = K_random(11)
    for i in range(22):                                      # runs of wax down the sides
        a = rng.uniform(0, math.tau)
        if math.cos(a) > 0.72:
            continue
        z1 = rng.uniform(178, 192)
        z0 = z1 - rng.uniform(9, 26)
        rad = lambda z: np.interp(z, (150, 160, 170, 180, 193), (8.4, 9.4, 10.0, 8.8, 6.6))
        head.add(path([(math.sin(a) * rad(z1), 0.8 - math.cos(a) * rad(z1) * 1.08, z1), (math.sin(a) * rad((z0 + z1) / 2), 0.8 - math.cos(a) * rad((z0 + z1) / 2) * 1.08, (z0 + z1) / 2), (math.sin(a) * rad(z0), 0.8 - math.cos(a) * rad(z0) * 1.08, z0)], [0.5, 0.9, 1.35]), 0.9)
    head.cut(egg((0, 1.4, 194.5), (4.6, 4.6, 2.6)), 0.8)
    for k in (1, -1):
        head.cut(egg((3.5 * k, -10.6, 172.4), (1.9, 2.4, 1.1), (0, 16 * k, 0)), 0.8)
        head.add(path([(5.8 * k, -9.0, 174.4), (3.4 * k, -10.8, 174.6), (1.2 * k, -11.4, 173.0)], [0.6, 0.9, 0.7]), 1.0)
    head.add(cone((0, -10.6, 173), (0, -12.0, 167), 0.8, 1.2), 1.4)
    head.cut(path([(-2.4, -10.4, 162.4), (0, -11.4, 163.0), (2.4, -10.4, 162.4)], [0.35, 0.6, 0.35]), 0.5)
    fig.piece("head", "Bone", head, 5200, dyes((0.70, 0.58, 0.40), 1.15, 0.45, 0.12, 6, 5, None, lambda c, x, y, z, n, b: mix(c, np.array((0.95, 0.50, 0.16), F)[None], (0.75 * step01(184, 195, z))[:, None])), P.hood_only_head, small=1.6)
    lit = Clay((-8, -13, 166), (8, 6, 214), 0.4)
    for k in (1, -1):
        lit.add(egg((3.5 * k, -8.4, 172.3), (2.0, 1.4, 1.2)))
    lit.add(egg((0, 1.4, 200), (2.5, 2.5, 4.2))).add(cone((0, 1.4, 201), (0.5, 1.0, 211), 1.9, 0.25), 1.5)
    fig.piece("flame", "Amber", lit, 420, dyes((1.0, 0.56, 0.16), spots=0.15, scale=5, extra=lambda c, x, y, z, n, b: mix(c, np.array((1.0, 0.28, 0.04), F)[None], step01(202, 210, z)[:, None])), rigid("head"))
    wk = Clay((-3, -2, 190), (3, 5, 201), 0.3)
    wk.add(cone((0, 1.4, 191), (0.3, 1.3, 199), 0.55))
    fig.piece("wick", "Fur", wk, 80, dyes((0.02, 0.016, 0.014)), rigid("head"))
    # Cord and a long strip of accounts
    b = P.belt(J, 101, 17.8, 0.6, 1.2, 0.82, -1.9)
    b.push(lambda x, y, z: 0.3 * np.sin(np.arctan2(x, y) * 36 + z * 2))
    fig.piece("cord", "Cloth", b, 900, dyes((0.40, 0.29, 0.13), 1.6, 0.4, 0.2, 4), P.limbs)
    st = Clay((-9, -34, 42), (9, -8, 106), 0.42)
    mid = lambda z: np.interp(z, (46, 74, 101), (-29.4, -24.4, -18.4)).astype(F)
    st.add(path([(0, -18.4, 102), (0, -24.4, 74), (0, -29.4, 46)], [5.0, 5.4, 6.0]))
    st.both(lambda x, y, z: np.abs(y - mid(z) + 0.3 * np.sin(x * 0.9)) - 0.55)
    st.both(lambda x, y, z: 47 + 1.3 * np.abs(np.sin(x * 1.2)) - z)
    fig.piece("sash", "Cloth", st, 700, dyes((0.52, 0.42, 0.26), 1.2, 0.5, 0.15, 6, 3, None, lambda c, x, y, z, n, b: mix(c, np.array(INK, F)[None], (0.85 * step01(0.3, 0.6, np.sin(z * 2.5)) * step01(-0.3, 0.1, noise(x, z, 0 * z, 0.9, 5)) * step01(4.4, 4.0, np.abs(x)))[:, None])),
              lambda p, r: {"pelvis": 1 - step01(98, 90, p[:, 2]), "sash_1": step01(98, 90, p[:, 2]) * (1 - step01(80, 68, p[:, 2])), "sash_2": step01(80, 68, p[:, 2])})
    for i, x in enumerate((-13.0, 12.5)):                    # candles stuck to the shoulders
        q = arr(x * 1.15, 2.0, 157.5)
        c = Clay(q - arr(4, 4, 5), q + arr(4, 4, 14), 0.34)
        c.add(cone(q - arr(0, 0, 3), q + arr(0, 0, 7 - 2 * i), 2.2, 1.7)).add(egg(q - arr(0, 0, 1.5), (3.2, 3.2, 1.6)), 1.2)
        fig.piece("stub_%d" % i, "Bone", c, 260, waxen, rigid("clavicle_r" if x < 0 else "clavicle_l"))
        g = Clay(q - arr(3, 3, 0), q + arr(3, 3, 16), 0.34)
        g.add(egg(q + arr(0, 0, 9.4 - 2 * i), (1.2, 1.2, 2.3)))
        fig.piece("light_%d" % i, "Amber", g, 100, dyes((1.0, 0.56, 0.16), spots=0.15), rigid("clavicle_r" if x < 0 else "clavicle_l"))
    return fig


# ---------------------------------------------------------------- The Bomb Runner

def runner():
    """Bomb Runner: all shins and hurry. A quilted cap with a cord burning on it, round goggles, no coat worth the name."""
    rig, J, fig, body = start("SK_Runner", 0.84, 0.94, rows=None)
    for i, x in enumerate((-3.4, 3.4)):
        rig.chain("cape_%d" % i, "spine_05", [(x, 10.0, 149), (x * 1.8, 14.6, 130), (x * 2.4, 17.6, 112)])
    rig.chain("chain_pouch", "pelvis", [(-17.6, 4.0, 98), (-19.4, 5.0, 82)])
    SOOT, RAG, PALE = (0.030, 0.027, 0.026), (0.135, 0.095, 0.055), (0.46, 0.33, 0.25)
    burn = lambda c, x, y, z, n, b: mix(c, np.array(SOOT, F)[None], np.clip(step01(30, 58, np.abs(x)) * 0.8 + 0.6 * np.clip(fbm(x, y, z, 8, 4), 0, 1), 0, 0.88)[:, None])
    face = Face(J, gaunt=0.9, jaw=-0.5, nose=1.15, smile=0.45, open_=1.25, ears=1.25)
    fig.piece("face", "Skin", face.clay, 4200, face.paint(PALE, SOOT, (0.4, 0.3, 0.05), 0.25, grime=1.0), P.head_only, small=1.7)
    hands(fig, J, PALE, 0.96, tris=1500, small=1.1, paint=dyes(PALE, 1.2, 0.6, 0.12, 3, extra=burn))
    arms(fig, body, J, PALE, 2400, 1.02, burn, 11.5)
    # Vest of quilted sacking, open on a bare chest
    chest = body.copy()
    chest.both(lambda x, y, z: np.maximum(np.maximum(np.abs(x) - 11, y + 2), np.maximum(104 - z, z - 150)))
    fig.piece("chest", "Skin", chest, 900, dyes(PALE, 1.25, 0.5, 0.14, 6, extra=burn), trunk_only)
    vest = P.cloth(body, 2.2, 0.5, 2.0, crease=0.2, h=0.5, lo=(-28, -28, 88), hi=(28, 26, 160))
    vest.push(lambda x, y, z: 0.55 * np.abs(np.sin((x + z) * 0.42)) * np.abs(np.sin((x - z) * 0.42)))
    shape_vest(vest, 4.0, 0.92)
    vest.both(lambda x, y, z: np.where(y < 0, 3.0 + 0.10 * np.abs(z - 122) - np.abs(x), -9))
    fig.piece("vest", "Cloth", vest, 4200, dyes(RAG, 1.7, 0.4, 0.3, 8, 3, None, burn), trunk_only)
    # Trousers torn off under the knee, bound shins, big shoes
    leg = P.cloth(body, 2.0, 1.2, 5.0, crease=0.9)
    leg.both(lambda x, y, z: np.maximum(z - 101, 40 + 3.0 * np.sin(np.arctan2(y, np.abs(x) - 12) * 5) + 1.6 * np.sin(np.arctan2(y, np.abs(x) - 12) * 11) - z))
    patches = lambda c, x, y, z, n, b: mix(c, np.array((0.14, 0.040, 0.025), F)[None], (0.9 * step01(0.24, 0.28, noise(x, y, z, 13, 9)))[:, None])
    fig.piece("legs", "Cloth", leg, 3200, dyes((0.070, 0.062, 0.055), 1.8, 0.45, 0.3, 8, 5, None, patches), P.limbs)
    shin = P.cloth(body, 0.7, 0.2, 5.0, crease=0.0)
    shin.both(lambda x, y, z: np.maximum(z - 47, 12 - z))
    shin.push(lambda x, y, z: 0.45 * np.sin(z * 1.35 + np.arctan2(y, np.abs(x) - 12)))
    fig.piece("wraps", "Cloth", shin, 1700, dyes((0.30, 0.245, 0.17), 1.4, 0.4, 0.25, 5, 5, (30, (0.05, 0.04, 0.03), 0.8)), P.limbs)
    for s in "lr":
        fig.piece("shoe_" + s, "Leather", foot(J, s, 1.18), 800, dyes((0.075, 0.042, 0.025), 1.9, 0.45, 0.25, 7), P.limbs)
    fig.piece("belt", "Leather", P.belt(J, 100, 16.6, 1.0, 1.0, 0.82, -1.5), 800, dyes((0.09, 0.048, 0.025), 1.9, 0.5, 0.2, 5), P.limbs)
    # Bandolier of small charges
    line = [(-13, -11, 146), (-5, -15, 136), (4, -15.5, 124), (12, -12, 111), (15, -2, 105), (12, 11, 112), (0, 13.6, 128), (-10, 10.6, 142), (-14, 2, 151), (-13, -11, 146)]
    band = Clay((-24, -24, 96), (24, 24, 160), 0.42)
    pts = onto(vest, [tuple(q) for q in kc.curve([tuple(p) for p in line], 40)], 0.5)
    band.add(path([tuple(p) for p in pts], [1.5] * 40))
    fig.piece("band", "Leather", band, 1100, dyes((0.060, 0.032, 0.018), 1.9, 0.5, 0.2, 5), trunk_only)
    ch, tip = Clay((-24, -26, 96), (24, 24, 160), 0.40), Clay((-24, -28, 96), (24, 24, 166), 0.40)
    for i in (3, 6, 9, 12, 27, 30, 33):
        q = pts[i]
        d = vest.slope(q[None])[0]
        up = arr(0, 0, 1)
        ch.add(cone(q + d * 1.8 - up * 3.2, q + d * 1.8 + up * 2.6, 1.7, 1.7))
        tip.add(egg(q + d * 1.9 + up * 5.2, (0.9, 0.9, 1.2)))
    fig.piece("charges", "Cloth", ch, 1100, dyes((0.30, 0.055, 0.030), 1.5, 0.45, 0.2, 4), trunk_only)
    fig.piece("tips", "Amber", tip, 300, dyes((1.0, 0.46, 0.12), spots=0.2), trunk_only)
    # Cap, goggles, the cord on top
    cap = Clay((-15, -15, 160), (15, 18, 200), 0.38)
    cap.add(egg((0, 1.2, 174), (9.2, 10.8, 10.4))).cut(egg((0, -12.6, 165.0), (8.2, 8.6, 8.2)), 1.0)
    cap.push(lambda x, y, z: 0.6 * np.abs(np.sin(np.arctan2(x, y - 1) * 6)) * step01(188, 176, z))
    cap.shell(1.4)
    for k in (1, -1):
        cap.add(egg((8.8 * k, 1.0, 166.6), (1.7, 4.0, 5.2)), 1.4)
    cap.both(lambda x, y, z: 161.5 - z)
    cap.add(hoop((0, 1.0, 175.4), 9.8, 1.0, (-10, 0, 0), 1.12, 1.6), 0.6)
    cap.add(path([(0, 2, 183), (0.8, 3, 188), (3.0, 4.2, 191.5), (5.4, 5, 190.6)], [1.5, 1.2, 1.0, 0.8]), 0.8)
    fig.piece("cap", "Leather", cap, 2600, dyes((0.105, 0.052, 0.026), 1.9, 0.4, 0.25, 6), rigid("head"), small=1.2)
    fire = Clay((1, 0, 186), (11, 10, 204), 0.36)
    fire.add(egg((5.9, 5.1, 191.6), (1.9, 1.9, 2.4))).add(cone((5.9, 5.1, 192), (6.5, 5.6, 199), 1.4, 0.2), 1)
    fig.piece("fuse", "Amber", fire, 160, dyes((1.0, 0.52, 0.14), spots=0.2), rigid("head"))
    gog, lens = Clay((-12, -16, 162), (12, 0, 178), 0.32), Clay((-10, -16, 162), (10, -4, 178), 0.36)
    for k in (1, -1):
        gog.add(cone((3.4 * k, -7.4, 169.2), (3.9 * k, -11.4, 169.4), 3.1, 2.9)).cut(cone((3.8 * k, -10.4, 169.4), (4.1 * k, -13, 169.4), 2.2), 0.2)
        gog.add(cone((5.6 * k, -7.2, 169.4), (9.4 * k, -2.0, 170.0), 0.9), 0.4)
        lens.add(egg((3.85 * k, -10.7, 169.4), (2.3, 0.8, 2.3), (0, 0, 8 * k)))
    fig.piece("goggles", "Brass", gog, 900, patina(**OLD_BRASS), rigid("head"))
    fig.piece("lenses", "Amber", lens, 160, dyes((0.95, 0.42, 0.08), spots=0.3, scale=3), rigid("head"))
    for i, x in enumerate((-3.4, 3.4)):                      # neckerchief ends
        ends = Clay((-16, 4, 104), (16, 24, 156), 0.42)
        ends.add(path([(x * 0.6, 9.6, 151), (x * 1.8, 15.4, 130), (x * 2.4, 18.4, 113)], [2.0, 2.6, 1.4]))
        ends.both(lambda x1, y, z: np.abs(y - np.interp(z, (113, 130, 151), (18.4, 15.4, 9.6)) - 0.5 * np.sin(x1 * 1.4)) - 0.6)
        fig.piece("end_%d" % i, "Cloth", ends, 420, dyes((0.30, 0.050, 0.030), 1.7, 0.4, 0.2, 5), lambda p, r, i=i: {"spine_05": 1 - step01(150, 143, p[:, 2]), "cape_%d_1" % i: step01(150, 143, p[:, 2]) * (1 - step01(134, 126, p[:, 2])), "cape_%d_2" % i: step01(150, 143, p[:, 2]) * step01(134, 126, p[:, 2])})
    neck = Clay((-14, -16, 144), (14, 16, 160), 0.4)
    neck.add(hoop((0, 0.4, 151.4), 8.2, 2.4, (10, 0, 0), 1.03, 1.0)).push(lambda x, y, z: 0.5 * np.sin(z * 1.3 + 2.4 * noise(x, y, z, 6, 6)))
    fig.piece("kerchief", "Cloth", neck, 1100, dyes((0.30, 0.050, 0.030), 1.8, 0.4, 0.2, 5), P.mantle_weights)
    c = Clay((-28, -6, 74), (-10, 14, 102), 0.4)
    c.add(egg((-19.2, 5.0, 85), (4.2, 4.6, 5.4))).add(cone((-17.8, 4.2, 97), (-18.8, 4.8, 90), 1.2, 1.8), 1.4)
    fig.piece("pouch", "Leather", c, 420, dyes((0.13, 0.068, 0.032), 1.8, 0.45, 0.25, 4), rigid("chain_pouch_1"))
    return fig


# ---------------------------------------------------------------- The Choirmaster

def choirmaster():
    """Choirmaster Ebb: he conducted while the hall filled, and has not stopped. Tailcoat to the ankles, organ pipes at his back, a face like a held breath."""
    rig, J, fig, body = start("SK_Choirmaster", 0.92, 1.02, rows=P.LONG)
    for s in "lr":
        w, e = J["hand_" + s], J["lowerarm_" + s]
        rig.chain("sleeve_" + s, "lowerarm_" + s, [mix(e, w, 0.94) + arr(0, 0, -2), mix(e, w, 0.94) + arr(0, 0, -15)])
    for i, x in enumerate((-4.5, 0, 4.5)):
        rig.chain("hair_%d" % i, "head", [(x, 9.0, 170), (x * 1.4, 13.0, 158), (x * 1.7, 16.0, 144), (x * 2.0, 18.0, 130)])
    COAT, LINEN, PALLOR = (0.020, 0.040, 0.050), (0.50, 0.50, 0.44), (0.40, 0.45, 0.43)
    face = Face(J, age=0.5, gaunt=1.0, nose=1.12, hook=0.6, brow=0.5, lips=0.6, bags=0.9, jaw=-0.3, open_=0.9)
    mouth = face.clay
    mouth.cut(egg((0, -10.6, 161.6), (1.25, 2.6, 1.8)), 0.5)  # singing
    paint = face.paint(PALLOR, (0.10, 0.11, 0.105), (0.05, 0.65, 0.50), kohl=1.0, brow=0.8, lip=(0.12, 0.15, 0.16))
    fig.piece("face", "Skin", mouth, 6800, paint, P.head_only, small=2.4)
    dark = Clay((-4, -11, 158), (4, -4, 166), 0.3)
    dark.add(egg((0, -7.3, 161.6), (1.7, 1.0, 2.0)))
    fig.piece("throat", "Teal", dark, 80, dyes((0.05, 0.42, 0.34), spots=0.2, scale=2), rigid("head"))
    hair = cap_hair(164.0, -5.6, (8.4, 10.2, 9.2))
    hair.cut(egg((0, -8.0, 181), (6.6, 7.6, 5.6)), 2.0)       # a high forehead
    comb(hair, 26, 0.22)
    HAIR = (0.24, 0.26, 0.245)
    fig.piece("hair", "Fur", hair, 2600, dyes(HAIR, 1.7, 0.4, 0.2, 3), P.head_only, small=1.3)
    for i, x in enumerate((-4.5, 0, 4.5)):
        c = Clay((-18, 2, 124), (18, 26, 178), 0.4)
        pts = [(x, 8.4, 172), (x * 1.4, 13.4, 158), (x * 1.7, 16.4, 144), (x * 2.0, 18.4, 128)]
        c.add(path([tuple(q) for q in kc.curve(pts, 12)], [3.4 - 0.22 * j for j in range(12)]))
        c.push(lambda x1, y, z: 0.26 * np.sin(x1 * 4.0 + 1.4 * noise(x1, y, z, 6, 2)) + 0.4 * noise(x1 * 2, y, z * 0.3, 3, 4))

        def hang(p, r, i=i):
            a, b, d = step01(168, 160, p[:, 2]), step01(156, 148, p[:, 2]), step01(141, 133, p[:, 2])
            return {"head": 1 - a, "hair_%d_1" % i: a * (1 - b), "hair_%d_2" % i: a * b * (1 - d), "hair_%d_3" % i: a * b * d}
        fig.piece("lock_%d" % i, "Fur", c, 900, dyes(HAIR, 1.7, 0.4, 0.25, 3), hang)
    hands(fig, J, PALLOR, 0.90, tris=2200, small=1.3)
    for s in "lr":
        fig.piece("boot_" + s, "Leather", foot(J, s, 1.02), 700, dyes((0.022, 0.022, 0.024), 2.4, 0.5, 0.2, 8), P.limbs)
    trousers(fig, body, (0.040, 0.045, 0.050), 0.6, 10, 101, 0.5, 0.5, 2600)
    shirt = P.cloth(body, 0.4, 0.3, 6.0, crease=0.3)
    shirt.both(lambda x, y, z: np.where(np.abs(x) < 24, 96 - z, -9))
    P.hide_sleeve(shirt, J)
    fig.piece("shirt", "Cloth", shirt, 2600, dyes(LINEN, 1.2, 0.45, 0.15, 7), P.limbs)
    ruff = Clay((-18, -20, 128), (18, 18, 166), 0.42)         # frilled collar and breast
    for z, r, w in ((153.6, 9.6, 0.0), (155.0, 11.4, 0.5), (156.6, 9.8, 1.6)):       # gathered linen: ribbons that wave
        around = np.linspace(0, math.tau, 150)
        ruff.add(path([(math.sin(a) * r, 0.2 - math.cos(a) * r, z + 1.15 * math.sin(a * 17 + w) + 1.2 * math.cos(a)) for a in around], [0.72] * 150), 0.35)
    for i in range(5):
        ruff.add(egg((0, -13.6 - 0.35 * i, 148 - 4.2 * i), (4.4 + 0.3 * i, 1.3, 2.4), (-24, 0, 0)), 0.3)
    ruff.push(lambda x, y, z: 0.30 * np.sin(x * 1.9 + 0.6 * np.sin(z)) * step01(150, 148, z))
    fig.piece("ruff", "Cloth", ruff, 3000, dyes(LINEN, 1.25, 0.35, 0.15, 5, extra=lambda c, x, y, z, n, b: mix(c, np.array((0.13, 0.20, 0.17), F)[None], np.clip(0.8 * fbm(x, y, z, 8, 6), 0, 0.6)[:, None])), P.mantle_weights)
    coat = P.cloth(body, 2.8, 0.45, 4.0, crease=0.4)
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        coat.add(cone(mix(e, w, 0.45), mix(e, w, 0.92), 5.4, 7.6), 4).add(cone(mix(e, w, 0.62) + arr(0, 0, -3), mix(e, w, 0.90) + arr(0, 0, -9), 4.4, 5.4), 5)
        sh = J["upperarm_" + s]
        coat.add(egg(sh + arr(1.5 * side_of(s), 0, 3.4), (7.4, 7.6, 6.0)), 3)                    # puffed at the shoulder
    coat.both(lambda x, y, z: 95 - z - 30 * step01(24, 27, np.abs(x)))
    coat.shell(1.2)
    ax = coat.axes()
    for s in "lr":
        t = forearm(J, s, ax[1], ax[2], ax[3])
        coat.f = np.where((ax[1] * side_of(s) > 30) & (ax[3] > 66), np.maximum(coat.f, (t - 0.95) * 26), coat.f).astype(F)
    coat.both(lambda x, y, z: np.where((y < 0) & (np.abs(x) < 24), 2.0 + 6.5 * step01(100, 146, z) - np.abs(x), -9))
    TRIM = (0.36, 0.25, 0.085)

    def braid(c, x, y, z, n, b):
        front = (y < 0) * (np.abs(x) < 24) * step01(2.4, 2.0, np.abs(x) - 2.0 - 6.5 * step01(100, 146, z))
        cuff = sum(step01(0.80, 0.82, forearm(J, s, x, y, z)) * (x * side_of(s) > 30) * (z > 66) for s in "lr")
        c = mix(c, np.array(TRIM, F)[None] * (1 + 0.4 * np.clip(b, -1, 1))[:, None], np.clip(np.maximum(front, cuff), 0, 1)[:, None])
        stave = step01(0.30, 0.16, np.abs((z * 0.62) % 1.6 - 0.8)) * (np.floor(z * 0.62 / 1.6) % 7 < 5) * (np.abs(x) < 24) * (y > 0)
        return mix(c, np.array((0.085, 0.16, 0.16), F)[None], (0.5 * stave)[:, None])
    fig.piece("coat", "Cloth", coat, 7600, dyes(COAT, 2.0, 0.45, 0.22, 9, 3, None, braid), lambda p, r: P.sleeve_weights(p, r))
    def coat_trim(c, x, y, z, n, b):
        e = np.minimum(np.where(y < 0, np.abs(x) - 3 - step01(102, 10, z) * 12, 99), z - 10 - 1.4 * np.sin(np.arctan2(x, y) * 7))
        c = mix(c, np.array(TRIM, F)[None] * (1 + 0.4 * np.clip(b, -1, 1))[:, None], (step01(2.8, 2.3, e) * step01(0.5, 0.9, e))[:, None])
        weed = step01(0.1, 0.5, noise(x * 1.4, y * 1.4, z * 0.25, 5, 9)) * step01(64, 20, z)
        return mix(c, np.array((0.045, 0.085, 0.045), F)[None], (0.8 * weed)[:, None])
    skirt(fig, "tails", "Cloth", COAT, [(8, 31.0), (34, 26.6), (62, 22.8), (88, 20.0), (102, 18.4)], P.LONG, (9, 1.15, 11), 6.0, 1.2,
          lambda x, y, z: np.where(y < 0, 3.0 + step01(102, 10, z) * 12 - np.abs(x), 0.4 + step01(80, 10, z) * 3.0 - np.abs(x) - 60 * (z > 78)),
          lambda x, y, z: 10 + 1.4 * np.sin(np.arctan2(x, y) * 7), 7600, dyes(COAT, 2.0, 0.42, 0.25, 11, 4, (34, (0.05, 0.07, 0.05), 0.6), coat_trim), 0.6)
    vest = P.cloth(body, 1.2, 0.2, 2.0, crease=0.2, h=0.5, lo=(-26, -28, 88), hi=(26, 26, 160))
    shape_vest(vest, 22.0, 0.82)
    vest.both(lambda x, y, z: np.maximum(y - 2, 92 + 0.5 * np.abs(x) - z))
    fig.piece("vest", "Cloth", vest, 1600, dyes((0.15, 0.135, 0.085), 1.6, 0.45, 0.2, 6), trunk_only)
    # Pipes: a rank of nine at his back, highest in the middle, a cold light in each mouth
    pipes, mouths = Clay((-46, 6, 104), (46, 36, 236), 0.62), Clay((-46, 6, 104), (46, 36, 236), 0.62)
    for i in range(9):
        q = i - 4
        a = math.radians(q * 7.5)
        low, tall = arr(q * 2.9, 17.6 - abs(q) * 0.35, 120 + abs(q) * 1.0), 104 - 9.5 * abs(q) - (4 if i % 2 else 0)
        high = low + arr(math.sin(a) * tall, 4.0, math.cos(a) * tall)
        r = 2.35 - 0.14 * abs(q)
        pipes.add(cone(low, low + (high - low) * 0.10, 0.8, r)).add(cone(low + (high - low) * 0.10, high, r, r))
        pipes.cut(cone(high - (high - low) * 0.06, high + (high - low) * 0.05, r - 0.75), 0.1)
        m = low + (high - low) * 0.24 + arr(0, 1.9, 0)
        pipes.cut(block(m + arr(0, 0.6, 0), (r * 0.62, 1.4, 1.6), None, 0.2))
        mouths.add(egg(high - (high - low) * 0.035, (r - 0.5, r - 0.5, 1.2)))
        mouths.add(block(m - arr(0, 0.8, 0), (r * 0.5, 0.7, 1.3), None, 0.2))
    for z, half in ((137, 14.5), (158, 18.5)):
        pipes.add(path([(-half, 17.6 + (z - 120) * 0.04, z - 2.0), (0, 19.4 + (z - 120) * 0.04, z), (half, 17.6 + (z - 120) * 0.04, z - 2.0)], [1.5, 1.7, 1.5]), 0.4)
    fig.piece("pipes", "Brass", pipes, 6200, patina((0.44, 0.31, 0.13), amount=0.95, seed=6, old=0.15), rigid("spine_04"))
    fig.piece("mouths", "Teal", mouths, 700, dyes((0.10, 0.72, 0.56), spots=0.2, scale=4), rigid("spine_04"))
    cuffs = Clay((-62, -40, 60), (62, 30, 130), 0.5)
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        rot, L = P.along(e, w)
        cuffs.add(turned([(3.6, 0.80 * L), (5.6, 0.98 * L), (6.6, 1.10 * L)], e, rot))
    cuffs.shell(0.9)
    cuffs.push(lambda x, y, z: 0.6 * np.sin(np.arctan2(y + 6, z - 92) * 12 + x))
    fig.piece("cuffs", "Cloth", cuffs, 1200, dyes(LINEN, 1.25, 0.4, 0.15, 5), lambda p, r: r.skin(p, only=("lowerarm", "hand")))
    return fig


# ---------------------------------------------------------------- The people of the Mooring

def white_of(c, x, y, z, n, b, share=0.5):
    return mix(c, np.array((0.52, 0.50, 0.46), F)[None], np.full((len(x), 1), share, F))


def tress(fig, rig, name, parent, pts, r0, r1, colour, tris=700, twist=0.0):
    """A plait that hangs: a chain of bones and a rope of hair around them."""
    rig.chain(name, parent, pts)
    fine = [arr(*q) for q in kc.curve([tuple(p) for p in pts], 26)]
    lo, hi = np.min(fine, axis=0) - 6, np.max(fine, axis=0) + 6
    c = Clay(lo, hi, 0.34)
    n = len(fine)
    rad = [r0 + (r1 - r0) * i / (n - 1) for i in range(n)]
    if twist:
        for k in range(3):
            c.add(path([tuple(q + arr(math.cos(i * twist + k * 2.094) * rad[i] * 0.55, math.sin(i * twist + k * 2.094) * rad[i] * 0.4, 0)) for i, q in enumerate(fine)], [r * 0.62 for r in rad]), 0.25)
    else:
        c.add(path([tuple(q) for q in fine], rad)).push(lambda x, y, z: 0.25 * np.sin((x + y) * 3.4 + 2 * noise(x, y, z, 6, 2)))
    m = len(pts) - 1
    d = np.array(pts, F)

    def weigh(p, r):
        q = np.stack([np.linalg.norm(p - f, axis=1) for f in np.array(fine, F)])
        t = np.argmin(q, axis=0) / (n - 1.0) * m
        out = {parent: 1 - step01(0.0, 0.25, t)}
        for i in range(m):
            w = np.clip(1 - np.abs(t - (i + 0.5)), 0, 1)
            if i == 0:
                w = np.where(t < 0.5, 1, w)
            if i == m - 1:
                w = np.where(t > m - 0.5, 1, w)
            out["%s_%d" % (name, i + 1)] = (w * step01(0.0, 0.25, t)).astype(F)
        return out
    fig.piece(name, "Fur", c, tris, dyes(colour, 1.7, 0.4, 0.25, 3), weigh)


def beard_clay(size=1.0, low=0.0, open_mouth=True):
    b = Clay((-11, -21, 132), (11, 3, 171), 0.32)
    b.add(egg((0, -8.4, 159.6), (5.4 * size, 4.0, 4.4))).add(cone((0, -10.2, 158), (0, -13.0, 150 - low), 3.8 * size, 1.4 * size), 2.4)
    for k in (1, -1):
        b.add(cone((6.6 * k, -2.4, 167), (4.8 * k, -7.4, 160.6), 1.0, 2.6), 1.6)
        b.add(path([(0.3 * k, -11.8, 164.2), (2.6 * k, -11.2, 163.2), (4.6 * k, -9.6, 160.6)], [0.8, 0.95 * size, 0.4]), 0.5)
    if open_mouth:
        b.cut(egg((0, -11.8, 162.4), (2.0, 2.2, 0.55)), 0.4)
    b.push(lambda x, y, z: 0.26 * np.sin(x * 3.6 + 2.2 * noise(x, y, z * 0.4, 5, 3)) + 0.22 * noise(x * 1.5, y, z * 0.3, 2.4, 6))
    return b


def glasses(fig, r=2.2, mat="Teal", colour=(0.35, 0.62, 0.55), z=170.0, y=-9.9):
    g = Clay((-12, -15, z - 5), (12, 3, z + 5), 0.24)
    for k in (1, -1):
        g.add(hoop((3.3 * k, y - 0.4, z), r, 0.34, (86, 0, 10 * k))).add(path([(5.6 * k, y + 0.6, z + 0.3), (7.8 * k, y + 5, z + 0.5), (8.3 * k, y + 10.5, z)], [0.3, 0.3, 0.3]))
    g.add(path([(-1.2, y - 0.5, z + 0.3), (0, y - 0.9, z + 0.8), (1.2, y - 0.5, z + 0.3)], [0.3, 0.32, 0.3]))
    fig.piece("glasses", "Brass", g, 800, patina(**OLD_BRASS), rigid("head"), small=1.2)


def orla():
    """Orla Quill, chart keeper: seventy, straight as a mast, white plait to the belt, a case of charts across her back."""
    rows = [(97, 16.6, -1.5, 0.82), (66, 21.0, -0.6, 0.9), (38, 25.0, 0.2, 0.95), (16, 28.0, 0.4, 0.98)]
    rig, J, fig, body = start("SK_Orla", 0.86, 0.94, 0.8, rows=rows)
    NAVY, WOOL, SAND = (0.018, 0.030, 0.062), (0.24, 0.20, 0.145), (0.45, 0.37, 0.25)
    skin = (0.50, 0.33, 0.25)
    face = Face(J, fem=0.95, age=0.85, gaunt=0.5, nose=1.06, hook=0.4, bags=0.5, lips=0.75)
    fig.piece("face", "Skin", face.clay, 4600, face.paint(skin, (0.46, 0.44, 0.41), (0.14, 0.24, 0.32), brow=0.6), P.head_only, small=2.0)
    WHITE = (0.50, 0.48, 0.44)
    hair = cap_hair(165.0, -7.6, (8.3, 9.9, 9.3))
    hair.push(lambda x, y, z: 0.20 * np.sin(np.arctan2(x, 178 - z + 0.0 * y) * 20 + 1.6 * noise(x, y, z, 6)) * step01(-9, -3, y))
    hair.add(egg((0, 10.5, 168.5), (4.0, 3.4, 3.6)), 1.6)
    fig.piece("hair", "Fur", hair, 1900, dyes(WHITE, 1.6, 0.4, 0.2, 3), P.head_only, small=1.3)
    tress(fig, rig, "hair", "head", [(0, 12.0, 167), (0.8, 15.6, 154), (2.0, 17.4, 138), (3.6, 18.6, 120), (4.6, 19.0, 104)], 2.5, 1.3, WHITE, 1300, 0.85)
    glasses(fig, 2.1)
    ink = lambda c, x, y, z, n, b: mix(c, np.array((0.015, 0.02, 0.05), F)[None], (0.8 * step01(0.1, 0.35, noise(x, y, z, 3, 8)) * (x < -58))[:, None])
    hands(fig, J, skin, 0.88, tris=1500, small=1.1, paint=dyes(skin, 1.25, 0.6, 0.14, 3, extra=ink))
    for s in "lr":
        fig.piece("boot_" + s, "Leather", foot(J, s, 0.95), 500, dyes((0.06, 0.035, 0.022), 1.9, 0.5, 0.2, 8), P.limbs)
    skirt(fig, "dress", "Cloth", WOOL, [(9, 25.0), (36, 21.6), (64, 18.0), (90, 14.8), (102, 13.0)], rows, (13, 0.8, 9), 2.0, 1.0, None, lambda x, y, z: 9 + 0.9 * np.sin(np.arctan2(x, y) * 9), 3200)
    blouse = P.cloth(body, 1.0, 0.3, 6.0, crease=0.3)
    blouse.both(lambda x, y, z: np.where(np.abs(x) < 24, 96 - z, -9))
    P.hide_sleeve(blouse, J)
    fig.piece("blouse", "Cloth", blouse, 1500, dyes((0.33, 0.37, 0.38), 1.3, 0.4, 0.15, 6, extra=lambda c, x, y, z, n, b: c * (1 - 0.35 * (np.abs((x * 0.7) % 1.6 - 0.8) < 0.22) * (np.abs(x) > 1.4))[:, None]), P.limbs)
    but = Clay((-3, -26, 98), (3, -6, 150), 0.32)
    for q in onto(blouse, [(0, -16, z) for z in range(108, 149, 6)], 0.2):
        but.add(egg(q, (0.85, 0.6, 0.85)))
    fig.piece("buttons", "Brass", but, 300, patina(**OLD_BRASS), trunk_only)
    coat = P.cloth(body, 2.0, 0.4, 3.0, crease=0.4)
    sleeves(coat, J, -9, 0.95)
    coat.both(lambda x, y, z: 95 - z)
    coat.shell(1.3)
    edge = lambda y, x, z: np.abs(x) - 2.4 - 5.5 * step01(104, 146, z)
    coat.both(lambda x, y, z: np.where((y < 0) & (np.abs(x) < 22), -edge(y, x, z), -9))

    def piping(c, x, y, z, n, b):
        t = (y < 0) * (np.abs(x) < 24) * step01(1.9, 1.5, edge(y, x, z))
        q = sum(step01(0.06, 0.03, np.abs(forearm(J, s, x, y, z) - 0.80)) * (x * side_of(s) > 30) * (z > 66) for s in "lr")
        return mix(c, np.array((0.42, 0.29, 0.10), F)[None], np.clip(np.maximum(t, q), 0, 1)[:, None])
    fig.piece("coat", "Cloth", coat, 4400, dyes(NAVY, 2.0, 0.45, 0.2, 9, 3, None, piping), P.limbs)

    def map_hem(c, x, y, z, n, b):                            # a coast line and soundings in yellow thread along the hem
        a = np.arctan2(x, y)
        coast = 34 + 5 * noise(a * 7, 0 * x, 0 * x, 1.0, 3) + 2.0 * noise(a * 19, 0 * x, 0 * x, 1.0, 5)
        t = np.maximum(step01(0.7, 0.35, np.abs(z - coast)), 0.7 * step01(0.7, 0.35, np.abs(z - coast + 4)))
        dots = step01(0.45, 0.3, np.hypot((a * 28) % 4 - 2, (z % 4.6) - 2.3)) * step01(0, 2, coast - 8 - z)
        rim = step01(2.2, 1.8, np.where(y < 0, np.abs(x) - 3 - step01(102, 16, z) * 11, 99))
        return mix(c, np.array((0.42, 0.29, 0.10), F)[None], np.clip(np.maximum(np.maximum(0.8 * t, 0.7 * dots), rim), 0, 1)[:, None])
    skirt(fig, "tails", "Cloth", NAVY, [(15, 28.6), (38, 24.8), (66, 20.6), (92, 16.8), (103, 14.6)], rows, (7, 0.8, 10), 5.0, 1.1,
          lambda x, y, z: np.where(y < 0, 3.0 + step01(102, 16, z) * 11 - np.abs(x), -9), lambda x, y, z: 16 + 1.0 * np.sin(np.arctan2(x, y) * 7), 3800, dyes(NAVY, 2.0, 0.42, 0.22, 10, 4, None, map_hem))
    coll = Clay((-15, -16, 144), (15, 16, 164), 0.4)
    coll.add(turned([(9.0, 147), (8.4, 152), (9.6, 159.5)], (0, 0.8, 0), None, 0.96)).shell(1.2)
    coll.both(lambda x, y, z: np.where(y < 0, 3.6 + 0.4 * (z - 148) - np.abs(x), -9))
    fig.piece("collar", "Cloth", coll, 700, dyes(NAVY, 2.0, 0.45, 0.2, 9), P.mantle_weights)
    fig.piece("belt", "Leather", P.belt(J, 100, 16.6, 0.8, 1.0, 0.82, -1.5), 700, dyes((0.10, 0.05, 0.025), 1.9, 0.5, 0.2, 5), P.limbs)
    # Rolled charts in a case across the back
    a, e = arr(-11, 18.0, 96), arr(11.5, 16.5, 146)
    up = (e - a) / np.linalg.norm(e - a)
    case = Clay((-26, 4, 86), (26, 32, 172), 0.45)
    case.add(cone(a, e, 5.0, 5.4)).cut(cone(mix(a, e, 0.9), e + up * 8, 4.3, 4.3), 0.2).add(hoop(e, 5.3, 0.8, P.along(a, e)[0])).add(hoop(mix(a, e, 0.2), 5.3, 0.7, P.along(a, e)[0]), 0.2)
    fig.piece("case", "Leather", case, 1000, dyes((0.13, 0.062, 0.030), 1.9, 0.45, 0.22, 6), rigid("spine_03"))
    rolls = Clay((-4, 4, 130), (30, 32, 178), 0.42)
    for i, (x, y, L) in enumerate(((-2.1, 0.6, 15), (1.8, 1.8, 19), (0.6, -2.0, 11), (2.2, -1.2, 23))):
        q = e + arr(x, y, 0)
        rolls.add(cone(q - up * 6, q + up * L, 1.6, 1.6)).cut(cone(q + up * (L - 1), q + up * (L + 2.5), 0.9), 0.1)
    fig.piece("charts", "Cloth", rolls, 1000, dyes((0.54, 0.43, 0.27), 1.25, 0.5, 0.2, 4, 3, None, lambda c, x, y, z, n, b: mix(c, np.array((0.18, 0.09, 0.05), F)[None], (0.7 * step01(0.6, 0.9, np.sin(z * 1.4)))[:, None])), rigid("spine_03"))
    strap = Clay((-24, -24, 90), (24, 24, 160), 0.42)
    q = onto(blouse, [tuple(q) for q in kc.curve([(-12, 12, 104), (-15.5, 0, 106), (-9, -13, 114), (0, -15, 126), (8, -13.5, 140), (12.5, -4, 151), (12, 8, 148)], 34)], 2.2)
    strap.add(path([tuple(v) for v in q], [1.1] * 34))
    fig.piece("strap", "Leather", strap, 700, dyes((0.13, 0.062, 0.030), 1.9, 0.45, 0.22, 6), trunk_only)
    # Dividers at the belt, the quill behind her ear
    d = Clay((-22, -20, 74), (-8, -4, 104), 0.28)
    d.add(rod((-14.6, -12.4, 98), 1.3, 0.5, (90, 0, 40))).add(cone((-14.6, -12.6, 97), (-13.0, -14.0, 79), 0.6, 0.2)).add(cone((-14.6, -12.6, 97), (-16.6, -12.8, 79), 0.6, 0.2))
    fig.piece("dividers", "Brass", d, 300, patina(**OLD_BRASS), P.rigid("pelvis"))
    f = Clay((-14, -10, 164), (-4, 20, 190), 0.26)
    f.add(path([(-8.6, -5.0, 169.0), (-9.4, 3, 173.4), (-9.6, 12, 179.5)], [0.25, 0.35, 0.25])).add(path([(-9.3, 2.0, 173), (-9.8, 8, 177), (-9.5, 15, 183)], [0.6, 1.9, 0.4]))
    f.both(lambda x, y, z: np.abs(x + 9.4) - 0.45)
    fig.piece("quill", "Bone", f, 260, dyes((0.62, 0.60, 0.56), 1.3, 0.4, 0.15, 3), rigid("head"))
    return fig


def bram():
    """Bram Copperwright: a door of a man in a scorched apron, bald, the beard ringed with copper, one forearm sleeved in it."""
    rig, J, fig, body = start("SK_Bram", 1.34, 1.13, 0.0, 6.0, rows=SHORT3)
    skin = (0.36, 0.185, 0.12)
    BEARD, COPPER = (0.055, 0.026, 0.014), dict(base=(0.55, 0.235, 0.115), amount=0.5)
    face = Face(J, wide=1.13, jaw=0.7, nose=1.25, brow=0.7, age=0.35, gaunt=-0.6, ears=1.15, smile=0.2)
    fig.piece("face", "Skin", face.clay, 4400, face.paint(skin, BEARD, (0.08, 0.05, 0.03), 0.5, grime=0.5), P.head_only, small=1.9)
    b = beard_clay(1.25, 0.0)
    b.add(egg((0, -11.0, 154.5), (5.6, 4.0, 5.0)), 2)
    fig.piece("beard", "Fur", b, 1900, dyes(BEARD, 1.9, 0.4, 0.25, 2.5), P.head_only, small=1.3)
    rings = Clay((-9, -26, 122), (9, -8, 156), 0.3)
    for i, x in enumerate((-3.6, 3.6)):
        tress(fig, rig, "beard_%d" % i, "head", [(x * 0.8, -13.4, 153), (x, -16.8, 143), (x * 1.05, -19.0, 131)], 2.2, 1.1, BEARD, 500, 1.0)
        for t in (0.40, 0.66, 0.9):
            q = arr(*[np.interp(t, (0, 0.5, 1), v) for v in ((x * 0.8, x, x * 1.05), (-13.4, -16.8, -19.0), (153, 143, 131))])
            rings.add(hoop(q, 2.1 - 0.6 * t, 0.65, (-14, 0, 0), 1.0, 1.4))
    fig.piece("rings", "Brass", rings, 700, patina(**COPPER), lambda p, r: {("beard_%d_%d" % (i, j)): ((p[:, 0] > 0) == (i == 1)) * ((p[:, 2] < 143) == (j == 2)) * 1.0 for i in (0, 1) for j in (1, 2)})
    soot = lambda c, x, y, z, n, b: mix(c, np.array((0.03, 0.022, 0.018), F)[None], np.clip(step01(34, 60, np.abs(x)) * 0.45 + 0.6 * np.clip(fbm(x, y, z, 8, 4), 0, 1), 0, 0.7)[:, None])
    hands(fig, J, skin, 1.42, tris=1500, small=1.1, paint=dyes(skin, 1.25, 0.6, 0.14, 3, extra=soot))
    arms(fig, body, J, skin, 2600, 1.02, soot)
    trousers(fig, body, (0.060, 0.052, 0.045), 1.6, 18, 101, 1.0, 0.8, 2600)
    boots(fig, J, (0.055, 0.032, 0.020), 1.32, 26, 8.4, 1100, 0.5, (20,))
    shirt = P.cloth(body, 1.6, 0.6, 6.0, crease=0.6)
    for s in "lr":                                           # sleeves torn off at the shoulder
        sh, el = J["upperarm_" + s], J["lowerarm_" + s]
        ax = shirt.axes()
        d = (el - sh) / np.linalg.norm(el - sh)
        t = (ax[1] - sh[0]) * d[0] + (ax[2] - sh[1]) * d[1] + (ax[3] - sh[2]) * d[2]
        shirt.f = np.where(ax[1] * side_of(s) > 20, np.maximum(shirt.f, t - 11 - 0.8 * np.sin(ax[2] * 1.4)), shirt.f).astype(F)
    shirt.both(lambda x, y, z: 95 - z)
    shirt.cut(cone((0, -1.0, 150), (0, -3.0, 172), 8.6, 9.4), 0.6)
    fig.piece("shirt", "Cloth", shirt, 3000, dyes((0.17, 0.045, 0.026), 1.8, 0.45, 0.25, 7, extra=soot), P.limbs)
    bib = P.cloth(body, 3.0, 0.2, 2.0, crease=0.1, h=0.5, lo=(-32, -32, 88), hi=(32, 28, 160))
    bib.both(lambda x, y, z: np.maximum(np.maximum(y + 3 - 0.0 * z, np.abs(x) - np.interp(z, (96, 112, 128, 143), (30, 23, 15.5, 12.5))), np.maximum(z - 143, 96 - z)))
    HIDE = (0.115, 0.058, 0.028)
    burns = lambda c, x, y, z, n, b: c * (1 - 0.55 * step01(0.42, 0.75, noise(x, y, z, 7, 14)) - 0.35 * np.clip(fbm(x, y, z, 12, 4), 0, 1))[:, None]
    hide = dyes(HIDE, 1.9, 0.42, 0.28, 8, 5, None, burns)
    fig.piece("bib", "Leather", bib, 1900, hide, trunk_only)
    apron = Clay((-46, -50, 34), (46, 30, 108), 0.55)
    apron.add(flare([(36, 31.0), (62, 28.6), (88, 27.0), (104, 25.6)], (5, 0.5, 10), 1.0)).shell(1.4)
    apron.add(egg((-11, -26.8, 80), (6.2, 3.0, 7.0)), 1.4)
    apron.both(lambda x, y, z: np.maximum(y - 4 + 0.10 * (104 - z), 38 + 4.0 * (np.abs(x) / 28) ** 2 + 0.8 * np.sin(x * 0.7) - z))
    fig.piece("apron", "Leather", apron, 2400, hide, lambda p, r: P.robe_weights(p, r, SHORT3))
    st = Clay((-30, -28, 96), (30, 28, 160), 0.45)
    for k in (1, -1):
        line_on(st, shirt, [(11.0 * k, -16, 142), (12.5 * k, -6, 151), (11 * k, 6, 151), (4 * k, 15, 138), (-8 * k, 17, 118), (-16 * k, 14, 104)], 1.1, 30, 1.0)
    fig.piece("straps", "Leather", st, 900, dyes((0.075, 0.038, 0.020), 1.9, 0.45, 0.22, 6), trunk_only)
    fig.piece("belt", "Leather", P.belt(J, 102, 26.6, 1.4, 1.2, 0.94, -2.8), 700, dyes((0.055, 0.03, 0.018), 1.9, 0.5, 0.2, 5), P.limbs)
    e, w = J["lowerarm_l"], J["hand_l"]
    rot, L = P.along(e, w)
    c = Clay(np.minimum(e, w) - 13, np.maximum(e, w) + 13, 0.4)
    c.add(turned([(8.6, 0.04 * L), (8.2, 0.35 * L), (6.6, 0.75 * L), (6.0, 0.96 * L)], e, rot)).shell(1.0)
    for t, r in ((0.05, 8.6), (0.34, 8.3), (0.64, 7.2), (0.95, 6.1)):
        c.add(hoop(mix(e, w, t), r, 0.8, rot), 0.3)
        P.bolts(c, P.around(8, r + 0.5, mix(e, w, t + 0.07), 1, rot), 0.6)
    fig.piece("sleeve", "Brass", c, 1400, patina(**COPPER), P.side_only("l", "lowerarm", "lowerarm_twist_01", "lowerarm_twist_02"))
    g = Clay((-12, -14, 172), (12, 14, 190), 0.34)          # a pair of thick glasses pushed up
    for k in (1, -1):
        g.add(hoop((3.6 * k, -8.6, 178.2), 2.5, 0.6, (60, 0, 8 * k)))
    g.add(hoop((0, 0.8, 177.0), 9.4, 0.5, (-10, 0, 0), 1.06))
    fig.piece("visor", "Leather", g, 600, dyes((0.05, 0.03, 0.02), 1.9), rigid("head"))
    rag = Clay((14, 8, 66), (34, 26, 104), 0.42)
    rag.add(path([(20.5, 15.5, 102), (23, 18.5, 88), (23.6, 19.6, 72)], [1.6, 3.6, 4.4])).push(lambda x, y, z: 0.7 * np.sin(np.arctan2(x - 23, y - 18) * 6 + z * 0.1))
    fig.piece("rag", "Cloth", rag, 420, dyes((0.36, 0.31, 0.22), 1.4, 0.4, 0.3, 5, extra=soot), lambda p, r: P.robe_weights(p, r, SHORT3))
    return fig


def pell():
    """Pell, lens grinder: nineteen, all elbows, a crown of lenses on a wire, a smock powdered with glass."""
    rig, J, fig, body = start("SK_Pell", 0.76, 0.88, 0.85, rows=SHORT3)
    rig.chain("chain_lens", "pelvis", [(15.0, -9.5, 97), (16.6, -11.4, 82), (17.6, -12.6, 70)])
    skin, RED = (0.50, 0.30, 0.205), (0.23, 0.066, 0.018)
    face = Face(J, fem=1.0, gaunt=-0.45, nose=0.86, hook=-0.25, open_=1.22, ears=1.15, jaw=-0.35)
    fig.piece("face", "Skin", face.clay, 4600, face.paint(skin, RED, (0.12, 0.30, 0.16), freckles=1.0, brow=0.7), P.head_only, small=2.0)
    hair = cap_hair(161.5, -8.4, (8.8, 10.2, 9.8))
    rng = K_random(3)
    for i in range(30):                                      # cut with the wrong scissors
        a = rng.uniform(-2.5, 2.5)
        x, y = math.sin(a) * 8.4, 1.8 + math.cos(a) * 9.4
        z = rng.uniform(165, 180)
        r = math.sqrt(max(0.12, 1 - ((z - 173) / 10.2) ** 2))
        hair.add(path([(x * r, y * r, z), (x * (r + 0.22), y * (r + 0.20), z - 2.6), (x * (r + 0.26), y * (r + 0.24), z - 6.4)], [1.7, 1.2, 0.2]), 0.8)
    for x in (-5.4, -2.6, 0.6, 3.4):                         # a fringe
        hair.add(path([(x, -6.8, 180.2), (x * 1.08 + 0.5, -9.4, 177.6), (x * 1.15 + 1.4, -10.0, 174.6)], [1.7, 1.2, 0.2]), 0.7)
    comb(hair, 30, 0.14)
    fig.piece("hair", "Fur", hair, 2800, dyes(RED, 1.8, 0.4, 0.22, 3), P.head_only, small=1.3)
    crown, lens = Clay((-19, -19, 166), (19, 16, 194), 0.3), Clay((-19, -19, 166), (19, 4, 194), 0.3)
    crown.add(hoop((0, 0.6, 178.6), 9.8, 0.55, (-9, 0, 0), 1.10))
    for i, (x, y, z, r) in enumerate(((-9.2, -9.4, 181.5, 2.5), (-4.0, -13.0, 183.6, 3.0), (3.2, -13.4, 181.8, 2.4), (9.0, -10.0, 183.8, 2.9))):
        rr = (74, 0, math.degrees(math.atan2(x, -y)) * 1.0)
        crown.add(hoop((x, y, z), r, 0.45, rr)).add(path([(x * 0.88, y * 0.62, 179.4), (x * 1.05, y * 0.9, 178.8), (x, y, z - r)], [0.34, 0.34, 0.34]))
        lens.add(rod((x, y, z), r - 0.1, 0.35, rr, 0.1))
    fig.piece("crown", "Brass", crown, 1500, patina(**OLD_BRASS), rigid("head"))
    fig.piece("lenses", "Teal", lens, 420, dyes((0.14, 0.62, 0.55), spots=0.3, scale=4), rigid("head"))
    hands(fig, J, skin, 0.84, tris=1500, small=1.1)
    trousers(fig, body, (0.085, 0.066, 0.050), 0.9, 18, 101, 0.5, 0.5, 2400)
    boots(fig, J, (0.13, 0.066, 0.030), 0.90, 25, 6.2, 900, 0.5)
    smock = P.cloth(body, 1.9, 0.4, 4.0, crease=0.35)
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        smock.add(cone(mix(e, w, 0.2), mix(e, w, 0.55), 5.6, 5.8), 3).add(hoop(mix(e, w, 0.62), 4.9, 1.1, P.along(e, w)[0], 1.0, 1.5), 0.8)
    sleeves(smock, J, -9, 0.68)
    smock.both(lambda x, y, z: 95 - z)
    smock.cut(cone((0, -1.0, 151), (0, -2.6, 172), 6.2, 7.4), 0.5)
    GREEN = (0.070, 0.145, 0.095)
    dust = lambda c, x, y, z, n, b: mix(c, np.array((0.46, 0.52, 0.46), F)[None], np.clip(0.75 * fbm(x, y, z, 9, 8) - 0.12, 0, 0.55)[:, None])
    fig.piece("smock", "Cloth", smock, 3400, dyes(GREEN, 1.6, 0.45, 0.2, 7, extra=dust), P.limbs)
    skirt(fig, "tail", "Cloth", GREEN, [(56, 22.4), (76, 20.2), (94, 17.8), (103, 16.4)], SHORT3, (9, 0.8, 9), 5.0, 1.0,
          lambda x, y, z: np.where(np.abs(x) > np.abs(y) * 1.1, step01(92, 58, z) * 3.4 - np.abs(y) - 60 * (z > 90), -9), lambda x, y, z: 57 + 0.8 * np.sin(np.arctan2(x, y) * 9), 2600,
          dyes(GREEN, 1.6, 0.45, 0.2, 7, extra=dust))
    fig.piece("belt", "Leather", P.belt(J, 100, 15.6, 1.2, 1.1, 0.82, -1.4), 700, dyes((0.13, 0.066, 0.030), 1.9, 0.5, 0.2, 5), P.limbs)
    pouch = Clay((-26, -22, 76), (26, 6, 106), 0.4)
    pouch.add(block((-12.4, -11.8, 91.5), (4.4, 2.0, 5.0), (0, 0, -38), 1.0)).add(block((-12.6, -12.2, 95), (4.7, 2.2, 1.9), (0, 0, -38), 0.7))
    fig.piece("pouch", "Leather", pouch, 420, dyes((0.13, 0.066, 0.030), 1.9, 0.5, 0.2, 5), P.rigid("pelvis"))
    mask = Clay((-14, -18, 144), (14, 14, 162), 0.36)        # dust mask, pulled down
    mask.add(egg((0, -10.6, 153.4), (5.0, 3.0, 3.4), (18, 0, 0))).add(hoop((0, 0.4, 154.4), 8.2, 0.45, (12, 0, 0), 1.05))
    mask.push(lambda x, y, z: 0.25 * np.sin(z * 2.6))
    fig.piece("mask", "Cloth", mask, 700, dyes((0.44, 0.38, 0.28), 1.3, 0.4, 0.2, 4), P.mantle_weights)
    c, l2 = Clay((10, -20, 62), (24, -5, 100), 0.3), Clay((10, -20, 62), (24, -5, 100), 0.3)
    for i, (x, y, z, r) in enumerate(((16.0, -11.6, 87, 2.3), (17.4, -13.0, 80.4, 2.8), (17.8, -13.4, 72.4, 2.2))):
        c.add(hoop((x, y, z), r, 0.4, (90, 0, 40))).add(cone((x - 0.3, y + 0.2, z + r), (x - 0.5, y + 0.3, z + r + 2.6), 0.3))
        l2.add(rod((x, y, z), r - 0.1, 0.35, (90, 0, 40), 0.1))
    sway = lambda p, r: {"chain_lens_1": 1 - step01(84, 80, p[:, 2]), "chain_lens_2": step01(84, 80, p[:, 2])}
    fig.piece("string", "Brass", c, 700, patina(**OLD_BRASS), sway)
    fig.piece("string_glass", "Amber", l2, 240, dyes((0.85, 0.36, 0.09), spots=0.3, scale=3), sway)
    return fig


def marrow():
    """Marrow, ragpicker: more coats than person. A brim, two eyes, and a pack that rattles."""
    rows = [(97, 21.0, -1.5, 0.86), (66, 25.5, -0.6, 0.92), (38, 29.0, 0.2, 0.96), (18, 31.0, 0.4, 0.98)]
    rig, J, fig, body = start("SK_Marrow", 1.12, 1.02, 0.0, 2.0, rows=rows)
    rig.chain("chain_a", "spine_04", [(-13, 27, 128), (-14.6, 30, 112), (-15.4, 32, 98)])
    rig.chain("chain_b", "spine_04", [(12, 28, 124), (13.6, 31, 106)])
    MUD, MOSS, WINE, STRAW = (0.080, 0.060, 0.044), (0.075, 0.088, 0.046), (0.120, 0.034, 0.036), (0.40, 0.31, 0.17)
    face = Face(J, wide=1.02, age=0.45, nose=1.1, bags=0.6, open_=1.05, brow=0.3)
    fig.piece("face", "Skin", face.clay, 2600, face.paint((0.46, 0.29, 0.20), (0.22, 0.20, 0.18), (0.50, 0.36, 0.08), grime=0.4), P.head_only, small=1.9)

    def patched(base, seed, others=(WINE, MOSS, STRAW)):
        def extra(c, x, y, z, n, b):
            return patch_on(c, np.where(np.abs(x) > 26, y * 1.0 + 40, np.arctan2(x, -y) * 22), np.where(np.abs(x) > 26, np.abs(x), z), seed, others, 0.55)
        return dyes(base, 1.8, 0.45, 0.28, 8, seed, None, extra)
    hands(fig, J, (0.055, 0.040, 0.030), 1.08, "Leather", 1300, 1.0)
    boots(fig, J, (0.055, 0.035, 0.024), 1.22, 24, 7.6, 900, 0.7)
    coat = P.cloth(body, 2.6, 1.0, 4.0, crease=0.9)
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        coat.add(cone(mix(e, w, 0.3), mix(e, w, 0.92), 6.0, 7.2), 3)
    sleeves(coat, J, -9, 0.96)
    coat.both(lambda x, y, z: 95 - z)
    skirt(fig, "under", "Cloth", WINE, [(13, 28.4), (42, 25.6), (72, 22.4), (100, 19.6)], rows, (10, 1.0, 9), 2.0, 1.2, None, lambda x, y, z: 13 + 1.8 * np.sin(np.arctan2(x, y) * 9) + 1.0 * np.sin(np.arctan2(x, y) * 23), 3000, patched(WINE, 9, (MUD, STRAW)))
    skirt(fig, "over", "Cloth", MUD, [(30, 31.4), (56, 28.4), (80, 25.0), (103, 21.4)], rows, (8, 1.1, 10), 6.0, 1.2,
          lambda x, y, z: np.where(y < 0, 2.5 + step01(102, 30, z) * 13 - np.abs(x - 3), -9), lambda x, y, z: 32 + 5 * noise(np.arctan2(x, y) * 6, 0 * x, 0 * x, 1.0, 5) + 1.4 * np.sin(np.arctan2(x, y) * 21), 3200, patched(MUD, 5))
    cape = Clay((-46, -32, 96), (46, 34, 166), 0.55)         # three shawls, one over the other
    for i, (r, z) in enumerate(((10.6, 116), (9.6, 127), (8.6, 137))):
        t = Clay(cape.lo, cape.lo + (cape.n - 1) * cape.h, cape.h)
        t.f[:] = t.FAR
        for s in "lr":
            a, e = J["upperarm_" + s], J["lowerarm_" + s]
            t.add(cone((0, 0.6, 149), a, r + 1.0, r + 1.0), 6).add(cone(a, mix(a, e, 0.62), r + 1.0, r + 2.4), 6)
        t.add(egg((0, 0, 134), (17.5 + r * 0.4, 14.5 + r * 0.4, 20)), 8).add(cone((0, 1, 148), (0, 0.6, 157), 10.4, 9.0), 4)
        t.push(lambda x, y, z1, i=i: 1.1 * np.sin(np.arctan2(x, -y) * (12 + 3 * i) + i + 2 * noise(x, y, z1, 12, 3 + i)) * step01(156, 130, z1))
        t.both(lambda x, y, z1, i=i, z=z: z - 0.18 * np.abs(x) + 2.2 * noise(np.arctan2(x, y) * 9, 0 * x, 0 * x, 1.0, 7 + i) + 1.2 * np.sin(np.arctan2(x, y) * 27) - z1)
        cape.merge(t, 0)

    q = coat.axes()                                          # the coat stays beneath them
    tuck = P.resample(cape, coat) + 1.6 - 14 * step01(27, 33, np.abs(q[1]))
    coat.f = np.where(q[3] > 120.5 - 0.18 * np.abs(q[1]), np.maximum(coat.f, tuck), coat.f).astype(F)
    fig.piece("coat", "Cloth", coat, 3600, patched(MUD, 3), P.limbs)

    def bands(c, x, y, z, n, b):
        q = z + 0.18 * np.abs(x)
        c = np.where((q > 138)[:, None], np.array(STRAW, F)[None] * (0.45 + 0.12 * noise(x, y, z, 5, 2))[:, None], np.where((q > 128)[:, None], np.array(MOSS, F)[None] * (1 + 0.25 * noise(x, y, z, 5, 2))[:, None], c))
        return c.astype(F)
    fig.piece("shawls", "Cloth", cape, 4600, dyes((0.125, 0.040, 0.036), 1.8, 0.45, 0.28, 8, 7, None, bands), P.mantle_weights)
    wrap = Clay((-15, -20, 146), (15, 16, 172), 0.38)        # cloth over mouth and nose
    wrap.add(egg((0, -4.0, 160.6), (8.2, 9.0, 6.8))).add(hoop((0, 0.4, 154.5), 8.8, 2.8, (8, 0, 0), 1.05, 1.2), 1.5).add(egg((0, -11.2, 164.8), (3.9, 3.0, 3.9)), 2)
    wrap.push(lambda x, y, z: 0.45 * np.sin(z * 1.5 - 0.35 * np.abs(x) + 2 * noise(x, y, z, 6, 4)))
    fig.piece("wrap", "Cloth", wrap, 1700, patched((0.19, 0.155, 0.105), 4, (WINE,)), P.head_only)
    hat = Clay((-26, -26, 166), (26, 28, 206), 0.42)
    hat.add(turned([(24.0, 175.0), (21.0, 176.4), (12.0, 177.6), (9.8, 179.0), (9.4, 186.0), (7.6, 193.0), (3.0, 196.0)], (0, 0.8, 0)), 0)
    hat.cut(egg((0, 0.6, 173), (9.0, 10.4, 11.6)), 0.3)
    hat.both(lambda x, y, z: 174.6 - z + 3.4 * np.sin(np.arctan2(x, y) * 2 + 0.6) * step01(9, 24, np.hypot(x, y)) - 60 * (np.hypot(x, y) < 0))
    hat.push(lambda x, y, z: 0.5 * noise(x, y, z, 6, 3))
    fig.piece("hat", "Leather", hat, 1900, patched((0.070, 0.050, 0.036), 6, (MOSS,)), rigid("head"))
    deck = Clay((-14, -14, 176), (18, 16, 214), 0.36)        # a band with needles, buttons and one good feather
    deck.add(hoop((0, 0.8, 181.0), 9.8, 1.0, None, 1.0, 1.7))
    deck.add(path([(9.0, 1.0, 180), (11.5, 4.5, 192), (10.0, 9.0, 205)], [0.6, 1.9, 0.3]))
    fig.piece("band", "Cloth", deck, 700, dyes(STRAW, 1.4, 0.4, 0.25, 4, extra=lambda c, x, y, z, n, b: mix(c, np.array((0.03, 0.12, 0.13), F)[None], step01(184, 187, z)[:, None])), rigid("head"))
    fig.piece("rope", "Fur", P.belt(J, 101, 22.2, 0.5, 1.3, 0.88, -2.0), 700, dyes((0.34, 0.25, 0.13), 1.6, 0.4, 0.3, 4), P.limbs)
    # The pack: a frame, a roll, a kettle, whatever hangs
    pack = Clay((-26, 12, 98), (26, 44, 176), 0.55)
    pack.add(egg((0, 25, 131), (17, 10.5, 19))).add(egg((-3, 25.5, 148), (13, 9.5, 11)), 4)
    pack.push(lambda x, y, z: 0.9 * np.sin(x * 0.5 + 3 * noise(x, y, z, 11, 3)) + 0.5 * noise(x, y, z, 5, 5))
    fig.piece("pack", "Cloth", pack, 2000, patched((0.150, 0.118, 0.072), 8), rigid("spine_04"))
    roll = Clay((-32, 14, 146), (32, 36, 172), 0.5)
    roll.add(cone((-24, 25, 160), (24, 25, 160.5), 6.0)).push(lambda x, y, z: 0.4 * np.sin(np.arctan2(y - 25, z - 160) * 3 + np.hypot(y - 25, z - 160) * 1.6))
    fig.piece("roll", "Cloth", roll, 800, dyes(MOSS, 1.7, 0.45, 0.25, 6, extra=lambda c, x, y, z, n, b: mix(c, np.array(STRAW, F)[None], (0.8 * step01(0.7, 0.9, np.sin(x * 0.55)))[:, None])), rigid("spine_04"))
    ties = Clay((-30, 8, 100), (30, 44, 172), 0.45)
    for x in (-11, 11):
        ties.add(hoop((x, 25, 160.3), 6.3, 0.8, (0, 90, 0)))
        line_on(ties, pack, [(x, 34, 153), (x * 0.95, 36, 140), (x * 0.85, 36, 126), (x * 0.8, 32, 114)], 0.8, 18, 0.4)
        ties.add(path([(x * 1.05, 15, 150), (x * 1.18, 9, 158), (x * 1.18, 0, 160)], [0.9, 0.9, 0.9]))
    fig.piece("ties", "Leather", ties, 900, dyes((0.075, 0.040, 0.022), 1.8, 0.45, 0.25, 5), rigid("spine_04"))
    k1 = Clay((-26, 20, 88), (-6, 42, 126), 0.4)
    k1.add(turned([(2.6, -5.2), (5.4, -4.4), (5.9, -1.0), (4.6, 2.6), (2.4, 3.6), (0.8, 5.0)], (-15.0, 31.6, 100))).add(path([(-19.4, 31.6, 102), (-18.4, 31.6, 110), (-15, 31.6, 112.4), (-11.6, 31.6, 110), (-10.6, 31.6, 102)], [0.5] * 5))
    k1.add(cone((-15, 31.6, 112), (-13.4, 28.4, 126), 0.4))
    fig.piece("kettle", "Brass", k1, 700, patina((0.42, 0.20, 0.09), amount=0.8), lambda p, r: {"chain_a_1": 1 - step01(114, 106, p[:, 2]), "chain_a_2": step01(114, 106, p[:, 2])})
    k2 = Clay((4, 22, 92), (24, 42, 126), 0.36)
    for x, y, z in ((11.4, 31.4, 102), (15.6, 31.8, 105)):
        k2.add(turned([(1.6, -5), (2.5, -4), (2.6, 1.2), (0.9, 3.2), (0.8, 6.0), (1.1, 6.6)], (x, y, z))).add(cone((x, y, z + 6), (12.2, 28.6, 124), 0.3))
    fig.piece("bottles", "Teal", k2, 500, dyes((0.05, 0.28, 0.20), spots=0.3, scale=4), rigid("chain_b_1"))
    return fig


def tobit():
    """Old Tobit, diver: the suit without its helmet, a collar of copper, a white moustache like a rope end, one eye gone to milk."""
    rig, J, fig, body = start("SK_Tobit", 1.14, 1.04, 0.0, 4.0)
    rig.chain("chain_line", "pelvis", [(-19.5, -4.0, 98), (-21.5, -5.0, 82)])
    CANVAS, SALT, COPPER = (0.225, 0.165, 0.090), (0.55, 0.53, 0.48), dict(base=(0.50, 0.225, 0.110), amount=0.85)
    skin = (0.40, 0.205, 0.140)
    face = Face(J, age=1.0, wide=1.05, nose=1.28, bags=0.7, brow=0.5, ears=1.2, jaw=0.2, smile=0.2, open_=0.95)
    base = face.paint(skin, SALT, (0.12, 0.24, 0.30), 0.35, grime=0.15)

    def milk(p, nn, ao):                                     # his left eye has gone white
        c = base(p, nn, ao)
        d = np.linalg.norm(p - np.array((3.1, -9.6, 169.6), F), axis=1)
        return np.where((d < 1.5)[:, None] & (c.max(1) < 0.75)[:, None] & (p[:, 1] < -8.7)[:, None], mix(c, np.array((0.62, 0.64, 0.62), F)[None], np.full((len(p), 1), 0.72, F)), c).astype(F)
    fig.piece("face", "Skin", face.clay, 4600, milk, P.head_only, small=2.0)
    b = beard_clay(1.15, -3.0, False)
    for k in (1, -1):
        b.add(path([(0.4 * k, -12.4, 164.0), (3.6 * k, -12.0, 162.6), (6.6 * k, -9.6, 158.6), (7.6 * k, -8.6, 155.4)], [1.2, 1.55, 1.1, 0.3]), 0.5)
    b.push(lambda x, y, z: 0.2 * np.sin(x * 4 + z * 1.2 + 2 * noise(x, y, z, 5, 2)))
    fig.piece("beard", "Fur", b, 2200, dyes(SALT, 1.5, 0.45, 0.2, 2.5), P.head_only, small=1.4)
    fringe = cap_hair(163.5, -4.5, (8.3, 9.9, 8.4), (0, 2.0, 171.4))
    comb(fringe, 28, 0.2)
    fig.piece("hair", "Fur", fringe, 900, dyes(SALT, 1.5, 0.45, 0.2, 2.5), P.head_only)
    cap = Clay((-15, -15, 170), (15, 18, 200), 0.38)
    cap.add(egg((0, 1.4, 176.6), (9.2, 10.8, 10.6))).cut(egg((0, 0.8, 173), (8.0, 9.6, 10.8)), 0.3)
    cap.both(lambda x, y, z: 174.4 - 0.10 * y - z)
    cap.add(hoop((0, 1.2, 175.8), 9.4, 1.2, (-5, 0, 0), 1.13, 2.2), 0.6).add(egg((0.8, 2.4, 188.2), (2.6, 2.6, 2.2)), 0.5)
    cap.push(lambda x, y, z: 0.28 * np.abs(np.sin(np.arctan2(x, y - 1.2) * 20)))
    fig.piece("cap", "Fur", cap, 1500, dyes((0.16, 0.040, 0.026), 1.8, 0.4, 0.25, 4), rigid("head"))
    hands(fig, J, skin, 1.22, tris=1500, small=1.1)
    suit = P.cloth(body, 3.0, 0.75, 5.0, crease=0.8)
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        suit.add(cone(mix(e, w, 0.1), mix(e, w, 0.7), 7.0, 6.4), 4)
        kn, an = J["calf_" + s], J["foot_" + s]
        suit.add(cone(kn, mix(kn, an, 0.7), 9.4, 9.0), 4)
    suit.push(lambda x, y, z: 0.35 * np.sin(z * 0.5 + 3 * noise(x, y, z, 10, 8)))
    sleeves(suit, J, -9, 0.90)
    suit.both(lambda x, y, z: 12 - z)
    patches = lambda c, x, y, z, n, b: mix(mix(c, np.array((0.085, 0.052, 0.030), F)[None], (0.85 * step01(0.30, 0.33, noise(x, y, z, 14, 9)))[:, None]), np.array((0.06, 0.10, 0.07), F)[None], (0.5 * step01(52, 14, z) * step01(-0.1, 0.4, noise(x, y, z, 6, 5)))[:, None])
    col = Clay((-32, -28, 122), (32, 30, 166), 0.45)         # the collar of the suit, bolts and all; the canvas stays under it
    bell = egg((0, 0.2, 142), (24.5, 18.6, 12.0))            # straight down from its widest place
    col.add((lambda x, y, z: bell[0](x, y, np.maximum(z, 141.0)), arr(-25, -19, 122), arr(25, 19, 154))).add(turned([(13.6, 148), (12.8, 153), (12.6, 157.5)], (0, 0.6, 0)), 2.5)
    rim = lambda x, y: 134.5 + 0.012 * x * x - 0.02 * y * y * (y < 0)
    ax = suit.axes()
    low = rim(np.minimum(np.abs(ax[1]), 24), -np.sqrt(np.maximum(1 - (ax[1] / 24.5) ** 2, 0)) * 18.6 * (ax[2] < 0))
    tight = 2.6 - 9 * step01(low + 0.5, low - 7, ax[3]) - 2.0 * np.maximum(np.abs(ax[1]) - 20, 0)      # gathered in towards the rim, free below
    suit.f = np.where((ax[3] > 124) & (ax[3] < 170), np.maximum(suit.f, P.resample(col, suit) + tight), suit.f).astype(F)
    snug = P.resample(body, suit) - 1.1                      # and lies close on the shoulders beside it
    near = step01(150, 144, ax[3]) * 12 + step01(33, 38, np.abs(ax[1])) * 12
    suit.f = np.where(ax[3] > 140, np.maximum(suit.f, snug - near), suit.f).astype(F)
    fig.piece("suit", "Cloth", suit, 7600, dyes(CANVAS, 1.7, 0.45, 0.25, 8, 3, None, patches), P.limbs)
    for s in "lr":
        e, w = J["lowerarm_" + s], J["hand_" + s]
        P.tube_at(fig, "cuff_" + s, "Leather", mix(e, w, 0.74), mix(e, w, 1.02), [(6.2, 0), (5.6, 0.5), (5.4, 1.0)], 500, dyes((0.050, 0.030, 0.020), 1.9, 0.45, 0.2, 5), lambda p, r: r.skin(p, never=FINGERS + ["thumb"]), 0.9, 0.42, bands=((0.3, 6.1, 0.55), (0.75, 5.8, 0.55)))
        fig.piece("boot_" + s, "Leather", foot(J, s, 1.30), 700, dyes((0.060, 0.038, 0.024), 1.9, 0.45, 0.25, 7), P.limbs)
        toe = Clay((min(J["foot_" + s][0] - 11, 40), -28, -2), (max(J["foot_" + s][0] + 11, -40), 12, 14), 0.42)
        toe.f[:] = P.resample(foot(J, s, 1.36), toe)
        toe.both(lambda x, y, z: np.maximum(y + 10.5 + 0.12 * z, z - 9))
        fig.piece("toe_" + s, "Brass", toe, 400, patina(**COPPER), P.limbs)
    # The helmet that belongs on it is long at the bottom
    col.both(lambda x, y, z: rim(x, y) - z)
    col.shell(1.7)
    col.cut(cone((0, 0.6, 148), (0, 0.6, 172), 11.0, 11.4), 0.3)
    col.add(hoop((0, 0.6, 157.4), 12.6, 1.2, None, 1.0, 1.3), 0.3)
    P.bolts(col, [q for q in P.around(12, 12.8, (0, 0.6, 159), 1.0)], 1.0)
    edge = [arr(math.sin(a) * 23.2, -math.cos(a) * 17.6 + 0.2, 0) for a in np.linspace(0, math.tau, 60)]
    col.add(path([tuple(q) for q in onto(col, [(q[0], q[1], rim(q[0], q[1]) + 0.8) for q in edge], 0.1)], [0.95] * 60), 0.4)
    P.bolts(col, [tuple(q) for q in onto(col, [(math.sin(a) * 22, -math.cos(a) * 17 + 0.2, 139.5) for a in np.arange(12) * math.tau / 12], 0.0)], 1.25)
    fig.piece("breastplate", "Brass", col, 3400, patina(**COPPER), lambda p, r: r.skin(p, only=("spine_04", "spine_05")))
    fig.piece("belt", "Leather", P.belt(J, 102, 24.0, 1.7, 1.3, 0.92, -2.2), 800, dyes((0.055, 0.032, 0.020), 1.9, 0.5, 0.2, 5), P.limbs)
    lead = Clay((-30, -34, 92), (30, 30, 112), 0.42)
    for a in (-0.95, -0.35, 0.35, 0.95, 2.4, 3.9):
        x, y = math.sin(a) * 25.6, -2.2 - math.cos(a) * 23.6
        lead.add(block((x, y, 101.6), (4.4, 1.7, 4.4), (0, 0, math.degrees(a)), 0.9))
    fig.piece("weights", "Steel", lead, 900, dyes((0.17, 0.17, 0.175), 1.4, 0.45, 0.3, 5), P.limbs)
    rope = Clay((-32, -16, 66), (-12, 8, 106), 0.4)          # his line, coiled
    for i in range(4):
        rope.add(hoop((-22.4 - 0.5 * i, -5.0 + 1.0 * i, 85 - 0.8 * i), 7.4 - 0.4 * i, 0.85, (90, 0, 72 + 5 * i), 1.35))
    rope.push(lambda x, y, z: 0.2 * np.sin((x + y + z) * 3.0))
    fig.piece("line", "Fur", rope, 1100, dyes((0.42, 0.32, 0.18), 1.5, 0.4, 0.25, 4), rigid("chain_line_1"))
    pipe = Clay((-10, -24, 152), (4, -8, 170), 0.26)
    pipe.add(path([(-1.6, -11.0, 162.2), (-3.4, -14.6, 160.8), (-4.6, -17.2, 160.4)], [0.45, 0.5, 0.6])).add(cone((-4.8, -17.6, 159.4), (-5.0, -17.8, 163.4), 1.3, 1.5), 0.3).cut(cone((-4.95, -17.75, 162.2), (-5.1, -17.9, 165), 0.9), 0.1)
    fig.piece("pipe", "Leather", pipe, 360, dyes((0.09, 0.040, 0.018), 1.9), rigid("head"))
    return fig


SHORT3 = P.SHORT


def K_random(seed):
    import random
    return random.Random(seed)


# ---------------------------------------------------------------- Heads to work on

LABS = dict(
    _old_wizard=(dict(age=0.55), dict(skin=(0.50, 0.31, 0.22), hair=(0.30, 0.28, 0.26), iris=(0.20, 0.30, 0.34), stubble=0.5)),
    old_harrier=(dict(fem=1.0), dict(skin=(0.52, 0.32, 0.225), hair=(0.10, 0.035, 0.014), iris=(0.10, 0.24, 0.12), brow=0.8, freckles=0.6)),
    wickblade=(dict(fem=0.35, gaunt=0.4, hook=0.3, jaw=-0.3, smile=0.18), dict(skin=(0.36, 0.20, 0.13), hair=(0.015, 0.012, 0.012), iris=(0.45, 0.24, 0.05), stubble=0.10, kohl=0.8)),
    clockwright=(dict(fem=1.0, age=0.35, wide=1.05, gaunt=-0.4, nose=1.08, bags=0.4), dict(skin=(0.30, 0.165, 0.105), hair=(0.05, 0.045, 0.045), iris=(0.10, 0.07, 0.04), grime=0.35)),
    orla=(dict(fem=1.0, age=0.9, gaunt=0.7, nose=1.1, hook=0.5, bags=0.6, lips=0.7), dict(skin=(0.55, 0.36, 0.27), hair=(0.45, 0.43, 0.40), iris=(0.16, 0.26, 0.32), brow=0.6)),
    bram=(dict(wide=1.12, jaw=0.8, nose=1.25, brow=0.8, age=0.35, gaunt=-0.6, ears=1.15), dict(skin=(0.42, 0.22, 0.15), hair=(0.03, 0.02, 0.018), iris=(0.08, 0.05, 0.03), stubble=0.8, grime=0.5)))


def face_lab(picture):
    rig = Rig()
    heads = []
    for name, (shape, look) in LABS.items():
        if name[0] == "_":
            continue
        fig = Figure("SK_" + name, rig)
        fig.piece("face", "Skin", Face(rig.at, **shape).clay, 6500, None, P.head_only)
        face = Face(rig.at, **shape)
        fig.pieces[0].clay, fig.pieces[0].paint = face.clay, face.paint(**look)
        obj = fig.build()
        for m in list(obj.data.materials):
            obj.data.materials.clear()
            obj.data.materials.append(bpy.data.materials.new("Skin"))
        heads.append((fig, obj))
        K.view_material, keep = (lambda *a: None), K.view_material
        fig.bake(1024, picture.rsplit("/", 1)[0])
        K.view_material = keep
        m = obj.data.materials[0]
        m.use_nodes = True
        m["slot"] = "Skin"
        skin_view(m, fig.sheet_c, fig.sheet_n)
    n = len(heads)
    for i, (fig, obj) in enumerate(heads):
        obj.modifiers.clear()
        obj.parent = None
        twin = obj.copy()
        bpy.context.scene.collection.objects.link(twin)
        obj.location = ((i - (n - 1) / 2) * 26, 0, 20)
        obj.rotation_euler = (0, 0, math.radians(-8))
        twin.location = ((i - (n - 1) / 2) * 26, 0, -18)
        twin.rotation_euler = (0, 0, math.radians(38))
        twin.location.z = -18
    studio((n * 320, 900), 20)
    shoot(picture, (0, -4, 170), 0, 4, 600, 60, ortho=max(n * 26, 26 * 6 * 0.5))


def skin_view(m, colour, bump):
    name = m.name
    old = bpy.data.materials.get("Skin")
    if old and old != m:
        old.name = "Skin_used"
    m.name = "Skin"
    K.view_material(m, colour, bump)
    m.name = name


FIGURES = dict(SK_Wickblade=wickblade, SK_Clockwright=clockwright, SK_Bailiff=bailiff, SK_Priest=priest, SK_Runner=runner, SK_Choirmaster=choirmaster,
               SK_Orla=orla, SK_Bram=bram, SK_Pell=pell, SK_Marrow=marrow, SK_Tobit=tobit)
