"""Ten bracers with hand plates, ten boots with instep plates, ten belts and eight lanterns for the armour of round four. Limbs are the left ones."""
from art4b_armour_kit import *  # noqa: F401,F403
from art4b_armour_kit import np, math
from art4b_armour_heads import both, barnacles

ROWS = {}
EL, WR, KN, AN = (np.array(J[k], float) for k in ("lowerarm_l", "hand_l", "calf_l", "foot_l"))
FORE, SHIN = frame(WR - EL, EL, (0, -1, 0)), frame(AN - KN, KN, (0, -1, 0))
_d = unit(np.array(J["middle_01_l"], float) - WR)
_a = np.array(J["pinky_01_l"], float) - np.array(J["index_01_l"], float)
BACK = unit(np.cross(_d, _a))                                  # out of the back of the hand
HAND = frame(BACK, WR, _d)                                     # x to the fingers, z out of the back
ARMOUT = unit(np.array((0.72, 0.10, 0.62)) - unit(WR - EL) * (np.array((0.72, 0.10, 0.62)) @ unit(WR - EL)))    # the side of the forearm that the camera sees
SHINOUT = np.array((0.25, -0.97, 0.0))
ZERO = (0.0, 0.0, 0.0)
PEL = tuple(float(x) for x in J["pelvis"])


def row(kind, name, weight, bone, at, say, make, basis=None):
    ROWS[name] = dict(make=make, weight=weight, kind=kind, bone=bone, at=at, say=say, **(dict(basis=basis) if basis is not None else {}))


def glove(weight, say):
    def keep(fn):
        row("Glove", "Glove" + fn.__name__[1:], weight, "lowerarm_l", tuple(EL), say, fn, FORE)
        return fn
    return keep


def boot(weight, say):
    def keep(fn):
        row("Boot", "Boot" + fn.__name__[1:], weight, "calf_l", tuple(KN), say, fn, SHIN)
        return fn
    return keep


def on_limb(M, L, t, deg, r, side=None):
    """A frame on a sleeve: share of the way, degrees from the side that is seen, radius. Local z looks out, x runs along the limb."""
    z = np.asarray(M)[:3, 2]
    s = unit(side - z * (side @ z))
    o = np.cross(z, s)
    a = math.radians(deg)
    out = s * math.cos(a) + o * math.sin(a)
    return frame(out, np.asarray(M)[:3, 3] + z * L * t + out * r, z)


def bands(M, L, places, wide):
    def fn(x, y, z):
        w = local(M, x, y, z)[2] / L
        return np.min([np.abs(w - p) * L - wide for p in places], 0)
    return fn


def side_of(M, side):
    """Angle round the limb, 0 at the side that is seen."""
    z = np.asarray(M)[:3, 2]
    s = unit(side - z * (side @ z))
    o = np.cross(z, s)

    def fn(x, y, z_):
        X, Y, Z = x - M[0, 3], y - M[1, 3], z_ - M[2, 3]
        return np.arctan2(X * o[0] + Y * o[1] + Z * o[2], X * s[0] + Y * s[1] + Z * s[2])
    return fn


# ---------------------------------------------------------------- Bracers

def cuff(profile, thick=1.0, h=0.3, squash=1.0):
    return limb(EL, WR, profile, h, thick, 9.0, squash)


def lacing(g, M, L, r0, r1, t0=0.25, t1=0.85, deg=-120, side=ARMOUT, n=6):
    for i in range(n):
        t = t0 + (t1 - t0) * i / (n - 1)
        r = r0 + (r1 - r0) * i / (n - 1)
        a, b = on_limb(M, L, t, deg - 13, r, side)[:3, 3], on_limb(M, L, t + 0.05, deg + 13, r, side)[:3, 3]
        g.cord([a, (a + b) / 2 + unit((a + b) / 2 - (M[:3, 3] + M[:3, 2] * L * t)) * 0.5, b], 0.26, "Linen", 5, small=True)


@glove("Light", "Waxed glove cuff, turned over, with a button strap")
def gWaxed(g):
    c, M, L = cuff([(0.12, 6.9), (0.3, 6.5), (0.7, 5.7), (0.95, 5.2)], 1.0)
    c.push(lambda x, y, z: 0.28 * np.sin(local(M, x, y, z)[2] * 1.5 + 1.4 * np.sin(side_of(M, ARMOUT)(x, y, z) * 2)))
    g.skin("Leather", c, 14000, 1300, cover=0.1)
    f, _, _ = cuff([(0.02, 8.9), (0.10, 8.3), (0.28, 7.2)], 1.0)
    f.push(lambda x, y, z: 0.35 * np.sin(side_of(M, ARMOUT)(x, y, z) * 9))
    f.both(lambda x, y, z: 9 * (0.0) + (2.0 - np.abs(np.abs(side_of(M, ARMOUT)(x, y, z)) - math.pi) * 6))
    g.skin("Leather" if g.n < 2 else g.T, f, 10000, 900)
    g.skin(g.T if g.n else "Linen", edging(f, lambda x, y, z: (0.03 - local(M, x, y, z)[2] / L) * L, 1.0 + 0.3 * g.n, 0.3), 6000, 500)
    for i, t in enumerate((0.42, 0.62, 0.82)[: 1 + g.n]):
        r = 6.5 - 1.3 * t + 0.7
        P = [on_limb(M, L, t, a, r, ARMOUT)[:3, 3] for a in np.linspace(0, 360, 31)[:-1]]
        g.cord(P, 0.85, "Leather" if i % 2 == 0 and g.n < 2 else g.T, flat=0.3, up=M[:3, 2], closed=True)
        m = on_limb(M, L, t, 0, r + 0.3, ARMOUT)
        g.gem(m[:3, 3], m[:3, 2], 1.0 + 0.2 * g.n) if g.n else g.add(g.T, lathe([(1.1, 0), (0.9, 0.5), (0, 0.7)], 14), m)


@glove("Light", "Bracer woven of copper wire, coils at both ends")
def gWire(g):
    c, M, L = cuff([(0.14, 6.6), (0.6, 5.7), (0.96, 5.0)], 0.9)
    g.skin("Leather", c, 9000, 900)
    n = 7 + g.n
    for s in (-1, 1):
        for i in range(n):
            P = [on_limb(M, L, t, s * (t * 300) + 360 * i / n, 6.95 - 1.75 * t + 0.25 + 0.16 * math.cos(t * 40 + s), ARMOUT)[:3, 3] for t in np.linspace(0.18, 0.92, 26)]
            g.add("Brass" if g.n < 2 else g.T, sweep(P, 0.24, 6), light=sweep(P[::3], 0.3, 3))
    for t0, r in ((0.16, 7.2), (0.90, 5.6)):
        for k in range(4 + g.n):
            t = t0 + 0.028 * k
            P = [on_limb(M, L, t, a, r + 0.1, ARMOUT)[:3, 3] for a in np.linspace(0, 360, 37)[:-1]]
            g.cord(P, 0.42, g.T if g.n or k % 2 else "Brass", closed=True, small=k % 2 == 1)
    m = on_limb(M, L, 0.52, 0, 6.4, ARMOUT)
    if g.n:
        g.add(g.T, lathe([(3.0, -0.4), (3.1, 0.6), (2.4, 1.2), (2.0, 1.1)], 28), m, light=lathe([(3.0, -0.4), (3, 0.6), (0, 1.2)], 9))
    g.gem((m @ np.array((0, 0, 0.8, 1)))[:3], m[:3, 2], 1.5 + 0.35 * g.n)
    if g.n > 1:
        for a in (-62, 62):
            q = on_limb(M, L, 0.5, a, 6.6, ARMOUT)
            g.add(g.T, sweep(lane([q[:3, 3] - M[:3, 2] * 6, q[:3, 3] + q[:3, 2] * 1.6, q[:3, 3] + M[:3, 2] * 6], 11), 0.4, 7))
            g.gem(q[:3, 3] + q[:3, 2] * 1.6, q[:3, 2], 0.9)


@glove("Light", "Grips wound with line, a small hook at the wrist")
def gLinesman(g):
    c, M, L = cuff([(0.12, 6.4), (0.6, 5.5), (0.96, 4.9)], 0.9)
    g.skin("Leather", c, 9000, 900)
    turns_ = 9
    P = [on_limb(M, L, 0.18 + 0.72 * t, 360 * turns_ * t, 6.55 - 1.35 * t + 0.35, ARMOUT)[:3, 3] for t in np.linspace(0, 1, turns_ * 22)]
    g.rope(P, 0.88, "Linen" if g.n < 2 else g.T, twist=30, cover=0.15)
    Q = [on_limb(M, L, 0.25 + 0.55 * t, 200 * t - 100, 6.9 - 1.0 * t + 0.6, ARMOUT)[:3, 3] for t in np.linspace(0, 1, 22)]
    g.cord(Q, 1.1, "Leather" if not g.n else g.T, flat=0.35, up=M[:3, 2])
    m = on_limb(M, L, 0.55, 0, 7.4, ARMOUT)
    g.cord([(m @ np.array(p + (1,)))[:3] for p in ((-3, 0, 0), (0, 0, 0.5), (3.5, 0, 0.3), (5.4, 1.4, 0.2), (4.6, 3.4, 0.2), (2.8, 3.2, 0.2))], 0.48 + 0.08 * g.n, "Steel" if not g.n else g.T, 18)
    if g.n:
        g.gem(on_limb(M, L, 0.3, 14, 7.4, ARMOUT)[:3, 3], on_limb(M, L, 0.3, 14, 7, ARMOUT)[:3, 2], 1.4 + 0.2 * g.n)
        for t, r in ((0.13, 7.0), (0.94, 5.4)):
            g.cord([on_limb(M, L, t, a, r, ARMOUT)[:3, 3] for a in np.linspace(0, 360, 31)[:-1]], 0.75, g.T, closed=True)
    if g.n > 1:
        for i in range(3):
            q = on_limb(M, L, 0.10 + 0.16 * i, 60, 7.2, ARMOUT)
            g.add(g.T, sweep([q[:3, 3], q[:3, 3] + q[:3, 2] * 3 - M[:3, 2] * 1.5, q[:3, 3] + q[:3, 2] * 4.4 - M[:3, 2] * 5], [0.9, 0.6, 0.08], 8))


@glove("Light", "Feathered cuff that opens towards the elbow")
def gFeather(g):
    c, M, L = cuff([(0.2, 6.5), (0.6, 5.5), (0.96, 4.9)], 0.9)
    g.skin("Leather", c, 9000, 900)
    for k in range(3):
        n = 11
        t = 0.62 - 0.19 * k
        for i in range(n):
            q = on_limb(M, L, t, 360 * (i + 0.5 * (k % 2)) / n, 6.7 - 1.4 * t + 0.35, ARMOUT)
            f = q @ turn(180) @ turn(-9, "y")
            slot = ("Fur", "Linen", "Fur")[k] if g.n < 2 else (g.T, "Fur", g.T)[k]
            g.add(slot, feather(8.2 + 1.7 * k, 2.0, -0.12, cut=0.1), f, shade=0.75 + 0.25 * g.rng.random(), light=feather(8.2 + 1.7 * k, 2.2, -0.12, 5, 2))
    for t, w in ((0.66, 0.8), (0.93, 0.65)):
        g.cord([on_limb(M, L, t, a, 6.1 - 0.8 * t, ARMOUT)[:3, 3] for a in np.linspace(0, 360, 31)[:-1]], w, g.T if g.n else "Leather", closed=True)
    m = on_limb(M, L, 0.78, 0, 5.8, ARMOUT)
    g.gem(m[:3, 3], m[:3, 2], 1.3 + 0.3 * g.n)
    if g.n > 1:
        for i in range(3):
            q = on_limb(M, L, 0.55, -40 + 40 * i, 6.2, ARMOUT) @ turn(180) @ turn(-24, "y")
            g.add(g.T, feather(16, 1.8, -0.10), q)


@glove("Middle", "Scaled bracer with a ridge like a fish's back")
def gScale(g):
    c, M, L = cuff([(0.05, 7.4), (0.5, 6.0), (0.96, 5.0)], 1.0)
    g.skin("Leather", c, 7000, 800)
    fan = [(2.1 * math.cos(t), 1.75 * math.sin(t)) for t in np.linspace(0, math.tau, 15)[:-1]]
    big = [(2.3 * math.cos(t), 1.9 * math.sin(t)) for t in np.linspace(0, math.tau, 7)[:-1]]
    for k in range(9):
        t = 0.90 - 0.095 * k
        n = 12
        for i in range(n):
            q = on_limb(M, L, t, 360 * (i + 0.5 * (k % 2)) / n, 7.5 - 2.5 * t + 0.45, ARMOUT) @ turn(9, "y")
            g.add(g.T if g.n and k % 3 == 1 else "Steel", slab(fan, 0.4, 0.28), q, light=slab(big, 0.4, 0.28), shade=0.85 + 0.15 * g.rng.random())
    f = Clay(np.minimum(EL, WR) - 14, np.maximum(EL, WR) + 14, 0.32)
    ang = side_of(M, ARMOUT)

    def fin(x, y, z):
        u, v, w = local(M, x, y, z)
        a = ang(x, y, z)
        r = np.sqrt(u * u + v * v)
        s = w / L
        high = 7.6 - 2.5 * s + (3.2 + 0.9 * g.n) * np.maximum(np.sin(np.clip(s * 1.05, 0, 1) * math.pi), 0) ** 0.6 * (0.82 + 0.18 * np.abs(np.sin(s * 22)))
        return np.maximum(np.maximum(np.abs(np.sin(a)) * r - 0.62, r - high), np.maximum(5 - r, np.maximum(-np.cos(a) * 9, np.maximum(0.06 - s, s - 0.95) * L)))
    f.f[:] = np.minimum(9, fin(*f.axes()[1:]))
    g.skin(g.T if g.n else "Steel", f, 7000, 650)
    for t, r in ((0.06, 7.9), (0.95, 5.5)):
        g.cord([on_limb(M, L, t, a, r, ARMOUT)[:3, 3] for a in np.linspace(0, 360, 31)[:-1]], 0.7, g.T, closed=True)
    if g.n:
        for s in (-1, 1):
            m = on_limb(M, L, 0.3, s * 48, 7.6, ARMOUT)
            g.gem(m[:3, 3], m[:3, 2], 1.2 + 0.2 * g.n)


@glove("Middle", "Bracer with a tide clock at the wrist")
def gWristDial(g):
    c, M, L = cuff([(0.06, 7.2), (0.5, 6.1), (0.96, 5.1)], 1.1)
    g.skin("Leather", c, 12000, 1200)
    p = c.copy()
    ang = side_of(M, ARMOUT)
    p.f = np.maximum(c.f - 0.75, -(c.f + 0.4))
    shape = lambda x, y, z: np.maximum(np.abs(ang(x, y, z)) * 6.2 - 7.4, np.maximum(0.10 - local(M, x, y, z)[2] / L, local(M, x, y, z)[2] / L - 0.92) * L)
    p.both(shape)
    g.skin("Steel" if g.n < 2 else g.T, p, 9000, 850)
    g.skin(g.T, edging(p, shape, 0.8, 0.3), 7000, 600)
    m = on_limb(M, L, 0.56, 0, 6.5, ARMOUT)
    g.dial(m[:3, 3], m[:3, 2], 3.7 + 0.3 * g.n, m[:3, 0], slot=g.T if g.n else "Brass")
    for t in (0.22, 0.86):
        g.cord([on_limb(M, L, t, a, 7.3 - 2.1 * t + 0.8, ARMOUT)[:3, 3] for a in np.linspace(0, 360, 31)[:-1]], 0.8, "Leather", flat=0.35, up=M[:3, 2], closed=True)
    if g.n:
        for a in (-38, 38):
            q = on_limb(M, L, 0.24, a, 7.4, ARMOUT)
            g.add(g.T, cog(2.2, 9, 0.8), q @ move(0, 0, 0.5), light=cog(2.2, 6, 0.8))
            g.gem(q[:3, 3] + q[:3, 2] * 0.8, q[:3, 2], 0.8)
    if g.n > 1:
        g.add(g.T, ring(5.8, 0.36, 48, 7), m @ turn(20, "x") @ move(0, 0, 1.4), light=ring(5.8, 0.42, 18, 4))


@glove("Middle", "A line reel on the arm, with a crank")
def gReel(g):
    c, M, L = cuff([(0.06, 7.0), (0.5, 6.0), (0.96, 5.0)], 1.1)
    g.skin("Leather", c, 12000, 1200)
    g.skin(g.T if g.n else "Leather", inlay(c, bands(M, L, (0.12, 0.90), 1.1), 0.5), 8000, 800)
    m = on_limb(M, L, 0.5, 0, 9.2, ARMOUT)
    A = m @ turn(90, "x")                                                                         # the drum lies across the arm
    r = 3.5 + 0.2 * g.n
    g.add(g.T if g.n else "Brass", lathe([(r, -3.2), (r + 0.1, -2.6), (1.6, -2.4), (1.6, 2.4), (r + 0.1, 2.6), (r, 3.2)], 32), A, light=lathe([(r, -3.2), (r, -2.5), (1.8, -2.4), (1.8, 2.4), (r, 2.5), (r, 3.2)], 11))
    P = [(A @ np.array((math.cos(a) * 2.7, math.sin(a) * 2.7, -2.2 + 4.4 * a / (math.tau * 7), 1)))[:3] for a in np.linspace(0, math.tau * 7, 126)]
    g.add("Linen" if g.n < 2 else g.H, sweep(P, 0.36, 7), light=sweep(P[::8], 0.7, 3), wear=0.2)
    for s in (-1, 1):
        g.add("Steel", box((1.2, 1.0, 5.4), 0.25), m @ move(0, s * 3.9, -1.2))
    g.add("Steel", sweep([(A @ np.array(p + (1,)))[:3] for p in ((0, 0, 3.0), (0, 0, 4.4), (2.6, 0, 4.6), (2.6, 0, 6.2))], 0.42, 8), None)
    g.add("Wood", lathe([(0.6, 0), (0.8, 0.8), (0.6, 1.9), (0, 2.1)], 12), A @ move(2.6, 0, 5.2), small=False)
    if g.n:
        g.gem((A @ np.array((0, 0, -3.3, 1)))[:3], -A[:3, 2], 1.5)
        q = on_limb(M, L, 0.86, 0, 5.8, ARMOUT)
        g.add(g.T, lathe([(1.3, -0.4), (1.3, 1.4), (0.8, 1.8), (0.7, 1.0)], 16), q)
    if g.n > 1:
        for a in (-55, 55):
            g.add(g.T, sweep([on_limb(M, L, t, a, 7.6 - 2.0 * t + 0.5 + 1.4 * math.sin(math.pi * t), ARMOUT)[:3, 3] for t in np.linspace(0.08, 0.95, 14)], 0.6, 8))


@glove("Heavy", "Hauler's gauntlet: plates over the forearm, a flared cuff")
def gHauler(g):
    c, M, L = cuff([(-0.06, 9.8), (0.06, 8.7), (0.22, 7.7), (0.6, 6.5), (0.96, 5.6)], 1.3)
    ang = side_of(M, ARMOUT)
    c.push(lambda x, y, z: 0.7 * np.exp(-(ang(x, y, z) / 0.12) ** 2))
    g.skin("Steel" if g.n else "Rust", c, 20000, 1800)
    g.skin(g.T, edging(c, lambda x, y, z: -0.055 * L - local(M, x, y, z)[2], 1.3 + 0.3 * g.n, 0.45), 8000, 700)
    for i in range(3 + (g.n > 0)):
        t = 0.34 + 0.18 * i
        b, _, _ = cuff([(t - 0.09, 8.9 - 2.7 * t), (t + 0.10, 8.3 - 2.7 * t)], 0.9)
        b.both(lambda x, y, z: np.abs(ang(x, y, z)) * 6 - 11)
        g.skin("Steel" if (i % 2 == 0 or not g.n) else g.T, b, 5000, 460)
        for s in (-1, 1):
            q = on_limb(M, L, t, s * 88, 8.6 - 2.7 * t, ARMOUT)
            g.add("Brass", lathe([(0.9, 0), (0.7, 0.5), (0, 0.8)], 10), q, small=i % 2 == 1)
    q = on_limb(M, L, 0.10, 0, 9.0, ARMOUT)
    g.gem(q[:3, 3], q[:3, 2], 1.6 + 0.4 * g.n)
    if g.n > 1:
        for i in range(3):
            q = on_limb(M, L, 0.32 + 0.18 * i, 0, 8.4 - 2.7 * (0.32 + 0.18 * i), ARMOUT)
            g.add(g.T, lathe([(1.2, -0.4), (0.8, 1.6), (0, 4.2)], 9), q)


@glove("Heavy", "Piston rods along the arm, a pressure flask")
def gPiston(g):
    c, M, L = cuff([(0.02, 8.0), (0.5, 6.6), (0.96, 5.6)], 1.2)
    g.skin("Steel" if g.n else "Rust", c, 14000, 1300)
    g.skin(g.T, inlay(c, bands(M, L, (0.08, 0.90), 1.4), 0.8), 9000, 900)
    for a in ((-34, 34) if g.n < 2 else (-52, 0, 52)):
        q = on_limb(M, L, 0.16, a, 9.0, ARMOUT)
        R = frame(on_limb(M, L, 0.86, a, 7.6, ARMOUT)[:3, 3] - q[:3, 3], q[:3, 3])
        long_ = 0.70 * L
        g.add("Brass" if g.n < 2 else g.T, lathe([(1.0, -1), (1.7, -0.6), (1.7, long_ * 0.5), (1.3, long_ * 0.54)], 18), R, light=lathe([(1.0, -1), (1.7, 0), (1.5, long_ * 0.54)], 8))
        g.add("Steel", lathe([(0.75, long_ * 0.5), (0.75, long_), (1.2, long_ + 0.1), (1.2, long_ + 1.2)], 14), R, light=lathe([(0.75, long_ * 0.5), (0.8, long_ + 1)], 6))
        g.add(g.T, ring(1.75, 0.35, 20, 6), R @ move(0, 0, long_ * 0.12), small=True)
    q = on_limb(M, L, 0.42, 96, 8.4, ARMOUT)
    F_ = frame(M[:3, 2], q[:3, 3] + q[:3, 2] * 0.4)
    g.add(g.H if g.n else "Ice", lathe([(0, -4.4), (1.7, -3.4), (1.9, 0), (1.7, 3.4), (0, 4.4)], 20), F_, wear=0, light=lathe([(0, -4.4), (1.9, 0), (0, 4.4)], 8))
    for z in (-3.0, 3.0):
        g.add(g.T, ring(1.95, 0.4, 24, 7), F_ @ move(0, 0, z))
    a, b = on_limb(M, L, 0.24, 90, 8.6, ARMOUT)[:3, 3], on_limb(M, L, 0.2, 30, 9.2, ARMOUT)[:3, 3]
    g.cord([a, (a + b) / 2 + unit((a + b) / 2 - EL) * 2.6, b], 0.5, "Brass", 11)
    if g.n:
        q = on_limb(M, L, 0.5, 0, 7.4, ARMOUT)
        g.dial(q[:3, 3], q[:3, 2], 2.0, q[:3, 0]) if g.n < 2 else g.gem(on_limb(M, L, 0.02, 0, 9.2, ARMOUT)[:3, 3], ARMOUT, 1.6)


@glove("Heavy", "Forearm plate with an anchor fluke that guards the elbow")
def gFluke(g):
    c, M, L = cuff([(0.0, 8.2), (0.3, 7.4), (0.96, 5.6)], 1.4)
    c.push(lambda x, y, z: 0.2 * fbm(x, y, z, 3.5, 2, 2))
    g.skin("Steel", c, 16000, 1500, cover=0.15)
    g.skin(g.T, inlay(c, bands(M, L, (0.90, 0.72), 0.9), 0.5), 8000, 800)
    k = Clay(np.minimum(EL, WR) - 20, np.maximum(EL, WR) + 16, 0.34)
    ang = side_of(M, ARMOUT)

    def blade(x, y, z):
        u, v, w = local(M, x, y, z)
        a, r, s = ang(x, y, z), np.sqrt(u * u + v * v), w / L
        big = 1 + 0.12 * g.n
        wide = np.interp(s, (-0.42 * big, -0.2, 0.05, 0.2, 0.75), (0.0, 4.6, 7.2, 3.4, 0.8)).astype(F)
        rr = 8.6 - 2.6 * np.maximum(s, 0) + 1.6 * np.maximum(-s, 0) * 4
        ridge = 1.3 - 0.16 * np.abs(a * r)
        return np.maximum(np.maximum(np.abs(a) * r - wide, np.abs(r - rr) - np.maximum(ridge, 0.35)), np.maximum(-0.45 * big - s, s - 0.76) * L) * 0.8
    k.f[:] = np.minimum(9, blade(*k.axes()[1:]))
    g.skin(g.T if g.n else "Steel", k, 14000, 1200)
    q = on_limb(M, L, 0.10, 0, 9.6, ARMOUT)
    g.gem(q[:3, 3], q[:3, 2], 1.8 + 0.35 * g.n)
    g.chain([on_limb(M, L, 0.5 + 0.1 * math.sin(math.radians(a)), a, 7.8, ARMOUT)[:3, 3] for a in np.linspace(30, 330, 40)], 1.0, "Steel" if g.n < 2 else g.T)
    if g.n > 1:
        barnacles(g, c, [on_limb(M, L, t, a, 7, ARMOUT)[:3, 3] for t, a in ((0.3, 60), (0.5, -70), (0.62, 40), (0.2, -50), (0.8, 90))], 1.0)


# ---- hand plates: one for each weight

# The fingers of the common skeleton at rest.
FINGERS = {
    "index_metacarpal_l": (48.139, -19.7, 103.231),
    "index_01_l": (50.532, -23.732, 99.678),
    "index_02_l": (50.992, -25.939, 96.278),
    "index_03_l": (50.806, -26.93, 93.887),
    "middle_metacarpal_l": (49.689, -18.13, 102.917),
    "middle_01_l": (52.646, -21.976, 99.222),
    "middle_02_l": (52.967, -24.274, 94.603),
    "middle_03_l": (52.388, -24.88, 92.275),
    "thumb_01_l": (46.227, -18.496, 102.958),
    "thumb_02_l": (45.19, -22.225, 100.912),
    "thumb_03_l": (45.049, -24.226, 98.567),
    "pinky_metacarpal_l": (50.945, -16.074, 101.904),
    "pinky_01_l": (53.54, -17.628, 97.968),
    "pinky_02_l": (54.546, -18.761, 94.466),
    "pinky_03_l": (54.357, -19.198, 92.482),
    "ring_metacarpal_l": (50.331, -17.133, 102.405),
    "ring_01_l": (53.689, -19.777, 98.716),
    "ring_02_l": (54.466, -21.689, 94.187),
    "ring_03_l": (54.151, -22.248, 92.015),
}
HAND_J = dict(J, **{k: np.array(v, F) for k, v in FINGERS.items()})


def hand_plate(style):
    def make(g):
        c = Clay(WR - (11, 17, 15), WR + (17, 9, 11), 0.24)
        along = float(np.linalg.norm(np.array(J["middle_01_l"], float) - WR))
        c.f[:] = resample(K.hand(HAND_J, "l", 1.0, 0.3), c)
        c.grow(0.9 if style == "Light" else 1.3)
        solid = c.copy()
        c.shell(0.8 if style == "Light" else 1.1)

        def cut(x, y, z):
            u, v, w = local(HAND, x, y, z)
            if style == "Light":
                return np.maximum(np.maximum(0.5 - u, u - along * 0.62), -9 + 0 * w)
            return np.maximum(np.maximum(-0.8 - u, u - along - 0.9 + 0.05 * v * v), 0.2 - w)
        c.both(cut)
        g.skin("Leather" if style == "Light" else "Steel", c, 9000, 900)
        g.skin(g.T if g.n else "Leather", edging(c, cut, 0.6 + 0.1 * g.n, 0.25), 6000, 500)
        top = lambda u, v: cast(solid, [(HAND @ np.array((u, v, 9, 1)))[:3]], -HAND[:3, 2], 0.0)[0][0]
        if style != "Light":
            for i in range(4):                                                                    # knuckles
                p = top(along - 0.6 - 0.25 * abs(i - 1), -3.2 + 2.1 * i)
                spike = style == "Heavy"
                g.add(g.T if g.n else "Steel", lathe([(1.05, -0.4), (0.95, 0.5), (0.5, 1.0), (0, 2.2 + 0.7 * g.n if spike else 1.1)], 12), frame(HAND[:3, 2] + 0.35 * HAND[:3, 0], p), light=lathe([(1.05, -0.4), (0, 1.8 if spike else 1.0)], 6))
            if style == "Heavy":
                g.skin(g.T, inlay(c, lambda x, y, z: np.abs(local(HAND, x, y, z)[0] - along * 0.45) - 0.55, 0.45), 4000, 350)
        g.gem(top(along * 0.42, 0.0) + HAND[:3, 2] * 0.2, HAND[:3, 2], 1.0 + 0.25 * g.n)
    return make


for _w, _n in (("Light", "Strap"), ("Middle", "Plate"), ("Heavy", "Knuckles")):
    row("Hand", "Hand" + _n, _w, "hand_l", tuple(WR), "Cover for the back of the hand, goes with every %s bracer" % _w.lower(), hand_plate(_w))


# ---------------------------------------------------------------- Boots

def shaft(profile, thick=1.0, h=0.34, squash=1.0):
    return limb(KN, AN, profile, h, thick, 9.0, squash)


def knee(g, slot, r=6.6, high=1.0, h=0.32):
    """A cap that covers the front of the knee."""
    c = Clay(KN - (14, 18, 12), KN + (14, 8, 14), h)
    c.add(egg(KN + (0, -1.6, 2.0), (r + 1.6, r + 2.2, r * 1.1)))
    c.shell(1.3)
    cut = lambda x, y, z: np.maximum(y - KN[1] + 1.0 - 0.2 * np.abs(z - KN[2]), np.abs(x - KN[0]) + 0.75 * np.abs(z - KN[2] - 2) - r * 1.32)
    c.both(cut)
    g.skin(slot, c, 7000, 650)
    g.skin(g.T, edging(c, cut, 1.0, 0.4), 5000, 420)
    return c


@boot("Light", "Felt gaiter with bound edge and a soft fold")
def bFelt(g):
    c, M, L = shaft([(0.18, 10.3), (0.24, 9.9), (0.5, 9.4), (0.75, 8.6), (0.98, 8.6)], 1.7)
    c.push(lambda x, y, z: 0.5 * np.sin(local(M, x, y, z)[2] * 0.75 + 1.4 * np.sin(side_of(M, SHINOUT)(x, y, z) * 2 + 1)) + 0.15 * noise(x, y, z, 1.6))
    g.skin("Cloth", c, 16000, 1500, wear=0.4, cover=lambda x, y, z: 0.4 * step01(22, 8, z))
    g.skin("Fur" if g.n < 2 else g.T, inlay(c, bands(M, L, (0.21,), 1.3), 1.0), 9000, 800, bump=lambda x, y, z: 0.35 * np.abs(noise(x, y, z, 1.4, 2)))
    for i, t in enumerate((0.42, 0.62, 0.82)):
        r = 10.0 - 1.6 * t + 0.6
        g.cord([on_limb(M, L, t, a, r, SHINOUT)[:3, 3] for a in np.linspace(0, 360, 31)[:-1]], 0.62, "Leather" if not g.n else g.T, closed=True, small=False)
        q = on_limb(M, L, t, 35, r + 0.4, SHINOUT)
        g.add("Bone" if not g.n else g.T, lathe([(0.4, -1.6), (0.7, 0), (0.4, 1.6)], 10), q @ turn(90, "x") @ turn(0, "y"))
    if g.n:
        q = on_limb(M, L, 0.24, 0, 11.2, SHINOUT)
        g.gem(q[:3, 3], q[:3, 2], 1.4 + 0.3 * g.n)


@boot("Light", "Boot of the gull people: feathers at the calf, a spur behind")
def bGullfoot(g):
    c, M, L = shaft([(0.22, 8.6), (0.5, 8.0), (0.98, 7.2)], 1.0)
    g.skin("Leather", c, 12000, 1200)
    g.skin(g.T if g.n else "Leather", inlay(c, bands(M, L, (0.24, 0.94), 1.0), 0.5), 8000, 800)
    for k in range(2 + (g.n > 1)):
        for s in (-1, 1):
            for i in range(4):
                q = on_limb(M, L, 0.44 + 0.15 * k + 0.02 * i, s * (68 + 26 * i), 8.4 - 0.5 * k, SHINOUT) @ turn(180) @ turn(-13 - 3 * k, "y") @ turn(g.rng.uniform(-8, 8))
                g.add(("Fur", "Linen", g.T)[k] if g.n < 2 else (g.T, "Fur", g.T)[k], feather(11.5 + g.n - 1.4 * i, 2.1, -0.14, cut=0.15), q, light=feather(11.5 + g.n - 1.4 * i, 2.3, -0.14, 5, 2))
    for s in (-1, 1):
        g.cord([on_limb(M, L, t, s * 26 * math.sin(t * 30), 9.4 - 1.6 * t, SHINOUT)[:3, 3] for t in np.linspace(0.3, 0.9, 40)], 0.34, "Linen" if not g.n else g.T, small=False)
    q = on_limb(M, L, 0.90, 180, 7.6, SHINOUT)
    g.add("Bone" if g.n < 2 else g.T, sweep(lane([q[:3, 3], q[:3, 3] + q[:3, 2] * 3.5 + (0, 0, 0.6), q[:3, 3] + q[:3, 2] * 6.5 + (0, 0, 3.0)], 9), [1.1, 0.8, 0.1], 9))
    q = on_limb(M, L, 0.26, 0, 9.2, SHINOUT)
    g.gem(q[:3, 3], q[:3, 2], 1.3 + 0.3 * g.n)


@boot("Light", "High wader, rolled at the knee")
def bWader(g):
    c, M, L = shaft([(0.02, 10.4), (0.12, 9.6), (0.5, 8.6), (0.8, 8.1), (0.98, 8.3)], 1.8)
    c.push(lambda x, y, z: 0.42 * np.sin(local(M, x, y, z)[2] * 0.9 + 1.2 * np.sin(side_of(M, SHINOUT)(x, y, z) * 2)) * step01(0.4, 0.8, local(M, x, y, z)[2] / L))
    g.skin("Leather", c, 14000, 1400, cover=lambda x, y, z: 0.5 * step01(26, 8, z))
    r = Clay(KN - (16, 16, 12), KN + (16, 16, 8), 0.34)
    r.add(hoop(KN + (0.1, 0.1, -1.6), 10.2, 1.7, to3(SHIN), 1.0, 1.0))
    r.push(lambda x, y, z: 0.25 * np.sin(side_of(M, SHINOUT)(x, y, z) * 11))
    g.skin("Linen" if not g.n else g.T, r, 8000, 700)
    for s in (-1, 1):
        q = [on_limb(M, L, t, s * 90, 10.4 - 1.4 * t, SHINOUT)[:3, 3] for t in (-0.02, 0.1, 0.24)]
        g.cord(q, 1.2, "Leather" if g.n < 2 else g.T, 9, flat=0.35, up=(0, 1, 0))
        m = on_limb(M, L, 0.24, s * 90, 10.2, SHINOUT)
        g.buckle(m[:3, 3], m[:3, 2], m[:3, 1], 2.4, 3.0, g.T)
    if g.n:
        def wave(x, y, z):
            u = side_of(M, SHINOUT)(x, y, z) * 9
            return np.maximum(waves(u, (0.40 * L - local(M, x, y, z)[2]), 7.07, 1.0, 0.3), np.abs(local(M, x, y, z)[2] - 0.4 * L) - 3)
        g.skin(g.T, inlay(c, wave, 0.3), 8000, 500)
        q = on_limb(M, L, 0.06, 0, 11.6, SHINOUT)
        g.gem(q[:3, 3], q[:3, 2], 1.4 + 0.3 * g.n)


@boot("Middle", "Boot of six buckles with a shin plate")
def bBuckle(g):
    c, M, L = shaft([(0.12, 9.0), (0.5, 8.3), (0.98, 7.6)], 1.2)
    g.skin("Leather", c, 12000, 1200)
    n = 4 + g.n
    for i in range(n):
        t = 0.24 + 0.68 * i / (n - 1)
        r = 9.2 - 1.6 * t + 0.7
        g.cord([on_limb(M, L, t, a, r, SHINOUT)[:3, 3] for a in np.linspace(0, 360, 31)[:-1]], 1.0, "Leather", flat=0.32, up=(0, 0, 1), closed=True)
        q = on_limb(M, L, t, 58, r + 0.4, SHINOUT)
        g.buckle(q[:3, 3], q[:3, 2], q[:3, 1], 2.2, 2.6, "Brass" if not g.n else g.T)
    p = c.copy()
    ang = side_of(M, SHINOUT)
    p.f = np.maximum(c.f - 1.7, -(c.f - 0.6))
    shape = lambda x, y, z: np.maximum(np.abs(ang(x, y, z)) * 8.6 - 4.6 - 1.2 * np.cos(local(M, x, y, z)[2] / L * 5), np.maximum(0.16 - local(M, x, y, z)[2] / L, local(M, x, y, z)[2] / L - 0.90) * L)
    p.both(shape)
    p.push(lambda x, y, z: 0.55 * np.exp(-(ang(x, y, z) / 0.09) ** 2))
    g.skin("Steel", p, 8000, 750)
    g.skin(g.T, edging(p, shape, 0.8 + 0.2 * g.n, 0.35), 6000, 550)
    if g.n:
        q = on_limb(M, L, 0.30, 0, 11.2, SHINOUT)
        g.gem(q[:3, 3], q[:3, 2], 1.3 + 0.3 * g.n)
    if g.n > 1:
        knee(g, g.T)


@boot("Middle", "Shin guard of cork staves under net")
def bCork(g):
    c, M, L = shaft([(0.14, 8.6), (0.98, 7.3)], 1.0)
    g.skin("Leather", c, 9000, 1000)
    for i in range(9):
        a = -96 + 24 * i
        q0, q1 = on_limb(M, L, 0.18, a, 9.7, SHINOUT), on_limb(M, L, 0.88, a, 8.6, SHINOUT)
        R = frame(q1[:3, 3] - q0[:3, 3], q0[:3, 3], q0[:3, 2])
        long_ = float(np.linalg.norm(q1[:3, 3] - q0[:3, 3]))
        wob = g.rng.uniform(0.9, 1.05)
        g.add("Wood", lathe([(1.1, 0), (1.75 * wob, 0.9), (1.75, long_ * 0.5), (1.65 * wob, long_ - 0.9), (1.1, long_)], 12, 1.0), R, shade=0.8 + 0.2 * g.rng.random(), cover=0.1, light=lathe([(1.1, 0), (1.8, 1), (1.7, long_ - 1), (1.1, long_)], 6))
    for t in (0.30, 0.54, 0.78):
        g.rope([on_limb(M, L, t + 0.012 * math.sin(math.radians(a * 7)), a, 11.6 - 1.4 * t, SHINOUT)[:3, 3] for a in np.linspace(0, 360, 49)[:-1]], 0.7, "Linen" if g.n < 2 else g.T, closed=True)
    if g.n:
        for i in range(3):
            q = on_limb(M, L, 0.30 + 0.24 * i, 0, 12.0 - 1.4 * (0.3 + 0.24 * i), SHINOUT)
            g.gem(q[:3, 3], q[:3, 2], 1.1 + 0.25 * g.n) if i != 1 or g.n > 1 else g.add(g.T, star(2.2, 8, 0.6), q)
        knee(g, "Leather" if g.n < 2 else g.T)


@boot("Middle", "Greave of scales, longest at the front")
def bScale(g):
    c, M, L = shaft([(0.10, 8.9), (0.98, 7.4)], 1.0)
    g.skin("Leather", c, 8000, 900)
    fan = [(2.6 * math.cos(t), 2.1 * math.sin(t)) for t in np.linspace(0, math.tau, 15)[:-1]]
    big = [(2.8 * math.cos(t), 2.3 * math.sin(t)) for t in np.linspace(0, math.tau, 7)[:-1]]
    for k in range(9):
        t = 0.90 - 0.09 * k
        n = 12
        for i in range(n):
            q = on_limb(M, L, t, 360 * (i + 0.5 * (k % 2)) / n, 9.3 - 1.6 * t + 0.45, SHINOUT) @ turn(180) @ turn(-9, "y")
            g.add(g.T if g.n and k % 3 == 2 else "Steel" if g.n < 2 else "Shell", slab(fan, 0.45, 0.3), q, light=slab(big, 0.45, 0.3), shade=0.85 + 0.15 * g.rng.random())
    g.cord([on_limb(M, L, 0.10, a, 10.2, SHINOUT)[:3, 3] for a in np.linspace(0, 360, 31)[:-1]], 1.0, g.T if g.n else "Leather", closed=True)
    q = on_limb(M, L, 0.10, 0, 11.0, SHINOUT)
    g.gem(q[:3, 3], q[:3, 2], 1.3 + 0.3 * g.n)
    if g.n > 1:
        for s in (-1, 1):
            for i in range(3):
                q = on_limb(M, L, 0.35 + 0.16 * i, s * 104, 9.4, SHINOUT)
                g.add(g.T, sweep(lane([q[:3, 3], q[:3, 3] + q[:3, 2] * 2.5 + (0, 1.5, 1), q[:3, 3] + q[:3, 2] * 4 + (0, 3.6, 4)], 7), [1.2, 0.8, 0.1], 8, flat=0.4))


@boot("Middle", "Springs and a brace of steel along the leg")
def bSpring(g):
    c, M, L = shaft([(0.16, 8.5), (0.98, 7.4)], 1.1)
    g.skin("Leather", c, 10000, 1100)
    g.skin(g.T if g.n else "Brass", inlay(c, bands(M, L, (0.22, 0.88), 1.5), 0.9), 9000, 900)
    for s in (-1, 1):
        q0, q1 = on_limb(M, L, 0.20, s * 78, 10.4, SHINOUT), on_limb(M, L, 0.90, s * 78, 9.6, SHINOUT)
        R = frame(q1[:3, 3] - q0[:3, 3], q0[:3, 3])
        long_ = float(np.linalg.norm(q1[:3, 3] - q0[:3, 3]))
        g.add("Steel", lathe([(0.7, 0), (0.7, long_)], 10), R)
        P = [(R @ np.array((math.cos(a) * 1.7, math.sin(a) * 1.7, 3 + (long_ - 6) * a / (math.tau * 11), 1)))[:3] for a in np.linspace(0, math.tau * 11, 154)]
        g.add("Brass" if g.n < 2 else g.T, sweep(P, 0.34, 7), light=sweep(P[::7], 0.5, 3))
        for z in (2, long_ - 2):
            g.add(g.T, lathe([(2.2, -0.7), (2.2, 0.7)], 18), R @ move(0, 0, z), light=lathe([(2.2, -0.7), (2.2, 0.7)], 7))
    q = on_limb(M, L, 0.54, 0, 8.6, SHINOUT)
    if g.n:
        g.add(g.T, cog(3.2, 11, 1.0), q @ move(0, 0, 0.6), light=cog(3.2, 7, 1.0))
        g.gem(q[:3, 3] + q[:3, 2] * 1.0, q[:3, 2], 1.2 + 0.3 * g.n)
        knee(g, "Steel" if g.n < 2 else g.T)
    else:
        g.add("Steel", box((13, 3.0, 0.9), 0.25), q @ move(0, 0, 0.3))


@boot("Heavy", "Diver's boot shaft with lead weights strapped on")
def bLead(g):
    c, M, L = shaft([(0.08, 9.6), (0.5, 8.8), (0.98, 8.4)], 1.4)
    c.push(lambda x, y, z: 0.25 * np.sin(local(M, x, y, z)[2] * 0.7))
    g.skin("Leather", c, 12000, 1200)
    for t in (0.18, 0.84):
        g.cord([on_limb(M, L, t, a, 10.6 - 1.2 * t, SHINOUT)[:3, 3] for a in np.linspace(0, 360, 31)[:-1]], 1.15, "Leather" if not g.n else g.T, flat=0.4, up=(0, 0, 1), closed=True)
    for i, a in enumerate((-62, 0, 62)):
        q = on_limb(M, L, 0.50, a, 10.0, SHINOUT)
        w = Clay((-10, -5, -2.5), (10, 5, 4), 0.32)
        w.add(block((0, 0, 0.9), (7.4 if i == 1 else 6.4, 3.3, 1.7), None, 0.9))
        w.push(lambda x, y, z: 0.22 * noise(x, y, z, 3, i) - 0.5 * np.exp(-((y / 0.5) ** 2)) * step01(1.5, 2.4, z) * (g.n < 1))
        g.loose("Slate" if g.n < 2 else "Steel", w, q, 6000, 500, wear=1.0)
        if g.n:
            g.add(g.T, box((11.5 if i == 1 else 9.6, 0.9, 0.7), 0.2), q @ move(0, 0, 2.7))
            g.gem((q @ np.array((0, 0, 2.9, 1)))[:3], q[:3, 2], 1.1 + 0.3 * g.n)
        for z in (-5.2, 5.2):
            g.add("Brass", lathe([(0.9, 0), (0.7, 0.5), (0, 0.7)], 8), q @ move(z, 0, 2.4), small=True)
    if g.n > 1:
        knee(g, g.T, 7.4)


@boot("Heavy", "Closed greave of steel with a wing at the knee")
def bGreave(g):
    c, M, L = shaft([(0.06, 9.8), (0.16, 9.2), (0.4, 9.6), (0.75, 7.9), (0.98, 8.8)], 1.3)
    ang = side_of(M, SHINOUT)
    c.push(lambda x, y, z: 0.9 * np.exp(-(ang(x, y, z) / 0.10) ** 2) + 0.35 * np.cos(ang(x, y, z) * 10) * step01(0.12, 0.3, local(M, x, y, z)[2] / L))
    g.skin("Steel", c, 20000, 1900)
    g.skin(g.T, edging(c, lambda x, y, z: np.maximum(0.065 * L - local(M, x, y, z)[2], local(M, x, y, z)[2] - 0.975 * L), 1.1 + 0.2 * g.n, 0.45), 9000, 900)
    knee(g, "Steel" if g.n < 2 else g.T, 7.6)
    for s in (-1, 1):
        for i in range(2 + g.n):
            q = KN + np.array((s * 8.4, -2.0 + 1.5 * i, 2.5 - 1.8 * i))
            g.add(g.T if g.n else "Steel", sweep(lane([q, q + (s * 3.0, 2.0, 3.0 - i), q + (s * (5.2 - 0.6 * i), 5.5, 7.5 - 2.4 * i)], 9), [1.9, 1.3, 0.1], 9, flat=0.35), light=sweep(lane([q, q + (s * 3.0, 2.0, 3.0 - i), q + (s * (5.2 - 0.6 * i), 5.5, 7.5 - 2.4 * i)], 4), [1.9, 1.3, 0.1], 5, flat=0.4))
    q = KN + np.array((0, -9.9, 2.2))
    g.gem(q, (0.05, -1, 0.1), 1.6 + 0.35 * g.n)
    if g.n:
        g.skin(g.T, inlay(c, lambda x, y, z: np.maximum(np.abs(np.abs(ang(x, y, z)) * 9 - 3.2 - 1.6 * np.sin(local(M, x, y, z)[2] * 0.42)) - 0.34, np.maximum(0.2 - local(M, x, y, z)[2] / L, local(M, x, y, z)[2] / L - 0.86) * L), 0.3), 7000, 450)


@boot("Heavy", "Boiler legging: riveted drums, a steam pipe at the side")
def bBoiler(g):
    c, M, L = shaft([(0.08, 9.0), (0.10, 10.2), (0.30, 10.6), (0.46, 10.0), (0.48, 9.0), (0.52, 9.0), (0.54, 9.8), (0.74, 10.0), (0.90, 9.2), (0.98, 8.6)], 1.4)
    g.skin("Rust" if not g.n else "Brass" if g.n < 2 else "Steel", c, 18000, 1700)
    g.skin(g.T, inlay(c, bands(M, L, (0.14, 0.42, 0.58, 0.88), 0.9), 0.45), 12000, 1200)
    for t, r in ((0.14, 10.5), (0.42, 10.5), (0.58, 10.0), (0.88, 9.4)):
        for i in range(12):
            q = on_limb(M, L, t, 30 * i + 15, r + 0.3, SHINOUT)
            g.add("Brass" if g.n != 1 else "Steel", lathe([(0.65, -0.1), (0.55, 0.45), (0, 0.75)], 8), q, small=True)
    a = [on_limb(M, L, t, 78, r, SHINOUT)[:3, 3] for t, r in ((0.22, 10.4), (0.18, 13.0), (0.5, 13.0), (0.82, 12.4), (0.80, 9.6))]
    g.cord(a, 1.0, "Brass" if not g.n else g.T, 26)
    q = on_limb(M, L, 0.29, 0, 10.6, SHINOUT)
    if g.n:
        g.dial(q[:3, 3], q[:3, 2], 2.9 + 0.2 * g.n, (1, 0, 0))
        q = on_limb(M, L, 0.70, 0, 10.0, SHINOUT)
        for i in range(4):
            g.add(g.H, box((3.4, 0.7, 0.6), 0.15), q @ move(0, -2.4 + 1.6 * i, 0.2), wear=0)
        g.add(g.T, ring(3.5, 0.5, 30, 7), q @ move(0, 0, 0.3), light=ring(3.5, 0.55, 12, 4))
    else:
        g.gem(q[:3, 3], q[:3, 2], 1.5)
    if g.n > 1:
        knee(g, g.T, 8.2)


def foot_plate(style):
    def make(g):
        c = Clay((3, -31, -2), (26, 14, 18), 0.32)
        c.f[:] = resample(K.foot(J, "l", 1.0), c)
        c.grow(1.0 if style == "Light" else 1.7)
        solid = c.copy()
        c.shell(0.9 if style == "Light" else 1.3)
        lames = style != "Light"

        def cut(x, y, z):
            d = np.maximum(-16.6 - y, 0.8 - z)
            if style == "Light":
                return np.maximum(d, np.maximum(np.abs(np.abs(y + 6.0 + 0.45 * z) - 5.0) - 2.0, y - 8))
            return np.maximum(d, np.maximum(z - 12.5, 2.2 - z if style != "Heavy" else -9.0))
        if lames:
            c.push(lambda x, y, z: 0.55 * (((y + 0.5 * z + 40) / 4.4) % 1) * step01(0, 4, z) - 0.2)
        c.both(cut)
        g.skin("Leather" if style == "Light" else "Steel" if style == "Middle" or g.n else "Rust", c, 14000, 1300)
        g.skin(g.T if g.n else "Leather", edging(c, lambda x, y, z: -16.6 - y, 0.9 + 0.2 * g.n, 0.35), 3500, 300)
        top = lambda y, x=14.8: cast(solid, [(x, y, 24)], (0, 0, -1), 0.0)[0][0]
        p = top(-6.5)
        n = solid.slope(np.array([p], F))[0]
        if style == "Light":
            g.buckle(p + n * 0.8, n, (1, 0, 0), 2.6, 2.6)
        else:
            g.gem(p + n * 0.6, n, 1.3 + 0.3 * g.n)
        if style == "Heavy":
            s = Clay((3, -31, -2), (27, 14, 6), 0.34)                                              # a thick sole
            s.f[:] = resample(solid, s)
            s.grow(0.7)
            s.both(lambda x, y, z: np.maximum(np.maximum(z - 2.8, 0.1 - z), -17.4 - y))
            g.skin(g.T if g.n else "Slate", s, 6000, 600)
        if g.n > 1 and lames:
            for i in range(3):
                q = top(-14.0 + 3.0 * i)
                g.add(g.T, lathe([(1.0, -0.4), (0.7, 1.2), (0, 3.6)], 9), frame((0.1, 0.3, 1), q + (0, 0, 0.4)))
    return make


for _w, _n in (("Light", "Strap"), ("Middle", "Plate"), ("Heavy", "Sole")):
    row("Foot", "Foot" + _n, _w, "foot_l", tuple(AN), "Cover for the instep, goes with every %s boot; the toes stay free" % _w.lower(), foot_plate(_w))


# ---------------------------------------------------------------- Belts

BZ = 101.0
_WAIST = {}


def waist():
    if "c" not in _WAIST:
        c, solid = worn((-28, -26, 86), (28, 24, 114), 0.42, 0.0, 1.0, 1.14)
        solid.add(egg((0, -1.6, 98), (16.8, 13.4, 14)), 4)
        _WAIST["c"] = solid
    return _WAIST["c"]


def at_waist(deg, z=BZ, lift=4.4):
    """A frame on the belt: degrees from the front, to the hero's left. Local z looks out, x goes along the belt."""
    a = math.radians(deg)
    d = np.array((math.sin(a), -math.cos(a), 0))
    p = cast(waist(), [d * 34 + (0, -1.5, z)], -d, lift)[0][0]
    n = waist().slope(np.array([p - d * lift], F))[0]
    return frame((n[0], n[1], 0), p, (0, 0, 1)) @ turn(-90)


def band(g, slot="Leather", z=BZ, half=2.4, lift=4.4, thick=1.3, sag=0.0, **kw):
    c = waist().copy()
    c.grow(lift)
    c.shell(thick)
    c.both(lambda x, y, z_: np.abs(z_ - z + sag * np.maximum(-y, 0) / 15) - half)
    g.skin(slot, c, 9000, 900, **kw)
    return c


def belt(weight, say):
    def keep(fn):
        row("Belt", "Belt" + fn.__name__[1:], weight, "pelvis", PEL, say, fn)
        return fn
    return keep


def pouch(g, M, w=4.0, h=4.6, d=2.4, slot="Leather", rich=5000):
    p = Clay((-w - 2, -h - 3, -1.5), (w + 2, h + 2, d * 2 + 2.5), 0.3)
    p.add(egg((0, -0.6, d * 0.8), (w, h, d * 1.15)))
    p.add(block((0, -0.4, d * 0.7), (w * 0.94, h * 0.9, d * 0.8), None, 1.2), 1.0)
    p.add(block((0, h * 0.42, d * 1.1), (w * 1.06, h * 0.48, d * 0.95), (10, 0, 0), 0.8), 0.25)
    p.push(lambda x, y, z: 0.16 * noise(x, y, z, 2.0, w))
    g.loose(slot, p, M, rich, 420)
    g.add(g.T, lathe([(0.9, -0.2), (0.7, 0.4), (0, 0.6)], 12), M @ move(0, -h * 0.02, d * 2.05))


@belt("Light", "Rope sash, twice round, its ends knotted at the side")
def lRope(g):
    for k, (z, l) in enumerate(((102.4, 4.2), (99.6, 4.6))):
        P = [at_waist(a, z + 1.0 * math.sin(math.radians(a + 40 * k)), l)[:3, 3] for a in np.linspace(0, 360, 73)[:-1]]
        g.rope(P, 1.45, "Linen" if g.n < 2 or k else g.T, closed=True, twist=26)
    M = at_waist(38, 101, 5.6)
    k = [(M @ np.array(p + (1,)))[:3] for p in ((-3, 1.5, 0), (0, 2.6, 1.6), (3, 0.5, 0.4), (0.5, -2.6, 0.2), (-2.6, -1, 1.7), (0.5, 0.6, 2.7), (3, 2.2, 1.0))]
    g.rope(lane(k, 40), 1.35, "Linen" if g.n < 2 else g.T)
    for i, (dx, long_) in enumerate(((-1.8, 19), (1.8, 14))):
        P = [(M @ np.array((dx + 0.6 * math.sin(t * 5 + i), -1 - long_ * t, 0.6 + 1.4 * t, 1)))[:3] for t in np.linspace(0, 1, 22)]
        g.rope(P, 1.1, "Linen" if g.n < 2 else g.T)
        g.add(g.T if g.n else "Linen", lathe([(1.7, -3.6), (1.35, -2.2), (0.9, -0.8), (1.45, 0), (0.7, 0.9)], 16, lobe=lambda t: 1 + 0.12 * np.sin(9 * t)), move(P[-1]))
    g.gem((at_waist(0, 101, 6.0))[:3, 3], (0, -1, 0), 1.8 + 0.35 * g.n)
    if g.n:
        for i, a in enumerate((-70, -52, -34)):
            M = at_waist(a, 97, 5.4)
            g.cord([M[:3, 3] + (0, 0, 3), M[:3, 3] - (0, 0, 2)], 0.3, "Leather")
            g.add("Shell" if g.n < 2 else g.T, lathe([(0, -4.2), (0.9, -3.2), (1.9, -1.0), (1.6, 0.4), (0.4, 1.2)], 18, 0.65, lobe=lambda t: 1 + 0.07 * np.sin(11 * t)), move(M[:3, 3] - (0, 0, 2)))


@belt("Light", "Books in straps and an inkhorn")
def lBooks(g):
    band(g)
    M = at_waist(0, BZ, 4.8)
    g.buckle(M[:3, 3], M[:3, 2], M[:3, 0], 4.0, 5.0)
    for i, (a, w, h, t) in enumerate(((58, 5.6, 7.6, 2.6), (84, 4.4, 6.0, 2.0), (-62, 5.0, 7.0, 3.0))[: 2 + (g.n > 0)]):
        B = at_waist(a, BZ - 6.4, 4.6 + t * 0.75) @ turn((6, -9, -5)[i])
        cover_ = ("Leather", "Cloth", "Leather")[i] if g.n < 2 else (g.T if i == 0 else "Cloth")
        for s in (-1, 1):
            g.add(cover_, box((w, h, 0.5), 0.12), B @ move(0, 0, s * t * 0.5))
        g.add(cover_, box((0.6, h, t + 0.4), 0.2), B @ move(-w * 0.5, 0, 0))
        g.add("Paper", box((w * 0.9, h * 0.93, t * 0.86), 0.05), B, cover=0.1)
        for y in (-h * 0.3, h * 0.3):
            g.cord([(B @ np.array((x, y, z, 1)))[:3] for x, z in ((-w * 0.55, -t * 0.6), (-w * 0.55, t * 0.66), (w * 0.55, t * 0.66), (w * 0.55, -t * 0.6))], 0.55, "Leather", flat=0.4, up=B[:3, 1], closed=True)
        g.add(g.T, star(1.5, 8, 0.4), B @ move(0, 0, t * 0.5 + 0.2)) if not g.n else g.gem((B @ np.array((0, 0, t * 0.5 + 0.2, 1)))[:3], B[:3, 2], 1.0 + 0.2 * g.n)
        g.cord([B[:3, 3] + B[:3, 1] * h * 0.5, at_waist(a, BZ + 1, 5.0)[:3, 3]], 0.8, "Leather", 5, flat=0.4, up=B[:3, 2])
    A = at_waist(-30, BZ - 4, 6.4)
    horn = lane([A[:3, 3] + (0, 0, 2.4), A[:3, 3] + (-0.5, -0.6, -2.5), A[:3, 3] + (-3.0, -0.4, -6.4)], 14)
    g.add("Bone", sweep(horn, [2.0, 1.5, 0.3], 14), light=sweep(horn[::3], [2.0, 1.5, 0.3], 7))
    g.add(g.T, ring(2.0, 0.45, 20, 7), frame((0.1, 0, 1), horn[0]))
    g.add("Fur", feather(11, 1.3, 0.12), frame((0.8, -0.4, 0.2), horn[0], (0.25, 0.1, 1)))
    if g.n > 1:
        g.chain([at_waist(a, BZ - 3.4 - 4.0 * math.sin(math.radians((a + 30) * 2)), 6.0)[:3, 3] for a in np.linspace(-30, 58, 34)], 0.8, g.T)


@belt("Light", "Row of vials in loops")
def lVials(g):
    c = band(g, half=2.6)
    g.skin(g.T if g.n else "Leather", inlay(c, lambda x, y, z: np.abs(np.abs(z - BZ) - 2.2) - 0.3, 0.3), 7000, 600)
    M = at_waist(0, BZ, 4.8)
    g.buckle(M[:3, 3], M[:3, 2], M[:3, 0], 3.8, 5.2)
    kinds = ([(1.3, 0), (1.35, 5.0), (0.65, 5.8), (0.65, 7.0)], [(1.7, 0), (2.1, 1.6), (1.5, 3.6), (0.6, 4.4), (0.6, 6.6)], [(0.9, 0), (0.95, 6.6), (0.55, 7.0), (0.55, 7.6)])
    spots = [a for a in np.linspace(-108, 108, 9 + 2 * g.n) if abs(a) > 14]
    for i, a in enumerate(spots):
        B = at_waist(a, BZ - 5.2, 6.1)
        prof = [(0, -0.2)] + kinds[i % 3]
        S_ = frame((0, 0, 1), B[:3, 3])
        slot = ("Teal", "Ice", "Amber")[i % 3] if g.n < 1 else (g.H if i % 2 == 0 else ("Ice", "Teal")[i % 4 // 2])
        g.add(slot, lathe(prof, 18), S_, wear=0, light=lathe(prof[::2] if len(prof) % 2 else prof, 8))
        top = kinds[i % 3][-1]
        g.add("Wood", lathe([(top[0] * 0.95, top[1] - 0.2), (top[0] * 1.25, top[1] + 1.0), (0, top[1] + 1.1)], 12), S_, light=lathe([(top[0], top[1] - 0.2), (0, top[1] + 1.1)], 5))
        g.add("Leather", ring(kinds[i % 3][1][0] + 0.25, 0.42, 20, 7), S_ @ move(0, 0, 3.6), light=ring(kinds[i % 3][1][0] + 0.25, 0.45, 9, 3))
        if g.n:
            g.add(g.T, ring(kinds[i % 3][1][0] + 0.12, 0.26, 20, 6), S_ @ move(0, 0, 0.7), small=True)
    if g.n > 1:
        B = at_waist(-24, BZ - 9, 8.0)
        g.add(g.H, lathe([(0, -3.2), (2.6, -1.8), (3.0, 0), (2.4, 1.8), (0.9, 3.0), (0.9, 4.6)], 26), frame((0, 0, 1), B[:3, 3]), wear=0, light=lathe([(0, -3.2), (3, 0), (0.9, 3), (0.9, 4.6)], 9))
        for k in range(4):
            g.add(g.T, sweep([B[:3, 3] + np.array((math.cos(k * 1.571) * r, math.sin(k * 1.571) * r, z)) for r, z in ((0.4, -3.4), (2.9, -1.6), (3.3, 0.2), (1.2, 3.4))], 0.3, 6))


@belt("Light", "Sash with rolled charts and a compass")
def lCharts(g):
    c = band(g, "Cloth", half=3.2, sag=1.6, wear=0.4, bump=None)
    g.skin(g.T if g.n else "Linen", inlay(c, lambda x, y, z: np.abs(np.abs(z - BZ + 1.6 * np.maximum(-y, 0) / 15) - 2.5) - 0.35, 0.3), 8000, 700)
    for i, a in enumerate((62, 76, 88)[: 2 + (g.n > 0)]):
        B = at_waist(a, BZ - 1, 6.6 + 0.8 * (i % 2))
        ax = frame((0.35 * (i - 1), 0.5, 0.9), B[:3, 3])
        r = 1.75 - 0.25 * i
        g.add("Paper", lathe([(r * 0.9, -9 + i), (r, -8.8 + i), (r, 8 - i), (r * 0.9, 8.2 - i)], 18, lobe=lambda t: 1 + 0.05 * np.sin(t)), ax, cover=0.15, light=lathe([(r, -9 + i), (r, 8.2 - i)], 8))
        for z in (-5, 4):
            g.add(g.T if g.n else "Leather", ring(r + 0.1, 0.4, 22, 7), ax @ move(0, 0, z), light=ring(r + 0.1, 0.4, 9, 3))
        g.add("Wood" if g.n < 2 else g.T, lathe([(0.9, 8 - i), (1.2, 8.8 - i), (0.6, 9.8 - i), (0, 10 - i)], 12), ax, small=True)
    B = at_waist(18, BZ - 3, 6.0)
    g.dial(B[:3, 3], B[:3, 2], 3.6 + 0.3 * g.n, B[:3, 0], slot=g.T if g.n else "Brass")
    B = at_waist(-46, BZ - 1, 5.0)
    tail = Clay(B[:3, 3] - (10, 10, 27), B[:3, 3] + (10, 10, 5), 0.34)                              # hanging ends of the sash
    m = frame(B[:3, 2], B[:3, 3], B[:3, 0])

    def cloth_(x, y, z):
        u, v, w = local(m, x, y, z)
        t = np.clip(-v / 24, 0, 1)
        fold = 0.7 * np.sin(u * 1.5 + 1.2 * t) * (0.4 + t)
        return np.maximum(np.maximum(np.abs(w - 0.9 - fold - 1.8 * t) - 0.42, np.abs(u + 1.2 * t) - 3.2 - 1.8 * t), np.maximum(v - 2.6, -v - 21 - 1.4 * u * 0.6))
    if abs(m[2, 1]) > 0.5 and m[2, 1] < 0:
        m = m @ turn(180)
    tail.f[:] = np.minimum(9, cloth_(*tail.axes()[1:]))
    g.skin("Cloth" if g.n < 2 else g.T, tail, 9000, 800, wear=0.4)
    g.gem(B[:3, 3] + B[:3, 2] * 1.4, B[:3, 2], 1.8 + 0.4 * g.n)
    if g.n > 1:
        g.add(g.T, ring(5.6, 0.36, 40, 7), at_waist(18, BZ - 3, 6.8) @ turn(24, "x"))


@belt("Middle", "Tool belt: tongs, hammer, a coil of wire")
def lTools(g):
    c = band(g, half=2.8)
    for s in (-2.2, 2.2):
        g.skin("Leather" if not g.n else g.T, inlay(c, lambda x, y, z: np.abs(z - BZ - s) - 0.4, 0.3), 5000, 450)
    M = at_waist(0, BZ, 4.8)
    g.buckle(M[:3, 3], M[:3, 2], M[:3, 0], 4.4, 5.8)
    pouch(g, at_waist(-38, BZ - 3.4, 4.6), 4.2, 5.2, 2.2)
    B = at_waist(48, BZ - 2, 6.0)                                                                 # hammer, head up
    h = frame((0, 0, 1), B[:3, 3], B[:3, 0])
    g.add("Wood", lathe([(0.85, -15), (0.75, -6), (0.65, 3)], 12), h, light=lathe([(0.85, -15), (0.65, 3)], 6))
    g.add("Steel" if g.n < 2 else g.T, box((6.6, 2.4, 2.6), 0.45), h @ move(0.3, 0, 4.0))
    g.add("Steel", sweep([(h @ np.array(p + (1,)))[:3] for p in ((-3, 0, 4.2), (-4.8, 0, 3.8), (-6, 0, 2.6))], [1.1, 0.8, 0.2], 9), None)
    B = at_waist(70, BZ - 5.5, 5.8)                                                               # tongs
    for s in (-1, 1):
        P = [(B @ np.array(p + (1,)))[:3] for p in ((s * 1.9, 8, 0), (s * 1.5, 2, 0), (-s * 0.3, -1.5, 0), (-s * 2.0, -5.5, 0.2), (-s * 0.4, -8.6, 0.2))]
        g.cord(P, 0.5, "Steel", 17)
    B = at_waist(-72, BZ - 5.6, 5.6)                                                              # wire
    for k in range(5):
        g.add("Brass", ring(3.4 + 0.18 * math.sin(k * 2), 0.32, 34, 6), B @ move(0, 0.3 * math.sin(k), 0.45 * k), light=ring(3.4, 0.4, 12, 3), small=k in (1, 3))
    B = at_waist(94, BZ - 3, 5.4)
    g.add(g.T if g.n else "Brass", cog(3.4, 11, 0.9), B, light=cog(3.4, 7, 0.9))
    if g.n:
        g.gem(M[:3, 3] + M[:3, 2] * 0.9, M[:3, 2], 1.5 + 0.35 * g.n)
        for a in (25, -18, -56, 112, -100):
            q = at_waist(a, BZ, 4.6)
            g.add(g.T, lathe([(1.1, -0.2), (0.8, 0.5), (0, 0.8)], 12), q)
    if g.n > 1:
        g.chain([at_waist(a, BZ - 3 - 5 * math.sin(math.radians((a + 38) * 180 / 86)), 7.0)[:3, 3] for a in np.linspace(-38, 48, 36)], 0.95, g.T)


@belt("Middle", "A ring of great keys at either hip")
def lKeys(g):
    c = band(g, half=2.4)
    M = at_waist(0, BZ, 4.8)
    g.add(g.T, lathe([(4.0, -0.5), (4.1, 0.6), (3.0, 1.2), (2.6, 0.9)], 32), M, light=lathe([(4.0, -0.5), (4.0, 0.7), (0, 1.0)], 11))
    g.add("Basalt", lathe([(1.0, 0.9), (1.0, 1.25)], 14), M @ move(0, 0.7, 0), small=True)
    g.add("Basalt", box((0.9, 2.4, 0.35), 0.05), M @ move(0, -0.8, 1.05), small=True)
    for a, n in ((60, 4 + g.n), (-64, 3 + g.n)):
        B = at_waist(a, BZ - 4.4, 6.0)
        g.add(g.T if g.n else "Steel", ring(3.2, 0.5, 34, 8), B, light=ring(3.2, 0.55, 12, 4))
        g.cord([B[:3, 3] + (0, 0, 3.0), at_waist(a, BZ + 1.6, 5.2)[:3, 3]], 0.9, "Leather", 5, flat=0.4, up=B[:3, 2])
        for i in range(n):
            sp = -34 + 68 * i / (n - 1)
            long_ = 9.5 + 3.2 * math.sin(i * 2.1 + a)
            m = B @ turn(sp) @ move(0, -3.2, 0.5 * (i % 2)) @ turn(-9 + 6 * (i % 3), "x")
            slot = ("Steel", "Brass", g.T)[i % 3] if g.n < 2 else (g.T, "Steel")[i % 2]
            g.add(slot, ring(1.5, 0.36, 22, 7), m @ move(0, -1.4, 0), light=ring(1.5, 0.4, 8, 3))
            g.add(slot, lathe([(0.45, -long_), (0.45, -2.8), (0.8, -2.6), (0.5, -2.2)], 9), m @ np.array([[1, 0, 0, 0], [0, 0, 1, 0], [0, -1, 0, 0], [0, 0, 0, 1]], float), light=lathe([(0.45, -long_), (0.5, -2.2)], 5))
            for k in range(2 + i % 2):
                g.add(slot, box((1.7 - 0.3 * k, 0.75, 0.55), 0.1), m @ move(1.0, -long_ + 0.6 + 1.3 * k, 0))
    if g.n:
        for a in (24, -24, 100, -100, 180):
            q = at_waist(a, BZ, 4.6)
            g.gem(q[:3, 3], q[:3, 2], 0.9 + 0.2 * g.n)
    if g.n > 1:
        K_ = M @ move(0, -5, 1.0)
        g.add(g.T, star(5.4, 12, 0.9), M @ move(0, 0, 0.2))


@belt("Middle", "Six pouches, no two alike")
def lPouches(g):
    band(g, half=2.2)
    M = at_waist(0, BZ, 4.8)
    g.buckle(M[:3, 3], M[:3, 2], M[:3, 0], 3.8, 4.8)
    for i, (a, w, h, d) in enumerate(((30, 3.4, 4.2, 2.0), (62, 4.8, 5.8, 2.6), (94, 3.6, 4.6, 2.0), (-32, 4.2, 4.8, 2.2), (-66, 3.4, 5.6, 2.3), (-98, 4.4, 4.6, 2.4))):
        B = at_waist(a, BZ - 2.6 - 0.25 * h, 4.4) @ turn(g.rng.uniform(-6, 6))
        pouch(g, B, w, h, d, "Leather" if i % 3 else "Cloth" if g.n < 2 else g.T, 4500)
        if g.n:
            g.add(g.T, box((w * 1.9, 0.6, 0.5), 0.12), B @ move(0, -h * 0.05, d * 1.98))
            if i % 2 == 0:
                g.gem((B @ np.array((0, -0.2, d * 2.1, 1)))[:3], B[:3, 2], 1.0 + 0.25 * g.n)
    if g.n > 1:
        for a in (46, -49):
            B = at_waist(a, BZ - 7, 7.4)
            g.add("Bone", lathe([(0, -2.2), (1.4, -1.6), (1.8, -0.2), (1.5, 1.1), (0, 1.9)], 16), frame((0, 0, 1), B[:3, 3]))
            g.chain([B[:3, 3] + (0, 0, 2), at_waist(a, BZ, 5.4)[:3, 3]], 0.7, g.T)


@belt("Middle", "Little bells on cords that ring at each step")
def lBells(g):
    c = band(g, half=2.0)
    g.skin(g.T if g.n else "Brass", inlay(c, lambda x, y, z: np.abs(z - BZ) - 0.7, 0.45), 6000, 600)
    n = 9 + 2 * g.n
    for i in range(n):
        a = -112 + 224 * i / (n - 1)
        drop = 4.5 + 3.2 * (0.5 - 0.5 * math.cos(math.radians(a) * 3)) + 1.2 * (i % 2)
        B = at_waist(a, BZ - 1.4, 5.8)
        p = B[:3, 3] + B[:3, 2] * 1.0 - (0, 0, drop)
        g.cord([B[:3, 3], p], 0.3, "Leather" if g.n < 2 else g.T, 3)
        s = 1.55 + 0.55 * (i % 3 == 0) + 0.1 * g.n
        prof = [(1.25 * s, -2.0 * s), (1.2 * s, -1.75 * s), (0.86 * s, -1.2 * s), (0.7 * s, -0.4 * s), (0.4 * s, 0), (0.18 * s, 0.05 * s), (0.18 * s, 0.4 * s)]
        g.add("Brass" if i % 2 and g.n < 2 else g.T, lathe(prof, 22), move(p), light=lathe(prof[1:5], 8))
        g.add(g.H if g.n else "Steel", lathe([(0, -2.7 * s), (0.42 * s, -2.35 * s), (0.2 * s, -1.9 * s)], 10), move(p), small=not g.n)
    M = at_waist(0, BZ, 5.0)
    g.add(g.T, lathe([(3.7, -0.4), (3.8, 0.7), (2.2, 1.6), (0, 1.8)], 30), M, light=lathe([(3.7, -0.4), (3.7, 0.7), (0, 1.8)], 10))
    g.gem(M[:3, 3] + M[:3, 2] * 1.7, M[:3, 2], 1.4 + 0.4 * g.n)
    if g.n:
        g.chain([at_waist(a, BZ - 2.6 - 1.6 * abs(math.sin(math.radians(a * 3))), 6.2)[:3, 3] for a in np.linspace(-110, 110, 90)], 0.75, g.T)


@belt("Heavy", "Diver's belt with lead blocks")
def lLeadWeights(g):
    band(g, half=3.0, lift=4.6, thick=1.5)
    M = at_waist(0, BZ, 5.2)
    g.buckle(M[:3, 3], M[:3, 2], M[:3, 0], 5.0, 6.6)
    for i, a in enumerate((32, 60, 88, 118, -32, -60, -88, -118)):
        B = at_waist(a, BZ - 0.4, 4.6)
        w = Clay((-6, -6, -1.5), (6, 6, 6), 0.32)
        w.add(block((0, 0, 1.5), (3.9, 4.7, 2.1), None, 0.9))
        w.push(lambda x, y, z: 0.2 * noise(x, y, z, 3, a) - 0.55 * np.exp(-((x / 0.45) ** 2)) * step01(2.6, 3.4, z) * (np.abs(y) < 3))
        g.loose("Slate" if g.n < 2 else "Steel", w, B, 5000, 380)
        if g.n:
            g.add(g.T, box((8.4, 1.2, 0.7), 0.2), B @ move(0, 3.2, 3.3))
            g.add(g.T, box((8.4, 1.2, 0.7), 0.2), B @ move(0, -3.2, 3.3))
            if i % 2 == 0:
                g.gem((B @ np.array((0, 0, 3.6, 1)))[:3], B[:3, 2], 1.3 + 0.35 * g.n)
    if g.n:
        g.gem(M[:3, 3] + M[:3, 2] * 1.0, M[:3, 2], 1.8 + 0.4 * g.n)
    if g.n > 1:
        for s in (-1, 1):
            g.chain([at_waist(s * a, BZ - 5 - 4.5 * math.sin(math.radians((a - 32) * 180 / 86)), 7.6)[:3, 3] for a in np.linspace(32, 118, 40)], 1.15, g.T)


@belt("Heavy", "Broad girdle of plates with a gauge and copper pipes")
def lGauge(g):
    c = band(g, "Steel" if g.n else "Rust", half=3.8, lift=4.6, thick=1.5)
    g.skin(g.T, inlay(c, lambda x, y, z: np.abs(np.abs(z - BZ) - 3.1) - 0.6, 0.45), 9000, 900)
    M = at_waist(0, BZ, 5.0)
    g.dial(M[:3, 3], M[:3, 2], 5.0 + 0.4 * g.n, M[:3, 0], slot=g.T if g.n else "Brass", ticks=24)
    for s in (-1, 1):
        P = [at_waist(s * a, BZ + z, l)[:3, 3] for a, z, l in ((18, -1.5, 5.6), (32, -1.8, 6.6), (62, -1.0, 6.4), (78, 2.0, 6.4), (96, 1.6, 5.4))]
        g.cord(P, 0.95, "Brass" if g.n < 2 else g.T, 24)
        P = [at_waist(s * a, BZ + z, l)[:3, 3] for a, z, l in ((16, 1.6, 5.6), (34, 1.6, 6.2), (52, 1.8, 6.2), (60, -6, 6.4), (62, -10, 6.0))]
        g.cord(P, 0.7, "Brass", 20)
        B = at_waist(s * 62, BZ - 8, 7.0)
        g.add(g.H if g.n else "Ice", lathe([(0, -5.0), (2.0, -4.0), (2.2, 0), (2.0, 3.2), (0, 4.2)], 22), frame((0, 0, 1), B[:3, 3]), wear=0, light=lathe([(0, -5), (2.2, 0), (0, 4.2)], 8))
        for z in (-3.6, 0, 3.0):
            g.add(g.T, ring(2.25, 0.4, 26, 7), frame((0, 0, 1), B[:3, 3] + (0, 0, z)), light=ring(2.25, 0.45, 9, 3))
        B = at_waist(s * 34, BZ - 0.2, 4.6)
        g.add(g.T, cog(2.4, 8, 1.2), B @ move(0, 0, 0.6), light=cog(2.4, 6, 1.2))
    if g.n > 1:
        for a in (-24, -12, 0, 12, 24):
            B = at_waist(a, BZ - 5.0 + abs(a) * 0.05, 6.0)
            g.add(g.T, lathe([(1.3, 1), (0.9, -2.5), (0, -8 + abs(a) * 0.12)][::-1], 9), frame((0, 0, 1), B[:3, 3]))


# ---------------------------------------------------------------- Lanterns: the origin is where they hang

def lamp(weight, say):
    def keep(fn):
        row("Lantern", "Lantern" + fn.__name__[1:], weight, "pelvis", ZERO, say, fn)
        return fn
    return keep


def flame(g, at, s=1.0, slot=None):
    g.add(slot or (g.H if g.n else "Amber"), lathe([(0, 0), (1.3 * s, 1.1 * s), (1.65 * s, 2.4 * s), (1.1 * s, 4.4 * s), (0.4 * s, 6.2 * s), (0, 7.2 * s)], 16, lobe=lambda t: 1 + 0.09 * np.sin(4 * t)), move(at), wear=0,
          light=lathe([(0, 0), (1.6 * s, 2.4 * s), (0, 7.2 * s)], 7))


def hang(g, z, r=1.7):
    g.add(g.T if g.n else "Steel", ring(r, 0.42, 24, 7), move(0, 0, -r) @ turn(90, "x"), light=ring(r, 0.45, 10, 4))
    if z < -2 * r - 0.5:
        g.chain([(0, 0, -2 * r + 0.3), (0, 0, z)], 0.8, g.T if g.n else "Steel")


@lamp("Light", "Storm lantern in a wire cage")
def aStorm(g):
    hang(g, -4)
    g.add(g.T, lathe([(4.4, -21.5), (4.8, -20.6), (4.4, -19.2), (3.6, -18.6)], 30), light=lathe([(4.4, -21.5), (4.8, -20.6), (3.6, -18.6)], 11))
    g.add(g.T, lathe([(4.2, -8.6), (4.4, -8.0), (2.6, -6.2), (2.2, -4.8), (0.9, -4.2)], 30), light=lathe([(4.2, -8.6), (2.6, -6.2), (0.9, -4.2)], 11))
    flame(g, (0, 0, -18.4), 1.15 + 0.1 * g.n)
    n = 4 + 2 * g.n
    for i in range(n):
        a = math.tau * i / n
        g.cord([(math.cos(a) * r, math.sin(a) * r, z) for r, z in ((4.2, -20), (5.0, -14), (3.9, -8.3))], 0.32, g.T if g.n else "Steel", 9)
    for z, r in ((-16.4, 4.85), (-11.6, 4.75)):
        g.add(g.T if g.n else "Steel", ring(r, 0.28, 40, 6), move(0, 0, z), light=ring(r, 0.3, 12, 3))
    if g.n > 1:
        for i in range(6):
            a = math.tau * i / 6
            g.add(g.T, lathe([(0.7, 0), (0.45, 1.6), (0, 4)], 8), frame((math.cos(a), math.sin(a), 0.5), (math.cos(a) * 4.2, math.sin(a) * 4.2, -8)))
        g.gem((0, 0, -21.4), (0, 0, -1), 2.0, high=1.4)


@lamp("Light", "Jar of glowing water in a net of cord")
def aJar(g):
    hang(g, -4)
    g.add(g.H if g.n else "Amber", lathe([(0, -20), (3.4, -19.4), (5.0, -16.5), (5.0, -12), (3.4, -8.8), (2.6, -8.0), (0, -7.8)], 30), wear=0, light=lathe([(0, -20), (5, -16), (5, -12), (2.6, -8), (0, -7.8)], 10))
    g.add("Wood" if g.n < 2 else g.T, lathe([(2.8, -8.2), (3.1, -6.6), (2.6, -5.4), (0, -5.2)], 20), light=lathe([(2.8, -8.2), (3, -6), (0, -5.2)], 8))
    n = 7
    for s in (-1, 1):
        for i in range(n):
            P = []
            for t in np.linspace(0, 1, 18):
                z = -20.2 + 12.4 * t
                r = float(np.interp(z, (-20.2, -19.4, -16.5, -12, -8.8, -7.8), (0.4, 3.5, 5.15, 5.15, 3.55, 2.9)))
                a = math.tau * i / n + s * t * 1.7
                P.append((math.cos(a) * r, math.sin(a) * r, z))
            g.add("Linen" if not g.n else g.T, sweep(P, 0.24, 6), light=sweep(P[::4], 0.3, 3))
    for i in range(3):
        a = math.tau * i / 3
        g.cord([(math.cos(a) * 3.0, math.sin(a) * 3.0, -7.6), (0, 0, -3.4)], 0.3, "Linen" if g.n < 2 else g.T, 3)
    g.rope([(math.cos(a) * 3.0, math.sin(a) * 3.0, -8.2) for a in np.linspace(0, math.tau, 25)[:-1]], 0.6, "Linen" if g.n < 2 else g.T, closed=True)
    if g.n > 1:
        for i in range(5):
            a = math.tau * i / 5
            g.add("Shell", lathe([(0, -2), (1.1, -0.6), (0.9, 0.5), (0, 1.0)], 12, 0.6), move(math.cos(a) * 3.6, math.sin(a) * 3.6, -21 + 0.5 * (i % 2)))


@lamp("Light", "Three candles on a small hanging plate")
def aCandles(g):
    hang(g, -4)
    r = 5.6 + 0.4 * g.n
    g.add(g.T, lathe([(r * 0.3, -19.4), (r * 0.9, -18.8), (r, -18.0), (r * 0.98, -17.0), (r * 0.9, -17.2)], 34), light=lathe([(r * 0.3, -19.4), (r, -18), (r * 0.9, -17.2)], 12))
    for i in range(3):
        a = math.tau * (i / 3 + 0.12)
        g.candle((math.cos(a) * 2.9, math.sin(a) * 2.9, -17.6), (4.6, 6.0, 3.6)[i], 1.35)
        g.cord([(math.cos(a + 1) * r, math.sin(a + 1) * r, -17.4), (math.cos(a + 1) * r * 0.75, math.sin(a + 1) * r * 0.75, -9), (0, 0, -3.6)], 0.32, g.T if g.n else "Steel", 11)
    g.add(g.T, lathe([(0, -22.6), (1.2, -21.4), (0.6, -20.2), (1.5, -19.2)], 16))
    if g.n:
        g.add(g.T, lathe([(4.4, -6.0), (4.6, -5.4), (1.6, -3.4), (0, -3.2)], 28), light=lathe([(4.4, -6.0), (1.6, -3.4), (0, -3.2)], 10))
        g.gem((0, 0, -22.0), (0, 0, -1), 1.5, high=1.3)
    if g.n > 1:
        for i in range(9):
            a = math.tau * i / 9
            g.add(g.T, lathe([(0.55, 0), (0.35, 1.5), (0, 3.4)], 7), frame((math.cos(a), math.sin(a), 0.4), (math.cos(a) * r, math.sin(a) * r, -17.6)))


@lamp("Light", "Star of panes round a small flame")
def aStar(g):
    hang(g, -4)
    mid = np.array((0, 0, -13.4))
    r = 3.3
    phi = (1 + 5 ** 0.5) / 2
    ico = np.array([unit(p) for p in ((0, 1, phi), (0, -1, phi), (0, 1, -phi), (0, -1, -phi), (1, phi, 0), (-1, phi, 0), (1, -phi, 0), (-1, -phi, 0), (phi, 0, 1), (-phi, 0, 1), (phi, 0, -1), (-phi, 0, -1))])
    g.add(g.H if g.n else "Amber", lathe([(r * math.cos(t), r * math.sin(t)) for t in np.linspace(-1.56, 1.56, 13)], 22), move(mid), wear=0, light=lathe([(0, -r), (r, 0), (0, r)], 8))
    for i, d in enumerate(ico):
        long_ = 8.4 + 0.5 * g.n if d[2] < 0.8 else 6.4
        M = frame(d, mid + d * r * 0.72)
        g.add("Ice" if g.n < 1 else g.H if i % 2 else "Ice", lathe([(2.0, 0), (0, long_ - r)], 5), M, wear=0)
        for k in range(5):
            a = math.tau * k / 5
            g.add(g.T, sweep([(M @ np.array((math.cos(a) * 2.02, math.sin(a) * 2.02, 0, 1)))[:3], mid + d * (long_ + 0.3)], [0.3, 0.16], 5), light=sweep([(M @ np.array((math.cos(a) * 2.02, math.sin(a) * 2.02, 0, 1)))[:3], mid + d * (long_ + 0.3)], [0.32, 0.2], 3))
        if g.n:
            g.add(g.T, lathe([(0.7 * math.cos(t), 0.7 * math.sin(t)) for t in np.linspace(-1.5, 1.5, 7)], 10), move(mid + d * (long_ + 0.3)), small=True)
    if g.n > 1:
        g.add(g.T, ring(9.6, 0.36, 56, 7), move(mid) @ turn(18, "x"), light=ring(9.6, 0.4, 18, 3))


@lamp("Middle", "Bell with light in its mouth")
def aBell(g):
    hang(g, -4)
    prof = [(6.4, -17.6), (6.3, -16.6), (4.8, -14.4), (4.1, -11), (3.7, -8), (2.6, -6.0), (1.0, -5.2), (0.9, -4.0)]
    c = Clay((-9, -9, -20), (9, 9, -2), 0.26)
    c.add(turned(prof))
    c.cut(turned([(5.6, -19), (5.5, -16.6), (4.0, -14), (3.3, -11), (2.9, -8), (1.4, -6.8)]))
    n = 5
    c.both(lambda x, y, z: np.minimum(0.95 - 0.06 * (z + 11) ** 2 - np.abs((np.arctan2(y, x) / math.tau * n) % 1 - 0.5) * math.tau / n * 4.2, 2.9 - np.abs(z + 11)))
    g.skin("Brass" if g.n < 2 else "Steel", c, 14000, 1600)
    g.skin(g.T, inlay(c, lambda x, y, z: np.minimum(np.abs(z + 16.4) - 0.7, np.abs(z + 7.4) - 0.4), 0.3), 6000, 600)
    g.add(g.H if g.n else "Amber", lathe([(0, -21.4), (1.8, -20.6), (2.3, -18.8), (1.6, -16), (1.2, -10), (0, -8)], 20), wear=0, light=lathe([(0, -21.4), (2.3, -18.8), (0, -8)], 8))
    g.add(g.T, ring(2.35, 0.36, 24, 6), move(0, 0, -18.8))
    if g.n:
        for i in range(n):
            a = math.tau * i / n
            g.gem((math.cos(a) * 5.2, math.sin(a) * 5.2, -15.0), (math.cos(a), math.sin(a), 0.5), 0.8 + 0.1 * g.n)
    if g.n > 1:
        for s in (-1, 1):
            g.add(g.T, sweep(lane([(s * 3.6, 0, -7.6), (s * 6.8, 0, -6.0), (s * 7.6, 0, -10), (s * 6.0, 0, -13.4)], 15), 0.45, 8))


@lamp("Middle", "Shell with a light that shows between its ribs")
def aNautilus(g):
    hang(g, -5)
    M = frame((0, -1, 0), (0, 0, -13.6), (1, 0, 0))
    c = Clay((-12, -9, -25), (12, 9, -3), 0.28)
    pts, rad = [], []
    for i in range(54):
        t = i / 53 * 2.2
        k = math.exp(-1.0 * t)
        a = -t * math.tau - 0.6
        pts.append((M @ np.array((math.cos(a) * 5.4 * k, math.sin(a) * 5.4 * k, 0, 1)))[:3])
        rad.append(4.3 * k)
    c.add(path(pts, rad), 0.4)

    def ribs(x, y, z):
        u, v, w = local(M, x, y, z)
        return 0.3 * np.sin(np.arctan2(v, u) * 11 + 9 * np.log(np.sqrt(u * u + v * v) + 0.4)) ** 3
    c.push(ribs)
    g.skin("Shell", c, 18000, 1700, wear=0.5)
    slit = lambda x, y, z: np.maximum(0.45 + 0 * x - (np.sin(np.arctan2(local(M, x, y, z)[1], local(M, x, y, z)[0]) * 11 + 9 * np.log(np.sqrt(local(M, x, y, z)[0] ** 2 + local(M, x, y, z)[1] ** 2) + 0.4))), 2.4 - np.sqrt(local(M, x, y, z)[0] ** 2 + local(M, x, y, z)[1] ** 2))
    g.skin(g.H if g.n else "Amber", inlay(c, lambda x, y, z: -9 - slit(x, y, z) * 0 + np.maximum(np.sin(np.arctan2(local(M, x, y, z)[1], local(M, x, y, z)[0]) * 11 + 9 * np.log(np.sqrt(local(M, x, y, z)[0] ** 2 + local(M, x, y, z)[1] ** 2) + 0.4)) + 0.72, (2.6 - np.sqrt(local(M, x, y, z)[0] ** 2 + local(M, x, y, z)[1] ** 2)) * 1.0) * 0.4 + 9, 0.08), 9000, 1100, wear=0)
    p, d = np.array(pts[0]), unit(np.array(pts[0]) - pts[2])
    g.add(g.H if g.n else "Amber", lathe([(3.5, 2.6), (2.6, 3.8), (0, 4.6)], 24), frame(d, p), wear=0, light=lathe([(3.5, 2.6), (0, 4.6)], 9))
    g.add(g.T, ring(4.2, 0.5, 34, 7), frame(d, p + d * 2.3), light=ring(4.2, 0.55, 12, 4))
    for s in (-1, 1):
        g.cord([(0, 0, -4.8), (0, s * 5.0, -9), (0, s * 5.2, -14)], 0.36, g.T, 9)
        g.add(g.T, lathe([(1.9, -0.3), (1.9, 0.4), (0, 1.0)], 18), frame((0, s, 0), (0, s * 4.6, -13.6)))
    if g.n:
        g.gem((0, -5.6, -13.6), (0, -1, 0), 1.1 + 0.2 * g.n)
    if g.n > 1:
        for i in range(5):
            a = -0.6 - 0.9 * i
            k = math.exp(-1.0 * i * 0.9 / math.tau)
            q = (M @ np.array((math.cos(a) * 9.4 * k, math.sin(a) * 9.4 * k, 0, 1)))[:3]
            g.add(g.T, lathe([(0.8, -0.6), (0.5, 1.2), (0, 3.4)], 8), frame(q - np.array((0, 0, -13.6)), q))


@lamp("Middle", "Bullseye lamp with a great lens to the front")
def aBullseye(g):
    hang(g, -4)
    c = Clay((-8, -10, -24), (8, 9, -3), 0.28)
    c.add(turned([(5.2, -22), (5.3, -21), (4.7, -20.4), (4.7, -10), (5.2, -9.4), (3.4, -7.4), (2.4, -6.6), (2.4, -5.2), (3.0, -4.6)]))
    c.add(rod((0, -5.0, -15), 4.2, 2.4, (90, 0, 0), 0.4), 0.8)
    c.push(lambda x, y, z: 0.08 * noise(x, y, z, 2.5))
    g.skin("Steel" if g.n else "Rust", c, 14000, 1500)
    g.skin(g.T, inlay(c, lambda x, y, z: np.minimum(np.abs(z + 20.9) - 0.7, np.abs(z + 9.6) - 0.6), 0.3), 6000, 600)
    g.add(g.H if g.n else "Amber", lathe([(3.8, 0), (3.0, 1.5), (1.6, 2.4), (0, 2.7)], 30), frame((0, -1, 0), (0, -7.0, -15)), wear=0, light=lathe([(3.8, 0), (2, 2.1), (0, 2.7)], 11))
    g.add(g.T, ring(4.1, 0.6, 38, 8), frame((0, -1, 0), (0, -7.3, -15)), light=ring(4.1, 0.65, 13, 4))
    for i in range(6):
        a = math.tau * i / 6
        g.add(g.H if g.n else "Amber", lathe([(0.55, 0), (0, 0.4)], 8), frame((math.cos(a), math.sin(a), 0.6), (math.cos(a) * 4.0, math.sin(a) * 4.0, -8.2)), wear=0)
    g.cord([(5.4, 0, -12), (8.4, 0, -13), (8.4, 0, -18), (5.4, 0, -19)], 0.6, "Leather" if g.n < 2 else g.T, 15)
    if g.n:
        g.add(g.T, cog(2.2, 9, 0.8), frame((-1, 0, 0), (-5.0, 0, -15)))
        g.gem((-5.5, 0, -15), (-1, 0, 0), 1.0)
    if g.n > 1:
        for i in range(8):
            a = math.tau * (i + 0.5) / 8
            g.add(g.T, lathe([(0.6, 0), (0.4, 1.4), (0, 3.4)], 7), frame((math.cos(a), -0.5, math.sin(a)), (math.cos(a) * 4.4, -7.2, -15 + math.sin(a) * 4.4)))


@lamp("Middle", "Small sun with planets on turning rings")
def aOrrery(g):
    hang(g, -4)
    mid = np.array((0, 0, -14.2))
    g.add(g.H if g.n else "Amber", lathe([(3.0 * math.cos(t), 3.0 * math.sin(t)) for t in np.linspace(-1.56, 1.56, 15)], 26), move(mid), wear=0, light=lathe([(0, -3), (2.2, -2.1), (3, 0), (2.2, 2.1), (0, 3)], 9))
    for i in range(2 + g.n):
        r = 5.4 + 1.35 * i
        M = move(mid) @ turn((90, 64, -28, 12)[i], "x") @ turn((0, 40, -30, 25)[i], "y")
        g.add(g.T if i % 2 == 0 or g.n > 1 else "Brass", ring(r, 0.34, 56, 7), M, light=ring(r, 0.4, 20, 3))
        if i:
            a = 1.1 + 2.0 * i
            s = 1.15 - 0.12 * i
            g.add(("Bone", "Teal", "Ice")[i % 3], lathe([(s * math.cos(t), s * math.sin(t)) for t in np.linspace(-1.5, 1.5, 9)], 14), M @ move(math.cos(a) * r, math.sin(a) * r, 0), wear=0.2, light=lathe([(0, -s), (s, 0), (0, s)], 6))
    g.add(g.T, lathe([(0.5, 5.2), (0.5, 9.8)], 10), move(mid))
    g.add(g.T, lathe([(0, -9.0), (1.1, -7.6), (0.5, -6.6), (0.9, -5.4)], 14), move(mid))
    if g.n > 1:
        for i in range(8):
            a = math.tau * i / 8
            g.add(g.T, lathe([(0.45, 2.6), (0.3, 3.6), (0, 4.9)], 7), move(mid) @ turn(math.degrees(a), "y"))
