"""GLOAMDELVE: arena pieces and tokens of the two bosses. See Docs/ART_V4B.md, section Bosses.

python Tools\\blender_gate.py --limit 900 -- --python Tools\\blender\\art4b_bosses_arena.py -- --only * --state whole,hurt --export
The statue is made of the kept parts of the Mayor, so art4b_mayor.py has to run first.
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art4b_bosses_core import *  # noqa: E402,F401,F403
import art4b_bosses_core as bc  # noqa: E402
import art4b_dream as ad  # noqa: E402
import art4b_mayor as am  # noqa: E402
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar, smooth01, wob  # noqa: E402

SPECS = {}
cos, sin, pi = np.cos, np.sin, math.pi
I = Matrix.Identity(4)
strip, spring, drape, holes = am.strip, am.spring, ad.drape, ad.holes


def piece(name, mat, light, size=512, **kw):
    def deco(fn):
        kw.setdefault("pivot", "Base")
        kw.setdefault("collision", "Solid")
        kw.setdefault("reach", 60.0)
        SPECS["SM_" + name] = dict(draw=fn, mat=mat, light=light, size=size, **kw)
        return fn
    return deco


def block(p, lo, hi, mat="Slate", M=None, res=1.6, r=2.2, bites=0.8, **kw):
    """A cut stone or a plank: rich as Hd.stone, light as a box."""
    if p.hi:
        kw.setdefault("rough", 0.9)
        kw.setdefault("corners", 0.8)
        kw.setdefault("split", 0.8)
        kw.setdefault("crack", 0.4)
        p.stone(lo, hi, res, r, bites=bites, skip=(), mat=mat, M=M, **kw)
    else:
        lo, hi = np.array(lo, float), np.array(hi, float)
        p.k.box(tuple(hi - lo), tuple((hi + lo) / 2), c=r * 0.8, mat=mat, M=M)


def swag(p, a, b, deep, wide, mat="Cloth", n=9, M=None, seed=1):
    """Bunting that hangs between two points in gathered folds."""
    a, b = np.array(a, float), np.array(b, float)

    def fn(u, v):
        s = 4 * u * (1 - u)
        q = a + (b - a) * u[..., None]
        z = -deep * s * (0.35 + 0.65 * v) - wide * v * (0.55 + 0.45 * s)
        side = np.cross(b - a, (0, 0, 1.0))
        side = side / np.linalg.norm(side)
        out = (5 + 4 * sin(v * pi)) * s * 0.8 + 2.1 * sin(v * 17 + 2.5 * s + seed) * (0.3 + 0.7 * s)
        return q + side * out[..., None] + np.stack([0 * z, 0 * z, z], -1)
    p.skin(fn, 60, 36, 0.8, mat, rim=0.4, wide=1.4, M=M, lo=(6, 3), wear=0.6, lift=lambda u, v, P: 0.3 * pn(P, 7, seed))
    if p.hi:
        u = np.linspace(0, 1, 40)
        q = fn(u, np.ones(40))
        p.k.rope([Vector(x) if M is None else M @ Vector(x) for x in q], 1.1, "Brass" if mat == "Cloth" else "Linen")


# ================================================================ The Mayor's square

@piece("MayorArena_Rostrum", "Wood", 3600, 1024)
def rostrum(p):
    """Where he speaks from. 300 deep and wide, he comes down the steps towards +X."""
    k, H = p.k, p.hurt
    # Eight-sided stage of tin panels with a floor of boards.
    R = 138.0
    oct_ = lambda r: [polar(r / math.cos(pi / 8), 45 * i + 22.5) for i in range(8)]
    k.plate(oct_(R), 5, (0, 0, 60), c=1.2, mat="Slate")
    k.plate(oct_(R - 6), 52, (0, 0, 32), c=0, mat="Rust", sh=0.5)
    n = 17
    for i in range(n):
        x0, x1 = -R + 4 + (2 * R - 8) * i / n, -R + 4 + (2 * R - 8) * (i + 1) / n
        half = lambda x: min(R - 5, (R - 5) * math.tan(pi / 8) + max(0.0, R - 5 - abs(x)) if abs(x) > (R - 5) * math.tan(pi / 8) else R - 5)
        w = min(half(x0), half(x1))
        if H and i in (6, 11):
            continue
        if p.hi:
            p.stone((x0 + 0.4, -w, 62), (x1 - 0.4, w, 66), 3.0, 0.9, rough=0.4, bites=0.5, corners=0.4, split=0.6, skip=(), mat="Wood", crack=0.3, seed=i + 0.5, shade=0.86 + 0.12 * ((i * 0.618) % 1))
        else:
            k.box((x1 - x0 - 0.6, 2 * w, 4), ((x0 + x1) / 2, 0, 64), c=0.5, mat="Wood")
    side = 2 * R * math.tan(pi / 8)
    for i in range(1, 8):                                      # pressed panels on seven sides
        m = RZ(45 * i) @ T(R - 2, 0, 0)

        def panel(u, v):
            return V3(0 * u, (u - 0.5) * (side - 4), 4 + 52 * v)

        def lift(u, v, P):
            x, y = (u - 0.5) * (side - 4), (v - 0.5) * 52
            return am.scrolls(x, y, side - 4, 52, 1.1) + am.rosette(x, y, 16, 8, 1.8) + am.rosette(np.abs(x) - 36, y, 9, 6, 1.2) + 0.3 * pn(P, 14, 2) - (5 * np.clip(pn(P, 22, i), 0, 1) if H else 0)
        p.skin(panel, 84, 40, 0.8, "Steel", lift=lift if p.hi else None, M=m, back=False, lo=(1, 1), wear=1.2, cover=lambda u, v, P: 0.12 + 0.6 * sm(0.4, 0.0, v) * sm(-0.2, 0.4, pn(P, 19, 4)))
        for s in (-1, 1):
            k.box((5, 5, 56), (1, s * side / 2, 30), c=1.0, M=m, mat="Brass")
        swag(p, (3.5, -side / 2 + 3, 57), (3.5, side / 2 - 3, 57), 10, 14, "Cloth" if i % 2 else "Linen", M=m, seed=i)
    for i, (x, z) in enumerate(((R + 10, 46), (R + 34, 31), (R + 58, 16))):      # three steps in front, going down
        block(p, (R - 4, -46, 0) if i == 0 else (x - 26, -46 - 5 * i, 0), (x, 46 + 5 * i, z), "Slate", seed=i + 3.3, cover=0.25)
    # Lectern: a tin eagle would be too much even for him; it is a great bell flower with a horn to speak through.
    c = T(74, 0, 66)
    k.lathe([(26, 0), (27, 4), (21, 8), (11, 13), (8, 26), (7.5, 44), (10, 52), (17, 60), (19, 64), (0, 64)], 44, M=c, mat="Wood", lobe=(lambda a, t: 1 + 0.035 * math.cos(a * 8)) if p.hi else None)
    for z, r in ((8.5, 21), (50, 10), (63, 19.5)):
        k.torus(r, 1.3, seg=36, sides=8, M=c @ T(0, 0, z), mat="Brass")
    desk = c @ T(2, 0, 66) @ RY(-22)
    k.box((36, 58, 4), M=desk, c=1.2, mat="Wood")
    k.box((3, 58, 6), (-17, 0, 3), c=0.8, M=desk, mat="Brass")
    p.skin(lambda u, v: V3(-12 + 25 * v, (u - 0.5) * 42, 2.6 + 2.2 * np.abs(sin(u * pi)) ** 0.5 + 0.8 * sin(v * 4) + 14 * np.clip(v - 0.8, 0, 1) ** 1.5 * (u > 0.5)), 50, 30, 0.4, "Paper", M=desk, lo=(4, 2), wear=0.4,
           shade=lambda u, v, P: np.where((np.abs((v * 11) % 1 - 0.5) < 0.15) & (np.abs(np.abs(u - 0.5) - 0.24) < 0.18), 0.4, 0.98))
    horn = [(1.8, 0), (2.4, 12), (3.6, 24), (6.6, 36), (13, 46), (22, 52), (23, 53.4), (21, 53), (12, 47.5), (5.5, 37), (2.2, 24), (0, 23)]
    m = c @ T(6, 32, 70) @ RZ(18) @ RY(58)
    k.sweep([c @ Vector(q) for q in ((0, 20, 56), (2, 27, 58), (6, 32, 70))], 1.8, 10, mat="Brass")
    k.lathe(horn, 44, M=m, mat="Brass", lobe=(lambda a, t: 1 + (0.05 * math.cos(a * 9) if 0.3 < t < 0.75 else 0)) if p.hi else None)
    if H:
        p.dent(tuple((m @ Vector((14, 0, 48)))), 22, (-9, 3, -8))
    # Two lamp posts at the back with a banner between.
    for s in (-1, 1):
        q = T(-88, s * 74, 66)
        k.lathe([(9, 0), (9.6, 2), (6, 6), (4, 10), (3.4, 60), (5, 62), (3.4, 64), (3.0, 116), (6, 119), (7, 122), (0, 122)], 26, M=q, mat="Brass")
        lit = 0.95 if not (H and s > 0) else 0.25
        k.lathe([(6, 122), (10, 127), (12, 135), (10.5, 143), (6, 148), (0, 149)], 28, M=q, mat="Amber", sh=lit)
        k.lathe([(12.6, 144), (13.6, 146), (9, 151), (3, 154), (3.6, 157), (0, 160)], 28, M=q, mat="Slate")
        for i in range(4):
            k.sweep([q @ Vector(polar(r, 90 * i + 45, z)) for r, z in ((6.5, 122), (12.6, 130), (13.4, 138), (12.8, 145))], 0.9, 8, mat="Brass")
    k.sweep([(-88, y, 178 - 0.0016 * (74 ** 2 - y * y)) for y in np.linspace(-74, 74, 15)], 1.6, 10, mat="Brass")

    def banner(u, v):
        y = (u - 0.5) * 128
        g = 0.4 + 0.6 * v
        x = -86 + 4.5 * sin(u * 24 + 2 * sin(v * 3)) * g + 5 * sin(v * 2.5 + u * 3)
        z = 176 - 8.5 * (1 - (2 * u - 1) ** 2) - 78 * v - 15 * v * (1 - np.abs(2 * u - 1)) ** 0.8
        return V3(x, y, z)
    p.skin(lambda u, v: banner(1 - u, v), 130, 80, 0.8, "Linen", rim=0.4, lo=(12, 4), wear=0.6, inner="Cloth", cut=holes(3, 0.12, ((0.3, 0.6, 0.2),), low=(1, 0.12)) if H else None,
           lift=lambda u, v, P: 0.25 * pn(P, 9, 3), shade=lambda u, v, P: 1.0 - 0.35 * (np.abs(np.hypot((u - 0.5) * 128, (v - 0.48) * 86) - 27) < 2.0) - 0.35 * (am.rosette((u - 0.5) * 128, (v - 0.48) * 86, 17, 8, 1.0) > 0.75))


@piece("MayorArena_WindPost", "Rust", 2200, 512)
def wind_post(p):
    """A post in the street from which a machine of the town is wound. 150 high without its cap; the square peg looks along +X at 96."""
    k, H = p.k, p.hurt
    block(p, (-42, -42, 0), (42, 42, 14), "Slate", seed=2.2, cover=0.3)
    block(p, (-33, -33, 13), (33, 33, 24), "Slate", seed=5.2, cover=0.2)
    k.lathe([(27, 24), (29, 27), (25, 31), (23, 34), (22, 48), (23.5, 50), (23.5, 54), (22, 56)], 48, mat="Slate", lobe=(lambda a, t: 1 + 0.02 * math.cos(a * 16)) if p.hi else None)
    # A cage of eight ribs round the works, so that one sees whether it runs.
    for i in range(8):
        if H and i in (1, 2):
            continue
        a = 45 * i + 22.5
        k.sweep([polar(r, a, z) for r, z in ((22, 55), (24.5, 68), (25, 92), (24.5, 112), (22, 124))], 2.1, 10, mat="Brass")
    k.lathe([(14, 56), (15, 58), (15, 88), (14, 90), (0, 90)], 36, mat="Brass")
    k.gear(19, 24, 3, (0, 0, 96), mat="Brass", spokes=6)
    k.gear(12, 15, 3, (8, 9, 103), mat="Steel", spokes=4)
    k.gear(9, 12, 2.6, (-9, -8, 109), mat="Brass", spokes=3)
    k.tube(3, 40, (0, 0, 88), 14, mat="Steel")
    k.lathe([(4, 60), (7, 66), (8, 74), (5, 82), (0, 85)], 20, M=T(-17, 0, 0), mat="Amber", sh=0.9 if not H else 0.35)
    spring(p, (0, 0, 91), (0, 0, 28), 16.5, 4, 1.0)
    k.lathe([(22, 122), (25, 123.5), (26, 127), (24, 130), (27, 134), (28, 138), (24, 141), (18, 143), (12, 147), (9, 150), (0, 150)], 48, mat="Slate")
    for i in range(12):
        k.bolt(polar(26.8, 30 * i, 136), Vector(polar(1, 30 * i)), 1.7, "Brass", 15)
    # The plate with the peg.
    m = T(24, 0, 96) @ RY(90)
    k.lathe([(17, -5), (18.5, -2), (18, 1), (15.5, 2.4), (9.8, 2.0), (9.4, 0.6), (0, 0.4)], 48, M=m, mat="Brass")
    k.box((7.4, 7.4, 17), (0, 0, 6), c=1.0, M=m, mat="Steel")
    k.ticks(13, 24, (2, 0.8, 0.9), 2.2, M=m, long_every=6, mat="Slate", sh=0.4)
    k.sweep([m @ Vector(q) for q in ([polar(21.5, 40 + 10 * i, 1) for i in range(26)])], 1.2, 8, mat="Steel")
    k.tongue([m @ Vector(polar(21.5, 290, 1)), m @ Vector(polar(21.8, 306, 1)), m @ Vector(polar(21.5, 322, 1))], (3.2, 1.8, 0.2), 0.5, "Steel", up=(1, 0, 0))
    # Sockets for the feet of a tired winder, and a tin sign.
    for s in (-1, 1):
        k.sweep([(16, s * 20, 38), (24, s * 26, 38), (30, s * 27, 36)], [2.4, 2.4, 3.2], 10, mat="Steel")
    if H:
        spring(p, (12, 18, 108), (16, 28, 14), 5, 7, 0.7, (0, 0, -22))
        p.dent((0, 26, 136), 24, (-3, -8, -8))


@piece("MayorArena_WindPostCap", "Brass", 900, 512, collision="Off", pivot="Centre")
def wind_cap(p):
    """Sits on the wind post at 150 and turns about Z while the machine runs: a small tram that goes round a small town."""
    k, H = p.k, p.hurt
    k.lathe([(3, 0), (6, 1), (3, 3), (2.4, 9), (24, 10.5), (25, 12), (24, 13.4), (0, 13.8)], 48, mat="Brass")
    rnd = random.Random(4)
    for i in range(9):                                         # houses
        a = 40 * i
        w, d, h = rnd.uniform(5, 7.4), rnd.uniform(5, 7), rnd.uniform(6, 13)
        if H and i in (2, 6):
            h *= 0.4
        m = T(*polar(9.0 if i % 2 else 7.4, a, 13.4)) @ RZ(a)
        k.box((d, w, h), (0, 0, h / 2), c=0.4, M=m, mat="Shell")
        k.box((d * 1.15, w * 1.12, 4.0), (0, 0, h + 1.8), c=0.2, taper=(0.12, 1.0), M=m, mat="Slate")
        for z in ((2.5,) if h < 9 else (2.5, 6.8)):
            k.box((0.6, 1.4, 2.0), (d / 2 + 0.1, 0, z), c=0, M=m, mat="Amber", sh=0.9)
    k.lathe([(2.6, 13), (2.4, 30), (3.2, 31), (2.8, 36), (0, 43)], 8, mat="Slate", ang=20)
    k.torus(20.6, 0.5, (0, 0, 13.8), 60, 6, mat="Steel")
    k.torus(17.6, 0.5, (0, 0, 13.8), 60, 6, mat="Steel")
    if not H:
        m = T(19.1, 0, 14.2)
        k.box((5.4, 12, 5.6), (0, 0, 3.6), c=0.8, M=m, mat="Wood")
        k.box((5.9, 12.6, 1.4), (0, 0, 7.0), c=0.5, M=m, mat="Brass")
        for y in (-3.6, 0, 3.6):
            k.box((5.7, 2.4, 2.4), (0, y, 4.4), c=0.2, M=m, mat="Amber", sh=0.9)
    k.sweep([(-2.4, 0, 20), (-14, 0, 24), (-30, 0, 20)], [1.0, 0.9, 0.7], 8, mat="Brass")
    k.lathe([(0, 1), (3.2, 0), (4.6, -5), (4.2, -5.4), (0, -3)], 20, (-30, 0, 19.5), mat="Brass")


@piece("MayorArena_Statue", "Slate", 7800, 1024, fair=True)
def statue(p):
    """His own monument, not quite finished: 330 high, on a pedestal, with a ladder. Made of his own parts."""
    k, H = p.k, p.hurt
    block(p, (-74, -74, 0), (74, 74, 16), "Slate", seed=1.4, cover=0.3, res=2.0)
    block(p, (-60, -60, 15), (60, 60, 28), "Slate", seed=2.4, cover=0.2, res=2.0)
    block(p, (-48, -50, 27), (48, 50, 82), "Slate", seed=3.4, res=1.8, r=2.6)
    block(p, (-56, -58, 80), (56, 58, 92), "Slate", seed=4.4, res=1.8)
    m = T(49.4, 0, 55) @ RY(90) @ RZ(90)
    k.plate([(x, y) for x, y in kc.round_rect(74, 32, 5)], 2.2, c=0.7, M=m, mat="Brass")
    for i in range(3):
        k.box((56 - 12 * abs(i - 1), 2.4, 1.2), (0, 8 - 8 * i, 1.2), c=0.2, M=m, mat="Slate", sh=0.4)
    for x in (-33, 33):
        for y in (-12, 12):
            k.bolt(tuple(m @ Vector((x, y, 1.2))), (1, 0, 0), 1.7, "Steel")
    pose = {"ArmR": (-4, 118, 0), "ElbowR": (0, 10, 0), "ArmL": (14, -8, 0), "ElbowL": (0, 30, 0)}
    gone = ("Works", "SpinWheel", "HandHour", "HandMinute", "Baton", "Key") + (("ElbowL", "WristL") if not H else ("ElbowL", "WristL", "HatLid", "Head", "Jaw", "Hat"))
    parts, _ = bc.place(am.J, "", True, pose, 0.56, skip=gone)
    if p.hi:
        for o in parts:
            bpy.data.objects.remove(o)
        parts, _ = bc.place(am.J, "", False, pose, 0.56, skip=gone)
    for i, o in enumerate(parts):
        me = o.data
        if p.hi and len(me.polygons) > 9500:
            thin(o, 9500 if "Torso" not in o.name else 22000)
            me = o.data
        V, F = hc.read_mesh(me)
        M = np.array(T(0, 0, 91.5) @ o.matrix_world)
        # Weather: green runs down from every edge, the top is bright where birds of tin would sit.
        gilt = any(w in o.name for w in ("Chain", "HatLid", "KeySocket", "Jaw"))      # they have begun to gild it
        p.add(V, F, "Brass" if gilt else "Steel", 0.13 + 0.06 * (i % 9), 0.86, 0.40 + 0.35 * pn(V, 24, i), 1.1, M=M)
        bpy.data.objects.remove(o)
    # The arm that is still missing: an iron rod with wire round it.
    s = Vector((3, 49, 91.5 + (112 + 114) * 0.56))
    k.sweep([s, s + Vector((2, 7, -26)), s + Vector((20, 9, -46)), s + Vector((34, 9, -44))], 1.7, 10, mat="Rust")
    for i in range(5):
        k.torus(3.4 + 0.5 * (i % 2), 0.6, seg=16, sides=6, M=aim(Vector((0.05, 0.25, -1)), s + Vector((0.4 * i, 1.4 * i + 1, -5.0 * i - 4))), mat="Steel")
    # Ladder against his shoulder, with a pot of polish on it.
    foot, top = [Vector((-128, y, 0)) for y in (16, 50)], [Vector((-28, y, 216)) for y in (22, 46)]
    if not H:
        for a, b in zip(foot, top):
            k.sweep([a, a.lerp(b, 0.5), b], 2.4, 8, mat="Wood")
        for i in range(13):
            t = (i + 0.7) / 13.4
            k.sweep([foot[0].lerp(top[0], t), foot[1].lerp(top[1], t)], 1.5, 8, mat="Wood", sh=0.85)
        q = foot[0].lerp(top[0], 0.62)
        k.lathe([(5, -10), (6, -9.4), (6.4, -1), (6.8, 0), (5.6, 0), (5.4, -8), (0, -8)], 24, tuple(q + Vector((-6, 4, -4))), mat="Steel")
    else:
        for y in (-20, 14):
            k.sweep([(70, y, 3), (120, y + 14, 3), (166, y + 26, 4)], 2.4, 8, mat="Wood")
        for i in range(5):
            block(p, (-9 - i, -7, -6), (9, 7 + i, 6), "Slate", M=T(74 + 14 * i, -40 + 20 * i, 6) @ RZ(37 * i), seed=i + 8.1, res=1.4)


@piece("MayorArena_BallotBox", "Steel", 1800, 512, fair=True, cage=5.0)
def ballot_box(p):
    """There was only one name on the paper. 120 high; the lid has a slot, the lock is on +X."""
    k, H = p.k, p.hurt
    for sx in (-1, 1):
        for sy in (-1, 1):
            k.lathe([(0, 0), (5, 0.4), (6.4, 4), (4.4, 9), (5.6, 13), (0, 14)], 20, (sx * 30, sy * 40, 0), mat="Brass")
    hx, hy, z0, z1 = 37.0, 48.0, 12.0, 96.0
    sides = [(0, hx, 2 * hy), (90, hy, 2 * hx), (180, hx, 2 * hy), (270, hy, 2 * hx)]
    for i, (a, d, w) in enumerate(sides):
        def panel(u, v, d=d, w=w):
            return V3(d + 0 * u, (u - 0.5) * (w - 2), z0 + (z1 - z0) * v)

        def lift(u, v, P, w=w, i=i):
            x, y = (u - 0.5) * w, (v - 0.5) * (z1 - z0)
            return am.scrolls(x, y, w, z1 - z0, 1.0) + (am.rosette(x, y + 4, 19, 8, 1.8) if i else 0.9 * np.exp(-((np.hypot(x, y + 2) - 20) / 0.9) ** 2)) + 0.3 * pn(P, 14, i) \
                - (7 * np.clip(pn(P, 20, i + 2), 0, 1) if H else 0)
        p.skin(panel, 90, 84, 1.0, "Steel", M=RZ(a), lift=lift if p.hi else None, back=H, inner="Rust" if H else None, lo=(1, 1), wear=1.2, cover=lambda u, v, P: 0.1 + 0.5 * sm(0.35, 0, v) * sm(-0.3, 0.3, pn(P, 17, 5)),
               cut=(lambda u, v: np.hypot((u - 0.55) * 1.2, v - 0.52) - 0.30 - 0.12 * pn(V3(u * 5, v * 5, 0), 1.0, 2)) if H and i == 0 else None)
        for s in (-1,):
            k.box((5, 5, z1 - z0 + 2), M=RZ(a) @ T(d - 0.4, s * (w / 2 - 0.4), (z0 + z1) / 2), c=1.2, mat="Brass")
        for z in (z0, z1):
            k.box((5, w, 5), M=RZ(a) @ T(d - 0.4, 0, z), c=1.2, mat="Brass")
        for j in range(5):
            for z in (z0, z1):
                k.rivet(tuple(RZ(a) @ Vector((d + 2.0, (j - 2) * w / 5.4, z))), RZ(a).to_3x3() @ Vector((1, 0, 0)), 1.6)
    lid = T(-hx, 0, z1 + 2) @ (RY(0) if not H else RY(-34)) @ T(hx, 0, 0)

    def dome(u, v):
        a = TAU * u
        rr = (np.abs(cos(a)) ** 6 + np.abs(sin(a)) ** 6) ** (-1 / 6)
        q = cos(v * pi / 2) ** 0.45
        return V3((hx + 4) * rr * cos(a) * q, (hy + 4) * rr * sin(a) * q, 1 + 15 * sin(v * pi / 2))
    p.skin(dome, 170, 40, 1.4, "Slate", wrap=True, rim=0.9, wide=2.4, M=lid, lo=(32, 5), wear=1.3, inner="Rust", lift=lambda u, v, P: 0.25 * pn(P, 11, 3))
    for y in (-30, 30):
        k.sweep([lid @ Vector((x, y, 2.0 + 15.2 * math.sin(math.acos(min(1, abs(x) / 41.5)) ) ** 0.55)) for x in np.linspace(-41, 41, 25)], 1.0, 8, mat="Brass", flat=0.5)
    k.box((7, 44, 3), (0, 0, 16.4), c=0.8, M=lid, mat="Brass")
    k.box((2.2, 36, 1.0), (0, 0, 17.8), c=0, M=lid, mat="Slate", sh=0.06)
    m = lid @ T(-1, 4, 18) @ RX(9) @ RY(12)
    k.box((0.5, 20, 22), (0, 0, 4), c=0, M=m, mat="Paper")
    k.box((0.7, 12, 1.4), (0.1, 0, 9), c=0, M=m, mat="Slate", sh=0.35)
    # Shield with the lock, and his face as the only choice.
    m = T(hx + 1.6, 0, 52) @ RY(90) @ RZ(90)
    if not H:
        k.lathe([(17, -1), (18, 0.6), (16.4, 2.2), (15.2, 1.2), (0, 1.2)], 48, M=m, mat="Brass")
        k.lathe([(0, 1.0), (7.5, 1.0), (7.4, 4), (0, 6.6)], 24, M=m @ T(0, -3, 0), mat="Steel")
        for s in (-1, 1):
            k.volute(m @ T(s * 1.4, -4.4, 5.6) @ (RY(0) if s > 0 else RY(180)) @ RZ(-70), 6.2, 1.0, 0.16, "Steel")
        k.lathe([(9.6, 2.0), (9.6, 3.4), (6.4, 3.6), (6.0, 12), (0, 12.4)], 24, M=m @ T(0, 3.4, 0) @ RX(-90) @ T(0, -4, 0), mat="Steel")
    k.box((5, 14, 15), (hx + 5, 0, 91), c=1.6, mat="Brass", M=I if not H else T(8, 20, -84) @ RZ(30))
    k.torus(5, 1.3, seg=22, sides=8, M=(I if not H else T(8, 20, -84) @ RZ(30)) @ T(hx + 5, 0, 99) @ RZ(90) @ RX(90), mat="Steel")
    rnd = random.Random(3)
    for i in range(9 if not H else 30):                        # papers
        q = T(hx + rnd.uniform(8, 34 if not H else 62), rnd.uniform(-40, 40), 0.5 + 0.35 * i) @ RZ(rnd.uniform(0, 360)) @ RX(rnd.uniform(-4, 4)) if not (H and i < 9) else \
            T(rnd.uniform(-22, 30), rnd.uniform(-38, 38), 60 + 3.5 * i) @ RZ(rnd.uniform(0, 360)) @ RX(rnd.uniform(-20, 20)) @ RY(rnd.uniform(-20, 20))
        p.skin(lambda u, v, f=i: V3((u - 0.5) * 15, (v - 0.5) * 21, 1.0 * sin(u * 5 + f) + 0.8 * sin(v * 4 + f) + 1.2), 14, 16, 0.25, "Paper", M=q, lo=(1, 2), wear=0.3,
               shade=lambda u, v, P: np.where((np.abs(v - 0.6) < 0.05) & (np.abs(u - 0.5) < 0.3), 0.4, 0.97))


@piece("MayorArena_Medallion", "Slate", 3000, 1024, collision="Off", pivot="Centre", cage=2.0, reach=20.0)
def medallion(p):
    """The town's wheel let into the square: 400 across, at most 5 high. One walks over it."""
    H = p.hurt
    k = p.k
    slate, brass, shell, steel = (p.slot(m) for m in ("Slate", "Brass", "Shell", "Steel"))

    def fn(U, W):
        r, a = np.hypot(U, W), np.arctan2(W, U)
        P = V3(U, W, 0)
        n = 12
        teeth = 176 + 9 * sm(-0.25, 0.25, cos(a * 24))
        bands = [np.abs(r - 188) - 3.0, np.abs(r - 118) - 2.6, np.abs(r - 50) - 2.4]
        rimline = np.minimum(np.minimum(bands[0], bands[1]), bands[2])
        spoke = np.abs(((a / TAU * n + 0.5) % 1.0) - 0.5) * TAU / n * r - 2.0
        spoke = np.where((r > 50) & (r < 118), spoke, 9.0)
        geary = np.abs(r - teeth) - 1.8
        metal = np.minimum(np.minimum(rimline, spoke), geary)
        # Tulips between the spokes and pale stones in the ring.
        c = (((a / TAU * n) % 1.0) - 0.5) * TAU / n * r
        q = r - 84
        cup = np.maximum(np.abs(c) - 9.5 * np.sqrt(np.clip(1 - ((q - 4) / 15) ** 2, 0, 1)), np.where(q > 8, 7 - np.abs(np.abs(c) - 4.6) * 2.0 - (17 - q), -1))
        tulip = np.where((r > 60) & (r < 108), cup, 5.0)
        seg = np.abs((((a + 0.13) / TAU * 24) % 1.0) - 0.5)
        joint = np.minimum((0.5 - seg) * TAU / 24 * r, np.minimum(np.abs(r - 121), np.abs(r - 164)))
        joint = np.where((r > 121) & (r < 166), joint, 9.0)
        heart = r < 47
        rose = am.rosette(U, W, 34, 8, 2.0)
        h = 1.6 + 0.35 * pn(P, 21, 2) + 0.18 * pn(P, 5, 3)
        h = h - 1.2 * np.exp(-(joint / 0.8) ** 2)
        h = np.where(tulip < 0, h + 0.4 * sm(0, -1, tulip), h) - 0.9 * np.exp(-(tulip / 0.6) ** 2)
        h = np.where(metal < 0, 2.7 + 0.5 * sm(0, -1.6, metal) + 0.12 * pn(P, 4, 5), h) - 0.9 * np.exp(-((metal - 0.6) / 0.5) ** 2)
        h = np.where(heart, 1.8 + rose, h)
        if H:
            crack = hc.cracks(P, 60, 4.0, 2.4, 0.9)
            h = h - 2.2 * crack - 2.4 * np.clip(pn(P, 55, 8) - 0.05, 0, 1)
        h = h - 6 * sm(196, 200, r)
        mat = np.where(metal < 0, brass, np.where(heart, brass, np.where(tulip < 0, shell, np.where((r > 121) & (r < 166) & (np.floor((a + 0.13) / TAU * 24) % 2 == 0), shell, slate))))
        part = np.where((r > 121) & (r < 166), 0.05 + 0.9 * ((np.floor((a + 0.13) / TAU * 24) * 0.618) % 1.0), 0.3 + 0.05 * (np.floor(a / TAU * n) % 5))
        return dict(h=h, mat=mat, part=part, keep=r <= 200.5, shade=0.90 - 0.15 * (mat == shell), cover=0.10 + 0.4 * sm(0.1, 0.5, pn(P, 37, 6)), wear=1.1)
    if p.hi:
        p.field("z", -201, 201, -201, 201, 1.05, fn, skirt=-1.0)
    else:
        p.field("z", -201, 201, -201, 201, 4.2, fn, skirt=-1.0)
    if p.hi:
        for i in range(24):
            k.bolt(polar(188, 15 * i + 7.5, 3.0), (0, 0, 1), 2.6, "Steel", 20 * i)


@piece("MayorArena_Railing", "Brass", 900, 512)
def railing(p):
    """Two posts and a rope for a crowd that never came: 220 along Y, 105 high. Set several in a row, 220 apart."""
    k, H = p.k, p.hurt
    for s in (-1, 1):
        m = T(0, s * 98, 0) @ (RX(0) if not (H and s > 0) else T(0, 0, 2) @ RX(-24))
        k.lathe([(17, 0), (18, 1.6), (17, 4), (11, 7), (6, 9), (4.2, 13), (3.4, 40), (4.6, 43), (3.4, 46), (3.2, 76), (6.4, 80), (6.4, 86), (4, 88), (3.4, 90)], 36, M=m, mat="Brass")
        k.lathe([(0, 105), (1.6, 104), (2.6, 101.5), (5.4, 98.5), (6.4, 93.5), (8.8, 89.6), (8.6, 88.8), (0, 90)], 32, M=m, mat="Brass")
        for i in range(4):
            k.volute(m @ RZ(90 * i) @ T(4, 0, 14) @ RX(90) @ RZ(180), 7, 1.0, 0.15, "Brass")
        for q in (-1, 1):
            k.torus(3.0, 0.8, seg=18, sides=6, M=m @ T(0, q * 8.0, 82) @ RX(90) @ RY(90), mat="Steel")
    if not H:
        pts = [(0, y, 80 - 26 * (1 - (y / 90) ** 2)) for y in np.linspace(-90, 90, 17)]
        k.rope(pts, 3.0, "Cloth", lay=6)
        swag(p, (0, -66, 67), (0, -4, 54), 7, 13, "Linen", seed=2)
        swag(p, (0, 4, 54), (0, 66, 67), 7, 13, "Cloth", seed=5)
    else:
        k.rope([(0, -90, 80), (2, -86, 50), (8, -70, 16), (14, -40, 4), (4, -4, 3), (16, 30, 3)], 3.0, "Cloth", lay=6)


# ================================================================ The room of the Dream

def blanket_cloth():
    cols, rows = 130, 120

    def fall():
        x, y = np.meshgrid(np.linspace(-104, 150, cols), np.linspace(-128, 128, rows), indexing="ij")
        P = V3(x, y, 118 + 5 * sin(x * 0.07 + 1) * cos(y * 0.05) + 4 * sin(y * 0.11 + x * 0.03))
        q = Part("Form", "Linen", False)
        q.k = kc.Kit("Form", "Linen")
        q.k.box((250, 150, 40), (-20, 0, 50), c=12)
        q.k.ball((190, 74, 62), (-10, 8, 74), 24, 14)            # someone lies there
        q.k.ball((70, 60, 58), (70, 14, 70), 18, 10)
        q.k.box((900, 900, 10), (0, 0, -5), c=0)
        q._take_kit()
        return cloth(P.reshape(-1, 3), grid_quads(cols, rows), np.zeros(cols * rows), 70, [(np.concatenate(q.V), hc.triangles(q.F))], stiff=9, bend=0.35, thick=0.02, mass=0.35, drag=1.0)
    return ad.kept("blanket", fall, (cols, rows, 2)).reshape(cols, rows, 3)


@piece("DreamArena_Bed", "Wood", 5200, 1024)
def bed(p):
    """A bed for someone very large, built like a boat; the head is at -X. 340 long, 230 wide, 250 high at the head."""
    k, H = p.k, p.hurt
    # Head: a stern with a round window, ribs like a fan.
    for i in range(9):
        a = (i - 4) * 13.5
        long = 178 - 1.4 * abs(i - 4) ** 2.2
        if H and i in (2, 6):
            long *= 0.6
        m = T(-150, 0, 58) @ RX(-a) @ RY(-7)
        block(p, (-5, -11.5, 0), (5, 11.5, long), "Wood", M=m, res=2.2, r=2.4, seed=i + 0.7, crack=0.3, shade=0.88 + 0.08 * (i % 2), part=0.1 + 0.09 * i)
        k.lathe([(0, 13), (5, 11.6), (7.2, 6), (5.4, 1), (8, -1), (0, -2)], 24, M=m @ T(0, 0, long), mat="Brass")
    arc = [(-143 - 0.10 * 92, 92 * math.sin(t), 62 + 104 * math.cos(t)) for t in np.linspace(-1.25, 1.25, 25)]
    k.sweep(arc, 5.4, 10, mat="Wood")
    k.sweep([(-141 - 0.10 * 56, 56 * math.sin(t), 60 + 62 * math.cos(t)) for t in np.linspace(-1.4, 1.4, 21)], 4.2, 10, mat="Brass")
    m = T(-139, 0, 128) @ RY(83)
    k.lathe([(25, -3), (30, -3), (31.5, 0), (30, 4), (26, 5), (25, 2)], 56, closed=True, M=m, mat="Brass")
    k.lathe([(26, 0), (0, 2.5)], 40, M=m, mat="Amber" if not H else "Starstone", sh=0.7)
    for i in range(4):
        k.box((50, 2.2, 3), M=m @ RZ(45 * i) @ T(0, 0, 2.4), c=0.5, mat="Brass")
    # Sides like the planks of a hull.
    for s in (-1, 1):
        for r in range(3):
            def plank(u, v, s=s, r=r):
                x = -152 + 306 * u
                w = 92 + 9 * sin(np.clip((x + 152) / 306, 0, 1) * pi) - 26 * np.clip((x - 70) / 90, 0, 1) ** 2
                z = 13 + 17 * (r + v * 1.12) + 12 * np.clip((x - 60) / 100, 0, 1) ** 2 + 6 * np.clip((-x - 60) / 100, 0, 1) ** 2
                return V3(x, s * (w - 5 + 4.4 * r + 2.6 * (1 - v)), z)
            F = plank if s < 0 else (lambda u, v, f=plank: f(1 - u, v))
            p.skin(F, 170, 16, 3.0, "Wood", lift=lambda u, v, P, r=r: 0.5 * np.sin(v * 22 + 4 * pn(P * [0.1, 1, 1], 4, r)) * 0.6 + 0.5 * pn(P * [0.2, 1, 1], 3.4, r) + 0.4 * pn(P, 16, r + 3), lo=(8, 1), wear=1.4,
                   cover=lambda u, v, P: 0.1 + 0.4 * sm(40, 10, P[..., 2]), shade=0.84 + 0.05 * r)
        x = np.linspace(0.01, 0.99, 30)
        rail = V3(-152 + 306 * x, s * (92 + 9 * sin(x * pi) - 26 * np.clip((-82 - 70 + 306 * x - 70 + 82) / 90, 0, 1) ** 2 + 7), 68 + 12 * np.clip((-152 + 306 * x - 60) / 100, 0, 1) ** 2 + 6 * np.clip((152 - 306 * x - 60) / 100, 0, 1) ** 2)
        k.sweep([Vector(q) for q in rail], 4.6, 10, mat="Brass" if False else "Wood", flat=0.75)
    # Foot: a stem with a scroll.
    k.sweep([(150, 0, 6), (162, 0, 26), (168, 0, 58), (170, 0, 92)], [9, 8.5, 7.5, 6.5], 12, mat="Wood")
    k.volute(T(170, 0, 92) @ RX(90) @ RZ(6), 26, 1.35, 0.17, "Wood")
    for s in (-1, 1):
        for x in (-120, 100):
            k.lathe([(0, 0), (10, 0.6), (13, 6), (10, 13), (12, 18), (0, 20)], 26, (x, s * 74, 0), mat="Brass")
    # Mattress, pillows, and the blanket over somebody who is not there.
    k.box((286, 158, 26), (-8, 0, 50), c=9, mat="Linen", sh=0.8)
    for i, (x, y, z, w, turn) in enumerate(((-112, -36, 78, 70, 8), (-110, 38, 79, 66, -10), (-90, 2, 97, 60, 24))):
        def pill(D, w=w, i=i):
            e = 2.9
            r = (np.abs(D[..., 0] / 27) ** e + np.abs(D[..., 1] / (w / 2)) ** e + np.abs(D[..., 2] / 19) ** 2.0) ** (-1 / e)
            Q = D * r[..., None]
            corner = np.abs(Q[..., 0] / 27) * np.abs(Q[..., 1] / (w / 2))
            return dict(h=r + 0.7 * np.sin(corner * 13 + 3 * pn(Q, 12, i)) * sm(0.35, 0.8, corner) - 5.0 * np.exp(-((Q[..., 0] - 2) ** 2 + Q[..., 1] ** 2) / 160) * (Q[..., 2] > 0) + 0.7 * pn(Q, 8, i), shade=0.95, part=0.3 + 0.2 * i)
        q = p.mats.index("Linen") if "Linen" in p.mats else p.slot("Linen")
        def pill2(D, f=pill, q=q):
            got = f(D)
            got["mat"] = np.full(D.shape[:-1], q)
            return got
        p.globe(pill2, 120 if p.hi else 12, 70 if p.hi else 6, (0, 0, 0), M=T(x, y, z) @ RZ(turn) @ RY(-16 if i == 2 else -6))
    G = blanket_cloth()
    G = G.copy()
    G[..., 2] = np.maximum(G[..., 2], 2.0)
    drape(p, G, False, t=1.4, up=1, dense=0.62, inner=ad.NIGHT, seed=4, hem=0.8, cut=holes(4, 0.14, ((0.6, 0.5, 0.2),)) if H else None)


@piece("DreamArena_Stair", "Slate", 4200, 1024)
def stair(p):
    """A turn of a stair out of the observatory, that begins and ends in the air. 270 across, 360 high. Floats: let it bob."""
    k, H = p.k, p.hurt
    n = 17
    for i in range(n):
        if H and i in (5, 6, 11):
            continue
        a = 26 * i - 150
        z = 40 + 15.5 * i
        # A wedge of stone, hollowed by feet.
        r0, r1, half = 13.0, 122 - 9 * abs(math.sin(i * 1.7)), 14.2
        out = [polar(r0, -half), polar(r1, -half * 1.02), polar(r1 + 3, 0), polar(r1, half * 1.02), polar(r0, half)]
        m = RZ(a) @ T(0, 0, z)
        if p.hi:
            def top(u, v, r1=r1):
                r = r0 + (r1 - r0) * u
                b = np.radians((v - 0.5) * 2 * half)
                return V3(r * cos(b), r * sin(b), 6 + 0 * u)
            wornout = lambda u, v, P, i=i: -2.6 * np.exp(-(((u - 0.55) / 0.22) ** 2 + ((v - 0.3) / 0.33) ** 2)) + 0.6 * pn(P, 9, i) + 0.3 * pn(P, 3, i + 2) - 1.6 * (1 - sm(0, 2.2, np.minimum(v, 1 - v) * r1 * 0.5 * 0.5 + 0.2))
            p.skin(top, 64, 30, 1.0, "Slate", lift=wornout, M=m, back=False, wear=1.4, shade=0.95, cover=lambda u, v, P: 0.1 + 0.4 * sm(0.1, 0.5, pn(P, 20, 2)))

            def under(u, v, r1=r1):                            # the broken underside hangs down like a tooth
                r = r0 + (r1 - r0) * u
                b = np.radians((0.5 - v) * 2 * half)
                deep = 9 + 9 * sin(v * pi) * (0.4 + 0.6 * sin(u * pi))
                return V3(r * cos(b), r * sin(b), 5.2 - deep * np.minimum(1, 9 * np.minimum(np.minimum(v, 1 - v), np.minimum(u + 0.02, 1.0 - u))) ** 0.5)
            p.skin(under, 64, 30, 1.0, "Slate", lift=lambda u, v, P, i=i: 1.8 * hc.facets(P, 13, i, 0.12, True) + 0.5 * pn(P, 5, i), M=m, back=False, wear=1.3, shade=0.8)
        else:
            k.plate(out, 14, (0, 0, -1), c=1.0, M=m, mat="Slate")
        # Baluster and rail outside.
        q = m @ Vector((r1 - 7, 0, 5))
        k.lathe([(3.4, 0), (3.6, 2), (1.8, 4), (2.6, 12), (1.6, 24), (1.6, 38), (2.6, 41), (0, 42)], 18, tuple(q), mat="Brass")
    for lo_, hi_ in (((0, 4.4), (7, 10.4), (12, 16)) if H else ((0, 16),)):
        t = np.linspace(lo_, hi_, int(5 * (hi_ - lo_)) + 2)
        k.sweep([polar(113, 26 * s - 150, 40 + 15.5 * s + 47) for s in (t if p.hi else t[::3])], 3.0, 10, mat="Wood")
    # The newel: a fluted post that is broken at both ends.
    k.lathe([(4, 4), (9, 14), (12.5, 24), (12.5, 306), (10, 316), (5, 330), (0, 334)], 40, mat="Slate", lobe=(lambda a, t: 1 + 0.05 * math.cos(a * 12)) if p.hi else None, wear=0.35)
    for z in (60, 150, 240):
        k.torus(13.2, 1.8, (0, 0, z), 40, 8, mat="Brass")
    # A cloth caught on the rail, and pieces that fell with it and stay with it.
    P = lambda u, v: V3(*[f(np.radians(26 * (9 + 1.5 * u) - 150)) * (116 + 3 * sin(v * 5 + 9 * u) + 4 * sin(u * 22) * v) for f in (cos, sin)], 40 + 15.5 * (9 + 1.5 * u) + 49 - 92 * v * (0.7 + 0.3 * sin(u * 9)))
    p.skin(lambda u, v: P(1 - u, v), 90, 80, 0.8, "Linen", rim=0.4, lo=(7, 5), inner=ad.NIGHT, cut=holes(4, 0.0, low=(1, 0.1)), lift=lambda u, v, P: 0.3 * pn(P, 7, 2), wear=0.5)
    rnd = random.Random(6)
    for i in range(9):
        s = rnd.uniform(5, 13)
        a, r, z = rnd.uniform(0, 360), rnd.uniform(40, 120), rnd.uniform(8, 60) if i % 2 else rnd.uniform(300, 350)
        block(p, (-s, -s * 0.8, -s * 0.5), (s, s * 0.8, s * 0.5), "Slate", M=T(*polar(r, a, z)) @ RX(rnd.uniform(0, 90)) @ RZ(rnd.uniform(0, 90)), seed=i + 30.1, res=1.3, bites=1.6)


def curtain(p, a, b, z1, long, seed, tie=None, blow=0.0, M=None, mat="Linen", inner=None, H=False):
    """A curtain between a and b (y), hanging from z1. tie: (v, how far it is pulled to b's side)."""
    def fn(u, v):
        y = a + (b - a) * u
        x = 4.6 * sin(u * 44 + 1.2 * sin(v * 5 + seed)) * (1 - 0.35 * v) + 2.0 * sin(u * 87 + seed) * (1 - v)
        if tie:
            t, pull = tie
            near = np.exp(-((v - t) / 0.24) ** 2)
            y = y + (b - y) * pull * (near + 0.55 * np.where(v > t, 1 - near, 0))
            x = x + 5 * near * sin(u * 9)
        x = x + blow * v ** 1.6 * (0.7 + 0.3 * sin(u * 7 + v * 5)) + blow * 0.18 * sin(v * 9 + u * 4) * v
        z = z1 - long * v + blow * 0.35 * v ** 2
        return V3(x, y, z)
    F = (lambda u, v: fn(1 - u, v)) if a < b else fn
    p.skin(F, 170, 110, 0.9, mat, rim=0.4, M=M, lo=(18, 8), inner=inner, wear=0.5, cut=holes(seed, 0.12 if H else -0.35, low=(1, 0.14 if H else 0.02)), lift=lambda u, v, P: 0.3 * pn(P * [1, 1, 0.4], 7, seed))


@piece("DreamArena_Door", "Bone", 4200, 1024)
def arena_door(p):
    """A doorway that stands alone, 300 high, and holds a piece of night. One comes out of it towards +X."""
    k, H = p.k, p.hurt
    block(p, (-46, -100, 0), (62, 100, 12), "Slate", seed=1.6, res=2.0, cover=0.25)
    block(p, (-38, -88, 11), (44, 88, 23), "Slate", seed=2.6, res=2.0, cover=0.15)
    for s in (-1, 1):
        for i in range(7):
            if H and s > 0 and i in (3,):
                continue
            z = 23 + 29 * i
            turn = (i * 37 % 7 - 3) * 0.7
            block(p, (-17 - 2 * (i % 2), 58, 0), (17 + 2 * (i % 2), 84 + 3 * (i % 2), 28.4), "Bone", M=T(0, 0, z) @ (RZ(0) if s > 0 else RZ(180)) @ RZ(turn), seed=i + 7 * s + 20.3, res=1.9, r=2.4, cover=0.15)
    for i in range(9):
        a = -80 + 20 * i
        if H and i in (6, 7):
            continue
        m = T(0, 0, 222) @ RX(-a)
        key = i == 4
        block(p, (-17 - 4 * key, -13.0, 56), (17 + 4 * key, 13.0, 84 + 9 * key), "Bone", M=m, seed=i + 50.3, res=1.9, r=2.4, cover=0.12)
    # The night in it, with stars that have depth.
    out = [(-60, 23), (-60, 222)] + [(-60 * math.cos(t), 222 + 60 * math.sin(t)) for t in np.linspace(0.12, pi - 0.12, 17)] + [(60, 222), (60, 23)]
    k.plate([(y, z) for y, z in out], 1.2, M=T(-8, 0, 0) @ RZ(90) @ RX(90), mat="Starstone", sh=1.0)
    rnd = random.Random(12)
    for i in range(46 if p.hi else 12):
        y, z, r = rnd.uniform(-52, 52), rnd.uniform(40, 262), rnd.uniform(0.7, 2.3)
        if z > 222 and math.hypot(y, z - 222) > 52:
            continue
        k.ball(2 * r, (-5 + 9 * rnd.random(), y, z), 8, 6, mat="Glow", sh=1.0)
    p.skin(lambda u, v: V3(-4 + 5 * sin(u * 9), -56 + 112 * u, 60 + 90 * u + 40 * (v - 0.5) + 14 * sin(u * 5)), 60, 16, 0.1, "Veil", back=False, lo=(8, 3), part=0.0,
           shade=lambda u, v, P: np.clip(sin(u * pi) * sin(v * pi) ** 1.5 * (0.6 + 0.6 * pn(P, 16, 2)), 0, 1))
    # A moon over the keystone, asleep.
    m = T(20, 0, 300 if False else 296) @ RY(80)
    k.crescent(m @ RZ(200), 19, 13, 6, "Brass", 64)
    # Curtains, held back on one side.
    k.sweep([(24, y, 226) for y in np.linspace(-92, 92, 9)], 2.4, 10, mat="Brass")
    for s in (-1, 1):
        k.ball(8, (24, s * 94, 226), 16, 10, mat="Brass")
    curtain(p, -6, -90, 224, 196, 3, (0.55, 0.62), 4, T(24, 0, 0), "Linen", ad.NIGHT, H)
    curtain(p, 40, 90, 224, 200, 7, (0.60, 0.45), 9, T(24, 0, 0), "Linen", ad.NIGHT, H)
    k.rope([Vector((24 + 9 * math.cos(t), -74 + 13 * math.sin(t), 116 + 3 * math.cos(t))) for t in np.linspace(0, TAU, 24)], 2.0, "Brass" if False else "Linen")


@piece("DreamArena_Window", "Slate", 3600, 1024)
def arena_window(p):
    """A tall window without a wall. 310 high; the wind of another floor comes through it towards +X."""
    k, H = p.k, p.hurt
    hw, spring_, foot = 62.0, 190.0, 40.0
    for i in range(5):
        block(p, (-19, -84 + 34 * i, 0), (19, -51 + 34 * i, 24 + (5 if i % 2 else 0)), "Slate", seed=i + 0.4, res=1.8, cover=0.3, bites=1.4)
    block(p, (-24, -80, 26), (26, 80, 40), "Slate", seed=9.1, res=1.8, cover=0.2)
    for s in (-1, 1):
        for i in range(6):
            if H and s < 0 and i in (4, 5):
                continue
            block(p, (-13 - 2 * (i % 2), s * hw if s > 0 else -hw - 21, 0), (13 + 2 * (i % 2), hw + 21 if s > 0 else -hw, 24.4), "Slate", M=T(0, 0, foot + 25 * i), seed=i + 11 * s + 31.7, res=1.6, cover=0.15)
    for i in range(8):                                         # a pointed arch of two arms
        s = 1 if i < 4 else -1
        if H and i in (6, 7, 5):
            continue
        a0 = 15 * (i % 4) + 7.5
        c = -s * hw * 0.5
        R = hw * 1.5
        m = T(0, c, spring_) @ RX((90 - a0) * -s)
        block(p, (-13, -13.6, R), (13, 13.6, R + 21), "Slate", M=m, seed=i + 60.2, res=1.6, cover=0.12)
    # Lead bars and panes, half of them gone.
    def inside(y, z):
        if z < spring_:
            return abs(y) < hw - 1
        return math.hypot(abs(y) + hw * 0.5, z - spring_) < hw * 1.5 - 1
    for j in range(-2, 3):
        y = j * 22
        z1 = spring_ + math.sqrt(max(0, (hw * 1.5) ** 2 - (abs(y) + hw * 0.5) ** 2))
        if H and j in (-1, 0):
            z1 -= 90
        k.sweep([(0, y + (6 * math.sin(t * 3) if H else 0), foot + (z1 - foot) * t) for t in np.linspace(0, 1, 9)], 1.8, 8, mat="Rust")
    for i in range(7):
        z = foot + 28 * i + 14
        w = hw if z < spring_ else hw * 1.5 * math.sqrt(max(0, 1 - ((z - spring_) / (hw * 1.5)) ** 2)) - hw * 0.5
        if H and i in (4, 5):
            continue
        k.sweep([(0, -w + 2 * w * t, z) for t in (0, 0.5, 1)], 1.6, 8, mat="Rust")
    rnd = random.Random(21)
    for j in range(-3, 3):
        for i in range(-1, 8):
            y0, z0 = j * 22 + 1.4, foot + 28 * i + 15.4
            if rnd.random() < (0.42 if not H else 0.72) or not all(inside(y0 + a, z0 + b) for a in (0, 19) for b in (0, 25)) or z0 < foot:
                continue
            mat = rnd.choice(("Glass", "Glass", "Ice", "Amber"))
            k.plate([(0, 0), (19.2, 0), (19.2, 25.2), (0, 25.2)], 0.8, M=T(0, y0, z0) @ RZ(90) @ RX(90), mat=mat, sh=0.55 if mat == "Amber" else 0.75)
            if False:
                p.dent((0, 0, 0), 1, (0, 0, 0))
    # Curtains blown into the room.
    k.sweep([(17, y, 262) for y in np.linspace(-88, 88, 9)], 2.2, 10, mat="Brass")
    for s in (-1, 1):
        k.tongue([Vector((17, s * 86, 262)), Vector((17, s * 94, 262)), Vector((17, s * 104, 262))], (3.0, 4.0, 0.4), 1.0, "Brass", up=(1, 0, 0))
    curtain(p, -84, -18, 260, 226, 5, None, 66, T(17, 0, 0), "Linen", None, H)
    curtain(p, 84, 30, 260, 214, 9, None, 92, T(17, 0, 0), "Linen", None, H)


@piece("DreamArena_Pool", "Linen", 3600, 1024, collision="Off", pivot="Centre", cage=4.0, reach=30.0)
def pool(p):
    """A place where the floor is asleep: rings of folded cloth round a disc of night. 400 across, at most 14 high; one walks over it."""
    H = p.hurt
    k = p.k

    def rings(U, W):
        r, a = np.hypot(U, W), np.arctan2(W, U)
        P = V3(U, W, 0)
        warp = r + 9 * pn(P, 70, 2) + 5 * sin(a * 3 + r * 0.03) + 4 * pn(P, 26, 4)
        ph = warp / 17.5 + a / TAU * 2
        f = ph % 1.0
        h = 7.5 * (1 - f) ** 1.2 * sm(0, 0.14, f)
        cross = 1.7 * sin(a * 40 + 6 * pn(P, 40, 7) + r * 0.06) * sm(96, 120, r)
        edge = sm(200, 178, r + 9 * pn(V3(a * 4, 0, 0), 1.0, 3)) * sm(82, 100, r)
        h = (h + cross + 3.0) * edge + 0.35 * pn(P, 6, 5)
        if H:
            h = h - 3.5 * np.clip(pn(P, 40, 9), 0, 1)
        return dict(h=h + 0.4, keep=(r < 199) & (r > 84), shade=0.78 + 0.22 * sm(0, 5, h), wear=0.5)
    p.field("z", -199.4, 199.4, -199.4, 199.4, 1.35 if p.hi else 2.0, rings, mat="Linen")

    def night(U, W):
        r = np.hypot(U, W)
        P = V3(U, W, 0)
        h = 1.1 + 0.5 * np.sin(r * 0.33 + 1.5 * pn(P, 30, 3)) * sm(0, 30, r) + 0.2 * pn(P, 9, 2)
        if H:
            h = h - 1.8 * hc.cracks(P, 34, 5.0, 2.0, 1.0)
        return dict(h=h, keep=r < 97, shade=1.0, wear=0.4)
    p.field("z", -100, 100, -100, 100, 1.5 if p.hi else 3.0, night, mat="Starstone")
    rnd = random.Random(31)
    for i in range(34 if p.hi else 12):
        a, r = rnd.uniform(0, 360), 90 * math.sqrt(rnd.random())
        s = rnd.uniform(1.0, 3.2)
        q = Vector(polar(r, a, 1.8))
        k.ball((s, s, s * 0.6), tuple(q), 8, 6, mat="Glow", sh=1.0)
        if i % 4 == 0 and p.hi:
            for j in range(4):
                b = math.radians(90 * j + 20)
                k.tongue([q, q + Vector((math.cos(b), math.sin(b), 0)) * s * 1.6, q + Vector((math.cos(b), math.sin(b), 0)) * s * 3.4], (0.6, 0.4, 0.06), 0.5, "Glow", up=(0, 0, 1), sh=0.9)


def drift_cloth():
    cols, rows = 150, 96

    def fall():
        x, y = np.meshgrid(np.linspace(-96, 96, rows), np.linspace(-190, 190, cols))
        P = V3(x, y, 112 + 6 * sin(y * 0.06) + 4 * sin(x * 0.09 + y * 0.03))
        q = Part("Form", "Linen", False)
        q.k = kc.Kit("Form", "Linen")
        for s, at in (((90, 150, 130), (0, -60, 8)), ((80, 130, 96), (6, 50, 6)), ((60, 90, 70), (-8, 118, 0)), ((40, 40, 150), (2, -18, 20)), ((700, 700, 10), (0, 0, -5))):
            if s[0] > 600:
                q.k.box(s, at, c=0)
            else:
                q.k.ball(s, at, 22, 12)
        q._take_kit()
        return cloth(P.reshape(-1, 3), grid_quads(cols, rows)[:, ::-1], np.zeros(cols * rows), 74, [(np.concatenate(q.V), hc.triangles(q.F))], stiff=8, bend=0.25, thick=0.02, mass=0.35, drag=1.0)
    return ad.kept("drift", fall, (cols, rows, 3)).reshape(cols, rows, 3)


@piece("DreamArena_Drift", "Linen", 3200, 1024, cage=5.0)
def drift(p):
    """Bedclothes that have drifted together like snow: a low wall to stand behind, 330 along Y, 100 high. Things of other floors stick in it."""
    k, H = p.k, p.hurt
    G = drift_cloth().copy()
    G[..., 2] = np.maximum(G[..., 2], 1.0)
    G[..., 0] = np.clip(G[..., 0], -92, 92)
    G[..., 1] = np.clip(G[..., 1], -168, 168)
    drape(p, G, False, t=1.4, up=1, seed=6, inner=ad.NIGHT, hem=0.8, flip=True, cut=holes(6, 0.15, ((0.4, 0.5, 0.2), (0.75, 0.5, 0.15))) if H else None)
    # A chair, sunk to its seat.
    m = T(4, 62, 44) @ RZ(28) @ RX(18) @ RY(-10)
    for sx in (-1, 1):
        for sy in (-1, 1):
            k.lathe([(2.2, -34), (2.8, -20), (2.0, -16), (3.0, -4), (2.8, 0)], 14, M=m @ T(sx * 17, sy * 17, 0), mat="Wood")
    k.box((42, 42, 4), M=m, c=1.2, mat="Wood")
    for sy in (-1, 1):
        k.sweep([m @ Vector(q) for q in ((-19, sy * 17, 0), (-22, sy * 17.5, 26), (-27, sy * 15, 52))], [2.6, 2.4, 2.0], 10, mat="Wood")
    for z in (22, 36, 49):
        k.box((2.4, 32, 6), (-21.5 - 0.15 * z * 0.7, 0, z), c=0.8, M=m, mat="Wood")
    # A clock face, half under.
    m = T(37, -82, 66) @ RZ(-24) @ RY(52)
    k.lathe([(29, -5), (32, -3), (33, 1), (30, 5), (27.5, 4), (27, 1)], 56, closed=True, M=m, mat="Brass")
    k.lathe([(27.5, 0), (25, 0.3), (18, 0.6), (9, 0.9), (0, 1)], 44, M=m, mat="Shell", sh=1.0, wear=1.0)
    k.ticks(23, 12, (4, 1.6, 0.8), 1.2, M=m, long_every=3, mat="Slate", sh=0.3)
    for t, l, w in ((70, 20, 1.3), (190, 13, 2.0)):
        k.plate([(-4, -w), (l * 0.8, -w * 0.7), (l, 0), (l * 0.8, w * 0.7), (-4, w)], 0.7, (0, 0, 2.4), M=m @ RZ(t), mat="Slate", sh=0.3)
    # An oar.
    k.sweep([(-30, -10, 20), (-14, 6, 90), (0, 20, 150)], 2.4, 10, mat="Wood")
    k.tongue([Vector((0, 20, 150)), Vector((6, 26, 176)), Vector((12, 32, 204))], (3.0, 9.0, 5.0), 0.25, "Wood", up=(0, 1, 0))


# ================================================================ Tokens: small, seen in the hand, on the floor and on the shelf

@piece("Token_MayorSeal", "Brass", 1400, 512, pivot="Centre", collision="Off", reach=8.0)
def seal(p):
    """His seal of office: a tram bell with a hat for a handle, on a ribbon. 36 high, hangs and turns about Z."""
    k, H = p.k, p.hurt
    k.lathe([(0, -9.0), (4, -9.2), (7.4, -10), (10.6, -12.4), (11.0, -12.0), (10.2, -9), (8.8, -4.6), (6.4, -1.6), (3.2, -0.2), (2.6, 0.4), (0, 0.6)], 64, mat="Brass")
    if p.hi:
        for r, z in ((10.1, -8.8), (9.3, -6.0)):
            k.torus(r, 0.35, (0, 0, z), 60, 8, mat="Brass")
        for i in range(10):
            m = RZ(36 * i) @ T(9.75, 0, -7.4) @ RY(72)
            k.lathe([(0.9, 0), (0.7, 0.4), (0, 0.6)], 10, M=m, mat="Steel")
    k.ball(3.2, (0, 0, -12.2), 14, 10, mat="Steel")
    # Handle: his hat, the tower with four lit dials.
    k.lathe([(6.4, 1.2), (7.0, 1.7), (6.4, 2.2), (3.9, 2.3), (4.0, 3.0), (4.7, 10.8), (5.4, 11.4), (5.4, 12.2), (3.6, 13.6), (0, 13.9)], 8 if not p.hi else 48, mat="Slate", lobe=(lambda a, t: float(am.octagon(np.array(a))) if t > 0.3 else 1.0) if p.hi else None, wear=0.8)
    k.lathe([(4.25, 3.0), (4.45, 3.2), (4.5, 4.4), (4.3, 4.6)], 32, mat="Cloth")
    for i in range(4):
        m = RZ(90 * i) @ T(4.5, 0, 7.6) @ RY(86)
        k.lathe([(1.7, 0), (2.1, 0.1), (2.1, 0.5), (1.7, 0.6)], 26, closed=True, M=m, mat="Brass")
        k.lathe([(1.8, 0.2), (0, 0.3)], 20, M=m, mat="Amber", sh=0.8)
        k.box((1.3, 0.22, 0.2), (0.45, 0, 0.4), c=0, M=m @ RZ(200), mat="Slate", sh=0.2)
        k.box((0.9, 0.3, 0.2), (0.3, 0, 0.4), c=0, M=m @ RZ(80), mat="Slate", sh=0.2)
    k.lathe([(3.3, 13.4), (3.5, 13.8), (3.3, 14.2), (0, 14.3)], 30, mat="Brass")
    k.lathe([(2.9, 14.25), (0, 14.5)], 24, mat="Amber", sh=0.8)
    k.torus(1.8, 0.4, seg=22, sides=8, M=T(0, 0, 16.2) @ RX(90), mat="Brass")
    for s in (-1, 1):
        p.skin(lambda u, v, s=s: V3(1.4 * (u - 0.5) * 2 + 0.8 * sin(v * 5 + s) , s * (0.5 + 9.5 * v ** 0.8 - 2.2 * v ** 3), 17.8 + 1.6 * sin(v * 3.0) - 21 * v ** 2), 12, 50, 0.3, "Cloth", lo=(1, 6), wear=0.7, rim=0.1, wide=0.5,
               cut=lambda u, v: 1.0 - v - 0.10 * (1 - np.abs(2 * u - 1)))


@piece("Token_DreamPearl", "Shell", 1600, 512, pivot="Centre", collision="Off", reach=8.0)
def pearl(p):
    """A pearl that sleeps, in a knot of cloth. 34 across; the face looks to +X and a little up."""
    k, H = p.k, p.hurt
    M = RY(-28)
    s = 15.0 / ad.FACE_H
    lie = np.array(RX(90).to_3x3())                              # the poles of the ball lie at the ears

    def globe(D):
        R = 13.0
        D = D @ lie.T
        Y, Z = D[..., 1] * R / s * 1.05, D[..., 2] * R / s * 1.05
        on = sm(0.1, 0.5, D[..., 0])
        return dict(h=R + ad.features(Y, Z) * s * 0.85 * on + 0.05 * pn(D * R, 3, 1), shade=np.where(on > 0.5, 1.0 - 0.3 * np.exp(-((Z - (5.2 + ad.lid_line((np.abs(Y) - 15) / 9.6))) / 0.8) ** 2) * (np.abs(np.abs(Y) - 15) < 9.6), 1.0), wear=-1.66)
    p.globe(globe, 300 if p.hi else 26, 190 if p.hi else 16, M=M @ RX(90))
    for i in range(3):                                         # three bands of cloth that cross behind
        tilt = RX((0, 58, -58)[i]) if i else RZ(0)

        def band(u, v, tilt=tilt, i=i):
            a = TAU * u
            w = 4.4 + 1.6 * sin(a * 2 + i)
            z = (v - 0.5) * 2 * w
            off = -6.5 if i == 0 else -7.5
            r = 14.4 + 0.9 * sin(v * 13 + 2 * sin(a * 3 + i)) + 0.4 * i
            q = V3(off * 0 + r * cos(a), r * sin(a), z)
            q = q @ np.array((RY(82 if i == 0 else 76) @ RX(0)).to_3x3()).T
            q = q @ np.array(RX((0, 24, -24)[i]).to_3x3()).T
            return q + np.array([off, 0, 0])
        p.skin(band, 150, 22, 0.5, "Linen", wrap=True, rim=0.25, wide=0.9, M=M, lo=(18, 2), wear=0.6, inner=ad.NIGHT, lift=lambda u, v, P: 0.18 * pn(P, 3, 2))
    k.ball((8, 9, 9), tuple(M @ Vector((-15.5, 0, 0))), 24, 16, mat="Linen", bump=(lambda d: 1 + 0.10 * math.sin(9 * d.y + 5 * d.z)) if p.hi else None)
    for q in (-1, 1):
        p.skin(lambda u, v, q=q: V3(-16 - 5 * v + 1.2 * sin(v * 6), q * (1.0 + 8 * v) + (u - 0.5) * (3.5 + 4 * v), -1 - 13 * v ** 1.4 + 1.0 * sin(u * 9 + q)), 20, 40, 0.4, "Linen", M=M, lo=(2, 4), wear=0.6, inner=ad.NIGHT,
               cut=lambda u, v: 1.0 - v - 0.1 * np.abs(sin(u * 12)))
    for q in (-1, 1):
        k.lathe([(2.6, -0.6), (2.8, 0.2), (1.8, 0.9), (1.4, 0.5), (0, 0.7)], 24, M=M @ T(0, q * 12.9, 0) @ RX(-90 * q), mat="Brass")
    for i in range(5):
        a = 72 * i
        k.ball(1.0, tuple(M @ Vector((1.0, 15.9 * math.cos(math.radians(a)), 15.9 * math.sin(math.radians(a))))), 8, 6, mat="Glow", sh=1.0)


def main():
    args = bc.run(SPECS)
    shots = [s for s in args.shots.split(",") if s]
    if not shots:
        return
    tmp = os.environ.get("GLOAM_SHOTS", bc.CACHE)
    floor = bc.ground()
    groups = {"mayor": [n for n in SPECS if "MayorArena" in n and "Cap" not in n], "dream": [n for n in SPECS if "DreamArena" in n], "token": [n for n in SPECS if "Token" in n]}
    for shot in shots:                                         # e.g. mayor, dream_Hurt, token, mayor_light
        group, _, state = shot.partition("_")
        light = state.endswith("light")
        state = "_Hurt" if state.startswith("Hurt") else ""
        for name in groups[group]:
            obj = bc.from_blend(name + state + ("" if light else "_HD"))
            if obj is None:
                continue
            objs = [obj]
            if name.endswith("WindPost"):
                cap = bc.from_blend("SM_MayorArena_WindPostCap" + state + ("" if light else "_HD"))
                if cap:
                    cap.matrix_world = T(0, 0, 150)
                    objs.append(cap)
            if light:
                for o in objs:
                    bc.with_pictures(o, o.name.split(".")[0])
            bc.picture(objs + ([floor] if group != "token" else []), os.path.join(tmp, "%s_%s.png" % (shot, name.split("_")[-1])), yaw=-38, pitch=44 if group != "token" else 24, width=560, height=560, samples=args.samples)
            for o in objs:
                bpy.data.objects.remove(o)


if __name__ == "__main__":
    main()
