"""Fourteen heads for the armour of round four. Made round a head of (10, 12, 12) cm at (0, 1, 172); every class has its own scale."""
from art4b_armour_kit import *  # noqa: F401,F403
from art4b_armour_kit import np, math

HEAD = (0.0, -0.663, 162.575)
C = np.array((0, 1.0, 172.0))
ROWS = {}


def row(weight, **say):
    def keep(fn):
        ROWS["Head" + fn.__name__] = dict(make=fn, weight=weight, bone="head", at=HEAD, **say)
        return fn
    return keep


def cap(rx=11.6, ry=13.4, rz=13.6, low=160.0, h=0.36, up=14.0, side=8.0):
    c = Clay((-rx - side, C[1] - ry - side, low - 2), (rx + side, C[1] + ry + side, C[2] + rz + up), h)
    return c.add(egg(C, (rx, ry, rz)))


def face(cz, rx, rz, back=0.0, power=2.0):
    """The opening for the face."""
    def fn(x, y, z):
        q = (np.abs(x / rx) ** power + np.abs((z - cz) / rz) ** power) ** (1 / power)
        return np.minimum((1 - q) * min(rx, rz), back - y)
    return fn


def under(z0, slope=0.0):
    return lambda x, y, z: z0 + slope * y - z


def both(*fns):
    def fn(x, y, z):
        d = fns[0](x, y, z)
        for f in fns[1:]:
            d = np.maximum(d, f(x, y, z))
        return d
    return fn


def folds(a, k=1.0, seed=1.0, n=9):
    """Folds that run back from the face."""
    def fn(x, y, z):
        th = np.arctan2(z - C[2] + 4, np.abs(x) + 3)
        return a * np.sin(th * n + y * 0.13 * k + 1.7 * np.sin(y * 0.1 + seed)) * step01(-9, 6, y) + 0.3 * a * noise(x, y, z, 6, seed)
    return fn


def barnacles(g, clay, spots, r=1.6, slot="Bone"):
    q = (onto(clay, spots), None)
    p = q[0]
    n = clay.slope(p)
    for i, (a, b) in enumerate(zip(p, n)):
        s = r * (0.55 + 0.8 * g.rng.random())
        lob = lambda t, k=g.rng.uniform(0, 6): 1 + 0.10 * np.sin(t * 6 + k) + 0.05 * np.sin(t * 11 + 2 * k)
        g.add(slot, lathe([(s, -0.3), (s * 0.92, s * 0.25), (s * 0.66, s * 0.8), (s * 0.5, s * 1.0), (s * 0.36, s * 0.96), (s * 0.3, s * 0.55), (0, s * 0.45)], 18, lobe=lob), frame(b, a), wear=0.5, cover=0.15,
              light=lathe([(s, -0.2), (s * 0.5, s), (0, s * 0.6)], 7), small=i % 2 == 1)


def crest_star(g, at, out, r, points=8):
    M = frame(out, at)
    g.add(g.T, star(r, points, r * 0.28), M)
    g.gem(np.array(at) + unit(out) * r * 0.12, out, r * 0.34)


@row("Light", say="Hood with a peak behind, page tabs along the hem, a reading lens")
def ReadingHood(g):
    c = cap(12.2, 14.2, 14.2, 146, up=4, side=10)
    c.add(cone((0, 6, 176), (0, 19, 176), 11.5, 5.0), 6)
    c.add(cone((0, 15, 178), (0, 25, 170), 5.5, 1.6), 5)
    c.add(turned([(19, 149), (17, 154), (12, 161), (11, 166)], (0, 2.2, 0), None, 0.92), 5)
    c.push(folds(0.55, 1.2))
    c.push(lambda x, y, z: 0.5 * step01(162, 150, z) * np.sin(np.arctan2(x, -y) * 11 + 1.3 * np.sin(z * 0.2)))
    c.shell(1.3)
    cut = both(face(169.5, 8.6, 11.0, 2), under(148.5), lambda x, y, z: np.where(y < 0, 2.6 - np.abs(x) - (z - 148) * 0.1, -9.0) * (z < 161) - 9.0 * (z >= 161))
    c.both(cut)
    g.skin("Cloth", c, 30000, 2700, wear=0.5)
    g.skin(g.T if g.n else "Leather", edging(c, both(face(169.5, 8.6, 11.0, 2)), 1.3 + 0.4 * g.n, 0.4), 9000, 700)
    if g.n:
        g.skin(g.T, edging(c, under(148.5), 1.5, 0.35), 9000, 700)
        g.skin(g.T, inlay(c, lambda x, y, z: np.maximum(waves(np.arctan2(x, -y) * 17, z - 154.0, 6.6, 0.9, 0.28), 151 - z), 0.25), 9000, 400)
    for i, a in enumerate(np.linspace(-150, 150, 9 + 2 * g.n)):                                     # leaves sewn to the hem
        t = math.radians(a)
        p = np.array((math.sin(t) * 18.3, 2.2 - math.cos(t) * 16.6, 150.5))
        g.add("Paper", box((3.1, 0.22, 5.2), 0.05), frame((0, 0, 1), p, (math.cos(t), math.sin(t), 0)) @ turn(g.rng.uniform(-9, 9), "y") @ move(0, 0, -2.4), cover=0.1)
    if g.n:                                                                                      # lens on an arm, before the brow
        g.cord([(10.6, -4, 178), (11.5, -11, 179), (8, -15.5, 175.5)], 0.42, g.T, 9)
        g.add(g.T, ring(3.2, 0.42, 28, 8), frame((0.12, -1, 0.1), (5.2, -16.2, 173)))
        g.add("Ice", lathe([(3.0, -0.2), (2.4, 0.3), (0, 0.55)], 24), frame((0.12, -1, 0.1), (5.2, -16.2, 173)), light=lathe([(3.0, -0.2), (0, 0.5)], 10), wear=0)
    if g.n > 1:
        for s in (-1, 1):
            g.add(g.T, feather(13, 2.6, 0.2), frame((s * 0.6, -0.5, 0.6), cast(c, [(s * 30, -5.5, 181)], (-s, 0, -0.12), 0.0)[0][0], (s * 0.50, 0.75, 0.80)))
        crest_star(g, (0, -11.6, 183.0), (0, -0.8, 0.6), 3.6)
    g.gem((0, -14.6 if not g.n else -15.0, 158.0), (0, -1, 0.2), 1.3 + 0.25 * g.n)


@row("Light", say="Long felt cap that falls over behind and ends in a lit wick, candles on its rolled brim")
def WickCap(g):
    c = Clay((-19, -19, 158), (24, 40, 199), 0.38)                                                  # a long cap: its end falls over behind, bound with cord, and is itself a wick
    c.add(egg(C, (11.4, 13.2, 13.6)))
    tail = lane([(0, 3, 178), (0.5, 9, 185.5), (3, 17, 188), (7, 24.5, 183), (9.5, 28, 173.5)], 15)
    c.add(path([tuple(p) for p in tail], list(np.interp(np.linspace(0, 1, 15), (0, 0.25, 0.6, 1), (10.4, 8.0, 5.0, 2.3)))), 3.5)
    c.push(lambda x, y, z: -0.42 * np.exp(-(np.sin(np.arctan2(x, -(y - 1)) * 3) / 0.10) ** 2) * step01(186, 181, z) * step01(24, 6, y))     # six seams
    c.push(lambda x, y, z: 0.28 * noise(x, y, z, 6, 3) + 0.30 * np.sin(y * 1.1 + 0.5 * np.sin(x * 0.5)) * step01(6, 14, y))
    c.both(lambda x, y, z: np.where(y > 17, -9, under(171.5, 0.05)(x, y, z)))
    c.both(lambda x, y, z: np.where((y < 16) & (z < 183), 1.3 * 0 - (np.sqrt((x / 10.1) ** 2 + ((y - 1) / 11.9) ** 2 + ((z - 172) / 12.3) ** 2) - 1) * 9, -9))
    g.skin("Cloth", c, 26000, 2100, wear=0.6, bump=lambda x, y, z: 0.06 * fbm(x, y, z, 1.4, 2, 2))
    for i, r in ((4, 8.4), (8, 6.2), (11, 4.4)):
        g.add(g.T if g.n else "Leather", ring(r, 0.75, 30, 8), frame(tail[i + 1] - tail[i - 1], tail[i]), light=ring(r, 0.8, 12, 4))
    end, down = tail[-1], unit(tail[-1] - tail[-2])
    g.add(g.T if g.n else "Brass", lathe([(2.0, 0), (3.4, 1.0), (3.9, 3.4), (3.3, 4.2), (1.6, 3.6)], 22), frame(down, end - down * 0.5), light=lathe([(2.0, 0), (3.8, 2.2), (3.3, 4.2)], 9))
    g.add(g.H if g.n else "Amber", lathe([(0, 0), (1.0, 0.9), (1.35, 2.2), (0.8, 4.4), (0, 7.0)], 14), move(end + down * 3.4 + (0, 0, -4.4)) if False else frame(down, end + down * 3.0), wear=0, light=lathe([(0, 0), (1.35, 2.2), (0, 7.0)], 6))
    b = Clay((-19, -19, 165), (19, 21, 180), 0.36)
    b.add(hoop((0, 1.0, 172.4), 12.4, 2.3, None, 1.13, 0.9))
    b.push(lambda x, y, z: 0.35 * np.sin(np.arctan2(x, y) * 16 + z) + 0.15 * noise(x, y, z, 3))
    g.skin("Leather" if not g.n else g.T, b, 12000, 900)
    count = (3, 5, 8)[g.n]
    for i in range(count):
        a = math.radians((-62, 0, 62)[i] if count == 3 else -118 + 236 * i / (count - 1))
        p = (math.sin(a) * 12.6, 1.0 - math.cos(a) * 14.2, 173.9)
        mid = 1 - abs(i / (count - 1) - 0.5) * 2
        g.candle(p, 5.4 + 1.6 * g.rng.random() + 4.4 * mid * (0.7 + 0.25 * g.n), 1.75 + 0.45 * mid, (math.sin(a) * 0.13, -math.cos(a) * 0.13, 1))
    if g.n:
        g.gem((0, -15.6, 171.6), (0, -1, 0.0), 1.7)
        for s in (-1, 1):
            g.chain(lane([(s * 11.8, -8.5, 171.0), (s * 7.5, -14.2, 167.4), (s * 1.8, -15.5, 169.5)], 24), 0.62, g.T)
    if g.n > 1:
        g.add(g.T, ring(15.2, 0.5, 64, 8, 1.1), move(0, 1, 176.6))
        for i in range(12):
            a = math.tau * i / 12
            g.add(g.T, lathe([(0.55, 0), (0.42, 2), (0, 5.4 if i % 2 else 7.6)], 8), frame((math.sin(a) * 0.6, -math.cos(a) * 0.6, 1), (math.sin(a) * 15.2, 1 - math.cos(a) * 16.6, 176.6)))


@row("Light", say="Storm hat of oiled cloth with a long brim behind")
def StormHat(g):
    c = Clay((-27, -24, 160), (27, 36, 196), 0.42)
    c.add(turned([(12.4, 172), (12.2, 178), (10.4, 184), (6.5, 188.5), (1.5, 190.3)], (0, 1.5, 0), None, 1.12))

    def brim(x, y, z):
        r = np.sqrt(x * x + ((y - 1.5) / 1.1) ** 2)
        a = np.arctan2(x, -(y - 1.5))
        back = 0.5 - 0.5 * np.cos(a)
        wide = 19.0 + 8.5 * back ** 1.6 + 0.5 * np.sin(a * 7)
        drop = (r - 12) * (0.18 + 0.55 * back) + 0.6 * np.sin(a * 6 + 1) * step01(13, 22, r) - 2.6 * step01(15, 19.5, r) * step01(0.3, 0.0, back)
        return np.maximum(np.abs(z - 173.6 + drop) - 0.62, r - wide)
    b = Clay((-27, -24, 160), (27, 36, 196), 0.42)
    b.f[:] = np.minimum(9, brim(*b.axes()[1:]))
    c.merge(b, 3.0)
    c.push(lambda x, y, z: 0.22 * np.maximum(0, np.cos(np.arctan2(x, y - 1.5) * 6)) ** 24 * step01(172, 175, z) * 2)
    c.cut(egg(C + (0, 0.4, -1.5), (11.0, 12.8, 13.8)))
    c.both(lambda x, y, z: np.where((x / 11) ** 2 + ((y - 1.4) / 12.8) ** 2 < 1, 171.5 - z, -9))
    g.skin("Cloth", c, 32000, 2900, wear=0.8, cover=0.12)
    band = lambda x, y, z: np.maximum(np.abs(z - 175.6) - 1.3 - 0.3 * g.n, np.sqrt(x * x + ((y - 1.5) / 1.12) ** 2) - 14.6)
    g.skin(g.T if g.n else "Linen", inlay(c, band, 0.45), 9000, 700)
    if g.n:
        n = Clay((-27, -24, 160), (27, 36, 196), 0.42)
        n.f[:] = c.f

        def rim(x, y, z):
            r = np.sqrt(x * x + ((y - 1.5) / 1.1) ** 2)
            back = 0.5 - 0.5 * np.cos(np.arctan2(x, -(y - 1.5)))
            return 19.0 + 8.5 * back ** 1.6 - 1.3 - r
        n.f -= 0.32
        n.both(rim)
        g.skin(g.T, n, 9000, 800)
        g.add("Fur" if g.n < 2 else g.T, feather(17, 2.7, 0.35, cut=0.35), frame((0.7, 0.15, 0.5), (12.4, -1, 177), (0.25, 0.75, 0.72)))
        g.add("Fur", feather(13, 2.2, 0.3, cut=0.3), frame((0.8, -0.05, 0.4), (12.8, 1, 176), (0.35, 0.75, 0.5)))
    g.gem((0, -13.4, 176.2) if not g.n else (12.8, -3.5, 176.4), (0, -1, 0.15) if not g.n else (1, -0.25, 0.2), 1.6 + 0.3 * g.n)
    if g.n > 1:
        for i in range(9):                                                                       # drops that hang from the rim behind
            a = math.radians(100 + 160 * i / 8)
            back = 0.5 - 0.5 * math.cos(a)
            r = 18.2 + 8.5 * back ** 1.6
            p = np.array((math.sin(a) * r, 1.5 - math.cos(a) * r * 1.1, 173 - (r - 12) * (0.18 + 0.55 * back)))
            g.cord([p, p - (0, 0, 2.4)], 0.14, g.T, small=True)
            g.add(g.H, lathe([(0, -4.6), (0.75, -3.6), (0.5, -2.8), (0, -2.0)], 10), move(p), wear=0)
        crest_star(g, (0, -13.6, 178.5), (0, -1, 0.35), 4.2, 12)


@row("Light", say="Hat drawn out like a spyglass, three draws high with a lens for its crown, ringed by turning orbits")
def OrreryHat(g):
    c = Clay((-24, -24, 164), (24, 32, 214), 0.42)
    up = unit((0, 0.24, 1))
    M = frame(up, (0, 1.5, 172), (1, 0, 0))
    steps = ((12.9, 12.6, 0.0, 9.5), (9.5, 9.2, 9.0, 18.0), (6.5, 6.3, 17.5, 26.5))               # radius below and above, from, to
    for r0, r1, z0, z1 in steps:
        c.add(turned([(r0, z0), ((r0 + r1) / 2 - 0.35, (z0 + z1) / 2), (r1, z1)], (0, 1.5, 172), to3(M), 1.08), 0.7)

    def brim(x, y, z):
        r = np.sqrt(x * x + ((y - 1.5) / 1.06) ** 2)
        side = np.abs(x) / np.maximum(r, 1)
        roll = 4.6 * step01(14, 21, r) * side ** 2.2 - 1.3 * step01(14, 21, r) * (1 - side ** 2.2)            # rolled up at both sides, down before and behind
        return np.maximum(np.abs(z - 173.4 - roll) - 0.65, r - 20.6)
    b = c.copy()
    b.f[:] = np.minimum(9, brim(*b.axes()[1:]))
    c.merge(b, 2.6)
    c.push(lambda x, y, z: 0.30 * noise(x, y, z * 0.6, 5.5) + 0.16 * np.sin(z * 1.5 + 0.9 * np.sin(np.arctan2(x, y) * 3)) * step01(174, 178, z))
    c.cut(egg(C + (0, 0.4, -1.5), (11.0, 12.8, 13.0)))
    c.both(lambda x, y, z: np.where((x / 11) ** 2 + ((y - 1.4) / 12.8) ** 2 < 1, 171.5 - z, -9))
    g.skin("Cloth", c, 32000, 2700, wear=0.45, bump=lambda x, y, z: 0.05 * fbm(x, y, z, 1.4, 2, 2))
    metal = g.T if g.n else "Brass"
    squash = np.diag([1, 1.08, 1, 1.0])
    for i, (r0, r1, z0, z1) in enumerate(steps):                                                       # each draw ends in a turned band, as a spyglass does
        R, z = r1 + 0.1, z1 - 1.5
        g.add(metal, lathe([(R - 0.6, z - 1.3), (R + 0.55, z - 1.2), (R + 0.75, z - 0.7), (R + 0.35, z - 0.4), (R + 0.35, z + 1.0), (R + 1.05, z + 1.3), (R + 1.05, z + 2.0), (R + 0.4, z + 2.3), (R - 1.4, z + 2.3)], 56), M @ squash,
              light=lathe([(R - 0.6, z - 1.3), (R + 0.7, z - 1.0), (R + 1.0, z + 1.6), (R - 1.4, z + 2.3)], 18))
        for k in range(6 + 2 * (2 - i)):
            t = math.tau * (k + 0.5) / (6 + 2 * (2 - i))
            g.add("Steel" if i % 2 else metal, lathe([(0.62, 0), (0.45, 0.4), (0, 0.55)], 9), M @ squash @ frame((math.cos(t), math.sin(t), 0), (math.cos(t) * (R + 0.3), math.sin(t) * (R + 0.3), z + 0.3)), small=True)
    top = M @ squash @ move(0, 0, steps[-1][3] + 0.5)
    g.add("Ice" if not g.n else g.H, lathe([(6.0, -0.6), (5.8, 0.5), (4.4, 1.6), (2.3, 2.3), (0, 2.6)], 40), top, wear=0, light=lathe([(6.0, -0.6), (4.0, 1.7), (0, 2.6)], 14))
    g.add("Leather", ring(13.1, 0.95, 56, 8, 1.08, 0.7), M @ move(0, 0, 3.0), light=ring(13.1, 1.0, 20, 4, 1.08))
    if g.n:
        e = c.copy()
        e.f -= 0.32
        e.both(lambda x, y, z: 19.3 - np.sqrt(x * x + ((y - 1.5) / 1.06) ** 2))
        g.skin(g.T, e, 9000, 800)
    for i in range((1, 2, 3)[g.n]):
        r = 17.0 + 2.6 * i
        N = move(0, 4.0 + i, 186 + 3 * i) @ turn((16, -20, 28)[i], "x") @ turn((10, 24, -22)[i], "y")
        g.add(metal, ring(r, 0.55, 72, 8), N, light=ring(r, 0.6, 26, 4))
        for k, a in enumerate((250 + 60 * i, 60 + 70 * i)):
            t = math.radians(a)
            m = N @ move(math.cos(t) * r, math.sin(t) * r, 0)
            s = (2.3, 1.5)[k] * (1 + 0.12 * i)
            g.add(g.H if k == 0 else "Bone", lathe([(s * math.cos(q), s * math.sin(q)) for q in np.linspace(-1.5, 1.5, 12)], 20), m, wear=0.2, light=lathe([(0, -s), (s, 0), (0, s)], 7))
    g.gem((0, -13.9, 176.4), (0, -1, 0.1), 1.8)


@row("Light", say="Mask of a lamp moth over a fur cap, with combed feelers")
def MothMask(g):
    c = cap(11.9, 13.8, 13.8, 154, up=3, side=7)
    c.add(turned([(14.5, 154.5), (15.4, 157.5), (12, 163)], (0, 2.0, 0), None, 0.95), 4)
    c.shell(1.4)
    cut = both(face(167.0, 8.6, 9.6, 2), under(155.0))
    c.both(cut)
    g.skin("Fur", c, 26000, 2300, wear=0.4, bump=lambda x, y, z: 0.55 * np.abs(noise(x * 1.7, y * 1.7, z * 0.6, 2.2, 3)) + 0.25 * noise(x * 2, y * 2, z * 0.7, 1.2, 9))
    m = Clay((-19, -22, 160), (19, 2, 192), 0.3)                                                  # the mask: two wings that meet on the nose
    m.add(egg((0, -1.0, 171.5), (12.4, 14.6, 13.6)))
    m.shell(1.0)

    def wings(x, y, z):
        u, v = np.abs(x), z - 172.0
        top = np.sqrt(((u - 6.6) / 7.4) ** 2 + ((v - 4.2 - 0.35 * u) / 6.2) ** 2) - 1
        low = np.sqrt(((u - 4.2) / 4.8) ** 2 + ((v + 2.6) / 4.6) ** 2) - 1
        eye = 1 - np.sqrt(((u - 4.6) / 2.5) ** 2 + ((v + 0.2 - 0.2 * u) / 1.35) ** 2)
        return np.maximum(np.maximum(np.minimum(top * 5, low * 4), eye * 1.4), y + 1.5)
    m.both(wings)
    m.push(lambda x, y, z: 0.22 * np.maximum(0, np.cos(np.arctan2(z - 166, np.abs(x) - 0.5) * 16)) ** 3)
    g.skin("Bone" if g.n < 2 else g.T, m, 16000, 1500, wear=0.5)
    g.skin(g.T, edging(m, lambda x, y, z: wings(x, y, z), 0.7, 0.3), 9000, 700)
    for s in (-1, 1):
        root = np.array((s * 4.4, -11.6, 181.5))
        way = lane([root, root + (s * 4, -3.5, 7), root + (s * 10, 0, 12 + 2 * g.n), root + (s * 15, 6, 12 + 2.5 * g.n)], 26)
        g.add(g.T if g.n else "Leather", sweep(way, [0.55, 0.4, 0.22], 8), light=sweep(way[::4], [0.6, 0.45, 0.3], 5))
        for i in range(3, 25):
            d = unit(way[min(i + 1, 25)] - way[i - 1])
            side = unit(np.cross(d, (0, -1, 0.4)))
            long_ = 3.6 * math.sin(math.pi * (i - 1) / 26) ** 0.7
            for k in (-1, 1):
                g.add("Fur" if g.n < 2 else g.T, sweep([way[i], way[i] + (side * k + d * 0.5) * long_ * 0.6, way[i] + (side * k + d * 0.9) * long_], [0.22, 0.17, 0.06], 5), light=sweep([way[i], way[i] + (side * k + d * 0.9) * long_], [0.3, 0.1], 3), small=i % 2 == 0)
    g.gem((0, -15.2, 177.2), (0, -1, 0.35), 1.5 + 0.3 * g.n)
    if g.n:
        for s in (-1, 1):
            q, n = cast(m, [(s * 8.6, -34, 179.4)], (0, 1, 0))
            g.gem(q[0], n[0], 1.15)
            for i in range(3):
                g.add("Fur" if g.n < 2 else g.T, feather(9.5 - 1.6 * i, 2.7, 0.3), frame((s * 0.75, 0.1, 0.62), (s * 8.2, 0 + 3.2 * i, 182 - 1.5 * i), (s * 0.7, 0.6, 0.15 + 0.2 * i)))


@row("Light", say="White face of porcelain, broken and mended with metal, in a dark draped scarf")
def PorcelainMask(g):
    c = cap(12.2, 14.4, 15.4, 146, up=4, side=9)
    c.add(turned([(18.5, 149), (17.4, 153), (12.6, 160), (11, 166)], (0, 2.2, 0), None, 0.9), 5)
    c.add(cone((0, 12, 168), (0, 19, 151), 6.4, 4), 5)
    c.push(folds(0.75, 1.4, 5, 7))
    c.push(lambda x, y, z: 0.85 * np.abs(np.sin(z * 0.52 + 0.20 * np.abs(x) + 0.7 * np.sin(x * 0.22))) ** 0.6 * step01(166, 157, z))
    c.shell(1.3)
    cut = both(face(170, 10.0, 12.2, 0), under(149.5))
    c.both(cut)
    c.cut(egg((0, -4.0, 171.2), (11.5, 13.8, 14.6)))                                                # lies behind the rim of the mask, never over it
    g.skin("Cloth", c, 26000, 2200, wear=0.55, bump=lambda x, y, z: 0.05 * fbm(x, y, z, 1.4, 2, 2))
    m = Clay((-14, -24, 153), (14, 3, 189), 0.26)
    m.add(egg((0, -4.0, 171.2), (10.9, 13.2, 14.0)))
    m.add(cone((0, -14.4, 162.4), (0, -13.4, 159.4), 4.6, 3.2), 4)
    m.add(cone((0, -16.4, 175.2), (0, -19.4, 168.8), 1.05, 2.0), 2.4)
    for s in (-1, 1):
        m.add(egg((s * 6.0, -13.6, 166.8), (3.2, 2.2, 2.8)), 2.5)                                       # cheek
        m.cut(egg((s * 4.7, -18.0, 172.0), (3.9, 2.4, 2.5), (0, s * 10, 0)), 1.8)
    m.add(egg((0, -17.0, 164.0), (2.7, 1.3, 0.95)), 0.8)
    m.shell(1.3)
    hole = lambda x, y, z: 1 - np.sqrt(((np.abs(x) - 4.7) / 3.1) ** 2 + ((z - 171.7 - 0.20 * (np.abs(x) - 4.7)) / (1.55 + 0.05 * (np.abs(x) - 4.7))) ** 2)
    m.both(lambda x, y, z: np.where(y < -6, hole(x, y, z) * 1.5, -9))                                  # open eyes, dark behind
    m.both(lambda x, y, z: y + 3.5)
    g.skin("Paper", m, 26000, 2200, wear=0.0, cover=0.0, shade=1.55)
    black = lambda x, y, z: np.minimum.reduce([                                                       # painted: brows, tears under both eyes, a small mouth
        np.maximum(np.abs(z - 176.9 + 0.055 * (np.abs(x) - 4.4) ** 2 - 0.10 * np.abs(x)) - 0.50, np.abs(np.abs(x) - 5.0) - 3.4),
        np.maximum(np.abs(np.abs(x) - 5.2) - 0.10 * (z - 161.5), np.maximum(z - 169.4, 162.2 - z)),
        np.maximum(np.abs(z - 163.9 - 0.10 * np.abs(x)) - 0.42, np.abs(x) - 2.3)])
    g.skin("Basalt", inlay(m, lambda x, y, z: np.where(y < -5, black(x, y, z), 9), 0.07), 9000, 420, wear=0)
    g.skin(g.T, inlay(m, lambda x, y, z: np.where(y < -5, np.maximum(-hole(x, y, z) * 1.5 - 0.62, hole(x, y, z) * 1.5), 9), 0.22), 6000, 420)
    way = lambda x, z: np.abs((x - 3.6) * 0.8 + (z - 179) * 0.45 + 1.1 * np.sin(z * 0.9) + 0.4 * np.sin(z * 2.7)) - 0.30          # the mended break runs over one eye
    side = lambda x, z: np.where((z < 170) & (x < 0), np.abs(z - 164.5 + x * 0.7 + 0.7 * np.sin(x * 1.6)) - 0.26, 9)
    twig = lambda x, z: np.where((z > 178) & (x > -6) & (x < 5), np.abs(z - 181.5 - 0.5 * x + 0.6 * np.sin(x * 1.9)) - 0.24, 9)
    g.skin(g.T, inlay(m, lambda x, y, z: np.minimum(np.minimum(way(x, z), side(x, z)), twig(x, z)), 0.2), 11000, 520)
    g.skin(g.T, edging(m, lambda x, y, z: y + 3.5, 1.5, 0.5), 7000, 600)
    g.gem((-5.4, -15.2, 166.6), (-0.3, -1, 0.05), 0.8 + 0.2 * g.n, high=0.9)
    if g.n:
        g.add(g.T, star(3.4 + 1.3 * g.n, 8, 0.9), frame((0, -0.80, 0.6), (0, -13.4, 182.2)))
        g.gem((0, -14.0, 182.7), (0, -0.80, 0.6), 1.3)
    if g.n > 1:
        for i, a in enumerate(np.linspace(-72, 72, 9)):                                             # a halo of rays behind
            t = math.radians(a)
            d = np.array((math.sin(t), 0.18, math.cos(t)))
            g.add(g.T, lathe([(0.75, 0), (0.5, 4.5), (0, 8.5 if i % 2 else 11.0)], 8), frame(d, np.array((0, -1.5, 171)) + d * 13.0))
        g.add(g.T, sweep([(math.sin(t) * 15.2, 1.0, 171 + math.cos(t) * 15.2) for t in np.linspace(-1.35, 1.35, 40)], 0.6, 8))


@row("Middle", say="Padded leather cowl with a brass throat ring and round goggles pushed up")
def DiverCowl(g):
    c = cap(11.8, 13.6, 13.6, 152, up=3, side=7)
    c.add(turned([(14.6, 154), (13.2, 158), (11.4, 164)], (0, 1.8, 0), None, 0.95), 4)
    c.push(lambda x, y, z: 0.5 * np.abs(np.sin((np.arctan2(z - 168, y - 1) * 5.0))) ** 0.5 * step01(160, 166, z))
    c.push(lambda x, y, z: 0.9 * np.exp(-((np.abs(x) - 0.0) / 1.5) ** 2) * step01(172, 178, z))
    c.shell(1.6)
    cut = both(face(168.8, 8.0, 9.8, 1, 2.6), under(155))
    c.both(cut)
    g.skin("Leather", c, 28000, 2500, wear=1.0)
    g.skin(g.T if g.n else "Leather", edging(c, face(168.8, 8.0, 9.8, 1, 2.6), 1.4, 0.5), 8000, 700)
    g.add(g.T, ring(15.0, 1.25, 72, 12, 0.95), move(0, 1.8, 155.0), light=ring(15.0, 1.3, 24, 6, 0.95))
    for i in range(12):
        a = math.tau * (i + 0.5) / 12
        d = np.array((math.sin(a), -math.cos(a) * 0.95, 0))
        g.add("Steel", lathe([(0.8, 0), (0.8, 0.5), (0.5, 0.9), (0, 1.0)], 6), frame(d, np.array((0, 1.8, 155)) + d * 15.9), small=i % 2 == 1)
    for s in (-1, 1):                                                                            # goggles above the brow
        at, out = np.array((s * 5.1, -10.4, 180.0)), np.array((s * 0.22, -0.74, 0.62))
        M = frame(out, at)
        g.add(g.T if g.n else "Brass", lathe([(3.9, -1.2), (4.2, 0.4), (4.4, 1.7), (3.9, 2.2), (3.3, 2.1), (3.2, 1.3)], 32), M, light=lathe([(4.0, -1.2), (4.4, 1.7), (3.3, 2.1), (3.2, 1.3)], 12))
        g.add(g.H if g.n > 1 else "Ice", lathe([(3.3, 1.0), (2.4, 1.6), (0, 2.0)], 24), M, wear=0, light=lathe([(3.3, 1.0), (0, 1.9)], 10))
        way = onto(c, [(s * 9.2, -8, 181), (s * 11.6, -1, 181), (s * 10, 7, 180), (s * 5, 13.2, 179), (0, 14.6, 178.6)], 0.4)
        g.cord(way, 0.85, "Leather", 16, flat=0.35, up=(0, 0, 1))
        g.dial((s * 13.2, 1.5, 170), (s, 0, 0.05), 3.0, hands=False, ticks=0, face="Steel") if g.n else g.add("Brass", lathe([(2.6, -0.6), (2.6, 0.5), (1.6, 0.9), (0, 0.9)], 20), frame((s, 0, 0), (s * 13.0, 1.5, 170)))
    if g.n > 1:
        f = c.copy()                                                                             # a fin along the crown
        f.f[:] = np.minimum(9, (lambda x, y, z: np.maximum(np.abs(x) - 0.5, np.sqrt((y - 3) ** 2 * 0.8 + (z - 171) ** 2) - 18.0 - 1.1 * np.abs(np.sin(np.arctan2(z - 171, y - 3) * 7))))(*f.axes()[1:]))
        f.both(both(lambda x, y, z: 176 - z, lambda x, y, z: -c.f * 0 - 9))
        g.skin(g.T, f, 9000, 700)
        g.gem((0, -10.9, 184.4), (0, -0.7, 0.8), 1.6)


@row("Middle", say="Knotted net over a linen coif, hung with corks and a fish hook")
def NetCoif(g):
    c = cap(11.6, 13.4, 13.4, 146, up=3, side=9)
    c.add(turned([(18.5, 148.5), (16, 154), (12, 160), (11, 166)], (0, 2.2, 0), None, 0.92), 5)
    c.push(folds(0.25, 1, 2))
    c.shell(1.2)
    cut = both(face(168.8, 8.4, 10.2, 1), under(149.5))
    c.both(cut)
    g.skin("Linen", c, 20000, 1900, wear=0.4, cover=0.15)

    def net(x, y, z, w=3.1, half=0.27):
        a = np.arctan2(x, -(y - 1.5)) * 11.5
        v = z - 150 + 0.22 * np.abs(a)
        p, q = (a + v) / w, (a - v) / w
        return np.minimum(np.abs((p + 0.5) % 1 - 0.5), np.abs((q + 0.5) % 1 - 0.5)) * w * 0.7 - half
    lift, plain = c.copy(), c.copy()
    lift.f = np.maximum(c.f - 0.55, -(c.f + 0.4))
    lift.both(both(net, face(168.8, 9.0, 10.9, 1)))
    plain.f = np.maximum(c.f - 0.65, -(c.f + 0.4))
    plain.both(both(lambda x, y, z: net(x, y, z, 6.6, 0.5), face(168.8, 9.0, 10.9, 1)))
    g.skin("Kelp" if g.n < 1 else "Leather" if g.n < 2 else g.T, lift, 34000, 3000, wear=0.6, coarse=plain)
    g.rope(onto(c, [(math.sin(a) * 9.2, -12 + 1.6 * math.sin(a) ** 2, 168.8 + math.cos(a) * 11) for a in np.linspace(0, math.tau, 41)[:-1]], 0.3), 0.85, "Linen" if g.n < 2 else g.T, closed=True)
    for i, a in enumerate(np.linspace(-150, 150, 7 + 2 * g.n)):
        t = math.radians(a)
        p = np.array((math.sin(t) * 19.4, 2.0 - math.cos(t) * 18.6, 151.6))
        s = 1.7 + 0.4 * (i % 2)
        ball = lathe([(0, -s), (s * 0.7, -s * 0.8), (s, -s * 0.2), (s, s * 0.3), (s * 0.6, s * 0.9), (0, s)], 18)
        slot = "Wood" if i % 2 == 0 or not g.n else g.H if g.n > 1 else "Ice"
        g.add(slot, ball, move(p), wear=0.5, light=lathe([(0, -s), (s, 0), (0, s)], 7))
        g.add(g.T, ring(s * 0.95, 0.24, 18, 6), move(p), small=True)
    band = lane(onto(c, [(-11.5, -4, 177), (-7, -10.4, 178.5), (0, -13, 179), (7, -10.4, 178.5), (11.5, -4, 177), (11, 6, 175), (0, 15, 173.5), (-11, 6, 175), (-11.5, -4, 177)], 0.5), 60)[:-1]
    g.cord(band, 0.9, g.T if g.n else "Leather", flat=0.5, closed=True)
    g.gem((0, -14.0, 179), (0, -1, 0.4), 1.7)
    if g.n:
        for s in (-1, 1):                                                                        # coral-free sea fans of bone at the temples
            for i in range(4):
                g.add("Bone" if g.n < 2 else g.T, sweep(lane([(s * 11.4, -3, 176), (s * (14 + i), -4 + 2.4 * i, 181 + i), (s * (15.4 + 1.2 * i), -4 + 5 * i, 186.5 - 1.0 * i)], 9), [0.75, 0.5, 0.12], 7))
    if g.n > 1:
        hook = [(0, -14.6, 181), (0, -16.4, 186), (0, -14.6, 191), (0, -11.4, 191.6), (0, -9.8, 188.6), (0, -11.2, 186.4)]
        g.cord(hook, 0.55, g.T, 22)


@row("Middle", say="Steel cap with a hooked visor and wing feathers")
def GullVisor(g):
    c = cap(11.9, 13.9, 13.9, 154, up=5, side=9)
    c.add(turned([(14.6, 154.8), (12.4, 161), (11.9, 168)], (0, 4.0, 0), None, 0.92), 4)
    c.push(lambda x, y, z: 0.8 * np.exp(-(x / 1.1) ** 2) * step01(172, 180, z))
    c.shell(1.3)
    cut = both(face(165.6, 8.8, 12.6, 0, 2.4), under(156, -0.12))
    c.both(cut)
    g.skin("Steel", c, 24000, 2100)
    g.skin(g.T, edging(c, cut, 1.2, 0.4), 9000, 800)
    v = Clay((-17, -34, 162), (17, 6, 192), 0.32)                                                 # the visor, a beak
    v.add(egg((0, -0.4, 174.6), (13.0, 15.6, 9.0)))
    v.add(path([(0, -10, 176.2), (0, -19, 175.6), (0, -25.5, 172.0), (0, -28.6, 166.4)], [6.4, 4.6, 2.6, 0.5]), 3)
    v.push(lambda x, y, z: 0.5 * np.exp(-(x / 0.8) ** 2))
    v.shell(1.2)

    def beak(x, y, z):
        eye = 1 - np.sqrt(((np.abs(x) - 5.4) / 3.2) ** 2 + ((z - 173.4 - 0.32 * (np.abs(x) - 5)) / 1.35) ** 2)
        return np.maximum(np.maximum(y - 1.0, 170.4 + 0.10 * np.abs(x) - z - 5.5 * step01(-16, -27, y)), eye * 1.35)
    v.both(beak)
    g.skin(g.T if g.n else "Steel", v, 18000, 1700)
    if g.n:
        g.skin("Steel" if g.n < 2 else g.H, inlay(v, lambda x, y, z: np.maximum(np.abs((np.abs(x) - 2.6 - 0.34 * (y + 26))) - 0.34, y + 6), 0.22), 7000, 300, wear=0.2)
    for s in (-1, 1):
        g.add(g.T, lathe([(2.9, -0.4), (2.9, 0.6), (2.0, 1.1), (1.1, 1.2), (0.9, 1.7), (0, 1.8)], 26), frame((s, 0, 0.05), (s * 12.4, -0.5, 174)), light=lathe([(2.9, -0.4), (2.6, 0.9), (0, 1.6)], 10))
        for i in range(3 + g.n):
            g.add("Fur" if (i % 2 == 0 or g.n < 2) and g.n < 2 else (g.T if i % 2 == 0 else "Bone"), feather(17 + 2.5 * g.n - 2.4 * i, 2.7, 0.18, cut=0.2),
                  frame((s * 0.92, -0.3, 0.2), (s * 13.2, 0.5 + 0.8 * i, 175 - 1.4 * i), (s * 0.28, 0.84, 0.72 - 0.24 * i)))
    g.gem((0, -17.0, 181.4), (0, -0.5, 0.85), 1.5 + 0.35 * g.n)
    if g.n > 1:
        for i in range(6):
            t = i / 5
            p = np.array((0, -8 + 19 * t, 187.6 - 5.5 * (t - 0.35) ** 2 * 4 * (t > 0.35)))
            g.add(g.T, feather(8.5 - 1.2 * abs(i - 2), 1.7, 0.2), frame((1, 0, 0), p, (0, 0.62, 0.78)))


@row("Middle", say="Round helm with one great window on a hinge")
def PortHelm(g):
    c = cap(12.8, 14.2, 14.4, 153, up=4, side=8)
    c.add(turned([(15.4, 154), (15.4, 156.5), (12.6, 160), (12.4, 166)], (0, 1.6, 0), None, 0.95), 3)
    c.push(lambda x, y, z: 0.12 * noise(x, y, z, 4))
    c.shell(1.5)
    hole = lambda x, y, z: np.minimum(8.4 - np.sqrt(x * x + (z - 170) ** 2), 0 - y)
    c.both(both(hole, under(154.4)))
    main = "Rust" if g.n == 0 else "Brass"
    g.skin(main, c, 26000, 2300)
    seam = lambda x, y, z: np.minimum(np.minimum(np.abs(np.abs(x) - 0.0) - 1.2, np.abs(y - 1.0) - 1.2), np.abs(z - 160.5) - 0.9)
    s_ = inlay(c, lambda x, y, z: np.maximum(seam(x, y, z), 9.8 - np.where(y < 0, np.sqrt(x * x + (z - 170) ** 2), 99)), 0.42)
    g.skin(g.T, s_, 14000, 1300)
    front = frame((0, -1, 0), (0, -11.8, 170))
    g.add(g.T, lathe([(8.2, -1.8), (10.6, -1.2), (10.9, 1.4), (9.9, 2.7), (8.6, 2.6), (8.2, 1.4)], 56), front, light=lathe([(8.2, -1.8), (10.9, 0.6), (9.9, 2.7), (8.4, 2.2)], 20))
    for i in range(10):
        a = math.tau * (i + 0.5) / 10
        g.add("Steel", lathe([(0.85, 0), (0.85, 0.7), (0.55, 1.1), (0, 1.15)], 6), front @ move(math.cos(a) * 9.6, math.sin(a) * 9.6, 2.3), small=i % 2 == 1)
    for a in ((0, 90) if g.n == 0 else (45, 135) if g.n == 1 else (0, 60, 120)):                    # guard bars
        g.add(g.T if g.n else "Steel", sweep(lane([(-8.6, 0, 2.2), (-4.4, 0, 4.4), (0, 0, 5.0), (4.4, 0, 4.4), (8.6, 0, 2.2)], 13), 0.6, 9), front @ turn(a))
    g.add("Steel", lathe([(1.1, -3), (1.1, 3)], 14), frame((0, 0, 1), (-11.6, -13.0, 170)))
    g.add(g.T, box((2.2, 2.4, 3.4), 0.4), move(11.6, -13.0, 170))
    for s in (-1, 1):
        g.add(g.T, lathe([(3.6, -0.8), (3.8, 0.8), (3.1, 1.5), (2.8, 0.9)], 28), frame((s, 0, 0.1), (s * 12.6, 2, 172)), light=lathe([(3.6, -0.8), (3.8, 0.8), (0, 1.2)], 10))
        g.add(g.H if g.n else "Ice", lathe([(2.9, 0.6), (2.0, 1.1), (0, 1.35)], 20), frame((s, 0, 0.1), (s * 12.6, 2, 172)), wear=0, light=lathe([(2.9, 0.6), (0, 1.3)], 8))
    g.add(g.T, lathe([(3.2, -0.6), (3.2, 0.7), (1.5, 1.2), (1.3, 2.6), (2.2, 3.4), (1.8, 4.6), (0, 5.0)], 26), move(0, 1, 185.6), light=lathe([(3.2, -0.6), (1.3, 1.6), (2.2, 3.4), (0, 5)], 9))
    if g.n:
        g.gem((0, 1, 190.2), (0, 0, 1), 1.4, high=1.3)
    if g.n > 1:
        for s in (-1, 1):
            g.cord([(s * 13.8, 3, 174), (s * 18.5, 5, 180), (s * 15, 10, 188), (s * 6, 11, 189.5), (0, 6, 188)], 0.9, g.T, 22)
        crest_star(g, (0, -12.8, 184.6), (0, -0.75, 0.7), 4.4, 12)


@row("Heavy", say="War helm that lay in the sea: plates under barnacles, a shell comb")
def BarnacleHelm(g):
    c = cap(12.9, 14.6, 14.4, 152, up=6, side=9)
    c.add(turned([(16.5, 153), (13.2, 160), (12.8, 167)], (0, 1.6, 0), None, 0.95), 4)
    c.add(cone((0, -11, 166), (0, -15.5, 160), 7, 4.4), 5)
    c.push(lambda x, y, z: 0.35 * fbm(x, y, z, 5, 4, 2))
    c.shell(1.7)

    def cut(x, y, z):
        slit = np.minimum((1 - np.sqrt(((np.abs(x) - 5.0) / 5.4) ** 2 + ((z - 171.4 - 0.18 * (np.abs(x) - 5)) / 1.75) ** 2)) * 1.7, -3 - y)
        low = np.minimum(0.95 + 0.05 * (168 - z) - np.abs(x), np.minimum(169.5 - z, -3 - y))
        return np.maximum(np.maximum(slit, low), 154 - z)
    c.both(cut)
    g.skin("Steel", c, 30000, 2600, wear=1.0, cover=0.35)
    g.skin(g.T, edging(c, lambda x, y, z: np.minimum(cut(x, y, z), 9), 1.1, 0.5), 11000, 1000)
    comb = Clay((-6, -20, 172), (6, 24, 202), 0.32)                                                # a scallop on edge
    big = 1 + 0.12 * g.n

    def shell(x, y, z):
        u, v = y - 2, z - 176
        r, a = np.sqrt(u * u + v * v), np.arctan2(v, u)
        edge = (15.5 + 0.8 * np.cos(a * 18)) * big * (0.78 + 0.30 * np.sin(np.clip(a, 0, math.pi)))
        thick = 1.0 + 0.55 * np.cos(a * 18) - 0.02 * r + 1.6 * step01(9, 2, r)
        return np.maximum(np.maximum(np.abs(x) - np.maximum(thick, 0.45), r - edge) * 0.8, 1 - v)
    comb.f[:] = np.minimum(9, shell(*comb.axes()[1:]))
    comb.push(lambda x, y, z: 0.12 * np.sin(np.sqrt((y - 2) ** 2 + (z - 176) ** 2) * 2.6))
    g.skin("Shell" if g.n < 2 else g.T, comb, 15000, 1400, wear=0.7)
    rng = g.rng
    spots = [(rng.uniform(-14, 4), rng.uniform(-9, 15), rng.uniform(158, 186)) for _ in range(26)] + [(rng.uniform(4, 14), rng.uniform(4, 15), rng.uniform(156, 172)) for _ in range(8)]
    barnacles(g, c, spots, 2.3)
    for s in (-1, 1):                                                                            # whelks grown fast at the temples
        W = frame((s * 0.80, 0.42, 0.42), (s * 11.6, -0.5, 174.5))
        big_ = 1.0 + 0.12 * g.n
        prof = [(3.0, -1.0), (4.1, 0.6), (3.5, 2.2), (3.6, 2.5), (2.9, 4.2), (3.0, 4.5), (2.2, 6.3), (2.3, 6.6), (1.5, 8.4), (1.5, 8.7), (0.7, 11.0), (0, 13.5)]
        g.add("Shell" if g.n < 2 else g.T, lathe([(r * big_, z * big_) for r, z in prof], 26, lobe=lambda t: 1 + 0.06 * np.sin(8 * t)), W, wear=0.6, light=lathe([(r * big_, z * big_) for r, z in prof[1::2]], 9))
        g.add(g.T, ring(4.2 * big_, 0.55, 30, 8), W @ move(0, 0, 0.4), light=ring(4.2 * big_, 0.6, 11, 4))
        if g.n:
            g.gem((s * 12.9, -4.6, 164.5), (s * 0.95, -0.4, 0), 1.4)
    g.gem((0, -14.2, 177.5), (0, -1, 0.45), 1.5 + 0.35 * g.n)
    if g.n > 1:
        for s in (-1, 1):
            g.chain(lane([(s * 13.6, -6, 161), (s * 9, -14, 157.6), (s * 1.5, -17.6, 159.6)], 20), 0.8, g.T)


@row("Heavy", say="Iron cage helm that carries its own lamp on the crown")
def LanternHelm(g):
    c = cap(12.8, 14.4, 13.6, 153, up=4, side=8)
    c.add(turned([(16.0, 154), (13.4, 159), (12.8, 166)], (0, 1.6, 0), None, 0.95), 4)
    c.shell(1.6)

    def cut(x, y, z):
        q = (x + 1.35) % 2.7 - 1.35
        slots = np.minimum(np.minimum(0.72 - np.abs(q), 9.8 - np.abs(x)), np.minimum(5.6 - np.abs(z - 169.0), -2 - y))
        return np.maximum(slots, 155 - z)
    c.both(cut)
    g.skin("Steel" if g.n else "Rust", c, 26000, 2500)
    g.skin(g.T, inlay(c, lambda x, y, z: np.minimum(np.abs(z - 177.2) - 1.1, np.minimum(np.abs(z - 161.2) - 1.0, np.maximum(np.abs(y - 1) - 1.1, 161 - z))), 0.45), 14000, 1200)
    g.rivets(c, [(math.sin(a) * 15, 1 - math.cos(a) * 16, z) for z in (177.2, 161.2) for a in np.linspace(0, math.tau, 13)[:-1]], 0.62, "Brass")
    top = np.array((0, 1.0, 184.2))
    g.add(g.T, lathe([(7.4, -1.6), (7.6, 0), (6.6, 1.0), (5.2, 1.4)], 40), move(top), light=lathe([(7.4, -1.6), (7.4, 0.4), (5.2, 1.4)], 14))
    high = 10.5 + 1.5 * g.n
    bars = 6 if g.n < 2 else 8
    for i in range(bars):
        a = math.tau * i / bars
        d = np.array((math.sin(a), math.cos(a), 0))
        g.cord([top + d * 5.9 + (0, 0, 1), top + d * (6.8 + 0.6 * g.n) + (0, 0, high * 0.5), top + d * 4.6 + (0, 0, high + 0.6)], 0.5, g.T, 9)
    f = 1.0 + 0.12 * g.n
    g.add("Amber" if not g.n else g.H, lathe([(0, 1.2), (2.6 * f, 2.6), (3.5 * f, 5.0), (2.4 * f, 7.8), (0.8 * f, 10.2), (0, 11.2)], 22, lobe=lambda t: 1 + 0.10 * np.sin(5 * t)), move(top), wear=0, light=lathe([(0, 1.2), (3.4 * f, 5), (0, 11)], 8))
    g.add(g.T, lathe([(6.6, high), (6.8, high + 0.8), (4.2, high + 2.6), (1.6, high + 4.0), (1.2, high + 5.4), (1.8, high + 6.4), (0, high + 7.4)], 32), move(top), light=lathe([(6.6, high), (4.2, high + 2.6), (1.4, high + 4.4), (0, high + 7)], 12))
    for s in (-1, 1):
        g.add(g.T, lathe([(3.4, -0.6), (3.4, 0.8), (2.2, 1.4), (0, 1.5)], 24), frame((s, 0, 0), (s * 12.8, 1, 169)))
        if g.n:
            g.gem((s * 14.2, 1, 169), (s, 0, 0), 1.4)
            g.chain(lane([(s * 6.8, 1, 194), (s * 14, 1, 190), (s * 15.6, 1, 180), (s * 14.4, 1, 171.4)], 30), 0.75, g.T)
    if g.n > 1:
        for i in range(8):
            a = math.tau * (i + 0.5) / 8
            d = np.array((math.sin(a), math.cos(a), 0))
            g.add(g.T, lathe([(0.8, 0), (0.55, 2), (0, 5.2)], 8), frame(d + (0, 0, 0.75), top + d * 6.8 + (0, 0, high + 0.4)))
    g.gem((0, -14.8, 177.2), (0, -1, 0.25), 1.5 + 0.3 * g.n)


@row("Heavy", say="Cast bell with an eye slit, still marked by its founder")
def BellHelm(g):
    c = Clay((-21, -21, 152), (21, 23, 200), 0.38)
    prof = [(17.2, 153.5), (17.4, 155.0), (15.6, 157.5), (14.1, 162), (13.4, 170), (12.6, 177), (10.6, 183), (7.4, 186.4), (4.6, 187.6), (0.5, 188)]
    c.add(turned(prof, (0, 1.2, 0), None, 1.05))
    c.push(lambda x, y, z: 0.10 * noise(x, y, z, 3) + 0.45 * np.exp(-((z - 159.6) / 0.5) ** 2) + 0.45 * np.exp(-((z - 161.4) / 0.35) ** 2) + 0.4 * np.exp(-((z - 180.6) / 0.45) ** 2))
    c.shell(1.8)
    eye = lambda x, y, z: np.minimum(np.minimum(1.35 + 0.05 * np.abs(x) - np.abs(z - 171), 9.8 - np.abs(x)), -2 - y)
    crackw = lambda x, y, z: np.minimum(0.34 + 0.05 * (169 - z) - np.abs(x - 4.6 - 0.9 * np.sin(z * 0.8) - 0.12 * (169 - z)), np.minimum(np.minimum(167.5 - z, z - 150), -2 - y)) if g.n == 0 else -9 + 0 * x
    breath = lambda x, y, z: np.minimum(0.75 - np.sqrt(((np.abs(x) + 1.5) % 3 - 1.5) ** 2 + ((z - 163.8 + 1.5) % 3 - 1.5) ** 2), np.minimum(np.minimum(6.6 - np.abs(x), 4 - np.abs(z - 165)), -2 - y)) if g.n else -9 + 0 * x
    cut = both(eye, crackw, breath)
    c.both(cut)
    g.skin("Brass" if g.n < 2 else "Steel", c, 32000, 2800, cover=0.3 - 0.1 * g.n)
    g.skin(g.T, edging(c, eye, 1.3, 0.6), 7000, 600)
    g.skin(g.T, inlay(c, lambda x, y, z: np.abs(z - 156.0) - 1.4, 0.35), 9000, 800)
    if g.n:
        def runes(x, y, z):                                                                      # marks of the founder round the shoulder
            u = np.arctan2(x, -(y - 1.2)) * 12.2
            k = np.floor(u / 2.6)
            v, w = z - 177.4, u - (k + 0.5) * 2.6
            s = np.sin(k * 12.9898) * 43758.5
            s = s - np.floor(s)
            stem = np.maximum(np.abs(w + 0.5) - 0.2, np.abs(v) - 1.45)
            arm = np.maximum(np.abs(v - (s - 0.5) * 2 - 0.7 * w) - 0.2, np.abs(w) - 0.75)
            dot = np.sqrt((w - 0.5) ** 2 + (v + (s - 0.5) * 2) ** 2) - 0.36
            return np.minimum(np.minimum(stem, arm), dot)
        g.skin(g.T if g.n < 2 else g.H, inlay(c, runes, 0.28), 14000, 900, wear=0.4)
    top = move(0, 1.2, 187)
    g.add(g.T, lathe([(4.0, -0.6), (3.2, 1.0), (1.8, 1.8), (1.8, 3.0)], 26), top)
    for a in (0, 90):
        g.add(g.T, sweep(lane([(-3.4, 0, 1.4), (-3.6, 0, 5.4), (0, 0, 8.4), (3.6, 0, 5.4), (3.4, 0, 1.4)], 17), 0.85, 10), top @ turn(a), light=sweep(lane([(-3.4, 0, 1.4), (-3.6, 0, 5.4), (0, 0, 8.4), (3.6, 0, 5.4), (3.4, 0, 1.4)], 7), 0.9, 5))
    if g.n:
        for i in range(6):
            a = math.tau * (i + 0.5) / 6
            d = np.array((math.sin(a), -math.cos(a), 0))
            p = np.array((0, 1.2, 156)) + d * 17.6
            g.gem(p, d, 1.35) if i % 2 == 0 or g.n > 1 else g.add(g.T, lathe([(1.4, -0.2), (1.1, 0.8), (0, 1.1)], 14), frame(d, p))
    if g.n > 1:
        for s in (-1, 1):
            for i in range(3):
                g.add(g.T, sweep(lane([(s * 13.0, 1 + 1.6 * i, 176 - 2 * i), (s * (18 + i), 3 + 2 * i, 180 - i), (s * (20.5 + i), 6 + 3 * i, 188 - 3 * i)], 12), [1.3, 0.9, 0.12], 9, flat=0.5))


@row("Heavy", say="Little observatory: a dome with an open shutter and a spyglass")
def DomeHelm(g):
    c = Clay((-20, -24, 152), (20, 23, 198), 0.38)
    c.add(turned([(13.6, 160), (13.6, 172)], (0, 1, 0), None, 1.08))
    c.add(egg((0, 1, 173), (14.6, 15.4, 14.6)), 1.0)
    c.add(turned([(16.8, 153.5), (13.6, 160.5)], (0, 1, 0), None, 1.0), 3)
    c.push(lambda x, y, z: 0.42 * np.exp(-((((np.arctan2(x, y - 1) / math.tau * 12) + 0.5) % 1 - 0.5) / 0.05) ** 2) * step01(174, 176, z))
    c.shell(1.7)

    def cut(x, y, z):
        shutter = np.minimum(np.minimum(2.9 - np.abs(x), z - 174.8), 7.5 - y)
        eyes = np.minimum((1 - np.sqrt(((np.abs(x) - 5.0) / 3.4) ** 2 + ((z - 168.6) / 2.2) ** 2)) * 2, -2 - y)
        return np.maximum(np.maximum(shutter, eyes), 154.6 - z)
    c.both(cut)
    g.skin("Steel" if g.n < 2 else "Slate", c, 30000, 2700)
    g.skin(g.T, edging(c, cut, 1.0 + 0.2 * g.n, 0.45), 12000, 1100)
    g.skin(g.T, inlay(c, lambda x, y, z: np.abs(z - 173.4) - 1.1, 0.55), 9000, 800)
    g.rivets(c, [(math.sin(a) * 16, 1 - math.cos(a) * 17, 173.4) for a in np.linspace(0, math.tau, 17)[:-1]], 0.55, "Brass")
    inner = Clay((-6, -20, 172), (6, 12, 190), 0.4)                                                # what shines through the shutter
    inner.add(egg((0, 1, 173), (13.4, 14.2, 13.4)))
    inner.shell(0.9)
    inner.both(lambda x, y, z: np.maximum(np.abs(x) - 3.6, np.maximum(174 - z, y - 8)))
    g.skin("Ice" if g.n < 1 else g.H, inner, 4000, 350, wear=0)
    d = unit((0, -0.62, 0.78))
    M = frame(d, np.array((0, -5.2, 180.0)))
    long_ = 8.5 + 2.2 * g.n
    g.add(g.T, lathe([(2.0, -2), (2.0, 3.2), (2.5, 3.3), (2.5, 4.3), (1.8, 4.4), (1.8, long_ - 1), (2.6, long_), (2.6, long_ + 1.2), (2.1, long_ + 1.2), (2.0, long_ + 0.6)], 26), M,
          light=lathe([(2.0, -2), (2.0, 4), (1.8, long_ - 1), (2.6, long_), (2.6, long_ + 1.2), (0, long_ + 0.8)], 9))
    g.add(g.H if g.n else "Ice", lathe([(2.05, long_ + 0.5), (1.4, long_ + 0.95), (0, long_ + 1.1)], 20), M, wear=0)
    for s in (-1, 1):
        g.add(g.T, cog(3.4 + 0.5 * g.n, 12, 1.0), frame((s, 0, 0.1), (s * 14.4, 1, 176.5)), light=cog(3.4 + 0.5 * g.n, 6, 1.0))
        g.add("Brass", lathe([(1.6, 0), (1.6, 1.0), (0.8, 1.5), (0, 1.5)], 16), frame((s, 0, 0.1), (s * 14.6, 1, 176.5)))
    if g.n:
        g.add(g.T, ring(18.2, 0.55, 72, 8, 1.04), move(0, 1, 176) @ turn(24, "x"), light=ring(18.2, 0.6, 26, 4, 1.04))
        for a in (30, 150, 255):
            t = math.radians(a)
            p = (move(0, 1, 176) @ turn(24, "x") @ np.array((math.cos(t) * 18.2, math.sin(t) * 18.9, 0, 1)))[:3]
            g.add(g.H, lathe([(1.5 * math.cos(q), 1.5 * math.sin(q)) for q in np.linspace(-1.5, 1.5, 10)], 16), move(p), wear=0, light=lathe([(0, -1.5), (1.5, 0), (0, 1.5)], 7))
    if g.n > 1:
        g.add(g.T, star(5.0, 8, 1.2), frame((0, 0.75, 0.66), (0, 10.4, 185.6)))
        g.add(g.T, ring(20.6, 0.4, 72, 8, 1.0), move(0, 1, 178) @ turn(-18, "x") @ turn(20, "y"), light=ring(20.6, 0.45, 26, 4))
