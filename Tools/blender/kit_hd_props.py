"""GLOAMDELVE detailed things: chests and weapons in seven grades, and the things a hero uses in rooms.

blender -b --factory-startup -t 8 --python-exit-code 7 --python Tools/blender/kit_hd_props.py -- [options]
  --only WORDS     comma separated; a piece is made when its name holds one of them (default: all)
  --grade NAMES    only these grades, comma separated
  --lod hd,lt      which versions (default both). _HD: for quality levels 1 and 2. _LT: for level 0
  --sheet NAME     render Docs/ArtSheets/hd_<NAME>_<view>.png of what was made
  --view VIEWS     front, game, open (chests with the lid up); comma separated, default front,game
  --cols N         columns of the sheet
  --dry            no export, only the sheet
  --quick          no contact shadows, for a fast look
  --list           write Source/Gloamdelve/GloamMeshListHdProps.inl from Art/Export4/HdProps/manifest.json and stop
  --verify         read the FBX files back and compare them with the manifest

Names: <old name>[_<Grade>]_HD and _LT. Same place of the pivot as the old piece, so grips, hinges and tips stay true.
Grades stand in the order from common to rarest; the names are those of EGloamRarity.
Slots Trim_<Grade> (metal) and Heart_<Grade> (light) are made by Tools/ue_hd_props.py; Pane is see-through glass.
"""
import argparse
import json
import math
import os
import sys
import time

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import kit_common as kc  # noqa: E402
from kit_common import RX, RY, RZ, SC, T, TAU, aim, arc_band, curve, lerp, polar, round_rect, smooth01, table, wob  # noqa: E402
from mathutils import Matrix, Vector  # noqa: E402

OUT = os.path.join(kc.ROOT, "Art", "Export4", "HdProps")
SHEETS = os.path.join(kc.ROOT, "Docs", "ArtSheets")
LIST = os.path.join(kc.ROOT, "Source", "Gloamdelve", "GloamMeshListHdProps.inl")
GRADES = ("Plain", "Etched", "Gilded", "Moonlit", "Storied", "Matched", "Abyssal")

# grade: (tint, roughness, metal share, worn edge). Read by ue_hd_props.py too, so keep these plain numbers.
TRIMS = {
    "Plain": ((0.185, 0.180, 0.175), 0.56, 0.75, (0.52, 0.51, 0.50)),
    "Etched": ((0.125, 0.290, 0.215), 0.46, 0.70, (0.86, 0.47, 0.27)),
    "Gilded": ((0.720, 0.450, 0.120), 0.27, 0.95, (1.00, 0.84, 0.46)),
    "Moonlit": ((0.600, 0.570, 0.720), 0.27, 0.55, (0.95, 0.92, 1.00)),
    "Storied": ((0.270, 0.125, 0.055), 0.40, 0.85, (1.00, 0.56, 0.24)),
    "Matched": ((0.085, 0.180, 0.340), 0.28, 0.90, (0.56, 0.78, 0.98)),
    "Abyssal": ((0.050, 0.026, 0.030), 0.30, 0.80, (0.62, 0.080, 0.085)),
}
# grade: (tint, light). Colours of the loot beams in GloamRarityColour, a little purer because they shine by themselves.
HEARTS = {
    "Plain": ((0.90, 0.76, 0.52), 0.8),
    "Etched": ((0.10, 0.88, 0.40), 1.9),
    "Gilded": ((1.00, 0.70, 0.18), 2.4),
    "Moonlit": ((0.56, 0.20, 1.00), 3.0),
    "Storied": ((1.00, 0.33, 0.05), 3.0),
    "Matched": ((0.08, 0.46, 1.00), 3.0),
    "Abyssal": ((1.00, 0.035, 0.060), 3.6),
}
PANE = ((0.62, 0.80, 0.84), 0.16, 0.16)                      # tint, alpha, light
WORN = {"Brass": (0.92, 0.68, 0.33), "Steel": (0.72, 0.74, 0.76), "Wood": (0.27, 0.175, 0.10), "Slate": (0.215, 0.235, 0.255), "Rust": (0.27, 0.20, 0.155),
        "Leather": (0.36, 0.24, 0.15), "Bone": (0.50, 0.44, 0.35), "Starstone": (0.085, 0.10, 0.18), "Basalt": (0.115, 0.125, 0.128)}

for _g in GRADES:
    kc.MATS["Trim_" + _g] = (TRIMS[_g][0], TRIMS[_g][1], TRIMS[_g][2], 0.0)
    kc.MATS["Heart_" + _g] = (HEARTS[_g][0], 0.28, 0.0, HEARTS[_g][1])
    WORN["Trim_" + _g] = TRIMS[_g][3]
kc.MATS["Pane"] = (PANE[0], 0.05, 0.0, PANE[2])


# ---------------------------------------------------------------- Pictures: worn edges and lights as the game shows them

def preview(name):
    mat = bpy.data.materials.get(name)
    if mat:
        return mat
    tint, rough, metal, glow = kc.MATS[name]
    mat = bpy.data.materials.new(name)
    if mat.node_tree is None:
        mat.use_nodes = True
    tree = mat.node_tree
    new, link = tree.nodes.new, tree.links.new
    bsdf = next((n for n in tree.nodes if n.type == "BSDF_PRINCIPLED"), None)
    if bsdf is None:
        bsdf, out = new("ShaderNodeBsdfPrincipled"), new("ShaderNodeOutputMaterial")
        link(bsdf.outputs[0], out.inputs[0])
    col, split = new("ShaderNodeVertexColor"), new("ShaderNodeSeparateColor")
    col.layer_name = "Col"
    link(col.outputs["Color"], split.inputs[0])
    if name.startswith(("Heart", "Amber", "Teal", "Crystal")):
        mix = new("ShaderNodeVectorMath")
        mix.operation = "MULTIPLY"
        mix.inputs[1].default_value = tint
        link(split.outputs[0], mix.inputs[0])
        link(mix.outputs[0], bsdf.inputs["Emission Color"])
        bsdf.inputs["Base Color"].default_value = (*[0.3 * t for t in tint], 1)
        bsdf.inputs["Emission Strength"].default_value = 0.55 + 0.28 * glow
    else:
        ratio, worn = new("ShaderNodeMath"), new("ShaderNodeMath")
        ratio.operation, worn.operation = "DIVIDE", "SUBTRACT"
        link(split.outputs[1], ratio.inputs[0])
        link(split.outputs[0], ratio.inputs[1])
        worn.inputs[0].default_value = 1.0
        link(ratio.outputs[0], worn.inputs[1])
        part = new("ShaderNodeMath")
        part.operation = "MULTIPLY"
        part.inputs[1].default_value = 0.75 if name in WORN else 0.0
        link(worn.outputs[0], part.inputs[0])
        two = new("ShaderNodeMix")
        two.data_type = "RGBA"
        colours = [s for s in two.inputs if s.type == "RGBA"]
        colours[0].default_value, colours[1].default_value = (*tint, 1), (*WORN.get(name, tint), 1)
        link(part.outputs[0], two.inputs[0])
        mix = new("ShaderNodeVectorMath")
        mix.operation = "MULTIPLY"
        link(next(s for s in two.outputs if s.type == "RGBA"), mix.inputs[0])
        link(split.outputs[0], mix.inputs[1])
        link(mix.outputs[0], bsdf.inputs["Base Color"])
    bsdf.inputs["Roughness"].default_value = rough
    bsdf.inputs["Metallic"].default_value = metal
    if name in ("Pane", "Veil", "Glow"):
        bsdf.inputs["Alpha"].default_value = 0.22 if name == "Pane" else 0.55
    mat.diffuse_color = (*tint, 1)
    return mat


kc.preview_material = preview
_plain_setup = kc.setup_render


def setup_render(*args, **kw):
    """Quieter pictures than the kit's own: no fireflies on metal."""
    scene = _plain_setup(*args, **kw)
    scene.cycles.sample_clamp_indirect, scene.cycles.sample_clamp_direct = 2.0, 6.0
    scene.cycles.caustics_reflective = scene.cycles.caustics_refractive = False
    scene.cycles.use_denoising = True
    return scene


kc.setup_render = setup_render


# ---------------------------------------------------------------- A kit that draws finer

def turned_corners(points, closed, most, steps):
    """Rounds the corners of a (radius, height) outline. Gives points and how worn each is: outward corners are."""
    n = len(points)
    P = [Vector((p[0], p[1])) for p in points]
    area = 0.0
    loop = P if closed else P + [Vector((0, P[-1].y)), Vector((0, P[0].y))]
    for a, b in zip(loop, loop[1:] + loop[:1]):
        area += a.x * b.y - b.x * a.y
    way = 1.0 if area >= 0 else -1.0
    out, worn = [], []
    for i, p in enumerate(P):
        if not closed and i in (0, n - 1):
            out.append(tuple(p))
            worn.append(0.0)
            continue
        a, b = P[i - 1], P[(i + 1) % n]
        da, db = a - p, b - p
        if da.length < 1e-5 or db.length < 1e-5:
            out.append(tuple(p))
            worn.append(0.0)
            continue
        ua, ub = da.normalized(), db.normalized()
        turn = math.degrees(math.acos(max(-1.0, min(1.0, -ua.dot(ub)))))
        cross = (-ua.x * ub.y + ua.y * ub.x) * way
        if turn < 24:
            out.append(tuple(p))
            worn.append(0.0)
            continue
        r = min(most, 0.36 * da.length, 0.36 * db.length)
        for s in range(steps + 1):
            t = s / steps
            q = (p + ua * r) * (1 - t) ** 2 + p * 2 * t * (1 - t) + (p + ub * r) * t ** 2
            out.append((q.x, q.y))
            worn.append(min(1.0, turn / 55) * (1.0 if 0 < s < steps else 0.25) if cross > 0 else 0.0)
    return out, worn


class HdKit(kc.Kit):
    """The kit of the world, but every shape is finer: rounded corners, more sides. hi=False keeps the old fineness."""

    def __init__(self, name, main, hi, grade="Plain", swap=None):
        self.swap = dict(swap or {})
        super().__init__(name, self.swap.get(main, main))
        self.hi, self.grade = hi, grade

    def put(self, verts, faces, mat=None, **kw):
        mat = self.swap.get(mat or self.main, mat or self.main)
        if mat.startswith("Heart") and isinstance(kw.get("sh", 1.0), (int, float)):      # no light is even
            bright = kw.get("sh", 1.0)
            kw["sh"] = lambda p: bright * (0.86 + 0.34 * wob(p, 4.0, 5))
        super().put(verts, faces, mat, **kw)

    def _paint(self, bm, *rest, **kw):
        """Lights take no contact shadow, and glass counts as a veil."""
        real = self.mats
        self.mats = ["Amber" if m.startswith("Heart") else "Veil" if m == "Pane" else m for m in real]
        try:
            super()._paint(bm, *rest, **kw)
        finally:
            self.mats = real

    def lathe(self, profile, seg=16, at=(0, 0, 0), closed=False, lobe=None, spin=0.0, M=None, **kw):
        if len(profile) == 2 and not closed and abs(profile[0][1] - profile[1][1]) < 1e-6:      # a flat disc: give it a back of its own
            (r0, z), (r1, _) = profile
            profile = [(r0, z - 0.15), (r0, z), (r1, z)] if r0 > r1 else [(r0, z), (r1, z), (r1, z + 0.15)]
        faceted = seg <= 8 and kw.get("ang", 38) < 60 or spin
        if not self.hi:
            return super().lathe(profile, seg, at, closed, lobe, spin, M, **kw)
        big = max(p[0] for p in profile)
        if not faceted:
            seg = min(96, max(seg, int(round(seg * (1.4 if big < 3 else 2.0)))))
        pts, worn = turned_corners(profile, closed, min(2.4, 0.10 * big + 0.12), 2 if big < 4 else 3)
        if "wear" not in kw:
            on = []                                           # one value per vertex, in the order lathe makes them
            for (r, _), w in zip(pts, worn):
                on += [w] * (1 if r <= 1e-6 and not closed else seg)
            kw["wear"] = on
        if not faceted:
            kw["ang"] = max(kw.get("ang", 38), 44)
        super().lathe(pts, seg, at, closed, lobe, spin, M, **kw)

    def box(self, size, at=(0, 0, 0), c=1.0, taper=(1, 1), M=None, **kw):
        small = min(size)
        if not self.hi or c <= 0 or small < 1.6:
            return super().box(size, at, c, taper, M, **kw)
        half = [s / 2 for s in size]
        r = min(c * 1.15, *(h * 0.9 for h in half))
        steps = 3
        axes = []
        for h in half:
            bend = [h - r + r * math.sin(math.pi / 2 * i / steps) for i in range(steps + 1)]
            axes.append([-x for x in reversed(bend)] + bend)
        ids, verts, wears, faces = {}, [], [], []

        def corner(key):
            if key in ids:
                return ids[key]
            p = Vector([axes[a][key[a]] for a in range(3)])
            q = Vector([max(-(half[a] - r), min(half[a] - r, p[a])) for a in range(3)])
            d = p - q
            bends = sum(1 for x in d if abs(x) > 1e-6)
            flat = max(abs(x) for x in d) / r if r else 1
            p = q + d.normalized() * r if bends else p
            t = (p.z + half[2]) / (2 * half[2])
            p.x *= lerp(1, taper[0], t)
            p.y *= lerp(1, taper[1], t)
            ids[key] = len(verts)
            verts.append(p + Vector(at))
            wears.append(0.0 if bends < 2 else (1.0 if bends == 3 else 0.9 if flat < 0.98 else 0.35))
            return ids[key]
        top = len(axes[0]) - 1
        for a in range(3):
            u, w = (a + 1) % 3, (a + 2) % 3
            for end in (0, top):
                for i in range(top):
                    for j in range(top):
                        quad = []
                        for di, dj in ((0, 0), (1, 0), (1, 1), (0, 1)):
                            key = [0, 0, 0]
                            key[a], key[u], key[w] = end, i + di, j + dj
                            quad.append(corner(tuple(key)))
                        quad = list(dict.fromkeys(quad))
                        if len(quad) > 2:
                            faces.append(tuple(quad if end else reversed(quad)))
        kw.setdefault("wear", wears)
        kw["ang"] = max(kw.get("ang", 30), 50)
        self.put(verts, faces, M=M, **kw)

    def sweep(self, path, radius, seg=8, section=None, twist=0.0, flat=1.0, up=(0, 0, 1), tip=False, **kw):
        path = [Vector(p) for p in path]
        if self.hi:
            if 2 < len(path) < 46:
                path = curve(path, min(72, len(path) * 2 - 1))
            if section is None:
                kw.setdefault("wear", 0.10)
                seg = min(28, int(round(seg * (1.5 if seg > 5 else 1.3))))
        super().sweep(path, radius, seg, section, twist, flat, up, tip, **kw)

    def torus(self, r, t, at=(0, 0, 0), seg=20, sides=6, **kw):
        if self.hi:
            seg, sides = min(96, seg * 2), min(16, int(sides * 1.6))
        p = [(r + t * math.cos(TAU * i / sides), t * math.sin(TAU * i / sides)) for i in range(sides)]
        kw.setdefault("ang", 75)
        kc.Kit.lathe(self, p, seg, at, closed=True, **kw)

    def ball(self, size, at=(0, 0, 0), seg=14, rows=8, bump=None, **kw):
        if self.hi:
            big = max(size) if isinstance(size, (tuple, list)) else size
            by = 1.4 if big < 4 else 2.0
            seg, rows = min(64, int(seg * by)), min(40, int(rows * by))
        super().ball(size, at, seg, rows, bump, **kw)

    def sheet(self, fn, nu, nv, t=1.0, wrap=False, **kw):
        if self.hi:
            nu, nv = min(110, int(nu * 1.7)), min(64, int(nv * 1.7))
        super().sheet(fn, nu, nv, t, wrap, **kw)

    def stone(self, size, at=(0, 0, 0), r=2.5, rough=0.5, chip=1.0, grid=16.0, **kw):
        super().stone(size, at, r, rough, chip, grid * (0.5 if self.hi else 1.0), **kw)

    def plate(self, outline, t, at=(0, 0, 0), c=0.0, M=None, **kw):
        if not self.hi or c <= 0 or t < 1.0:
            return super().plate(outline, t, at, c, M, **kw)
        # The bevel in three steps: two plates' worth of rings would leave a crease, so it is made by hand.
        pts = [Vector((p[0], p[1])) for p in outline]
        if sum(a.x * b.y - b.x * a.y for a, b in zip(pts, pts[1:] + pts[:1])) < 0:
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
        c = min(c, t * 0.48)
        bend = [math.radians(30 * i) for i in range(4)]
        rows = [(c * (1 - math.sin(b)), -t / 2 + c * (1 - math.cos(b))) for b in bend]
        rows += [(d, -z) for d, z in reversed(rows)]
        verts, wears = [], []
        for i, (d, z) in enumerate(rows):
            verts += [(p.x + at[0], p.y + at[1], z + at[2]) for p in inset(d)]
            wears += [1.0 if i in (1, 2, 5, 6) else 0.2] * n
        faces = [(k * n + i, k * n + (i + 1) % n, (k + 1) * n + (i + 1) % n, (k + 1) * n + i) for k in range(len(rows) - 1) for i in range(n)]
        faces += [tuple(reversed(range(n))), tuple(range((len(rows) - 1) * n, len(rows) * n))]
        kw.setdefault("wear", wears)
        kw["ang"] = max(kw.get("ang", 30), 46)
        self.put(verts, faces, M=M, **kw)

    def rivet(self, at, normal=(0, 0, 1), r=1.6, seg=6, **kw):
        kw.setdefault("mat", "Brass")
        if not self.hi:
            return super().rivet(at, normal, r, 6, **kw)
        kc.Kit.lathe(self, [(r * 1.25, -0.4 * r), (r * 1.2, 0.05 * r), (r * 0.98, 0.12 * r), (r * 0.86, r * 0.45), (r * 0.55, r * 0.72), (0, r * 0.84)], 14,
                     M=aim(normal, at), ang=62, wear=lambda p: 0.55, **kw)

    def gear(self, r, teeth, t, at=(0, 0, 0), hole=0.35, spokes=4, M=None, **kw):
        """Cut teeth with rounded edges, a rim, a hub and spokes that swell towards it."""
        M = (M or Matrix.Identity(4)) @ T(*at)
        if not self.hi:
            return super().gear(r, teeth, t, (0, 0, 0), hole, spokes, M, **kw)
        out, inn = [], []
        for i in range(teeth):
            for f, rr in ((0.0, 0.84), (0.20, 0.84), (0.31, 0.985), (0.40, 1.0), (0.60, 1.0), (0.69, 0.985), (0.80, 0.84)):
                out.append(polar(r * rr, 360 * (i + f) / teeth))
                inn.append(polar(r * (0.66 if spokes else hole * 0.5), 360 * (i + f) / teeth))
        self.band(out, inn, t, min(0.35, t * 0.2), M, **kw)
        self.lathe([(r * hole * 0.42, -t * 0.72), (r * hole, -t * 0.72), (r * hole, t * 0.72), (r * hole * 0.42, t * 0.72)], 16, closed=True, M=M, **kw)
        for i in range(spokes):
            self.plate([(r * hole * 0.9, -r * 0.13), (r * 0.70, -r * 0.085), (r * 0.70, r * 0.085), (r * hole * 0.9, r * 0.13)], t * 0.66, c=min(0.3, t * 0.2),
                       M=M @ RZ(360 * i / spokes + 20), **kw)

    # ---- shapes the old kit does not have
    def band(self, outer, inner, t, c, M=None, **kw):
        """Flat ring between two outlines with the same number of points, edges broken by c."""
        n = len(outer)
        O, I = [Vector((p[0], p[1])) for p in outer], [Vector((p[0], p[1])) for p in inner]
        mid = [(o - i).normalized() if (o - i).length > 1e-6 else Vector((1, 0)) for o, i in zip(O, I)]
        loops = [([i + m * c for i, m in zip(I, mid)], -t / 2), ([o - m * c for o, m in zip(O, mid)], -t / 2), (O, -t / 2 + c), (O, t / 2 - c),
                 ([o - m * c for o, m in zip(O, mid)], t / 2), ([i + m * c for i, m in zip(I, mid)], t / 2), (I, t / 2 - c), (I, -t / 2 + c)]
        verts = [(p.x, p.y, z) for loop, z in loops for p in loop]
        L = len(loops)
        faces = [(a * n + i, a * n + (i + 1) % n, ((a + 1) % L) * n + (i + 1) % n, ((a + 1) % L) * n + i) for a in range(L) for i in range(n)]
        wears = [w for w in (0.4, 0.9, 1.0, 1.0, 0.9, 0.4, 0.2, 0.2) for _ in range(n)]
        kw.setdefault("wear", wears)
        kw["ang"] = max(kw.get("ang", 30), 42)
        self.put(verts, faces, M=M, **kw)

    def bolt(self, at, normal=(0, 0, 1), r=1.8, mat="Steel", turn=0.0, **kw):
        """Six-sided head on a washer."""
        m = aim(normal, at)
        if not self.hi:
            kc.Kit.lathe(self, [(r, -0.3 * r), (r * 0.9, r * 0.7), (0, r * 0.8)], 6, M=m, mat=mat, **kw)
            return
        self.lathe([(r * 1.4, -0.3 * r), (r * 1.4, 0.14 * r), (0, 0.16 * r)], 18, M=m, mat=mat, **kw)
        kc.Kit.lathe(self, [(r, 0.1 * r), (r, 0.62 * r), (r * 0.86, 0.84 * r), (r * 0.5, 0.88 * r), (r * 0.42, 1.1 * r), (0, 1.16 * r)], 6, M=m @ RZ(turn), mat=mat,
                     ang=24, wear=0.55, **kw)

    def screw(self, at, normal=(0, 0, 1), r=1.4, mat="Brass", turn=0.0):
        self.rivet(at, normal, r, mat=mat)
        if self.hi:
            self.box((r * 1.7, r * 0.26, r * 0.3), M=aim(normal, at) @ RZ(turn) @ T(0, 0, r * 0.78), c=0, mat="Slate", sh=0.25)

    def rope(self, path, r, mat="Linen", lay=5.0, **kw):
        """Three strands laid round each other; one tube in the light version."""
        if not self.hi:
            return super().sweep([Vector(p) for p in path], r, 6, mat=mat, **kw)
        long = sum((Vector(b) - Vector(a)).length for a, b in zip(path, path[1:]))
        n = int(max(8, min(150, long / r * 1.5)))
        line = curve(path, n)
        up = Vector((0.31, 0.2, 0.93)).normalized()
        for strand in range(3):
            pts, side = [], None
            for i, p in enumerate(line):
                d = (line[min(i + 1, n - 1)] - line[max(i - 1, 0)]).normalized()
                side = (side - d * side.dot(d)).normalized() if side else (up - d * up.dot(d)).normalized()
                a = TAU * (strand / 3 + i * long / (n - 1) / (r * lay))
                pts.append(p + (side * math.cos(a) + d.cross(side) * math.sin(a)) * r * 0.52)
            super().sweep(pts, r * 0.56, 6, mat=mat, sh=0.9 + 0.07 * strand, **kw)

    def chain(self, path, r, mat="Steel", **kw):
        """Links of wire: r is half the width of a link."""
        line = [Vector(p) for p in path]
        long = sum((b - a).length for a, b in zip(line, line[1:]))
        count = max(2, int(round(long / (r * 1.75))))
        line = curve(line, count + 1)
        oval = [Vector((r * 0.62 * math.cos(TAU * i / 12), 0, (r * 0.62 if abs(math.sin(TAU * i / 12)) > 0.3 else 0) * (1 if math.sin(TAU * i / 12) > 0 else -1)
                        + r * 0.62 * math.sin(TAU * i / 12))) for i in range(12)]
        for i, (a, b) in enumerate(zip(line, line[1:])):
            m = aim(b - a, (a + b) / 2) @ RZ(90 * (i % 2) + 25)
            ring = [m @ p for p in oval]
            sides = 7 if self.hi else 4
            verts, faces = [], []
            for j, p in enumerate(ring):
                q, s = ring[j - 1], ring[(j + 1) % 12]
                d = (s - q).normalized()
                n1 = (m.to_3x3() @ Vector((0, 1, 0))).normalized()
                n2 = d.cross(n1)
                verts += [p + (n1 * math.cos(TAU * k / sides) + n2 * math.sin(TAU * k / sides)) * r * 0.27 for k in range(sides)]
            for j in range(12):
                for k in range(sides):
                    faces.append((j * sides + k, j * sides + (k + 1) % sides, ((j + 1) % 12) * sides + (k + 1) % sides, ((j + 1) % 12) * sides + k))
            self.put(verts, faces, mat, ang=70, wear=0.35, **kw)

    def coil(self, a, b, r, turns, t=0.6, mat="Steel", **kw):
        a, b = Vector(a), Vector(b)
        m = aim(b - a, a)
        n = int(turns * (14 if self.hi else 8))
        kc.Kit.sweep(self, [m @ Vector((r * math.cos(TAU * turns * i / n), r * math.sin(TAU * turns * i / n), (b - a).length * i / n)) for i in range(n + 1)],
                     t, 8 if self.hi else 5, mat=mat, **kw)

    def volute(self, M, size, turns=1.25, thick=0.13, mat="Brass", stem=0.8, **kw):
        """A scroll in the XY plane of M: a stem along +Y that rolls up towards +X."""
        n = int(26 * turns)
        pts = [Vector((0, -stem * size, 0)), Vector((0, -stem * size * 0.45, 0))]
        for i in range(n + 1):
            t = i / n
            a = math.pi - TAU * turns * t
            rr = size * 0.5 * (1 - t) ** 0.8 + size * 0.07
            pts.append(Vector((size * 0.57 + rr * math.cos(a), rr * math.sin(a), 0)))
        kc.Kit.sweep(self, pts if self.hi else pts[::2], lambda t: size * thick * (1.0 - 0.45 * t), 9 if self.hi else 5, up=(0, 0, 1), mat=mat, M=M, **kw)
        self.ball(size * 0.30, (size * 0.57, 0, 0), 9, 6, M=M, mat=mat, **kw)

    def tongue(self, path, wide, flat=0.35, mat="Brass", up=(0, 1, 0), **kw):
        """A pointed blade of metal along a path: thorns, flames, fins."""
        kw.setdefault("wear", None)
        super().sweep(curve(path, 14 if self.hi else 7), [w * 1.0 for w in (*wide,)], 10 if self.hi else 6, flat=flat, up=up, tip=True, mat=mat, **kw)

    def crystal(self, M, r, h, mat=None, sides=6, **kw):
        mat = mat or "Heart_" + self.grade
        kc.Kit.lathe(self, [(0, -0.05 * h), (r * 0.72, 0), (r, h * 0.16), (r * 0.88, h * 0.66), (0, h)], sides, spin=17, M=M, mat=mat, ang=12, **kw)

    def crescent(self, M, r, wide, t, mat="Brass", gape=62.0, **kw):
        """A moon lying in XY, horns towards +X. wide is its thickness opposite the horns, t how thick it is along Z."""
        n = 34 if self.hi else 14
        mid, half = [], []
        for i in range(n + 1):
            f = i / n
            full = math.sin(math.pi * f) ** 0.8
            rr = r - 0.5 * wide * full
            mid.append(polar(rr, lerp(gape, 360 - gape, f)))
            half.append(max(0.012 * r, 0.5 * wide * full))
        kw.setdefault("wear", 0.25)
        pts = [Vector(p) for p in mid]
        verts, faces, sides = [], [], 12 if self.hi else 6
        for p, h in zip(pts, half):
            out = p.normalized()
            z = 0.5 * t * min(1.0, 0.25 + h / (0.5 * wide))
            verts += [p + out * h * math.cos(TAU * s / sides) + Vector((0, 0, z * math.sin(TAU * s / sides))) for s in range(sides)]
        for i in range(n):
            faces += [(i * sides + s, i * sides + (s + 1) % sides, (i + 1) * sides + (s + 1) % sides, (i + 1) * sides + s) for s in range(sides)]
        faces += [tuple(range(sides)), tuple(reversed(range(n * sides, (n + 1) * sides)))]
        self.put(verts, faces, mat, M=M, ang=60, **kw)

    def eye(self, M, r, mat="Trim_Abyssal", lidded=0.62):
        """An eye that looks along +Z of M, its long side along Y."""
        self.ball((r * 1.7, r * 2.0, r * 1.2), M=M, seg=20, rows=14, mat="Heart_" + self.grade, sh=lambda p: 1.0)
        self.ball((r * 1.25, r * 0.34, r * 0.4), M=M @ T(0, 0, r * 0.50), seg=14, rows=8, mat="Slate", sh=0.06)
        for s in (-1, 1):
            def brow(u, v, s=s):
                a = lerp(-1.0, 1.0, u)
                y = a * r * 1.42
                x = s * r * lerp(lidded, 1.18, v) * math.sqrt(max(0.0, 1 - a * a)) + s * 0.02 * r
                z = r * (0.72 - 0.62 * v ** 1.6) * (1 - 0.5 * a * a) - r * 0.05
                return (x, y, z)
            self.sheet(brow, 14, 5, t=r * 0.16, M=M, mat=mat)
            for i in range(5):
                a = lerp(-0.72, 0.72, i / 4)
                p = Vector((s * r * 1.02 * math.sqrt(1 - a * a), a * r * 1.36, r * 0.12))
                self.tongue([p, p + Vector((s * r * 0.30, a * r * 0.1, r * 0.20)), p + Vector((s * r * 0.44, a * r * 0.22, r * 0.52))], (r * 0.13, r * 0.09, r * 0.02), 0.8, mat, M=M)

    def vial(self, M, r, h, mat="Brass"):
        """Glass tube along Z with light in it, between two caps."""
        self.lathe([(0, 0), (r * 1.25, 0), (r * 1.25, h * 0.14), (r * 0.9, h * 0.18)], 12, M=M, mat=mat)
        self.lathe([(r * 0.9, h * 0.82), (r * 1.25, h * 0.86), (r * 1.25, h), (0, h)], 12, M=M, mat=mat)
        self.lathe([(r * 0.95, h * 0.12), (r, h * 0.3), (r, h * 0.7), (r * 0.95, h * 0.88)], 12, M=M, mat="Heart_" + self.grade, sh=lambda p: 0.8)
        if self.hi:
            for i in range(3):
                self.sweep([polar(r * 1.12, 120 * i, h * 0.1), polar(r * 1.12, 120 * i, h * 0.9)], r * 0.13, 6, M=M, mat=mat)

    def dial(self, M, r, needle=40.0, rim="Brass"):
        """A pressure gauge that looks along +Z of M."""
        self.lathe([(r * 0.84, 0), (r, 0), (r * 1.02, r * 0.28), (r * 0.94, r * 0.38), (r * 0.84, r * 0.34)], 20, closed=True, M=M, mat=rim)
        self.lathe([(0, r * 0.16), (r * 0.85, r * 0.16)][::-1], 20, M=M, mat="Paper", sh=1.0)
        self.ticks(r * 0.68, 11, (r * 0.14, r * 0.05, r * 0.05), r * 0.18, -120, 150, long_every=5, M=M, mat="Slate", sh=0.3)
        self.box((r * 0.78, r * 0.08, r * 0.06), (r * 0.24, 0, r * 0.24), c=0, M=M @ RZ(needle), mat="Heart_" + self.grade)
        self.lathe([(r * 0.1, r * 0.16), (r * 0.1, r * 0.3), (0, r * 0.32)], 10, M=M, mat=rim)

    def tag(self, at, size, mat="Paper", turn=0.0):
        """A written slip that hangs from at, with a seal."""
        m = T(*at) @ RZ(turn)
        self.sheet(lambda u, v: ((u - 0.5) * size * 0.62, size * 0.10 * math.sin(v * 4.2), -size * 1.25 * v), 3, 7, t=max(0.35, size * 0.035), M=m, mat=mat)
        self.lathe([(0, -0.2), (size * 0.2, 0), (size * 0.17, size * 0.08), (0, size * 0.09)], 12, M=m @ T(0, -size * 0.02, -size * 0.92) @ RX(90), mat="Heart_" + self.grade)


# ---------------------------------------------------------------- What each grade adds to a weapon
# The same language on all of them, so that the shape alone tells the grade from above:
#   Plain    mended with rope, plates and nails       Etched   leaves of green copper, one thin line of light
#   Gilded   scrolls and cogs of gold                 Moonlit  a silver moon and violet crystals
#   Storied  flames of bronze, chains, written slips  Matched  tilted rings, tubes of blue water
#   Abyssal  black thorns and an eye

def shaft_of(k, M, z0, z1, r):
    """Ornament along a round shaft on the Z axis of M, between z0 and z1."""
    g, h = k.grade, z1 - z0
    trim, heart = "Trim_" + g, "Heart_" + g
    spin = lambda turns, rr, n, a0=0.0: [polar(rr, a0 + 360 * turns * i / n, z0 + h * i / n) for i in range(n + 1)]
    turns = h / (r * 9)
    if g == "Plain":
        k.rope(spin_path(r * 1.12, z0 + h * 0.08, z0 + h * 0.36, r * 0.62), r * 0.30, M=M)
        k.plate([(-h * 0.13, -r * 0.8), (h * 0.13, -r * 0.8), (h * 0.13, r * 0.8), (-h * 0.13, r * 0.8)], r * 0.5, c=r * 0.12, M=M @ T(r * 0.88, 0, z0 + h * 0.68) @ RY(90), mat=trim)
        for s in (-1, 1):
            k.rivet(M @ Vector((r * 1.12, 0, z0 + h * (0.68 + 0.085 * s))), M.to_3x3() @ Vector((1, 0, 0)), r * 0.26, mat="Steel")
        for z in (0.55, 0.81):
            k.lathe([(r * 0.9, -r * 0.35), (r * 1.18, -r * 0.3), (r * 1.18, r * 0.3), (r * 0.9, r * 0.35)], 12, M=M @ T(0, 0, z0 + h * z), mat=trim, closed=True)
    elif g == "Etched":
        n = int(24 * max(1, turns))
        kc.Kit.sweep(k, spin(turns, r * 1.04, n), r * 0.17, 6 if k.hi else 4, M=M, mat=heart)
        for z in (0.0, 1.0):
            k.lathe([(r * 0.9, -r * 0.7), (r * 1.35, -r * 0.5), (r * 1.2, 0), (r * 1.35, r * 0.5), (r * 0.9, r * 0.7)], 14, M=M @ T(0, 0, z0 + h * z), mat=trim)
    elif g == "Gilded":
        n = int(26 * max(1, turns))
        for a in (0, 180):
            kc.Kit.sweep(k, spin(turns, r * 1.08, n, a), r * 0.30, 7 if k.hi else 4, M=M, mat=trim)
        for z in (0.0, 0.5, 1.0):
            k.lathe([(r * 0.9, -r * 0.8), (r * 1.45, -r * 0.65), (r * 1.65, 0), (r * 1.45, r * 0.65), (r * 0.9, r * 0.8)], 16, M=M @ T(0, 0, z0 + h * z), mat=trim)
            for i in range(10 if k.hi else 5):
                k.ball(r * 0.42, (M @ T(0, 0, z0 + h * z)) @ Vector(polar(r * 1.62, 360 * i / (10 if k.hi else 5))), 8, 5, mat=trim)
    elif g == "Moonlit":
        for i in range(3):
            m = M @ RZ(120 * i) @ T(r * 1.05, 0, z0 + h * (0.12 + 0.12 * i))
            k.crystal(m @ RY(7), r * 0.52, h * 0.52)
        for z in (0.06, 0.56, 0.98):
            k.lathe([(r * 0.9, -r * 0.5), (r * 1.7, -r * 0.32), (r * 1.7, r * 0.32), (r * 0.9, r * 0.5)], 14, M=M @ T(0, 0, z0 + h * z), mat=trim)
    elif g == "Storied":
        n = int(12 * max(1, turns))
        k.chain([M @ Vector(p) for p in spin(turns * 0.9, r * 1.35, n)], r * 0.55, mat=trim)
        for z in (0.0, 1.0):
            k.lathe([(r * 0.9, -r * 0.9), (r * 1.5, -r * 0.7), (r * 1.3, 0), (r * 1.5, r * 0.7), (r * 0.9, r * 0.9)], 14, M=M @ T(0, 0, z0 + h * z), mat=trim)
            k.torus(r * 1.32, r * 0.16, M=M @ T(0, 0, z0 + h * z), mat=heart, seg=16)
    elif g == "Matched":
        for i in range(2):
            k.vial(M @ RZ(180 * i + 45) @ T(r * 1.35, 0, z0 + h * 0.08), r * 0.42, h * 0.84, mat=trim)
        for z in (0.0, 0.5, 1.0):
            k.lathe([(r * 0.9, -r * 0.55), (r * 2.0, -r * 0.4), (r * 2.1, 0), (r * 2.0, r * 0.4), (r * 0.9, r * 0.55)], 16, M=M @ T(0, 0, z0 + h * z), mat=trim)
    elif g == "Abyssal":
        n = int(16 * max(1, turns))
        for a in (0, 130):
            k.sweep([Vector(p) * 1.0 for p in spin(turns * 0.8, r * 1.12, n, a)], [r * 0.52, r * 0.42, r * 0.3], 7, M=M, mat=trim)
        kc.Kit.sweep(k, spin(turns * 0.8, r * 1.10, n, 245), r * 0.20, 5, M=M, mat=heart)
        count = max(4, int(h / (r * 2.1)))
        for i in range(count):
            a, z = 130 * i, z0 + h * (i + 0.5) / count
            k.tongue([polar(r * 0.9, a, z), polar(r * 2.0, a + 8, z + r * 0.7), polar(r * 2.7, a + 20, z + r * 2.2)], (r * 0.42, r * 0.26, r * 0.04), 0.8, trim, M=M)


def spin_path(r, z0, z1, pitch):
    n = max(8, int((z1 - z0) / pitch * 9))
    return [polar(r, 40 * i, lerp(z0, z1, i / n)) for i in range(n + 1)]


def pommel_of(k, M, r):
    """The foot of a shaft: M looks along +Z, away from the hand."""
    g = k.grade
    trim, heart = "Trim_" + g, "Heart_" + g
    if g == "Plain":
        k.lathe([(r * 0.8, -r), (r * 1.3, -r * 0.7), (r * 1.3, r * 0.3), (0, r * 0.5)], 8, M=M, mat=trim)
    elif g == "Etched":
        k.lathe([(r * 0.8, -r), (r * 1.4, -r * 0.4), (r * 0.9, r * 0.8), (0, r * 1.9)], 14, M=M, mat=trim)
        k.torus(r * 1.32, r * 0.13, (0, 0, -r * 0.4), 16, 6, M=M, mat=heart)
    elif g == "Gilded":
        k.lathe([(r * 0.8, -r), (r * 1.5, -r * 0.7), (r * 1.1, 0), (r * 1.6, r * 0.8), (r * 0.9, r * 1.7), (0, r * 2.0)], 18, M=M, mat=trim)
        k.gear(r * 2.1, 12, r * 0.6, hole=0.5, spokes=0, M=M @ T(0, 0, r * 0.1), mat=trim)
    elif g == "Moonlit":
        k.lathe([(r * 0.8, -r), (r * 1.5, -r * 0.6), (r * 1.2, 0), (0, r * 0.4)], 14, M=M, mat=trim)
        k.crystal(M, r * 1.0, r * 3.2)
        for i in range(3):
            k.tongue([polar(r * 1.3, 120 * i, -r * 0.4), polar(r * 1.6, 120 * i, r * 0.8), polar(r * 0.95, 120 * i, r * 1.9)], (r * 0.3, r * 0.24, r * 0.05), 0.7, trim, M=M)
    elif g == "Storied":
        k.lathe([(r * 0.8, -r), (r * 1.6, -r * 0.5), (r * 1.5, r * 0.6), (0, r * 1.3)], 14, M=M, mat=trim)
        for i in range(5):
            k.tongue([polar(r * 1.4, 72 * i, -r * 0.2), polar(r * 2.1, 72 * i + 14, r * 0.9), polar(r * 1.4, 72 * i + 34, r * 2.6)], (r * 0.5, r * 0.4, r * 0.05), 0.4, trim, M=M)
        k.ball(r * 1.5, M=M @ T(0, 0, r * 1.2), seg=12, rows=8, mat=heart)
    elif g == "Matched":
        k.lathe([(r * 0.8, -r), (r * 1.6, -r * 0.6), (r * 1.6, -r * 0.1), (0, 0)], 16, M=M, mat=trim)
        k.ball(r * 2.2, M=M @ T(0, 0, r * 1.1), seg=14, rows=10, mat=heart)
        for a in (0, 90):
            k.torus(r * 1.3, r * 0.2, M=M @ T(0, 0, r * 1.1) @ RZ(a) @ RX(90), seg=20, sides=6, mat=trim)
    elif g == "Abyssal":
        k.lathe([(r * 0.8, -r), (r * 1.6, -r * 0.7), (r * 1.3, 0), (0, r * 0.6)], 14, M=M, mat=trim)
        for i in range(4):
            k.tongue([polar(r * 1.2, 90 * i, -r * 0.4), polar(r * 2.3, 90 * i + 6, r * 0.8), polar(r * 1.6, 90 * i + 14, r * 2.8), polar(r * 0.3, 90 * i, r * 4.0)],
                     (r * 0.55, r * 0.48, r * 0.3, r * 0.05), 0.7, trim, M=M)
        k.ball(r * 1.6, M=M @ T(0, 0, r * 1.5), seg=14, rows=10, mat=heart)


def crest_of(k, M, r, h, n=3, big=1.0, moon=None, open_=0.0):
    """The large ornament of a head whose middle is the origin of M: r its radius, h half its height along Z (Z looks away from the hand).
    n ornaments stand round it, the first towards +X. big scales how far they reach out. moon: frame of the crescent, if not the plane XZ.
    open_: degrees round +X and -X that stay free, for heads that strike there."""
    g = k.grade
    trim, heart = "Trim_" + g, "Heart_" + g
    if open_:                                                # only on the two sides, along Y
        around = [90.0, 270.0] if n < 4 else [90 - open_ / 2, 90 + open_ / 2, 270 - open_ / 2, 270 + open_ / 2]
    else:
        around = [360 * i / n for i in range(n)]
    b = big * r
    if g == "Plain":
        k.lathe([(r * 0.96, -h * 0.12), (r * 1.06, -h * 0.10), (r * 1.06, h * 0.10), (r * 0.96, h * 0.12)], 20, M=M @ T(0, 0, -h * 0.7), mat=trim, closed=True) if not open_ else None
    elif g == "Etched":
        for a in around:                                     # leaves that lie along the head and curl off at the tip
            for s in (-1, 1):
                k.tongue([polar(r * 0.75, a + 6 * s, -h * 0.9), polar(r * 1.0 + b * 0.16, a + 16 * s, -h * 0.25), polar(r + b * 0.38, a + 14 * s, h * 0.55), polar(r + b * 0.62, a + 6 * s, h * 0.95)],
                         (b * 0.05, b * 0.20, b * 0.16, b * 0.02), 0.28, trim, M=M, up=polar(1, a + 90))
            kc.Kit.sweep(k, curve([polar(r * 0.80, a, -h * 0.9), polar(r * 1.0 + b * 0.24, a, -h * 0.2), polar(r + b * 0.46, a, h * 0.6)], 12 if k.hi else 6), b * 0.045, 6, M=M, mat=heart)
    elif g == "Gilded":
        for a in around:
            m = M @ RZ(a) @ T(r * 0.92, 0, -h * 0.1) @ RX(90)
            k.volute(m, b * 0.62, 1.3, 0.13, trim, stem=0.95)
            k.volute(m @ T(0, h * 0.55, 0) @ SC(0.7, 0.7, 0.7), b * 0.6, 1.2, 0.14, trim, stem=0.6)
            k.gear(b * 0.25, 10, b * 0.12, hole=0.4, spokes=0, M=m @ T(b * 0.36, -b * 0.02, 0), mat=trim)
            k.ball(b * 0.17, M=m @ T(b * 0.36, -b * 0.02, 0), seg=10, rows=7, mat=heart)
    elif g == "Moonlit":
        m = moon if moon is not None else M @ RX(90) @ RZ(90)
        R = b * 1.62
        for turn in (0, 90):                                 # two moons that cross, so that one of them always shows its face
            f = m @ RX(turn)
            z = 1.0 if turn == 0 else 0.92
            k.crescent(f @ T(-R * 0.10, 0, 0), R * z, R * 0.40, max(1.2, b * 0.24), trim, gape=48)
            k.crescent(f @ T(-R * 0.10, 0, 0), R * z * 0.985, R * 0.09, max(1.6, b * 0.30), heart, gape=74)
        for i, a in enumerate((128, 180, 232)):
            k.crystal(m @ RZ(a) @ T(R * 0.98, 0, 0) @ RY(90), b * (0.12 if i != 1 else 0.16), b * (0.62 if i != 1 else 0.9))
    elif g == "Storied":
        for i, a in enumerate(around):
            for s, tall in ((0, 1.0), (-1, 0.62), (1, 0.62)):
                q = a + s * 20
                k.tongue([polar(r * 0.80, q, -h * 0.7), polar(r + b * 0.42, q + s * 6, -h * 0.05), polar(r + b * 0.26, q + s * 8, h * 0.75 * tall), polar(r + b * 0.62, q + s * 9, h * 0.95 + b * 0.72 * tall)],
                         (b * 0.18, b * 0.27, b * 0.17, b * 0.02), 0.34, trim, M=M, up=polar(1, q + 90))
            kc.Kit.sweep(k, curve([polar(r * 1.0 + b * 0.16, a, -h * 0.5), polar(r + b * 0.58, a, 0), polar(r + b * 0.38, a, h * 0.7), polar(r + b * 0.64, a, h * 0.9 + b * 0.5)], 14 if k.hi else 7),
                         lambda t: b * 0.075 * (1 - 0.7 * t), 6, M=M, mat=heart)
    elif g == "Matched":
        for i, (tx, ty) in enumerate(((24, 0), (-24, 14))):
            R = (r + b * 0.42) * (1 - 0.08 * i)
            turn = (moon if open_ and moon is not None else M) @ RX(tx) @ RY(ty)
            k.lathe([(R - b * 0.11, -b * 0.08), (R, -b * 0.10), (R + b * 0.03, 0), (R, b * 0.10), (R - b * 0.11, b * 0.08)], 36, M=turn, mat=trim, closed=True)
            k.torus(R + b * 0.03, b * 0.045, M=turn, seg=36, sides=5, mat=heart)
            for j in range(4):
                k.ball(b * 0.24, turn @ Vector(polar(R - b * 0.02, 90 * j + 45 * i)), 10, 7, mat=trim)
        for a in around:                                     # breaking waves
            m = M @ RZ(a) @ T(r + b * 0.40, 0, 0) @ RX(90)
            k.volute(m @ SC(1, 1, 1.6), b * 0.52, 0.95, 0.19, trim, stem=0.5)
    elif g == "Abyssal":
        for i, a in enumerate(around):
            for s in (-1, 1):
                q = a + 17 * s
                k.tongue([polar(r * 0.7, q, -h * 1.0), polar(r + b * 0.62, q + s * 5, -h * 0.45), polar(r + b * 0.86, q + s * 3, h * 0.55), polar(r + b * 0.34, q - s * 4, h * 0.95 + b * 0.86)],
                         (b * 0.17, b * 0.20, b * 0.15, b * 0.02), 0.62, trim, M=M, up=polar(1, q + 90))
                for t in (0.3, 0.62):
                    p = Vector(polar(r + b * lerp(0.62, 0.9, t), q + s * 4, lerp(-h * 0.4, h * 0.6, t)))
                    o = Vector(polar(1, q + s * 40))
                    k.tongue([p, p + o * b * 0.22 + Vector((0, 0, -b * 0.03)), p + o * b * 0.40 + Vector((0, 0, b * 0.18))], (b * 0.09, b * 0.06, b * 0.01), 0.8, trim, M=M)
            kc.Kit.sweep(k, curve([polar(r * 0.95, a, -h * 0.8), polar(r + b * 0.24, a, -h * 0.1), polar(r + b * 0.16, a, h * 0.8)], 10 if k.hi else 5), b * 0.055, 6, M=M, mat=heart)


def sign_of(k, M, r):
    """The emblem of a grade: a boss of radius r that looks along +Z of M. The camera looks from above, so heads carry it on top."""
    g = k.grade
    trim, heart = "Trim_" + g, "Heart_" + g
    if g == "Plain":                                         # a patch, hammered on
        for a in (8, 98):
            k.box((r * 1.9, r * 0.62, r * 0.16), M=M @ RZ(a), c=r * 0.05, mat=trim)
            for x in (-0.72, 0.72):
                k.rivet(M @ RZ(a) @ Vector((r * x, 0, r * 0.08)), M.to_3x3() @ Vector((0, 0, 1)), r * 0.16, mat="Steel")
        k.bolt(M @ Vector((0, 0, r * 0.12)), M.to_3x3() @ Vector((0, 0, 1)), r * 0.26)
        return
    k.lathe([(r * 0.70, 0), (r, 0), (r * 1.03, r * 0.10), (r * 0.94, r * 0.20), (r * 0.80, r * 0.17)], 36, closed=True, M=M, mat=trim)
    k.lathe([(0, r * 0.06), (r * 0.82, r * 0.06)][::-1], 24, M=M, mat="Slate", sh=0.4)
    if g == "Etched":
        for i in range(6):
            k.tongue([polar(r * 0.16, 60 * i, r * 0.12), polar(r * 0.55, 60 * i + 6, r * 0.34), polar(r * 1.10, 60 * i + 14, r * 0.26)], (r * 0.08, r * 0.24, r * 0.02), 0.3, trim, M=M, up=(0, 0, 1))
            kc.Kit.sweep(k, [polar(r * 0.2, 60 * i + 1, r * 0.22), polar(r * 0.55, 60 * i + 6, r * 0.42), polar(r * 0.95, 60 * i + 12, r * 0.33)], r * 0.035, 6, M=M, mat=heart)
        k.ball(r * 0.46, M=M @ T(0, 0, r * 0.2), seg=14, rows=9, mat=heart)
    elif g == "Gilded":
        k.gear(r * 1.22, 20, r * 0.16, hole=0.62, spokes=0, M=M @ T(0, 0, r * 0.04), mat=trim)
        for i in range(8):
            k.tongue([polar(r * 0.38, 45 * i, r * 0.18), polar(r * 0.62, 45 * i, r * 0.27), polar(r * 0.90, 45 * i, r * 0.17)], (r * 0.12, r * 0.09, r * 0.02), 0.5, trim, M=M, up=(0, 0, 1))
        k.ball((r * 0.76, r * 0.76, r * 0.5), M=M @ T(0, 0, r * 0.12), seg=18, rows=10, mat=heart)
    elif g == "Moonlit":
        k.crescent(M @ T(r * 0.04, 0, r * 0.24), r * 1.12, r * 0.52, r * 0.34, trim, gape=50)
        k.ball((r * 0.66, r * 0.66, r * 0.46), M=M @ T(r * 0.26, 0, r * 0.16), seg=18, rows=10, mat=heart)
    elif g == "Storied":
        for i in range(8):
            f = 1.0 if i % 2 == 0 else 0.76
            k.tongue([polar(r * 0.26, 45 * i, r * 0.12), polar(r * 0.60, 45 * i + 10, r * 0.40), polar(r * 0.86, 45 * i - 2, r * 0.38), polar(r * 1.32 * f, 45 * i + 14, r * 0.52)],
                     (r * 0.10, r * 0.20, r * 0.13, r * 0.02), 0.34, trim, M=M, up=(0, 0, 1))
        k.ball((r * 0.80, r * 0.80, r * 0.52), M=M @ T(0, 0, r * 0.16), seg=16, rows=10, mat=heart)
        k.torus(r * 0.40, r * 0.06, (0, 0, r * 0.24), 22, 6, M=M, mat="Steel")
    elif g == "Matched":
        k.ball((r * 1.5, r * 1.5, r * 0.6), M=M @ T(0, 0, r * 0.06), seg=24, rows=12, mat=heart, sh=lambda p: 0.62 + 0.42 * wob(p, r * 0.45, 4))
        k.lathe([(r * 0.70, r * 0.12), (r * 0.92, r * 0.14), (r * 0.90, r * 0.36), (r * 0.70, r * 0.30)], 32, closed=True, M=M, mat=trim)
        for i in range(6):
            k.bolt(M @ Vector(polar(r * 0.94, 60 * i, r * 0.18)), M.to_3x3() @ Vector((0, 0, 1)), r * 0.13)
        k.sweep([polar(r * 0.82 * math.cos(math.pi * i / 8), 30, r * (0.2 + 0.26 * math.sin(math.pi * i / 8))) for i in range(9)], r * 0.06, 7, M=M, mat=trim)
    elif g == "Abyssal":
        k.eye(M @ T(0, 0, r * 0.05), r * 0.70)


def inlay_of(k, M, shape, turns_=6, thick=0.45):
    """What a grade engraves into a round surface: shape is a list of (radius, z) from one rim to the other, M its frame."""
    g = k.grade
    trim, heart = "Trim_" + g, "Heart_" + g
    long_ = [0.0]
    for a, b in zip(shape, shape[1:]):
        long_.append(long_[-1] + math.dist(a, b))

    def on(deg, v, lift=0.15):
        d = max(0.0, min(1.0, v)) * long_[-1]
        i = next(q for q in range(len(shape) - 1) if long_[q + 1] >= d - 1e-6)
        f = (d - long_[i]) / max(1e-6, long_[i + 1] - long_[i])
        return M @ Vector(polar(lerp(shape[i][0], shape[i + 1][0], f) + lift, deg, lerp(shape[i][1], shape[i + 1][1], f)))
    line = lambda pts, w, mat: kc.Kit.sweep(k, [on(*q) for q in pts], w, 7 if k.hi else 4, mat=mat)
    n, m = turns_, (12 if k.hi else 5)
    ripple = lambda f0, amp, mid, w, mat, count: line([(360 * i / (count * m), mid + amp * math.sin(TAU * i / m + f0)) for i in range(count * m + 1)], w, mat)
    if g == "Plain":                                         # dents and a seam
        for i in range(n):
            a = 360 * i / n + 11
            line([(a, 0.1), (a + 3, 0.5), (a + 1, 0.9)], thick * 0.5, "Slate")
            p, q = on(a + 9, 0.25), on(a + 9, 0.75)
            for at in (p, q):
                k.rivet(at, at - M @ Vector((0, 0, (M.inverted() @ at).z)), thick * 1.5, mat="Steel")
    elif g == "Etched":
        ripple(0, 0.30, 0.5, thick, heart, n)
        ripple(math.pi, 0.30, 0.5, thick, heart, n)
        for v in (0.06, 0.94):
            line([(6 * i, v) for i in range(61)], thick * 0.8, trim)
    elif g == "Gilded":
        for v in (0.08, 0.92):
            count = 46 if k.hi else 20
            for i in range(count):
                k.ball(thick * 2.6, tuple(on(360 * i / count, v, 0.1)), 8, 6, mat=trim)
        ripple(0, 0.24, 0.5, thick * 0.9, heart, n)
        for i in range(n):                                   # a scroll in every bend
            for s in (0, 1):
                a0, v0 = 360 * (i + 0.25 + 0.5 * s) / n, 0.5 + (0.02 if s else -0.02)
                sgn = 1 if s else -1
                w = 360 / n * 0.17
                line([(a0 + w * (1 - t / 16) * math.cos(t * 0.62), v0 - sgn * 0.02 + 0.17 * (1 - t / 16) * math.sin(t * 0.62) * sgn) for t in range(15)], thick * 0.8, trim)
    elif g == "Moonlit":
        for v in (0.08, 0.92):
            line([(6 * i, v) for i in range(61)], thick * 0.9, trim)
        for i in range(n):
            a = 360 * i / n
            c, e = on(a, 0.5), on(a, 0.5, 2.0)
            out = (e - c).normalized()
            size = long_[-1] * (0.32 if i % 2 == 0 else 0.20)
            if i % 2 == 0:
                k.crescent(aim(out, c) @ RZ(40), size, size * 0.62, thick * 3.0, trim, gape=54)
                k.ball((size * 0.8, size * 0.8, thick * 2.4), M=aim(out, c) @ RZ(40) @ T(size * 0.25, 0, 0), seg=14, rows=8, mat=heart)
            else:
                for q in (0, 45):
                    for t in (0, 90):
                        k.box((size * (3.0 if q == 0 else 1.7), size * 0.34, thick * 1.6), M=aim(out, c) @ RZ(q + t), c=0, mat=heart)
    elif g == "Storied":                                     # a line of writing, and a fire that licks along both rims
        for i in range(n * 2):
            a, w = 180 * i / n, 180 / n
            for lo, sgn in ((0.05, 1), (0.95, -1)):
                line([(a, lo), (a + w * 0.30, lo + sgn * 0.13), (a + w * 0.20, lo + sgn * 0.21), (a + w * 0.62, lo + sgn * 0.33), (a + w * 0.60, lo + sgn * 0.12), (a + w, lo)], thick * 0.75, trim)
            for j in range(3):
                b = a + w * (0.2 + 0.3 * j)
                top = k.rng.choice((0.60, 0.57, 0.62))
                line([(b, 0.40), (b, top)], thick * 0.7, heart)
                line([(b, k.rng.choice((0.42, 0.50, 0.58))), (b + w * 0.17, k.rng.choice((0.44, 0.52, 0.58)))], thick * 0.6, heart)
    elif g == "Matched":
        for v, f0 in ((0.30, 0.0), (0.50, 0.9), (0.70, 1.8)):
            ripple(f0, 0.10, v, thick * (0.9 if v == 0.5 else 0.6), heart if v == 0.5 else trim, n)
        for i in range(n * 3):
            for v in (0.07, 0.93):
                p = on(120 * i / n, v, 0.0)
                k.rivet(p, on(120 * i / n, v, 1.0) - p, thick * 1.6, mat="Steel")
    elif g == "Abyssal":                                     # cracks with light in them, scales between
        for i in range(n):
            a, w = 360 * i / n, 360 / n
            zig = [(a + w * (0.5 + 0.30 * math.sin(5.1 * i + 2.7 * j)), j / 7) for j in range(8)]
            line(zig, lambda t: thick * (0.4 + 1.3 * math.sin(math.pi * t)), heart)
            for j in (2, 4, 5):
                q = zig[j]
                line([q, (q[0] + w * 0.22 * (1 if j % 2 else -1), q[1] + 0.05), (q[0] + w * 0.36 * (1 if j % 2 else -1), q[1] + 0.16)], lambda t: thick * 0.9 * (1 - 0.8 * t), heart)
            for j in range(4):
                p, o = on(a, 0.14 + 0.24 * j, 0.0), on(a, 0.14 + 0.24 * j, 1.0)
                d = (o - p).normalized()
                along = (on(a, 0.2 + 0.24 * j, 0.0) - p).normalized()
                k.tongue([p - along * thick * 2, p + d * thick * 2.4 + along * thick * 2, p + d * thick * 4.6 + along * thick * 7], (thick * 2.2, thick * 1.8, thick * 0.2), 0.5, trim)


# ---------------------------------------------------------------- Weapons

I4 = Matrix.Identity(4)
X_AXIS = RY(90)                                                # +Z of the frame looks along +X

# Swaps that make the body of a weapon fit its grade. Everything not named stays as it was.
BODY = {
    "Plain": {},
    "Etched": {"Teal": "Heart_Etched", "Glass": "Heart_Etched"},
    "Gilded": {"Glass": "Heart_Gilded", "Steel": "Trim_Gilded", "Linen": "Trim_Gilded", "Teal": "Heart_Gilded"},
    "Moonlit": {"Glass": "Heart_Moonlit", "Wood": "Starstone", "Brass": "Starstone", "Linen": "Trim_Moonlit", "Teal": "Heart_Moonlit", "Bone": "Trim_Moonlit"},
    "Storied": {"Glass": "Heart_Storied", "Teal": "Heart_Storied", "Linen": "Leather"},
    "Matched": {"Glass": "Heart_Matched", "Wood": "Steel", "Teal": "Heart_Matched", "Linen": "Trim_Matched", "Bone": "Trim_Matched"},
    "Abyssal": {"Glass": "Heart_Abyssal", "Wood": "Basalt", "Steel": "Trim_Abyssal", "Teal": "Heart_Abyssal", "Leather": "Basalt", "Linen": "Heart_Abyssal", "Bone": "Bone", "Cloth": "Basalt", "Shell": "Heart_Abyssal"},
}


def body_swap(grade, main="Brass"):
    swap = dict({"Brass": "Trim_" + grade, "Amber": "Heart_" + grade}, **BODY[grade])
    if main == "Steel" and grade not in ("Plain", "Gilded", "Abyssal"):      # the body is steel and the fittings are brass: change places
        swap["Steel"], swap["Brass"] = "Trim_" + grade, "Starstone" if grade == "Moonlit" else "Steel"
    return swap


def old_builder(name):
    import kit_creatures
    import kit_world
    import kit_world2
    import kit_world3
    for module in (kit_world, kit_world2, kit_world3, kit_creatures):
        fn = getattr(module, name, None)
        if fn:
            return fn
    import make_people
    import people3_props
    return getattr(make_people, name, None) or getattr(people3_props, name)


def w_lampstaff(k):
    k.torus(9.2, 0.7, (0, 0, 48), 28, 7)
    for i in range(3):                                       # the cage stands on three little brackets
        k.sweep(curve([polar(3, 120 * i, 40), polar(9.4, 120 * i, 43), polar(9.6, 120 * i, 48)], 7), [1.0, 0.8, 0.7], 7)
        k.screw(polar(9.9, 120 * i, 48), polar(1, 120 * i), 0.9)
    k.gear(5.6, 14, 1.4, hole=0.5, spokes=0, M=T(0, 0, 36.6))
    k.lathe([(2.6, 26), (3.6, 27), (3.6, 33), (2.6, 34)], 14, mat="Steel")
    k.sweep([(3.4, 0, 30), (6.4, 0, 30), (6.4, 0, 33)], 0.7, 7, mat="Steel")
    k.ball(2.0, (6.4, 0, 33.6), 9, 6)
    shaft_of(k, I4, 12, 25, 2.6)
    shaft_of(k, I4, -66, -30, 2.5)
    crest_of(k, T(0, 0, 59), 12.6, 13, 3, 0.92)
    pommel_of(k, T(0, 0, -83) @ RX(180), 2.7)


def w_brassrod(k):
    k.torus(4.4, 0.45, (0, 0, 26), 20, 6)
    k.gear(3.6, 12, 0.9, hole=0.5, spokes=0, M=T(0, 0, 21.5))
    for i in range(3):
        k.ball(1.1, polar(5.5, 120 * i + 60, 33), 8, 5)
    shaft_of(k, I4, 3, 19, 1.9)
    crest_of(k, T(0, 0, 32.5), 5.6, 9, 3, 1.15)
    pommel_of(k, T(0, 0, -44) @ RX(180), 2.4)


def w_fork(k):
    for s in (-1, 1):
        k.bolt((2.9, s * 5.4, 9), (1, 0, 0), 1.2)
        k.bolt((-2.9, s * 5.4, 9), (-1, 0, 0), 1.2)
        k.lathe([(2.6, 0), (3.2, 0.5), (3.2, 2.5), (2.6, 3)], 14, M=T(0, s * 10, 50), mat="Steel", closed=True)
        k.sweep([(0, s * 10, 53), (0, s * 10, 58.5)], [1.4, 1.0, 0.3], 8, mat="Steel")
        k.ball(2.6, (0, s * 10, 54.6), 10, 7, mat="Amber")
    k.dial(T(2.6, 0, 6) @ X_AXIS, 3.0, 60)
    k.sweep(curve([(0, -8.6, 38), (0, 0, 33), (0, 8.6, 38)], 9), 0.42, 5, mat="Amber")
    shaft_of(k, I4, -20, -10, 3.0)
    crest_of(k, T(0, 0, 4), 6.4, 9, 2, 1.25, open_=40, moon=T(0, 0, 14) @ RZ(90) @ RX(90) @ RZ(90))
    for s in (-1, 1):
        if k.grade not in ("Plain", "Moonlit"):
            crest_of(k, T(0, s * 10.6, 38) @ RZ(90 * s), 2.2, 9, 1, 2.0)
    for s in (-1, 1):
        sign_of(k, T(s * 3.4, 0, 27) @ RY(90 * s), 5.0)
        for z in (30, 36, 42, 48):
            k.torus(3.0, 0.5, (0, s * 10.4, z), 16, 6)
    pommel_of(k, T(0, 0, -54) @ RX(180), 3.4)


def w_maul(k):
    A = T(0, 0, 63) @ X_AXIS
    for s in (-1, 1):                                        # struck faces: a ring of bolts and rayed grooves
        F = A @ (I4 if s > 0 else RX(180)) @ T(0, 0, 23)
        k.lathe([(12.4, -0.6), (12.4, 0.9), (10.6, 1.5), (10, 0.9), (10, -0.6)], 32, M=F, closed=True, mat="Steel")
        k.lathe([(4.2, -0.6), (4.2, 1.6), (2.6, 2.3), (0, 2.4)], 20, M=F, mat="Steel")
        for i in range(8):
            k.bolt(F @ Vector(polar(8.2, 45 * i, 0.1)), F.to_3x3() @ Vector((0, 0, 1)), 1.0)
        for i in range(12):
            k.box((1.1, 1.1, 5), M=A @ RZ(30 * i) @ T(12.6, 0, s * 9), c=0.35)
        for z in (52, 74):                                   # lattice before the lamp slits
            k.box((5.4, 1.0, 0.8), (0, s * 14.8, z + (5 if z < 60 else -5)), c=0.2, mat="Steel")
        k.box((0.9, 1.0, 13), (0, s * 14.9, 63), c=0.2, mat="Steel")
    k.dial(T(5.4, 13.2, 52.5) @ RX(-90), 3.4, 20)
    k.sweep(curve([(5.4, 12.4, 49), (6.6, 11, 43), (3, 5, 38)], 9), 0.7, 7, mat="Steel")
    sign_of(k, T(0, 0, 85.4), 8.6)                           # seen from above: the grade first
    for a in (45, 135, 225, 315):
        k.sweep(curve([polar(7.4, a, 77), polar(9.4, a, 82), polar(8.4, a, 86)], 7), [1.3, 1.1, 0.8], 8)
    for s in (-1, 1):
        inlay_of(k, A @ (I4 if s > 0 else RX(180)), [(12.3, 7.6), (13.8, 11.4), (17.7, 14.2)], 8, 0.42)
        inlay_of(k, A @ (I4 if s > 0 else RX(180)), [(18.0, 17.8), (16.9, 20.6), (13.4, 23.0)], 10, 0.34)
    shaft_of(k, I4, 6, 32, 2.6)
    crest_of(k, T(0, 0, 63), 14.0, 20, 2, 1.15, open_=62, moon=T(0, 0, 66) @ RZ(90) @ RX(90) @ RZ(90) @ SC(1.0))
    pommel_of(k, T(0, 0, -84.5) @ RX(180), 3.2)


def w_anchor(k):
    for s in (-1, 1):
        for z in (58.6, 67.4):
            for x in (-5.4, 5.4):
                k.bolt((x, s * 5.6, z), (0, s, 0), 1.1)
        k.box((13, 1.2, 4), (0, s * 5.9, 63), c=0.4)
    k.chain(curve([(0, 1.6, -78), (5, 3, -72), (6, 1, -62), (3, -2.8, -56), (-2.8, -1, -54)], 12), 1.7)
    for x, z in ((17, 62.4), (28, 58.6)):                    # iron bands on the great fluke
        k.lathe([(4.9, -1.3), (5.7, -0.8), (5.7, 0.8), (4.9, 1.3)], 16, M=T(x, 0, z) @ RY(90 + (14 if x < 20 else 32)) @ SC(1, 0.66, 1), closed=True)
    for s in (-1, 1):
        sign_of(k, T(0, s * 6.4, 63) @ RX(-90 * s), 6.4)
    sign_of(k, T(0, 0, 70.4), 6.0)
    shaft_of(k, I4, 4, 20, 2.6)
    crest_of(k, T(0, 0, 64), 9.0, 13, 2, 1.18, open_=44, moon=T(4, 0, 58) @ RZ(90) @ RX(90) @ RZ(90))
    if k.grade in ("Etched", "Gilded", "Storied", "Abyssal", "Matched"):
        if k.grade != "Matched":
            crest_of(k, T(34, 0, 58) @ RY(122), 4.4, 9, 1, 1.5)
        kc.Kit.sweep(k, curve([(10, 0, 67.6), (24, 0, 66.4), (38, 0, 59)], 14), 0.8, 6, mat="Amber")
    pommel_of(k, T(0, 0, -76) @ RX(180), 3.0)


def w_bellhammer(k):
    B = T(-9, 0, 53) @ X_AXIS
    for i in range(16):
        k.rivet(B @ Vector(polar(21.4, 22.5 * i, 28.6)), B.to_3x3() @ Vector(polar(0.8, 22.5 * i, -0.45)), 1.0)
    for i in range(8):                                       # cast ribs on the shoulder of the bell
        k.sweep([B @ Vector(polar(r + 0.3, 45 * i + 22, z)) for r, z in ((11.4, -9), (13.2, -2), (14.0, 7))], [1.3, 1.0, 0.6], 7)
    for s in (-1, 1):
        for x in (-32, -24):
            k.bolt((x, s * 7.6, 58.4), (0, s, 0), 1.3)
            k.bolt((x, s * 7.6, 47.6), (0, s, 0), 1.3)
        k.gear(5.2, 12, 1.4, hole=0.35, spokes=4, M=T(-28, s * 8.2, 53) @ RX(90))
    k.sweep(curve([(-28, 0, 61), (-26, 0, 70), (-14, 0, 73), (-6, 0, 67)], 12), 1.3, 9, mat="Steel")
    inlay_of(k, B, [(13.6, 5), (14.9, 13.6), (17.6, 21)], 8, 0.42)
    inlay_of(k, B, [(18.8, 23.6), (21.2, 27.2)], 14, 0.30)
    for s in (-1, 1):
        sign_of(k, T(-37.6, s * 9.8, 53) @ RX(-90 * s), 6.0)
    sign_of(k, T(-28, 0, 61.9), 6.8)
    shaft_of(k, I4, 4, 22, 2.6)
    crest_of(k, T(-6, 0, 54), 13.4, 17, 2, 0.95, open_=60, moon=T(-14, 0, 58) @ RZ(90) @ RX(90) @ RZ(90))
    if k.grade in ("Gilded", "Storied", "Abyssal", "Etched"):   # the mouth gets a lip of its own
        lip = {"Gilded": 12, "Etched": 8, "Storied": 9, "Abyssal": 11}[k.grade]
        for i in range(lip):
            m = B @ RZ(360 * i / lip)
            if k.grade == "Gilded":
                k.ball(3.0, m @ Vector((23.6, 0, 32)), 10, 7)
            else:
                far = {"Etched": 4.0, "Storied": 6.5, "Abyssal": 9.0}[k.grade]
                k.tongue([(21.5, 0, 26), (24.6, 0, 31), (24.4 + far * 0.35, 0, 32 + far)], (2.0, 2.2, 0.2), 0.4, "Brass", M=m)
    pommel_of(k, T(0, 0, -76.5) @ RX(180), 3.2)


def w_bow(k):
    for s in (-1, 1):
        for z, x in ((17, 13.0), (27, 15.6)):
            k.lathe([(3.0, -1.3), (3.7, -0.8), (3.7, 0.8), (3.0, 1.3)], 14, M=T(x, 0, s * z) @ RY(s * (18 if z < 20 else 2)), closed=True)
        k.gear(4.4, 12, 1.2, hole=0.3, spokes=4, M=T(-3.2, 2.6, s * 63) @ RX(90))    # cams that wind the string
        k.gear(4.4, 12, 1.2, hole=0.3, spokes=4, M=T(-3.2, -2.6, s * 63) @ RX(90))
        k.lathe([(1.2, -4), (1.2, 4)], 10, M=T(-3.2, 0, s * 63) @ RX(90), mat="Steel")
        k.sweep([(-6.6, 0, s * 69.5), (-19.2, 0, s * 1.0)], 0.75, 6, mat="Amber" if k.grade != "Plain" else "Linen")
        g = k.grade
        for z, x, tilt, size in ((42, 12.6, -20, 1.0), (57, 4.4, -48, 0.8)):
            M = T(x, 0, s * z) @ RY((90 + tilt) if s > 0 else (90 - tilt)) @ RZ(0 if s > 0 else 180)
            fin_of(k, M, 14.0 * size, s)
        limb = curve([(9, 0, s * 9), (15.5, 0, s * 26), (12, 0, s * 47), (-3, 0, s * 64), (-7, 0, s * 71)], 30)
        if g != "Plain":                                     # light and metal run along both flanks of the limbs
            for y in (-1, 1):
                kc.Kit.sweep(k, [p + Vector((0, y * lerp(2.9, 1.5, i / 29), 0)) for i, p in enumerate(limb)], lambda t: lerp(0.62, 0.3, t), 6, mat="Heart_" + g)
        for i in range(3, 28, 4):
            d = (limb[i + 1] - limb[i - 1]).normalized()
            k.torus(lerp(3.1, 1.9, i / 29), 0.55, M=aim(d, limb[i]) @ SC(1, 1, 1.3), seg=18, sides=7, mat="Trim_" + g)
    for y in (-1, 1):
        sign_of(k, T(14.6, y * 4.7, -17.5) @ RX(-90 * y), 5.2)
    k.torus(1.7, 0.45, (12.8, 3.6, 5), 14, 6, M=I4)
    for z in (-6, -2, 2, 6):
        k.torus(2.6, 0.5, M=T(12.2, 0, z) @ SC(1, 1, 1), seg=14, sides=6, mat="Leather", sh=0.7)


def fin_of(k, M, size, side=1):
    """One ornament on the back of a limb or a blade: stands along +Z of M, leans to -X of M. size is its height."""
    g = k.grade
    trim, heart = "Trim_" + g, "Heart_" + g
    s = size
    if g == "Plain":
        k.rope([M @ Vector(p) for p in [(-s * 0.35 + 0.09 * s * i, 2.9 * math.cos(i * 1.9), -2.6 + 2.5 * math.sin(i * 1.9)) for i in range(9)]], 0.55, "Linen")
    elif g == "Etched":
        k.tongue([(s * 0.5, 0, -s * 0.2), (s * 0.2, 0, s * 0.28), (-s * 0.35, 0, s * 0.66), (-s * 0.95, 0, s * 0.82)], (s * 0.10, s * 0.26, s * 0.16, 0.1), 0.25, trim, M=M)
        kc.Kit.sweep(k, curve([(s * 0.4, 0, -s * 0.1), (s * 0.1, 0, s * 0.35), (-s * 0.5, 0, s * 0.70)], 8), s * 0.075, 6, M=M, mat=heart)
    elif g == "Gilded":
        k.volute(M @ RZ(180) @ RX(90), s * 0.72, 1.35, 0.13, trim, stem=0.4)
        k.ball(s * 0.2, M=M @ T(-s * 0.41, 0, 0), seg=10, rows=7, mat=heart)
    elif g == "Moonlit":
        k.crescent(M @ T(0, 0, s * 0.42) @ RX(90) @ RZ(120), s * 0.62, s * 0.24, 1.5, trim, gape=52)
        k.crystal(M @ T(0, 0, -s * 0.1) @ RY(-24), s * 0.13, s * 1.05)
    elif g == "Storied":
        for i, f in enumerate((1.0, 0.68)):
            k.tongue([(s * (0.5 - 0.5 * i), 0, -s * 0.2), (s * (0.3 - 0.5 * i), 0, s * 0.40 * f), (-s * (0.12 + 0.5 * i), 0, s * 0.55 * f), (-s * (0.45 + 0.55 * i), 0, s * 1.15 * f)],
                     (s * 0.14, s * 0.24, s * 0.14, 0.1), 0.3, trim, M=M)
        kc.Kit.sweep(k, curve([(s * 0.42, 0, -s * 0.05), (s * 0.24, 0, s * 0.42), (-s * 0.12, 0, s * 0.62)], 8), s * 0.09, 6, M=M, mat=heart)
    elif g == "Matched":
        k.volute(M @ T(0, 0, s * 0.18) @ RZ(180) @ RX(90), s * 0.80, 1.0, 0.17, trim, stem=0.55)
        k.torus(s * 0.26, s * 0.07, M=M @ T(-s * 0.45, 0, s * 0.18) @ RX(90), seg=18, sides=6, mat=heart)
        k.ball(s * 0.26, M=M @ T(-s * 0.45, 0, s * 0.18), seg=10, rows=7, mat=heart)
    elif g == "Abyssal":
        for i, f in enumerate((1.0, 0.72, 0.5)):
            x = s * (0.55 - 0.5 * i)
            k.tongue([(x, 0, -s * 0.15), (x - s * 0.02, 0, s * 0.55 * f), (x - s * 0.38, 0, s * 1.35 * f)], (s * 0.17, s * 0.13, 0.08), 0.6, trim, M=M)
        kc.Kit.sweep(k, [(s * 0.6, 0, s * 0.04), (0, 0, s * 0.10), (-s * 0.7, 0, s * 0.02)], s * 0.08, 6, M=M, mat=heart)


def w_harpoongun(k):
    A = T(0, 0, 5) @ X_AXIS
    for i in range(6):
        k.bolt(A @ Vector(polar(5.4, 60 * i, -19.4)), (-1, 0, 0), 0.9)
    k.dial(T(-13, -5.4, 13) @ RX(90), 3.0, 130)
    k.coil((-2, 6.6, 2), (14, 6.6, 2), 1.5, 9, 0.42)
    k.sweep([(-4, 6.6, 2), (16, 6.6, 2)], 0.6, 7)
    for x in (22, 28, 34):                                   # cooling fins
        k.lathe([(4.0, -0.4), (6.0, -0.4), (6.0, 0.4), (4.0, 0.4)], 20, M=A @ T(0, 0, x), closed=True, mat="Steel")
    k.gear(5.2, 14, 1.2, hole=0.3, spokes=4, M=T(16, 7.0, -5.5) @ RX(90))
    k.sweep([(16, 7.4, -5.5), (16, 9.0, -5.5), (20.4, 9.6, -5.5)], 0.8, 7, mat="Steel")
    k.ball(2.6, (20.8, 10.2, -5.5), 9, 6, mat="Wood")
    k.lathe([(1.6, 0), (2.4, 0.6), (2.4, 5), (2.0, 6)], 14, M=T(26, 0, 11.4) @ X_AXIS, closed=False)      # sight glass
    k.ball((1.2, 3.8, 3.8), (31.6, 0, 11.4), 12, 8, mat="Amber")
    inlay_of(k, A, [(5.25, -11.5), (5.2, 1.6)], 5, 0.34)
    inlay_of(k, A, [(4.05, 35.6), (4.2, 41)], 5, 0.26)
    inlay_of(k, T(-6, 0, 13) @ X_AXIS, [(4.6, -12), (4.6, 6)], 4, 0.32)
    for s in (-1, 1):
        sign_of(k, T(-46, s * 3.4, -1) @ RX(-90 * s), 4.0)
    crest_of(k, A @ T(0, 0, 39) @ RZ(180), 5.0, 8, 3, 1.55, moon=T(28, 0, 9) @ RX(90) @ RZ(118))
    for x, z, f in ((-36, 6.2, 9.0), (-49, 2.6, 7.4)):
        fin_of(k, T(x, 0, z), f)


def w_crossbow(k):
    for s in (-1, 1):
        for x in (22, 30):
            k.bolt((x, s * 4.4, 8), (0, s, 0), 1.0)
        for z, w, x0 in ((2.6, 41.5, 28), (8.4, 34, 24)):
            k.lathe([(2.4, -1.4), (3.1, -0.9), (3.1, 0.9), (2.4, 1.4)], 12, M=T(x0 + 2.4, s * w * 0.30, z) @ RX(90), closed=True)
            k.sweep([(x0 - 14, s * w, z), (-10, 0, z + 0.8)], 0.62, 5, mat="Amber" if k.grade != "Plain" else "Linen")
        fin_of(k, T(26, s * 29, 4) @ RZ(90 * s + 180) @ RX(0), 9.0, s)
        fin_of(k, T(18, s * 37.5, 3.4) @ RZ(90 * s + 180 + 30 * s), 7.0, s)
    k.sweep(curve([(-14, 0, 9), (-6, 0, 13.4), (6, 0, 12.6), (14, 0, 11)], 12), [1.2, 1.5, 1.1], 9, flat=0.6, up=(0, 1, 0))
    k.dial(T(-4, 0, 12.6), 3.0, 70)
    k.coil((-6, -5.4, 1), (14, -5.4, 1), 1.4, 11, 0.4)
    k.gear(6.4, 14, 1.4, hole=0.3, spokes=4, M=T(-22, -4.6, 2) @ RX(90))
    sign_of(k, T(26, 0, 11.4), 5.4)
    for s in (-1, 1):
        for z, w, x0 in ((2.6, 41.5, 28), (8.4, 34, 24)):
            limb = curve([(x0, s * 4, z), (x0 + 3, s * w * 0.36, z), (x0 - 2, s * w * 0.74, z), (x0 - 14, s * w, z)], 20)
            if k.grade != "Plain":
                kc.Kit.sweep(k, [p + Vector((0, 0, 1.6)) for p in limb], lambda t: lerp(0.6, 0.3, t), 6, mat="Amber")
            for i in (5, 9, 13):
                k.torus(2.0, 0.5, M=aim((limb[i + 1] - limb[i - 1]).normalized(), limb[i]), seg=16, sides=6)
    crest_of(k, T(34, 0, 4) @ X_AXIS @ RZ(180), 5.6, 6, 2, 1.2, open_=1, moon=T(33, 0, 9) @ RZ(180) @ SC(1.0)) if k.grade not in ("Plain",) else None
    fin_of(k, T(-35, 0, 3.4), 7.6)


def w_knife_wick(k):
    for a in (0, 180):
        k.volute(T(0, 0, -12) @ RZ(a) @ RX(90) @ RZ(-90), 3.0, 1.0, 0.2, stem=0.3) if k.grade != "Plain" else None
    kc.Kit.sweep(k, curve([(-2.6, 0, -9), (-4.4, 0, 2), (-2.6, 0, 14.5), (3, 0, 24.6)], 26 if k.hi else 9), lambda t: lerp(1.15, 0.5, t), 8, mat="Brass", flat=0.9)
    for z, x in ((-5, -3.9), (3, -4.3), (10, -3.4)):
        k.lathe([(1.4, -0.7), (1.9, -0.4), (1.9, 0.4), (1.4, 0.7)], 12, M=T(x, 0, z), closed=True, mat="Steel")
    for x, z, tilt, size in ((-4.4, 3, -92, 8.0), (-1.6, 16, -72, 6.4)):
        fin_of(k, T(x, 0, z) @ RY(tilt) @ RZ(180), size)
    for s in (-1, 1):
        sign_of(k, T(0.8, s * 1.7, -8.2) @ RX(-90 * s), 3.0)
    pommel_of(k, T(0, 0, -30) @ RX(180), 1.9)


def w_knife_hook(k):
    k.lathe([(2.4, -10.6), (4.4, -10.2), (4.4, -9.0), (2.4, -8.6)], 18)
    k.chain(curve([(0, 1.6, -28), (3.4, 2.6, -25), (3.8, 1.4, -19), (2.0, 0.6, -13)], 9), 0.95)
    for z in (0, 8):
        k.box((4.6, 2.9, 1.7), (-1.2, 0, z - 2), c=0.4)
    kc.Kit.sweep(k, curve([(-2.9, 0, -7), (-3.9, 0, 8), (-2.4, 0, 20.6), (5, 0, 29.6), (13, 0, 27)], 28 if k.hi else 10), lambda t: lerp(1.2, 0.4, t), 8, mat="Brass", flat=0.9)
    for x, z, tilt, size in ((-3.9, 3, -90, 7.0), (-1.0, 23, -58, 6.8)):
        fin_of(k, T(x, 0, z) @ RY(tilt) @ RZ(180), size)
    for s in (-1, 1):
        sign_of(k, T(0, s * 2.4, -10) @ RX(-90 * s), 3.0)
    pommel_of(k, T(0, 0, -29) @ RX(180), 1.9)


def w_stiletto(k):
    for i in range(3):                                       # a cage that reaches further up, and a glass sleeve ring
        k.sweep(curve([polar(3.6, 120 * i + 60, -14), polar(3.3, 120 * i + 80, -4), polar(2.4, 120 * i + 110, 8), polar(1.2, 120 * i + 140, 18)], 12), [0.6, 0.5, 0.4, 0.15], 7, mat="Brass")
    k.torus(3.2, 0.5, (0, 0, -6), 18, 6)
    k.torus(2.4, 0.4, (0, 0, 6), 18, 6)
    crest_of(k, T(0, 0, -11), 3.6, 6.5, 3, 1.75)
    shaft_of(k, I4, -4, 4, 2.4) if k.grade in ("Moonlit", "Matched") else None
    pommel_of(k, T(0, 0, -31) @ RX(180), 2.0)


def w_key(k):
    for s in (-1, 1):
        k.gear(6.0, 14, 1.5, hole=0.32, spokes=4, M=T(s * 9.4, 0, 37.6) @ RX(90) @ RZ(13 * s))        # the bow is a pair of wheels that mesh
        k.lathe([(1.4, -2.6), (2.2, -2), (2.2, 2), (1.4, 2.6)], 12, M=T(s * 9.4, 0, 37.6) @ RX(90), mat="Steel")
    for z in (-41, -37, -33):
        k.bolt((0, 4.3, z), (0, 1, 0), 0.9)
        k.bolt((0, -4.3, z), (0, -1, 0), 0.9)
    k.coil((0, 0, 12), (0, 0, 24), 2.7, 6, 0.55)
    for s in (-1, 1):
        sign_of(k, T(0, s * 4.6, 37) @ RX(-90 * s), 5.2)
        sign_of(k, T(0, s * 4.3, -37.6) @ RX(-90 * s), 3.4)
    shaft_of(k, I4, 9.5, 25, 2.2)
    crest_of(k, T(0, 0, 41), 11.0, 10, 2, 1.12, moon=T(0, 0, 42) @ RX(90) @ RZ(90))
    for s in (-1, 1):
        fin_of(k, T(s * 11, 0, -37) @ RY(90 * s) @ RZ(0 if s > 0 else 180), 6.0)
    pommel_of(k, T(0, 0, -47) @ RX(180), 2.6)


def w_rivetgun(k):
    A = T(0, 0, 6) @ X_AXIS
    k.dial(T(-8, 5.0, 8.4) @ RX(-90), 2.7, 30)
    for x in (13, 16, 19, 22):
        k.lathe([(3.4, -0.35), (5.0, -0.35), (5.0, 0.35), (3.4, 0.35)], 18, M=A @ T(0, 0, x), closed=True)
    k.gear(5.0, 14, 1.0, hole=0.3, spokes=4, M=T(2, 5.6, 12.4) @ RX(90))
    k.gear(3.4, 10, 1.0, hole=0.3, spokes=0, M=T(-6.2, 5.6, 14.0) @ RX(90), mat="Steel")
    k.sweep(curve([(-13, -2, 9), (-10, -4.6, 13), (-2, -5.4, 16), (4, -3, 19.4), (2, 0, 20)], 14), 0.8, 8)
    for i in range(6):
        k.bolt(A @ Vector(polar(4.6, 60 * i, -13.8)), (-1, 0, 0), 0.7)
    k.box((9, 7.4, 2), (-13, 0, 1.6), c=0.5)
    inlay_of(k, A, [(5.65, -7.4), (5.65, -1.4)], 5, 0.28)
    for s in (-1, 1):
        sign_of(k, T(2, s * 6.3, 12.4) @ RX(-90 * s), 3.6)
    crest_of(k, A @ T(0, 0, 25) @ RZ(180), 4.4, 6.4, 3, 1.35, moon=T(16, 0, 10) @ RX(90) @ RZ(118))
    fin_of(k, T(-9, 0, 11.4), 6.6)


def w_springhammer(k):
    F = T(12, 0, 30) @ X_AXIS
    for i in range(8):
        k.box((1.6, 1.6, 1.6), M=F @ RZ(45 * i) @ T(6.6, 0, 6.8), c=0.4, mat="Steel")
        k.bolt(F @ Vector(polar(8.6, 45 * i + 22, 0)), (-1, 0, 0), 0.7)
    k.lathe([(3.6, 6.4), (3.6, 7.6), (2.4, 8), (0, 8)], 16, M=F)
    k.dial(T(-9.4, 0, 37.4), 2.8, 60)
    for z in (22, 26, 34):
        k.box((13, 13.8, 1.4), (-5, 0, z + 1), c=0.4)
    k.sweep(curve([(-14, 0, 35), (-16, 0, 42), (-9, 0, 45), (-6, 0, 42)], 12), 1.1, 8, mat="Steel")
    inlay_of(k, F, [(9.7, 1.6), (9.7, 5.2)], 9, 0.26)
    sign_of(k, T(-14.6, 0, 34.4), 4.4)
    for s in (-1, 1):
        sign_of(k, T(-14.6, s * 4.3, 30) @ RX(-90 * s), 3.8)
    shaft_of(k, I4, -8, 14, 2.4)
    crest_of(k, T(-4, 0, 31), 8.4, 11, 2, 1.12, open_=52, moon=T(-7, 0, 32) @ RZ(90) @ RX(90) @ RZ(90))
    if k.grade in ("Etched", "Storied", "Abyssal", "Gilded"):
        for a in (0, 180):
            fin_of(k, T(-17, 0, 30) @ RX(a) @ RY(-38), 7.0)
    pommel_of(k, T(0, 0, -45) @ RX(180), 2.8)


STEEL_BODY = {"SM_HeldAnchorHook": "Steel", "SM_HeldHarpoonGun": "Steel", "SM_HeldRivetGun": "Steel", "SM_HeldSpringHammer": "Steel"}
# old name: drawing function
WEAPONS = {
    "SM_HeldLampstaff": w_lampstaff, "SM_HeldBrassRod": w_brassrod, "SM_HeldTuningFork": w_fork,
    "SM_HeldClapperMaul": w_maul, "SM_HeldAnchorHook": w_anchor, "SM_HeldBellHammer": w_bellhammer,
    "SM_HeldReelBow": w_bow, "SM_HeldHarpoonGun": w_harpoongun, "SM_HeldTwinCrossbow": w_crossbow,
    "SM_HeldWickKnives": w_knife_wick, "SM_HeldHookKnives": w_knife_hook, "SM_HeldGlassStilettos": w_stiletto,
    "SM_HeldWindingKey": w_key, "SM_HeldRivetGun": w_rivetgun, "SM_HeldSpringHammer": w_springhammer,
}


def old_frame(row):
    """How the old piece was shifted and stretched into its listed size, so that the new one lands on the same grip."""
    kit = HdKit(row["name"], row["mat"], False)
    old_builder(row["name"])(kit)
    lo, hi = kit.bounds()
    size, pivot = row["size"], row["pivot"]
    s = Vector([size[a] / (hi - lo)[a] for a in range(3)])
    z0 = {"Base": lo.z, "Top": hi.z, "Centre": (lo.z + hi.z) / 2}[pivot]
    mid = (lo + hi) / 2
    return SC(*s) @ T(-mid.x, -mid.y, -z0)


def draw_weapon(k, row):
    old_builder(row["name"])(k)
    WEAPONS[row["name"]](k)


# ---------------------------------------------------------------- Chests
# A chest is an open box of 80 x 120 x 55 (front at +X) and a lid that turns round the line x = -40, z = 55.
# The lid is drawn with that line at x = -40, z = 0. Its hollow side is seen when it is open, so it is finished too.

def outline(hx, hy, r, n):
    """Rounded rectangle as points, always 4 * (n + 1) of them, so that loops can be joined."""
    return round_rect(2 * hx, 2 * hy, max(0.05, min(r, hx * 0.98, hy * 0.98)), n)


def walk(pts, count, shift=0.5):
    """count points at even distances along a closed outline."""
    P = [Vector((p[0], p[1])) for p in pts]
    long_ = [0.0]
    for a, b in zip(P, P[1:] + P[:1]):
        long_.append(long_[-1] + (b - a).length)
    out, j = [], 0
    for i in range(count):
        d = long_[-1] * ((i + shift) % count) / count
        j = next(q for q in range(len(P)) if long_[q + 1] >= d - 1e-9)
        out.append(P[j].lerp(P[(j + 1) % len(P)], (d - long_[j]) / max(1e-6, long_[j + 1] - long_[j])))
    return out


def height_at(levels, x, y):
    """Height of a lid at one place, None outside of it."""
    def off(lv):
        qx, qy = abs(x) - (lv[1] - lv[3]), abs(y) - (lv[2] - lv[3])
        return math.hypot(max(qx, 0), max(qy, 0)) + min(max(qx, qy), 0) - lv[3]
    for a, b in zip(levels, levels[1:]):
        da, db = off(a), off(b)
        if da <= 0 <= db and b[0] > a[0]:
            return lerp(a[0], b[0], -da / max(1e-6, db - da))
    return levels[-1][0] if off(levels[-1]) < 0 else None


def rim_point(level, degrees, grow=0.0):
    """Where a ray from the middle meets the outline of a level."""
    c, s = math.cos(math.radians(degrees)) * level[1], math.sin(math.radians(degrees)) * level[2]
    big = math.hypot(c, s)
    c, s = c / big, s / big
    lo, hi = 0.0, 2 * (level[1] + level[2])
    for _ in range(28):
        m = (lo + hi) / 2
        qx, qy = abs(m * c) - (level[1] + grow - level[3]), abs(m * s) - (level[2] + grow - level[3])
        inside = math.hypot(max(qx, 0), max(qy, 0)) + min(max(qx, qy), 0) - level[3] < 0
        lo, hi = (m, hi) if inside else (lo, m)
    return Vector((lo * c, lo * s, level[0]))


def loft(k, levels, mat, n=3, wrap=False, cap=(True, True), **kw):
    """Skin through rounded rectangles: levels of (z, half x, half y, corner radius[, shift x])."""
    n = n if k.hi else max(1, n // 2)
    if k.hi:                                                 # soft steps between the levels
        fine = []
        for i, a in enumerate(levels):
            fine.append(a)
        levels = fine
    loops = [[(p[0] + (lv[4] if len(lv) > 4 else 0.0), p[1], lv[0]) for p in outline(lv[1], lv[2], lv[3], n)] for lv in levels]
    m = len(loops[0])
    verts = [p for loop in loops for p in loop]
    rows = len(loops)
    faces = [(j * m + i, j * m + (i + 1) % m, ((j + 1) % rows) * m + (i + 1) % m, ((j + 1) % rows) * m + i)
             for j in range(rows if wrap else rows - 1) for i in range(m)]
    if not wrap:
        if cap[0]:
            faces.append(tuple(reversed(range(m))))
        if cap[1]:
            faces.append(tuple(range((rows - 1) * m, rows * m)))
    kw.setdefault("ang", 40)
    k.put(verts, faces, mat, **kw)


def half_at(levels, z):
    """Half width, half length and corner of a loft at a height."""
    for a, b in zip(levels, levels[1:]):
        if a[0] <= z <= b[0] and b[0] > a[0]:
            t = (z - a[0]) / (b[0] - a[0])
            return [lerp(a[i], b[i], t) for i in (1, 2, 3)]
    return list(levels[-1][1:4]) if z > levels[-1][0] else list(levels[0][1:4])


def tub(k, levels, wall, mat, lining, floor=9.0, n=3):
    """A box open at the top: the outside through levels, a rounded rim and a lining inside."""
    top = levels[-1]
    rim = [(top[0] + 0.0, top[1], top[2], top[3]), (top[0] + 1.0, top[1] - 1.0, top[2] - 1.0, max(0.1, top[3] - 1)),
           (top[0] + 1.0, top[1] - wall + 1, top[2] - wall + 1, max(0.1, top[3] - wall)), (top[0], top[1] - wall, top[2] - wall, max(0.1, top[3] - wall))]
    loft(k, list(levels) + rim[1:], mat, n, cap=(True, False))
    inside = [(z, max(1, half_at(levels, z)[0] - wall), max(1, half_at(levels, z)[1] - wall), max(0.1, half_at(levels, z)[2] - wall)) for z in
              ([top[0]] + [lerp(top[0], floor, i / 4) for i in range(1, 5)])]
    loops = inside + [(floor, inside[-1][1] * 0.02, inside[-1][2] * 0.02, 0.05)]
    n2 = n if k.hi else max(1, n // 2)
    pts = [[(p[0], p[1], lv[0]) for p in outline(lv[1], lv[2], lv[3], n2)] for lv in loops]
    m = len(pts[0])
    k.put([p for loop in pts for p in loop], [(j * m + i, j * m + (i + 1) % m, (j + 1) * m + (i + 1) % m, (j + 1) * m + i) for j in range(len(pts) - 1) for i in range(m)],
          lining, open_=True, ang=40, sh=0.75)


def dome(k, levels, wall, mat, lining, n=3):
    """A lid: outside through levels (first one at z = 0), hollow below."""
    base = levels[0]
    out = [(base[0] + 0.0, base[1] - 1.0, base[2] - 1.0, max(0.1, base[3] - 1)), (base[0] + 0.9, base[1], base[2], base[3])] + list(levels[1:])
    loft(k, out, mat, n, cap=(False, True))
    top = max(2.0, levels[-1][0] - wall)
    zs = [0.0] + [top * i / 4 for i in range(1, 5)]
    n2 = n if k.hi else max(1, n // 2)
    loops = [out[0]] + [(z, max(1, half_at(levels, z)[0] - wall), max(1, half_at(levels, z)[1] - wall), max(0.1, half_at(levels, z)[2] - wall)) for z in zs]
    loops += [(top, loops[-1][1] * 0.02, loops[-1][2] * 0.02, 0.05)]
    pts = [[(p[0], p[1], lv[0]) for p in outline(lv[1], lv[2], lv[3], n2)] for lv in loops]
    m = len(pts[0])
    k.put([p for loop in pts for p in loop], [(j * m + (i + 1) % m, j * m + i, (j + 1) * m + i, (j + 1) * m + (i + 1) % m)[::-1][::-1] for j in range(len(pts) - 1) for i in range(m)],
          lining, open_=True, ang=40, sh=0.7)


def lining(k, levels, wall):
    """What is seen inside an open lid: each grade has a sign of its own there."""
    g = k.grade
    heart, trim = "Heart_" + g, "Trim_" + g
    top = 16.2 if g == "Moonlit" else max(2.0, levels[-1][0] - wall)
    hang = lambda x, y: min(top, max(0.6, (height_at(levels, x * 1.16, y * 1.10) or 0.6) - wall)) - 0.3      # a little below the hollow
    down = T(0, 0, top - 0.4) @ RX(180)
    if g == "Etched":
        knot(k, down @ RZ(90), 50, 22, heart, 0.8)
        for y in (-40, 40):
            k.sweep([(x, y, hang(x, y)) for x in (-28, -20, -8, 0, 8, 20, 28)], 1.6, 8, mat=trim)
    elif g == "Gilded":
        k.torus(12.5, 1.0, (0, 0, 0), 30, 7, M=down, mat=trim)
        k.ball((14, 14, 4), M=down, seg=22, rows=10, mat=heart)
        for i in range(16):
            k.tongue([polar(14.5, 22.5 * i, 0.2), polar(18, 22.5 * i, 1.0), polar(24 if i % 2 else 20, 22.5 * i, 0.0)], (1.1, 1.0, 0.1), 0.5, trim, M=down, up=(0, 0, 1))
        for y in (-37, 37):                                  # buttons in the quilted cloth
            for x in (-14, 0, 14):
                k.ball((3.4, 3.4, 2), (x, y, hang(x, y)), 10, 6, mat=trim)
    elif g == "Moonlit":
        k.crescent(down, 11, 5.0, 2.0, heart, gape=52)
        for x, y, r in ((-12, 24, 2.2), (6, 30, 3.0), (12, 19, 1.6), (-10, -22, 3.0), (8, -29, 2.0), (12, -17, 1.6), (-3, 36, 1.5), (-4, -36, 1.6)):
            for a in (0, 45):
                long_ = r * (2.6 if a == 0 else 1.5)
                k.box((long_, r * 0.36, 0.8), M=down @ T(x, y, 0.2) @ RZ(a), c=0, mat=heart)
                k.box((r * 0.36, long_, 0.8), M=down @ T(x, y, 0.2) @ RZ(a), c=0, mat=heart)
    elif g == "Storied":                                     # pages pinned up: whose chest it was
        for i, (x, y, a) in enumerate(((-3, -34, 8), (4, -12, -7), (-4, 12, 5), (3, 35, -10))):
            m = T(x, y, top - 0.6) @ RX(180) @ RZ(a)
            k.sheet(lambda u, v: ((u - 0.5) * 20, (v - 0.5) * 15, 0.6 + 0.7 * wob((u * 9, v * 8, i * 3), 5, 2)), 6, 5, t=0.35, M=m, mat="Paper")
            for row in range(5):
                k.box((k.rng.uniform(9, 14), 0.7, 0.2), M=m @ T(k.rng.uniform(-1, 1), -4.6 + 2.2 * row, 1.5), c=0, mat="Slate", sh=0.2)
            k.lathe([(0, 1.0), (1.7, 1.2), (1.4, 2.0), (0, 2.1)], 12, M=m @ T(7, 5, 0), mat=heart)
    elif g == "Matched":
        k.lathe([(17, -0.6), (20.5, -0.4), (20.5, 1.4), (17, 1.8)], 36, closed=True, M=down, mat=trim)
        k.lathe([(0, 0.4), (17.2, 0.4)][::-1], 30, M=down, mat=heart, sh=lambda p: 0.5 + 0.45 * wob(p, 8, 4))
        for a in (0, 45, 90, 135):
            k.sweep([polar(17.6, a, 1.0), polar(-17.6, a, 1.0)], 0.9, 8, M=down, mat=trim)
        for s in (-1, 1):
            k.gear(6.5, 14, 1.4, hole=0.3, spokes=5, M=down @ T(-8, s * 32, 0.4), mat="Brass")
            k.gear(4.4, 10, 1.4, hole=0.3, spokes=0, M=down @ T(2.4, s * 35, 0.4) @ RZ(12), mat="Brass")
            k.sweep([(-8, s * 32, top - 1), (18, s * 42, top - 1.6)], 1.1, 8, mat="Steel")
    elif g == "Abyssal":                                     # a palate, ridged and wet, with light behind it
        for i in range(9):
            y = -44 + 11 * i
            pts = [(x, y + 3.4 * (1 - (x / 27) ** 2), hang(x, y)) for x in (-27, -18, -9, 0, 9, 18, 27)]
            k.sweep(pts, [1.2, 2.4, 1.6, 2.4, 1.2], 9, mat=trim)
            if i < 8:
                k.sweep([(x, y + 5.5 + 3.4 * (1 - (x / 27) ** 2), hang(x, y + 5) + 0.5) for x in (-25, -17, -8, 0, 8, 17, 25)], [0.4, 1.3, 0.9, 1.3, 0.4], 7, mat=heart)


def across(levels, y, lift=0.0, start=0.0):
    """Path over a lid from back to front at one place y."""
    left, right = [], []
    for lv in levels:
        if lv[0] < start or abs(y) > lv[2]:
            continue
        r = lv[3]
        over = abs(y) - (lv[2] - r)
        x = lv[1] - (r - math.sqrt(max(0, r * r - over * over)) if over > 0 else 0)
        left.append((-x - lift * 0.8, y, lv[0] + lift * min(1, lv[0] / 8)))
        right.append((x + lift * 0.8, y, lv[0] + lift * min(1, lv[0] / 8)))
    return left + right[::-1]


def belt(k, path, wide, t, mat, up=(0, 1, 0), **kw):
    w = wide / 2
    kc.Kit.sweep(k, path if not k.hi or len(path) > 40 else path, 1.0, section=[(-w, -t * 0.4), (w, -t * 0.4), (w, t * 0.35), (w * 0.82, t * 0.7), (-w * 0.82, t * 0.7), (-w, t * 0.35)], up=up, mat=mat,
                 ang=30, wear=0.12, **kw)


def ring_belt(k, levels, z, wide, t, mat, **kw):
    """A band round the whole box at height z."""
    hx, hy, r = half_at(levels, z)
    pts = [(p[0], p[1], z) for p in outline(hx, hy, r, 4 if k.hi else 2)]
    lo, hi = -wide / 2, wide / 2
    verts, m = [], len(pts)
    for d, h in ((-0.6, lo), (t * 0.75, lo), (t, lo + wide * 0.16), (t, hi - wide * 0.16), (t * 0.75, hi), (-0.6, hi)):
        verts += [(p[0], p[1], z + h) for p in outline(hx + d, hy + d, r + d, 4 if k.hi else 2)]
    faces = [(j * m + i, j * m + (i + 1) % m, ((j + 1) % 6) * m + (i + 1) % m, ((j + 1) % 6) * m + i) for j in range(6) for i in range(m)]
    k.put(verts, faces, mat, ang=32, **kw)


def planks(k, side, x, y0, y1, z0, z1, rows, t, mat="Wood", gap=0.35, rough=0.5):
    """Boards on one of the four sides ("x+", "x-", "y+", "y-")."""
    h = (z1 - z0) / rows
    turn = {"x+": 0, "y+": 90, "x-": 180, "y-": 270}[side]
    for i in range(rows):
        wide = y1 - y0 - k.rng.uniform(0, 1.0)
        k.stone((t, wide, h - gap), M=RZ(turn) @ T(x + k.rng.uniform(-0.4, 0.4), (y0 + y1) / 2, z0 + h * (i + 0.5)) @ RX(k.rng.uniform(-0.5, 0.5)), r=1.0, rough=rough, grid=14, mat=mat,
                sh=k.rng.uniform(0.78, 1.02))


def hoard(k, z, hx, hy, rich, cut=4.0):
    """What lies in the chest: a bed that shines, coins, cogs and stones. More of it the rarer."""
    heart, trim = "Heart_" + k.grade, "Trim_" + k.grade
    def clip(x, y):                                          # stay within the corners
        over = abs(x) + abs(y) - (hx + hy - cut)
        return (x - math.copysign(over / 2, x), y - math.copysign(over / 2, y)) if over > 0 else (x, y)
    heap = lambda x, y: z + (3 + 1.7 * rich) * math.exp(-((x / hx) ** 2 + (y / hy) ** 2) * 1.6) + 0.8 * wob((x, y, 0), 9, 2)
    n = 26 if k.hi else 10
    spots = [clip((i / n - 0.5) * 2 * hx, (j / n - 0.5) * 2 * hy) for j in range(n + 1) for i in range(n + 1)]
    verts = [(x, y, heap(x, y)) for x, y in spots]
    w = n + 1
    k.put(verts, [(j * w + i, j * w + i + 1, (j + 1) * w + i + 1, (j + 1) * w + i) for j in range(n) for i in range(n)], heart if rich > 1 else "Cloth", open_=True, ang=60,
          sh=lambda p: (0.45 if rich > 1 else 0.8) + 0.25 * wob(p, 7, 5))
    rng = k.rng
    metal = "Brass" if k.grade in ("Plain", "Etched") else "Trim_Gilded" if k.grade in ("Gilded", "Storied") else trim
    for _ in range(int((20 + 17 * rich) * (1.0 if k.hi else 0.5))):
        x, y = rng.uniform(-0.88, 0.88) * hx, rng.uniform(-0.9, 0.9) * hy
        r = rng.uniform(2.3, 3.6)
        m = T(x, y, heap(x, y) + 0.7) @ RX(rng.uniform(-34, 34)) @ RY(rng.uniform(-34, 34))
        k.lathe([(r * 0.86, 0), (r, 0.2), (r, 0.75), (r * 0.86, 0.95), (r * 0.80, 0.7), (0, 0.7)], 14 if k.hi else 8, M=m, mat=metal, ang=60)
    for _ in range(2 + rich):
        x, y = rng.uniform(-0.7, 0.7) * hx, rng.uniform(-0.8, 0.8) * hy
        k.gear(rng.uniform(4, 7), rng.randrange(9, 14), 1.3, hole=0.32, spokes=4 if rng.random() < 0.6 else 0, M=T(x, y, heap(x, y) + 1.8) @ RX(rng.uniform(-50, 50)) @ RY(rng.uniform(-30, 30)), mat=metal)
    for i in range(1 + rich):
        x, y = rng.uniform(-0.7, 0.7) * hx, rng.uniform(-0.8, 0.8) * hy
        k.crystal(T(x, y, heap(x, y) - 1) @ RX(rng.uniform(-55, 55)) @ RY(rng.uniform(-55, 55)), rng.uniform(1.8, 2.8), rng.uniform(6, 9 + rich))


def hinges(k, ys, mat, down=16.0):
    """On the body: straps down the back and the lower knuckles, on the line x = -40, z = 55."""
    for y in ys:
        k.box((1.6, 9, down), (-40.6, y, 54 - down / 2), c=0.5, mat=mat)
        for z in (54 - down * 0.35, 54 - down * 0.8):
            k.rivet((-41.4, y, z), (-1, 0, 0), 1.3, mat="Steel")
        for s in (-1, 1):
            k.lathe([(1.0, -2.0), (2.2, -2.0), (2.2, 2.0), (1.0, 2.0)], 14, M=T(-41.0, y + s * 4.4, 54.6) @ RX(90), closed=True, mat=mat)


def knuckles(k, ys, mat, long_=20.0):
    """On the lid: the middle knuckle and its pin."""
    for y in ys:
        k.lathe([(0.9, -2.1), (2.2, -2.1), (2.2, 2.1), (0.9, 2.1)], 14, M=T(-41.0, y, -0.4) @ RX(90), closed=True, mat=mat)
        k.lathe([(0, -7.4), (1.0, -7.4), (1.0, 7.4), (0, 7.4)], 10, M=T(-41.0, y, -0.4) @ RX(90), mat="Steel")


def ringpull(k, at, normal_turn, r, mat):
    """A drop handle on a plate; it hangs down along -Z, the plate looks along +X turned by normal_turn."""
    M = T(*at) @ RZ(normal_turn)
    k.plate([(-r * 0.9, -r * 0.55), (r * 0.9, -r * 0.55), (r * 1.15, 0), (r * 0.9, r * 0.55), (-r * 0.9, r * 0.55), (-r * 1.15, 0)], 1.4, c=0.4, M=M @ RY(90) @ RZ(90), mat=mat)
    for s in (-1, 1):
        k.ball(3.0, M=M @ T(1.2, s * r * 0.86, 0), seg=10, rows=7, mat=mat)
    k.sweep([(1.4, -r * 0.86, 0), (2.6, -r * 0.9, -r * 0.55), (3.0, -r * 0.45, -r * 1.05), (3.0, 0, -r * 1.14), (3.0, r * 0.45, -r * 1.05), (2.6, r * 0.9, -r * 0.55), (1.4, r * 0.86, 0)],
            [1.0, 1.25, 1.5, 1.25, 1.0], 9, M=M, mat=mat)


# ---- Plain: a mended box of driftwood with rope handles

def plain_body(k):
    for x in (-33, 33):
        k.stone((8, 104, 6), (x, 0, 3), r=1.2, rough=0.4, mat="Wood", sh=0.8)
    k.box((70, 110, 3), (0, 0, 7.4), c=0.4, mat="Wood", sh=0.5)
    planks(k, "x+", 35, -56, 56, 6, 53, 3, 5)
    planks(k, "x-", 35, -56, 56, 6, 53, 3, 5)
    planks(k, "y+", 55, -33, 33, 6, 53, 3, 5)
    planks(k, "y-", 55, -33, 33, 6, 53, 3, 5)
    for sx in (-1, 1):
        for sy in (-1, 1):
            k.stone((8.4, 8.4, 50), (sx * 34.6, sy * 54.6, 29), r=1.4, rough=0.5, mat="Wood", sh=0.9)
            for z in (14, 44):                                 # bent corner irons
                k.box((1.4, 15, 5.4), (sx * 39.1, sy * 50.6, z), c=0.4, mat="Trim_Plain")
                k.box((15, 1.4, 5.4), (sx * 30.6, sy * 59.1, z), c=0.4, mat="Trim_Plain")
                for d in (45.6, 55.4):
                    k.rivet((sx * 39.8, sy * d, z), (sx, 0, 0), 1.25, mat="Steel")
                for d in (25.6, 35.4):
                    k.rivet((sx * d, sy * 59.8, z), (0, sy, 0), 1.25, mat="Steel")
    for y in (-24, 24):
        k.box((1.6, 6, 47), (38.6, y, 29.6), c=0.4, mat="Trim_Plain")
        for z in (12, 27, 42):
            k.rivet((39.4, y, z), (1, 0, 0), 1.3, mat="Steel")
    k.stone((2.4, 26, 9), M=T(38.6, -41, 26) @ RX(16), r=0.8, rough=0.4, mat="Wood", sh=1.05)               # a mended place
    for y, z in ((-51, 24), (-32, 29)):
        k.rivet((40, y, z), (1, 0, 0), 1.2, mat="Steel")
    for s in (-1, 1):
        k.rope(curve([(-13, s * 58, 40), (-14, s * 61.4, 34), (-7, s * 63.0, 25), (7, s * 63.0, 25), (14, s * 61.4, 34), (13, s * 58, 40)], 18), 1.7)
        for x in (-13, 13):
            k.ball((5.4, 5, 5.4), (x, s * 59.4, 41), 12, 8, mat="Linen")
    hinges(k, (-32, 32), "Trim_Plain")
    k.box((2, 12, 12), (39.4, 0, 47), c=0.7, mat="Trim_Plain")
    k.sweep([(40.4, -3, 46), (43.4, -3, 46), (43.4, 3, 46), (40.4, 3, 46)], 0.9, 8, mat="Steel")
    hoard(k, 27, 33, 53, 0, 0.0)
    for _ in range(26 if k.hi else 10):                        # straw
        x, y, a = k.rng.uniform(-24, 24), k.rng.uniform(-42, 42), k.rng.uniform(0, 360)
        k.sweep(curve([(-8, 0, 0), (0, 2, 3), (9, 0, 1)], 5), 0.5, 5, M=T(x, y, 30) @ RZ(a), mat="Linen", sh=0.85)


def plain_lid(k):
    h = [5.5, 8.6, 10.2, 10.6, 9.8, 7.6]
    xs = [-40, -27, -13.4, 0, 13.4, 27, 40]
    for i in range(6):                                         # six boards laid like a low roof
        z0, z1 = (h[i - 1] if i else 3.4), h[i]
        x0, x1 = xs[i], xs[i + 1]
        tilt = math.degrees(math.atan2(h[min(i + 1, 5)] - h[max(i - 1, 0)], 27))
        k.stone((12.9, 118 - k.rng.uniform(0, 3), 4.4), M=T((x0 + x1) / 2, k.rng.uniform(-0.8, 0.8), h[i]) @ RY(-tilt) @ RZ(k.rng.uniform(-0.6, 0.6)), r=1.2, rough=0.6, grid=12, mat="Wood",
                sh=k.rng.uniform(0.8, 1.02))
    for s in (-1, 1):
        k.stone((78, 5, 6), (0, s * 55, 3), r=1.0, rough=0.4, mat="Wood", sh=0.85)
        k.stone((5, 112, 5), (s * 37, 0, 2.6), r=1.0, rough=0.4, mat="Wood", sh=0.85)
    for y in (-32, 32):
        path = [(-40.4, y, 0.6), (-40.4, y, 6.4), (-27, y, 10.6), (-13, y, 12.8), (0, y, 13.4), (13, y, 12.6), (27, y, 10.4), (40.4, y, 7.0), (40.6, y, 0.8)]
        belt(k, path, 6.4, 1.6, "Trim_Plain")
        for x, z in ((-33, 9.6), (-13, 13.6), (0, 14.3), (13, 13.4), (33, 9.6)):
            k.rivet((x, y, z), (x * 0.012, 0, 1), 1.5, mat="Steel")
    for x, y, z, a in ((14, 8, 13.0, 20), (-19, -12, 12.2, -14)):      # patches
        k.stone((16, 22, 2.2), M=T(x, y, z) @ RY(9 if x > 0 else -10) @ RZ(a), r=0.7, rough=0.4, mat="Wood", sh=1.05)
        for sx, sy in ((-6, -9), (6, 9), (-6, 9), (6, -9)):
            k.rivet((T(x, y, z + 1.2) @ RY(9 if x > 0 else -10) @ RZ(a)) @ Vector((sx, sy, 0)), (0, 0, 1), 1.0, mat="Steel")
    k.box((2.4, 9, 10), (41.0, 0, -1.6), c=0.6, mat="Trim_Plain")                      # hasp and lock
    k.box((4.4, 9.4, 8.4), (44.0, 0, -11.5), c=1.4, mat="Brass")
    k.sweep(curve([(44, -3, -8), (44, -3, -4), (44, 0, -1.4), (44, 3, -4), (44, 3, -8)], 9), 0.9, 8, mat="Steel")
    k.ball((1.2, 1.8, 2.8), (46.2, 0, -11.6), 8, 6, mat="Slate", sh=0.1)
    k.rope(curve([(-6, -58, 13.6), (2, -30, 15.2), (-4, 0, 15.6), (3, 30, 15.0), (-5, 58, 13.4)], 24), 1.25)
    knuckles(k, (-32, 32), "Trim_Plain")


# ---- Etched: a ship's chest, narrower at the foot, bound in green copper with one cut line of light

ETCHED = [(3, 31, 50, 5), (20, 34, 53.5, 5), (40, 37, 57, 5), (54, 38.4, 58.4, 5)]


def knot(k, M, w, h, mat, r=0.55, onto=None):
    """An endless band that crosses itself three times, with a frame of two leaves, cut into a panel that looks along +Z of M.
    onto(point) lays it on a bent surface."""
    n = 110 if k.hi else 40
    fit = onto or (lambda p: M @ p)
    pts = []
    for i in range(n + 1):
        a = TAU * i / n
        pts.append(fit(Vector((w * 0.5 * math.cos(a), h * 0.30 * math.sin(4 * a) * (1 - 0.25 * math.cos(a) ** 2), 0.3 * math.cos(4 * a + 0.8)))))
    kc.Kit.sweep(k, pts, r, 7 if k.hi else 4, mat=mat)
    for s_ in (-1, 1):
        kc.Kit.sweep(k, [fit(Vector((w * 0.47 * math.sin(1.35 * (i / 20 - 0.5) * 2) / math.sin(1.35), s_ * h * (0.24 + 0.26 * math.cos(math.pi * 0.5 * (i / 10 - 1))), 0))) for i in range(21)],
                     lambda t: r * (0.35 + 0.75 * math.sin(math.pi * t)), 7 if k.hi else 4, mat=mat)


def etched_body(k):
    tub(k, ETCHED, 5, "Wood", "Leather")
    for z in (9, 24, 39):                                      # joints between the staves
        hx, hy, _ = half_at(ETCHED, z)
        ring_belt(k, ETCHED, z + 7.5, 0.8, 0.12, "Slate", sh=0.3)
    ring_belt(k, ETCHED, 6.0, 7, 2.0, "Trim_Etched")
    ring_belt(k, ETCHED, 51.0, 6, 2.0, "Trim_Etched")
    ring_belt(k, ETCHED, 48.0, 1.0, 1.3, "Heart_Etched")
    for sx in (-1, 1):
        for sy in (-1, 1):
            hx0, hy0, _ = half_at(ETCHED, 6)
            hx1, hy1, _ = half_at(ETCHED, 52)
            k.sweep([(sx * (hx0 - 1.2), sy * (hy0 - 1.2), 2), (sx * (hx1 - 1.2), sy * (hy1 - 1.2), 53)], [4.6, 4.2], 12, mat="Trim_Etched")
            k.lathe([(0, 0), (5.6, 0), (6.4, 2), (5.0, 5), (4.6, 7)], 18, (sx * 30.5, sy * 49.5, 0), mat="Trim_Etched")
            for t in (0.2, 0.5, 0.8):                          # leaves that clasp the corners
                x, y, z = lerp(hx0, hx1, t), lerp(hy0, hy1, t), lerp(6, 52, t)
                k.tongue([(sx * x, sy * (y - 2), z - 5), (sx * (x + 2.2), sy * (y - 7), z), (sx * (x + 0.8), sy * (y - 14), z + 4)], (1.6, 2.4, 0.2), 0.35, "Trim_Etched", up=(0, 0, 1))
                k.tongue([(sx * (x - 2), sy * y, z - 5), (sx * (x - 7), sy * (y + 2.2), z), (sx * (x - 14), sy * (y + 0.8), z + 4)], (1.6, 2.4, 0.2), 0.35, "Trim_Etched", up=(0, 0, 1))
    slope = math.degrees(math.atan2(7.4, 51))
    for s in (-1, 1):
        knot(k, T(37.4, s * 30, 28) @ RY(90 - slope) @ RZ(90), 26, 17, "Heart_Etched", 0.6)
        ringpull(k, (0, s * 57.6, 37), 90 * s, 9, "Trim_Etched")
        for y in (15.5, 44.5):
            k.box((1.6, 2.2, 40), M=T(37.0, s * y, 28) @ RY(slope), c=0.5, mat="Trim_Etched")
    M = T(38.6, 0, 40) @ RY(90)                                 # round lock
    k.lathe([(13, -3), (13.6, -1), (12.6, 1.6), (9.8, 2.2), (9.2, 1.2), (0, 1.2)], 30, M=M, mat="Trim_Etched")
    k.torus(11.2, 0.6, (0, 0, 2.3), 30, 6, M=M, mat="Heart_Etched")
    k.plate([(-1.6, 4.6), (1.6, 4.6), (2.2, 2.6), (1.1, 0.6), (2.2, -4.6), (-2.2, -4.6), (-1.1, 0.6), (-2.2, 2.6)], 0.8, M=M @ T(0, 0, 1.6) @ RZ(90), mat="Slate", sh=0.1)
    for i in range(8):
        k.rivet(M @ Vector(polar(6.8, 45 * i, 1.2)), (1, 0, 0), 0.9, mat="Steel")
    hinges(k, (-30, 30), "Trim_Etched")
    hoard(k, 27, 31.5, 51, 1)


ETCHED_LID = [(0, 39, 59, 5), (5, 39.4, 59.4, 5), (11, 37.6, 58.2, 5), (16.5, 33, 56, 5), (21, 25, 52.5, 6), (24, 14, 48, 7), (24.8, 4, 45, 3.5)]


def etched_lid(k):
    dome(k, ETCHED_LID, 4, "Wood", "Leather")
    ring_belt(k, ETCHED_LID, 3.6, 5.6, 1.8, "Trim_Etched")
    ring_belt(k, ETCHED_LID, 7.0, 1.0, 1.1, "Heart_Etched")
    lining(k, ETCHED_LID, 4)
    for y in (-46, -15.5, 15.5, 46):
        belt(k, curve(across(ETCHED_LID, y, 0.9), 26 if k.hi else 11), 5.4, 1.8, "Trim_Etched")
        for x in (-30, -14, 0, 14, 30):
            z = height_at(ETCHED_LID, x, y)
            k.rivet((x * 1.02, y, z + 1.9), (x * 0.03, 0, 1), 1.3, mat="Steel")
    for s in (-1, 1):                                           # a pair of leaves lies along the ridge
        for t in (-1, 1):
            k.tongue([(0, s * 3, 26), (t * 5, s * 12, 28.6), (t * 6, s * 24, 27.8), (t * 1, s * 38, 29.5)], (1.2, 3.2, 2.6, 0.2), 0.3, "Trim_Etched", up=(1, 0, 0))
        k.sweep(curve([(0, s * 3, 27), (0, s * 14, 28), (0, s * 32, 27.4)], 12), 0.7, 6, mat="Heart_Etched")
        knot(k, None, 23, 15, "Heart_Etched", 0.6, lambda p, s=s: Vector((25.5 - 0.95 * p.y, s * 30.7 + p.x, height_at(ETCHED_LID, 25.5 - 0.95 * p.y, s * 30.7 + p.x) + 0.35 + p.z)))
    k.lathe([(0, 24), (6, 24), (6.6, 26), (4.6, 29), (0, 30.4)], 22, mat="Trim_Etched")
    k.box((2.6, 9, 12), (39.8, 0, -1.4), c=0.8, mat="Trim_Etched")
    k.ball(4.2, (41.6, 0, -4), 12, 8, mat="Steel")
    knuckles(k, (-30, 30), "Trim_Etched")


# ---- Gilded: a swelling casket of gold, its lock a train of wheels

GILDED = [(9, 29, 48, 9), (14, 33, 52, 10), (24, 37, 56.5, 11), (34, 38, 57.5, 11), (44, 35, 55, 10), (50, 33.6, 53.6, 9), (54, 36, 56, 9)]


def gilded_body(k):
    tub(k, GILDED, 5, "Leather", "Cloth", floor=14, n=5)
    ring_belt(k, GILDED, 11.5, 5.4, 2.6, "Trim_Gilded")
    ring_belt(k, GILDED, 52.0, 5.0, 2.6, "Trim_Gilded")
    ring_belt(k, GILDED, 47.6, 1.4, 2.0, "Heart_Gilded")
    for p in walk(outline(35.6, 55.6, 9.4, 6), 96 if k.hi else 40):       # beads under the rim
        k.ball(2.4, (p.x, p.y, 49.4), 9, 6, mat="Trim_Gilded")
    for sx in (-1, 1):
        for sy in (-1, 1):                                      # scrolled legs run up into the corners
            c = Vector((sx * 0.72, sy * 0.72, 0)).normalized()
            pts = []
            for z in (4, 9, 14, 24, 34, 44, 50):
                hx, hy, r = half_at(GILDED, max(9, z))
                out = 0.293 * r
                grow = {4: 6.0, 9: 1.2}.get(z, 0.2)
                pts.append((sx * (hx - out + grow), sy * (hy - out + grow), z))
            k.sweep(curve(pts, 20), [2.4, 3.6, 2.6, 2.2, 2.6, 3.2], 12, mat="Trim_Gilded")
            m = T(sx * 35.5, sy * 54.5, 5.2) @ RZ(math.degrees(math.atan2(sy, sx))) @ RX(90)
            k.volute(m @ RZ(180) @ T(-2, 0, 0), 7.0, 1.2, 0.20, "Trim_Gilded", stem=0.3)
            k.ball(6.4, (sx * 35, sy * 54, 3.2), 14, 10, mat="Trim_Gilded")
    # The lock: five wheels that mesh, on a dark plate.
    k.plate([(-17, -13), (17, -13), (21, 0), (17, 13), (-17, 13), (-21, 0)], 3.0, c=0.8, M=T(37.0, 0, 31) @ RY(90) @ RZ(90), mat="Slate", sh=0.55)
    F = T(39.4, 0, 31) @ RY(90) @ RZ(90)
    for x, y, r, teeth, turn in ((0, 0, 8.6, 18, 0), (-12.6, 5.2, 5.4, 12, 12), (12.6, 5.2, 5.4, 12, 14), (-11.2, -6.8, 4.4, 10, 0), (11.2, -6.8, 4.4, 10, 8)):
        k.gear(r, teeth, 1.6, hole=0.34, spokes=5 if r > 5 else 0, M=F @ T(x, y, 0.8) @ RZ(turn), mat="Trim_Gilded" if r < 8 else "Brass")
        k.screw(F @ Vector((x, y, 2.2)), (1, 0, 0), 1.2, mat="Steel", turn=turn * 7)
    k.torus(11.2, 0.9, (0, 0, 0.6), 34, 7, M=F, mat="Heart_Gilded")
    for s in (-1, 1):
        k.volute(T(38.6, s * 27, 26) @ RY(90) @ RZ(90) @ SC(-s, 1, 1), 12, 1.4, 0.10, "Trim_Gilded", stem=0.7)
        k.volute(T(38.6, s * 44, 34) @ RY(90) @ RZ(90) @ SC(s, 1, 1), 9, 1.3, 0.11, "Trim_Gilded", stem=0.9)
        M = T(0, s * 57.6, 31) @ RX(-90 * s)                      # a window at each end
        k.lathe([(11, -2), (13.6, -1), (13.6, 1), (12, 2.4), (11, 2)], 30, M=M, mat="Trim_Gilded", closed=True)
        k.ball((21, 21, 7), M=M @ T(0, 0, -0.6), seg=22, rows=10, mat="Heart_Gilded", sh=lambda p: 0.7 + 0.3 * wob(p, 5, 3))
        for i in range(3):
            k.sweep([polar(11.6, 60 * i, 1.2), Vector((0, 0, 4.2)), polar(-11.6, 60 * i, 1.2)], 0.8, 7, M=M, mat="Trim_Gilded")
        for x in (-22, 22):
            k.volute(T(x, s * 58.2, 28) @ RX(90) @ SC(-1 if x > 0 else 1, 1, 1), 10, 1.3, 0.11, "Trim_Gilded", stem=0.8)
    hinges(k, (-28, 28), "Trim_Gilded", 12)
    hoard(k, 27, 33.5, 53, 3, 7)


GILDED_LID = [(0, 37, 57, 9), (4, 38.4, 58.4, 10), (8, 36.4, 56.4, 10), (10, 34, 54, 10), (16, 32.4, 52.4, 11), (22, 27, 47, 11), (26, 18, 38, 10), (28, 8, 28, 7)]


def gilded_lid(k):
    dome(k, GILDED_LID, 4, "Leather", "Cloth", 5)
    lining(k, GILDED_LID, 4)
    ring_belt(k, GILDED_LID, 4.0, 6.0, 2.0, "Trim_Gilded")
    ring_belt(k, GILDED_LID, 8.8, 1.2, 1.8, "Heart_Gilded")
    for sx in (-1, 1):                                           # ribs from the corners to the crown
        for sy in (-1, 1):
            pts = [(sx * (lv[1] - 0.293 * lv[3] + 0.4), sy * (lv[2] - 0.293 * lv[3] + 0.4), lv[0] + 0.4) for lv in GILDED_LID[1:]]
            k.sweep(curve(pts, 18), [2.6, 2.0, 1.6], 10, mat="Trim_Gilded")
            k.volute(T(sx * 14, sy * 34, 27.6) @ RZ(90 - 90 * sy) @ SC(-sx * sy, 1, 1), 9, 1.3, 0.13, "Trim_Gilded", stem=0.5)
    for y in (-20, 20):
        belt(k, curve(across(GILDED_LID, y, 0.8), 28 if k.hi else 11), 4.6, 1.8, "Trim_Gilded")
        for i in range(9 if k.hi else 0):
            p = curve(across(GILDED_LID, y, 2.0), 11)[1 + i]
            k.ball(1.8, tuple(p), 8, 6, mat="Trim_Gilded")
    # Crown: a wheel lying flat, a burning sun in it, eight rays.
    k.gear(16.5, 28, 2.4, hole=0.3, spokes=0, M=T(0, 0, 29.4), mat="Trim_Gilded")
    k.gear(16.5, 28, 1.6, hole=0.62, spokes=8, M=T(0, 0, 31.2) @ RZ(6), mat="Brass")
    k.ball((15, 15, 10), (0, 0, 30.6), 24, 14, mat="Heart_Gilded", sh=lambda p: 0.75 + 0.3 * wob(p, 4, 3))
    for i in range(8):
        k.tongue([polar(6.6, 45 * i, 34.4), polar(11.4, 45 * i, 35.6), polar(15.6, 45 * i, 34.0)], (1.5, 1.2, 0.2), 0.5, "Trim_Gilded", up=(0, 0, 1))
    k.torus(7.6, 1.0, (0, 0, 33.6), 26, 8, mat="Trim_Gilded")
    k.plate([(-7, 6), (7, 6), (8, 0), (4.6, -9), (0, -12), (-4.6, -9), (-8, 0)], 2.4, c=0.7, M=T(39.6, 0, 1) @ RY(90) @ RZ(90), mat="Trim_Gilded")
    k.ball((4, 6, 6), (41.2, 0, -1), 14, 10, mat="Heart_Gilded")
    knuckles(k, (-28, 28), "Trim_Gilded")


# ---- Moonlit: a many-sided casket of night stone and silver; a moon stands on it, crystals break out of it

MOONLIT = [(4, 33, 52, 14), (9, 34, 53, 14), (13, 31.5, 50.5, 13), (42, 34.5, 54.5, 15), (47, 37.5, 57.5, 16), (54, 37.5, 57.5, 16)]


def facets(k, levels, mat, **kw):
    """Like loft, with the corners cut straight: eight sides."""
    loops = []
    for z, hx, hy, r in levels:
        loops.append([(hx, -hy + r, z), (hx, hy - r, z), (hx - r, hy, z), (-hx + r, hy, z), (-hx, hy - r, z), (-hx, -hy + r, z), (-hx + r, -hy, z), (hx - r, -hy, z)])
    verts = [p for loop in loops for p in loop]
    faces = [(j * 8 + i, j * 8 + (i + 1) % 8, (j + 1) * 8 + (i + 1) % 8, (j + 1) * 8 + i) for j in range(len(loops) - 1) for i in range(8)]
    faces += [tuple(reversed(range(8))), tuple(range(len(loops) * 8 - 8, len(loops) * 8))] if kw.pop("capped", True) else []
    k.put(verts, faces, mat, ang=20, **kw)


def eight(level, grow=0.0):
    z, hx, hy, r = level[:4]
    hx, hy = hx + grow, hy + grow
    return [Vector(p) for p in ((hx, -hy + r, z), (hx, hy - r, z), (hx - r, hy, z), (-hx + r, hy, z), (-hx, hy - r, z), (-hx, -hy + r, z), (-hx + r, -hy, z), (hx - r, -hy, z))]


def moonlit_body(k):
    walls = MOONLIT + [(55, 36.6, 56.6, 15.6), (55, 32.5, 52.5, 14), (30, 30, 49, 13)]
    facets(k, walls, "Starstone", capped=False)
    k.put([tuple(p) for p in eight(MOONLIT[0])], [tuple(reversed(range(8)))], "Slate", open_=True)
    for lv, r in ((MOONLIT[1], 1.7), (MOONLIT[2], 1.0), (MOONLIT[4], 1.4), ((53.6, 37.5, 57.5, 16), 1.7)):       # silver rods round it
        ring = eight(lv, 0.4)
        for a, b in zip(ring, ring[1:] + ring[:1]):
            k.sweep([a, b], r, 10, mat="Trim_Moonlit")
            k.ball(r * 2.5, a, 10, 8, mat="Trim_Moonlit")
    low, high = eight(MOONLIT[2], 0.6), eight(MOONLIT[3], 0.6)
    for a, b in zip(low, high):
        k.sweep([a, a.lerp(b, 0.5) * 1.0, b], [2.0, 1.4, 2.0], 9, mat="Trim_Moonlit")
        out = Vector((a.x, a.y, 0)).normalized()
        k.tongue([a + Vector((0, 0, -5)), a + out * 5 + Vector((0, 0, -9)), a + out * 8 + Vector((0, 0, -12.4))], (2.6, 2.2, 0.6), 0.8, "Trim_Moonlit")
    lean = math.degrees(math.atan2(3.0, 29))
    F = T(33.6, 0, 27.5) @ RY(90 - lean) @ RZ(90)                # the front, looking along +Z, X to the side, Y up
    for i, x in enumerate((-30, -15.5, 0, 15.5, 30)):             # the phases of the moon in a row
        r = (4.2, 5.4, 8.2, 5.4, 4.2)[i]
        k.lathe([(r * 0.9, 0), (r * 1.18, 0), (r * 1.18, 1.6), (r * 0.98, 2.2), (r * 0.9, 1.6)], 28, M=F @ T(x, 0, 0), closed=True, mat="Trim_Moonlit")
        if i == 2:
            k.ball((r * 1.8, r * 1.8, 5), M=F @ T(x, 0, 0.4), seg=22, rows=12, mat="Heart_Moonlit", sh=lambda p: 0.72 + 0.35 * wob(p, 3.4, 2))
        else:
            k.crescent(F @ T(x, 0, 1.0) @ RZ(180 if i < 2 else 0), r * 0.84, r * (0.75 if i in (1, 3) else 0.42), 1.8, "Heart_Moonlit", gape=(84 if i in (1, 3) else 66))
    for s in (-1, 1):
        E = T(0, s * 53.4, 28) @ RX(-90 * s)
        for x, y, r in ((-11, 5, 2.4), (0, -6, 3.4), (12, 7, 2.0), (6, 1, 1.4), (-5, 10, 1.4)):
            for a in (0, 45):
                k.box((r * (2.6 if a == 0 else 1.5), r * 0.42, 1.0), M=E @ T(x, y, 0.4) @ RZ(a), c=0, mat="Heart_Moonlit")
                k.box((r * 0.42, r * (2.6 if a == 0 else 1.5), 1.0), M=E @ T(x, y, 0.4) @ RZ(a), c=0, mat="Heart_Moonlit")
        k.crescent(T(0, s * 58, 47) @ RX(-90 * s) @ RZ(90 * s), 9.5, 4.0, 2.4, "Trim_Moonlit", gape=58)
    for sx, sy, hs in ((1, 1, (24, 16, 12)), (-1, -1, (20, 15, 11)), (1, -1, (15, 11, 8))):
        c = Vector((sx * 25.4, sy * 44.4, 1))
        for i, h in enumerate(hs):
            k.crystal(T(*(c + Vector((sx * (3 + 1.5 * i), sy * (3 - 3 * (i - 1) * (1 if i else -0.4)), 0)))) @ RX(-sy * (18 + 10 * i)) @ RY(sx * (16 + 9 * i)), 3.6 - 0.7 * i, h * 1.25)
    hinges(k, (-26, 26), "Trim_Moonlit", 8)
    hoard(k, 29, 31.4, 50.6, 4, 13)


MOONLIT_LID = [(0, 37, 57, 16), (4, 38.4, 58.4, 16), (9, 37, 57, 16), (19, 24, 44, 14), (24, 20, 40, 13)]


def moonlit_lid(k):
    facets(k, [(0, 36, 56, 15.6)] + MOONLIT_LID[1:], "Starstone", capped=False)
    k.put([tuple(p) for p in eight(MOONLIT_LID[-1])], [tuple(range(8))], "Starstone", open_=True)
    inner = [(0, 36, 56, 15.6), (0.2, 32.5, 52.5, 14), (6, 31.5, 51.5, 14), (16, 20, 40, 12)]
    loops = [eight(lv) for lv in inner]
    k.put([tuple(p) for loop in loops for p in loop], [(j * 8 + i, (j + 1) * 8 + i, (j + 1) * 8 + (i + 1) % 8, j * 8 + (i + 1) % 8)[::-1] for j in range(3) for i in range(8)] + [tuple(reversed(range(24, 32)))],
          "Leather", open_=True, ang=20, sh=0.7)
    lining(k, MOONLIT_LID, 4)
    for lv, r in ((MOONLIT_LID[1], 1.8), (MOONLIT_LID[3], 1.3), (MOONLIT_LID[4], 1.6)):
        ring = eight(lv, 0.4)
        for a, b in zip(ring, ring[1:] + ring[:1]):
            k.sweep([a, b], r, 10, mat="Trim_Moonlit")
            k.ball(r * 2.5, a, 10, 8, mat="Trim_Moonlit")
    for a, b in zip(eight(MOONLIT_LID[2], 0.4), eight(MOONLIT_LID[3], 0.4)):
        k.sweep([a, b], 1.2, 9, mat="Trim_Moonlit")
    # The moon lies tilted towards the one who looks from above, in a ring of stars.
    k.lathe([(0, 23.5), (18, 23.5), (18.6, 25), (16.6, 26.4), (0, 26.4)], 40, mat="Slate", sh=0.6)
    k.crescent(T(0, 0, 27.6) @ RZ(-90), 17.4, 9.0, 5.0, "Trim_Moonlit", gape=46)
    k.torus(18.4, 0.8, (0, 0, 26.0), 44, 7, mat="Heart_Moonlit")
    k.ball((15, 15, 10), (0, 1.8, 28), 26, 16, mat="Heart_Moonlit", sh=lambda p: 0.7 + 0.4 * wob(p, 3.6, 2))
    for s in (-1, 1):                                              # horns at both ends of the lid
        k.crescent(T(0, s * 44, 26) @ RX(90) @ RZ(90), 15, 6.0, 3.2, "Trim_Moonlit", gape=56)
        k.crystal(T(0, s * 44, 18), 3.4, 21)
        k.crystal(T(5, s * 47, 17) @ RX(-s * 22) @ RY(20), 2.4, 14)
        k.crystal(T(-5, s * 47, 17) @ RX(-s * 22) @ RY(-20), 2.4, 13)
        for x, y in ((29, 18), (29, 33), (-29, 25)):
            for a in (0, 45):
                m = T(x, s * y, 15.0) @ RY(38 if x > 0 else -38) @ RZ(a)
                k.box((6 if a == 0 else 3.2, 0.9, 1.0), M=m, c=0, mat="Heart_Moonlit")
                k.box((0.9, 6 if a == 0 else 3.2, 1.0), M=m, c=0, mat="Heart_Moonlit")
    k.box((3, 12, 10), (39.2, 0, 0.4), c=1.0, mat="Trim_Moonlit")
    k.crystal(T(41, 0, 5) @ RX(180), 2.6, 12)
    knuckles(k, (-26, 26), "Trim_Moonlit")


# ---- Storied: a furnace that keeps its own fire

STORIED = [(6, 34, 55, 8), (10, 36.5, 57, 9), (30, 37.6, 58, 9), (49, 36.5, 57, 9), (54, 37.5, 58, 9)]


def storied_body(k):
    tub(k, STORIED, 5, "Rust", "Leather", floor=14, n=5)
    ring_belt(k, STORIED, 9.5, 7, 2.4, "Trim_Storied")
    ring_belt(k, STORIED, 51.0, 6, 2.4, "Trim_Storied")
    n = 40 if k.hi else 20
    for z in (9.5, 51.0):
        hx, hy, r = half_at(STORIED, z)
        for p in walk(outline(hx + 2.6, hy + 2.6, r + 2, 6), n):
            k.rivet((p.x, p.y, z), (p.x if abs(p.x) > hx - 2 else 0, p.y if abs(p.y) > hy - 2 else 0, 0.01), 1.35, mat="Steel")
    # Fire doors in front: an arch with bars, coals behind them.
    F = T(37.8, 0, 28) @ RY(90) @ RZ(90)
    arch = [(-18, -14), (18, -14), (18, 2)] + [(18 * math.cos(math.pi * i / 12), 2 + 13 * math.sin(math.pi * i / 12)) for i in range(1, 12)] + [(-18, 2)]
    k.plate([(x * 1.0, y) for x, y in arch], 1.2, M=F @ T(0, 0, -0.2), mat="Slate", sh=0.2)
    k.sheet(lambda u, v: ((u - 0.5) * 34, -13 + 26 * v * (1 - 0.35 * (2 * u - 1) ** 2), 0.8 + 1.1 * wob((u * 30, v * 24, 0), 5, 4)), 18, 12, t=0.6, M=F, mat="Heart_Storied",
            sh=lambda p: 0.62 + 0.55 * wob(p, 4.6, 7))
    kc.Kit.sweep(k, [Vector((x, y, 0.6)) for x, y in arch + arch[:1]], 2.6, 10 if k.hi else 6, M=F, mat="Trim_Storied", up=(0, 0, 1))
    for i in range(7):
        x = -15 + 5 * i
        k.sweep(curve([(x, -13.4, 2.4), (x, -4, 4.4), (x, 4, 4.4), (x * 0.96, 12.5 - abs(x) * 0.36, 2.4)], 8), 1.05, 8, M=F, mat="Trim_Storied")
    k.sweep([(-18, -3, 4.8), (18, -3, 4.8)], 1.3, 8, M=F, mat="Steel")
    for s in (-1, 1):
        for y in (-9, 5):
            k.lathe([(1.2, -3), (2.6, -3), (2.6, 3), (1.2, 3)], 14, M=F @ T(s * 20.6, y, 1.2) @ RX(90), closed=True, mat="Steel")
        for i, z in enumerate((20, 28, 36)):                       # slits like gills beside the doors
            k.box((1.6, 15, 2.6), M=T(37.6, s * 38, z) @ RX(-s * 12), c=0.4, mat="Heart_Storied")
            k.box((3.4, 18, 1.6), M=T(38.4, s * 38, z + 2.6) @ RX(-s * 12), c=0.5, mat="Trim_Storied")
        for x in (-20, 0, 20):                                     # ribs and glow at the ends
            k.sweep(curve([(x, s * 57.4, 13), (x * 1.05, s * 61, 22), (x * 1.05, s * 61, 38), (x, s * 57.4, 48)], 12), [1.8, 2.6, 2.6, 1.8], 10, mat="Trim_Storied")
        for x in (-10, 10):
            k.box((7, 1.4, 20), (x, s * 57.9, 30), c=0.4, mat="Heart_Storied", sh=0.8)
        k.sweep(curve([(-30, s * 57, 16), (-31, s * 64, 20), (-31, s * 65, 34), (-31, s * 65, 50), (-31, s * 65, 58)], 14), 3.2, 12, mat="Trim_Storied")          # stove pipes
        k.lathe([(3.4, 57), (5.4, 59), (5.4, 62), (4.0, 62), (3.4, 60)], 18, (-31, s * 65, 0), closed=True, mat="Steel")
        k.lathe([(0, 59.6), (3.6, 59.6)][::-1], 14, (-31, s * 65, 0), mat="Heart_Storied")
        for z in (28, 44):
            k.lathe([(3.1, z - 1.4), (4.4, z - 1), (4.4, z + 1), (3.1, z + 1.4)], 16, (-31, s * 65, 0), closed=True, mat="Steel")
        for sx in (-1, 1):                                         # claw feet
            for d in (-24, 0, 24):
                a = math.radians(math.degrees(math.atan2(s, sx)) + d)
                k.tongue([(sx * 32, s * 52, 9), (sx * 32 + 7 * math.cos(a), s * 52 + 7 * math.sin(a), 8), (sx * 32 + 10 * math.cos(a), s * 52 + 10 * math.sin(a), 0.6)], (3.0, 2.2, 0.8), 0.9, "Trim_Storied")
    k.dial(T(38.6, 0, 47.6) @ RY(90) @ RZ(90), 5.0, 120, "Trim_Storied")
    k.chain(curve([(39, -30, 48), (43, -20, 40), (43.6, 0, 36.5), (43, 20, 40), (39, 30, 48)], 20), 2.0, mat="Steel")
    k.tag((43.8, -18, 41.4), 9, turn=80)
    k.tag((43.4, 24, 43.6), 7, turn=100)
    hinges(k, (-26, 26), "Trim_Storied", 9)
    hoard(k, 28, 33.4, 53.8, 5, 6)


STORIED_LID = [(0, 37, 57.6, 9), (4, 38, 58.4, 9), (9, 36.6, 57.6, 9), (15, 32.6, 56, 9), (20.4, 26, 54, 9), (24.4, 17, 52, 9), (26.4, 7, 50, 6)]


def storied_lid(k):
    dome(k, STORIED_LID, 4, "Rust", "Leather", 5)
    lining(k, STORIED_LID, 4)
    ring_belt(k, STORIED_LID, 3.4, 5.6, 2.0, "Trim_Storied")
    paths = {}
    for y in (-50, -25, 0, 25, 50):
        paths[y] = curve(across(STORIED_LID, y, 0.9), 30 if k.hi else 12)
        belt(k, paths[y], 6, 2.0, "Trim_Storied")
        for i in range(1, 11, 1 if k.hi else 2):
            p = curve(across(STORIED_LID, y, 2.2), 12)[i]
            k.rivet(tuple(p), (p.x * 0.03, 0, 1), 1.4, mat="Steel")
    for y in (-37.5, -12.5, 12.5, 37.5):                            # the fire shows between the straps
        for s in (-1, 1):
            k.sheet(lambda u, v, y=y, s=s: (s * lerp(12, 29, v), y + (u - 0.5) * 11 * (1 - 0.5 * v), lerp(26.2, 18.8, v) + 0.6 + 0.5 * wob((u * 9, v * 14, y), 4, 3)), 7, 9, t=1.0, mat="Heart_Storied",
                    sh=lambda p: 0.62 + 0.5 * wob(p, 3.8, 9))
            k.sweep([(s * 11.4, y - 7, 27), (s * 30, y - 3.8, 19.2)], 0.9, 7, mat="Trim_Storied")
            k.sweep([(s * 11.4, y + 7, 27), (s * 30, y + 3.8, 19.2)], 0.9, 7, mat="Trim_Storied")
    for i in range(9):                                              # a comb of flames along the ridge
        y = -44 + 11 * i
        tall = 9 + 9 * math.exp(-(y / 26) ** 2) + (1.6 if i % 2 else -1.2)
        for s in (-1, 1):
            k.tongue([(s * 1.4, y - 4, 25.4), (s * 3.2, y - 2, 27.4 + tall * 0.35), (s * 1.0, y + 1.0, 27 + tall * 0.7), (s * 2.0, y + 6.5, 27 + tall)], (1.6, 3.6, 2.2, 0.2), 0.34, "Trim_Storied", up=(0, 1, 0))
        k.tongue([(0, y - 2, 25.6), (0, y - 1, 26 + tall * 0.4), (0, y + 3, 26.6 + tall * 0.8)], (2.2, 2.6, 0.2), 0.6, "Heart_Storied", up=(0, 1, 0))
    k.box((3, 13, 11), (39.4, 0, 0.4), c=1.0, mat="Trim_Storied")
    k.lathe([(3.2, 0), (4.6, 0.6), (4.6, 2.2), (3.2, 2.6)], 18, M=T(40.6, 0, 0) @ RY(90), closed=True, mat="Steel")
    k.ball(5.4, (41, 0, 0), 12, 8, mat="Heart_Storied")
    knuckles(k, (-26, 26), "Trim_Storied")


# ---- Matched: a strongbox of the deep, bolted, with the sea behind its windows

MATCHED = [(5, 33, 53, 12), (9, 36, 56, 13), (14, 37, 57, 13), (46, 37, 57, 13), (51, 38, 58, 13), (54, 38, 58, 13)]


def porthole(k, M, r, bolts_=8, fish=True):
    """A window with water behind it: rim, screws, light and something that swims in it."""
    k.lathe([(r, -2), (r * 1.34, -1.4), (r * 1.34, 1.4), (r * 1.18, 2.8), (r, 2.2)], 36, M=M, mat="Trim_Matched", closed=True)
    k.lathe([(0, -0.6), (r * 1.02, -0.6)][::-1], 28, M=M, mat="Heart_Matched", sh=lambda p: 0.52 + 0.45 * wob(p, r * 0.5, 4))
    k.torus(r * 1.0, r * 0.07, (0, 0, 1.8), 36, 7, M=M, mat="Brass")
    for i in range(bolts_):
        k.bolt(M @ Vector(polar(r * 1.22, 360 * i / bolts_, 2.2)), M.to_3x3() @ Vector((0, 0, 1)), r * 0.10)
    if fish:
        for x, y, s, turn in ((0.12, 0.30, 1.35, 8), (-0.36, -0.16, 0.9, -12), (0.34, -0.42, 0.7, 4)):
            m = M @ RZ(90) @ T(r * x, r * y, 0.6) @ RZ(turn)
            k.ball((r * 0.52 * s, r * 0.20 * s, r * 0.14 * s), M=m, seg=12, rows=8, mat="Slate", sh=0.3)
            k.plate([(-r * 0.22 * s, 0), (-r * 0.42 * s, r * 0.14 * s), (-r * 0.36 * s, 0), (-r * 0.42 * s, -r * 0.14 * s)], 0.5, M=m, mat="Slate", sh=0.3)
    if k.hi:
        kc.Kit.lathe(k, [(r * 0.99, 1.4), (r * 0.8, 2.6), (r * 0.45, 3.7), (0, 4.1)], 36, M=M, mat="Pane", ang=80)


def matched_body(k):
    tub(k, MATCHED, 6, "Steel", "Slate", floor=14, n=6)
    ring_belt(k, MATCHED, 11.0, 6, 2.2, "Trim_Matched")
    ring_belt(k, MATCHED, 50.6, 6, 2.2, "Trim_Matched")
    for z in (18.6, 43.0):                                          # tubes of light round the whole box, held by clamps
        hx, hy, r = half_at(MATCHED, z)
        pts = [Vector((p[0], p[1], z)) for p in outline(hx + 2.0, hy + 2.0, r + 2, 8)]
        kc.Kit.sweep(k, pts + pts[:1], 1.5, 10 if k.hi else 6, mat="Heart_Matched", sh=lambda p: 0.75 + 0.35 * wob(p, 8, 2))
        for x in (-24, 24):
            for s in (-1, 1):
                k.box((4, 5.4, 6), (x, s * (hy + 1.6), z), c=0.9, mat="Trim_Matched")
        for y in (-42, -21, 21, 42):
            for s in (-1, 1):
                k.box((5.4, 4, 6), (s * (hx + 1.6), y, z), c=0.9, mat="Trim_Matched")
    for sx in (-1, 1):
        for sy in (-1, 1):                                           # corner posts with a wave breaking at the top
            m = T(sx * 34, sy * 54, 0)
            k.lathe([(0, 0), (8, 0), (9, 1.6), (8, 5), (6, 7), (5.4, 30), (6.2, 46), (7.2, 50), (7.2, 53), (0, 53.6)], 22, M=m, mat="Trim_Matched")
            k.volute(m @ T(0, 0, 29) @ RZ(math.degrees(math.atan2(sy, sx))) @ RX(90) @ T(5.4, 4, 0) @ SC(1, 1, 1.7), 10, 1.05, 0.19, "Trim_Matched", stem=0.9)
    porthole(k, T(38.2, 0, 30) @ RY(90), 11.5)
    for s in (-1, 1):                                                # turning wheels of the locks
        W = T(39.4, s * 31, 30.6) @ RY(90)
        k.lathe([(0, -2), (6, -2), (6.6, 0), (4, 1.6), (0, 1.8)], 20, M=W, mat="Trim_Matched")
        k.torus(8.4, 1.15, (0, 0, 4.4), 30, 8, M=W, mat="Brass")
        for i in range(5):
            k.sweep([(0, 0, 3.6), polar(8.4, 72 * i + 12, 4.4)], [1.3, 0.8], 8, M=W, mat="Brass")
        k.lathe([(2.6, 0), (2.6, 4), (1.6, 5.4), (0, 5.6)], 14, M=W, mat="Steel")
        porthole(k, T(0, s * 57.6, 31) @ RX(-90 * s), 9.5, 6, False)
        k.sweep(curve([(-17, s * 57, 38), (-18, s * 64, 36), (0, s * 65.4, 47.4), (18, s * 64, 36), (17, s * 57, 38)], 18), 1.8, 10, mat="Trim_Matched")
    hinges(k, (-26, 26), "Trim_Matched", 9)
    hoard(k, 28, 32, 52, 5, 8)


MATCHED_LID = [(0, 37.4, 57.4, 13), (4, 38.4, 58.4, 13), (9, 38, 58, 13), (14, 34, 54, 13), (17, 28, 48, 13), (18, 20, 40, 12)]


def matched_lid(k):
    dome(k, MATCHED_LID, 6.5, "Steel", "Slate", 6)
    lining(k, MATCHED_LID, 6.5)
    ring_belt(k, MATCHED_LID, 4.6, 6.4, 2.0, "Trim_Matched")
    ring_belt(k, MATCHED_LID, 9.4, 1.6, 1.6, "Heart_Matched")
    k.lathe([(27, 14), (28.6, 16), (27.6, 20), (24, 22.4), (21.6, 22)], 48, closed=True, mat="Trim_Matched")
    porthole(k, T(0, 0, 21), 19.0, 12)
    for a in (0, 90):                                                # a cage over the glass
        k.sweep([polar(25 * math.cos(math.pi * i / 14), a, 21.6 + 11.5 * math.sin(math.pi * i / 14)) for i in range(15)], 1.4, 9, mat="Trim_Matched")
    k.lathe([(0, 31.4), (4.6, 31.4), (5.2, 33), (3.0, 35), (0, 35.4)], 20, mat="Trim_Matched")
    for s in (-1, 1):
        for x in (-19, 19):                                          # waves run at the glass from both ends
            k.volute(T(x, s * 42, 17.4) @ RZ(90 * s) @ RX(90) @ SC(-1, 1, 2.0), 11, 1.05, 0.17, "Trim_Matched", stem=0.35)
        k.volute(T(0, s * 45, 17) @ RZ(90 * s) @ RX(90) @ SC(-1, 1, 2.2), 14, 1.1, 0.17, "Trim_Matched", stem=0.35)
        k.vial(T(26, s * 47 - 9 * s, 16.4) @ RX(-90 * s), 1.9, 18, "Trim_Matched")
        k.vial(T(-26, s * 47 - 9 * s, 16.4) @ RX(-90 * s), 1.9, 18, "Trim_Matched")
        k.box((8, 12, 11), (37.6, s * 31, 2.4), c=1.6, mat="Trim_Matched")
        k.bolt((41.8, s * 31, 2.4), (1, 0, 0), 2.6)
    k.box((4, 16, 9), (38.8, 0, 1.4), c=1.2, mat="Trim_Matched")
    knuckles(k, (-26, 26), "Trim_Matched")


# ---- Abyssal: it has teeth, and it looks back

ABYSSAL = [(6, 32, 50, 12), (12, 36, 55, 13), (26, 38, 57, 13), (40, 36.4, 56, 13), (50, 35.6, 55.4, 13), (54, 37, 57, 13)]


def ribs(k, levels, count, thick, mat, bend=0.0, z0=0.0, z1=99.0, shift=0.5, grow=0.8, wide=(0.7, 1.0, 0.8, 1.1)):
    for i in range(count):
        a = 360 * (i + shift) / count
        pts = [rim_point(lv, a + bend * lv[0], grow) for lv in levels if z0 <= lv[0] <= z1]
        k.sweep(curve(pts, 12), [thick * w for w in wide], 7, mat=mat)


def teeth(k, levels, z, count, tall, up, mat="Bone"):
    """A row of fangs on a rim, leaning a little inwards. They are uneven, as teeth are."""
    lv = half_at(levels, z)
    pts = outline(lv[0] - 2.0, lv[1] - 2.0, lv[2] - 2, 8)
    long_ = [0.0]
    for a, b in zip(pts, pts[1:] + pts[:1]):
        long_.append(long_[-1] + math.dist(a, b))
    for i in range(count):
        d = long_[-1] * (i + 0.5) / count
        j = next(q for q in range(len(pts)) if long_[q + 1] >= d)
        a, b = Vector(pts[j]), Vector(pts[(j + 1) % len(pts)])
        p = a.lerp(b, (d - long_[j]) / max(1e-6, long_[j + 1] - long_[j]))
        if p.x < -lv[0] + 7:                                     # none along the hinge
            continue
        h = tall * (0.72 + 0.28 * math.sin(i * 2.4)) * (1.25 if p.x > lv[0] - 6 else 0.9)
        way = Vector((p.x, p.y, 0)).normalized()
        base = Vector((p.x, p.y, z))
        k.tongue([base - way * 0.6, base + way * 1.2 + Vector((0, 0, up * h * 0.55)), base - way * 0.8 + Vector((0, 0, up * h))], (h * 0.20, h * 0.15, 0.1), 0.8, mat)


def abyssal_body(k):
    tub(k, ABYSSAL, 5, "Basalt", "Rust", floor=14, n=6)
    ribs(k, ABYSSAL, 18, 2.7, "Trim_Abyssal", 0.35)
    ring_belt(k, ABYSSAL, 51.6, 5.2, 2.6, "Trim_Abyssal")
    ribs(k, ABYSSAL[1:-1], 18, 1.0, "Heart_Abyssal", 0.35, shift=0.0, grow=0.1, wide=(0.3, 1.0, 0.7, 0.3))        # red light deep between the ribs
    teeth(k, ABYSSAL, 53.6, 28, 8.5, 1)
    k.eye(T(39.2, 0, 32) @ RY(90), 9.5)
    for sx in (-1, 1):
        for sy in (-1, 1):                                            # it stands on coiled arms
            m = T(sx * 31, sy * 50, 0) @ RZ(math.degrees(math.atan2(sy, sx)))
            path = [(-2, 0, 30), (6, 0, 24), (9, 0, 12), (11, 2, 4.4), (15, 7, 3.2), (13, 13, 3.0), (7, 12, 3.4), (8, 7.4, 4.4)]
            k.sweep(curve(path, 26), [4.4, 4.6, 4.2, 3.4, 2.6, 1.8, 0.8], 11, M=m, mat="Trim_Abyssal")
            line = curve(path, 40)
            for i in range(9, 36, 4 if k.hi else 8):                    # suckers glow on the inside of the bend
                p, d = line[i], (line[i + 1] - line[i - 1]).normalized()
                side = d.cross(Vector((0, 0, 1)))
                side = side.normalized() if side.length > 0.2 else Vector((1, 0, 0))
                r = 1.5 * (1 - i / 48)
                k.lathe([(r, 0), (r, 0.5), (r * 0.6, 0.8), (0, 0.4)], 12, M=m @ aim(side, p + side * (3.7 * (1 - i / 52))), mat="Heart_Abyssal")
            for i in (4, 10, 16):
                p = curve(path, 26)[i]
                k.tongue([p + Vector((2.6, 0, 1)), p + Vector((6.6, 0, 3.4)), p + Vector((8.8, 0, 8.4))], (1.7, 1.2, 0.1), 0.8, "Trim_Abyssal", M=m)
    for s in (-1, 1):                                                  # hooks hold the lid down
        k.tongue([(37, s * 24, 28), (44, s * 25, 38), (45, s * 25, 50), (40.5, s * 24.6, 58)], (3.0, 2.8, 2.0, 0.2), 0.8, "Trim_Abyssal")
        k.chain(curve([(39.6, s * 11, 30), (42, s * 17, 26), (42, s * 28, 27), (38.6, s * 40, 38), (30, s * 57, 44)], 18), 1.8, mat="Trim_Abyssal")
    hinges(k, (-26, 26), "Trim_Abyssal", 9)
    hoard(k, 29, 34, 53, 6, 9)


ABYSSAL_LID = [(0, 36.6, 56.6, 13), (4, 38, 58, 13), (10, 37, 57, 13), (17, 32, 53, 13), (22, 25, 47, 13), (26, 15, 38, 11), (27.4, 6, 28, 5)]


def abyssal_lid(k):
    dome(k, ABYSSAL_LID, 8.0, "Basalt", "Rust", 6)
    ring_belt(k, ABYSSAL_LID, 3.6, 5.2, 2.4, "Trim_Abyssal")
    lining(k, ABYSSAL_LID, 8.0)
    ribs(k, ABYSSAL_LID, 14, 2.5, "Trim_Abyssal", 0.4, 3.0)
    teeth(k, ABYSSAL_LID, 0.8, 34, 6.4, -1)
    k.eye(T(9, 0, 25.6) @ RY(26), 13.0)                                  # the great eye looks to the front and up
    for i in range(12):                                                 # veins run from it to the rim
        a = 30 * i + 8
        pts, r0 = [], 14
        for t in (0.0, 0.33, 0.66, 1.0):
            r = lerp(r0, 52 if abs(math.sin(math.radians(a))) > 0.6 else 36, t)
            q = polar(r, a + 9 * math.sin(3 * t + i))
            x, y = 9 * (1 - t) + q[0], q[1]
            z = height_at(ABYSSAL_LID, x, y)
            if z is None:
                break
            pts.append((x, y, z + 0.7))
        if len(pts) > 2:
            k.sweep(curve(pts, 12), [1.1, 0.9, 0.5, 0.3], 7, mat="Heart_Abyssal")
    for s in (-1, 1):                                                  # a crown of horns, longest at the ends
        for i, (y, tall) in enumerate(((20, 11), (33, 17), (46, 24))):
            for x in (-1, 1):
                b = Vector((x * lerp(16, 26, i / 2), s * y, lerp(23, 17, i / 2)))
                k.tongue([b - Vector((x * 0.5, s * 0.3, 0.6)), b + Vector((x * 4, s * 3, tall * 0.35)), b + Vector((x * 5, s * 7, tall * 0.8)), b + Vector((x * -1, s * 11, tall * 1.25))],
                         (3.4, 3.0, 1.8, 0.1), 0.85, "Trim_Abyssal")
                k.torus(3.1, 0.5, M=T(*(b + Vector((x * 0.6, s * 0.5, 0.6)))) @ RX(-s * 24) @ RY(x * 40), seg=16, sides=6, mat="Heart_Abyssal")
    for i in range(5):                                                  # and a spine down the back
        x = -10 - 6.4 * i
        k.tongue([(x + 3, 0, 26 - 2.6 * i), (x - 1, 0, 31 - 2.6 * i), (x - 7, 0, 36.5 - 3.4 * i)], (2.4, 1.9, 0.1), 0.6, "Trim_Abyssal")
    k.box((3, 10, 8), (39.0, 0, 1.0), c=1.0, mat="Trim_Abyssal")
    knuckles(k, (-26, 26), "Trim_Abyssal")


CHESTS = {"Plain": (plain_body, plain_lid), "Etched": (etched_body, etched_lid), "Gilded": (gilded_body, gilded_lid), "Moonlit": (moonlit_body, moonlit_lid),
          "Storied": (storied_body, storied_lid), "Matched": (matched_body, matched_lid), "Abyssal": (abyssal_body, abyssal_lid)}


# ---------------------------------------------------------------- Things of rooms
# The old builder runs first, through the finer tools above; these functions add what one sees on a second look. Same grip, same floor plan.

def pipes(k, paths, r, mat="Brass", clamps=2):
    for path in paths:
        pts = curve(path, 24 if k.hi else 9)
        k.sweep(pts, r, 9, mat=mat)
        for i in range(clamps):
            j = int((i + 1) * len(pts) / (clamps + 1))
            d = (pts[min(j + 1, len(pts) - 1)] - pts[j - 1]).normalized()
            k.torus(r * 1.25, r * 0.38, M=aim(d, pts[j]), seg=14, sides=6, mat="Steel")
        for end, nxt in ((pts[0], pts[1]), (pts[-1], pts[-2])):
            k.lathe([(r * 0.9, 0), (r * 1.7, 0), (r * 1.7, r * 0.8), (r * 0.9, r * 1.1)], 14, M=aim((nxt - end).normalized(), end), closed=True, mat="Steel")


def train(k, M, wheels, t=1.8):
    """Wheels that mesh: (x, y, radius, teeth, turn, metal)."""
    for i, (x, y, r, teeth, turn, mat) in enumerate(wheels):
        k.gear(r, teeth, t, hole=0.3, spokes=5 if r > 7 else 4 if r > 5 else 0, M=M @ T(x, y, t * 0.6 * (i % 2)) @ RZ(turn), mat=mat)
        k.lathe([(0, 0), (r * 0.20, 0), (r * 0.20, t * 2.0), (r * 0.12, t * 2.4), (0, t * 2.4)], 12, M=M @ T(x, y, 0), mat="Steel")


def t_crate(k):
    for r in range(4):
        m = RZ(90 * r)
        for y in (-34, 34):                                  # iron straps with nails, bent round the foot
            k.box((1.5, 5, 70), M=m @ T(42.4, y * 0.62 if r else y * 0.78, 44), c=0.4, mat="Rust")
            for z in (14, 30, 58, 74):
                k.rivet(m @ Vector((43.4, y * 0.62 if r else y * 0.78, z)), m.to_3x3() @ Vector((1, 0, 0)), 1.2, mat="Steel")
        for z in (25, 42, 59):                               # knots and nail holes in the boards
            for _ in range(2):
                y = k.rng.uniform(-22, 22)
                if r:
                    k.torus(1.6, 0.35, M=m @ T(41.8, y, z + k.rng.uniform(-5, 5)) @ RY(90) @ SC(1, 1.7, 1), seg=12, sides=5, mat="Wood", sh=0.55)
    W = T(45.4, 0, 42) @ RY(90)
    k.torus(17.6, 0.7, (0, 0, 0), 36, 6, M=W, mat="Steel")
    k.ball((2.4, 3.4, 2.8), (46.6, 5.6, 45.6), 10, 7, mat="Amber", sh=1.1)                 # its eye
    k.ball((1.0, 1.0, 2.2), (47.8, 5.6, 45.6), 8, 6, mat="Slate", sh=0.05)
    for i in range(7):                                       # suckers along the arm
        p = curve([(43.6, -9, 34), (46.6, -3, 31.2), (47.4, 6, 34), (47.0, 8.4, 41)], 9)[1 + i]
        k.torus(0.9, 0.3, M=T(*p) @ RY(90), seg=9, sides=5, mat="Shell")
    k.dial(T(45.4, 26, 64) @ RY(90) @ RZ(90), 5.0, 70)
    pipes(k, [[(45.6, 26, 59), (47, 27, 52), (46, 22, 46)]], 0.9, clamps=1)
    k.tag((46.4, -26, 66), 11, turn=80)
    k.sheet(lambda u, v: (43.6 + 0.3 * wob((u * 9, v * 9, 1), 3, 1), -34 + 16 * u, 15 + 11 * v), 6, 5, t=0.3, mat="Paper")      # a label with stamps
    for i in range(4):
        k.box((0.3, k.rng.uniform(7, 12), 0.8), (44.2, -26, 17.4 + 2.1 * i), c=0, mat="Slate", sh=0.2)
    for s in (-1, 1):
        k.rope([(-15, s * 42.6, 64), (-13, s * 45.6, 56), (0, s * 46.0, 51), (13, s * 45.6, 56), (15, s * 42.6, 64)], 1.5)
        k.box((22, 1.2, 14), (0, s * 43.4, 30), c=0.3, mat="Brass")
        for x in (-8.4, 8.4):
            k.screw((x, s * 44, 30), (0, s, 0), 1.1)
        k.gear(5.2, 12, 0.9, hole=0.4, spokes=5, M=T(0, s * 44.2, 30) @ RX(-90 * s), mat="Rust")


def t_lid(k):
    knobs = 8 if k.hi else 4
    for i in range(knobs):
        k.rivet(polar(8.4, 360 * i / knobs, 12.8), (0, 0, 1), 0.9, mat="Steel")
    k.gear(12.5, 24, 1.2, hole=0.76, spokes=0, M=T(0, 0, 11.0), mat="Rust")
    k.sheet(lambda u, v: (8 + 19 * u, 14 + 25 * v, 12.4 + 0.5 * wob((u * 9, v * 9, 3), 4, 2)), 7, 7, t=0.35, mat="Paper")
    for i in range(5):
        k.box((0.9, k.rng.uniform(13, 20), 0.2), (11 + 3.2 * i, 26, 13.4), c=0, mat="Slate", sh=0.2)
    k.lathe([(0, 0), (2.4, 0.2), (2.0, 1.1), (0, 1.2)], 14, (24, 35, 13.2), mat="Leather")
    for y in (-22, 22):
        for x in (-40, -32, -24):
            k.screw((x, y, 12.6), (0, 0, 1), 1.1, turn=x * 9 + y)
    k.rope([(-41, -14, 12), (-14, -40, 12.6), (12, -41, 12), (38, -22, 12)], 1.2)
    for x in (-24, 24):
        k.box((9.6, 2.4, 1.2), (x, 0, 12.6), c=0.3, mat="Rust")
    for a in range(4):                                       # caps over the corners, where three old boxes end in one plane
        k.box((11.8, 11.8, 9.6), M=RZ(90 * a) @ T(39.5, 39.5, 6.2), c=1.2)
        k.rivet(RZ(90 * a) @ Vector((45.4, 39.5, 6)), RZ(90 * a).to_3x3() @ Vector((1, 0, 0)), 1.3, mat="Steel")
    k.box((3.6, 10.8, 12), (43.6, 0, 6.8), c=0.8)


def t_urn(k):
    for i in range(8):                                       # a frieze of small waves on the shoulder, eight tear drops on the belly
        k.volute(aim(polar(1, 45 * i, 0.46), polar(20.6, 45 * i, 61.2)) @ RZ(90), 5.2, 1.1, 0.15, "Brass", stem=0.7)
        m = RZ(45 * i + 22) @ T(27.0, 0, 37) @ RY(90)
        k.lathe([(2.6, -0.6), (3.8, 0), (3.6, 0.9), (2.6, 1.1)], 16, closed=True, M=m @ SC(1.5, 1, 1), mat="Brass")
        k.ball((7.4, 4.8, 2.4), M=m, seg=12, rows=7, mat="Amber", sh=0.85)
    for z, r in ((20, 16.8), (55.5, 25.2), (64.4, 17.0)):
        k.torus(r, 0.7, (0, 0, z), 36, 7)
    for i in range(20 if k.hi else 10):
        k.ball(1.9, polar(17.3, (18 if k.hi else 36) * i, 71.4), 8, 6)
    for s in (-1, 1):                                        # rings through the ears, and a chain that holds the lid
        k.torus(5.0, 0.9, M=T(0, s * 27.6, 36) @ RY(90) @ RX(8), seg=20, sides=7, mat="Steel")
        k.chain(curve([(0, s * 7, 83), (2, s * 17, 80), (3, s * 24, 73), (0, s * 27, 67)], 12), 1.2, mat="Steel")
    k.gear(8.4, 16, 1.4, hole=0.5, spokes=0, M=T(0, 0, 80.6))
    k.sweep(curve([(18, 0, 20), (25.8, 2, 33), (27.4, -2, 43)], 9), [0.25, 0.7, 0.3], 6, mat="Slate", sh=0.15)     # a crack somebody has stapled
    for t in (0.3, 0.6):
        p = curve([(18.6, 0, 20), (26.4, 2, 33), (28, -2, 43)], 11)[int(10 * t)]
        k.box((1.2, 6, 1.2), tuple(p), c=0.3, mat="Steel")


def t_shrine(k):
    ring = 18
    for i in range(ring):                                    # stones of the step, signs between them
        a = 360 * i / ring
        k.stone((9, 16, 4.4), M=RZ(a) @ T(59, 0, 12.4), r=0.9, rough=0.3, grid=9, mat="Slate", sh=k.rng.uniform(0.8, 1.05))
        if i % 3 == 0:
            k.crescent(RZ(a + 10) @ T(53.4, 0, 18) @ RY(90), 3.6, 1.8, 1.0, "Amber", gape=60)
    for i in range(3):
        m = RZ(120 * i + 60)
        for t, w in ((0.14, 16.5), (0.52, 11), (0.80, 7.6)):  # bronze clasps round the leaning stones
            x = lerp(44, 40, t) - 34 * t ** 2.6
            d = lerp(12, 4.6, t)
            loop = [m @ Vector((x + (d + 1.1) * math.cos(TAU * j / 28) / max(abs(math.cos(TAU * j / 28)), abs(math.sin(TAU * j / 28))) ** 0.55,
                                (w + 0.5) * math.sin(TAU * j / 28) / max(abs(math.cos(TAU * j / 28)), abs(math.sin(TAU * j / 28))) ** 0.55, 16 + 184 * t)) for j in range(29)]
            k.sweep(loop, 1.3, 8, mat="Brass")
        line = curve([m @ Vector((lerp(44, 40, t) - 34 * t ** 2.6 + lerp(12, 4.6, t) + 0.7, 5 * math.sin(t * 13), 16 + 184 * t)) for t in (0.04, 0.2, 0.36, 0.52, 0.68, 0.84)], 26 if k.hi else 10)
        k.sweep(line, lambda t: 0.4 + 0.9 * math.sin(math.pi * t), 7, mat="Amber")          # a vein of light on the outside
        k.chain(curve([m @ Vector((27, 0, 152)), m @ Vector((25, 0, 132)), m @ Vector((23.6, 0, 116))], 9), 1.7)
        k.lathe([(0, 0), (3.6, 1.4), (4.2, 5), (2.2, 9), (0.8, 11), (0, 11)], 14, M=m @ T(23.6, 0, 104))             # little bells
        k.ball(1.7, m @ Vector((23.6, 0, 103.4)), 8, 6, mat="Steel")
        for j in range(4):                                   # stubs of candles that others have left
            a, r = 120 * i + 14 * j - 20, 52.5 - 2 * (j % 2)
            h = (9, 5.5, 7.4, 4)[j]
            p = Vector(polar(r, a, 14.4))
            k.lathe([(2.9, 0), (2.5, 0.8), (2.2, h), (1.6, h + 0.2), (0, h - 0.7)], 12, tuple(p), mat="Bone")
            k.ball((1.4, 1.4, 3.4), (p.x, p.y, p.z + h + 1.8), 8, 7, mat="Amber", sh=1.1)
    for i in range(12):                                      # beads and flutes on the bowl
        k.sweep([polar(10.4, 30 * i, 62.4), polar(18.4, 30 * i, 67.2), polar(26, 30 * i, 78)], [0.6, 1.0, 0.8], 7)
        k.ball(2.4, polar(27.2, 30 * i + 15, 81), 9, 7)
    for a in (0, 90):                                        # two rings more round the light, with stones that circle it
        k.torus(17.4, 0.7, M=T(0, 0, 94) @ RZ(a + 20) @ RX(62), seg=34, sides=7)
        k.ball(4.0, (T(0, 0, 94) @ RZ(a + 20) @ RX(62)) @ Vector((17.4, 0, 0)), 12, 8, mat="Crystal")


def t_lever(k):
    for s in (-1, 1):
        M = T(0, s * 16.2, 96) @ RX(-90 * s)
        train(k, M, ((-9, -3, 6.6, 14, 0, "Brass"), (3.4, -6.6, 6.2, 13, 8, "Rust"), (12.6, 1.4, 5.2, 11, 4, "Brass")), 1.3)
        k.coil((-18, s * 17.4, 66), (-18, s * 17.4, 92), 1.9, 10, 0.5, mat="Steel")
        k.sweep([(-18, s * 17.4, 62), (-18, s * 17.4, 96)], 0.8, 8, mat="Steel")
        for i in range(7):                                   # teeth on the quadrant
            a = 24 + 22 * i
            k.box((1.6, 1.6, 3.2), M=T(28.6 * math.cos(math.radians(a)), s * 13, 78 + 28.6 * math.sin(math.radians(a))) @ RY(90 - a), c=0.3, mat="Steel")
        k.sweep(curve([(8, s * 8, 22), (15, s * 12, 34), (14, s * 13, 50), (9, s * 12, 57)], 12), 1.4, 9, mat="Brass")
    for i in range(8):
        k.bolt(polar(20.4, 45 * i + 22, 12), (0, 0, 1), 1.7)
        k.sweep([polar(10.0, 45 * i, 26), polar(10.0, 45 * i, 33)], 0.8, 7, mat="Rust")
        k.sweep([polar(10.0, 45 * i, 41), polar(10.0, 45 * i, 51)], 0.8, 7, mat="Rust")
    k.box((50.8, 50.8, 2.4), (0, 0, 1.9), c=0.6, mat="Slate", sh=0.8)
    k.dial(T(-20.4, 0, 72) @ RY(-90) @ RZ(90), 7.0, 30)
    k.vial(T(-15, 0, 100) @ RY(-14), 2.2, 13)
    k.lathe([(3.4, 0), (4.4, 0.4), (4.4, 2.0), (3.4, 2.4)], 18, (0, 0, 115.4), closed=True, mat="Steel")


def t_leverarm(k):
    for z in (14, 20, 26):
        k.torus(3.5, 0.5, (0, 0, z), 18, 7, mat="Steel")
    k.sweep(spin_path(3.4, 34, 48, 1.5), 0.7, 6, mat="Leather")
    for i in range(6):
        k.sweep([polar(4.6, 60 * i, 64.6), polar(8.2, 60 * i, 71), polar(4.6, 60 * i, 77.4)], [0.5, 0.75, 0.5], 7, mat="Brass")
    k.lathe([(0, 77.6), (3.4, 77.8), (3.8, 78.8), (2.0, 80), (0, 80.4)], 16, mat="Brass")
    k.sweep([(4.2, 0, 10), (5.4, 0, 30), (4.4, 0, 50)], 0.8, 8, mat="Steel")
    for s in (-1, 1):
        k.bolt((0, s * 5, 6), (0, s, 0), 2.4)


def t_valve(k):
    m = RY(90)
    for i in range(15 if k.hi else 10):                      # grips, worn bright
        a = 360 * i / (15 if k.hi else 10)
        k.lathe([(4.7, -1.8), (5.5, -1.2), (5.5, 1.2), (4.7, 1.8)], 14, M=m @ RZ(a) @ T(39.5, 0, 2) @ RX(90), closed=True, mat="Steel")
    for i in range(5):
        k.lathe([(3.4, -1.2), (4.4, -0.8), (4.4, 0.8), (3.4, 1.2)], 14, M=m @ RZ(72 * i) @ T(24, 0, 3.6) @ RY(90), closed=True, mat="Rust")
        k.bolt(m @ Vector(polar(7.4, 72 * i + 36, 7.0)), (1, 0, 0), 1.1)
        k.plate(arc_band(26, 29, 72 * i + 1, 72 * i + 71, 14), 1.6, M=m @ T(0, 0, 3), c=0.4, mat="Rust")
    k.torus(13.6, 1.0, (0, 0, 3.6), 30, 8, M=m, mat="Steel")
    for i in range(12):
        k.box((1.6, 1.0, 1.2), M=m @ RZ(30 * i) @ T(8.6, 0, 6.2), c=0.2, mat="Amber")


def t_hatch(k):
    n = 24
    for i in range(n):                                       # dovetailed stones round the rim
        a = 360 * i / n
        k.stone((17, 40, 9), M=RZ(a) @ T(168.5, 0, 15.6), r=1.4, rough=0.6, grid=15, mat="Slate", sh=k.rng.uniform(0.78, 1.04))
        k.box((9, 3.2, 1.2), M=RZ(a + 7.5) @ T(158, 0, 23.4), c=0.3)
    for i in range(72):                                      # a toothed ring inside the rim, which the small wheels drive
        k.box((4.4, 5.4, 3.2), M=RZ(5 * i) @ T(121.4, 0, 33), c=0.6, mat="Rust")
    for i in range(8):                                       # small wheels that drive the blades, and a light by each
        a = 45 * i
        train(k, RZ(a + 22.5) @ T(136, 0, 40.8), ((0, 0, 9.5, 18, 0, "Brass"),), 2.4)
        k.sweep([RZ(a) @ Vector(p) for p in ((112, 26, 27.6), (84, 34, 29), (52, 42, 28.6))], [1.5, 2.1, 1.5], 9, mat="Rust")
        k.bolt(RZ(a) @ Vector((84, 34, 30.4)), (0, 0, 1), 2.6)
        for s in (0, 1, 2):                                  # engraved rays on every blade
            k.sweep([RZ(a + 0.0) @ Vector((x, 12 + 7 * s + 0.12 * x, 24.6 + 0.02 * x)) for x in (100, 80, 60 - 6 * s)], [0.3, 0.8, 0.3], 6, mat="Amber")
        k.lathe([(4.6, 0), (6, 0.6), (6, 3), (4.6, 3.6)], 18, M=RZ(a) @ T(143, 0, 40), closed=True)
        k.ball((8.6, 8.6, 6), RZ(a) @ Vector((143, 0, 41.4)), 14, 8, mat="Amber")
    for i in range(40 if k.hi else 20):
        k.rivet(polar(147, 9 * i if k.hi else 18 * i, 36.6), (0.4 * math.cos(math.radians(9 * i)), 0.4 * math.sin(math.radians(9 * i)), 1), 1.6, mat="Steel")
    for i in range(10):
        k.torus(4.6, 0.7, M=T(0, 0, 52) @ RZ(36 * i + 18) @ T(34, 0, 0) @ RX(90), seg=16, sides=7, mat="Steel")
    k.gear(16, 20, 2.4, hole=0.55, spokes=0, M=T(0, 0, 49.4))
    k.ball((13, 13, 9), (0, 0, 56), 20, 12, mat="Amber", sh=lambda p: 0.7 + 0.35 * wob(p, 4, 3))
    for i in range(4):                                       # hydraulic rams beside the dogs
        m = RZ(90 * i + 45)
        for s in (-1, 1):
            k.lathe([(0, 0), (3.6, 0), (3.6, 22), (2.4, 24), (0, 24)], 16, M=m @ T(166, s * 9.6, 48) @ RY(-90))
            k.lathe([(1.6, 24), (1.6, 34)], 10, M=m @ T(166, s * 9.6, 48) @ RY(-90), mat="Steel")


def t_arrival(k):
    for i in range(12):
        m = RZ(30 * i)
        k.crescent(m @ T(150, 0, 12.0) @ RZ(180), 8.5, 4.4, 1.6, "Brass", gape=60) if i % 3 else k.gear(9, 16, 1.6, hole=0.5, spokes=5, M=m @ T(150, 0, 11.4))
        k.sweep(curve([m @ Vector((x, 9 * math.sin(x / 11), 12.0)) for x in (66, 82, 98, 114, 130)], 14), lambda t: 0.4 + 0.9 * math.sin(math.pi * t), 7, mat="Amber")
    for r in (60, 136, 166):
        k.torus(r, 0.9, (0, 0, 11.8), 48, 6, mat="Brass")


def t_lantern(k):
    for i in range(4):
        m = RZ(90 * i + 45)
        k.torus(2.9, 0.5, M=m @ T(14.8, 0, 24) @ RY(-14), seg=16, sides=6)
        k.volute(m @ T(6.5, 0, 38) @ RX(90), 6.0, 1.2, 0.14, "Brass", stem=0.6)
        k.bolt(m @ Vector((24.6, 0, 9.4)), (0, 0, 1), 1.5)
        k.sweep(curve([RZ(90 * i) @ Vector(p) for p in ((4, 0, 128), (12, 0, 132), (16.4, 0, 141), (11.6, 0, 147))], 12), [1.4, 1.1, 0.8], 8)
        for j in range(5):                                   # beads along the ribs of the cage
            p = curve([(12, 0, 155), (19.5, 0, 170), (17.5, 0, 188), (9, 0, 200)], 11)[1 + 2 * j]
            k.ball(2.4, RZ(90 * i) @ p, 9, 6)
    k.sweep(spin_path(3.5, 66, 98, 7.5), 0.6, 6, mat="Steel")
    k.gear(9.5, 18, 1.8, hole=0.4, spokes=0, M=T(0, 0, 143.4), mat="Rust")
    k.dial(T(4.4, 0, 112) @ RY(90) @ RZ(90), 4.4, 45)
    for i in range(16):
        k.box((1.0, 2.6, 2.2), M=RZ(22.5 * i) @ T(24.6, 0, 193.6), c=0.3)
    for i in range(12):
        k.sweep([polar(24.6, 30 * i, 197.2), polar(15, 30 * i, 203.8), polar(7, 30 * i, 207.8)], [0.7, 0.6, 0.4], 6)
    k.sweep(curve([(16, 5, 163), (18.6, 6, 166), (18, 6.4, 170)], 7), [0.5, 0.7, 0.3], 7, mat="Slate", sh=0.4)      # a moth that has settled on the cage
    for s in (-1, 1):
        k.plate([(0, 0), (4.6, 2.6 * s), (5.4, 0.2 * s), (2.6, -1.6 * s)], 0.4, M=T(18.4, 6.2, 167) @ RY(-70) @ RZ(18 * s), mat="Bone")


def t_vigil(k):
    for i in range(4):
        m = RZ(90 * i)
        for t in (0.28, 0.62):
            p = curve([(25, 0, 22), (15, 0, 50), (13, 0, 80), (30, 0, 108)], 21)[int(20 * t)]
            k.torus(3.8, 0.7, M=m @ T(*p), seg=18, sides=7, mat="Steel")
        k.volute(m @ RZ(45) @ T(25, 0, 30) @ RX(90), 8.4, 1.3, 0.13, "Brass", stem=0.8)
        k.vial(m @ RZ(45) @ T(10.6, 0, 58), 2.4, 27)          # oil that climbs to the wick
        k.sweep(curve([m @ RZ(45) @ Vector(p) for p in ((10.6, 0, 85), (12, 0, 94), (18, 0, 101), (24, 0, 105))], 10), 0.9, 8, mat="Steel")
        k.bolt(m @ RZ(45) @ Vector((27, 0, 23.2)), (0, 0, 1), 2.2)
        k.chain(curve([m @ Vector((39, 0, 121)), m @ RZ(24) @ Vector((42, 0, 108)), m @ RZ(45) @ Vector((43, 0, 104)), m @ RZ(66) @ Vector((42, 0, 108)), m @ RZ(90) @ Vector((39, 0, 121))], 22), 1.7)
    for i in range(24):
        k.ball(2.5, polar(42.6, 15 * i, 129), 9, 6)
    for i in range(12):
        k.box((8, 1.6, 1.0), M=RZ(30 * i + 15) @ T(35.6, 0, 12.6), c=0.3, mat="Brass")
        k.sweep([polar(27.4, 30 * i, 105.4), polar(37, 30 * i, 114), polar(42.2, 30 * i, 125)], [0.6, 0.9, 0.6], 7)
    for a in (0, 90):
        for j in range(9):                                   # signs along the crescents
            q = -40 + 32.5 * j
            k.ball(2.5, (T(0, 0, 158) @ RZ(a) @ RX(90)) @ Vector(polar(35.5, q, 2.2)), 8, 6, mat="Amber")
            k.ball(2.5, (T(0, 0, 158) @ RZ(a) @ RX(90)) @ Vector(polar(35.5, q, -2.2)), 8, 6, mat="Amber")
    k.gear(16, 24, 2.2, hole=0.5, spokes=0, M=T(0, 0, 97))


def t_wisp(k):
    for i in range(6):
        for z, r in ((-8, 14.6), (3, 14.7)):
            k.ball(1.7, polar(r + 0.6, 60 * i, z), 9, 7)
    k.torus(15.0, 0.55, (0, 0, -2), 40, 7)
    for i in range(12):
        k.box((1.4, 1.2, 1.4), M=RZ(30 * i) @ T(13.4, 0, 11.6), c=0.3)
        k.box((1.4, 1.2, 1.4), M=RZ(30 * i) @ T(12.8, 0, -15.6), c=0.3)
    k.gear(6.6, 14, 1.2, hole=0.4, spokes=0, M=T(0, 0, 18.4))
    k.screw((0, 0, -29.4), (0, 0, -1), 1.4)
    if k.hi:                                                 # the globe is glass, and two small ones look out of it
        kc.Kit.ball(k, 23.4, (0, 0, -2), 40, 22, mat="Pane")
    for s in (-1, 1):
        k.ball((1.6, 2.6, 4.0), (9.0, s * 3.4, 0.6), 10, 8, mat="Slate", sh=0.06)


def t_moorbell(k):
    prof = [(130, 110), (124, 170), (108, 226), (82, 268), (50, 292)]
    at = lambda z: next(lerp(a[0], b[0], (z - a[1]) / (b[1] - a[1])) for a, b in zip([(138, 26), (132, 52)] + prof, [(132, 52)] + prof) if a[1] <= z <= b[1])
    for a in range(45, 360, 30):                             # ribs up the shell between the windows, with rows of rivets
        if 38 < a < 322:
            zs = [54, 80, 110, 140, 170, 200, 226, 250, 272]
            k.sweep([polar(at(z) + 2.2, a, z) for z in zs], 1.0, section=[(-4.4, -1.4), (4.4, -1.4), (3.8, 1.6), (-3.8, 1.6)], up=polar(1, a), mat="Rust")
            for z in range(62, 268, 34 if k.hi else 68):
                for d in ((-1.1,) if (z // 34) % 2 else (1.1,)):
                    k.rivet(polar(at(z) + 3.6, a + d, z), polar(1, a, 0.2), 1.3, mat="Steel")
    for a, z, r in ((68, 168, 24), (-68, 168, 24), (128, 160, 21), (-128, 160, 21), (180, 168, 24)):
        m = aim(Vector(polar(1, a, 0.22)).normalized(), polar(at(z) - 2, a, z))
        k.torus(r * 1.12, 1.5, (0, 0, 2), 28, 7, M=m, mat="Brass")
        for i in range(4):
            k.bolt(m @ Vector(polar(r * 1.02, 90 * i + 45, 8.4)), m.to_3x3() @ Vector((0, 0, 1)), 1.5)
        if k.hi:
            kc.Kit.lathe(k, [(r * 0.82, 9), (r * 0.66, 12.4), (r * 0.36, 14.6), (0, 15.4)], 32, M=m, mat="Pane", ang=80)
        for s, x in ((1.0, -0.2), (0.7, 0.36)):              # fish between the panes
            k.ball((r * 0.46 * s, r * 0.17 * s, r * 0.12), M=m @ T(r * x, r * x * 0.9, 10.6) @ RZ(90), seg=9, rows=5, mat="Slate", sh=0.3)
    for z0, high in ((236, 9), (150, 7)):                    # tides engraved round the shell, and rows of small rivets
        for a0, a1 in ((44, 316),) if z0 < 200 else ((0, 360),):
            n = 110 if k.hi else 50
            line = [polar(at(z0 + high * math.sin(math.radians((a0 + (a1 - a0) * i / n) * 12))) + (5.5 if z0 > 200 else 2.8), a0 + (a1 - a0) * i / n, z0 + high * math.sin(math.radians((a0 + (a1 - a0) * i / n) * 12))) for i in range(n + 1)]
            kc.Kit.sweep(k, line, 1.0, 6 if k.hi else 4, mat="Amber" if z0 > 200 else "Rust")
    for s in (-1, 1):                                        # lamps, gauges and hoses beside the door
        m = aim(Vector(polar(1, s * 41, 0)), polar(at(118) + 4, s * 41, 128))
        k.lathe([(7, 0), (9.4, 0), (9.4, 6), (7, 8)], 22, closed=True, M=m, mat="Brass")
        k.ball((14, 14, 13), M=m @ T(0, 0, 6), seg=20, rows=12, mat="Amber")
        for i in range(3):
            k.sweep([polar(8.4, 60 * i, 6), Vector((0, 0, 15)), polar(-8.4, 60 * i, 6)], 0.9, 8, M=m, mat="Brass")
        pipes(k, [[polar(at(z) + 4.6, s * (41 + d), z) for z, d in ((56, 6), (84, 4), (112, 7), (150, 5), (186, 8), (222, 4))]], 2.6, "Brass", 5)
        k.dial(aim(Vector(polar(1, s * 41, 0)), polar(at(90) + 3.4, s * 41, 92)) @ RZ(90), 7.4, 40 * s)
        for i in range(3):                                   # tanks of air on the shoulders
            k.lathe([(0, 0), (6.4, 1.4), (8.2, 6), (8.2, 42), (6.4, 48), (2.4, 50), (2.4, 54), (0, 54)], 20, M=RZ(s * 146 + s * 9 * (i - 1)) @ T(at(62) + 7, 0, 56), mat="Rust")
            for z in (66, 92):
                k.torus(8.4, 0.9, (0, 0, 0), 14, 5, M=RZ(s * 146 + s * 9 * (i - 1)) @ T(at(62) + 7, 0, z), mat="Steel")
    k.gear(41, 36, 3, hole=0.9, spokes=0, M=T(0, 0, 299), mat="Brass")
    for i in range(8):
        k.bolt(polar(38, 45 * i, 303), polar(0.6, 45 * i, 1), 2.4)
    k.chain(curve([(0, 0, 344), (16, -30, 330), (36, -56, 292), (60, -84, 250)], 22), 3.4, mat="Steel")
    for i in range(2):
        k.rope([polar(132, 60 + 110 * i, 58), polar(141, 80 + 110 * i, 46), polar(141, 104 + 110 * i, 46), polar(132, 124 + 110 * i, 58)], 1.9)


def t_choir(k):
    n = 24
    for i in range(n):                                       # a frieze of voices round the bell
        a = 360 * i / n
        k.ball((1.6, 2.2, 3.4), polar(33.2, a, 143), 9, 7, mat="Amber" if i % 4 == 0 else "Rust")
        k.sweep([polar(38.2, a, 127.8), polar(36.0, a + 7.5, 134), polar(38.2, a + 15, 127.8)], [0.5, 0.9, 0.5], 6)
    for z, r in ((150, 31.2), (171, 28.2), (185, 26.6)):
        k.torus(r, 0.7, (0, 0, z), 40, 7, mat="Rust")
    for i in range(8):
        k.sweep([polar(25.4, 45 * i, 193), polar(18.4, 45 * i, 206), polar(9, 45 * i, 211.4)], [1.0, 0.8, 0.5], 8)
    for s in (-1, 1):
        W = T(0, s * 44, 226) @ RX(-90 * s)
        k.gear(17, 30, 2.6, hole=0.6, spokes=6, M=W, mat="Brass")
        k.gear(7, 13, 2.6, hole=0.3, spokes=0, M=W @ T(21.6, 9.0, 0) @ RZ(9), mat="Rust")
        k.coil((-22, s * 55, 200), (-22, s * 55, 224), 2.6, 9, 0.7, mat="Steel")
        for x in (-46, 46):                                  # iron shoes, bands and pegs on the yoke
            k.box((20, 17, 14), (x, s * 55, 7), c=1.6, mat="Rust")
            for y in (-5, 5):
                k.bolt((x + 10 * (1 if x > 0 else -1), s * 55 + y, 8), (1 if x > 0 else -1, 0, 0), 1.7)
            for t in (0.3, 0.72):
                px = lerp(x, 8 * (1 if x > 0 else -1), t)
                k.box((14, 13, 4), M=T(px, s * 55, 226 * t) @ RY(-9.5 * (1 if x > 0 else -1)), c=0.8, mat="Rust")
                k.bolt((px, s * 62, 226 * t), (0, s, 0), 1.6)
        k.rope([(-7, s * 49, 247), (0, s * 46, 249), (7, s * 49, 247), (9, s * 49, 236), (0, s * 48, 229), (-9, s * 49, 236), (-7, s * 49, 247)], 1.5)
        k.sweep(curve([(0, s * 20, 247), (0, s * 34, 254), (0, s * 48, 250), (0, s * 58, 256)], 12), [2.2, 1.8, 0.7], 9, mat="Brass")
        k.ball((5, 5, 7), (0, s * 58, 252), 12, 8, mat="Amber")
    k.dial(T(9.8, 24, 238) @ RY(90) @ RZ(90), 6.0, 10)


def jars(k, places, z0):
    """Glass on a counter, each with something in it."""
    for i, (x, y) in enumerate(places):
        h, r = (17, 21, 14, 19, 16)[i % 5], (5.6, 5.0, 6.4, 5.2, 5.8)[i % 5]
        k.lathe([(0, 0), (r * 1.02, 0), (r * 1.05, 1.0), (r * 0.9, 1.8)], 18, (x, y, z0), mat="Brass")
        k.lathe([(r * 0.8, h), (r * 0.94, h + 0.6), (r * 0.9, h + 2.4), (0, h + 3.2)], 18, (x, y, z0), mat="Brass")
        if k.hi:
            kc.Kit.lathe(k, [(r * 0.9, 1.6), (r, 3), (r, h - 2.4), (r * 0.8, h)], 28, (x, y, z0), mat="Pane", ang=70)
        k.lathe([(r * 0.8, 1.8), (r * 0.84, h * 0.72), (0, h * 0.72)], 18, (x, y, z0), mat="Teal" if i % 2 else "Amber", sh=0.55)
        c = z0 + h * 0.45
        if i % 3 == 0:                                       # an eye
            k.ball(r * 1.1, (x + r * 0.45, y, c), 14, 9, mat="Bone")
            k.ball((1.0, r * 0.5, r * 0.5), (x + r * 1.0, y, c), 10, 7, mat="Slate", sh=0.1)
        elif i % 3 == 1:                                     # a coiled thing
            k.sweep([(x + r * 0.88 * math.cos(j * 0.9), y + r * 0.88 * math.sin(j * 0.9), z0 + 2.8 + h * 0.06 * j) for j in range(11)], [0.9, 1.2, 0.3], 7, mat="Shell")
        else:                                                # a star
            for a in range(5):
                u, w = math.cos(math.radians(72 * a)), math.sin(math.radians(72 * a))
                k.tongue([(x + r * 0.84, y, c), (x + r * 0.95, y + r * 0.4 * u, c + r * 0.4 * w), (x + r * 0.84, y + r * 0.8 * u, c + r * 0.8 * w)], (1.5, 1.0, 0.2), 0.7, "Coral")


def scales(k, x, y0, z0):
    k.lathe([(0, 0), (6, 0), (6.4, 1), (2, 2.6), (1.2, 4), (1.2, 24), (0, 26)], 18, (x, y0, z0), mat="Brass")
    k.sweep([(x, y0 - 14, z0 + 22.4), (x, y0, z0 + 24), (x, y0 + 14, z0 + 20.4)], [0.7, 1.0, 0.7], 8, mat="Brass")
    for s, z in ((-1, z0 + 10.4), (1, z0 + 8.4)):
        y = y0 + 14 * s
        for a in range(3):
            q = polar(5, 120 * a)
            k.sweep([(x, y, z + 12), (x + q[0], y + q[1], z)], 0.22, 5, mat="Steel")
        k.lathe([(0, 0), (3.4, 0.4), (5.4, 1.8), (5.2, 2.2), (0, 0.9)], 18, (x, y, z - 1.6), mat="Brass")


def t_stall(k):
    jars(k, [(70, -132), (71, -90), (70, -10), (70, 34), (71, 72)], 96)
    scales(k, 44, 64, 96)
    k.sweep([(79.4, -140, 100), (79.4, 140, 100)], 1.2, 8, mat="Brass")          # rail along the counter, and what is nailed to its front
    for i in range(10):
        k.lathe([(1.8, 0), (1.4, 1), (1.0, 4), (1.6, 5)], 10, (79.4, -139 + 30.9 * i, 95.4), mat="Brass")
        k.bolt((78.8, -126 + 31.5 * min(i, 8), 12), (1, 0, 0), 1.7)
        k.bolt((81.4, -126 + 31.5 * min(i, 8), 78), (1, 0, 0), 1.5)
    for y, a in ((-94, 6), (-20, -5), (70, 4)):
        M = T(79, y, 48) @ RY(90) @ RZ(90 + a)
        k.box((36, 24, 1.6), M=M, c=0.4, mat="Paper" if y == -20 else "Leather")
        for i in range(4):
            k.box((k.rng.uniform(18, 28), 1.5, 0.5), M=M @ T(0, -7.5 + 5 * i, 1.0), c=0, mat="Slate" if y == -20 else "Brass", sh=0.4)
        for x in (-16, 16):
            k.rivet(M @ Vector((x, 10, 0.8)), (1, 0, 0), 1.2, mat="Steel")
    k.volute(T(82, 118, 52) @ RY(90) @ RZ(90), 26, 1.4, 0.10, "Brass", stem=0.4)            # a painted sign: a hook
    for y in (-146, 146):
        k.rope([Vector((86, y, 0)) + Vector(p) for p in spin_path(6.6, 118, 142, 3.0)], 1.4)
        k.rope([(86, y, 204), (96, y * 1.01, 196), (99, y * 1.02, 182)], 1.3)
        k.volute(T(82, y, 186) @ RX(90) @ SC(-1, -1, 1), 18, 1.25, 0.10, "Brass", stem=0.7)
    for i in range(26 if k.hi else 13):                      # small things hung on threads, a net with floats behind them
        y = -148 + 296 * i / (25 if k.hi else 12)
        z = 190 - 9 * abs(math.sin(i * 1.7))
        k.sweep([(100, y, 200), (100, y, z)], 0.3, 5, mat="Linen")
        if i % 3 == 0:
            k.gear(4.2, 10, 1.0, hole=0.3, spokes=4, M=T(100, y, z - 4) @ RY(90), mat="Brass")
        elif i % 3 == 1:
            k.lathe([(0, 0), (2.6, 1), (3.0, 3.4), (1.4, 6.4), (0, 7)], 12, (100, y, z - 6.6), mat="Brass")
        else:
            k.ball((3, 3, 5), (100, y, z - 2.4), 9, 7, mat="Teal" if i % 2 else "Shell")
    for i in range(12):                                      # stitched patches on the awning
        v, y = k.rng.uniform(0.12, 0.88), k.rng.uniform(-146, 146)
        z = lerp(262, 212, v) - 11 * math.sin(math.pi * v) + 0.8
        tilt = math.degrees(math.atan((50 + 11 * math.pi * math.cos(math.pi * v)) / 214))
        M = T(lerp(-110, 104, v), y, z) @ RY(tilt) @ RZ(k.rng.uniform(-15, 15))
        w, h = k.rng.uniform(18, 30), k.rng.uniform(18, 28)
        k.box((w, h, 1.0), M=M, c=0.2, mat=("Leather", "Linen", "Cloth", "Rust")[i % 4])
        for j in range(8 if k.hi else 0):
            for s in (-1, 1):
                k.box((3.2, 0.7, 0.7), M=M @ T(s * w / 2, (j / 7 - 0.5) * h * 0.9, 0.7), c=0, mat="Bone")


def t_stash(k):
    F = T(49.6, 0, 60) @ RY(90)
    for i in range(8):
        k.bolt(F @ Vector(polar(19.4, 45 * i + 22, 4.2)), (1, 0, 0), 1.6)
        k.sweep([F @ Vector(polar(22, 45 * i, 0.6)), F @ Vector(polar(29, 45 * i, 0.6))], [1.9, 1.5], 9, mat="Steel")       # bars that the wheel pushes out
        k.lathe([(2.2, 0), (3.2, 0.4), (3.2, 2.6), (2.2, 3)], 14, M=F @ RZ(45 * i) @ T(25, 0, 0.6) @ RY(90), closed=True, mat="Brass")
    for s in (-1, 1):
        train(k, T(49.4, s * 40, 78) @ RY(90) @ RZ(90), ((0, 0, 8.4, 16, 0, "Brass"), (s * 13.4, -3, 5.6, 11, 6, "Rust")), 1.8)
        k.dial(T(51, s * 54, 52) @ RY(90) @ RZ(90), 6.6, 60 * s)
        k.vial(T(50.4, s * 40, 34) @ RX(0), 2.4, 22)
        pipes(k, [[(50.6, s * 54, 45), (52, s * 53, 36), (51, s * 48, 26), (50.6, s * 40, 30)]], 1.2)
        for x in (-30, 0, 30):
            k.rivet((x, s * 83.6, 54), (0, s, 0), 1.7, mat="Steel")
            k.rivet((x, s * 83.6, 24), (0, s, 0), 1.7, mat="Steel")
        for y in (-48, 0, 48):
            k.volute(T(-8 * s, y - 8 * s, 97.4) @ SC(s, s, 1), 14, 1.4, 0.10, "Rust", stem=0.4)
    out = [(50 * -math.cos(math.pi * i / 16), 66 + 30 * math.sin(math.pi * i / 16) ** 0.8) for i in range(1, 16)]
    for y in (-78, 78):
        k.sweep([(x * 1.01, y, z + 0.8) for x, z in out], 1.6, 9, mat="Steel")
        k.sweep([(x * 1.01, y * 0.94, z + 0.7) for x, z in out], 0.8, 7, mat="Amber")


def t_cabinet(k):
    for s in (-1, 1):
        for z0, h in ((68, 66), (146, 72)):                  # a leaded window in every panel, shelves of finds behind it
            M = T(42.2, s * 30, z0) @ RY(90) @ RZ(90)
            k.box((33, h - 6, 0.6), M=M, c=0, mat="Amber", sh=lambda p: 0.42 + 0.35 * wob(p, 13, 3))
            for i in range(3):
                z = -h / 2 + 11 + (h - 16) / 3 * i
                k.box((33, 1.6, 2.4), M=M @ T(0, z - 5, 0.8), c=0.3, mat="Wood")
                for j in range(4):
                    x = -12 + 8 * j
                    if (i + j) % 3 == 0:
                        k.lathe([(0, 0), (2.6, 0), (2.8, 5), (1.0, 7), (1.0, 9), (0, 9)], 10, M=M @ T(x, z - 4, 1.0) @ RX(-90) @ SC(1, 0.4, 1), mat="Teal" if j % 2 else "Slate")
                    elif (i + j) % 3 == 1:
                        k.ball((5.4, 6.4, 2.6), M=M @ T(x, z - 1, 1.0), seg=10, rows=7, mat="Bone")
                    else:
                        k.gear(3.2, 9, 0.9, hole=0.35, spokes=0, M=M @ T(x, z - 1, 1.2), mat="Brass")
            for x in (-16.8, 16.8):
                k.box((1.6, h - 4, 3), M=M @ T(x, 0, 1.4), c=0.4, mat="Brass")
            for i in range(-1, 2):
                for a in (-1, 1):
                    k.sweep([M @ Vector((-16, i * 22 - 10 * a, 2.8)), M @ Vector((16, i * 22 + 10 * a, 2.8))], 0.55, 6, mat="Brass")
        k.chain(curve([(45, s * 8, 106), (47, s * 30, 92), (44, s * 58, 104), (30, s * 66, 112)], 16), 2.6, mat="Steel")
        for z in (30, 80, 130, 180):
            k.torus(5.6, 0.8, (37, s * 61, z), 18, 7, mat="Brass")
        k.volute(T(38, s * 30, 206) @ RY(90) @ RZ(90) @ SC(-s, 1, 1), 15, 1.4, 0.10, "Brass", stem=0.3)
    for i in range(10):                                      # wax that has run down, and the seal's own signs
        y = -13 + 2.9 * i
        k.sweep([(45, y, 98 + 3 * abs(math.sin(i * 2.1))), (46.4, y, 92 - 6 * abs(math.sin(i * 1.3))), (45.6, y, 88 - 9 * abs(math.sin(i * 1.3)))], [1.5, 1.7, 1.2], 8, mat="Amber", sh=0.8)
    M = T(46, 0, 106) @ RY(90)
    k.crescent(M @ T(0, 0, 1.2), 10, 4.6, 1.8, "Brass", gape=56)
    k.ball((6, 6, 3), M=M @ T(2, 0, 1.0), seg=14, rows=8, mat="Amber", sh=1.1)
    for i in range(12):
        k.rivet(M @ Vector(polar(21.4, 30 * i, 0)), (1, 0, 0), 1.4, mat="Steel")


def t_barge(k):
    rng = k.rng
    for s in (-1, 1):
        for i in range(17 if k.hi else 9):                   # plates and nails along the hull
            t = i / (8 if k.hi else 4) - 1
            x = s * 81 * (1 - 0.72 * abs(t) ** 3.2)
            k.rivet((x + s * 3.0, 150 * t, 33 + 14 * abs(t) ** 3), (s, 0, 0.2), 1.6, mat="Steel")
        for y in (-84, 84):                                  # brackets, hooks and rope at the poles
            k.lathe([(4.4, 0), (6, 0.8), (6, 5), (4.4, 6)], 18, (s * 62, y, 44), closed=True, mat="Brass")
            k.sweep(spin_path(4.4, 96, 122, 2.6), 1.1, 7, M=T(s * 63, y, 0), mat="Linen")
            k.volute(T(s * 60, y, 178) @ RX(90) @ SC(-s, -1, 1), 15, 1.2, 0.10, "Brass", stem=0.7)
        k.rope([(s * 70, -112, 52), (s * 86, -60, 38), (s * 90, 0, 42), (s * 86, 60, 38), (s * 70, 112, 52)], 2.0)
    jars(k, [(63 + 4 * (i % 2), y) for i, y in enumerate((-58, -30, -2, 26, 54))], 80.6)
    scales(k, 50, 74, 80.6)                                  # and a till with keys
    k.box((13, 17, 11), (47, -80, 86.4), c=1.6, mat="Rust")
    for i in range(3):
        for j in range(4):
            k.lathe([(0, 0), (1.3, 0), (1.3, 1.8), (0, 2.2)], 10, (43.6 + 3.4 * i, -85 + 3.4 * j, 92), mat="Bone")
    k.dial(T(53.6, -80, 87) @ RY(90) @ RZ(90), 4.4, 0)
    for i in range(9):                                       # patches with stitches on the awning
        u, v = rng.uniform(0.15, 0.85), rng.uniform(0.1, 0.9)
        x, y = lerp(-88, 88, u), lerp(-104, 104, v)
        z = 217.6 - 30 * (abs(u - 0.5) * 2) ** 1.5 - 7 * math.sin(math.pi * v) * math.sin(math.pi * u)
        tilt = math.degrees(math.atan(30 * 1.5 * (abs(u - 0.5) * 2) ** 0.5 * 2 / 176)) * (1 if u > 0.5 else -1)
        M = T(x, y, z) @ RY(tilt) @ RZ(rng.uniform(-14, 14))
        w, h = rng.uniform(16, 26), rng.uniform(16, 26)
        k.box((w, h, 0.9), M=M, c=0.2, mat=("Leather", "Linen", "Teal", "Rust")[i % 4] if i % 4 != 2 else "Linen")
        for j in range(7 if k.hi else 0):
            for s in (-1, 1):
                k.box((3, 0.6, 0.6), M=M @ T(s * w / 2, (j / 6 - 0.5) * h * 0.9, 0.6), c=0, mat="Bone")
    for i in range(24 if k.hi else 12):                      # tassels at the front edge
        y = -98 + 196 * i / (23 if k.hi else 11)
        k.ball((1.8, 1.8, 2.4), (90, y, 174.6), 8, 6, mat="Brass")
        k.lathe([(0.6, 0), (1.5, -5), (0, -5.4)], 8, (90, y, 173), mat="Linen")


THINGS = {"SM_SpecimenCrate": t_crate, "SM_SpecimenLid": t_lid, "SM_Halls_Urn": t_urn, "SM_Shrine": t_shrine, "SM_Lever": t_lever, "SM_LeverArm": t_leverarm,
          "SM_ValveWheel": t_valve, "SM_DescentHatch": t_hatch, "SM_ArrivalPlate": t_arrival, "SM_LanternStand": t_lantern, "SM_VigilLamp": t_vigil,
          "SM_WispLantern": t_wisp, "SM_Moor_Bell": t_moorbell, "SM_ChoirBell": t_choir, "SM_TraderBarge": t_barge, "SM_Moor_Stall": t_stall,
          "SM_Moor_StashChest": t_stash, "SM_SealedCabinet": t_cabinet}


# ---------------------------------------------------------------- Making, checking, showing

def rows_by_name():
    return {r["name"]: r for r in kc.read_mesh_list()}


def jobs():
    """Everything there is: (new name without its ending, old row, grade or None, how to draw it)."""
    rows, out = rows_by_name(), []
    for name in WEAPONS:
        out += [(name + "_" + g, rows[name], g, "weapon") for g in GRADES]
    for g in GRADES:
        out += [("SM_SeaChest_" + g, rows["SM_SeaChest"], g, "chest"), ("SM_SeaChestLid_" + g, rows["SM_SeaChestLid"], g, "lid")]
    out += [(name, rows[name], None, "thing") for name in THINGS]
    return out


def build(job, hi, rays):
    name, row, grade, kind = job
    if kind == "weapon":
        swap = body_swap(grade, STEEL_BODY.get(row["name"], "Brass"))
        k = HdKit(row["name"], row["mat"], hi, grade, swap)
        draw_weapon(k, row)
        frame = old_frame(row)
        k.v = [frame @ p for p in k.v]
    elif kind in ("chest", "lid"):
        k = HdKit(name, "Trim_" + grade, hi, grade)
        (CHESTS[grade][0] if kind == "chest" else CHESTS[grade][1])(k)
    else:
        k = HdKit(row["name"], row["mat"], hi, "Plain", {"Heart_Plain": "Amber", "Trim_Plain": "Steel"})       # only ordinary slots, and Pane
        old_builder(row["name"])(k)
        THINGS[row["name"]](k)
        frame = old_frame(row)
        k.v = [frame @ p for p in k.v]
    k.name = name + ("_HD" if hi else "_LT")
    obj = k.finish(None, row["pivot"], rays)
    return k, obj


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--grade", default="")
    ap.add_argument("--lod", default="hd,lt")
    ap.add_argument("--sheet", default="")
    ap.add_argument("--view", default="front,game")
    ap.add_argument("--cols", type=int, default=7)
    ap.add_argument("--cell", type=int, default=300)
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--quick", action="store_true")
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--verify", action="store_true")
    args = ap.parse_args(argv)
    os.makedirs(OUT, exist_ok=True)
    if args.list:
        return write_list()
    if args.verify:
        return verify()
    words = [w for w in args.only.split(",") if w]
    grades = [g for g in args.grade.split(",") if g]
    chosen = [j for j in jobs() if (not words or any(w in j[0] for w in words)) and (not grades or j[2] in grades or j[2] is None)]
    began, facts, shown = time.time(), {}, []
    kc.reset_scene()
    for job in chosen:
        for lod in args.lod.split(","):
            hi, t0 = lod == "hd", time.time()
            k, obj = build(job, hi, 0 if args.quick else (12 if hi else 14))
            lo, hh = k.bounds()
            print("MESH %-34s tris %6d slots %s size %s %.1f s" % (k.name, len(obj.data.polygons), ",".join(k.mats), [round(x, 1) for x in hh - lo], time.time() - t0), flush=True)
            row = job[1]
            far = [max(abs(lo[a]), abs(hh[a])) for a in range(3)]
            fact = dict(tris=len(obj.data.polygons), slots=k.mats, old=row["name"], grade=job[2] or "", pivot=row["pivot"], collision=row["collision"], standin=row["standin"],
                        mat=row["mat"], low=[round(x, 2) for x in lo], high=[round(x, 2) for x in hh], size=[round(x, 1) for x in hh - lo], reach=[round(x, 1) for x in far])
            hulls = kc.add_hulls(obj, dict(row, name=k.name))
            fact["hulls"] = len(hulls)
            if not args.dry:
                kc.export_fbx([obj] + hulls, os.path.join(OUT, k.name + ".fbx"))
                fact["bytes"] = os.path.getsize(os.path.join(OUT, k.name + ".fbx"))
                facts[k.name] = fact
            for h in hulls:
                bpy.data.objects.remove(h)
            if args.sheet and (hi or "hd" not in args.lod):
                shown.append((job, obj))
            else:
                bpy.data.objects.remove(obj)
    if facts:
        kc.update_manifest(OUT, facts)
    if args.sheet:
        os.makedirs(SHEETS, exist_ok=True)
        for view in args.view.split(","):
            sheet(shown, os.path.join(SHEETS, "hd_%s_%s.png" % (args.sheet, view)), view, args.cols, args.cell)
    print("HDKIT finished %d pieces in %.0f s" % (len(chosen), time.time() - began))


def sheet(shown, path, view, cols, cell):
    rest = [o.matrix_world.copy() for _, o in shown]
    items, lids = [], {}
    for job, o in shown:
        if job[3] == "lid":
            lids[job[2]] = o
    for job, o in shown:
        label = job[0][3:].replace("Held", "").replace("SeaChest_", "")
        if job[3] == "chest" and job[2] in lids:
            lid = lids[job[2]]
            hinge = T(-40, 0, 55) @ (RY(-105) if view == "open" else I4) @ T(40, 0, 0)
            lid.matrix_world = hinge
            items.append((label, [o, lid]))
        elif job[3] == "lid" and any(j[3] == "chest" and j[2] == job[2] for j, _ in shown):
            continue
        else:
            if job[3] == "weapon" and view != "game":        # shafts lie across the cell so that they fill it
                long_ = max(range(3), key=lambda a: o.dimensions[a])
                o.matrix_world = RZ(32) @ RX(-52 if long_ == 2 else 0) @ RZ(35 if long_ == 2 else -52) if view == "front" else I4
            elif job[3] == "weapon":
                o.matrix_world = RZ(-60) @ RY(60) if max(range(3), key=lambda a: o.dimensions[a]) == 2 else RZ(-30)
            items.append((label, [o]))
    bpy.context.view_layer.update()
    yaw, pitch = (135, 52) if view == "game" else (32, 24) if view == "front" else (28, 36)
    if view == "game" and items and any(j[3] in ("chest", "thing") for j, _ in shown):
        yaw = 45 - 10
    kc.contact_sheet(items, path, yaw, pitch, cols, cell, 24)
    for o in [o for o in bpy.context.scene.objects if o.type != "MESH"]:
        bpy.data.objects.remove(o)
    for (_, o), m in zip(shown, rest):
        o.matrix_world = m


def write_list():
    with open(os.path.join(OUT, "manifest.json"), encoding="utf-8") as handle:
        data = json.load(handle)
    slots = {"Trim": "Brass", "Heart": "Amber"}
    lines = ["// Detailed chests, weapons and things of rooms, in the format of GloamMeshList.inl. Written by kit_hd_props.py --list; do not edit.",
             "// Not part of the four lists that make_kit.py and ue_import.py read: Tools/ue_hd_props.py imports these.",
             "// <old name>[_<Grade>]_HD for quality levels 1 and 2, _LT for level 0. The code asks for the name without the ending, see Rules/GloamHdProps.h.",
             "// Weapons grow past the size of the old piece, but keep its place of the hand. The box is twice the longest reach from there."]
    for kind, test in (("Chests", lambda n: "SeaChest" in n), ("Weapons", lambda n: "Held" in n), ("Things of rooms", lambda n: "SeaChest" not in n and "Held" not in n)):
        lines.append("// " + kind)
        for name, f in data.items():
            if test(name):
                x, y, z = f["size"]
                if f["pivot"] == "Centre":
                    x, y, z = [max(1.0, round(2 * r, 1)) for r in f["reach"]]
                lines.append("GLOAM_MESH(%s, %g, %g, %g, %s, %s, %s, %s)" % (name, x, y, z, f["pivot"], f["standin"], f["mat"], f["collision"]))
    with open(LIST, "w", encoding="utf-8", newline="\n") as handle:
        handle.write("\n".join(lines) + "\n")
    print("HDKIT list: %d rows" % len(data))


def verify():
    with open(os.path.join(OUT, "manifest.json"), encoding="utf-8") as handle:
        data = json.load(handle)
    bad = []
    for name, f in data.items():
        path = os.path.join(OUT, name + ".fbx")
        if not os.path.exists(path):
            bad.append(name + ": no file")
            continue
        kc.reset_scene()
        bpy.ops.import_scene.fbx(filepath=path)
        bpy.context.view_layer.update()
        main_ = bpy.data.objects.get(name)
        if main_ is None:
            bad.append(name + ": object missing")
            continue
        unit = bpy.context.scene.unit_settings.scale_length * 100.0
        pts = [main_.matrix_world @ v.co * unit for v in main_.data.vertices]
        for a in range(3):
            if abs(min(p[a] for p in pts) - f["low"][a]) > 0.2 or abs(max(p[a] for p in pts) - f["high"][a]) > 0.2:
                bad.append("%s: %s from %.1f to %.1f, listed %s to %s" % (name, "xyz"[a], min(p[a] for p in pts), max(p[a] for p in pts), f["low"][a], f["high"][a]))
        have = [m.name.split(".")[0] for m in main_.data.materials]
        if have != f["slots"]:
            bad.append("%s: slots %s, listed %s" % (name, have, f["slots"]))
        if len(main_.data.polygons) != f["tris"]:
            bad.append("%s: %d triangles, listed %d" % (name, len(main_.data.polygons), f["tris"]))
        if not main_.data.color_attributes or not main_.data.uv_layers:
            bad.append(name + ": no colours or UVs")
        if len([o for o in bpy.data.objects if o.name.startswith("UCX_")]) != f["hulls"]:
            bad.append(name + ": hulls")
    for line in bad:
        print("PROBLEM", line)
    print("VERIFY %d files, %d problems" % (len(data), len(bad)))
    if bad:
        raise SystemExit("the detailed pieces have problems")


if __name__ == "__main__":
    main()
