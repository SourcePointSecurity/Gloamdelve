"""Workshop for the foes of the Sleeper (part maw-foes): lofts, sheets, grown-together skins, the light version, the puppet's skeleton.

Builds on kit_hd_core.Hd (not changed). Centimetres, +X forward. Blender (x, y, z) is Unreal (x, -y, z), so the RIGHT side is -y here.
Every part is drawn with its joint at the origin."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy  # noqa: E402
import numpy as np  # noqa: E402
from mathutils import Matrix, Vector  # noqa: E402

import kit_common as kc  # noqa: E402
import kit_hd_core as hc  # noqa: E402
from kit_hd_core import fbm, pn, sm  # noqa: E402

TAU = math.tau
# New slots: tint, roughness, metal, glow, and which skin of the game to take if there is none of that name.
NEW = {
    "Pearl": ((0.62, 0.575, 0.56), 0.20, 0.0, 0.0, "Shell"),
    "Lining": ((0.165, 0.072, 0.108), 0.38, 0.0, 0.0, "Coral"),
    "Hide": ((0.50, 0.415, 0.385), 0.48, 0.0, 0.0, "Skin"),
}
hc.LOOKS = hc.read_looks()
for _n, _r in NEW.items():
    kc.MATS[_n] = _r[:4]
hc.LOOKS["Pearl"] = dict(Vary=0.06, Wear=((0.80, 0.77, 0.76), 0.5), Cover=((0.30, 0.20, 0.26), 0.5))
hc.LOOKS["Lining"] = dict(Vary=0.05, Wear=((0.36, 0.20, 0.265), 0.75), Cover=((0.060, 0.022, 0.042), 0.7))
hc.LOOKS["Hide"] = dict(Vary=0.03, Wear=((0.66, 0.59, 0.55), 0.6), Cover=((0.150, 0.078, 0.112), 0.85))


def arr(x, n):
    return np.interp(np.linspace(0, 1, n), np.linspace(0, 1, len(x)), x) if isinstance(x, (list, tuple)) else np.broadcast_to(np.asarray(x, float), (n,)).astype(float)


def soft(keys, n):
    """Smooth curve through (place, value...) keys, read at n even places between the first and the last. Returns columns, place first."""
    keys = np.array(keys, float)
    x = np.linspace(keys[0, 0], keys[-1, 0], n)
    out = [x]
    for c in range(1, keys.shape[1]):
        out.append(hermite(keys[:, 0], keys[:, c], x))
    return out


def hermite(X, Y, x):
    """Curve that never swings past its keys."""
    if X[0] > X[-1]:
        return hermite(X[::-1], Y[::-1], x)
    h = np.diff(X)
    d = np.diff(Y) / h
    m = np.zeros(len(X))
    m[0], m[-1] = d[0], d[-1]
    for i in range(1, len(X) - 1):
        m[i] = 0 if d[i - 1] * d[i] <= 0 else 2 * d[i - 1] * d[i] / (d[i - 1] + d[i])
    i = np.clip(np.searchsorted(X, x) - 1, 0, len(h) - 1)
    t = (x - X[i]) / h[i]
    return Y[i] * (1 + 2 * t) * (1 - t) ** 2 + m[i] * h[i] * t * (1 - t) ** 2 + Y[i + 1] * t * t * (3 - 2 * t) + m[i + 1] * h[i] * t * t * (t - 1)


def ends(t, a=0.08, b=0.08):
    """1 in the middle, round to 0 at both ends; a and b are the share of the length each end takes."""
    k = np.ones_like(t)
    if a:
        k = k * np.sqrt(np.clip(1 - np.clip(1 - t / a, 0, 1) ** 2, 0, 1))
    if b:
        k = k * np.sqrt(np.clip(1 - np.clip(1 - (1 - t) / b, 0, 1) ** 2, 0, 1))
    return np.maximum(k, 0.02)


class Part(hc.Hd):
    def __init__(self, name, mat, sharp=50.0):
        super().__init__(dict(name=name + "_HD", mat=mat, size=(400, 400, 400), pivot="Centre"))
        self.sharp = sharp
        self.base = name

    def face_mat(self, names, F):
        """names: material name per point -> slot per face."""
        ids = np.zeros(len(names), int)
        for m in np.unique(names):
            ids[names == m] = self.slot(str(m))
        return ids[F[:, 0]]

    def loft(self, P, W, H, seg=48, mat=None, d=None, shade=1.0, cover=0.0, wear=1.0, up=(0, 0, 1), sec=2.0, paint=None, part=None, drop=False, caps=True, M=None):
        """Body along the points P with half widths W (sideways) and H (along up). d, shade, cover, paint: fn(points, angle, t) for the whole grid;
        angle 0 is the side, 90 degrees is up."""
        P = np.asarray(P, float)
        n = len(P)
        W, H = arr(W, n), arr(H, n)
        t = np.linspace(0, 1, n)
        tan = np.gradient(P, axis=0)
        tan /= np.maximum(np.linalg.norm(tan, axis=1, keepdims=True), 1e-9)
        S = np.cross(np.array(up, float), tan)
        S /= np.maximum(np.linalg.norm(S, axis=1, keepdims=True), 1e-9)
        U = np.cross(tan, S)
        a = np.arange(seg) / seg * TAU
        c, s = np.cos(a), np.sin(a)
        cc, ss = np.sign(c) * np.abs(c) ** (2 / sec), np.sign(s) * np.abs(s) ** (2 / sec)
        G = P[:, None] + S[:, None] * (W[:, None] * cc)[..., None] + U[:, None] * (H[:, None] * ss)[..., None]
        aa, tt = np.broadcast_to(a, G.shape[:2]), np.broadcast_to(t[:, None], G.shape[:2])
        read = lambda f: np.broadcast_to(np.asarray(f(G, aa, tt) if callable(f) else f), G.shape[:2]).reshape(-1)
        look = [read(x) for x in (shade, cover, wear)]
        names = read(paint) if paint is not None else None
        if d is not None:
            N = S[:, None] * (c[None] / np.maximum(W[:, None], 0.5))[..., None] + U[:, None] * (s[None] / np.maximum(H[:, None], 0.5))[..., None]
            N /= np.maximum(np.linalg.norm(N, axis=2, keepdims=True), 1e-9)
            G = G + N * np.asarray(d(G, aa, tt))[..., None]
        V = G.reshape(-1, 3)
        i, j = np.meshgrid(np.arange(n - 1), np.arange(seg), indexing="ij")
        jj = (j + 1) % seg
        q = np.stack([i * seg + j, i * seg + jj, (i + 1) * seg + jj, (i + 1) * seg + j], -1).reshape(-1, 4)
        F = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
        if caps:
            k, b = np.arange(seg), (np.arange(seg) + 1) % seg
            F = np.concatenate([F, np.stack([b, k, np.full(seg, n * seg)], -1), np.stack([(n - 1) * seg + k, (n - 1) * seg + b, np.full(seg, n * seg + 1)], -1)])
            V = np.concatenate([V, [G[0].mean(0), G[-1].mean(0)]])
            look = [np.concatenate([x, [x[0], x[-1]]]) for x in look]
            if names is not None:
                names = np.concatenate([names, [names[0], names[-1]]])
        self.add(V, F, mat if names is None else self.face_mat(names, F), part, *look[:2], look[2], drop, M)
        return G

    def turn(self, X, R, seg=64, k=None, mat=None, shade=1.0, cover=0.0, wear=1.0, paint=None, M=None, drop=False, part=None, flat=(1.0, 1.0)):
        """Turned round the X axis from a profile; front ends open or folded back inside. k(angle, x, i) scales the radius or is None."""
        X, R = np.asarray(X, float), np.asarray(R, float)
        n = len(X)
        a = np.arange(seg) / seg * TAU
        aa, xx = np.meshgrid(a, X, indexing="xy")
        ii = np.broadcast_to(np.linspace(0, 1, n)[:, None], aa.shape)
        rr = R[:, None] * (k(aa, xx, ii) if k else 1.0) * np.ones_like(aa)
        G = np.stack([xx, rr * np.cos(aa) * flat[0], rr * np.sin(aa) * flat[1]], -1)
        read = lambda f: np.broadcast_to(np.asarray(f(G, aa, ii) if callable(f) else f), aa.shape).reshape(-1)
        names = read(paint) if paint is not None else None
        i, j = np.meshgrid(np.arange(n - 1), np.arange(seg), indexing="ij")
        jj = (j + 1) % seg
        q = np.stack([i * seg + j, i * seg + jj, (i + 1) * seg + jj, (i + 1) * seg + j], -1).reshape(-1, 4)
        F = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
        self.add(G.reshape(-1, 3), F, mat if names is None else self.face_mat(names, F), part, read(shade), read(cover), read(wear), drop, M)

    def sheet(self, fn, nu, nv, thick=0.8, mat=None, wrap=False, shade=1.0, cover=0.0, wear=1.0, paint=None, M=None, drop=False, part=None):
        """Cloth: fn(u, v) -> points for whole grids, u and v in 0..1. Two faces and a rim. thick: number or fn(u, v)."""
        cols = nu if wrap else nu + 1
        u, v = np.meshgrid(np.arange(cols) / nu, np.linspace(0, 1, nv + 1), indexing="xy")
        P = np.asarray(fn(u, v), float)
        if wrap:
            du = np.roll(P, -1, 1) - np.roll(P, 1, 1)
        else:
            du = np.gradient(P, axis=1)
        N = np.cross(du, np.gradient(P, axis=0))
        N /= np.maximum(np.linalg.norm(N, axis=2, keepdims=True), 1e-9)
        h = np.broadcast_to(np.asarray(thick(u, v) if callable(thick) else thick, float), u.shape) / 2
        V = np.concatenate([(P + N * h[..., None]).reshape(-1, 3), (P - N * h[..., None]).reshape(-1, 3)])
        n = u.size
        span = cols if wrap else cols - 1
        j, i = np.meshgrid(np.arange(nv), np.arange(span), indexing="ij")
        ii = (i + 1) % cols
        q = np.stack([j * cols + i, j * cols + ii, (j + 1) * cols + ii, (j + 1) * cols + i], -1).reshape(-1, 4)
        i = np.arange(span)
        ii = (i + 1) % cols
        rim = [np.stack([ii, i], -1), np.stack([nv * cols + i, nv * cols + ii], -1)]
        if not wrap:
            j = np.arange(nv)
            rim += [np.stack([j * cols, (j + 1) * cols], -1), np.stack([(j + 1) * cols + cols - 1, j * cols + cols - 1], -1)]
        e = np.concatenate(rim)
        q = np.concatenate([q, q[:, ::-1] + n, np.stack([e[:, 0], e[:, 1], e[:, 1] + n, e[:, 0] + n], -1)])
        F = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
        read = lambda f: np.tile(np.broadcast_to(np.asarray(f(u, v) if callable(f) else f), u.shape).reshape(-1), 2)
        names = read(paint) if paint is not None else None
        self.add(V, F, mat if names is None else self.face_mat(names, F), part, read(shade), read(cover), read(wear), drop, M)

    def ball(self, at, r, mat=None, seg=20, rows=12, squash=(1, 1, 1), shade=1.0, cover=0.0, wear=0.3, drop=False, M=None, rough=0.0, seed=1.0):
        if (mat or self.row["mat"]) == "Pearl" and not isinstance(cover, np.ndarray) and cover == 0.0:
            cover = -1.0                                      # pearls stay clean where they sit in a fold
        a, b = np.arange(seg) / seg * TAU, np.linspace(0, math.pi, rows + 1)
        D = [(0, 0, -1)] + [(math.sin(y) * math.cos(x), math.sin(y) * math.sin(x), -math.cos(y)) for y in b[1:-1] for x in a] + [(0, 0, 1)]
        D = np.array(D)
        k = 1 + rough * fbm(D * r, r * 0.9, seed, 3)[:, None] if rough else 1.0
        F = []
        top = len(D) - 1
        for s in range(seg):
            q = (s + 1) % seg
            F.append((0, 1 + q, 1 + s))
            F.append((top, 1 + (rows - 2) * seg + s, 1 + (rows - 2) * seg + q))
            for y in range(rows - 2):
                o = 1 + y * seg
                F += [(o + s, o + q, o + seg + q), (o + s, o + seg + q, o + seg + s)]
        self.add(np.array(at, float) + D * k * r * np.array(squash, float), F, mat, None, shade, cover, wear, drop, M)

    def fuse(self, make, voxel=1.2, h=None, mat=None, smooth=2, shade=1.0, cover=0.0, wear=1.0, paint=None, part=None, M=None):
        """What make(inner) adds grows into one skin; then h(points, normals) lifts it into folds. shade, cover, paint: fn(points, normals) or a value."""
        inner = Part("inner", self.row["mat"])
        make(inner)
        inner._take_kit()
        me = bpy.data.meshes.new("grown")
        hc.fill_mesh(me, np.concatenate(inner.V), inner.F)
        obj = bpy.data.objects.new("grown", me)
        bpy.context.scene.collection.objects.link(obj)
        mod = obj.modifiers.new("R", "REMESH")
        mod.mode, mod.voxel_size, mod.use_smooth_shade = "VOXEL", voxel, True
        if smooth:
            s = obj.modifiers.new("S", "SMOOTH")
            s.factor, s.iterations = 0.5, smooth
        V, F, N = hc.evaluated(obj)
        bpy.data.objects.remove(obj)
        bpy.data.meshes.remove(me)
        if not len(V):
            raise RuntimeError("nothing left after the remesh of " + self.name)
        read = lambda f: np.broadcast_to(np.asarray(f(V, N) if callable(f) else f), (len(V),)).copy()
        look = [read(x) for x in (shade, cover, wear)]
        names = read(paint) if paint is not None else None
        if h is not None:
            V = V + N * np.asarray(h(V, N))[:, None]
        self.add(V, F, mat if names is None else self.face_mat(names, F), part, look[0], look[1], look[2], False, M)
        return V, N

    def rope(self, path, r=1.4, mat="Linen", seg=12, strands=3, pitch=5.0, close=False, shade=0.95, drop=False, wear=0.8):
        """Laid rope: the strands stand out and turn along the way."""
        P = np.asarray(path, float)
        step = np.linalg.norm(np.diff(P, axis=0), axis=1)
        s = np.concatenate([[0], np.cumsum(step)])
        n = max(8, int(s[-1] / max(0.45, r * 0.42)))
        u = np.linspace(0, s[-1], n)
        P = np.stack([np.interp(u, s, P[:, c]) for c in range(3)], -1)
        d = lambda G, a, t: r * 0.24 * (np.abs(np.cos((a * strands + t * s[-1] / (pitch * r) * TAU) / 2)) * 2 - 1.1)
        far = np.abs((np.gradient(P, axis=0) / np.maximum(np.linalg.norm(np.gradient(P, axis=0), axis=1, keepdims=True), 1e-9))[:, 2]).max()
        self.loft(P, r, r, seg, mat, d, shade, up=(0, 0, 1) if far < 0.9 else (1, 0, 0) if np.ptp(P[:, 0]) < 2 else (0, 1, 0), drop=drop, wear=wear)

    def peg(self, at, way, r, long, mat="Bone", seg=12, drop=False, shade=1.0):
        """Blunt ivory peg that stands in its own little collar."""
        prof = [(0.75, -0.5), (1.0, -0.05), (1.02, 0.12), (0.86, 0.22), (0.80, 0.5), (0.66, 0.78), (0.42, 0.95), (0.0, 1.0)]
        V, F = hc.turned(prof, seg)
        self.add(V * np.array([r, r, long]), F, mat, None, shade, 0.0, -1.7, drop, M=kc.aim(way, at))

    # ---- light version: as in kit_hd_core.light, with our own names, one picture and no thinning below the target
    def light(self, target, pictures, size=512, cage=1.6):
        keep = ~self.drops
        used, back = np.unique(self.tris[keep], return_inverse=True)
        me = bpy.data.meshes.new(self.base)
        hc.fill_mesh(me, self.verts[used], [back.reshape(-1, 3)])
        for m in self.mats:
            me.materials.append(hc.preview(m))
        me.polygons.foreach_set("material_index", self.slots[keep].astype(np.int32))
        obj = bpy.data.objects.new(self.base, me)
        bpy.context.scene.collection.objects.link(obj)
        for _ in range(4):
            have = len(obj.data.polygons)
            if have <= target * 1.03:
                break
            mod = obj.modifiers.new("D", "DECIMATE")
            mod.ratio = target / have
            hc.replace_by_result(obj)
        me = obj.data
        me.name = self.base
        me.polygons.foreach_set("use_smooth", np.ones(len(me.polygons), bool))
        V, tris = hc.read_mesh(me)
        slots = np.zeros(len(tris), np.int32)
        me.polygons.foreach_get("material_index", slots)
        me.set_sharp_from_angle(angle=math.radians(64))
        while me.uv_layers:
            me.uv_layers.remove(me.uv_layers[0])
        hc.box_uvs(me, V, tris, slots, np.zeros(len(tris)), self.mats)
        me.uv_layers.new(name="Bake")
        me.uv_layers.active_index = 1
        bpy.ops.object.select_all(action="DESELECT")
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.006, area_weight=0.3, correct_aspect=True, scale_to_bounds=False)
        bpy.ops.object.mode_set(mode="OBJECT")
        rich, scene = self.obj, bpy.context.scene
        scene.render.engine = "CYCLES"
        scene.cycles.device, scene.cycles.samples = "CPU", 4
        scene.render.threads_mode, scene.render.threads = "FIXED", 5
        old = [q.material for q in obj.material_slots], [q.material for q in rich.material_slots]
        hidden = [(o, o.hide_render) for o in scene.objects]
        for o in scene.objects:
            o.hide_render = o not in (obj, rich)
        paint = rich.data.attributes.new("RawPaint", "FLOAT_COLOR", "CORNER")
        paint.data.foreach_set("color", self.col.ravel().astype(np.float32))
        got = {}
        for key in "NPQ":                                     # the normal, the paint (shade, wear, cover), the number of the piece
            img = bpy.data.images.new(self.base + key, size, size, alpha=False, float_buffer=True, is_data=True)
            to = hc.bake_target(img)
            for q in obj.material_slots:
                q.material = to
            for q, m in zip(rich.material_slots, old[1]):
                q.material = m if key == "N" else hc.bake_source(key == "Q")
            bpy.ops.object.select_all(action="DESELECT")
            rich.select_set(True)
            obj.select_set(True)
            bpy.context.view_layer.objects.active = obj
            way = dict(use_selected_to_active=True, cage_extrusion=cage, max_ray_distance=cage * 2.6, margin=6)
            if key == "N":
                bpy.ops.object.bake(type="NORMAL", normal_space="OBJECT", normal_r="POS_X", normal_g="NEG_Y", normal_b="POS_Z", **way)
            else:
                bpy.ops.object.bake(type="EMIT", **way)
            buf = np.zeros(size * size * 4, np.float32)
            img.pixels.foreach_get(buf)
            got[key] = buf.reshape(size, size, 4)
            bpy.data.images.remove(img)
        for q, m in zip(obj.material_slots, old[0]):
            q.material = m
        for q, m in zip(rich.material_slots, old[1]):
            q.material = m
        rich.data.attributes.remove(rich.data.attributes["RawPaint"])
        for o, was in hidden:
            o.hide_render = was
        buf, pnt = got["N"], got["P"]
        pnt[..., 3] = got["Q"][..., 0]
        pnt[pnt[..., :3].sum(-1) < 0.004] = (0.5, 0.5, 0.5, 0.0)
        hc.save_png(hc.shrink(pnt), os.path.join(pictures, "T_" + self.base[3:] + "_P.png"), True)
        buf[np.abs(buf[..., :3]).sum(-1) < 0.05, :3] = (0.5, 0.5, 1.0)
        hc.save_png(buf, os.path.join(pictures, "T_" + self.base[3:] + "_N.png"), False)
        near = hc.nearest(self.verts, self.tris, self.col, V)
        attr = obj.data.color_attributes.new("Col", "BYTE_COLOR", "CORNER")
        attr.data.foreach_set("color_srgb", near[tris.reshape(-1)].ravel().astype(np.float32))
        obj.data.color_attributes.active_color_index = 0
        obj.data.color_attributes.render_color_index = 0
        obj.data.uv_layers.active_index = 0
        self.small = obj
        return obj


# ---------------------------------------------------------------- The puppet, as Unreal puts it together

def turn_ue(pitch=0.0, yaw=0.0, roll=0.0):
    """FRotator as a matrix whose columns are the axes, in Unreal's own frame."""
    p, y, r = (math.radians(x) for x in (pitch, yaw, roll))
    cp, sp, cy, sy, cr, sr = math.cos(p), math.sin(p), math.cos(y), math.sin(y), math.cos(r), math.sin(r)
    M = Matrix.Identity(4)
    for c, col in enumerate(((cp * cy, cp * sy, sp), (sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp), (-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp))):
        for i in range(3):
            M[i][c] = col[i]
    return M


FLIP = Matrix.Diagonal((1, -1, 1, 1))


def pose(joints, extra=None, lift=0.0):
    """joints: (name, parent, offset, (pitch, yaw, roll), scale). extra: name -> added (pitch, yaw, roll). Returns name -> matrix in Blender's frame,
    and the same with the mirror for left parts."""
    out, ue = {}, {}
    for name, parent, at, rest, *more in joints:
        size = more[0] if more else 1.0
        add = (extra or {}).get(name, (0, 0, 0))
        base = ue[parent] if parent else Matrix.Translation((0, 0, lift))
        ue[name] = base @ Matrix.Translation(at) @ turn_ue(*add) @ turn_ue(*rest)
        M = ue[name] @ Matrix.Scale(size, 4)
        out[name] = (FLIP @ M @ FLIP, FLIP @ M @ FLIP @ FLIP)
    return out
