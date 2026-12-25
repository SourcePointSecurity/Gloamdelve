"""GLOAMDELVE, detailed Bellglass Town: parts that several pieces share. Workshop: kit_hd_core.py (unchanged).

Walls face +X. What every wall of the town shares: a strip of dressed stone 9 cm wide at both ends (y beyond 191), the same for all,
so that houses of any kind may stand side by side. Between the strips each house has its own front and its own roof.
"""
import math

import numpy as np

import kit_hd_core as hc
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar  # noqa: F401
from kit_hd_core import (TAU, Stones, cells, cracks, d_arch, d_box, d_disc, d_line, facets, fbm, mix, pn, ridge, sm, stone_relief, terraces)  # noqa: F401
from mathutils import Matrix, Vector  # noqa: F401

FACE = 6.0
END = 191.0


def move(h, dx=0.0, dy=0.0, dz=0.0):
    """Shifts everything drawn so far."""
    d = np.array([dx, dy, dz])
    h.V = [V + d for V in h.V]
    h.k.v = [p + Vector((dx, dy, dz)) for p in h.k.v]


def join(h, inner, M=None):
    """Adds what was drawn on another Hd (fields only), turned by M."""
    first = 0
    for V, F, sh, m, p in zip(inner.V, inner.F, inner.shade, inner.M, inner.part):
        h.add(V, F - first, m, p, sh, M=M)
        first += len(V)


def nrm(v):
    v = np.array(v, float)
    return v / max(1e-9, np.linalg.norm(v))


# ---------------------------------------------------------------- Cloth, tin and leaves: any grid of points with a thickness

def shell(h, P, thick=1.0, mat="Linen", stripe=None, shade=1.0, cover=0.0, wear=0.5, part=None, drop=False, close=False, N=None):
    """P: (nu+1, nv+1, 3) points. stripe: slot name for each of the nu strips along u. close: the last row in u meets the first."""
    P = np.asarray(P, float)
    if close:
        P = np.concatenate([P, P[:1]], 0)
    a, b = P.shape[:2]
    du, dv = np.gradient(P, axis=0), np.gradient(P, axis=1)
    if close:
        du[0] = du[-1] = (P[1] - P[-2]) / 2
    if N is None:
        N = np.cross(du, dv)
        N /= np.maximum(np.linalg.norm(N, axis=2, keepdims=True), 1e-9)
    if stripe is not None and len(set(stripe)) > 1:           # every stripe its own strip, so that the light version keeps straight borders
        full = np.broadcast_to(np.asarray(shade, float), (a, b))
        thickness = np.broadcast_to(np.asarray(thick, float), (a, b))
        if part is None:
            part = 0.02 + 0.96 * h.rng.random()
        i0 = 0
        for i in range(1, a):
            if i == a - 1 or stripe[i] != stripe[i0]:
                shell(h, P[i0:i + 1], thickness[i0:i + 1], stripe[i0], None, full[i0:i + 1], cover, wear, part, drop, False, N[i0:i + 1])
                i0 = i
        return
    t = np.broadcast_to(np.asarray(thick, float), (a, b))[..., None] / 2
    V = np.concatenate([(P + N * t).reshape(-1, 3), (P - N * t).reshape(-1, 3)])
    n = a * b
    i, j = np.meshgrid(np.arange(a - 1), np.arange(b - 1), indexing="ij")
    q = np.stack([i * b + j, (i + 1) * b + j, (i + 1) * b + j + 1, i * b + j + 1], -1).reshape(-1, 4)
    k = np.arange(a - 1)
    m = np.arange(b - 1)
    parts = [q, q[:, ::-1] + n, np.stack([k * b, k * b + n, (k + 1) * b + n, (k + 1) * b], -1), np.stack([(k + 1) * b + b - 1, (k + 1) * b + b - 1 + n, k * b + b - 1 + n, k * b + b - 1], -1)]
    strips = [np.repeat(k, b - 1), np.repeat(k, b - 1), k, k]
    if not close:
        parts += [np.stack([m + 1, m + 1 + n, m + n, m], -1), np.stack([m + (a - 1) * b, m + (a - 1) * b + n, m + 1 + (a - 1) * b + n, m + 1 + (a - 1) * b], -1)]
        strips += [np.zeros(b - 1, int), np.full(b - 1, a - 2)]
    F = np.concatenate(parts)
    sh = np.tile(np.broadcast_to(np.asarray(shade, float), (a, b)).reshape(-1), 2)
    slots = mat if stripe is None else np.array([h.slot(s) for s in stripe])[np.concatenate(strips)]
    h.add(V, F, slots, part, sh, cover, wear, drop)


def grid(nu, nv):
    return np.meshgrid(np.linspace(0, 1, nu + 1), np.linspace(0, 1, nv + 1), indexing="ij")


def awning(h, y0, y1, top, out, bands=14, mats=("Linen", "Cloth"), seed=1.0, drop=10.0, per=6, frame=True):
    """Striped cloth from top = (x, z) to out = (x, z), sagging between its ribs, with a scalloped hem."""
    u, v = grid(bands * per, 26)
    y = mix(y0, y1, u)
    q = np.clip(v / 0.80, 0, 1)
    rib = np.abs(np.sin(u * bands * math.pi / 2))
    P2 = np.stack([y / 1.0, q * 60, 0 * y], -1)
    sag = -(1.6 + 1.6 * rib) * np.sin(q * math.pi) + 0.9 * fbm(P2, 24, seed) * np.sin(q * math.pi * 0.95)
    x, z = mix(top[0], out[0], q), mix(top[1], out[1], q) + sag
    f = np.clip((v - 0.80) / 0.20, 0, 1)
    scal = np.abs(np.sin(u * bands * math.pi)) ** 0.6
    z = z - f * (drop * (0.45 + 0.55 * scal))
    x = x - f * f * 1.2 + f * 0.5 * np.sin(u * bands * math.pi * 2 + seed)
    stripe = [mats[(i // per) % len(mats)] for i in range(bands * per)]
    shell(h, np.stack([x, y, z], -1), 0.7, stripe=stripe, shade=0.97 - 0.12 * (v > 0.8), wear=0.25, part=0.0)
    if frame:
        h.k.sweep([(out[0] - 1.6, y0, out[1] - 1.4), (out[0] - 1.6, y1, out[1] - 1.4)], 1.0, 10, mat="Steel", sh=0.8)


def washing(h, y0, y1, z, long, x=0.0, mat="Linen", kind="sheet", seed=1.0, blow=3.0, band=None):
    """One piece of washing on a line. kind: sheet, shirt, sock, trousers."""
    w = y1 - y0
    nu, nv = max(14, int(w / 1.5)), max(14, int(long / 1.7))
    u, v = grid(nu, nv)
    y, drop = (u - 0.5) * w, v * long
    if kind == "trousers":
        y = y * (1 - 0.10 * v)
    fold = np.sin(u * w * 0.23 + seed * 5 + 2.2 * np.sin(v * 2.2 + seed) + 2.4 * pn(np.stack([y, drop * 0.4, 0 * y + seed * 5], -1), 22, seed))
    wind = blow * (v ** 1.4) * (0.55 + 0.45 * np.sin(u * 4 + seed * 2)) + 0.75 * fold * (0.35 + v) + 1.2 * fbm(np.stack([y, drop, 0 * y + seed * 9], -1), 14, seed)
    top = -1.8 * np.abs(np.sin(u * math.pi * max(1, round(w / 26)))) * np.exp(-v * 9)       # hangs from its pegs
    P = np.stack([x + wind, y0 + w / 2 + y, z - drop + top], -1)
    if kind == "shirt":                                       # body plus two sleeves that hang
        body = np.abs(u - 0.5) < 0.30
        P[..., 1] = y0 + w / 2 + y * np.where(v < 0.16, 1.0, 0.62)
        P[..., 0] = P[..., 0] + 0.5 * np.sin(v * 9)
        for s in (-1, 1):
            su, sv = grid(12, 24)
            a = su * TAU
            q = np.stack([x + np.sin(a) * 3.2 + blow * 0.8 * sv, y0 + w / 2 + s * (w * 0.36 + 6 * sv + np.cos(a) * w * 0.085 * (1 - 0.2 * sv)), z - 1 - sv * long * 0.72], -1)
            shell(h, q[:-1], 0.6, mat, shade=0.95, wear=0.2, close=True)
        del body
    if kind == "trousers":
        P[..., 0] += 1.2 * np.sin(u * TAU)
        cut = np.abs(u - 0.5) < 0.035
        P[..., 2] = np.where(cut & (v > 0.35), z - long * 0.35 + top, P[..., 2])
    stripe = None
    if band:
        stripe = [mat if (i * 9 // nu) % 2 else band for i in range(nu)]
    shell(h, P, 0.7, mat, stripe, 0.93 + 0.07 * fold * 0.5, wear=0.2)
    for i in range(max(2, round(w / 26)) + 1):                # pegs
        yy = lerp(y0 + 1.5, y1 - 1.5, i / max(2, round(w / 26)))
        h.k.box((1.6, 1.4, 5.2), (x, yy, z + 0.4), c=0.3, mat="Wood", sh=0.95)


def slack(a, b, sag, n=40):
    t = np.linspace(0, 1, n)[:, None]
    P = np.array(a, float) * (1 - t) + np.array(b, float) * t
    P[:, 2] -= sag * 4 * t[:, 0] * (1 - t[:, 0])
    return P


# ---------------------------------------------------------------- Tin flowers, leaves

LEAF = None


def leaf_shape(nu=2, nv=6, curl=0.5, fold=0.35, wide=0.42, point=1.6):
    """A stamped leaf, 1 long along +Z, its face to +X, with a pressed rib."""
    u, v = grid(nu * 2, nv)
    s = (u - 0.5) * 2
    w = wide * np.sin(np.pi * np.clip(v, 0, 1) ** 0.8) ** (1 / point) * (1 - 0.15 * v)
    x = curl * v * v * 0.6 - fold * np.abs(s) * w + 0.05 * np.exp(-(s * 4) ** 2)
    P = np.stack([x, s * w, v], -1)
    inner = type("Box", (), {})()
    out = []

    def add(V, F, *a, **k):
        out.append((V, F))
    inner.add = add
    shell(inner, P, 0.035, "x")
    V, F = out[0]
    return V, np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])


def leaves(h, frames, mat="Kelp", shade=(0.72, 1.0), drop=True, cover=0.0, **kw):
    V, F = leaf_shape(**kw)
    h.scatter(V, F, frames, mat, shade, cover, drop, wear=1.0)


def leaf_frame(at, out, size, spin=0.0, up=(0, 0, 1)):
    """out: the way the leaf points."""
    z = Vector(nrm(out))
    x = Vector(up) - z * Vector(up).dot(z)
    x = x.normalized() if x.length > 1e-3 else z.orthogonal().normalized()
    y = z.cross(x)
    m = Matrix((x, y, z)).transposed().to_4x4()
    return T(*at) @ m @ RZ(spin) @ SC(size)


def tulip(h, at, tall, mat="Cloth", r=4.0, leaf=2, lean=None, seg=18, green="Kelp"):
    """Stem, six petals pressed in one cup, a rivet, leaves with a rib."""
    g = h.rng
    lean = (g.uniform(-0.16, 0.16), g.uniform(-0.16, 0.16)) if lean is None else lean
    x, y, z = at
    path = curve([(x, y, z - 1), (x + lean[0] * tall * 0.3, y + lean[1] * tall * 0.3, z + tall * 0.5), (x + lean[0] * tall, y + lean[1] * tall, z + tall)], 6)
    h.k.sweep(path, max(0.4, r * 0.13), 6, mat=green, sh=0.9)
    way = Vector(path[-1]) - Vector(path[-2])
    turn = g.uniform(0, 60)
    h.k.lathe([(0, -0.05 * r), (r * 0.62, r * 0.22), (r * 0.98, r * 0.85), (r * 0.94, r * 1.45), (r * 0.70, r * 1.95), (r * 0.34, r * 2.25), (r * 0.12, r * 2.05), (0, r * 1.95)], seg, M=aim(way, path[-1]) @ RZ(turn), mat=mat, ang=60,
              lobe=lambda a, t: 1 + (0.05 + 0.13 * (0.45 < t < 0.8)) * math.cos(6 * a) if t < 0.86 else 1, sh=g.uniform(0.85, 1.0))
    frames = []
    for i in range(leaf):
        a = math.radians(g.uniform(0, 360))
        frames.append(leaf_frame((x, y, z), (math.cos(a) * 0.62, math.sin(a) * 0.62, 1), tall * g.uniform(0.6, 0.85)))
    if frames:
        leaves(h, frames, green, wide=0.16, curl=0.45, fold=0.5, nu=1, nv=5)


FLOWERS = ("Cloth", "Shell", "Amber", "Linen", "Cloth", "Brass")


def flower_box(h, x, y, z, w, deep=9, tall=8, seed=0, mat="Wood", kinds=FLOWERS, flowers=None):
    h.stone((x - deep / 2, y - w / 2, z), (x + deep / 2, y + w / 2, z + tall), 1.5, r=1.0, rough=0.35, bites=0.6, corners=0.4, split=0.2, skip=(), seed=seed + 1, mat=mat, crack=0.0)
    h.k.box((deep + 1.6, w + 1.6, 1.6), (x, y, z + tall - 1.4), c=0.4, mat="Brass", sh=0.9)
    h.k.box((deep - 1.4, w - 1.4, 1), (x, y, z + tall - 0.2), c=0.2, mat="Silt", sh=0.7)
    n = flowers or max(3, int(w / 7))
    for i in range(n):
        tulip(h, (x + h.rng.uniform(-deep * 0.25, deep * 0.25), y - w / 2 + 3 + (w - 6) * (i + 0.5) / n, z + tall), h.rng.uniform(8, 15), kinds[(i * 5 + seed) % len(kinds)], h.rng.uniform(2.7, 3.4), 2)


# ---------------------------------------------------------------- Wood, metal

def plank(h, lo, hi, mat="Wood", seed=None, res=1.9, r=0.9, rough=0.35, bites=0.35, M=None, shade=1.0, cover=0.0, skip=(), rim=(), grain=0.5, drop=False, part=None, turn=0.0, bend=None):
    """A worked bar or board with its grain raised by the weather."""
    size = np.array(hi, float) - np.array(lo, float)
    a = int(size.argmax())
    seed = h.parts * 0.77 + 2 if seed is None else seed

    def carve(X, N):
        s = np.array([3.0, 3.0, 3.0])
        s[a] = 60.0
        return grain * (0.55 * fbm(X + seed * 13, s, seed, 2) - 0.8 * np.clip(pn(X + seed * 31, s * 0.7, seed + 4) - 0.35, 0, 1))
    return h.stone(lo, hi, res, r=r, rough=rough, bites=bites, corners=0.25, split=0.15, skip=skip, rim=rim, seed=seed, mat=mat, carve=carve, crack=0.0, M=M, shade=shade, cover=cover, drop=drop, part=part, turn=turn, bend=bend)


def scroll_iron(h, M, r, mat="Steel", t=0.9, turns=1.35, tail=None):
    """A curl of wrought iron in the plane XZ of M."""
    n = 44
    pts = []
    for i in range(n):
        q = i / (n - 1)
        a = TAU * turns * (1 - q)
        rho = r * (0.18 + 0.82 * q)
        pts.append((math.cos(a) * rho, 0, math.sin(a) * rho))
    pts += [tuple(p) for p in (tail or [])]
    h.k.sweep(pts, [t * 0.8, t, t], 8, M=M, mat=mat)
    h.k.ball(t * 3.0, M=M @ T(*pts[0]), seg=12, rows=8, mat=mat)


def clock_face(h, M, r, hour=5.2, rim="Brass", face="Shell", lit=False, marks=12, deep=0.14):
    """A dial facing +Z of M: rim, face, hour marks, two hands. No digits."""
    k = h.k
    k.lathe([(r * 1.0, -r * deep), (r * 1.13, -r * deep), (r * 1.15, r * deep * 0.6), (r * 1.08, r * deep), (r * 1.0, r * deep * 0.8), (r * 0.985, 0)], 64, M=M, mat=rim, ang=40)
    k.lathe([(r * 1.0, -r * deep * 0.8), (r * 1.0, 0.0), (r * 0.6, r * 0.02), (0, r * 0.03)], 48, M=M, mat="Amber" if lit else face, sh=0.8 if lit else 0.97, ang=60)
    for i in range(marks):
        big = i % 3 == 0
        k.box((r * (0.2 if big else 0.12), r * (0.075 if big else 0.045), r * 0.05), M=M @ RZ(360 / marks * i) @ T(r * 0.82, 0, r * 0.04), c=r * 0.012, mat="Slate" if not lit else "Ink", sh=0.6)
    for a, long, w in ((90 - hour * 30, 0.52, 0.10), (90 - (hour % 1) * 360, 0.78, 0.065)):
        k.plate([(-r * 0.16, -r * w * 0.5), (r * long * 0.72, -r * w), (r * long, 0), (r * long * 0.72, r * w), (-r * 0.16, r * w * 0.5)], r * 0.04, M=M @ T(0, 0, r * 0.10) @ RZ(a), c=r * 0.01, mat="Slate" if not lit else "Ink", sh=0.5)
    k.ball((r * 0.16, r * 0.16, r * 0.14), M=M @ T(0, 0, r * 0.12), seg=14, rows=8, mat=rim)


def bell(h, M, r, mat="Brass", yoke=True, seg=48):
    """A bell hanging from the origin of M, opening down."""
    prof = [(0, 0), (r * 0.30, -r * 0.03), (r * 0.46, -r * 0.16), (r * 0.54, -r * 0.45), (r * 0.60, -r * 0.90), (r * 0.72, -r * 1.25), (r * 0.94, -r * 1.52), (r * 1.0, -r * 1.62), (r * 0.98, -r * 1.68), (r * 0.88, -r * 1.64),
            (r * 0.66, -r * 1.3), (r * 0.52, -r * 0.9), (r * 0.44, -r * 0.3), (0, -r * 0.2)]
    h.k.lathe(prof[::-1], seg, M=M, mat=mat, ang=50)
    for z, t, q in ((-0.30, 0.03, 0.53), (-0.95, 0.03, 0.635), (-1.02, 0.02, 0.66), (-1.44, 0.03, 0.89)):
        h.k.torus(r * q, r * t, M=M @ T(0, 0, r * z), seg=seg, sides=8, mat=mat, sh=0.95)
    h.k.tube(r * 0.05, r * 1.15, M=M @ T(0, 0, -r * 1.55), seg=8, mat="Steel")
    h.k.ball(r * 0.36, M=M @ T(0, 0, -r * 1.62), seg=16, rows=10, mat="Steel")
    if yoke:
        h.k.torus(r * 0.16, r * 0.05, M=M @ T(0, 0, r * 0.14) @ RX(90), seg=18, sides=8, mat=mat)


def lantern(h, at, r=10.0, glow="Amber", frame="Brass", ribs=6):
    """A bell-shaped glass house, its light, a cap and a knob. at: middle of the flame."""
    x, y, z = at
    k = h.k
    k.lathe([(0, -r * 1.6), (r * 0.5, -r * 1.58), (r * 0.86, -r * 1.35), (r * 1.18, -r * 0.7), (r * 1.42, r * 0.35), (r * 1.46, r * 1.1), (0, r * 1.12)], 40, (x, y, z), mat=glow, ang=80, sh=lambda p: 0.62 + 0.38 * math.exp(-((p.z - z + r * 0.3) / r) ** 2))
    k.lathe([(r * 1.36, r * 1.06), (r * 1.62, r * 1.08), (r * 1.64, r * 1.26), (r * 1.5, r * 1.42), (r * 1.18, r * 1.95), (r * 0.6, r * 2.35), (r * 0.42, r * 2.5), (r * 0.46, r * 2.62), (r * 0.2, r * 2.7), (0, r * 2.72)], 40, (x, y, z), mat=frame, ang=36,
            lobe=lambda a, t: 1 + 0.025 * math.cos(12 * a) * (0.2 < t < 0.6))
    for i in range(ribs):
        c = Vector(at)
        k.sweep(curve([c + Vector(polar(q * r, 360 / ribs * i, zz * r)) for q, zz in ((1.52, 1.1), (1.48, 0.35), (1.24, -0.7), (0.92, -1.37), (0.55, -1.62))], 14), r * 0.07, 8, mat=frame)
    k.lathe([(r * 0.62, -r * 1.5), (r * 0.66, -r * 1.62), (r * 0.45, -r * 1.8), (r * 0.22, -r * 1.95), (r * 0.24, -r * 2.1), (0, -r * 2.25)], 28, (x, y, z), mat=frame, ang=50)
    k.torus(r * 1.27, r * 0.06, (x, y, z - r * 0.5), seg=40, sides=6, mat=frame)


# ---------------------------------------------------------------- House fronts

def ends_h(W):
    """The strip that every wall of the town ends with: height for each z. The same everywhere."""
    q = W % 52.0
    joint = sm(1.8, 0.4, np.minimum(q, 52.0 - q))
    return 13.0 - 2.6 * joint + 2.6 * sm(48, 46, W), 1 - 0.4 * joint


def smooth_out(d, r):
    return sm(0, r, d)


def facade(h, seed, mode="plaster", openings=(), fallen=(), beams=(), res=1.3, top=262.0, foot=True, tone=1.0, base=FACE, course=26.0, string=True, change=None, lath="Wood", stains=1.0, back=-15.0):
    """The front as one skin. openings: dict(y, z, w, h, round, deep, trim) with y the middle and z the foot.
    fallen: (y, z, radius) where the plaster came off. beams: ((y, z), (y, z), half width) of timber."""
    h.sill = "Slate"
    h.k.box((abs(-20 - back), 400, 300), ((back - 20) / 2, 0, 150), c=0, sh=0.35, part=0.0)
    stones = Stones(seed)
    z = 52.0
    row = 0
    while z < top - 8:
        stones.random_course(z, min(z + course, top) if top - z > course * 1.5 else top, 44, 78, False, first=(26, 60))
        z += course
        row += 1
    base_st = Stones(seed + 40).random_course(0, 25, 46, 84, False, first=(30, 60)).random_course(25, 49, 40, 70, False, first=(24, 50))

    def fn(U, W):
        P = np.stack([U, W], -1)
        inner = sm(0, 5, END - np.abs(U))
        still = sm(0, 22, END - np.abs(U))
        shade, part, mat, wear = np.full(U.shape, tone), np.zeros(U.shape), np.zeros(U.shape, int), np.ones(U.shape)
        shell_ = h.slot("Shell")
        mat[:] = shell_
        # --- the wall itself
        if mode == "stone":
            who, ins, own, mu, mv, rim = stones.read(U, W, 0.6, 1.5, seed)
            r, j = stone_relief(U, W, ins, own, seed, r=2.6, joint=3.0, proud=1.1, rough=0.75, chip=0.7, still=still, mu=mu, mv=mv, crack=0.3)
            H = base + r
            part, shade = 0.05 + 0.9 * own[..., 0], shade * (1 - 0.40 * j)
        else:
            trowel = 0.32 * facets(P, 24, seed + 3, 0.07) + 0.8 * fbm(P, 80, seed + 4, 2) + 0.16 * fbm(P, 5.5, seed + 5, 2)
            H = base + trowel * still - 1.1 * cracks(P, 96, seed + 6, 1.1, 0.35) * still
            hole = np.full(U.shape, 9.0)
            for y, zz, r in fallen:
                hole = np.minimum(hole, (np.hypot((U - y) / 1.15, W - zz) - r) / 10 + 1.5 * fbm(P, 34, seed + 8, 3) + 0.4 * facets(P, 11, seed + 9, 0.3))
            if fallen:
                pitch = 7.2
                q = (W + 1.2 * pn(P, 90, seed + 11)) % pitch
                gap = np.minimum(q, pitch - q)
                n = np.floor((W + 1.2 * pn(P, 90, seed + 11)) / pitch).astype(int)
                bar = base - 3.4 + 1.1 * (hc.nhash(n, n * 0, n * 0, 3) - 0.5) + 0.35 * fbm(P * np.array([0.1, 1.0]), 2.2, seed + 12, 2) - 3.4 * sm(1.5, 0.5, gap)
                H = np.where(hole < 0, bar, H - 0.5 * sm(0.5, 0, hole))
                mat = np.where(hole < 0, h.slot(lath), mat)
                part = np.where(hole < 0, 0.05 + 0.9 * hc.nhash(n, n * 0, n * 0, 5), part)
                shade = np.where(hole < 0, 0.9 - 0.4 * sm(1.6, 0.6, gap), shade)
        # --- timber on top
        for i, (a, b, w) in enumerate(beams):
            d = d_line(U, W, a, b) - w - 0.5 * fbm(P, 20, seed + 20 + i, 2) * still
            along = nrm((b[0] - a[0], b[1] - a[1]))
            g = np.stack([U * along[0] + W * along[1], (-U * along[1] + W * along[0]) * 14, 0 * U + i * 77], -1)
            z_ = base + 3.6 + 0.8 * fbm(g, 42, seed + i, 3) - 1.5 * np.clip(pn(g, 36, seed + 30 + i) - 0.4, 0, 1) - 2.6 * sm(-2.0, 0.0, d)
            on = d < 0
            H, part, shade = np.where(on, z_, H), np.where(on, 0.05 + 0.9 * ((i * 0.618) % 1), part), np.where(on, 0.96, shade)
            mat = np.where(on, h.slot("Wood"), mat)
        # --- dirt that ran down from sills and eaves
        run = sm(-0.15, 0.4, pn(np.stack([U, W * 0.06], -1), 9, seed + 50))
        shade = shade * (1 - stains * 0.22 * run * sm(190, 262, W) - stains * 0.20 * sm(80, 46, W) * sm(-0.3, 0.3, pn(P, 40, seed + 51)))
        # --- a moulded course under the roof
        if string:
            v = W - (top - 17)
            m = np.maximum(ridge(v - 1.5, 5.0, 4.4), ridge(v - 9.5, 3.2, 6.8))
            H = np.where((v > -3.5) & (W < top), np.maximum(H, base + 1.0 + m), H)
            tooth = (np.abs((U + 200) % 14 - 7) < 4.0) & (v > -11) & (v < -4)
            H = np.where(tooth, np.maximum(H, base + 4.2 + 0.5 * pn(P, 9, seed)), H)
            on = (v > -3.5) & (W < top)
            mat, part = np.where(on | tooth, shell_, mat), np.where(on, 0.0, part)
        # --- openings, with a moulded frame round each
        for i, o in enumerate(openings):
            u, w = U - o["y"], o["w"] / 2
            rnd = o.get("round", True)
            d = d_arch(u, W, w, o["z"] + o["h"] - w) if rnd else d_box(u, W, w, o["h"] / 2, 1.5, 0, o["z"] + o["h"] / 2)
            if rnd:
                d = np.maximum(d, o["z"] - W)
            t = o.get("trim", 6.0)
            if t:
                frame = base + 3.2 * sm(t, t - 1.4, d) + ridge(d - t * 0.45, t * 0.34, 1.6) + 0.25 * fbm(P, 9, seed + 60 + i)
                rim = (d < t) & (W > o["z"] - 1)
                H = np.where(rim, frame, H)
                name = o.get("tm")
                mat = np.where(rim, h.slot(name) if name else shell_, mat)
                part, shade = np.where(rim, 0.05 + 0.2 * i, part), np.where(rim, 1.0, shade)
            inside = d < 0
            deep = o.get("deep", -8.0)
            H = np.where(inside, mix(deep, np.minimum(H, base + 2), sm(-1.6, 0.0, d)), H)
            shade = np.where(inside, 0.55, shade)
        # --- foot of dressed stone
        if foot:
            who, ins, own, mu, mv, rim = base_st.read(U, W, 0.8, 1.6, seed + 7)
            r, j = stone_relief(U, W, ins, own, seed + 9, r=3.4, joint=4.0, proud=1.3, rough=0.95, chip=1.0, still=still, mu=mu, mv=mv)
            Fh = 14.2 + r - np.maximum(0, W - 45.5) * 1.6
            low = (Fh > H) & (W < 51)
            for o in openings:
                if o["z"] < 40:
                    low &= np.abs(U - o["y"]) > o["w"] / 2 + 2
            H, part = np.where(low, Fh, H), np.where(low, 0.05 + 0.9 * own[..., 0], part)
            shade, mat = np.where(low, 1 - 0.45 * j, shade), np.where(low, h.slot("Slate"), mat)
        if change:
            out = dict(h=H, part=part, shade=shade, mat=mat)
            change(U, W, P, out)
            H, part, shade, mat = out["h"], out["part"], out["shade"], out["mat"]
        # --- the shared strips
        e, es = ends_h(W)
        out = np.abs(U) > END
        H = np.where(out, e, mix(np.minimum(H, e), H, inner))
        H = np.where(np.abs(np.abs(U) - END) < 1.0, np.minimum(H, e - 2.2), H)
        part, shade, mat = np.where(out, 0.0, part), np.where(out, es * 0.96, shade), np.where(out, h.slot("Slate"), mat)
        return dict(h=H, part=part, shade=np.clip(shade, 0.05, 1), mat=mat, wear=wear)
    return h.field("x", -200, 200, 0, top, res, fn, "Shell", skirt=-15.0)


def party(h, z0=258.0):
    """The gable stones at both ends that stand above the roof. The same for every wall."""
    for s in (-1, 1):
        lo, hi = (min(s * 191, s * 200), max(s * 191, s * 200))
        side = "-y" if s < 0 else "+y"
        h.stone((-20, lo, z0), (15.0, hi, 309), 1.8, r=1.6, rough=0.5, bites=0.0, corners=0.0, split=0.4, skip=("-z",), rim=(side,), seed=7, mat="Slate", crack=0.0, part=0.0)
        lo, hi = (min(s * 188.6, s * 200), max(s * 188.6, s * 200))
        h.stone((-20, lo, 309), (17.5, hi, 319.4), 1.5, r=2.6, rough=0.5, bites=0.0, corners=0.0, split=0.4, skip=(), rim=(side,), seed=8, mat="Slate", crack=0.0, part=0.0)


def slate_shape(rng, tail="round", nu=6, nv=4, warp=0.03):
    """One slate, 1 wide (Y), 1 long (its top at x = 0, tail at +X), lying flat, a little warped, its tail cut."""
    u, v = grid(nu, nv)
    s = (u - 0.5) * 2
    if tail == "round":
        end = 1 - 0.30 * np.abs(s) ** 2.6
    elif tail == "point":
        end = 1 - 0.34 * np.abs(s)
    else:
        end = 1 - 0.05 * np.array([rng.random() for _ in range(nu + 1)])[:, None]
    chip = 0.0
    if rng.random() < 0.4:
        c = rng.choice((-1, 1))
        chip = 0.22 * np.clip(1 - np.abs(s - c) / rng.uniform(0.3, 0.8), 0, 1)
    x = v * (end - chip * v)
    z = warp * (np.sin(s * 2 + rng.random() * 6) * v + rng.uniform(-1, 1) * v * v)
    got = []
    fake = type("Box", (), {"add": lambda self, V, F, *a, **k: got.append((V, F))})()
    shell(fake, np.stack([x, s * 0.5, z], -1), 0.09, "x")
    V, F = got[0]
    return V, np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])


def slates(h, y0, y1, low, high, rows, wide, mat="Slate", seed=1, tail="flat", lost=0.02, slip=0.05, over=1.5, thick=1.9, cover=0.15, M=None, taper=None):
    """Slates in rows from the eaves low = (x, z) to the ridge high = (x, z), between y0 and y1. taper(t) -> (y0, y1) at height t."""
    g = np.random.default_rng(seed)
    dx, dz = high[0] - low[0], high[1] - low[1]
    L = math.hypot(dx, dz)
    down = math.degrees(math.atan2(-dz, -dx if dx < 0 else dx))
    tilt = math.atan2(dz, abs(dx))
    step = L / rows
    kinds = [[] for _ in range(6)]
    import random
    pr = random.Random(seed)
    shapes = [slate_shape(pr, tail) for _ in kinds]
    for j in range(rows + 1):
        t = j / rows
        a, b = taper(min(1, t)) if taper else (y0, y1)
        n = max(1, round((b - a) / wide))
        w = (b - a) / n
        for i in range(n + (j % 2)):
            c0, c1 = a + w * (i - 0.5 * (j % 2)), a + w * (i + 1 - 0.5 * (j % 2))
            c0, c1 = max(a, c0), min(b, c1)
            if c1 - c0 < w * 0.2 or (g.random() < lost and 0 < j < rows):
                continue
            size = step * over * (1.0 if j < rows else 0.75)
            fall = step * g.uniform(0.2, 0.7) if g.random() < slip and j > 0 else 0
            sx = 1 if dx < 0 else -1                          # tails point outwards and down
            # the head of the slate lies one length up the slope from its tail
            px, pz = low[0] + dx * t, low[1] + dz * t
            ux, uz = dx / L, dz / L
            hx, hz = px + ux * (size - fall), pz + uz * (size - fall)
            m = T(hx, (c0 + c1) / 2, hz) @ (RY(math.degrees(tilt) - 3.2) if sx > 0 else RZ(180) @ RY(math.degrees(tilt) - 3.2)) @ RX(g.uniform(-1.6, 1.6)) @ RZ(g.uniform(-1.5, 1.5) + (g.uniform(-9, 9) if fall else 0)) @ SC(size, (c1 - c0) - 0.7, thick * 11)
            kinds[g.integers(len(kinds))].append(m if M is None else M @ m)
    for (V, F), frames in zip(shapes, kinds):
        h.scatter(V, F, frames, mat, (0.74, 1.0), cover, False)


def gutter(h, x, z, y0=-190.5, y1=190.5, r=4.2, mat="Brass", pipe=None):
    """An open half pipe on brackets, bent a little; pipe = y where water goes down."""
    n = 60
    a = np.linspace(-math.pi * 0.98, 0.02, 15)
    ys = np.linspace(y0, y1, n + 1)
    u, v = np.meshgrid(ys, a, indexing="ij")
    dent = 0.5 * pn(np.stack([u, v * 4, 0 * u], -1), 30, 3)
    P = np.stack([x + np.cos(v) * (r + dent), u, z + np.sin(v) * r + 0.5 * np.sin(u * 0.02)], -1)
    shell(h, P, 0.7, mat, shade=0.85, wear=0.9, part=0.0)
    h.k.sweep([(x + r, y0, z + 0.3), (x + r, y1, z + 0.3)], 0.75, 8, mat=mat)
    for y in np.arange(y0 + 14, y1, 38):
        h.k.sweep([(x + math.cos(t) * (r + 0.9), y, z + math.sin(t) * (r + 0.9)) for t in np.linspace(-math.pi, 0, 14)], 0.7, 6, mat="Steel", sh=0.9)
    if pipe is not None:
        h.k.lathe([(1.9, -9), (2.1, -4), (r * 0.9, 0), (r * 0.95, 1.4)], 20, (x - 1, pipe, z - r - 1), mat=mat)
        line = curve([(x - 1, pipe, z - r - 8), (x - 1, pipe, z - r - 16), (13, pipe, z - r - 30), (13, pipe, 160), (13, pipe, 70), (13, pipe, 58), (17, pipe, 50)], 50)
        h.tube(np.array([tuple(p) for p in line]), 2.6, 16, mat, 0.05, 9, wear=0.9)
        for zz in (92, 150, 208):
            h.k.torus(3.1, 0.8, (13, pipe, zz), seg=20, sides=8, mat="Steel")
            h.k.box((7, 2, 2), (9.5, pipe, zz), c=0.4, mat="Steel")


def ridge_tiles(h, x, z, n=9, y0=-188.6, y1=188.6, r=6.4, mat="Slate"):
    """Half-round caps on the ridge, each over the next."""
    w = (y1 - y0) / n
    for i in range(n):
        a = np.linspace(-0.15, math.pi + 0.15, 17)
        u, v = np.meshgrid(np.linspace(0, 1, 9), a, indexing="ij")
        q = r * (1.0 + 0.09 * (u > 0.86) + 0.05 * u) + 0.35 * pn(np.stack([u * w, v * 6, 0 * u + i * 7], -1), 9, i)
        P = np.stack([x + np.cos(v) * q, y0 + w * (i + u * 1.05), z + np.sin(v) * q], -1)
        P[..., 1] = np.minimum(P[..., 1], y1)
        shell(h, P, 1.3, mat, shade=0.85 + 0.15 * h.rng.random(), cover=0.25)


def roof_slates(h, seed, mat="Slate", tail="flat", wide=17.0, rows=4, pipe=None, gut="Brass", ridge_mat=None, low=(15.5, 266.0), high=(-13.0, 306.0), lost=0.02):
    """Steep small roof between the party stones, seen from above by the game's camera."""
    V = np.array([(low[0] - 1.5, -191, low[1] - 5), (high[0], -191, high[1] - 1), (-20, -191, high[1] - 2), (-20, -191, 256), (low[0] - 1.5, -191, 256)], float)
    W = V + np.array([0, 382, 0])
    n = len(V)
    F = [(i, i + n, (i + 1) % n + n) for i in range(n)] + [(i, (i + 1) % n + n, (i + 1) % n) for i in range(n)]
    h.add(np.concatenate([V, W]), np.array(F), "Wood", 0.0, 0.4, wear=0.0)
    plank(h, (low[0] - 3, -190.8, low[1] - 10), (low[0] + 0.6, 190.8, low[1] - 1), "Wood", seed, shade=0.85)
    slates(h, -190, 190, (low[0] + 2.2, low[1] - 1.0), high, rows, wide, mat, seed, tail, lost=lost, slip=0.045)
    ridge_tiles(h, high[0] - 0.8, high[1] + 4.5, 10, mat=ridge_mat or mat)
    gutter(h, low[0] + 0.2, low[1] - 1.2, pipe=pipe, r=3.9, mat=gut)
    party(h)


def roof_seams(h, seed, mat="Steel", pipe=None):
    """Sheet metal with standing seams, dented by whatever fell from the glass, and a round hatch."""
    low, high = (17.5, 265.0), (-15.0, 300.0)

    def fn(U, V):
        t = (U - high[0]) / (low[0] - high[0])
        z = mix(high[1], low[1], t) + 5.5 * np.sin(np.clip(t, 0, 1) * math.pi) ** 0.8
        q = (V + 190) % 38.0
        seam = np.minimum(q, 38 - q)
        P = np.stack([U, V], -1)
        z = z + 3.2 * sm(1.6, 0.6, seam) - 1.3 * np.clip(pn(P, 21, seed) - 0.05, 0, 1) * sm(1, 6, seam) + 0.3 * fbm(P, 9, seed + 1)
        n = np.floor((V + 190) / 38.0).astype(int)
        return dict(h=z, part=0.05 + 0.9 * hc.nhash(n, n * 0, n * 0, seed), shade=0.95 - 0.25 * sm(2.6, 1.4, seam) * (seam > 1.2))
    h.field("z", -20, 18, -191, 191, 1.2, fn, mat, skirt=256.0)
    h.k.sweep([(-15.5, -190, 303), (-15.5, 190, 303)], 3.0, 14, mat=mat)
    gutter(h, 15.6, 263.5, pipe=pipe, r=3.8, mat="Brass")
    m = T(1, 60, 288) @ RY(42)
    h.k.lathe([(15, -6), (15, 3), (13.4, 5), (12, 5), (11.4, 3)], 48, M=m, mat="Brass", ang=40)
    h.k.lathe([(11.6, 1.5), (7, 3.4), (0, 4.2)], 40, M=m, mat="Amber", ang=80, sh=0.8)
    for a in (0, 90):
        h.k.box((23, 1.3, 1.3), M=m @ RZ(a + 20) @ T(0, 0, 4.4), c=0.3, mat="Brass")
    party(h)


def roof_parapet(h, seed, pots=5):
    """A flat roof behind a low parapet with cut openings; pots of tin stand along it."""
    h.k.box((36, 382, 6), (-2, 0, 270), c=0, mat="Slate", sh=0.6, part=0.0)

    def tiles(U, V):
        P = np.stack([U, V], -1)
        n = np.floor((V + 191) / 27.3).astype(int)
        q = (V + 191) % 27.3
        gap = np.minimum(q, 27.3 - q)
        return dict(h=274.5 + 0.8 * (hc.nhash(n, n * 0, n * 0, seed) - 0.5) - 1.4 * sm(1.4, 0.2, gap) + 0.4 * fbm(P, 12, seed), part=0.05 + 0.9 * hc.nhash(n, n * 0, n * 0, seed + 2), shade=0.85 - 0.3 * sm(1.4, 0.2, gap))
    h.field("z", -20, 8, -191, 191, 1.6, tiles, "Slate")

    def cut(U, W):
        P = np.stack([U, W], -1)
        q = (U + 191) % 31.83 - 15.9
        d = np.maximum(d_disc(q, W, 9.5, 0, 285), -100)
        petal = np.min(np.stack([d_disc(q, W, 5.2, math.cos(a) * 5.0, 285 + math.sin(a) * 5.0) for a in (0.785, 2.356, 3.927, 5.498)]), 0)
        H = 12.5 + 0.7 * fbm(P, 20, seed + 4) + ridge(petal - 2.0, 1.6, 1.3) - 6.5 * sm(0.6, -0.8, petal) - 0.6 * cracks(P, 60, seed + 5, 1.5, 0.4)
        e = 191 - np.abs(U)
        return dict(h=mix(8, H, sm(0, 2, e)), part=0.3, shade=np.where(petal < 0, 0.55, 1.0) + 0 * d)
    h.field("x", -191, 191, 262, 300, 1.2, cut, "Shell", skirt=6.0)
    h.k.box((6, 382, 37), (6.5, 0, 281), c=0, mat="Shell", sh=0.8, part=0.0)
    js = [-191, -96, 0, 96, 191]
    for i, (a, b) in enumerate(zip(js, js[1:])):
        h.stone((1, a + 0.5, 298), (17.5, b - 0.5, 305), 1.5, r=2.4, rough=0.7, bites=1.4, corners=0.8, skip=(), seed=seed + i, mat="Shell", crack=0.2)
    for i in range(pots):
        y = -150 + 300 * i / max(1, pots - 1) + h.rng.uniform(-8, 8)
        kind = (i + seed) % 3
        if kind == 2:
            for q in range(26):                               # a clipped ball of leaves
                pass
            leaf_ball(h, (-4, y, 303), 12.0, 60, 7.0)
            h.k.lathe([(6, 274), (8.5, 288), (9.4, 289), (9.4, 292), (0, 292)], 28, (-5, y, 0), mat="Brass", ang=40)
        else:
            h.k.lathe([(6, 274), (6.6, 275), (8.6, 291), (10, 292), (10, 295), (8.6, 295.4), (8.2, 293), (0, 293)], 28, (-6, y, 0), mat="Leather" if kind else "Shell", ang=40)
            for q in range(6):
                a = q * 1.05
                tulip(h, (-6 + math.cos(a) * 4.8, y + math.sin(a) * 4.8, 293), h.rng.uniform(9, 15), FLOWERS[(q + i) % 6], 3.2, 1)
    gutter(h, 15.3, 262.5, r=3.4)
    party(h)


def leaf_ball(h, at, r, count, size, mat="Kelp", squash=1.0, frames=None, core=True, drop=False, seed=0):
    """Clipped crown: overlapping stamped leaves on a ball."""
    g = h.rng
    if core:
        h.k.ball((r * 1.55, r * 1.55, r * 1.55 * squash), at, 20, 12, mat=mat, sh=0.35, wear=0.0)
    out = []
    for i in range(count):
        up = 1 - 2 * (i + 0.5) / count
        q = math.sqrt(1 - up * up)
        a = 2.39996 * i + seed
        d = np.array([math.cos(a) * q, math.sin(a) * q, up])
        p = np.array(at) + d * np.array([1, 1, squash]) * r * 0.72
        way = d + np.array([0, 0, 0.45 - 0.5 * (up < -0.3)]) + np.array([g.uniform(-0.35, 0.35) for _ in range(3)])
        out.append(leaf_frame(p, way, size * g.uniform(0.8, 1.2), g.uniform(-30, 30), up=tuple(d)))
    if frames is not None:
        frames += out
    else:
        leaves(h, out, mat, drop=drop)


# ---------------------------------------------------------------- Windows and doors

def glazing(h, y, z, w, hh, lit=True, nx=2, nz=4, x=-4.5, curtain=0.0, seed=1.0, shade=1.0, dark="Glass", figure=None, bars="Wood", rnd=True, bar=1.5):
    """Panes that each lean a little, a curtain if wanted, bars in front. Lies inside an opening of facade()."""
    a, g_, c = h.slot("Amber"), h.slot(dark), h.slot("Linen")

    def fn(U, W):
        u, v = (U - y) / w + 0.5, (W - z) / hh
        i, j = np.clip(np.floor(u * nx), 0, nx - 1).astype(int), np.clip(np.floor(v * nz), 0, nz - 1).astype(int)
        r1, r2, r3 = (hc.nhash(i, j, i * 0, seed + q) for q in (1, 2, 3))
        P = np.stack([U, W], -1)
        H = x + (r1 - 0.5) * 1.0 + (U - y - w * ((i + 0.5) / nx - 0.5)) * (r2 - 0.5) * 0.07 + (W - z - hh * (j + 0.5) / nz) * (r3 - 0.5) * 0.05 + 0.18 * pn(P, 7, seed)
        glow = 0.50 + 0.50 * np.exp(-(((u - 0.45) / 0.5) ** 2 + ((v - 0.35) / 0.42) ** 2))
        S = (glow if lit else 0.35 + 0.25 * v) * shade * (0.88 + 0.12 * r1)
        M = np.full(U.shape, a if lit else g_)
        part = 0.05 + 0.9 * r2
        if figure is not None:
            S = np.where(figure(U - y, W - z), 0.10, S)
        if curtain:
            edge = curtain * (0.34 + 0.24 * np.cos(v * math.pi) ** 2) * (1 - 0.55 * np.exp(-((v - 0.42) / 0.13) ** 2) * 1.0)
            side = np.minimum(u, 1 - u)
            on = side < edge * 0.75
            f = np.sin(side * w * 2.0 / np.maximum(0.35, edge * 1.6) + 2 * pn(P, 30, seed + 4))
            H = np.where(on, x + 1.8 + 0.9 * f, H)
            M, S, part = np.where(on, c, M), np.where(on, 0.78 + 0.2 * f, S), np.where(on, 0.4, part)
        return dict(h=H, mat=M, shade=np.clip(S, 0.05, 1), part=part, wear=0.2)
    h.field("x", y - w / 2 - 0.5, y + w / 2 + 0.5, z - 0.5, z + hh + 0.5, 1.3, fn, "Amber")
    k = h.k
    for i in range(1, nx):
        k.box((bar * 1.8, bar * 1.5, hh - 1), (x + 2.6, y + w * (i / nx - 0.5), z + hh / 2 - 0.5), c=0.4, mat=bars, sh=0.95)
    for j in range(1, nz):
        if rnd and j == nz - 1 and nz > 3:
            pass
        k.box((bar * 1.6, w - 0.5, bar), (x + 2.6, y, z + hh * j / nz), c=0.35, mat=bars, sh=0.92)
    if rnd:
        r = w / 2 - 1.0
        s = z + hh - w / 2
        path = [(x + 3.0, y - r, z)] + [(x + 3.0, y - math.cos(t) * r, s + math.sin(t) * r) for t in np.linspace(0, math.pi, 28)] + [(x + 3.0, y + r, z)]
    else:
        path = [(x + 3.0, y - w / 2 + 1, z + 1), (x + 3.0, y - w / 2 + 1, z + hh - 1), (x + 3.0, y + w / 2 - 1, z + hh - 1), (x + 3.0, y + w / 2 - 1, z + 1), (x + 3.0, y - w / 2 + 1, z + 1)]
    k.sweep(path, 1.0, section=[(-1.4, -1.8), (1.4, -1.8), (1.4, 1.8), (-1.4, 1.8)], up=(1, 0, 0), mat=bars, ang=30)


def shutter(h, y, z, w, hh, side, angle, x=8.0, mat="Kelp", seed=0, broken=()):
    """Hinged at y; side -1 or 1 is the way it lies when open flat (angle 180)."""
    m = T(x, y, z) @ RZ(side * (angle - 90)) @ RX(h.rng.uniform(-0.8, 0.8))
    # drawn along its own +X from the hinge
    t = 2.6
    st = 4.2
    for a, b in (((0, 0), (st, hh)), ((w - st, 0), (w, hh)), ((st, 0), (w - st, st * 1.1)), ((st, hh * 0.5 - 2), (w - st, hh * 0.5 + 2)), ((st, hh - st * 1.1), (w - st, hh))):
        plank(h, (a[0], -t / 2, a[1]), (b[0], t / 2, b[1]), mat, seed=seed + a[1] + a[0], res=1.7, r=0.6, M=m, bites=0.2)
    n = max(4, int(hh / 7.0))
    for i in range(n):
        zz = lerp(st * 1.1 + 2.5, hh - st * 1.1 - 2.5, i / (n - 1))
        if abs(zz - hh / 2) < 3.6 or i in broken:
            continue
        h.k.box((w - st * 2 + 0.6, 1.0, 5.4), M=m @ T(w / 2, 0, zz) @ RX(-34), c=0.25, mat=mat, sh=h.rng.uniform(0.78, 1.0))
    for zz in (hh * 0.14, hh * 0.86):
        h.k.box((w * 0.55, t + 1.2, 2.0), M=m @ T(w * 0.27, 0, zz), c=0.3, mat="Steel", sh=0.85)
        h.k.tube(1.3, 5, M=m @ T(-0.4, 0, zz - 2.5), seg=12, c=0.3, mat="Steel")


def sill(h, y, z, w, seed=0, x1=17.0, mat="Shell", brackets=True):
    h.stone((-6, y - w / 2, z - 7), (x1, y + w / 2, z), 1.4, r=1.8, rough=0.6, bites=1.0, corners=0.8, skip=("-x",), seed=seed, mat=mat, crack=0.2)
    if brackets:
        for s in (-1, 1):
            h.k.sweep(curve([(5, y + s * (w / 2 - 9), z - 24), (9, y + s * (w / 2 - 9), z - 20), (9.5, y + s * (w / 2 - 9), z - 13), (15, y + s * (w / 2 - 9), z - 7.5)], 14), 1.0, section=[(-3.4, -2.6), (3.4, -2.6), (3.4, 2.6), (-3.4, 2.6)], up=(0, 1, 0), mat=mat, ang=35)


def house_window(h, y, z, w, hh, lit=True, angles=(160, 160), box=True, curtain=0.8, seed=1, nx=2, nz=4, rnd=True, figure=None, green="Kelp", x1=17.0, broken=()):
    """Everything that goes into and round an opening made with opening()."""
    glazing(h, y, z, w, hh, lit, nx, nz, curtain=curtain, seed=seed, figure=figure, rnd=rnd)
    sill(h, y, z, w + 20, seed + 2, x1)
    sh = hh - (w / 2 if rnd else 0) + 4
    for s, a in zip((-1, 1), angles):
        if a is not None:
            shutter(h, y + s * (w / 2 + 6.5), z + 1, w * 0.5, sh, s, a, 10.5, green, seed + s, broken if s > 0 else ())
    if box:
        flower_box(h, 11.0, y, z, w * 0.94, 10, 8, seed)


def opening(y, z, w, hh, rnd=True, **kw):
    return dict(y=y, z=z, w=w, h=hh, round=rnd, **kw)


def door(h, y, w=66, hh=190, z=8, mat="Kelp", x=-3.0, light=True, rnd=True, seed=1, handle=1, metal="Brass"):
    """The leaf in an opening from facade(): panels, a light above, knob, knocker, letter flap, step."""
    spring = hh - w / 2 if rnd else hh

    def fn(U, W):
        u, v = U - y, W - z
        P = np.stack([U, W], -1)
        g = np.stack([U * 9, W, 0 * U], -1)
        H = x + 0.35 * fbm(g, 30, seed, 3)
        S = np.full(U.shape, 0.95)
        M = np.full(U.shape, h.slot(mat))
        for a, b in ((-1, 1),):
            pass
        for cu in (-w * 0.235, w * 0.235):
            for c0, c1 in ((8, spring * 0.24), (spring * 0.29, spring * 0.56)):
                d = d_box(u, v, w * 0.17, (c1 - c0) / 2, 1.0, cu, (c0 + c1) / 2)
                H = H + ridge(d - 1.0, 1.6, 1.7) - 2.0 * sm(0.5, -1.0, d) + 1.9 * sm(-3.0, -6.0, d)
        if light:
            d = d_box(u, v, w * 0.36, (spring * 0.94 - spring * 0.62) / 2, 1.0, 0, spring * 0.78)
            if rnd:
                d = np.minimum(d, 1e3)
            H = np.where(d < 0, x - 1.6 + 0.2 * pn(P, 9, seed), H + ridge(d - 1.2, 1.8, 1.8))
            M = np.where(d < 0, h.slot("Amber"), M)
            S = np.where(d < 0, 0.62 + 0.3 * np.exp(-(u / 18) ** 2), S)
            if rnd:
                d2 = np.maximum(d_disc(u, v, w * 0.40, 0, spring), spring + 1 - v)
                H = np.where(d2 < 0, x - 1.6, H)
                M, S = np.where(d2 < 0, h.slot("Amber"), M), np.where(d2 < 0, 0.7, S)
        return dict(h=H, mat=M, shade=S, part=0.35)
    h.field("x", y - w / 2 - 0.5, y + w / 2 + 0.5, z, z + hh + 0.5, 1.2, fn, mat)
    k = h.k
    if light:
        for q in (-1, 1):
            k.box((2.4, 1.8, spring * 0.33), (x + 0.4, y + q * w * 0.12, z + spring * 0.78), c=0.4, mat=mat, sh=0.9)
        if rnd:
            for a in (45, 90, 135):
                k.sweep([(x, y, z + spring), (x, y + math.cos(math.radians(a)) * w * 0.41, z + spring + math.sin(math.radians(a)) * w * 0.41)], 1.0, 6, mat=mat)
            k.lathe([(6, -1), (6, 1), (4, 2.2), (0, 2.4)], 20, M=T(x, y, z + spring) @ RY(90), mat=metal)
    ky = y + handle * w * 0.38
    k.lathe([(4.2, 0), (4.2, 1), (1.6, 1.6), (1.4, 5), (3.6, 7), (4.0, 9), (3.0, 11), (0, 11.6)], 24, M=T(x, ky, z + 88) @ RY(90), mat=metal, ang=50)
    k.lathe([(4.4, 0), (4.4, 1.4), (3, 2)], 24, M=T(x, y, z + spring * 0.585) @ RY(90), mat=metal)
    k.torus(5.2, 1.0, M=T(x + 3.4, y, z + spring * 0.585 - 4.5) @ RY(82), seg=24, sides=10, mat=metal)
    k.box((2, 17, 4.6), (x + 1.2, y, z + 74), c=0.6, mat=metal)
    for zz in (26, 100, 150):
        k.box((1.4, w * 0.30, 2.8), (x + 1.2, y - handle * w * 0.34, z + zz), c=0.4, mat="Steel", sh=0.8)
    h.stone((-8, y - w / 2 - 9, 0), (19.6, y + w / 2 + 9, z), 1.6, r=2.4, rough=0.8, bites=1.6, corners=1.2, skip=("-x", "-z"), seed=seed + 60, mat="Slate", crack=0.4)


def bracket_lamp(h, y, z, out=14.0, r=3.6, glow="Amber"):
    """A small lamp on a curl of iron, close to the wall."""
    h.k.lathe([(4.5, 0), (4.8, 1.2), (2.4, 2.6)], 24, M=T(6.5, y, z) @ RY(90), mat="Steel")
    h.k.sweep(curve([(7, y, z), (12, y, z + 7), (out, y, z + 5), (out, y, z)], 16), 0.8, 8, mat="Steel")
    lantern(h, (out, y, z - r * 2.7), r, glow)


def hanging_sign(h, y, z, shape, long=17.0, mat="Kelp"):
    """An iron arm along the wall with a board below it, parallel to the wall so that it stays inside the wall's 40 cm."""
    x = 15.0
    h.k.sweep([(7, y - long, z), (x, y - long, z), (x, y + long, z)], 1.1, 10, mat="Steel")
    h.k.ball(4, (x, y + long + 1, z), 14, 9, mat="Brass")
    scroll_iron(h, T(x, y - long + 6, z + 6.5) @ RZ(90), 5.5, t=0.7)
    for s in (-1, 1):
        h.k.sweep([(x, y + s * long * 0.55, z), (x, y + s * long * 0.55, z - 5)], 0.5, 6, mat="Steel")
    shape(h, T(x, y, z - 5))
