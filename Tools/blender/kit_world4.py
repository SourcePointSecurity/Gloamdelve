"""World art of round four: Bellglass Town, the Sleeper, eight things to use and the hazards of both regions.
One function per mesh in GloamMeshListWorld4.inl. Built by make_kit4.py. See Docs/DESIGN_REGIONS.md.

Shape language, so a room reads at a glance from 15 metres:
  Town    a dry town under glass: pillowed setts, cream plaster, round-topped windows with light behind them, slate eaves,
          striped cloth. What looks alive is painted tin or wax, with seams and rivets that show
  Maw     the inside of something asleep: long folds, pale ribs, cushions that press against each other, no straight line and no
          sharp edge. Whatever is square was swallowed: planks, a boot, a wheel. Honey light comes from within, never from a flame
Nothing drips and nothing is torn: the Sleeper is well, and it is not hurt.
"""
import math

from mathutils import Vector

from kit_common import (RX, RY, RZ, SC, T, aim, arc_band, curve, lerp, polar, round_rect, smooth01, table, wob)  # noqa: F401
from kit_world import bed, drum, lamp_core
from kit_world2 import cockle, gauge, hold, lump, pipe, wheel
from kit_world3 import beam, board, hung_lamp, key, page, rope, toothed


# ---------------------------------------------------------------- Shared pieces

def face(x, y=0.0, z=0.0):
    """For plate(): draws a flat outline (along Y, upwards) on a wall that looks to +X."""
    return T(x, y, z) @ RZ(90) @ RX(90)


def arch(w, h, n=8):
    """Outline of a window with a round top, standing on 0."""
    r = w / 2
    return [(-r, 0), (r, 0)] + [(r * math.cos(math.pi * i / n), h - r + r * math.sin(math.pi * i / n)) for i in range(n + 1)]


def setts(k, x0, x1, y0, y1, nx, ny, mat="Slate", gap=1.8, c=3.0, thick=9.0, drop=0.0, bond=True):
    """Pillowed paving stones in rows along X. Rows begin with a half stone by turns, and every row ends flush."""
    dx, dy = (x1 - x0) / nx, (y1 - y0) / ny
    for j in range(ny):
        cuts = [x0 + dx * i for i in range(nx + 1)]
        if bond and j % 2:
            cuts = [x0] + [x0 + dx * (i + 0.5) for i in range(nx)] + [x1]
        for a, b in zip(cuts, cuts[1:]):
            rim = a <= -199 or b >= 199 or y0 + dy * j <= -199 or y0 + dy * (j + 1) >= 199
            low = drop + (0.0 if rim else k.rng.choice((0, 0, 0.3, 0.7, 1.1)))
            k.box((b - a - (gap if b - a > 30 else gap * 0.8), dy - gap, thick), ((a + b) / 2, y0 + dy * (j + 0.5), -thick / 2 - low), c=c, mat=mat, sh=k.rng.uniform(0.74, 1.0), ang=62)


def window(k, y, z, w, h, lit=True, shut=True, x=16.0, flowers=False):
    """A round-topped window in plaster: frame, cross bars, shutters, a sill, sometimes tin flowers."""
    k.plate(arch(w + 9, h + 5), 5, M=face(x, y, z - 2), c=1.2, mat="Shell", sh=0.95)
    k.plate(arch(w, h), 5.6, M=face(x + 0.3, y, z), c=0.6, mat="Amber" if lit else "Glass", sh=0.62 if lit else 0.35)
    k.box((2.2, 2.4, h - 1), (x + 3.4, y, z + h / 2 - 0.5), c=0.4, mat="Wood", sh=0.7)
    for f in (0.34, 0.66):
        k.box((2.2, w, 2.2), (x + 3.4, y, z + h * f), c=0.4, mat="Wood", sh=0.7)
    k.box((8, w + 13, 4), (x + 1.5, y, z - 3), c=1.0, mat="Slate", sh=0.95)
    if shut:
        for s in (-1, 1):
            m = T(x + 2.6, y + s * (w * 0.75 + 5), z)
            k.box((2.4, w * 0.48, h * 0.86), M=m @ T(0, 0, h * 0.43), c=0.7, mat="Kelp", sh=0.95)
            for i in range(6):
                k.box((1.4, w * 0.36, h * 0.07), M=m @ T(1.6, 0, h * (0.09 + 0.135 * i)) @ RY(-24), c=0, mat="Kelp", sh=0.72)
    if flowers:
        k.box((7, w * 0.92, 7), (x + 3.0, y, z + 1.6), c=1.0, mat="Brass", sh=0.85)
        for i in range(5):
            tulip(k, x + 3.5, y - w * 0.36 + w * 0.18 * i, z + 4, k.rng.uniform(9, 14), k.rng.choice(("Cloth", "Amber", "Shell")), 2.6)


def tulip(k, x, y, z, h, mat="Cloth", r=4.0, leaves=0):
    """A tin flower on a wire: cup of six points, a rivet where a leaf is fixed."""
    lean = k.rng.uniform(-8, 8)
    m = T(x, y, z) @ RY(lean) @ RX(k.rng.uniform(-8, 8))
    k.tube(max(0.35, r * 0.12), h, M=m, seg=5, mat="Kelp", ang=80)
    k.lathe([(0, 0), (r * 0.7, r * 0.3), (r, r * 1.0), (r * 0.86, r * 1.9), (0, r * 1.2)], 12, M=m @ T(0, 0, h - r * 0.2), mat=mat, ang=50, lobe=lambda a, t: 1 + 0.12 * math.cos(6 * a) * t)
    for i in range(leaves):
        a = k.rng.uniform(0, 360)
        k.sheet(lambda u, v: ((0.6 + v * r * 1.7), (u - 0.5) * r * 1.3 * math.sin(math.pi * min(1, v + 0.12)), h * 0.18 + h * 0.62 * v - r * 0.8 * v * v * v), 2, 4, t=0.5, M=m @ RZ(a), mat="Kelp", sh=0.95)


def striped(k, fn, bands, nu, nv, t=1.0, mats=("Linen", "Cloth"), **kw):
    """Cloth in stripes: fn(u, v) is the whole piece, u goes across the stripes."""
    for i in range(bands):
        k.sheet(lambda u, v, i=i: fn((i + u) / bands, v), nu, nv, t=t, mat=mats[i % len(mats)], wear=0.0, sh=0.98, part=0.0, **kw)


def eaves(k, z0=276.0, z1=320.0, rows=3):
    """Slates over the top of a town wall, with a gutter under them."""
    k.box((34, 400, 8), (-2, 0, z0 + 2), c=1.6, mat="Wood", sh=0.85)
    for i in range(12):
        k.box((9, 7, 9), (13, -183.4 + 33.33 * i, z0 - 4), c=1.2, mat="Wood", sh=0.9)
    for j in range(rows):
        t = j / rows
        n = 14
        for i in range(n + (j % 2)):
            y0, y1 = -200 + 400 / n * (i - 0.5 * (j % 2)), -200 + 400 / n * (i + 1 - 0.5 * (j % 2))
            y0, y1 = max(-200, y0), min(200, y1)
            k.box((21, y1 - y0 - 0.9, 2.6), M=T(lerp(13.5, -8, t), (y0 + y1) / 2, lerp(z0 + 10, z1 - 9, t)) @ RY(39 + k.rng.uniform(-1.5, 1.5)), c=0.6, mat="Slate", sh=k.rng.uniform(0.74, 1.0))
    k.tube(5.0, 400, M=T(-15, 200, z1 - 5) @ RX(90), seg=10, mat="Slate", ang=50)
    k.sweep([(17.5, -200, z0 + 6), (17.5, 200, z0 + 6)], 2.5, 8, mat="Brass", sh=0.8)


# ---------------------------------------------------------------- Bellglass Town

def SM_Town_Floor(k):
    """Setts worn round by feet that no longer come, dry, with sand between them."""
    k.tile = True
    bed(k, "Silt", depth=-3.0, bumps=0.9, n=10)
    setts(k, -200, 200, -200, 200, 8, 10)
    k.box((2, 2, 1), (0, 0, -0.5), c=0, mat="Slate")
    k.grow = lambda p: 0.35 * smooth01(1.3 * wob(p, 90, 4))


def SM_Town_FloorAlt(k):
    """The square: pale eight-sided flags with dark stones where four of them meet."""
    k.tile = True
    k.box((400, 400, 14), (0, 0, -10.6), c=0, sh=0.32, mat="Silt", part=0.0)
    s = 100.0
    for i in range(4):
        for j in range(4):
            x, y = -150 + s * i, -150 + s * j
            a, b = s / 2 - 0.9, s / 2 - 18
            pts = [(a, -b), (a, b), (b, a), (-b, a), (-a, b), (-a, -b), (-b, -a), (b, -a)]
            inner = i in (1, 2) and j in (1, 2)
            k.plate(pts, 7, (x, y, -3.5 - (k.rng.choice((0, 0.3, 0.6)) if inner else 0)), c=1.3, mat="Shell", sh=k.rng.uniform(0.62, 0.80), ang=40)
            if (i + j) % 2:
                k.ring(24, 2.6, 1.0, (x, y, -0.2), seg=24, mat="Slate", sh=0.85)
    for i in range(5):
        for j in range(5):
            x, y = -200 + s * i, -200 + s * j
            q = 16.4
            pts = [(q, 0), (0, q), (-q, 0), (0, -q)]
            pts = [(max(-200, min(200, x + a)) - x, max(-200, min(200, y + b)) - y) for a, b in pts]
            tidy = [p for n, p in enumerate(pts) if (Vector(p) - Vector(pts[n - 1])).length > 0.5]
            corner = i in (0, 4) and j in (0, 4)
            if corner:
                sx, sy = (1 if i == 0 else -1), (1 if j == 0 else -1)
                tidy = [(0, 0), (sx * q, 0), (0, sy * q)]
            k.plate(tidy, 7, (x, y, -3.7), c=0, mat="Slate", sh=0.9, part=0.0)
    k.grow = lambda p: 0.3 * smooth01(1.3 * wob(p, 80, 2))


def SM_Town_FloorPath(k):
    """A lane: two rows of flags worn hollow by wheels, setts between, a gutter with a brass lip on both sides."""
    k.tile = True
    k.box((400, 400, 8), (0, 0, -16), c=0, sh=0.3, mat="Silt", part=0.0)
    bed(k, "Silt", depth=-3.2, bumps=0.6, n=8)
    setts(k, -200, 200, -38, 38, 10, 3, c=2.6)
    for s in (-1, 1):
        for i in range(5):
            x = -160 + 80 * i
            k.box((78.6, 50, 9), (x, s * 64.5, -4.6 - (0 if i in (0, 4) else k.rng.choice((0, 0.3)))), c=2.0, mat="Shell", sh=k.rng.uniform(0.60, 0.74), ang=50)
        setts(k, -200, 200, min(s * 91, s * 148), max(s * 91, s * 148), 10, 2, c=2.6)
        k.box((400, 5, 9), (0, s * 151.5, -4.7), c=1.0, mat="Slate", sh=0.95)
        k.box((400, 2, 1.0), (0, s * 154.6, -0.6), c=0.2, mat="Brass", sh=0.85)
        k.box((400, 14, 3), (0, s * 162.8, -5.5), c=0, mat="Slate", sh=0.55, part=0.0)
        k.box((400, 28.6, 9), (0, s * 185.3, -4.6), c=1.6, mat="Slate", sh=0.8, part=0.0)
        for x in (-120, 40):                                  # iron grates over the gutter
            for q in range(6):
                k.box((2.6, 14, 2), (x + 6 * q, s * 162.6, -1.4), c=0.4, mat="Steel", sh=0.9)
    k.box((2, 1, 1), (0, 199.5, -0.5), c=0, mat="Slate")


def SM_Town_Wall(k):
    """The front of a house: a stone foot, cream plaster, one window lit and one dark, slates above."""
    k.sill = "Slate"
    k.box((30, 400, 286), (-4, 0, 143), c=0, mat="Shell", sh=lambda p: 0.70 + 0.12 * wob(p, 70, 2), part=0.0)
    for j in range(2):                                        # stones at the foot, larger below
        n = 7 if j == 0 else 8
        cuts = [-200] + [-200 + 400 * (i + (0.5 if j else 1.0) * 1.0) / n for i in range(n)] + [200]
        cuts = sorted(set(round(min(200, c), 2) for c in cuts))
        for a, b in zip(cuts, cuts[1:]):
            k.box((36, b - a - 1.2, 24), (-1 - j * 0.8, (a + b) / 2, 12.5 + 25 * j), c=2.4, mat="Slate", sh=k.rng.uniform(0.76, 1.0), ang=50)
    k.box((37, 400, 5), (-1, 0, 53), c=1.4, mat="Shell", sh=0.95)
    window(k, -92, 92, 62, 118, lit=True, flowers=True, x=11)
    window(k, 96, 92, 62, 118, lit=False, x=11)
    k.box((34, 400, 7), (-1, 0, 238), c=1.8, mat="Shell", sh=0.98)          # string course
    for i in range(20):
        k.box((3, 9, 6), (16.0, -190 + 20 * i, 247), c=0.8, mat="Shell", sh=0.9)
    # Plaster has come off in one place and shows laths.
    for i in range(6):
        k.box((1.6, 34 + 7 * math.sin(i * 2.1), 3.4), (11.6, 4 + 3 * math.sin(i * 1.3), 150 + 7 * i), c=0.3, mat="Wood", sh=k.rng.uniform(0.7, 0.95))
    # A line for post: a brass tube with a little flap.
    k.sweep(curve([(14, 158, 56), (14, 160, 140), (14, 158, 232)], 10), 3.0, 8, mat="Brass", sh=0.85)
    k.box((6, 14, 18), (14, 159, 128), c=1.4, mat="Brass")
    eaves(k)
    hold(k, 200)
    k.grow = lambda p: 0.35 * (1 - smooth01(p.z / 60)) + 0.10 * wob(p, 40, 3)


def SM_Town_WallAlt(k):
    """A shop with nobody in it: a bay of small panes with hats on stands, a door with a bell, a striped awning."""
    k.sill = "Slate"
    k.box((8, 400, 286), (-16, 0, 143), c=0, mat="Wood", sh=0.5, part=0.0)
    k.box((37, 400, 9), (-1, 0, 4.5), c=1.6, mat="Slate", sh=0.9)
    k.box((4, 286, 150), (-9, -50, 130), c=0, mat="Amber", sh=0.42)          # light behind the panes
    k.box((30, 290, 46), (-3, -52, 32), c=1.6, mat="Wood", sh=0.95)          # panelling under the window
    for i in range(5):
        k.box((3, 48, 32), (13, -166 + 57 * i, 32), c=1.4, mat="Kelp", sh=0.85)
    k.box((37, 294, 5), (-1, -52, 57), c=1.4, mat="Wood", sh=1.0)
    for i in range(7):                                        # bars between the panes
        k.box((5, 3.4, 142), (13, -194 + 47.6 * i, 131), c=0.7, mat="Wood", sh=0.9)
    for z in (96, 134, 172):
        k.box((4, 288, 3), (13, -52, z), c=0.6, mat="Wood", sh=0.9)
    for i, y in enumerate((-168, -120, -74, -26, 22, 70)):    # hats, dark against the light
        z = 62 + (20 if i % 2 else 34)
        k.tube(1.4, z - 58, (1, y, 58), seg=6, mat="Brass")
        r = (13, 10, 15, 11, 14, 10)[i]
        k.lathe([(r * 1.45, 0), (r * 1.5, 1), (r * 0.82, 2.4), (r * 0.8, (9, 20, 11, 22, 8, 17)[i]), (r * 0.6, (12, 21, 14, 23, 11, 18)[i]), (0, (12, 21, 14, 23, 11, 18)[i])], 16, (1, y, z), mat=("Cloth", "Slate", "Linen", "Leather", "Cloth", "Kelp")[i], ang=40)
    # Door.
    k.box((26, 10, 226), (-4, 106, 118), c=1.6, mat="Wood", sh=1.0)
    k.box((26, 12, 226), (-4, 194, 118), c=1.6, mat="Wood", sh=1.0)
    k.plate(arch(76, 196), 7, M=face(2, 150, 9), c=1.2, mat="Kelp", sh=0.9)
    k.plate(arch(44, 84), 7.6, M=face(2.4, 150, 104), c=0.6, mat="Amber", sh=0.5)
    k.box((3, 3, 80), (7, 150, 144), c=0.4, mat="Kelp", sh=0.8)
    for z in (32, 66):
        k.box((3, 48, 24), (6.4, 150, z), c=1.2, mat="Kelp", sh=1.0)
    k.ball(6, (9, 121, 90), 10, 7, mat="Brass")
    k.lathe([(7, 0), (6.6, 2), (4.2, 7), (0, 9)], 14, (12, 114, 214), mat="Brass")          # the bell over it
    k.sweep(curve([(4, 114, 230), (12, 114, 232), (12, 114, 222)], 7), 0.9, 6, mat="Steel")
    # Awning, steep because the wall is thin, with a scalloped edge.
    def awn(u, v):
        x, z = lerp(-2, 17.5, min(1, v * 1.35)), lerp(252, 206, min(1, v * 1.35))
        if v > 0.74:
            f = (v - 0.74) / 0.26
            z = lerp(206, 206 - 9 - 6 * abs(math.sin(u * 14 * math.pi)), f)
            x = 17.6
        return (x, lerp(-199, 98, u), z + 1.2 * math.sin(u * 14 * math.pi) ** 2 * (1 - v))
    striped(k, awn, 14, 2, 5)
    k.box((34, 400, 26), (-2, 0, 266), c=2.0, mat="Wood", sh=0.9)
    k.box((3, 210, 15), (16.6, -52, 266), c=1.0, mat="Linen", sh=0.95)        # name board: the letters have been taken away
    for i in range(9):
        k.rivet((18.4, -140 + 22 * i, 266 + 2 * math.sin(i * 2)), (1, 0, 0), 1.5, mat="Brass")
    eaves(k, 280, 320, 2)
    hold(k, 200)
    k.grow = lambda p: 0.3 * (1 - smooth01(p.z / 50))


def SM_Town_WallLow(k):
    """A garden wall with a round coping. Tin flowers stand along the top."""
    k.sill = "Slate"
    k.box((28, 400, 40), (0, 0, 21), c=0, mat="Shell", sh=0.74, part=0.0)
    for a, b in ((-200, -100), (-100, 0), (0, 100), (100, 200)):
        k.box((38, b - a - 1.0, 10), (0, (a + b) / 2, 5), c=2.0, mat="Slate", sh=k.rng.uniform(0.8, 1.0), ang=50)
        k.box((40, b - a - 0.8, 9), (0, (a + b) / 2, 41.5), c=3.0, mat="Slate", sh=k.rng.uniform(0.84, 1.0), ang=50)
        m = (a + b) / 2
        for f in (-1, 1):
            k.plate(round_rect(72, 17, 7), 2.4, M=face(f * 14.6, m, 24), c=0.7, mat="Shell", sh=0.95)
        k.box((17, 66, 6), (0, m, 47.6), c=1.2, mat="Brass", sh=0.8)
        for i in range(5):
            tulip(k, k.rng.uniform(-3, 3), m - 26 + 13 * i, 50, k.rng.uniform(4, 5.8), ("Cloth", "Shell", "Amber", "Cloth", "Linen")[(i + int(m / 50)) % 5], 2.8, leaves=1)
    hold(k, 200)
    k.grow = lambda p: 0.5 * (1 - smooth01(p.z / 34))


def SM_Town_Pillar(k):
    """A round kiosk for bills: layers of paper on a cream drum, a slate cap like a hat."""
    drum(k, 90, 16, 0, 14, mat="Slate", sh=0.95)
    k.lathe([(37, 14), (39, 18), (38, 24), (33, 30), (32, 36), (32, 232), (35, 238), (38, 242), (38, 248), (34, 252)], 32, ang=40, sh=0.85)
    for i in range(13):                                       # bills, some of them peeling
        a0, z = k.rng.uniform(0, 360), k.rng.uniform(48, 170)
        w, h = k.rng.uniform(34, 62), k.rng.uniform(34, 58)
        curl = k.rng.choice((0, 0, 0, 7))
        k.sheet(lambda u, v, a0=a0, z=z, w=w, h=h, curl=curl, i=i: polar(32.6 + 0.12 * i + curl * max(0, v - 0.7) * 3 * u, a0 + (u - 0.5) * w * 1.75, z + h * v), 5, 3, t=0.5, mat=k.rng.choice(("Paper", "Paper", "Linen", "Cloth")), sh=k.rng.uniform(0.72, 1.0), wear=0.0)
        for q in range(3):                                    # a few heavy lines on each, no letters
            k.sheet(lambda u, v, a0=a0, z=z, w=w, h=h, i=i, q=q: polar(33.2 + 0.12 * i, a0 + (u - 0.5) * w * (1.2 - 0.3 * q), z + h * (0.62 - 0.17 * q) + 2.2 * v), 4, 1, t=0.4, mat="Ink", sh=0.9, wear=0.0)
    k.lathe([(45, 250), (45, 255), (41, 259), (24, 276), (13, 292), (8, 302), (5, 306)], 24, mat="Slate", ang=30, lobe=lambda a, t: 1 + 0.018 * math.cos(12 * a))
    for i in range(12):
        k.sweep([polar(45, 30 * i, 256), polar(25, 30 * i, 277.5), polar(9, 30 * i, 303)], 0.9, 5, mat="Brass", sh=0.8)
    k.ball(12, (0, 0, 311), 14, 9, mat="Brass")
    k.tube(1.2, 6, (0, 0, 314), seg=6, mat="Brass")
    k.grow = lambda p: 0.5 * (1 - smooth01(p.z / 60))


def SM_Town_Light(k):
    """A street lamp with a crooked neck; its glass house has the shape of the great bell."""
    k.lathe([(29, 0), (30, 3), (27, 8), (18, 11), (13, 20), (10, 34), (7, 40), (6, 44), (5, 60)], 20, mat="Steel", ang=40, lobe=lambda a, t: 1 + 0.05 * math.cos(8 * a) * (1 - t))
    k.lathe([(5, 58), (7, 62), (7, 66), (4.2, 72), (3.8, 150), (4.8, 154), (3.4, 158)], 12, mat="Steel", ang=50)
    k.sweep(curve([(0, 0, 156), (0, 0, 184), (-6, 0, 205), (0, 0, 216), (10, 0, 212), (12, 0, 203)], 20), [3.4, 3.2, 3.0, 2.6, 2.0], 9, mat="Steel")
    k.sweep(curve([(0, 0, 170), (7, 0, 180), (12, 0, 192), (6, 0, 199), (1, 0, 194)], 14), [1.6, 1.4, 1.0], 7, mat="Brass")
    k.lathe([(0, 202), (5, 201), (15, 192), (17, 188), (16, 186)], 20, (12, 0, 0), mat="Brass", ang=40)
    k.lathe([(15, 187), (15.4, 176), (13, 164), (9, 158), (0, 157)], 20, (12, 0, 0), mat="Amber", ang=80)
    for i in range(6):
        k.sweep([Vector((12, 0, 0)) + Vector(polar(q, 60 * i, z)) for q, z in ((16, 187), (16.3, 176), (13.8, 164), (9, 157))], 0.7, 5, mat="Brass")
    k.lathe([(9.6, 158), (8, 154), (3, 151), (2.4, 147), (0, 145)], 14, (12, 0, 0), mat="Brass")
    # A ring for a ladder and a small sign that swings.
    k.sweep([(0, -15, 140), (0, 15, 140)], 1.7, 7, mat="Steel")
    for s in (-1, 1):
        k.ball(5, (0, s * 15.5, 140), 8, 6, mat="Brass")
    k.box((1.6, 20, 12), (0, 12, 128), c=0.6, mat="Kelp", sh=0.95)
    for y in (6, 18):
        k.box((0.8, 0.8, 7), (0, y, 136), c=0, mat="Steel")


def SM_Town_Big(k):
    """A market stall, still open: wax fruit in slanting trays, scales, a striped roof on four turned posts."""
    for x in (-112, 112):
        for y in (-84, 84):
            k.lathe([(6, 0), (7, 3), (4.6, 10), (5.2, 60), (6.2, 64), (4.4, 70), (4.4, 186 if x < 0 else 160)], 12, (x, y, 0), mat="Wood", ang=50, sh=0.95)
    k.box((236, 178, 8), (0, 0, 60), c=1.6, mat="Wood", sh=0.8)
    for i in range(6):
        k.box((39, 5, 44), (-98 + 39.2 * i, -86, 36), c=1.0, mat="Wood", sh=k.rng.uniform(0.76, 1.0))
        k.box((39, 5, 44), (-98 + 39.2 * i, 86, 36), c=1.0, mat="Wood", sh=k.rng.uniform(0.76, 1.0))
    for i in range(4):
        k.box((5, 42, 44), (114, -66 + 44 * i, 36), c=1.0, mat="Wood", sh=k.rng.uniform(0.76, 1.0))
    for n, (y, mat) in enumerate(((-58, "Amber"), (0, "Cloth"), (58, "Kelp"))):       # trays that lean to the buyer
        m = T(44, y, 82) @ RY(20)
        k.box((112, 52, 4), M=m, c=0.8, mat="Wood", sh=0.7)
        for s in (-1, 1):
            k.box((112, 3, 14), M=m @ T(0, s * 26, 6), c=0.6, mat="Wood", sh=0.95)
            k.box((3, 52, 14), M=m @ T(s * 55, 0, 6), c=0.6, mat="Wood", sh=0.95)
        for i in range(6):
            for j in range(3):
                q = (i + 0.5) * 17.4 - 52 + (4 if j % 2 else 0)
                k.lathe([(0, 0), (6, 2), (7.6, 7), (6, 12), (1.4, 14.4), (0, 13.4)], 9, M=m @ T(q, -16 + 16 * j, 2 + k.rng.uniform(0, 2)) @ RX(k.rng.uniform(-25, 25)), mat=mat, sh=k.rng.uniform(0.55, 0.85), ang=80)
    k.tube(2, 46, (-66, 40, 64), seg=8, mat="Brass")            # scales
    k.lathe([(12, 0), (13, 2), (4, 5)], 14, (-66, 40, 64), mat="Brass")
    k.box((3, 62, 3), M=T(-66, 40, 108) @ RX(7), c=0.7, mat="Brass")
    for s in (-1, 1):
        z = 108 - s * 3.7
        for a in (0, 120, 240):
            q = polar(9, a)
            k.sweep([(-66, 40 + s * 29, z), (-66 + q[0], 40 + s * 29 + q[1], z - 22)], 0.5, 4, mat="Steel")
        k.lathe([(0, -4), (8, -2.6), (11, 1), (10, 1), (0, -2.6)], 14, (-66, 40 + s * 29, z - 22), mat="Brass")
    k.box((34, 46, 40), (-70, -44, 84), c=2, mat="Wood", sh=0.8)                 # a till
    k.box((36, 48, 4), (-70, -44, 105), c=1.2, mat="Brass", sh=0.85)
    for s in (-1, 1):                                         # rafters
        k.sweep([(-112, s * 84, 186), (112, s * 84, 160)], 3, 6, mat="Wood")
    k.sweep([(-112, -84, 186), (-112, 84, 186)], 3, 6, mat="Wood")
    k.sweep([(112, -84, 160), (112, 84, 160)], 3, 6, mat="Wood")
    k.sweep([(-20, -90, 236), (-20, 90, 236)], 3, 8, mat="Wood")

    def roof(front):
        def fn(u, v):
            y = lerp(-99, 99, u)
            x1, z1 = (128, 160) if front else (-128, 184)
            q = min(1.0, v / 0.84)
            x, z = lerp(-20, x1, q), lerp(239, z1, q) - 7 * math.sin(math.pi * q) * (0.5 + 0.5 * math.sin(u * math.pi))
            if v > 0.84:
                z -= (v - 0.84) / 0.16 * (9 + 6 * abs(math.sin(u * 9 * math.pi)))
            return (x, y, z)
        return fn
    striped(k, roof(True), 9, 2, 7, t=1.4)
    striped(k, roof(False), 9, 2, 7, t=1.4)
    k.ball(8, (-20, -92, 236), 10, 7, mat="Brass")
    k.ball(8, (-20, 92, 236), 10, 7, mat="Brass")
    hung_lamp(k, (60, 0, 146), 8, 20, cord=22)


def SM_Town_Tall(k):
    """A tree of tin in an iron ring: a riveted trunk, three clipped crowns of stamped leaves, wax pears, a key to wind it."""
    k.lathe([(52, 0), (54, 3), (54, 13), (50, 16), (46, 16), (45, 10)], 28, mat="Slate", ang=40)
    k.lathe([(45, 11), (30, 13), (0, 15)], 24, mat="Silt", ang=70)
    k.lathe([(11, 12), (8, 26), (6.4, 60), (6, 130), (5, 200), (3, 246)], 12, mat="Steel", ang=60, sh=0.75)
    for z in (52, 92, 146):
        k.torus(6.8, 1.3, (0, 0, z), seg=14, sides=6, mat="Brass")
    crowns = ((96, 53, 46), (164, 42, 38), (222, 29, 30))
    for c, (z, r, h) in enumerate(crowns):
        k.ball((r * 1.42, r * 1.42, h * 1.36), (0, 0, z + h * 0.35), 14, 8, mat="Kelp", sh=0.6)
        count = (44, 34, 24)[c]
        for i in range(count):
            t = (i + 0.5) / count
            up = lerp(-0.75, 0.98, t)
            q = math.sqrt(max(0, 1 - up * up))
            a = 137.5 * i + 40 * c
            base = Vector(polar(r * 0.78 * q, a, z + h * 0.35 + h * 0.74 * up))
            out = Vector(polar(q, a, up * 0.9 + 0.25)).normalized()
            m = aim(out, base) @ RZ(k.rng.uniform(-30, 30))
            s = r * 0.50
            k.put([(0, 0, 0), (s * 0.5, 0, s * 0.45), (0, s * 0.13, s * 0.5), (-s * 0.5, 0, s * 0.45), (0, 0, s * 1.05), (0, -s * 0.10, s * 0.45)],
                  [(0, 1, 2), (0, 2, 3), (1, 4, 2), (2, 4, 3), (0, 5, 1), (0, 3, 5), (1, 5, 4), (5, 3, 4)], M=m, mat="Kelp", sh=k.rng.uniform(0.7, 1.0), ang=20, wear=lambda p, b=base: 0.8 * smooth01((p - b).length / s - 0.55))
        for i in range((6, 4, 3)[c]):
            a = 360 / (6, 4, 3)[c] * i + 30 * c
            p = polar(r * 0.95, a, z - 2 + 6 * (i % 2))
            k.lathe([(0, -9), (4.6, -6), (5, -2), (2.6, 3), (1, 6), (0, 6.4)], 9, p, mat="Amber", sh=0.55, ang=80)
    k.lathe([(0, 280), (1.6, 272), (5, 262), (1.8, 256), (0, 254)], 10, mat="Brass")
    key(k, T(12, 0, 36) @ RY(90), 9)


def SM_Town_Low(k):
    """A stone trough of tin tulips. Two have been bent by somebody in a hurry."""
    k.lathe([(74, 0), (78, 4), (76, 10), (70, 14), (72, 30), (78, 36), (79, 42), (76, 45), (66, 45), (64, 40), (0, 38)], 36, mat="Shell", ang=40, sh=0.85, lobe=lambda a, t: 1 + 0.02 * math.cos(16 * a))
    k.lathe([(64, 41), (30, 43), (0, 44)], 26, mat="Silt", ang=80)
    for i in range(12):
        m = RZ(30 * i) @ T(72.5, 0, 24)
        k.box((4, 15, 12), M=m, c=1.6, mat="Slate", sh=0.85)
    for i in range(24):
        q = 57 * math.sqrt((i + 0.4) / 24)
        x, y, _ = polar(q, 137.5 * i)
        tulip(k, x, y, 43, k.rng.uniform(8, 19) * (1.0 - 0.3 * q / 57), ("Cloth", "Amber", "Shell", "Cloth", "Linen")[i % 5], 5.0, leaves=2 if i % 2 else 1)
    k.sweep(curve([(52, 40, 43), (66, 50, 52), (78, 54, 40)], 8), 0.7, 5, mat="Kelp")
    k.lathe([(0, 0), (3.6, 1.5), (5, 5), (4.3, 9), (0, 6)], 12, M=T(77, 53.5, 41) @ RX(150), mat="Cloth")
    k.grow = lambda p: 0.5 * (1 - smooth01(p.z / 24))


def SM_Town_Clutter(k):
    """Dropped on the way to the boats: a basket on its side, wax pears, a hat, letters."""
    basket = T(-18, 10, 15) @ RZ(28) @ RX(76)
    k.lathe([(13, -16), (15, -15), (18, 6), (20, 14), (21, 16), (19, 16), (16.6, 6), (12, -13), (0, -13)], 18, M=basket, mat="Wood", ang=50, lobe=lambda a, t: 1 + 0.03 * math.cos(18 * a))
    for z in (-8, 2, 12):
        k.torus((15.8, 17.6, 19.8)[int((z + 8) / 10)], 1.2, M=basket @ T(0, 0, z), seg=18, sides=5, mat="Linen", sh=0.8)
    k.sweep(curve([basket @ Vector(p) for p in ((-20, 0, 14), (-15, 0, 32), (0, 0, 39), (15, 0, 32), (20, 0, 14))], 14), 1.3, 6, mat="Wood")
    for i, (x, y) in enumerate(((14, -4), (24, -20), (4, -26), (34, 4), (-6, -40), (44, -34))):
        k.lathe([(0, -5.6), (4.4, -4), (5.6, 0), (4, 4.6), (1.4, 8), (0, 8.4)], 10, M=T(x, y, 5.4) @ RZ(70 * i) @ RX(80), mat="Amber" if i % 3 else "Kelp", sh=0.7, ang=80)
    k.lathe([(23, 0.6), (24, 1.6), (13, 3), (12, 13), (8, 15), (0, 14)], 20, M=T(28, 34, 0.4) @ RY(6), mat="Linen", ang=50, sh=0.95)
    k.lathe([(12.6, 4), (12.8, 7.4), (12.5, 7.6)], 20, M=T(28, 34, 0.6) @ RY(6), mat="Cloth")
    for i in range(7):
        x, y, _ = polar(k.rng.uniform(24, 52), 51 * i + 100)
        m = T(x, y, 0.7 + 0.3 * (i % 3)) @ RZ(k.rng.uniform(0, 360))
        page(k, m, 14, 21, 0.5, 0.8, 2, 2, sh=k.rng.uniform(0.8, 1.0))
        if i % 2:
            k.lathe([(1.8, 0), (1.6, 0.8), (0, 1)], 8, M=m @ T(0, 0, 0.3), mat="Cloth")
    k.sweep(curve([(-50, -20, 0.8), (-30, -34, 1.0), (-44, -46, 0.8), (-20, -54, 0.8)], 16), 0.8, 5, mat="Linen")
    k.box((3, 4, 2), (57, -52, 1), c=0.6, mat="Brass")
    k.box((4, 3, 2), (-58, 56, 1), c=0.6, mat="Brass")


def SM_Town_Breakable(k):
    """Five hat boxes tied up with ribbon, the top one ajar and shining."""
    z = 0.0
    for i, (r, h, mat) in enumerate(((37, 26, "Paper"), (33, 22, "Cloth"), (35, 14, "Linen"), (25, 17, "Paper"))):
        x, y = (0, 0) if i == 0 else (k.rng.uniform(-3, 3), k.rng.uniform(-3, 3))
        k.lathe([(r - 1.4, 0), (r - 0.6, 0.8), (r - 0.6, h - 7), (r, h - 7), (r + 0.4, h - 6), (r + 0.4, h - 1), (r - 0.6, h), (0, h)], 28, (x, y, z), mat=mat, ang=36, sh=0.92)
        n = 14
        for j in range(n):                                    # painted stripes
            if mat == "Paper":
                k.box((0.5, 3.2, h - 8), M=T(x, y, z + (h - 7) / 2) @ RZ(360 / n * j) @ T(r - 0.5, 0, 0), c=0, mat="Kelp", sh=0.9)
        z += h
    for a in (0, 90):                                         # ribbon round the lower three
        k.sweep(curve([Vector(polar(38, a, 1)), Vector(polar(38.6, a, 24)), Vector(polar(35, a, 44)), Vector(polar(36.8, a, 61)), Vector((0, 0, 63.6)), Vector(polar(-36.8, a, 61)), Vector(polar(-35, a, 44)), Vector(polar(-38.6, a, 24)), Vector(polar(-38, a, 1))], 26), 1.0, section=[(-3.2, -0.5), (3.2, -0.5), (3.2, 0.5), (-3.2, 0.5)], up=polar(1, a + 90), mat="Cloth" if a else "Amber", sh=0.8)
    k.ball((36, 36, 7), (2, 0, z), 16, 6, mat="Amber", sh=0.95)
    k.lathe([(26, 0), (26.6, 1), (26.6, 6), (25, 7), (0, 7)], 26, M=T(-7, 0, z + 5.6) @ RY(-13), mat="Paper", ang=36)
    k.lathe([(4, 0), (4.6, 2), (2, 4), (0, 4)], 10, M=T(-8.5, 0, z + 12) @ RY(-13), mat="Brass")


# ---------------------------------------------------------------- The Sleeper

def cushions(k, count=4, high=3.4, base=-3.3, n=44, seed=1.0, bend=16.0, sh=1.0, mat="Coral", size=(400, 400), keep=None):
    """Soft pads pressed against each other. The rim is one level groove, so tiles meet whichever way they are turned."""
    sx, sy = size

    def height(x, y):
        inner = smooth01((min(sx / 2 - abs(x), sy / 2 - abs(y))) / 60)
        a = (x + bend * inner * wob((x, y, 0), 90, seed)) / sx + 0.5
        b = (y + bend * inner * wob((x, y, 5), 90, seed + 3)) / sy + 0.5
        cx, cy = count, max(1, round(count * sy / sx))
        fx, fy = a * cx % 1.0, b * cy % 1.0
        dome = (max(0.0, math.sin(math.pi * fx)) * max(0.0, math.sin(math.pi * fy))) ** 0.42
        lift = 1.0 - 0.35 * inner * max(0.0, wob((x, y, 9), 70, seed))
        h = base + high * dome * lift
        return min(h, keep(x, y)) if keep else h
    k.ground(height, n, size=size, mat=mat, sh=lambda p: sh * lerp(0.48, 1.0, smooth01((p.z - base) / high)))
    k.box((sx, sy, 12), (0, 0, -14), c=0, sh=0.3, mat=mat, part=0.0)


def vein(k, points, r=2.4, mat="Skin", sh=0.42, n=None, seg=7):
    """A soft raised cord that lies on something."""
    pts = curve(points, n or 5 * len(points))
    k.sweep(pts, lambda t: r * (1 - 0.72 * t), seg, mat=mat, sh=sh)


def pearl(k, at, r, sh=1.0, mat="Shell"):
    k.ball(2 * r, at, 10, 7, mat=mat, sh=sh)


def draped(k, x0=2.0, deep=11.0, folds=7.0, nu=54, nv=16, seed=1.0, sh=1.0, z0=0.0, z1=320.0, hole=None):
    """The lining of a wall: long folds that hang and gather towards the foot. Level at both ends of the tile."""
    def at(u, v):
        y = lerp(-200, 200, u)
        z = lerp(z0, z1, v)
        calm = smooth01((200 - abs(y)) / 26)
        sway = 0.10 * math.sin(v * 3.4 + seed) + 0.05 * wob((y, z, 0), 80, seed)
        f = abs(math.sin(math.pi * (folds * u + folds * sway * calm)))
        lean = 5.0 * (1 - v) ** 2 + 3.5 * smooth01((v - 0.86) / 0.14)
        x = x0 + lean + calm * (deep * f ** 0.6 + 2.0 * wob((y, z, 3), 46, seed))
        if hole:
            x -= calm * hole(y, z)
        return (min(x, 19.6), y, z)
    relief4(k, at, nu, nv, sh=lambda p: sh * (0.46 + 0.54 * smooth01((p.x - x0) / (deep + 3))))


def relief4(k, fn, nu, nv, mat="Coral", **kw):
    """Uneven wall face seen from +X only, like relief of kit_world2, in any material."""
    w = nu + 1
    verts = [fn(i / nu, j / nv) for j in range(nv + 1) for i in range(w)]
    k.put(verts, [(j * w + i, j * w + i + 1, (j + 1) * w + i + 1, (j + 1) * w + i) for j in range(nv) for i in range(nu)], mat=mat, wear=0.0, part=0.0, open_=True, ang=80, **kw)


def rib(k, path, r, sh=1.0, flat=0.62, n=22, up=(0, 1, 0)):
    """An ivory rib: flat, a little thicker at the root."""
    k.sweep(curve(path, n), r, 10, flat=flat, up=up, mat="Bone", sh=sh, ang=80)


def SM_Maw_Floor(k):
    """Pads that give a little under the foot, dark plum, so that warnings stand out on them."""
    k.tile = True
    cushions(k, 4, seed=2, bend=30)
    for i in range(4):
        a = k.rng.uniform(0, 360)
        x, y = k.rng.uniform(-110, 110), k.rng.uniform(-110, 110)
        vein(k, [(x + 70 * f * math.cos(math.radians(a + 40 * f)), y + 70 * f * math.sin(math.radians(a + 40 * f)), -1.0) for f in (0, 0.35, 0.7, 1.0)], 1.7)
    k.box((2, 2, 1), (0, 0, -0.5), c=0, mat="Coral")


def SM_Maw_FloorAlt(k):
    """Smaller pads with pearls between them, where something has lain long enough to be coated."""
    k.tile = True
    cushions(k, 6, high=3.0, seed=7, bend=22, n=48, sh=0.92)
    for i in range(26):
        x, y, _ = polar(165 * math.sqrt((i + 0.5) / 26), 137.5 * i + k.rng.uniform(-14, 14))
        r = k.rng.uniform(1.6, 4.4)
        pearl(k, (x * 0.98, y * 0.98, -2.6 + r * 0.55), r, sh=k.rng.uniform(0.75, 1.0))
    for i, (x, y) in enumerate(((60, -70), (-80, 50))):        # two plates of mother of pearl
        cockle(k, T(x, y, -1.8) @ RZ(130 * i) @ RX(6) @ SC(1, 1, 0.24), 26, mat="Shell", ribs=5, sh=0.85)
    for i, p in enumerate(k.v):                                # nothing a foot could catch on
        if p.z > 2.4:
            k.v[i] = Vector((p.x, p.y, 2.4))


def SM_Maw_FloorPath(k):
    """A walk of ivory slats across a trough of soft lining."""
    k.tile = True
    k.box((400, 400, 8), (0, 0, -16), c=0, sh=0.3, mat="Coral", part=0.0)
    k.ground(lambda x, y: -4.8 + 1.0 * wob((x, y, 0), 50, 3) * smooth01((200 - max(abs(x), abs(y))) / 30), 10, mat="Coral", sh=0.55)
    for i in range(12):
        x = -183.3 + 33.33 * i
        half = 130
        path = [(x, lerp(-half, half, t / 8), -2.6 - 0.8 * abs(t / 4 - 1) ** 2) for t in range(9)]
        k.sweep(path, lambda t: 1.0 - 0.18 * abs(2 * t - 1) ** 3, section=[(2.6 * math.cos(math.tau * q / 12), 14.6 * math.sin(math.tau * q / 12)) for q in range(12)], up=(0, 0, 1), mat="Bone", sh=k.rng.uniform(0.72, 0.95), ang=80)
    for s in (-1, 1):                                         # rolls along both sides, thick between the slats
        k.sweep([(-200 + 400 * t / 36, s * 143, -4.4) for t in range(37)], lambda t: 5.6 + 1.0 * math.cos(t * 12 * math.tau), 10, mat="Coral", sh=0.95)
        for i in range(12):
            x = -183.3 + 33.33 * i
            k.ball((29, 46, 8), (x, s * 173, -4.4), 12, 6, mat="Coral", sh=k.rng.uniform(0.75, 0.92))
    for s in (-1, 1):
        k.box((400, 4, 5), (0, s * 198, -5.6), c=0.8, mat="Coral", sh=0.7, part=0.0)


def SM_Maw_Wall(k):
    """Folds from top to bottom, two pale ribs through them, and honey light in the creases."""
    k.sill = "Coral"
    k.box((22, 400, 318), (-9, 0, 159), c=0, sh=0.35, part=0.0)
    draped(k, seed=1.3, folds=6)
    for y, lean in ((-100, 9), (100, -7)):
        rib(k, [(4, y - lean, 0), (15, y - lean * 0.4, 70), (14.5, y + lean * 0.4, 170), (12, y + lean, 262), (2, y + lean * 1.4, 316)], [11, 9.5, 8.4, 7.6, 9], flat=0.55)
        for z in (60, 148, 236):                               # where the lining holds it
            k.ball((20, 34, 15), (9, y + k.rng.uniform(-3, 3), z), 12, 7, mat="Coral", sh=0.9)
    for y, z, h in ((-166, 120, 54), (-38, 178, 66), (30, 96, 44), (162, 200, 50)):
        k.ball((8, 11, h), (9.5, y, z), 10, 8, mat="Amber", sh=0.42)
        for s in (-1, 1):
            k.sweep(curve([(9, y, z - h * 0.62), (15, y + s * 8.5, z - h * 0.2), (15, y + s * 8.5, z + h * 0.2), (9, y, z + h * 0.62)], 12), [2.4, 5.6, 2.4], 8, mat="Coral", sh=0.95)
    k.sweep([(6 + 1.2 * math.sin(t * 1.7) * smooth01(min(t, 24 - t) / 3), -200 + 400 * t / 24, 312) for t in range(25)], lambda t: 8.0 + 1.0 * math.cos(t * math.tau * 6), 10, mat="Coral", sh=0.9)
    k.box((38, 400, 6), (-1, 0, 316.8), c=2.5, sh=0.75)
    vein(k, [(17, -60, 20), (18, -52, 90), (18, -66, 160), (17, -56, 230)], 2.6)
    vein(k, [(17, 60, 290), (18, 66, 210), (18, 52, 140)], 2.2)
    hold(k, 200)


def SM_Maw_WallAlt(k):
    """A thin place: a great oval of skin with light behind it, and the shadow of vessels across it."""
    k.sill = "Coral"
    k.box((22, 400, 318), (-9, 0, 159), c=0, sh=0.35, part=0.0)

    def hole(y, z):
        q = math.hypot((y - 6) / 118, (z - 172) / 106)
        return 26 * (1 - smooth01((q - 0.82) / 0.24))
    draped(k, seed=4.1, folds=5, hole=hole, nu=60, nv=20)
    k.ball((9, 226, 202), (2, 6, 172), 26, 14, mat="Amber", sh=0.33)
    ring = [Vector((13 + 1.5 * math.sin(5 * q), 6 + 117 * math.cos(q), 172 + 105 * math.sin(q))) for q in (math.tau * i / 40 for i in range(41))]
    k.sweep(ring, lambda t: 7.4 + 1.6 * math.sin(t * math.tau * 7), 10, mat="Coral", sh=1.0, up=(1, 0, 0))
    root = Vector((9, -88, 118))
    for a, l in ((8, 150), (34, 140), (62, 96)):              # vessels that branch
        tip = root + Vector((0, l * math.cos(math.radians(a)), l * math.sin(math.radians(a))))
        mid = root.lerp(tip, 0.5) + Vector((1.5, -9, 9))
        vein(k, [root, mid, tip], 4.6, mat="Coral", sh=0.42)
        for b in (-1, 1):
            vein(k, [mid, mid + Vector((0, 26, 16 * b)), mid + Vector((-1, 56, 40 * b - 6))], 2.4, mat="Coral", sh=0.42)
    k.sweep([(6, -200 + 400 * t / 24, 312) for t in range(25)], lambda t: 8.0 + 1.0 * math.cos(t * math.tau * 6), 10, mat="Coral", sh=0.9)
    k.box((38, 400, 6), (-1, 0, 316.8), c=2.5, sh=0.75)
    for y in (-172, 176):
        rib(k, [(4, y, 0), (15, y, 80), (14, y, 200), (3, y, 316)], [9, 8, 7, 8], flat=0.55, n=16)
    hold(k, 200)


def SM_Maw_WallLow(k):
    """A low ridge like a gum, with blunt ivory pegs along its back."""
    k.sill = "Coral"
    sec = [(-20, 0), (20, 0), (20, 14), (17, 30), (9, 41), (0, 44), (-9, 41), (-17, 30), (-20, 14)]
    n = 34
    rows = []
    for i in range(n + 1):
        y = -200 + 400 * i / n
        calm = smooth01((200 - abs(y)) / 24)
        f = 1 + 0.07 * calm * math.sin(y / 10.6) + 0.07 * calm * wob((0, y, 0), 60, 2)
        rows += [(x * (1 if z == 0 else min(1.0, 0.97 * f)), y, z * f) for x, z in sec]
    m = len(sec)
    faces = [(i * m + a, i * m + (a + 1) % m, (i + 1) * m + (a + 1) % m, (i + 1) * m + a) for i in range(n) for a in range(m)]
    faces += [tuple(reversed(range(m))), tuple(range(n * m, (n + 1) * m))]
    k.put(rows, faces, mat="Coral", ang=80, sh=lambda p: 0.62 + 0.38 * smooth01(p.z / 30))
    for i in range(10):
        y = -180 + 40 * i
        h = k.rng.uniform(17, 21)
        k.lathe([(9.6, 0), (9.2, h * 0.5), (7.6, h * 0.84), (4, h * 0.98), (0, h)], 11, M=T(k.rng.uniform(-2, 2), y, 39.5) @ RX(k.rng.uniform(-7, 7)) @ RY(k.rng.uniform(-6, 6)) @ SC(0.86, 1.25, 1), mat="Bone", sh=k.rng.uniform(0.8, 1.0), ang=70)
        k.torus(9.8, 2.3, M=T(0, y, 40) @ SC(0.95, 1.3, 1), seg=14, sides=6, mat="Coral", sh=0.95)
    hold(k, 200)


def SM_Maw_Pillar(k):
    """Five cords twisted round each other, wide where they grow into floor and roof."""
    for j in range(5):
        path = []
        for i in range(29):
            t = i / 28
            q = 15 + 21 * abs(2 * t - 1) ** 3.2
            path.append(polar(q, 72 * j + 150 * t, 5 + 304 * t))
        k.sweep(path, lambda t: 10.2 + 3.6 * abs(2 * t - 1) ** 4, 10, mat="Coral" if j % 2 else "Bone", sh=0.95 if j % 2 else 0.78)
    for z, r in ((104, 27), (212, 27)):                       # bands that hold them
        k.torus(r - 2, 5, M=T(0, 0, z) @ RX(5), seg=22, sides=8, mat="Coral", sh=0.82)
    for s, z in ((1, 0), (-1, 320)):
        k.lathe([(45, 0), (44, 5), (38, 10), (30, 13), (0, 14)], 26, M=T(0, 0, z) @ RX(0 if s > 0 else 180), mat="Coral", ang=70, sh=0.72, lobe=lambda a, t: 1 + 0.02 * math.cos(5 * a))
    for i in range(5):
        a = 72 * i + 66
        k.ball((9, 9, 24), polar(20, a, 158), 9, 7, mat="Amber", sh=0.42)


def SM_Maw_Light(k):
    """A stalk that nods, with three drops of honey light in folded hoods."""
    k.lathe([(29, 0), (30, 3), (24, 8), (14, 12), (8, 20), (5, 32)], 22, mat="Coral", ang=70, sh=0.8, lobe=lambda a, t: 1 + 0.07 * math.cos(6 * a) * (1 - t))
    k.sweep(curve([(0, 0, 24), (-7, 0, 80), (-9, 0, 140), (-2, 0, 196), (12, 0, 214), (18, 0, 200)], 26), [5.4, 4.2, 3.6, 3.2, 2.6, 2.0], 10, mat="Coral", sh=0.95)
    for (x, y, z), s, start in (((17, 0, 176), 1.0, (18, 0, 200)), ((2, 17, 142), 0.72, (-8.6, 0, 160)), ((0, -16, 112), 0.62, (-8.6, 0, 134))):
        if s < 1:
            k.sweep(curve([start, Vector(start).lerp(Vector((x, y, z)), 0.5) + Vector((0, 0, 14)), (x, y, z + 20 * s)], 10), [2.6, 2.0, 1.5], 8, mat="Coral", sh=0.95)
        k.lathe([(0, -21), (6, -19), (11, -12), (12.4, -4), (9, 6), (4, 14)], 16, M=T(x, y, z) @ SC(s), mat="Amber", ang=80, sh=0.85)
        for i in range(5):
            a = 72 * i
            k.sheet(lambda u, v, a=a, s=s, x=x, y=y, z=z: Vector((x, y, z)) + Vector(polar((4 + 11.5 * math.sin(math.pi * min(1, 0.12 + 0.66 * v))) * s, a + (u - 0.5) * 66 * (1 - 0.45 * v), (25 - 27 * v) * s)), 3, 6, t=1.4 * s, mat="Coral", sh=1.0)
    for i in range(6):
        pearl(k, polar(22, 60 * i + 12, 8.5), 2.6)


def SM_Maw_Big(k):
    """The bow of a boat that went the wrong way, long ago. The lining has begun to take it in."""
    stem = curve([(96, 0, 4), (112, 0, 70), (120, 0, 150), (130, 0, 236)], 14)
    for s in (-1, 1):
        for j in range(8):
            z0, z1 = 14 + 26 * j, 38 + 26 * j
            broken = 1.0 - 0.5 * k.rng.random() ** 2 - 0.05 * (7 - j)

            def plank(u, v, s=s, z0=z0, z1=z1, broken=broken):
                z = lerp(z0, z1, v)
                f = z / 236
                nose = Vector((lerp(98, 128, f), 0, z))
                back = -118 + (1 - broken) * 170
                x = lerp(nose.x, back, u)
                w = lerp(44, 92, f) * (1 - ((x + 120) / (nose.x + 120)) ** 2.6)
                return (x, s * max(1.2, w), z + 7 * u * u * f)
            k.sheet(plank, 9, 1, t=3.4, mat="Wood", sh=k.rng.uniform(0.62, 1.0), ang=30, wear=0.15)
        for x in (-86, -34, 22):                              # ribs of the boat show inside
            w = lerp(66, 58, (x + 86) / 110)
            k.sweep(curve([(x, 0, 8), (x, s * w * 0.62, 30), (x, s * w * 0.92, 100), (x, s * w * 1.0, 170 + 0.1 * x)], 12), 4.4, 6, mat="Wood", sh=0.7)
    k.sweep(stem, 1.0, section=[(-6, -5), (6, -5), (6, 5), (-6, 5)], mat="Wood", up=(0, 1, 0), sh=0.95)
    beam(k, (92, 0, 6), (-122, 0, 6), 11, 12)
    k.lathe([(13, -2.5), (14, 0), (13, 2.5), (9, 2.5), (9, -2.5)], 20, M=T(42, -55, 168) @ RZ(-62) @ RY(90), closed=True, mat="Brass")
    k.lathe([(9, -1), (9, 1), (0, 1.4)], 16, M=T(42, -54, 168) @ RZ(-62) @ RY(90), mat="Glass", sh=0.6)
    # Lining climbs over it from the ground, in tongues.
    for i in range(9):
        a = 40 * i + 10
        x, y = -8 + 112 * math.cos(math.radians(a)), 84 * math.sin(math.radians(a))
        lump(k, (74, 60, k.rng.uniform(26, 48)), (x * 0.94, y * 0.9, 8), i, bumps=0.12, seg=14, rows=8, mat="Coral", sh=0.9)
    for s in (-1, 1):
        for x, top in ((-40, 128), (30, 158), (74, 96)):
            w = lerp(60, 78, top / 236) * (1 - ((x + 120) / 236) ** 2.6) + 5
            k.sweep(curve([(x - 14, s * 82, 4), (x - 6, s * (w + 4), top * 0.45), (x + 3, s * w, top * 0.8), (x + 9, s * (w - 1), top)], 14), [15, 10, 7, 2], 10, flat=0.6, mat="Coral", sh=0.95)
    for i, p in enumerate(((60, -84, 12), (74, -74, 16), (-64, 88, 14), (100, 40, 10))):
        pearl(k, p, (6, 4, 7, 5)[i])
    k.sweep(curve([(126, 0, 210), (112, 16, 160), (84, 58, 120), (70, 88, 40), (40, 96, 6)], 22), 2.2, 7, mat="Linen", sh=0.8)


def SM_Maw_Tall(k):
    """Fronds of baleen that grew downwards, broke, and were set upright by the folds: thin plates with a hem of bristles."""
    k.lathe([(54, 0), (52, 8), (40, 17), (22, 24), (0, 26)], 26, mat="Coral", ang=70, sh=0.85, lobe=lambda a, t: 1 + 0.06 * math.sin(5 * a + 1))
    for i in range(9):
        a = 40 * i
        h = 276 - 22 * (i % 3) - 6 * (i % 2)
        out = 17 + 9 * (i % 3)
        bend = k.rng.uniform(16, 26)

        def frond(u, v, a=a, h=h, out=out, bend=bend):
            w = 25 * (1 - 0.86 * v ** 1.7)
            q = out + bend * v * v
            return polar(q, a, 12 + (h - 12) * v)[0] - math.sin(math.radians(a)) * (u - 0.5) * w, polar(q, a)[1] + math.cos(math.radians(a)) * (u - 0.5) * w, 12 + (h - 12) * v
        k.sheet(frond, 2, 12, t=lambda u, v: 3.4 * (1 - 0.6 * v), mat="Bone", sh=lambda p: 0.62 + 0.38 * smooth01(p.z / 200))
        for j in range(8):                                     # bristles on one edge
            v = 0.24 + 0.085 * j
            p = Vector(frond(1.0, v))
            d = Vector((-math.sin(math.radians(a)), math.cos(math.radians(a)), -0.9))
            k.sweep([p, p + d * 6, p + d * 10 + Vector((0, 0, -5))], [1.1, 0.8, 0.3], 4, mat="Linen", sh=0.8)
        k.torus(8, 3.6, M=T(*polar(out, a, 19)) @ RZ(a) @ SC(0.8, 1.7, 1), seg=12, sides=6, mat="Coral", sh=0.95)
    for i in range(5):
        p = polar(43, 72 * i + 20, 12)
        k.ball((9, 9, 13), p, 10, 7, mat="Amber", sh=0.42)


def SM_Maw_Low(k):
    """Stones it swallowed to sink, rolled smooth, some already turning to pearl."""
    spots = ((0, 0, 22, 58), (-42, 22, 15, 42), (38, 30, 16, 44), (30, -40, 14, 40), (-34, -38, 17, 46), (4, 56, 10, 28), (-66, -8, 9, 26), (66, -6, 9, 27), (2, -66, 9, 26), (10, 14, 50, 34), (-16, -10, 47, 28))
    for i, (x, y, z, s) in enumerate(spots):
        lump(k, (s, s * k.rng.uniform(0.86, 1.1), s * 0.78), (x, y, z), i, bumps=0.07, seg=14, rows=9, mat="Shell" if i % 3 == 0 else "Slate", sh=0.95)
    for i in range(14):
        a = 137.5 * i
        q = 30 + 45 * ((i * 0.37) % 1.0)
        r = k.rng.uniform(2.6, 5.6)
        pearl(k, polar(q, a, r * 0.9), r)
    for i in range(9):
        lump(k, (46, 38, 16), polar(62, 40 * i, 4), i + 20, bumps=0.1, seg=12, rows=6, mat="Coral", sh=0.9)


def SM_Maw_Clutter(k):
    """Things that were not digested: a boot, a spoon, a bottle, coins, small bones."""
    m = T(-22, 12, 0) @ RZ(35)
    k.sweep(curve([m @ Vector(p) for p in ((-30, 0, 8), (-14, 0, 8), (0, 1, 8), (7, 8, 8), (8, 20, 7.4), (8, 30, 6))], 18), [9.4, 8.2, 7.4, 8.0, 8.2, 6.2], 12, flat=0.9, mat="Leather", sh=0.95)
    k.lathe([(10.4, 0), (10.6, 5), (9, 5.4), (8, 1), (0, 1.2)], 14, M=m @ T(-29, 0, 8) @ RY(-90), mat="Leather", sh=0.7, ang=50)
    k.box((3, 14, 13), M=m @ T(17.4, 25, 7), c=1.0, mat="Wood", sh=0.6)
    k.box((4.6, 10, 13), M=m @ T(17.2, 3, 7.4), c=1.0, mat="Wood", sh=0.6)
    k.box((2, 24, 11), M=m @ T(16.2, 15, 7), c=0.8, mat="Wood", sh=0.6)
    for i in range(3):
        k.torus(8.8 - 0.3 * i, 0.7, M=m @ T(-22 + 7 * i, 0.2 * i, 8) @ RY(90), seg=14, sides=4, mat="Linen")
    k.sweep(curve([(14, -30, 1.4), (30, -34, 3), (48, -30, 1.4)], 10), [0.9, 1.0, 1.5], 6, flat=0.6, mat="Steel")
    k.ball((15, 10, 4), (10, -29, 2.2), 12, 6, mat="Steel")
    k.lathe([(6, 0), (7, 1), (7, 14), (3, 19), (2.6, 25), (3.4, 26), (0, 26)], 14, M=T(26, 26, 7) @ RZ(-40) @ RY(90), mat="Glass", sh=0.75)
    k.lathe([(2.4, 0), (2.8, 5), (0, 5.4)], 10, M=T(26, 26, 7) @ RZ(-40) @ RY(90) @ T(0, 0, 25), mat="Wood")
    for i in range(11):
        x, y, _ = polar(k.rng.uniform(14, 50), 33 * i + 5)
        k.lathe([(3.2, 0), (3.4, 0.4), (3.2, 1.1), (0, 1.1)], 12, M=T(x, y, 0.5 + 0.4 * (i % 2)) @ RX(k.rng.uniform(-12, 12)), mat="Brass")
    for x, y, a, l in ((-40, -34, 30, 30), (-14, -46, -18, 24), (46, 4, 80, 26), (-50, 34, 100, 18)):
        b = T(x, y, 2.6) @ RZ(a)
        k.sweep([b @ Vector((-l / 2, 0, 0)), b @ Vector((0, 0, 0.8)), b @ Vector((l / 2, 0, 0))], [2.5, 1.5, 2.5], 8, mat="Bone")
        for e in (-1, 1):
            for s in (-1, 1):
                k.ball(4.6, tuple(b @ Vector((e * l / 2, s * 1.9, 0.2))), 8, 6, mat="Bone")
    for i in range(6):
        lump(k, (26, 20, 7), polar(48, 60 * i + 25, 1.6), i, bumps=0.12, seg=12, rows=6, mat="Coral", sh=0.85)
    pearl(k, (4, 8, 4), 4)
    pearl(k, (12, 14, 3), 3)
    k.box((2, 2, 2), (58, -14, 1), c=0.4, mat="Bone")
    k.box((2, 2, 2), (-58, 10, 1), c=0.4, mat="Bone")
    k.box((2, 2, 2), (6, 58, 1), c=0.4, mat="Bone")
    k.box((2, 2, 2), (-4, -58, 1), c=0.4, mat="Bone")


def SM_Maw_Breakable(k):
    """A sac that keeps what the Sleeper dreams: leaves of lining folded round something bright."""
    k.lathe([(38, 0), (39, 4), (30, 10), (22, 13)], 24, mat="Coral", ang=70, sh=0.75, lobe=lambda a, t: 1 + 0.05 * math.cos(6 * a))
    k.ball((54, 54, 72), (0, 0, 47), 18, 12, mat="Amber", sh=0.55)
    for i in range(6):
        a = 60 * i

        def leaf(u, v, a=a):
            q = 7 + 27.5 * math.sin(math.pi * min(1.0, 0.13 + 0.80 * v)) ** 0.8
            w = 62 * math.sin(math.pi * min(1.0, 0.18 + 0.78 * v)) ** 0.8
            return polar(q + 2.2 * (abs(u - 0.5) * 2) ** 2, a + (u - 0.5) * w, 6 + 82 * v)
        k.sheet(leaf, 4, 10, t=2.8, mat="Coral", sh=0.95)
        k.sweep([Vector(leaf(0.5, j / 9)) + Vector(polar(1.8, a)) for j in range(10)], [2.6, 2.2, 1.0], 7, mat="Bone", sh=0.75)
    k.lathe([(0, 84), (5, 83), (6, 87), (0, 91)], 12, mat="Coral", ang=80)


# ---------------------------------------------------------------- Things to use

def horse(k, m, s=1.0, coat="Shell", cloth="Cloth"):
    """A tin sea horse of the carousel, along +X: riveted halves, a saddle, a mane of stamped leaf."""
    k.sweep([m @ Vector(p) * 1 for p in curve([(-26 * s, 0, 2 * s), (-10 * s, 0, 3 * s), (12 * s, 0, 4 * s), (22 * s, 0, 14 * s), (26 * s, 0, 30 * s), (32 * s, 0, 38 * s)], 13)], lambda t: s * (8 + 6 * math.sin(math.pi * min(1, t * 1.7)) if t < 0.59 else lerp(9.5, 6.5, (t - 0.59) / 0.41)), 9, mat=coat)
    k.sweep([m @ Vector(p) for p in curve([(28 * s, 0, 39 * s), (38 * s, 0, 35 * s), (50 * s, 0, 28 * s)], 8)], [7.5 * s, 6 * s, 3.8 * s], 9, mat=coat)
    for side in (-1, 1):
        k.lathe([(2.6 * s, 0), (2.2 * s, 5 * s), (0, 10 * s)], 6, M=m @ T(27 * s, side * 3.5 * s, 43 * s) @ RX(-12 * side), mat=coat)
        k.ball(2.6 * s, m @ Vector((39 * s, side * 5.0 * s, 37 * s)), 7, 5, mat="Ink")
        k.sweep([m @ Vector(p) for p in curve([(16 * s, side * 5 * s, -2 * s), (28 * s, side * 6 * s, -12 * s), (24 * s, side * 6 * s, -24 * s), (18 * s, side * 6 * s, -20 * s)], 9)], [5 * s, 3.4 * s, 2.6 * s], 7, mat=coat, sh=0.9)
    k.sweep([m @ Vector(p) for p in curve([(-22 * s, 0, 2 * s), (-38 * s, 0, -6 * s), (-44 * s, 0, -22 * s), (-32 * s, 0, -30 * s), (-26 * s, 0, -20 * s), (-33 * s, 0, -18 * s)], 13)], [9 * s, 7 * s, 5 * s, 3.4 * s, 2 * s], 7, mat=coat, sh=0.92)
    k.sheet(lambda u, v: m @ Vector((lerp(-10, 10, v) * s, 15.4 * s * math.sin((u - 0.5) * 3.2), (3 + 14.6 * math.cos((u - 0.5) * 3.2)) * s)), 8, 2, t=1.6 * s, mat=cloth, sh=0.95)
    for i in range(6):
        t = i / 5
        k.sheet(lambda u, v, t=t: m @ Vector((lerp(9, 22, t) * s - 9 * v * s, (u - 0.5) * 5 * s * (1 - v), (lerp(16, 44, t) + 5 * v) * s)), 1, 2, t=1.1 * s, mat="Amber", sh=0.6)


def SM_Carousel(k):
    """A roundabout under a striped roof. Pull its lever and the horses swing out at whoever stands too close."""
    k.lathe([(228, 0), (230, 3), (230, 12), (224, 16), (218, 16), (216, 20), (0, 20)], 44, mat="Wood", ang=40, sh=0.8)
    for i in range(24):
        k.box((3, 26, 9), M=RZ(15 * i) @ T(228.5, 0, 7.5), c=0.6, mat="Brass", sh=0.8)
    k.torus(120, 1.6, (0, 0, 20.4), seg=36, sides=5, mat="Brass", sh=0.7)
    drum(k, 88, 20, 20, 40, mat="Wood", sh=0.9)
    drum(k, 74, 18, 40, 270, mat="Shell", sh=0.82)
    for i in range(8):
        m = RZ(45 * i) @ T(37.6, 0, 0)
        k.box((2.4, 21, 74), M=m @ T(0, 0, 96), c=1, mat="Glass", sh=0.7)
        k.box((2.0, 25, 78), M=m @ T(-0.6, 0, 96), c=1, mat="Brass", sh=0.85)
        k.box((2.4, 21, 60), M=m @ T(0, 0, 190), c=1, mat="Cloth" if i % 2 else "Kelp", sh=0.9)
    k.torus(40, 3.4, (0, 0, 146), seg=32, sides=7, mat="Brass")
    # Roof: twelve cloth panels, a scalloped valance, lamps on the rim.
    n = 12
    for i in range(n):
        def roof(u, v, i=i):
            a = 360 / n * (i + u)
            sag = 1 - 0.035 * math.sin(math.pi * u) * v
            q = min(1.0, v / 0.86)
            r = lerp(8, 134, q) * sag
            z = 384 - 104 * q ** 0.72 - 8 * math.sin(math.pi * q)
            if v > 0.86:
                z -= (v - 0.86) / 0.14 * (13 + 9 * math.sin(math.pi * u))
            return polar(r, a, z)
        k.sheet(roof, 3, 6, t=1.6, mat="Cloth" if i % 2 else "Linen", wear=0, sh=0.98, part=0.0)
    k.torus(126, 4.0, (0, 0, 276), seg=36, sides=7, mat="Wood", sh=0.85)
    for i in range(n):
        a = 360 / n * i
        k.ball(8, polar(131, a, 266), 8, 5, mat="Glow", sh=0.8)
    k.lathe([(0, 400), (2, 394), (8, 388), (9, 382), (5, 376), (12, 370)], 16, mat="Brass")
    for i in range(6):
        a = 60 * i + 15
        up = 12 * math.sin(i * 2.1)
        p = polar(168, a)
        k.sweep(curve([polar(30, a, 238), polar(110, a, 262), polar(158, a, 252), polar(168, a, 226), polar(168, a, 92)], 14), 2.8, 7, mat="Brass")   # an arm that can swing out
        horse(k, T(p[0], p[1], 82 + up) @ RZ(a + 90) @ T(-4, 0, 0), 1.3, ("Shell", "Kelp", "Linen")[i % 3], ("Cloth", "Amber", "Cloth")[i % 3])
    # The lever, on a post of its own at the edge.
    k.box((20, 30, 56), (204, 0, 48), c=3, mat="Steel", sh=0.8)
    k.sweep([(206, 0, 70), (214, 0, 118)], [3.2, 2.6], 8, mat="Brass")
    k.ball(14, (215, 0, 123), 11, 7, mat="Cloth")


def SM_ClockTower(k):
    """A clock for a square, twice as high as a man can reach. Its hands stand at evening; a chain hangs down to be pulled."""
    k.box((236, 236, 16), (0, 0, 8), c=4, mat="Slate", sh=0.8)
    k.box((206, 206, 14), (0, 0, 22), c=4, mat="Slate", sh=0.95)
    k.box((168, 168, 250), (0, 0, 154), c=5, mat="Shell", sh=lambda p: 0.72 + 0.1 * wob(p, 60, 2))
    for sx in (-1, 1):
        for sy in (-1, 1):
            for j in range(8):
                k.box((26, 26, 27), (sx * 78, sy * 78, 43 + 30 * j), c=3, mat="Slate", sh=k.rng.uniform(0.76, 1.0))
    k.box((190, 190, 10), (0, 0, 282), c=3, mat="Slate", sh=0.95)
    k.box((158, 158, 96), (0, 0, 334), c=5, mat="Shell", sh=0.85)
    k.box((186, 186, 9), (0, 0, 385), c=3, mat="Slate", sh=0.95)
    for q in range(4):
        m = RZ(90 * q)
        d = m @ T(80, 0, 334) @ RY(90)
        k.lathe([(45, 0), (46, 3), (43, 6), (39, 6), (38, 3), (0, 3)], 32, M=d, mat="Brass", ang=36)
        k.lathe([(38, 3.2), (0, 3.6)], 28, M=d, mat="Amber", sh=0.62)
        for h in range(12):
            k.box((8 if h % 3 else 12, 3, 1.4), M=d @ RZ(30 * h) @ T(31, 0, 4.4), c=0.3, mat="Ink")
        for a, l in ((205, 30), (330, 21)):
            k.box((l, 3.4, 1.4), M=d @ RZ(a) @ T(l / 2 - 4, 0, 5.6), c=0.4, mat="Ink")
        k.lathe([(4, 4), (4, 7), (0, 8)], 12, M=d, mat="Brass")
        k.plate(arch(54, 116), 6, M=m @ face(82, 0, 40), c=2, mat="Slate", sh=0.6)
        if q == 0:
            k.plate(arch(44, 106), 7, M=m @ face(84, 0, 40), c=1, mat="Kelp", sh=0.85)
            for z in (66, 100):
                k.box((3, 34, 5), M=m @ T(88, 0, z), c=1, mat="Brass")
        else:
            k.plate(arch(40, 90), 7, M=m @ face(83, 0, 56), c=1, mat="Amber", sh=0.45)
            k.box((3, 3, 88), M=m @ T(87.5, 0, 99), c=0.5, mat="Wood")
            k.box((3, 40, 3), M=m @ T(87.5, 0, 98), c=0.5, mat="Wood")
        k.box((4, 70, 52), M=m @ T(83, 0, 212), c=2, mat="Wood", sh=0.75)
        for y in (-22, 0, 22):                                 # small doors where tin figures come out
            k.plate(arch(17, 38), 3, M=m @ face(86, y, 192), c=0.6, mat="Cloth" if y else "Kelp", sh=0.85)
    for i in range(4):                                         # roof like a bell
        m = RZ(90 * i)
        k.sheet(lambda u, v, m=m: m @ Vector((lerp(98, 9, v ** 0.8), (u - 0.5) * 2 * lerp(98, 9, v ** 0.8), 388 + 52 * v ** 1.5)), 6, 7, t=3, mat="Slate", sh=0.9)
        k.sweep([m @ Vector((lerp(98, 9, v ** 0.8), lerp(98, 9, v ** 0.8), 389 + 52 * v ** 1.5)) for v in (0, 0.25, 0.5, 0.75, 1)], 2.4, 7, mat="Brass", sh=0.85)
    k.lathe([(11, 436), (12, 440), (5, 445), (3, 452), (0, 460)], 14, mat="Brass")
    k.sweep([(94, 58, 268), (94, 58, 104)], 1.6, 6, mat="Brass")
    k.torus(8, 2.2, M=T(94, 58, 95) @ RX(90), seg=16, sides=7, mat="Brass")
    k.box((16, 10, 8), (90, 58, 270), c=1.5, mat="Steel")
    k.box((2, 236, 2), (119, 0, 3), c=0.4, mat="Brass")


def SM_PostTube(k):
    """A pneumatic post for people: a glass cabin between brass collars, a mouth above, a dial for the other end."""
    k.box((126, 156, 10), (0, 0, 5), c=3, mat="Slate", sh=0.85)
    k.lathe([(58, 10), (60, 14), (58, 24), (52, 28), (50, 28), (50, 20), (0, 20)], 32, mat="Brass", ang=40, lobe=None)
    k.lathe([(50, 26), (50, 176), (47, 176), (47, 26)], 28, closed=True, mat="Glass", ang=50, sh=0.75)
    for i in range(8):
        a = 45 * i + 22.5
        k.sweep([polar(51, a, 24), polar(51, a, 180)], 2.2, 7, mat="Brass")
    k.lathe([(49, 174), (55, 176), (57, 184), (54, 196), (42, 210), (28, 220), (24, 232), (24, 238)], 32, mat="Brass", ang=50)
    for z, r in ((78, 51.5), (128, 51.5)):
        k.torus(r, 1.8, (0, 0, z), seg=32, sides=6, mat="Brass")
    k.sweep(curve([(0, 0, 230), (0, 0, 252), (-14, 0, 262), (-44, 0, 259), (-64, 0, 246), (-64, 0, 200)], 22), 9.5, 12, mat="Brass", sh=0.9)
    k.ball((30, 30, 7), (0, 0, 28), 14, 6, mat="Glow", sh=0.8)
    for s in (-1, 1):
        k.lathe([(10, 10), (11, 14), (7, 20), (6, 60), (7, 64)], 14, (0, s * 66, 0), mat="Steel", sh=0.85)
        k.lathe([(12, 64), (13, 68), (13, 92), (10, 98), (0, 100)], 16, (0, s * 66, 0), mat="Brass")
    gauge(k, T(13, 66, 82) @ RY(90), 9)
    wheel(k, T(15, -66, 82) @ RY(90), 11, 2.4, 5, mat="Cloth")
    for i in range(3):                                         # letters stuck in the mouth of the pipe
        page(k, T(60, -46 + 9 * i, 12) @ RZ(20 * i), 10, 15, 0.6, 0.6, 2, 2)
    k.box((2, 40, 2), (64, 0, 2), c=0.4, mat="Brass")
    k.tube(9.5, 8, (0, 0, 262), seg=12, mat="Brass")
    k.box((3, 20, 14), (50, 0, 190), c=1, mat="Linen")
    for s in (-1, 1):
        k.box((8, 3, 6), (0, s * 78.5, 4), c=0.8, mat="Brass")


def player(k, m, kind):
    """One of the tin orchestra, sitting: barrel body, round head with a painted mouth, a key in the back."""
    k.lathe([(10, 0), (13, 4), (13, 26), (10, 33), (4, 36), (0, 36)], 12, M=m @ T(0, 0, 34), mat=("Cloth", "Kelp", "Linen")[kind], ang=50)
    k.ball((17, 17, 20), tuple(m @ Vector((0, 0, 81))), 12, 8, mat="Shell")
    k.lathe([(10, 0), (10.4, 1.4), (6.6, 2.4), (6.4, 11), (0, 11.4)], 12, M=m @ T(0, 0, 89), mat="Ink" if kind != 1 else "Brass", ang=40)
    for s in (-1, 1):
        k.ball(2.4, tuple(m @ Vector((8.0, s * 3.4, 82.5))), 6, 4, mat="Ink")
        k.sweep([m @ Vector(p) for p in curve([(0, s * 12, 64), (11, s * 16, 54), (20, s * 7, 58)], 7)], [3.6, 3.2, 2.6], 7, mat=("Cloth", "Kelp", "Linen")[kind])
        k.sweep([m @ Vector(p) for p in curve([(4, s * 6, 36), (20, s * 7, 36), (24, s * 7, 20), (24, s * 7, 3)], 9)], [4.6, 4.2, 3.2], 7, mat="Ink", sh=0.9)
    k.lathe([(14, 0), (13, 32), (15, 35), (0, 35)], 12, M=m, mat="Wood", ang=50, sh=0.8)
    key(k, m @ T(-12, 0, 54) @ RY(-90), 7)
    if kind == 0:                                              # horn
        k.lathe([(1.4, 0), (2, 16), (4.4, 26), (12, 33), (11.4, 33.4), (3.4, 26)], 12, M=m @ T(9, 0, 78) @ RY(62), mat="Brass")
    elif kind == 1:                                            # drum
        k.lathe([(15, 0), (15.6, 1), (15.6, 15), (15, 16), (0, 16)], 16, M=m @ T(28, 0, 38), mat="Cloth", ang=40)
        k.lathe([(14.6, 16.2), (0, 16.4)], 16, M=m @ T(28, 0, 38), mat="Linen")
    else:                                                      # fiddle
        k.ball((11, 5, 20), M=m @ T(17, 6, 62) @ RX(24) @ RY(-20), seg=10, rows=7, mat="Wood")
        k.sweep([m @ Vector((14, 2, 71)), m @ Vector((9, -6, 88))], 1.2, 5, mat="Wood")


def SM_Bandstand(k):
    """An eight-sided stage with three tin players, open to the camera. Wind the big key and they begin; everything on the floor comes to listen."""
    k.lathe([(279, 0), (281, 3), (281, 9), (275, 12), (0, 12)], 8, mat="Slate", ang=30, sh=0.85, spin=22.5)
    k.lathe([(240, 10), (243, 13), (243, 22), (237, 25), (0, 25)], 8, mat="Wood", ang=30, sh=0.85, spin=22.5)
    for i in range(18):
        x = -204 + 24 * i
        half = min(204, 292 - abs(x)) - 6
        k.box((23, 2 * half, 2), (x, 0, 25.6), c=0.5, mat="Wood", sh=k.rng.uniform(0.7, 1.0))
    R = 214
    for i in range(8):
        a = 45 * i + 22.5
        k.lathe([(9, 0), (10, 4), (5, 12), (4.6, 60), (6, 66), (4.2, 74), (4.2, 226), (7, 234), (8, 242)], 12, M=T(*polar(R, a, 25)), mat="Steel", ang=50)
        if i not in (0, 7, 3, 4):                              # railing; open towards both sides of X
            p, q = Vector(polar(R, a, 0)), Vector(polar(R, a + 45, 0))
            k.sweep([p + Vector((0, 0, 72)), q + Vector((0, 0, 72))], 2.6, 7, mat="Wood")
            for j in range(1, 8):
                c = p.lerp(q, j / 8)
                k.sweep([c + Vector((0, 0, 25)), c + Vector((0, 0, 72))], 1.1, 5, mat="Steel")
        p, q = Vector(polar(R, a, 262)), Vector(polar(R, a + 45, 262))
        k.sweep([p, q], 4.4, 6, mat="Wood", sh=0.85)

        def roof(u, v, a=a):
            q = min(1.0, v / 0.88)
            r = lerp(14, 250, q)
            p = Vector(polar(r, a, 0)).lerp(Vector(polar(r, a + 45, 0)), u)
            z = 372 - 104 * q ** 0.66
            if v > 0.88:
                z -= (v - 0.88) / 0.12 * (11 + 8 * abs(math.sin(u * 5 * math.pi)))
            return (p.x, p.y, z)
        if i in (2, 3, 4):                                     # cloth only behind the players, so nobody is hidden under it
            striped(k, roof, 5, 2, 6, t=1.6)
        else:
            k.ball(10, polar(R, a, 250), 9, 6, mat="Glow", sh=0.8)
        k.sweep([Vector(polar(lerp(14, 250, t), a, 374 - 104 * t ** 0.66)) for t in (0, 0.2, 0.5, 0.75, 1)], 2.4, 6, mat="Brass", sh=0.85)
    k.lathe([(17, 368), (18, 374), (9, 380), (6, 390), (0, 400)], 16, mat="Brass")
    for i, (x, y) in enumerate(((-70, -92), (-110, 0), (-70, 92))):
        player(k, T(x, y, 26) @ RZ((40, 0, -40)[i]) @ SC(1.35), i)
    k.lathe([(20, 25), (21, 29), (12, 34), (9, 62), (13, 70), (13, 78), (0, 80)], 18, (128, 0, 0), mat="Wood", ang=40)
    key(k, T(128, 0, 78), 22)


def SM_SleeperHeart(k):
    """One of its hearts, the size of a hut, asleep in a nest of folds. It is warm. Strike it and it answers."""
    cz = 142
    lump(k, (222, 204, 240), (0, 0, cz), 3, bumps=0.05, seg=34, rows=24, mat="Coral", sh=0.95)
    lump(k, (128, 128, 104), (22, 48, 246), 5, bumps=0.05, seg=20, rows=12, mat="Coral", sh=0.88)
    lump(k, (116, 116, 96), (-18, -50, 242), 6, bumps=0.05, seg=20, rows=12, mat="Coral", sh=0.84)

    def skin(a, z, out=1.0):
        r = out * math.sqrt(max(0.03, 1 - ((z - cz) / 121) ** 2))
        return (111 * r * math.cos(math.radians(a)), 102 * r * math.sin(math.radians(a)), z)
    for a, z in ((8, 132), (68, 166), (128, 128), (186, 170), (240, 134), (304, 172)):       # light in the grooves
        k.sweep([skin(a + 30 * t, z + 92 * t, 1.015) for t in (i / 10 - 0.5 for i in range(11))], lambda t: 9 * math.sin(math.pi * t) + 1, 8, flat=0.7, mat="Amber", sh=0.55)
    for a in (38, 98, 157, 214, 272, 338):                     # bands that run over it from the crown into the nest
        k.sweep([skin(a + 16 * math.sin(2.4 * t), lerp(236, 44, t), 1.02) for t in (i / 14 for i in range(15))], lambda t: 5 + 5.5 * t, 8, flat=0.6, mat="Coral", sh=0.82)
    for (x, y, z), r, top in (((24, 52, 282), 17, (44, 96, 348)), ((-16, -54, 278), 15, (-44, -92, 346)), ((-8, 8, 260), 20, (-72, 30, 350))):
        k.sweep(curve([(x, y, z), (x * 1.05, y * 1.1, z + 36), top], 12), [r, r * 0.86, r * 1.05], 12, mat="Bone", sh=0.8)
        k.torus(r * 1.1, 4.4, M=aim(Vector((0.05, 0.05, 1)), (x, y, z + 4)), seg=18, sides=7, mat="Coral")
    for i in range(11):                                        # the nest
        p = polar(1, 360 / 11 * i)
        k.ball((86, 74, k.rng.uniform(62, 84)), M=T(p[0] * 108, p[1] * 100, 16) @ RZ(360 / 11 * i), seg=14, rows=8, mat="Coral", sh=k.rng.uniform(0.62, 0.8))
    for a, z0, z1 in ((20, 120, 214), (110, 100, 200), (260, 90, 190)):
        vein(k, [skin(a, z0, 1.02), skin(a + 14, lerp(z0, z1, 0.5), 1.03), skin(a + 8, z1, 1.03)], 5, mat="Coral", sh=0.5)


def SM_NerveHarp(k):
    """Two ribs that lean together with pale threads between them. A stroke runs through the whole Sleeper."""
    for s in (-1, 1):
        k.sweep(curve([(0, s * 118, 6), (0, s * 150, 90), (0, s * 142, 190), (0, s * 96, 278), (0, s * 14, 318)], 26), [17, 14, 12, 10, 7], 12, flat=0.8, up=(1, 0, 0), mat="Bone", sh=0.95)
        lump(k, (84, 88, 40), (0, s * 122, 12), 2 + s, bumps=0.08, seg=18, rows=9, mat="Coral", sh=0.8)
        for z, y in ((74, 146), (150, 147), (226, 126)):
            k.torus(16, 4, M=T(0, s * y, z) @ RX(s * (4 if z < 100 else 12 if z < 200 else 38)), seg=16, sides=7, mat="Coral", sh=0.95)
    k.ball((26, 40, 22), (0, 0, 318.5), 14, 8, mat="Coral")
    base = []
    for i in range(13):                                        # threads: bright knots where they were touched
        y = -96 + 16 * i
        top = 318 - 122 * (abs(y) / 122) ** 2.1
        x = 3 * math.sin(i * 1.7)
        k.sweep(curve([(0, y * 0.92, 30), (x, y * 1.0, lerp(30, top, 0.5)), (0, y * 0.98, top - 4)], 10), [1.7, 1.1, 1.7], 6, mat="Linen", sh=0.98)
        k.ball((6, 6, 10), (x * 0.9, y, 30 + (top - 30) * (0.34 + 0.3 * ((i * 0.618) % 1))), 8, 6, mat="Glow" if i % 2 else "Amber", sh=0.8)
        base.append((0, y * 0.95, 26 + 2 * math.sin(i)))
    k.sweep([(0, -124, 18)] + base + [(0, 124, 18)], 15, 12, flat=0.8, up=(0, 0, 1), mat="Coral", sh=0.9)
    k.ball((88, 260, 26), (0, 0, 3), 20, 7, mat="Coral", sh=0.7)
    for i in range(8):
        pearl(k, (26 + 6 * math.sin(i * 3), -92 + 26 * i, 11), 3.4)


def SM_SwallowedFerry(k):
    """A small ferry lying on her side deck in the folds. Her horn still has breath in it."""
    keel, m = 0, T(0, 0, 26) @ RX(9)
    n = 18

    def shell(s):
        def fn(u, v):
            x = lerp(-292, 300, u)
            f = 1 - abs(2 * u - 1) ** (3.4 if u > 0.5 else 5.5)
            w = 112 * max(0.0, f) ** 0.6 * (0.50 + 0.50 * v ** 0.55)
            z = 4 + 96 * v + 34 * max(0, u - 0.6) ** 2 * 6 * v
            return m @ Vector((x, s * max(1.0, w), z))
        return fn
    for s in (-1, 1):
        for j in range(4):
            fn = shell(s)
            k.sheet(lambda u, v, fn=fn, j=j: fn(u, (j + v) / 4), n, 1, t=5 if j % 2 else 6.5, mat="Wood" if j < 3 else "Linen", sh=(0.72, 0.82, 0.92, 0.9)[j], ang=40)
        k.sweep([shell(s)(i / 24, 1.0) for i in range(25)], 4.6, 7, mat="Wood", sh=0.95)
    deck = []
    for i in range(20):                                        # deck planks across
        x = -270 + 27.5 * i
        u = (x + 292) / 592
        w = abs((m.inverted() @ shell(1)(u, 0.86)).y) - 2
        k.box((26.4, 2 * w, 4), M=m @ T(x, 0, 84), c=0.6, mat="Wood", sh=k.rng.uniform(0.66, 0.95))
    # Cabin with round windows, a funnel, the horn.
    k.box((190, 118, 92), M=m @ T(-60, 0, 130), c=5, mat="Shell", sh=0.82)
    k.box((210, 138, 8), M=m @ T(-60, 0, 180), c=2.5, mat="Wood", sh=0.9)
    for s in (-1, 1):
        for x in (-126, -82, -38, 6):
            w = m @ T(x, s * 59, 136) @ RX(-90 * s)
            k.lathe([(15, 0), (16, 2.4), (13, 4), (11, 3)], 18, M=w, mat="Brass", ang=50)
            k.lathe([(12, 1.6), (0, 2.4)], 16, M=w, mat="Amber" if x > -90 else "Glass", sh=0.5)
    k.lathe([(27, 0), (28, 3), (25, 6), (25, 52), (28, 56), (28, 64), (24, 64), (24, 50), (0, 50)], 24, M=m @ T(-96, 0, 184) @ RY(-6), mat="Cloth", ang=50, sh=0.9)
    k.lathe([(3.4, 0), (3.4, 30), (6, 40), (15, 52), (14, 52.6), (4, 41)], 16, M=m @ T(-4, 0, 184) @ RY(58), mat="Brass")
    k.lathe([(6, 0), (7, 3), (4, 8), (4, 22)], 12, M=m @ T(-4, 0, 182), mat="Brass")
    wheel(k, m @ T(62, 0, 128) @ RY(-80), 24, 3, 8, mat="Wood")
    k.tube(3, 44, M=m @ T(66, 0, 86), seg=8, mat="Brass")
    for i in range(7):                                         # rail at the bow
        u = 0.70 + 0.045 * i
        for s in (-1, 1):
            p = shell(s)(u, 1.0)
            k.sweep([p, p + Vector((0, 0, 26))], 1.6, 6, mat="Brass")
    for s in (-1, 1):
        k.sweep([shell(s)(0.70 + 0.045 * i, 1.0) + Vector((0, 0, 26)) for i in range(7)], 2.0, 6, mat="Brass")
    # Lining over the hull.
    for i in range(20):
        a = math.tau * i / 20
        lump(k, (92, 74, k.rng.uniform(36, 70)), (268 * math.cos(a), 116 * math.sin(a), 10), i, bumps=0.1, seg=12, rows=7, mat="Coral", sh=0.85)
    for x, s, top in ((-170, 1, 118), (-20, -1, 150), (150, 1, 140), (178, -1, 124), (-150, -1, 126)):
        p = m.inverted() @ Vector((x, 0, 0))
        k.sweep(curve([(x - 20, s * 138, 6), (x - 8, s * 128, top * 0.5), (x, s * 112, top * 0.86), (x + 10, s * 84, top)], 14), [19, 13, 9, 3], 10, flat=0.6, mat="Coral", sh=0.95)


def SM_DreamPool(k):
    """A shallow bowl with a lip of folds. What fills it is not water, and it keeps a face for a while."""
    seg = 44
    k.lathe([(182, 0), (186, 6), (180, 16), (168, 22), (154, 22), (146, 15), (142, 8), (120, 4), (0, 3)], seg, mat="Coral", ang=80, sh=0.9, lobe=lambda a, t: 1 + 0.022 * math.sin(9 * a) * (1 - t))
    k.lathe([(144, 11), (90, 11.4), (0, 11.8)], 36, mat="Water", ang=80, sh=0.85)
    k.lathe([(66, 11.9), (0, 12.6)], 26, mat="Glow", ang=80, sh=0.45)
    for i in range(12):
        a = 30 * i
        k.ball((58, 88, 30), M=T(*polar(163, a, 14)) @ RZ(a), seg=12, rows=7, mat="Coral", sh=k.rng.uniform(0.8, 1.0))
        if i % 2:
            pearl(k, polar(147, a + 15, 19), k.rng.uniform(4, 7))
    for i in range(3):
        k.torus(40 + 26 * i, 0.9, (0, 0, 12.6 - 0.2 * i), seg=36, sides=4, mat="Shell", sh=0.9)
    for i in range(6):                                         # pale stalks that lean over it
        a = 60 * i + 10
        k.sweep(curve([polar(176, a, 8), polar(172, a, 26), polar(156, a, 33)], 7), [4, 2.6, 1.6], 7, mat="Bone", sh=0.85)
        k.ball(5.4, polar(154, a, 33), 8, 6, mat="Amber", sh=0.8)


# ---------------------------------------------------------------- Hazards

def SM_HazardTram(k):
    """The night tram, along X, with nobody at the brake: rounded ends, lit windows, a lamp and a bell on both of them."""
    for s in (-1, 1):
        for x in (-92, 92):
            wheel(k, T(x, s * 52, 18) @ RX(90), 18, 6, 6, mat="Steel")
        k.box((250, 6, 12), (0, s * 56, 22), c=2, mat="Steel", sh=0.8)
    out = [(154, 0), (150, 34), (132, 60), (112, 68), (-112, 68), (-132, 60), (-150, 34), (-154, 0), (-150, -34), (-132, -60), (-112, -68), (112, -68), (132, -60), (150, -34)]
    k.plate(out, 12, (0, 0, 40), c=2, mat="Wood", sh=0.8)
    k.plate([(x * 0.97, y * 0.96) for x, y in out], 58, (0, 0, 75), c=2, mat="Cloth", sh=0.85)
    k.plate([(x * 0.99, y * 0.99) for x, y in out], 6, (0, 0, 106), c=2, mat="Brass", sh=0.9)
    k.plate([(x * 0.93, y * 0.90) for x, y in out], 72, (0, 0, 144), c=1, mat="Amber", sh=0.5)
    k.plate([(x * 0.98, y * 0.97) for x, y in out], 10, (0, 0, 184), c=2, mat="Wood", sh=0.9)
    k.plate([(x * 1.03, y * 1.06) for x, y in out], 8, (0, 0, 192), c=3, mat="Linen", sh=0.85)
    k.plate([(x * 0.78, y * 0.62) for x, y in out], 18, (0, 0, 204), c=5, mat="Linen", sh=0.7)
    for i, (x, y) in enumerate(out):                           # posts between the windows
        k.box((7, 7, 76), M=T(x * 0.95, y * 0.93, 145) @ RZ(math.degrees(math.atan2(y, x))), c=1, mat="Wood", sh=0.9)
    for x in (-74, -37, 0, 37, 74):
        for s in (-1, 1):
            k.box((6, 5, 76), (x, s * 63, 145), c=1, mat="Wood", sh=0.9)
    for s in (-1, 1):
        k.lathe([(14, 0), (15, 3), (13, 9), (11, 9)], 18, M=T(s * 147, 0, 78) @ RY(90 * s), mat="Brass")
        k.lathe([(12, 6), (6, 9), (0, 10)], 16, M=T(s * 147, 0, 78) @ RY(90 * s), mat="Glow")
        k.lathe([(9, 0), (8.6, 3), (5, 9), (0, 11)], 14, (s * 128, 0, 213), mat="Brass")
        k.sweep(curve([(s * 140, -52, 34), (s * 156, -26, 26), (s * 158, 0, 24), (s * 156, 26, 26), (s * 140, 52, 34)], 12), 3, 7, mat="Steel")
        for y in (-40, 40):
            k.box((3, 3, 60), M=T(s * 146, y, 74), c=0.6, mat="Brass")
    for i in range(5):                                         # painted panels along the side
        for s in (-1, 1):
            k.box((42, 2, 38), (-92 + 46 * i, s * 65.6, 76), c=1, mat="Shell", sh=0.85)
    for y in (-1, 1):
        k.box((60, 6, 6), (0, y * 72, 34), c=1.5, mat="Wood", sh=0.8)
    k.sweep(curve([(0, 0, 212), (-12, 0, 222), (-40, 0, 228)], 7), 2, 6, mat="Steel")


def SM_HazardTramRail(k):
    """One cell of rail: two brass lines worn bright, sleepers of stone. Ends meet the next piece."""
    for s in (-1, 1):
        k.box((400, 5, 5), (0, s * 52, 3), c=0.8, mat="Steel", sh=0.95)
        k.box((400, 12, 2), (0, s * 52, 1), c=0.4, mat="Steel", sh=0.55)
        k.box((400, 2, 3.4), (0, s * 44, 2.6), c=0.4, mat="Brass", sh=0.8)
        for i in range(8):
            for q in (-1, 1):
                k.lathe([(2.4, 0), (2, 1.4), (0, 1.8)], 6, (-175 + 50 * i, s * 52 + q * 9.5, 1.6), mat="Brass")
    for i in range(8):
        k.box((20, 178, 2.4), (-175 + 50 * i, 0, 1.2), c=0.8, mat="Slate", sh=k.rng.uniform(0.75, 1.0))
    k.box((4, 180, 2), (-125, 0, 1), c=0.4, mat="Slate")


def SM_HazardLeak(k):
    """Where the glass has dripped for years: a ring of worn stone, a shallow basin, shards of the bell with light in their edge."""
    k.lathe([(130, 0), (127, 1.6), (112, 2.6), (90, 2.2), (70, 0.9), (0, 0.6)], 44, mat="Slate", ang=80, sh=0.8, lobe=lambda a, t: 1 + 0.02 * math.sin(7 * a) * (1 - t))
    k.lathe([(84, 1.7), (40, 1.9), (0, 2.0)], 36, mat="Water", ang=80, lobe=lambda a, t: 1 + 0.06 * math.sin(3 * a + 1) * (1 - t))
    for r in (30, 56):
        k.torus(r, 0.8, (0, 0, 2.0), seg=36, sides=4, mat="Shell", sh=0.85)
    for i in range(15):
        a = 137.5 * i
        r = k.rng.uniform(78, 118)
        s = k.rng.uniform(6, 14)
        pts = [polar(s * k.rng.uniform(0.6, 1.0), 72 * j + k.rng.uniform(-18, 18))[:2] for j in range(5)]
        k.plate(pts, 1.6, M=T(*polar(r, a, 3.4)) @ RZ(k.rng.uniform(0, 360)) @ RX(k.rng.uniform(-7, 7)), c=0.3, mat="Glass", ang=20)
    k.ball(4, (96, 0, 4), 8, 5, mat="Glass")


def SM_HazardLeakJet(k):
    """The sea coming through: a twisted column, thinner in the middle, that breaks into a crown at the floor."""
    k.lathe([(52, 640), (44, 600), (34, 480), (30, 340), (31, 180), (38, 70), (48, 26), (58, 8), (60, 0)], 28, mat="Water", ang=80, lobe=lambda a, t: 1 + 0.10 * math.sin(4 * a + 9 * t) + 0.05 * math.sin(7 * a - 14 * t), sh=0.9)
    for j in range(5):
        k.sweep([polar(37 + 12 * (1 - min(1, t * 6)) + 8 * t * t, 72 * j + 260 * t, 6 + 628 * t) for t in (i / 24 for i in range(25))], lambda t: 5.4 - 2 * t, 7, mat="Shell", sh=0.95)
    for i in range(14):                                        # crown
        a = 360 / 14 * i
        h = 26 + 20 * ((i * 0.618) % 1)
        k.sweep(curve([polar(50, a, 3), polar(60, a, h * 0.7), polar(68, a + 4, h), polar(71.5, a + 6, h * 0.72)], 9), [8, 6, 3.6, 1.6], 7, mat="Water" if i % 2 else "Shell", sh=0.95)
    k.torus(66, 8, M=T(0, 0, 5) @ SC(1, 1, 0.6), seg=30, sides=7, mat="Shell", sh=0.85)


def SM_HazardGulp(k):
    """A mouth in the floor, shut: folds that turn inwards like a rosette, ivory nubs on the rim that show where it reaches."""
    seg = 60
    k.sheet(lambda u, v: polar(lerp(166, 5, v), 360 * u, 3 + 30 * math.sin(math.pi * min(1, v * 1.12)) ** 1.2 - 10 * smooth01((v - 0.8) / 0.2) + 6 * math.sin(math.radians(360 * u * 10) + 5 * v) * math.sin(math.pi * v)), seg, 12, t=4, wrap=True, mat="Coral", sh=lambda p: 0.55 + 0.45 * smooth01((p.z - 4) / 28))
    k.ball((46, 46, 18), (0, 0, 16), 14, 7, mat="Skin", sh=0.35)
    for i in range(10):
        a = 36 * i
        k.sweep(curve([polar(150, a, 10), polar(112, a + 10, 38), polar(68, a + 24, 40), polar(26, a + 44, 24)], 12), [6, 10, 8, 4], 9, mat="Coral", sh=1.0)
        h = 62 if i % 2 else 50
        k.sweep(curve([polar(158, a + 18, 2), polar(156, a + 18, h * 0.55), polar(143, a + 18, h)], 8), [11, 9.4, 4.5], 9, mat="Bone", sh=0.95)
        k.ball(9, polar(143, a + 18, h), 9, 6, mat="Bone")
        k.torus(12, 3.6, M=T(*polar(158, a + 18, 6)), seg=14, sides=6, mat="Coral", sh=0.9)
    k.torus(162, 7, M=T(0, 0, 4) @ SC(1, 1, 0.8), seg=44, sides=8, mat="Coral", sh=0.85)
    k.sweep(curve([polar(158, 90, 4), polar(155, 90, 40), polar(141, 90, 66)], 8), [12, 10, 5], 9, mat="Bone")
    k.ball(8, polar(141, 90, 66), 9, 6, mat="Bone")


def SM_HazardSour(k):
    """A cluster of little craters that well up. The pool itself is drawn by the game; this is where it comes from."""
    k.lathe([(126, 0), (122, 3), (96, 6), (60, 7), (0, 7)], 40, mat="Coral", ang=80, sh=0.7, lobe=lambda a, t: 1 + 0.035 * math.sin(6 * a + 1) * (1 - t))
    for i, (x, y, r, h) in enumerate(((0, 0, 40, 33), (66, 18, 24, 21), (-40, 58, 26, 24), (-62, -30, 22, 18), (24, -66, 27, 25), (52, 70, 14, 12), (-14, 96, 13, 11), (-92, 26, 14, 12), (80, -42, 13, 11))):
        k.lathe([(r * 1.3, 0), (r * 1.1, h * 0.3), (r * 0.9, h * 0.76), (r * 0.72, h), (r * 0.52, h * 0.95), (r * 0.44, h * 0.6)], 18, (x, y, 3), mat="Coral", ang=80, lobe=lambda a, t, i=i: 1 + 0.05 * math.sin(5 * a + i))
        k.lathe([(r * 0.52, h * 0.78), (r * 0.3, h * 0.84), (0, h * 0.86)], 14, (x, y, 3), mat="Kelp", ang=80, sh=0.95)
        for j in range(3):
            k.ball(r * 0.15 * (1 + 0.5 * j % 2), (x + r * 0.26 * math.cos(2.1 * j + i), y + r * 0.26 * math.sin(2.1 * j + i), 3 + h * 0.88), 7, 5, mat="Glow", sh=0.55)
    for i in range(10):
        vein(k, [polar(40, 36 * i + 8, 8), polar(80, 36 * i + 14, 7), polar(118, 36 * i + 6, 3)], 2.4, mat="Kelp", sh=0.7)
