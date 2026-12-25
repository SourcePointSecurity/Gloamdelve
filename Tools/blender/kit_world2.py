"""World art of version two: four biome sets of 13 pieces, more for the Drowned Halls, things to use, hazards, debris and
small animals. One function per mesh in GloamMeshList.inl, like kit_world.py, whose helpers this file shares.

Each biome has one shape language, so a room reads at a glance from 15 metres:
  Kelp    six-sided basalt columns, soft ribbons, round floats with light in them
  Boiler  riveted plate, thick pipes, wheels; fire seen through slots
  Reef    folded, branching, knobbly growth; hard crystals bursting out of it
  Star    exact circles and long thin lines of brass in black stone, lights in constellations
"""
import math

from mathutils import Vector

from kit_common import (RX, RY, RZ, SC, T, aim, arc_band, curve, lerp, polar, smooth01, table, wob)
from kit_world import (bed, chest_band, clipped, cog_pile, coping, crazy, cut, damp_foot, drum, flag, lamp_core, masonry, octo, pebbles,  # noqa: F401
                       rivets, sponge, square, tape, tick_ring)


# ---------------------------------------------------------------- Shared pieces

def blade(k, path, width, mat="Kelp", ruffle=0.10, turns=0.0, nu=2, nv=12, thick=0.7, side=(0, 1, 0), waves=5, sh=1.0, **kw):
    """Ribbon leaf along a path, ruffled at the edges, with a midrib. width is read along the path."""
    pts = curve(path, nv + 1)
    phase = k.rng.uniform(0, 6)
    side = Vector(side)

    def leaf(u, v):
        i = min(nv - 1, int(v * nv))
        p = pts[i].lerp(pts[i + 1], v * nv - i)
        t = (pts[min(nv, i + 1)] - pts[max(0, i - 1)]).normalized()
        a = side - t * side.dot(t)
        a = a.normalized() if a.length > 0.05 else t.orthogonal().normalized()
        b = t.cross(a)
        ang = math.radians(turns) * v
        a, b = a * math.cos(ang) + b * math.sin(ang), b * math.cos(ang) - a * math.sin(ang)
        w = table(width, v) if isinstance(width, (list, tuple)) else width
        x = (u - 0.5) * 2
        return p + a * x * w / 2 + b * (abs(x) * w * ruffle * math.sin(v * waves * 6.28 + phase + (1.3 if x > 0 else 0)) + (abs(x) - 0.5) * w * 0.06)
    k.sheet(leaf, nu * 2, nv, t=thick, mat=mat, sh=sh, wear=0.0, **kw)


def shard(k, at, way, length, r, mat="Crystal", sides=6, sh=1.0, **kw):
    """Crystal: a prism with uneven sides and a slanted point, sunk a little into whatever it grows from."""
    n = Vector(way).normalized()
    m = aim(n, Vector(at) - n * r * 0.6) @ RZ(k.rng.uniform(0, 360))
    lean = k.rng.uniform(0.16, 0.30)
    off = [k.rng.uniform(0.82, 1.15) for _ in range(sides)]
    verts = []
    for z, f in ((0, 0.86), (length * (1 - lean), 1.0)):
        for i in range(sides):
            p = polar(r * f * off[i], 360 * i / sides)
            verts.append((p[0], p[1], z + (off[i] - 1) * r * 1.2 * (1 if z else 0)))
    tip = polar(r * 0.35, k.rng.uniform(0, 360))
    verts.append((tip[0], tip[1], length + r * 0.6))
    faces = [tuple(reversed(range(sides)))]
    for i in range(sides):
        j = (i + 1) % sides
        faces += [(i, j, sides + j, sides + i), (sides + i, sides + j, 2 * sides)]
    # Bevel the long edges with thin strips that catch the light.
    k.put(verts, faces, mat=mat, M=m, ang=12, sh=lambda p: sh * (0.62 + 0.45 * smooth01((p - Vector(at)).length / max(1, length))), wear=0.0, **kw)
    if r < 6.5:                                              # too small for its edges to be seen
        return
    for i in range(sides):
        a, b = Vector(verts[i]), Vector(verts[sides + i])
        k.sweep([a * 0.995, b * 1.0, Vector(verts[-1])], [0.05 * r, 0.045 * r, 0.02 * r], 4, mat=mat, M=m, sh=1.15 * sh, wear=1.0)


def burst(k, at, way, count, length, r, spread=0.55, mat="Crystal", **kw):
    """Crystals fanning out from one spot, the longest in the middle."""
    way = Vector(way).normalized()
    a = way.orthogonal().normalized()
    b = way.cross(a)
    for i in range(count):
        f = i / max(1, count - 1)
        ang = i * 2.4
        d = way + (a * math.cos(ang) + b * math.sin(ang)) * spread * math.sqrt(f) * k.rng.uniform(0.8, 1.2)
        p = Vector(at) + (a * math.cos(ang) + b * math.sin(ang)) * r * 1.5 * math.sqrt(f)
        shard(k, p, d, length * (1 - 0.62 * f) * k.rng.uniform(0.85, 1.1), r * (1 - 0.45 * f) * k.rng.uniform(0.85, 1.15), mat, **kw)


def relief(k, fn, nu, nv, **kw):
    """Uneven wall face seen from +X only. fn(u, v) with u along +Y and v upwards."""
    w = nu + 1
    verts = [fn(i / nu, j / nv) for j in range(nv + 1) for i in range(w)]
    kw.setdefault("ang", 80)
    k.put(verts, [(j * w + i, j * w + i + 1, (j + 1) * w + i + 1, (j + 1) * w + i) for j in range(nv) for i in range(nu)], wear=0.0, part=0.0, open_=True, **kw)


def lump(k, size, at, seed=0, bumps=0.16, scale=0.55, seg=18, rows=12, **kw):
    """Grown, uneven body."""
    k.ball(size, at, seg, rows, bump=lambda d: 1 + bumps * wob(d, scale, seed + 1) + bumps * 0.5 * wob(d, scale * 0.4, seed + 2), **kw)


def brain(k, size, at, seed=0, folds=9.0, depth=0.07, seg=36, rows=22, mat="Coral", **kw):
    """Brain coral: winding ridges on a dome."""
    def fold(d):
        return 1 + depth * math.sin(folds * wob(d, 0.55, seed + 3) * 3.0) + 0.05 * wob(d, 0.8, seed)
    k.ball(size, at, seg, rows, bump=fold, mat=mat, sh=lambda p: 1.0, **kw)


def pipe(k, points, r, seg=14, n=None, mat="Rust", ends=True, **kw):
    path = curve(points, n or 6 * len(points))
    k.sweep(path, r, seg, mat=mat, **kw)
    if ends:
        for p, q in ((path[0], path[1]), (path[-1], path[-2])):
            d = (q - p).normalized()
            k.lathe([(r * 1.05, 0), (r * 1.4, 0.6), (r * 1.4, r * 0.55), (r * 1.05, r * 0.7)], seg, M=aim(d, p), mat=mat, sh=0.95)


def flange(k, at, way, r, mat="Rust", bolts=6, **kw):
    m = aim(way, at)
    k.lathe([(r, -2.6), (r * 1.4, -2.2), (r * 1.4, 2.2), (r, 2.6)], 18, M=m, mat=mat, **kw)
    for i in range(bolts):
        k.tube(r * 0.14 + 0.4, 6.4, M=m @ RZ(360 * i / bolts) @ T(r * 1.22, 0, -3.2), seg=6, mat="Steel")


def wheel(k, m, r, t=1.8, spokes=5, mat="Steel"):
    k.torus(r, t, M=m, seg=28, sides=8, mat=mat)
    for i in range(spokes):
        k.sweep([(0, 0, 0), (r * 0.5, 0, 1.5), (r, 0, 0)], t * 0.7, 6, M=m @ RZ(360 * i / spokes), mat=mat)
    k.lathe([(r * 0.22, -3), (r * 0.24, 2), (r * 0.12, 4), (0, 4.4)], 12, M=m, mat=mat)


def gauge(k, m, r=13):
    k.lathe([(r, -4), (r * 1.12, 0), (r * 1.08, 3), (r * 0.94, 4.6), (r * 0.88, 4.2), (r * 0.88, 2.4), (0, 2.4)], 28, M=m, mat="Brass")
    k.lathe([(r * 0.87, 2.5), (r * 0.87, 3.0), (0, 3.0)], 24, M=m, mat="Shell")
    k.ticks(r * 0.7, 9, (r * 0.2, 0.9, 0.5), 3.2, -30, 240, M=m, mat="Slate", sh=0.3)
    k.box((r * 0.7, 1.2, 0.7), M=m @ RZ(k.rng.uniform(0, 180)) @ T(r * 0.25, 0, 3.8), c=0.2, mat="Amber")


def column(k, x, y, r, z0, z1, mat="Basalt", spin=0.0, joints=True, sides=6, **kw):
    """One basalt column: six uneven sides, split across here and there."""
    zs = [z0]
    if joints:
        z = z0
        while z1 - z > 90:
            z += k.rng.uniform(46, 84)
            zs.append(z)
    zs.append(z1)
    out = [k.rng.uniform(0.92, 1.06) for _ in range(sides)]
    for a, b in zip(zs, zs[1:]):
        dx, dy = k.rng.uniform(-0.7, 0.7), k.rng.uniform(-0.7, 0.7)
        pts = [(x + dx + polar(r * out[i], spin + 360 * i / sides)[0], y + dy + polar(r * out[i], spin + 360 * i / sides)[1]) for i in range(sides)]
        last = b == z1
        flag(k, pts, b, b - a, gap=0.5, r=min(2.2, r * 0.13), rough=0.5 if last else 0.1, chip=1.2, step=max(9, r * 0.6), mat=mat,
             tilt=(k.rng.uniform(-0.05, 0.05), k.rng.uniform(-0.05, 0.05)) if last else (0, 0), sh=k.rng.uniform(0.85, 1.0), **kw)


def float_pod(k, at, r, mat="Amber", stem=None, sh=1.0):
    """Kelp float: a translucent bulb with light in it, held by leaves at its top."""
    k.ball((r * 1.8, r * 1.8, r * 2.3), at, 16, 10, mat=mat, sh=lambda p: sh * (0.62 + 0.38 * smooth01((at[2] + r * 0.6 - p.z) / (r * 1.6))),
           bump=lambda d: 1 + 0.05 * math.cos(6 * math.atan2(d.y, d.x)))
    k.lathe([(r * 0.75, 0), (r * 0.55, r * 0.35), (r * 0.18, r * 0.62), (r * 0.12, r * 0.9)], 10, (at[0], at[1], at[2] + r * 0.62), mat="Kelp",
            lobe=lambda a, t: 1 + 0.18 * math.cos(a * 5) * (1 - t))


def starfish(k, x, y, z, r, mat="Coral"):
    k.sheet(lambda u, v: (x + r * v * (0.42 + 0.58 * max(0, math.cos(5 * u * math.pi)) ** 1.5) * math.cos(u * math.tau),
                          y + r * v * (0.42 + 0.58 * max(0, math.cos(5 * u * math.pi)) ** 1.5) * math.sin(u * math.tau),
                          z + r * 0.22 * (1 - v) ** 1.3 + 0.4), 30, 4, t=0.6, wrap=True, mat=mat)


def cockle(k, m, r, mat="Shell", ribs=7, sh=1.0):
    """Half a ribbed shell lying on its rim."""
    def fan(u, v):
        a = math.radians(lerp(-82, 82, u))
        q = r * v
        z = r * 0.55 * math.sin(math.pi * v ** 0.75) * math.cos(a * 0.8) + r * 0.035 * math.cos(u * ribs * math.tau) * v
        return (q * math.cos(a) - r * 0.45, q * math.sin(a), z)
    k.sheet(fan, ribs * 3, 4, t=max(0.5, r * 0.06), M=m, mat=mat, sh=sh)


def plate_field(k, xs, ys, mat="Rust", top=0.0, thick=5, gap=1.6, tread=True, **kw):
    """Riveted floor plates. xs, ys: positions of the seams."""
    for x0, x1 in zip(xs, xs[1:]):
        for y0, y1 in zip(ys, ys[1:]):
            drop = -k.rng.choice((0, 0, 0.3, 0.6))
            cx, cy, w, h = (x0 + x1) / 2, (y0 + y1) / 2, x1 - x0 - gap, y1 - y0 - gap
            k.box((w, h, thick), (cx, cy, top - thick / 2 + drop), c=0.9, mat=mat, sh=k.rng.uniform(0.86, 1.0), **kw)
            for sx in (-1, 1):
                n = max(2, round(h / 34))
                for i in range(n):
                    k.rivet((cx + sx * (w / 2 - 5), cy - h / 2 + 8 + (h - 16) * i / (n - 1), top + drop), r=1.9, mat="Steel", seg=8, sh=0.95)
            for sy in (-1, 1):
                n = max(2, round(w / 34))
                for i in range(1, n - 1):
                    k.rivet((cx - w / 2 + 8 + (w - 16) * i / (n - 1), cy + sy * (h / 2 - 5), top + drop), r=1.9, mat="Steel", seg=8, sh=0.95)
            if tread:
                step = 15
                nx, ny = int((w - 26) / step), int((h - 26) / step)
                for i in range(nx):
                    for j in range(ny):
                        a = 45 if (i + j) % 2 else -45
                        k.put([(-4.6, 0, 0), (0, -1.1, 0), (4.6, 0, 0), (0, 1.1, 0), (0, 0, 0.7)], [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4)], mat=mat,
                              M=T(cx - w / 2 + 13 + step * (i + 0.5), cy - h / 2 + 13 + step * (j + 0.5), top + drop - 0.05) @ RZ(a), ang=20, sh=1.0,
                              wear=0.55, jit=0)


# ---------------------------------------------------------------- Kelp Gardens

def moss_bed(k, mat="Kelp", depth=-2.8, bumps=1.8, seed=1.0):
    bed(k, mat, depth, bumps, 24, seed, rim=-3.2, sh=0.9)


def sprig(k, x, y, h, n=5, mat="Kelp", z=-2.5):
    for i in range(n):
        a = 360 * i / n + k.rng.uniform(-30, 30)
        d = polar(h * k.rng.uniform(0.5, 1.0), a)
        blade(k, [(x, y, z), (x + d[0] * 0.3, y + d[1] * 0.3, z + h * 0.7), (x + d[0], y + d[1], z + h * k.rng.uniform(0.2, 0.7))],
              [h * 0.12, h * 0.26, h * 0.2, h * 0.04], mat, nu=1, nv=6, thick=0.4, side=(-d[1], d[0], 0), waves=1.5)


def SM_Kelp_Floor(k):
    """Broken basalt paving. Moss fills the joints and creeps over the edges."""
    k.tile = True
    moss_bed(k)
    for poly in crazy(11, 20, 62):
        flag(k, poly, 0 if any(t for _, t in poly) else -k.rng.choice((0, 0.3, 0.9)), 8, gap=5.0, r=3.2, rough=0.7, chip=1.3,
             tilt=(k.rng.uniform(-0.01, 0.01), k.rng.uniform(-0.01, 0.01)), sh=0.95,
             cover=lambda p: 0.55 * smooth01(0.2 + 1.2 * wob(p, 70, 5)))
    pebbles(k, 14, ("Basalt", "Shell"), (3, 8), -2.6, 170)
    k.grow = lambda p: 0.9 if p.z < -1.2 else 0.0


def SM_Kelp_FloorAlt(k):
    """Mud under fallen kelp: broad leaves lie across each other, with drowned stones between."""
    k.tile = True

    def mud(x, y):
        calm = smooth01((200 - max(abs(x), abs(y))) / 45)
        return lerp(-3.2, -3.0 + 2.4 * wob((x, y, 0), 80, 3) + 0.8 * wob((x, y, 2), 24, 4), calm)
    k.ground(mud, 30, mat="Kelp", sh=0.72)
    k.box((400, 400, 10), (0, 0, -15), c=0, sh=0.3, mat="Basalt", part=0.0)
    for poly in crazy(23, 7, 120, keep=lambda x, y: True):
        if any(t for _, t in poly):
            flag(k, poly, 0, 8, gap=8.0, r=3.4, rough=0.6, chip=1.4, mat="Basalt", cover=lambda p: 0.4 + 0.5 * wob(p, 60, 5))
    for i in range(17):
        x, y, a = k.rng.uniform(-125, 125), k.rng.uniform(-125, 125), k.rng.uniform(0, 360)
        w = k.rng.uniform(56, 92)
        bend = k.rng.uniform(-22, 22)
        z = -2.0 + 2.4 * (i % 4) / 4
        m = T(x, y, z) @ RZ(a)
        blade(k, [(-w * 0.72, 0, 0), (-w * 0.2, bend * 0.6, 0.8), (w * 0.3, bend, 0.5), (w * 0.74, 0, 0)], [4, 19, 24, 17, 3], "Kelp", ruffle=0.030, nv=14,
              thick=0.5, M=m, waves=2.5, sh=k.rng.uniform(0.75, 1.0))
    pebbles(k, 12, ("Basalt", "Shell"), (4, 9), -2.4, 165)


def SM_Kelp_FloorPath(k):
    """The heads of close-set basalt columns, worn level by the tide."""
    k.tile = True
    moss_bed(k, depth=-3.4, bumps=0.8, seed=6)
    spots = []
    for j in range(-3, 4):
        for i in range(-3, 4):
            x, y = i * 49 + (24.5 if j % 2 else 0), j * 42.5
            if max(abs(x), abs(y)) < 122:
                spots.append((x + k.rng.uniform(-3, 3), y + k.rng.uniform(-3, 3)))
    for poly in crazy(5, 0, 1, fixed=spots):
        flag(k, poly, 0 if any(t for _, t in poly) else k.rng.choice((0, -0.4, -0.9, -1.3)), 9, gap=2.6, r=2.4, rough=0.35, chip=1.1, step=13,
             dome=-0.5, sh=1.0)
    k.grow = lambda p: 0.75 if p.z < -1.8 else 0.0


def column_wall(k, top=320, front=17, wild=26, r=23, step=1.0, both=False, seed=0):
    """Basalt columns side by side along Y. They repeat every 400 cm, and the outer ones end flush with the tile."""
    n = 10
    w = 400 / n
    for i in range(n):
        y = -200 + w * (i + 0.5)
        h = top - (0 if i % 3 == 0 else k.rng.uniform(0, wild))
        for x, cut in ((front - 13, 0), (-front + 13, k.rng.uniform(4, 20))) if both else ((front - 13, 0),):
            column(k, x + k.rng.uniform(-1.5, 1.5), y, w * 0.545, 0, h - cut, spin=30 + k.rng.uniform(-4, 4), joints=top > 100)


def hold(k, limit=199.6):
    """Nothing may stick out past the ends of a wall tile."""
    for i, p in enumerate(k.v):
        if abs(p.y) > limit:
            k.v[i] = Vector((p.x, max(-limit, min(limit, p.y)), p.z))


def SM_Kelp_Wall(k):
    k.sill = "Basalt"
    k.box((20, 400, 290), (-8, 0, 145), c=0, sh=0.35, part=0.0)
    column_wall(k)
    for y, h in ((-150, 34), (-96, 22), (-20, 40), (62, 26), (128, 44), (172, 24)):    # fallen drums at the foot
        k.rock((22, h, h * 0.7), (15, y, h * 0.2), 16, mat="Basalt")
    for y, z0, length in ((-172, 300, 150), (-128, 316, 210), (-64, 296, 120), (12, 318, 250), (30, 312, 160), (104, 300, 190), (150, 318, 110), (186, 306, 170)):
        s = k.rng.uniform(-10, 10)
        blade(k, [(0, y, z0 - 6), (17, y + s * 0.3, z0 + 2), (21, y + s, z0 - length * 0.4), (19, y + s * 0.4, z0 - length)],
              [8, 17, 20, 15, 4], ruffle=0.12, nv=14, side=(0, 1, 0), waves=3, sh=lambda p: 0.75 + 0.25 * smooth01(p.z / 200))
    for y, z in ((12, 190), (-128, 220), (104, 206)):
        float_pod(k, (19, y + 8, z), 4.6)
    hold(k)
    k.grow = lambda p: max(0.95 * (1 - smooth01(p.z / 130)), 0.8 * smooth01((p.z - 262) / 50)) + 0.1 * wob(p, 40, 3)


def SM_Kelp_WallAlt(k):
    """Living curtain: a thicket of kelp has grown over the columns, with floats alight in it."""
    k.sill = "Basalt"
    k.box((20, 400, 300), (-8, 0, 150), c=0, sh=0.4, mat="Basalt", part=0.0)
    column_wall(k, 306, front=12, wild=18)
    for i in range(21):
        y = -192 + 384 * ((i * 0.618) % 1.0)
        z0, length = k.rng.uniform(270, 318), k.rng.uniform(120, 300)
        s = k.rng.uniform(-22, 22)
        lift = k.rng.uniform(12, 16.5)
        blade(k, [(2, y, z0 - 4), (lift, y + s * 0.3, z0 + 2), (lift + 1.5, y + s, z0 - length * 0.45), (lift - 1, y + s * 0.5, max(4, z0 - length))],
              [9, 22, 27, 20, 4], ruffle=0.08, nv=9, waves=2.2, sh=k.rng.uniform(0.62, 1.0))
    for i in range(9):                                        # growing up from the floor
        y = -185 + 370 * ((i * 0.38197) % 1.0)
        h = k.rng.uniform(60, 170)
        blade(k, [(10, y, 0), (17, y + 6, h * 0.5), (16, y - 8, h)], [8, 18, 14, 3], nv=6, waves=1.6, sh=0.9)
    for i in range(8):
        y = -178 + 356 * ((i * 0.7549) % 1.0)
        float_pod(k, (18.5, y, k.rng.uniform(70, 270)), k.rng.uniform(4, 6.5), "Amber" if i % 3 else "Teal")
    k.stone((40, 398, 14), (0, 0, 313), r=5, rough=1.6, chip=1.5, grid=18, mat="Basalt")
    hold(k)
    k.grow = lambda p: 0.8


def SM_Kelp_WallLow(k):
    k.sill = "Basalt"
    k.box((24, 400, 36), (0, 0, 18), c=0, sh=0.35, part=0.0)
    column_wall(k, 60, front=20, wild=20, both=True)
    for y in (-160, -90, -30, 44, 100, 168):
        blade(k, [(-4, y, 48), (-14, y + 4, 57), (-20, y + 6, 40), (-19, y + 2, 14)], [5, 14, 14, 3], nv=9, waves=2, side=(0, 1, 0))
    hold(k)
    k.grow = lambda p: 0.9 * (1 - smooth01(p.z / 45)) + 0.55 * smooth01(0.5 + wob(p, 45, 2))


def SM_Kelp_Pillar(k):
    """Seven columns in a bundle, bound by a kelp stalk that climbs round them."""
    column(k, 0, 0, 16, 0, 320, spin=12)
    for i in range(6):
        p = polar(26.5, 60 * i + 14)
        column(k, p[0], p[1], 15.4, 0, 320 - (0, 22, 9, 40, 4, 28)[i], spin=60 * i + 14)
    for i in range(8):
        a = 45 * i + 9
        p = polar(40, a)
        k.rock((22, 18, k.rng.uniform(12, 26)), (p[0], p[1], 6), 14, mat="Basalt")
    climb = [polar(43 - 5 * t / 26, 34 * t, 6 + 11.6 * t) for t in range(27)]
    k.sweep(climb, [4.5, 3.6, 2.6, 1.4], 8, mat="Kelp", sh=0.8)
    for i in range(3, 26, 2):
        q = Vector(climb[i])
        d = Vector((q.x, q.y, 0)).normalized()
        blade(k, [q, q + d * 5 + Vector((0, 0, 9)), q + d * 6 - Vector((0, 0, 18)), q + d * 2 - Vector((0, 0, 40))], [3, 12, 13, 3], nv=7, nu=1,
              side=(-d.y, d.x, 0), waves=1.6)
    float_pod(k, (-29, 30, 196), 5)
    k.grow = lambda p: 0.95 * (1 - smooth01(p.z / 140)) + 0.6 * smooth01((p.z - 280) / 30)


def SM_Kelp_Light(k):
    """A stalk that bows over and lets three glowing floats hang from its tip."""
    for i in range(7):
        a = 51.4 * i
        k.sweep(curve([(3, 0, 16), (13, 0, 9), (27, k.rng.uniform(-6, 6), 0)], 8), [5, 3.4, 1.4], 7, M=RZ(a), mat="Kelp", sh=0.8)
    stalk = curve([(0, 0, 0), (-6, 2, 50), (-9, -2, 110), (-5, 0, 165), (4, 0, 200), (13, 0, 213), (20, 0, 206)], 30)
    k.sweep(stalk, [8, 5.5, 4.6, 4, 3.2, 2], 10, mat="Kelp", section=[(math.cos(a) * (1 + 0.16 * math.cos(4 * a)), math.sin(a) * (1 + 0.16 * math.cos(4 * a)))
                                                                    for a in (math.tau * i / 12 for i in range(12))], twist=260, sh=0.95)
    for i in range(6, 26, 3):
        q = stalk[i]
        d = Vector(polar(1, 137 * i))
        blade(k, [q, q + d * 8 + Vector((0, 0, 7)), q + d * 19 - Vector((0, 0, 4)), q + d * 21 - Vector((0, 0, 24))], [3, 13, 12, 2], nv=8, nu=1,
              side=(-d.y, d.x, 0), waves=1.5)
    for x, y, z, r in ((20, 0, 168, 12), (3, 13, 176, 7.5), (8, -14, 158, 8.5)):
        top = Vector((min(18, x), y * 0.2, 207))
        k.sweep(curve([top, (x, y, (z + 207) / 2 + 8), (x, y, z + r * 1.3)], 8), 1.0, 6, mat="Kelp")
        float_pod(k, (x, y, z), r, "Teal" if r < 8 else "Amber")
    k.box((58, 58, 0.5), (0, 0, 0.25), c=0, mat="Kelp", sh=0.5)


def SM_Kelp_Big(k):
    """A giant clam, half open, with a lit pearl. Kelp has grown over its back."""
    def valve(up):
        def f(u, v):
            a = math.radians(lerp(-100, 100, u))
            q = lerp(6, 122, v)
            fold = math.cos(u * 5.5 * math.tau)
            z = up * (34 * math.sin(math.pi * min(1, v * 0.92)) + 9 * fold * v * v)
            return (q * math.cos(a) * 1.02 - 62, q * math.sin(a) * 0.80, z)
        return f
    k.sheet(valve(-1), 66, 12, t=lambda u, v: lerp(9, 4, v), mat="Bone", M=T(0, 0, 42), sh=lambda p: 0.6 + 0.4 * smooth01((p - Vector((-60, 0, 40))).length / 110),
            cover=lambda p: 0.7 * (1 - smooth01(p.z / 40)))
    k.sheet(valve(1), 66, 12, t=lambda u, v: lerp(9, 4, v), mat="Bone", M=T(-62, 0, 52) @ RY(-46) @ T(62, 0, 0), sh=lambda p: 0.72 + 0.28 * smooth01(p.z / 150),
            cover=lambda p: 0.75 * smooth01(0.3 + 1.1 * wob(p, 60, 2)))
    k.ball((150, 142, 30), (-2, 0, 40), 34, 10, mat="Teal", sh=lambda p: 0.30 + 0.3 * wob(p, 24, 3), bump=lambda d: 1 + 0.08 * math.sin(9 * math.atan2(d.y, d.x)))
    k.ball(42, (14, 0, 66), 26, 16, mat="Amber", sh=lambda p: 0.62 + 0.38 * smooth01((p.z - 48) / 34))
    k.lathe([(27, 48), (25, 52), (19, 50)], 26, (14, 0, 0), mat="Shell")
    for x, y, s in ((-104, 36, 60), (-96, -48, 54), (74, 72, 40), (66, -76, 46), (-30, 88, 36), (-20, -90, 34), (100, 10, 26)):
        k.rock((s, s * 0.8, s * 0.62), (x, y, s * 0.16), 18, mat="Basalt", cover=0.6)
    for i in range(13):
        a = 105 + 13 * i
        p = polar(78, a, 0)
        h = k.rng.uniform(110, 236)
        if i in (2, 6, 9, 11):
            float_pod(k, (p[0] - 30, p[1] * 1.03, h * 0.52 + 8), 7)
        blade(k, [(p[0] - 16, p[1], 4), (p[0] - 30, p[1] * 1.03, h * 0.5), (p[0] - 18, p[1] * 0.9, h * 0.85), (p[0] + 6, p[1] * 0.74, h)], [8, 18, 17, 3], nv=13,
              waves=3, side=(-p[1], p[0], 0), sh=0.92)
    k.grow = lambda p: 0.9 * (1 - smooth01(p.z / 34))


def SM_Kelp_Tall(k):
    """A tree of ribbon kelp rising from its holdfast."""
    for i in range(9):
        a = 40 * i
        k.sweep(curve([(4, 0, 30), (18, 0, 15), (40, k.rng.uniform(-8, 8), 0)], 9), [6, 4.6, 1.6], 8, M=RZ(a), mat="Kelp", sh=0.75)
    k.rock((52, 46, 30), (0, 0, 8), 20, mat="Basalt", cover=0.8)
    for i in range(3):
        a = 120 * i + 20
        q = [Vector(polar(8 + 16 * math.sin(t * 1.4 + i), a + 26 * t, 20 + 62 * t)) for t in range(5)]
        path = curve(q, 24)
        k.sweep(path, [5.4, 4.4, 3.4, 2], 8, mat="Kelp", sh=0.9)
        for j in range(3, 24, 2):
            p = path[j]
            d = Vector(polar(1, 137.5 * j + 60 * i))
            w = lerp(20, 13, j / 24)
            reach = lerp(30, 22, j / 24)
            blade(k, [p, p + d * reach * 0.5 + Vector((0, 0, 16)), p + d * reach + Vector((0, 0, 4)), p + d * reach * 1.15 - Vector((0, 0, 24))], [4, w, w * 0.9, 2], nv=9,
                  side=(-d.y, d.x, 0), waves=2, sh=k.rng.uniform(0.75, 1.0))
            if j % 6 == 1:
                float_pod(k, p + d * 7 + Vector((0, 0, -2)), 4.2)
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 30))


def SM_Kelp_Low(k):
    """A tide pool held in a ring of basalt stubs. The water in it glows faintly."""
    for i in range(13):
        a = 360 / 13 * i
        p = polar(62, a)
        column(k, p[0], p[1], 17, 0, k.rng.uniform(30, 66), spin=a, joints=False)
    for i in range(9):
        p = polar(44, 40 * i + 12)
        column(k, p[0], p[1], 14, 0, k.rng.uniform(16, 25), spin=40 * i, joints=False)
    k.sheet(lambda u, v: (54 * v * math.cos(u * math.tau), 54 * v * math.sin(u * math.tau), 29 + 0.5 * math.sin(v * 15 + u * 12)), 34, 6, t=0.8, wrap=True,
            mat="Teal", sh=lambda p: 0.32 + 0.25 * wob(p, 20, 2), wear=0.0)
    for i in range(7):
        a = 51 * i + 8
        p = polar(66, a, 34)
        d = Vector(polar(1, a))
        blade(k, [p, Vector(p) + d * 6 + Vector((0, 0, 14)), Vector(p) + d * 14 - Vector((0, 0, 8)), Vector(p) + d * 12 - Vector((0, 0, 32))], [4, 13, 12, 3], nv=8, side=(-d.y, d.x, 0),
              waves=2)
    starfish(k, 14, -20, 29.4, 11, "Coral")
    cockle(k, T(-18, 16, 28.6) @ RZ(40), 11)
    k.grow = lambda p: 0.9 * (1 - smooth01(p.z / 40)) + 0.5 * smooth01(0.4 + wob(p, 30, 3))


def SM_Kelp_Clutter(k):
    for i in range(7):
        p = polar(k.rng.uniform(8, 38), 51 * i)
        sprig(k, p[0], p[1], k.rng.uniform(18, 30), 5, z=0)
    for i in range(9):
        p = polar(k.rng.uniform(24, 54), 40 * i + 17)
        s = k.rng.uniform(6, 15)
        k.rock((s * 1.3, s, s * 0.7), (p[0], p[1], s * 0.2), 12, mat="Basalt", cover=0.5)
    starfish(k, 34, -30, 0.4, 13)
    cockle(k, T(-36, 26, 0) @ RZ(120), 12)
    cockle(k, T(12, 46, 0) @ RZ(250), 8)
    k.lathe([(58, 0), (56, 1.0), (0, 1.4)], 24, mat="Kelp", sh=0.6, lobe=lambda a, t: 1 + 0.06 * math.sin(a * 5) + 0.04 * math.sin(a * 11))


def SM_Kelp_Breakable(k):
    """A brood pod: a paper-thin bulb full of light, wrapped in leaves. It asks to be burst."""
    k.ball((56, 56, 70), (0, 0, 42), 28, 18, mat="Amber", bump=lambda d: 1 + 0.045 * math.cos(8 * math.atan2(d.y, d.x)),
           sh=lambda p: 0.42 + 0.42 * smooth01((p.z - 14) / 60))
    for i in range(9):
        a = 40 * i
        d = Vector(polar(1, a))
        r = 1.0
        blade(k, [d * 20, d * 38 + Vector((0, 0, 18)), d * 34 * r + Vector((0, 0, 52)), d * 24 + Vector((0, 0, 72)), d * (30 if i % 2 else 12) + Vector((0, 0, 88 if i % 2 else 84))],
              [16, 24, 17, 9, 2], ruffle=0.06, nv=12, side=(-d.y, d.x, 0), waves=1.5, thick=1.0, sh=lambda p: 0.7 + 0.3 * smooth01(p.z / 70))
    for i in range(7):
        k.sweep(curve([(18, 0, 7), (30, 0, 5), (39.5, k.rng.uniform(-5, 5), 0.5)], 7), [4.4, 3, 1], 7, M=RZ(51.4 * i), mat="Kelp", sh=0.8)
    for z, r in ((26, 34.5), (54, 32)):
        k.sweep([polar(r, 15 * i, z + 2.5 * math.sin(i * 0.8)) for i in range(25)], 1.3, 6, mat="Linen", sh=0.9)


# ---------------------------------------------------------------- Boiler Deeps

def rib(k, y, x=13, z0=0, z1=300, w=12, mat="Rust"):
    """I-beam standing against a wall."""
    k.box((3, w, z1 - z0), (x + 5, y, (z0 + z1) / 2), c=0.8, mat=mat)
    k.box((10, 3, z1 - z0), (x, y, (z0 + z1) / 2), c=0.6, mat=mat, sh=0.85)
    for z in range(int(z0) + 14, int(z1) - 6, 34):
        for s in (-1, 1):
            k.rivet((x + 6.5, y + s * (w / 2 - 2.8), z), (1, 0, 0), 1.6, mat="Steel", seg=8)


def SM_Boiler_Floor(k):
    """Riveted plates with a raised tread, one replaced by a drain."""
    k.tile = True
    k.box((400, 400, 14), (0, 0, -13), c=0, sh=0.3, part=0.0)
    plate_field(k, [-200, -66, 200], [-200, 0, 200])
    k.box((26, 400, 1.6), (-66, 0, -0.1), c=0.5, sh=0.95)
    # Drain at the crossing.
    k.lathe([(31, -1), (31, 0.9), (28, 1.4), (24, 1.4), (23, 0.8), (23, -1)], 32, (-66, 0, 0), closed=True, mat="Steel")
    k.lathe([(23.5, 0.2), (23.5, 0.85), (0, 0.85)], 24, (-66, 0, 0), mat="Rust", sh=0.12)
    for i in range(5):
        k.box((3, 44 - abs(i - 2) * 7, 1.0), (-82 + 8 * i, 0, 1.0), c=0.4, mat="Steel")
    for i in range(8):
        p = polar(27.5, 45 * i + 22)
        k.rivet((-66 + p[0], p[1], 1.4), r=1.7, mat="Steel", seg=8)
    k.grow = lambda p: 0.55 * smooth01(1.3 * wob(p, 85, 4)) if p.z > -1.5 else 0.8


def SM_Boiler_FloorAlt(k):
    """Steel grating over a bed of embers."""
    k.tile = True
    k.ground(lambda x, y: -13 + 2.5 * wob((x, y, 0), 42, 2) * smooth01((200 - max(abs(x), abs(y))) / 30), 20, mat="Cinder", sh=1.0)
    k.box((400, 400, 3), (0, 0, -18.5), c=0, mat="Rust", sh=0.2, part=0.0)
    for s in (-1, 1):
        k.box((14, 400, 12), (s * 193, 0, -6), c=1.0, mat="Rust")
        k.box((372, 14, 12), (0, s * 193, -6), c=1.0, mat="Rust")
        for i in range(10):
            k.rivet((s * 193, -180 + 40 * i, 0), r=2, mat="Steel", seg=8)
            k.rivet((-180 + 40 * i, s * 193, 0), r=2, mat="Steel", seg=8)
    for x in (-62, 62):
        k.box((12, 372, 14), (x, 0, -7.4), c=1.0, mat="Rust", sh=0.9)
    for i in range(31):                                       # bearing bars and twisted cross rods
        k.box((2.4, 372, 6), (-180 + 12 * i, 0, -3.4), c=0.5, sh=0.9)
    for j in range(13):
        k.box((372, 1.8, 2.0), (0, -180 + 30 * j, -1.4), c=0.4, sh=1.0)


def SM_Boiler_FloorPath(k):
    """A cart way: two rails let into the plate, a warm pipe running between them."""
    k.tile = True
    k.box((400, 400, 8), (0, 0, -16), c=0, sh=0.3, part=0.0)
    for s in (-1, 1):
        k.box((400, 100, 6), (0, s * 150, -3), c=0.9, sh=0.95)
        for i in range(8):
            for y in (107, 193):
                k.rivet((-175 + 50 * i, s * y, 0), r=2.1, mat="Steel", seg=8)
        k.box((400, 5, 8), (0, s * 84, -3.6), c=1.2, mat="Steel")
        k.box((400, 12, 3), (0, s * 84, -8), c=0.8, mat="Steel", sh=0.8)
        k.box((400, 3, 7), (0, s * 98.5, -4), c=0.6, mat="Rust", sh=0.8)
    for i in range(10):                                       # sleepers
        k.stone((24, 190, 6), (-180 + 40 * i, 0, -11), r=1.2, rough=0.3, grid=24, mat="Wood", sh=k.rng.uniform(0.7, 0.95))
    k.tube(9, 400, M=T(-200, 0, -12) @ RY(90), seg=16, mat="Rust", ang=50)
    for x in (-196, -66, 66, 196):
        k.lathe([(10, -4), (11.4, -3), (11.4, 3), (10, 4)], 18, M=T(x, 0, -12) @ RY(90), mat="Steel")
    pebbles(k, 40, ("Cinder", "Rust"), (4, 9), -9, 185, keep=lambda x, y: abs(y) < 76)
    k.ground(lambda x, y: -11.5 + 1.2 * wob((x, y, 0), 30, 5) * smooth01((200 - max(abs(x), abs(y))) / 30), 16, size=(400, 196), mat="Silt", sh=0.35)
    k.box((2, 2, 1), (0, 199, -0.5), c=0)


def SM_Boiler_Wall(k):
    k.sill = "Rust"
    k.box((16, 400, 300), (-10, 0, 150), c=0, sh=0.35, part=0.0)
    for z0, z1, joints in ((0, 74, (-70, 90)), (76, 190, (20,)), (192, 290, (-110, 60))):
        ys = [-200, *joints, 200]
        for a, b in zip(ys, ys[1:]):
            x = 3 + k.rng.uniform(-1.2, 1.2)
            k.box((9, b - a - 1.2, z1 - z0), (x, (a + b) / 2, (z0 + z1) / 2), c=1.2, sh=k.rng.uniform(0.85, 1.0))
            n, m = max(2, round((b - a) / 26)), max(2, round((z1 - z0) / 26))
            pts = [(x + 4.5, lerp(a + 6, b - 6, i / (n - 1)), z) for i in range(n) for z in (z0 + 6, z1 - 6)]
            pts += [(x + 4.5, y, lerp(z0 + 6, z1 - 6, i / (m - 1))) for i in range(1, m - 1) for y in (a + 6, b - 6)]
            rivets(k, pts, (1, 0, 0), 1.8, mat="Steel", seg=8)
    for y in (-134, 0, 134):
        rib(k, y, 11, 0, 292)
    k.box((26, 400, 14), (6, 0, 7), c=2, sh=0.9)
    k.box((40, 400, 16), (0, 0, 312), c=2.5)
    for y in range(-184, 200, 46):
        k.rivet((12, y, 320), r=2.2, mat="Steel", seg=8)
        k.rivet((20, y, 312), (1, 0, 0), 2.0, mat="Steel", seg=8)
    k.tube(7.5, 400, M=T(12, 200, 268) @ RX(90), seg=16, mat="Rust", ang=50)
    for y in (-196, -66, 66, 196):
        flange(k, (12, y, 268), (0, 1, 0), 7.5)
    # A furnace slot lets the fire be seen.
    k.box((4, 62, 40), (8.6, 66, 128), c=0, mat="Cinder", sh=1.0)
    for z in (106, 150):
        k.box((8, 74, 7), (11, 66, z), c=1.4, mat="Steel")
    for y in (30, 102):
        k.box((8, 7, 50), (11, y, 128), c=1.4, mat="Steel")
    for i in range(6):
        k.box((5, 4.5, 40), (12, 40 + 10.4 * i, 128), c=1.2, mat="Steel", sh=0.8)
    k.grow = lambda p: 0.85 * (1 - smooth01(p.z / 90)) + 0.6 * smooth01((p.z - 140) / 60) * smooth01(1 - abs(p.y - 66) / 60) + 0.35 * smooth01(1.2 * wob(p, 70, 6))


def SM_Boiler_WallAlt(k):
    """Machine wall: steel panels, a gauge cluster, a valve wheel and pipes that change their minds."""
    k.sill = "Rust"
    k.box((16, 400, 300), (-10, 0, 150), c=0, sh=0.35, part=0.0)
    for a, b in ((-200, -68), (-66, 66), (68, 200)):
        k.box((8, b - a, 288), (2, (a + b) / 2, 146), c=1.4, sh=k.rng.uniform(0.86, 1.0))
        k.box((3, b - a - 26, 120), (7, (a + b) / 2, 86), c=1.0, sh=0.9)
        rivets(k, [(6, y, z) for y in (a + 6, b - 6) for z in range(16, 290, 30)], (1, 0, 0), 1.7, mat="Brass", seg=8)
    k.box((26, 400, 14), (6, 0, 7), c=2, mat="Rust", sh=0.9)
    k.box((40, 400, 16), (0, 0, 312), c=2.5, mat="Rust")
    pipe(k, [(13, -200, 262), (13, -120, 262), (13, -104, 246), (13, -104, 180), (13, -90, 166), (13, 30, 166), (13, 46, 150), (13, 46, 20)], 6.4, n=60, ends=False)
    pipe(k, [(12.5, 200, 262), (12.5, 100, 262), (12.5, 84, 246), (12.5, 84, 60), (12.5, 100, 44), (12.5, 200, 44)], 6.4, n=54, ends=False)
    pipe(k, [(11, -200, 44), (11, -150, 44), (11, -136, 60), (11, -136, 300)], 4.6, n=36, mat="Brass", ends=False)
    for at, way in (((13, -160, 262), (0, 1, 0)), ((13, -104, 210), (0, 0, 1)), ((13, -30, 166), (0, 1, 0)), ((13, 46, 90), (0, 0, 1)), ((12.5, 150, 262), (0, 1, 0)),
                    ((12.5, 84, 150), (0, 0, 1)), ((12.5, 150, 44), (0, 1, 0))):
        flange(k, at, way, 6.4)
    for y, z, r in ((-52, 222, 15), (-14, 214, 11), (18, 226, 12)):
        gauge(k, T(8, y, z) @ RY(90), r)
    wheel(k, T(19.0, 46, 128) @ RY(90) @ SC(1, 1, 0.4), 19, 2.2)
    for i in range(5):                                        # row of lit fuses
        k.lathe([(3.6, 0), (3.6, 7), (2.4, 9), (0, 9.4)], 12, (12, 120 + 13 * i, 186), mat="Amber", sh=0.8)
        k.lathe([(4.2, -5), (4.6, -4), (4.6, 1), (3.8, 2)], 12, (12, 120 + 13 * i, 186), mat="Brass")
    k.box((7, 76, 5), (9, 146, 178), c=1, mat="Brass")
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 80)) + 0.45 * smooth01(1.2 * wob(p, 60, 9))


def SM_Boiler_WallLow(k):
    k.sill = "Rust"
    k.box((30, 400, 34), (0, 0, 17), c=1.6, sh=0.9)
    for s in (-1, 1):
        k.box((4, 400, 8), (s * 16, 0, 6), c=1)
        for y in range(-190, 200, 20):
            k.rivet((s * 15, y, 28), (s, 0, 0), 1.8, mat="Steel", seg=8)
    k.box((36, 400, 5), (0, 0, 36), c=1.4)
    k.tube(7.5, 400, M=T(0, 200, 51.5) @ RX(90), seg=18, mat="Steel", ang=50)
    for y in (-150, -50, 50, 150):
        k.box((14, 12, 20), (0, y, 44), c=2, sh=0.95)
        k.lathe([(8.2, -7), (9, -6), (9, 6), (8.2, 7)], 18, M=T(0, y, 51.5) @ RX(90), sh=0.95)
    for s in (-1, 1):
        k.box((40, 3, 30), (0, s * 198.4, 18), c=1, sh=0.8)
    k.grow = lambda p: 0.8 * (1 - smooth01(p.z / 40)) + 0.4 * smooth01(1.2 * wob(p, 50, 3))


def SM_Boiler_Pillar(k):
    drum(k, 90, 16, 0, 14, mat="Steel", r=2)
    k.plate(octo(74, 13), 8, (0, 0, 18), c=2)
    for a in range(0, 360, 45):
        p = polar(38, a + 22)
        k.tube(3, 5, (p[0], p[1], 13), seg=6, c=0.6, mat="Steel")
    # Riveted drum in four rings, with a pipe up each side and a glowing sight glass.
    for i, (z0, z1) in enumerate(((22, 92), (94, 164), (166, 236), (238, 296))):
        k.lathe([(26, z0), (27, z0 + 1.2), (27, z1 - 1.2), (26, z1)], 28, sh=(1.0, 0.88, 0.96, 0.9)[i], ang=30)
        for z in (z0 + 5, z1 - 5):
            for j in range(18):
                p = polar(27, 20 * j, z)
                k.rivet(p, (p[0], p[1], 0), 1.7, mat="Steel", seg=8)
    for z in (93, 165, 237):
        k.lathe([(27, z - 4), (29.5, z - 3), (29.5, z + 3), (27, z + 4)], 28, mat="Steel")
    for a in (45, 165, 285):
        p = polar(35, a)
        k.tube(5.4, 280, (p[0], p[1], 20), seg=14, ang=50, mat="Rust")
        for z in (60, 150, 260):
            flange(k, (p[0], p[1], z), (0, 0, 1), 5.4)
    for a in (105, 225, 345):
        m = RZ(a) @ T(26.5, 0, 200) @ RY(90)
        k.lathe([(10, 0), (12.4, 1.4), (12.4, 3.2), (9.6, 4)], 24, M=m, closed=True, mat="Brass")
        k.lathe([(10, 1), (9, 2.6), (0, 3.4)], 20, M=m, mat="Amber", sh=0.85)
    k.plate(octo(74, 13), 10, (0, 0, 301), c=2)
    drum(k, 90, 16, 306, 320, mat="Steel", r=2)
    k.grow = lambda p: 0.85 * (1 - smooth01(p.z / 90)) + 0.35 * smooth01(1.3 * wob(p, 50, 3))


def SM_Boiler_Light(k):
    """A caged gas flame on a post, fed by a pipe that coils up from a small tank."""
    k.lathe([(27, 0), (28, 2), (28, 6), (24, 8), (10, 9)], 28, ang=30)
    for i in range(6):
        p = polar(24, 60 * i, 6.5)
        k.tube(2.4, 3.6, p, seg=6, c=0.5)
    k.lathe([(6, 8), (5, 14), (4.4, 20), (4.4, 146)], 14, ang=50, mat="Rust")
    k.lathe([(9, 0), (11, 3), (11, 40), (8, 46), (3, 49)], 20, (14, 0, 9), mat="Rust")
    k.sweep([(14 - 14 * i / 60 + 6.4 * math.cos(i * 0.42), 6.4 * math.sin(i * 0.42), 58 + 1.4 * i) for i in range(61)], 1.4, 6, mat="Brass")
    gauge(k, T(14, 10.5, 34) @ RX(-90), 6)
    k.lathe([(4, 140), (9, 146), (20, 152), (22, 156), (20, 159), (15, 158), (0, 156)], 24)
    k.lathe([(0, 157), (9, 158), (13.5, 166), (13, 178), (8, 192), (3, 202), (0, 206)], 16, mat="Amber", lobe=lambda a, t: 1 + 0.10 * math.sin(a * 4 + t * 5), ang=80)
    for i in range(8):
        k.sweep(curve([(19, 0, 156), (24, 0, 170), (22, 0, 190), (10, 0, 208)], 10), 1.3, 6, M=RZ(45 * i))
    for z, r in ((172, 24), (190, 21.6)):
        k.torus(r, 1.2, (0, 0, z), seg=28, sides=6)
    k.lathe([(27, 202), (28, 204), (16, 211), (8, 214), (6, 218), (0, 220)], 28, mat="Rust")


def SM_Boiler_Big(k):
    """The furnace: a great riveted belly on legs, its door ajar on a bed of coals."""
    k.box((230, 190, 16), (-8, 0, 8), c=3, mat="Rust", sh=0.9)
    for x in (-80, 60):
        for y in (-66, 66):
            k.box((26, 22, 30), (x, y, 30), c=3, mat="Rust", taper=(0.8, 0.8))
    m = T(-14, 0, 112) @ RY(90)
    k.lathe([(0, -104), (52, -99), (76, -84), (82, -70), (82, 66), (78, 78), (60, 88), (56, 92), (0, 92)], 40, M=m, ang=34)
    for z in (-68, -22, 24, 66):
        k.lathe([(82, -5), (85.5, -4), (85.5, 4), (82, 5)], 40, M=m @ T(0, 0, z), mat="Rust")
        for i in range(28):
            p = polar(85.4, 360 / 28 * i, z)
            k.rivet((m @ Vector(p)), (m.to_3x3() @ Vector((p[0], p[1], 0))), 2.2, mat="Steel", seg=8)
    f = T(78, 0, 100) @ RY(90)                                 # face plate and fire door
    k.lathe([(58, -2), (62, 0), (62, 6), (56, 9), (42, 9)], 36, M=f, mat="Rust")
    k.lathe([(43, 1), (43, 5), (0, 5)], 28, M=f, mat="Cinder", sh=1.2)
    k.lathe([(38, 5.4), (30, 9), (0, 11)], 22, M=f, mat="Amber", sh=lambda p: 0.5 + 0.35 * wob(p, 14, 2), lobe=lambda a, t: 1 + 0.10 * math.sin(a * 6))
    for i in range(7):
        k.box((74 - abs(i - 3) * 9, 3.4, 4), M=f @ RZ(90) @ T(0, -30 + 10 * i, 13), c=1, sh=0.75)
    d = T(86, 44, 100) @ RZ(62) @ T(0, -40, 0) @ RY(90)
    k.lathe([(42, -3), (44, 0), (42, 4), (30, 7), (0, 9)], 30, M=d, mat="Rust")
    k.box((84, 7, 4), M=d @ T(0, 0, 6), c=1.2)
    k.torus(8, 1.8, M=d @ T(0, -30, 10), seg=18, sides=6)
    # Chimney, feed pipe, gauges, ash.
    k.lathe([(26, 0), (24, 6), (22, 10), (22, 44), (26, 46), (26, 50), (20, 50)], 24, (-54, 0, 188), mat="Rust")
    pipe(k, [(20, -62, 172), (20, -86, 182), (10, -90, 150), (0, -90, 60), (0, -90, 14)], 7, n=40)
    pipe(k, [(20, 62, 172), (18, 84, 180), (0, 90, 150), (-30, 90, 60), (-30, 90, 14)], 5, n=40, mat="Brass")
    wheel(k, T(44, -40, 186) @ RX(24), 17, 2)
    k.tube(3, 16, M=T(44, -36, 172) @ RX(24), seg=10)
    for y, r in ((-20, 12), (14, 14)):
        gauge(k, T(70, y, 190) @ RY(62), r)
    for i in range(20):
        x, y = k.rng.uniform(84, 122), k.rng.uniform(-60, 60)
        s = k.rng.uniform(7, 17)
        k.rock((s * 1.2, s, s * 0.8), (x, y, s * 0.3), 12, mat="Cinder", sh=1.0)
    k.box((2, 2, 2), (-129, 0, 1), c=0, mat="Rust")
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 60)) + 0.8 * smooth01((p.x - 40) / 40) * smooth01(1 - abs(p.z - 170) / 40)


def SM_Boiler_Tall(k):
    """A stack: three pipes leaning into one, with a relief valve and a loose plate."""
    k.lathe([(54, 0), (55, 3), (55, 10), (50, 13), (30, 15)], 36, mat="Rust", ang=30)
    for i in range(12):
        k.tube(3.2, 4.4, polar(48, 30 * i, 11), seg=6, c=0.6)
    for i in range(3):
        a = 120 * i
        p, q = polar(34, a), polar(15, a)
        pipe(k, [(p[0], p[1], 12), (p[0], p[1], 90), (p[0] * 0.98, p[1] * 0.98, 130), (q[0], q[1], 176), (q[0], q[1], 206)], 13, seg=18, n=26, mat=("Rust", "Steel", "Rust")[i], ends=False)
        flange(k, (p[0], p[1], 40), (0, 0, 1), 13, bolts=8)
        flange(k, (p[0], p[1], 96), (0, 0, 1), 13, bolts=8)
    k.lathe([(27, 196), (33, 200), (34, 206), (34, 232), (30, 238), (22, 242), (22, 268), (28, 272), (30, 278), (24, 280), (18, 276), (0, 270)], 32)
    for i in range(16):
        p = polar(34, 22.5 * i, 212)
        k.rivet(p, (p[0], p[1], 0), 2, mat="Brass", seg=8)
    k.lathe([(17, 271), (0, 271.5)], 20, mat="Cinder", sh=1.3)
    wheel(k, RZ(60) @ T(44, 0, 132) @ RY(90), 15, 1.9)
    k.tube(3.4, 24, M=RZ(60) @ T(20, 0, 132) @ RY(90), seg=10)
    gauge(k, RZ(180) @ T(30, 0, 160) @ RY(76), 11)
    k.box((30, 4, 44), M=RZ(290) @ T(0, 38, 60) @ RX(6), c=1.2, mat="Rust", sh=0.9)
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 80)) + 0.7 * smooth01((p.z - 240) / 30)


def SM_Boiler_Low(k):
    """A fallen pressure drum, dented, in a drift of coal and lost wheels."""
    m = T(-6, 0, 36) @ RZ(18) @ RY(90)

    def dent(p):
        q = Vector((20, -20, 72))
        d = (Vector(p) - q).length
        return Vector(p) + Vector((0, 4, -10)) * max(0, 1 - d / 34) ** 2 * 1.4
    k.lathe([(0, -66), (24, -62), (33, -52), *[(34, -46 + 13 * i) for i in range(8)], (33, 52), (24, 62), (0, 66)], 34, M=m, warp=dent, ang=36)
    for z in (-46, 0, 46):
        k.lathe([(34, -3.6), (36, -3), (36, 3), (34, 3.6)], 34, M=m @ T(0, 0, z), warp=dent, mat="Steel")
    k.lathe([(12, 0), (14, 1.5), (14, 5), (6, 6)], 20, M=m @ T(0, 0, 62), mat="Steel")
    pipe(k, [(m @ Vector((-34, 0, 26))), (m @ Vector((-44, 4, 26))), (m @ Vector((-48, 20, 20)))], 5, n=12)
    for i in range(46):
        p = polar(k.rng.uniform(30, 74), k.rng.uniform(0, 360))
        s = k.rng.uniform(6, 20)
        k.rock((s * 1.25, s, s * 0.8), (p[0], p[1], s * 0.25), 11, mat="Cinder" if i % 4 else "Rust")
    k.gear(26, 12, 7, M=T(50, 44, 13) @ RX(18), mat="Steel", sh=0.95)
    k.gear(17, 9, 6, M=T(-52, -48, 12) @ RY(24), mat="Brass")
    k.lathe([(79, 0), (76, 2.4), (40, 5), (0, 6)], 34, mat="Cinder", sh=0.75, lobe=lambda a, t: 1 + 0.05 * math.sin(a * 5) * (1 - t))
    k.grow = lambda p: 0.6 * smooth01(1.2 * wob(p, 40, 3))


def SM_Boiler_Clutter(k):
    for i in range(20):
        p = polar(k.rng.uniform(6, 52), 67 * i)
        s = k.rng.uniform(5, 14)
        k.rock((s * 1.25, s, s * 0.8), (p[0], p[1], s * 0.25), 11, mat="Cinder" if i % 3 else "Rust")
    k.gear(21, 11, 6, M=T(-18, 16, 8) @ RX(14), mat="Steel")
    k.gear(12, 8, 4.5, M=T(26, -20, 6) @ RY(-20), mat="Brass")
    k.gear(8, 7, 4, M=T(2, -36, 12) @ RX(70), mat="Steel", spokes=3)
    pipe(k, [(-48, -26, 6), (-20, -30, 7), (-6, -22, 8)], 5, n=10)
    for i in range(9):
        p = polar(k.rng.uniform(14, 48), 41 * i + 11, 2)
        k.tube(2.4, 9, M=T(*p) @ RZ(k.rng.uniform(0, 360)) @ RY(90), seg=8)
        k.tube(4, 2.6, M=T(*p) @ RZ(k.rng.uniform(0, 360)) @ RY(80), seg=6)
    wheel(k, T(30, 30, 9) @ RX(26) @ RY(12), 16, 1.8)
    k.sweep(curve([(-10, 44, 1), (0, 40, 24), (8, 38, 29), (20, 40, 20)], 10), 2, 6, mat="Rust")
    k.lathe([(58, 0), (56, 0.8), (0, 1.2)], 26, mat="Cinder", sh=0.6, lobe=lambda a, t: 1 + 0.05 * math.sin(a * 6))


def SM_Boiler_Breakable(k):
    """An ember cask: banded steel with hot light in its seams."""
    k.lathe([(31, 5), (34.5, 24), (35.4, 44), (34.5, 64), (31, 82)], 26, mat="Cinder", sh=1.15)
    for i in range(13):                                       # staves of plate, the light shows between
        a0, a1 = 360 / 13 * i + 1.8, 360 / 13 * (i + 1) - 1.8

        def stave(u, v, a0=a0, a1=a1):
            z = lerp(3, 86, v)
            r = 33 + 5.0 * math.sin(math.pi * v)
            p = polar(r, lerp(a0, a1, u))
            return (p[0], p[1], z)
        k.sheet(stave, 3, 8, t=2.2, ang=30, sh=k.rng.uniform(0.84, 1.0), cover=lambda p: 0.4 * smooth01(1.5 * wob(p, 26, 3)))
    for z, r in ((13, 36.4), (45, 39.0), (77, 36.4)):
        k.ring(r, 2.6, 6.5, (0, 0, z), seg=32, c=0.8, mat="Rust")
        for i in range(8):
            p = polar(r, 45 * i + 10, z)
            k.rivet(p, (p[0], p[1], 0), 1.7, mat="Brass", seg=8)
    k.lathe([(31, 83), (30, 86), (13, 87.4), (12, 85), (0, 85)], 26)
    k.lathe([(12, 84), (12, 85.4), (0, 85.4)], 18, mat="Amber", sh=0.75)
    for a in (0, 60, 120):
        k.box((26, 2.6, 2.2), M=T(0, 0, 87.2) @ RZ(a), c=0.6, mat="Rust")
    k.lathe([(6, 86), (6, 89), (3, 90), (0, 90)], 12, mat="Brass")
    k.lathe([(33, 0), (34, 2), (32, 6), (0, 6)], 26, mat="Rust", sh=0.8)
    k.tube(3.6, 5, M=T(37.5, 0, 45) @ RY(90), seg=12, mat="Brass")


# ---------------------------------------------------------------- Glass Reef

def SM_Reef_Floor(k):
    """Coral that has grown into plates, close together, with sand and small shells caught between."""
    k.tile = True
    bed(k, "Bone", -3.0, 1.4, 24, 3, rim=-3.2, sh=0.82)
    for i, poly in enumerate(crazy(31, 17, 68)):
        flag(k, poly, 0 if any(t for _, t in poly) else -k.rng.choice((0, 0.3, 0.7)), 8, gap=7.0, r=4.2, rough=0.8, chip=0.9, dome=0.8, step=13,
             sh=1.0, cover=lambda p: 0.75 * smooth01(1.3 * wob(p, 95, 4)))
    pebbles(k, 14, ("Shell", "Coral"), (3, 8), -2.4, 170)
    for x, y in ((-60, 104), (96, 22), (-112, -70)):
        for i in range(4):
            shard(k, (x + k.rng.uniform(-9, 9), y + k.rng.uniform(-9, 9), -3), (k.rng.uniform(-1, 1), k.rng.uniform(-1, 1), 0.22), 8, 1.8, sh=0.9)


def SM_Reef_FloorAlt(k):
    """Bone-white sand combed into rings, with big flat shells sunk in it."""
    k.tile = True

    def sand(x, y):
        calm = smooth01((200 - max(abs(x), abs(y))) / 45)
        a = math.sin(math.hypot(x - 46, y + 30) * 0.19 + 1.3 * wob((x, y, 0), 90, 2)) * 1.1
        return lerp(-3.2, -1.6 + a + 1.3 * wob((x, y, 5), 70, 3), calm)
    k.ground(sand, 46, sh=lambda p: 0.93 + 0.05 * (p.z + 1.6))
    k.box((400, 400, 10), (0, 0, -15), c=0, sh=0.4, part=0.0)
    for x, y, r, a in ((46, -30, 34, 20), (-96, 84, 24, 140), (110, 112, 18, 250), (-110, -96, 20, 60)):     # sand dollars
        k.lathe([(r, -2.5), (r * 0.98, -1.0), (r * 0.7, 0.4), (0, 1.4)], 30, (x, y, -0.4), mat="Coral", lobe=lambda t, s: 1 + 0.015 * math.cos(5 * t))
        for i in range(5):
            k.sheet(lambda u, v, i=i, r=r, x=x, y=y, a=a: (Vector(polar(r * lerp(0.14, 0.62, v), a + 72 * i + (u - 0.5) * 34 * math.sin(math.pi * min(1, v + 0.1)))) + Vector((x, y, 1.0 - 0.9 * v))),
                    3, 6, t=0.5, mat="Shell", sh=0.75)
    pebbles(k, 26, ("Shell", "Coral", "Bone"), (3, 9), -1.8, 175)
    starfish(k, -34, -118, -2.4, 17, "Coral")


def SM_Reef_FloorPath(k):
    """Scales of shell laid like roof tiles, each row lying on the one behind it, with crystal let into every third."""
    k.tile = True
    k.box((400, 400, 10), (0, 0, -15), c=0, mat="Coral", sh=0.5, part=0.0)
    w = 400 / 6
    for j in range(9):
        for i in range(7):
            x, y = -200 + w * (i + (0.5 if j % 2 else 0)), -200 + 50 * j + 6
            front = [(x - w * 0.485 * math.cos(math.radians(a)), y - 34 * math.sin(math.radians(a)) ** 0.8) for a in range(0, 181, 15)]
            poly = [(Vector(p), False) for p in [*front, (x + w * 0.485, y + 46), (x - w * 0.485, y + 46)]]
            for n in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                poly = cut(poly, Vector(n), 199.7, True)
            pts = [tuple(p) for p, _ in poly]
            pts = [p for n, p in enumerate(pts) if math.dist(p, pts[n - 1]) > 0.8]
            if len(pts) < 3 or max(p[0] for p in pts) - min(p[0] for p in pts) < 6 or max(p[1] for p in pts) - min(p[1] for p in pts) < 6:
                continue
            # The front edge is high, and the back dips under the next row.
            slope = lambda p, y=y: Vector((p.x, p.y, p.z - 3.4 * smooth01((p.y - y + 34) / 84)))
            k.plate(pts, 2.6, (0, 0, -1.5), c=0.8, mat="Coral" if (i + j) % 3 else "Bone", sh=k.rng.uniform(0.86, 1.0), warp=slope, ang=40)
            if (i + 2 * j) % 3 == 0 and abs(x) < 185 and -180 < y - 12 < 190:
                k.hull([(x - 5, y - 12, -1.9), (x + 5, y - 12, -1.9), (x, y - 23, -1.6), (x, y - 2, -2.4), (x, y - 12, 0.6)], mat="Crystal", sh=0.95)


def tubes(k, at, way, count, length, r, mat="Coral", spread=0.5):
    way = Vector(way).normalized()
    a = way.orthogonal().normalized()
    b = way.cross(a)
    for i in range(count):
        ang, f = i * 2.4, math.sqrt(i / count)
        base = Vector(at) + (a * math.cos(ang) + b * math.sin(ang)) * r * 1.8 * f * math.sqrt(count) * 0.55
        tip = base + (way + (a * math.cos(ang) + b * math.sin(ang)) * spread * f).normalized() * length * k.rng.uniform(0.6, 1.0)
        sponge(k, base, tip, r * 0.8, r * k.rng.uniform(0.85, 1.15), mat, 10, 6)


def branch(k, at, way, length, r, depth=3, mat="Coral", keep=lambda p: p):
    """Staghorn coral: forks into thinner arms with pale tips."""
    way = Vector(way).normalized()
    at = Vector(at)
    end = keep(at + way * length)
    mid = keep((at + end) / 2 + Vector([k.rng.uniform(-1, 1) for _ in range(3)]) * length * 0.10)
    k.sweep(curve([at, mid, end], 6), [r, r * 0.88, r * 0.70], 8, mat=mat, sh=lambda p: 0.74 + 0.26 * smooth01((p - at).length / length), tip=depth == 0,
            section=[(math.cos(a) * (1 + 0.10 * math.cos(3 * a)), math.sin(a)) for a in (math.tau * i / 8 for i in range(8))])
    if depth == 0:
        k.ball(r * 1.35, end, 8, 5, mat="Bone")
        return
    for i in range(2 if depth < 3 else 3):
        d = way + Vector([k.rng.uniform(-1, 1) for _ in range(3)]) * 0.62 + Vector((0, 0, 0.16))
        branch(k, end, d, length * k.rng.uniform(0.62, 0.84), r * 0.70, depth - 1, mat, keep)


def SM_Reef_Wall(k):
    """Grown, not built: brain coral, shelves and tubes in one white mass, split by a vein of crystal."""
    k.sill = "Coral"
    def face(u, v):
        y, z = lerp(-200, 200, u), lerp(0, 316, v)
        end = smooth01((200 - abs(y)) / 40)
        big = 5 + 9 * wob((0, y, z), 70, 4) + 3.2 * math.sin(6.5 * wob((0, y, z), 46, 9))
        return (8 + lerp(0, big, end), y, z)
    relief(k, face, 60, 48, sh=lambda p: 0.72 + 0.018 * p.x, cover=lambda p: 0.8 * smooth01(1.4 * wob(p, 80, 6) - 0.1) + 0.5 * (1 - smooth01(p.z / 60)))
    k.box((22, 400, 316), (-9, 0, 158), c=0, sh=0.35, part=0.0)
    k.stone((40, 399, 16), (0, 0, 312), r=6, rough=2.2, chip=1.4, grid=16)
    for y, z, s in ((-128, 40, 74), (150, 66, 60), (-40, 26, 48), (84, 24, 40), (-176, 150, 44)):
        brain(k, (24, s, s * 0.85), (13, y, z), y, seg=24, rows=14)
    for y, z, w in ((-60, 210, 70), (-86, 178, 52), (120, 236, 80), (146, 200, 56), (30, 262, 50)):    # shelf corals
        k.sheet(lambda u, v, y=y, z=z, w=w: (6 + 14 * v, y + (u - 0.5) * w * (0.6 + 0.4 * v), z + 3.5 * math.cos(u * 21) * v - 4 * v * v + 6 * v), 20, 3, t=3.0, mat="Bone",
                sh=lambda p: 0.75 + 0.012 * p.x)
    for y, z, s in ((36, 142, 1.0), (22, 104, 0.7), (56, 186, 0.75)):
        for i in range(6):
            shard(k, (9, y + k.rng.uniform(-14, 14), z + k.rng.uniform(-14, 14)), (0.75, k.rng.uniform(-0.8, 0.8), k.rng.uniform(-0.4, 1.0)), 13 * s, 4.6 * s)
    tubes(k, (9, -10, 58), (0.45, 0.1, 0.9), 6, 34, 6, spread=0.4)
    for i, p in enumerate(k.v):                              # keep inside the tile
        k.v[i] = Vector((min(p.x, 20 + 0.1 * (p.x - 20)) if p.x > 20 else p.x, max(-199.6, min(199.6, p.y)), max(0, p.z)))


def SM_Reef_WallAlt(k):
    """The ribs of something long dead, standing in the coral."""
    k.sill = "Coral"
    def face(u, v):
        y, z = lerp(-200, 200, u), lerp(0, 300, v)
        end = smooth01((200 - abs(y)) / 40)
        return (-2 + lerp(0, 5 + 7 * wob((0, y, z), 60, 14), end), y, z)
    relief(k, face, 40, 30, mat="Coral", sh=0.80, cover=lambda p: 0.7 * smooth01(1.4 * wob(p, 70, 6)))
    k.box((18, 400, 300), (-11, 0, 150), c=0, mat="Coral", sh=0.35, part=0.0)
    for i in range(6):
        y = -166.7 + 66.7 * i
        lean = 7 * math.sin(i * 1.9)
        k.sweep(curve([(8, y - lean, 0), (15, y, 60), (14, y + lean * 0.6, 160), (13, y + lean, 240), (6, y + lean, 300)], 18), [8.5, 7, 6.2, 5.6, 7], 12, flat=1.25,
                sh=lambda p: 0.82 + 0.18 * smooth01(p.z / 120))
        k.ball((22, 26, 20), (8, y - lean, 6), 14, 8)
    for i in range(8):                                        # backbone along the top
        y = -175 + 50 * i
        lump(k, (34, 40, 26), (2, y, 303), i, 0.10, seg=18, rows=10)
        k.sweep([(2, y, 304), (2, y + 25, 303), (2, y + 25.2, 303)], 8, 10, sh=0.8) if i < 7 else None
    k.box((12, 400, 12), (2, 0, 302), c=2, sh=0.7)
    for y, z in ((-134, 90), (0, 40), (66, 170), (134, 70)):
        burst(k, (4, y, z), (0.55, k.rng.uniform(-0.3, 0.3), 0.8), 6, 19, 4.6)
    tubes(k, (4, -70, 0), (0.25, 0, 1), 7, 60, 7, "Coral", 0.3)
    branch(k, (6, 100, 0), (0.1, 0.1, 1), 34, 4.6, 3, keep=lambda p: Vector((max(2, min(19, p.x)), p.y, p.z)))
    hold(k)


def SM_Reef_WallLow(k):
    k.sill = "Coral"
    k.box((26, 400, 40), (0, 0, 20), c=0, sh=0.5, part=0.0)
    for i in range(13):
        y = -184 + 30.7 * i
        s = k.rng.uniform(38, 50)
        (brain if i % 3 == 0 else lump)(k, (40, s, k.rng.uniform(52, 62)), (k.rng.uniform(-2, 2), y, 28), i, **(dict(seg=26, rows=16) if i % 3 == 0 else dict(bumps=0.2, mat="Coral")))
    for y in (-120, 26, 140):
        burst(k, (0, y, 40), (-0.3, 0.1, 1), 5, 20, 4.4)
    for i, p in enumerate(k.v):
        k.v[i] = Vector((max(-20, min(20, p.x)), max(-199.6, min(199.6, p.y)), max(0, min(60, p.z))))
    k.grow = lambda p: 0.7 * smooth01(1.3 * wob(p, 55, 3))


def SM_Reef_Pillar(k):
    """A trunk of twisted coral, wider at both ends, with crystal showing where it has split."""
    def trunk(a, t):
        return 1 + 0.16 * math.cos(5 * a + t * 5.5) + 0.05 * math.cos(11 * a - t * 9)
    prof = [(42, 0), (38, 12), (30, 34), (25, 66), (23, 110), (22.5, 150), (23, 190), (25, 230), (30, 268), (37, 298), (41, 316), (39, 320)]
    k.lathe([(table([r for r, _ in prof], i / 40), 320 * i / 40) for i in range(41)], 40, lobe=trunk, ang=80, sh=0.95,
            warp=lambda p: Vector((p.x, p.y, p.z)) * 1.0 + Vector((wob(p, 26, 1), wob(p, 26, 2), 0)) * 2.4)
    for i in range(9):
        a = 40 * i + 8
        p = polar(33, a, 0)
        s = k.rng.uniform(20, 34)
        (brain if i % 2 else lump)(k, (s, s, s * 1.1), (p[0], p[1], s * 0.3), i, **(dict(seg=22, rows=14) if i % 2 else dict(mat="Coral")))
    for a, z, s in ((30, 150, 1.0), (170, 210, 0.8), (285, 110, 0.9)):
        d = Vector(polar(1, a))
        burst(k, d * 20 + Vector((0, 0, z)), d + Vector((0, 0, 0.6)), 7, 24 * s, 5 * s)
    for a, z in ((90, 80), (230, 170), (330, 240)):
        d = Vector(polar(1, a))
        for j in range(3):
            k.sheet(lambda u, v, d=d, z=z + 13 * j: d * (18 + 17 * v) + Vector((-d.y, d.x, 0)) * (u - 0.5) * 34 * (0.5 + 0.5 * v) + Vector((0, 0, z + 3 * math.cos(u * 18) * v)), 14, 3, t=2.6,
                    mat="Bone")
    k.grow = lambda p: 0.7 * smooth01(1.3 * wob(p, 50, 3)) + 0.5 * (1 - smooth01(p.z / 50))


def SM_Reef_Light(k):
    """Crystals alight in a coral cup, on a stem of three twisted arms."""
    for i in range(3):
        k.sweep([polar(9 + 8 * (abs(t / 16 - 0.55) * 1.6) ** 2, 120 * i + 17 * t, 9.2 * t) for t in range(18)], [6, 4.4, 4, 4.6, 5], 10, sh=0.95)
    for i in range(7):
        s = k.rng.uniform(14, 24)
        p = polar(17, 51 * i)
        lump(k, (s, s, s * 0.8), (p[0], p[1], s * 0.25), i, mat="Coral")
    k.sheet(lambda u, v: Vector(polar(lerp(7, 28, v) * (1 + 0.10 * math.cos(u * 7 * math.tau) * v), 360 * u, 154 + 20 * v * v)), 42, 6, t=3, wrap=True, mat="Coral",
            sh=lambda p: 0.8 + 0.2 * smooth01((p.z - 154) / 20))
    burst(k, (0, 0, 160), (0, 0, 1), 11, 58, 7.5, 0.55, sh=1.1)
    for a in (60, 200, 310):
        p = polar(12, a, 60 + a * 0.12)
        shard(k, p, (p[0], p[1], 9), 14, 3)


def SM_Reef_Big(k):
    """A geode as big as a cart, cracked open. The hollow is full of crystal and light."""
    def crust(u, v, r=1.0):
        a = math.radians(lerp(28, 332, u))
        b = math.radians(lerp(-24, 88, v))
        n = Vector((math.cos(b) * math.cos(a), math.cos(b) * math.sin(a), math.sin(b)))
        q = r * (1 + 0.09 * wob(n, 0.5, 3) + 0.035 * math.sin(10 * wob(n, 0.6, 8)))
        return Vector((n.x * 112 * q - 4, n.y * 97 * q, 40 + n.z * 116 * q))
    k.sheet(crust, 40, 16, t=lambda u, v: 13, sh=lambda p: 0.72 + 0.28 * smooth01(p.z / 90), ang=80, cover=lambda p: 0.8 * smooth01(1.3 * wob(p, 60, 4)))
    k.sheet(lambda u, v: crust(u, v, 0.80), 30, 12, t=2, mat="Crystal", sh=lambda p: 0.36 + 0.3 * wob(p, 22, 3), ang=10)
    for i in range(46):                                      # lining, all pointing at the middle
        u, v = (i * 0.618) % 1.0, 0.10 + 0.86 * ((i * 0.7549) % 1.0)
        p = crust(u, v, 0.83)
        shard(k, p, Vector((26, 0, 46)) - p, k.rng.uniform(20, 46), k.rng.uniform(4.5, 9), sh=0.95)
    for x, y, h in ((40, -20, 54), (30, 26, 40), (58, 8, 30), (4, -4, 66), (74, -34, 22), (70, 38, 26)):
        shard(k, (x, y, 4), (k.rng.uniform(-0.3, 0.4), k.rng.uniform(-0.3, 0.3), 1), h, h * 0.17, sh=1.1)
    for i in range(16):
        a = -40 + 5.4 * i
        p = polar(k.rng.uniform(86, 118), a)
        s = k.rng.uniform(8, 24)
        k.rock((s * 1.3, s, s * 0.7), (p[0], p[1], s * 0.2), 12, mat="Coral" if i % 3 else "Bone")
    tubes(k, (-90, 62, 0), (-0.2, 0.15, 1), 7, 64, 8, spread=0.3)
    brain(k, (74, 60, 54), (-70, -68, 16), 3, seg=26, rows=16)
    branch(k, (-6, 92, 20), (0, 0.2, 1), 40, 6, 3, keep=lambda p: Vector((p.x, min(99, p.y), p.z)))


def SM_Reef_Tall(k):
    """A spire of crystal with coral climbing its foot."""
    for x, y, r, h, lean in ((0, 0, 21, 278, 0.02), (24, 12, 13, 188, 0.12), (-20, 16, 12, 150, 0.13), (6, -25, 14, 206, 0.12), (-22, -14, 10, 112, 0.2), (32, -18, 9, 92, 0.3)):
        shard(k, (x, y, 4), (x * lean / 20, y * lean / 20, 1), h, r, sh=1.0)
    for i in range(10):
        a = 36 * i
        p = polar(38, a)
        s = k.rng.uniform(22, 38)
        (brain if i % 3 == 0 else lump)(k, (s, s, s * 0.9), (p[0], p[1], s * 0.25), i, **(dict(seg=22, rows=14) if i % 3 == 0 else dict(mat="Coral" if i % 2 else "Bone")))
    for a in (30, 150, 260):
        p = polar(40, a, 10)
        branch(k, p, (p[0] * 0.012, p[1] * 0.012, 1), 24, 4, 2)
    burst(k, polar(34, 200, 10), (-0.6, -0.3, 0.8), 6, 40, 6)
    k.box((1, 1, 1), (54.5, 0, 0.5), c=0)
    k.box((1, 1, 1), (-54.5, 0, 0.5), c=0)
    k.box((1, 1, 1), (0, 54.5, 0.5), c=0)
    k.box((1, 1, 1), (0, -54.5, 0.5), c=0)


def SM_Reef_Low(k):
    brain(k, (128, 116, 104), (-6, 0, 16), 1, folds=13, depth=0.055, seg=64, rows=40, cover=lambda p: 0.65 * smooth01(1.2 * wob(p, 50, 4)))
    for x, y, s in ((56, 30, 44), (46, -48, 38), (-52, -56, 40), (-58, 46, 36), (4, 66, 30)):
        lump(k, (s, s, s * 0.95), (x, y, s * 0.26), x, mat="Bone" if s < 38 else "Coral", bumps=0.14)
    burst(k, (30, -14, 50), (0.5, -0.2, 0.8), 6, 26, 5.4)
    tubes(k, (60, -4, 4), (0.4, 0, 1), 6, 34, 6, "Coral")
    for i, p in enumerate(k.v):
        if p.z < 0:
            k.v[i] = Vector((p.x, p.y, 0))


def SM_Reef_Clutter(k):
    for i in range(8):
        p = polar(k.rng.uniform(10, 50), 47 * i)
        cockle(k, T(p[0], p[1], 0) @ RZ(83 * i) @ RX(k.rng.uniform(-10, 10)), k.rng.uniform(6, 14), ("Shell", "Bone", "Coral")[i % 3])
    starfish(k, 30, 28, 0.5, 15)
    starfish(k, -38, -22, 0.5, 11, "Shell")
    branch(k, (-14, 16, 0), (0.2, 0.2, 1), 9, 2.4, 2)
    burst(k, (12, -26, 0), (0.1, 0, 1), 6, 24, 4)
    lump(k, (26, 22, 16), (-22, 42, 4), 3, mat="Coral")
    for i in range(12):
        p = polar(k.rng.uniform(16, 54), 31 * i + 9)
        s = k.rng.uniform(4, 10)
        k.rock((s * 1.3, s, s * 0.6), (p[0], p[1], s * 0.2), 10, mat="Coral")
    k.lathe([(58, 0), (55, 1.0), (0, 1.6)], 28, sh=0.9, lobe=lambda a, t: 1 + 0.05 * math.sin(a * 5) + 0.03 * math.sin(a * 9))


def SM_Reef_Breakable(k):
    """A spiral shell standing on its point, stopped with a crystal that lights it from inside."""
    turns = 3.4
    path = []
    for i in range(70):
        t = i / 69
        r = 27 * (1 - t) ** 0.85 + 1
        a = turns * 360 * t
        path.append(polar(r, a, 22 + 62 * t ** 0.9))
    k.sweep(path, lambda t: 17.5 * (1 - t) ** 0.85 + 1.2, 14, sh=lambda p: 0.82 + 0.18 * smooth01(p.z / 60), wear=0.0, cover=lambda p: 0.5 * smooth01(1.4 * wob(p, 24, 2)))
    for i in range(0, 58, 4):                                # knobs along the whorl
        p = Vector(path[i])
        d = Vector((p.x, p.y, 0)).normalized()
        r = 17.5 * (1 - i / 69) ** 0.85
        k.lathe([(r * 0.34, 0), (r * 0.2, r * 0.3), (0, r * 0.55)], 8, M=aim(d + Vector((0, 0, 0.4)), p + d * r * 0.92), mat="Bone")
    k.lathe([(18, -2), (21, 0), (21, 4), (17, 6), (13, 2)], 24, M=T(27, 0, 21) @ RX(82), closed=True, mat="Coral")
    burst(k, (27, -5, 21), (0.15, -1, 0.25), 6, 16, 5.4, 0.7, sh=1.1)
    for i in range(6):
        p = polar(27, 60 * i + 20)
        s = k.rng.uniform(13, 22)
        lump(k, (s, s, s * 0.8), (p[0], p[1], s * 0.25), i, mat="Coral")
    for a in (0, 120, 240):
        q = polar(14, a + 40, 20 + a / 12)
        shard(k, q, (q[0], q[1], 4), 9, 2.2)
    for x, y in ((39.5, 0), (-39.5, 0), (0, 39.5), (0, -39.5)):
        k.rock((9, 9, 5), (x * 0.9, y * 0.9, 1.6), 10, mat="Coral")
    k.lathe([(3, 82), (1.4, 87), (0, 90)], 8, mat="Bone")


# ---------------------------------------------------------------- Star Vault

def star_line(k, a, b, w=1.6, z=-0.2, mat="Brass"):
    a, b = Vector((*a, 0)), Vector((*b, 0))
    d = b - a
    k.box((d.length, w, 1.4), M=T(*((a + b) / 2)) @ T(0, 0, z) @ RZ(math.degrees(math.atan2(d.y, d.x))), c=0.3, mat=mat)


def stud(k, x, y, r=3.0, z=0.0, mat="Glow2"):
    k.lathe([(r * 1.5, -0.6), (r * 1.5, 0.4), (r * 1.1, 0.8)], 16, (x, y, z), mat="Brass")
    k.lathe([(r * 1.05, 0.5), (r * 0.7, 1.2), (0, 1.5)], 14, (x, y, z), mat="Crystal" if mat == "Glow2" else mat, sh=1.3)


def SM_Star_Floor(k):
    """Four great slabs of polished starstone. Brass runs where they meet, and arcs that close to full circles
    where four tiles touch, whichever way each is turned."""
    k.tile = True
    k.box((400, 400, 14), (0, 0, -8.6), c=0, mat="Brass", sh=0.9, part=0.0)
    for q in range(4):
        m = RZ(90 * q)
        arc = [(200 - polar(96, a)[0], 200 - polar(96, a)[1]) for a in range(0, 91, 9)]          # from (104, 200) to (200, 104)
        k.plate([(1.6, 1.6), (200, 1.6)] + arc[::-1] + [(1.6, 200)], 7, (0, 0, -3.5), M=m, c=0.7, sh=k.rng.uniform(0.9, 1.0))
        inner = [(200 - polar(92, a)[0], 200 - polar(92, a)[1]) for a in range(0, 91, 9)]
        k.plate([(200, 200)] + inner, 7, (0, 0, -3.5), M=m, c=0.7, sh=0.86)
        for r, a in ((150, 45), (62, 22), (62, 68)):
            p = polar(r if r < 100 else 206, a)
            stud(k, *(m @ Vector((p[0], p[1], 0))).to_2d(), 2.6 if r < 100 else 4.2)
    k.lathe([(17, -3), (17, 0.1), (15, 0.6), (0, 0.8)], 32, mat="Brass")
    for i in range(8):
        k.box((9, 1.2, 0.8), M=RZ(45 * i) @ T(9, 0, 0.9), c=0.2, mat="Starstone")


def SM_Star_FloorAlt(k):
    """A brass dial let into the floor: rings of graduation round a small sky."""
    k.tile = True
    k.box((400, 400, 12), (0, 0, -14), c=0, mat="Starstone", sh=0.5, part=0.0)
    for q in range(4):
        arc = [polar(186, a)[:2] for a in range(2, 89, 7)]
        pts = [(199.4, 199.4), (1.2, 199.4)] + [(1.2, 186)] + [(p[0], p[1]) for p in reversed(arc)] + [(186, 1.2), (199.4, 1.2)]
        k.plate(pts, 8, (0, 0, -4), c=1.0, M=RZ(90 * q), mat="Starstone", sh=0.95)
    for r, w in ((184, 12), (150, 5), (112, 9), (60, 7)):
        k.ring(r, w, 8, (0, 0, -4), seg=64, c=0.9)
    k.ticks(167, 72, (8, 1.4, 1.2), -0.6, long_every=6, mat="Brass")
    for r1, r0, n, off in ((171.5, 150.6, 12, 0), (144.5, 112.6, 8, 11), (102.6, 60.6, 6, 4), (52.6, 14, 5, 0)):
        for i in range(n):
            a0, a1 = 360 / n * i + 0.7 + off, 360 / n * (i + 1) - 0.7 + off
            k.plate(arc_band(r0, r1, a0, a1, max(3, int((a1 - a0) / 7))), 6, (0, 0, -3.6 - 0.3 * (i % 2)), c=0.7, mat="Starstone", sh=k.rng.uniform(0.82, 1.0))
    k.lathe([(13, -3), (13, 0.2), (10, 1.0), (0, 1.6)], 28)
    for r, a in ((131, 40), (131, 215), (84, 120), (84, 300), (35, 20)):
        p = polar(r, a)
        stud(k, p[0], p[1], 4)


def SM_Star_FloorPath(k):
    """Dark slabs with a constellation set in them: lit studs, joined by fine brass lines."""
    k.tile = True
    k.box((400, 400, 14), (0, 0, -13), c=0, mat="Brass", sh=0.35, part=0.0)
    for i, (x0, x1) in enumerate(((-200, -110), (-110, 110), (110, 200))):
        for j, (y0, y1) in enumerate(((-200, -67), (-67, 67), (67, 200)) if i == 1 else ((-200, 0), (0, 200))):
            k.stone((x1 - x0 - 1.4, y1 - y0 - 1.4, 7), ((x0 + x1) / 2, (y0 + y1) / 2, -3.5), r=1.1, rough=0.1, chip=0.7, grid=40, sh=k.rng.uniform(0.86, 1.0), skip=("-z",))
    for s in (-1, 1):
        k.box((3.0, 400, 1.6), (s * 110, 0, -0.5), c=0.3, mat="Brass")
    stars = [(-84, -150, 4), (-30, -96, 3), (40, -120, 5), (74, -40, 3), (6, -10, 6), (-62, 38, 3.4), (-18, 92, 4.4), (58, 70, 3), (80, 150, 4)]
    for a, b in ((0, 1), (1, 2), (2, 3), (1, 4), (4, 5), (5, 6), (6, 7), (7, 8)):
        star_line(k, stars[a][:2], stars[b][:2], 1.3)
    for x, y, r in stars:
        stud(k, x, y, r)


def SM_Star_Wall(k):
    """Panels of starstone between slim brass ribs. High up runs the ecliptic, a slow brass wave with stars on it."""
    k.sill = "Starstone"
    k.box((18, 400, 300), (-10, 0, 150), c=0, sh=0.4, part=0.0)
    for i in range(4):
        y = -150 + 100 * i
        k.stone((14, 90, 208), (6, y, 128), r=1.6, rough=0.15, chip=0.8, grid=40, skip=("-x",), sh=k.rng.uniform(0.88, 1.0))
        k.stone((18, 98.8, 24), (6, y, 12), r=2.0, rough=0.2, grid=36, skip=("-x",), sh=0.95)
        k.stone((14, 98.8, 58), (4, y, 262), r=1.6, rough=0.15, grid=40, skip=("-x",), sh=0.92)
    for i in range(5):
        y = -200 + 100 * i
        w = 4.4 if i in (0, 4) else 8.8
        yy = y + (2.2 if i == 0 else (-2.2 if i == 4 else 0))
        k.box((8, w, 268), (12, yy, 158), c=1.2 if 0 < i < 4 else 0.4, mat="Brass")
        k.box((14, w + (4 if 0 < i < 4 else 0), 8), (12, yy, 28), c=1, mat="Brass")
    k.box((40, 400, 10), (0, 0, 315), c=2, mat="Brass")
    k.stone((36, 399.6, 18), (0, 0, 301), r=2, rough=0.2, grid=40)
    k.sweep([(14.5, -200 + 10 * i, 262 + 20 * math.sin(math.tau * i / 40)) for i in range(41)], 1.8, 8, mat="Brass")
    for i in range(1, 40, 3):
        y = -200 + 10 * i
        k.ball((5, 6.4, 6.4), (15.4, y, 262 + 20 * math.sin(math.tau * i / 40)), 10, 6, mat="Crystal" if i % 2 else "Amber", sh=1.1)
    for y, seed in ((-150, 1), (50, 2)):                      # etched charts on two panels
        m = T(13.2, y, 140) @ RY(90)
        for r in (34, 24, 13):
            k.ring(r, 1.3, 1.2, M=m, seg=40, mat="Brass")
        k.ticks(29, 24, (4, 1, 1), 0.2, M=m, mat="Brass")
        for i in range(5):
            p = polar(8 + 7 * i, 77 * i * seed)
            k.lathe([(2.4, 0), (1.5, 1.4), (0, 1.8)], 10, M=m @ T(*p), mat="Crystal", sh=1.2)
    k.grow = lambda p: 0.5 * (1 - smooth01(p.z / 60))


def SM_Star_WallAlt(k):
    """An open lattice of brass circles before a black window full of stars."""
    k.sill = "Starstone"
    k.box((10, 400, 300), (-13, 0, 150), c=0, mat="Starstone", sh=1.0, part=0.0)
    k.stone((30, 399.6, 34), (2, 0, 17), r=2.4, rough=0.2, grid=40, mat="Starstone", sh=0.95)
    k.box((40, 400, 12), (0, 0, 314), c=2)
    k.stone((34, 399.6, 20), (0, 0, 299), r=2, rough=0.2, grid=40, mat="Starstone")
    for y in (-196, 0, 196):
        k.box((16, 8, 260), (10, y, 162), c=1.6)
    for s in (-1, 1):
        m = T(9, s * 98, 162) @ RY(90)
        k.ring(92, 7, 9, M=m, seg=64, c=1.4)
        k.ring(58, 4, 6, M=m @ T(0, 0, 3), seg=52, c=0.9)
        k.ring(26, 4, 6, M=m @ T(0, 0, 3), seg=36, c=0.9)
        k.ticks(88.5, 48, (4, 1.4, 1.6), 4.8, long_every=4, M=m, mat="Starstone", sh=0.6)
        for i in range(6):
            k.box((68, 3, 4), M=m @ RZ(60 * i + 15 * s) @ T(56, 0, 1.5), c=0.8)
        k.ball((20, 20, 12), M=m @ T(0, 0, 5), seg=20, rows=10, mat="Amber", sh=0.85)
        for r, a in ((56, 40), (56, 190), (90, 285)):
            p = polar(r, a * s)
            k.ball((9, 9, 8), M=m @ T(p[0], p[1], 6), seg=14, rows=8, mat="Crystal", sh=1.1)
        for a in (45, 135, 225, 315):                         # corner stars fill the square
            p = polar(116, a)
            k.box((30, 2.6, 3), M=m @ T(p[0], p[1], 0) @ RZ(a), c=0.6)
            k.box((14, 2.6, 3), M=m @ T(p[0], p[1], 0) @ RZ(a + 90), c=0.6)
    hold(k, 200)


def SM_Star_WallLow(k):
    k.sill = "Starstone"
    k.stone((36, 399.6, 14), (0, 0, 7), r=2, rough=0.2, grid=40, sh=0.95)
    k.box((24, 400, 26), (0, 0, 25), c=0, sh=0.5, part=0.0)
    for i in range(8):
        y = -175 + 50 * i
        k.lathe([(9, 0), (11, 3), (6, 9), (8.6, 18), (6, 27), (10, 31), (10, 34)], 20, (0, y, 13), mat="Brass")
        for s in (-1, 1):
            k.stone((6, 26, 26), (s * 13, y + 25 if i < 7 else y - 375 + 25 - 0, 26), r=1, rough=0.1, grid=30, sh=0.9) if i < 7 else None
    k.stone((40, 399.6, 11), (0, 0, 52.5), r=2.4, rough=0.2, grid=40)
    k.box((7, 400, 1.6), (0, 0, 59.2), c=0.4, mat="Brass")
    for i in range(8):
        k.lathe([(3.6, 0), (2.4, 0.7), (0, 0.9)], 12, (0, -175 + 50 * i, 59.1), mat="Crystal", sh=1.2)
    hold(k, 200)


def SM_Star_Pillar(k):
    """Black shaft with a brass spiral climbing it, a star at every turn."""
    drum(k, 90, 20, 0, 16, r=2)
    k.lathe([(40, 16), (41, 18), (40, 24), (33, 28), (31, 32)], 40, mat="Brass")
    k.lathe([(28, 30), (28.6, 32), *[(28.6 - 2.6 * math.sin(math.pi * i / 10), 34 + 24.4 * i) for i in range(11)], (28, 282)], 12, ang=24, spin=15, sh=0.95)
    n = 90
    k.sweep([polar(28.4 - 2.4 * math.sin(math.pi * i / n), 9 * i, 38 + 236 * i / n) for i in range(n + 1)], 2.2, 8, mat="Brass")
    for i in range(5, n, 10):
        p = polar(30.6 - 2.4 * math.sin(math.pi * i / n), 9 * i, 38 + 236 * i / n)
        k.ball(8.4, p, 12, 8, mat="Crystal" if i % 20 == 5 else "Amber", sh=1.1)
    k.lathe([(29, 280), (33, 284), (40, 291), (42, 297), (40, 302)], 40, mat="Brass")
    k.ticks(41.4, 36, (1.4, 1.4, 5), 297, long_every=6, mat="Starstone", sh=0.6)
    drum(k, 90, 20, 302, 320, r=2)


def SM_Star_Light(k):
    """An armillary lamp: a small caught star in three turning rings."""
    k.lathe([(27, 0), (28, 2), (27, 5), (18, 8), (8, 11), (5, 20), (3.6, 34), (3.2, 90), (4.6, 94), (3.2, 98), (3.2, 140), (6, 146), (2.4, 152)], 28, ang=40)
    for i in range(4):
        k.sweep(curve([(25, 0, 4), (15, 0, 20), (4, 0, 44)], 9), [2.4, 1.8, 1.4], 7, M=RZ(90 * i))
    c = T(0, 0, 186)
    k.sweep([(0, 34 * math.cos(math.radians(a)) * 0.86, 186 + 34 * math.sin(math.radians(a))) for a in range(-180, 1, 15)], 2.0, 8)
    for r, m, w in ((28.5, RX(24), 3.4), (24, RY(62) @ RX(20), 3.0), (19.6, RX(-68), 2.6)):
        k.ring(r, 2.0, w, M=c @ m, seg=48, c=0.5)
        k.ticks(r, 24, (0.9, 0.9, w * 0.6), 0, M=c @ m, mat="Starstone", sh=0.6)
    k.ball(21, (0, 0, 186), 22, 14, mat="Amber", sh=0.95)
    for i in range(8):
        k.lathe([(2.6, 0), (0, 8)], 6, M=c @ RZ(45 * i) @ RY(90 - 24 * (i % 2)) @ T(0, 0, 9.5), mat="Amber", ang=20)
    k.lathe([(3.4, 217), (2.0, 218.6), (0, 220)], 12)


def SM_Star_Big(k):
    """The great orrery: worlds on long arms round a caught sun."""
    k.stone((220, 176, 14), (0, 0, 7), r=2.6, rough=0.3, grid=34, mat="Starstone")
    k.lathe([(80, 14), (82, 16), (82, 24), (76, 28), (40, 30)], 48)
    k.ticks(81.6, 48, (1.6, 1.6, 6), 20, long_every=4, mat="Starstone", sh=0.6)
    k.gear(58, 26, 7, (0, 0, 34), spokes=6)
    k.lathe([(15, 30), (12, 40), (8, 52), (8, 116), (12, 122), (14, 130), (6, 138)], 24)
    k.gear(26, 14, 6, (34, 0, 46), spokes=4, sh=0.95)
    k.lathe([(5, 28), (5, 54), (0, 56)], 12, (34, 0, 0))
    k.ball(50, (0, 0, 160), 24, 16, mat="Amber", sh=lambda p: 0.72 + 0.25 * wob(p, 14, 3))
    for i in range(12):
        k.lathe([(4.4, 0), (0, 16)], 6, M=T(0, 0, 160) @ RZ(30 * i) @ RY(90) @ T(0, 0, 23), mat="Brass", ang=20)
    for r, z, a, size, mat in ((48, 60, 20, 15, "Crystal"), (70, 78, 145, 22, "Teal"), (96, 98, 262, 27, "Brass"), (112, 118, 60, 18, "Starstone")):
        k.lathe([(9, -4), (11, -2), (11, 2), (9, 4)], 20, (0, 0, z))
        m = RZ(a) @ T(0, 0, z)
        k.sweep(curve([(8, 0, 0), (r * 0.5, 0, 0), (r * 0.86, 0, 6), (r, 0, 24)], 14), 2.2, 8, M=m)
        k.sweep(curve([(-8, 0, 0), (-26, 0, 0)], 4), 2.2, 8, M=m)
        k.ball((13, 13, 13), M=m @ T(-30, 0, 0), seg=14, rows=8)
        if abs((m @ Vector((r, 0, 0))).y) < 96:
            k.ball(size, M=m @ T(r, 0, 24 + size * 0.5), seg=22, rows=14, mat=mat, sh=0.95)
            k.ring(size * 0.72, 1.4, 1.6, M=m @ T(r, 0, 24 + size * 0.5) @ RX(26), seg=30, c=0.3)
    for r, m in ((78, RX(18)), (70, RX(66) @ RY(8)), (62, RY(74))):
        k.ring(r, 3.4, 4.4, M=T(0, 0, 160) @ m, seg=56, c=0.9)
        k.ticks(r, 24, (1.2, 1.2, 2.8), 0, M=T(0, 0, 160) @ m, mat="Starstone", sh=0.6)
    for sx in (-1, 1):
        for sy in (-1, 1):
            k.box((20, 20, 24), (sx * 112, sy * 82, 12), c=2.6, mat="Starstone")
            k.lathe([(8, 24), (6, 28), (7, 32), (0, 36)], 16, (sx * 112, sy * 82, 0))
    k.box((260, 6, 4), (0, 0, 2), c=1, mat="Brass", sh=0.8)
    k.box((6, 200, 4), (0, 0, 2), c=1, mat="Brass", sh=0.8)


def SM_Star_Tall(k):
    """A gnomon: a needle of black stone in a cradle of brass arcs, a star caught at its tip."""
    k.lathe([(54, 0), (55, 2), (55, 8), (50, 12), (44, 13)], 48)
    k.ticks(52, 36, (4, 1.6, 1.6), 11, long_every=6, mat="Starstone", sh=0.6)
    k.stone((58, 58, 16), (0, 0, 20), r=2, rough=0.2, grid=30, mat="Starstone")
    verts, w = [], ((21, 28), (17, 130), (11.5, 226), (0.6, 252))
    for r, z in w:
        verts += [(sx * r, sy * r, z) for sx, sy in ((1, 1), (-1, 1), (-1, -1), (1, -1))]
    faces = [(4 * a + i, 4 * a + (i + 1) % 4, 4 * a + 4 + (i + 1) % 4, 4 * a + 4 + i) for a in range(3) for i in range(4)]
    k.put(verts, faces + [(12, 13, 14, 15)], mat="Starstone", ang=8, wear=0.0)
    for i in range(4):
        a, b, c = (Vector(verts[4 * j + i]) for j in range(3))
        k.sweep([a, b, c, Vector(verts[12 + i])], [1.4, 1.2, 1.0, 0.6], 6, mat="Brass")
    for z in (70, 128, 182):
        s = lerp(20, 14, (z - 70) / 112)
        k.plate([(s, s), (-s, s), (-s, -s), (s, -s)], 5, (0, 0, z), c=1)
    for i in range(4):
        for j in range(4):
            z = 44 + 46 * j
            r = lerp(20.4, 12.4, (z - 28) / 198) + 0.4
            k.lathe([(2.6, 0), (1.6, 1.6), (0, 2.0)], 10, M=RZ(90 * i) @ T(r, k.rng.uniform(-6, 6), z) @ RY(90), mat="Crystal", sh=1.2)
    for a in (45, 135):
        k.sweep([(46 * math.cos(math.radians(t)), 0, 118 + 100 * math.sin(math.radians(t))) for t in range(-82, 263, 12)], 2.6, 8, M=RZ(a))
    k.ball(17, (0, 0, 262), 20, 12, mat="Amber")
    k.ring(14.6, 1.8, 2.6, M=T(0, 0, 262) @ RX(24), seg=36, c=0.4)
    k.lathe([(2, 270), (1, 276), (0, 280)], 8)


def SM_Star_Low(k):
    """A fallen star in its crater of glass, still warm."""
    for i in range(16):
        a = 22.5 * i
        r = k.rng.uniform(54, 66)
        p = polar(r, a)
        s = k.rng.uniform(22, 38)
        k.rock((s * 1.1, s, s * k.rng.uniform(0.7, 1.2)), (p[0], p[1], s * 0.2), 16, M=T(*p) @ RZ(a) @ RY(24) @ T(*(-Vector(p))))
    k.lathe([(52, 0), (52, 4), (34, 3), (0, 6)], 28, mat="Cinder", sh=1.1)
    k.hull([Vector([k.rng.gauss(0, 1) for _ in range(3)]).normalized() * k.rng.uniform(27, 33) + Vector((0, 0, 36)) for _ in range(26)], sh=1.0)
    for i in range(7):
        d = Vector([k.rng.uniform(-1, 1), k.rng.uniform(-1, 1), k.rng.uniform(0.0, 1.0)]).normalized()
        burst(k, Vector((0, 0, 36)) + d * 24, d, 4, 22, 5, 0.4, sh=1.1)
    for i in range(10):
        p = polar(k.rng.uniform(36, 72), 36 * i + 7)
        shard(k, (p[0], p[1], 0), (p[0], p[1], 50), k.rng.uniform(12, 28), k.rng.uniform(3, 5))


def SM_Star_Clutter(k):
    k.gear(20, 14, 4, M=T(-22, 14, 6) @ RX(12), spokes=5)
    k.gear(11, 9, 3.4, M=T(-2, 34, 3) @ RY(6), spokes=3)
    m = T(24, -18, 9) @ RY(28) @ RZ(20)                        # a small sextant
    k.plate(arc_band(20, 25, 200, 340, 14), 2.4, M=m, c=0.5)
    for a in (200, 270, 340):
        k.box((22, 2.4, 1.8), M=m @ RZ(a) @ T(11, 0, 0), c=0.5)
    k.lathe([(4, -3), (5, 0), (4, 4), (0, 4)], 14, M=m)
    k.tube(2.8, 22, M=T(-40, -30, 4) @ RZ(35) @ RY(86), seg=14, c=0.4)
    k.lathe([(3.8, 0), (4.6, 1), (4.6, 5), (3.8, 6)], 14, M=T(-40, -30, 4) @ RZ(35) @ RY(86), mat="Brass")
    k.ball(17, (36, 30, 8), 18, 12, mat="Starstone")
    k.ring(11, 1.4, 2, M=T(36, 30, 8) @ RX(30), seg=30, c=0.3)
    for i in range(11):
        p = polar(k.rng.uniform(16, 52), 33 * i + 5)
        s = k.rng.uniform(5, 13)
        k.rock((s * 1.3, s, s * 0.7), (p[0], p[1], s * 0.22), 11, mat="Starstone")
    for i in range(5):
        p = polar(k.rng.uniform(20, 46), 72 * i + 40)
        shard(k, (p[0], p[1], 0), (p[0], p[1], 30), 11, 2.6)
    sheet = lambda u, v: (-10 + 36 * (u - 0.5), -40 + 24 * (v - 0.5), 1.2 + 3.4 * abs(u - 0.5) ** 2 * 4)      # a curled chart
    k.sheet(sheet, 8, 2, t=0.5, mat="Linen")
    k.lathe([(56, 0), (55, 0.6), (0, 0.8)], 30, mat="Starstone", sh=0.7, lobe=lambda a, t: 1 + 0.06 * math.sin(a * 4) + 0.03 * math.sin(a * 9))
    k.lathe([(2, 0), (2, 24), (3.2, 26), (0, 30)], 8, M=T(4, -4, 0) @ RY(14))


def SM_Star_Breakable(k):
    """A jar of the night: dark glass with light in it, in a brass cage of meridians."""
    prof = [(20, 6), (29, 14), (33.5, 30), (33.5, 48), (27, 64), (16, 72), (13, 78)]
    k.lathe(prof, 32, mat="Starstone", ang=80, sh=1.0)
    k.lathe([(33.8, 36), (34.0, 39), (33.8, 42)], 32, mat="Crystal", sh=1.1)
    for i in range(8):
        k.sweep(curve([(23, 0, 3), (31, 0, 12), (36, 0, 30), (36, 0, 48), (29, 0, 65), (17, 0, 74), (14, 0, 80)], 16), 1.7, 7, M=RZ(45 * i))
    for z, r in ((22, 34.8), (56, 34.0)):
        k.torus(r, 1.5, (0, 0, z), seg=40, sides=6)
    k.lathe([(26, 0), (28, 2), (27, 6), (20, 8), (0, 8)], 32)
    for i in range(4):
        k.ball((14, 14, 9), polar(33, 90 * i + 45, 4), 12, 6)
    for i in range(14):
        a, z = 137.5 * i, 16 + 48 * ((i * 0.618) % 1)
        r = table([20, 29, 33.5, 33.5, 27, 16, 13], (z - 6) / 72)
        p = polar(r, a, z)
        k.lathe([(1.9, -0.4), (1.2, 0.9), (0, 1.3)], 8, M=aim((p[0], p[1], 0), p), mat="Crystal", sh=1.3)
    k.lathe([(15, 76), (17, 78), (17, 82), (12, 84), (5, 85), (5, 87), (0, 90)], 24)
    for s in (-1, 1):
        k.box((3, 3, 3), (s * 38.5, 0, 22), c=0.8)
        k.box((3, 3, 3), (0, s * 38.5, 22), c=0.8)


# ---------------------------------------------------------------- More for the Drowned Halls

def SM_Halls_FloorWorn(k):
    """The same paving after the flood: slabs sunk and tipped, two gone, silt and water in the hollows."""
    k.tile = True

    def silt(x, y):
        calm = smooth01((200 - max(abs(x), abs(y))) / 40)
        return lerp(-3.0, -3.4 + 2.2 * wob((x, y, 0), 70, 9) + 0.7 * wob((x, y, 4), 20, 3), calm)
    k.ground(silt, 30, mat="Silt", sh=0.92)
    k.box((400, 400, 10), (0, 0, -15), c=0, sh=0.3, part=0.0)
    slabs = [(0, 0, 120, 160), (120, 0, 290, 110), (290, 0, 400, 150), (120, 110, 220, 230), (220, 110, 290, 230), (290, 150, 400, 290),
             (0, 160, 120, 270), (0, 270, 150, 400), (150, 230, 290, 330), (150, 330, 290, 400), (290, 290, 400, 400)]
    for i, (x0, y0, x1, y1) in enumerate(slabs):
        if i == 4:
            for _ in range(7):                                # rubble where it was
                x, y, s = k.rng.uniform(x0, x1) - 200, k.rng.uniform(y0, y1) - 200, k.rng.uniform(10, 24)
                k.rock((s * 1.2, s, 6), (x, y, -2.6), 14)
            continue
        inside = 0 < x0 and x1 < 400 and 0 < y0 and y1 < 400
        tip = 0.022 if inside else 0.004
        flag(k, clipped(k.rng, x0, y0, x1, y1, 30, 0.75), -0.9 if inside else -k.rng.uniform(0, 0.6), 7, r=3.4, rough=0.9, chip=1.9, sh=k.rng.uniform(0.82, 1.0),
             tilt=(k.rng.uniform(-tip, tip), k.rng.uniform(-tip, tip)), cover=lambda p: 0.5 * smooth01(1.4 * wob(p, 60, 2)))
    pebbles(k, 34, ("Slate", "Slate", "Shell"), (3, 10), -2.6, 185)


def SM_Halls_FloorMosaic(k):
    """The observatory's rose: thirty-two points in slate, shell and brass, inside a graduated ring."""
    k.tile = True
    k.box((400, 400, 12), (0, 0, -14), c=0, mat="Silt", sh=0.45, part=0.0)
    for q in range(4):
        arc = [polar(188, a)[:2] for a in range(2, 89, 7)]
        pts = [(199.4, 199.4), (1.2, 199.4), (1.2, 188)] + [(p[0], p[1]) for p in reversed(arc)] + [(188, 1.2), (199.4, 1.2)]
        k.plate(pts, 8, (0, 0, -4), c=1.1, M=RZ(90 * q), sh=k.rng.uniform(0.88, 1.0))
    k.ring(186, 13, 8, (0, 0, -4), seg=72, c=0.8, mat="Brass")
    k.ticks(179.6, 72, (6, 1.5, 0.7), 0.0, long_every=6, mat="Slate", sh=0.4)
    for i in range(32):                                       # outer band of alternating stones
        k.plate(arc_band(150, 172, 11.25 * i + 0.4, 11.25 * (i + 1) - 0.4, 2), 6, (0, 0, -3.2 - 0.2 * (i % 3)), c=0.6, mat="Slate" if i % 2 else "Shell", sh=k.rng.uniform(0.8, 1.0))
    k.ring(149, 4, 7, (0, 0, -3.5), seg=64, c=0.6, mat="Brass")
    for i in range(16):                                       # points: a light and a dark half each
        long = 142 if i % 4 == 0 else (112 if i % 2 == 0 else 84)
        wide = 7.5 if i % 4 == 0 else (9 if i % 2 == 0 else 9.5)
        a = 22.5 * i
        tip = polar(long, a)[:2]
        for s in (-1, 1):
            foot = polar(38, a + s * wide)[:2]
            k.plate([polar(24, a)[:2], foot, tip] if s < 0 else [polar(24, a)[:2], tip, foot], 6, (0, 0, -2.9), c=0.5, mat=("Shell" if s < 0 else ("Brass" if i % 4 == 0 else "Slate")), sh=0.98)
    for i in range(16):                                       # ground between the points
        a = 22.5 * i + 11.25
        k.plate(arc_band(92, 143, a - 5.6, a + 5.6, 3), 5.4, (0, 0, -3.4), c=0.6, sh=k.rng.uniform(0.7, 0.85))
        k.plate([polar(52, a)[:2], polar(90, a - 5.4)[:2], polar(90, a + 5.4)[:2]], 5.4, (0, 0, -3.5), c=0.6, sh=k.rng.uniform(0.75, 0.9))
    k.lathe([(140, -6), (140, -4.4), (0, -4.4)], 48, mat="Silt", sh=0.6)
    k.lathe([(23, -4), (23, 0.0), (21, 0.7), (16, 0.7), (15, 0.1), (0, 0.1)], 36, mat="Brass")
    k.lathe([(9, 0), (6, 1.3), (0, 1.8)], 20, mat="Amber", sh=0.7)


def SM_Halls_Statue(k):
    """A keeper of the hall in long robes, holding up a dish that once held a light. One arm has broken off."""
    drum(k, 120, 22, 0, 22, r=4, sh=0.95)
    drum(k, 96, 18, 22, 52, r=3)
    k.plate(octo(99, 19), 7, (0, 0, 44), c=1.2, mat="Brass")
    fold = lambda a, t: 1 + (0.11 * (1 - t) + 0.02) * math.cos(9 * a + 3 * t) + 0.03 * math.cos(17 * a)
    k.lathe([(37, 52), (36, 60), (30, 92), (26, 126), (25, 146), (28, 168), (31, 186), (29, 198), (19, 207), (11, 212)], 54, lobe=fold, ang=70, sh=lambda p: 0.85 + 0.15 * smooth01(p.z / 160),
            warp=lambda p: Vector((p.x * 0.86, p.y, p.z)))
    # Hood, face in shadow, cowl folds.
    k.ball((36, 34, 44), (1, 0, 230), 28, 18, bump=lambda d: 1 + 0.05 * wob(d, 0.4, 2) - 0.34 * max(0, d.x - 0.35) * (abs(d.y) < 0.55))
    k.ball((22, 20, 28), (7, 0, 227), 18, 12, sh=0.7)
    k.lathe([(3, 0), (2, 5), (0, 9)], 8, M=T(17, 0, 224) @ RY(20), sh=0.8)
    k.torus(21, 5, (0, 0, 209), seg=30, sides=8, M=SC(0.86, 1, 1))
    # Raised arm with the dish, the other ends in a break.
    k.sweep(curve([(2, 24, 192), (12, 36, 196), (17, 36, 226), (17, 29, 256)], 14), [11, 9.5, 7, 5], 12, sh=0.95)
    k.sweep(curve([(8, 34, 186), (10, 40, 170), (8, 36, 150)], 8), [9, 7, 2.5], 10, sh=0.9)
    k.ball((13, 11, 12), (17, 28, 259), 12, 8)
    k.lathe([(4, 262), (12, 268), (24, 276), (27, 284), (24, 285), (12, 277), (0, 275)], 32, (17, 22, 0), mat="Brass")
    k.lathe([(17, 279), (10, 283), (0, 286)], 18, (17, 22, 0), mat="Amber", sh=0.55, lobe=lambda a, t: 1 + 0.1 * math.sin(4 * a))
    k.lathe([(5, 284), (3, 294), (0, 300)], 10, (17, 22, 0), mat="Amber", sh=0.7)
    k.sweep(curve([(2, -24, 192), (8, -34, 186), (12, -38, 172)], 8), [11, 10, 8.4], 12, sh=0.95)
    k.rock((16, 15, 9), (13, -39, 168), 14, sh=0.8)
    k.sweep(curve([(-52, -34, 26), (-44, -46, 27), (-30, -50, 28)], 7), [7, 6, 5], 10)
    k.box((3, 44, 14), (48, 0, 34), c=0.8, mat="Brass")
    for i in range(12):
        a = 30 * i
        p = polar(33, a, 56 + k.rng.uniform(0, 30))
        k.barnacle(p, (p[0], p[1], 4), k.rng.uniform(3, 5.5))
    k.grow = lambda p: 0.75 * (1 - smooth01(p.z / 110)) + 0.4 * smooth01(1.3 * wob(p, 30, 4))


def books_row(k, x, y0, y1, z, depth, tall, lean=0.0):
    """Books standing on a shelf, spines to +X."""
    y = y0
    while y < y1 - 3:
        w = k.rng.uniform(3.0, 8.0)
        if y + w > y1:
            break
        if k.rng.random() < 0.10:                             # a gap, or one leaning over
            y += k.rng.uniform(4, 13)
            continue
        h = tall * k.rng.uniform(0.66, 0.96)
        mat = k.rng.choice(("Cloth", "Leather", "Cloth", "Leather", "Teal", "Slate"))
        m = T(x + k.rng.uniform(-2.5, 0), y + w / 2, z) @ RX(k.rng.uniform(-3, 3) + lean)
        k.box((depth, w - 0.5, h), M=m @ T(-depth / 2, 0, h / 2), c=0.8, mat=mat, sh=k.rng.uniform(0.7, 1.0) * (0.35 if mat == "Teal" else 1.0))
        for f in ((0.16, 0.80) if k.rng.random() < 0.4 else (0.74,)):
            k.box((0.8, w - 0.3, 1.2), M=m @ T(0.1, 0, h * f), c=0, mat="Brass", sh=0.95)
        y += w


def SM_Halls_Bookcase(k):
    for s in (-1, 1):
        k.stone((54, 9, 236), (-1, s * 103, 124), r=1.4, rough=0.3, grid=36, sh=0.92)
        k.box((60, 14, 14), (0, s * 102, 7), c=2.4, sh=0.95)
        k.box((5, 5, 214), (27, s * 103, 126), c=1.2, sh=1.0)
    k.box((4, 200, 226), (-25, 0, 126), c=0, sh=0.4)
    k.box((52, 214, 9), (0, 0, 16), c=1.4, sh=0.95)
    for i, z in enumerate((66, 112, 158, 202)):
        k.stone((48, 198, 5), (-1, 0, z), r=1.2, rough=0.3, grid=30, sh=k.rng.uniform(0.85, 1.0), M=RX(2.4) if i == 2 else None)
    for z, tall in ((20.5, 42), (68.5, 40), (114.5, 40), (160.5, 38), (204.5, 32)):
        books_row(k, 21, -96, 96, z, 34, tall)
    k.box((60, 220, 10), (0, 0, 246), c=2.6, sh=1.0)
    k.plate([(-106, 0), (106, 0), (92, 6), (40, 8), (16, 13), (-16, 13), (-40, 8), (-92, 6)], 30, M=T(4, 0, 247) @ RZ(90) @ RX(90), c=1.4, sh=0.95)
    k.lathe([(9, 0), (9, 2), (5, 3), (0, 3)], 20, M=T(19, 0, 253.5) @ RY(90) @ SC(0.6, 1, 1), mat="Brass")
    k.sweep(curve([(24, 60, 240), (27, 62, 200), (28, 58, 150), (27, 66, 100)], 14), [1.0, 2.2, 1.8, 0.8], 6, mat="Teal", sh=0.6)
    k.grow = lambda p: 0.6 * (1 - smooth01(p.z / 60))


def SM_Halls_Table(k):
    """A chart table, still laid out for work."""
    for i in range(5):
        k.stone((196 + 4 * (i % 2), 21, 7), (0, -43.5 + 21.7 * i, 76), r=1.4, rough=0.35, chip=1.2, grid=24, sh=k.rng.uniform(0.84, 1.0))
    for sx in (-1, 1):
        for sy in (-1, 1):
            k.lathe([(6.5, 0), (7.5, 3), (4.6, 9), (6.8, 24), (4.6, 40), (7.4, 56), (7.4, 72)], 16, (sx * 82, sy * 42, 0))
        k.box((7, 84, 9), (sx * 82, 0, 66), c=1.4, sh=0.85)
    for sy in (-1, 1):
        k.box((164, 6, 9), (0, sy * 42, 66), c=1.4, sh=0.85)
    k.box((160, 6, 6), (0, 0, 16), c=1.4, sh=0.8)
    k.sheet(lambda u, v: (-34 + 104 * (u - 0.5), 4 + 66 * (v - 0.5), 80.2 + 5 * max(0, abs(u - 0.5) * 2 - 0.82) ** 1.0 * 6), 14, 3, t=0.5, mat="Linen", M=RZ(5))
    for r in (24, 15):
        k.ring(r, 0.8, 0.5, (-34, 4, 80.8), seg=36, mat="Slate", sh=0.4)
    k.box((60, 1, 0.5), (-34, 4, 80.8), c=0, mat="Slate", sh=0.4)
    k.gear(13, 10, 3, M=T(-70, 28, 82) @ RX(4), mat="Brass")
    k.book((30, 42, 8), T(48, 20, 83.6) @ RZ(18))
    k.box((25, 35, 5), M=T(49, 19, 87.4) @ RZ(-8), c=0.8, mat="Leather")
    k.lathe([(7, 0), (8, 1.5), (3, 3), (2.4, 6)], 16, (62, -26, 79.5), mat="Brass")
    k.lathe([(2.6, 0), (2.6, 8), (0, 8.4)], 10, (62, -26, 81), mat="Linen")
    k.ball((2.6, 2.6, 4), (62, -26, 88), 8, 6, mat="Amber")
    k.lathe([(5, 0), (6, 2), (5.6, 8), (3, 10)], 14, (20, -36, 79.5), mat="Glass", sh=0.8)
    k.sweep([(20, -36, 82), (30, -40, 90)], 0.6, 5, mat="Bone")


def SM_Halls_Rubble(k):
    """What is left of a wall."""
    for i in range(30):
        r = 88 * math.sqrt((i + 0.5) / 30)
        p = polar(r, 137.5 * i)
        s = lerp(48, 14, r / 90) * k.rng.uniform(0.8, 1.2)
        m = T(p[0], p[1], s * 0.16 + max(0, 24 - r * 0.32)) @ RZ(k.rng.uniform(0, 360)) @ RX(k.rng.uniform(-26, 26)) @ RY(k.rng.uniform(-26, 26))
        if i % 3 == 0:
            k.stone((s * 1.5, s, s * 0.7), r=2.6, rough=0.9, chip=1.8, grid=16, M=m, sh=k.rng.uniform(0.85, 1.0))
        else:
            k.rock((s * 1.2, s, s * 0.7), n=16, M=m, sh=k.rng.uniform(0.82, 1.0))
    pebbles(k, 34, ("Slate",), (4, 10), 2.4, 88, keep=lambda x, y: math.hypot(x, y) < 96)
    k.lathe([(99, 0), (92, 1.4), (50, 6), (0, 10)], 40, mat="Silt", sh=0.9, lobe=lambda a, t: 1 + (0.05 * math.sin(a * 5) + 0.03 * math.sin(a * 11)) * (1 - t))
    k.sweep(curve([(-46, 26, 10), (-20, 34, 40), (6, 30, 30), (30, 44, 8)], 14), 3, 10, mat="Brass")
    k.box((70, 9, 6), M=T(24, -40, 22) @ RZ(24) @ RY(17), c=1.4, mat="Wood", sh=0.9)


def SM_Halls_Urn(k):
    """A brass urn with a fluted belly and two ears. A thin light under its lid says there is something in it."""
    k.lathe([(17, 0), (19, 1.5), (18, 5), (11, 9), (10, 13), (15, 18)], 32, ang=50)
    k.lathe([(14, 17), (22, 26), (26.5, 38), (27, 48), (23.5, 58), (16, 65), (13, 69)], 48, lobe=lambda a, t: 1 - 0.05 * abs(math.sin(a * 8)) ** 0.7 * math.sin(math.pi * min(1, t * 1.15)), ang=50)
    k.lathe([(27, 45), (28.6, 46.4), (28.6, 50), (27, 51.4)], 40, sh=1.0)
    k.ticks(28.6, 24, (0.8, 1.2, 2.4), 48.2, long_every=6, mat="Slate", sh=0.5)
    k.lathe([(13, 68), (17, 70), (18, 72.5), (16, 73.5)], 32)
    k.lathe([(15, 73), (15, 74.4), (0, 74.4)], 24, mat="Amber", sh=0.8)
    k.lathe([(17.4, 74.4), (18, 76), (12, 80), (6, 82), (4.6, 84), (5.6, 86), (3.4, 89), (0, 90)], 32)
    for s in (-1, 1):
        k.sweep(curve([(0, s * 14, 66), (0, s * 26, 68), (0, s * 29, 60), (0, s * 27, 50), (0, s * 25.6, 44)], 16), [2.0, 2.4, 2.2, 2.6], 9)
        k.ball((6, 5, 6), (0, s * 26, 43), 10, 7)
    for i in range(6):
        k.sheet(lambda u, v, i=i: polar(lerp(17, 26.4, v) + 0.9, 60 * i + (u - 0.5) * 40 * (1 - v), lerp(19, 40, v)), 4, 6, t=1.0, sh=0.95)
    k.grow = lambda p: 0.5 * smooth01(1.4 * wob(p, 22, 3)) + 0.4 * (1 - smooth01(p.z / 24))


# ---------------------------------------------------------------- Interactive

def SM_TraderBarge(k):
    """A flat barge that has run aground and become a shop: awning, lamps, goods hung out."""
    def side(u, v):                                          # hull, open at the top
        t = u * 2 - 1
        w = 84 * (1 - 0.72 * abs(t) ** 3.2)
        a = math.pi * v
        return (-w * math.cos(a) * (1.0 if abs(math.cos(a)) > 0 else 1), 154 * t, 8 + 38 * (1 - math.sin(a) ** 0.7) + 14 * abs(t) ** 3)
    k.sheet(side, 26, 12, t=5, sh=lambda p: 0.72 + 0.28 * smooth01(p.z / 40), ang=60, cover=lambda p: 0.8 * (1 - smooth01(p.z / 26)))
    for s in (-1, 1):
        k.sweep([(s * 86 * (1 - 0.72 * abs(t) ** 3.2), 156 * t, 48 + 14 * abs(t) ** 3) for t in [i / 12 - 1 for i in range(25)]], 4, 8, sh=1.0)
        k.sweep([(s * 80 * (1 - 0.72 * abs(t) ** 3.2), 150 * t, 26 + 14 * abs(t) ** 3) for t in [i / 12 - 1 for i in range(25)]], 2.4, 8, mat="Brass")
    for i in range(12):                                      # deck
        y = -121 + 22 * i
        w = 2 * 78 * (1 - 0.72 * abs(y / 156) ** 3.2)
        k.box((w, 21, 4), (0, y, 42), c=0.9, sh=k.rng.uniform(0.82, 1.0))
    for s in (-1, 1):
        k.sweep(curve([(0, s * 146, 46), (0, s * 156, 74), (0, s * 150, 98), (0, s * 140, 100)], 10), [6, 5, 3.4, 2.4], 8)
        k.ball((9, 9, 12), (0, s * 141, 92), 12, 8, mat="Amber")
        for y in (-84, 84):
            k.sweep(curve([(s * 62, y, 42), (s * 63, y, 120), (s * 60, y, 190)], 8), [4, 3.4, 3], 8)
    # Awning of patched sailcloth, sagging between its poles.
    def cloth(u, v):
        x, y = lerp(-88, 88, u), lerp(-104, 104, v)
        edge = max(abs(u - 0.5), abs(v - 0.5)) * 2
        return (x, y, 216 - 30 * (abs(u - 0.5) * 2) ** 1.5 - 7 * math.sin(math.pi * v) * math.sin(math.pi * u) + 2.5 * math.sin(v * 25) * edge ** 4)
    k.sheet(cloth, 12, 18, t=1.6, mat="Cloth", sh=lambda p: 0.9 + 0.1 * math.copysign(1, math.sin(p.y * 0.121)), ang=80)
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: (s * (88 + 1.5 * math.sin(u * 40)), lerp(-104, 104, u), 187 - v * (11 + 5 * abs(math.sin(u * 8 * math.pi)))), 48, 2, t=1.2, mat="Linen")
    for y, z in ((-96, 168), (0, 176), (96, 168)):          # lamps under the front edge
        k.sweep([(78, y, 192), (78, y, z + 12)], 0.6, 5, mat="Linen")
        lamp_core(k, (78, y, z - 8), 6, 18, 12)
        k.lathe([(8, 0), (8.4, 1.4), (3, 5), (0, 6)], 14, (78, y, z + 9), mat="Brass")
    # Counter with goods; crates, sacks and jars behind.
    k.stone((34, 170, 5), (56, 0, 78), r=1.2, rough=0.3, grid=26)
    k.box((26, 160, 34), (56, 0, 60), c=1.4, sh=0.75)
    k.sheet(lambda u, v: (74.4 + 0.8 * math.sin(u * 30), lerp(-58, 58, u), 81 - 26 * v), 26, 3, t=1.0, mat="Cloth")
    for i, y in enumerate((-70, -44, -16, 12, 40, 68)):
        x = 56 + k.rng.uniform(-6, 6)
        if i % 3 == 0:
            k.lathe([(5, 0), (7, 4), (6.4, 12), (2.6, 17), (2.6, 21)], 14, (x, y, 80.5), mat="Glass", sh=0.95)
            k.lathe([(3.2, 0), (3.2, 4), (0, 4.6)], 10, (x, y, 100), mat="Leather")
        elif i % 3 == 1:
            cog_pile(k, [(x, y, 84, 20), (x + 6, y + 6, 86, -34)], 9)
        else:
            k.book((22, 30, 7), T(x, y, 84) @ RZ(30 * i))
            k.ball(9, (x, y, 92), 12, 8, mat="Crystal")
    for x, y, s, r in ((-44, -78, 38, 12), (-50, -34, 32, -20), (-40, 70, 42, 30), (-52, 26, 30, 8)):
        k.stone((s, s, s * 0.86), (0, 0, 0), r=1.6, rough=0.3, grid=40, M=T(x, y, 44 + s * 0.43) @ RZ(r), sh=k.rng.uniform(0.8, 1.0))
        for z in (-0.34, 0.34):
            k.box((s * 1.03, s * 1.03, s * 0.09), M=T(x, y, 44 + s * 0.43 + z * s) @ RZ(r), c=0.6, mat="Brass", sh=0.9)
    for x, y in ((-14, -92), (-12, 92), (-4, -74)):
        lump(k, (30, 28, 32), (x, y, 58), x + y, 0.08, seg=14, rows=9, mat="Linen")
        k.torus(5, 1.2, (x, y, 73), seg=14, sides=6, mat="Leather")
    for i, y in enumerate((-60, -36, 30, 56)):               # charms hanging from the frame
        k.sweep([(72, y, 190), (72, y, 158 - 4 * i)], 0.5, 5, mat="Linen")
        if i % 2:
            k.gear(8, 8, 2, M=T(72, y, 150 - 4 * i) @ RY(90), mat="Brass", spokes=3)
        else:
            cockle(k, T(72, y, 150 - 4 * i) @ RY(90), 9)
    for s in (-1, 1):                                        # chocks
        k.rock((40, 26, 22), (s * 40, s * 96, 6), 14, mat="Slate")
    k.box((178, 4, 2), (0, 0, 1), c=0.4, mat="Slate", sh=0.6)


def SM_TraderFolk(k):
    """The trader: broad and round-shouldered under oilcloth, a diver's collar, a lamp on a stick, face all smile lines."""
    fold = lambda a, t: 1 + 0.07 * math.cos(8 * a + 2 * t) * (1 - t)
    k.lathe([(33, 0), (34, 3), (31, 30), (28, 62), (29, 88), (32, 108), (28, 122), (16, 131)], 44, lobe=fold, ang=75, sh=lambda p: 0.8 + 0.2 * smooth01(p.z / 90))
    k.sheet(lambda u, v: polar(lerp(17, 37, v) * (1 + 0.05 * math.cos(u * 11 * math.tau) * v), 360 * u, 133 - 34 * v ** 1.3), 44, 7, t=1.8, wrap=True, mat="Leather", ang=80)
    k.lathe([(17, 128), (20, 131), (20, 137), (16, 140), (14, 138)], 28, mat="Brass", closed=True)
    for i in range(6):
        p = polar(20, 60 * i + 30, 134)
        k.tube(1.8, 3, M=aim((p[0], p[1], 0), p), seg=8, mat="Brass")
    # Head, big nose, beard of rope, wide hat.
    k.ball((24, 22, 27), (2, 0, 148), 22, 14, mat="Skin", bump=lambda d: 1 + 0.03 * wob(d, 0.4, 3))
    k.ball((9, 7.4, 8), (14.5, 0, 146.5), 12, 8, mat="Skin", sh=0.95)
    for s in (-1, 1):
        k.ball((6, 7, 6), (10.5, s * 6.2, 143.6), 10, 7, mat="Skin")
        k.ball((3, 3.6, 3), (12.4, s * 4.8, 151), 9, 6, mat="Bone")
        k.ball((1.6, 2, 2), (13.6, s * 4.8, 151), 8, 6, mat="Slate", sh=0.2)
        k.sweep(curve([(12.4, s * 2.4, 154), (12.8, s * 5.4, 155), (10.8, s * 9, 152.6)], 6), 1.2, 6, mat="Linen")
        k.ball((5, 4, 8), (1, s * 11, 147), 9, 7, mat="Skin")
    for i in range(11):
        a = -75 + 15 * i
        p = Vector(polar(10.5, a, 141)) + Vector((3, 0, 0))
        k.sweep(curve([p, p + Vector((3, 0, -8)), p + Vector((4, 0, -17 + abs(a) * 0.09))], 8), [2.4, 2.0, 0.8], 7, mat="Linen", twist=300,
                section=[(1.2, 0), (0.4, 0.8), (-1.0, 0.6), (-1.0, -0.6), (0.4, -0.8)])
    k.lathe([(27, 157), (28, 158.6), (16, 160), (13.5, 161), (12.5, 168), (8, 170), (0, 170)], 36, mat="Leather", lobe=lambda a, t: 1 + 0.05 * math.sin(a * 2 + 1) * (1 - t),
            warp=lambda p: Vector((p.x * 0.96, p.y * 0.96, p.z - 0.010 * (abs(p.y) ** 1.6) * (1 if p.z < 161 else 0) * 0.35)))
    k.lathe([(14, 161), (14.2, 164), (13, 164)], 28, mat="Brass")
    # Arms: one on the lamp stick, one open toward the customer.
    k.sweep(curve([(4, -27, 118), (16, -34, 100), (28, -30, 96)], 10), [9, 7.4, 6], 10, sh=0.95)
    k.ball((9, 9, 9), (31, -29, 97), 12, 8, mat="Skin")
    k.sweep(curve([(4, 27, 118), (14, 36, 96), (26, 36, 84)], 10), [9, 7.4, 6], 10, sh=0.95)
    k.ball((11, 9, 6), (32, 36, 82), 12, 8, mat="Skin")
    k.sweep([(31, -30, 0), (31.4, -29.4, 80), (30, -30, 140)], 1.6, 8, mat="Wood")
    k.sweep(curve([(30, -30, 138), (29, -31, 150), (31, -35, 151), (32, -36, 146)], 8), 1.2, 6, mat="Brass")
    lamp_core(k, (32, -35, 126), 4.6, 15, 12)
    k.lathe([(5.6, 0), (5.8, 1.2), (2, 4), (0, 5)], 12, (32, -35, 140), mat="Brass")
    # Satchels and a belt of tools.
    k.lathe([(30.6, 64), (31.6, 66), (31.6, 71), (30.6, 73)], 40, mat="Leather")
    k.box((3, 9, 9), (31.4, 0, 68.5), c=1, mat="Brass")
    for a in (50, 110, 250, 310):
        p = polar(33, a, 60)
        k.stone((8, 15, 16), r=2.4, rough=0.4, grid=9, M=T(*p) @ RZ(a), mat="Leather", sh=0.95)
        k.rivet((T(*p) @ RZ(a) @ T(4.4, 0, 3)).translation, polar(1, a), 1.4)
    lump(k, (30, 44, 48), (-24, 0, 96), 4, 0.07, mat="Linen")          # pack
    k.lathe([(7, -24), (8, -22), (8, 22), (7, 24)], 14, M=T(-26, 0, 124) @ RX(90), mat="Cloth")
    for s in (-1, 1):
        k.ball((22, 13, 9), (22, s * 12, 4), 14, 8, mat="Leather", sh=0.9)


def SM_BeastNest(k):
    """A ring of bones, driftwood and kelp with warm eggs in it."""
    for i in range(42):
        a = 137.5 * i
        r = k.rng.uniform(62, 92)
        z = 10 + 44 * ((i * 0.618) % 1.0) * (1 - abs(r - 78) / 40)
        p = Vector(polar(r, a, z))
        t = Vector(polar(1, a + 90 + k.rng.uniform(-30, 30), k.rng.uniform(-0.25, 0.3)))
        n = k.rng.uniform(28, 46)
        mat = ("Bone", "Wood", "Bone", "Kelp")[i % 4]
        out = Vector(polar(1, a)) * k.rng.uniform(-3, 7)
        if mat == "Kelp":
            blade(k, [p - t * n * 0.8, p + out + Vector((0, 0, 6)), p + t * n * 0.8], [3, 14, 3], nu=1, nv=7, side=(0, 0, 1), waves=1.6)
        else:
            k.sweep(curve([p - t * n, p + out, p + t * n], 7), [2.2, 4.2, 3.4, 1.8], 8, mat=mat, sh=k.rng.uniform(0.8, 1.0))
            if mat == "Bone":
                for s in (-1, 1):
                    k.ball(8.5, p + t * n * s, 7, 4, mat=mat)
    for i in range(9):                                       # great curved ribs, like fingers round the brood
        a = 40 * i + 8
        d = Vector(polar(1, a))
        h = (138, 108, 126, 96, 134, 104, 120, 92, 130)[i]
        k.sweep(curve([d * 84 + Vector((0, 0, 4)), d * 104 + Vector((0, 0, h * 0.45)), d * 92 + Vector((0, 0, h * 0.82)), d * 62 + Vector((0, 0, h))], 16), [8, 7, 5, 1.6], 10,
                sh=lambda p: 0.8 + 0.2 * smooth01(p.z / 90))
        k.rock((26, 24, 16), d * 90 + Vector((0, 0, 3)), 12, mat="Slate")
    k.lathe([(88, 0), (74, 12), (50, 16), (0, 14)], 36, mat="Kelp", sh=0.55)
    for x, y, s in ((0, 0, 1.15), (30, 16, 0.95), (-26, 22, 1.0), (-14, -32, 0.9), (28, -24, 1.0), (52, -4, 0.7), (-50, -8, 0.75)):
        k.ball((30 * s, 30 * s, 42 * s), (x, y, 14 + 18 * s), 16, 11, mat="Amber", sh=lambda p, z=14 + 18 * s: 0.34 + 0.32 * wob(p, 9, 3) + 0.3 * (1 - smooth01((p.z - z + 14) / 34)),
               M=T(x, y, 0) @ RX(k.rng.uniform(-12, 12)) @ T(-x, -y, 0))
        k.sheet(lambda u, v, x=x, y=y, s=s: (x + 16.4 * s * math.sin(1.0 * v + 0.1) * math.cos(u * math.tau) * 0.98, y + 16.4 * s * math.sin(1.0 * v + 0.1) * math.sin(u * math.tau) * 0.98,
                                             14 + 18 * s + (21.4 * s) * math.cos(1.0 * v + 0.1) - (2.5 * abs(math.sin(u * 5 * math.pi)) * v)), 15, 2, t=0.8, wrap=True, mat="Shell", sh=0.85)
    for x, y in ((66, 60), (-80, -50)):
        k.ball((22, 17, 16), (x, y, 60), 14, 10, mat="Bone")   # small skulls
        k.ball((14, 11, 9), (x * 1.12, y * 1.12, 55), 12, 8, mat="Bone")


def SM_WispLantern(k):
    """The shy light: a lantern no larger than two hands, with little fins and nobody holding it."""
    k.ball(19, (0, 0, -2), 22, 14, sh=lambda p: 0.8 + 0.2 * wob(p, 6, 2))
    k.lathe([(9, -18), (13, -16), (13.6, -13), (11.4, -11), (0, -12)], 28, mat="Brass")
    k.lathe([(0, -29), (1.6, -26), (4, -22), (9, -18)], 16, mat="Brass")
    k.lathe([(13.6, 9), (14.6, 10.6), (12, 14), (6.4, 18), (3, 20), (2.2, 22)], 28, mat="Brass")
    for i in range(6):
        k.sweep(curve([(12.6, 0, -13), (15.4, 0, -2), (13.2, 0, 10)], 10), 0.9, 6, M=RZ(60 * i), mat="Brass")
    k.torus(4.4, 0.9, M=T(0, 0, 25.4) @ RX(90), seg=20, sides=6, mat="Brass")
    for i in range(4):                                       # fins of stiff glass
        def fin(u, v, i=i):
            a = 90 * i + 45
            r = lerp(15, 27, v) - 2 * u
            return Vector(polar(r, a + 22 * (u - 0.4) * v + 5 * v, lerp(6, -10, u) + 9 * v * (0.4 - u)))
        k.sheet(fin, 6, 6, t=0.8, mat="Glass", sh=1.0)
    k.box((0.6, 0.6, 0.6), (0, 0, 29.7), c=0, mat="Brass")


def SM_VaultDoor(k):
    """The sunken vault's door: a great round leaf with six bolts, in a frame that fills the way."""
    for s in (-1, 1):
        k.stone((46, 34, 318), (0, s * 183, 159), r=3, rough=0.5, grid=40, mat="Slate", sh=0.95)
        for z in (40, 110, 210, 284):
            for f in (-1, 1):
                k.rivet((f * 23, s * 183, z), (f, 0, 0), 5, seg=12)
    k.stone((46, 334, 30), (0, 0, 305), r=3, rough=0.5, grid=40, mat="Slate")
    k.box((34, 334, 292), (0, 0, 146), c=2, sh=0.7)
    k.stone((46, 334, 14), (0, 0, 7), r=2, rough=0.3, grid=40, mat="Slate", sh=0.85)
    for f in (-1, 1):
        m = T(f * 16, 0, 152) @ RY(90 * f)
        k.lathe([(134, 0), (136, 2), (136, 5), (130, 8), (120, 8), (118, 4), (0, 4)], 64, M=m)
        k.ticks(127, 60, (6, 2, 1), 8.2, long_every=5, M=m, mat="Slate", sh=0.4)
        for i in range(6):                                   # bolts run out to the rim
            k.box((66, 15, 5), M=m @ RZ(60 * i + 30) @ T(80, 0, 5), c=1.6, sh=0.95)
            k.box((14, 23, 7.4), M=m @ RZ(60 * i + 30) @ T(106, 0, 4.6), c=1.6)
        k.lathe([(44, 3), (46, 4.6), (44, 7), (30, 8), (28, 6), (0, 6)], 48, M=m)
        k.torus(35, 2.6, M=m @ T(0, 0, 7), seg=48, sides=8)
        for i in range(5):
            k.box((36, 5, 3), M=m @ RZ(72 * i) @ T(18, 0, 7), c=1)
        k.lathe([(11, 5), (11, 8), (6, 9), (0, 9)], 24, M=m, mat="Amber", sh=0.9)
        for i in range(12):
            p = polar(56, 30 * i)
            k.rivet((m @ T(p[0], p[1], 4)).translation, (f, 0, 0), 3, seg=10, mat="Brass")
        for sy in (-1, 1):
            for sz in (-1, 1):
                k.box((3.4, 38, 38), (f * 18, sy * 142, 152 + sz * 118), c=1.4, sh=0.9)
                k.rivet((f * 19.4, sy * 142, 152 + sz * 118), (f, 0, 0), 6, seg=12)
    k.box((50, 4, 4), (0, 0, 152), c=0.6)
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 90)) + 0.35 * smooth01(1.4 * wob(p, 60, 2))


def SM_Shrine(k):
    """Three stones lean together over a bowl of light. Touch it and it gives."""
    k.lathe([(64, 0), (65, 3), (64, 9), (56, 13), (54, 14)], 40, ang=30)
    k.lathe([(50, 13), (50, 20), (46, 24), (0, 24)], 40, ang=30, sh=0.95)
    for i in range(24):
        k.box((5, 1.8, 1.4), M=RZ(15 * i) @ T(59.4, 0, 11.8), c=0.3, mat="Brass")
    k.ring(49, 2.6, 2, (0, 0, 24), seg=48, mat="Brass", c=0.5)
    for i in range(3):
        def horn(u, v, i=i):
            a = u * math.tau
            t = v
            c = Vector((lerp(44, 40, t) - 34 * t ** 2.6, 0, 16 + 184 * t))
            w, d = lerp(17, 6, t), lerp(12, 4.6, t)
            r = 1 + 0.05 * wob((math.cos(a) * 2, math.sin(a) * 2, t * 7 + i), 1.0, 3)
            q = 1 / (abs(math.cos(a)) ** 4 + abs(math.sin(a)) ** 4) ** 0.25
            return RZ(120 * i + 60) @ (c + Vector((d * math.cos(a) * q * r, w * math.sin(a) * q * r, 0)))
        k.sheet(horn, 20, 18, t=1.4, wrap=True, ang=36, sh=lambda p: 0.85 + 0.15 * smooth01(p.z / 120))
        for t in (0.24, 0.42, 0.60):                         # marks cut into the inner faces glow
            c = Vector((lerp(44, 40, t) - 34 * t ** 2.6 - lerp(12, 4.6, t) - 0.6, 0, 16 + 184 * t))
            m = RZ(120 * i + 60) @ T(*c) @ RY(-90 + 20 * t)
            k.ring(6.2 - 4 * t * 0.6, 1.3, 1.2, M=m, seg=24, mat="Amber")
            k.box((1.2, 11 - 5 * t, 1.2), M=m, c=0.2, mat="Amber")
        k.lathe([(15, 0), (18, 3), (18, 9), (15, 12)], 20, M=RZ(120 * i + 60) @ T(43.6, 0, 26) @ SC(0.86, 1.15, 1), mat="Brass")
    k.lathe([(9, 24), (7, 34), (6, 50), (10, 62), (22, 71), (27, 80), (25, 81), (17, 74), (0, 71)], 36, mat="Brass")
    k.ball(27, (0, 0, 94), 26, 16, mat="Amber", sh=lambda p: 0.75 + 0.25 * wob(p, 8, 2))
    k.ring(20, 1.6, 2.2, M=T(0, 0, 94) @ RX(22), seg=44, mat="Brass", c=0.4)
    k.ring(24, 1.4, 1.8, M=T(0, 0, 94) @ RY(-30), seg=44, mat="Brass", c=0.4)
    k.lathe([(9, 196), (8, 201), (4, 206), (0, 210)], 16, mat="Brass")
    k.grow = lambda p: 0.7 * (1 - smooth01(p.z / 60)) + 0.35 * smooth01(1.4 * wob(p, 30, 4))


# ---------------------------------------------------------------- Hazards

def SM_HazardVent(k):
    """Round vent, clearly a mouth: scorched teeth over a throat that glows before it speaks."""
    k.lathe([(80, 0), (80, 3), (74, 8), (58, 11), (52, 11), (50, 7), (50, 2)], 48, ang=34)
    k.lathe([(50, 1.5), (30, 1.0), (0, 0.8)], 36, mat="Cinder", sh=1.3)
    for i in range(12):
        k.plate([(50, -9), (50, 9), (20, 3), (17, 0), (20, -3)], 5, M=RZ(30 * i) @ T(0, 0, 8) @ RY(5), c=1.2, mat="Steel", sh=0.9)
        k.tube(3.4, 4, polar(65, 30 * i + 15, 8.6), seg=6, c=0.6, mat="Steel")
    k.lathe([(17, 9), (17, 12), (13, 13.6), (0, 14)], 24, mat="Steel")
    k.ring(56, 3, 2, (0, 0, 11), seg=48, mat="Amber", sh=0.5)
    for i in range(4):
        k.box((14, 26, 4), M=RZ(90 * i + 45) @ T(73, 0, 5.4) @ RY(9), c=1)
    k.grow = lambda p: 0.8 * (1 - smooth01((math.hypot(p.x, p.y) - 46) / 30))


def SM_HazardSnare(k):
    """An open ring of thorned leaves lying flat, with a bright lure in the middle."""
    k.lathe([(40, 0), (34, 3), (16, 5), (0, 5)], 28, sh=0.7, lobe=lambda a, t: 1 + 0.08 * math.sin(a * 7))
    for i in range(10):
        a = 36 * i
        d = Vector(polar(1, a))
        blade(k, [d * 16 + Vector((0, 0, 4)), d * 42 + Vector((0, 0, 11)), d * 70 + Vector((0, 0, 5)), d * 88 + Vector((0, 0, 12 if i % 2 else 2))], [10, 27, 23, 3], nv=11, ruffle=0.05,
              side=(-d.y, d.x, 0), waves=2, sh=lambda p: 0.7 + 0.3 * smooth01(math.hypot(p.x, p.y) / 80), thick=1.4)
        for j in range(5):                                   # thorns along both rims
            r = 36 + 10 * j
            w = table([27, 25, 18, 8], j / 4) * 0.5
            for s in (-1, 1):
                p = d * r + Vector((-d.y, d.x, 0)) * w * s + Vector((0, 0, 9 - j))
                k.lathe([(1.7, 0), (0, 12)], 6, M=aim(Vector((-d.y, d.x, 0)) * s * 0.5 + Vector((0, 0, 1)) - d * 0.35, p), mat="Bone", ang=60)
    k.ball((20, 20, 14), (0, 0, 9), 18, 12, mat="Teal", sh=1.0)
    for i in range(7):
        p = polar(13, 51 * i, 4)
        k.sweep(curve([p, (p[0] * 1.3, p[1] * 1.3, 14), (p[0] * 1.6, p[1] * 1.6, 19)], 6), [1.2, 0.8, 0.5], 6, mat="Teal")
        k.ball(4.4, (p[0] * 1.6, p[1] * 1.6, 21), 9, 7, mat="Amber")


def SM_HazardShards(k):
    """Crystals under strain: a crooked crown with hot cracks."""
    for i in range(16):
        f = i / 15
        a = 137.5 * i
        r = 62 * math.sqrt(f)
        p = polar(r, a)
        h = lerp(86, 26, f) * k.rng.uniform(0.85, 1.1)
        shard(k, (p[0], p[1], 0), (p[0] * 0.012 + k.rng.uniform(-0.12, 0.12), p[1] * 0.012 + k.rng.uniform(-0.12, 0.12), 1), h, lerp(12, 5, f), sh=1.05)
    for i in range(18):
        p = polar(k.rng.uniform(30, 74), 47 * i)
        s = k.rng.uniform(5, 13)
        k.hull([Vector((p[0], p[1], s * 0.25)) + Vector([k.rng.gauss(0, 1) for _ in range(3)]).normalized() * s * 0.6 for _ in range(9)], sh=0.9)
    k.lathe([(78, 0), (72, 3), (40, 6), (0, 8)], 36, mat="Coral", sh=0.75, lobe=lambda a, t: 1 + 0.07 * math.sin(a * 5) * (1 - t))
    for i in range(6):
        a = 60 * i + 14
        k.sweep([(*polar(r, a + 9 * math.sin(r * 0.11))[:2], lerp(7.6, 1.6, (r - 14) / 62)) for r in range(14, 78, 9)], [1.8, 1.2, 0.5], 5, mat="Amber")


def SM_HazardCoil(k):
    """A spark coil: copper wound round a stack, a ball on top, and a ring of prongs that says keep away."""
    k.lathe([(54, 0), (55, 3), (52, 10), (40, 14), (22, 16)], 36, mat="Slate", ang=30)
    k.ring(47, 4, 3, (0, 0, 13), seg=40, c=0.7)
    for i in range(6):
        a = 60 * i
        k.sweep(curve([(44, 0, 12), (50, 0, 28), (44, 0, 44)], 9), [3.2, 2.4, 1.0], 8, M=RZ(a))
        k.ball(5.4, (RZ(a) @ Vector((43.4, 0, 46))), 10, 7, mat="Teal")
    k.lathe([(17, 14), (15, 18), (15, 104), (17, 108)], 24, mat="Slate", sh=0.6)
    k.sweep([polar(17.6, 24 * i, 20 + 0.27 * i * 24 / 24 * 1.0) for i in range(0, 300)], 1.9, 6)
    for z in (17, 104):
        k.lathe([(22, -3), (24, -2), (24, 2), (22, 3)], 28, (0, 0, z))
    k.lathe([(13, 106), (9, 111), (7, 116), (8, 119)], 24)
    k.lathe([(17, 118), (25, 120), (27, 124), (25, 128), (17, 130)], 36)
    k.ball(31, (0, 0, 134), 26, 16)
    k.ring(17.4, 1.6, 3, (0, 0, 134), seg=36, mat="Teal")
    for i in range(3):
        k.box((3, 7, 84), M=RZ(120 * i + 30) @ T(21.4, 0, 61), c=1, mat="Wood", sh=0.95)
    k.lathe([(3, 148), (0, 150)], 8)


def SM_HazardRift(k):
    """A crack in the floor with the wrong kind of depth in it: a jagged ring of light round nothing."""
    def edge(a, r):
        return r * (1 + 0.16 * math.sin(5 * a + 1) * 0.5 + 0.11 * math.sin(9 * a) + 0.06 * math.sin(17 * a + 2))
    n = 72
    rows = ((97, 0.2, 0.0), (86, 3.6, 0.35), (74, 7.6, 1.0), (62, 5.4, 0.55), (30, 2.0, 0.22), (8, 1.2, 0.12))
    verts, shades = [], []
    for r, z, s in rows:
        for i in range(n):
            a = math.tau * i / n
            q = edge(a, r) if r > 10 else r
            verts.append((q * math.cos(a), q * math.sin(a), z))
            shades.append(s)
    verts.append((0, 0, 1.0))
    shades.append(0.1)
    faces = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(len(rows) - 1) for i in range(n)]
    faces += [((len(rows) - 1) * n + i, (len(rows) - 1) * n + (i + 1) % n, len(verts) - 1) for i in range(n)]
    k.put(verts, faces, sh=shades, jit=0, ang=180)
    for i in range(9):                                       # fine cracks running out
        a = 40 * i + k.rng.uniform(-9, 9)
        pts = [polar(lerp(80, 99, t / 3), a + 6 * math.sin(t * 2.2 + i), 2.4 - 0.6 * t) for t in range(4)]
        k.sweep(pts, [2.0, 1.4, 0.4], 4, sh=0.9)
    k.lathe([(0.5, 0), (0.5, 0.1)], 4, sh=0.0)


# ---------------------------------------------------------------- Debris

def SM_BitWood(k):
    k.put([(-20, -4.6, -2), (-17, 4, -2.6), (12, 5, -2.4), (20, 1.4, -1), (15, -1.5, -2), (11, -4.6, -2.4), (-18, -4.4, 2.4), (-20, 3.6, 2.8), (9, 4.8, 2.6), (18, 2.2, 1.8), (10, 0, 2.6), (16, -4.4, 2.2)],
          [(0, 1, 2, 3, 4, 5), (6, 7, 8, 9, 10, 11), (0, 1, 7, 6), (1, 2, 8, 7), (2, 3, 9, 8), (3, 4, 10, 9), (4, 5, 11, 10), (5, 0, 6, 11)], ang=20, wear=0.35)
    k.lathe([(1.4, 0), (1.0, 1), (0, 1.3)], 6, (-12, 0, 2.6), mat="Brass")


def SM_BitPot(k):
    def piece(u, v):
        a = math.radians(lerp(-32, 32, u + 0.12 * math.sin(v * 5)))
        r = 20
        return (lerp(-10, 10, v + 0.14 * math.sin(u * 7)), r * math.sin(a), r * math.cos(a) - 18)
    k.sheet(piece, 6, 5, t=2.0, ang=40, wear=0.2)


def SM_BitGlass(k):
    k.plate([(-10, -2), (-4, -6), (6, -4), (10, 1), (2, 6), (-6, 4)], 2.2, c=0.7, ang=12)
    k.box((0.4, 0.4, 3), c=0, sh=0.9)


def SM_BitStone(k):
    k.stone((24, 20, 16), r=3.4, rough=0.9, chip=1.1, grid=9)


def SM_BitMetal(k):
    k.sheet(lambda u, v: (lerp(-13, 13, u), lerp(-7, 7, v) * (1 - 0.35 * u), 3.0 * math.sin(u * 3.0) + 0.8 * math.sin(v * 5)), 8, 4, t=1.2, ang=50, wear=0.25)
    for x, y in ((-9, -4), (-9, 4)):
        k.rivet((x, y, 1.6), r=1.3)


# ---------------------------------------------------------------- Small harmless animals. All face +X.

def SM_CritterCrab(k):
    k.ball((17, 21, 9), (-1, 0, 6.6), 18, 10, bump=lambda d: 1 + 0.05 * math.cos(6 * math.atan2(d.y, d.x)) - 0.12 * max(0, -d.z), sh=lambda p: 0.75 + 0.25 * smooth01((p.z - 4) / 6))
    for s in (-1, 1):
        for i in range(4):
            a = 32 * i - 62
            d = Vector((math.sin(math.radians(a)) * -1, s * math.cos(math.radians(a)), 0))
            base = Vector((-1, 0, 6)) + Vector((d.x * 7, d.y * 8, 0))
            k.sweep(curve([base, base + d * 4 + Vector((0, 0, 4)), base + d * 7.6 - Vector((0, 0, 5.8))], 7), [1.3, 1.0, 0.4], 6, sh=0.85)
        c = Vector((9, s * 9, 6))
        k.sweep(curve([(4, s * 8, 6), (7, s * 11, 6.4), c], 5), 1.5, 6)
        k.ball((9, 6, 6), c + Vector((1.6, 0, 0)), 12, 8, mat="Coral")
        k.lathe([(1.7, 0), (1.1, 3), (0, 5)], 7, M=aim((1, -s * 0.3, 0.2), c + Vector((4, -s * 0.6, 0.8))), mat="Bone")
        k.sweep([(6, s * 3, 8.6), (7.4, s * 3.4, 10.6)], 0.5, 5)
        k.ball(1.9, (7.5, s * 3.4, 11), 8, 6, mat="Slate", sh=0.2)


def SM_CritterFish(k):
    k.lathe([(0, 15), (2.0, 13.4), (3.4, 9), (3.8, 3), (3.0, -4), (1.2, -9), (0.7, -11)], 16, M=RY(90) @ SC(1.35, 0.92, 1), ang=80, sh=lambda p: 0.72 + 0.28 * smooth01((-p.z + 3) / 6))
    k.sheet(lambda u, v: (-10 - 5 * v + 2.4 * abs(u - 0.5) * 2 * -v, 0.5 * math.sin(v * 2), (u - 0.5) * (3 + 9 * v)), 6, 4, t=0.5, mat="Glass")
    k.sheet(lambda u, v: (5 - 9 * u - 2 * v, 0, 4.4 + 2.4 * v * math.sin(math.pi * u) ** 0.5 - 0.8 * u), 6, 2, t=0.4, mat="Glass")
    k.sheet(lambda u, v: (1 - 5 * u - 2 * v, 0, -4.2 - 2.0 * v * math.sin(math.pi * u) ** 0.5), 5, 2, t=0.4, mat="Glass")
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: (4 - 5 * v, s * (2.6 + 1.4 * v), -1 - 2.6 * u * v), 3, 3, t=0.35, mat="Glass")
        k.ball((1.8, 1.0, 1.8), (10.6, s * 2.1, 0.9), 8, 6, mat="Slate", sh=0.15)
        k.sweep([(9, s * 2.75, 0), (2, s * 3.6, 0.4), (-7, s * 1.8, 0)], [0.5, 0.7, 0.3], 5, mat="Teal")


def SM_CritterMoth(k):
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: (lerp(7.6, -1, u) + 1.8 * v - 2 * v * u, s * (1 + 12 * v) * 1.0, 0.8 + 1.0 * math.sin(v * 2.4)), 5, 6, t=0.35, sh=lambda p: 0.55 + 0.45 * smooth01((13 - abs(p.y)) / 9))
        k.sheet(lambda u, v, s=s: (lerp(0, -8, u) - 1.0 * v, s * (1 + 8.4 * v * math.sin(math.pi * (0.25 + 0.7 * u))), 0.5 + 0.4 * v), 5, 5, t=0.35, sh=0.6)
        k.sweep(curve([(6, s * 0.8, 1), (8, s * 2.6, 2), (9, s * 4.4, 1.8)], 6), 0.25, 4, mat="Fur")
        k.lathe([(1.5, 0), (0.9, 0.35), (0, 0.4)], 8, (3.4, s * 8.2, 2.0), mat="Fur")
    k.lathe([(0, 7), (1.2, 6), (1.7, 3), (1.4, 0), (1.5, -3), (0.8, -7), (0, -8)], 10, M=RY(90), mat="Fur", ang=80)


def SM_CritterRat(k):
    k.lathe([(0, 17), (0.9, 16), (2.2, 13), (3.4, 10), (3.2, 7.6), (4.4, 3), (5.2, -3), (4.4, -8), (1.4, -11)], 18, M=T(0, 0, 5.4) @ RY(90) @ SC(1.0, 0.96, 1), ang=80,
            warp=lambda p: Vector((p.x, p.y, p.z - 1.6 * smooth01((p.x - 6) / 10))), sh=lambda p: 0.7 + 0.3 * smooth01(p.z / 8))
    k.sweep(curve([(-10, 0, 4), (-14, 1.5, 2), (-19, -1.6, 1), (-25, 1.4, 0.9)], 14), [1.0, 0.7, 0.25], 6, mat="Skin")
    for s in (-1, 1):
        k.ball((1.2, 3.6, 3.8), (8.2, s * 3.0, 8.2), 10, 7, mat="Skin")
        k.ball(1.2, (12.4, s * 1.9, 5.9), 8, 6, mat="Slate", sh=0.1)
        for x, r in ((6, 1.1), (-5, 1.9)):
            k.sweep([(x, s * 2.8, 3.6), (x + 1, s * 4.0, 1.4), (x + 2.6, s * 4.2, 0.4)], [r, 0.8, 0.5], 6, mat="Fur", sh=0.85)
    k.ball(1.3, (16.8, 0, 3.8), 8, 6, mat="Skin", sh=0.7)
