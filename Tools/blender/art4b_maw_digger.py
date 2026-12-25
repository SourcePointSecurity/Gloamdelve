"""Pearl Digger: one of those who came to mine the Sleeper for pearls and stayed. 180 high, bent from the work, lamp on the cap, sack of stones.
A Old Hand (oilskin cape, flat cap, shell spoon), B Rope Collar (quilted jacket, padded hood with the lamp on a hoop, rib pick),
C Half Pearl (one shoulder, half the face and an arm grown over with nacre, baleen rake)."""
from art4b_maw_core import *  # noqa: F401,F403

IVORY = -1.75
COAT = dict(A="Leather", B="Linen", C="Lining")
UNDER = dict(A="Cloth", B="Leather", C="Linen")
SCARF = dict(A="Linen", B="Cloth", C="Hide")


def folds(G, scale=7.0, seed=1.0):
    """Creases of heavy cloth: ridged noise, sharp above and soft below."""
    return 1 - np.abs(fbm(G, scale, seed, 3)) * 2.6


# ---------------------------------------------------------------- Body

def torso(z):
    """Middle (x), half width, half depth of the coat at a height above the hips."""
    return (hermite(TZ, TX, z), hermite(TZ, TW, z), hermite(TZ, TH, z))


TZ = np.array([-20, -8, 3, 14, 28, 40, 48, 55, 61], float)
TX = np.array([-1, -1, -2.5, -3, -1, 3, 7, 10, 12.5], float)
TW = np.array([23.5, 20.5, 17.5, 18.8, 21.0, 22.0, 20.0, 12.5, 8.0], float)
TH = np.array([18.0, 16.0, 14.0, 15.4, 16.6, 16.4, 14.6, 10.8, 8.0], float)


def round_body(z, a, out=0.0):
    """Points on the coat. a: 0 = the left side (+y), 90 degrees = front."""
    x, w, h = torso(z)
    return np.stack([x + (h + out) * np.sin(a), (w + out) * np.cos(a), z + 0 * a], -1)


def digger_body(V):
    p = Part(f"SM_Digger_Body_{V}", COAT[V])
    z = np.linspace(-20, 61, 190)
    x, W, H = torso(z)

    def d(G, a, t):
        Z = G[..., 2]
        skirt = sm(6, -20, Z)
        out = 1.7 * skirt * np.sin(a * 9 + 1.2 * np.sin(a * 2 + 1)) + 0.9 * sm(24, 4, Z) * sm(-6, 4, Z) * np.sin(Z * 1.15 + 1.5 * np.sin(a * 3))
        out = out + 1.1 * folds(G * np.array([1, 1, 0.55]), 9, 3) * (0.35 + 0.65 * sm(10, 30, Z)) - 0.6
        if V == "B":                                          # quilted in lozenges, each stitch a dimple
            u = a * 20 * 0.5 / 1.25
            q = np.abs(np.sin((u * 2.0 + Z * 0.42))) * np.abs(np.sin((u * 2.0 - Z * 0.42)))
            out = out * 0.55 + 1.9 * q ** 0.45 - 0.9
        return out + 0.18 * fbm(G, 2.2, 5)
    p.loft(np.stack([x, 0 * z, z], -1), W, H, 150, COAT[V], d, 1.0, lambda G, a, t: 0.5 * sm(2, -20, G[..., 2]) * (0.5 + fbm(G, 8, 2)), up=(1, 0, 0), sec=2.3)
    a = np.linspace(0, TAU, 161)
    for at, r, m in ((3.2, 2.5, "Leather"),):                 # belt with a brass buckle
        Q = round_body(np.full_like(a, at), a, 1.2)
        p.loft(Q, 0.9, r, 14, m, None, 0.9, up=(0, 0, 1), caps=False, sec=5)
    front = torso(3.2)
    buckle = Matrix.Translation((front[0] + front[2] + 2.0, 0, 3.2)) @ kc.RY(90)
    p.k.plate(kc.round_rect(7.4, 9.0, 1.6, 4), 1.2, c=0.35, M=buckle, mat="Brass")
    p.k.plate(kc.round_rect(4.2, 5.4, 1.0, 3), 1.7, c=0.3, M=buckle, mat="Leather")
    # The strap of the sack, over the right shoulder to the left hip.
    b = np.linspace(-0.25 * math.pi, 1.15 * math.pi, 90)
    zz = 24 + 27 * np.sin(b + math.pi) * 1.0
    Q = []
    for i in range(121):
        g = i / 120 * TAU
        hz = 26 - 25 * math.cos(g)                            # g 0: on the left hip, g pi: on the right shoulder
        Q.append(round_body(np.array(hz), np.array(-math.pi + math.pi - g if False else (math.pi * 0 + g)), 1.6 if 8 < hz < 50 else 2.2))
    p.loft(np.array(Q), 0.75, 2.3, 12, "Leather" if V != "A" else "Linen", None, 0.85, up=(0, 0, 1), caps=False, sec=5)
    # Pouches and small tools at the belt.
    for s, ang in ((1, 0.5), (-1, 0.55)):
        c = round_body(np.array(-3.0), np.array(math.pi / 2 - s * (math.pi / 2 - ang)), 3.4)
        M = Matrix.Translation(tuple(c)) @ kc.RZ(math.degrees(math.atan2(c[1], c[0] + 2)))
        p.k.box((5.5, 9.0, 10.0), (0, 0, 0), c=1.6, M=M, mat="Leather", taper=(0.9, 0.9))
        p.k.box((6.4, 9.6, 3.6), (0.2, 0, 4.2), c=1.2, M=M, mat="Leather", sh=0.85)
        p.k.rivet(tuple((M @ Vector((3.6, 0, 3.0)))[:]), tuple((M.to_3x3() @ Vector((1, 0, 0)))[:]), 1.1, 10)
    scarf(p, V)
    if V == "A":                                              # short cape of oilskin, cut in panels
        def cape(u, v, out=0.0):
            g = u * TAU
            lap = 1 + 0.035 * np.sin(g * 11) * v + 0.02 * np.sin(g * 5 + 1) * v
            w = np.interp(v, [0, .35, .7, 1], [9.5, 24.5, 30.5, 33.0]) * lap
            h = np.interp(v, [0, .35, .7, 1], [9.0, 15.0, 19.5, 21.5]) * lap
            zz = np.interp(v, [0, .35, .7, 1], [60, 53.5, 43.0, 31.0]) + 1.3 * np.cos(g * 6) * v ** 3
            return np.stack([np.interp(v, [0, .5, 1], [11.5, 6.0, 2.5]) + (h + out) * np.sin(g), (w + out) * np.cos(g), zz], -1)
        p.sheet(lambda u, v: cape(u, v, 1.5 * v * np.sign(np.sin(u * TAU * 11)) * np.abs(np.sin(u * TAU * 11)) ** 1.5), 220, 44, 1.1, "Leather", wrap=True, shade=lambda u, v: 1.0, cover=lambda u, v: 0.25 * v)
        for i in range(12):                                   # seams with rivets
            g = (i + 0.5) / 12 * np.ones(26)
            v = np.linspace(0.12, 0.97, 26)
            Q = cape(g, v, 1.7)
            p.loft(Q, 0.65, 0.65, 8, "Linen", None, 0.8, up=(0, 0, 1) if True else None)
            for v0 in (0.42, 0.9):
                c = cape(np.array(g[0]), np.array(v0), 2.0)
                p.k.rivet(tuple(c), tuple(np.array([c[0] - 3, c[1], 14.0])), 1.0, 10)
        hem = np.linspace(0, 1, 221)
        p.loft(cape(hem, np.ones(221), 1.5 * np.sign(np.sin(hem * TAU * 11)) * np.abs(np.sin(hem * TAU * 11)) ** 1.5), 1.05, 1.05, 10, "Leather", None, 0.9, caps=False)
    if V == "B":                                              # three turns of rope round the neck, felt rolls on the shoulders
        for turn, (r, zc) in enumerate(((19.0, 48.0), (16.0, 52.5), (13.0, 57.0))):
            Q = np.stack([8.0 + 0.9 * turn + r * 0.86 * np.sin(a), r * 1.06 * np.cos(a), zc + 1.6 * np.sin(a + 1 + turn) - 2.6 * np.cos(a) ** 2], -1)
            p.rope(Q, 3.0, "Linen", 22, 3, 6.5)
        for s in (1, -1):
            for i, (yy, zz, r) in enumerate(((24.5, 49.0, 7.4), (28.6, 43.0, 7.0))):
                p.ball((4, s * yy, zz), r, "Leather", 44, 24, (1.35, 0.72, 0.85), shade=0.95, rough=0.07, seed=i + s)
            for k in range(7):                                # stitches
                g = math.radians(-60 + 20 * k)
                p.k.rivet((4 + 10.4 * math.sin(g), s * 26.5, 47.5 + 5 * math.cos(g)), (math.sin(g), s * 0.5, math.cos(g)), 0.8, 8)
        coil = [(20, 17.0, -4), (20.5, 15.0, -14), (18, 19, -17), (17.5, 20.5, -6), (20, 17.5, -2)]
        p.rope([q[:] for q in kc.curve(coil, 60)], 1.3, "Linen", 12)
    if V == "C":                                              # mother of pearl has grown over the left shoulder and down the back
        plates(p, [((5.5, 23, 50.5), (0.15, 0.62, 0.78), 13.0), ((-5, 20, 48), (-0.5, 0.45, 0.75), 11.5), ((13, 21, 45), (0.62, 0.5, 0.55), 10.5), ((3, 29, 43), (0.05, 0.95, 0.35), 11.0),
                   ((-5.5, 11, 51), (-0.55, 0.15, 0.85), 9.5), ((-15, 16, 38), (-0.85, 0.42, 0.25), 11.0), ((-16, 5, 41), (-0.95, 0.05, 0.3), 9.0), ((-17, 11, 27), (-0.95, 0.25, 0.0), 8.5),
                   ((12, 15, 37), (0.85, 0.45, 0.2), 7.5), ((14.5, 11, 29), (0.93, 0.35, 0.05), 5.8)])
        for i, (x0, y0, z0, r) in enumerate(((16.6, 5, 31, 2.4), (15.6, 9, 23, 1.9), (15.4, 2, 24, 1.5), (-11.5, -4, 46, 2.3), (-17, -2, 34, 1.8), (13, 21, 33, 2.0), (10, -14, 53, 1.7), (15.5, 13, 21, 1.4))):
            p.ball((x0, y0, z0), r, "Pearl", 22, 14)
        for i in range(9):                                    # the skirt has gone to strips
            g = 0.3 + i * TAU / 9
            def strip(u, v, g=g, i=i):
                Z = -14 - v * (13 + 5 * math.sin(i * 2.3))
                ang = g + (u - 0.5) * 0.42 * (1 - 0.45 * v)
                w, h = 24.0 + 1.5 * v, 18.6 + 1.5 * v
                return np.stack([-1 + h * np.sin(ang) + 0.9 * np.sin(v * 5 + i), w * np.cos(ang), Z], -1)
            p.sheet(strip, 14, 24, 0.9, "Lining", shade=0.9)
    return p


def plates(p, rows, mat="Pearl"):
    """Scales of nacre: each a shallow scallop with growth rings, laid over one another."""
    for i, (at, way, r) in enumerate(rows):
        def fn(u, v):
            g = u * TAU
            rr = r * v * (1 + 0.05 * np.cos(g * 7 + i))
            dome = r * 0.34 * (1 - v ** 2) + 0.30 * np.sin(v * 21) * v
            return np.stack([rr * np.cos(g), rr * np.sin(g) * 0.84, dome], -1)
        p.sheet(fn, 72, 30, lambda u, v: 1.5 - 0.7 * v, mat, wrap=True, shade=lambda u, v: 0.80 + 0.20 * v, cover=lambda u, v: 0.35 * (np.sin(v * 21) < -0.5), M=kc.aim(way, at) @ kc.RZ(40 * i))


def scarf(p, V):
    a = np.linspace(0, TAU, 121)
    for i, (r, z, w) in enumerate(((11.5, 57.5, 4.0), (10.6, 62.0, 3.6))):
        Q = np.stack([11.2 + i + r * np.sin(a) * 0.96, r * np.cos(a), z + 1.2 * np.sin(a * 2 + i) - 1.6 * np.sin(a)], -1)
        p.loft(Q, w * 0.62, w, 26, SCARF[V], lambda G, b, t: 0.55 * np.sin(b * 5 + t * 46 + i) + 0.7 * fbm(G, 6, i + 2), 0.95, up=(0, 0, 1), caps=False)


# ---------------------------------------------------------------- Head

def digger_head(V):
    """Drawn with the root of the neck at the origin, looks along +X. The top of the cap is at 36."""
    p = Part(f"SM_Digger_Head_{V}", "Skin" if V != "C" else "Hide")
    skin = "Skin" if V != "C" else "Hide"

    def flesh(q):
        q.loft([(-2, 0, -6), (0, 0, 2), (1, 0, 9)], [6.2, 6.0, 6.8], [6.2, 6.0, 6.8], 32, up=(1, 0, 0))
        q.ball((1.0, 0, 17.0), 10.4, None, 40, 26, (1.02, 0.86, 1.08))
        q.ball((5.5, 0, 9.8), 6.2, None, 30, 18, (0.95, 1.02, 0.80))   # chin
        q.ball((8.0, 0, 12.6), 3.6, None, 24, 14, (0.9, 1.4, 0.8))
        for s in (1, -1):
            q.ball((7.6, s * 4.6, 14.8), 3.4, None, 24, 14, (0.8, 1.0, 0.85))
            q.ball((-0.5, s * 9.2, 15.2), 2.7, None, 20, 12, (0.8, 0.5, 1.25))
            q.ball((9.0, s * 3.8, 19.6), 2.6, None, 20, 12, (0.9, 1.5, 0.55))   # brow
        q.loft([(9.0, 0, 20.0), (12.0, 0, 16.6), (13.6, 0, 14.0), (11.0, 0, 12.8)], [1.5, 1.8, 2.5, 1.8], [1.6, 1.7, 2.1, 1.5], 20, up=(1, 0, 0))
    p.fuse(flesh, 0.62, lambda P, N: 0.10 * fbm(P, 1.6, 3) - 0.24 * np.abs(np.sin(P[:, 2] * 1.7 + 0.8 * np.cos(P[:, 1]))) * sm(3, 9, P[:, 0]) * sm(5.5, 9.0, np.abs(P[:, 1])), skin, 3, 1.0, lambda P, N: 0.25 * sm(12, 6, P[:, 2]))
    for s in (1, -1):                                         # tired eyes, almost closed
        p.ball((9.3, s * 4.1, 17.2), 1.75, "Shell", 18, 12, shade=0.9)
        p.ball((10.5, s * 4.1, 17.0), 0.85, "Ink", 12, 8, drop=True)
        g = np.linspace(-1.25, 1.25, 20)
        for up, w in ((0.75, 0.8), (-0.85, 0.65)):
            Q = np.stack([9.6 + 1.6 * np.cos(g), s * 4.1 + 2.2 * np.sin(g), 17.1 + up * np.cos(g)], -1)
            p.loft(Q, w * ends(np.linspace(0, 1, 20), .3, .3), w * ends(np.linspace(0, 1, 20), .3, .3), 10, skin, None, 0.85)
    if V != "C":                                              # the cloth over mouth and chin
        def mask(u, v):
            g = (u - 0.5) * 4.0
            w, h = 9.7 + 1.1 * v, 11.4 + 0.8 * v
            return np.stack([1.0 + h * np.cos(g) * (1.0 - 0.06 * v) + 0.45 * np.sin(v * 13 + 2 * np.cos(g * 3)), w * np.sin(g), 13.4 - 11.5 * v - 1.6 * np.cos(g) + 1.0 * np.abs(np.sin(g))], -1)
        p.sheet(mask, 90, 34, 1.0, SCARF[V], shade=lambda u, v: 0.95)
    {"A": cap_flat, "B": cap_hood, "C": cap_grown}[V](p)
    return p


def lamp(p, M, r=5.0, milk=False):
    """Brass lamp that looks along its local X: reflector, ring, honey lens, cage, wick knob."""
    X = np.array([-5.6, -5.4, -4.2, -2.0, 0.6, 1.8, 2.4, 2.2, 1.0, 0.2])
    R = np.array([0.1, 0.42, 0.62, 0.86, 1.10, 1.16, 1.06, 0.92, 0.90, 0.2]) * r
    p.turn(np.interp(np.linspace(0, 1, 60), np.linspace(0, 1, 10), X), np.interp(np.linspace(0, 1, 60), np.linspace(0, 1, 10), R), 48,
           lambda a, x, i: 1 + 0.02 * np.cos(a * 16) * (x < 0), "Brass", M=M)
    p.ball((0.9, 0, 0), r * 1.0, "Amber", 36, 22, (0.62, 1, 1), M=M, shade=0.85 if milk else 1.0)
    a = np.linspace(0, TAU, 41)
    p.loft(np.stack([2.0 + 0 * a, r * 1.08 * np.cos(a), r * 1.08 * np.sin(a)], -1), 0.8, 0.8, 10, "Brass", None, up=(1, 0, 0), caps=False, M=M)
    for g in (0.0, math.pi / 2):
        b = np.linspace(-1.4, 1.4, 26)
        Q = np.stack([1.4 + r * 0.62 * np.cos(b), r * 1.05 * np.sin(b) * math.cos(g), r * 1.05 * np.sin(b) * math.sin(g)], -1)
        p.loft(Q, 0.30, 0.30, 8, "Brass", None, up=(0, 0, 1) if g == 0 else (0, 1, 0), M=M, drop=True)
    p.k.tube(1.5, 2.4, (-3.2, 0, r * 0.78), 12, c=0.4, M=M, mat="Brass")


def cap_flat(p):
    """Low cap of eight panels with a stiff peak and a flap over the neck."""
    a_ = np.linspace(0, 1, 60)
    prof_r = np.interp(a_, [0, .12, .35, .62, .85, 1], [11.0, 12.4, 13.4, 11.6, 6.5, 0.2])
    prof_z = np.interp(a_, [0, .12, .35, .62, .85, 1], [21.0, 21.6, 25.4, 30.2, 33.0, 33.8])
    M = Matrix.Translation((0.5, 0, 0)) @ kc.RY(-90)          # local X looks up
    p.turn(prof_z, prof_r, 128, lambda g, x, i: (1 + 0.045 * (np.abs(np.sin(g * 4)) ** 0.5 - 0.7) * sm(21, 25, x)) * 1.0 + 0.018 * fbm(np.stack([x, np.cos(g) * 9, np.sin(g) * 9], -1), 5, 2), "Leather", M=M, flat=(0.92, 1.03))
    for g in range(8):
        b = np.linspace(0.02, 1, 26)
        r, z = np.interp(b, np.linspace(0, 1, 60), prof_r), np.interp(b, np.linspace(0, 1, 60), prof_z)
        an = (g + 0.5) * TAU / 8
        p.loft(np.stack([0.5 - 1.02 * r * math.cos(an) * -1, 0.93 * r * math.sin(an), z + 0.25], -1), 0.4, 0.4, 7, "Linen", None, 0.8, drop=True)
    p.k.ball((3.4, 3.4, 2.0), (0.5, 0, 34.4), 16, 8, mat="Brass")
    g = np.linspace(0, TAU, 101)
    p.loft(np.stack([0.5 + 12.7 * np.cos(g), 11.5 * np.sin(g), 22.6 + 0 * g], -1), 0.8, 1.9, 12, "Leather", None, 0.72, caps=False, sec=4)

    def peak(u, v):
        b = (u - 0.5) * 2.1
        r = 11.6 + 8.0 * v * np.cos(b * 0.86)
        return np.stack([0.8 + r * np.cos(b), r * np.sin(b) * 0.94, 22.0 - 2.6 * v - 1.2 * v * np.sin(b) ** 2], -1)
    p.sheet(peak, 60, 16, 1.2, "Leather", shade=0.92)

    def flap(u, v):
        b = math.pi + (u - 0.5) * 3.0
        r = 11.8 + 3.0 * v + 0.9 * np.sin(b * 9) * v
        return np.stack([0.5 + r * np.cos(b), r * np.sin(b) * 0.95, 22.4 - 15 * v + 1.5 * np.sin(b * 5) * v], -1)
    p.sheet(flap, 80, 26, 0.9, "Linen", shade=0.95)
    lamp(p, Matrix.Translation((13.6, 0, 27.0)) @ kc.RY(8), 6.4)
    p.loft([q[:] for q in kc.curve([(9.0, 0, 29), (4, 2.5, 34.6), (-4, 3.5, 34.0), (-11.5, 3, 27), (-13, 2, 19)], 40)], 0.75, 0.75, 10, "Leather", None, 0.8)


def cap_hood(p):
    """Deep padded hood; the lamp hangs from a brass hoop above the brow."""
    def hood(u, v):
        g = (u - 0.5) * 5.0                                   # round the head, open in front
        up = v * math.pi * 0.5
        r = 13.4 - 0.4 * np.cos(g * 2)
        zz = 2 + 20 * np.minimum(v / 0.62, 1) + 11.5 * np.sin(np.clip((v - 0.62) / 0.38, 0, 1) * math.pi / 2)
        k = np.cos(np.clip((v - 0.62) / 0.38, 0, 1) * math.pi / 2)
        k = 0.05 + 0.95 * k
        pad = 0.9 * (np.abs(np.sin(v * math.pi * 7)) ** 0.5 - 0.6)
        return np.stack([-(r + pad) * np.cos(g) * k * (1.02 + 0.03 * np.sin(v * 3)) + 0.6 + 1.8 * v, (r + pad) * 0.93 * np.sin(g) * k, zz], -1)
    p.sheet(hood, 130, 84, 1.4, "Leather", shade=1.0, cover=lambda u, v: 0.2 * (1 - v))
    pts = [hood(np.array(0.0), np.array(v)) for v in np.linspace(0, 1, 40)] + [hood(np.array(1.0), np.array(v)) for v in np.linspace(0.97, 0, 40)]
    p.loft(np.array(pts) + np.array([0.6, 0, 0]), 2.1, 2.3, 24, "Linen", lambda G, a, t: 0.45 * np.sin(t * TAU * 34), 1.0, up=(1, 0, 0))
    hoop = kc.curve([(-9, 0, 31.0), (-3, 0, 36.0), (8, 0, 38.2), (17.5, 0, 35.5), (20.5, 0, 30.0)], 50)
    p.loft([q[:] for q in hoop], 1.0, 1.0, 12, "Brass")
    p.k.ball((4.4, 4.4, 3.2), (-9, 0, 31.4), 16, 8, mat="Brass")
    lamp(p, Matrix.Translation((20.8, 0, 24.4)) @ kc.RY(20), 6.4)
    p.k.torus(1.6, 0.45, seg=18, sides=8, M=Matrix.Translation((20.5, 0, 30.4)) @ kc.RX(90), mat="Brass")


def cap_grown(p):
    """A cap under plates of nacre; the left half of the face is a smooth mask of it, its eye a pearl."""
    M = Matrix.Translation((0.5, 0, 0)) @ kc.RY(-90)
    a_ = np.linspace(0, 1, 60)
    p.turn(np.interp(a_, [0, .12, .35, .62, .85, 1], [20.4, 21.2, 25.0, 29.5, 32.0, 32.6]), np.interp(a_, [0, .12, .35, .62, .85, 1], [11.4, 12.4, 12.8, 11.0, 6.2, 0.2]), 120,
           lambda g, x, i: 1 + 0.03 * fbm(np.stack([x, np.cos(g) * 9, np.sin(g) * 9], -1), 4, 2), "Linen", M=M, flat=(0.93, 1.03))

    def mask(u, v):                                           # +y half of the face
        g = 0.06 + u * 1.9
        t = v * math.pi * 0.86 + 0.15
        r = 11.5
        return np.stack([1.0 + r * 0.98 * np.sin(t) * np.cos(g) + 0.9 * np.exp(-((u - 0.05) / 0.18) ** 2 - ((v - .55) / .2) ** 2), r * 0.90 * np.sin(t) * np.sin(g), 16.4 + r * 1.14 * np.cos(t) + 0.2 * np.sin(u * 20 + v * 9)], -1)
    p.sheet(mask, 70, 60, 1.3, "Pearl", shade=lambda u, v: 1 - 0.12 * (np.sin(u * 20 + v * 9) < -0.6))
    p.ball((10.8, 4.9, 17.4), 2.3, "Pearl", 24, 14)
    plates(p, [((1, 5, 32.5), (0.05, 0.3, 1), 9.0), ((-6, 4, 30.5), (-0.6, 0.2, 0.8), 8.5), ((-2, 10.5, 27.5), (-0.1, 0.85, 0.5), 8.0), ((-10.5, 5, 24), (-0.9, 0.35, 0.3), 8.0), ((-6, 10.5, 20.5), (-0.4, 0.9, 0.0), 7.0),
               ((-10.5, -3, 28), (-0.8, -0.2, 0.6), 7.0), ((8, 7.5, 28.2), (0.6, 0.5, 0.65), 6.2)])
    for at, r in (((4.5, -4.5, 33.3), 2.5), ((-2, -5.5, 32.6), 1.9), ((9.6, -6.6, 26.6), 1.5), ((-7.5, -8.8, 25.5), 1.8)):
        p.ball(at, r, "Pearl", 22, 14)
    lamp(p, Matrix.Translation((13.6, -2.0, 27.0)) @ kc.RZ(-8) @ kc.RY(6), 6.4, True)
    # beard of thin baleen in place of the scarf
    for i in range(15):
        y = -8 + 16 * i / 14
        x = 10.5 - 0.055 * y * y
        Q = kc.curve([(x - 1, y, 9.5), (x + 1.4, y * 1.03, 5), (x + 0.6, y * 1.0, -2 - 3 * math.cos(y / 4)), (x - 1.5, y * 0.9, -8 - 4 * math.cos(y / 4))], 24)
        p.loft([q[:] for q in Q], np.linspace(1.15, 0.25, 24), np.linspace(0.5, 0.2, 24), 8, "Bone", None, up=(1, 0, 0), wear=IVORY)


# ---------------------------------------------------------------- Limbs: drawn for the right side, outside is -y

def sleeve(p, z0, z1, keys, mat, wrinkle=1.0, seg=72, n=110, x=None, seed=1.0, side=1.0, shade=1.0):
    """Cloth round a limb from z0 down to z1. keys: (z, half width, half depth, forward)."""
    z, W, H, X = soft(keys, n)
    P = np.stack([X, 0 * z, z], -1)

    def d(G, a, t):
        Z = G[..., 2]
        ring = np.sin(Z * 0.95 + 2.6 * np.sin(a + seed) + 4.6 * fbm(G, 11, seed)) * (0.35 + 0.65 * sm(-0.35, 0.35, fbm(G, 13, seed + 8)))
        return wrinkle * (0.55 * np.sign(ring) * np.abs(ring) ** 0.7 + 0.5 * folds(G, 8, seed)) - 0.2 + 0.10 * fbm(G, 1.8, seed + 4)
    p.loft(P, W, H, seg, mat, d, shade, 0.0, up=(1, 0, 0), sec=2.15)


def digger_thigh():
    p = Part("SM_Digger_Thigh", "Cloth")
    sleeve(p, 8, -41, [(8, 4.5, 4.5, 0), (5, 9.6, 9.8, 0), (-4, 11.0, 11.2, 0), (-18, 10.2, 10.4, 0.5), (-30, 9.2, 9.4, 0.6), (-37, 9.0, 9.6, 0.4), (-42, 7.6, 8.0, 0), (-44, 4, 4, 0)], "Cloth", 1.25)
    # patch on the knee, held with stitches
    def patch(u, v):
        g = (u - 0.5) * 1.5
        return np.stack([0.6 + 10.8 * np.cos(g) + 0.3 * np.sin(v * 9), 10.2 * np.sin(g), -28 - 12 * v + 0.6 * np.sin(u * 7)], -1)
    p.sheet(patch, 34, 28, 1.0, "Leather", shade=0.95)
    return p


def digger_shin():
    p = Part("SM_Digger_Shin", "Cloth")
    sleeve(p, 6, -36, [(6, 4, 4, 0), (4, 7.8, 8.2, 0), (-4, 8.8, 9.2, -0.4), (-14, 8.4, 9.0, -1.0), (-26, 6.8, 7.2, -0.6), (-35, 6.4, 6.8, 0), (-38, 4, 4, 0)], "Cloth", 0.8, seed=5)
    # wrapped with bands of linen from the ankle to under the knee
    g = np.linspace(0, TAU * 6.2, 420)
    t = g / g[-1]
    z = -36 + 28 * t + 0.0 * g
    r = np.interp(z, [-36, -26, -14, -6], [7.2, 7.6, 9.4, 9.6])
    p.loft(np.stack([np.interp(z, [-36, -26, -14, -4], [0, -.6, -1, -.4]) + r * 1.05 * np.sin(g), r * np.cos(g), z], -1), 0.75, 2.9, 12, "Linen", lambda G, a, s: 0.25 * fbm(G, 3, 2), 0.95, up=(0, 0, 1), sec=4)
    return p


def digger_boot():
    """Ankle at the origin, sole at -10.7."""
    p = Part("SM_Digger_Boot", "Leather")

    def leather(q):
        q.loft([(-1, 0, 7), (-0.6, 0, 0), (0, 0, -5)], [7.6, 6.9, 7.2], [8.0, 7.4, 8.0], 36, up=(1, 0, 0))
        q.loft([(-9, 0, -5.4), (-3, 0, -4.6), (6, 0, -4.8), (13, 0, -5.6), (19.5, 0, -6.4)], [5.4, 7.0, 7.4, 8.2, 5.4], [4.6, 5.8, 5.6, 4.8, 3.4], 40)
    p.fuse(leather, 0.7, lambda P, N: 0.5 * np.sin(P[:, 0] * 1.5 + 0.5 * np.cos(P[:, 1])) * sm(2, 5, P[:, 0]) * sm(12, 8, P[:, 0]) * sm(-7, -3, P[:, 2]) + 0.12 * fbm(P, 2.2, 3), None, 3)
    out = [(-10, -5.0), (-11, 0), (-10, 5.0), (0, 7.4), (10, 8.8), (17, 7.2), (20.5, 2.5), (20.8, 0), (20.5, -2.5), (17, -7.2), (10, -8.8), (0, -7.4)]
    ring = kc.curve(out + [out[0]], 72)[:-1]
    p.k.plate([(q[0], q[1]) for q in ring], 2.4, (0, 0, -9.5), c=0.5, mat="Wood")
    p.ball((15.0, 0, -6.0), 7.6, "Steel", 44, 24, (0.86, 1.02, 0.62))   # toe cap
    for x in (-3.5, 4.5):
        a = np.linspace(-0.3, math.pi + 0.3, 40)
        p.loft(np.stack([x + 0 * a, 7.9 * np.cos(a), -5.6 + 6.6 * np.sin(a)], -1), 0.7, 1.5, 10, "Leather", None, 0.8, up=(1, 0, 0), sec=4)
        p.k.rivet((x, -8.0, -5.0), (0, -1, 0), 1.1, 10)
    a = np.linspace(0, TAU, 61)
    p.loft(np.stack([-1 + 8.6 * np.cos(a), 8.2 * np.sin(a), 7.4 + 0.5 * np.sin(a * 5)], -1), 1.3, 1.6, 14, "Linen", None, 0.95, caps=False)
    return p


def digger_arm(V):
    p = Part(f"SM_Digger_Arm_{V}", COAT[V])
    mat = dict(A="Cloth", B="Linen", C="Lining")[V]
    sleeve(p, 7, -33, [(7.5, 3.5, 3.5, 0), (5, 7.6, 7.8, 0), (-3, 8.8, 9.2, 0), (-14, 7.9, 8.2, 0.2), (-25, 7.4, 7.6, 0.2), (-31, 6.6, 6.8, 0), (-34, 4, 4, 0)], mat, 1.05 if V != "B" else 0.55, seed=dict(A=2, B=7, C=9)[V])
    if V == "B":                                              # bands of felt
        for z in (-9, -20):
            a = np.linspace(0, TAU, 61)
            p.loft(np.stack([0.3 + 8.7 * np.cos(a), 8.5 * np.sin(a), z + 0.5 * np.sin(a)], -1), 0.8, 1.9, 12, "Leather", None, 0.9, caps=False, sec=4)
    if V == "C":
        plates(p, [((0, -7.6, -3), (0, -1, 0.35), 6.6), ((4, -6.5, -12), (0.5, -0.9, 0.05), 5.6), ((-4, -6.4, -17), (-0.5, -0.9, 0), 5.2)])
    return p


def digger_free(V):
    """The left arm: the same sleeve with an open hand. Drawn for the right side like all limbs."""
    return digger_fore(V, True)


def digger_fore(V, free=False):
    """Elbow at the origin; the fist closes round an axis through (2, 0, -31) that the tool uses."""
    p = Part(f"SM_Digger_{'Free' if free else 'Fore'}_{V}", "Leather")
    skin = "Skin" if V == "A" else "Leather" if V == "B" else "Pearl"
    if V == "A":                                              # rolled sleeve, bare arm, leather mitt
        sleeve(p, 5, -12, [(5.5, 3.5, 3.5, 0), (4, 6.8, 7.0, 0), (-3, 7.8, 8.0, 0), (-9, 7.6, 7.8, 0.2), (-12, 6.0, 6.2, 0.2)], "Cloth", 0.8, 64, 60, seed=4)
        for i, z in enumerate((-9.0, -11.8)):
            a = np.linspace(0, TAU, 61)
            p.loft(np.stack([0.3 + 7.6 * np.cos(a), 7.4 * np.sin(a), z + 0.7 * np.sin(a + i)], -1), 1.5, 1.8, 16, "Cloth", lambda G, b, t: 0.3 * fbm(G, 3, 1), 0.95, caps=False)
        z, W, H, X = soft([(-10, 5.0, 5.4, 0.2), (-17, 5.2, 5.6, 0.2), (-24, 4.2, 4.6, 0.3), (-28, 4.0, 4.4, 0.6)], 50)
        p.loft(np.stack([X, 0 * z, z], -1), W, H, 48, skin, lambda G, a, t: 0.25 * fbm(G, 5, 2) + 0.3 * np.cos(a * 2), 1.0, up=(1, 0, 0))
    elif V == "B":                                            # quilted sleeve into a long gauntlet
        sleeve(p, 5, -14, [(5.5, 3.5, 3.5, 0), (4, 6.8, 7.0, 0), (-4, 7.8, 8.0, 0), (-13, 6.6, 6.8, 0.2), (-17, 5, 5, 0.2)], "Linen", 0.6, 64, 60, seed=4)
        z, W, H, X = soft([(-9.5, 9.4, 9.8, 0), (-12, 8.8, 9.2, 0), (-18, 6.6, 7.0, 0.2), (-25, 5.0, 5.4, 0.4), (-29, 4.8, 5.2, 0.8)], 60)
        p.loft(np.stack([X, 0 * z, z], -1), W, H, 60, "Leather", lambda G, a, t: 0.35 * folds(G, 7, 2), 0.95, up=(1, 0, 0))
        for zz, r in ((-10.0, 9.5), (-19, 6.9)):
            a = np.linspace(0, TAU, 61)
            p.loft(np.stack([0.1 + r * 1.03 * np.cos(a), r * np.sin(a), zz + 0 * a], -1), 0.9, 1.1, 10, "Brass", None, caps=False)
    else:                                                     # the arm has turned to mother of pearl, in long laps
        z, W, H, X = soft([(5, 3.5, 3.5, 0), (3.5, 6.0, 6.2, 0), (-4, 7.2, 7.4, 0), (-14, 6.4, 6.6, 0.2), (-23, 4.8, 5.2, 0.3), (-29, 4.6, 5.0, 0.8)], 100)
        saw = lambda G, a: ((-G[..., 2] + 2.2 * np.cos(a * 3)) / 5.6) % 1.0
        p.loft(np.stack([X, 0 * z, z], -1), W, H, 72, "Pearl", lambda G, a, t: 1.1 * saw(G, a) ** 1.6 + 0.10 * fbm(G, 2, 3), lambda G, a, t: 0.78 + 0.22 * saw(G, a), lambda G, a, t: 0.6 * (saw(G, a) < 0.12), up=(1, 0, 0))
        for at, r in (((6.0, -3.5, -9), 1.7), ((2.0, -6.6, -15), 1.4), ((5.6, 2.5, -18), 1.3)):
            p.ball(at, r, "Pearl", 20, 12)
        a = np.linspace(0, TAU, 61)
        p.loft(np.stack([6.6 * np.cos(a), 6.4 * np.sin(a), 3.4 + 0.8 * np.sin(a * 4)], -1), 1.4, 1.8, 16, "Lining", lambda G, b, t: 0.3 * np.sin(t * 60), caps=False)
    (open_hand if free else hand)(p, "Leather" if V != "C" else "Pearl")
    return p


def open_hand(p, mat):
    """Hangs half open, the palm to the body (+y), thumb to the front."""
    def make(q):
        q.loft([(0.6, 0, -26), (1.0, 0, -31), (1.4, 0.4, -36.5)], [2.6, 2.3, 2.0], [3.6, 4.7, 4.5], 30, up=(1, 0, 0))
        for i in range(4):
            x = 5.0 - 2.35 * i
            long = (8.2, 9.2, 8.6, 6.8)[i]
            Q = kc.curve([(x, 0.4, -35), (x * 1.08, 0.9, -35 - long * 0.45), (x * 1.06 + 0.3, 2.6, -35 - long * 0.82), (x + 0.2, 4.6, -35 - long)], 18)
            q.loft([c[:] for c in Q], np.linspace(1.45, 1.05, 18), np.linspace(1.45, 1.05, 18), 14, up=(1, 0, 0))
        Q = kc.curve([(3.0, 0.4, -29), (6.4, 1.4, -32), (8.0, 2.6, -36), (7.8, 3.6, -39)], 18)
        q.loft([c[:] for c in Q], np.linspace(1.9, 1.2, 18), np.linspace(1.9, 1.2, 18), 14, up=(1, 0, 0))
    p.fuse(make, 0.5, lambda P, N: 0.12 * fbm(P, 1.6, 2), mat, 2)


def hand(p, mat):
    """A fist round the axis of the tool. Local frame: Z along the shaft, X away from the arm."""
    M = Matrix.Translation((2, 0, -31)) @ kc.RY(75)           # same as FRotator(-75, 0, 0) seen in our frame

    def fist(q):
        q.ball((0, 0.2, 5.2), 4.4, None, 26, 16, (0.9, 0.95, 1.0))        # heel of the hand, towards the arm
        for i in range(4):
            along = -4.6 + 3.05 * i
            big = (1.55, 1.75, 1.8, 1.65)[i]
            g = np.radians(np.linspace(100, -205, 26))
            r = 3.6
            Q = np.stack([along + 0 * g, r * np.cos(g), r * np.sin(g) + 0.2], -1)
            q.loft(Q, big, big, 16, up=(1, 0, 0))
        g = np.radians(np.linspace(80, 260, 20))
        q.loft(np.stack([5.6 - 1.6 * (g - g[0]) / 3, 3.7 * np.cos(g), 3.9 * np.sin(g) + 0.2], -1), np.linspace(2.1, 1.5, 20), np.linspace(2.1, 1.5, 20), 16, up=(1, 0, 0))
    # fist is drawn round local X, with the arm on +Z; turned so that X runs up the shaft and +Z back to the elbow
    B = Matrix(((0, 0, -1, 0), (0, 1, 0, 0), (1, 0, 0, 0), (0, 0, 0, 1)))
    p.fuse(fist, 0.55, lambda P, N: 0.14 * fbm(P, 1.6, 2), mat, 2, 1.0, M=M @ B)


# ---------------------------------------------------------------- Tools: upright, grip at the origin

def digger_tool(V):
    p = Part(f"SM_Digger_Tool_{V}", "Wood")
    z = np.linspace(-78, 60, 150)
    bow = lambda z: 1.2 * np.sin(z / 31.0)
    p.loft(np.stack([bow(z), 0.5 * np.sin(z / 19), z], -1), 1.75, 1.75, 22, "Wood", lambda G, a, t: 0.22 * fbm(G * np.array([1, 1, 0.2]), 1.5, 2) + 0.15 * fbm(G, 9, 3), up=(1, 0, 0))
    for zz, h in ((-78, 7), (52, 9)):
        p.k.tube(2.5, h, (float(bow(zz + h / 2)), 0, zz), 20, c=0.5, mat="Brass")
    p.rope([(2.1 * math.cos(g) + float(bow(-9 + 18 * g / 75)), 2.1 * math.sin(g), -9 + 18 * g / 75) for g in np.linspace(0, 75, 260)], 0.62, "Linen", 8, drop=True)
    if V == "A":                                              # a scallop on a socket, worn at the edge by years of scraping
        ribs = 11

        def bowl(u, v):
            g = (u - 0.5) * 2.5
            r = 4 + 27 * v * (1 + 0.035 * np.cos(g / 2.5 * ribs * TAU))
            deep = 8.5 * np.sin(np.clip(v, 0, 1) * math.pi * 0.62) * np.cos(g * 0.85)
            lines = 0.75 * np.cos(g / 2.5 * ribs * TAU) * v + 0.25 * np.sin(v * 44)
            return np.stack([-6 + deep + lines + 5.0 * v, r * np.sin(g) * 0.88, 58 + r * np.cos(g)], -1)
        p.sheet(bowl, 132, 60, lambda u, v: 1.7 - 0.7 * v, "Bone", shade=lambda u, v: 0.80 + 0.2 * v, wear=IVORY)
        p.k.box((6, 7, 12), (-2.5, 0, 61), c=1.6, mat="Brass", taper=(0.7, 1.3))
        for y in (-2, 2):
            p.k.rivet((1.2, y, 63), (1, 0, 0), 1.1, 10)
    elif V == "B":                                            # a rib for a pick
        Q = np.array([q[:] for q in kc.curve([(-17, 0, 52), (-10, 0, 59.5), (0, 0, 62), (14, 0, 60), (28, 0, 51), (35, 0, 41)], 90)])
        t = np.linspace(0, 1, 90)
        p.loft(Q, np.interp(t, [0, .12, .35, .8, 1], [3.6, 3.4, 3.0, 2.0, 0.5]), np.interp(t, [0, .12, .35, .8, 1], [3.2, 4.0, 4.3, 2.8, 0.5]), 36, "Bone", lambda G, a, t: 0.3 * fbm(G * np.array([.3, 1, 1]), 2.4, 3) - 0.5 * np.exp(-((np.sin(a)) / .18) ** 2), up=(0, 0, 1), wear=IVORY)
        for x, zz, tilt in ((-5.5, 61, -18), (5.5, 62.2, 10)):
            p.k.ring(6.0, 1.6, 3.4, seg=30, c=0.5, M=Matrix.Translation((x, 0, zz)) @ kc.RY(90 + tilt), mat="Brass")
        p.rope([(q[0], q[1], q[2]) for q in kc.curve([(-3, 3.8, 57), (3, 4.4, 65), (4, -4.4, 57), (-3, -4.4, 65), (-3.6, 3.8, 57), (3, 4.2, 54), (0, -3.6, 52)], 90)], 0.95, "Linen", 10)
    else:                                                     # a rake: a comb of baleen set in a jaw, pearls caught in it
        g = np.linspace(-1, 1, 50)
        p.loft(np.stack([1 + 3.0 * g ** 2, 21 * g, 61 - 4.5 * g ** 2], -1), 2.3 * ends(np.linspace(0, 1, 50), .15, .15), 3.0 * ends(np.linspace(0, 1, 50), .15, .15), 26, "Bone", lambda G, a, t: 0.3 * fbm(G, 4, 3), wear=IVORY)
        for i in range(11):
            y = -19 + 3.8 * i
            zz = 61 - 4.5 * (y / 21) ** 2
            long = 23 - 4 * abs(y) / 19
            Q = kc.curve([(1, y, zz + 1), (5, y * 1.05, zz + long * 0.45), (12, y * 1.10, zz + long * 0.72), (long, y * 1.12, zz + long * 0.62)], 30)
            p.loft([q[:] for q in Q], np.linspace(1.25, 0.3, 30), np.linspace(1.9, 0.4, 30), 12, "Bone", None, 0.9 if i % 2 else 1.0, up=(0, 1, 0), wear=IVORY if i % 2 else 1.0)
        for at, r in (((8, -7.6, 72), 2.4), ((9, 3.6, 74), 3.0), ((7, 12, 70), 2.0)):
            p.ball(at, r, "Pearl", 24, 14)
        p.k.box((6, 8, 9), (0, 0, 57), c=1.6, mat="Brass", taper=(0.8, 1.3))
    return p


# ---------------------------------------------------------------- Sack and apron

def digger_sack(V):
    """Hangs behind from its strap at the origin; the open mouth shows the stones from above."""
    p = Part(f"SM_Digger_Sack_{V}", dict(A="Linen", B="Wood", C="Linen")[V])
    cx = -15.0
    keys = [(4, 13.0, 11.0), (0, 13.8, 11.8), (-6, 13.0, 11.0), (-14, 17.0, 14.0), (-28, 20.5, 16.8), (-40, 17.5, 14.5), (-47, 9.0, 7.5), (-49, 2.0, 2.0)]
    z, W, H = soft(keys, 130)
    if V != "C":
        def d(G, a, t):
            Z = G[..., 2]
            f1, f2, who, way = hc.cells(G, 12.0, 4)
            lump = 2.4 * sm(9, 2, f1) * sm(-6, -16, Z) if V == "A" else 0
            tie = 1.0 * np.sin(a * 13) * np.exp(-((Z + 6) / 5) ** 2)
            weave = 0
            if V == "B":                                      # a basket of split cane
                row = np.floor(-Z / 2.6)
                weave = 0.75 * np.sin(a * 18 + row * math.pi) * np.abs(np.cos(-Z / 2.6 * math.pi / 1.0)) ** 0.5 + 0.55 * np.abs(np.sin(-Z / 2.6 * math.pi))
                tie = 0
            return lump + tie + weave + (0.7 * folds(G * np.array([1, 1, .4]), 8, 3) - 0.3 if V == "A" else 0.0)
        p.loft(np.stack([cx + 0 * z - 1.5 * sm(0, -30, z), 0 * z, z], -1), W, H, 150, None, d, 1.0, lambda G, a, t: 0.3 * sm(-30, -46, G[..., 2]), up=(1, 0, 0))
    a = np.linspace(0, TAU, 101)
    if V == "A":                                              # rolled rim, cord, a darned patch
        p.loft(np.stack([cx + 11.6 * np.sin(a), 13.6 * np.cos(a), 4.5 + 0.8 * np.sin(a * 6)], -1), 1.8, 2.4, 18, "Linen", lambda G, b, t: 0.4 * np.sin(t * TAU * 22), 0.95, caps=False)
        p.rope(np.stack([cx + 12.0 * np.sin(a), 14.0 * np.cos(a), -6 + 0.5 * np.sin(a * 3)], -1), 1.1, "Leather", 10)

        def patch(u, v):
            g = 3.9 + u * 0.75
            zz = -18 - 15 * v
            w, h = np.interp(zz, z[::-1], W[::-1]) + 2.5, np.interp(zz, z[::-1], H[::-1]) + 2.5
            return np.stack([cx - 1.2 + h * np.sin(g), w * np.cos(g), zz + 0.8 * np.sin(u * 5)], -1)
        p.sheet(patch, 36, 36, 1.0, "Cloth", shade=0.95)
    if V == "B":                                              # hoops of brass and wood, leather lid laid back
        for zz in (2.0, -20.0, -38.0):
            w, h = np.interp(zz, z[::-1], W[::-1]) + 1.2, np.interp(zz, z[::-1], H[::-1]) + 1.2
            p.loft(np.stack([cx - 1.5 * float(sm(0, -30, zz)) + h * np.sin(a), w * np.cos(a), zz + 0 * a], -1), 0.8, 1.9, 12, "Brass" if zz == 2.0 else "Leather", None, 0.95, caps=False, sec=4)

        def lid(u, v):
            y = (u - 0.5) * 24
            return np.stack([cx - 11 - 6 * np.sin(v * 1.8), y * (1 - 0.15 * v), 4.5 + 5.0 * np.sin(v * 2.6) - 13 * v * v + 0.6 * np.sin(u * 9)], -1)
        p.sheet(lid, 40, 34, 1.3, "Leather")
    if V == "C":                                              # a net of cord full of pearls that cannot be carried by one person
        rng = np.random.default_rng(5)
        spots = []
        for tries in range(900):
            g, zz = rng.uniform(0, TAU), rng.uniform(-46, 2)
            r = rng.uniform(3.2, 7.2)
            w, h = np.interp(zz, z[::-1], W[::-1]) - r * 0.8, np.interp(zz, z[::-1], H[::-1]) - r * 0.8
            c = np.array([cx + max(h, 0) * math.sin(g), max(w, 0) * math.cos(g), zz])
            if all(np.linalg.norm(c - q) > (r + s) * 0.80 for q, s in spots):
                spots.append((c, r))
        p.loft(np.stack([cx + 0 * z, 0 * z, z], -1), W * 0.72, H * 0.72, 40, "Lining", None, 0.45, up=(1, 0, 0))
        for i, (c, r) in enumerate(spots):
            p.ball(c, r, ("Pearl", "Pearl", "Slate", "Pearl", "Shell")[i % 5], 24, 14, rough=0.0 if i % 5 not in (2, 4) else 0.10, seed=i)
        for s in (1, -1):
            for k in range(9):
                t = np.linspace(0, 1, 60)
                zz = 3 - 50 * t
                g = k * TAU / 9 + s * t * 2.4
                w, h = np.interp(zz, z[::-1], W[::-1]) + 0.9, np.interp(zz, z[::-1], H[::-1]) + 0.9
                p.loft(np.stack([cx + h * np.sin(g), w * np.cos(g), zz], -1), 0.75, 0.75, 8, "Linen", None, 0.95, up=(0, 0, 1) if False else (1, 0, 0), wear=0.8)
        p.rope(np.stack([cx + 11.6 * np.sin(a), 13.6 * np.cos(a), 3.6 + 0 * a], -1), 1.6, "Linen", 14)
        return p
    rng = np.random.default_rng(3)                            # stones in the open mouth, one of them already half pearl
    for i, (x, y, zz, r) in enumerate(((-2, 5, 3.5, 6.6), (-1, -6, 4.0, 6.0), (4, 0, 5.5, 5.6), (-6, 0, 5.0, 5.4), (3.6, 7, 6.5, 4.0), (-5, -8, 5.8, 3.8), (1, 1, 9.0, 4.4))):
        p.ball((cx + x, y, zz), r, ("Slate", "Pearl", "Basalt", "Slate", "Pearl", "Shell", "Slate")[i], 30, 18, (1.05, 1.1, 0.9), rough=0.0 if i in (1, 4) else 0.13, seed=i + 2, wear=1.0)
    return p


def digger_apron(V):
    p = Part(f"SM_Digger_Apron_{V}", dict(A="Leather", B="Bone", C="Linen")[V])

    def base(u, v, out=0.0):
        y = (u - 0.5) * (24 + 7 * v)
        g = (u - 0.5) * 2
        ripple = (1.3 * np.sin(u * 15 + 0.7) + 0.7 * np.sin(u * 31)) * v
        return np.stack([1.5 + 5.5 * v - 5.0 * g * g + ripple + out, y, 2 - 40 * v + 2.5 * g * g * v], -1)
    if V == "A":
        p.sheet(base, 90, 90, 1.2, "Leather", shade=1.0, cover=lambda u, v: 0.45 * sm(0.55, 1.0, v))
        p.sheet(lambda u, v: base(0.2 + 0.6 * u, 0.22 + 0.32 * v, 1.2 + 0.9 * np.sin(v * math.pi) + 0.7 * np.sin(u * math.pi)), 50, 36, 0.9, "Leather", shade=0.92)
        t = np.linspace(0, 1, 60)
        for edge in (base(0 * t + 0.012, t, 0.3), base(0 * t + 0.988, t, 0.3), base(t, 0 * t + 0.99, 0.3)):
            p.loft(edge, 0.85, 0.85, 10, "Linen", None, 0.85, up=(1, 0, 0))
    elif V == "B":                                            # scales of ivory on a leather flap
        p.sheet(base, 60, 60, 0.9, "Leather", shade=0.8)
        for r in range(7):
            for c in range(6 + r % 2):
                u0 = (c + 0.5 + (0 if r % 2 else 0.25)) / (6.5 + 0.4 * (r % 2)) * 0.98
                v0 = 0.03 + r * 0.128
                q = base(np.array(min(u0, 0.97)), np.array(v0), 1.0)

                def scale(u, v, q=q, r=r, c=c):
                    w = 2.9 * np.sqrt(np.clip(1 - np.clip((v - 0.45) / 0.55, 0, 1) ** 2, 0, 1)) + 0.1
                    return np.stack([q[0] + 0.35 + 1.1 * v + 0.8 * (1 - ((u - .5) * 2) ** 2) + v * 7.6 * 0.13, q[1] + (u - 0.5) * 2 * w, q[2] - 7.6 * v], -1)
                p.sheet(scale, 12, 12, 0.7, "Bone", shade=lambda u, v: 0.65 + 0.35 * v, wear=IVORY + 0.2 * ((r * 3 + c) % 3))
    else:
        def torn(u, v):
            end = 0.78 + 0.16 * np.sin(u * 17) + 0.06 * np.sin(u * 41 + 1)
            return base(u, v * end)
        p.sheet(torn, 110, 80, 0.8, "Linen", cover=lambda u, v: 0.4 * v)
        for i in range(12):
            u, v = (0.13 + 0.61803 * i) % 0.86 + 0.07, 0.12 + 0.055 * i
            q = base(np.array(u), np.array(min(v, 0.7)), 0.9)
            p.ball(tuple(q), 1.0 + 0.5 * ((i * 7) % 5) / 4, "Pearl", 16, 10)
    p.loft(np.array([base(np.array(u), np.array(0.0), 0.4) for u in np.linspace(0, 1, 30)]), 1.2, 1.7, 12, "Leather", None, 0.9)
    return p


# ---------------------------------------------------------------- Loose things

def digger_stone():
    """A stomach stone, polished by long turning: two bands of nacre run round it."""
    p = Part("SM_Digger_Stone", "Slate")
    seg, rows = 160, 100
    A, B = np.arange(seg) / seg * TAU, np.linspace(0, math.pi, rows + 1)

    def fn(D):
        P = D * 22
        r = 21.0 * (1 + 0.05 * fbm(P, 22, 3, 2)) + 0.7 * fbm(P, 7, 5) - 0.9 * sm(0.25, 0.6, fbm(P, 6, 9))
        band = P[..., 2] * 0.8 + P[..., 0] * 0.5 + 4 * fbm(P, 16, 6)
        nacre = (np.abs(band - 5) < 3.4) | (np.abs(band + 9) < 1.8)
        r = r + 0.55 * nacre
        return dict(h=r * np.array(1.0), mat=np.where(nacre, 1, 0), shade=1.0)
    p.slot("Pearl")
    p.globe(fn, seg, rows, M=kc.SC(1.03, 0.98, 0.95))
    return p


def digger_hump():
    """What is seen of a digger who travels below: the lining is pushed up before him in thick folds that ride over each other, the lining has
    split between them and the light of his cap leaks out, folds trail behind like the wash of a boat."""
    p = Part("SM_Digger_Hump", "Coral")

    def dome(x, y):
        r = np.sqrt(((x - 14) / np.where(x > 14, 50, 88)) ** 2 + (y / (57 - 0.16 * np.clip(14 - x, 0, 90))) ** 2)
        return 36 * np.clip(1 - r ** 2, 0, 1) ** 0.9, r

    def make(q):
        # the whole of it, then the folds he pushes before him: broad at the foot, thin where they ride over the next one
        x = np.linspace(-73, 63, 70)
        k = np.sqrt(np.clip(1 - ((x - 14) / np.where(x > 14, 50, 88)) ** 2, 0.004, 1))
        q.loft(np.stack([x, 0 * x, 0 * x - 3], -1), (57 - 0.16 * np.clip(14 - x, 0, 90)) * k, 37 * k, 90)
        for i, (R, wide, w, h, half) in enumerate(((56, 62, 10.0, 7.0, 1.42), (45, 55, 11.0, 9.0, 1.25), (31, 42, 10.0, 8.5, 1.10), (-22, 47, 7.0, 5.0, 1.0), (-42, 40, 6.5, 4.5, 0.9))):
            back = R < 0
            a = np.linspace(-half, half, 90)
            R = abs(R)
            X = (13 + R * np.cos(a) if not back else -R - 12 + 26 * np.cos(a)) + 2.4 * np.sin(a * 4 + i * 2)
            Y = wide * np.sin(a)
            Z = dome(X, Y)[0] + 0.12 * h + 1.6 * np.sin(a * 5 + 1.3 * i)
            e = ends(np.linspace(0, 1, 90), .45, .45) * (0.88 + 0.16 * np.sin(a * 6 + 1.7 * i))
            q.loft(np.stack([X, Y, Z], -1), w * e, h * e, 26)

    # where the light of his cap leaks out: splits that follow the hollows between the folds (radius, half width, middle angle, half length, half gape)
    SPLITS = ((50.5, 58, -0.30, 0.62, 1.25), (38.0, 48, 0.30, 0.66, 1.6), (21.0, 34, -0.10, 0.80, 1.5))

    def line(k, n=90):
        R, wide, mid, half, gape = SPLITS[k]
        t = np.linspace(-1, 1, n)
        a = mid + half * t
        x = 13 + R * np.cos(a) + 2.4 * np.sin(a * 4 + k) + 0.9 * np.sin(t * 9 + k)
        return np.stack([x, wide * np.sin(a)], -1), gape * np.sqrt(np.clip(1 - t * t, 0, 1)) * (0.80 + 0.25 * np.sin(t * 7 + k))

    def split(P):
        """How far from the nearest split: 0 inside, 1 at its edge."""
        out = np.full(len(P), 9.0)
        for k in range(len(SPLITS)):
            L, w = line(k, 70)
            for c, r in zip(L, w):
                out = np.minimum(out, np.maximum(np.hypot(P[:, 0] - c[0], P[:, 1] - c[1]) - r, 0) / 2.0)
        return out

    def h(P, N):
        x, y, z = P.T
        far = x + 0.0125 * y * y + 4.0 * np.sin(y / 11 + 1)
        wash = np.sign(np.sin(far * TAU / 14)) * np.abs(np.sin(far * TAU / 14)) ** 0.6 * sm(2, -14, x)
        wet = np.sin(y / 1.7 + 3 * fbm(P, 12, 2)) * sm(0.0, 0.4, fbm(P, 16, 7))
        e = split(P)
        return 2.1 * wash + 0.35 * wet + 1.5 * fbm(P, 13, 3) + 0.25 * fbm(P, 4.5, 5) + 1.3 * bump_(e, 1.35, 0.5) - 3.2 * sm(0.9, 0.1, e)

    def cover(P, N):
        x, y, z = P.T
        return 1.0 * sm(1.3, 0.5, split(P)) + 0.6 * sm(0.35, -0.2, N[:, 2]) * sm(1, 6, z)
    bump_ = lambda v, at, wide: np.exp(-((v - at) / wide) ** 2)
    p.fuse(make, 1.0, h, "Coral", 9, cover=cover, paint=lambda P, N: np.where(split(P) < 0.75, "Lining", "Coral"))
    skin = p.V[-1].copy()

    def top(x, y, r=2.2):
        """Height of the finished skin."""
        near = np.hypot(skin[:, 0] - x, skin[:, 1] - y) < r
        return float(np.median(np.sort(skin[near, 2])[-12:])) if near.any() else 0.0
    for q in p.V:                                             # flat on the ground
        q[:, 2] = np.maximum(q[:, 2], -1.5)
    for k in range(len(SPLITS)):
        L, w = line(k, 60)
        t = np.gradient(L, axis=0)
        o = np.stack([-t[:, 1], t[:, 0]], -1) / np.hypot(*t.T)[:, None] * (w + 2.6)[:, None]
        z = np.array([min(top(*(c + d)), top(*(c - d))) for c, d in zip(L, o)])
        for _ in range(14):
            z[1:-1] = 0.5 * z[1:-1] + 0.25 * (z[:-2] + z[2:])
        p.loft(np.column_stack([L, z - 1.3]), np.maximum(w * 1.6, 0.2), 1.0, 16, "Amber", None, 1.0, -1.0)
    for i in range(18):                                       # pearls that the wave has shaken loose
        g = i * 2.39996
        r = 0.34 + 0.036 * i
        x, y = 6 + 62 * r * math.cos(g), 52 * r * math.sin(g)
        z = top(x, y)
        if z > 3 and split(np.array([(x, y, z)]))[0] > 1.6:
            p.ball((x, y, z + 0.6), 1.8 + (i % 4) * 0.6, "Pearl", 18, 12)
    return p


def digger_nacre():
    """The shell a digger gives to another: open plates round a capsule 100 wide and 120 high."""
    p = Part("SM_Digger_NacreShell", "Pearl")
    for ring, (z, r, count, size) in enumerate(((26, 47, 7, 27), (62, 51, 8, 28), (96, 38, 6, 25))):
        for i in range(count):
            g = TAU * (i + 0.5 * (ring % 2)) / count
            way = (math.cos(g), math.sin(g), (-0.18, 0.12, 0.85)[ring])

            def fn(u, v, i=i, ring=ring):
                h = u * TAU
                fan = 1 + 0.05 * np.cos(h * 11) * v
                rr = size * v * fan * (0.78 + 0.22 * np.cos(h))
                dome = 6.5 * (1 - v ** 2) + 0.55 * np.sin(v * 26) * v + 0.4 * np.cos(h * 11) * v
                return np.stack([rr * np.cos(h), rr * np.sin(h) * 0.86, dome], -1)
            M = kc.aim(way, (r * math.cos(g), r * math.sin(g), z)) @ kc.RZ(math.degrees(g) + 180)
            p.sheet(fn, 66, 34, lambda u, v: 2.2 - 1.2 * v, "Pearl", wrap=True, shade=lambda u, v: 0.78 + 0.22 * v, cover=lambda u, v: 0.4 * (np.sin(v * 26) < -0.6), M=M)
    return p


def joints(V):
    rows = [("Body", None, (0, 0, 84), (0, 0, 0)), ("Head", "Body", (12, 0, 59), (0, 0, 0))]
    for s, side in ((-1, "L"), (1, "R")):
        rows += [("Leg" + side, "Body", (0, 13 * s, -2), (9, 0, 0)), ("Knee" + side, "Leg" + side, (0, 0, -37), (-16, 0, 0)), ("Foot" + side, "Knee" + side, (0, 0, -35), (7, 0, 0)),
                 ("Arm" + side, "Body", (4, 26 * s, 48), (12 if s < 0 else 20, 0, 0)), ("Fore" + side, "Arm" + side, (0, 0, -29), (40 if s < 0 else 55, 0, 0))]
    return rows + [("Tool", "ForeR", (2, 0, -31), (-75, 0, 0)), ("HangSack", "Body", (-17, 0, 42), (0, 0, 0)), ("HangApron", "Body", (15, 0, -4), (0, 0, 0))]


def wears(V):
    q = f"_{V}"
    out = [("Body", "SM_Digger_Body" + q), ("Head", "SM_Digger_Head" + q), ("Tool", "SM_Digger_Tool" + q), ("HangSack", "SM_Digger_Sack" + q), ("HangApron", "SM_Digger_Apron" + q)]
    for s in "LR":
        out += [("Leg" + s, "SM_Digger_Thigh"), ("Knee" + s, "SM_Digger_Shin"), ("Foot" + s, "SM_Digger_Boot"), ("Arm" + s, "SM_Digger_Arm" + q), ("Fore" + s, ("SM_Digger_Free" if s == "L" else "SM_Digger_Fore") + q)]
    return out


SHARED = ("SM_Digger_Thigh", "SM_Digger_Shin", "SM_Digger_Boot", "SM_Digger_Stone", "SM_Digger_Hump", "SM_Digger_NacreShell")
PARTS = {"SM_Digger_Body": (digger_body, 2200, 1024), "SM_Digger_Head": (digger_head, 2000, 512), "SM_Digger_Thigh": (digger_thigh, 360, 256), "SM_Digger_Shin": (digger_shin, 420, 256),
         "SM_Digger_Boot": (digger_boot, 480, 256), "SM_Digger_Arm": (digger_arm, 420, 256), "SM_Digger_Fore": (digger_fore, 700, 512), "SM_Digger_Free": (digger_free, 700, 512), "SM_Digger_Tool": (digger_tool, 800, 512),
         "SM_Digger_Sack": (digger_sack, 1600, 512), "SM_Digger_Apron": (digger_apron, 600, 512), "SM_Digger_Stone": (digger_stone, 700, 256), "SM_Digger_Hump": (digger_hump, 2600, 512),
         "SM_Digger_NacreShell": (digger_nacre, 2600, 512)}
GAP = 110
REST = {"Head": (-4, 6, 0)}
LOOSE = (("SM_Digger_Stone", 20), ("SM_Digger_Hump", 0), ("SM_Digger_NacreShell", 0))
