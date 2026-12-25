"""GLOAMDELVE art kit: shared geometry, export and render helpers.

Units are centimetres and +X is forward. Blender (x, y, z) becomes Unreal (x, -y, z).
Every mesh is a list of simple closed parts gathered in a Kit. Kit.finish() fits the result to the size and
pivot in GloamMeshList.inl, paints a soft shade into the vertex colours and makes a Blender object.
"""
import json
import math
import os
import random
import re
import sys
import zlib

import bmesh
import bpy
from mathutils import Matrix, Vector, noise
from mathutils.bvhtree import BVHTree

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
MESH_LIST = os.path.join(ROOT, "Source", "Gloamdelve", "GloamMeshList.inl")
TAU = math.tau
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from kit_mats import MATS  # noqa: E402,F401


# ---------------------------------------------------------------- Mesh list

def read_mesh_list(path=MESH_LIST):
    """Rows of the frozen list, in order: dict(name, size, pivot, standin, mat, collision, group)."""
    rows, group = [], "Rooms"
    row = re.compile(r"^GLOAM_MESH\((\w+),\s*([\d.]+),\s*([\d.]+),\s*([\d.]+),\s*(\w+),\s*(\w+),\s*(\w+),\s*(\w+)\)")
    for part in [path] + [path.replace(".inl", tail) for tail in ("World3.inl", "World4.inl", "Foes.inl", "Heroes.inl")]:
        if not os.path.exists(part):
            continue
        with open(part, encoding="utf-8") as handle:
            lines = handle.readlines()
        for line in lines:
            hit = row.match(line)
            if hit:
                g = hit.groups()
                rows.append(dict(name=g[0], size=(float(g[1]), float(g[2]), float(g[3])), pivot=g[4],
                                 standin=g[5], mat=g[6], collision=g[7], group=group))
            elif re.match(r"^// [A-Z][\w '()]+$", line.strip()):
                group = line.strip()[3:]
    return rows


# ---------------------------------------------------------------- Small maths

def T(x=0.0, y=0.0, z=0.0):
    return Matrix.Translation((x, y, z))


def RX(deg):
    return Matrix.Rotation(math.radians(deg), 4, "X")


def RY(deg):
    return Matrix.Rotation(math.radians(deg), 4, "Y")


def RZ(deg):
    return Matrix.Rotation(math.radians(deg), 4, "Z")


def SC(x, y=None, z=None):
    y = x if y is None else y
    z = x if z is None else z
    return Matrix.Diagonal((x, y, z, 1.0))


def aim(direction, at=(0, 0, 0)):
    """Matrix that turns local +Z to a direction and moves the origin."""
    q = Vector((0, 0, 1)).rotation_difference(Vector(direction).normalized())
    return Matrix.Translation(at) @ q.to_matrix().to_4x4()


def polar(r, deg, z=0.0):
    a = math.radians(deg)
    return (r * math.cos(a), r * math.sin(a), z)


def lerp(a, b, t):
    return a + (b - a) * t


def smooth01(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3 - 2 * t)


def curve(points, count):
    """Smooth path through the given points (Catmull-Rom), as count points."""
    pts = [Vector(p) for p in points]
    ext = [2 * pts[0] - pts[1]] + pts + [2 * pts[-1] - pts[-2]]
    out, spans = [], len(pts) - 1
    for i in range(count):
        f = i / (count - 1) * spans
        s = min(int(f), spans - 1)
        t = f - s
        a, b, c, d = ext[s], ext[s + 1], ext[s + 2], ext[s + 3]
        out.append(0.5 * ((2 * b) + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t
                          + (3 * b - a - 3 * c + d) * t * t * t))
    return out


def table(values, t):
    """Smoothly read a list of numbers at t in 0..1."""
    f = max(0.0, min(1.0, t)) * (len(values) - 1)
    i = min(int(f), len(values) - 2)
    return lerp(values[i], values[i + 1], smooth01(f - i) * 0.5 + (f - i) * 0.5)


def wob(p, scale, seed=0.0):
    """Soft noise in about -1..1."""
    return noise.noise(Vector(p) / scale + Vector((seed * 7.13, seed * 3.7, seed * 11.9)))


def round_rect(w, h, r, n=3):
    pts = []
    for cx, cy, a0 in ((w / 2 - r, h / 2 - r, 0), (-w / 2 + r, h / 2 - r, 90),
                       (-w / 2 + r, -h / 2 + r, 180), (w / 2 - r, -h / 2 + r, 270)):
        for i in range(n + 1):
            p = polar(r, a0 + 90 * i / n)
            pts.append((cx + p[0], cy + p[1]))
    return pts


def arc_band(r0, r1, a0, a1, n):
    """Outline of a flat ring segment."""
    out = [polar(r1, lerp(a0, a1, i / n))[:2] for i in range(n + 1)]
    return out + [polar(r0, lerp(a1, a0, i / n))[:2] for i in range(n + 1)]


# ---------------------------------------------------------------- Kit

GRAINED = ("Wood", "Paper")             # these read the mesh's own UVs instead of the box projection in the shader


def grain_uvs(pts, faces, part):
    """Box projection of one part, 1 per metre, with V along the part's longest side."""
    span = [max(p[a] for p in pts) - min(p[a] for p in pts) for a in range(3)]
    grain = max(range(3), key=lambda a: span[a])
    out = []
    for face in faces:
        nrm = Vector((0, 0, 0))
        for i in range(len(face)):
            nrm += pts[face[i - 1]].cross(pts[face[i]])
        axis = max(range(3), key=lambda a: abs(nrm[a]))
        if axis == grain:
            u, v = [a for a in range(3) if a != grain]
        else:
            u, v = next(a for a in range(3) if a not in (axis, grain)), grain
        out.append([(pts[i][u] / 100 + part * 7.3, pts[i][v] / 100 + part * 3.1) for i in face])
    return out


SILL_DEPTH = 8.0                                                # cm below the pivot of a wall


class Kit:
    def __init__(self, name, main):
        self.name = name
        self.mats = [main]
        self.main = main
        self.v, self.f = [], []
        self.fm, self.fs, self.fa, self.fr = [], [], [], []     # material, shade, smooth angle, rim flag
        self.fw, self.fc, self.fp = [], [], []                  # edge wear and cover per corner, part number
        self.body = 0                                           # corners without the sill, once finished
        self.sill = None                                        # material of the strip at the foot of a wall, out to the cell edge
        self.fo = []                                            # 1: the face is the right way round as it was given
        self.fu = []                                            # texture position per corner, for grained materials
        self.parts = 0
        self.grow = None                                        # fn(point) for the whole mesh: how much cover settles there
        self.tile = False                                       # floor tile: drawn in its final place, and shaded near the rim as if the next tile were there
        self.rng = random.Random(zlib.crc32(name.encode()))
        self.ao = 1.0
        self.notes = []

    # ---- bookkeeping
    def slot(self, mat):
        if mat not in self.mats:
            self.mats.append(mat)
        return self.mats.index(mat)

    def put(self, verts, faces, mat=None, sh=1.0, jit=0.05, ang=38, M=None, warp=None, rim=0.0, wear=None, cover=0.0, part=None, open_=False):
        """sh, wear and cover are numbers, fn(point), or one value per vertex. wear=None finds worn edges by shape.
        cover is where moss, soot or dust may settle; the material decides what it looks like.
        part tells stones apart by tone; 0 keeps the plain tone, for stones that run on into the next tile.
        open_: no closed body, so the faces already are the right way round and nobody shall turn them."""
        def spread(what, pts):
            if callable(what):
                return [what(p) for p in pts]
            return what if isinstance(what, (list, tuple)) else [what] * len(pts)
        self.parts += 1
        part = 0.02 + 0.96 * ((self.parts * 0.61803) % 1.0) if part is None else part
        m = self.slot(mat or self.main)
        base = len(self.v)
        pts = [Vector(p) for p in verts]
        if self.mats[m] in GRAINED:                           # before the part is turned, so grain follows the plank
            self.fu += grain_uvs(pts, faces, part)
        else:
            self.fu += [None] * len(faces)
        if M is not None:
            pts = [M @ p for p in pts]
        if warp:
            pts = [Vector(warp(p)) for p in pts]
        self.v += pts
        k = 1.0 + self.rng.uniform(-jit, jit)
        worn, grown = spread(wear, pts), spread(cover, pts)
        for face in faces:
            self.fw.append(tuple(worn[i] for i in face))
            self.fc.append(tuple(grown[i] for i in face))
            self.fp.append(part)
            self.f.append(tuple(base + i for i in face))
            self.fm.append(m)
            self.fa.append(ang)
            self.fr.append(rim)
            self.fo.append(1 if open_ else 0)
            if callable(sh):
                self.fs.append(tuple(max(0.0, sh(pts[i]) * k) for i in face))
            elif isinstance(sh, (list, tuple)):
                self.fs.append(tuple(max(0.0, sh[i] * k) for i in face))
            else:
                self.fs.append((sh * k,) * len(face))

    def mark(self):
        return len(self.v), len(self.f)

    def repeat(self, mark, matrices, keep=True):
        """Copy everything made since mark once per matrix. keep=False drops the original."""
        v0, f0 = mark
        vs, fs = self.v[v0:], self.f[f0:]
        rows = [x[f0:] for x in (self.fm, self.fs, self.fa, self.fr, self.fw, self.fc, self.fp, self.fu, self.fo)]
        if not keep:
            del self.v[v0:], self.f[f0:]
            for x in (self.fm, self.fs, self.fa, self.fr, self.fw, self.fc, self.fp, self.fu, self.fo):
                del x[f0:]
        for turn, M in enumerate(matrices):
            base = len(self.v)
            self.v += [M @ p for p in vs]
            flip = M.determinant() < 0
            for i, face in enumerate(fs):
                ids = tuple(base + j - v0 for j in face)
                shade = rows[1][i]
                self.f.append(ids[::-1] if flip else ids)
                self.fm.append(rows[0][i])
                self.fs.append(shade[::-1] if flip else shade)
                self.fa.append(rows[2][i])
                self.fr.append(rows[3][i])
                self.fo.append(rows[8][i])
                self.fw.append(rows[4][i][::-1] if flip else rows[4][i])
                self.fc.append(rows[5][i][::-1] if flip else rows[5][i])
                self.fp.append(0.02 + 0.96 * ((rows[6][i] + 0.37 * (turn + 1)) % 1.0) if rows[6][i] else 0.0)
                uvs = rows[7][i]
                if uvs:
                    uvs = [(u + 0.31 * (turn + 1), v + 0.17 * (turn + 1)) for u, v in uvs]
                self.fu.append(uvs[::-1] if uvs and flip else uvs)

    def warp(self, mark, fn):
        for i in range(mark[0], len(self.v)):
            self.v[i] = Vector(fn(self.v[i]))

    # ---- shapes
    def box(self, size, at=(0, 0, 0), c=1.0, taper=(1, 1), M=None, **kw):
        """Chamfered block centred on at. taper scales the top face."""
        hx, hy, hz = (s / 2 for s in size)
        c = min(c, hx * 0.9, hy * 0.9, hz * 0.9)
        verts, ids = [], {}
        for sx in (-1, 1):
            for sy in (-1, 1):
                for sz in (-1, 1):
                    for k in range(3) if c > 0 else (3,):
                        p = [sx * hx, sy * hy, sz * hz]
                        for a, s in enumerate((sx, sy, sz)):
                            if k < 3 and a != k:
                                p[a] -= s * c
                        t = (p[2] + hz) / (2 * hz)
                        p[0] *= lerp(1, taper[0], t)
                        p[1] *= lerp(1, taper[1], t)
                        ids[(sx, sy, sz, k)] = len(verts)
                        verts.append((p[0] + at[0], p[1] + at[1], p[2] + at[2]))
        faces = []
        order = ((-1, -1), (1, -1), (1, 1), (-1, 1))
        for k in range(3):
            u, w = [a for a in range(3) if a != k]
            for s in (-1, 1):
                quad = []
                for a, b in order:
                    key = [0, 0, 0]
                    key[k], key[u], key[w] = s, a, b
                    quad.append(ids[(*key, k if c > 0 else 3)])
                faces.append(tuple(quad))
        if c > 0:
            for k in range(3):              # one bevel quad for each edge running along axis k
                u, w = [a for a in range(3) if a != k]
                for a, b in order:
                    lo, hi = [0, 0, 0], [0, 0, 0]
                    lo[k], hi[k] = -1, 1
                    lo[u] = hi[u] = a
                    lo[w] = hi[w] = b
                    faces.append((ids[(*lo, u)], ids[(*lo, w)], ids[(*hi, w)], ids[(*hi, u)]))
            for sx in (-1, 1):
                for sy in (-1, 1):
                    for sz in (-1, 1):
                        faces.append(tuple(ids[(sx, sy, sz, k)] for k in range(3)))
        kw.setdefault("ang", 30)
        self.put(verts, faces, M=M, **kw)

    def lathe(self, profile, seg=16, at=(0, 0, 0), closed=False, lobe=None, spin=0.0, M=None, **kw):
        """Turn (radius, z) pairs round Z. closed=True joins the last pair to the first, for rings.
        lobe(angle_radians, t) scales the radius, for flutes and folds."""
        verts, rings = [], []
        n = len(profile)
        for i, (r, z) in enumerate(profile):
            if r <= 1e-6 and not closed:
                rings.append([len(verts)])
                verts.append((at[0], at[1], at[2] + z))
                continue
            ring = []
            for s in range(seg):
                a = TAU * s / seg + math.radians(spin)
                k = lobe(a, i / max(1, n - 1)) if lobe else 1.0
                ring.append(len(verts))
                verts.append((at[0] + r * k * math.cos(a), at[1] + r * k * math.sin(a), at[2] + z))
            rings.append(ring)
        faces = []
        pairs = list(zip(rings, rings[1:]))
        if closed:
            pairs.append((rings[-1], rings[0]))
        for a, b in pairs:
            for s in range(seg):
                t = (s + 1) % seg
                if len(a) == 1 and len(b) == 1:
                    continue
                if len(a) == 1:
                    faces.append((a[0], b[t], b[s]))
                elif len(b) == 1:
                    faces.append((a[s], a[t], b[0]))
                else:
                    faces.append((a[s], a[t], b[t], b[s]))
        if not closed:
            if len(rings[0]) > 1:
                faces.append(tuple(reversed(rings[0])))
            if len(rings[-1]) > 1:
                faces.append(tuple(rings[-1]))
        self.put(verts, faces, M=M, **kw)

    def stone(self, size, at=(0, 0, 0), r=2.5, rough=0.5, chip=1.0, grid=16.0, skip=(), seed=None, M=None, **kw):
        """Block with rounded, chipped edges and a slightly uneven face: the piece everything built is made from.
        r is the edge radius, rough the unevenness in cm, grid the spacing of points on the flat faces.
        skip leaves out hidden sides, for example ("-z",). Worn edges and dirty hollows are painted by shape."""
        half = [s / 2 for s in size]
        r = min(r, *(h * 0.9 for h in half))
        seed = self.parts * 1.7 if seed is None else seed
        axes = []
        for h in half:
            flat = max(1, round(2 * (h - r) / grid))
            inner = [lerp(-(h - r), h - r, i / flat) for i in range(flat + 1)]
            axes.append([-h, -(h - 0.42 * r), *inner, h - 0.42 * r, h])
        ids, verts, wears, shades, faces = {}, [], [], [], []

        def corner(key):
            if key in ids:
                return ids[key]
            p = Vector([axes[a][key[a]] for a in range(3)])
            q = Vector([max(-(half[a] - r), min(half[a] - r, p[a])) for a in range(3)])
            d = p - q
            bends = sum(1 for x in d if abs(x) > 1e-6)
            d = d.normalized()
            n = noise.noise(Vector((p.x + at[0], p.y + at[1], p.z + at[2])) / 27.0 + Vector((seed, seed * 2.3, 0)))
            f = noise.noise(Vector((p.x + at[0], p.y + at[1], p.z + at[2])) / 9.0 + Vector((0, seed, seed * 1.3)))
            out = q + d * r + d * (rough * (n + 0.35 * f))
            if bends > 1:                                     # a bite out of the edge here and there
                bite = max(0.0, n + 0.55 * f - 0.05)
                out -= d * min(r * 1.1, r * chip * bite * 2.2)
            ids[key] = len(verts)
            verts.append(out + Vector(at))
            wears.append((0.0, 0.0, 0.85, 1.0)[bends] if bends else 0.0)
            shades.append(1.0 + 0.10 * n + 0.06 * f)
            return ids[key]
        for a in range(3):
            u, w = (a + 1) % 3, (a + 2) % 3
            for s, end in (("-", 0), ("+", len(axes[a]) - 1)):
                if s + "xyz"[a] in skip:
                    continue
                for i in range(len(axes[u]) - 1):
                    for j in range(len(axes[w]) - 1):
                        quad = []
                        for di, dj in ((0, 0), (1, 0), (1, 1), (0, 1)):
                            key = [0, 0, 0]
                            key[a], key[u], key[w] = end, i + di, j + dj
                            quad.append(corner(tuple(key)))
                        faces.append(tuple(quad if end else reversed(quad)))
        base = kw.pop("sh", 1.0)
        kw.setdefault("ang", 50)
        kw.setdefault("wear", wears)
        shade = [x * (base(v) if callable(base) else base) for x, v in zip(shades, verts)]
        self.put(verts, faces, sh=shade, M=M, **kw)

    def tube(self, r, h, at=(0, 0, 0), seg=12, c=0.0, r2=None, **kw):
        """Cylinder standing on at."""
        r2 = r if r2 is None else r2
        if c > 0:
            prof = [(r - c, 0), (r, c), (r2, h - c), (r2 - c, h)]
        else:
            prof = [(r, 0), (r2, h)]
        self.lathe(prof, seg, at, **kw)

    def ring(self, r, w, h, at=(0, 0, 0), seg=24, c=0.0, **kw):
        """Flat band: outer radius r, radial width w, height h, centred on at."""
        if c > 0:
            p = [(r - w + c, -h / 2), (r - c, -h / 2), (r, -h / 2 + c), (r, h / 2 - c),
                 (r - c, h / 2), (r - w + c, h / 2), (r - w, h / 2 - c), (r - w, -h / 2 + c)]
        else:
            p = [(r - w, -h / 2), (r, -h / 2), (r, h / 2), (r - w, h / 2)]
        self.lathe(p, seg, at, closed=True, **kw)

    def torus(self, r, t, at=(0, 0, 0), seg=20, sides=6, **kw):
        p = [(r + t * math.cos(TAU * i / sides), t * math.sin(TAU * i / sides)) for i in range(sides)]
        kw.setdefault("ang", 75)
        self.lathe(p, seg, at, closed=True, **kw)

    def ball(self, size, at=(0, 0, 0), seg=14, rows=8, bump=None, **kw):
        """Ellipsoid of full size (x, y, z). bump(unit_vector) scales the distance from the centre."""
        size = (size,) * 3 if isinstance(size, (int, float)) else size
        verts, faces = [], []
        for j in range(rows + 1):
            b = math.pi * j / rows
            count = 1 if j in (0, rows) else seg
            for s in range(count):
                a = TAU * s / seg
                d = Vector((math.sin(b) * math.cos(a), math.sin(b) * math.sin(a), -math.cos(b)))
                k = bump(d) if bump else 1.0
                verts.append((at[0] + d.x * k * size[0] / 2, at[1] + d.y * k * size[1] / 2,
                              at[2] + d.z * k * size[2] / 2))
        idx = lambda j, s: 0 if j == 0 else (1 + (rows - 1) * seg if j == rows else 1 + (j - 1) * seg + s % seg)
        for j in range(rows):
            for s in range(seg):
                q = [idx(j, s), idx(j, s + 1), idx(j + 1, s + 1), idx(j + 1, s)]
                faces.append(tuple(dict.fromkeys(q)))
        kw.setdefault("ang", 80)
        self.put(verts, faces, **kw)

    def sweep(self, path, radius, seg=8, section=None, twist=0.0, flat=1.0, up=(0, 0, 1), tip=False, **kw):
        """Tube along a path. radius is a number, a list read along the path, or fn(t).
        section replaces the round outline with 2D points; flat squashes the tube along its second axis.
        tip=True closes the far end in a point."""
        path = [Vector(p) for p in path]
        n = len(path)
        sec = section or [(math.cos(TAU * i / seg), math.sin(TAU * i / seg)) for i in range(seg)]
        m = len(sec)
        verts, faces = [], []
        tan = (path[1] - path[0]).normalized()
        ref = Vector(up)
        if abs(ref.dot(tan)) > 0.95:
            ref = Vector((1, 0, 0)) if abs(tan.x) < 0.9 else Vector((0, 1, 0))
        side = (ref - tan * ref.dot(tan)).normalized()
        for i, p in enumerate(path):
            nt = (path[min(i + 1, n - 1)] - path[max(i - 1, 0)]).normalized()
            side = (tan.rotation_difference(nt) @ side)
            side = (side - nt * side.dot(nt)).normalized()
            tan = nt
            other = tan.cross(side)
            t = i / (n - 1)
            r = radius(t) if callable(radius) else (table(radius, t) if isinstance(radius, (list, tuple)) else radius)
            a = math.radians(twist) * t
            for x, y in sec:
                cx, cy = x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a)
                verts.append(p + side * cx * r + other * cy * r * flat)
        for i in range(n - 1):
            for s in range(m):
                t = (s + 1) % m
                faces.append((i * m + s, i * m + t, (i + 1) * m + t, (i + 1) * m + s))
        faces.append(tuple(reversed(range(m))))
        if tip:
            verts.append(path[-1] + tan * 0.6 * (path[-1] - path[-2]).length)
            for s in range(m):
                faces.append(((n - 1) * m + s, (n - 1) * m + (s + 1) % m, len(verts) - 1))
        else:
            faces.append(tuple(range((n - 1) * m, n * m)))
        kw.setdefault("ang", 75)
        self.put(verts, faces, **kw)

    def plate(self, outline, t, at=(0, 0, 0), c=0.0, M=None, **kw):
        """Flat shape cut from an outline in XY, thickness t along Z, centred on at."""
        pts = [Vector((p[0], p[1])) for p in outline]
        area = sum(a.x * b.y - b.x * a.y for a, b in zip(pts, pts[1:] + pts[:1]))
        if area < 0:
            pts.reverse()
        n = len(pts)

        def inset(d):
            out = []
            for i in range(n):
                a, b, e = pts[i - 1], pts[i], pts[(i + 1) % n]
                d1, d2 = (b - a), (e - b)
                d1 = d1.normalized() if d1.length > 1e-6 else Vector((1, 0))
                d2 = d2.normalized() if d2.length > 1e-6 else d1
                n1, n2 = Vector((-d1.y, d1.x)), Vector((-d2.y, d2.x))
                mid = n1 + n2
                mid = mid.normalized() if mid.length > 1e-3 else n1
                out.append(b + mid * d / max(0.45, mid.dot(n1)))
            return out
        layers = [(pts, -t / 2), (pts, t / 2)] if c <= 0 else \
            [(inset(c), -t / 2), (pts, -t / 2 + c), (pts, t / 2 - c), (inset(c), t / 2)]
        verts, faces = [], []
        for ring, z in layers:
            verts += [(p.x + at[0], p.y + at[1], z + at[2]) for p in ring]
        for k in range(len(layers) - 1):
            for i in range(n):
                j = (i + 1) % n
                faces.append((k * n + i, k * n + j, (k + 1) * n + j, (k + 1) * n + i))
        faces.append(tuple(reversed(range(n))))
        faces.append(tuple(range((len(layers) - 1) * n, len(layers) * n)))
        kw.setdefault("ang", 30)
        self.put(verts, faces, M=M, **kw)

    def sheet(self, fn, nu, nv, t=1.0, wrap=False, **kw):
        """Surface fn(u, v) for u, v in 0..1, given a thickness. wrap joins u=1 to u=0."""
        cols = nu if wrap else nu + 1
        P = [[Vector(fn(i / nu, j / nv)) for i in range(cols)] for j in range(nv + 1)]
        top, low = [], []
        for j in range(nv + 1):
            for i in range(cols):
                i0, i1 = ((i - 1) % cols, (i + 1) % cols) if wrap else (max(i - 1, 0), min(i + 1, cols - 1))
                j0, j1 = max(j - 1, 0), min(j + 1, nv)
                nrm = (P[j][i1] - P[j][i0]).cross(P[j1][i] - P[j0][i])
                if nrm.length < 1e-6:
                    jj = j + 1 if j == 0 else j - 1
                    nrm = (P[jj][i1] - P[jj][i0]).cross(P[max(jj, j)][i] - P[min(jj, j)][i])
                nrm = nrm.normalized() if nrm.length > 1e-9 else Vector((0, 0, 1))
                tt = t(i / nu, j / nv) if callable(t) else t
                top.append(P[j][i] + nrm * tt / 2)
                low.append(P[j][i] - nrm * tt / 2)
        n = len(top)
        verts, faces = top + low, []
        span = cols if wrap else cols - 1
        for j in range(nv):
            for i in range(span):
                k = (i + 1) % cols
                q = (j * cols + i, j * cols + k, (j + 1) * cols + k, (j + 1) * cols + i)
                faces.append(q)
                faces.append(tuple(n + x for x in reversed(q)))
        edge = []
        for i in range(span):
            k = (i + 1) % cols
            edge += [(k, i), (nv * cols + i, nv * cols + k)]
        if not wrap:
            for j in range(nv):
                edge += [(j * cols, (j + 1) * cols), ((j + 1) * cols + cols - 1, j * cols + cols - 1)]
        faces += [(a, b, n + b, n + a) for a, b in edge]
        kw.setdefault("ang", 75)
        self.put(verts, faces, **kw)

    def hull(self, points, **kw):
        bm = bmesh.new()
        vs = [bm.verts.new(p) for p in points]
        out = bmesh.ops.convex_hull(bm, input=vs)
        dead = [g for g in out["geom_interior"] + out["geom_unused"] if isinstance(g, bmesh.types.BMVert)]
        if dead:
            bmesh.ops.delete(bm, geom=list(set(dead)), context="VERTS")
        bmesh.ops.dissolve_limit(bm, angle_limit=math.radians(6), verts=bm.verts, edges=bm.edges)
        bm.verts.ensure_lookup_table()
        for i, vert in enumerate(bm.verts):
            vert.index = i
        verts = [vert.co.copy() for vert in bm.verts]
        faces = [tuple(vert.index for vert in face.verts) for face in bm.faces]
        bm.free()
        kw.setdefault("ang", 24)
        self.put(verts, faces, **kw)

    def ground(self, fn, n=24, size=(400, 400), **kw):
        """Uneven ground seen from above only: fn(x, y) gives the height. No underside."""
        sx, sy = size
        verts = []
        for j in range(n + 1):
            for i in range(n + 1):
                x, y = (i / n - 0.5) * sx, (j / n - 0.5) * sy
                verts.append((x, y, fn(x, y)))
        w = n + 1
        faces = [(j * w + i, j * w + i + 1, (j + 1) * w + i + 1, (j + 1) * w + i) for j in range(n) for i in range(n)]
        kw.setdefault("ang", 70)
        kw.setdefault("wear", 0.0)
        kw.setdefault("part", 0.0)
        self.put(verts, faces, open_=True, **kw)

    def rock(self, size, at=(0, 0, 0), n=18, flat_base=False, M=None, **kw):
        """Faceted stone: hull of random points on a squarish ellipsoid."""
        pts = []
        for _ in range(n):
            d = Vector([self.rng.gauss(0, 1) for _ in range(3)]).normalized()
            k = 1.0 / (sum(abs(x) ** 3.2 for x in d) ** (1 / 3.2))
            p = d * k * self.rng.uniform(0.86, 1.0)
            if flat_base:
                p.z = max(p.z, -0.2)
            pts.append((at[0] + p.x * size[0] / 2, at[1] + p.y * size[1] / 2, at[2] + p.z * size[2] / 2))
        if M is not None:
            pts = [M @ Vector(p) for p in pts]
        self.hull(pts, **kw)

    # ---- small details shared by many meshes
    def rivet(self, at, normal=(0, 0, 1), r=1.6, seg=6, **kw):
        kw.setdefault("mat", "Brass")
        self.lathe([(r, -0.4 * r), (r * 0.8, r * 0.45), (0, r * 0.75)], seg, M=aim(normal, at), ang=80, **kw)

    def barnacle(self, at, normal=(0, 0, 1), r=4.0, **kw):
        kw.setdefault("mat", "Shell")
        self.lathe([(r, -0.2 * r), (r * 0.55, r * 0.8), (r * 0.38, r * 0.8), (0, r * 0.3)], 7,
                   M=aim(normal, at), ang=50, **kw)

    def ticks(self, r, count, size, z=0.0, a0=0.0, a1=360.0, long_every=0, M=None, **kw):
        """Graduation marks standing on a circle in XY. size is (radial, tangential, height)."""
        M = M or Matrix.Identity(4)
        step = (a1 - a0) / count
        for i in range(count):
            k = 1.7 if long_every and i % long_every == 0 else 1.0
            self.box((size[0] * k, size[1], size[2]), M=M @ RZ(a0 + step * i) @ T(r, 0, z), c=0, **kw)

    def gear(self, r, teeth, t, at=(0, 0, 0), hole=0.35, spokes=4, M=None, **kw):
        M = (M or Matrix.Identity(4)) @ T(*at)
        self.ring(r * 0.86, r * 0.2, t, seg=max(10, teeth), M=M, **kw)
        for i in range(teeth):
            self.box((r * 0.2, r * 2.2 / teeth, t), M=M @ RZ(360 * i / teeth) @ T(r * 0.9, 0, 0), c=0,
                     taper=(1, 1), **kw)
        self.ring(r * hole, r * hole * 0.55, t * 1.3, seg=8, M=M, **kw)
        for i in range(spokes):
            self.box((r * 0.55, r * 0.13, t * 0.7), M=M @ RZ(360 * i / spokes + 20) @ T(r * 0.46, 0, 0), c=0, **kw)

    def book(self, size, M=None, sh=1.0, mat="Cloth"):
        """Closed book lying flat: x is the page width, spine on -X, size (width, height, thickness)."""
        w, h, t = size
        b = t * 0.13
        for s in (-1, 1):
            self.box((w, h, b), (0, 0, s * (t - b) / 2), c=b * 0.35, M=M, mat=mat, sh=sh)
        self.box((w * 0.92, h * 0.93, t - 2 * b), (-w * 0.01, 0, 0), c=0, M=M, mat="Shell", sh=0.95)
        spine = [polar(t / 2, a)[:2] for a in range(90, 271, 30)]
        base = (M or Matrix.Identity(4)) @ T(-w / 2 + b, 0, 0) @ RX(90)
        self.plate([(p[0] * 0.45, p[1]) for p in spine], h, M=base, mat=mat, sh=sh * 0.9)
        for k in (-0.3, 0.3):
            self.plate([(p[0] * 0.55 - 0.1, p[1] * 1.04) for p in spine], h * 0.05, (0, 0, k * h), M=base, mat="Brass")

    # ---- finish
    def bounds(self):
        body = self.v[:self.body] if self.body else self.v
        lo = Vector([min(p[a] for p in body) for a in range(3)])
        hi = Vector([max(p[a] for p in body) for a in range(3)])
        return lo, hi

    def fit(self, size, pivot, warn=0.07):
        lo, hi = self.bounds()
        got = hi - lo
        if self.tile:                                           # drawn in place: a pebble on top must not sink the floor
            if max(abs(got[0] - size[0]), abs(got[1] - size[1])) > 1 or hi.z > 2.5 or abs(got[2] - size[2]) > 3:
                self.notes.append(f"tile drawn {got[0]:.1f} x {got[1]:.1f} x {got[2]:.1f}, top {hi.z:.1f}")
            if lo.z < -6:                                       # the slab itself ends where the list says
                pull = (size[2] - 5) / (-5 - lo.z)
                self.v = [Vector((p[0], p[1], -5 + (p[2] + 5) * pull)) if p[2] < -5 else Vector(p) for p in self.v]
            return
        s = Vector([size[a] / got[a] for a in range(3)])
        for a in range(3):
            if abs(s[a] - 1) > warn:
                self.notes.append(f"{'xyz'[a]} drawn {got[a]:.1f}, listed {size[a]:g}")
        mid = (lo + hi) / 2
        z0 = {"Base": lo.z, "Top": hi.z, "Centre": mid.z}[pivot]
        self.v = [Vector(((p.x - mid.x) * s.x, (p.y - mid.y) * s.y, (p.z - z0) * s.z)) for p in self.v]

    def finish(self, size=None, pivot="Base", rays=14):
        if size:
            self.fit(size, pivot)
        self.body = len(self.v)
        if self.sill:
            # Closes the crack between the foot of a wall and the floor. It goes below the pivot, because seen from
            # above one looks past the sunken joints at the edge of a floor tile; it does not count for the size.
            self.box((39.6, 400, 1.6 + SILL_DEPTH), (0.2, 0, (1.6 - SILL_DEPTH) / 2), c=0, mat=self.sill, sh=0.62, wear=0.0, part=0.0)
        me = bpy.data.meshes.new(self.name)
        me.from_pydata([tuple(p) for p in self.v], [], self.f)
        for m in self.mats:
            me.materials.append(preview_material(m))
        bm = bmesh.new()
        bm.from_mesh(me)
        bm.faces.ensure_lookup_table()
        lay_s = bm.loops.layers.float.new("shade")
        lay_a = bm.faces.layers.float.new("ang")
        lay_r = bm.faces.layers.float.new("rim")
        lay_w = bm.loops.layers.float.new("wear")
        lay_c = bm.loops.layers.float.new("cover")
        lay_p = bm.faces.layers.float.new("part")
        lay_u = bm.loops.layers.uv.new("UVMap")
        lay_g = bm.faces.layers.int.new("grained")
        for rows, blank in ((self.fw, None), (self.fc, None), (self.fp, 0.0), (self.fu, None), (self.fo, 0)):     # faces added by hand
            rows += [blank] * (len(self.f) - len(rows))
        for i, face in enumerate(bm.faces):
            face.material_index = self.fm[i]
            face.smooth = True
            face[lay_a] = self.fa[i]
            face[lay_r] = self.fr[i]
            face[lay_p] = self.fp[i]
            for n, (loop, value) in enumerate(zip(face.loops, self.fs[i])):
                loop[lay_s] = value
                worn = self.fw[i][n] if self.fw[i] else None
                loop[lay_w] = -1.0 if worn is None else worn
                loop[lay_c] = self.fc[i][n] if self.fc[i] else 0.0
                if self.fu[i]:
                    loop[lay_u].uv = self.fu[i][n]
                    face[lay_g] = 1
        bmesh.ops.recalc_face_normals(bm, faces=[f for i, f in enumerate(bm.faces) if not self.fo[i]])
        self._find_wear(bm, lay_w)
        for edge in bm.edges:
            fs = edge.link_faces
            if len(fs) == 2:
                same = fs[0].material_index == fs[1].material_index
                edge.smooth = same and math.degrees(edge.calc_face_angle(0.0)) <= max(fs[0][lay_a], fs[1][lay_a])
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3], quad_method="SHORT_EDGE",
                              ngon_method="EAR_CLIP")
        dead = [f for f in bm.faces if f.calc_area() < 1e-5]
        if dead:
            bmesh.ops.delete(bm, geom=dead, context="FACES")
        self._paint(bm, lay_s, lay_r, rays, lay_w, lay_c, lay_p)
        for name in ("shade", "wear", "cover"):
            bm.loops.layers.float.remove(bm.loops.layers.float[name])
        for name in ("ang", "rim", "part"):
            bm.faces.layers.float.remove(bm.faces.layers.float[name])
        bm.faces.layers.int.remove(bm.faces.layers.int["grained"])
        bm.to_mesh(me)
        bm.free()
        me.color_attributes.active_color_index = 0
        me.color_attributes.render_color_index = 0
        obj = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(obj)
        return obj

    @staticmethod
    def _find_wear(bm, lay_w):
        """Narrow faces between two outward bends are bevels, so they are worn. Only where the maker said nothing."""
        width = [f.calc_area() / max(1e-6, max(e.calc_length() for e in f.edges)) for f in bm.faces]
        bm.faces.index_update()
        for face in bm.faces:
            if all(loop[lay_w] >= 0 for loop in face.loops):
                continue
            bends, wide = 0.0, 0
            for edge in face.edges:
                if len(edge.link_faces) == 2:
                    bend = math.degrees(edge.calc_face_angle_signed(0.0))
                    other = edge.link_faces[0] if edge.link_faces[1] is face else edge.link_faces[1]
                    if bend > 14:
                        bends += bend
                        wide += 1 if width[other.index] > width[face.index] * 2.5 else 0
            worn = 1.0 if wide >= 2 and bends > 45 and width[face.index] < 4.5 else 0.0
            for loop in face.loops:
                if loop[lay_w] < 0:
                    loop[lay_w] = worn

    def _paint(self, bm, lay_s, lay_r, rays, lay_w=None, lay_c=None, lay_p=None):
        """Vertex colour: R is the part shade times a soft contact shadow, G = R x (1 - edge wear), B = R x (1 - cover),
        so plain grey means neither. Alpha is a number for the part, so each stone can get its own tone.
        UVs are a box projection, 1 per metre. On Glow and Veil faces U holds the rim flag instead."""
        col = bm.loops.layers.color.new("Col")
        uv = bm.loops.layers.uv.get("UVMap") or bm.loops.layers.uv.new("UVMap")
        done = bm.faces.layers.int.get("grained")
        bm.normal_update()
        lo, hi = self.bounds()
        reach = max(12.0, min(70.0, 0.3 * max(hi - lo)))
        tree = BVHTree.FromBMesh(bm)
        dirs, ga = [], math.pi * (3 - math.sqrt(5))
        for i in range(rays):
            z = math.sqrt(1 - (i + 0.5) / rays)
            r = math.sqrt(max(0, 1 - z * z))
            dirs.append(Vector((r * math.cos(ga * i), r * math.sin(ga * i), z)))
        lit = [self.mats[i] not in ("Glow", "Veil", "Amber") for i in range(len(self.mats))]
        cache = {}
        for face in bm.faces:
            fx = self.mats[face.material_index] in ("Glow", "Veil")
            nrm = face.normal
            axis = max(range(3), key=lambda a: abs(nrm[a]))
            for loop in face.loops:
                p = loop.vert.co
                shade = loop[lay_s]
                if lit[face.material_index] and rays:
                    key = (loop.vert.index, round(nrm.x * 2), round(nrm.y * 2), round(nrm.z * 2))
                    if key not in cache:
                        n = (nrm + loop.vert.normal * 0.5).normalized()
                        q = Vector((0, 0, 1)).rotation_difference(n)
                        start = p + n * 0.25
                        open_ = 0.0
                        for d in dirs:
                            hit = tree.ray_cast(start, q @ d, reach)
                            open_ += 1.0 if hit[0] is None else (hit[3] / reach) ** 0.7
                        open_ /= rays
                        if self.tile:
                            rim = smooth01((max(abs(p.x), abs(p.y)) - 130) / 60)
                            open_ = lerp(open_, smooth01(1 + (p.z - hi.z) / 9 + 0.15), rim) if p.z <= 0.01 else open_
                        cache[key] = lerp(1.0, 0.42 + 0.58 * open_, self.ao)
                    shade *= cache[key]
                g = max(0.0, min(1.0, shade))
                worn = max(0.0, min(1.0, loop[lay_w])) if lay_w and not fx else 0.0
                grown = loop[lay_c] if lay_c and not fx else 0.0
                if self.grow and not fx:
                    grown = max(grown, self.grow(p))
                grown = max(0.0, min(1.0, grown))
                loop[col] = (g, g * (1 - worn), g * (1 - grown), face[lay_p] if lay_p and not fx else 1.0)
                if fx:
                    loop[uv].uv = (face[lay_r], 0.5)
                elif not (done and face[done]):
                    a, b = [(1, 2), (0, 2), (0, 1)][axis]
                    loop[uv].uv = (p[a] / 100.0, p[b] / 100.0)


# ---------------------------------------------------------------- Scene, materials, export

def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 0.01
    return scene


def preview_material(name):
    """Slot material. The name is what Unreal sees; the nodes only serve our own renders."""
    mat = bpy.data.materials.get(name)
    if mat:
        return mat
    tint, rough, metal, glow = MATS[name]
    mat = bpy.data.materials.new(name)
    if mat.node_tree is None:
        mat.use_nodes = True
    tree = mat.node_tree
    bsdf = next((n for n in tree.nodes if n.type == "BSDF_PRINCIPLED"), None)
    if bsdf is None:
        bsdf = tree.nodes.new("ShaderNodeBsdfPrincipled")
        out = tree.nodes.new("ShaderNodeOutputMaterial")
        tree.links.new(bsdf.outputs[0], out.inputs[0])
    col = tree.nodes.new("ShaderNodeVertexColor")
    col.layer_name = "Col"
    split = tree.nodes.new("ShaderNodeSeparateColor")         # only red is the shade
    tree.links.new(col.outputs["Color"], split.inputs[0])
    mix = tree.nodes.new("ShaderNodeVectorMath")
    mix.operation = "MULTIPLY"
    mix.inputs[1].default_value = tint
    tree.links.new(split.outputs[0], mix.inputs[0])
    tree.links.new(mix.outputs[0], bsdf.inputs["Base Color"])
    tree.links.new(mix.outputs[0], bsdf.inputs["Emission Color"])
    bsdf.inputs["Roughness"].default_value = rough
    bsdf.inputs["Metallic"].default_value = metal
    bsdf.inputs["Emission Strength"].default_value = min(glow, 0.75)      # keeps the hue in our renders
    if name in ("Veil", "Glow"):
        bsdf.inputs["Alpha"].default_value = 0.55
    mat.diffuse_color = (*tint, 1)
    return mat


def add_hulls(obj, row):
    """UCX boxes for the mesh: one for Solid, two posts and a lintel for Frame."""
    sx, sy, sz = row["size"]
    z0 = {"Base": 0.0, "Top": -sz, "Centre": -sz / 2}[row["pivot"]]
    boxes = []
    if row["collision"] == "Solid":
        boxes = [((sx, sy, sz), (0, 0, z0 + sz / 2))]
    elif row["collision"] == "Frame":
        gap, clear = 220.0, 260.0
        side = (sy - gap) / 2
        boxes = [((sx, side, sz), (0, s * (gap + side) / 2, z0 + sz / 2)) for s in (-1, 1)]
        boxes.append(((sx, gap, sz - clear), (0, 0, z0 + (sz + clear) / 2)))
    out = []
    for i, (size, at) in enumerate(boxes):
        me = bpy.data.meshes.new(f"UCX_{row['name']}_{i:02d}")
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation(at) @ Matrix.Diagonal((*size, 1.0)))
        bm.to_mesh(me)
        bm.free()
        hull = bpy.data.objects.new(me.name, me)
        bpy.context.scene.collection.objects.link(hull)
        out.append(hull)
    return out


def export_fbx(objects, path):
    for obj in bpy.context.scene.objects:
        obj.select_set(obj in objects)
    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.export_scene.fbx(filepath=path, use_selection=True, object_types={"MESH"}, apply_unit_scale=True,
                             apply_scale_options="FBX_SCALE_NONE", axis_forward="-Z", axis_up="Y",
                             bake_space_transform=False, mesh_smooth_type="FACE", use_mesh_modifiers=True,
                             add_leaf_bones=False, bake_anim=False, colors_type="SRGB")


def update_manifest(out_dir, entries, file="manifest.json"):
    """Facts about each exported mesh, merged over runs. check_assets.py compares Unreal with it.
    Animals and people have files of their own: manifest_animals.json and manifest_people.json."""
    path = os.path.join(out_dir, file)
    data = {}
    if os.path.exists(path):
        with open(path, encoding="utf-8") as handle:
            data = json.load(handle)
    data.update(entries)
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(dict(sorted(data.items())), handle, indent=1)


# ---------------------------------------------------------------- Renders

def setup_render(width, height, samples=24, transparent=False, world=0.55):
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = samples
    scene.cycles.use_denoising = False
    scene.cycles.max_bounces = 3
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 8
    scene.render.resolution_x, scene.render.resolution_y = width, height
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = transparent
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA" if transparent else "RGB"
    scene.view_settings.view_transform = "Standard"
    w = bpy.data.worlds.new("Sky")
    scene.world = w
    if w.node_tree is None:
        w.use_nodes = True
    bg = next((n for n in w.node_tree.nodes if n.type == "BACKGROUND"), None)
    if bg is None:
        bg = w.node_tree.nodes.new("ShaderNodeBackground")
        out = w.node_tree.nodes.new("ShaderNodeOutputWorld")
        w.node_tree.links.new(bg.outputs[0], out.inputs[0])
    bg.inputs[0].default_value = (0.55, 0.65, 0.75, 1)
    bg.inputs[1].default_value = world
    return scene


def add_sun(direction, strength, colour=(1, 1, 1), angle=6):
    light = bpy.data.lights.new("Sun", "SUN")
    light.energy, light.color, light.angle = strength, colour, math.radians(angle)
    obj = bpy.data.objects.new("Sun", light)
    obj.rotation_mode = "QUATERNION"
    obj.rotation_quaternion = Vector((0, 0, -1)).rotation_difference(Vector(direction).normalized())
    bpy.context.scene.collection.objects.link(obj)


def ortho_camera(yaw, pitch, scale, target=(0, 0, 0)):
    """Orthographic camera looking down by pitch degrees, standing at compass angle yaw from the target."""
    cam = bpy.data.cameras.new("Cam")
    cam.type, cam.ortho_scale = "ORTHO", scale
    cam.clip_start, cam.clip_end = 1, 100000
    obj = bpy.data.objects.new("Cam", cam)
    bpy.context.scene.collection.objects.link(obj)
    bpy.context.scene.camera = obj
    away = Vector((math.cos(math.radians(yaw)) * math.cos(math.radians(pitch)),
                   math.sin(math.radians(yaw)) * math.cos(math.radians(pitch)), math.sin(math.radians(pitch))))
    rot = away.to_track_quat("Z", "Y")
    obj.rotation_mode = "QUATERNION"
    obj.rotation_quaternion = rot
    obj.location = Vector(target) + away * 5000
    return obj, rot @ Vector((1, 0, 0)), rot @ Vector((0, 1, 0)), away


def contact_sheet(items, path, yaw=35, pitch=30, columns=5, cell=300, samples=20):
    """items: list of (label, [objects]). Each cell is scaled to fill its box."""
    rows = math.ceil(len(items) / columns)
    setup_render(columns * cell, rows * cell, samples)
    bpy.context.scene.world.node_tree.nodes["Background"].inputs[0].default_value = (0.30, 0.33, 0.36, 1)
    size = 100.0
    _, right, up, away = ortho_camera(yaw, pitch, size * max(columns, rows))
    add_sun(-(away * 0.8 + up * 0.9 - right * 0.9), 4.2, (1.0, 0.95, 0.88))
    add_sun(-(right * 1.0 + up * 0.2 + away * 0.3), 1.6, (0.6, 0.8, 1.0))
    keep = {o for _, objs in items for o in objs}
    for obj in bpy.context.scene.objects:
        if obj.type == "MESH" and obj not in keep:
            obj.hide_render = True
    for i, (label, objs) in enumerate(items):
        corners = [o.matrix_world @ v.co for o in objs for v in o.data.vertices]
        xs, ys = [c.dot(right) for c in corners], [c.dot(up) for c in corners]
        s = size * 0.82 / max(max(xs) - min(xs), max(ys) - min(ys))
        cx, cy = (max(xs) + min(xs)) / 2, (max(ys) + min(ys)) / 2
        centre = right * ((i % columns) - (columns - 1) / 2) * size + up * ((rows - 1) / 2 - i // columns) * size
        move = Matrix.Translation(centre + up * size * 0.04 - (right * cx + up * cy) * s) @ Matrix.Scale(s, 4)
        for o in objs:
            o.matrix_world = move @ o.matrix_world
        text = bpy.data.curves.new(label, "FONT")
        text.body, text.size, text.align_x = label, size * 0.065, "CENTER"
        text.materials.append(label_material())
        t = bpy.data.objects.new("Label", text)
        t.rotation_mode = "QUATERNION"
        t.rotation_quaternion = bpy.context.scene.camera.rotation_quaternion
        t.location = centre - up * size * 0.475 + away * 1500
        bpy.context.scene.collection.objects.link(t)
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)


def label_material():
    mat = bpy.data.materials.get("Label")
    if mat is None:
        mat = bpy.data.materials.new("Label")
        if mat.node_tree is None:
            mat.use_nodes = True
        tree = mat.node_tree
        tree.nodes.clear()
        emit = tree.nodes.new("ShaderNodeEmission")
        emit.inputs[0].default_value = (1, 1, 1, 1)
        out = tree.nodes.new("ShaderNodeOutputMaterial")
        tree.links.new(emit.outputs[0], out.inputs[0])
    return mat
