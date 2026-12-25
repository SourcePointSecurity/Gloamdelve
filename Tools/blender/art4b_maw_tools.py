"""Shapes that every piece of the Sleeper is made of: lining in folds, ivory, thin lit skin, pods, baleen, pearls.
Workshop underneath: kit_hd_core.py (Hd, noise, painting, light version). All sizes in cm, +X forward.

Shape language: nothing straight, nothing sharp, nothing torn. Lining lies in long folds that taper and lie beside each other; ivory is flat,
grained and worn at its edges; light is honey and sits behind thin skin or in a crease, with darker veins across it. What is square was swallowed.
"""
import math

import numpy as np

import kit_hd_core as hc
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar  # noqa: F401
from kit_hd_core import TAU, cells, fbm, mix, pn, sm


def rng_of(seed):
    return np.random.default_rng(seed)


def line(points, n):
    return np.array([tuple(p) for p in curve([tuple(map(float, p)) for p in points], n)])


def round_(d, w):
    """0 in a crease, rising like the side of a cushion to 1 at distance w."""
    e = np.clip(np.asarray(d, float) / w, 0, 1)
    return np.sqrt(np.clip(1 - (1 - e) ** 2, 0, 1))


def skin(P, seed=0.0, size=1.0):
    """Fine surface of the lining: winding wrinkles, shallow dimples. About -1.2..0.6 cm."""
    P = hc.as3(P)
    a = np.abs(pn(P, 21 * size, seed + 1))
    b = np.abs(pn(P, 11 * size, seed + 2))
    where = sm(-0.35, 0.25, pn(P, 55 * size, seed + 3))
    return size * (-0.95 * sm(0.10, 0.0, a) * where - 0.55 * sm(0.13, 0.0, b) * (1 - 0.5 * where) + 0.45 * fbm(P, 9 * size, seed + 4, 3))


def lobes(U, W, seed, width=42.0, long=5.5, wander=13.0, along="v", soft=0.62):
    """Long folds that taper and lie beside each other. along: the direction in which they run. Returns (0..1 height, number of the fold 0..1)."""
    a, b = (U, W) if along == "v" else (W, U)
    P = np.stack([a, b / long], -1)
    P = P + np.stack([wander * pn(np.stack([a, b / 2.2], -1), 60, seed + 1) + 0.35 * wander * pn(np.stack([a, b], -1), 24, seed + 2), 0 * a], -1)
    f1, f2, who, _ = cells(P, width, seed + 3, True)
    return round_(f2 - f1, width * soft), who[..., 0]


def bone_skin(S, A, seed, r=8.0):
    """Ivory: long grain, small pits, a few hairline cracks. S along, A angle."""
    P = np.stack([np.cos(A) * r, np.sin(A) * r, S * 0.16 + seed * 17], -1)
    Q = np.stack([np.cos(A) * r, np.sin(A) * r, S + seed * 17], -1)
    grain = 0.45 * fbm(P, 3.4, seed, 3)
    pits = -1.1 * sm(0.24, 0.48, fbm(Q, 8, seed + 5, 3))
    crack = -0.8 * sm(0.030, 0.0, np.abs(pn(P, 9, seed + 7))) * sm(0.0, 0.3, pn(Q, 40, seed + 9))
    return grain + pits + crack


# ---------------------------------------------------------------- Surfaces

def limb(h, path, radius, mat="Coral", seg=26, res=1.8, flat=1.0, fn=None, kind="skin", seed=1.0, up=(0, 0, 1), shade=1.0, cover=0.0, part=None, twist=0.0, wear=1.0, drop=False,
         ends=True, keep=None, n=None):
    """A cord, rib or finger along a path, with a fine surface of its own. radius: number, list along the way.
    fn(angle, way in cm, share of the way) -> cm outwards, or a dict with add, shade, mat."""
    path = np.asarray(path, float)
    gone = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(path, axis=0), axis=1))])
    n = n or max(8, int(gone[-1] / res))
    s = np.linspace(0, gone[-1], n)
    path = np.stack([np.interp(s, gone, path[:, i]) for i in range(3)], -1)
    for _ in range(3):
        path[1:-1] = 0.25 * path[:-2] + 0.5 * path[1:-1] + 0.25 * path[2:]
    t = s / max(gone[-1], 1e-6)
    R = np.interp(t, np.linspace(0, 1, len(radius)), radius) if isinstance(radius, (list, tuple, np.ndarray)) else np.full(n, float(radius))
    if n > 12:
        R[1:-1] = 0.25 * R[:-2] + 0.5 * R[1:-1] + 0.25 * R[2:]
    tan = np.gradient(path, axis=0)
    tan /= np.maximum(np.linalg.norm(tan, axis=1, keepdims=True), 1e-9)
    ref = np.array(up, float)
    if abs(ref @ tan[0]) > 0.93:
        ref = np.array([1.0, 0, 0]) if abs(tan[0][0]) < 0.8 else np.array([0, 1.0, 0])
    S, q = np.zeros((n, 3)), ref
    for i in range(n):
        q = q - tan[i] * (q @ tan[i])
        q = q / max(1e-9, np.linalg.norm(q))
        S[i] = q
    O = np.cross(tan, S)
    A = np.arange(seg) / seg * TAU
    SS, AA = np.meshgrid(s, A, indexing="ij")
    ang = AA + np.radians(twist) * t[:, None]
    ring = S[:, None] * np.cos(ang)[..., None] + O[:, None] * (np.sin(ang) * flat)[..., None]
    lift = 0.0
    if kind == "skin":
        lift = skin(path[:, None] + ring * R[:, None, None] + seed * 31, seed, min(1.0, float(R.max()) / 12))
    elif kind == "bone":
        lift = bone_skin(SS, AA, seed, max(3.0, float(R.max()))) * min(1.0, float(R.max()) / 8)
    tone, slots = np.full(SS.shape, 1.0) * shade, None
    if fn is not None:
        got = fn(AA, SS, SS / max(gone[-1], 1e-6))
        got = got if isinstance(got, dict) else dict(add=got)
        lift = lift + got.get("add", 0.0)
        tone = tone * got.get("shade", 1.0)
        slots = got.get("mat")
    lift = np.maximum(lift, -0.6 * R[:, None])
    P = path[:, None] + ring * (R[:, None] + lift)[..., None]
    V = P.reshape(-1, 3)
    i, j = np.meshgrid(np.arange(n - 1), np.arange(seg), indexing="ij")
    jj = (j + 1) % seg
    F = np.stack([i * seg + j, i * seg + jj, (i + 1) * seg + jj, (i + 1) * seg + j], -1).reshape(-1, 4)
    F = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])
    col = np.broadcast_to(tone, SS.shape).reshape(-1)
    m = np.broadcast_to(slots, SS.shape).reshape(-1) if slots is not None else None
    if ends:                                                  # rounded ends: three rings more
        k = len(V)
        rows = []
        for at, sign, base in ((0, -1, 0), (n - 1, 1, (n - 1) * seg)):
            prev = np.arange(seg) + base
            for z, w in ((0.40, 0.90), (0.72, 0.66), (0.88, 0.36)):
                V = np.concatenate([V, path[at] + (P[at] - path[at]) * w + tan[at] * sign * R[at] * z])
                now = np.arange(seg) + len(V) - seg
                nx = np.roll(np.arange(seg), -1)
                a, b, c, d = prev, prev[nx], now[nx], now
                if sign < 0:
                    a, b, c, d = b, a, d, c
                rows += [np.stack([a, b, c], -1), np.stack([a, c, d], -1)]
                prev = now
            V = np.concatenate([V, [path[at] + tan[at] * sign * R[at] * 0.95]])
            a, b = prev, prev[np.roll(np.arange(seg), -1)]
            rows.append(np.stack([a, b, np.full(seg, len(V) - 1)], -1) if sign > 0 else np.stack([b, a, np.full(seg, len(V) - 1)], -1))
        F = np.concatenate([F] + rows)
        fill = lambda x: np.concatenate([x, np.repeat(x[:seg].mean(), 3 * seg + 1), np.repeat(x[-seg:].mean() if len(x) >= seg else x[-1], 3 * seg + 1)])
        first, last = col[:seg], col[k - seg:k]
        col = np.concatenate([col, np.tile(first, 3), [first.mean()], np.tile(last, 3), [last.mean()]])
        if m is not None:
            m = np.concatenate([m, np.tile(m[:seg], 3), [m[0]], np.tile(m[k - seg:k], 3), [m[k - 1]]])
    if keep is not None:
        V = keep(V)
    h.add(V, F, m[F].min(1) if m is not None else mat, part, col, cover, wear, drop)
    return path


def rev(h, fn, seg, rows, at=(0, 0, 0), M=None, mat=None, part=None, wear=1.0, cover=0.0, keep=None, drop=False):
    """Surface around an axis: fn(angle, v 0..1) -> dict(r, z, and if wanted dx, dy, shade, mat, cover). v goes up the outside, and inwards over the top."""
    A = np.arange(seg) / seg * TAU
    aa, vv = np.meshgrid(A, np.linspace(0, 1, rows + 1), indexing="ij")
    got = fn(aa, vv)
    r = np.broadcast_to(got["r"], aa.shape)
    P = np.stack([r * np.cos(aa) + got.get("dx", 0.0) + at[0], r * np.sin(aa) + got.get("dy", 0.0) + at[1], np.broadcast_to(got["z"], aa.shape) + at[2]], -1).reshape(-1, 3)
    if keep is not None:
        P = keep(P)
    i, j = np.meshgrid(np.arange(seg), np.arange(rows), indexing="ij")
    ii, w = (i + 1) % seg, rows + 1
    F = np.stack([i * w + j, ii * w + j, ii * w + j + 1, i * w + j + 1], -1).reshape(-1, 4)
    F = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])
    flat = lambda key, other: np.broadcast_to(np.asarray(got.get(key, other)), aa.shape).reshape(-1)
    h.add(P, F, flat("mat", 0).astype(int)[F].min(1) if "mat" in got else mat, part, flat("shade", 1.0), flat("cover", cover), wear, drop, M)
    return P


def patch(h, fn, nu, nv, thick=2.0, mat=None, part=None, wear=1.0, cover=0.0, M=None, keep=None, drop=False, shade=1.0):
    """A sheet with a thickness: fn(u, v) for u, v in 0..1 -> points, or (points, dict(shade, mat, thick)). Its outside is du x dv."""
    uu, vv = np.meshgrid(np.linspace(0, 1, nu + 1), np.linspace(0, 1, nv + 1), indexing="ij")
    got = fn(uu, vv)
    P, more = got if isinstance(got, tuple) else (got, {})
    N = np.cross(np.gradient(P, axis=0), np.gradient(P, axis=1))
    N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-9)
    rim = np.minimum(np.minimum(uu, 1 - uu) * nu, np.minimum(vv, 1 - vv) * nv)
    half = np.broadcast_to(more.get("thick", thick), uu.shape) / 2 * (0.35 + 0.65 * np.clip(rim / 2.0, 0, 1) ** 0.5)
    V = np.concatenate([(P + N * half[..., None]).reshape(-1, 3), (P - N * half[..., None]).reshape(-1, 3)])
    if keep is not None:
        V = keep(V)
    w, n = nv + 1, (nu + 1) * (nv + 1)
    i, j = np.meshgrid(np.arange(nu), np.arange(nv), indexing="ij")
    q = np.stack([i * w + j, (i + 1) * w + j, (i + 1) * w + j + 1, i * w + j + 1], -1).reshape(-1, 4)
    a, b = np.arange(nu), np.arange(nv)
    edges = [np.stack([a * w + n, (a + 1) * w + n, (a + 1) * w, a * w], -1), np.stack([a * w + nv, (a + 1) * w + nv, (a + 1) * w + nv + n, a * w + nv + n], -1),
             np.stack([b, b + 1, b + 1 + n, b + n], -1), np.stack([nu * w + b + n, nu * w + b + 1 + n, nu * w + b + 1, nu * w + b], -1)]
    F = np.concatenate([q, q[:, ::-1] + n] + edges)
    F = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])
    tone = np.tile(np.broadcast_to(np.asarray(more.get("shade", 1.0)) * shade, uu.shape).reshape(-1), 2)
    slots = np.tile(np.broadcast_to(more["mat"], uu.shape).reshape(-1), 2) if "mat" in more else None
    h.add(V, F, slots[F].min(1) if slots is not None else mat, part, tone, cover, wear, drop, M)
    return P


def bank(h, z0, high, fn, half=19.4, res=1.7, mat=None, power=0.72):
    """A soft ridge along the whole tile, seen from both sides. fn(angle 0..pi, y) -> dict(add, shade, mat, high)."""
    n = 236
    m = max(24, int((2 * high + 2 * half) / res))
    yy, aa = np.meshgrid(np.linspace(-200, 200, n + 1), np.linspace(0, math.pi, m + 1), indexing="ij")
    got = fn(aa, yy)
    c, s = np.cos(aa), np.sin(aa)
    tall = high * got.get("high", 1.0)
    add = np.asarray(got.get("add", 0.0))
    X = half * np.sign(c) * np.abs(c) ** 0.62 + add * c
    Z = z0 + tall * np.abs(s) ** power + add * s
    P = np.stack([np.clip(X, -19.9, 19.9), yy, np.maximum(Z, z0)], -1).reshape(-1, 3)
    i, j = np.meshgrid(np.arange(n), np.arange(m), indexing="ij")
    w = m + 1
    F = np.stack([i * w + j, (i + 1) * w + j, (i + 1) * w + j + 1, i * w + j + 1], -1).reshape(-1, 4)
    F = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])
    flat = lambda key, other: np.broadcast_to(np.asarray(got.get(key, other)), aa.shape).reshape(-1)
    h.add(P, F, flat("mat", 0).astype(int)[F].min(1) if "mat" in got else mat, flat("part", 0.0)[F[:, 0]], flat("shade", 1.0))
    for e, turn in ((0, False), (n, True)):                   # the ends, for where a wall stops
        ring = P[e * w:(e + 1) * w]
        mid = np.array([[0, ring[0, 1], z0]])
        a = np.arange(m)
        f = np.stack([a, a + 1, np.full(m, m + 1)], -1)
        h.add(np.concatenate([ring, mid]), f[:, ::-1] if turn else f, mat, 0.0, 0.6, 0.0, 0.0, False)

    def top(y):
        k = int(round((y + 200) / 400 * n))
        return float(P[k * w:(k + 1) * w, 2].max())
    return top


# ---------------------------------------------------------------- Things

def pearl(h, at, r, shade=1.0, seed=0.0, mat="Shell", seg=None):
    """Nearly round, with the faint rings of its growth."""
    seg = seg or int(np.clip(r * 6, 14, 64 if r > 16 else 40))

    def fn(D):
        return dict(h=r * (1 + 0.045 * pn(D, 1.1, seed) + 0.006 * np.sin(D[..., 2] * 24 + 3 * pn(D, 0.8, seed + 2))), shade=shade * (0.90 + 0.10 * D[..., 2]), mat=np.full(D.shape[:2], h.slot(mat)), part=0.05 + 0.9 * ((seed * 0.618) % 1))
    before = len(h.F)
    h.globe(fn, seg, seg // 2, at)
    if r < 2.6:
        h.drop[before][:] = True


def pebble(h, at, size, seed, mat="Slate", shade=0.95, turn=None):
    size = np.array(size if isinstance(size, (tuple, list)) else (size,) * 3, float) / 2
    big = float(size.max())
    seg = int(np.clip(big * 4.5, 18, 110))

    def fn(D):
        P = D * big + seed * 13
        return dict(h=1 + (0.10 * pn(P, big * 1.3, seed) * big + 0.02 * big * fbm(P, big * 0.4, seed + 1) - 0.7 * sm(0.25, 0.5, fbm(P, 9, seed + 2))) / big, shade=shade, mat=np.full(D.shape[:2], h.slot(mat)), part=0.05 + 0.9 * ((seed * 0.618) % 1))
    M = T(*at) @ (turn if turn is not None else RZ(seed * 77)) @ SC(*size)
    h.globe(fn, seg, seg // 2, M=M)


def cushion(h, at, size, seed, folds=0, mat="Coral", shade=0.95, turn=0.0, keep=None, deep=0.10, res=1.0):
    """A soft body, puffed, with a few creases that run from pole to pole (folds) or none."""
    size = np.array(size, float) / 2
    big = float(size.max())
    seg = int(np.clip(big * 5 * res, 40, 260))

    def fn(D):
        P = D * big + seed * 29
        a = np.arctan2(D[..., 1], D[..., 0])
        out = 1 + 0.07 * pn(P, big * 1.1, seed)
        tone = np.ones(a.shape)
        if folds:
            f = np.abs(np.sin(folds / 2 * a + 0.9 * pn(P, big * 0.9, seed + 3) + seed)) ** 0.55
            pole = sm(1.0, 0.86, D[..., 2])
            out = out - deep * (1 - f) * pole - 0.05 * (1 - pole)
            tone = 0.70 + 0.30 * mix(1, f, pole)
        return dict(h=out + skin(P, seed, min(1.0, big / 26)) / big, shade=shade * tone, mat=np.full(D.shape[:2], h.slot(mat)), part=0.05 + 0.9 * ((seed * 0.618) % 1))
    before = len(h.V)
    h.globe(fn, seg, seg // 2, M=T(*at) @ RZ(turn) @ SC(*size))
    if keep is not None:
        h.V[before] = keep(h.V[before])


def veins(seed, root, way, length, forks=5, thick=2.6, depth=3, spread=34.0):
    """Branching lines in a plane: list of (ax, ay, bx, by, half width a, half width b)."""
    rng = rng_of(seed)
    out = []

    def go(x, y, a, L, w, d):
        n = max(3, int(L / 9))
        pts = []
        for i in range(n):
            a += rng.uniform(-13, 13)
            nx, ny = x + math.cos(math.radians(a)) * L / n, y + math.sin(math.radians(a)) * L / n
            w1 = w * (1 - 0.55 / n)
            out.append((x, y, nx, ny, w, w1))
            pts.append((nx, ny, a, w1))
            x, y, w = nx, ny, w1
        if d > 0:
            for k in range(forks if d == depth else 2):
                q = pts[int(rng.uniform(0.25, 1.0) * (len(pts) - 1))]
                go(q[0], q[1], q[2] + rng.choice((-1, 1)) * rng.uniform(0.6, 1.4) * spread, L * rng.uniform(0.45, 0.7), q[3] * 0.72, d - 1)
    go(*root, way, length, thick, depth)
    return out


def vein_map(U, V, rows):
    """For each point 0..1: 1 in the middle of a line, 0 beside it."""
    best = np.zeros(U.shape)
    flat_u, flat_v = U.reshape(-1), V.reshape(-1)
    b = best.reshape(-1)
    for ax, ay, bx, by, wa, wb in rows:
        r = max(wa, wb) * 1.6 + 1.0
        hit = np.nonzero((flat_u > min(ax, bx) - r) & (flat_u < max(ax, bx) + r) & (flat_v > min(ay, by) - r) & (flat_v < max(ay, by) + r))[0]
        if not len(hit):
            continue
        u, v = flat_u[hit], flat_v[hit]
        dx, dy = bx - ax, by - ay
        t = np.clip(((u - ax) * dx + (v - ay) * dy) / max(1e-9, dx * dx + dy * dy), 0, 1)
        d = np.hypot(u - ax - t * dx, v - ay - t * dy) / np.maximum(mix(wa, wb, t), 0.5)
        b[hit] = np.maximum(b[hit], np.sqrt(np.clip(1 - (d / 1.5) ** 2, 0, 1)))
    return best


def pod(h, M, r, tall, leaves=6, open_=0.25, seed=1.0, seam="Bone", light=0.62, thick=None, fine=1.0, neck=0.10, part=None, narrow=1.0):
    """A bud of lining round something bright. M: its foot, +Z towards the tip. open_: 0 shut, 1 wide open. narrow: share of the usual breadth of the leaves; less lets light out between them."""
    thick = thick or max(0.8, r * 0.09)
    out = lambda v: np.sin(math.pi * np.clip(neck + (0.93 - neck) * v, 0, 1)) ** 0.78

    def core(a, v):
        q = 0.88 * r * out(np.minimum(v, 1)) * sm(1.0, 0.94, v) ** 0.5
        P = np.stack([np.cos(a) * r, np.sin(a) * r, v * tall], -1)
        web = np.abs(pn(P, r * 0.5, seed)) + 0.35 * np.abs(pn(P, r * 0.24, seed + 3))
        return dict(r=q, z=tall * (0.02 + 0.93 * v), shade=light * (0.55 + 0.45 * sm(0.02, 0.18, web)) * (0.75 + 0.25 * v))
    rev(h, core, int(max(28, 48 * fine)), int(max(18, 34 * fine)), M=M, mat="Amber", part=0.4, wear=0.0)
    for i in range(leaves):
        mid = TAU * i / leaves

        def leaf(u, v, mid=mid, i=i):
            s = 2 * u - 1
            wide = narrow * TAU / leaves * 0.56 * (1 - open_ * 0.45) * np.sin(math.pi * np.clip(0.30 + 0.66 * v, 0, 1)) ** (0.55 + 0.6 * open_) * (1 + 0.12 * (v < 0.3))
            a = mid + s * wide
            q = r * out(v * (1 - 0.10 * open_)) + r * 0.07 * (1 - s * s) + open_ * r * 0.85 * v ** 2.6
            z = tall * v * (1 - 0.18 * open_ * v ** 2)
            P0 = np.stack([q * np.cos(a), q * np.sin(a), z], -1)
            q = q + skin(P0 * 26 / r, seed + i, 0.8) * r / 26 + 0.035 * r * np.sin(s * 9 + 2 * pn(P0, r, i)) * (1 - np.abs(s))
            return np.stack([q * np.cos(a), q * np.sin(a), z], -1), dict(shade=0.72 + 0.28 * sm(0, 0.35, v))
        patch(h, leaf, int(max(8, 16 * fine)), int(max(14, 34 * fine)), thick, "Coral", part, M=M)
        if seam:
            v = np.linspace(0.02, 0.92, 26)
            q = r * out(v * (1 - 0.10 * open_)) + r * 0.09 + open_ * r * 0.85 * v ** 2.6
            pts = np.stack([q * math.cos(mid), q * math.sin(mid), tall * v * (1 - 0.18 * open_ * v ** 2)], -1)
            pts = pts @ np.array(M)[:3, :3].T + np.array(M)[:3, 3]
            limb(h, pts, [r * 0.10, r * 0.085, r * 0.07, r * 0.02], seam, int(max(8, 12 * fine)), max(0.8, r * 0.07), kind="bone", seed=seed + i, shade=0.95)


def rib(h, path, radius, seed=1.0, flat=0.60, up=(0, 1, 0), seg=30, res=1.8, mat="Bone", shade=1.0, keep=None, groove=True):
    """Ivory, flat, with a long hollow on both broad sides."""
    def fn(a, s, t):
        r = float(np.max(radius))
        dent = -0.16 * r * np.exp(-((np.abs(np.sin(a)) - 1) / 0.12) ** 2) * sm(0, 0.1, t) * sm(1, 0.85, t) if groove else 0.0
        return dict(add=dent + 0.05 * r * pn(np.stack([s, a * 0, a * 0 + seed], -1), 34, seed), shade=0.92 + 0.08 * np.cos(2 * a))
    return limb(h, path, radius, mat, seg, res, flat, fn, "bone", seed, up, shade, keep=keep)


def baleen(h, path, width, side, seed, bristles=20, mat="Bone", length=7.0, edge=1, thick=1.2, shade=0.95, drop_hairs=True):
    """One plate of baleen: thin, ribbed along its length, one side frayed into a hem of bristles."""
    path = np.asarray(path, float)
    pts = line(path, 50)
    t = np.linspace(0, 1, 50)
    side = np.array(side, float)
    tan = np.gradient(pts, axis=0)
    tan /= np.linalg.norm(tan, axis=1, keepdims=True)
    S = side - tan * (tan @ side)[:, None]
    S /= np.maximum(np.linalg.norm(S, axis=1, keepdims=True), 1e-9)
    W = np.interp(t, np.linspace(0, 1, len(width)), width)

    def fn(u, v):
        s = 2 * u - 1
        i = v * 49
        a = np.clip(i.astype(int), 0, 48)
        f = (i - a)[..., None]
        c, d, w = pts[a] * (1 - f) + pts[a + 1] * f, S[a] * (1 - f) + S[a + 1] * f, W[a] * (1 - f[..., 0]) + W[a + 1] * f[..., 0]
        nrm = np.cross(d, tan[a])
        ruffle = 0.07 * w * np.sin(v * 21 + seed + s * 2) * s ** 2 + 0.35 * np.sin(s * 17 + pn(np.stack([v * 9, s, 0 * s + seed], -1), 1, seed))
        fray = 1 - 0.10 * (s * edge > 0) * np.abs(np.sin(v * 90 + seed)) * np.abs(s) ** 4
        return c + d * (s * w * fray)[..., None] + nrm * ruffle[..., None], dict(shade=0.78 + 0.22 * np.abs(s) + 0.05 * np.sin(s * 17), thick=thick * (1.15 - 0.75 * s ** 2))
    patch(h, fn, 14, 64, thick, mat, shade=shade)
    rng = rng_of(int(seed * 10) + 1)
    for k in range(bristles):
        q = (k + 0.5) / bristles
        i = int((0.10 + 0.88 * q) * 49)
        p = pts[i] + S[i] * edge * W[i] * 0.94
        L = length * rng.uniform(0.7, 1.2)
        d = S[i] * edge * 0.8 + tan[i] * 0.55 + rng.uniform(-0.18, 0.18, 3)
        limb(h, np.stack([p, p + d * L * 0.5, p + d * L + tan[i] * L * 0.35]), [0.55, 0.42, 0.12], "Linen", 5, 1.6, kind=None, shade=0.85, drop=drop_hairs, ends=False, n=6)


def ring_path(rx, ry, z=0.0, n=96, wave=0.0, waves=5, seed=0.0):
    a = np.linspace(0, TAU, n + 1)
    return np.stack([rx * np.cos(a), ry * np.sin(a), z + wave * np.sin(waves * a + seed)], -1)


def foot(h, rx, ry, high, seed, folds=13, at=(0, 0, 0), inner=0.0, seg=220, rows=60, rough=1.0, keep=None, shade=0.92, hole=None, slope=0.8, pads=0.10):
    """Lining heaped round the foot of something, in folds that run outwards. inner: share of the way in that lies flat."""
    def fn(a, v):
        t = 1 - v
        P = np.stack([np.cos(a) * rx * t, np.sin(a) * ry * t], -1)
        wob = 1.1 * pn(np.stack([np.cos(a) * 2, np.sin(a) * 2, t * 1.2 + seed], -1), 1.0, seed)
        f = np.abs(np.sin(folds / 2 * a + wob * 1.4 + 0.8 * (t - 0.5) * math.sin(seed)))
        lobe = round_(f, 0.85)
        edge = 1 - pads + pads * lobe + 0.05 * pn(np.stack([np.cos(a), np.sin(a), 0 * a + seed], -1), 0.5, seed)
        up = np.sin(np.clip(sm(0.0, 1.0, np.clip((1 - t) / max(1e-3, 1 - inner), 0, 1)) * math.pi / 2, 0, math.pi / 2)) ** slope
        z = high * up * (0.80 + 0.20 * lobe) * (1 + 0.16 * pn(P, max(rx, ry) * 0.5, seed + 2))
        if hole is not None:
            z = hole(P[..., 0], P[..., 1], z)
        z = z + skin(P + seed * 17, seed, rough) * sm(0, 0.10, v)
        return dict(r=1.0, dx=(rx * t * edge - 1) * np.cos(a), dy=(ry * t * edge - 1) * np.sin(a), z=np.maximum(z, 0) * sm(0, 0.02, v), shade=shade * (0.62 + 0.38 * lobe))
    return rev(h, fn, seg, rows, at, mat="Coral", keep=keep)


def tongue(h, points, radius, seed, flat=0.5, up=(1, 0, 0), keep=None):
    """A strip of lining that has crept over something."""
    def fn(a, s, t):
        return dict(add=0.10 * max(radius) * np.sin(3 * a + s * 0.04 + seed) + 0.05 * max(radius) * np.sin(s * 0.35 + 2 * pn(np.stack([s, a * 3, 0 * a], -1), 14, seed)), shade=0.86 + 0.14 * np.cos(2 * a))
    return limb(h, line(points, 60), radius, "Coral", 34, 1.9, flat, fn, seed=seed, up=up, keep=keep)


def blush(low=70.0, amount=0.75, size=70.0):
    """Where the rose tone lies: in patches, more towards the ground."""
    return lambda P: amount * sm(-0.05, 0.5, pn(P, size, 5)) + 0.35 * (1 - sm(0, low, P[:, 2] + 20 * pn(P, 40, 3)))
