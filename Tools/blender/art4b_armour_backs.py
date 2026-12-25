"""Twelve things worn on the back for the armour of round four: five cloaks with folds modelled in, a feather cape, packs, tanks and a quiver."""
from art4b_armour_kit import *  # noqa: F401,F403
from art4b_armour_kit import np, math
from art4b_armour_heads import both, barnacles
from art4b_armour_limbs import pouch

ROWS = {}
AT = tuple(float(x) for x in J["spine_05"])


def back(weight, say, **kw):
    def keep(fn):
        ROWS["Back" + fn.__name__[1:]] = dict(make=fn, weight=weight, kind="Back", bone="spine_05", at=AT, say=say, **kw)
        return fn
    return keep


class Drape:
    """A cloak as a surface over (u, t): u from the hero's right (-1) to the left (1), t from the collar (0) to the hem (1)."""

    def __init__(self, low=30.0, wide=(52, 98, 74), rows=None, folds=(9, 1.5), seed=1.0, hem=None, sway=0.0, mid=0.0):
        self.rows = rows or [(152.5, 11.0, 10.0, 1.5), (149.0, 16.0, 11.5, 2.2), (143.5, 22.5, 13.6, 2.2), (130, 25.0, 16.0, 2.0), (108, 25.5, 18.5, 2.5), (80, 28.0, 21.5, 3.5), (28, 35.0, 28.0, 6.0)]
        self.low, self.wide, self.folds, self.seed, self.hem, self.sway, self.mid = low, wide, folds, seed, hem, sway, mid
        self.top = self.rows[0][0]

    def wave(self, u, t):
        n, deep = self.folds
        a = u * n * math.pi * 0.5 + self.seed + 0.9 * np.sin(u * 3.1 + self.seed) + 0.5 * t * np.sin(u * 5 + 2 * self.seed)
        w = np.sin(a)
        w = np.sign(w) * np.abs(w) ** 0.75
        big = step01(0.02, 0.55, t) * (0.35 + 0.65 * t)
        return deep * big * (w + 0.32 * np.sin(a * 2.3 + 1.0 + 1.4 * t) * step01(0.3, 1.0, t)) + 0.35 * np.sin(t * 34 + 2 * np.sin(u * 4)) * np.exp(-((t - 0.13) / 0.07) ** 2)

    def __call__(self, u, t, lift=0.0):
        u, t = np.broadcast_arrays(np.asarray(u, float), np.asarray(t, float))
        long_ = 1.0 if self.hem is None else self.hem(u)
        s = t * long_
        z = self.top + (self.low - self.top) * s
        zs = np.array([r[0] for r in self.rows])[::-1]
        rx, ry, cy = (np.interp(z, zs, np.array([r[k] for r in self.rows])[::-1]) for k in (1, 2, 3))
        half = np.radians(np.interp(s, (0, 0.10, 0.4, 1.0), (self.wide[1] * 0.98, self.wide[1], self.wide[1] * 0.92, self.wide[2]))) if len(self.wide) == 3 else np.radians(self.wide[0])
        a = u * half + self.mid * (1 - 0.3 * s)
        r = self.wave(u, s) + lift + 0.9 * step01(0.93, 1.0, np.abs(u)) * step01(0.05, 0.3, s)
        x, y = np.sin(a) * (rx + r), cy + np.cos(a) * (ry + r)
        return np.stack([x + self.sway * s ** 2 * 10, y, z + 0.6 * np.sin(u * 9 + self.seed) * s ** 3], -1)

    def solid(self, nu, nt, u0=-1.0, u1=1.0, t0=0.0, t1=1.0, lift=0.0, thick=0.7, rag=None):
        u, t = np.linspace(u0, u1, nu), np.linspace(t0, t1, nt)
        U, Tt = np.meshgrid(u, t)
        if rag is not None:
            Tt = t0 + (Tt - t0) * rag(U)
        A, B = self(U, Tt, lift).reshape(-1, 3), self(U, Tt, lift - thick).reshape(-1, 3)
        w = self.wave(U, Tt).reshape(-1)
        shade = np.clip(0.80 + 0.24 * w / max(self.folds[1], 0.3), 0.35, 1.05)
        n, k = nu * nt, nu
        i, j = np.meshgrid(np.arange(nt - 1), np.arange(nu - 1), indexing="ij")
        a, b, c, d = (i * k + j).ravel(), (i * k + j + 1).ravel(), ((i + 1) * k + j + 1).ravel(), ((i + 1) * k + j).ravel()
        out = np.concatenate([np.stack([a, b, c], -1), np.stack([a, c, d], -1)])
        rim = []
        e = np.concatenate([np.arange(nu), np.arange(1, nt) * k + nu - 1, ((nt - 1) * k + np.arange(nu - 2, -1, -1)), np.arange(nt - 2, 0, -1) * k])
        f = np.roll(e, -1)
        rim = [np.stack([e, f + n, f], -1), np.stack([e, e + n, f + n], -1)]
        T = np.concatenate([out[:, ::-1], out + n] + rim)
        return (np.concatenate([A, B]), T[:, ::-1]), np.concatenate([shade, shade * 0.62])

    def put(self, g, slot, rich=(150, 150), light=(47, 21), cover=0.0, wear=0.35, **kw):
        (V, T), s = self.solid(*rich, **kw)
        L, s2 = self.solid(*light, **kw)
        g.add(slot, _out(V, T), light=_out(*L), shade=(s, s2), wear=wear, cover=cover)

    def thread(self, g, slot, uv, r=0.28, lift=0.25, small=False, light=4):
        uv = np.asarray(uv, float)
        P = self(uv[:, 0], uv[:, 1], lift)
        g.add(slot, sweep(P, r, 7), light=sweep(P[::light], r * 1.15, 3), small=small)

    def at(self, u, t, lift=0.3):
        """A frame on the cloth, z out, x down."""
        p = self(u, t, lift)
        a, b = self(u + 0.02, t, lift) - self(u - 0.02, t, lift), self(u, min(t + 0.02, 1), lift) - self(u, t - 0.02, lift)
        n = np.cross(a, b)
        n = n if n @ (p - np.array((0, 0, p[2]))) > 0 else -n
        return frame(n, p, b)


def _out(V, T):
    """Makes sure that a closed solid is turned with its skin outwards."""
    a, b, c = V[T[:, 0]], V[T[:, 1]], V[T[:, 2]]
    return (V, T) if np.einsum("ij,ij->i", a, np.cross(b, c)).sum() > 0 else (V, T[:, ::-1])


def collar(g, slot, high=6.0, wide=1.0, edge=True, back_=True):
    c = Clay((-20, -17, 145), (20, 21, 168 + high), 0.36)
    c.add(turned([(13.0, 147), (11.6, 151), (11.8 + 1.2 * wide, 151 + high * 0.6), (12.6 + 2.6 * wide, 151 + high), (12.6 + 2.6 * wide + (0.8 + 1.4 * wide) / (0.4 * high) * 3, 154 + high)], (0, 1.6, 0), None, 0.95))
    c.shell(1.1)                                                                                 # the solid ends above the cut, or its lid would close the collar
    cut = both(lambda x, y, z: z - 151 - high * 0.55 - high * 0.42 * step01(-10, 9, y), lambda x, y, z: np.where(y < 0, 5.0 - np.abs(x), -9), lambda x, y, z: 147.6 - z)
    c.both(cut)
    c.push(lambda x, y, z: 0.15 * noise(x, y, z, 4))
    g.skin(slot, c, 9000, 900, wear=0.4)
    if edge:
        g.skin(g.T if g.n else "Leather", edging(c, cut, 0.8 + 0.25 * g.n, 0.35), 7000, 600)


def clasp(g, chain=True, z=148.0, x=10.5, y=-13.8):
    for s in (-1, 1):
        g.gem((s * x, y + 1.0, z), (s * 0.35, -1, 0.35), 1.7 + 0.35 * g.n)
        if g.n > 1:
            g.add(g.T, star(4.0, 8, 0.8), frame((s * 0.35, -1, 0.35), (s * x, y + 1.0, z)))
    if chain:
        for k in range(1 + (g.n > 0)):
            g.chain(lane([(-x, y + 0.2, z - 0.8), (0, y - 3.0, z - 4.5 - 3.6 * k), (x, y + 0.2, z - 0.8)], 30), 0.95, g.T if g.n else "Steel")


def border(d, g, w=0.06):
    if not g.n:
        d.put(g, "Leather", (110, 5), (47, 2), t0=0.965, t1=1.0, lift=0.28, thick=0.9)
        return
    d.put(g, g.T, (150, 8), (47, 3), t0=1 - w * (0.6 + 0.3 * g.n), t1=1.0, lift=0.30, thick=1.0)
    for a, b in ((-1.0, -0.955), (0.955, 1.0)):
        d.put(g, g.T, (4, 120), (2, 21), u0=a, u1=b, t0=0.05, t1=1.0, lift=0.30, thick=1.0)


@back("Light", "Long cloak in heavy folds, wave embroidery at the hem", swing=1.0)
def kCloakLong(g):
    d = Drape(30, (0, 96, 66), folds=(9, 2.5), seed=1.0)
    d.put(g, "Cloth", cover=0.05)
    border(d, g)
    collar(g, "Cloth" if g.n < 2 else "Fur", 5.0 + 1.5 * g.n, 1.0)
    clasp(g)
    if g.n:
        for k in range(1 + (g.n > 1)):
            t0 = 0.87 - 0.09 * k
            u = np.linspace(-0.93, 0.93, 420)
            s = u * 11 * math.pi
            d.thread(g, g.T, np.c_[u + 0.012 * np.sin(s + 0.9 * np.sin(s)), t0 + 0.017 * np.cos(s)], 0.36, light=6)
            d.thread(g, g.T, np.c_[u, np.full(420, t0 + 0.033)], 0.26, small=True)
    if g.n > 1:
        for u in (-0.72, -0.36, 0, 0.36, 0.72):
            M = d.at(u, 0.70)
            g.add(g.T, star(3.0, 8, 0.7), M)
            g.gem(M[:3, 3] + M[:3, 2] * 0.4, M[:3, 2], 1.0)


@back("Light", "Ragged cloak of many patches, held by fish hooks", swing=1.2)
def kCloakTorn(g):
    d = Drape(34, (0, 92, 62), folds=(8, 2.6), seed=2.6)
    rng = np.random.default_rng(11)
    k = rng.uniform(0, 6, 6)
    teeth = np.sort(rng.uniform(-0.95, 0.95, 9))

    def rag(u):
        v = 0.94 + 0.05 * np.sin(u * 7 + k[0]) + 0.025 * np.sin(u * 23 + k[1])
        for i, a in enumerate(teeth):
            v = v - (0.10 + 0.20 * ((i * 0.618) % 1)) * np.maximum(0, 1 - np.abs(u - a - 0.02 * np.sin(v * 9)) / (0.022 + 0.02 * ((i * 0.37) % 1)))
        return v
    d.put(g, "Cloth", (230, 130), (75, 15), rag=rag, cover=0.22, wear=0.6)
    slots = ("Leather", "Linen", "Fur", "Leather")
    for i, (u, t, w, h) in enumerate(((-0.5, 0.35, 0.16, 0.10), (0.35, 0.5, 0.2, 0.09), (-0.1, 0.62, 0.10, 0.12), (0.62, 0.28, 0.12, 0.09), (-0.68, 0.62, 0.12, 0.09), (0.1, 0.24, 0.15, 0.07))[: 4 + g.n]):
        d.put(g, slots[i % 4] if not (g.n and i % 3 == 0) else g.T, (24, 24), (8, 6), u0=u - w, u1=u + w, t0=t - h, t1=t + h, lift=0.34, thick=0.8, cover=0.45, wear=0.7)
        for a in np.linspace(-0.85, 0.85, 7):
            for e in (-1, 1):
                d.thread(g, "Linen" if not g.n else g.T, [(u + w * a, t + e * h * 0.86), (u + w * a * 1.02, t + e * h * 1.16)], 0.2, 0.5, small=True, light=1)
    collar(g, "Fur", 4.5 + g.n, 1.3, False)
    for s in (-1, 1):
        g.gem((s * 11, -12.4, 148), (s * 0.4, -1, 0.3), 1.5 + 0.35 * g.n)
    hook = lane([(-11, -13.4, 147.4), (-5, -16.4, 144.6), (2, -17.2, 143.8), (7, -16.4, 145.4), (7.4, -16.2, 148), (5.2, -16.4, 148.4)], 26)
    g.cord(hook, 0.62, g.T if g.n else "Steel")
    if g.n:                                                                                      # charms sewn along the shoulders
        for i, u in enumerate(np.linspace(-0.82, 0.82, 9)):
            M = d.at(u, 0.17 + 0.02 * (i % 2))
            g.add(("Bone", "Shell", g.T)[i % 3], lathe([(0, -2.6), (1.0, -1.4), (1.1, 0), (0.4, 1.4), (0, 1.8)], 14, 0.7), move(M[:3, 3] + M[:3, 2] * 0.8))
    if g.n > 1:
        P = [d(u, 0.30 + 0.07 * math.cos(u * 1.6), 1.0) for u in np.linspace(-0.9, 0.9, 70)]
        g.chain(P, 1.05, g.T)


@back("Light", "Cape of overlapping feathers", swing=0.7)
def kCloakFeather(g):
    d = Drape(66 - 8 * g.n, (0, 96, 72), folds=(6, 0.7), seed=0.5)
    d.put(g, "Leather", (90, 90), (31, 11))
    rows = 9 + g.n
    for k in range(rows):
        t = 0.93 - 0.80 * k / (rows - 1)
        n = 18 - k + 2 * g.n
        for i in range(n):
            u = -0.95 + 1.9 * (i + 0.5 * (k % 2)) / (n - 0.5)
            if abs(u) > 0.96:
                continue
            M = d.at(u, t, 0.5 + 0.25 * k / rows) @ turn(-3.5 - 3 * g.rng.random(), "y") @ turn(g.rng.uniform(-11, 11))
            slot = "Linen" if k % 3 == 1 and i % 4 != 1 else "Fur"
            if g.n and k % 3 == 1 and i % 3:
                slot = g.T
            if g.n > 1 and k == 0:
                slot = g.T if i % 2 else "Fur"
            long_ = (17.5 - 0.75 * k + (3 if k == 0 else 0)) * g.rng.uniform(0.88, 1.12)
            g.add(slot, feather(long_, 2.7 + 0.1 * g.n, 0.05, 11, 4, cut=0.14 * (i % 3 == 0)), M, shade=0.72 + 0.28 * g.rng.random(), light=feather(long_, 3.1, 0.05, 4, 2), small=(k % 2 == 1 and i % 3 == 2) if k > 1 else False)
    collar(g, "Fur", 5.0 + 1.5 * g.n, 1.4, False)
    clasp(g, g.n > 0)
    if g.n:
        for i, u in enumerate(np.linspace(-0.9, 0.9, 11 + 2 * g.n)):
            M = d.at(u, 0.075, 0.8)
            g.add("Fur" if i % 2 and g.n < 2 else g.T, feather(11 + 2.5 * g.n - 5 * abs(u), 1.9, -0.15), M @ turn(180) @ turn(-52, "y"))


@back("Light", "Short cape worn over the left shoulder", swing=0.8)
def kCloakHalf(g):
    rows = [(153.5, 10.0, 9.5, 1.0), (149.5, 18.0, 13.0, 1.6), (143.5, 27.0, 16.2, 1.6), (128, 30.5, 18.5, 1.6), (100, 31.5, 20.5, 2.0), (60, 34.0, 24.0, 3.0)]
    d = Drape(76, (0, 82, 62), rows, folds=(8, 1.2), seed=4.0, mid=0.86, hem=lambda u: 0.86 + 0.14 * np.cos(u * 1.4))
    d.put(g, "Cloth", (130, 110), (43, 17))
    border(d, g, 0.10)
    lin = Drape(76, (0, 82, 62), rows, folds=(8, 1.2), seed=4.0, mid=0.86, hem=lambda u: 0.84 + 0.14 * np.cos(u * 1.4))
    lin.put(g, "Linen", (60, 50), (31, 9), lift=-0.75, thick=0.5)
    g.rope(lane([(13.5, -12.5, 148), (3, -17.6, 141), (-9, -17.4, 134), (-18.4, -8, 128), (-18.0, 8, 131), (-6, 16.8, 142), (6, 13.8, 150)], 90), 0.75, g.T if g.n else "Linen")
    M = frame((0.45, -1, 0.35), (13.5, -12.8, 148))
    g.add(g.T, lathe([(3.2 + 0.4 * g.n, -0.6), (3.3 + 0.4 * g.n, 0.5), (2.2, 1.2), (0, 1.3)], 30), M, light=lathe([(3.4, -0.6), (3.4, 0.5), (0, 1.3)], 10))
    g.gem(M[:3, 3] + M[:3, 2] * 1.1, M[:3, 2], 1.6 + 0.3 * g.n)
    if g.n:
        for k in range(1 + (g.n > 1)):                                                            # rolling waves over the cloth
            u = np.linspace(-0.9, 0.9, 300)
            s = u * 7 * math.pi
            d.thread(g, g.T, np.c_[u + 0.02 * np.sin(s + 0.9 * np.sin(s)), 0.74 - 0.13 * k + 0.028 * np.cos(s)], 0.36, light=6)
        for i in range(7):
            q = d.at(-0.84 + 1.68 * i / 6, 0.985, 0.2)[:3, 3]
            g.add(g.T, lathe([(0.9, -4.4), (0.75, -2.0), (0.45, -0.8), (0.75, 0), (0.3, 0.7)], 10), move(q), small=i % 2 == 1)
    if g.n > 1:
        M = d.at(0.02, 0.36, 0.3)
        g.add(g.T, star(7.0, 12, 1.0), M)
        g.add(g.T, ring(5.4, 0.36, 48, 7), M @ move(0, 0, 0.4))
        g.gem(M[:3, 3] + M[:3, 2] * 0.6, M[:3, 2], 1.9)


@back("Light", "Night cloak with a chart of stars", swing=1.0)
def kCloakStar(g):
    n_ = 7
    d = Drape(32, (0, 96, 70), folds=(7, 1.7), seed=3.3, hem=lambda u: 0.90 + 0.10 * np.abs(((u * n_ / 2 + 0.5) % 1) * 2 - 1) ** 0.8)
    d.put(g, "Cloth", cover=0.0, wear=0.2)
    border(d, g, 0.05)
    collar(g, "Cloth" if g.n < 2 else g.T, 8.0 + 2.5 * g.n, 1.5)
    clasp(g)
    rng = np.random.default_rng(5)
    stars = [(rng.uniform(-0.82, 0.82), rng.uniform(0.18, 0.84), rng.uniform(0.7, 1.5)) for _ in range(16 + 9 * g.n)]
    for i, (u, t, r) in enumerate(stars):
        M = d.at(u, t, 0.22) @ turn(rng.uniform(0, 90))
        g.add(g.T if i % 3 or not g.n else g.H, star(r * (1.4 if i % 5 == 0 else 1.0), 4 if i % 2 else 8, 0.35, 0.34), M, wear=0, small=r < 0.95)
    near = sorted((abs(stars[a][0] - stars[c][0]) + 1.4 * abs(stars[a][1] - stars[c][1]), a, c) for a in range(16) for c in range(a))
    links = [(a, c) for _, a, c in near[: 9 + 3 * g.n]]
    for a, b in links:                                                                            # the lines of the constellations
        p, q = np.array(stars[a][:2]), np.array(stars[b][:2])
        if abs(p - q)[0] < 1.0:
            d.thread(g, g.T, [p + (q - p) * t for t in np.linspace(0, 1, 40)], 0.24, 0.45, small=not g.n, light=10)
    if g.n:
        for r_ in (0.20, 0.27)[: g.n]:
            d.thread(g, g.T, [(r_ * 2.3 * math.cos(a), 0.47 + r_ * math.sin(a)) for a in np.linspace(0, math.tau, 220)], 0.42, 0.55, light=8)
        M = d.at(0, 0.47, 0.35)
        g.add(g.T, star(5.0 + 1.0 * g.n, 12, 0.9), M)
        g.gem(M[:3, 3] + M[:3, 2] * 0.6, M[:3, 2], 1.4 + 0.4 * g.n)


@back("Light", "Bedroll with a pan, a cup and a small lamp")
def kBedroll(g):
    g.swell = (1.32, (0, 13.0, 134.0))
    for i, (z, r, slot) in enumerate(((139, 5.6, "Cloth"), (129.5, 4.6, "Linen"))):
        M = frame((1, 0, 0), (0, 16.5 + r * 0.55, z), (0, 0, 1))
        c = Clay((-23, 8, z - r - 4), (23, 34, z + r + 4), 0.4)
        c.add(rod((0, 16.5 + r * 0.55, z), r, 17.5 - i * 2, to3(M), 1.0))

        def spiral(x, y, zz):
            u, v, w = local(M, x, y, zz)
            q = np.sqrt(u * u + v * v)
            a = np.arctan2(v, u)
            end = step01(16 - 2 * i, 17 - 2 * i, np.abs(w))
            return -0.7 * end * (np.abs(((q / 1.5 - a / math.tau) + 0.5) % 1 - 0.5) < 0.14) + (0.35 * np.sin(w * 0.8 + 2 * np.sin(a)) * (1 - end)) - 0.8 * np.exp(-((np.abs(w) - 9) / 1.0) ** 2)
        c.push(spiral)
        g.skin(slot if g.n < 2 or i else g.T, c, 14000, 1500, wear=0.4, cover=0.12)
        for s in (-1, 1):
            g.cord([(M @ np.array((math.cos(a) * (r + 0.1), math.sin(a) * (r + 0.1), s * 9, 1)))[:3] for a in np.linspace(0, math.tau, 25)[:-1]], 0.95, "Leather", flat=0.4, up=(1, 0, 0), closed=True)
            g.buckle((s * 9, 16.5 + r * 1.6, z + 0.6), (0, 1, 0), (1, 0, 0), 2.2, 2.6)
    for s in (-1, 1):
        g.cord([(s * 9, 13, 126), (s * 9.5, 13.4, 140), (s * 10, 8, 151), (s * 10.5, -6, 151.5), (s * 11, -15.6, 143)], 1.25, "Leather", 18, flat=0.35, up=(1, 0, 0))
    p = frame((-0.2, 1, 0), (-12, 23.5, 124.5), (0, 0, 1))
    g.add("Rust" if not g.n else g.T, lathe([(4.3, 0), (5.0, 1.5), (4.8, 1.6), (4.1, 0.5)], 34), p, light=lathe([(4.3, 0), (5, 1.5), (4.1, 0.5)], 12))
    g.add("Steel", sweep([(p @ np.array(q + (1,)))[:3] for q in ((4.7, 0, 1.2), (8, 0, 1.8), (12, 0, 1.6))], [0.6, 0.5, 0.75], 8), None)
    g.add("Brass" if g.n < 2 else g.T, lathe([(1.7, 0), (2.0, 3.8), (1.8, 3.8), (1.5, 0.6)], 22), frame((0.2, 0, 1), (4, 24, 121)), light=lathe([(1.7, 0), (2, 3.8), (0, 3.4)], 9))
    if g.n:
        q = np.array((13, 24, 125.0))
        g.add(g.T, lathe([(2.4, 6.2), (2.6, 6.8), (1.0, 8.4), (0, 8.6)], 22), move(q), light=lathe([(2.4, 6.2), (1.0, 8.4), (0, 8.6)], 8))
        g.add(g.T, lathe([(2.3, -0.8), (2.6, 0), (2.3, 0.6)], 22), move(q), light=lathe([(2.3, -0.8), (2.4, 0.6)], 8))
        g.add(g.H, lathe([(0, 0.4), (1.5, 1.4), (1.8, 3.0), (1.3, 5.2), (0, 6.2)], 18), move(q), wear=0, light=lathe([(0, 0.4), (1.8, 3), (0, 6.2)], 7))
        for i in range(4):
            a = math.tau * i / 4
            g.cord([q + (math.cos(a) * 2.4, math.sin(a) * 2.4, 0), q + (math.cos(a) * 2.4, math.sin(a) * 2.4, 6.4)], 0.25, g.T, 3)
    if g.n > 1:
        for s in (-1, 1):
            g.add("Paper", lathe([(1.5, -11), (1.6, 0), (1.5, 11)], 16), frame((1, 0, 0.05 * s), (0, 17.5 + 2.6 * s, 147.6)), cover=0.1)
            g.gem((s * 18.4, 19.4, 139), (s, 0, 0), 1.7)


@back("Middle", "Rack with chart tubes and a surveyor's level")
def kChartRack(g):
    g.swell = (1.28, (0, 13.0, 134.0))
    for s in (-1, 1):
        g.add("Wood" if g.n < 2 else g.T, box((2.0, 1.8, 40), 0.4), move(s * 9.5, 16, 130))
        g.cord([(s * 9.5, 14.6, 118), (s * 10, 12.6, 138), (s * 10, 8, 151), (s * 10.5, -6, 151.5), (s * 11, -15.6, 143)], 1.25, "Leather", 18, flat=0.35, up=(1, 0, 0))
        g.gem((s * 9.5, 16, 150.2), (0, 0, 1), 1.3 + 0.2 * g.n)
    for z in (114, 129, 145):
        g.add("Wood" if g.n < 2 else g.T, box((23, 1.6, 2.2), 0.4), move(0, 16.6, z))
    spec = [(-8.0, 21.0, 2.5, 21, 4, "Leather"), (-2.8, 20.6, 2.1, 25, 7, "Paper"), (2.6, 21.2, 2.7, 19, 3, "Leather"), (8.0, 20.4, 2.2, 23, 6, "Paper"), (0, 25.0, 2.0, 18, 5, "Paper"), (5.4, 25.0, 1.8, 20, 2, "Paper")]
    for i, (x, y, r, h, up, slot) in enumerate(spec[: 4 + g.n]):
        M = frame((0.05 * math.sin(i * 2), 0.04, 1), (x, y, 130 + up))
        g.add(slot, lathe([(r * 0.94, -h), (r, -h + 0.6), (r, h - 0.6), (r * 0.94, h)], 24), M, cover=0.12, light=lathe([(r, -h), (r, h)], 9))
        if slot == "Paper":
            g.add("Basalt", lathe([(r * 0.6, h - 0.3), (r * 0.6, h + 0.06)], 16), M, small=True)
        else:
            for z in (-h + 1.5, 0, h - 1.5):
                g.add(g.T, lathe([(r + 0.05, z - 1.1), (r + 0.42, z - 0.8), (r + 0.42, z + 0.8), (r + 0.05, z + 1.1)], 24), M, light=lathe([(r + 0.4, z - 0.9), (r + 0.4, z + 0.9)], 9))
            g.gem((M @ np.array((0, 0, h, 1)))[:3], M[:3, 2], r * 0.55)
    for z in (121, 138):
        g.cord([(-12, 17, z), (-11.5, 23.6, z), (-3, 27.4 if g.n else 24.4, z), (4, 27.6 if g.n else 24.6, z), (11.5, 23.6, z), (12, 17, z)], 0.95, "Leather", 28, flat=0.4, up=(0, 0, 1))
        g.buckle((0.6, 28.4 if g.n else 25.2, z), (0, 1, 0), (1, 0, 0), 2.4, 2.8)
    if g.n:
        M = frame((0, 1, 0.1), (0, 17, 157), (1, 0, 0))
        g.add(g.T, ring(6.0, 0.5, 56, 8), M, light=ring(6.0, 0.55, 18, 4))
        g.add(g.T, box((12, 0.7, 0.5), 0.1), M @ turn(28))
        g.add(g.T, box((0.8, 12, 0.5), 0.1), M @ turn(0))
        g.gem(M[:3, 3], (0, 1, 0.1), 1.6 + 0.3 * g.n)
    if g.n > 1:
        for s in (-1, 1):
            g.add(g.T, sweep(lane([(s * 9.5, 16, 149), (s * 15, 18, 154), (s * 17.5, 20, 163), (s * 14, 21, 169)], 18), [1.0, 0.8, 0.12], 9))


@back("Middle", "Quiver of short harpoons with a coil of line")
def kQuiver(g):
    g.swell = (1.25, (0, 13.0, 134.0))
    ax = unit((0.44, 0.05, 1))
    base = np.array((-8.0, 19.5, 113.0))
    M = frame(ax, base, (0, 1, 0))
    c = Clay(base - 13, base + (30, 14, 44), 0.38)
    c.add(turned([(3.4, 0), (4.6, 1.5), (5.2, 14), (5.8, 30), (6.4, 34)], base, to3(M)))
    c.push(lambda x, y, z: 0.15 * noise(x, y, z, 3))
    c.cut(turned([(4.6, 6), (5.0, 30), (5.6, 36)], base, to3(M)))
    g.skin("Leather" if g.n < 2 else "Shell", c, 14000, 1300)
    g.skin(g.T, inlay(c, lambda x, y, z: np.min([np.abs(local(M, x, y, z)[2] - p) - 0.9 for p in (3, 17, 32.4)], 0), 0.45), 9000, 900)
    if g.n:
        def wave(x, y, z):
            u, v, w = local(M, x, y, z)
            return np.maximum(waves(np.arctan2(v, u) * 5.4, w - 25, 5.65, 1.3, 0.3), np.abs(w - 25) - 4)
        g.skin(g.T, inlay(c, wave, 0.3), 7000, 500)
    n = 5 + g.n
    for i in range(n):
        a = math.tau * i / n
        m = M @ move(math.cos(a) * 2.9, math.sin(a) * 2.9, 0) @ turn(4 * math.cos(a), "y") @ turn(-4 * math.sin(a), "x")
        top = 44 + 4 * math.sin(i * 2.3)
        g.add("Wood", lathe([(0.5, 8), (0.5, top)], 9), m, light=lathe([(0.55, 8), (0.55, top)], 5))
        head = "Steel" if i % 2 or not g.n else g.T
        g.add(head, lathe([(0.8, top - 1), (0.75, top), (1.35, top + 1.2), (0.7, top + 4.4), (0, top + 7.5)], 8, 0.55), m, light=lathe([(0.8, top - 1), (1.35, top + 1.2), (0, top + 7.5)], 5))
        for s in (-1, 1):
            g.add(head, sweep([(m @ np.array((0, s * q, z, 1)))[:3] for q, z in ((0.5, top + 1.6), (1.9, top - 1.0), (2.5, top - 2.6))], [0.55, 0.35, 0.06], 6), small=False)
        g.add("Linen", lathe([(0.75, top - 4.5), (0.8, top - 1.4)], 9), m, small=True)
    C_ = M @ move(6.6, 0, 12) @ turn(90, "y")
    for k in range(4):
        g.rope([(C_ @ np.array((math.cos(a) * (4.6 - 0.2 * k), math.sin(a) * (4.6 - 0.2 * k), -0.6 + 0.95 * k + 0.2 * math.sin(3 * a), 1)))[:3] for a in np.linspace(0, math.tau, 37)[:-1]], 0.55, "Linen" if g.n < 2 else g.T, closed=True, small=k in (1, 2))
    g.cord(lane([base + ax * 30 + (0, -4, 0), (11.5, 6, 150), (12, -7, 150), (6, -17.4, 140), (-6, -18.4, 126), (-17, -9, 117), (-16, 8, 113), base + (-2, -3, 3)], 60), 1.3, "Leather", flat=0.35, up=(0.6, 0, -0.7))
    g.buckle((0.5, -19.4, 132.6), (0, -1, 0), (0.7, 0, 0.7), 2.8, 3.4)
    g.gem((M @ np.array((0, 0, 0, 1)))[:3], -ax, 1.8)
    if g.n > 1:
        for s in (-1, 1):
            g.add(g.T, feather(15, 2.6, 0.1), frame((0.2, 1, 0), (M @ np.array((s * 1.0, s * 5.8, 31, 1)))[:3], unit(ax + np.array((s * 0.35, 0.2, 0)))))


@back("Middle", "Bundle of glass floats and corks in a net")
def kBuoys(g):
    g.swell = (1.20, (0, 13.0, 134.0))
    balls = [((0, 21, 139), 7.6), ((-9.4, 19.6, 131.5), 6.0), ((9.2, 19.8, 130), 6.6), ((0.5, 22, 124.5), 6.4), ((-9, 18.8, 143.5), 4.6), ((9.4, 18.8, 143.5), 4.9), ((-7.6, 19, 119.5), 4.6), ((8.4, 19, 118), 4.2)] + ([((0, 20, 150.5), 4.6 + 0.4 * g.n)] if g.n else [])
    for i, (p, r) in enumerate(balls):
        slot = (g.H if g.n and i in (0, 3, 8) else "Ice" if i in (0, 3) else "Teal" if i % 3 == 1 else "Wood" if i % 3 == 2 else "Leather")
        sph = lathe([(r * math.cos(q), r * math.sin(q)) for q in np.linspace(-1.56, 1.56, 19)], 34)
        g.add(slot, sph, move(p), wear=0.5 if slot in ("Wood", "Leather") else 0, cover=0.12, light=lathe([(r * math.cos(q), r * math.sin(q)) for q in np.linspace(-1.56, 1.56, 7)], 11))
        M = move(p) @ turn(g.rng.uniform(0, 90)) @ turn(g.rng.uniform(-35, 35), "x")
        net = "Linen" if not g.n else g.T
        for k in range(4):
            g.add(net, ring(r * 1.025, 0.3, 44, 6), M @ turn(45 * k) @ turn(90, "x"), light=ring(r * 1.03, 0.34, 14, 3), small=k % 2 == 1)
        for z in (-0.45, 0.45):
            g.add(net, ring(r * 1.025 * math.sqrt(1 - z * z), 0.3, 40, 6), M @ move(0, 0, r * z), light=ring(r * 1.03 * math.sqrt(1 - z * z), 0.34, 13, 3))
    for s in (-1, 1):
        g.rope(lane([(s * 6, 18, 114), (s * 14.5, 17, 128), (s * 12, 14, 146), (s * 10, 7, 151.4), (s * 10.5, -6, 151.6), (s * 11, -15.6, 143)], 50), 1.0, "Linen" if g.n < 2 else g.T)
    for i, x in enumerate((-9, -3, 4, 10)):
        g.rope(lane([(x, 20, 116), (x + 1, 21, 110), (x - 0.5, 20.5, 103 - 3 * (i % 2))], 18), 0.55, "Linen")
        g.add(g.T if g.n else "Wood", lathe([(0, -2.4), (1.2, -1.8), (1.4, -0.2), (0.6, 1.2)], 14), move(x - 0.5, 20.5, 103 - 3 * (i % 2)))
    if g.n > 1:
        for s in (-1, 1):
            f = [(0, 0), (5, -4), (8, 1), (13, 1), (8, 5.5), (9, 12), (3.5, 8.5), (0, 13)]
            g.add(g.T, sweep(lane([(s * 6, 19, 150), (s * 13, 21, 156), (s * 12, 22, 165), (s * 6, 22, 168)], 20), [1.1, 0.8, 0.15], 9))


@back("Middle", "Two great fins on a brass spine")
def kFins(g):
    g.add(g.T if g.n else "Brass", sweep(lane([(0, 15.6, 112), (0, 17.6, 126), (0, 17.0, 140), (0, 14.6, 150)], 24), [1.4, 2.0, 2.0, 1.4], 14), light=sweep(lane([(0, 15.6, 112), (0, 17.6, 126), (0, 17.0, 140), (0, 14.6, 150)], 7), [1.4, 2.0, 2.0, 1.4], 7))
    for i in range(6):
        t = i / 5
        g.add("Bone" if g.n < 2 else g.T, lathe([(2.7, -1.1), (3.1, 0), (2.7, 1.1)], 22), frame((0, 0.1 - 0.35 * (t - 0.4), 1), (0, 16.4 + 1.8 * math.sin(math.pi * min(1, t * 0.9 + 0.1)), 114 + 33 * t)), light=lathe([(2.7, -1.1), (3.1, 0), (2.7, 1.1)], 8))
    big = 1 + 0.12 * g.n
    for s in (-1, 1):
        root = [np.array((s * 1.5, 17.6, z)) for z in np.linspace(145, 119, 7)]
        tips = [np.array((s * (6 + 21 * math.sin(math.pi * (0.16 + 0.70 * t))) * big, 21 + 9 * math.sin(math.pi * t) * big, 168 * 1 + 6 * g.n - (62 + 5 * g.n) * t)) for t in np.linspace(0, 1, 7)]
        rays_ = [lane([a, a * 0.55 + b * 0.45 + np.array((s * 0.8, 3.2, 1.2)), b], 18) for a, b in zip(root, tips)]
        for i, r in enumerate(rays_):
            g.add("Bone" if not g.n else g.T, sweep(r, [1.0, 0.65, 0.18], 9), light=sweep(r[::4], [1.0, 0.7, 0.2], 4))
        A = []
        for i in range(6):                                                                        # the skin between the rays, hollow at its edge
            for w in np.linspace(0, 1, 8)[: 8 if i == 5 else 7]:
                p = rays_[i] * (1 - w) + rays_[i + 1] * w
                q = np.linspace(0, 1 - 0.26 * math.sin(math.pi * w) ** 0.8, 18)
                A.append(np.stack([np.interp(q, np.linspace(0, 1, 18), p[:, k]) for k in range(3)], 1) + np.array((0, -0.8 * math.sin(math.pi * w), 0)) * np.linspace(0, 1, 18)[:, None])
        A = np.array(A)
        def web(A):
            n, m = A.shape[:2]
            G = _g(n, m)
            V = np.concatenate([A.reshape(-1, 3), A.reshape(-1, 3) + (0, 0.45, 0)])
            e = np.concatenate([np.arange(m), np.arange(1, n) * m + m - 1, (n - 1) * m + np.arange(m - 2, -1, -1), np.arange(n - 2, 0, -1) * m])
            f = np.roll(e, -1)
            k = n * m
            return _out(V, np.concatenate([G, G[:, ::-1] + k, np.stack([e, e + k, f + k], -1), np.stack([e, f + k, f], -1)][:4]))
        g.add(("Leather", "Cloth", "Starstone")[g.n], web(A), light=web(A[::3, ::4]), wear=0.1, shade=0.85)
        g.cord([(s * 1, 15.4, 124), (s * 10, 12.6, 140), (s * 10, 8, 151), (s * 10.5, -6, 151.5), (s * 11, -15.6, 143)], 1.2, "Leather", 18, flat=0.35, up=(1, 0, 0))
    for i in range(1 + 2 * (g.n > 0)):
        g.gem((0, 20.6, 131 + (0, 9, -8)[i]), (0, 1, 0.1), 1.7 + 0.35 * g.n - 0.3 * (i > 0))


def _g(rows, seg):
    from art4b_armour_kit import _grid
    return _grid(rows, seg, False)


def tank(g, at, r, h, slot, ax=(0, 0, 1), bands_=3):
    M = frame(ax, at, (0, 1, 0))
    prof = [(0, -h - r * 0.55), (r * 0.55, -h - r * 0.46), (r * 0.9, -h - r * 0.16), (r, -h + r * 0.15), (r, h - r * 0.15), (r * 0.9, h + r * 0.16), (r * 0.55, h + r * 0.46), (0, h + r * 0.55)]
    g.add(slot, lathe(prof, 36), M, cover=0.12, light=lathe([prof[0], prof[2], prof[5], prof[7]], 12))
    for z in np.linspace(-h * 0.75, h * 0.75, bands_):
        g.add(g.T, lathe([(r + 0.02, z - 1.1), (r + 0.5, z - 0.85), (r + 0.5, z + 0.85), (r + 0.02, z + 1.1)], 36), M, light=lathe([(r + 0.45, z - 0.95), (r + 0.45, z + 0.95)], 12))
        for i in range(8):
            a = math.tau * i / 8
            g.add("Steel" if g.n < 2 else "Brass", lathe([(0.45, 0), (0.35, 0.35), (0, 0.5)], 7), M @ turn(math.degrees(a)) @ move(r + 0.45, 0, z) @ turn(90, "y"), small=True)
    return M


@back("Heavy", "Two air tanks with a valve wheel and hoses")
def kTwinTanks(g):
    g.swell = (1.25, (0, 13.0, 134.0))
    slot = "Rust" if not g.n else "Brass" if g.n < 2 else "Steel"
    for s in (-1, 1):
        M = tank(g, (s * 7.4, 21.5, 128), 6.4, 13.5, slot)
        top = np.array((s * 7.4, 21.5, 145.2))
        g.add(g.T, lathe([(2.0, -1), (2.0, 1.2), (1.1, 1.6), (1.1, 3.6), (1.7, 3.8), (1.7, 5.2), (0, 5.6)], 18), move(top), light=lathe([(2, -1), (1.1, 1.6), (1.7, 4), (0, 5.6)], 8))
        g.cord([top + (0, 0, 2.6), top + (s * 5.5, -1, 5.0), (s * 15.5, 10, 152), (s * 13, -3, 151.5), (s * 9.5, -14.5, 145.5)], 1.0, "Leather" if g.n < 2 else g.T, 30)
        g.cord([(s * 7.4, 15.4, 120), (s * 10, 12.6, 138), (s * 10, 8, 151), (s * 10.5, -6, 151.5), (s * 11, -15.6, 143)], 1.25, "Leather", 18, flat=0.35, up=(1, 0, 0))
        g.add(g.T, lathe([(3.2, -2.6), (3.6, -1.6), (2.6, 0)], 18), move(s * 7.4, 21.5, 111.6), small=True)
    g.add(g.T, sweep(lane([(-7.4, 21.5, 148), (0, 21.5, 151), (7.4, 21.5, 148)], 13), 0.9, 10), light=sweep(lane([(-7.4, 21.5, 148), (0, 21.5, 151), (7.4, 21.5, 148)], 5), 0.95, 5))
    W = frame((0, 0.75, 0.65), (0, 22.6, 151.6))
    g.add(g.T, ring(3.6, 0.55, 34, 8), W @ move(0, 0, 1.6), light=ring(3.6, 0.6, 12, 4))
    for a in (0, 60, 120):
        g.add(g.T, box((6.8, 0.8, 0.6), 0.15), W @ turn(a) @ move(0, 0, 1.6))
    g.add("Brass", lathe([(0.9, -1), (0.9, 2.4), (0, 2.8)], 12), W)
    g.dial((0, 25.8, 137), (0, 1, 0.35), 3.7 + 0.3 * g.n, (1, 0, 0), slot=g.T if g.n else "Brass")
    if g.n:
        for s in (-1, 1):
            g.add(g.H, lathe([(2.6, 0), (2.0, 0.9), (0, 1.4)], 22), frame((s * 0.35, 1, 0), (s * 9.6, 27.4, 122)), wear=0, light=lathe([(2.6, 0), (0, 1.4)], 9))
            g.add(g.T, ring(2.8, 0.5, 28, 7), frame((s * 0.35, 1, 0), (s * 9.6, 27.5, 122)), light=ring(2.8, 0.55, 10, 4))
    if g.n > 1:
        tank(g, (0, 27.2, 124), 3.6, 9, g.H, bands_=3)
        for s in (-1, 1):
            g.add(g.T, sweep(lane([(s * 12, 24, 143), (s * 17, 27, 149), (s * 18, 28, 158)], 13), [1.3, 0.9, 0.12], 9))


@back("Heavy", "Small furnace with a chimney, its door aglow")
def kBoiler(g):
    g.swell = (1.25, (0, 13.0, 134.0))
    slot = "Rust" if not g.n else "Brass" if g.n < 2 else "Steel"
    c = Clay((-17, 8, 104), (17, 42, 154), 0.42)
    mid = np.array((0, 22.5, 127.0))
    c.add(turned([(8.4, -17), (10.2, -15.5), (10.8, -6), (10.8, 8), (9.8, 13), (7.0, 16.8), (3.6, 18.4)], mid, None, 0.86))
    c.push(lambda x, y, z: 0.12 * noise(x, y, z, 4, 2))
    g.skin(slot, c, 20000, 1900, cover=0.15)
    g.skin(g.T, inlay(c, lambda x, y, z: np.min([np.abs(z - q) - 1.1 for q in (113, 121.5, 139)], 0), 0.5), 11000, 1100)
    for z in (113, 139):
        g.rivets(c, [(math.sin(a) * 14, 22.5 + math.cos(a) * 13, z) for a in np.linspace(0, math.tau, 17)[:-1]], 0.6, "Brass" if g.n != 1 else "Steel")
    g.add(g.H if g.n else "Amber", box((8.0, 1.0, 5.6), 0.2), move(0, 32.0, 117.0), wear=0)
    g.add(g.T, box((10.0, 1.2, 1.2), 0.3), move(0, 32.4, 120.4))
    g.add(g.T, box((10.0, 1.2, 1.2), 0.3), move(0, 32.4, 113.6))
    for x in (-4.6, -2.3, 0, 2.3, 4.6):
        g.add(g.T, box((0.8, 1.0, 7.2), 0.2), move(x, 32.6, 117))
    g.dial((0, 32.2, 131), (0, 1, 0.1), 3.9 + 0.3 * g.n, (1, 0, 0), slot=g.T if g.n else "Brass")
    high = 9 + 3 * g.n
    for s in ((1,) if g.n < 2 else (-1, 1)):                                                        # chimneys
        q = np.array((s * 5.6, 25, 142.5))
        g.add(g.T if g.n else "Rust", lathe([(2.4, 0), (2.4, high), (3.2, high + 0.6), (3.4, high + 3.0), (2.6, high + 3.0), (2.4, high + 1.6)], 26), move(q), light=lathe([(2.4, 0), (2.4, high), (3.4, high + 3), (0, high + 1.8)], 9))
        g.add(g.H if g.n else "Basalt", lathe([(2.4, high + 1.8), (0, high + 2.2)], 18), move(q), wear=0)
        for z in (2.0, high - 1.5):
            g.add("Brass", ring(2.55, 0.42, 26, 7), move(q + (0, 0, z)), light=ring(2.55, 0.5, 9, 3))
    for s in (-1, 1):
        g.cord([(s * 10.6, 22, 121), (s * 15.5, 21, 121), (s * 15.8, 20, 136), (s * 14.5, 14, 149), (s * 13, -2, 151), (s * 10, -14.6, 145)], 1.05, "Brass" if g.n < 2 else g.T, 34)
        g.cord([(s * 8, 14.4, 114), (s * 9.5, 12.6, 138), (s * 9.6, 8, 151), (s * 10, -6, 151.5), (s * 10.5, -15.6, 141)], 1.2, "Leather", 18, flat=0.35, up=(1, 0, 0))
    if g.n:
        for s in (-1, 1):
            q = frame((s, 0.35, 0), (s * 10.8, 24, 130), (0, 0, 1))
            g.add(g.T, cog(3.6, 12, 1.1), q @ move(0, 0, 0.4), light=cog(3.6, 7, 1.1))
            g.gem(q[:3, 3] + q[:3, 2] * 1.0, q[:3, 2], 1.3 + 0.25 * g.n)
    if g.n > 1:
        g.add(g.T, ring(13.2, 0.6, 64, 8, 0.9), move(0, 22.5, 134) @ turn(-14, "x"), light=ring(13.2, 0.65, 22, 4, 0.9))
