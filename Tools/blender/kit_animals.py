"""Creatures of version two, and version one parts that looked too plain. One function per mesh, named after it.

Everything is in cm, +X forward, +Z up. Parts for one side are drawn for the right side, which is -Y here and +Y in Unreal;
the game mirrors them. finish() moves and fits each part to the size and pivot in the mesh lists, so only shape matters.
Soft bodies are sketched with balls and sweeps, melted into one skin (flesh) and thinned out; hard parts are built directly.
BODIES at the end repeats the joints of Source/Gloamdelve/Foes, for the assembled renders.
"""
import math

import bpy
from mathutils import Matrix, Vector

import kit_common as kc
from kit_common import RX, RY, RZ, SC, T, Kit, aim, curve, lerp, polar, smooth01, table
from kit_creatures import cone

XAXIS = RY(90)          # local Z becomes +X
for _name, _look in {
    "Fur": ((0.16, 0.15, 0.13), 0.8, 0.0, 0.0), "Skin": ((0.20, 0.24, 0.25), 0.32, 0.0, 0.0), "Kelp": ((0.10, 0.20, 0.09), 0.45, 0.0, 0.0),
    "Bone": ((0.62, 0.56, 0.44), 0.6, 0.0, 0.0), "Cinder": ((0.42, 0.14, 0.06), 0.7, 0.0, 0.25), "Crystal": ((0.42, 0.33, 0.72), 0.12, 0.0, 0.12),
    "Steel": ((0.36, 0.38, 0.40), 0.35, 1.0, 0.0), "Leather": ((0.17, 0.10, 0.06), 0.55, 0.0, 0.0), "Linen": ((0.45, 0.40, 0.31), 0.85, 0.0, 0.0),
    "Rust": ((0.28, 0.12, 0.05), 0.8, 0.4, 0.0),
}.items():
    kc.MATS.setdefault(_name, _look)          # only so that previews work before package 9's own values are in


# ---------------------------------------------------------------- Tools

def wob(p, often, seed=0.0):
    """Soft noise in about -1..1 that changes "often" times per cm. (kit_common asks for the size of a lump instead.)"""
    return kc.wob(p, 1.0 / often, seed)


def flesh(k, make, tris=1500, voxel=1.6, smooth=6, bump=None, M=None, **kw):
    """Melts what make(kit) draws into one smooth skin of about tris triangles. bump(p) moves the skin outwards in cm."""
    sketch = Kit("sketch", k.main)
    make(sketch)
    me = bpy.data.meshes.new("sketch")
    me.from_pydata([tuple(p) for p in sketch.v], [], sketch.f)
    obj = bpy.data.objects.new("sketch", me)
    bpy.context.scene.collection.objects.link(obj)

    def melt(*mods):
        for kind, values in mods:
            mod = obj.modifiers.new(kind, kind)
            for key, value in values.items():
                setattr(mod, key, value)
        new = bpy.data.meshes.new_from_object(obj.evaluated_get(bpy.context.evaluated_depsgraph_get()))
        obj.modifiers.clear()
        obj.data = new
        return new
    skin = melt(("REMESH", dict(mode="VOXEL", voxel_size=voxel)), ("SMOOTH", dict(factor=0.5, iterations=smooth)))
    if bump:
        push = [v.normal * bump(v.co) for v in skin.vertices]
        for v, d in zip(skin.vertices, push):
            v.co += d
    count = sum(len(p.vertices) - 2 for p in skin.polygons)
    if count > tris:
        skin = melt(("DECIMATE", dict(ratio=tris / count)))
    kw.setdefault("ang", 80)
    k.put([tuple(v.co) for v in skin.vertices], [tuple(p.vertices) for p in skin.polygons], M=M, wear=0.0, **kw)
    bpy.data.objects.remove(obj)


def spike(k, at, direction, r, h, bend=(0, 0, 0), sides=3, **kw):
    """A hair, thorn or tooth: two short lengths that end in a point."""
    d, at = Vector(direction).normalized(), Vector(at)
    b = Vector(bend)
    k.sweep([at, at + d * h * 0.5 + b * 0.35, at + d * h + b], [r, r * 0.62, r * 0.08], sides, **kw)


def ribbon(k, path, width, t=0.5, seg=6, wave=0.0, **kw):
    """A flat blade along a path: kelp, a crest, a strip of skin. width is a number, list or fn."""
    pts = curve(path, seg)
    if wave:
        pts = [p + Vector((0, 0, wave * math.sin(i * 2.1 + path[0][0]))) for i, p in enumerate(pts)]
    kw.setdefault("ang", 70)
    k.sweep(pts, width, section=[(t, 0), (0, 1), (-t, 0), (0, -1)], **kw)


def pelt(k, where, count, length, r=1.5, lay=(-1, 0, -0.35), mat=None, sh=(0.6, 1.15), seed=0):
    """Tufts of wet hair. where(u, v) gives (point, normal); lay is the way the fur is brushed."""
    lay = Vector(lay).normalized()
    for i in range(count):
        u, v = (i + 0.5) / count, (i * 0.61803 + 0.13 * seed) % 1.0
        p, n = where(u, v)
        n = Vector(n).normalized()
        d = (lay - n * lay.dot(n) * 0.8 + n * 0.42 + Vector((k.rng.uniform(-0.2, 0.2) for _ in range(3)))).normalized()
        spike(k, Vector(p) - n * 0.7, d, r * k.rng.uniform(0.7, 1.25), length * k.rng.uniform(0.65, 1.3), lay * length * 0.25 - Vector((0, 0, length * 0.12)),
              mat=mat, sh=k.rng.uniform(*sh))


def on_ball(size, at, u0=0.0, u1=1.0, v0=0.0, v1=1.0):
    """For pelt: spreads points over part of an ellipsoid. u runs round X, v along X from back to front."""
    def where(u, v):
        a, b = math.tau * lerp(u0, u1, (u * 7.0) % 1.0), math.pi * lerp(v0, v1, v)
        d = Vector((-math.cos(b), math.sin(b) * math.cos(a), math.sin(b) * math.sin(a)))
        p = Vector((at[0] + d.x * size[0] / 2, at[1] + d.y * size[1] / 2, at[2] + d.z * size[2] / 2))
        return p, Vector((d.x / size[0], d.y / size[1], d.z / size[2]))
    return where


def eye(k, at, r, look, mat="Amber", lid=True, sh=0.9):
    """A wet eye: lit iris, dark slit, a highlight, and a lid of skin above."""
    at, look = Vector(at), Vector(look).normalized()
    m = aim(look, at)
    k.ball(r * 2, tuple(at), 10, 7, mat=mat, sh=sh)
    k.ball((r * 0.5, r * 1.25, r * 0.5), M=m @ T(0, 0, r * 0.82), seg=7, rows=4, mat="Slate", sh=0.15)
    if r > 3:                                                   # too small to see otherwise, and each material costs a draw
        k.ball(r * 0.42, tuple(at + look * r * 0.9 + Vector((0, 0, r * 0.45))), 5, 4, mat="Glass", sh=1.0)
    if lid:
        side = look.cross(Vector((0, 0, 1))).normalized()
        k.sweep(curve([at - side * r * 1.25 + look * r * 0.1, at + look * r * 0.75 + Vector((0, 0, r * 0.85)), at + side * r * 1.25 + look * r * 0.1], 6),
                [r * 0.3, r * 0.5, r * 0.3], 5, sh=0.65)


# ---------------------------------------------------------------- Kelp Hound

def coat(p):
    """Dark back, pale belly, wet blotches."""
    return 0.62 + 0.26 * smooth01((4 - p.z) / 22) + 0.13 * wob(p, 0.11, 2)


def SM_KelpChest(k):
    def body(s):
        s.ball((50, 30, 42), (2, 0, 0), 20, 12)
        s.ball((30, 33, 30), (12, 0, 5), 16, 10)               # shoulders
        s.ball((22, 20, 22), (20, 0, -8), 14, 8)               # breastbone
        s.ball((30, 24, 28), (-16, 0, -2), 14, 8)
        for y in (-1, 1):
            s.ball((20, 10, 28), (12, y * 13, -2), 12, 8, M=RY(14))
    ribs = lambda p: 0.9 * math.sin(p.x * 0.95) * smooth01((abs(p.y) - 9) / 5) * smooth01((4 - p.x) / 14) * smooth01((14 - abs(p.z)) / 8)
    flesh(k, body, 1500, 1.7, 7, bump=ribs, sh=coat)
    pelt(k, on_ball((54, 32, 44), (0, 0, 0), 0.02, 0.48, 0.15, 0.9), 60, 10, 1.7)
    pelt(k, on_ball((50, 30, 44), (4, 0, -1), 0.55, 0.95, 0.3, 0.95), 26, 8, 1.4, sh=(0.8, 1.2), seed=3)
    for i in range(7):                                         # knuckles of the spine show through
        spike(k, (18 - 7 * i, 0, 20.5 - 0.25 * (i - 2) ** 2), (-0.4, 0, 1), 2.1, 5, (-2, 0, 0), 4, mat="Bone", sh=0.75)


def SM_KelpHaunch(k):
    def body(s):
        s.ball((36, 25, 27), (12, 0, 1), 16, 10)
        s.ball((34, 30, 34), (-10, 0, 0), 18, 11)
        s.ball((16, 14, 16), (-26, 0, 6), 10, 7)
        for y in (-1, 1):
            s.ball((26, 12, 30), (-8, y * 11, -2), 12, 8)
    flesh(k, body, 1200, 1.7, 7, sh=coat)
    pelt(k, on_ball((58, 29, 34), (-2, 0, 0), 0.02, 0.48, 0.1, 0.9), 50, 9, 1.6, seed=1)
    for i in range(5):
        spike(k, (18 - 8 * i, 0, 13 + 2.0 * math.sin(i)), (-0.4, 0, 1), 1.9, 4.6, (-2, 0, 0), 4, mat="Bone", sh=0.75)
    ribbon(k, [(6, -10, 12), (-6, -17, 6), (-16, -18, -8)], [2.4, 3.4, 0.6], mat="Kelp", sh=0.8)
    ribbon(k, [(-4, 9, 14), (-14, 17, 4), (-20, 17, -10)], [2.2, 3.0, 0.5], mat="Kelp", sh=0.95)


def SM_KelpNeck(k):
    def body(s):
        s.sweep(curve([(-18, 0, -3), (0, 0, 0), (18, 0, 2)], 8), [15, 12.5, 9.5], 14, flat=0.78)
        s.ball((26, 18, 20), (-10, 0, -6), 12, 8)
    flesh(k, body, 700, 1.6, 6, sh=coat)
    pelt(k, on_ball((44, 22, 30), (-1, 0, 0), 0.0, 1.0, 0.1, 0.85), 60, 10, 1.7, seed=2)
    for y in (-1, 1):                                          # gill slits: this dog breathes water
        for i in range(3):
            x = 7 - 5.5 * i
            k.sweep(curve([(x + 1.5, y * 8.6, 6), (x - 1, y * 10.8, 0), (x + 1, y * 9.0, -6)], 6), [0.5, 1.5, 0.5], 5, mat="Teal", sh=0.55)
            k.sweep(curve([(x + 2.8, y * 8.4, 7), (x + 0.6, y * 11.4, 0), (x + 2.2, y * 8.8, -7)], 6), [0.5, 1.4, 0.5], 5, sh=0.85)


def SM_KelpHead(k):
    def body(s):
        s.ball((24, 22, 21), (-10, 0, 1), 16, 10)              # skull
        s.sweep(curve([(-6, 0, 0), (8, 0, -1.5), (22, 0, -3)], 8), [9, 6.4, 4.6], 12, flat=0.86)
        s.ball((9, 9.5, 8), (21, 0, -2.4), 10, 7)              # nose
        for y in (-1, 1):
            s.ball((14, 7, 9), (-6, y * 8.5, -3), 10, 7)       # cheeks
            s.sweep(curve([(-14, y * 5, 9), (-4, y * 7.4, 8), (4, y * 5.4, 4)], 6), [2, 3.2, 1.6], 7)      # brow
            s.ball((13, 3, 5), (13, y * 4.4, -5), 8, 5)        # lips
    flesh(k, body, 1500, 1.05, 4, sh=lambda p: coat(p) * lerp(1.0, 0.72, smooth01((p.x - 14) / 8)))
    k.ball((5, 6.5, 4.4), (24.4, 0, -0.6), 9, 6, mat="Slate", sh=0.35)
    for y in (-1, 1):
        eye(k, (0.4, y * 7.9, 4.4), 2.3, (0.66, y * 0.72, 0.18))
        # Ears like torn fins.
        m = T(-13, y * 8, 8) @ RX(-y * 34) @ RY(-38)
        k.put([(-3.4, 0, 0), (3.6, 0, 0), (1.0, y * 2.4, 7), (-1.6, y * 1.2, 14.5), (-3.8, y * 2, 6), (0, y * 1.8, 2)],
              [(0, 1, 5), (1, 2, 5), (2, 3, 4, 5), (4, 0, 5), (0, 4, 3, 2, 1)], M=m, ang=30, sh=0.72)
        for i, (x, l) in enumerate(((21, 5.4), (17, 3), (13.4, 3.4), (10, 2.6), (6.6, 2.4))):      # upper teeth
            spike(k, (x, y * (3.0 + (21 - x) * 0.13), -5.4), (0.08, y * 0.12, -1), 1.05, l, (-0.4, 0, 0), 4, mat="Bone", sh=1.0)
    pelt(k, on_ball((26, 23, 22), (-10, 0, 1), 0.05, 0.45, 0.1, 0.75), 24, 8, 1.4, seed=4)
    ribbon(k, [(-8, 3, 11), (-17, 6, 12), (-25, 7, 6)], [1.6, 2.4, 0.5], mat="Kelp")


def SM_KelpJaw(k):
    def body(s):
        s.sweep(curve([(-13, 0, 0.5), (0, 0, -1), (12, 0, 0)], 8), [5.6, 5, 3.2], 10, flat=1.05)
    flesh(k, body, 420, 0.9, 3, sh=0.75, M=SC(1, 1, 0.62))
    k.ball((22, 7, 2.6), (0, 0, 2.6), 10, 5, mat="Skin", sh=0.55)          # tongue
    for y in (-1, 1):
        for x, l in ((11, 4.6), (7, 2.4), (3, 2.6), (-1, 2.2)):
            spike(k, (x, y * (2.6 + (11 - x) * 0.14), 1.2), (0.1, y * 0.1, 1), 0.95, l, (-0.5, 0, 0), 4, mat="Bone", sh=1.0)


def SM_KelpArm(k):
    def body(s):
        s.sweep(curve([(0, 0, -2), (2, 0, -10), (0, 0, -20), (-1, 0, -31)], 10), [6.4, 6.2, 4.4, 3.6], 10, flat=0.72)
        s.ball((10, 9, 9), (-1, 0, -29), 9, 6)
    flesh(k, body, 420, 1.1, 4, sh=lambda p: 0.72 + 0.1 * wob(p, 0.2))
    for i in range(9):
        spike(k, (-4.5, k.rng.uniform(-2.5, 2.5), -6 - 2.6 * i), (-0.7, k.rng.uniform(-0.4, 0.4), -1), 1.2, 7, (0, 0, -1), sh=k.rng.uniform(0.6, 1.0))


def SM_KelpFore(k):
    def body(s):
        s.sweep(curve([(-1, 0, -1), (0, 0, -14), (1, 0, -27)], 8), [4.4, 3.3, 3.0], 9, flat=0.85)
        s.ball((14, 11, 7), (4, 0, -30), 12, 7)
    flesh(k, body, 420, 1.0, 3, sh=lambda p: 0.8 + 0.1 * wob(p, 0.2, 4))
    for y in (-4, -1.4, 1.4, 4):                               # claws and webbing
        k.sweep(curve([(7 - abs(y) * 0.4, y, -30.4), (10.5 - abs(y) * 0.4, y * 1.15, -31), (13 - abs(y) * 0.4, y * 1.2, -33.6)], 5), [1.6, 1.2, 0.2], 5, mat="Bone", sh=0.8)
    k.sheet(lambda u, v: (5 + 6 * v, lerp(-5, 5, u), -31.6 - 0.6 * math.cos(u * 9.4) * v), 6, 1, t=0.5, mat="Kelp", sh=0.8)
    for i in range(8):
        spike(k, (-3, k.rng.uniform(-1.6, 1.6), -3 - 2.8 * i), (-0.6, k.rng.uniform(-0.3, 0.3), -1), 1.0, 6, (0, 0, -1), sh=k.rng.uniform(0.6, 1.0))


def SM_KelpThigh(k):
    def body(s):
        s.ball((26, 13, 27), (-3, 0, -11), 14, 9, M=RY(-10))
        s.sweep(curve([(-2, 0, -12), (3, 0, -22), (5, 0, -32)], 8), [8, 5.6, 4], 9, flat=0.72)
        s.ball((9, 9, 9), (5, 0, -30), 8, 6)
    flesh(k, body, 480, 1.2, 5, sh=lambda p: 0.7 + 0.1 * wob(p, 0.18, 1))
    for i in range(10):
        spike(k, (-13 + i * 0.7, k.rng.uniform(-3, 3), -8 - 1.8 * i), (-0.7, k.rng.uniform(-0.3, 0.3), -0.9), 1.3, 8, (0, 0, -1.5), sh=k.rng.uniform(0.55, 1.0))


def SM_KelpShank(k):
    # Down and back to the hock, then forward to a long foot.
    def body(s):
        s.sweep(curve([(5, 0, -1), (0, 0, -10), (-7, 0, -18)], 8), [5.2, 4, 3], 9, flat=0.8)
        s.ball((7, 6, 7), (-8, 0, -18.5), 8, 6)
        s.sweep(curve([(-7, 0, -18), (-3, 0, -27), (1, 0, -33)], 7), [3, 2.8, 3], 9, flat=0.85)
        s.ball((14, 11, 7), (6, 0, -34), 12, 7)
    flesh(k, body, 520, 1.0, 3, sh=lambda p: 0.8 + 0.1 * wob(p, 0.2, 6))
    for y in (-4, -1.4, 1.4, 4):
        k.sweep(curve([(9 - abs(y) * 0.4, y, -34.2), (12.6 - abs(y) * 0.4, y * 1.15, -35), (15 - abs(y) * 0.4, y * 1.2, -37.6)], 5), [1.6, 1.2, 0.2], 5, mat="Bone", sh=0.8)
    for i in range(7):
        spike(k, (-1 - i * 1.0, k.rng.uniform(-1.6, 1.6), -5 - 2.0 * i), (-0.9, k.rng.uniform(-0.3, 0.3), -0.7), 1.1, 6, (0, 0, -1), sh=k.rng.uniform(0.55, 1.0))


def SM_KelpTail(k):
    k.sweep(curve([(18, 0, 0), (4, 0, 0.5), (-12, 0, 0)], 7), [1.4, 3.8, 3.2, 2.4, 1.6], 8, sh=0.7)
    for i in range(26):
        a, x = i * 137.5, 16 - 1.1 * i
        d = Vector((-1.5, math.cos(math.radians(a)), math.sin(math.radians(a))))
        spike(k, (x, *(d.yz * 2.2)), d, 1.3, 9, (-3, 0, -0.6), sh=k.rng.uniform(0.55, 1.1))
    for s in (-1, 1):
        ribbon(k, [(8, s * 1.5, -2), (-6, s * 3.6, -3), (-18, s * 2, -4)], [0.8, 1.7, 0.3], mat="Kelp", sh=0.9)


def SM_KelpMane(k):
    """Blades of kelp and black hair over neck and shoulders, longest at the withers."""
    for i in range(46):
        u = (i * 0.61803) % 1.0
        x = lerp(26, -14, i / 46) + k.rng.uniform(-2, 2)
        side = (u * 2 - 1)
        a = side * 1.35
        root = Vector((x, 15 * math.sin(a), 9 * math.cos(a) + 1))
        out = Vector((-0.55, math.sin(a), math.cos(a) * 0.75))
        l = k.rng.uniform(15, 25)
        drop = Vector((-l * 0.65, 5 * math.sin(a), -l * (0.30 + 0.42 * abs(side))))
        path = [root - out * 2, root + out * l * 0.36, root + out * l * 0.42 + drop * 0.55, root + out * l * 0.35 + drop]
        ribbon(k, path, [k.rng.uniform(1.4, 2.2), 3.1, 2.6, 0.4], 0.16, 6, 0.6, mat="Kelp" if i % 4 else "Fur", sh=k.rng.uniform(0.55, 1.2), twist=k.rng.uniform(-60, 60))
    for i in range(7):                                          # bladders
        a = -1.2 + 0.4 * i
        k.ball((3.4, 3.4, 4.4), (k.rng.uniform(-10, 14), 19 * math.sin(a), 11 * math.cos(a) + 3), 7, 5, mat="Kelp", sh=1.25)


def SM_KelpCollar(k):
    k.lathe([(12, -5), (14.6, -4), (15, 0), (14.6, 4), (12, 5), (11, 0)], 24, M=XAXIS @ SC(1.18, 1, 1), closed=True, sh=0.9)
    for i in range(12):
        a = math.radians(30 * i + 15)
        k.rivet((0, 14.8 * math.cos(a), 17.4 * math.sin(a)), (0, math.cos(a), math.sin(a)), 1.5, sh=1.1)
    k.lathe([(0, 0), (4.4, 1), (6, 5), (3.4, 10), (1.4, 12)], 12, (2, 0, -28), sh=0.95)       # a small bell
    k.torus(2.2, 0.7, M=T(2, 0, -16.4) @ RX(90), seg=10, sides=5, sh=0.8)


# ---------------------------------------------------------------- Lantern Crab

def carapace(d):
    """How far the shell of a crab stands out in direction d: lobes over the organs, a saw edge at the front."""
    lobes = 0.05 * math.cos(d.y * 7) * max(0, d.z) + 0.05 * wob(d, 1.4, 5)
    brow = 0.06 * max(0, d.x) * (1 - abs(d.y))
    return 1 + lobes + brow


def SM_CrabShell(k):
    under = lambda p: 0.42 + 0.5 * smooth01((p.z + 16) / 30) + 0.10 * wob(p, 0.09, 3)

    def body(s):
        s.ball((84, 112, 40), (-2, 0, 2), 30, 16, bump=carapace)
        s.ball((60, 80, 26), (6, 0, -10), 20, 10)
    flesh(k, body, 2300, 2.4, 3, bump=lambda p: 0.8 * wob(p, 0.22, 8) + 0.5 * wob(p, 0.5, 1), sh=under)
    for i in range(17):                                         # thorns along the rim, longest at the corners
        a = -118 + 236 / 16 * i
        c = abs(a) / 118
        p = Vector((40 * math.cos(math.radians(a)) - 2, 55 * math.sin(math.radians(a)), 2))
        spike(k, p, (math.cos(math.radians(a)), math.sin(math.radians(a)) * 1.2, 0.28), 4.2 - 1.2 * c, 8 + 5 * math.sin(c * 3), (2, 0, 1.5), 5, sh=0.95)
    for x, y, r in ((20, 16, 3.2), (20, -16, 3.2), (6, 34, 3.8), (6, -34, 3.8), (-14, 42, 3), (-14, -42, 3), (30, 0, 2.6), (22, 32, 2.6), (22, -32, 2.6)):
        spike(k, (x, y, 19 - 0.0045 * (x * x + y * y)), (x * 0.01, y * 0.012, 1), r, r * 1.6, (0, 0, 0), 5, sh=1.05)
    for x, y in ((-30, 24), (-34, -14), (-24, -34), (2, 46), (-4, -47)):
        k.barnacle((x, y, 18 - 0.006 * (x * x + y * y)), (x * 0.012, y * 0.014, 1), 4.6, mat="Bone", sh=0.8)
    # Mouth plates and short feelers under the brow.
    for y in (-1, 1):
        for i in range(3):
            k.sweep(curve([(36, y * (12 - 3 * i), -6), (43, y * (9 - 3 * i), -9), (42, y * (5 - 1.6 * i), -17)], 6), [3.2, 3, 0.8], 6, flat=0.6, sh=0.62 + 0.1 * i)
        k.sweep(curve([(42, y * 7, 3), (50, y * 13, 9), (54, y * 20, 8)], 7), [1.2, 0.8, 0.2], 5, sh=0.7)
        ribbon(k, [(-30, y * 30, 14), (-44, y * 38, 8), (-50, y * 40, -8)], [3, 4.4, 0.6], mat="Kelp", sh=0.9)


def SM_CrabLantern(k):
    """A ship's lantern the crab has grown round: lit glass behind a brass cage, cap on top."""
    k.lathe([(0, 6), (15, 6), (19, 12), (19, 32), (13, 40), (0, 41)], 18, mat="Amber", sh=lambda p: 0.75 + 0.25 * math.sin(p.z * 0.25))
    k.lathe([(27, -1), (29, 2), (24, 6), (20, 8), (0, 8)], 20, mat="Shell", lobe=lambda a, t: 1 + 0.06 * math.sin(a * 5), sh=0.7)       # shell has crept up
    k.lathe([(18, 5), (22, 6), (22, 9), (19, 10.5), (0, 10.5)], 18, mat="Brass", sh=0.8)
    for i in range(8):
        k.sweep(curve([polar(20.6, 45 * i, 8), polar(22.4, 45 * i, 22), polar(20.4, 45 * i, 34), polar(13, 45 * i, 42)], 8), [1.5, 1.3, 1.4], 6, mat="Brass", sh=0.9)
    for z, r in ((18, 22.2), (28, 21.8)):
        k.torus(r, 1.1, (0, 0, z), seg=24, sides=5, mat="Brass", sh=0.85)
    k.lathe([(22, 38), (23, 40), (16, 44), (8, 47), (7, 51), (9, 52), (0, 54)], 18, mat="Brass", sh=0.95)
    k.torus(5, 1.2, M=T(0, 0, 56) @ RX(90), seg=12, sides=5, mat="Brass")
    for a in (20, 95, 170, 250, 320):
        k.barnacle(polar(25, a, 5), (*polar(1, a)[:2], 1), 4.4, mat="Bone", sh=0.85)


def SM_CrabEye(k):
    k.sweep(curve([(0, 0, 0), (0.6, 0, 8), (0, 0, 16)], 6), [3.2, 2.2, 2.8], 8, sh=0.8)
    k.ball((9, 9, 9.4), (0.4, 0, 19), 12, 8, mat="Slate", sh=0.3)
    k.ball((5, 5, 5), (3.4, 0, 20), 9, 6, mat="Amber", sh=1.0)
    k.ball((2, 2, 2), (4.4, -2.0, 22.2), 6, 4, mat="Glass")
    k.lathe([(4.4, 0), (5.4, 1.4), (4.4, 2.6)], 10, (0, 0, 13), sh=0.7)


def armour(k, path, radius, tris, seed=0, thorns=0, top=1.0, sh0=0.78):
    """One length of a crab's limb: knotted shell, with thorns along the upper edge."""
    pts = curve(path, 12)
    flesh(k, lambda s: s.sweep(pts, radius, 14, flat=0.86), tris, max(1.0, max(radius) / 7), 2,
          bump=lambda p: 0.09 * max(radius) * wob(p, 3.2 / max(radius), seed), sh=lambda p: sh0 + 0.12 * wob(p, 0.18, seed))
    for i in range(thorns):
        t = (i + 0.7) / (thorns + 0.4)
        p, r = pts[int(t * 11)], table(radius, t)
        q = pts[min(11, int(t * 11) + 1)] - pts[max(0, int(t * 11) - 1)]
        up = (Vector((0, 0, 1)) - q.normalized() * q.normalized().z)
        up = up.normalized() if up.length > 0.2 else Vector((1, 0, 0))
        spike(k, p + up * r * 0.72, up * top + q.normalized() * 0.5, r * 0.32, r * 0.95, (0, 0, 0), 5, sh=1.0)


def SM_CrabArm(k):
    armour(k, [(-23, 0, 0), (-8, 0, 3), (10, 0, 2), (22, 0, 0)], [8, 9.5, 11, 9], 520, 2, 4)
    k.torus(8.6, 1.8, M=T(20, 0, 0) @ XAXIS, seg=14, sides=5, sh=0.55)


def claw_teeth(k, path, r, n, up, mat="Bone"):
    pts = curve(path, 20)
    for i in range(n):
        p = pts[int((i + 0.5) / n * 19)]
        size = r * (1.35 if i % 3 == 1 else 0.8) * lerp(1, 0.55, i / n)
        k.ball((size * 2, size * 1.6, size * 2), tuple(p + Vector((0, 0, up * size * 0.45))), 7, 5, mat=mat, sh=0.95)


def SM_CrabClaw(k):
    def palm(s):
        s.ball((46, 32, 42), (-14, 0, 0), 20, 12)
        s.ball((22, 24, 24), (-30, 0, -2), 12, 8)
        s.sweep(curve([(-4, 0, -10), (14, 0, -13), (28, 1, -10), (37, 3, -2)], 10), [12, 9, 6, 1.6], 12, flat=0.75)
    flesh(k, palm, 1300, 1.5, 3, bump=lambda p: 0.9 * wob(p, 0.2, 4) + 0.5 * wob(p, 0.5, 9),
          sh=lambda p: lerp(0.95, 0.45, smooth01((p.x - 14) / 22)) + 0.1 * wob(p, 0.14, 2))
    claw_teeth(k, [(4, 0, -4), (16, 0, -5.6), (29, 1.4, -4)], 2.4, 7, 1)
    for i in range(6):                                          # comb on the knuckles
        a = math.radians(150 - 24 * i)
        spike(k, (-14 + 21 * math.cos(a), 0, 19 * math.sin(a)), (math.cos(a), 0, math.sin(a)), 3.4, 7, (1.5, 0, 0), 5, sh=1.0)
    for x, y, z in ((-20, -15, 6), (-8, -16, 0), (-14, -15.6, -9)):
        spike(k, (x, y, z), (0, -1, 0.3), 2.6, 4, (0, 0, 0), 5, sh=1.0)


def SM_CrabPincer(k):
    flesh(k, lambda s: s.sweep(curve([(-22, 0, -3), (-6, 0, 5), (10, 0, 4), (23, 0, -6)], 12), [7.5, 7, 5.4, 1.2], 12, flat=0.8), 420, 1.1, 2,
          bump=lambda p: 0.5 * wob(p, 0.3, 3), sh=lambda p: lerp(0.95, 0.42, smooth01((p.x - 2) / 20)))
    claw_teeth(k, [(-12, 0, -3.5), (4, 0, -1.4), (17, 0, -3.4)], 2.0, 6, -1)
    for x in (-10, -2, 6):
        spike(k, (x, 0, 10 - 0.04 * x * x), (0.3, 0, 1), 1.9, 4, (0, 0, 0), 5, sh=1.0)


def SM_CrabThigh(k):
    armour(k, [(0, 0, -1), (0.6, 0, -14), (0, 0, -28), (0, 0, -41)], [5.4, 6.6, 6.4, 5.4], 380, 5, 0)
    for i in range(4):
        spike(k, (5.4, 0, -10 - 8 * i), (1, 0, -0.5), 1.8, 5, (0, 0, -1), 4, sh=1.0)
    k.torus(5.4, 1.4, (0, 0, -39), seg=12, sides=5, sh=0.55)


def SM_CrabShin(k):
    armour(k, [(0, 0, -1), (0, 0, -16), (0.4, 0, -34), (-0.4, 0, -53)], [5, 4.8, 3.2, 0.7], 340, 7, 0, sh0=0.72)
    for i in range(5):
        for s in (-1, 1):
            spike(k, (3.4 - 0.3 * i, s * 1.6, -10 - 7 * i), (0.8, s * 0.7, -0.8), 0.9, 5, (0, 0, -1), sh=0.8)
    k.lathe([(1.9, -42), (1.2, -48), (0, -54)], 7, mat="Slate", sh=0.4)


# ---------------------------------------------------------------- Gutter Eel

def slick(p):
    """Eel hide: near black above, sallow below, with a marbled border."""
    edge = p.z + 3.2 * wob(p, 0.22, 3)
    return lerp(1.25, 0.48, smooth01((edge + 6) / 10)) + 0.07 * wob(p, 0.6, 1)


def eel_length(k, w0, w1, h0, h1, seed):
    pts = curve([(23, 0, 0), (0, 0, 0), (-23, 0, 0)], 8)
    k.sweep(pts, lambda t: lerp(h0, h1, t) / 2 * 0.78 * (0.93 + 0.07 * math.sin(math.pi * min(1, max(0, t)))), 16, flat=lerp(w0, w1, 0.5) / (lerp(h0, h1, 0.5) * 0.78),
            sh=slick, warp=lambda p: (p.x, p.y, p.z - 2.5), ang=80)
    # A continuous fin above and below, held by rays.
    for up, high in ((1, 0.30), (-1, 0.17)):
        def fin(u, v, up=up, high=high):
            x = lerp(23, -23, u)
            z0 = lerp(h0, h1, u) * 0.39 - 2.5 * up
            return (x - 5 * v, 1.0 * math.sin(u * 14 + seed) * v, up * (z0 - 1 + lerp(h0, h1, u) * high * v * (0.86 + 0.14 * math.cos(u * math.tau * 7))))
        k.sheet(fin, 22, 2, t=lambda u, v: lerp(1.5, 0.4, v), mat="Teal", sh=lambda p, up=up: 0.5 + 0.35 * (p.x * 0.7 % 1.0))
    for s in (-1, 1):                                            # the lateral line glows: this is what bites
        for i in range(5):
            k.ball((2.6, 1.2, 1.6), (18 - 9 * i, s * lerp(w0, w1, (i + 0.5) / 5) * 0.485, 0.5), 7, 4, mat="Glow", sh=1.0)


def SM_EelBody(k):
    eel_length(k, 28, 27, 40, 40, 0)


def SM_EelSlim(k):
    eel_length(k, 20, 18, 34, 31, 2)


def SM_EelTail(k):
    k.sweep(curve([(32, 0, 0), (8, 0, 0), (-18, 0, 0), (-30, 0, 0)], 10), [10, 8, 4, 0.8], 12, flat=0.42, sh=slick)
    for up in (1, -1):
        def sail(u, v, up=up):
            x = lerp(30, -32, u)
            tall = 17 * math.sin(math.pi * lerp(0.36, 0.98, u) ** 0.8) + 1
            return (x - 4 * v, 0.7 * math.sin(u * 16) * v, up * lerp(2, tall * (0.9 + 0.1 * math.cos(u * 60)), v))
        k.sheet(sail, 26, 3, t=lambda u, v: lerp(1.4, 0.4, v), mat="Teal", sh=lambda p: 0.45 + 0.4 * (p.x * 0.55 % 1.0))


def SM_EelHead(k):
    def body(s):
        s.ball((34, 27, 22), (-10, 0, 1), 16, 10)
        s.sweep(curve([(-8, 0, 2), (8, 0, 2), (22, 0, -1)], 8), [11, 8.6, 5.4], 12, flat=1.15)
        for y in (-1, 1):
            s.ball((16, 8, 8), (0, y * 8, 6), 10, 7)
            s.ball((20, 6, 6), (12, y * 6, -3), 10, 6)
        s.ball((8, 11, 7), (22, 0, 0), 10, 7)
    flesh(k, body, 1300, 1.1, 4, bump=lambda p: 0.4 * wob(p, 0.35, 2), sh=slick)
    for y in (-1, 1):
        eye(k, (5, y * 9.6, 7.6), 2.6, (0.5, y * 0.85, 0.25), mat="Glow", sh=1.0)
        k.sweep(curve([(24, y * 3, 3), (28, y * 5, 6)], 4), [1.4, 1.8], 7, sh=0.6)        # tube nostrils
        for i in range(9):
            x = 24 - 3.3 * i
            spike(k, (x, y * (3.4 + 0.42 * (24 - x) ** 0.8), -5), (0.25, y * 0.15, -1), 0.9, (6.4, 3, 4.6)[i % 3], (-1.6, 0, 0), 4, mat="Bone", sh=1.0)
        for i in range(3):                                        # gill openings
            k.sweep(curve([(-15 - 4 * i, y * 12.6, 6), (-17 - 4 * i, y * 13.6, 0), (-15 - 4 * i, y * 11.6, -6)], 6), [0.5, 1.6, 0.5], 5, mat="Teal", sh=0.6)
    for i in range(6):
        spike(k, (6 - 6 * i, 0, 11), (-0.7, 0, 1), 1.4, 5 + i * 0.6, (-1, 0, 0), 4, mat="Teal", sh=0.8)


def SM_EelJaw(k):
    flesh(k, lambda s: s.sweep(curve([(-18, 0, 1), (0, 0, -1), (18, 0, 0)], 9), [9.6, 8, 5], 12, flat=1.2), 460, 1.1, 3, M=SC(1, 1, 0.5), sh=lambda p: 1.05)
    k.ball((26, 12, 3), (-2, 0, 3.4), 12, 5, mat="Coral" if "Coral" in kc.MATS else "Teal", sh=0.5)
    for y in (-1, 1):
        for i in range(8):
            x = 17 - 3.4 * i
            spike(k, (x, y * (4.2 + 0.4 * (17 - x) ** 0.8), 1.6), (0.25, y * 0.2, 1), 0.85, (5.6, 2.6, 4.2)[i % 3], (-1.4, 0, 0), 4, mat="Bone", sh=1.0)


def SM_EelFrill(k):
    """Gill fans that stand out like a collar when it strikes: membranes between bony rays."""
    for s in (-1, 1):
        def skin(u, v, s=s):
            a = math.radians(lerp(-64, 64, u))
            r = lerp(9, 37, v) * (1 - 0.14 * v * (0.5 + 0.5 * math.cos(u * math.tau * 6)))
            return (6 - 17 * v ** 1.4, s * r * math.cos(a), r * math.sin(a) * 0.86 + 1)
        k.sheet(skin, 26, 5, t=lambda u, v: lerp(1.3, 0.35, v), sh=lambda p: lerp(1.0, 0.36, smooth01((math.hypot(p.y, p.z) - 9) / 27)))
        for i in range(7):
            a = math.radians(-64 + 128 / 6 * i)
            pts = [(6 - 17 * v ** 1.4, s * lerp(8, 38, v) * math.cos(a), lerp(8, 38, v) * math.sin(a) * 0.86 + 1) for v in (0, 0.35, 0.7, 1.0)]
            k.sweep(curve(pts, 7), [1.7, 1.1, 0.35], 5, mat="Bone", sh=0.75)
        for i in range(10):                                       # red threads of the gills between the fans
            a = math.radians(-50 + 11 * i)
            spike(k, (3, s * 8 * math.cos(a), 8 * math.sin(a)), (-0.6, s * math.cos(a), math.sin(a)), 1.0, 13, (-3, 0, -1), mat="Coral" if "Coral" in kc.MATS else "Teal", sh=0.9)


# ---------------------------------------------------------------- Cinder Moth

def SM_MothBody(k):
    def body(s):
        s.ball((15, 14, 14), (5, 0, 0), 12, 8)
        s.sweep(curve([(0, 0, 0), (-9, 0, -1), (-19, 0, -2)], 8), [6, 5.4, 1.6], 10)
        s.ball((8, 9, 8), (14, 0, 0), 9, 6)
    flesh(k, body, 420, 0.95, 3, sh=lambda p: 0.7 + 0.3 * (math.sin(p.x * 1.5) > 0.2) * (p.x < -1))
    for i in range(4):                                            # coals glow between the rings of the tail
        x = -4 - 3.7 * i
        k.torus(5.2 - 0.85 * i, 0.8, M=T(x, 0, -0.6 - 0.35 * i) @ XAXIS, seg=12, sides=4, mat="Amber", sh=1.0)
    pelt(k, on_ball((17, 15, 15), (5, 0, 0), 0.0, 1.0, 0.1, 0.75), 46, 5.5, 1.3, sh=(0.7, 1.5))
    for y in (-1, 1):
        k.ball((5, 4, 5.4), (15.6, y * 3.4, 1), 8, 6, mat="Slate", sh=0.35)
        for i in range(3):
            k.sweep(curve([(8 - 4 * i, y * 4, -5), (9 - 5 * i, y * 7.5, -8), (6 - 6 * i, y * 7, -12)], 6), [0.8, 0.6, 0.2], 4, sh=0.6)


def moth_wing(k, length, chord, seed, eye_at):
    """Drawn for the right side: the root at +Y, the tip at -Y. Scalloped, veined, with a burning eye mark."""
    def edge(u):
        return 1 - 0.06 * abs(math.sin(u * math.pi * 6 + seed)) - 0.04 * wob(Vector((u * 5, seed, 0)), 1.0)

    def skin(u, v):
        y = length / 2 - length * v
        front = chord * (0.10 + 0.40 * math.sin(math.pi * (0.10 + 0.72 * v)))
        back = -chord * (0.06 + 0.46 * math.sin(math.pi * (0.12 + 0.62 * v)) * edge(v * 1.0))
        x = lerp(front, back, u) - chord * 0.10 * v
        return (x, y * edge(u), 0.9 * math.sin(u * 3.0) * (1 - v) + 1.3 * v * (0.5 - u) + 0.35 * math.sin(u * math.pi * 7) * v)
    centre = Vector(skin(*eye_at))

    def pattern(p):
        d = (Vector((p.x, p.y, 0)) - Vector((centre.x, centre.y, 0))).length
        v = (length / 2 - p.y) / length
        bands = 0.80 + 0.55 * math.sin(v * 17 + 0.12 * p.x + 1.5 * wob(p, 0.10, seed))
        ring = 1.6 if 3.2 < d < 5.2 else (0.12 if d <= 3.2 else bands)
        return ring * (0.55 if v > 0.90 else 1.0)
    k.sheet(skin, 16, 14, t=0.55, sh=pattern, ang=80)
    for i in range(6):
        u = i / 5.0
        pts = [Vector(skin(lerp(0.5, u, smooth01(v * 1.6)), v)) + Vector((0, 0, 0.35)) for v in (0.02, 0.25, 0.5, 0.75, 0.96)]
        k.sweep(pts, [1.25 if i == 0 else 0.8, 0.35], 4, mat="Fur", sh=0.55)
    k.ball((4.2, 4.2, 1.6), (centre.x, centre.y, centre.z + 0.3), 9, 4, mat="Amber", sh=1.0)


def SM_MothWing(k):
    moth_wing(k, 52, 40, 0.4, (0.52, 0.62))


def SM_MothHindwing(k):
    moth_wing(k, 36, 36, 2.2, (0.56, 0.6))


def SM_MothFeeler(k):
    """A comb of fine teeth on both sides of a bent stem."""
    pts = curve([(-11, 0, -2), (-2, 0, 1), (6, 0, 2), (11, 0, 0)], 14)
    k.sweep(pts, [0.7, 0.5, 0.2], 4, sh=0.8)
    for i, p in enumerate(pts[1:]):
        l = 4.6 * math.sin(math.pi * (0.14 + 0.8 * i / 13))
        for s in (-1, 1):
            spike(k, p, (0.5, s, 0.12), 0.35, l, (0.8, 0, 0), sh=1.0)


# ---------------------------------------------------------------- Glass Urchin

def SM_UrchinBody(k):
    """The test: ten rows of knobs between bands of pores, dark, squat, holding on with its feet."""
    def lobe(d):
        a = math.atan2(d.y, d.x)
        return 1 + 0.045 * math.cos(a * 10) * (1 - abs(d.z)) ** 0.5
    k.ball((74, 74, 56), (0, 0, 24), 40, 14, bump=lobe, sh=lambda p: 0.36 + 0.42 * smooth01((p.z - 2) / 44) + 0.12 * math.cos(math.atan2(p.y, p.x) * 10),
           warp=lambda p: (p.x, p.y, max(0.4, p.z)))
    for i in range(10):
        a = 36 * i
        for j in range(5):
            b = math.radians(8 + 17 * j)
            n = Vector((math.cos(b) * math.cos(math.radians(a)), math.cos(b) * math.sin(math.radians(a)), math.sin(b) * 0.9))
            p = Vector((37.6 * n.x, 37.6 * n.y, 24 + 29 * n.z))
            r = 4.2 - 0.5 * j
            k.lathe([(r, -1), (r * 0.9, 1), (r * 0.5, 1.8), (r * 0.45, 3.4), (0, 4.2)], 9, M=aim(n, p), sh=0.95)
    for i in range(20):                                           # tube feet round the edge
        a = 18 * i + k.rng.uniform(-4, 4)
        k.sweep(curve([polar(34, a, 6), polar(39, a, 4), polar(38 + k.rng.uniform(0, 1.6), a + 3, 0.6)], 5), [1.2, 0.9, 1.5], 5, mat="Teal", sh=0.9)
    k.lathe([(7, 50), (8, 52), (5, 54), (0, 52.6)], 12, mat="Amber", sh=0.9)


def shard(k, at, direction, r, h, seed=0, sides=5, **kw):
    """One spine of glass: faceted, a little waisted at the root, clear at the point."""
    d = Vector(direction).normalized()
    m = aim(d, at) @ RZ(seed * 47)
    k.lathe([(r * 0.62, 0), (r, h * 0.12), (r * 0.78, h * 0.5), (r * 0.34, h * 0.86), (0, h)], sides, M=m, ang=12,
            sh=kw.pop("sh", None) or (lambda p, a=Vector(at): 0.45 + 0.75 * smooth01((p - a).length / h)), **kw)


def SM_UrchinSpines(k):
    for i in range(32):                                           # low rings: twelve of these leave in each volley
        ring = i % 2
        a = 360 / 32 * i + k.rng.uniform(-3, 3)
        b = math.radians((7, 27)[ring] + k.rng.uniform(-3, 3))
        d = Vector((math.cos(b) * math.cos(math.radians(a)), math.cos(b) * math.sin(math.radians(a)), math.sin(b)))
        p = Vector((33 * d.x, 33 * d.y, 20 + 22 * d.z))
        shard(k, p, d, 2.9 if ring else 3.4, k.rng.uniform(27, 34) if ring else k.rng.uniform(31, 36), i)


def SM_UrchinCrown(k):
    for i in range(26):
        ring = 0 if i < 14 else (1 if i < 23 else 2)
        n = (14, 9, 3)[ring]
        a = 360 / n * i + 11 * ring + k.rng.uniform(-4, 4)
        b = math.radians((42, 62, 82)[ring] + k.rng.uniform(-3, 3))
        d = Vector((math.cos(b) * math.cos(math.radians(a)), math.cos(b) * math.sin(math.radians(a)), math.sin(b)))
        shard(k, Vector((30 * d.x, 30 * d.y, -4 + 24 * d.z)), d, 3.0, (30, 36, 40)[ring] * k.rng.uniform(0.88, 1.08), i)


def SM_UrchinSpike(k):
    shard(k, (-24, 0, 0), (1, 0, 0), 4, 48, 0, 6)
    for a in range(3):
        k.sweep([(-22, 0, 0), (-10, 3.4 * math.cos(a * 2.1), 3.4 * math.sin(a * 2.1))], [1.4, 0.2], 4, sh=0.9)


# ---------------------------------------------------------------- Ink Ray

def ray_hide(p):
    """Black back with pale stars in rows; white below."""
    if p.z < -1.6:
        return 1.7
    star = wob(Vector((p.x, p.y, 0)), 0.22, 9)
    return 0.42 + (0.85 if star > 0.42 else 0.0) + 0.06 * wob(p, 0.5)


def SM_RayBody(k):
    def body(s):
        s.ball((96, 44, 24), (4, 0, 0), 22, 12)
        s.ball((44, 40, 18), (28, 0, -2), 16, 9)
        s.sweep(curve([(-20, 0, 2), (-44, 0, 2), (-56, 0, 1)], 7), [10, 6, 3.4], 10)
        for y in (-1, 1):
            s.ball((18, 10, 12), (32, y * 13, 6), 10, 7)          # eye humps
    flesh(k, body, 1500, 1.7, 5, sh=ray_hide)
    for y in (-1, 1):
        eye(k, (36, y * 17.6, 6.6), 3.2, (0.5, y * 0.9, 0.2), sh=1.0)
        k.ball((9, 4, 4), (24, y * 13, 10.6), 8, 5, mat="Slate", sh=0.3)            # breathing holes
        for i in range(5):                                        # gills under the belly
            k.sweep(curve([(16 - 6 * i, y * 6, -10.4), (14 - 6 * i, y * 10, -10.4), (16 - 6 * i, y * 14, -8.6)], 5), [0.4, 1.3, 0.4], 5, mat="Teal", sh=0.6)
    for i in range(8):
        spike(k, (6 - 8 * i, 0, 12 - 0.10 * i * i), (-0.8, 0, 1), 1.8, 5.5, (-1.5, 0, 0), 4, mat="Bone", sh=0.9)
    k.sweep(curve([(46, -12, -5), (50, 0, -6), (46, 12, -5)], 8), [1.4, 2, 1.4], 6, sh=0.6)


def SM_RayWing(k):
    # Right side: root at +Y, thick; the outer end at -Y, where the tip joins.
    def skin(u, v):
        a = math.tau * u
        y = 31 - 62 * v
        chord = lerp(50, 33, v ** 0.8)
        sweep_ = -8 * v
        thick = lerp(6.4, 2.9, v ** 0.7)
        x = math.cos(a)
        return (sweep_ + chord * x, y, thick * math.sin(a) * (1 - 0.25 * x) - 1.0 * v)
    _tube_sheet(k, skin, 28, 8, sh=ray_hide)
    for i in range(6):                                            # the rays of the fin show as low ridges
        x0, x1 = lerp(34, -40, i / 5), lerp(16, -34, i / 5)
        k.sweep([(x0, 28, 5.2), (lerp(x0, x1, 0.5) - 2, 0, 3.8), (x1 - 6, -29, 0.6)], [1.2, 0.8, 0.15], 4, sh=0.36)


def _tube_sheet(k, fn, nu, nv, **kw):
    """A closed skin round a changing outline, with both ends shut."""
    verts, faces = [], []
    for j in range(nv + 1):
        for i in range(nu):
            verts.append(tuple(fn(i / nu, j / nv)))
    for j in range(nv):
        for i in range(nu):
            n = (i + 1) % nu
            faces.append((j * nu + i, j * nu + n, (j + 1) * nu + n, (j + 1) * nu + i))
    faces.append(tuple(reversed(range(nu))))
    faces.append(tuple(range(nv * nu, (nv + 1) * nu)))
    kw.setdefault("ang", 80)
    k.put(verts, faces, **kw)


def SM_RayTip(k):
    def skin(u, v):
        a = math.tau * u
        chord = 32 * (1 - v ** 1.7) + 1.2
        x = math.cos(a)
        return (chord * x - 22 * v ** 1.5, 24 - 48 * v, lerp(3.0, 0.7, v) * math.sin(a) * (1 - 0.25 * x) + 2.2 * v * v)
    _tube_sheet(k, skin, 24, 9, sh=lambda p: ray_hide(p) * lerp(1.0, 0.6, smooth01((-p.y - 6) / 18)))


def SM_RayTail(k):
    k.sweep(curve([(37, 0, 0), (10, 0, 0.6), (-16, 0, 0), (-37, 0, 0)], 10), [3.8, 2.8, 2.0, 1.3], 8, sh=0.5)
    for i in range(9):
        spike(k, (30 - 7 * i, 0, 2.6 - 0.15 * i), (-0.9, 0, 1), 1.0, 3.2, (-1, 0, 0), 4, mat="Bone", sh=0.85)


def SM_RayHorn(k):
    k.sweep(curve([(-15, 0, 0), (0, 0, 1.6), (15, 0, -1.6)], 8), [4.2, 3.6, 1.4], 9, flat=0.55, twist=70, sh=lambda p: lerp(0.45, 1.3, smooth01((p.x - 4) / 10)))


# ---------------------------------------------------------------- Drowned Diver and Tide Cantor

def SM_DiverHarpoon(k):
    k.lathe([(1.6, -90), (1.9, -84), (1.5, -80), (1.5, 40), (2.2, 44), (2.4, 58), (1.3, 62)], 8, mat="Rust", sh=0.9)
    k.lathe([(1.2, 56), (1.0, 84), (0, 95)], 8, sh=1.0)
    for a in (0, 180):                                            # barbs that fold out
        m = RZ(a)
        k.put([(0.4, -0.7, 88), (0.4, 0.7, 88), (7.6, 0, 68), (1.2, -0.7, 74), (1.2, 0.7, 74), (5.8, 0, 66)],
              [(0, 1, 2), (0, 2, 3), (1, 4, 2), (3, 5, 4), (3, 2, 5), (4, 5, 2), (0, 3, 4, 1)], M=m, ang=15, sh=1.1)
    for z in (42, 47, 52):
        k.torus(2.4, 0.6, (0, 0, z), seg=10, sides=4, mat="Brass", sh=0.9)
    k.torus(3.4, 0.8, M=T(0, 0, -92) @ RX(90), seg=12, sides=5, mat="Brass")
    for i in range(12):                                           # linen on the grip
        k.torus(1.9, 0.62, (0, 0, -14 + 1.2 * i), seg=8, sides=4, mat="Linen", sh=0.7 + 0.2 * (i % 2))


def SM_DiverRope(k):
    for i in range(3):
        a = math.tau * i / 3
        k.sweep([(x, 0.75 * math.cos(a + x * 0.28), 0.75 * math.sin(a + x * 0.28)) for x in range(-50, 51, 4)], 0.75, 4, sh=0.7 + 0.15 * i)


def SM_DiverBody(k):
    """Canvas suit gone stiff, a breastplate with a bolted collar, lead weights and a belt."""
    folds = lambda p: 0.9 * math.sin(p.z * 0.42 + 1.6 * wob(p, 0.08, 1)) * smooth01((44 - p.z) / 12) + 0.5 * wob(p, 0.2, 2)

    def suit(s):
        s.ball((44, 56, 46), (0, 0, 42), 18, 12)
        s.ball((40, 48, 44), (0, 0, 20), 18, 12)
        for y in (-1, 1):
            s.ball((26, 24, 26), (0, y * 22, 54), 12, 8)
    flesh(k, suit, 1300, 2.0, 5, bump=folds, sh=lambda p: 0.72 + 0.16 * wob(p, 0.12, 4))
    k.lathe([(0, 46), (24, 47), (26, 51), (23, 60), (17, 67), (17, 72), (14, 74), (0, 74)], 24, M=SC(0.92, 1.06, 1), mat="Brass", sh=0.9)
    for i in range(12):
        a = math.radians(30 * i)
        k.rivet((23.0 * math.cos(a), 26.5 * math.sin(a), 52.5), (math.cos(a), math.sin(a), 0.5), 1.9, mat="Brass", sh=1.1)
    for y in (-1, 1):
        k.box((5, 13, 15), (21, y * 9, 36), 1.2, mat="Slate", sh=0.7)                 # lead on the chest
        k.sweep(curve([(18, y * 10, 47), (23.6, y * 9.6, 40), (22, y * 9, 28)], 6), 1.5, 5, section=[(1, 0), (0, 0.5), (-1, 0), (0, -0.5)], sh=0.5)
    k.lathe([(20, 9), (21.6, 11), (21.6, 15), (20, 17)], 20, M=SC(1.04, 1.18, 1), closed=False, mat="Leather", sh=0.55)
    k.box((4, 9, 8), (22.5, 0, 13), 1, mat="Brass", sh=0.95)
    for a in (40, 80, -40, -80, 130, -130, 180):
        k.box((5, 9, 9), M=RZ(a) @ T(24 if abs(a) > 60 and abs(a) < 120 else 22.4, 0, 11.5), c=1, mat="Slate", sh=0.62)
    k.sweep(curve([(-10, 8, 68), (-22, 10, 60), (-24, 6, 34), (-20, 14, 8)], 12), 2.2, 7, mat="Rust", sh=0.6)          # the cut air hose
    for x, y, z in ((14, -20, 60), (6, 24, 58), (-14, -18, 30)):
        k.barnacle((x, y, z), (x, y, 10), 3.6, mat="Bone", sh=0.85)


def SM_DiverHelm(k):
    k.lathe([(12, 0), (16.6, 1), (17, 5), (15, 7), (19.4, 14), (20.6, 23), (18.4, 32), (12, 40), (5, 43.4), (0, 44)], 26, sh=0.92)
    k.torus(16.4, 1.5, (0, 0, 4), seg=26, sides=5, sh=0.75)
    for i in range(8):
        k.rivet(polar(17.4, 45 * i + 22, 4), (*polar(1, 45 * i + 22)[:2], 0), 1.7, sh=1.1)

    def port(m, r):
        k.lathe([(r, -3), (r + 1.8, 0), (r + 1.8, 3), (r, 4.2), (r - 0.6, 3), (r - 0.6, -3)], 18, M=m, closed=True, sh=0.8)
        k.lathe([(0, 3.0), (r * 0.6, 2.6), (r - 0.4, 1.2)], 14, M=m, mat="Glass", sh=0.6)
        for x in (-r * 0.38, r * 0.38):
            k.sweep([(x, -r, 4), (x, 0, 5), (x, r, 4)], 0.6, 5, M=m, sh=0.95)
    port(T(18.6, 0, 22) @ XAXIS, 9)
    for s in (-1, 1):
        port(T(2, s * 19, 23) @ RX(-s * 90), 6)
    k.ball(4.6, (13.6, -3.0, 23.5), 8, 6, mat="Amber", sh=1.0)     # something looks out
    k.ball(4.6, (13.6, 3.2, 23.0), 8, 6, mat="Amber", sh=0.9)
    port(T(12, 0, 37.5) @ RY(38), 5)
    k.lathe([(3, 0), (3, 7), (4, 8), (4, 10), (0, 10.4)], 10, M=T(-15, 5, 32) @ RY(-62), sh=0.85)
    ribbon(k, [(-4, -12, 40), (-8, -20, 30), (-6, -22, 14)], [1.4, 3, 0.5], mat="Kelp")
    ribbon(k, [(4, 10, 41), (2, 19, 32), (6, 22, 20)], [1.2, 2.4, 0.5], mat="Kelp", sh=0.8)
    for a, z in ((150, 14), (205, 20), (230, 11)):
        k.barnacle(polar(20, a, z), (*polar(1, a)[:2], 0.1), 3, mat="Bone", sh=0.85)


def SM_CantorReed(k):
    """A staff of whale rib with a comb of pipes: the tide sings through it."""
    k.sweep(curve([(0, 3, -75), (0, -1, -40), (0, 2, 0), (0, -2, 34), (0, 3, 66)], 24), [1.8, 2.2, 2.5, 2.4, 1.8], 8, sh=lambda p: 0.78 + 0.12 * wob(p, 0.15))
    for i in range(6):                                            # pipes, longest in the middle
        y = -13 + 5.2 * i
        h = (22, 32, 40, 36, 27, 18)[i]
        k.lathe([(1.4, 0), (2.1, 1), (2.1, h), (1.3, h), (1.3, h - 4), (0, h - 4)], 9, (2.6, y, 28 - h * 0.15), sh=0.95)
    for z in (33, 45):
        k.box((3, 31, 2.4), (4.0, 0, z), 0.6, mat="Brass", sh=0.8)
    for i in range(4):
        k.torus(2.9, 0.7, (0, 0.8, -8 + 2 * i), seg=9, sides=4, mat="Linen", sh=0.7)
    for i, (y, l) in enumerate(((-15, 20), (-9, 26), (9, 24), (15, 17))):
        ribbon(k, [(1, y, 34), (2, y * 1.08, 34 - l * 0.5), (0, y, 34 - l)], [0.8, 1.6, 0.4], mat="Kelp", sh=0.9)
        k.ball((2.6, 2.6, 3.4), (0, y, 33 - l), 6, 5, mat="Bone")
    k.ball((6, 7, 8), (0, 3, 70), 9, 7, mat="Amber", sh=0.9)
    for i in range(4):
        spike(k, (0, 3, 66), (math.cos(i * 1.57), math.sin(i * 1.57), 1.6), 1.1, 11, (0, 0, 2), 4)


# ---------------------------------------------------------------- Version one: new legs, rebuilt soft parts

def SM_SiltlingThigh(k):
    flesh(k, lambda s: s.sweep(curve([(0, 0, -2), (1, 0, -11), (0, 0, -22)], 8), [5.4, 5.6, 4], 10), 260, 1.1, 3, bump=lambda p: 0.8 * wob(p, 0.4, 3),
          sh=lambda p: 0.75 + 0.2 * wob(p, 0.3))
    k.lathe([(4, -23), (5.4, -20.5), (4.4, -18), (3, -17)], 8, mat="Shell", sh=0.8, ang=60)
    spike(k, (4, 0, -9), (1, 0, 0.2), 1.6, 4.5, (0, 0, 0), 4, mat="Slate")


def SM_SiltlingShin(k):
    k.lathe([(2.4, -0.4), (4.2, -3), (3.0, -6)], 8, sh=0.8, ang=60)
    k.sweep(curve([(0, 0, -2), (2, 0, -12), (1.4, 0, -23), (-1, 0, -34)], 9), [3.4, 3.2, 2.2, 0.5], 7, sh=lambda p: lerp(0.45, 0.95, smooth01((p.z + 34) / 14)))
    for z in (-9, -15, -21):
        spike(k, (-1.4, 0, z), (-1, 0, -0.4), 1.2, 4.4, (0, 0, -0.6), 4)
    k.lathe([(3.3, -11), (3.9, -12.4), (3, -14)], 8, (1.8, 0, 0), mat="Silt", sh=0.8)


def SM_SiltlingBody(k):
    def hide(p):
        return 0.60 + 0.016 * p.z + 0.16 * wob(p, 0.16, 5)

    def body(s):
        s.ball((58, 44, 24), (-2, 0, 0), 20, 12)
        s.ball((26, 36, 20), (20, 0, 1), 14, 9)
        for y in (-1, 1):
            for x in (17, -17):
                s.ball((18, 17, 15), (x, y * 18, -2), 10, 7)
        s.ball((22, 26, 15), (-24, 0, 2), 12, 8)
    flesh(k, body, 1200, 1.7, 4, bump=lambda p: 1.0 * wob(p, 0.16, 3) + 0.6 * wob(p, 0.42, 7), sh=hide)
    # Wreckage it has rolled in: overlapping shards of shell and slate, a cog, a rib or two.
    for i, (x, half, n, mat) in enumerate(((18, 22, 3, "Shell"), (5, 26, 4, "Slate"), (-9, 24, 3, "Shell"), (-21, 18, 3, "Slate"))):
        for c in range(n):
            mid = (c - (n - 1) / 2) * 2.25 / n
            wide, slide, tilt = 1.25 / n, k.rng.uniform(-3, 3), k.rng.uniform(0.12, 0.34)

            def plate(u, v, x=x, half=half, mid=mid, wide=wide, slide=slide, tilt=tilt):
                a = mid + (u * 2 - 1) * wide * (1 - 0.45 * v ** 3)
                lift = 1 + tilt * v
                return (x + 8 + slide - (19 - 5 * (u * 2 - 1) ** 2) * v - 7 * (1 - math.cos(a)),
                        half * math.sin(a) * lift, 14.6 * math.cos(a) ** 0.8 * lift - 1.0 - 0.07 * abs(x))
            k.sheet(plate, 5, 3, t=2.2, mat=mat if (c + i) % 4 else "Silt", sh=k.rng.uniform(0.7, 1.1), ang=35)
    k.gear(8, 8, 2.6, M=T(-6, 11, 16) @ RX(-30), mat="Brass", spokes=3)
    for i in range(4):
        spike(k, (-18 - 3 * i, -9 + 6 * i, 9), (-1, 0, 0.9), 1.8, 11, (-3, 0, 2), 4, mat="Bone", sh=0.8)
    for x, y, s in ((28, 0, 3.2), (24.6, -9, 2.3), (24.6, 9, 2.3), (20, -15, 1.7), (20, 15, 1.7)):
        eye(k, (x, y, 7.6), s, (1, y * 0.05, 0.3), mat="Teal", sh=1.0)
    for s in (-1, 1):
        k.sweep(curve([(-28, s * 6, 2), (-35, s * 10, 6), (-38, s * 8, 12)], 6), [3, 2, 0.6], 6, mat="Shell")
        for i in range(3):                                        # dripping silt
            k.sweep(curve([(10 - 12 * i, s * 20, -6), (10 - 12 * i, s * 21, -11), (9 - 12 * i, s * 20, -15 - i % 2)], 5), [2.4, 1.4, 0.4], 5, sh=0.7)


def SM_UsherThigh(k):
    k.lathe([(0, 0), (8, -1), (9.6, -5), (9, -10), (7, -13)], 14, sh=0.95)
    k.lathe([(6, -10), (7.4, -14), (8.2, -24), (7, -36), (5, -40)], 14, lobe=lambda a, t: 1 + 0.03 * math.cos(a * 7), sh=lambda p: 0.75 + 0.2 * smooth01((p.z + 40) / 26))
    for z in (-15, -36):
        k.ring(8.4 if z < -20 else 8.9, 2, 2.4, (0, 0, z), 16, c=0.5, sh=0.6)
    for s in (-1, 1):
        k.lathe([(5.6, 0), (6, 1.6), (4, 3), (0, 3.4)], 12, M=T(0, s * 5.4, -42) @ RX(-s * 90), sh=0.9)
        k.box((3, 1.6, 24), (0, s * 8.4, -26), 0.5, sh=0.7)
    for a in (50, 130, 230, 310):
        k.rivet(polar(8.8, a, -20), (*polar(1, a)[:2], 0), 1.1, sh=1.1)


def SM_UsherShin(k):
    k.lathe([(0, 1), (6.4, 0), (7.4, -4), (6, -8)], 14, sh=0.95)
    k.lathe([(5, -6), (7.2, -12), (6.6, -24), (5, -35), (6, -38)], 14, M=T(0.6, 0, 0), sh=lambda p: 0.7 + 0.25 * smooth01((p.z + 38) / 26))
    k.sheet(lambda u, v: (7.8 * math.cos(lerp(-1.1, 1.1, u)) + 1.4, 8.6 * math.sin(lerp(-1.1, 1.1, u)), lerp(-5, -34, v) + 3 * math.cos(u * 6.3) * (1 - v)), 8, 5, t=1.4, sh=1.0)   # greave
    k.box((29, 17, 7), (5, 0, -42), 2.4, taper=(0.72, 0.8), sh=0.82)       # sabaton
    for i in range(3):
        k.sheet(lambda u, v, i=i: (4 + 4.4 * i + 5 * v, 9 * math.sin(lerp(-1.2, 1.2, u)), -45 + (8.6 - 1.4 * i) * math.cos(lerp(-1.2, 1.2, u))), 6, 1, t=1.2, sh=0.95 - 0.1 * i)
    k.torus(7.0, 1.2, (0.6, 0, -35.5), seg=14, sides=5, sh=0.55)


def SM_HeronThigh(k):
    k.lathe([(0, 0), (5.6, -1), (6.4, -5), (5.4, -11), (3, -17)], 12, sh=0.95)
    k.lathe([(2.6, -14), (2.1, -48)], 9, sh=0.85)
    k.tube(0.9, 36, (-3.6, 0, -50), seg=6, sh=0.7)
    k.tube(0.9, 30, (3.2, 0, -46), seg=6, mat="Glass", sh=0.8)
    for z in (-22, -34):
        k.box((9, 2.4, 1.6), (-0.4, 0, z), 0.4, sh=0.75)
    k.lathe([(3, -4.6), (4.6, -3), (4.6, 3), (3, 4.6)], 12, M=T(0, 0, -50) @ RX(90), sh=0.95)


def SM_HeronShin(k):
    k.lathe([(2.6, -3.8), (3.8, -2.6), (3.8, 2.6), (2.6, 3.8)], 12, M=T(0, 0, -3.8) @ RX(90), sh=0.8)
    k.lathe([(2.0, -4), (1.6, -44)], 9, sh=0.9)
    for z in (-14, -26, -36):
        k.lathe([(1.8, -1.4), (2.8, 0), (1.8, 1.4)], 9, (0, 0, z), sh=0.8)
    k.lathe([(1.8, -40), (3.4, -44), (2.8, -49)], 10)
    for a, l in ((0, 15), (52, 12), (-52, 12), (180, 7)):
        k.sweep(curve([(0.6, 0, -46), (l * 0.5, 0, -50), (l * 0.8, 0, -53.4), (l, 0, -55.6)], 7), [1.9, 1.5, 1.2, 0.3], 6, M=RZ(a))
        k.torus(1.8, 0.5, M=RZ(a) @ T(l * 0.55, 0, -50.6) @ RY(60), seg=8, sides=4, sh=0.7)


def SM_MeridianThigh(k):
    # A girder leg: two rails with cross braces, a big hub at the top, a graduated piston beside it.
    for s in (-1, 1):
        k.sweep([(0, s * 15, -6), (0, s * 13, -60), (0, s * 9, -114)], 4, section=[(1.2, 0.8), (-1.2, 0.8), (-1.2, -0.8), (1.2, -0.8)], sh=0.85)
        k.lathe([(19, 0), (21, 2), (20, 5), (8, 7), (0, 7)], 22, M=T(0, s * 15, -20) @ RX(-s * 90), sh=0.95)
        k.ticks(17, 18, (1, 1, 3.4), M=T(0, s * 20.5, -20) @ RX(-s * 90), sh=0.5)
        k.lathe([(9, 0), (10, 2), (9, 4), (0, 5)], 16, M=T(0, s * 10, -114) @ RX(-s * 90), sh=0.95)
    for i in range(4):
        z = -44 - 17 * i
        w = lerp(13, 9.6, i / 3)
        k.sweep([(0, -w, z), (0, w, z - 13)], 1.7, 6, sh=0.7)
        k.sweep([(0, w, z), (0, -w, z - 13)], 1.7, 6, sh=0.78)
    k.tube(5.4, 40, (13, 0, -66), seg=12, c=1, sh=0.8)
    k.tube(2.6, 52, (13, 0, -112), seg=10, mat="Steel", sh=1.0)
    k.lathe([(4, 0), (5, 2), (4, 4)], 12, (13, 0, -28), sh=0.7)
    k.tube(9, 34, M=T(0, -17, -20) @ RX(-90), seg=16, sh=0.6)


def SM_MeridianShin(k):
    k.tube(8, 26, M=T(0, -13, -8) @ RX(-90), seg=16, c=1.5, sh=0.8)
    k.lathe([(10, -10), (12.6, -16), (11, -40), (7.6, -92), (9, -100)], 16, lobe=lambda a, t: 1 + 0.04 * math.cos(a * 8), sh=lambda p: 0.7 + 0.28 * smooth01((p.z + 100) / 60))
    for z, r in ((-24, 13.2), (-52, 11.4), (-80, 9.8)):
        k.ring(r, 2.4, 4, (0, 0, z), 20, c=0.8, sh=0.6)
        for i in range(6):
            k.rivet(polar(r, 60 * i, z), (*polar(1, 60 * i)[:2], 0), 1.6, sh=1.1)
    for i in range(12):
        k.box((1, 5 if i % 3 else 8, 1), (11.6 - 0.05 * i, 0, -28 - 5 * i), 0, mat="Slate", sh=0.4)      # scale of degrees
    k.lathe([(8, -98), (13, -104), (12, -112)], 18, sh=0.9)
    for a in (0, 120, 240):                                     # three-toed foot, like a stand
        m = RZ(a)
        k.sweep(curve([(4, 0, -104), (18, 0, -112), (27, 0, -128)], 8), [5.6, 5, 3.6], 8, M=m, sh=0.9)
        k.lathe([(8, 0), (8.6, 2), (6, 6), (0, 7)], 14, M=m @ T(27, 0, -136), sh=0.85)
        k.sweep([(8, 0, -92), (21, 0, -116)], 1.6, 6, M=m, mat="Steel", sh=0.9)


def SM_AnglerBody(k):
    """A deep-sea fish that is mostly mouth: loose skin over bone, a lit gullet, long glass teeth."""
    def hide(p):
        return 0.50 + 0.38 * smooth01((8 - p.z) / 40) + 0.13 * wob(p, 0.12, 4) + 0.06 * wob(p, 0.45, 2)

    def body(s):
        s.ball((74, 54, 56), (4, 0, 2), 24, 14)
        s.ball((52, 58, 34), (26, 0, -14), 20, 10)             # the jaw is a scoop
        s.ball((44, 46, 30), (24, 0, 16), 18, 10)              # brow
        s.sweep(curve([(-16, 0, 3), (-38, 0, 5), (-56, 0, 4)], 8), [19, 10, 5.4], 12, flat=0.7)
        for y in (-1, 1):
            s.ball((20, 12, 16), (32, y * 23, 15), 10, 7)
            s.sweep(curve([(44, y * 12, 22), (30, y * 26, 23), (12, y * 25, 20)], 7), [3, 5, 3], 7)
    flesh(k, body, 2600, 2.0, 4, bump=lambda p: 1.2 * wob(p, 0.10, 2) + 0.7 * wob(p, 0.3, 6)
          + 0.9 * math.sin(p.x * 0.5 + 0.12 * p.z) * smooth01((6 - p.x) / 20), sh=hide)
    # The mouth: a dark ring of gum, then light from deep inside.
    ring = [Vector((47 - 6 * math.sin(a) + 3 * math.cos(2 * a), 25 * math.cos(a), 18.5 * math.sin(a) - 1)) for a in [math.tau * i / 28 for i in range(28)]]
    gum = [p * (1 + 0.035 * wob(p, 0.17, 3)) for p in ring]
    k.sweep(gum + [gum[0]], [2.2 + 0.9 * abs(wob(p, 0.2, 8)) for p in gum] + [2.2 + 0.9 * abs(wob(gum[0], 0.2, 8))], 7, sh=0.42)
    k.lathe([(24, 0), (22, -5), (13, -13), (0, -17)], 24, M=T(47.5, 0, -1) @ XAXIS @ SC(0.72, 1, 1), mat="Teal", sh=lambda p: 0.55 - 0.35 * smooth01((40 - p.x) / 10))
    k.ball((10, 25, 17), (35, 0, -2), 12, 8, mat="Amber", sh=0.9)
    for i in range(26):
        a = math.tau * i / 26 + 0.09
        p = Vector((49 - 6 * math.sin(a) + 3 * math.cos(2 * a), 24 * math.cos(a), 17.5 * math.sin(a) - 1))
        l = (15, 7, 11, 6)[i % 4] * (1.15 if math.sin(a) < 0 else 0.9)
        spike(k, p, (0.35, -math.cos(a) * 0.55, -math.sin(a)), 1.7, l, (-2.5, 0, 0), 5, mat="Bone", sh=1.05)
    for y in (-1, 1):
        eye(k, (36, y * 28.5, 15), 5.0, (0.55, y * 0.85, 0.12), sh=1.0)
        for i in range(4):                                      # gill cover and slits
            x = 6 - 7 * i
            k.sweep(curve([(x + 3, y * (25.5 - 2.6 * i), 15), (x - 4, y * (28.6 - 3.0 * i), 0), (x + 2, y * (25 - 2.2 * i), -16)], 8), [0.7, 2.3, 0.7], 6, sh=0.62, mat="Teal" if i % 2 else None)
        for i in range(6):                                      # lights along the side
            k.ball((2.6, 1.6, 2.6), (16 - 11 * i, y * (27.4 - 1.05 * i - 0.55 * i * i), -11 + 2.2 * i), 7, 4, mat="Amber", sh=1.0)
    # Back fin: bent bones with torn skin.
    tips = [((20 - 11 * i, 0, 25 - 0.55 * i * i), (8 - 12 * i, 0, 36 - 1.5 * i - 0.35 * i * i)) for i in range(6)]
    for a, b in tips:
        spike(k, a, Vector(b) - Vector(a), 1.8, (Vector(b) - Vector(a)).length * 1.05, (-2, 0, 0), 5, mat="Bone", sh=0.85)

    def sail(u, v):
        i = min(4, int(u * 5))
        f = u * 5 - i
        low = Vector(tips[i][0]).lerp(Vector(tips[i + 1][0]), f)
        high = Vector(tips[i][1]).lerp(Vector(tips[i + 1][1]), f)
        return low.lerp(high, v * (0.92 - 0.34 * math.sin(f * math.pi)))
    k.sheet(sail, 20, 3, t=0.7, mat="Teal", sh=lambda p: 0.35 + 0.02 * max(0, p.z - 14))


def SM_SwellcapStem(k):
    def body(s):
        s.lathe([(12, 0), (20, 3), (23, 12), (21, 22), (16, 33), (15, 42), (17, 52), (0, 52)], 24)
        for a in (70, 135, 200, 265, 310):
            s.sweep(curve([polar(16, a, 12), polar(24, a, 5), polar(27, a + 8, 1)], 6), [5, 3.4, 1.4], 7)
    folds = lambda p: 0.75 * math.cos(math.atan2(p.y, p.x) * 13 + p.z * 0.06) * smooth01(p.z / 14) + 0.7 * wob(p, 0.2, 3)
    flesh(k, body, 1300, 1.5, 3, bump=folds, sh=lambda p: 0.55 + 0.4 * smooth01(p.z / 38) + 0.10 * wob(p, 0.3, 1))
    k.sheet(lambda u, v: ((15 + 9.4 * v) * math.cos(u * math.tau), (15 + 9.4 * v) * math.sin(u * math.tau),
                          43 - 9 * v ** 1.6 - 5 * abs(math.sin(u * math.tau * 4.5)) * v), 48, 4, t=0.9, wrap=True, sh=lambda p: 0.7 + 0.03 * (p.z - 34))
    # No mouth, only a spread of sunken eyes.
    for a, z, r in ((-40, 21, 2.0), (-17, 25.4, 2.7), (15, 24, 3.4), (42, 19, 1.8)):
        p = Vector(polar(20.4 - (z - 18) * 0.32, a, z))
        eye(k, p, r, (*polar(1, a)[:2], 0.1), sh=1.0)


def SM_SwellcapCap(k):
    """A cap about to burst: swollen between dark veins, blistered, wet, with ragged gills underneath."""
    blisters = [(0, 0, 12), (23, 15, 9), (24, 88, 10), (25, 160, 8), (22, 232, 10), (26, 300, 9), (39, 52, 6), (40, 122, 8), (40, 196, 6), (39, 262, 7), (40, 338, 8)]
    dome = lambda r: 47 * math.sqrt(max(0.0, 1 - (r / 53) ** 2.2))

    def body(s):
        s.lathe([(0, 4), (32, 4), (45, 0), (51, 3), (50, 10), (45, 21), (35, 34), (21, 43.5), (8, 47), (0, 47.6)], 40)
        for r, a, size in blisters:
            s.ball((size * 2.1, size * 2.1, size * 1.7), polar(r * 0.97, a, dome(r) - 1.5), 10, 7)

    def veins(p):
        a, r = math.atan2(p.y, p.x), math.hypot(p.x, p.y)
        return abs(math.sin(a * 4 + 1.5 * wob(p, 0.042, 4))) if r > 6 else 1.0
    flesh(k, body, 3000, 1.9, 2, bump=lambda p: (1.6 * smooth01(veins(p) * 1.7) - 1.2) * smooth01(p.z / 8) + 0.5 * wob(p, 0.3, 2),
          sh=lambda p: (0.26 + 0.62 * smooth01(veins(p) * 1.8)) * lerp(0.7, 1.05, smooth01((p.z - 4) / 30)))
    for r, a, size in blisters:                                 # lit yolk showing through each blister
        p = Vector(polar(r * 1.0, a, dome(r) + size * 0.36))
        n = Vector((*polar(r * 0.9 + 0.01, a)[:2], 42))
        k.ball((size * 1.25, size * 1.25, size * 0.95), tuple(p), 11, 7, mat="Amber", sh=lambda q, p=p, s=size: 0.55 + 0.45 * smooth01((q - p).length / s * 1.4))
        k.torus(size * 0.66, size * 0.13, M=aim(n, p - n.normalized() * size * 0.05), seg=12, sides=5, sh=0.3)
    for i in range(36):
        a = 10 * i
        k.put([(*polar(17, a - 0.8)[:2], 5), (*polar(17, a + 0.8)[:2], 5), (*polar(48, a + 0.5)[:2], 4), (*polar(48, a - 0.5)[:2], 4),
               (*polar(20, a)[:2], -1.5), (*polar(43, a + k.rng.uniform(-1, 1))[:2], k.rng.uniform(-5, -2))],
              [(0, 1, 4), (1, 2, 5, 4), (2, 3, 5), (3, 0, 4, 5), (0, 3, 2, 1)], mat="Shell", sh=0.62, ang=20)
    for i in range(16):                                         # torn hem and drips
        a = 22.5 * i + k.rng.uniform(-6, 6)
        l = k.rng.uniform(3, 10)
        k.sweep(curve([polar(49, a, 3), polar(50.6, a, 1 - l * 0.5), polar(49.6, a + 1, 1 - l)], 5), [2.6, 1.5, 0.5], 6, sh=0.6)


# ---------------------------------------------------------------- The Lampwright

def SM_LampwrightLamp(k):
    """Hung by the top. A lighthouse lens in a cage of iron, too heavy for anyone else."""
    k.torus(8, 2.4, M=T(0, 0, -8) @ RX(90), seg=16, sides=7, mat="Rust", sh=0.8)
    k.lathe([(0, -14), (9, -15), (12, -19), (27, -25), (37, -30), (39, -33), (34, -36), (0, -36)], 24, mat="Brass", sh=lambda p: 0.75 + 0.2 * smooth01((p.z + 36) / 20))
    for i in range(8):
        k.box((13, 2, 5), M=RZ(45 * i) @ T(25, 0, -26) @ RY(27), c=0.6, mat="Brass", sh=0.6)
    prof = []
    for i in range(9):                                          # stepped rings of the lens
        z = -38 - 7.2 * i
        r = 25 + 5.5 * math.sin(math.pi * (i + 0.5) / 9)
        prof += [(r - 3, z), (r + 1.2, z - 3), (r - 2, z - 6.4)]
    k.lathe([(0, -37)] + prof + [(0, -103)], 24, sh=lambda p: 0.7 + 0.3 * math.sin(p.z * 0.87) ** 2, ang=20)
    for i in range(6):
        k.sweep(curve([polar(33, 60 * i, -34), polar(39.5, 60 * i, -52), polar(40.5, 60 * i, -72), polar(38, 60 * i, -92), polar(30, 60 * i, -106)], 12), 2.0, 6, mat="Rust", sh=0.85)
    for z, r in ((-52, 40.4), (-88, 39.6)):
        k.torus(r, 1.8, (0, 0, z), seg=30, sides=6, mat="Rust", sh=0.7)
        for i in range(6):
            k.rivet(polar(r + 1.4, 60 * i, z), (*polar(1, 60 * i)[:2], 0), 2, mat="Brass", sh=1.1)
    k.lathe([(0, -102), (31, -103), (34, -107), (27, -112), (12, -116), (6, -120), (0, -121)], 24, mat="Brass", sh=0.8)
    for i in range(5):
        a = 72 * i + 20
        k.sweep(curve([polar(33, a, -106), polar(35, a, -112), polar(34, a, -119)], 5), [1.8, 1.4, 0.3], 6, mat="Bone", sh=0.9)      # wax


def SM_LampwrightLink(k):
    path = []
    for i in range(17):
        a = math.tau * i / 16
        path.append((0, 6.6 * math.copysign(abs(math.sin(a)) ** 0.8, math.sin(a)), -17 + 13.6 * math.copysign(abs(math.cos(a)) ** 0.7, math.cos(a))))
    k.sweep(path, 3.2, 8, sh=lambda p: 0.7 + 0.2 * wob(p, 0.3))


def SM_LampwrightPost(k):
    k.lathe([(0, 0), (30, 0), (32, 4), (24, 9), (11, 13), (9, 18)], 18, sh=0.8)
    for i in range(4):
        m = RZ(90 * i + 45)
        k.sweep(curve([(8, 0, 34), (24, 0, 22), (36, 0, 3)], 8), [3, 3.4, 4.4], 7, M=m, sh=0.85)
        k.lathe([(5, 0), (5.4, 2), (3, 4), (0, 4.4)], 10, M=m @ T(36, 0, 0), sh=0.7)
    k.lathe([(7, 14), (6, 20), (5, 60), (5, 112), (7, 116)], 12, lobe=lambda a, t: 1 + 0.07 * math.cos(a * 6), sh=lambda p: 0.7 + 0.25 * smooth01(p.z / 110))
    for z in (40, 74, 104):
        k.lathe([(5, z - 3), (7.6, z), (5, z + 3)], 12, sh=0.65)
    k.lathe([(6, 114), (17, 118), (18, 121), (14, 123), (0, 123)], 18, sh=0.9)
    k.lathe([(0, 122), (10, 123), (13.4, 132), (12, 144), (6, 152), (0, 153)], 18, mat="Amber", sh=0.95)
    for i in range(6):
        k.sweep(curve([polar(14, 60 * i, 121), polar(16.6, 60 * i, 134), polar(13.4, 60 * i, 150), polar(4, 60 * i, 158)], 8), 1.3, 6, sh=0.85)
    k.lathe([(15, 150), (16, 152), (8, 159), (4, 162), (5, 166), (0, 170)], 16, sh=0.9)


def SM_LampwrightBody(k):
    """A giant's back and coat: sloping shoulders, layered hide, straps with tools and candle ends."""
    def coat_(s):
        s.ball((92, 120, 90), (0, 0, 104), 24, 14)
        s.ball((84, 104, 90), (4, 0, 62), 22, 12)
        s.ball((80, 96, 60), (2, 0, 30), 20, 10)
        s.ball((66, 84, 50), (-16, 0, 130), 18, 10)            # hump
        for y in (-1, 1):
            s.ball((56, 50, 60), (0, y * 56, 120), 16, 10)
    folds = lambda p: 2.0 * math.sin(math.atan2(p.y, p.x) * 11 + 0.05 * p.z + 1.5 * wob(p, 0.03, 2)) * smooth01((86 - p.z) / 40) + 1.2 * wob(p, 0.08, 5)
    flesh(k, coat_, 3600, 3.2, 4, bump=folds, sh=lambda p: 0.66 + 0.2 * wob(p, 0.05, 3) + 0.10 * smooth01((p.z - 60) / 80))
    for lay in range(3):                                        # skirts of hide, torn at the hem
        r, z, l = 41 + 5 * lay, 58 - 14 * lay, 34
        k.sheet(lambda u, v, r=r, z=z, l=l, lay=lay: ((r + 9 * v + 2.2 * math.sin(u * math.tau * 9 + lay) * v) * math.cos(u * math.tau) * 0.98,
                                                      (r + 9 * v + 2.2 * math.sin(u * math.tau * 9 + lay) * v) * math.sin(u * math.tau) * 1.18,
                                                      z - l * v - 6 * abs(math.sin(u * math.tau * 6.5 + lay)) * v), 54, 4, t=1.6, wrap=True, sh=0.62 + 0.14 * lay)
    k.sweep(curve([(34, -50, 146), (48, -10, 110), (44, 34, 66), (20, 56, 48)], 16), 5, section=[(0.3, 1), (-0.3, 1), (-0.3, -1), (0.3, -1)], sh=0.42)
    k.sweep(curve([(-30, -52, 146), (-52, -10, 112), (-46, 34, 66), (-20, 56, 48)], 16), 5, section=[(0.3, 1), (-0.3, 1), (-0.3, -1), (0.3, -1)], sh=0.42)
    k.torus(48, 4, M=T(0, 0, 56) @ SC(0.98, 1.14, 1), seg=36, sides=6, sh=0.4)
    k.box((8, 22, 18), (50, 0, 56), 2, mat="Brass", sh=0.9)
    for i, a in enumerate((-60, -36, 34, 58, 84, -84)):         # wick knives, oil flasks, candle ends
        p = Vector((*polar(51, a)[:2], 50))
        p.y *= 1.12
        if i % 2:
            k.lathe([(0, 0), (7, -2), (8, -9), (8, -20), (0, -24)], 12, tuple(p), mat="Glass", sh=0.6)
            k.lathe([(3, 4), (3.4, 0), (3, -2)], 8, tuple(p), mat="Brass")
        else:
            k.sweep([p, p + Vector((1, 0, -14)), p + Vector((3, 0, -30))], [2.4, 3.6, 0.4], 5, mat="Steel", flat=0.35)
    for i in range(13):                                         # wax and dead candles over the shoulders
        s = -1 if i % 2 else 1
        x, y = k.rng.uniform(-26, 20), s * k.rng.uniform(34, 72)
        z = 150 - 0.0055 * (abs(y) - 30) ** 2 * 2.0 - abs(x) * 0.12
        h = k.rng.uniform(8, 20)
        k.lathe([(5, -8), (4.6, 0), (3.6, h), (2.4, h + 1), (0, h)], 9, (x, y, z), mat="Bone", sh=0.95)
        k.sweep(curve([(x + 3.4, y + s * 2, z + h * 0.6), (x + 5, y + s * 4, z), (x + 5, y + s * 6, z - 12)], 6), [1.6, 1.8, 0.5], 6, mat="Bone", sh=0.85)
        if i % 3 == 0:
            k.lathe([(0, 0), (1.9, 2.6), (0, 9)], 7, (x, y, z + h), mat="Amber", sh=1.0)
    for y in (-1, 1):
        k.lathe([(27, -3), (29, 2), (22, 12), (10, 18), (0, 19)], 20, M=T(2, y * 62, 134) @ RX(-y * 36), mat="Rust", sh=0.85)


def SM_LampwrightHead(k):
    """An iron lantern worn as a hood. The face inside is only shapes in the light."""
    k.lathe([(0, 0), (18, 0), (24, 4), (22, 9), (26, 13)], 8, spin=22.5, sh=0.6, ang=30)
    for i in range(8):
        a = 45 * i + 22.5
        k.sweep([polar(27, a, 12), polar(28, a, 34), polar(25, a, 53)], 2.4, 6, mat="Rust", sh=0.85)
    for i in range(1, 8):                                       # panes: open at the front only
        a = 45 * i
        k.box((1, 19, 36), M=RZ(a) @ T(25, 0, 33), c=0, mat="Glass" if i % 2 else "Rust", sh=0.5)
    k.lathe([(0, 10), (15, 11), (17, 24), (15, 40), (0, 46)], 14, mat="Amber", sh=lambda p: 0.55 + 0.45 * smooth01((p.x + 4) / 14))
    # Brow, cheeks and jaw as dark cut-outs before the flame.
    k.box((4, 25, 5), (17, 0, 38), 1.4, mat="Slate", sh=0.3, M=RY(0))
    for y in (-1, 1):
        k.ball((5, 7.5, 8), (17, y * 6.4, 31), 10, 7, mat="Slate", sh=0.15)
        k.ball(2.2, (19.4, y * 6.2, 31), 7, 5, mat="Amber", sh=1.0)
        k.sweep(curve([(17, y * 11, 36), (18, y * 10, 24), (18, y * 4, 14)], 7), [2.6, 2.4, 1.6], 6, mat="Slate", sh=0.3)
    k.box((4, 3.6, 10), (19, 0, 27), 1.2, taper=(0.6, 0.6), mat="Slate", sh=0.35)
    for i in range(6):
        k.box((3, 1.5, 6), (18.6, -6 + 2.4 * i, 18.6), 0.4, mat="Slate", sh=0.35)
    k.lathe([(30, 50), (32, 53), (27, 58), (14, 68), (8, 72), (0, 73)], 8, spin=22.5, mat="Brass", sh=0.85, ang=30)
    k.torus(5, 1.7, M=T(0, 0, 76) @ RX(90), seg=12, sides=6, mat="Rust")
    for i in range(9):
        a = 40 * i + 8
        k.sweep(curve([polar(29, a, 52), polar(31.5, a, 46), polar(30.6, a, 40 - 6 * (i % 3))], 6), [2.4, 1.8, 0.4], 6, mat="Bone", sh=0.95)


# ---------------------------------------------------------------- Mother Nacre

def SM_NacreShell(k):
    """A coiled shell of three whorls, ribbed and banded, the mouth low and forward. Barnacles, thorns, and a chain that has grown in."""
    turns, seg, ring, straight, slim, deep = 3.0, 132, 22, 0.955, 0.43, 0.56

    def centre(t):
        """Middle of the tube, its reach from the hub, the way out from the hub and the way it grows."""
        s = min(t, straight) / straight
        a = math.radians(-58) - math.tau * turns * (1 - s)
        r = 100 * 0.5 ** (turns * (1 - s))
        out, on = Vector((math.cos(a), 0, math.sin(a))), Vector((-math.sin(a), 0, math.cos(a)))
        c = out * r
        if t > straight:
            c += on * 62 * (t - straight) / (1 - straight) - Vector((0, 0, 1)) * 10 * ((t - straight) / (1 - straight)) ** 2
        return c, r, out, on

    shades, verts, faces = {}, [], []
    for j in range(seg + 1):
        v = j / seg
        c, r, out, _ = centre(v)
        ridge = math.cos(v * 44 * math.tau)
        grow = 1 + 0.22 * max(0.0, (v - straight) / (1 - straight)) ** 1.5         # the mouth flares
        for i in range(ring):
            b = math.tau * i / ring
            keel = 1 + 0.13 * max(0, math.cos(b)) ** 8
            rib = (1 + 0.05 * ridge * (0.35 + 0.65 * abs(math.sin(b)))) * grow
            p = c + out * r * slim * math.cos(b) * rib * keel + Vector((0, r * deep * math.sin(b) * rib, 0))
            flame = wob(Vector((v * 60, math.sin(b) * 1.4, 0)), 0.3, 2) + 0.35 * math.cos(b * 3 + v * 40)
            tone = 0.40 if flame > 0.22 else 0.95
            shades[tuple(round(x, 2) for x in p)] = tone * (0.80 + 0.20 * ridge) * (0.88 + 0.12 * wob(p, 0.11, 1))
            verts.append(tuple(p))
    for j in range(seg):
        for i in range(ring):
            n = (i + 1) % ring
            faces.append((j * ring + i, j * ring + n, (j + 1) * ring + n, (j + 1) * ring + i))
    faces.append(tuple(reversed(range(ring))))
    k.put(verts, faces, sh=lambda p: shades.get(tuple(round(x, 2) for x in p), 0.8), ang=70)
    # The lip: thick, and pearl inside.
    c, r, out, on = centre(1.0)
    side = Vector((0, 1, 0))
    k.sweep([c + (out * slim * math.cos(math.tau * i / 32) + side * deep * math.sin(math.tau * i / 32)) * r * 1.22 for i in range(33)], 6, 8, sh=0.95, mat="Bone")
    k.sheet(lambda u, v: c + (out * slim * math.cos(u * math.tau) + side * deep * math.sin(u * math.tau)) * r * 1.2 * (1 - v) + on * (1 - 34 * math.sin(v * 1.57)),
            24, 4, t=1.0, wrap=True, mat="Bone", sh=0.45)
    for i in range(22):                                         # thorns along the keel, longest on the last whorl
        c2, r2, o2, on2 = centre(0.60 + 0.34 * i / 22)
        spike(k, c2 + o2 * r2 * slim * 1.05, o2 - on2 * 0.35, r2 * 0.075, r2 * 0.24, -on2 * r2 * 0.05, 6, mat="Bone", sh=0.9)
    for i in range(34):
        c2, r2, o2, _ = centre(k.rng.uniform(0.62, 0.95))
        b = k.rng.choice((-1, 1)) * k.rng.uniform(0.5, 1.6)
        n = o2 * math.cos(b) + side * math.sin(b)
        k.barnacle(c2 + (o2 * math.cos(b) * slim + side * math.sin(b) * deep) * r2 * 0.99, n, k.rng.uniform(4.5, 9), mat="Bone", sh=k.rng.uniform(0.7, 1.0))
    # One chain, laid over the shell from side to side behind the mouth.
    c2, r2, o2, _ = centre(0.80)
    pts = [c2 + (o2 * math.cos(b) * slim * 1.16 + side * math.sin(b) * deep * 1.1) * r2 for b in [-1.75 + 3.5 * j / 17 for j in range(18)]]
    for j in range(17):
        d = pts[j + 1] - pts[j]
        k.torus(d.length * 0.62, 2.1, M=aim(d, (pts[j] + pts[j + 1]) / 2) @ RZ(90 * (j % 2)) @ RX(90) @ SC(0.62, 1.0, 1), seg=10, sides=5, mat="Rust", sh=0.8)
    for t, b, l in ((0.74, 1.0, 60), (0.78, -0.9, 66), (0.86, 1.2, 50), (0.70, -1.2, 54), (0.90, -1.1, 46)):
        c2, r2, o2, _ = centre(t)
        p = c2 + (o2 * math.cos(b) * slim + side * math.sin(b) * deep) * r2 * 1.02
        y = math.copysign(1, b)
        ribbon(k, [p, p + Vector((-4, y * 9, -l * 0.4)), p + Vector((2, y * 8, -l))], [5, 8, 1], 0.12, 8, 1.5, mat="Kelp", sh=0.95)
    # The hips under the shell that carry six legs, given in the finished size (roots at 60, 2, -56 x, 78 y, -92 z).
    lo, hi = k.bounds()
    to_raw = T(*((lo + hi) / 2)) @ SC((hi.x - lo.x) / 310, (hi.y - lo.y) / 190, (hi.z - lo.z) / 290)

    def hips(s):
        s.ball((210, 130, 62), (8, 0, -92), 24, 12)
        for y_ in (-1, 1):
            for x_ in (60, 2, -56):
                s.ball((44, 46, 44), (x_, y_ * 68, -92), 12, 8)
                s.sweep([(x_, y_ * 20, -92), (x_, y_ * 68, -92)], 20, 10)
    flesh(k, hips, 2000, 3.4, 3, bump=lambda p: 1.6 * wob(p, 0.06, 3) + 0.8 * wob(p, 0.2, 7), sh=lambda p: 0.62 + 0.2 * wob(p, 0.05, 4), M=to_raw)


def wetskin(p):
    spot = wob(p, 0.09, 6)
    return 0.62 + (0.34 if spot > 0.3 else 0.0) + 0.12 * wob(p, 0.3, 2) + 0.12 * smooth01(p.z / 60)


def SM_NacreHood(k):
    def body(s):
        s.ball((96, 120, 78), (-8, 0, 10), 24, 14)
        s.ball((80, 100, 60), (14, 0, -14), 20, 12)
        s.ball((50, 84, 34), (26, 0, 26), 16, 9)
        for y in (-1, 1):
            s.ball((44, 36, 44), (20, y * 52, 10), 14, 9)      # sockets
            s.sweep(curve([(44, y * 18, 30), (34, y * 54, 40), (6, y * 66, 30)], 8), [6, 10, 6], 9)
    flesh(k, body, 3000, 3.0, 4, bump=lambda p: 2.0 * wob(p, 0.06, 3) + 1.2 * wob(p, 0.16, 8) + 1.1 * math.sin(p.y * 0.5) * smooth01((p.z - 24) / 16), sh=wetskin)
    # Beak under the arms.
    k.sweep(curve([(40, 0, -10), (60, 0, -14), (68, 0, -34)], 9), [18, 14, 1.5], 12, mat="Slate", flat=0.9, sh=0.5)
    k.sweep(curve([(38, 0, -36), (54, 0, -42), (60, 0, -34)], 8), [14, 10, 1.5], 12, mat="Slate", flat=0.9, sh=0.4)
    k.torus(21, 5, M=T(42, 0, -22) @ RY(80), seg=20, sides=7, sh=0.5)
    for i in range(7):
        spike(k, (34 - 11 * i, k.rng.uniform(-6, 6), 48 - 0.6 * i * i), (-0.5, 0, 1), 5, 13, (-4, 0, 0), 6, mat="Shell", sh=0.9)
    for y in (-1, 1):
        for i in range(6):
            k.ball((9, 7, 7), (30 - 9 * i, y * (40 + 3 * i), -30 + 3 * (i % 2)), 8, 6, sh=1.05)


def SM_NacreEye(k):
    # A nautilus sees through a slit. Looks along +X and a little to its own side.
    k.ball((30, 16, 32), (0, 0, 0), 20, 12, mat="Skin", sh=0.55)
    k.ball((26, 15, 25), (5.4, 0, 0), 20, 12, sh=lambda p: 0.55 + 0.45 * smooth01(Vector((0, p.y, p.z)).length / 11))
    k.ball((5, 14.6, 5.4), (16.5, 0, 0.5), 14, 6, mat="Slate", sh=0.1)
    k.ball((3, 3, 3), (17.4, -3.4, 6), 6, 5, mat="Glass")
    k.sweep(curve([(4, -9, 3), (15, -6, 11), (17, 0, 13), (15, 6, 11), (4, 9, 3)], 10), [2, 4, 4.4, 4, 2], 7, mat="Skin", sh=0.75)
    k.sweep(curve([(4, -9, -3), (15, -5, -11), (15, 5, -11), (4, 9, -3)], 9), [2, 3.2, 3.2, 2], 7, mat="Skin", sh=0.6)


def feeler(k, x0, x1, r0, r1, rows, tip):
    pts = curve([(x0, 0, 0), (lerp(x0, x1, 0.5), 0, 1.6), (x1, 0, 0)], 14)
    k.sweep(pts, [r0, lerp(r0, r1, 0.45), r1], 12, tip=tip, sh=lambda p: 0.72 + 0.16 * math.sin(p.x * 0.55) + (0.3 if p.z < -0.35 * r1 else 0.0))
    for i in range(rows):
        t = (i + 0.5) / rows
        p, r = pts[int(t * 13)], lerp(r0, r1, t)
        for s in (-1, 1):
            m = aim((0, s * 0.45, -1), p + Vector((0, s * r * 0.42, -r * 0.84)))
            k.lathe([(r * 0.24, -0.4), (r * 0.36, r * 0.16), (r * 0.2, r * 0.22), (0, r * 0.06)], 8, M=m, mat="Bone", sh=0.9)


def SM_NacreFeeler(k):
    feeler(k, -41, 41, 11, 7, 7, False)


def SM_NacreFeelerTip(k):
    feeler(k, -38, 36, 7, 1.0, 8, True)


def SM_NacreArm(k):
    armour(k, [(-54, 0, 0), (-20, 0, 5), (20, 0, 4), (52, 0, 0)], [16, 19, 21.5, 17], 900, 3, 5)
    k.torus(17, 3.6, M=T(49, 0, 0) @ XAXIS, seg=20, sides=6, sh=0.5)
    for x, y in ((-20, -15), (8, -17), (26, -14)):
        k.barnacle((x, y, 10), (0, y, 12), 5, mat="Bone", sh=0.85)


def SM_NacreClaw(k):
    def palm(s):
        s.ball((100, 66, 84), (-30, 0, 0), 24, 14)
        s.ball((48, 48, 50), (-62, 0, -4), 16, 10)
        s.sweep(curve([(-8, 0, -20), (30, 0, -28), (60, 2, -21), (80, 7, -4)], 12), [25, 19, 12, 3], 14, flat=0.72)
    flesh(k, palm, 2600, 2.4, 3, bump=lambda p: 1.8 * wob(p, 0.09, 4) + 1.0 * wob(p, 0.24, 9),
          sh=lambda p: lerp(0.95, 0.42, smooth01((p.x - 26) / 48)) + 0.12 * wob(p, 0.07, 2))
    claw_teeth(k, [(8, 0, -8), (34, 0, -12), (62, 3, -9)], 5, 8, 1)
    for i in range(8):
        a = math.radians(168 - 20 * i)
        spike(k, (-30 + 46 * math.cos(a), 0, 39 * math.sin(a)), (math.cos(a), 0, math.sin(a)), 6.4, 14, (3, 0, 0), 6, sh=1.0)
    for x, y, z in ((-44, -31, 12), (-20, -33, 2), (-34, -32, -18), (-4, -28, -14)):
        k.barnacle((x, y, z), (0, -1, 0.1), 7, mat="Bone", sh=0.9)


def SM_NacrePincer(k):
    flesh(k, lambda s: s.sweep(curve([(-48, 0, -6), (-12, 0, 11), (22, 0, 9), (50, 0, -13)], 14), [16, 15, 11, 2], 14, flat=0.8), 900, 2.0, 2,
          bump=lambda p: 1.1 * wob(p, 0.14, 3), sh=lambda p: lerp(0.95, 0.4, smooth01((p.x - 4) / 44)))
    claw_teeth(k, [(-26, 0, -7), (8, 0, -2), (38, 0, -7)], 4.2, 7, -1)
    for x in (-26, -10, 6, 20):
        spike(k, (x, 0, 21 - 0.012 * (x + 4) ** 2), (0.3, 0, 1), 3.8, 8, (0, 0, 0), 5, sh=1.0)


def SM_NacreThigh(k):
    armour(k, [(0, 0, -2), (1, 0, -32), (0, 0, -64), (0, 0, -94)], [12, 15, 14.6, 12], 700, 5, 0)
    for i in range(5):
        spike(k, (12.4, 0, -20 - 15 * i), (1, 0, -0.5), 3.8, 9, (0, 0, -2), 5, sh=1.0)
    k.torus(12, 3, (0, 0, -90), seg=16, sides=6, sh=0.5)


def SM_NacreShin(k):
    armour(k, [(0, 0, -2), (0, 0, -40), (1, 0, -84), (-1, 0, -122)], [11.4, 11, 7, 1.2], 640, 7, 0, sh0=0.74)
    for i in range(6):
        for s in (-1, 1):
            spike(k, (8 - 0.8 * i, s * 3, -22 - 14 * i), (0.8, s * 0.6, -0.8), 1.8, 9, (0, 0, -2), 4, sh=0.8)
    k.lathe([(4.4, -98), (2.8, -110), (0, -124)], 9, mat="Slate", sh=0.4)


def SM_NacrePearl(k):
    k.ball(56, (0, 0, 0), 26, 16, bump=lambda d: 1 + 0.018 * wob(d, 1.3, 4), sh=lambda p: 0.8 + 0.25 * math.sin(p.z * 0.13 + 1.4 * wob(p, 0.05, 2)))
    for i in range(3):                                          # a hair of light in cracks: it is about to burst
        a = 120 * i
        pts = [Vector((math.cos(math.radians(a + 26 * j)) * math.cos(0.5 * math.sin(j * 1.9)), math.sin(math.radians(a + 26 * j)) * math.cos(0.5 * math.sin(j * 1.9)),
                       math.sin(0.5 * math.sin(j * 1.9)))) * 27.8 for j in range(4)]
        k.sweep(pts, [0.5, 1.0, 0.4], 4, mat="Amber", sh=1.0)


# ==== Version three: parts ====
# ---------------------------------------------------------------- Bell Jelly

def jelly_dome(r):
    """Height of the bell over its rim at a distance from the middle."""
    return 44 * math.sqrt(max(0.0, 1 - (r / 52.0) ** 2.3)) - 14


def SM_JellyBell(k):
    """Seen from above it must read at once: a pale bell, dark spokes, four lit rings in the middle and lights on the hem."""
    prof = [(0, 30), (12, 29.2), (23, 26.4), (33, 21), (41, 13), (47, 3), (50.5, -9), (51, -17), (48.6, -21), (45, -18), (39, -9), (28, 1), (14, 7), (0, 8)]
    hem = lambda a, t: 1 + (0.045 * math.cos(a * 16) + 0.02 * math.cos(a * 8)) * smooth01((t - 0.28) / 0.3)

    def tone(p):
        a, r = math.atan2(p.y, p.x), math.hypot(p.x, p.y)
        spoke = smooth01((abs(math.sin(a * 8)) - 0.22) / 0.4)
        return lerp(0.30, 1.15, spoke) * lerp(1.35, 0.72, smooth01((r - 12) / 38)) if p.z > -20 and r > 9 else 1.3
    k.lathe(prof, 64, lobe=hem, sh=tone)
    for i in range(4):                                            # horseshoes of the stomach shine through the top
        a = 45 + 90 * i
        pts = []
        for j in range(11):
            b = math.radians(a + 180 + lerp(-140, 140, j / 10))
            x, y = polar(17.5, a)[0] + 8.6 * math.cos(b), polar(17.5, a)[1] + 8.6 * math.sin(b)
            pts.append((x, y, jelly_dome(math.hypot(x, y)) + 0.6))
        k.sweep(pts, [1.4, 3.0, 3.0, 1.4], 7, mat="Teal", sh=1.1)
    for i in range(16):
        a = 22.5 * i
        k.ball((5.4, 5.4, 5.4), polar(51.5, a, -13), 8, 6, mat="Glow", sh=1.0)
        k.sweep(curve([polar(49, a + 11, -17), polar(50, a + 11, -22), polar(46.5, a + 11, -26)], 5), [4.6, 3.6, 0.8], 7, flat=0.45, sh=0.9)
    k.torus(43, 1.6, (0, 0, -16), seg=40, sides=5, mat="Teal", sh=0.7)


def SM_JellyArm(k):
    """A mouth arm: a soft stem with a ruffled curtain on both sides. Hangs by the top."""
    k.sweep(curve([(0, 0, 0), (1.5, 0, -24), (-1, 0, -50), (0, 0, -74)], 12), [4.2, 3.4, 2.2, 0.5], 8, sh=1.1)
    for s in (0, 1, 2):
        def curtain(u, v, s=s):
            z = -4 - 66 * u
            wide = (3 + 11 * math.sin(math.pi * (0.18 + 0.74 * u)) * v)
            a = math.radians(120 * s + 70 * u) + 0.55 * v * math.sin(u * 30 + s)
            return (wide * math.cos(a), wide * math.sin(a), z + 2.4 * v * math.cos(u * 30 + s))
        k.sheet(curtain, 40, 3, t=0.8, sh=lambda p: lerp(0.7, 1.35, smooth01(math.hypot(p.x, p.y) / 12)))


def SM_JellyThread(k):
    pts = curve([(0, 0, 0), (1.4, 0.6, -30), (-1.2, -0.8, -62), (0.4, 0.4, -96)], 18)
    k.sweep(pts, [1.3, 1.0, 0.4], 5, sh=0.9)
    for i in range(8):                                            # the beads carry the sting
        k.ball((4.4, 4.4, 5.6) if i % 2 else (3.2, 3.2, 4.2), tuple(pts[2 * i + 2]), 7, 5, mat="Glow", sh=1.0)


# ---------------------------------------------------------------- Rust Boar

def bristle(p):
    return 0.50 + 0.34 * smooth01((6 - p.z) / 40) + 0.13 * wob(p, 0.10, 5) + 0.05 * wob(p, 0.4, 1)


def boiler_plate(k, size, at, a0, a1, b0, b1, mat="Rust", sh=0.9, t=3.0, rivets=6):
    """A curved plate lying on an ellipsoid. a runs from back to front (0..180), b over the back from side to side."""
    def skin(u, v):
        a, b = math.radians(lerp(a0, a1, u)), math.radians(lerp(b0, b1, v))
        return (at[0] - math.cos(a) * size[0] / 2, at[1] + math.sin(a) * math.sin(b) * size[1] / 2, at[2] + math.sin(a) * math.cos(b) * size[2] / 2)
    k.sheet(skin, 7, 12, t=t, mat=mat, ang=45, sh=lambda p: sh * (0.86 + 0.22 * wob(p, 0.12, a0)))
    for v in [i / (rivets - 1) for i in range(rivets)]:
        for u in (0.1, 0.9):
            p = Vector(skin(u, lerp(0.05, 0.95, v)))
            n = (p - Vector(at)).normalized()
            k.rivet(tuple(p + n * t * 0.4), tuple(n), 2.1, 6, mat="Steel", sh=1.1)


def SM_BoarChest(k):
    def body(s):
        s.ball((84, 66, 72), (-2, 0, 2), 24, 14)
        s.ball((52, 56, 46), (4, 0, 18), 20, 12)                  # the hump of the shoulders
        s.ball((44, 48, 52), (24, 0, -4), 18, 11)
        s.ball((70, 54, 60), (-30, 0, 0), 20, 12)                 # the flank, which runs on into the haunch
        for y in (-1, 1):
            s.ball((34, 18, 46), (18, y * 24, -8), 14, 9, M=RY(10))
    flesh(k, body, 1700, 2.4, 5, bump=lambda p: 0.8 * wob(p, 0.2, 3), sh=bristle)
    size, at = (92, 74, 80), (-2, 0, 3)
    boiler_plate(k, size, at, 26, 66, -64, 64, sh=0.75)
    boiler_plate(k, (94, 77, 84), at, 60, 100, -70, 70, sh=1.05)
    boiler_plate(k, (96, 78, 84), at, 95, 132, -60, 60, sh=0.85)
    for i in range(15):                                           # wire and bristle down the spine
        x = -40 + 5.4 * i
        z = 42 * math.sqrt(max(0.05, 1 - ((x + 2) / 50) ** 2)) + 1
        for y in (-3, 3):
            spike(k, (x, y, z), (-0.55, y * 0.05, 1), 1.5, 13 + 5 * math.sin(i * 0.4), (-4, 0, 0), 4, mat="Steel" if i % 3 == 0 else None, sh=0.55)
    pelt(k, on_ball((104, 66, 72), (-14, 0, 0), 0.50, 1.0, 0.05, 0.92), 130, 15, 1.5, lay=(-1, 0, -0.8))
    k.sweep(curve([(22, -36, 8), (10, -39, 2), (0, -37, -10)], 6), [0.8, 1.7, 0.6], 5, mat="Coral", sh=1.2)       # an old scar


def SM_BoarHaunch(k):
    def body(s):
        s.ball((80, 53, 58), (6, 0, 2), 20, 12)
        s.ball((40, 40, 40), (-18, 0, -2), 16, 10)
        for y in (-1, 1):
            s.ball((38, 18, 44), (-10, y * 19, -6), 14, 9)
    flesh(k, body, 1300, 2.2, 5, bump=lambda p: 0.7 * wob(p, 0.2, 8), sh=bristle)
    boiler_plate(k, (76, 58, 64), (0, 0, 2), 52, 92, -58, 58, sh=0.95, rivets=5)
    for i in range(9):
        x = -30 + 6 * i
        spike(k, (x, 0, 30 * math.sqrt(max(0.05, 1 - (x / 42) ** 2)) + 1), (-0.6, 0, 1), 1.5, 10, (-3, 0, 0), 4, sh=0.5)
    pelt(k, on_ball((76, 54, 58), (0, 0, 0), 0.5, 1.0, 0.05, 0.95), 90, 14, 1.5, lay=(-1, 0, -0.8), seed=2)


def SM_BoarHead(k):
    def body(s):
        s.ball((44, 42, 44), (-16, 0, 2), 18, 11)
        s.sweep(curve([(-10, 0, 3), (12, 0, -2), (34, 0, -8)], 8), [18, 12.5, 9.4], 14, flat=1.05)
        for y in (-1, 1):
            s.ball((26, 14, 24), (-10, y * 16, -6), 12, 8)        # jowls
            s.ball((18, 9, 9), (0, y * 11, 12), 10, 7)            # brow
    flesh(k, body, 1500, 1.6, 4, bump=lambda p: 0.5 * wob(p, 0.3, 2), sh=bristle)
    k.lathe([(0, 0), (8, 0), (10.6, 1.5), (11, 4), (9, 6), (0, 6)], 16, M=T(34, 0, -8.4) @ kc.RY(96) @ SC(0.92, 1, 1), mat="Skin", sh=0.75)
    for y in (-1, 1):
        k.ball((3, 4.6, 5.4), (39.8, y * 4.2, -9), 8, 5, mat="Slate", sh=0.25)
        # Tusks: the first thing anybody sees of it.
        k.sweep(curve([(20, y * 9, -13), (29, y * 19, -14), (36, y * 25, -4), (36, y * 25, 11), (31, y * 22, 20)], 14), [4.6, 4.6, 3.6, 0.5], 9, mat="Bone", sh=lambda p: 1.0 + 0.9 * smooth01((p.z + 8) / 22))
        k.sweep(curve([(12, y * 10, -13), (17, y * 17, -11), (20, y * 20, -2), (18, y * 19, 6)], 9), [3.2, 3.0, 0.4], 7, mat="Bone", sh=1.4)
        eye(k, (4, y * 15.4, 10), 3.2, (0.6, y * 0.75, 0.3), sh=1.0)
        def ear(u, v, y=y):
            w = 9 * math.sin(math.pi * (0.16 + 0.8 * v)) * (1 - 0.35 * v)
            return (-20 - 9 * v + w * (u - 0.5) * 1.2, y * (14 + 14 * v), 16 + 13 * v - 8 * v * v + 3 * abs(u - 0.5) * (1 - v))
        k.sheet(ear, 6, 6, t=1.4, sh=0.7)
    boiler_plate(k, (52, 45, 46), (-14, 0, 2), 58, 128, -36, 36, sh=1.0, rivets=4)
    pelt(k, on_ball((50, 46, 48), (-16, 0, 1), 0.0, 1.0, 0.05, 0.55), 80, 15, 1.4, sh=(0.45, 0.95), seed=4)


def SM_BoarJaw(k):
    flesh(k, lambda s: s.sweep(curve([(-20, 0, 1), (0, 0, -1), (20, 0, 1)], 9), [10, 8.4, 5.6], 12, flat=1.2), 420, 1.2, 3, M=SC(1, 1, 0.6), sh=0.75)
    k.ball((28, 11, 3), (2, 0, 4), 10, 5, mat="Skin", sh=0.55)
    for y in (-1, 1):
        for i in range(4):
            spike(k, (14 - 6 * i, y * 6.4, 2), (0.1, y * 0.25, 1), 1.5, 4.4, (0, 0, 0), 4, mat="Bone", sh=1.1)
    pelt(k, on_ball((40, 20, 12), (-4, 0, -2), 0.5, 1.0, 0.1, 0.8), 14, 9, 1.4, seed=6)


def boar_leg(k, path, radii, tris, seed):
    flesh(k, lambda s: s.sweep(curve(path, 10), radii, 12, flat=0.85), tris, 1.4, 4, sh=bristle)


def SM_BoarArm(k):
    boar_leg(k, [(-3, 0, 0), (0, 0, -14), (1, 0, -34)], [13, 10.5, 7.4], 520, 0)
    pelt(k, on_ball((26, 22, 34), (-1, 0, -14), 0.0, 1.0, 0.1, 0.8), 14, 8, 1.5, seed=1)


def hoof(k, x, z):
    for y in (-1, 1):
        k.sweep(curve([(x - 1, y * 3.6, z + 9), (x + 2, y * 4.2, z + 4), (x + 5.4, y * 4.0, z)], 5), [4.4, 5.0, 4.8], 8, mat="Slate", sh=0.55)
    k.torus(6.6, 1.3, M=T(x, 0, z + 12) @ SC(1, 1.1, 1), seg=12, sides=5, mat="Rust", sh=1.0)       # a pipe clamp, long grown in


def SM_BoarFore(k):
    boar_leg(k, [(0, 0, 0), (0.5, 0, -14), (0, 0, -29)], [7.6, 5.8, 5.4], 340, 1)
    hoof(k, 0, -34)


def SM_BoarThigh(k):
    boar_leg(k, [(2, 0, 0), (1, 0, -15), (-3, 0, -38)], [18, 14, 7.6], 620, 2)
    pelt(k, on_ball((38, 26, 38), (0, 0, -14), 0.0, 1.0, 0.1, 0.8), 16, 8, 1.5, seed=3)


def SM_BoarShank(k):
    boar_leg(k, [(0, 0, 0), (-3, 0, -13), (0, 0, -31)], [8, 6, 5.4], 340, 3)
    hoof(k, 0, -36)


def SM_BoarTail(k):
    k.sweep(curve([(17, 0, 1), (6, 0, 3), (-6, 0, -1), (-17, 0, 1)], 9), [3.4, 2.4, 1.6], 7, sh=0.6)
    for i in range(9):
        a = 40 * i
        spike(k, (-15, 0, 0.6), (-1, 0.35 * math.cos(math.radians(a)), 0.35 * math.sin(math.radians(a))), 0.9, 9, (0, 0, -3), sh=0.45)


# ---------------------------------------------------------------- Mirror Eelet

def scales(p):
    """Polished flanks with dark seams between the plates, dark along the back."""
    seam = abs(math.sin(p.x * 0.62 + 1.1 * math.cos(p.z * 0.5)))
    return lerp(0.45, 2.1, smooth01((seam - 0.10) / 0.2)) * lerp(1.0, 0.55, smooth01((p.z - 5.5) / 2.0))


def SM_EeletHead(k):
    flesh(k, lambda s: (s.sweep(curve([(-14, 0, 0), (-4, 0, 0.6), (6, 0, 0), (15, 0, -1.2)], 10), [6.4, 6.2, 4.6, 1.6], 14, flat=0.85), s.ball((14, 11, 9), (-4, 0, 1), 12, 8)),
          460, 0.8, 3, sh=scales)
    for y in (-1, 1):
        k.ball((4.6, 2.6, 4.6), (3.4, y * 4.2, 1.8), 9, 6, mat="Glow", sh=1.0)
        k.ball((1.8, 1.2, 2.2), (4.4, y * 5.2, 1.9), 6, 4, mat="Slate", sh=0.1)
        for i in range(4):
            spike(k, (11 - 2.4 * i, y * (1.6 + 0.35 * i), -2.6), (0.35, y * 0.2, -1), 0.5, 3.2, (-0.6, 0, 0), 4, mat="Bone", sh=1.6)
    k.sheet(lambda u, v: (lerp(0, -14, u), 0, 5.4 + v * 5.2 * math.sin(math.pi * lerp(0.1, 0.85, u))), 8, 2, t=0.6, mat="Crystal", sh=0.8)


def eelet_length(k, r0, r1):
    k.sweep([(14, 0, 0), (5, 0, 0), (-5, 0, 0), (-14, 0, 0)], [r0, (r0 * 2 + r1) / 3, (r0 + r1 * 2) / 3, r1], 14, flat=0.62, sh=scales)
    k.sheet(lambda u, v: (lerp(14, -14, u), 0, lerp(r0, r1, u) - 0.6 + v * (3.6 + 0.8 * math.cos(u * 22))), 14, 2, t=0.6, mat="Crystal", sh=0.9)
    for x in (8, -2, -11):                                        # one lit line along the back: this is what the player counts
        k.ball((6.4, 2.4, 2.4), (x, 0, lerp(r0, r1, (14 - x) / 28) + 0.2), 8, 5, mat="Glow", sh=1.0)


def SM_EeletBody(k):
    eelet_length(k, 6.8, 5.6)


def SM_EeletTail(k):
    k.sweep(curve([(18, 0, 0), (4, 0, 0), (-10, 0, 0)], 7), [5.4, 3.6, 1.0], 12, flat=0.55, sh=scales)
    def fork(u, v):
        s = 2 * v - 1
        return (lerp(-6, -18 - 2 * abs(s) * 4 + 7 * (1 - abs(s)), u), 0.5 * math.sin(u * 9), s * lerp(1.5, 9.4, u))
    k.sheet(fork, 8, 10, t=0.6, mat="Crystal", sh=lambda p: 0.7 + 0.5 * abs(math.sin(p.z * 1.3)))


def SM_EeletFin(k):
    # Right side: root at +Y.
    def blade(u, v):
        return (lerp(7, -7, u) * (1 - 0.75 * v) - 7 * v * v, 9 - 18 * v, 0.7 * math.sin(math.pi * u) * (1 - v) - 1.0 * v)
    k.sheet(blade, 8, 6, t=0.5, mat="Crystal", sh=lambda p: 0.6 + 0.5 * abs(math.sin(p.x * 1.1 + p.y * 0.2)))
    k.sweep([(6, 9, 0.3), (-2, 0, 0.2), (-8, -9, -0.8)], [1.0, 0.6, 0.2], 5, sh=1.4)


# ---------------------------------------------------------------- Star Owl

def quill(k, root, tip, width, sag=0.0, mat=None, sh=1.0, bar=0.0, t=0.5, fine=(4, 9)):
    """One big feather: a blunt blade with a shaft. bar darkens it in bands."""
    a, b = Vector(root), Vector(tip)
    along = b - a
    side = along.cross(Vector((0, 0, 1))).normalized()

    def blade(u, v):
        w = width * (0.35 + 0.65 * smooth01(v * 2.6)) * math.sqrt(max(0.0, 1 - max(0.0, (v - 0.80) / 0.2) ** 2 * 0.96))
        return a + along * v + side * w * (u - 0.5) + Vector((0, 0, -sag * v * v - 0.12 * width * (u - 0.5) ** 2 * 2))
    length = along.length

    def tone(p):
        v = (p - a).dot(along) / (length * length)
        return sh * (1 - bar * (0.5 + 0.5 * math.sin(v * length * 0.42 + a.y * 0.3)))
    k.sheet(blade, *fine, t=t, mat=mat, sh=tone)
    if fine[1] > 5:
        k.sweep([a + Vector((0, 0, 0.5)), a.lerp(b, 0.5) + Vector((0, 0, 0.5 - sag * 0.25)), b + Vector((0, 0, -sag))], [0.9, 0.6, 0.2], 4, mat="Bone", sh=1.2)


def SM_OwlBody(k):
    def body(s):
        s.ball((60, 38, 38), (0, 0, 0), 20, 12)
        s.ball((36, 36, 34), (12, 0, 1), 16, 10)
        s.ball((30, 22, 22), (-20, 0, 2), 14, 8)
    flesh(k, body, 900, 2.0, 4, sh=lambda p: lerp(1.35, 0.55, smooth01((p.z + 6) / 14)))
    for row in range(8):                                          # coverts in rows, like slates on a roof
        x = 20 - 7 * row
        n = 11
        for i in range(n):
            b = math.radians(lerp(-104, 104, (i + 0.5 * (row % 2)) / (n - 0.5)))
            r = math.sqrt(max(0.08, 1 - (x / 34) ** 2))
            p = Vector((x, 19.5 * r * math.sin(b), 19.5 * r * math.cos(b)))
            q = p + Vector((-11, 1.0 * math.sin(b), 1.0 * math.cos(b) - 0.6))
            dark = math.cos(b) > 0.1
            quill(k, p, q, 9.5, 0.6, mat="Starstone" if dark and (row + i) % 3 else None, sh=1.0 if dark else 1.4, t=0.9, fine=(2, 5))


def SM_OwlHead(k):
    """The face is a pale heart with two lamps in it."""
    flesh(k, lambda s: (s.ball((32, 38, 34), (-2, 0, 0), 18, 11), s.ball((18, 30, 26), (8, 0, -1), 14, 9)), 700, 1.6, 4, mat="Starstone", sh=1.0)
    for row in range(4):
        for i in range(7):
            b = math.radians(-66 + 22 * i + 11 * (row % 2))
            p = Vector((7 - 6.5 * row, 19.4 * math.sin(b), 17.2 * math.cos(b)))
            quill(k, p, p + Vector((-9.5, 0.6 * math.sin(b), -0.8 - 0.5 * row)), 9, 0.4, mat=None if (row * 3 + i) % 5 == 0 else "Starstone", sh=1.0, t=0.9, fine=(2, 5))
    for y in (-1, 1):
        def disc(u, v, y=y):
            a = math.tau * u
            r = 11.2 * v
            z = r * math.sin(a) * 1.22 + 1.5 - 2.4 * v * math.cos(a) * 0.6
            return (15.4 - 4.6 * v * v - 0.030 * (r * math.cos(a)) ** 2, y * (8.2 + r * math.cos(a)), z)
        k.sheet(disc, 22, 5, t=1.2, wrap=True, sh=lambda p, y=y: lerp(1.2, 2.2, smooth01((math.hypot(p.y - y * 8.2, p.z - 1.5) - 3) / 5)))
        for i in range(20):                                       # dark rim
            a = 18 * i
            p = Vector((11.0, y * (8.2 + 11.6 * math.cos(math.radians(a))), 1.5 + 14 * math.sin(math.radians(a))))
            if y * p.y > 0.4:
                spike(k, p, (-0.4, y * math.cos(math.radians(a)), math.sin(math.radians(a))), 1.7, 6, (-2, 0, 0), 4, mat="Starstone", sh=0.6)
        k.ball((8.4, 10.4, 10.4), (14.6, y * 8.2, 2.4), 14, 9, mat="Amber", sh=1.0)
        k.ball((3.4, 4.8, 4.8), (18.0, y * 8.0, 2.4), 9, 6, mat="Slate", sh=0.08)
        for i in range(4):                                        # horns of feathers
            quill(k, (4 - i * 2, y * (10 + i), 14), (-9 - 3 * i, y * (18 + 2.4 * i), 27 - 3.2 * i), 5.5, 0, mat="Starstone" if i % 2 else None, sh=1.1, t=0.7)
    k.sweep(curve([(15, 0, 4), (20, 0, 0), (20.6, 0, -6), (17.4, 0, -10)], 8), [2.4, 3.2, 2.4, 0.4], 7, mat="Slate", sh=0.8)


def SM_OwlWing(k):
    # Right side: root at +Y. The inner half, with the shoulder in front.
    k.sweep(curve([(16, 46, 0), (22, 16, 2.4), (20, -20, 2.4), (15, -46, 0)], 12), [6.4, 5.4, 4.6, 3.6], 10, flat=0.6, sh=1.3)
    for i in range(8):                                            # secondaries
        y = 42 - 11.4 * i
        quill(k, (14, y, -0.6), (-34 + 1.4 * i, y - 3 - 0.5 * i, -2.4), 15, 1.0, sh=1.55, bar=0.55)
    for row in range(3):
        for i in range(10):
            y = 44 - 9.6 * i - 2.5 * (row % 2)
            quill(k, (19 - 8 * row, y, 3.6 - 1.0 * row), (2 - 9 * row, y - 2.2, 2.2 - 1.2 * row), 11, 0.3, mat="Starstone", sh=1.0, t=0.7, fine=(2, 5))
    for i in range(5):                                            # stars on the wing, one pattern on every owl
        k.ball((4.6, 4.6, 1.8), ((15, 3, 10, -4, 7)[i], 34 - 17 * i, 4.6), 9, 5, mat="Glow", sh=1.0)


def SM_OwlTip(k):
    k.sweep(curve([(17, 43, 0), (18, 20, 1.0), (10, -6, 0.6)], 9), [3.8, 3.0, 1.0], 9, flat=0.6, sh=1.3)
    for i in range(8):                                            # primaries spread like fingers
        f = i / 7
        root = (lerp(6, 15, f), lerp(40, 4, f), -0.4 + 0.2 * i)
        tip = (lerp(-34, 6, f ** 1.5), lerp(26, -43, f ** 0.75), -1.5 + 2.6 * f)
        quill(k, root, tip, lerp(14, 9, f), 0.8, sh=1.6, bar=0.6)
    for i in range(6):
        y = 40 - 8.2 * i
        quill(k, (17 - 0.6 * i, y, 2.4), (0 + 1.4 * i, y - 7, 1.4), 11, 0.3, mat="Starstone", sh=1.0, t=0.7, fine=(2, 5))
    for i in range(3):
        k.ball((4, 4, 1.6), (12 - 2 * i, 33 - 15 * i, 3.4), 8, 5, mat="Glow", sh=1.0)


def SM_OwlTail(k):
    for i in range(7):
        a = lerp(-26, 26, i / 6)
        d = Vector((-math.cos(math.radians(a)), math.sin(math.radians(a)), 0))
        quill(k, tuple(Vector((24, 0, 0.8 - 0.12 * abs(i - 3))) + d * 2), tuple(Vector((26, 0, -0.6)) + d * (52 - 1.6 * abs(i - 3))), 12, 0.6, sh=1.4, bar=0.6)
    for i in range(5):
        a = lerp(-24, 24, i / 4)
        d = Vector((-math.cos(math.radians(a)), math.sin(math.radians(a)), 0))
        quill(k, tuple(Vector((28, 0, 2.2)) + d), tuple(Vector((28, 0, 1.6)) + d * 24), 10, 0.2, mat="Starstone", sh=1.0, t=0.7, fine=(2, 5))


def SM_OwlFoot(k):
    flesh(k, lambda s: s.sweep(curve([(-3, 0, 0), (0, 0, -9), (3, 0, -17)], 7), [7, 5, 3], 10), 260, 1.1, 3, sh=1.2)
    for a in (-26, 0, 26, 180):
        m = T(3, 0, -17) @ RZ(a)
        k.sweep(curve([(0, 0, 0), (6, 0, -1), (10, 0, -4)], 6), [2.2, 1.9, 1.6], 7, M=m, mat="Bone", sh=0.9)
        k.sweep(curve([(9, 0, -3), (13, 0, -4), (13.4, 0, -9)], 6), [1.8, 1.4, 0.2], 6, M=m, mat="Slate", sh=0.6)


# ---------------------------------------------------------------- The Orphan Engine

def soot(p):
    return 0.78 + 0.22 * wob(p, 0.030, 3) + 0.10 * wob(p, 0.12, 6) - 0.25 * smooth01((-p.z - 40) / 50)


def SM_EngineBoiler(k):
    """A ship's boiler that got up. A drum along X with a dome, a firebox mouth in front, three vents on each side."""
    along = kc.RY(90)
    prof = [(0, -124), (40, -122), (72, -112), (88, -96), (92, -84), (92, 96), (86, 108), (66, 114), (62, 108), (62, 88), (0, 88)]
    k.lathe(prof, 48, M=along, sh=soot, ang=35)
    for x, r in ((-84, 95), (-34, 95.5), (18, 95.5), (70, 95.5), (98, 92)):
        k.lathe([(r - 4, -4.5), (r, -4.5), (r + 1.6, -2), (r + 1.6, 2), (r, 4.5), (r - 4, 4.5)], 48, M=T(x, 0, 0) @ along, closed=True, mat="Steel", sh=0.8, ang=30)
        for i in range(22):
            a = math.tau * i / 22
            k.rivet((x, (r + 1.4) * math.cos(a), (r + 1.4) * math.sin(a)), (0, math.cos(a), math.sin(a)), 3.0, 5, mat="Steel", sh=1.15)
    for x, a, w, l in ((-10, 48, 44, 40), (44, 128, 40, 34), (-58, 160, 46, 44), (-62, 20, 38, 40)):      # patches of other colours
        m = T(x, 0, 0) @ RX(a - 90) @ T(0, 0, 92.6)
        k.sheet(lambda u, v, w=w, l=l: (l * (u - 0.5), w * (v - 0.5), -((w * (v - 0.5)) ** 2) / 184), 3, 6, t=2.4, M=m, mat="Brass" if a == 48 else "Steel", sh=0.62)
        for i in range(4):
            for s in (-1, 1):
                k.rivet(tuple(m @ Vector((l * (i / 3 - 0.5) * 0.86, s * w * 0.44, -((w * 0.44) ** 2) / 184 + 1.2))), tuple(m.to_3x3() @ Vector((0, 0, 1))), 2.2, 5, mat="Rust", sh=1.2)
    # The steam dome and two valves on the back: what the hero looks down on.
    k.lathe([(34, 84), (36, 92), (30, 96), (28, 112), (22, 121), (0, 124)], 28, (34, 0, 0), mat="Brass", sh=0.85)
    k.torus(33, 2.6, (34, 0, 95), seg=30, sides=6, mat="Brass", sh=0.7)
    for y in (-1, 1):
        k.lathe([(7, 80), (7, 106), (10, 108), (10, 112), (5, 118), (0, 118)], 14, (-6, y * 26, 0), mat="Brass", sh=1.0)
        k.torus(10, 1.7, M=T(-6, y * 26, 122), seg=16, sides=5, mat="Rust", sh=1.2)
        k.sweep([(-15, y * 26, 122), (3, y * 26, 122)], 1.4, 5, mat="Rust", sh=1.1)
        for i in range(3):                                        # vents: the lanes of steam start here
            m = T(-58 + 52 * i, y * 90, -6) @ RX(-y * 90)
            k.lathe([(17, 0), (17, 14), (22, 18), (23, 24), (18, 25), (15, 20), (13, 6), (0, 5)], 20, M=m, mat="Steel", sh=0.75)
            k.lathe([(0, 5.4), (13, 6.4)], 16, M=m, mat="Cinder", sh=1.0)
            for j in range(3):
                k.box((3, 30, 3), (-8 + 8 * j, 0, 20), 0.6, M=m, mat="Rust", sh=0.8)
        k.sweep(curve([(-70, y * 62, 62), (-30, y * 74, 66), (30, y * 72, 66), (74, y * 60, 64), (92, y * 40, 60)], 18), 7, 9, mat="Brass", sh=0.75)
        for i in range(4):                                        # little windows in a row, lit from inside
            b = math.radians(52)
            m = T(-56 + 34 * i, 0, 0) @ RX(-y * 38) @ T(0, 0, 91)
            k.lathe([(6.5, 0), (9.6, 0), (9.6, 4), (6.5, 5)], 16, M=m, closed=True, mat="Brass", sh=1.0)
            k.ball((13.5, 13.5, 5), (0, 0, 2), 12, 6, M=m, mat="Amber", sh=0.9)
    k.torus(77, 9, M=T(110, 0, 0) @ along, seg=40, sides=8, mat="Steel", sh=0.7)                 # the lip the door closes on
    k.lathe([(0, 90), (61, 90)], 30, M=along, mat="Cinder", sh=1.0)
    for i in range(12):
        a = math.tau * i / 12
        k.rivet((119, 77 * math.cos(a), 77 * math.sin(a)), (1, 0, 0), 4.4, 6, mat="Rust", sh=1.2)
    for x in (-62, 62):                                           # the cradle the legs are bolted to
        k.box((40, 150, 22), (x, 0, -84), 3, mat="Steel", sh=0.6)
        for y in (-1, 1):
            k.box((44, 30, 60), (x + 14 * math.copysign(1, x), y * 74, -56), 4, mat="Rust", sh=0.95)
    k.box((150, 30, 16), (0, 0, -98), 2, mat="Steel", sh=0.5)


def SM_EngineStack(k):
    k.lathe([(30, 0), (31, 8), (24, 13), (22, 20), (21, 66), (23, 72), (30, 84), (38, 96), (40, 104), (34, 105), (24, 84), (18, 70), (0, 66)], 28, sh=lambda p: 0.8 + 0.2 * wob(p, 0.05, 2))
    for z, r in ((26, 23.4), (54, 23.2), (100, 41.4)):
        k.torus(r, 2.6, (0, 0, z), seg=28, sides=6, mat="Brass", sh=0.85)
    k.lathe([(0, 78), (22, 82)], 20, mat="Cinder", sh=1.0)
    for i in range(3):
        k.sweep([polar(22, 120 * i + 30, 54), polar(44, 120 * i + 30, 0)], 1.5, 5, mat="Steel", sh=0.7)


def SM_EngineDoor(k):
    """The furnace door is its face: one round window a little off the middle. Closed, it hides the core. Outside to +X."""
    m = kc.RY(90)
    k.lathe([(0, -6), (60, -6), (66, -3), (66, 3), (58, 8), (46, 10), (0, 11)], 40, M=m, sh=lambda p: 0.85 + 0.2 * wob(p, 0.05, 8), ang=35)
    k.torus(60, 4.2, M=T(6, 0, 0) @ m, seg=40, sides=7, mat="Steel", sh=0.8)
    c = T(9, 10, 16) @ m
    k.lathe([(22, 0), (31, 0), (32.6, 5), (28, 11), (21, 9)], 30, M=c, closed=True, mat="Brass", sh=1.0)
    k.lathe([(0, 4), (12, 3.6), (22, 2)], 26, M=c, mat="Amber", sh=lambda p: lerp(1.0, 0.45, smooth01((math.hypot(p.y - 10, p.z - 16) - 6) / 15)))
    for i in range(8):
        q = polar(26.4, 45 * i + 20)
        k.rivet((20, 10 + q[0], 16 + q[1]), (1, 0, 0), 2.6, 6, mat="Steel", sh=1.1)
    for a in (30, 90, 150):                                       # bars before the glass
        q = polar(25, a)
        k.sweep([(17, 10 + q[0], 16 + q[1]), (18.4, 10, 16), (17, 10 - q[0], 16 - q[1])], 1.7, 6, mat="Rust", sh=0.7)
    k.sweep(curve([(12, 44, 30), (20, 28, 48), (20, -2, 52), (12, -20, 40)], 10), [2, 5, 5, 2.4], 8, mat="Steel", sh=0.6)      # a lid of plate above it
    k.torus(12, 2.2, M=T(19, -32, -8) @ m, seg=22, sides=6, mat="Brass", sh=0.9)                                              # the wheel that locks it
    for a in (0, 60, 120):
        q = polar(12, a)
        k.sweep([(19, -32 + q[0], -8 + q[1]), (19, -32 - q[0], -8 - q[1])], 1.3, 5, mat="Brass", sh=0.8)
    k.tube(4, 14, M=T(8, -32, -8) @ m, seg=10, mat="Steel", sh=0.8)
    for z in (-34, -42):                                          # ash slots: two low lines of light
        half = 34 - 1.2 * (-34 - z)
        k.box((2, half * 1.7, 3.2), (10.6, 4, z), 0, mat="Amber", sh=0.8)
        k.sweep([(11, 4 - half * 0.9, z + 3.4), (15, 4, z + 4.4), (11, 4 + half * 0.9, z + 3.4)], [1.6, 2.6, 1.6], 6, mat="Rust", sh=0.6)
    for z in (-38, 38):
        k.box((9, 26, 11), (7, 58, z), 2, mat="Steel", sh=0.8)   # hinges, on its left
        k.tube(5, 20, (6, 67, z - 10), seg=10, mat="Steel", sh=0.9)
    k.box((10, 10, 30), (12, -56, 0), 2, mat="Brass", sh=1.0)


def SM_EngineCore(k):
    """A heart of coal in a cage. Only reachable when the door is off its latch."""
    k.ball((74, 80, 80), (0, 0, 0), 22, 14, bump=lambda d: 1 + 0.10 * wob(d * 40, 0.09, 4), mat="Cinder", sh=1.0)
    k.ball((60, 72, 72), (8, 0, 0), 18, 12, bump=lambda d: 1 + 0.16 * wob(d * 40, 0.12, 9))
    for i in range(6):
        k.torus(46, 3, M=RZ(30 * i) @ RX(90) @ SC(0.94, 1, 1), seg=32, sides=6, mat="Rust", sh=0.75)
    for z in (-24, 24):
        k.torus(39, 3, (0, 0, z), seg=30, sides=6, mat="Rust", sh=0.8)


def SM_EngineThigh(k):
    for s in (-1, 1):
        k.box((26, 9, 104), (0, s * 19, -60), 2, taper=(1.2, 1), sh=0.95)
        for i in range(5):
            k.rivet((0, s * 24, -18 - 20 * i), (0, s, 0), 3.4, 6, mat="Steel", sh=1.15)
        k.lathe([(23, 0), (26, 2), (24, 7), (10, 9), (0, 9)], 22, M=T(0, s * 21, -14) @ RX(-s * 90), mat="Steel", sh=0.85)
        k.lathe([(17, 0), (19, 2), (17, 7), (0, 8)], 18, M=T(0, s * 21, -112) @ RX(-s * 90), mat="Steel", sh=0.95)
    k.tube(12, 56, (0, 0, -66), seg=16, c=2, mat="Brass", sh=0.8)
    k.tube(6.6, 44, (0, 0, -106), seg=12, mat="Steel", sh=1.3)
    k.sweep(curve([(14, 0, -6), (27, 0, -36), (25, 0, -78), (13, 0, -104)], 12), 4.4, 8, mat="Brass", sh=0.7)
    k.box((34, 46, 20), (0, 0, -14), 3, sh=0.7)


def SM_EngineShin(k):
    k.tube(16, 40, M=T(0, -20, -6) @ RX(-90), seg=18, c=2, mat="Steel", sh=0.85)
    k.lathe([(17, -12), (20, -20), (18, -48), (13, -88), (14, -112), (18, -118)], 18, sh=lambda p: 0.72 + 0.3 * smooth01((p.z + 118) / 70))
    for z, r in ((-28, 20.5), (-58, 18.2), (-92, 14.6)):
        k.ring(r, 3, 6, (0, 0, z), 20, c=1, mat="Steel", sh=0.7)
    k.sweep(curve([(-15, 0, -10), (-24, 0, -44), (-15, 0, -100)], 10), 4, 7, mat="Brass", sh=0.75)
    k.lathe([(16, -112), (26, -120), (28, -128), (22, -132)], 20, mat="Steel", sh=0.75)
    for a in (45, 135, 225, 315):                                 # a splayed iron foot
        m = RZ(a)
        k.sweep(curve([(10, 0, -120), (32, 0, -126), (42, 0, -144)], 8), [9, 9, 7], 8, M=m, sh=0.95)
        k.box((26, 22, 9), (42, 0, -146), 2.4, M=m, mat="Steel", sh=0.7)


def SM_EngineStump(k):
    """What stays when a leg is broken off."""
    for s in (-1, 1):
        k.box((26, 9, 44), (0, s * 19, -30), 2, sh=0.9)
        k.lathe([(23, 0), (26, 2), (24, 7), (10, 9), (0, 9)], 22, M=T(0, s * 21, -14) @ RX(-s * 90), mat="Steel", sh=0.8)
        for i in range(4):
            spike(k, (-9 + 6 * i, s * 19, -50), (0.3 * (i - 1.5), s * 0.2, -1), 4.2, (14, 20, 11, 16)[i], (2, 0, 0), 4, sh=0.7)
    k.box((34, 46, 20), (0, 0, -14), 3, sh=0.65)
    k.lathe([(12, -22), (12.6, -50), (10, -54), (0, -46)], 14, mat="Brass", sh=0.6)
    k.ball((17, 17, 10), (0, 0, -51), 12, 6, mat="Cinder", sh=1.0)
    for i in range(3):
        k.sweep(curve([(8 - 8 * i, 4, -44), (12 - 12 * i, 8 - 8 * i, -60), (6 - 9 * i, 10 - 10 * i, -70)], 6), [2.2, 1.8, 1.4], 6, mat="Steel", sh=0.8)


def SM_EngineCoal(k):
    k.ball((46, 44, 40), (0, 0, 0), 12, 8, bump=lambda d: 1 + 0.22 * wob(d * 30, 0.11, 7), ang=20, sh=1.0)


# ==== Version three: parts end ====

# ---------------------------------------------------------------- Assembled bodies, as in Source/Gloamdelve/Foes

class Rig:
    """The joints of a puppet, written with the game's numbers: Unreal offsets, and pitch, yaw, roll in degrees."""
    def __init__(self):
        self.joints, self.parts = {None: Matrix()}, []

    @staticmethod
    def turn(pitch=0.0, yaw=0.0, roll=0.0):
        # Unreal to Blender mirrors Y: yaw changes sign; pitch lifts +X; positive roll lowers Unreal +Y, which is Blender -Y.
        return RZ(-yaw) @ RY(-pitch) @ RX(roll)

    def joint(self, name, above, at, rest=(0, 0, 0), scale=1.0):
        self.joints[name] = self.joints[above] @ T(at[0], -at[1], at[2]) @ self.turn(*rest) @ SC(scale)
        return self

    def part(self, joint, mesh, at=(0, 0, 0), left=False, scale=(1, 1, 1), rest=(0, 0, 0)):
        scale = (scale,) * 3 if isinstance(scale, (int, float)) else scale
        self.parts.append((mesh, self.joints[joint] @ T(at[0], -at[1], at[2]) @ self.turn(*rest) @ SC(scale[0], -scale[1] if left else scale[1], scale[2])))
        return self


def hound():
    r = Rig().joint("Body", None, (0, 0, 62)).part("Body", "SM_KelpChest", (16, 0, 1)).part("Body", "SM_KelpMane", (24, 0, 12))
    r.joint("Spine1", "Body", (-8, 0, 2)).part("Spine1", "SM_KelpHaunch", (-24, 0, -2))
    r.joint("Neck", "Body", (38, 0, 9), (30, 0, 0)).part("Neck", "SM_KelpNeck", (11, 0, 0))
    r.joint("Head", "Neck", (27, 0, 4), (-34, 0, 0)).part("Head", "SM_KelpHead", (16, 0, 3))
    r.joint("Jaw", "Head", (6, 0, -6), (-10, 0, 0)).part("Jaw", "SM_KelpJaw", (14, 0, -3))
    for i in range(4):
        front, right = i < 2, -1 if i in (0, 3) else 1
        r.joint(f"Leg{i}", "Body" if front else "Spine1", (26, 12 * right, -4) if front else (-28, 11 * right, -2), (-22 if front else 28, 0, 0))
        r.part(f"Leg{i}", "SM_KelpArm" if front else "SM_KelpThigh", left=right < 0)
        r.joint(f"Knee{i}", f"Leg{i}", (0, 0, -30 if front else -32), (28 if front else -42, 0, 0))
        r.part(f"Knee{i}", "SM_KelpFore" if front else "SM_KelpShank", left=right < 0)
    r.joint("Tail1", "Spine1", (-51, 0, 8), (24, 0, 0)).part("Tail1", "SM_KelpTail", (-15, 0, 0))
    r.joint("Tail2", "Tail1", (-31, 0, 0), (-12, 0, 0)).part("Tail2", "SM_KelpTail", (-13, 0, 0), scale=0.85)
    r.joint("Tail3", "Tail2", (-26, 0, 0), (-14, 0, 0)).part("Tail3", "SM_KelpTail", (-10, 0, 0), scale=0.65)
    return r


def walkers(r, body, thigh, shin, hip, knee, splay, up, down):
    for i in range(6):
        pair = i // 2
        right = -1 if (i % 2 == 0) == (pair % 2 == 0) else 1
        fore = 1 - pair
        r.joint(f"Leg{i}", body, (hip[0] * fore + hip[1], hip[2] * right, hip[3]), (0, -splay * fore * right, -up * right)).part(f"Leg{i}", thigh, left=right < 0)
        r.joint(f"Knee{i}", f"Leg{i}", (0, 0, -knee), (0, 0, down * right)).part(f"Knee{i}", shin, left=right < 0)


def crab():
    r = Rig().joint("Body", None, (0, 0, 44)).part("Body", "SM_CrabShell", (0, 0, 6)).part("Body", "SM_CrabLantern", (-10, 0, 24))
    for right in (-1, 1):
        left = right < 0
        r.joint("Eye", "Body", (40, 14 * right, 12), (-14, 0, -8 * right)).part("Eye", "SM_CrabEye", left=left)
        r.joint("Arm", "Body", (34, 42 * right, 0), (4, 32 * right, 0)).part("Arm", "SM_CrabArm", (18, 0, 0), left)
        r.joint("Claw", "Arm", (38, 0, 0), (-6, -62 * right, 0)).part("Claw", "SM_CrabClaw", (30, 0, 0), left)
        r.joint("Pincer", "Claw", (27, 0, 10), (8, 0, 0)).part("Pincer", "SM_CrabPincer", (19, 0, 3), left)
    walkers(r, "Body", "SM_CrabThigh", "SM_CrabShin", (26, -6, 44, -6), 39, 30, 108, 92)
    return r


def eel():
    r = Rig().joint("Body", None, (24, 0, 21), (10, 8, 0)).part("Body", "SM_EelBody")
    r.joint("Head", "Body", (20, 0, 4), (14, -14, 0)).part("Head", "SM_EelHead", (22, 0, 3))
    r.joint("Jaw", "Head", (6, 0, -5), (-20, 0, 0)).part("Jaw", "SM_EelJaw", (19, 0, -4))
    r.joint("Frill", "Head", (-2, 0, 6), scale=0.85).part("Frill", "SM_EelFrill")
    above, back = "Body", 20
    for i, (mesh, size, length) in enumerate((("SM_EelBody", 0.95, 38), ("SM_EelSlim", 1.0, 38), ("SM_EelSlim", 0.82, 32), ("SM_EelTail", 0.9, 52))):
        r.joint(f"S{i}", above, (-back, 0, -1.5), ((-10, 0, 0, 0)[i], (18, 26, -30, -34)[i], 0)).part(f"S{i}", mesh, (-length * 0.5, 0, 0), scale=size)
        above, back = f"S{i}", length
    return r


def moth():
    r = Rig().joint("Body", None, (0, 0, 72), (14, 0, 0)).part("Body", "SM_MothBody")
    for right in (-1, 1):
        left = right < 0
        r.joint("Hind", "Body", (-7, 5 * right, 3), (0, 0, -10 * right)).part("Hind", "SM_MothHindwing", (-8, 16 * right, 0), left)
        r.joint("Wing", "Body", (5, 5 * right, 5), (0, 0, -22 * right)).part("Wing", "SM_MothWing", (2, 25 * right, 0), left)
        r.joint("Feeler", "Body", (17, 3 * right, 5), (28, 24 * right, 0)).part("Feeler", "SM_MothFeeler", (10, 0, 0), left)
    return r


def urchin():
    return (Rig().joint("Body", None, (0, 0, 0)).part("Body", "SM_UrchinBody").part("Body", "SM_UrchinSpines", (0, 0, 2)).part("Body", "SM_UrchinCrown", (0, 0, 26))
            .part(None, "SM_UrchinSpike", (100, -40, 55), rest=(0, -20, 0)))


def ray():
    r = Rig().joint("Body", None, (0, 0, 88)).part("Body", "SM_RayBody")
    for right in (-1, 1):
        left = right < 0
        r.joint("Wing", "Body", (2, 13 * right, 0), (0, 0, -9 * right)).part("Wing", "SM_RayWing", (0, 28 * right, 0), left)
        r.joint("Tip", "Wing", (-6, 54 * right, 0), (0, 0, -16 * right)).part("Tip", "SM_RayTip", (-6, 20 * right, 0), left)
        r.joint("Horn", "Body", (50, 13 * right, -3), (-8, -4 * right, 0)).part("Horn", "SM_RayHorn", (13, 0, 0), left)
    r.joint("Tail1", "Body", (-52, 0, 2), (4, 6, 0)).part("Tail1", "SM_RayTail", (-34, 0, 0))
    r.joint("Tail2", "Tail1", (-68, 0, 0), (4, 12, 0)).part("Tail2", "SM_RayTail", (-26, 0, 0), scale=(0.78, 0.6, 0.6))
    return r


def person(r, legs, hip, thigh, shin, knee, big=1.0):
    for right in (-1, 1):
        left = right < 0
        r.joint("Leg", "Body", (0, hip[0] * right, hip[1]), (11, 0, 0)).part("Leg", thigh, left=left, scale=big)
        r.joint("Knee", "Leg", (0, 0, -knee), (-20, 0, 0)).part("Knee", shin, left=left, scale=big)


def diver():
    r = Rig().joint("Body", None, (0, 0, 78)).part("Body", "SM_DiverBody")
    person(r, None, (16, 7), "SM_UsherThigh", "SM_UsherShin", 43)
    for right in (-1, 1):
        r.joint("Arm" + "LR"[right > 0], "Body", (0, 37 * right, 64), (14 if right < 0 else 26, 0, 0)).part("Arm" + "LR"[right > 0], "SM_UsherArm", left=right < 0)
    r.joint("Head", "Body", (3, 0, 70)).part("Head", "SM_DiverHelm")
    r.joint("Harpoon", "ArmR", (8, 0, -76), (-112, 0, 0)).part("Harpoon", "SM_DiverHarpoon")
    return r


def cantor():
    r = Rig().joint("Body", None, (0, 0, 6)).part("Body", "SM_ChimeRobe").joint("Head", "Body", (2, 0, 116)).part("Head", "SM_ChimeHead")
    r.joint("ArmL", "Body", (0, -24, 104), (24, 0, 0)).part("ArmL", "SM_ChimeArm", left=True)
    r.joint("ArmR", "Body", (0, 24, 104), (58, 0, 0)).part("ArmR", "SM_ChimeArm")
    return r.joint("Reed", "ArmR", (0, 0, -62), (-58, 0, 0)).part("Reed", "SM_CantorReed")


def siltling():
    r = Rig().joint("Body", None, (0, 0, 38)).part("Body", "SM_SiltlingBody").joint("Head", "Body", (30, 0, -3)).part("Head", "SM_SiltlingJaw", (8, 0, 0))
    for i in range(4):
        front, right = 1 if i < 2 else -1, -1 if i in (0, 3) else 1
        r.joint(f"Leg{i}", "Body", (20 * front, 17 * right, 0), (0, -34 * front * right, -72 * right)).part(f"Leg{i}", "SM_SiltlingThigh", left=right < 0)
        r.joint(f"Knee{i}", f"Leg{i}", (0, 0, -22), (0, 0, 62 * right)).part(f"Knee{i}", "SM_SiltlingShin", left=right < 0)
    return r


def usher():
    r = Rig().joint("Body", None, (0, 0, 78)).part("Body", "SM_UsherBody")
    person(r, None, (17, 7), "SM_UsherThigh", "SM_UsherShin", 43)
    r.joint("Head", "Body", (3, 0, 78)).part("Head", "SM_UsherHead")
    r.joint("ArmL", "Body", (0, -45, 72), (8, 0, 0)).part("ArmL", "SM_UsherArm", left=True)
    r.joint("ArmR", "Body", (0, 45, 72), (20, 0, 0)).part("ArmR", "SM_UsherArm")
    return r.joint("Maul", "ArmR", (38, 0, -74), (-82, 0, 0)).part("Maul", "SM_UsherMaul")


def angler():
    r = Rig().joint("Body", None, (0, 0, 82)).part("Body", "SM_AnglerBody").joint("Lure", "Body", (24, 0, 30)).part("Lure", "SM_AnglerLure", (28, 0, 16))
    for right in (-1, 1):
        r.joint("Wing", "Body", (-4, 29 * right, -4), (0, 0, -14 * right)).part("Wing", "SM_AnglerFin", (0, 19 * right, 0), right < 0)
    return r.joint("Tail", "Body", (-46, 0, 4), (0, 8, 0)).part("Tail", "SM_AnglerTail", (-34, 0, 0))


def swellcap():
    r = Rig().joint("Body", None, (0, 0, 12)).part("Body", "SM_SwellcapStem").part("Body", "SM_SwellcapCap", (0, 0, 42))
    return r.part(None, "SM_SwellcapFoot", (2, -14, 17), True).part(None, "SM_SwellcapFoot", (2, 14, 17))


def heron():
    r = Rig().joint("Body", None, (0, 0, 124)).part("Body", "SM_HeronBody")
    for right in (-1, 1):
        left = right < 0
        r.joint("Leg", "Body", (-4, 13 * right, -19), (-15 + 14 * right, 0, 0)).part("Leg", "SM_HeronThigh", left=left)
        r.joint("Knee", "Leg", (0, 0, -52), (29, 0, 0)).part("Knee", "SM_HeronShin", left=left)
        r.part("Body", "SM_HeronWing", (-8, 29 * right, 4), left)
    r.joint("Neck", "Body", (34, 0, 10), (-16, 0, 0)).part("Neck", "SM_HeronNeck")
    return r.joint("Head", "Neck", (14, 0, 82), (12, 0, 0)).part("Head", "SM_HeronHead")


def chime():
    r = Rig().joint("Body", None, (0, 0, 6)).part("Body", "SM_ChimeRobe").joint("Head", "Body", (2, 0, 116)).part("Head", "SM_ChimeHead")
    r.joint("ArmL", "Body", (0, -24, 104), (20, 0, 0)).part("ArmL", "SM_ChimeArm", left=True)
    r.joint("ArmR", "Body", (0, 24, 104), (72, 0, 0)).part("ArmR", "SM_ChimeArm")
    return r.joint("Bell", "ArmR", (0, 0, -62), (-72, 0, 0)).part("Bell", "SM_ChimeBell")


def meridian():
    r = Rig().joint("Body", None, (0, 0, 262)).part("Body", "SM_MeridianCore").part("Body", "SM_MeridianEye", (66, 0, -6))
    r.part("Body", "SM_MeridianRingOuter", rest=(6, 0, 0)).part("Body", "SM_MeridianRingInner", rest=(-10, 0, 14))
    for i in range(3):
        yaw = 60 + 120 * i
        c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        r.joint(f"Leg{i}", "Body", (62 * c, 62 * s, -58), (54, yaw, 0)).part(f"Leg{i}", "SM_MeridianThigh")
        r.joint(f"Knee{i}", f"Leg{i}", (0, 0, -122), (-61, 0, 0)).part(f"Knee{i}", "SM_MeridianShin")
    return r


def bloom():
    r = Rig().part(None, "SM_BloomRoot").joint("Body", None, (0, 0, 70)).part("Body", "SM_BloomStalk").part("Body", "SM_BloomHeart", (58, 0, 150))
    return r.part("Body", "SM_BloomCrown", (0, 0, 235))


def lampwright():
    r = Rig().joint("Body", None, (0, 0, 150)).part("Body", "SM_LampwrightBody").joint("Head", "Body", (26, 0, 142)).part("Head", "SM_LampwrightHead")
    person(r, None, (40, 36), "SM_UsherThigh", "SM_UsherShin", 94, 2.2)
    for right in (-1, 1):
        r.joint("Arm" + "LR"[right > 0], "Body", (6, 84 * right, 132), (16 if right < 0 else 62, 0, 0)).part("Arm" + "LR"[right > 0], "SM_UsherArm", left=right < 0, scale=2.1)
    hand = r.joints["ArmR"] @ Vector((0, 0, -160))
    for i in range(5):
        r.parts.append(("SM_LampwrightLink", T(hand.x, hand.y, hand.z - 26 * i) @ RZ(90 * (i % 2))))
    r.parts.append(("SM_LampwrightLamp", T(hand.x, hand.y, hand.z - 26 * 5)))
    return r.part(None, "SM_LampwrightPost", (120, -190, 0))


def nacre():
    r = Rig().joint("Body", None, (0, 0, 138)).part("Body", "SM_NacreShell", (-36, 0, 34)).joint("Soft", "Body", (78, 0, -40)).part("Soft", "SM_NacreHood", (24, 0, 6))
    for right in (-1, 1):
        left = right < 0
        r.joint("Eye", "Soft", (44, 62 * right, 18), (0, 20 * right, 0)).part("Eye", "SM_NacreEye", left=left)
        r.joint("Arm", "Body", (66, 96 * right, -44), (8, 40 * right, 0)).part("Arm", "SM_NacreArm", (44, 0, 0), left)
        r.joint("Claw", "Arm", (94, 0, 0), (-12, -58 * right, 0)).part("Claw", "SM_NacreClaw", (66, 0, 0), left)
        r.joint("Pincer", "Claw", (58, 0, 22), (8, 0, 0)).part("Pincer", "SM_NacrePincer", (42, 0, 6), left)
    for i in range(6):
        aside, upper = (i % 3 - 1) * 34, i < 3
        r.joint("Root", "Soft", (76, aside, -12 if upper else -32), (-4 if upper else -26, aside * 0.55, 0)).part("Root", "SM_NacreFeeler", (36, 0, 0), aside < 0)
        r.joint("Tip", "Root", (72, 0, 0), (16 if upper else 24, 0, 0)).part("Tip", "SM_NacreFeelerTip", (34, 0, 0), aside < 0)
    walkers(r, "Body", "SM_NacreThigh", "SM_NacreShin", (58, -34, 78, -58), 92, 28, 118, 108)
    return r.part(None, "SM_NacrePearl", (330, 40, 28))


# ==== Version three: rigs ====
# Where the drawn origin of each part sits, seen from the pivot the export gives it: x, y (Unreal), z.
SEAT = {
    "SM_JellyBell": (0, -0, 3.2),
    "SM_JellyArm": (-0.1, 0.7, 0.3),
    "SM_JellyThread": (0.1, 0.1, 0.1),
    "SM_BoarChest": (-17.3, 0.7, 3.5),
    "SM_BoarHaunch": (-3.7, -2.6, -2.7),
    "SM_BoarHead": (-9.4, -0, -1.6),
    "SM_BoarJaw": (-6.1, 0, -4),
    "SM_BoarArm": (-5.2, 0, 5),
    "SM_BoarFore": (0.5, -0, 0.2),
    "SM_BoarThigh": (-2.8, -0.7, 4.7),
    "SM_BoarShank": (0.1, -0, 1.7),
    "SM_BoarTail": (-2.9, -0, 0.2),
    "SM_EeletHead": (0.3, -0, 2.2),
    "SM_EeletBody": (-0, -0, 1.9),
    "SM_EeletTail": (-4, -0, 0),
    "SM_EeletFin": (-0.9, -0.3, 0),
    "SM_OwlBody": (-5.3, 0, 0.6),
    "SM_OwlHead": (0.5, -0, 4.6),
    "SM_OwlWing": (-4.5, 1.8, 0.7),
    "SM_OwlTip": (-7.2, 0, 0.3),
    "SM_OwlTail": (0.9, -0, 0.2),
    "SM_OwlFoot": (3, -0, 1.6),
    "SM_EngineBoiler": (-0.8, -0, 9),
    "SM_EngineStack": (0, 0.7, -0.5),
    "SM_EngineDoor": (9.8, -2.9, 0),
    "SM_EngineCore": (0, -0, 0),
    "SM_EngineThigh": (3.1, -0, 11.7),
    "SM_EngineShin": (-0, 0, 9.8),
    "SM_EngineStump": (0, -0, 11.7),
    "SM_EngineCoal": (1.3, -1.5, -0.1),
}


class Seated(Rig):
    def part(self, joint, mesh, at=(0, 0, 0), left=False, scale=1.0, rest=(0, 0, 0)):
        x, y, z = SEAT[mesh]
        return super().part(joint, mesh, (at[0] + x * scale, at[1] + (-y if left else y) * scale, at[2] + z * scale), left, scale, rest)


def jelly():
    r = Seated().joint("Body", None, (0, 0, 118)).part("Body", "SM_JellyBell")
    for i in range(4):
        a = math.radians(45 + 90 * i)
        r.joint(f"H{i}", "Body", (11 * math.cos(a), 11 * math.sin(a), -4), (6 * math.cos(a), 45 + 90 * i, 0)).part(f"H{i}", "SM_JellyArm")
    for i in range(8):
        a = math.radians(45 * i)
        r.joint(f"T{i}", "Body", (43 * math.cos(a), 43 * math.sin(a), -14), (0, 45 * i, 0)).part(f"T{i}", "SM_JellyThread")
    return r


def boar():
    r = Seated().joint("Body", None, (0, 0, 74)).part("Body", "SM_BoarChest", (14, 0, 2))
    r.joint("Spine1", "Body", (-14, 0, 0)).part("Spine1", "SM_BoarHaunch", (-26, 0, -3))
    r.joint("Head", "Body", (54, 0, -2), (-10, 0, 0)).part("Head", "SM_BoarHead", (24, 0, 0))
    r.joint("Jaw", "Head", (18, 0, -14), (-8, 0, 0)).part("Jaw", "SM_BoarJaw", (16, 0, -4))
    for i in range(4):
        front, right = i < 2, -1 if i in (0, 3) else 1
        r.joint(f"Leg{i}", "Body" if front else "Spine1", (32, 22 * right, -10) if front else (-34, 20 * right, -8), (-18 if front else 26, 0, 0))
        r.part(f"Leg{i}", "SM_BoarArm" if front else "SM_BoarThigh", left=right < 0)
        r.joint(f"Knee{i}", f"Leg{i}", (0, 0, -31 if front else -34), (24 if front else -40, 0, 0))
        r.part(f"Knee{i}", "SM_BoarFore" if front else "SM_BoarShank", left=right < 0)
    return r.joint("Tail", "Spine1", (-66, 0, 8), (40, 0, 0)).part("Tail", "SM_BoarTail", (-15, 0, 0))


def eelets():
    r = Seated()
    for n, (x, y, z, yaw) in enumerate(((0, 0, 44, 6), (-46, 34, 36, -4), (-52, -36, 50, 12), (-104, 6, 40, 0), (34, 58, 46, 10))):
        r.joint(f"B{n}", None, (x, y, z), (0, yaw, 0)).part(f"B{n}", "SM_EeletBody").joint(f"H{n}", f"B{n}", (12, 0, 0), (0, -8, 0)).part(f"H{n}", "SM_EeletHead", (13, 0, 0))
        r.joint(f"S{n}", f"B{n}", (-12, 0, 0), (0, 16, 0)).part(f"S{n}", "SM_EeletBody", (-12, 0, 0), scale=0.86)
        r.joint(f"T{n}", f"S{n}", (-24, 0, 0), (0, -26, 0)).part(f"T{n}", "SM_EeletTail", (-16, 0, 0))
        for right in (-1, 1):
            r.joint("F", f"B{n}", (8, 4 * right, -1), (0, 0, 12 * right)).part("F", "SM_EeletFin", (0, 9 * right, 0), right < 0)
    return r


def owl():
    r = Seated().joint("Body", None, (0, 0, 120)).part("Body", "SM_OwlBody").joint("Head", "Body", (26, 0, 12)).part("Head", "SM_OwlHead", (8, 0, 4))
    for right in (-1, 1):
        left = right < 0
        r.joint("Wing", "Body", (8, 13 * right, 9), (0, 0, -10 * right)).part("Wing", "SM_OwlWing", (0, 45 * right, 0), left)
        r.joint("Tip", "Wing", (2, 88 * right, 0), (0, 0, -8 * right)).part("Tip", "SM_OwlTip", (-2, 40 * right, 0), left)
        r.joint("Foot", "Body", (4, 9 * right, -15), (-24, 0, 0)).part("Foot", "SM_OwlFoot", left=left)
    return r.joint("Tail", "Body", (-26, 0, 4), (-6, 0, 0)).part("Tail", "SM_OwlTail", (-22, 0, 0))


def engine_body(broken=()):
    r = Seated().joint("Body", None, (0, 0, 216)).part("Body", "SM_EngineBoiler").part("Body", "SM_EngineStack", (-66, 0, 84))
    r.joint("Core", "Body", (84, 0, 0)).part("Core", "SM_EngineCore")
    r.joint("Door", "Body", (120, -66, 0), (0, 0 if not broken else -112, 0)).part("Door", "SM_EngineDoor", (0, 66, 0))
    for i, yaw in enumerate((-42, 42, 138, -138)):
        c, s = math.copysign(76, math.cos(math.radians(yaw))), math.copysign(78, math.sin(math.radians(yaw)))
        r.joint(f"Leg{i}", "Body", (c, s, -36), (60, yaw, 0)).part(f"Leg{i}", "SM_EngineStump" if i in broken else "SM_EngineThigh")
        if i not in broken:
            r.joint(f"Knee{i}", f"Leg{i}", (0, 0, -112), (-67, 0, 0)).part(f"Knee{i}", "SM_EngineShin")
    return r


def engine():
    return engine_body()


def engine_open():
    return engine_body((0, 1, 2, 3))


# ==== Version three: rigs end ====

BODIES = {
    "Kelp Hound": hound, "Lantern Crab": crab, "Gutter Eel": eel, "Cinder Moth": moth, "Glass Urchin": urchin, "Ink Ray": ray,
    "Drowned Diver (stand-in)": diver, "Tide Cantor (stand-in)": cantor, "Siltling": siltling, "Brass Usher (stand-in)": usher, "Wick Angler": angler,
    "Chime Tender (stand-in)": chime, "Swellcap": swellcap, "Glass Heron": heron, "The Lampwright (stand-in)": lampwright, "Mother Nacre": nacre,
    "Old Meridian": meridian, "The Underbloom": bloom,
    "Bell Jelly": jelly, "Rust Boar": boar, "Mirror Eelets": eelets, "Star Owl": owl, "Orphan Engine": engine, "Orphan Engine, broken": engine_open,
}
