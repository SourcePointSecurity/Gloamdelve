"""The kit of the weapons of round four, second part: blades, carved bodies, handles, ornaments. Used by art4b_weapons.py.

Every weapon is drawn round its grip: the fist closes at the origin, Z runs to the thumb (up the shaft), X to the knuckles.
Three grades share the parts: 0 Plain, 1 Fine, 2 Wondrous. A number (seed) picks handles, collars, pommels and small sizes, so that
the same drawing gives as many brothers as one likes. Seed 1 is the hand-picked one of each kind.
"""
import math
import os
import random
import sys
import zlib

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import numpy as np  # noqa: E402
import kit_common as kc  # noqa: E402
import kit_hd_core as core  # noqa: E402
import kit_hd_props as hp  # noqa: E402
from kit_common import RX, RY, RZ, SC, T, TAU, aim, curve, lerp, polar, smooth01, table, wob  # noqa: E402,F401
from mathutils import Matrix, Vector  # noqa: E402

GRADES = ("Plain", "Fine", "Wondrous")
SKIN = ("Plain", "Gilded", "Storied")                          # the rarity whose metal and light each grade ships with
I4 = Matrix.Identity(4)
X_AXIS = RY(90)
raw = kc.Kit.sweep                                             # the tube without the smoothing of the finer kit
MOTIFS = ("wave", "ray", "fin", "flame", "feather", "kelp", "scroll")


def xz(points):
    return [Vector((p[0], 0, p[1])) for p in points]


def arc(r, a0, a1, n, at=(0, 0), sx=1.0, sz=1.0):
    """Points in the XZ plane on a circle, angles from +X towards +Z."""
    return [Vector((at[0] + sx * r * math.cos(math.radians(lerp(a0, a1, i / n))), 0, at[1] + sz * r * math.sin(math.radians(lerp(a0, a1, i / n))))) for i in range(n + 1)]


class WKit(hp.HdKit):
    def __init__(self, name, main, hi, rich, motif="wave", seed=1):
        super().__init__(name, main, hi, SKIN[rich])
        self.rich, self.seed, self.motif = rich, seed, motif
        self.T, self.H = "Trim_" + self.grade, "Heart_" + self.grade
        self.kind = name
        self.rng = random.Random(zlib.crc32(("%s %d" % (name, seed)).encode()))
        self.facts = {}
        self.ao = 0.85                                         # a little lighter in the corners: these are seen small

    # ---- numbers
    def dice(self, key):
        return random.Random(zlib.crc32(("%s|%d|%s" % (self.kind, self.seed, key)).encode()))

    def pick(self, key, *ways):
        """The first way is the one of seed 1; the others belong to the brothers. The same for all three grades."""
        return ways[0] if self.seed == 1 else self.dice(key).choice(ways)

    def vary(self, key, value, by=0.12):
        return value if self.seed == 1 else value * (1 + self.dice(key).uniform(-by, by))

    def n(self, hi, lo):
        return hi if self.hi else lo

    def tip(self, x, y, z):
        self.facts["tip"] = (x, y, z)

    def light(self, x, y, z):
        self.facts["light"] = (x, y, z)

    def second(self, x, y, z):
        self.facts["second"] = (x, y, z)

    # ---- bodies
    def blade(self, back, edge, t, mat="Steel", n=None, both=False, fuller=0.55, nick=1.0, hammer=1.0, teeth=None, M=None, grow=None, sh=1.0, **kw):
        """A forged blade between two lines in the XZ plane, thickness t along Y. back and edge: (x, z) points from root to tip.
        both: sharp on both sides. fuller: how deep the hollow is (1: none). teeth(s): how far the edge stands out at s in 0..1.
        grow(s): share of the thickness along the length."""
        n = n or 40
        if not self.hi:
            n = max(10, int(n * 0.5))
        B, E = curve(xz(back), n + 1), curve(xz(edge), n + 1)
        if both:
            rows = [(0, 0.03), (0.05, 0.22), (0.20, 0.86), (0.26, 1.0), (0.34, 1.0), (0.40, fuller), (0.60, fuller), (0.66, 1.0), (0.74, 1.0), (0.80, 0.86), (0.95, 0.22), (1, 0.03)]
        else:
            rows = [(0, 0.62), (0.025, 0.92), (0.06, 1.0), (0.17, 1.0), (0.22, fuller), (0.44, fuller), (0.50, 0.97), (0.66, 0.90), (0.70, 0.80), (0.93, 0.20), (1, 0.03)]
        if not self.hi:
            rows = [r for i, r in enumerate(rows) if both or i not in (1, 7)]
        wide = max((e - b).length for b, e in zip(B, E))
        seed = zlib.crc32(self.kind.encode()) % 97 + self.seed
        verts, wears, m = [], [], len(rows)
        for i in range(n + 1):
            s = i / n
            w = (E[i] - B[i]).length
            out = (E[i] - B[i]).normalized() if w > 1e-4 else Vector((1, 0, 0))
            th = t * 0.5 * (grow(s) if grow else lerp(1.0, 0.62, s)) * min(1.0, 0.18 + 1.25 * w / wide)
            bite = 0.0
            if self.hi and nick:
                q = wob((s * 40, seed, 0), 1.4, 3)
                bite = -0.030 * wide * nick * max(0.0, q - 0.32) * 3
            far = teeth(s) if teeth else 0.0
            ring = []
            for side in (1, -1):
                for u, h in (rows if side > 0 else rows[::-1]):
                    p = B[i].lerp(E[i], u)
                    if u > 0.9:
                        p = p + out * (far + bite) * (u - 0.9) * 10
                    elif u < 0.1 and both:
                        p = p - out * (far + bite) * (0.1 - u) * 10
                    y = side * th * h
                    if self.hi and hammer and 0.1 < u < 0.7:
                        y += side * t * 0.030 * hammer * wob(p, 0.16 * wide + 0.6, seed)
                    ring.append(Vector((p.x, y, p.z)))
                    wears.append(1.0 if u > 0.92 or (both and u < 0.08) else 0.55 if (h >= 0.97 or u < 0.03) else 0.12)
            verts += ring
        k = 2 * m
        faces = [(i * k + a, i * k + (a + 1) % k, (i + 1) * k + (a + 1) % k, (i + 1) * k + a) for i in range(n) for a in range(k)]
        faces += [tuple(range(k)), tuple(reversed(range(n * k, (n + 1) * k)))]
        self.put(verts, faces, mat, ang=24, wear=wears, M=M, sh=sh, **kw)

    def edge_light(self, back, edge, t, share=0.12, M=None, mat=None, teeth=None, both=False, n=None):
        """Light along the edge of a blade: a thin second blade that stands a little out of the first."""
        n = n or 40
        B, E = curve(xz(back), n + 1), curve(xz(edge), n + 1)
        for a, b in (((B, E),) if not both else ((B, E), (E, B))):
            inner = [(p.lerp(q, 1 - share)) for p, q in zip(a, b)]
            outer = [q + (q - p).normalized() * 0.03 * (q - p).length if (q - p).length > 1e-4 else q for p, q in zip(a, b)]
            self.blade([(p.x, p.z) for p in inner], [(p.x, p.z) for p in outer], t, mat or self.H, n, nick=0, hammer=0, fuller=1.0, M=M, teeth=teeth)

    def sculpt(self, mark, voxel=0.6, mat=None, disp=None, smooth=3, most=26000, few=1500, sh=None, gain=2.2, ang=70, **kw):
        """Melts everything drawn since mark into one body (voxel remesh), carves it with disp(P, N) and thins it out again."""
        v0, f0 = mark
        verts, faces = [tuple(p) for p in self.v[v0:]], [tuple(i - v0 for i in f) for f in self.f[f0:]]
        mat = mat or self.mats[self.fm[f0]]
        del self.v[v0:], self.f[f0:]
        for x in (self.fm, self.fs, self.fa, self.fr, self.fw, self.fc, self.fp, self.fu, self.fo):
            del x[f0:]
        import bmesh
        me = bpy.data.meshes.new("clay")
        me.from_pydata(verts, [], faces)
        bm = bmesh.new()
        bm.from_mesh(me)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        bm.to_mesh(me)
        bm.free()
        obj = bpy.data.objects.new("clay", me)
        bpy.context.scene.collection.objects.link(obj)
        melt = obj.modifiers.new("melt", "REMESH")
        melt.mode, melt.voxel_size = "VOXEL", voxel if self.hi else voxel * 1.7
        if smooth:
            soft = obj.modifiers.new("soft", "SMOOTH")
            soft.factor, soft.iterations = 0.5, smooth
        bpy.context.view_layer.update()
        V, F, N = core.evaluated(obj)
        obj.modifiers.clear()
        if disp is not None:
            V = V + N * np.asarray(disp(V, N))[:, None] * (1.0 if self.hi else 0.9)
        me2 = bpy.data.meshes.new("clay2")
        me2.from_pydata(V.tolist(), [], F.tolist())
        old, obj.data = obj.data, me2
        bpy.data.meshes.remove(old)
        goal = most if self.hi else few
        if len(F) > goal:
            thin = obj.modifiers.new("thin", "DECIMATE")
            thin.ratio = goal / len(F)
        bpy.context.view_layer.update()
        V, F, N = core.evaluated(obj)
        k = core.curvature(V, F, N)
        bpy.data.objects.remove(obj)
        bpy.data.meshes.remove(me2)
        wear = np.clip((k - 0.04) * gain, 0, 1)
        dirt = np.clip(1.0 + k * 1.1, 0.55, 1.06) * (sh or 1.0)
        self.put(V.tolist(), F.tolist(), mat, ang=ang, wear=wear.tolist(), sh=dirt.tolist(), **kw)

    def disc(self, M, r, height, t=1.0, rings=16, seg=72, r0=0.0, mat=None, ang=50, **kw):
        """Embossed round plate that looks along +Z of M. r: number or fn(degrees); height(part of radius, degrees) in cm; t thickness."""
        rad = r if callable(r) else (lambda a: r)
        self.sheet(lambda u, v: polar(rad(360 * u) * lerp(max(0.012, r0), 1.0, v), 360 * u, height(lerp(r0, 1.0, v), 360 * u)), seg, rings, t=t, wrap=True, M=M, mat=mat, ang=ang, **kw)

    def slab(self, outline, t, c, M=None, mat=None, bulge=0.0, **kw):
        """Plate with broken edges from an outline in the XZ plane, thick along Y."""
        self.plate(outline, t, c=c, M=(M or I4) @ RX(90), mat=mat, **kw)

    # ---- handles
    def drift(self, z0, z1, r, mat="Wood", bend=1.0, knots=5, seed=0, path=None, most=16000, few=900):
        """Driftwood: twisted fibres, knots, hollows washed out."""
        mark = self.mark()
        path = path or [(bend * 1.4 * math.sin(i * 1.7 + seed) * min(1, abs(lerp(z0, z1, i / 9)) / 24), bend * 1.2 * math.cos(i * 2.3 + seed) * min(1, abs(lerp(z0, z1, i / 9)) / 24), lerp(z0, z1, i / 9)) for i in range(10)]
        line = curve(path, 40)
        raw(self, line, r if callable(r) else (lambda t: r * (1.05 + 0.12 * math.sin(9 * t + seed))), 12, mat=mat)
        dice = self.dice("knots%d" % seed)
        for i in range(knots):
            j = dice.randrange(4, 36)
            p = line[j]
            if abs(p.z) < 13:
                continue
            a = dice.uniform(0, 360)
            rr = r(j / 39) if callable(r) else r
            raw(self, [p, p + Vector(polar(rr * 1.0, a, rr * 0.5)), p + Vector(polar(rr * 1.7, a, rr * 1.2))], [rr * 0.75, rr * 0.6, rr * 0.38], 9, mat=mat)

        def fibres(P, N):
            a = np.arctan2(P[:, 1], P[:, 0]) + P[:, 2] * 0.045
            Q = np.stack([np.cos(a) * 3, np.sin(a) * 3, P[:, 2] * 0.10], -1)
            rr = 2.6 if callable(r) else r
            return rr * (0.13 * core.fbm(Q, 0.9, 3 + seed, 4) - 0.10 * core.sm(0.1, 0.45, core.fbm(Q * np.array([1, 1, 0.5]), 0.8, 9 + seed, 2)))
        self.sculpt(mark, 0.42, mat, fibres, 2, most, few, gain=2.6)

    def rungs(self, prof):
        """More rings along a long profile, so that the shadow under a collar does not run down the whole pole."""
        step, out = self.n(3.0, 7.0), [prof[0]]
        for a, b in zip(prof, prof[1:]):
            n = max(1, int(abs(b[1] - a[1]) / step))
            out += [(lerp(a[0], b[0], i / n), lerp(a[1], b[1], i / n)) for i in range(1, n + 1)]
        return out

    def shaft(self, z0, z1, r, style=None, mat="Wood", key="shaft"):
        """A pole from z0 to z1. The styles are parts that all kinds share."""
        style = style or self.pick(key, "turned", "octagon", "twisted", "fluted", "pipe", "drift", "bound")
        h = z1 - z0
        if style == "turned":
            beads = max(1, int(h / 34))
            prof = [(r * 0.98, z0)]
            for i in range(beads):
                z = z0 + h * (i + 1) / (beads + 1)
                if abs(z) < 12:
                    continue
                prof += [(r * 1.02, z - r * 2.4), (r * 0.80, z - r * 1.7), (r * 1.25, z - r * 0.9), (r * 1.34, z), (r * 1.25, z + r * 0.9), (r * 0.80, z + r * 1.7), (r * 1.02, z + r * 2.4)]
            prof.append((r * 0.94, z1))
            self.lathe(self.rungs(prof), 16, mat=mat)
        elif style == "octagon":
            kc.Kit.lathe(self, self.rungs([(r * 1.08, z0), (r * 1.12, z0 + h * 0.3), (r * 1.02, z1)]), 8, mat=mat, ang=20, wear=0.35)
        elif style in ("twisted", "fluted"):
            steps, sides, turns = self.n(int(h / 1.6), int(h / 7)), self.n(24, 10), h / (r * 16) if style == "twisted" else 0.0
            lobes = 3 if style == "twisted" else 6
            verts, wears = [], []
            for i in range(steps + 1):
                z = lerp(z0, z1, i / steps)
                for s in range(sides):
                    a = TAU * s / sides
                    k = abs(math.sin(a * lobes / 2))
                    q = a + TAU * turns * i / steps
                    rr = r * (0.84 + 0.30 * k)
                    verts.append((rr * math.cos(q), rr * math.sin(q), z))
                    wears.append(0.7 if k > 0.93 else 0.0)
            faces = [(i * sides + s, i * sides + (s + 1) % sides, (i + 1) * sides + (s + 1) % sides, (i + 1) * sides + s) for i in range(steps) for s in range(sides)]
            faces += [tuple(reversed(range(sides))), tuple(range(steps * sides, (steps + 1) * sides))]
            self.put(verts, faces, mat, ang=60, wear=wears)
        elif style == "pipe":
            self.lathe(self.rungs([(r * 0.92, z0), (r * 0.92, z1)]), 14, mat="Steel" if mat == "Wood" else mat)
            for i in range(int(h / 26) + 1):
                z = z0 + r + (h - 2 * r) * i / max(1, int(h / 26))
                if abs(z) < 11:
                    continue
                self.lathe([(r * 0.9, z - r * 1.3), (r * 1.3, z - r * 1.2), (r * 1.3, z - r * 0.5), (r * 1.12, z - r * 0.4), (r * 1.12, z + r * 0.4), (r * 1.3, z + r * 0.5), (r * 1.3, z + r * 1.2), (r * 0.9, z + r * 1.3)], 14, mat="Brass")
                for a in (0, 120, 240):
                    self.screw(polar(r * 1.28, a, z), polar(1, a), r * 0.22)
        elif style == "drift":
            self.drift(z0, z1, r, mat)
        elif style == "bound":
            for a in (0, 120, 240):
                raw(self, [Vector(polar(r * 0.56, a + 60 * i / 8, lerp(z0, z1, i / 8))) for i in range(9)], r * 0.56, self.n(12, 6), mat=mat)
            for i in range(int(h / 15)):
                z = z0 + 5 + (h - 10) * i / max(1, int(h / 15) - 1)
                if abs(z) > 12:
                    self.wind(z - 1.6, z + 1.6, r * 1.14, 0.45, "Linen")

    def wind(self, z0, z1, r, w, mat="Linen", M=None):
        """Cord laid tightly round and round."""
        n = max(2, int((z1 - z0) / (w * 1.9)))
        steps = self.n(14, 7)
        raw(self, [Vector(polar(r, 360 * i / steps, lerp(z0, z1, i / (n * steps)))) for i in range(n * steps + 1)], w, self.n(6, 4), mat=mat, M=M)

    def grip(self, z0, z1, r, style=None, mat="Leather", M=None, key="grip"):
        """Where the hand closes."""
        style = style or self.pick(key, "wrap", "cross", "ribs", "scales")
        M = M or I4
        h = z1 - z0
        if style == "wrap":                                    # a strap that overlaps itself like tiles
            w = r * 1.15
            turns = max(3, int(h / w))
            steps = self.n(20, 9)
            verts, wears, total = [], [], turns * steps
            for i in range(total + 1):
                z = lerp(z0 + w * 0.55, z1 - w * 0.55, i / total)
                a = 360 * i / steps
                for dz, dr, wr in ((-0.62, 1.03, 0.1), (-0.56, 1.24, 0.8), (-0.2, 1.22, 0.15), (0.5, 1.10, 0.0), (0.62, 1.02, 0.0)):
                    verts.append(polar(r * dr, a, z + dz * w))
                    wears.append(wr)
            faces = [(i * 5 + s, (i + 1) * 5 + s, (i + 1) * 5 + s + 1, i * 5 + s + 1) for i in range(total) for s in range(4)]      # an open strip: its outside must look outward
            self.lathe([(r * 1.03, z0), (r * 1.03, z1)], 14, mat=mat, M=M, sh=0.6)
            self.put(verts, faces, mat, ang=50, wear=wears, M=M, open_=True)
        elif style == "cross":
            self.lathe([(r * 0.9, z0), (r * 1.06, z0 + 0.6), (r * 1.10, (z0 + z1) / 2), (r * 1.06, z1 - 0.6), (r * 0.9, z1)], 14, mat=mat, M=M)
            turns = h / (r * 3.4)
            n = int(turns * self.n(18, 8))
            for s in (-1, 1):
                raw(self, [Vector(polar(r * 1.13 + 0.10 * r * math.sin(i * 0.9 + s), s * 360 * turns * i / n, lerp(z0 + 0.5, z1 - 0.5, i / n))) for i in range(n + 1)], r * 0.15, self.n(6, 4), mat="Linen", M=M)
        elif style == "ribs":
            count = max(4, int(h / (r * 0.72)))
            prof = [(r * 0.85, z0)]
            for i in range(count):
                a, b = lerp(z0, z1, i / count), lerp(z0, z1, (i + 1) / count)
                prof += [(r * 0.98, lerp(a, b, 0.08)), (r * 1.16, lerp(a, b, 0.32)), (r * 1.16, lerp(a, b, 0.68)), (r * 0.98, lerp(a, b, 0.92))]
            self.lathe(prof + [(r * 0.85, z1)], 14, mat=mat, M=M)
        elif style == "scales":
            self.lathe([(r * 1.0, z0), (r * 1.08, (z0 + z1) / 2), (r * 1.0, z1)], 14, mat=mat, M=M, sh=0.6)
            rows, around = int(h / (r * 0.62)), 8
            if self.hi:
                for j in range(rows):
                    for i in range(around):
                        a, z = 360 * (i + 0.5 * (j % 2)) / around, z0 + h * (j + 0.5) / rows
                        self.ball((r * 0.34, r * 0.84, r * 0.86), M=M @ RZ(a) @ T(r * 1.06, 0, z) @ RY(-10), seg=8, rows=5, mat=mat)
            else:
                self.lathe([(r * 1.14, z0 + 0.3), (r * 1.18, (z0 + z1) / 2), (r * 1.14, z1 - 0.3)], 10, mat=mat, M=M)
        for z, s in ((z0, -1), (z1, 1)):
            self.collar(z, r, "bead", M=M)

    def collar(self, z, r, style=None, mat=None, M=None, key="collar", big=1.0):
        """A moulding round a shaft of radius r at height z."""
        style = style or self.pick(key, "castle", "petal", "cone", "bead")
        mat = mat or ("Brass" if self.rich == 0 else self.T)
        M = (M or I4) @ T(0, 0, z)
        b = r * big
        if style == "bead":
            self.lathe([(r * 0.85, -b * 0.42), (r + b * 0.22, -b * 0.36), (r + b * 0.36, 0), (r + b * 0.22, b * 0.36), (r * 0.85, b * 0.42)], 14, M=M, mat=mat)
        elif style == "cone":
            self.lathe([(r * 0.85, -b * 1.3), (r + b * 0.12, -b * 1.2), (r + b * 0.20, -b * 0.6), (r + b * 0.62, b * 0.5), (r + b * 0.70, b * 0.9), (r + b * 0.5, b * 1.15), (r * 0.85, b * 1.1)], 16, M=M, mat=mat)
        elif style == "castle":
            self.lathe([(r * 0.85, -b * 1.0), (r + b * 0.42, -b * 0.95), (r + b * 0.42, -b * 0.5), (r + b * 0.18, -b * 0.35), (r + b * 0.18, b * 0.3), (r + b * 0.34, b * 0.4), (r + b * 0.34, b * 0.8), (r * 0.85, b * 0.85)], 16, M=M, mat=mat)
            for i in range(8 if self.hi or self.rich else 6):
                self.box((b * 0.30, b * 0.46, b * 0.62), M=M @ RZ(360 * i / (8 if self.hi or self.rich else 6)) @ T(r + b * 0.24, 0, b * 0.95), c=b * 0.07, mat=mat)
        elif style == "petal":
            self.lathe([(r * 0.85, -b * 1.1), (r + b * 0.30, -b * 1.0), (r + b * 0.38, -b * 0.6), (r + b * 0.1, -b * 0.2), (r * 0.85, 0)], 14, M=M, mat=mat)
            for i in range(6):
                a = 60 * i
                self.tongue([polar(r * 0.95, a, -b * 0.7), polar(r + b * 0.40, a, b * 0.2), polar(r + b * 0.62, a, b * 1.2), polar(r + b * 1.05, a, b * 1.9)], (b * 0.42, b * 0.52, b * 0.36, b * 0.04), 0.24, mat, M=M, up=polar(1, a + 90))

    def pommel(self, z, r, style=None, M=None, key="pommel"):
        """The foot of a shaft, grows away from the hand (downwards)."""
        style = style or self.pick(key, "spike", "ball", "drum", "claw")
        M = (M or I4) @ T(0, 0, z) @ RX(180)
        mat = "Brass" if self.rich == 0 else self.T
        if style == "spike":
            self.lathe([(r * 0.8, -r * 1.2), (r * 1.30, -r), (r * 1.34, -r * 0.2), (r * 1.0, r * 0.3), (r * 1.18, r * 0.8), (r * 0.55, r * 2.2), (0, r * 4.2)], 14, M=M, mat=mat)
        elif style == "ball":
            self.lathe([(r * 0.8, -r * 1.2), (r * 1.25, -r), (r * 1.0, -r * 0.2), (r * 1.55, r * 0.7), (r * 1.55, r * 1.3), (r * 0.8, r * 2.2), (0, r * 2.4)], 16, M=M, mat=mat)
        elif style == "drum":
            self.lathe([(r * 0.8, -r * 1.2), (r * 1.45, -r), (r * 1.45, r * 1.0), (r * 1.2, r * 1.3), (0, r * 1.35)], 16, M=M, mat=mat)
            for i in range(5):
                self.rivet(M @ Vector(polar(r * 1.44, 72 * i, 0)), M.to_3x3() @ Vector(polar(1, 72 * i)), r * 0.28, mat="Steel")
        else:
            self.lathe([(r * 0.8, -r * 1.2), (r * 1.4, -r), (r * 1.2, 0), (0, r * 0.4)], 14, M=M, mat=mat)
            self.ball(r * 2.0, M=M @ T(0, 0, r * 1.2), seg=12, rows=9, mat="Glass" if self.rich == 0 else self.H)
            for i in range(4):
                self.tongue([polar(r * 1.2, 90 * i, -r * 0.4), polar(r * 1.55, 90 * i, r * 1.0), polar(r * 0.7, 90 * i, r * 2.6)], (r * 0.36, r * 0.32, r * 0.06), 0.7, mat, M=M, up=polar(1, 90 * i + 90))
        if self.rich and style != "claw":
            self.torus(r * 1.38, r * 0.14, M=M @ T(0, 0, -r * 0.6), seg=18, sides=6, mat=self.H)

    # ---- ornament
    def leaf(self, M, s, motif=None, mat=None, glow=None):
        """One ornament that stands along +Z of M and leans to -X, s high. What it is depends on the motif."""
        motif = motif or self.motif
        mat = mat or (self.T if self.rich else "Brass")
        glow = self.rich == 2 if glow is None else glow
        if motif == "wave":                                    # a breaking wave
            pts = [(s * 0.30, 0, -s * 0.12), (s * 0.22, 0, s * 0.32), (s * 0.02, 0, s * 0.66), (-s * 0.30, 0, s * 0.84), (-s * 0.56, 0, s * 0.70), (-s * 0.56, 0, s * 0.48), (-s * 0.40, 0, s * 0.44)]
            self.tongue(pts, (s * 0.26, s * 0.24, s * 0.18, s * 0.12, s * 0.09, s * 0.06, s * 0.03), 0.42, mat, M=M, up=(1, 0, 0.2))
            self.tongue([(-s * 0.10, 0, -s * 0.12), (-s * 0.16, 0, s * 0.2), (-s * 0.34, 0, s * 0.34)], (s * 0.15, s * 0.10, s * 0.02), 0.5, mat, M=M, up=(1, 0, 0))
        elif motif == "ray":                                   # a point of a star, cut like a gem
            kc.Kit.lathe(self, [(0, -s * 0.12), (s * 0.15, s * 0.02), (s * 0.12, s * 0.3), (0, s * 1.05)], 4, M=M @ SC(1.0, 0.55, 1), mat=mat, ang=10, wear=0.3)
        elif motif == "fin":                                   # a webbed fin on three rays
            tips = ((-s * 0.72, s * 0.52), (-s * 0.42, s * 0.88), (s * 0.02, s * 1.0))
            for x, z in tips:
                self.tongue([(s * 0.22, 0, -s * 0.08), (lerp(0.22 * s, x, 0.5) + s * 0.06, 0, z * 0.55), (x, 0, z)], (s * 0.10, s * 0.07, s * 0.015), 0.8, mat, M=M)
            A, B = [Vector((x * 0.93, 0, z * 0.93)) for x, z in tips], Vector((s * 0.2, 0, -s * 0.05))

            def web(u, v):
                f = u * 2
                i = min(1, int(f))
                q = A[i].lerp(A[i + 1], f - i)
                return B.lerp(q, 0.08 + (0.92 - 0.42 * math.sin(math.pi * (f - i))) * v)
            self.sheet(web, 10, 4, t=s * 0.05, M=M, mat=self.H if glow else mat, sh=0.8)
        elif motif == "flame":
            self.tongue([(s * 0.18, 0, -s * 0.12), (s * 0.26, 0, s * 0.24), (-s * 0.06, 0, s * 0.52), (s * 0.02, 0, s * 0.78), (-s * 0.26, 0, s * 1.12)], (s * 0.16, s * 0.21, s * 0.15, s * 0.08, s * 0.01), 0.45, mat, M=M, up=(1, 0, 0))
        elif motif == "feather":
            for i, (f, a) in enumerate(((1.0, 0), (0.80, 17), (0.60, 35))):
                m = M @ RY(-a) @ T(-s * 0.05 * i, s * 0.03 * (i - 1), 0)
                self.tongue([(0, 0, -s * 0.12), (s * 0.05, 0, s * 0.35 * f), (0, 0, s * 0.75 * f), (-s * 0.12, 0, s * 1.05 * f)], (s * 0.08, s * 0.15, s * 0.13, s * 0.01), 0.22, mat, M=m, up=(1, 0, 0))
        elif motif == "kelp":
            for i, (f, a) in enumerate(((1.0, -8), (0.66, 24))):
                m = M @ RY(-a)
                self.tongue([(0, 0, -s * 0.12), (s * 0.14, 0, s * 0.2 * f), (-s * 0.08, 0, s * 0.5 * f), (s * 0.08, 0, s * 0.76 * f), (-s * 0.06, 0, s * 1.05 * f)], (s * 0.06, s * 0.12, s * 0.11, s * 0.08, s * 0.01), 0.3, mat, M=m, up=(1, 0, 0))
                self.ball(s * 0.17, M=m @ T(-s * 0.11, 0, s * 0.30 * f), seg=9, rows=6, mat=self.H if glow else mat)
        else:
            self.volute(M @ RZ(180) @ RX(90), s * 0.78, 1.3, 0.14, mat, stem=0.45)
            self.ball(s * 0.2, M=M @ T(-s * 0.44, 0, 0), seg=10, rows=7, mat=self.H if glow else mat)
        if glow and motif in ("wave", "flame", "feather", "ray"):
            raw(self, curve([(s * 0.16, 0, -s * 0.04), (s * 0.12, 0, s * 0.3), (-s * 0.10, 0, s * 0.62)], self.n(10, 5)), lambda t: s * 0.075 * (1 - 0.6 * t), 6, M=M @ SC(1, 1.0, 1), mat=self.H)

    def crown(self, M, r, n, size, tilt=20.0, motif=None, a0=0.0, turn=90.0, mat=None):
        """Ornaments in a ring round Z of M. tilt: how far they lean outward."""
        for i in range(n):
            self.leaf(M @ RZ(a0 + 360 * i / n) @ T(r, 0, 0) @ RY(tilt) @ RZ(turn), size, motif, mat)

    def jewel(self, M, r, cut=None, mat=None, claws=4, metal=None):
        """A stone in its setting, looks along +Z of M."""
        cut = cut or self.pick("cut", "dome", "table", "star")
        mat = mat or (self.H if self.rich else "Glass")
        metal = metal or (self.T if self.rich else "Brass")
        self.lathe([(r * 0.86, -r * 0.25), (r * 1.22, -r * 0.2), (r * 1.26, r * 0.12), (r * 1.10, r * 0.28), (r * 0.94, r * 0.24)], 20, closed=True, M=M, mat=metal)
        if cut == "dome":
            self.ball((r * 2.0, r * 2.0, r * 1.5), M=M, seg=16, rows=10, mat=mat)
        else:
            sides = 8 if cut == "table" else 6
            kc.Kit.lathe(self, [(0, -r * 0.2), (r * 0.98, r * 0.05), (r * 0.94, r * 0.25), (r * 0.55, r * 0.66), (0, r * (0.68 if cut == "table" else 1.0))], sides, M=M, mat=mat, ang=8)
        for i in range(claws):
            a = 360 * i / claws + 45
            self.tongue([polar(r * 1.15, a, -r * 0.1), polar(r * 1.16, a, r * 0.34), polar(r * 0.72, a, r * 0.70)], (r * 0.17, r * 0.15, r * 0.05), 0.8, metal, M=M)

    def dress(self, z0, z1, r, M=None):
        """What a grade adds along a round shaft."""
        M = M or I4
        h = z1 - z0
        if self.rich == 0:                                     # mended: a rope and an iron band
            self.wind(z0 + h * 0.12, z0 + h * 0.30, r * 1.12, r * 0.17, "Linen", M=M)
            for f in (0.62, 0.80):
                self.lathe([(r * 0.9, -r * 0.4), (r * 1.16, -r * 0.36), (r * 1.16, r * 0.36), (r * 0.9, r * 0.4)], 12, M=M @ T(0, 0, z0 + h * f), mat="Steel")
                self.rivet(M @ Vector((r * 1.12, 0, z0 + h * f)), M.to_3x3() @ Vector((1, 0, 0)), r * 0.24, mat="Steel")
            return
        steps = self.n(20, 9)
        turns = h / (r * (11 if self.rich == 1 else 8.5))
        n = max(4, int(turns * steps))
        ways = ((0, self.T, 0.24),) if self.rich == 1 else ((0, self.T, 0.27), (70, self.H, 0.17), (180, self.T, 0.27), (250, self.H, 0.17))
        for a0, mat, w in ways:
            raw(self, [Vector(polar(r * 1.06, a0 + 360 * turns * i / n, lerp(z0, z1, i / n))) for i in range(n + 1)], r * w, self.n(7, 4), mat=mat, M=M)
        for z in (z0, z1):
            self.collar(z, r, "bead" if self.rich == 1 else "castle", M=M)
        if self.rich == 2:
            for i in range(max(2, int(h / (r * 6)))):
                q = (i + 0.5) / max(2, int(h / (r * 6)))
                a = 360 * turns * q + 35
                self.leaf(M @ T(0, 0, lerp(z0, z1, q)) @ RZ(a) @ T(r * 1.0, 0, 0) @ RY(38) @ RZ(180), r * 1.7, glow=False)

    def swell(self, mark, at, f):
        """Everything drawn since mark grows f times round a point."""
        at = Vector(at)
        for i in range(mark[0], len(self.v)):
            self.v[i] = at + (self.v[i] - at) * f

    # ---- brothers: what a number changes on top of the choices inside each drawing
    def brother(self, hands):
        """A trinket, other stuffs and other proportions. The hand's place stays as it is; the sockets move along."""
        if hands != "Count":
            self.charm(hands)
        self.stuffs()
        self.stretch(hands)

    def charm(self, hands):
        d = self.dice("charm")
        low = min(p.z for p in self.v)
        at = {"Staff": Vector((0, -3.0, 34)), "Maul": Vector((0, -3.2, 28)), "Gun": Vector((16, 0, 3.0)), "Bow": Vector((2.0, 0, -13))}.get(hands, Vector((0, 0, low + 1.5)))
        metal, shine = (self.T, self.H) if self.rich else ("Brass", "Glass")
        way = d.choice(("floats", "ribbon", "cog", "feathers", "bell", "none"))
        s = d.uniform(0.9, 1.25)
        down = lambda y, z: at + Vector((0.6 * math.sin(z), y, -z)) * s
        if way != "none" and hands in ("Staff", "Maul"):
            self.lathe([(2.5, -0.9), (3.5, -0.7), (3.5, 0.7), (2.5, 0.9)], 16, closed=True, M=T(0, 0, at.z), mat=metal)
        if way == "floats":
            for y, z, r in ((-1.4, 9, 2.6), (1.2, 14, 3.3), (-0.4, 20, 2.1)):
                self.rope([at, down(y * 0.6, z * 0.5), down(y, z - r)], 0.32)
                self.ball(r * 2 * s, down(y, z), 14, 9, mat=shine)
        elif way == "ribbon":
            for turn, long_ in ((20, 24), (110, 18)):
                self.ribbon(tuple(at), long_ * s, 5.0, turn, d.choice(("Cloth", "Linen")), lean=0.12)
        elif way == "cog":
            self.chain([at, down(0.4, 6), down(0, 12)], 0.85, mat="Steel")
            self.gear(4.2 * s, d.choice((8, 10, 12)), 1.2, hole=0.4, spokes=4, M=T(*down(0, 15.5)) @ RX(90) @ RZ(15), mat=metal)
        elif way == "feathers":
            for i in range(3):
                self.leaf(T(*down(0, 1)) @ RX(180 + 16 * (i - 1)) @ RZ(90), (13 + 3 * (i == 1)) * s, "feather", mat=("Linen", "Cloth", "Linen")[i], glow=False)
            self.wind(-1, 1, 1.5, 0.35, M=T(*down(0, 0.5)))
        elif way == "bell":
            self.rope([at, down(0.3, 4), down(0, 8)], 0.36)
            self.lathe([(0, 0), (1.3, -0.2), (1.9, -1.6), (2.3, -4.4), (3.4, -6.2), (3.5, -6.8), (2.9, -6.6), (1.8, -4.4), (0, -1.4)], 20, M=T(*down(0, 8)), mat="Brass" if self.rich == 0 else metal)
            self.ball(1.6, down(0, 14.6), 8, 6, mat=shine)

    def stuffs(self):
        d = self.dice("stuffs")
        ways = ({"Wood": "Bone", "Leather": "Linen"}, {"Wood": "Basalt", "Leather": "Cloth"}, {"Wood": "Starstone", "Leather": "Linen"}, {"Steel": "Basalt", "Leather": "Cloth"}, {"Steel": "Shell", "Bone": "Shell"},
                {"Steel": "Brass", "Wood": "Bone"}, {"Brass": "Steel", "Leather": "Cloth"}, {"Bone": "Basalt", "Shell": "Starstone"}, {"Brass": "Shell", "Wood": "Starstone"}, {"Cloth": "Starstone", "Leather": "Bone"})
        share = {}
        for i in self.fm:
            share[self.mats[i]] = share.get(self.mats[i], 0) + 1
        big = {m for m, c in share.items() if c > 0.05 * len(self.fm)}
        if d.random() < 0.18:
            return
        ways = [w for w in ways if next(iter(w)) in share and any(m in big for m in w)]
        if not ways:
            return
        for old, new in d.choice(ways).items():
            if old in self.mats:
                a, b = self.mats.index(old), self.slot(new)
                self.fm = [b if i == a else i for i in self.fm]

    def stretch(self, hands):
        """Warps the finished drawing. All ramps start outside the fist."""
        d = self.dice("stretch")
        sm = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(max(0.0, min(1.0, (x - a) / (b - a))))
        even = lambda x: 4.0 * round(x / 4.0)                 # the light version ends a hair elsewhere: same numbers for both
        if hands in ("Staff", "Maul", "Tool", "Knives"):
            top, low = even(max(p.z for p in self.v)), even(min(p.z for p in self.v))
            tall = hands in ("Staff", "Maul") and top > 100
            long_ = d.uniform(0.84, 1.08) if tall else d.uniform(0.84, 1.26)
            big, flat = d.uniform(0.86, 1.36), d.uniform(0.92, 1.16)
            bend, turn = d.choice((0, 0, 1, 1, -1)) * d.uniform(0.05, 0.17) * (0.6 if tall else 1.0), math.radians(d.choice((0, 0, 20, -25, 40)))
            foot = d.uniform(0.76, 1.0) if hands == "Staff" else 1.0
            a, b = (0.42, 0.72) if tall else (0.0, 0.45)

            def warp(p):
                x, y, z = p
                if z > 12:
                    t = (z - 12) / max(1.0, top - 12)
                    w = 1 + (big - 1) * sm(a, b, t)
                    q = turn * sm(a, 1.0, t)
                    x, y = x * w * math.cos(q) - y * w * flat * math.sin(q), x * w * math.sin(q) + y * w * flat * math.cos(q)
                    z = 12 + (z - 12) * (1 + (long_ - 1) * sm(0, 0.3, t))
                    x += bend * (top - 12) * t * t
                elif z < -14 and foot != 1.0:
                    z = -14 + (z + 14) * foot
                return Vector((x, y, z))
        elif hands == "Bow":
            top = even(max(abs(p.z) for p in self.v))
            up, dn, belly = d.uniform(0.82, 1.16), d.uniform(0.82, 1.16), d.uniform(-7, 11)
            fat = d.uniform(0.9, 1.35)

            def warp(p):
                x, y, z = p
                t = abs(z) / top
                f = up if z > 0 else dn
                x += belly * math.sin(math.pi * min(1.0, t * 1.15)) * sm(-12, 0, x) * sm(8, 24, abs(z))
                return Vector((x, y * (1 + (fat - 1) * sm(8, 20, abs(z))), z * (1 + (f - 1) * sm(8, 26, abs(z)))))
        elif hands == "Gun":
            far = even(max(p.x for p in self.v))
            long_, big, back = d.uniform(0.78, 1.22), d.uniform(0.88, 1.34), d.uniform(0.74, 1.08)
            wide = d.uniform(0.85, 1.2)

            def warp(p):
                x, y, z = p
                if x > 12:
                    t = (x - 12) / max(1.0, far - 12)
                    w = 1 + (big - 1) * sm(0, 0.35, t)
                    return Vector((12 + (x - 12) * (1 + (long_ - 1) * sm(0, 0.25, t)), y * w * (1 + (wide - 1) * sm(0, 0.35, t)), 9 + (z - 9) * w))
                return Vector((-9 + (x + 9) * back, y, z)) if x < -9 else p
        else:
            fx, fy, fz = d.uniform(0.9, 1.15), d.uniform(0.86, 1.14), d.uniform(0.86, 1.16)
            lean = d.uniform(-0.10, 0.10)
            warp = lambda p: Vector((p.x * fx, p.y * fy * (1 + lean * p.z / 30.0), p.z * fz))
        self.v = [warp(p) for p in self.v]
        self.facts = {key: tuple(warp(Vector(p))) for key, p in self.facts.items()}

    def halo(self, M, r, gap=70.0, t=None, a0=90.0, shards=5, style=None):
        """Only the wondrous have it: something that floats free round the piece in the XY plane of M.
        ring: graduated, with splinters in its gap. arcs: three sickles that chase each other. worlds: beads from small to great.
        wreath: the ornaments of the kind along a thin line of light."""
        t = t or r * 0.055
        style = style or self.dice("halo").choice(("ring", "arcs", "worlds", "wreath"))
        span = 360 - gap
        if style == "arcs":
            for j in range(3):
                b0 = a0 + gap / 2 + span * j / 3
                rr = r * (1.0 - 0.09 * j)
                pts = [Vector(polar(rr * (1.06 - 0.10 * q), b0 + span / 3 * 0.90 * q)) for q in np.linspace(0, 1, self.n(22, 9))]
                raw(self, pts, lambda s: t * 1.25 * math.sin(math.pi * (0.03 + 0.95 * s ** 0.7)), 4 if not self.hi else 8, up=(0, 0, 1), flat=2.0, M=M, mat=self.T)
                raw(self, [p * 0.93 for p in pts[2:-1]], lambda s: t * 0.5 * (1 - 0.6 * s), self.n(6, 4), up=(0, 0, 1), M=M, mat=self.H)
                self.crystal(M @ T(*(pts[0] * 1.0)) @ RZ(b0) @ RX(90), t * 1.2, t * 5.5, self.H, sides=5)
            return
        if style == "worlds":
            n = max(7, int(span / 26))
            raw(self, [Vector(polar(r, a0 + gap / 2 + span * i / self.n(48, 20))) for i in range(self.n(48, 20) + 1)], t * 0.30, self.n(6, 4), M=M, mat=self.H)
            for i in range(n):
                q = (i + 0.5) / n
                size = t * (1.5 + 2.6 * math.sin(math.pi * q) * (1.0 if i % 2 else 0.6))
                p = Vector(polar(r, a0 + gap / 2 + span * q))
                self.ball(size, M=M @ T(*p), seg=self.n(14, 8), rows=self.n(9, 6), mat=self.H if i % 2 == 0 else self.T)
                if i % 2:
                    self.lathe([(size * 0.62, -t * 0.12), (size * 0.88, 0), (size * 0.62, t * 0.12)], self.n(22, 10), closed=True, M=M @ T(*p) @ RX(24) @ RY(18 * i), mat=self.T)
            return
        if style == "wreath":
            raw(self, [Vector(polar(r, a0 + gap / 2 + span * i / self.n(48, 20))) for i in range(self.n(48, 20) + 1)], lambda s: t * 0.55 * math.sin(math.pi * (0.04 + 0.92 * s)), self.n(7, 4), M=M, mat=self.H)
            n = max(6, int(span / 24))
            for i in range(n):
                q = (i + 0.5) / n
                self.leaf(M @ RZ(a0 + gap / 2 + span * q) @ T(r + t * 0.4, 0, 0) @ RX(-90) @ RY(38) @ RX(180 if i % 2 else 0) @ T(0, 0, t * 0.8), r * 0.30 * (0.55 + 0.6 * math.sin(math.pi * q)), glow=False)
            return
        n = self.n(48, 20)
        pts = [Vector(polar(r, a0 + gap / 2 + span * i / n)) for i in range(n + 1)]
        raw(self, pts, lambda s: t * (0.45 + 0.75 * math.sin(math.pi * s)), 4 if not self.hi else 8, up=(0, 0, 1), flat=1.6, M=M, mat=self.T)
        raw(self, [p * 0.955 for p in pts[2:-2]], t * 0.34, self.n(6, 4), up=(0, 0, 1), M=M, mat=self.H)
        for i in range(self.n(26, 13)):
            a = a0 + gap / 2 + span * (i + 0.5) / self.n(26, 13)
            self.box((t * (2.2 if i % 5 == 2 else 1.2), t * 0.32, t * 0.5), M=M @ RZ(a) @ T(r + t * 1.3, 0, 0), c=0, mat=self.T)
        for i in range(shards):
            a = a0 - gap / 2 + gap * (i + 0.5) / shards
            size = r * (0.13 + 0.09 * math.sin(math.pi * (i + 0.5) / shards))
            self.crystal(M @ RZ(a) @ T(r - size * 0.4, 0, 0) @ RY(90), size * 0.30, size * 1.7, self.H, sides=5)

    def glyphs(self, M, length, h, count=None, mat=None, w=None, key="glyph"):
        """A line of tide signs along +X of M, drawn on its XY plane: arcs, dots and strokes, no letters of any script."""
        mat = mat or (self.H if self.rich == 2 else self.T)
        count = count or max(2, int(length / (h * 1.15)))
        dice, w = self.dice(key), w or h * 0.075
        step = length / count
        for i in range(count):
            m = M @ T(-length / 2 + step * (i + 0.5), 0, 0)
            s = min(step, h) * 0.42
            what = dice.randrange(6)
            line = lambda pts: raw(self, [Vector((p[0] * s, p[1] * h * 0.42, 0)) for p in pts], w, self.n(6, 4), up=(0, 0, 1), M=m, mat=mat)
            if what == 0:
                line([(math.cos(a / 6 * math.pi), math.sin(a / 6 * math.pi)) for a in range(1, 12)])
            elif what == 1:
                line([(-0.9 + 0.3 * q, 0.45 * math.sin(q * 1.6) + 0.35) for q in range(7)])
                line([(-0.9 + 0.3 * q, 0.45 * math.sin(q * 1.6) - 0.5) for q in range(7)])
            elif what == 2:
                line([(0, -1), (0, 1)])
                line([(-0.7, 0.2), (0, 0.75), (0.7, 0.2)])
            elif what == 3:
                line([(-0.7, 0.9), (0.2, 0.6), (0.5, 0), (0.2, -0.6), (-0.7, -0.9)])
                self.ball(w * 3.4, M=m @ T(-s * 0.35, 0, 0), seg=8, rows=5, mat=mat)
            elif what == 4:
                line([(-0.6, -0.9), (-0.6, 0.4), (0, 0.95), (0.6, 0.4), (0.6, -0.9)])
            else:
                line([(-0.8, 0), (0.8, 0)])
                for q in (-1, 1):
                    self.ball(w * 3.2, M=m @ T(0, q * h * 0.26, 0), seg=8, rows=5, mat=mat)

    def scrollwork(self, M, w, h, mat=None, gem=True):
        """Two mirrored scrolls round a small stone, on the XY plane of M: w wide, h high."""
        mat = mat or self.T
        for s in (-1, 1):
            m = M @ (I4 if s > 0 else Matrix.Diagonal((-1, 1, 1, 1)))
            self.volute(m @ T(w * 0.06, h * 0.05, 0), min(w * 0.42, h * 0.8), 1.2, 0.10, mat, stem=0.7)
            self.volute(m @ T(w * 0.06, -h * 0.1, 0) @ RZ(180) @ Matrix.Diagonal((-1, 1, 1, 1)), min(w * 0.30, h * 0.5), 1.1, 0.12, mat, stem=0.5)
        if gem:
            self.jewel(M, min(w, h) * 0.13, mat=self.H, claws=0)

    def ribbon(self, at, length, wide, turn=0.0, mat="Cloth", waves=2.0, lean=0.25, tail=True):
        """A strip of cloth that hangs from at, blown a little to +X of its turn, with folds and a cut end."""
        m = T(*at) @ RZ(turn)

        def fn(u, v):
            fold = math.sin(v * waves * math.pi + 0.6)
            x = length * lean * v ** 1.4 + wide * 0.32 * fold * v
            y = (u - 0.5) * wide * (0.7 + 0.45 * v) + wide * 0.10 * math.sin(v * 7)
            cut = 0.13 * abs(u - 0.5) * 2 if tail else 0
            return (x + wide * 0.10 * math.sin(u * 9 + v * 3), y, -length * v * (1 - (0.13 - cut) * (v > 0.7) * (v - 0.7) / 0.3 if tail else 1))
        self.sheet(fn, 7, 16, t=0.35, M=m, mat=mat, sh=lambda p: 0.95)

    def tassel(self, at, size, mat="Cloth"):
        x, y, z = at
        self.ball(size * 0.34, (x, y, z - size * 0.15), 10, 7, mat="Brass" if self.rich == 0 else self.T)
        self.lathe([(size * 0.10, -size * 0.3), (size * 0.20, -size * 0.42), (size * 0.24, -size * 0.9), (size * 0.30, -size * 1.2), (0, -size * 1.15)], self.n(14, 8), at=at, mat=mat, lobe=lambda a, t: 1 + 0.14 * math.sin(a * 7) * t)

    def bail(self, at, r, mat="Steel", M=None):
        """A ring in a small eye."""
        self.torus(r, r * 0.2, M=T(*at) @ (M or RX(90)), seg=18, sides=6, mat=mat)

    def flame(self, M, s, mat=None):
        """A candle flame as a body of light: a drop with a curl."""
        mat = mat or ("Amber" if self.rich == 0 else self.H)
        self.sweep(curve([(0, 0, 0), (0.05 * s, 0, s * 0.3), (-0.04 * s, 0, s * 0.62), (0.07 * s, 0, s)], self.n(12, 7)), [s * 0.06, s * 0.20, s * 0.13, s * 0.012], 10, tip=True, M=M, mat=mat, wear=0.0)

    def candle(self, M, r, h, lit=True, mat="Linen"):
        """Wax with runs down its side."""
        dice = self.dice("wax%.1f" % h)
        self.lathe([(r * 1.02, 0), (r, h * 0.5), (r * 1.04, h * 0.94), (r * 0.8, h), (r * 0.55, h * 0.95), (0, h * 0.94)], 14, M=M, mat=mat, lobe=lambda a, t: 1 + 0.05 * math.sin(a * 3 + t * 4))
        for i in range(self.n(6, 3)):
            a, long_ = dice.uniform(0, 360), dice.uniform(0.25, 0.8)
            self.sweep([polar(r * 0.94, a, h * 0.99), polar(r * 1.06, a, h * 0.93), polar(r * 1.05, a + 4, h * (0.95 - long_ * 0.6)), polar(r * 1.04, a, h * (0.95 - long_))], [r * 0.12, r * 0.16, r * 0.14, r * 0.22], 7, M=M, mat=mat)
        if lit:
            self.sweep([(0, 0, h * 0.9), (r * 0.05, 0, h + r * 0.5)], r * 0.09, 5, M=M, mat="Slate", sh=0.3)
            self.flame(M @ T(0, 0, h + r * 0.25), r * 3.0)

    # ---- lantern, used by several
    def lantern(self, M, r, h, sides=6, glow=None):
        """A ship's lantern that hangs from the origin of M: roof, panes of light, posts, floor."""
        glow = glow or ("Amber" if self.rich == 0 else self.H)
        metal = "Brass" if self.rich == 0 else self.T
        self.torus(r * 0.30, r * 0.07, M=M @ T(0, 0, -r * 0.3) @ RX(90), seg=16, sides=6, mat=metal)
        kc.Kit.lathe(self, [(0, -r * 0.5), (r * 0.26, -r * 0.55), (r * 0.30, -r * 0.85), (r * 0.55, -r * 1.0), (r * 1.16, -r * 1.5), (r * 1.22, -r * 1.62), (r * 0.9, -r * 1.7)], sides, M=M, mat=metal, ang=20, wear=0.35)
        top, low = -r * 1.65, -r * 1.65 - h
        kc.Kit.lathe(self, [(r * 0.76, low), (r * 0.84, (low + top) / 2), (r * 0.76, top)], sides, M=M, mat=glow, ang=20, sh=lambda p: 0.75 + 0.35 * wob(p, r * 0.6, 2))
        kc.Kit.lathe(self, [(r * 0.5, low - r * 0.42), (r * 0.9, low - r * 0.34), (r * 1.06, low - r * 0.1), (r * 1.06, low + r * 0.08), (r * 0.7, low + r * 0.1)], sides, M=M, mat=metal, ang=20, wear=0.35)
        self.lathe([(r * 0.4, low - r * 0.4), (r * 0.24, low - r * 0.6), (r * 0.16, low - r * 0.7), (0, low - r * 1.05)], 10, M=M, mat=metal)
        for i in range(sides):
            a = 360 * i / sides
            self.sweep([polar(r * 0.92, a, low), polar(r * 1.00, a, (low + top) / 2), polar(r * 0.92, a, top)], r * 0.07, 6, M=M, mat=metal)
            if self.rich:
                self.ball(r * 0.22, M=M @ T(*polar(r * 1.18, a, top + r * 0.10)), seg=8, rows=6, mat=metal)
        for z in ((low + top) / 2,):
            self.torus(r * 0.98, r * 0.05, M=M @ T(0, 0, z), seg=sides * 2, sides=5, mat=metal)
        return low - r


# ---------------------------------------------------------------- Pictures

SKY = None


def look(name):
    """Slot material for our own pictures: tint, worn edges, a little life in tone and polish, metal that mirrors a real room."""
    mat = bpy.data.materials.get(name)
    if mat:
        return mat
    tint, rough, metal, glow = kc.MATS[name]
    mat = bpy.data.materials.new(name)
    if mat.node_tree is None:
        mat.use_nodes = True
    t = mat.node_tree
    t.nodes.clear()
    new, link = t.nodes.new, t.links.new
    out, bsdf = new("ShaderNodeOutputMaterial"), new("ShaderNodeBsdfPrincipled")
    link(bsdf.outputs[0], out.inputs[0])

    def m(op, a, b, clamp=False):
        n = new("ShaderNodeMath")
        n.operation, n.use_clamp = op, clamp
        for i, x in enumerate((a, b)):
            if isinstance(x, (int, float)):
                n.inputs[i].default_value = x
            else:
                link(x, n.inputs[i])
        return n.outputs[0]
    col, split = new("ShaderNodeVertexColor"), new("ShaderNodeSeparateColor")
    col.layer_name = "Col"
    link(col.outputs[0], split.inputs[0])
    R, G = split.outputs[0], split.outputs[1]
    if name.startswith("Heart") or name in ("Amber", "Teal", "Crystal", "Cinder"):
        f = new("ShaderNodeLayerWeight")
        f.inputs[0].default_value = 0.35
        s = new("ShaderNodeVectorMath")
        s.operation = "SCALE"
        s.inputs[0].default_value = tint
        link(m("MULTIPLY", R, m("SUBTRACT", 1.15, m("MULTIPLY", f.outputs[1], 0.75))), s.inputs["Scale"])
        link(s.outputs[0], bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value = 0.55 + 0.25 * glow
        bsdf.inputs["Base Color"].default_value = (*[0.35 * x for x in tint], 1)
        bsdf.inputs["Roughness"].default_value = 0.2
        return mat
    geo, grain = new("ShaderNodeTexCoord"), new("ShaderNodeTexNoise")
    grain.inputs["Scale"].default_value, grain.inputs["Detail"].default_value = 0.42, 6
    link(geo.outputs["Object"], grain.inputs["Vector"])
    worn = m("SUBTRACT", 1.0, m("DIVIDE", G, m("MAXIMUM", R, 0.02)), True)
    worn = m("MULTIPLY", m("SUBTRACT", m("MULTIPLY", worn, m("ADD", 0.75, m("MULTIPLY", grain.outputs[0], 1.0))), 0.18), 1.0, True)
    two = new("ShaderNodeMix")
    two.data_type = "RGBA"
    two.inputs[6].default_value, two.inputs[7].default_value = (*tint, 1), (*hp.WORN.get(name, [min(1, 1.5 * x) for x in tint]), 1)
    link(worn, two.inputs[0])
    s = new("ShaderNodeVectorMath")
    s.operation = "SCALE"
    link(two.outputs[2], s.inputs[0])
    link(m("MULTIPLY", R, m("ADD", 0.62, m("MULTIPLY", grain.outputs[0], 0.76))), s.inputs["Scale"])
    link(s.outputs[0], bsdf.inputs["Base Color"])
    link(m("ADD", rough - 0.10, m("MULTIPLY", grain.outputs[0], 0.2)), bsdf.inputs["Roughness"])
    bsdf.inputs["Metallic"].default_value = metal
    bump = new("ShaderNodeBump")
    bump.inputs["Strength"].default_value, bump.inputs["Distance"].default_value = 0.22, 0.25
    link(grain.outputs[0], bump.inputs["Height"])
    link(bump.outputs[0], bsdf.inputs["Normal"])
    if name in ("Pane", "Veil", "Glow", "Glass"):
        bsdf.inputs["Alpha"].default_value = {"Pane": 0.25, "Glass": 0.72}.get(name, 0.55)
        bsdf.inputs["Emission Color"].default_value = (*tint, 1)
        bsdf.inputs["Emission Strength"].default_value = 0.10
    mat.diffuse_color = (*tint, 1)
    return mat


kc.preview_material = look


def studio(width, height, samples, view, scale, ground=(0.055, 0.062, 0.070)):
    """Warm lamp from one side, sea light from the other, and a sky with a bright band so that metal has something to mirror."""
    scene = bpy.context.scene
    for o in [o for o in scene.objects if o.type != "MESH"]:
        bpy.data.objects.remove(o)
    kc.setup_render(width, height, samples)
    scene.render.threads = 5
    scene.cycles.use_denoising = True
    scene.cycles.sample_clamp_indirect = 3.0
    w = scene.world
    t = w.node_tree
    t.nodes.clear()
    new, link = t.nodes.new, t.links.new
    tex, sep, ramp, bg, out, lp, mix, flat = (new("ShaderNode" + n) for n in ("TexCoord", "SeparateXYZ", "ValToRGB", "Background", "OutputWorld", "LightPath", "MixShader", "Background"))
    link(tex.outputs["Generated"], sep.inputs[0])
    link(sep.outputs[2], ramp.inputs[0])
    e = ramp.color_ramp.elements
    e[0].position, e[0].color = 0.0, (0.02, 0.035, 0.05, 1)
    e[1].position, e[1].color = 1.0, (0.30, 0.42, 0.52, 1)
    for p, c in ((0.35, (0.04, 0.07, 0.09, 1)), (0.55, (0.85, 0.72, 0.55, 1)), (0.68, (0.16, 0.22, 0.28, 1))):
        q = e.new(p)
        q.color = c
    link(ramp.outputs[0], bg.inputs[0])
    bg.inputs[1].default_value = 1.0
    flat.inputs[0].default_value = (*ground, 1)
    link(lp.outputs["Is Camera Ray"], mix.inputs[0])
    link(bg.outputs[0], mix.inputs[1])
    link(flat.outputs[0], mix.inputs[2])
    link(mix.outputs[0], out.inputs[0])
    _, right, up, away = kc.ortho_camera(*view, scale)
    kc.add_sun(-(away * 0.7 + up * 0.9 - right * 1.0), 5.0, (1.0, 0.90, 0.76), 8)
    kc.add_sun(-(right * 1.0 + up * 0.25 + away * 0.25), 2.0, (0.50, 0.78, 1.0), 10)
    return scene, right, up, away


def sheet(items, path, view, cols, cell, samples=32, same=None, pose=None):
    """items: (label, object). same: cm that one cell shows, so that sizes can be compared; otherwise each fills its cell."""
    rows = math.ceil(len(items) / cols)
    S = 100.0
    scene, right, up, away = studio(cols * cell[0], rows * cell[1], samples, view, S * cols if cols * cell[0] >= rows * cell[1] else S * rows * cell[1] / cell[0])
    keep = {o for _, o in items}
    for o in scene.objects:
        if o.type == "MESH":
            o.hide_render = o not in keep
    high = S * cell[1] / cell[0]
    for i, (label, o) in enumerate(items):
        turn = pose(o) if pose else I4
        P = np.array([tuple(turn @ v.co) for v in o.data.vertices])
        xs, ys = P @ np.array(right), P @ np.array(up)
        s = S / same if same else min(0.90 * S / np.ptp(xs), 0.80 * high / np.ptp(ys))
        centre = right * ((i % cols) - (cols - 1) / 2) * S + up * ((rows - 1) / 2 - i // cols) * high
        o.matrix_world = Matrix.Translation(centre + up * high * 0.05 - (right * float(xs.max() + xs.min()) / 2 + up * float(ys.max() + ys.min()) / 2) * s) @ Matrix.Scale(s, 4) @ turn
        if label:
            text = bpy.data.curves.new(label, "FONT")
            text.body, text.size, text.align_x = label, 5.4, "CENTER"
            text.materials.append(kc.label_material())
            q = bpy.data.objects.new("Label", text)
            q.rotation_mode = "QUATERNION"
            q.rotation_quaternion = scene.camera.rotation_quaternion
            q.location = centre - up * high * 0.47 + away * 1500
            scene.collection.objects.link(q)
    scene.render.image_settings.file_format = "JPEG" if path.endswith(".jpg") else "PNG"
    if path.endswith(".jpg"):
        scene.render.image_settings.quality = 90
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    for _, o in items:
        o.matrix_world = I4
    for o in scene.objects:
        o.hide_render = False
