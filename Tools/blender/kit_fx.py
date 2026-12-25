"""Effect shapes. Clean and geometric: rings, lines and spheres, on the Glow and Veil materials.

Vertex colour is brightness. rim=1 asks M_GloamGlow to brighten the silhouette and thin out the middle.
"""
import math
import random

from kit_common import RX, RY, RZ, T, lerp, polar


def SM_FxShell(k):
    # Forty by twenty keeps the outline round when the shell grows to several metres.
    k.ball(100, seg=40, rows=20, rim=1.0, jit=0, ang=180)


def SM_FxRing(k):
    """Flat ring, inner diameter 84. Brightest near the outer edge, fading inward."""
    k.lathe([(42, -1), (46.5, -2), (50, -1), (50, 1), (46.5, 2), (42, 1)], 72, closed=True, jit=0, ang=180,
            sh=lambda p: lerp(0.10, 1.0, max(0, (math.hypot(p.x, p.y) - 42) / 8) ** 1.4))


def SM_FxDisc(k):
    """Filled circle with a clear edge, for pools and warnings."""
    prof = [(0, 1), (22, 1), (38, 1), (45, 1), (46.5, 1), (50, 1), (50, -1), (46.5, -1), (45, -1), (38, -1), (22, -1), (0, -1)]
    k.lathe(prof, 64, jit=0, ang=20,
            sh=lambda p: 1.0 if math.hypot(p.x, p.y) > 46 else lerp(0.28, 0.50, math.hypot(p.x, p.y) / 45))


def patch(k, seed, lobes):
    """Something that lies on the floor: a thin skin with a ragged outline. Its rim goes under the floor, which draws the last of the outline.
    Highest 2 above and lowest 5 below the pivot; the middle is flat, so that a hero's feet do not sink in."""
    rng = random.Random(seed)
    waves = [(n, rng.uniform(0, math.tau), a) for n, a in ((lobes, 0.10), (lobes + 2, 0.065), (lobes * 2 + 1, 0.045), (11 + seed, 0.03), (19 + seed, 0.022), (31, 0.014))]
    seg, rings = 96, (0.0, 0.35, 0.62, 0.80, 0.89, 0.95, 1.0)
    verts = [(0, 0, 2.0)]
    for t in rings[1:]:
        for i in range(seg):
            a = math.tau * i / seg
            out = 0.86 + sum(w * math.sin(n * a + p) for n, p, w in waves)
            r = 50 * t * lerp(1.0, min(1.0, out), t)
            verts.append((r * math.cos(a), r * math.sin(a), 2.0 if t < 0.85 else lerp(2.0, -5.0, ((t - 0.85) / 0.15) ** 1.6)))
    faces = [(0, 1 + i, 1 + (i + 1) % seg) for i in range(seg)]
    for ring in range(len(rings) - 2):
        a, b = 1 + ring * seg, 1 + (ring + 1) * seg
        faces += [(a + i, b + i, b + (i + 1) % seg, a + (i + 1) % seg) for i in range(seg)]
    k.put(verts, faces, sh=0.5, jit=0, ang=180, wear=0.0, open_=True)


def SM_FxPatchA(k):
    patch(k, 1, 3)


def SM_FxPatchB(k):
    patch(k, 2, 4)


def SM_FxPatchC(k):
    patch(k, 5, 5)


def SM_FxBeam(k):
    """Runs along X so that code can stretch it: a hot core inside a faint sleeve, with no end caps to pop."""
    m = T(-50, 0, 0) @ RY(90)
    k.tube(17, 100, M=m, seg=16, jit=0, sh=1.0, ang=180)
    for r, s in ((30, 0.30), (50, 0.10)):
        n = 20
        verts = [(x, r * math.cos(math.tau * i / n), r * math.sin(math.tau * i / n)) for x in (-50, 50) for i in range(n)]
        k.put(verts, [(i, (i + 1) % n, n + (i + 1) % n, n + i) for i in range(n)], sh=s, jit=0, ang=180)


def SM_FxShard(k):
    k.put([(10, 0, 0), (-10, 0, 0), (-2, 3, 0), (-2, 0, 3), (-2, -3, 0), (-2, 0, -3)],
          [(0, 2, 3), (0, 3, 4), (0, 4, 5), (0, 5, 2), (1, 3, 2), (1, 4, 3), (1, 5, 4), (1, 2, 5)],
          ang=10, jit=0, sh=lambda p: 1.0 if p.x > -5 else 0.35)


def SM_FxDart(k):
    """Lamp Dart: a bright bead drawn out into a tail, with three swept vanes. Points along +X."""
    prof = [(0, 23), (2.6, 20.5), (4.6, 16), (5.0, 11), (3.6, 3), (1.8, -8), (0, -22)]
    k.lathe([(r, z) for r, z in reversed(prof)], 14, M=RY(90), jit=0, ang=180,
            sh=lambda p: lerp(0.15, 1.0, min(1, (p.x + 22) / 30)))
    for i in range(4):
        k.plate([(12, 3.5), (2, 9), (-14, 9), (-4, 3)], 0.8, M=RX(90 * i), jit=0,
                sh=lambda p: lerp(0.05, 0.55, min(1, (p.x + 14) / 24)))


def SM_FxLodestar(k):
    """A falling brass weight: split plates round a molten heart, with a heavy ring."""
    k.ball(84, seg=20, rows=12, mat="Amber", sh=0.95)
    for i in range(3):                                        # three belts of curved plates with gaps between
        lo, hi = ((-66, -26), (-20, 20), (26, 66))[i]
        n = (5, 7, 5)[i]
        for j in range(n):
            a0, a1 = 360 / n * j + 4 + 17 * i, 360 / n * (j + 1) - 4 + 17 * i

            def plate(u, v, a0=a0, a1=a1, lo=lo, hi=hi):
                b = math.radians(lerp(lo, hi, v))
                p = polar(48 * math.cos(b), lerp(a0, a1, u))
                return (p[0], p[1], 48 * math.sin(b))
            k.sheet(plate, 4, 3, t=5, ang=50, sh=k.rng.uniform(0.75, 1.0))
    k.ring(60, 7, 11, M=RX(24), seg=36, c=1.8)
    k.ticks(60, 24, (2, 2, 6), 0, M=RX(24), sh=0.5)
    for s in (-1, 1):
        k.lathe([(17, 0), (13, 6), (5, 10), (0, 11)], 12, M=RX(90 - 90 * s) @ T(0, 0, 49), sh=0.95)
    for i in range(6):
        k.lathe([(6, 0), (0, 12)], 6, M=RZ(60 * i + 30) @ RY(90 - (24 if i % 2 else -24)) @ T(0, 0, 47), ang=20)


def SM_FxOrreryBall(k):
    """A small brass world: seamed halves, a graduated belt, amber craters."""
    k.ball(40, seg=20, rows=12)
    k.ring(22, 4, 4.5, seg=28, c=0.8, sh=0.95)
    k.ticks(22, 20, (1, 1.2, 3), 0, sh=0.5)
    for a, b, r in ((20, 40, 7), (140, 30, 5), (250, 48, 6), (80, -38, 6), (200, -34, 7), (320, -46, 5)):
        m = RZ(a) @ RY(90 - b) @ T(0, 0, 19)
        k.torus(r, 1.0, M=m, seg=12, sides=5, sh=0.85)
        k.lathe([(r, 0.2), (r * 0.6, 0.9), (0, 1.0)], 12, M=m, mat="Amber")
    for s in (-1, 1):
        k.lathe([(4, 0), (3, 2.4), (0, 3)], 8, M=RX(90 - 90 * s) @ T(0, 0, 19))
