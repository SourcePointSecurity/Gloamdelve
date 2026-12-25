"""The Ink Archive in detail: shelves to the ceiling, every book with its own back, wood split and swollen by the damp, and ink.

Tall walls share: a plinth to z = 24, half an upright at y = -200 and 200, a carved head from z = 284. The grain of wood and
paper follows a part's own length, which kit_hd_core.box_uvs works out from its shape.
"""
import math

import numpy as np

import kit_hd_core as hc
import kit_hd_halls as halls
from kit_common import RX, RY, RZ, SC, T, aim, curve, lerp, polar
from kit_hd_core import TAU, Stones, cells, cracks, d_box, d_line, d_path, facets, fbm, mix, pn, ridge, scroll, sm, star, stone_relief
from kit_hd_parts import capital, burst, clip_box, gear, still_of, wheel


def grain(P, seed, along=2):
    """Relief of old wood: long fibres, splits along them. along: axis of the grain."""
    s = np.array([1.0, 1.0, 1.0])
    s[along] = 0.06
    f = fbm(P * s, 3.4, seed, 3)
    split = np.clip(pn(P * s * np.array([1, 1, 1]), 9, seed + 5) - 0.42, 0, 1) * 5
    return 0.34 * f - 1.5 * split


def board(h, lo, hi, seed, along=1, mat="Wood", res=2.3, r=1.0, wear=1.0, rim=(), skip=(), shade=1.0, carve=None, drop=False, M=None, bend=None, part=None):
    """A beam or board of real wood: soft edges, fibres, splits, a gnawed corner."""
    def cut(X, N):
        out = grain(X, seed, along)
        return out if carve is None else out + carve(X, N)
    return h.stone(lo, hi, res, r=r, rough=0.18, bites=0.8, corners=0.9, split=0.0, crack=0.0, rim=rim, skip=skip, seed=seed, mat=mat, carve=cut, shade=shade, wear=wear, drop=drop, M=M, bend=bend, part=part)


class Books:
    """Volumes collected into a few large lists, since a wall holds two hundred."""
    COATS = ("Cloth", "Leather", "Rust", "Basalt", "Leather", "Cloth", "Steel", "Leather", "Wood")

    def __init__(self, h, seed):
        self.h, self.rng = h, np.random.default_rng(seed)

    def one(self, M, wide, deep, tall, mat=None, bands=True, open_=0.0):
        """Standing on its foot, its back towards +X. wide along Y, deep along -X."""
        rng, h = self.rng, self.h
        mat = mat or self.COATS[rng.integers(len(self.COATS))]
        n = 9
        a = np.linspace(-math.pi / 2, math.pi / 2, n)
        w = wide / 2
        spine = np.stack([np.cos(a) * min(2.0, w * 0.5), np.sin(a) * w], -1)
        ring = np.concatenate([[[-deep, -w]], [[-1.4, -w * 1.0]], [[-0.9, -w * 0.90]], spine[1:-1] * np.array([1, 0.96]), [[-0.9, w * 0.90]], [[-1.4, w * 1.0]], [[-deep, w]], [[-deep, w - 0.7]], [[-2.4, w - 0.7]], [[-2.4, -w + 0.7]], [[-deep, -w + 0.7]]])
        cuts = sorted(rng.uniform(0.12, 0.88, rng.integers(3, 6))) if bands else []
        zs = [0, 0.25]
        for c in cuts:
            z = c * tall
            zs += [z - 0.75, z - 0.35, z + 0.35, z + 0.75]
        zs += [tall - 0.25, tall]
        zs = np.array(sorted(zs))
        back = (ring[:, 0] > -0.95)
        V = []
        for i, z in enumerate(zs):
            q = ring.copy()
            up = any(abs(z - c * tall) < 0.5 for c in cuts)
            q[back] *= np.array([1.0, 1.0])
            q[back, 0] += 0.55 * up - 0.25 * (i in (0, len(zs) - 1)) - 0.5 * math.sin(math.pi * z / tall) * 0.3
            V.append(np.column_stack([q, np.full(len(q), z)]))
        V = np.concatenate(V)
        k = len(ring)
        F = []
        for i in range(len(zs) - 1):
            for j in range(k):
                q = (j + 1) % k
                F.append((i * k + j, i * k + q, (i + 1) * k + q, (i + 1) * k + j))
        F = np.array(F)
        tri = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])
        # Lids of the cover at top and foot: only the thin boards and the back.
        m1, m2 = k - 1, k - 4
        lid = [(0, 1, m1), (1, k - 2, m1), (1, 2, k - 2), (m2 - 1, m2, k - 3), (m2 - 1, k - 3, m2 - 2)] + [(k - 2, j, j + 1) for j in range(2, m2 - 2)] + [(k - 2, m2 - 2, k - 3)]
        top = (len(zs) - 1) * k
        tri = np.concatenate([tri, np.array([(a_ + top, b + top, c + top) for a_, b, c in lid]), np.array([(a_, c, b) for a_, b, c in lid])])
        p, s = rng.uniform(0.02, 0.98), rng.uniform(0.62, 1.0)
        h.add(V, tri, mat, p, s, 0.0, 0.8, M=M)
        # Leaves, a little shorter than the cover.
        b0, b1 = np.array([-deep + 0.5, -w + 0.7, 0.5]), np.array([-2.0, w - 0.7, tall - 0.6])
        c = np.array([[(b0, b1)[i][0], (b0, b1)[j][1], (b0, b1)[q][2]] for i in (0, 1) for j in (0, 1) for q in (0, 1)])
        h.add(c, np.array([(0, 1, 3), (0, 3, 2), (4, 6, 7), (4, 7, 5), (0, 4, 5), (0, 5, 1), (2, 3, 7), (2, 7, 6), (0, 2, 6), (0, 6, 4), (1, 5, 7), (1, 7, 3)]), "Paper", p, 0.86, 0, 0.3, M=M)
        if tall > 26 and wide > 4.6 and rng.random() < 0.6:   # a gilt label
            z = tall * rng.uniform(0.62, 0.8)
            h.k.box((0.4, wide * 0.62, tall * 0.10), M=M @ T(min(2.0, w * 0.5) + 0.3, 0, z), c=0.15, mat="Brass" if rng.random() < 0.6 else "Paper", sh=0.95)

    def row(self, x, y0, y1, z, deep, tall, gap=0.1, fallen=0.12):
        """Fills a shelf from y0 to y1, with gaps, some volumes leaning or lying in piles."""
        rng, y = self.rng, y0
        while y < y1 - 3:
            q = rng.random()
            left = y1 - y
            if q < gap and left > 16:
                y += rng.uniform(7, 15)
                continue
            if q > 1 - fallen and left > 32:                  # a pile lying flat
                zz, L = z, rng.uniform(24, 30)
                for _ in range(rng.integers(2, 5)):
                    t = rng.uniform(3.2, 6.4)
                    if zz + t > z + tall:
                        break
                    M = T(x + rng.uniform(-2, 1), y + L / 2 + rng.uniform(-1.5, 1.5), zz + t / 2) @ RZ(rng.uniform(-7, 7)) @ RX(90) @ T(0, 0, -L / 2)
                    self.one(M, t, deep * rng.uniform(0.8, 0.95), L * rng.uniform(0.86, 1.0))
                    zz += t
                y += L + 2
                continue
            w = rng.uniform(3.0, 7.6)
            if w > left:
                break
            H = tall * rng.uniform(0.66, 0.97)
            lean = 0.0
            if rng.random() < 0.10 and left > 24:
                lean = rng.uniform(6, 15)
            M = T(x + rng.uniform(-2.6, 0.6), y + w / 2 + (H * math.sin(math.radians(lean)) if lean else 0), z) @ RX(lean) @ RZ(rng.uniform(-1.6, 1.6))
            self.one(M, w, deep * rng.uniform(0.75, 0.95), H * (math.cos(math.radians(lean)) if lean else 1))
            y += w + 0.25 + (H * math.sin(math.radians(lean)) if lean else 0)


def sheet_of_paper(h, M, w, L, bow=1.0, seed=0, mat="Paper", lines=True, shade=0.95, nu=12, nv=16):
    rng = np.random.default_rng(int(seed * 7) + 1)
    u, v = np.meshgrid(np.linspace(-0.5, 0.5, nu + 1), np.linspace(-0.5, 0.5, nv + 1), indexing="ij")
    a, b, c = rng.uniform(-1, 1, 3)
    z = bow * (1.6 * a * (u * 2) ** 2 + 1.4 * b * (v * 2) ** 2 + 1.0 * c * np.sin(v * 5 + u * 3)) + 0.3 * bow * pn(np.stack([u * w, v * L], -1), 7, seed)
    z = z - z.min() + 0.05
    P = np.stack([u * w, v * L, z], -1).reshape(-1, 3)
    i, j = np.meshgrid(np.arange(nu), np.arange(nv), indexing="ij")
    r = nv + 1
    q = np.stack([i * r + j, (i + 1) * r + j, (i + 1) * r + j + 1, i * r + j + 1], -1).reshape(-1, 4)
    n = len(P)
    h.add(np.concatenate([P + (0, 0, 0.12), P - (0, 0, 0.12)]), np.concatenate([q, q[:, ::-1] + n]), mat, None, shade, 0, 0.5, M=M)


def grow(low=110.0):
    return lambda P: 0.85 * (1 - sm(0, low, P[:, 2] + 26 * pn(P, 40, 3))) * sm(-0.35, 0.2, pn(P, 30, 5)) + 0.25 * sm(0.15, 0.5, pn(P, 60, 6))


def cornice(h, seed, z0=284.0):
    """A carved head: leaf, bead and a running hook, in one piece from tile to tile."""
    def fn(U, W):
        P = np.stack([U, W], -1)
        still = still_of(U)
        u = (U + 200) % 25 - 12.5
        lean = sm(z0, z0 + 24, W)
        base = 6 + 11 * lean ** 1.4
        leaf = np.sqrt(np.clip(1 - (u / 10.5) ** 2, 0, 1)) * sm(z0 + 1, z0 + 5, W) * sm(z0 + 23, z0 + 17, W + 0.05 * u * u)
        rib = np.exp(-(u / 1.0) ** 2) * leaf
        bead = np.sqrt(np.clip(1 - (((U + 200) % 6.25 - 3.125) / 2.8) ** 2 - ((W - z0 - 26) / 2.6) ** 2, 0, 1))
        H = base + 3.6 * leaf + 1.0 * rib + 2.4 * bead * still ** 0 + grain(np.stack([0 * U, U, W], -1), seed, 1) * still
        H = H - 5 * np.clip(fbm(P, 24, seed, 3) - 0.22, 0, 1) * still
        return dict(h=np.minimum(H, 19.6), shade=0.66 + 0.34 * np.maximum(leaf, bead), part=0.0)
    h.field("x", -200, 200, z0, 314, 1.35, fn, "Wood")
    board(h, (-20, -200, 310.5), (20, 200, 316), seed, rim=("-y", "+y"), r=1.4, part=0.0, res=2.4)

    def lid(X, Y):                                            # what the camera of the game sees most: planks, a moulding, an inlay
        P = np.stack([X, Y], -1)
        still = still_of(Y)
        ax = np.abs(X)
        plank = np.floor((X + 13) / 8.67)
        seam = np.minimum((X + 13) % 8.67, 8.67 - (X + 13) % 8.67)
        cut = (hc.nhash(plank.astype(int), 0 * plank.astype(int), 0 * plank.astype(int), seed) - 0.5) * 220
        own = hc.nhash((plank * 2 + (Y > cut)).astype(int), 0 * plank.astype(int), 0 * plank.astype(int), seed + 1)
        H = 317.2 - 0.9 * own * still - 1.5 * sm(0.9, 0.1, np.minimum(seam, np.abs(Y - cut)))
        H = H + grain(np.stack([X + plank * 31, Y, 0 * X], -1), seed + 2, 1) * 1.2 * still
        rail = ax > 13
        H = np.where(rail, 318.3 + 1.4 * np.exp(-((ax - 15.2) / 1.0) ** 2) - 1.0 * sm(18.4, 20, ax) + 0.4 * grain(np.stack([X, Y, 0 * X], -1), seed + 3, 1) * still, H)
        v = (Y + 200) % 50 - 25
        d = np.abs(X) * 0.95 + np.abs(v) * 0.62
        inlay = (np.abs(d - 9.2) < 0.75) | (d < 3.2)
        there = pn(P, 44, seed + 5) < 0.32
        H = np.where(inlay & ~rail, np.where(there, 317.9, 315.8), H)
        bite = np.clip(fbm(P, 26, seed + 6, 3) - 0.22, 0, 1) * 16 * sm(9, 17, ax) * still
        return dict(h=np.minimum(H - bite, 319.9), mat=np.where(inlay & ~rail & there, h.slot("Brass"), h.slot("Wood")), part=np.where(rail, 0.0, 0.05 + 0.9 * own * (still > 0.05)), shade=np.where(inlay & ~there, 0.5, 0.74 + 0.26 * own))
    h.field("z", -20, 20, -200, 200, 1.1, lid, "Wood", skirt=312)


def case(h, seed, columns=(-100, 0, 100), back=True):
    """The body of a bookcase: plinth, back boards, uprights with turned half columns, head."""
    h.sill = "Wood"

    def rear(U, W):
        P = np.stack([0 * U, U, W], -1)
        k = np.floor((U + 200) / 20)
        d = np.minimum((U + 200) % 20, 20 - (U + 200) % 20)
        return dict(h=-15.5 + 1.2 * (hc.nhash(k.astype(int), 0 * k.astype(int), 0 * k.astype(int), seed) - 0.5) - 1.6 * sm(1.0, 0, d) + grain(P, seed, 2) * 1.2, shade=0.60, part=(k % 9) / 10 * (np.abs(U) < 180))
    h.field("x", -200, 200, 20, 290, 2.2, rear, "Wood")
    h.k.box((3, 400, 290), (-18.5, 0, 145), c=0, sh=0.3, part=0.0)
    board(h, (-20, -200, 0), (17.5, 200, 20), seed + 1, rim=("-y", "+y"), r=2.4, part=0.0, res=1.8)
    board(h, (-18, -200, 20), (15, 200, 24.5), seed + 2, rim=("-y", "+y"), r=1.4, part=0.0)
    for y in (*columns, -200, 200):
        end = abs(y) == 200
        a, b = (y, y + 4) if y == -200 else (y - 4, y) if y == 200 else (y - 4.4, y + 4.4)
        board(h, (-17, a, 24), (12, b, 286), int(y) + 7, along=2, rim=(("-y",) if y == -200 else ("+y",) if y == 200 else ()), part=0.0 if end else None, res=2.7, shade=0.94)
        if not end:
            h.k.lathe([(3.6, 0), (4.6, 1), (4.8, 4), (3.0, 7), (2.6, 9), (3.8, 14), (3.4, 40), (3.0, 60), (3.8, 118), (4.4, 124), (4.4, 130), (3.8, 136), (3.2, 190), (3.7, 226), (2.6, 236), (3.0, 239), (4.8, 243), (4.8, 247), (4.0, 250), (3.4, 256)], 26, (13.2, y, 26), mat="Wood", ang=60, lobe=lambda t, q: 1 + 0.05 * math.cos(8 * t + q * 18))
    cornice(h, seed + 5)
    h.grow = grow()


def shelf(h, z, y0, y1, seed, bow=0.0, x1=12.5):
    def sag(X):
        t = (X[:, 1] - y0) / (y1 - y0) * 2 - 1
        return X - np.stack([0 * t, 0 * t, bow * (1 - t ** 2)], -1)
    board(h, (-16, y0, z - 4), (x1, y1, z), seed, bend=sag if bow else None, r=1.2, res=2.6)
    h.k.box((0.9, y1 - y0 - 1, 3.6), (x1 + 0.3, (y0 + y1) / 2, z - 2 - bow * 0.55), c=0.3, mat="Brass", sh=0.85) if not bow else None


# ---------------------------------------------------------------- Walls

def cupboards(h, seed, z0=24.0, z1=64.0):
    for i in range(4):
        y = -150 + 100 * i
        for s in (-1, 1):
            c = y + s * 23.6

            def panel(X, N, c=c):
                u, v = X[:, 1] - c, X[:, 2] - (z0 + z1) / 2
                d = d_box(u, v, 16.5, 13.5, 2)
                front = N[:, 0] > 0.8
                leaf = scroll(np.abs(u) - 6.5, v, 7.5, 1.6, 0.5)
                return front * (-2.2 * sm(1.4, -1.4, d) + 2.0 * sm(-3.6, -6.4, d) + 1.0 * leaf * sm(-5, -7, d))
            board(h, (-14, c - 22.8, z0 + 1), (12.6, c + 22.8, z1 - 3.5), seed + i * 3 + s, along=2, carve=panel, res=1.4, skip=("-x",))
            h.k.lathe([(1.5, 0), (1.0, 1.4), (2.3, 2.6), (1.8, 4.2), (0, 4.6)], 20, M=T(12, y + s * 5, 44) @ RY(90), mat="Brass", ang=50)
        board(h, (-16, y - 95 / 2, z1 - 4), (15, y + 95 / 2, z1), seed + i + 90, r=1.4)


def wall_stacks(h):
    """Four rows of books over cupboards; a brass rail for a ladder that is gone."""
    case(h, 11)
    cupboards(h, 12)
    b = Books(h, 13)
    for i, z in enumerate((64, 121, 176, 231)):
        for j in range(4):
            y0, y1 = -195.5 + 100 * j if j == 0 else -95 + 100 * (j - 1), -105 + 100 * j if j < 3 else 195.5
            if i:
                shelf(h, z, y0, y1, 20 + i * 5 + j, bow=(3.4 if (i, j) in ((1, 2), (2, 0)) else 0.0))
            b.row(9, y0 + 1, y1 - 1, z - (2.2 if (i, j) in ((1, 2), (2, 0)) else 0), 22, (53, 49, 49, 50)[i], (0.05, 0.12, 0.06, 0.12)[i])
    h.k.tube(1.8, 400, M=T(17.6, 200, 222) @ RX(90), seg=20, mat="Brass", ang=50, part=0.0)
    for y in (-150, -50, 50, 150):
        h.k.sweep([(11, y, 224), (15, y, 224), (17.6, y, 222)], [1.4, 1.2, 1.6], 12, mat="Brass")
        h.k.lathe([(2.4, -2), (3, -1.4), (3, 1.4), (2.4, 2)], 24, M=T(17.6, y, 222) @ RX(90), mat="Brass")
    sheet_of_paper(h, T(15.2, 128, 48) @ RY(84) @ RZ(3), 34, 22, 0.8, 3)
    sheet_of_paper(h, T(14, -64, 160) @ RY(80) @ RZ(8), 26, 18, 0.9, 5)


def wall_owl(h):
    """The archivist's owl, carved out of the panels between two stacks, with lamps for eyes that still watch."""
    case(h, 21, columns=(-92, 92))
    b = Books(h, 23)
    for s, (y0, y1) in enumerate(((-195.5, -97), (97, 195.5))):
        for i, z in enumerate((26, 80, 134, 186, 236)):
            if i:
                shelf(h, z, y0, y1, 30 + i * 5 + s)
            b.row(9, y0 + 1, y1 - 1, z, 22, (48, 48, 46, 44, 45)[i], 0.1)

    def owl(U, W):
        P3 = np.stack([0 * U, U, W], -1)
        u, v = U / 74.0, (W - 150) / 118.0                    # -1..1
        a = np.abs(u)
        P = np.stack([U, W], -1)
        body = np.sqrt((u / 0.86) ** 2 + ((v + 0.16) / 0.94) ** 2)
        head = np.sqrt((u / 0.80) ** 2 + ((v - 0.52) / 0.44) ** 2)
        d = np.minimum(body, head)
        dome = np.sqrt(np.clip(1 - d ** 2, 0, 1))
        H = -7 + 21 * dome ** 0.8
        # Feathers: rows of scales, long on the wings.
        row = (W + 6 * a) / 11
        off = np.where(np.floor(row) % 2 == 0, 0.0, 0.5)
        fu = ((U / 12 + off + 0.5) % 1 - 0.5) * 2
        fv = row % 1
        tip = np.sqrt(np.clip(fu ** 2 + (1 - fv) ** 2 * 0.0 + np.clip(0.55 - fv, 0, 1) ** 2 * 3.2, 0, 4))
        scale = 2.8 * (1 - sm(0.72, 1.02, tip)) * (0.4 + 0.6 * (1 - fv)) - 0.9 * np.exp(-(fu / 0.10) ** 2) * (tip < 0.9)
        wing = sm(0.46, 0.52, a + 0.12 * (v + 0.2)) * sm(0.30, 0.22, v)
        quill = 3.4 * np.abs(np.sin(U * 0.34 + W * 0.03)) ** 0.6 * wing
        H = H + np.where(v < 0.24, scale * (1 - wing) + quill + 3.4 * wing, 0)
        # Face: two great discs of feathers, brow, beak.
        eu, ev = a - 0.34, v - 0.50
        rho = np.sqrt(eu ** 2 + (ev * 1.55) ** 2)
        t = np.arctan2(ev * 1.55, eu)
        disc = sm(0.40, 0.36, rho)
        H = H + np.where(v > 0.14, disc * (2.6 * rho / 0.4 + 1.3 * np.cos(t * 26) * sm(0.13, 0.2, rho)) + 4.2 * np.exp(-((rho - 0.39) / 0.035) ** 2), 0)
        ring_ = 3.4 * np.exp(-((rho - 0.165) / 0.022) ** 2)
        eye = rho < 0.145
        H = H + ring_
        H = np.where(eye, 8 + 7 * np.sqrt(np.clip(1 - (rho / 0.15) ** 2, 0, 1)), H)
        beak = np.clip(1 - a / (0.10 * sm(0.16, 0.44, v) + 1e-6), 0, 1) * sm(0.14, 0.2, v) * sm(0.56, 0.46, v)
        H = H + 11 * beak ** 0.7
        horn = d_line(a, v, (0.10, 0.70), (0.70, 1.02)) - 0.055 * (1 - 0.6 * a)
        H = np.maximum(H, np.where(horn < 0, 10 + 5 * np.sqrt(np.clip(-horn / 0.05, 0, 1)) + 0.9 * np.sin(U * 0.8), -30))
        claw = np.minimum(np.abs((a * 74 - 22) % 10 - 5) / 3.6, 2)
        H = np.where((v < -0.86) & (v > -0.99) & (a > 0.16) & (a < 0.62), 9 + 5 * np.sqrt(np.clip(1 - claw ** 2, 0, 1)), H)
        # Panel behind it, framed.
        frame = d_box(U, W, 82, 122, 4, 0, 154)
        pan = -7 + 0.8 * np.cos(np.clip(-frame, 0, 60) * 0.55) * sm(-20, -4, frame)
        H = np.maximum(H, pan)
        H = H + grain(P3, 22, 2) * 0.9 - 2.4 * cracks(np.stack([U, W * 0.3], -1), 46, 8, 1.6, 0.35)
        return dict(h=np.minimum(H, 19.4), mat=np.where(eye & (rho > 0.055), h.slot("Amber"), np.where(eye, h.slot("Ink"), 0)), part=0.35, shade=np.where(eye, 1.0, 0.66 + 0.34 * dome ** 0.5 + 0.05 * np.clip(scale, -1, 2) * (v < 0.24)))
    h.field("x", -88, 88, 24, 285, 1.15, owl, "Wood")
    for y in (-60, 0, 60):
        board(h, (4, y - 27, 24.5), (15, y + 27, 31), int(y) + 9, r=1.2)
    for s in (-1, 1):
        for i in range(3):
            h.k.lathe([(2.2, 0), (2.2, 9 + 5 * i), (1.8, 10 + 5 * i), (0, 10.4 + 5 * i)], 20, (10.5, s * (44 + 9 * i), 31), mat="Shell", sh=0.95)
            h.k.lathe([(0, 0), (0.9, 1.4), (0.6, 3.2), (0, 5)], 12, (10.5, s * (44 + 9 * i), 41.6 + 5 * i), mat="Amber")


def wall_spill(h):
    """The shelves gave way in the middle. Books hang in the wreck, and ink has run down out of it for years."""
    case(h, 31)
    b = Books(h, 33)
    for i, z in enumerate((26, 82, 138, 190, 238)):
        for j in range(4):
            y0, y1 = -195.5 if j == 0 else -95 + 100 * (j - 1), -105 + 100 * j if j < 3 else 195.5
            if j in (1, 2) and i in (1, 2, 3):
                continue
            if i:
                shelf(h, z, y0, y1, 40 + i * 5 + j)
            if j in (1, 2) and i == 4:
                b.row(9, y0 + (30 if j == 2 else 1), y1 - (30 if j == 1 else 1), z, 22, 44, 0.3)
            elif not (j in (1, 2) and i == 0):
                b.row(9, y0 + 1, y1 - 1, z, 22, (50, 50, 46, 42, 44)[i], 0.12)
    rng = np.random.default_rng(3)
    for y, z, L, a, x in ((-52, 176, 92, 24, -2), (46, 150, 96, -33, 1), (-40, 112, 90, -17, 0), (52, 96, 88, 38, 2)):   # broken boards
        M = T(x, y, z) @ RX(a)
        board(h, (-13, -L / 2, -2), (12, L / 2, 2), int(L + a), M=M, r=1.2, bend=lambda X, L=L: X * np.array([1, 1, 1]) + np.stack([0 * X[:, 0], 5 * pn(X * 3, 4, L) * sm(L / 2 - 14, L / 2, X[:, 1]), 0 * X[:, 0]], -1))
    for i in range(38):                                       # books that slid into the gap
        y = rng.normal(0, 44)
        z = 24 + abs(rng.normal(0, 30)) + 0.2 * abs(y)
        if abs(y) > 92:
            continue
        M = T(rng.uniform(2, 10), y, z) @ RZ(rng.uniform(-40, 40)) @ RX(rng.uniform(40, 140)) @ RY(rng.uniform(-20, 20)) @ T(0, 0, -15)
        b.one(M, rng.uniform(3, 7), rng.uniform(16, 20), rng.uniform(26, 38))

    def ink(inner):
        for i in range(17):
            y = -78 + 9.6 * i + rng.uniform(-4, 4)
            z1 = 234 - abs(y) * 0.5
            L = rng.uniform(60, 200) * (1 - abs(y) / 160)
            pts = [(12.5, y, z1), (14.5, y + rng.uniform(-3, 3), z1 - L * 0.4), (13, y + rng.uniform(-6, 6), max(14, z1 - L))]
            w = rng.uniform(1.6, 3.6)
            inner.tube(np.array([tuple(p) for p in curve(pts, 40)]), [w * 1.4, w, w * 0.7, w * 0.8, w * 1.6], 12, rough=0.06)
        inner.tube(np.array([(10, -80, 236), (13, -20, 238), (13, 30, 238), (10, 82, 236)]), [2, 5, 5.4, 2], 14, rough=0.1)
        for i in range(8):
            y = rng.uniform(-80, 80)
            inner.tube(np.array([(11, y - 9, 20.5), (13, y, 21), (11, y + 9, 20.5)]), [2, 4.4, 2], 12, rough=0.1)
    h.fused(ink, 1.0, "Ink", 2, 1.0, bend=clip_box((-20, -199, 0), (19.6, 199, 320)))
    for i in range(9):
        sheet_of_paper(h, T(rng.uniform(12, 15), rng.uniform(-86, 86), rng.uniform(60, 220)) @ RY(rng.uniform(60, 86)) @ RZ(rng.uniform(-40, 40)), 24, 17, 1.2, i)


def roll(h, M, r, L, seed, tie=True, open_=0.7):
    """A rolled chart: a real spiral of paper with a ribbon and turned ends."""
    n, turns = 64, 3.2
    a = np.linspace(0, TAU * turns, n)
    q = r * (0.42 + 0.58 * a / a[-1])
    V, F = [], []
    zs = np.linspace(-L / 2, L / 2, 9)
    for side in (0.0, -0.35):
        for z in zs:
            V.append(np.stack([np.cos(a) * (q + side), np.sin(a) * (q + side), np.full(n, z) + 0.5 * math.sin(seed) * a / a[-1]], -1))
    V = np.concatenate(V)
    m = len(zs)
    for i in range(m - 1):
        for j in range(n - 1):
            F.append((i * n + j, i * n + j + 1, (i + 1) * n + j + 1, (i + 1) * n + j))
            o = m * n
            F.append((o + (i + 1) * n + j, o + (i + 1) * n + j + 1, o + i * n + j + 1, o + i * n + j))
    for j in range(n - 1):
        e, o = (m - 1) * n, m * n
        F.append((e + j, e + j + 1, o + e + j + 1, o + e + j))
        F.append((j + 1, j, o + j, o + j + 1))
    h.add(V, np.array(F), "Paper", None, 0.72 + 0.28 * np.tile(a / a[-1], 2 * m), 0, 0.6, M=M)
    if tie:
        h.k.lathe([(r * 0.98, -1.6), (r + 0.5, -1.4), (r + 0.5, 1.4), (r * 0.98, 1.6)], 28, M=M @ T(0, 0, L * 0.18), mat="Cloth" if int(seed) % 2 else "Rust", closed=True)


def alt_scrolls(h):
    """Pigeonholes on the slant, full of rolled charts; a lamp in some."""
    h.sill = "Wood"
    h.k.box((3, 400, 290), (-18.5, 0, 145), c=0, sh=0.3, part=0.0, mat="Wood")
    board(h, (-20, -200, 0), (17.5, 200, 24), 1, rim=("-y", "+y"), r=2.4, part=0.0, res=1.8)
    h.field("x", -200, 200, 22, 288, 2.4, lambda U, W: dict(h=-16 + grain(np.stack([0 * U, U, W], -1), 3, 2), shade=0.55, part=0.0), "Wood")
    step = 400 / 6
    z0, top = 26.0, 284.0
    for i in range(-5, 8):
        for lean in (-1, 1):
            y = -200 + step * i
            a, b = np.array([0, y, z0]), np.array([0, y + lean * (top - z0), top])
            lo, hi = 0.0, 1.0
            for bound, sign in ((-200, 1), (200, -1)):
                fa, fb = (a[1] - bound) * sign, (b[1] - bound) * sign
                if fa < 0 and fb < 0:
                    lo, hi = 1.0, 0.0
                elif fa < 0:
                    lo = max(lo, fa / (fa - fb))
                elif fb < 0:
                    hi = min(hi, fa / (fa - fb))
            if hi - lo < 0.06:
                continue
            p, q = a + (b - a) * lo, a + (b - a) * hi
            L = float(np.linalg.norm(q - p))
            board(h, (-14 if lean > 0 else -13, -1.8, 0), (12.8 if lean > 0 else 11.6, 1.8, L), i * 3 + lean + 50, along=2, M=T(0, 0, 0) @ aim(tuple(q - p), tuple(p)) @ RZ(0), r=0.9, res=1.7, skip=("-z", "+z"))
    rng = np.random.default_rng(5)
    for r_ in range(1, 8):
        for col in range(-1, 7):
            y = -200 + step * (col + (0.5 if r_ % 2 == 0 else 0.0))
            z = z0 + step * 0.5 * r_
            if not (z0 + 20 < z < top - 22) or not -180 < y < 180:
                continue
            q = rng.random()
            if q < 0.13:
                h.k.ball(17, (3, y, z), 32, 20, mat="Amber", sh=0.8)
                for a in range(0, 180, 30):
                    h.k.sweep([(3 + 9.6 * math.sin(t) * math.cos(math.radians(a)), y + 9.6 * math.sin(t) * math.sin(math.radians(a)), z + 9.6 * math.cos(t)) for t in np.linspace(0, TAU, 40)], 0.55, 8, mat="Brass")
                h.k.lathe([(4, 9), (4.4, 10), (1.2, 12), (1.0, 16)], 20, (3, y, z), mat="Brass")
                continue
            spots = ((0, -13.5), (-8.6, -4), (8.6, -4), (0, 5)) if q > 0.3 else ((0, -13), (0, 3))
            for n, (dy, dz) in enumerate(spots):
                if rng.random() < 0.14:
                    continue
                roll(h, T(rng.uniform(-1, 5), y + dy + rng.uniform(-1, 1), z + dz) @ RY(90) @ RZ(rng.uniform(0, 360)), rng.uniform(5.2, 7.2), rng.uniform(22, 27), rng.integers(99), n % 2 == 0)
    cornice(h, 9)
    h.grow = grow()


def alt_map(h):
    """One map as large as the wall, its land pressed up out of the paper, its seas drawn with fine waves."""
    h.sill = "Wood"
    h.k.box((3, 400, 290), (-18.5, 0, 145), c=0, sh=0.3, part=0.0, mat="Wood")
    board(h, (-20, -200, 0), (17.5, 200, 24), 1, rim=("-y", "+y"), r=2.4, part=0.0, res=1.8)

    def carta(U, W):
        P = np.stack([U, W], -1)
        still = still_of(U, 34)
        d = d_box(U, W, 182, 122, 3, 0, 154) + 3 * fbm(P, 20, 4) * (np.abs(d_box(U, W, 182, 122, 3, 0, 154)) < 14)
        on = d < 0
        land = fbm(P * np.array([1, 1.1]), 120, 31, 6, 0.52) + 0.14 - 0.0000060 * (U ** 2) * 1.2
        coast = sm(0.015, 0.05, land)
        H = -7 + 3.0 * coast + 9 * np.clip(land - 0.05, 0, 1) ** 1.2 * 2.2
        peaks = np.clip(land - 0.22, 0, 1) * 14 * np.abs(facets(P, 9, 6, 0.6, False))
        H = H + peaks
        contour = np.abs(((land * 16) % 1) - 0.5) * 2
        H = H - 0.6 * sm(0.80, 0.97, contour) * (land > 0.05)
        sea = np.sin((W + 2.0 * np.sin(U * 0.24)) * 1.15)
        near = np.exp(-np.clip(-land, 0, 1) * 13)
        H = H + 0.45 * sea * (land < 0.0) * near
        fold = np.minimum(np.abs((U + 200) % 80 - 40), np.abs((W - 34) % 60 - 30))
        H = H - 1.6 * np.exp(-(fold / 1.6) ** 2) + 1.2 * pn(P, 50, 9)
        rose = star(U - 128, W - 76, 8, 7, 27, 0.0) + 0.7 * star(U - 128, W - 76, 16, 5, 16, 0.2)
        ring_ = np.abs(np.hypot(U - 128, W - 76) - 21) < 1.0
        inked = ((np.abs(land - 0.018) < 0.007) | ring_) & on
        gold = (rose > 0) & on
        H = np.where(gold, -5 + 2.6 * rose, H)
        back = -14 + grain(np.stack([0 * U, U, W], -1), 5, 1)
        tear = np.hypot(U + 176, W - 262) + 12 * fbm(P, 24, 3) < 34
        on = on & ~tear
        H = np.where(on, H - 1.0 * sm(-5, 0, d), back)
        mat = np.where(on, np.where(inked, h.slot("Ink"), np.where(gold, h.slot("Brass"), 0)), h.slot("Wood"))
        return dict(h=H, mat=mat, part=np.where(on, 0.3, 0.0), shade=np.where(on, 0.72 + 0.20 * coast + 0.08 * sea * near, 0.6))
    h.field("x", -200, 200, 22, 288, 1.2, carta, "Paper")
    for y in (-196.5, 196.5):
        board(h, (-16, y - 3.5, 24), (13, y + 3.5, 286), int(y), along=2, r=1.4, part=0.0, rim=("-y",) if y < 0 else ("+y",))
    for z in (28, 281):
        board(h, (-12, -193, z - 4), (4, 193, z + 4), int(z), r=1.6)
    k = h.k
    pins = [(-120, 214), (-64, 172), (-10, 200), (44, 150), (96, 196), (150, 232)]
    k.sweep(curve([(5 + 1.5 * (i % 2), y, z) for i, (y, z) in enumerate(pins)], 60), 0.55, 8, mat="Rust")
    for i, (y, z) in enumerate(pins):
        k.lathe([(0.5, -6), (0.5, 3), (2.4, 4), (2.8, 6), (1.6, 8), (0, 8.4)], 18, M=T(0, y, z) @ RY(90), mat="Brass" if i % 2 else "Amber")
    arm = T(11, -30, 262) @ RX(24)                            # a pair of dividers left hanging
    for s in (-1, 1):
        k.sweep([(0, 0, 0), (0.5, s * 13, -44), (0, s * 20, -92)], [2.6, 2.2, 0.5], 14, M=arm, mat="Brass")
    k.lathe([(0, -3), (5, -2.6), (5, 2.6), (0, 3)], 32, M=arm @ RY(90), mat="Brass", ang=40)
    k.torus(5, 1.2, M=arm @ T(0, 0, 9) @ RY(90), seg=40, sides=12, mat="Brass")
    for s in (-1, 1):
        k.lathe([(5, 0), (6, 1), (6, 3), (3, 5), (2, 12), (5, 16), (7, 19), (7, 24), (5, 28), (0, 29)], 32, (11, s * 178, 26), mat="Brass", ang=50)
        k.ball(9, (11, s * 178, 60), 28, 18, mat="Amber")
    cornice(h, 9)
    h.grow = grow(70)


def alt_press(h):
    """Type: thousands of cut letters in their frames, a galley that burst, and drying sheets on a line above."""
    h.sill = "Wood"
    h.k.box((3, 400, 290), (-18.5, 0, 145), c=0, sh=0.3, part=0.0, mat="Wood")
    board(h, (-20, -200, 0), (17.5, 200, 24), 1, rim=("-y", "+y"), r=2.4, part=0.0, res=1.8)
    h.field("x", -200, 200, 22, 288, 2.4, lambda U, W: dict(h=-15 + grain(np.stack([0 * U, U, W], -1), 3, 2), shade=0.55, part=0.0), "Wood")
    rng = np.random.default_rng(6)

    def glyph(u, v, own):
        """Invented signs: two or three strokes and a dot chosen by the block's numbers. u, v from -1 to 1."""
        k = np.floor(own * 6)
        d = np.minimum(np.abs(u - (k[..., 0] - 2.5) * 0.18) + 9 * (np.abs(v) > 0.72), 9)
        d = np.where(k[..., 1] < 2, np.minimum(d, np.abs(np.hypot(u, v) - 0.55)), d)
        d = np.where((k[..., 1] >= 2) & (k[..., 1] < 4), np.minimum(d, np.abs(v - (k[..., 2] - 2.5) * 0.2) + 9 * (np.abs(u) > 0.66)), d)
        d = np.where(k[..., 1] >= 4, np.minimum(d, np.abs(u * 0.8 + v * np.where(k[..., 3] > 2, 1, -1)) + 9 * (np.abs(v) > 0.7)), d)
        return np.where(k[..., 3] == 5, np.minimum(d, np.hypot(u - 0.5, v + 0.5) - 0.14), d)
    for i, (y, z, w, t, cell) in enumerate(((-136, 104, 112, 138, 15), (0, 82, 124, 96, 11), (0, 186, 124, 90, 21), (136, 104, 112, 138, 13))):
        def fn(U, W, y=y, z=z, w=w, t=t, cell=cell, i=i):
            P = np.stack([U, W], -1)
            r = np.floor((W - z + 300) / cell).astype(int)
            shift = hc.nhash(r, 0 * r, 0 * r, i + 3) * cell
            c = np.floor((U - y + 300 + shift) / cell).astype(int)
            u, v = ((U - y + 300 + shift) / cell % 1) * 2 - 1, ((W - z + 300) / cell % 1) * 2 - 1
            own = np.stack([hc.nhash(c, r, 0 * r, s + i * 9) for s in range(4)], -1)
            gap = np.minimum(1 - np.abs(u), 1 - np.abs(v)) * cell / 2
            lost = (np.hypot(U - y - w * 0.18, W - z - t * 0.2) + 14 * pn(P, 22, i) < 25) & (i in (0, 3))
            g = glyph(u, -v, own)
            H = -2 + 2.6 * own[..., 0] - 2.6 * sm(1.0, 0, gap) + 2.6 * sm(0.20, 0.10, g) * sm(0.4, 1.2, gap)
            H = np.where(lost, -13.5, H)
            on = sm(0.2, 0.12, g) > 0.5
            return dict(h=H, mat=np.where(lost, h.slot("Ink"), np.where(on & (own[..., 2] > 0.35), h.slot("Ink"), np.where(own[..., 1] > 0.55, h.slot("Steel"), h.slot("Wood")))), part=own[..., 3], shade=0.7 + 0.3 * sm(0, 1.5, gap))
        h.field("x", y - w / 2, y + w / 2, z - t / 2, z + t / 2, 0.95, fn, "Steel")
        for s in (-1, 1):
            board(h, (-14, y + s * (w / 2 + 3) - 3, z - t / 2 - 6), (6, y + s * (w / 2 + 3) + 3, z + t / 2 + 6), i * 7 + s, along=2, r=1.2)
            board(h, (-14, y - w / 2, z + s * (t / 2 + 3) - 3), (6, y + w / 2, z + s * (t / 2 + 3) + 3), i * 7 + s + 40, along=1, r=1.2)
            for q in (-1, 1):
                h.k.rivet((6.2, y + s * (w / 2 + 3), z + q * (t / 2 + 1)), (1, 0, 0), 2.2, mat="Brass", seg=16)
    h.k.sweep(curve([(11, -196, 278), (13, -60, 266), (13, 70, 267), (11, 196, 279)], 60), 0.6, 8, mat="Leather")
    for i in range(11):                                       # sheets hung up to dry
        y = -172 + 34.4 * i
        z = 272 - 8 * math.cos((y) / 196 * math.pi / 2)
        L = rng.uniform(26, 38)
        sheet_of_paper(h, T(14.5 + rng.uniform(-1, 1), y, z - L / 2) @ RY(90) @ RZ(rng.uniform(-3, 3)), L, 27, 1.5, i, shade=rng.uniform(0.84, 1.0))
        h.k.box((2.6, 2.4, 6), (14, y, z), c=0.4, mat="Wood")
    for i in range(60):                                       # letters on the ledge
        s = rng.uniform(4, 8)
        h.k.box((s, s, s * 1.2), M=T(rng.uniform(8, 14), rng.choice((-120, 150)) + rng.normal(0, 26), 24 + s * 0.45) @ RZ(rng.uniform(0, 90)) @ RX(rng.choice((0, 90))), c=0.5, mat="Steel" if i % 3 else "Wood", sh=rng.uniform(0.75, 1))
    for y, r in ((-20, 13), (34, 11)):                        # ink rollers
        h.k.tube(r * 0.5, 40, M=T(11, y + 20, 30 + r * 0.3) @ RX(90), seg=36, c=0.8, mat="Ink")
        h.k.sweep(curve([(11, y - 24, 32), (15, y - 24, 44), (15, y, 50), (15, y + 24, 44), (11, y + 24, 32)], 30), 1.0, 10, mat="Brass")
    cornice(h, 9)
    h.grow = grow(70)


# ---------------------------------------------------------------- Low walls, pillars

def cabinet(h, seed, out=0.14, gone=()):
    h.sill = "Wood"
    board(h, (-19, -200, 0), (19, 200, 8), seed, rim=("-y", "+y"), r=1.6, part=0.0, res=1.8, skip=("-z",))
    h.k.box((29, 398, 42), (0, 0, 28), c=0, sh=0.5, part=0.0)
    rng = np.random.default_rng(seed)
    for f in (-1, 1):
        for i in range(12):
            for j in range(2):
                y, z = -183.3 + 33.33 * i, 18.6 + 20 * j
                if (f, i, j) in gone:
                    h.k.box((1, 28, 15), (f * 14.4, y, z), c=0, mat="Ink", sh=0.4)
                    continue
                o = rng.uniform(1.0, 3.0) if rng.random() < out else 0.0

                def front(X, N, y=y, z=z, f=f):
                    d = d_box(X[:, 1] - y, X[:, 2] - z, 13, 6.6, 1)
                    return (N[:, 0] * f > 0.8) * (-1.0 * sm(0.8, -0.8, d) + 0.9 * sm(-1.6, -3.0, d))
                a, b = (12, 16.6 + o * 0.7) if f > 0 else (-16.6 - o * 0.7, -12)
                board(h, (a, y - 15.7, z - 9.2), (b, y + 15.7, z + 9.2), seed + i * 2 + j * 31 + f, along=1, carve=front, res=1.6, r=0.9)
                m = T(f * (16.4 + o * 0.7), y, z) @ RY(90 * f)
                h.k.lathe([(1.4, 0), (0.9, 1), (2.0, 1.8), (1.5, 2.8), (0, 3.1)], 16, M=m @ T(3.2, 0, 0), mat="Brass", ang=50)
                sheet_of_paper(h, m @ T(-3.4, 0, 0.1), 5, 12, 0.12, i + j, nu=3, nv=5)


def cabinet_top(h, seed, joints=(-66, 66)):
    ys = [-200, *joints, 200]
    for i, (a, b) in enumerate(zip(ys, ys[1:])):
        board(h, (-20, a + (0.4 if i else 0), 50), (20, b - (0.4 if i < len(ys) - 2 else 0), 57), seed + i, rim=(("-y",) if i == 0 else ()) + (("+y",) if i == len(ys) - 2 else ()), r=2.2, res=1.6)
    h.grow = lambda P: 0.7 * (1 - sm(0, 40, P[:, 2] + 12 * pn(P, 30, 3))) * sm(-0.3, 0.2, pn(P, 30, 5)) + 0.2 * sm(0.1, 0.5, pn(P, 50, 6))


def low_cards(h):
    cabinet(h, 41)
    cabinet_top(h, 42)
    k = h.k
    for s in (-1, 1):                                         # a brass edge, and between it what the last keeper left lying
        k.box((2.2, 400, 2.4), (s * 16.6, 0, 57), c=0.6, mat="Brass", part=0.0)
        for y in np.arange(-187.5, 200, 25):
            k.rivet((s * 16.6, y, 58.2), r=1.0, mat="Steel", seg=10)
    open_book(h, T(1, -118, 56.6) @ RZ(84) @ SC(0.62, 0.62, 0.8), 19, 27, 3)
    open_book(h, T(-2, 96, 56.6) @ RZ(-102) @ SC(0.62, 0.62, 0.8), 19, 27, 4)
    b, rng = Books(h, 9), np.random.default_rng(12)
    for y in (-52, 24, 150, -170):
        b.one(T(rng.uniform(5, 9), y, 58.2) @ RZ(rng.uniform(-24, 24)) @ RX(90) @ T(0, 0, -10), 2.7, 15, 20)
    for i in range(13):
        sheet_of_paper(h, T(rng.uniform(-5, 5), -180 + 29 * i + rng.uniform(-8, 8), 56.9 + 0.1 * (i % 3)) @ RZ(rng.uniform(0, 360)), 13, 18, 0.25, i, nu=8, nv=10, shade=rng.uniform(0.75, 1))


def low_books(h):
    """The top came off long ago, and people have put books where it was."""
    cabinet(h, 43, 0.2, gone=((1, 4, 1), (-1, 7, 0)))
    b = Books(h, 5)
    board(h, (-18, -200, 48.5), (18, -168, 52), 3, rim=("-y",), r=1.2)
    board(h, (-18, 168, 48.5), (18, 200, 52), 4, rim=("+y",), r=1.2)
    board(h, (-18, -168, 48.5), (18, 168, 50.5), 5, r=0.8)
    rng = np.random.default_rng(8)
    y = -162
    while y < 158:
        L, z = rng.uniform(24, 32), 50.5
        for _ in range(3):
            t = rng.uniform(2.8, 4.4)
            if z + t > 59.6:
                break
            b.one(T(rng.uniform(8, 12), y + L / 2, z + t / 2) @ RZ(rng.uniform(-16, 16)) @ RX(90) @ T(0, 0, -L / 2), t, 21, L * rng.uniform(0.86, 1.0))
            z += t
        y += L + rng.uniform(1, 8)
    h.grow = lambda P: 0.6 * (1 - sm(0, 40, P[:, 2] + 12 * pn(P, 30, 3)))


def low_vats(h):
    """Ink standing in a trough, still black and bright."""
    h.sill = "Wood"
    rng = np.random.default_rng(4)
    for i in range(16):
        y = -187.5 + 25 * i
        for s in (-1, 1):
            a, b = (13.5, 19) if s > 0 else (-19, -13.5)
            board(h, (a, y - 12.2, 0), (b, y + 12.2, 53 + rng.uniform(-2.0, 1.5)), i * 3 + s, along=2, r=1.4, rim=(("-y",) if i == 0 else ()) + (("+y",) if i == 15 else ()), res=1.5, skip=("-z",))
    h.k.box((28, 398, 40), (0, 0, 20), c=0, sh=0.4, part=0.0, mat="Wood")
    h.field("z", -14, 14, -200, 200, 1.5, lambda U, V: dict(h=48 + 0.5 * fbm(np.stack([U, V], -1), 26, 3) * still_of(V), shade=1.0), "Ink")
    for z in (12, 42):
        for s in (-1, 1):
            h.k.box((1.2, 400, 4.4), (s * 19.2, 0, z), c=0.4, mat="Brass", part=0.0)
            for y in np.arange(-187.5, 200, 25):
                h.k.rivet((s * 19.6, y, z), (s, 0, 0), 1.5, mat="Brass", seg=12)

    def runs(inner):
        for i in range(12):
            y, s = rng.uniform(-180, 180), rng.choice((-1, 1))
            L = rng.uniform(14, 44)
            inner.tube(np.array([(s * 12, y, 49), (s * 17, y, 54), (s * 19.2, y, 50), (s * 19.4, y + 1, 50 - L)]), [2.4, 2.6, 2.0, 1.6], 10, rough=0.08)
    h.fused(runs, 0.9, "Ink", 2, bend=clip_box((-20, -199, 0), (20, 199, 60)))
    for y in (-120, 10, 130):
        h.k.sweep([(-3, y, 46), (4, y + 8, 60)], 1.3, 10, mat="Wood")
    h.grow = lambda P: 0.5 * (1 - sm(0, 30, P[:, 2] + 12 * pn(P, 30, 3)))


def pillar_foot(h, seed):
    capital(h, "Brass", 5, 0.66, 1.4, studs=10, middle="Ink")
    for z0, z1, m in ((0, 16, "Slate"), (302, 318.2, "Wood")):
        h.stone((-45, -45, z0), (45, 45, z1), 1.8, r=2.6, rough=0.9 if m == "Slate" else 0.3, bites=1.4, corners=1.2, split=0.8 if m == "Slate" else 0, crack=0.3 if m == "Slate" else 0, skip=("-z",), mat=m, seed=seed + z0, carve=None if m == "Slate" else (lambda X, N: grain(X, 5, 1)), bend=lambda X: halls.octagon(X, 45, 14))
    h.grow = lambda P: 0.85 * (1 - sm(0, 120, P[:, 2] + 26 * pn(P, 34, 3))) * sm(-0.3, 0.2, pn(P, 30, 5)) + 0.2 * sm(0.1, 0.5, pn(P, 50, 6))


def pillar_rope(h):
    pillar_foot(h, 51)
    zs = np.array([16, 19, 24, 30, 36, 40, 45, 50, 60, 232, 240, 250, 258, 270, 288, 302.0])
    rs = np.array([40, 42, 41, 35, 32.5, 36, 36, 30, 28, 28, 31, 31, 28, 29, 35, 41.0])

    def radius(a, z):
        P = np.stack([np.cos(a) * 28, np.sin(a) * 28, z], -1)
        on = sm(52, 62, z) * sm(236, 228, z)
        t = 4 * a + (z - 50) * 0.118
        rope = np.abs(np.cos(t / 2)) ** 0.7
        strand = 0.7 * np.sin(t * 5 + z * 0.5) * rope
        groove = np.exp(-(np.cos(t / 2) / 0.13) ** 2)
        P2 = np.stack([a * 28, z * 0.12, 0 * z], -1)
        return np.interp(z, zs, rs) + on * (6.4 * rope - 4 + strand) + 0.36 * fbm(P2, 3.4, 4) - 2.2 * cracks(np.stack([a * 28, z * 0.25], -1), 28, 5, 1.0, 0.4) - 5 * np.clip(fbm(P, 22, 6, 3) - 0.2, 0, 1)
    h.drum(radius, 16, 302, 190, 230, mat="Wood", shade=lambda P: 0.70 + 0.30 * sm(24, 30, np.hypot(P[:, 0], P[:, 1])))
    for q in range(4):                                        # brass wire in the grooves
        t = np.linspace(0, 1, 90)
        z = 58 + 174 * t
        a = (math.pi + TAU * q - (z - 50) * 0.118) / 4
        h.k.sweep([(math.cos(b) * 25.4, math.sin(b) * 25.4, c) for b, c in zip(a, z)], 1.1, 10, mat="Brass")
    for z in (56, 246):
        h.k.lathe([(29, -7), (33.4, -6), (34, -4.6), (34, -1.6), (33, -0.6), (33, 0.6), (34, 1.6), (34, 4.6), (33.4, 6), (29, 7)], 96, (0, 0, z), mat="Brass", ang=35)
        for i in range(16):
            h.k.rivet(polar(34, 22.5 * i, z + 3), polar(1, 22.5 * i), 1.5, mat="Brass", seg=12)
    for ring, (z, r1, r2) in enumerate(((258, 30, 41), (276, 34, 43.5))):
        for i in range(12):
            a = 30 * i + 15 * ring
            c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
            pts = [(c * r1, s * r1, z), (c * (r1 + 4), s * (r1 + 4), z + 12), (c * r2, s * r2, z + 22), (c * (r2 + 0.6), s * (r2 + 0.6), z + 19)]
            h.blade(pts, [5, 7.4, 6.4, 1.4], "Wood", 6, 26, 0.08, 1.2, side=(-s, c, 0), thick=1.6, seed=i, spine=1.6, teeth=0.18)


def pillar_books(h):
    """A column nobody planned: books, stacked by generations of keepers until the stack held up the roof."""
    pillar_foot(h, 52)
    b = Books(h, 7)
    rng = np.random.default_rng(6)
    z, turn = 16.0, 0.0
    while z < 300:
        t = min(rng.uniform(5.5, 11), 302 - z)
        if t < 3:
            break
        turn += rng.uniform(-24, 34)
        for q in range(2):                                    # two side by side, their backs outward
            M = T(rng.uniform(-1.5, 1.5), rng.uniform(-1.5, 1.5), z + t / 2) @ RZ(turn + 180 * q) @ T(27 + rng.uniform(-2, 1.5), 0, 0) @ RX(90) @ T(0, 0, -25)
            b.one(M, t, 26.5, 50 + rng.uniform(-4, 2))
        z += t
    for a in (30, 150, 270):                                  # cords that hold it
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        h.k.sweep(curve([(c * 40, s * 40, 18), (c * 36.5, s * 36.5, 100), (c * 37.4, s * 37.4, 200), (c * 40, s * 40, 302)], 60), 1.2, 10, mat="Leather")
    for i in range(7):
        z = 40 + 36 * i
        a = rng.uniform(0, 360)
        sheet_of_paper(h, RZ(a) @ T(37.5, 0, z) @ RY(68) @ RZ(rng.uniform(-20, 20)), 20, 14, 1.0, i)
    for z in (110, 214):
        h.k.lathe([(36, -1.6), (38, -1.4), (38, 1.4), (36, 1.6)], 80, (0, 0, z), mat="Brass", closed=True)


# ---------------------------------------------------------------- Floors

def boards(U, V, seed, wide=20.0, sink=1.0):
    """Long boards along X with staggered ends: height, number, inside. Calm at the tile's rim."""
    P = np.stack([U, V], -1)
    still = halls.tile_calm(U, V, 28)
    r = np.floor((V + 200) / wide).astype(int)
    cut = (hc.nhash(r, 0 * r, 0 * r, seed) - 0.5) * 220       # where the board of this row is cut
    side = U > cut
    num = r * 2 + side
    own = np.stack([hc.nhash(num, 0 * r, 0 * r, seed + s) for s in (1, 2, 3)], -1)
    v = (V + 200) % wide
    nib = np.clip(fbm(np.stack([U * 0.3, V], -1), 9, seed + 7, 2) - 0.12, 0, 1) * 6 * still
    inside = np.minimum(np.minimum(v, wide - v) - 0.35, np.abs(U - cut) - 0.35) - nib
    fib = grain(np.stack([U, V + num * 37.0, 0 * U], -1), seed, 0)
    cup = 0.9 * ((v / wide - 0.5) * 2) ** 2 * (own[..., 0] - 0.3)
    H = -0.7 - sink * own[..., 1] * still + (cup + fib * 1.0) * still - 2.4 * sm(1.3, 0, inside)
    ends = np.minimum(np.abs(np.abs(U - cut) - 6), 99)
    nail = np.hypot(np.minimum(ends, np.abs(np.abs(U) - 194)), np.abs(np.abs(v - wide / 2) - wide * 0.27)) < 1.1
    return np.where(inside < 0, -4.6, H - 0.5 * nail), num, inside, own, nail, still


def ink_floor(h, seed, extra=None, res=1.4, wide=20.0, sink=1.0):
    halls.slab_under(h, "Wood")

    def fn(U, V):
        H, num, inside, own, nail, still = boards(U, V, seed, wide, sink)
        P = np.stack([U, V], -1)
        gap = inside < 0
        out = dict(h=H, mat=np.where(gap, h.slot("Ink"), np.where(nail, h.slot("Steel"), h.slot("Wood"))), part=np.where(gap | (still < 0.05), 0.0, 0.03 + 0.94 * own[..., 2]), shade=np.where(gap, 0.6, 0.78 + 0.22 * own[..., 1]))
        out["h"] = np.where(gap, -4.2, H)
        if extra:
            extra(U, V, out, P, still)
        out["h"] = np.minimum(out["h"], 2.2)
        return out
    return h.field("z", -200, 200, -200, 200, res, fn)


def spill(cx, cy, r, seed):
    """Ink that lies in a pool with fingers along the joints. Changes a floor's dict."""
    def change(h, U, V, out, P, still):
        d = np.hypot(U - cx, (V - cy) * 1.3) + 26 * fbm(P, 60, seed) + 5 * pn(P, 15, seed + 1) - r
        level = -1.0 + 0.55 * sm(3, -4, d)
        wet = (d < 0) & (out["h"] < level + 0.15)
        wet |= (d < -8)
        out["h"] = np.where(wet, level, out["h"])
        out["mat"] = np.where(wet, h.slot("Ink"), out["mat"])
        out["shade"] = np.where(wet, 1.0, out["shade"] * (1 - 0.35 * sm(14, 0, d)))
        out["part"] = np.where(wet, 0.0, out["part"])
    return change


def floor_boards(h):
    pool = spill(-58, 66, 40, 4)
    height = ink_floor(h, 61, lambda U, V, out, P, still: pool(h, U, V, out, P, still))
    for i, (x, y, a, w, L) in enumerate(((70, -60, 28, 28, 39), (-96, -104, -50, 25, 34), (118, 96, 80, 22, 30))):
        z = float(height(np.array(x), np.array(y)))
        sheet_of_paper(h, T(x, y, max(z, -0.8) + 0.2) @ RZ(a), w, L, 0.5, i, nu=18, nv=24)
    halls.loose(h, height, 6, 8, (2, 4), ("Wood", "Shell"))
    h.grow = lambda P: 0.35 * sm(0.0, 0.5, pn(P, 80, 4)) + 0.3 * (P[:, 2] < -2)


def open_book(h, M, w, L, seed):
    rng = np.random.default_rng(seed)
    for s in (-1, 1):
        for q in range(5):
            n = 14
            u, v = np.meshgrid(np.linspace(0, 1, n + 1), np.linspace(-0.5, 0.5, 9), indexing="ij")
            lift = (2.6 - 0.42 * q) * np.sin(np.clip(u * 1.15, 0, 1) * math.pi) ** 0.8 + 0.5 * (1 - u) + 0.25 * (4 - q)
            P = np.stack([s * u * w * (1 - 0.02 * q), v * L, lift + 0.2], -1).reshape(-1, 3)
            i, j = np.meshgrid(np.arange(n), np.arange(8), indexing="ij")
            f = np.stack([i * 9 + j, (i + 1) * 9 + j, (i + 1) * 9 + j + 1, i * 9 + j + 1], -1).reshape(-1, 4)
            f = f if s > 0 else f[:, ::-1]
            k = len(P)
            h.add(np.concatenate([P + (0, 0, 0.1), P - (0, 0, 0.1)]), np.concatenate([f, f[:, ::-1] + k]), "Paper", None, 0.95 - 0.04 * q, 0, 0.4, M=M)
        h.k.box((w + 1.6, L + 2, 0.6), M=M @ T(s * (w + 1.6) / 2, 0, 0.3), c=0.2, mat="Leather")


def floor_pages(h):
    """Years of fallen pages over the same boards."""
    halls.slab_under(h, "Wood")
    h.slot("Paper")
    height = ink_floor(h, 62, None, 1.8, sink=1.6)
    rng = np.random.default_rng(9)
    for i in range(96):
        q = 168 * math.sqrt((i + 0.4) / 96)
        p = polar(q, 137.5 * i + rng.uniform(-12, 12))
        x, y = np.clip(p[0] * 1.12, -168, 168), np.clip(p[1] * 1.12, -168, 168)
        s = rng.uniform(0.7, 1.15)
        z = float(height(np.array(x), np.array(y)))
        sheet_of_paper(h, T(x, y, max(z, -1.2) + 0.15 + 0.28 * (i % 6)) @ RZ(rng.uniform(0, 360)) @ RX(rng.uniform(-1.2, 1.2)), 28 * s, 39 * s, rng.uniform(0.2, 0.75), i, shade=rng.uniform(0.76, 1.0), nu=14, nv=18)
    open_book(h, T(38, 52, 0.0) @ RZ(35), 19, 27, 1)
    open_book(h, T(-92, -48, -0.2) @ RZ(-70), 17, 24, 2)
    h.grow = lambda P: 0.3 * sm(0.1, 0.5, pn(P, 80, 4))


def floor_aisle(h):
    """The aisle: a worn runner on cross boards, a channel of ink at each side under brass clamps."""
    halls.slab_under(h, "Wood")

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = sm(0, 28, 200 - np.abs(U))
        H, num, inside, own, nail, _ = boards(V, U, 63, 20.0, 0.8)
        gap = inside < 0
        mat = np.where(gap, h.slot("Ink"), 0)
        part, shade = np.where(gap, 0, 0.03 + 0.94 * own[..., 2]), np.where(gap, 0.6, 0.78 + 0.22 * own[..., 1])
        av = np.abs(V)
        # The cloth: woven, a border, holes where the wood looks through.
        edge = 59 + 1.6 * fbm(P, 16, 3) * still
        hole = fbm(P * np.array([0.6, 1.0]), 44, 5, 4) * still > 0.30
        cloth = (av < edge) & ~hole
        weave = 0.22 * np.sin(U * 2.6) * np.sin(V * 2.6)
        fold = 0.9 * np.clip(pn(np.stack([U * 0.4, V * 1.8], -1), 30, 6), 0, 1) * still
        u = (U + 200) % 40 - 20
        dia = np.abs(u) * 0.8 + np.abs(av - 24) * 0.8
        lozenge = (np.abs(dia - 12) < 1.7) | (dia < 5)
        border = np.abs(av - 50) < 2.6
        gold = (lozenge | border) & (pn(P, 40, 8) < 0.34)
        H = np.where(cloth, 0.55 + weave + fold + 0.35 * gold, H)
        mat = np.where(cloth, np.where(gold, h.slot("Linen"), h.slot("Cloth")), mat)
        part, shade = np.where(cloth, 0.0, part), np.where(cloth, 0.86 + 0.14 * gold, shade)
        # Kerbs and channels.
        kerb = (av > 131) & (av < 140)
        H = np.where(kerb, 0.6 - 1.6 * sm(1.4, 0, np.minimum(av - 131, 140 - av)) + grain(np.stack([U, V, 0 * U], -1), 5, 0) * still, H)
        chan = (av >= 140) & (av < 179)
        H = np.where(chan, -4.6 + 0.5 * fbm(P, 30, 7) * still, H)
        out_ = av >= 179
        H = np.where(out_, -0.2 - 1.6 * sm(1.4, 0, av - 179) + grain(np.stack([U, V, 0 * U], -1), 6, 0) * still, H)
        mat = np.where(kerb | out_, 0, np.where(chan, h.slot("Ink"), mat))
        part = np.where(kerb | chan | out_, 0.0, part)
        shade = np.where(kerb | out_, 0.92, np.where(chan, 1.0, shade))
        return dict(h=np.minimum(H, 2.2), mat=mat, part=part * (still > 0.05), shade=shade)
    h.field("z", -200, 200, -200, 200, 1.35, fn)
    for s in (-1, 1):
        for x in (-150, -50, 50, 150):
            h.k.sweep(curve([(x, s * 136, 0.2), (x, s * 159, 1.0), (x, s * 183, 0.2)], 20), 1.0, section=[(-0.7, -3), (0.6, -3), (0.9, -2), (0.9, 2), (0.6, 3), (-0.7, 3)], up=(1, 0, 0), mat="Brass", ang=30)
            for q in (136, 183):
                h.k.rivet((x, s * q, 0.7), r=1.8, mat="Brass", seg=14)
    h.grow = lambda P: 0.25 * sm(0.1, 0.5, pn(P, 80, 4))


# ---------------------------------------------------------------- Landmark

def landmark(h):
    """The Long Sentence: a tower of books wound round a pen nine metres tall that is still writing; the ink runs down the stairs."""
    rng = np.random.default_rng(101)
    b = Books(h, 102)
    k = h.k
    for i in range(20):
        halls.polar_block(h, 200, 322, 18 * i, 18 * i + 18, 0, 34 - rng.uniform(0, 4), 5, i, r=4, rough=1.4, bites=1.4, corners=1.2, mat="Slate")
    # Book stairs: great folios laid in a rising ring, their backs outward.
    n = 46
    for i in range(n):
        t = i / n
        a = 360 * 2.35 * t
        r = lerp(250, 122, t)
        z = 34 + 470 * t ** 1.05
        for q in range(max(1, int(5 - 3 * t))):               # courses under each step
            th = rng.uniform(24, 34)
            zz = z - q * 30
            if zz < 30:
                break
            L = rng.uniform(112, 138) * lerp(1.0, 0.72, t)
            b.one(RZ(a + rng.uniform(-6, 6)) @ T(r + rng.uniform(-8, 6), 0, zz + th / 2) @ RX(90) @ T(0, 0, -L / 2), th, rng.uniform(92, 108) * lerp(1.0, 0.8, t), L)
    z = 34.0
    while z < 560:                                            # the core
        th = rng.uniform(24, 40)
        s = lerp(1.0, 0.62, z / 560)
        for q in range(4):
            b.one(RZ(90 * q + rng.uniform(-14, 14) + z) @ T(104 * s, 0, z + th / 2) @ RX(90) @ T(0, 0, -76 * s), th, 98 * s, 152 * s)
        z += th
    # The pen: a feather with a split nib, standing in the top of the stack.
    shaft = np.array([tuple(p) for p in curve([(26, -10, 520), (14, 0, 580), (-14, 16, 690), (-70, 44, 790), (-150, 70, 850)], 130)])
    h.tube(shaft, [7, 10, 9, 7, 4, 1.4], 24, "Bone", 0.02, 20)
    T1 = np.gradient(shaft, axis=0)
    T1 /= np.linalg.norm(T1, axis=1, keepdims=True)
    side = np.cross(T1, np.array([0.25, 0.9, 0.35]))
    side /= np.linalg.norm(side, axis=1, keepdims=True)
    for i in range(30, 128):                                  # barbs, in clumps with splits between
        t = (i - 30) / 98
        w = 82 * math.sin(math.pi * min(1, t * 0.92 + 0.10)) ** 0.7
        if i % 17 in (0, 1):
            continue
        for s in (-1, 1):
            q = shaft[i]
            d = side[i] * s
            L = w * (1.0 if s > 0 else 0.62) * (1 + 0.06 * math.sin(i * 1.7))
            pts = [q, q + d * L * 0.45 + T1[i] * L * 0.30, q + d * L + T1[i] * L * 0.80 + (0, 0, -0.06 * L)]
            h.blade([tuple(p) for p in pts], [4.2, 4.6, 0.6], "Linen" if t < 0.8 else "Cloth", 2, 12, 0.10, 1.0, side=tuple(T1[i]), thick=0.9, seed=i, spine=0.4, shade=0.82 + 0.18 * (i % 5) / 5)
    k.lathe([(0, 0), (2.4, 12), (8, 46), (13, 74), (12, 96), (10, 110)], 48, M=aim((-0.10, 0.12, 1), (36, -18, 424)), mat="Brass", ang=50)
    # Ink: from the nib over the steps, in strands that grow together.

    def ink(inner):
        for i in range(12):
            a0 = 330 + 9 * i
            t = np.linspace(0, 1, 90)
            z = 500 - (466 + 6 * (i % 2)) * t ** 0.9
            a = np.radians(a0 + 40 * pn(np.stack([t * 100, t * 0 + i * 7, t * 0], -1), 40, i) - 40 * t)
            r = np.interp(z, [30, 60, 200, 380, 500], [318, 262, 214, 150, 60])
            r = r + 6 * np.sin(z * 0.14 + i)
            inner.tube(np.stack([np.cos(a) * r, np.sin(a) * r, z], -1), [9, 7, 8, 7, 9, 12], 14, rough=0.08, scale=16)
        for i in range(9):
            a = math.radians(300 + 14 * i)
            inner.tube(np.array([(math.cos(a) * 200, math.sin(a) * 200, 37), (math.cos(a) * 262, math.sin(a) * 262, 39), (math.cos(a) * 322, math.sin(a) * 322, 35), (math.cos(a) * 326, math.sin(a) * 326, 4)]), [10, 15, 10, 9], 14, rough=0.1, scale=20)
    h.fused(ink, 2.6, "Ink", 2, bend=clip_box((-328, -328, 0), (328, 328, 858)))
    for i in range(26):                                       # pages that have never landed, held by threads of ink
        a, q = rng.uniform(0, TAU), rng.uniform(150, 262)
        z = rng.uniform(330, 640) - q * 0.5
        sheet_of_paper(h, T(math.cos(a) * q, math.sin(a) * q, z) @ RZ(rng.uniform(0, 360)) @ RX(rng.uniform(-50, 50)) @ RY(rng.uniform(-40, 40)), 44, 60, 6, i)
        k.sweep(curve([(math.cos(a) * q, math.sin(a) * q, z), (math.cos(a) * q * 0.8, math.sin(a) * q * 0.8, z - 30), (math.cos(a) * 90, math.sin(a) * 90, z - 10)], 20), 0.8, 7, mat="Ink")
    for i in range(12):                                       # candles on the steps
        t = (i + 0.5) / 12
        a = math.radians(360 * 2.35 * t)
        r = lerp(300, 150, t)
        z = 34 + 470 * t ** 1.05 + (24 if t > 0.06 else 0)
        H = 26 + 14 * (i % 3)
        k.lathe([(9, 0), (9.6, 4), (8, 10), (8, H - 2), (7, H), (0, H - 3)], 28, (math.cos(a) * (r - 34), math.sin(a) * (r - 34), z), mat="Shell", ang=60, lobe=lambda t, q: 1 + 0.06 * math.cos(5 * t))
        k.lathe([(0, 0), (3.6, 6), (2.6, 13), (0, 21)], 16, (math.cos(a) * (r - 34), math.sin(a) * (r - 34), z + H - 1), mat="Amber")
    h.grow = lambda P: 0.5 * (1 - sm(20, 160, P[:, 2] + 50 * pn(P, 80, 3)))


PIECES = {
    "SM_Ink_Wall_HD": (wall_stacks, 7400, 1024),
    "SM_Ink_Wall_HD2": (wall_owl, 7000, 1024),
    "SM_Ink_Wall_HD3": (wall_spill, 7400, 1024),
    "SM_Ink_WallAlt_HD": (alt_scrolls, 7400, 1024),
    "SM_Ink_WallAlt_HD2": (alt_map, 6000, 1024),
    "SM_Ink_WallAlt_HD3": (alt_press, 7000, 1024),
    "SM_Ink_WallLow_HD": (low_cards, 3400, 1024),
    "SM_Ink_WallLow_HD2": (low_books, 4000, 1024),
    "SM_Ink_WallLow_HD3": (low_vats, 3400, 1024),
    "SM_Ink_Pillar_HD": (pillar_rope, 4400, 1024),
    "SM_Ink_Pillar_HD2": (pillar_books, 5000, 1024),
    "SM_Ink_Floor_HD": (floor_boards, 3400, 1024),
    "SM_Ink_FloorAlt_HD": (floor_pages, 5000, 1024),
    "SM_Ink_FloorPath_HD": (floor_aisle, 3400, 1024),
    "SM_Ink_Landmark_HD": (landmark, 18000, 1024),
}
NEW = {"SM_Ink_Landmark": ((660, 660, 860), "Wood", "Off")}
