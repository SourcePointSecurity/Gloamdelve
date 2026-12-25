"""Bellglass Town in detail: setts, squares and lanes. Every floor joins every other of its kind: near the rim nothing moves."""
import numpy as np

from art4b_town_hd_core import *  # noqa: F401,F403
import kit_hd_core as hc

NX, NY = 10, 14                                               # setts along X, rows along Y


def calm(U, V, reach=30.0):
    return sm(0, reach, 200 - np.maximum(np.abs(U), np.abs(V)))


def sett_grid(U, V, x0, x1, y0, y1, nx, ny, still, seed, gap=1.6, off=0, jitter=1.0):
    """Which sett, how far inside it, its random numbers. Odd rows are shifted by half a stone and run on into the next tile."""
    P = np.stack([U, V], -1)
    dx, dy = (x1 - x0) / nx, (y1 - y0) / ny
    j = np.clip(np.floor((V - y0) / dy), 0, ny - 1).astype(int)
    odd = (j + off) % 2 == 1
    u = U + jitter * still * (1.1 * pn(P, 22, seed + 1) + 1.6 * (hc.nhash(j, j * 0, j * 0, seed + 2) - 0.5))
    v = V + jitter * still * 0.9 * pn(P, 24, seed + 3)
    q = (u - x0) / dx + np.where(odd, 0.5, 0.0)
    i = np.floor(q).astype(int)
    fu = (q - i) * dx
    left, right = fu, dx - fu
    first, last = odd & (i <= 0), odd & (i >= nx)
    if x0 <= -199:                                            # half a stone here, the other half on the next tile
        left = np.where(first, 1e3, left)
    if x1 >= 199:
        right = np.where(last, 1e3, right)
    fv = v - y0 - j * dy
    lo, hi = np.minimum(left, right), np.minimum(fv, dy - fv)
    deep = np.minimum(lo, hi)
    near = (lo < 6) & (hi < 6)
    deep = np.where(near, 6 - np.hypot(np.minimum(lo - 6, 0), np.minimum(hi - 6, 0)), deep) - gap / 2
    own = np.stack([hc.nhash(i, j, i * 0, seed + s) for s in (11, 12, 13, 14)], -1)
    rim = (x0 <= -199) & first | (x1 >= 199) & last
    mu = x0 + (i + 0.5 - np.where(odd, 0.5, 0)) * dx
    mv = y0 + (j + 0.5) * dy
    return i, j, deep, own, rim, mu, mv


def sett_height(U, V, still, seed, args, pillow=1.5, proud=0.8, joint=4.6, r=3.4, rough=0.45, chip=0.45, lone=None):
    i, j, deep, own, rim, mu, mv = args
    P = np.stack([U, V, own[..., 0] * 400], -1)
    d = deep - (np.clip(fbm(P, 12, seed + 5, 2) - 0.12, 0, 1) * 9 * chip) * still
    e = np.clip(d / r, 0, 1)
    top = -r * 0.8 * (1 - np.sqrt(np.clip(1 - (1 - e) ** 2, 0, 1))) + pillow * (sm(0, 13, d) - 0.85)
    top = top + ((own[..., 1] - 0.62) * 2 * proud + ((U - mu) * (own[..., 2] - 0.5) + (V - mv) * (own[..., 3] - 0.5)) * 0.045) * still
    top = top + rough * (facets(P, 9, seed + 6, 0.10) + 0.6 * fbm(P, 11, seed + 7, 3) - 1.2 * cracks(P, 46, seed + 8, 1.2, 0.22)) * still
    sand = -joint + 1.3 * fbm(np.stack([U, V], -1), 26, seed + 9, 3) * still
    open_ = sm(0.9, -0.5, d)
    return mix(top, np.minimum(sand, top), open_), open_, own, np.where(rim, 0.0, 0.05 + 0.9 * own[..., 0])


def under(h, mat="Slate"):
    h.k.box((400, 400, 11), (0, 0, -14.4), c=0, sh=0.3, mat=mat, part=0.0)


def setts(h, seed, change=None, pillow=1.5, res=1.45, **kw):
    under(h)

    def fn(U, V):
        still = calm(U, V)
        g = sett_grid(U, V, -200, 200, -200, 200, NX, NY, still, seed)
        H, op, own, part = sett_height(U, V, still, seed, g, pillow, **kw)
        out = dict(h=H, part=part, shade=(0.84 + 0.16 * own[..., 1]) * (1 - 0.25 * op), mat=np.where(op > 0.5, h.slot("Silt"), h.slot("Slate")))
        if change:
            change(U, V, np.stack([U, V], -1), still, g, out)
        out["h"] = np.clip(out["h"], -9.5, 3.5)
        return out
    height = h.field("z", -200, 200, -200, 200, res, fn, "Slate")
    h.grow = lambda P: 0.42 * sm(0.0, 0.5, pn(P, 80, 4)) * calm(P[:, 0], P[:, 1])
    return height


def grit(h, height, seed, count, size=(1.2, 4.0), mats=("Slate", "Silt")):
    """Crumbs that lie in the joints."""
    import kit_hd_halls as halls
    halls.loose(h, height, seed, count, size, mats)


def floor_plain(h):
    height = setts(h, 71)
    grit(h, height, 71, 22)


def floor_cover(h):
    """An iron cover with a wheel cast in it, and a shallow place where sand has gathered."""
    cx, cy, R = 48.0, -34.0, 47.0

    def change(U, V, P, still, g, out):
        u, v = U - cx, V - cy
        rho, a = np.hypot(u, v), np.arctan2(v, u)
        # cut stones round the iron
        n = 18
        t = a / TAU * n
        gap = (0.5 - np.abs(t % 1 - 0.5)) * rho * TAU / n
        i = np.floor(t).astype(int)
        own = hc.nhash(i, i * 0, i * 0, 5)
        d = np.minimum(gap, np.minimum(rho - R - 1.5, R + 17 - rho)) - 0.6
        ring_ = (rho > R) & (rho < R + 17)
        H = -2.6 * (1 - np.sqrt(np.clip(1 - (1 - np.clip(d / 2.8, 0, 1)) ** 2, 0, 1))) - 0.4 + (own - 0.6) * 1.2 + 0.4 * facets(P, 9, 6, 0.1)
        H = np.where(d < 0, -4.2, H)
        out["h"] = np.where(ring_, H, out["h"])
        out["mat"] = np.where(ring_, np.where(d < 0, h.slot("Silt"), h.slot("Shell")), out["mat"])
        out["part"] = np.where(ring_, 0.05 + 0.9 * own, out["part"])
        out["shade"] = np.where(ring_, 0.78, out["shade"])
        # the cover: eight spokes, studs in rings between them, a hub like a bell
        inn = rho <= R
        q = (a / TAU * 8) % 1
        spoke = np.abs(q - 0.5) * rho * TAU / 8
        k = np.round((rho - 10) / 7.0)
        m = np.maximum(1, np.round(TAU * (10 + 7 * k) / 7.6))
        stud = np.hypot(((a / TAU * m + 0.5 * (k % 2)) % 1 - 0.5) * TAU * rho / m, rho - 10 - 7 * k)
        C = -1.5 + ridge(stud, 2.3, 1.1) * (rho > 12) * (rho < R - 6)
        C = np.where(spoke < 2.4, 0.0, C)
        C = np.where((np.abs(rho - 27) < 2.0) | (rho > R - 4.5), 0.1, C)
        C = np.where(rho < 9.5, 0.4 + 1.2 * np.sqrt(np.clip(1 - (rho / 9.5) ** 2, 0, 1)), C)
        C = C - 2.8 * (d_box(u, v, 2.2, 6, 1, 0, 37) < 0) - 2.8 * (d_box(u, v, 2.2, 6, 1, 0, -37) < 0) + 0.18 * fbm(P, 6, 9)
        out["h"] = np.where(inn, C - 2.4 * sm(1.4, 0.4, np.abs(rho - R + 0.8)), out["h"])
        out["mat"] = np.where(inn, h.slot("Steel"), out["mat"])
        out["part"] = np.where(inn, 0.4, out["part"])
        out["shade"] = np.where(inn, 0.62 + 0.3 * sm(-1.6, 0, C), out["shade"])
        # sand over a sunk place
        dip = np.hypot((U + 92) / 1.3, V - 78) / 52 + 0.35 * fbm(P, 44, 12, 3)
        low = sm(1.0, 0.2, dip)
        out["h"] = out["h"] - 2.8 * low
        sand = -3.0 + 0.5 * np.sin((U * 0.8 + V * 0.5 + 9 * pn(P, 40, 14)) * 0.4) * low + 0.4 * fbm(P, 20, 15)
        on = (sand > out["h"]) & (low > 0.02)
        out["h"] = np.where(on, sand, out["h"])
        out["mat"], out["part"], out["shade"] = np.where(on, h.slot("Silt"), out["mat"]), np.where(on, 0.0, out["part"]), np.where(on, 0.95, out["shade"])
    height = setts(h, 71, change)
    grit(h, height, 72, 30)


def floor_mended(h):
    """A place that was opened and closed again with whatever lay about; stamped clover grows in the joints."""
    def change(U, V, P, still, g, out):
        d = np.maximum(np.abs(U + 30 + 0.12 * V) - 92, np.abs(V - 26 + 0.10 * U) - 54) + 7 * pn(P, 40, 3)
        spots = [(-104, 6), (-74, 52), (-44, 10), (-60, -14), (-18, 58), (4, 18), (-20, -16), (34, 52), (44, 4), (-112, 66), (60, 74), (22, -24), (-92, -22), (66, 34)]
        who, inside, mid = hc.paving(U, V, spots, wander=1.3, seed=9)
        r = np.random.default_rng(4).random((len(spots), 4))
        own = r[who]
        ins = np.minimum(inside, -d) - 1.1
        H, j = stone_relief(U, V, ins, own, 33, r=3.0, joint=4.6, proud=1.2, rough=0.7, chip=0.9, still=still, crack=0.6, mu=mid[..., 0], mv=mid[..., 1])
        on = d < 0
        warm = own[..., 2] > 0.55
        out["h"] = np.where(on, H - 0.9, out["h"])
        out["part"] = np.where(on, 0.05 + 0.9 * own[..., 0], out["part"])
        out["shade"] = np.where(on, 0.82 * (1 - 0.3 * j), out["shade"])
        out["mat"] = np.where(on, np.where(j > 0.5, h.slot("Silt"), np.where(warm, h.slot("Shell"), h.slot("Slate"))), out["mat"])
    height = setts(h, 71, change)
    grit(h, height, 73, 46, (1.4, 5))
    # clover of tin in the joints
    frames, buds = [], []
    g = h.rng
    for cx, cy, n in ((-140, -96, 13), (112, 104, 16), (84, -120, 9), (-120, 136, 8), (76, 16, 7), (-30, -70, 6)):
        for _ in range(n):
            x, y = cx + g.gauss(0, 20), cy + g.gauss(0, 20)
            row = round((y + 200) / (400 / NY)) * (400 / NY) - 200
            y = row + g.uniform(-1.5, 1.5)
            if max(abs(x), abs(y)) > 186:
                continue
            z = float(height(np.array(x), np.array(y)))
            for q in range(3 + (g.random() < 0.15)):
                a = q * 2.09 + x
                frames.append(leaf_frame((x, y, z), (math.cos(a), math.sin(a), 0.75), g.uniform(4.5, 7.5)))
            if g.random() < 0.3:
                buds.append((x, y, z))
    leaves(h, frames, "Kelp", wide=0.55, curl=0.3, nu=1, nv=5, drop=False)
    for x, y, z in buds:
        h.k.sweep([(x, y, z), (x + 0.6, y, z + 4)], 0.35, 5, mat="Kelp")
        h.k.ball((2.6, 2.6, 2.2), (x + 0.6, y, min(3.9, z + 4.4)), 12, 8, mat="Shell")


# ---------------------------------------------------------------- The square

def flags(h, seed, change=None, carve=True, res=1.45, skip=()):
    """Eight-sided flags of pale stone, dark ones where four meet."""
    under(h, "Slate")

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = calm(U, V, 26)
        s, cut = 100.0, 18.0
        i, j = np.clip(np.floor((U + 200) / s), 0, 3).astype(int), np.clip(np.floor((V + 200) / s), 0, 3).astype(int)
        w = 1.0 * still * pn(P, 30, seed)
        u, v = np.abs((U + w + 200) % s - 50), np.abs((V + 0.8 * w + 200) % s - 50)
        u, v = np.where(i != np.clip(np.floor((U + w + 200) / s), 0, 3), 50, u), v
        big = np.minimum(np.minimum(50 - u, 50 - v), (100 - cut - u - v) / math.sqrt(2) + 0)
        own = np.stack([hc.nhash(i, j, i * 0, seed + q) for q in (1, 2, 3, 4)], -1)
        # dark lozenge stones round every crossing; they run on into the next tile
        a, b = np.abs((U + 250) % s - 50), np.abs((V + 250) % s - 50)
        small = (cut - a - b) / math.sqrt(2)
        dark = small > big
        ii, jj = np.round((U + 200) / s).astype(int), np.round((V + 200) / s).astype(int)
        edge = (ii == 0) | (ii == 4) | (jj == 0) | (jj == 4)
        o2 = np.stack([hc.nhash(ii + 50, jj, ii * 0, seed + q) for q in (1, 2, 3, 4)], -1)
        own = np.where(dark[..., None], o2, own)
        ins = np.where(dark, small, big) - 0.7
        H, op = stone_relief(U, V, ins, own, seed + 4, r=2.6, joint=3.4, proud=0.55, rough=0.42, chip=0.55, still=still, crack=0.2, split=0.22, tilt=0.006, mu=(i - 1.5) * s, mv=(j - 1.5) * s)
        rho = np.hypot((U + 200) % s - 50, (V + 200) % s - 50)
        shade = np.where(dark, 0.92, (0.68 + 0.16 * own[..., 1])) * (1 - 0.3 * op)
        hollow = 1.0 * np.exp(-(rho / 30) ** 2) * still       # worn in the middle
        H = H - np.where(dark, 0, hollow)
        if carve:
            ring_ = (np.abs(rho - 25) < 1.6) | (np.abs(rho - 20.5) < 0.7)
            star_ = hc.star((U + 200) % s - 50, (V + 200) % s - 50, 8, 6, 15) > 0.02
            on = ((i + j) % 2 == 1) & ~dark
            rub = sm(0.4, -0.1, pn(P, 34, seed + 9))
            cut_ = np.where(on, np.where(ring_, 1.3, np.where(star_, 1.0, 0)), 0) * (0.35 + 0.65 * rub)
            H = H - cut_
            shade = shade * (1 - 0.28 * np.clip(cut_, 0, 1))
        part = np.where(dark, np.where(edge, 0.0, 0.05 + 0.9 * own[..., 0]), 0.05 + 0.9 * own[..., 0])
        out = dict(h=H - 0.4, part=part, shade=shade, mat=np.where(op > 0.6, h.slot("Silt"), np.where(dark, h.slot("Slate"), h.slot("Shell"))))
        if change:
            change(U, V, P, still, out)
        out["h"] = np.clip(out["h"], -9.5, 3)
        return out
    height = h.field("z", -200, 200, -200, 200, res, fn, "Shell")
    h.grow = lambda P: 0.38 * sm(0.0, 0.5, pn(P, 80, 7)) * calm(P[:, 0], P[:, 1])
    return height


def square_plain(h):
    height = flags(h, 81)
    grit(h, height, 81, 16, mats=("Shell", "Silt"))


def square_dial(h):
    """The hours let into the square in brass. The hand has stopped at a quarter past five."""
    def change(U, V, P, still, out):
        rho, a = np.hypot(U, V), np.arctan2(V, U)
        t = (a / TAU * 12) % 1
        near = np.minimum(t, 1 - t) * rho * TAU / 12
        i = np.round(a / TAU * 12).astype(int) % 12
        fine = (a / TAU * 60) % 1
        nearf = np.minimum(fine, 1 - fine) * rho * TAU / 60
        r = np.full(U.shape, 9.0)
        disc = rho < 158
        # field of pale stone in twelve wedges
        d = np.minimum(np.minimum(t, 1 - t) * rho * TAU / 12 + 100 * (rho > 118), np.minimum(np.abs(rho - 118), 158 - rho)) - 0.6
        own = hc.nhash(np.floor(a / TAU * 12).astype(int) % 12, (rho > 118).astype(int), U.astype(int) * 0, 7)
        H = -2.2 * (1 - np.sqrt(np.clip(1 - (1 - np.clip(d / 2.2, 0, 1)) ** 2, 0, 1))) - 0.7 + 0.5 * (own - 0.5) + 0.35 * fbm(P, 30, 8) - 1.6 * cracks(P, 90, 9, 1.6, 0.4) - 0.8 * np.exp(-(rho / 60) ** 2)
        out["h"] = np.where(disc, H, out["h"])
        out["part"] = np.where(disc, 0.05 + 0.9 * own, out["part"])
        out["shade"] = np.where(disc, np.where(rho > 118, 0.94, 0.74 + 0.1 * own), out["shade"])
        out["mat"] = np.where(disc, np.where(rho > 118, h.slot("Slate"), h.slot("Shell")), out["mat"])
        hour = (rho > 122) & (rho < 154) & (np.where(i % 3 == 0, np.abs(near - 4.4) < 2.0, near < 2.6))
        lost = (i == 8) | (i == 3) & (rho > 138)
        line = (np.abs(rho - 157) < 1.8) | (np.abs(rho - 118) < 1.5) | (np.abs(rho - 34) < 1.3)
        minute = (rho > 112) & (rho < 117) & (nearf < 0.9)
        c, s = math.cos(math.radians(-67.5)), math.sin(math.radians(-67.5))
        x, y = U * c + V * s, -U * s + V * c
        hand = (x > -26) & (x < 104) & (np.abs(y) < np.interp(x, [-26, -20, 20, 78, 80, 92, 104], [7, 3, 3.4, 5.0, 9.5, 6.0, 0.5]))
        hub = rho < 11
        br = (hour & ~lost) | line | minute | hand | hub
        out["h"] = np.where(br, 0.15 + 0.6 * hand + np.where(hub, 1.6 * np.sqrt(np.clip(1 - (rho / 11) ** 2, 0, 1)), 0) - 0.5 * np.clip(pn(P, 18, 5), 0, 1), out["h"])
        out["h"] = np.where(hour & lost, -2.4, out["h"])
        out["mat"] = np.where(br, h.slot("Brass"), out["mat"])
        out["part"], out["shade"] = np.where(br, 0.3, out["part"]), np.where(br, 0.72, np.where(hour & lost, 0.55, out["shade"]))
    height = flags(h, 81, change, res=1.3)
    grit(h, height, 82, 14, mats=("Shell", "Silt"))


def square_stapled(h):
    """Something heavy came down here. The cracks were closed with brass staples and lead."""
    cx, cy = 34.0, 22.0

    def change(U, V, P, still, out):
        u, v = U - cx, V - cy
        rho, a = np.hypot(u, v), np.arctan2(v, u) + 0.10 * pn(P, 26, 3) + 0.05 * pn(P, 9, 4)
        n = 9
        t = (a / TAU * n) % 1
        i = np.floor(a / TAU * n).astype(int) % n
        reach = 80 + 80 * hc.nhash(np.round(a / TAU * n).astype(int) % n, i * 0, i * 0, 6)
        d = np.minimum(t, 1 - t) * rho * TAU / n
        wide = 2.6 * np.clip(1 - rho / reach, 0, 1) + 0.5
        dent = np.exp(-(rho / 26) ** 2)
        crack = sm(wide, wide * 0.3, d) * (rho < reach) * still
        tilt = ((hc.nhash(i, i * 0, i * 0, 8) - 0.5) * 2.2 + (hc.nhash(i, i * 0, i * 0, 9) - 0.6) * 1.8) * np.clip(1 - rho / 120, 0, 1) * still
        out["h"] = out["h"] - 3.4 * dent + tilt - 3.6 * crack
        out["shade"] = out["shade"] * (1 - 0.45 * crack)
        lead = (crack > 0.3) & (pn(P, 46, 12) > -0.05)
        out["mat"] = np.where(lead, h.slot("Steel"), out["mat"])
        out["h"] = np.where(lead, np.maximum(out["h"], -1.6), out["h"])
        rub = dent > 0.5
        out["h"] = np.where(rub, out["h"] - 1.2 * np.abs(pn(P, 7, 13)), out["h"])
    height = flags(h, 81, change)
    grit(h, height, 83, 60, (1.4, 6), ("Shell", "Shell", "Slate"))
    k = h.k
    n = 9
    for i in range(n):                                        # staples across the cracks
        a = TAU * i / n
        for r in (44, 72, 100):
            if hc.nhash(np.array(i), np.array(int(r)), np.array(0), 3) < 0.35:
                continue
            x, y = cx + math.cos(a - 0.03) * r, cy + math.sin(a - 0.03) * r
            z = float(height(np.array(x), np.array(y)))
            m = T(x, y, max(-0.6, z) + 0.5) @ RZ(math.degrees(a) + 90 + h.rng.uniform(-14, 14))
            k.box((17, 2.6, 1.5), M=m, c=0.5, mat="Brass")
            for s in (-1, 1):
                k.lathe([(3.0, -1), (3.0, 0.7), (1.8, 1.7), (0, 1.9)], 18, M=m @ T(s * 8.5, 0, 0), mat="Brass")


# ---------------------------------------------------------------- The lane

def lane(h, seed, change=None, res=1.45, hollow=1.6):
    """Along X: setts in the middle, two rows of wheel flags, setts, a gutter with a brass lip, a kerb. The ends stay as they are."""
    under(h)

    def fn(U, V):
        P = np.stack([U, V], -1)
        still = sm(0, 30, 200 - np.abs(U))
        a = np.abs(V)
        H, shade, part, mat = np.full(U.shape, -5.0), np.full(U.shape, 0.6), np.zeros(U.shape), np.full(U.shape, h.slot("Silt"))
        for (y0, y1, nx, ny, kind, s) in ((-38, 38, 12, 3, "sett", 1), (38, 91, 5, 1, "flag", 2), (-91, -38, 5, 1, "flag", 3), (91, 150, 12, 2, "sett", 4), (-150, -91, 12, 2, "sett", 5)):
            on = (V >= y0) & (V < y1)
            g = sett_grid(U, V, -200, 200, y0, y1, nx, ny, still, seed + s, off=0 if kind == "sett" else 1, jitter=0.7)
            if kind == "sett":
                h_, op, own, p = sett_height(U, V, still, seed + s, g, 1.4)
                sh, m = (0.84 + 0.16 * own[..., 1]) * (1 - 0.25 * op), np.where(op > 0.5, h.slot("Silt"), h.slot("Slate"))
            else:
                h_, op, own, p = sett_height(U, V, still, seed + s, g, 0.3, 0.5, 3.6, 2.8, 0.5, 0.7)
                q = (V - (y0 + y1) / 2) / 15
                h_ = h_ - hollow * np.exp(-q * q) - 0.35 * np.exp(-((V - (y0 + y1) / 2 - 3 * pn(np.stack([U, U * 0], -1), 90, seed)) / 3) ** 2) * still
                sh, m = (0.66 + 0.12 * own[..., 1]) * (1 - 0.3 * op), np.where(op > 0.6, h.slot("Silt"), h.slot("Shell"))
            H, shade, part, mat = np.where(on, h_, H), np.where(on, sh, shade), np.where(on, p, part), np.where(on, m, mat)
        # lip, gutter, kerb
        g0 = a - 153.5
        lip = np.abs(g0) < 2.6
        H = np.where(lip, -0.1 + 0.5 * np.sqrt(np.clip(1 - (g0 / 2.6) ** 2, 0, 1)) - 0.5 * np.clip(pn(P, 21, seed + 9), 0, 1) * still, H)
        run = (a >= 156) & (a < 170)
        H = np.where(run, -3.4 - 2.4 * np.sin((a - 156) / 14 * math.pi) + 0.35 * fbm(P, 12, seed + 10) * still, H)
        kerb = a >= 170
        n = np.floor((U + 200) / 80).astype(int)
        q = (U + 200) % 80
        jnt = np.minimum(q, 80 - q)
        d = np.minimum(np.minimum(jnt, a - 170), 1e3) - 0.5
        K = -3.0 * (1 - np.sqrt(np.clip(1 - (1 - np.clip(d / 3.4, 0, 1)) ** 2, 0, 1))) - 0.1 + (0.5 * facets(P, 13, seed + 11, 0.09) + 0.5 * fbm(P, 24, seed + 12) - np.clip(fbm(P, 14, seed + 13, 2) - 0.2, 0, 1) * 8 * sm(9, 0, d)) * still * sm(0, 20, 200 - a)
        H = np.where(kerb, np.where(d < 0, -3.8, K), H)
        mat = np.where(lip, h.slot("Brass"), np.where(run | kerb, h.slot("Slate"), mat))
        part = np.where(lip | run, 0.0, np.where(kerb, 0.1 + 0.16 * n, part))
        shade = np.where(lip, 0.8, np.where(run, 0.66, np.where(kerb, 0.92, shade)))
        out = dict(h=H, part=part, shade=shade, mat=mat)
        if change:
            change(U, V, P, still, out)
        out["h"] = np.clip(out["h"], -9.5, 3.5)
        return out
    height = h.field("z", -200, 200, -200, 200, res, fn, "Slate")
    h.grow = lambda P: 0.42 * sm(0.0, 0.5, pn(P, 70, 4)) * sm(0, 30, 200 - np.abs(P[:, 0]))
    return height


def grates(h, xs):
    for x in xs:
        for s in (-1, 1):
            h.k.box((44, 1.8, 2.2), (x, s * 157, -2.0), c=0.4, mat="Steel", sh=0.9)
            h.k.box((44, 1.8, 2.2), (x, s * 169, -2.0), c=0.4, mat="Steel", sh=0.9)
            for q in range(9):
                h.k.sweep(curve([(x - 20 + 5 * q, s * 156.6, -1.8), (x - 19 + 5 * q, s * 163, -1.3), (x - 20 + 5 * q, s * 169.4, -1.8)], 7), 1.2, 7, mat="Steel", sh=0.9)


def lane_plain(h):
    height = lane(h, 91)
    grates(h, (-110, 60))
    grit(h, height, 91, 18)


def lane_drain(h):
    """The setts in the middle have been lifted; a square drain of iron under them."""
    def change(U, V, P, still, out):
        d = d_box(U, V, 31, 24, 3, -44, 0)
        rim = (d < 0) & (d > -5)
        inn = d <= -5
        bars = np.abs((U + 44) % 7.6 - 3.8) < 2.0
        out["h"] = np.where(rim, 0.1 - 1.2 * sm(-1.4, 0, d), np.where(inn, np.where(bars, -0.5, -8.5), out["h"]))
        out["mat"] = np.where(d < 0, np.where(inn & ~bars, h.slot("Silt"), h.slot("Steel")), out["mat"])
        out["part"], out["shade"] = np.where(d < 0, 0.4, out["part"]), np.where(d < 0, np.where(inn & ~bars, 0.12, 0.8), out["shade"])
        hole = np.hypot((U - 92) / 1.5, V + 6) / 30 + 0.4 * fbm(P, 26, 5, 3)
        w = sm(1.0, 0.75, hole)
        sand = -4.2 + 1.4 * np.clip(hole, 0, 1) + 0.6 * fbm(P, 14, 6)
        on = w > 0.5
        out["h"] = np.where(on, sand, out["h"])
        out["mat"], out["part"], out["shade"] = np.where(on, h.slot("Silt"), out["mat"]), np.where(on, 0.0, out["part"]), np.where(on, 0.9, out["shade"])
    height = lane(h, 91, change, hollow=2.4)
    grates(h, (120,))
    for i, (x, y, s, a) in enumerate(((78, -12, 21, 20), (104, 4, 23, -30), (122, -22, 20, 55), (66, 16, 18, 80))):       # lifted stones
        h.stone((-s / 2, -s * 0.38, -3), (s / 2, s * 0.38, 4), 1.4, r=2.4, rough=0.6, bites=1.2, corners=1, seed=i + 3, mat="Slate", M=T(x, y, -2.8) @ RZ(a) @ RX(h.rng.uniform(-14, 14)) @ RY(h.rng.uniform(-10, 10)))
    grit(h, height, 92, 40, (1.4, 4.5))


def lane_leaves(h):
    """Leaves of tin have blown into the gutters: green, brass and a few that rusted."""
    height = lane(h, 91)
    grates(h, (-30,))
    g = h.rng
    for mat, count in (("Kelp", 90), ("Brass", 60), ("Leather", 60)):
        frames = []
        for i in range(count):
            if g.random() < 0.72:
                x, y = g.uniform(-186, 186), g.choice((-1, 1)) * (163 + g.gauss(0, 7))
            else:
                x, y = g.uniform(-180, 180), g.uniform(-140, 140)
            y = max(-194, min(194, y))
            z = float(height(np.array(x), np.array(y)))
            a = g.uniform(0, TAU)
            frames.append(leaf_frame((x, y, min(z, 0.5) + 0.7), (math.cos(a), math.sin(a), g.uniform(-0.02, 0.30)), g.uniform(7, 13), up=(0, 0, 1)))
        leaves(h, frames, mat, wide=0.42, curl=0.35, fold=0.45, drop=False)
    grit(h, height, 93, 14)


PIECES = {
    "SM_Town_Floor_HD": (floor_plain, 4000, 1024),
    "SM_Town_Floor_HD2": (floor_cover, 4400, 1024),
    "SM_Town_Floor_HD3": (floor_mended, 5200, 1024),
    "SM_Town_FloorAlt_HD": (square_plain, 3600, 1024),
    "SM_Town_FloorAlt_HD2": (square_dial, 4600, 1024),
    "SM_Town_FloorAlt_HD3": (square_stapled, 4200, 1024),
    "SM_Town_FloorPath_HD": (lane_plain, 4600, 1024),
    "SM_Town_FloorPath_HD2": (lane_drain, 4800, 1024),
    "SM_Town_FloorPath_HD3": (lane_leaves, 6200, 1024),
}
