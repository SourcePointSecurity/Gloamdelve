"""The Glass Reef in detail: grown, not built. Brain coral, plates and pipes of coral, bones of something long dead, and crystal.

The mass of coral has the same depth (8 cm before the middle) at both ends of every wall.
"""
import math

import numpy as np

import kit_hd_core as hc
import kit_hd_halls as halls
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar
from kit_hd_core import TAU, cells, cracks, d_box, facets, fbm, mix, pn, ridge, sm, terraces
from kit_hd_parts import burst, clip_box, shard, still_of


def folds(P, scale, seed):
    """The winding ridges of brain coral, 0..1."""
    f = pn(P, scale, seed) + 0.45 * pn(P, scale * 0.55, seed + 1)
    return 0.5 + 0.5 * np.cos(f * 15.0)


def polyps(P, size, seed):
    """Little cups, close together, each with a rim and a dark middle."""
    a, b, who, _ = cells(P, size, seed)
    t = a / size
    return sm(0.12, 0.34, t) * sm(0.62, 0.40, t), who


def grow(low=60.0):
    return lambda P: 0.6 * (1 - sm(0, low, P[:, 2] + 24 * pn(P, 40, 3))) + 0.6 * sm(0.05, 0.45, pn(P, 66, 6))


WALL = clip_box((-20, -199.7, 0), (19.8, 199.7, 320))


def mass(h, seed, change=None, main=None, top=300.0, big=1.0, shelves=()):
    """The body of a wall: swells of coral, each grown by another kind."""
    h.sill = "Coral"
    h.k.box((13, 400, 300), (-13.5, 0, 150), c=0, sh=0.35, part=0.0, mat="Coral")

    def fn(U, W):
        P = np.stack([U, W], -1)
        still = still_of(U, 40)
        a, b, who, way = cells(P + 10 * np.stack([pn(P, 40, seed), pn(P, 40, seed + 1)], -1), 74, seed + 2)
        edge = sm(0, 15, b - a)
        head = np.sqrt(np.clip(1 - (a / 62) ** 2, 0, 1))
        kind = np.floor(who[..., 0] * 3)
        brain = folds(P + who[..., 1:3] * 90, 20, seed + 5)
        cups, own = polyps(P, 7.5, seed + 6)
        knobs = np.clip(1 - cells(P, 10, seed + 7)[0] / 6.5, 0, 1) ** 0.5
        skin = np.where(kind == 0, 2.6 * brain, np.where(kind == 1, 1.9 * cups, 3.2 * knobs))
        tone = np.where(kind == 0, 0.66 + 0.34 * brain, np.where(kind == 1, 0.68 + 0.32 * cups, 0.66 + 0.34 * knobs))
        H = 5.5 + still * edge * (1.5 + 7.5 * head * big * (0.6 + 0.6 * who[..., 2])) - 3.0 * (1 - edge) + skin * (0.5 + 0.5 * still) * edge
        low = 6 * sm(34, 4, W + 10 * pn(P, 30, 8)) * still
        out = dict(h=H + low + 0.4 * fbm(P, 9, seed + 9), shade=tone * (0.62 + 0.38 * edge), part=np.where(still < 0.6, 0.0, 0.05 + 0.9 * who[..., 0]), mat=np.where((kind == 1) & (who[..., 1] > 0.30) & (still > 0.6) & (edge > 0.5), h.slot("Bone"), h.slot("Coral")))
        for y, z, w in shelves:                               # room above and below a shelf, or it would drown in the wall
            m = sm(w * 0.60, w * 0.42, np.abs(U - y)) * sm(-15, -5, W - z) * sm(40, 14, W - z)
            out["h"] = mix(out["h"], np.minimum(out["h"], 4 + 1.5 * skin * 0.4), m)
        if change:
            change(U, W, out, P, still)
        out["h"] = np.minimum(out["h"], 19.4)
        return out
    height = h.field("x", -200, 200, 0, top, 1.35, fn, main, skirt=-9.0)
    rng = np.random.default_rng(seed)
    # The crown of the wall: knuckles of coral that meet at the tile's ends at one height.
    ys = [-200, -128 + rng.uniform(-12, 12), -48 + rng.uniform(-12, 12), 38 + rng.uniform(-12, 12), 122 + rng.uniform(-12, 12), 200]
    for i, (a, b) in enumerate(zip(ys, ys[1:])):
        def knuckle(X, N, i=i):
            return 1.7 * folds(X, 15, seed + i) - 3.4 * np.clip(fbm(X, 26, seed + i + 9, 3), 0, 1) * 2
        h.stone((-20, a, top - 6), (20, b, 320), 1.9, r=8, rough=1.0, bites=1.4, corners=2.0, split=0, crack=0, skip=("-z",), rim=(("-y",) if i == 0 else ()) + (("+y",) if i == 4 else ()), mat="Coral", seed=seed + i, carve=knuckle, shade=0.92)
    h.grow = grow()
    return height


def table(h, y, z, w, seed, out=17.0, mat="Bone", x=4.0):
    """A shelf of plate coral: thin, ribbed below, its lip in soft scallops."""
    n, m = 90, 16
    u, v = np.meshgrid(np.linspace(-1, 1, n + 1), np.linspace(0, 1, m + 1), indexing="ij")
    span = np.sqrt(np.clip(1 - (np.abs(u) ** 2.2), 0, 1))
    lip = 1 + 0.10 * np.sin(u * 17 + seed) + 0.05 * np.sin(u * 41 + seed * 2)
    X = x + (out - x) * v * span * lip
    Y = y + u * w * 0.5 * (0.72 + 0.28 * v)
    P2 = np.stack([X, Y], -1)
    Z = z + 7 * v ** 1.6 + 1.3 * np.sin(u * 23 + seed) * v * v + 1.2 * pn(P2, 14, seed)
    top = np.stack([X, Y, Z + 1.4 * v ** 6 + 0.30 * np.cos(v * 26)], -1)
    low = np.stack([X * 0.985, Y, Z - 3.0 - 3.4 * (1 - v) - 1.6 * np.abs(np.sin(u * 46)) * (1 - 0.5 * v)], -1)
    i, j = np.meshgrid(np.arange(n), np.arange(m), indexing="ij")
    k = m + 1
    q = np.stack([i * k + j, (i + 1) * k + j, (i + 1) * k + j + 1, i * k + j + 1], -1).reshape(-1, 4)
    N = (n + 1) * k
    e = np.arange(n)
    lipf = np.stack([e * k + m + N, (e + 1) * k + m + N, (e + 1) * k + m, e * k + m], -1)
    h.add(np.concatenate([top.reshape(-1, 3), low.reshape(-1, 3)]), np.concatenate([q[:, ::-1], q + N, lipf]), mat, None, np.concatenate([(0.80 + 0.35 * v ** 3).reshape(-1), (0.5 + 0.3 * v).reshape(-1)]), 0, 0.8)


def organ(h, at, count, length, r, seed, mat="Coral", lean=(0.05, 0, 1), spread=0.35, keep=None):
    """Pipes of sponge, open at the top, ringed, in a cluster."""
    rng = np.random.default_rng(seed)
    base = np.array(at, float)
    way0 = np.array(lean, float) / np.linalg.norm(lean)
    for i in range(count):
        a, f = i * 2.4, math.sqrt((i + 0.3) / count)
        d = way0 + spread * f * np.array([0.35 * math.cos(a), math.sin(a), 0.25 * math.cos(a * 1.7)])
        d /= np.linalg.norm(d)
        p = base + np.array([math.cos(a) * r * 1.0, math.sin(a) * r * 2.6 * f * math.sqrt(count) * 0.5, 0])
        L, q = length * rng.uniform(0.5, 1.0), r * rng.uniform(0.8, 1.15)

        def radius(an, z, q=q, L=L, i=i):
            P = np.stack([np.cos(an) * q * 2, np.sin(an) * q * 2, z], -1)
            t = z / L
            return q * (0.72 + 0.36 * t ** 1.5) * (1 + 0.06 * np.sin(z / 2.1 + 2 * pn(P, 9, i))) + 0.9 * (cells(P, 4.6, i + seed)[0] / 4.6 - 0.4) + 1.0 * sm(0.93, 1.0, t)
        M = np.array(aim(tuple(d), tuple(p)))
        bend = (lambda P, M=M: (keep or (lambda x: x))(P @ M[:3, :3].T + M[:3, 3]))
        h.drum(radius, 0, L, 40, max(10, int(L / 1.7)), mat=mat, bend=bend, top=lambda P, q=q: -q * 1.5 * sm(q * 0.92, q * 0.55, np.hypot(P[:, 0], P[:, 1])), shade=lambda P: 0.95)


def staghorn(h, starts, seed, r=4.6, length=30.0, depth=4, mat="Coral", keep=None, up=0.16, voxel=1.1):
    """Branching coral grown into one body, with pale worn tips."""
    rng = np.random.default_rng(seed)
    tips = []

    def grow_arm(inner, at, way, L, q, d):
        way = way / np.linalg.norm(way)
        end = at + way * L
        if keep is not None:
            end = keep(end[None])[0]
        mid = (at + end) / 2 + rng.uniform(-1, 1, 3) * L * 0.1
        path = np.array([tuple(p) for p in curve([tuple(at), tuple(mid), tuple(end)], 9)])
        inner.tube(path, [q, q * 0.9, q * 0.74], 12, rough=0.10, scale=5)
        if d == 0:
            tips.append(end)
            return
        for _ in range(3 if d == depth else 2):
            grow_arm(inner, end, way + rng.uniform(-1, 1, 3) * 0.72 + np.array([0, 0, up]), L * rng.uniform(0.62, 0.86), q * 0.74, d - 1)

    def make(inner):
        for at, way in starts:
            grow_arm(inner, np.array(at, float), np.array(way, float), length * rng.uniform(0.8, 1.1), r, depth)
    h.fused(make, voxel, mat, 1, lambda V: 0.72 + 0.28 * sm(0, 40, np.linalg.norm(V[:, None] - np.array([s[0] for s in starts])[None], axis=2).min(1)), rough=0.7, scale=4.0, seed=seed, wear=1.2, bend=keep)
    for t in tips:
        h.k.ball(max(1.6, r * 0.74 ** depth * 1.9), tuple(t if keep is None else keep(t[None])[0]), 12, 8, mat="Bone")


# ---------------------------------------------------------------- Walls

def wall_garden(h):
    shelves = ((-120, 212, 96), (-92, 172, 66), (-140, 252, 76), (104, 240, 108), (134, 196, 78), (88, 160, 58), (4, 266, 80), (34, 228, 56))
    mass(h, 11, shelves=shelves)
    for i, (y, z, w) in enumerate(shelves):
        table(h, y, z, w, i * 1.7, 19.6, "Bone" if i % 3 else "Coral")
    rng = np.random.default_rng(4)
    burst(h, rng, (8, 14, 132), (0.75, 0.1, 0.5), 11, 32, 7.0, spread=0.9)
    burst(h, rng, (8, -40, 96), (0.8, -0.3, 0.4), 7, 22, 5.0, spread=0.9)
    burst(h, rng, (8, 168, 120), (0.8, 0.2, 0.6), 6, 20, 4.6, spread=0.9)
    organ(h, (4, -84, 6), 8, 84, 7.0, 5, keep=WALL)
    organ(h, (4, 84, 4), 6, 62, 6.4, 6, "Bone", keep=WALL)
    staghorn(h, [((8, 150, 10), (0.15, -0.2, 1))], 7, 5.0, 27, 4, keep=WALL)


def wall_geode(h):
    """The coral has grown round a hollow as wide as a door, and the hollow is full of crystal."""
    cy, cz = -20, 164

    def oval(U, W):
        a = np.arctan2(W - cz, U - cy)
        return np.hypot((U - cy) / 1.28, W - cz) - 70 * (1 + 0.07 * np.sin(3 * a + 1) + 0.05 * np.sin(7 * a))

    def change(U, W, out, P, still):
        d = oval(U, W)
        lip = ridge(d - 9, 15, 11)
        rings = 0.8 * np.sin(d * 1.5 + 2 * pn(P, 20, 3))
        inside = d < 4
        out["h"] = np.where(d < 24, np.maximum(out["h"] * sm(4, 24, d), 7 + lip + rings * sm(24, 6, d)), out["h"])
        out["mat"] = np.where((d < 15), h.slot("Bone"), out["mat"])
        out["part"] = np.where(d < 15, 0.6, out["part"])
        bed = -13 + 6 * facets(P, 11, 5, 0.6)
        out["h"] = np.where(inside, bed, out["h"])
        out["mat"] = np.where(inside, h.slot("Crystal"), out["mat"])
        out["shade"] = np.where(inside, 0.55, np.where(d < 15, 0.8 + 0.2 * rings, out["shade"]))
    shelves = ((128, 226, 92), (152, 184, 66), (112, 264, 60), (-168, 236, 52))
    mass(h, 12, change, shelves=shelves)
    rng = np.random.default_rng(8)
    for i in range(70):                                       # they all point to the middle
        a = rng.uniform(0, TAU)
        q = 70 * rng.uniform(0.25, 0.98) ** 0.6
        y, z = cy + math.cos(a) * q * 1.28, cz + math.sin(a) * q
        f = q / 70
        d = np.array([1.0, -math.cos(a) * f * 1.3, -math.sin(a) * f * 1.3]) + rng.uniform(-0.25, 0.25, 3)
        L = rng.uniform(13, 24) * (0.7 + 0.5 * f)
        shard(h, (-12, y, z), d, L, rng.uniform(3.0, 6.4), "Crystal", i, 6 if i % 4 else 5)
    for i, (y, z, w) in enumerate(shelves):
        table(h, y, z, w, i * 2.1, 19.6)
    organ(h, (4, 120, 4), 9, 96, 7.6, 9, keep=WALL)
    organ(h, (4, -150, 4), 6, 66, 6.6, 3, "Bone", keep=WALL)


def wall_cathedral(h):
    """Pipes of coral as tall as the wall, like an organ nobody plays."""
    def change(U, W, out, P, still):
        out["h"] = out["h"] - 7 * still * sm(20, 60, W)
        out["shade"] = out["shade"] * mix(1, 0.75, still)
    mass(h, 13, change)
    rng = np.random.default_rng(13)
    ys = np.linspace(-176, 176, 15)
    for i, y in enumerate(ys):
        top = 296 - 120 * abs(math.sin(i * 0.72 + 0.5)) ** 1.6 - rng.uniform(0, 12)
        r = rng.uniform(11.0, 13.5)
        y = y + rng.uniform(-3, 3)

        def radius(a, z, r=r, top=top, i=i):
            P = np.stack([np.cos(a) * r, np.sin(a) * r, z + i * 77], -1)
            ribs = np.cos(9 * a + 2.2 * pn(P, 60, 4))
            return r * (0.86 + 0.16 * (z / top) ** 2) + 1.3 * ribs + 0.8 * np.sin(z / 3.4 + pn(P, 22, i) * 3) + 1.4 * sm(top - 12, top, z) + 0.9 * (cells(P, 5, i)[0] / 5 - 0.4) - 7 * np.clip(fbm(P, 28, i + 3) - 0.16, 0, 1) * 2
        h.drum(radius, 0, top, 60, int(top / 1.9), (3 + rng.uniform(-2, 2), y), "Coral" if i % 4 else "Bone", bend=WALL, shade=rng.uniform(0.86, 1.0),
               top=lambda P, r=r, y=y: -15 * sm(r * 0.95, r * 0.5, np.hypot(P[:, 0] - 3, P[:, 1] - y)))
    for y, z in ((-100, 158), (24, 120), (134, 170)):
        burst(h, rng, (12, y, z), (0.7, rng.uniform(-0.5, 0.5), 0.6), 9, 22, 4.8, spread=1.0)
    for i, (y, z, w) in enumerate(((-60, 70, 64), (76, 60, 74), (90, 88, 50), (-150, 84, 60))):
        table(h, y, z, w, i * 1.3, 19.4, x=12)
    staghorn(h, [((12, -20, 4), (0.1, 0.3, 1))], 17, 4.4, 24, 4, "Bone", keep=WALL)


def bone_shaft(r, seed, L, knob=1.35):
    """Radius of a long bone, thicker at its ends, pitted and cracked along its length."""
    def radius(a, z):
        P = np.stack([np.cos(a) * r, np.sin(a) * r, z], -1)
        t = np.abs(z / L - 0.5) * 2
        return r * (1 + (knob - 1) * sm(0.72, 1.0, t)) + 0.6 * fbm(P * np.array([1, 1, 0.25]), 6, seed) - 1.8 * cracks(np.stack([a * r, z * 0.4], -1), 24, seed, 1.0, 0.35) - 3 * np.clip(fbm(P, 12, seed + 3) - 0.24, 0, 1)
    return radius


def bone_mass(h, seed, change=None):
    def inner(U, W, out, P, still):
        out["h"] = out["h"] - 5 * still
        out["shade"] = out["shade"] * mix(1, 0.8, still)
        if change:
            change(U, W, out, P, still)
    return mass(h, seed, inner, "Coral", big=0.7)


def spine(h, seed, z=292.0, count=8, x=6.0, r=13.0):
    for i in range(count):
        y = -175 + 50 * i

        def body(D, i=i):
            P = D * 20
            a = np.arctan2(D[..., 2], D[..., 0])
            waist = 1 - 0.20 * np.cos(np.clip(np.abs(D[..., 1]), 0, 1) * math.pi) * (np.abs(D[..., 1]) < 0.75)
            wing = 0.36 * np.exp(-((a - 1.9) / 0.22) ** 2) + 0.36 * np.exp(-((a - 0.6) / 0.24) ** 2) + 0.30 * np.exp(-((a + 0.9) / 0.26) ** 2)
            return dict(h=r * (waist + wing * (1 - np.abs(D[..., 1]) ** 2)) + 0.6 * fbm(P, 5, seed + i) - 2 * np.clip(fbm(P, 9, seed + i + 3) - 0.2, 0, 1), shade=0.8 + 0.2 * waist, part=0.1 * i + 0.05, mat=np.full(D.shape[:2], h.slot("Bone")))
        h.globe(body, 72, 44, M=T(x, y, z) @ SC(1.0, 1.55, 1.05) @ RX(3 * math.sin(i * 2.3)))


def alt_ribs(h):
    bone_mass(h, 21)
    spine(h, 5)
    for i in range(8):
        y = -175 + 50 * i
        lean = 9 * math.sin(i * 1.9)
        broken = i == 4
        pts = [(4, y, 284), (13, y + lean * 0.3, 262), (15, y + lean, 190), (14.5, y + lean * 0.8, 110), (11, y - lean * 0.4, 44), (6, y - lean, 4)]
        path = np.array([tuple(p) for p in curve(pts, 90)])
        if broken:
            path = path[:44]
        h.tube(path, [7.6, 6.4, 5.8, 5.6, 5.0, 3.6] if not broken else [7.6, 6.2, 5.0, 2.0], 26, "Bone", 0.07, 11, flat=1.32, seed=i + 1, shade=0.95)
    h.stone((8, 6, 26), (19, 40, 38), 1.4, r=4, rough=1.0, bites=2, corners=3, skip=(), mat="Bone", turn=24)
    rng = np.random.default_rng(3)
    for y, z in ((-150, 66), (-52, 30), (52, 150), (100, 60), (150, 210)):
        burst(h, rng, (8, y, z), (0.6, rng.uniform(-0.3, 0.3), 0.8), 9, 24, 5.0, spread=0.9)
    organ(h, (4, -98, 4), 7, 66, 6.6, 7, keep=WALL)
    staghorn(h, [((8, 126, 6), (0.1, 0.1, 1))], 9, 4.6, 26, 4, keep=WALL)


def alt_jaw(h):
    """A jaw wider than a street, teeth and all. Coral has grown on the gums."""
    bone_mass(h, 22)
    for lid, (z0, bow, d) in enumerate(((214, 34, -1), (104, -30, 1))):
        t = np.linspace(-1, 1, 130)
        path = np.stack([7.5 - 4 * t ** 2, 186 * t, z0 + bow * (t ** 2) * 1.2 * (1 if lid == 0 else 1)], -1)
        h.tube(path, [9, 15, 18, 19, 18, 15, 9], 40, "Bone", 0.07, 14, flat=0.58, seed=lid + 2, shade=0.95)
        n = 17
        for i in range(n):
            s = -0.9 + 1.8 * i / (n - 1)
            if (lid, i) in ((0, 5), (1, 11), (1, 3)):
                continue
            L = (50 - 20 * abs(s)) * (1.0 if i % 2 else 0.74)
            y, z = 186 * s, z0 + bow * s * s * 1.2 + d * 9
            pts = [(12 - 6 * s * s, y, z), (15 - 5 * s * s, y + 2, z + d * L * 0.5), (11 - 4 * s * s, y - 2, z + d * L)]
            h.tube(np.array([tuple(p) for p in curve(pts, 26)]), [7.4, 6.4, 3.6, 0.4], 22, "Shell" if i % 5 == 0 else "Bone", 0.03, 8, flat=0.8, seed=i, ribs=0, shade=1.0)
            h.tube(np.array([(8.5 - 5 * s * s, y, z - d * 6), (10 - 5 * s * s, y, z + d * 1), (10.5 - 5 * s * s, y, z + d * 4)]), [6, 9.0, 7.6], 18, "Coral", 0.12, 5, seed=i + 40, shade=0.8)
    rng = np.random.default_rng(5)
    for y, z in ((-52, 160), (62, 158), (150, 40)):
        burst(h, rng, (4, y, z), (0.9, rng.uniform(-0.2, 0.2), 0.1), 9, 21, 5.0, spread=0.9)
    organ(h, (4, -130, 2), 8, 74, 7.0, 7, keep=WALL)
    organ(h, (4, 40, 2), 6, 46, 6.0, 8, keep=WALL)


def alt_vertebrae(h):
    """The backbone stands on its end here, a drum on a drum, with fans of baleen to both sides."""
    bone_mass(h, 23)
    rng = np.random.default_rng(6)
    for c, y0 in enumerate((-96, 98)):
        for i in range(6):
            z = 26 + 47 * i
            y = y0 + 5 * math.sin(i * 1.7 + c)

            def radius(a, zz, i=i, z=z):
                P = np.stack([np.cos(a) * 22, np.sin(a) * 22, zz + i * 60], -1)
                v = (zz - z) / 21
                wing = 13 * np.exp(-((np.abs((a + math.pi) % TAU - math.pi) - 1.45) / 0.24) ** 2) * np.exp(-(v / 0.5) ** 2)
                return 17 + 5.2 * v ** 2 + wing + 0.7 * fbm(P, 6, i) - 2.4 * np.clip(fbm(P, 13, i + 3) - 0.18, 0, 1) + 0.7 * sm(0.80, 0.9, np.abs(v))
            h.drum(radius, z - 21, z + 21, 90, 28, (3, y), "Bone", bend=WALL, top=lambda P, y=y: -4 * np.clip(1 - np.hypot(P[:, 0] - 3, P[:, 1] - y) / 17, 0, 1), shade=0.95)
    for i in range(30):                                       # baleen: thin plates, frayed at the ends
        y = -40 + 80 * i / 29
        L = 210 - 60 * math.sin(math.pi * i / 29) + rng.uniform(-12, 12)
        h.blade([(2, y, 296), (12, y + 1, 270), (13, y, 296 - L * 0.6), (9, y - 2, 296 - L)], [7, 6.4, 5, 2.4], "Shell" if i % 3 else "Bone", 4, 44, 0.05, 3, side=(1, 0, 0), thick=1.0, seed=i, teeth=0.35, spine=0.2, shade=rng.uniform(0.8, 1))
    for y, z in ((-160, 90), (170, 150), (-10, 46)):
        burst(h, rng, (6, y, z), (0.8, 0, 0.6), 9, 24, 5.2, spread=0.9)
    organ(h, (4, 158, 2), 6, 60, 6.6, 3, keep=WALL)


# ---------------------------------------------------------------- Low walls, pillars

LOW = clip_box((-19.8, -199.6, 0), (19.8, 199.6, 59.8))


def low_reef(h, seed, crystal=(), bones=False, pipes=()):
    """A row of coral heads, back to back, the outer ones cut by the tile's end."""
    h.sill = "Coral"
    h.k.box((20, 398, 22), (0, 0, 11), c=0, sh=0.5, part=0.0)
    rng = np.random.default_rng(seed)
    ys = [-200] + [-166 + 36.9 * i + rng.uniform(-5, 5) for i in range(10)] + [200]
    for i, y in enumerate(ys):
        ends = i in (0, len(ys) - 1)
        r = 25 if ends else rng.uniform(21, 28)
        z = 26 if ends else rng.uniform(22, 32)
        kind = 0 if ends else i % 3

        def head(D, i=i, r=r, kind=kind, z=z):
            P = D * r + np.array([0, i * 61.0, 0])
            brain, (cups, own) = folds(P, 11, seed + i), polyps(P, 5.4, seed + i)
            knobs = np.clip(1 - cells(P, 8, seed + i)[0] / 5.2, 0, 1) ** 0.5
            s = (brain, cups, knobs)[kind]
            return dict(h=r + (2.4, 1.6, 2.8)[kind] * s + 2.2 * pn(P, 24, i), shade=0.64 + 0.36 * s, part=0.08 * i + 0.04, mat=np.full(D.shape[:2], h.slot("Bone" if kind == 1 and not ends else "Coral")))
        M = T(0, y, z) @ SC(0.80, 1.05, 1.1)
        before = len(h.V)
        h.globe(head, 110, 60, M=M)
        h.V[before] = LOW(h.V[before])
    for x, y in crystal:
        burst(h, rng, (x, y, 40), (0.2 * x / 8, 0.1, 1), 9, 21, 5.0, spread=0.8)
    for x, y in pipes:
        organ(h, (x, y, 26), 6, 36, 5.6, int(y + 300), "Bone" if y > 0 else "Coral", (0.1, 0, 1), 0.5, keep=LOW)
    if bones:
        t = np.linspace(0, 1, 60)
        for q, (y0, y1) in enumerate(((-140, -20), (40, 150))):
            h.tube(np.stack([-8 + 16 * t, y0 + (y1 - y0) * t, 44 + 11 * np.sin(math.pi * t)], -1), [5.4, 4.2, 4.0, 5.6], 24, "Bone", 0.07, 9, seed=q)
    for i in range(before + 1, len(h.V)):
        h.V[i] = LOW(h.V[i])
    h.grow = lambda P: 0.6 * sm(0.0, 0.5, pn(P, 50, 3)) + 0.4 * (1 - sm(0, 30, P[:, 2]))


def low_a(h):
    low_reef(h, 31, crystal=((4, -110), (-5, 30), (3, 138)))


def low_b(h):
    low_reef(h, 32, crystal=((3, 0),), pipes=((3, -120), (-3, 88)))


def low_c(h):
    low_reef(h, 33, crystal=((-4, 96),), bones=True)


def pillar_twist(h):
    zs = np.array([0, 12, 34, 66, 110, 150, 190, 230, 268, 298, 316, 320.0])
    rs = np.array([42, 38, 30, 26, 24, 23.5, 24, 26, 31, 38, 42, 40.0])

    def radius(a, z):
        P = np.stack([np.cos(a) * 26, np.sin(a) * 26, z], -1)
        arms = np.cos(5 * a + z * 0.021)
        cups, _ = polyps(P, 5.6, 5)
        brain = folds(P, 14, 6)
        kind = sm(-0.1, 0.1, pn(P, 44, 7))
        return np.interp(z, zs, rs) * (1 + 0.13 * arms) + 1.7 * mix(cups, brain, kind) + 2.4 * pn(P, 40, 8) - 9 * sm(0.80, 0.98, -arms) * sm(30, 80, z) * sm(290, 240, z)
    h.drum(radius, 0, 320, 200, 230, shade=lambda P: 0.76 + 0.24 * sm(20, 30, np.hypot(P[:, 0], P[:, 1])), bend=clip_box((-45, -45, 0), (45, 45, 320)), rings=26,
           top=lambda P: -3.4 + 3.0 * folds(P, 13, 9) - 5.0 * sm(16, 0, np.hypot(P[:, 0], P[:, 1])) + 0.8 * pn(P, 20, 4))
    rng = np.random.default_rng(3)
    for i in range(5):                                        # crystal fills the grooves
        for j in range(5):
            z = 70 + 44 * j + rng.uniform(-14, 14)
            a = (math.pi + TAU * i - z * 0.021 * 1.0) / 5
            d = np.array([math.cos(a), math.sin(a), 0])
            burst(h, rng, tuple(d * 15 + (0, 0, z)), tuple(d + (0, 0, 0.5)), 4, 18, 4.0, spread=0.7)
    for i, (a, z, w) in enumerate(((60, 96, 46), (62, 112, 34), (190, 196, 50), (188, 214, 36), (310, 130, 42))):
        n0 = len(h.V)
        table(h, 0, z, w, i, 43, "Bone", 18)
        m = np.array(RZ(a))
        h.V[n0] = h.V[n0] @ m[:3, :3].T
    for i in range(6):
        p = polar(31, 60 * i + 20)
        organ(h, (p[0], p[1], 0), 3, 34, 5.0, i, "Bone" if i % 2 else "Coral", (p[0] / 120, p[1] / 120, 1), 0.3, keep=clip_box((-45, -45, 0), (45, 45, 320)))
    h.grow = grow()


def pillar_bone(h):
    """Four long bones lashed together by coral."""
    for i in range(4):
        p = polar(16, 90 * i + 45)
        lean = 0.02 * (-1) ** i
        h.drum(bone_shaft(12.6, i, 312, 1.3), 4, 316, 60, 180, (p[0], p[1]), "Bone", bend=lambda P, lean=lean: P + np.stack([(P[:, 2] - 160) * lean, 0 * P[:, 2], 0 * P[:, 2]], -1), shade=0.95)
    for z0, z1, r in ((0, 46, 42), (112, 150, 34), (226, 256, 33), (284, 320, 42)):
        def radius(a, z, z0=z0, z1=z1, r=r):
            P = np.stack([np.cos(a) * r, np.sin(a) * r, z], -1)
            v = np.abs((z - (z0 + z1) / 2) / ((z1 - z0) / 2))
            foot = z0 == 0 or z1 == 320
            fade = (1 - 0.3 * v ** 3) if not foot else 1 - 0.34 * sm(0.0, 1.0, (z - z0) / (z1 - z0) if z0 == 0 else (z1 - z) / (z1 - z0))
            return r * fade + 2.2 * folds(P, 13, r) + 2.4 * pn(P, 30, 4)
        h.drum(radius, z0, z1, 150, int((z1 - z0) / 1.5), mat="Coral", bend=clip_box((-45, -45, 0), (45, 45, 320)), shade=0.92, rings=26 if z1 == 320 else 5, top=(lambda P: -3.0 + 2.8 * folds(P, 12, 9) + 0.8 * pn(P, 20, 4)) if z1 == 320 else None)
    rng = np.random.default_rng(5)
    for a, z in ((10, 60), (100, 176), (200, 90), (280, 200), (330, 264)):
        d = np.array([math.cos(math.radians(a)), math.sin(math.radians(a)), 0])
        burst(h, rng, tuple(d * 18 + (0, 0, z)), tuple(d + (0, 0, 0.8)), 7, 26, 5.0, spread=0.8)
    h.grow = grow()


# ---------------------------------------------------------------- Floors

def floor_reef(h):
    import random
    halls.slab_under(h, "Coral")
    spots = halls.rim_spots(random.Random(3), 13, 64)
    crys = h.slot("Crystal")

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = halls.tile_calm(U, V, 40)
        who, inside, mid = hc.paving(U, V, spots, wander=2.2, seed=4)
        own = np.random.default_rng(4).random((len(spots), 4))[who]
        dome = sm(0, 26, inside)
        kind = np.floor(own[..., 0] * 3)
        kind = np.where(np.abs(mid).max(-1) > 150, 0, kind)
        brain, (cups, _), = folds(P, 17, 5), polyps(P, 6.4, 6)
        flat = 0.5 * fbm(P, 12, 7) + facets(P, 14, 8, 0.05)
        skin = np.where(kind == 0, 1.2 * brain, np.where(kind == 1, 1.0 * cups, flat + 0.6))
        H = -2.6 + dome * (1.7 + 0.5 * (own[..., 1] - 0.5) * still) + skin * sm(0, 7, inside) * 0.9 - 1.8 * sm(3.0, 0, inside)
        vein = (inside < 2.6) & (pn(P, 60, 9) > 0.10)
        H = np.where(vein, -2.0 + 1.6 * np.abs(facets(P, 6, 3, 0.6)), H)
        return dict(h=np.clip(H, -6, 2.4), mat=np.where(vein, crys, np.where(kind == 1, h.slot("Bone"), 0)), part=np.where(np.abs(mid).max(-1) > 150, 0, own[..., 2]), shade=np.where(kind == 0, 0.7 + 0.3 * brain, np.where(kind == 1, 0.72 + 0.28 * cups, 0.95)) * (0.7 + 0.3 * sm(0, 6, inside)))
    height = h.field("z", -200, 200, -200, 200, 1.6, fn)
    halls.loose(h, height, 5, 26, (2.5, 8), ("Coral", "Shell", "Bone"))
    h.grow = lambda P: 0.6 * sm(0.0, 0.45, pn(P, 74, 5))


def floor_bones(h):
    """Pale sand over the small bones of a great many meals."""
    halls.slab_under(h, "Bone")

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = halls.tile_calm(U, V, 40)
        w = U * 0.6 + V * 0.8 + 26 * pn(P, 90, 2)
        rip = np.abs(np.sin(w * 0.20 + pn(P, 40, 3)))
        H = -2.8 + still * (1.6 * fbm(P, 80, 4) + 1.3 * (1 - rip) ** 0.8 * sm(-0.4, 0.3, pn(P, 70, 6)) + 0.4 * fbm(P, 7, 5))
        return dict(h=H, part=0.0, shade=0.88 + 0.1 * (1 - rip) * still)
    height = h.field("z", -200, 200, -200, 200, 1.75, fn, "Bone")
    rng = np.random.default_rng(6)
    for i in range(26):                                       # ribs and long bones, half sunk
        x, y, a, L = *rng.uniform(-130, 130, 2), rng.uniform(0, TAU), rng.uniform(26, 66)
        t = np.linspace(-0.5, 0.5, 30)
        bow = rng.uniform(4, 16) * (i % 2)
        px = x + math.cos(a) * L * t - math.sin(a) * bow * np.cos(math.pi * t)
        py = y + math.sin(a) * L * t + math.cos(a) * bow * np.cos(math.pi * t)
        r = rng.uniform(1.7, 3.2)
        z = np.minimum(height(px, py) + r * 0.25, 3.0 - r * 0.9)
        h.tube(np.stack([px, py, z], -1), [r * 1.35, r, r * 0.9, r * 0.9, r * 1.35] if not i % 2 else [r, r, r * 0.8, r * 0.3], 14, "Bone" if i % 3 else "Shell", 0.06, 6, seed=i, shade=1.0)
    for i in range(6):
        x, y = rng.uniform(-150, 150, 2)
        burst(h, rng, (x, y, -3), (0, 0, 1), 5, 6.0, 3.0, spread=1.2)
    halls.loose(h, height, 7, 30, (2.5, 7), ("Shell", "Coral", "Bone"))
    h.grow = lambda P: 0.3 * sm(0.1, 0.5, pn(P, 80, 5))


def floor_scales(h):
    """The road: a pavement like the back of a fish, each scale worn at its high edge."""
    halls.slab_under(h, "Coral")

    def fn(U, V):
        P = np.stack([U, V], -1)
        w, step = 400 / 6, 50.0
        best = np.full(U.shape, -9.0)
        part, mat, shade = np.zeros(U.shape), np.zeros(U.shape, int), np.ones(U.shape)
        for j in range(-1, 10):
            for off in range(-1, 8):
                cx = -200 + w * (off + (0.5 if j % 2 else 0.0))
                cy = -200 + step * j + 6
                d = np.hypot((U - cx) / (w * 0.5), np.minimum(V - cy, 0) / 40)
                back = V - cy
                inside = (1 - d) * 26
                if not (inside > -1).any():
                    continue
                i = off % 6
                r = np.random.default_rng(i * 17 + (j % 8) * 5 + 1).random(4)
                nib = np.clip(fbm(P, 13, 3) - 0.14, 0, 1) * 9 * halls.tile_calm(U, V, 20)
                e = sm(0, 3.2, inside - nib)
                H = -1.0 - 3.6 * np.clip((back + 40) / 92, 0, 1.2) - 2.4 * (1 - e) + 0.7 * np.cos(d * 19) * 0.45 * sm(0, 6, inside) + 1.4 * sm(0.55, 0.95, d) * e
                H = np.where((inside < 0) | (back > 52), -9, H)
                up = H > best
                best = np.where(up, H, best)
                part = np.where(up, 0.05 + 0.9 * r[0], part)
                mat = np.where(up, 0 if r[1] > 0.3 else h.slot("Bone"), mat)
                shade = np.where(up, 0.74 + 0.26 * sm(0.4, 0.95, d), shade)
        low = -5.4 + 0.6 * fbm(P, 9, 5)
        gap = best < low
        return dict(h=np.minimum(np.maximum(best, low) + 0.25 * fbm(P, 8, 6), 1.8), part=part, mat=np.where(gap, h.slot("Crystal"), mat), shade=np.where(gap, 0.8, shade))
    height = h.field("z", -200, 200, -200, 200, 1.5, fn)
    halls.loose(h, height, 8, 14, (2, 6), ("Shell", "Coral"))
    h.grow = lambda P: 0.45 * sm(0.1, 0.5, pn(P, 80, 5))


# ---------------------------------------------------------------- Landmark

def landmark(h):
    """The Sleeper's Head: a skull the size of a house, reared on its broken neck, crowned with crystal."""
    rng = np.random.default_rng(71)

    def rock(a, z):
        P = np.stack([np.cos(a) * 280, np.sin(a) * 280, z], -1)
        return 318 - 130 * sm(0, 150, z) - 30 * sm(130, 170, z) + 20 * pn(P, 90, 2) * sm(0, 30, z + 20) - 12 * np.clip(pn(P, 60, 9), 0, 1) + 5 * folds(P, 44, 3) + 4 * polyps(P, 17, 4)[0] + 2 * fbm(P, 16, 5)
    h.drum(rock, 0, 168, 300, 70, shade=0.9, bend=clip_box((-328, -328, 0), (328, 328, 400)), top=lambda P: 10 * pn(P, 50, 3) + 4 * folds(P, 34, 5))

    def skull(D):
        x, y, z = D[..., 0], D[..., 1], D[..., 2]
        P = D * 170
        side = np.abs(y)
        R = 178 + 30 * np.clip(x, 0, 1) ** 1.6 * sm(0.3, -0.5, z) - 26 * np.clip(-z, 0, 1) - 22 * sm(0.35, 0.85, side) * sm(0.2, -0.4, z)
        eye = np.sqrt(((side - 0.50) / 0.23) ** 2 + ((z - 0.10) / 0.21) ** 2) * (x > 0) + 9 * (x <= 0)
        R = R - 84 * sm(1.05, 0.72, eye) + 17 * np.exp(-((eye - 1.22) / 0.20) ** 2)
        brow = np.exp(-(((z - 0.40 - 0.18 * side) / 0.075) ** 2)) * (x > 0.2) * sm(0.95, 0.7, side)
        R = R + 22 * brow
        nose = np.sqrt((side / 0.105) ** 2 + ((z + 0.24) / 0.15) ** 2) * (x > 0) + 9 * (x <= 0)
        R = R - 52 * sm(1.1, 0.7, nose - 0.35 * (side < 0.02)) + 7 * np.exp(-((nose - 1.3) / 0.2) ** 2)
        cheek = np.exp(-(((side - 0.72) / 0.13) ** 2 + ((z + 0.18) / 0.10) ** 2)) * (x > -0.1)
        R = R + 24 * cheek
        seam = np.abs(y + 0.05 * np.sin(x * 26 + z * 19)) + 9 * (z < 0.45)
        R = R - 5 * sm(0.022, 0.008, seam) - 10 * cracks(P, 110, 5, 3.2, 0.5) - 22 * np.clip(fbm(P, 60, 6, 3) - 0.2, 0, 1)
        ridges = 6 * np.exp(-((side - 0.30) / 0.05) ** 2) * (z > 0.35)
        R = R + ridges + 2.6 * fbm(P, 34, 7) + 0.9 * fbm(P, 9, 8)
        glow = (eye < 0.62) | (nose < 0.5)
        return dict(h=R, mat=np.where(glow, h.slot("Crystal"), h.slot("Bone")), shade=np.where(glow, 0.9, 0.62 + 0.38 * sm(0.7, 1.2, np.minimum(eye, nose))), part=np.where(glow, 0.4, 0.15))
    head = T(20, 0, 430) @ RY(8) @ SC(1.12, 0.92, 1.0)
    h.globe(skull, 400, 236, M=head)
    # Teeth of the upper jaw, and a lower jaw sunk askew into the coral.
    m = np.array(head)
    for i in range(13):
        s = -1 + 2 * i / 12
        a = s * 1.05
        at = np.array([math.cos(a) * 168, math.sin(a) * 150, -106 - 10 * abs(s)])
        L = (92 if i in (3, 9) else 58) * (1 - 0.25 * abs(s))
        pts = [at + (0, 0, 26), at, at + (9, 0, -L * 0.55), at + (0, 0, -L)]
        w = np.array([tuple(p) for p in curve([tuple(p) for p in pts], 26)]) @ m[:3, :3].T + m[:3, 3]
        h.tube(w, [15, 14, 9, 1], 26, "Bone" if i % 4 else "Shell", 0.03, 14, seed=i)
    t = np.linspace(-1, 1, 110)
    jaw = np.stack([40 + 176 * np.cos(t * 1.35), 158 * np.sin(t * 1.35) + 14, 190 + 40 * t ** 2 - 12 * t], -1)
    h.tube(jaw, [18, 26, 30, 30, 30, 26, 18], 40, "Bone", 0.06, 24, seed=5)
    for i in range(12):
        q = jaw[8 + i * 8]
        h.tube(np.array([q + (0, 0, 12), q + (4, 0, 34), q + (0, 0, 40 + 34 * (i % 2))]), [12, 9, 1], 22, "Bone", 0.03, 12, seed=i)
    for i in range(5):                                        # the neck
        c = np.array([-150 - 34 * i, 6 * (-1) ** i, 320 - 58 * i])

        def bone(D, i=i):
            a = np.arctan2(D[..., 1], D[..., 2])
            w = 0.7 * np.exp(-(a / 0.22) ** 2) + 0.45 * np.exp(-((np.abs(a) - 1.7) / 0.26) ** 2)
            return dict(h=44 * (1 + w * (1 - D[..., 0] ** 2)) + 2 * fbm(D * 40, 12, i) - 5 * np.clip(fbm(D * 40, 22, i + 3) - 0.2, 0, 1), mat=np.full(D.shape[:2], h.slot("Bone")), part=0.1 * i + 0.2)
        h.globe(bone, 100, 60, M=T(*c) @ RY(-58))
    # The crown.
    for i in range(15):
        a = math.radians(24 * i + rng.uniform(-6, 6))
        q = 104 + 14 * (i % 2)
        at = np.array([math.cos(a) * q * 0.9 - 6, math.sin(a) * q, 536 + 22 * math.cos(a * 2)])
        d = np.array([math.cos(a) * 0.5, math.sin(a) * 0.5, 1.0])
        burst(h, rng, tuple(at), tuple(d), 4, 200 * (0.6 + 0.4 * abs(math.cos(a * 1.5))), 23, spread=0.35)
    burst(h, rng, (-6, 0, 566), (0.05, 0, 1), 6, 250, 32, spread=0.3)
    for i in range(16):
        a = 22.5 * i + 6
        p = polar(rng.uniform(226, 276), a)
        z = 26 + 40 * (i % 2)
        if i % 3 == 0:
            burst(h, rng, (p[0], p[1], z), (p[0] / 400, p[1] / 400, 1), 7, 96, 17, spread=0.6)
        else:
            organ(h, (p[0], p[1], z - 10), 6, 120, 13, i, "Coral" if i % 2 else "Bone", (p[0] / 500, p[1] / 500, 1), 0.4, keep=clip_box((-328, -328, 0), (328, 328, 838)))
    staghorn(h, [((150, 214, 60), (0.1, 0.3, 1)), ((-30, -262, 40), (0, -0.2, 1)), ((190, -170, 60), (0.2, -0.2, 1))], 77, 13, 66, 4, keep=clip_box((-328, -328, 0), (328, 328, 838)), voxel=4.2)
    h.grow = lambda P: 0.6 * sm(0.0, 0.45, pn(P, 90, 5)) + 0.4 * (1 - sm(0, 90, P[:, 2]))


PIECES = {
    "SM_Reef_Wall_HD": (wall_garden, 6400, 1024),
    "SM_Reef_Wall_HD2": (wall_geode, 6600, 1024),
    "SM_Reef_Wall_HD3": (wall_cathedral, 6600, 1024),
    "SM_Reef_WallAlt_HD": (alt_ribs, 7000, 1024),
    "SM_Reef_WallAlt_HD2": (alt_jaw, 7000, 1024),
    "SM_Reef_WallAlt_HD3": (alt_vertebrae, 7000, 1024),
    "SM_Reef_WallLow_HD": (low_a, 3000, 1024),
    "SM_Reef_WallLow_HD2": (low_b, 3400, 1024),
    "SM_Reef_WallLow_HD3": (low_c, 3200, 1024),
    "SM_Reef_Pillar_HD": (pillar_twist, 4600, 1024),
    "SM_Reef_Pillar_HD2": (pillar_bone, 4400, 1024),
    "SM_Reef_Floor_HD": (floor_reef, 3800, 1024),
    "SM_Reef_FloorAlt_HD": (floor_bones, 3800, 1024),
    "SM_Reef_FloorPath_HD": (floor_scales, 3800, 1024),
    "SM_Reef_Landmark_HD": (landmark, 16000, 1024),
}
NEW = {"SM_Reef_Landmark": ((660, 660, 840), "Coral", "Off")}
