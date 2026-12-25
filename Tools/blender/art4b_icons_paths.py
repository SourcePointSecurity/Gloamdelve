"""The 80 paths: what each one does, in one picture. Used by art4b_icons.py."""
from art4b_icons_core import *  # noqa: F401,F403
from art4b_icons_core import icon, m2, ki, kc


def P(name, text, yaw=8, pitch=6, roll=0):
    return icon("Path_" + name, text, yaw, pitch, roll)


def seal(k, M, r=10.0):
    """A blot of wax with a star pressed into it, facing the viewer."""
    k.lathe([(0, -2), (r, -2), (r * 1.06, 0), (r * 0.94, 2.4), (r * 0.72, 3), (r * 0.66, 1.4), (0, 1.4)], 24, M=M @ RY(90), mat="IcWax", lobe=lambda a, t: 1 + 0.07 * math.sin(3 * a) + 0.05 * math.sin(7 * a + 1))
    star(k, r * 0.62, r * 0.27, 5, M @ T(2.4, 0, 0), AMBER, 4)


# ---------------------------------------------------------------- Wizard

@P("WaxSeals", "a foe with three glowing wax seals stuck to it, a dart on its way with the next")
def f(k):
    placed(k, T(-6, -4, -46) @ SC(1.95), foe)
    for y, z, r in ((-15, -4, 12), (7, -16, 13.5), (-11, -33, 11)):
        seal(k, T(19, y, z), r)
    mote(k, (12, 22, 22), (0, -1, -0.8), 6, 34)


@P("MothKeeping", "a great moth of light, four small ones round it", 6, 4)
def f(k):
    placed(k, T(0, 0, -4) @ SC(0.86), moth)
    for y, z, s, a in ((-38, 28, 0.27, 30), (36, 32, 0.30, -25), (-34, -32, 0.30, 140), (36, -30, 0.27, -145)):
        placed(k, T(4, y, z) @ RX(a) @ SC(s), moth)
    crescent(k, 47, 236, 304, 5, AMBER, at=(-4, 0, 6))


@P("HeldLight", "a beam from a brass lens that bends over to a foe and burns on it")
def f(k):
    placed(k, T(-6, 32, -48) @ SC(1.15), foe)
    path = curve([(2, -32, 24), (4, -8, 27), (8, 14, 14), (10, 29, -8)], 28)
    k.sweep(path, [4.0, 6.0, 8.0, 10.5], 14, mat=FORCE)
    k.sweep([p + Vector((7, 0, 0.6)) for p in path], [1.4, 2.4, 3.4, 4.6], 8, mat="IcWhite")
    clash(k, (20, 30, -12), 23, "IcWhite", 9)
    m = T(6, -34, 24) @ RY(90) @ RX(34)
    k.ring(23, 5, 8, M=m, seg=34, c=1.4, mat=BRASS)
    k.lathe([(0, -4), (18.4, 0), (0, 6)], 30, M=m, mat=FORCE)
    k.sweep([(4, -34, 1), (4, -34, -42)], [3.0, 3.4], 9, mat=IRON)
    k.lathe([(15, -48), (15, -45), (5, -41), (0, -41)], 20, (4, -34, 0), mat=BRASS)


@P("StandingGlass", "a lance of glass stands in the stone, cracks run out from it and pieces fly", 14, 14)
def f(k):
    slab(k, 40, 9, -30)
    k.lathe([(4, -34), (9.4, 6), (10.6, 18), (5, 38), (0, 56)], 6, mat=FORCE, ang=5, M=RX(-7) @ RZ(12))
    k.ring(13.6, 2.6, 4, M=RX(-7) @ T(0, 0, 4), seg=26, mat=BRASS)
    for a, l in ((20, 34), (75, 26), (140, 33), (205, 30), (262, 34), (320, 36)):
        p, q, r = polar(6, a, -29.4), polar(l * 0.55, a + 9, -29.2), polar(l, a - 4, -29.4)
        k.sweep([p, q, r], [2.6, 1.8, 0.3], 5, mat=AMBER, ang=20)
    for a, l, z in ((35, 40, -2), (120, 34, 14), (170, 44, -8), (240, 36, 18), (300, 42, 4), (350, 40, 22)):
        c = Vector((8, l * math.cos(math.radians(a)), z + 6))
        k.put([c + Vector(v) for v in ((0, 0, 8), (3, 3, 0), (0, -4, -1), (-3, 2, -1), (0, 1, -7))], [(0, 1, 2), (0, 2, 3), (0, 3, 1), (4, 2, 1), (4, 3, 2), (4, 1, 3)], M=T(*c) @ RX(a) @ T(*-c), mat=FORCE, ang=5)


@P("StandingWave", "a round wall of water, the hero safe inside it", 12, 24)
def f(k):
    waterwall(k, 40, 25, z=-20)
    pool(k, 38, -19, sh=0.28)
    placed(k, T(0, 0, -18) @ SC(1.28), hero)


@P("Breaker", "one tall wave runs to the right and takes two foes along")
def f(k):
    placed(k, T(-2, -8, 4) @ SC(1.12), wavecrest)
    placed(k, T(12, 14, -16) @ RX(-38) @ SC(0.66), foe)
    placed(k, T(10, 34, -34) @ RX(-72) @ SC(0.6), foe)


@P("TiedLine", "a taut line of lightning from the hero to a far foe, cutting through the one between", 6, 6)
def f(k):
    placed(k, T(4, -33, -48) @ RZ(26) @ SC(1.18), hero)
    placed(k, T(-10, 34, 0) @ RZ(-26) @ SC(1.0), foe)
    placed(k, T(-4, 1, -26) @ SC(0.92), foe)
    a, m, b = Vector((16, -27, -20)), Vector((16, 1, 3)), Vector((10, 29, 26))
    k.sweep([a, m, b], [2.8, 3.8, 2.8], 8, mat=VOLT)
    zig(k, a, m, VOLT, 2.0, 5, 6)
    zig(k, m, b, VOLT, 2.0, 5, 6)
    clash(k, tuple(m + Vector((4, 0, 0))), 17, "IcWhite", 8)


@P("Homeward", "lightning leaps out in a loop and comes back into an open hand")
def f(k):
    placed(k, T(0, -8, -32) @ RX(10) @ SC(0.98), hand)
    pts = []
    for i in range(15):
        a = lerp(-38, 222, i / 14)
        p = polar(29 + (4.4 if i % 2 else -4.4), a)
        pts.append((8, 2 + p[0] * 1.15, 16 + p[1]))
    k.sweep(pts, [2.4, 4.0, 4.2, 4.0], 7, mat=VOLT, ang=20)
    flat(k, [(-34, 2), (-15, -2), (-19, -18)], 8, at=(8, 0, 0), c=1, mat=VOLT)
    for a in (10, 88, 165):
        p = polar(29, a)
        k.ball(11, (10, 2 + p[0] * 1.15, 16 + p[1]), 12, 8, mat=BRASS)


@P("DeepWater", "a small deep hole of water, a foe sunk in it to the chest", 10, 32)
def f(k):
    k.ring(43, 9, 7, (0, 0, 0), seg=48, c=2.4, mat=ROCK)
    k.lathe([(36, 1), (30, -4), (20, -14), (12, -24), (0, -26)], 44, mat=BRINE, sh=lambda p: 0.16 + 0.75 * smooth01((p.z + 20) / 21), ang=80)
    placed(k, T(0, 0, -20) @ SC(1.35), foe)
    for i in range(3):
        a = 120 * i + 20
        pts = [polar(lerp(33, 15, t / 12), a + t * 9, lerp(-0.5, -13, (t / 12) ** 0.8)) for t in range(13)]
        k.sweep(pts, [0.6, 2.4, 2.2, 0.6], 8, mat=FORCE)
    k.ring(17.5, 2.4, 3, (0, 0, -10), seg=36, mat=FORCE)


@P("Shallows", "a boot running lightly over a wide thin sheet of water", 8, 20)
def f(k):
    pool(k, 50, -26, sh=0.42)
    ripples(k, ((50, 3.0, 1.0), (36, 2.6, 0.85), (22, 2.2, 0.8)), -24.6, at=(0, 4))
    b = k.mark()
    ki.boot(k, WHOLE, 40, "IcHide", IRON)
    k.torus(8.4, 1.6, (0, 0, 38), seg=16, sides=6, mat=BRASS)
    k.repeat(b, [T(0, -4, -20) @ RX(-14) @ RZ(90) @ SC(1.35)], keep=False)
    streaks(k, ((-18, 24, 26), (-20, 8, 32), (-20, -8, 26)), FORCE, 3.0)
    for s in (-1, 1):
        crescent(k, 17, 90 - s * 20, 90 - s * 100, 7, FORCE, at=(14, 8 + s * 10, -28), thick=5)


@P("StandingPane", "a small spell goes through a tall pane of glass and comes out great", 4, 8)
def f(k):
    b = k.mark()
    k.box((52, 2.4, 78), (0, 0, 0), c=0.6, mat="IcPane", sh=0.8)
    for s in (-1, 1):
        k.box((6, 7, 86), (s * 27, 0, 0), c=1.4, mat=BRASS)
        k.box((60, 7, 6), (0, 0, s * 41), c=1.4, mat=BRASS)
        k.ball(9, (s * 27, 0, 45), 10, 7, mat=BRASS)
    k.box((1.4, 3.2, 40), (8, 0, 8), M=RY(24), c=0, mat="IcWhite")
    k.repeat(b, [T(0, -6, 0) @ RZ(-34)], keep=False)
    mote(k, (24, -27, 2), (0, 1, 0), 4.4, 22, FORCE, "IcWhite")
    k.sweep([(4, 2, 2), (4, 20, 2), (4, 34, 2)], [2, 6, 11], 12, mat=FORCE)
    star(k, 22, 9, 8, T(8, 36, 2), "IcWhite", 16)


@P("BrittleWard", "a ward of glass that bursts, its pieces flying out round a hard light")
def f(k):
    for i in range(9):
        a = 40 * i + 6
        d = 7 + 5 * (i % 3)
        pts = [polar(12, 3), polar(34 - 5 * (i % 2), -15), polar(37, 4), polar(33, 18), polar(20, 21)]
        q = polar(d, a)
        flat(k, [(p[0], p[1]) for p in pts], 4, c=1.0, M=T(0, q[0], q[1]) @ RX(a) @ RZ(18 * (-1) ** i) @ RY(12 * (i % 3 - 1)), mat=FORCE, sh=0.72 + 0.14 * (i % 3))
    star(k, 24, 8, 9, T(12, 0, 0), AMBER, 18)
    k.ball(13, (14, 0, 0), 12, 8, mat="IcWhite")


@P("HungStar", "a heavy star hangs on a chain over its circle, ready to fall", 8, 20)
def f(k):
    star(k, 40, 20, 8, T(0, 0, 14), EMBER, 26, 90)
    k.ball(32, (6, 0, 14), 18, 11, mat=AMBER)
    links(k, [(0, 0, 50 + 10 * i) for i in range(4)], STEEL, 7.4)
    ripples(k, ((46, 6.0, 1.0), (27, 5.0, 0.8)), -44, EMBER)


@P("StarRain", "seven small stars falling one after another")
def f(k):
    for i, (y, z, r) in enumerate(((-30, 32, 9), (-4, 34, 8), (-22, 8, 11), (22, 24, 10), (4, 2, 13), (-12, -26, 12), (28, -16, 15))):
        d = Vector((0, 0.5, -1)).normalized()
        k.sweep([Vector((-2, y, z)) - d * r * 3.2, Vector((-2, y, z)) - d * r, Vector((-2, y, z))], [0.3, r * 0.34, r * 0.5], 9, mat=EMBER)
        star(k, r, r * 0.42, 5, T(2, y, z), AMBER, r * 0.8, 90 + 12 * i)


@P("BreathingOrbit", "moons on a close ring and on a wide one, arrows going in and out between them")
def f(k):
    k.ball(17, (0, 0, 0), 14, 9, mat=FORCE)
    halo(k, 17, 2.6, 3, mat=BRASS)
    halo(k, 46, 3.2, 4, mat=BRASS)
    for i in range(4):
        for r, s, o in ((44.5, 16, 0), (16, 9, 45)):
            p = polar(r, 90 * i + o)
            k.ball(s, (3, p[0], p[1]), 14, 9, mat=BRASS if r > 20 else STEEL)
        p, q = polar(21, 90 * i + 45), polar(42, 90 * i + 45)
        if i % 2:
            p, q = q, p
        arrow(k, p[:2], q[:2], BRINE if i % 2 else FORCE, 3.6, 13, 5)


@P("AppointedMoons", "two foes, each with a moon of its own circling it", 8, 14)
def f(k):
    for y, z, s, a, x in ((-20, -22, 1.42, -48, 0), (25, -34, 1.05, 200, 8)):
        b = k.mark()
        foe(k)
        m = T(0, 0, 21) @ RX(-14)
        k.torus(26, 1.7, M=m, seg=48, sides=6, mat=FORCE)
        k.ball(15, tuple(m @ Vector(polar(26, a + 30))), 14, 9, mat=BRASS)
        k.torus(7.9, 1.0, M=m @ T(*polar(26, a + 30)) @ RX(20), seg=20, sides=5, mat=IRON)
        k.repeat(b, [T(x, y, z) @ SC(s)], keep=False)


# ---------------------------------------------------------------- Bellwarden

@P("SlowIron", "the maul raised straight up, three rings of gathered weight round its head")
def f(k):
    placed(k, T(4, 0, -8) @ SC(1.0), clapper)
    for i, (r, w, s) in enumerate(((23, 6, 1.0), (33, 5.4, 0.8), (43, 4.6, 0.6))):
        for side in (-1, 1):
            crescent(k, r, 90 + side * 22, 90 + side * 112, w, FORCE if i else "IcWhite", at=(-4, 0, 30), sh=s)
    arrow(k, (-32, 22), (-32, -44), AMBER, 4.4, 17, 2)
    arrow(k, (32, 22), (32, -44), AMBER, 4.4, 17, 2)


@P("MarchingBlows", "an iron boot striding forward under a swinging maul")
def f(k):
    b = k.mark()
    ki.boot(k, WHOLE, 34, IRON, STEEL)
    k.torus(8.6, 1.8, (0, 0, 32), seg=16, sides=6, mat=BRASS)
    k.repeat(b, [T(4, 2, -46) @ RX(12) @ RZ(90) @ SC(1.15)], keep=False)
    placed(k, T(-4, 14, 12) @ RX(-62) @ SC(0.72), clapper)
    crescent(k, 46, 40, 118, 10, FORCE, at=(-10, 0, -6), thick=6)
    for i, y in enumerate((-20, -34, -48)):
        flat(k, [(y, -14), (y + 6, -14), (y + 17, -28), (y + 6, -42), (y, -42), (y + 10, -28)], 5, at=(-4, 0, 0), c=1, mat=FORCE, sh=1 - 0.2 * i)


@P("DroppedAnchor", "the anchor stands in the floor and holds a foe on a chain at either side", 6, 16)
def f(k):
    slab(k, 36, 7, -34)
    placed(k, T(2, 0, -6) @ SC(1.12), anchor)
    for s in (-1, 1):
        placed(k, T(4, s * 40, -34) @ RZ(-s * 20) @ SC(0.86), foe)
        links(k, curve([(10, s * 5, -24), (14, s * 20, -28), (12, s * 34, -18)], 7), BRASS, 3.2)
        k.torus(9.6, 2.0, (4, s * 40, -18), seg=18, sides=6, mat=BRASS)


@P("SwungAnchor", "the hero in the middle, an anchor flying round on its chain", 8, 12)
def f(k):
    placed(k, T(0, 0, -24) @ SC(0.98), hero)
    crescent(k, 48, 60, 330, 11, BRINE, at=(-6, 0, 0), thick=6, lean=2.2)
    links(k, [(6, lerp(4, 23, i / 5), lerp(4, 18, i / 5)) for i in range(6)], IRON, 3.2)
    placed(k, T(6, 34, 28) @ RX(128) @ SC(0.70), anchor)


@P("ReturningToll", "a bell; its ring of sound runs out, turns at the end and comes back")
def f(k):
    placed(k, T(0, -26, -4) @ RX(-12) @ SC(0.98), bell)
    for r, w, s in ((30, 5, 1.0), (43, 4.6, 0.8)):
        crescent(k, r, -28, 34, w, VOLT, at=(-3, -26, 0), sh=s)
    b = k.mark()
    path = curve([(4, 8, 22), (4, 28, 24), (4, 44, 14), (4, 46, -2), (4, 36, -14), (4, 20, -18)], 24)
    k.sweep(path, [1.2, 3.6, 4.2, 4.2, 4.2], 9, mat=FORCE)
    flat(k, [(21, -7), (3, -18), (21, -29)], 7, at=(4, 0, 0), c=1, mat=FORCE)


@P("StandingBell", "a great bell in a frame on the floor, struck by a small hammer", 14, 12)
def f(k):
    for s in (-1, 1):
        k.sweep([(-10, s * 33, -44), (0, s * 27, 34)], 4.0, 8, mat=WOOD)
        k.sweep([(12, s * 33, -44), (2, s * 27, 34)], 4.0, 8, mat=WOOD)
        k.box((34, 9, 6), (1, s * 33, -45), c=1.2, mat=IRON)
    k.box((10, 72, 9), (1, 0, 37), c=1.6, mat=WOOD)
    placed(k, T(1, 0, -2) @ SC(1.12), bell)
    placed(k, T(26, 32, 4) @ RX(58) @ SC(0.46), clapper)
    clash(k, (24, 16, -6), 14, "IcWhite", 8)
    ripples(k, ((45, 3, 1.0),), -47, VOLT)


@P("LongHaul", "a brass diver's helm pushes a heap of foes before it")
def f(k):
    b = k.mark()
    ki.DiversCowl(k)
    recolour(k, b, {"Cloth": IRON})
    k.repeat(b, [T(4, -10, 0) @ RX(-14) @ RZ(66) @ T(0, 0, -20) @ SC(1.0)], keep=False)
    for y, z, a, s in ((22, -30, -24, 0.86), (24, 0, -44, 0.80), (44, -30, -62, 0.76), (40, 10, -80, 0.62)):
        placed(k, T(-2, y, z) @ RX(a) @ SC(s), foe)
    streaks(k, ((-30, 16, 24), (-34, 2, 30), (-34, -12, 24)), FORCE, 3.2)


@P("ShortSteps", "three short arrows, each turning another way, the helm at the end")
def f(k):
    pts = [(-42, -34), (-12, -10), (-30, 12), (4, 34)]
    for i, (a, b) in enumerate(zip(pts, pts[1:])):
        a, b = Vector((0, *a)), Vector((0, *b))
        d = (b - a).normalized()
        arrow(k, tuple((a + d * 3).yz), tuple((b - d * 1).yz), FORCE, 5.0, 17, i * 2.0)
    b = k.mark()
    ki.DiversCowl(k)
    recolour(k, b, {"Cloth": IRON})
    k.repeat(b, [T(6, 24, 8) @ RX(-10) @ RZ(28) @ T(0, 0, -20) @ SC(0.92)], keep=False)


@P("RingingAnswer", "a blade breaks on the round shield, and rings spread from the place")
def f(k):
    b = k.mark()
    m2.BrassGuard(k)
    k.repeat(b, [T(-2, 12, -6) @ RZ(-26) @ SC(0.78)], keep=False)
    for r, w, s in ((21, 5, 1.0), (32, 5, 0.85), (43, 4.4, 0.65)):
        crescent(k, r, 96, 214, w, VOLT, at=(4, -12, 14), sh=s)
    placed(k, T(12, -26, 32) @ RX(-122) @ SC(0.74), knife, STEEL, None)
    clash(k, (22, -10, 13), 20, "IcWhite", 9)


@P("CallToArms", "all points turn toward the shield, and the shield glows")
def f(k):
    placed(k, SC(0.62), m2.BrassGuard)
    k.lathe([(9, 0), (6, 5), (0, 7)], 20, M=T(11, 0, 0) @ RY(90), mat=AMBER)
    for i in range(8):
        a = 45 * i + 22.5
        p, q = polar(50, a), polar(31, a)
        arrow(k, p[:2], q[:2], STEEL if i % 2 else AMBER, 3.6, 12, 4)


@P("RisingWater", "rings of water rise and widen round the maul", 8, 20)
def f(k):
    for i in range(5):
        r, z = 17 + 7.4 * i, -40 + 17 * i
        pts = [(r * (1 + 0.12 * t / 34) * math.cos(t / 34 * 5.6 + i), r * (1 + 0.12 * t / 34) * math.sin(t / 34 * 5.6 + i), z + 8 * t / 34) for t in range(35)]
        k.sweep(pts, [0.6, 4.4 + i * 0.5, 5.2 + i * 0.6, 3.4, 0.6], 9, mat=BRINE if i % 2 == 0 else FORCE, sh=1.0 - 0.05 * (4 - i))
    placed(k, T(0, 0, 0) @ RX(-10) @ SC(0.86), clapper)


@P("Skimming", "the hero skates to the right along a thread of water")
def f(k):
    placed(k, T(2, 6, 2) @ RX(-10) @ SC(1.12), runner)
    pts = curve([(0, -50, -30), (0, -26, -40), (0, 4, -39), (0, 30, -36), (0, 46, -22)], 24)
    k.sweep(pts, [1.0, 5.0, 7.0, 6.0, 1.0], 10, mat=BRINE)
    crescent(k, 21, 96, 186, 9, FORCE, at=(-4, -16, -30), thick=5)
    crescent(k, 14, 96, 190, 7, FORCE, at=(-4, -36, -28), thick=5, sh=0.8)
    streaks(k, ((-16, 22, 24), (-20, 8, 26)), FORCE, 2.4)


@P("ForTheLiving", "a slow bell with a warm heart for a tongue")
def f(k):
    placed(k, T(0, 0, 18) @ SC(1.12), bell, BRASS, False)
    placed(k, T(6, 0, -26) @ SC(1.0), heart, 1.12, "IcHoney")
    k.sweep([(0, 0, 6), (2, 0, -12)], 1.8, 7, mat=IRON)
    for s in (0, 180):
        crescent(k, 46, s - 40, s + 40, 6, "IcHoney", at=(-4, 0, 0))


@P("ForTheDead", "a dark bell with a skull for a tongue, tolling")
def f(k):
    placed(k, T(0, 0, 20) @ SC(1.12), bell, IRON, False)
    placed(k, T(9, 0, -24) @ SC(1.35), skull, WHOLE, BONE, VOLT)
    for s in (0, 180):
        crescent(k, 48, s - 40, s + 40, 7, VOLT, at=(-4, 0, 0))


@P("OpenSeam", "a crack stays open and burns, a foe stumbles over it", 12, 38)
def f(k):
    crack = [(-2, -46), (7, -32), (-6, -18), (5, -4), (-4, 10), (6, 24), (0, 42)]
    left = [(x - 5 - 2.5 * (i % 2), y) for i, (x, y) in enumerate(crack)] + [(-24, 40), (-38, 26), (-36, 8), (-44, -12), (-36, -34), (-22, -47)]
    right = [(x + 5 + 2.5 * ((i + 1) % 2), y) for i, (x, y) in enumerate(crack)] + [(22, 41), (36, 25), (34, 4), (43, -14), (37, -36), (24, -46)]
    for pts, tilt in ((left, -7), (right, 7)):
        k.plate(pts, 9, M=RX(tilt) @ RZ(90), c=1.8, mat=ROCK)
    k.sweep([(-y, x, -2) for x, y in crack], [5, 9, 9, 9, 9, 8, 5], 6, mat=EMBER, ang=20)
    for x, y, s in ((40, -2, 0.62), (24, 5, 0.75), (-26, -3, 0.62), (-40, 2, 0.5)):
        placed(k, T(x, y, 18 * s) @ SC(s), flame, WHOLE)
    placed(k, T(-2, 12, 4) @ RX(34) @ RZ(-24) @ SC(1.12), foe)


@P("ClosingWalls", "two slabs of stone slam together on a foe", 10, 12)
def f(k):
    for s in (-1, 1):
        k.stone((26, 17, 74), r=3, rough=1.2, chip=1.4, grid=9, M=T(0, s * 29, 0) @ RX(-s * 7), mat=ROCK)
        flat(k, [(s * 50, 8), (s * 50, -8), (s * 41, -8), (s * 41, -16), (s * 28, 0), (s * 41, 16), (s * 41, 8)], 6, at=(18, 0, 0), c=1.2, mat=AMBER)
    placed(k, T(2, 0, -32) @ SC(0.82, 0.68, 1.2), foe)


# ---------------------------------------------------------------- Harrier

@P("LongDraw", "a bow drawn to the full, the head of the barb shining", 8, 6, 22)
def f(k):
    bough(k)
    placed(k, T(4, 2, 0) @ SC(1, 1.25, 1.25), bolt, across(0), FORCE, WOOD, 42)
    star(k, 17, 5, 4, T(10, 34, 0), "IcWhite", 8)


@P("RunningShots", "an archer at a run, three barbs flying off in quick order")
def f(k):
    placed(k, T(0, -10, -8) @ SC(1.12), runner)
    for z, y, s in ((36, 18, 0.62), (18, 28, 0.70), (2, 24, 0.62)):
        bolt(k, across(8, (6, y, z), s) @ SC(1.0, 1.7, 1.7), FORCE, WOOD, 18)
    streaks(k, ((-26, 14, 24), (-30, 2, 22), (-28, -12, 22)), FORCE, 2.8)


@P("AllRound", "eight barbs flying out in every direction")
def f(k):
    for i in range(8):
        bolt(k, RX(45 * i) @ RZ(90) @ T(26, 0, 0) @ SC(0.86, 1.65, 1.65), FORCE, WOOD, 16)
    halo(k, 13, 3, 5, at=(3, 0, 0), mat=BRASS)
    k.ball(14, (3, 0, 0), 12, 8, mat="IcHero")


@P("ThreadedVolley", "three barbs in one line, each biting deeper into the same foe", 6, 6)
def f(k):
    placed(k, T(-10, 27, 0) @ SC(1.42), foe)
    for s, size in ((-66, 0.95), (-29, 1.15), (12, 1.4)):       # up from the corner, so that the line is long
        p = polar(s, 40)
        bolt(k, across(40, (22, p[0] + 8, p[1] + 20)) @ SC(0.62 * size, 2.7 * size, 2.7 * size), FORCE, WOOD, 13)
    clash(k, (34, 28, 38), 19, "IcWhite", 8)


@P("Tripwire", "a wire between two snares, a foe falling over it", 8, 18)
def f(k):
    for s in (-1, 1):
        k.lathe([(15, -40), (15, -35), (11, -32), (0, -32)], 24, (0, s * 38, 0), mat=IRON)
        for i in range(8):
            k.sweep([polar(13, 45 * i, -35), polar(15, 45 * i, -24)], [2.4, 0.3], 5, M=T(0, s * 38, 0), mat=STEEL, ang=10)
        k.lathe([(4.4, -34), (4.4, -10), (7, -8), (0, -3)], 12, (0, s * 38, 0), mat=BRASS)
    k.sweep([(4, -38, -13), (4, 0, -15), (4, 38, -13)], 2.4, 8, mat=BRINE)
    clash(k, (10, -9, -14), 13, "IcWhite", 7)
    placed(k, T(3, -14, 4) @ RX(-52) @ SC(1.12), foe)


@P("ThrownNet", "a wide net comes down over a foe", 10, 8)
def f(k):
    placed(k, T(-2, 0, -44) @ SC(1.72), foe)
    net(k, 92, 84, 6, 8, M=T(10, 0, 4))


@P("Fetch", "the hound brings a foe in its jaws")
def f(k):
    placed(k, T(0, -14, 6) @ SC(1.12), hound)
    placed(k, T(9, 30, 4) @ RX(98) @ T(0, 0, -20) @ SC(0.86), foe)
    arcarrow(k, 34, -20, -118, BRINE, 4.4, at=(4, 6, -12), head=15)


@P("StayClose", "the hound's head on a shield: it stands before you")
def f(k):
    pts = [(-34, 38), (0, 46), (34, 38), (34, 0), (24, -26), (0, -46), (-24, -26), (-34, 0)]
    flat(k, pts, 9, at=(-9, 0, 0), c=2.4, mat=BRASS)
    flat(k, [(x * 0.84, y * 0.84) for x, y in pts], 5, at=(-5, 0, 0), c=1, mat="IcEnamel")
    placed(k, T(3, -3, 0) @ SC(0.92), hound)
    for a in (40, 140):
        crescent(k, 52, a - 24, a + 24, 6, FORCE, at=(-10, 0, -2))


@P("CarriedSmoke", "the hero half hidden in smoke that goes along with it")
def f(k):
    placed(k, T(2, 4, -44) @ SC(1.62), hero)
    cloud(k, ((-26, -28, 34, 0.9), (4, -32, 30, 1.05), (30, -26, 32, 0.95)), x=16)
    cloud(k, ((-34, 0, 26, 0.75), (34, 4, 24, 0.7), (-22, 26, 20, 0.55), (28, 27, 17, 0.5)), x=-14)
    for i, y in enumerate((-10, 8)):
        flat(k, [(y, -22), (y + 6, -22), (y + 16, -32), (y + 6, -42), (y, -42), (y + 9, -32)], 5, at=(36, 0, 0), c=0.8, mat=FORCE)


@P("BitterSmoke", "two foes strike each other, yellow smoke curls up round them")
def f(k):
    def curl(y, z, r, s, low, w, x=-16, sh=1.0):
        """Smoke that rises from the ground in a bend and rolls in on itself at its head."""
        pts = [(x, y - s * r * 0.9, low), (x, y - s * r * 0.1, lerp(low, z, 0.25)), (x, y - s * r * 1.25, lerp(low, z, 0.66))]
        for i in range(24):
            a, q = 190 - 440 * i / 23, r * (1 - 0.74 * i / 23)
            pts.append((x + 5 * i / 23, y + s * q * math.cos(math.radians(a)), z + q * math.sin(math.radians(a))))
        k.sweep(curve(pts, 64), [w * 0.7, w * 1.3, w, w * 1.05, w * 0.7, w * 0.2], 14, mat="IcSmokeBad", sh=sh)
    for s in (-1, 1):
        curl(s * 34, 18, 13, s, -42, 7.0)
        curl(s * 25, 46, 12, s, -34, 6.0, -22, 0.78)
        curl(s * 44, -10, 9, -s, -44, 4.6, 4, 0.92)
    cloud(k, ((-34, -40, 17, 1.0), (34, -40, 17, 1.0), (0, -43, 15, 0.9)), "IcSmokeBad", 12)
    for s in (-1, 1):
        placed(k, T(4, s * 23, -38) @ RX(s * 12) @ RZ(-s * 42) @ SC(1.2), foe)
        placed(k, T(18, s * 14, -3) @ RX(s * 38) @ SC(0.64, s * 0.64, 0.64), knife, SILVER, None)
    clash(k, (26, 0, 18), 19, AMBER, 8)


@P("LightningRod", "a harpoon stands in a foe and sends sparks to those beside it", 6, 8)
def f(k):
    placed(k, T(-4, 0, -44) @ SC(1.35), foe)
    for s in (-1, 1):
        placed(k, T(-2, s * 38, -44) @ SC(0.92), foe)
        zig(k, (12, s * 4, 20), (8, s * 38, 0), VOLT, 3.6, 5, 7)
    k.sweep([(8, 2, -8), (4, 9, 52)], 2.4, 9, mat=WOOD)
    k.torus(5, 1.7, M=T(4, 9.6, 55) @ RY(90), seg=14, sides=6, mat=BRASS)
    clash(k, (15, 1, 10), 15, VOLT, 8)
    for z in (22, 38):
        k.torus(4.0, 1.6, M=T(6, 5.6 + (z - 22) * 0.12, z), seg=12, sides=6, mat=BRASS)


@P("WallNail", "a foe nailed to a wall by a harpoon", 6, 6)
def f(k):
    for r in range(5):
        for c in range(2):
            w = 16 if (r + c) % 2 else 11
            y = 34 + (c * 15 - 6) + (0 if r % 2 else 3)
            k.stone((20, w, 16.6), (-6, y, -36 + 18 * r), r=2.2, rough=0.8, grid=9, mat=ROCK)
    placed(k, T(2, 10, -26) @ RX(6) @ SC(1.4), foe)
    b = k.mark()
    k.sweep([(-46, 0, 0), (24, 0, 0)], 2.6, 9, mat=WOOD)
    k.torus(5.4, 1.8, M=T(-51, 0, 0) @ RX(90), seg=14, sides=6, mat=BRASS)
    for x in (-32, -14):
        k.torus(3.6, 1.6, M=T(x, 0, 0) @ RY(90), seg=12, sides=6, mat=BRASS)
    k.repeat(b, [across(-3, (22, 8, 8))], keep=False)
    clash(k, (24, 16, 7), 14, "IcWhite", 8)


@P("OnTheMark", "three gulls dive at one foe")
def f(k):
    placed(k, T(-6, 0, -48) @ SC(1.15), foe)
    for y, z, a, s in ((-33, 6, -112, 0.62), (33, 6, 112, 0.62), (0, 31, 180, 0.66)):
        placed(k, T(8, y, z) @ RX(a) @ SC(s), seagull)
    ripples(k, ((28, 3.6, 1.0),), -48, AMBER)


@P("ShoreWatch", "three gulls circle round the hero")
def f(k):
    placed(k, T(0, 0, -32) @ SC(1.0), hero)
    for i in range(3):
        a = 120 * i + 30
        p = polar(38, a)
        placed(k, T(4, p[0], p[1]) @ RX(a + 6) @ RY(20) @ SC(0.62), seagull)
        crescent(k, 45, a + 32, a + 86, 5, FORCE, at=(-4, 0, 0))


@P("WalkingRain", "a small cloud of falling barbs that is pushed across the floor")
def f(k):
    cloud(k, ((-20, 32, 26, 0.9), (4, 36, 32, 1.05), (26, 30, 24, 0.9), (4, 26, 26, 0.95)), SMOKE, 0)
    for y, z in ((-20, 2), (-4, -8), (12, 3), (28, -6)):
        bolt(k, across(-78, (4, y, z), 0.58) @ SC(1, 1.9, 1.9), EMBER, WOOD, 20)
    arrow(k, (-42, -40), (46, -40), AMBER, 5.0, 19, 2)


@P("NailField", "a floor full of upright nails", 12, 28)
def f(k):
    slab(k, 48, 8, -20)
    for i, (r, a) in enumerate(((0, 0), (20, 20), (20, 92), (21, 164), (20, 236), (20, 308), (38, 0), (37, 45), (38, 90), (37, 135), (38, 180), (38, 225), (37, 270), (38, 315))):
        x, y, _ = polar(r, a + 8)
        h = 30 + 7 * (i * 5 % 3)
        t = T(x, y, -21) @ RX(9 * ((i * 3) % 3 - 1)) @ RY(8 * ((i * 7) % 3 - 1))
        k.sweep([(0, 0, 0), (0, 0, h * 0.72), (0, 0, h)], [2.6, 2.4, 0.3], 7, M=t, mat=SILVER)
        k.lathe([(4.4, 0), (5.4, 1.6), (3, 3), (0, 3)], 10, M=t, mat=EMBER)


# ---------------------------------------------------------------- Wickblade

@P("CrossedWicks", "two burning knives cross on one foe, the cuts go deeper and deeper")
def f(k):
    placed(k, T(-14, 0, -46) @ SC(1.75), foe)
    for s in (-1, 1):
        placed(k, T(18 + s * 3, s * 23, -30) @ RX(s * 44) @ SC(1.25, -s * 1.25, 1.25), knife, SILVER, EMBER, 44, 4)
    for i, r in enumerate((20, 13)):
        for a in (45, 135):
            c, d = math.cos(math.radians(a)), math.sin(math.radians(a))
            k.sweep([(26, -r * c, 12 + 14 * i - r * d), (29, 0, 12 + 14 * i), (26, r * c, 12 + 14 * i + r * d)], [0.3, 3.2, 0.3], 7, mat=AMBER)


@P("LongWick", "a knife flies far out on a burning cord")
def f(k):
    placed(k, T(4, 18, 14) @ RX(-46) @ SC(1.72, 1.95, 1.72), knife, SILVER, EMBER, 40, 5)
    path = curve([(0, -14, -14), (0, -30, -20), (0, -38, -36), (0, -52, -46), (0, -68, -38), (0, -78, -48)], 60)
    k.sweep(path, 5.6, 10, mat=CORD)
    for i, s in ((14, 0.62), (36, 0.76), (56, 0.9)):
        placed(k, T(8, path[i].y, path[i].z + 14 * s) @ SC(s), flame, WHOLE)


@P("TheWayBack", "the hero has gone ahead, a small light waits where he was, and an arrow leads back")
def f(k):
    placed(k, T(0, 26, -36) @ SC(1.45), hero)
    placed(k, T(0, -29, -36), candle, 18, 11, True, "IcWaxPale", True, 0.82)
    arcarrow(k, 32, 28, 158, FORCE, 5.0, at=(4, -2, 12), head=17)


@P("ChangedPlaces", "the hero and a foe, two arrows that swap them")
def f(k):
    placed(k, T(0, -23, -24) @ SC(1.05), hero)
    placed(k, T(0, 23, -24) @ SC(1.05), foe)
    arcarrow(k, 36, 158, 26, AMBER, 4.6, at=(-4, 0, 6), head=16)
    arcarrow(k, 36, -22, -154, VOLT, 4.6, at=(-4, 0, -8), head=16)


@P("KickedLamp", "a boot kicks the lamp away, and it bursts into flame")
def f(k):
    b = k.mark()
    ki.boot(k, WHOLE, 40, "IcHide", STEEL)
    k.torus(8.4, 1.6, (0, 0, 38), seg=16, sides=6, mat=BRASS)
    k.repeat(b, [T(0, -14, -36) @ RX(42) @ RZ(90) @ SC(1.45)], keep=False)
    star(k, 32, 15, 9, T(-8, 22, 18), EMBER, 14)
    placed(k, T(8, 22, 18) @ RX(-30) @ SC(1.05), lamp)
    for a in (-20, 100, 40):
        p = polar(40, a)
        k.ball(6, (0, 22 + p[0] * 0.9, 18 + p[1] * 0.9), 8, 6, mat=AMBER)


@P("HungLamp", "a lamp hangs in the air and throws tongues of flame to both sides")
def f(k):
    placed(k, T(6, 0, 10) @ SC(1.45), lamp)
    links(k, [(4, 0, 46 + 5.6 * i) for i in range(3)], IRON, 3.6)
    for s in (-1, 1):
        for y, z, a, l in ((37, 10, 78, 0.60), (30, -21, 122, 0.66)):
            placed(k, T(0, s * y, z) @ RX(-s * a) @ SC(l), flame, WHOLE)
    placed(k, T(0, 0, -36) @ RX(180) @ SC(0.6), flame, WHOLE)
    crescent(k, 52, 200, 340, 4, AMBER, at=(-6, 0, 8))


@P("KnivesHome", "knives turn in the air and fly back to the open hand")
def f(k):
    placed(k, T(6, 0, -34) @ SC(1.75), hand)
    for a, r in ((22, 47), (90, 40), (158, 47)):
        p = polar(r, a)
        placed(k, T(2, p[0], p[1] - 2) @ RX(a - 90) @ SC(1.0, 1.35, 1.0) @ T(0, 0, -6), knife, SILVER, EMBER, 40, 3)
    for s in (-1, 1):
        arcarrow(k, 30, 90 - s * 92, 90 - s * 166, FORCE, 5.6, at=(2, s * 22, -16), head=17)


@P("OverTheShoulder", "a leap over a foe, knives dropped on the way")
def f(k):
    placed(k, T(0, 0, -46) @ SC(1.1), foe)
    arcarrow(k, 44, 176, 2, FORCE, 5.0, at=(-4, 0, -8), head=18)
    for a in (128, 90, 52):
        p = polar(35, a)
        b = k.mark()
        flat(k, [(-3.4, 0), (3.4, 0), (4.4, -13), (0, -25), (-4.4, -13)], 4, c=1.1, mat=SILVER)
        k.box((5, 11, 3.4), (0, 0, 1), c=0.6, mat=BRASS)
        k.sweep([(0, 0, 2), (0, 0, 11)], 2.2, 8, mat=LEATHER)
        k.repeat(b, [T(8, p[0] * 0.92, p[1] - 6) @ RX((a - 90) * 0.35)], keep=False)


@P("LongDark", "a closed eye under a thin moon: nobody sees you")
def f(k):
    crescent(k, 36, 108, 322, 15, PALE, at=(-8, 2, 16), thick=9)
    lid = [polar(1, 180 + 180 * i / 20) for i in range(21)]
    k.sweep([(2, 36 * p[0], -10 + 20 * p[1]) for p in lid], [1.0, 5.0, 6.0, 5.0, 1.0], 9, mat=VOLT)
    for i in range(5):
        a = 180 + 30 * (i + 1)
        p, q = polar(1, a), polar(1, a)
        k.sweep([(3, 36 * p[0], -10 + 20 * p[1]), (4, 47 * q[0], -10 + 36 * q[1])], [3.0, 0.5], 7, mat=VOLT)


@P("SecondShadow", "a dark twin of the hero stands up behind him with a knife of its own")
def f(k):
    placed(k, T(6, -16, -44) @ SC(1.55), hero)
    b = k.mark()
    hero(k, "PicPlum", False, "PicPlum")
    for j in range(b[1], len(k.fs)):
        k.fs[j] = tuple(1.35 * x for x in k.fs[j])
    k.repeat(b, [T(-14, 18, -40) @ SC(1.75)], keep=False)
    placed(k, T(4, 38, -2) @ RX(-16) @ SC(0.82), knife, STEEL, VOLT)
    crescent(k, 50, 20, 96, 7, VOLT, at=(-18, 4, -4))


@P("SwingLine", "the hero flies on his chain toward a pillar")
def f(k):
    k.lathe([(15, -48), (15, -42), (11, -39), (10, 30), (14, 34), (14, 42), (0, 42)], 18, (-6, 38, 0), mat=ROCK, lobe=lambda a, t: 1 + 0.03 * math.cos(8 * a))
    links(k, curve([(9, -8, -10), (9, 8, 4), (9, 24, 22)], 8), IRON, 4.0)
    k.sweep(curve([(12, 22, 20), (13, 34, 28), (14, 46, 18), (13, 41, 6)], 12), [4.4, 5.0, 4.0, 0.8], 9, mat=SILVER)
    placed(k, T(4, -26, -22) @ RX(-8) @ SC(0.98), runner)
    crescent(k, 62, 190, 250, 8, FORCE, at=(-8, 26, 24))


@P("TwoHooks", "one chain with a hook at either end, a foe on each")
def f(k):
    for s in (-1, 1):
        placed(k, T(0, s * 33, -40) @ RX(s * 14) @ SC(1.25), foe)
        k.sweep(curve([(18, s * 12, 8), (22, s * 24, 14), (22, s * 36, 6), (22, s * 32, -8)], 12), [4.0, 4.4, 3.6, 0.8], 9, mat=SILVER)
    links(k, curve([(16, -13, 8), (18, 0, 2), (16, 13, 8)], 6), IRON, 4.4)
    for s in (-1, 1):
        arrow(k, (s * 40, 34), (s * 8, 34), BRINE, 4.0, 15, 0)


@P("OneLongLine", "one unbroken line of light with loops in it, the hero at its head")
def f(k):
    n = 80
    pts = [(-3 + 6 * math.sin(i * 0.158 + 1.2), -46 + 62 * i / n + 21 * math.sin(i * 0.158) * (1 - 0.4 * i / n), -14 + 16 * i / n + 22 * math.cos(i * 0.158) * (1 - 0.35 * i / n) - 6) for i in range(n + 1)]
    k.sweep(pts, [0.6, 4.2, 4.8, 5.2, 5.4], 10, mat=EMBER)
    k.sweep([(p[0] + 5, p[1], p[2]) for p in pts], [0.2, 1.6, 2.0, 2.2, 2.4], 6, mat=AMBER)
    placed(k, T(8, pts[-1][1] + 10, pts[-1][2] + 16) @ SC(0.98), runner)


@P("AllForOne", "cuts from every side, all on one foe")
def f(k):
    placed(k, T(-6, 0, -27) @ SC(1.2), foe)
    for i in range(6):
        crescent(k, 47, 60 * i + 6, 60 * i + 72, 11, EMBER if i % 2 else AMBER, at=(0, 0, 0), thick=6, lean=0.55)
    for a in (35, 155, 275):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        k.sweep([(16, -24 * c, 1 - 24 * s), (20, 0, 1), (16, 24 * c, 1 + 24 * s)], [0.3, 3.0, 0.3], 7, mat="IcWhite")


@P("ShortFuse", "one short fuse runs from mark to mark, the last one is burning")
def f(k):
    pts = [(-34, 24), (-4, -24), (32, 16)]
    k.sweep(curve([(-2, -46, 40), (-2, -34, 24), (-2, -22, -14), (-2, -4, -24), (-2, 14, -8), (-2, 32, 16)], 30), 2.6, 7, mat=CORD)
    for i, (y, z) in enumerate(pts):
        r = 13 + (3 if i == 2 else 0)
        halo(k, r, 4, 7, at=(2, y, z), mat=BRASS)
        k.lathe([(0, 0), (r - 3, 0), (r - 5, 3), (0, 4)], 20, M=T(1, y, z) @ RY(90), mat=EMBER if i == 2 else "IcWax")
        star(k, r * 0.62, r * 0.26, 6, T(6, y, z), AMBER, 5)
    for i in range(9):
        a = 40 * i + 10
        k.sweep([(0, 32 + 19 * math.cos(math.radians(a)), 16 + 19 * math.sin(math.radians(a))), (0, 32 + 29 * math.cos(math.radians(a)), 16 + 29 * math.sin(math.radians(a)))], [2.6, 0.3], 6, mat=EMBER)
    clash(k, (4, -45, 40), 9, AMBER, 6)


@P("SlowCandle", "one thick candle, burnt far down, with a great mark behind its flame")
def f(k):
    placed(k, T(0, 0, -48), candle, 46, 17, True, "IcWaxPale", True, 0.72)
    k.lathe([(24, -52), (26, -49), (22, -47), (0, -47)], 28, mat=BRASS)
    halo(k, 31, 3.4, 4, at=(-14, 0, 16), mat=EMBER)
    for i in range(12):
        a = 30 * i
        if 215 < a < 325:
            continue
        flat(k, [(34, -3.4), (46 if i % 2 else 41, 0), (34, 3.4)], 4, c=0.6, M=T(-14, 0, 16) @ RX(a), mat=EMBER)


# ---------------------------------------------------------------- Clockwright

def rivet(k, M, s=1.0, mat=BRASS):
    b = k.mark()
    k.lathe([(0, 16), (6, 15), (10.6, 10), (11.4, 4), (10.6, 3), (5, 3), (5, -15), (3.6, -17), (0, -17)], 18, mat=mat)
    k.repeat(b, [M @ SC(s)], keep=False)


@P("SignalRivet", "a glowing rivet in the foe, two gun barrels turned to it")
def f(k):
    placed(k, T(-4, 0, -46) @ SC(1.5), foe)
    k.lathe([(9, 0), (9.6, 2), (7, 5), (0, 6.6)], 18, M=T(14, 0, -2) @ RY(90), mat=AMBER)
    halo(k, 16, 2.6, 4, at=(17, 0, -2), mat=AMBER)
    for a in (45, 135, 225, 315):
        crescent(k, 25, a - 26, a + 26, 5, AMBER, at=(16, 0, -2))
    for s in (-1, 1):
        cannon(k, (6, s * 40, 34), -144 if s > 0 else -36, 0.80)


@P("HotHandful", "a hand throws a fan of hot rivets")
def f(k):
    placed(k, T(0, -22, -28) @ RX(-34) @ SC(0.94), hand)
    for a, r, s in ((92, 46, 0.62), (68, 50, 0.70), (44, 53, 0.74), (20, 50, 0.70), (-4, 46, 0.62)):
        p = polar(r, a)
        rivet(k, T(4, -18 + p[0], -26 + p[1]) @ RX(a - 90), s, EMBER)
        q = polar(r - 16, a)
        k.sweep([(0, -18 + q[0], -26 + q[1]), (0, -18 + q[0] * 0.55, -26 + q[1] * 0.55)], [3.0, 0.4], 7, mat=AMBER)


@P("ShoulderTurret", "a turret rides on the hero's shoulder")
def f(k):
    placed(k, T(0, -8, -50) @ SC(1.75), hero)
    k.lathe([(9, -6), (11, -2), (8, 3), (0, 3)], 16, (2, 22, 4), mat=IRON)
    k.sweep([(-4, 6, -14), (0, 20, -2)], [4, 5], 8, mat=LEATHER)
    cannon(k, (8, 22, 18), 8, 0.98)
    clash(k, (10, 58, 23), 10, AMBER, 7)


@P("Mortar", "a squat gun lobs a shell in a high arc")
def f(k):
    b = k.mark()
    k.lathe([(0, -16), (13, -14), (16, -4), (14, 14), (16, 18), (16, 23), (11, 23), (11, 8), (0, 6)], 24, mat=IRON)
    for z in (-3, 13):
        k.torus(16, 2.0, (0, 0, z), seg=26, sides=6, mat=BRASS)
    k.repeat(b, [T(0, -26, -22) @ RX(-34) @ SC(1.05)], keep=False)
    for s in (-1, 1):
        k.lathe([(12, -3), (13, 0), (10, 3), (0, 4)], 18, M=T(17, -26 + s * 11, -35) @ RY(90), mat=BRASS)
    k.box((24, 46, 8), (0, -26, -42), c=2, mat=WOOD)
    pts = [(0, -12 + 52 * t / 20, -2 + 170 * (t / 20) * (0.86 - t / 20)) for t in range(3, 18)]
    for i in range(0, 13, 2):
        k.ball(3.4 + 0.25 * i, pts[i], 9, 6, mat=AMBER)
    p = pts[-1]
    k.ball(20, (2, p[1] + 5, p[2] - 5), 14, 9, mat=IRON)
    k.torus(9.6, 1.7, M=T(2, p[1] + 5, p[2] - 5) @ RX(40), seg=20, sides=5, mat=BRASS)
    for r, w in ((17, 6), (9, 4)):
        crescent(k, r, 190, 350, w, EMBER, at=(0, 32, -30))


@P("Gnawers", "two clockwork mice hang on a foe and gnaw")
def f(k):
    placed(k, T(-12, 0, -50) @ SC(1.85, 1.75, 1.95), foe)
    for s in (-1, 1):
        placed(k, T(14, s * 34, -14 - 12 * s) @ RX(-s * 58) @ SC(1.12, -s * 1.12, 1.12), mouse, AMBER)
        clash(k, (34, s * 12, 14 - 12 * s), 13, AMBER, 6)


@P("Parade", "three clockwork mice stand in a ring, looking outward", 6, 8)
def f(k):
    k.torus(17, 4.0, M=RY(90), seg=48, sides=9, mat=EMBER)
    k.ball(15, (0, 0, 0), 14, 9, mat=AMBER)
    for a in (90, 210, 330):
        flip = -1 if math.cos(math.radians(a)) < -0.1 else 1
        placed(k, RX(a) @ T(8, 47, 0) @ SC(0.86, 0.86, 0.86 * flip) @ T(0, 0, 0), mouse, AMBER)


@P("LiveBelt", "an arc runs from the post to the hero and sweeps the floor", 8, 14)
def f(k):
    placed(k, T(0, -34, -42) @ SC(1.05), post)
    placed(k, T(0, 34, -42) @ SC(1.28), hero)
    k.torus(12, 2.6, (0, 34, -10), seg=20, sides=6, mat=BRASS)
    zig(k, (6, -30, 21), (14, 26, -6), VOLT, 4.0, 7, 7)
    for r, w, s in ((30, 5, 1.0), (42, 4.4, 0.7)):
        k.plate(arc_band(r - w, r, -34, 34, 14), 2, (0, -34 + 0, -42), M=T(0, 0, 0) @ T(0, -34, -42) @ RZ(58) @ T(0, 34, 42), c=0.4, mat=VOLT, sh=s)


@P("StormJar", "a jar stopped with brass and full of lightning")
def f(k):
    k.lathe([(0, -44), (24, -44), (28, -40), (28, 8), (24, 18), (15, 24), (15, 29), (0, 29)], 32, mat="IcPane", sh=0.42)
    for r, z in ((28.6, -38), (28.6, 6)):
        k.torus(r, 2.4, (0, 0, z), seg=34, sides=6, mat=BRASS)
    k.lathe([(18, 27), (19, 30), (19, 36), (12, 40), (5, 41), (5, 46), (0, 46)], 24, mat=BRASS)
    k.ball(15, (0, 0, 52), 12, 8, mat=VOLT)
    k.sweep([(30, -6, 20), (31, 7, 4), (31, -6, -1), (31, 9, -17), (31, -2, -20), (30, 4, -37)], [4.4, 5.6, 5.2, 5.0, 4.0, 0.6], 6, mat=VOLT, ang=20)
    k.sweep([(30, -8, 0), (30, -18, -8), (30, -13, -14), (28, -20, -26)], [3.2, 3.0, 2.6, 0.4], 6, mat=VOLT, ang=20)
    k.sweep([(30, 8, -14), (29, 18, -18), (29, 14, -25), (27, 21, -32)], [3.0, 2.8, 2.4, 0.4], 6, mat=VOLT, ang=20)
    k.sweep(curve([(26, -17, 10), (27, -19, 0), (26.5, -20, -12)], 8), [1.0, 2.0, 0.8], 7, mat="IcWhite")
    for s in (-1, 1):
        zig(k, (0, s * 9, 53), (0, s * 34, 40), VOLT, 2.8, 4, 5)


@P("GreatTurn", "one last turn of the key, and the cog flies to pieces")
def f(k):
    for i in range(6):
        a = 60 * i + 12
        p = polar(9 + 3 * (i % 2), a)
        band = [(q[0], q[1]) for q in arc_band(15, 27, -24, 22, 8)]
        flat(k, band, 9, c=1.0, M=T(-6, p[0], p[1]) @ RX(a + 6 * (i % 3 - 1)), mat=BRASS)
        for d in (-13, 11):
            k.box((9, 7, 8), M=T(-6, p[0], p[1]) @ RX(a + d - 90) @ T(0, 0, 30), c=0.8, mat=BRASS, taper=(0.9, 0.75))
    star(k, 48, 15, 10, T(-14, 0, 0), EMBER, 10)
    placed(k, T(12, 0, 2) @ RX(-26) @ SC(0.96), windkey, SILVER)


@P("WindTheMaker", "the hero with a winding key in his own back")
def f(k):
    placed(k, T(6, -16, -46) @ RZ(-34) @ SC(1.72), hero)
    b = k.mark()
    windkey(k)
    k.repeat(b, [T(-2, 14, -6) @ RX(-90) @ SC(0.86)], keep=False)
    arcarrow(k, 20, 214, -20, FORCE, 4.4, at=(6, 38, 10), head=14)


@P("StandingGuard", "the engine holds a tower shield before the hero", 14, 8)
def f(k):
    placed(k, T(-16, -26, -44) @ SC(1.18), hero)
    placed(k, T(0, 10, 0) @ SC(0.96), m2.WalkingEngine)
    b = k.mark()
    pts = [(-17, 27), (0, 32), (17, 27), (17, -18), (0, -30), (-17, -18)]
    flat(k, pts, 6, c=1.6, mat=IRON)
    flat(k, [(x * 0.82, y * 0.86) for x, y in pts], 7, at=(0.8, 0, 0), c=1, mat=STEEL)
    k.lathe([(7, 0), (5, 4), (0, 5)], 16, M=T(4, 0, 2) @ RY(90), mat=FORCE)
    k.repeat(b, [T(34, 26, -14)], keep=False)


@P("WoundToRun", "the engine leans into a run and foes fly before it")
def f(k):
    placed(k, T(0, -4, 2) @ RX(-20) @ RZ(38) @ SC(0.98), m2.WalkingEngine)
    placed(k, T(8, 34, 0) @ RX(-64) @ SC(0.82), foe)
    placed(k, T(8, 30, -44) @ RX(-96) @ SC(0.70), foe)
    streaks(k, ((-24, 24, 26), (-28, 6, 28), (-26, -14, 28), (-20, -34, 26)), FORCE, 3.6)


@P("TurnedPole", "the magnet pushes: arrows out of its poles, a foe thrown back")
def f(k):
    placed(k, T(0, -22, 6) @ RX(90) @ SC(0.98), magnet, FORCE)
    for z, l in ((26, 20), (6, 16), (-14, 20)):
        arrow(k, (9, z), (9 + l, z), FORCE, 3.8, 13, 4)
    placed(k, T(0, 36, -28) @ RX(-24) @ SC(1.15), foe)


@P("HeartOfIron", "a magnet sits in the foe's chest, rivets bend toward it")
def f(k):
    placed(k, T(-8, 0, -48) @ SC(2.0), foe)
    placed(k, T(18, 0, -4) @ SC(0.72), magnet, BRINE, SILVER)
    for s, z, a in ((-1, 26, -64), (1, 24, 64), (-1, -26, -116), (1, -28, 116)):
        rivet(k, T(12, s * 42, z) @ RX(a), 0.62)
    for s in (-1, 1):
        for d in (-1, 1):
            k.sweep(curve([(12, s * 34, d * 23 - 1), (16, s * 27, d * 18), (20, s * 20, d * 9 - 3)], 10), [0.6, 2.6, 3.0], 7, mat=BRINE)


@P("FixedSky", "planets stand over a workshop: a dome of orbits pinned to the ground", 10, 16)
def f(k):
    k.box((8, 8, 60), (-14, 0, -14), c=1, mat=IRON)
    slab(k, 40, 7, -38)
    for r, tilt, a, s, mat in ((20, 8, 40, 10, BRASS), (33, -6, 200, 13, VOLT), (46, 4, 320, 15, BRASS)):
        m = T(0, 0, 18) @ RX(tilt)
        k.torus(r, 1.6, M=m, seg=54, sides=6, mat=BRASS)
        k.ball(s, tuple(m @ Vector(polar(r, a))), 14, 9, mat=mat)
        k.ball(s * 0.7, tuple(m @ Vector(polar(r, a + 165))), 12, 8, mat=AMBER)
    k.ball(19, (0, 0, 20), 14, 9, mat=AMBER)
    for s in (-1, 1):
        k.sweep([(4, s * 22, 6), (4, s * 26, -34)], [1.6, 2.4], 7, mat=IRON)
        k.sweep([(4, s * 26, -30), (4, s * 26, -44)], [4.6, 0.6], 8, mat=IRON)
    placed(k, T(10, 0, -24) @ RY(-20) @ SC(0.62), cog, 26, 10)


@P("ThrownPlanets", "a planet flies out of its orbit with a tail of light")
def f(k):
    b = k.mark()
    k.ball(20, (0, 0, 0), 14, 9, mat=AMBER)
    for r in (17, 27):
        halo(k, r, 2.2, 3, mat=BRASS)
    k.ball(11, (3, *polar(16, 140)[:2]), 12, 8, mat=VOLT)
    k.ball(12, (3, *polar(26, 230)[:2]), 12, 8, mat=BRASS)
    k.repeat(b, [T(-6, -20, -18)], keep=False)
    k.sweep(curve([(0, 4, -28), (0, 14, -10), (0, 24, 8), (0, 32, 24)], 14), [0.4, 6, 10, 13], 12, mat=EMBER)
    k.ball(32, (6, 32, 24), 18, 11, mat=BRASS)
    k.torus(21, 1.8, M=T(6, 32, 24) @ RX(-28) @ RY(18), seg=40, sides=6, mat=IRON)
    mote(k, (0, -26, 34), (0, -0.3, 1), 6, 26, EMBER, VOLT)
