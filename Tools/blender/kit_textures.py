"""Tiling surface textures for every material in EGloamMat, made with numpy only.

  blender --background --factory-startup --python-exit-code 7 --python kit_textures.py -- [--only Slate,Rust] [--size 1024] [--sheet FILE]
(any Python with numpy runs it too)

Two sizes: --size 1024 (the default) writes to Art/Textures, --size 2048 to Art/Textures2K. Both show the same picture: the
larger one keeps every shape of the smaller and adds finer grain. ue_import.py takes the large file where there is one, and the
game shows its finest level only at quality 2 (Rules/GloamSurfaces.cpp).

Writes to Art/Textures:
  T_<Mat>_C.png  colour divided by the material's Tint and by 4, display encoded. Mean x 4 = 1, so Tint stays the true colour.
  T_<Mat>_N.png  slope of the surface along +U and +V, as a normal map. No flips: +V is down the picture.
  T_<Mat>_R.png  R roughness around the material's Rough (0.5 = no change), G hollows, B height, A mask
                 (mask: where it is metal, or where it glows; see MASKS)
  T_GloamMacro.png  four broad noises for large-scale variation: R tone, G puddles, B growth, A hue
  T_GloamSoil.png   what grows or settles on things: RG slope of small cushions, B height, A how dry the tips are
  T_GloamGrain.png  relief that is laid over everything, broad and fine: RG slope, B height, A a second, softer height
  T_GloamMarks.png  sixteen marks that the floor material scatters by itself: cracks, stains, symbols, traces (see marks())
  sizes.json     how many centimetres one tile covers; ue_import.py and the preview materials read it
"""
import argparse
import inspect
import json
import math
import os
import struct
import sys
import zlib

import numpy as np

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
OUT = os.path.join(ROOT, "Art", "Textures")
VERSION = 3                      # raise it to have every texture made again
TAU = math.tau
BASE = 1024                      # lengths in pixels below are meant for this size and grow with N
N = 1024

F = np.float32


# ---------------------------------------------------------------- Noise. Everything repeats at the edge.

def rng(*key):
    return np.random.default_rng(zlib.crc32(repr(key).encode()))


def _freq(n):
    f = np.fft.fftfreq(n, 1.0 / n).astype(F)
    g = np.fft.rfftfreq(n, 1.0 / n).astype(F)
    return g[None, :], f[:, None]                # along U, along V


def flow(seed, beta=2.0, low=1.0, high=None, stretch=(1.0, 1.0)):
    """Cloudy noise with mean 0 and deviation 1. beta: how soft. low, high: waves per tile.
    stretch > 1 draws the shapes out along that axis (U, V)."""
    n = N
    fu, fv = _freq(n)
    f = np.sqrt((fu * stretch[0]) ** 2 + (fv * stretch[1]) ** 2)
    f[0, 0] = 1
    gain = f ** (-beta * .78)
    gain *= 1 - np.exp(-(f / low) ** 4)
    if high:
        gain *= np.exp(-(f / high) ** 2)
    gain[0, 0] = 0
    if n > BASE:
        return _finer(seed, gain)
    white = np.fft.rfft2(rng("flow", seed).standard_normal((n, n)).astype(F))
    out = np.fft.irfft2(white * gain, s=(n, n)).astype(F)
    return (out - out.mean()) / (out.std() + 1e-9)


def _finer(seed, gain):
    """The same clouds as at BASE, with the waves that only fit into more pixels added to them."""
    n, half = N, BASE // 2
    white = np.fft.rfft2(rng("finer", seed).standard_normal((n, n)).astype(F))
    known = np.fft.rfft2(rng("flow", seed).standard_normal((BASE, BASE)).astype(F)) * (n / BASE)
    white[:half, :half] = known[:half, :half]
    white[-half + 1:, :half] = known[-half + 1:, :half]
    white *= gain
    # Measured on the known waves alone, so that they come out as strong as in the small picture.
    power = np.abs(white[:, :half]) ** 2
    known_power = power[:half].sum(0) + power[-half + 1:].sum(0)
    spread = math.sqrt(float(known_power[0] + 2 * known_power[1:].sum())) / (n * n)
    return (np.fft.irfft2(white, s=(n, n)) / (spread + 1e-9)).astype(F)


def even(x):
    """Spreads a flow evenly over 0..1."""
    return (0.5 + 0.5 * np.tanh(x * 0.85)).astype(F)


def step(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    return a + (b - a) * t


def blur(x, sigma):
    fu, fv = _freq(x.shape[0])
    gain = np.exp(-2 * (math.pi * sigma / x.shape[0]) ** 2 * (fu ** 2 + fv ** 2))
    return np.fft.irfft2(np.fft.rfft2(x) * gain, s=x.shape).astype(F)


def push(x, du, dv):
    """x read du, dv pixels away, smoothly and wrapping round."""
    n = x.shape[0]
    v, u = np.mgrid[0:n, 0:n].astype(F)
    if n > BASE:
        du, dv = du * (n / BASE), dv * (n / BASE)
    u, v = u + du, v + dv
    iu, iv = np.floor(u).astype(np.int32), np.floor(v).astype(np.int32)
    fu, fv = u - iu, v - iv
    a, b = iu % n, (iu + 1) % n
    c, d = iv % n, (iv + 1) % n
    return ((x[c, a] * (1 - fu) + x[c, b] * fu) * (1 - fv) + (x[d, a] * (1 - fu) + x[d, b] * fu) * fv).astype(F)


def cells(seed, count, jitter=0.9, stretch=(1, 1), bend=None):
    """Nearest-point pattern: distance to the nearest point, to the next one, and a number for each cell.
    count: cells along one side. Distances are in cells."""
    n = N
    cu, cv = max(2, round(count / stretch[0])), max(2, round(count / stretch[1]))
    r = rng("cells", seed)
    pu, pv, tag = r.random((cv, cu)), r.random((cv, cu)), r.random((cv, cu))
    v, u = np.mgrid[0:n, 0:n].astype(F)
    if bend is not None:
        k = max(1, n // BASE)
        u, v = u + bend[0] * k, v + bend[1] * k
    u, v = u * cu / n, v * cv / n
    iu, iv = np.floor(u).astype(np.int32), np.floor(v).astype(np.int32)
    near = np.full((n, n), 9.0, F)
    nxt = near.copy()
    ident = np.zeros((n, n), F)
    for dv in (-1, 0, 1):
        for du in (-1, 0, 1):
            a, b = (iu + du) % cu, (iv + dv) % cv
            x = iu + du + 0.5 + (pu[b, a] - 0.5) * jitter - u
            y = iv + dv + 0.5 + (pv[b, a] - 0.5) * jitter - v
            d = np.sqrt(x * x + y * y).astype(F)
            closer = d < near
            nxt = np.where(closer, near, np.minimum(nxt, d))
            ident = np.where(closer, tag[b, a], ident).astype(F)
            near = np.where(closer, d, near)
    return near, nxt, ident


def pocks(seed, count, size=.30, keep=.5):
    """Small hollows of many sizes and uneven outline, 0..1. size: of the largest, in cells."""
    near, _, tag = cells(seed, count, 1.0, bend=(flow((seed, "u"), 1.4, 14) * 3.0, flow((seed, "v"), 1.4, 14) * 3.0))
    pick = np.clip((tag - keep) / (1 - keep), 0, 1)
    reach = size * (.18 + .82 * pick ** 2.2)
    return step(1.0, .45, near / reach) * (tag > keep)


def strokes(seed, count, length, width, spread=0.3, angle=0.0):
    """Fine scratches in 0..1: straight, tapered, scattered over the tile. Lengths in pixels."""
    out = np.zeros((N, N), F)
    if N > BASE:
        length, width = length * N / BASE, width * N / BASE
    r = rng("strokes", seed)
    for _ in range(count):
        a = angle + r.normal() * spread
        half = length * r.uniform(0.3, 1.0) / 2
        x0, y0 = r.random(2) * N
        steps = max(2, int(half * 2))
        t = np.linspace(-1, 1, steps)
        curve = r.normal() * 0.06 * half
        x = x0 + math.cos(a) * t * half - math.sin(a) * curve * t * t
        y = y0 + math.sin(a) * t * half + math.cos(a) * curve * t * t
        out[np.round(y).astype(int) % N, np.round(x).astype(int) % N] = (1 - t * t) * r.uniform(0.3, 1.0)
    return np.clip(blur(out, width) * width * 2.6, 0, 1)


def rgb(*c):
    return np.array(c, F)


def paint(*layers):
    """First a colour, then (colour, amount) pairs laid over it."""
    out = np.broadcast_to(layers[0], (N, N, 3)).astype(F)
    for colour, amount in layers[1:]:
        out = out + (np.broadcast_to(colour, (N, N, 3)) - out) * amount[..., None]
    return out


# ---------------------------------------------------------------- Surfaces
# Each returns colour (light, not display), height in cm, roughness, mask, and the tile size in cm.

def Slate():
    size = 260
    bend = (flow("s1", 2.6) * 26, flow("s2", 2.6) * 26)
    broad = push(flow("s3", 2.5, 1.5), *bend)
    lift = broad * 2.6 + flow("s4", 2.2, 5) * 0.32          # the stone splits in thin sheets
    sheet = np.floor(lift)
    ledge = sheet + step(0.0, 0.16, lift - sheet)
    tone = np.sin(sheet * 37.7) * 0.5 + 0.5
    fine, grit = flow("s5", 1.5, 14), flow("s6", 0.5, 60)
    h = ledge * 0.30 + fine * 0.045 + grit * 0.012
    vein = 1 - step(0.0, 0.035, np.abs(push(flow("s7", 2.8, 1.2), *bend)))
    vein *= step(0.5, 1.1, flow("s8", 2.2, 1.5))
    pits = pocks("s9", 40, .34, .6) * step(-.2, 1.0, flow("s10", 2))
    h = h - pits * 0.12
    hue = even(flow("s11", 2.4, 1))
    c = paint(rgb(.105, .125, .150), (rgb(.150, .150, .152), hue * 0.55), (rgb(.080, .118, .122), step(.6, .95, even(flow("s12", 2.2, 2))) * .7),
              (rgb(.42, .43, .42), vein * .55), (rgb(.05, .055, .065), pits * .6))
    c *= (0.80 + 0.36 * tone + 0.10 * fine + 0.05 * grit)[..., None]
    return c, h, 0.60 - 0.10 * tone + 0.05 * fine + pits * .15, None, size


def Silt():
    size = 230
    du = flow("i1", 2.5) * 30
    v, u = np.mgrid[0:N, 0:N].astype(F) / N
    wave = np.sin(TAU * (9 * v + 2 * u) + flow("i2", 2.8, 1.2) * 2.4)
    ripple = 1 - np.abs(wave) ** 0.8
    ripple = push(ripple.astype(F), du, 0) * step(-1.2, .6, flow("i3", 2.4, 1.5))
    stones = pocks("i4", 24, .42, .55) * step(-.4, .8, flow("i9", 2, 2))
    tag = even(flow("i10", 1.4, 8))
    grain = flow("i5", .3, 90)
    h = ripple * .75 + flow("i6", 2.4, 3) * .22 + stones * .55 + grain * .02
    c = paint(rgb(.165, .135, .092), (rgb(.21, .185, .14), ripple * .6), (rgb(.09, .085, .062), step(.55, .9, even(flow("i7", 2.3, 1.5))) * .75),
              (rgb(.24, .23, .21), stones * (.4 + tag * .5)))
    c *= (1 + grain * .10 + flow("i8", 1.6, 12) * .05)[..., None]
    return c, h, .84 - ripple * .10 - stones * .22, None, size


def Brass():
    size = 170
    dent = flow("b1", 2.8, 2) * .10
    brush = flow("b2", 1.0, 12, None, (1, 14))
    worn = strokes("b3", 260, 150, .8, .7) + strokes("b4", 160, 60, .7, 3)
    low = even(flow("b5", 2.3, 2) + flow("b6", 1.4, 14) * .45)
    patina = step(.80, .95, low)                            # green crust in the damp corners
    dull = step(.35, .8, even(flow("b7", 2.1, 2.5)))
    spots = pocks("b8", 34, .32) * step(.2, 1.1, flow("b9", 2, 3))
    crust = flow("b10", 1.2, 30)
    h = dent + brush * .006 - worn * .03 + patina * (.05 + crust * .018) - spots * .03
    c = paint(rgb(.78, .52, .19), (rgb(.54, .335, .11), dull * .45), (rgb(.95, .72, .34), np.clip(worn, 0, 1) * .55),
              (rgb(.22, .12, .05), spots * .75), (rgb(.10, .22, .165), patina * .62))
    c *= (1 + brush * .05 + crust * patina * .12)[..., None]
    rough = .32 + dull * .10 + brush * .03 + patina * .38 + spots * .2 - worn * .05
    return c, h, rough, 1 - np.clip(patina * .95 + spots * .5, 0, 1), size


def Amber():
    size = 90
    swirl = push(flow("a1", 2.6, 1.5), flow("a2", 2.6) * 60, flow("a3", 2.6) * 60)
    near = cells("a4", 22)[0]
    bubble = step(.24, .16, near) * step(.4, 1.0, flow("a5", 2, 2))
    glow = np.clip(.55 + .30 * even(swirl) + .25 * bubble + .10 * flow("a6", 1.6, 8), .2, 1)
    c = paint(rgb(1.0, .50, .15), (rgb(1.0, .74, .36), even(swirl)), (rgb(1, .9, .65), bubble * .7))
    return c, swirl * .05 + bubble * .08, .24 + even(swirl) * .12, glow, size


def Teal():
    size = 110
    bend = (flow("t1", 2.4, 2) * 12, flow("t2", 2.4, 2) * 12)
    n1, n2, tag = cells("t3", 13, .95, bend=bend)
    wall = step(.0, .16, n2 - n1)
    m1, m2, _ = cells("t4", 46, .9)
    skin = step(0, .22, m2 - m1)
    vein = 1 - step(0, .05, np.abs(flow("t5", 2.5, 2.5)))
    spot = step(.30, .10, n1) * (tag > .45)
    h = wall * .22 + (1 - n1) * .28 + skin * .05
    c = paint(rgb(.045, .40, .34), (rgb(.03, .72, .58), even(flow("t6", 2.2, 2)) * .8), (rgb(.02, .16, .17), (1 - wall) * .7),
              (rgb(.55, 1.0, .78), spot * .85), (rgb(.12, .85, .8), vein * .4))
    c *= (.82 + .25 * tag + .12 * skin)[..., None]
    return c, h, .42 + .14 * (1 - skin) - spot * .1, np.clip(spot + vein * .55 + (1 - wall) * .12 + .10, 0, 1), size


def weave(count, twill=0):
    """Threads over and under: height 0..1, which thread is on top, distance along it, and a number per thread."""
    v, u = np.mgrid[0:N, 0:N].astype(F) * count / N
    iu, iv = np.floor(u).astype(int), np.floor(v).astype(int)
    fu, fv = u - iu - .5, v - iv - .5
    over = ((iu + iv) % 2 == 0) if not twill else ((iu + iv) % 4 < 2)
    a = np.sqrt(np.clip(1 - (fv * 1.9) ** 2, 0, 1)) * (.55 + .45 * np.cos(fu * math.pi))
    b = np.sqrt(np.clip(1 - (fu * 1.9) ** 2, 0, 1)) * (.55 + .45 * np.cos(fv * math.pi))
    r = rng("weave", count, twill)
    ta, tb = r.random(count)[iv % count], r.random(count)[iu % count]
    return np.where(over, a, b).astype(F), over, np.where(over, ta, tb).astype(F)


def Cloth():
    size = 70
    top, over, tag = weave(96, 1)
    slub = flow("c1", 1.0, 20, None, (1, 5))
    fade = even(flow("c2", 2.4, 1.2))
    stain = step(.68, .9, even(flow("c3", 2.2, 1.6)))
    h = top * .10 + flow("c4", 2.6, 2) * .10
    c = paint(rgb(.150, .064, .043), (rgb(.215, .115, .078), fade * .6), (rgb(.07, .038, .032), stain * .6))
    c *= (.45 + .60 * top + .20 * tag + .05 * slub)[..., None]
    return c, h, .86 - top * .06 + stain * .05, None, size


def Shell():
    size = 120
    v, u = np.mgrid[0:N, 0:N].astype(F) / N
    warp = flow("h1", 2.6, 1.2) * .30
    rib = np.sin(TAU * 11 * v + warp * 6 + .6 * np.sin(TAU * 2 * u))
    line = np.sin(TAU * 44 * v + warp * 24 + 2.4 * np.sin(TAU * 2 * u))
    band = even(np.sin(TAU * 3 * v + warp * 5).astype(F) * 1.3)
    pit = pocks("h2", 40, .30) * step(.2, 1.2, flow("h3", 2, 3))
    h = (rib * .10 + line * .025 - pit * .10).astype(F)
    sheen = flow("h4", 2.4, 1.5)
    c = paint(rgb(.50, .43, .32), (rgb(.66, .58, .46), step(-.2, 1, rib).astype(F) * .5), (rgb(.30, .22, .15), band * .55),
              (rgb(.62, .52, .56), step(.4, 1.5, sheen) * .5), (rgb(.18, .14, .1), pit * .7))
    c *= (1 + .06 * line + .05 * flow("h5", 1.2, 20))[..., None]
    return c.astype(F), h, .50 + .12 * band - .10 * step(.4, 1.5, sheen), None, size


def Glass():
    size = 120
    wavy = flow("g1", 2.8, 1.5)
    bubble = step(.20, .10, cells("g2", 26)[0]) * step(.8, 1.4, flow("g3", 2, 2))
    smear = step(.4, 1.5, flow("g4", 1.8, 3, None, (1, 3)))
    c = paint(rgb(.30, .56, .58), (rgb(.42, .72, .70), even(wavy) * .6), (rgb(.7, .85, .85), bubble * .5), (rgb(.36, .44, .42), smear * .3))
    return c, wavy * .05 + bubble * .04, .07 + smear * .16, np.clip(.4 + .4 * even(wavy) + bubble * .4, 0, 1), size


def Skin():
    size = 40
    near, nxt, _ = cells("k1", 90, .95)
    pore = step(.35, .05, near)
    crease = 1 - step(0, .10, nxt - near)
    blotch = even(flow("k2", 2.3, 2))
    h = -pore * .012 - crease * .006 + flow("k3", 2.2, 5) * .012
    c = paint(rgb(.53, .33, .24), (rgb(.60, .29, .21), blotch * .55), (rgb(.38, .25, .21), step(.6, .95, even(flow("k4", 2.2, 3))) * .4))
    c *= (1 - pore * .10 + flow("k5", 1.4, 20) * .03)[..., None]
    return c, h, .50 + .08 * blotch - .05 * crease, None, size


def Leather():
    size = 80
    bend = (flow("l1", 2.2, 3) * 8, flow("l2", 2.2, 3) * 8)
    near, nxt, tag = cells("l3", 44, .95, bend=bend)
    grain = step(0, .30, nxt - near)
    fold = np.abs(flow("l4", 2.6, 2.5, None, (1, 2.2)))
    crease = 1 - step(0, .10, fold)
    rub = step(.55, .95, even(flow("l5", 2.2, 2)))
    cut = strokes("l6", 70, 90, .8, 3)
    h = grain * .05 - crease * .09 - cut * .05 + flow("l7", 2.4, 2) * .05
    c = paint(rgb(.155, .080, .042), (rgb(.26, .155, .090), rub * .75), (rgb(.07, .035, .02), crease * .7), (rgb(.36, .25, .16), cut * .5))
    c *= (.70 + .30 * grain + .10 * tag)[..., None]
    return c, h, .58 - rub * .14 + crease * .12, None, size


def Steel():
    size = 170
    brush = flow("e1", .9, 14, None, (1, 18))
    worn = strokes("e2", 420, 170, .7, .5) + strokes("e3", 200, 50, .7, 3)
    stain = step(.55, 1.0, even(flow("e4", 2.2, 2)))
    rust = step(.90, .99, even(flow("e5", 2.0, 3) + flow("e6", 1.0, 40) * .4))
    dent = flow("e7", 2.8, 2)
    h = dent * .11 + brush * .004 - worn * .022 + rust * (.05 + flow("e8", 1, 40) * .02)
    c = paint(rgb(.47, .49, .52), (rgb(.33, .34, .36), stain * .60), (rgb(.70, .72, .74), np.clip(worn, 0, 1) * .5), (rgb(.13, .058, .028), rust * .85))
    c *= (1 + brush * .05 + dent * .03)[..., None]
    return c, h, .30 + brush * .03 + stain * .18 + rust * .45 - worn * .04, 1 - rust * .8, size


def Linen():
    size = 60
    top, over, tag = weave(72)
    fray = flow("n1", .6, 60)
    dirt = step(.55, .92, even(flow("n2", 2.2, 1.6)))
    h = top * .10 + fray * .008 + flow("n3", 2.5, 2) * .08
    c = paint(rgb(.56, .51, .41), (rgb(.36, .30, .22), dirt * .7))
    c *= (.48 + .55 * top + .18 * tag + .04 * fray)[..., None]
    return c, h, .88 - top * .05, None, size


def Fur():
    size = 45
    bend = (flow("f1", 2.4, 2) * 30, flow("f2", 2.4, 2) * 14)
    hair = push(flow("f3", .9, 16, None, (13, 1)), *bend)
    tuft = push(flow("f4", 1.6, 5, 40, (5, 1)), *bend)
    patch = even(flow("f5", 2.3, 1.5))
    h = hair * .05 + tuft * .10
    c = paint(rgb(.20, .145, .10), (rgb(.34, .26, .185), step(-.2, 1.6, hair) * .75), (rgb(.085, .06, .045), patch * .5))
    c *= (.92 + .14 * tuft)[..., None]
    return np.maximum(c, .01), h, .78 - .10 * step(0, 2, hair), None, size


def Wood():
    size = 160                                               # grain runs along V, so boards lie along Y and uprights along Z
    long = flow("w1", 2.4, 1.2, None, (1, 5)) * 1.0
    v, u = np.mgrid[0:N, 0:N].astype(F) / N
    rings = np.zeros((N, N), F)
    r = rng("knots")
    knot = np.zeros((N, N), F)
    for _ in range(4):                                       # knots push the grain aside
        x, y, s = r.random(), r.random(), r.uniform(.018, .034)
        dx, dy = (u - x + .5) % 1 - .5, (v - y + .5) % 1 - .5
        d = np.sqrt((dx / s) ** 2 + (dy / (s * 1.9)) ** 2)
        knot = np.maximum(knot, np.exp(-d * d * .7))
        rings += np.exp(-d * .9) * 5.5
    phase = u * 13 + long * .75 + rings
    ring = (phase % 1.0)
    late = step(.45, .93, ring) * (1 - step(.93, 1.0, ring))
    pore = flow("w2", .7, 30, None, (1, 26))
    split = (1 - step(0, .045, np.abs(flow("w3", 2.0, 3, None, (1, 14))))) * step(.8, 1.5, flow("w4", 2, 2))
    grey = even(flow("w5", 2.3, 1.2))
    h = late * .07 + pore * .014 - split * .30 - knot * .08
    c = paint(rgb(.285, .168, .088), (rgb(.120, .064, .034), late * .72), (rgb(.235, .185, .135), grey * .50), (rgb(.06, .034, .02), knot * .75),
              (rgb(.03, .018, .012), split * .9))
    c *= (1 + pore * .07)[..., None]
    return c, h, .66 + pore * .03 - late * .08 + split * .2, None, size


def Bone():
    size = 110
    pore = pocks("o1", 56, .40, .3) * step(-.1, 1.0, flow("o2", 2.2, 2.5))
    crack = 1 - step(0, .022, np.abs(push(flow("o3", 2.4, 2, None, (1, 2.5)), flow("o4", 1.8, 8) * 4, 0)))
    crack *= step(.2, 1.0, flow("o5", 2.2, 2))
    old = even(flow("o6", 2.3, 1.5))
    fibre = flow("o7", 1.1, 14, None, (1, 8))
    h = flow("o8", 2.5, 2) * .10 + fibre * .012 - pore * .11 - crack * .10
    c = paint(rgb(.70, .63, .50), (rgb(.50, .39, .25), old * .62), (rgb(.24, .17, .11), np.maximum(pore, crack) * .72))
    c *= (1 + fibre * .035)[..., None]
    return c, h, .55 + .10 * old + pore * .15, None, size


def Rust():
    size = 240
    flake = flow("r1", 2.1, 2.5) + flow("r2", 1.3, 16) * .30
    sheet = np.floor(flake * 1.7)
    edge = step(0, .20, flake * 1.7 - sheet)
    deep = step(.45, .85, even(flow("r3", 2.2, 2) + flow("r4", 1.1, 24) * .35))      # orange bloom
    bare = step(.86, .95, even(flow("r5", 2.2, 2.2) + flow("r6", 1.3, 20) * .3))     # old paint, still holding
    grit = flow("r7", .5, 50)
    drip = step(.5, 1.6, flow("r8", 1.8, 3, None, (1, 7)))
    pits = pocks("r9", 50, .42, .35) * step(-.1, 1, flow("r10", 2, 3))
    h = (sheet + edge) * .085 + grit * .018 + bare * .09 - pits * .10
    c = paint(rgb(.20, .092, .048), (rgb(.33, .140, .055), deep * .75), (rgb(.105, .060, .045), drip * .55),
              (rgb(.095, .105, .100), bare * .75), (rgb(.05, .028, .02), pits * .7))
    c *= (1 + grit * .10 + (edge - .8) * .15)[..., None]
    return c, h, .80 + grit * .03 - bare * .34, np.clip(.15 + (1 - deep) * .35, 0, 1) * (1 - bare), size


def Kelp():
    size = 130
    v, u = np.mgrid[0:N, 0:N].astype(F) / N
    bend = flow("p1", 2.6, 1.5) * .05
    lane = np.abs(((u + bend) * 5) % 1 - .5) * 2              # broad blades side by side, along V
    tag = np.sin(np.floor((u + bend) * 5) % 5 * 71.3) * .5 + .5
    rib = step(.12, .0, lane)
    side = np.sin((v * 22 + lane * 2.6) * TAU + flow("p2", 2.2, 3) * .6)
    vein = step(.72, 1, side)
    seam = step(.86, 1.0, lane) * .6
    wrinkle = flow("p3", 1.9, 8)
    blister = pocks("p4", 22, .4) * step(.1, 1, flow("p5", 2, 3))
    h = (rib * .16 + vein * .05 - seam * .34 + wrinkle * .035 + blister * .10 + (1 - lane) * .10).astype(F)
    c = paint(rgb(.055, .150, .050), (rgb(.13, .235, .070), step(.2, .9, even(flow("p6", 2.2, 1.6))) * .7), (rgb(.16, .105, .035), step(.6, .95, even(flow("p7", 2.2, 2))) * .55),
              (rgb(.16, .32, .13), np.maximum(rib, vein * .5).astype(F) * .5), (rgb(.012, .035, .02), seam.astype(F) * .85))
    c *= (.85 + .30 * tag + .06 * wrinkle)[..., None]
    return c.astype(F), h, (.36 + seam * .3 + .06 * wrinkle).astype(F), None, size


def Basalt():
    size = 280
    bend = (flow("z1", 2.2, 3) * 9, flow("z2", 2.2, 3) * 9)
    n1, n2, tag = cells("z3", 7, .75, bend=bend)
    crack = 1 - step(.0, .045, n2 - n1)
    crack *= step(-.6, .5, flow("z4", 2, 2))
    hole = pocks("z5", 60, .42, .3) * step(-.3, 1.1, flow("z6", 2, 3))
    fine, grit = flow("z7", 1.7, 8), flow("z8", .5, 60)
    h = tag * .35 + flow("z9", 2.4, 2) * .16 + fine * .05 - crack * .55 - hole * .16 + grit * .012
    warm = even(flow("z10", 2.3, 1.5))
    c = paint(rgb(.088, .100, .106), (rgb(.125, .118, .108), warm * .6), (rgb(.060, .085, .082), step(.55, .9, even(flow("z11", 2.2, 2))) * .7),
              (rgb(.022, .026, .028), np.maximum(crack, hole) * .85))
    c *= (.82 + .30 * tag + .08 * fine + .07 * grit)[..., None]
    return c, h, .60 + .08 * fine + hole * .15 - .10 * warm, None, size


def Cinder():
    size = 200
    bend = (flow("d1", 2, 4) * 9, flow("d2", 2, 4) * 9)
    n1, n2, tag = cells("d3", 9, .95, bend=bend)
    gap = 1 - step(.0, .13, n2 - n1)
    hot = gap * step(-.2, 1.0, flow("d4", 2.2, 1.8))
    m1, m2, _ = cells("d5", 30, .95, bend=bend)
    small = 1 - step(0, .10, m2 - m1)
    ash = step(.5, .9, even(flow("d6", 2, 3)))
    grit = flow("d7", .7, 40)
    h = tag * .5 - gap * .85 - small * .16 + grit * .03
    c = paint(rgb(.062, .054, .050), (rgb(.19, .175, .165), ash * .5), (rgb(.9, .28, .05), hot * .9), (rgb(.02, .016, .015), small * .5))
    c *= (.8 + .3 * tag + .1 * grit)[..., None]
    return c, h, .86 + grit * .03, np.clip(blur(hot, 2.0) * 1.15 + hot * .3, 0, 1), size


def Coral():
    size = 210
    bend = (flow("q1", 2.3, 2) * 16, flow("q2", 2.3, 2) * 16)
    n1, n2, tag = cells("q3", 34, .85, bend=bend)
    cup = step(.10, .34, n1)                                  # polyp cups with raised rims
    rim = np.exp(-((n1 - .36) / .10) ** 2)
    v, u = np.mgrid[0:N, 0:N].astype(F) / N
    brain = np.sin(flow("q4", 2.2, 4, 26) * 5.0)              # winding ridges elsewhere
    where = step(-.2, .5, flow("q5", 2.4, 1.6))
    h = mix(rim * .26 + cup * .10, brain * .17, where) + flow("q6", 2.4, 2) * .16
    hole = (1 - cup) * (1 - where)
    pink = even(flow("q7", 2.3, 1.3))
    c = paint(rgb(.66, .57, .51), (rgb(.62, .42, .43), step(.5, .95, pink) * .75), (rgb(.72, .68, .60), step(.5, .05, pink) * .6),
              (rgb(.27, .185, .19), np.maximum(hole, where * step(-.45, -1, brain)) * .26))
    c *= (.94 + .10 * tag + .05 * flow("q8", 1, 30))[..., None]
    return c.astype(F), h.astype(F), .68 + hole * .12 - rim * .05, None, size


def Crystal():
    size = 130
    n1, n2, tag = cells("x1", 6, .95)
    line = 1 - step(0, .035, n2 - n1)
    inner = flow("x2", 2.4, 2, None, (1, 3))
    streak = step(.6, 1.8, flow("x3", 1.6, 6, None, (1, 9)))
    c = paint(rgb(.34, .30, .80), (rgb(.62, .46, .98), even(inner) * .7), (rgb(.38, .75, .98), step(.6, 1.0, tag) * .55), (rgb(.95, .90, 1.0), np.maximum(line, streak * .6) * .6))
    c *= (.75 + .5 * tag)[..., None]
    return c, tag * .25 + inner * .03, .08 + streak * .12 + line * .1, np.clip(.25 + .45 * tag + line * .5 + streak * .3, 0, 1), size


def Starstone():
    size = 300
    bend = (flow("y1", 2.4, 2) * 40, flow("y2", 2.4, 2) * 40)
    cloud = push(flow("y3", 2.6, 1.5), *bend)
    band = np.exp(-(cloud * 1.6) ** 2) * step(-.4, 1.2, flow("y4", 2.3, 1.5))
    near, _, tag = cells("y5", 13, 1.0)
    star = np.exp(-(near / (.010 + .024 * tag ** 3)) ** 2) * (tag > .50)
    near2, _, tag2 = cells("y6", 46, 1.0)
    dust = np.exp(-(near2 / .07) ** 2) * (tag2 > .72) * (.10 + .90 * band) * .45
    crack = 1 - step(0, .016, np.abs(flow("y7", 2.6, 1.6)))
    crack *= step(.3, 1.0, flow("y8", 2, 2))
    fine = flow("y9", 1.6, 10)
    h = fine * .025 + flow("y10", 2.6, 2) * .10 - crack * .10
    light = np.clip(star + dust, 0, 1)
    c = paint(rgb(.036, .040, .070), (rgb(.066, .078, .150), band * .70), (rgb(.070, .046, .100), step(.4, 1.6, cloud) * .5),
              (rgb(.30, .24, .13), crack * .7), (rgb(.65, .75, 1.0), light * .9))
    c *= (1 + fine * .05)[..., None]
    return c, h, .27 + .07 * even(cloud) + crack * .1, np.clip(light + band * .045, 0, 1), size


def Water():
    size = 420
    a = flow("v1", 3.4, 3, 40)
    b = 1 - np.abs(flow("v2", 3.0, 4, 30))
    foam = 1 - step(0, .06, np.abs(flow("v3", 2.8, 4, 26)))
    c = paint(rgb(.035, .14, .15), (rgb(.06, .20, .19), even(a) * .6))
    return c, a * 1.1 + b * .5, np.full((N, N), .06, F), foam, size


def Paper():
    size = 120                                               # lines of writing run along U, so along the short side of a sheet
    v, u = np.mgrid[0:N, 0:N].astype(F) / N
    fibre, fine = flow("pa1", 1.0, 24, None, (3, 1)), flow("pa2", .6, 70)
    fold = 1 - step(0, .030, np.abs(flow("pa3", 2.7, 1.6)))
    fox = pocks("pa4", 24, .42, .45) * step(-.3, 1.0, flow("pa5", 2.1, 2))
    tide = flow("pa6", 2.4, 1.4)                             # dried water marks with a dark rim
    stain, rim = step(.35, .55, tide), np.exp(-((tide - .42) / .055) ** 2)
    rows = 26
    line = np.floor(v * rows).astype(int) % rows
    r = rng("writing")
    at, wide = r.uniform(.05, .20, rows)[line], r.uniform(.45, .78, rows)[line]
    keep = (r.random(rows)[line] > .18) & (((line // 7) % 4) != 3)
    across = (v * rows) % 1.0
    word = flow("pa7", .9, 34, None, (1, 1.4))
    hand = step(.0, .55, word) * step(.26, .06, np.abs(across - .5 + .10 * flow("pa8", 1.2, 40)))
    ink = hand * keep * step(at, at + .01, u) * step(at + wide, at + wide - .01, u) * step(.9, .2, stain + fox)
    c = paint(rgb(.66, .575, .42), (rgb(.52, .405, .25), stain * .55), (rgb(.36, .235, .12), np.maximum(rim * .55, fox * .7)),
              (rgb(.42, .33, .22), fold * .5), (rgb(.070, .062, .085), ink * .66))
    c *= (1 + fibre * .035 + fine * .02)[..., None]
    h = flow("pa9", 2.7, 1.6) * .12 + fibre * .010 - fold * .05 + stain * .01
    return c.astype(F), h.astype(F), .82 + fibre * .02 - stain * .08 - ink * .12, None, size


def Ink():
    size = 210
    bend = (flow("in1", 2.6, 1.5) * 90, flow("in2", 2.6, 1.5) * 90)
    swirl = push(flow("in3", 2.6, 1.6), *bend)
    skin = push(flow("in4", 2.8, 3), *bend)
    vein = 1 - step(0, .06, np.abs(push(flow("in5", 2.7, 2), *bend)))
    c = paint(rgb(.010, .011, .022), (rgb(.030, .022, .070), even(swirl) * .8), (rgb(.012, .050, .070), step(.6, .98, even(skin)) * .7),
              (rgb(.16, .13, .30), vein * step(-.2, 1, swirl) * .30))
    calm = push(flow("in6", 3.4, 3, 26), bend[0] * .4, bend[1] * .4)      # a thick liquid has no fine edges
    return c, calm * 1.3, .07 + .05 * even(skin) + vein * .05, np.clip(vein * step(.0, 1.2, swirl), 0, 1), size


def Ice():
    size = 230
    bend = (flow("ic1", 2.0, 4) * 7, flow("ic2", 2.0, 4) * 7)
    n1, n2, tag = cells("ic3", 5, .95, bend=bend)
    m1, m2, _ = cells("ic4", 13, .95, bend=bend)
    crack = (1 - step(0, .030, n2 - n1)) * step(-.9, .1, flow("ic5", 2, 2))
    hair = (1 - step(0, .040, m2 - m1)) * step(-.1, .9, flow("ic6", 2, 2)) * .6
    haze = np.exp(-(n2 - n1) * 9) * .55                       # white clouds beside the big cracks
    bubble = pocks("ic7", 46, .30, .55) * step(.0, 1.1, flow("ic8", 2.2, 2))
    frost = step(.55, .93, even(flow("ic9", 2.1, 1.6) + .35 * flow("ic10", 1.1, 20)))
    needle = np.abs(flow("ic11", .9, 40))
    deep = even(flow("ic12", 2.5, 1.5))
    white = np.clip(np.maximum(np.maximum(crack, hair), haze) + bubble * .5, 0, 1)
    c = paint(rgb(.135, .285, .365), (rgb(.060, .160, .245), deep * .7), (rgb(.62, .76, .82), white * .75), (rgb(.72, .80, .84), frost * .82))
    c *= (.88 + .22 * tag + frost * needle * .10)[..., None]
    h = tag * .10 + flow("ic13", 2.7, 1.5) * .16 - crack * .22 + frost * (.10 + needle * .03)
    return c, h, .10 + white * .10 + frost * .48, np.clip(.25 + white * .7 + frost * .2, 0, 1), size


def Moss():
    size = 105
    n1, n2, tag = cells("mo1", 9, .95, bend=(flow("mo2", 1.8, 5) * 9, flow("mo3", 1.8, 5) * 9))
    m1, m2, small = cells("mo4", 44, 1.0)
    cushion = np.sqrt(np.clip(1 - (n1 * 1.35) ** 2, 0, 1))
    leaf = step(.55, .05, m1)
    fluff = flow("mo5", .6, 60)
    dry = step(.55, .95, even(flow("mo6", 2.2, 2)))
    h = cushion * .62 + leaf * .13 + fluff * .02
    c = paint(rgb(.050, .105, .026), (rgb(.115, .190, .040), cushion * .55 + leaf * .25), (rgb(.190, .170, .055), dry * .65),
              (rgb(.020, .034, .014), step(.35, .0, cushion) * .8))
    c *= (.72 + .30 * leaf + .24 * tag + .12 * small + .05 * fluff)[..., None]
    return c, h, .93 - leaf * .05, None, size


SURFACES = (Slate, Silt, Brass, Amber, Teal, Cloth, Shell, Glass, Skin, Leather, Steel, Linen, Fur, Wood, Bone, Rust, Kelp,
            Basalt, Cinder, Coral, Crystal, Starstone, Water, Paper, Ink, Ice, Moss)
MASKS = {"metal": ("Brass", "Steel", "Rust"), "glow": ("Amber", "Teal", "Glass", "Cinder", "Crystal", "Starstone", "Water", "Ink", "Ice")}
SLOPE = 1.0


# ---------------------------------------------------------------- Files

def write_png(path, pixels):
    """8 bit PNG, 3 or 4 channels."""
    data = np.clip(pixels * 255 + .5, 0, 255).astype(np.uint8)
    height, width, channels = data.shape
    # Paeth is slow in plain numpy; "up" packs smooth pictures well enough.
    rows = np.empty((height, width * channels + 1), np.uint8)
    rows[:, 0] = 2
    flat = data.reshape(height, -1)
    rows[0, 1:] = flat[0]
    rows[1:, 1:] = flat[1:] - flat[:-1]

    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    with open(path + ".part", "wb") as handle:
        handle.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, {3: 2, 4: 6}[channels], 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(rows.tobytes(), 3)) + chunk(b"IEND", b""))
    os.replace(path + ".part", path)


def display(x):
    x = np.clip(x, 0, 1)
    return np.where(x <= .0031308, x * 12.92, 1.055 * x ** (1 / 2.4) - .055)


def slope(h, size):
    """Surface slope as a normal map: x along +U, y along +V (down the picture)."""
    k = SLOPE * N / size / 2                                  # pixels per cm, two pixels apart
    du = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * k
    dv = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * k
    nz = 1 / np.sqrt(1 + du * du + dv * dv)
    return np.stack([-du * nz, -dv * nz, nz], -1)


def hollows(h, size):
    """How deep each point lies under its surroundings, near and far: 1 is open."""
    px = N / size
    deep = np.zeros_like(h)
    for cm, gain in ((.6, 1.6), (2.4, .9), (8, .5)):
        deep += np.clip(blur(h, max(1, cm * px)) - h, 0, None) * gain / (cm ** .5)
    return np.clip(1 - deep * 2.2, .15, 1)


def finish(name, made, tint):
    c, h, rough, mask, size = made
    h = h.astype(F)
    c = np.maximum(c, 0)
    share = c / np.maximum(c.reshape(-1, 3).mean(0), 1e-4)     # 1 on average in each channel
    span = max(1e-3, float(np.percentile(h, 99.5) - np.percentile(h, .5)))
    high = np.clip((h - np.percentile(h, .5)) / span, 0, 1)
    rough = np.asarray(rough, F)
    packed = np.stack([np.clip(.5 + rough - rough.mean(), 0, 1), hollows(h, size), high, np.ones_like(h) if mask is None else mask], -1)
    return display(share / 4), slope(h, size) * .5 + .5, packed, dict(size=size, rough=round(float(rough.mean()), 3), relief=round(span, 3))


def macro():
    return np.stack([even(flow("m1", 2.0, 2)), even(flow("m2", 2.4, 3) + .25 * flow("m3", 1.6, 16)),
                     even(flow("m4", 1.7, 3)), even(flow("m5", 2.4, 2))], -1)


# ---------------------------------------------------------------- Laid over every surface by the master material

def soil():
    """Moss, crust, ash and frost all borrow this: cushions of small tufts with dark gaps between them. 96 cm a tile in the game."""
    size = 96
    bend = (flow("so1", 2.7, 5) * 13, flow("so2", 2.7, 5) * 13)
    n1, n2, tag = cells("so3", 10, .95, bend=bend)
    m1, m2, small = cells("so4", 34, 1.0, bend=bend)
    cushion = np.sqrt(np.clip(1 - (n1 * 1.25) ** 2, 0, 1)) * (.55 + .45 * tag)
    tuft = np.sqrt(np.clip(1 - (m1 * 1.3) ** 2, 0, 1)) * (.5 + .5 * small)
    broad = even(flow("so5", 2.6, 2))
    h = blur((broad * 1.3 + cushion * 2.6 + tuft * 1.0 + flow("so6", .9, 40) * .05).astype(F), 1.6 * max(1, N / BASE))
    high = (h - np.percentile(h, 1)) / (np.percentile(h, 99) - np.percentile(h, 1))
    dry = even(flow("so7", 2.0, 3) + (tag - .5) * 1.6)
    return np.concatenate([slope(h, size)[..., :2] * .5 + .5, np.stack([even((high - .5) * 3.4), dry], -1)], -1)


def grain():
    """Dents and swells without a direction. In the game 370 cm a tile for the lie of the ground, 23 cm for grain seen close,
    and moving, 90 cm, for ripples."""
    size = 60
    swell, rough = flow("gr1", 3.6, 3), flow("gr2", 2.6, 10)
    facet = cells("gr3", 7, .95, bend=(flow("gr4", 2.8, 3) * 16, flow("gr5", 2.8, 3) * 16))[2]
    h = blur((swell * 1.3 + rough * .20 + blur(facet, 7 * max(1, N / BASE)) * 1.3).astype(F), 1.5 * max(1, N / BASE))
    return np.concatenate([slope(h, size)[..., :2] * .5 + .5, np.stack([even((h - h.mean()) / h.std()), even(swell)], -1)], -1)


# ---------------------------------------------------------------- Marks on the ground

def marks():
    """An atlas of 4 x 4 marks. The floor material throws them about by itself, so they cost no draw calls.
    Rows: cracks, stains, symbols, traces. R stain (darker), G cut (a deep line), B paint or growth, A shine.
    Every mark ends well before the edge of its square."""
    m = N // 4
    softness = max(1, N / BASE)  # stain width stays fixed in the world
    v, u = np.mgrid[0:m, 0:m].astype(F)
    x, y = (u + .5) / m * 2 - 1, (v + .5) / m * 2 - 1
    far = np.sqrt(x * x + y * y)
    turn = np.arctan2(y, x)
    noises = {}

    def fuzz(key, beta=2.0, low=2.0):                         # a window of a big noise, so its waves are 4 times as wide here
        if (key, beta, low) not in noises:
            noises[(key, beta, low)] = flow(("mark", key), beta, low * 4)
        return noises[(key, beta, low)][:m, :m]

    def dist(points, close=False):
        """Distance to a line through the points, in units of half a square."""
        best = np.full((m, m), 9.0, F)
        pts = list(points) + ([points[0]] if close else [])
        for (ax, ay), (bx, by) in zip(pts, pts[1:]):
            dx, dy = bx - ax, by - ay
            t = np.clip(((x - ax) * dx + (y - ay) * dy) / max(dx * dx + dy * dy, 1e-9), 0, 1)
            best = np.minimum(best, np.hypot(x - ax - t * dx, y - ay - t * dy))
        return best

    def stroke(points, width, close=False):
        w = max(width, 1.1 / m)
        return step(w * 1.5, w * .5, dist(points, close))

    def ring(r, width):
        return step(max(width, 1.1 / m) * 1.5, width * .5, np.abs(far - r))

    def walk(r, x0, y0, a, length, bend=.55, piece=.07):
        pts = [(x0, y0)]
        while length > 0 and math.hypot(*pts[-1]) < .84:
            a += r.normal() * bend
            pts.append((pts[-1][0] + math.cos(a) * piece, pts[-1][1] + math.sin(a) * piece))
            length -= piece
        return pts, a

    def cracks(seed, starts, length, twigs, bend=.38):
        r = rng("crack", seed)
        out = np.zeros((m, m), F)
        for x0, y0, a in starts:
            pts, _ = walk(r, x0, y0, a, length * r.uniform(.7, 1.1), bend)
            for i, p in enumerate(zip(pts, pts[1:])):         # thinner towards the end
                out = np.maximum(out, stroke(p, lerp1(.022, .006, i / max(1, len(pts) - 1))))
            for _ in range(twigs):
                at = pts[int(r.integers(1, max(2, len(pts) - 1)))]
                more, _ = walk(r, *at, a + r.choice([-1, 1]) * r.uniform(.6, 1.2), length * r.uniform(.15, .45), .45)
                out = np.maximum(out, stroke(more, .007) * .85)
        return out
    lerp1 = lambda a, b, t: a + (b - a) * t
    blank = np.zeros((m, m), F)
    fade = step(.94, .70, far)
    chipped = step(-1.1, -.1, fuzz("chip", 1.5, 6))           # paint that has worn off in flakes
    tiles = []

    # Cracks: a blow, a long split, a web, two hairlines.
    blow = cracks(1, [(.05 * math.cos(a), .05 * math.sin(a), a) for a in np.linspace(0, TAU, 8)[:-1] + .3], .78, 1)
    blow = np.maximum(blow, step(.10, .04, far + .02 * fuzz("a")) * .9)
    split = cracks(2, [(-.80, -.12, .10)], 2.3, 7, .24)
    web = cracks(3, [(0, 0, a) for a in (.4, 2.2, 4.4)], .8, 3)
    web = np.maximum(web, stroke([(.34 * math.cos(a) * (1 + .16 * math.sin(3 * a)), .34 * math.sin(a) * (1 + .2 * math.cos(2 * a))) for a in np.linspace(.4, 4.4, 14)], .007))
    pair = np.maximum(cracks(4, [(-.7, .35, -.15)], 1.5, 2), cracks(5, [(-.5, -.35, .2)], 1.2, 1)) * .85
    for c in (blow, split, web, pair):
        tiles.append((blur(c, 5 * softness) * .9 * fade, c * fade, blank, blank))

    # Stains: a dried pool with its rim, a splash, something dragged away, soot.
    edge = .60 + .10 * fuzz("b", 2.4, 1.2)
    pool = step(edge, edge - .05, far)
    tiles.append((np.clip(pool * (.36 + .10 * fuzz("c")) + np.exp(-((far - edge + .03) / .028) ** 2) * .55, 0, 1) * fade, blank, blank, pool * step(.45, .1, far) * .4))
    r = rng("splash")
    splash = step(.02, -.05, far - .33 - .10 * np.abs(np.sin(turn * 4.5 + 1.2 * fuzz("d", 2.4, 1))) - .03 * fuzz("e"))
    for _ in range(26):
        a, q, s = r.uniform(0, TAU), r.uniform(.42, .82), r.uniform(.012, .055)
        splash = np.maximum(splash, step(s * 1.2, s * .7, np.hypot((x - q * math.cos(a)), (y - q * math.sin(a)))))
    tiles.append((splash * .92 * fade, blank, blank, splash * fade))
    drag = np.exp(-(y / .26) ** 4) * step(.86, .5, np.abs(x)) * step(-.5, .9, flow(("mark", "drag"), 1.4, 8, None, (1, 9)).T[:m, :m] + (0.3 - x))
    tiles.append((drag * .62, blank, blank, drag * .25))
    soot = step(.85, .10, far + .12 * fuzz("f", 1.8, 2)) ** 1.5
    tiles.append((soot * .85 * fade, blank, blank, blank))

    # Symbols: a wind rose, a constellation, the tide sign, the drowned bell. All drawn for this game.
    rose = np.maximum(ring(.80, .012), ring(.70, .007))
    for i in range(32):
        a = TAU * i / 32
        rose = np.maximum(rose, stroke([(.70 * math.cos(a), .70 * math.sin(a)), ((.80 if i % 4 else .86) * math.cos(a), (.80 if i % 4 else .86) * math.sin(a))], .007))
    for i in range(8):
        a, long = TAU * i / 8, .62 if i % 2 == 0 else .38
        way = (x * math.cos(a) + y * math.sin(a), -x * math.sin(a) + y * math.cos(a))
        blade = (way[0] > .06) & (np.abs(way[1]) < .085 * (1 - way[0] / long)) & (way[0] < long)
        rose = np.maximum(rose, (blade & (way[1] > .006)) * 1.0 + (blade & (np.abs(np.abs(way[1]) - .085 * (1 - way[0] / long)) < .012)) * 1.0)
    stars = [(-.62, .30), (-.28, .08), (.02, .28), (.20, -.16), (.58, -.34), (.46, .30), (-.10, -.52)]
    sky = ring(.84, .008)
    for a, b in ((0, 1), (1, 2), (2, 3), (3, 4), (2, 5), (3, 6)):
        sky = np.maximum(sky, stroke([stars[a], stars[b]], .007) * .85)
    for i, (sx, sy) in enumerate(stars):
        d, w = np.hypot(x - sx, y - sy), np.arctan2(y - sy, x - sx)
        sky = np.maximum(sky, step(.02, -.01, d - (.075 if i % 3 == 0 else .05) * (.45 + .55 * np.abs(np.cos(w * 2)) ** 3)))
    tide = np.maximum(ring(.82, .016), blank)
    for i, q in enumerate((-.34, -.08, .18)):
        tide = np.maximum(tide, stroke([(t, q + .09 * math.sin(t * 9 + i * .9)) for t in np.linspace(-.62 + .06 * i, .62 - .06 * i, 34)], .018))
    tide = np.maximum(tide, np.maximum(stroke([(0, .34), (0, .70)], .016), stroke([(-.13, .56), (0, .72), (.13, .56)], .016)))
    bell = [(-.44, .34), (-.36, .22), (-.31, -.10), (-.20, -.34), (0, -.42), (.20, -.34), (.31, -.10), (.36, .22), (.44, .34)]
    toll = np.maximum(np.maximum(stroke(bell, .020, True), step(.085, .06, np.hypot(x, y - .46))), stroke([(0, -.42), (0, -.62)], .018))
    for q in (.60, .74, .88):
        toll = np.maximum(toll, step(.012, .006, np.abs(far - q)) * (np.abs(np.abs(turn) - (math.pi / 2 - 1.57)) < .55))
        toll = np.maximum(toll, step(.012, .006, np.abs(far - q)) * (np.abs(np.abs(turn) - math.pi) < .55))
    for c in (rose, sky, tide, toll):
        tiles.append((blank, c.astype(F) * chipped * .20, np.clip(c, 0, 1).astype(F) * chipped, blank))

    # Traces: growth in a patch, tally strokes, wet boot prints, a fan of needles.
    grown = step(.10, -.22, far - .58 + .30 * fuzz("g", 1.9, 2))
    tiles.append((grown * .4 * fade, blank, grown * fade, blank))
    tally = blank
    r = rng("tally")
    for g in range(3):
        for i in range(4):
            q = -.66 + g * .46 + i * .075
            tally = np.maximum(tally, stroke([(q + r.normal() * .01, -.20 + r.normal() * .02), (q + .02 + r.normal() * .01, .20 + r.normal() * .02)], .009))
        tally = np.maximum(tally, stroke([(-.70 + g * .46, .13), (-.38 + g * .46, -.13)], .009))
    tiles.append((blur(tally, 3 * softness) * .4, tally * .8, blank, blank))
    boots = blank
    for i in range(4):
        cx, cy, lean = -.60 + .40 * i, (.13 if i % 2 else -.13), .10 * (1 if i % 2 else -1)
        px, py = (x - cx) - lean * (y - cy), (y - cy) + lean * (x - cx)
        sole = step(1.0, .82, np.sqrt(((px - .05) / .125) ** 2 + (py / .055) ** 2))
        heel = step(1.0, .82, np.sqrt(((px + .125) / .055) ** 2 + (py / .045) ** 2))
        boots = np.maximum(boots, np.maximum(sole, heel) * (1 - .17 * i))
    boots = boots * step(-1.6, .2, fuzz("h", 1.4, 6))
    tiles.append((boots * .55, blank, blank, boots * .9))
    needles = blank
    r = rng("needles")
    for i in range(23):
        a, q = TAU * i / 23 + r.normal() * .10, r.uniform(.45, .84)
        tip = (q * math.cos(a), q * math.sin(a))
        needles = np.maximum(needles, stroke([(0, 0), tip], .007))
        for t in (.35, .55, .75):
            for s in (-1, 1):
                w = .20 * q * (1 - t * .8)
                needles = np.maximum(needles, stroke([(tip[0] * t, tip[1] * t), (tip[0] * t + w * math.cos(a + s * .9), tip[1] * t + w * math.sin(a + s * .9))], .006) * .8)
    needles = np.clip(needles + blur(needles, 4 * softness) * .8, 0, 1)
    tiles.append((blank, blank, needles * fade, needles * .3 * fade))

    rows = [np.concatenate([np.stack(np.broadcast_arrays(*t), -1) for t in tiles[i:i + 4]], 1) for i in range(0, 16, 4)]
    return np.clip(np.concatenate(rows, 0), 0, 1).astype(F)


# ---------------------------------------------------------------- A quick look at them

def swatch(c, n, r, info, tint, metal, glow):
    """The tile lit from the upper left, for judging by eye. A little more than one tile, at half size."""
    lin = lambda x: np.where(x <= .04045, x / 12.92, ((x + .055) / 1.055) ** 2.4)
    base = lin(c) * 4 * np.array(tint)
    nn = n * 2 - 1
    light = np.array([-.55, -.60, .58])
    lit = np.clip((nn * light).sum(-1), 0, 1)[..., None]
    half = light + np.array([0, 0, 1])
    half = half / np.linalg.norm(half)
    ro = np.clip(info["rough"] + r[..., 0] - .5, .04, 1)
    shine = np.clip((nn * half).sum(-1), 0, 1) ** (2 / ro ** 4 * .25 + 1) * (.12 / ro)
    m = (r[..., 3] * metal)[..., None]
    out = base * (lit * 2.3 + .55) * (1 - m * .35) * r[..., 1:2] ** .7 + shine[..., None] * mix(np.array([.35, .38, .42]), base * 5, m)
    out = out + base * glow * r[..., 3:4]
    small = np.tile(out.reshape(N // 2, 2, N // 2, 2, 3).mean((1, 3)), (2, 2, 1))[: N * 5 // 8, : N * 5 // 8] * .62
    return display(small / (1 + small * .35))


def main():
    global N, OUT
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ([] if "bpy" in sys.modules else sys.argv[1:])
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--size", type=int, default=1024)
    ap.add_argument("--sheet", default="", help="also write a picture of all swatches")
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--out", default="", help="another folder to write to, for trials")
    args = ap.parse_args(argv)
    N = args.size
    if N not in (512, BASE, 2 * BASE):
        ap.error("--size is 1024 or 2048 (512 for a quick look)")
    OUT = args.out or (OUT + "2K" if N > BASE else OUT)
    sys.path.insert(0, HERE)
    from kit_mats import MATS
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, "sizes.json")
    facts = json.load(open(path, encoding="utf-8")) if os.path.exists(path) else {}
    only = {s for s in args.only.split(",") if s}
    tiles = []
    for make in SURFACES:
        name = make.__name__
        if only and name not in only:
            continue
        files = [os.path.join(OUT, f"T_{name}_{k}.png") for k in "CNR"]
        mark = zlib.crc32(repr((VERSION, N, inspect.getsource(make))).encode())
        ready = facts.get(name, {}).get("mark") == mark and all(os.path.exists(f) for f in files)
        if ready and not args.force and not args.sheet:
            continue
        tint, rough, metal, glow = MATS[name]
        c, n, r, info = finish(name, make(), tint)
        for file, pixels in zip(files, (c, n, r)):
            write_png(file, pixels)
        info["mark"] = mark
        facts[name] = info
        if args.sheet:
            tiles.append(swatch(c, n, r, info, tint, metal, glow))
        print(f"TEXTURE {name:<10} {info}", flush=True)
        with open(path, "w", encoding="utf-8") as handle:       # after each, so that a long run can be stopped and taken up again
            json.dump(facts, handle, indent=1, sort_keys=True)
    if N > BASE:                                                 # atlas_surfaces_hd.py writes the shared game-wide 2K maps
        print("TEXTURES done")
        return
    for make in (soil, grain):
        name = "Gloam" + make.__name__.capitalize()
        file = os.path.join(OUT, "T_" + name + ".png")
        mark = zlib.crc32(repr((VERSION, N, inspect.getsource(make))).encode())
        if (only and name not in only) or (os.path.exists(file) and facts.get(name, {}).get("mark") == mark and not args.force):
            continue
        write_png(file, make())
        facts[name] = dict(mark=mark, size=0)
        print("TEXTURE", name, flush=True)
    if not only and (args.force or not os.path.exists(os.path.join(OUT, "T_GloamMacro.png"))):
        write_png(os.path.join(OUT, "T_GloamMacro.png"), macro())
    mark = zlib.crc32(repr((VERSION, N, inspect.getsource(marks))).encode())
    file = os.path.join(OUT, "T_GloamMarks.png")
    if (not only or "Marks" in only) and (args.force or not os.path.exists(file) or facts.get("Marks", {}).get("mark") != mark):
        write_png(file, marks())
        facts["Marks"] = dict(mark=mark, size=0)
        print("TEXTURE Marks", flush=True)
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(facts, handle, indent=1, sort_keys=True)
    if tiles:
        columns = min(4, len(tiles))
        while len(tiles) % columns:
            tiles.append(np.zeros_like(tiles[0]))
        rows = [np.concatenate(tiles[i:i + columns], 1) for i in range(0, len(tiles), columns)]
        sheet = np.concatenate(rows, 0)
        cut = max(1, round(sheet.shape[1] / 2600))
        write_png(args.sheet, sheet[::cut, ::cut])
    print("TEXTURES done")


if __name__ == "__main__":
    main()
