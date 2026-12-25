"""Twelve shoulders (left side; the right one is the mirror) and ten chests for the armour of round four."""
from art4b_armour_kit import *  # noqa: F401,F403
from art4b_armour_kit import np, math
from art4b_armour_heads import both, barnacles

ARM = tuple(float(x) for x in J["upperarm_l"])
BREAST = tuple(float(x) for x in J["spine_04"])
S = np.array((20.0, 2.0, 144.5))                               # middle of the shoulder ball
OUT = unit((0.86, -0.05, 0.52))                                # the way a shoulder piece looks
ROWS = {}


def row(weight, kind, bone, at, **say):
    def keep(fn):
        ROWS[kind + fn.__name__] = dict(make=fn, weight=weight, kind=kind, bone=bone, at=at, **say)
        return fn
    return keep


shoulder = lambda w, say: row(w, "Shoulder", "upperarm_l", ARM, say=say)
chest = lambda w, say: row(w, "Chest", "spine_04", BREAST, say=say)
LO, HI = (3, -20, 116), (50, 26, 176)


def pad(rx=11.0, ry=12.0, rz=11.0, low=138.0, thick=1.3, h=0.34, tip=0.0, lean=0.35, inner=6.5):
    """A cap over the shoulder ball, open below and towards the neck. Returns (clay, cut)."""
    c = Clay(LO, HI, h)
    c.add(egg(S + (1.0, 0, 0), (rx, ry, rz), (0, 24, 0)))
    if tip:
        c.add(cone(S + (5, 0, 4), S + (5 + tip * 0.8, 0, 4 + tip * 0.55), 6.5, 1.2), 5)
    c.shell(thick)

    def cut(x, y, z):
        return np.maximum(low - (x - 20) * lean - z + 0.012 * (y - 2) ** 2, inner + 0.03 * (y - 2) ** 2 - x)
    c.both(cut)
    return c, cut


def seams(c, at=6.6, step=0.34, dents=0.15, scale=3.4):
    """Breaks the bald ball of a pad: two plates lap over a middle one, and all of it is beaten."""
    c.push(lambda x, y, z: step * step01(at - 0.25, at + 0.25, np.abs(y - 2)) - 0.22 * np.exp(-((np.abs(y - 2) - at + 0.35) / 0.22) ** 2) + dents * noise(x, y, z, scale, 4) + 0.6 * dents * noise(x, y, z, scale * 0.45, 8))


def studs(g, c, at=6.6, slot="Steel", r=0.62, n=7, low=20, high=165):
    """Rivets along both laps, shot at the plate from outside."""
    for s in (-1, 1):
        for a in np.radians(np.linspace(low, high, n)):
            d = np.array((math.cos(a), 0.0, math.sin(a)))
            p, _ = cast(c, [S + (0, s * (at + 1.35), 0) + d * 24], -d)
            if c.sample(p)[0] < 0.4:
                g.rivets(c, p, r, slot, small=False)


def strap(g, y0=-9.5, y1=12.0):
    """A leather strap that holds a shoulder piece under the arm's root."""
    g.cord([(16, y0, 141), (14.5, y0 - 1.5, 135), (15.5, y0, 129.5)], 1.1, "Leather", 9, flat=0.3, up=(0, 1, 0))


@shoulder("Light", "Mooring rope coiled over the shoulder and lashed down, a boat hook on its end")
def Rope(g):
    c, cut = pad(10.4, 11.4, 10.0, 139, 1.0)
    g.skin("Leather", c, 12000, 1200, wear=0.8, shade=0.7)
    M = frame(OUT, S + OUT * 0.6, (0, -1, 0))
    r = 2.25
    flat_ = np.diag([1.06, 1, 1, 1])
    turns = ((74, 0.50), (49.5, 1.0), (25, 0.66))                                                  # how far down from the middle each turn lies, its tone
    for i, (deg, tone) in enumerate(turns):
        t = np.linspace(0, math.tau, 91)[:-1] + 0.5 * i
        R, h = 12.4 * math.sin(math.radians(deg)), 12.4 * math.cos(math.radians(deg))
        P = (np.c_[np.cos(t) * R, np.sin(t) * R, np.full(90, h) + 0.25 * np.sin(3 * t), np.ones(90)] @ (M @ flat_).T)[:, :3]
        long_ = float(np.linalg.norm(np.roll(P, -1, 0) - P, axis=1).sum())
        whole = 360 / 3 * round(long_ * 30.0 / 120)                                                 # the strands have to meet again
        g.add("Linen" if g.n < 2 or i == 1 else g.T, sweep(P, r, 18, 3, 0.50, whole / long_, closed=True), light=sweep(P[::2], r, 9, 3, 0.45, 120 * round(long_ * 17.0 / 120) / long_, closed=True), shade=tone * 1.25, cover=0.10 + 0.25 * (i != 1), wear=0.7)
    for k in range(5):                                                                              # lashings
        a = math.radians(72 * k + 20)
        arc_ = []
        for deg in np.linspace(86, 12, 12):
            q = 12.4 + r + 0.45 + 0.55 * math.cos(math.radians((deg - 25) * 360 / 24.5)) - 0.35
            arc_.append((M @ flat_ @ np.array((math.cos(a) * q * math.sin(math.radians(deg)), math.sin(a) * q * math.sin(math.radians(deg)), q * math.cos(math.radians(deg)), 1)))[:3])
        for off in (-0.55, 0.55):
            side = M[:3, :3] @ np.array((-math.sin(a), math.cos(a), 0)) * off
            g.cord(np.array(arc_) + side, 0.52, g.T if g.n else "Leather", up=tuple(OUT), small=off > 0)
    top = M @ move(0, 0, 12.6)
    g.add(g.T if g.n else "Brass", lathe([(4.4, -0.8), (4.6, 0.7), (3.9, 1.5), (3.2, 1.2), (0, 1.2)], 32), top, light=lathe([(4.4, -0.8), (4.4, 1.0), (0, 1.2)], 11))
    g.gem((top @ np.array((0, 0, 1.2, 1)))[:3], OUT, 2.0 + 0.4 * g.n)
    tail = [S + (3, -14.0, 1), S + (4, -15.6, -6), S + (4, -14.8, -13), S + (4.5, -14.0, -17)]
    g.rope(lane(tail, 34), 1.15, "Linen", shade=0.95, cover=0.2)
    e = np.array(tail[-1], float)
    g.add(g.T if g.n else "Steel", lathe([(1.0, -2.0), (1.7, -1.6), (1.7, 0.8), (1.0, 1.4)], 16), move(e), light=lathe([(1.5, -2.0), (1.5, 1.2)], 7))
    hook = [e + (0, 0, -1.6), e + (0.3, 0, -4.4), e + (2.6, 0, -8.0), e + (0.6, 0, -11.4), e + (-3.4, 0, -10.4), e + (-4.2, 0, -7.2)]
    g.add(g.T if g.n else "Steel", sweep(lane(hook, 22), [0.95, 1.0, 1.15, 1.15, 0.8, 0.12], 12), light=sweep(lane(hook, 8), [0.95, 1.15, 0.8, 0.15], 6))
    if g.n > 1:
        for i in range(8):
            t = math.tau * (i + 0.5) / 8
            d = M[:3, :3] @ np.array((math.cos(t), math.sin(t), 0.35))
            g.add(g.T, lathe([(1.3, 0), (0.9, 2.6), (0, 7.0)], 9), frame(d, S + OUT * 2.4 + d * 13.0))


def bent(A, thick):
    """A plate from a grid of points (rows, columns, 3); its upper side is where rows x columns look."""
    A = np.asarray(A, float)
    rows, s = A.shape[:2]
    n = rows * s
    N = np.cross(np.gradient(A, axis=0), np.gradient(A, axis=1))
    N /= np.maximum(np.linalg.norm(N, axis=-1, keepdims=True), 1e-9)
    j, i = np.meshgrid(np.arange(rows - 1), np.arange(s - 1), indexing="ij")
    a, b, c, d = (j * s + i).ravel(), ((j + 1) * s + i).ravel(), ((j + 1) * s + i + 1).ravel(), (j * s + i + 1).ravel()
    G = np.concatenate([np.stack([a, b, c], -1), np.stack([a, c, d], -1)])
    loop = np.concatenate([np.arange(s), np.arange(1, rows) * s + s - 1, (rows - 1) * s + np.arange(s - 2, -1, -1), np.arange(rows - 2, 0, -1) * s])
    p, q = loop, np.roll(loop, -1)
    rim = np.concatenate([np.stack([p, q, q + n], -1), np.stack([p, q + n, p + n], -1)])
    return np.concatenate([A.reshape(-1, 3), (A - N * thick).reshape(-1, 3)]), np.concatenate([G, G[:, ::-1] + n, rim])


@shoulder("Light", "An open book laid over the shoulder like a roof, its leaves showing below the boards")
def Pages(g):
    c, cut = pad(10.4, 11.4, 10.2, 139, 1.0)
    g.skin("Leather", c, 9000, 900, shade=0.6)
    rng = g.rng
    along, up, Y = unit((0.90, 0, -0.44)), unit((0.44, 0, 0.90)), np.array((0, 1.0, 0))
    O = S + (-0.5, -0.5, -0.4)

    def at(u, deg, r):
        """u along the spine from the neck outwards, degrees down from the ridge (front is negative), distance from the arm's root."""
        w = np.radians(deg)
        r = r * (1 + 0.10 * np.abs(np.asarray(deg) / 90.0) ** 3)
        return O + along * np.asarray(u)[..., None] + (up * np.cos(w)[..., None] + Y * np.sin(w)[..., None]) * np.asarray(r)[..., None]

    def board(s, u0, u1, d0, d1, r, thick, nu, nv, curl=0.0, wave=0.0, seed=0.0):
        d, u = np.meshgrid(np.linspace(d0, d1, nv) * s, np.linspace(u0, u1, nu), indexing="ij")
        q = np.linspace(0, 1, nv)[:, None]
        R = r + curl * q ** 4 + wave * q * np.sin(u * 0.8 + seed)
        A = at(u, d, R)
        return bent(A if s < 0 else A[:, ::-1], thick)
    cover = "Cloth"
    for s in (-1, 1):
        g.add(cover, board(s, -8.6, 13.6, 3, 69, 14.6, 1.0, 26, 30), light=board(s, -8.6, 13.6, 3, 69, 14.6, 1.0, 4, 9), shade=1.0, wear=0.9)
        for k in range(7 if g.n < 2 else 8):                                                          # leaves, each a little longer or shorter than the last
            u0, u1, end = -7.4 + rng.uniform(-0.5, 0.3), 12.4 + rng.uniform(-0.5, 0.5), 78 + 4.6 * k + rng.uniform(-3, 5)
            curl = rng.uniform(0.2, 1.0) + (2.0 * (k - 2) / 5 if k > 3 else 0)
            args = (s, u0, u1, 6, end, 13.5 - 0.30 * k + (0.9 if k == 7 else 0), 0.16)
            g.add("Paper", board(*args, 16, 22, curl, 0.25, k), light=board(*args, 4, 7, curl, 0.25, k), shade=0.95 + 0.35 * (k % 2), cover=0.05 + 0.25 * rng.random(), wear=0.2, small=k in (1, 3, 5))
        for u in (-8.8, 11.1):                                                                       # metal corners
            for deg in (4, 57):
                g.add(g.T, board(s, u, u + 2.7, deg, deg + 12.5, 15.0, 1.7, 6, 6), light=board(s, u, u + 2.7, deg, deg + 12.5, 15.0, 1.7, 2, 3))
        ring_ = [at(np.array(2.5 + 5.4 * math.cos(t)), np.array(s * (37 + 21 * math.sin(t))), np.array(14.8)) for t in np.linspace(0, math.tau, 40)[:-1]]
        g.add(g.T, sweep(ring_, 0.42, 8, closed=True), light=sweep(ring_[::3], 0.45, 4, closed=True))
        mid = at(np.array(2.5), np.array(37.0 * s), np.array(14.8))
        out = unit(at(np.array(2.5), np.array(37.0 * s), np.array(16.0)) - mid)
        if g.n:
            g.add(g.T, star(3.7 + 0.5 * g.n, 8, 1.0), frame(out, mid, tuple(along)))
        g.gem(mid + out * (0.6 if g.n else 0.0), out, 1.5 + 0.3 * g.n)
    back = [at(np.array(u), np.array(0.0), np.array(14.6)) for u in np.linspace(-8.8, 13.8, 12)]
    g.add(cover, sweep(back, 2.1, 16, flat=1.35, up=tuple(up)), light=sweep(back[::4], 2.1, 7, flat=1.35, up=tuple(up)), shade=0.85, wear=1.0)
    for u in (-6.0, -0.5, 5.5, 11.0):                                                                # raised bands on the spine
        arc_ = [at(np.array(u), np.array(float(d)), np.array(14.7 + 2.0 * math.cos(math.radians(d * 6.4)) ** 2)) for d in np.linspace(-13, 13, 13)]
        g.add(g.T if g.n else "Leather", sweep(arc_, 0.62, 8, up=tuple(along)), light=sweep(arc_[::3], 0.65, 4, up=tuple(along)))
    mark = [at(np.array(13.0), np.array(-10.0), np.array(14.2)), at(np.array(15.2), np.array(-30.0), np.array(14.6)), at(np.array(15.4), np.array(-62.0), np.array(15.4)), at(np.array(14.6), np.array(-86.0), np.array(17.4)), at(np.array(15.2), np.array(-106.0), np.array(19.6))]
    g.cord(mark, 1.15, g.T if g.n > 1 else "Linen", 22, flat=0.14, up=tuple(along))
    if g.n:                                                                                         # quills stuck behind the spine
        for i in range(1 + g.n):
            g.add("Fur" if g.n < 2 else g.T, feather(17 - 2.5 * i, 2.5, 0.22, cut=0.3), frame((0.4, 0.3 - 0.5 * i, 0.7), back[2 + 2 * i] + up * 1.4, (0.35 + 0.2 * i, 0.75 - 0.45 * i, 0.62)))
    if g.n > 1:                                                                                     # leaves that lift off and glowing lines on them
        for i, (u, deg, turn_) in enumerate(((9, -58, 20), (1, -74, -14), (8, 60, -18))):
            p = at(np.array(float(u)), np.array(float(deg)), np.array(20.5))
            W = frame(unit(p - O - along * u), p) @ turn(turn_ + 90 * i)
            uu, vv = np.meshgrid(np.linspace(-3.6, 3.6, 9), np.linspace(-2.8, 2.8, 7), indexing="ij")
            A = np.stack([uu, vv, 0.045 * uu ** 2 + 0.5 * np.sin(vv * 0.9)], -1)
            g.add("Paper", bent(A, 0.16), W, shade=1.3, wear=0)
            for l in range(3):
                g.add(g.H, box((4.2 - (l == 2), 0.36, 0.14), 0.04), W @ move(0, -1.5 + 1.5 * l, 0.22 + 0.5 * math.sin((-1.5 + 1.5 * l) * 0.9)), small=True, wear=0)


@shoulder("Light", "Gull feathers in three rows under a small clasp")
def Feather(g):
    c, cut = pad(10.2, 11.2, 10.0, 140, 1.0)
    g.skin("Leather", c, 8000, 900)
    M = frame(OUT, S)
    for k in range(3 + (g.n > 0)):
        n = 15 - 3 * k
        for i in range(n):
            a = 360 * (i + 0.5 * (k % 2)) / n
            W = M @ turn(a) @ turn(68 - 19 * k, "y") @ move(0, 0, 11.2 + 0.5 * k)
            low = 0.5 - 0.5 * math.cos(math.radians(a - 180))
            slot = ("Fur", "Linen", "Fur", "Bone")[k] if g.n < 2 else (g.T, "Fur", g.T, "Fur")[k]
            g.add(slot, feather(10.5 - 1.4 * k + 5.0 * low * (k < 2), 2.5, 0.22, cut=0.12 * (i % 3)), W, shade=0.55 + 0.3 * g.rng.random(), light=feather(10.5 - 1.4 * k + 5.0 * low * (k < 2), 2.7, 0.22, 5, 2), small=False)
    top = M @ move(0, 0, 12.2)
    g.add(g.T, lathe([(3.6, -0.6), (3.8, 0.5), (2.4, 1.3), (0, 1.5)], 26), top, light=lathe([(3.6, -0.6), (3.6, 0.5), (0, 1.5)], 9))
    g.gem((top @ np.array((0, 0, 1.3, 1)))[:3], OUT, 1.7 + 0.3 * g.n)
    if g.n:
        for i in range(3 + g.n):                                                                  # long quills that stand up behind
            g.add("Fur" if g.n < 2 else g.T, feather(16 + 2 * g.n - 2.2 * i, 2.1, 0.12), frame((0.3 - 0.1 * i, -0.8, 0.5), (top @ np.array((1.5, 1.0 + 0.8 * i, 0.4, 1)))[:3], (0.55 + 0.12 * i, 0.55 - 0.1 * i, 0.75 - 0.17 * i)))
    if g.n > 1:
        g.chain(lane([S + (-6, -10.5, 6), S + (2, -13.4, 0), S + (9, -11, -2)], 20), 0.8, g.T)


@shoulder("Light", "Three candles on a waxed leather cap")
def Candle(g):
    c, cut = pad(11.0, 12.0, 10.6, 137, 1.2)
    c.push(lambda x, y, z: 0.12 * noise(x, y, z, 2.4))
    g.skin("Leather", c, 14000, 1400)
    g.skin(g.T if g.n else "Linen", edging(c, cut, 1.5, 0.4), 8000, 700)
    w = c.copy()                                                                                  # the wax that ran
    w.f = np.maximum(c.f - 0.7, -(c.f + 0.5))

    def run(x, y, z):
        a = np.arctan2(y - S[1], x - S[0] + 4)
        low = 149.5 - 5.5 * np.maximum(0, np.sin(a * 5 + 1.2)) ** 3 - 3.0 * np.maximum(0, np.sin(a * 9 - 0.4)) ** 4
        return low - z
    w.both(run)
    g.skin("Bone", w, 12000, 1100, wear=0.2, shade=0.75, cover=0.15)
    spots = [(S + (2.5, -5.6, 8.6), 7.0), (S + (3.0, 0.4, 9.8), 9.5), (S + (2.0, 6.2, 8.2), 5.6)]
    if g.n > 1:
        spots += [(S + (8.4, -2.8, 5.6), 5.0), (S + (8.0, 4.0, 5.4), 4.2)]
    for i, (p, high) in enumerate(spots):
        g.candle(p, high + g.n * 0.8, 1.7 + (0.4 if i == 1 else 0))
    if g.n:
        way = lane([S + (4.5, -11.0, 5.2), S + (9.8, -6, 5.6), S + (11.8, 0, 5.2), S + (9.8, 6, 5.6), S + (4.5, 11.4, 5.2)], 30)
        g.cord(way + (0, 0, 2.6), 0.45, g.T, up=(0, 0, 1))
        for i in (2, 9, 15, 21, 28):
            g.cord([way[i] - (0.6, 0, 1.4), way[i] + (0, 0, 2.6)], 0.36, g.T, small=True)
    g.gem(S + (12.0, 0, 1.6), (1, 0, 0.3), 1.3 + 0.3 * g.n)


@shoulder("Middle", "A great chambered shell, its lip to the front")
def Nautilus(g):
    c = Clay((-2, -22, 126), (46, 30, 176), 0.36)
    M = frame((0.60, -0.22, 0.77), S + OUT * 5.2, (0.1, -1, 0.1))
    turns_ = 2.35
    pts, rad = [], []
    for i in range(66):
        t = i / 65
        a = -t * turns_ * math.tau + 0.5
        k = math.exp(-1.02 * (t * turns_))
        r = 10.4 * k
        pts.append((M @ np.array((math.cos(a) * r, math.sin(a) * r, 1.6 * t * 1.4, 1)))[:3])
        rad.append(8.2 * k)
    c.add(path(pts, rad), 0.6)
    mouth, ahead = np.array(pts[0]), unit(np.array(pts[0]) - pts[2])
    c.cut(egg(mouth + ahead * 4.0, (7.4, 7.4, 7.4)), 1.0)

    def ribs(x, y, z):
        u, v, w = local(M, x, y, z)
        a, r = np.arctan2(v, u), np.sqrt(u * u + v * v) + 0.5
        return 0.30 * np.sin(a * 11 + np.log(r) * 9.0) ** 3 * step01(2, 6, r)
    c.push(ribs)
    cl = lambda x, y, z: 131 - z
    c.both(cl)
    g.skin("Shell", c, 34000, 3000, wear=0.6, shade=0.72, cover=lambda x, y, z: 0.35 * step01(0.2, 0.9, np.sin(np.arctan2(local(M, x, y, z)[1], local(M, x, y, z)[0]) * 11 + 1.0)))

    def spiral(x, y, z):
        u, v, w = local(M, x, y, z)
        a, r = np.arctan2(v, u), np.sqrt(u * u + v * v) + 0.3
        q = (np.log(r) * math.tau / 1.02 + a) / math.tau
        return (np.abs((q + 0.5) % 1 - 0.5) - 0.05) * r
    if g.n:
        g.skin(g.T, inlay(c, both(spiral, lambda x, y, z: 6.2 - local(M, x, y, z)[2] if g.n < 2 else 5.0 - local(M, x, y, z)[2]), 0.3), 14000, 1100)
    p, q = pad(10.2, 11.2, 9.8, 137, 1.0)
    g.skin("Leather", p, 7000, 700)
    g.skin(g.T, edging(p, q, 1.6, 0.5), 7000, 700)
    g.gem((M @ np.array((0.2, 0.0, 6.8, 1)))[:3], M[:3, 2], 1.5 + 0.35 * g.n)
    if g.n > 1:
        for i in range(5):                                                                        # spines on the back of the coil
            a = 0.2 - i * 0.62
            k = math.exp(-1.02 * ((0.5 - a) / math.tau))
            d = np.array((math.cos(a), math.sin(a), 0.1))
            at = (M @ np.append(d * (10.4 + 8.0) * k, 1))[:3]
            g.add(g.T, lathe([(1.3, -1.2), (0.9, 1.6), (0, 6.5 * k + 1.5)], 10), frame(M[:3, :3] @ d, at))


@shoulder("Middle", "Overlapping bands of steel with rolled edges")
def Lames(g):
    slot = "Steel"
    base, cut_ = pad(10.5, 11.9, 10.5, 135.5, 1.0)                                                # leather that closes the gaps between the bands
    g.skin("Leather", base, 6000, 600, shade=0.7)
    for i in range(4 + (g.n > 1)):
        c = Clay(LO, HI, 0.34)
        k = 1 + 0.055 * i
        c.add(egg(S + (0.8, 0, 0), (10.4 * k, 11.8 * k, 10.6 * k), (0, 24, 0)))
        c.shell(1.0)
        deg = 60 - 27 * i                                                                         # each band lies round the arm's root, lower and lower
        d0, d1 = math.radians(deg + 16), math.radians(deg - 17)

        def band(x, y, z, d0=d0, d1=d1):
            u, v = x - 11.5, z - 142.5
            a = np.arctan2(v, u)
            r = np.sqrt(u * u + v * v)
            bow = 0.006 * (y - 2) ** 2
            return np.maximum((a - d0) * r, (d1 - a) * r - bow)
        c.both(both(band, lambda x, y, z: np.abs(y - 2) - (10.9 + 0.25 * i)))                             # open at front and back, where all bands would run into one point
        g.skin(slot, c, 8000, 750)
        low = lambda x, y, z, d1=d1: ((d1 - np.arctan2(z - 142.5, x - 11.5)) * np.sqrt((x - 11.5) ** 2 + (z - 142.5) ** 2) - 0.006 * (y - 2) ** 2)
        g.skin(g.T if g.n else slot, edging(c, low, 0.9 + 0.35 * g.n, 0.42), 5000, 420)
        for y in (-6.4, 10.4):
            mid = (d0 + d1) / 2
            g.rivets(c, [(11.5 + math.cos(mid) * 14, y, 142.5 + math.sin(mid) * 14)], 0.75, "Brass", way=None)
    if g.n:
        g.gem(S + (3.0, -0.5, 12.0), (0.25, 0, 1), 1.7 + 0.35 * g.n)
        n = Clay(LO, HI, 0.34)                                                                    # a guard that stands up beside the neck
        n.add(egg(S + (0, 0, 1), (12.0, 13.0, 15.5), (0, 8, 0)))
        n.shell(1.1)
        n.both(lambda x, y, z: np.maximum(np.maximum(150.5 - z, np.abs(x - 13.4) - 2.3), np.abs(y - 2) - 10.5 + 0.5 * np.maximum(z - 153, 0)))
        g.skin(g.T, n, 7000, 700)
    if g.n > 1:
        for i in range(3):
            d = unit((0.8 - 0.25 * i, 0.0, 0.35 + 0.35 * i))
            g.add(g.T, sweep(lane([S + d * 10.5, S + d * 15.5 + (0, 1, 1), S + d * 19 + (0, 3, 4 - i)], 10), [1.7, 1.1, 0.1], 10, flat=0.55))


@shoulder("Middle", "An instrument dial strapped on, its hand still moving")
def Dial(g):
    c, cut = pad(10.6, 11.8, 10.4, 137, 1.2)
    seams(c, 6.8, 0.42, 0.13, 4.5)
    g.skin("Leather", c, 16000, 1500, wear=1.2)
    studs(g, c, 6.8, "Brass", 0.6, 8, 15, 160)
    g.skin(g.T, edging(c, cut, 1.7, 0.5), 8000, 800)
    r = 8.6 + 0.5 * g.n
    at = S + OUT * 10.2
    g.dial(at, OUT, r, (0, -1, 0.2), slot=g.T if g.n else "Brass", ticks=24 if g.n else 12)
    M = frame(OUT, at, (0, -1, 0.2))
    if g.n:
        for i in range(24):
            g.add(g.T, box((1.1, 0.9, 1.0), 0.15), M @ turn(15 * i) @ move(r * 1.16, 0, 0.9), small=i % 2 == 1)
        g.gem((M @ np.array((0, 0, r * 0.25, 1)))[:3], OUT, 1.3)
    if g.n > 1:
        g.add(g.T, ring(r * 1.42, 0.5, 64, 8), M @ turn(24, "x") @ move(0, 0, 1.6))
        g.add(g.T, ring(r * 1.42, 0.4, 64, 8), M @ turn(-28, "y") @ move(0, 0, 1.6))
        for t in (0.6, 3.4):
            p = (M @ turn(24, "x") @ np.array((math.cos(t) * r * 1.42, math.sin(t) * r * 1.42, 1.6, 1)))[:3]
            g.add(g.H, lathe([(1.3 * math.cos(q), 1.3 * math.sin(q)) for q in np.linspace(-1.5, 1.5, 9)], 14), move(p), wear=0)
    for i, y in enumerate((-10.2, 12.6)):
        g.cord([S + (2, y, 4), S + (5.5, y * 1.02, -3), S + (6, y * 0.92, -10)], 1.2, "Leather", 9, flat=0.3, up=(0, 1, 0))
        g.buckle(S + (5.6, y * 1.06 + (-0.9 if i == 0 else 0.4), -3.5), (0, -1 if i == 0 else 1, 0), (1, 0, 0.2), 2.4, 2.8, "Brass")
    g.add("Brass", lathe([(1.3, 0), (1.3, 1.6), (0.7, 2.0), (0.7, 3.4), (1.5, 3.8), (1.5, 4.8), (0, 5.2)], 14), frame((0.1, 0, 1), S + (-2.4, -1, 9.4)))


@shoulder("Middle", "Floats of blown glass and cork, held by a net")
def Floats(g):
    c, cut = pad(10.0, 11.0, 9.6, 138, 1.0)
    g.skin("Leather", c, 7000, 800)
    balls = [(S + (6.2, -1.0, 7.6), 6.6 + 0.4 * g.n), (S + (4.0, -10.0, 3.4), 4.6), (S + (3.8, 9.4, 3.8), 4.9), (S + (12.4, -5.6, -0.6), 3.7), (S + (12.6, 4.6, -0.4), 4.0)] + ([(S + (-2.6, -4.2, 11.4), 3.4), (S + (-2.0, 6.0, 11.2), 3.1)] if g.n else [])
    for i, (p, r) in enumerate(balls):
        slot = "Ice" if i == 0 and g.n < 2 else g.H if i in (0, 3, 5) and g.n else "Wood" if i % 2 else "Teal"
        prof = [(r * math.cos(q), r * math.sin(q)) for q in np.linspace(-1.56, 1.56, 18)]
        g.add(slot, lathe(prof, 32), move(p), wear=0.6 if slot == "Wood" else 0, cover=0.1, light=lathe([(r * math.cos(q), r * math.sin(q)) for q in np.linspace(-1.56, 1.56, 7)], 11))
        M = move(p) @ turn(g.rng.uniform(0, 90), "z") @ turn(g.rng.uniform(-30, 30), "x")
        net = "Linen" if g.n < 1 else g.T
        for k in range(3):
            g.add(net, ring(r * 1.03, 0.3, 40, 7), M @ turn(60 * k, "z") @ turn(90, "x"), light=ring(r * 1.04, 0.34, 14, 3), small=k == 2 and i > 0)
        g.add(net, ring(r * 1.03, 0.3, 40, 7), M, light=ring(r * 1.04, 0.34, 14, 3))
        g.add(g.T, lathe([(1.2, r * 0.96), (1.0, r + 0.8), (0, r + 1.3)], 12), M, small=i > 2)
    way = lane([S + (0, -14.0, -2), S + (9, -12, -5), S + (16, -1, -6), S + (10, 11, -4.6), S + (0, 13.4, -2)], 44)
    g.rope(way, 0.95, "Linen" if g.n < 2 else g.T)
    for i in range(5):
        p = way[5 + 8 * i]
        g.rope(lane([p, p + (0.8, 0, -4), p + (0.4, 0.4, -7 - 2 * (i % 2))], 12), 0.5, "Linen", small=True)
        g.add(g.T, lathe([(0, -1.6), (0.9, -1.0), (0.7, 0.4), (0.3, 1.0)], 10), move(p + (0.4, 0.4, -7 - 2 * (i % 2))))


@shoulder("Heavy", "Half a ship's bell over the arm")
def Bell(g):
    c = Clay((-2, -24, 118), (52, 28, 178), 0.4)
    M = frame((0.50, 0, 0.87), S + (5.0, 0, -3.5), (0, -1, 0))
    big = 1 + 0.04 * g.n
    prof = [(17.4, -7.5), (17.2, -6.0), (14.6, -3.4), (12.9, 1.5), (12.0, 6.6), (10.2, 11.2), (7.0, 14.0), (0.5, 15.2)]
    c.add(turned([(r * big, z * big) for r, z in prof], M[:3, 3], to3(M), 1.0))
    c.push(lambda x, y, z: 0.12 * noise(x, y, z, 3))
    for zz, a, w in ((-1.6, 0.5, 0.4), (0.2, 0.4, 0.3), (9.4, 0.45, 0.4)):
        c.push(lambda x, y, z: a * np.exp(-((local(M, x, y, z)[2] - zz) / w) ** 2))
    c.shell(1.7)
    cut = lambda x, y, z: 8.5 - 0.42 * (z - 146) * (z < 146) + 0.016 * (y - 2) ** 2 - x
    c.both(cut)
    g.skin("Brass" if g.n < 2 else "Steel", c, 30000, 2600, cover=0.25)
    lip = lambda x, y, z: local(M, x, y, z)[2] + 4.6 * big
    g.skin(g.T, inlay(c, lip, 0.4), 12000, 1000)
    if g.n:
        def wave(x, y, z):
            u, v, w = local(M, x, y, z)
            return np.maximum(waves(np.arctan2(v, u) * 13, w - 4.0, 6.8, 1.2, 0.34), np.abs(w - 4) - 3)
        g.skin(g.T if g.n < 2 else g.H, inlay(c, wave, 0.3), 12000, 800, wear=0.4)
    tip = (M @ np.array((0, 0, 15.0 * big, 1)))[:3]
    g.add(g.T, lathe([(3.2, -0.8), (3.2, 0.6), (1.5, 1.6), (1.4, 2.8), (2.4, 3.8), (2.0, 5.4), (0, 6.2)], 24), frame(M[:3, 2], tip), light=lathe([(3.2, -0.8), (1.4, 2.0), (2.4, 3.8), (0, 6.2)], 9))
    if g.n:
        g.gem(tip + M[:3, 2] * 5.6, M[:3, 2], 1.7, high=1.2)
    if g.n > 1:
        for a in (-60, -20, 20, 60):
            m = M @ turn(a + 90)
            g.add(g.T, sweep(lane([(16.6 * big, 0, -5), (21, 0, -3.5), (24, 0, 2.5)], 9), [1.6, 1.1, 0.1], 9), m)
    g.rivets(c, [(M @ np.array((math.cos(t) * 17, math.sin(t) * 17, -5.8, 1)))[:3] for t in np.linspace(-1.3 + math.pi / 2, 1.3 + math.pi / 2, 9)], 0.7, "Brass" if g.n else None)


@shoulder("Heavy", "Fluted plate, fanned like a scallop")
def Fluted(g):
    c = Clay((0, -26, 118), (52, 30, 176), 0.4)
    M = frame((0.80, 0, 0.60), S + (0.5, 0, -0.5), (0.6, 0, -0.8))                                  # local x runs down the arm
    big = 1 + 0.05 * g.n
    c.add(egg(S + (1.2, 0, 0.5), (12.6 * big, 15.0 * big, 12.2 * big), (0, 24, 0)))

    def flutes(x, y, z):
        u, v, w = local(M, x, y, z)
        a, r = np.arctan2(v, u + 13), np.sqrt((u + 13) ** 2 + v * v)
        return (0.95 * np.cos(a * 17) + 0.25) * step01(5, 17, r) + 1.6 * step01(24, 30, r)
    c.push(flutes)
    c.shell(1.6)

    def cut(x, y, z):
        u, v, w = local(M, x, y, z)
        a, r = np.arctan2(v, u + 13), np.sqrt((u + 13) ** 2 + v * v)
        return np.maximum(r - (28.0 + 1.3 * np.cos(a * 17)) * big, np.maximum(-w - 2.5, 5.5 - x))
    c.both(cut)
    g.skin("Steel" if g.n < 2 else "Shell", c, 32000, 2900, wear=1.0)
    g.skin(g.T, edging(c, cut, 1.4, 0.45), 14000, 1300)
    if g.n:
        def ridge(x, y, z):
            u, v, w = local(M, x, y, z)
            a, r = np.arctan2(v, u + 13), np.sqrt((u + 13) ** 2 + v * v)
            q = a * 17 / math.tau
            return np.maximum((np.abs((q + 0.5) % 1 - 0.5) - 0.07) * math.tau / 17 * r, 9 - r)
        g.skin(g.T, inlay(c, ridge, 0.28), 14000, 900)
    hinge = (M @ np.array((-10.5, 0, 9.5, 1)))[:3]
    g.add(g.T, lathe([(1.7, -6), (1.7, 6)], 18), frame((0, 1, 0), hinge), light=lathe([(1.7, -6), (1.7, 6)], 7))
    for y in (-4.5, 0, 4.5):
        g.add("Brass", lathe([(2.1, -0.8), (2.1, 0.8)], 18), frame((0, 1, 0), hinge + (0, y, 0)), small=True)
    g.gem(cast(c, [S + OUT * 24], -OUT, 0.1)[0][0], OUT, 1.8 + 0.5 * g.n)
    if g.n > 1:
        for i in range(5):
            a = (-0.64 + 0.32 * i)
            p = (M @ np.array((-13 + math.cos(a) * 24.5, math.sin(a) * 24.5, 2, 1)))[:3]
            q = cast(c, [p + M[:3, 2] * 18], -M[:3, 2])[0][0]
            if c.sample(q[None])[0] > 0.5:
                continue
            g.add(g.T, lathe([(1.4, -0.8), (0.9, 2), (0, 6.5)], 10), frame(unit(q - S) + (0, 0, 0.25), q))


@shoulder("Heavy", "Cast plate with the fluke of an anchor on it")
def Anchor(g):
    c, cut = pad(12.4, 13.4, 12.0, 135, 1.8, tip=0, inner=6.0)
    seams(c, 7.6, 0.55, 0.26, 4.0)
    g.skin("Rust" if not g.n else "Steel", c, 26000, 2300, cover=0.2)
    studs(g, c, 7.6, "Brass", 0.8, 7, 10, 150)
    g.skin(g.T, edging(c, cut, 1.8, 0.6), 11000, 1000)
    a = Clay((-4, -28, 118), (54, 32, 182), 0.38)                                                 # the anchor lies on the plate, its ring towards the neck
    big = 1 + 0.07 * g.n
    M = frame(OUT, S, (0.60, 0, -0.80))

    def lie(u, v, up=1.1):
        q = cast(c, [(M @ np.array((u * big, v * big, 34, 1)))[:3]], -OUT, 0.0)[0][0]
        if c.sample(q[None])[0] > 0.6:                                                            # beyond the edge: go on in a curve
            q = (M @ np.array((u * big, v * big, 9.0 - 0.02 * (u * u + v * v), 1)))[:3]
        return q + OUT * up
    a.add(path([tuple(lie(u, 0, 1.2)) for u in np.linspace(-9, 9.5, 9)], [1.7, 1.75, 1.8, 1.85, 1.9, 2.0, 2.1, 2.3, 2.6]))
    a.add(path([tuple(lie(-6.4, v, 1.3)) for v in np.linspace(-5.6, 5.6, 7)], [1.5, 1.2, 1.2, 1.3, 1.2, 1.2, 1.5]), 0.5)
    a.add(hoop(lie(-11.6, 0, 1.6), 2.9 * big, 0.85, to3(M)), 0.3)
    root = lie(-4, 0, 1.0)
    for s in (-1, 1):
        way = [lie(9.5, 0, 1.2), lie(8.6, s * 5.0, 1.4), lie(4.6, s * 9.6, 1.9), lie(-0.4, s * 12.0, 4.2 + 0.8 * g.n)]
        a.add(path([tuple(p) for p in lane(way, 12)], list(np.linspace(2.5, 1.3, 12))), 1.0)
        tip = np.array(way[-1])
        d = unit(tip - np.array(way[-2]))
        a.add(cone(tip - d * 3.6, tip + d * 4.6, 4.0, 0.4, (tuple(OUT), 0.45)), 0.8)
    a.push(lambda x, y, z: 0.12 * noise(x, y, z, 2.6))
    g.skin(g.T if g.n else "Steel", a, 24000, 1900, cover=0.15)
    g.rivets(c, [S + (11 * math.cos(t) + 4, 14 * math.sin(t), -3) for t in np.linspace(-1.4, 1.4, 7)], 0.9, "Brass")
    if g.n:
        g.gem(lie(1.0, 0, 2.6), OUT, 1.7 + 0.35 * g.n)
        g.chain([lie(u, v, 1.0) for u, v in lane([(-11, 1, 0), (-6, 8.5, 0), (1, 5.0, 0), (6, 8, 0), (10, 13, 0)], 34)[:, :2]], 1.25, "Steel" if g.n < 2 else g.T)
    if g.n > 1:
        barnacles(g, c, [S + (12 * math.cos(t), 14 * math.sin(t), 2 + 4 * math.sin(3 * t)) for t in np.linspace(-1.2, 1.2, 6)], 1.5)


@shoulder("Heavy", "Round window in a bolted plate, lit from behind")
def Porthole(g):
    c, cut = pad(12.4, 13.2, 11.8, 134.5, 1.6, inner=6.2)
    seams(c, 8.6, 0.55, 0.20, 3.6)
    M = frame(OUT, S + OUT * 10.6, (0, -1, 0))
    c.add(rod(S + OUT * 8.8, 8.6, 3.0, to3(M), 0.8), 3.0)
    c.cut(rod(S + OUT * 11.6, 6.2, 2.0, to3(M), 0.3))
    g.skin("Brass" if g.n < 2 else "Steel", c, 28000, 2300, wear=1.3)
    studs(g, c, 8.6, "Steel" if g.n < 2 else g.T, 0.8, 9, 0, 170)
    g.skin(g.T, edging(c, cut, 2.0, 0.6), 10000, 900)
    h = Clay(LO, HI, 0.36)                                                                          # a brow of sheet metal over the glass
    h.add(rod(S + OUT * 12.4, 9.6, 2.3, to3(M), 0.2))
    h.cut(rod(S + OUT * 12.4, 8.7, 5.0, to3(M), 0.2))
    h.both(lambda x, y, z: -((x - S[0]) * -0.52 + (z - S[2]) * 0.86) + 3.2 + 0.030 * (y - 2) ** 2)
    g.skin(g.T, h, 5000, 480)
    g.add(g.H if g.n else "Ice", lathe([(6.2, -0.8), (5.0, 0.4), (2.8, 1.3), (0, 1.7)], 40), M, wear=0, light=lathe([(6.2, -0.8), (3.4, 1.0), (0, 1.7)], 13))
    g.add(g.T, ring(7.4, 1.15, 56, 10), M @ move(0, 0, 1.2), light=ring(7.4, 1.2, 18, 5))
    for i in range(8):
        a = math.tau * (i + 0.5) / 8
        g.add("Steel" if g.n < 2 else g.T, lathe([(0.85, 0), (0.85, 0.7), (0.5, 1.1), (0, 1.15)], 6), M @ move(math.cos(a) * 7.4, math.sin(a) * 7.4, 2.1), light=lathe([(0.85, 0), (0, 1.15)], 5))
    for a in ((0, 90) if g.n < 2 else (0, 60, 120)):
        g.add(g.T, sweep(lane([(-6.6, 0, 1.8), (-3, 0, 3.2), (0, 0, 3.6), (3, 0, 3.2), (6.6, 0, 1.8)], 11), 0.45, 8), M @ turn(a + 20))
    if g.n:
        n = Clay(LO, HI, 0.36)
        n.add(egg(S + (0, 0, 1), (12.4, 14.0, 17.0), (0, 8, 0)))
        n.shell(1.3)
        n.both(lambda x, y, z: np.maximum(np.maximum(150 - z, np.abs(x - 12.6) - 2.6), np.abs(y - 2) - 11.5 + 0.45 * np.maximum(z - 154, 0)))
        g.skin(g.T, n, 8000, 800)
    if g.n > 1:
        for s in (-1, 1):
            g.cord([S + (2, s * 13.0 + 2, 1), S + (4, s * 17.5 + 2, 8), S + (0, s * 15 + 2, 15), S + (-3, s * 9 + 2, 16)], 1.05, "Brass", 18)
            g.add(g.T, lathe([(1.7, -1), (1.7, 1)], 16), frame((0.2, s * 0.4, 1), S + (4, s * 17.2 + 2, 7)))


# ---------------------------------------------------------------- Chests

TLO, THI = (-27, -27, 90), (27, 24, 160)
NECK = lambda x, y, z: 7.6 - np.sqrt(x * x + (y - 0.5) ** 2)


def armholes(r=9.4):
    def fn(x, y, z):
        u = np.sqrt((y - 2.5) ** 2 + ((z - 142.0) * 0.9) ** 2)
        return np.minimum(r - u, np.abs(x) - 13.6)
    return fn


def neckhole(front=151.0, back=154.0, r=8.6, v=0.0):
    """Open for the neck; v opens the front down to that much below."""
    def fn(x, y, z):
        q = np.sqrt((x / r) ** 2 + ((y - 0.8) / (r * 0.95)) ** 2)
        top = np.where(y < 0.8, front, back)
        d = np.minimum((1 - q) * r, z - 140)
        d = np.maximum(d, z - top - 3.0)
        if v:
            d = np.maximum(d, np.minimum((z - (front - v)) * 0.55 - np.abs(x), -2 - y))
        return d
    return fn


def trunk(grow=2.4, thick=1.3, low=98.0, girth=1.14, h=0.42, arms=9.4, front=150.0, v=0.0, extra=None):
    c, solid = worn(TLO, THI, h, grow, thick, girth)
    fns = [armholes(arms), neckhole(front, 153.0, 8.8, v), lambda x, y, z: low - z, lambda x, y, z: np.abs(x) - 22.0]
    if extra is not None:
        fns.append(extra)
    cut = both(*fns)
    c.both(cut)
    return c, solid, cut


def skirt(low=80.0, wide=24.0, waist=17.6, slit=True, n=10, deep=0.55, h=0.42, top=104.0, seed=1.0, thick=1.1):
    """The tails of a coat: a flared bell, open before and at the sides so the legs can go."""
    c = Clay((-34, -32, low - 3), (34, 32, top + 3), h)
    c.add(flare([(low, wide), ((low + top) / 2, (wide + waist) / 2 + 0.4), (top, waist)], (n, deep, 6), seed, None, 0.78))
    c.shell(thick)
    t = lambda z: np.clip((top - 4 - z) / (top - low), 0, 1)
    if slit:
        c.both(lambda x, y, z: np.where(y < 0, (0.4 + 5.6 * t(z)) - np.abs(x), -9))
        c.both(lambda x, y, z: np.where(np.abs(x) > 6, 0.3 + 2.6 * t(z) - np.abs(y + 1), -9))
    c.both(lambda x, y, z: z - top + 0.5)
    c.both(lambda x, y, z: low + 0.6 - z)
    return c


def hem(c, low, wide=1.5, lift=0.35):
    return edging(c, lambda x, y, z: low + 0.6 - z, wide, lift)


def on_front(clay, x, z, lift=0.0):
    return cast(clay, [(x, -34, z)], (0, 1, 0), lift)


def buttons(g, clay, places, r=1.15, slot=None, small=False):
    for x, z in places:
        p, n = on_front(clay, x, z)
        g.add(slot or g.T, lathe([(r, -0.2), (r, 0.35), (r * 0.8, 0.6), (r * 0.62, 0.45), (0, 0.65)], 18), frame(n[0], p[0]), small=small, light=lathe([(r, -0.2), (r * 0.8, 0.5), (0, 0.6)], 7))


@chest("Light", "Oilcloth coat with a shoulder cape and toggles of bone")
def Oilcloth(g):
    c, solid, cut = trunk(2.6, 1.2, 100)
    c.push(lambda x, y, z: 0.35 * np.sin(z * 0.55 + 1.6 * np.sin(x * 0.16) + y * 0.1) * step01(126, 106, z) + 0.2 * noise(x, y, z, 5))
    g.skin("Cloth", c, 20000, 1700, wear=0.5, cover=0.1)
    s = skirt(78, 25.5, 17.8, True, 11, 0.6)
    g.skin("Cloth", s, 20000, 1700, wear=0.5, cover=lambda x, y, z: 0.45 * step01(92, 78, z))
    g.skin(g.T if g.n else "Leather", hem(s, 78, 1.3 + 0.4 * g.n), 8000, 700)
    k = Clay((-32, -27, 124), (32, 26, 160), 0.42)                                                # the cape on the shoulders
    k.f[:] = resample(body(1.14), k)
    k.add(turned([(21.0, 126), (20.5, 136), (17.5, 146), (10, 153), (8, 156)], (0, 0.5, 0), None, 0.80), 5)
    k.grow(2.9)
    k.push(lambda x, y, z: 0.6 * np.sin(np.arctan2(x, -y) * 13 + 0.6 * np.sin(z * 0.2)) * step01(148, 130, z))
    k.shell(1.1)
    kc_ = both(lambda x, y, z: 127.5 + 0.022 * x * x - z + 0.9 * np.cos(np.arctan2(x, -y) * 6), neckhole(150.5, 153, 9.2), lambda x, y, z: np.where(y < 0, 0.5 + 0.10 * (150 - z) - np.abs(x), -9), lambda x, y, z: np.abs(x) - 27)
    k.both(kc_)
    g.skin("Cloth" if g.n < 2 else "Leather", k, 18000, 1600, wear=0.6)
    g.skin(g.T if g.n else "Leather", edging(k, kc_, 1.2 + 0.35 * g.n, 0.4), 11000, 1000)
    col = Clay((-14, -15, 146), (14, 15, 164), 0.36)
    col.add(turned([(9.6, 148.5), (9.2, 152), (10.2, 157.5)], (0, 0.8, 0), None, 0.95))
    col.shell(1.1)
    col.both(lambda x, y, z: np.where(y < 0, 1.4 + 0.5 * (z - 149) - np.abs(x), -9))
    col.cut(turned([(8.1, 146), (8.1, 153), (9.1, 159)], (0, 0.8, 0), None, 0.95))
    g.skin("Leather", col, 7000, 700)
    for i in range(4):
        z = 126 - 7.4 * i
        p, n = on_front(c, 0, z)
        M = frame(n[0], p[0], (1, 0, 0))
        g.add("Bone" if g.n < 2 else g.T, lathe([(0.35, -2.4), (0.8, -1.2), (0.62, 0), (0.8, 1.2), (0.35, 2.4)], 12), M @ move(1.0, 0, 0.9) @ turn(90, "y"), light=lathe([(0.4, -2.4), (0.8, 0), (0.4, 2.4)], 6))
        for y in (-0.55, 0.55):
            g.cord([(M @ np.array((q, y, 0.35 + 0.4 * (1 - abs(q) / 5), 1)))[:3] for q in np.linspace(-5, 5, 7)], 0.28, "Linen" if not g.n else g.T, small=True)
    if g.n:
        g.skin(g.T, inlay(k, lambda x, y, z: np.maximum(waves(np.arctan2(x, -y) * 24, z - 136.4, 7.0, 1.1, 0.3), 133 - z), 0.26), 10000, 600)
    p, n = on_front(k, 0, 148.5)
    g.gem(p[0] + (0, -0.6, 0), (0, -1, 0.3), 1.5 + 0.4 * g.n)
    if g.n > 1:
        for s_ in (-1, 1):
            g.chain(lane([(0, p[0][1] - 1.2, 148), (s_ * 7, -17.4, 141), (s_ * 14, -16.2, 144.5)], 24), 0.8, g.T)
            crest(g, (s_ * 14.4, -15.6, 145), (s_ * 0.3, -1, 0.3), 2.5)


def crest(g, at, out, r, points=8):
    M = frame(out, at)
    g.add(g.T, star(r, points, r * 0.28), M)
    g.gem(np.array(at) + unit(out) * r * 0.1, out, r * 0.34)


@chest("Light", "Quilted jacket, stitched in lozenges, with a laced front")
def Quilted(g):
    c, solid, cut = trunk(3.0, 1.6, 92, v=5)

    def quilt(x, y, z):
        a = np.arctan2(x, -y) * 17
        p, q = (a + z) / 5.6, (a - z) / 5.6
        u = np.minimum(np.abs((p + 0.5) % 1 - 0.5), np.abs((q + 0.5) % 1 - 0.5))
        return 0.95 * np.sqrt(np.clip(u * 2, 0, 1)) - 0.4
    c.push(quilt)
    c.both(cut)
    g.skin("Linen" if g.n < 1 else "Cloth", c, 40000, 3600, wear=0.5, cover=lambda x, y, z: 0.3 * step01(104, 92, z))
    g.skin(g.T if g.n else "Leather", edging(c, cut, 1.4 + 0.3 * g.n, 0.5), 13000, 1200)
    for i in range(7):
        z = 141 - 5.6 * i
        for s in (-1, 1):
            a, b = on_front(c, s * 2.6, z)[0][0], on_front(c, -s * 2.6, z - 5.0)[0][0]
            g.cord([a + (0, -0.2, 0), (a + b) / 2 + (0, -0.75, 0), b + (0, -0.2, 0)], 0.36, "Leather" if g.n < 2 else g.T, 7, small=i % 2 == 1)
            g.add(g.T, ring(0.75, 0.25, 14, 6), frame((s * 0.15, -1, 0), a + (0, -0.15, 0)), small=True)
    if g.n:                                                                                      # studs where the seams cross
        pts = []
        for i in range(-5, 6):
            for k in range(8):
                if (i + k) % 2 == 0 and abs(i) > 1:
                    pts.append((math.sin(i * 2.8 / 17) * 20, -math.cos(i * 2.8 / 17) * 26, 106 + 5.6 * k / 1.0))
        pts = [p for p in pts if p[2] < 146]
        d = np.array([(-p[0] * 0.8, -p[1], 0) for p in pts])
        for p, w in zip(pts, d):
            q, n = cast(c, [p], w)
            if q[0][2] > 100 and abs(q[0][0]) < 15 and c.sample(q)[0] < 0.4:
                g.add(g.T, lathe([(0.75, -0.2), (0.55, 0.4), (0, 0.62)], 9), frame(n[0], q[0]), small=True)
        for s in (-1, 1):
            p, n = on_front(c, s * 9.0, 133)
            g.add(g.T, slab([(3.4 * math.cos(t), 3.4 * math.sin(t) * (1.25 if math.sin(t) < 0 else 0.8)) for t in np.linspace(0, math.tau, 25)[:-1]], 0.8), frame(n[0], p[0] + n[0] * 0.3, (1, 0, 0)))
            g.gem(p[0] + n[0] * 0.7, n[0], 1.2 + 0.3 * g.n)
    if g.n > 1:
        col = Clay((-16, -14, 146), (16, 18, 168), 0.36)                                          # a collar that stands
        col.add(turned([(9.8, 149), (10.6, 154), (12.6, 161.5), (13.7, 165.5)], (0, 1.6, 0), None, 0.95))
        col.shell(1.2)
        col.both(both(lambda x, y, z: z - 161 + 0.55 * np.maximum(-y + 2, 0), lambda x, y, z: np.where(y < 0, 4.5 - np.abs(x), -9)))
        g.skin(g.T, col, 9000, 800)


@chest("Light", "Vest under a hauling net with floats at the hem")
def Net(g):
    c, solid, cut = trunk(2.0, 1.1, 97, v=7)
    c.push(lambda x, y, z: 0.25 * np.sin(z * 0.7 + 1.5 * np.sin(x * 0.2)) * step01(128, 104, z))
    g.skin("Linen" if g.n < 2 else "Cloth", c, 14000, 1500, wear=0.4, cover=0.1)
    g.skin("Leather" if not g.n else g.T, edging(c, cut, 1.3, 0.4), 11000, 1000)

    def net(x, y, z, w=4.4, half=0.30):
        a = np.arctan2(x, -y) * 18
        p, q = (a + z + 0.5 * np.sin(z * 0.3)) / w, (a - z) / w
        return np.minimum(np.abs((p + 0.5) % 1 - 0.5), np.abs((q + 0.5) % 1 - 0.5)) * w * 0.7 - half
    lift, plain = c.copy(), c.copy()
    lift.f = np.maximum(c.f - 0.62, -(c.f + 0.4))
    lift.both(both(net, lambda x, y, z: z - 145))
    plain.f = np.maximum(c.f - 0.75, -(c.f + 0.4))
    plain.both(both(lambda x, y, z: net(x, y, z, 12.57, 0.75), lambda x, y, z: z - 145))
    g.skin("Kelp" if g.n < 1 else "Leather" if g.n < 2 else g.T, lift, 36000, 3000, wear=0.6, coarse=plain)
    for i in range(11 + 2 * g.n):
        n_ = 11 + 2 * g.n
        a = math.tau * (i + 0.5) / n_
        q, n = cast(c, [(math.sin(a) * 34, -math.cos(a) * 34, 99)], (-math.sin(a), math.cos(a), 0))
        r = 1.9 + 0.5 * (i % 3 == 0)
        slot = g.H if g.n and i % 3 == 0 else "Wood" if i % 2 else "Ice" if i % 3 == 0 else "Wood"
        g.add(slot, lathe([(r * math.cos(t), r * math.sin(t)) for t in np.linspace(-1.5, 1.5, 11)], 18), move(q[0] + n[0] * r * 0.8 + (0, 0, -1.6)), wear=0.5, light=lathe([(0, -r), (r, 0), (0, r)], 7))
        g.add(g.T, ring(r * 1.0, 0.25, 20, 6), move(q[0] + n[0] * r * 0.8 + (0, 0, -1.6)), small=True)
    way = [cast(c, [(math.sin(a) * 34, -math.cos(a) * 34, 101 + 1.2 * math.sin(a * 5))], (-math.sin(a), math.cos(a), 0), 0.7)[0][0] for a in np.linspace(0, math.tau, 73)[:-1]]
    g.rope(way, 1.05, "Linen" if g.n < 2 else g.T, closed=True)
    a = [on_front(c, 12.5 - 25 * t, 146 - 38 * t, 0.9)[0][0] for t in np.linspace(0.04, 0.96, 34)]
    g.rope(lane(a, 60), 1.2, "Linen" if g.n < 2 else g.T)
    p, n = on_front(c, -2, 124, 1.8)
    g.gem(p[0], n[0], 2.0 + 0.4 * g.n)
    if g.n:
        for i in range(5):                                                                        # shells sewn on the breast
            p, n = on_front(c, -10 + 5 * i * 0.9 - 1, 138 - 1.6 * abs(i - 2) * -1, 0.5)
            fan = [(0, -1.6)] + [((2.2 + 0.16 * math.cos(9 * t)) * math.cos(t), (2.2 + 0.16 * math.cos(9 * t)) * math.sin(t)) for t in np.linspace(-0.35, math.pi + 0.35, 24)]
            g.add("Shell" if g.n < 2 else g.T, slab(fan, 0.9, 0.35), frame(n[0], p[0], (1, 0, 0)))
    if g.n > 1:
        for s in (-1, 1):
            hook = on_front(c, s * 9.5, 116, 1.0)[0][0]
            g.cord([hook + (0, 0, 5), hook + (0, -0.6, 0), hook + (s * 0.8, -0.9, -4), hook + (s * 3.2, -0.9, -5.4), hook + (s * 5, -0.6, -3), hook + (s * 4.4, -0.6, -0.8)], 0.5, g.T, 22)


@chest("Middle", "Usher's coat: two rows of buttons, broad lapels, a cord across")
def Usher(g):
    c, solid, cut = trunk(2.6, 1.3, 100, v=9)
    c.push(lambda x, y, z: 0.22 * noise(x, y, z, 6) + 0.25 * np.sin(z * 0.5 + np.sin(x * 0.2)) * step01(118, 104, z))
    g.skin("Cloth", c, 22000, 1900, wear=0.5)
    s = skirt(74, 24.5, 17.8, True, 8, 0.45, seed=3)
    g.skin("Cloth", s, 18000, 1600, wear=0.5, cover=lambda x, y, z: 0.4 * step01(88, 74, z))
    g.skin(g.T if g.n else "Leather", hem(s, 74, 1.4 + 0.4 * g.n), 8000, 700)
    lap = c.copy()                                                                                # lapels lie on the breast
    lap.f = np.maximum(c.f - 0.85, -(c.f + 0.3))
    shape = lambda x, y, z: np.maximum(np.maximum(np.abs(np.abs(x) - 5.6 - 0.10 * (z - 130)) - 3.4 + 0.10 * (z - 130) * (z < 130) * -1 + 0.30 * np.maximum(128 - z, 0), 119 - z), y + 2)
    lap.both(both(shape, lambda x, y, z: z - 149.5))
    g.skin("Leather" if g.n < 2 else g.T, lap, 10000, 900)
    g.skin(g.T, edging(lap, shape, 0.6, 0.3), 8000, 600)
    buttons(g, c, [(sx * (6.4 - 0.35 * i), 126 - 5.4 * i) for i in range(5) for sx in (-1, 1)], 1.25)
    col = Clay((-15, -14, 146), (15, 16, 164), 0.36)
    col.add(turned([(9.8, 148.5), (9.6, 152), (11.2, 158), (12.3, 162)], (0, 1.0, 0), None, 0.95))
    col.shell(1.1)
    col.both(both(lambda x, y, z: np.where(y < 0, 3.8 - np.abs(x), -9), lambda x, y, z: z - 157.5))
    g.skin("Leather" if not g.n else g.T, col, 7000, 700)
    for k in range(1 + (g.n > 0) + (g.n > 1)):                                                      # cords from the right shoulder
        way = [on_front(c, -14 + 15 * t, 146 - 3 * t - (8 + 4 * k) * math.sin(math.pi * t) - 2 * k * t, 0.7)[0][0] for t in np.linspace(0, 1, 22)]
        g.rope(lane(way, 40), 0.65, g.T if g.n else "Linen")
    for sx in (-1, 1):
        q = cast(c, [(sx * 12, 1, 175)], (0, 0, -1))[0][0]
        g.add(g.T, box((8.5, 5.4, 0.9), 0.3), frame((sx * 0.25, 0, 1), q + (0, 0, 0.6), (sx, 0, -0.25)))
        g.add(g.T, lathe([(1.0, -0.2), (0.8, 0.5), (0, 0.7)], 12), frame((sx * 0.25, 0, 1), q + (-sx * 3, 0, 1.1)), small=True)
    p, n = on_front(c, 9.5, 136, 0.8)
    g.dial(p[0], n[0], 2.4 + 0.3 * g.n, (1, 0, 0))
    if g.n > 1:
        g.skin(g.T, inlay(s, lambda x, y, z: np.maximum(waves(np.arctan2(x, -y) * 23, z - 80, 7, 1.4, 0.32), np.abs(z - 80) - 3), 0.26), 9000, 500)
        crest(g, on_front(c, -9.5, 134, 0.6)[0][0], (-0.3, -1, 0.15), 3.2)


@chest("Middle", "Scales of steel or bone on leather, each one laid over the next")
def Scale(g):
    c, solid, cut = trunk(2.0, 1.2, 94, v=4)
    g.skin("Leather", c, 9000, 1100)
    g.skin(g.T if g.n else "Leather", edging(c, cut, 1.5, 0.9), 12000, 1100)
    rows = 12
    fan = [(1.9 * math.cos(t), 2.5 * math.sin(t) - (0.0 if math.sin(t) > 0 else 0.6)) for t in np.linspace(0, math.tau, 15)[:-1]]
    big = [(2.15 * math.cos(t), 2.7 * math.sin(t)) for t in np.linspace(0, math.tau, 7)[:-1]]
    for k in range(rows):
        z = 97.5 + 4.05 * k
        n_ = 34
        a = (np.arange(n_) + 0.5 * (k % 2)) / n_ * math.tau
        st = np.stack([np.sin(a) * 36, -np.cos(a) * 36, np.full(n_, z)], 1)
        for p0 in st:
            q, n = cast(c, [p0], (-p0[0], -p0[1], 0), 0.35)
            if c.sample(q)[0] > 0.6 or cut(q[:, 0], q[:, 1], q[:, 2])[0] > -1.0 or abs(q[0][0]) > 18.6:
                continue
            M = frame(n[0], q[0], (n[0][1], -n[0][0], 0) if abs(n[0][2]) < 0.95 else (1, 0, 0)) @ turn(11, "x")
            slot = "Steel" if g.n < 2 else (g.T if (k + int(p0[0])) % 3 == 0 else "Steel")
            if g.n and k % 4 == 3:
                slot = g.T
            g.add(slot, slab(fan, 0.42, 0.3), M @ move(0, 0, 0.45), light=slab(big, 0.4, 0.3), shade=0.85 + 0.15 * g.rng.random())
    p, n = on_front(c, 0, 134, 1.2)
    for s in (-1, 1):
        way = [on_front(c, s * 15 * t, 134 + 12.5 * t ** 0.8, 1.0)[0][0] for t in np.linspace(0, 0.95, 14)]
        g.cord(lane(way, 26), 1.5, "Leather" if g.n < 2 else g.T, flat=0.35, up=(0, 0, 1))
    g.add(g.T, lathe([(4.2, -0.8), (4.4, 0.6), (3.2, 1.4), (2.2, 1.5), (0, 1.5)], 36), frame(n[0], p[0]), light=lathe([(4.2, -0.8), (4.2, 0.6), (0, 1.5)], 12))
    g.gem(p[0] + n[0] * 1.3, n[0], 1.9 + 0.35 * g.n)
    if g.n > 1:
        for i in range(12):
            g.add(g.T, lathe([(0.55, 0), (0.4, 1.8), (0, 4.0 if i % 2 else 5.6)], 8), frame(n[0], p[0] + n[0] * 0.4, (1, 0, 0)) @ turn(30 * i) @ move(4.0, 0, 0) @ turn(90, "y"))


@chest("Middle", "Harness of straps round a brass hub, with pockets and tools")
def Harness(g):
    c, solid, cut = trunk(1.8, 1.0, 101, v=8)
    g.skin("Linen" if g.n < 2 else "Cloth", c, 12000, 1400, wear=0.3)
    hub, n = on_front(c, 0, 128, 0.6)
    hub, n = hub[0], n[0]
    wide = 2.4
    lean = "Leather"
    for s in (-1, 1):
        for a, b, zz in ((13.5, 148, 0), (17.6, 112, 1)):
            way = [on_front(c, s * a * t, 128 + (b - 128) * t, 0.55)[0][0] if abs(a * t) < 15 else cast(c, [(s * 36, -20, 128 + (b - 128) * t)], (-s, 0.55, 0), 0.55)[0][0] for t in np.linspace(0.05, 1, 14)]
            g.cord(lane(way, 26), wide * 0.6, lean, flat=0.32, up=(0, 0, 1))
            if g.n:
                for i in (4, 9, 14, 19):
                    q = lane(way, 26)[i]
                    g.add(g.T, lathe([(0.6, 0), (0.45, 0.4), (0, 0.55)], 9), frame(c.slope(np.array([q], F))[0], q + c.slope(np.array([q], F))[0] * 0.4), small=True)
        back = [cast(c, [(s * 14 * (1 - 2 * t), 36, 148 - 36 * t)], (0, -1, 0), 0.55)[0][0] for t in np.linspace(0, 1, 14)]
        g.cord(lane(back, 26), wide * 0.6, lean, flat=0.32, up=(0, 0, 1))
        p, m = on_front(c, s * 9.8, 113, 0.4)
        M = frame(m[0], p[0], (1, 0, 0))
        pocket = Clay((-5, -5.5, -1.5), (5, 5.5, 5.5), 0.3)
        pocket.add(block((0, -0.4, 1.3), (3.5, 3.9, 1.9), None, 1.0))
        pocket.add(block((0, 1.6, 2.6), (3.8, 2.0, 1.5), (14, 0, 0), 0.7), 0.3)
        pocket.push(lambda x, y, z: 0.12 * noise(x, y, z, 1.8))
        g.loose("Leather", pocket, M, 5000, 420)
        g.buckle((M @ np.array((0, -0.2, 3.9, 1)))[:3], m[0], (1, 0, 0), 1.6, 2.0)
        if g.n:
            for i in range(3):                                                                   # small tubes and tools above the pockets
                o = M @ move(-2.4 + 2.4 * i, 5.0, 1.0)
                g.add(("Ice", "Steel", "Brass")[(i + (s > 0)) % 3] if i != 1 or g.n < 2 else g.H, lathe([(0, -3), (0.85, -2.6), (0.85, 1.8), (0.5, 2.3), (0.5, 3.0), (0, 3.2)], 14), o @ turn(-90, "x"), light=lathe([(0, -3), (0.85, -2), (0.7, 2.4), (0, 3.2)], 6))
                g.add(lean, ring(1.1, 0.28, 16, 6), o @ turn(90, "x"), small=True)
    belt = [cast(c, [(math.sin(a) * 36, -math.cos(a) * 36, 105)], (-math.sin(a), math.cos(a), 0), 0.6)[0][0] for a in np.linspace(0, math.tau, 61)[:-1]]
    g.cord(belt, 1.7, lean, flat=0.32, closed=True, up=(0, 0, 1))
    p, m = on_front(c, 0, 105, 1.0)
    g.buckle(p[0], m[0], (1, 0, 0), 3.4, 4.0)
    M = frame(n, hub, (1, 0, 0))
    r = 4.6 + 0.6 * g.n
    g.add(g.T if g.n else "Brass", cog(r + 1.0, 14, 1.3), M @ move(0, 0, 0.6), light=cog(r + 1.0, 8, 1.3))
    g.add("Steel" if g.n < 2 else g.T, lathe([(r * 0.8, 1.0), (r * 0.74, 2.0), (r * 0.5, 2.4), (r * 0.45, 2.0)], 32), M, light=lathe([(r * 0.8, 1), (r * 0.6, 2.3), (0, 2.0)], 11))
    g.add(g.H if g.n else "Ice", lathe([(r * 0.46, 1.9), (r * 0.3, 2.7), (0, 3.0)], 22), M, wear=0, light=lathe([(r * 0.46, 1.9), (0, 3.0)], 8))
    if g.n > 1:
        for i in range(3):
            g.add(g.T, cog(2.2, 9, 0.9), M @ turn(120 * i + 90) @ move(r + 2.8, 0, 0.4))
        for s in (-1, 1):
            g.cord([hub + (s * 4, -1.5, 2), hub + (s * 9, -3.5, 7), hub + (s * 13, -1.0, 14), hub + (s * 11.5, 8, 21)], 0.75, "Brass", 18)


@chest("Middle", "Bands of steel, one over the other, over a leather jack")
def Lames(g):
    c, solid, cut = trunk(1.8, 1.1, 97)
    g.skin("Leather", c, 9000, 1100)
    for i in range(7):
        z0 = 98.5 + 5.6 * i
        b = Clay((-27, -27, z0 - 4), (27, 24, z0 + 11), 0.42)
        b.f[:] = resample(solid, b)
        b.grow(0.6 + 0.35 * (i % 1) + 0.0)
        b.push(lambda x, y, z: 0.9 * (z0 + 5 - z) / 7)
        b.shell(1.0)
        arch = lambda x, y, z: 0.55 * np.maximum(6 - np.abs(x), 0) * (y < 0)
        lim = both(lambda x, y, z: z0 - arch(x, y, z) * 0.6 - z, lambda x, y, z: z - z0 - 6.6, armholes(10.4), lambda x, y, z: np.abs(x) - 21, neckhole(149, 152, 9.6))
        b.both(lim)
        g.skin("Steel", b, 7000, 620)
        g.skin(g.T if g.n else "Steel", edging(b, lambda x, y, z: z0 - arch(x, y, z) * 0.6 - z, 0.8 + 0.3 * g.n, 0.35), 5000, 430)
        for s in (-1, 1):
            g.rivets(b, [on_front(b, s * 12.0, z0 + 2.6)[0][0]], 0.8, "Brass", small=False)
    if g.n:
        g.skin(g.T, _spine(solid), 9000, 800)
    p, n = on_front(solid, 0, 137.5, 1.6)
    g.add(g.T, slab([(0, -6.5), (4.2, -1.5), (5.4, 3.4), (2.4, 2.8), (0, 5.2), (-2.4, 2.8), (-5.4, 3.4), (-4.2, -1.5)][::1], 1.2, 0.4), frame(n[0], p[0] + n[0] * 0.5, (1, 0, 0)))
    g.gem(p[0] + n[0] * 1.1, n[0], 1.7 + 0.4 * g.n)
    if g.n > 1:
        for s in (-1, 1):
            for i in range(3):
                a = on_front(solid, s * (5 + 2.5 * i), 139 - 5 * i, 1.6)[0][0]
                g.add(g.T, sweep(lane([a, a + (s * 5, -1.2, 2.2), a + (s * 9.5, 0.8, 5.5)], 9), [1.1, 0.8, 0.1], 8, flat=0.5))
            g.gem(on_front(solid, s * 10, 126, 2.0)[0][0], (s * 0.45, -1, 0), 1.3)


def _spine(solid):
    k = Clay((-5, -27, 98), (5, 2, 134), 0.38)
    k.f[:] = resample(solid, k)
    k.grow(1.9)
    k.shell(1.4)
    k.both(lambda x, y, z: np.maximum(np.maximum(np.abs(x) - 1.3 - 0.5 * np.abs(np.sin((z - 98.5) / 5.6 * math.pi)), y + 3), np.maximum(z - 133, 99 - z)))
    return k


@chest("Heavy", "Breastplate of boiler iron with a valve and a gauge")
def Boiler(g):
    def make(grow, thick, low=99.0):
        c = Clay(TLO, THI, 0.42)
        c.add(turned([(17.8, 97), (18.4, 103), (20.2, 116), (20.8, 128), (19.4, 139), (15.4, 147.5), (10.4, 152)], (0, -1.6, 0), None, 0.84))
        c.add(egg((0, 1.5, 146), (17.5, 9.5, 8)), 5)
        c.grow(grow)
        solid = c.copy()
        c.shell(thick)
        return c, solid
    c, solid = make(0.6, 1.6)
    cut = both(armholes(9.2), neckhole(148.5, 152, 9.4), lambda x, y, z: 97.8 - z)
    c.push(lambda x, y, z: 0.14 * noise(x, y, z, 4, 2) - 0.5 * np.exp(-(((x - 9) ** 2 + (z - 112) ** 2) / 9)) * (y < 0))
    c.both(cut)
    g.skin("Rust" if not g.n else "Brass" if g.n < 2 else "Steel", c, 28000, 2500, cover=0.15)
    bands = lambda x, y, z: np.minimum(np.minimum(np.abs(z - 104) - 1.5, np.abs(z - 134) - 1.3), np.maximum(np.abs(np.abs(x) - 11.5) - 1.2, np.abs(z - 119) - 15))
    g.skin(g.T, inlay(c, bands, 0.5), 18000, 1700)
    g.skin(g.T, edging(c, cut, 1.4, 0.6), 12000, 1100)
    pts = [(math.sin(a) * 34, -math.cos(a) * 34, z) for z in (104, 134) for a in np.linspace(0, math.tau, 25)[:-1]]
    for p in pts:
        q, n = cast(c, [p], (-p[0], -p[1], 0), 0.45)
        if abs(q[0][0]) < 20 and c.sample(q)[0] < 1.2:
            g.add("Brass" if g.n < 2 else g.T, lathe([(0.85, -0.2), (0.75, 0.4), (0.4, 0.8), (0, 0.9)], 10), frame(n[0], q[0]), small=True)
    p, n = on_front(c, 5.4, 125, 0.0)
    g.dial(p[0], n[0], 4.2 + 0.4 * g.n, (1, 0, 0), slot=g.T if g.n else "Brass")
    p, n = on_front(c, -6.2, 121, 0.0)
    M = frame(n[0], p[0], (1, 0, 0))
    g.add("Brass", lathe([(1.7, -0.5), (1.7, 1.2), (0.9, 1.6), (0.9, 3.4)], 18), M)
    g.add(g.T if g.n else "Steel", ring(3.2, 0.5, 34, 8), M @ move(0, 0, 3.4), light=ring(3.2, 0.55, 12, 4))
    for a in (0, 60, 120):
        g.add(g.T if g.n else "Steel", box((6.2, 0.7, 0.6), 0.15), M @ turn(a) @ move(0, 0, 3.4))
    for s in (-1, 1):
        g.cord([on_front(c, s * 3, 109, 0.8)[0][0], on_front(c, s * 9, 107.5, 1.8)[0][0], cast(c, [(s * 36, -6, 112)], (-1 * s, 0, 0), 1.2)[0][0], cast(c, [(s * 36, 4, 122)], (-1 * s, 0, 0), 1.0)[0][0]], 1.0, "Brass", 18)
    if g.n:
        g.gem(on_front(c, 0, 141, 0.6)[0][0], (0, -1, 0.35), 2.2)
        w = Clay((-9, -26, 104), (9, -6, 118), 0.36)                                              # a fire door with a glow behind its bars
        w.f[:] = resample(solid, w)
        w.grow(1.0)
        w.shell(1.4)
        w.both(lambda x, y, z: np.maximum(np.abs(x) - 4.6, np.abs(z - 111) - 3.4))
        g.skin(g.H, w, 3000, 300, wear=0)
        for i in range(5):
            q = on_front(c, -3.8 + 1.9 * i, 111, 1.2)[0][0]
            g.add(g.T, box((0.75, 0.9, 7.4), 0.2), move(q))
    if g.n > 1:
        for s in (-1, 1):
            g.add(g.T, lathe([(1.9, 0), (1.9, 5), (2.6, 5.4), (2.6, 7), (1.6, 7), (1.5, 6)], 22), frame((s * 0.2, 0.55, 1), (s * 10.5, 9.8, 148)))
            g.add(g.H, lathe([(1.5, 6.2), (0, 6.6)], 14), frame((s * 0.2, 0.55, 1), (s * 10.5, 9.8, 148)), wear=0)


@chest("Heavy", "Star dial cast into a breastplate, its rays run to the shoulders")
def Dial(g):
    c, solid, cut = trunk(3.0, 1.7, 100, 1.18)
    c.push(lambda x, y, z: 0.9 * np.exp(-(x / 7) ** 2) * (y < 0) * step01(150, 130, z))
    g.skin("Steel", c, 26000, 2400)
    g.skin(g.T, edging(c, cut, 1.5 + 0.2 * g.n, 0.55), 13000, 1200)
    mid, n = on_front(c, 0, 131, 0.0)
    mid, n = mid[0], n[0]
    ray = lambda x, y, z: np.maximum(rays(x, z - 131, 7.4, 19.5 + 2 * g.n, 16 if g.n else 8, 0.75), y + 3)
    g.skin(g.T if g.n else "Brass", inlay(c, ray, 0.55), 15000, 1100)
    M = frame(n, mid, (1, 0, 0))
    r = 6.4 + 0.5 * g.n
    g.add(g.T if g.n else "Brass", lathe([(r * 1.08, -0.6), (r * 1.14, 0.7), (r, 1.5), (r * 0.86, 1.3), (r * 0.84, 0.7)], 48), M, light=lathe([(r * 1.08, -0.6), (r * 1.1, 0.9), (r * 0.86, 1.3), (r * 0.84, 0.7)], 16))
    g.add("Slate" if g.n < 2 else g.H, lathe([(r * 0.86, 0.2), (r * 0.86, 0.8)], 40), M, wear=0.1, light=lathe([(r * 0.86, 0.2), (r * 0.86, 0.8)], 14))
    g.add(g.T if g.n else "Brass", star(r * 0.8, 12 if g.n else 8, 1.0), M @ move(0, 0, 0.8))
    g.gem((M @ np.array((0, 0, 1.4, 1)))[:3], n, 1.7 + 0.3 * g.n)
    for i in range(12):
        g.add("Bone", box((r * 0.16, 0.28, 0.2), 0.05), M @ turn(30 * i) @ move(r * 0.7 * 1.08, 0, 0.9), small=True)
    f = Clay((-27, -27, 84), (27, 24, 106), 0.42)                                                 # hanging plates below the waist
    f.f[:] = resample(solid, f)
    f.add(flare([(86, 21.5), (100, 18.4), (104, 17.6)], (3, 0.0, 6), 1, None, 0.80), 2)
    f.grow(1.0)
    f.shell(1.2)
    fc = lambda x, y, z: np.maximum(np.maximum(z - 101.5, 88.5 + 1.8 * np.cos(np.arctan2(x, -y) * 8) - z), 0.35 - np.abs((np.arctan2(x, -y) / math.tau * 8) % 1 - 0.5) * 14)
    f.both(fc)
    g.skin("Steel", f, 14000, 1300)
    g.skin(g.T, edging(f, fc, 1.0, 0.4), 11000, 1000)
    if g.n:
        g.add(g.T, ring(r * 1.55, 0.45, 72, 8), M @ turn(16, "x") @ move(0, 0, 1.8), light=ring(r * 1.55, 0.5, 26, 4))
        for a in (25, 160, 280):
            t = math.radians(a)
            p = (M @ turn(16, "x") @ np.array((math.cos(t) * r * 1.55, math.sin(t) * r * 1.55, 1.8, 1)))[:3]
            g.add(g.H, lathe([(1.2 * math.cos(q), 1.2 * math.sin(q)) for q in np.linspace(-1.5, 1.5, 9)], 14), move(p), wear=0, light=lathe([(0, -1.2), (1.2, 0), (0, 1.2)], 6))
    if g.n > 1:
        for s in (-1, 1):
            for i in range(4):
                t = math.radians(35 + 17 * i)
                d = np.array((s * math.sin(t), 0.18, math.cos(t)))
                g.add(g.T, lathe([(0.9, 0), (0.6, 4), (0, 10 - i)], 9), frame(d, np.array((s * 8.5, 7.5, 147)) + d * 2.0))


@chest("Heavy", "Whale ribs closed over a plate of black iron")
def Ribs(g):
    c, solid, cut = trunk(2.4, 1.5, 99, 1.16)
    c.push(lambda x, y, z: 0.25 * fbm(x, y, z, 5, 6, 2))
    g.skin("Slate" if g.n < 2 else "Steel", c, 18000, 1700)
    g.skin(g.T if g.n else "Leather", edging(c, cut, 1.5, 0.5), 12000, 1100)
    b = Clay(TLO, THI, 0.42)
    b.f[:] = 9
    for i in range(6):
        z = 142.5 - 7.0 * i
        for s in (-1, 1):
            way = []
            for t in np.linspace(0, 1, 15):
                a = 0.10 + t * (2.55 - 0.08 * i)
                w = np.array((s * math.sin(a), -math.cos(a), 0))
                q = cast(solid, [w * 38 + (0, 0, z - 5.0 * math.sin(a) * (0.55 + 0.16 * i) + 5.0 * t)], -w, 0.35)[0][0]
                way.append(tuple(q))
            rr = [0.75 + 0.62 * math.sin(math.pi * min(1, 0.25 + t)) for t in np.linspace(0, 1, 15)]
            b.add(path(way, rr), 0.4)
    for i in range(7):
        q = on_front(solid, 0, 145 - 6.6 * i, 0.8)[0][0]
        b.add(egg(q, (2.5 - 0.08 * i, 1.7, 2.9)), 1.4)
    b.both(armholes(8.8))
    b.push(lambda x, y, z: 0.16 * noise(x, y, z, 2.2, 5))
    g.skin("Bone", b, 36000, 3300, wear=0.6, cover=0.15)
    if g.n:
        for i in range(6):
            q, n = on_front(b, 0, 141.6 - 6.6 * i, -0.2)
            g.gem(q[0], n[0], 1.05 + 0.1 * g.n, small=i % 2 == 1)
            for s in (-1, 1):
                p, m = on_front(b, s * 8.4, 141.4 - 7.0 * i, 0.0)
                if i % 2 == 0 and c.sample(p)[0] < 4:
                    g.add(g.T, ring(1.75, 0.45, 20, 7), frame((s, -0.35, 0.1), p[0] - m[0] * 1.2))
    if g.n > 1:
        for s in (-1, 1):
            for i in range(3):
                a = np.array((s * (11 - 1.2 * i), 6.5 + 2.0 * i, 147.5 - 3.4 * i))
                g.add("Bone", sweep(lane([a, a + (s * 4, 4, 6), a + (s * 5, 6, 14 - 2.5 * i)], 12), [1.7, 1.3, 0.15], 10), light=sweep(lane([a, a + (s * 4, 4, 6), a + (s * 5, 6, 14 - 2.5 * i)], 5), [1.7, 1.3, 0.15], 6))
                g.add(g.T, ring(1.9, 0.5, 20, 7), frame((s * 0.5, 0.5, 0.8), a + (s * 0.8, 0.8, 1.4)))
    p, n = on_front(b, 0, 146.5, 0.3)
    g.gem(p[0], (0, -1, 0.3), 1.8 + 0.4 * g.n)
