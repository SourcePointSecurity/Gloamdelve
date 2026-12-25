"""GLOAMDELVE: the Dream, a pale sleeper of folds and mist, in parts for the puppet system. See Docs/ART_V4B.md, section Bosses.

python Tools\\blender_gate.py --limit 900 -- --python Tools\\blender\\art4b_dream.py -- --only Dream_* --state whole,hurt --export
  --quick, --shots: as in art4b_mayor.py. Pictures: game, front, back, turned, strike, hurt, light, far, face
The large cloths are let fall by Blender's cloth solver once and then kept in the temporary folder (delete it to let them fall anew).
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art4b_bosses_core import *  # noqa: E402,F401,F403
import art4b_bosses_core as bc  # noqa: E402
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar, smooth01, wob  # noqa: E402

SPECS = {}
cos, sin, pi = np.cos, np.sin, math.pi
NIGHT = "Starstone"                                            # what one sees where the folds open


def piece(name, mat, light, size=512, **kw):
    def deco(fn):
        SPECS["SM_" + name] = dict(draw=fn, mat=mat, light=light, size=size, **kw)
        return fn
    return deco


def kept(name, make_, mark):
    """Result of a cloth that has fallen, from the last time if nothing changed."""
    os.makedirs(bc.CACHE, exist_ok=True)
    path = os.path.join(bc.CACHE, "cloth_%s_%08x.npy" % (name, zlib.crc32(repr(mark).encode())))
    if os.path.exists(path):
        return np.load(path)
    t0 = time.time()
    out = make_()
    np.save(path, out)
    print("CLOTH %s %.0f s" % (name, time.time() - t0), flush=True)
    return out


def drape(p, G, wrap=False, t=0.9, up=1, cut=None, mat="Linen", inner=NIGHT, weave=0.10, seed=1, hem=0.5, shade=1.0, M=None, dense=1.0, fine=0.35, flip=False, **kw):
    """A grid of points (columns, rows, 3) as cloth: smoothed, with a hem and the last small creases."""
    n, m = G.shape[:2]
    F0 = sampled(smoother(G, wrap, up), wrap)
    F = (lambda u, v: F0(1 - u, v)) if flip else F0
    nu, nv = int((n if wrap else n - 1) * 2 ** up * dense), int((m - 1) * 2 ** up * dense)

    def lift(u, v, P):
        return fine * pn(P * [1, 1, 0.45], 7.5, seed) + 0.4 * fine * pn(P, 3.1, seed + 2)
    p.skin(F, nu, nv, t, mat, rim=hem, wide=1.9, lift=lift, cut=None if cut is None else ((lambda u, v: cut(1 - u, v)) if flip else cut), wrap=wrap, inner=inner, shade=shade, M=M,
           lo=(max(8, nu // 4), max(4, nv // 4)), wear=0.7, **kw)
    return F


def holes(seed, share, at=(), size=0.55, low=None):
    """cut() for torn cloth: holes by noise, at given places, and a ragged lower edge (v = 0 or 1 by low)."""
    def cut(u, v):
        q = V3(u * 9, v * 6, seed)
        n = pn(q, 1.0, seed) + 0.5 * pn(q, 0.4, seed + 1)
        out = 0.62 - share - n * 0.75
        for (a, b, r) in at:
            out = np.minimum(out, np.hypot((u - a) * 2.0, v - b) - r * (1 + 0.55 * n))
        if low is not None:
            edge, deep = low
            d = np.abs(v - edge)
            ragged = deep * (0.45 + 0.9 * pn(V3(u * 16, 0, seed + 4), 1.0, seed) + 0.5 * pn(V3(u * 60, 0, seed), 1.0, seed + 6))
            out = np.minimum(out, (d - ragged) * 6)
        return out
    return cut


# ---------------------------------------------------------------- The face

FACE_H, FACE_W = 50.0, 38.0


def disc(u, v):
    """Square to round, with cells of nearly equal size."""
    a, b = 2 * u - 1, 2 * v - 1
    return a * np.sqrt(np.maximum(0, 1 - b * b / 2)), b * np.sqrt(np.maximum(0, 1 - a * a / 2))


def bump(y, z, cy, cz, sy, sz, p=2.0):
    return np.exp(-(((np.abs(y - cy) / sy) ** 2 + (np.abs(z - cz) / sz) ** 2) ** (p / 2)))


def lid_line(d):
    """Height of the shut lid's edge over the middle of the eye; d: -1..1 from the inner to the outer corner."""
    return -3.0 * (1 - np.abs(d) ** 2.2) + 0.6 * d


def features(y, z, awake=0.0):
    """How far the face stands out over its plain bowl, in cm."""
    s = np.abs(y)
    d = 0 * y
    d = d + 2.6 * bump(y, z, 0, 27, 22, 13)                                         # forehead
    d = d - 2.6 * bump(s, z, 34, 14, 8, 14)                                         # temples
    brow = 15.5 + 2.4 * np.sin(np.clip(s / 26, 0, 1) * pi * 0.95) - 0.004 * s * s
    d = d + 2.3 * np.exp(-((z - brow) / 3.4) ** 2) * sm(1, 6, s) * sm(31, 20, s)      # brows
    d = d - 6.6 * bump(s, z, 14.5, 8.0, 9.5, 6.6, 2.6)                               # sockets
    d = d - 2.8 * bump(s, z, 6.4, 9.0, 3.4, 5.0)                                    # beside the nose
    e = 1 - ((s - 15.0) / 10.2) ** 2 - ((z - 6.6) / 6.6) ** 2
    d = d + 6.4 * np.sqrt(np.clip(e, 0, 1)) * sm(0, 0.2, e)                          # the eyes under their lids
    t = (s - 15.0) / 9.6
    on = sm(1.06, 0.92, np.abs(t))
    line = 5.2 + lid_line(t)
    d = d - 1.25 * np.exp(-((z - line) / 0.62) ** 2) * on                            # where the lids meet
    d = d + 0.75 * np.exp(-((z - line - 1.3) / 0.8) ** 2) * on
    d = d + 0.45 * np.exp(-((z - line + 1.5) / 0.9) ** 2) * on
    fold = 11.4 - 4.2 * t * t
    d = d - 0.85 * np.exp(-((z - fold) / 0.75) ** 2) * sm(1.15, 0.8, np.abs(t))      # crease over the lid
    d = d - 0.9 * np.exp(-((z - (-2.4 + 2.0 * t * t)) / 1.8) ** 2) * sm(1.0, 0.5, np.abs(t))
    # Nose.
    hz = np.interp(z, (-14.2, -12.6, -11.0, -8.0, -4, 2, 8, 12, 17, 24), (0, 4.0, 11.2, 12.6, 10.6, 7.8, 5.2, 4.2, 2.0, 0))
    wide = np.interp(z, (-13, -8, -3, 4, 10, 17), (4.6, 4.7, 3.7, 3.0, 3.3, 5.5))
    d = d + hz * np.exp(-np.abs(y / wide) ** 2.4)
    d = d + 4.9 * bump(s, z, 5.4, -9.4, 2.5, 3.0, 2.6)                              # wings of the nose
    d = d - 1.0 * np.exp(-((np.hypot(s - 4.4, (z + 9.0) * 0.9) - 4.1) / 0.6) ** 2) * (s > 5) * (z > -11)
    d = d - 3.2 * bump(s, z, 2.9, -12.6, 1.5, 1.1)                                  # nostrils
    # Mouth, with the corners a little up.
    m = np.clip(s / 11.5, 0, 1.2)
    seam = -20.6 + 1.1 * m ** 3 - 0.55 * np.exp(-(s / 2.0) ** 2)
    inside = np.sqrt(np.clip(1 - m ** 2.3, 0, 1))
    top = seam + inside * (3.4 + 0.75 * np.exp(-((s - 2.7) / 1.8) ** 2) - 0.8 * np.exp(-(s / 1.3) ** 2))
    low = seam - inside * 4.3
    d = d + 2.4 * bump(y, z, 0, -20, 14, 8)
    up = np.clip((z - seam) / np.maximum(top - seam, 0.05), 0, 1) * (z > seam) * (z < top)
    dn = np.clip((seam - z) / np.maximum(seam - low, 0.05), 0, 1) * (z <= seam) * (z > low)
    d = d + 2.5 * np.sqrt(np.clip(np.sin(up * pi), 0, 1)) * inside * (up > 0) + 3.0 * np.sqrt(np.clip(np.sin(dn * pi), 0, 1)) * inside * (dn > 0)
    d = d - 1.5 * np.exp(-((z - seam) / 0.55) ** 2) * sm(1.12, 0.95, m)
    d = d - 1.3 * bump(s, z, 12.6, -19.4, 1.9, 1.9)                                 # corners
    d = d - 1.0 * bump(y, z, 0, -15.4, 1.3, 2.4) + 0.5 * bump(s, z, 2.1, -15.4, 0.8, 2.4)
    d = d - 1.6 * bump(y, z, 0, -27.0, 7, 1.9)
    d = d + 5.2 * bump(y, z, 0, -35.5, 9.0, 7.0)                                    # chin
    d = d + 3.4 * bump(s, z, 20.5, -5.5, 8.5, 9.5) - 1.6 * bump(s, z, 19, -20, 7, 8) # cheeks
    return d


def face_out(y, z):
    q = np.clip((y / (FACE_W + 0.4)) ** 2 + (z / (FACE_H + 0.4)) ** 2, 0, 1)
    return 27.0 * (1 - q) ** 0.5 * 0.92 + 2.0


@piece("Dream_Face", "Shell", 1500, 1024, cage=2.6)
def face(p):
    """The mask. Pivot in the middle of the ring it hangs in; it looks along +X. Turned round, it is a bowl of night with small stars."""
    k, H = p.k, p.hurt
    p.grow = 1.12

    def spot(u, v):
        a, b = disc(u, v)
        z = FACE_H * b
        jaw = 1 - 0.30 * np.clip(-b - 0.15, 0, 1) ** 1.5
        return FACE_W * a * jaw, z, a, b, jaw

    def front(u, v):
        y, z, a, b, jaw = spot(u, v)
        fade = sm(1.0, 0.86, np.hypot(a, b))
        return V3(face_out(y / jaw, z) + features(y, z) * fade - 8.0, y, z)
    chip = lambda y, z: np.hypot(y - 25, (z - 31) * 0.9) - 11.5 - 3.0 * pn(V3(y, z, 0), 5.0, 3)
    cracks = [[(17, 23), (13, 15), (14.5, 7), (10, -1), (12, -9), (9, -17), (12, -27), (8, -36), (11, -46)], [(14.5, 7), (22, 2), (26, -7), (33, -12)], [(10, -1), (3, 4), (-3, 13), (-9, 17), (-14, 27), (-12, 40)],
              [(-3, 13), (-1, 24), (4, 35)], [(12, -9), (19, -15), (24, -25)]]

    def split(y, z, wide=0.55):
        d = np.full(np.shape(y), 99.0)
        for path in cracks:
            pts = [(a + 0.0, b) for a, b in path]
            d = np.minimum(d, hc.d_path(y + 1.0 * pn(V3(y, z, 0), 4.0, 5), z + 1.0 * pn(V3(y, z, 5), 4.0, 6), pts))
        return d

    def lift(u, v, P):
        out = 0.05 * pn(P, 4, 2)
        if H:
            d = split(P[..., 1], P[..., 2])
            out = out - 1.6 * np.exp(-(d / 0.55) ** 2) + 0.35 * np.exp(-((d - 1.2) / 0.7) ** 2) + 0.8 * pn(V3(P[..., 1], P[..., 2], 0), 16, 9) * sm(6, 0, d)
        return out
    nu, nv = 250, 330
    cut = (lambda u, v: chip(*spot(u, v)[:2]) / 10) if H else None

    def look(u, v, P):
        y, z = P[..., 1], P[..., 2]
        s = np.abs(y)
        t = (s - 15) / 9.6
        dark = 0.30 * np.exp(-((z - (5.2 + lid_line(t))) / 0.7) ** 2) * sm(1.06, 0.92, np.abs(t))
        m = np.clip(s / 11.5, 0, 1.2)
        dark = dark + 0.35 * np.exp(-((z - (-20.6 + 1.1 * m ** 3)) / 0.6) ** 2) * sm(1.1, 0.9, m)
        dark = dark + 0.10 * bump(s, z, 14.5, 6, 11, 7) + 0.07 * bump(y, z, 0, -21, 10, 4)
        if H:
            dark = dark + 0.75 * np.exp(-(split(y, z) / 0.5) ** 2)
        return 1.0 - dark
    p.skin(front, nu, nv, 0.6, "Shell", lift=lift, cut=cut, back=False, shade=look, wear=-1.62, part=0.0, lo=(44, 60))

    # The hollow side.
    def back(u, v):
        y, z, a, b, jaw = spot(1 - u, v)
        q = np.clip(np.hypot(a, b), 0, 1)
        return V3((face_out(y / jaw, z) + 0.45 * features(y, z) * sm(1, 0.8, q)) * 0.94 - 11.4 + 1.6 * q ** 6, y * 0.985, z * 0.985)
    p.skin(back, 110, 140, 0.4, NIGHT, cut=(lambda u, v: cut(1 - u, v)) if H else None, back=False, shade=0.95, lo=(12, 16), wear=0.3, part=0.0)
    # A brass rim that holds both, with the two pins it turns on.
    t = np.linspace(0, TAU, 121)
    b = sin(t)
    y, z = FACE_W * cos(t) * (1 - 0.30 * np.clip(-b - 0.15, 0, 1) ** 1.5), FACE_H * b
    rim = V3(-7.0 + 0 * t, y * 1.012, z * 1.012)
    if H:                                                      # broken open at the chip
        keep = ~((y > 16) & (z > 22))
        i = int(np.nonzero(~keep)[0].max())
        order = np.roll(np.arange(120), -i - 1)
        rim = rim[order[keep[order]]]
    if p.hi:
        kc.Kit.sweep(k, [Vector(q) for q in rim], 1.9, 12, mat="Brass", wear=0.4)
        for i in range(0, len(rim), 5):
            k.ball(1.5, tuple(rim[i] + np.array([1.9, 0, 0])), 8, 6, mat="Brass")
    else:
        kc.Kit.sweep(k, [Vector(q) for q in rim[::6]], 1.9, 5, mat="Brass")
    for s in (-1, 1):
        k.lathe([(4.4, 0), (4.6, 1.6), (3.0, 3.0), (2.1, 3.6), (2.1, 9.5), (3.2, 10.4), (2.6, 12.4), (0, 13)], 22, M=T(-7, 0, s * 49.5) @ (I if s > 0 else RX(180)), mat="Brass")
    # Lashes: fine dark strokes lying on the cheek.
    if p.hi:
        for s in (-1, 1):
            for i in range(17):
                d = -0.86 + 1.78 * i / 16
                yy, zz = s * (15 + 9.6 * d), 5.2 + float(lid_line(np.array(d)))
                pts = []
                for f, (dy, dz) in enumerate(((0, 0.1), (0.22, -0.9), (0.62, -1.9), (1.3, -2.5))):
                    a, c = yy + s * dy * (0.3 + 1.4 * d) * 1.6, zz + dz * (0.75 + 0.35 * (d + 1) / 2)
                    base = float(face_out(np.array(a), np.array(c)) + features(np.array(a), np.array(c))) - 8.0
                    pts.append(Vector((base + 0.35 + 0.22 * f, a, c)))
                k.tongue(pts, (0.34, 0.26, 0.05), 0.7, "Slate", sh=0.22)
    # Small stars inside, joined by threads of brass: a sign of the sky that nobody knows.
    rnd = random.Random(5)
    stars = [(-14, 24), (-3, 30), (9, 21), (2, 9), (-12, 4), (-17, -10), (-4, -16), (10, -9), (16, 4), (6, -28), (-8, -33)]
    links = [(0, 1), (1, 2), (2, 3), (3, 4), (4, 0), (4, 5), (5, 6), (6, 7), (7, 8), (8, 2), (6, 9), (9, 10)]
    inside = lambda y, z: float((face_out(np.array(y), np.array(z)) + 0.45 * features(np.array(y), np.array(z))) * 0.94 - 11.4) - 1.6
    for y, z in stars:
        if H and y > 8 and z > 18:
            continue
        r = rnd.uniform(1.5, 2.6)
        k.ball((r, r * 1.2, r * 1.2), (inside(y, z), y, z), 10, 8, mat="Glow", sh=1.0)
        if p.hi:
            for a in range(4):
                k.tongue([Vector((inside(y, z), y, z)), Vector((inside(y, z) - 0.3, y + 2.6 * r * 0.6 * math.cos(a * pi / 2), z + 2.6 * r * 0.6 * math.sin(a * pi / 2))),
                          Vector((inside(y, z) - 0.2, y + 2.6 * r * math.cos(a * pi / 2), z + 2.6 * r * math.sin(a * pi / 2)))], (0.5, 0.35, 0.05), 0.6, "Glow", sh=0.9)
    if p.hi:
        for a, b in links:
            if H and 2 in (a, b):
                continue
            q = [Vector((inside(lerp(stars[a][0], stars[b][0], f / 8), lerp(stars[a][1], stars[b][1], f / 8)), lerp(stars[a][0], stars[b][0], f / 8), lerp(stars[a][1], stars[b][1], f / 8))) for f in range(9)]
            k.sweep(q, 0.3, 6, mat="Brass")
    if H:                                                      # light that comes out of the cracks, and one eye that has opened by a hair
        for path in cracks:
            pts = [Vector((float(face_out(np.array(a), np.array(b)) + features(np.array(a), np.array(b))) - 9.0, a, b)) for a, b in np.array([tuple(q)[:2] for q in curve([Vector((*c, 0)) for c in path], 26)])]
            k.sweep(pts, 0.55, 5, mat="Glow", sh=1.0)
        d = np.linspace(-0.82, 0.82, 14)
        k.tongue([Vector((float(face_out(np.array(-15 - 9.6 * a), np.array(4.8 + lid_line(a))) + features(np.array(-15 - 9.6 * a), np.array(4.8 + lid_line(a)))) - 7.9, -15 - 9.6 * a, 4.7 + float(lid_line(a)))) for a in d],
                 (0.2, 0.9, 1.0, 0.8, 0.1), 0.8, "Glow", sh=1.0)


I = Matrix.Identity(4)


# ---------------------------------------------------------------- Hood: one endless strip of cloth wound round the face

def whole_hood(p, pillow, M):
    """The light version in one closed skin that follows the steps of the strip. Thinned strips lying on each other tore into dark slivers."""
    def fn(u, v):
        a, w = TAU * np.asarray(u, float), -0.04 + 1.0 * np.asarray(v, float)
        a, w = np.broadcast_arrays(a, w)
        best = np.full(a.shape, -2.5)
        for k in range(-1, 7):
            t = ((a - 1.9) / TAU + k) / 5.2
            on = (t >= 0) & (t <= 1)
            q = np.clip(t, 0, 1)
            mid = 0.05 + 0.88 * q ** 0.92 + (0.052 * np.sin(1.9 + TAU * 5.2 * q + 13.0 * q) + 0.022 * np.sin(2 * (1.9 + TAU * 5.2 * q) - 21 * q)) * sm(0.0, 0.16, q)
            wv = 0.27 * (0.92 + 0.30 * np.sin(q * 37) + 0.14 * np.sin(q * 91 + 1))
            x = (w - mid) / wv + 0.38
            high = 1.4 + 7.0 * np.exp(-((x - 0.10) / 0.17) ** 2) + 2.6 * np.exp(-((x - 0.36) / 0.11) ** 2) - 3.2 * sm(0.72, 1.0, x)
            best = np.where(on & (x > -0.05) & (x < 1.02), np.maximum(best, high), best)
        e = 2e-3
        c = pillow(a, w)
        n = np.cross(pillow(a + e, w) - pillow(a - e, w), pillow(a, w + e) - pillow(a, w - e))
        n /= np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-9)
        n = n * np.sign((n * (c - np.array([-30, 0, 0]))).sum(-1, keepdims=True))
        return c + n * (best * 0.9)[..., None]
    test = fn(np.array([0.5, 0.501, 0.5]), np.array([0.5, 0.5, 0.51]))
    out = float(np.cross(test[1] - test[0], test[2] - test[0]) @ (test[0] - np.array([-30, 0, 0])))
    p.skin(fn if out > 0 else (lambda u, v: fn(1 - np.asarray(u), v)), 72, 38, 1.0, "Linen", wrap=True, back=False, M=M, lo=(66, 34), shade=0.93)


@piece("Dream_Hood", "Linen", 1900, 1024, cage=9.0, mend=0.50)
def hood(p):
    """Pivot where the neck begins. The middle of the face is 44 over it and 34 in front, looking up by 30 degrees."""
    k, H = p.k, p.hurt
    M = T(34, 0, 44) @ RY(-30)                                 # the ring's own space: X out of the face, Z up in it

    def base(a, w):
        """The pillow: a round the face, w from the inner rim (0) over the front edge and back to the neck (1)."""
        t = np.clip(w, -0.1, 1.05)
        r = np.interp(t, (-0.1, 0, 0.12, 0.30, 0.48, 0.66, 0.84, 1.0, 1.05), (57, 60, 65, 75, 84, 87, 78, 58, 50))
        x = np.interp(t, (-0.1, 0, 0.12, 0.30, 0.48, 0.66, 0.84, 1.0, 1.05), (-22, -12, 1, 4, -8, -29, -52, -70, -73))
        droop = 0.5 - 0.5 * sin(a)                             # 1 below
        r = r * (1.0 - 0.09 * cos(a) ** 2) + 7 * sm(0.35, 0.8, t) * droop - 7 * droop * sm(0.05, 0.4, t)
        x = x - 9 * droop * sm(0.1, 0.6, t)
        return V3(x, r * cos(a), r * sin(a) * 1.04)
    # Smooth the outline: the tables above have corners.
    W = np.linspace(-0.1, 1.05, 160)
    A = np.linspace(0, TAU, 181)[:-1]
    G = base(*np.meshgrid(A, W, indexing="ij"))
    g = np.exp(-np.linspace(-2, 2, 25) ** 2)
    g /= g.sum()
    pad = np.concatenate([np.repeat(G[:, :1], 12, 1), G, np.repeat(G[:, -1:], 12, 1)], 1)
    G = sum(g[i] * pad[:, i:i + 160] for i in range(25))
    F = sampled(G, True)
    pillow = lambda a, w: F((np.asarray(a) / TAU) % 1.0, (np.clip(w, -0.1, 1.05) + 0.1) / 1.15)
    if p.hi:
        p.skin(lambda u, v: pillow(TAU * u, v * 1.0), 90, 60, 1.0, "Linen", wrap=True, back=False, M=M, shade=0.45, lo=(14, 4), lift=lambda u, v, P: 0 * u - 2.5)
    else:
        whole_hood(p, pillow, M)
    # The strip: turns times round, slowly outwards. Drawn turn by turn so that each lies on the last one.
    turns = 5.2
    pieces = 12
    for i in range(pieces if p.hi else 0):
        t0, t1 = i / pieces, min(1.0, (i + 1.12) / pieces)
        if H and i in (4, 9):
            t1 = t0 + 0.62 * (t1 - t0)
        wide = 0.27

        def strip_(u, v, t0=t0, t1=t1):
            t = t0 + (t1 - t0) * u
            a = 1.9 + TAU * turns * t
            mid = 0.05 + 0.88 * t ** 0.92 + (0.052 * np.sin(a + 13.0 * t) + 0.022 * np.sin(2 * a - 21 * t)) * sm(0.0, 0.16, t)
            wv = wide * (0.92 + 0.30 * np.sin(t * 37) + 0.14 * np.sin(t * 91 + 1))
            w = mid + (v - 0.38) * wv
            e = 2e-3
            q = pillow(a, w)
            n = np.cross(pillow(a + e, w) - pillow(a - e, w), pillow(a, w + e) - pillow(a, w - e))
            n /= np.maximum(np.linalg.norm(n, axis=-1, keepdims=True), 1e-9)
            n = n * np.sign((n * (q - np.array([-30, 0, 0]))).sum(-1, keepdims=True))
            # The inner edge of each turn lies high on the turn before it and rolls over; the outer edge dives under the next.
            high = 1.4 + 7.0 * np.exp(-((v - 0.10) / 0.17) ** 2) + 2.6 * np.exp(-((v - 0.36) / 0.11) ** 2) - 3.2 * sm(0.72, 1.0, v)
            pull = 2.5 * np.sin(v * 21 + 3.0 * pn(V3(t * 60, v * 1.5, i * 3.0), 1.0, 4) + t * 40) * sm(0.16, 0.3, v) * (0.5 + 0.8 * np.clip(pn(V3(t * 26, 2, 0), 1.0, 8) + 0.4, 0, 1))
            sag = 1.8 * pn(V3(t * 34, v * 2, 1), 1.0, 11)
            if H:
                high = high + 5.0 * np.clip(pn(V3(t * 40, v, 5), 1.0, 3), 0, 1)
            return q + n * (high + pull + sag)[..., None]
        test = strip_(np.array([0.5, 0.501, 0.5]), np.array([0.5, 0.5, 0.51]))
        nn = np.cross(test[1] - test[0], test[2] - test[0])
        out = float(nn @ (test[0] - np.array([-30, 0, 0])))
        fn = strip_ if out > 0 else (lambda u, v, f=strip_: f(1 - u, v))
        cut = None
        if H:
            cut = holes(i * 3 + 1, 0.10, ((0.5, 0.25, 0.16),) if i % 3 == 1 else ())
        p.skin(fn, 160, 24, 0.9, "Linen", rim=0.5, wide=1.8, M=M, lo=(26, 5), lift=lambda u, v, P: 0.30 * pn(P, 6.5, 3) + 0.12 * pn(P, 2.8, 4), cut=cut, inner=None, back=True, wear=0.6,
               shade=lambda u, v, P: 0.86 + 0.14 * np.exp(-((v - 0.1) / 0.2) ** 2))
    # Behind, the strip is gathered into a knot, so that the hood is closed from every side.
    def gather(u, v):
        a = TAU * u
        rr = 62 * (1 - v) ** 0.8 + 7 * v
        fold = 3.6 * sin(a * 13 + 4 * v + 0.8 * sin(a * 3)) * sin(np.clip(v * 1.15, 0, 1) * pi) + 1.4 * sin(a * 29 + 7 * v) * (1 - v)
        x = -64 - 24 * v ** 0.75 - 9 * np.exp(-((v - 0.93) / 0.07) ** 2)
        return V3(x - fold * 0.8, (rr + 0.4 * fold) * cos(a), (rr + 0.4 * fold) * sin(a))
    p.skin(lambda u, v: gather(1 - u, v), 170, 30, 1.0, "Linen", wrap=True, back=True, M=M, lo=(18, 3), lift=lambda u, v, P: 0.35 * pn(P, 6, 3), wear=0.6, shade=lambda u, v, P: 0.95 - 0.12 * v)
    k.ball((26, 27, 25), tuple(M @ Vector((-94, 0, 0))), 40, 26, mat="Linen", bump=(lambda d: 1 + 0.07 * math.sin(11 * d.y + 6 * d.z + 3 * d.x)) if p.hi else None)
    # Inside of the hood, behind the face: the night, with its lamps.
    def bowl(u, v):
        a, r = TAU * u, v
        return V3(-18 - 34 * (1 - r * r) ** 0.6 * 1.0, 60 * r * cos(a), 61 * r * sin(a))
    p.skin(bowl, 90, 24, 1.0, NIGHT, wrap=True, back=False, M=M, lo=(12, 2), shade=1.0, wear=0.2)
    rnd = random.Random(11)
    for i in range(26 if p.hi else 7):
        a, r = rnd.uniform(0, TAU), rnd.uniform(0.35, 0.93)
        q = bowl(np.array(a / TAU), np.array(r))
        s = rnd.uniform(0.9, 2.0)
        k.ball(s, tuple(M @ Vector(q + [1.0, 0, 0])), 8, 6, mat="Glow", sh=1.0)
    # The ring that carries the face: part of an old instrument, with degrees on it.
    R = 65.0
    ring = M @ RY(90)
    k.lathe([(R - 1.6, -2.6), (R + 1.6, -2.6), (R + 2.2, 0), (R + 1.6, 2.6), (R - 1.6, 2.6), (R - 2.2, 0)], 48 if p.hi else 22, closed=True, M=ring, mat="Brass")
    if p.hi:
        k.ticks(R, 90, (2.4, 0.5, 0.7), 2.7, M=ring, long_every=5, mat="Slate", sh=0.35)
        for i in range(12):
            q = polar(R, 30 * i + 15, 2.6)
            k.ball(2.4, tuple(ring @ Vector(q)), 10, 8, mat="Brass")
    for s in (-1, 1):
        k.lathe([(5.0, -3.5), (5.6, -1), (5.0, 2.5), (3.2, 4.5), (0, 5)], 24, M=M @ T(0, 0, s * (R + 0.5)) @ (I if s > 0 else RX(180)), mat="Brass")
    # The end of the strip comes loose behind and flows down and back, like the point of a nightcap, with a small bell.
    def tail(u, v):
        t = v
        c = np.stack([np.interp(t, (0, .2, .4, .6, .8, 1), x) for x in ((-34, -62, -88, -104, -112, -106), (-6, -14, -8, 8, 20, 22), (74, 78, 60, 30, -6, -40))], -1)
        w = np.interp(t, (0, .25, .6, 1), (26, 22, 15, 5))
        a = (u - 0.5) * 2
        roll = 5.5 * sin(a * 6.0 + 2.5 * t) * np.interp(t, (0, 1), (1, 0.6))
        return V3(c[..., 0] + roll * 0.7 - 6 * a * a, c[..., 1] + a * w, c[..., 2] + roll)
    g2 = tail(*np.meshgrid(np.linspace(0, 1, 40), np.linspace(0, 1, 60), indexing="ij"))
    for _ in range(5):
        g2[:, 1:-1] = (g2[:, :-2] + 2 * g2[:, 1:-1] + g2[:, 2:]) / 4
    drape(p, g2, up=1, cut=holes(5, 0.12, ((0.5, 0.6, 0.12),), low=(1, 0.05)) if H else None, seed=5)
    if not H:
        k.lathe([(0, 0), (2.4, -0.4), (4.4, -2.4), (5.2, -6), (6.8, -9), (6.6, -10), (0, -7)], 24, (-106, 22, -38), mat="Brass")
        k.ball(3.4, (-106, 22, -48.5), 12, 8, mat="Brass")


@piece("Dream_Heart", "Linen", 460, 512)
def heart(p):
    """What he dreams with: a bud of cloth round a light. It sits in the hollow of the mask, so it shows only when the face has turned."""
    k, H = p.k, p.hurt
    k.lathe([(0, -13), (6, -12), (10.5, -6), (11.5, 1), (9, 8), (4.5, 13), (0, 15)], 32, mat="Amber", sh=lambda q: 0.9 + 0.1 * wob(q, 7))
    layers = [(6, 15.0, 0.62, 0), (7, 19.0, 0.88, 24), (8, 23.0, 1.15, 10)]
    for li, (n, r, open_, spin) in enumerate(layers):
        for i in range(n):
            if H and (i + li) % 4 == 1:
                continue
            a0 = math.radians(360 * i / n + spin)

            def petal(u, v, a0=a0, r=r, open_=open_, li=li, n=n):
                s = (u - 0.5) * 2
                w = r * 0.62 * sin(np.clip(v * 0.86 + 0.14, 0, 1) * pi) ** 0.6 * (1.0 - 0.15 * v)
                up = -15 + (30 - 5 * li) * v
                out = r * (0.40 + 0.62 * sin(np.clip(v * 1.3, 0, 1.5))) + 6.0 * open_ * v ** 3 - 0.02 * (s * w) ** 2
                curl = 3.2 * open_ * np.clip(v - 0.7, 0, 1) / 0.3
                x, y = out + curl, s * w
                z = up - 1.6 * s * s * v * 3
                return V3(x * math.cos(a0) - y * math.sin(a0), x * math.sin(a0) + y * math.cos(a0), z)
            p.skin(petal, 26, 34, 0.7, "Linen", rim=0.5, wide=1.4, lo=(3, 3), wear=0.6, shade=lambda u, v, P: 0.72 + 0.28 * v,
                   lift=lambda u, v, P, i=i: 0.55 * sin((u - 0.5) * 26 * (1 - 0.5 * v)) * (1 - v) + 0.4 * pn(P, 6, i), cut=holes(i + li * 9, 0.2) if H else None)
    k.lathe([(0, -21), (3.4, -20.4), (4.6, -17), (7.4, -14.6), (9.6, -12.5), (6, -12)], 26, mat="Brass")
    for i in range(6):
        k.tongue([Vector(polar(4, 60 * i, -17)), Vector(polar(12, 60 * i, -13)), Vector(polar(17, 60 * i, -4)), Vector(polar(16, 60 * i, 4))], (1.0, 1.2, 0.8, 0.2), 0.6, "Brass", up=(0, 0, 1))


# ---------------------------------------------------------------- Body

def shoulders(grow=0.0):
    """What lies under the shawl: a ball for the breast, two for the shoulders and a neck. Points and faces."""
    q = Part("Form", "Linen", False)
    q.k = kc.Kit("Form", "Linen")
    g = 2 * grow
    q.k.ball((84 + g, 128 + g, 96 + g), (-4, 0, 44), 26, 14)
    for s in (-1, 1):
        q.k.ball((56 + g, 58 + g, 54 + g), (0, s * 66, 72), 18, 12)
    q.k.ball((66 + g, 70 + g, 80 + g), (-6, 0, 100), 20, 12)
    q._take_kit()
    return np.concatenate(q.V), hc.triangles(q.F)


def shawl_cloth():
    cols, rows = 176, 46
    a = np.arange(cols) / cols * TAU

    def fall():
        v = np.linspace(0, 1, rows)
        aa, vv = np.meshgrid(a, v, indexing="ij")
        r0 = 40.0
        long = 118 + 34 * np.abs(sin(aa)) + 26 * np.clip(-cos(aa), 0, 1) - 10 * np.clip(cos(aa), 0, 1)
        r = r0 + (long - 0) * vv
        ripple = 3.0 * sin(aa * 23) * vv + 2.0 * sin(aa * 37 + 1) * vv
        P = V3(-4 + r * cos(aa) * 0.92, r * sin(aa), 122 - 10 * vv + ripple)
        pin = np.where(vv < 0.03, 1.0, 0.0)
        return cloth(P.reshape(-1, 3), grid_quads(cols, rows, True), pin.reshape(-1), 62, [shoulders()], stiff=7, bend=0.25, thick=0.016, self_hit=False, mass=0.3, drag=1.2, gravity=0.8)
    return kept("shawl", fall, (cols, rows, 3, shoulders()[0].sum().round(2))).reshape(cols, rows, 3)


@piece("Dream_Body", "Linen", 1400, 1024, cage=8.0)
def body(p):
    k, H = p.k, p.hurt
    G = shawl_cloth()
    drape(p, G, True, t=1.0, up=1, cut=holes(2, 0.09, ((0.10, 0.62, 0.15), (0.70, 0.55, 0.12)), low=(1, 0.10)) if H else None, seed=2, flip=True)
    # Under it a body wound in cloth, narrowing to the waist.
    def trunk(u, v):
        a = TAU * u
        z = -34 + 128 * v
        r = np.interp(v, (0, 0.2, 0.45, 0.7, 1), (33, 31, 37, 46, 34))
        return V3(-3 + r * 0.86 * cos(a), r * 1.12 * sin(a), z)

    def wound(u, v, P):
        q = v * 9 + u * 1.0
        f = q % 1.0
        return 3.0 * (1 - f) ** 0.8 * sm(0, 0.06, f) + 0.7 * sin(f * 16 + 3 * pn(P, 16, 2)) * f + 0.8 * pn(P, 12, 6)
    p.skin(trunk, 190, 170, 1.0, "Linen", lift=wound, wrap=True, back=False, lo=(26, 18), shade=0.92, cut=holes(8, 0.16, ((0.03, 0.42, 0.20),)) if H else None)
    def roll(u, v):                                            # a roll of cloth round the neck closes it on top
        a = TAU * u
        rr = np.interp(v, (0, 0.18, 0.36, 0.55, 0.75, 1), (45, 50, 47, 36, 20, 0.5))
        z = np.interp(v, (0, 0.18, 0.36, 0.55, 0.75, 1), (106, 114, 123, 128, 130, 130))
        return V3(-10 + rr * 0.92 * cos(a), rr * sin(a), z)
    p.skin(roll, 170, 46, 1.0, "Linen", wrap=True, back=False, lo=(16, 3), wear=0.6, shade=0.95,
           lift=lambda u, v, P: (2.4 * sin(TAU * u * 9 + 9 * v + 1.2 * sin(TAU * u * 2)) + 1.0 * sin(TAU * u * 23 - 6 * v)) * sm(0, 0.2, v) * sm(0.9, 0.5, v) + 0.4 * pn(P, 7, 2))
    if H:                                                      # there is nothing under it but night and a few lights
        p.skin(lambda u, v: trunk(u, v) * [0.9, 0.9, 1.0], 60, 24, 1.0, NIGHT, wrap=True, back=False, lo=(14, 4))
    # Rope with three seals instead of a brooch: what ties the shawl over the breast.
    k.rope([(38, -30, 100), (47, -16, 86), (51, 0, 79), (47, 16, 86), (38, 30, 100)], 1.9, "Linen", sh=0.85)
    for s in (-1, 0, 1):
        m = T(50 - 4 * abs(s), s * 15.5, 79 + 6.5 * abs(s)) @ RZ(18 * s) @ RY(70)
        r = 6.4 if s == 0 else 4.6
        k.lathe([(r * 0.9, -0.8), (r, 0.4), (r * 0.86, 1.6), (r * 0.66, 1.2), (0, 1.4)], 28, M=m, mat="Brass")
        if p.hi:
            k.crescent(m @ T(0, 0, 1.8), r * 0.5, r * 0.32, 1.0, "Brass", 60)


def skirt_cloth():
    cols, rows = 208, 66
    a = np.arange(cols) / cols * TAU

    def fall():
        v = np.linspace(0, 1, rows)
        aa, vv = np.meshgrid(a, v, indexing="ij")
        pleat = 1 + (0.13 * sin(aa * 14 + 0.6 * sin(aa * 3)) + 0.05 * sin(aa * 29)) * (0.5 + 0.5 * vv)
        r = (30 + 122 * vv ** 0.92) * pleat
        P = V3(r * 0.92 * cos(aa), r * sin(aa), -178 * vv ** 1.05)
        pin = np.where(vv < 0.02, 1.0, 0.0)
        # A cone inside keeps it from closing; it is narrower than the cloth.
        q = Part("Form", "Linen", False)
        q.k = kc.Kit("Form", "Linen")
        q.k.lathe([(20, 14), (30, 0), (34, -30), (46, -90), (60, -150), (74, -240)], 32)
        q._take_kit()
        return cloth(P.reshape(-1, 3), grid_quads(cols, rows, True), pin.reshape(-1), 56, [(np.concatenate(q.V), hc.triangles(q.F))], stiff=6, bend=0.18, thick=0.014, mass=0.28, drag=1.0, gravity=0.55,
                     wind=(-1.4, 0.7, 0.8))
    return kept("skirt", fall, (cols, rows, 4)).reshape(cols, rows, 3)


@piece("Dream_Skirt", "Linen", 1500, 1024, cage=5.0)
def skirt(p):
    """Pivot at the waist. Hangs 215 down and ends in rags."""
    H = p.hurt
    G = skirt_cloth()
    z0 = G[..., 2].min()
    G = G * [1, 1, min(1.18, 205 / max(1, -z0))]
    low = np.clip(-G[..., 2] / 200, 0, 1.1)                    # wider than it fell: it floats, and is seen from above
    a = np.arctan2(G[..., 1], G[..., 0])
    G[..., :2] *= (1 + (0.52 + 0.16 * np.sin(3 * a + 1.0) + 0.10 * np.sin(5 * a)) * low ** 1.25)[..., None]
    G[..., 2] += 16 * low ** 2 * np.sin(4 * a + 0.6)
    drape(p, G, True, t=1.0, up=1, cut=holes(3, 0.16 if H else -0.35, ((0.05, 0.55, 0.16), (0.42, 0.6, 0.13), (0.8, 0.45, 0.12)) if H else (), low=(1, 0.30 if H else 0.10)), seed=3, flip=True,
          shade=lambda u, v, P: 0.80 + 0.20 * sm(0, 0.35, v))
    a = np.linspace(0, TAU, 80)
    p.k.rope([Vector((34 * math.cos(t) - 1, 38 * math.sin(t), -3 + 2.0 * math.sin(3 * t))) for t in a], 2.6, "Linen", sh=0.9)
    p.k.rope([Vector((35 * math.cos(t) - 1, 39 * math.sin(t), -9 + 2.0 * math.sin(3 * t + 1))) for t in a], 2.4, "Linen", sh=0.82)


def trail(p, seed, long, wide, night):
    """A long strip that flows away from the waist, towards +X. The pivot is 20 outside of the place where it is tied on."""
    H = p.hurt
    cols, rows = 34, 100
    u, v = np.meshgrid(np.linspace(0, 1, cols), np.linspace(0, 1, rows), indexing="ij")
    rnd = random.Random(seed)
    f = [rnd.uniform(0, 6) for _ in range(6)]
    c = V3(-20 + 128 * v ** 1.25 - 16 * v ** 4 + 9 * sin(v * 5 + f[0]) * v, 11 * sin(v * 4.2 + f[1]) * v, -long * v * (1 - 0.16 * v ** 2))
    turn = 0.9 * sin(v * 3.1 + f[2]) + 1.1 * v
    w = wide * np.interp(v, (0, 0.12, 0.45, 0.8, 1), (0.34, 0.62, 1.0, 0.74, 0.28))
    s = (u - 0.5) * 2
    gather = np.interp(v, (0, 0.3, 1), (1.0, 0.55, 0.35))
    fold = 7.0 * gather * sin(s * 7.5 + 1.3 * sin(v * 6 + f[3])) + 2.0 * sin(s * 15 + v * 9 + f[4]) * gather
    side = V3(sin(turn) * 0 - sin(turn), cos(turn), 0 * v)
    norm = V3(cos(turn), sin(turn), 0 * v)
    P = c + side * (s * w)[..., None] + norm * (fold + 5.5 * s * s * v)[..., None]
    P[..., 2] += 4 * sin(s * 2 + v * 8 + f[5]) * v
    low = (1, 0.20 if H else 0.07)
    drape(p, P, False, t=0.8, up=1, cut=holes(seed, 0.2 if H else -0.35, ((0.45, 0.45, 0.10), (0.6, 0.72, 0.09)) if H else (), low=low), seed=seed, inner=NIGHT if night else None, flip=True, fine=0.3)
    p.k.rope([Vector((-20 + 4.5 * math.cos(t), 11 * math.sin(t), -4)) for t in np.linspace(0, TAU, 30)], 1.5, "Linen", sh=0.85)


@piece("Dream_TrailA", "Linen", 330, 512, cage=4.0)
def trail_a(p):
    trail(p, 4, 196, 24, True)


@piece("Dream_TrailB", "Linen", 300, 512, cage=4.0)
def trail_b(p):
    trail(p, 9, 168, 17, False)


# ---------------------------------------------------------------- Arms

@piece("Dream_Sleeve", "Linen", 440, 512, cage=7.0)
def sleeve(p):
    """Drawn for his right side (Blender's -Y is outwards)."""
    H = p.hurt

    def fn(u, v):                                              # v from the elbow up
        a, t = TAU * u, 1 - v
        r = np.interp(t, (0, 0.18, 0.5, 0.85, 1), (23, 27, 24, 21, 23))
        return V3(r * cos(a), r * sin(a) - 2 * sin(t * pi), 12 - 98 * t)

    def lift(u, v, P):
        t, a = 1 - v, TAU * u
        ph = t * 8.5 + 1.1 * sin(a + 1.0) + 0.7 * pn(V3(cos(a) * 2, sin(a) * 2, t * 3), 1.0, 3)
        f = ph % 1.0
        return (4.6 * (1 - f) ** 1.3 * sm(0, 0.10, f)) * (0.55 + 0.45 * sin(a * 2 + 5 * t)) * sm(0, 0.12, t) + 1.0 * sin(a * 9 + 6 * t) * (1 - t) + 0.8 * pn(P, 9, 2)
    p.skin(fn, 140, 110, 1.0, "Linen", rim=0.4, lift=lift, wrap=True, inner=NIGHT, lo=(20, 14), wear=0.6, cut=holes(4, 0.17, ((0.8, 0.5, 0.17),)) if H else None)


def cuff_cloth():
    """The wide sleeve of a forearm that is held forward: it hangs from the arm. Turned back afterwards, so that the arm points down."""
    cols, rows = 120, 52
    a = np.arange(cols) / cols * TAU
    turn = np.array(RY(-58).to_3x3())                          # the arm as it is held: raised forward by 58 degrees

    def fall():
        v = np.linspace(0, 1, rows)
        aa, vv = np.meshgrid(a, v, indexing="ij")
        r = np.interp(vv, (0, 0.25, 0.6, 1), (17, 23, 38, 50)) * (1 + 0.05 * sin(aa * 11) * vv)
        P = V3(r * cos(aa) - 13 * vv ** 1.5, r * sin(aa), -92 * vv)
        P = P.reshape(-1, 3) @ turn.T
        q = Part("Form", "Linen", False)
        q.k = kc.Kit("Form", "Linen")
        q.k.lathe([(11, 22), (13, 0), (12, -40), (10, -84), (9, -120)], 16)
        q._take_kit()
        form = np.concatenate(q.V) @ turn.T, hc.triangles(q.F)
        pin = np.where(vv < 0.05, 1.0, 0.0)
        return cloth(P, grid_quads(cols, rows, True), pin.reshape(-1), 50, [form], stiff=6, bend=0.2, thick=0.012, mass=0.3, drag=1.0, gravity=0.8) @ turn
    return kept("cuff", fall, (cols, rows, 3)).reshape(cols, rows, 3)


@piece("Dream_Cuff", "Linen", 460, 512, cage=4.0)
def cuff(p):
    H = p.hurt
    G = cuff_cloth()
    drape(p, G, True, t=0.9, up=1, cut=holes(6, 0.14 if H else -0.35, ((0.3, 0.6, 0.15),) if H else (), low=(1, 0.18 if H else 0.05)), seed=6, flip=True)
    # The arm inside, wound in narrow cloth.
    def arm(u, v):
        a = TAU * u
        r = mix(8.2, 13.0, v)
        return V3(r * cos(a), r * sin(a), mix(-86, 4, v))

    def wound(u, v, P):
        f = (v * 12 + u) % 1.0
        return 1.5 * (1 - f) * sm(0, 0.08, f) + 0.4 * pn(P, 6, 3)
    p.skin(arm, 60, 90, 0.8, "Linen", lift=wound, wrap=True, back=False, lo=(10, 5), shade=0.85, cut=holes(12, 0.25) if H else None)
    if H:
        p.skin(lambda u, v: arm(u, v) * [0.86, 0.86, 1], 30, 14, 0.8, NIGHT, wrap=True, back=False, lo=(8, 2))


def a_hand(p, fingers, thumb, palm):
    """fingers: list of (path, radii). One skin of pale shell with nails and the lines of the palm."""
    H = p.hurt
    p.grow = 1.32
    if p.hi:
        def grow(q):
            for path, r in fingers + [thumb]:
                q.tube([tuple(v) for v in curve([Vector(x) for x in path], 46)], r, 20, rough=0.0)
            for size, at in palm:
                q.k.ball(size, at, 30, 20)
        V = p.fused(grow, 0.60, "Shell", 6, rough=0.0, part=0.0, wear=-1.62, shade=0.99)
    else:
        for path, r in fingers + [thumb]:
            p.k.sweep([Vector(x) for x in path], r, 6, mat="Shell")
        for size, at in palm:
            p.k.ball(size, at, 8, 6, mat="Shell")
    if p.hi:                                                   # nails, and a thin ring on one finger
        for path, r in fingers + [thumb]:
            line = curve([Vector(x) for x in path], 46)
            tip, way = line[-3], (line[-1] - line[-4]).normalized()
            side = Vector((0, 1, 0))
            up = side.cross(way).normalized()
            if up.x > 0:
                up = -up
            m = Matrix.Translation(tip + up * (r[-1] * 0.72)) @ Matrix((way, up.cross(way).normalized(), up)).transposed().to_4x4()
            p.k.ball((r[-1] * 1.9, r[-1] * 1.35, r[-1] * 0.55), M=m, seg=16, rows=8, mat="Shell", sh=1.0, wear=1.0)
        line = curve([Vector(x) for x in fingers[2][0]], 46)
        rr = kc.table(fingers[2][1], 12 / 45)
        p.k.torus(rr + 0.25, 0.75, seg=26, sides=8, M=aim(line[13] - line[12], line[12]), mat="Brass")
    p.k.torus(8.6, 1.6, seg=30, sides=8, M=T(0, 0, -2) @ SC(0.86, 1.0, 1.0), mat="Brass")
    if H:
        for path in ([(-6.5, 3, -8), (-8.8, 1, -16), (-8.4, -3, -24), (-7.2, -5, -34)], [(-8.8, 1, -16), (-7.6, 6, -21), (-5.5, 9, -27)]):
            p.k.sweep([Vector(q) for q in path], [0.3, 0.8, 0.6, 0.2], 6, mat="Glow", sh=1.0)


@piece("Dream_Hand", "Shell", 460, 512)
def hand(p):
    """Right hand, open: palm to +X, thumb towards the body (+Y in Blender). With the arm held forward the palm looks up."""
    fingers = []
    for i, (y, l, bend, spread) in enumerate(((7.6, 34, 0.55, 0.13), (2.6, 38, 0.40, 0.03), (-2.6, 36, 0.50, -0.07), (-7.4, 29, 0.72, -0.19))):
        pts, a, q = [(-1.5, y * 0.75, -14), (-1.0, y, -26)], 0.08, np.array([-1.0, y, -26.0])
        for j, part in enumerate((0.44, 0.32, 0.24)):
            for _ in range(2):
                a += bend * (0.20 + 0.16 * j)
                q = q + l * part / 2 * np.array([math.sin(a), spread * math.cos(a), -math.cos(a)])
                pts.append(tuple(q))
        s = (0.98, 1.0, 0.95, 0.82)[i]
        fingers.append((pts, [4.0 * s, 3.9 * s, 3.5 * s, 3.35 * s, 3.0 * s, 2.9 * s, 2.5 * s, 2.0 * s]))
    thumb = ([(0.5, 5, -8), (3.5, 10.5, -14), (7.0, 15.0, -20), (10.5, 17.0, -27), (13.0, 17.0, -33)], [4.6, 4.6, 3.7, 3.2, 2.1])
    a_hand(p, fingers, thumb, [((11, 21, 26), (-0.5, 0.0, -17)), ((12, 14, 18), (0.5, 4.0, -12)), ((10, 14, 16), (0, 0, -3)), ((9, 9, 18), (1.0, -6.5, -15))])


@piece("Dream_HandShut", "Shell", 460, 512)
def hand_shut(p):
    """The same hand, reaching: fingers bent like hooks."""
    fingers = []
    for i, (y, l, bend, spread) in enumerate(((8.4, 32, 1.45, 0.34), (2.9, 36, 1.35, 0.10), (-2.9, 34, 1.40, -0.12), (-8.2, 28, 1.6, -0.38))):
        pts, a, q = [(-1.5, y * 0.75, -14), (-1.5, y, -25)], -0.45, np.array([-1.5, y, -25.0])
        for j, part in enumerate((0.44, 0.32, 0.24)):
            for _ in range(2):
                a += bend * (0.20 + 0.16 * j)
                q = q + l * part / 2 * np.array([math.sin(a), spread * math.cos(a) * (1 - 0.25 * j), -math.cos(a)])
                pts.append(tuple(q))
        s = (0.98, 1.0, 0.95, 0.82)[i]
        fingers.append((pts, [4.0 * s, 4.0 * s, 3.6 * s, 3.5 * s, 3.0 * s, 2.9 * s, 2.4 * s, 1.8 * s]))
    thumb = ([(0.5, 5, -8), (4.5, 11.5, -12), (10.5, 15.0, -17), (16.0, 14.0, -23), (18.5, 11.0, -29)], [4.6, 4.6, 3.8, 3.2, 2.0])
    a_hand(p, fingers, thumb, [((11, 22, 25), (-0.5, 0.0, -17)), ((12, 14, 18), (0.5, 4.0, -12)), ((10, 14, 16), (0, 0, -3)), ((9, 9, 18), (1.0, -6.5, -15))])


# ---------------------------------------------------------------- Mist

def wisps(p, count, r0, r1, high, seed):
    """Long curved scarves of mist. The brightness of the paint is how thick the mist is: nothing at the edges."""
    rnd = random.Random(seed)
    for i in range(count):
        a0, arc = TAU * i / count + rnd.uniform(-0.3, 0.3), rnd.uniform(1.3, 2.3)
        ra, rb = rnd.uniform(r0, r1), rnd.uniform(r0, r1)
        w, z, tip, f = rnd.uniform(22, 44), rnd.uniform(-high, high), rnd.uniform(-0.8, 0.8), rnd.uniform(0, 6)

        def fn(u, v, a0=a0, arc=arc, ra=ra, rb=rb, w=w, z=z, tip=tip, f=f):
            a = a0 + arc * u
            r = ra + (rb - ra) * u + 5 * np.sin(u * 7 + f)
            s = (v - 0.5) * 2 * w * np.sin(np.clip(u, 0.01, 0.99) * pi) ** 0.5
            return V3((r + s * math.cos(tip)) * cos(a), (r + s * math.cos(tip)) * sin(a), z + s * math.sin(tip) + 7 * np.sin(u * 5 + f) + 3 * np.sin(v * 5 + u * 9))
        p.skin(fn, 56, 14, 0.1, "Veil", back=False, lo=(9, 3), part=0.0,
               shade=lambda u, v, P, i=i: np.clip(sin(np.clip(u, 0, 1) * pi) ** 1.2 * sin(np.clip(v, 0, 1) * pi) ** 1.4 * (0.75 + 0.7 * pn(P, 22, i)), 0, 1))


@piece("Dream_MistA", "Veil", 330, 64, no_hurt=True)
def mist_a(p):
    wisps(p, 11, 70, 150, 26, 3)


@piece("Dream_MistB", "Veil", 260, 64, no_hurt=True)
def mist_b(p):
    wisps(p, 8, 62, 112, 40, 8)


# ---------------------------------------------------------------- What floats round him: things from other floors

@piece("Dream_Book", "Leather", 720, 512)
def book(p):
    """An open log book, 100 wide, the pages looking up. Its pages leave it."""
    k, H = p.k, p.hurt
    for s in (-1, 1):
        def cover(u, v, s=s):
            x = (v - 0.5) * 72
            y = s * (3 + 49 * u)
            return V3(x, y, -3.0 + 10.0 * u ** 1.6 + 0.8 * sin(v * 5) * u)
        F = cover if s < 0 else (lambda u, v, c=cover: c(1 - u, v))
        p.skin(F, 44, 60, 1.8, "Leather", rim=0.6, wide=2.0, lo=(3, 2), wear=1.4, lift=lambda u, v, P: 0.35 * pn(P, 5, 2) + 0.2 * pn(P, 2.4, 3), cut=(lambda u, v, s=s: 1.0 - 0.9 * bump(u if s < 0 else 1 - u, v, 1.0, 0.95, 0.4, 0.25)
                                                                                                                                      - 0.2 * pn(V3(u * 6, v * 6, 0), 1.0, 2)) if H and s > 0 else None)
        # The block of pages: a curve that dips into the middle.
        def leaf(u, v, s=s, q=0.0, spread=0.0):
            x = (v - 0.5) * 66
            y = s * (0.6 + 46 * u)
            z = -0.5 + 9.5 * np.sin(np.clip(u * 1.25, 0, 1.25) * pi * 0.62) ** 0.8 * (1 - 0.35 * u) + 9 * u ** 2
            return V3(x, y, z)
        G = leaf if s < 0 else (lambda u, v, c=leaf: c(1 - u, v))
        rows = 13
        def print_(u, v, P, s=s):
            uu = u if s < 0 else 1 - u
            line = (uu * 0 + v)                                # lines run across the page from the back to the edge
            t = (line * 19) % 1.0
            on = (np.abs(t - 0.5) < 0.17) & (line > 0.10) & (line < 0.86) & (uu > 0.14) & (uu < 0.60 + 0.30 * nhash_row(np.floor(line * 19) + 7 * s))
            word = pn(V3(uu * 34, np.floor(line * 19) * 5.0, s), 1.0, 3) > -0.28
            return np.where(on & word, 0.30, 0.98)
        p.skin(G, 150, 170, 0.5, "Paper", lo=(5, 2), back=False, shade=print_, wear=0.3, lift=lambda u, v, P: 0.25 * pn(P, 9, 4), part=0.0,
               cut=(lambda u, v, s=s: 0.8 - 1.1 * bump(u if s < 0 else 1 - u, v, 0.95, 0.15 if s < 0 else 0.9, 0.35, 0.3) - 0.25 * pn(V3(u * 7, v * 7, s), 1.0, 5)) if H else None)
        for j in range(5 if p.hi else 1):                      # edges of the block
            yy = s * (46.5 + 0.25 * j)
            zz = 14.6 - 2.6 * (j + 0.6)
            k.box((65.5 - 0.7 * (j % 2), 1.2, 2.3 if p.hi else 9), (0, yy - s * 0.6, zz if p.hi else 9.5), c=0.2, mat="Paper", sh=0.72 + 0.05 * (j % 3))
        for e in (-1, 1):
            q = np.linspace(0.02, 1, 18)
            g = V3(e * 32.9 + 0 * q, s * (0.6 + 46 * q), 0 * q)
            top = leaf(q, np.full(18, 0.5))[..., 2]
            verts = np.concatenate([V3(g[:, 0], g[:, 1], top), V3(g[:, 0], g[:, 1], -1.6 + 9.5 * q ** 1.7)])
            f = np.array([[i, i + 1, i + 19, i + 18] for i in range(17)])
            p.add(verts, f if e * s < 0 else f[:, ::-1], "Paper", 0.4, 0.62, 0.0, 0.3)
        for e in (-1, 1):                                      # brass corners
            m = T(e * 33.5, s * 47.5, 6.3)
            k.box((9, 9, 3.2), M=m @ RX(-14 * s), c=0.8, mat="Brass")
            k.rivet(tuple(m @ Vector((0, 0, 1.7))), (0, 0, 1), 1.3, mat="Steel")
    k.lathe([(5, -36.5), (5.4, -35), (5.4, 35), (5, 36.5)], 18, M=T(0, 0, -3.6) @ RY(90) @ SC(0.7, 1.0, 1.0), mat="Leather", sh=0.9)
    for x in (-22, -7, 7, 22):
        k.lathe([(5.2, -1.6), (6.2, -0.8), (6.2, 0.8), (5.2, 1.6)], 18, closed=True, M=T(x, 0, -3.6) @ RY(90) @ SC(0.7, 1.0, 1.0), mat="Brass")
    # Pages in flight.
    rnd = random.Random(2)
    for i in range(6 if not H else 9):
        a, up = rnd.uniform(-0.9, 0.9), 14 + 7.5 * i
        w, l = 21 - 1.0 * i, 30 - 1.5 * i
        m = T(rnd.uniform(-14, 14) - 2 * i, 14 * math.sin(i * 1.9) + rnd.uniform(-6, 6), up + 4) @ RZ(rnd.uniform(-60, 60)) @ RX(rnd.uniform(-38, 38)) @ RY(rnd.uniform(-34, 34))
        p.skin(lambda u, v, f=rnd.uniform(0, 6), w=w, l=l: V3((u - 0.5) * l, (v - 0.5) * w * 1.3, 3.8 * sin(u * 4 + f) + 2.4 * sin(v * 3.2 + f)), 34, 30, 0.25, "Paper", M=m, lo=(3, 2), wear=0.3,
               shade=lambda u, v, P: np.where((np.abs((v * 12) % 1.0 - 0.5) < 0.16) & (u > 0.12) & (u < 0.86) & (v > 0.1) & (v < 0.9), 0.42, 0.98))
    p.skin(lambda u, v: V3(-30 + 88 * v + 0, 3.0 * u - 1.5 + 5 * sin(v * 6) * v, 6 + 6 * sin(v * 3) - 34 * np.clip(v - 0.72, 0, 1) * 1.6), 5, 60, 0.4, "Cloth", lo=(1, 6))


def nhash_row(n):
    return hc.nhash(np.asarray(n).astype(np.int64), np.asarray(n).astype(np.int64) * 0 + 3, np.asarray(n).astype(np.int64) * 0 + 5, 2)


@piece("Dream_Lamp", "Brass", 800, 512)
def lamp(p):
    """A lamp from the observatory's stair, 130 high."""
    k, H = p.k, p.hurt
    k.lathe([(0, -62), (5, -61), (7, -57), (4.5, -53.5), (9, -50), (18, -46), (24, -40), (27, -36.5), (27, -33), (24.5, -31.5), (0, -31)], 8 if not p.hi else 48, mat="Brass",
            lobe=(lambda a, t: 1 + 0.015 * math.cos(a * 16) * (0.3 < t < 0.6)) if p.hi else None)
    k.lathe([(0, -31), (9, -30), (12, -22), (13, -8), (10.5, 10), (5.5, 24), (1.5, 31), (0, 33)], 32, mat="Amber", sh=lambda q: (0.85 + 0.15 * wob(q, 9)) * (1 if not H else 0.42))
    k.lathe([(24.5, 30), (27.5, 31.5), (28.5, 34), (26, 36), (22, 41), (15, 47), (9, 50), (6.4, 52), (7.4, 55), (4.6, 58), (3, 59), (0, 59.5)], 8 if not p.hi else 48, mat="Brass",
            lobe=(lambda a, t: 1 + 0.03 * math.cos(a * 8) * (0.3 < t < 0.75)) if p.hi else None)
    k.torus(6.4, 1.2, seg=26, sides=8, M=T(0, 0, 65) @ RX(90), mat="Brass")
    for i in range(6):
        if H and i == 4:
            k.sweep([polar(25.5, 60 * i, -33), polar(28, 60 * i + 5, -20), polar(36, 60 * i + 12, -8)], [1.5, 1.3, 0.9], 8, mat="Brass")
            continue
        q = [polar(r, 60 * i, z) for r, z in ((25, -34), (27.5, -18), (28.2, 0), (27.4, 18), (25, 33))]
        k.sweep(q, 1.45, 10, mat="Brass")
        k.volute(RZ(60 * i) @ T(27.6, 0, -36) @ RX(90) @ RZ(180), 7.0, 1.1, 0.13, "Brass")
        k.volute(RZ(60 * i) @ T(28.2, 0, 34) @ RX(90) @ RZ(0), 6.0, 1.1, 0.13, "Brass")
    for z in (-12, 12):
        k.torus(28.0 if z < 0 else 27.8, 0.85, (0, 0, z), 48, 8, mat="Brass")
    if p.hi:                                                   # panes: thin glass between the ribs, some gone
        for i in range(6):
            if i in ((1,) if not H else (0, 1, 3, 4)):
                continue
            p.skin(lambda u, v, i=i: V3(*[f(math.radians(60 * i + 3) + math.radians(54) * u) * (26.0 + 1.6 * sin(v * pi)) for f in (cos, sin)], -31 + 61 * v), 16, 12, 0.3, "Glass", back=False, shade=0.5)
    if H:
        for i in range(5):
            k.plate([(0, 0), (9, -2), (12, 3), (4, 6)], 0.6, M=RZ(60 * i + 20) @ T(20, 0, -30 + 3 * i) @ RX(60) @ RZ(30 * i), mat="Glass", sh=0.7)
        p.dent((-22, 10, 42), 22, (9, -3, -6))


@piece("Dream_Bow", "Wood", 1000, 1024)
def bow(p):
    """The front of a fishing boat, torn off; 190 long, the stem points to +X."""
    k, H = p.k, p.hurt
    L = 96.0

    def hull(t, h, s):                                         # t 0 at the torn end, 1 at the stem; h 0 at the keel, 1 at the rail
        t = np.clip(t, 0, 1)
        w = 52 * (1 - t ** 2.3) ** 0.75
        hh = h ** 0.8
        y = s * w * (0.16 + 0.84 * sin(np.clip(h, 0, 1) * pi / 2) ** 0.9) * (0.25 + 0.75 * h ** 0.45)
        z = -40 + (74 + 20 * t ** 2) * hh + 9 * t ** 3 * (1 - h)
        x = -84 + (L + 74 + 16 * h) * t
        return V3(x, y, z)
    rows = 8
    for s in (-1, 1):
        for r in range(rows):
            if H and (s, r) in ((1, 5), (-1, 3), (1, 2)):
                continue
            h0, h1 = r / rows, (r + 1.16) / rows
            start = 0.02 + 0.10 * ((r * 0.618 + 0.3 * s) % 1.0) + (0.13 * ((r * 0.37 + 0.2 * s) % 1.0) if H else 0)

            def plank(u, v, h0=h0, h1=h1, s=s, r=r, start=start):
                n = pn(V3(v * 5, r * 3.1, s), 1.0, 3)
                t = start + 0.05 * n * (1 - u) + (0.992 - start) * u
                q = hull(t, np.clip(h0 + (h1 - h0) * v, 0, 1.0), s)
                q[..., 1] += s * (2.6 * (1 - v) - 1.0)
                q[..., 2] -= 0.7 * (1 - v)
                return q
            F = plank if s < 0 else (lambda u, v, f=plank: f(1 - u, v))
            grain = lambda u, v, P, r=r: 0.35 * np.sin(v * 24 + 4 * pn(P * [0.12, 1, 1], 4, r)) * 0.6 + 0.35 * pn(P * [0.2, 1, 1], 3.0, r + 5) + 0.3 * pn(P, 14, 6)
            p.skin(F, 96, 14, 1.9, "Wood", rim=0.0, lift=grain, lo=(6, 1), wear=1.5, cover=lambda u, v, P: 0.10 + 0.55 * sm(4, -34, P[..., 2]) * sm(-0.2, 0.4, pn(P, 13, 2)), shade=0.85 + 0.12 * ((r * 0.7) % 1.0),
                   cut=(lambda u, v, r=r: 0.7 - 1.0 * bump(u, v, 0.55, 0.5, 0.12, 0.8) - 0.2 * pn(V3(u * 14, v * 2, r), 1.0, 3)) if H and r in (4, 6) and s > 0 else None)
        # Rail in dark paint, with a rope along it.
        t = np.linspace(0.05, 0.985, 30)
        q = hull(t, np.full(30, 1.0), s)
        k.sweep([Vector(v) + Vector((0, 0, 1.5)) for v in (q if p.hi else q[::6])], 3.0, 8, mat="Leather", flat=0.7, sh=0.8)
        # Ribs inside.
        for i in range(4):
            if H and i == 1 and s > 0:
                continue
            h = np.linspace(0.03, 1.0, 12)
            q = hull(np.full(12, 0.16 + 0.19 * i), h, s) * [1, 0.93, 1]
            k.sweep([Vector(v) for v in (q if p.hi else q[::4])], 2.3, 6, mat="Wood", sh=0.7)
        # An eye painted on, so that the boat can see.
        e = hull(np.array(0.72), np.array(0.68), s)
        n = Vector((0.55, s * 0.84, -0.10)).normalized()
        m = aim(n, Vector(e) + n * 3.2) @ RZ(90)
        k.lathe([(10.2, -1.4), (10.4, 0.2), (8.8, 0.9), (8.2, 0.4), (0, 0.4)], 34, M=m, mat="Shell", wear=0.8)
        k.lathe([(5.2, 0.3), (4.4, 1.2), (0, 1.5)], 24, M=m, mat="Slate", sh=0.4)
        k.ball((3.2, 3.2, 1.0), M=m @ T(1.2, 1.2, 1.6), seg=10, rows=6, mat="Shell")
    # Stem and keel.
    c = [(-86, 0, -41), (-30, 0, -42), (30, 0, -40), (64, 0, -31), (84, 0, -8), (94, 0, 24), (100, 0, 58), (104, 0, 70)]
    k.sweep([Vector(v) for v in curve([Vector(q) for q in c], 40 if p.hi else 9)], [4.6, 4.6, 4.8, 5.0, 5.0, 4.8, 5.2, 3.8], 8, mat="Wood", sh=0.8, section=[(1.25, -0.72), (1.25, 0.72), (0.4, 0.92), (-1.0, 0.62), (-1.0, -0.62), (0.4, -0.92)], up=(1, 0, 0.2))
    k.volute(T(104, 0, 70) @ RX(90) @ RZ(-24), 17.0, 1.3, 0.16, "Wood")
    for z in (-6, 16, 36):
        x = float(np.interp(z, (-8, 24, 58), (84, 94, 100)))
        k.box((7, 11.5, 4), (x - 1, 0, z), c=0.6, mat="Rust")
    # A thwart, a coil of rope, a fender, the ring for the anchor.
    k.box((13, 74, 3.2), (-20, 0, 14), c=0.6, mat="Wood")
    if p.hi:
        n = 130
        k.rope([Vector((*polar(13 - 1.5 * (i / n) * 4 % 5, 360 * 5 * i / n)[:2], 17 + 9 * i / n)) + Vector((-20, 14, 0)) for i in range(n + 1)], 1.5, "Linen", sh=0.8)
    else:
        k.torus(12, 3.5, (-20, 14, 20), 10, 5, mat="Linen")
    k.torus(6.2, 1.1, seg=24, sides=8, M=T(92, 0, 8) @ RX(90), mat="Rust")
    k.rope([(92, 0, 2), (88, 8, -14), (70, 18, -44), (46, 14, -62), (30, 4, -70)], 1.7, "Linen", sh=0.8)
    rnd = random.Random(8)
    if p.hi:
        spots = []
        for i in range(34):
            t, h, s = rnd.uniform(0.15, 0.9), rnd.uniform(0.04, 0.34), rnd.choice((-1, 1))
            q = hull(np.array(t), np.array(h), s)
            spots.append((Vector(q) + Vector((0, s * 1.8, -0.6)), (0.1, s, -0.5), rnd.uniform(1.6, 3.4)))
        p.barnacles(spots)


@piece("Dream_Door", "Wood", 760, 512)
def door(p):
    """A door in its frame with nothing behind it but light. 150 high, one goes in from +X."""
    k, H = p.k, p.hurt
    hw, z0, z1 = 34.0, -70.0, 50.0
    arch = [(-hw, z0), (-hw, 28)] + [(-hw * math.cos(t), 28 + 30 * math.sin(t)) for t in np.linspace(0.15, pi - 0.15, 13)] + [(hw, 28), (hw, z0)]
    # Stones of the frame, each its own.
    pts = np.array(arch)
    run = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))])
    count = 19
    for i in range(count):
        if H and i in (6, 12, 13):
            continue
        s0, s1 = run[-1] * i / count, run[-1] * (i + 1) / count
        a, b = [np.array([np.interp(s, run, pts[:, c]) for c in (0, 1)]) for s in (s0 + 0.4, s1 - 0.4)]
        m, d = (a + b) / 2, b - a
        ang = math.degrees(math.atan2(d[1], d[0]))
        out = np.array([-d[1], d[0]]) / np.linalg.norm(d)
        c = m + out * 6.0
        M = T(0, c[0], c[1]) @ RX(ang)
        long, key = np.linalg.norm(d), i == count // 2
        size = (17 + 3 * (i % 2) + 5 * key, long, 12.5 + 3.5 * key)
        if p.hi:
            p.stone([-x / 2 for x in size], [x / 2 for x in size], 1.05, 1.8, rough=0.55, bites=0.5, corners=0.6, split=0.4, skip=(), mat="Slate", M=M, crack=0.25, seed=i + 2.5, cover=0.22, shade=0.95)
        else:
            k.box(size, M=M, c=1.6, mat="Slate")
    # The light, and the leaf that stands ajar.
    out = [(q[0], q[1]) for q in arch]
    k.plate([(y, z) for y, z in out], 1.0, M=T(-5, 0, 0) @ RZ(90) @ RX(90), mat="Amber", sh=0.95 if not H else 0.7)
    leaf = T(5, -hw + 1, 0) @ RZ(-52 if not H else -38) @ (RX(0) if not H else RX(5)) @ T(0, hw - 1, 0)
    for i in range(6):
        y = -hw + 3 + (2 * hw - 6) * (i + 0.5) / 6
        top = 28 + 28 * math.sqrt(max(0.05, 1 - (y / hw) ** 2)) - 2
        low = z0 + 2 + (0 if not H else (0, 9, 24, 15, 5, 0)[i])
        if H and i == 3:
            top -= 34
        if p.hi:
            p.stone((-1.8, y - 5.0, low), (1.8, y + 5.0, top), 0.95, 0.9, rough=0.5, bites=0.4, corners=0.5, split=1.0, skip=(), mat="Wood", M=leaf, crack=0.3, seed=i + 40.5, shade=0.9 + 0.08 * (i % 2), part=0.1 + 0.13 * i)
        else:
            k.box((3.6, 9.8, top - low), (0, y, (top + low) / 2), c=0.4, M=leaf, mat="Wood")
    for z in (-46, 12):
        k.box((1.6, 60, 5.5), (2.4, -2, z), c=0.5, M=leaf, mat="Rust")
        for i in range(6):
            k.rivet(tuple(leaf @ Vector((3.2, -27 + 10 * i, z))), leaf.to_3x3() @ Vector((1, 0, 0)), 1.4, mat="Rust")
        k.volute(leaf @ T(2.6, 28, z) @ RY(90) @ RZ(0), 8, 1.0, 0.15, "Rust")
    k.torus(5.2, 1.0, seg=24, sides=8, M=leaf @ T(4.4, 22, -16) @ RX(12) @ RY(90), mat="Brass")
    k.lathe([(5.5, 0), (5.8, 1), (3, 2), (0, 2.4)], 24, M=leaf @ T(2.0, 22, -11) @ RY(90), mat="Brass")
    k.lathe([(6.4, 0), (6.8, 1.4), (5.0, 2.0), (4.6, 1.2), (0, 1.2)], 28, M=leaf @ T(2.0, 0, 34) @ RY(90), mat="Brass")
    k.lathe([(4.6, 1.3), (0, 2.0)], 24, M=leaf @ T(2.0, 0, 34) @ RY(90), mat="Glass")
    # The doorstep, broken out of some house together with it.
    if p.hi:
        for i, (x0, x1, y, z, h) in enumerate(((-16, 26, 0, -78, 10), (-12, 15, 3, -88, 12), (-6, 8, -4, -99, 12))):
            w = 50 - 14 * i
            p.stone((x0, y - w, z - h / 2), (x1, y + w, z + h / 2), 1.5, 2.2, rough=1.4, bites=1.6, corners=2.0, split=1.6, skip=(), mat="Slate", crack=0.6, seed=70.5 + i, cover=0.3)
    else:
        for i, (x0, x1, y, z, h) in enumerate(((-16, 26, 0, -78, 10), (-12, 15, 3, -88, 12), (-6, 8, -4, -99, 12))):
            k.box((x1 - x0, 100 - 28 * i, h), ((x0 + x1) / 2, y, z), c=2.0, mat="Slate")


@piece("Dream_Clock", "Brass", 900, 512)
def sky_clock(p):
    """An armillary sphere, 120 across, out of its stand: rings of brass round a small dim world."""
    k, H = p.k, p.hurt

    def ring(M, r, wide, t, mat="Brass", a0=0.0, a1=360.0, marks=0):
        full = a1 - a0 >= 360
        n = 96 if p.hi else 16
        path = [polar(r, a0 + (a1 - a0) * i / n) for i in range(n + (0 if full else 1))]
        if full:
            k.lathe([(r - t, -wide / 2), (r, -wide / 2 - 0.3), (r + t, -wide / 2), (r + t, wide / 2), (r, wide / 2 + 0.3), (r - t, wide / 2)], 48 if p.hi else 16, closed=True, M=M, mat=mat)
        else:
            strip(p, [M @ Vector(q) for q in path], wide, 2 * t, mat, up=tuple((M.to_3x3() @ Vector((0, 0, 1)))) if False else tuple(M.to_3x3() @ Vector((0, 0, 1))))
        if p.hi and marks:
            k.ticks(r + t, marks, (0.8, 0.5, wide * 0.5), 0, a0, a1, 5, M=M, mat="Slate", sh=0.35)
    # strip() lies flat with its width across up, so the open rings are drawn by hand below.
    ring(RX(90), 56, 6.0, 1.3, marks=90)
    if not H:
        ring(RX(90) @ RY(90), 54, 4.0, 1.1)
        ring(RX(23), 50, 7.5, 1.0, marks=72)
    else:
        for M, r, w, a0, a1 in ((RX(90) @ RY(90), 54, 4.0, 30, 300), (RX(33) @ RY(8), 50, 7.5, -60, 215)):
            n = 80 if p.hi else 12
            G = np.array([[M @ Vector((*polar(r + 9 * max(0, abs(2 * i / n - 1) - 0.8), a0 + (a1 - a0) * i / n)[:2], (j - 0.5) * w)) for j in (0, 1)] for i in range(n + 1)])
            p.skin(sampled(G), n, 4, 2.2, "Brass", rim=0.3, lo=(n, 1), wear=1.3)
    ring(T(0, 0, 0), 51.5, 4.0, 1.0)
    for z, r in ((26, 45), (-26, 45)):
        ring(T(0, 0, z), r - (3 if H else 0), 3.0, 0.9)
    k.sweep([(0, 0, -66), (0, 0, 66)], 1.3, 10, mat="Steel")
    for s in (-1, 1):
        k.lathe([(0, 0), (3.4, 0.6), (4.2, 3), (2.6, 5.4), (1.0, 9), (0, 14)], 20, M=T(0, 0, 57 * s) @ (I if s > 0 else RX(180)), mat="Brass")
    # The world in the middle: dark water, a few lands of brass, clouds of linen.
    c = p.slot("Starstone"), p.slot("Brass")

    def world(D):
        n = fbm(D * 2.0, 1.0, 5, 4)
        land = n > 0.12
        return dict(h=17.5 + np.where(land, 1.1 + 1.0 * np.clip(n - 0.12, 0, 1) * 4, 0) - (6 * np.clip(pn(D * 2, 1.0, 9), 0, 1) if H else 0), mat=np.where(land, c[1], c[0]), wear=0.8)
    p.globe(world, 150 if p.hi else 14, 90 if p.hi else 8)
    for i, (r, z, a, s) in enumerate(((30, 6, 40, 3.4), (38, -8, 200, 4.6), (44, 3, 310, 2.8))):
        q = polar(r, a, z)
        k.ball(2 * s, q, 18, 12, mat=("Shell", "Amber", "Ice")[i], sh=0.95)
        k.sweep([polar(0.5, a, 0), polar(r * 0.5, a, z * 0.35), q], 0.5, 6, mat="Steel")
    k.gear(9.5, 18, 2.0, (0, 0, -47), mat="Brass", spokes=4)


def strip(p, path, wide, t=1.0, mat="Brass", up=(0, 0, 1), **kw):
    p.k.sweep([Vector(q) for q in path], 1.0, 8, section=[(wide / 2 * a, t / 2 * b) for a, b in ((-1, -1), (-0.86, -1.25), (0.86, -1.25), (1, -1), (1, 1), (0.86, 1.25), (-0.86, 1.25), (-1, 1))],
              up=up, mat=mat, ang=40, **kw)


# ---------------------------------------------------------------- Joints, in Unreal's axes

J = {
    "Body": (None, (0, 0, 250), (0, 0, 0), "SM_Dream_Body", False),
    "HangSkirt": ("Body", (0, 0, -20), (0, 0, 0), "SM_Dream_Skirt", False),
    "Head": ("Body", (14, 0, 120), (0, 0, 0), "SM_Dream_Hood", False),
    "Face": ("Head", (34, 0, 44), (0, 30, 0), "SM_Dream_Face", False),
    "Heart": ("Face", (-7, 0, 0), (0, 90, 0), "SM_Dream_Heart", False),
    "ArmL": ("Body", (0, -72, 78), (22, 24, 0), "SM_Dream_Sleeve", True),
    "ArmR": ("Body", (0, 72, 78), (-22, 24, 0), "SM_Dream_Sleeve", False),
    "ElbowL": ("ArmL", (0, 0, -78), (0, 50, 0), "SM_Dream_Cuff", True),
    "ElbowR": ("ArmR", (0, 0, -78), (0, 50, 0), "SM_Dream_Cuff", False),
    "WristL": ("ElbowL", (0, 0, -84), (0, -10, 0), "SM_Dream_Hand", True),
    "WristR": ("ElbowR", (0, 0, -84), (0, -10, 0), "SM_Dream_Hand", False),
    "SpinMist1": (None, (0, 0, 40), (0, 0, 0), "SM_Dream_MistA", False),
    "SpinMist2": (None, (0, 0, 150), (0, 0, 0), "SM_Dream_MistB", False),
    "Book": (None, (150, -165, 300), (14, 24, -30), "SM_Dream_Book", False),
    "Lamp": (None, (40, -230, 190), (8, 6, 0), "SM_Dream_Lamp", False),
    "Bow": (None, (-90, 215, 300), (-14, 22, 30), "SM_Dream_Bow", False),
    "Door": (None, (120, 210, 150), (-8, 6, 25), "SM_Dream_Door", False),
    "Clock": (None, (-150, -150, 400), (20, 16, 0), "SM_Dream_Clock", False),
}
for _i in range(6):
    _a = 60 * _i + 30
    J["Tail%d" % (_i + 1)] = ("Body", (62 * math.cos(math.radians(_a)), 62 * math.sin(math.radians(_a)), -16), (0, 0, _a), "SM_Dream_Trail" + "AB"[_i % 2], False)
TURNED = {"Face": (0, -60, 180)}                           # half a turn about its own upright axis, as GloamDream.cpp does it
STRIKE = {"ArmR": (0, 80, 0), "ElbowR": (0, -30, 0), "ArmL": (24, -20, 0), "Body": (0, -12, 10)}


def main():
    args = bc.run(SPECS)
    bc.keep_joints("Dream", J, dict(turned=TURNED, strike=STRIKE))
    shots = [s for s in args.shots.split(",") if s]
    if not shots:
        return
    tmp = os.environ.get("GLOAM_SHOTS", bc.CACHE)
    os.makedirs(tmp, exist_ok=True)
    floor = bc.ground()
    things = ("Book", "Lamp", "Bow", "Door", "Clock")
    table = {
        "game": dict(yaw=-38, pitch=52), "front": dict(yaw=-24, pitch=20, skip=things), "back": dict(yaw=150, pitch=42, skip=things), "turned": dict(yaw=-38, pitch=52, skip=things, pose=TURNED, span=420),
        "strike": dict(yaw=-38, pitch=52, skip=things, pose=STRIKE, swap={"WristR": "SM_Dream_HandShut"}),
        "hurt": dict(yaw=-34, pitch=44, state="_Hurt", skip=things), "lighthurt": dict(yaw=-38, pitch=52, state="_Hurt", light=True, skip=things), "lightturned": dict(yaw=-38, pitch=52, light=True, skip=things, pose=TURNED, span=420), "light": dict(yaw=-38, pitch=52, light=True), "far": dict(yaw=-45, pitch=52, span=1500, width=960, height=600),
        "face": dict(yaw=-14, pitch=34, only=("Head", "Face"), alone=True), "facehurt": dict(yaw=-14, pitch=34, only=("Head", "Face"), alone=True, state="_Hurt"),
        "things": dict(yaw=-38, pitch=40, only=things),
    }
    for shot in shots:
        how = dict(table[shot])
        only = how.pop("only", None)
        skip = how.pop("skip", ()) if not only else [n for n in J if n not in only]
        alone = how.pop("alone", False)
        objs, _ = bc.place(J, how.pop("state", ""), how.pop("light", False), how.pop("pose", None), skip=skip, swap=how.pop("swap", None))
        bc.picture(objs + ([] if alone else [floor]), os.path.join(tmp, "dream_" + shot + ".png"), samples=args.samples, **how)
        for o in objs:
            bpy.data.objects.remove(o)


if __name__ == "__main__":
    main()
