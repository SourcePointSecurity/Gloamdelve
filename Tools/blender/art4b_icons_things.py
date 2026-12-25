"""Parts, roads, callings, friends, places, elite traits and goals. Used by art4b_icons.py."""
from art4b_icons_core import *  # noqa: F401,F403
from art4b_icons_core import icon, m2, ki, kc
from art4b_icons_paths import rivet

import kit_creatures as cr

kc.MATS["IcCoatBlue"] = ((0.10, 0.15, 0.22), 0.75, 0.0, 0.0)
kc.MATS["IcCassock"] = ((0.19, 0.07, 0.13), 0.8, 0.0, 0.0)


def Q(kind):
    return lambda name, text, yaw=8, pitch=6, roll=0: icon(kind + "_" + name, text, yaw, pitch, roll)


PART, ROAD, CALL, FRIEND, PLACE, TRAIT = Q("Part"), Q("Road"), Q("Calling"), Q("Friend"), Q("Place"), Q("Trait")


def crystal(k, M, r, h, mat, seg=6, sh=1.0):
    k.lathe([(r * 0.72, 0), (r, h * 0.30), (r * 0.86, h * 0.72), (0, h)], seg, M=M, mat=mat, ang=5, sh=sh)


def shellfan(k, r=40, ribs=9, mat="IcShell", M=WHOLE, bulge=14):
    b = k.mark()

    def at(u, v):
        a = math.radians(lerp(14, 166, u))
        w = 1 + 0.045 * math.cos(u * math.tau * ribs) * v
        return (bulge * math.sin(math.pi * min(1, v * 0.9 + 0.1)) * (0.7 + 0.3 * math.sin(math.pi * u)) + 2.4 * math.cos(u * math.tau * ribs) * v,
                (4 + r * v) * w * math.cos(a), (4 + r * v) * w * math.sin(a))
    k.sheet(at, 90, 12, t=3, mat=mat)
    k.ball((10, 24, 12), (0, 0, 3), 12, 8, mat=mat)
    k.repeat(b, [M], keep=False)


# ---------------------------------------------------------------- Parts

@PART("HallBrass", "a broken corner fitting of old hall brass, with rivets and a star", 24, 14)
def f(k):
    m = T(0, 0, 0) @ RX(8)
    flat(k, [(-40, 40), (-12, 40), (-12, -8), (30, -8), (36, -15), (30, -21), (38, -28), (31, -36), (-40, -36)], 9, M=m, c=2.2, mat=BRASS)
    flat(k, [(-35, 35), (-17, 35), (-17, -13), (24, -13), (24, -31), (-35, -31)], 4, at=(5, 0, 0), M=m, c=1.0, mat=BRASS, sh=0.72)
    star(k, 13, 5.4, 6, m @ T(8, -26, -22), AMBER, 8)
    for y, z in ((-26, 28), (-26, 12), (-26, -2), (-4, -22), (12, -22)):
        b = k.mark()
        k.rivet((7, y, z), (1, 0, 0), 4.0, mat=IRON)
        k.repeat(b, [m], keep=False)
    placed(k, T(6, 20, 18) @ RX(-28), lambda q: (flat(q, [(-8, 14), (6, 16), (14, 0), (4, -16), (-10, -10)], 7, c=2, mat=BRASS), q.rivet((4, 2, 1), (1, 0, 0), 4.0, mat=IRON)))


@PART("KelpCord", "a coil of green kelp cord with two leaves", 12, 14)
def f(k):
    for i in range(5):
        for j in range(2):
            k.sweep([((3.6 if j else -3.6) + 1.2 * math.sin(3 * a + i), (30 - 1.5 * abs(i - 2) + 2.0 * math.sin(2 * a + i)) * math.cos(a) * 1.05, (22 + 2.0 * i) * math.sin(a) + 3 * (i - 2)) for a in
                     [math.tau * t / 48 for t in range(49)]], 3.4, 8, mat="IcCordGreen", sh=0.86 + 0.07 * i)
    for z in (-26, -20, -14):
        k.torus(9.4, 3.0, M=T(0, 0, z * 1.05) @ RX(90) @ SC(1.0, 0.95, 1), seg=20, sides=7, mat=CORD)
    for s, l in ((1, 1.0), (-1, 0.8)):
        k.sheet(lambda u, v, s=s, l=l: (9 + 5 * math.sin(v * 3), s * (20 + 26 * v * l) + 0, 14 + 30 * v * l + (u - 0.5) * 17 * math.sin(math.pi * min(1, 0.08 + 0.92 * v)) * 1.0 + 2 * math.sin(v * 14)), 6, 14, t=1.6, mat="IconBrine" if s > 0 else "IcLeaf", sh=0.62)


@PART("BoilerSlag", "a black glassy lump with ember in its cracks", 16, 14)
def f(k):
    b = k.mark()
    k.ball(62, (0, 0, 0), 20, 13, mat=EMBER)
    g = (1 + math.sqrt(5)) / 2
    turn = RZ(17) @ RY(12)
    for i, d in enumerate([v for a in (-1, 1) for b in (-g, g) for v in ((0, a, b), (a, b, 0), (b, 0, a))]):
        m = turn @ aim(Vector(d), (0, 0, 0)) @ T(5 * math.sin(4 * i), 5 * math.cos(7 * i), 26) @ RX(9 * math.sin(3 * i))
        s = (1.14, 0.92, 1.24, 1.0)[i % 4]
        k.lathe([(0, -8), (17 * s, -6), (17.5 * s, 4), (11 * s, 11), (4, 13 + 5 * (i % 3)), (0, 13 + 5 * (i % 3))], 4 + i % 4, M=m @ RZ(23 * i) @ SC(1.15, 0.92, 1), mat="IcSlag", ang=8)
    k.repeat(b, [RX(-16) @ SC(1, 1.16, 0.86)], keep=False)


@PART("ReefSplinter", "sharp splinters of sea-green reef glass", 14, 12)
def f(k):
    for y, a, r, h, s, x in ((0, 2, 11, 84, 1.0, 0), (-9, 24, 8.6, 62, 0.85, 6), (10, -26, 9, 66, 0.9, 5), (-14, 48, 6.6, 44, 0.75, 8), (16, -52, 6.6, 42, 0.8, 8), (3, -10, 6, 40, 1.1, 14)):
        crystal(k, T(x, y, -40) @ RX(a) @ RZ(11 * y), r, h, "IcReef", 5, s)
    k.rock((34, 52, 18), (2, 0, -48), n=12, mat=ROCK)


@PART("VaultSilver", "three star-stamped bars of silver", 28, 24)
def f(k):
    for y, z, a in ((-21, -20, 0), (21, -20, 0), (0, 5, 0)):
        m = T(0, y, z) @ RZ(a)
        k.box((62, 38, 24), (0, 0, 0), c=2.4, taper=(0.84, 0.74), M=m, mat=SILVER)
        star(k, 9, 3.8, 5, m @ T(0, 0, 12.4) @ RY(-90) @ RX(90), "IcWhite", 4)
        star(k, 8.4, 3.5, 5, m @ T(29.6, 0, 0) @ RY(-10), FORCE, 5)


@PART("ArchiveVellum", "a roll of vellum with ink lines and a ribbon", 12, 10, -24)
def f(k):
    k.sheet(lambda u, v: (12 * math.cos(v * 1.9) - 2, -40 + 80 * u, 14 - 46 * v + 5 * math.sin(v * 3) + 1.0 * math.sin(u * 17) * v), 26, 12, t=1.6, mat="IcVellum")
    pts = []
    for i in range(60):
        a, r = i * 0.32, 4 + 0.19 * i
        pts.append((r * math.cos(a), r * math.sin(a)))
    k.sweep([(0, -42, 18), (0, 42, 18)], 1.0, section=[(x, y) for x, y in [(15 * math.cos(math.tau * i / 28), 15 * math.sin(math.tau * i / 28)) for i in range(28)]], mat="IcVellum", ang=60)
    for s in (-1, 1):
        k.sweep([(p[0], s * 42.6, 18 + p[1]) for p in pts], 1.0, 5, mat=LEATHER)
    for i in range(4):
        k.box((2.4, 52 - 14 * (i % 2), 3), (14.0 - 5.0 * i * 0.9, -6 * (i % 2), 0 - 7.6 * i), c=0, mat="IcInk")
    k.ring(16.6, 2.6, 13, M=T(0, 4, 18) @ RX(90), seg=30, c=0.6, mat="IcHat")
    k.lathe([(8, 0), (7, 3), (0, 4)], 16, M=T(16, 4, 18) @ RY(90), mat="IcWax")


@PART("PumpFrost", "ice grown out of a brass pump collar", 14, 18)
def f(k):
    k.ring(27, 9, 16, (0, 0, -30), seg=36, c=2.4, mat=BRASS)
    for i in range(8):
        k.lathe([(4.4, 0), (4.4, 4), (0, 5)], 6, M=T(*polar(22.6, 45 * i, -22)), mat=IRON, ang=10)
    for i, (a, d, t, h, r) in enumerate(((0, 0, 0, 70, 9.4), (20, 10, 24, 54, 7.2), (100, 11, 24, 58, 7), (170, 11, 26, 50, 7), (250, 10, 24, 56, 7.2), (310, 11, 30, 48, 6.4), (60, 13, 42, 36, 5.4), (215, 13, 44, 36, 5.4))):
        p = polar(d, a)
        crystal(k, T(p[0], p[1], -26) @ RZ(a) @ RY(t), r, h, "IcIce", 6, 1.0 - 0.04 * i)


@PART("ShellPlate", "a thick ribbed plate of shell", 14, 10)
def f(k):
    for i, (z, s, sh) in enumerate(((-30, 1.0, 0.72), (-24, 0.78, 0.86), (-18, 0.56, 1.0))):
        b = k.mark()
        shellfan(k, 56, 9, "IcShell", T(9 * i, 0, z) @ SC(1, s * 0.92, s * 1.28), 15)
        for j in range(b[1], len(k.fs)):
            k.fs[j] = tuple(x * sh for x in k.fs[j])
        n = 19
        rim = []
        for t in range(n):
            a = math.radians(lerp(15, 165, t / (n - 1)))
            rim.append((9 * i + 4, 58.5 * math.cos(a) * s * 0.92, z + 58.5 * math.sin(a) * s * 1.28))
        k.sweep(rim, 1.7, 7, mat="IcNacre", sh=0.8)


@PART("EelNerve", "a violet nerve that forks and glows, held by a brass clip")
def f(k):
    trunk = curve([(0, -6, -46), (4, 6, -30), (0, -4, -12), (3, 4, 4), (0, 0, 16)], 20)
    k.sweep(trunk, [7.5, 6.6, 6.0, 5.4], 10, mat=VOLT)
    for pts, r in (([(0, 0, 14), (3, -14, 24), (0, -20, 38), (2, -32, 46)], 4.4), ([(0, 0, 14), (3, 12, 26), (0, 16, 40), (2, 28, 50)], 4.4), ([(3, 4, 2), (6, 20, 8), (3, 34, 6), (4, 44, 16)], 3.8), ([(1, -4, -10), (5, -20, -8), (2, -32, -2), (3, -42, 8)], 3.8),
                   ([(0, -20, 36), (3, -12, 44), (2, -10, 54)], 2.8), ([(3, 33, 6), (4, 40, -4), (3, 48, -8)], 2.8), ([(2, -31, -2), (3, -40, -12)], 2.6)):
        path = curve(pts, 14)
        k.sweep(path, [r, r * 0.8, r * 0.5], 8, mat=VOLT)
        k.ball(r * 2.3, tuple(path[-1]), 10, 7, mat="IcWhite")
    for z in (-34, -22):
        k.torus(9, 2.6, M=T(2, 3, z), seg=20, sides=7, mat=BRASS)
    k.box((8, 8, 19), (10, 4, -28), c=1.4, mat=BRASS)


@PART("MothWax", "a cake of wax with a moth pressed into it", 14, 14)
def f(k):
    k.lathe([(0, -9), (38, -9), (42, -5), (42, 4), (38, 8), (33, 8), (31, 5.4), (0, 5.4)], 40, M=T(0, 0, 0) @ RY(90), mat="IcWaxPale", lobe=lambda a, t: 1 + 0.025 * math.sin(5 * a) + 0.02 * math.sin(9 * a + 1))
    placed(k, T(7, 0, -1) @ SC(0.55, 0.62, 0.62), moth, EMBER, "IcWax", "IcWax")
    for a, l in ((-62, 15), (-100, 10), (-78, 7)):
        p = polar(38, a)
        k.sweep([(4, p[0], p[1] + 4), (6, p[0], p[1] - l)], [4.4, 5.4], 9, mat="IcWaxPale")
        k.ball(10.6, (6, p[0], p[1] - l), 10, 7, mat="IcWaxPale")


@PART("Quill", "a long feather with a brass nib", 8, 4, -34)
def f(k):
    def vane(side):
        return lambda u, v: (3 * math.sin(v * 2) + 2 * u, 7 * math.sin(v * 1.9 + 0.2) - 4 + side * u * (3 + 15 * math.sin(math.pi * (0.10 + 0.86 * v)) ** 0.8) * (1 - 0.10 * (math.sin(v * 41 + side) > 0.86)), -26 + 76 * v + u * 9)
    k.sheet(vane(-1), 6, 46, t=1.4, mat="IcFoe", sh=1.5)
    k.sheet(vane(1), 6, 46, t=1.4, mat=PALE)
    k.sweep([(3 * math.sin(v * 2) + 1.4, 7 * math.sin(v * 1.9 + 0.2) - 4, -26 + 76 * v) for v in [i / 14 - 0.24 for i in range(18)]], [2.6, 2.2, 1.6, 0.6], 8, mat=BONE)
    b = k.mark()
    k.lathe([(3.4, 0), (4.4, -3), (3.6, -8), (4.2, -11), (2.6, -20), (0, -27)], 14, mat=BRASS)
    k.repeat(b, [T(-0.4, -7.2, -42)], keep=False)


@PART("BoarTusk", "a curved tusk set in rusty iron")
def f(k):
    path = curve([(0, -26, -34), (0, 2, -36), (0, 25, -20), (0, 32, 8), (0, 22, 38)], 26)
    k.sweep(path, [12.5, 12.5, 11, 8.4, 5.4, 0.8], 18, mat=IVORY, tip=True)
    for i, w in ((2, 14.6), (6, 14.4)):
        k.torus(w - 1, 3.0, M=aim(path[i + 1] - path[i - 1], path[i]), seg=26, sides=8, mat=IRON)
    k.lathe([(15, -9), (16, -6), (14.4, 9), (0, 10)], 24, M=aim(path[1] - path[0], path[0]), mat=IRON)
    for i in range(6):
        a = math.tau * i / 6
        k.rivet(tuple(path[0] + Vector((15.4 * math.cos(a), 0, 15.4 * math.sin(a)))), (math.cos(a), 0, math.sin(a)), 2.0, mat=BRASS)
    for i in (12, 15):
        q = path[i]
        k.sweep([q + Vector((9.6 - (i - 12) * 0.5, -4, 3)), q + Vector((10.6 - (i - 12) * 0.5, 3, 0))], [0.8, 0.4], 5, mat=LEATHER)


@PART("ToothedWheel", "a toothed wheel, two of its teeth gone", 20, 14)
def f(k):
    r, n = 44, 14
    k.ring(r * 0.82, r * 0.26, 11, M=RY(90), seg=44, c=1.8, mat=STEEL)
    for i in range(n):
        if i in (2, 3):
            continue
        k.box((11, r * 0.24, r * 0.27), M=RX(360 / n * i) @ T(0, 0, r * 0.90), c=1.4, mat=STEEL, taper=(0.9, 0.66))
    for i in range(5):
        k.box((7, r * 0.16, r * 0.62), M=RX(72 * i) @ T(0, 0, r * 0.38), c=1.2, mat=STEEL, sh=0.9)
    k.lathe([(12, -8), (12, 8), (8, 10), (8, 5), (0, 5)], 22, M=RY(90), mat=BRASS)


@PART("MeridianEye", "a great eye of glass in a graded brass meridian", 12, 8)
def f(k):
    k.ball(62, (0, 0, 0), 24, 15, mat="IcWhite", sh=0.85)
    k.lathe([(17, 25), (15, 29), (0, 32.4)], 32, M=RZ(6) @ RY(90), mat=AMBER, ang=80)
    k.lathe([(7.4, 30.6), (6, 33), (0, 34)], 24, M=RZ(6) @ RY(90), mat=NIGHT, ang=80)
    k.ball(5, (33, 8, 7), 9, 6, mat="IcWhite")
    halo(k, 19, 3, 5, at=(26, 2.6, 0), mat=BRASS)
    k.ring(46, 7, 7, M=RZ(-22) @ RX(12) @ RY(90), seg=56, c=1.2, mat=BRASS)
    for i in range(24):
        k.box((8, 1.6, 5 if i % 3 else 7), M=RZ(-22) @ RX(12 + 15 * i) @ T(0, 0, 43), c=0, mat="IcInk")
    for s in (-1, 1):
        k.lathe([(5, 30), (4, 38), (6, 40), (6, 49), (3, 52), (0, 52)], 14, M=RX(12 + (0 if s > 0 else 180)), mat=BRASS)


@PART("BloomHeart", "a closed bud with a warm glow between its petals", 10, 10)
def f(k):
    k.lathe([(0, -30), (17, -24), (24, -8), (21, 12), (10, 30), (0, 40)], 24, mat="IcHoney", ang=80)
    for ring, (n, r, lean, h, mat, o) in enumerate(((5, 15, 0.62, 66, "PicPlum", 0), (6, 21, 1.0, 50, "IcLeaf", 24))):
        for i in range(n):
            a = 360 / n * i + o

            def petal(u, v, r=r, lean=lean, h=h):
                w = 20 * math.sin(math.pi * (0.14 + 0.80 * v)) ** 0.8
                return (r * (0.5 + 1.0 * math.sin(math.pi * (0.12 + 0.62 * v)) * lean + 0.34 * lean * v ** 3) - 5.4 * (2 * u - 1) ** 2, (u - 0.5) * w * 1.15, -32 + h * v)
            k.sheet(petal, 7, 12, t=2.6, M=RZ(a), mat=mat, sh=1.7 if ring == 0 else 1.15)
    k.sweep(curve([(0, 0, -30), (0, 2, -40), (0, -4, -52)], 8), [6, 5, 4], 10, mat="IcLeaf")
    for i in range(5):
        k.ball(4.0, (*polar(6 + 2 * (i % 2), 72 * i)[:2], 42 + 3 * (i % 2)), 8, 6, mat=AMBER)


@PART("LampwrightsKey", "a key whose bow is a little lantern", 10, 6, -32)
def f(k):
    placed(k, T(0, 0, 24) @ SC(1.0), lamp)
    k.lathe([(6, 2), (7.4, 4), (6, 6.4), (4.2, 7), (4.2, -48), (0, -50)][::-1], 16, mat=BRASS)
    for z in (-2, -8, -46):
        k.torus(5.0, 1.8, (0, 0, z), seg=18, sides=7, mat=IRON)
    flat(k, [(0, -24), (22, -24), (22, -29), (14, -29), (14, -33), (24, -33), (24, -42), (17, -42), (17, -38), (9, -38), (9, -43), (0, -43)], 8, c=1.2, mat=BRASS)


@PART("NacrePearl", "a great pearl in an open shell", 10, 14)
def f(k):
    shellfan(k, 46, 10, "IcNacre", T(-14, 0, -14), 10)
    b = k.mark()
    shellfan(k, 42, 10, "IcShell", WHOLE, 14)
    k.repeat(b, [T(-6, 0, -22) @ RY(74) @ SC(1, 1, 0.8)], keep=False)
    k.ball(35, (12, 0, 0), 22, 14, mat="IcNacre")
    k.ball((4, 9, 7), (26, -5, 8), 10, 7, mat="IcWhite")


@PART("EbbsBaton", "a choirmaster's baton with a wave curling from its tip", 8, 4)
def f(k):
    m = RX(-38)
    k.sweep([(0, 0, -30), (0, 0, 52)], [4.2, 1.8], 10, M=m, mat=PALE)
    k.lathe([(0, -56), (7, -54), (9, -46), (7, -36), (4, -32), (6, -29), (3.8, -26)], 18, M=m, mat="IcHat")
    k.torus(5.2, 1.8, M=m @ T(0, 0, -30), seg=16, sides=6, mat=BRASS)
    k.torus(8.6, 1.5, M=m @ T(0, 0, -46), seg=18, sides=6, mat=BRASS)
    pts = [m @ Vector(((9 + 7 * i / 70) * math.cos(i * 0.24), (9 + 11 * i / 70) * math.sin(i * 0.24), -20 + 66 * i / 70)) for i in range(71)]
    k.sweep(pts, [0.6, 3.6, 4.6, 5.4, 1.0], 9, mat=BRINE)
    for d, r in ((-19, 6), (22, 7), (9, 5)):
        k.ball(r, tuple(m @ Vector((4, d, 50 - abs(d) * 0.5))), 9, 6, mat=FORCE)


@PART("OrphanValve", "a hand wheel on a broken stub of pipe", 22, 18)
def f(k):
    k.torus(33, 5.0, M=T(16, 0, 10) @ RY(90), seg=44, sides=9, mat="IcHat")
    for i in range(5):
        k.sweep([(16, *(Vector(polar(5, 72 * i + 90)[:2]) + Vector((0, 10)))), (16, *(Vector(polar(32, 72 * i + 90)[:2]) + Vector((0, 10))))], [4.6, 3.4], 9, mat="IcHat")
    k.lathe([(9, 0), (9, 8), (5, 11), (0, 11)], 6, M=T(14, 0, 10) @ RY(90), mat=BRASS, ang=20)
    k.sweep([(16, 0, 10), (-14, 0, 10)], 5, 10, mat=STEEL)
    k.lathe([(13, -40), (17, -38), (17, -31), (12, -29), (12, 12), (15, 14), (15, 21), (9, 25), (0, 26)], 24, (-18, 0, 0), mat=BRASS, lobe=lambda a, t: 1 + (0.10 * math.sin(4 * a) if t < 0.05 else 0))
    for i in range(6):
        k.rivet((polar(17, 60 * i)[0] - 18, polar(17, 60 * i)[1], -34.6), polar(1, 60 * i), 2.2, mat=IRON)
    drop(k, T(2, 14, -34) @ SC(0.42), BRINE)


@PART("TownSpring", "the mainspring of the town clock in its barrel", 16, 10)
def f(k):
    pts = [(0, *(polar(6 + 0.40 * i, 15 * i)[:2])) for i in range(76)]
    k.sweep(pts, 1.0, section=[(-7, -1.3), (7, -1.3), (7, 1.3), (-7, 1.3)], up=(1, 0, 0), mat=SILVER, ang=30)
    k.ring(46, 5, 18, M=RY(90), seg=56, c=1.4, mat=BRASS)
    for i in range(30):
        k.box((9, 5.4, 6), M=RX(12 * i) @ T(-3, 0, 47), c=0.8, mat=BRASS, taper=(0.9, 0.7))
    k.lathe([(7, -10), (7, 12), (4, 14), (0, 14)], 18, M=RY(90), mat=AMBER)


@PART("SleeperPearl", "three dark plum pearls in folds of honey-coloured silk", 10, 16)
def f(k):
    k.ball(60, (0, 0, 9), 26, 17, mat="IcPlumPearl")
    k.ball((9, 14, 9), (24, -11, 24), 12, 8, mat="IcNacre")
    k.ball(24, (28, -29, -19), 16, 10, mat="IcPlumPearl")
    k.ball(17, (33, 29, -22), 14, 9, mat="IcPlumPearl")
    for i, (r, z, o) in enumerate(((46, -32, 0), (38, -24, 0.5), (30, -17, 0.2))):
        k.sweep([((r + 3.4 * math.sin(7 * t + o)) * math.cos(t) * 0.86, (r + 3.4 * math.sin(7 * t + o)) * math.sin(t), z + 3 * math.sin(5 * t + o)) for t in [math.tau * j / 60 for j in range(61)]], 6.4, 9, mat="IcHoney", sh=0.8 + 0.12 * i)
    for y, z, r in ((-6, 45, 3), (12, 47, 2.2)):
        k.ball(r * 2, (10, y, z), 8, 6, mat=AMBER)


@PART("StairSalt", "a stepped block of stair salt, white and rose, with clear crystals growing out of it", 14, 12)
def f(k):
    for x, y, z, w, d, h in ((0, 0, -30, 46, 84, 22), (-6, 9, -9, 34, 60, 20), (-10, 18, 11, 26, 36, 20)):
        k.box((w, d, h), M=T(x, y, z), c=2.4, mat="IcWhite", sh=0.92)
        for up, high in ((-0.30, 3.0), (0.02, 1.6), (0.20, 2.2)):
            k.box((w + 0.5, d + 0.5, high), M=T(x, y, z + h * up), c=0.4, mat="IcIvory", sh=0.8)
    for x, y, z, r, h, lean in ((4, -31, -21, 8, 40, 10), (10, -37, -21, 5, 22, 32), (12, -25, -21, 5, 24, -10), (2, -9, -1, 6, 30, 6), (8, -15, -1, 4, 17, 28),
                                (-8, 13, 19, 6.5, 30, 8), (-4, 21, 19, 5, 22, -14), (20, 37, -21, 5, 21, -22)):
        crystal(k, T(x, y, z) @ RX(lean), r, h, "IcIce")


@PART("Heartroot", "a heart grown of roots, with warm sap shining between them", 10, 6)
def f(k):
    heart(k, 1.55, AMBER, T(-6, 0, 2), 18)
    side = lambda s, a: (s * 41 * math.sin(a) ** 3, 2 + 2.6 * (13 * math.cos(a) - 5 * math.cos(2 * a) - 2 * math.cos(3 * a) - math.cos(4 * a)))
    for s in (-1, 1):
        for i, (grow, thick) in enumerate(((1.0, 8.5), (0.72, 6.5), (0.42, 5.0))):
            pts = []
            for j in range(19):
                y, z = side(s, math.pi * j / 18)
                pts.append((9 + 6 * (1 - grow) + 3 * math.sin(j * 0.9 + i), y * grow + 1.6 * math.sin(j * 1.3 + 2 * i), 2 + (z - 2) * (0.45 + 0.55 * grow)))
            k.sweep(pts, [thick * (0.75 + 0.25 * math.sin(j * 0.8 + i)) * 0.5 for j in range(19)], 9, mat="IcWood", sh=1.0 - 0.1 * i)
    for y0, y1, z1 in ((-3, -20, -58), (0, 3, -62), (4, 24, -55)):
        k.sweep([(8, y0, -36), (10, (y0 + y1) * 0.5 + 3, -46), (8, y1, z1)], [4.4, 3.0, 0.8], 8, mat="IcWood", sh=0.9)
    k.sweep([(4, 0, 24), (6, 5, 38), (2, 14, 50)], [5.0, 3.6, 1.6], 8, mat="IcWood")
    k.ball((7, 12, 22), (3, 15, 60), 12, 8, mat="IcLeaf")


@PART("MayorsChain", "a mayor's chain of tin and brass with a great seal", 8, 6)
def f(k):
    pts = [(0, 40 * math.cos(math.radians(t)) * (1.0 + 0.10 * math.sin(math.radians(t))), 14 + 36 * math.sin(math.radians(t))) for t in range(-66, 247, 26)]
    for i, q in enumerate(pts):
        if i % 2:
            k.lathe([(8.4, -2.4), (8.4, 2.4), (5, 3.6), (0, 3.6)], 18, M=T(*q) @ RY(90), mat=SILVER)
            k.ball(6, (4, q[1], q[2]), 9, 6, mat=AMBER)
        else:
            k.torus(6.4, 2.2, M=T(*q) @ RY(90), seg=18, sides=7, mat=BRASS)
    m = T(6, 0, -27) @ RY(90)
    k.lathe([(23, -3), (24, 0), (23, 3), (19, 4), (18, 2), (0, 2)], 8, M=m, mat=BRASS, ang=20)
    k.lathe([(17.6, 0), (17.6, 3), (0, 3.4)], 30, M=m, mat=SILVER)
    placed(k, T(11, 0, -28) @ SC(0.30, 0.44, 0.44), bell, BRASS)


@PART("ClosedEye", "a pale eye, shut, with long lashes in a silver setting", 6, 4)
def f(k):
    def edge(s, w=44, h=25):
        return [(0, w * math.cos(math.radians(t)), s * h * math.sin(math.radians(t)) ** 0.9 if 0 < t < 180 else 0) for t in range(0, 181, 9)]
    ring = [q for q in edge(1)] + [q for q in edge(-1)[::-1]][1:]
    k.sweep(ring, 4.4, 9, mat=SILVER)
    k.ball((30, 82, 47), (0, 0, 0), 28, 16, mat="IcNacre", sh=0.86)
    lid = [(16 - 0.006 * y * y, y, -5 - 13 * math.cos(math.radians(y * 90 / 38))) for y in range(-38, 39, 4)]
    k.sweep(lid, [1.0, 3.6, 4.4, 3.6, 1.0], 9, mat=VOLT)
    for i, j in enumerate((2, 6, 9, 13, 17)):
        q = Vector(lid[j])
        k.sweep([q, q + Vector((5, q.y * 0.14, -11)), q + Vector((6, q.y * 0.42, -20 + abs(q.y) * 0.12))], [2.8, 2.2, 0.5], 7, mat=VOLT)
    k.sweep([(15 - 0.006 * y * y, y, 6 + 9 * math.cos(math.radians(y * 90 / 34))) for y in range(-30, 31, 5)], [0.6, 1.8, 0.6], 7, mat="IcPlumPearl")
    for s in (-1, 1):
        k.ball(9, (0, s * 47, 0), 10, 7, mat=SILVER)


# ---------------------------------------------------------------- Roads

@ROAD("Gilded", "a road of golden flags to a gate with a skull over it: rich and cursed", 8, 20)
def f(k):
    for i, (y, z, w) in enumerate(((-6, -46, 34), (3, -36, 29), (9, -27, 25), (8, -19, 21), (3, -12, 18))):
        k.box((13 - i, w, 4), (30 - 13 * i, y, -24), c=1.2, mat=BRASS)
    for s in (-1, 1):
        k.lathe([(10, -26), (10, -20), (7, -18), (6.4, 20), (9, 23), (9, 28), (0, 28)], 18, (-34, s * 26, 0), mat=BRASS)
        placed(k, T(-34, s * 26, 40) @ SC(0.42), flame, WHOLE)
    k.sweep([(-34, 27 * math.cos(math.radians(a)), 26 + 20 * math.sin(math.radians(a))) for a in range(0, 181, 10)], 5.4, 10, mat=BRASS)
    placed(k, T(-28, 0, 48) @ SC(0.82), skull, WHOLE, AMBER, NIGHT)
    k.box((4, 40, 44), (-40, 0, 2), c=1, mat="IcInk")
    for y, z in ((-34, -20), (-38, -26), (28, -22)):
        k.lathe([(7, -1.4), (7, 1.4), (0, 2)], 18, M=T(18, y, z + 4) @ RX(20) @ RY(30), mat=AMBER)


@ROAD("Still", "a paper boat with a small light on quite still water", 14, 16)
def f(k):
    pool(k, 50, -20, sh=0.42)
    ripples(k, ((50, 2.4, 0.9), (36, 2.2, 0.7)), -19)
    b = k.mark()
    for s in (-1, 1):
        k.put([(0, -30, 6), (0, 30, 6), (0, 17, -14), (0, -17, -14), (s * 13, 0, 4), (s * 7, 0, -14)], [(0, 3, 5, 4), (4, 5, 2, 1), (0, 4, 1), (3, 2, 5), (0, 1, 2, 3)], mat="IcWhite", ang=5)
    k.put([(-6, -13, 3), (-6, 13, 3), (6, -13, 3), (6, 13, 3), (0, 0, 34)], [(0, 4, 1), (2, 3, 4), (0, 2, 4), (1, 4, 3), (0, 1, 3, 2)], mat="IcWhite", ang=5, sh=0.92)
    k.repeat(b, [T(0, 0, -6) @ RZ(-24) @ SC(1.15)], keep=False)
    k.ball(8, (10, 26, 9), 10, 7, mat=AMBER)
    crescent(k, 17, 110, 320, 7, PALE, at=(-20, -30, 32), thick=5)


@ROAD("Hunting", "the print of a great paw with a barbed bolt through it")
def f(k):
    k.ball((12, 50, 40), (0, 0, -18), 20, 12, mat="IcFur", bump=lambda d: 1 + 0.12 * max(0, -d.z) * abs(d.y) * 3 - 0.10 * max(0, d.z))
    for y, z, t in ((-32, 9, 24), (-12, 27, 8), (12, 27, -8), (32, 9, -24)):
        k.ball((11, 18, 26), M=T(0, y, z) @ RX(t), seg=14, rows=9, mat="IcFur")
        k.sweep([(2, y * 1.06, z + 11), (6, y * 1.18, z + 25)], [3.6, 0.4], 8, mat=IVORY)
    bolt(k, across(-38, (16, 2, -2), 1.05) @ SC(1.2, 2.2, 2.2), EMBER, WOOD, 34)


@ROAD("Trader", "a two-wheeled cart with an awning, a lamp and sacks", 34, 14)
def f(k):
    k.box((44, 70, 8), (0, 0, -16), c=1.4, mat=WOOD)
    for s in (-1, 1):
        k.box((4, 70, 13), (s * 21, 0, -7), c=1, mat=WOOD)
        m = T(s * 27, 4, -24) @ RY(90)
        k.torus(19, 3.0, M=m, seg=34, sides=7, mat=IRON)
        for i in range(8):
            k.sweep([(s * 27, 4, -24), (s * 27, 4 + 18 * math.cos(math.radians(45 * i)), -24 + 18 * math.sin(math.radians(45 * i)))], 1.7, 6, mat=WOOD)
        k.lathe([(5, -4), (5, 4), (0, 5)], 14, M=m, mat=BRASS)
        for y in (-30, 30):
            k.sweep([(s * 19, y, -12), (s * 19, y, 28)], 2.0, 7, mat=WOOD)
    for i in range(7):
        k.sheet(lambda u, v, i=i: (24 * (2 * v - 1), -39 + 78 / 7 * (i + u), 40 - 13 * (2 * v - 1) ** 2), 2, 8, t=2.4, mat="IcHat" if i % 2 else PALE)
        k.sheet(lambda u, v, i=i: (24.6, -39 + 78 / 7 * (i + u), 28 - (4 + 5 * math.sin(math.pi * u)) * v), 6, 2, t=2.0, mat="IcHat" if i % 2 else PALE)
    k.ball((22, 26, 24), (6, -16, 0), 14, 9, mat="PicCanvas")
    k.ball((20, 22, 19), (8, 12, -3), 14, 9, mat="PicCanvas", sh=0.85)
    placed(k, T(26, 31, 8) @ SC(0.55), lamp)
    k.sweep([(10, 34, -14), (14, 58, -20)], 2.4, 7, mat=WOOD)


@ROAD("Drowned", "steps that lead down under the waves, a lamp still burning below", 6, 18)
def f(k):
    for i in range(5):
        k.stone((14, 66 - 7 * i, 9), (-24 + 13 * i, 0, 20 - 11 * i), r=1.6, rough=0.6, grid=11, mat=ROCK, sh=1.0 - 0.10 * i)
    for s in (-1, 1):
        k.stone((13, 13, 64), (-32, s * 34, 16), r=2, rough=0.8, grid=11, mat=ROCK)
        k.ball(15, (-32, s * 34, 54), 12, 8, mat=BRASS)
    for i, (x, z, w, sh) in enumerate(((-2, 2, 48, 1.0), (16, -12, 50, 0.8), (34, -27, 46, 0.62))):
        k.sweep(curve([(x, w * t, z + (4.6 if j % 2 else -3)) for j, t in enumerate((-1, -0.66, -0.33, 0, 0.33, 0.66, 1))], 37), [2.0, 6.6, 6.6, 6.6, 2.0], 9, mat=BRINE, sh=sh)
    placed(k, T(48, 0, -20) @ SC(0.8), lamp)


# ---------------------------------------------------------------- Callings

@CALL("WizardBellwarden", "Lamplit Bell: a bell that is a lamp inside")
def f(k):
    b = k.mark()
    k.lathe([(0, 24), (5, 23.6), (9.6, 21), (12, 15)], 28, mat=BRASS)
    k.lathe([(11.4, 15), (12.4, 6), (14, -5), (17, -13)], 28, mat=AMBER, ang=80)
    for i in range(8):
        k.sweep([polar(12.4, 45 * i, 16), polar(13.4, 45 * i, 5), polar(15.0, 45 * i, -5), polar(18.6, 45 * i, -14)], 1.5, 7, mat=IRON)
    k.lathe([(17, -12), (18.6, -13), (23, -18), (23.4, -20.4), (21, -20.6), (0, -14)], 28, mat=BRASS)
    k.torus(13.4, 1.5, (0, 0, 4), seg=28, sides=6, mat=IRON)
    placed(k, T(14, 0, -3) @ SC(0.44), flame)
    k.torus(4.4, 1.5, M=T(0, 0, 27) @ RY(90), seg=14, sides=6, mat=BRASS)
    k.ball(8, (0, 0, -21), 12, 8, mat=IRON)
    k.repeat(b, [SC(1.55)], keep=False)
    for s in (0, 180):
        crescent(k, 48, s - 36, s + 36, 7, AMBER, at=(-3, 0, -4))


@CALL("WizardHarrier", "Snare and Star: a star caught between the jaws of a snare", 10, 24)
def f(k):
    k.ring(44, 7, 6, (0, 0, -22), seg=48, c=1.4, mat=IRON)
    for i in range(14):
        k.put([(38, -5, 0), (38, 5, 0), (44, 0, 0), (31, 0, 21)], [(0, 1, 3), (1, 2, 3), (2, 0, 3), (1, 0, 2)], M=T(0, 0, -20) @ RZ(360 / 14 * i), mat=STEEL, ang=10)
    star(k, 34, 14, 5, T(0, 0, 14), AMBER, 20)
    links(k, [(20 + 6 * i, 42 - 2 * i, -22 - 2 * i) for i in range(5)], BRASS, 3.4)


@CALL("WizardWickblade", "Quiet Lantern: a lantern half covered by a dark cloth")
def f(k):
    placed(k, T(0, 0, -4) @ SC(1.72), lamp)
    k.sheet(lambda u, v: ((25 + 3.4 * math.sin(u * 23)) * math.cos(lerp(-2.2, 0.35, u)) * (0.72 + 0.4 * v), (26 + 3.4 * math.sin(u * 23)) * math.sin(lerp(-2.2, 0.35, u)) * (0.72 + 0.4 * v), 30 - (66 - 20 * u) * v), 40, 14, t=2.2, mat="PicPlum", sh=1.5)
    crescent(k, 48, 296, 400, 8, VOLT, at=(-6, 0, 0))


@CALL("WizardClockwright", "Orrery Keeper: a little sky that turns on a cog", 14, 22)
def f(k):
    placed(k, T(0, 0, -30) @ RY(-90), cog, 36, 14, (0, 0, 0), BRASS, 9)
    k.lathe([(9, -28), (5, -20), (4, 0), (0, 0)], 16, mat=IRON)
    k.ball(24, (0, 0, 14), 16, 10, mat=AMBER)
    for r, t, a, s, mat in ((24, 12, 20, 11, FORCE), (39, -9, 215, 15, BRASS)):
        m = T(0, 0, 14) @ RX(t)
        k.torus(r, 1.7, M=m, seg=54, sides=6, mat=BRASS)
        k.ball(s, tuple(m @ Vector(polar(r, a))), 14, 9, mat=mat)


@CALL("BellwardenWizard", "Tide Bell: water runs round the bell", 10, 16)
def f(k):
    placed(k, T(0, 0, 6) @ SC(1.42), bell)
    for z, r, w in ((-24, 45, 7.0), (-6, 38, 5.6)):
        pts = [((r + 3 * math.cos(5 * a)) * math.cos(a), (r + 3 * math.cos(5 * a)) * math.sin(a), z + 4 * math.sin(5 * a)) for a in [math.tau * i / 72 for i in range(73)]]
        k.sweep(pts, w, 10, mat=BRINE)
    for y, z in ((-44, 6), (46, 2), (40, 14)):
        k.ball(6, (10, y, z), 9, 6, mat=FORCE)


@CALL("BellwardenHarrier", "Pier Warden: maul and harpoon crossed over a mooring post", 6, 6)
def f(k):
    k.lathe([(17, -48), (17, -42), (13, -39), (12, 2), (18, 6), (18, 14), (10, 19), (0, 20)], 22, (-12, 0, 0), mat=IRON)
    for z in (-24, -18, -12):
        k.torus(14.4, 3.0, (-12, 0, z), seg=24, sides=7, mat=CORD)
    placed(k, T(10, 0, -2) @ RX(-42), clapper)
    b = k.mark()
    k.sweep([(0, 0, -50), (0, 0, 24)], 2.6, 9, mat=WOOD)
    flat(k, [(0, 54), (6.4, 34), (15, 20), (10, 21), (4.6, 25), (3, 18), (-3, 18), (-4.6, 25), (-10, 21), (-15, 20), (-6.4, 34)], 6, c=1.8, mat=SILVER)
    k.torus(4, 1.5, (0, 0, 14), seg=14, sides=6, mat=BRASS)
    k.repeat(b, [T(18, 0, -2) @ RX(42)], keep=False)


@CALL("BellwardenWickblade", "Burning Anchor: an anchor all in flames")
def f(k):
    for y, z, s in ((-24, 8, 0.92), (24, 8, 0.92), (-11, 14, 1.05), (11, 14, 1.05), (0, 22, 1.1)):
        placed(k, T(-10, y, z - 8) @ SC(s), flame)
    placed(k, T(6, 0, -8) @ SC(1.32), anchor, IRON)


@CALL("BellwardenClockwright", "Boiler Hand: an iron fist with a gauge on its cuff, steam behind it")
def f(k):
    cloud(k, ((-37, -14, 19, 0.8), (-46, 8, 24, 0.95), (-36, 30, 17, 1.0), (26, -42, 17, 0.8), (42, -30, 21, 0.95)), x=-26)
    b = k.mark()
    k.ball((34, 46, 44), (-4, 0, 17), 18, 12, mat="PicSteel")
    for i in range(4):                                       # four curled fingers, two joints each
        y, up = -17.4 + 11.6 * i, (0, 2.6, 2.2, -1.4)[i]
        k.sweep(curve([(-2, y, 35 + up), (9, y, 35 + up), (18, y, 27 + up), (19, y, 14 + up * 0.5), (13, y, 5)], 14), [5.4, 6.3, 6.4, 6.0, 5.2], 14, mat="PicSteel", tip=True, sh=0.92 + 0.08 * (i % 2))
        k.lathe([(5.6, 0), (4.8, 2.4), (0, 3.6)], 16, M=T(13.5, y, 36 + up) @ RY(48), mat=BRASS)
    k.sweep(curve([(4, 26, 2), (17, 23, -2), (24, 11, -1), (25, -4, 2)], 14), [7.6, 7.8, 7.4, 6.4], 14, mat="PicSteel", tip=True)
    k.lathe([(0, -62), (19, -62), (20, -59), (19, -55), (16.5, -22), (19.4, -19), (18.4, -14), (15, -11), (0, -10)], 30, mat=BRASS, warp=lambda p: (p.x * 0.85, p.y, p.z))
    m = T(16.5, 0, -39) @ RY(88)
    k.lathe([(13.6, -4), (13.6, 3), (11, 4), (10.6, 2), (0, 2)], 28, M=m, mat=IRON)
    k.lathe([(10.6, 0), (10.6, 2.8), (0, 3)], 26, M=m, mat=PALE)
    k.sweep([(21, -5, -44), (21, 6, -33)], [1.2, 2.6], 6, mat=EMBER)
    k.repeat(b, [RX(-24)], keep=False)


@CALL("HarrierWizard", "Storm Fletcher: a barb feathered with lightning", 8, 6)
def f(k):
    m = across(42, (0, 0, 0))
    bolt(k, m @ SC(1.6, 4.6, 4.6), FORCE, WOOD, 20)
    b = k.mark()
    for s in (-1, 1):
        for i in range(3):
            o = -42 + 15 * i
            k.sweep([(o, 0, s * 2), (o - 7, 0, s * 12), (o, 0, s * 15), (o - 15, 0, s * 33)], [6.2, 6.4, 5.4, 0.6], 6, mat=VOLT, ang=20)
    k.repeat(b, [m], keep=False)
    for y, z, t in ((-2, 38, 24), (38, -8, -64)):
        flat(k, [(7, 20), (-10, -2), (0, -2), (-6, -20), (10, 3), (0, 3)], 6, M=T(8, y, z) @ RX(t), c=0.8, mat=VOLT)


@CALL("HarrierBellwarden", "Deck Hunter: a bow before a round shield", 8, 6)
def f(k):
    placed(k, T(-12, 6, 0) @ SC(0.92), m2.BrassGuard)
    placed(k, T(12, -4, 0) @ RX(-24) @ SC(1.0), bough)
    b = k.mark()
    bolt(k, across(0), FORCE, WOOD, 40)
    k.repeat(b, [T(16, -4, 0) @ RX(-24) @ SC(1, 1.05, 1.3)], keep=False)


@CALL("HarrierWickblade", "Night Poacher: a barb across a thin moon")
def f(k):
    crescent(k, 46, 62, 298, 24, PALE, at=(-6, 6, 0), thick=12)
    bolt(k, across(38, (10, 2, 0)) @ SC(1.5, 2.4, 2.4), EMBER, WOOD, 28)
    for y, z, r in ((34, -26, 7), (42, 6, 5), (20, 40, 6)):
        star(k, r, r * 0.35, 4, T(0, y, z), AMBER, 4)


@CALL("HarrierClockwright", "Trap Wright: a snare with a cog and a coil in its middle", 10, 28)
def f(k):
    k.ring(46, 7, 6, (0, 0, -20), seg=48, c=1.4, mat=IRON)
    for i in range(12):
        k.put([(39, -5.4, 0), (39, 5.4, 0), (45, 0, 0), (33, 0, 20)], [(0, 1, 3), (1, 2, 3), (2, 0, 3), (1, 0, 2)], M=T(0, 0, -18) @ RZ(30 * i), mat=STEEL, ang=10)
    placed(k, T(0, 0, -16) @ RY(-90), cog, 29, 11, (0, 0, 0), BRASS, 8)
    for i in range(4):
        k.torus(8, 2.4, (0, 0, -8 + 6 * i), seg=18, sides=7, mat=BRASS)
    k.ball(19, (0, 0, 21), 14, 9, mat=VOLT)
    for a in (30, 150, 270):
        q = polar(30, a, -2)
        zig(k, (0, 0, 20), q, VOLT, 2.2, 4, 5)


@CALL("WickbladeWizard", "Candle Thief: a hand takes the flame from a candle")
def f(k):
    placed(k, T(-2, -8, -54), candle, 46, 19, False)
    b = k.mark()
    ki.glove(k, RZ(180), "PicPlum", "PicPlum")
    for j in range(b[1], len(k.fs)):
        k.fs[j] = tuple(1.9 * x for x in k.fs[j])
    k.repeat(b, [T(-4, 27, 26) @ RX(62) @ SC(1.35)], keep=False)
    placed(k, T(12, -8, 22) @ SC(1.02), flame)


@CALL("WickbladeBellwarden", "Loud Shadow: a dark figure whose belly is a ringing bell")
def f(k):
    b = k.mark()
    hero(k, "PicPlum", False, "PicPlum")
    for j in range(b[1], len(k.fs)):
        k.fs[j] = tuple(1.7 * x for x in k.fs[j])
    k.repeat(b, [T(-14, 0, -44) @ SC(1.72)], keep=False)
    placed(k, T(16, 0, -20) @ RX(14) @ SC(0.86), bell)
    for s in (0, 180):
        for r, w, c in ((36, 6, 1.0), (48, 5, 0.75)):
            crescent(k, r, s - 34, s + 34, w, VOLT, at=(2, 0, -18), sh=c)


@CALL("WickbladeHarrier", "Barb and Wick: a burning knife and a barbed bolt crossed")
def f(k):
    placed(k, T(6, 2, -14) @ RX(38) @ SC(1.55, -1.55, 1.55), knife, STEEL, EMBER, 42, 6)
    bolt(k, across(48, (-6, 0, 0)) @ SC(1.55, 2.5, 2.5), FORCE, WOOD, 28)
    placed(k, T(2, -29, 32) @ SC(0.55), flame)


@CALL("WickbladeClockwright", "Clock Cutter: a knife goes through a cog, the halves part")
def f(k):
    r = 40
    for s in (-1, 1):
        b = k.mark()
        flat(k, arc_band(r * 0.56, r * 0.84, -86, 86, 22), 9, c=1.2, mat=BRASS)
        for i in range(6):
            k.box((9, r * 0.24, r * 0.30), M=RX(-75 + 30 * i - 90) @ T(0, 0, r * 0.93), c=1, mat=BRASS, taper=(0.9, 0.7))
        flat(k, arc_band(0.1, r * 0.22, -88, 88, 10), 11, c=0.8, mat=IRON)
        for a in (-52, 0, 52):
            k.box((6, r * 0.13, r * 0.42), M=RX(a - 90) @ T(0, 0, r * 0.40), c=0.8, mat=BRASS)
        k.repeat(b, [RX(-32) @ T(0, s * 14, 0) @ (WHOLE if s > 0 else RX(180))], keep=False)
    placed(k, T(12, 2, -14) @ RX(-32) @ SC(1.72), knife, SILVER, EMBER, 44, 4)
    for a, l in ((40, 52), (75, 50), (-140, 50), (-105, 48)):
        p, q = polar(40, a), polar(l, a)
        k.sweep([(8, p[0], p[1]), (8, q[0], q[1])], [2.4, 0.3], 6, mat=AMBER)


@CALL("ClockwrightWizard", "Sky Mender: a cracked star riveted together again")
def f(k):
    star(k, 48, 21, 5, T(0, 0, -3), AMBER, 24)
    k.sweep([(13, -4, 34), (15, 3, 18), (17, -5, 4), (16, 3, -8), (13, -3, -20)], [1.0, 2.4, 2.6, 2.4, 1.0], 6, mat="IcWax", ang=20)
    for y, z, a in ((0, 23, 8), (0, 4, -10), (0, -13, 12)):
        b = k.mark()
        k.box((5, 25, 7.6), (0, 0, 0), c=1.2, mat=IRON)
        for s in (-1, 1):
            k.rivet((3, s * 8.6, 0), (1, 0, 0), 2.8, mat=BRASS)
        k.repeat(b, [T(16, y, z) @ RX(a)], keep=False)


@CALL("ClockwrightBellwarden", "Ironmonger: a spring hammer over an anvil", 16, 12)
def f(k):
    k.box((26, 62, 15), (0, 0, -20), c=2.4, mat=STEEL)
    k.box((18, 28, 10), (0, 0, -32), c=2, mat=IRON)
    k.box((26, 44, 8), (0, 0, -41), c=2, mat=IRON)
    k.put([(8, 30, -13), (8, 30, -25), (-8, 30, -25), (-8, 30, -13), (0, 52, -13)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4), (0, 3, 2, 1)], mat=STEEL, ang=20)
    placed(k, T(4, -14, 24) @ RX(-118) @ T(0, 0, -6) @ SC(0.98), m2.SpringHammer)
    clash(k, (18, 14, -8), 20, AMBER, 9)


@CALL("ClockwrightHarrier", "Kennel Smith: a hound of brass with a key in its neck")
def f(k):
    b = k.mark()
    hound(k, BRASS, EMBER)
    recolour(k, b, {"PicFur": BRASS, "PicBone": "IcSilver"})
    k.repeat(b, [T(0, 6, 0) @ SC(1.3)], keep=False)
    cog(k, 11, 10, at=(9, -10, 6), mat=IRON, thick=4, hub=BRASS)
    for y, z in ((12, 14), (26, 12), (-14, -10)):
        k.rivet((9, y, z), (1, 0, 0), 2.2, mat=IRON)
    placed(k, T(-2, -32, 4) @ RX(90) @ SC(0.62), windkey, SILVER)


@CALL("ClockwrightWickblade", "Lantern Fitter: a lantern built on cogs", 10, 8)
def f(k):
    cog(k, 40, 14, at=(-14, 0, -4), mat=BRASS, thick=8, hub=IRON)
    placed(k, T(10, 0, -8) @ SC(1.35), lamp)
    cog(k, 15, 9, at=(22, 27, -28), mat=STEEL, thick=6, hub=BRASS)
    placed(k, T(12, 0, -6) @ SC(0.42), flame)


# ---------------------------------------------------------------- Friends

@FRIEND("Wenna", "Wenna Tarrow: grey hair, bailiff's cap without its badge, a door for a shield", 16, 6)
def f(k):
    b = k.mark()
    k.ball((20, 18, 26), (0, 0, 14), 18, 12, mat="PicSkin")
    k.ball((24, 25, 27), (-3.4, 0, 15), 16, 10, mat="IcPuff", sh=0.8)
    k.ball((15, 17.2, 21), (4.6, 0, 13.6), 16, 10, mat="PicSkin")
    for s in (-1, 1):
        k.ball((3, 4.2, 2.6), (11.0, s * 4, 16), 10, 6, mat=NIGHT)
        k.sweep([(12, s * 1.4, 18.4), (10.8, s * 7, 19.0)], [1.0, 0.6], 6, mat="IcPuff")
        k.sweep(curve([(-2, s * 11, 20), (-3, s * 14, 8), (0, s * 12, -4)], 8), [4.4, 4.8, 2.0], 9, mat="IcPuff", sh=0.8)
    k.sweep([(11.6, 0, 16), (13.8, 0, 10.6)], [1.2, 1.9], 7, mat="PicSkin")
    k.sweep([(11.6, -3.4, 5.4), (12.4, 0, 5.0), (11.4, 4, 6.6)], 0.8, 6, mat="IcWax")
    k.lathe([(12.6, 20), (13.6, 22), (13.4, 28), (15.4, 32), (13, 36), (0, 37)], 26, mat="IcEnamel", sh=2.4, warp=lambda p: (p.x * 1.02 - 1, p.y, p.z))
    k.sheet(lambda u, v: (10 + 11 * v, (u - 0.5) * 24 * (1 - 0.3 * v), 21.5 - 2.6 * v - 1.6 * (2 * u - 1) ** 2), 10, 4, t=1.6, mat="IcInk")
    k.torus(13.6, 1.0, (-1, 0, 23), seg=26, sides=5, mat=SILVER)
    m2.shoulders(k, "IcCoatBlue", 27, 15, -25)
    k.lathe([(9, 0), (13, -3), (12, -8), (8, -9)], 22, mat="IcHat")
    k.repeat(b, [T(0, -9, 6) @ SC(1.1)], keep=False)
    d = k.mark()
    for i in range(4):
        k.box((5, 10.4, 62), (0, -15.6 + 10.4 * i, 0), c=1, mat=WOOD, sh=0.9 + 0.08 * (i % 2))
    for z in (-21, 21):
        k.box((8, 44, 6), (0, 0, z), c=1.2, mat=IRON)
        for y in (-16, 0, 16):
            k.rivet((4, y, z), (1, 0, 0), 2.0, mat=BRASS)
    k.torus(5, 1.5, M=T(5, 12, -2) @ RY(80), seg=16, sides=6, mat=BRASS)
    k.repeat(d, [T(24, 27, -10) @ RZ(14) @ RX(-6) @ SC(0.86)], keep=False)


@FRIEND("Isolt", "Isolt Fenn: a harpooner in a dark oilskin hood, harpoon over the shoulder", 16, 6)
def f(k):
    b = k.mark()
    k.ball((19, 17, 26), (1, 0, 14), 18, 12, mat="IcSkinDark")
    for s in (-1, 1):
        k.ball((3, 4.6, 2.9), (10.3, s * 4, 16.4), 12, 8, mat=IVORY)
        k.ball((1.8, 2.0, 2.4), (11.4, s * 3.9, 16.4), 9, 6, mat="IcInk")
        k.sweep([(11.4, s * 1.4, 18.8), (10.2, s * 6.8, 20)], [1.1, 0.6], 6, mat=NIGHT)
    k.sweep([(11, 0, 16.4), (13.2, 0, 11)], [1.2, 1.9], 7, mat="IcSkinDark")
    k.sweep([(10.8, -3.4, 6), (11.6, 0, 5.6), (10.8, 3.4, 6)], 0.9, 6, mat="PicPlum", sh=1.5)
    k.sheet(lambda u, v: (-3 + (13.5 - 1.5 * v) * math.cos(lerp(0.72, math.tau - 0.72, u)), (13.6 + 2 * math.sin(v * 3)) * math.sin(lerp(0.72, math.tau - 0.72, u)) * (1 if v < 0.6 else 1 - (v - 0.6) * 0.75), -4 + 38 * v), 40, 12, t=2.4, mat="IcHat")
    k.ball((25, 24, 19), (-3.4, 0, 28), 16, 10, mat="IcHat")
    k.sweep([(9, -9, 2), (11, -9.6, 14), (9, -7.6, 26), (8.6, 0, 31), (9, 7.6, 26), (11, 9.6, 14), (9, 9, 2)], 2.0, 8, mat="IcHat", sh=1.2)
    for s, l in ((-1, 26), (1, 20)):
        k.sweep(curve([(9, s * 7.4, 22), (12, s * 9.6, 10), (13, s * 9, -l * 0.5)], 8), [1.6, 2.6, 0.8], 7, mat=NIGHT, sh=6)
    m2.shoulders(k, "IcHat", 26, 15, -25)
    k.lathe([(12, 1), (15, -2), (14.4, -8), (10, -9)], 24, mat=CORD)
    for y in (-7, 7):
        k.box((2, 5, 9), (15.6, y, -20), c=0.6, mat=BRASS)
    k.repeat(b, [T(0, 5, 0) @ SC(1.16)], keep=False)
    h = k.mark()
    k.sweep([(0, 0, -58), (0, 0, 30)], 2.6, 9, mat=WOOD)
    flat(k, [(0, 56), (6, 38), (14, 25), (9, 26), (4.4, 30), (3, 22), (-3, 22), (-4.4, 30), (-9, 26), (-14, 25), (-6, 38)], 6, c=1.8, mat=SILVER)
    for z in (4, 12, 18):
        k.torus(3.8, 1.6, (0, 0, z), seg=14, sides=6, mat=CORD)
    k.repeat(h, [T(18, -27, 2) @ RX(14)], keep=False)


@FRIEND("Corvin", "Corvin Thrupp: a thin priest with a wreath of unlit candles and a high collar", 16, 6)
def f(k):
    b = k.mark()
    k.ball((18, 16, 28), (0, 0, 14), 18, 12, mat="PicSkin", sh=1.15)
    k.ball((21, 20, 20), (-3.6, 0, 21), 16, 10, mat=NIGHT, sh=5)
    for s in (-1, 1):
        k.ball((3, 4.2, 2.0), (9.8, s * 3.8, 16.4), 10, 6, mat=NIGHT)
        k.torus(4.0, 0.7, M=T(10.6, s * 3.9, 16.2) @ RY(90), seg=16, sides=5, mat=BRASS)
        k.sweep([(11, s * 1.6, 20.6), (9.8, s * 6.4, 21.4)], [0.9, 0.5], 6, mat=NIGHT)
        k.sheet(lambda u, v, s=s: (3 - 10 * u + 5 * v, s * (12 + 3.6 * u + 5 * v), -6 + 21 * v), 5, 5, t=2, mat="PicPlum", sh=1.8)
    k.sweep([(10.6, 0, 16.4), (13.6, 0, 9.6)], [1.0, 1.8], 7, mat="PicSkin", sh=1.15)
    k.sweep([(10.6, -2.6, 4.8), (11, 0, 4.6), (10.6, 2.6, 4.8)], 0.7, 6, mat="IcWax")
    k.torus(12.4, 1.8, M=T(-1.4, 0, 25) @ RY(6), seg=28, sides=6, mat=BRASS)
    for i in range(7):
        a = 180 / 6 * i - 90
        p = polar(12.6, a)
        h = 11 + 3 * (i * 2 % 3)
        k.lathe([(2.9, 0), (2.9, h), (0, h + 0.6)], 12, (p[0] - 1.4, p[1], 25), mat="IcWaxPale")
        k.sweep([(p[0] - 1.4, p[1], 25 + h), (p[0] - 1.4, p[1] + 0.6, 28.6 + h)], 0.6, 5, mat=NIGHT)
    k.sweep(curve([(-1.4 + 12.6, 0, 40), (12, 2, 46), (11, -2, 52), (11, 2, 58)], 14), [0.4, 1.6, 1.8, 0.4], 7, mat=SMOKE)
    m2.shoulders(k, "IcCassock", 25, 14, -25)
    k.box((3, 6, 22), (14, 0, -15), c=0.8, mat=PALE)
    k.lathe([(5.4, 0), (4.4, 3), (0, 4)], 16, M=T(15, 0, -11) @ RY(90), mat=BRASS)
    k.repeat(b, [SC(1.1)], keep=False)


@FRIEND("Biscuit", "Biscuit: a young kelp hound with one white ear, a biscuit in the jaws")
def f(k):
    b = k.mark()
    hound(k)
    for j in range(b[1], len(k.fs)):
        k.fs[j] = tuple(1.7 * x for x in k.fs[j])
    recolour(k, b, {BRASS: "IcHat"})
    k.repeat(b, [T(0, -5, 0) @ SC(1.18)], keep=False)
    flat(k, [(-20, 15), (-23, 33), (-14, 41), (-7, 25), (-9, 11)], 6, at=(9, -6, 0), c=1.8, mat="IcWhite")
    k.lathe([(0, -3), (10, -3), (11.6, 0), (10, 3), (0, 3)], 26, M=T(4, 33, -10) @ RY(90), mat="IcThatch", lobe=lambda a, t: 1 + 0.05 * math.cos(9 * a))
    for y, z in ((30, -7), (36, -8), (33, -14)):
        k.ball(2.4, (8, y, z), 7, 5, mat=LEATHER)
    k.lathe([(6, -1.4), (6, 1.4), (0, 2)], 18, M=T(12, -20, -31) @ RY(90), mat=BRASS)
    for i, (y, l) in enumerate(((-26, 15), (-19, 19), (-11, 14))):
        k.sheet(lambda u, v, y=y, l=l: (6 + 2 * math.sin(v * 5), y + (u - 0.5) * 6 * (1 - 0.7 * v), -27 - l * v), 3, 7, t=1.4, mat="IcLeaf", sh=1.3)


@FRIEND("OldNan", "Old Nan: a lantern crab as big as a barrel, in a bad mood", 6, 14)
def f(k):
    k.ball((60, 76, 42), (0, 0, 0), 24, 14, mat="IcHat", bump=lambda d: 1 + 0.05 * math.cos(9 * math.atan2(d.y, d.x + 1e-6)) * (1 - abs(d.z)) - 0.10 * max(0, -d.z))
    for a, z in ((-50, 14), (-16, 17), (20, 17), (54, 13), (0, 21)):
        k.barnacle(tuple(Vector(polar(23, a, z))), tuple(Vector(polar(1, a, 1.1))), 5, mat=BONE)
    placed(k, T(-10, 0, 33) @ SC(0.92), lamp)
    for s in (-1, 1):
        k.sweep([(24, s * 11, 5), (32, s * 12, 17)], [3, 2.4], 8, mat="IcHat")
        k.ball(12, (33, s * 12, 20), 12, 8, mat=PALE)
        k.ball(5.4, (39, s * 11.4, 18), 9, 6, mat=NIGHT)
        flat(k, [(s * 4.4, 21), (s * 19, 28), (s * 19, 33), (s * 4.4, 26)], 13, at=(34, 0, 0), c=1.2, mat="IcHat", sh=0.8)
        k.sweep(curve([(16, s * 30, -4), (26, s * 42, 2), (30, s * 41, 14)], 10), [6, 7, 5], 10, mat="IcHat")
        b = k.mark()
        flat(k, [(-9, -6), (9, -8), (14, 8), (9, 27), (4, 30), (6, 15), (0, 9), (-4, 14), (-4, 26), (-9, 24), (-13, 8)], 13, c=1.0, mat="IcHat", sh=1.15)
        k.repeat(b, [T(32, s * 41, 15) @ RX(-s * 8) @ SC(1, s * 0.92, 0.92)], keep=False)
        for i in range(3):
            y = 26 + 9 * i
            k.sweep([(10 - 6 * i, s * y, -8), (14 - 6 * i, s * (y + 13), -4 - 2 * i), (16 - 6 * i, s * (y + 15), -26)], [4.4, 4.0, 0.8], 8, mat="IcHat", sh=0.9)
    k.sweep(curve([(31, -9, -8), (33, 0, -4), (31, 9, -8)], 8), 1.4, 7, mat=NIGHT)


# ---------------------------------------------------------------- Places of the harbour

def raft(k, w=74, d=62, z=-20):
    for i in range(7):
        k.box((d, w / 7 - 0.8, 6), (0, -w / 2 + w / 7 * (i + 0.5), z - 3), c=1.0, mat=WOOD, sh=0.88 + 0.06 * (i % 3))
    for x in (-d / 2 + 6, d / 2 - 6):
        k.box((6, w + 4, 6), (x, 0, z - 8), c=1, mat=WOOD, sh=0.8)
    for s in (-1, 1):
        for t in (-1, 1):
            k.sweep([(s * (d / 2 - 4), t * (w / 2 - 3), z - 16), (s * (d / 2 - 4), t * (w / 2 - 3), z + 5)], 3.4, 9, mat=WOOD)
    crescent(k, 42, 214, 326, 6, BRINE, at=(d / 2, 0, z + 24), thick=5)


def pot(k, at, r=8, plant=0, mat="IcWax"):
    x, y, z = at
    k.lathe([(r * 0.66, 0), (r * 0.94, r * 1.3), (r * 1.1, r * 1.3), (r * 1.1, r * 1.65), (r * 0.85, r * 1.65), (0, r * 1.4)], 18, at, mat=mat)
    if plant == 1:
        for i in range(6):
            a = 60 * i + 15
            k.sheet(lambda u, v, a=a: (r * (0.2 + 1.5 * v), (u - 0.5) * r * 1.1 * math.sin(math.pi * min(1, 0.1 + 0.9 * v)), r * 1.5 + r * 2.4 * math.sin(v * 1.9)), 4, 7, t=1.0, M=T(x, y, z) @ RZ(a), mat="IcLeaf", sh=1.4)
        k.ball(r * 0.9, (x, y, z + r * 3.4), 10, 7, mat=AMBER)
    if plant == 2:
        for i in range(4):
            q = polar(r * 0.45, 90 * i + 20)
            k.sweep(curve([(x + q[0], y + q[1], z + r * 1.4), (x + q[0] * 2, y + q[1] * 2, z + r * 3), (x + q[0] * 1.4, y + q[1] * 1.4, z + r * (4.2 + 0.5 * (i % 2)))], 8), [1.8, 1.6, 0.8], 7, mat="IcLeaf", sh=1.3)
            k.ball(r * 0.62, (x + q[0] * 1.4, y + q[1] * 1.4, z + r * (4.3 + 0.5 * (i % 2))), 9, 6, mat=FORCE)
    if plant == 3:
        k.ball(r * 2.3, (x, y, z + r * 2.4), 12, 8, mat="IcLeaf", sh=1.2, bump=lambda d: 1 + 0.12 * kc.wob(d, 0.3, 2))
        for i in range(5):
            q = polar(r * 0.95, 72 * i)
            k.ball(r * 0.6, (x + q[0], y + q[1], z + r * (2.5 + 0.4 * (i % 3))), 8, 6, mat=VOLT)


def shedroof(k, w, d, z, h, mat="IcRoof", at=(0, 0)):
    for s in (-1, 1):
        for i in range(4):
            t0, t1 = i / 4, (i + 1.25) / 4
            p0, p1 = Vector((at[0] + s * d / 2 * t0, 0, z + h * (1 - t0))), Vector((at[0] + s * d / 2 * t1, 0, z + h * (1 - t1)))
            c = (p0 + p1) / 2 + Vector((0, at[1], 1.2))
            k.box((  (p1 - p0).length, w, 2.4), M=T(*c) @ RY(s * math.degrees(math.atan2(h, d / 2))), c=0.6, mat=mat, sh=0.9 + 0.08 * (i % 2))
    k.sweep([(at[0], at[1] - w / 2, z + h + 2.4), (at[0], at[1] + w / 2, z + h + 2.4)], 2.4, 8, mat=BRASS)


@PLACE("Garden1", "a raft with three plant pots", 28, 26)
def f(k):
    raft(k)
    pot(k, (8, -23, -20), 9.4, 1)
    pot(k, (-10, 2, -20), 10.4, 2)
    pot(k, (12, 24, -20), 9.4, 3)


@PLACE("Garden2", "a small glass house on the raft, plants inside", 28, 22)
def f(k):
    raft(k)
    pot(k, (0, -14, -18), 8, 1)
    pot(k, (-2, 14, -18), 8, 3)
    for y in (-30, -10, 10, 30):
        for x in (-20, 20):
            k.box((3, 3, 32), (x, y, -4), c=0.6, mat=BRASS)
        for s in (-1, 1):
            k.sweep([(s * 20, y, 12), (0, y, 32)], 1.8, 6, mat=BRASS)
    for x, z in ((-20, 12), (20, 12), (0, 32), (20, -19), (-20, -19)):
        k.sweep([(x, -31, z), (x, 31, z)], 2.0, 6, mat=BRASS)
    for s in (-1, 1):
        k.put([(s * 19, -29, 13), (s * 19, 29, 13), (s * 1.6, 29, 31), (s * 1.6, -29, 31)], [(0, 1, 2, 3)], mat="IcPane", open_=True)
    k.put([(-20, -30, -18), (-20, 30, -18), (-20, 30, 12), (-20, -30, 12)], [(0, 1, 2, 3)], mat="IcPane", open_=True, sh=0.7)
    pot(k, (28, 29, -20), 6, 0)
    k.ball(7, (0, 0, 24), 10, 7, mat=AMBER)


@PLACE("Garden3", "a small tree with a lamp in it stands on the raft", 28, 18)
def f(k):
    raft(k)
    k.lathe([(17, -20), (20, -8), (21, -4), (17, -4), (0, -6)], 24, mat=WOOD)
    k.sweep(curve([(0, 0, -8), (2, 5, 8), (0, -2, 22), (0, 2, 34)], 14), [5.4, 4.4, 3.8, 2.8], 10, mat=WOOD)
    k.sweep(curve([(1, 3, 12), (8, 16, 19), (12, 25, 20)], 10), [3.4, 2.6, 1.8], 8, mat=WOOD)
    for x, y, z, r in ((0, 0, 44, 30), (-4, -17, 36, 24), (2, 17, 37, 24), (-10, 5, 32, 24), (8, -7, 35, 20)):
        k.ball((r, r, r * 0.8), (x, y, z), 14, 9, mat="IcLeaf", sh=1.35, bump=lambda d: 1 + 0.12 * kc.wob(d, 0.3, 3))
    placed(k, T(13, 25, 4) @ SC(0.62), lamp)
    pot(k, (20, -25, -20), 6.4, 1)
    pot(k, (22, 27, -20), 6.0, 3)


def kennel(k, at=(0, 0), s=1.0):
    b = k.mark()
    k.box((34, 36, 26), (0, 0, 13), c=1, mat=WOOD)
    k.plate([(-9, 0), (9, 0), (9, 13), (6, 19), (0, 21), (-6, 19), (-9, 13)], 3, M=T(17.4, 0, 0.6) @ FACE, c=0.4, mat="IcInk")
    k.sweep([(18.6, -9.6, 0), (18.6, -9.6, 13), (18.6, -6, 19.6), (18.6, 0, 22), (18.6, 6, 19.6), (18.6, 9.6, 13), (18.6, 9.6, 0)], 1.6, 7, mat=BRASS)
    k.put([(17, -18, 25), (17, 18, 25), (17, 0, 43), (-17, -18, 25), (-17, 18, 25), (-17, 0, 43)], [(0, 1, 2), (4, 3, 5), (0, 2, 5, 3), (1, 4, 5, 2), (0, 3, 4, 1)], mat=WOOD, ang=10)
    k.repeat(b, [T(at[0], at[1], -20) @ SC(s)], keep=False)
    c = k.mark()
    shedroof(k, 42, 48, 23, 22)
    k.repeat(c, [T(at[0], at[1], -20) @ SC(s) @ RZ(90)], keep=False)


@PLACE("Kennel1", "a hut for animals with straw and a gate", 26, 20)
def f(k):
    raft(k, 78, 66)
    kennel(k, (-10, -12), 1.12)
    for i in range(26):
        a, r = 47 * i, 5 + (i * 7 % 12)
        p = polar(r, a)
        k.sweep([(23 + p[0] * 0.7, -10 + p[1], -18.6 + 0.12 * i), (23 + p[0] * 0.7 + 7 * math.cos(i), -10 + p[1] + 7 * math.sin(i), -17 + 0.12 * i)], 0.9, 5, mat="IcThatch")
    for y in (14, 24, 34):
        k.box((3, 5, 22), (26, y, -9), c=0.8, mat=WOOD)
    for z in (-14, -5):
        k.box((3, 26, 3.4), (28, 24, z), c=0.6, mat=WOOD)


@PLACE("Kennel2", "the hut with a fenced run and a hound looking out", 26, 22)
def f(k):
    raft(k, 86, 72)
    kennel(k, (-18, -16), 1.05)
    k.box((36, 40, 2.4), (10, 18, -18.6), c=0.4, mat="IcThatch")
    for t in range(6):
        k.box((3, 4.4, 19), (32, -4 + 8.6 * t, -10), c=0.8, mat=WOOD)
        if t < 5:
            k.box((4.4, 3, 19), (-6 + 8.6 * t, 40, -10), c=0.8, mat=WOOD)
    for z in (-14, -6):
        k.box((3, 48, 3), (33.6, 18, z), c=0.6, mat=WOOD)
        k.box((42, 3, 3), (12, 41, z), c=0.6, mat=WOOD)
    b = k.mark()
    hound(k)
    for j in range(b[1], len(k.fs)):
        k.fs[j] = tuple(1.8 * x for x in k.fs[j])
    k.repeat(b, [T(18, 16, 10) @ RZ(26) @ SC(0.80)], keep=False)


@PLACE("Kennel3", "the hut with a roost on a pole, a gull on it", 26, 16)
def f(k):
    raft(k, 82, 70)
    kennel(k, (0, -16), 1.1)
    k.sweep([(-4, 26, -20), (-4, 26, 38)], [3.6, 2.8], 9, mat=WOOD)
    k.box((24, 26, 3), (-4, 26, 14), c=0.8, mat=WOOD)
    k.sweep([(-4, 10, 38), (-4, 44, 38)], 2.4, 8, mat=WOOD)
    k.box((15, 17, 14), (-4, 26, 22), c=1, mat=WOOD, sh=1.15)
    k.lathe([(5, 0), (5, 1), (0, 1)], 16, M=T(4, 26, 22) @ RY(90), mat="IcInk")
    b = k.mark()
    k.ball((15, 27, 15), (0, -3, 9), 14, 9, mat="IcWhite", bump=lambda d: 1 + 0.12 * d.y)
    k.ball((11, 12, 11), (0, 9, 19), 12, 8, mat="IcWhite")
    k.sweep([(0, 13, 19), (0, 23, 17)], [2.4, 0.5], 7, mat=EMBER)
    k.ball(2.4, (5, 11, 20.4), 7, 5, mat=NIGHT)
    k.ball((10, 24, 8), (5, -6, 10), 12, 8, mat="IcFoe")
    for y in (-3, 3):
        k.sweep([(2, y, 3), (2, y, -2)], 1.0, 6, mat=EMBER)
    k.repeat(b, [T(-4, 26, 41)], keep=False)


def boat(k, M, l=60, mat=WOOD):
    b = k.mark()
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: (s * (13 * math.sin(math.pi * (0.10 + 0.80 * u)) ** 0.8) * (0.42 + 0.58 * v), (u - 0.5) * l * (0.84 + 0.16 * v), -13 + 15 * v + 9 * abs(2 * u - 1) ** 3), 16, 6, t=2.0, mat=mat)
        k.sweep([(s * 13.6 * math.sin(math.pi * (0.10 + 0.80 * u)) ** 0.8, (u - 0.5) * l, 3 + 9 * abs(2 * u - 1) ** 3) for u in [i / 16 for i in range(17)]], 1.5, 7, mat=BRASS)
    k.ball((18, l * 0.8, 9), (0, 0, -9), 14, 8, mat=mat, sh=0.8)
    for y in (-0.2, 0.18):
        k.box((23, 6, 2.4), (0, l * y, 0), c=0.6, mat=mat)
    k.repeat(b, [M], keep=False)


def pier(k):
    for i in range(8):
        k.box((30, 9.4, 4), (-14, -36 + 10.2 * i, -8), c=0.9, mat=WOOD, sh=0.88 + 0.06 * (i % 3))
    for x in (-27, -1):
        for y in (-34, 0, 34):
            k.sweep([(x, y, -36), (x, y, -2)], 3.4, 9, mat=WOOD)
    for i, (x, w, sh) in enumerate(((12, 44, 0.95), (32, 46, 0.75))):
        k.sweep(curve([(x, w * t, -30 - 5 * i + (3 if j % 2 else -2)) for j, t in enumerate((-1, -0.66, -0.33, 0, 0.33, 0.66, 1))], 37), [1.6, 5, 5, 5, 1.6], 9, mat=BRINE, sh=sh)


@PLACE("Dock1", "a pier with a second boat at it", 24, 22)
def f(k):
    pier(k)
    boat(k, T(20, -2, -14) @ RZ(-6), 64)
    k.lathe([(4, -6), (4, 4), (6, 6), (6, 9), (0, 10)], 14, (-4, 30, 0), mat=IRON)
    k.sweep(curve([(-2, 29, 2), (8, 28, -4), (18, 26, -6)], 9), 1.2, 6, mat=CORD)
    k.sweep([(24, -20, -10), (14, 14, 10)], 1.6, 7, mat=WOOD)


@PLACE("Dock2", "the pier with a crane that lifts a diving bell", 20, 14)
def f(k):
    pier(k)
    k.box((18, 18, 9), (-16, -24, -2), c=1.4, mat=IRON)
    k.sweep([(-16, -24, 0), (-14, -22, 46)], [4.4, 3.6], 9, mat=WOOD)
    k.sweep([(-14, -23, 40), (8, 24, 50)], [4.0, 2.8], 9, mat=WOOD)
    k.sweep([(-15, -23, 16), (-3, 0, 43)], 2.4, 8, mat=IRON)
    k.lathe([(7, -3), (7, 3), (0, 4)], 18, M=T(-8, -24, 14) @ RY(90), mat=BRASS)
    links(k, [(8, 23, 47 - 5 * i) for i in range(5)], IRON, 3.0)
    placed(k, T(8, 23, 8) @ SC(0.78), bell, BRASS, False)
    k.lathe([(5.4, 0), (4, 2), (0, 3)], 16, M=T(20, 23, 6) @ RY(90), mat=AMBER)
    boat(k, T(26, -12, -20) @ RZ(-6), 50)


@PLACE("Dock3", "the pier with a tall mast and a great light on it", 20, 12)
def f(k):
    pier(k)
    k.sweep([(-16, 0, -10), (-16, 0, 50)], [4.6, 3.0], 9, mat=WOOD)
    for s in (-1, 1):
        k.sweep([(-16, s * 1, 42), (-14, s * 32, -6)], 1.0, 6, mat=CORD)
    k.sweep([(-15, -21, 26), (-15, 21, 26)], [1.8, 2.6, 1.8], 8, mat=WOOD)
    for i, y in enumerate((-15, -5, 5, 15)):
        k.put([(-13, y - 4.4, 25), (-13, y + 4.4, 25), (-12, y, 13)], [(0, 1, 2), (2, 1, 0)], mat="IcHat" if i % 2 else PALE, open_=True)
    star(k, 28, 9, 8, T(-22, 0, 60), AMBER, 8)
    placed(k, T(-12, 0, 59) @ SC(0.88), lamp)
    boat(k, T(22, 0, -14) @ RZ(-6), 58)


def hut(k, w=66, h=34, z=-22):
    k.box((44, w, h), (-6, 0, z + h / 2), c=1.2, mat=ROCK)
    k.box((8, w - 16, h - 9), (14, 0, z + h / 2 - 1), c=0.6, mat="IcInk")
    for y in (-w / 2 + 4, w / 2 - 4):
        k.lathe([(5.4, 0), (5.4, 3), (3.8, 5), (3.4, h - 6), (5.6, h - 3), (5.6, h), (0, h)], 16, (19, y, z), mat=PALE)
    k.box((60, w + 10, 5), (0, 0, z - 2.5), c=1, mat=ROCK)


def leaf(k, M):
    b = k.mark()
    k.box((2, 13, 17), (0, 0, 0), c=0.4, mat=BRASS)
    k.box((2.4, 10.4, 14.4), (0.6, 0, 0), c=0.2, mat=PALE)
    for i in range(3):
        k.box((1, 7 - 2 * (i % 2), 1.4), (2.2, 0, 4 - 4 * i), c=0, mat="IcInk")
    k.repeat(b, [M], keep=False)


@PLACE("Museum1", "an open hut under a roof of boards, pages on its wall", 22, 16)
def f(k):
    hut(k)
    c = k.mark()
    shedroof(k, 60, 78, 12, 21, WOOD)
    k.repeat(c, [RZ(90)], keep=False)
    k.put([(18, -34, 12), (18, 34, 12), (18, 0, 31)], [(0, 1, 2)], mat=WOOD, open_=True, sh=0.7)
    for y in (-15, 0, 15):
        placed(k, T(21, y, -4) @ RX(3 * (y / 15)) @ SC(1, 1.12, 1.3), leaf, WHOLE)
    k.ball(8, (20, 0, 18), 10, 7, mat=AMBER)


@PLACE("Museum2", "the hut under slates, three glass cases with tokens of bosses before it", 22, 16)
def f(k):
    hut(k)
    k.box((26, 88, 5), (40, 0, -28), c=1.2, mat=ROCK)
    c = k.mark()
    shedroof(k, 60, 78, 12, 21)
    k.repeat(c, [RZ(90)], keep=False)
    k.put([(18, -34, 12), (18, 34, 12), (18, 0, 31)], [(0, 1, 2)], mat=ROCK, open_=True)
    k.ball(8, (20, 0, 18), 10, 7, mat=AMBER)
    for y, mat in ((-29, "IcWhite"), (0, AMBER), (29, VOLT)):
        k.box((20, 21, 10), (42, y, -21), c=1.4, mat=WOOD)
        for a in (-1, 1):
            for b in (-1, 1):
                k.box((2.4, 2.4, 24), (42 + a * 8.6, y + b * 9, -4), c=0, mat=BRASS)
        k.lathe([(12.6, 0), (12.6, 2.4), (4, 7), (0, 8.4)], 4, M=T(42, y, 7.4) @ RZ(45), mat=BRASS, ang=20)
        k.ball(16, (42, y, -6), 16, 10, mat=mat)


@PLACE("Museum3", "the hut with a dome and a great lit window", 22, 14)
def f(k):
    hut(k, 70, 32)
    k.box((52, 76, 5), (0, 0, 12), c=1.2, mat=PALE)
    k.lathe([(27, 14), (28, 16), (28, 21), (26, 22), (25, 30), (20, 42), (11, 50), (0, 53)], 32, (-2, 0, 0), mat="IcHat")
    for i in range(10):
        a = 36 * i
        k.sweep([(p[0] - 2, p[1], z) for p, z in ((polar(26, a), 22), (polar(25.4, a), 30), (polar(20.4, a), 42), (polar(11, a), 50.4), (polar(0.1, a), 53.4))], 1.2, 6, mat=BRASS)
    star(k, 11, 4.6, 8, T(-2, 0, 64), AMBER, 7)
    k.sweep([(-2, 0, 52), (-2, 0, 60)], 1.6, 7, mat=BRASS)
    placed(k, T(26, 0, -6) @ SC(0.62), lamp)
    for y in (-17, 17):
        leaf(k, T(19.4, y, -4))


# ---------------------------------------------------------------- Elite traits: plain signs on iron

SIGN = "IcWhite"


@TRAIT("Homebound", "a house inside a ring: strong while it stays by its home, lure it out", 0, 4)
def f(k):
    lozenge(k)
    halo(k, 28, 2.6, 5, at=(3, 0, 0), mat=AMBER)
    flat(k, [(0, 19), (-18, 3), (-12, 3), (-12, -14), (12, -14), (12, 3), (18, 3)], 7, at=(3, 0, 0), c=1, mat=SIGN)
    k.box((6, 8, 12), (6, 0, -8), c=0.4, mat="IcInk")


@TRAIT("Hollowbacked", "a thick shell, open behind with a soft heart in it: strike from behind", 0, 4)
def f(k):
    lozenge(k)
    flat(k, arc_band(16, 26, 82, 278, 26), 7, at=(3, 4, 0), c=1, mat=SIGN)
    k.ball(15, (5, 3, 0), 12, 8, mat=EMBER)
    arrow(k, (34, 0), (15, 0), FORCE, 3.6, 13, 9)


@TRAIT("Moonlit", "a crescent moon with rays: only hurt while the light is on it", 0, 4)
def f(k):
    lozenge(k)
    crescent(k, 25, 55, 305, 15, SIGN, at=(4, 1, 0), thick=7)
    for a in (-32, 0, 32):
        k.sweep([(4, 8 + 6 * math.cos(math.radians(a)), 14 * math.sin(math.radians(a))), (4, 11 + 17 * math.cos(math.radians(a)), 30 * math.sin(math.radians(a)) * 0.8)], [2.8, 1.8], 7, mat=FORCE)


@TRAIT("Snaring", "a ring with teeth turned inward: closes snares round your feet", 0, 4)
def f(k):
    lozenge(k)
    halo(k, 26, 4.2, 6, at=(3, 0, 0), mat=SIGN)
    for i in range(8):
        flat(k, [(24, -6), (11, 0), (24, 6)], 6, at=(3, 0, 0), c=0.8, M=RX(45 * i), mat=SIGN)
    k.ball(8, (4, 0, 0), 10, 7, mat=EMBER)


@TRAIT("Resounding", "a burst and its paler double beside it: each blow lands a second time", 0, 4)
def f(k):
    lozenge(k)
    star(k, 21, 8.5, 8, M=T(1, 14, 10), mat=SIGN, thick=5, sh=0.5)
    star(k, 27, 10.5, 8, M=T(7, -7, -6), mat=SIGN, thick=8)


@TRAIT("Mourning", "a skull under three flames: harder with each companion that falls", 0, 4)
def f(k):
    lozenge(k)
    placed(k, T(4, 0, -9) @ SC(0.74), skull, WHOLE, SIGN)
    for y, z in ((-17, 11), (0, 18), (17, 11)):
        placed(k, T(6, y, z) @ SC(0.32), flame, WHOLE, VOLT, 1.0, False)


@TRAIT("Changeling", "two dots with arrows round them: changes places with another", 0, 4)
def f(k):
    lozenge(k)
    arcarrow(k, 24, 160, 40, SIGN, 5)
    arcarrow(k, 24, 340, 220, SIGN, 5)
    k.ball(14, (4, -9, 0), 12, 8, mat=BRINE)
    k.ball(14, (4, 9, 0), 12, 8, mat=EMBER)


@TRAIT("Ringed", "a body with six stones on a ring round it", 0, 4)
def f(k):
    lozenge(k)
    halo(k, 24, 1.6, 4, at=(3, 0, 0), mat=STEEL)
    k.ball(17, (4, 0, 0), 14, 9, mat=EMBER)
    for i in range(6):
        q = polar(24, 60 * i + 30)
        flat(k, [(q[0] + r * math.cos(t), q[1] + r * math.sin(t)) for t, r in ((0.2, 7), (1.3, 6), (2.5, 7.4), (3.7, 6), (5.0, 7))], 8, at=(4, 0, 0), c=1.6, mat=SIGN)


# ---------------------------------------------------------------- Goals of the field book

def goal(who, name, text):
    def keep(fn):
        def whole(k):
            badge(k, who)
            fn(k)
        icon("Goal_" + name, text, 0, 4)(whole)
        return fn
    return keep


def crowned(k, M, mat=BONE):
    b = k.mark()
    skull(k, WHOLE, mat)
    pts = [(-13, 0)]
    for i in range(5):
        pts += [(-13 + 6.5 * i, 14), (-9.75 + 6.5 * i, 6)]
    flat(k, [(-14, 0), (-16, 16), (-8, 7), (0, 19), (8, 7), (16, 16), (14, 0)], 7, at=(6, 0, 17), c=1, mat=BRASS)
    for y, z in ((-16, 33), (0, 36), (16, 33)):
        k.ball(5, (7, y, z), 8, 6, mat=AMBER)
    k.repeat(b, [M], keep=False)


@goal("All", "CleanFall", "a crowned skull and an unbroken heart")
def f(k):
    crowned(k, T(6, -6, 2) @ SC(1.05))
    heart(k, 1.0, AMBER, T(24, 17, -17), 10)


@goal("All", "HundredReactions", "flame and drop meet in a flash of lightning")
def f(k):
    placed(k, T(6, -16, -2) @ SC(0.86), flame)
    drop(k, T(6, 17, -3) @ SC(0.92), BRINE)
    flat(k, [(4, 31), (-10, 1), (-1, 1), (-6, -29), (11, 5), (2, 5), (12, 31)], 7, at=(18, 0, 0), c=1, mat=VOLT)


@goal("All", "LeadersFirst", "the foe with the banner, struck first")
def f(k):
    placed(k, T(2, -3, -30) @ SC(1.05), foe)
    k.sweep([(-1, 20, -30), (-1, 20, 34)], 2.0, 8, mat=WOOD)
    flat(k, [(20, 33), (-4, 30), (3, 24), (-4, 18), (20, 15)], 4, at=(-1, 0, 0), c=0.8, mat=EMBER)
    bolt(k, across(-40, (22, -9, 6), 0.8) @ SC(1, 1.9, 1.9), FORCE, WOOD, 24)


@goal("All", "AllRoads", "four roads out of one crossing")
def f(k):
    for a, mat in ((90, AMBER), (0, FORCE), (180, EMBER), (270, BRINE)):
        k.box((5, 9, 25), M=RX(a - 90) @ T(4, 0, 21), c=1, mat=PALE)
        flat(k, [(0, 13), (-11, 0), (11, 0)], 7, c=1, M=RX(a - 90) @ T(5, 0, 27), mat=mat)
    k.lathe([(13, 0), (13, 4), (9, 7), (0, 7)], 24, M=T(3, 0, 0) @ RY(90), mat=BRASS)
    star(k, 9, 3.4, 4, T(12, 0, 0), "IcWhite", 5)


@goal("All", "TrueFriend", "two figures side by side under one heart")
def f(k):
    placed(k, T(4, -12, -31) @ SC(0.86), hero)
    placed(k, T(4, 13, -14) @ SC(0.72), hound)
    heart(k, 0.92, AMBER, T(10, 2, 24), 9)


@goal("All", "BothHands", "two open hands, a light over each")
def f(k):
    for s in (-1, 1):
        b = k.mark()
        ki.glove(k, RZ(180), "IcHide", "IcHat")
        k.repeat(b, [T(4, s * 16, -13) @ RX(-s * 14) @ SC(0.80, s * 0.80, 0.80)], keep=False)
    k.ball(15, (10, -20, 23), 12, 8, mat=EMBER)
    k.ball(15, (10, 20, 23), 12, 8, mat=FORCE)


def digit(k, what, at, s=1.0, mat=AMBER):
    lines = {"5": [(9, 15), (-7, 15), (-8, 2), (2, 4), (9, -3), (7, -12), (-1, -16), (-9, -12)], "0": [(9 * math.cos(a), 16 * math.sin(a)) for a in [math.tau * i / 18 for i in range(19)]]}[what]
    pts = [(at[0], at[1] + s * y, at[2] + s * z) for y, z in lines]
    k.sweep(pts, 3.6 * s, 9, mat=mat, ang=40)


@goal("All", "FloorFifty", "steps going down past the number 50")
def f(k):
    digit(k, "5", (8, -13, 10), 1.0)
    digit(k, "0", (8, 13, 10), 1.0)
    for i in range(4):
        k.box((8, 14, 6), (4, -21 + 14 * i, -14 - 6 * i), c=1, mat=PALE)


@goal("All", "DrownedStretch", "a gate under water")
def f(k):
    k.sweep([(4, 17 * math.cos(math.radians(a)), 6 + 21 * math.sin(math.radians(a))) for a in range(0, 181, 12)], 4.6, 10, mat=PALE)
    for s in (-1, 1):
        k.box((9, 9, 34), (4, s * 17, -10), c=1.4, mat=PALE)
    k.ball(12, (5, 0, 2), 12, 8, mat=AMBER)
    for i, z in enumerate((-8, -18, -28)):
        w = 34 - 5 * i
        k.sweep(curve([(14 + 2 * i, w * t, z + (3 if j % 2 else -2)) for j, t in enumerate((-1, -0.66, -0.33, 0, 0.33, 0.66, 1))], 31), [1.6, 4.4, 4.4, 4.4, 1.6], 8, mat=BRINE, sh=1 - 0.15 * i)


@goal("Wizard", "SixInOneBurst", "six foes round one burst")
def f(k):
    star(k, 24, 9, 12, T(10, 0, 0), EMBER, 12)
    k.ball(13, (15, 0, 0), 12, 8, mat=AMBER)
    for i in range(6):
        p = polar(29, 60 * i + 30)
        placed(k, T(4, p[0], p[1] - 9) @ SC(0.42), foe)


@goal("Wizard", "DryLanding", "a corked flask that nobody opened")
def f(k):
    b = k.mark()
    k.lathe([(0, -26), (14, -26), (17, -22), (17, -6), (12, 4), (6, 9), (6, 20), (7.6, 21), (7.6, 24), (0, 24)], 24, mat="IcPane")
    k.lathe([(5, 23), (6, 32), (0, 33)], 14, mat="IcThatch")
    k.lathe([(17.6, -20), (17.6, -10), (17, -9), (17, -21)], 24, mat=PALE)
    k.sweep(curve([(7, -7, 18), (9, 0, 13), (7, 7, 18)], 8), 1.6, 7, mat=BRASS)
    k.repeat(b, [T(4, 0, -3) @ SC(0.95)], keep=False)
    k.lathe([(7, 0), (6, 3), (0, 4)], 16, M=T(19, 0, -17) @ RY(90), mat="IcWax")
    for s in (-1, 1):
        flat(k, [(s * 23, -20), (s * 27, 8), (s * 34, 4)], 4, at=(3, 0, 0), c=0.6, mat=AMBER)


@goal("Wizard", "ThreeInOneSecond", "a dial with three lights in one short slice")
def f(k):
    halo(k, 32, 4.4, 6, at=(3, 0, 0), mat=PALE)
    for i in range(12):
        k.box((4, 2.4, 5), M=RX(30 * i) @ T(4, 0, 24), c=0, mat=PALE)
    flat(k, [(0, 0)] + [polar(26, a)[:2] for a in range(90, 29, -10)], 3, at=(4, 0, 0), c=0.2, mat=FORCE)
    for a, m in ((84, EMBER), (60, BRINE), (36, VOLT)):
        p = polar(23, a)
        k.ball(13, (12, p[0], p[1]), 12, 8, mat=m)
    k.sweep([(9, 0, 0), (9, 0, 20)], [2.6, 1.0], 7, mat=BRASS)
    k.ball(8, (9, 0, 0), 10, 7, mat=BRASS)


@goal("Wizard", "BrightestStar", "a blazing star over a crowned head")
def f(k):
    crowned(k, T(6, 0, -20) @ SC(0.72))
    star(k, 24, 8, 8, T(14, 0, 17), AMBER, 14)
    k.ball(12, (20, 0, 17), 12, 8, mat="IcWhite")


@goal("Bellwarden", "SixIntoOneWall", "foes heaped against a wall")
def f(k):
    for r in range(4):
        for c in range(2):
            k.stone((9, 11, 13), (3, 19 + 12 * c - (6 if r % 2 else 0), -21 + 14 * r), r=1.6, rough=0.5, grid=7, mat=ROCK)
    for y, z, a in ((2, -28, -14), (-2, -12, -50), (4, 6, -76), (-14, -30, -30), (-14, -6, -66), (-6, 20, -100)):
        placed(k, T(10, y, z) @ RX(a) @ SC(0.50), foe)
    arrow(k, (-36, -4), (-20, -4), FORCE, 3.6, 12, 8)


@goal("Bellwarden", "HeldPlace", "the hero stands in a ring, a sand glass beside him")
def f(k):
    placed(k, T(6, -9, -22) @ SC(0.92), hero)
    b = k.mark()
    k.lathe([(10, -20), (10, -17), (0, -17)], 16, mat=BRASS)
    k.lathe([(10, 17), (10, 20), (0, 20)], 16, mat=BRASS)
    k.lathe([(8, -17), (8, -10), (1.8, 0), (8, 10), (8, 17), (0, 17)], 18, mat="IcPane")
    k.lathe([(8.4, -17), (8.4, -12), (0, -7)], 18, mat=AMBER)
    k.repeat(b, [T(8, 20, 2) @ SC(0.9)], keep=False)
    flat(k, arc_band(30, 34, 200, 340, 18), 4, at=(4, 0, 2), c=0.6, mat=EMBER)


@goal("Bellwarden", "ThirtyBlows", "a shield full of broken points")
def f(k):
    placed(k, T(4, 0, 0) @ SC(0.70), m2.BrassGuard)
    for i, (y, z, a) in enumerate(((-14, 12, 150), (12, 15, 60), (17, -8, -20), (-10, -15, 220), (3, -3, 100))):
        k.sweep([(14, y, z), (20, y + 15 * math.cos(math.radians(a)), z + 15 * math.sin(math.radians(a)))], 1.8, 7, mat=WOOD)
        k.lathe([(4, 0), (3, 2), (0, 2.4)], 10, M=T(14, y, z) @ RY(90), mat=SILVER)


@goal("Bellwarden", "TwelveTolls", "a bell inside a dial of twelve strokes")
def f(k):
    placed(k, T(6, 0, -1) @ SC(0.80), bell)
    for i in range(12):
        k.box((5, 4.4, 9), M=RX(30 * i) @ T(4, 0, 32), c=1, mat=AMBER)


@goal("Harrier", "EightInOneLine", "one barb through a whole row of foes")
def f(k):
    for i in range(4):
        placed(k, T(2, -21 + 14 * i, -22 + 7 * i) @ SC(0.66), foe)
    bolt(k, across(26, (18, 1, 4)) @ SC(1.05, 2.0, 2.0), FORCE, WOOD, 32)


@goal("Harrier", "FarFight", "the archer in the middle of an empty ring, foes outside")
def f(k):
    halo(k, 25, 3, 4, at=(3, 0, 0), mat=FORCE)
    placed(k, T(6, 0, -17) @ SC(0.68), hero)
    for a in (30, 90 + 60, 270):
        p = polar(33, a)
        placed(k, T(8, p[0], p[1] - 7) @ SC(0.38), foe)
    bolt(k, across(30, (18, 9, 8), 0.5) @ SC(1, 2, 2), FORCE, WOOD, 12)


@goal("Harrier", "TwoOnOneWall", "two foes nailed to one wall")
def f(k):
    for r in range(4):
        for c in range(4):
            k.stone((8, 16, 13), (1, -25 + 17 * c + (4 if r % 2 else -4), -22 + 14 * r), r=1.6, rough=0.5, grid=7, mat=ROCK)
    for s in (-1, 1):
        placed(k, T(9, s * 14, -21) @ RX(s * 8) @ SC(0.72), foe)
        k.sweep([(18, s * 14, -3), (34, s * 22, 8)], 2.2, 8, mat=WOOD)
        k.torus(4, 1.4, M=T(35, s * 23, 9) @ RY(70), seg=14, sides=6, mat=BRASS)
        k.lathe([(5, 0), (4, 2), (0, 3)], 12, M=T(17, s * 14, -3) @ RY(90), mat=SILVER)


@goal("Harrier", "LoyalHound", "the hound before a small shield")
def f(k):
    pts = [(-24, 28), (0, 33), (24, 28), (24, 0), (16, -20), (0, -34), (-16, -20), (-24, 0)]
    flat(k, pts, 5, at=(2, 0, 0), c=1.6, mat=STEEL)
    b = k.mark()
    hound(k)
    for j in range(b[1], len(k.fs)):
        k.fs[j] = tuple(1.7 * x for x in k.fs[j])
    k.repeat(b, [T(10, -2, -2) @ SC(0.86)], keep=False)


@goal("Wickblade", "LongFlow", "a flame at the end of a long unbroken spiral")
def f(k):
    k.sweep([(5, *(polar(31 - 0.28 * i, 90 - 12 * i)[:2])) for i in range(76)], [1.0, 3.4, 3.8, 3.4], 8, mat=VOLT)
    placed(k, T(12, 0, -3) @ SC(0.62), flame)


@goal("Wickblade", "UnseenFloor", "a closed eye over stairs that lead down")
def f(k):
    lid = [polar(1, 180 + 180 * i / 20) for i in range(21)]
    k.sweep([(6, 30 * p[0], 23 + 13 * p[1]) for p in lid], [1.4, 5.0, 5.8, 5.0, 1.4], 10, mat=VOLT)
    for i in range(5):
        p = polar(1, 180 + 30 * (i + 1))
        k.sweep([(6, 30 * p[0], 23 + 13 * p[1]), (6, 39 * p[0], 23 + 25 * p[1])], [3.4, 0.6], 8, mat=VOLT)
    flat(k, [(-25, -34), (25, -34), (20, -10), (-20, -10)], 5, at=(1, 0, 0), c=1.2, mat=BRASS)
    flat(k, [(-20.4, -31), (20.4, -31), (16.6, -13), (-16.6, -13)], 5.4, at=(1.4, 0, 0), c=0.4, mat="IcInk")
    for i in range(4):                                       # steps, smaller and darker the deeper they lie
        k.box((7, 33 - 6.4 * i, 3.4), (2.6, 0, -28.6 + 4.7 * i), c=0.5, mat=AMBER, sh=1.0 - 0.21 * i)


@goal("Wickblade", "SixLastLights", "six small flames round a dark sun")
def f(k):
    star(k, 17, 8, 8, T(8, 0, 0), "PicRose", 8)
    k.ball(14, (11, 0, 0), 12, 8, mat=AMBER)
    for i in range(6):
        p = polar(29, 60 * i + 30)
        placed(k, T(6, p[0], p[1] - 1) @ SC(0.36), flame)


@goal("Wickblade", "AllEight", "eight knives in a ring")
def f(k):
    for i in range(8):
        placed(k, T(5, 0, 0) @ RX(45 * i) @ T(0, 0, 17) @ SC(0.52, 0.78, 0.52), knife, "IcWhite" if i % 2 else SILVER, EMBER, 38, 2)
    k.ball(13, (8, 0, 0), 14, 9, mat=AMBER)


@goal("Clockwright", "NineMachines", "nine cogs together")
def f(k):
    for i in range(8):
        p = polar(27, 45 * i)
        cog(k, 10.4, 9, at=(4, p[0], p[1]), mat=BRASS if i % 2 else SILVER, thick=5, turn=20 * (i % 2))
    cog(k, 16, 12, at=(6, 0, 0), mat=AMBER, thick=6)


@goal("Clockwright", "CleanHands", "folded hands behind a turret at work")
def f(k):
    placed(k, T(4, -5, -6) @ SC(0.74), m2.SpitterTurret)
    b = k.mark()
    ki.glove(k, RZ(180), "IcWhite", "IcWhite")
    k.repeat(b, [T(16, 19, -22) @ RX(10) @ SC(0.80)], keep=False)
    star(k, 6, 2, 4, T(18, 31, 2), AMBER, 4)


@goal("Clockwright", "MachineKill", "a crowned skull in a cog")
def f(k):
    cog(k, 37, 14, at=(1, 0, 0), mat=BRASS, thick=6, spokes=0)
    k.lathe([(27, 0), (27, 3), (0, 3)], 30, M=T(1, 0, 0) @ RY(90), mat="IcInk")
    crowned(k, T(10, 0, -5) @ SC(0.86))


@goal("Clockwright", "FiveTurns", "a key with five strokes round it")
def f(k):
    placed(k, T(8, 0, 1) @ SC(0.72), windkey)
    for i in range(5):
        a = 90 - 72 * i
        crescent(k, 35, a - 28, a + 28, 7, EMBER if i % 2 else AMBER, at=(5, 0, 0), thick=5)
