"""Dreamcalf: a pale young of the Sleeper that walks in its sleep. The broad spoon of a head and the pleated belly of a whale, on four thin legs
that end in bells of folded skin; a soft fluke behind. 130 high.
A Pale (pearls asleep under small lids along the back), B Shawl (its skin hangs over back and neck like a blanket, fins like curtains),
C Baleen (a crest of ivory leaves, pearls along the flanks, ribbed fins)."""
from art4b_maw_core import *  # noqa: F401,F403

IVORY = -1.75
EAR = dict(A="Hide", B="Lining", C="Hide")


def bump(x, at, wide):
    return np.exp(-((x - at) / wide) ** 2)


def hide(P, N, k=1.0, seed=1.0):
    """Fine loose skin: soft wrinkles that run across the body, gathered here and there."""
    w = np.sin(P[:, 0] * 1.1 + 2.6 * fbm(P, 16, seed) + 0.5 * np.sin(P[:, 1] / 4)) * sm(-0.1, 0.5, fbm(P, 20, seed + 3))
    return k * (0.42 * np.sign(w) * np.abs(w) ** 0.7 + 0.35 * fbm(P, 6, seed + 5) + 0.10 * fbm(P, 1.8, seed + 7))


def pleats(P, zc=0.0, k=10.5, deep=1.9, edge=1.45):
    """The long grooves of a whale's throat, from the lips to the belly. Returns (height, how deep in a groove 0..1)."""
    a = np.arctan2(P[:, 1], -(P[:, 2] - zc))
    g = np.abs(np.cos(a * k)) ** 0.6
    on = sm(edge, edge - 0.28, np.abs(a))
    return deep * (g - 0.6) * on, (1 - g) * on


def flush(P, N):
    """A little rose where skin lies against skin and at the joints."""
    return 0.28 * sm(0.15, 0.6, fbm(P, 15, 4)) + 0.25 * sm(-0.2, -0.9, N[:, 2])


def marks(P, N, V, top=4.0, seed=3.0):
    """The pattern of the hide, dusk on pale: rings like those of a young seal (A), a dark shawl that pales to its hem (B), broad bands under the ivory (C)."""
    if V == "A":
        d, _, who, _ = hc.cells(P * np.array((1, 1.0, 0.9)), 14.0, seed)
        r = 3.4 + 2.0 * who[..., 0]
        w = d + 0.8 * fbm(P, 4, seed + 2)
        ring = np.maximum(bump(w, r, 1.25), 0.8 * sm(1.6, 0.6, w)) * (who[..., 1] > 0.16)
        return 1.05 * ring * sm(top - 11, top + 1, P[:, 2])
    if V == "B":
        return 0.75 * sm(top - 4, top + 14, P[:, 2] + 4 * fbm(P, 14, seed))
    b = np.sin(P[:, 0] * TAU / 14.5 + 1.5 * np.sin(P[:, 1] * 0.09 + seed) + 2.2 * fbm(P, 20, seed))
    return 1.0 * sm(0.0, 0.45, b) * sm(top - 13, top - 2, P[:, 2] + 6 * fbm(P, 8, seed + 1))


def hidden(c):
    """Cover for finish(): where the pattern leaves the hide pale, only a breath of rose."""
    return np.clip(c, 0, 1)


def calf_body(V):
    p = Part(f"SM_Dreamcalf_Body_{V}", "Hide")

    def make(q):
        x, z, W, H = soft([(48, 5, 7, 8), (44, 4, 15, 17), (34, 1, 21, 23), (20, -2, 25, 27), (4, -3, 26, 27.5), (-10, -2, 23.5, 25), (-18, 0, 17, 18), (-21, 1, 6, 6)], 90)
        q.loft(np.stack([x, 0 * x, z], -1), W, H, 72, sec=2.1)
        for s in (1, -1):                                     # shoulders
            q.ball((24, s * 16.0, -7), 11.5, None, 40, 24, (1.05, 0.72, 1.35))

    def h(P, N):
        back = sm(4, 16, P[:, 2])
        roll = np.sin((P[:, 0] + 0.012 * P[:, 1] ** 2) / 4.6)   # loose skin in rolls behind the neck
        return hide(P, N, 0.9, 2) * (1 - 0.6 * sm(0, -8, P[:, 2])) + pleats(P)[0] + back * (0.5 if V == "C" else 1.5) * np.abs(roll) ** 0.8 * sm(44, 30, P[:, 0]) * sm(4, 22, P[:, 0])
    p.fuse(make, 0.8, h, "Hide", 5, cover=lambda P, N: hidden(0.7 * flush(P, N) + 1.1 * pleats(P)[1] + marks(P, N, V)))
    if V == "A":
        buds(p, (30, 19, 6, -8), lambda x: np.interp(x, [-18, 4, 20, 34, 42], [21.0, 24.2, 24.8, 23.4, 19.5]), (3.0, 3.9, 4.4, 4.0))
    if V == "B":
        shawl(p, 40, -30, lambda x: np.interp(x, [-34, -18, 4, 20, 34, 44], [22, 22.5, 24.8, 25.4, 24.6, 20.0]), 27.0, 27)
    if V == "C":
        crest(p, np.linspace(40, -17, 11), lambda x: np.interp(x, [-18, 4, 20, 34, 42], [19.5, 22.6, 23.2, 21.8, 18.0]), 25)
        flank(p, [(34, 2), (27, 11), (18, 6), (8, 12), (0, 5), (-8, 11)], 26, 27.5, 2)
    return p


def buds(p, xs, top, sizes):
    """Pearls asleep in the skin of the back: each looks out from between two heavy lids."""
    for i, (x, r) in enumerate(zip(xs, sizes)):
        z = float(top(x))
        p.ball((x, 0, z + 0.2), r, "Pearl", 34, 20)
        for s in (1, -1):
            a = np.linspace(-1.75, 1.75, 50)
            e = ends(np.linspace(0, 1, 50), .4, .4)
            Q = np.stack([x + (r + 2.6) * np.sin(a), s * (0.4 + (r + 0.1) * np.cos(a) ** 1.0 * 0.82), z + r * 0.50 - 0.045 * (r * np.sin(a) * 1.4) ** 2 - 0.2], -1)
            p.loft(Q, 2.0 * e, 2.7 * e, 22, "Hide", lambda G, b, t: 0.16 * np.sin(b * 3 + t * 9), 1.0, 0.25)
            Q2 = np.stack([Q[:, 0], s * (np.abs(Q[:, 1]) + 2.6 * e), Q[:, 2] - 1.7], -1)
            p.loft(Q2, 1.8 * e, 2.0 * e, 18, "Hide", None, 1.0, 0.2)


def crest(p, xs, top, long, wide=1.0):
    """Leaves of baleen in one row along the spine, side on to the way it walks, bent back and frayed at the end."""
    for i, x in enumerate(xs):
        size = long * (0.55 + 0.45 * math.sin(math.pi * (i + 1.5) / (len(xs) + 2)))
        z = float(top(x))
        for s in ((0,) if i % 2 else (-1, 1)):
            y = s * 3.4
            pts = [(x + 1.5, y, z - 3), (x - size * 0.10, y * 1.6, z + size * 0.40), (x - size * 0.34, y * 2.6, z + size * 0.72), (x - size * 0.74, y * 3.4, z + size * 0.86)]
            Q = np.array([q[:] for q in kc.curve(pts, 44)])
            t = np.linspace(0, 1, 44)
            comb = lambda G, a, tt: 0.30 * np.sign(np.sin(a)) * np.sin(np.cos(a) * 13) * (0.3 + 0.7 * tt)
            p.loft(Q, np.interp(t, [0, .15, .6, 1], [3.4, 5.0, 4.0, 0.9]) * wide, np.interp(t, [0, 1], [1.1, 0.35]), 40, "Pearl", comb, lambda G, a, tt: 0.95 + 0.25 * tt, cover=-1.0, up=(0, 0, 1), wear=-1.35 - 0.2 * (i % 2))
        p.loft([(x + 4, 0, z - 2), (x + 1.4, 0, z + 1.2), (x - 3, 0, z - 1.0)], [3, 7.0, 3], [1.2, 1.9, 1.2], 24, "Lining", None, 0.95)


def flank(p, spots, w, h, seed):
    for s in (1, -1):
        for i, (x, z) in enumerate(spots):
            y = s * w * math.sqrt(max(0.05, 1 - (z / h) ** 2)) * 1.015
            r = 1.8 + 1.0 * abs(math.sin(i * 1.9 + seed))
            p.ball((x, y, z), r, "Pearl", 22, 14, shade=1.6, wear=-1.35)
            a = np.linspace(0, TAU, 27)
            p.loft(np.stack([(r + 0.5) * np.cos(a), (r + 0.5) * np.sin(a), 0 * a], -1), 1.1, 0.9, 12, "Hide", None, 1.1, 0.25, caps=False, M=kc.aim((0, y / w ** 2, z / h ** 2), (x, y * 0.985, z)))


def shawl_paint(u, g):
    """Dusk over the spine that runs out in tongues down the flanks, and a second band before the hem."""
    tongue = 0.30 + 0.16 * np.cos(u * TAU * 5.5) + 0.05 * np.cos(u * TAU * 11 + 1)
    return np.clip(1.0 * sm(tongue + 0.10, tongue - 0.06, g) + 0.85 * sm(0.80, 0.88, g), 0, 1)


def shawl(p, x0, x1, top, wide, drop, seed=0.0, hem=True):
    """Skin that hangs like a blanket: heavy folds from the spine down both flanks, the lower edge scalloped."""
    def fn(u, v):
        x = x0 + (x1 - x0) * u
        s = (v - 0.5) * 2                                     # -1 .. 1 across the back
        g = np.abs(s)
        a = np.clip(g / 0.62, 0, 1) * math.pi * 0.46
        z0 = top(x)
        y = np.sign(s) * ((wide + 2.2) * np.sin(a) + 5.5 * np.clip((g - 0.62) / 0.38, 0, 1))
        low = np.clip((g - 0.62) / 0.38, 0, 1)
        z = z0 - (z0 + 1.0) * (1 - np.cos(a)) + 1.6 - low * drop * (0.72 + 0.28 * np.abs(np.sin(u * math.pi * 3.5 + s)) ** 0.7)
        k = u * TAU * 5.5 + 1.4 * np.sin(g * 3 + seed) + np.sign(s) * 0.7
        fold = np.sign(np.sin(k)) * np.abs(np.sin(k)) ** 0.75
        amp = (0.5 + 2.9 * sm(0.25, 1.0, g))
        out = amp * fold + 0.9 * np.sin(k * 2.3 + 2) * sm(0.4, 1, g)
        return np.stack([x + 0.25 * out, y + np.sign(s) * out * np.sin(a) * 0.95, z + out * np.cos(a) * 0.55], -1)
    p.sheet(fn, 170, 110, lambda u, v: 1.7 - 0.6 * np.abs(v - 0.5) * 2, "Hide", paint=lambda u, v: np.where(np.abs(v - 0.5) * 2 > 0.945, "Lining", "Hide"), cover=lambda u, v: shawl_paint(u, np.abs(v - .5) * 2), wear=1.0)
    if hem:
        for s in (0.0, 1.0):                                  # a pearl on the tip of every scallop
            for i in range(4):
                u = np.clip((i + 0.5) / 3.5 - (0.09 if s else -0.09) * 1.0, 0.03, 0.97)
                q = fn(np.array(u), np.array(s))
                p.ball((q[0], q[1], q[2] - 0.6), 1.5, "Pearl", 20, 12)


def calf_haunch(V):
    """Joint at the front end; the tail joint lies at (-44, 0, 4)."""
    p = Part(f"SM_Dreamcalf_Haunch_{V}", "Hide")

    def make(q):
        x, z, W, H = soft([(16, -1, 6, 6), (12, -1, 17, 18), (2, -1.5, 23, 24.5), (-10, -1, 22.5, 24), (-24, 1.5, 21, 21.5), (-36, 3, 16.0, 15.5), (-45, 3.6, 10.5, 9.5), (-50, 4, 7.5, 6.5), (-53, 4, 3, 3)], 90)
        q.loft(np.stack([x, 0 * x, z], -1), W, H, 72, sec=2.1)
        for s in (1, -1):
            q.ball((-24, s * 14.0, -6), 12.0, None, 40, 24, (1.2, 0.72, 1.35))

    def h(P, N):
        return hide(P, N, 0.9, 6) + pleats(P)[0] * sm(-34, -14, P[:, 0]) + 1.2 * np.abs(np.sin((P[:, 0] - 0.016 * P[:, 1] ** 2) / 4.4)) * sm(6, 16, P[:, 2]) * sm(-22, -34, P[:, 0])
    p.fuse(make, 0.8, h, "Hide", 5, cover=lambda P, N: hidden(0.7 * flush(P, N) + 1.1 * pleats(P)[1] * sm(-34, -14, P[:, 0]) + marks(P + np.array((-10, 0, 1)), N, V)))
    if V == "A":
        buds(p, (-12, -25), lambda x: np.interp(x, [-44, -36, -24, -10, 0], [12.5, 18.0, 22.0, 22.4, 22.4]), (3.4, 2.7))
    if V == "B":
        shawl(p, 3, -42, lambda x: np.interp(x, [-46, -36, -24, -10, 0], [14.0, 19.2, 23.6, 23.6, 23.4]), 23.0, 23, 2.0)
    if V == "C":
        crest(p, np.linspace(-5, -40, 7), lambda x: np.interp(x, [-44, -36, -24, -10, 0], [10.5, 16.5, 20.5, 21.0, 21.0]), 19, 0.85)
        flank(p, [(-6, 10), (-15, 5), (-24, 13), (-33, 8)], 22.5, 24, 5)
    return p


def calf_neck(V):
    """From the breast (origin) forward to the head joint at (18, 0, 2). Short and thick."""
    p = Part(f"SM_Dreamcalf_Neck_{V}", "Hide")

    def make(q):
        x, z, W, H = soft([(-14, -4, 6, 6), (-10, -4, 16, 18), (0, -2, 18.2, 20), (10, 0, 16.6, 18), (19, 1.5, 15.4, 16), (26, 2, 12, 12), (29, 2, 5, 5)], 70)
        q.loft(np.stack([x, 0 * x, z], -1), W, H, 60, sec=2.1)

    def h(P, N):
        return hide(P, N, 0.8, 9) + pleats(P)[0] + 1.5 * np.abs(np.sin((P[:, 0] + 0.02 * P[:, 1] ** 2) / 3.6)) ** 0.8 * sm(2, 9, P[:, 2]) * sm(22, 12, P[:, 0])
    p.fuse(make, 0.8, h, "Hide", 4, cover=lambda P, N: hidden(0.7 * flush(P, N) + 1.1 * pleats(P)[1] + marks(P + np.array((34, 0, 8)), N, V, 6)))
    if V == "A":
        buds(p, (5,), lambda x: 17.6, (2.6,))
    if V == "B":
        shawl(p, 20, -10, lambda x: np.interp(x, [-10, 0, 10, 20], [15.5, 18.4, 18.4, 17.6]), 18.6, 17, 4.0, hem=False)
    if V == "C":
        crest(p, np.linspace(17, -4, 4), lambda x: np.interp(x, [-6, 0, 10, 20], [14.5, 16.4, 16.4, 15.6]), 19, 0.85)
    return p


EYE = (11.0, 13.6, 9.6)
GAZE = np.array((0.50, 0.70, 0.52)) / np.linalg.norm((0.50, 0.70, 0.52))


def eye_frame(s):
    """Frame of the eye on side s: Z looks out of it, Y goes up, X along the lids."""
    z = GAZE * np.array((1, s, 1))
    y = np.array((0, 0, 1.0)) - z * z[2]
    y /= np.linalg.norm(y)
    x = np.cross(y, z)
    M = Matrix.Identity(4)
    for c, col in enumerate((x, y, z, np.array(EYE) * np.array((1, s, 1)))):
        for r in range(3):
            M[r][c] = float(col[r])
    return M


def top_of(x):
    """Upper edge of the muzzle, for things that sit on it."""
    return np.interp(x, [-10, 0, 10, 20, 30, 39, 45, 49], [14.0, 18.5, 17.0, 10.8, 7.0, 5.6, 4.6, 1.0])


def calf_head(V):
    """Joint at the nape. The head of a young whale that never grew into its mouth: a high brow, two eyes that stand out like a calf's and look
    up at whoever comes, a narrow bridge, and a broad soft muzzle with nostrils and whiskers."""
    p = Part(f"SM_Dreamcalf_Head_{V}", "Hide")

    def make(q):
        x, z, W, H = soft([(-14, 1, 5, 5), (-10, 1, 13.5, 13), (0, 2.5, 16.6, 15.6), (10, 2.0, 14.8, 13.0), (20, 0.2, 12.8, 10.0), (30, -1.6, 14.4, 8.2), (39, -2.8, 18.0, 7.6), (45, -3.4, 17.2, 6.4), (49, -4.2, 12.4, 4.4), (51, -4.6, 5.0, 2.0)], 110)
        q.loft(np.stack([x, 0 * x, z], -1), W, H, 88, sec=2.35)
        q.ball((3, 0, 11.0), 10.0, None, 44, 26, (1.15, 1.0, 0.75))       # the melon of the brow
        for s in (1, -1):
            q.ball((9.0, s * 11.2, 6.8), 8.0, None, 40, 24, (1.15, 0.90, 0.92))   # the eye stands out of it
            q.ball((42.0, s * 9.2, 0.2), 7.8, None, 36, 22, (0.95, 1.0, 0.72))    # the two soft halves of the lip
            q.ball((23.0, s * 12.0, -4.0), 6.5, None, 30, 18, (1.3, 0.7, 0.8))    # cheek

    def eye_d(P, s):
        c = np.array(EYE) * np.array((1, s, 1)) + GAZE * np.array((1, s, 1)) * 2.4
        return np.linalg.norm(P - c, axis=1)

    def nostril(P, s):
        a = np.array((40.5, s * 5.4)), np.array((45.0, s * 8.6))
        w = a[1] - a[0]
        t = np.clip(((P[:, :2] - a[0]) @ w) / (w @ w), 0, 1)
        return np.linalg.norm(P[:, :2] - a[0] - t[:, None] * w, axis=1)

    def h(P, N):
        out = hide(P, N, 0.55, 12)
        up = sm(0.1, 0.5, N[:, 2])
        for s in (1, -1):
            e = eye_d(P, s)
            out = out - 1.6 * sm(5.6, 3.4, e) + 0.7 * bump(e, 6.7, 0.8) + 0.45 * bump(e, 8.9, 0.8) + 0.3 * bump(e, 11.0, 0.9)
            n = nostril(P, s)
            out = out - 3.0 * sm(1.6, 0.4, n) * up + 0.9 * bump(n, 2.6, 0.9) * up
        # a long lip that droops over the jaw, a cleft in the middle of it, wrinkles across the bridge
        lip = -5.4 - 0.0030 * (P[:, 0] - 22) ** 2 + 1.0 * np.cos(P[:, 0] * 0.16)
        out += 1.0 * bump(P[:, 2], lip, 1.5) * sm(8, 16, P[:, 0])
        out -= 1.9 * sm(1.4, 0.2, np.abs(P[:, 1])) * sm(44, 49, P[:, 0])
        r = np.sin((P[:, 0] - 0.05 * P[:, 1] ** 2) * 1.05)
        out += 0.75 * np.sign(r) * np.abs(r) ** 0.6 * up * sm(17, 21, P[:, 0]) * sm(36, 31, P[:, 0])
        for s in (1, -1):                                                 # blow holes: two slits behind the brow
            out -= 1.4 * sm(1.0, 0.2, np.abs(P[:, 1] - s * (2.2 + 0.22 * (P[:, 0] + 5)))) * sm(5.0, 3.4, np.abs(P[:, 0] + 5)) * sm(10, 13, P[:, 2])
        return out

    def dusk(P, N):
        """A mask round the eyes, a dark muzzle, a pale blaze between them."""
        near = np.minimum(eye_d(P, 1), eye_d(P, -1))
        rag = 1.6 * fbm(P, 5, 21)
        mask = sm(12.5, 8.6, near + rag)
        nose = sm(33, 41, P[:, 0] + 3 * fbm(P, 6, 23) - 0.02 * P[:, 1] ** 2) * sm(-9, -3, P[:, 2] + rag)
        cup = np.maximum(sm(2.6, 0.8, nostril(P, 1)), sm(2.6, 0.8, nostril(P, -1)))
        blaze = sm(3.6, 5.6, np.abs(P[:, 1]) + rag) + sm(33, 40, P[:, 0])
        rest = {"A": 0.0, "B": 0.0, "C": 0.9 * sm(0.2, 0.6, np.sin(P[:, 0] * 0.42 + 1.2 * fbm(P, 9, 5))) * sm(0, 6, P[:, 2]) * sm(22, 14, P[:, 0])}[V]
        return hidden(0.5 * flush(P, N) + np.maximum(np.maximum(mask * np.clip(blaze, 0, 1), nose), rest) + cup)
    p.fuse(make, 0.65, h, "Hide", 4, cover=dusk)
    for s in (1, -1):
        M = eye_frame(s)
        p.ball((0, 0, 0), 5.7, "Pearl", 44, 28, wear=0.0, M=M)
        p.ball((0, 0, 2.05), 4.25, "Amber", 36, 22, M=M, cover=-1.0)                    # the honey light in the pearl
        p.ball((0, -0.2, 5.75), 1.0, "Lining", 26, 14, (2.5, 1.0, 0.75), M=M, shade=0.35)   # and the slot of a calf in it
        a = np.linspace(0, TAU, 61)
        p.loft(np.stack([6.0 * np.cos(a), 5.5 * np.sin(a), 1.9 + 0 * a], -1), 1.5, 1.3, 16, "Lining", lambda G, b, t: 0.15 * np.sin(t * 60), 0.9, 0.2, caps=False, M=M)
        for i, (x, y, l) in enumerate(((47.0, 5.0, 9), (45.0, 10.5, 12), (41.0, 15.0, 13), (35.0, 16.6, 10))):   # whiskers thick as fingers
            z = -4.6 - 0.4 * i
            Q = kc.curve([(x - 1.5, s * (y - 0.8), z), (x + 2.2, s * (y + 1.8), z - 1.2), (x + 2.6 - 0.8 * i, s * (y + 3.0), z - 0.5 * l), (x + 0.6 - 1.2 * i, s * (y + 2.6), z - l)], 26)
            p.loft([q[:] for q in Q], np.interp(np.linspace(0, 1, 26), [0, .15, .8, 1], [1.7, 1.35, 0.8, 0.95]), np.interp(np.linspace(0, 1, 26), [0, .15, .8, 1], [1.7, 1.35, 0.8, 0.95]), 14, "Lining", lambda G, b, t: 0.10 * np.sin(t * 70), 1.0, up=(1, 0, 0))
    if V != "B":
        M = Matrix.Translation((8.5, 0, 14.4)) @ kc.RY(30)
        # folds of skin across the brow, short between the eyes and long behind them
        for x0, z0, w, h_, c, half in ((-1.6, 2.0, 2.4, 2.0, 0.35, 7.5), (2.2, 0.6, 1.8, 1.4, 0.3, 6.6), (5.6, -0.6, 1.5, 1.1, 0.3, 5.8), (-5.4, 1.8, 2.0, 1.6, 0.2, 11.0), (-9.0, 0.6, 1.6, 1.2, 0.15, 12.5)):
            y = np.linspace(-half, half, 70)
            e = ends(np.linspace(0, 1, 70), .35, .35)
            Q = np.stack([x0 - 0.024 * y * y + 0.4 * np.sin(y * 0.4 + x0), y, z0 - 0.045 * y * y], -1)
            p.loft(Q, w * e, h_ * e, 22, "Hide", lambda G, b, t: 0.14 * np.sin(b * 3 + t * 11), 1.0, c, M=M)
    else:                                                     # the blanket comes forward over the brow and ends in a tassel of pearls between the eyes
        def lock(u, v):
            y = (u - 0.5) * (30 - 19 * sm(0.1, 0.75, v))
            return np.stack([-9 + 31 * v + 0.6 * np.sin(u * 13), y + 1.0 * np.sin(v * 5), 21.2 + 2.0 * np.sin(v * 2.6) - 10.5 * v ** 2.2 - 0.030 * y * y + (0.6 + 1.2 * v) * np.sin(u * 27 + v * 2)], -1)
        p.sheet(lock, 120, 70, lambda u, v: 1.7 - 0.6 * v, "Hide", paint=lambda u, v: np.where(v > 0.92, "Lining", "Hide"), cover=lambda u, v: 0.85 * sm(0.30, 0.55, v + 0.10 * np.sin(u * 27)))
        for i, u in enumerate((0.12, 0.37, 0.63, 0.88)):
            q = lock(np.array(u), np.array(1.0))
            p.ball((q[0] + 0.8, q[1], q[2]), 1.7 + 0.5 * (i in (1, 2)), "Pearl", 24, 14)
    if V == "C":
        crest(p, np.linspace(-1, -10, 3), lambda x: np.interp(x, [-10, 0], [13.5, 18.0]), 16, 0.75)
        for i, (x, y) in enumerate(((23, 4.5), (27, -4.4), (31, 3.0), (25, -8.4), (34, -1.0), (30, 8.0))):
            p.ball((x, y, float(top_of(x)) - 0.035 * y * y), 1.1 + 0.3 * (i % 3), "Pearl", 20, 12)
    return p


def calf_jaw():
    """The deep lower lip, wider than the spoon above it, pleated below; short baleen behind it. Joint at the corner of the mouth."""
    p = Part("SM_Dreamcalf_Jaw", "Hide")

    def make(q):
        x, z, W, H = soft([(-10, -1, 6, 5), (-6, -1, 14.5, 9), (6, -2.5, 17.0, 9.6), (18, -4.0, 14.8, 8.6), (28, -5.0, 15.6, 7.4), (36, -5.4, 17.0, 6.4), (42.5, -5.2, 15.0, 4.8), (46, -5.0, 9.0, 3.0), (47.5, -4.8, 3.4, 1.4)], 80)
        q.loft(np.stack([x, 0 * x, z], -1), W, H, 72, sec=2.4)
    p.fuse(make, 0.75, lambda P, N: hide(P, N, 0.3, 15) + pleats(P, 6.0, 9.5, 1.7, 1.2)[0] * sm(42, 28, P[:, 0]), "Hide", 3, cover=lambda P, N: 0.8 * flush(P, N) + 1.0 * pleats(P, 6.0, 9.5, 1.7, 1.2)[1] * sm(42, 28, P[:, 0]))
    for i in range(27):
        g = -1.35 + 2.7 * i / 26
        x, y = 11 + 29.0 * math.cos(g), 14.0 * math.sin(g) / math.sin(1.35)
        p.loft([(x, y, -4.0), (x * 0.98, y * 0.97, -1.0), (x * 0.94, y * 0.92, 2.2)], [1.2, 1.0, 0.4], [0.5, 0.45, 0.25], 10, "Bone", None, 0.9, up=(1, 0, 0), wear=IVORY, drop=i % 2 == 1)
    return p


def calf_lids():
    """The closed eyes: swollen lids over the bulge, a dark seam and long lashes of baleen."""
    p = Part("SM_Dreamcalf_Lids", "Hide")
    for s in (1, -1):
        M = eye_frame(s)
        seam_y = lambda x: -1.6 + 0.045 * x * x

        def dome(u, v):
            a, b = u * TAU, v * math.pi * 0.56
            X, Y = np.sin(b) * np.cos(a), np.sin(b) * np.sin(a)
            r = 1 - 0.10 * np.exp(-((Y * 6.9 - seam_y(X * 7.0)) / 0.55) ** 2) + 0.022 * np.sin(Y * 15 + 2 * X * X)
            return np.stack([7.3 * r * X, 6.9 * r * Y, 7.7 * r * np.cos(b) - 0.4], -1)
        dark = lambda u, v: np.exp(-((np.sin(v * math.pi * 0.56) * np.sin(u * TAU) * 6.9 - seam_y(np.sin(v * math.pi * 0.56) * np.cos(u * TAU) * 7.0)) / 1.3) ** 2)
        p.sheet(dome, 72, 40, 0.9, "Hide", wrap=True, cover=lambda u, v: np.clip(0.25 + 1.0 * dark(u, v), 0, 1), shade=1.0, M=M)
        for i in range(9):
            x = -5.6 + 11.2 * i / 8
            y = seam_y(x) - 0.2
            z = 7.6 * math.sqrt(max(0.05, 1 - (x / 7.3) ** 2 - (y / 6.9) ** 2)) - 0.6
            Q = kc.curve([(x, y, z), (x * 1.1, y - 1.4, z + 1.9), (x * 1.35, y - 5.0, z + 2.0)], 14)
            p.loft([q[:] for q in Q], np.linspace(0.85, 0.25, 14), np.linspace(0.65, 0.25, 14), 8, "Lining", None, 0.7, up=(1, 0, 0), drop=False, M=M)
    return p


def calf_ear(V):
    """The right side fin of the head: leaves it behind the eye, falls like a curtain and trails back. Outward is -y."""
    p = Part(f"SM_Dreamcalf_Ear_{V}", "Hide")
    out, down, wide, back, n = dict(A=(15, 37, 11.5, 13, 5), B=(17, 53, 14.5, 17, 7), C=(27, 17, 15.0, 16, 6))[V]

    def fn(u, v, lift=0.0):
        s = (u - 0.5) * 2
        w = 5.0 + (wide - 5.0) * np.sin(np.clip(v * 1.25, 0, 1) * math.pi / 2)
        w = w * np.sqrt(np.clip(1 - (np.clip(v - 0.74, 0, 1) / 0.275) ** 2, 0.0, 1)) + 0.3
        turn = v * 1.45
        y = -out * np.sin(np.clip(turn * 1.15, 0, math.pi / 2))
        z = 3.5 * np.sin(v * 3.0) - down * (1 - np.cos(turn)) / (1 - math.cos(1.45))
        x = s * w - back * v ** 1.4
        k = s * n * 1.55 + 0.6 * np.sin(v * 3)
        fold = np.sign(np.sin(k)) * np.abs(np.sin(k)) ** 0.8 * (0.35 + 2.0 * v * (1 if V != "B" else 1.35)) * (1 - 0.35 * np.abs(s))
        ny, nz = np.cos(turn * 0.95), np.sin(turn * 0.95)      # which way the face of the curtain looks
        return np.stack([x, y - (fold + lift) * nz, z + (fold + lift) * ny], -1)
    p.sheet(fn, 100, 100, lambda u, v: 2.1 - 1.2 * np.maximum(np.abs(u - 0.5) * 2, v), "Hide", paint=lambda u, v: np.where((np.abs(u - 0.5) * 2 > 0.88) | (v > 0.93), "Lining", "Hide"), cover=lambda u, v: np.clip(0.15 + 0.95 * sm(0.25, 0.85, v), 0, 1))
    p.ball((0, 1.5, 0), 6.0, "Hide", 34, 20, (1.15, 0.9, 0.85), cover=0.2)
    if V == "B":
        for u in (0.3, 0.5, 0.7):
            q = fn(np.array(u), np.array(0.985))
            p.ball((q[0], q[1], q[2] - 1.0), 2.0 if u == 0.5 else 1.5, "Pearl", 24, 14)
    if V == "C":
        for k in range(6):
            u = 0.08 + 0.168 * k
            Q = fn(np.full(40, u), np.linspace(0.03, 0.965, 40), 1.3)
            p.loft(Q, np.linspace(1.3, 0.45, 40), np.linspace(1.0, 0.4, 40), 10, "Pearl", None, 1.1, cover=-1.0, up=(1, 0, 0), wear=IVORY)
    return p


# ---------------------------------------------------------------- Legs: right side, outside is -y

def limb(name, keys, knobs, voxel=0.85, k=0.7, seed=1.0, sock=None):
    """keys: (z, half width, half depth, forward). knobs: extra balls (at, radius, squash)."""
    p = Part(name, "Hide")

    def make(q):
        z, W, H, X = soft(keys, 70)
        q.loft(np.stack([X, 0 * z, z], -1), W, H, 44, up=(1, 0, 0))
        for at, r, squash in knobs:
            q.ball(at, r, None, 30, 18, squash)

    def h(P, N):
        ring = np.sin(P[:, 2] * 1.5 + 1.5 * fbm(P, 9, seed))
        near = sum(bump(P[:, 2], at[2], 6.5) for at, r, s in knobs) if knobs else 0
        return k * (0.30 * fbm(P, 5, seed) + 0.10 * fbm(P, 1.8, seed + 2) + near * 0.55 * np.sign(ring) * np.abs(ring) ** 0.6)
    p.fuse(make, voxel, h, "Hide", 3, cover=lambda P, N: np.clip(0.8 * flush(P, N) + 0.25 * sum(bump(P[:, 2], at[2], 5) for at, r, s in knobs) + (1.0 * sm(sock + 4, sock - 5, P[:, 2] + 5 * fbm(P, 6, seed + 9)) if sock is not None else 0), 0, 1))
    return p


def calf_arm():                                               # front, upper: 34 long
    return limb("SM_Dreamcalf_Arm", [(9, 3, 4, 0), (6, 8.0, 10.0, 0), (-4, 8.2, 10.2, 0), (-16, 5.2, 6.4, -0.4), (-27, 3.9, 4.6, 0), (-35, 4.2, 4.8, 0.4), (-39, 2.5, 3, 0.4)], [((0.8, 0, -33.5), 5.6, (1.05, 0.95, 1.1))], seed=2)


def calf_fore():                                              # front, lower: 30 long
    return limb("SM_Dreamcalf_Fore", [(5, 3, 3, 0), (2, 4.8, 5.2, 0.6), (-8, 3.4, 3.8, 0), (-18, 2.9, 3.2, -0.3), (-27, 3.2, 3.5, 0), (-33, 3.4, 3.8, 0.3), (-35, 2, 2, 0.3)], [((0, 0, -29.5), 4.0, (1, 0.95, 0.95))], seed=5, sock=-9)


def calf_thigh():                                             # rear, upper: 35 long
    return limb("SM_Dreamcalf_Thigh", [(9, 4, 5, 0), (6, 8.6, 12, -0.5), (-4, 9.2, 12.4, -0.5), (-16, 6.2, 8.0, -0.4), (-28, 4.2, 5.2, 0), (-36, 4.4, 5.0, 0.2), (-40, 2.5, 3, 0)], [((0.8, 0, -34.0), 5.6, (1.05, 0.95, 1.05))], seed=8)


def calf_shank():                                             # rear, lower: 30 long, with a heel behind
    return limb("SM_Dreamcalf_Shank", [(5, 3, 3, 0), (2, 4.8, 5.4, 0.2), (-8, 3.6, 4.6, -0.6), (-18, 2.9, 3.4, -0.6), (-27, 3.2, 3.5, 0), (-33, 3.4, 3.8, 0.3), (-35, 2, 2, 0.3)], [((0, 0, -29.5), 4.0, (1, 0.95, 0.95)), ((-3.6, 0, -4.0), 3.8, (1, 0.8, 1.3))], seed=11, sock=-11)


def calf_pad():
    """Ankle at the origin, sole at -10.6: the skin of the leg falls over the foot in a bell with a scalloped hem, two soft toes look out."""
    p = Part("SM_Dreamcalf_Pad", "Hide")

    def bell(u, v, r_in=0.0):
        a = u * TAU
        k = 9
        lap = np.sign(np.sin(a * k)) * np.abs(np.sin(a * k)) ** 0.7
        r = np.interp(v, [0, .12, .3, .6, .85, 1], [3.3, 4.6, 5.4, 8.2, 11.6, 13.2]) + lap * (0.15 + 1.35 * v ** 1.3) - r_in
        z = 5.5 - 15.6 * v ** 1.05 + 0.9 * np.cos(a * k * 2) * v ** 4
        return np.stack([0.8 + 1.8 * v + r * 1.04 * np.cos(a), r * 0.94 * np.sin(a), z], -1)
    p.sheet(bell, 216, 50, lambda u, v: 1.5 - 0.5 * v, "Hide", wrap=True, paint=lambda u, v: np.where(v > 0.92, "Lining", "Hide"), cover=lambda u, v: 0.95 - 0.35 * sm(0.55, 0.95, v), shade=1.0)
    for i, z in enumerate((3.4, 0.6)):
        a = np.linspace(0, TAU, 61)
        r = 5.0 + 1.1 * i
        p.loft(np.stack([0.9 + r * np.cos(a), r * 0.95 * np.sin(a), z + 0.5 * np.sin(a * 3 + i)], -1), 1.2, 1.5, 16, "Hide", lambda G, b, t: 0.2 * np.sin(t * 40), 1.0, 0.3, caps=False)
    for y in (3.6, -3.6):
        p.ball((11.4, y, -7.4), 4.2, "Hide", 34, 20, (1.25, 0.82, 0.76), cover=0.35)
        p.ball((15.4, y * 1.05, -7.6), 2.2, "Pearl", 24, 14, (0.8, 1.0, 0.8))
    p.loft([(0, 0, 4), (0.5, 0, -4), (1, 0, -10.4)], [3.6, 5.2, 8.0], [3.8, 5.6, 8.5], 30, "Lining", None, 0.5, up=(1, 0, 0))
    for q in p.V:                                             # flat on the ground
        q[:, 2] = np.maximum(q[:, 2], -10.6)
    return p


def calf_tail():
    """Thick at the root: it carries the fluke. 30 long, the next joint at (-28, 0, 0)."""
    p = Part("SM_Dreamcalf_Tail", "Hide")
    x, W, H, Z = soft([(9, 4, 4, 0), (6, 9.0, 8.6, 0), (-2, 8.8, 8.2, 0), (-14, 6.8, 5.8, 0.4), (-26, 5.2, 4.0, 0), (-32, 3.6, 3.0, 0), (-34, 1, 1, 0)], 130)
    p.loft(np.stack([x, 0 * x, Z], -1), W, H, 72, "Hide", lambda G, a, t: 0.8 * np.abs(np.sin(G[..., 0] * 0.62 + 0.5 * np.cos(a * 2))) + 0.25 * fbm(G, 4, 3), 1.0, lambda G, a, t: 0.25 + 0.2 * fbm(G, 9, 2))
    return p


def calf_fluke():
    """The fluke of a young whale, soft as cloth: spreads flat, 74 wide, a hem of rose, five folds in each half."""
    p = Part("SM_Dreamcalf_Fluke", "Hide")
    x, W, H = soft([(5, 1.6, 1.4), (2, 5.0, 3.8), (-8, 4.6, 3.2), (-18, 3.0, 2.2), (-25, 1, 0.8)], 60)
    p.loft(np.stack([x, 0 * x, 0 * x], -1), W, H, 40, "Hide", lambda G, a, t: 0.4 * np.abs(np.sin(G[..., 0] * 0.7)), cover=0.25)
    for s in (1, -1):
        def fn(u, v, s=s):                                    # u from the front edge back to the notch, v outward
            tip = 37.0
            y = 2.0 + (tip - 2.0) * v
            front = 1.0 - 4 * v - 17.0 * v ** 2.1
            rear = -22.0 + 5.5 * np.sin(v * math.pi) ** 1.0 - 4.0 * v
            rear = np.where(v > 0.86, rear + (front - 1.0 - rear) * (np.clip(v - 0.86, 0, 1) / 0.14) ** 1.6, rear)
            X = front + (rear - front) * u
            z = 1.6 * np.sin(v * 2.6) - 7.0 * v ** 2 + (0.25 + 1.4 * v * (1 - 0.4 * v)) * np.sin(u * 15 + v * 4) + 1.2 * np.sin(v * 11) * u * v
            return np.stack([X, s * y, z], -1)
        p.sheet(fn, 74, 80, lambda u, v: 3.0 - 1.9 * np.maximum(v, np.abs(u - 0.4) * 1.4).clip(0, 1), "Hide", paint=lambda u, v: np.where((u > 0.90) | (v > 0.95), "Lining", "Hide"), cover=lambda u, v: np.clip(1.1 * sm(0.25, 0.8, np.maximum(v * 0.95, u * 0.9)), 0, 1))
    return p


# ---------------------------------------------------------------- Loose things

def calf_mist():
    """Mist round the feet of a woken calf: three low banks, one round the other, that swell and run out in thin tongues. Pivot on the floor."""
    p = Part("SM_Dreamcalf_Mist", "Veil")
    for i, (r0, r1, high, k) in enumerate(((26, 66, 21, 5), (40, 86, 15, 7), (56, 108, 9, 9))):
        def fn(u, v, i=i):
            a = u * TAU
            lobe = 0.5 + 0.5 * np.sin(a * k + i * 1.3 + 0.7 * np.sin(a * 2 + i))
            small = np.sin(a * (2 * k + 3) + i)
            r = r0 + (r1 - r0) * v * (0.72 + 0.34 * lobe * v) + 2.0 * small * v
            z = high * np.sin(math.pi * np.clip(v, 0, 1) ** 0.62) ** 0.9 * (0.70 + 0.34 * lobe + 0.05 * small) + 0.6 + 0.5 * i
            return np.stack([r * 1.18 * np.cos(a), r * 0.88 * np.sin(a), z], -1)
        p.sheet(fn, 180, 26, 0.5, "Veil", wrap=True, shade=lambda u, v: 0.30 + 0.70 * np.sin(np.clip(v, 0, 1) ** 0.62 * math.pi) ** 0.8)
    return p


def calf_gift():
    """What is left where the calf lay down: a warm fold of hide with a great pearl in it. Pivot on the floor."""
    p = Part("SM_Dreamcalf_Gift", "Hide")
    for i, (r, z, w, h, n) in enumerate(((17.5, 3.4, 5.4, 4.6, 7), (12.6, 6.6, 4.6, 5.0, 6), (9.4, 10.0, 3.2, 4.6, 5))):
        a = np.linspace(0, TAU, 181)
        Q = np.stack([(r + 0.9 * np.sin(a * n + i)) * np.cos(a), (r + 0.9 * np.sin(a * n + i)) * np.sin(a), z + 0.9 * np.sin(a * (n - 2) + 2 * i)], -1)
        p.loft(Q, w, h, 36, "Hide" if i != 1 else "Lining", lambda G, b, t, i=i, n=n: 0.8 * np.sin(b * 3 + t * TAU * (n + 4)) + 0.4 * fbm(G, 6, i), 1.0, lambda G, b, t: 0.3 * sm(0.3, -0.6, np.sin(b)), caps=False)
    p.ball((0, 0, 13.5), 9.2, "Pearl", 80, 50, wear=0.0, rough=0.003)
    for q in p.V:
        q[:, 2] = np.maximum(q[:, 2], 0.0)
    for i in range(7):
        a = i * 2.39996
        r = 20.5 + 1.5 * math.sin(i * 3)
        p.ball((r * math.cos(a), r * math.sin(a), 1.5), 1.2 + 0.5 * (i % 3), "Pearl", 18, 12)
    return p


def joints(V):
    rows = [("Body", None, (0, 0, 88), (0, 0, 0)), ("Spine1", "Body", (-10, 0, 1), (0, 0, 0)), ("Neck", "Body", (34, 0, 8), (14, 0, 0)), ("Head", "Neck", (18, 0, 2), (-36, 0, 0)),
            ("Jaw", "Head", (3, 0, -8), (0, 0, 0)), ("Lids", "Head", (0, 0, 0), (0, 0, 0)), ("FinL", "Head", (-3, -15, 4), (0, 0, 0)), ("FinR", "Head", (-3, 15, 4), (0, 0, 0))]
    for i, s in ((1, -1), (2, 1)):
        rows += [(f"Leg{i}", "Body", (26, 15 * s, -14), (-8, 0, 0)), (f"Knee{i}", f"Leg{i}", (0, 0, -34), (14, 0, 0)), (f"Foot{i}", f"Knee{i}", (0, 0, -30), (-6, 0, 0))]
    for i, s in ((3, 1), (4, -1)):
        rows += [(f"Leg{i}", "Spine1", (-26, 15 * s, -15.6), (16, 0, 0)), (f"Knee{i}", f"Leg{i}", (0, 0, -35), (-30, 0, 0)), (f"Foot{i}", f"Knee{i}", (0, 0, -30), (14, 0, 0))]
    return rows + [("Tail1", "Spine1", (-46, 0, 4), (24, 0, 0)), ("Tail2", "Tail1", (-28, 0, 0), (-34, 0, 0))]


LEFT = ("Leg1", "Knee1", "Foot1", "Leg4", "Knee4", "Foot4")


def wears(V):
    q = f"_{V}"
    out = [("Body", "SM_Dreamcalf_Body" + q), ("Spine1", "SM_Dreamcalf_Haunch" + q), ("Neck", "SM_Dreamcalf_Neck" + q), ("Head", "SM_Dreamcalf_Head" + q), ("Jaw", "SM_Dreamcalf_Jaw"), ("Lids", "SM_Dreamcalf_Lids"),
           ("FinL", "SM_Dreamcalf_Ear" + q), ("FinR", "SM_Dreamcalf_Ear" + q), ("Tail1", "SM_Dreamcalf_Tail"), ("Tail2", "SM_Dreamcalf_Fluke")]
    for i in (1, 2):
        out += [(f"Leg{i}", "SM_Dreamcalf_Arm"), (f"Knee{i}", "SM_Dreamcalf_Fore"), (f"Foot{i}", "SM_Dreamcalf_Pad")]
    for i in (3, 4):
        out += [(f"Leg{i}", "SM_Dreamcalf_Thigh"), (f"Knee{i}", "SM_Dreamcalf_Shank"), (f"Foot{i}", "SM_Dreamcalf_Pad")]
    return out


SHARED = tuple("SM_Dreamcalf_" + n for n in ("Jaw", "Lids", "Arm", "Fore", "Thigh", "Shank", "Pad", "Tail", "Fluke", "Mist", "Gift"))
PARTS = {"SM_Dreamcalf_Body": (calf_body, 2200, 1024), "SM_Dreamcalf_Haunch": (calf_haunch, 1800, 1024), "SM_Dreamcalf_Neck": (calf_neck, 1000, 512), "SM_Dreamcalf_Head": (calf_head, 1700, 512),
         "SM_Dreamcalf_Jaw": (calf_jaw, 420, 256), "SM_Dreamcalf_Lids": (calf_lids, 420, 256), "SM_Dreamcalf_Ear": (calf_ear, 380, 256), "SM_Dreamcalf_Arm": (calf_arm, 260, 256), "SM_Dreamcalf_Fore": (calf_fore, 220, 256),
         "SM_Dreamcalf_Thigh": (calf_thigh, 260, 256), "SM_Dreamcalf_Shank": (calf_shank, 220, 256), "SM_Dreamcalf_Pad": (calf_pad, 300, 256), "SM_Dreamcalf_Tail": (calf_tail, 200, 256), "SM_Dreamcalf_Fluke": (calf_fluke, 300, 256),
         "SM_Dreamcalf_Mist": (calf_mist, 1600, 128), "SM_Dreamcalf_Gift": (calf_gift, 1400, 512)}
GAP = 175
REST = {}
LOOSE = (("SM_Dreamcalf_Gift", 0), ("SM_Dreamcalf_Mist", 0))


def folded(sag):
    """Added pitches of the legs when the body sinks by sag and the feet stay where they stand, as the puppet bends them."""
    out = {"Neck": (-8, 0, 0)}
    for legs, l1, l2, p1, p2 in (((1, 2), 34.0, 30.0, -8.0, 6.0), ((3, 4), 35.0, 30.0, 16.0, -14.0)):
        a, b = math.radians(p1), math.radians(p2)
        x, z = l1 * math.sin(a) + l2 * math.sin(b), l1 * math.cos(a) + l2 * math.cos(b) - sag      # foot joint seen from the hip, z downward
        d = min(max(math.hypot(x, z), abs(l1 - l2) + 0.5), l1 + l2 - 0.1)
        way = 1 if p2 > p1 else -1
        at = math.atan2(x, z)
        k1 = math.acos((l1 * l1 + d * d - l2 * l2) / (2 * l1 * d))
        k2 = math.acos((l2 * l2 + d * d - l1 * l1) / (2 * l2 * d))
        n1, n2 = math.degrees(at - way * k1), math.degrees(at + way * k2)
        for i in legs:
            out[f"Leg{i}"], out[f"Knee{i}"], out[f"Foot{i}"] = (n1 - p1, 0, 0), ((n2 - n1) - (p2 - p1), 0, 0), (p2 - n2, 0, 0)
    return out


SPECIAL = {"awake": dict(view="front", drop=("Lids",), pose={"Neck": (22, 0, 0), "Head": (6, 0, 0), "Jaw": (-14, 0, 0)}), "lie": dict(view="front", pose=folded(52), lift=-52.0)}
