"""Bellglass Town in detail: the pieces that make one street different from the next, and the landmark."""
import random

import numpy as np

import kit_hd_halls as halls
import kit_hd_parts as parts
from art4b_town_hd_core import *  # noqa: F401,F403
from art4b_town_hd_props import branches, pear, tin_trunk, winding_key
import kit_hd_core as hc


def round_rect(w, d, r, n=6):
    pts = []
    for cx, cy, a0 in ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270)):
        for i in range(n + 1):
            a = math.radians(a0 + 90 * i / n)
            pts.append((cx * (w / 2 - r) + math.cos(a) * r, cy * (d / 2 - r) + math.sin(a) * r))
    return pts


def put(P, m):
    M = np.array(m)
    return P @ M[:3, :3].T + M[:3, 3]


def block_ring(h, r0, r1, z0, z1, n, seed, mat="Shell", res=2.6, second=None, start=0.0, **kw):
    kw = dict(dict(r=3.2, rough=0.9, bites=1.0, corners=0.9, crack=0.35), **kw)
    for i in range(n):
        a = 360 / n * i + start
        halls.polar_block(h, r0, r1, a, a + 360 / n, z0, z1, res, seed + i * 1.7, mat=second if second and i % 2 else mat, **kw)


# ---------------------------------------------------------------- Balconies. Back side x = -50, plate at 42 to 50, rail to 146

def balcony_iron(h):
    k = h.k
    h.stone((-50, -116, 41), (42, 116, 50), 2.0, r=2.6, rough=0.7, bites=1.6, corners=1.0, skip=("-x",), seed=2, mat="Shell")
    k.box((3, 236, 4), (43.4, 0, 45), c=0.8, mat="Brass")
    for s in (-1, 1):                                         # consoles
        for x0 in ((s * 92),):
            m = T(0, x0, 0)
            k.sweep(curve([m @ Vector(p) for p in ((-48, 0, 2), (-42, 0, 6), (-34, 0, 22), (-10, 0, 33), (30, 0, 39))], 26), 1.0, section=[(-4.4, -4), (4.4, -4), (4.4, 4), (-4.4, 4)], up=(0, 1, 0), mat="Shell", ang=35)
            scroll_iron(h, m @ T(-34, 0, 32), 6.0, t=1.6, mat="Steel")
        k.box((8, 12, 34), (-46, s * 92, 22), c=1.4, mat="Shell")
    belly = lambda q: 5.5 * math.sin(min(1, q / 0.62) * math.pi) * (1 - q)
    rail = [(-48, -112), (38, -112), (38, 112), (-48, 112)]

    def bars(a, b, out, n):
        for i in range(n + 1):
            x, y = lerp(a[0], b[0], i / n), lerp(a[1], b[1], i / n)
            line = [(x + out[0] * belly(q) * 1.9, y + out[1] * belly(q) * 1.9, 50 + 88 * q) for q in np.linspace(0, 1, 13)]
            k.sweep(line, 1.05, 7, mat="Steel", sh=0.95)
            if i < n and i % 2 == 0:
                mx, my = lerp(a[0], b[0], (i + 0.5) / n), lerp(a[1], b[1], (i + 0.5) / n)
                q = 0.84
                m = T(mx + out[0] * belly(q) * 1.9, my + out[1] * belly(q) * 1.9, 50 + 88 * q)
                k.torus(3.6, 0.6, M=m @ (RY(90) if out[0] else RX(90)), seg=20, sides=6, mat="Brass")
    bars(rail[0], rail[1], (0, -1), 9)
    bars(rail[1], rail[2], (1, 0), 24)
    bars(rail[2], rail[3], (0, 1), 9)
    for z, r in ((52.5, 1.4), (139, 2.4)):
        k.sweep([(*p, z) for p in rail], r, 12, mat="Steel" if r < 2 else "Wood")
    for x, y in rail[1:3]:
        k.lathe([(2.6, 50), (2.6, 140), (4, 141), (4, 144), (2, 146), (4.6, 151), (3.4, 156), (0, 158)], 24, (x, y, 0), mat="Brass", ang=50)
    # washing thrown over the front, tulips hung on the inside
    for y0, w, long, mat, band in ((-88, 46, 62, "Linen", None), (-34, 34, 44, "Cloth", None), (34, 60, 54, "Linen", "Kelp")):
        u, v = grid(int(w / 1.5), 60)
        s = v * (long + 26) - 26
        x = np.where(s < 0, 38 - 2.4 * np.cos(np.clip(s / 7, -1, 0) * math.pi), 40.6) + np.where(s > 0, 1.0, -1.0) * (1.2 + 0.9 * np.sin(u * w * 0.4 + y0) * np.minimum(np.abs(s) / 20, 1)) + 6.2 * np.clip(np.sin(np.clip((s - 6) / 60, 0, 1) * math.pi), 0, 1)
        P = np.stack([np.minimum(x, 49), y0 + u * w + 0.8 * np.sin(s * 0.12), 142.2 - np.abs(s)], -1)
        P[..., 2] += np.where(np.abs(s) < 3, 0.8, 0)
        shell(h, P, 0.8, mat, [mat if (i * 7 // int(w / 1.5)) % 2 else band for i in range(int(w / 1.5))] if band else None, wear=0.15)
    for y in (-62, 4, 74):
        flower_box(h, 27, y, 50, 44, 12, 12, int(y) + 80, "Wood")
    bracket_y = 104
    k.sweep(curve([(-49, bracket_y, 134), (-40, bracket_y, 146), (-28, bracket_y, 146), (-26, bracket_y, 138)], 16), 1.0, 8, mat="Steel")
    lantern(h, (-26, bracket_y, 124), 5.4)


def balcony_wood(h):
    """Boards, turned posts, a wicker chair and a small telescope that looks at a sky of glass."""
    k, g = h.k, h.rng
    for i in range(11):
        plank(h, (-50 + 8.7 * i + 0.3, -114, 43), (-50 + 8.7 * i + 8.4, 114, 47.5), "Wood", i, shade=g.uniform(0.78, 1), bites=0.8, res=2.2)
    for y in (-96, 0, 96):
        plank(h, (-50, y - 5, 33), (46, y + 5, 43), "Wood", 20 + y)
        plank(h, (-4, -4, 0), (4, 4, 58), "Wood", 25 + y, M=T(-46, y, 0) @ RY(52))
        plank(h, (-50, y - 5, 0), (-43, y + 5, 36), "Wood", 28 + y)
    for x, y in ((40, -110), (40, 110), (-44, -110), (-44, 110), (40, 0)):
        h.drum(lambda a, z: np.interp(z, [43, 56, 58, 62, 80, 98, 116, 122, 126, 142], [5, 5, 3.4, 5, 3.6, 5.4, 3.4, 4.8, 4.8, 4.8]), 43, 142, 28, 50, (x, y), mat="Wood")
        k.ball(9, (x, y, 147), 18, 12, mat="Brass")
    for a, b in (((40, -110), (40, 110)), ((-44, -110), (40, -110)), ((-44, 110), (40, 110))):
        n = 15 if a[0] == b[0] else 6
        k.sweep([(*a, 138), (*b, 138)], 1.0, section=[(-2.6, -4), (2.6, -4), (2.6, 4), (-2.6, 4)], mat="Wood", ang=30, up=(0, 0, 1))
        k.sweep([(*a, 60), (*b, 60)], 1.0, section=[(-2, -2.4), (2, -2.4), (2, 2.4), (-2, 2.4)], mat="Wood", ang=30, up=(0, 0, 1))
        for i in range(1, n):
            x, y = lerp(a[0], b[0], i / n), lerp(a[1], b[1], i / n)
            m = T(x, y, 99) @ (RZ(0) if a[0] == b[0] else RZ(90))
            w, hh = 5.2, 38                                   # sawn boards with a hollow heart
            pts = []
            for s in (1, -1):
                for z in np.linspace(-hh, hh, 26)[::s]:
                    pts.append((s * w * (0.62 + 0.38 * abs(math.cos(z * 0.12))), z))
            k.plate(pts, 1.8, M=m @ RZ(90) @ RX(90), c=0.3, mat="Kelp", sh=g.uniform(0.85, 1))
    # chair
    for x, y in ((-14, 34), (-14, 66), (18, 36), (18, 64)):
        k.sweep([(x, y, 47), (x, y, 72)], 1.7, 10, mat="Wood")
    u, v = grid(34, 34)
    weave = 0.9 * np.sin(u * 34 * math.pi / 2) * np.sin(v * 34 * math.pi / 2)
    shell(h, np.stack([-17 + 38 * u, 32 + 36 * v, 73 - 3 * np.sin(u * math.pi) * np.sin(v * math.pi) + weave * 0.6], -1), 1.6, "Leather", wear=0.9)
    a = (u - 0.5) * 3.0
    shell(h, np.stack([3 - np.cos(a) * 19 + weave * 0.5 - 4 * v + 0, 50 + np.sin(a) * 20, 73 + v * (46 * np.cos(a * 0.62) ** 1.3)], -1), 1.6, "Leather", wear=0.9)
    u, v = grid(26, 20)
    shell(h, np.stack([-10 + 28 * u, 36 + 28 * v, 76 + 5 * (np.sin(u * math.pi) * np.sin(v * math.pi)) ** 0.5 + 0.8 * pn(np.stack([u * 28, v * 28, 0 * u], -1), 8, 3)], -1), 1.2, "Cloth", wear=0.2)
    # telescope
    top = Vector((10, -46, 108))
    for q in range(3):
        p = polar(24, 120 * q + 20)
        k.sweep([(10 + p[0], -46 + p[1], 47.5), tuple(top)], [1.6, 1.3], 10, mat="Wood")
    m = T(*top) @ RZ(-24) @ RY(56)
    k.lathe([(0, -34), (3, -34), (3.4, -32), (3, -30), (3, -16), (4, -15), (4, 10), (5, 11), (5, 38), (6.2, 39), (6.2, 44), (5, 44.4), (4.6, 42), (0, 42)], 36, M=m, mat="Brass", ang=40)
    k.ball(7, tuple(top), 18, 12, mat="Steel")
    k.lathe([(9, 47.5), (10, 48.5), (12, 62), (13.4, 63), (13, 66), (11.6, 64), (0, 63)], 32, (-34, -84, 0), mat="Shell", ang=40)
    leaf_ball(h, (-34, -84, 86), 18, 90, 11)
    k.sweep([(-44, 110, 140), (-30, 104, 150)], 0.8, 6, mat="Steel")
    lantern(h, (-30, 100, 132), 5.4, "Amber")


# ---------------------------------------------------------------- Tram stop

def tram_stop(h):
    k, g = h.k, h.rng
    block = [(-82, 82, -168, 168)]
    del block
    for i in range(7):                                        # the island it stands on
        y0 = -168 + 48 * i
        for j, (x0, x1) in enumerate(((-83, 5), (5.8, 83))):
            h.stone((x0, y0 + 0.5, 0), (x1, y0 + 47.5, 13), 2.4, r=2.8, rough=0.8, bites=0.9, corners=0.8, skip=("-z",), seed=i * 2 + j, mat="Shell" if (i + j) % 2 else "Slate", crack=0.35, shade=0.85)
    k.box((3, 336, 3), (82, 0, 12), c=0.6, mat="Brass")
    posts = [(-66, -146), (-66, 0), (-66, 146), (34, -146), (34, 146)]
    for x, y in posts:
        h.drum(lambda a, z: np.interp(z, [13, 16, 20, 30, 34, 38, 60, 64, 68, 206, 212, 218, 226], [9, 9, 6, 5.4, 7, 5, 4.4, 6, 4, 3.4, 5.6, 4, 6.4]) * (1 + 0.05 * np.cos(a * 6)), 13, 226, 30, 80, (x, y), mat="Steel")
        if x > 0:
            for s in (-1, 1):
                if abs(y - s * 146) > 1:
                    scroll_iron(h, T(x, y + s * 15, 208) @ RZ(90), 11, t=1.2, tail=[(9, 0, 7), (2, 0, 14)] if s > 0 else None)
    # roof: two waves of glass and iron
    n = 14
    u, v = grid(n * 5, 34)
    zf = lambda q: 233 + 30 * np.sin(np.clip((q + 0.06) / 1.06, 0, 1) * math.pi * 0.80) - 4 * q
    x = mix(-82, 78, v)
    z = zf(v) + 0.5 * np.sin(u * n * TAU) + 0.5 * pn(np.stack([u * 300, v * 160, 0 * u], -1), 17, 3)
    shell(h, np.stack([x, mix(-166, 166, u), z], -1)[::-1], 1.0, stripe=[("Glass", "Glass", "Kelp", "Glass", "Shell", "Glass", "Glass")[(i // 5) % 7] for i in range(n * 5)][::-1], part=0.0, shade=0.9, wear=0.2)
    for i in range(n + 1):
        y = lerp(-166, 166, i / n)
        big = i % 7 == 0
        k.sweep([(lerp(-83, 79, q), y, float(zf(np.array(q))) + (0.8 if not big else 0.2)) for q in np.linspace(0, 1, 22)], 2.6 if big else 1.2, 9, mat="Steel")
    for q in (0.0, 0.34, 0.68, 1.0):
        k.sweep([(lerp(-83, 79, q), -167, float(zf(np.array(q))) + 0.6), (lerp(-83, 79, q), 167, float(zf(np.array(q))) + 0.6)], 1.8 if q in (0, 1) else 1.2, 9, mat="Steel")
    u, v = grid(200, 7)                                       # cut rim of tin along the front
    shell(h, np.stack([79.4 + 0 * u, mix(-167, 167, u), float(zf(np.array(1.0))) - v * (7 + 9 * np.abs(np.sin(u * 14 * math.pi)) ** 0.7)], -1), 0.9, "Brass", wear=0.8)
    for i in range(29):
        k.ball(3, (79.5, -166 + 11.86 * i, float(zf(np.array(1.0))) + 2.4), 10, 7, mat="Brass")
    # the back: panels below, glass above with a dull pane missing
    for s, (y0, y1) in enumerate(((-143, -3), (3, 143))):
        for j in range(4):
            a, b = lerp(y0, y1, j / 4) + 0.6, lerp(y0, y1, (j + 1) / 4) - 0.6
            plank(h, (-69, a, 18), (-64, b, 62), "Kelp", s * 9 + j)
            k.box((2, (b - a) - 9, 30), (-62.6, (a + b) / 2, 40), c=0.8, mat="Kelp", sh=0.86)
            if (s, j) != (1, 2):
                u, v = grid(8, 20)
                w = np.stack([mix(a, b, u), 66 + 124 * v, 0 * u + j], -1)
                shell(h, np.stack([-66.6 + 0.7 * pn(w, 40, 3), w[..., 0], w[..., 1]], -1), 0.8, "Glass", shade=0.75 + 0.25 * v, wear=0.1)
            k.box((3.4, 3.4, 130), (-66, a - 0.6, 128), c=0.6, mat="Steel")
        k.box((6, y1 - y0, 4), (-66, (y0 + y1) / 2, 64), c=0.9, mat="Steel")
        k.box((5, y1 - y0, 3.4), (-66, (y0 + y1) / 2, 192), c=0.9, mat="Steel")
        k.box((3, y1 - y0, 2), (-65, (y0 + y1) / 2, 150), c=0.5, mat="Steel")
    # bench
    for y in (-116, -40, 36, 112):
        k.sweep(curve([(-30, y, 13), (-34, y, 30), (-26, y, 50), (-56, y, 51), (-62, y, 60), (-66, y, 92)], 24), 2.0, 10, mat="Steel")
        k.sweep(curve([(-56, y, 13), (-52, y, 30), (-56, y, 50)], 12), 2.0, 10, mat="Steel")
    for i, (x, z, a) in enumerate(((-26, 53, 8), (-35, 53.4, 0), (-44, 53, -4), (-53, 53, -4))):
        plank(h, (-3.9, -126, -1.2), (3.9, 122, 1.4), "Wood", 40 + i, M=T(x, 0, z) @ RY(a))
    for i, (x, z) in enumerate(((-59.5, 67), (-61.4, 77), (-63, 87))):
        plank(h, (-1.2, -126, -4), (1.4, 122, 4), "Wood", 50 + i, M=T(x, 0, z) @ RY(-10))
    # time board, a dial on a bracket, a forgotten umbrella and a case
    m = T(-62.5, 74, 158) @ RZ(90) @ RX(90)
    k.box((66, 48, 3), M=m, c=1, mat="Wood")
    u, v = grid(44, 40)
    row = (np.abs((v * 11) % 1 - 0.5) < 0.24) & (v < 0.80) & (np.abs(u - 0.5) < 0.44) & (np.abs((u * 5) % 1 - 0.5) < 0.42)
    shell(h, put(np.stack([(u - 0.5) * 60, (v - 0.5) * 42, 2.0 + 0 * u], -1), m), 0.5, "Paper", shade=np.where(row | ((v > 0.86) & (np.abs(u - 0.5) < 0.3)), 0.35, 0.96), wear=0.1)
    k.sweep(curve([(34, -146, 196), (52, -146, 206), (62, -146, 204), (62, -146, 198)], 16), 1.8, 10, mat="Steel")
    for s in (1, -1):
        clock_face(h, T(62, -146 + s * 4, 178) @ RZ(180 if s > 0 else 0) @ RX(90), 17, 5.25, lit=True, deep=0.16)
    k.lathe([(17.5, -4), (18.5, 0), (17.5, 4)], 56, M=T(62, -146, 178) @ RX(90), mat="Brass")
    k.sweep(curve([(-48, 96, 55), (-54, 98, 88), (-56, 99, 104), (-52, 99, 109), (-47, 99, 105)], 26), [0.6, 3.0, 2.0, 1.1, 1.1, 1.1], 12, mat="Ink", sh=0.8)
    h.stone((-50, 52, 54.6), (-30, 84, 76), 1.7, r=2.4, rough=0.3, bites=0.3, split=0.1, seed=9, mat="Leather", crack=0)
    for y in (60, 76):
        k.box((21, 2.6, 22.2), (-40, y, 65.2), c=0.4, mat="Cloth")
    lantern(h, (-10, 0, 214), 7.6)
    k.sweep([(-10, 0, 262), (-10, 0, 234)], 0.8, 8, mat="Steel")
    # sign: a tram bell on a round board
    k.sweep([(34, 146, 222), (34, 146, 262)], 2.0, 10, mat="Steel") if False else None
    h.grow = lambda P: 0.45 * (1 - sm(0, 30, P[:, 2]))


# ---------------------------------------------------------------- Fountains

def basin(h, seed, water="Water", level=37.0):
    """Lower basin, twelve cut blocks with shells between two mouldings."""
    k = h.k
    block_ring(h, 118, 158, 0, 12, 18, seed, "Slate", 2.8)
    R = 146.0

    def body(a, z):
        P = np.stack([np.cos(a) * R, np.sin(a) * R, z], -1)
        prof = np.interp(z, [10, 12, 15, 17, 34, 37, 41, 46, 48], [R - 1, R + 2, R + 1, R - 5, R - 5, R - 1, R + 4, R + 3, R])
        n = 12
        t = (a / TAU * n) % 1
        u = (t - 0.5) * TAU * R / n
        rho, th = np.hypot(u, z - 18), np.arctan2(z - 18, u)
        fan = (rho < 14.5) & (z > 17) & (z < 36)
        joint = sm(1.6, 0.5, np.minimum(t, 1 - t) * TAU * R / n)
        w = np.minimum(1, np.abs(u) / 30)
        wave = ridge(np.abs((np.abs(u) - 26) + 3 * np.sin(z * 0.5)), 2.4, 1.6) * (z > 19) * (z < 33)
        return prof + np.where(fan, 3.2 * (0.4 + 0.6 * np.abs(np.cos(th * 6))) * sm(14.5, 10, rho), 0) + wave * w - 1.8 * joint + 0.5 * fbm(P, 15, seed) - np.clip(fbm(P, 18, seed + 2, 3) - 0.24, 0, 1) * 10
    h.drum(body, 10, 48, 460, 30, mat="Shell", caps=False)

    def rim(U, V):
        P = np.stack([U, V], -1)
        rho, a = np.hypot(U, V), np.arctan2(V, U)
        t = (a / TAU * 12) % 1
        joint = sm(1.6, 0.5, np.minimum(t, 1 - t) * TAU * rho / 12)
        d = np.minimum(rho - 124, 148.5 - rho)
        H = 48.6 - 2.4 * (1 - np.sqrt(np.clip(1 - (1 - np.clip(d / 4, 0, 1)) ** 2, 0, 1))) - 1.5 * joint + 0.6 * fbm(P, 20, seed + 3)
        inner = rho < 124
        H = np.where(inner, np.maximum(18.0, 46 - (124 - rho) * 9) + 1.0 * fbm(P, 24, seed + 4), H)
        return dict(h=H, part=0.05 + 0.075 * np.floor(a / TAU * 12 + 6), shade=np.where(inner, 0.62, 1 - 0.35 * joint), keep=rho < 149.5)
    h.field("z", -150, 150, -150, 150, 2.2, rim, "Shell")
    if water:
        u, v = grid(180, 60)
        a, rho = u * TAU, 122 * v
        P = np.stack([np.cos(a) * rho, np.sin(a) * rho, 0 * a], -1)
        rings = sum(np.exp(-((np.hypot(P[..., 0] - x, P[..., 1] - y) - r) / 3.0) ** 2) for x, y in ((74, 0), (-74, 0), (0, 74), (0, -74)) for r in (6, 15, 25))
        P[..., 2] = level + 0.7 * rings + 0.5 * pn(P, 26, seed)
        shell(h, P[:-1], 0.6, water, close=True, wear=0.0, part=0.0)


def bowl(h, r, z, seed, mat="Shell", dry=False):
    n = 200

    def out(a, q):
        P = np.stack([np.cos(a) * r, np.sin(a) * r, q], -1)
        t = (q - z) / (r * 0.42)
        return np.maximum(4, r * (0.20 + 0.80 * np.clip(t, 0, 1) ** 0.55)) * (1 + 0.035 * np.abs(np.cos(a * 8)) * t) + 0.35 * fbm(P, 9, seed)
    h.drum(out, z, z + r * 0.42, n, 26, mat=mat, top=lambda P: np.where(np.hypot(P[:, 0], P[:, 1]) < r * 0.93, -r * (0.10 if not dry else 0.2), 0.6 * fbm(P, 9, seed + 1)))
    h.k.torus(r * 0.99, r * 0.035, (0, 0, z + r * 0.42), seg=120, sides=10, mat=mat)


def fish_form(inner, at, turn, s=1.0):
    """A fat sea fish standing on its head, tail in the air."""
    m = T(*at) @ RZ(turn)
    line = [m @ Vector((x * s, y * s, z * s)) for x, y, z in ((30, 0, 10), (24, 0, 4), (12, 0, 6), (6, 0, 24), (14, 0, 48), (8, 0, 72), (-2, 0, 92))]
    inner.tube(np.array([tuple(p) for p in curve(line, 60)]), [5 * s, 9 * s, 13 * s, 13 * s, 10 * s, 6 * s, 3.4 * s], 26, rough=0.02)
    for q in (-1, 1):
        inner.tube(np.array([tuple(m @ Vector(p)) for p in ((-2 * s, 0, 90 * s), (-4 * s, q * 9 * s, 102 * s), (-1 * s, q * 17 * s, 113 * s))]), [4 * s, 4 * s, 1.0 * s], 12, rough=0.0, flat=1.0)


def fountain_fish(h):
    """Three fish carry the upper bowl; four spouts still run."""
    basin(h, 5)
    k = h.k
    block_ring(h, 0.1, 44, 18, 50, 6, 60, "Slate", 2.4)
    k.lathe([(40, 48), (42, 50), (42, 56), (38, 59), (30, 60), (28, 64), (0, 64)], 80, mat="Shell", ang=40)

    def body(inner):
        for q in range(3):
            fish_form(inner, polar(0, 0, 66), 120 * q, 0.86)
    h.fused(body, 1.3, "Brass", 2, rough=0.35, scale=5, seed=3, wear=1.0)
    for q in range(3):
        m = T(0, 0, 66) @ RZ(120 * q) @ SC(0.86)
        for s in (-1, 1):
            k.ball(5, m @ Vector((22, s * 9.0, 11)), 14, 9, mat="Shell")
            k.ball(2.6, m @ Vector((23, s * 10.8, 11.6)), 10, 7, mat="Ink")
        fr = []
        for s in (-1, 1):
            for z in np.linspace(12, 60, 9):
                fr.append(leaf_frame(m @ Vector((12 + 6 * math.sin(z / 14), s * 9 * (1.15 - z / 110), z)), m.to_3x3() @ Vector((0.2, s * 0.6, 1)), 11))
        leaves(h, fr, "Brass", wide=0.5, drop=False)
    bowl(h, 74, 152, 21)
    k.lathe([(70, 0), (30, 0.5), (0, 0.4)], 96, (0, 0, 177.5), mat="Water", ang=80, wear=0.0)
    k.lathe([(12, 172), (13, 178), (9, 182), (8, 196), (12, 200), (12, 204), (7, 208), (6, 214)], 48, mat="Shell", ang=45)
    bowl(h, 30, 212, 23, "Brass")
    # a brass bell flower on top, water over its rim
    k.lathe([(4, 222), (5, 226), (3, 232), (3, 240), (8, 246), (13, 254), (16, 264), (15, 266), (10, 258), (0, 250)], 60, mat="Brass", ang=50, lobe=lambda a, t: 1 + 0.10 * math.cos(6 * a) * (0.45 < t < 0.95))
    k.ball(9, (0, 0, 262), 22, 14, mat="Amber")
    for i in range(4):
        a = 90 * i
        d = Vector(polar(1, a))
        p = curve([d * 72 + Vector((0, 0, 178)), d * 82 + Vector((0, 0, 172)), d * 88 + Vector((0, 0, 130)), d * 90 + Vector((0, 0, 38))], 34)
        h.tube(np.array([tuple(q) for q in p]), [2.6, 2.2, 2.4, 4.2], 14, "Water", 0.22, 9, seed=i, wear=0)
        k.lathe([(4, 0), (5, 2), (3.4, 4), (3.4, 9), (5, 10), (0, 9)], 20, M=T(*(d * 66 + Vector((0, 0, 178)))) @ RZ(a) @ RY(90), mat="Brass")
    n = 16
    for i in range(n):                                        # thin threads from the small bowl
        a = 360 / n * i
        p = curve([polar(30, a, 224.6), polar(34, a, 218), polar(36, a, 180)], 12)
        h.tube(np.array([tuple(q) for q in p]), [0.9, 0.8, 1.1], 8, "Water", 0.2, 6, seed=i, wear=0)
    h.grow = lambda P: 0.75 * (1 - sm(0, 60, P[:, 2] + 16 * pn(P, 40, 3))) + 0.3 * sm(0.1, 0.5, pn(P, 30, 4)) * (P[:, 2] < 180)


def fountain_swan(h):
    """No water left: coins, leaves of tin and a paper boat. A swan of tin still spreads its wings."""
    basin(h, 5, None)
    k, g = h.k, h.rng
    block_ring(h, 0.1, 52, 18, 46, 7, 80, "Slate", 2.4)
    h.drum(lambda a, z: np.interp(z, [44, 48, 54, 60, 92, 98, 104, 110], [46, 47, 40, 30, 24, 30, 36, 34]) + 1.6 * np.abs(np.sin(a * 8)) * sm(60, 64, z) * sm(94, 90, z) + 0.4 * fbm(np.stack([np.cos(a) * 30, np.sin(a) * 30, z], -1), 12, 3), 44, 110, 160, 60, mat="Shell",
           top=lambda P: 1.0 * fbm(P, 12, 5))

    def swan(inner):
        inner.tube(np.array([tuple(p) for p in curve([(-46, 0, 134), (-30, 0, 128), (0, 0, 126), (26, 0, 132), (36, 0, 140)], 40)]), [3, 17, 25, 20, 10], 34, rough=0.01, flat=0.86)
        inner.tube(np.array([tuple(p) for p in curve([(28, 0, 138), (44, 0, 156), (40, 0, 180), (26, 0, 200), (32, 0, 220), (46, 0, 222)], 60)]), [13, 9, 6.6, 5.6, 5.8, 6.6], 22, rough=0.01)
        inner.tube(np.array([(46, 0, 222), (54, 0, 220), (63, 0, 215)]), [6.0, 4.0, 1.8], 16, rough=0.0)
    h.fused(swan, 1.25, "Shell", 2, wear=1.0)
    k.lathe([(4.2, 0), (3.4, 6), (1.4, 14), (0, 15)], 16, M=T(54, 0, 219.4) @ RY(112), mat="Brass")
    for s in (-1, 1):
        k.ball(2.4, (49.5, s * 4.6, 224), 12, 8, mat="Ink")
        for lay, (count, size, out, lift) in enumerate(((13, 74, 1.0, 1.0), (12, 52, 0.95, 0.92), (10, 32, 0.9, 0.84))):
            fr = []
            for i in range(count):
                q = i / (count - 1)
                root = Vector((18 - 36 * q, s * (17 + 3 * lay * 0 + 8 * math.sin(q * 3)), 140 + 6 * lift - 5 * q))
                a = lerp(0.35, 2.3, q)
                way = (-math.sin(a) * 0.5 - 0.62 * q, s * (0.72 + 0.1 * lay), (1.25 - 1.0 * q) * lift)
                fr.append(leaf_frame(root + Vector((0, s * lay * 3.0, 0)), way, size * (0.85 + 0.3 * math.sin(q * math.pi)), 0, up=(0.35, s * 0.9, 0.3)))
            leaves(h, fr, "Linen" if lay == 1 else "Shell", wide=0.15, curl=0.45, fold=0.15, point=1.2, nu=2, nv=10, drop=False)
    tail = [leaf_frame((-40, 0, 134), (-1, 0.16 * i, 0.55 - 0.03 * abs(i)), 34, up=(0.4, 0, 1)) for i in range(-3, 4)]
    leaves(h, tail, "Linen", wide=0.16, curl=0.3, fold=0.2, nv=8, drop=False)
    # what lies on the floor of the basin
    for i in range(130):
        a, r = g.uniform(0, TAU), g.uniform(58, 110)
        k.lathe([(2.6, 0), (2.7, 0.3), (2.5, 0.8), (1.6, 0.6), (0, 0.6)], 14, M=T(math.cos(a) * r, math.sin(a) * r, 19.3) @ RX(g.uniform(-18, 18)) @ RY(g.uniform(-18, 18)), mat="Brass")
    fr, fb = [], []
    for i in range(150):
        a, r = g.uniform(0, TAU), 118 - abs(g.gauss(0, 24))
        (fr if i % 3 else fb).append(leaf_frame((math.cos(a) * r, math.sin(a) * r, 20.5 + max(0, r - 104) * 0.5), (math.cos(a * 7), math.sin(a * 7), g.uniform(0, 0.4)), g.uniform(9, 15)))
    leaves(h, fr, "Kelp", drop=False)
    leaves(h, fb, "Brass", drop=False)
    m = T(-86, -34, 20) @ RZ(40)                              # paper boat
    for s in (-1, 1):
        u, v = grid(16, 6)
        shell(h, put(np.stack([(u - 0.5) * 34 * (1 + 0.25 * v), s * (6.5 * np.sin(u * math.pi) * (0.3 + 0.7 * v)), v * 9 + 4 * np.abs(u - 0.5) ** 2 * 4 * v], -1), m), 0.4, "Paper", wear=0.1)
    k.plate([(-7, 0), (7, 0), (0, 15)], 0.6, M=m @ T(0, 0, 4) @ RX(90), c=0.1, mat="Paper")
    k.lathe([(2, 0), (2, 5), (0, 5)], 12, (0, 0, 274), mat="Brass") if False else None
    h.grow = lambda P: 0.7 * (1 - sm(0, 60, P[:, 2] + 16 * pn(P, 40, 6))) + 0.35 * sm(0.0, 0.4, pn(P, 30, 4)) * (P[:, 2] < 110)


# ---------------------------------------------------------------- Stairs

def stairs(h):
    """Thirteen worn steps rise along the wall to a landing; under it an arch with two barrels and a cat's bowl."""
    k, g = h.k, h.rng
    n, y0, y1, top = 13, -188.0, 72.0, 182.0
    run, rise = (y1 - y0) / n, top / n
    for i in range(n):
        a, z = y0 + run * i, rise * (i + 1)
        dip = lambda X, N, z=z: -2.2 * np.exp(-((X[:, 0] - 4) / 26) ** 2) * (N[:, 2] > 0.5)
        h.stone((-64, a - 2.5, z - rise - (0 if i == 0 else 3)), (52, a + run + 6, z), 2.1, r=2.4, rough=0.7, bites=1.1, corners=0.9, seed=i + 2, mat="Slate" if i % 4 == 1 else "Shell", carve=dip, crack=0.3, shade=g.uniform(0.88, 1.0), skip=("-z",) if i == 0 else ())
    # side wall under the steps, seen from +X
    def side(U, W):
        P = np.stack([U, W], -1)
        line = np.clip((U - y0) / (y1 - y0), 0, 1) * top
        st = [(-190 + 44 * i + 22 * (j % 2), 13 + 26 * j) for j in range(8) for i in range(10)]
        u = U + 200
        row = np.floor(W / 26).astype(int)
        q = (u + 22 * (row % 2)) % 52
        c = np.floor((u + 22 * (row % 2)) / 52).astype(int)
        ins = np.minimum(np.minimum(q, 52 - q), np.minimum(W % 26, 26 - W % 26)) - 0.8
        own = np.stack([hc.nhash(c, row, c * 0, s) for s in (1, 2, 3, 4)], -1)
        r, j = stone_relief(U, W, ins, own, 9, r=2.8, joint=3.2, proud=1.0, rough=0.8, chip=0.8, crack=0.35)
        d = d_arch(U - 126, W, 42, 78)
        ring_ = (d > 0) & (d < 15) & (W > 0)
        a = np.arctan2(W - 78, U - 126)
        gap = np.where(W > 78, np.abs(((a / math.pi * 11) % 1) - 0.5) * 2, np.abs(((W / 19) % 1) - 0.5) * 2)
        H = 46 + r
        H = np.where(ring_, 49.5 - 3.0 * sm(0.86, 0.97, gap) - 1.8 * sm(1.6, 0, d) - 1.8 * sm(13, 15, d) + 0.6 * fbm(P, 12, 3), H)
        H = np.where(d <= 0, -30, H)
        edge = sm(-1, 1.5, line - W)
        return dict(h=H, part=np.where(ring_, 0.3, 0.05 + 0.9 * own[..., 0]), shade=np.where(d <= 0, 0.3, 1 - 0.4 * j * ~ring_), mat=np.where(ring_, h.slot("Slate"), h.slot("Shell")), keep=(line > W - 1.0) & ((d > -1.4)) & (edge > 0))
    h.field("x", y0, 188, 0, 183, 1.6, side, "Shell")
    def end(U, W):
        row = np.floor(W / 26).astype(int)
        q = (U + 200 + 22 * (row % 2)) % 52
        c = np.floor((U + 200 + 22 * (row % 2)) / 52).astype(int)
        ins = np.minimum(np.minimum(q, 52 - q), np.minimum(W % 26, 26 - W % 26)) - 0.8
        own = np.stack([hc.nhash(c, row, c * 0, s) for s in (5, 6, 7, 8)], -1)
        r, j = stone_relief(U, W, ins, own, 10, r=2.8, joint=3.2, proud=1.0, rough=0.8, chip=0.8, crack=0.35)
        return dict(h=185 + r, part=0.05 + 0.9 * own[..., 0], shade=1 - 0.4 * j)
    inner = hc.Hd(h.row)
    inner.mats = h.mats
    inner.field("x", -48, 64, 0, 176, 1.9, end, "Shell", skirt=170.0)
    join(h, inner, RZ(90))
    h.k.box((108, 16, 178), (-9, 169, 89), c=0, mat="Shell", sh=0.6, part=0.0)
    h.k.box((6, 90, 172), (-61, 126, 86), c=0, mat="Slate", sh=0.35, part=0.0)
    # vault under the landing
    u, v = grid(26, 24)
    a = v * math.pi
    shell(h, np.stack([mix(-60, 46, u), 126 + np.cos(a) * 42, 78 + np.sin(a) * 42], -1), 2, "Slate", shade=mix(0.25, 0.7, u))
    for s in (-1, 1):
        k.box((106, 3, 80), (-7, 126 + s * 43.5, 39), c=0, mat="Slate", sh=0.45, part=0.0)
    # landing and its door step
    for i in range(3):
        for j in range(2):
            h.stone((-64 + 39.4 * i, 76 + 56 * j, 172), (-25 + 39.4 * i, 131 + 56 * j, 184), 2.1, r=2.6, rough=0.7, bites=1.0, corners=0.9, seed=60 + i * 2 + j, mat="Shell" if (i + j) % 2 else "Slate", crack=0.4)
    # rail
    path = [(48, y0 + 8, 14 + 62), (48, y1, top + 66), (48, 182, top + 68)]
    lineP = curve([path[0], (48, (y0 + y1) / 2, (14 + top) / 2 + 64), path[1], (48, 100, top + 68), path[2]], 60)
    lineP = [Vector((p.x, p.y, min(p.z, 252))) for p in lineP]
    k.sweep(lineP, 2.6, 12, mat="Wood")
    k.sweep([(48, 182, 250), (-60, 182, 250)], 2.6, 12, mat="Wood")
    scroll_iron(h, T(48, y0 + 6, 70) @ RZ(-90), 7, t=1.8, mat="Brass")
    for i in range(n * 2 + 8):
        y = y0 + 12 + run / 2 * i
        if y > 180:
            break
        foot = min(top, rise * (math.floor((y - y0) / run) + 1)) + (2 if y > y1 else 0)
        z = float(np.interp(y, [p.y for p in lineP], [p.z for p in lineP]))
        k.sweep([(48, y, foot - 1), (48, y, z)], 1.1, 8, mat="Steel", twist=0)
        if i % 3 == 1:
            scroll_iron(h, T(48, y + run / 4, (foot + z) / 2 + 6) @ RZ(90), 5.4, t=0.7)
        if i % 3 == 0:
            k.ball(4.4, (48, y, (foot + z) / 2), 12, 8, mat="Brass")
    for i in range(8):
        k.sweep([(-58 + 13.4 * i, 182, 183), (-58 + 13.4 * i, 182, 250)], 1.1, 8, mat="Steel")
    for x, y in ((48, 182), (48, y0 + 6)):
        z1 = 250 if y > 0 else 76
        k.lathe([(3.4, 0), (3.4, z1 - (182 if y > 0 else 12)), (5, z1 - (180 if y > 0 else 10)), (5.4, z1 - (176 if y > 0 else 6)), (0, z1 - (172 if y > 0 else 2))], 20, (x, y, 182 if y > 0 else 12), mat="Brass", ang=50)
    lantern(h, (48, 182, 0 + 246) if False else (30, 160, 206), 6.0)
    k.lathe([(9, 184), (10, 186), (6, 190), (3, 196)], 28, (30, 160, 0), mat="Steel", ang=45)
    # pots on the steps, barrels in the arch
    for i, x in ((1, -44), (4, -46), (7, -43), (10, -46)):
        z, y = rise * (i + 1), y0 + run * (i + 0.5)
        r = 8.6 + (i % 3)
        k.lathe([(r * 0.7, 0), (r * 0.74, 1), (r, r * 1.5), (r * 1.14, r * 1.55), (r * 1.14, r * 1.9), (r * 0.96, r * 1.9), (0, r * 1.7)], 32, (x, y, z), mat="Leather" if i % 2 else "Shell", ang=40)
        if i % 2:
            for q in range(6):
                p = polar(r * 0.55, 60 * q)
                tulip(h, (x + p[0], y + p[1], z + r * 1.7), g.uniform(11, 20), FLOWERS[q], 3.8, 2)
        else:
            leaf_ball(h, (x, y, z + r * 2.7), r * 1.35, 80, 9)
    for i, (x, y, r, t) in enumerate(((10, 106, 17, 48), (4, 146, 18, 52))):
        h.drum(lambda a, z, r=r, t=t: r * (0.84 + 0.16 * np.sin(np.clip(z / t, 0, 1) * math.pi)) - 0.5 * sm(0.9, 1, np.abs(np.cos(a * 8))) + 0.2 * fbm(np.stack([np.cos(a) * 40, np.sin(a) * 40, z * 0.1], -1), 5, i), 0, t, 80, 26, (x, y), mat="Wood", top=lambda P, r=r, x=x, y=y: np.where(np.hypot(P[:, 0] - x, P[:, 1] - y) < r * 0.75, -2.6, 0))
        for q in (0.12, 0.34, 0.66, 0.88):
            k.lathe([(r * (0.85 + 0.16 * math.sin(q * math.pi)) + 0.5, -1.8), (r * (0.85 + 0.16 * math.sin(q * math.pi)) + 0.9, 0), (r * (0.85 + 0.16 * math.sin(q * math.pi)) + 0.5, 1.8)], 64, (x, y, t * q), mat="Steel")
    h.grow = lambda P: 0.6 * (1 - sm(0, 70, P[:, 2] + 20 * pn(P, 34, 3)))


# ---------------------------------------------------------------- Lines over the lane

def pulley(h, at, way):
    k = h.k
    x, y, z = at
    k.lathe([(6, -0.8), (6, 0.8), (0, 1.0)], 20, M=T(x, y + way * 0.8, z) @ RX(90), mat="Steel")
    k.sweep([(x, y, z), (x, y - way * 9, z)], 1.3, 8, mat="Steel")
    k.lathe([(4.6, -1.6), (4.8, -1.2), (3.6, -0.3), (3.6, 0.3), (4.8, 1.2), (4.6, 1.6)], 26, M=T(x, y - way * 10, z) @ RY(90), mat="Brass")


def line_washing(h):
    kinds = [("sheet", 74, 66, "Linen", None), ("shirt", 46, 50, "Shell", None), ("trousers", 34, 66, "Kelp", None), ("sheet", 56, 58, "Linen", "Cloth"), ("shirt", 44, 48, "Cloth", None), ("sheet", 30, 34, "Paper", None), ("sheet", 66, 62, "Shell", None), ("shirt", 36, 40, "Linen", None), ("trousers", 32, 60, "Leather", None), ("sheet", 48, 44, "Kelp", "Linen"), ("sheet", 26, 30, "Linen", None)]
    order = [[0, 1, 5, 2, 3, 4, 10, 6], [9, 7, 6, 8, 1, 0, 10, 5]]
    for i, x in enumerate((-19, 19)):
        a, b = (x, -396, 332 - 5 * i), (x, 396, 326 + 5 * i)
        P = slack(a, b, 22, 90)
        h.k.sweep([tuple(p) for p in P], 0.75, 7, mat="Linen", sh=0.8)
        h.k.sweep([(p[0], p[1], p[2] + 5.5 - 4.4 * abs(p[1]) / 396 * 0) for p in slack(a, b, 6, 60)], 0.6, 6, mat="Linen", sh=0.75)
        for s, p in ((-1, a), (1, b)):
            pulley(h, (p[0], s * 399.5, p[2] + 2), s)
        y = -330 + 24 * i
        for n, q in enumerate(order[i]):
            kind, w, long, mat, band = kinds[q]
            z = float(np.interp(y + w / 2, P[:, 1], P[:, 2]))
            washing(h, y, y + w, z, min(long, z - 207), x, mat, kind, n + i * 9 + 1, 3.6 * (1 if i else -1), band)
            y += w + h.rng.uniform(12, 34)


def line_festival(h):
    """What was hung up for the last evening: pennants of cloth and paper lamps, two of them still lit."""
    k, g = h.k, h.rng
    mats = ("Cloth", "Linen", "Kelp", "Linen", "Leather", "Shell")
    for i, (x0, x1, za, zb, sag) in enumerate(((-28, 28, 334, 322, 26), (28, -28, 326, 334, 34))):
        P = slack((x0, -396, za), (x1, 396, zb), sag, 120)
        k.sweep([tuple(p) for p in P], 0.9, 7, mat="Linen", sh=0.8)
        for s, p in ((-1, P[0]), (1, P[-1])):
            pulley(h, (p[0], s * 399.5, p[2]), s)
        s_ = np.linspace(0, 1, len(P))
        for n in range(26):
            t = (n + 0.8) / 27
            c = np.array([np.interp(t, s_, P[:, q]) for q in range(3)])
            if n % 6 == 3:
                r = 12.5 if n % 12 == 3 else 10
                z = c[2] - r - 8
                k.sweep([tuple(c), (c[0], c[1], z + r)], 0.35, 5, mat="Steel")
                rows = 10

                def side(a, q, r=r, z=z):
                    v = (q - (z - r)) / (2 * r)
                    return np.maximum(2.6, r * 1.06 * np.sqrt(np.clip(1 - (2 * v - 1) ** 2, 0, 1)) + 0.55 * np.sin(v * rows * TAU))
                lit = (n + i) % 3 != 1
                h.drum(side, z - r, z + r, 40, 64, (c[0], c[1]), mat="Amber" if lit else "Paper", shade=lambda V, z=z, r=r: 0.55 + 0.45 * np.exp(-((V[:, 2] - z + 2) / (r * 0.7)) ** 2) if lit else 0.9 + 0 * V[:, 2], wear=0.1)
                for q in (-1, 1):
                    k.lathe([(3.2, -1), (3.4, 0), (3.2, 1), (0, 1.2)], 20, (c[0], c[1], z + q * r), mat="Wood")
                for q in range(5):
                    p = polar(1.6, 72 * q)
                    k.sweep([(c[0] + p[0], c[1] + p[1], z - r), (c[0] + p[0] * 1.6, c[1] + p[1] * 1.6, z - r - 8)], 0.4, 5, mat="Cloth")
                continue
            w, long = 20, g.uniform(26, 32)
            u, v = grid(10, 14)
            y = (u - 0.5) * w * (1 - v * 0.96)
            blow = 5 * v ** 1.5 * math.sin(n * 1.7 + i) + 1.4 * np.sin(v * 5 + n) * v
            y2 = c[1] + (u - 0.5) * w * (1 - v * 0.96)
            zline = np.interp(c[1] + (u - 0.5) * w, P[:, 1], P[:, 2])
            xl = np.interp(y2, P[:, 1], P[:, 0])
            stripe = None
            shell(h, np.stack([xl + blow, y2, zline * (1 - v) + (c[2] - long) * v], -1), 0.6, mats[n % 6], stripe, wear=0.15, shade=g.uniform(0.85, 1))
            del y


# ---------------------------------------------------------------- Trees

def tree_grate(h, r=62):
    k = h.k
    k.lathe([(r - 6, 0), (r, 0), (r + 0.6, 2.4), (r - 0.6, 3.4), (r - 5.4, 3.4), (r - 6, 2.6)], 96, closed=True, mat="Steel", ang=35)
    k.lathe([(20, 0), (25, 0), (25, 3), (20, 3)], 64, closed=True, mat="Steel", ang=35)
    for i in range(36):
        k.sweep(curve([polar(24, 10 * i, 1.8), polar((r + 24) / 2, 10 * i + 7, 1.8), polar(r - 5, 10 * i + 4, 1.8)], 8), 1.5, 7, mat="Steel", sh=0.9)
    k.torus((r + 22) / 2, 1.3, (0, 0, 2), seg=80, sides=6, mat="Steel")


def tree_plane(h):
    """A wide plane tree: patched bark of tin, leaves stamped in four sizes, round seeds of brass."""
    tree_grate(h, 58)
    rng = random.Random(5)
    tips = []
    line = tin_trunk(h, [(0, 0, 0), (3, 1, 50), (-3, 0, 104), (2, 0, 150)], [15, 11, 9.5, 9], 4, 2)
    del line
    for i in range(5):
        a = TAU * i / 5
        branches(h, rng, (2, 0, 144 - 6 * (i % 2)), (math.cos(a) * 0.9, math.sin(a) * 0.9, 0.9), 52, 6.0, 2, tips, lift=0.35, spread=0.7, seg=14)
    pts = [p for p, d in tips]
    far = max(np.linalg.norm(p[:2]) for p in pts)
    squeeze = min(1.0, 80 / far)
    frames, brass, seeds = [], [], []
    clouds = [(np.array([math.cos(TAU * i / 7 + 0.3) * R, math.sin(TAU * i / 7 + 0.3) * R, 216 + 16 * (i % 3)]), 30 + 3 * (i % 2)) for i, R in enumerate((64, 70, 62, 72, 60, 70, 66))]
    clouds += [(np.array([math.cos(TAU * i / 4) * 36, math.sin(TAU * i / 4) * 36, 268 + 9 * (i % 2)]), 34) for i in range(4)] + [(np.array([0, 0, 306.0]), 30)]
    for c, r in clouds:
        n = int(r * 1.7)
        for i in range(n):
            up = 1 - 1.55 * (i + 0.5) / n
            q = math.sqrt(max(0, 1 - up * up))
            a = 2.39996 * i + c[0]
            d = np.array([math.cos(a) * q, math.sin(a) * q, up])
            p = c + d * r * np.array([0.95, 0.95, 0.72])
            way = d + np.array([0, 0, -0.25]) + np.array([rng.uniform(-0.5, 0.5) for _ in range(3)])
            f = leaf_frame(p, way, rng.uniform(15, 23), rng.uniform(-40, 40), up=tuple(d + np.array([0, 0, 0.8])))
            (brass if rng.random() < 0.07 else frames).append(f)
        if rng.random() < 0.7:
            seeds.append(c + np.array([rng.uniform(-10, 10), rng.uniform(-10, 10), -r * 0.62]))
    leaves(h, frames, "Kelp", wide=0.50, curl=0.45, fold=0.28, drop=False, nu=2, nv=6)
    leaves(h, brass, "Brass", wide=0.50, curl=0.45, fold=0.28, drop=False, nu=2, nv=6)
    for p in seeds:
        h.k.sweep([tuple(p), (p[0], p[1], p[2] - 12)], 0.4, 5, mat="Steel")
        h.k.ball(7, (p[0], p[1], p[2] - 15), 16, 10, mat="Brass")
    winding_key(h, T(10, 0, 62) @ RY(90), 15)
    h.grow = lambda P: 0.4 * (1 - sm(0, 30, P[:, 2]))


def tree_willow(h):
    """Long ribbons of rolled tin hang from bent boughs and ring against each other."""
    tree_grate(h, 58)
    k = h.k
    rng = random.Random(9)
    tin_trunk(h, [(4, 0, 0), (-4, 3, 60), (4, -2, 120), (0, 0, 176)], [16, 11.5, 10, 9], 6, 2)
    boughs, fur = [], []
    for i in range(11):
        a = TAU * i / 11 + rng.uniform(-0.2, 0.2)
        R = rng.uniform(72, 100)
        top = rng.uniform(300, 336)
        P = curve([(0, 0, 168 + 3 * (i % 3)), (math.cos(a) * R * 0.3, math.sin(a) * R * 0.3, 250), (math.cos(a) * R * 0.68, math.sin(a) * R * 0.68, top), (math.cos(a) * R, math.sin(a) * R, top - 26)], 44)
        P = np.array([tuple(p) for p in P])
        h.tube(P, [5, 3.2, 2.0, 1.0], 12, "Steel", 0.07, 9, seed=i, wear=0.7, shade=0.7)
        boughs.append(P)
        for q in range(12, 44):
            for _ in range(3):
                t = rng.uniform(0, TAU)
                fur.append(leaf_frame(P[q], (math.cos(t) + 0.5 * math.cos(a), math.sin(t) + 0.5 * math.sin(a), rng.uniform(-0.5, 0.7)), rng.uniform(13, 20)))
    P = np.array([tuple(p) for p in curve([(0, 0, 172), (4, 2, 250), (0, 0, 318)], 40)])
    h.tube(P, [7, 4, 1.4], 14, "Steel", 0.07, 9, wear=0.9)
    boughs.append(P)
    fr, fb = [], []
    for i in range(150):
        b = boughs[i % len(boughs)]
        s = b[int(rng.uniform(0.42, 1.0) * (len(b) - 1))]
        out = nrm((s[0] + 0.1, s[1] + 0.1, 0))
        long = rng.uniform(70, 150)
        long = min(long, s[2] - 104)
        n = 8
        t = np.linspace(0, 1, n)
        swing = rng.uniform(4, 15)
        line = np.stack([s[0] + out[0] * swing * np.sin(t * 2.0) + 2.4 * np.sin(t * 6 + i), s[1] + out[1] * swing * np.sin(t * 2.0) + 2.4 * np.cos(t * 5 + i), s[2] - long * t], -1)
        side = np.array([-out[1], out[0], 0])
        tw = rng.uniform(-1.6, 1.6)
        u = np.linspace(-1, 1, 2)
        wv = np.cos(tw * t)[:, None] * side + np.sin(tw * t)[:, None] * np.array([out[0], out[1], 0])
        w = 4.6 * np.sin(math.pi * np.clip(0.20 + 0.76 * t, 0, 1)) ** 0.8 + 0.5
        shell(h, line[:, None] + wv[:, None] * (u[None, :] * w[:, None])[..., None], 0.4, "Kelp", shade=rng.uniform(0.72, 1.0), wear=0.9)
        for q in np.linspace(0.08, 1.0, 11) * (n - 1):
            for s2 in (-1, 1):
                d = np.array([*(side[:2] * s2 * 0.75), -1.0]) + 0.3 * np.array([rng.uniform(-1, 1), rng.uniform(-1, 1), 0])
                (fb if i % 13 == 0 else fr).append(leaf_frame(line[int(q)] + (line[min(n - 1, int(q) + 1)] - line[int(q)]) * (q % 1), d, rng.uniform(9, 14), up=(out[0], out[1], 0.3)))
    broad = [leaf_frame(P[q], (0.8 * math.cos(q * 2.4 + j) + 0.5 * P[-1][0] / 90, 0.8 * math.sin(q * 2.4 + j) + 0.5 * P[-1][1] / 90, 0.35), 25 + 5 * math.sin(q)) for j, P in enumerate(boughs) for q in range(14, len(P), 3)]
    leaves(h, broad, "Kelp", wide=0.30, curl=0.5, nu=2, nv=3, drop=False)      # these and the ribbons are the crown of the light version
    leaves(h, fur, "Kelp", wide=0.17, curl=0.4, nu=1, nv=4, drop=True)
    leaves(h, fr, "Kelp", wide=0.15, curl=0.25, nu=1, nv=4, drop=True)
    leaves(h, fb, "Brass", wide=0.15, curl=0.25, nu=1, nv=4, drop=True)
    winding_key(h, T(9, 2, 58) @ RY(90), 15)
    h.grow = lambda P: 0.4 * (1 - sm(0, 30, P[:, 2]))


def tree_palm(h):
    """A palm out of a catalogue: a ringed trunk, blades cut from sheet, a bunch of wax fruit."""
    tree_grate(h, 58)
    k = h.k
    rng = random.Random(3)
    line = curve([(6, 0, 0), (10, 2, 60), (4, 0, 130), (-6, 0, 200), (-6, 0, 248)], 120)
    L = np.array([tuple(p) for p in line])
    s = np.linspace(0, 1, 120)
    R = np.interp(s, [0, 0.05, 0.2, 0.9, 1], [17, 13.5, 11, 8.5, 10]) * (1 + 0.13 * ((s * 24) % 1) ** 1.6)
    h.tube(L, R, 30, "Steel", 0.03, 9, wear=1.0, shade=0.9)
    for i in range(0, 24, 4):
        j = min(118, int((i + 1) / 24 * 119))
        k.torus(R[j] * 1.02, 1.0, M=aim(L[j + 1] - L[j - 1], L[j]), seg=36, sides=7, mat="Brass")
    top = L[-1]
    fr = []
    for i in range(19):
        a = 2.39996 * i
        lift = lerp(1.25, 0.10, i / 18)
        reach = lerp(66, 98, (i / 18) ** 0.6)
        d = np.array([math.cos(a), math.sin(a), 0])
        p = curve([tuple(top), tuple(top + d * reach * 0.35 + np.array([0, 0, 52 * lift + 14])), tuple(top + d * reach * 0.8 + np.array([0, 0, 50 * lift - 8])), tuple(top + d * reach * 1.08 + np.array([0, 0, 18 * lift - 46]))], 40)
        P = np.array([tuple(q) for q in p])
        P[:, 2] = np.minimum(P[:, 2], 337)
        h.tube(P, [2.6, 1.8, 0.7], 9, "Kelp", 0.05, 8, wear=0.9, shade=0.85)
        side = np.array([-d[1], d[0], 0])
        tan = np.gradient(P, axis=0)
        for q in range(4, 40):
            f = q / 39
            size = 30 * math.sin(min(1, f * 1.15 + 0.12) * math.pi) ** 0.7 + 7
            for s2 in (-1, 1):
                way = side * s2 * 1.0 + nrm(tan[q]) * 0.75 + np.array([0, 0, -0.28 - 0.25 * f])
                fr.append(leaf_frame(P[q], way, size * rng.uniform(0.9, 1.08), up=(0, 0, 1)))
    for i in range(9):
        a = 2.39996 * i + 0.5
        for q in range(16):
            f = q / 15
            p = top + np.array([math.cos(a) * (3 + 26 * f * f), math.sin(a) * (3 + 26 * f * f), 4 + 60 * f - 10 * f * f])
            for s2 in (-1, 1):
                fr.append(leaf_frame(p, (-math.sin(a) * s2 + 0.5 * math.cos(a), math.cos(a) * s2 + 0.5 * math.sin(a), 0.9), 20 * (1 - 0.55 * f), up=(math.cos(a), math.sin(a), 0.6)))
    leaves(h, fr, "Kelp", wide=0.085, curl=-0.18, fold=0.5, nu=1, nv=5, point=1.0, drop=False)
    k.ball((24, 24, 26), tuple(top), 20, 12, mat="Kelp", sh=0.6)
    for i in range(16):
        a, q = 2.4 * i, rng.uniform(5, 14)
        c = top + np.array([12 + math.cos(a) * q * 0.7, math.sin(a) * q, -14 - 1.2 * i])
        k.sweep([tuple(top), tuple(c)], 0.5, 5, mat="Steel")
        pear(h, T(*c) @ RX(180 + rng.uniform(-20, 20)), 4.8, "Amber" if i % 3 else "Bone", 0.8)
    winding_key(h, T(20, 2, 66) @ RY(90), 15)
    h.grow = lambda P: 0.4 * (1 - sm(0, 30, P[:, 2]))


# ---------------------------------------------------------------- Roofs that stand behind a wall

def chimney(h, x, y, z0, z1, seed, pots=3, w=30, d=52):
    k = h.k
    z = z0
    i = 0
    while z < z1 - 14:
        t = min(17, z1 - 14 - z)
        half = i % 2 == 0
        for a, b in (((-d / 2, 2) if half else (-d / 2, -4)), ((2.6, d / 2) if half else (-3.4, d / 2))):
            h.stone((x - w / 2, y + a, z), (x + w / 2, y + b, z + t - 0.7), 2.3, r=2.0, rough=0.7, bites=0.9, corners=0.7, seed=seed + i + a, mat="Shell" if (i + int(a)) % 3 else "Slate", crack=0.2)
        z += t
        i += 1
    for q, (g, t) in enumerate(((3, 5), (6, 5), (2, 4))):
        zz = z1 - 14 + (0, 5, 10)[q]
        h.stone((x - w / 2 - g, y - d / 2 - g, zz), (x + w / 2 + g, y + d / 2 + g, zz + t), 2.2, r=1.6, rough=0.5, bites=0.8, corners=0.6, seed=seed + 40 + q, mat="Slate", crack=0.2)
    for i in range(pots):
        yy = y + (i - (pots - 1) / 2) * d / pots
        r = 6.4
        t = (22, 17, 25)[i % 3]
        k.lathe([(r, 0), (r * 1.1, 1), (r * 0.9, 3), (r * 0.84, t - 5), (r * 1.12, t - 4), (r * 1.12, t - 1), (r * 0.94, t), (r * 0.72, t - 1), (r * 0.7, 2), (0, 2)], 32, (x, yy, z1), mat="Leather", ang=45, lobe=lambda a, q: 1 + 0.05 * math.cos(8 * a) * (0.3 < q < 0.6))


def cornice(h, r, z0, z1, seed):
    """Square body of a house from outside, z0 to z1, half width r, with a moulded edge."""
    for q in range(4):
        def fn(U, W, q=q):
            P = np.stack([U + 500 * q, W], -1)
            t = (W - z0) / (z1 - z0)
            H = r - 6 + 0.35 * facets(P, 24, seed, 0.07) + 0.7 * fbm(P, 70, seed + 1)
            H = H + ridge(W - (z1 - 6), 5, 8.5) + ridge(W - (z1 - 17), 4, 4)
            tooth = (np.abs((U + 200) % 18 - 9) < 5) & (W > z1 - 28) & (W < z1 - 20)
            H = np.where(tooth, np.maximum(H, r - 1.5), H)
            return dict(h=H, part=0.2, shade=0.95 - 0.2 * sm(z0 + 40, z0, W) + 0 * t)
        inner = hc.Hd(h.row)
        inner.mats = h.mats
        inner.field("x", -r, r, z0, z1, 2.4, fn, "Shell", skirt=0)
        join(h, inner, RZ(90 * q))
    h.k.box((r * 2 - 14, r * 2 - 14, z1 - z0 - 2), (0, 0, (z0 + z1) / 2), c=0, mat="Shell", sh=0.5, part=0.0)


def roof_gable(h):
    """Two long slopes of slate, a dormer with a light in it, two chimneys, a brass cock that is really a fish."""
    k = h.k
    cornice(h, 186, 0, 64, 1)
    e, zr, zb = 194, 226, 62
    V = np.array([(-186, -184, zb - 6), (186, -184, zb - 6), (0, -184, zr - 5), (-186, 184, zb - 6), (186, 184, zb - 6), (0, 184, zr - 5)], float)
    h.add(V, np.array([(0, 1, 2), (3, 5, 4)]), "Shell", 0.2, 0.9)
    h.add(V, np.array([(1, 4, 5, 2), (0, 2, 5, 3), (0, 3, 4, 1)]), "Wood", 0.0, 0.4)
    for s in (1, -1):
        slates(h, -188, 188, (s * e, zb - 2), (s * 2, zr), 13, 21, "Slate", 20 + s, "flat", lost=0.012, slip=0.03, over=1.55, thick=2.4)
    ridge_tiles(h, 0, zr + 3, 14, -190, 190, 8.5)
    for y in (-190, 190):                                     # barge boards
        for s in (1, -1):
            L = math.hypot(e, zr - zb)
            plank(h, (0, -3, -7), (L + 4, 3, 7), "Wood", y + s, M=T(0, y, zr + 1) @ (RZ(0) if s > 0 else RZ(180)) @ RY(math.degrees(math.atan2(zr - zb, e))), res=2.6)
    gutter(h, 192, zb - 6, -188, 188, 5.5)
    # dormer on the +X slope
    y0, x1, zf = -44, 150, 98
    k.box((100, 78, 70), (x1 - 52, y0, zf + 36), c=1.5, mat="Shell", sh=0.9)
    m = T(x1 - 1, y0, 0)
    k.plate([(-39, zf + 68), (39, zf + 68), (0, zf + 100)], 6, M=m @ RZ(90) @ RX(90), c=0.8, mat="Shell")
    u, v = grid(30, 40)
    P = np.stack([x1 + 3.4 + 0.4 * pn(np.stack([u * 40, v * 56, 0 * u], -1), 12, 3), y0 + (u - 0.5) * 42, zf + 8 + 56 * v], -1)
    shell(h, P, 1, "Amber", shade=0.55 + 0.4 * np.exp(-(((u - 0.5) / 0.4) ** 2 + ((v - 0.35) / 0.4) ** 2)), wear=0.1)
    for yy in (-21, 0, 21):
        k.box((3.4, 3 if yy else 2, 58), (x1 + 5, y0 + yy, zf + 36), c=0.5, mat="Wood")
    for zz in (7, 27, 46, 65):
        k.box((3.4, 45, 2.6), (x1 + 5, y0, zf + zz), c=0.5, mat="Wood")
    for s in (-1, 1):
        shutter(h, y0 + s * 23, zf + 8, 19, 56, s, 170, x1 + 7, "Kelp", int(9 + s))
        slates(h, x1 - 112, x1 + 8, (s * 48, zf + 64), (s * 1, zf + 104), 4, 17, "Slate", 40 + s, "round", M=T(0, y0, 0) @ RZ(-90) @ SC(1, 1, 1) if False else T(0, y0, 0) @ Matrix(((0, 1, 0, 0), (1, 0, 0, 0), (0, 0, 1, 0), (0, 0, 0, 1))), lost=0)
    k.sweep([(x1 - 110, y0, zf + 107), (x1 + 9, y0, zf + 107)], 4, 12, mat="Slate")
    k.lathe([(3, 0), (5, 3), (2, 8), (4, 12), (0, 20)], 20, (x1 + 6, y0, zf + 106), mat="Brass")
    chimney(h, -40, 128, 150, 270, 3, 3)
    chimney(h, 62, 116, 130, 236, 8, 2, 26, 38)
    k.sweep([(0, -120, zr), (0, -120, 292)], 1.6, 10, mat="Steel")
    fish = [(-22, 0), (-13, 6), (0, 9), (12, 7), (20, 1.5), (30, 9), (28, 0), (30, -9), (20, -1.5), (12, -6), (0, -8), (-13, -5)]
    k.plate(fish, 2.2, M=T(0, -120, 286) @ RZ(64) @ RX(90), c=0.6, mat="Brass")
    k.sweep([(-22, -120, 266), (22, -120, 266)], 1.0, 8, mat="Brass")
    k.sweep([(0, -142, 266), (0, -98, 266)], 1.0, 8, mat="Brass")
    h.grow = lambda P: 0.45 * sm(0.0, 0.45, pn(P, 70, 8)) * sm(70, 110, P[:, 2]) * sm(230, 190, P[:, 2])


def roof_garden(h):
    """Slates on four steep sides; on the flat part somebody keeps tin lettuce, a chair and a tank for rain that never falls."""
    k, g = h.k, h.rng
    cornice(h, 186, 0, 56, 3)
    zt = 142
    for q in range(4):
        m = RZ(90 * q)
        slates(h, 0, 0, (194, 54), (146, zt), 7, 20, "Slate", 50 + q, "round", taper=lambda t: (-190 + 44 * t, 190 - 44 * t), M=m, thick=2.4, lost=0.008)
        V = np.array([(188, -188, 50), (188, 188, 50), (142, 142, zt - 2), (142, -142, zt - 2)], float)
        h.add(V, np.array([(0, 1, 2, 3)]), "Wood", 0.0, 0.4, M=m)
        k.sweep([m @ Vector((194, 194, 55)), m @ Vector((147, 147, zt))], 3.6, 12, mat="Brass")
        k.sweep([m @ Vector((147, -147, zt + 1)), m @ Vector((147, 147, zt + 1))], 3.2, 12, mat="Brass")
        for i in range(17):                                   # rail
            y = -140 + 17.5 * i
            k.sweep([m @ Vector((140, y, zt)), m @ Vector((140, y, zt + 34))], 1.2, 7, mat="Steel")
        k.sweep([m @ Vector((140, -140, zt + 34)), m @ Vector((140, 140, zt + 34))], 2.0, 10, mat="Steel")
        k.lathe([(4, 0), (4, 36), (6, 38), (3, 42), (6, 48), (0, 54)], 24, m @ Vector((140, 140, zt)), mat="Brass", ang=50)

    def deck(U, V):
        P = np.stack([U, V], -1)
        n = np.floor((U + 150) / 15).astype(int)
        q = (U + 150) % 15
        gap = np.minimum(q, 15 - q)
        return dict(h=zt - 0.5 + 0.7 * (hc.nhash(n, n * 0, n * 0, 3) - 0.5) - 1.8 * sm(1.1, 0.3, gap) + 0.4 * fbm(P * np.array([6, 1]), 40, 4, 2), part=0.05 + 0.9 * hc.nhash(n, n * 0, n * 0, 5), shade=0.9 - 0.35 * sm(1.2, 0.4, gap))
    h.field("z", -145, 145, -145, 145, 2.4, deck, "Wood")
    # two round-headed windows in the +X slope
    for y in (-78, 78):
        k.box((44, 50, 56), (160, y, 92), c=1.4, mat="Shell", sh=0.95)
        u, v = grid(24, 28)
        shell(h, np.stack([183.4 + 0 * u, y + (u - 0.5) * 34, 70 + v * 42], -1), 1, "Amber" if y < 0 else "Glass", shade=0.8, wear=0.1)
        for yy in (-17, 0, 17):
            k.box((3, 2.2, 44), (184.4, y + yy, 91), c=0.4, mat="Wood")
        for zz in (70, 91, 112):
            k.box((3, 36, 2.2), (184.4, y, zz), c=0.4, mat="Wood")
        u, v = grid(24, 26)
        a = v * math.pi
        shell(h, np.stack([mix(128, 190, u), y + np.cos(a) * 29, 118 + np.sin(a) * 15], -1), 1.6, "Steel", wear=0.9)
    # beds of tin
    for i, (x, y, w, d, kind) in enumerate(((-96, -70, 56, 120, 0), (-96, 78, 56, 90, 1), (92, 84, 64, 76, 2))):
        for s in (-1, 1):
            plank(h, (x + s * w / 2 - 2, y - d / 2, zt), (x + s * w / 2 + 2, y + d / 2, zt + 16), "Wood", 60 + i + s)
            plank(h, (x - w / 2, y + s * d / 2 - 2, zt), (x + w / 2, y + s * d / 2 + 2, zt + 16), "Wood", 70 + i + s)
        k.box((w - 4, d - 4, 3), (x, y, zt + 12), c=0.4, mat="Silt")
        nx, ny = int(w / 17), int(d / 17)
        for a in range(nx):
            for b in range(ny):
                p = (x - w / 2 + (a + 0.5) * w / nx, y - d / 2 + (b + 0.5) * d / ny, zt + 13)
                if kind == 0:
                    fr = [leaf_frame(p, (math.cos(2.4 * q), math.sin(2.4 * q), 0.35 + 0.16 * q), 12 - 0.55 * q) for q in range(13)]
                    leaves(h, fr, "Moss" if (a + b) % 3 == 0 else "Kelp", wide=0.55, curl=0.5, fold=-0.2, drop=False)
                elif kind == 1:
                    tulip(h, p, g.uniform(16, 26), FLOWERS[(a + b * 2) % 6], 5, 3)
                else:
                    k.sweep([p, (p[0], p[1], p[2] + 38)], 0.8, 6, mat="Wood")
                    fr = [leaf_frame((p[0], p[1], p[2] + 5 * q), (math.cos(2.4 * q), math.sin(2.4 * q), 0.3), 13) for q in range(8)]
                    leaves(h, fr, "Kelp", wide=0.4, drop=False)
                    for q in range(3):
                        k.ball(5.4, (p[0] + 5 * math.cos(2 * q), p[1] + 5 * math.sin(2 * q), p[2] + 12 + 9 * q), 14, 9, mat="Amber" if q == 1 else "Cloth")
    # tank
    x, y = 78, -82
    for sx in (-1, 1):
        for sy in (-1, 1):
            plank(h, (-3.4, -3.4, 0), (3.4, 3.4, 58), "Wood", sx + sy * 2 + 90, M=T(x + sx * 30, y + sy * 30, zt))
        k.sweep([(x + sx * 30, y - 30, zt + 6), (x + sx * 30, y + 30, zt + 52)], 1.2, 7, mat="Steel")
        k.sweep([(x - 30, y + sx * 30, zt + 52), (x + 30, y + sx * 30, zt + 6)], 1.2, 7, mat="Steel")
    k.box((78, 78, 5), (x, y, zt + 59), c=1, mat="Wood")
    h.drum(lambda a, z: 37 - 0.9 * sm(0.90, 0.99, np.abs(np.cos(a * 14))) + 0.25 * fbm(np.stack([np.cos(a) * 90, np.sin(a) * 90, z * 0.1], -1), 6, 3), zt + 61, zt + 124, 200, 30, (x, y), mat="Wood")
    for zz in (68, 90, 112):
        k.lathe([(37.4, -2.4), (38.4, -1.6), (38.4, 1.6), (37.4, 2.4)], 90, (x, y, zt + zz), mat="Steel")
    k.lathe([(42, zt + 122), (43, zt + 124), (22, zt + 140), (4, zt + 151), (3, zt + 154), (0, zt + 157)], 60, (x, y, 0), mat="Kelp", ang=35, lobe=lambda a, t: 1 + 0.02 * math.cos(20 * a))
    for q in range(20):
        p = [Vector((x, y, 0)) + Vector(polar(r, 18 * q, zz)) for r, zz in ((42.6, zt + 125), (22, zt + 141), (5, zt + 151))]
        k.sweep(p, 0.8, 6, mat="Kelp")
    k.sweep(curve([(x + 30, y + 24, zt + 66), (x + 44, y + 30, zt + 60), (x + 44, y + 40, zt + 20), (x + 20, y + 70, zt + 6)], 26), 2.2, 12, mat="Brass")
    # deck chair
    for s in (-1, 1):
        plank(h, (-1.6, -1.6, 0), (1.6, 1.6, 66), "Wood", 101 + s, M=T(-20, 6 + s * 17, zt + 1) @ RY(50))
        plank(h, (-1.6, -1.6, 0), (1.6, 1.6, 54), "Wood", 104 + s, M=T(28, 6 + s * 15, zt + 1) @ RY(-56))
    u, v = grid(24, 30)
    P = np.stack([mix(28, -15, 1 - v) * 1.0 + 0, 6 + (u - 0.5) * 30, zt + 38 - 26 * np.sin(np.clip(v, 0, 1) * math.pi) ** 0.8 * (1 - 0.25 * v) + 0], -1)
    shell(h, P, 0.8, stripe=[("Linen", "Cloth")[(i // 4) % 2] for i in range(24)], wear=0.1)
    chimney(h, -20, -100, zt - 6, zt + 74, 12, 2, 26, 40)
    h.grow = lambda P: 0.4 * sm(0.0, 0.45, pn(P, 70, 8)) * sm(56, 70, P[:, 2]) * sm(150, 130, P[:, 2])


def roof_dome(h):
    """Somebody looked at the glass sky every night: a ribbed dome of brass and tin, its slit still open."""
    k, g = h.k, h.rng
    cornice(h, 186, 0, 70, 5)
    block_n = 5
    for i in range(block_n):
        for j in range(block_n):
            s = 366 / block_n
            x, y = -183 + s * (i + 0.5), -183 + s * (j + 0.5)
            h.stone((x - s / 2 + 0.6, y - s / 2 + 0.6, 62), (x + s / 2 - 0.6, y + s / 2 - 0.6, 74 + g.uniform(-0.8, 0.8)), 3.2, r=2.6, rough=0.7, bites=0.8, corners=0.8, seed=i * 5 + j, mat="Slate" if (i + j) % 2 else "Shell", crack=0.4, shade=0.85, skip=("-z",))
    for q in range(4):                                        # low wall with openings, balls on the corners
        m = RZ(90 * q)
        for i in range(9):
            y = -168 + 42 * i
            if i in (4,) and q == 0:
                continue
            k.lathe([(5, 0), (5.6, 2), (3.6, 5), (6, 12), (6.4, 17), (3.6, 25), (4.6, 28), (5, 30)], 24, m @ Vector((176, y, 74)), mat="Shell", ang=50)
        h.stone((168, -183, 104), (185, 183, 111), 2.6, r=2.4, rough=0.7, bites=1.4, corners=1, seed=70 + q, mat="Shell", crack=0.3, M=m)
        k.box((22, 22, 40), m @ Vector((176, 176, 92)), c=2, mat="Shell")
        k.ball(20, m @ Vector((176, 176, 121)), 26, 16, mat="Brass")

    def drum_(a, z):
        P = np.stack([np.cos(a) * 128, np.sin(a) * 128, z], -1)
        n = 12
        t = (a / TAU * n + 0.5) % 1
        u = (t - 0.5) * TAU * 128 / n
        d = d_arch(u, z, 13, 118)
        d = np.where(z < 88, 9, d)
        col = ridge(np.abs(u) - 28, 4.5, 5)
        H = np.interp(z, [72, 78, 82, 140, 144, 150, 156], [134, 134, 127, 127, 131, 137, 136]) + col * (z > 82) * (z < 142)
        return np.where(d < 0, 121, H + ridge(d - 2.4, 2.4, 2.2) * (d < 5)) + 0.4 * fbm(P, 16, 3)
    h.drum(drum_, 72, 156, 360, 44, mat="Shell")
    for i in range(12):
        a = 30 * i + 0.0
        u, v = grid(12, 22)
        w = np.radians(a) + (u - 0.5) * 22 / 122
        z = 90 + v * 40
        shell(h, np.stack([np.cos(w) * 122.4, np.sin(w) * 122.4, z], -1), 1, "Amber" if i % 3 != 1 else "Glass", shade=0.55 + 0.35 * np.exp(-((v - 0.3) / 0.4) ** 2), wear=0.1)
        k.sweep([polar(124, a, 88), polar(124, a, 131)], 1.2, 7, mat="Wood")
        k.sweep([polar(124, a - 5, 108), polar(124, a + 5, 108)], 1.2, 7, mat="Wood")
    slit = math.radians(38)
    R = 132.0

    def dome(D):
        a = np.arctan2(D[..., 1], D[..., 0])
        P = D * R
        el = np.arcsin(np.clip(D[..., 2], -1, 1))
        t = (a / TAU * 24) % 1
        seam = np.minimum(t, 1 - t) * TAU * R * np.cos(el) / 24
        rib = 3.0 * sm(2.6, 1.4, seam)
        row = np.abs((el / (math.pi / 2) * 7) % 1 - 0.5) > 0.47
        dent = -2.6 * np.clip(pn(P, 28, 5) - 0.1, 0, 1)
        nail = np.sqrt(np.clip(1 - (np.hypot(seam - 5, ((el / (math.pi / 2) * 42) % 1 - 0.5) * 5) / 1.4) ** 2, 0, 1)) * 1.1
        # the slit: a strip through the top in the direction 38 degrees
        x, y = P[..., 0] * math.cos(slit) + P[..., 1] * math.sin(slit), -P[..., 0] * math.sin(slit) + P[..., 1] * math.cos(slit)
        open_ = (np.abs(y) < 24) & (x > -10)
        rim = (np.abs(y) < 29) & (x > -15) & ~open_
        H = np.where(open_, R - 26, np.where(rim, R + 4.5, R + rib + dent + nail - 0.8 * row))
        n = np.floor(a / TAU * 24).astype(int)
        mat = np.where(open_, h.slot("Ink"), np.where(rim, h.slot("Brass"), np.where((n % 4 == 0), h.slot("Brass"), h.slot("Kelp"))))
        return dict(h=np.where(D[..., 2] < -0.05, R * 0.9, H), mat=mat, shade=np.where(open_, 0.25, 0.95), part=0.05 + 0.9 * hc.nhash(n, n * 0, n * 0, 4))
    h.globe(dome, 300, 160, M=T(0, 0, 152) @ SC(1, 1, 0.86))
    k.lathe([(133, 150), (139, 152), (139, 158), (134, 161)], 180, mat="Brass", ang=40)
    # telescope through the slit
    m = T(0, 0, 176) @ RZ(38) @ RY(42)
    k.lathe([(16, 30), (16, 92), (19, 94), (19, 100), (17, 102), (17, 134), (22, 137), (23, 147), (20, 148), (18, 143), (0, 143)], 64, M=m, mat="Brass", ang=40)
    k.lathe([(17.6, 143.4), (9, 146), (0, 147)], 48, M=m, mat="Glass")
    for z in (70, 118):
        k.torus(18.0, 1.6, M=m @ T(0, 0, z), seg=48, sides=8, mat="Steel")
    k.lathe([(14, 262), (15, 265), (9, 269), (5, 274), (6, 279), (3, 284), (0, 299)], 32, (-34, -26, -4), mat="Brass", ang=50)
    # star chart left on the floor, a stool, a lamp
    lantern(h, (150, -140, 90), 6.4)
    h.grow = lambda P: 0.45 * sm(0.0, 0.45, pn(P, 60, 8)) * (P[:, 2] < 150)


# ---------------------------------------------------------------- Bell posts

def post_tram(h):
    """The tram bell: a crooked iron post, a rope with a knot, a painted board."""
    k = h.k
    block_ring(h, 0.1, 42, 0, 12, 6, 3, "Slate", 2.2)
    h.drum(lambda a, z: np.interp(z, [10, 13, 18, 26, 34, 40, 46, 60], [24, 25, 17, 12, 9, 10.5, 7, 6]) * (1 + 0.10 * np.cos(a * 4) * sm(30, 14, z)), 10, 60, 90, 50, mat="Steel")
    line = curve([(0, 0, 56), (1, 0, 130), (-2, 0, 210), (-8, 0, 262), (-2, 0, 296), (14, 0, 306), (25, 0, 298), (26, 0, 290)], 100)
    h.tube(np.array([tuple(p) for p in line]), [6.4, 5.4, 4.8, 4.4, 4.0, 3.4, 2.8], 26, "Steel", 0.03, 9, wear=0.9)
    for z, r in ((62, 8), (70, 7), (160, 7), (214, 7)):
        k.lathe([(r * 0.8, -3), (r, -1.6), (r, 1.6), (r * 0.8, 3)], 36, (float(np.interp(z, [56, 130, 210, 262], [0, 1, -2, -8])), 0, z), mat="Brass", ang=45)
    scroll_iron(h, T(4, 0, 262), 11, t=1.5, tail=[(12, 0, 14), (8, 0, 28), (0, 0, 40)])
    bell(h, T(26, 0, 288), 15.5, seg=64)
    k.sweep(curve([(26, 0, 262), (25, 1, 230), (27, 2, 190), (24, 0, 150), (25, 0, 128)], 40), 1.1, 9, mat="Linen")
    t = np.linspace(0, 1, 60)
    a = t * TAU * 3
    h.tube(np.stack([25 + np.cos(a) * 1.7, np.sin(a) * 1.7, 128 - 12 * t], -1), 1.7, 9, "Linen", 0.05, 4)
    fr = [leaf_frame((25, 0, 117), (math.cos(q), math.sin(q), -2.0), 12) for q in np.linspace(0, TAU, 12)]
    leaves(h, fr, "Cloth", wide=0.10, curl=0.2, drop=False)
    m = T(5.5, 0, 186) @ RZ(90) @ RX(90)                      # board with a tram cut in brass
    k.plate([(-30, -18), (30, -18), (34, 0), (30, 18), (-30, 18), (-34, 0)], 2.6, M=m, c=0.6, mat="Kelp")
    k.plate([(-31.5, -19.5), (31.5, -19.5), (36, 0), (31.5, 19.5), (-31.5, 19.5), (-36, 0)], 1.4, M=m @ T(0, 0, -1), c=0.4, mat="Brass")
    k.plate(round_rect(38, 17, 4), 1.2, M=m @ T(0, 1, 1.8), c=0.3, mat="Brass")
    for x in (-12.5, -4.2, 4.2, 12.5):
        k.plate(round_rect(6, 7, 1.2), 0.8, M=m @ T(x, 3, 2.6), c=0.2, mat="Ink", sh=0.5)
    for x in (-10, 10):
        k.lathe([(4, 0), (4, 1.4), (0, 1.8)], 20, M=m @ T(x, -9, 1.6), mat="Brass")
    clock_face(h, T(6.5, 0, 226) @ RZ(90) @ RX(90), 12, 5.25, lit=True)
    lantern(h, (-26, 0, 232), 6.2)
    k.sweep(curve([(-6, 0, 256), (-18, 0, 262), (-26, 0, 258), (-26, 0, 248)], 16), 1.5, 9, mat="Steel")
    k.lathe([(3, 0), (4.6, 2), (2, 6), (3.6, 10), (0, 15)], 20, (12, 0, 304.5), mat="Brass")
    h.grow = lambda P: 0.55 * (1 - sm(0, 40, P[:, 2]))


def post_frame(h):
    """Three bells in a frame of heavy timber under a small roof of slates: low, middle and one that is cracked."""
    k = h.k
    for i, (x, y) in enumerate(((-22, -22), (22, -22), (-22, 22), (22, 22))):
        h.stone((x - 21, y - 21, 0), (x + 21, y + 21, 13), 2.0, r=2.6, rough=0.9, bites=1.4, corners=1, seed=i, mat="Slate" if i % 3 else "Shell", skip=("-z",))
    for s in (-1, 1):
        plank(h, (-6, s * 30 - 6, 12), (6, s * 30 + 6, 272), "Wood", s + 5, bites=1.0, res=2.1)
        for q in (-1, 1):
            plank(h, (-3.6, -4.6, 0), (3.6, 4.6, 74), "Wood", s * 3 + q + 20, M=T(q * 34, s * 30, 12) @ RY(-q * 25))
        plank(h, (-41, s * 30 - 5.4, 12), (41, s * 30 + 5.4, 21), "Wood", s + 30)
    for z, t in ((254, 11), (172, 9), (108, 8)):
        plank(h, (-5, -42, z), (5, 42, z + t), "Wood", z)
        for s in (-1, 1):
            k.lathe([(2.4, 0), (2.6, 1), (0, 1.8)], 8, M=T(6.0, s * 30, z + t / 2) @ RY(90), mat="Steel")
    for z, r in ((252, 21), (170, 16), (106, 12.5)):
        bell(h, T(0, 0, z - r * 0.18), r, "Brass" if r != 16 else "Steel", seg=64)
    k.sweep(curve([(0, 3, 214), (12, 5, 160), (15, 4, 110), (12, 3, 60)], 30), 1.1, 9, mat="Linen")
    k.sweep(curve([(0, -3, 143), (9, -6, 110), (12, -6, 74)], 24), 1.0, 9, mat="Linen")
    for p in ((12, 3, 57), (12, -6, 71)):
        k.ball((5, 5, 9), p, 14, 10, mat="Cloth")
    V = np.array([(-40, -44, 270), (40, -44, 270), (0, -44, 306), (-40, 44, 270), (40, 44, 270), (0, 44, 306)], float)
    h.add(V, np.array([(0, 1, 2), (3, 5, 4)]), "Wood", 0.0, 0.5)
    h.add(V, np.array([(1, 4, 5, 2), (0, 2, 5, 3), (0, 3, 4, 1)]), "Wood", 0.0, 0.5)
    for s in (1, -1):
        slates(h, -45, 45, (s * 44.5, 270), (s * 1, 308), 4, 11, "Slate", 30 + s, "round", thick=1.5, lost=0)
    k.sweep([(0, -45, 311), (0, 45, 311)], 3.4, 12, mat="Brass")
    for s in (-1, 1):
        k.ball(7, (0, s * 41, 316), 16, 10, mat="Brass")
    h.grow = lambda P: 0.6 * (1 - sm(0, 60, P[:, 2] + 10 * pn(P, 24, 3)))


# ---------------------------------------------------------------- Landmark: the Evening Sun

def tiny_house(h, x, y, z, w, d, t, turn, seed, lit=True, fine=None):
    """fine: a second kit for what the light version leaves out."""
    k, f_ = h.k, fine or h.k
    m = T(x, y, z) @ RZ(turn)
    k.box((w, d, t), M=m @ T(0, 0, t / 2), c=0, mat="Shell", sh=h.rng.uniform(0.8, 1.0))
    f_.box((w + 2, d + 2, 2), M=m @ T(0, 0, t), c=0.6, mat="Wood")
    r = w * 0.62
    for s in (-1, 1):
        k.box((math.hypot(w / 2 + 2, r), d + 2.4, 1.6), M=m @ T(s * (w / 4 + 0.4), 0, t + r / 2 + 0.2) @ RY(s * math.degrees(math.atan2(r, w / 2 + 2))), c=0, mat=("Leather", "Brass", "Kelp", "Cloth", "Slate")[seed % 5], sh=0.95)
        for j in range(5):
            f = j / 5
            f_.box((w / 2 * 0.30, d + 3, 1.0), M=m @ T(s * (w / 2 + 1.4) * (1 - f * 0.98), 0, t + 1.6 + r * f) @ RY(s * math.degrees(math.atan2(r, w / 2)) * 0.86), c=0.25, mat=("Leather", "Brass", "Kelp", "Cloth", "Slate")[seed % 5], sh=h.rng.uniform(0.9, 1.0))
    k.plate([(-w / 2, 0), (w / 2, 0), (0, r * 0.98)], d - 1, M=m @ T(0, 0, t) @ RX(90), c=0, mat="Shell", sh=0.85)
    f_.sweep([m @ Vector((0, -d / 2 - 1.6, t + r + 1.2)), m @ Vector((0, d / 2 + 1.6, t + r + 1.2))], 1.2, 8, mat="Slate")
    if seed % 2:
        k.box((3.8, 3.8, r + 4), M=m @ T(w * 0.22, d * 0.2, t + r * 0.7), c=0, mat="Slate")
    for face in (0, 90, 180, 270):                             # few windows, large enough to be seen by the hero's side
        wide = d if face % 180 == 0 else w
        off = (w if face % 180 == 0 else d) / 2
        n = 2 if wide > 20 else 1
        for i in range(n):
            for j in range(2 if t > 24 else 1):
                yy = (i + 0.5) * wide / n - wide / 2
                on = h.rng.random() < 0.78 and lit
                (k if face in (0, 90) else f_).box((1.0, 5.6, 8.2), M=m @ RZ(face) @ T(off + 0.2, yy, 9 + 13.5 * j), c=0, mat="Amber" if on else "Ink", sh=1.0 if on else 0.5)
                f_.box((1.6, 7.6, 1.5), M=m @ RZ(face) @ T(off + 0.6, yy, 4.2 + 13.5 * j), c=0, mat="Wood")


def landmark(h):
    """The Evening Sun. The town's founders built it to show how the light would go round. It stopped on the evening side and nobody could bring it home."""
    k, g = h.k, h.rng
    f = type(k)("fine", h.row["mat"])                          # small work that only the rich version shows
    # steps
    block_ring(h, 238, 326, 0, 24, 26, 3, "Slate", 7.6, "Shell", r=5.2)
    block_ring(h, 170, 252, 22, 50, 18, 40, "Shell", 7.0, start=6, r=4.5)
    # a brass ring of the hours lies in the second step
    k.lathe([(218, 48), (236, 48), (236, 51.6), (234.6, 52.4), (219.4, 52.4), (218, 51.6)], 200, closed=True, mat="Brass", ang=35)
    for i in range(48):
        big = i % 4 == 0
        f.box((13 if big else 7, 2.6 if big else 1.6, 1.6), M=RZ(7.5 * i) @ T(227, 0, 52.6), c=0.3, mat="Slate", sh=0.7)

    def wall(a, z):
        P = np.stack([np.cos(a) * 170, np.sin(a) * 170, z], -1)
        n = 16
        t = (a / TAU * n) % 1
        u = (t - 0.5) * TAU * 170 / n
        d = d_box(u, z, 24, 21, 8, 0, 82)
        H = np.interp(z, [46, 52, 58, 62, 104, 108, 114, 120, 124], [180, 180, 172, 168, 168, 172, 180, 181, 177])
        fan = np.hypot(u, z - 64)
        th = np.arctan2(z - 64, u)
        relief = 3.6 * (0.35 + 0.65 * np.abs(np.cos(th * 7))) * sm(27, 21, fan) * (d < -2)
        joint = sm(1.8, 0.5, np.minimum(t, 1 - t) * TAU * 170 / n) * (z > 60) * (z < 106)
        return H - 3.4 * sm(0.6, -1.5, d) + relief - 2 * joint + 0.7 * fbm(P, 22, 5) + 0.4 * facets(P, 15, 6, 0.09, False) - np.clip(fbm(P, 22, 8, 3) - 0.24, 0, 1) * 13
    h.drum(wall, 46, 124, 360, 34, mat="Shell", top=lambda P: 1.2 * fbm(P, 24, 3) - 2.4 * cracks(P, 70, 4, 2.2, 0.4))
    # hill with the small town
    LEVELS = ((146, 122), (106, 146), (70, 170), (36, 194))       # outer edge and height of each terrace
    hill = lambda r: np.interp(np.asarray(r, float), [0, 36, 38.5, 70, 72.5, 106, 108.5, 146], [194, 194, 170, 170, 146, 146, 122, 122])

    def ground(U, V):
        P = np.stack([U, V], -1)
        rho, a = np.hypot(U, V), np.arctan2(V, U)
        lane = np.min([np.abs(rho - q) for q in (74, 110, 40)], 0)            # a lane along the foot of every terrace wall
        stair = np.abs(((a / TAU + 0.625) * 4) % 1 - 0.5) / 4 * TAU * rho      # and four stairs straight up
        r = (lane < 4.5) | (stair < 5.0)
        H = hill(rho) + np.where(stair < 5.0, (np.interp(rho, [22, 36, 46, 70, 82, 106, 118, 146], [194, 194, 170, 170, 146, 146, 122, 122]) // 3) * 3 - hill(rho) + 1.0, np.where(r, 0.3, 1.0 * fbm(P, 11, 7)))
        return dict(h=H, mat=np.where(r, h.slot("Slate"), np.where(pn(P, 30, 9) > 0.12, h.slot("Moss"), h.slot("Shell"))), part=np.where(r, 0.4, 0.0), shade=np.where(r, 0.9, 1.0), keep=rho < 147)
    h.field("z", -148, 148, -148, 148, 3.1, ground, "Moss")
    n = 0
    for (outer, z0), count, w, d, tall in zip(LEVELS[:3], (16, 12, 8), (31, 27, 22), (22, 21, 19), (25, 28, 30)):
        inner = outer - 34                                     # houses stand in rows, gables to the viewer, a gap at every stair
        for i in range(count):
            q = (i + 0.5) / count * 4
            a = 45 + 90 * (int(q) + 0.5) + (q % 1 - 0.5) * 90 * 0.80
            rho = inner + 9 + d / 2
            x, y, _ = polar(rho, a, 0)
            tiny_house(h, x, y, z0 - 1, w * (0.92 if i % 3 else 1.06), d, tall + (0, 9, 4, -4)[(i * 3 + count) % 4], a + 90, n, fine=f)
            n += 1
        for i in range(4):                                     # one tree beside every stair
            for s2 in (-1, 1):
                x, y, _ = polar(outer - 6, 90 * i + 45 + s2 * math.degrees(10 / (outer - 6)), 0)
                k.lathe([(1.0, 0), (1.0, 5), (5.4, 6), (4.6, 13), (2.4, 21), (0, 26)], 12, (x, y, z0), mat="Kelp", ang=60)
    # tower in the middle, and the clock on it
    z = 192
    for w, t in ((34, 54), (29, 46), (25, 30)):
        h.stone((-w / 2, -w / 2, z), (w / 2, w / 2, z + t), 1.9, r=1.4, rough=0.6, bites=0.9, corners=0.7, seed=z, mat="Shell")
        k.box((w + 5, w + 5, 3.4), (0, 0, z + t + 1), c=1, mat="Slate")
        z += t + 2.6
    for q in range(4):
        clock_face(h, RZ(90 * q) @ T(13.4, 0, z - 18) @ RZ(90) @ RX(90), 9.5, 5.25, lit=True)
        for j in range(3):
            f.box((1.4, 5, 11), RZ(90 * q) @ Vector((16.6 - 1.4 * (j > 1), 0, 212 + 24 * j)), c=0.4, mat="Amber" if (q + j) % 2 else "Ink", sh=0.8)
    k.lathe([(17, 0), (18, 2), (12, 12), (7, 26), (3, 40), (1.2, 52), (0, 60)], 8, (0, 0, z - 1), mat="Slate", ang=25, spin=22.5)
    k.ball(5, (0, 0, z + 58), 16, 10, mat="Brass")
    # the great bell of glass is gone: eight ribs and a few shards are left
    zc = 420
    prof = [(176, 122), (172, 150), (166, 220), (150, 300), (116, 370), (62, 410), (20, 424)]
    for i in range(8):
        a = 45 * i + 22.5
        if i == 6:
            line = curve([polar(r, a, zz) for r, zz in prof[:3]] + [tuple(Vector(polar(150, a + 5, 236)))], 24)
            k.sweep(line, [4.4, 4, 2.4], 12, mat="Brass")
            continue
        k.sweep(curve([polar(r, a, zz) for r, zz in prof], 50), [4.6, 4.0, 3.4], 14, mat="Brass")
        for q in range(7):
            p = Vector(polar(*[(174, a, 130), (171, a, 160), (168, a, 200), (161, a, 245), (149, a, 302), (126, a, 356), (84, a, 398)][q]))
            f.lathe([(5.4, -2.4), (6, 0), (5.4, 2.4)], 20, M=aim(p - Vector((0, 0, 200)), p), mat="Brass")
    for r, zz in ((177, 125), (167, 214), (20, 424)):
        k.torus(r, 3.4 if r > 20 else 6, (0, 0, zz), seg=170, sides=10, mat="Brass")
    k.lathe([(22, 418), (24, 426), (16, 434), (10, 440), (12, 446), (6, 452), (0, 454)], 48, mat="Brass", ang=50)
    for i in range(26):                                       # glass that still sits in its frame
        a = g.uniform(0, 360)
        low = i % 5
        base, tall, wide = 128 if low else 217, g.uniform(16, 62), g.uniform(7, 17)
        R = 176 if low else 168
        k.plate([(-wide, 0), (wide, 0), (g.uniform(-0.7, 0.7) * wide, tall), (-wide * g.uniform(0.5, 0.9), tall * g.uniform(0.3, 0.8))], 1.2, M=RZ(a) @ T(R, 0, base) @ RZ(90) @ RX(90 + 4), c=0.2, mat="Glass")
    # the arc with its teeth
    rx, zt, foot = 292.0, 734.0, 60.0
    way = lambda t: Vector((math.cos(t) * rx, 0, foot + math.sin(t) * (zt - foot)))
    ts = np.linspace(0, math.pi, 160)
    for y in (-15, 15):
        k.sweep([way(t) + Vector((0, y, 0)) for t in ts], 1.0, section=[(-9, -3.4), (9, -3.4), (9, 3.4), (-9, 3.4)], up=(0, 1, 0), mat="Brass", ang=35, twist=0)
    for i in range(1, 60):
        t = math.pi * i / 60
        tan = way(t + 0.01) - way(t - 0.01)
        m = T(*way(t)) @ Matrix((tan.normalized(), Vector((0, 1, 0)), tan.normalized().cross(Vector((0, 1, 0))))).transposed().to_4x4()
        (f if i % 2 else k).box((4.0, 30, 4.0), M=m, c=0.8 if i % 2 else 0, mat="Steel")
        if i % 5 == 0:
            for s in (-1, 1):
                f.lathe([(6.4, 0), (6.8, 1.4), (4, 3), (0, 3.6)], 24, M=T(0, s * 18.4, 0) @ m @ RX(-90 * s), mat="Brass")
    for s in (-1, 1):                                         # its feet
        h.stone((s * 292 - 34, -46, 0), (s * 292 + 34, 46, 74), 3.6, r=5, rough=1.3, bites=1.6, corners=1.4, seed=77 + s, mat="Slate", skip=("-z",))
        h.stone((s * 292 - 26, -36, 74), (s * 292 + 26, 36, 100), 3.0, r=4, rough=1.1, bites=1.4, corners=1.2, seed=87 + s, mat="Shell")
        for y in (-1, 1):
            k.sweep(curve([(s * 292, y * 62, 0), (s * 290, y * 50, 80), (s * 288, y * 24, 168)], 24), [7, 5, 4], 14, mat="Brass")
    # the sun
    t0 = math.radians(56)
    c = way(t0) + Vector((0, 0, 0))
    R = 58
    face = T(*c) @ RZ(-45) @ RX(26)                            # it turns its face a little to the viewer

    def ball(D):
        a, el = np.arctan2(D[..., 1], D[..., 0]), np.arcsin(np.clip(D[..., 2], -1, 1))
        P = D * R
        t = (a / TAU * 14) % 1
        rib = np.minimum(t, 1 - t) * TAU * R * np.cos(el) / 14 < 3.2
        band_ = np.abs((el / math.pi * 6) % 1 - 0.5) > 0.42
        cage = rib | band_ | (np.abs(el) > 1.25)
        return dict(h=np.where(cage, R + 2.2 + 0.5 * pn(P, 9, 3), R - 3 + 0.6 * pn(P, 12, 4)), mat=np.where(cage, h.slot("Brass"), h.slot("Amber")), shade=np.where(cage, 0.95, 0.80 + 0.2 * pn(P, 20, 5)), part=np.where(cage, 0.3, 0.6))
    h.globe(ball, 120, 68, M=T(*c))
    h.drop[-1][:] = True                                       # the light version gets a plain lamp in a cage of rings instead
    k.ball(2 * R - 9, tuple(c), 26, 16, mat="Amber", sh=0.9)
    for i in range(7):
        k.torus(R + 0.2, 1.9, M=T(*c) @ RZ(180 / 7 * i) @ RX(90), seg=30, sides=4, mat="Brass")
    k.torus(R + 0.2, 2.4, tuple(c), seg=30, sides=4, mat="Brass")
    for lay, (n, r0, r1, w, off) in enumerate(((16, 70, 156, 15, 0), (16, 70, 116, 11, 11.25))):
        for i in range(n):
            a = 360 / n * i + off
            m = face @ RX(90) @ RZ(a)
            u, v = grid(4, 14)
            s = (u - 0.5) * 2
            half = w * (1 - v) ** 0.9 * (1.0 if lay == 0 else 0.9) + 0.4
            bend = (9 * np.sin(v * math.pi * 1.7) * (1 if i % 2 else -1)) if lay == 0 else 0 * v
            P = np.stack([mix(r0, r1, v), s * half + bend * v, 5 * (1 - np.abs(s)) * (1 - 0.6 * v)], -1)
            for flip in (1, -1):
                Q = P.copy()
                Q[..., 2] *= flip
                shell(h, put(Q if flip > 0 else Q[::-1], m), 1.6, "Brass", wear=1.0, shade=0.92)
    k.lathe([(66, -5), (74, -6), (77, -3), (77, 3), (74, 6), (66, 5)], 110, M=face @ RX(90), closed=True, mat="Brass", ang=40)
    for i in range(28):
        f.rivet(face @ RX(90) @ Vector(polar(71.5, 360 / 28 * i, 5.6)), face.to_3x3() @ Vector((0, -1, 0)), 2.4, 12)
        f.rivet(face @ RX(90) @ Vector(polar(71.5, 360 / 28 * i, -5.6)), face.to_3x3() @ Vector((0, 1, 0)), 2.4, 12)
    # carriage: wheels on the rack, a chain to the crank below
    tan = math.degrees(math.atan2(math.cos(t0) * (zt - foot), -math.sin(t0) * rx))
    for d in (-0.13, 0.13):
        p = way(t0 + d)
        parts.gear(h, T(*p) @ RX(90), 24, 18, 26, "Steel", 5)
        for s in (-1, 1):
            k.box((70, 5, 13), M=T(*(way(t0 + d / 2) + Vector((0, s * 24, 0)))) @ RY(-tan), c=1.4, mat="Brass")
    lo = Vector((292, 0, 130))
    h.k = f
    parts.chain(h, [way(t0 - 0.17) + Vector((0, 34, 0)), Vector((262, 34, 330)), Vector((284, 34, 140))], 3.0)
    h.k = k
    parts.wheel(h, T(292, 44, 134) @ RX(-90), 34, 3.4, "Brass", 6)
    k.sweep([(292, -30, 134), (292, 46, 134)], 4, 14, mat="Steel")
    # moon and small stars on the other side, for balance
    q = way(math.radians(128))
    m = T(*(q + Vector((6, 14, 4)))) @ RZ(-45) @ RX(26) @ RX(90)
    crescent = [polar(38, a)[:2] for a in np.linspace(60, 300, 40)] + [(polar(33, a)[0] + 15, polar(33, a)[1]) for a in np.linspace(286, 74, 36)]
    k.plate(crescent, 9, M=m, c=2.2, mat="Shell")
    for i in range(5):
        p = way(math.radians(146 + 5.6 * i))
        L = 34 + 13 * ((i * 2) % 3)
        k.sweep([p, p - Vector((0, 0, L))], 0.8, 6, mat="Steel")
        k.lathe([(0, -3), (9, 0), (0, 3)], 80, M=T(*(p - Vector((0, 0, L + 8)))) @ RZ(-45 + 9 * i) @ RX(90), mat="Brass", ang=25, lobe=lambda a, t: 0.45 + 0.55 * abs(math.cos(2.5 * a)) ** 3)
    # finial on the top of the arc
    k.lathe([(9, 0), (11, 4), (6, 10), (4, 22), (9, 30), (12, 38), (8, 46), (3, 52), (2, 78), (0, 96)], 40, tuple(way(math.pi / 2) + Vector((0, 0, 8))), mat="Brass", ang=50)
    # tulips of tin between the steps, letters somebody left
    h.k = f
    for i in range(48):
        a = g.uniform(0, 360)
        if min(abs((a - q + 180) % 360 - 180) for q in (0, 180)) < 12:
            continue
        p = polar(g.uniform(256, 306), a, 23)
        tulip(h, p, g.uniform(13, 26), FLOWERS[i % 6], 5, 2)
    h.k = k
    for i in range(8):
        a = 45 * i + 22.5
        p = polar(202, a, 50)
        k.lathe([(9, 0), (10, 2), (6, 7), (5, 22), (8, 26), (6, 30)], 28, p, mat="Slate", ang=45)
        lantern(h, (p[0], p[1], 98), 8.6)
    h._take_kit()
    h.k = f
    h._take_kit()
    h.drop[-1][:] = True
    h.grow = lambda P: 0.55 * (1 - sm(10, 110, P[:, 2] + 40 * pn(P, 70, 3)))


PIECES = {
    "SM_Town_Landmark_HD": (landmark, 7900, 2048),
    "SM_Town_Balcony_HD": (balcony_iron, 5600, 1024),
    "SM_Town_Balcony_HD2": (balcony_wood, 5600, 1024),
    "SM_Town_TramStop_HD": (tram_stop, 7800, 1024),
    "SM_Town_Fountain_HD": (fountain_fish, 7600, 1024),
    "SM_Town_Fountain_HD2": (fountain_swan, 7600, 1024),
    "SM_Town_Stairs_HD": (stairs, 7000, 1024),
    "SM_Town_ClothesLine_HD": (line_washing, 5200, 1024),
    "SM_Town_ClothesLine_HD2": (line_festival, 5200, 1024),
    "SM_Town_TinTree_HD": (tree_plane, 7800, 1024),
    "SM_Town_TinTree_HD2": (tree_willow, 7800, 1024),
    "SM_Town_TinTree_HD3": (tree_palm, 7800, 1024),
    "SM_Town_Roofs_HD": (roof_gable, 6400, 1024),
    "SM_Town_Roofs_HD2": (roof_garden, 7800, 1024),
    "SM_Town_Roofs_HD3": (roof_dome, 7000, 1024),
    "SM_Town_BellPost_HD": (post_tram, 4200, 1024),
    "SM_Town_BellPost_HD2": (post_frame, 4600, 1024),
}
