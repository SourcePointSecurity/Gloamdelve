"""Round four, second half: the workshop for the companions' tools, animals and homes.

A Thing is an Hd of kit_hd_core.py with four more hands: sculpt() takes clay of the people's kit, coat() grows tufts of fur on it,
plank() saws a worn board, and marks() paints into the wear and cover channels on purpose. Rich pieces are called <name>_HD, light ones
<name>, with T_<name>_N (normal in the piece's own space) and T_<name>_P (paint), as in Art/Export4/Hd.

Eight slots are new. They are ordinary lit materials with other numbers, so every one has a stand-in among the old ones:
their numbers stand in the manifest under _materials. In three of them the wear channel is a second colour, not wear:
  BiscuitFur   tan; wear = cream (ear, socks, blaze, belly), cover = dark saddle
  Ribbon       cream; wear = the sea green stripes
  OldShell     Nan's own brown shell; wear = pale ridges, cover = green growth
  DoorPaint    sea green paint; wear = bare wood, cover = grime.   PaintPale, PaintSlate: the same in cream and grey blue
"""
import json
import math
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy                                                    # noqa: E402
import numpy as np                                            # noqa: E402
from mathutils import Matrix, Vector                          # noqa: E402
import kit_common as kc                                       # noqa: E402
import kit_hd_core as H                                       # noqa: E402
import kit_people as K                                        # noqa: E402
from kit_common import RX, RY, RZ, SC, T, TAU, curve          # noqa: E402,F401
from kit_hd_core import pn, fbm, sm                           # noqa: E402,F401
from kit_people import Clay, block, cone, egg, hoop, path, rod, turned   # noqa: E402,F401

HOME = os.path.join(kc.ROOT, "Art", "Export5", "Companions")
PICTURES = os.path.join(HOME, "Textures")
SHEETS = os.path.join(kc.ROOT, "Docs", "ArtSheets")
MANIFEST = "manifest_companions.json"

# name: (tint, rough, metal, glow), stand-in, look (as LOOKS in ue_surfaces.py)
NEW = {
    "BiscuitFur": (((0.430, 0.245, 0.105), 0.86, 0.0, 0.0), "Fur", dict(Wear=((0.66, 0.58, 0.44), 1.0), Cover=((0.120, 0.064, 0.030), 0.9), Macro=0.2, Vary=0.0)),
    "Ribbon": (((0.56, 0.51, 0.39), 0.86, 0.0, 0.0), "Linen", dict(Wear=((0.030, 0.235, 0.185), 1.0), Vary=0.0)),
    "DoorPaint": (((0.045, 0.200, 0.160), 0.50, 0.0, 0.0), "Wood", dict(Wear=((0.30, 0.20, 0.115), 0.9), Cover=((0.030, 0.045, 0.030), 0.6), Vary=0.10, Macro=0.5)),
    "PaintPale": (((0.470, 0.430, 0.330), 0.55, 0.0, 0.0), "Linen", dict(Wear=((0.24, 0.155, 0.090), 0.9), Cover=((0.060, 0.070, 0.036), 0.5), Vary=0.10, Macro=0.5)),
    "PaintSlate": (((0.105, 0.165, 0.190), 0.52, 0.0, 0.0), "Slate", dict(Wear=((0.30, 0.20, 0.115), 0.9), Cover=((0.030, 0.045, 0.030), 0.6), Vary=0.10, Macro=0.5)),
    "Cork": (((0.400, 0.250, 0.125), 0.82, 0.0, 0.0), "Wood", dict(Wear=((0.55, 0.38, 0.21), 0.6), Cover=((0.10, 0.055, 0.025), 0.7), Vary=0.15, Macro=0.5)),
    "OldShell": (((0.330, 0.215, 0.120), 0.58, 0.0, 0.0), "Shell", dict(Wear=((0.62, 0.50, 0.33), 0.8), Cover=((0.060, 0.085, 0.035), 0.7), Vary=0.12, Macro=0.6)),
    "Eye": (((0.020, 0.012, 0.008), 0.10, 0.0, 0.0), "Leather", dict(Vary=0.0)),
}
H.LOOKS = H.read_looks()
for _n, (_row, _like, _look) in NEW.items():
    kc.MATS[_n] = _row
    H.LOOKS[_n] = _look

GIVEN = lambda w: -1.0 - np.clip(w, 0, 1)                     # tells finish() that the wear is painted, not found by shape


def dist(p, a, b):
    """Distance of points to a line from a to b."""
    a, b = np.array(a, float), np.array(b, float)
    t = np.clip(((p - a) @ (b - a)) / max((b - a) @ (b - a), 1e-9), 0, 1)
    return np.linalg.norm(p - a - t[:, None] * (b - a), axis=1)


class Thing(H.Hd):
    """mat: main slot. floor=True: stands on the ground, which darkens its foot; else a part whose origin is its joint or its middle."""

    def __init__(self, name, mat, floor=False):
        super().__init__(dict(name=name + "_HD", mat=mat, size=(9999, 9999, 9999), pivot="Base" if floor else "Centre", collision="Solid" if floor else "Off"))
        self.plain = name
        self.stand_in = None                                  # clay that the light version is made of instead, where the coat is the shape (a bushy tail)

    def sculpt(self, clay, mat, shade=1.0, cover=0.0, wear=1.0, part=0.0, tris=None, drop=False):
        """Clay as a skin. mat, shade, cover, wear: a value or fn(points)."""
        V, Q = clay.surface()
        if not len(Q):
            raise RuntimeError(self.plain + ": empty clay")
        F_ = np.asarray(Q)[:, :4]
        F_ = np.concatenate([F_[:, [0, 1, 2]], F_[:, [0, 2, 3]]])
        F_ = F_[np.linalg.norm(np.cross(V[F_[:, 1]] - V[F_[:, 0]], V[F_[:, 2]] - V[F_[:, 0]]), axis=1) > 1e-6]
        n = np.cross(V[F_[:, 1]] - V[F_[:, 0]], V[F_[:, 2]] - V[F_[:, 0]])
        c = V[F_].mean(1)
        if (clay.slope(c[::97]) * n[::97]).sum() < 0:
            F_ = F_[:, ::-1]
        if tris and len(F_) > tris * 1.1:
            obj = K.thin(V, F_, tris, "thin")
            V, F_ = H.read_mesh(obj.data)
            old = obj.data
            bpy.data.objects.remove(obj)
            bpy.data.meshes.remove(old)
        V = np.asarray(V, float)
        ask = lambda f: f(V) if callable(f) else f
        self.add(V, F_, mat, part, ask(shade), ask(cover), ask(wear), drop)
        return V

    def coat(self, clay, count, way, long=3.0, rad=0.55, mat="BiscuitFur", keep=None, lift=0.28, shade=(0.80, 1.0), wear=0.0, cover=0.0, seed=1, curl=0.25):
        """Tufts of fur that lie on clay. way(points) -> direction the coat grows; long, rad: value or fn(points)."""
        rng = np.random.default_rng(seed)
        V, Q = clay.surface()
        Q = np.asarray(Q)[:, :4]
        a = np.linalg.norm(np.cross(V[Q[:, 2]] - V[Q[:, 0]], V[Q[:, 3]] - V[Q[:, 1]]), axis=1)
        pick = Q[rng.choice(len(Q), int(count * 1.6), p=a / a.sum())]
        u, v = rng.random((2, len(pick), 1))
        P = (V[pick[:, 0]] * (1 - u) + V[pick[:, 1]] * u) * (1 - v) + (V[pick[:, 3]] * (1 - u) + V[pick[:, 2]] * u) * v
        if keep is not None:
            P = P[keep(P)]
        P = P[:count].astype(float)
        N = clay.slope(P.astype(np.float32)).astype(float)
        D = np.asarray(way(P), float) + rng.normal(size=P.shape) * 0.22
        D = D - N * ((D * N).sum(1, keepdims=True) - 0.0)
        D /= np.maximum(np.linalg.norm(D, axis=1, keepdims=True), 1e-6)
        S = np.cross(N, D)
        ask = lambda f: np.broadcast_to(np.asarray(f(P) if callable(f) else f, float), (len(P),))[:, None]
        L = ask(long) * rng.uniform(0.7, 1.25, (len(P), 1))
        R = ask(rad) * rng.uniform(0.8, 1.2, (len(P), 1))
        bow = S * rng.uniform(-curl, curl, (len(P), 1)) * L
        rows = []
        for t, r, up in ((0.0, 1.0, -0.25), (0.45, 0.85, lift * 0.75), (0.8, 0.42, lift * 0.8)):
            mid = P + D * L * t + N * L * up * (1 if t else 0) + N * (-0.35 * R if not t else 0) + bow * t * t
            rows += [mid + S * R * r, mid + N * R * r * 0.55, mid - S * R * r]
        tip = P + D * L + N * L * lift * 0.55 + bow
        n = len(P)
        V2 = np.concatenate(rows + [tip])
        f = []
        at = lambda ring, k: np.arange(n) + (ring * 3 + k) * n
        for ring in (0, 1):
            for k in (0, 1):
                f += [np.stack([at(ring, k), at(ring + 1, k), at(ring + 1, k + 1)], -1), np.stack([at(ring, k), at(ring + 1, k + 1), at(ring, k + 1)], -1)]
        for k in (0, 1):
            f.append(np.stack([at(2, k), np.arange(n) + 9 * n, at(2, k + 1)], -1))
        F2 = np.concatenate(f)
        c = np.cross(V2[F2[:, 1]] - V2[F2[:, 0]], V2[F2[:, 2]] - V2[F2[:, 0]])
        who = F2[:, 0] % n
        F2 = np.where(((c * N[who]).sum(1) < 0)[:, None], F2[:, ::-1], F2)
        lo, hi = shade
        one = rng.uniform(0.88, 1.0, n)
        dark = np.concatenate([np.tile(one * lo, 3), np.tile(one * (lo * 0.4 + hi * 0.6), 3), np.tile(one * hi, 3), one * hi])
        ten = lambda x: np.tile(ask(x)[:, 0], 10)
        self.add(V2, F2, mat, 0.0, dark, ten(cover), GIVEN(ten(wear)), True)

    def plank(self, size, M=None, mat="Wood", res=1.6, r=0.7, grain=0.28, wave=0.35, seed=None, split=1.0, shade=1.0, cover=0.0, wear=1.0, along=0, bow=None, chips=None, part=None, drop=False):
        """A board of this size round the origin, its grain along one axis: rounded edges, grooves, split ends. chips: 0..1 of paint gone."""
        size = np.array(size, float)
        seed = self.parts * 1.71 + 2 if seed is None else seed
        steps = np.where(np.arange(3) == along, res * 1.8, res)
        steps = np.minimum(steps, np.maximum(size / 2, 0.4))
        P, F_ = H.lattice(-size / 2, size / 2, tuple(steps))
        r = min(r, *(size * 0.32))
        half = size / 2 - r
        q = np.clip(P, -half, half)
        d = P - q
        L = np.linalg.norm(d, axis=1, keepdims=True)
        N = d / np.maximum(L, 1e-9)
        P = q + N * r
        stretch = np.full(3, 1.5)
        stretch[along] = 26.0
        g = pn(P, stretch, seed) * grain + pn(P, stretch * np.where(np.arange(3) == along, 0.6, 2.6), seed + 4) * grain * 0.8
        end = sm(9, 0, size[along] / 2 - np.abs(P[:, along]))
        thin = np.ones(3)
        thin[along] = 0
        g = g - split * end * 1.1 * sm(0.18, 0.5, pn(P * thin, 1.7, seed + 9)) * (1 - np.abs(N[:, along]) * 0.5)
        g = g - (split * end * np.abs(N[:, along]) * (0.8 + 1.4 * pn(P * thin, 2.2, seed + 5)))
        P = P + N * g[:, None]
        for a in range(3):
            if a != along:
                P[:, a] += wave * pn(np.stack([P[:, along], P[:, 0] * 0, P[:, 0] * 0 + a * 9], -1), 38, seed + 11)
        if bow is not None:
            P = bow(P)
        if chips is not None:
            stretch2 = np.full(3, 5.0)
            stretch2[along] = 13.0
            c = 0.5 + 0.8 * pn(P, stretch2, seed + 21) + 0.5 * pn(P, stretch2 * 0.5, seed + 22) + 0.35 * end + 0.35 * (np.abs(N).max(1) < 0.93)
            wear = GIVEN(sm(1.06 - chips, 1.36 - chips, c))
        ask = lambda f: f(P) if callable(f) else f
        self.add(P, F_, mat, part, ask(shade), ask(cover), ask(wear), drop, M=M)

    def fold(self, fn, nu, nv, mat="Linen", thick=0.7, shade=1.0, cover=0.0, wear=1.0, drop=False):
        """A cloth: fn(u, v) -> points for arrays u, v in 0..1; two skins and a rim. wear may be fn(u, v)."""
        u, v = np.meshgrid(np.linspace(0, 1, nu + 1), np.linspace(0, 1, nv + 1), indexing="ij")
        P = np.asarray(fn(u, v), float)
        P = np.moveaxis(P, 0, -1) if P.shape[0] == 3 else P
        a, b = np.gradient(P, axis=0), np.gradient(P, axis=1)
        N = np.cross(a, b)
        N /= np.maximum(np.linalg.norm(N, axis=2, keepdims=True), 1e-9)
        A, B = (P + N * thick / 2).reshape(-1, 3), (P - N * thick / 2).reshape(-1, 3)
        r, n = nv + 1, (nu + 1) * (nv + 1)
        i, j = np.meshgrid(np.arange(nu), np.arange(nv), indexing="ij")
        q = np.stack([i * r + j, (i + 1) * r + j, (i + 1) * r + j + 1, i * r + j + 1], -1).reshape(-1, 4)
        rim = []
        for ids in (np.arange(nu + 1) * r, np.arange(nu, -1, -1) * r + nv, np.arange(nv, -1, -1), np.arange(nv + 1) + nu * r):
            rim.append(np.stack([ids[:-1], ids[:-1] + n, ids[1:] + n, ids[1:]], -1))
        ask = lambda f: np.tile(np.broadcast_to(np.asarray(f(u, v) if callable(f) else f, float), u.shape).reshape(-1), 2)
        self.add(np.concatenate([A, B]), np.concatenate([q, q[:, ::-1] + n] + rim), mat, None, ask(shade), ask(cover), ask(wear), drop)

    def rope(self, pts, r, mat="Linen", seg=9, lay=5.0, drop=False, shade=0.9, count=None):
        """Three strands laid together."""
        p = np.array([tuple(q) for q in curve([tuple(q) for q in pts], count or max(8, 6 * len(pts)))])
        long = np.linalg.norm(np.diff(p, axis=0), axis=1).sum()
        n = max(len(p), int(long / (r * 1.4)))
        seg = min(seg, 6 if r < 1.5 else 8)
        p = np.array([tuple(q) for q in curve([tuple(q) for q in pts], n)])
        t = np.gradient(p, axis=0)
        t /= np.maximum(np.linalg.norm(t, axis=1, keepdims=True), 1e-9)
        ref = np.where(np.abs(t[:, 2:3]) > 0.9, np.array([[1.0, 0, 0]]), np.array([[0, 0, 1.0]]))
        a = np.cross(t, ref)
        a /= np.maximum(np.linalg.norm(a, axis=1, keepdims=True), 1e-9)
        b = np.cross(t, a)
        ang = np.linspace(0, long / (r * lay) * TAU, n)
        for k in range(3):
            w = ang + k * TAU / 3
            self.tube(p + (a * np.cos(w)[:, None] + b * np.sin(w)[:, None]) * r * 0.52, r * 0.56, seg, mat, 0.05, 3.0, seed=k + 1, shade=shade, drop=True)
        if not drop:                                          # the light version gets one plain cord in their place
            m = max(4, len(pts) // 2, int(long / 9))
            q = np.array([tuple(v) for v in curve([tuple(v) for v in pts], m)])
            self.tube(q, r * 0.86, 6, mat, 0.0, 3.0, shade=shade)

    # ---- a light version in which thin things stay whole
    def light(self, target, pictures, size=1024, cage=3.0):
        """Rods, cords and bars are thinned out one by one, each with a budget by its length; thinning all at once crushes them first."""
        def fewer(V, T, M, want):
            me = bpy.data.meshes.new("few")
            used, back = np.unique(T, return_inverse=True)
            H.fill_mesh(me, V[used], [back.reshape(-1, 3)])
            for _ in range(int(M.max()) + 1):
                me.materials.append(None)
            me.polygons.foreach_set("material_index", M.astype(np.int32))
            o = bpy.data.objects.new("few", me)
            bpy.context.scene.collection.objects.link(o)
            for _ in range(3):
                have = len(o.data.polygons)
                if have <= want * 1.03:
                    break
                o.modifiers.new("D", "DECIMATE").ratio = max(want / have, 0.001)
                H.replace_by_result(o)
            v, t = H.read_mesh(o.data)
            m = np.zeros(len(o.data.polygons), np.int32)
            o.data.polygons.foreach_get("material_index", m)
            old = o.data
            bpy.data.objects.remove(o)
            bpy.data.meshes.remove(old)
            return v, t, m

        keep = ~self.drops
        V, T, M = self.verts, self.tris[keep], self.slots[keep]
        if self.stand_in is not None:
            V, Q = self.stand_in.surface()
            V, Q = np.asarray(V, float), np.asarray(Q)[:, :4]
            T = np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]])
            n = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]])
            T, n = T[np.linalg.norm(n, axis=1) > 1e-6], n[np.linalg.norm(n, axis=1) > 1e-6]
            if (self.stand_in.slope(V[T].mean(1).astype(np.float32)[::7]) * n[::7]).sum() < 0:
                T = T[:, ::-1]
            M, cage = np.zeros(len(T), np.int32), max(cage, 3.2)
        boss = H.islands(len(V), T)
        lo, hi = np.full((len(V), 3), 1e9), np.full((len(V), 3), -1e9)
        np.minimum.at(lo, boss, V)
        np.maximum.at(hi, boss, V)
        who = boss[T[:, 0]]
        area = np.bincount(who, 0.5 * np.linalg.norm(np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]), axis=1), len(V))
        heads = np.unique(who)
        long = np.linalg.norm(hi - lo, axis=1)
        thin = [i for i in heads if long[i] > 9 and area[i] / (TAU * long[i]) < 3.4]
        want = {i: float(np.clip(14 + 0.42 * max(long[i], area[i] / (TAU * 1.6)), 20, 150)) for i in thin}
        have = {i: int((who == i).sum()) for i in thin}
        total = sum(min(want[i], have[i]) for i in thin)
        less = min(1.0, 0.42 * target / max(total, 1))
        out, at, rest = [], 0, np.ones(len(T), bool)
        for i in thin:
            mine = who == i
            rest &= ~mine
            n = max(12.0, want[i] * less)
            out.append(fewer(V, T[mine], M[mine], n) if have[i] > n * 1.03 else (V, T[mine], M[mine]))
        spent = sum(len(t) for _, t, _ in out)
        if rest.any():
            out.append(fewer(V, T[rest], M[rest], max(target - spent, target * 0.4)))
        P, F_, S_ = [], [], []
        for v, t, m in out:
            used, back = np.unique(t, return_inverse=True)
            P.append(v[used])
            F_.append(back.reshape(-1, 3) + at)
            S_.append(m)
            at += len(used)
        P, F_, S_ = np.concatenate(P), np.concatenate(F_), np.concatenate(S_)
        kept = self.verts, self.tris, self.slots, self.drops, self.col
        paint = H.nearest(self.verts, self.tris, self.col, P)
        self.verts, self.tris = np.concatenate([self.verts, P]), np.concatenate([self.tris, F_ + len(self.verts)])
        self.slots = np.concatenate([self.slots, S_])
        self.drops = np.concatenate([np.ones(len(kept[3]), bool), np.zeros(len(F_), bool)])
        self.col = np.concatenate([self.col, paint[F_.reshape(-1)]])
        try:
            # the rich mesh keeps its own paint: only the first corners belong to it
            all_, self.col = self.col, kept[4]
            near = H.nearest
            H.nearest = lambda v, t, c, pts: near(v, t, all_, pts)
            return super().light(target * 1.1, pictures, size, cage)
        finally:
            H.nearest = near
            self.verts, self.tris, self.slots, self.drops, self.col = kept

    # ---- both versions, their pictures and facts
    def deliver(self, light=3000, sheet=1024, samples=20, reach=40.0, cage=1.6, sharp=42.0, write=True):
        self.sharp = sharp
        rich = self.finish(samples, clamp=False, reach=reach)
        small = self.light(light, PICTURES, sheet, cage)
        old, new = small.name, self.plain
        small.name = small.data.name = new
        for end in ("N", "P"):
            a, b = (os.path.join(PICTURES, "T_%s_%s.png" % (n[3:], end)) for n in (old, new))
            os.replace(a, b)
        facts = {}
        for obj, name in ((rich, new + "_HD"), (small, new)):
            v, t = H.read_mesh(obj.data)
            lo, hi = v.min(0), v.max(0)
            base = self.row["pivot"] == "Base"
            facts[name] = dict(tris=len(t), slots=[m.name.split(".")[0] for m in obj.data.materials], hulls=1 if base else 0, size=[round(float(x), 1) for x in hi - lo], low=[round(float(x), 1) for x in lo],
                               high=[round(float(x), 1) for x in hi], pivot="Base" if base else "Joint", collision="Solid" if base else "Off", kind="static", light=new)
            if name == new:
                facts[name]["pictures"] = ["T_%s_N" % new[3:], "T_%s_P" % new[3:]]
            if write:
                row = dict(name=name, size=facts[name]["size"], pivot="Base", collision="Solid")
                hulls = []
                if base:
                    hulls = kc.add_hulls(obj, row)
                    mid = (lo + hi) / 2
                    for h in hulls:
                        h.location = (mid[0], mid[1], 0)
                kc.export_fbx([obj] + hulls, os.path.join(HOME, name + ".fbx"))
                for h in hulls:
                    bpy.data.objects.remove(h)
        print("MESH %-22s rich %6d light %5d low %s high %s slots %s" % (new, facts[new + "_HD"]["tris"], facts[new]["tris"], facts[new]["low"], facts[new]["high"], ",".join(facts[new]["slots"])), flush=True)
        self.facts = facts
        if write:
            kc.update_manifest(HOME, facts, MANIFEST)
        return rich, small


def write_materials():
    kc.update_manifest(HOME, {"_materials": {n: dict(tint=r[0], rough=r[1], metal=r[2], glow=r[3], like=like, look=look) for n, (r, like, look) in NEW.items()}}, MANIFEST)


def painted(obj, name):
    """For our own pictures of a light mesh: paint and normal out of its two sheets, so that one sees what the game shows."""
    n_img = bpy.data.images.load(os.path.join(PICTURES, "T_%s_N.png" % name[3:]), check_existing=False)
    p_img = bpy.data.images.load(os.path.join(PICTURES, "T_%s_P.png" % name[3:]), check_existing=False)
    n_img.colorspace_settings.name = p_img.colorspace_settings.name = "Non-Color"
    p_img.alpha_mode = "CHANNEL_PACKED"
    for slot in obj.material_slots:
        m = slot.material.copy()
        t = m.node_tree
        uv = t.nodes.new("ShaderNodeUVMap")
        uv.uv_map = "Bake"
        for old in [x for x in t.nodes if x.type == "VERTEX_COLOR"]:
            pic = t.nodes.new("ShaderNodeTexImage")
            pic.image = p_img
            t.links.new(uv.outputs[0], pic.inputs[0])
            for a, b in ((0, 0), (1, 1)):
                for link in list(old.outputs[a].links):
                    to = link.to_socket
                    if a == 0 and link.to_node.type == "GAMMA":   # the sheet already holds the numbers the game reads
                        for l2 in list(link.to_node.outputs[0].links):
                            t.links.new(pic.outputs[0], l2.to_socket)
                    else:
                        t.links.new(pic.outputs[b], to)
        slot.link = "OBJECT"
        slot.material = m
        flip = t.nodes.new("ShaderNodeVectorMath")
        flip.operation = "MULTIPLY_ADD"
        flip.inputs[1].default_value, flip.inputs[2].default_value = (2, -2, 2), (-1, 1, -1)
        pic = t.nodes.new("ShaderNodeTexImage")
        pic.image = n_img
        t.links.new(uv.outputs[0], pic.inputs[0])
        t.links.new(pic.outputs[0], flip.inputs[0])
        turn = t.nodes.new("ShaderNodeVectorTransform")
        turn.vector_type, turn.convert_from, turn.convert_to = "NORMAL", "OBJECT", "WORLD"
        t.links.new(flip.outputs[0], turn.inputs[0])
        for x in t.nodes:
            if x.type == "BUMP":
                t.links.new(turn.outputs[0], x.inputs["Normal"])


def fetch(name, light):
    """The object of an exported mesh, with our preview materials on it."""
    before, others = set(bpy.data.objects), set(bpy.data.materials)
    bpy.ops.import_scene.fbx(filepath=os.path.join(HOME, name + ("" if light else "_HD") + ".fbx"))
    new = [o for o in bpy.data.objects if o not in before]
    mesh = next(o for o in new if o.type == "MESH" and not o.name.startswith("UCX"))
    me = mesh.data
    me.transform(mesh.matrix_world)
    for o in new:
        bpy.data.objects.remove(o)
    slots = [m.name.split(".")[0] for m in me.materials]
    brought = [m for m in bpy.data.materials if m not in others]
    for m in brought:                                         # else preview() would take the plain ones for its own
        m.name = "brought"
    if slots != json.load(open(os.path.join(HOME, MANIFEST), encoding="utf-8"))[name + ("" if light else "_HD")]["slots"]:
        print("Error: slots of", name, slots, flush=True)
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    for i, s in enumerate(slots):
        me.materials[i] = H.preview(s)
    for m in brought:
        bpy.data.materials.remove(m)
    if light:
        painted(o, name)
        for i, s in enumerate(o.material_slots):
            m = s.material
            s.link = "DATA"
            me.materials[i] = m
    return o
