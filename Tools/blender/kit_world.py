"""Rooms, props and things to use. One function per mesh in GloamMeshList.inl; sizes are fitted afterwards.

Shared motif: the observatory's graduated brass rule (a thin band with tick marks), set into tide-worn slate.
"""
import math
import random

from mathutils import Vector

from kit_common import (RX, RY, RZ, SC, T, aim, arc_band, curve, lerp, polar, round_rect, smooth01, wob)


# ---------------------------------------------------------------- Shared pieces

def rule(k, length, at, face, h=7.0, tick=10.0, depth=2.5, **kw):
    """Graduated brass band along Y on a wall face (+1 or -1 on X)."""
    x, y, z = at
    k.box((depth, length, h * 0.35), (x, y, z), c=0, mat="Brass", sh=0.9, **kw)
    n = int(length / tick)
    for i in range(n):
        t = h * (0.9 if i % 5 == 0 else 0.5)
        k.box((depth * 0.8, 1.6, t), (x + face * 0.2, y - length / 2 + tick * (i + 0.5), z + t / 2), c=0,
              mat="Brass", sh=1.0)


# ---- paving that joins up with the next tile, whichever way that one is turned

def cut(poly, n, c, tag):
    """Keep the part of a convex polygon where n.p <= c. poly: [(point, tag of the edge that starts there)]."""
    out = []
    for i, (a, ta) in enumerate(poly):
        b = poly[(i + 1) % len(poly)][0]
        da, db = a.dot(n) - c, b.dot(n) - c
        if da <= 0:
            out.append((a, ta))
            if db > 0:
                out.append((a + (b - a) * (da / (da - db)), tag))
        elif db <= 0:
            out.append((a + (b - a) * (da / (da - db)), ta))
    return out


def crazy(seed, count, space, rim=48, half=200, fixed=(), keep=lambda x, y: True, stretch=1.0):
    """Irregular paving. Returns polygons as [(point, on_rim)]. The points along the rim are the same on all four
    sides and mirrored, so a stone cut by the rim always meets its other half on the next tile."""
    rng = random.Random(seed)
    edge = half - rim
    spots = []
    for s in (-1, 1):
        for t in (-edge, -edge / 3, edge / 3, edge):
            spots += [(s * edge, t), (t, s * edge)]
    spots = list(dict.fromkeys((round(x, 3), round(y, 3)) for x, y in spots)) + list(fixed)
    tries = 0
    while tries < 4000 and count > 0:
        tries += 1
        q = (rng.uniform(-edge + 34, edge - 34), rng.uniform(-edge + 34, edge - 34))
        if keep(*q) and all(math.hypot((q[0] - a) * stretch, q[1] - b) > space for a, b in spots):
            spots.append(q)
            count -= 1
    polys = []
    for i, a in enumerate(spots):
        poly = [(Vector(c), True) for c in ((-half, -half), (half, -half), (half, half), (-half, half))]
        a = Vector(a)
        for j, b in enumerate(spots):
            if i != j:
                b = Vector(b)
                n = (b - a).normalized()
                poly = cut(poly, n, n.dot((a + b) / 2), False)
        # Very short sides make spikes when the stone is drawn in, so they are left out.
        tidy = []
        for (p, t), (q, _) in zip(poly, poly[1:] + poly[:1]):
            if (q - p).length > 11 or t:
                tidy.append((p, t))
        polys.append(tidy)
    return polys


def flag(k, poly, top=0.0, thick=8.0, gap=1.6, r=2.6, rough=0.45, chip=1.0, step=15.0, dome=0.0, tilt=(0, 0), **kw):
    """One flagstone from a convex outline [(point, on_rim)] or [(x, y)]. Sides on the rim stay flat and flush."""
    poly = [(Vector(p[0]), p[1]) if isinstance(p[1], bool) else (Vector(p), False) for p in poly]
    n = len(poly)
    seed = k.parts * 2.1
    normal, base = [], []
    for i in range(n):
        d = (poly[(i + 1) % n][0] - poly[i][0]).normalized()
        normal.append(Vector((-d.y, d.x)))                    # inwards, for an outline that turns left
        base.append(poly[i][0].dot(normal[i]))

    def corner(i, inset):
        """Where side i-1 and side i meet once both are drawn in."""
        a, b = i - 1, i
        ca = base[a] + (0 if poly[a][1] else inset)
        cb = base[b] + (0 if poly[b][1] else inset)
        na, nb = normal[a], normal[b]
        det = na.x * nb.y - na.y * nb.x
        if abs(det) < 0.05:
            return poly[i][0] + (na + nb) * inset / 2
        return Vector(((ca * nb.y - cb * na.y) / det, (na.x * cb - nb.x * ca) / det))
    cuts = [max(1, round((poly[(i + 1) % n][0] - poly[i][0]).length / step)) for i in range(n)]
    middle = sum((p for p, _ in poly), Vector((0, 0))) / n
    rimmed = any(t for _, t in poly)

    def wave(p, scale, shift=0.0):
        return wob((p.x, p.y, shift), scale, seed)
    rings, wears, shades = [], [], []
    for level, (inset, z, w) in enumerate(((0, -thick, 0.0), (0, -r, 0.5), (0.30 * r, -0.30 * r, 1.0), (r, 0.0, 0.35))):
        ring = []
        for i in range(n):
            a, b = corner(i, gap / 2 + inset), corner((i + 1) % n, gap / 2 + inset)
            for j in range(cuts[i]):
                p = a.lerp(b, j / cuts[i])
                bite = 0.0
                if not poly[i][1] and level and not (j == 0 and poly[i - 1][1]):
                    bite = max(0.0, wave(p, 26) + 0.6 * wave(p, 9, 3) + 0.05) * chip * r * (1.6 if level > 1 else 0.8)
                p = p + normal[i] * bite
                ring.append((p, z - (bite * 0.35 if level > 1 else 0), poly[i][1] or (j == 0 and poly[i - 1][1]), w))
        rings.append(ring)
    verts = []
    m = len(rings[0])

    def lift(p, on_rim):
        if on_rim:
            return 0.0
        away = min([(p.dot(normal[i]) - base[i]) for i in range(n) if poly[i][1]] or [99])
        calm = smooth01(away / 40)
        return calm * (rough * (wave(p, 34, 5) + 0.4 * wave(p, 12, 6)) + (p - middle).dot(Vector(tilt)))
    for ring in rings:
        for p, z, on_rim, w in ring:
            verts.append((p.x, p.y, top + z + lift(p, on_rim)))
            wears.append(0.0 if on_rim else w)
            shades.append(1.0)
    outer = [q[0] for q in rings[-1]]
    size = sum((p - middle).length for p in outer) / m
    inner = [0.62, 0.28] if size > 26 else [0.5]
    for f in inner:
        for p, (q, z, on_rim, w) in zip(outer, rings[-1]):
            c = middle.lerp(p, f)
            verts.append((c.x, c.y, top + lift(c, False) + dome * (1 - f * f)))
            wears.append(0.0)
            shades.append(1.0 + 0.10 * wave(c, 30, 8))
    verts.append((middle.x, middle.y, top + lift(middle, False) + dome))
    wears.append(0.0)
    shades.append(1.0)
    faces = []
    count = len(rings) + len(inner)
    for a in range(count - 1):
        for i in range(m):
            j = (i + 1) % m
            if a < 3 and i < m and _rim_side(cuts, poly, i):
                continue                                      # never seen: the next tile stands against it
            faces.append((a * m + i, a * m + j, (a + 1) * m + j, (a + 1) * m + i))
    last = (count - 1) * m
    faces += [(last + i, last + (i + 1) % m, len(verts) - 1) for i in range(m)]
    base_shade = kw.pop("sh", 1.0)
    kw.setdefault("ang", 46)
    k.put(verts, faces, wear=wears, sh=[x * (base_shade(v) if callable(base_shade) else base_shade) for x, v in zip(shades, map(Vector, verts))],
          part=0.0 if rimmed else None, jit=0.0 if rimmed else 0.04, open_=rimmed, **kw)


def _rim_side(cuts, poly, i):
    for side, c in enumerate(cuts):
        if i < c:
            return poly[side][1]
        i -= c
    return False


def bed(k, mat, depth=-3.4, bumps=1.6, n=20, seed=1.0, rim=-3.4, **kw):
    """What lies between the stones. Level at the rim so that it meets the next tile."""
    def height(x, y):
        calm = smooth01((200 - max(abs(x), abs(y))) / 45)
        return lerp(rim, depth + bumps * wob((x, y, 0), 60, seed) + bumps * 0.5 * wob((x, y, 4), 21, seed), calm)
    k.ground(height, n, mat=mat, **kw)
    k.box((400, 400, 10), (0, 0, -15), c=0, sh=0.3, mat=mat, part=0.0)


def sit(fn, x, y):
    return (x, y, fn(x, y))


def pebbles(k, count, mats, size=(4, 11), z=-2.0, reach=180, keep=None):
    for _ in range(count):
        x, y = k.rng.uniform(-reach, reach), k.rng.uniform(-reach, reach)
        if keep and not keep(x, y):
            continue
        s = k.rng.uniform(*size)
        k.rock((s * k.rng.uniform(1.0, 1.5), s, s * 0.55), (x, y, z), n=10, mat=k.rng.choice(mats), sh=k.rng.uniform(0.8, 1.0))


def rivets(k, points, normal=(0, 0, 1), r=1.7, **kw):
    for p in points:
        k.rivet(p, normal, r, **kw)


def masonry(k, rows, x0=-17, front=17, gap=1.0, r=2.6, rough=0.7, chip=1.1, grid=24, proud=2.2, mat=None, both=False, **kw):
    """Courses of dressed stone along Y from -200 to 200. rows: (z0, z1, [joints]). Hidden backs are left out."""
    for z0, z1, joints in rows:
        ys = [-200, *joints, 200]
        for a, b in zip(ys, ys[1:]):
            out = k.rng.uniform(-proud, proud)
            lo = x0 - (k.rng.uniform(-proud, proud) if both else 0)
            depth = front + out - lo
            k.stone((depth, b - a - gap, z1 - z0 - gap), (lo + depth / 2, (a + b) / 2, (z0 + z1) / 2), r=r, rough=rough, chip=chip, grid=grid,
                    skip=() if both else ("-x",), sh=k.rng.uniform(0.84, 1.0), mat=mat, **kw)


def damp_foot(top=90.0, much=0.9):
    """Cover that climbs a wall from the floor and thins out upwards."""
    return lambda p: much * (1 - smooth01(p.z / top)) + 0.12 * wob(p, 40, 3)


def courses(k, rows, half, c=2.6):
    """Stone courses through the wall, along Y from -200 to 200. rows: (z0, z1, [joints], depth)."""
    for z0, z1, joints, depth in rows:
        ys = [-200, *joints, 200]
        for a, b in zip(ys, ys[1:]):
            d = depth + k.rng.uniform(-2.5, 2.5)
            k.box((min(d, half * 2), b - a - 1.2, z1 - z0 - 1.2), (k.rng.uniform(-0.6, 0.6), (a + b) / 2, (z0 + z1) / 2),
                  c=c, sh=k.rng.uniform(0.78, 1.0))


def pipe_run(k, x, z, r, **kw):
    """Pipe along the whole tile, with flanges that line up with the next one."""
    k.tube(r, 400, M=T(x, 200, z) @ RX(90), seg=9, mat="Brass", ang=50, **kw)
    for y in (-198, -70, 66, 198):
        k.tube(r * 1.28, 4, M=T(x, y + 2, z) @ RX(90), seg=9, mat="Brass", sh=0.75)


def tick_ring(k, r, w, h, z, n, mat="Brass", seg=48):
    k.ring(r, w, h, (0, 0, z), seg=seg, c=min(w, h) * 0.2, mat=mat)
    k.ticks(r - w * 0.5, n, (w * 0.4, 1.6, 1.2), z + h / 2 + 0.3, long_every=6, mat=mat, sh=0.55)


def lamp_core(k, at, r, h, seg=10):
    """Glowing glass: a waisted drop."""
    k.lathe([(0, 0), (r * 0.6, h * 0.06), (r, h * 0.35), (r * 0.82, h * 0.7), (r * 0.3, h * 0.95), (0, h)], seg, at,
            mat="Amber", ang=80)


def sponge(k, base, tip, r0, r1, mat="Teal", seg=8, n=6, sh=1.0):
    """Hollow growth tube with a flared, open mouth."""
    base, tip = Vector(base), Vector(tip)
    mid = (base + tip) / 2 + Vector((k.rng.uniform(-1, 1), k.rng.uniform(-1, 1), 0)) * (tip - base).length * 0.13
    path = curve([base, mid, tip], 12)
    d = (path[-1] - path[-2]).normalized()
    stop = tip - d * r1 * 0.8
    span = max(1.0, abs(tip.z - base.z))
    k.sweep(curve([base, mid, stop], n), [r0, lerp(r0, r1, 0.3), r1 * 0.74], seg, mat=mat,
            sh=lambda p: sh * (0.40 + 0.55 * smooth01((p.z - base.z) / span)))

    def mouth(p):                                             # bright lip, dark throat
        q = p - tip
        h = q.dot(d)
        out = (q - d * h).length / r1
        return sh * (0.12 + 0.88 * smooth01((out - 0.45) / 0.5)) if h > -0.7 * r1 else sh * 0.85
    k.lathe([(0, -0.9), (0.74, -0.85), (0.86, -0.3), (1.14, 0.2), (0.84, 0.08), (0.52, -0.6), (0, -0.66)], seg + 3,
            M=aim(d, tip) @ SC(r1), mat=mat, ang=80, sh=mouth)


def cog_pile(k, spots, r):
    for i, (x, y, z, tilt) in enumerate(spots):
        k.gear(r * k.rng.uniform(0.8, 1.15), 7, r * 0.28, spokes=3, mat="Brass",
               M=T(x, y, z) @ RZ(47 * i) @ RX(tilt) @ RZ(20 * i))


# ---------------------------------------------------------------- Rooms

SLABS = [(0, 0, 160, 120), (160, 0, 400, 90), (160, 90, 250, 120), (0, 120, 90, 280), (90, 120, 250, 280),
         (250, 90, 400, 250), (0, 280, 170, 400), (170, 280, 290, 400), (250, 250, 290, 280), (290, 250, 400, 400)]


def square(x0, y0, x1, y1):
    return [(x0 - 200, y0 - 200), (x1 - 200, y0 - 200), (x1 - 200, y1 - 200), (x0 - 200, y1 - 200)]


def clipped(rng, x0, y0, x1, y1, most=12.0, odds=0.45):
    """Rectangle with a corner knocked off here and there."""
    c = [rng.uniform(4, most) if rng.random() < odds else 0 for _ in range(4)]
    a, b, e, d = x0 - 200, y0 - 200, x1 - 200, y1 - 200
    out = []
    for (x, y, sx, sy, first), q in zip(((a, b, 1, 1, "y"), (e, b, -1, 1, "x"), (e, d, -1, -1, "y"), (a, d, 1, -1, "x")), c):
        if q == 0:
            out.append((x, y))
        else:
            two = [(x, y + sy * q * 0.8), (x + sx * q, y)]
            out += two if first == "y" else two[::-1]
    return out


def SM_FloorSlate(k):
    """Old paving: worn slabs of ten sizes in a bed of silt, one of them cracked through."""
    k.tile = True
    bed(k, "Silt", -2.6, 1.4, 18, 1)
    for i, (x0, y0, x1, y1) in enumerate(SLABS):
        drop = -k.rng.choice((0, 0, 0.4, 0.9))
        sh = k.rng.uniform(0.86, 1.0)
        if i == 5:                                            # split from corner to corner by something heavy
            mid = [(x0 + 62 - 200, y0 - 200), (x0 + 78 - 200, y1 - 200)]
            left = [(x0 - 200, y0 - 200), mid[0], mid[1], (x0 - 200, y1 - 200)]
            right = [mid[0], (x1 - 200, y0 - 200), (x1 - 200, y1 - 200), mid[1]]
            flag(k, left, -0.5, 7, sh=sh, tilt=(0.012, 0), chip=1.4)
            flag(k, right, -0.3, 7, sh=sh * 0.97, tilt=(-0.004, 0.006), chip=1.4)
            continue
        flag(k, clipped(k.rng, x0, y0, x1, y1), drop, 7, sh=sh, tilt=(k.rng.uniform(-0.004, 0.004), k.rng.uniform(-0.004, 0.004)))
    # A surveyor's mark: a small brass stud with three ticks, one per slab layout.
    k.tube(5, 1.1, (-30, -60, -0.9), seg=16, c=0.4, mat="Brass", sh=0.8)
    for a in (90, 210, 330):
        k.box((9, 1.8, 0.9), M=T(-30, -60, -0.5) @ RZ(a) @ T(12, 0, 0), c=0.3, mat="Brass", sh=0.75)


def silt_height(x, y):
    calm = smooth01((200 - max(abs(x), abs(y))) / 40)
    wave = math.sin((x + 34 * wob((x, y, 0), 130, 1)) * 0.115 + y * 0.03)
    return lerp(-3.0, 0.4 + 1.5 * wave - 0.5 * abs(wave) + 2.6 * wob((x, y, 3), 90, 2), calm)


def SM_FloorSilt(k):
    """Drifts of wet silt with ripples, drowned slabs showing through, shells and pebbles left by the tide."""
    k.tile = True
    k.ground(lambda x, y: min(0.0, silt_height(x, y) - 2.2), 44, sh=lambda p: 0.90 + 0.05 * (p.z + 3))
    k.box((400, 400, 10), (0, 0, -15), c=0, sh=0.4, part=0.0)
    for x, y, w, h, r in ((-95, 70, 104, 78, 14), (112, -84, 82, 92, -22), (40, 128, 62, 50, 8)):
        m = RZ(r)
        pts = [(m @ Vector((sx * w / 2, sy * h / 2, 0)) + Vector((x, y, 0))).to_2d() for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        flag(k, [tuple(q) for q in pts], -1.0, 7, mat="Slate", r=3, chip=1.5, tilt=(k.rng.uniform(-0.03, 0.03), k.rng.uniform(-0.02, 0.02)))
    pebbles(k, 30, ("Slate", "Shell", "Slate"), (4, 13), -2.0)
    for _ in range(4):
        x, y = k.rng.uniform(-150, 150), k.rng.uniform(-150, 150)
        k.lathe([(0, -1), (4.5, -0.5), (3.4, 1.4), (0, 2.2)], 10, (x, y, -1.6), lobe=lambda a, t: 1 + 0.12 * math.cos(a * 5), mat="Shell")
    k.box((3, 3, 0.4), (186, 186, -0.2), c=0, mat="Silt", part=0.0)


def SM_FloorGrate(k):
    """A round well under a brass grating. Heavy stones hold its rim."""
    k.tile = True
    k.box((400, 400, 3), (0, 0, -18.5), c=0, mat="Slate", sh=0.25, part=0.0)
    for q in range(4):
        for a0, a1, corner in ((0, 45, (200, 200)), (45, 90, (200, 200))):
            side = (200, 0) if a0 == 0 else (0, 200)
            arc = [polar(184, a) for a in (a0 + 0.6, a0 + 15, a0 + 30, a1 - 0.6)]
            pts = [side, corner] if a0 == 0 else [corner, side]
            pts = pts + [(p[0], p[1]) for p in reversed(arc)]
            m = RZ(90 * q)
            k.plate([(m @ Vector((x * 0.997, y * 0.997, 0))).to_2d() for x, y in pts], 16, (0, 0, -8), c=1.8, mat="Slate",
                    sh=k.rng.uniform(0.84, 1.0))
    tick_ring(k, 181, 15, 13, -7.4, 24, seg=48)
    for r in (142, 108, 74):
        k.ring(r, 6, 9, (0, 0, -6), seg=int(20 + r / 5), c=1.0, sh=0.95)
    for i in range(24):
        r0, r1 = (76, 168) if i % 2 else (106, 168)
        k.box((r1 - r0, 4.5, 7), M=RZ(15 * i) @ T((r0 + r1) / 2, 0, -6.5), c=0.8, sh=0.88)
    k.lathe([(40, -12), (46, -10), (46, -2.5), (43.5, -0.8), (30, -0.6), (27, -1.6), (0, -1.6)], 32, ang=30)
    for i in range(6):
        k.box((34, 6, 8), M=RZ(60 * i + 15) @ T(58, 0, -6), c=1, sh=0.9)
        k.rivet((*polar(37, 60 * i + 15)[:2], -0.7), r=2.6, sh=0.85)
    for i in range(12):
        k.rivet((*polar(173, 30 * i + 7)[:2], -0.9), r=2.2, sh=0.85)
    k.gear(21, 10, 1.4, (0, 0, -0.9), spokes=5, sh=0.9)
    k.box((2, 2, 1), (0, 0, -0.5), c=0)


def tape(k, y0=-200, y1=200, x=17.6, z=222):
    """The band course of the Halls: the observatory's brass rule let into the stone."""
    k.box((3.0, y1 - y0, 13), (x, (y0 + y1) / 2, z), c=0.9, mat="Brass", sh=0.8)
    k.box((4.2, y1 - y0, 2.4), (x, (y0 + y1) / 2, z - 7), c=0.7, mat="Brass")
    k.box((4.2, y1 - y0, 2.4), (x, (y0 + y1) / 2, z + 7), c=0.7, mat="Brass")
    n = int((y1 - y0) / 12.5)
    for i in range(n):
        t = 9 if i % 4 == 0 else 5
        k.box((1.4, 1.6, t), (x + 1.8, y0 + 12.5 * (i + 0.5), z - 5 + t / 2), c=0, mat="Slate", sh=0.4)


def coping(k, joints, z0=292, z1=320, mat=None, x0=-20, x1=20):
    ys = [-200, *joints, 200]
    for a, b in zip(ys, ys[1:]):
        k.stone((x1 - x0, b - a - 1.0, z1 - z0), ((x0 + x1) / 2, (a + b) / 2, (z0 + z1) / 2), r=4.5, rough=0.8, chip=1.2, grid=26, mat=mat,
                sh=k.rng.uniform(0.92, 1.0))


def SM_WallSlate(k):
    k.sill = "Slate"
    k.box((20, 400, 300), (-6, 0, 150), c=0, sh=0.4, part=0.0)
    masonry(k, [(0, 36, [-60, 88])], front=19.6, r=3.6, proud=0.3)
    masonry(k, [(36, 84, [-120, 10, 122]), (84, 130, [-70, 58]), (130, 172, [-138, -20, 104]), (172, 212, [-84, 72, 150]), (233, 292, [-108, 34])],
            front=14.8)
    k.box((30, 400, 21), (-1, 0, 222), c=0, sh=0.7, part=0.0)
    tape(k, x=14.6)
    coping(k, [-72, 60])
    # A small lamp niche keeps the long wall from looking flat.
    k.box((3, 34, 50), (15.4, -20, 151), c=0.6, sh=0.22)
    k.lathe([(17, -2), (19, 0), (19, 3.5), (16, 5), (16, -2)], 24, M=T(14, -20, 150) @ RY(90), closed=True, mat="Brass")
    k.ball((9, 26, 26), (14, -20, 150), 16, 8, mat="Amber", sh=0.55)
    for a in (0, 90):
        k.box((3.6, 36, 2.4), M=T(18.4, -20, 150) @ RX(a + 45), c=0.6, mat="Brass")
    for _ in range(9):
        k.barnacle((k.rng.uniform(14.5, 16), k.rng.uniform(-180, 180), k.rng.uniform(36, 74)), (1, 0, 0.2), k.rng.uniform(3, 6), sh=0.85)
    k.grow = damp_foot(80)


def SM_WallPipes(k):
    k.sill = "Slate"
    k.box((18, 400, 304), (-7, 0, 152), c=0, sh=0.42, part=0.0)
    masonry(k, [(0, 36, [-60, 88])], front=19.6, r=3.6, proud=0.3)
    masonry(k, [(36, 112, [-128, 30]), (112, 190, [-40, 118]), (190, 292, [-104, 62])], front=6.5, proud=1.2)
    coping(k, [-72, 60])
    for x, z, r in ((13.0, 246, 6.2), (12.6, 226, 4.6)):
        k.tube(r, 400, M=T(x, 200, z) @ RX(90), seg=16, mat="Brass", ang=50)
        for y in (-196, -70, 66, 196):
            k.tube(r * 1.32, 5, M=T(x, y + 2.5, z) @ RX(90), seg=16, c=0.8, mat="Brass", sh=0.85)
            for a in range(0, 360, 60):
                k.rivet((x + math.cos(math.radians(a)) * r * 1.12, y + 2.6, z + math.sin(math.radians(a)) * r * 1.12), (0, 1, 0), 0.9)
    y0 = -112
    k.sweep(curve([(13, y0, 246), (13, y0, 150), (13, y0 + 6, 112), (13, y0 + 40, 100), (13, y0 + 92, 100)], 22), 5.2, 14, mat="Brass")
    for y, z, d in ((y0, 196, (0, 0, 1)), (y0, 150, (0, 0, 1)), (y0 + 60, 100, (0, 1, 0))):
        k.lathe([(6.2, -3), (7.2, -2.2), (7.2, 2.2), (6.2, 3)], 16, M=aim(d, (13, y, z)), mat="Brass", sh=0.85)
    g = T(12, y0 + 110, 100) @ RY(90)
    k.lathe([(17, -5), (18.5, 0), (18, 4), (15.5, 6), (14.5, 5.6), (14.5, 3.2), (0, 3.2)], 32, M=g, mat="Brass")
    k.lathe([(14.3, 3.3), (14.3, 3.9), (0, 3.9)], 28, M=g, mat="Shell")
    k.ticks(11.6, 11, (3.4, 1.0, 0.6), 4.1, -30, 240, M=g, mat="Slate", sh=0.4)
    k.box((10, 1.4, 0.8), M=g @ RZ(65) @ T(3.5, 0, 5), c=0.2, mat="Amber")
    w = T(18.0, 120, 226) @ RY(90)
    k.torus(13, 1.9, M=w, seg=24, sides=8, mat="Brass")
    for i in range(3):
        k.box((25, 2.2, 1.8), M=w @ RZ(60 * i), c=0.5, mat="Brass", sh=0.9)
    k.lathe([(3.5, -4), (3.5, 1.5), (0, 2.6)], 12, M=w, mat="Brass")
    for y in (-150, 0, 150):
        k.stone((14, 9, 50), (10.5, y, 236), r=1.5, mat="Slate", sh=0.8)
    k.grow = damp_foot(80)


def SM_WallLow(k):
    k.sill = "Slate"
    k.box((22, 400, 40), (0, 0, 20), c=0, sh=0.45, part=0.0)
    masonry(k, [(0, 33, [-96, 22, 128])], x0=-17, front=17, both=True, proud=0.8)
    for a, b in ((-200, -104), (-104, 18), (18, 126), (126, 200)):
        k.stone((40, b - a - 1.0, 26), (0, (a + b) / 2, 46.4), r=4.5, rough=0.7, chip=1.2, grid=22, sh=k.rng.uniform(0.92, 1.0))
    # The rule runs along the top, where the camera sees it.
    k.box((7, 400, 1.4), (0, 0, 59.2), c=0.4, mat="Brass", sh=0.85)
    for i in range(16):
        k.box((15 if i % 4 == 0 else 10, 1.8, 1.2), (0, -187.5 + 25 * i, 59.4), c=0.3, mat="Brass", sh=0.85)
    k.grow = damp_foot(40, 0.8)


def SM_WallArch(k):
    for s in (-1, 1):
        zs = [0, 34, 92, 138, 196, 260]
        for i, (a, b) in enumerate(zip(zs, zs[1:])):
            deep = 40 if i in (0, 4) else 33 + (i % 2) * 2.5
            cut = 112 if i % 2 else 111
            if i in (1, 3):
                k.stone((deep, 88 - 42, b - a - 1.2), (0, s * (200 - 23), (a + b) / 2), r=2.8, rough=0.6, grid=22, sh=0.84)
                k.stone((deep, 41, b - a - 1.2), (0, s * (cut + 20.5), (a + b) / 2), r=2.8, rough=0.6, grid=22, sh=0.97)
            else:
                k.stone((deep, 200 - cut, b - a - 1.2), (0, s * (200 + cut) / 2, (a + b) / 2), r=3.2, rough=0.6, grid=22, sh=0.92)
        # Brass jamb line with a small lamp boss on each face.
        for f in (-1, 1):
            k.box((2.5, 4, 214), (f * 17.6, s * 118, 144), c=0, mat="Brass", sh=0.85)
            m = T(f * 17, s * 150, 228) @ RY(90 * f)
            k.lathe([(13, 0), (13, 2), (9, 2.9), (8, 1.4), (0, 1.4)], 28, M=m, mat="Brass")
            k.ball((11, 11, 5), M=m @ T(0, 0, 1.0), seg=16, rows=6, mat="Amber")
    # Flat arch: wedge stones, flush at 260 so that nothing hangs into the opening.
    ys = [-200, -128, -78, -28, 28, 78, 128, 200]
    for i, (a, b) in enumerate(zip(ys, ys[1:])):
        lean = 9
        la = a + (0 if i == 0 else -lean * (a > 0) + lean * (a < 0)) * (abs(a) < 199)
        lb = b + (-lean * (b > 0) + lean * (b < 0)) * (abs(b) < 199)
        deep = 40 if i == 3 else 34
        pts = [(la + 0.6, 260.5), (lb - 0.6, 260.5), (b - 0.6, 299 if i != 3 else 303), (a + 0.6, 299 if i != 3 else 303)]
        k.plate(pts, deep, M=RY(90) @ RZ(90), c=2.4, sh=(0.86, 0.97, 0.88, 1.0, 0.9, 0.95, 0.85)[i])
    coping(k, [-108, -4, 96], 299.5, 320)
    for f in (-1, 1):
        m = T(f * 19.4, 0, 281) @ RY(90 * f)
        k.ring(12, 3, 1.4, M=m, seg=20, mat="Brass")
        k.box((17, 2, 1.2), M=m @ RZ(90), c=0, mat="Brass")
        k.box((11, 2, 1.2), M=m, c=0, mat="Brass")
    k.grow = damp_foot(70)


def octo(w, cut):
    a, b = w / 2, w / 2 - cut
    return [(a, -b), (a, b), (b, a), (-b, a), (-a, b), (-a, -b), (-b, -a), (b, -a)]


def drum(k, w, corner_cut, z0, z1, mat=None, r=2.4, **kw):
    """Eight-sided block of stone with worn edges, standing upright."""
    a, b = w / 2, w / 2 - corner_cut
    pts = [(a, -b), (a, b), (b, a), (-b, a), (-a, b), (-a, -b), (-b, -a), (b, -a)]
    flag(k, pts, z1, z1 - z0, gap=0.0, r=r, rough=0.3, step=13, mat=mat, **kw)


def SM_CornerPost(k):
    drum(k, 56, 9, 0, 40, r=3.4, sh=0.95)
    zs = [40.8, 104, 150, 213]
    for i, (a, b) in enumerate(zip(zs, zs[1:])):
        drum(k, 46 if i % 2 else 48, 9, a, b - 0.8, sh=(0.98, 0.86, 0.94)[i])
    drum(k, 45, 9, 213, 262, sh=0.8)
    k.plate(octo(50.5, 10), 13, (0, 0, 222), c=1.2, mat="Brass", sh=0.9)
    k.plate(octo(52.5, 10), 3, (0, 0, 215), c=0.8, mat="Brass")
    k.plate(octo(52.5, 10), 3, (0, 0, 229), c=0.8, mat="Brass")
    drum(k, 51, 9, 262, 292, r=3)
    drum(k, 56, 10, 292.6, 314, r=4.5, sh=1.0)
    k.lathe([(18, 0), (17, 3.5), (12, 6), (7.5, 7), (6.5, 9), (8, 11), (6, 14), (0, 17)], 24, (0, 0, 313), mat="Brass", ang=30)
    k.grow = damp_foot(70)


def SM_CornerLow(k):
    drum(k, 56, 9, 0, 34, r=3.2, sh=0.95)
    drum(k, 50, 9, 34, 47, r=2, sh=0.85)
    drum(k, 56, 10, 47, 62, r=4, sh=1.0)
    k.lathe([(19, 0), (18.5, 2), (15, 4), (6, 5.5), (5, 7), (0, 8.4)], 24, (0, 0, 61.6), mat="Brass", ang=30)
    k.grow = damp_foot(40, 0.8)


def SM_Pillar(k):
    drum(k, 90, 12, 0, 20, r=4, sh=0.92)
    k.lathe([(42, 0), (43.5, 3), (43, 7), (40, 13), (35, 17), (34, 19)], 40, (0, 0, 19), sh=0.95)
    flute = lambda a, t: 1 - 0.085 * abs(math.sin(a * 6)) ** 0.55

    def chips(p):                                             # flutes lose their edges near the floor
        q = Vector(p)
        n = max(0.0, wob(q, 24, 7) + 0.4 * wob(q, 9, 8)) * (0.35 + 0.65 * (1 - smooth01((q.z - 40) / 200)))
        return Vector((q.x * (1 - 0.16 * n), q.y * (1 - 0.16 * n), q.z))
    for z0, z1, sh in ((36, 118, 0.97), (119, 195, 0.88), (213, 272, 0.94)):
        k.lathe([(31, z0), (32.5, z0 + 1.6), *[(32.5, lerp(z0 + 3, z1 - 3, i / 5)) for i in range(6)], (32.5, z1 - 1.6), (31, z1)], 72, lobe=flute,
                sh=sh, ang=28, warp=chips)
    k.lathe([(33, 194), (36, 195), (37.5, 198), (36.5, 200), (36.5, 208), (37.5, 210), (36, 213), (33, 214)], 40, mat="Brass", ang=40)
    k.ticks(36.7, 24, (1.6, 1.6, 6), 204, long_every=6, mat="Slate", sh=0.45)
    k.lathe([(32, 270), (35, 274), (36, 278), (39, 286), (43, 294), (44, 300)], 40, sh=0.95)
    drum(k, 90, 12, 299, 320, r=4)
    for a in (20, 38, 75, 140, 152, 260, 300):
        p = polar(32, a, k.rng.uniform(40, 82))
        k.barnacle(p, (p[0], p[1], 6), k.rng.uniform(3, 6), sh=0.9)
    k.grow = damp_foot(110)


def SM_ArenaGate(k):
    k.stone((34, 400, 16), (0, 0, 8), r=3, mat="Slate", sh=0.8)
    for y in (-190, 190):
        k.box((40, 20, 300), (0, y, 150), c=3, sh=0.85)
        for z in (40, 150, 260):
            for f in (-1, 1):
                k.rivet((f * 20, y, z), (f, 0, 0), 4, sh=0.8)
    k.box((38, 362, 22), (0, 0, 288), c=3, sh=0.9)
    for i in range(11):                                       # round bars, thicker at the middle
        y = -160 + 32 * i
        k.lathe([(4.5, 16), (4.5, 100), (6.5, 150), (4.5, 200), (4.5, 280)], 12, (0, y, 0), sh=0.9, ang=60)
    for z in (62, 238):
        k.box((14, 362, 11), (0, 0, z), c=2, sh=0.8)
    # Two crossing orbits and a heavy eye at the centre hold the leaves shut.
    m = T(0, 0, 150) @ RY(90)
    k.ring(118, 13, 18, M=m, seg=48, c=2.5)
    k.ticks(111.5, 20, (7, 2.6, 19.5), M=m, long_every=0, sh=0.55)
    for s in (-1, 1):
        k.sweep([(s * 6, 170 * math.cos(math.radians(a)), 150 + s * 70 * math.sin(math.radians(a)))
                 for a in range(0, 181, 15)], 5.5, 10, sh=0.95)
    k.lathe([(0, -13), (30, -11.5), (44, -7), (46, 0), (44, 7), (30, 11.5), (0, 13)], 36, M=m)
    for f in (-1, 1):
        k.torus(26, 3, M=m @ T(0, 0, f * 11.5), seg=28, sides=8, sh=0.8)
        k.ball((30, 30, 10), M=m @ T(0, 0, f * 12), seg=20, rows=6, mat="Amber")
        k.box((6, 42, 3), M=m @ T(0, 0, f * 16.6), c=0.8, sh=0.7)


# ---------------------------------------------------------------- Props

def SM_LanternStand(k):
    k.plate(octo(38, 9), 9, (0, 0, 4.5), c=2, mat="Slate")
    k.lathe([(15, 8), (13, 12), (5, 17), (3.4, 30), (3, 148)], 10, ang=60)
    for i in range(4):
        k.sweep(curve([(4, 0, 44), (13, 0, 34), (17, 0, 14), (23, 0, 3), (24.4, 0, 5)], 9), [2.6, 2.2, 1.9, 2.4], 6,
                M=RZ(90 * i + 45))
    for z in (62, 104):
        k.lathe([(3, -4), (5, 0), (3, 4)], 10, (0, 0, z), sh=0.85)
    # Lamp: a glowing drop inside four slack ribs, under a wide rain cap.
    k.lathe([(3, 0), (12, 5), (14, 9), (12, 11)], 14, (0, 0, 145), sh=0.9)
    lamp_core(k, (0, 0, 155), 12.5, 40, 12)
    for i in range(4):
        k.sweep(curve([(12, 0, 155), (19.5, 0, 170), (17.5, 0, 188), (9, 0, 200)], 8), 1.5, 5, M=RZ(90 * i))
    k.lathe([(25, 194), (25, 196.5), (15, 203), (7, 207), (4, 212), (2, 214), (0, 220)], 18, sh=0.95)
    k.ring(20.4, 1.6, 2, (0, 0, 172), seg=20, sh=0.8)


def SM_GrowthCluster(k):
    for i in range(7):                                        # low leathery pads
        a = 51 * i + 10
        def pad(u, v, a=a, i=i):
            r = lerp(8, 57, v)
            w = lerp(9, 24, math.sin(v * 2.4) ** 1.0) * (u - 0.5) * 2
            x, y, _ = polar(r, a)
            sx, sy = -math.sin(math.radians(a)), math.cos(math.radians(a))
            return (x + sx * w, y + sy * w, 3 + 13 * math.sin(v * 2.7) + 4 * abs(u - 0.5) * 2)
        k.sheet(pad, 4, 6, t=2.0, mat="Shell", sh=lambda p: 0.55 + p.z * 0.02)
    spots = [(0, 4, 0, 6, 82, 14), (-22, -8, -34, -12, 60, 11), (20, -16, 32, -26, 54, 10), (14, 22, 24, 36, 44, 10),
             (-14, 24, -24, 38, 36, 9), (30, 6, 46, 10, 34, 8), (-8, -28, -10, -44, 32, 8), (-36, 8, -48, 14, 26, 7)]
    for x, y, tx, ty, h, r in spots:
        sponge(k, (x * 0.6, y * 0.6, 0), (tx, ty, h), r * 0.62, r)
    for _ in range(9):
        p = polar(k.rng.uniform(20, 50), k.rng.uniform(0, 360), 6)
        k.ball(k.rng.uniform(5, 9), p, 7, 4, sh=0.95)


def SM_GrowthTall(k):
    """A leaning stalk with cupped shelves of uneven size; the tip bends over and holds one lit pod."""
    path = curve([(0, 0, 0), (9, 3, 48), (-8, -5, 104), (5, 4, 158), (2, 2, 196), (15, 0, 214), (27, -4, 204), (28, -5, 186)], 26)
    k.sweep(path, [13, 9, 7.5, 6.5, 5, 3.4, 2.4], 8, mat="Shell", section=[(1.25, 0), (0.6, 0.6), (0, 1.0), (-0.6, 0.6),
            (-1.25, 0), (-0.6, -0.6), (0, -1.0), (0.6, -0.6)], twist=300, sh=0.85, ang=60)
    for i in range(6):
        k.sweep(curve([(4, 0, 14), (16, 0, 8), (27 + 3 * (i % 2), 0, 0)], 6), [6, 4, 2], 6, mat="Shell", M=RZ(60 * i), sh=0.75)
    for i, (j, r) in enumerate(((4, 22), (6, 36), (8, 25), (10, 33), (12, 20), (14, 28), (16, 17), (18, 22))):
        def fan(u, v, r=r):                                   # upturned cup, open on the stalk side
            b = math.radians(lerp(-100, 100, u))
            q = lerp(3, r, v) * (1 + 0.05 * math.cos(u * 25) * v)
            return (q * math.cos(b) + r * 0.25 * v, q * math.sin(b), r * (0.42 * v * v - 0.08 * v) + 1.8 * math.cos(u * 25) * v * v)
        k.sheet(fan, 11, 3, t=lambda u, v: lerp(4.5, 1.4, v), M=T(*path[j]) @ RZ(140 * i + 20) @ RY(8),
                sh=lambda p, c=path[j]: 0.35 + 0.65 * smooth01(math.hypot(p.x - c.x, p.y - c.y) / 34))
    k.ball((21, 21, 29), path[-1] - Vector((0, 0, 8)), 12, 8, bump=lambda d: 1 + 0.07 * math.cos(6 * math.atan2(d.y, d.x)))
    k.lathe([(9, 0), (6, 6), (2.4, 9)], 9, path[-1], mat="Shell", sh=0.8)


def SM_SiltMound(k):
    def dome(u, v):
        a, r = u * math.tau, v
        reach = 86 + 10 * wob((math.cos(a), math.sin(a), 0), 0.7, 5)
        h = 34 * (1 - smooth01(r)) * (1 + 0.35 * wob((r * math.cos(a), r * math.sin(a), 1), 0.4, 6))
        h += 2.0 * math.sin(r * 21 + math.sin(a) * 2) * r * (1 - r) * 4 * 0.5
        return (reach * r * math.cos(a), reach * r * math.sin(a), max(0.8, h))
    k.sheet(dome, 30, 11, t=1.2, wrap=True, sh=lambda p: 0.62 + 0.011 * p.z)
    k.gear(17, 10, 5, M=T(36, -26, 14) @ RY(48) @ RX(20), mat="Brass", sh=0.85)
    for x, y, z, s in ((-44, 30, 6, 24), (-20, -48, 6, 17), (60, 34, 2, 14), (-66, -14, 1, 12)):
        k.rock((s * 1.3, s, s * 0.8), (x, y, z), mat="Slate", n=12)
    for a in (15, 120, 200, 290):
        k.barnacle(polar(44, a, 16), (0.3, 0.2, 1), 5)
    k.sweep(curve([(-8, 14, 22), (-14, 20, 40), (-30, 26, 36), (-34, 28, 14)], 9), 2.0, 6, mat="Shell", sh=0.7)


def SM_BookPile(k):
    stack = [((46, 60, 11), 0, 0, 5.5, 8, 0.8, "Cloth"), ((42, 56, 9), -3, 3, 15.5, -14, 1.0, "Teal"),
             ((38, 52, 10), 2, -2, 25, 22, 0.65, "Cloth"), ((34, 44, 7), -1, 2, 33.5, -6, 0.9, "Slate")]
    for size, x, y, z, r, sh, mat in stack:
        k.book(size, T(x, y, z) @ RZ(r), sh * (0.45 if mat == "Teal" else 1.0), mat)
    # One volume lies open on top, pages curling.
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: (lerp(-15, 15, v), s * lerp(0.4, 25, u), 38.4 + 7.5 * math.sin(u * 2.5) - 1.0 * u),
                6, 2, t=1.6, mat="Shell", M=RZ(16))
        k.sheet(lambda u, v, s=s: (lerp(-16, 16, v), s * lerp(0, 26, u), 37.2 + 3.4 * u), 1, 1, t=1.2, M=RZ(16), sh=0.8)
    k.box((30, 1.5, 1), M=T(0, 6, 46.4) @ RZ(20), c=0, mat="Brass")
    # Two have slid off.
    k.book((34, 48, 8), T(22, 10, 13) @ RZ(30) @ RY(-52), 0.95)
    k.book((26, 36, 7), T(-26, -14, 3.6) @ RZ(-38), 0.7, "Slate")
    k.box((8, 0.8, 0.4), (30, -30, 0.3), c=0, mat="Shell")


def SM_BrokenDial(k):
    # A stump of its old column still holds it, with fallen stones packed round.
    k.plate([polar(43, a)[:2] for a in range(0, 360, 45)], 17, (0, 0, 8.5), c=3, mat="Slate", sh=0.85)
    k.plate([polar(31, a)[:2] for a in range(20, 380, 45)], 16, (2, 0, 21), c=2.5, mat="Slate")
    for x, y, a, b, c in ((-52, 30, 46, 40, 34), (46, -48, 40, 38, 24), (56, 36, 30, 26, 20), (-40, -52, 24, 22, 18)):
        k.rock((a, b, c), (x, y, c * 0.36), 16, mat="Slate", sh=k.rng.uniform(0.8, 1.0))
    m = T(0, 0, 31) @ RZ(20) @ RY(-13)
    # The great ring has lost a sixth of its arc.
    k.plate(arc_band(57, 80, 35, 330, 30), 9, M=m, c=1.5)
    for i in range(33):
        a = 40 + 8.8 * i
        long = i % 4 == 0
        k.box((13 if long else 7, 2.4, 1.6), M=m @ RZ(a) @ T(69 if long else 72, 0, 5), c=0, sh=0.5)
    k.ring(41, 5, 6, M=m, seg=28, sh=0.9)
    for a in (75, 165, 255):
        k.box((46, 7, 5), M=m @ RZ(a) @ T(39, 0, 0), c=1, sh=0.85)
    k.lathe([(0, -8), (15, -6), (17, 2), (11, 7), (0, 8)], 16, M=m)
    # The upright shadow blade is bent but still stands.
    k.plate([(-15, 0), (36, 0), (33, 3), (8, 13), (-6, 27), (-11, 28), (-13, 20)], 3, M=m @ T(0, 0, 6) @ RZ(120) @ RX(90), c=0.8)
    # The missing piece leans against the stones.
    k.plate(arc_band(57, 80, -24, 24, 6), 9, M=RZ(2) @ T(62, 0, 14) @ RY(-24) @ T(-68, 0, 0), c=1.5, sh=0.8)
    for a in (100, 220, 300):
        k.barnacle((m @ T(*polar(68, a, 5))).translation, (0.2, 0, 1), 5)


def SM_Telescope(k):
    # Slate foot with three splayed brass legs.
    k.plate(octo(84, 20), 14, (-6, 0, 7), c=3, mat="Slate")
    for i in range(4):
        k.sweep(curve([(5, 0, 82), (17, 0, 54), (30, 0, 22), (47, 0, 10)], 6), [5.5, 4.2, 4.4, 5], 6, M=T(-6, 0, 0) @ RZ(45 + 90 * i))
        k.tube(7, 5, M=T(-6, 0, 0) @ RZ(45 + 90 * i) @ T(46, 0, 11), seg=8, sh=0.8)
    k.tube(9, 74, (-6, 0, 14), seg=12, r2=7, sh=0.85)
    k.lathe([(9, 0), (15, 4), (15, 12), (9, 16)], 12, (-6, 0, 80))
    # Fork, and the elevation arc on both sides.
    for s in (-1, 1):
        k.sweep(curve([(-6, 0, 90), (-6, s * 20, 93), (-6, s * 27, 110), (-6, s * 26, 126)], 8), 5, 6)
        k.plate(arc_band(41, 50, -168, -22, 10), 3.5, M=T(-6, s * 24, 122) @ RX(90), sh=0.95, c=0.7)
        for i in range(9):
            k.box((5, 1.8, 5), M=T(-6, s * 24, 122) @ RX(90) @ RZ(-162 + 16.8 * i) @ T(45, 0, 0), c=0, sh=0.5)
    # Barrel in three drawn stages, wide end up. Tilted so the glass faces +X and the sky.
    m = T(-2, 0, 122) @ RY(63)
    k.lathe([(13, -114), (15, -112), (15, -66), (18, -63), (18, -60)], 12, M=m, sh=0.9)
    k.lathe([(19, -62), (20.5, -58), (20.5, 26), (23, 30), (23, 34)], 14, M=m)
    k.lathe([(25, 32), (27, 36), (28, 92), (33, 98), (34, 112), (31, 113), (27, 106)], 18, M=m, sh=0.95)
    k.lathe([(27.5, 101), (22, 106), (12, 109), (0, 110)], 18, M=m, mat="Glass")
    for z in (-60, 34, 66):
        k.ring(24 if z < 40 else 30, 3, 5, M=m @ T(0, 0, z), seg=14, sh=0.75)
    k.lathe([(5, -124), (7, -122), (7, -114), (9, -112)], 12, M=m, mat="Slate")
    k.ball(24, M=m @ T(-24, 0, -78), seg=10, rows=6, mat="Slate")       # counterweight
    k.box((22, 5, 5), M=m @ T(-14, 0, -78), c=1)
    k.tube(5, 52, M=m @ T(-30, 0, -10), seg=10, sh=0.8)                 # finder
    for z in (0, 32):
        k.box((14, 4, 4), M=m @ T(-24, 0, z), c=0.8, sh=0.8)
    # Knee braces that carry the arc give the mount its width.
    for s in (-1, 1):
        k.tube(12, 6, M=T(-6, s * 27, 122) @ RX(-90 * s), seg=12)
        k.tube(3, 27, M=T(-6, s * 32, 122) @ RX(-90 * s), seg=8)
        k.torus(9, 2.2, M=T(-6, s * 57.8, 122) @ RX(90), seg=10, sides=4, sh=0.85)


def SM_SpecimenCrate(k):
    """A collector's crate, clearly made to be opened: an open box with a round window, a lid that lies on top of it
    (SM_SpecimenLid, hinged at -X), a clasp at +X and warm light coming through every seam."""
    k.lathe([(0, 9), (35, 9), (35, 10), (0, 10)], 4, spin=45, M=SC(1.4, 1.4, 1), mat="Wood", sh=0.4)
    # The light inside: a warm box behind the planks, so each gap glows, and a bed that glows up when the lid is off.
    for i in range(4):
        k.box((1.4, 72, 66), M=RZ(90 * i) @ T(35.6, 0, 45), c=0, mat="Amber", sh=0.55)
    k.box((70, 70, 2), (0, 0, 60), c=0, mat="Amber", sh=0.42)
    for _ in range(22):                                       # packing straw over the light
        x, y, a = k.rng.uniform(-28, 28), k.rng.uniform(-28, 28), k.rng.uniform(0, 360)
        k.sweep(curve([(-9, 0, 0), (0, 2, 4), (9, 0, 1)], 4), 0.8, 4, M=T(x, y, 61.5) @ RZ(a), mat="Cloth", sh=0.75)
    for r in range(4):
        m = RZ(90 * r)
        for i, z in enumerate((16.5, 33.5, 50.5, 67.5)):
            w = 16.2
            if r == 0 and i in (1, 2):                        # planks cut away round the window on +X
                for s in (-1, 1):
                    k.stone((4.4, 21, w), M=m @ T(39.4, s * 27.5, z), r=1.0, rough=0.25, grid=38, mat="Wood", sh=k.rng.uniform(0.8, 1.0))
            else:
                k.stone((4.4, 76, w), M=m @ T(39.4 + k.rng.uniform(-0.5, 0.5), 0, z), r=1.0, rough=0.25, grid=38, mat="Wood",
                        sh=k.rng.uniform(0.8, 1.0))
        for z, h in ((5, 10), (79.5, 9)):                     # frame rails
            k.stone((7.5, 78, h), M=m @ T(39.6, 0, z), r=1.4, rough=0.2, grid=38, mat="Wood", sh=0.9)
        k.stone((11, 11, 84), M=m @ T(38.6, 38.6, 42), r=1.6, rough=0.2, grid=24, mat="Wood", sh=0.85)
        for z in (9, 78):                                     # brass corner caps
            k.box((12.4, 12.4, 13), M=m @ T(38.7, 38.7, z), c=1.4, mat="Brass")
            for y in (31.5,):
                k.rivet((m @ T(45.2, 38, z)).translation, m @ Vector((1, 0, 0)), 1.5)
                k.rivet((m @ T(38, 45.2, z)).translation, m @ Vector((0, 1, 0)), 1.5)
    # The window: a brass porthole with something alive curled up behind the glass.
    p = T(41.5, 0, 42) @ RY(90)
    k.lathe([(16.5, -4), (21, -2.5), (21.5, 1), (20, 3.2), (17, 3.4), (16.5, 1)], 36, closed=True, M=p, mat="Brass")
    for i in range(8):
        k.rivet((p @ T(*polar(19, 45 * i, 3.2))).translation, (1, 0, 0), 1.4)
    k.ball((33, 33, 7), M=p @ T(0, 0, -0.5), seg=24, rows=8, mat="Amber", sh=lambda q: 0.55 + 0.4 * wob(q, 11, 4))
    k.sweep(curve([(42.6, -9, 34), (44.6, -3, 32), (45, 6, 35), (44.8, 8, 43), (44.6, 1, 47), (44.4, -6, 44), (44.4, -4, 40)], 20),
            [1.6, 3.6, 3.4, 2.8, 2.0, 0.8], 10, mat="Teal", sh=1.0)
    for y in (-7.4, 7.4):
        k.box((2.6, 2.0, 35), (45.6, y, 42), c=0.6, mat="Brass")
    # Hinge leaves on -X and the lower half of the clasp on +X; rope handles at the sides.
    for y in (-22, 22):
        k.box((2.4, 9, 12), (-44.2, y, 76), c=0.6, mat="Brass")
        k.tube(2.2, 11, M=T(-45, y - 5.5, 84.6) @ RX(-90), seg=12, mat="Brass")
    k.box((2.6, 13, 13), (44.4, 0, 75), c=0.9, mat="Brass")
    k.lathe([(2.0, 0), (2.0, 5), (3.4, 6), (3.0, 8), (0, 8.6)], 12, M=T(44, 0, 76) @ RY(90) @ SC(1, 1, 0.12), mat="Brass")
    for s in (-1, 1):
        k.sweep(curve([(-15, s * 42, 64), (-13, s * 44.2, 55), (0, s * 44.4, 50), (13, s * 44.2, 55), (15, s * 42, 64)], 14), 1.7, 8, mat="Linen", sh=0.9)
        for x in (-15, 15):
            k.ring(4.2, 1.6, 2, M=T(x, s * 42.4, 65) @ RX(90), seg=14, c=0.5, mat="Brass")
    # Glow in the joint under the lid.
    for r in range(4):
        k.box((2, 74, 3), M=RZ(90 * r) @ T(37.5, 0, 85.5), c=0, mat="Amber", sh=0.8)
    k.box((84, 84, 0.5), (0, 0, 0.25), c=0, mat="Wood", sh=0.3)
    for x in (-43, 43):                                       # the rim sits proud at the corners
        for y in (-43, 43):
            k.box((3.6, 3.6, 5), (x, y, 87.5), c=0.8, mat="Brass")


def SM_SpecimenLid(k):
    """Lies on the crate, hinge at -X. Its rim hangs over a little so that light shows under it."""
    k.stone((86, 86, 4), (0, 0, 4.2), r=1.2, rough=0.2, grid=22, mat="Wood", sh=0.55)
    for i in range(5):
        k.stone((86, 16.4, 5), (0, -34 + 17 * i, 7.0), r=1.3, rough=0.35, chip=1.2, grid=18, mat="Wood", sh=k.rng.uniform(0.82, 1.0))
    for r in range(4):
        k.box((5, 88, 8), M=RZ(90 * r) @ T(42.5, 0, 5), c=1.2, mat="Brass" if r % 2 else "Wood")
        k.box((11, 11, 10.4), M=RZ(90 * r) @ T(39.5, 39.5, 6), c=1.4, mat="Brass")
        k.rivet((RZ(90 * r) @ T(39.5, 39.5, 11.0)).translation, r=2.2)
    for x in (-24, 24):                                       # battens
        k.stone((9, 80, 3.4), (x, 0, 10.4), r=1.0, rough=0.2, grid=20, mat="Wood", sh=0.9)
        for y in (-30, -10, 10, 30):
            k.rivet((x, y, 12.0), r=1.3)
    for y in (-22, 22):                                       # hinge straps
        k.box((26, 7, 1.8), (-31, y, 11.4), c=0.6, mat="Brass")
        k.lathe([(5, 0), (5, 1.6), (4, 2.0)], 14, (-17, y, 10.4), mat="Brass")
        k.tube(2.2, 7, M=T(-43, y - 3.5, 3) @ RX(-90), seg=12, mat="Brass")
    # Hasp that drops over the clasp on +X, and a lifting ring.
    k.box((3, 10, 13), (43.5, 0, 6.6), c=0.8, mat="Brass")
    k.box((16, 10, 2), (36, 0, 12.2), c=0.7, mat="Brass")
    k.lathe([(9.5, 0), (9.5, 1.6), (7.5, 2.4), (0, 2.4)], 24, (0, 0, 10.6), mat="Brass")
    k.torus(6.2, 0.9, (0, 0, 13.1), seg=20, sides=6, mat="Brass")
    k.box((74, 74, 1), (0, 0, 0.5), c=0, mat="Amber", sh=0.7)


# ---------------------------------------------------------------- Interactive

def SM_ArrivalPlate(k):
    k.lathe([(180, 0), (180, 3), (176, 5.5), (150, 5.5)], 40, mat="Slate", sh=0.8)
    tick_ring(k, 172, 16, 8, 5, 24, seg=40)
    for i in range(12):                                       # petals of slate between brass spokes
        k.plate(arc_band(72, 150, 30 * i + 2, 30 * i + 28, 2), 5, (0, 0, 6.6), c=0.9, mat="Slate", sh=0.78 if i % 2 else 1.0)
    k.ring(154, 3, 10, (0, 0, 5), seg=32)
    k.ring(70, 7, 9, (0, 0, 5.5), seg=28)
    # Eight-pointed bearing star, long points on the axes.
    for i in range(8):
        r = 60 if i % 2 == 0 else 42
        w = 9 if i % 2 == 0 else 7
        k.hull([(0, 0, 11.6), (r, 0, 7.5), (22, w, 7.5), (22, -w, 7.5), (0, 0, 7)], M=RZ(45 * i), sh=0.95)
    k.lathe([(63, 4), (63, 6.2), (0, 6.2)], 24, mat="Slate", sh=0.85)
    k.lathe([(14, 7), (14, 11), (10, 12), (0, 12)], 16)
    k.ring(160, 2.6, 1.2, (0, 0, 9.4), seg=40, mat="Amber")
    k.ring(36, 2.2, 1.6, (0, 0, 6.8), seg=24, mat="Amber")


def SM_DescentHatch(k):
    k.lathe([(180, 0), (180, 10), (170, 20), (160, 22), (132, 22)], 32, mat="Slate", sh=0.9)
    k.lathe([(152, 20), (150, 34), (142, 40), (126, 40), (122, 34), (122, 8)], 32)
    k.ticks(134, 24, (9, 2.6, 1.4), 40.4, long_every=6, sh=0.5)
    # A shaft glow under eight overlapping blades.
    k.lathe([(121, 7), (121, 9), (0, 9)], 20, mat="Amber", sh=0.5)
    for i in range(8):
        pts = [polar(121, a)[:2] for a in range(-4, 46, 12)] + [(46, 58), (24, 36), (17, 8), (60, 4)]
        k.plate(pts, 4.5, M=RZ(45 * i) @ RX(3.0) @ T(0, 0, 21 + 0.35 * (i % 2)), c=1.1, sh=0.98 if i % 2 else 0.8)
        k.rivet((RZ(45 * i) @ T(104, 18, 25.5)).translation, r=4)
    # Centre: lifting wheel on a short post.
    k.lathe([(20, 16), (19, 28), (9, 34), (7, 50), (10, 53), (0, 56)], 12)
    k.torus(34, 4, (0, 0, 52), seg=18, sides=6, sh=0.95)
    for i in range(5):
        k.sweep([(6, 0, 46), (20, 0, 48), (33, 0, 52)], 2.8, 5, M=RZ(72 * i))
        k.ball(11, polar(38, 72 * i, 52), 6, 5, sh=0.85)
    for i in range(4):                                        # dogs that hold the rim
        m = RZ(90 * i + 45)
        k.box((44, 26, 20), M=m @ T(152, 0, 36), c=5, mat="Slate", taper=(0.85, 0.9))
        k.box((56, 11, 9), M=m @ T(142, 0, 49), c=2.5)
        k.lathe([(9, 0), (9, 5), (5, 8), (0, 8)], 6, M=m @ T(157, 0, 52))


def chest_band(k, y, r, z, w=7, t=2.6, half=None):
    pts = arc_band(r, r + t, 0, 180, 14)
    k.plate(pts, w, M=T(0, y, z) @ RX(90), c=0.5, sh=0.95)


def SM_SeaChest(k):
    """Open box; the lid is a piece of its own. Oiled planks in a heavy brass frame, and what lies inside catches the light."""
    for s in (-1, 1):
        for i in range(3):
            k.stone((5, 106, 14.2), (s * 34.5, 0, 13.6 + 14.8 * i), r=1.1, rough=0.25, grid=20, mat="Wood", sh=k.rng.uniform(0.82, 1.0))
            k.stone((66, 5, 14.2), (0, s * 53.5, 13.6 + 14.8 * i), r=1.1, rough=0.25, grid=20, mat="Wood", sh=k.rng.uniform(0.82, 1.0))
        for z, h in ((52, 6), (6.5, 7)):
            k.box((7.4, 118, h), (s * 36, 0, z), c=1.4)
            k.box((76, 7.4, h), (0, s * 56, z), c=1.4)
        for t in (-1, 1):
            k.box((12.4, 12.4, 53), (s * 33.8, t * 53.8, 28.8), c=2.2)
            for z in (16, 29, 42):
                k.rivet((s * 40, t * 53.8, z), (s, 0, 0), 1.7, seg=8)
                k.rivet((s * 33.8, t * 60, z), (0, t, 0), 1.7, seg=8)
            k.ball((13, 13, 10), (s * 33.5, t * 53, 5), 14, 8, sh=0.9)
        for y in (-22, 22):
            k.box((3, 8, 44), (s * 38, y, 29), c=0.9, sh=0.95)
            for z in (14, 30, 46):
                k.rivet((s * 39.5, y, z), (s, 0, 0), 1.6, seg=8)
        k.sweep(curve([(-12, s * 57, 36), (-11, s * 59.6, 28), (0, s * 59.8, 25), (11, s * 59.6, 28), (12, s * 57, 36)], 14), 1.7, 8, sh=0.95)
    k.box((66, 106, 5), (0, 0, 8), c=0, mat="Wood", sh=0.45)
    k.lathe([(15, -1.5), (16, 0), (15, 2), (12, 2.4), (0, 2.4)], 28, M=T(38.6, 0, 42) @ RY(90))       # lock
    k.plate([(-2.2, 6), (2.2, 6), (1.3, 0), (3, -7), (-3, -7), (-1.3, 0)], 1.2, M=T(41.0, 0, 42) @ RY(90) @ RZ(90), mat="Slate", sh=0.15)
    k.rock((58, 94, 26), (0, 0, 24), 40, sh=0.8)
    for _ in range(26):                                       # loose coin-like filings weights
        x, y = k.rng.uniform(-25, 25), k.rng.uniform(-44, 44)
        k.lathe([(3.4, 0), (3.8, 0.5), (3.4, 1.0), (0, 1.0)], 10, M=T(x, y, 35.4 - abs(x) * 0.12 - abs(y) * 0.07) @ RX(k.rng.uniform(-28, 28)) @ RY(k.rng.uniform(-28, 28)))
    cog_pile(k, [(-10, -24, 36, 25), (12, 8, 38, -30), (-4, 32, 35, 15)], 11)
    for at, size, mat in (((14, -20, 38), 10, "Amber"), ((-14, 6, 38), 8, "Teal"), ((4, -38, 36), 7, "Crystal")):
        k.hull([(Vector(polar(size * 0.5, 60 * i, 0)) + Vector(at)) for i in range(6)] + [Vector(at) + Vector((0, 0, size * 0.7)), Vector(at) - Vector((0, 0, size * 0.6))], mat=mat)


def SM_SeaChestLid(k):
    for i in range(6):                                        # staves
        a0, a1 = 180 / 6 * i + 0.7, 180 / 6 * (i + 1) - 0.7
        k.plate(arc_band(29, 33.5, a0, a1, 4), 110, M=SC(1.14, 1, 0.72) @ T(0, 0, 2.6) @ RX(90), c=0.7, mat="Wood", sh=k.rng.uniform(0.84, 1.0))
    for s in (-1, 1):
        k.plate([polar(32, a)[:2] for a in range(0, 181, 12)], 5, M=SC(1.14, 1, 0.72) @ T(0, s * 53.5, 2.6) @ RX(90), mat="Wood", sh=0.8)
        k.box((7, 120, 5), (s * 36.5, 0, 2.5), c=1.2)
        k.box((76, 7, 5), (0, s * 56.5, 2.5), c=1.2)
        for t in (-1, 1):
            k.box((9, 9, 6.4), (t * 35.6, s * 55.6, 3.2), c=1.5)
    for y in (-54, -22, 22, 54):
        k.plate(arc_band(33, 36, 0, 180, 24), 8, M=SC(1.12, 1, 0.72) @ T(0, y, 2.2) @ RX(90), c=0.7)
        for a in (25, 57, 90, 123, 155):
            p = polar(36, a)
            k.rivet((p[0] * 1.12, y, (p[1] + 2.2) * 0.72), (p[0], 0, p[1]), 1.7, seg=8, sh=0.9)
    k.ring(11, 3, 2.4, (0, 0, 26.4), seg=28, c=0.7)
    k.box((4, 13, 12), (38, 0, 5.5), c=1.3)
    k.rivet((40, 0, 7), (1, 0, 0), 2.6, seg=10)
    k.box((0.5, 1, 1), (0, 0, 27.6), c=0)


def SM_SealedCabinet(k):
    k.box((84, 134, 18), (0, 0, 9), c=3, sh=0.85)
    k.box((76, 122, 176), (-3, 0, 105), c=3, sh=0.62)
    k.box((84, 134, 12), (0, 0, 196), c=3)
    # Stepped crown with a shallow arc over the doors.
    k.plate([(-60, 0), (60, 0), (60, 6), (44, 18), (22, 25), (0, 28), (-22, 25), (-44, 18), (-60, 6)], 74,
            M=T(0, 0, 201) @ RZ(90) @ RX(90), c=2.5, sh=0.92)
    for s in (-1, 1):
        k.box((8, 54, 160), (36, s * 29, 106), c=2, sh=0.92)
        for z, h in ((68, 66), (146, 72)):
            k.box((3, 38, h), (40.5, s * 30, z), c=1.2, sh=0.76)
        k.tube(5, 172, (37, s * 61, 19), seg=10, sh=0.9)
        for z in (24, 104, 184):
            k.lathe([(6.4, -4), (6.4, 4)], 10, (37, s * 61, z), mat="Brass")
        for z in (52, 160):
            k.box((5, 16, 6), (41, s * 50, z), c=1.2, mat="Brass", sh=0.9)
        for x in (-30, 30):
            k.lathe([(9, 0), (7, 5), (8, 9)], 8, (x, s * 56, -4), mat="Brass", sh=0.8)
    # Two bars cross behind the great wax seal.
    for a in (38, -38):
        k.box((3.4, 146, 9), M=T(41.5, 0, 106) @ RX(a), c=1, mat="Brass", sh=0.95)
    m = T(41, 0, 106) @ RY(90)
    k.lathe([(23, 0), (24, 3), (20, 5), (17, 4)], 24, M=m, mat="Brass")
    k.lathe([(17.5, 2), (16, 5), (9, 4), (0, 4)], 14, M=m, mat="Amber", sh=0.9,
            lobe=lambda a, t: 1 + 0.06 * math.sin(a * 5 + 1))
    for a in (90, 210, 330):
        k.box((11, 2.6, 2.4), M=m @ RZ(a) @ T(8, 0, 4.4), c=0.5, mat="Brass")
    k.ball((10, 10, 9), (0, 0, 229), 10, 5, mat="Brass")


def SM_UnwoundClock(k):
    k.box((98, 156, 24), (-1, 0, 12), c=4, mat="Slate", sh=0.85)
    k.box((80, 128, 18), (0, 0, 32), c=4, mat="Slate")
    # Case: a leaning keel shape, wide at the shoulders.
    keel = [(-34, 40), (34, 40), (40, 90), (62, 150), (76, 205), (72, 250), (50, 282), (22, 294), (-22, 294),
            (-50, 282), (-72, 250), (-76, 205), (-62, 150), (-40, 90)]
    k.plate(keel, 52, M=RZ(90) @ RX(90), c=5, sh=0.7)
    k.plate([(x * 1.03, 168 + (z - 168) * 1.03) for x, z in keel], 10, M=T(20, 0, 0) @ RZ(90) @ RX(90), c=2, sh=0.95)
    m = T(27, 0, 214) @ RY(90)
    k.lathe([(66, -4), (66, 6), (60, 10), (55, 10), (55, 4), (0, 4)], 32, M=m)
    k.lathe([(55, 3), (55, 4.6), (0, 4.6)], 28, M=m, mat="Shell", sh=1.8)       # over 1, to lift the dial out of its own shadow
    k.ticks(47, 36, (6, 1.8, 1.4), 5.2, long_every=3, M=m, mat="Slate", sh=0.8)
    k.plate([(-14, -3), (30, -1.5), (40, 0), (30, 1.5), (-14, 3)], 2, M=m @ T(0, 0, 9) @ RZ(205), mat="Slate", c=0.4)
    k.plate([(-10, -4), (20, -2.4), (27, 0), (20, 2.4), (-10, 4)], 2, M=m @ T(0, 0, 12) @ RZ(-38), mat="Slate", c=0.4)
    k.lathe([(9, 4), (8, 15), (0, 17)], 14, M=m)
    # The run-down spring hangs out of the open belly.
    k.plate([(-26, 52), (26, 52), (40, 128), (0, 142), (-40, 128)], 3, M=T(25.5, 0, 0) @ RZ(90) @ RX(90), mat="Slate", sh=0.3)
    coil = [(31 + 0.10 * i, (6 + 0.36 * i) * math.cos(i * 0.42), 98 + (6 + 0.36 * i) * math.sin(i * 0.42)) for i in range(74)]
    coil += [(39, 34, 90), (41, 34, 76), (42, 28, 62), (43, 32, 48), (45, 40, 42)]
    k.sweep(coil, 1.0, section=[(-2.6, -0.9), (2.6, -0.9), (2.6, 0.9), (-2.6, 0.9)], up=(1, 0, 0), ang=60, sh=1.0)
    k.gear(17, 10, 5, M=T(30, -20, 66) @ RY(90))
    # Winding key on the side the player reaches first.
    k.tube(5, 19, M=T(28, 0, 98) @ RY(90), seg=10, sh=0.85)
    for s in (-1, 1):
        k.ring(9, 3.6, 4.5, M=T(44.6, s * 9.5, 98) @ RY(90), seg=14, c=0.9)
        k.tube(7, 60, (-6, s * 66, 34), seg=10, c=2, sh=0.85)     # drive weights
        k.tube(1.4, 110, (-6, s * 66, 92), seg=6)
    k.lathe([(16, 290), (13, 294), (5, 296), (0, 300)], 12, sh=0.95)


def SM_VigilLamp(k):
    k.plate(octo(90, 24), 12, (0, 0, 6), c=3, mat="Slate", sh=0.85)
    k.plate(octo(62, 16), 12, (0, 0, 17), c=3, mat="Slate")
    # Three ribs lean together and carry a wide bowl.
    k.lathe([(20, 22), (12, 30), (6, 48), (6, 90), (12, 104)], 12, ang=60, sh=0.85)
    for i in range(4):
        k.sweep(curve([(25, 0, 22), (15, 0, 50), (13, 0, 80), (30, 0, 108)], 9), [4, 2.8, 2.8, 3.4], 6, M=RZ(90 * i))
    k.lathe([(8, 100), (26, 104), (39, 116), (43, 128), (40, 129), (34, 119), (0, 113)], 24)
    k.ticks(43, 24, (1.6, 1.8, 6), 124.5, long_every=6, sh=0.55)
    k.lathe([(37, 122), (24, 121), (0, 123)], 20, mat="Silt", sh=0.7)
    # The wick is a coiled cone waiting for a flame, framed by two crescents.
    cone = [(r * math.cos(i * 0.7), r * math.sin(i * 0.7), 124 + i * 0.78) for i, r in ((i, 15 - i * 0.30) for i in range(48))]
    k.sweep(cone, [2.8, 2.4, 1.6], 6, mat="Amber", ang=80)
    for a in (0, 90):
        pts = arc_band(33, 38, -52, 232, 26)
        k.plate([(x, y) for x, y in pts], 4, M=T(0, 0, 158) @ RZ(a) @ RX(90), c=0.8, sh=0.95)
    k.lathe([(6, 190), (9, 194), (5, 197), (0, 200)], 10)


def SM_TinkersBench(k):
    for i in range(4):                                        # thick planks, uneven ends
        k.box((23, 214 - 5 * (i % 2), 9), (-34.5 + 23.2 * i, k.rng.uniform(-2, 2), 77), c=1.5, sh=k.rng.uniform(0.8, 1.0))
    for s in (-1, 1):
        k.box((82, 16, 73), (0, s * 86, 36.5), c=3, mat="Slate", taper=(0.92, 0.8))
        k.box((5, 200, 9), (s * 40, 0, 66), c=1, mat="Brass", sh=0.8)
    k.box((60, 160, 6), (0, 0, 22), c=1.2, sh=0.7)
    for y, r in ((-46, 15), (-10, 11), (24, 17)):
        k.tube(r, 26 + r * 0.6, (-4, y, 25), seg=10, c=2, mat="Brass" if y != -10 else "Glass", sh=0.75)
    for y in (-40, 40):                                       # drawers on +X
        k.box((8, 58, 15), (40, y, 63), c=1.4, sh=0.85)
        k.torus(4, 1.2, M=T(45.5, y, 62) @ RY(90), seg=10, sides=5, mat="Brass")
    # Back rail with hanging tools.
    for y in (-96, 96):
        k.tube(3, 40, (-43, y, 78), seg=8, mat="Brass")
    k.box((5, 200, 7), (-43, 0, 114), c=1.2, mat="Brass")
    for i, y in enumerate((-70, -48, -28, 34, 58)):
        k.box((3, 5, 22), (-39, y, 103), c=0, sh=0.9)
        k.box((4, 9 - i, 7), (-39, y, 90 + i), c=1, mat="Brass")
    # Vice, treadle lathe wheel, half-mended lens and a task lamp.
    k.box((26, 20, 14), (22, -78, 88), c=3, mat="Slate")
    k.box((10, 26, 18), (16, -78, 97), c=2.5, mat="Brass")
    k.box((10, 26, 18), (32, -78, 97), c=2.5, mat="Brass", sh=0.85)
    k.tube(3, 20, M=T(36, -78, 96) @ RY(90), seg=8, mat="Brass")
    k.tube(1.5, 24, (54, -78, 84), seg=6, mat="Brass")
    k.gear(19, 10, 5, M=T(-10, 78, 101) @ RX(90), mat="Brass")
    k.box((18, 6, 22), (-10, 72, 91), c=2, mat="Slate")
    k.gear(9, 8, 4, M=T(14, 60, 83.5), mat="Brass", spokes=3, sh=0.9)
    k.gear(6, 6, 3, M=T(27, 72, 83), mat="Brass", spokes=2, sh=0.8)
    k.torus(12, 1.8, M=T(8, 14, 84) @ RY(8), seg=16, sides=5, mat="Brass")
    k.lathe([(0, -2.5), (9, -1), (11, 0), (9, 1.6), (0, 3)], 16, M=T(8, 14, 84) @ RY(8), mat="Glass")
    k.sweep(curve([(-32, -30, 80), (-34, -32, 104), (-20, -28, 116), (-2, -22, 110)], 9), 1.9, 6, mat="Brass")
    k.lathe([(3, 6), (9, 0), (10, -3), (8, -3)], 12, M=T(0, -21, 108) @ RY(14), mat="Brass")
    k.ball(9, (0.5, -21, 104.5), 9, 6, mat="Amber")
    k.box((20, 28, 1), M=T(26, -26, 82) @ RZ(12), c=0, mat="Shell")
    k.box((5, 24, 4), (-46, 0, 60), c=0.8, mat="Brass")


def SM_MurkyFont(k):
    k.plate(octo(120, 30), 12, (0, 0, 6), c=3, sh=0.85)
    petal = lambda a, t: 1 + 0.07 * math.cos(a * 7) * math.sin(math.pi * min(1, t * 1.6))
    k.lathe([(46, 11), (34, 20), (26, 38), (27, 52), (44, 66), (66, 78), (76, 90), (76, 98), (70, 102), (62, 99),
             (57, 91), (0, 89)], 35, lobe=petal, ang=60)
    # Still water, too bright for how dark it is.
    k.sheet(lambda u, v: (59 * v * math.cos(u * math.tau), 59 * v * math.sin(u * math.tau),
                          94.2 + 0.9 * math.sin(v * 17) * (1 - v)), 24, 5, t=0.8, wrap=True, mat="Teal",
            sh=lambda p: 0.35 + 0.55 * (1 - min(1, math.hypot(p.x, p.y) / 59)) ** 1.3)
    k.ring(72, 5, 3.4, (0, 0, 101), seg=35, mat="Brass")
    for i in range(4):                                        # brass spouts rise from the rim and bow inward
        m = RZ(90 * i + 45)
        k.sweep(curve([(74, 0, 78), (79, 0, 92), (74, 0, 105), (60, 0, 106), (54, 0, 100)], 8), [4.4, 3.6, 3.0, 3.8], 7,
                mat="Brass", M=m)
        k.ball((9, 9, 9), M=m @ T(73, 0, 80), seg=8, rows=6, mat="Brass", sh=0.8)
    k.lathe([(29, 40), (32, 44), (29, 48)], 20, mat="Brass", sh=0.85)
    for a in (10, 70, 150, 200, 215, 330):
        p = polar(lerp(56, 69, k.rng.random()), a, 77)
        k.barnacle(p, (p[0], p[1], -30), k.rng.uniform(4, 7))
    k.ball((7, 7, 5), (0, 0, 107), 8, 4, mat="Teal")
    k.lathe([(3, 92), (1.6, 100), (2.4, 106)], 8, mat="Brass")


def SM_LootSatchel(k):
    square = lambda d: 1 / (abs(d.x) ** 4.5 + abs(d.y) ** 4.5 + abs(d.z) ** 4.5) ** (1 / 4.5) * (1 + 0.03 * wob(d, 0.5, 2))
    k.ball((25, 33, 24), (-1, 0, 12), 20, 12, sh=0.75, bump=square)
    k.lathe([(0, 0), (1, 0), (1, 1), (0, 1)], 4, (0, 0, 0), sh=0.5)
    over = curve([(-14.4, 0, 13), (-13.6, 0, 22), (-7, 0, 25.4), (4, 0, 25.8), (11.4, 0, 22), (13.4, 0, 14), (14.0, 0, 6)], 13)

    def drape(lift, half, taper):
        def f(u, v):
            i = min(11, int(v * 12))
            p = over[i].lerp(over[i + 1], v * 12 - i)
            q = Vector((p.x, 0, p.z - 13)).normalized() * lift
            w = half * (1 - taper * smooth01((v - 0.6) / 0.4))
            return (p.x + q.x, (u - 0.5) * 2 * w, p.z + q.z)
        return f
    k.sheet(drape(0.3, 17.2, 0.16), 6, 12, t=1.6, sh=1.0)
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: Vector(drape(1.4, 2.1, 0)(u, 0.10 + v * 0.88)) + Vector((0, s * 8.4, 0)), 1, 11, t=0.9, mat="Shell", sh=0.75)
        k.ring(3.2, 1, 1.4, M=T(15.6, s * 8.4, 9.5) @ RY(86), seg=10, mat="Brass")
        k.ball((4, 4, 5), (-1, s * 17, 19), 8, 5, mat="Brass", sh=0.85)
    k.sweep(curve([(-2, -8, 26), (-2, -6, 29), (-2, 6, 29), (-2, 8, 26)], 9), 1.2, 6, sh=0.7)
    # The shoulder strap has slid to the ground on both sides.
    for s in (-1, 1):
        k.sweep(curve([(-1, s * 17.4, 19), (4, s * 19, 10), (9, s * 19.4, 2), (18, s * 13, 0.9), (20, 0, 0.9)], 10), 1.0,
                section=[(-0.6, -1.7), (0.6, -1.7), (0.6, 1.7), (-0.6, 1.7)], ang=40, sh=0.6, up=(0, 1, 0))
    k.tube(2.4, 9, M=T(-13, -13.5, 18) @ RY(-20), seg=8, mat="Shell")     # a rolled chart peeks out
    k.lathe([(3.2, -15), (3.6, -14), (3.6, 14), (3.2, 15)], 9, M=T(-16.4, 0, 6) @ RX(90), sh=0.6, ang=50)     # bedroll behind
    for s in (-1, 1):
        k.torus(3.7, 0.7, M=T(-16.4, s * 8.4, 6) @ RX(90), seg=9, sides=4, mat="Shell", sh=0.75)


def SM_LootFilings(k):
    k.lathe([(14.5, 0), (12, 3), (7, 6.5), (0, 9)], 12, lobe=lambda a, t: 1 + 0.08 * math.sin(a * 5), sh=0.55, ang=70)
    for i in range(11):                                       # curled lathe shavings
        a, r = 33 * i * 3.1, 3 + 8.5 * ((i * 0.618) % 1)
        c = [(1.0 * t - 5, (1.9 + 0.1 * t) * math.cos(t * 1.15), (1.9 + 0.1 * t) * math.sin(t * 1.15)) for t in range(12)]
        k.sweep(c, 1.0, section=[(-0.9, -0.25), (0.9, -0.25), (0.9, 0.25), (-0.9, 0.25)], ang=40,
                M=T(*polar(r, a, 9.6 - r * 0.45)) @ RZ(a + 60) @ RY(k.rng.uniform(-28, 28)))
    cog_pile(k, [(5, -4, 9.5, 28), (-6, 3, 9, -22), (1, 8, 6.5, 50)], 5)
    k.gear(4.2, 7, 1.6, M=T(0, 0, 12) @ RX(76), spokes=3, sh=1.0)


def SM_LootTonic(k):
    k.lathe([(5.5, 0), (7.6, 1.5), (9, 6), (8.4, 13), (5, 18), (3.1, 21), (3.1, 25)], 16, ang=80,
            lobe=lambda a, t: 1 - 0.05 * (1 + math.cos(a * 6)) * (1 - t))
    k.lathe([(6, 0), (7.8, 0), (8.4, 2.6), (7.6, 3.6)], 16, mat="Brass", sh=0.85)
    k.lathe([(3.4, 21.5), (4.6, 23), (4.6, 25.5), (3.6, 27)], 12, mat="Brass")
    k.lathe([(2.9, 26), (3.5, 31.5), (2.6, 33), (0, 33.6)], 10, mat="Cloth")
    k.torus(3.0, 0.8, M=T(0, 0, 33.2) @ RX(90), seg=10, sides=5, mat="Brass")
    for i in range(3):
        k.sweep(curve([(7.8, 0, 3), (9.0, 0, 8), (8.2, 0, 14), (4.6, 0, 20), (4.2, 0, 23)], 8), 0.7, 5, M=RZ(120 * i), mat="Brass")


def SM_WarmMote(k):
    k.ball(13, seg=14, rows=9, sh=1.0)
    for i in range(4):                                        # four cupped slivers turning round the core
        def sliver(u, v):
            a = math.radians(lerp(-70, 70, v))
            w = 2.7 * math.cos(a) ** 0.8 * (u - 0.5) * 2
            return (11.4 * math.cos(a), w + 3 * math.sin(a), 11.8 * math.sin(a))
        k.sheet(sliver, 2, 8, t=0.8, M=RZ(90 * i), mat="Brass")
    for s in (-1, 1):
        k.lathe([(0, -1.6), (1.6, 0), (0, 1.6)], 6, (0, 0, s * 10.6), mat="Brass")
