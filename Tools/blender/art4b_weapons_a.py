"""Weapons of the wizard and the bellwarden. See art4b_weapons_kit.py for the space they are drawn in."""
import math

import numpy as np

import kit_hd_core as core
from art4b_weapons_kit import I4, RX, RY, RZ, SC, T, TAU, X_AXIS, Vector, Matrix, aim, arc, curve, lerp, polar, raw, wob


# ---------------------------------------------------------------- Wizard

def tide_crook(k):
    """Driftwood that bends over like a breaking wave, and the drop it holds."""
    big = k.vary("curl", 1.0, 0.15)
    head = [(0, 0, 58), (-2.5, 0, 70), (-3, 0, 84), (3, 0, 98), (16, 0, 106), (30, 0, 101), (36, 0, 88), (31, 0, 76), (21, 0, 73), (15, 0, 79)]
    head = [(x * big, y, 58 + (z - 58) * big) for x, y, z in head]
    path = [(0.6, 0.4, -78), (-0.8, 0.5, -52), (0.5, -0.6, -24), (0, 0, 0), (0, 0, 22), (0.8, 0.3, 42)] + head
    k.drift(-78, 80, lambda t: lerp(2.3, 2.9, min(1, t * 1.6)) * (1 if t < 0.72 else lerp(1.35, 0.42, (t - 0.72) / 0.28)), path=path, knots=7, seed=2, most=24000, few=1700)
    k.grip(-9, 9, 2.75)
    c = (19 * big, 0, 58 + 31 * big)
    metal = k.T if k.rich else "Brass"
    # the drop
    k.lathe([(0, -7.4), (4.4, -5.0), (5.9, -1.4), (5.2, 2.4), (2.6, 6.6), (0.9, 10.2), (0, 11.4)], 18, M=T(*c) @ RY(14), mat="Glass" if k.rich == 0 else k.H)
    if k.rich == 0:                                          # a net float, hung on a cord
        k.ball(3.6, c, 10, 7, mat="Amber")
        k.rope([(c[0] + 2, 0, c[2] + 9), (c[0] + 4, 0, c[2] + 13), (c[0] + 3, 0, c[2] + 17)], 0.7)
        for a in range(4):
            k.sweep([T(*c) @ RY(14) @ Vector(polar(r, 90 * a, z)) for r, z in ((0.4, -7.7), (4.7, -5), (6.2, -1.4), (5.5, 2.4), (2.8, 6.6), (1.1, 10.2))], 0.22, 5, mat="Linen")
        k.wind(50, 57, 3.3, 0.6)
    else:
        k.torus(6.5, 0.45, M=T(*c) @ RY(14) @ T(0, 0, -1), seg=26, mat=metal)
        k.torus(6.5, 0.45, M=T(*c) @ RY(14) @ RX(90), seg=26, mat=metal)
    line = curve(head, 60)
    spray = {0: 0, 1: 5, 2: 9}[k.rich]
    for i in range(spray):                                   # foam that flies off the back of the wave
        j = int(lerp(12, 44, i / max(1, spray - 1)))
        d = (line[j + 1] - line[j - 1]).normalized()
        out = Vector((-d.z, 0, d.x))
        size = (9 if k.rich == 1 else 12) * (0.65 + 0.5 * math.sin(math.pi * (i + 0.5) / spray))
        k.leaf(aim(out, line[j] + out * 1.2) @ (RZ(0) if d.z > 0 or True else I4), size)
    if k.rich:
        for z in (30, 57):
            k.collar(z, 2.9, big=1.1)
        k.dress(33, 54, 2.7)
        k.crown(T(0, 0, 57), 2.6, 5, 8, 26)
    if k.rich == 2:
        k.halo(T(c[0], 0, c[2]) @ RX(90), 27 * big, 100, a0=200)
        for i in range(5):                                   # smaller drops that never fall
            a = -100 - 22 * i
            k.ball(2.4 - 0.32 * i, (c[0] + 14 * math.cos(math.radians(a)), 3 * math.sin(i * 2), c[2] - 2 + 17 * math.sin(math.radians(a)) - i * 1.5), 10, 7, mat=k.H)
    for i in range(k.n(12, 6)):
        a = k.dice("shells%d" % i)
        z = a.uniform(-74, -48)
        p = polar(2.7, a.uniform(0, 360), z)
        k.barnacle(p, (p[0], p[1], 0.8), a.uniform(0.8, 1.7))
    k.pommel(-78, 2.4, "spike")
    k.light(*c)
    k.tip(c[0], 0, c[2] + 12)


def orrery_staff(k):
    k.shaft(-78, 56, 2.4, k.pick("shaft", "octagon", "pipe", "fluted"))
    k.grip(-9, 9, 2.6)
    k.pommel(-78, 2.4)
    k.collar(30, 2.5)
    c = T(0, 0, 87)
    metal = "Brass" if k.rich == 0 else k.T
    k.lathe([(2.3, 52), (4.6, 54), (5.4, 57.5), (3.6, 60), (2.2, 63), (2.0, 68), (3.0, 70)], 20, mat=metal)
    k.gear(8.4, 18, 1.6, hole=0.45, spokes=5, M=T(0, 0, 59), mat="Brass")
    k.gear(4.2, 10, 1.4, hole=0.4, spokes=0, M=T(11.6, 0, 59) @ RZ(18), mat="Steel")
    k.lathe([(1.0, 55), (1.0, 62), (0, 62.6)], 10, at=(11.6, 0, 0), mat="Steel")
    k.sweep([(4, 0, 55.6), (8, 0, 54.6), (11.6, 0, 55.4)], 0.9, 7, mat=metal)
    R = 19.5
    head = k.mark()
    for a in (0, 180):                                       # the meridian that carries it all
        raw(k, [Vector((R * math.sin(math.radians(b)), 0, 87 - R * math.cos(math.radians(b)))) for b in np.linspace(0, 180, k.n(34, 14))], 1.0, k.n(8, 5), flat=1.6, up=(1, 0, 0), M=RZ(a), mat=metal)
    for i in range(k.n(36, 12)):
        a = 360 * i / k.n(36, 12)
        k.box((0.5, 2.4, 1.2 if i % 3 else 2.2), M=c @ RY(a) @ T(R + 0.7, 0, 0), c=0, mat="Slate", sh=0.5)
    tilts = [(23, 0, 16.4, 0.65)] + ([(-38, 30, 13.6, 0.55)] if k.rich else []) + ([(64, 80, 11.0, 0.5)] if k.rich == 2 else [])
    for tx, tz, r, w in tilts:
        m = c @ RZ(tz) @ RX(tx)
        k.lathe([(r - w * 1.4, -w), (r, -w * 1.15), (r + w * 0.4, 0), (r, w * 1.15), (r - w * 1.4, w)], 40, closed=True, M=m, mat=metal)
        k.ticks(r - 0.2, k.n(48, 16), (0.7, 0.18, 0.2), w * 1.1, long_every=4, M=m, mat="Slate", sh=0.4)
    k.lathe([(0.55, 66), (0.55, 108)], 8, mat="Steel")
    if k.rich == 0:
        k.ball(9.6, (0, 0, 87), 16, 11, mat="Brass", bump=lambda d: 1 + 0.02 * wob(d * 9, 2.0, 4))
        k.jewel(c @ X_AXIS @ T(0, 0, 4.0), 2.6, "dome", "Amber")
        k.jewel(c @ RY(-90) @ T(0, 0, 4.0), 2.6, "dome", "Amber")
    else:                                                    # a sun: a burning ball in a cage of rays
        k.ball(9.4 if k.rich == 1 else 11, (0, 0, 87), 18, 12, mat=k.H, bump=lambda d: 1 + 0.05 * wob(d * 9, 2.0, 4))
        n = 8 if k.rich == 1 else 12
        for i in range(n):
            k.leaf(c @ RY(360 * i / n + 11) @ T(0, 0, 4.6), 4.8 if i % 2 else 6.6, "ray", glow=False)
    worlds = [(9.8, 40, 6, 3.0, "Slate"), (13.4, 165, -8, 4.4, "Shell"), (16.6, 285, 10, 2.4, "Bone")]
    if k.rich:
        worlds += [(23.6, 105, 4, 4.8, "Starstone"), (23.0, 235, -10, 3.4, "Ice")]
    if k.rich == 2:
        worlds += [(28.0, 350, 12, 5.4, "Starstone"), (27.0, 170, 16, 3.0, "Crystal")]
    for i, (r, a, dz, size, mat) in enumerate(worlds):       # worlds on arms of wire
        p = Vector(polar(r, a, 87 + dz))
        low = 67 + i * 1.5
        k.lathe([(0.55, -0.7), (1.35, -0.6), (1.35, 0.6), (0.55, 0.7)], 12, at=(0, 0, low), mat=metal)
        k.sweep([(0, 0, low), polar(r * 0.55, a, low + 1.0), polar(r * 0.98, a, lerp(low, p.z, 0.45)), p - Vector((0, 0, size * 0.4))], 0.36, 6, mat=metal)
        k.ball(size, p, 14, 9, mat=mat, bump=lambda d: 1 + 0.03 * wob(d * 6, 2.0, 7))
        if i in (1, 5):
            k.lathe([(size * 0.72, -0.1), (size * 1.15, -0.12), (size * 1.15, 0.12), (size * 0.72, 0.1)], 28, closed=True, M=T(*p) @ RX(24) @ RY(12), mat=k.H if k.rich else metal)
        if i == 2:
            k.ball(size * 0.4, p + Vector((size * 0.9, 0, size * 0.5)), 8, 6, mat="Shell")
    k.leaf(T(0, 0, 107.5), 9, "ray", glow=False)
    k.swell(head, (0, 0, 66), 1.27)
    c = T(0, 0, 92.7)
    k.dress(34, 50, 2.5) if k.rich else k.dress(-66, -30, 2.4)
    if k.rich:
        k.dress(-70, -34, 2.4)
        k.crown(T(0, 0, 70), 2.6, 4, 9, 38, a0=45)
    if k.rich == 2:
        k.halo(c @ RY(-18), 41, 60, a0=20, t=1.6)
    k.light(0, 0, 92.7)
    k.tip(0, 0, 128)


def lantern_pole(k):
    style = k.pick("shaft", "turned", "bound", "twisted")
    k.shaft(-78, 86, 2.5, style)
    k.grip(-9, 9, 2.7)
    k.pommel(-78, 2.5)
    iron = "Steel" if k.rich == 0 else k.T
    reach = k.vary("reach", 27, 0.2)
    k.collar(84, 2.6, "cone", mat=iron)
    # a wrought arm like the davit of a ship, with its brace
    k.sweep(curve([(0, 0, 80), (3, 0, 92), (11, 0, 101), (reach - 4, 0, 102), (reach, 0, 98), (reach, 0, 94.5)], 18), [2.0, 1.8, 1.5, 1.2, 0.9], 10, flat=0.75, up=(0, 1, 0), mat=iron)
    k.volute(T(4.5, 0, 91) @ RX(90) @ RZ(-34) @ SC(1, 1, 0.9), 12, 1.35, 0.10, iron, stem=0.5)
    k.volute(T(-1.6, 0, 88) @ RX(90) @ RZ(24) @ Matrix.Diagonal((-1, 1, 1, 1)), 10, 1.2, 0.11, iron, stem=0.5)
    k.leaf(T(0, 0, 87), 20, "ray", mat=iron, glow=False)
    if k.rich:
        k.torus(3.4, 0.5, (0, 0, 87.5), 18, mat=k.H)
        k.crown(T(0, 0, 86), 2.8, 4, 11, 34, a0=45)
    r, h = 10.6 if k.rich == 0 else 11.6, 20
    k.chain([(reach, 0, 95.2), (reach, 0, 89.5)], 0.95, mat=iron)
    low = k.lantern(T(reach, 0, 91), r, h, 6 if k.rich < 2 else 8)
    m = T(reach, 0, 91 - r * 1.65 - h / 2)
    k.light(reach, 0, 91 - r * 1.65 - h / 2)
    if k.rich == 0:
        k.ribbon((-1, -2.6, 82), 26, 6.5, turn=200, mat="Cloth")
        k.dress(48, 78, 2.5)
        k.wind(40, 45, 2.9, 0.6)
    else:
        k.dress(38, 78, 2.5)
        k.crown(m @ T(0, 0, h / 2 + r * 0.1), r * 1.12, 6 if k.rich == 1 else 8, 8.0, 52, turn=180)
        k.tassel((reach, 0, 91 + low), 7)
        k.dress(-70, -32, 2.4)
    if k.rich == 2:                                          # two little lamps more and the ring that follows them
        for a, z, s in ((150, 74, 0.50), (215, 62, 0.42)):
            p = polar(15, a, z)
            k.sweep(curve([(0, 0, z - 8), polar(8, a, z + 4), (p[0], p[1], z + 4), (p[0], p[1], z + 1)], 10), [1.0, 0.8, 0.6], 8, mat=iron)
            k.lantern(T(p[0], p[1], z + 2.2), r * s, h * s, 6)
        k.halo(m @ RX(12), 23, 90, a0=180)
    k.tip(0, 0, 106)


def caged_moon(k):
    """A short sceptre: a pitted moon behind bars."""
    c, R = T(0, 0, 47), k.vary("cage", 13.5, 0.12)
    metal = "Steel" if k.rich == 0 else k.T
    k.shaft(8, 32, 2.1, k.pick("shaft", "fluted", "octagon", "pipe"), mat="Brass" if k.rich == 0 else "Starstone")
    k.grip(-10, 9, 2.4)
    k.pommel(-12, 2.5, k.pick("foot", "claw", "ball", "spike"))
    k.lathe([(2.0, 30), (5.4, 31.5), (6.2, 33.8), (5.0, 35.4), (0, 35.6)], 18, mat=metal)
    dice = k.dice("craters")
    pits = [(Vector((dice.gauss(0, 1), dice.gauss(0, 1), dice.gauss(0, 1))).normalized(), dice.uniform(0.16, 0.42)) for _ in range(15)]

    def moon(d):
        out = 1.0
        for p, w in pits:
            q = (d - p).length / w
            if q < 1.5:
                out += w * (0.20 * math.exp(-(q - 1.0) ** 2 / 0.03) - (0.24 * (1 - q * q) if q < 1 else 0))
        return out
    size = R * (1.30 if k.rich else 1.2)
    k.ball(size, (0, 0, 47), k.n(34, 16), k.n(24, 10), bump=moon, mat="Shell" if k.rich == 0 else k.H, sh=lambda p: 0.42 + 0.62 * ((p - Vector((0, 0, 47))).length / (size / 2)) ** 8)
    if k.rich == 0:                                          # only a lamp under it
        k.ball(5, (0, 0, 37), 10, 7, mat="Amber")
    bars = 7 if k.rich == 0 else 8
    for i in range(bars):
        k.sweep([c @ Vector((R * math.sin(b) * 1.0, 0, -R * math.cos(b) * 1.12)) for b in np.linspace(0.36, math.pi - 0.1, 11)] if False else [RZ(360 * i / bars) @ (c @ Vector((R * math.sin(b), 0, -R * math.cos(b) * 1.1))) for b in np.linspace(0.4, math.pi - 0.12, 11)],
                [0.95, 0.75, 0.62, 0.75, 0.9], 8, mat=metal)
    for z, r in ((47, R + 0.5), (55, R * 0.83 + 0.2)):
        k.lathe([(r - 0.9, -1.0), (r + 0.5, -0.8), (r + 0.5, 0.8), (r - 0.9, 1.0)], 30, closed=True, M=T(0, 0, z), mat=metal)
    for i in range(bars):
        k.rivet(polar(R + 1.0, 360 * i / bars, 47), polar(1, 360 * i / bars), 0.8)
    k.lathe([(3.4, 60), (3.8, 61), (2.6, 62.6), (1.5, 63.6), (1.6, 65), (0.6, 68.5), (0, 71)], 14, mat=metal)
    if k.rich == 0:
        k.dress(11, 30, 2.1)
        k.chain(curve([(3.4, 0, 33), (7.5, 0, 28), (8, 0, 20), (3.4, 0, 12)], 9), 1.0)
    else:
        k.dress(12, 29, 2.1)
        k.crescent(c @ RX(90) @ RZ(62), R * 1.52, R * 0.52, 2.6, k.T, gape=62)
        k.crown(T(0, 0, 34), 5.0, 5, 8.5, 48)
        k.crystal(T(0, 0, 62.8), 1.5, 11)
    if k.rich == 2:
        k.crescent(c @ RX(90) @ RZ(62) @ RX(90), R * 1.42, R * 0.34, 2.2, k.T, gape=78)
        k.halo(c @ RX(66) @ RY(10), R * 1.95, 80, a0=250)
    k.light(0, 0, 47)
    k.tip(0, 0, 72)


def chained_almanac(k):
    """An open book that will not come down, and the chains that keep it with its owner."""
    metal = "Steel" if k.rich == 0 else k.T
    k.shaft(8, 24, 2.0, k.pick("shaft", "pipe", "twisted", "octagon"), mat="Brass" if k.rich == 0 else "Wood")
    k.grip(-10, 9, 2.4)
    k.pommel(-12, 2.4, k.pick("foot", "drum", "ball", "claw"))
    k.collar(25, 2.4, "petal" if k.rich else "cone", mat=metal, big=1.3)
    book = T(2, 0, 47) @ RY(-24)                              # its pages look up and a little back, to the one who reads
    W, H, D = 20.0, 27.0, 5.2                                 # one leaf wide, high, half as thick as it is
    for s in (-1, 1):
        def leafs(u, v, lift=0.0, s=s):                       # the block of pages, bent at the spine
            x = u * W * 0.94
            z = D * (0.40 + 0.72 * math.sin(min(1, u * 1.5) * math.pi * 0.62) * (1 - 0.25 * u)) + lift
            return ((v - 0.5) * H, s * x, z)
        k.sheet(lambda u, v: leafs(u, v), 16, 10, t=0.35, M=book, mat="Paper")
        for j in range(k.n(7, 3)):                            # its cut edge, sheet by sheet
            f = (j + 0.5) / k.n(7, 3)
            k.sheet(lambda u, v, f=f, s=s: ((v - 0.5) * (H - 0.3 + 0.5 * math.sin(j * 2.1)), s * u * W * (0.94 + 0.012 * math.sin(j * 3.3)), lerp(0.9, leafs(u, 0)[2], f) if u > 0.02 else 0.9), 10, 2, t=D * 0.11, M=book, mat="Paper", sh=0.75 + 0.1 * (j % 2))
        k.box((H + 2.4, W + 1.4, 1.1), (0, s * (W / 2 + 0.7), 0.1), c=0.45, M=book @ RX(s * 7), mat="Cloth" if k.rich < 2 else "Starstone")
        for x in (-1, 1):                                     # corners of metal
            k.box((5.6, 5.0, 1.9), (x * (H / 2 - 1.2), s * (W - 1.2), 0.1), c=0.5, M=book @ RX(s * 7), mat=metal)
            k.rivet(book @ RX(s * 7) @ Vector((x * (H / 2 - 1.4), s * (W - 1.4), -0.8)), book.to_3x3() @ Vector((0, 0, -1)), 0.8)
        for j in range(k.n(9, 5)):                            # lines of writing
            x = lerp(-H * 0.38, H * 0.38, j / (k.n(9, 5) - 1))
            pts = [book @ Vector((x, s * lerp(3.2, W * 0.84, q / 9), leafs(lerp(3.2, W * 0.84, q / 9) / (W * 0.94), 0, 0.28)[2])) for q in range(10)]
            cut = 10 if j % 4 != 3 else 6
            raw(k, pts[:cut], 0.16, k.n(5, 3), mat="Slate" if k.rich == 0 or j % 2 else k.H, sh=0.5)
    k.lathe([(1.5, -H / 2 - 1.2), (1.9, -H / 2 - 0.8), (1.9, H / 2 + 0.8), (1.5, H / 2 + 1.2)], 10, M=book @ T(0, 0, -0.6) @ X_AXIS, mat="Leather")
    for x in (-0.32, 0, 0.32):
        k.torus(2.1, 0.45, M=book @ T(x * H, 0, -0.6) @ X_AXIS, seg=18, mat=metal)
    k.box((9, 0.35, 0.4), (-H / 2 - 3.6, 1.0, 1.6), c=0, M=book, mat="Cloth" if k.rich == 0 else k.H)
    k.sheet(lambda u, v: (-H / 2 - 1 - 13 * v, 1.0 + (u - 0.5) * 2.4 + 1.2 * math.sin(v * 5), 2.4 - 6 * v * v), 3, 10, t=0.3, M=book, mat="Cloth")
    for s in (-1, 1):                                        # chains from the rod to the four corners
        for x in (-1, 1):
            end = book @ RX(s * 7) @ Vector((x * (H / 2 - 0.6), s * (W + 0.6), -0.4))
            a = math.degrees(math.atan2(end.y, end.x))
            k.chain(curve([polar(3.0, a, 25), Vector((end.x * 0.55, end.y * 0.55, lerp(25, end.z, 0.12))), end * 0.9 + Vector((0, 0, 0)), end], 14), 0.95 if k.rich == 0 else 1.1, mat=metal)
            k.bail(end, 1.4, metal)
    if k.rich == 0:
        k.dress(10, 24, 2.0)
        k.jewel(book @ T(0, 0, -1.9) @ RX(180), 2.4, "dome", "Amber")
        k.ball(4, (0, 0, 29), 10, 7, mat="Amber")
        k.crown(T(0, 0, 26), 2.0, 3, 5, 10, "scroll", mat="Brass")
    else:
        k.dress(11, 23, 2.0)
        k.crystal(T(0, 0, 25), 2.0, 13)
        k.crown(T(0, 0, 26), 2.4, 4, 8, 34)
        up = book @ T(0, 0, D + 4.0)
        k.glyphs(up @ T(0, -W * 0.5, 0) @ RZ(90) @ T(W * 0.5, 0, 0), W * 1.5, 7.5 if k.rich == 1 else 9, 4 if k.rich == 1 else 5, mat=k.H, w=0.42)
        for s in (-1, 1):
            k.scrollwork(book @ RX(s * 7) @ T(0, s * W * 0.55, -0.6) @ RX(180) @ RZ(90), 11, 8, metal)
    if k.rich == 2:                                          # leaves that have left the book
        for i, (x, y, z, a, b) in enumerate(((4, -24, 12, 40, 20), (-8, 22, 15, -34, 50), (10, 12, 21, 15, -30), (-12, -13, 23, -20, 80))):
            k.sheet(lambda u, v, i=i: ((u - 0.5) * 9, (v - 0.5) * 12, 1.6 * math.sin(u * 3 + i) + 1.0 * math.sin(v * 4)), 7, 8, t=0.25, M=book @ T(x, y, z) @ RX(a) @ RZ(b), mat="Paper")
        k.halo(book @ T(0, 0, 7), 25.5, 70, a0=180)
    k.light(2, 0, 52)
    k.tip(4, 0, 62)


def quill_wand(k):
    """A pen as long as an arm: nib below, plume above, ink that shines."""
    metal = "Brass" if k.rich == 0 else k.T
    long_ = k.vary("plume", 66, 0.12)
    k.grip(-9, 9, 1.75, k.pick("grip", "cross", "wrap", "ribs"))
    stem = curve([(0, 0, -16), (0, 0, 0), (0.4, 0, 18), (-1.6, 0, 38), (-9, 0, 56), (-21, 0, long_)], 50)
    raw(k, stem, lambda t: lerp(1.5, 0.35, t ** 1.3), k.n(12, 7), mat="Bone", up=(0, 1, 0))
    # the vane: two webs with barbs that part here and there
    dice = k.dice("vane")
    gaps = [(dice.uniform(0.15, 0.95), dice.uniform(0.012, 0.03)) for _ in range(9)]
    for s in (-1, 1):
        def vane(u, v, s=s):
            t = 0.36 + 0.64 * v
            j = t * 49
            i = min(48, int(j))
            p = stem[i].lerp(stem[i + 1], j - i)
            d = (stem[i + 1] - stem[max(0, i - 1)]).normalized()
            out = Vector((d.z, 0, -d.x)) * s
            wide = (12.5 if s < 0 else 9.0) * math.sin(math.pi * min(1, v * 0.97 + 0.03) ** 0.62) ** 0.75 * (0.86 if k.rich == 0 else 1.0)
            for g, w in gaps:
                if abs(v - g) < w and (s < 0) == (g * 7 % 1 < 0.6):
                    wide *= 0.45 + 0.55 * abs(v - g) / w
            q = p + out * wide * u + d * wide * u * 0.95      # barbs lean to the tip
            return (q.x, 2.6 * u * u * (0.5 if s < 0 else -0.5) + 0.30 * math.sin(v * 150) * u * (1 if k.hi else 0), q.z)
        k.sheet(vane, 8, 62, t=lambda u, v: 0.55 * (1 - 0.75 * u), mat="Linen" if k.rich == 0 else "Shell" if k.rich == 1 else "Starstone", sh=lambda p: 0.92 + 0.12 * wob(p, 5, 3), wear=lambda p: 0.0)
        if k.rich:                                           # the rim of the plume is light
            edge = [vane(1.0, q / 40) for q in range(2, 41)]
            raw(k, edge, 0.34 if k.rich == 1 else 0.52, k.n(6, 4), up=(0, 1, 0), mat=k.H)
        for v in (0.25, 0.4, 0.55, 0.7) if k.rich == 2 else ():
            raw(k, [Vector(vane(q / 6, v)) + Vector((0, 0.45, 0)) for q in range(1, 7)], 0.22, k.n(5, 3), mat=k.H)
    # the ink glass between hand and plume
    k.lathe([(1.4, 9), (4.4, 10.2), (4.8, 11.6), (3.4, 12.4)], 18, mat=metal)
    k.lathe([(3.0, 12.2), (4.7, 14), (4.9, 17), (3.6, 19.6), (2.2, 20.6)], 18, mat="Glass" if k.rich == 0 else k.H, sh=lambda p: 0.8)
    if k.rich == 0:
        k.lathe([(0, 12.4), (4.2, 13.6), (4.4, 16.2), (0, 16.2)], 14, mat="Ink")
    k.lathe([(2.1, 20.2), (3.0, 21), (2.8, 22.4), (1.4, 23.4)], 16, mat=metal)
    for i in range(4):
        k.sweep([polar(4.6, 90 * i + 45, 11.8), polar(5.3, 90 * i + 45, 15.5), polar(2.8, 90 * i + 45, 21)], 0.42, 7, mat=metal)
    # the nib
    k.collar(-11, 1.7, "cone", M=RX(180) @ T(0, 0, 22), mat=metal) if False else k.lathe([(1.3, -10), (2.5, -10.8), (2.7, -13), (2.1, -14.4)], 16, mat=metal)
    for s in (-1, 1):
        k.sheet(lambda u, v, s=s: (s * lerp(0.10, 2.6 * (1 - v) ** 0.8 + 0.14, u), 1.5 * (1 - u * u) * (1 - v * 0.85), -14 - 14 * v), 5, 12, t=0.4, mat="Steel" if k.rich == 0 else k.T, wear=lambda p: 0.4)
    k.ball(1.2, (0, 1.2, -19), 10, 7, mat="Slate")
    k.lathe([(0, -31.5), (0.9, -29.6), (0.5, -28), (0, -27)], 10, mat="Ink" if k.rich == 0 else k.H)
    if k.rich == 0:
        k.wind(24, 29, 1.7, 0.4)
        k.tag((3.4, 0, 21), 7, turn=20)
    else:
        k.crown(T(0, 0, 21.4), 2.4, 4 if k.rich == 1 else 6, 8, 50)
        k.crown(T(0, 0, 10.8), 3.6, 4, 5, 74, "ray")
    if k.rich == 2:                                          # a line of ink that writes itself into the air
        pts = [Vector((7.5 * math.cos(q * 0.36) * (1 + q * 0.012), 7.5 * math.sin(q * 0.36) * (1 + q * 0.012), 17 + q * 0.62)) for q in range(k.n(52, 26))]
        raw(k, pts, lambda t: 0.62 * math.sin(math.pi * (0.06 + 0.9 * t)), k.n(7, 4), mat=k.H)
        for i in range(5):
            k.ball(1.3 - 0.17 * i, tuple(pts[-1] + Vector((1.2 * i, 1.6 * math.sin(i * 2), 2.6 * i + 2))), 8, 6, mat=k.H)
    k.light(0, 0, 16)
    k.tip(-21, 0, long_)


def lens_wand(k):
    """Glasses in a row on a rail, each smaller than the last: what falls through them comes out as fire."""
    metal = "Brass" if k.rich == 0 else k.T
    k.grip(-10, 9, 2.1, k.pick("grip", "ribs", "scales", "wrap"))
    k.pommel(-12, 2.2, k.pick("foot", "drum", "spike", "ball"))
    k.lathe([(1.9, 8), (4.2, 10), (4.6, 12), (3.0, 14.5), (2.2, 17)], 18, mat=metal)
    rail = curve([(0, 0, 14), (-6, 0, 19), (-11.5, 0, 26), (-9.8, 0, 38), (-7.2, 0, 50), (-4.8, 0, 62)], 30)
    raw(k, rail, lambda t: lerp(1.5, 0.8, t), k.n(10, 6), flat=0.7, up=(0, 1, 0), mat=metal)
    raw(k, [p + Vector((-2.2 + 1.6 * i / 29, 0, 0.5)) for i, p in enumerate(rail)][5:], 0.45, k.n(7, 4), mat="Steel")
    for i in range(4, 28, 3):
        k.sweep([rail[i], rail[i] + Vector((-2.2 + 1.6 * i / 29, 0, 0.5))], 0.45, 6, mat=metal)
    lenses = [(25, 11.5, 0), (38, 9.0, 1), (50, 6.4, 2)] + ([(60, 4.0, 3)] if k.rich else [])
    for z, r, i in lenses:
        r = k.vary("lens%d" % i, r, 0.12)
        m = T(0, 0, z)
        near = min(rail, key=lambda p: abs(p.z - z))
        k.lathe([(r - 0.7, -1.3), (r + 0.7, -1.5), (r + 1.3, -0.6), (r + 0.9, 0), (r + 1.3, 0.6), (r + 0.7, 1.5), (r - 0.7, 1.3)], 40, closed=True, M=m, mat=metal)
        k.lathe([(0, -0.24 * r), (r * 0.5, -0.19 * r), (r * 0.85, -0.07 * r), (r * 0.97, 0), (r * 0.85, 0.07 * r), (r * 0.5, 0.19 * r), (0, 0.24 * r)], 32, M=m, mat="Glass" if k.rich == 0 else k.H, sh=lambda p, r=r: 0.45 + 0.65 * min(1, (math.hypot(p.x, p.y) / r)) ** 2)
        k.sweep([near, (-r - 1.0, 0, z)], 1.0, 8, mat=metal)
        k.lathe([(0.9, -2.2), (1.6, -2), (1.6, 2), (0.9, 2.2)], 12, M=T(-r - 2.0, 0, z) @ RX(90), mat="Steel")
        for j in range(3):
            k.screw(polar(r + 1.2, 60 + 120 * j, z), polar(1, 60 + 120 * j), 0.62)
        k.ticks(r + 0.4, k.n(36, 0) or 1, (0.9, 0.2, 0.2), 1.5, M=m, mat="Slate", sh=0.4) if k.hi else None
        if k.rich:
            for j in range(3 if k.rich == 1 else 5):
                a = 180 + (360 / (4 if k.rich == 1 else 6)) * (j + 1)
                k.leaf(m @ RZ(a) @ T(r + 1.0, 0, 0) @ RY(78) @ RZ(0), 5.2 - 0.6 * i + (1.5 if k.rich == 2 else 0))
    if k.rich == 0:
        k.lathe([(0, 13), (2.4, 14), (2.0, 17.4), (0, 19)], 12, mat="Amber")
        k.wind(9.6, 13, 4.7, 0.5)
        k.box((7, 1.0, 3.4), (-9.6, 1.6, 32), c=0.3, mat="Steel")
    else:
        k.crystal(T(0, 0, 13), 2.6, 9)
        k.crown(T(0, 0, 13), 3.8, 5, 6.5, 40)
        if k.rich == 2:                                      # the ray itself, thin as a hair, and rings of it
            k.lathe([(0.7, 21), (0.42, 40), (0.25, 60), (0, 76)], 8, mat=k.H)
            for z, r in ((31.5, 13.4), (44, 10.4)):
                k.halo(T(0, 0, z) @ RX(8) @ RY(10), r + 2, 120, a0=180, t=0.9, shards=0)
            for i in range(6):
                k.crystal(T(*polar(15.5, 60 * i + 25, 25 + 3 * (i % 2))) @ RY(12), 0.9, 5.5)
    k.light(0, 0, 25)
    k.tip(0, 0, 68)


def nautilus_staff(k):
    """A shell grown round its own light."""
    k.shaft(-78, 62, 2.4, k.pick("shaft", "twisted", "drift", "turned"))
    k.grip(-9, 9, 2.65)
    k.pommel(-78, 2.4, k.pick("foot", "ball", "spike", "claw"))
    metal = "Brass" if k.rich == 0 else k.T
    c = Vector((2, 0, 92))
    turns, grow = 2.35, 2.55                                 # the shell is `grow` times larger after each turn
    n = k.n(120, 44)
    size = k.vary("shell", 17.0, 0.1)

    def spot(q):
        """q in 0..1 from the heart of the shell to its mouth: middle of the tube and its radius."""
        a = TAU * turns * q
        r = size * grow ** (turns * (q - 1))
        ang = math.radians(-62) + TAU * turns * (1 - q)
        return c + Vector((r * math.cos(ang), 0, r * math.sin(ang))), r * 0.80
    path = [spot(i / n) for i in range(n + 1)]
    sides = k.n(26, 12)
    verts, wears, shades = [], [], []
    for i, (p, r) in enumerate(path):
        d = (path[min(n, i + 1)][0] - path[max(0, i - 1)][0]).normalized()
        out = Vector((d.z, 0, -d.x))
        out = out if out.dot(p - c) > 0 else -out
        rib = 0.045 * abs(math.sin(i * math.pi / k.n(5, 4))) if k.rich < 2 else 0.03 * abs(math.sin(i * math.pi / k.n(5, 4)))
        for s in range(sides):
            a = TAU * s / sides
            q = p + out * r * math.cos(a) * (1 + rib) + Vector((0, 1, 0)) * r * 1.02 * math.sin(a) * (1 + rib)
            verts.append(q)
            band = 0.5 + 0.5 * math.sin(i * 0.52 + 1.4 * math.cos(a * 2))
            shades.append(0.55 + 0.5 * band)
            wears.append(0.6 if rib > 0.028 else 0.0)
    faces = [(i * sides + s, i * sides + (s + 1) % sides, (i + 1) * sides + (s + 1) % sides, (i + 1) * sides + s) for i in range(n) for s in range(sides)]
    faces.append(tuple(range(sides)))
    k.put(verts, faces, "Shell", sh=shades, wear=wears, ang=60)
    p, r = path[-1]
    d = (path[-1][0] - path[-3][0]).normalized()
    m = aim(d, p)
    k.lathe([(r * 0.84, -0.6), (r * 1.10, -0.9), (r * 1.18, 0.2), (r * 1.10, 1.1), (r * 0.84, 0.8)], 32, closed=True, M=m, mat=metal)
    k.ball((r * 1.8, r * 1.8, r * 1.3), M=m @ T(0, 0, -r * 0.12), seg=20, rows=12, mat="Amber" if k.rich == 0 else k.H, sh=lambda q: 0.9)
    for i in range(3 if k.rich == 0 else 5):                  # bars before the light
        a = 180 * i / (3 if k.rich == 0 else 5)
        k.sweep([m @ RZ(a) @ Vector((r * 1.02 * math.cos(b), 0, r * 0.62 * math.sin(b))) for b in np.linspace(0, math.pi, 9)], 0.42, 7, mat=metal)
    step = 9 if k.rich == 0 else 6
    for i in range(int(n * 0.56), n - 2, max(2, int(step * n / 120))):       # bands of metal over the back
        p0, r0 = path[i]
        d0 = (path[i + 1][0] - path[i - 1][0]).normalized()
        k.lathe([(r0 * 0.98, -0.5), (r0 * 1.07, -0.45), (r0 * 1.07, 0.45), (r0 * 0.98, 0.5)], 26, closed=True, M=aim(d0, p0), mat=metal)
        if k.rich:
            out = Vector((d0.z, 0, -d0.x))
            out = out if out.dot(p0 - c) > 0 else -out
            k.leaf(aim(out, p0 + out * r0 * 1.0) @ RZ(0 if out.x * 1 > 0 else 0), 4.5 + r0 * (0.45 if k.rich == 1 else 0.75), glow=k.rich == 2)
    for s in (-1, 1):                                        # its navel on both sides
        k.jewel(T(c.x + 0.3, s * size * 0.36, c.z) @ RX(-90 * s), 2.6, "dome", "Amber" if k.rich == 0 else k.H, 3)
        for i in range(3):
            a = 120 * i + 90
            k.sweep(curve([(0, 0, 60), (s * 0.2, s * 4.5, 66 + i), (c.x + 6 * math.cos(math.radians(a)), s * size * 0.72, c.z + 7 * math.sin(math.radians(a)) - 3)], 9), [1.2, 0.9, 0.5], 8, mat=metal) if i != 0 else None
    k.lathe([(2.2, 55), (4.4, 57), (5.0, 60), (3.8, 63), (2.4, 64)], 18, mat=metal)
    if k.rich == 0:
        k.wind(48, 55, 2.7, 0.55)
        k.dress(-66, -36, 2.4)
        for i in range(k.n(9, 5)):
            q = path[int(n * (0.74 + 0.02 * i))]
            k.barnacle(q[0] + Vector((0, (-1) ** i * q[1] * 0.98, 0)), (0, (-1) ** i, 0.3), 1.0 + 0.2 * (i % 3))
    else:
        k.dress(24, 53, 2.45)
        k.dress(-70, -34, 2.4)
        k.crown(T(0, 0, 60), 4.4, 5, 10, 44)
    if k.rich == 2:
        k.halo(T(c.x, 0, c.z) @ RX(90), size * 2.35, 80, a0=-60)
        for i in range(4):
            k.ball(3.0 - 0.5 * i, tuple(p + d * (7 + 5 * i) + Vector((0, 2 * math.sin(i * 2.2), 1.5 * i))), 10, 7, mat=k.H)
    k.light(p.x, p.y, p.z)
    k.tip(p.x + d.x * 8, 0, p.z + d.z * 8)


# ---------------------------------------------------------------- Bellwarden

def haft(k, z1, r=2.6, z0=-56, mat="Wood", key="shaft", styles=("octagon", "turned", "bound", "twisted")):
    k.shaft(z0, z1, r, k.pick(key, *styles), mat)
    k.grip(-10, 9, r * 1.08)
    k.grip(-46, -28, r * 1.06, key="grip2")
    k.second(0, 0, -36)
    k.pommel(z0, r)


def warden_oar(k):
    haft(k, 52, 2.6, styles=("turned", "octagon"))
    metal = "Steel" if k.rich == 0 else k.T
    w = k.vary("wide", 13.5, 0.15)
    right = [(2.6, 40), (5.5, 50), (w * 0.93, 66), (w * 1.02, 84), (w * 0.95, 100), (w * 0.55, 110)]
    left = [(-x, z) for x, z in right]
    k.blade(left, right, 6.4, "Wood", 44, both=True, fuller=1.28, nick=1.4 if k.rich == 0 else 0.5, hammer=0.6, grow=lambda s: 1.0 - 0.35 * s)
    raw(k, [Vector((0, 0, 40)), Vector((0, 0, 76)), Vector((0, 0, 104))], [2.4, 1.7, 0.8], k.n(12, 7), flat=1.2, mat="Wood")
    # shod with metal at the end, where it strikes
    foot_l, foot_r = [(-w * 1.03, 90), (-w * 0.97, 101), (-w * 0.58, 112.5), (0, 114)], [(w * 1.03, 90), (w * 0.97, 101), (w * 0.58, 112.5), (0.4, 114)]
    k.blade(foot_l, foot_r, 5.2, metal, 20, both=True, fuller=1.0, nick=1.2 if k.rich == 0 else 0.4)
    for s in (-1, 1):
        for x in (-0.7, -0.35, 0, 0.35, 0.7):
            k.rivet((x * w, s * 2.3 * (1 - 0.35 * abs(x)), 92.6), (0, s, 0), 0.9)
    for z, wide in ((47, 5.2), (58, 9.6)) if k.rich == 0 else ((47, 5.2),):      # iron straps
        k.box((wide * 2 + 1, 6.6, 3.0), (0, 0, z), c=0.6, mat="Steel")
        for s in (-1, 1):
            for x in (-0.6, 0.6):
                k.bolt((x * wide, s * 3.5, z), (0, s, 0), 0.9)
    if k.rich == 0:
        k.box((9, 1.2, 13), M=T(-4, 3.0, 76) @ RY(9), c=0.4, mat="Rust")
        for x, z in ((-7, 71), (-1, 70), (-7, 81), (-1, 82)):
            k.rivet((x, 3.6, z), (0, 1, 0), 0.8, mat="Steel")
        k.wind(34, 41, 3.0, 0.7)
        k.rope(curve([(2.6, 0, 37), (6, 2, 32), (5, 3, 24), (6.5, 2.4, 14)], 10), 0.6)
    else:
        for s in (-1, 1):                                    # a rail of metal round the leaf, a stone in its middle
            rim = curve([(s * x * 1.03, 0, z) for x, z in right[:5]], 30)
            raw(k, rim, 1.15, k.n(9, 5), flat=1.5, up=(1, 0, 0), mat=metal)
            k.jewel(T(0, s * 2.9, 72) @ RX(-90 * s), 4.2, mat=k.H)
            k.scrollwork(T(0, s * 2.9, 84) @ RX(-90 * s), 15, 13, metal)
            k.scrollwork(T(0, s * 2.9, 60) @ RX(-90 * s), 9, 9, metal, False)
            k.crown(T(s * 5.6, 0, 50) @ RY(s * 35), 0.2, 1, 11, 0, turn=0 if s < 0 else 180)
        k.dress(14, 36, 2.6)
        k.collar(39, 2.8, "castle", big=1.2)
    if k.rich == 2:
        for s in (-1, 1):
            k.glyphs(T(0, s * 2.6, 100) @ RX(-90 * s), 17, 6, 3, w=0.5)
            for i in range(4):
                z = 62 + 10 * i
                k.leaf(T(s * (w * lerp(0.9, 1.05, i / 3) + 0.4), 0, z) @ RY(s * 52) @ RZ(0 if s < 0 else 180), 9 + i)
        k.edge_light(foot_l, foot_r, 4.0, 0.14, both=True, n=20)
        k.halo(T(0, 0, 80) @ RX(90), 27, 120, a0=-90, t=1.4, shards=0)
    k.light(0, 0, 72)
    k.tip(0, 0, 113)


def bell(k, M, r, h, mat, inside="Amber", lip=None, ribs=True):
    """A cast bell that hangs from the origin of M."""
    prof = [(0.30, 0), (0.42, -0.02), (0.50, -0.09), (0.56, -0.22), (0.61, -0.45), (0.70, -0.68), (0.86, -0.88), (1.0, -1.0), (0.93, -1.015), (0.80, -0.90), (0.62, -0.68), (0.53, -0.42), (0.46, -0.18), (0, -0.12)]
    k.lathe([(a * r, b * h) for a, b in prof], 36, M=M, mat=mat)
    k.lathe([(r * 0.30, h * 0.10), (r * 0.36, h * 0.06), (r * 0.34, -h * 0.01), (0, -h * 0.01)][::-1], 18, M=M, mat=mat)
    for i in range(3):
        k.sweep([M @ RZ(120 * i) @ Vector(p) for p in ((r * 0.24, 0, h * 0.04), (r * 0.26, 0, h * 0.18), (0, 0, h * 0.24))], r * 0.085, 7, mat=mat)
    if ribs:
        for f, rr in ((-0.86, 0.845), (-0.80, 0.79), (-0.16, 0.545)):
            k.torus(rr * r, r * 0.022, M=M @ T(0, 0, f * h), seg=36, mat=lip or mat)
    k.sweep([M @ Vector((0, 0, -h * 0.12)), M @ Vector((0, 0, -h * 0.85))], r * 0.05, 7, mat="Steel")
    k.ball(r * 0.44, M=M @ T(0, 0, -h * 0.92), seg=14, rows=10, mat=inside)


def toll_pole(k):
    haft(k, 100, 2.6, styles=("bound", "octagon", "turned"))
    metal, cast = "Steel" if k.rich == 0 else k.T, "Brass"
    r, h = k.vary("bell", 14.5, 0.12), 29
    x = 20
    # a yoke of wood with iron ends, the bell on the long side, a weight on the short one
    k.sweep(curve([(-19, 0, 95), (-8, 0, 101), (4, 0, 103), (x, 0, 101), (x + 9, 0, 97)], 20), [2.0, 2.9, 3.3, 2.9, 1.8], 10, flat=0.8, up=(0, 1, 0), mat="Wood")
    for p, a in (((-18, 0, 95.6), -58), ((x + 8, 0, 97.6), 112)):
        k.lathe([(1.6, -2), (2.6, -1.8), (2.6, 1.4), (1.3, 3.6), (0, 6)], 12, M=T(*p) @ RY(a), mat=metal)
    k.lathe([(2.4, 95), (4.2, 96), (4.2, 107), (3.0, 109), (0, 110)], 14, mat=metal)
    for y in (-1, 1):
        k.bolt((0, y * 4.2, 101), (0, y, 0), 1.5)
    k.box((6.4, 7.6, 4), (x, 0, 101), c=0.8, mat=metal)
    B = T(x, 0, 93)
    k.torus(2.4, 0.7, M=T(x, 0, 97.4) @ RX(90), seg=18, mat=metal)
    bell(k, B, r, h, cast, "Amber" if k.rich == 0 else k.H, lip=metal)
    W = T(-15, 0, 93)
    k.chain([(-15, 0, 96.5), (-15, 0, 89)], 1.2, mat=metal)
    if k.rich == 0:
        k.lathe([(0, 0), (1.6, -0.5), (4.0, -2.5), (4.6, -8), (3.8, -11.5), (0, -12.4)], 14, M=W @ T(0, 0, -3), mat="Rust")
        k.rope(curve([(x, 0, 64), (x + 3, 2, 56), (x - 2, 3, 48), (6, 2, 40), (2.8, 0, 34)], 18), 0.62)
        k.dress(40, 84, 2.6)
        k.ribbon((-1, 3, 92), 30, 7, 170)
    else:
        bell(k, W @ T(0, 0, -4), r * 0.45, h * 0.42, cast, k.H, lip=metal, ribs=False)
        k.dress(16, 62, 2.6)
        k.dress(66, 94, 2.6)
        for a in range(6 if k.rich == 1 else 8):             # a wreath on the bell's shoulder
            k.leaf(B @ RZ(a * 360 / (6 if k.rich == 1 else 8)) @ T(r * 0.60, 0, -h * 0.52) @ RY(10) @ RZ(90), 8, glow=False)
        k.leaf(T(0, 0, 108), 17, "ray", glow=True)
        k.crown(T(0, 0, 108), 2.6, 4, 10, 48, a0=45)
        for i in range(k.n(28, 12)):
            k.ball(1.1, B @ Vector(polar(r * 0.985, i * 360 / k.n(28, 12), -h * 0.965)), 7, 5, mat=k.T)
    if k.rich == 2:
        for i in range(6):                                   # sound made visible
            k.leaf(B @ RZ(60 * i + 30) @ T(r * 0.98, 0, -h * 0.97) @ RY(118) @ RZ(180), 9)
        for j, rr in enumerate((1.28, 1.56)):
            k.halo(B @ T(0, 0, -h * (0.98 + 0.13 * j)) @ RZ(70 * j), r * rr, 90, a0=40, t=0.85, shards=0)
        for i in range(8):
            a = 45 * i
            k.box((0.5, 0.9, h * 0.30), M=B @ RZ(a) @ T(r * 0.585, 0, -h * 0.34) @ RY(-4), c=0.15, mat=k.H)
    k.light(x, 0, 68)
    k.tip(0, 0, 122)


def grapnel_anchor(k):
    metal = "Steel"
    trim = "Brass" if k.rich == 0 else k.T
    k.shaft(-56, 40, 2.6, k.pick("shaft", "twisted", "octagon", "bound"))
    k.grip(-10, 9, 2.8)
    k.grip(-46, -28, 2.75, key="grip2")
    k.second(0, 0, -36)
    # shank and arms are one forging
    mark = k.mark()
    raw(k, [Vector((0, 0, 34)), Vector((0, 0, 60)), Vector((0, 0, 96)), Vector((0, 0, 101))], [3.4, 2.7, 3.4, 3.6], 12, mat=metal)
    k.ball(11.5, (0, 0, 99), 14, 10, mat=metal)
    arms = k.pick("arms", 4, 5, 3)
    R = k.vary("reach", 30, 0.12)
    for i in range(arms):
        m = RZ(360 * i / arms)
        k.sweep([m @ Vector(p) for p in ((1, 0, 99), (12, 0, 103), (R - 6, 0, 96), (R, 0, 82), (R - 3, 0, 68))], [3.4, 3.2, 2.7, 2.2, 1.2], 11, flat=0.85, up=(0, 1, 0), mat=metal)
    k.sculpt(mark, 0.75, metal, lambda P, N: 0.32 * core.facets(P, 3.2, 5, 0.16, False) + 0.16 * core.fbm(P, 2.2, 3, 3), 3, 30000, 2300)
    for i in range(arms):                                    # palms: pointed leaves of steel
        m = RZ(360 * i / arms) @ T(R + 0.6, 0, 82) @ RY(8)
        M2 = m @ RZ(90)
        k.blade([(-1.5, 3), (-6.4, -2), (-5.0, -10), (0, -22)], [(1.5, 3), (6.4, -2), (5.0, -10), (0.3, -22)], 3.4, metal if k.rich < 2 else k.T, 22, both=True, fuller=1.3, M=M2, nick=1.2)
        if k.rich:
            k.jewel(m @ T(1.6, 0, -4) @ X_AXIS, 2.1, mat=k.H, claws=0)
            raw(k, curve([RZ(360 * i / arms) @ Vector(p) for p in ((5, 0, 104.4), (13, 0, 106.0), (R - 5, 0, 99), (R + 1.8, 0, 88))], k.n(20, 9)), 0.75, k.n(8, 5), mat=k.H)
            k.leaf(RZ(360 * i / arms) @ T(R - 6, 0, 98.4) @ RY(42) @ RZ(180), 9 if k.rich == 1 else 13)
    k.lathe([(3.2, 88), (5.2, 89), (5.8, 91.5), (4.8, 93.5), (3.4, 94)], 18, mat=trim)
    k.lathe([(4.4, 103), (6.0, 104), (4.8, 106.5), (2.4, 108), (2.0, 111), (0, 113.5)], 16, mat=trim)
    k.wind(46, 60 if k.rich == 0 else 54, 3.5, 0.8)
    k.collar(41, 3.0, "castle", big=1.3, mat=trim)
    k.torus(7.4, 1.25, M=T(0, 0, -64) @ RX(90), seg=28, sides=9, mat=metal)
    k.lathe([(2.0, -54), (3.6, -54.6), (3.6, -58.5), (2.2, -60)], 14, mat=trim)
    if k.rich == 0:
        k.rope(curve([(3.4, 0, 50), (8, 2, 44), (7, 4, 34), (9, 3, 22), (6, 4, 14)], 16), 0.75)
        for i in range(k.n(14, 7)):
            d = k.dice("b%d" % i)
            p = polar(3.1, d.uniform(0, 360), d.uniform(62, 86))
            k.barnacle(p, (p[0], p[1], 0.5), d.uniform(0.9, 1.9))
    else:
        k.dress(16, 38, 2.6)
        k.dress(62, 86, 3.0)
        k.crystal(T(0, 0, 108), 2.8, 17)
        k.crown(T(0, 0, 105), 4.4, arms, 9, 30, a0=180 / arms)
    if k.rich == 2:
        k.halo(T(0, 0, 80), R + 7, 50, a0=180 / arms, t=1.3)
        k.chain([polar(9.5 + 1.2 * math.sin(i * 1.3), 40 * i, 66 + 1.4 * i) for i in range(14)], 1.4, mat=k.T)
    k.light(0, 0, 112)
    k.tip(0, 0, 113)


def pile_maul(k):
    """A pile driver to carry: a block that runs on springs and falls twice."""
    haft(k, 66, 2.9, styles=("octagon", "fluted", "pipe"))
    trim = "Brass" if k.rich == 0 else k.T
    c = 84
    s0 = k.vary("block", 13.0, 0.10)
    mark = k.mark()
    k.box((29, s0 * 2, s0 * 2), (-9, 0, c), c=2.4, mat="Steel")
    k.sculpt(mark, 0.95, "Steel", lambda P, N: 0.30 * core.facets(P, 4.0, 5, 0.12, False) + 0.20 * core.fbm(P, 3.0, 3, 4) - 0.5 * core.cracks(P, 11.0, 2, 1.0, 0.35), 4, 16000, 900)
    mark = k.mark()
    k.box((13, s0 * 2 + 5, s0 * 2 + 5), (25, 0, c), c=2.8, mat="Steel")
    k.sculpt(mark, 0.95, "Steel", lambda P, N: 0.34 * core.facets(P, 3.6, 9, 0.14, False) + 0.18 * core.fbm(P, 2.6, 6, 4), 4, 14000, 700)
    for y in (-1, 1):
        for z in (-1, 1):
            k.lathe([(1.7, 0), (1.7, 32)], 12, M=T(4, y * s0 * 0.62, c + z * s0 * 0.62) @ X_AXIS, mat="Steel")
            k.coil((6.2, y * s0 * 0.62, c + z * s0 * 0.62), (18.4, y * s0 * 0.62, c + z * s0 * 0.62), 3.0, 5, 0.72, mat=trim)
            k.bolt((32, y * s0 * 0.62, c + z * s0 * 0.62), (1, 0, 0), 2.0)
            k.bolt((-23.8, y * s0 * 0.62, c + z * s0 * 0.62), (-1, 0, 0), 2.0)
    k.lathe([(5.2, 0), (5.2, 14)], 16, M=T(5, 0, c) @ X_AXIS, mat="Amber" if k.rich == 0 else k.H, sh=lambda p: 0.8)
    for x in (-19, 1.5):                                     # straps that hold the block
        for a in range(4):
            k.box((3.6, s0 * 2 + 2.4, 1.5), (0, 0, s0 + 0.6), c=0.5, M=T(x, 0, c) @ RX(90 * a), mat=trim)
            for y in (-0.6, 0.6):
                k.rivet(T(x, 0, c) @ RX(90 * a) @ Vector((0, y * s0, s0 + 1.3)), RX(90 * a).to_3x3() @ Vector((0, 0, 1)), 1.0, mat="Steel")
    k.box((13, 13, 7), (-9, 0, c - s0 - 3), c=1.4, taper=(1.25, 1.25), mat=trim)
    k.lathe([(2.8, 58), (4.6, 60), (4.6, 66), (3.4, 69)], 16, mat=trim)
    k.sweep(curve([(0, 0, 58), (-2, 0, 64), (-9, 0, 69), (-9, 0, 72)], 10), [3.0, 3.2, 3.6], 12, mat="Steel")
    if k.rich == 0:
        k.wind(44, 52, 3.4, 0.7)
        k.dress(12, 40, 2.9)
        k.box((9, 1.4, 9), M=T(-9, s0 + 0.5, c + 2) @ RY(12), c=0.4, mat="Rust")
        k.rope(curve([(-20, -s0 - 1.5, c), (-10, -s0 - 2.6, c - 4), (0, -s0 - 1.6, c)], 12), 0.8)
        k.lathe([(0, 0), (4, 0.4), (3.6, 1.8), (0, 2.2)], 14, M=T(-9, 0, c + s0 - 0.4), mat=trim)
    else:
        for y in (-1, 1):
            k.jewel(T(-9, y * (s0 + 0.2), c) @ RX(-90 * y), 5.0, mat=k.H)
            k.scrollwork(T(-9, y * (s0 + 0.2), c + 7.5) @ RX(-90 * y), 13, 8, k.T, False)
            k.scrollwork(T(-9, y * (s0 + 0.2), c - 7.5) @ RX(-90 * y) @ RZ(180), 13, 8, k.T, False)
            for x in (-22, 4):
                k.leaf(T(x, y * s0 * 0.8, c + s0) @ RZ(180 if x > 0 else 0) @ RY(-18), 11 if k.rich == 1 else 15)
        k.jewel(T(-9, 0, c + s0 + 0.2), 5.4, "star", k.H)
        k.lathe([(5.6, -0.3), (8.0, 0), (8.2, 1.4), (6.2, 2.0)], 24, closed=True, M=T(-9, 0, c + s0), mat=k.T)
        k.dress(16, 54, 2.9)
        k.crown(T(0, 0, 63), 3.8, 5, 9, 40)
        for y in (-1, 1):
            raw(k, [Vector((31.8, y * 9, c - 9)), Vector((31.8, y * 9, c + 9))], 0.9, k.n(8, 5), mat=k.H)
        for z in (-1, 1):
            raw(k, [Vector((31.8, -9, c + 9 * z)), Vector((31.8, 9, c + 9 * z))], 0.9, k.n(8, 5), mat=k.H)
    if k.rich == 2:
        k.halo(T(12.4, 0, c) @ X_AXIS, 24, 60, a0=0, t=1.4)
        k.halo(T(12.4, 0, c) @ X_AXIS @ RZ(180), 20.5, 170, a0=0, t=1.0, shards=0)
        for i in range(4):
            k.crystal(T(31, 0, c) @ RX(90 * i + 45) @ T(0, 0, 14) @ RY(72), 2.0, 11)
    k.light(12, 0, c)
    k.tip(32, 0, c)


def bollard_club(k):
    """A mooring post that somebody pulled out of a quay."""
    k.grip(-10, 9, 2.9)
    k.grip(-46, -28, 2.8, key="grip2")
    k.second(0, 0, -36)
    k.shaft(-56, 30, 2.7, k.pick("shaft", "fluted", "octagon", "turned"))
    k.pommel(-56, 2.7, k.pick("foot", "drum", "ball"))
    trim = "Brass" if k.rich == 0 else k.T
    fat = k.vary("fat", 1.0, 0.12)
    mark = k.mark()
    k.lathe([(3.2, 24), (5.0, 30), (6.4 * fat, 42), (7.4 * fat, 54), (7.0 * fat, 66), (8.0 * fat, 78), (10.5 * fat, 86), (16.5 * fat, 91), (18.0 * fat, 96), (16.4 * fat, 101), (9, 105.5), (0, 107)], 28, mat="Steel")
    for a in (0, 180):
        k.sweep([RZ(a) @ Vector(p) for p in ((4, 0, 64), (15, 0, 65), (21, 0, 68), (23.5, 0, 72))], [4.0, 3.5, 3.4, 3.8], 12, mat="Steel")
        k.ball(9.4, RZ(a) @ Vector((23.6, 0, 73)), 14, 10, mat="Steel")
    k.sculpt(mark, 0.85, "Steel", lambda P, N: 0.30 * core.facets(P, 3.4, 5, 0.16, False) + 0.30 * core.fbm(P, 3.4, 3, 4) - 0.9 * core.sm(0.42, 0.62, core.fbm(P, 5.0, 14, 2)), 3, 34000, 2300)
    turns = 5 if k.rich == 0 else 3
    k.rope([polar(8.1 * fat + 0.8 * math.sin(i * 0.35), 24 * i, 44 + i * turns * 3.2 / (15 * turns)) for i in range(15 * turns + 1)], 1.65 if k.rich == 0 else 1.5)
    k.rope(curve([polar(8.6 * fat, 0, 44), (12, 2, 40), (11, 4, 30), (13, 3, 20), (10, 5, 12)], 18), 1.5)
    k.lathe([(10.4 * fat, 84.4), (12.8 * fat, 85.8), (13.4 * fat, 87.6), (11.0 * fat, 88.0)], 32, closed=True, mat=trim)
    k.lathe([(3.4, 22), (5.6, 23), (6.2, 26), (5.8, 30), (4.4, 31)], 20, mat=trim)
    if k.rich == 0:
        for i in range(k.n(26, 12)):
            d = k.dice("b%d" % i)
            a = d.uniform(0, 360)
            z = d.choice((d.uniform(66, 82), d.uniform(93, 99)))
            r = (7.6 if z < 80 else 17.4) * fat
            k.barnacle(polar(r, a, z), polar(1, a, 0.2), d.uniform(1.0, 2.4))
        k.lathe([(0, 106.4), (3.4, 106.2), (3.0, 108.6), (0, 109.4)], 12, mat="Rust")
        k.dress(10, 24, 2.7)
        k.jewel(T(0, 0, 0) @ T(-7.0 * fat, 0, 60) @ RY(-90), 2.6, "dome", "Amber")
        k.jewel(T(7.0 * fat, 0, 60) @ RY(90), 2.6, "dome", "Amber")
    else:
        k.lathe([(16.8 * fat, 93.6), (19.0 * fat, 94.4), (19.6 * fat, 96), (19.0 * fat, 97.8), (16.8 * fat, 98.6)], 40, closed=True, mat=k.T)
        n = 8 if k.rich == 1 else 12
        for i in range(n):
            k.jewel(RZ(360 * i / n) @ T(19.2 * fat, 0, 96.1) @ X_AXIS, 1.7, "dome", k.H, claws=0)
            k.leaf(RZ(360 * i / n + 180 / n) @ T(15.6 * fat, 0, 100) @ RY(26) @ RZ(180), 8.5 if k.rich == 1 else 13)
        k.jewel(T(0, 0, 106.4), 4.8, "star", k.H, 6)
        for a in (0, 180):
            k.lathe([(4.4, -1.2), (5.2, -0.8), (5.2, 0.8), (4.4, 1.2)], 20, closed=True, M=RZ(a) @ T(21.6, 0, 69) @ RY(34), mat=k.T)
            k.jewel(RZ(a) @ T(27.2, 0, 75.8) @ RY(60), 2.6, "dome", k.H)
        for i in range(6):                                   # bands down the neck
            k.sweep(curve([polar(r * fat + 0.5, 60 * i + 30, z) for r, z in ((8.0, 79), (7.1, 68), (7.2, 62))], 9), [0.9, 1.1, 0.4], 8, mat=k.T)
    if k.rich == 2:
        k.halo(T(0, 0, 81) @ RX(7), 28, 50, a0=90, t=1.5)
        k.crown(T(0, 0, 40), 6.4, 6, 12, 34)
        for i in range(4):
            raw(k, curve([polar(18.4 * fat * f, 90 * i + 45 + 9 * math.sin(f * 9), z) for f, z in ((0.96, 93), (0.80, 89.4), (0.62, 86.6))] + [polar(8.7 * fat, 90 * i + 45, 80), polar(7.7 * fat, 90 * i + 50, 70)], k.n(16, 8)), 0.6, k.n(7, 4), mat=k.H)
    k.light(0, 0, 108)
    k.tip(0, 0, 108)


def rudder_cleaver(k):
    """A rudder with an edge. It still remembers its hinges."""
    haft(k, 112, 2.7, styles=("octagon", "turned", "twisted"))
    trim = "Brass" if k.rich == 0 else k.T
    W = k.vary("wide", 37, 0.12)
    rows = 5
    # boards that follow the outline of a rudder: narrow above, a belly below the water line
    out = lambda z: W * (0.62 + 0.40 * math.sin(math.pi * min(1, max(0, (104 - z) / 92)) ** 1.25))
    z0, z1 = 32, 106
    dice = k.dice("boards")
    for i in range(rows):
        x0, x1 = 3.6 + (i / rows), 0
        a, b = i / rows, (i + 1) / rows
        zs = np.linspace(z0 + 1, z1 - 1, 9)
        left = [(lerp(3.4, out(z) - 6, a) + 0.18, z) for z in zs]
        right = [(lerp(3.4, out(z) - 6, b) - 0.18, z) for z in zs[::-1]]
        top, low = dice.uniform(-1.2, 1.2), dice.uniform(-1.6, 1.6)
        pts = [(x, z + (low if z < 34 else top if z > 104 else 0) - (4 * b if z < 34 else 0) * (1 if k.rich else 1)) for x, z in left + right]
        mark = k.mark()
        k.slab(pts, 5.2 - 0.5 * i + dice.uniform(-0.3, 0.3), 0.6, mat="Wood")
        if k.hi:
            k.sculpt(mark, 0.62, "Wood", lambda P, N, i=i: 0.20 * core.fbm(P * np.array([1, 1, 0.10]), 1.1, i * 3 + 1, 3) - 0.35 * core.sm(0.35, 0.6, core.fbm(P * np.array([1, 1, 0.12]), 1.6, i + 20, 2)), 2, 7000, 400)
    zs = [z0 - 5, 44, 58, 72, 86, 98, z1 + 3]
    back, edge = [(out(z) - 7, z) for z in zs], [(out(z) + (3.0 if 40 < z < 100 else -2.5), z) for z in zs]
    edge[-1] = (back[-1][0] + 0.8, zs[-1] + 4)
    edge[0] = (back[0][0] + 0.8, zs[0] - 3)
    k.blade(back, edge, 4.6, "Steel", 46, nick=1.5 if k.rich == 0 else 0.7, fuller=0.8)
    for z in (42, 68, 94):                                   # pintles: straps from the shaft over the boards
        far = out(z) - 4
        k.lathe([(2.9, -4), (4.6, -3.7), (4.6, 3.7), (2.9, 4)], 18, M=T(0, 0, z), mat=trim)
        for y in (-1, 1):
            k.slab([(3, z - 2.6), (far * 0.72, z - 2.0), (far * 0.86, z - 3.2), (far, z), (far * 0.86, z + 3.2), (far * 0.72, z + 2.0), (3, z + 2.6)], 1.3, 0.35, M=T(0, y * 3.2, 0), mat=trim)
            for f in (0.25, 0.48, 0.68, 0.87):
                k.rivet((far * f, y * 3.9, z), (0, y, 0), 1.0, mat="Steel")
    k.lathe([(2.6, 108), (3.8, 109), (3.8, 113), (0, 115.5)], 14, mat=trim)
    if k.rich == 0:
        k.wind(20, 28, 3.1, 0.7)
        k.slab([(12, 50), (22, 49), (23, 58), (13, 59)], 1.2, 0.3, M=T(0, 2.9, 0), mat="Rust")
        for x, z in ((13.4, 51.4), (21, 50.6), (21.6, 56.8), (14.4, 57.6)):
            k.rivet((x, 3.4, z), (0, 1, 0), 0.8, mat="Steel")
        k.chain(curve([(4, -3.6, 94), (12, -5.4, 82), (20, -5, 86), (26, -4.2, 94)], 14), 1.2)
    else:
        for y in (-1, 1):
            k.scrollwork(T(17, y * 3.1, 81) @ RX(-90 * y), 22, 13, k.T)
            k.scrollwork(T(20, y * 3.1, 55) @ RX(-90 * y), 24, 14, k.T)
            k.glyphs(T(out(68) - 2.6, y * 2.0, 70) @ RX(-90 * y) @ RZ(90), 50, 5.0, 8 if k.rich == 1 else 9, w=0.42)
        for z in (44, 60, 76, 92):
            k.leaf(T(-2.4, 0, z) @ RY(-64) @ RZ(0), 11 if k.rich == 1 else 15)
        k.dress(12, 30, 2.7)
        k.crystal(T(0, 0, 113), 2.2, 12)
    if k.rich == 2:
        k.edge_light(back, edge, 2.8, 0.16, n=46)
        k.halo(T(16, 0, 69) @ RX(90), 45, 200, a0=180, t=1.5, shards=0)
        for i in range(5):
            k.crystal(T(-14 - 3 * math.sin(i * 1.4), 0, 40 + 14 * i) @ RY(-20 + 10 * i), 1.4, 9)
    k.light(17, 0, 81)
    k.tip(out(70), 0, 70)


def capstan_maul(k):
    """The drum that raises anchors, bars and all."""
    haft(k, 72, 2.8, styles=("turned", "octagon", "bound"))
    trim = "Brass" if k.rich == 0 else k.T
    c = 84
    fat = k.vary("fat", 1.0, 0.1)
    k.lathe([(3, 66), (12.5 * fat, 67), (14.2 * fat, 69), (14.2 * fat, 71.5), (10, 73), (9.0 * fat, 84), (10.4 * fat, 93), (14.4 * fat, 95), (15.4 * fat, 97), (15.4 * fat, 102.5), (13.6 * fat, 104.6), (6, 106.4), (0, 106.6)], 40, mat="Wood" if k.rich < 2 else "Starstone")
    for i in range(8):                                       # whelps: the ribs on which the cable bites
        k.box((4.2, 4.0, 19), (10.9 * fat, 0, 0), c=1.0, taper=(1.1, 0.9), M=T(0, 0, 83) @ RZ(45 * i), mat="Wood")
        k.box((1.3, 2.4, 15), (13.2 * fat, 0, 0), c=0.4, M=T(0, 0, 83) @ RZ(45 * i), mat=trim)
    k.gear(16.4 * fat, 22, 3.0, hole=0.5, spokes=0, M=T(0, 0, 68.6), mat="Steel")
    for z, r in ((73.4, 11.2), (95.6, 15.0), (103.6, 14.4)):
        k.lathe([(r * fat - 1, -0.9), (r * fat + 0.9, -0.8), (r * fat + 0.9, 0.8), (r * fat - 1, 0.9)], 40, closed=True, M=T(0, 0, z), mat=trim)
    bars = k.pick("bars", 6, 5, 8)
    for i in range(bars):
        m = T(0, 0, 99.6) @ RZ(360 * i / bars)
        far = 31 if k.rich == 0 or i % 2 == 0 else 26
        if k.rich == 0 and i == 2:                           # one is broken
            far = 21
        k.box((far - 12, 3.7, 3.9), (12 + (far - 12) / 2, 0, 0), c=0.6, M=m, mat="Wood")
        k.lathe([(2.6, -2.2), (3.4, -2), (3.4, 2), (2.6, 2.2)], 14, closed=True, M=m @ T(16.2 * fat, 0, 0) @ X_AXIS, mat=trim)
        if far > 22:
            if k.rich == 0:
                k.lathe([(2.2, -3.4), (3.1, -3.2), (3.3, 1.8), (2.4, 2.8), (0, 3)], 12, M=m @ T(far, 0, 0) @ X_AXIS, mat="Steel")
            else:
                k.lathe([(2.2, -4), (3.2, -3.6), (3.6, 0.6), (2.0, 1.8)], 14, M=m @ T(far, 0, 0) @ X_AXIS, mat=k.T)
                k.crystal(m @ T(far + 1.2, 0, 0) @ X_AXIS, 1.9, 8 if k.rich == 1 else 12)
                k.leaf(m @ T(far - 5, 0, 1.6) @ RZ(180), 7 if k.rich == 1 else 10)
    turns = 4
    k.rope([polar(13.4 * fat, 20 * i, 76.5 + 13 * i / (18 * turns)) for i in range(18 * turns + 1)], 1.3) if k.rich == 0 else k.chain([polar(14.6 * fat, 20 * i, 77 + 12 * i / 54) for i in range(55)], 1.6, mat="Steel")
    k.sweep([(16, 5, 74), (20, 0, 71.5), (17.5, -3, 69)], [1.2, 1.6, 0.8], 8, mat="Steel")
    if k.rich == 0:
        k.dress(14, 56, 2.8)
        k.lathe([(0, 106), (5, 106), (4.6, 108), (0, 108.8)], 16, mat=trim)
        k.jewel(T(0, 0, 108), 2.4, "dome", "Amber")
    else:
        k.dress(16, 60, 2.8)
        k.lathe([(6.4, 105.8), (8.6, 106.4), (8.0, 108.4), (6.2, 108.8)], 28, closed=True, mat=k.T)
        k.jewel(T(0, 0, 107), 5.6, "star", k.H, 6)
        k.crown(T(0, 0, 64), 4.0, 6, 11, 58)
        for i in range(8):
            k.box((0.8, 1.0, 14), (14.1 * fat, 0, 0), c=0.2, M=T(0, 0, 83) @ RZ(45 * i), mat=k.H)
    if k.rich == 2:
        k.halo(T(0, 0, 87), 24, 40, a0=30, t=1.5)
        k.gear(23, 40, 1.4, hole=0.72, spokes=0, M=T(0, 0, 62.0), mat=k.T)
        k.torus(18.4, 0.6, (0, 0, 63.2), 48, 6, mat=k.H)
    k.light(0, 0, 108)
    k.tip(20, 0, 99)


def gong_staff(k):
    """A gong in its frame, and the beater that travels with it."""
    haft(k, 56, 2.6, styles=("twisted", "octagon", "turned"))
    trim = "Steel" if k.rich == 0 else k.T
    c, R = 86, k.vary("gong", 24, 0.1)
    F = T(0, 0, c)
    rays = 12

    def face(f, a):                                          # hammered bronze: boss, ring, dents; the finer ones carry a sun
        z = 2.6 * (1 - f * f) + 3.6 * math.exp(-(f / 0.22) ** 2) + 0.9 * math.exp(-((f - 0.62) / 0.05) ** 2) - 2.2 * max(0, f - 0.9) * 10 * 0.5
        if k.rich and 0.28 < f < 0.58:
            z += 0.75 * max(0.0, 1 - abs(((a * rays / 360 + 0.5) % 1) - 0.5) * 2 / (0.62 - f) * 0.20)
        return z + 0.26 * wob(polar(f * R, a), 2.2, 6)
    def beaten(p):                                           # polished where the beater falls and along the rings, tarnished between them
        f = math.hypot(p.y, p.z - c) / R if abs(p.z) > 40 else math.hypot(p.x, p.y) / R
        ring = max(0.0, 1 - abs(f - 0.62) / 0.055) + max(0.0, 1 - abs(f - 0.90) / 0.05)
        return min(1.0, 0.95 * max(0.0, 1 - f / 0.34) ** 0.5 + 0.9 * ring + 0.30 + 0.45 * max(0.0, wob(p, 1.9, 6)))

    def tone(p):
        f = math.hypot(p.y, p.z - c) / R if abs(p.z) > 40 else math.hypot(p.x, p.y) / R
        dark = max(0.0, 1 - abs(f - 0.535) / 0.045) + max(0.0, 1 - abs(f - 0.80) / 0.075) + 0.7 * max(0.0, 1 - abs(f - 0.26) / 0.05)
        return 1.12 - 0.62 * min(1.0, dark)
    for s in (-1, 1):
        k.disc(F @ X_AXIS @ (I4 if s > 0 else RX(180)) @ T(0, 0, 0.6), R, face, 0.9, 26, 96, mat="Brass", wear=beaten, sh=tone)
    if k.rich:
        for s in (-1, 1):
            k.jewel(F @ X_AXIS @ (I4 if s > 0 else RX(180)) @ T(0, 0, 3.6), 3.6, "dome", k.H, 6)
            k.torus(R * 0.74, 0.5, M=F @ X_AXIS @ (I4 if s > 0 else RX(180)) @ T(0, 0, 0.9), seg=60, mat=k.H)
    Q = R + 6.5
    gap = 26 if k.rich < 2 else 0
    frame = [Vector((0, Q * math.sin(math.radians(a)), c + Q * math.cos(math.radians(a)))) for a in np.linspace(gap, 360 - gap, 60)]
    raw(k, frame, lambda t: 2.4 - 0.9 * abs(2 * t - 1) ** 2 if gap else 2.0, k.n(14, 7), up=(1, 0, 0), mat="Wood" if k.rich == 0 else k.T)
    if gap:
        for s, q in ((1, frame[0]), (-1, frame[-1])):         # its open ends roll up
            k.volute(T(*q) @ RZ(90) @ RX(90) @ RZ(-s * 62) @ Matrix.Diagonal((s, 1, 1, 1)), 9, 1.2, 0.14, "Wood" if k.rich == 0 else k.T, stem=0.2)
    n = 8 if k.rich else 6
    for i in range(n):                                       # the cords that carry the disc
        a = 360 * (i + 0.5) / n
        d = Vector((0, math.sin(math.radians(a)), math.cos(math.radians(a))))
        mid = Vector((0, 0, c))
        k.rope([mid + d * (R - 1.2), mid + d * (Q - 0.5)], 0.6)
        k.lathe([(1.7, -1.6), (2.9, -1.4), (2.9, 1.4), (1.7, 1.6)], 14, closed=True, M=aim(Vector((0, d.z, -d.y)), mid + d * Q), mat="Steel" if k.rich == 0 else k.T)
    k.lathe([(2.6, 46), (4.8, 48), (5.4, 52), (4.2, 56), (3.0, 58)], 20, mat=trim)
    k.crown(T(0, 0, 52), 3.0, 4, 11 if k.rich else 8, 50, a0=0, motif=None if k.rich else "scroll")
    # the beater in its clip
    k.sweep([(5.4, 0, 12), (5.4, 0, 40)], 0.9, 8, mat="Wood")
    k.ball((6.6, 6.6, 7.4), (5.4, 0, 42.5), 14, 10, mat="Cloth", bump=lambda d: 1 + 0.03 * math.sin(d.z * 30))
    for z in (16, 30):
        k.box((6, 2.0, 1.6), (3.6, 0, z), c=0.4, mat=trim)
    if k.rich == 0:
        k.dress(-26, -12, 2.6) if False else k.wind(33, 38, 3.0, 0.6)
        k.tassel((0, -Q - 1, c - 6), 9)
        k.tassel((0, Q + 1, c - 6), 9)
    else:
        for i in range(11 if k.rich == 1 else 15):
            a = lerp(gap + 14, 346 - gap, i / (10 if k.rich == 1 else 14))
            if abs(a - 180) < 22:
                continue
            d = Vector((0, math.sin(math.radians(a)), math.cos(math.radians(a))))
            k.leaf(aim(d, Vector((0, 0, c)) + d * (Q + 1.4)) @ RZ(90 if a < 180 else -90), 8.5 if k.rich == 1 else 13)
        k.dress(48 - 32, 44, 2.6)
        k.ribbon((0, Q + 1, c - 8), 34, 6, 90, lean=0.15)
        k.ribbon((0, -Q - 1, c - 8), 34, 6, -90, lean=0.15)
    if k.rich == 2:
        for s in (-1, 1):
            k.halo(F @ T(s * 7.5, 0, 0) @ X_AXIS, R * 0.62, 70, a0=0 if s > 0 else 120, t=0.8, shards=0)
            k.halo(F @ T(s * 13, 0, 0) @ X_AXIS, R * 0.42, 110, a0=140, t=0.7, shards=0)
    k.light(6, 0, c)
    k.tip(4, 0, c)


WIZARD = {"TideCrook": tide_crook, "OrreryStaff": orrery_staff, "LanternPole": lantern_pole, "CagedMoon": caged_moon, "ChainedAlmanac": chained_almanac,
          "QuillWand": quill_wand, "LensWand": lens_wand, "NautilusStaff": nautilus_staff}
BELLWARDEN = {"WardenOar": warden_oar, "TollPole": toll_pole, "GrapnelAnchor": grapnel_anchor, "PileMaul": pile_maul, "BollardClub": bollard_club,
              "RudderCleaver": rudder_cleaver, "CapstanMaul": capstan_maul, "GongStaff": gong_staff}
