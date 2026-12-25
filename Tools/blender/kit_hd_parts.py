"""Parts that several regions share, in detail: riveted plate, pipes and their fittings, gauges, wheels, gears, chains, ice.

Everything is added to an Hd piece (kit_hd_core.py). Walls face +X and join at y = -200 and 200.
"""
import math

import numpy as np

import kit_hd_core as hc
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar
from kit_hd_core import TAU, cracks, d_box, facets, fbm, mix, pn, sm, terraces


def still_of(U, reach=26.0):
    return sm(0, reach, 200 - np.abs(U))


# ---------------------------------------------------------------- Plate

class Plates:
    """Sheets of metal on a plane, each with its own height, dents and a row of rivets round its rim."""

    def __init__(self, seed=1):
        self.rows, self.seed = [], seed

    def band(self, v0, v1, joints, half=200.0, **kw):
        us = [-half, *joints, half]
        for a, b in zip(us, us[1:]):
            self.rows.append(dict(a=a, b=b, c=v0, d=v1, **kw))
        return self

    def read(self, U, V, r=2.1, pitch=15.0, inset=6.0, rough=1.0, lap=1.1, still=1.0, dent=1.0, floor=False):
        """h, shade, part, rivet (0..1), inside, number."""
        rng = np.random.default_rng(self.seed)
        H, shade, part = np.full(U.shape, -3.0), np.full(U.shape, 0.55), np.zeros(U.shape)
        nail, deep, who = np.zeros(U.shape), np.full(U.shape, -1.0), np.full(U.shape, -1)
        P = np.stack([U, V], -1)
        buckle = 1.6 * fbm(P, 80, self.seed + 1, 3) * dent + 0.9 * np.minimum(pn(P, 24, self.seed + 2) + 0.35, 0) * 3 * dent
        scale = 0.55 * terraces(fbm(P, 26, self.seed + 3, 4) * 3.2, 0.10) * sm(-0.1, 0.3, pn(P, 60, self.seed + 4)) + 0.22 * fbm(P, 5, self.seed + 5, 2)
        for i, q in enumerate(self.rows):
            up, tone, lean = rng.uniform(-0.5, 0.5) * lap * 2, rng.uniform(0.84, 1.0), rng.uniform(-1, 1, 2) * 0.006
            a, b, c, d = q["a"], q["b"], q["c"], q["d"]
            hit = (U >= a) & (U <= b) & (V >= c) & (V <= d)
            if not hit.any():
                continue
            u, v = U[hit], V[hit]
            s = still[hit] if isinstance(still, np.ndarray) else still
            nib = np.clip(fbm(np.stack([u, v], -1), 15, self.seed + 6, 2) - 0.16, 0, 1) * 6 * rough * s
            du, dv = np.minimum(u - a, b - u) - nib, np.minimum(v - c, d - v) - nib
            t = np.minimum(du, dv)
            nu, nv = max(1, round((b - a - 2 * inset) / pitch)), max(1, round((d - c - 2 * inset) / pitch))
            pu, pv = (b - a - 2 * inset) / nu, (d - c - 2 * inset) / nv
            along_u = np.abs(((u - a - inset) / pu + 0.5) % 1 - 0.5) * pu
            along_v = np.abs(((v - c - inset) / pv + 0.5) % 1 - 0.5) * pv
            far = np.minimum(np.hypot(along_u, dv + nib - inset), np.hypot(along_v, du + nib - inset))
            lost = pn(np.stack([u, v], -1), 40, self.seed + 9) > 0.42
            dome = np.sqrt(np.clip(1 - (far / r) ** 2, 0, 1)) * (r <= inset) * (1 - 0.0 * lost)
            dome = np.where(lost & (s > 0.9 if isinstance(s, np.ndarray) else True), -0.5 * dome, dome)
            if q.get("bare"):
                dome = dome * 0
            press = 0.0
            if q.get("press"):                                # a panel pressed into the sheet
                m = q["press"]
                press = -1.8 * sm(-1.6, 1.6, -d_box(u, v, (b - a) / 2 - m, (d - c) / 2 - m, 5, (a + b) / 2, (c + d) / 2)) * 1.0
            bevel = -1.4 * (1 - sm(0, 1.8, t))
            z = q.get("h", 0.0) + up * s + ((u - (a + b) / 2) * lean[0] + (v - (c + d) / 2) * lean[1]) * s + (buckle[hit] * (0.35 if floor else 1) + scale[hit] * rough) * s * sm(0, 14, t) + bevel + press + dome * r * (0.45 if floor else 0.72)
            z = np.where(t < 0, -3.0, z)
            H[hit], shade[hit], nail[hit], deep[hit], who[hit] = z, tone * (1 - 0.4 * (1 - sm(0, 1.6, t))) * (1 - 0.10 * sm(r * 2.2, r, far) * (dome <= 0)), dome > 0.05, t, i
            part[hit] = 0.04 + 0.92 * ((i * 0.618 + self.seed * 0.37) % 1)
        return dict(h=H, shade=shade, part=part, nail=nail > 0.5, inside=deep, who=who)


def rot_holes(P, seed, share=0.0):
    """Where rust has eaten through: 0..1, ragged."""
    return sm(0.30 - share, 0.40 - share, fbm(P, 60, seed, 4))


# ---------------------------------------------------------------- Pipes

def pipe(h, pts, r, mat="Rust", n=None, rough=0.035, seg=28, smooth=True, cover=0.0, seed=1.0):
    """A pipe through the points with even bends. Returns its line."""
    if smooth:
        P = np.array([tuple(p) for p in pts], float)
        out = [P[0]]
        for a, b, c in zip(P, P[1:], P[2:]):                  # an arc at every corner
            l1, l2 = np.linalg.norm(a - b), np.linalg.norm(c - b)
            q = min(r * 2.3, l1 * 0.49, l2 * 0.49)
            s, e = b + (a - b) / l1 * q, b + (c - b) / l2 * q
            out += [(1 - t) ** 2 * s + 2 * t * (1 - t) * b + t * t * e for t in np.linspace(0, 1, 11)]
        out.append(P[-1])
        line = [np.array(out[0])]
        for a, b in zip(out, out[1:]):                        # long stretches get points as well, for dents
            k = max(1, int(np.linalg.norm(np.array(b) - a) / 5))
            line += [a + (np.array(b) - a) * i / k for i in range(1, k + 1)]
        line = np.array(line)
    else:
        line = np.array([tuple(p) for p in pts], float)
    h.tube(line, r, seg, mat, rough, 11, seed=seed, cover=cover)
    return line


def flange(h, at, way, r, mat="Rust", bolts=8, bolt="Steel", thick=1.0):
    m = aim(way, at)
    g = r * 1.42
    h.k.lathe([(r * 0.98, -r * 0.62 * thick), (g - 0.8, -r * 0.60 * thick), (g, -r * 0.60 * thick + 0.7), (g, -0.5), (g - 0.5, -0.12), (g - 0.5, 0.12), (g, 0.5), (g, r * 0.60 * thick - 0.7), (g - 0.8, r * 0.60 * thick), (r * 0.98, r * 0.62 * thick)], 44, M=m, mat=mat, ang=40)
    for i in range(bolts):
        p = polar(r * 1.2, 360 / bolts * i + 11)
        for s in (-1, 1):
            h.k.tube(max(0.9, r * 0.135), 1.5, M=m @ T(p[0], p[1], s * r * 0.62 * thick + (0 if s > 0 else -1.5)), seg=6, c=0.35, mat=bolt)


def bracket(h, at, r, mat="Steel", deep=16.0):
    """A strap round a pipe that runs along Y, bolted to the wall behind."""
    x, y, z = at
    pts = [(x - deep, y, z + r + 1)] + [(x + math.sin(a) * (r + 1.1), y, z + math.cos(a) * (r + 1.1)) for a in np.linspace(0, math.pi, 22)] + [(x - deep, y, z - r - 1)]
    h.k.sweep(pts, 1.0, section=[(-0.8, -3.2), (0.8, -3.2), (0.8, 3.2), (-0.8, 3.2)], up=(0, 1, 0), mat=mat, ang=35)
    for s in (-1, 1):
        h.k.tube(1.7, 2.0, M=T(x - 0.4 * r, y, z + s * (r + 1.6)) @ RX(0 if s > 0 else 180), seg=6, c=0.4, mat=mat)


def gauge(h, M, r, mat="Brass", needle=40, face="Shell"):
    k = h.k
    k.lathe([(r * 0.86, -r * 0.3), (r, -r * 0.26), (r * 1.03, r * 0.08), (r, r * 0.22), (r * 0.94, r * 0.28), (r * 0.86, r * 0.24), (r * 0.84, r * 0.08)], 56, M=M, mat=mat, ang=40)
    k.lathe([(r * 0.86, r * 0.06), (r * 0.5, r * 0.07), (0, r * 0.075)], 44, M=M, mat=face, sh=0.95, ang=60)
    k.ticks(r * 0.70, 31, (r * 0.13, r * 0.03, 0.24), r * 0.09, a0=-40, a1=220, long_every=5, M=M, mat="Cinder", sh=0.4)
    k.box((r * 0.72, r * 0.055, 0.35), M=M @ T(0, 0, r * 0.13) @ RZ(needle) @ T(r * 0.24, 0, 0), c=0.1, mat="Rust", sh=0.6)
    k.lathe([(r * 0.10, r * 0.05), (r * 0.10, r * 0.16), (0, r * 0.19)], 16, M=M, mat=mat)
    for i in range(8):
        k.tube(r * 0.05, r * 0.06, M=M @ RZ(45 * i + 20) @ T(r * 0.93, 0, r * 0.26), seg=6, c=0.1, mat=mat)


def wheel(h, M, r, t, mat="Rust", spokes=5, hub="Steel"):
    """A hand wheel, its rim worn into finger grips."""
    n = 150
    ring = [polar(r + 0.10 * t * math.cos(TAU * i / n * 20), 360 / n * i) for i in range(n + 1)]
    h.k.sweep(ring, t, 14, M=M, mat=mat, wear=0.5)
    for i in range(spokes):
        h.k.sweep(curve([(t, 0, -t * 0.5), (r * 0.45, r * 0.06, -t * 1.0), (r * 0.98, 0, 0)], 14), [t * 0.75, t * 0.55, t * 0.7], 10, M=M @ RZ(360 / spokes * i), mat=mat)
    h.k.lathe([(t * 1.9, -t * 1.6), (t * 1.9, t * 0.3), (t * 1.4, t * 0.8), (t * 0.7, t * 0.9), (t * 0.7, t * 1.5), (0, t * 1.6)], 28, M=M, mat=hub, ang=40)


def gear(h, M, r, teeth, t, mat="Brass", spokes=6, hub="Steel"):
    """A cast wheel with real teeth, a heavy rim, curved spokes and a keyed hub."""
    k = h.k
    deep = TAU * r / teeth * 0.62
    pts = []
    for i in range(teeth):
        for q, rho in ((-0.31, r - deep), (-0.20, r - deep * 0.1), (-0.13, r), (0.13, r), (0.20, r - deep * 0.1), (0.31, r - deep)):
            a = 360 / teeth * (i + q)
            pts.append(polar(rho, a)[:2])
    # An outline with a hole: a band from the inner rim to the teeth, both faces and both edges.
    n = len(pts)
    inner = r * 0.72
    V, F = [], []
    for z in (-t / 2, t / 2):
        V += [(p[0], p[1], z) for p in pts]
        V += [(*[c * inner / math.hypot(*p) for c in p], z) for p in pts]
        V += [(*[c * (inner + 1.4) / math.hypot(*p) for c in p], z * 1.18) for p in pts]
        V += [(*[c * (r - deep - 1.2) / math.hypot(*p) for c in p], z * 1.18) for p in pts]
    q = 4 * n
    for i in range(n):
        j = (i + 1) % n
        for o, turn in ((0, True), (q, False)):
            for a, b in ((0, 3 * n), (3 * n, 2 * n), (2 * n, n)):
                f = (o + a + i, o + a + j, o + b + j, o + b + i)
                F.append(f[::-1] if turn else f)
        F.append((i, j, q + j, q + i))
        F.append((n + j, n + i, q + n + i, q + n + j))
    h.add(np.array(V), np.array(F), mat, None, 1.0, M=M)
    for i in range(spokes):
        h.k.sweep(curve([(r * 0.12, 0, 0), (r * 0.42, r * 0.07, 0), (r * 0.74, 0, 0)], 12), [t * 0.42, t * 0.30, t * 0.42], 10, flat=1.0, M=M @ RZ(360 / spokes * i), mat=mat)
    k.lathe([(r * 0.10, -t * 0.8), (r * 0.21, -t * 0.8), (r * 0.22, -t * 0.6), (r * 0.22, t * 0.6), (r * 0.21, t * 0.8), (r * 0.13, t * 0.85), (r * 0.12, t * 1.1), (0, t * 1.15)], 40, M=M, mat=hub, ang=40)


def chain(h, pts, r, mat="Steel"):
    """Links along a line, every second one turned."""
    line = np.array([tuple(p) for p in pts], float)
    seg = np.linalg.norm(np.diff(line, axis=0), axis=1)
    s = np.concatenate([[0], np.cumsum(seg)])
    step = r * 5.2
    link = [(math.cos(a) * r * 1.5, 0, math.sin(a) * r * 1.5 + (r * 1.9 if math.sin(a) > 0 else -r * 1.9)) for a in np.linspace(0, TAU, 25)]
    for i, d in enumerate(np.arange(step / 2, s[-1], step)):
        at = np.array([np.interp(d, s, line[:, c]) for c in range(3)])
        nx = np.array([np.interp(min(s[-1], d + 1), s, line[:, c]) for c in range(3)])
        way = nx - at if np.linalg.norm(nx - at) > 1e-6 else line[-1] - line[-2]
        h.k.sweep(link, r * 0.62, 10, M=aim(way, at) @ RZ(90 * (i % 2)), mat=mat)


# ---------------------------------------------------------------- Ice and crystal

def icicle(h, at, length, r, mat="Ice", seed=1.0, seg=12, lean=0.0):
    n = max(8, int(length / 3.2))
    t = np.linspace(0, 1, n)
    sway = 0.9 * np.stack([pn(np.stack([t * length, t * 0 + seed, t * 0], -1), 16, seed), pn(np.stack([t * length, t * 0 + seed, t * 0], -1), 16, seed + 3), 0 * t], -1)
    path = np.array(at, float) + np.stack([0 * t, lean * t, -length * t], -1) + sway * r * 0.5
    rings = 1 + 0.09 * np.sin(t * length / 2.6) * (1 - t)
    h.tube(path, list(np.maximum(0.25, r * (1 - t) ** 0.72 * rings)), seg, mat, 0.05, 6, seed=seed, shade=1.0, drop=length < 14)


def fringe(h, rng, x, y0, y1, z, longest, count, r=3.4, mat="Ice", depth=2.5):
    """A row of icicles, long in the middle of groups, with a thick lip of ice above them."""
    for i in range(count):
        y = lerp(y0, y1, (i + rng.uniform(0.2, 0.8)) / count)
        q = (0.25 + 0.75 * rng.random() ** 1.5) * (0.55 + 0.45 * math.sin(math.pi * (i + 0.5) / count))
        icicle(h, (x + rng.uniform(-depth, depth), y, z + 2), longest * q, r * (0.55 + 0.6 * q), mat, rng.uniform(0, 90))


def shard(h, at, way, length, r, mat="Crystal", seed=0, sides=6, shade=1.0):
    """One crystal: a prism with a slanted, faceted end, thinner at its foot."""
    rng = np.random.default_rng(int(seed * 7) + 3)
    a = np.sort((np.arange(sides) + rng.uniform(-0.24, 0.24, sides)) / sides * TAU)
    rad = r * rng.uniform(0.82, 1.1, sides)
    V, zs = [], []
    tip = np.array([rng.uniform(-0.28, 0.28) * r, rng.uniform(-0.28, 0.28) * r, length])
    for z, s in ((0, 0.78), (length * 0.10, 0.92), (length * 0.66, 1.0)):
        for i in range(sides):
            V.append((math.cos(a[i]) * rad[i] * s, math.sin(a[i]) * rad[i] * s, z + (rng.uniform(-0.09, 0.09) * length if z > length * 0.5 else 0)))
    m = len(V)
    # Narrow flats along every edge, so that light catches them.
    P, F = [], []
    b = 0.10
    rings = [np.array(V[i * sides:(i + 1) * sides]) for i in range(3)]
    for ring in rings + [np.array([tip + (p - np.array([0, 0, p[2]])) * 0.07 for p in rings[-1]])]:
        for i in range(sides):
            p, n1, n0 = ring[i], ring[(i + 1) % sides], ring[i - 1]
            P += [p + (n0 - p) * b, p + (n1 - p) * b]
    w = sides * 2
    for q in range(3):
        for i in range(w):
            j = (i + 1) % w
            F.append((q * w + i, q * w + j, (q + 1) * w + j, (q + 1) * w + i))
    P.append(tip + np.array([0, 0, r * 0.02]))
    F3 = [(3 * w + i, 3 * w + (i + 1) % w, len(P) - 1) for i in range(w)]
    tri = [(f[0], f[1], f[2]) for f in F] + [(f[0], f[2], f[3]) for f in F] + F3
    h.add(np.array(P), np.array(tri), mat, None, np.linspace(0.62, 1.0, len(P)) * shade, 0, 0.9, length < 7, M=aim(way, at))


def burst(h, rng, at, way, count, length, r, mat="Crystal", spread=0.7):
    way = np.array(way, float) / np.linalg.norm(way)
    for i in range(count):
        d = way + rng.uniform(-1, 1, 3) * spread * (0.25 + 0.75 * i / count)
        q = 1.0 if i == 0 else rng.uniform(0.35, 0.85)
        off = rng.uniform(-1, 1, 3) * r * 1.5 * (i > 0)
        shard(h, np.array(at) + off - d * r * 0.8, d, length * q, r * (0.5 + 0.5 * q), mat, rng.uniform(0, 999), 6 if i % 3 else 5)


def clip_box(lo, hi):
    lo, hi = np.array(lo, float), np.array(hi, float)
    return lambda P: np.clip(P, lo, hi)


def beam(h, z0, z1, x0, x1, mat=None, seed=1, res=2.4, rough=0.6, bolts=None, r=2.0, joints=()):
    """A bar along the whole wall, worn along its edges, that runs on into the next tile."""
    ys = [-200, *joints, 200]
    for i, (a, b) in enumerate(zip(ys, ys[1:])):
        rim = (("-y",) if i == 0 else ()) + (("+y",) if i == len(ys) - 2 else ())
        h.stone((x0, a + (0.5 if i else 0), z0), (x1, b - (0.5 if i < len(ys) - 2 else 0), z1), res, r=r, rough=rough, bites=0.6, corners=0.5, split=0.4, rim=rim, seed=seed + i, mat=mat, crack=0.0, skip=("-x",) if x0 <= -19 else ())
    if bolts:
        for y in np.arange(-200 + bolts / 2, 200, bolts):
            h.k.rivet((x1, y, (z0 + z1) / 2), (1, 0, 0), 2.4, mat="Steel", seg=14)


def coping(h, seed, mat, strap, z=316.6, joints=(-134, -66, 0, 66, 134), straps=(-100, 100), ice=None):
    """The upper side of a metal wall, which the camera of the game sees most: lapped sheets, flanges, straps, rivets, dents."""
    a, b, c = h.slot(mat), h.slot(strap), h.slot(ice) if ice else 0
    js = np.array(joints, float)

    def fn(X, Y):
        P = np.stack([X, Y], -1)
        still = still_of(Y)
        k = (Y[..., None] > js).sum(-1)
        own = hc.nhash(k, 0 * k, 0 * k, seed) * (np.abs(Y) < np.abs(js).max())
        gap = np.abs(Y[..., None] - js).min(-1)
        flange = sm(13.2, 14.0, np.abs(X))
        H = z + 0.7 * own + (1.0 * pn(P, 40, seed + 1) + 0.8 * fbm(P, 15, seed + 2)) * still * (1 - flange) - 1.0 * sm(1.3, 0.2, gap)
        H = H - 0.8 * sm(-0.1, 0.35, pn(P, 52, seed + 5)) * (1 - flange) * still + 1.5 * flange
        cut = np.clip(fbm(P, 24, seed + 3, 3) - 0.24, 0, 1) * 16 * still * sm(10, 16, np.abs(X))
        near = np.abs(Y[..., None] - np.array(straps, float)).min(-1)
        on = near < 8.5
        H = np.where(on, z + 1.9 + 0.3 * pn(P, 9, seed + 4), H - cut)
        v = (Y + 200) % 16 - 8
        dome = np.maximum(np.sqrt(np.clip(1 - (v ** 2 + (np.abs(X) - 16.8) ** 2) / 4.2, 0, 1)) * ~on, np.sqrt(np.clip(1 - ((near - 4.6) ** 2 + ((X + 20) % 8 - 4) ** 2) / 2.9, 0, 1)) * on)
        H = H + 1.25 * dome
        slots = np.where(on | (dome > 0.05), b, a)
        shade = 0.70 + 0.30 * sm(0, 2.4, gap) * (1 - 0.3 * sm(3, 0, np.abs(np.abs(X) - 13)))
        if ice:
            f = fbm(P, 34, seed + 8, 4) * still
            wet = f > 0.10
            H = np.where(wet, np.maximum(H, z + 1.2 + 1.8 * sm(0.10, 0.2, f) + 0.5 * pn(P, 10, seed + 9)), H)
            slots, shade = np.where(wet, c, slots), np.where(wet, 0.9, shade)
        return dict(h=np.minimum(H, 319.9), mat=slots, part=np.where(on, 0.0, 0.05 + 0.9 * own * (own > 0)), shade=shade)
    h.field("z", -20, 20, -200, 200, 1.05, fn, mat, skirt=z - 5)


def capital(h, mat, points=8, deep=0.55, power=2.0, ring=37.0, studs=8, turn=0.0, middle=None):
    """What the camera sees of a pillar from above: a ring of metal let into the top slab, a star in it, studs between. The slab ends at z = 318.2."""
    k = h.k
    k.lathe([(ring - 4.2, 317), (ring, 317), (ring, 319.2), (ring - 0.8, 319.9), (ring - 3.4, 319.9), (ring - 4.2, 319.2)], 120, closed=True, mat=mat, ang=30)
    k.lathe([(ring - 7.0, 317), (ring - 5.8, 317), (ring - 5.8, 319.2), (ring - 7.0, 319.2)], 120, closed=True, mat=mat, ang=30)
    r = ring - 9.5
    star_ = lambda t, q: (1 - deep) + deep * abs(math.cos(points * (t - math.radians(turn)) / 2)) ** power
    k.lathe([(r, 317), (r, 318.9), (r * 0.94, 319.4), (r * 0.40, 319.9), (r * 0.30, 319.2), (0, 319.2)], 24 * points, mat=mat, ang=35, lobe=star_)
    k.lathe([(6.4, 317), (6.4, 319.6), (4.8, 319.95), (0, 319.95)], 40, mat=middle or mat, ang=40)
    for i in range(studs):
        p = polar(ring - 13, 360 / studs * (i + 0.5) + turn)
        k.lathe([(2.4, 317), (2.4, 318.8), (1.5, 319.8), (0, 319.9)], 16, (p[0], p[1], 0), mat=mat)
