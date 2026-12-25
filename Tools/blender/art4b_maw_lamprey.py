"""Cling Lamprey: a pleated ribbon with a round mouth and one pearl for an eye. Three looks:
A Satin (pale rose, plum hem, white pearl), B Ruff (plum back, broad ivory ruff, dark pearl), C Beads (ivory, pearls along the back, honey eye, two tails)."""
from art4b_maw_core import *  # noqa: F401,F403

BACK = dict(A="Hide", B="Lining", C="Bone")
IVORY = -1.75                                                # wear given outright: ivory rubbed pale all over
BELLY = dict(A="Bone", B="Hide", C="Hide")
HEM = dict(A="Lining", B="Bone", C="Lining")
PLEATS = dict(A=5, B=4, C=6)


def ribbon(p, V, x0, x1, keys, start=0.0, seg=112, n=150):
    """A length of the body from x0 (front) back to x1. keys: (x, half width, half height). start: how far along the ribs already are."""
    x, W, H = soft(keys, n)
    P = np.stack([x, x * 0, x * 0], -1)
    k = PLEATS[V]

    def d(G, a, t):
        s = np.sin(a)
        X = G[..., 0] + start
        top = sm(0.02, 0.45, s)
        low = sm(-0.10, -0.40, s)
        pleat = 1.15 * (np.abs(np.cos(a * k + 0.22 * np.sin(X / 9.0))) ** 0.55 - 0.72)
        rib = 0.95 * (np.abs(np.sin(X * math.pi / 5.2)) ** 0.7 - 0.6)
        cross = 0.45 * np.sin(X / 2.6 + 1.6 * np.sin(a * 2)) * sm(0.2, 0.9, fbm(G, 14, 3))     # the cloth gathers a little across
        return (top * (pleat + cross) + low * rib) * np.minimum(1, W[:, None] / 7) + 0.25 * fbm(G, 5, 7)
    shade = lambda G, a, t: 1.0 - 0.10 * sm(0.1, -0.2, np.sin(a))
    paint = lambda G, a, t: np.where(np.sin(a) > -0.06, BACK[V], BELLY[V])
    cover = lambda G, a, t: 0.55 * sm(0.62, 0.12, np.abs(np.cos(a * k + 0.22 * np.sin((G[..., 0] + start) / 9.0)))) * sm(0.05, 0.4, np.sin(a))
    p.loft(P, W, H, seg, None, d, shade, cover, IVORY + 0.25 if V == "C" else 1.0, paint=paint, sec=2.25)
    return x, W


def hem(p, V, x0, x1, inner, wide, nu=120, nv=9, wave=9.0, high=2.3, mat=None, start=0.0, fall=1.5, sides=(1, -1), z=-1.0):
    """The ruffled hem along both sides. inner, wide: fn(x) cm."""
    for s in sides:
        def fn(u, v):
            x = x0 + (x1 - x0) * u
            X = x + start
            w = wide(x)
            up = np.sin(X / wave * TAU + s * 0.8) + 0.35 * np.sin(X / wave * 2.3 * TAU + 1.0)
            y = inner(x) * 0.90 + v * w + 0.12 * w * np.cos(X / wave * TAU) * v
            return np.stack([x + 0.8 * v * np.cos(X / wave * TAU), s * y, z + v ** 1.2 * high * up - fall * v * v], -1)
        p.sheet(fn, nu, nv, lambda u, v: 1.25 - 0.75 * v, mat or HEM[V], shade=lambda u, v: 0.62 + 0.38 * v, wear=IVORY if HEM[V] == "Bone" else 1.0)


def lamprey_body(V):
    p = Part(f"SM_Lamprey_Body_{V}", BACK[V])
    keys = [(20, 5.5, 5.0), (17.5, 10.5, 9.6), (12, 13.0, 11.6), (0, 14.8, 10.6), (-13, 13.6, 8.8), (-18.5, 10.0, 6.4), (-21, 5.0, 3.4)]
    ribbon(p, V, 20, -21, keys, 0.0, 128, 150)
    inner = lambda x: np.interp(x, [-20, 0, 18], [11.5, 14.4, 11.5])
    hem(p, V, 13, -19, inner, lambda x: np.interp(x, [-19, -10, 4, 13], [7.4, 7.4, 5.4, 1.0]), 90)
    if V == "A":                                              # a shawl collar of two soft rolls
        for x, r, w in ((13.0, 13.4, 2.6), (8.2, 14.6, 2.2)):
            a = np.linspace(0, TAU, 97)[:-1]
            a = np.append(a, a[0] + TAU)
            Q = np.stack([x + 0.9 * np.sin(a * 3), r * np.cos(a), r * 0.88 * np.sin(a)], -1)
            p.loft(Q, w, w * 1.25, 22, "Lining", lambda G, b, t: 0.35 * np.sin(b * 5 + t * 60), up=(1, 0, 0), caps=False)
    if V == "B":                                              # the ruff: a pleated wheel of ivory, shorter below so that it clears the floor
        for turn, (r1, x, lean) in enumerate(((27.0, 12.5, -7.0), (22.0, 15.5, -4.0))):
            def fn(u, v):
                a = u * TAU
                far = r1 - 9.0 * sm(0.1, -0.9, np.sin(a)) - 2.0 * turn
                r = 10.0 + (far - 10.0) * v
                w = np.sin(a * 17 + turn * 1.5)
                return np.stack([x + lean * v ** 1.3 + 3.1 * v ** 0.8 * np.sign(w) * np.abs(w) ** 0.7, r * np.cos(a) * (1 + 0.012 * w), r * np.sin(a) * 0.95], -1)
            p.sheet(fn, 340, 12, lambda u, v: 0.9 - 0.2 * v, "Bone" if turn == 0 else "Hide", wrap=True, shade=lambda u, v: 0.42 + 0.58 * v, wear=IVORY)
    if V == "C":
        beads(p, np.arange(14, -20, -5.4), lambda x: np.interp(x, [-20, -13, 0, 12, 18], [7.6, 9.2, 11.0, 11.8, 10.2]), lambda x: np.interp(x, [-20, 2, 18], [1.9, 2.9, 1.9]))
    return p


def beads(p, xs, top, size):
    for i, x in enumerate(xs):
        r = float(size(x))
        z = float(top(x))
        p.ball((x, 0, z + r * 0.35), r, "Pearl", 26, 16)
        a = np.linspace(0, TAU, 33)
        p.loft(np.stack([x + (r + 0.35) * np.cos(a), (r + 0.35) * np.sin(a), z + 0.1 + a * 0], -1), 0.75, 0.75, 10, "Lining", None, 0.8, up=(0, 0, 1), caps=False)


def lamprey_head(V):
    """A purse drawn together: pleats run into a round mouth, the inside is a bowl of folds with small pegs."""
    p = Part(f"SM_Lamprey_Head_{V}", BACK[V])
    many = dict(A=20, B=16, C=24)[V]
    keys = [(-7.5, 4.0), (-6, 8.4), (-2.5, 11.8), (3, 13.0), (9, 12.2), (14, 12.6), (18, 14.6), (20.5, 16.0)]
    x, R = soft(keys, 120)
    inn_x = np.array([21.4, 21.0, 19.6, 17.4, 14.5, 11.5, 9.0, 7.4])
    inn_r = np.array([15.0, 13.2, 11.8, 10.6, 9.2, 7.0, 4.0, 0.4])
    X = np.concatenate([x, np.interp(np.linspace(0, 1, 50), np.linspace(0, 1, 8), inn_x)])
    Q = np.concatenate([R, np.interp(np.linspace(0, 1, 50), np.linspace(0, 1, 8), inn_r)])
    n = len(x)

    def k(a, xx, i):
        fold = np.abs(np.cos(a * many / 2 + 0.25 * np.sin(xx / 5))) ** 0.6 - 0.6
        far = sm(-3, 13, xx)
        out = np.ones_like(a)
        out[:n] = 1 + (0.035 + 0.115 * far[:n]) * fold[:n] + 0.02 * fbm(np.stack([xx, a * 4, a * 0], -1)[:n], 3, 2)
        out[n:] = 1 + 0.11 * np.cos(a[n:] * many / 2) + 0.06 * np.sin(xx[n:] * 2.2)
        return out
    rows = np.arange(len(X))[:, None]
    p.turn(X, Q, 200, k, paint=lambda G, a, i: np.where(rows * np.ones_like(a) < n, np.where(np.sin(a) > -0.25, BACK[V], BELLY[V]), "Lining"), flat=(1.0, 0.92),
           shade=lambda G, a, i: np.where(rows < n, 1.0, np.interp(G[..., 0], [7, 16, 21], [0.18, 0.5, 0.9])), cover=lambda G, a, i: np.where(rows < n, 0.5 * sm(0.55, 0.1, np.abs(np.cos(a * many / 2 + 0.25 * np.sin(G[..., 0] / 5)))) * sm(0, 12, G[..., 0]), 0))
    for ring, (r, xx, count) in enumerate(((10.2, 17.2, 13), (7.0, 12.6, 9))):
        for i in range(count):
            a = TAU * (i + 0.5 * ring) / count
            p.peg((xx, r * math.cos(a), r * 0.92 * math.sin(a)), (1.0, -0.75 * math.cos(a), -0.75 * math.sin(a)), 1.15 - 0.25 * ring, 3.0 - ring, "Bone", 12, drop=ring == 1)
    # The socket of the one eye: two lids of cloth, folded round the pearl, with a gathered brow behind it.
    for r, w, z, tilt in ((7.0, 2.1, 12.0, 14), (8.9, 2.0, 10.8, 12)):
        a = np.linspace(0, TAU, 81)
        Q = np.stack([r * 1.08 * np.cos(a), r * np.sin(a), 0.7 * np.cos(2 * a)], -1)
        M = Matrix.Translation((5, 0, z)) @ kc.RY(tilt)
        p.loft(Q, w, w * 1.05, 20, "Lining" if V != "B" else "Hide", lambda G, b, t: 0.32 * np.sin(b * 3 + t * TAU * 9), 0.95, up=(0, 0, 1), caps=False, M=M)
    for i in range(3):
        a = np.linspace(-1.25, 1.25, 40)
        r = 11.0 + 2.6 * i
        Q = np.stack([5 - r * np.cos(a), r * np.sin(a) * 0.86, 12.4 - 0.9 * i - 0.030 * (r * np.sin(a)) ** 2], -1)
        p.loft(Q, 1.5 * ends(np.linspace(0, 1, 40), .4, .4), 1.7 * ends(np.linspace(0, 1, 40), .4, .4), 14, BACK[V], None, up=(0, 0, 1))
    if V == "B":                                              # two ivory brow ribs like a drawn hood
        for s in (1, -1):
            Q = kc.curve([(16, s * 6, 12.4), (8, s * 11.0, 13.0), (-2, s * 10.5, 11.6), (-8, s * 5, 9.6)], 40)
            p.loft(np.array([q[:] for q in Q]), 1.5 * ends(np.linspace(0, 1, 40), .3, .3), 1.9 * ends(np.linspace(0, 1, 40), .3, .3), 14, "Bone", wear=IVORY)
    return p


def lamprey_mouth(V):
    """The lips: scaled by its owner. Drawn at rest, in the plane x = 0 of its joint."""
    p = Part(f"SM_Lamprey_Mouth_{V}", "Hide" if V != "A" else "Lining")
    a = np.linspace(0, TAU, 241)
    if V == "A":                                              # a gathered roll
        r = 15.4
        Q = np.stack([1.0 + 0.5 * np.sin(a * 14), r * np.cos(a), r * 0.92 * np.sin(a)], -1)
        p.loft(Q, 3.3, 3.5, 30, "Lining", lambda G, b, t: 0.75 * np.sin(t * TAU * 28) * (0.4 + 0.6 * np.cos(b) ** 2) + 0.2 * fbm(G, 4, 3), up=(1, 0, 0), caps=False)
        Q = np.stack([3.2 + a * 0, 13.0 * np.cos(a), 13.0 * 0.92 * np.sin(a)], -1)
        p.loft(Q, 1.5, 1.5, 16, "Hide", None, up=(1, 0, 0), caps=False)
        count, r, long = 14, 12.4, 5.2
    elif V == "B":                                            # nine scalloped petals
        def fn(u, v):
            b = u * TAU
            lap = np.abs(np.cos(b * 4.5)) ** 0.6
            r = 12.6 + v * (4.5 + 3.4 * lap)
            return np.stack([1.0 + 4.2 * v - 5.0 * v * v + 0.8 * np.sin(b * 27) * v, r * np.cos(b), r * 0.92 * np.sin(b)], -1)
        p.sheet(fn, 270, 14, lambda u, v: 2.2 - 1.3 * v, "Hide", wrap=True, shade=lambda u, v: 0.6 + 0.4 * v)
        Q = np.stack([1.4 + a * 0, 13.2 * np.cos(a), 13.2 * 0.92 * np.sin(a)], -1)
        p.loft(Q, 2.0, 2.2, 20, "Lining", lambda G, b, t: 0.35 * np.sin(t * TAU * 36), up=(1, 0, 0), caps=False)
        count, r, long = 18, 11.6, 4.6
    else:                                                     # a string of beads on a cord
        Q = np.stack([0.4 + a * 0, 14.6 * np.cos(a), 14.6 * 0.92 * np.sin(a)], -1)
        p.loft(Q, 2.6, 2.6, 24, "Lining", lambda G, b, t: 0.4 * np.sin(t * TAU * 24 + b), up=(1, 0, 0), caps=False)
        for i in range(16):
            b = TAU * i / 16
            p.ball((2.4, 15.2 * math.cos(b), 14.0 * math.sin(b)), 2.35 + 0.35 * math.sin(i * 2.4), "Pearl", 20, 12)
        count, r, long = 12, 11.8, 5.6
    for i in range(count):
        b = TAU * (i + 0.5) / count
        big = 1.0 + 0.16 * math.sin(i * 2.1)
        p.peg((2.6, r * math.cos(b), r * 0.92 * math.sin(b)), (1.0, -0.62 * math.cos(b), -0.62 * math.sin(b)), 1.45 * big, long * big, "Bone", 14)
    return p


def lamprey_eye(V):
    p = Part(f"SM_Lamprey_Eye_{V}", dict(A="Pearl", B="Pearl", C="Amber")[V])
    p.ball((0, 0, 0), 6.6, None, 72, 48, (1, 1, 0.96), shade=dict(A=1.0, B=0.40, C=0.95)[V], wear=0.0, rough=0.004)
    if V == "C":                                              # the honey pearl sits in a thin cage of its own shell
        for i in range(3):
            a = np.linspace(-1.9, 1.9, 60)
            Q = np.stack([6.75 * np.sin(a), 0 * a, 6.55 * np.cos(a)], -1)
            p.loft(Q, 0.75 * ends(np.linspace(0, 1, 60), .3, .3), 0.6 * ends(np.linspace(0, 1, 60), .3, .3), 10, "Pearl", None, up=(0, 1, 0), M=kc.RZ(60 * i + 30))
    return p


def lamprey_fin(V):
    """Side veil, folded like a fan. Root along the body, hangs out and down to the side and swept back."""
    p = Part(f"SM_Lamprey_Fin_{V}", HEM[V])
    folds, long = dict(A=6, B=8, C=5)[V], dict(A=25, B=21, C=30)[V]

    def fn(u, v):
        root = 8 - 17 * u
        a = np.radians(8 + 58 * u)                            # each fold leaves the root at its own angle
        r = v * long * (0.80 + 0.20 * np.sin(u * math.pi) + (0.10 * np.abs(np.sin(u * folds * math.pi)) if V != "C" else 0.22 * np.abs(np.sin(u * folds * math.pi)) ** 0.5))
        tri = np.abs(((u * folds) % 1.0) - 0.5) * 2 - 0.5
        return np.stack([root - np.sin(a) * r, -np.cos(a) * r, 0.5 - 0.019 * r * r + (0.4 + 3.4 * v) * tri], -1)
    p.sheet(fn, folds * 22, 40, lambda u, v: 1.3 - 0.85 * v, HEM[V], shade=lambda u, v: 0.55 + 0.45 * v, paint=lambda u, v: np.where(v > 0.86, "Hide" if V != "B" else "Lining", HEM[V]))
    p.ball((-1, 0.6, 0), 4.4, BACK[V], 28, 16, (2.0, 0.8, 0.95))
    return p


def lamprey_mid(V):
    p = Part(f"SM_Lamprey_Mid_{V}", BACK[V])
    keys = [(6, 5.0, 3.4), (4, 10.0, 6.6), (0, 13.2, 8.4), (-10, 12.8, 8.0), (-20, 11.8, 7.4), (-27, 10.8, 6.8), (-31, 8.0, 5.2), (-33, 4.0, 2.6)]
    ribbon(p, V, 6, -33, keys, -16, 112, 150)
    hem(p, V, 4, -31, lambda x: np.interp(x, [-33, -20, 0, 6], [9.5, 11.0, 12.2, 11.0]), lambda x: np.interp(x, [-31, -14, 4], [8.4, 9.6, 7.6]), 100, start=-16)
    if V == "C":
        beads(p, np.arange(-1, -30, -5.6), lambda x: np.interp(x, [-30, 0], [6.9, 8.8]), lambda x: np.interp(x, [-30, 0], [1.9, 2.3]))
    if V == "B":                                              # ivory slats lie across the back, like the bones of a fan
        for x in (-3, -10, -17, -24):
            a = np.linspace(0.35, math.pi - 0.35, 40)
            w, h = np.interp(x, [-27, 0], [10.8, 13.0]), np.interp(x, [-27, 0], [7.3, 8.9])
            e = ends(np.linspace(0, 1, 40), .25, .25)
            p.loft(np.stack([x - 2.2 * np.sin(a) + 1.5, w * np.cos(a), h * np.sin(a)], -1), 1.7 * e, 1.0 * e, 14, "Bone", None, up=(1, 0, 0), wear=IVORY)
    return p


def lamprey_tail(V):
    p = Part(f"SM_Lamprey_Tail_{V}", BACK[V])
    keys = [(5, 4.0, 2.4), (3, 7.0, 4.4), (0, 9.2, 5.6), (-10, 8.0, 4.8), (-22, 5.4, 3.2), (-34, 2.8, 1.6), (-42, 1.0, 0.7)]
    ribbon(p, V, 5, -42, keys, -39, 88, 140)
    inner = lambda x: np.interp(x, [-42, -34, -22, -10, 0, 4], [0.6, 2.4, 4.8, 7.4, 8.5, 7.5])
    if V != "C":
        hem(p, V, 3, -47, inner, lambda x: np.interp(x, [-47, -43, -34, -20, 3], [1.0, 11.0, 15.0, 11.0, 7.0] if V == "B" else [1.0, 6.5, 11.0, 10.0, 7.0]), 150, 12, start=-39, high=2.8)
        if V == "B":
            for x in (-4, -13, -22):
                a = np.linspace(0.4, math.pi - 0.4, 36)
                w, h = np.interp(x, [-30, 0], [3.8, 9.2]), np.interp(x, [-30, 0], [2.4, 6.0])
                e = ends(np.linspace(0, 1, 36), .25, .25)
                p.loft(np.stack([x - 2.0 * np.sin(a) + 1.5, w * np.cos(a), h * np.sin(a)], -1), 1.4 * e, 0.9 * e, 12, "Bone", None, up=(1, 0, 0), wear=IVORY)
    else:                                                     # two long ribbons
        hem(p, V, 3, -26, inner, lambda x: np.interp(x, [-26, -14, 3], [4.0, 6.5, 5.6]), 80, start=-39)
        for s in (1, -1):
            def fn(u, v):
                x = -18 - 44 * u
                w = 5.2 * np.sin(np.clip(u * 1.02 + 0.10, 0, 1) * math.pi) ** 0.6 * (1 - 0.35 * u)
                mid = s * (2 + 13 * u ** 1.1 + 2.2 * np.sin(u * 7))
                return np.stack([x, mid + (v - 0.5) * 2 * w, 1.2 - 2 * u + 2.6 * np.sin(u * 13 + s) * (0.3 + 0.7 * np.abs(v - 0.5) * 2)], -1)
            p.sheet(fn, 100, 10, lambda u, v: 0.7 + 0.9 * (1 - np.abs(v - .5) * 2), "Lining", paint=lambda u, v: np.where(np.abs(v - 0.5) < 0.16, "Shell", "Lining"))
        beads(p, (0, -5.5, -11, -16, -20.5), lambda x: np.interp(x, [-22, 0], [3.4, 5.9]), lambda x: np.interp(x, [-22, 0], [1.2, 1.8]))
    return p


def joints(V):
    return [("Body", None, (16, 0, 24), (0, 0, 0)), ("Head", "Body", (16, 0, 2), (0, 0, 0)), ("Mouth", "Head", (20, 0, 0), (0, 0, 0)), ("Eye", "Head", (5, 0, 13), (0, 0, 0)),
            ("FinL", "Body", (0, -11, 0), (0, 0, 0)), ("FinR", "Body", (0, 11, 0), (0, 0, 0)), ("Spine1", "Body", (-16, 0, 0), (0, 0, 0)),
            ("Spine2", "Spine1", (-28, 0, 0), (0, 0, 0), 0.82), ("Spine3", "Spine2", (-23, 0, 0), (0, 0, 0))]


def wears(V):
    q = f"_{V}"
    return [("Body", "SM_Lamprey_Body" + q), ("Head", "SM_Lamprey_Head" + q), ("Mouth", "SM_Lamprey_Mouth" + q), ("Eye", "SM_Lamprey_Eye" + q), ("FinL", "SM_Lamprey_Fin" + q),
            ("FinR", "SM_Lamprey_Fin" + q), ("Spine1", "SM_Lamprey_Mid" + q), ("Spine2", "SM_Lamprey_Mid" + q), ("Spine3", "SM_Lamprey_Tail" + q)]


# name without the look -> (maker, light triangles, picture size, collision hint)
PARTS = {"SM_Lamprey_Body": (lamprey_body, 1150, 512), "SM_Lamprey_Head": (lamprey_head, 1500, 512), "SM_Lamprey_Mouth": (lamprey_mouth, 1100, 512), "SM_Lamprey_Eye": (lamprey_eye, 220, 128),
         "SM_Lamprey_Fin": (lamprey_fin, 420, 256), "SM_Lamprey_Mid": (lamprey_mid, 900, 512), "SM_Lamprey_Tail": (lamprey_tail, 900, 512)}
GAP = 95
REST = {"Spine1": (0, 24, 0), "Spine2": (0, -34, 0), "Spine3": (0, -30, 0), "Head": (6, -10, 0)}     # a swimming moment, for the pictures
SPECIAL = {"belly": dict(view="game", pose={"Body": (0, 0, 180), "Spine1": (10, 14, 0), "Spine2": (8, -20, 0), "Spine3": (14, -22, 0), "Head": (-12, 0, 0)})}
