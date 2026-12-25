"""GLOAMDELVE people kit: sculpts clothed figures from distance fields and binds them to the engine's skeleton.

Units are centimetres. In Blender a figure faces -Y and its left hand is on +X; Unreal turns that into facing +Y.
Every figure uses the same skeleton in the same rest pose, so every clip fits every figure. Extra bones for cloth, hair
and lanterns hang from the standard ones; UGloamBody moves them with springs.

How a figure is made: Clay (a grid of distances) is filled with soft shapes, turned into a surface with OpenVDB, thinned
to the triangle budget, painted per vertex and given normals from the full field, so a light mesh shades like a dense one.
"""
import json
import math
import os

import bmesh
import bpy
import numpy as np
import openvdb
from mathutils import Matrix, Quaternion, Vector
from mathutils.bvhtree import BVHTree

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
ART = os.path.join(ROOT, "Art", "Bodies")
WORK = os.path.join(ART, "Work")
F = np.float32


def say(text):
    print("GLOAM " + text, flush=True)


# ---------------------------------------------------------------- Noise

_rng = np.random.default_rng(7)
_perm = np.concatenate([_rng.permutation(256)] * 3).astype(np.int32)
_grad = _rng.normal(size=(256, 3)).astype(F)
_grad /= np.linalg.norm(_grad, axis=1, keepdims=True)


def noise(x, y, z, scale=10.0, seed=0.0):
    """Gradient noise in about -1..1, for arrays that broadcast."""
    x, y, z = np.broadcast_arrays(x, y, z)
    x, y, z = x / scale + seed * 7.13, y / scale + seed * 3.71, z / scale + seed * 11.9
    ix, iy, iz = np.floor(x).astype(np.int32), np.floor(y).astype(np.int32), np.floor(z).astype(np.int32)
    fx, fy, fz = (x - ix).astype(F), (y - iy).astype(F), (z - iz).astype(F)
    u, v, w = (t * t * t * (t * (t * 6 - 15) + 10) for t in (fx, fy, fz))
    out = 0.0
    for cx in (0, 1):
        a = _perm[(ix + cx) & 255]
        wx = u if cx else 1 - u
        for cy in (0, 1):
            b = _perm[a + ((iy + cy) & 255)]
            wy = v if cy else 1 - v
            for cz in (0, 1):
                g = _grad[_perm[b + ((iz + cz) & 255)]]
                wz = w if cz else 1 - w
                out = out + wx * wy * wz * (g[..., 0] * (fx - cx) + g[..., 1] * (fy - cy) + g[..., 2] * (fz - cz))
    return out * 1.6


def fbm(x, y, z, scale=10.0, seed=0.0, octaves=3):
    out, k = 0.0, 1.0
    for i in range(octaves):
        out = out + noise(x, y, z, scale / 2 ** i, seed + i * 1.7) * k
        k *= 0.5
    return out


def step01(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    return a + (b - a) * t


# ---------------------------------------------------------------- Distance shapes: functions of x, y, z

def cone(a, b, ra, rb=None, flat=None, up=(0, 0, 1)):
    """Limb from a to b with a radius at each end. flat=(axis vector, factor) makes the section oval."""
    a, b = np.array(a, F), np.array(b, F)
    rb = ra if rb is None else rb
    ab = b - a
    ll = max(float(ab @ ab), 1e-6)

    def fn(x, y, z):
        px, py, pz = x - a[0], y - a[1], z - a[2]
        t = np.clip((px * ab[0] + py * ab[1] + pz * ab[2]) / ll, 0, 1)
        dx, dy, dz = px - ab[0] * t, py - ab[1] * t, pz - ab[2] * t
        if flat is not None:
            n, k = np.array(flat[0], F), flat[1]
            n = n / np.linalg.norm(n)
            d = dx * n[0] + dy * n[1] + dz * n[2]
            dx, dy, dz = dx + n[0] * d * (1 / k - 1), dy + n[1] * d * (1 / k - 1), dz + n[2] * d * (1 / k - 1)
        d = np.sqrt(dx * dx + dy * dy + dz * dz) - (ra + (rb - ra) * t)
        return d
    r = max(ra, rb) * 1.15
    return fn, np.minimum(a, b) - r, np.maximum(a, b) + r


def _turn(rot):
    if rot is None:
        return None
    if isinstance(rot, Matrix):
        return np.array(rot.to_3x3(), F)
    e = [math.radians(v) for v in rot]
    return np.array((Matrix.Rotation(e[2], 3, "Z") @ Matrix.Rotation(e[1], 3, "Y") @ Matrix.Rotation(e[0], 3, "X")), F)


def _local(c, R, x, y, z):
    x, y, z = x - c[0], y - c[1], z - c[2]
    if R is None:
        return x, y, z
    return (x * R[0, 0] + y * R[1, 0] + z * R[2, 0], x * R[0, 1] + y * R[1, 1] + z * R[2, 1],
            x * R[0, 2] + y * R[1, 2] + z * R[2, 2])


def egg(c, r, rot=None):
    """Ellipsoid with radii r, turned by degrees round x, y, z (or a matrix)."""
    R = _turn(rot)
    r = np.array(r, F)

    def fn(x, y, z):
        x, y, z = _local(c, R, x, y, z)
        k0 = np.sqrt((x / r[0]) ** 2 + (y / r[1]) ** 2 + (z / r[2]) ** 2)
        k1 = np.sqrt((x / r[0] ** 2) ** 2 + (y / r[1] ** 2) ** 2 + (z / r[2] ** 2) ** 2)
        return k0 * (k0 - 1) / np.maximum(k1, 1e-5)
    e = float(r.max())
    return fn, np.array(c, F) - e, np.array(c, F) + e


def block(c, half, rot=None, round_=0.5):
    R = _turn(rot)
    half = np.array(half, F) - round_

    def fn(x, y, z):
        x, y, z = _local(c, R, x, y, z)
        qx, qy, qz = np.abs(x) - half[0], np.abs(y) - half[1], np.abs(z) - half[2]
        o = np.sqrt(np.maximum(qx, 0) ** 2 + np.maximum(qy, 0) ** 2 + np.maximum(qz, 0) ** 2)
        return o + np.minimum(np.maximum(qx, np.maximum(qy, qz)), 0) - round_
    e = float(np.linalg.norm(half + round_))
    return fn, np.array(c, F) - e, np.array(c, F) + e


def rod(c, r, half, rot=None, round_=0.3):
    """Cylinder along its local z."""
    R = _turn(rot)

    def fn(x, y, z):
        x, y, z = _local(c, R, x, y, z)
        qx, qz = np.sqrt(x * x + y * y) - r + round_, np.abs(z) - half + round_
        return np.sqrt(np.maximum(qx, 0) ** 2 + np.maximum(qz, 0) ** 2) + np.minimum(np.maximum(qx, qz), 0) - round_
    e = math.hypot(r, half)
    return fn, np.array(c, F) - e, np.array(c, F) + e


def hoop(c, r, t, rot=None, oval=1.0, tall=1.0):
    """Ring round its local z. oval stretches it along local y; tall makes the section higher than wide."""
    R = _turn(rot)

    def fn(x, y, z):
        x, y, z = _local(c, R, x, y, z)
        q = np.sqrt(x * x + (y / oval) ** 2) - r
        return np.sqrt(q * q + (z / tall) ** 2) - t
    e = r * max(1, oval) + t * max(1, tall)
    return fn, np.array(c, F) - e, np.array(c, F) + e


def path(points, radii, round_steps=0):
    """Several cones in a row as one shape, for cords, braids and horns."""
    parts = [cone(points[i], points[i + 1], radii[i], radii[i + 1]) for i in range(len(points) - 1)]

    def fn(x, y, z):
        d = parts[0][0](x, y, z)
        for p in parts[1:]:
            d = np.minimum(d, p[0](x, y, z))
        return d
    return fn, np.min([p[1] for p in parts], 0), np.max([p[2] for p in parts], 0)


def turned(profile, c=(0, 0, 0), rot=None, squash=1.0):
    """Solid of revolution round local z from (radius, z) pairs, low to high. squash flattens it along local y."""
    R = _turn(rot)
    rs, zs = np.array([p[0] for p in profile], F), np.array([p[1] for p in profile], F)

    def fn(x, y, z):
        x, y, z = _local(c, R, x, y, z)
        q = np.sqrt(x * x + (y / squash) ** 2)
        side = (q - np.interp(z, zs, rs).astype(F)) * 0.8
        return np.maximum(side, np.maximum(zs[0] - z, z - zs[-1]))
    e = math.hypot(float(rs.max()), float(np.abs(zs).max()))
    return fn, np.array(c, F) - e, np.array(c, F) + e


# ---------------------------------------------------------------- Clay

class Clay:
    """Distances on a grid, negative inside."""
    FAR = 9.0

    def __init__(self, lo, hi, h=0.6):
        self.h = h
        self.lo = np.array(lo, F)
        self.n = np.ceil((np.array(hi, F) - self.lo) / h).astype(int) + 1
        self.f = np.full(self.n, self.FAR, F)

    def copy(self):
        new = object.__new__(Clay)
        new.h, new.lo, new.n, new.f = self.h, self.lo, self.n, self.f.copy()
        return new

    def axes(self, lo=None, hi=None):
        a = np.zeros(3, int) if lo is None else np.clip(((np.array(lo) - self.lo) / self.h).astype(int), 0, self.n)
        b = self.n if hi is None else np.clip(((np.array(hi) - self.lo) / self.h).astype(int) + 2, 0, self.n)
        s = tuple(slice(int(a[i]), int(b[i])) for i in range(3))
        c = [self.lo[i] + self.h * np.arange(s[i].start, s[i].stop, dtype=F) for i in range(3)]
        return s, c[0][:, None, None], c[1][None, :, None], c[2][None, None, :]

    def _region(self, shape, k):
        fn, lo, hi = shape
        s, x, y, z = self.axes(lo - k - 2, hi + k + 2)
        if any(q.stop <= q.start for q in s):
            return None, None
        return s, fn(x, y, z)

    def add(self, shape, k=0.0):
        """Union. k is the width of the soft join."""
        s, d = self._region(shape, k)
        if s is not None:
            a = self.f[s]
            m = np.minimum(a, d)
            if k > 0:
                q = np.maximum(k - np.abs(a - d), 0) / k
                m = m - q * q * k * 0.25
            self.f[s] = m
        return self

    def cut(self, shape, k=0.0):
        s, d = self._region(shape, k)
        if s is not None:
            a = self.f[s]
            m = np.maximum(a, -d)
            if k > 0:
                q = np.maximum(k - np.abs(a + d), 0) / k
                m = m + q * q * k * 0.25
            self.f[s] = m
        return self

    def both(self, fn, amount=1.0):
        """Mirror helper is in the callers; this one keeps only what is inside fn(x, y, z) < 0."""
        s, x, y, z = self.axes()
        self.f = np.maximum(self.f, fn(x, y, z).astype(F))
        return self

    def push(self, fn, lo=None, hi=None):
        """Moves the surface outwards by fn(x, y, z) centimetres."""
        s, x, y, z = self.axes(lo, hi)
        self.f[s] = self.f[s] - np.broadcast_to(fn(x, y, z), self.f[s].shape).astype(F)
        return self

    def grow(self, d):
        self.f = self.f - F(d)
        return self

    def shell(self, thick):
        """Keeps a skin of this thickness under the surface."""
        self.f = np.maximum(self.f, -(self.f + F(thick)))
        return self

    def merge(self, other, k=0.0):
        """Union with clay of the same grid."""
        q = np.maximum(k - np.abs(self.f - other.f), 0) / k if k > 0 else 0
        self.f = np.minimum(self.f, other.f) - q * q * k * 0.25
        return self

    def sample(self, p):
        """Field at points (n, 3), trilinear; FAR outside."""
        q = (np.asarray(p, F) - self.lo) / self.h
        out = np.any((q < 0) | (q > self.n - 1.001), axis=1)
        q = np.clip(q, 0, self.n - 1.001)
        i = q.astype(int)
        t = q - i
        r = 0.0
        for cx in (0, 1):
            for cy in (0, 1):
                for cz in (0, 1):
                    w = (t[:, 0] if cx else 1 - t[:, 0]) * (t[:, 1] if cy else 1 - t[:, 1]) * (t[:, 2] if cz else 1 - t[:, 2])
                    r = r + w * self.f[i[:, 0] + cx, i[:, 1] + cy, i[:, 2] + cz]
        r[out] = self.FAR
        return r

    def slope(self, p, e=None):
        e = e or self.h
        g = np.stack([self.sample(p + d) - self.sample(p - d) for d in np.eye(3, dtype=F) * e], 1)
        return g / np.maximum(np.linalg.norm(g, axis=1, keepdims=True), 1e-6)

    def surface(self):
        """Points and faces of the zero level."""
        self.f[0], self.f[-1] = self.FAR, self.FAR
        self.f[:, 0], self.f[:, -1] = self.FAR, self.FAR
        self.f[:, :, 0], self.f[:, :, -1] = self.FAR, self.FAR
        grid = openvdb.FloatGrid(4.0)
        grid.copyFromArray(np.clip(self.f, -4, 4))
        grid.transform = openvdb.createLinearTransform(voxelSize=self.h)
        pts, quads = grid.convertToQuads(isovalue=0.0)
        return pts.astype(F) + self.lo, quads


# ---------------------------------------------------------------- Pieces of a figure

class Piece:
    """One sculpted part: a mesh in one material, with paint and bones."""

    def __init__(self, name, mat, clay, tris, paint, weigh, small=1.0):   # small: extra room on the texture sheet
        self.name, self.mat, self.clay, self.tris, self.paint, self.weigh, self.small = name, mat, clay, tris, paint, weigh, small


def thin(points, faces, tris, name):
    """Blender object holding the surface, reduced to the wanted number of triangles."""
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(points.tolist(), [], faces.tolist())
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    count = len(faces) * 2
    if count > tris:
        mod = obj.modifiers.new("thin", "DECIMATE")
        mod.ratio = tris / count
        mod.use_collapse_triangulate = True
        deps = bpy.context.evaluated_depsgraph_get()
        fresh = bpy.data.meshes.new_from_object(obj.evaluated_get(deps))
        obj.modifiers.clear()
        obj.data = fresh
        bpy.data.meshes.remove(mesh)
    return obj


def verts_of(mesh):
    a = np.empty(len(mesh.vertices) * 3, F)
    mesh.vertices.foreach_get("co", a)
    return a.reshape(-1, 3)


# ---------------------------------------------------------------- Skeleton

class Rig:
    """The engine's skeleton as exported from Unreal, plus our own cloth bones, and the skin weights to copy from."""

    def __init__(self, keep_manny=True):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        s = bpy.context.scene
        s.unit_settings.system, s.unit_settings.scale_length = "METRIC", 0.01
        s.render.fps = 30
        bpy.ops.import_scene.fbx(filepath=os.path.join(WORK, "Manny.fbx"), automatic_bone_orientation=False)
        self.arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
        manny = next(o for o in bpy.data.objects if o.type == "MESH")
        for o in list(bpy.data.objects):
            if o not in (self.arm, manny):
                bpy.data.objects.remove(o)
        self.arm.name = "root"
        self.at = {b.name: np.array(b.head_local, F) for b in self.arm.data.bones}
        self.standard = list(self.at)
        self.extra = {}
        # Skin weights of the engine's figure, as a lookup.
        me = manny.data
        me.calc_loop_triangles()
        self.names = [g.name for g in manny.vertex_groups]
        self.mv = verts_of(me)
        self.mw = np.zeros((len(me.vertices), len(self.names)), F)
        for v in me.vertices:
            for g in v.groups:
                self.mw[v.index, g.group] = g.weight
        self.mt = [tuple(t.vertices) for t in me.loop_triangles]
        self.bvh = BVHTree.FromPolygons([Vector(v) for v in self.mv], self.mt)
        bpy.data.objects.remove(manny)

    def add_bone(self, name, parent, head, tail):
        """A cloth bone. Its Y axis runs along it, as Blender likes; Unreal does not mind."""
        bpy.context.view_layer.objects.active = self.arm
        bpy.ops.object.mode_set(mode="EDIT")
        b = self.arm.data.edit_bones.new(name)
        b.head, b.tail, b.parent, b.use_connect = Vector(head), Vector(tail), self.arm.data.edit_bones[parent], False
        bpy.ops.object.mode_set(mode="OBJECT")
        self.at[name] = np.array(head, F)
        self.extra[name] = (parent, np.array(head, F), np.array(tail, F))

    def chain(self, name, parent, points):
        for i in range(len(points) - 1):
            self.add_bone("%s_%d" % (name, i + 1), parent if i == 0 else "%s_%d" % (name, i), points[i], points[i + 1])

    # ---- weights: dict bone -> array
    def skin(self, p, only=None, never=()):
        """Weights copied from the nearest place on the engine's figure. only: bone name parts that may be used."""
        out = np.zeros((len(p), len(self.names)), F)
        for i, v in enumerate(p):
            loc, _, t, _ = self.bvh.find_nearest(Vector(v))
            a, b, c = self.mt[t]
            A, B, C = self.mv[a], self.mv[b], self.mv[c]
            q = np.array(loc, F)
            d00, d01, d11 = (B - A) @ (B - A), (B - A) @ (C - A), (C - A) @ (C - A)
            d20, d21 = (q - A) @ (B - A), (q - A) @ (C - A)
            den = max(d00 * d11 - d01 * d01, 1e-9)
            vv, ww = (d11 * d20 - d01 * d21) / den, (d00 * d21 - d01 * d20) / den
            out[i] = self.mw[a] * (1 - vv - ww) + self.mw[b] * vv + self.mw[c] * ww
        for j, n in enumerate(self.names):
            if (only and not any(k in n for k in only)) or any(k in n for k in never):
                out[:, j] = 0
        total = out.sum(1, keepdims=True)
        bad = total[:, 0] < 1e-4
        out /= np.maximum(total, 1e-6)
        res = {n: out[:, j] for j, n in enumerate(self.names) if out[:, j].any()}
        if bad.any():                                        # nothing allowed nearby: take the closest allowed bone
            fall = [n for n in self.names if not only or any(k in n for k in only)]
            d = np.stack([np.linalg.norm(p[bad] - self.at[n], axis=1) for n in fall], 1).argmin(1)
            for j, n in enumerate(fall):
                w = res.setdefault(n, np.zeros(len(p), F)).copy()
                w[np.flatnonzero(bad)[d == j]] = 1
                res[n] = w
        return res


def rigid(bone):
    return lambda p, rig: {bone: np.ones(len(p), F)}


def blend_weights(a, b, t):
    """a where t is 0, b where t is 1."""
    out = {}
    for n in set(a) | set(b):
        out[n] = (a[n] * (1 - t) if n in a else 0) + (b[n] * t if n in b else 0)
    return out


def smooth_weights(w, edges, count, rounds=4):
    a, b = edges[:, 0], edges[:, 1]
    deg = np.bincount(a, minlength=count) + np.bincount(b, minlength=count)
    for n in list(w):
        v = np.array(w[n], F)
        for _ in range(rounds):
            s = np.bincount(a, weights=v[b], minlength=count) + np.bincount(b, weights=v[a], minlength=count)
            v = (0.4 * v + 0.6 * s / np.maximum(deg, 1)).astype(F)
        w[n] = v
    return w


def limit_weights(w, most=6):
    names = list(w)
    m = np.stack([w[n] for n in names], 1)
    if m.shape[1] > most:
        cut = np.sort(m, 1)[:, -most][:, None]
        m = np.where(m < cut, 0, m)
    m[m < 0.01] = 0
    m /= np.maximum(m.sum(1, keepdims=True), 1e-6)
    return {n: m[:, j] for j, n in enumerate(names) if m[:, j].any()}


# ---------------------------------------------------------------- Putting a figure together

class Figure:
    def __init__(self, name, rig):
        self.name, self.rig, self.pieces, self.objs = name, rig, [], []

    def piece(self, *args, **kw):
        self.pieces.append(Piece(*args, **kw))

    def build(self, budget=None, hide=0.9):
        """All pieces to one mesh. Triangles well inside another piece are thrown away."""
        rig, total = self.rig, sum(p.tris for p in self.pieces)
        k = min(1.0, budget / total) if budget else 1.0
        made = []
        for p in self.pieces:
            pts, faces = p.clay.surface()
            if len(faces) == 0:
                raise RuntimeError(self.name + ": nothing in " + p.name)
            made.append([p, thin(pts, faces, int(p.tris * k), p.name)])
        for p, obj in made:
            me = obj.data
            v = verts_of(me)
            # Hidden triangles
            deep = np.zeros(len(v), bool)
            for q, _ in made:
                if q is not p:
                    deep |= q.clay.sample(v) < -hide
            if deep.any():
                bm = bmesh.new()
                bm.from_mesh(me)
                bm.verts.ensure_lookup_table()
                gone = [f for f in bm.faces if all(deep[x.index] for x in f.verts)]
                bmesh.ops.delete(bm, geom=gone, context="FACES")
                loose = [x for x in bm.verts if not x.link_faces]
                bmesh.ops.delete(bm, geom=loose, context="VERTS")
                bm.to_mesh(me)
                bm.free()
                v = verts_of(me)
            if len(v) == 0:
                raise RuntimeError(self.name + ": all of " + p.name + " is hidden")
            w = p.weigh(v, rig)
            ed = np.empty(len(me.edges) * 2, np.int32)
            me.edges.foreach_get("vertices", ed)
            w = limit_weights(smooth_weights(w, ed.reshape(-1, 2), len(v), 0 if len(w) == 1 else 3))
            for bone, a in w.items():
                g = obj.vertex_groups.new(name=bone)
                for i in np.flatnonzero(a):
                    g.add([int(i)], float(a[i]), "REPLACE")
            tag = me.attributes.new("piece", "INT", "FACE")
            tag.data.foreach_set("value", np.full(len(me.polygons), self.pieces.index(p), np.int32))
            n = p.clay.slope(v, p.clay.h * 0.8)
            keep = me.attributes.new("slope", "FLOAT_VECTOR", "POINT")
            keep.data.foreach_set("vector", n.ravel())
            me.materials.clear()
            me.materials.append(material(p.mat))
            self.objs.append(obj)
        bpy.ops.object.select_all(action="DESELECT")
        for o in self.objs:
            o.select_set(True)
        bpy.context.view_layer.objects.active = self.objs[0]
        bpy.ops.object.join()
        self.obj = bpy.context.view_layer.objects.active
        self.obj.name = self.obj.data.name = self.name
        self.unwrap()
        mod = self.obj.modifiers.new("Armature", "ARMATURE")
        mod.object = rig.arm
        self.obj.parent = rig.arm
        lo, hi = verts_of(self.obj.data).min(0), verts_of(self.obj.data).max(0)
        say("%s: %d triangles, %d bones, size %s, slots %s" % (self.name, len(self.obj.data.loop_triangles), len(rig.arm.data.bones),
            np.round(hi - lo, 1), [m.name for m in self.obj.data.materials]))
        return self.obj

    def unwrap(self, margin=0.0015):
        """One sheet of UVs for the whole figure, larger on the face. A second flat set carries the weave."""
        me = self.obj.data
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.mesh.quads_convert_to_tris()
        me.uv_layers.new(name="UV") if not me.uv_layers else None
        bpy.ops.uv.smart_project(angle_limit=math.radians(62), island_margin=0.0, area_weight=0.6, scale_to_bounds=False)
        bpy.ops.object.mode_set(mode="OBJECT")
        # Give faces and hands more room before packing.
        n = len(me.polygons)
        tag = np.empty(n, np.int32)
        me.attributes["piece"].data.foreach_get("value", tag)
        big = np.array([p.small for p in self.pieces], F)[tag]
        loops = np.empty(n * 3, np.int32)
        me.polygons.foreach_get("vertices", loops)
        uv = np.empty(n * 6, F)
        me.uv_layers[0].data.foreach_get("uv", uv)
        uv = uv.reshape(-1, 3, 2) * big[:, None, None]
        me.uv_layers[0].data.foreach_set("uv", uv.ravel())
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.uv.select_all(action="SELECT")
        bpy.ops.uv.pack_islands(rotate=False, margin_method="FRACTION", margin=margin, shape_method="CONVEX")
        bpy.ops.object.mode_set(mode="OBJECT")
        me = self.obj.data
        v = verts_of(me)
        s = np.empty(len(v) * 3, F)
        me.attributes["slope"].data.foreach_get("vector", s)
        me.normals_split_custom_set_from_vertices([Vector(q) for q in s.reshape(-1, 3)])
        flat = me.uv_layers.new(name="Weave")
        fn = np.empty(n * 3, F)
        me.polygons.foreach_get("normal", fn)
        axis = np.abs(fn.reshape(-1, 3)).argmax(1)
        pick = np.array([(1, 2), (0, 2), (0, 1)])[axis]
        corners = v[loops.reshape(-1, 3)]
        out = np.stack([np.take_along_axis(corners, pick[:, None, [k]].repeat(3, 1), 2)[:, :, 0] for k in (0, 1)], 2) / 100
        flat.data.foreach_set("uv", out.astype(F).ravel())
        me.uv_layers.active_index = 0
        me.uv_layers[0].active_render = True
        me.calc_loop_triangles()

    def bake(self, size=2048, folder=ART):
        """Paints colour, roughness and a tangent space normal map straight from the clay, texel by texel."""
        me = self.obj.data
        me.calc_tangents(uvmap=me.uv_layers[0].name)
        n = len(me.polygons)
        loops = np.empty(n * 3, np.int32)
        me.polygons.foreach_get("vertices", loops)
        nl = len(me.loops)
        uv, tan, nor, sig = np.empty(nl * 2, F), np.empty(nl * 3, F), np.empty(nl * 3, F), np.empty(nl, F)
        me.uv_layers[0].data.foreach_get("uv", uv)
        me.loops.foreach_get("tangent", tan)
        me.loops.foreach_get("normal", nor)
        me.loops.foreach_get("bitangent_sign", sig)
        uv, tan, nor, sig = uv.reshape(-1, 3, 2), tan.reshape(-1, 3, 3), nor.reshape(-1, 3, 3), sig.reshape(-1, 3)[:, 0]
        tag = np.empty(n, np.int32)
        me.attributes["piece"].data.foreach_get("value", tag)
        pos = verts_of(me)[loops.reshape(-1, 3)]
        tri, bary = raster(uv * size, size)
        ys, xs = np.nonzero(tri >= 0)
        t, w = tri[ys, xs], bary[ys, xs]
        P = np.einsum("ij,ijk->ik", w, pos[t])
        T, N = np.einsum("ij,ijk->ik", w, tan[t]), np.einsum("ij,ijk->ik", w, nor[t])
        N /= np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-6)
        colour, bump = np.zeros((size, size, 4), F), np.zeros((size, size, 3), F)
        bump[..., 2] = 1
        filled = np.zeros((size, size), bool)
        for i, p in enumerate(self.pieces):
            m = tag[t] == i
            if not m.any():
                continue
            c = p.clay
            q = P[m]
            for _ in range(2):                               # slide onto the true surface
                g = c.slope(q, c.h * 0.8)
                q = q - g * np.clip(c.sample(q), -0.6, 0.6)[:, None]
            g = c.slope(q, c.h * 0.8)
            shade = np.ones(len(q), F)
            for d, k in ((1.5, 0.35), (4.0, 0.35), (9.0, 0.35)):
                near = np.full(len(q), 99.0, F)
                for o in self.pieces:
                    near = np.minimum(near, o.clay.sample(q + g * d))
                shade *= 1 - k * np.clip((d - near) / d, 0, 1.2)
            shade = np.clip(shade, 0.25, 1)
            e = c.h * 2.2
            bend = sum(c.sample(q + d) + c.sample(q - d) for d in np.eye(3, dtype=F) * e) / 6 - c.sample(q)
            bend = np.clip(bend / e * 4, -1, 1)              # above 0 on ridges, below 0 in hollows
            rgb = np.clip(p.paint(q, g, bend), 0, 1)
            y, x = ys[m], xs[m]
            colour[y, x, :3] = rgb[:, :3] * shade[:, None]
            colour[y, x, 3] = np.clip(0.5 - 0.22 * bend + 0.10 * noise(q[:, 0], q[:, 1], q[:, 2], 5, 3) + 0.15 * (1 - shade), 0, 1)
            tt, nn = T[m], N[m]
            tt = tt - nn * (tt * nn).sum(1, keepdims=True)
            tt /= np.maximum(np.linalg.norm(tt, axis=1, keepdims=True), 1e-6)
            bb = np.cross(nn, tt) * sig[t[m]][:, None]
            tn = np.stack([(g * tt).sum(1), (g * bb).sum(1), np.maximum((g * nn).sum(1), 0.15)], 1)
            bump[y, x] = tn / np.linalg.norm(tn, axis=1, keepdims=True)
            filled[y, x] = True
        for _ in range(10):                                  # bleed over the seams
            if filled.all():
                break
            for ax, d in ((0, 1), (0, -1), (1, 1), (1, -1)):
                f2 = np.roll(filled, d, ax) & ~filled
                colour[f2], bump[f2] = np.roll(colour, d, ax)[f2], np.roll(bump, d, ax)[f2]
                filled |= f2
        colour = flood(colour, filled).astype(F)
        srgb = np.where(colour[..., :3] < 0.0031308, colour[..., :3] * 12.92, 1.055 * np.maximum(colour[..., :3], 1e-6) ** (1 / 2.4) - 0.055)
        self.sheet_c = write_png(os.path.join(folder, "T_%s_C.png" % self.name[3:]), np.concatenate([srgb, colour[..., 3:]], 2), True)
        flip = bump * np.array([1, -1, 1], F) * 0.5 + 0.5    # Unreal's green points down
        write_png(os.path.join(folder, "T_%s_N.png" % self.name[3:]), np.concatenate([flip, np.ones_like(flip[..., :1])], 2), False)
        self.sheet_n = write_png(None, np.concatenate([bump * 0.5 + 0.5, np.ones_like(flip[..., :1])], 2), False, self.name + "_view")
        for m in me.materials:
            view_material(m, self.sheet_c, self.sheet_n)
        say("%s: %.0f%% of the sheet used" % (self.name, 100.0 * len(t) / size / size))

    def export(self, folder=ART):
        bpy.ops.object.select_all(action="DESELECT")
        self.rig.arm.select_set(True)
        self.obj.select_set(True)
        bpy.context.view_layer.objects.active = self.rig.arm
        write_fbx(os.path.join(folder, self.name + ".fbx"), False)
        path_, known = os.path.join(folder, "slots.json"), {}              # ue_bodies.py makes the materials from this
        if os.path.isfile(path_):
            with open(path_, encoding="utf-8") as handle:
                known = json.load(handle)
        known[self.name] = [m.name.split(".")[0] for m in self.obj.data.materials]
        with open(path_, "w", encoding="utf-8") as handle:
            json.dump(known, handle, indent=1, sort_keys=True)


def write_fbx(path_, anim, kinds=("MESH", "ARMATURE")):
    bpy.ops.export_scene.fbx(filepath=path_, use_selection=True, object_types=set(kinds), apply_unit_scale=True,
                             apply_scale_options="FBX_SCALE_NONE", axis_forward="-Z", axis_up="Y", bake_space_transform=False,
                             mesh_smooth_type="FACE", use_mesh_modifiers=False, add_leaf_bones=False, colors_type="NONE",
                             bake_anim=anim, bake_anim_use_all_actions=False, bake_anim_use_nla_strips=False,
                             bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0.0, bake_anim_step=1.0)


def raster(uv, size):
    """Which triangle covers each texel centre, and where in it. Row 0 is the bottom."""
    tri, bary = np.full((size, size), -1, np.int32), np.zeros((size, size, 3), F)
    lo = np.floor(uv.min(1) - 0.5).astype(int)
    span = np.maximum((np.ceil(uv.max(1) - 0.5).astype(int) - lo + 1).max(1), 1)
    a, b, c = uv[:, 0], uv[:, 1], uv[:, 2]
    den = (b[:, 0] - a[:, 0]) * (c[:, 1] - a[:, 1]) - (c[:, 0] - a[:, 0]) * (b[:, 1] - a[:, 1])
    side = 2
    while side // 2 < span.max():
        ids = np.flatnonzero((span <= side) & (span > side // 2 if side > 2 else True) & (np.abs(den) > 1e-9))
        g = np.arange(side)
        for part in np.array_split(ids, max(1, len(ids) * side * side // 4000000 + 1)):
            if not len(part):
                continue
            x = (lo[part, 0][:, None, None] + g[None, None, :]).repeat(side, 1)
            y = (lo[part, 1][:, None, None] + g[None, :, None]).repeat(side, 2)
            px, py = x + 0.5 - a[part, 0][:, None, None], y + 0.5 - a[part, 1][:, None, None]
            e1, e2, d = (b - a)[part][:, None, None], (c - a)[part][:, None, None], den[part][:, None, None]
            v = (px * e2[..., 1] - py * e2[..., 0]) / d
            w = (py * e1[..., 0] - px * e1[..., 1]) / d
            u = 1 - v - w
            ok = (u > -0.02) & (v > -0.02) & (w > -0.02) & (x >= 0) & (x < size) & (y >= 0) & (y < size)
            k = np.broadcast_to(part[:, None, None], ok.shape)[ok]
            tri[y[ok], x[ok]] = k
            bary[y[ok], x[ok]] = np.stack([u[ok], v[ok], w[ok]], 1)
        side *= 2
    return tri, bary


def flood(sheet, filled):
    """Gives the empty ground of a texture the colours next to it, coarser and coarser. From afar the graphics card reads small
    copies of the sheet, in which black ground would creep into the figure."""
    levels, a, w = [], sheet * filled[..., None], filled.astype(F)
    while a.shape[0] > 1:
        levels.append((a, w))
        a = (a[::2, ::2] + a[1::2, ::2] + a[::2, 1::2] + a[1::2, 1::2])
        w = (w[::2, ::2] + w[1::2, ::2] + w[::2, 1::2] + w[1::2, 1::2])
        a, w = a / np.maximum(w, 1e-6)[..., None], np.minimum(w, 1.0)
        a = a * w[..., None]
    up = a / np.maximum(w, 1e-6)[..., None]
    for a, w in reversed(levels):
        up = np.repeat(np.repeat(up, 2, 0), 2, 1)
        up = a + up * (1 - w[..., None])
    return up


def write_png(path_, data, colour, name=None):
    h, w = data.shape[:2]
    img = bpy.data.images.new(name or os.path.basename(path_)[:-4], w, h, alpha=True)
    img.colorspace_settings.name = "sRGB" if colour else "Non-Color"
    img.alpha_mode = "CHANNEL_PACKED"
    img.pixels.foreach_set(np.clip(data, 0, 1).astype(F).ravel())
    if path_:
        img.filepath_raw, img.file_format = path_, "PNG"
        img.save()
    else:
        img.pack()
    return img


# ---------------------------------------------------------------- Preview materials (Unreal has its own, same numbers)

# name: (tint, rough, metal, glow). The painted colour is multiplied by the tint.
SLOTS = {
    "Skin": ((1.0, 1.0, 1.0), 0.48, 0.0, 0.0),
    "Cloth": ((1.0, 1.0, 1.0), 0.88, 0.0, 0.0),
    "Leather": ((1.0, 1.0, 1.0), 0.55, 0.0, 0.0),
    "Brass": ((1.0, 1.0, 1.0), 0.36, 0.85, 0.0),
    "Steel": ((1.0, 1.0, 1.0), 0.42, 0.9, 0.0),
    "Fur": ((1.0, 1.0, 1.0), 0.95, 0.0, 0.0),
    "Bone": ((1.0, 1.0, 1.0), 0.6, 0.0, 0.0),
    "Amber": ((1.0, 1.0, 1.0), 0.3, 0.0, 3.0),
    "Teal": ((1.0, 1.0, 1.0), 0.3, 0.0, 2.5),
}


def material(name):
    old = bpy.data.materials.get(name)
    if old:
        return old
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    return m


def view_material(m, colour, bump):
    tint, rough, metal, glow = SLOTS[m.name]
    nt = m.node_tree
    bsdf = next(n for n in nt.nodes if n.type == "BSDF_PRINCIPLED")
    c, n, nm = nt.nodes.new("ShaderNodeTexImage"), nt.nodes.new("ShaderNodeTexImage"), nt.nodes.new("ShaderNodeNormalMap")
    c.image, n.image = colour, bump
    nm.uv_map = "UV"
    r = nt.nodes.new("ShaderNodeMath")
    r.operation = "MULTIPLY"
    r.inputs[1].default_value = rough * 2
    nt.links.new(c.outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(c.outputs["Alpha"], r.inputs[0])
    nt.links.new(r.outputs[0], bsdf.inputs["Roughness"])
    nt.links.new(n.outputs["Color"], nm.inputs["Color"])
    nt.links.new(nm.outputs["Normal"], bsdf.inputs["Normal"])
    bsdf.inputs["Metallic"].default_value = metal
    if glow:
        nt.links.new(c.outputs["Color"], bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value = glow


# ---------------------------------------------------------------- Clips

def load_clip(rig, name, folder=WORK):
    """Puts a clip exported from Unreal on the rig's armature. Returns first and last frame."""
    before, acts = set(bpy.data.objects), set(bpy.data.actions)
    bpy.ops.import_scene.fbx(filepath=os.path.join(folder, name + ".fbx"), automatic_bone_orientation=False)
    fresh = [a for a in bpy.data.actions if a not in acts]
    old = [o for o in bpy.data.objects if o not in before]
    src = next(o for o in old if o.type == "ARMATURE")
    act = src.animation_data.action
    lo, hi = act.frame_range
    return src, act, int(lo), int(hi), old


# ---------------------------------------------------------------- Pictures

def studio(size=(900, 900), samples=24):
    s = bpy.context.scene
    s.render.engine = "CYCLES"
    s.cycles.device = "CPU"
    s.cycles.samples = samples
    s.cycles.use_denoising = True
    s.render.threads_mode, s.render.threads = "FIXED", 8
    s.render.resolution_x, s.render.resolution_y = size
    s.render.resolution_percentage = 100
    s.view_settings.view_transform = "AgX"
    w = bpy.data.worlds.new("w")
    s.world = w
    w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (0.16, 0.2, 0.26, 1)
    w.node_tree.nodes["Background"].inputs[1].default_value = 0.8

    def sun(rot, power, col, angle=8):
        d = bpy.data.lights.new("sun", "SUN")
        d.energy, d.color, d.angle = power, col, math.radians(angle)
        o = bpy.data.objects.new("sun", d)
        o.rotation_euler = [math.radians(r) for r in rot]
        s.collection.objects.link(o)
    sun((48, 0, 35), 3.4, (1.0, 0.86, 0.7))
    sun((60, 0, 200), 1.6, (0.55, 0.75, 1.0))
    cam = bpy.data.cameras.new("cam")
    cam.clip_end = 20000
    s.camera = bpy.data.objects.new("cam", cam)
    s.collection.objects.link(s.camera)


def floor(size=2000, colour=(0.05, 0.055, 0.06)):
    bpy.ops.mesh.primitive_plane_add(size=size)
    m = bpy.data.materials.new("floor")
    m.use_nodes = True
    b = next(n for n in m.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    b.inputs["Base Color"].default_value = (*colour, 1)
    b.inputs["Roughness"].default_value = 0.8
    bpy.context.object.data.materials.append(m)


def shoot(path_, target, yaw, pitch, distance, lens=50.0, ortho=None):
    """yaw 0 looks at the figure's face; pitch 52 is the game's camera."""
    s = bpy.context.scene
    y, p = math.radians(yaw), math.radians(pitch)
    d = Vector((math.sin(y) * math.cos(p), -math.cos(y) * math.cos(p), math.sin(p)))
    cam = s.camera
    cam.location = Vector(target) + d * distance
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    cam.data.type = "ORTHO" if ortho else "PERSP"
    if ortho:
        cam.data.ortho_scale = ortho
    cam.data.lens = lens
    s.render.filepath = path_
    bpy.ops.render.render(write_still=True)


# ---------------------------------------------------------------- Anatomy

def two(fn):
    """Runs fn for the left side (+X) and the right."""
    fn("l", 1.0)
    fn("r", -1.0)


def torso(J, girth=1.0, broad=1.0, fem=0.0, belly=0.0, h=0.7, deep=False):
    """Trunk, limbs without hands, and neck. Base for clothes, which are this shape grown and folded."""
    c = Clay((-62, -42, -4), (62, 36, 166), h)
    g = girth
    c.add(egg((0, -1.5, 131), (15.2 * g * broad, 10.6 * g, 19)))
    c.add(egg((0, -1.2, 97), ((15.2 + fem * 1.8) * g, 10.6 * g, 11.5)), 5)
    c.add(cone((0, -1.5, 101), (0, -2.0, 122), (13.0 - fem * 1.8) * g, (14.0 - fem * 0.8) * g, ((0, 1, 0), 0.74)), 7)
    if belly:
        c.add(egg((0, -6.5, 110), (13.5 * g, 8 + belly, 12)), 7)
    c.add(cone((0, 1.6, 150), J["head"] + np.array([0, 1.2, 1]), 6.0 * g - fem, 5.6 * g - fem * 1.2), 3)

    def side(s, k):
        x = lambda p: np.array([p[0] * k, p[1], p[2]], F)
        sh, el, wr = J["upperarm_" + s], J["lowerarm_" + s], J["hand_" + s]
        c.add(cone(x((2, 3.0, 153)), sh + x((-1, 0.5, 2.0)), 4.4 * g, 5.0 * g), 5)                          # neck to shoulder
        if fem > 0.4:
            c.add(egg(x((7.0, -10.2, 131.5)), (6.0, 5.4, 5.8)), 3)
        else:
            c.add(egg(x((7.6 * broad, -8.6 * g, 135)), (7.6 * g, 4.2, 6.2 * g), (12, 0, -14 * k)), 4)       # chest
        c.add(egg(x((9 * broad, 6.5, 133)), (7.5 * g, 4.0, 10), (0, 0, 12 * k)), 4)                         # shoulder blade
        c.add(egg(sh + x((0.8, 0, -1.6)), (6.6 * g, 6.6 * g, 7.8 * g)), 4)                                  # deltoid
        c.add(cone(sh, el, 5.2 * g, 4.2 * g), 3)
        m = mix(sh, el, 0.48)
        c.add(egg(m + x((-0.8, -1.8, 0.3)), (3.7 * g, 3.7 * g, 7.2), (0, 35 * k, 0)), 3)                    # biceps
        c.add(cone(el, mix(el, wr, 0.42), 4.2 * g, 4.4 * g), 2)
        c.add(cone(mix(el, wr, 0.42), wr, 4.3 * g, 2.9 * g), 2)
        th, kn, an, to = J["thigh_" + s], J["calf_" + s], J["foot_" + s], J["ball_" + s]
        c.add(egg(x((8.0, 6.6, 92)), (8.2 * g, 6.8 * g, 8.8)), 5)                                           # seat
        c.add(cone(th + x((-0.4, 0.4, 0)), kn + x((0, 0.6, 3)), 9.0 * g, 5.9 * g), 5)
        c.add(egg(mix(th, kn, 0.45) + x((0, -2.2, 0)), (6.4 * g, 5.6 * g, 14)), 4)
        c.add(egg(kn + x((0, -1.0, 0.5)), (5.0 * g, 5.2 * g, 5.6)), 3)
        c.add(cone(kn, an + x((0, 0, 3)), 5.0 * g, 3.4 * g), 3)
        c.add(egg(mix(kn, an, 0.3) + x((0.2, 2.0, 0)), (4.8 * g, 4.6 * g, 10)), 4)                          # calf
    two(side)
    return c


def foot(J, s, size=1.0, h=0.5):
    """A boot shape round one foot, sole on the floor."""
    a, b = J["foot_" + s], J["ball_" + s]
    k = 1 if s == "l" else -1
    c = Clay((min(a[0], b[0]) - 11, -30, -2), (max(a[0], b[0]) + 11, 13, 46), h)
    q = size
    d = (b - a) * np.array([1, 1, 0], F)
    d = d / np.linalg.norm(d)
    toe = b + d * 5.0 * q
    c.add(cone((a[0], a[1], 8), (b[0], b[1], 4.4), 5.2 * q, 4.4 * q, ((0, 0, 1), 0.95)))
    c.add(egg((toe[0] - k * 0.5, toe[1] + 1.0, 3.2), (5.0 * q, 6.2 * q, 3.6)), 4)
    c.add(egg((a[0], a[1] + 3.4, 4.0), (4.4 * q, 4.8 * q, 4.6)), 3)
    c.add(cone((a[0], a[1], 8), (a[0], a[1] + 0.3, 22), 4.9 * q, 5.4 * q), 3)
    c.both(lambda x, y, z: 0.2 - z)
    return c


def hand(J, s, thick=1.0, h=0.28):
    """A hand with fingers along the finger bones. thick 1.25 makes a glove."""
    names = ["index", "middle", "ring", "pinky"]
    pts = [J[n + "_0%d_%s" % (i, s)] for n in names for i in (1, 2, 3)] + [J["hand_" + s]]
    lo, hi = np.min(pts, 0) - 7, np.max(pts, 0) + 7
    c = Clay(lo, hi, h)
    w = J["hand_" + s]
    c.add(cone(w + (w - J["middle_01_" + s]) * 0.7, w, 2.75 * thick, 2.6 * thick))
    for n, r in zip(names, (1.0, 1.02, 0.96, 0.84)):
        m, a, b, d = (J["%s_%s_%s" % (n, i, s)] for i in ("metacarpal", "01", "02", "03"))
        tip = d + (d - b) / max(np.linalg.norm(d - b), 0.1) * 2.1
        r *= thick
        c.add(cone(m, a, 1.7 * thick, 1.3 * thick), 1.6)
        c.add(cone(a, b, r * 1.02, r * 0.95), 0.5)
        c.add(cone(b, d, r * 0.95, r * 0.86), 0.25)
        c.add(cone(d, tip, r * 0.86, r * 0.7), 0.2)
        c.add(egg(a, (r * 1.16,) * 3), 0.4)
    a, b, d = (J["thumb_0%d_%s" % (i, s)] for i in (1, 2, 3))
    tip = d + (d - b) / np.linalg.norm(d - b) * 2.4
    c.add(cone(mix(w, a, 0.5), a, 1.9 * thick, 1.75 * thick), 1.2)
    c.add(cone(a, b, 1.6 * thick, 1.15 * thick), 0.6)
    c.add(cone(b, d, 1.1 * thick, 1.0 * thick), 0.25)
    c.add(cone(d, tip, 1.0 * thick, 0.75 * thick), 0.2)
    return c


class Face:
    """A head in its own fine clay. The parts are kept so that the paint knows where the eyes and lips are.

    fem 0..1, age 0..1; the rest make one face unlike the next: jaw (cm wider), nose and lips and ears (times), hook (cm that the
    bridge stands out), brow (cm heavier), gaunt (-1 round cheeks .. 1 hollow ones), bags 0..1, smile (cm the corners go up),
    open_ (how far the eyes are open)."""

    def __init__(self, J, fem=0.0, age=0.0, wide=1.0, h=0.26, gaze=0.0, jaw=0.0, nose=1.0, hook=0.0, brow=0.0, gaunt=0.0, lips=1.0, ears=1.0, bags=0.0, smile=0.0, open_=1.0):
        self.fem, self.age, self.bags, self.smile = fem, age, bags, smile
        self.o = o = np.array([0, 0, J["head"][2] - 162.6], F)
        c = self.clay = Clay((-13, -17, 150), (13, 14, 186), h)
        self.w = w = wide * (1 - fem * 0.05)
        self.open = 0.64 * open_ + fem * 0.08 - age * 0.09
        p = lambda x, y, z: (x * w, y, z)
        c.add(egg((0, 1.0, 172.6), (7.5 * w, 9.2, 8.4)))
        c.add(egg((0, -3.6, 167.2), ((6.2 - fem * 0.35 + jaw * 0.3) * w, 6.0, 8.0 - fem * 0.3)), 3)
        c.add(cone((0, 1.6, 152), (0, 0.6, 165), 5.7 - fem * 1.1 - age * 0.4, 5.4 - fem * 1.0 - age * 0.4), 2.5)
        wide_jaw = 5.3 - fem * 1.35 + jaw

        def side(s, k):
            c.add(cone(p(wide_jaw * k, -0.6, 163.8 + fem * 0.3), p((1.4 - fem * 0.4 + jaw * 0.4) * k, -8.3 + fem * 0.2, 159.8 + fem * 0.3), 2.0 - fem * 0.45, 1.6 - fem * 0.25 + jaw * 0.2), 3.0)
            c.add(egg(p(4.5 * k, -6.3, 166.9), (2.2, 2.2, 1.7)), 3.4)                              # cheekbone
            c.add(egg(p(3.4 * k, -7.3, 164.8), (1.8 - fem * 0.2, 1.6, 2.0)), 3.0)      # flesh beside the mouth
            c.cut(egg(p((5.9 + fem * 0.8) * k, -8.0 - fem * 0.6, 163.0), (1.5, 1.3 + max(gaunt, 0) * 1.1, 2.5)), 3.4)
            if gaunt < 0:
                c.add(egg(p(3.9 * k, -6.2, 164.6), (2.0 - gaunt * 0.5, 2.0 - gaunt * 0.4, 2.1)), 3.4)
            c.add(cone(p(1.3 * k, -9.0 - brow * 0.4, 171.6), p(4.9 * k, -7.0 - brow * 0.3, 171.8), 0.85 - fem * 0.5 + brow * 0.4, 0.35 - fem * 0.2 + brow * 0.2), 2.6)   # brow
            c.cut(egg(p(3.2 * k, -11.0, 169.4), (2.1, 2.1, 1.35 + fem * 0.15)), 2.0)               # socket
            c.add(egg(p(3.15 * k, -7.55, 169.2), (1.45,) * 3), 0.05)
            self._lids(c, k)
            if bags:
                c.add(cone(p(2.2 * k, -8.9, 167.75), p(4.4 * k, -8.2, 167.75), 0.36 * bags + 0.1, 0.25 * bags + 0.1), 0.8)
            wing = (0.86 - fem * 0.18) * nose
            c.add(egg(p(1.22 * k * nose, -10.4 + fem * 0.2, 165.55 + fem * 0.15), (wing, 1.15, wing * 0.86)), 1.1)
            c.cut(egg(p(0.66 * k * nose, -11.2 + fem * 0.4, 164.85 + fem * 0.15), (0.36, 0.55, 0.34)), 0.4)
            if age > 0.3 or smile:                                                                # fold from the nose to the mouth
                c.cut(path([p(2.0 * k, -10.3, 165.2), p(2.9 * k, -9.75, 164.0), p(3.2 * k, -9.3, 162.6 + smile)], [0.02, 0.03 + 0.05 * age, 0.01]), 0.8)
            e = ears
            c.add(egg((7.5 * w * k, 1.1, 168.6), (1.0, 2.1 * e, 3.2 * e), (12, 0, 14 * k)), 1.4)  # ear
            c.cut(egg((8.6 * w * k, 0.4, 169.0), (0.75, 1.25 * e, 2.1 * e), (12, 0, 14 * k)), 0.45)
            c.add(egg((8.25 * w * k, 0.5, 167.6), (0.35, 0.7, 0.9)), 0.4)
            c.add(cone(p(6.2 * k, 1.8, 164), (1.8 * k, -1.5, 153), 1.3 - fem * 0.3 + age * 0.15, 1.1 - fem * 0.2 + age * 0.15), 2.0)                  # neck cord
        c.add(egg((0, -8.8 + fem * 0.2, 160.0 + fem * 0.2), (2.2 - fem * 0.7 + jaw * 0.5, 1.8 - fem * 0.1, 1.5 - fem * 0.1)), 2.4)                 # chin
        c.add(egg((0, -8.3, 162.8), (3.6, 2.3, 2.8)), 2.0)
        two(side)
        tip = 1.0 * nose
        c.add(cone((0, -9.0, 171.2), (0, -10.5 - hook, 168.6), 0.75 - fem * 0.12, 0.78 * nose - fem * 0.14), 1.6)   # nose
        c.add(cone((0, -10.5 - hook, 168.6), (0, -11.9 + fem * 0.6 - (nose - 1) * 1.4, 166.2 + fem * 0.3 - (nose - 1) * 1.2), 0.78 * nose - fem * 0.14, 0.88 * tip - fem * 0.22), 1.3)
        c.add(egg((0, -12.0 + fem * 0.6 - (nose - 1) * 1.6, 166.0 + fem * 0.3 - (nose - 1) * 1.2), (1.02 * tip - fem * 0.24, 1.05 * tip - fem * 0.14, 0.9 * tip - fem * 0.18)), 0.9)
        # Lips: two soft rolls that meet in a line which turns up or down at the corners
        q = lips * (1 + fem * 0.22)
        for k in (1, -1):
            c.add(egg(p(0.85 * k, -10.35, 163.25), (1.55, 0.95 + 0.15 * q, 0.50 * q), (0, 14 * k, -16 * k)), 0.8)
        c.add(egg((0, -10.3, 162.02), (1.75 * w, 1.0 + 0.15 * q, 0.58 * q)), 0.8)
        c.cut(path([p(-2.3, -10.15, 162.6 + smile), p(-1.1, -11.25, 162.64), p(0, -11.72, 162.58), p(1.1, -11.25, 162.64), p(2.3, -10.15, 162.6 + smile)], [0.03, 0.08, 0.10, 0.08, 0.03]), 0.45)
        c.cut(cone((0, -11.8, 164.6), (0, -11.6, 163.9), 0.28), 0.6)
        if age:
            c.push(lambda x, y, z: age * 0.10 * np.sin(z * 3.6 + 1.4 * noise(x, y, z, 5)) * step01(172.6, 174.0, z) * step01(178.5, 176.5, z) * step01(-5, -8, y))
        if o[2]:
            c.lo = c.lo + o

    def _slit(self, ax, z):
        """Above 0 between the lids, 1 in the middle. The outer corner lies a little higher on a young face."""
        u = (ax / self.w - 3.2) / 1.72
        mid = 169.12 + u * (0.16 + self.fem * 0.16 - self.age * 0.34)
        top, low = self.open, self.open * 0.74
        d = np.where(z > mid, (z - mid) / top, (mid - z) / low)
        return (1 - u * u) - d

    def _lids(self, c, k):
        """The lids are a skin over the ball of the eye, slit open."""
        at = (3.15 * self.w * k, -7.55, 169.2)
        fn, lo, hi = egg(at, (1.74, 1.66, 1.72))
        c.add((lambda x, y, z: np.maximum(fn(x, y, z), np.where(y < at[1] + 0.4, self._slit(np.abs(x), z) * 0.62, -9)), lo, hi), 0.35)

    def paint(self, skin=(0.55, 0.33, 0.23), hair=(0.06, 0.05, 0.045), iris=(0.10, 0.22, 0.26), stubble=0.0, brow=1.0, freckles=0.0, grime=0.0, kohl=0.0, lip=None):
        skin, hair, iris = (np.array(v, F) for v in (skin, hair, iris))
        w = self.w

        def fn(v, n, bend):
            x, y, z = v[:, 0], v[:, 1], v[:, 2] - self.o[2]
            ax = np.abs(x) / w
            c = np.tile(skin, (len(v), 1))
            c *= (1 + 0.07 * fbm(x, y, z, 2.2, 3) + 0.08 * noise(x, y, z, 7, 5))[:, None]
            warm = 0.55 * np.exp(-((ax - 4.4) ** 2 / 7 + (z - 165.8) ** 2 / 7)) * step01(-3, -7, y)
            warm = warm + 0.6 * np.exp(-(ax ** 2 / 2.2 + (z - 166) ** 2 / 2.5)) * step01(-10, -11.4, y)
            warm = warm + 0.7 * step01(6.9, 7.8, ax) * np.exp(-(z - 168.6) ** 2 / 8)
            c = c * (1 + warm[:, None] * np.array([0.13, -0.09, -0.11], F))
            c = c * (1 + 0.10 * np.clip(bend, -1, 0.5))[:, None]
            hollow = np.exp(-((ax - 3.2) ** 2 / 4.5 + (z - 169.6) ** 2 / 2.6)) * step01(-6, -8, y)
            c = c * (1 - (0.24 + 0.25 * kohl) * hollow[:, None])
            under = np.exp(-((ax - 3.0) ** 2 / 2.4 + (z - 167.7) ** 2 / 0.45)) * step01(-6, -8, y) * (0.12 + 0.35 * self.bags + 0.15 * self.age)
            c = c * (1 - under[:, None] * np.array([0.8, 1.0, 0.9], F))
            if freckles:
                f = step01(0.42, 0.62, noise(x, y, z, 0.62, 21)) * np.exp(-((ax - 2.6) ** 2 / 7 + (z - 166.8) ** 2 / 4)) * step01(-6, -8, y)
                c = mix(c, skin * np.array([0.62, 0.45, 0.36], F), (f * freckles)[:, None])
            line = 162.6 + self.smile * np.clip(ax / 2.35, 0, 1) ** 2
            up, down = (z - line) / (0.95 + 0.12 * self.fem - 0.25 * np.clip(ax - 0.2, 0, 1) * 0.6), (line - z) / (1.05 + 0.15 * self.fem)
            mouth = step01(1.0, 0.82, np.maximum(up, down)) * step01(2.35, 1.95, ax + 0.35 * np.maximum(up, down)) * step01(-8.8, -9.3, y)
            tone = np.array(lip, F) if lip is not None else skin * np.array([0.86, 0.56, 0.55], F)
            c = mix(c, tone, (mouth * 0.7)[:, None])
            c = c * (1 - 0.55 * np.exp(-((z - line) / 0.13) ** 2) * step01(2.5, 2.2, ax) * step01(-9.0, -9.5, y))[:, None]
            if stubble:
                s = step01(166.2, 163.2, z + 0.10 * (ax - 3) ** 2 * (ax < 3)) * step01(2, -1, y) * step01(157, 159, z) * (1 - mouth) + np.exp(-(ax ** 2 / 5 + (z - 164.3) ** 2 / 0.8)) * step01(-9, -10, y) * (1 - mouth)
                c = mix(c, hair * 1.3, (np.clip(s, 0, 1) * stubble * (0.72 + 0.28 * noise(x, y, z, 0.7)))[:, None])
            if grime:
                g = np.clip(fbm(x, y, z, 7, 31) + 0.15 - 0.4 * np.clip(bend, 0, 1), 0, 1) * grime
                c = mix(c, np.array((0.035, 0.028, 0.022), F), np.clip(g, 0, 0.8)[:, None])
            arch = 171.55 + 0.10 * self.fem - 0.055 * (ax - 3.9 - 0.4 * self.fem) ** 2
            thick = (0.40 - 0.10 * self.fem) * (1.15 - 0.10 * np.clip(ax - 1.4, 0, 6))
            b = np.exp(-((z - arch) / np.maximum(thick, 0.1)) ** 2) * step01(1.1, 1.7, ax) * step01(6.1, 4.9, ax) * step01(-5.6, -7.2, y)
            b = b * (0.82 + 0.3 * np.sin((x * 1.6 + z * 2.2 * np.sign(x)) * 5.2))
            c = mix(c, hair, np.clip(b * brow, 0, 0.95)[:, None])
            d = np.sqrt((ax * w - 3.15 * w) ** 2 + (y + 7.55) ** 2 + (z - 169.2) ** 2)
            slit = self._slit(np.abs(x), z)
            front = (y < -7.4) * step01(-5, -6, y)
            lash = np.exp(-((slit - 0.02) / 0.15) ** 2) * front * (z > 169.1) * step01(2.4, 2.1, d)
            c = mix(c, np.array((0.018, 0.013, 0.012), F), np.clip(lash * (0.75 + 0.25 * self.fem + 0.3 * kohl), 0, 1)[:, None])
            eye = step01(0.02, 0.12, slit) * front * step01(1.72, 1.62, d)
            r = np.sqrt((ax * w - 3.1 * w) ** 2 + (z - 169.26) ** 2) * 0.93
            white = np.array([0.58, 0.55, 0.50], F)[None] * (1 - 0.35 * step01(0.6, 0.05, slit))[:, None]
            ring = iris[None] * (0.65 + 0.75 * step01(0.75, 0.35, r) + 0.25 * np.sin(np.arctan2(z - 169.26, ax * w - 3.1 * w) * 14))[:, None]
            e = mix(white, ring, step01(0.80, 0.70, r)[:, None])
            e = mix(e, np.array([0.008, 0.008, 0.008], F)[None], np.maximum(step01(0.37, 0.29, r), 0.7 * np.exp(-((r - 0.76) / 0.07) ** 2))[:, None])
            glint = step01(0.20, 0.12, np.sqrt((x - np.sign(x) * 3.1 * w + 0.28) ** 2 + (z - 169.55) ** 2))
            e = mix(e, np.array([0.9, 0.9, 0.9], F)[None], (0.8 * glint)[:, None])
            return mix(c, e, eye[:, None])
        return fn


# ---------------------------------------------------------------- Clothes

def flare(profile, folds=(9, 1.0, 6), seed=1.0, centre=None, oval=0.78, start=None):
    """Skirt as a solid: (z, radius) pairs from the hem up. folds = (count, depth, ripple size); deeper towards the hem."""
    zs, rs = np.array([p[0] for p in profile], F), np.array([p[1] for p in profile], F)
    top, low = zs[-1], zs[0]
    cy = centre or (lambda z: np.interp(z, (low, top), (1.0, -1.5)).astype(F))
    n, deep, rip = folds

    def fn(x, y, z):
        yy = (y - cy(z)) / np.interp(z, (low, top), (0.94, oval)).astype(F)
        th = np.arctan2(x, -yy)
        q = np.sqrt(x * x + yy * yy)
        t = np.clip((top - z) / (top - low), 0, 1)
        phase = 1.6 * np.sin(th * 2 + seed) + 0.9 * np.sin(th * 3 - seed * 2) + t * 0.8 * np.sin(th + seed)
        wave = np.sin(th * n + phase * 1.4)
        wave = np.sign(wave) * np.abs(wave) ** 0.8
        small = np.sin(th * (n * 2 + 1) + phase * 3 + z * 0.02)
        r = np.interp(z, zs, rs).astype(F) + deep * t ** 0.8 * (2.0 * wave + 0.55 * small) \
            + 0.5 * noise(np.sin(th) * 20, np.cos(th) * 20, z * 0.4, rip, seed)
        return np.maximum((q - r) * 0.82, np.maximum(low - z, z - top))
    e = float(rs.max()) + deep * 4 + 2
    return fn, np.array([-e, -e, low], F), np.array([e, e, top], F)


def ring_chains(rig, name, count, rows, first=0, only=None):
    """Bones for a skirt: rows are (z, radius, centre y, y squash) from the waist down."""
    for i in range(count):
        if only is not None and i not in only:
            continue
        a = math.tau * i / count
        pts = [(math.sin(a) * r, cy - math.cos(a) * r * q, z) for z, r, cy, q in rows]
        rig.chain("%s_%d" % (name, i), "pelvis", pts)


def skirt_weights(rig, name, count, rows, top_only=("pelvis", "spine", "thigh"), hold=6.0, only=None):
    """Weights for a skirt hung on ring_chains: shared between the two nearest chains and along each chain."""
    zs = [r[0] for r in rows]

    def fn(v, _):
        th = np.arctan2(v[:, 0], -(v[:, 1] - np.interp(v[:, 2], zs[::-1], [r[2] for r in rows][::-1]))) / math.tau * count
        out = {}
        n = len(zs) - 1
        along = np.zeros((len(v), n), F)
        for j in range(n):                                   # share of each bone of a chain by height, with soft joints
            up = 1.0 if j == 0 else step01(zs[j] + hold, zs[j] - hold, v[:, 2])
            down = 0.0 if j == n - 1 else step01(zs[j + 1] + hold, zs[j + 1] - hold, v[:, 2])
            along[:, j] = np.clip(up - down, 0, 1)
        for i in range(count):
            if only is not None and i not in only:
                continue
            d = np.abs((th - i + count / 2) % count - count / 2)
            near = np.clip(1 - d, 0, 1)
            near = near * near * (3 - 2 * near)
            for j in range(n):
                w = near * along[:, j]
                if w.any():
                    out["%s_%d_%d" % (name, i, j + 1)] = w.astype(F)
        if only is not None:
            total = sum(out.values()) if out else 0
            out = {k: w / np.maximum(total, 1e-4) for k, w in out.items()}
        body = rig.skin(v, only=top_only)
        t = step01(zs[0] + 1, zs[0] - 13, v[:, 2])
        return blend_weights(body, out, t)
    return fn


def seams(x, scale, width):
    """1 on thin lines spaced by scale."""
    q = np.abs((x / scale + 0.5) % 1 - 0.5) * scale
    return np.exp(-(q / width) ** 2)


def dye(base, edge=1.35, hollow=0.55, spots=0.12, scale=14.0, seed=1.0, dirt=None, extra=None):
    """Paint for cloth and metal: worn ridges, dark hollows, uneven dye, dirt that climbs from the hem."""
    base = np.array(base, F)

    def fn(v, n, bend):
        x, y, z = v[:, 0], v[:, 1], v[:, 2]
        k = 1 + spots * fbm(x, y, z, scale, seed)
        k = k * np.where(bend > 0, 1 + (edge - 1) * bend, 1 + (1 - hollow) * bend)
        c = base[None] * k[:, None]
        if dirt:
            high, colour, amount = dirt
            t = step01(high, high * 0.15, z + 5 * noise(x, y, z, 9, 4)) * amount
            c = mix(c, np.array(colour, F)[None], t[:, None])
        if extra:
            c = extra(c, x, y, z, n, bend)
        return c
    return fn


def patina(base=(0.50, 0.315, 0.115), green=(0.075, 0.23, 0.19), amount=0.8, seed=2.0, old=0.0):
    """Paint for brass: bright worn edges, verdigris in the hollows. old spreads it over the open faces too."""
    base, green = np.array(base, F), np.array(green, F)

    def fn(v, n, bend):
        x, y, z = v[:, 0], v[:, 1], v[:, 2]
        k = 1 + 0.16 * fbm(x, y, z, 6, seed) + 0.45 * np.clip(bend, 0, 1)
        g = np.clip(-bend * 1.6 + 0.62 * fbm(x, y, z, 11, seed + 3) - 0.10 + old, 0, 1) * amount
        k = k * (1 - 0.30 * step01(0.0, 0.5, noise(x, y, z, 16, seed + 7)))
        c = base[None] * k[:, None]
        return mix(c, green[None] * (1 + 0.3 * noise(x, y, z, 2.5, 9))[:, None], np.clip(g, 0, 0.9)[:, None])
    return fn


# ---------------------------------------------------------------- Our own moves
# Poses are worked out in the armature's space with matrices, then written as keys. Places are given as (right, forward, up)
# from the point between the feet, because that is how a move is imagined.

SPINE = ["spine_01", "spine_02", "spine_03", "spine_04", "spine_05"]
FINGERS = ["index", "middle", "ring", "pinky"]


def rfu(p):
    return Vector((-p[0], -p[1], p[2]))


def frame3(x, y):
    """Rotation whose first axis is x and whose second lies towards y."""
    x = x.normalized()
    y = (y - x * y.dot(x)).normalized()
    z = x.cross(y)
    return Matrix((x, y, z)).transposed()


def upright(ahead, up):
    """Rotation whose third axis is up and whose first lies towards ahead: how a held thing sits in the fist."""
    z = up.normalized()
    x = (ahead - z * ahead.dot(z)).normalized()
    return Matrix((x, z.cross(x), z)).transposed()


class Poser:
    def __init__(self, rig):
        self.rig, bones = rig, rig.arm.data.bones
        self.order = [b.name for b in bones]
        self.parent = {b.name: (b.parent.name if b.parent else None) for b in bones}
        self.rest = {b.name: b.matrix_local.copy() for b in bones}
        self.rest_local = {n: (self.rest[self.parent[n]].inverted() @ self.rest[n]) if self.parent[n] else self.rest[n] for n in self.order}
        at = {n: self.rest[n].translation for n in self.order}
        self.palm = {}
        for s in "lr":
            w = at["hand_" + s]
            f = (at["middle_01_" + s] - w).normalized()                      # towards the fingers
            a = at["index_01_" + s] - at["pinky_01_" + s]
            a = (a - f * a.dot(f)).normalized()                              # towards the thumb
            n = f.cross(a)
            bend = at["middle_03_" + s] - at["middle_01_" + s]
            if n.dot(bend) < 0:
                n = -n                                                       # out of the palm
            inv = self.rest["hand_" + s].to_3x3().inverted()
            self.palm[s] = (inv @ f, inv @ a, inv @ n, 8.2, 2.6)
        self.idle = self.read("MM_Idle", 90)

    def read(self, clip, most=9999):
        """Local matrices of a motion capture clip, frame by frame. The movement of the root is left out."""
        src, act, lo, hi, junk = load_clip(self.rig, clip)
        out = []
        for f in range(lo, min(hi, lo + most) + 1):
            bpy.context.scene.frame_set(f)
            out.append({b.name: ((b.parent.matrix.inverted() @ b.matrix) if b.parent else b.matrix.copy()) for b in src.pose.bones
                        if b.name in self.parent})
        for o in junk:
            bpy.data.objects.remove(o)
        bpy.data.actions.remove(act)
        return out


class Pose:
    def __init__(self, poser, base):
        self.p = poser
        self.local = {n: base.get(n, poser.rest_local[n]).copy() for n in poser.order}

    def world(self, n):
        m = self.local[n]
        q = self.p.parent[n]
        while q:
            m = self.local[q] @ m
            q = self.p.parent[q]
        return m

    def place(self, n, m):
        q = self.p.parent[n]
        self.local[n] = (self.world(q).inverted() @ m) if q else m

    def turn(self, n, rot):
        """Turns a bone in the armature's space about its own joint."""
        m = self.world(n)
        self.place(n, Matrix.Translation(m.translation) @ rot.to_4x4() @ m.to_3x3().to_4x4())

    def limb(self, a, b, c, goal, pole):
        """Two bone reach: moves c to goal, with the middle joint pushed towards pole. The roll follows the bend."""
        R = self.p.rest
        A0, B0, C0 = R[a].translation, R[b].translation, R[c].translation
        la, lb = (B0 - A0).length, (C0 - B0).length
        A = self.world(a).translation
        d = goal - A
        dist = min(max(d.length, abs(la - lb) + 0.5), (la + lb) * 0.9985)
        d = d.normalized()
        cos = (la * la + dist * dist - lb * lb) / (2 * la * dist)
        side = pole - d * pole.dot(d)
        side = side.normalized() if side.length > 1e-4 else d.orthogonal().normalized()
        B = A + d * (la * cos) + side * (la * math.sqrt(max(0.0, 1 - cos * cos)))
        C = A + d * dist
        # The rest pose tells how bones lie relative to the bend. Knees bend forwards, whatever the tiny rest angle says.
        rest_side = (B0 - (A0 + C0) * 0.5)
        if a.startswith("thigh"):
            rest_side = Vector((0, -1, 0))
        for n, p0, q0, p1, q1 in ((a, A0, B0, A, B), (b, B0, C0, B, C)):
            turn = frame3(q1 - p1, side) @ frame3(q0 - p0, rest_side).inverted()
            self.place(n, Matrix.Translation(p1) @ (turn @ R[n].to_3x3()).to_4x4())
        return B, C

    def twist(self, s):
        """Spreads the roll of the hand along the forearm."""
        R = self.p.rest
        fore, hand = self.world("lowerarm_" + s).to_3x3(), self.world("hand_" + s).to_3x3()
        rel = (R["lowerarm_" + s].to_3x3().inverted() @ R["hand_" + s].to_3x3()).inverted() @ (fore.inverted() @ hand)
        axis = (R["hand_" + s].to_3x3().inverted() @ (R["hand_" + s].translation - R["lowerarm_" + s].translation)).normalized()
        q = rel.to_quaternion()
        ang = 2 * math.atan2(Vector((q.x, q.y, q.z)).dot(axis), q.w)
        ang = (ang + math.pi) % math.tau - math.pi
        fore_axis = (self.world("hand_" + s).translation - self.world("lowerarm_" + s).translation).normalized()
        for n, k in (("lowerarm_twist_01_", 0.68), ("lowerarm_twist_02_", 0.34)):
            n += s
            self.local[n] = self.p.rest_local[n].copy()
            self.turn(n, Matrix.Rotation(ang * k, 3, fore_axis))

    def hold(self, s, grip, axis, pole, toward=None, open_=False):
        """Puts a hand round a rod: grip is the place on the rod, axis its thumb side. The wrist stays as straight as it can,
        unless toward gives the way the fingers' roots should point."""
        f0, a0, n0, reach, deep = self.p.palm[s]
        axis = axis.normalized()
        el = self.world("lowerarm_" + s).translation
        f = toward
        for _ in range(4):
            d = f if toward is not None else grip - el
            g = d - axis * d.dot(axis)
            if g.length < 1e-3:
                g = Vector((0, -1, 0)) - axis * -axis.y
            g = g.normalized()
            rot = frame3(axis, g) @ frame3(a0, f0).inverted()
            wrist = grip - rot @ (f0 * reach + n0 * deep)
            el, _c = self.limb("upperarm_" + s, "lowerarm_" + s, "hand_" + s, wrist, pole)
        at = self.world("hand_" + s).translation
        self.place("hand_" + s, Matrix.Translation(at) @ rot.to_4x4())
        self.twist(s)
        if not open_:
            self.curl(s, 1.0)
        return at + rot @ (f0 * reach + n0 * deep), rot

    def curl(self, s, k):
        """Closes the fingers. k 1 is a fist round a haft, 0 the relaxed hand."""
        f0, a0, n0, _r, _d = self.p.palm[s]
        rot = self.world("hand_" + s).to_3x3()
        a, f, n = rot @ a0, rot @ f0, rot @ n0
        way = 1.0 if (Matrix.Rotation(0.2, 3, a) @ f).dot(n) > 0 else -1.0
        for name in FINGERS:
            for i, deg in ((1, 48), (2, 62), (3, 38)):
                b = "%s_0%d_%s" % (name, i, s)
                self.local[b] = self.p.rest_local[b].copy()
                self.turn(b, Matrix.Rotation(math.radians(deg * k * way), 3, a))
        for i, deg in ((1, 16), (2, 24), (3, 30)):
            b = "thumb_0%d_%s" % (i, s)
            self.local[b] = self.p.rest_local[b].copy()
            self.turn(b, Matrix.Rotation(math.radians(deg * k), 3, (n.cross(a) * way * -1).normalized()))


def ease(times, values, t):
    """Smooth curve through keys that never overshoots, so blows start and stop where they are told to."""
    times, values = np.array(times, float), np.array(values, float)
    if len(times) == 1 or t <= times[0]:
        return values[0]
    if t >= times[-1]:
        return values[-1]
    i = int(np.searchsorted(times, t, "right") - 1)
    h = np.diff(times)
    d = np.diff(values, axis=0) / h[:, None]
    m = np.zeros_like(values)
    for j in range(1, len(times) - 1):
        same = d[j - 1] * d[j] > 0
        w1, w2 = 2 * h[j] + h[j - 1], h[j] + 2 * h[j - 1]
        with np.errstate(divide="ignore", invalid="ignore"):
            m[j] = np.where(same, (w1 + w2) / (w1 / d[j - 1] + w2 / d[j]), 0)
    u = (t - times[i]) / h[i]
    return ((1 + 2 * u) * (1 - u) ** 2 * values[i] + u * (1 - u) ** 2 * h[i] * m[i]
            + u * u * (3 - 2 * u) * values[i + 1] + u * u * (u - 1) * h[i] * m[i + 1])


class Move:
    """Keys of one act. Channels that a key leaves out keep the value of the key before; the first key is the stance.

    pel   (right, forward, up) shift of the hips      hip   (yaw left, pitch forward, roll right) of the hips, degrees
    spine (yaw left, pitch forward, lean right)       look  (yaw left, pitch down) of the head, in the world
    grip  place of the right hand's grip              axis  way the held thing points, thumb side
    left  place of the left hand                      laxis thumb side of the left hand
    lfoot, rfoot  (right, forward, up, yaw left) shift from the stance
    point 1 keeps the right hand's knuckles straight ahead, for things that shoot, lpoint the left's; tumble turns the whole body over
    lie 1 stretches the legs out as if standing, whatever the height of the hips, for bodies on the ground
    haft  distance of the left hand along the held thing from the right, used when two is 1 (blends the left hand onto it)
    """
    BASE = dict(pel=(0, 0, 0), hip=(0, 0, 0), spine=(0, 0, 0), look=(0, 0), grip=(26, 14, 100), axis=(0, 0.1, 1),
                left=(-26, 14, 96), laxis=(0.25, 0.75, 0.6), lfoot=(0, 0, 0, 0), rfoot=(0, 0, 0, 0), haft=(42,), two=(0,), tumble=(0,),
                rpole=(0.75, -0.5, -0.6), lpole=(-0.75, -0.5, -0.6), rcurl=(1,), lcurl=(0.25,), point=(0,), lpoint=(0,), lie=(0,))

    def __init__(self, name, seconds, stance, keys, loop=False, flip=False, base=None):
        self.name, self.seconds, self.loop = name, seconds, loop
        self.keys, last = [], dict(self.BASE, **stance)
        for t, change in keys:
            last = dict(last, **change)
            self.keys.append((t, last))
        self.base = base

    def pose(self, poser, t, sec):
        ts = [k[0] for k in self.keys]
        c = {n: ease(ts, [k[1][n] for k in self.keys], t) for n in self.BASE}
        idle = self.base or poser.idle
        ph = sec % 3.0 if self.loop else 0.0
        P = Pose(poser, idle[int(ph * 30) % len(idle)] if self.loop else idle[0])
        breath = math.sin(math.tau * ph / 3.0) if self.loop else 0
        feet = {s: P.world("foot_" + s).copy() for s in "lr"}
        balls = {s: P.world("ball_" + s).copy() for s in "lr"}
        # Hips
        m = P.world("pelvis")
        X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))

        def turned3(yaw, pitch, roll):
            return Matrix.Rotation(math.radians(yaw), 3, Z) @ Matrix.Rotation(math.radians(pitch), 3, X) @ Matrix.Rotation(math.radians(roll), 3, -Y)
        shift = rfu(c["pel"])
        tum = Matrix.Rotation(math.radians(c["tumble"][0]), 3, X)
        P.place("pelvis", Matrix.Translation(m.translation + shift) @ (tum @ turned3(*c["hip"]) @ m.to_3x3()).to_4x4())
        # Spine: a fifth of the turn in every joint
        yaw, pitch, lean = c["spine"]
        body = Matrix.Rotation(math.radians(c["hip"][0]), 3, Z)
        for i, n in enumerate(SPINE):
            P.turn(n, tum @ body @ turned3(yaw / 5, (pitch + 1.2 * breath * (i > 1)) / 5, lean / 5) @ body.inverted() @ tum.inverted())
        # Head looks where it is told
        want = turned3(c["look"][0], c["look"][1], 0) @ poser.rest["head"].to_3x3()
        for n, k in (("neck_01", 0.35), ("neck_02", 0.35), ("head", 1.0)):
            m = P.world(n)
            goal = (turned3(c["look"][0], c["look"][1], 0) @ poser.rest[n].to_3x3()) if n == "head" else want @ poser.rest["head"].to_3x3().inverted() @ poser.rest[n].to_3x3()
            q = m.to_3x3().to_quaternion().slerp((tum @ goal).to_quaternion(), k)
            P.place(n, Matrix.Translation(m.translation) @ q.to_matrix().to_4x4())
        # Feet stay where they are put
        centre = poser.rest["pelvis"].translation * 1.0
        for s in "lr":
            r, f, u, y = c[s + "foot"]
            foot = feet[s]
            goal = foot.translation + rfu((r, f, u))
            rot = Matrix.Rotation(math.radians(y), 3, Z)
            pole = (rot @ Vector((0.12 if s == "l" else -0.12, -1, 0)))
            if abs(c["tumble"][0]) > 0.5:                    # in a roll the legs tuck with the body
                hp = P.world("thigh_" + s).translation
                goal = hp + tum @ (goal - hp + shift * c["lie"][0])
                pole, rot = tum @ pole, tum @ rot
            P.limb("thigh_" + s, "calf_" + s, "foot_" + s, goal, pole)
            at = P.world("foot_" + s).translation
            point = 62 * c["lie"][0] * min(1, max(0, c["tumble"][0] / 60))      # toes stretched when face down
            pitch_ = Matrix.Rotation(math.radians(min(35, max(0, u * 1.2)) + point), 3, X)
            P.place("foot_" + s, Matrix.Translation(at) @ (rot @ pitch_ @ foot.to_3x3()).to_4x4())
        # Hands
        def hand(p):
            v = rfu(p)
            return centre + shift + tum @ (v - centre) if abs(c["tumble"][0]) > 0.5 else v
        lift = Vector((0, 0, 0.35 * breath))
        axis = (tum @ rfu(c["axis"])).normalized()
        ahead = rfu((0, 1, 0)) if c["point"][0] > 0.5 else None
        grip, rot = P.hold("r", hand(c["grip"]) + lift, axis, tum @ rfu(c["rpole"]), ahead, open_=True)
        P.curl("r", c["rcurl"][0])
        P.grip = Matrix.Translation(grip) @ upright(rot @ poser.palm["r"][0], axis).to_4x4()
        k = c["two"][0]
        spot = hand(c["left"]) + lift
        la = (tum @ rfu(c["laxis"])).normalized()
        if k > 0:
            spot = spot.lerp(grip + axis * c["haft"][0], k)
            la = la.lerp(axis, k).normalized()
        gl, rl = P.hold("l", spot, la, tum @ rfu(c["lpole"]), rfu((0, 1, 0)) if c["lpoint"][0] > 0.5 else None, open_=True)
        P.curl("l", mix(c["lcurl"][0], 1.0, k))
        P.lgrip = Matrix.Translation(gl) @ upright(rl @ poser.palm["l"][0], la).to_4x4()
        return P

    def bake(self, poser, fps=60, folder=ART):
        arm, scene = poser.rig.arm, bpy.context.scene
        scene.render.fps = fps
        count = int(round(self.seconds * fps))
        scene.frame_start, scene.frame_end = 0, count
        arm.animation_data_clear()
        for b in arm.pose.bones:
            b.rotation_mode = "QUATERNION"
        inv = {n: m.inverted() for n, m in poser.rest_local.items()}
        last = {}
        for f in range(count + 1):
            P = self.pose(poser, f / count, f / fps)
            for b in arm.pose.bones:
                q = (inv[b.name] @ P.local[b.name])
                loc, rot, _ = q.decompose()
                if b.name in last and rot.dot(last[b.name]) < 0:
                    rot.negate()
                last[b.name] = rot
                b.location, b.rotation_quaternion = loc, rot
                b.keyframe_insert("location", frame=f)
                b.keyframe_insert("rotation_quaternion", frame=f)
        bpy.ops.object.select_all(action="DESELECT")
        arm.select_set(True)
        bpy.context.view_layer.objects.active = arm
        write_fbx(os.path.join(folder, self.name + ".fbx"), True, ("ARMATURE",))
