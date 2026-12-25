"""Workshop for the armour of round four: soft shapes as distance fields (the Clay of kit_people), hard fittings as turned and swept solids.

A piece is drawn on the hero's body at rest, in centimetres, facing -Y, left side on +X, and exported with its anchor on the body as the origin.
A cut is a function that is below 0 where material stays; edging() and inlay() lay thin metal on any clay, which is how the grades grow richer.
Paint in the vertex colours as everywhere: R shade, G wear, B cover, A a number per part. Normals of the light version come from the full field.
"""
import json
import math
import os
import sys
import zlib

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import numpy as np  # noqa: E402
import kit_common as kc  # noqa: E402
import kit_hd_core as H  # noqa: E402
import kit_hd_props as HP  # noqa: E402
import kit_people as K  # noqa: E402
from kit_people import Clay, block, cone, egg, fbm, flare, hoop, mix, noise, path, rod, step01, turned  # noqa: E402,F401

F = np.float32
TAU = math.tau
OUT = os.path.join(kc.ROOT, "Art", "Export5", "Armour")
GRADES = ("Plain", "Fine", "Wondrous")
RARITY = ("Plain", "Gilded", "Storied")                       # whose metal a grade wears before the game puts the item's own on it

if H.LOOKS is None:
    H.LOOKS = H.read_looks()
for _g, _t in HP.TRIMS.items():
    H.LOOKS["Trim_" + _g] = dict(Wear=(_t[3], 0.8), Cover=((0.10, 0.06, 0.035), 0.5))

# Joints of the common skeleton at rest (art4b_armour_fit.py printed them).
J = {k: np.array(v, F) for k, v in dict(
    pelvis=(0, -2.281, 95.897), spine_04=(0, -3.718, 121.926), spine_05=(0, -0.525, 141.102), neck_01=(0, 1.567, 152.805), head=(0, -0.663, 162.575), clavicle_l=(1.428, 1.74, 146.301),
    upperarm_l=(19.01, 2.557, 143.584), lowerarm_l=(35.007, 1.907, 120.892), hand_l=(47.769, -15.699, 104.467), middle_01_l=(52.646, -21.976, 99.222), index_01_l=(50.532, -23.732, 99.678),
    pinky_01_l=(53.54, -17.628, 97.968), thigh_l=(9.969, -2.541, 93.543), calf_l=(12.332, -2.596, 50.266), foot_l=(14.088, 0.994, 8.238), ball_l=(15.778, -13.929, 0.751)).items()}
for _n in list(J):
    if _n.endswith("_l"):
        J[_n[:-1] + "r"] = J[_n] * np.array([-1, 1, 1], F)


# ---------------------------------------------------------------- Frames

def unit(v):
    v = np.asarray(v, float)
    return v / max(np.linalg.norm(v), 1e-9)


def frame(z, at=(0, 0, 0), x=None):
    """4 x 4: local z runs along z, local x as near to x as it can."""
    z = unit(z)
    x = np.array(x if x is not None else ((0, 0, 1) if abs(z[2]) < 0.9 else (0, -1, 0)), float)
    x = unit(x - z * (x @ z))
    m = np.eye(4)
    m[:3, 0], m[:3, 1], m[:3, 2], m[:3, 3] = x, np.cross(z, x), z, at
    return m


def turn(deg, axis="z"):
    a = math.radians(deg)
    m = np.eye(4)
    i, j = dict(x=(1, 2), y=(2, 0), z=(0, 1))[axis]
    m[i, i] = m[j, j] = math.cos(a)
    m[i, j], m[j, i] = -math.sin(a), math.sin(a)
    return m


def move(x, y=None, z=None):
    m = np.eye(4)
    m[:3, 3] = x if y is None else (x, y, z)
    return m


def to3(m):
    """The turn of a frame as the shapes of kit_people want it."""
    from mathutils import Matrix
    return Matrix([list(r[:3]) for r in np.asarray(m)[:3]])


def lane(points, n):
    return np.array([tuple(p) for p in kc.curve([tuple(map(float, p)) for p in points], n)], float)


# ---------------------------------------------------------------- Hard solids: V, F (triangles)

def _grid(rows, seg, wrap=True):
    i, j = np.meshgrid(np.arange(rows - 1), np.arange(seg if wrap else seg - 1), indexing="ij")
    k = (j + 1) % seg
    a, b, c, d = i * seg + j, i * seg + k, (i + 1) * seg + k, (i + 1) * seg + j
    return np.concatenate([np.stack([a, b, c], -1).reshape(-1, 3), np.stack([a, c, d], -1).reshape(-1, 3)])


def lathe(profile, seg=24, squash=1.0, lobe=None):
    """Turned round z from (radius, z), low to high. Open ends are closed with a lid."""
    pr = [(max(r, 0.0), z) for r, z in profile]
    if pr[0][0] > 1e-3:
        pr.insert(0, (0.0, pr[0][1]))
    if pr[-1][0] > 1e-3:
        pr.append((0.0, pr[-1][1]))
    a = np.arange(seg) / seg * TAU
    body = pr[1:-1]
    R = np.array([p[0] for p in body])[:, None] * np.ones(seg)
    if lobe is not None:
        R = R * lobe(a)[None]
    Z = np.array([p[1] for p in body])[:, None] * np.ones(seg)
    V = np.stack([R * np.cos(a), R * np.sin(a) * squash, Z], -1).reshape(-1, 3)
    n = len(V)
    V = np.concatenate([V, [(0, 0, pr[0][1]), (0, 0, pr[-1][1])]])
    k = np.arange(seg)
    q = (k + 1) % seg
    last = (len(body) - 1) * seg
    return V, np.concatenate([_grid(len(body), seg), np.stack([q, k, np.full(seg, n)], -1), np.stack([last + k, last + q, np.full(seg, n + 1)], -1)])


def sweep(points, r, seg=10, lobes=0, deep=0.25, twist=0.0, flat=1.0, up=(0, 0, 1), closed=False):
    """A tube along points. lobes and twist make rope of it; twist in degrees per cm."""
    P = np.asarray(points, float)
    n = len(P)
    r = np.interp(np.linspace(0, 1, n), np.linspace(0, 1, len(r)), r) if isinstance(r, (list, tuple, np.ndarray)) else np.full(n, float(r))
    tan = (np.roll(P, -1, 0) - np.roll(P, 1, 0)) if closed else np.gradient(P, axis=0)
    tan /= np.maximum(np.linalg.norm(tan, axis=1, keepdims=True), 1e-9)
    s = np.array(up, float)
    if abs(unit(s) @ tan[0]) > 0.95:
        s = np.array([1.0, 0, 0]) if abs(tan[0][0]) < 0.8 else np.array([0, 1.0, 0])
    S = np.zeros((n, 3))
    for i in range(n):
        s = unit(s - tan[i] * (s @ tan[i]))
        S[i] = s
    O = np.cross(tan, S)
    way = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))])
    a = np.arange(seg) / seg * TAU
    R = r[:, None] * np.ones(seg)
    if lobes:
        R = R * (1 - deep * (0.5 - 0.5 * np.abs(np.cos((a[None] + np.radians(twist * way)[:, None]) * lobes / 2)) ** 0.7 * 2 + 0.5))
    V = P[:, None] + S[:, None] * (np.cos(a)[None] * R)[..., None] + O[:, None] * (np.sin(a)[None] * R * flat)[..., None]
    V = V.reshape(-1, 3)
    T = _grid(n, seg)
    if closed:
        k = np.arange(seg)
        q = (k + 1) % seg
        l = (n - 1) * seg
        return V, np.concatenate([T, np.stack([l + k, l + q, q], -1), np.stack([l + k, q, k], -1)])
    m = len(V)
    V = np.concatenate([V, [P[0], P[-1]]])
    k = np.arange(seg)
    q = (k + 1) % seg
    return V, np.concatenate([T, np.stack([q, k, np.full(seg, m)], -1), np.stack([(n - 1) * seg + k, (n - 1) * seg + q, np.full(seg, m + 1)], -1)])


def ring(R, r, seg=36, sides=10, oval=1.0, flat=1.0):
    a = np.arange(seg) / seg * TAU
    P = np.stack([np.cos(a) * R, np.sin(a) * R * oval, 0 * a], -1)
    return sweep(P, r, sides, flat=flat, up=(0, 0, 1), closed=True)


_BOX = None


def box(size, bevel=0.12):
    """Box with chamfered edges around the origin."""
    global _BOX
    h = np.array(size, float) / 2
    b = min(bevel, float(h.min()) * 0.9)
    if _BOX is None:
        import bmesh
        bm = bmesh.new()
        for sx in (-1, 1):
            for sy in (-1, 1):
                for sz in (-1, 1):
                    for a in range(3):
                        p = np.array([sx, sy, sz], float) * 0.8
                        p[a] = (sx, sy, sz)[a]
                        bm.verts.new(p)
        bmesh.ops.convex_hull(bm, input=list(bm.verts))
        bm.normal_update()
        bmesh.ops.triangulate(bm, faces=list(bm.faces))
        bm.verts.index_update()
        _BOX = (np.array([v.co[:] for v in bm.verts]), np.array([[v.index for v in f.verts] for f in bm.faces]))
        bm.free()
    U, T = _BOX
    full = np.abs(U) > 0.9
    return np.sign(U) * np.where(full, h, h - b), T


def slab(outline, t, bevel=0.15):
    """A flat plate of an outline (x, y), counterclockwise, star shaped seen from its middle, thickness t round z = 0."""
    P = np.asarray(outline, float)
    n = len(P)
    mid = P.mean(0)
    d = P - mid
    inn = mid + d * (1 - bevel / np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1e-6))
    rows = [np.c_[inn, np.full(n, -t / 2)], np.c_[P, np.full(n, -t / 2 + bevel)], np.c_[P, np.full(n, t / 2 - bevel)], np.c_[inn, np.full(n, t / 2)]]
    V = np.concatenate(rows + [[(*mid, -t / 2), (*mid, t / 2)]])
    k = np.arange(n)
    q = (k + 1) % n
    return V, np.concatenate([_grid(4, n), np.stack([q, k, np.full(n, 4 * n)], -1), np.stack([3 * n + k, 3 * n + q, np.full(n, 4 * n + 1)], -1)])


def cog(r, teeth, t, tall=0.16):
    a = np.repeat(np.arange(teeth) / teeth * TAU, 4) + np.tile([-0.30, -0.17, 0.17, 0.30], teeth) * TAU / teeth
    R = np.tile([r * (1 - tall), r, r, r * (1 - tall)], teeth)
    return slab(np.c_[np.cos(a) * R, np.sin(a) * R], t, min(0.12, t * 0.3))


def star(r, points, t, inner=0.42):
    a = np.arange(points * 2) / (points * 2) * TAU
    R = np.where(np.arange(points * 2) % 2 == 0, r, r * inner)
    P = np.c_[np.cos(a) * R, np.sin(a) * R]
    n = len(P)
    V = np.concatenate([np.c_[P, np.zeros(n)], [(0, 0, t), (0, 0, -t * 0.3)]])
    k = np.arange(n)
    q = (k + 1) % n
    return V, np.concatenate([np.stack([k, q, np.full(n, n)], -1), np.stack([q, k, np.full(n, n + 1)], -1)])


def feather(long_, wide, bend=0.25, rows=14, cols=6, thick=0.12, cut=0.0):
    """A quill along +x lying in the xy plane, its tip dropping to -z by bend."""
    t = np.linspace(0, 1, rows)
    w = wide * np.minimum(1, (t * 5 + 0.12)) * np.sqrt(np.maximum(1 - t ** 3.2, 0)) + 0.05
    if cut:
        w = w * (1 - cut * np.maximum(0, np.sin(t * 23)) ** 6)
    u = np.linspace(-1, 1, cols + 1)
    X = t[:, None] * long_ - np.abs(u)[None] * wide * 0.55 * (0.3 + t[:, None])
    Y = w[:, None] * u[None]
    Z = -bend * long_ * t[:, None] ** 2 + thick * 2.2 * np.exp(-(u * 4) ** 2)[None] - 0.28 * wide * u[None] ** 2
    A = np.stack([X, Y, Z], -1)
    B = A - np.array([0, 0, thick])
    s = cols + 1
    n = rows * s
    G = _grid(rows, s, False)
    k = np.arange(rows - 1)
    rim = []
    for e in (0, cols):
        a, b = k * s + e, (k + 1) * s + e
        q = [np.stack([a, b, b + n], -1), np.stack([a, b + n, a + n], -1)]
        rim += [x[:, ::-1] for x in q] if e == 0 else q
    c = np.arange(cols)
    for e, back in ((0, False), ((rows - 1) * s, True)):
        a, b = e + c, e + c + 1
        q = [np.stack([a, b, b + n], -1), np.stack([a, b + n, a + n], -1)]
        rim += [x[:, ::-1] for x in q] if back else q
    return np.concatenate([A.reshape(-1, 3), B.reshape(-1, 3)]), np.concatenate([G[:, ::-1], G + n] + rim)


# ---------------------------------------------------------------- Clay helpers

_BODY = {}


def resample(src, dst):
    """The field of one clay on the grid of another."""
    _, x, y, z = dst.axes()
    out = np.empty(dst.n, F)
    yy, zz = np.meshgrid(y.ravel(), z.ravel(), indexing="ij")
    for i, xx in enumerate(x.ravel()):
        out[i] = src.sample(np.stack([np.full(yy.size, xx, F), yy.ravel(), zz.ravel()], 1)).reshape(yy.shape)
    return out


def body(girth=1.14, broad=1.03, fem=0.2):
    """The neutral trunk that the armour is made for; every class then has its own scale."""
    key = (girth, broad, fem)
    if key not in _BODY:
        _BODY[key] = K.torso(J, girth, broad, fem=fem)
    return _BODY[key]


def worn(lo, hi, h=0.42, grow=2.0, thick=1.2, girth=1.14, soft=True):
    """Clothing over the trunk: the body grown, hollow. Returns (shell, solid)."""
    c = Clay(lo, hi, h)
    c.f[:] = resample(body(girth), c)
    if soft:                                                  # a breast like a barrel, not like a chest of muscles
        c.add(egg((0, -1.6, 128), (15.6 * girth, 11.6 * girth, 21)), 6)
    c.grow(grow)
    solid = c.copy()
    c.shell(thick)
    return c, solid


def limb(a, b, profile, h=0.36, thick=1.0, room=6.0, squash=1.0):
    """A sleeve of revolution from a to b: profile = (share of the way, radius)."""
    a, b = np.asarray(a, float), np.asarray(b, float)
    L = float(np.linalg.norm(b - a))
    M = frame(b - a, a, (0, -1, 0))
    R = max(r for _, r in profile) + room
    lo = np.minimum(a + (b - a) * min(p[0] for p in profile), a + (b - a) * max(p[0] for p in profile)) - R
    hi = np.maximum(a + (b - a) * min(p[0] for p in profile), a + (b - a) * max(p[0] for p in profile)) + R
    c = Clay(lo, hi, h)
    c.add(turned([(r, t * L) for t, r in profile], a, to3(M), squash))
    if thick:
        c.shell(thick)
        c.cut(turned([(r - thick, t * L + (-0.5 if i == 0 else 0.5 if i == len(profile) - 1 else 0)) for i, (t, r) in enumerate(profile)], a, to3(M), squash))
    return c, M, L


def local(M, x, y, z):
    """Coordinates in a frame, for arrays that broadcast."""
    M = np.asarray(M, F)
    X, Y, Z = x - M[0, 3], y - M[1, 3], z - M[2, 3]
    return tuple(X * M[0, i] + Y * M[1, i] + Z * M[2, i] for i in range(3))


def edging(clay, cut, wide=1.4, lift=0.35, start=0.0):
    """A strip of metal along the edge that cut(x, y, z) < 0 has left."""
    new = clay.copy()
    new.f = new.f - F(lift)
    new.both(lambda x, y, z: np.maximum(-cut(x, y, z) - wide - start, cut(x, y, z) + start - lift * 0.6))
    return new


def inlay(clay, pattern, lift=0.3):
    """Raised metal where pattern(x, y, z) < 0."""
    new = clay.copy()
    new.f = np.maximum(new.f - F(lift), -(new.f + F(1.0)))
    new.both(pattern)
    return new


def lines(q, width):
    """Distance to the zero line of q, minus half the width: a pattern for inlay."""
    return np.abs(q) - width


def waves(u, v, long_=6.0, high=1.0, width=0.3):
    """Rolling crests along u."""
    s = u / long_ * TAU
    steep = high * TAU / long_ * np.cos(s + 0.9 * np.sin(s)) * (1 + 0.9 * np.cos(s))
    return np.abs(v - high * np.sin(s + 0.9 * np.sin(s))) / np.sqrt(1 + steep * steep) - width


def rays(u, v, r0, r1, count, width=0.25):
    """Spokes round the origin."""
    r = np.sqrt(u * u + v * v) + 1e-6
    a = np.arctan2(v, u) / TAU * count
    return np.maximum(np.abs((a + 0.5) % 1 - 0.5) * TAU / count * r - width * np.clip(1.4 - r / r1, 0.3, 1.2), np.maximum(r0 - r, r - r1))


def onto(clay, points, lift=0.0):
    q = np.array(points, F).reshape(-1, 3)
    for _ in range(14):
        q = q - clay.slope(q) * np.clip(clay.sample(q) - lift, -2.5, 2.5)[:, None]
    return q


def cast(clay, start, way, lift=0.0, far=60.0):
    """Shoots at a clay and gives the place that is hit and the way out of it."""
    p, d = np.array(start, F).reshape(-1, 3), np.array(unit(way), F)
    gone = np.zeros(len(p), F)
    for _ in range(90):
        step = np.clip(clay.sample(p) - lift, 0.0, 4.0) * 0.8
        p, gone = p + d * step[:, None], gone + step
        if step.max() < 0.02 or gone.max() > far:
            break
    return p, clay.slope(p)


# ---------------------------------------------------------------- A piece

class Gear:
    def __init__(self, name, grade, anchor, basis=None):
        self.name, self.n, self.anchor = name, grade, np.array(anchor, float)
        self.basis = np.eye(3) if basis is None else np.array(basis, float)[:3, :3]    # limbs are exported along their bone, so that a class can widen them
        self.T, self.H = "Trim_" + RARITY[grade], "Heart_" + RARITY[grade]
        self.skins, self.solids, self.count = [], [], 0
        self.rng = np.random.default_rng(zlib.crc32(name.encode()))

    def part(self):
        self.count += 1
        return 0.02 + 0.96 * ((self.count * 0.61803) % 1.0)

    def skin(self, slot, clay, rich=20000, light=2200, wear=1.0, cover=0.0, shade=1.0, bump=None, coarse=None):
        """bump(x, y, z): fine relief, only for the surface. coarse: another clay for the light version, for nets, whose holes no decimation takes away."""
        if bump is not None:
            clay.push(bump)
        self.skins.append(dict(slot=slot, clay=clay, rich=rich, light=light, wear=wear, cover=cover, shade=shade, part=self.part(), coarse=coarse))
        return clay

    def add(self, slot, made, M=None, wear=1.0, cover=0.0, shade=1.0, small=False, part=None, light=None):
        """made: (V, F). light: a plainer (V, F) for the light version; small: not in it at all."""
        def put(shape):
            V, T = shape
            if M is not None:
                m = np.asarray(M, float)
                V = V @ m[:3, :3].T + m[:3, 3]
                if np.linalg.det(m[:3, :3]) < 0:
                    T = T[:, ::-1]
            return V, T
        self.solids.append(dict(slot=slot, full=put(made), light=None if small else put(light) if light is not None else None, small=small, thin=light is None, wear=wear, cover=cover, shade=shade,
                                part=self.part() if part is None else part))

    # ---- fittings that come back again and again
    def rivets(self, clay, points, r=0.5, slot=None, small=True, way=None, high=0.62):
        q = onto(clay, points) if way is None else cast(clay, points, way)[0]
        n = clay.slope(q)
        dome = lathe([(r, -r * 0.4), (r, 0.05), (r * 0.86, high * r * 0.62), (r * 0.5, high * r * 0.95), (0, high * r)], 9)
        for a, b in zip(q, n):
            self.add(slot or self.T, dome, frame(b, a), small=small)

    def rope(self, points, r=0.8, slot="Linen", n=None, closed=False, shade=1.0, cover=0.1, small=False, twist=38.0):
        P = np.asarray(points, float)
        if n:
            P = lane(points, n)
        self.add(slot, sweep(P, r, 15, 3, 0.42, twist / r, closed=closed), light=sweep(P[::2], r * 0.9, 6, closed=closed), shade=shade, cover=cover, small=small, wear=0.6)

    def cord(self, points, r=0.4, slot="Leather", n=None, small=False, flat=1.0, up=(0, 0, 1), closed=False, **kw):
        P = lane(points, n) if n else np.asarray(points, float)
        self.add(slot, sweep(P, r, 12, flat=flat, up=up, closed=closed), light=sweep(P[::2] if len(P) > 7 else P, r, 6, flat=flat, up=up, closed=closed), small=small, **kw)

    def chain(self, points, size=1.0, slot="Steel", small=False):
        """Links along a line, each turned a quarter from the last."""
        P = np.asarray(points, float)
        way = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))])
        n = max(2, int(way[-1] / (size * 1.55)))
        link = ring(size * 0.55, size * 0.18, 14, 7, 1.65)
        plain = ring(size * 0.55, size * 0.2, 7, 4, 1.65)
        for i in range(n):
            t = (i + 0.5) / n * way[-1]
            p = np.array([np.interp(t, way, P[:, k]) for k in range(3)])
            q = np.array([np.interp(min(t + 0.4, way[-1]), way, P[:, k]) - np.interp(max(t - 0.4, 0), way, P[:, k]) for k in range(3)])
            f = frame(q, p)                                  # local z along the line
            m = f @ turn(90 * (i % 2) + 45, "z") @ turn(90, "x")
            self.add(slot, link, m, small=small, light=plain)

    def gem(self, at, out, r=1.4, slot=None, bezel=None, small=False, high=0.7):
        M = frame(out, at)
        prof = [(r, 0), (r * 0.95, r * high * 0.35), (r * 0.72, r * high * 0.75), (r * 0.35, r * high * 0.97), (0, r * high)]
        self.add(slot or self.H, lathe(prof, 20), M, small=small, wear=0, light=lathe([(r, 0), (r * 0.72, r * high * 0.75), (0, r * high)], 8))
        self.add(bezel or self.T, ring(r * 1.1, r * 0.24, 26, 8), M, small=small, light=ring(r * 1.1, r * 0.26, 10, 4))

    def dial(self, at, out, r=4.0, x=None, slot=None, face="Bone", hands=True, ticks=12):
        """A small instrument: rim, pale face, marks, a hand, a glass that glows when the grade is high."""
        M = frame(out, at, x)
        rim = slot or self.T
        self.add(rim, lathe([(r * 0.9, -0.3), (r * 1.08, 0.0), (r * 1.12, r * 0.16), (r * 1.0, r * 0.27), (r * 0.88, r * 0.24), (r * 0.86, r * 0.12)], 36), M,
                 light=lathe([(r * 0.9, -0.3), (r * 1.12, r * 0.1), (r * 1.0, r * 0.26), (r * 0.86, r * 0.12)], 12))
        self.add(face if self.n < 2 else self.H, lathe([(r * 0.88, 0), (r * 0.88, r * 0.14)], 30), M, wear=0.3, light=lathe([(r * 0.88, 0), (r * 0.88, r * 0.14)], 12))
        for i in range(ticks):
            long_ = i % 3 == 0
            self.add("Basalt", box((r * (0.2 if long_ else 0.12), r * 0.05, 0.08), 0.02), M @ turn(360 * i / ticks) @ move(r * 0.72, 0, r * 0.155), small=True, wear=0)
        if hands:
            self.add("Steel", box((r * 0.75, r * 0.07, 0.1), 0.02), M @ turn(48) @ move(r * 0.26, 0, r * 0.19), small=True)
            self.add(rim, lathe([(r * 0.09, 0), (r * 0.09, r * 0.24), (0, r * 0.27)], 10), M, small=True)

    def buckle(self, at, out, x, w=3.0, h=3.4, slot=None):
        M = frame(out, at, x)
        s = slot or self.T
        for sx in (-1, 1):
            self.add(s, box((w * 0.18, h, 0.55), 0.14), M @ move(sx * w * 0.5, 0, 0.2))
            self.add(s, box((w * 1.18, h * 0.17, 0.55), 0.14), M @ move(0, sx * h * 0.45, 0.2))
        self.add(s, box((w * 1.05, 0.34, 0.34), 0.1), M @ move(0, 0, 0.5), small=True)

    def candle(self, at, high=6.0, r=1.4, up=(0, 0, 1), lit=True, flame=1.0):
        """Tallow, a burnt wick, drips, and a flame that is its own light."""
        M = frame(up, at)
        c = Clay((-r * 2.4, -r * 2.4, -1), (r * 2.4, r * 2.4, high + 1.5), max(0.16, r * 0.13))
        c.add(turned([(r * 1.05, 0), (r, high * 0.5), (r * 0.96, high)]))
        c.cut(egg((0, 0, high + 0.25), (r * 0.7, r * 0.7, 0.7)), 0.2)
        rng = self.rng
        for i in range(6):
            a, low = rng.uniform(0, TAU), high * rng.uniform(0.15, 0.75)
            c.add(path([(math.cos(a) * r * 0.86, math.sin(a) * r * 0.86, high + 0.1), (math.cos(a) * r * 1.05, math.sin(a) * r * 1.05, high * 0.9), (math.cos(a) * r * 1.02, math.sin(a) * r * 1.02, low)],
                       [r * 0.16, r * 0.2, r * 0.3]), 0.3)
        c.add(turned([(r * 1.5, -0.2), (r * 1.3, 0.35), (r, 0.7)]), 0.4)
        self.loose("Bone", c, M, 2600, 240, wear=0.2)
        self.add("Basalt", sweep(lane([(0, 0, high), (0.05, 0, high + 0.7), (0.25, 0, high + 1.1)], 5), 0.13, 6), M, small=True)
        if lit:
            f = flame * r
            self.add(self.H if self.n else "Amber", lathe([(0, 0), (f * 0.40, f * 0.35), (f * 0.52, f * 0.8), (f * 0.34, f * 1.6), (f * 0.12, f * 2.4), (0, f * 2.9)], 14), M @ move(0.2, 0, high + 0.55), wear=0,
                     light=lathe([(0, 0), (f * 0.5, f * 0.8), (0, f * 2.9)], 6))

    def loose(self, slot, clay, M, rich=3000, light=300, wear=1.0, cover=0.0, shade=1.0):
        """A clay sculpted round its own origin and then put somewhere: no part in the soft shadows of the others."""
        self.skins.append(dict(slot=slot, clay=clay, rich=rich, light=light, wear=wear, cover=cover, shade=shade, part=self.part(), M=np.asarray(M, float)))

    # ---- making the mesh
    def build(self, rich=True):
        V, T, N, S, W, G, slot, part = [], [], [], [], [], [], [], []
        mats, base = [], 0
        clays = [s["clay"] for s in self.skins if "M" not in s]
        less = 1.0                                                                                # how much of its own share each skin of the light version may keep
        if not rich:
            hard = sum(len((q["light"] or q["full"])[1]) for q in self.solids if not q["small"])
            less = min(1.0, max(0.45, (LIGHT - min(hard, 0.45 * LIGHT)) / max(1, sum(s["light"] for s in self.skins))))

        def put(v, t, n, s, w, g, mat, p):
            nonlocal base
            if mat not in mats:
                mats.append(mat)
            V.append(v), T.append(t + base), N.append(n), S.append(s), W.append(w), G.append(g)
            slot.append(np.full(len(t), mats.index(mat), np.int32))
            part.append(np.full(len(t), p))
            base += len(v)

        def shadow(p, n, own=()):
            out = np.ones(len(p), F)
            for d, k in ((1.2, 0.34), (3.4, 0.34), (8.0, 0.30)):
                near = np.full(len(p), 99.0, F)
                for c in list(own) or clays:
                    near = np.minimum(near, c.sample(p + n * d))
                out *= 1 - k * np.clip((d - near) / d, 0, 1.25)
            return np.clip(out, 0.15, 1)
        for s in self.skins:
            c = s["clay"]
            if not rich and s.get("coarse") is not None:
                c = s["coarse"]
                s.pop("pts", None)
            if "pts" not in s:
                s["pts"], s["quads"] = c.surface()
                if len(s["quads"]) == 0:
                    raise RuntimeError("%s: nothing in a part of %s" % (self.name, s["slot"]))
            v, t = shrink(s["pts"], s["quads"], s["rich"] if rich else int(s["light"] * less))
            n = c.slope(v, c.h * 0.8)
            e = c.h * 2.2
            bend = sum(c.sample(v + d) + c.sample(v - d) for d in np.eye(3, dtype=F) * e) / 6 - c.sample(v)
            bend = np.clip(bend / e * 4, -1, 1)
            ao = shadow(v, n, (c,) if "M" in s else ())
            x, y, z = v[:, 0], v[:, 1], v[:, 2]
            spots = 0.5 + 0.5 * noise(x, y, z, 7, 4)
            w = step01(0.10, 0.62, bend) * (0.45 + 0.65 * spots) * s["wear"] + 0.16 * s["wear"] * step01(0.62, 0.95, spots)
            cave = step01(0.08, 0.6, -bend)
            sh = s["shade"](x, y, z) if callable(s["shade"]) else s["shade"]
            sh = sh * (0.40 + 0.60 * ao ** 1.1) * (1 - 0.30 * cave)
            g = (s["cover"](x, y, z) if callable(s["cover"]) else s["cover"]) + 0.34 * cave * (0.4 + spots) + 0.25 * step01(0.6, 0.2, ao)
            if "M" in s:
                m = s["M"]
                v, n = v @ m[:3, :3].T + m[:3, 3], n @ m[:3, :3].T
            put(v, t, n[t].reshape(-1, 3), sh, w, g, s["slot"], s["part"])
        # Solids together: Blender finds their hard edges.
        if not rich:
            fewer(self.solids, LIGHT - sum(len(t) for t in T))
        for quick in (False, True):
            some = [q for q in self.solids if (rich or not q["small"]) and (not rich and q["light"] is None) == quick]
            if not some:
                continue
            vs, ts, k = [], [], 0
            for q in some:
                v, t = q["full"] if rich or q["light"] is None else q["fewer"]
                vs.append(v)
                ts.append(t + k)
                k += len(v)
            me = bpy.data.meshes.new("solids")
            v, t = np.concatenate(vs), np.concatenate(ts)
            H.fill_mesh(me, v, [t])
            me.set_sharp_from_angle(angle=math.radians(40))
            corner = np.empty(len(t) * 9, F)
            me.corner_normals.foreach_get("vector", corner)
            corner = corner.reshape(-1, 3, 3)
            vn = np.empty(len(v) * 3)
            me.vertices.foreach_get("normal", vn)
            vn = vn.reshape(-1, 3)
            bpy.data.meshes.remove(me)
            curve_ = H.curvature(v, t, vn)
            ao = shadow(v.astype(F), vn.astype(F)) if clays else np.ones(len(v))
            a = b = 0
            for q in some:
                qv, qt = q["full"] if rich or q["light"] is None else q["fewer"]
                i, j = slice(a, a + len(qv)), slice(b, b + len(qt))
                a, b = i.stop, j.stop
                w = step01(0.10, 0.32, curve_[i]) * q["wear"] * 0.85
                put(v[i], t[j] - i.start, corner[j].reshape(-1, 3), (q["shade"][0 if rich else 1] if isinstance(q["shade"], tuple) else q["shade"]) * (0.42 + 0.58 * ao[i]) * (1 - 0.25 * step01(0.06, 0.3, -curve_[i])), w, np.full(len(qv), float(q["cover"])), q["slot"], q["part"])
        V, T, N = np.concatenate(V), np.concatenate(T), np.concatenate(N)
        size, middle = getattr(self, "swell", (1.0, (0, 0, 0)))                                    # a whole piece made larger round a point
        V = (V - np.array(middle)) * size + np.array(middle) - self.anchor
        V, N = V @ self.basis, N @ self.basis
        S, W, G = np.clip(np.concatenate(S), 0.05, 1), np.clip(np.concatenate(W), 0, 1), np.clip(np.concatenate(G), 0, 1)
        W = W * (1 - 0.5 * G)
        slot, part = np.concatenate(slot), np.concatenate(part)
        area = np.linalg.norm(np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]), axis=1)
        good = area > 1e-6
        T, N, slot, part = T[good], N.reshape(-1, 3, 3)[good].reshape(-1, 3), slot[good], part[good]
        name = self.name + ("_HD" if rich else "")
        me = bpy.data.meshes.new(name)
        H.fill_mesh(me, V, [T])
        for m in mats:
            me.materials.append(H.preview(m))
        me.polygons.foreach_set("material_index", slot)
        H.box_uvs(me, V, T, slot, part, mats)
        me.polygons.foreach_set("use_smooth", np.ones(len(T), bool))
        N = N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-6)
        me.normals_split_custom_set(N.tolist())
        c = T.reshape(-1)
        col = np.stack([S[c], (S * (1 - W))[c], (S * (1 - G))[c], np.repeat(part, 3)], -1)
        attr = me.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
        attr.data.foreach_set("color_srgb", col.ravel().astype(F))
        me.color_attributes.active_color_index = 0
        me.color_attributes.render_color_index = 0
        obj = bpy.data.objects.new(name, me)
        bpy.context.scene.collection.objects.link(obj)
        lo, hi = V.min(0), V.max(0)
        self.facts = dict(tris=len(T), slots=mats, low=[round(float(x), 2) for x in lo], high=[round(float(x), 2) for x in hi], size=[round(float(x), 1) for x in hi - lo])
        return obj


LIGHT = 7500                                                                                     # triangles of a light version, all together


def fewer(solids, budget):
    """Gives every solid its shape for the light version ("fewer"); when all are too many, Blender collapses them in one go."""
    if sum(len((q["light"] or q["full"])[1]) for q in solids if not q["small"]) > budget:         # then those without a light shape must give too
        for q in solids:
            if q["light"] is None and not isinstance(q["shade"], tuple):
                q["light"] = q["full"]
    some = [q for q in solids if not q["small"] and q["light"] is not None]
    fixed = sum(len(q["full"][1]) for q in solids if not q["small"] and q["light"] is None)
    for q in some:
        q["fewer"] = q["light"]
    have = sum(len(q["light"][1]) for q in some)
    if not some or have + fixed <= budget:
        return
    vs, ts, who, k = [], [], [], 0
    for i, q in enumerate(some):
        v, t = q["light"]
        vs.append(v), ts.append(np.asarray(t) + k), who.append(np.full(len(t), i, np.int32))
        k += len(v)
    me = bpy.data.meshes.new("many")
    H.fill_mesh(me, np.concatenate(vs), [np.concatenate(ts)])
    me.attributes.new("solid", "INT", "FACE").data.foreach_set("value", np.concatenate(who))
    if any(isinstance(q["shade"], tuple) for q in some):                                          # paint per point goes along
        tone = np.concatenate([q["shade"][1] if isinstance(q["shade"], tuple) else np.full(len(q["light"][0]), 1.0) for q in some])
        me.attributes.new("tone", "FLOAT", "POINT").data.foreach_set("value", tone.astype(np.float32))
    obj = bpy.data.objects.new("many", me)
    bpy.context.scene.collection.objects.link(obj)
    mod = obj.modifiers.new("D", "DECIMATE")
    mod.ratio = max(0.12, (budget - fixed) / have)
    mod.use_collapse_triangulate = True
    H.replace_by_result(obj)
    me = obj.data
    V, T = H.read_mesh(me)
    face = np.empty(len(me.polygons), np.int32)
    me.attributes["solid"].data.foreach_get("value", face)
    first = np.empty(len(me.loop_triangles), np.int32)
    me.loop_triangles.foreach_get("polygon_index", first)
    face = face[first]
    tone = None
    if "tone" in me.attributes:
        tone = np.empty(len(V), np.float32)
        me.attributes["tone"].data.foreach_get("value", tone)
    for i, q in enumerate(some):
        t = T[face == i]
        if len(t) == 0:
            t = np.zeros((1, 3), np.int64)
        used, back = np.unique(t, return_inverse=True)
        q["fewer"] = (V[used], back.reshape(-1, 3))
        if isinstance(q["shade"], tuple):
            q["shade"] = (q["shade"][0], tone[used])
    bpy.data.objects.remove(obj)
    bpy.data.meshes.remove(me)


def shrink(pts, quads, tris):
    """Fewer triangles: Blender's decimate on a mesh of our points."""
    if len(quads) * 2 <= tris * 1.02:
        return pts.astype(F), np.concatenate([quads[:, [0, 1, 2]], quads[:, [0, 2, 3]]]).astype(np.int64)
    me = bpy.data.meshes.new("full")
    H.fill_mesh(me, pts, [quads.astype(np.int32)])
    obj = bpy.data.objects.new("full", me)
    bpy.context.scene.collection.objects.link(obj)
    have = len(quads) * 2
    for goal in ([max(tris * 6, 24000), tris] if have > 90000 and tris < have / 12 else [tris]):
        mod = obj.modifiers.new("D", "DECIMATE")
        mod.ratio = min(1.0, goal / have)
        mod.use_collapse_triangulate = True
        H.replace_by_result(obj)
        have = len(obj.data.polygons)
    V, T = H.read_mesh(obj.data)
    me = obj.data
    bpy.data.objects.remove(obj)
    bpy.data.meshes.remove(me)
    return V.astype(F), T.astype(np.int64)


def export(obj, facts, extra):
    os.makedirs(OUT, exist_ok=True)
    file = os.path.join(OUT, obj.name + ".fbx")
    kc.export_fbx([obj], file)
    facts.update(extra, pivot="Anchor", collision="Off", hulls=0, bytes=os.path.getsize(file))
    return facts


def note(entries):
    """Adds to the manifest. Several runs may finish together, so the file is held while it is written."""
    import time
    lock = os.path.join(OUT, "manifest.lock")
    for _ in range(600):
        try:
            os.close(os.open(lock, os.O_CREAT | os.O_EXCL))
            break
        except OSError:
            time.sleep(0.1)
    try:
        kc.update_manifest(OUT, entries, "manifest_armour.json")
    finally:
        os.remove(lock)
