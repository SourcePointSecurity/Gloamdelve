"""World art of version three: the Ink Archive, the Frosted Pumps, the Mooring, machines, thrown things, things to use,
pieces that make a room, and the hazards of the new regions. One function per mesh in GloamMeshListWorld3.inl.

Shape language, so a room reads at a glance from 15 metres:
  Ink     upright spines and long shelves, turned wood, curled sheets, scroll ends in rows; black gloss between the boards
  Frost   round pipes and plates under smooth lobes of ice, everything hung with icicles
  Moor    crooked planks, rope lashings, tarred posts, warm lamps; nothing is square
  Mach    clean brass clockwork with one lit eye, keys and springs that show
Each biome has three trims: a heavy cornice, a thin band at eye height and a skirting at the foot.
"""
import math

from mathutils import Vector

from kit_common import (RX, RY, RZ, SC, T, aim, arc_band, curve, lerp, polar, round_rect, smooth01, table, wob)  # noqa: F401
from kit_world import (bed, crazy, damp_foot, drum, flag, lamp_core, octo, pebbles, rivets, tick_ring)  # noqa: F401
from kit_world2 import (blade, burst, cockle, flange, gauge, hold, lump, pipe, plate_field, relief, shard, starfish, wheel)  # noqa: F401


# ---------------------------------------------------------------- Shared pieces

def page(k, m, w=30.0, h=42.0, curl=0.0, roll=0.0, nu=3, nv=4, sh=1.0, mat="Paper", thick=0.35):
    """A loose sheet, w along X and h along Y. curl lifts two sides, roll one corner."""
    a, b = k.rng.uniform(-1, 1), k.rng.uniform(-1, 1)

    def leaf(u, v):
        x, y = u - 0.5, v - 0.5
        lift = curl * (4 * x * x) + curl * 0.4 * math.sin(y * 5 + a * 3) * (0.5 + x) + roll * max(0.0, x * (1 if a > 0 else -1) + y * (1 if b > 0 else -1) - 0.35) ** 2 * 6
        return (x * w * (1 - 0.05 * abs(curl) / 10), y * h, lift)
    k.sheet(leaf, nu, nv, t=thick, M=m, mat=mat, sh=sh, wear=0.0)


def lie_flat(k, top=2.4):
    """Loose things on a floor tile stay inside the tile and under the foot."""
    for i, p in enumerate(k.v):
        if abs(p.x) > 200 or abs(p.y) > 200 or p.z > top:
            k.v[i] = Vector((max(-200, min(200, p.x)), max(-200, min(200, p.y)), min(p.z, top)))


def tome(k, m, w=26.0, h=36.0, t=7.0, sh=1.0, mat=None, bands=2):
    """A closed book for piles: cheaper than Kit.book and with raised bands on the spine. Spine at -X."""
    mat = mat or k.rng.choice(("Cloth", "Leather", "Leather", "Cloth", "Slate"))
    b = max(0.7, t * 0.12)
    for s in (-1, 1):
        k.box((w, h, b), (0, 0, s * (t - b) / 2), c=0.35, M=m, mat=mat, sh=sh)
    k.box((w * 0.93, h * 0.94, t - 2 * b), (-0.2, 0, 0), c=0, M=m, mat="Paper", sh=0.92 * sh)
    k.box((2.2, h, t), (-w / 2, 0, 0), c=0.8, M=m, mat=mat, sh=0.9 * sh)
    for i in range(bands):
        k.box((1.4, h * 0.05, t * 0.96), (-w / 2 - 0.9, h * (i + 0.5) / bands - h / 2, 0), c=0.3, M=m, mat="Brass" if i % 2 else mat, sh=sh)


def pile(k, x, y, z, count, w=26.0, twist=24.0, drift=2.0, top=None):
    """Books lying on each other. Returns the height reached."""
    for i in range(count):
        t = k.rng.uniform(5, 10)
        s = k.rng.uniform(0.78, 1.12)
        x += k.rng.uniform(-drift, drift)
        y += k.rng.uniform(-drift, drift)
        tome(k, T(x, y, z + t / 2) @ RZ(k.rng.uniform(-twist, twist) + 90 * k.rng.randint(0, 3)), w * s, w * 1.38 * s, t - 0.3, sh=k.rng.uniform(0.8, 1.0), bands=1 if i % 2 else 2)
        z += t
        if top and z > top:
            break
    return z


def open_book(k, m, w=30.0, h=40.0, t=4.0, mat="Leather", nu=6):
    """An open book lying on its back, both halves arched."""
    for s in (-1, 1):
        def half(u, v, s=s):
            return (s * u * w, (v - 0.5) * h, t * (0.35 + 1.0 * math.sin(math.pi * min(1, u * 0.86 + 0.14)) ** 0.7))
        k.sheet(half, nu, 2, t=0.9, M=m, mat="Paper", wear=0.0)
        k.box((w * 0.98, h * 0.97, t * 0.7), (s * w * 0.5, 0, t * 0.42), c=0.4, M=m, mat="Paper", sh=0.8)
        k.box((w * 1.06, h * 1.06, 0.9), (s * w * 0.53, 0, 0.2), c=0.3, M=m, mat=mat)


def scroll(k, m, r=4.0, length=34.0, seg=10, sh=1.0, tie=True):
    """A rolled sheet along X of m, its windings showing at both ends."""
    a = m @ T(-length / 2, 0, 0) @ RY(90)
    k.lathe([(r * 0.55, 1.6), (r * 0.94, 0), (r, 0.5), (r * 0.99, length - 0.5), (r * 0.94, length), (r * 0.55, length - 1.6)], seg, M=a, mat="Paper", sh=sh, ang=45,
            lobe=lambda q, t: 1 + 0.05 * math.sin(q))
    if tie:
        k.lathe([(r * 1.03, -1.2), (r * 1.08, 0), (r * 1.03, 1.2)], seg, M=m @ RY(90), mat="Cloth", sh=0.9)


def icicle(k, at, length, r, sh=1.0, seg=7, lean=(0, 0)):
    """Hangs down from at."""
    k.lathe([(0, -length), (r * 0.16, -length * 0.82), (r * 0.36, -length * 0.55), (r * 0.52, -length * 0.42), (r * 0.66, -length * 0.2), (r, 0), (r * 0.9, r * 0.35)], seg,
            M=T(*at) @ RX(lean[0]) @ RY(lean[1]) @ RZ(k.rng.uniform(0, 60)), mat="Ice", ang=70, sh=lambda p: sh * (0.78 + 0.22 * smooth01((at[2] - p.z) / max(1, length))),
            lobe=lambda a, t: 1 + 0.10 * math.sin(3 * a + t * 5), wear=lambda p: 0.8 * smooth01((at[2] - p.z) / max(1.0, length) - 0.2))


def fringe(k, x, y0, y1, z, longest, count, r=2.6, spread=1.6):
    """A row of icicles along Y."""
    for i in range(count):
        y = lerp(y0, y1, (i + 0.5) / count) + k.rng.uniform(-3, 3)
        q = 0.25 + 0.75 * k.rng.random() ** 1.6
        icicle(k, (x + k.rng.uniform(-spread, spread), y, z), longest * q, r * (0.6 + 0.5 * q))


def ice_lobes(k, spots, sh=1.0, flat=0.42, seed=0, seg=16, rows=9):
    """Smooth cushions of ice grown onto something: (x, y, z, size)."""
    for i, (x, y, z, s) in enumerate(spots):
        k.ball((s, s * k.rng.uniform(0.8, 1.2), s * flat), (x, y, z), seg, rows, mat="Ice", bump=lambda d, i=i: 1 + 0.14 * wob(d, 0.6, i + seed) + 0.05 * wob(d, 0.25, i + seed),
               sh=lambda p: sh * (0.86 + 0.14 * wob(p, 20, 3)), wear=lambda p: 0.35 * smooth01(wob(p, 16, seed + 2) + 0.3))


def rope(k, points, r=2.0, n=None, turns=2.4, mat="Linen", sh=1.0):
    """Three strands laid round each other."""
    pts = curve(points, n or max(8, 5 * len(points)))
    length = sum((b - a).length for a, b in zip(pts, pts[1:]))
    sec = [((1 + 0.18 * math.cos(3 * math.tau * i / 9)) * math.cos(math.tau * i / 9), (1 + 0.18 * math.cos(3 * math.tau * i / 9)) * math.sin(math.tau * i / 9)) for i in range(9)]
    k.sweep(pts, r, section=sec, twist=turns * 360 * length / max(1, 40 * r), mat=mat, sh=sh, ang=60)


def lashing(k, m, r, turns=4, thick=1.7, mat="Linen"):
    """Rope wound round a post. m stands on the axis, turns pile up along Z."""
    for i in range(turns):
        k.torus(r + thick * 0.5, thick, M=m @ T(0, 0, (i - (turns - 1) / 2) * thick * 1.85) @ RX(k.rng.uniform(-3, 3)), seg=16, sides=6, mat=mat, sh=k.rng.uniform(0.85, 1.0))


def board(k, size, at=(0, 0, 0), M=None, sh=None, mat="Wood", c=1.1, **kw):
    """A sawn plank with bevelled edges, slightly bowed. Cheaper than Kit.stone."""
    sh = k.rng.uniform(0.78, 1.0) if sh is None else sh
    k.box(size, at, c=c, M=M, mat=mat, sh=sh, **kw)


def beam(k, a, b, w=10.0, h=None, mat="Wood", c=1.4, spin=0.0, sh=None):
    """Squared timber from a to b."""
    a, b = Vector(a), Vector(b)
    k.box((w, h or w, (b - a).length), (0, 0, (b - a).length / 2), c=c, M=aim(b - a, a) @ RZ(spin), mat=mat, sh=k.rng.uniform(0.82, 1.0) if sh is None else sh)


def post(k, x, y, z0, z1, r, seg=12, mat="Wood", lean=(0, 0), sh=None, top=True):
    """A round pile, a little out of true, with a chamfered head."""
    sh = k.rng.uniform(0.84, 1.0) if sh is None else sh
    f = k.rng.uniform(0, 9)
    k.lathe([(r * 1.04, 0), (r, (z1 - z0) * 0.3), (r * 0.95, (z1 - z0) * 0.7), (r * 0.94, z1 - z0 - r * 0.22), (r * 0.74, z1 - z0) if top else (r * 0.94, z1 - z0)], seg,
            M=T(x, y, z0) @ RX(lean[0]) @ RY(lean[1]), mat=mat, sh=sh, ang=40, lobe=lambda a, t: 1 + 0.05 * math.sin(3 * a + f) + 0.03 * math.sin(7 * a + 2 * f + 2 * t))


def hung_lamp(k, at, r=8.0, h=20.0, mat="Brass", cord=0.0):
    """A small lantern with a cap and four wires. at is the middle of its glass."""
    x, y, z = at
    lamp_core(k, (x, y, z - h * 0.45), r * 0.72, h * 0.9, 12)
    k.lathe([(r * 0.86, 0), (r * 0.92, h * 0.05), (r * 0.7, h * 0.1), (0, h * 0.1)], 14, (x, y, z - h * 0.55), mat=mat)
    k.lathe([(r * 1.06, 0), (r * 1.1, h * 0.06), (r * 0.42, h * 0.26), (r * 0.3, h * 0.36), (0, h * 0.4)], 14, (x, y, z + h * 0.42), mat=mat)
    for i in range(4):
        q = [Vector((x, y, z)) + Vector(polar(r * f, 90 * i + 45, h * g)) for f, g in ((0.84, -0.5), (1.0, 0.0), (0.92, 0.44))]
        k.sweep(curve(q, 6), 0.5, 5, mat=mat)
    k.torus(r * 0.3, 0.6, M=T(x, y, z + h * 0.86) @ RX(90), seg=10, sides=5, mat=mat)
    if cord:
        k.sweep([(x, y, z + h * 0.9), (x, y, z + h * 0.9 + cord)], 0.6, 5, mat="Linen")


def shelf_books(k, x, y0, y1, z, depth, tall, thin=5.0, wide=11.0, gap=0.08, bands=0.6):
    """Books upright on a shelf, spines to +X, with leaning ones and gaps."""
    y = y0
    while y < y1 - thin:
        w = min(k.rng.uniform(thin, wide), y1 - y)
        if k.rng.random() < gap:
            y += k.rng.uniform(5, 15)
            continue
        h = tall * k.rng.uniform(0.62, 0.97)
        mat = k.rng.choice(("Cloth", "Leather", "Leather", "Cloth", "Slate", "Paper"))
        lean = 0.0 if k.rng.random() < 0.8 else k.rng.uniform(-9, 9)
        m = T(x + k.rng.uniform(-3.5, 0), y + w / 2, z) @ RX(lean)
        k.box((depth, w - 0.5, h), M=m @ T(-depth / 2, 0, h / 2), c=0.9, mat=mat, sh=k.rng.uniform(0.62, 1.0))
        if k.rng.random() < bands:
            k.box((0.9, w - 0.3, 1.5), M=m @ T(0.1, 0, h * k.rng.choice((0.74, 0.82, 0.2))), c=0, mat="Brass", sh=0.95)
        y += w


def carved_cornice(k, z0, z1, depth, x=0.0, teeth=16, mat="Wood"):
    """Heavy moulding along Y with a row of dentils: the first trim of the Archive."""
    h = z1 - z0
    prof = [(-20, 0), (depth * 0.52, 0), (depth * 0.60, h * 0.16), (depth * 0.60, h * 0.34), (depth * 0.86, h * 0.60), (depth, h * 0.66), (depth, h * 0.92), (depth * 0.95, h), (-20, h)]
    k.plate([(p[0] + x, p[1]) for p in prof], 400, M=T(0, 0, z0) @ RX(90), c=0.0, mat=mat, ang=34, wear=lambda p: 0.8 if p.x > depth * 0.93 + x and p.z > z0 + h * 0.6 else 0.0)
    for i in range(teeth):
        k.box((depth * 0.24, 400 / teeth * 0.52, h * 0.24), (x + depth * 0.66, -200 + 400 / teeth * (i + 0.5), z0 + h * 0.42), c=0.7, mat=mat, sh=0.95)


# ---------------------------------------------------------------- Ink Archive

def parquet(k, mat="Wood", missing=0.05, sink=0.0, sh=1.0):
    """Basket-weave boards: sixteen fields of five boards, crosswise by turns. Joins the next tile whichever way it is turned.
    Where a board is gone, black ink stands in the hole."""
    k.ground(lambda x, y: -5.2 + 0.5 * wob((x, y, 0), 60, 2) * smooth01((200 - max(abs(x), abs(y))) / 40), 10, mat="Ink", sh=0.9)
    k.box((400, 400, 10), (0, 0, -15), c=0, sh=0.3, mat=mat, part=0.0)
    for i in range(4):
        for j in range(4):
            cx, cy = -150 + 100 * i, -150 + 100 * j
            way = 90 if (i + j) % 2 else 0
            for b in range(5):
                rim = i in (0, 3) or j in (0, 3)
                if k.rng.random() < missing and not (rim and (b in (0, 4) or k.rng.random() < 0.6)):
                    if k.rng.random() < 0.5:                  # a broken end is left
                        w = k.rng.uniform(24, 52)
                        k.box((w, 18.6, 5), M=T(cx, cy, -2.9 - sink) @ RZ(way) @ T(-49.4 + w / 2, -40 + 20 * b, 0) @ RY(1.5), c=0.9, mat=mat, sh=0.8 * sh)
                    continue
                drop = -k.rng.choice((0, 0, 0, 0.35, 0.7, 1.1)) - sink
                m = T(cx, cy, drop - 2.6) @ RZ(way) @ T(0, -40 + 20 * b, 0)
                if not rim:
                    m = m @ RY(k.rng.uniform(-0.4, 0.4)) @ RX(k.rng.uniform(-1.2, 1.2))
                k.box((99.2, 19.3, 5), M=m, c=0.9, mat=mat, sh=sh * k.rng.uniform(0.74, 1.0))
            for b in range(5):                                # pegs
                if k.rng.random() < 0.35:
                    p = RZ(way) @ Vector((k.rng.choice((-44, 44)), -40 + 20 * b, 0))
                    k.lathe([(1.5, 0), (1.2, 0.5), (0, 0.6)], 8, (cx + p.x, cy + p.y, -0.4 - sink), mat="Brass", sh=0.8)


def SM_Ink_Floor(k):
    """Old library boards, warped by the damp."""
    k.tile = True
    parquet(k)
    page(k, T(70, -60, 0.6) @ RZ(28), 28, 39, 0.8, 0.5)
    page(k, T(-96, 104, 0.5) @ RZ(-50), 25, 34, 0.6, 0.5, sh=0.9)
    k.box((2, 2, 1), (0, 0, -0.5), c=0, mat="Wood")
    lie_flat(k)
    k.grow = lambda p: 0.6 if p.z < -2.0 else 0.35 * smooth01(1.4 * wob(p, 80, 4))


def SM_Ink_FloorAlt(k):
    """The same boards under a drift of fallen pages."""
    k.tile = True
    parquet(k, missing=0.02, sink=0.3, sh=0.85)
    for i in range(46):
        q = 168 * math.sqrt((i + 0.4) / 46)
        p = polar(q, 137.5 * i + k.rng.uniform(-12, 12))
        x, y = max(-172, min(172, p[0] * 1.12)), max(-172, min(172, p[1] * 1.12))
        s = k.rng.uniform(0.85, 1.25)
        page(k, T(x, y, 0.3 + 0.3 * (i % 5)) @ RZ(k.rng.uniform(0, 360)) @ RX(k.rng.uniform(-1.5, 1.5)), 30 * s, 42 * s, k.rng.uniform(0.0, 0.7), k.rng.choice((0, 0, 0.5)), 3, 3,
             sh=k.rng.uniform(0.72, 1.0), thick=0.3)
    open_book(k, T(38, 52, 0.2) @ RZ(35), 19, 27, 1.5)
    lie_flat(k)


def SM_Ink_FloorPath(k):
    """The aisle: a worn runner on cross boards, with a channel of moving ink at each side."""
    k.tile = True
    k.box((400, 400, 8), (0, 0, -16), c=0, sh=0.3, part=0.0)
    for i in range(20):                                       # boards across the way
        k.box((19.3, 262, 5), (-190 + 20 * i, 0, -2.6 - k.rng.choice((0, 0, 0.3, 0.7))), c=0.9, sh=k.rng.uniform(0.76, 1.0))
    for s in (-1, 1):
        k.box((400, 9, 9), (0, s * 135.4, -4.5), c=1.4, sh=0.95)
        k.box((400, 21, 7), (0, s * 189.2, -3.5), c=1.2, sh=0.9)
        k.box((400, 3, 1.4), (0, s * 135.4, -0.2), c=0.3, mat="Brass")
        k.ground(lambda x, y: -4.6 + 0.8 * wob((x, y * 2, 1), 34, 3) * smooth01((200 - abs(x)) / 40), 12, size=(400, 41), mat="Ink", M=T(0, s * 159.4, 0))
        for x in (-150, -50, 50, 150):                        # brass clamps over the channel
            k.box((5, 46, 1.6), (x, s * 159, -0.7), c=0.5, mat="Brass", sh=0.9)
            for q in (138, 181):
                k.rivet((x, s * q, 0.0), r=1.7, seg=8)

    def cloth(u, v):
        x, y = (u - 0.5) * 400, (v - 0.5) * 118
        calm = smooth01((200 - abs(x)) / 30)
        return (x, y, 0.55 + calm * (0.5 * wob((x, y, 0), 40, 5) + 0.8 * max(0, wob((x * 0.4, y * 2, 3), 40, 6))))
    k.sheet(cloth, 26, 8, t=0.8, mat="Cloth", wear=lambda p: 0.45 * smooth01(1 - abs(p.y) / 34 + 0.7 * wob(p, 30, 2)))
    for s in (-1, 1):
        k.box((400, 4, 0.9), (0, s * 52, 1.0), c=0.3, mat="Brass", sh=0.75)
    k.box((2, 2, 1), (0, 199, -0.5), c=0)
    k.grow = lambda p: 0.5 if p.z < -3 else 0.0


def SM_Ink_Wall(k):
    """Stacks from floor to cornice: cupboards below, four shelves of books, a brass rail for the ladder."""
    k.sill = "Wood"
    k.box((6, 400, 292), (-16, 0, 150), c=0, sh=0.32, part=0.0)
    k.box((34, 400, 9), (-1, 0, 4.5), c=1.6, sh=0.85)
    for i in range(4):                                        # panelled cupboards at the foot
        y = -150 + 100 * i
        k.box((28, 98.6, 50), (-3, y, 34), c=1.4, sh=k.rng.uniform(0.8, 0.95))
        for s in (-1, 1):
            k.box((3, 40, 38), (12, y + s * 23.5, 34), c=1.3, sh=k.rng.uniform(0.88, 1.0))
            k.box((2, 27, 25), (13.8, y + s * 23.5, 34), c=0.9, sh=0.85)
            k.ball(3.4, (15, y + s * 7, 37), 9, 6, mat="Brass")
    k.box((36, 400, 5), (0, 0, 61.5), c=1.5, sh=1.0)
    for y in (-197, -100, 0, 100, 197):                       # uprights with a turned half column
        w = 6 if abs(y) > 190 else 8
        k.box((30, w, 226), (-2, y, 176), c=1.0, sh=0.92)
        if abs(y) < 190:
            k.lathe([(3.4, 0), (4.2, 4), (2.6, 10), (3.4, 16), (3.1, 104), (3.4, 206), (2.6, 212), (4.2, 218), (3.6, 224)], 8, (14.5, y, 65), sh=0.97, ang=50)
    zs = (64, 121, 176, 230)
    for i, z in enumerate(zs):
        if i:
            k.box((30, 394, 4), (-2, 0, z - 2), c=0.9, sh=k.rng.uniform(0.84, 1.0))
            k.box((1.4, 394, 5.5), (13.2, 0, z - 2), c=0.4, mat="Brass", sh=0.8)
        tall = (56, 52, 51, 54)[i]
        for j in range(4):
            y0 = -194 + 100 * j if j else -193
            shelf_books(k, 9, y0 + 3, y0 + 91, z, 22, tall - 5, gap=(0.06, 0.12, 0.07, 0.10)[i])
    k.tube(1.7, 400, M=T(18.2, 200, 219) @ RX(90), seg=8, mat="Brass", ang=50)
    for y in (-150, -50, 50, 150):
        k.box((8, 3, 3), (15, y, 219), c=0.6, mat="Brass")
    carved_cornice(k, 286, 320, 20)
    k.sheet(lambda u, v: (15 + 2 * math.sin(v * 3), 128 + 26 * (u - 0.5), 66 - 40 * v), 3, 5, t=0.4, mat="Paper")      # a sheet caught on the ledge
    hold(k, 200)
    k.grow = lambda p: 0.9 * (1 - smooth01(p.z / 110)) + 0.14 * wob(p, 40, 3)


def SM_Ink_WallAlt(k):
    """The map room: a lattice of pigeonholes full of rolled charts, some of them lit from behind."""
    k.sill = "Wood"
    k.box((6, 400, 292), (-16, 0, 150), c=0, sh=0.30, mat="Wood", part=0.0)
    k.box((36, 400, 22), (0, 0, 11), c=2.2, mat="Wood", sh=0.9)
    k.box((38, 400, 5), (0, 0, 23), c=1.4, mat="Wood")
    step, z0 = 400 / 6, 27.0
    top = 284.0
    for i in range(-5, 8):                                    # two sets of slanting boards, clipped to the wall
        for lean in (-1, 1):
            y = -200 + step * i + (0 if lean > 0 else 0)
            pts = []
            for q in range(2):
                z = (z0, top)[q]
                pts.append(Vector((0, y + lean * (z - z0), z)))
            a, b = pts
            lo, hi = 0.0, 1.0
            for bound, sign in ((-200, 1), (200, -1)):        # cut at the ends of the tile
                fa, fb = (a.y - bound) * sign, (b.y - bound) * sign
                if fa < 0 and fb < 0:
                    lo, hi = 1.0, 0.0
                elif fa < 0:
                    lo = max(lo, fa / (fa - fb))
                elif fb < 0:
                    hi = min(hi, fa / (fa - fb))
            if hi - lo < 0.06:
                continue
            p, r = a.lerp(b, lo), a.lerp(b, hi)
            k.box((28 if lean > 0 else 26, 3.4, (r - p).length), (0, 0, (r - p).length / 2), c=0.7, M=T(-1, 0, 0) @ aim(r - p, p) @ RZ(0), mat="Wood", sh=k.rng.uniform(0.82, 1.0))
    for row in range(8):                                      # charts in the diamonds
        for col in range(-1, 7):
            y = -200 + step * (col + (0.5 if row % 2 == 0 else 0.0)) + step * 0.0
            z = z0 + step * 0.5 * (row + 0.0)
            if not (z0 + 14 < z + step * 0.5 < top - 10) or not -186 < y < 186:
                continue
            c = Vector((0, y, z + step * 0.5 - step * 0.5))
            if z < z0 + 8:
                continue
            kind = k.rng.random()
            if kind < 0.10:
                k.ball((12, 17, 17), (4, c.y, c.z), 12, 7, mat="Amber", sh=0.75)
                for s in (-1, 1):
                    k.torus(8.8, 0.7, M=T(5, c.y, c.z) @ RY(90) @ T(0, 0, s * 3), seg=12, sides=4, mat="Brass")
                continue
            for n in range(1 if kind < 0.3 else 3):
                a = 90 + 120 * n + k.rng.uniform(-14, 14)
                q = 7.6 if kind >= 0.3 else 0.0
                r = k.rng.uniform(4.6, 6.6)
                scroll(k, T(2 + k.rng.uniform(-3, 5), c.y + q * math.cos(math.radians(a)), c.z - 3 - q * math.sin(math.radians(a))), r, 27, 9, sh=k.rng.uniform(0.7, 1.0), tie=False)
                k.lathe([(1.4, 0), (1.9, 1), (0, 2)], 6, M=T(17, c.y + q * math.cos(math.radians(a)), c.z - 3 - q * math.sin(math.radians(a))) @ RY(90), mat="Brass")
    carved_cornice(k, 284, 320, 20, teeth=16, mat="Wood")
    hold(k, 200)
    k.grow = lambda p: 0.85 * (1 - smooth01(p.z / 100)) + 0.14 * wob(p, 40, 5)


def SM_Ink_WallLow(k):
    """Card cabinets back to back, with brass pulls, worn round on top by elbows."""
    k.sill = "Wood"
    k.box((38, 400, 8), (0, 0, 4), c=1.6, sh=0.85)
    k.box((30, 400, 42), (0, 0, 28), c=0, sh=0.6, part=0.0)
    for f in (-1, 1):
        for i in range(12):
            for j in range(2):
                y, z = -183.3 + 33.33 * i, 18.6 + 20 * j
                out = 0.0 if k.rng.random() < 0.86 else k.rng.uniform(1.0, 3.0)
                k.box((4, 31.4, 18.4), (f * (15.2 + out), y, z), c=1.1, sh=k.rng.uniform(0.78, 1.0))
                k.box((1.0, 11, 5), (f * (17.4 + out), y, z + 3.4), c=0.3, mat="Paper", sh=0.9)
                k.lathe([(2.2, 0), (2.4, 1), (0, 1.8)], 8, M=T(f * (17.2 + out), y, z - 3.6) @ RY(90 * f), mat="Brass")
    for a, b in ((-200, -66), (-66, 66), (66, 200)):
        k.stone((40, b - a - 0.8, 9), (0, (a + b) / 2, 55.2), r=2.2, rough=0.35, chip=1.2, grid=26, sh=k.rng.uniform(0.9, 1.0), mat="Wood")
    k.box((3, 400, 1.4), (15, 0, 59.4), c=0.3, mat="Brass")
    k.box((3, 400, 1.4), (-15, 0, 59.4), c=0.3, mat="Brass")
    hold(k, 200)
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 40)) + 0.3 * smooth01(1.4 * wob(p, 50, 3))


def SM_Ink_Pillar(k):
    """A turned column with a deep rope twist, a brass collar and a capital of folded leaves."""
    drum(k, 90, 14, 0, 16, r=2.6, mat="Slate", sh=0.95)
    k.lathe([(40, 16), (42, 19), (41, 24), (35, 30), (33, 36), (36, 40), (36, 45), (31, 50)], 32, ang=50)
    n = 26
    prof = [(27.5 - 3.0 * abs(i / n - 0.5) * 0, 50 + 190 * i / n) for i in range(n + 1)]
    k.lathe(prof, 48, lobe=lambda a, t: 1 + 0.13 * math.cos(4 * (a + t * 5.6)), ang=70, sh=lambda p: 0.74 + 0.26 * smooth01((math.hypot(p.x, p.y) - 24.5) / 6),
            wear=lambda p: 0.9 * smooth01((math.hypot(p.x, p.y) - 29.6) / 1.6))
    for i in range(4):                                        # a brass wire lies in the grooves
        k.sweep([polar(25.6, math.degrees(-(t / 30) * 5.6) + 45 + 90 * i, 50 + 190 * t / 30) for t in range(31)], 1.0, 5, mat="Brass")
    k.lathe([(31, 238), (35, 240), (36, 244), (36, 252), (35, 256), (31, 258)], 32, mat="Brass", ang=40)
    k.ticks(36, 16, (1.4, 2, 6), 248, long_every=4, sh=0.5, mat="Slate")
    for ring, (z, r1, r2, count, size) in enumerate(((258, 31, 41, 12, 22), (276, 34, 44, 12, 22))):
        for i in range(count):
            a = 360 / count * (i + 0.5 * ring)
            k.sheet(lambda u, v, a=a, z=z, r1=r1, r2=r2, size=size: polar(lerp(r1, r2, v ** 2.4) + 1.5 - 5 * (u - 0.5) ** 2, a + (u - 0.5) * 30 * (1 - 0.6 * v * v), z + size * (v - 0.35 * v ** 4)), 4, 5,
                    t=1.6, sh=0.95)
    k.lathe([(30, 256), (32, 280), (38, 298), (42, 303)], 28, sh=0.7)
    drum(k, 90, 14, 302, 320, r=3, sh=1.0)
    k.grow = lambda p: 0.9 * (1 - smooth01(p.z / 120)) + 0.2 * smooth01(1.4 * wob(p, 40, 3))


def SM_Ink_Light(k):
    """A bowed stand with a great paper lantern hanging in its crook, and a small one below."""
    k.lathe([(29, 0), (30, 2), (29, 5), (19, 8), (9, 10), (5, 15)], 28, mat="Wood", ang=40)
    for i in range(3):
        k.sweep(curve([(23, 0, 3), (14, 0, 16), (3, 0, 30)], 8), [2.6, 2.0, 1.4], 7, M=T(-4, 0, 0) @ RZ(120 * i + 60), mat="Brass")
    k.sweep(curve([(-4, 0, 8), (-8, 0, 70), (-17, 0, 140), (-15, 0, 192), (0, 0, 214), (12, 0, 204)], 30), [4.6, 3.8, 3.2, 2.8, 2.2, 1.4], 10, mat="Wood")
    k.ball(5, (12.5, 0, 203), 10, 7, mat="Brass")
    k.lathe([(3.8, -4), (4.8, -3), (4.8, 3), (3.8, 4)], 14, M=T(-15.5, 0, 126), mat="Brass")
    for x, z, r, h in ((12, 160, 17.6, 46), (-2, 96, 9, 24)):
        bulge = lambda a, t: 1 + 0.030 * math.cos(12 * a)
        prof = [(r * (0.40 + 0.60 * math.sin(math.pi * (0.06 + 0.88 * i / 14)) ** 0.75) * (1.0 + (0.018 if i % 2 else -0.018)), h * (i / 14 - 0.5)) for i in range(15)]
        k.lathe(prof, 24, (x, 0, z), mat="Amber", lobe=bulge, ang=80, sh=lambda p, z=z, h=h: 0.55 + 0.35 * smooth01(1 - abs(p.z - z) / h * 1.6))
        for i in range(1, 14, 3):
            rr, zz = prof[i]
            k.torus(rr * 1.02, 0.55, (x, 0, z + zz), seg=24, sides=4, mat="Paper")
        for s in (-1, 1):
            k.lathe([(r * 0.52, -1.4), (r * 0.56, 0), (r * 0.50, 1.6), (0, 2.0)], 16, M=T(x, 0, z + s * h * 0.5) @ RX(0 if s > 0 else 180), mat="Paper", sh=0.9)
        k.sweep([(x, 0, z + h / 2), (x, 0, 202 if x > 0 else 124)], 0.6, 5, mat="Linen")
        for q in (-1, 0, 1):
            k.sweep([(x + q * 1.6, 0, z - h / 2), (x + q * 2.4, q, z - h / 2 - r * 0.9)], [0.7, 0.9, 0.4], 5, mat="Cloth")
    k.sweep(curve([(-14, 0, 128), (-6, 0, 128), (-2, 0, 124)], 6), 1.2, 6, mat="Brass")
    k.sweep(curve([(-6, 0, 210), (-3, 0, 218), (2, 0, 219)], 6), [1.8, 1.4, 0.7], 6, mat="Wood")


def SM_Ink_Big(k):
    """The great folio: a book the size of a boat, open on its cradle, with ink running over its edge."""
    for s in (-1, 1):                                         # the cradle
        beam(k, (-78, s * 62, 0), (-40, s * 56, 96), 13, 11)
        beam(k, (84, s * 62, 0), (56, s * 54, 52), 13, 11)
        beam(k, (-92, s * 66, 6), (98, s * 66, 6), 12, 14)
        k.lathe([(8, 0), (9, 2), (5, 5), (7, 9), (0, 13)], 14, (-42, s * 57, 100), mat="Brass")
    beam(k, (-40, -70, 84), (-40, 70, 84), 11)
    beam(k, (54, -70, 44), (54, 70, 44), 11)
    tilt = T(2, 0, 84) @ RY(24)
    for s in (-1, 1):
        def leaf(u, v, s=s):                                  # the block of pages, arched towards the spine
            y = s * (3 + 94 * u)
            z = 20 * math.sin(math.pi * min(1, 0.10 + 0.88 * u)) ** 0.65 + 3
            return ((v - 0.5) * 168, y, z)
        for t in range(4):
            k.sheet(lambda u, v, t=t: Vector(leaf(u * (1 - 0.015 * t), v)) - Vector((0, 0, 3.4 * t * (1 - 0.35 * u))), 12, 5, t=3.0, M=tilt, mat="Paper", sh=1.0 - 0.1 * t, wear=0.0)
        k.box((182, 100, 4), (0, s * 52, -9), c=1.4, M=tilt @ RX(s * 2.5), mat="Leather")
        for x in (-84, 84):                                   # corner irons
            k.box((18, 18, 5.4), (x * 0.985, s * 93, -9), c=1.2, M=tilt @ RX(s * 2.5), mat="Brass")
        for i in range(9):                                    # a few lines and a chart painted large, so that it reads from far
            k.box((3.0, (76 if i % 4 else 40) * 0.9, 0.5), M=tilt @ T(-66 + 12.5 * i, s * 46, 23.4 + 0.2 * abs(i - 4)) @ RX(-s * 1.0), c=0, mat="Ink", sh=0.8) if s < 0 else None
    for r in (32, 22):
        k.ring(r, 1.8, 0.8, M=tilt @ T(-10, 47, 24.2) @ RX(1), seg=36, mat="Ink")
    for i in range(8):
        k.box((26 if i % 2 else 34, 1.6, 0.8), M=tilt @ T(-10, 47, 24.2) @ RZ(45 * i) @ T(12, 0, 0), c=0, mat="Ink")
    for i in range(3):                                        # loose leaves lifting off
        m = tilt @ T(-74 + 20 * i, -66 + 30 * i, 34 + 13 * i) @ RZ(24 * i + 8) @ RX(-20 - 9 * i)
        page(k, m, 34, 46, 6, 5, 5, 6)
    # Ink runs off the lower edge and stands round the feet.
    for y, w, z in ((-58, 13, 0), (-34, 7, 18), (24, 9, 6)):
        q = tilt @ Vector((86, y, 9))
        k.sweep(curve([tilt @ Vector((40, y + 6, 23)), tilt @ Vector((78, y, 16)), q + Vector((5, 0, -4)), (q.x + 7, y, lerp(q.z, z, 0.6)), (q.x + 8, y, z + 1)], 16), [w * 0.3, w * 0.7, w * 0.6, w * 0.45, w * 0.7],
                8, flat=0.5, mat="Ink", up=(0, 1, 0))
    k.lathe([(1, 2.6), (0.93, 2.2), (0.98, 0.6), (1.0, 0)][::-1], 40, M=T(88, -20, 0) @ SC(42, 72, 1), mat="Ink", lobe=lambda a, t: 1 + 0.11 * math.sin(3 * a) + 0.07 * math.sin(7 * a + 1))
    # The well and its quill.
    k.lathe([(20, 0), (23, 3), (24, 20), (18, 30), (11, 34), (11, 40), (14, 43), (10, 43), (9, 34)], 24, (-104, 60, 0), mat="Glass", sh=0.7)
    k.lathe([(17, 31), (0, 31)], 20, (-104, 60, 0), mat="Ink")
    quill = curve([(-104, 60, 30), (-108, 50, 110), (-116, 34, 180), (-104, 10, 238)], 18)
    k.sweep(quill, [1.8, 2.2, 1.8, 0.7], 7, mat="Bone")
    for s in (-1, 1):
        def vane(u, v, s=s):
            i = min(16, int((0.42 + 0.58 * v) * 17))
            p = quill[i].lerp(quill[i + 1], (0.42 + 0.58 * v) * 17 - i)
            w = 17 * math.sin(math.pi * min(1, v * 0.9 + 0.08)) ** 0.6
            return p + Vector((-0.30, -0.35 * s * 0, 0)) + Vector((s * w * u * 0.9, s * w * u * 0.55, -7 * u + 1.6 * math.sin(v * 38) * u))
        k.sheet(vane, 3, 16, t=0.6, mat="Linen")
    pile(k, 98, 70, 0, 6, 28)
    pile(k, -60, -74, 0, 4, 25)
    page(k, T(60, 72, 1) @ RZ(20), 30, 40, 2)
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 50))


def SM_Ink_Tall(k):
    """A tree of paper: a twisted trunk of old wood that puts out pages for leaves."""
    for i in range(7):
        a = 51.4 * i
        k.sweep(curve([(5, 0, 26), (16, 0, 12), (34, k.rng.uniform(-7, 7), 3), (46, k.rng.uniform(-10, 10), 0)], 9), [6, 4.6, 3, 1], 8, M=RZ(a), mat="Wood", sh=0.85)
    trunk = [curve([polar(5, 120 * j, 0), polar(6, 120 * j + 70, 60), polar(5, 120 * j + 150, 130), polar(7, 120 * j + 230, 200), polar(3, 120 * j + 260, 262)], 22) for j in range(3)]
    for path in trunk:
        k.sweep(path, [6.4, 5.4, 4.4, 3.2, 1.4], 8, mat="Wood", sh=0.9)
    count = 0
    for i in range(13):
        z = 74 + 15.2 * i
        a = 137.5 * i
        reach = lerp(38, 13, i / 12)
        base = Vector(polar(5, a, z))
        tip = Vector(polar(reach, a + 16, z + 20))
        path = curve([base, base.lerp(tip, 0.5) + Vector((0, 0, 9)), tip], 7)
        k.sweep(path, [2.4, 1.7, 0.7], 6, mat="Wood", sh=0.85)
        for j in range(5):
            f = 0.42 + 0.145 * j
            p = path[0].lerp(path[-1], f) + Vector((0, 0, 7 * math.sin(f * 3)))
            turn = a + 16 + (52 if j % 2 else -52) * (1 - 0.7 * (j == 4))
            s = lerp(0.95, 0.62, i / 12) * k.rng.uniform(0.85, 1.15)
            page(k, T(p.x, p.y, p.z) @ RZ(turn - 90) @ RX(-24 + k.rng.uniform(-22, 14)) @ RY(k.rng.uniform(-20, 20)) @ T(0, 11 * s, 0), 17 * s, 25 * s, 2.6, 2, 2, 3, sh=k.rng.uniform(0.72, 1.0))
            count += 1
    for i in range(4):
        page(k, T(trunk[0][-1].x, trunk[0][-1].y, 262) @ RZ(90 * i) @ RX(48) @ T(0, 8, 0), 12, 18, 2, 0, 2, 3)
    for a, q in ((30, 34), (160, 38), (250, 33), (300, 38)):
        page(k, T(*polar(q, a, 0.8)) @ RZ(a * 3), 20, 28, 1.4, 2)
    k.lathe([(1.0, 0), (0.98, 0.8), (0.9, 1.4), (0, 1.5)], 30, M=SC(44, 38, 1), mat="Ink", lobe=lambda a, t: 1 + 0.13 * math.sin(4 * a) + 0.06 * math.sin(9 * a))
    float_z = (118, 168)
    for i, z in enumerate(float_z):                           # two small lights in the crown
        p = polar(24 - 6 * i, 70 + 170 * i, z)
        k.sweep([(p[0], p[1], z + 22), (p[0], p[1], z + 7)], 0.4, 4, mat="Linen")
        k.ball((9, 9, 13), p, 12, 8, mat="Amber", sh=0.9)


def SM_Ink_Low(k):
    """A reading desk on its side among the books it held, in a pool of ink."""
    k.lathe([(0, 1.8), (0.9, 1.7), (0.98, 1.0), (1.0, 0)][::-1], 44, M=SC(76, 74, 1), mat="Ink", lobe=lambda a, t: 1 + 0.07 * math.sin(3 * a + 1) + 0.05 * math.sin(8 * a))
    desk = T(-14, 4, 34) @ RZ(18) @ RX(82)
    for i in range(4):
        k.box((108, 15.6, 5), M=desk @ T(0, -24 + 16 * i, 0), c=1.0, sh=k.rng.uniform(0.8, 1.0))
    for x in (-46, 46):
        k.lathe([(4, 0), (5, 3), (3, 8), (4.6, 22), (3, 36), (4.4, 46), (3.4, 50)], 12, M=desk @ T(x, 24, 2), ang=50)
        k.box((5, 52, 7), M=desk @ T(x, 0, 6), c=1, sh=0.85)
    k.box((94, 5, 8), M=desk @ T(0, 26, 6), c=1, sh=0.85)
    k.box((30, 26, 10), M=T(48, 34, 7) @ RZ(-32) @ RX(12), c=1.2, sh=0.9)
    k.ball(4, (62, 26, 9), 8, 6, mat="Brass")
    pile(k, 38, -34, 1, 5, 28)
    pile(k, -52, -46, 1, 3, 26)
    pile(k, 6, 58, 1, 3, 25)
    for x, y, z, a, t in ((14, -52, 11, 40, 38), (60, -8, 9, 110, 30), (-60, 24, 12, 200, 55)):
        tome(k, T(x, y, z) @ RZ(a) @ RX(t), 25, 34, 7)
    open_book(k, T(30, 12, 2) @ RZ(70), 20, 28, 3)
    for i in range(7):
        p = polar(k.rng.uniform(46, 70), 52 * i + 12)
        page(k, T(p[0], p[1], 2.4) @ RZ(k.rng.uniform(0, 360)), 21, 30, 1.4, 2, sh=0.95)
    k.grow = lambda p: 0.85 * (1 - smooth01(p.z / 26))


def SM_Ink_Clutter(k):
    """What a reader left: pages, an open book, a bottle on its side."""
    k.lathe([(0, 1.4), (0.94, 1.1), (1, 0)][::-1], 34, M=T(18, -16, 0) @ SC(30, 22, 1), mat="Ink", lobe=lambda a, t: 1 + 0.16 * math.sin(3 * a) + 0.08 * math.sin(7 * a))
    for i in range(13):
        p = polar(50 * math.sqrt((i + 0.6) / 13), 137.5 * i)
        s = k.rng.uniform(0.7, 1.0)
        page(k, T(p[0], p[1], 0.8 + 0.4 * (i % 4)) @ RZ(k.rng.uniform(0, 360)), 25 * s, 35 * s, k.rng.uniform(0.4, 2.4), k.rng.choice((0, 3)), sh=k.rng.uniform(0.75, 1.0))
    open_book(k, T(-24, 18, 2) @ RZ(24), 20, 28, 3.4)
    z = pile(k, -30, -30, 1, 3, 24)
    k.lathe([(4.6, 0), (5.4, 1), (5.4, 7), (2.4, 9.6), (2.4, 12), (3.2, 12.6), (0, 12.8)], 16, M=T(20, -8, 5.4) @ RZ(-60) @ RY(90), mat="Glass", sh=0.8)
    k.lathe([(5, 0), (6, 1), (5.4, 1.6), (0, 1.8)], 14, (-30, -30, z), mat="Brass")
    k.lathe([(2.2, 0), (2.2, 6), (0, 6.4)], 10, (-30, -30, z + 1.4), mat="Linen")
    scroll(k, T(34, 30, 4.2) @ RZ(35), 4, 40)
    scroll(k, T(44, 18, 3.6) @ RZ(62), 3.4, 32, sh=0.85)
    k.sweep(curve([(34, -34, 1.6), (20, -40, 4), (0, -44, 3)], 9), [0.8, 0.7, 0.3], 5, mat="Bone")
    k.sheet(lambda u, v: (18 - 20 * v, -39 - 4 * v + (u - 0.5) * 8 * math.sin(math.pi * v) ** 0.6, 4.4 - 1.4 * v + abs(u - 0.5) * 2), 4, 7, t=0.4, mat="Linen")


def SM_Ink_Breakable(k):
    """A slatted bin packed with rolled charts, with something that glows at the bottom."""
    k.lathe([(27, 0), (28, 2), (28, 6), (0, 6)], 28, mat="Wood", sh=0.85)
    k.lathe([(23, 6), (25, 30), (24, 52)], 20, mat="Amber", sh=0.42)
    n = 16
    for i in range(n):
        a = 360 / n * i
        k.box((3.0, 9.0, 54), M=RZ(a) @ T(28.4, 0, 31) @ RY(6), c=0.7, mat="Wood", sh=k.rng.uniform(0.76, 1.0))
    for z, r in ((11, 27.8), (48, 33.2)):
        k.lathe([(r, -3), (r + 1.8, -2.6), (r + 1.8, 2.6), (r, 3)], 32, (0, 0, z), closed=True, mat="Brass")
        for i in range(8):
            p = polar(r + 1.8, 45 * i + 11, z)
            k.rivet(p, (p[0], p[1], 0), 1.1)
    for i in range(17):
        q = 21 * math.sqrt((i + 0.5) / 17)
        p = polar(q, 137.5 * i)
        length = k.rng.uniform(56, 74) * (1.0 if i > 3 else 1.08)
        m = T(p[0] * 0.8, p[1] * 0.8, 14) @ aim((p[0] * 0.016, p[1] * 0.016, 1)) @ RY(-90) @ T(length / 2, 0, 0)
        scroll(k, m, k.rng.uniform(3.8, 5.6), length, 10, sh=k.rng.uniform(0.74, 1.0), tie=False)
    for i in range(3):
        p = polar(20, 120 * i + 30)
        k.lathe([(5, -1.4), (5.6, 0), (5, 1.4)], 12, M=T(p[0] * 1.15, p[1] * 1.15, 66), mat="Cloth")
    for s in (-1, 1):
        rope(k, [(s * 33, -8, 48), (s * 38, -4, 38), (s * 38, 4, 38), (s * 33, 8, 48)], 1.5, 9)
    page(k, T(30, -22, 30) @ RZ(-36) @ RX(80), 18, 26, 2, 3)


# ---------------------------------------------------------------- Frosted Pumps

FROST = "Ice"


def rime(top=80.0, much=0.9, blots=0.5, seed=4.0):
    """Frost creeps up from the floor and lies on everything that faces up."""
    return lambda p: much * (1 - smooth01(p.z / top)) + blots * smooth01(1.5 * wob(p, 46, seed))


def ice_skin(k, x, y, w, h, z=0.0, thick=1.4, seed=0.0, n=30):
    """A thin smooth sheet of ice on a floor, with an uneven outline."""
    k.lathe([(1.0, -0.6), (0.985, thick * 0.45), (0.93, thick * 0.85), (0.8, thick), (0, thick)], n, M=T(x, y, z) @ SC(w, h, 1), mat="Ice", ang=70,
            lobe=lambda a, t: 1 + 0.13 * math.sin(2 * a + seed) + 0.09 * math.sin(5 * a + seed * 2) + 0.04 * math.sin(11 * a + seed))


def SM_Frost_Floor(k):
    """Pump house plates, skinned with ice in the hollows."""
    k.tile = True
    k.box((400, 400, 14), (0, 0, -13), c=0, sh=0.35, part=0.0)
    plate_field(k, [-200, 0, 200], [-200, 66, 200], mat="Steel")
    k.box((400, 20, 1.4), (0, 66, 0.0), c=0.5, sh=0.9)
    for i in range(14):
        k.rivet((-185 + 28.4 * i, 60 if i % 2 else 72, 0.7), r=1.8, seg=8)
    k.lathe([(27, -1), (27, 0.9), (25, 1.6), (20, 1.6), (19, 0.9), (0, 0.9)], 28, (-104, -72, 0), mat="Brass", ang=30)      # an inspection cover
    for i in range(6):
        p = polar(22.5, 60 * i)
        k.rivet((-104 + p[0], -72 + p[1], 1.4), r=1.6, seg=6)
    k.box((22, 5, 1.0), (-104, -72, 1.2), c=0.4, mat="Slate", sh=0.4)
    for x, y, w, h, s in ((82, -96, 78, 52, 1.0), (-88, 132, 66, 42, 3.0), (20, 30, 40, 30, 5.0), (150, 120, 30, 40, 2.0)):
        ice_skin(k, x, y, w, h, 0.1, 1.3, s)
    lie_flat(k)
    k.grow = lambda p: 0.55 * smooth01(1.5 * wob(p, 70, 2) + 0.1)


def SM_Frost_FloorAlt(k):
    """Sheet ice, broken once and frozen together again, pipes dark below it."""
    k.tile = True
    k.ground(lambda x, y: -3.2, 4, mat="Ice", sh=1.25)
    k.box((400, 400, 10), (0, 0, -15), c=0, sh=0.35, mat="Steel", part=0.0)
    for i, poly in enumerate(crazy(41, 13, 92, rim=70)):
        rimmed = any(on for _, on in poly)
        flag(k, poly, 0.0 if rimmed else k.rng.choice((0, 0, -0.5, 0.5)), 7, gap=1.3, r=1.6, rough=0.22, chip=0.6, step=22, dome=0.0 if rimmed else 0.5, mat="Ice",
             tilt=(0, 0) if rimmed else (k.rng.uniform(-0.35, 0.35), k.rng.uniform(-0.35, 0.35)), sh=k.rng.uniform(0.74, 1.0))
    for x, y in ((-60, 40), (88, -70), (30, 118)):            # chips kicked loose
        for i in range(5):
            s = k.rng.uniform(3, 6)
            k.rock((s * 1.5, s, 3.0), (x + k.rng.uniform(-26, 26), y + k.rng.uniform(-26, 26), 0.4), n=9, mat="Ice")
    lie_flat(k)
    k.grow = lambda p: 0.75 * smooth01((-1.2 - p.z) / 1.0) + 0.6 * smooth01(1.7 * wob(p, 62, 6) - 0.05)


def SM_Frost_FloorPath(k):
    """A service gangway of grating beside a frosted main; brass edges show the way."""
    k.tile = True
    k.box((400, 400, 5), (0, 0, -17.5), c=0, sh=0.25, part=0.0)
    k.ground(lambda x, y: -10 + 1.8 * wob((x, y, 0), 40, 2) * smooth01((200 - abs(x)) / 40), 18, size=(400, 400), mat="Ice", sh=0.75)
    for s in (-1, 1):
        k.box((400, 34, 8), (0, s * 183, -4), c=1.2, sh=0.95)
        for i in range(10):
            k.rivet((-180 + 40 * i, s * 191, 0), r=2, seg=8)
        k.box((400, 6, 9), (0, s * 100, -4.5), c=1.2, mat="Brass", sh=0.9)
        k.lathe([(10, 0), (10, 400)], 16, M=T(-200, s * 134, -9.4) @ RY(90), mat="Steel", ang=50, sh=0.95)                     # a pipe each side, sunk
        for x in (-100, 100):
            k.lathe([(10, -6), (11.4, -5), (11.4, 5), (10, 6)], 18, M=T(x, s * 134, -9.6) @ RY(90), mat="Brass", ang=40)
    for i in range(3):
        k.box((400, 5, 10), (0, -62 + 62 * i, -5.4), c=0.6, sh=0.85)
    for i in range(33):                                       # grating of the walkway, bars across
        k.box((3.0, 193, 5), (-193.9 + 12.12 * i, 0, -2.6), c=0.5, sh=k.rng.uniform(0.86, 1.0))
    for i in range(7):
        k.box((400, 1.8, 2.0), (0, -84 + 28 * i, -1.2), c=0.3, sh=1.0)
    for x, y, w, h, s in ((-96, 34, 52, 34, 1.4), (104, -46, 62, 30, 4.0)):
        ice_skin(k, x, y, w, h, -1.0, 1.9, s)
    for x, s in ((-10, 1), (150, -1), (-160, -1)):
        ice_lobes(k, [(x, s * 134, -5, 34), (x + 20, s * 130, -6, 24)], flat=0.25, seed=x, seg=14, rows=8)
    k.box((2, 2, 1), (0, 199, -0.5), c=0)
    lie_flat(k)
    k.grow = lambda p: 0.5 * smooth01(1.5 * wob(p, 60, 3))


def SM_Frost_Wall(k):
    """Pump house wall: tall bolted plates between ribs, a cold main under the cornice hung with ice."""
    k.sill = "Steel"
    k.box((14, 400, 300), (-11, 0, 150), c=0, sh=0.35, part=0.0)
    k.box((34, 400, 26), (1, 0, 13), c=2.6, sh=0.86)          # skirting
    k.box((36, 400, 4), (1.5, 0, 28), c=1.0, mat="Brass", sh=0.85)
    for a, b in ((-200, -100), (-100, 0), (0, 100), (100, 200)):
        for z0, z1 in ((32, 148), (166, 286)):
            x = k.rng.uniform(-1.0, 0.6)
            k.box((10, b - a - 14, z1 - z0), (x, (a + b) / 2, (z0 + z1) / 2), c=2.0, sh=k.rng.uniform(0.82, 1.0))
            k.box((4, b - a - 38, z1 - z0 - 26), (x + 5.6, (a + b) / 2, (z0 + z1) / 2), c=1.6, sh=k.rng.uniform(0.86, 1.0))
            rivets(k, [(x + 5, y, z) for y in (a + 13, b - 13) for z in (z0 + 7, (z0 + z1) / 2 - 20, (z0 + z1) / 2 + 20, z1 - 7)], (1, 0, 0), 1.8, seg=8)
    k.box((20, 400, 14), (2, 0, 157), c=1.8, sh=0.95)         # band at eye height, with a brass scale
    k.box((3, 400, 7), (12.4, 0, 157), c=0.7, mat="Brass")
    for i in range(41):
        k.box((1, 0.9, 5 if i % 5 else 7), (14, -198 + 9.9 * i, 157), c=0, mat="Slate", sh=0.35)
    for y in (-200, -100, 0, 100, 200):                       # ribs with feet
        w = 16 if abs(y) < 199 else 10
        o = 0 if abs(y) < 199 else (-5 if y > 0 else 5)
        k.box((16, w, 260), (6, y + o, 158), c=2.2, sh=0.92)
        k.box((22, w + 6, 12), (6, y + o * 1.4, 38), c=2, sh=0.9)
        rivets(k, [(14, y + o, z) for z in range(56, 280, 32) if abs(z - 157) > 10], (1, 0, 0), 2.2, mat="Brass", seg=8)
    k.box((40, 400, 14), (0, 0, 313), c=2.6, sh=1.0)          # cornice
    k.box((30, 400, 12), (-1, 0, 300), c=2.0, sh=0.85)
    k.tube(9, 400, M=T(10, 200, 276) @ RX(90), seg=16, ang=50, sh=0.95)
    for y in (-150, -50, 50, 150):
        flange(k, (10, y, 276), (0, 1, 0), 9, mat="Steel")
    ice_lobes(k, [(2, -118, 277, 34), (4, -92, 275, 30), (0, 22, 278, 38), (4, -6, 276, 28), (3, 128, 278, 32)], flat=0.7, seed=2, seg=14, rows=9)
    for y0, y1, longest, n in ((-136, -78, 76, 7), (-20, 46, 94, 8), (112, 146, 50, 4), (-186, -160, 28, 3), (70, 96, 26, 3)):
        fringe(k, 12, y0, y1, 269, longest, n, 3.4)
    fringe(k, 18, -196, 196, 307, 15, 22, 1.9, 1.0)
    for y, w in ((-62, 60), (120, 74)):                       # drift at the foot
        k.lathe([(1.0, 0), (0.86, 7), (0.5, 15), (0, 19)], 22, M=T(10, y, 0) @ SC(9.8, w, 1), mat="Ice", ang=80, sh=1.15, lobe=lambda a, t: 1 + 0.1 * math.sin(3 * a + 1))
    for i, p in enumerate(k.v):
        if p.x > 20:
            k.v[i].x = 20.0
    hold(k, 200)
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 70)) + 0.7 * smooth01((p.z - 235) / 60) + 0.4 * smooth01(1.6 * wob(p, 44, 3))


def SM_Frost_WallAlt(k):
    """The main burst here long ago: a frozen fall pours out of the broken pipe and covers the wall."""
    k.sill = "Ice"
    k.box((14, 400, 300), (-12, 0, 150), c=0, sh=0.35, mat="Steel", part=0.0)
    for a, b in ((-200, -120), (-120, -50), (50, 120), (120, 200)):
        k.box((9, b - a - 3, 262), (-2, (a + b) / 2, 158), c=1.8, mat="Steel", sh=k.rng.uniform(0.82, 1.0))
        rivets(k, [(2.5, y, z) for y in (a + 8, b - 8) for z in range(44, 286, 34)], (1, 0, 0), 1.9, mat="Brass", seg=8)
    for s in (-1, 1):
        k.box((16, 14, 268), (4, s * 193, 156), c=2.2, mat="Steel", sh=0.92)
    k.box((34, 400, 26), (0, 0, 13), c=2.4, mat="Steel", sh=0.85)
    k.box((40, 400, 14), (0, 0, 313), c=2.6, mat="Steel")
    k.box((30, 400, 12), (-1, 0, 300), c=2.0, mat="Steel", sh=0.85)
    for y0, y1 in ((-200, -44), (44, 200)):                   # the main, torn open in the middle
        k.tube(13, y1 - y0, M=T(5, y1, 262) @ RX(90), seg=20, mat="Steel", ang=50)
        flange(k, (5, -118 if y0 < 0 else 118, 262), (0, 1, 0), 13, mat="Brass", bolts=8)
        e = y1 if y0 < 0 else y0
        for i in range(7):
            a = 51 * i
            d = 1 if y0 < 0 else -1
            p = polar(13, a)
            q = polar(18, a + 8)
            k.hull([(5 + p[0], e - d * 4, 262 + p[1]), (5 + polar(13, a + 40)[0], e - d * 4, 262 + polar(13, a + 40)[1]), (min(19, 5 + q[0]), e + d * 13, 262 + q[1]),
                    (5 + p[0] * 0.9, e - d * 4, 262 + p[1] * 0.9)], mat="Steel", sh=0.9)

    def fall(u, v):
        """Columns of ice, thick where the water ran, thin at the sides."""
        y = lerp(-1, 1, u)
        z = 270 * (1 - v)
        half = 60 + 92 * v ** 1.5 + 9 * wob((v * 6, 0, 0), 1.0, 4)
        yy = y * half
        ribs = abs(math.sin(u * 15.5 + 0.7 * wob((yy, z, 0), 60, 2))) ** 0.7
        body = (1 - abs(y) ** 3.2)
        out = 1.0 + body * (7 + 8.5 * ribs + 3 * wob((yy, z, 0), 30, 5)) + 5 * smooth01((v - 0.86) / 0.14) * body - 7 * smooth01((0.05 - v) / 0.05)
        return (min(19.6, out), yy, z)
    k.sheet(fall, 62, 26, t=2.0, mat="Ice", ang=80, sh=lambda p: 0.72 + 0.28 * smooth01((p.x - 4) / 12), wear=lambda p: 0.8 * smooth01((p.x - 14) / 5))
    for y0, y1, z, longest, n in ((-190, -80, 306, 60, 9), (80, 190, 306, 54, 9), (-184, -70, 251, 74, 8), (72, 180, 251, 84, 8)):
        fringe(k, 12, y0, y1, z, longest, n, 3.6)
    fringe(k, 14, -52, 52, 274, 40, 7, 3.4, 1.5)
    hold(k, 200)
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 60)) + 0.55 * smooth01(1.6 * wob(p, 40, 7)) + 0.4 * smooth01((60 - abs(abs(p.y) - 60)) / 60)


def SM_Frost_WallLow(k):
    """Two pipes on brackets, frozen to each other."""
    k.sill = "Steel"
    k.box((38, 400, 9), (0, 0, 4.5), c=1.8, sh=0.85)
    for s, z, r in ((-1, 22, 9.4), (1, 22, 9.4)):
        k.tube(r, 400, M=T(s * 9.6, 200, z) @ RX(90), seg=16, ang=50, sh=0.92)
        for y in (-160, -40, 80):
            flange(k, (s * 9.6, y + 20 * s, z), (0, 1, 0), r * 0.95, mat="Brass")
    k.tube(11, 400, M=T(0, 200, 44) @ RX(90), seg=18, ang=50)
    for y in (-198, -100, 0, 100, 198):
        k.box((34, 5, 44), (0, y * 0.994, 24), c=1.6, sh=0.9)
        k.lathe([(11, -5), (13.4, -4), (13.4, 4), (11, 5)], 20, M=T(0, y * 0.985, 44) @ RX(90), sh=1.0, ang=40)
    ice_lobes(k, [(0, -140, 53, 36), (2, -112, 51, 28), (0, 44, 53, 44), (-3, 70, 50, 28), (0, 158, 53, 30)], flat=0.38, seed=3, seg=16, rows=8)
    for s in (-1, 1):
        fringe(k, s * 10, -150, -98, 40, 30, 6, 2.6)
        fringe(k, s * 11, 26, 84, 40, 34, 7, 2.6)
    top = max(p.z for p in k.v)
    k.box((2, 2, 1), (0, 44, max(top, 59.5) - 0.5), c=0, mat="Ice")
    hold(k, 200)
    k.grow = rime(26, 0.8, 0.6)


def SM_Frost_Pillar(k):
    """A steam riser in a brass-banded jacket, ice grown round its foot and hanging from its collar."""
    drum(k, 88, 16, 0, 14, r=2.4, mat="Slate", sh=0.9)
    k.lathe([(38, 14), (39, 16), (39, 26), (34, 30), (30, 32)], 32, ang=40)
    for i in range(12):
        p = polar(35, 30 * i + 15, 27)
        k.tube(2.6, 5, p, 6, mat="Brass")
    k.lathe([(29, 30), (29, 288)], 32, ang=50, sh=0.95)
    for i in range(16):                                       # jacket staves
        k.box((3, 9.6, 78), M=RZ(22.5 * i) @ T(30, 0, 88), c=1.0, sh=k.rng.uniform(0.8, 1.0))
        k.box((3, 9.6, 84), M=RZ(22.5 * i) @ T(30, 0, 226), c=1.0, sh=k.rng.uniform(0.8, 1.0))
    for z in (50, 126, 184, 266):
        k.lathe([(31, -4), (33.6, -3.2), (33.6, 3.2), (31, 4)], 32, (0, 0, z), mat="Brass", ang=40)
        k.box((5, 7, 11), M=RZ(20) @ T(34, 0, z), c=1.2, mat="Brass")
    k.lathe([(30, 144), (37, 148), (37, 166), (30, 170)], 32, ang=40)
    gauge(k, RZ(0) @ T(36.0, 0, 157) @ RY(90), 11)
    k.lathe([(29, 280), (36, 288), (42, 300), (43, 306)], 32, ang=50)
    drum(k, 90, 16, 304, 320, r=2.6, mat="Steel")
    k.lathe([(43, 0), (41, 8), (35.5, 26), (32.5, 48), (31.6, 70), (30, 84)], 30, mat="Ice", ang=80, lobe=lambda a, t: 1 + 0.045 * math.sin(4 * a + t * 3) + 0.03 * math.sin(9 * a + 2),
            sh=lambda p: 0.8 + 0.2 * smooth01(p.z / 60), wear=lambda p: 0.5 * smooth01(1.4 * wob(p, 18, 3)))
    for i in range(20):
        a = 18 * i + k.rng.uniform(-5, 5)
        q = 0.3 + 0.7 * k.rng.random() ** 1.4
        icicle(k, polar(k.rng.uniform(36, 40), a, 300), 62 * q, 3.8 * (0.6 + 0.5 * q))
    ice_lobes(k, [(*polar(37, 70)[:2], 304, 34), (*polar(37, 100)[:2], 303, 26), (*polar(37, 250)[:2], 304, 32)], flat=0.5, seed=8, seg=12, rows=8)
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 110)) + 0.7 * smooth01((p.z - 262) / 40) + 0.3 * smooth01(1.5 * wob(p, 40, 2))


def SM_Frost_Light(k):
    """A brass standpipe with a caged lamp; the heat keeps a clear ring in its beard of ice."""
    k.lathe([(29, 0), (30, 2), (29, 6), (20, 9), (15, 16), (10, 20)], 28, mat="Steel", ang=40)
    for i in range(6):
        k.tube(2.4, 4, polar(24, 60 * i, 6.6), 6, mat="Brass")
    k.lathe([(6.4, 16), (6.4, 146)], 16, ang=50)
    for z in (30, 78, 128):
        k.lathe([(6.4, -4), (9.6, -3), (9.6, 3), (6.4, 4)], 16, (0, 0, z), mat="Brass", ang=40)
    pipe(k, [(0, 0, 96), (13, 0, 96), (18, 0, 90), (18, 0, 52), (13, 0, 46), (0, 0, 46)], 3.2, 10, 22, mat="Brass", ends=False)
    wheel(k, T(18, 0, 72) @ RY(90) @ SC(0.8, 0.8, 1), 9, 1.4, 4, mat="Rust")
    lamp_core(k, (0, 0, 152), 14, 42, 16)
    k.lathe([(17, 142), (19, 145), (19, 151), (15, 154), (0, 154)], 24, mat="Brass", ang=40)
    k.lathe([(19, 194), (20, 197), (17, 204), (9, 210), (5, 214), (4, 219), (0, 220)], 24, mat="Brass", ang=45)
    for i in range(6):
        a = 60 * i
        k.sweep(curve([polar(17.5, a, 150), polar(21, a, 164), polar(21, a, 182), polar(18, a, 197)], 9), 1.1, 6, mat="Steel")
    k.torus(21.4, 1.1, (0, 0, 173), seg=28, sides=6, mat="Steel")
    for i in range(13):
        a = 27.7 * i
        q = 0.3 + 0.7 * k.rng.random()
        icicle(k, polar(16.5, a, 144), 44 * q, 2.7 * (0.6 + 0.5 * q))
    k.lathe([(24, 5), (21, 9), (13, 20), (9, 34), (7, 44)], 22, mat="Ice", ang=80, lobe=lambda a, t: 1 + 0.08 * math.sin(3 * a + 2 * t) + 0.04 * math.sin(8 * a), wear=lambda p: 0.4)
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 60)) + 0.35 * smooth01(1.4 * wob(p, 20, 3)) * (1 - smooth01((p.z - 130) / 30))


def SM_Frost_Big(k):
    """A pump swallowed by its own leak: a hill of ice with the wheel and half a cylinder still showing."""
    k.lathe([(38, 0), (38, 120), (34, 128), (12, 134), (0, 136)], 28, M=T(-46, 14, 0), mat="Steel", ang=40)
    for z in (30, 92):
        k.lathe([(38, -5), (42, -4), (42, 4), (38, 5)], 28, (-46, 14, z), mat="Brass", ang=40)
    for i in range(10):
        p = polar(33, 36 * i, 126)
        k.tube(2.6, 5, (-46 + p[0], 14 + p[1], 124), 6, mat="Brass")
    k.lathe([(6, 130), (6, 196)], 14, (-46, 14, 0), mat="Steel", ang=50)
    beam(k, (-62, 14, 196), (72, 10, 226), 14, 20, mat="Steel")           # the beam, stopped
    k.lathe([(13, -10), (13, 10)], 20, M=T(6, 12, 211) @ RX(90), mat="Brass")
    for s in (-1, 1):
        beam(k, (-10 + 6, 12 + s * 30, 20), (6, 12 + s * 13, 214), 9, 12, mat="Steel")
    m = T(56, 4, 84) @ RX(90)                                 # flywheel, sunk to its axle
    k.torus(74, 7, M=m, seg=44, sides=10, mat="Rust")
    for i in range(6):
        k.sweep([(10, 0, 0), (76, 0, 0)], [5, 3.6], 8, M=m @ RZ(60 * i + 14), mat="Rust")
    k.lathe([(15, -14), (17, -12), (17, 12), (15, 14), (0, 15)], 18, M=m, mat="Brass")
    beam(k, (56, 10, 84), (66, 12, 222), 8, 10, mat="Steel")

    def hill(x, y):
        a = 1 - min(1.0, math.hypot(x / 126, y / 97))
        crest = 92 * smooth01(a * 1.35) * (0.72 + 0.28 * math.sin(x * 0.024 + 1.2)) + 46 * math.exp(-((x + 66) ** 2 + (y + 44) ** 2) / 900) + 40 * math.exp(-((x - 30) ** 2 + (y - 52) ** 2) / 700) + 30 * math.exp(-((x - 74) ** 2 + (y + 50) ** 2) / 500)
        return max(0.0, crest * smooth01(a * 5) + 5 * wob((x, y, 0), 24, 3) * smooth01(a * 4))
    def dome(u, v):
        ang = u * math.tau
        q = 1 - v
        x, y = 128 * q * math.cos(ang) * (1 + 0.05 * math.sin(5 * ang)), 98 * q * math.sin(ang) * (1 + 0.06 * math.sin(4 * ang + 1))
        return (x, y, hill(x, y))
    k.sheet(dome, 64, 20, t=3, wrap=True, mat="Ice", ang=80, sh=lambda p: 0.74 + 0.26 * smooth01(p.z / 60), wear=lambda p: 0.55 * smooth01(1.4 * wob(p, 22, 9)) * smooth01(p.z / 50))
    for x, y, h, r in ((-66, -46, 70, 11), (30, 54, 56, 10), (76, -52, 48, 9), (-20, -62, 40, 9), (-98, 20, 38, 9)):           # rounded pillars where drops fell
        z = hill(x, y)
        k.lathe([(r * 1.9, -8), (r * 1.25, 4), (r, h * 0.4), (r * 0.8, h * 0.8), (r * 0.4, h * 0.97), (0, h)], 14, (x, y, z - 4), mat="Ice", ang=80, lobe=lambda a, t: 1 + 0.08 * math.sin(3 * a + 4 * t))
    for i in range(11):                                       # icicles under the beam
        f = i / 10
        q = 0.3 + 0.7 * k.rng.random()
        icicle(k, (lerp(-52, 64, f), 12 + k.rng.uniform(-4, 4), lerp(190, 216, f)), 62 * q, 4 * (0.6 + 0.5 * q))
    for i in range(12):
        q = 0.3 + 0.7 * k.rng.random()
        icicle(k, (56 + 78 * math.sin(math.radians(-75 + 13.6 * i)), 4, 84 + 72 * math.cos(math.radians(-75 + 13.6 * i))), 34 * q, 3)
    k.grow = lambda p: 0.75 * (1 - smooth01(p.z / 120)) + 0.5 * smooth01(1.5 * wob(p, 34, 5)) if p.z > 2 else 0.9


def SM_Frost_Tall(k):
    """A jet that froze while it stood: a broken standpipe with a plume of ice."""
    k.lathe([(24, 0), (25, 3), (25, 10), (16, 13)], 24, mat="Steel", ang=40)
    for i in range(6):
        k.tube(2.4, 5, polar(20, 60 * i, 9), 6, mat="Brass")
    k.lathe([(11, 8), (11, 62), (9.6, 62), (9.6, 40)], 20, mat="Steel", ang=50)
    k.lathe([(11, -4), (14, -3), (14, 3), (11, 4)], 20, (0, 0, 44), mat="Brass", ang=40)

    def jet(reach, top, a, r, seed):
        way = polar(1, a)
        pts = [(way[0] * 2, way[1] * 2, 46), (way[0] * reach * 0.28, way[1] * reach * 0.28, top * 0.66), (way[0] * reach * 0.62, way[1] * reach * 0.62, top),
               (way[0] * reach * 0.92, way[1] * reach * 0.92, top * 0.74), (way[0] * reach, way[1] * reach, top * 0.52)]
        path = curve(pts, 16)
        k.sweep(path, [r * 0.8, r, r * 1.05, r * 0.8, r * 0.22], 9, mat="Ice", ang=80, tip=True, wear=lambda p: 0.5 * smooth01(1.5 * wob(p, 12, seed)), sh=lambda p: 0.8 + 0.2 * smooth01(p.z / 200))
        for i in range(5, 15):                                # drops frozen under the arc
            q = 0.3 + 0.7 * k.rng.random()
            icicle(k, path[i] - Vector((0, 0, r * 0.4)), 36 * q * (0.5 + i / 20), 2.9 * (0.6 + 0.4 * q), seg=6)
    for i in range(7):
        jet(k.rng.uniform(34, 52), k.rng.uniform(150, 214), 51.4 * i + k.rng.uniform(-9, 9), k.rng.uniform(5.0, 7.0), i)
    k.lathe([(10, 44), (11, 90), (9, 150), (10, 200), (7, 240), (3.4, 268), (0, 280)], 16, mat="Ice", ang=80, lobe=lambda a, t: 1 + 0.14 * math.sin(3 * a + 7 * t) + 0.07 * math.sin(7 * a - 5 * t),
            wear=lambda p: 0.5 * smooth01(1.5 * wob(p, 14, 2)))
    k.lathe([(54, 0), (48, 5), (32, 13), (18, 26), (13, 40), (10, 46)], 30, mat="Ice", ang=80, lobe=lambda a, t: 1 + 0.09 * math.sin(3 * a + 1) + 0.05 * math.sin(7 * a), sh=0.9)
    for i in range(7):
        p = polar(k.rng.uniform(30, 44), 51 * i + 20)
        shard(k, (p[0], p[1], 4), (p[0] * 0.02, p[1] * 0.02, 1), k.rng.uniform(16, 34), k.rng.uniform(4, 6.4), mat="Ice")
    k.grow = lambda p: 0.6 * smooth01(1.5 * wob(p, 26, 4)) + 0.5 * (1 - smooth01(p.z / 40))


def SM_Frost_Low(k):
    """A pump head lying where the frost split it, snowed in on one side."""
    m = T(-6, 6, 27) @ RZ(28) @ RY(84) @ SC(0.86, 0.86, 0.86)
    k.lathe([(24, -52), (28, -50), (28, -40), (24, -38), (25, 0), (24, 36), (28, 38), (28, 48), (24, 50), (15, 51), (15, 30)], 28, M=m, ang=40)
    for z in (-45, 43):
        for i in range(10):
            k.tube(2.0, 14, M=m @ RZ(36 * i) @ T(26, 0, z - 7), seg=6, mat="Brass")
    k.lathe([(12, 0), (12, 14), (17, 15), (17, 22), (12, 23), (12, 16)], 20, M=m @ RY(-90) @ T(0, 0, 20), ang=40)
    k.box((3, 66, 2), M=m @ RZ(100) @ T(25.4, 0, -4) @ RX(90) @ RZ(0), c=0.5, mat="Slate", sh=0.2)         # the split
    wheel(k, T(46, -30, 10) @ RY(18) @ RX(14), 21, 2.6, 5, mat="Rust")
    pipe(k, [(-62, -40, 9), (-20, -50, 9), (14, -46, 10)], 7, 14, 12, mat="Steel")
    k.lathe([(1.0, 0), (0.93, 9), (0.74, 24), (0.42, 36), (0, 41)], 30, M=T(-30, 24, 0) @ SC(48, 50, 1), mat="Ice", ang=80, lobe=lambda a, t: 1 + 0.07 * math.sin(3 * a) + 0.05 * math.sin(7 * a + 2),
            wear=lambda p: 0.6 * smooth01(1.4 * wob(p, 16, 2)))
    k.lathe([(1.0, 0), (0.9, 5), (0.66, 12), (0, 17)], 26, M=T(36, 34, 0) @ SC(42, 40, 1), mat="Ice", ang=80, lobe=lambda a, t: 1 + 0.09 * math.sin(2 * a + 1) + 0.05 * math.sin(6 * a))
    burst(k, (28, 40, 10), (0.2, 0.3, 1), 5, 40, 7, 0.6, mat="Ice")
    ice_skin(k, 0, 0, 78, 76, 0, 2.2, 2.0, 40)
    for i in range(9):
        q = 0.3 + 0.7 * k.rng.random()
        p = m @ Vector((-24, 0, -34 + 9 * i))
        icicle(k, (p.x + 6, p.y - 16, 38), 26 * q, 2.6)
    for i in range(5):
        p = polar(k.rng.uniform(52, 70), 71 * i + 200)
        s = k.rng.uniform(8, 15)
        k.rock((s, s * 0.8, s * 0.7), (p[0], p[1], s * 0.2), n=12, mat="Ice")
    k.grow = lambda p: 0.8 * smooth01((p.z - 26) / 30) + 0.6 * (1 - smooth01(p.z / 14))


def SM_Frost_Clutter(k):
    """Fallen icicles, a wrench and two bolts in a frozen puddle."""
    ice_skin(k, 0, 0, 52, 46, 0, 1.6, 1.0, 40)
    for i in range(8):
        a = 360 / 8 * i + k.rng.uniform(-18, 18)
        p = polar(k.rng.uniform(8, 38), a)
        r = k.rng.uniform(2.6, 4.4)
        length = k.rng.uniform(18, 36)
        k.lathe([(0, 0), (r * 0.35, length * 0.2), (r * 0.7, length * 0.6), (r, length * 0.94), (r * 0.8, length)], 7, M=T(p[0], p[1], r + 1.4) @ RZ(k.rng.uniform(0, 360)) @ RY(88) @ T(0, 0, -length / 2),
                mat="Ice", ang=60, wear=0.4)
    for i in range(16):
        p = polar(56 * math.sqrt((i + 0.5) / 16), 137.5 * i)
        s = k.rng.uniform(5, 12)
        k.rock((s * 1.2, s, s * 0.8), (p[0], p[1], s * 0.25), n=12, mat="Ice", sh=k.rng.uniform(0.8, 1.05))
    burst(k, (-26, 24, 2), (-0.2, 0.2, 1), 5, 26, 5.4, 0.7, mat="Ice")
    m = T(20, -18, 4.6) @ RZ(38) @ RX(4)                      # spanner
    k.box((46, 6, 3), M=m, c=1.0, mat="Steel")
    k.plate([p[:2] for p in arc_band(4.6, 10.5, 40, 320, 14)], 4, M=m @ T(-29, 0, -2) @ RZ(180), c=0.7, mat="Steel")
    k.lathe([(4, -2), (8, -2), (8, 2), (4, 2)], 6, M=m @ T(27, 0, 0), closed=True, mat="Steel", ang=25)
    for x, y in ((-6, -40), (40, 14)):
        k.tube(5, 4, (x, y, 1.4), 6, mat="Brass", c=0.8)
        k.tube(2.6, 13, M=T(x, y, 5), seg=10, mat="Brass")
    k.grow = lambda p: 0.5 * smooth01(1.5 * wob(p, 14, 4))


def SM_Frost_Breakable(k):
    """An ice cask: a steel hoop cage round a block with something caught in it."""
    k.lathe([(33, 5), (36, 8), (38, 40), (37, 66), (33, 82), (26, 88), (10, 90), (0, 90)], 9, mat="Ice", ang=24, lobe=lambda a, t: 1 + 0.05 * math.sin(5 * a + t * 3), sh=lambda p: 0.78 + 0.22 * smooth01(p.z / 80))
    k.lathe([(38, 0), (39.5, 1.5), (39.5, 6), (36, 8), (0, 8)], 28, mat="Steel", ang=40)
    for z in (24, 58):
        k.lathe([(38.2, -3.4), (40, -2.8), (40, 2.8), (38.2, 3.4)], 32, (0, 0, z), mat="Steel", ang=40)
        for i in range(8):
            p = polar(40, 45 * i, z)
            k.rivet(p, (p[0], p[1], 0), 1.8, mat="Brass", seg=8)
    for i in range(8):
        k.box((2.4, 6, 62), M=RZ(45 * i) @ T(38.4, 0, 33), c=0.6, mat="Steel", sh=k.rng.uniform(0.8, 1.0))
    burst(k, (4, -4, 78), (0.1, 0, 1), 5, 11, 6, 0.9, mat="Ice")
    for i in range(5):                                        # brass caught in the block, near the face
        a = 30 + 72 * i
        k.gear(9, 10, 3, M=RZ(a) @ T(36.6, 0, 42) @ RY(90), mat="Brass")
    for i in range(12):
        a = 30 * i + k.rng.uniform(-8, 8)
        q = 0.3 + 0.7 * k.rng.random()
        icicle(k, polar(39.4, a, 55), 24 * q, 2.4)
    k.grow = lambda p: 0.7 * smooth01((p.z - 60) / 24) + 0.4 * smooth01(1.5 * wob(p, 24, 3))


# ---------------------------------------------------------------- The Mooring

def cask(k, m, r=30.0, h=90.0, staves=16, hoops=(0.10, 0.30, 0.70, 0.90), mat="Wood", iron="Rust", seg=None, bung=True, sh=1.0):
    """A coopered barrel standing on z 0 of m."""
    seg = seg or staves * 2
    prof = [(0, h * 0.035), (r * 0.76, h * 0.035), (r * 0.76, 0), (r * 0.82, 0)]
    prof += [(r * (0.82 + 0.18 * math.sin(math.pi * i / 8) ** 0.8), h * i / 8) for i in range(1, 8)]
    prof += [(r * 0.82, h), (r * 0.76, h), (r * 0.76, h * 0.965), (0, h * 0.965)]
    k.lathe(prof, seg, M=m, mat=mat, ang=30, lobe=lambda a, t: 1 - 0.018 * (round(a / math.tau * seg) % 2), sh=lambda p: sh * (0.86 + 0.14 * wob(p, 9, 4)))
    for f in hoops:
        rr = r * (0.82 + 0.18 * math.sin(math.pi * f) ** 0.8)
        k.lathe([(rr * 0.99, -h * 0.028), (rr * 1.035, -h * 0.026), (rr * 1.035, h * 0.026), (rr * 0.99, h * 0.028)], seg, M=m @ T(0, 0, h * f), mat=iron, ang=40)
    if bung:
        k.lathe([(r * 0.13, -1), (r * 0.12, 2.0), (0, 2.4)], 10, M=m @ RZ(40) @ T(r * 0.985, 0, h * 0.5) @ RY(90), mat="Brass")


def raft_deck(k, broken=False):
    """Ten uneven planks on two crossbeams, over casks lashed below. Water shows through the gaps."""
    for x in (-150, 0, 150):
        k.box((20, 396, 9), (x, 0, -10.6), c=1.2, sh=0.62)
    for y in (-150, -50, 50, 150):                            # floats
        for x in (-96, 60):
            k.lathe([(9, 0), (10, 4), (11.4, 45), (10, 86), (9, 90)], 14, M=T(x, y, -18.6) @ RY(90) @ T(0, 0, -45 + 18), sh=0.45, ang=40)
    n = 10
    for i in range(n):
        y = -180 + 40 * i
        w = 39.0 - k.rng.choice((0.6, 1.0, 1.6))
        parts = [(-200, 200)]
        rim = i in (0, n - 1)
        if not rim and i % 3 == 1:
            s = k.rng.choice((-150, 0, 150))
            parts = [(-200, s), (s, 200)]
        if broken and i in (3, 6):
            parts = [(-200, -62), (58, 200)] if i == 3 else [(-200, 78), (152, 200)]
        for a, b in parts:
            tilt = 0 if rim else k.rng.uniform(-0.5, 0.5)
            k.box((b - a - 0.8, w, 6), M=T((a + b) / 2, y + k.rng.uniform(-0.3, 0.3), -3.0 - (0 if rim else k.rng.choice((0, 0, 0.5, 0.9)))) @ RX(tilt), c=1.2, sh=k.rng.uniform(0.74, 1.0))
            if broken and (abs(a) < 199 or abs(b) < 199):     # splinters at the break
                for e, d in ((a, -1), (b, 1)):
                    if abs(e) > 199 or i not in (3, 6):
                        continue
                    for q in range(4):
                        yy = y - w / 2 + 5 + (w - 10) * q / 3
                        length = k.rng.uniform(5, 19)
                        k.hull([(e - d * 2, yy - 4, -0.6), (e - d * 2, yy + 4, -0.6), (e - d * 2, yy - 4, -5.4), (e - d * 2, yy + 4, -5.4), (e + d * length, yy + k.rng.uniform(-2, 2), -2.4)], mat="Wood", sh=0.95)
            for x in (-150, 0, 150):
                if a + 6 < x < b - 6:
                    for s in (-1, 1):
                        k.rivet((x + k.rng.uniform(-3, 3), y + s * 11, -0.3), r=1.8, mat="Rust", seg=6)


def SM_Moor_Raft(k):
    """Scrubbed planks over casks; rope lashings along two edges."""
    raft_deck(k)
    for s in (-1, 1):
        for y in (-110, 90):
            for i in range(4):
                k.sweep([(s * 199.4, y + 4.2 * i, -26), (s * 199.4, y + 4.2 * i, -1.0), (s * 196, y + 4.2 * i, 0.5), (s * 176, y + 4.2 * i, 0.5), (s * 173, y + 4.2 * i, -4)], 1.9, 6, mat="Linen", sh=k.rng.uniform(0.30, 0.42))   # tarred
    k.box((2, 2, 1), (0, 0, -29.5), c=0)
    for i, p in enumerate(k.v):
        k.v[i] = Vector((max(-200, min(200, p.x)), max(-200, min(200, p.y)), max(-30, min(1.0, p.z))))
    k.grow = lambda p: 0.7 * smooth01(1.5 * wob(p, 60, 2)) + 0.5 * smooth01((abs(p.y) - 150) / 50)


def SM_Moor_RaftWorn(k):
    """The same, with two planks stove in, a patch of tin and moss in the seams."""
    raft_deck(k, True)
    k.box((74, 52, 1.2), M=T(96, 104, 0.2) @ RZ(7), c=0.5, mat="Rust", sh=0.95)
    for x in (-32, -11, 11, 32):
        for y in (-22, 22):
            p = T(96, 104, 0.6) @ RZ(7) @ Vector((x, y, 0))
            k.rivet(p, r=1.6, mat="Steel", seg=6)
    k.box((2, 2, 1), (0, 0, -29.5), c=0)
    for x, y, a, b in ((-120, -100, 34, 8), (40, 20, 40, 7), (-60, 140, 30, 9), (140, -60, 26, 8), (-150, 60, 20, 7)):
        k.lathe([(1, -1.5), (0.8, 0.4), (0.4, 1.0), (0, 1.0)], 14, M=T(x, y, 0) @ SC(a, b, 1), mat="Moss", lobe=lambda q, t: 1 + 0.2 * math.sin(3 * q) + 0.12 * math.sin(7 * q))
    for i, p in enumerate(k.v):
        k.v[i] = Vector((max(-200, min(200, p.x)), max(-200, min(200, p.y)), max(-30, min(1.0, p.z))))
    k.grow = lambda p: 0.95 * smooth01(1.5 * wob(p, 54, 5) + 0.25)


def SM_Moor_Rail(k):
    """Crooked posts with two slack ropes; a cloth hung out to dry."""
    ys = (-188, -64, 66, 188)
    tops = []
    for i, y in enumerate(ys):
        lean = k.rng.uniform(-2.5, 2.5)
        h = (96, 90, 100, 92)[i]
        post(k, 0, y, 0, h, 7.2, 10, lean=(lean, k.rng.uniform(-2, 2)))
        lashing(k, T(0, y, 74) @ RX(lean), 7.0, 3, 1.5)
        k.box((26, 16, 5), (0, y, 2.5), c=1.2, sh=0.8)
        tops.append(y)
    for z, sag in ((76, 11), (44, 7)):
        for a, b in zip(ys, ys[1:]):
            rope(k, [(k.rng.uniform(-6, 6) * 0 + 7, a, z), (8, (a + b) / 2, z - sag), (7, b, z)], 2.2, 12)
    for s in (-1, 1):
        rope(k, [(7, s * 188, 76), (8, s * 195, 74), (6, s * 199, 60)], 2.0, 6)

    def cloth(u, v):
        y = lerp(-46, 14, u)
        z = 76 - 11 * (1 - ((y - 1) / 65) ** 2) + 1.5 - 42 * v * (1 + 0.1 * math.sin(u * 5))
        return (9.5 + 3.2 * math.sin(u * 14 + v) * (0.3 + v), y, z)
    k.sheet(cloth, 14, 6, t=0.8, mat="Cloth")
    k.ring(17, 5, 5, M=T(12, 130, 40) @ RY(90), seg=22, c=1.6, mat="Linen")                  # a float ring on the middle rope
    k.grow = damp_foot(50, 0.8)


def SM_Moor_Post(k):
    """A tarred pile with a rope round it and a brass hood."""
    k.lathe([(17, 0), (16.5, 40), (15.6, 100), (15.4, 146), (13, 151)], 20, ang=40, lobe=lambda a, t: 1 + 0.045 * math.sin(3 * a + 1) + 0.03 * math.sin(9 * a + 3 * t), sh=0.9)
    k.lathe([(16.8, 138), (17.8, 139), (17.8, 147), (12, 156), (4, 160), (0, 160)], 20, mat="Brass", ang=36)
    for i in range(6):
        k.torus(17.4, 2.3, M=T(0, 0, 92 + 4.2 * i) @ RX(k.rng.uniform(-2.5, 2.5)) @ RY(k.rng.uniform(-2, 2)), seg=20, sides=7, mat="Linen", sh=k.rng.uniform(0.8, 1.0))
    rope(k, [(14, 8, 96), (18, 6, 84), (17, 0, 60), (19, -4, 30), (17, -6, 12)], 2.2, 14)
    k.box((6, 34, 7), (0, 0, 126), c=1.4, mat="Rust")          # a cleat through the post
    for s in (-1, 1):
        k.lathe([(3.8, 0), (4.6, 1), (4, 4), (0, 5)], 10, M=T(0, s * 15.5, 126) @ RX(-90 * s), mat="Rust")
    k.box((40, 40, 5), (0, 0, 2.5), c=1.4, sh=0.8)
    for x in (-15, 15):
        for y in (-15, 15):
            k.rivet((x, y, 5), r=2, mat="Rust", seg=6)
    k.grow = lambda p: 1.0 * (1 - smooth01(p.z / 70)) + 0.2 * smooth01(1.5 * wob(p, 24, 2))


def SM_Moor_Bell(k):
    """The old diving bell: a brass pear with round windows, a doorway to the front and a slatted floor."""
    prof = [(134, 26), (138, 30), (138, 44), (132, 50), (130, 110), (124, 170), (108, 226), (82, 268), (50, 292), (26, 300), (0, 302)]
    seg = 48
    # The shell, left open at the doorway in front (between -24 and 24 degrees, below 196).
    pts = curve([(r, 0, z) for r, z in prof[4:]], 18)
    outer = [(138, 26), (138, 46), (131, 52), (131, 80)] + [(p.x, p.z) for p in pts]

    def door(a, z):
        half = 27.0 if z < 150 else 27.0 * math.sqrt(max(0.0, 1 - ((z - 150) / 48) ** 2)) if z < 198 else 0
        return half
    for side in (1, -1):
        k.sheet(lambda u, v, side=side: _bell_point(outer, u, v, door, side), 15, 26, t=5, mat="Brass", ang=60, sh=lambda p: 0.86 + 0.14 * wob(p, 60, 2))
    frame = []                                                # rim of the doorway
    for i in range(25):
        f = i / 24
        if f < 0.36:
            z, s = lerp(50, 150, f / 0.36), 1
        elif f > 0.64:
            z, s = lerp(150, 50, (f - 0.64) / 0.36), -1
        else:
            q = math.pi * (f - 0.36) / 0.28
            z, s = 150 + 48 * math.sin(q), math.cos(q)
        r = _radius_at(outer, z)
        a = math.radians(27.0 * s)
        frame.append((r * math.cos(a) + 1, r * math.sin(a), z))
    k.sweep(frame, 5.5, 10, mat="Rust")
    for p in frame[1::3]:
        k.ball(5, Vector(p) * 1.0 + Vector((5, 0, 0)), 8, 6, mat="Steel")
    k.lathe([(136, 22), (141, 26), (141, 36), (136, 40), (130, 40), (130, 22)], seg, mat="Rust", closed=True, ang=36)
    for z, r in ((112, 131), (206, 117)):                     # bands
        for side in (1, -1):
            k.sweep([polar(r + 1.5, side * lerp(29 if z < 200 else 0, 180, i / 20), z) for i in range(21)], 1.0, section=[(-7, -1.8), (7, -1.8), (6, 2.4), (-6, 2.4)], mat="Rust", ang=30)
        for i in range(30):
            a = 12 * i + 6
            if z < 200 and (a < 32 or a > 328):
                continue
            k.rivet(polar(r + 3.6, a, z), polar(1, a), 2.6, mat="Steel", seg=8)
    for a, z, r in ((68, 168, 24), (-68, 168, 24), (128, 160, 21), (-128, 160, 21), (180, 168, 24)):
        rr = _radius_at(outer, z)
        d = Vector(polar(1, a, 0.22)).normalized()
        m = aim(d, polar(rr - 4, a, z))
        k.lathe([(r * 0.72, 9), (r * 0.8, 11), (r, 9), (r * 1.08, 3), (r * 1.08, -3)], 24, M=m, mat="Rust", ang=36)
        k.lathe([(r * 0.8, 6), (r * 0.5, 9), (0, 10.4)], 20, M=m, mat="Amber", sh=0.62)
        for i in range(8):
            k.tube(1.8, 3, M=m @ RZ(45 * i) @ T(r * 0.92, 0, 9), seg=6, mat="Steel")
        for i in range(2):
            k.sweep([Vector(polar(r * 0.8, 90 * i)) + Vector((0, 0, 9)), Vector((0, 0, 14)), Vector(polar(-r * 0.8, 90 * i)) + Vector((0, 0, 9))], 1.3, 6, M=m, mat="Rust")
    # Inside: slatted floor, a bench along the back, a lamp.
    for i in range(11):
        y = -115 + 23 * i
        w = 2 * math.sqrt(max(0, 126 ** 2 - y * y))
        k.box((w, 20.5, 5), (0, y, 30), c=0.9, mat="Wood", sh=k.rng.uniform(0.76, 1.0))
    k.plate(arc_band(76, 122, 100, 260, 20), 7, (0, 0, 70), c=1.2, mat="Wood")
    for a in (110, 180, 250):
        k.box((9, 9, 38), (*polar(100, a)[:2], 50), c=1, mat="Wood", sh=0.8)
    hung_lamp(k, (0, 0, 196), 13, 32, cord=60)
    for i in range(6):                                        # ballast hung round the skirt
        a = 60 * i + 30
        k.box((14, 34, 24), M=RZ(a) @ T(128, 0, 13), c=3, mat="Rust", sh=0.85)
    # Crown: lifting eye, valve, air hose.
    k.lathe([(40, 294), (42, 300), (38, 306), (22, 312), (17, 320), (0, 322)], 24, mat="Rust", ang=40)
    k.torus(17, 5.5, M=T(0, 0, 337) @ RX(90), seg=22, sides=8, mat="Steel")
    pipe(k, [(44, 34, 286), (50, 42, 306), (38, 40, 326), (12, 24, 334), (3, 10, 350), (0, 6, 358)], 4.6, 10, 20, mat="Leather")
    wheel(k, T(-46, 30, 300) @ RX(-14) @ RY(-14), 13, 2, 5, mat="Rust")
    k.lathe([(3.5, 0), (3.5, 26)], 8, (-46, 30, 276), mat="Brass")
    k.box((3, 62, 22), M=T(118, 0, 214) @ RY(-20), c=1.4, mat="Slate")            # name plate over the door
    for i in range(5):
        k.box((1.6, 2.4, 11), M=T(120.4, -20 + 10 * i, 214.8) @ RY(-20), c=0.3, mat="Brass")
    k.box((7, 44, 4), (138, 0, 24), c=0.8, mat="Rust")
    k.grow = lambda p: 0.75 * (1 - smooth01((p.z - 20) / 90)) + 0.55 * smooth01(1.5 * wob(p, 44, 3)) if math.hypot(p.x, p.y) > 100 or p.z > 250 else 0.1


def _radius_at(outer, z):
    for (r0, z0), (r1, z1) in zip(outer, outer[1:]):
        if z0 <= z <= z1 and z1 > z0:
            return lerp(r0, r1, (z - z0) / (z1 - z0))
    return outer[-1][0]


def _bell_point(outer, u, v, door, side):
    """Point on one half of the bell: u from the doorway to the back, v from the foot to the crown."""
    f = v * (len(outer) - 1)
    i = min(int(f), len(outer) - 2)
    r = lerp(outer[i][0], outer[i + 1][0], f - i)
    z = lerp(outer[i][1], outer[i + 1][1], f - i)
    a = math.radians(side * lerp(door(0, z) if z > 48 else 0.0, 180.0, u))
    return (r * math.cos(a), r * math.sin(a), z)


def SM_Moor_Gantry(k):
    """Two leaning legs, a trussed beam and a winch: what the bell hangs from."""
    for s in (-1, 1):
        for f in (-1, 1):
            beam(k, (s * 198, f * 52, 0), (s * 178, f * 14, 590), 15, 15, mat="Steel")
            k.box((22, 24, 9), (s * 197, f * 47, 4.5), c=1.8, mat="Rust")
            for y in (-7, 7):
                k.rivet((s * 197 + s * 6, f * 47 + y, 9), r=2.4, mat="Steel", seg=6)
        for z in (110, 230, 350, 470):
            f = z / 590
            y = lerp(52, 14, f)
            x = s * lerp(198, 178, f)
            k.box((9, y * 2, 9), (x, 0, z), c=1.2, mat="Steel", sh=0.9)
            if z < 460:
                y2, x2 = lerp(52, 14, (z + 120) / 590), s * lerp(198, 178, (z + 120) / 590)
                d = 1 if (z // 120) % 2 else -1
                beam(k, (x, -d * y, z), (x2, d * y2, z + 120), 4, 6, mat="Rust")
        beam(k, (s * 183, 0, 440), (s * 92, 0, 578), 11, 13, mat="Steel")         # knee
    for y in (-15, 15):
        k.box((420, 9, 12), (0, y, 606), c=1.4, mat="Steel")
        k.box((400, 9, 10), (0, y, 568), c=1.4, mat="Steel", sh=0.9)
        for i in range(8):
            a, b = -190 + 47.5 * i, -190 + 47.5 * (i + 1)
            beam(k, (a, y, 570 if i % 2 else 602), (b, y, 602 if i % 2 else 570), 5, 6, mat="Rust")
    for x in (-150, -50, 50, 150):
        k.box((8, 38, 8), (x, 0, 614), c=1, mat="Steel")
    for x in (-34, 34):                                       # wheels in the beam
        m = T(x, 0, 592) @ RX(90)
        k.lathe([(27, -6), (27, -3), (21, 0), (27, 3), (27, 6), (8, 6), (8, -6)], 28, M=m, mat="Brass", closed=True, ang=40)
        k.tube(5, 44, M=m @ T(0, 0, -22), seg=12, mat="Steel")
    def chain(points, size, count):
        path = curve(points, count + 1)
        for i in range(count):
            a, b = path[i], path[i + 1]
            m = aim(b - a, (a + b) / 2) @ RZ(90 * (i % 2)) @ RX(90) @ SC(0.62, 1, 1)
            k.torus((b - a).length * 0.62, size, M=m, seg=12, sides=6, mat="Steel", sh=0.95)
    chain([(0, 0, 562), (0, 0, 360)], 3.0, 15)
    k.lathe([(12, -8), (15, -4), (15, 4), (12, 8)], 16, M=T(0, 0, 558) @ RX(90), mat="Rust")
    chain([(-34, 0, 566), (-120, 0, 440), (-176, 10, 190)], 2.4, 28)
    # Winch at the foot of one leg.
    m = T(-186, 0, 150) @ RX(90)
    k.lathe([(24, -34), (24, -30), (13, -29), (13, 29), (24, 30), (24, 34), (0, 34)], 24, M=m, mat="Rust", ang=36)
    for i in range(9):
        k.torus(15, 2.6, M=m @ T(0, 0, -24 + 6 * i), seg=18, sides=6, mat="Steel", sh=0.9)
    k.gear(29, 20, 5, M=m @ T(0, 0, 39), mat="Brass")
    k.sweep([(0, 0, 40), (0, 0, 52), (22, 0, 53), (24, 0, 66)], 2.6, 8, M=m, mat="Steel")
    hung_lamp(k, (150, 0, 528), 12, 30, cord=22)
    # Working lamp and a signal flag on top.
    k.sweep([(182, 0, 600), (182, 0, 620)], 2, 6, mat="Steel")
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 140)) + 0.6 * smooth01(1.5 * wob(p, 50, 3))


def SM_Moor_Forge(k):
    """Bram's hearth: slate block with live coals, a brass hood, bellows and the anvil in front."""
    k.box((118, 176, 12), (-36, 30, 6), c=2, sh=0.8)
    for z0, z1, parts in ((12, 40, 3), (40, 66, 2), (66, 88, 3)):
        for i in range(parts):
            w = 168 / parts
            k.stone((108, w - 1.2, z1 - z0 - 0.8), (-38 + k.rng.uniform(-1, 1), 30 - 84 + w * (i + 0.5), (z0 + z1) / 2), r=3, rough=0.7, chip=1.2, grid=24, sh=k.rng.uniform(0.82, 1.0))
    for x, y, sx, sy in ((-38, -52, 116, 18), (-38, 112, 116, 18), (12, 30, 18, 164)):
        k.stone((sx, sy, 14), (x, y, 94), r=3, rough=0.6, chip=1.0, grid=22, sh=0.98)
    k.ground(lambda x, y: 92 + 10 * math.exp(-((x / 34) ** 2 + (y / 48) ** 2)) + 3 * wob((x, y, 0), 14, 2), 14, size=(92, 146), mat="Cinder", M=T(-42, 30, 0), sh=1.0)
    for i in range(16):
        k.rock((15, 13, 11), (-42 + k.rng.uniform(-34, 34), 30 + k.rng.uniform(-56, 56), 97), n=10, mat="Cinder")
    k.stone((22, 170, 128), (-86, 30, 152), r=3, rough=0.7, grid=30, sh=0.86)                            # back wall
    for y in (-46, 106):
        k.box((13, 13, 62), (4, y, 126), c=2, mat="Rust")
    hood = []
    for x0, x1, y0, y1, z in ((-94, 14, -56, 116, 154), (-94, 14, -56, 116, 164), (-84, -30, 2, 58, 212), (-82, -34, 6, 54, 224)):
        hood.append([(x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z)])
    vs = [p for ring in hood for p in ring]
    fs = [(4 * i + j, 4 * i + (j + 1) % 4, 4 * i + 4 + (j + 1) % 4, 4 * i + 4 + j) for i in range(3) for j in range(4)] + [(3, 2, 1, 0), (12, 13, 14, 15)]
    k.put(vs, fs, mat="Brass", ang=20)
    k.box((112, 176, 8), (-40, 30, 156), c=2, mat="Rust")
    rivets(k, [(14.5, y, z) for z in (159.5,) for y in range(-46, 112, 19)], (1, 0, 0), 2.2, mat="Steel", seg=8)
    k.tube(20, 18, (-58, 30, 222), 24, mat="Rust")
    k.lathe([(20, 0), (24, 1), (24, 5), (20, 6)], 24, (-58, 30, 230), mat="Brass")
    # Bellows at the side.
    m = T(-44, -92, 70) @ RX(8)
    for t, s in ((-12, 1.0), (12, 1.0)):
        k.plate([(-46, -10), (-20, -26), (26, -26), (40, -12), (40, 12), (26, 26), (-20, 26), (-46, 10)], 4, M=m @ T(0, 0, t) @ RY(-t * 0.35), c=1, mat="Wood")
    k.sheet(lambda u, v: (m @ Vector((36 * math.cos(u * math.tau) + (0 if True else 0), 22 * math.sin(u * math.tau) * (1 + 0.10 * math.sin(v * 18)), lerp(-11, 11, v)))), 24, 8, t=1, wrap=True, mat="Leather")
    k.lathe([(8, 0), (4, 22), (4, 34)], 12, M=m @ T(30, 0, 0) @ aim((0.2, 1, 0.1)), mat="Brass")
    beam(k, (-44, -100, 0), (-44, -96, 58), 14, 40, mat="Wood")
    # Anvil on its block.
    k.lathe([(28, 0), (27, 4), (25, 44), (26, 47), (0, 47)], 16, (68, -30, 0), mat="Wood", lobe=lambda a, t: 1 + 0.05 * math.sin(3 * a), ang=40)
    k.lathe([(26.4, 34), (28, 35), (28, 40), (26.4, 41)], 16, (68, -30, 0), mat="Rust")
    a = T(68, -30, 47)
    k.box((26, 34, 8), M=a @ T(0, 0, 4), c=2, taper=(0.8, 0.7), mat="Steel")
    k.box((15, 20, 10), M=a @ T(0, 0, 12), c=2, mat="Steel", sh=0.9)
    k.box((20, 50, 13), M=a @ T(0, 0, 22), c=1.8, mat="Steel")
    k.lathe([(6.6, 0), (6, 8), (3.4, 20), (0.8, 27)], 12, M=a @ T(0, 24, 23) @ RX(-86), mat="Steel")
    k.box((7, 14, 8), M=a @ T(2, -2, 33) @ RZ(28), c=1.2, mat="Steel", sh=0.9)          # hammer
    k.sweep([a @ Vector((4, -4, 33)), a @ Vector((34, -18, 32))], [1.8, 2.2], 8, mat="Wood")
    # Quench tub and tongs.
    cask(k, T(60, 92, 0), 27, 48, 14, (0.2, 0.8), bung=False)
    k.lathe([(22, 0), (0, 0.5)], 22, (60, 92, 44), mat="Ink", sh=0.9)
    for i, y in enumerate((-20, 4, 28)):
        k.sweep(curve([(22, y, 88), (24, y + 2, 66), (24, y - 3, 40)], 8), 1.5, 6, mat="Steel")
        k.torus(4.4, 1.3, M=T(24, y - 3, 36) @ RY(90), seg=12, sides=5, mat="Steel")
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 60)) + 0.6 * smooth01((p.z - 120) / 40) * smooth01(1 - abs(p.y - 30) / 90)


def SM_Moor_LensBench(k):
    """Pell's bench: a grinding wheel on a treadle, trays of coloured glass, a swinging magnifier."""
    for s in (-1, 1):
        for x in (-46, 42):
            k.lathe([(6, 0), (6.6, 4), (4.4, 12), (6, 38), (4.6, 64), (6, 74)], 10, (x, s * 98, 0), mat="Wood", ang=50)
        k.box((92, 6, 9), (-2, s * 98, 14), c=1, mat="Wood", sh=0.85)
    k.box((6, 196, 8), (-40, 0, 14), c=1, mat="Wood", sh=0.8)
    for i in range(4):
        k.box((27, 219, 6), (-43 + 28 * i, 0, 78), c=1.2, mat="Wood", sh=k.rng.uniform(0.82, 1.0))
    k.box((4, 219, 9), (57, 0, 74), c=1, mat="Brass", sh=0.9)
    # Wheel and drive.
    m = T(10, -58, 104) @ RX(90)
    k.lathe([(23, -5), (24.4, -3), (24.4, 3), (23, 5), (6, 6), (6, -6)], 32, M=m, closed=True, mat="Slate", ang=40)
    k.lathe([(4, -18), (4, 18)], 10, M=m, mat="Steel")
    for y in (-74, -42):
        beam(k, (10, y, 80), (10, y, 108), 8, 6, mat="Brass")
    k.lathe([(10, -2), (12, -2), (10.5, 0), (12, 2), (10, 2), (4, 2), (4, -2)], 20, M=m @ T(0, 0, 20), closed=True, mat="Brass")
    k.torus(30, 3, M=T(0, -90, 38) @ RX(90), seg=30, sides=7, mat="Rust")
    for i in range(5):
        k.sweep([(0, 0, 0), polar(30, 72 * i)], 1.7, 6, M=T(0, -90, 38) @ RX(90), mat="Rust")
    for s in (-1, 1):
        k.sweep([(s * 30, -89, 40), (10 + s * 11, -79, 106)], 0.9, 5, mat="Leather")
    k.box((44, 26, 3), M=T(26, -60, 9) @ RY(9), c=0.8, mat="Wood")
    # Trays of glass.
    glass = ("Glass", "Amber", "Crystal", "Glass", "Teal", "Glass")
    for j, y in enumerate((8, 48, 86)):
        k.box((60, 34, 3), (14, y, 82.5), c=0.8, mat="Leather", sh=0.8)
        for s in (-1, 1):
            k.box((60, 2.4, 7), (14, y + s * 17, 84), c=0.5, mat="Wood")
            k.box((2.4, 34, 7), (14 + s * 30, y, 84), c=0.5, mat="Wood")
        for i in range(6):
            q = Vector((-6 + 20 * (i % 3), y - 8 + 16 * (i // 2 % 2) * 1.0, 85))
            q = Vector((-6 + 20 * (i % 3), y - 8 + 16 * (i // 3), 85))
            if k.rng.random() < 0.14:
                continue
            k.lathe([(5.6, 0), (7, 0.6), (7, 1.8), (5.8, 2.4)], 14, q, mat="Brass")
            k.lathe([(5.8, 1.8), (3.4, 3.8), (0, 4.6)], 14, q, mat=glass[(i + j * 2) % 6], sh=0.8)
    # Back rack with finished lenses standing up.
    k.box((10, 214, 5), (-50, 0, 114), c=1, mat="Wood")
    for y in (-104, 0, 104):
        k.box((8, 7, 38), (-51, y, 98), c=1, mat="Wood")
    for i in range(8):
        y = -88 + 25 * i
        r = k.rng.uniform(7, 11)
        w = T(-49, y, 116.5 + r) @ RY(82)
        k.torus(r, 1.5, M=w, seg=20, sides=6, mat="Brass")
        k.lathe([(0, -2), (r * 0.7, -1.4), (r, 0), (r * 0.7, 1.4), (0, 2)], 18, M=w, mat=glass[(i * 5 + 1) % 6], ang=60, sh=0.8)
    # Magnifier on an arm, lamp behind it.
    k.lathe([(9, 81), (9, 83), (3, 85), (3, 92)], 14, (-22, 24, 0), mat="Brass")
    k.sweep(curve([(-22, 24, 90), (-30, 22, 118), (-16, 14, 140), (4, 6, 134)], 14), 1.7, 7, mat="Brass")
    w = T(16, 0, 128) @ RZ(-24) @ RY(48)
    k.torus(14, 1.9, M=w, seg=26, sides=7, mat="Brass")
    k.lathe([(0, -2.4), (9, -1.8), (13.6, 0), (9, 1.8), (0, 2.4)], 22, M=w, mat="Glass", ang=60)
    hung_lamp(k, (-26, 78, 134), 7, 17)
    beam(k, (-46, 78, 116), (-46, 78, 149), 4, 4, mat="Brass")
    beam(k, (-46, 78, 148.4), (-24, 78, 148.4), 3, 3, mat="Brass")
    k.lathe([(12, 0), (13, 2), (13, 18), (11, 18), (11, 5), (0, 5)], 18, (30, 96, 0), mat="Rust")               # slurry pail
    k.grow = damp_foot(40, 0.6)


def SM_Moor_ChartTable(k):
    """Orla's table: one great chart of the drowned city, weights, dividers and a lamp on an arm."""
    for s in (-1, 1):
        for x in (-52, 52):
            k.lathe([(8, 0), (9, 5), (5.4, 13), (8, 24), (8.6, 40), (5.6, 52), (8, 66), (8, 74)], 12, (x, s * 92, 0), mat="Wood", ang=50)
        beam(k, (-52, s * 92, 18), (52, s * 92, 18), 8, 8)
    beam(k, (0, -92, 18), (0, 92, 18), 9, 9)
    k.box((132, 214, 14), (0, 0, 72), c=1.8, mat="Wood", sh=0.85)
    for i in range(5):
        k.box((31.4, 240, 7), (-64 + 32 * i, 0, 82.5), c=1.6, mat="Wood", sh=k.rng.uniform(0.82, 1.0))
    for y in (-60, 0, 60):
        k.lathe([(3, 0), (4, 2), (0, 4)], 10, M=T(66, y, 72) @ RY(90), mat="Brass")

    def chart(u, v):
        x, y = lerp(-66, 66, u), lerp(-104, 104, v)
        z = 86.8 + 0.8 * wob((x, y, 0), 26, 3)
        edge = max(0.0, abs(v - 0.5) * 2 - 0.88) / 0.12
        return (x, y, z + 6 * edge * edge)
    k.sheet(chart, 10, 16, t=0.7, mat="Paper")
    # What is drawn on it, big enough to read from above.
    for r in (34, 24, 11):
        k.ring(r, 1.4, 0.5, (8, 44, 88.6), 40, mat="Ink")
    for i in range(8):
        k.box((40 if i % 2 else 52, 1.1, 0.5), M=T(8, 44, 88.6) @ RZ(45 * i) @ T((20 if i % 2 else 26) - 4, 0, 0), c=0, mat="Ink")
    for i in range(6):                                        # floors of the city, one below the other
        w = 46 - 5 * i
        pts = [(-6 + 10 * i - w / 6 + k.rng.uniform(-3, 3), -78 + 18 * i * 0.6 + f * w) for f in (0, 0.3, 0.6, 1.0)]
        k.sweep(curve([(-46 + 13 * i, -94 + f * 58 + k.rng.uniform(-3, 3), 88.7) for f in (0, 0.33, 0.66, 1.0)], 9), 0.8, 5, mat="Ink")
    k.sweep(curve([(-46, -60, 88.9), (-18, -80, 88.9), (4, -54, 88.9), (22, -30, 88.9), (8, 8, 88.9), (8, 40, 88.9)], 24), 1.0, 5, mat="Cloth")          # the way so far, in red
    k.lathe([(3.4, 0), (3.4, 1), (1, 2), (1, 9), (3, 11), (0, 13)], 10, (8, 44, 88), mat="Brass")
    for x, y in ((-60, -98), (60, -96), (-60, 98)):
        k.lathe([(6.4, 0), (6.8, 1), (6.8, 4), (4, 6), (3, 8), (4, 10), (0, 11)], 14, (x, y, 88), mat="Brass")
    k.stone((14, 11, 7), (58, 96, 94), r=2, rough=0.8, grid=8, mat="Slate")
    d = (T(34, -36, 90))                                      # dividers
    for s in (-1, 1):
        k.sweep([d @ Vector((s * 13, 0, 0)), d @ Vector((0, s * 1.0, 17))], [0.5, 1.6], 6, mat="Brass")
    k.lathe([(2.6, -2), (2.6, 2)], 10, M=d @ T(0, 0, 18) @ RX(90), mat="Brass")
    pile(k, -56, 60, 86, 3, 22, twist=12, drift=1)
    scroll(k, T(-60, 6, 91) @ RZ(84), 4.6, 50)
    scroll(k, T(-52, 0, 90.4) @ RZ(97), 3.6, 40, sh=0.85)
    beam(k, (-68, -70, 86), (-68, -70, 108), 4, 4, mat="Brass")
    k.lathe([(11, 0), (12, 2), (5, 4)], 14, (-66, -70, 86), mat="Brass")
    hung_lamp(k, (-54, -70, 98), 6, 14)
    # Rolls in a crate below.
    k.box((44, 60, 5), (0, 30, 24), c=1, mat="Wood", sh=0.8)
    for i in range(5):
        scroll(k, T(0, 8 + 11 * i, 31.5), 5.0, 62, sh=k.rng.uniform(0.7, 0.95), tie=False)
    k.grow = damp_foot(36, 0.6)


def SM_Moor_StashChest(k):
    """Tobit's locker: a brass strongbox with a round lid lock, made to hold back the sea."""
    k.box((100, 170, 9), (0, 0, 9.5), c=1.8, mat="Rust")
    for x in (-40, 40):
        for y in (-74, 74):
            k.box((18, 18, 7), (x, y, 3.5), c=1.4, mat="Rust", sh=0.85)
    k.box((94, 164, 50), (0, 0, 39), c=3, mat="Brass", sh=0.9)
    for y in (-54, 0, 54):                                    # wooden panels between the brass
        for s in (-1, 1):
            k.box((3, 42, 34), (s * 47, y, 38), c=1.0, mat="Wood", sh=k.rng.uniform(0.8, 1.0))
    for s in (-1, 1):
        k.box((62, 3, 34), (0, s * 82, 38), c=1.0, mat="Wood", sh=0.9)
        k.sweep(curve([(-16, s * 84, 46), (-14, s * 90, 42), (14, s * 90, 42), (16, s * 84, 46)], 10), 2.4, 8, mat="Steel")
    out = [(-50, 0)] + [(-50 + 0 + 50 * (1 - math.cos(math.pi * i / 10)), 30 * math.sin(math.pi * i / 10) ** 0.8) for i in range(1, 10)] + [(50, 0)]
    k.plate(out, 172, M=T(0, 0, 66) @ RX(90), c=1.6, mat="Brass", ang=30)
    for y in (-70, -27, 27, 70):                              # straps over the lid and down the front
        pts = [(x * 1.03, y, 66 + z * 1.03 + 0.6) for x, z in out]
        k.sweep(pts, 1.0, section=[(-6.5, -1.3), (6.5, -1.3), (5.8, 1.6), (-5.8, 1.6)], mat="Rust", up=(0, 1, 0), ang=30)
        for s in (-1, 1):
            k.box((4, 11, 46), (s * 48.6, y, 42), c=1, mat="Rust")
        for i in range(1, 10, 2):
            x, z = out[i]
            k.ball(4.6, (x * 1.05, y, 66 + z * 1.05 + 1.2), 8, 6, mat="Steel")
    m = T(49, 0, 60) @ RY(90)                                 # lock wheel in front
    k.lathe([(21, 0), (21, 3), (18, 5), (14, 5), (12, 3), (0, 3)], 28, M=m, mat="Steel", ang=36)
    k.torus(12, 1.8, M=m @ T(0, 0, 7), seg=22, sides=7, mat="Brass")
    for i in range(3):
        k.sweep([polar(12, 60 * i, 7), polar(-12, 60 * i, 7)], 1.5, 6, M=m, mat="Brass")
    k.ticks(17, 24, (2.6, 0.8, 0.5), 5.1, long_every=6, M=m, mat="Slate", sh=0.4)
    for s in (-1, 1):
        k.box((90, 5, 3), (0, s * 84.6, 65), c=0.6, mat="Steel")
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 40)) + 0.5 * smooth01(1.5 * wob(p, 30, 4))
    k.box((3, 1, 1), (0, 0, 99.5), c=0, mat="Rust")


def SM_Moor_Stall(k):
    """Marrow's stall: a patched awning over a counter of odds and ends."""
    for x, h in ((-98, 262), (86, 214)):
        for y in (-146, 0, 146):
            if x > 0 and y == 0:
                continue
            post(k, x, y, 0, h - (0 if x < 0 else 0), 5.6, 10, lean=(k.rng.uniform(-1, 1), k.rng.uniform(-1, 1)))
    beam(k, (-98, -156, 252), (-98, 156, 252), 8, 9)
    beam(k, (88, -158, 206), (88, 158, 206), 8, 9)
    n = 8
    for i in range(n):                                        # strips of two cloths, sagging between their ropes
        y0, y1 = -160 + 40 * i, -160 + 40 * (i + 1)
        mat = "Cloth" if i % 2 == 0 else "Linen"

        def strip(u, v, y0=y0, y1=y1):
            x = lerp(-110, 104, v)
            z = lerp(262, 212, v) - 11 * math.sin(math.pi * v) - 3.0 * math.sin(math.pi * u) + 1.5 * wob((x, y0 + 40 * u, 0), 30, 2)
            return (x, lerp(y0, y1, u), z)
        k.sheet(strip, 5, 9, t=0.9, mat=mat, sh=k.rng.uniform(0.85, 1.0))
        k.sheet(lambda u, v, y0=y0: (104 + 5 * v + 1.6 * math.sin(u * 6), lerp(y0, y0 + 40, u), 212 - (15 + 11 * math.sin(math.pi * u) ** 0.6) * v), 7, 3, t=0.9, mat=mat, sh=0.95)
    k.sheet(lambda u, v: (lerp(-34, 12, v), lerp(66, 104, u), lerp(262, 212, (lerp(-34, 12, v) + 110) / 214) - 11 * math.sin(math.pi * (lerp(-34, 12, v) + 110) / 214) - 0.4), 5, 5, t=0.8, mat="Leather", sh=1.0)       # a patch
    # Counter.
    k.box((56, 286, 8), (54, 0, 92), c=1.6, mat="Wood")
    for i in range(9):
        k.box((5, 30.4, 84), (76, -126 + 31.5 * i, 44), c=1.1, mat="Wood", sh=k.rng.uniform(0.76, 1.0))
    for s in (-1, 1):
        k.box((46, 5, 84), (52, s * 139, 44), c=1, mat="Wood", sh=0.85)
    k.box((4, 280, 6), (79.4, 0, 78), c=1, mat="Rust")
    # Goods.
    for i, (x, y, mat) in enumerate(((44, -118, "Glass"), (58, -104, "Teal"), (40, -98, "Glass"), (60, 88, "Amber"), (44, 100, "Glass"))):
        k.lathe([(6, 0), (7, 1), (7, 11), (3, 15), (3, 20), (4, 21), (0, 21.4)], 14, (x, y, 96), mat=mat, sh=0.8)
    cockle(k, T(66, -66, 96.4), 13)
    k.lathe([(13, 0), (15, 6), (16, 8), (13, 8), (12, 3), (0, 3)], 20, (50, -34, 96), mat="Brass")
    for i in range(7):
        k.ball(k.rng.uniform(4, 6), (50 + k.rng.uniform(-8, 8), -34 + k.rng.uniform(-8, 8), 102), 9, 7, mat=k.rng.choice(("Shell", "Crystal", "Rust")))
    tome(k, T(56, 12, 100) @ RZ(20), 24, 33, 7, mat="Cloth")
    tome(k, T(54, 14, 107) @ RZ(-8), 22, 30, 6, mat="Leather")
    k.gear(13, 14, 4, M=T(54, 52, 98) @ RZ(10), mat="Brass")
    k.lathe([(9, 0), (9, 20), (10, 21), (0, 21)], 16, (62, 122, 96), mat="Rust")
    for y, z, r in ((-104, 172, 8), (-52, 178, 10), (58, 176, 9), (108, 170, 8)):
        if abs(y) in (52, 108):
            hung_lamp(k, (84, y, z), r, 22, cord=16)
        else:
            k.sweep([(84, y, 202), (84, y, z + 10)], 0.6, 5, mat="Linen")
            k.lathe([(0, 0), (6, 4), (8, 12), (5, 20), (2, 24), (0, 25)], 12, (84, y, z - 14), mat="Leather" if y < 0 else "Brass")
    # Stock behind: shelves, sacks, a crate.
    for z in (52, 108, 164):
        k.box((34, 280, 5), (-88, 0, z), c=1, mat="Wood", sh=0.85)
    for i in range(15):
        z = (54.5, 110.5, 166.5)[i % 3]
        y = -118 + 58 * (i // 3) + k.rng.uniform(-8, 8)
        if i % 4 == 0:
            k.box((26, 34, 26), M=T(-88, y, z + 13) @ RZ(k.rng.uniform(-8, 8)), c=1.4, mat="Wood", sh=0.9)
        elif i % 4 == 1:
            k.lathe([(10, 0), (13, 4), (13, 16), (6, 24), (7, 28), (0, 29)], 14, (-88, y, z), mat=k.rng.choice(("Rust", "Brass", "Glass")))
        elif i % 4 == 2:
            pile(k, -88, y, z, 3, 20, twist=8)
        else:
            lump(k, (28, 36, 28), (-88, y, z + 12), i, mat="Linen", seg=14, rows=9)
    for y, s in ((-116, 44), (112, 38)):
        lump(k, (s, s * 1.1, s * 0.95), (6, y, s * 0.42), y, mat="Linen", bumps=0.10)
        k.torus(s * 0.16, 2.2, (6, y, s * 0.86), seg=12, sides=6, mat="Leather")
    k.grow = damp_foot(50, 0.6)


def SM_Moor_Hut(k):
    """A hut under an upturned boat: plank walls, a round window with light in it, a stove pipe."""
    for y in (-170, 170):                                     # floor frame
        k.box((372, 60, 9), (0, y, 4.5), c=1.4, sh=k.rng.uniform(0.7, 0.9))
    k.box((360, 400, 10), (0, 0, 7), c=1.6, sh=0.75)
    H = 232
    for s in (-1, 1):                                         # long walls (X) of upright boards; the front one has the door
        for i in range(13):
            y = -186 + 31 * i
            h = H + k.rng.uniform(-4, 0)
            if s > 0 and 20 < y < 110:                        # doorway
                k.box((8, 29.6, h - 196), (s * 172, y, 12 + 196 + (h - 196) / 2 - 4), c=1.2, sh=k.rng.uniform(0.78, 1.0))
                continue
            k.box((8, 29.8, h), (s * 172 + k.rng.uniform(-1.2, 1.2), y, 10 + h / 2), c=1.4, sh=k.rng.uniform(0.74, 1.0))
        for z in (46, 214):
            if s > 0:
                k.box((6, 208, 12), (s * 178, -98, z), c=1.4, sh=0.9)
                k.box((6, 72, 12), (s * 178, 158, z), c=1.4, sh=0.9)
            else:
                k.box((6, 394, 12), (s * 178, 0, z), c=1.4, sh=0.9)
        for i in range(11):
            x = -155 + 31 * i
            h = H + 62 * math.cos(x / 172 * math.pi / 2) ** 0.8
            k.box((29.8, 8, h), (x, s * 194 + k.rng.uniform(-1.2, 1.2), 10 + h / 2), c=1.4, sh=k.rng.uniform(0.74, 1.0))
        k.box((340, 6, 12), (0, s * 200, 46), c=1.4, sh=0.9)
        k.box((340, 6, 12), (0, s * 200, 206), c=1.4, sh=0.9)
        for x in (-172, 172):
            k.box((18, 18, H + 8), (x, s * 192, 10 + H / 2), c=2.4, sh=0.95)

    def hull(u, v):
        """The boat, keel up, bow towards -Y."""
        t = lerp(-1, 1, v)
        full = max(0.0, 1 - abs(t) ** 3.4) ** 0.55 if t < 0 else max(0.0, 1 - 0.55 * abs(t) ** 4) ** 0.6
        a = lerp(-1, 1, u) * math.pi / 2
        x = 208 * full * math.sin(a) * (1 - 0.06 * math.cos(a))
        z = 232 + 118 * (0.72 + 0.28 * full) * math.cos(a) ** 0.72 + 18 * abs(t) ** 3 * (1 if t < 0 else 0.4) - 9 * full * abs(math.sin(a)) ** 5
        lap = 2.6 * ((u * 14) % 1.0)
        return (x * (1 - lap / 260), t * 228, z - lap * 0.6 * math.cos(a) * 0 - lap * 0.0)
    k.sheet(hull, 28, 22, t=6, mat="Wood", ang=26, sh=0.84, wear=lambda p: 0.7 * smooth01(1.4 * wob(p, 36, 6)))
    for i in range(1, 14):                                    # the laps of its planks
        if i == 7:
            continue
        lap = [Vector(hull(i / 14, 0.02 + 0.96 * j / 22)) for j in range(23)]
        k.sweep([p + Vector((0, 0, 0.8)) for p in lap], 1.0, section=[(-3.2, -1.6), (3.2, -1.6), (2.4, 2.4), (-2.4, 2.4)], mat="Wood", sh=k.rng.uniform(0.86, 1.04), ang=30)
    keel = curve([(0, -226, 262), (0, -214, 330), (0, -170, 366), (0, -60, 358), (0, 80, 354), (0, 216, 356)], 24)
    k.sweep(keel, 1.0, section=[(-7, -8), (7, -8), (5, 12), (-5, 12)], mat="Wood", up=(1, 0, 0), sh=0.95)
    for t, y in ((0, -140), (0, -40), (0, 60), (0, 160)):     # ropes over the hull
        rope(k, [(-204, y, 236), (-168, y + 2, 296), (-80, y, 346), (0, y, 368), (80, y, 346), (168, y - 2, 296), (204, y, 236)], 2.6, 20)
    # Door, ajar.
    k.box((10, 9, 200), (176, 21, 110), c=1.6, sh=0.95)
    k.box((10, 9, 200), (176, 107, 110), c=1.6, sh=0.95)
    k.box((12, 104, 10), (176, 64, 212), c=1.6, sh=0.95)
    k.box((4, 80, 194), (160, 64, 108), c=0, mat="Amber", sh=0.34)                 # the warm room behind it
    d = T(178, 104, 12) @ RZ(-128)
    for i in range(3):
        k.box((26.4, 5, 192), M=d @ T(-14 - 27 * i, 0, 96), c=1.2, sh=k.rng.uniform(0.8, 1.0))
    for z in (40, 150):
        k.box((78, 3, 9), M=d @ T(-41, 4, z), c=1, mat="Rust")
    k.ball(6, d @ Vector((-74, 5, 96)), 9, 6, mat="Brass")
    k.box((40, 96, 8), (198, 64, 4), c=1.8, sh=0.9)
    # Round windows.
    for m in (T(177, -98, 138) @ RY(90), T(10, 199, 140) @ RX(-90), T(-40, -199, 140) @ RX(90)):
        k.lathe([(27, -3), (27, 6), (31, 8), (36, 5), (36, -3)], 28, M=m, mat="Brass", ang=36)
        k.lathe([(28, 3.4), (0, 4)], 24, M=m, mat="Amber", sh=0.55)
        for i in range(2):
            k.box((54, 3, 3), M=m @ RZ(90 * i) @ T(0, 0, 5.4), c=0.5, mat="Brass")
        for i in range(8):
            k.rivet(m @ Vector(polar(32, 45 * i, 7)), (m.to_3x3() @ Vector((0, 0, 1))), 2, mat="Steel", seg=6)
    # Stove pipe with a hat.
    pipe(k, [(-104, 90, 270), (-104, 90, 340), (-104, 90, 392)], 12, 16, 8, mat="Rust", ends=False)
    k.lathe([(13, 0), (16, 1), (16, 5), (13, 6)], 16, (-104, 90, 350), mat="Steel")
    k.lathe([(24, 0), (22, 3), (0, 16)], 18, (-104, 90, 403), mat="Rust", ang=40)
    for i in range(3):
        p = polar(11, 120 * i)
        k.tube(1.4, 14, (-104 + p[0], 90 + p[1], 390), 5, mat="Steel")
    k.lathe([(24, -6), (28, -2), (14, 6)], 16, (-104, 90, 326), mat="Rust")
    # Life outside: a bench, a coil, floats on a rope, a lamp by the door.
    k.box((30, 96, 6), (192, -104, 46), c=1.4, sh=0.95)
    for y in (-144, -64):
        k.box((24, 8, 43), (192, y, 21.5), c=1.2, sh=0.85)
    for i in range(3):
        k.torus(17 - 1.2 * i, 3.2, (192, -84, 52 + 5 * i), seg=20, sides=6, mat="Linen")
    k.sweep([(174, 0, 196), (196, 0, 202)], 2.2, 7, mat="Rust")
    hung_lamp(k, (194, 0, 176), 9, 22)
    for i in range(5):
        k.ball((15, 15, 19), (186, -170 + 0 * i, 180 - 21 * i), 12, 8, mat=("Cloth", "Amber", "Linen", "Cloth", "Linen")[i], sh=0.7)
    k.sweep([(186, -170, 200), (186, -170, 86)], 1.2, 5, mat="Linen")
    k.box((60, 5, 26), M=T(150, 203, 100) @ RX(-4), c=1, mat="Slate")
    k.grow = lambda p: 0.9 * (1 - smooth01(p.z / 90)) + 0.8 * smooth01((p.z - 250) / 60) * smooth01(1.6 * wob(p, 60, 3) + 0.2)


def SM_Moor_FirePit(k):
    """A ring of slate round live coals, on a tray of sand so that the raft does not burn."""
    k.lathe([(84, 0), (85, 2), (85, 9), (80, 10), (78, 6), (0, 6)], 36, mat="Rust", ang=36)
    k.lathe([(79, 6), (74, 8.5), (60, 7.6), (45, 9), (0, 10)], 36, mat="Silt", ang=80, sh=0.8, lobe=lambda a, t: 1 + 0.012 * math.sin(9 * a))
    for i in range(11):
        a = 32.7 * i + k.rng.uniform(-3, 3)
        k.stone((k.rng.uniform(20, 25), k.rng.uniform(28, 33), k.rng.uniform(17, 23)), r=3.4, rough=1.6, chip=2, grid=11, M=RZ(a) @ T(57, 0, 16) @ RY(k.rng.uniform(-7, 7)) @ RX(k.rng.uniform(-5, 5)),
                sh=k.rng.uniform(0.72, 1.0))
    k.lathe([(46, 4), (40, 14), (24, 20), (0, 23)], 26, mat="Cinder", ang=60, lobe=lambda a, t: 1 + 0.08 * math.sin(5 * a))
    for i in range(20):
        p = polar(38 * math.sqrt((i + 0.5) / 20), 137.5 * i)
        k.rock((12, 10, 9), (p[0], p[1], 21 - 0.1 * math.hypot(p[0], p[1]) + k.rng.uniform(-2, 2)), n=9, mat="Cinder", sh=k.rng.uniform(0.7, 1.0))
    for i in range(5):                                        # logs leaning together
        a = 72 * i + 10
        base, tip = Vector(polar(37, a, 21)), Vector(polar(7, a + 24, 46))
        k.sweep([base, base.lerp(tip, 0.5) + Vector((0, 0, 1)), tip], [5.2, 5.6, 4.6], 9, mat="Wood", sh=0.42)
        k.sweep([base.lerp(tip, 0.72), tip + (tip - base) * 0.05], [5.9, 4.4], 9, mat="Cinder", sh=0.9)
    k.lathe([(3, 0), (12, 1), (14, 6), (13, 14), (8, 18), (3, 19), (3, 22), (0, 23)], 18, (60, -30, 27), mat="Steel", ang=45)       # kettle on a stone
    k.sweep(curve([(60, -40, 42), (60, -36, 52), (60, -24, 52), (60, -20, 42)], 10), 1.1, 6, mat="Rust")
    k.sweep([(66, -20, 34), (74, -12, 41)], [2.4, 1.4], 7, mat="Steel")
    k.grow = lambda p: 0.8 * smooth01((58 - math.hypot(p.x, p.y)) / 14)


def SM_Moor_Seat(k):
    """Half a cask with a cushion of old sail."""
    cask(k, T(0, 0, 0), 29, 40, 14, (0.18, 0.82), bung=False)
    k.ball((52, 52, 15), (0, 0, 39.5), 22, 9, mat="Cloth", bump=lambda d: 1 + 0.03 * math.cos(6 * math.atan2(d.y, d.x)))
    k.torus(25.4, 1.0, (0, 0, 39.5), seg=26, sides=5, mat="Linen")
    k.ball(4, (0, 0, 45.4), 8, 5, mat="Brass")
    for i in range(6):
        k.sweep([polar(3, 60 * i, 46.6), polar(14, 60 * i, 46.2), polar(24, 60 * i, 42)], 0.6, 5, mat="Linen")
    k.grow = damp_foot(24, 0.6)


def SM_Moor_Gramophone(k):
    """A clockwork music box with a flower of brass for a throat, on a small cupboard."""
    k.box((52, 62, 5), (-4, 0, 2.5), c=1.4, mat="Wood", sh=0.85)
    k.box((46, 56, 42), (-4, 0, 25), c=2.0, mat="Wood")
    for s in (-1, 1):
        k.box((3, 23, 32), (19.6, s * 13, 25), c=1, mat="Wood", sh=0.9)
        k.ball(3, (22, s * 3, 27), 8, 6, mat="Brass")
    k.box((54, 64, 4), (-4, 0, 47.5), c=1.4, mat="Wood")
    k.box((42, 44, 13), (-2, 0, 56), c=2, mat="Wood", sh=0.92)
    k.box((44, 46, 2.4), (-2, 0, 50.6), c=0.6, mat="Brass")
    k.lathe([(19, 62.6), (19.4, 63.4), (19, 64.4), (0, 64.6)], 32, (0, 0, 0), mat="Slate", sh=0.5)
    for r in (17, 13, 9):
        k.torus(r, 0.35, (0, 0, 64.6), seg=30, sides=4, mat="Slate", sh=0.9)
    k.lathe([(5, 64.4), (5, 65.2), (1, 65.6), (1, 67), (0, 67)], 14, mat="Brass")
    k.sweep(curve([(0, 24, 58), (0, 34, 58), (0, 36, 50), (0, 41, 50)], 10), 1.4, 7, mat="Brass")         # crank
    k.ball(5, (0, 42, 50), 8, 6, mat="Wood")
    neck = curve([(4, -5, 67), (-10, -9, 70), (-22, -6, 76), (-26, 0, 88), (-18, 0, 99), (-6, 0, 103)], 22)
    k.sweep(neck, [1.8, 2.0, 2.6, 3.4, 4.4, 5.4], 10, mat="Brass")
    m = T(-6, 0, 103) @ aim((1, 0, 0.12))
    n = 9

    def flare(u, v):
        a = u * math.tau
        r = 5.4 + 30 * v ** 2.1 + 3.6 * v ** 3 * abs(math.sin(a * n / 2)) ** 0.7
        return (r * math.cos(a), r * math.sin(a), 46 * v - 6 * v ** 5 + 2.4 * v ** 4 * math.cos(a * n))
    k.sheet(flare, 54, 12, t=0.9, wrap=True, mat="Brass", M=m, sh=lambda p: 0.72 + 0.28 * smooth01((p.x - 6) / 30))
    k.box((5, 14, 1), (26, 0, 1), c=0.2, mat="Wood")
    k.grow = damp_foot(20, 0.4)


def SM_Moor_Boat(k):
    """A clinker boat with a lamp on its bow, oars shipped and a net in the stern."""
    def shape(t):
        """Half width, sheer height and keel height at t from -1 (stern) to 1 (bow)."""
        w = 86 * (max(0.0, 1 - max(0.0, t) ** 2.6) ** 0.8 if t > 0 else 1 - 0.36 * abs(t) ** 2.4)
        return w, 74 + 34 * max(0, t) ** 2.4 + 12 * max(0, -t) ** 2, 4 + 26 * max(0, t) ** 5
    strakes = 6
    for side in (-1, 1):
        for s in range(strakes):
            def plank(u, v, s=s, side=side):
                t = lerp(-0.96, 0.985, v)
                w, top, keel = shape(t)
                a0, a1 = s / strakes, (s + 1.10) / strakes
                f = lerp(a0, min(1.0, a1), u)
                q = f * math.pi / 2
                y = w * math.sin(q) ** 0.8 * (1 - 0.02 * (1 - u))
                z = keel + (top - keel) * (1 - math.cos(q)) ** 1.05
                out = 1.8 * (1 - u)
                return (t * 222 + 6 * max(0, t) ** 3 * f, side * (y + out), z)
            k.sheet(plank, 2, 26, t=2.4, mat="Wood", sh=k.rng.uniform(0.78, 1.0), ang=30)
        gun = [(lerp(-0.96, 0.985, i / 24) * 222 + 6 * max(0, lerp(-0.96, 0.985, i / 24)) ** 3, side * (shape(lerp(-0.96, 0.985, i / 24))[0] + 1), shape(lerp(-0.96, 0.985, i / 24))[1] + 1.5) for i in range(25)]
        k.sweep(gun, 1.0, section=[(-3.4, -4), (3.4, -4), (3.4, 3.4), (-3.4, 3.4)], mat="Wood", sh=1.0)
        for x in (-30, 70):                                   # rowlocks
            w = shape(x / 222)
            k.lathe([(3, 0), (3, 5), (0, 6)], 8, (x, side * (w[0] + 1), w[1] + 4), mat="Rust")
            for d in (-4, 4):
                k.sweep([(x, side * (w[0] + 1), w[1] + 8), (x + d, side * (w[0] + 1), w[1] + 11), (x + d, side * (w[0] + 1), w[1] + 17)], 1.1, 6, mat="Rust")
        oar = [(-150, side * 40, 66), (120, side * 48, 82)]
        k.sweep(oar, 2.6, 8, mat="Wood")
        k.sweep([oar[0], (-196, side * 38.6, 63.3)], [3, 9], 8, flat=0.22, up=(0, 1, 0), mat="Wood", sh=0.95)
    k.sweep(curve([(-214, 0, 6), (-60, 0, 0), (120, 0, 3), (196, 0, 20), (222, 0, 66), (228, 0, 118)], 26), 1.0, section=[(-5, -4), (5, -4), (5, 5), (-5, 5)], mat="Wood", up=(0, 1, 0))
    w, top, keel = shape(-0.96)                               # transom
    pts = [(-w * 0.96, top + 3), (-w * 0.9, top * 0.62), (-w * 0.55, keel + 8), (0, keel), (w * 0.55, keel + 8), (w * 0.9, top * 0.62), (w * 0.96, top + 3), (0, top + 9)]
    k.plate([(p[0], p[1]) for p in pts], 5, M=T(-212, 0, 0) @ RZ(90) @ RX(90), c=0.8, mat="Wood", sh=0.92)
    for x in (-120, -10, 90):                                 # seats and ribs
        w, top, keel = shape(x / 222)
        k.box((25, w * 1.86, 4.4), (x, 0, 50), c=1, mat="Wood", sh=k.rng.uniform(0.85, 1.0))
    for x in (-170, -90, -50, 30, 60, 130):
        w, top, keel = shape(x / 222)
        k.sweep([(x, s2 * (w * math.sin(abs(q) * math.pi / 2) ** 0.8 - 2.5), keel + (top - keel) * (1 - math.cos(abs(q) * math.pi / 2)) ** 1.05 + 2) for q in (-1, -0.8, -0.55, -0.3, 0.0, 0.3, 0.55, 0.8, 1) for s2 in ((1 if q > 0 else -1),)],
                2.6, 6, mat="Wood", sh=0.75)
    k.box((330, 44, 3), (-10, 0, 14), c=0.8, mat="Wood", sh=0.7)
    lump(k, (72, 80, 34), (-166, 0, 52), 3, bumps=0.2, mat="Linen", seg=20, rows=10)
    for i in range(6):
        k.ball(10, (-166 + 26 * math.cos(i), 28 * math.sin(i * 1.7), 66), 10, 7, mat="Amber" if i % 3 == 0 else "Cloth", sh=0.6)
    k.sweep(curve([(204, 0, 104), (196, 0, 120), (178, 0, 124)], 7), 1.8, 7, mat="Rust")
    hung_lamp(k, (176, 0, 104), 8, 19)
    for i in range(3):
        k.torus(15 - 1.5 * i, 2.4, (140, 14, 24 + 4.2 * i), seg=18, sides=6, mat="Linen")
    k.grow = lambda p: 0.9 * (1 - smooth01(p.z / 40)) + 0.3 * smooth01(1.5 * wob(p, 40, 2))


def SM_Moor_LampString(k):
    """Five small lamps on a slack rope, no two alike."""
    line = lambda y: -4 - 42 * (1 - (y / 200) ** 2)
    k.sweep([(0, -200 + 400 * i / 24, line(-200 + 400 * i / 24)) for i in range(25)], 1.5, 7, mat="Linen", sh=0.8)
    for s in (-1, 1):
        k.torus(3.4, 1.1, M=T(0, s * 196.4, -3.6) @ RY(90), seg=12, sides=5, mat="Rust")
    for i, y in enumerate((-150, -78, 0, 74, 148)):
        z = line(y)
        k.torus(2.2, 0.8, M=T(0, y, z), seg=10, sides=5, mat="Brass")
        if i % 2 == 0:
            r, h = (8.4, 21) if i == 2 else (7.0, 18)
            lamp_core(k, (0, y, z - 8 - h), r, h, 12)
            k.lathe([(r * 0.9, 0), (r, 1.5), (r * 0.4, 5), (1.4, 7), (0, 8)], 12, (0, y, z - 10), mat="Brass")
            k.lathe([(r * 0.62, 0), (r * 0.66, 1.4), (0, 1.6)], 12, (0, y, z - 9.6 - h), mat="Brass")
            for j in range(4):
                k.sweep(curve([Vector((0, y, 0)) + Vector(polar(r * 0.9, 90 * j, z - 9)), Vector((0, y, 0)) + Vector(polar(r * 1.12, 90 * j, z - 9 - h * 0.6)), Vector((0, y, 0)) + Vector(polar(r * 0.6, 90 * j, z - 8 - h))], 6), 0.5, 5, mat="Brass")
        else:
            prof = [(8.4 * (0.35 + 0.65 * math.sin(math.pi * (0.08 + 0.84 * j / 8)) ** 0.8) * (1.02 if j % 2 else 0.97), -4 - 19 * j / 8) for j in range(9)]
            k.lathe(prof, 14, (0, y, z), mat="Amber", ang=80, sh=0.62)
            for f in (0, 8):
                k.lathe([(prof[f][0] * 1.06, -0.9), (prof[f][0] * 1.1, 0), (prof[f][0], 0.9), (0, 1)], 12, (0, y, z + prof[f][1]), mat="Paper")
    for y in (-112, 36, 110):                                 # scraps of signal cloth
        k.sheet(lambda u, v, y=y: (2.0 * math.sin(u * 4 + v * 3), y + (u - 0.5) * 17 * (1 - v * 0.85), line(y) - 1 - 17 * v), 3, 4, t=0.5, mat="Cloth")


def SM_Moor_Nets(k):
    """A heap of net with floats of cork and glass, half in a basket."""
    rng = k.rng

    def heap(x, y):
        a = 1 - min(1.0, math.hypot((x + 10) / 96, (y - 6) / 92))
        return 41 * smooth01(a * 1.5) * (1 + 0.25 * wob((x, y, 0), 30, 1)) + 1.4
    k.sheet(lambda u, v: (-10 + 86 * (1 - v) * math.cos(u * math.tau), 6 + 82 * (1 - v) * math.sin(u * math.tau),
                          heap(-10 + 86 * (1 - v) * math.cos(u * math.tau), 6 + 82 * (1 - v) * math.sin(u * math.tau)) - 1.0), 40, 13, t=1, wrap=True, mat="Linen", ang=80,
            sh=lambda p: 0.42 + 0.22 * wob(p, 9, 3))
    for f in range(26):                                       # cords of the net drawn over the heap
        d = 1 if f % 2 else -1
        q = -92 + 184 * (f // 2) / 12
        pts = []
        for i in range(17):
            t = lerp(-98, 98, i / 16)
            x, y = (t + 0, d * t * 0.8 + q)
            x, y = -10 + x * 0.98, 6 + y * 0.72 + 6 * math.sin(t * 0.07 + f)
            r = math.hypot(x, y)
            if r > 97:
                x, y = x * 97 / r, y * 97 / r
            pts.append((x, y, heap(x, y) + 1.2))
        k.sweep(pts, 1.25, 5, mat="Linen", sh=rng.uniform(0.85, 1.05))
    for i in range(13):
        a, q = 137.5 * i, 78 * math.sqrt((i + 1) / 14)
        x, y = -10 + q * math.cos(math.radians(a)), 6 + q * math.sin(math.radians(a))
        s = rng.uniform(13, 19)
        if i % 4 == 0:
            k.ball(s * 1.25, (x, y, heap(x, y) + s * 0.4), 14, 10, mat="Teal" if i % 8 else "Amber", sh=0.55)
            k.torus(s * 0.63, 0.9, M=T(x, y, heap(x, y) + s * 0.4) @ RX(70) @ RY(i * 20), seg=16, sides=5, mat="Linen")
        else:
            k.lathe([(s * 0.24, -s * 0.3), (s * 0.55, -s * 0.3), (s * 0.62, 0), (s * 0.55, s * 0.3), (s * 0.24, s * 0.3)], 14, M=T(x, y, heap(x, y) + s * 0.2) @ RX(rng.uniform(-50, 50)) @ RY(rng.uniform(-30, 30)), closed=True, mat="Wood" if i % 3 else "Cloth", ang=40)
    m = T(62, -58, 0)
    for i in range(12):                                       # basket
        k.torus(25 + 0.5 * i, 2.1, M=m @ T(0, 0, 2 + 3.6 * i) @ RX(k.rng.uniform(-1.5, 1.5)), seg=20, sides=5, mat="Wood", sh=0.9 if i % 2 else 0.72)
    for i in range(10):
        p, q = polar(25, 36 * i, 0), polar(31, 36 * i, 46)
        k.sweep([m @ Vector(p), m @ Vector(q)], 1.6, 5, mat="Wood")
    k.lathe([(23, 2), (0, 2)], 16, M=m, mat="Wood", sh=0.4)
    for i in range(5):
        a = 72 * i
        k.ball((22, 9, 7), m @ Vector(polar(9, a, 40 + 3 * (i % 2))), 12, 7, mat="Steel", sh=0.9, M=None)
    rope(k, [(70, 60, 2), (92, 40, 2.4), (96, 0, 2), (86, 10, 3), (60, 30, 4)], 2.2, 18)
    k.grow = lambda p: 0.4 * smooth01(1.5 * wob(p, 26, 3))


def SM_Moor_Barrels(k):
    """Stores: two casks standing, one lying, a crate with a lamp on it."""
    cask(k, T(-40, -38, 0) @ RZ(20), 36, 96, 16)
    cask(k, T(38, -44, 0) @ RZ(70), 33, 86, 16, sh=0.88)
    cask(k, T(46, 12, 26) @ RZ(-62) @ RX(90) @ RZ(35), 26, 64, 14)
    m = T(-34, 44, 0) @ RZ(-9)
    k.box((58, 58, 50), M=m @ T(0, 0, 27), c=0.6, mat="Wood", sh=0.6)
    for a in range(4):
        r = m @ RZ(90 * a)
        for i in range(3):
            k.box((3.4, 57, 15.6), M=r @ T(30, 0, 10.5 + 16.8 * i), c=0.8, mat="Wood", sh=k.rng.uniform(0.78, 1.0))
        k.box((7, 7, 53), M=r @ T(29, 29, 27), c=1, mat="Wood", sh=0.95)
    for i in range(4):
        k.box((62, 14.6, 4), M=m @ T(0, -23 + 15.4 * i, 54.4), c=0.9, mat="Wood", sh=k.rng.uniform(0.8, 1.0))
    hung_lamp(k, (-40, 50, 76), 11, 27)
    k.lathe([(10, 0), (11, 1), (11, 3), (0, 3)], 14, (-40, 50, 56.4), mat="Brass")
    z = 96
    for i in range(3):
        k.torus(19 - 1.6 * i, 3.1, (-40, -38, z - 1 + 5 * i), seg=20, sides=6, mat="Linen", sh=0.95)
    lump(k, (44, 38, 34), (36, -46, 99), 5, bumps=0.1, mat="Linen")
    k.torus(6, 2, (36, -46, 116), seg=12, sides=6, mat="Leather")
    k.grow = damp_foot(44, 0.8)


def SM_Moor_Water(k):
    """Dark water, one piece."""
    k.ground(lambda x, y: -1 + (0.9 * wob((x, y, 0), 420, 1) + 0.6 * wob((x, y, 5), 170, 2)) * smooth01((2000 - max(abs(x), abs(y))) / 200), 40, size=(4000, 4000), mat="Water")
    k.v[0].z = 0.0
    k.v[-1].z = -2.0


def SM_CritterCat(k):
    """A harbour cat on its way somewhere: long back, low head, tail up."""
    body = curve([(-11, 0, 17), (-5, 0, 18.6), (3, 0, 18.2), (9, 0, 18), (13, 0, 20)], 14)
    k.sweep(body, [3.8, 5.2, 4.9, 5.0, 3.6], 14, mat="Fur", ang=80, flat=0.95, tip=True)
    k.ball((10, 10.8, 11), (-7.6, 0, 16.8), 14, 10, mat="Fur")
    k.ball((9, 10.4, 10), (8.6, 0, 16.8), 14, 10, mat="Fur")
    k.ball((10, 9.6, 8.6), (17, 0, 22.8), 16, 11, mat="Fur", bump=lambda d: 1 + 0.12 * max(0, d.x) * (1 - abs(d.z)))
    k.ball((4.4, 4.4, 3.2), (21.4, 0, 21.2), 10, 7, mat="Linen", sh=0.9)
    k.ball(1.0, (23.4, 0, 22), 6, 5, mat="Coral", sh=0.8)
    for s in (-1, 1):
        k.hull([(17.4, s * 1.4, 25.6), (15.4, s * 4.4, 24.8), (18.2, s * 4.2, 25.0), (16.4, s * 3.8, 30)], mat="Fur", ang=40)
        k.ball(1.5, (20.3, s * 2.4, 23.8), 8, 6, mat="Amber", sh=0.8)
        for x, swing, back in ((10, 2.2 * s, 0), (-9, -2.6 * s, 1)):
            hip = Vector((x * 0.9, s * 2.6, 17.6))
            knee = hip + Vector((swing * 0.4 + (1.8 if back else -0.4), 0, -7.4))
            foot = Vector((x + swing * 1.7, s * 3.4, 1.0))
            k.sweep(curve([hip, knee, foot], 8), [3.4, 2.0, 1.4], 8, mat="Fur", ang=80)
            k.ball((4.4, 3, 2.2), foot + Vector((0.9, 0, 0.1)), 9, 6, mat="Linen", sh=0.9)
    k.sweep(curve([(-11, 0, 18), (-17, 0, 19), (-21, 0.6, 24), (-20, 1, 29), (-22, 1, 30)], 16), [1.7, 1.5, 1.4, 1.2, 0.6], 8, mat="Fur", ang=80, tip=True)
    k.lathe([(4.0, -0.7), (4.4, 0), (4.0, 0.7)], 14, M=aim((0.7, 0, 0.7), (13.4, 0, 20.2)), mat="Cloth")
    k.ball(1.7, (15.8, 0, 16.6), 8, 6, mat="Brass")


def SM_CritterGull(k):
    """A gull on spread wings, seen mostly from above."""
    k.sweep([(-13, 0, -1), (-8, 0, 0), (0, 0, 0.6), (8, 0, 1), (12, 0, 2)], [1.6, 3.6, 4.6, 3.6, 2.2], 12, mat="Linen", ang=80, tip=True)
    k.ball((8, 6.4, 6.4), (13.4, 0, 3), 12, 9, mat="Linen")
    k.lathe([(1.5, 0), (1.1, 3.4), (0, 5.4)], 7, M=T(16.6, 0, 2.6) @ RY(98), mat="Amber", sh=0.7)
    for s in (-1, 1):
        k.ball(1.2, (15.2, s * 2.5, 4.2), 6, 5, mat="Slate", sh=0.3)

        def wing(u, v, s=s):
            y = 2 + 28 * v
            sweep = 5 * math.sin(v * math.pi * 0.75) - 9 * v ** 2
            chord = 11.5 * (1 - 0.72 * v ** 1.7)
            return (3.5 + sweep - chord * u, s * y, 1 + 8 * math.sin(v * math.pi * 0.62) - 3.5 * v * v - 1.0 * math.sin(u * math.pi) * -1)
        k.sheet(wing, 4, 12, t=0.8, mat="Linen", sh=lambda p: 0.62 if abs(p.y) < 21 else 0.9)
        k.sheet(lambda u, v, s=s: Vector(wing(u, 0.80 + 0.2 * v)) + Vector((-0.3, s * 0.2, 0.35)), 4, 4, t=0.7, mat="Slate", sh=0.35)
        k.sweep([(-6, s * 1.6, -3), (-13, s * 1.8, -3.4)], [0.6, 0.4], 5, mat="Amber", sh=0.6)
    k.sheet(lambda u, v: (-10 - 9 * v, (u - 0.5) * lerp(4, 13, v), 0.2 + 0.6 * math.cos((u - 0.5) * 3)), 6, 3, t=0.6, mat="Linen")
    k.v = [Vector(p) for p in k.v]


# ---------------------------------------------------------------- Things to use in rooms

def bolts(k, m, r, count, size=2.2, h=3.0, mat="Steel", turn=0.0):
    for i in range(count):
        k.tube(size, h, M=m @ RZ(360 * i / count + turn) @ T(r, 0, -h * 0.2), seg=6, mat=mat)


def SM_Lever(k):
    """A brass gear case on a slate foot. The arm hinges at 78; a hub for a wheel looks to +X at 96."""
    drum(k, 50, 9, 0, 12, r=2, mat="Slate")
    k.lathe([(17, 12), (18, 14), (12, 20), (9.5, 26), (9.5, 52), (13, 58)], 20, ang=40)
    k.lathe([(9.8, 34), (11.4, 35), (11.4, 39), (9.8, 40)], 20, mat="Steel")
    for s in (-1, 1):                                         # two cheeks with the slot for the arm between them
        out = [(-20, 56), (20, 56), (22, 64), (22, 92), (17, 108), (8, 116), (-8, 116), (-17, 108), (-22, 92), (-22, 64)]
        k.plate(out, 6, M=T(0, s * 13, 0) @ RX(90), c=1.6, ang=30)
        k.lathe([(9, 0), (9, 3), (5, 5), (0, 5)], 16, M=T(0, s * 16, 78) @ RX(-90 * s), mat="Steel")
        for i in range(6):
            a = 60 * i + 30
            k.rivet((15.5 * math.cos(math.radians(a)), s * 16, 83 + 17 * math.sin(math.radians(a))), (0, s, 0), 1.6, mat="Steel", seg=6)
        k.plate(arc_band(24, 28, 15, 165, 18), 3, M=T(0, s * 13, 78) @ RX(90), c=0.6, mat="Rust")          # quadrant the arm runs along
    k.box((40, 22, 10), (0, 0, 60), c=1.4, sh=0.8)
    k.lathe([(10, 0), (10, 9), (7, 11), (0, 11)], 18, M=T(14, 0, 96) @ RY(90), mat="Steel")
    k.box((3, 22, 12), (21, 0, 72), c=0.8)
    k.ball((5, 5, 5), (0, 0, 117.4), 10, 7, mat="Amber", sh=0.8)
    k.box((50, 50, 3), (0, 0, 1.5), c=0.8, mat="Slate", sh=0.7)
    k.grow = damp_foot(36, 0.7)


def SM_LeverArm(k):
    k.lathe([(6, -5), (7.6, -4), (7.6, 4), (6, 5)], 16, M=T(0, 0, 6) @ RX(90), mat="Steel")
    k.sweep([(0, 0, 8), (0, 0, 32), (0, 0, 62)], [3.8, 2.8, 2.6], 12)
    k.lathe([(3.4, 50), (4.4, 51), (4.4, 54), (3.4, 55)], 12, mat="Steel")
    k.ball(15.6, (0, 0, 71), 16, 11, mat="Cloth", sh=1.0)
    k.lathe([(3.4, 60), (5.4, 62), (3.6, 65)], 12)


def SM_ValveWheel(k):
    m = RY(90)
    n = 48

    def rim(u, v):
        a, b = u * math.tau, v * math.tau
        r = 39.5 + 1.8 * abs(math.sin(a * 6)) ** 0.5
        return m @ Vector(((r + 4.4 * math.cos(b)) * math.cos(a), (r + 4.4 * math.cos(b)) * math.sin(a), 4.4 * math.sin(b) + 2))
    k.sheet(rim, n, 9, t=0.4, wrap=True, ang=70, wear=lambda p: 0.8 * smooth01((math.hypot(p.y, p.z) - 41) / 3))
    for i in range(5):
        k.sweep([polar(6, 72 * i, -2), polar(22, 72 * i, 4), polar(38, 72 * i, 2)], [4.2, 2.8, 3.4], 9, M=m, flat=0.7)
    k.lathe([(9, -10), (10, -8), (10, 5), (7, 8), (0, 8.4)], 18, M=m, ang=36)
    k.lathe([(5, 0), (5, 2.4)], 6, M=m @ T(0, 0, 7.4), mat="Steel", ang=20)
    k.ball(7, m @ Vector((40, 0, 6)), 10, 7, mat="Brass")


def SM_OilBarrel(k):
    """Lamp oil. The orange band and the flame plate say what it does."""
    prof = [(34, 0), (36, 1.5), (36, 5), (34.6, 7)]
    for z in (36, 72):
        prof += [(34.6, z - 4), (37.2, z - 2), (37.2, z + 2), (34.6, z + 4)]
    prof += [(34.6, 99), (36, 101), (36, 105), (34, 106), (32, 104), (32, 101), (0, 101)]
    k.lathe(prof, 32, ang=34, lobe=lambda a, t: 1 - 0.035 * math.exp(-((a - 2.2) ** 2 + (t * 6 - 2.6) ** 2) * 2))
    k.lathe([(34.9, 42), (35.6, 43), (35.6, 65), (34.9, 66)], 32, mat="Coral", ang=30, sh=1.25)
    for i in range(12):                                       # slanted bars on the band
        k.box((1.0, 5.5, 24), M=RZ(30 * i) @ T(35.6, 0, 54) @ RX(28), c=0, mat="Amber", sh=0.55)
    k.lathe([(7, 100), (7.6, 101), (7.6, 107), (5, 109), (0, 109.6)], 14, (16, 10, 0), mat="Brass")
    k.lathe([(4, 100), (4, 106), (0, 106)], 10, (-18, -8, 0), mat="Brass")
    m = RZ(0) @ T(36, 0, 22) @ RY(90)
    k.lathe([(4.4, 0), (4.4, 6), (6, 7), (6, 9), (0, 9)], 12, M=m, mat="Brass")
    k.sweep([(41, 0, 22), (41, 0, 14)], 2.2, 8, mat="Brass")
    k.box((2, 12, 3), (41, 0, 28), c=0.6, mat="Brass")
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 40)) + 0.6 * smooth01(1.6 * wob(p, 22, 3))


def SM_RollBarrel(k):
    """A great tun with iron hoops and studs, made to roll."""
    cask(k, T(0, 0, -65), 48, 130, 18, (0.07, 0.24, 0.42, 0.58, 0.76, 0.93), bung=False)
    for z in (-34, 34):
        r = 48 * 0.965
        for i in range(12):
            p = polar(r * 1.02, 30 * i, z)
            k.lathe([(4.6, 0), (3, 3.6), (0, 4.6)], 8, M=aim((p[0], p[1], 0), p), mat="Rust")
    for s in (-1, 1):                                         # cross battens in both heads
        k.box((74, 13, 4), (0, 0, s * 61.4), c=1, mat="Wood", sh=0.95)
        for x in (-26, 26):
            k.ball(4.6, (x, 0, s * 63.2), 8, 5, mat="Rust")


def SM_Chandelier(k):
    """Two rings of brass on chains, the lower one set with twelve lamps."""
    k.lathe([(9, -2), (9, 0), (0, 0)], 16, mat="Rust")
    k.torus(5, 1.8, M=T(0, 0, -6) @ RX(90), seg=14, sides=6, mat="Steel")
    k.lathe([(4, -12), (7, -14), (9, -20), (6, -27), (3, -32), (3, -96), (8, -102), (11, -112), (7, -122), (3, -128), (0, -138)], 20, ang=50)
    for r, z, w, h in ((103, -104, 7, 9), (56, -58, 6, 8)):
        k.lathe([(r - w / 2, z - h / 2), (r + w * 0.3, z - h / 2), (r + w / 2, z - h * 0.2), (r + w / 2, z + h * 0.2), (r + w * 0.3, z + h / 2), (r - w / 2, z + h / 2)], 56, closed=True, ang=36)
        k.torus(r + w / 2, 1.1, (0, 0, z), seg=56, sides=5, mat="Rust")
    k.ticks(106.6, 72, (1.6, 1.0, 4), -104, long_every=6, mat="Slate", sh=0.4)
    for i in range(6):
        a = 60 * i
        k.sweep(curve([polar(4, a, -100), polar(34, a, -118), polar(72, a, -116), polar(101, a, -105)], 12), 2.2, 7)
        k.sweep(curve([polar(3, a + 30, -44), polar(24, a + 30, -66), polar(54, a + 30, -59)], 9), 1.8, 7)
        for b, r0, z0, r1, z1 in ((a, 6, -22, 55, -54), (a + 30, 57, -55, 102, -99)):
            p, q = Vector(polar(r0, b, z0)), Vector(polar(r1, b if r0 < 20 else b, z1))
            for j in range(6):
                u, v = p.lerp(q, j / 6), p.lerp(q, (j + 1) / 6)
                k.torus((v - u).length * 0.6, 0.9, M=aim(v - u, (u + v) / 2) @ RZ(90 * (j % 2)) @ RX(90) @ SC(0.55, 1, 1), seg=8, sides=4, mat="Steel")
    for i in range(12):
        x, y, _ = polar(103, 30 * i + 15)
        k.lathe([(4, -100), (9, -97), (9.6, -94), (7, -94), (0, -95)], 12, (x, y, 0))
        k.lathe([(4.2, 0), (6.6, 5), (6, 13), (2.6, 21), (0, 25)], 9, (x, y, -95), mat="Amber", ang=80, sh=0.95)
        k.lathe([(3.4, 0), (3.8, -4), (2, -9), (0, -15)], 9, (x, y, -108), mat="Glass", ang=60)
    for i in range(6):
        x, y, _ = polar(56, 60 * i)
        k.lathe([(4, -54), (7.4, -51), (0, -51)], 10, (x, y, 0))
        k.lathe([(3.4, 0), (5.2, 4), (4.6, 11), (0, 20)], 8, (x, y, -51), mat="Amber", ang=80, sh=0.95)
    for i in range(18):                                       # glass drops under the ring
        x, y, _ = polar(101, 20 * i)
        k.lathe([(0, -128 - 6 * (i % 3)), (3, -122 - 6 * (i % 3)), (1.6, -114), (0, -109)], 6, (x, y, 0), mat="Glass", ang=30)
    k.ball(9, (0, 0, -144), 12, 8, mat="Glass")
    k.lathe([(0, -160), (2.4, -153), (0, -148)], 6, mat="Glass", ang=30)


def SM_ChoirBell(k):
    """A bell in a wooden yoke, with a rope to pull."""
    for s in (-1, 1):
        beam(k, (-46, s * 55, 0), (-8, s * 55, 226), 11, 11)
        beam(k, (46, s * 55, 0), (8, s * 55, 226), 11, 11)
        k.box((128, 15, 11), (0, s * 55, 5.5), c=1.8, mat="Wood", sh=0.85)
        k.box((54, 7, 9), (0, s * 55, 104), c=1.2, mat="Wood", sh=0.9)
        k.box((34, 15, 20), (0, s * 55, 226), c=2, mat="Rust")
        bolts(k, T(0, s * 63, 226) @ RX(-90 * s), 9, 4, 2)
    k.box((12, 104, 11), (0, 0, 6), c=1.6, mat="Wood", sh=0.8)
    k.box((19, 130, 17), (0, 0, 238), c=2.6, mat="Wood")
    k.lathe([(11, 246), (12, 249), (6, 255), (3, 260), (0, 260)], 14, mat="Brass")
    for y in (-14, 14):
        k.box((22, 5, 20), (0, y, 238), c=1, mat="Rust")
    prof = [(41, 112), (43, 114), (42, 120), (35, 134), (29.5, 156), (27, 178), (24.5, 196), (17, 207), (8, 211), (0, 212)]
    k.lathe([(37, 113), (30, 134), (24, 170), (0, 190)][::-1], 36, sh=0.35, ang=80)
    k.lathe([(37, 113)] + prof, 40, ang=50, wear=lambda p: 0.7 * smooth01((120 - p.z) / 8))
    for z, r in ((126, 38.6), (131, 36.6), (194, 25.4)):
        k.torus(r, 1.1, (0, 0, z), seg=40, sides=5)
    for i in range(12):                                       # a frieze of small tides round its waist
        k.sweep([polar(29.2, 30 * i + d, 160 + 5 * math.sin(d / 30 * math.tau)) for d in (0, 5, 10, 15, 20, 25, 30)], 1.0, 5, mat="Rust")
    k.torus(8, 3, M=T(0, 0, 216) @ RX(90), seg=16, sides=7, mat="Rust")
    k.sweep([(0, 0, 190), (0, 0, 112)], [1.8, 2.4], 8, mat="Rust")
    k.ball((15, 15, 17), (0, 0, 107), 14, 10, mat="Rust")
    rope(k, [(0, 0, 100), (12, 0, 84), (18, 0, 58), (19, 0, 34)], 1.9, 14)
    k.ball((8, 8, 11), (19, 0, 30), 10, 8, mat="Cloth")
    k.lathe([(4, 0), (5.5, 2), (2, 12)], 9, (19, 0, 17), mat="Linen")
    k.grow = damp_foot(50, 0.7)


def SM_SmugglerCart(k):
    """A two-wheeled cart under a sheet; what shines through the gap is why it is worth walking beside."""
    for s in (-1, 1):
        beam(k, (-88, s * 34, 46), (108, s * 26, 52), 8, 10)
        m = T(-14, s * 60, 45) @ RX(90)
        k.lathe([(38, -4), (44, -4), (45, -3), (45, 3), (44, 4), (38, 4)], 40, M=m, closed=True, mat="Wood", ang=30)
        k.lathe([(44.6, -4.4), (46, -4), (46, 4), (44.6, 4.4)], 40, M=m, closed=True, mat="Rust")
        for i in range(10):
            k.sweep([polar(8, 36 * i), polar(39, 36 * i)], [3.2, 2.2], 7, M=m, mat="Wood", sh=k.rng.uniform(0.8, 1.0))
        k.lathe([(9, -7), (10, -5), (10, 5), (7, 9), (0, 10)], 16, M=m, mat="Brass")
        k.lathe([(9, -7), (10, -5), (10, 5), (7, 9), (0, 10)], 16, M=m @ RX(180), mat="Brass") if s > 0 else None
        k.box((130, 5, 26), (-18, s * 41, 66), c=1.1, sh=0.9)
        for x in (-78, -18, 42):
            k.box((6, 8, 38), (x, s * 42, 66), c=1, mat="Rust")
        k.sweep([(108, s * 26, 52), (110, s * 26, 58)], 4.4, 8, mat="Leather")
        beam(k, (62, s * 28, 48), (70, s * 28, 2), 6, 6)
    k.tube(5, 116, M=T(-14, 58, 45) @ RX(90), seg=10, mat="Rust")
    for i in range(6):
        k.box((21.6, 78, 5), (-74 + 22 * i, 0, 54), c=1, mat="Wood", sh=k.rng.uniform(0.76, 1.0))
    for x in (-84, 46):
        k.box((5, 80, 24), (x, 0, 66), c=1, mat="Wood", sh=0.9)
    k.box((52, 56, 42), M=T(-50, -4, 78) @ RZ(5), c=1.6, mat="Wood")
    k.box((44, 46, 30), M=T(8, 8, 72) @ RZ(-9), c=1.6, mat="Wood", sh=0.9)
    for i in range(9):
        k.ball(k.rng.uniform(8, 13), (8 + k.rng.uniform(-15, 15), 8 + k.rng.uniform(-15, 15), 88 + k.rng.uniform(0, 4)), 9, 7, mat=("Amber", "Teal", "Brass")[i % 3], sh=0.7)

    def cover(u, v):
        x, y = lerp(-90, 18, u), lerp(-54, 54, v)
        side = smooth01((abs(y) - 27) / 18)
        end = smooth01((-68 - x) / 18)
        z = 116 + 12 * wob((x, y, 0), 34, 2) + 7 * math.exp(-((x + 50) / 22) ** 2) - 40 * max(side, end) - 14 * smooth01((x + 14) / 28)
        return (x, y + 3 * math.sin(x * 0.18) * side, z)
    k.sheet(cover, 20, 18, t=1.2, mat="Cloth")
    for x in (-66, -30):
        rope(k, [(x, -56, 68), (x + 2, -36, 112), (x, 0, 122), (x + 2, 36, 112), (x, 56, 68)], 1.7, 16)
    beam(k, (46, 30, 58), (46, 30, 142), 4.5, 4.5)
    k.sweep(curve([(46, 30, 140), (56, 30, 147), (64, 30, 142)], 6), 1.5, 6, mat="Rust")
    hung_lamp(k, (64, 30, 122), 8, 19)
    k.grow = damp_foot(50, 0.6)


def SM_TallMirror(k):
    """A dressing mirror taller than a man, in a frame with a crest of waves. The glass is first, so that light finds it."""
    k.box((3, 128, 214), (3.4, 0, 138), c=1.2, mat="Glass", sh=0.9)
    k.box((7, 148, 236), (-3, 0, 137), c=1.2, mat="Wood", sh=0.55)
    for s in (-1, 1):
        k.lathe([(8, 0), (9, 4), (6, 14), (8, 22), (6.4, 30), (6.4, 238), (8.4, 246), (6, 252), (9, 262), (5, 270), (0, 276)], 14, (0, s * 74, 0), mat="Wood", ang=50)
        for z in (40, 118, 196):
            k.lathe([(7, -4), (8.6, -3), (8.6, 3), (7, 4)], 14, (0, s * 74, z), mat="Brass")
        k.box((30, 14, 9), (0, s * 74, 4.5), c=2.4, mat="Wood", sh=0.9)
        beam(k, (-12, s * 74, 6), (-3, s * 74, 60), 5, 6)
        k.box((5, 9, 216), (6, s * 65, 138), c=1.4, mat="Brass", sh=0.95)
    k.box((12, 148, 15), (0, 0, 24), c=2, mat="Wood")
    k.box((5, 138, 8), (6, 0, 32), c=1.4, mat="Brass")
    k.box((12, 148, 13), (0, 0, 251), c=2, mat="Wood")
    k.box((5, 138, 8), (6, 0, 244), c=1.4, mat="Brass")
    for i, (y, h) in enumerate(((-48, 12), (-25, 19), (0, 26), (25, 19), (48, 12))):         # crest
        k.sheet(lambda u, v, y=y, h=h: (1 + 2 * math.sin(v * 3), y + (u - 0.5) * 27 * (1 - v ** 2 * 0.85) + 5 * v * v * (1 if y > 0 else -1 if y < 0 else 0), 255 + h * math.sin(v * math.pi * 0.62)), 6, 6, t=3, mat="Brass")
    k.ball((8, 14, 14), (5, 0, 262), 14, 9, mat="Teal", sh=0.8)
    crack = [(5.2, 38, 236), (5.2, 26, 210), (5.2, 32, 190), (5.2, 14, 164), (5.2, 18, 150)]      # one crack runs down from a corner
    k.sweep(crack, 0.5, 4, mat="Slate", sh=1.2)
    k.sweep([(5.2, 26, 210), (5.2, 44, 196), (5.2, 58, 200)], 0.4, 4, mat="Slate", sh=1.2)
    k.sheet(lambda u, v: (8.5 + 1.5 * math.sin(u * 9 + v * 2), lerp(-80, -34, u) + 6 * v, 256 - 6 * u - (86 + 26 * (1 - u)) * v), 9, 8, t=0.8, mat="Cloth")               # a cloth half pulled off
    k.grow = damp_foot(60, 0.7)


def SM_ChartMark(k):
    """A survey mark: three legs, a level circle, a sighting vane and a pennant."""
    for i in range(3):
        a = 120 * i + 60
        k.sweep([polar(38, a, 0), polar(9, a, 86)], [2.6, 3.4], 9, mat="Wood")
        k.lathe([(0, 0), (2.8, 6), (3.6, 14), (3.0, 15)], 9, M=aim(Vector(polar(9, a, 86)) - Vector(polar(38, a, 0)), polar(38, a, 0)))
        k.sweep([polar(20, a, 52), (0, 0, 46)], 1.2, 6, mat="Steel")
    k.lathe([(5, 40), (7, 44), (5, 50)], 12)
    k.lathe([(10, 82), (13, 84), (13, 90), (8, 94), (8, 100)], 20, ang=40)
    k.lathe([(20, 100), (30, 100), (31, 101), (31, 105), (30, 106), (20, 106)], 40, closed=True, ang=36)
    k.lathe([(20.5, 101), (20.5, 104), (0, 104)], 30, mat="Shell", sh=0.9)
    k.ticks(25, 36, (4, 0.9, 0.6), 106.2, long_every=9, mat="Slate", sh=0.35)
    for i in range(4):
        k.hull([(0, -3, 104.4), (0, 3, 104.4), (18 if i % 2 == 0 else 13, 0, 104.4), (0, 0, 106.6)], M=RZ(90 * i + 20), mat="Coral" if i == 0 else "Slate")
    for s in (-1, 1):
        k.box((3, 5, 24), M=RZ(20) @ T(s * 25, 0, 117), c=0.8)
    k.sweep([Vector(RZ(20) @ Vector((-25, 0, 126))), Vector(RZ(20) @ Vector((25, 0, 126)))], 2.6, 10)
    k.ball(6.6, RZ(20) @ Vector((27, 0, 126)), 12, 8, mat="Amber", sh=0.85)
    k.sweep([(0, 0, 104), (0, 0, 150)], 1.3, 7, mat="Steel")
    k.sheet(lambda u, v: (-2 - 30 * u, 3.4 * math.sin(u * 5) * u, 149 - 17 * v * (1 - 0.75 * u) - 5 * u), 8, 4, t=0.6, mat="Cloth")
    for i in range(4):
        k.rock((13, 11, 9), (*polar(34 + 2 * (i % 2), 90 * i + 15)[:2], 3), n=10, mat="Slate")
    k.lathe([(40, 0), (39, 0.6), (0, 0.8)], 24, mat="Slate", sh=0.6)


def SM_TurnLight(k):
    """A lamp house on a turning column. The great lens looks along +X."""
    k.lathe([(66, 0), (68, 3), (68, 12), (62, 16), (44, 22), (36, 30)], 40, mat="Slate", ang=40)
    bolts(k, T(0, 0, 14), 60, 12, 2.6, 5, "Brass")
    k.lathe([(30, 26), (31, 34), (25, 42), (22, 60), (22, 150), (27, 160)], 28, mat="Steel", ang=45)
    for z in (62, 104, 146):
        k.lathe([(22, -4), (25.4, -3), (25.4, 3), (22, 4)], 28, (0, 0, z), ang=40)
    for i in range(4):
        k.sweep(curve([polar(56, 90 * i + 45, 16), polar(40, 90 * i + 45, 40), polar(26, 90 * i + 45, 74)], 10), 1.0, section=[(-3, -4), (3, -4), (3, 4), (-3, 4)], mat="Rust", ang=30)
    k.gear(43, 36, 8, (0, 0, 164), hole=0.5, spokes=6)
    k.lathe([(37, 170), (40, 172), (40, 180), (36, 183), (0, 183)], 32, mat="Steel", ang=40)
    # Lamp house: a drum lying along X.
    m = T(-4, 0, 226) @ RY(90)
    k.lathe([(0, -54), (22, -52), (36, -40), (41, -24), (41, 30), (46, 34), (46, 46), (42, 48), (38, 44), (38, 28), (28, -20), (0, -30)], 40, M=m, ang=40)
    for i, z in enumerate((-20, 8)):
        k.lathe([(41, -3), (43.4, -2), (43.4, 2), (41, 3)], 40, M=m @ T(0, 0, z), mat="Rust")
    for r0, r1, z in ((37, 30, 38), (30, 22, 42), (22, 12, 46)):                    # stepped lens
        k.lathe([(r0, z - 4), (r0, z), (r1, z + 5), (r1, z - 4)], 36, M=m, closed=True, mat="Glass", ang=30)
    k.lathe([(12, 40), (10, 52), (5, 56), (0, 57)], 24, M=m, mat="Amber", sh=0.9)
    k.lathe([(30, 26), (0, 26)], 30, M=m, mat="Amber", sh=1.0)
    for i in range(8):
        k.sweep([polar(45, 45 * i, 47), polar(11, 45 * i, 57)], 1.2, 6, M=m, mat="Rust")
    for s in (-1, 1):                                         # fork that holds it
        k.box((22, 8, 62), (-6, s * 48, 206), c=2, mat="Steel")
        k.lathe([(10, 0), (10, 7), (5, 9), (0, 9)], 18, M=T(-6, s * 51, 226) @ RX(-90 * s))
    k.box((22, 100, 8), (-6, 0, 184), c=2, mat="Steel")
    for i in range(3):                                        # chimney
        k.lathe([(12 + 3 * i, 0), (13 + 3 * i, 1), (11 + 3 * i, 6), (9, 7)], 20, (-10, 0, 270 + 8 * (2 - i)), mat="Rust")
    k.lathe([(9, 264), (9, 292), (3, 298), (0, 300)], 16, (-10, 0, 0))
    k.sweep(curve([(-52, 0, 226), (-62, 0, 212), (-60, 0, 186)], 9), 2.6, 8, mat="Rust")
    k.grow = damp_foot(80, 0.8)


def SM_LiftDeck(k):
    """A deck eight metres wide on four corner shoes: a turned plate in the middle, tread round it, brass at the lip."""
    k.box((792, 792, 8), (0, 0, -18), c=0, sh=0.4, part=0.0)
    for s in (-1, 1):
        k.box((800, 26, 27), (0, s * 387, -13.8), c=2, sh=0.95)
        k.box((26, 748, 27), (s * 387, 0, -13.8), c=2, sh=0.95)
        k.box((800, 6, 1.6), (0, s * 372, -0.6), c=0.4, mat="Brass")
        k.box((6, 744, 1.6), (s * 372, 0, -0.6), c=0.4, mat="Brass")
        for i in range(19):
            k.rivet((-378 + 42 * i, s * 389, -0.4), r=2.8, mat="Brass", seg=6)
            k.rivet((s * 389, -378 + 42 * i, -0.4), r=2.8, mat="Brass", seg=6)
    cuts = [-370, -185, 0, 185, 370]
    for i in range(4):
        for j in range(4):
            cx, cy = (cuts[i] + cuts[i + 1]) / 2, (cuts[j] + cuts[j + 1]) / 2
            k.box((182, 182, 8), (cx, cy, -5 - k.rng.choice((0, 0, 0.5))), c=1.2, mat="Steel" if (i + j) % 2 else "Rust", sh=k.rng.uniform(0.82, 1.0))
            for sx in (-1, 1):
                for sy in (-1, 1):
                    k.rivet((cx + sx * 82, cy + sy * 82, -1), r=2.6, mat="Brass", seg=6)
            for a in range(8):
                for b in range(8):
                    x, y = cx - 70 + 20 * a, cy - 70 + 20 * b
                    if math.hypot(x, y) < 176:
                        continue
                    k.put([(-6, 0, 0), (0, -1.6, 0), (6, 0, 0), (0, 1.6, 0), (0, 0, 0.9)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)], mat="Steel" if (i + j) % 2 else "Rust",
                          M=T(x, y, -1.05) @ RZ(45 if (a + b) % 2 else -45), ang=20, wear=0.6, jit=0)
    k.lathe([(168, -9), (168, -0.4), (160, 0), (150, 0), (149, -0.8), (0, -0.8)], 64, mat="Steel", ang=30, sh=0.95)
    k.ring(166, 10, 1.4, (0, 0, -0.6), 64, mat="Brass", c=0.4)
    k.ring(96, 5, 1.2, (0, 0, -0.5), 48, mat="Brass", c=0.4)
    for i in range(8):
        k.box((48, 4, 1.2), M=RZ(45 * i) @ T(122, 0, -0.5), c=0.4, mat="Brass")
        k.hull([(28, -9, -0.6), (28, 9, -0.6), (90, 0, -0.6), (28, 0, 0.4), (88, 0, 0.1)], M=RZ(45 * i), mat="Brass" if i % 2 else "Slate")
    k.lathe([(26, -1), (26, 0), (14, 0.4), (0, 0.4)], 24, mat="Brass", ang=30)
    for sx in (-1, 1):
        for sy in (-1, 1):
            k.box((52, 52, 5), (sx * 352, sy * 352, -2.4), c=1.4, mat="Rust", sh=0.9)
            k.lathe([(12, -1), (12, 0), (8, 0.2), (0, 0.2)], 14, (sx * 352, sy * 352, 0), mat="Steel")
    k.box((4, 4, 2), (0, 0, -29), c=0)
    for i, p in enumerate(k.v):
        k.v[i] = Vector((p.x, p.y, max(-30, min(0.9, p.z))))
    k.grow = lambda p: 0.6 * smooth01(1.5 * wob(p, 90, 4)) + 0.4 * smooth01((max(abs(p.x), abs(p.y)) - 330) / 60)


# ---------------------------------------------------------------- Pieces that make a room

def SM_WhaleRib(k):
    """Two ribs that meet over the way, standing on knuckles of spine. Spans Y."""
    for s in (-1, 1):
        path = curve([(6, s * 176, 0), (2, s * 202, 90), (-4, s * 194, 200), (-6, s * 146, 316), (-2, s * 76, 392), (6, s * 10, 410)], 26)
        k.sweep(path, [17, 14, 13.5, 13, 10, 5.4], 14, flat=0.66, up=(1, 0, 0), ang=80, sh=lambda p: 0.84 + 0.16 * wob(p, 30, 3), wear=lambda p: 0.6 * smooth01(1.3 * wob(p, 26, 5)))
        lump(k, (50, 44, 36), (4, s * 178, 14), s + 2, seg=18, rows=12)
        k.sweep([p + Vector((0, s * -9.5, 0)) for p in path[4:18]], 2.0, 6, sh=0.62)          # groove along the inside
        for i, f in enumerate((7, 12, 17)):
            p = path[f]
            for j in range(4):
                k.barnacle(p + Vector((8 + j * 2, s * (4 - 3 * j), 6 * j - 9)), (1, s * 0.3, 0.2), k.rng.uniform(3, 6))
        for i, f in enumerate((9, 14, 19)):                   # weed hanging
            p = path[f]
            blade(k, [p + Vector((0, s * -4, 0)), p + Vector((4, s * -12, -24)), p + Vector((2, s * -14, -52 - 12 * i))], [9, 11, 3], ruffle=0.12, nv=8, thick=0.6)
        for i in range(3):
            k.rock((22, 18, 13), (k.rng.uniform(-14, 18), s * (186 + 9 * i), 4), n=12, mat="Silt")
    lump(k, (34, 40, 26), (2, 0, 404), 6, seg=16, rows=10)
    k.grow = lambda p: 0.9 * (1 - smooth01(p.z / 90)) + 0.45 * smooth01(1.5 * wob(p, 40, 2))


def SM_WhaleSkull(k):
    """The skull, jaws towards +X: a long flat beak, a high brow, sockets one can look into."""
    def upper(u, v):
        t = v                                                 # 0 at the back, 1 at the tip
        x = lerp(-206, 226, t)
        w = lerp(104, 116, smooth01(t * 5)) * (1 - smooth01((t - 0.24) / 0.30) * 0.52) * (1 - 0.72 * smooth01((t - 0.55) / 0.45))
        top = lerp(120, 206, smooth01(t * 4.5)) - 118 * smooth01((t - 0.18) / 0.36) - 46 * smooth01((t - 0.5) / 0.5)
        low = 64 - 30 * smooth01((t - 0.25) / 0.7)
        a = u * math.tau
        c, s = math.cos(a), math.sin(a)
        y = w * (abs(c) ** 0.8) * (1 if c > 0 else -1)
        z = lerp(low, top, 0.5 + 0.5 * (abs(s) ** 0.85) * (1 if s > 0 else -1))
        crest = 9 * math.exp(-((y / 9) ** 2)) * smooth01((0.6 - t) / 0.4) * (1 if s > 0 else 0)
        return (x, y + 3 * wob((x, 0, 0), 60, 2), z + crest + 2.6 * wob((x, y, z), 26, 1))
    k.sheet(upper, 40, 34, t=3, wrap=True, ang=80, sh=lambda p: 0.80 + 0.20 * wob(p, 30, 4), wear=lambda p: 0.7 * smooth01(1.3 * wob(p, 24, 6)))
    k.ball((56, 206, 74), (-196, 0, 92), 24, 14, bump=lambda d: 1 + 0.10 * wob(d, 0.4, 2))
    for s in (-1, 1):
        # Socket: a dark cup in a thick rim.
        m = aim((0.35, s, 0.30), (-84, s * 101, 128))
        k.lathe([(38, -6), (40, 2), (34, 9), (26, 7), (23, -4), (18, -14), (0, -17)], 26, M=m, ang=70, sh=lambda p, s=s: 0.24 + 0.76 * smooth01((abs(p.y) - 96) / 14), lobe=lambda a, t: 1 + 0.07 * math.sin(2 * a))
        k.sweep(curve([(-150, s * 104, 104), (-110, s * 126, 84), (-60, s * 124, 80), (-10, s * 88, 78)], 14), [11, 9, 9, 7], 10)
        jaw = curve([(-176, s * 96, 62), (-120, s * 116, 22), (-20, s * 94, 13), (90, s * 56, 12), (196, s * 20, 20), (222, s * 8, 25)], 26)
        k.sweep(jaw, [16, 17, 14, 11, 9, 6], 12, flat=0.7, sh=0.92, ang=80)
        lump(k, (44, 34, 44), (-176, s * 96, 66), s + 3)
        for i in range(11):                                   # teeth, upper row
            t = 0.42 + 0.052 * i
            p = Vector(upper(0.0 if s > 0 else 0.5, t))
            h = k.rng.uniform(15, 23) * (1 - 0.35 * t)
            if i in (4, 8) and s > 0:
                continue
            k.lathe([(4.8, 4), (4.4, 0), (3.2, -h * 0.6), (0, -h)], 8, M=T(p.x, p.y * 0.90, 44 - 16 * t) @ RX(-s * 8), sh=1.12, ang=70)
        for i in range(8):
            f = 10 + i * 1.8
            p = jaw[int(f)]
            k.lathe([(4.2, -3), (4, 2), (2.6, 10), (0, 16)], 8, M=T(p.x, p.y, p.z + 7) @ RX(s * 6), sh=1.12, ang=70)
    for x, z in ((-20, 0), (20, -7)):                         # two holes to breathe through
        k.lathe([(9, 0), (7, 3), (5, -3), (0, -6)], 14, M=T(x - 40, 0, 183 + z) @ RY(12) @ SC(1.4, 0.7, 1), sh=0.35)
    for i in range(16):
        a = k.rng.uniform(0, 1)
        p = Vector(upper(a * 0.5, k.rng.uniform(0.05, 0.4)))
        k.barnacle(p, p - Vector((p.x, 0, 100)), k.rng.uniform(4, 8))
    sprouts = ((-150, 60, 160), (-120, -50, 184), (-196, -20, 150))
    for x, y, z in sprouts:
        for i in range(4):
            blade(k, [(x, y, z), (x + k.rng.uniform(-10, 10), y + k.rng.uniform(-10, 10), z + 14), (x + k.rng.uniform(-22, 22), y + k.rng.uniform(-22, 22), z + 25)], [5, 7, 2], nv=6, thick=0.5)
    k.grow = lambda p: 0.9 * (1 - smooth01(p.z / 60)) + 0.5 * smooth01(1.5 * wob(p, 40, 2))


def SM_TiltRaft(k):
    """The floor of a storehouse that floats by itself: heavy boards on a frame, iron at the corners."""
    n = 18
    w = 780 / n
    for x in (-300, -100, 100, 300):
        k.box((26, 770, 14), (x, 0, -20), c=1.6, sh=0.6)
    for x in (-200, 0, 200):
        for y in (-240, 0, 240):
            k.lathe([(12, 0), (15.4, 30), (15.4, 86), (12, 116)], 12, M=T(x - 58, y, -24.4) @ RY(90), sh=0.5, ang=40)
    for i in range(n):
        y = -390 + w * (i + 0.5)
        cuts = [-390, k.rng.choice((-100, 100, 300)) if i % 2 else k.rng.choice((-300, -100)), 390]
        for a, b in zip(cuts, cuts[1:]):
            trim = 0 if i in (0, n - 1) else k.rng.uniform(0, 7)
            aa, bb = a + (trim if a < -389 else 0.5), b - (trim if b > 389 else 0.5)
            k.box((bb - aa, w - k.rng.uniform(1.2, 2.6), 9), M=T((aa + bb) / 2, y, -5.2 - k.rng.choice((0, 0, 0.5, 1.1))) @ RX(k.rng.uniform(-0.5, 0.5)), c=1.5, sh=k.rng.uniform(0.7, 1.0))
            for x in (-300, -100, 100, 300):
                if aa + 8 < x < bb - 8:
                    for s in (-1, 1):
                        k.rivet((x + 4 * s, y + s * 11, -0.9), r=2.2, mat="Rust", seg=6)
    for sx in (-1, 1):
        for sy in (-1, 1):
            k.box((74, 13, 2.4), (sx * 353, sy * 383, -0.6), c=0.7, mat="Rust")
            k.box((13, 74, 2.4), (sx * 383, sy * 353, -0.6), c=0.7, mat="Rust")
            k.torus(12, 2.2, (sx * 344, sy * 344, -0.2), seg=18, sides=6, mat="Rust")
    for s in (-1, 1):                                         # rope along two sides
        rope(k, [(-330, s * 372, -0.6), (-110, s * 377, -0.8), (110, s * 371, -0.6), (330, s * 376, -0.8)], 2.4, 40)
    k.box((4, 4, 2), (0, 0, -39), c=0)
    for i, p in enumerate(k.v):
        k.v[i] = Vector((max(-390, min(390, p.x)), max(-390, min(390, p.y)), max(-40, min(1.6, p.z))))
    k.grow = lambda p: 0.9 * smooth01(1.5 * wob(p, 100, 5) + 0.1) + 0.4 * smooth01((max(abs(p.x), abs(p.y)) - 320) / 70)


def SM_Stage(k):
    """A small theatre stage. The house sits on the -Y side: panelled front, footlights in shells, steps at both ends."""
    n = 20
    for i in range(n):                                        # boards run towards the house
        x = -390 + 780 / n * (i + 0.5)
        k.box((780 / n - 1.0, 376, 6), (x, 10, 55.6 - k.rng.choice((0, 0, 0.4, 0.8))), c=1.0, sh=k.rng.uniform(0.74, 1.0))
    k.box((788, 372, 50), (0, 10, 26), c=0, sh=0.4, part=0.0)
    k.box((800, 14, 9), (0, -183, 54), c=2.2, sh=1.0)
    k.box((800, 6, 5), (0, -189, 47), c=1, mat="Brass", sh=0.9)
    k.box((796, 12, 10), (0, -182, 5), c=2, sh=0.85)
    for i in range(8):                                        # panels with a carved tide in each
        x = -346 + 98.9 * i
        k.box((94, 7, 36), (x, -179, 28), c=1.2, sh=0.8)
        k.box((80, 4, 26), (x, -183, 28), c=1.6, mat="Cloth" if i % 2 else "Wood", sh=0.95)
        for j in range(3):
            k.sweep([(x - 32 + 64 * q / 12, -185.6, 20 + 8 * j + 3 * math.sin(q * 1.05 + j)) for q in range(13)], 1.1, 5, mat="Brass", sh=0.9)
        k.box((7, 8, 40), (x + 49.4, -182, 28), c=1.2, sh=0.98) if i < 7 else None
    for i in range(9):                                        # footlights
        x = -320 + 80 * i
        m = T(x, -166, 58) @ RZ(90)
        cockle(k, m @ RY(-68) @ T(2, 0, 0), 9, mat="Brass", ribs=5)
        k.ball((8, 8, 7), (x, -161, 60), 10, 8, mat="Amber", sh=0.9)
    for s in (-1, 1):                                         # steps let into the ends of the front
        for j in range(3):
            k.box((66, 22 - 0 * j, 16 * (j + 1)), (s * 361, -189 + 8 * j, 8 * (j + 1)), c=1.4, sh=k.rng.uniform(0.86, 1.0))
        k.box((9, 24, 58), (s * 322, -186, 29), c=1.6, sh=0.95)
    k.box((92, 92, 1.4), (120, 30, 58.6), c=0.5, sh=0.7)       # trap door
    k.box((84, 84, 1.4), (120, 30, 59.0), c=0.5, sh=0.95)
    k.torus(6, 1.2, (150, 30, 59.6), seg=12, sides=5, mat="Rust")
    for x in (-210, 210):                                     # painted marks where the players stood
        for a in (45, -45):
            k.box((30, 3, 0.5), M=T(x, -40, 58.9) @ RZ(a), c=0, mat="Coral")
    page(k, T(-70, -20, 59.3) @ RZ(24), 21, 30, 0.8)
    page(k, T(-96, 4, 59.3) @ RZ(-40), 21, 30, 0.8, sh=0.9)
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 40)) + 0.4 * smooth01(1.5 * wob(p, 70, 3))


def SM_StageCurtain(k):
    """Heavy red cloth under a gilded pelmet, drawn aside a little and torn once."""
    def drape(u, v):
        y0 = lerp(-198, 198, u)
        gather = smooth01((v - 0.15) / 0.5) * (1 - 0.6 * smooth01((v - 0.62) / 0.38))
        y = y0 * (1 - 0.10 * gather)
        z = 312 - 306 * v - (26 * math.exp(-((u - 0.68) / 0.03) ** 2) * -1 if v > 0.97 else 0)
        fold = math.sin(u * 13 * math.tau + 0.8 * math.sin(v * 3)) * (7.0 - 2.0 * v) + 2.4 * math.sin(u * 31 * 2 + v * 4)
        return (fold * (0.7 + 0.5 * v), y, z)
    k.sheet(drape, 104, 16, t=1.6, ang=80, sh=lambda p: 0.55 + 0.45 * smooth01((p.x + 7) / 14), wear=0.0)
    for i in range(27):                                       # fringe
        p = drape((i + 0.5) / 27, 1.0)
        k.lathe([(1.4, 6), (2.4, 0), (3.4, -4), (0, -5)], 6, (p[0], p[1], 6), mat="Brass")
    for i in range(5):                                        # swags
        y0, y1 = -200 + 80 * i, -120 + 80 * i

        def swag(u, v, y0=y0, y1=y1):
            y = lerp(y0, y1, u)
            drop = 16 + 44 * math.sin(math.pi * u) ** 0.8
            return (12 + 4 * math.sin(v * 9) * math.sin(math.pi * u) + 3 * v, y, 322 - drop * v)
        k.sheet(swag, 9, 7, t=1.2, ang=80, sh=lambda p: 0.72 + 0.28 * smooth01((p.x - 9) / 8))
        k.sweep([(16.5, lerp(y0, y1, q / 8), 321 - 16 - 44 * math.sin(math.pi * q / 8) ** 0.8) for q in range(9)], 1.7, 6, mat="Brass")
        k.lathe([(2, 0), (3.6, -3), (3, -8), (5, -22), (0, -23)], 9, (14, y0 + (4 if i == 0 else 0), 306), mat="Brass")
    k.box((34, 400, 20), (0, 0, 328), c=3, mat="Wood")
    k.box((40, 400, 6), (0, 0, 337), c=1.4, mat="Brass")
    k.box((38, 400, 4), (0, 0, 320), c=1.0, mat="Brass", sh=0.9)
    for i in range(9):
        k.sheet(lambda u, v, i=i: (18.4 + 0.8 * math.sin(v * 3), -178 + 44.5 * i + (u - 0.5) * 30 * (1 - v * v), 322 + 12 * v), 4, 4, t=1.0, mat="Brass")
    for s in (-1, 1):
        k.sweep(curve([(12, s * 176, 176), (17, s * 186, 160), (10, s * 197, 172)], 9), 2.6, 8, mat="Brass")          # tie-backs
    hold(k, 200)
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 80)) + 0.3 * smooth01(1.5 * wob(p, 60, 2))


def SM_SeatRow(k):
    """Five folding seats facing +X; one is down for good, one has lost its back."""
    for i in range(6):
        y = -174 + 69.6 * i
        k.plate([(-40, 0), (26, 0), (24, 8), (6, 14), (4, 44), (30, 50), (32, 56), (-6, 60), (-20, 86), (-34, 88), (-30, 40)], 7, M=T(0, y, 0) @ RX(90), c=1.4, mat="Rust", ang=30)
        k.box((44, 10, 5), (10, y, 59), c=1.8, mat="Wood")
        k.lathe([(8, -4.6), (8, 4.6)], 16, M=T(-4, y, 36) @ RX(90), mat="Brass", sh=0.9)
    for i in range(5):
        y = -139.2 + 69.6 * i
        lost = i == 3
        up = i in (0, 2)
        m = T(-10, y, 40) @ RY(-74 if up else 6)
        k.box((46, 58, 5), M=m @ T(24, 0, -3), c=1.4, mat="Wood", sh=0.85)
        k.sheet(lambda u, v, m=m: m @ Vector((2 + 44 * u, (v - 0.5) * 56, 2 + 6.5 * math.sin(math.pi * u) ** 0.4 * math.sin(math.pi * v) ** 0.4)), 8, 8, t=2, ang=80)
        b = T(-22, y, 46) @ RY(-13)
        if not lost:
            k.box((5, 59, 46), M=b @ T(-4, 0, 21), c=1.6, mat="Wood", sh=0.85)
            k.sheet(lambda u, v, b=b: b @ Vector((-1 + 6 * math.sin(math.pi * u) ** 0.4 * math.sin(math.pi * v) ** 0.4, (u - 0.5) * 55, 2 + 40 * v)), 8, 8, t=2, ang=80)
            k.sweep([b @ Vector((-3, (q / 6 - 0.5) * 58, 43 + 5 * math.sin(math.pi * q / 6))) for q in range(7)], 3.2, 8, mat="Wood")
            for q in ((-14, 14), (14, 14), (0, 26)):
                k.ball(3, b @ Vector((4.6, q[0], q[1])), 7, 5, mat="Brass")
        else:
            k.box((5, 59, 13), M=b @ T(-4, 0, 4), c=1.2, mat="Wood", sh=0.8)
            k.box((5, 50, 44), M=T(-12, y + 4, 3.4) @ RZ(12) @ RY(90), c=1.4, mat="Wood", sh=0.8)
        k.lathe([(5, 0), (5, 1), (0, 1.6)], 10, M=T(-31.5, y, 74) @ RY(-103), mat="Brass")
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 36)) + 0.35 * smooth01(1.5 * wob(p, 30, 3))


def basin(k, r, h, z=0.0, mat="Slate", wall=20, seg=56, sh=1.0):
    k.lathe([(r * 0.93, z), (r * 0.95, z + h * 0.12), (r * 0.88, z + h * 0.2), (r * 0.90, z + h * 0.66), (r * 0.97, z + h * 0.78), (r, z + h * 0.84), (r, z + h * 0.96), (r - 3, z + h), (r - wall + 3, z + h),
             (r - wall, z + h * 0.94), (r - wall - 2, z + h * 0.3), (0, z + h * 0.3)], seg, mat=mat, ang=36, sh=sh)


def SM_Fountain(k):
    """Three bowls, carved fish that spout, and water standing in each."""
    basin(k, 180, 46)
    k.lathe([(158, 33), (0, 33)], 48, mat="Water")
    for i in range(12):                                       # blocks in the outer wall
        k.box((3, 2.2, 26), M=RZ(30 * i) @ T(161.6, 0, 19), c=0, mat="Slate", sh=0.45)
        k.box((5, 52, 14), M=RZ(30 * i + 15) @ T(161, 0, 19), c=1.6, mat="Slate", sh=0.96)
    k.ticks(170, 48, (9, 1.6, 0.9), 46, long_every=4, mat="Brass", sh=0.85)
    k.lathe([(46, 12), (48, 20), (36, 30), (26, 44), (22, 70), (27, 92), (40, 104)], 32, ang=50, lobe=lambda a, t: 1 + 0.04 * math.cos(8 * a))
    k.lathe([(38, 100), (66, 106), (92, 120), (98, 130), (96, 134), (90, 134), (86, 128), (60, 118), (0, 116)], 48, ang=45, lobe=lambda a, t: 1 + 0.022 * math.cos(16 * a) * min(1, t * 2))
    k.lathe([(88, 129), (0, 129)], 40, mat="Water")
    k.lathe([(20, 116), (22, 124), (15, 138), (13, 164), (18, 176)], 24, ang=50, lobe=lambda a, t: 1 + 0.04 * math.cos(6 * a))
    k.lathe([(17, 174), (34, 180), (46, 190), (48, 197), (44, 198), (40, 193), (0, 190)], 36, ang=45)
    k.lathe([(41, 194.5), (0, 194.5)], 32, mat="Water")
    k.lathe([(9, 190), (10, 204), (6, 212), (12, 222), (9, 232), (0, 240)], 18, mat="Brass", ang=50)
    for i in range(4):                                        # fish on the shaft
        m = RZ(90 * i + 45)
        path = [m @ Vector(p) for p in curve([(24, 0, 44), (42, 0, 56), (44, 0, 78), (54, 0, 92), (66, 0, 88)], 14)]
        k.sweep(path, [4, 9, 11, 10, 6], 12, ang=80, sh=0.95)
        for s in (-1, 1):
            k.sheet(lambda u, v, m=m, s=s: m @ Vector((24 - 5 * v + 10 * (u - 0.5) * v, s * (2 + 17 * v), 40 - 9 * (u - 0.5) * v + 3 * v)), 4, 4, t=1.8)
            k.ball(3.6, m @ Vector((58, s * 8.4, 94)), 8, 6, mat="Brass")
        k.sheet(lambda u, v, m=m: m @ Vector((44 + 12 * (u - 0.5) + 2 * v, 0.6 * math.sin(u * 9), 84 + 6 * u + 13 * v * math.sin(math.pi * u) ** 0.6)), 6, 3, t=1.6)
        k.torus(5.6, 1.4, M=aim(path[-1] - path[-2], path[-1]), seg=14, sides=6, mat="Brass")
        k.sweep(curve([path[-1], path[-1] + Vector(RZ(90 * i + 45) @ Vector((20, 0, -8))), path[-1] + Vector(RZ(90 * i + 45) @ Vector((32, 0, -34))), path[-1] + Vector(RZ(90 * i + 45) @ Vector((37, 0, -54)))], 12), [2.4, 3.0, 3.6, 5.0], 8, mat="Water")
    for i in range(8):                                        # threads of water from bowl to bowl
        a = 45 * i + 22
        k.sweep(curve([polar(47, a, 194), polar(57, a, 180), polar(61, a, 154), polar(62, a, 129)], 9), [1.2, 1.6, 2.4], 6, mat="Water")
    for i in range(18):
        p = polar(k.rng.uniform(60, 150), k.rng.uniform(0, 360), 33.6)
        k.lathe([(4.6, 0), (5, 0.5), (4.6, 1), (0, 1)], 12, p, mat="Brass", sh=k.rng.uniform(0.6, 0.95)) if i % 3 else k.lathe([(9, 0), (8, 0.8), (0, 0.9)], 12, p, mat="Kelp")
    k.grow = lambda p: 0.85 * (1 - smooth01(p.z / 60)) + 0.5 * smooth01(1.5 * wob(p, 34, 4))


def SM_FrozenFountain(k):
    """It stopped in one breath: every jet still stands, thick as an arm."""
    basin(k, 186, 46, mat="Slate")
    k.lathe([(164, 38), (150, 41), (0, 43)], 40, mat="Ice", ang=80, sh=0.95)
    k.ticks(176, 48, (9, 1.6, 0.9), 46, long_every=4, mat="Brass", sh=0.85)
    k.lathe([(44, 36), (30, 48), (24, 72), (28, 96), (42, 108)], 28, mat="Slate", ang=50, lobe=lambda a, t: 1 + 0.04 * math.cos(8 * a))
    k.lathe([(40, 104), (70, 112), (94, 126), (99, 136), (90, 140), (0, 138)], 48, mat="Slate", ang=45)
    k.lathe([(92, 138), (70, 146), (30, 156), (0, 160)], 36, mat="Ice", ang=80, lobe=lambda a, t: 1 + 0.03 * math.sin(6 * a))
    k.lathe([(17, 150), (13, 176), (19, 190), (34, 196), (0, 199)], 22, mat="Brass", ang=50)
    k.lathe([(12, 190), (14, 214), (9, 238), (10, 256), (5, 272), (0, 280)], 14, mat="Ice", ang=80, lobe=lambda a, t: 1 + 0.12 * math.sin(3 * a + 6 * t))
    for i in range(10):                                       # high arcs from the crown to the middle bowl
        a = 36 * i + k.rng.uniform(-6, 6)
        h = k.rng.uniform(236, 264)
        path = curve([polar(6, a, 214), polar(24, a, h - 6), polar(48, a + 3, h - 14), polar(70, a + 5, 196), polar(78, a + 6, 142)], 16)
        k.sweep(path, [3.6, 5.2, 5.8, 5.4, 8.6], 8, mat="Ice", ang=80, wear=lambda p: 0.5 * smooth01(1.5 * wob(p, 14, 3)))
        for j in range(5, 13, 2):
            icicle(k, path[j] - Vector((0, 0, 3.4)), k.rng.uniform(8, 30), 2.6, seg=6)
    for i in range(14):                                       # sheets and columns from the middle bowl to the basin
        a = 25.7 * i + k.rng.uniform(-4, 4)
        r = k.rng.uniform(7, 12)
        path = curve([polar(90, a, 140), polar(103, a, 134), polar(109, a, 100), polar(112, a + 1, 66), polar(116, a + 1, 38)], 13)
        k.sweep(path, [r * 0.6, r * 0.9, r * 0.8, r * 0.9, r * 1.9], 9, mat="Ice", ang=80, flat=0.7, wear=lambda p: 0.4 * smooth01(1.5 * wob(p, 14, 5)))
    for i in range(22):
        q = 0.25 + 0.75 * k.rng.random() ** 1.5
        icicle(k, polar(97, 16.4 * i + k.rng.uniform(-4, 4), 132), 58 * q, 3.4 * (0.6 + 0.5 * q), seg=6)
    for i in range(9):
        q = 0.3 + 0.7 * k.rng.random()
        icicle(k, polar(183, 40 * i + k.rng.uniform(-6, 6), 38), 30 * q, 3.0, seg=6)
    for i in range(6):
        p = polar(k.rng.uniform(128, 154), 60 * i + 10, 38)
        shard(k, p, (p[0] * 0.004, p[1] * 0.004, 1), k.rng.uniform(20, 44), k.rng.uniform(6, 9), mat="Ice")
    k.grow = lambda p: 0.6 * smooth01(1.5 * wob(p, 40, 4)) + 0.5 * (1 - smooth01(p.z / 40))


def SM_BookTower(k):
    """Books piled by somebody who meant to come back. It leans, and it will not lean for ever."""
    page(k, T(52, -44, 1) @ RZ(30), 36, 50, 2)
    for ring in range(3):                                     # skirt of smaller piles
        for i in range(4):
            a = 90 * i + 40 + 30 * ring
            pile(k, *polar(52 - 3 * ring, a)[:2], 0, 3 + (i + ring) % 3, 24, twist=16, drift=1.5) if ring == 0 else None
    z, x, y = 0.0, 0.0, 0.0
    i = 0
    while z < 286:
        f = z / 300
        t = k.rng.uniform(8, 15) * (1 - 0.2 * f)
        w = lerp(62, 34, f) * k.rng.uniform(0.88, 1.12)
        x = 15 * math.sin(f * 4.2) + k.rng.uniform(-3, 3)
        y = 12 * math.sin(f * 3.0 + 2) - 11 + k.rng.uniform(-3, 3)
        t = min(t, 299 - z)
        tome(k, T(x, y, z + t / 2) @ RZ(90 * (i % 4) + k.rng.uniform(-16, 16)), w, w * 1.36, t - 0.4, sh=k.rng.uniform(0.76, 1.0), bands=2 if i % 3 else 3)
        if i % 5 == 3:                                        # pages caught between the volumes
            page(k, T(x, y, z + t) @ RZ(k.rng.uniform(0, 360)) @ T(w * 0.5, 0, 0) @ RY(16), 30, 24, 3, 2)
        if i % 9 == 5:
            p = polar(w * 0.52, k.rng.uniform(0, 360))
            k.sheet(lambda u, v, p=p, z=z, x=x, y=y: (x + p[0] * (1 + 0.1 * v) + 0.8 * u, y + p[1] * (1 + 0.1 * v) + 5 * (u - 0.5), z - 25 * v), 2, 4, t=0.4, mat="Cloth")
        z += t
        i += 1
    open_book(k, T(x, y, 296) @ RZ(30), 17, 24, 2)
    k.lathe([(8, 0), (9, 1), (8, 2), (0, 2)], 14, (48, 34, 44), mat="Brass")
    k.lathe([(3.4, 0), (3.2, 10), (0, 11)], 10, (48, 34, 46), mat="Linen")
    k.ball((3.4, 3.4, 8), (48, 34, 60), 8, 6, mat="Amber")
    for a, r in ((20, 70), (130, 66), (250, 70), (310, 60)):
        page(k, T(*polar(r, a, 0.9)) @ RZ(a * 2), 26, 36, 1.4, 1)
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 40))


def SM_PaperLantern(k):
    """A ribbed lantern of oiled paper with a drawing on it, on a cord."""
    k.lathe([(3, -1), (3, 0), (0, 0)], 8, mat="Brass")
    k.sweep([(0, 0, 0), (0, 0, -14)], 0.8, 6, mat="Linen")
    n = 18
    prof = []
    for i in range(n + 1):
        f = i / n
        r = 29.4 * (0.36 + 0.64 * math.sin(math.pi * (0.07 + 0.86 * f)) ** 0.72) * (1.012 if i % 2 else 0.975)
        prof.append((r, -14 - 50 * f))
    k.lathe(prof, 36, ang=80, lobe=lambda a, t: 1 + 0.012 * math.cos(18 * a), sh=0.96)
    k.lathe([(r * 0.93, z) for r, z in prof], 20, mat="Amber", sh=0.85, ang=80)
    # Bands of light between the ribs: the paper is opaque, so the glow shows through slits.
    for i in range(2, n - 1, 3):
        r, z = prof[i]
        k.lathe([(r * 1.004, z - 1.5), (r * 1.022, z), (r * 1.004, z + 1.5)], 36, mat="Amber", sh=0.6, ang=80)
    for i in (0, n):
        r, z = prof[i]
        k.lathe([(r * 0.8, z - 1.8), (r * 1.08, z - 1.8), (r * 1.1, z), (r * 1.08, z + 1.8), (r * 0.8, z + 1.8)], 24, closed=True, mat="Wood", ang=36)
    for s in range(3):                                        # ink: one wave drawn round it, broken by the slits
        k.sweep([polar(prof[8 + s][0] * 1.03, 10 * q, prof[8 + s][1] + 2.4 * math.sin(q * 0.9 + s)) for q in range(12 * s, 12 * s + 13)], 0.8, 4, mat="Ink")
    k.sweep([(0, 0, -64), (0, 0, -70)], 0.7, 5, mat="Linen")
    k.ball(4, (0, 0, -70), 9, 6, mat="Cloth")
    for i in range(6):
        k.sweep([polar(1.2, 60 * i, -71), polar(2.0, 60 * i, -80)], [0.8, 1.0], 4, mat="Cloth")


def SM_InkVat(k):
    """A copper-hooped vat of ink with a stirring frame. Step in it and the floor remembers."""
    k.lathe([(92, 4), (100, 8), (106, 30), (108, 64), (106, 96), (104, 100), (109, 102), (110, 106), (108, 110), (98, 110), (96, 104), (97, 94), (0, 94)], 56, ang=36)
    k.lathe([(97, 97), (60, 98), (0, 97.4)], 48, mat="Ink", ang=80, lobe=lambda a, t: 1)
    for z in (22, 58, 90):
        rr = {22: 104.4, 58: 107.6, 90: 106.4}[z]
        k.lathe([(rr, -4), (rr + 2.6, -3), (rr + 2.6, 3), (rr, 4)], 56, (0, 0, z), mat="Rust", ang=36)
        for i in range(16):
            p = polar(rr + 2.6, 22.5 * i, z)
            k.rivet(p, (p[0], p[1], 0), 2.2, seg=6, mat="Steel")
    for i in range(4):
        k.box((26, 30, 16), M=RZ(90 * i + 45) @ T(90, 0, 8), c=2.4, mat="Slate")
    for s in (-1, 1):                                         # frame over the vat
        k.box((10, 9, 34), (0, s * 104, 112), c=1.6, mat="Rust")
    k.box((13, 216, 9), (0, 0, 124.5), c=1.8, mat="Wood")
    k.lathe([(6, 84), (6, 130)], 14, mat="Steel")
    k.gear(20, 16, 5, (0, 0, 121), mat="Brass", hole=0.4)
    for i in range(3):
        k.box((74, 5, 12), M=RZ(120 * i + 18) @ T(40, 0, 99), c=1.2, mat="Wood", sh=0.8)
    for a, w, l in ((24, 9, 78), (62, 6, 50), (200, 8, 92), (246, 5, 40), (318, 7, 64)):                # it has run over
        rr = [(98, 107), (109, 111), (112, 104), (110.5, 104 - l * 0.6), (110, 104 - l)]
        k.sweep(curve([polar(r, a, z) for r, z in rr], 12), [w * 0.8, w, w * 0.8, w * 0.7, w], 8, flat=0.36, mat="Ink", up=(0, 0, 1))
    k.lathe([(1, 0), (0.95, 1.4), (0, 1.8)], 30, M=RZ(200) @ T(96, 0, 0) @ SC(16, 40, 1), mat="Ink", lobe=lambda a, t: 1 + 0.16 * math.sin(3 * a))
    pipe(k, [(86, 0, 30), (104, 0, 30), (109, 0, 24), (109, 0, 12)], 5, 12, 14, mat="Brass")
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 50)) + 0.5 * smooth01(1.5 * wob(p, 36, 3))


def SM_PressEngine(k):
    """A great screw press: four columns, a platen, a flywheel at the side and sheets still in its mouth."""
    k.box((214, 196, 26), (-14, 0, 13), c=3.4, sh=0.85)
    k.box((190, 172, 34), (-14, 0, 42), c=2.4)
    k.box((206, 188, 9), (-14, 0, 62), c=2, mat="Brass", sh=0.9)
    k.box((150, 136, 12), (-14, 0, 72), c=1.6, mat="Slate", sh=0.8)
    k.box((132, 118, 5), (-14, 0, 80), c=0.8, mat="Paper")
    page(k, T(68, 10, 74) @ RZ(8) @ RY(14), 60, 84, 3, 4, 5, 6)
    for x in (-88, 60):
        for y in (-74, 74):
            k.lathe([(11, 66), (13, 68), (13, 76), (9, 80), (8, 90), (8, 176), (9, 184), (13, 188), (13, 196)], 16, (x, y, 0), mat="Steel", ang=45)
            k.lathe([(9.6, 226), (9.6, 238), (0, 240)], 6, (x, y, 0), mat="Brass", ang=20)
    k.box((196, 184, 30), (-14, 0, 210), c=4)
    k.box((206, 194, 7), (-14, 0, 192), c=1.6, mat="Brass", sh=0.9)
    k.box((152, 138, 20), (-14, 0, 116), c=3, sh=0.95)        # platen
    k.box((132, 118, 7), (-14, 0, 103), c=1, mat="Slate", sh=0.7)
    turns = 7
    k.sweep([(-14 + 12 * math.cos(math.tau * turns * i / 90), 12 * math.sin(math.tau * turns * i / 90), 126 + 122 * i / 90) for i in range(91)], 4.2, 6, mat="Steel")
    k.lathe([(12, 124), (12, 250), (0, 252)], 18, (-14, 0, 0), mat="Steel", sh=0.8)
    k.lathe([(24, 224), (26, 226), (26, 236), (20, 240), (16, 244)], 24, (-14, 0, 0), mat="Brass")
    m = T(-14, 0, 252)
    k.torus(56, 4.4, M=m, seg=36, sides=8, mat="Rust")
    for i in range(4):
        k.sweep([(10, 0, 0), (54, 0, 0)], [4, 3], 8, M=m @ RZ(90 * i + 20), mat="Rust")
    k.lathe([(13, -6), (14, 4), (8, 8), (0, 8)], 16, M=m, mat="Brass")
    # Ink rollers and drive on the +X side.
    for z, r, mat in ((92, 11, "Ink"), (112, 8, "Leather"), (128, 11, "Ink")):
        k.lathe([(r, -58), (r, 58)], 20, M=T(84, 0, z) @ RX(90), mat=mat, ang=50)
        k.lathe([(4, -70), (4, 70)], 10, M=T(84, 0, z) @ RX(90), mat="Steel")
    for s in (-1, 1):
        k.box((26, 7, 74), (82, s * 66, 104), c=2, mat="Rust")
        bolts(k, T(82, s * 70, 104) @ RX(-90 * s), 9, 6, 1.8)
    fl = T(34, -100, 96) @ RX(90)
    k.torus(62, 6, M=fl, seg=44, sides=8, mat="Rust")
    for i in range(6):
        k.sweep([(12, 0, 0), (60, 0, 0)], [4.4, 3.2], 8, M=fl @ RZ(60 * i), mat="Rust")
    k.lathe([(14, -9), (16, -6), (16, 6), (10, 9), (0, 9)], 18, M=fl, mat="Brass")
    k.gear(24, 18, 6, M=T(84, -80, 112) @ RX(90), mat="Brass")
    # Paper roll at the back.
    k.lathe([(26, -62), (27, -61), (27, 61), (26, 62), (6, 62), (6, -62)], 30, M=T(-122, 0, 110) @ RX(90), closed=True, mat="Paper")
    for s in (-1, 1):
        beam(k, (-104, s * 70, 40), (-124, s * 70, 116), 7, 10, mat="Rust")
    k.lathe([(5, -76), (5, 76)], 10, M=T(-122, 0, 110) @ RX(90), mat="Steel")
    k.sheet(lambda u, v: (lerp(-122, -80, u) + 0, (v - 0.5) * 116, lerp(137, 84, smooth01(u)) + 2 * math.sin(v * 5)), 8, 4, t=0.5, mat="Paper")
    for i in range(3):
        gauge(k, T(84 - 26 * 0, -40 + 40 * i, 210) @ RY(90), 10 + 2 * (i == 1))
    for i in range(14):                                       # printed sheets in a stack beside it
        k.box((42, 58, 2.6), M=T(118, 44, 2 + 2.8 * i) @ RZ(k.rng.uniform(-6, 6)), c=0.2, mat="Paper", sh=k.rng.uniform(0.8, 1.0))
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 50)) + 0.4 * smooth01(1.5 * wob(p, 44, 3))


def SM_PumpEngine(k):
    """A beam pump: cylinder, rocking beam, flywheel. The Pumps were full of these; this one still weeps."""
    k.box((316, 232, 18), (0, 0, 9), c=3, mat="Slate", sh=0.9)
    k.box((300, 120, 14), (0, 10, 25), c=2.4, sh=0.85)
    k.lathe([(50, 30), (52, 32), (52, 40), (44, 44), (44, 132), (52, 136), (52, 144), (48, 147), (18, 152), (12, 164), (0, 165)], 36, (-86, 10, 0), ang=38)
    for i in range(18):                                       # lagging boards
        k.box((4, 14, 82), M=T(-86, 10, 0) @ RZ(20 * i) @ T(45.4, 0, 88), c=1, mat="Wood", sh=k.rng.uniform(0.76, 1.0))
    for z in (58, 118):
        k.lathe([(47, -3), (49.4, -2), (49.4, 2), (47, 3)], 36, (-86, 10, z), mat="Brass")
    bolts(k, T(-86, 10, 144), 48, 12, 2.8, 6, "Brass")
    k.lathe([(5, 160), (5, 236)], 12, (-86, 10, 0), mat="Steel", ang=50)
    for s in (-1, 1):                                         # frame of the beam
        beam(k, (-30, 10 + s * 44, 30), (-4, 10 + s * 20, 244), 11, 14)
        beam(k, (34, 10 + s * 44, 30), (4, 10 + s * 20, 244), 11, 14)
        k.box((46, 9, 10), (2, 10 + s * 33, 136), c=1.6)
        k.box((30, 12, 22), (0, 10 + s * 20, 250), c=2.4, mat="Brass")
    b = T(0, 10, 258) @ RY(9)
    k.plate([(-128, -9), (-60, -18), (0, -23), (60, -18), (120, -9), (120, 9), (60, 18), (0, 23), (-60, 18), (-128, 9)], 10, M=b @ RX(90), c=2, mat="Rust", ang=30)
    for s in (-1, 1):
        k.plate([(-96, -6), (-50, -12), (-18, -14), (-18, 14), (-50, 12), (-96, 6)], 4, M=b @ T(0, s * 6, 0) @ RX(90), c=1, mat="Steel")
        k.plate([(92, -6), (50, -12), (18, -14), (18, 14), (50, 12), (92, 6)], 4, M=b @ T(0, s * 6, 0) @ RX(90), c=1, mat="Steel")
    k.lathe([(12, -28), (13, -26), (13, 26), (12, 28), (0, 29)], 20, M=b @ RX(90), mat="Brass")
    k.lathe([(7, -10), (7, 10)], 14, M=b @ T(-118, 0, 0) @ RX(90), mat="Brass")
    beam(k, (-116, 10, 272), (-88, 10, 232), 7, 7, mat="Steel")
    fl = T(86, 34, 100) @ RX(90)
    k.torus(66, 7, M=fl, seg=48, sides=10, mat="Rust")
    k.torus(66, 2.6, M=fl @ T(0, 0, 7), seg=48, sides=6, mat="Steel")
    for i in range(6):
        k.sweep([(14, 0, 0), (64, 0, 0)], [6, 4], 9, M=fl @ RZ(60 * i + 10), mat="Rust", flat=0.7)
    k.lathe([(18, -12), (20, -9), (20, 9), (16, 12), (0, 13)], 20, M=fl, mat="Brass")
    crank = Vector((110, 10, 119))
    k.box((44, 8, 14), M=T(98, 16, 109) @ RY(-38), c=2, mat="Steel")
    beam(k, crank, b @ Vector((114, 0, 0)), 8, 10, mat="Steel")
    for y in (-8, 60):
        beam(k, (86, y, 28), (86, y, 96), 20, 12)
        k.box((30, 14, 18), (86, y, 100), c=2.4, mat="Brass")
    pipe(k, [(-60, -40, 40), (-60, -92, 40), (-44, -104, 40), (40, -104, 40), (60, -104, 56), (60, -104, 92)], 13, 18, 34)
    for at, way in (((-60, -66, 40), (0, 1, 0)), ((-10, -104, 40), (1, 0, 0)), ((60, -104, 78), (0, 0, 1))):
        flange(k, at, way, 13, mat="Brass", bolts=8)
    k.lathe([(20, 90), (24, 94), (24, 112), (16, 124), (0, 128)], 24, (60, -104, 0), mat="Brass", ang=40)
    wheel(k, T(-10, -104, 72), 17, 2.4, 5, mat="Rust")
    k.lathe([(3.4, 50), (3.4, 74)], 9, (-10, -104, 0), mat="Steel")
    gauge(k, T(-86, -36, 100) @ RX(90), 13)
    ice_lobes(k, [(-120, -36, 24, 46), (-24, -104, 52, 34), (6, -104, 50, 26), (60, -96, 124, 28)], flat=0.5, seed=4)
    fringe_line = [(x, -104, 29) for x in (-40, -26, -14, 0, 14, 28)]
    for p in fringe_line:
        icicle(k, p, k.rng.uniform(6, 11), 2.4)
    for i in range(9):
        p = b @ Vector((-110 + 26 * i, 0, -12 - 8 * (1 - abs(i - 4) / 5)))
        icicle(k, p, k.rng.uniform(8, 30), 2.8)
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 60)) + 0.5 * smooth01(1.5 * wob(p, 40, 3))


def SM_IceBlock(k):
    """A cut block of old ice on a sledge. Something with a lamp is inside, near the face."""
    pts = []
    for z, r in ((14, 80), (30, 86), (120, 82), (150, 72)):
        for i in range(8):
            a = 45 * i + 22.5
            q = r / max(abs(math.cos(math.radians(a))), abs(math.sin(math.radians(a)))) * 0.94
            p = polar(q * k.rng.uniform(0.94, 1.02), a, z + k.rng.uniform(-5, 5))
            pts.append(p)
    pts += [(20, -14, 159), (-26, 20, 156)]
    k.hull(pts, sh=lambda p: 0.74 + 0.26 * smooth01(p.z / 150), wear=0.0, ang=20)
    for i in range(16):                                       # worn edges and white cracks through the faces
        a, b = Vector(k.rng.choice(pts)), Vector(k.rng.choice(pts))
        if 20 < (a - b).length < 90:
            k.sweep([a * 1.0, a.lerp(b, 0.5) * 1.006, b * 1.0], [0.6, 1.4, 0.5], 4, wear=1.0, sh=1.2)
    for f, m in enumerate((T(87, 0, 0), RZ(-90) @ T(87, 0, 0))):                    # what is caught in it, seen in relief on two sides
        k.ball((9, 30, 40), m @ Vector((-6, 6, 92)), 16, 10, mat="Brass", sh=0.55)
        k.torus(12, 2.2, M=m @ T(-1.5, 6, 96) @ RY(90), seg=20, sides=6, mat="Rust", sh=0.7)
        k.ball((5, 19, 19), m @ Vector((-1.6, 6, 96)), 14, 8, mat="Amber", sh=0.45)
    for s in (-1, 1):
        k.box((172, 11, 12), (0, s * 52, 6), c=2.2, mat="Wood", sh=0.9)
        k.box((174, 13, 3), (0, s * 52, 1.5), c=0.8, mat="Rust")
    for x in (-60, 0, 60):
        k.box((14, 150, 7), (x, 0, 14), c=1.4, mat="Wood", sh=k.rng.uniform(0.76, 0.95))
    rope(k, [(-20, -88, 10), (-20, -89, 60), (-18, -84, 120), (-16, -60, 154), (-14, 0, 161), (-16, 60, 154), (-18, 84, 120), (-20, 89, 60), (-20, 88, 10)], 3, 46)
    for i in range(6):
        shard(k, (*polar(76, 60 * i + 12)[:2], 4), (*polar(0.5, 60 * i + 12)[:2], 1), k.rng.uniform(14, 28), k.rng.uniform(5, 8), mat="Ice")
    k.lathe([(1, 0), (0.96, 1.6), (0, 2)], 36, M=SC(90, 90, 1), lobe=lambda a, t: 1 - 0.05 + 0.05 * math.sin(4 * a), mat="Ice", ang=70)
    k.grow = lambda p: 0.6 * smooth01((p.z - 110) / 40) + 0.5 * smooth01(1.5 * wob(p, 36, 3))


def SM_Icicles(k):
    """A curtain of icicles from a ledge."""
    k.sheet(lambda u, v: (lerp(-99, 99, v), 29 * math.sin(u * math.tau) * (0.82 + 0.18 * math.sin(v * 9 + 1)) * (1 - 0.6 * smooth01((abs(v - 0.5) - 0.38) / 0.12)),
                          -5.5 + 5.5 * math.cos(u * math.tau) * (1 - 0.5 * smooth01((abs(v - 0.5) - 0.38) / 0.12))), 14, 26, t=1.5, wrap=True, ang=80)
    for i in range(26):
        x = -92 + 184 * (i + 0.5) / 26 + k.rng.uniform(-3, 3)
        y = k.rng.uniform(-15, 15)
        q = (0.30 + 0.70 * k.rng.random() ** 1.2) * (1 - 0.45 * (abs(x) / 100) ** 2)
        if i == 12:
            q = 1.0
        icicle(k, (x, y, -6), 133 * q, 9.5 * (0.45 + 0.6 * q), seg=9)
    for i in range(18):
        icicle(k, (k.rng.uniform(-92, 92), k.rng.uniform(-22, 22), -6), k.rng.uniform(10, 34), 3.2, seg=6)
    k.grow = lambda p: 0.7 * smooth01((p.z + 26) / 24)


def SM_GlobeStand(k):
    """A globe of the drowned world: brass seas, raised lands of verdigris, rings that carry its hours."""
    R = 66
    c = Vector((0, 0, 142))
    k.lathe([(58, 0), (60, 3), (60, 10), (52, 14), (30, 20), (18, 28), (12, 44), (16, 50), (12, 56), (20, 66), (24, 70)], 36, mat="Wood", ang=45)
    for i in range(3):
        m = RZ(120 * i)
        k.sweep(curve([m @ Vector((40, 0, 14)), m @ Vector((66, 0, 12)), m @ Vector((78, 0, 4)), m @ Vector((88, 0, 5))], 10), [6, 5.4, 4.6, 6], 9, mat="Wood")
    k.ball(2 * R, c, 36, 20, sh=0.72)
    land = lambda d: smooth01((wob(d, 0.62, 5) + 0.55 * wob(d, 0.28, 9) - 0.05) / 0.10)

    def crust(d):
        return 1.0 + 0.055 * land(d) + 0.018 * land(d) * wob(d, 0.12, 3) - 0.02 * (1 - land(d))
    k.ball(2 * R, c, 62, 36, bump=crust, mat="Rust", ang=60, sh=lambda p: 0.8 + 0.2 * wob(p, 9, 2))
    tilt = T(*c) @ RX(21)
    k.torus(R * 1.012, 0.9, M=tilt, seg=60, sides=5)
    k.lathe([(R + 8, -6), (R + 15, -6), (R + 16, -5), (R + 16, 5), (R + 15, 6), (R + 8, 6), (R + 7, 5), (R + 7, -5)], 60, M=tilt @ RY(90), closed=True, ang=36)
    k.ticks(R + 11.5, 48, (5, 1.0, 0.8), 6.2, long_every=6, M=tilt @ RY(90), mat="Slate", sh=0.4)
    k.ticks(R + 11.5, 48, (5, 1.0, 0.8), -6.2, long_every=6, M=tilt @ RY(90), mat="Slate", sh=0.4)
    k.lathe([(R + 20, -5), (R + 33, -5), (R + 34, -3), (R + 34, 3), (R + 33, 5), (R + 20, 5), (R + 19, 0)], 64, c, closed=True, mat="Wood", ang=36)
    k.ring(R + 31, 9, 1.4, c + Vector((0, 0, 5.4)), 64, c=0.4)
    for i in range(4):
        a = 90 * i + 45
        k.sweep(curve([polar(18, a, 66), polar(60, a, 78), polar(88, a, 108), polar(93, a, 137)], 14), [4.4, 3.6, 3.2, 3.8], 9)
        k.ball(8, polar(93, a, 136), 10, 7)
    for s in (-1, 1):
        k.lathe([(5, 0), (6, 3), (3, 8), (4.6, 12), (0, 20)], 14, M=tilt @ aim((0, 0, s), (0, 0, s * (R + 14))))
    k.lathe([(2.6, 0), (1.6, 14)], 8, M=tilt @ T(0, 0, R + 30), mat="Steel")
    for a, b in ((40, 20), (200, 40), (310, -10)):            # lamps where cities stood
        d = Vector((math.cos(math.radians(b)) * math.cos(math.radians(a)), math.cos(math.radians(b)) * math.sin(math.radians(a)), math.sin(math.radians(b))))
        k.ball(6.4, c + d * R * 1.05, 10, 7, mat="Amber", sh=0.85)
        k.torus(5, 1, M=aim(d, c + d * R * 1.05), seg=14, sides=5)
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 40)) + 0.6 * smooth01(1.5 * wob(p, 26, 3))


def SM_AnchorFallen(k):
    """An anchor that fell through a roof and stayed, half sunk, its chain round it."""
    m = T(0, 0, 33) @ RZ(12) @ RY(-7) @ RX(13)
    k.sweep([m @ Vector((-146, 0, 0)), m @ Vector((0, 0, 0)), m @ Vector((104, 0, 0))], [8.6, 10.6, 13.6], 4 * 3, flat=0.8, up=(0, 0, 1), ang=50, wear=lambda p: 0.5 * smooth01(1.4 * wob(p, 18, 3)))
    arms = curve([(38, -96, 0), (72, -78, 0), (100, -40, 0), (110, 0, 0), (100, 40, 0), (72, 78, 0), (38, 96, 0)], 30)
    k.sweep([m @ p for p in arms], [6, 10, 13, 15, 13, 10, 6], 12, flat=0.85, ang=60)
    for s in (-1, 1):                                         # flukes
        k.hull([m @ Vector(p) for p in ((24, s * 104, 0), (76, s * 90, 27), (82, s * 86, -27), (92, s * 70, 0), (66, s * 78, 0), (70, s * 92, 24), (74, s * 90, -24), (58, s * 100, 6), (58, s * 100, -6))], ang=20)
    k.sweep([m @ Vector((-126, 0, -46)), m @ Vector((-126, 0, 0)), m @ Vector((-126, 0, 62))], [5.6, 8.4, 5.6], 12, mat="Wood")          # stock
    for z in (-28, 26, 58):
        k.lathe([(7.4, -3), (9.6, -2), (9.6, 2), (7.4, 3)], 14, M=m @ T(-126, 0, z), mat="Steel")
    k.torus(15, 4.6, M=m @ T(-154, 0, 0) @ RX(74), seg=22, sides=8)
    path = curve([m @ Vector((-154, 6, 6)), Vector((-128, 48, 22)), Vector((-84, 74, 6)), Vector((-20, 62, 6)), Vector((20, 86, 6)), Vector((88, 84, 6)), Vector((126, 46, 6))], 27)
    for i in range(26):
        a, b = path[i], path[i + 1]
        k.torus((b - a).length * 0.64, 2.8, M=aim(b - a, (a + b) / 2) @ RZ(90 * (i % 2) + 24) @ RX(90) @ SC(0.62, 1, 1), seg=12, sides=6)
    for i in range(13):                                       # broken floor pushed up round it
        a = 27.7 * i
        r = k.rng.uniform(96, 124)
        x, y, _ = polar(1, a)
        k.stone((k.rng.uniform(36, 56), k.rng.uniform(34, 50), 13), r=3, rough=1.2, chip=2.2, grid=16, M=T(x * r * 1.06, y * r * 0.70, 7) @ RZ(a) @ RY(-k.rng.uniform(8, 24)), mat="Slate", sh=k.rng.uniform(0.76, 1.0))
    k.lathe([(1, 0), (0.86, 7), (0.55, 16), (0, 20)], 36, M=SC(132, 84, 1), mat="Silt", ang=80, lobe=lambda a, t: 1 + 0.06 * math.sin(3 * a) + 0.04 * math.sin(8 * a))
    for i in range(16):
        p = m @ Vector((k.rng.uniform(-100, 90), 0, 9))
        k.barnacle(p + Vector((0, k.rng.uniform(-7, 7), 0)), (0, k.rng.uniform(-0.4, 0.4), 1), k.rng.uniform(4, 8))
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 50)) + 0.6 * smooth01(1.5 * wob(p, 24, 2))


def SM_DivingSuit(k):
    """An empty suit on its stand, facing +X. The helmet has a lamp in it that nobody lit."""
    k.lathe([(43, 0), (44, 2), (44, 7), (38, 10), (0, 10)], 32, mat="Wood", ang=40)
    k.sweep([(-10, 0, 8), (-10, 0, 150)], 3.4, 8, mat="Rust")
    for s in (-1, 1):
        k.box((34, 17, 10), (4, s * 17, 15), c=2.4, mat="Rust", sh=0.95)                       # weighted boots
        k.ball((24, 17, 14), (12, s * 17, 21), 14, 9, mat="Leather", sh=0.9)
        k.box((8, 18, 4), (18, s * 17, 22), c=1, mat="Brass")
        k.sweep(curve([(0, s * 17, 20), (2, s * 18, 46), (0, s * 15, 74), (-1, s * 11, 94)], 14), [10, 11.5, 13, 13.5], 14, mat="Linen", ang=80, sh=lambda p: 0.8 + 0.2 * math.sin(p.z * 0.55))
        k.torus(12, 2.2, M=T(1, s * 17.5, 48), seg=16, sides=6, mat="Leather")
        arm = curve([(-2, s * 23, 142), (0, s * 34, 124), (6, s * 37, 104), (12, s * 34, 88)], 14)
        k.sweep(arm, [11, 9.6, 8.6, 7.4], 12, mat="Linen", ang=80, sh=lambda p: 0.8 + 0.2 * math.sin(p.z * 0.6))
        k.lathe([(8, -4), (9, -3), (9, 3), (8, 4)], 14, M=aim(arm[-1] - arm[-2], arm[-1]), mat="Brass")
        k.ball((13, 11, 17), arm[-1] + Vector((3, 0, -10)), 12, 9, mat="Leather")
        k.ball((6, 5, 9), arm[-1] + Vector((9, -s * 4, -8)), 8, 6, mat="Leather")
    k.ball((42, 54, 78), (-2, 0, 116), 22, 15, mat="Linen", bump=lambda d: 1 + 0.03 * math.sin(d.z * 14), sh=0.95)
    k.lathe([(22, -3), (24, -2), (24, 3), (22, 4)], 24, M=T(-1, 0, 92) @ SC(0.94, 1.12, 1), mat="Leather")
    for s in (-1, 1):
        k.box((4, 17, 20), (21, s * 11, 116), c=2, mat="Rust")                                    # breast weights
        k.sweep(curve([(20, s * 12, 126), (12, s * 16, 142), (-6, s * 14, 146)], 8), 2, 6, mat="Leather")
    k.box((16, 38, 44), (-29, 0, 120), c=4, mat="Brass", sh=0.9)                                  # air box
    for y in (-10, 10):
        k.lathe([(7, 0), (7, 40), (4, 45), (0, 46)], 14, (-34, y, 98), mat="Rust")
    k.lathe([(27, 142), (30, 145), (30, 149), (24, 153), (19, 157), (19, 160)], 32, M=T(-1, 0, 0) @ SC(0.92, 1.08, 1), ang=40)
    bolts(k, T(-1, 0, 149), 25.5, 10, 2, 3)
    h = Vector((0, 0, 178))
    k.ball((44, 42, 44), h, 32, 20, sh=1.0)
    for a, e, r in ((0, 0, 13), (64, 4, 9), (-64, 4, 9), (0, 58, 8)):
        d = Vector((math.cos(math.radians(e)) * math.cos(math.radians(a)), math.cos(math.radians(e)) * math.sin(math.radians(a)), math.sin(math.radians(e))))
        m = aim(d, h + d * 18.4)
        k.lathe([(r, -2), (r + 2, 0), (r + 2, 4), (r - 1, 5.4), (r - 2, 3)], 22, M=m, mat="Rust" if a else "Brass", ang=36)
        k.lathe([(r - 1, 2.4), (0, 4.4)], 18, M=m, mat="Amber", sh=0.5)
        bolts(k, m @ T(0, 0, 4), r + 0.6, 6, 1.2, 2)
        for q in range(2 if r > 8 else 1):
            k.sweep([m @ Vector(polar(r, 90 * q + 45, 5)), m @ Vector((0, 0, 7)), m @ Vector(polar(-r, 90 * q + 45, 5))], 0.8, 5, mat="Rust")
    k.lathe([(5, 0), (5, 4), (2, 5), (0, 5)], 12, (-4, 0, 196), mat="Steel")
    pipe(k, [(-17, -8, 188), (-34, -14, 190), (-42, -14, 166), (-36, -10, 142)], 3, 9, 18, mat="Leather")
    beam(k, (20, 40, 6), (16, 38, 168), 3.6, 3.6)              # a boathook leaning on it
    k.sweep(curve([(16, 38, 166), (15, 38, 176), (20, 38, 181), (25, 38, 174)], 8), [2, 1.8, 0.9], 6, mat="Steel")
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 50)) + 0.6 * smooth01(1.5 * wob(p, 20, 3))


def SM_OrganPipes(k):
    """A water organ facing +X: ranks of brass pipes over a keyboard for one."""
    k.box((66, 356, 14), (-10, 0, 7), c=2.4, mat="Wood", sh=0.8)
    k.box((56, 348, 74), (-14, 0, 48), c=2.4, mat="Wood", sh=0.9)
    for i in range(6):
        y = -145 + 58 * i
        if abs(y) > 40:
            k.box((4, 48, 56), (15, y, 48), c=1.6, mat="Wood")
            k.box((3, 34, 42), (17.4, y, 48), c=1.4, mat="Rust", sh=0.9)
            for z in range(3):
                k.sweep([(19.2, y - 13 + 26 * q / 8, 38 + 10 * z + 2.4 * math.sin(q * 0.8 + z)) for q in range(9)], 0.9, 5)
    k.box((40, 104, 8), (24, 0, 76), c=1.8, mat="Wood")
    k.box((26, 100, 3), (28, 0, 81), c=0.6, mat="Slate", sh=0.4)
    for i in range(21):
        k.box((22, 4.1, 3.4), (30 - (0.0 if i != 8 else 0), -45 + 4.5 * i, 83.4 - (1.6 if i in (8, 13) else 0)), c=0.6, mat="Bone")
        if i % 7 in (0, 1, 3, 4, 5) and i < 20:
            k.box((13, 2.4, 4), (24, -42.8 + 4.5 * i, 86), c=0.5, mat="Slate", sh=0.4)
    for s in (-1, 1):
        k.box((42, 9, 20), (24, s * 55, 80), c=2.2, mat="Wood")
        k.lathe([(5, 0), (6, 3), (4, 10), (5.5, 30), (4, 58), (6, 68), (6, 72)], 12, (36, s * 50, 0), mat="Wood", ang=50)
        for j in range(4):
            k.lathe([(2, 0), (3.4, 5), (2.6, 7), (0, 7.6)], 10, M=T(15, s * (62 + 9 * j), 92) @ RY(90), mat="Shell")
    for i in range(5):                                        # pedals
        k.box((26, 7, 4), M=T(32, -26 + 13 * i, 12) @ RY(-10), c=1, mat="Wood", sh=0.95)
    k.box((58, 356, 8), (-13, 0, 89), c=2, mat="Wood")
    k.box((4, 350, 6), (16, 0, 97), c=1, mat="Brass", sh=0.9)
    n = 25
    for i in range(n):                                        # front rank, tallest at both ends and in the middle
        y = -168 + 336 * i / (n - 1)
        u = abs(i - (n - 1) / 2) / ((n - 1) / 2)
        h = 120 + 118 * max(math.exp(-(u / 0.30) ** 2), smooth01((u - 0.45) / 0.55) * 0.86)
        r = lerp(5.0, 7.2, (h - 110) / 130)
        x = 2 + 5 * math.cos(u * math.pi) * (1 if u < 0.5 else 0.4)
        k.lathe([(r * 0.35, 0), (r, 22), (r * 1.0, h - 2), (r * 1.06, h), (r * 0.86, h), (r * 0.86, h - 9), (0, h - 10)], 14, (x, y, 92), ang=36, sh=k.rng.uniform(0.82, 1.0))
        m = T(x + r * 0.86, y, 92 + 27)
        k.box((2.6, r * 1.3, 4.6), M=m @ RY(-14), c=0.4, mat="Slate", sh=0.18)                      # mouth
        k.box((1.4, r * 1.5, 5), M=m @ T(0.6, 0, 5) @ RY(12), c=0.4)
    for i in range(12):                                       # back rank
        y = -158 + 28.7 * i
        h = 150 + 40 * math.sin(i * 1.3) + 26 * (i % 2)
        k.lathe([(8, 0), (8, h), (6.6, h), (6.6, h - 8), (0, h - 9)], 12, (-26, y, 92), mat="Rust", ang=36, sh=0.85)
    for z in (156, 208):
        k.box((5, 344, 7), (-6, 0, z), c=1.4, mat="Wood")
    for s in (-1, 1):
        k.lathe([(10, 88), (11, 92), (7, 100), (8, 250), (7, 296), (11, 304), (11, 310), (5, 318), (8, 326), (0, 340)], 14, (-8, s * 174, 0), mat="Wood", ang=50)
        k.sweep(curve([(-34, s * 150, 60), (-42, s * 150, 80), (-42, s * 120, 120), (-38, s * 60, 130)], 12), 6, 10, mat="Rust")
    k.box((10, 60, 30), M=T(20, 0, 104) @ RY(-18), c=1.4, mat="Wood")                              # music stand
    page(k, T(26.5, -13, 106) @ RY(72) @ RZ(90), 24, 30, 0.6)
    page(k, T(26.5, 13, 106) @ RY(72) @ RZ(90), 24, 30, 0.6)
    hold(k, 180)
    k.grow = lambda p: 0.75 * (1 - smooth01(p.z / 70)) + 0.45 * smooth01(1.5 * wob(p, 40, 3))


def toothed(k, m, r, teeth, t=10.0, spokes=6, mat="Brass", hub="Steel", solid=False, sh=1.0):
    """A cast wheel with real teeth, a moulded rim and tapering spokes."""
    d = min(r * 0.13, math.tau * r / teeth * 0.62)
    out = []
    for i in range(teeth):
        a = 360 / teeth
        for f, q in ((-0.27, r - d), (-0.15, r), (0.15, r), (0.27, r - d)):
            out.append(polar(q, a * (i + f)))
    inner = r - d - max(6.0, r * 0.10)
    verts, faces = [], []
    n = len(out)
    for z in (-t / 2, t / 2):
        verts += [(p[0], p[1], z) for p in out]
        verts += [polar(inner, 360 * i / n - 360 / teeth * 0.27, z) for i in range(n)]
    for i in range(n):
        j = (i + 1) % n
        faces += [(i, j, 2 * n + j, 2 * n + i), (n + j, n + i, 3 * n + i, 3 * n + j), (n + i, n + j, j, i), (2 * n + i, 2 * n + j, 3 * n + j, 3 * n + i)]
    k.put(verts, faces, M=m, mat=mat, ang=25, sh=sh)
    k.torus(inner + 1, t * 0.26, M=m @ T(0, 0, t / 2), seg=max(20, teeth), sides=6, mat=mat, sh=sh)
    if solid:
        k.lathe([(inner + 1, -t * 0.2), (inner + 1, t * 0.2), (0, t * 0.24)], 28, M=m, mat=mat, sh=0.8 * sh)
    for i in range(spokes):
        k.sweep([polar(r * 0.12, 360 * i / spokes), polar(inner + 1, 360 * i / spokes)], [r * 0.075 + 1.2, r * 0.05 + 1], 8, M=m, flat=0.6, mat=mat, sh=sh)
    k.lathe([(r * 0.19, -t * 0.7), (r * 0.2, t * 0.6), (r * 0.14, t * 0.9), (0, t)], 18, M=m, mat=hub, ang=36)


def SM_Gears(k):
    """A stand of clockwork against a wall, facing +X. It could run."""
    for y in (-140, 0, 140):
        k.box((16, 18, 312), (-18, y, 156), c=2.6, mat="Rust", sh=0.92)
        rivets(k, [(-10, y, z) for z in range(20, 310, 28)], (1, 0, 0), 2.2, mat="Steel", seg=6)
    for z, w in ((8, 340), (150, 300), (308, 330)):
        k.box((20, w, 16), (-16, 0, z), c=2.4, mat="Rust")
    def face(y, z, x=6):
        return T(x, y, z) @ RY(90)
    toothed(k, face(-52, 196, 2) @ RZ(3), 104, 48, 12, 8)
    toothed(k, face(82, 236, 2) @ RZ(6), 44, 20, 12, 5, mat="Rust")
    toothed(k, face(78, 118, 8), 74, 34, 11, 6)
    toothed(k, face(-46, 60, 8) @ RZ(4), 52, 24, 11, 5, mat="Rust")
    toothed(k, face(40, 40, 16), 34, 16, 9, 4)
    toothed(k, face(-52, 196, 19), 40, 18, 9, 5, mat="Rust", hub="Brass")
    toothed(k, face(128, 60, 4), 40, 18, 10, 4)
    toothed(k, face(-138, 44, 2) @ RZ(8), 32, 14, 10, 4)
    toothed(k, face(140, 270, 2), 28, 13, 9, 4, solid=True)
    for y, z in ((-52, 196), (82, 236), (78, 118), (-46, 60), (40, 40), (128, 60), (-138, 44), (140, 270)):
        k.lathe([(6, -24), (6, 24), (3, 27), (0, 27)], 12, M=face(y, z, 0), mat="Steel")
        k.box((8, 26, 26), (-9, y, z), c=2.4, mat="Rust", sh=0.85)
    k.lathe([(17, -3), (18, 0), (17, 4), (0, 5)], 24, M=face(-52, 196, 26), mat="Brass")
    k.lathe([(11, 4), (0, 6)], 18, M=face(-52, 196, 27), mat="Amber", sh=0.5)
    pend = [(24, 0, 150), (24, 4, 84), (24, 10, 34)]          # a pendulum, stopped off centre
    k.sweep(pend, 2, 7, mat="Steel")
    k.lathe([(0, -5), (15, -3.6), (18, 0), (15, 3.6), (0, 5)], 24, M=T(23, 11, 28) @ RY(90), mat="Brass")
    k.box((56, 336, 4), (0, 0, 2), c=1, mat="Rust", sh=0.7)
    hold(k, 170)
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 60)) + 0.5 * smooth01(1.5 * wob(p, 40, 3))


# ---------------------------------------------------------------- Hazards of the new regions

def SM_HazardInkHand(k):
    """A hand of ink that comes up out of the floor: long fingers, still dripping, palm towards +X."""
    k.lathe([(1, 0), (0.95, 2), (0.72, 6), (0.44, 14), (0.3, 24)], 36, M=SC(59, 59, 1), ang=80, lobe=lambda a, t: 1 + (0.09 * math.sin(3 * a + 1) + 0.06 * math.sin(7 * a)) * (1 - t))
    k.sweep(curve([(-2, 0, 12), (-8, 2, 40), (-8, 1, 66), (-2, 0, 84)], 16), [19, 13, 11.5, 14], 16, ang=80, sh=1.0, flat=0.9)
    lump(k, (24, 46, 44), (3, 0, 96), 3, bumps=0.08, seg=20, rows=14)
    fingers = (                                               # root, bend, bend, tip, thickness
        ((-1, -12, 98), (10, -27, 130), (30, -29, 144), (47, -26, 134), 6.4),
        ((-1, -5, 98), (6, -10, 142), (26, -11, 163), (48, -10, 156), 7.0),
        ((-1, 5, 98), (5, 8, 144), (24, 9, 167), (47, 9, 162), 7.0),
        ((-1, 12, 98), (8, 25, 132), (27, 28, 150), (45, 26, 146), 6.2),
        ((0, -9, 86), (22, -38, 94), (38, -40, 104), (49, -31, 112), 7.2))
    for a, b, c, d, r in fingers:
        path = curve([a, b, c, d], 21)
        k.sweep(path, lambda t, r=r: r * (1.12 - 0.62 * t ** 1.6 + 0.20 * math.exp(-((t - 0.36) / 0.07) ** 2) + 0.18 * math.exp(-((t - 0.69) / 0.06) ** 2)), 12, ang=80, tip=True)
        k.lathe([(0, -k.rng.uniform(9, 17)), (1.8, -5), (1.0, 0), (0.4, 2)], 7, path[13] - Vector((0, 0, r * 0.7)), ang=80)
    for i in range(7):                                        # runs back to the pool
        a = 51 * i + 14
        p = polar(k.rng.uniform(11, 14), a, k.rng.uniform(44, 70))
        k.sweep(curve([(p[0] - 7, p[1], p[2]), (p[0] * 1.3 - 5, p[1] * 1.3, p[2] * 0.6), (p[0] * 1.9, p[1] * 1.9, 12)], 9), [2.0, 2.8, 4.4], 7, ang=80)
    for i in range(6):
        p = polar(k.rng.uniform(36, 52), 60 * i + 25, 1)
        k.ball((10, 8, 5), p, 10, 6)


def SM_HazardIce(k):
    """Clear ice, thin as a plate: smooth in the middle, white along its edge."""
    def edge(a):
        return 1 - 0.05 + 0.032 * math.sin(3 * a + 0.6) + 0.022 * math.sin(7 * a + 2) + 0.012 * math.sin(17 * a)
    k.lathe([(190, 0), (187.5, 1.4), (181, 2.2), (175, 2.0)] + [(175 - 17.5 * i, 2.0 + 0.08 * i) for i in range(1, 11)], 56, ang=80, lobe=lambda a, t: edge(a),
            sh=lambda p: 0.80 + 0.2 * smooth01((math.hypot(p.x, p.y) - 120) / 60), wear=lambda p: smooth01((math.hypot(p.x, p.y) - 164) / 14))
    k.rng.seed(5)
    for i in range(5):                                        # cracks from one blow
        a = 72 * i + k.rng.uniform(-18, 18)
        p = [Vector((30, -24, 3.0))]
        for j in range(6):
            a += k.rng.uniform(-26, 26)
            p.append(p[-1] + Vector(polar(k.rng.uniform(16, 26), a)) + Vector((0, 0, -0.08)))
        k.sweep(p, [1.1, 0.9, 0.3], 4, wear=1.0, sh=1.25)
        if i % 2 == 0:
            q = p[3]
            k.sweep([q, q + Vector(polar(22, a + 60)), q + Vector(polar(44, a + 40))], [0.7, 0.2], 4, wear=1.0, sh=1.25)
    for i in range(14):                                       # bubbles under the skin
        p = polar(k.rng.uniform(30, 150), k.rng.uniform(0, 360), 2.7)
        k.lathe([(1, 0), (0.7, 0.4), (0, 0.5)], 9, M=T(*p) @ SC(k.rng.uniform(3, 7), k.rng.uniform(3, 6), 1), sh=1.2, wear=0.7)
    for i in range(22):                                       # a ridge of rime in places
        a = 360 / 22 * i + k.rng.uniform(-6, 6)
        r = 178 * edge(math.radians(a))
        k.rock((k.rng.uniform(8, 16), k.rng.uniform(7, 12), 3.0), (*polar(r, a)[:2], 1.5), n=9, wear=0.8)
    k.box((1, 1, 1), (0, 0, 3.5), c=0)
    k.grow = lambda p: 0.8 * smooth01((math.hypot(p.x, p.y) - 150) / 30)


def SM_HazardIcicle(k):
    """One great icicle with smaller ones round its root. It hangs by a neck that looks thin, and is."""
    k.lathe([(0, -200), (1.6, -186), (4.4, -156), (7.4, -122), (10.2, -92), (14, -62), (17.4, -45), (15.6, -33), (12, -23), (14.4, -15), (22, -9), (29, -4), (30, -1), (28, 0)], 20, ang=80,
            lobe=lambda a, t: 1 + 0.07 * math.sin(3 * a + 5 * t) + 0.04 * math.sin(7 * a), sh=lambda p: 0.74 + 0.26 * smooth01(-p.z / 150), wear=lambda p: 0.7 * smooth01((-p.z - 120) / 60))
    for i in range(4):                                        # ridges down the shaft
        a = 90 * i + 20
        k.sweep([polar(15.4, a, -40), polar(11.4, a + 14, -86), polar(6.6, a + 26, -132), polar(2.4, a + 34, -172)], [2.4, 2.2, 1.4, 0.4], 6, wear=0.9)
    for i in range(9):
        q = 0.3 + 0.7 * k.rng.random()
        icicle(k, polar(k.rng.uniform(17, 25), 40 * i, -5), 74 * q, 5.4 * (0.6 + 0.5 * q), seg=8)
    k.grow = lambda p: 0.8 * smooth01((p.z + 30) / 24)


# ---------------------------------------------------------------- The Clockwright's machines

def key(k, m, r=9.0, mat="Brass"):
    """The winding key every machine carries. Shaft along +Z of m."""
    k.lathe([(r * 0.2, 0), (r * 0.2, r * 1.1), (r * 0.32, r * 1.15), (r * 0.32, r * 1.4), (0, r * 1.45)], 9, M=m, mat=mat)
    for s in (-1, 1):
        k.torus(r * 0.46, r * 0.15, M=m @ T(s * r * 0.52, 0, r * 1.7) @ RX(90), seg=16, sides=6, mat=mat)


def spring(k, a, b, r, turns=5, t=1.0, mat="Steel", seg=8):
    a, b = Vector(a), Vector(b)
    m = aim(b - a, a)
    n = turns * seg
    k.sweep([m @ Vector(polar(r, 360 * i / seg, (b - a).length * i / n)) for i in range(n + 1)], t, 5, mat=mat)


def SM_MachTurretBase(k):
    """Folding tripod with a spring drum and a turntable on top."""
    for i in range(3):
        a = 120 * i + 60
        m = RZ(a)
        k.box((5, 9, 44), M=m @ T(20, 0, 24) @ RY(-32), c=1.2, mat="Steel")
        k.box((3, 5, 40), M=m @ T(23, 0, 23) @ RY(-32), c=0.8)
        k.box((13, 13, 4), M=m @ T(31, 0, 2), c=1.4, mat="Rust")
        k.lathe([(3.4, -6), (3.4, 6)], 10, M=m @ T(31.4, 0, 6) @ RX(90))
        k.lathe([(4, -6.4), (4, 6.4)], 12, M=m @ T(11, 0, 42) @ RX(90))
        k.sweep([m @ Vector((18, 0, 22)), (0, 0, 18)], 1.5, 6, mat="Steel")
    k.lathe([(4, 12), (6, 15), (6, 21), (4, 24), (4, 34), (13, 38), (15, 40), (15, 48), (12, 50)], 24, ang=40)
    spring(k, (0, 0, 22), (0, 0, 38), 7, 4, 1.1)
    k.lathe([(19, 50), (21, 51.4), (21, 55), (18, 57), (12, 57), (12, 60), (0, 60)], 32, mat="Steel", ang=36)
    k.gear(24, 28, 3, (0, 0, 50), hole=0.5, spokes=0)
    key(k, T(0, 14, 44) @ RX(-90), 8)


def SM_MachTurretHead(k):
    """Twin barrels to +X, a round eye above them, a belt drum at the side and the key behind."""
    k.box((38, 24, 22), (-12, 0, -2), c=3.4)
    k.box((26, 27, 14), (-14, 0, 0), c=2.4, mat="Brass")
    k.lathe([(9, -22), (10, -21), (10, -16), (8, -14)], 20, mat="Brass", M=T(-8, 0, 0))
    for s in (-1, 1):
        m = T(4, s * 7.6, -4) @ RY(90)
        k.lathe([(5.4, -4), (5.4, 8), (4, 9), (3.6, 34), (5.0, 35), (5.0, 41), (4, 41), (2.6, 40), (2.6, 30), (0, 29)], 16, M=m, ang=36)
        for z in (13, 18, 23, 28):
            k.torus(4.6, 1.0, M=m @ T(0, 0, z), seg=16, sides=5, mat="Brass")
        k.lathe([(2.5, 31), (0, 31.4)], 12, M=m, mat="Amber", sh=0.9)
    k.box((16, 6, 5), (10, 0, -10), c=1, mat="Rust")
    e = T(2, 0, 12) @ RY(90)                                  # eye
    k.lathe([(0, -13), (7, -12), (9, -6), (9, 4), (10.4, 5), (10.4, 8), (8, 9), (7, 6)], 24, M=e, mat="Brass", ang=36)
    k.lathe([(7.4, 5.4), (4, 8.4), (0, 9.4)], 18, M=e, mat="Amber", sh=1.0)
    k.plate(arc_band(9.6, 13, 15, 165, 12), 6, M=e @ T(0, 0, 9) @ RZ(90), c=0.8, mat="Steel")       # brow
    k.lathe([(0, -4), (11, -4), (12, -3), (12, 3), (11, 4), (0, 4)], 22, M=T(-12, 18, 0) @ RX(90), mat="Rust", ang=36)
    k.ticks(8.6, 8, (3.4, 2, 1), 0, M=T(-12, 22.2, 0) @ RX(-90), mat="Brass")
    k.lathe([(4, 0), (5, 1), (3, 4), (0, 5)], 12, M=T(-12, 22, 0) @ RX(-90), mat="Brass")
    k.lathe([(6, 0), (6, 5), (0, 6)], 14, M=T(-12, -12, 0) @ RX(90), mat="Brass")
    spring(k, (-26, -7, 9), (-8, -7, 10), 3, 5, 0.7)
    key(k, T(-31, 0, 2) @ RY(-90), 8.4)


def SM_MachMouse(k):
    """A brass mouse with a bell inside. Runs, then regrets it."""
    k.sheet(lambda u, v: (lerp(-15, 13, v), lerp(9.4, 9.4, v) * math.sin(math.pi * (0.10 + 0.84 * (1 - v) ** 0.85)) ** 0.62 * math.cos(u * math.tau) * 1.06,
                          10.5 + (9.6 if math.sin(u * math.tau) > 0 else 6.4) * math.sin(math.pi * (0.10 + 0.84 * (1 - v) ** 0.85)) ** 0.62 * math.sin(u * math.tau)), 26, 14, t=0.7, wrap=True, ang=80)
    for i, x in enumerate((-9, -3, 3)):                       # plates of its back
        r = 9.4 * math.sin(math.pi * (0.10 + 0.84 * (1 - (x + 15) / 28) ** 0.85)) ** 0.62
        k.sweep([(x, r * 1.1 * math.cos(math.pi * j / 12), 10.7 + r * 1.06 * math.sin(math.pi * j / 12)) for j in range(13)], 0.7, 5, mat="Rust")
    k.ball((9, 8, 8), (13, 0, 10), 14, 10)
    k.ball(3.4, (18, 0, 9.6), 9, 7, mat="Coral")
    for s in (-1, 1):
        k.lathe([(5.0, -0.7), (5.4, 0), (5.0, 0.8), (3, 0.2), (0, 0)], 16, M=T(10.6, s * 6.4, 18) @ RZ(s * 24) @ RY(76), mat="Steel")
        k.ball(2.8, (15.4, s * 3.3, 12.4), 9, 7, mat="Amber", sh=1.0)
        for j in range(2):
            k.sweep([(17, s * 1.4, 9.4), (21, s * (6 + 2 * j), 10.6 + 2 * j)], [0.4, 0.2], 4, mat="Steel")
        k.lathe([(4.6, -1.6), (5.6, -1), (5.6, 1), (4.6, 1.6), (0, 2)], 16, M=T(-5, s * 9, 5.6) @ RX(90), mat="Steel")
        k.lathe([(2.4, -1.2), (3, 0), (2.4, 1.2), (0, 1.4)], 12, M=T(9, s * 6.4, 3) @ RX(90), mat="Steel")
    key(k, T(-3, 0, 19.4), 3.0)
    spring(k, (-15, 0, 9), (-22, 0, 14), 1.6, 5, 0.5)
    k.ball(2.4, (-22, 0, 14.4), 8, 6, mat="Rust")
    k.box((1, 1, 0.4), (0, 0, 0.2), c=0, mat="Steel")


def SM_MachCoilPost(k):
    """A post with a copper coil and a bright ball that the arc jumps from."""
    for i in range(3):
        m = RZ(120 * i)
        k.sweep(curve([m @ Vector((5, 0, 24)), m @ Vector((14, 0, 14)), m @ Vector((23, 0, 2))], 8), [3, 2.6, 2.2], 8, mat="Steel")
        k.lathe([(0, -2), (4, -1.4), (4.6, 1), (2, 3)], 10, M=m @ T(20.4, 0, 2), mat="Rust")
    k.lathe([(5, 14), (12, 18), (14, 21), (14, 32), (11, 36), (7, 38)], 24, ang=40)
    k.lathe([(5, 36), (5, 128)], 14, mat="Slate", sh=0.8, ang=50)
    turns = 12
    seg = 14
    k.sweep([polar(9.4 - 2.2 * i / (turns * seg), 360 * i / seg, 46 + 66 * i / (turns * seg)) for i in range(turns * seg + 1)], 2.1, 6, mat="Rust", sh=1.15)
    for z in (42, 116):
        k.lathe([(4, -3), (13, -2.4), (14, 0), (13, 2.4), (4, 3)], 24, (0, 0, z), mat="Slate", ang=40)
        k.torus(13.6, 1.2, (0, 0, z), seg=24, sides=6)
    for i in range(3):
        k.sweep([polar(12, 120 * i + 30, 42), polar(12, 120 * i + 30, 116)], 0.9, 6)
    k.lathe([(9, 118), (6, 124), (4, 130), (8, 134), (4, 138), (3, 146)], 18, ang=50)
    k.ball(21, (0, 0, 155), 20, 14, mat="Teal", sh=1.1)
    for i in range(3):
        k.sweep(curve([polar(4, 120 * i, 138), polar(13, 120 * i, 148), polar(12.4, 120 * i, 160), polar(3, 120 * i, 168)], 11), 1.2, 6)
    k.lathe([(3.4, 166), (2, 168), (0, 170)], 10)
    key(k, T(12, 0, 27) @ RY(90), 7)
    gauge(k, RZ(180) @ T(13.4, 0, 27) @ RY(90), 5)


def SM_MachEngineBody(k):
    """The walking engine's trunk: a small boiler with a furnace for a face (+X), a chimney and shoulders."""
    k.lathe([(0, -34), (20, -33), (30, -27), (33, -18), (33, 14), (29, 24), (18, 31), (0, 33)], 32, ang=50)
    for z in (-19, 0, 15):
        k.lathe([(33, -2), (35.4, -1.4), (35.4, 1.4), (33, 2)], 32, (0, 0, z), mat="Rust", ang=36)
        for i in range(16):
            p = polar(35.4, 22.5 * i + 11, z)
            k.rivet(p, (p[0], p[1], 0), 1.6, mat="Steel", seg=6)
    f = T(31, 0, -4) @ RY(90)                                 # furnace mouth with a grille
    k.lathe([(17, -4), (19, 2), (17, 7), (14, 7), (13, 2)], 26, M=f, mat="Steel", ang=36)
    k.lathe([(13.6, 2.4), (0, 3.4)], 22, M=f, mat="Amber", sh=0.95)
    for i in range(5):
        y = -10 + 5 * i
        h = 2 * math.sqrt(max(1, 14.4 ** 2 - y * y))
        k.box((2.2, 2.0, h), (38, y, -4), c=0.5, mat="Steel")
    for s in (-1, 1):
        k.ball(9.4, (28.6, s * 9.6, 19.4), 12, 9, mat="Amber", sh=1.0)                                # eyes over the mouth
        k.lathe([(4.4, -2), (6.2, 0), (6.2, 2), (4.6, 3)], 16, closed=True, M=aim((1, s * 0.25, 0.3), (28.6, s * 9.8, 19.4)), mat="Steel")
        k.ball((22, 14, 24), (0, s * 32, 8), 16, 11, mat="Steel")                                # shoulders
        k.lathe([(8, -3), (9, 0), (7, 4), (0, 5)], 16, M=T(0, s * 35, 8) @ RX(-90 * s))
        pipe(k, [(-16, s * 20, 22), (-26, s * 24, 30), (-34, s * 20, 20), (-34, s * 16, -10)], 3.2, 10, 16, mat="Rust")
        k.lathe([(9, -34), (10, -36), (10, -42), (7, -45), (0, -45)], 16, (0, s * 16, 0), mat="Steel")            # hips
    k.lathe([(9, 26), (9, 38), (12, 40), (12, 45), (9.6, 45), (9.6, 40), (0, 38)], 20, (-10, 0, 0), mat="Rust", ang=36)
    k.lathe([(6, 0), (7, 1), (4, 6), (0, 7)], 12, (10, 0, 30), mat="Steel")
    gauge(k, T(14, -29, 12) @ RZ(-64) @ RY(90), 6.4)
    key(k, T(-34, 0, 2) @ RY(-90), 8)


def SM_MachEngineLeg(k):
    """Leg, hangs from its hip: a piston, a knee and a broad foot to +X."""
    k.ball((15, 15, 15), (0, 0, -8), 16, 11)
    k.lathe([(5.6, -34), (6.6, -32), (6.6, -16), (5, -13)], 16, ang=40)
    k.lathe([(3.6, -58), (3.6, -32)], 12, ang=50)
    k.torus(6.4, 1.2, (0, 0, -31), seg=16, sides=6, mat="Brass")
    k.torus(6.4, 1.2, (0, 0, -18), seg=16, sides=6, mat="Brass")
    for s in (-1, 1):
        k.box((3.4, 2.6, 42), (-4, s * 6.6, -36), c=0.8, mat="Rust")
        k.lathe([(3.2, 0), (3.2, 2), (0, 3)], 10, M=T(-4, s * 7.6, -52) @ RX(-90 * s), mat="Brass")
    spring(k, (-7, 0, -20), (-6, 0, -52), 2.6, 7, 0.7)
    k.lathe([(6, -4), (7, -3), (7, 3), (6, 4)], 14, M=T(0, 0, -58) @ RX(90), mat="Brass")
    k.box((24, 20, 6), (0, 0, -65), c=2.2, mat="Rust")
    for y in (-7, 0, 7):
        k.box((8, 5.4, 6), (8, y, -67), c=1.4)
    k.box((22, 21, 2.4), (-1, 0, -68.8), c=0.6, mat="Leather", sh=0.7)
    k.box((1, 1, 1), (0, 0, -0.5), c=0)


def SM_MachEngineArm(k):
    """Arm, hangs from its shoulder: a sleeve, a rod and a hammer of a fist."""
    k.ball((16, 16, 16), (0, 0, -8), 16, 11, mat="Brass")
    k.lathe([(6, -34), (7.4, -32), (7.4, -17), (5.6, -14)], 16, ang=40)
    for z in (-20, -30):
        k.torus(7.2, 1.1, (0, 0, z), seg=16, sides=6, mat="Brass")
    k.lathe([(4, -52), (4, -33)], 12, ang=50)
    k.sweep([(-8, 0, -18), (-10, 0, -36), (-6, 0, -52)], 1.6, 7, mat="Rust")
    k.lathe([(6, -4.4), (7, -3), (7, 3), (6, 4.4)], 14, M=T(0, 0, -52) @ RX(90), mat="Brass")
    k.box((23, 24, 18), (1, 0, -65), c=4)
    k.box((25, 26, 5), (1, 0, -61), c=1.6, mat="Rust")
    for i in range(4):
        k.box((8, 5.2, 9), (9.6, -8.6 + 5.8 * i, -71), c=1.8, sh=k.rng.uniform(0.86, 1.0))
    for y in (-8, 8):
        k.rivet((-10.8, y, -66), (-1, 0, 0), 2, mat="Brass", seg=6)
    k.box((1, 1, 1), (0, 0, -0.5), c=0)


def SM_MachMagnet(k):
    """A horseshoe magnet on a crank stand, poles up, a cold light held between them."""
    k.lathe([(38, 0), (40, 2), (40, 7), (34, 10), (22, 13), (16, 18), (12, 30)], 36, mat="Rust", ang=40)
    bolts(k, T(0, 0, 9), 34, 8, 2.2, 4, "Brass")
    k.lathe([(9, 26), (9, 42), (14, 45), (14, 52)], 20, mat="Brass", ang=45)
    path = [(0, 26 * math.cos(math.pi * (1 + i / 14)), 72 + 26 * math.sin(math.pi * (1 + i / 14))) for i in range(15)]
    path = [(0, -26, 100)] + path + [(0, 26, 100)]
    k.sweep(path, 1.0, section=[(-9, -7), (-7, -9), (7, -9), (9, -7), (9, 7), (7, 9), (-7, 9), (-9, 7)], up=(1, 0, 0), ang=30)
    for s in (-1, 1):
        k.box((21, 21, 15), (0, s * 26, 102), c=2.4, mat="Coral", sh=1.3)
        k.box((22, 22, 3), (0, s * 26, 92), c=0.8, mat="Brass")
    for z in range(7):                                        # winding round the yoke
        a = math.pi * (1 + (z + 4) / 14)
        p = Vector((0, 26 * math.cos(a), 72 + 26 * math.sin(a)))
        k.torus(12.6, 2.4, M=aim((0, -math.sin(a), math.cos(a)), p), seg=16, sides=6, mat="Rust", sh=1.1)
    k.ball(15, (0, 0, 98), 16, 11, mat="Teal", sh=1.0)
    k.torus(12, 0.9, M=T(0, 0, 98) @ RX(64), seg=22, sides=5, mat="Brass")
    k.torus(12, 0.9, M=T(0, 0, 98) @ RX(-64), seg=22, sides=5, mat="Brass")
    m = T(12, 0, 36) @ RY(90)                                 # crank
    k.lathe([(4, -4), (4, 14)], 10, M=m, mat="Steel")
    k.gear(12, 14, 4, M=m @ T(0, 0, 4), mat="Brass")
    k.box((4, 18, 4), M=m @ T(0, 7, 15) @ RY(90), c=1)
    k.lathe([(2.4, 0), (3, 6), (2.4, 10), (0, 11)], 10, M=m @ T(0, 15, 15), mat="Wood")


def SM_MachPlanet(k):
    """A planet of the great orrery: brass, banded, with a tilted ring of hours."""
    k.ball(43, (0, 0, 0), 32, 20, sh=1.0)
    for lat in (-32, -8, 14, 36):
        r = 21.6 * math.cos(math.radians(lat))
        z = 21.6 * math.sin(math.radians(lat))
        k.lathe([(r * 0.98, -2.2), (r * 1.03 + 0.4, -1.4), (r * 1.03 + 0.4, 1.4), (r * 0.98, 2.2)], 32, (0, 0, z), mat="Rust" if lat in (-32, 14) else "Steel", ang=36)
    for i, (a, b) in enumerate(((20, 2), (140, -20), (260, 25), (80, 46), (200, -44))):
        d = Vector((math.cos(math.radians(b)) * math.cos(math.radians(a)), math.cos(math.radians(b)) * math.sin(math.radians(a)), math.sin(math.radians(b))))
        k.lathe([(4.6, -2), (5.4, 0.6), (4, 1.6), (3.4, 0.2)], 14, M=aim(d, d * 21.4), ang=40)
        k.ball(6, d * 21, 10, 7, mat="Teal", sh=1.1)
    m = RX(24) @ RY(10)
    k.lathe([(25.4, -1.2), (28.6, -1.2), (29.6, -0.4), (29.6, 0.4), (28.6, 1.2), (25.4, 1.2)], 48, M=m, closed=True, ang=30)
    k.ticks(27.2, 24, (2.4, 0.7, 0.5), 1.3, long_every=6, M=m, mat="Slate", sh=0.4)
    for s in (-1, 1):
        k.lathe([(4.4, 20), (5, 21), (3, 24), (3, 27), (1.6, 30), (0, 30)], 12, M=RX(0 if s > 0 else 180), mat="Steel")
        k.sweep([m @ Vector((s * 21, 0, 0)), m @ Vector((s * 26, 0, 0))], 1.6, 6, mat="Steel")


# ---------------------------------------------------------------- The Wickblade's thrown things

def SM_FxLamp(k):
    """A thrown lamp: fat glass in a wire cage, a wick burning at the neck."""
    k.ball((33, 33, 28), (0, 0, -3), 24, 15, sh=0.8)
    k.lathe([(11, -20), (13, -19), (13, -16), (9, -15), (0, -15)], 18, mat="Brass", ang=36)
    k.lathe([(8, 9), (9.6, 10), (9.6, 13), (6, 14.4), (5, 17), (0, 17)], 16, mat="Brass", ang=36)
    for i in range(6):
        a = 60 * i
        k.sweep(curve([polar(11, a, -17), polar(19, a, -10), polar(20, a, 0), polar(9, a, 11)], 10), 1.0, 6, mat="Rust")
    k.torus(19.6, 0.9, (0, 0, -4), seg=26, sides=5, mat="Rust")
    k.sweep(curve([(-8, 0, 12), (-14, 0, 17), (0, 0, 20), (14, 0, 17), (8, 0, 12)], 13), 1.0, 6, mat="Rust")
    k.sweep(curve([(0, 0, 16), (3, 2, 18), (8, 3, 17.6)], 7), 1.2, 6, mat="Linen")
    k.lathe([(1, 0), (2.6, 2.4), (0, 4)], 8, (8.6, 3, 16), sh=1.0)


def SM_FxKnife(k):
    """A thrown knife, point to +X: a leaf blade, a wrapped grip and a short ember-red ribbon."""
    pts = [(-3, 2.0), (4, 3.8), (12, 4.2), (20, 2.6), (25, 0)]
    out = pts + [(p[0], -p[1]) for p in pts[-2::-1]]
    mid = [(-3, 0, 1.5), (12, 0, 1.6), (21, 0, 0.9)]
    n = len(out)
    verts = [(x, y, 0) for x, y in out] + mid + [(p[0], p[1], -p[2]) for p in mid]
    top, low = n, n + 3
    def near(x):
        return 0 if x < 4 else 1 if x < 18 else 2
    faces = []
    for i in range(n):
        j = (i + 1) % n
        a, b = near(out[i][0]), near(out[j][0])
        for base, flip in ((top, False), (low, True)):
            f = (i, j, base + b, base + a) if a != b else (i, j, base + a)
            faces.append(tuple(reversed(f)) if flip else f)
    k.put(verts, faces, ang=12, wear=lambda p: 1.0 if abs(p.z) < 0.05 else 0.2, sh=1.05)
    k.box((2.4, 10, 3.4), (-4, 0, 0), c=0.8, mat="Brass")
    k.sweep([(-4, 0, 0), (-17, 0, 0)], [1.8, 1.6], 9, mat="Leather")
    for i in range(6):
        k.torus(1.9, 0.5, M=T(-6 - 1.9 * i, 0, 0) @ RY(90), seg=10, sides=4, mat="Leather", sh=0.75)
    k.ball((4, 4, 4), (-18.6, 0, 0), 10, 7, mat="Brass")
    k.box((0.6, 0.6, 6), (-4, 0, 0), c=0, mat="Brass")
    k.sheet(lambda u, v: (-19 - 2.0 * v - 0.0, (u - 0.5) * 1.6 + 1.4 * math.sin(v * 5), 1.2 * math.sin(v * 4)), 1, 5, t=0.3, mat="Coral", sh=1.3)


def SM_FxHook(k):
    """A three-clawed grapple, claws towards +X, the ring for the chain at the back."""
    k.lathe([(3, -14), (4.6, -13), (4.6, -4), (3.6, 0), (4.2, 8), (3, 11)], 14, M=RY(90), ang=40)
    k.torus(4.4, 1.4, M=T(-19, 0, 0) @ RX(90), seg=14, sides=6)
    k.lathe([(4.8, -2), (5.6, 0), (4.8, 2)], 14, M=T(-9, 0, 0) @ RY(90), mat="Brass")
    k.lathe([(4.8, -2), (5.6, 0), (4.8, 2)], 14, M=T(4, 0, 0) @ RY(90), mat="Brass")
    for s in (-1, 1):                                         # two broad claws in the plane, one above
        k.sweep(curve([(4, s * 2, 0), (13, s * 12, 0), (21, s * 15.6, 0), (25, s * 10, 0), (18, s * 6, 0)], 16), [3.2, 3.0, 2.6, 1.8, 0.4], 9, flat=0.8, ang=70, tip=True)
        k.hull([(18, s * 14, 2), (18, s * 14, -2), (12, s * 18, 0), (23, s * 15, 0)], mat="Steel")
    k.sweep(curve([(4, 0, 2), (12, 0, 6), (19, 0, 6), (22, 0, 1)], 12), [2.8, 2.6, 2.0, 0.4], 8, ang=70, tip=True)


def SM_FxChainLink(k):
    """One link and half of the next, so that a row of them along X reads as a chain."""
    def link(m, length, width, t):
        a = length / 2 - width / 2
        pts = [(a + width / 2 * math.cos(q), width / 2 * math.sin(q), 0) for q in (-1.571, -0.785, 0, 0.785, 1.571)]
        pts += [(-p[0], -p[1], 0) for p in pts]
        pts.append(pts[0])
        k.sweep([m @ Vector(p) for p in pts], t, 8, ang=80)
    link(T(-5, 0, 0), 13, 9.4, 1.3)
    link(T(5.6, 0, 0) @ RX(90), 12.8, 5.6, 1.2)
    k.torus(1.6, 0.4, M=T(-5, 4.7, 0) @ RY(90), seg=8, sides=4)


def SM_LootLens(k):
    """A lens in a brass mount, standing on its edge: it must be seen from far."""
    k.lathe([(9, 0), (10, 1), (10, 3), (6, 4.4), (3, 6), (3, 9)], 20, mat="Brass", ang=40)
    c = T(0, 0, 21) @ RZ(45) @ RY(90)
    k.torus(11.2, 1.7, M=c, seg=30, sides=8, mat="Brass")
    k.lathe([(0, -4), (6, -3), (10.6, -0.4), (10.6, 0.4), (6, 3), (0, 4)], 24, M=c, ang=70, sh=1.1)
    for i in range(6):
        k.box((2.4, 2.4, 4.4), M=c @ RZ(60 * i + 30) @ T(12, 0, 0), c=0.5, mat="Brass")
    k.lathe([(0, 0), (2, 0.6), (0, 1.4)], 9, M=T(0, 0, 33) @ T(0, 0, -0.4), mat="Amber")
    for s in (-1, 1):
        k.sweep(curve([RZ(45) @ Vector((0, s * 2.6, 5)), RZ(45) @ Vector((0, s * 9, 7)), RZ(45) @ Vector((0, s * 12.4, 14))], 8), 1.0, 6, mat="Brass")
