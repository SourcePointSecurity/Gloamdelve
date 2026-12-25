"""Bellglass Town in detail: house fronts, shops, garden walls, the archway."""
import numpy as np

from art4b_town_hd_core import *  # noqa: F401,F403
from art4b_town_hd_core import END, FACE
import kit_hd_core as hc


def arch_plate(w, hh, n=16):
    r = w / 2
    return [(-r, 0), (r, 0)] + [(r * math.cos(math.pi * i / n), hh - r + r * math.sin(math.pi * i / n)) for i in range(n + 1)]


# ---------------------------------------------------------------- Houses

def wall_plaster(h):
    """Cream plaster, one window lit, one dark with a shutter that lost its hinge; laths where the plaster fell."""
    ops = [opening(-92, 88, 62, 122), opening(92, 88, 62, 122)]
    facade(h, 11, "plaster", ops, fallen=((4, 176, 26), (22, 66, 17), (166, 206, 14)), tone=0.98)
    house_window(h, -92, 88, 62, 122, True, (166, 168), True, 0.9, 3, figure=lambda u, v: (np.hypot(u - 9, v - 74) < 7.5) | (np.abs(u - 9) < 10 - np.clip(v - 40, 0, 26) * 0.12) & (v < 66) & (v > 26))
    house_window(h, 92, 88, 62, 122, False, (165, 172), False, 0.5, 9, broken=(3, 4, 9))
    # the brass tube for the post, with its flap
    k = h.k
    h.tube(np.array([tuple(p) for p in curve([(11, 24, 52), (11, 25, 130), (12, 22, 190), (11, 24, 236)], 40)]), 3.0, 18, "Brass", 0.03, 9)
    k.box((8, 15, 21), (12, 24, 118), c=1.6, mat="Brass")
    k.box((1.6, 11, 5), (16.4, 24, 123), c=0.5, mat="Steel", sh=0.7)
    for z in (62, 160, 214):
        k.torus(3.6, 0.9, (11, 24, z), seg=22, sides=8, mat="Brass")
    bracket_lamp(h, 0, 214, 15, 3.6)
    roof_slates(h, 21, pipe=176, lost=0.02)
    h.grow = lambda P: 0.5 * (1 - sm(0, 60, P[:, 2] + 16 * pn(P, 30, 3))) + 0.35 * sm(0.1, 0.5, pn(P, 50, 9)) * sm(262, 290, P[:, 2])


def wall_timber(h):
    """Crooked timbers, a green door under a little roof of tin, two small windows with round heads."""
    ops = [opening(-104, 8, 68, 186, True, trim=5.0, tm="Wood"), opening(20, 98, 50, 92, True, tm="Wood", trim=4.5), opening(122, 98, 50, 92, True, tm="Wood", trim=4.5)]
    beams = [((-191, 58), (191, 56), 6.0), ((-191, 236), (191, 238), 6.5), ((-183, 50), (-184, 262), 6), ((184, 50), (183, 262), 6), ((-47, 50), (-45, 240), 6.0), ((70, 56), (72, 240), 5.5),
             ((-20, 58), (-12, 94), 4.5), ((-45, 78), (-14, 58), 4), ((50, 92), (70, 60), 4.5), ((74, 60), (92, 94), 4.5), ((152, 94), (182, 62), 4.5), ((-184, 236), (-150, 204), 4.2), ((-58, 204), (-47, 226), 4.0),
             ((-45, 214), (72, 212), 4.6), ((72, 212), (184, 214), 4.6), ((0, 214), (12, 236), 3.6), ((40, 236), (52, 214), 3.6), ((100, 214), (112, 236), 3.6), ((140, 236), (152, 214), 3.6)]
    facade(h, 12, "plaster", ops, fallen=((165, 150, 13),), beams=beams, tone=0.92, string=False)
    door(h, -104, 68, 186, 8, "Kelp", seed=4, handle=1)
    for i, y in enumerate((20, 122)):
        house_window(h, y, 98, 50, 92, i == 0, (167, 164) if i == 0 else (None, None), True, 0.9 if i == 0 else 1.25, 14 + i, nx=2, nz=3, green="Cloth", x1=16)
    # canopy of tin over the door: pressed ribs, a scalloped rim, two brackets
    u, v = grid(60, 14)
    a = (u - 0.5) * 2
    P = np.stack([4 + v * 15.5, -104 + a * (50 - 4 * v), 226 - 12 * a ** 2 - v * 15 - 1.5 * np.abs(np.sin(a * 9.4)) * v], -1)
    shell(h, P, 1.1, "Steel", shade=0.9, wear=0.8)
    for s in (-1, 1):
        scroll_iron(h, T(12, -104 + s * 40, 196), 6.5, t=0.9, tail=[(7, 0, 4), (3, 0, 12), (-4, 0, 16)])
    h.k.sweep([(18.6, -104 + (t - 0.5) * 94, 214 - 12 * ((t - 0.5) * 2) ** 2 - 3.4 + 0) for t in np.linspace(0, 1, 26)], 0.9, 8, mat="Brass")
    bracket_lamp(h, -52, 196, 14.5, 3.4)
    h.k.plate(arch_plate(12, 14, 8), 1.4, M=T(11.5, 71, 150) @ RZ(90) @ RX(90), c=0.3, mat="Brass")          # a number plate without a number
    roof_slates(h, 22, mat="Wood", tail="round", wide=13.0, rows=5, gut="Steel", ridge_mat="Slate", lost=0.03)
    h.grow = lambda P: 0.45 * (1 - sm(0, 56, P[:, 2] + 16 * pn(P, 30, 5))) + 0.5 * sm(0.0, 0.4, pn(P, 40, 8)) * sm(262, 290, P[:, 2])


def wall_oriel(h):
    """Dressed stone. In the middle a bay on corbels, all its panes lit; a narrow window on either side; pots on the roof."""
    ops = [opening(-140, 86, 40, 128), opening(140, 86, 40, 128), opening(0, 84, 132, 146, False, trim=0, deep=-10)]

    def panels(U, W, P, out):                                 # two shell-shaped panels above the narrow windows
        for c in (-140, 140):
            rho, a = np.hypot(U - c, W - 219), np.arctan2(W - 219, U - c)
    facade(h, 13, "stone", ops, tone=0.98, change=panels)
    for i, y in enumerate((-140, 140)):
        house_window(h, y, 86, 40, 128, i == 1, (None, None), i == 1, 0.8, 31 + i, nx=2, nz=5, green="Kelp", x1=16)
    # the bay: five sides in plan
    plan = [(-6, -64), (12, -50), (16.5, -18), (16.5, 18), (12, 50), (-6, 64)]
    k = h.k
    z0, z1 = 100, 212
    for (x0, y0), (x1, y1) in zip(plan, plan[1:]):
        L = math.hypot(x1 - x0, y1 - y0)
        way = math.degrees(math.atan2(y1 - y0, x1 - x0))
        m = T(x0, y0, z0) @ RZ(way)                          # own X runs along the side, own -Y looks out
        n = max(1, round(L / 17))
        u, v = grid(int(L / 1.6), 60)
        r = hc.nhash(np.floor(u * n * 0.999).astype(int), np.floor(v * 4 * 0.999).astype(int), 0 * u.astype(int), x0 + 50)
        P = np.stack([u * L, 0.6 * (r - 0.5) + 2.2 + (v % 0.25 - 0.125) * (r - 0.5) * 6, v * (z1 - z0)], -1)
        glow = 0.45 + 0.5 * np.exp(-((v - 0.35) / 0.45) ** 2) * (0.75 + 0.25 * r)
        P = (np.concatenate([P, np.ones((*P.shape[:2], 1))], -1) @ np.array(m).T)[..., :3]
        shell(h, P, 0.8, "Amber", shade=glow, wear=0.1)
        for i in range(n + 1):
            k.box((2.2 if 0 < i < n else 4.6, 4.0, z1 - z0), M=m @ T(L * i / n, 0.6, (z1 - z0) / 2), c=0.6, mat="Wood", sh=0.95)
        for j in range(1, 4):
            k.box((L, 3, 1.8), M=m @ T(L / 2, 0.8, (z1 - z0) * j / 4), c=0.4, mat="Wood", sh=0.92)
    out = lambda d: [(-12, -64 - d * 0.6)] + [(x + (d if x > 0 else 0), y * (1 + d / 90)) for x, y in plan] + [(-12, 64 + d * 0.6)]
    for z, t, d, mat in ((98, 5, 2.4, "Shell"), (92.5, 7, 0.6, "Wood"), (87, 4, 2.0, "Shell"), (214, 5, 1.8, "Wood"), (219, 5, 3.0, "Shell")):
        k.plate([(min(19.6, x), y) for x, y in out(d)], t, (0, 0, z), c=1.0, mat=mat)
    for i in range(6):                                        # corbels get smaller downwards
        q = 1 - (i / 6) ** 1.3
        k.plate([(min(19.0, x * q + (1 - q) * 5) if x > 0 else -12, y * (0.35 + 0.65 * q)) for x, y in out(0.5)], 5.2, (0, 0, 82 - 5 * i), c=1.2, mat="Shell", sh=0.96 - 0.03 * i)
    k.ball((9, 9, 12), (10, 0, 48), 20, 12, mat="Brass")
    # roof of the bay, in small slates of tin
    for s0, s1 in zip(plan, plan[1:]):
        u, v = grid(16, 8)
        P = np.stack([mix(mix(s0[0], s1[0], u) * 1.12, 2, v), mix(mix(s0[1], s1[1], u) * 1.04, mix(s0[1], s1[1], u) * 0.35, v), 221 + 30 * v ** 0.8 + 0.8 * np.sin(v * 25) * (1 - v)], -1)
        shell(h, P, 1.6, "Kelp", shade=0.9, wear=0.9)
    for (x, y) in plan[1:-1]:
        k.sweep(curve([(x * 1.12, y * 1.04, 222), (x * 0.6 + 1, y * 0.72, 238), (2, y * 0.35, 252)], 10), 1.2, 8, mat="Brass")
    flower_box(h, 14, 0, 101.5, 30, 8, 5, 5, "Brass")
    for i, y in enumerate((-38, -30, 34, 41)):                # candles behind the glass
        k.lathe([(2.4, 0), (2.4, 9 + 4 * (i % 3)), (0, 10 + 4 * (i % 3))], 14, (8, y, 101), mat="Linen")
    roof_parapet(h, 23, 5)
    h.grow = lambda P: 0.5 * (1 - sm(0, 62, P[:, 2] + 16 * pn(P, 30, 7))) + 0.3 * sm(0.1, 0.5, pn(P, 36, 9)) * sm(255, 275, P[:, 2])


# ---------------------------------------------------------------- Shops

def shop_front(h, seed, wood="Kelp", door_at=148, light=0.75, bay=(-186, 92), sill_z=58, head_z=212, tone=0.9, door_mat=None, lit_door=True, board="Wood", frame_x=13.0, back_mat="Amber", posts=5):
    """The bones of a shop: panelled foot, one wide window without glass so that the goods can be seen, a door, a name board. Returns the middle of the window."""
    y0, y1 = bay
    mid, w = (y0 + y1) / 2, y1 - y0
    ops = [opening(mid, sill_z, w, head_z - sill_z, False, trim=0, deep=-13.5), opening(door_at, 8, 64, 194, True, trim=5, tm=wood)]

    def panels(U, W, P, out):
        g = np.stack([U, W * 9, 0 * U], -1)
        zone = (U > y0 - 4) & (U < y1 + 4) & (W < sill_z) & (W > 0)
        H = 10.5 + 0.35 * fbm(np.stack([U * 9, W, 0 * U], -1), 26, seed, 2)
        n = max(2, round(w / 46))
        q = ((U - y0) / w * n) % 1 - 0.5
        d = d_box(q * w / n, W, w / n / 2 - 5.5, (sill_z - 20) / 2 - 3, 1.0, 0, sill_z / 2 + 4)
        H = H + ridge(d - 1.0, 1.7, 1.8) - 2.2 * sm(0.4, -1.0, d) + 2.2 * sm(-3, -7, d)
        H = np.where(W < 12, 15.5 - 3 * sm(9, 12, W), H)
        out["h"] = np.where(zone, H, out["h"])
        out["mat"] = np.where(zone, np.where(W < 11, h.slot("Slate"), h.slot(wood)), out["mat"])
        out["part"] = np.where(zone, 0.4, out["part"])
        out["shade"] = np.where(zone, 0.96, out["shade"])
        band = (W > head_z) & (W < 262) & (np.abs(U) < END)   # the wide board above
        B = 9.0 + 3.0 * sm(head_z + 1, head_z + 3, W) + ridge(W - (head_z + 5), 3.2, 3.0) + ridge(W - 256, 4, 4.2) + 0.4 * fbm(g, 30, seed + 5, 2)
        out["h"] = np.where(band, B, out["h"])
        out["mat"] = np.where(band, h.slot(board), out["mat"])
        out["part"], out["shade"] = np.where(band, 0.62, out["part"]), np.where(band, 0.95, out["shade"])
    facade(h, seed, "plaster", ops, tone=tone, string=False, change=panels, res=2.15)
    k = h.k

    def behind(U, W):
        P = np.stack([U, W], -1)
        v = (W - sill_z) / (head_z - sill_z)
        g = light * (0.45 + 0.55 * np.exp(-(((U - mid) / (w * 0.42)) ** 2 + ((v - 0.55) / 0.5) ** 2)))
        plank_ = np.abs((U + 400) % 19 - 9.5) > 8.9
        return dict(h=-13.0 + 0.3 * fbm(P, 12, seed) - 0.8 * plank_, shade=np.clip(g * (1 - 0.35 * plank_), 0.04, 1), part=0.2, wear=0.0)
    h.field("x", y0, y1, sill_z, head_z, 2.2, behind, back_mat)
    plank(h, (-12, y0 - 3, sill_z - 2), (16.5, y1 + 3, sill_z + 2.4), wood, seed + 1)
    plank(h, (-8, y0 - 3, head_z - 3), (frame_x + 1, y1 + 3, head_z + 4), wood, seed + 2)
    for i in range(posts):
        y = lerp(y0, y1, i / (posts - 1))
        edge = i in (0, posts - 1)
        t = 4.0 if edge else 1.5
        plank(h, (frame_x - 6, y - t, sill_z + 2), (frame_x, y + t, head_z - 2), wood, seed + 3 + i, r=0.7)
        if edge:
            k.lathe([(0, 0), (3.4, 0.6), (4.0, 4), (2.4, 8), (0, 9)], 20, M=T(frame_x, y, head_z - 12) @ RY(90), mat="Brass")
    for j in (0.74,):
        k.box((3.0, w, 2.2), (frame_x - 2, mid, lerp(sill_z, head_z, j)), c=0.5, mat=wood, sh=0.95)
    top = lerp(sill_z, head_z, 0.74)
    for i in range((posts - 1) * 3 + 1):                      # small panes along the top
        y = lerp(y0, y1, i / ((posts - 1) * 3))
        k.box((2.4, 1.6, head_z - top), (frame_x - 2, y, (head_z + top) / 2), c=0.35, mat=wood, sh=0.95)
    door(h, door_at, 64, 194, 8, door_mat or wood, seed=seed + 9, handle=-1, light=lit_door)
    return mid, w


def shelf(h, y0, y1, z, x0=-12, x1=5, mat="Wood", seed=0):
    plank(h, (x0, y0, z - 2.2), (x1, y1, z), mat, seed + 5, shade=0.9)


def hat(h, at, kind, mat, r=12.0, turn=0.0):
    k = h.k
    m = T(*at) @ RZ(turn) @ RX(h.rng.uniform(-4, 4)) @ RY(h.rng.uniform(-3, 8))
    brim = lambda a, t: 1 + (0.05 * math.sin(2 * a + 1) if t < 0.35 else 0)
    if kind == 0:                                             # tall
        prof = [(r * 0.72, 0.4), (r * 1.4, 0), (r * 1.46, 1.4), (r * 1.38, 2.0), (r * 0.80, 2.0), (r * 0.74, 5), (r * 0.72, 17), (r * 0.80, 21), (r * 0.74, 22.4), (r * 0.3, 21.6), (0, 21.6)]
    elif kind == 1:                                           # round
        prof = [(r * 0.7, 0.4), (r * 1.3, 1.5), (r * 1.36, 3.2), (r * 1.28, 3.0), (r * 0.84, 1.8), (r * 0.82, 6), (r * 0.70, 11), (r * 0.4, 14.4), (0, 15.4)]
    else:                                                     # wide straw
        prof = [(r * 0.7, 0.2), (r * 1.7, -1.0), (r * 1.74, -0.2), (r * 0.84, 1.6), (r * 0.78, 8), (r * 0.70, 10), (r * 0.3, 9.4), (0, 9.4)]
    k.lathe(prof, 48, M=m, mat=mat, ang=50, lobe=brim)
    b = {0: (0.745, 3), 1: (0.845, 3.0), 2: (0.83, 3)}[kind]
    k.lathe([(r * b[0], b[1]), (r * b[0] + 0.5, b[1]), (r * b[0] + 0.4, b[1] + 3.4), (r * b[0] - 0.3, b[1] + 3.4)], 48, M=m, mat="Cloth" if mat != "Cloth" else "Linen", closed=True)
    if kind != 2:
        leaves(h, [leaf_frame(m @ Vector((0, r * 0.8, 4)), (0.1, 0.5, 1), 15, up=(1, 0, 0))], "Shell", wide=0.16, curl=0.7)


def shop_hats(h):
    """Hats on brass stands, dark against the light behind them; a striped awning; the bell over the door."""
    mid, w = shop_front(h, 41, "Kelp", 146)
    g = h.rng
    shelf(h, -186, 92, 124, x1=-1)
    for i, y in enumerate((-168, -136, -103, -69, -36, -3, 31, 66)):
        z = 61 + (22, 13, 28, 17, 30, 14, 24, 12)[i]
        h.k.lathe([(6.5, 60.4), (6.8, 61.4), (2.6, 62.6), (1.1, 65), (1.1, z - 1), (5, z + 0.5), (0, z + 1.6)], 24, (0, y, 0), mat="Brass", ang=50)
        hat(h, (0, y, z), (0, 2, 1, 1, 0, 2, 1, 0)[i], ("Slate", "Linen", "Cloth", "Leather", "Kelp", "Shell", "Slate", "Cloth")[i], (9.5, 9.5, 10.5, 10, 9.8, 9.5, 11, 9)[i], g.uniform(0, 360))
    for i, y in enumerate((-170, -146, -112, -84, -52, -18, 8, 40, 74)):       # boxes and small hats above
        if i % 3 == 1:
            hat(h, (-6, y, 124.4), 1, ("Leather", "Kelp", "Linen")[i // 3], 8, 40)
        else:
            r, t = g.uniform(8, 11.5), g.uniform(10, 17)
            h.k.lathe([(r - 0.8, 0), (r - 0.8, t - 5), (r, t - 5), (r, t - 0.5), (r - 0.6, t), (0, t)], 32, (-4, y, 124.2), mat=("Paper", "Cloth", "Kelp")[i % 3], ang=36)
            h.k.sweep([(-4, y - r - 0.2, 124.4), (-4, y - r - 0.2, 124.2 + t), (-4, y, 124.8 + t), (-4, y + r + 0.2, 124.2 + t), (-4, y + r + 0.2, 124.4)], 1.0, section=[(-0.3, -1.6), (0.3, -1.6), (0.3, 1.6), (-0.3, 1.6)], up=(1, 0, 0), mat="Linen")
    awning(h, -189, 95, (9, 254), (19.2, 203), 15, seed=2)
    bell(h, T(13.5, 105, 222), 5.2)
    h.k.sweep(curve([(8, 105, 232), (13.5, 105, 233), (13.5, 105, 224)], 10), 0.9, 8, mat="Steel")
    bracket_lamp(h, 180, 196, 14.5, 3.6)
    roof_slates(h, 31, pipe=None, wide=19)
    h.grow = lambda P: 0.3 * (1 - sm(0, 40, P[:, 2])) + 0.3 * sm(0.1, 0.5, pn(P, 50, 9)) * sm(262, 290, P[:, 2])


def shop_clocks(h):
    """The clock mender: dials of every size, all of them at a quarter past five; a great one in the middle that still goes."""
    mid, w = shop_front(h, 42, "Cloth", -148, bay=(-92, 186), board="Cloth", light=0.6, posts=5)
    look = T(0, 0, 0)
    g = h.rng
    k = h.k
    m0 = lambda x, y, z: T(x, y, z) @ RZ(90) @ RX(90)         # dial looks to +X, its up is +Z
    clock_face(h, m0(8, 47, 136), 40, 5.25, lit=False)
    import kit_hd_parts as parts
    parts.gear(h, T(-8, -2, 112) @ RY(90), 22, 22, 4, "Brass", 6)
    parts.gear(h, T(-7, 96, 92) @ RY(90), 17, 18, 4, "Steel", 5)
    parts.gear(h, T(-9, 104, 168) @ RY(90), 26, 26, 4, "Brass", 6)
    spots = [(-74, 84, 12), (-50, 110, 9), (-76, 128, 14), (-44, 150, 10), (-72, 178, 11), (-20, 78, 11), (-22, 172, 13), (136, 82, 13), (165, 100, 11), (138, 122, 11), (164, 140, 14), (134, 168, 14), (168, 182, 10), (110, 200, 7), (70, 192, 8), (14, 194, 7)]
    for i, (y, z, r) in enumerate(spots):
        if i % 4 == 2:                                        # a case round it
            h.stone((-13, y - r * 1.4, z - r * 1.6), (1, y + r * 1.4, z + r * 1.5), 1.6, r=1.4, rough=0.3, bites=0.2, split=0.1, skip=("-x",), seed=i, mat="Wood", crack=0)
        clock_face(h, m0(2.5 + (i % 3), y, z), r, 5.25 + (g.uniform(-3, 3) if i % 5 == 0 else 0), rim=("Brass", "Steel", "Wood")[i % 3], lit=i % 6 == 3)
        if i % 3 == 0 and z > 100:                            # pendulum
            k.sweep([(3, y, z - r), (3, y + 3, z - r - 16)], 0.6, 6, mat="Brass")
            k.lathe([(3.6, -0.7), (3.6, 0.7), (0, 1.2)], 18, M=T(3, y + 3.2, z - r - 18) @ RY(90), mat="Brass")
    for i in range(9):                                        # alarm clocks and springs on the sill
        y = -80 + 30 * i
        k.lathe([(5, -3), (5.6, -2), (5.6, 2), (5, 3)], 28, M=T(4, y, 67.5) @ RY(84), mat="Brass" if i % 2 else "Steel", ang=40)
        k.lathe([(4.6, 3.1), (0, 3.4)], 28, M=T(4, y, 67.5) @ RY(84), mat="Shell")
        for s in (-1, 1):
            k.ball((4.4, 4.4, 3.0), (4, y + s * 3.4, 73.6), 14, 8, mat="Brass")
    awning(h, -95, 189, (9, 254), (18.6, 214), 12, ("Kelp", "Linen"), 5, drop=8)
    # a pocket watch as large as a plate hangs over the door
    def watch(h, m):
        k.sweep([m @ Vector((0, 0, 1)), m @ Vector((0, 0, -4))], 0.8, 8, mat="Brass")
        clock_face(h, m @ T(0, 0, -17) @ RZ(90) @ RX(90), 12, 5.25, lit=True, deep=0.2)
    hanging_sign(h, -148, 250, watch, 20)
    roof_seams(h, 32, pipe=None)
    h.grow = lambda P: 0.3 * (1 - sm(0, 40, P[:, 2]))


def shop_closed(h):
    """Closed since the last boat: a roller shutter come down askew, planks across the door, bills over bills, the awning tied up."""
    k = h.k
    ops = [opening(-48, 56, 270, 158, False, trim=0, deep=-9), opening(146, 8, 64, 194, True, trim=5, tm="Wood")]
    facade(h, 43, "plaster", ops, fallen=((112, 226, 15), (-178, 60, 14)), tone=0.86, string=False)

    def roller(U, W):
        P = np.stack([U, W], -1)
        low = 74 + (U + 48) * 0.055                           # hangs askew
        q = (W - U * 0.02) % 8.4
        H = 5.5 + 2.4 * np.sin(q / 8.4 * math.pi) ** 0.7 + 0.35 * fbm(P, 20, 3) - 4.5 * np.exp(-(((U + 100) / 17) ** 2 + ((W - 120) / 15) ** 2)) - 3 * np.exp(-(((U - 40) / 12) ** 2 + ((W - 150) / 18) ** 2))
        up = W > low
        n = np.floor((W - U * 0.02) / 8.4).astype(int)
        glow = 0.32 + 0.3 * np.exp(-((U + 20) / 60) ** 2)
        bar = (W > low) & (W < low + 5)
        return dict(h=np.where(up, np.where(bar, 9.0, H), -7), mat=np.where(up, np.where(bar, h.slot("Steel"), h.slot("Wood")), h.slot("Amber")), shade=np.where(up, 0.95 - 0.25 * (q < 1.2), glow), part=np.where(up, 0.05 + 0.9 * hc.nhash(n, n * 0, n * 0, 3), 0.5))
    h.field("x", -183, 87, 56, 214, 1.3, roller, "Wood")
    for y in (-183, 87):
        plank(h, (-6, y - 5, 50), (14, y + 5, 216), "Wood", y)
    plank(h, (-6, -188, 48), (17, 92, 57), "Wood", 5)
    plank(h, (-4, -188, 212), (15, 92, 222), "Wood", 6)
    door(h, 146, 64, 194, 8, "Wood", seed=49, handle=-1, light=False)
    for i, (z, a) in enumerate(((70, 9), (112, -13), (150, 5))):
        plank(h, (4, 146 - 45, z - 5), (7.2, 146 + 45, z + 5), "Wood", 60 + i, turn=a, bites=1.0)
        for s in (-1, 1):
            k.rivet((7.6, 146 + s * 38 * math.cos(math.radians(a)), z + s * 38 * math.sin(math.radians(a))), (1, 0, 0), 1.6, 10, mat="Steel")
    # bills, one over the other, with corners that let go
    g = h.rng
    for i in range(17):
        y, z = (g.uniform(-172, 66), g.uniform(92, 176)) if i < 13 else (g.uniform(92, 108), g.uniform(80, 180))
        w, hh = g.uniform(22, 40), g.uniform(28, 46)
        z = min(z, 210 - hh)
        u, v = grid(12, 14)
        t = math.radians(g.uniform(-7, 7))
        curl = g.choice((0.0, 0.0, 6.0, 11.0))
        c = np.clip((u if i % 2 else 1 - u) + v - 1.3, 0, 1)
        a, b = (u - 0.5) * w, v * hh - c * curl * 1.2
        x = (8.6 if i < 13 else 8.4) + 0.10 * i + c * curl + 0.4 * pn(np.stack([a, b, 0 * a + i], -1), 9, i)
        line = (np.abs((v * 7) % 1 - 0.5) < 0.17) & (np.abs(u - 0.5) < 0.36 - 0.05 * (np.floor(v * 7) % 3)) & (v < 0.68)
        block = (v > 0.72) & (v < 0.90) & (np.abs(u - 0.5) < 0.38)
        shell(h, np.stack([x, y + a * math.cos(t) - b * math.sin(t), z + a * math.sin(t) + b * math.cos(t)], -1), 0.35, ("Paper", "Paper", "Linen", "Cloth", "Kelp")[i % 5], shade=np.where(line, 0.35, np.where(block, 0.45, g.uniform(0.78, 1.0))), wear=0.1)
    # the awning, rolled and tied
    t = np.linspace(0, 1, 60)
    h.tube(np.stack([12 + 0 * t, -188 + 280 * t, 240 - 5 * np.sin(t * math.pi) + 1.2 * np.sin(t * 40)], -1), 6.5 * np.ones(60), 26, "Linen", 0.10, 6, wear=0.2, ribs=7, twist=500)
    for y in (-150, -84, -18, 52):
        k.torus(6.9, 0.9, M=T(12, y, 236.2) @ RX(90), seg=26, sides=8, mat="Leather")
        k.sweep(curve([(17, y, 230), (18, y + 1, 222), (17.4, y - 2, 214)], 10), 0.8, 6, mat="Leather")
    for y in (-186, 90):
        k.sweep([(6, y, 252), (13, y, 240)], 1.2, 8, mat="Steel")
    for i in range(3):                                        # a crate and letters that came too late
        plank(h, (4, -170 + i * 9, 0), (18, -162 + i * 9, 30), "Wood", 80 + i)
    plank(h, (3, -171, 26), (19, -143, 31), "Wood", 85)
    roof_slates(h, 33, wide=16, lost=0.09)
    h.grow = lambda P: 0.55 * (1 - sm(0, 70, P[:, 2] + 20 * pn(P, 34, 3))) + 0.5 * sm(0.0, 0.4, pn(P, 50, 9)) * sm(262, 290, P[:, 2])


# ---------------------------------------------------------------- More shops

def loaf(h, at, long, r, turn=0.0, mat="Leather", cuts=3, seed=1):
    u, v = grid(30, 26)
    a = u * TAU
    t = (v - 0.5) * 2
    q = np.sqrt(np.clip(1 - np.abs(t) ** 2.6, 0, 1))
    slash = np.zeros(u.shape)
    for i in range(cuts):
        c = lerp(-0.55, 0.55, (i + 0.5) / cuts) if cuts > 1 else 0
        slash = np.maximum(slash, sm(0.13, 0.03, np.abs(t - c - 0.12 * np.cos(a))) * sm(0.2, 0.7, np.sin(a)))
    rad = r * q * (1 - 0.13 * slash) * (1 + 0.05 * pn(np.stack([np.cos(a), np.sin(a), t * 2], -1), 0.8, seed))
    P = np.stack([np.cos(a) * rad, t * long / 2, np.sin(a) * rad * 0.8 + r * 0.72], -1)
    m = np.array(T(*at) @ RZ(turn))
    P = P @ m[:3, :3].T + m[:3, 3]
    shell(h, P[:-1], 0.4, mat, shade=0.70 + 0.35 * slash, cover=0.0, wear=1.0, close=True)


def shop_baker(h):
    """Loaves of wax in rows, a cake that will keep for ever, and a sheaf of brass over the door."""
    mid, w = shop_front(h, 44, "Wood", 148, board="Wood", light=1.0, posts=4)
    g = h.rng
    for z in (94, 128):
        shelf(h, -184, 90, z, x1=4, seed=int(z))
    for i in range(13):
        loaf(h, (-1 + g.uniform(-1, 1), -174 + 21 * i, 60.5), 19, 6.6, g.uniform(60, 120), "Leather" if i % 3 else "Bone", 3, i)
    for i in range(9):
        y = -170 + 30 * i
        if i % 3 == 1:                                        # a stack of rounds
            for q in range(3):
                h.k.lathe([(9.5, 0), (11, 2.4), (10, 5), (6, 6.4), (0, 6.6)], 36, (-1, y, 94.3 + 6.2 * q), mat="Bone" if q % 2 else "Leather", sh=0.95, ang=70, lobe=lambda a, t: 1 + 0.03 * math.cos(5 * a))
        elif i % 3 == 0:                                      # plaits
            t = np.linspace(0, 1, 40)
            for q in range(3):
                h.tube(np.stack([-1 + 3.0 * np.sin(t * 16 + q * 2.09), y - 13 + 26 * t, 98.6 + 1.9 * np.cos(t * 32 + q * 4.18)], -1), [1.4, 3.4, 3.6, 1.4], 14, "Leather", 0.06, 4)
        else:
            for q in range(4):
                h.k.ball((9, 9, 7), (-4 + 7 * (q % 2), y - 5 + 10 * (q // 2), 97.6), 18, 10, mat="Bone", sh=0.95)
    for i in range(7):                                        # cakes on stands
        y = -160 + 38 * i
        h.k.lathe([(6, 128), (6, 129), (1.4, 130), (1.4, 134), (11, 135), (11.4, 136), (0, 136)], 36, (-2, y, 0), mat="Brass")
        if i % 2:
            for q in range(3):
                r = 9.5 - 2.6 * q
                h.k.lathe([(r, 0), (r + 0.3, 1), (r, 5), (r - 1.2, 6), (0, 6)], 36, (-2, y, 136.2 + 6 * q), mat=("Linen", "Cloth", "Linen")[q], ang=50, lobe=lambda a, t: 1 + 0.02 * math.cos(16 * a))
            h.k.ball(3, (-2, y, 156), 12, 8, mat="Amber")
        else:
            for q in range(7):
                p = polar(5.4 if q else 0, 60 * q)
                h.k.lathe([(3.0, 0), (3.6, 2), (2.4, 4), (0, 5.4)], 16, (-2 + p[0], y + p[1], 136.3 + (3 if q == 0 else 0)), mat=("Bone", "Cloth", "Amber")[q % 3], ang=60)
    for i in range(9):                                        # rings on a rail in the small panes
        h.k.torus(5.4, 2.0, M=T(2, -168 + 31 * i, 186) @ RX(90 + g.uniform(-20, 20)), seg=26, sides=12, mat="Leather")
    h.k.sweep([(2, -186, 191), (2, 92, 191)], 1.0, 8, mat="Brass")
    awning(h, -189, 95, (9, 254), (19.2, 207), 10, ("Linen", "Leather"), 8, drop=9)

    def sheaf(h, m):
        frames = []
        for i in range(26):
            a = (i / 25 - 0.5) * 2
            foot = m @ Vector((h.rng.uniform(-1, 1), a * 5, -30))
            tie = m @ Vector((h.rng.uniform(-1, 1), a * 2.2, -18))
            tip = m @ Vector((h.rng.uniform(-1.5, 1.5), a * 12, -4 - 5 * a * a))
            line = curve([foot, tie, tip], 8)
            h.k.sweep(line, 0.45, 5, mat="Brass", sh=0.9)
            way = nrm(line[-1] - line[-2])
            for q in range(5):
                p = Vector(tip) + Vector(way) * (q * 1.7)
                for s in (-1, 1):
                    frames.append(leaf_frame(p, np.array(way) + np.array([0, s * 0.6, 0]), 3.0, up=(1, 0, 0)))
        leaves(h, frames, "Brass", wide=0.30, curl=0.2, nu=1, nv=4)
        h.k.torus(4.2, 1.0, M=m @ T(0, 0, -18) @ SC(0.7, 1, 1), seg=20, sides=8, mat="Cloth")
    hanging_sign(h, 148, 250, sheaf, 19)
    roof_slates(h, 34, mat="Slate", tail="round", wide=14, rows=5)
    h.grow = lambda P: 0.3 * (1 - sm(0, 40, P[:, 2]))


def jar(h, at, r, t, fill="Amber", lid="Brass", seg=24, level=0.7):
    k = h.k
    x, y, z = at
    k.lathe([(r * 0.86, 0), (r, 1.0), (r, t * 0.72), (r * 0.80, t * 0.84), (r * 0.62, t * 0.88), (r * 0.62, t * 0.92), (0, t * 0.92)], seg, (x, y, z), mat=fill, ang=60, sh=lambda p: 0.9 if p.z < z + t * level else 0.45)
    k.lathe([(r * 0.70, t * 0.90), (r * 0.74, t * 0.96), (r * 0.5, t * 1.0), (r * 0.2, t * 1.03), (r * 0.24, t * 1.09), (0, t * 1.13)], seg, (x, y, z), mat=lid)
    k.torus(r * 1.0, 0.35, (x, y, z + t * level), seg=seg, sides=5, mat=lid)


def shop_jars(h):
    """The apothecary: jars of light, bundles of dried weed, scales; a mortar of brass over the door."""
    mid, w = shop_front(h, 45, "Slate", -148, bay=(-92, 186), board="Slate", light=0.30, posts=6)
    g = h.rng
    for z in (92, 122, 152):
        shelf(h, -90, 184, z, x1=2, seed=int(z))
    fills = ("Amber", "Glass", "Kelp", "Amber", "Shell", "Teal", "Leather", "Glass", "Amber")
    n = 0
    for z in (60.4, 92, 122, 152):
        y = -84
        while y < 180:
            r = g.uniform(4.2, 8.2)
            t = g.uniform(14, 24)
            jar(h, (-3 + g.uniform(-2, 2.5), y + r, z), r, t, fills[(n * 4 + int(z)) % 9], "Brass" if n % 3 else "Wood", level=g.uniform(0.4, 0.85))
            y += 2 * r + g.uniform(1.2, 4.5)
            n += 1
    for i in range(7):                                        # bundles hanging in the small panes
        y = -72 + 40 * i
        frames = []
        for q in range(16):
            a = q * 2.4
            frames.append(leaf_frame((4, y, 206), (math.cos(a) * 0.35, math.sin(a) * 0.35, -1), g.uniform(16, 26), g.uniform(0, 360)))
        leaves(h, frames, ("Kelp", "Moss", "Linen")[i % 3], wide=0.13, curl=0.5, nu=1, nv=6)
        h.k.torus(1.8, 0.7, (4, y, 203), seg=12, sides=6, mat="Linen")

    def mortar(h, m):
        k = h.k
        k.lathe([(6, 0), (7, 1), (4, 4), (3.6, 6), (8, 10), (10.5, 18), (11.5, 25), (12.4, 26), (12, 27), (10.8, 26), (9.6, 18), (0, 12)], 48, M=m @ T(-4, 0, -30) @ SC(0.72, 0.9, 0.9), mat="Brass", ang=45)
        k.sweep([m @ Vector((0, 3, -20)), m @ Vector((0, 12, 1))], [2.6, 1.6, 2.4], 14, mat="Shell")
        for s in (-1, 1):
            k.sweep([m @ Vector((0, s * 10.4, 0)), m @ Vector((0, s * 11.4, -6))], 0.5, 6, mat="Steel")
    hanging_sign(h, -148, 250, mortar, 19)
    # a shallow hood of tin with a cut rim instead of cloth
    u, v = grid(120, 16)
    P = np.stack([9 + 10 * v, -95 + 284 * u, 238 - 22 * v ** 1.4 - 3.4 * np.abs(np.sin(u * 47)) * sm(0.85, 1, v) + 0.7 * np.sin(u * 95) * v], -1)
    shell(h, P, 1.0, "Teal" if False else "Kelp", shade=0.95, wear=1.0, part=0.3)
    bracket_lamp(h, -108, 200, 14.5, 3.8, "Teal")
    roof_seams(h, 35)
    h.grow = lambda P: 0.3 * (1 - sm(0, 40, P[:, 2]))


def horn(h, m, size, mat="Brass", coil=True):
    """A tin horn: one turn of tube, then a wide bell. Drawn in the plane YZ of m, its mouth looks up and out."""
    n = 90
    t = np.linspace(0, 1, n)
    a = -0.5 + t * (TAU * 1.12 if coil else 2.2)
    q = 0.42 * (1 - 0.12 * t)
    y, z = np.cos(a) * q, np.sin(a) * q
    P = np.stack([0.10 * t, y, z], -1)
    end = P[-1]
    way = nrm(P[-1] - P[-2])
    run = np.linspace(0, 1, 34)[1:, None]
    P = np.concatenate([P, end + way * run * 0.80 + np.array([0.30, 0, 0.12]) * run ** 2])
    s = np.linspace(0, 1, len(P))
    R = np.interp(s, [0, 0.03, 0.05, 0.5, 0.75, 0.88, 0.95, 1.0], [0.045, 0.045, 0.03, 0.05, 0.07, 0.12, 0.19, 0.29])
    M = np.array(m @ SC(size))
    W = P @ M[:3, :3].T + M[:3, 3]
    # open bell: a tube grid, not capped
    tan = np.gradient(W, axis=0)
    tan /= np.linalg.norm(tan, axis=1, keepdims=True)
    up = np.array(M[:3, 0] / np.linalg.norm(M[:3, 0]))
    S = up - tan * (tan @ up)[:, None]
    S /= np.linalg.norm(S, axis=1, keepdims=True)
    O = np.cross(tan, S)
    A = np.linspace(0, TAU, 25)[:-1]
    G = W[:, None] + (S[:, None] * np.cos(A)[None, :, None] + O[:, None] * np.sin(A)[None, :, None]) * (R * size)[:, None, None]
    shell(h, np.swapaxes(G, 0, 1), size * 0.012, mat, shade=0.95, wear=0.9, close=True)
    for q in (0.3, 0.62):
        i = int(q * len(W))
        h.k.torus(R[i] * size * 1.25, size * 0.018, M=aim(tan[i], W[i]), seg=20, sides=6, mat="Steel")


def fiddle(h, m, size, mat="Wood"):
    pts = []
    for i in range(72):
        a = TAU * i / 72
        r = 0.23 + 0.045 * math.cos(2 * a) - 0.035 * math.cos(4 * a) + 0.03 * math.sin(a) * -1
        pts.append((math.cos(a) * r * 0.86 * size, math.sin(a) * r * 1.22 * size))
    h.k.plate(pts, size * 0.10, M=m, c=size * 0.022, mat=mat)
    h.k.box((size * 0.07, size * 0.50, size * 0.045), M=m @ T(0, size * 0.42, size * 0.055), c=size * 0.01, mat="Ink", sh=0.8)
    h.k.box((size * 0.09, size * 0.12, size * 0.07), M=m @ T(0, size * 0.72, size * 0.04), c=size * 0.02, mat=mat)
    h.k.box((size * 0.20, size * 0.02, size * 0.07), M=m @ T(0, -size * 0.06, size * 0.07), c=size * 0.005, mat="Linen")
    for s in (-1.5, -0.5, 0.5, 1.5):
        h.k.sweep([m @ Vector((s * size * 0.018, -size * 0.24, size * 0.08)), m @ Vector((s * size * 0.022, -size * 0.06, size * 0.115)), m @ Vector((s * size * 0.013, size * 0.68, size * 0.09))], size * 0.004, 4, mat="Brass")
        h.k.tube(size * 0.012, size * 0.08, M=m @ T(math.copysign(size * 0.05, s), size * (0.69 + 0.03 * abs(s)), size * 0.04) @ RY(math.copysign(90, s)), seg=8, mat="Ink")


def shop_horns(h):
    """The horn maker's: tin horns with wide mouths, fiddles on wires, a drum, one horn as long as the window over the front."""
    mid, w = shop_front(h, 46, "Kelp", 148, board="Wood", light=0.85, posts=4, door_mat="Cloth")
    g = h.rng
    for i, (y, z, s, r) in enumerate(((-150, 92, 36, 20), (-84, 96, 39, -14), (-14, 90, 35, 10), (50, 95, 38, 24))):
        horn(h, T(-3, y, z) @ RX(r) @ SC(0.55, 1, 1), s, "Brass" if i % 2 == 0 else "Steel")
    for i, y in enumerate((-118, -48, 20, 80)):
        m = T(2, y, 152) @ RZ(90) @ RX(90) @ RZ(g.uniform(-14, 14))
        fiddle(h, m, 46 if i != 3 else 36, ("Wood", "Leather", "Wood", "Cloth")[i])
        h.k.sweep([(2, y, 186), (2, y, 211)], 0.35, 5, mat="Steel")
    for i, y in enumerate((-172, -120, 18, 78)):              # small drums
        r = 13 - 2 * (i % 2)
        h.k.lathe([(r, 0), (r + 0.7, 0), (r + 0.7, 2), (r - 0.2, 2.2), (r - 0.2, 11.8), (r + 0.7, 12), (r + 0.7, 14), (r, 14.4), (0, 14.4)], 40, (-1, y, 60.4), mat=("Cloth", "Kelp")[i % 2], ang=40)
        h.k.lathe([(r - 0.6, 14.4), (r - 0.8, 15), (0, 15)], 40, (-1, y, 60.4), mat="Linen")
        for q in range(12):
            a, b = polar(r + 0.3, 30 * q, 62.6), polar(r + 0.3, 30 * q + 15, 72.4)
            c = polar(r + 0.3, 30 * q + 30, 62.6)
            h.k.sweep([(a[0] - 1, a[1] + y, a[2]), (b[0] - 1, b[1] + y, b[2]), (c[0] - 1, c[1] + y, c[2])], 0.4, 5, mat="Linen")
    # the long horn over the front
    t = np.linspace(0, 1, 90)
    P = np.stack([13 + 0 * t, -176 + 250 * t, 236 + 4 * np.sin(t * 5)], -1)
    R = np.interp(t, [0, 0.02, 0.05, 0.6, 0.85, 0.95, 1], [2.6, 2.8, 1.5, 3.0, 5.0, 7.5, 6.4])
    h.tube(P, R, 28, "Brass", 0.02, 20, wear=0.9)
    h.k.lathe([(7.6, 0), (13, 7), (18, 10), (18.4, 11), (12, 8), (0, 2)], 48, M=T(11, 72, 236) @ RX(-90) @ SC(0.42, 1, 1), mat="Brass", ang=60)
    for y in (-140, -60, 20):
        h.k.torus(4.0, 1.0, M=T(13, y, 236 + 4 * math.sin((y + 176) / 50)) @ RX(90), seg=24, sides=8, mat="Steel")
        h.k.box((8, 2.4, 2.4), (9, y, 231), c=0.4, mat="Steel")
    awning(h, -189, 95, (9, 224), (18.8, 198), 11, ("Kelp", "Linen"), 9, drop=7)

    def note(h, m):
        horn(h, m @ T(-7, 0, -17) @ RX(30) @ SC(0.3, 1, 1), 24, "Brass")
    hanging_sign(h, 148, 250, note, 19)
    roof_parapet(h, 36, 3)
    h.grow = lambda P: 0.3 * (1 - sm(0, 40, P[:, 2]))


# ---------------------------------------------------------------- Garden walls

def low_wall(h, seed, top=True, gap=None, mode="plaster"):
    """Round coping on both sides of a plaster core. The ends are the same for all three."""
    h.sill = "Slate"
    for s in (1, -1):
        def face(U, W, s=s):
            P = np.stack([U + 500 * (s < 0), W], -1)
            still = sm(0, 24, 200 - np.abs(U))
            q = (U + 200) % 100
            d = d_box(q - 50, W, 37, 9.5, 7, 0, 25)
            H = 13.6 + (0.6 * facets(P, 18, seed, 0.09) + 0.8 * fbm(P, 40, seed + 1, 3) + 0.25 * fbm(P, 5, seed + 2, 2)) * still + ridge(d - 1.0, 1.8, 1.8) - 1.8 * sm(0.5, -0.8, d)
            foot = W < 11.5
            gapu = np.minimum(q, 100 - q)
            F = 18.2 + 0.7 * fbm(P, 16, seed + 3) * still - 2.6 * sm(1.6, 0.3, gapu) - np.maximum(0, W - 9) * 1.3
            H = np.where(foot, F, H - 1.6 * sm(1.3, 0.2, gapu))
            return dict(h=H, mat=np.where(foot, h.slot("Slate"), h.slot("Shell")), shade=np.where(d < 0, 0.92, 1.0) * (1 - 0.35 * sm(1.6, 0.4, gapu)), part=0.0)
        if s > 0:
            h.field("x", -200, 200, 0, 40, 1.4, face, "Shell", skirt=0)
        else:                                                 # the other side, turned round
            inner = hc.Hd(h.row)
            inner.mats = h.mats
            inner.field("x", -200, 200, 0, 40, 1.4, face, "Shell", skirt=0)
            join(h, inner, RZ(180))
            break
    h.k.box((22, 399.8, 38), (0, 0, 19.5), c=0, mat="Shell", sh=0.7, part=0.0)
    js = [-200, -100, 0, 100, 200]
    for i, (a, b) in enumerate(zip(js, js[1:])):
        if gap is not None and i == gap:
            continue
        rim = (("-y",) if i == 0 else ()) + (("+y",) if i == 3 else ())
        h.stone((-19.4, a + (0.6 if i else 0), 38), (19.4, b - (0.6 if i < 3 else 0), 47.5), 1.6, r=4.2, rough=0.55, bites=0.8, corners=0.9, skip=(), rim=rim, seed=seed + 9 + i, mat="Slate", crack=0.4)


def low_tulips(h):
    low_wall(h, 51)
    kinds = ("Linen", "Cloth", "Amber", "Shell", "Linen", "Cloth", "Amber")
    g = h.rng
    for m in (-150, -50, 50, 150):
        h.stone((-10, m - 37, 46), (10, m + 37, 49.6), 1.5, r=1.0, rough=0.3, bites=0.6, corners=0.4, split=0.1, skip=("-z",), seed=m, mat="Brass", crack=0)
        h.k.box((17, 71, 0.8), (0, m, 49.5), c=0.2, mat="Silt", sh=0.8)
        frames = []
        for i in range(26):
            y = m - 33 + 66 * (i + 0.5) / 26
            x = (-5.2, 0.2, 5.2)[i % 3] + g.uniform(-1, 1)
            tulip(h, (x, y, 49.8), g.uniform(3.0, 4.8), kinds[(i * 3 + m // 50) % 7], g.uniform(2.3, 2.8), 0, lean=(0.1 * (i % 3 - 1), 0))
            for q in range(3):
                a = g.uniform(0, TAU)
                frames.append(leaf_frame((x, y, 49.6), (math.cos(a), math.sin(a), 0.7), g.uniform(6, 9)))
        leaves(h, frames, "Kelp", wide=0.2, curl=0.5, fold=0.3, nu=1, nv=5)
    h.grow = lambda P: 0.5 * (1 - sm(0, 36, P[:, 2] + 12 * pn(P, 24, 3)))


def low_rail(h):
    """Rings and bars of iron between small stone posts; two bars are bent apart."""
    low_wall(h, 52)
    k = h.k
    for y in (-191, -96, 0, 96, 191):
        if abs(y) < 190:
            h.stone((-7, y - 7, 47), (7, y + 7, 55), 1.4, r=1.6, rough=0.5, bites=0.8, corners=0.6, skip=("-z",), seed=y + 300, mat="Shell", crack=0)
            k.lathe([(4.4, 55), (4.8, 56), (3, 57), (3.4, 58.6), (1.4, 59.9), (0, 60)], 24, (0, y, 0), mat="Brass")
    for z in (49.6, 57.2):
        k.sweep([(0, -200, z), (0, 200, z)], 1.1, 10, mat="Steel", part=0.0)
    for i in range(48):
        y = -196 + 8.33 * i
        if abs(y - 100) < 6 or min(abs(y - c) for c in (-96, 0, 96)) < 8:
            continue
        bow = 2.2 * math.copysign(1, y - 100) if abs(y - 100) < 16 else 0
        k.sweep(curve([(0, y, 48), (0, y + bow, 53), (0, y, 57)], 7), 0.8, 7, mat="Steel", sh=0.95)
        if i % 2:
            k.torus(2.4, 0.5, M=T(0, y + 4.1, 53.4) @ RY(90), seg=18, sides=6, mat="Brass")
    h.grow = lambda P: 0.5 * (1 - sm(0, 36, P[:, 2] + 12 * pn(P, 24, 5)))


def low_trough(h):
    """Half way along a stone is gone and tin clover grows in the gap; beside it a trough for horses that never came back."""
    low_wall(h, 53, gap=2)
    k = h.k
    h.stone((-15, 2, 24), (15, 40, 40), 1.6, r=3, rough=1.6, bites=3, corners=2, skip=("-z",), seed=4, mat="Shell")
    h.stone((-13, 38, 24), (14, 70, 36), 1.6, r=3, rough=1.8, bites=3.5, corners=2, skip=("-z",), seed=6, mat="Slate")
    h.stone((-14, 72, 26), (15, 97, 41), 1.6, r=3, rough=1.6, bites=3, corners=2, skip=("-z",), seed=8, mat="Shell")
    frames = []
    for i in range(70):
        y, x = 50 + h.rng.gauss(0, 16), h.rng.uniform(-11, 11)
        for q in range(3):
            a = q * 2.09 + i
            frames.append(leaf_frame((x, y, 38 + 1.5 * h.rng.random()), (math.cos(a) * 0.9, math.sin(a) * 0.9, 0.8), h.rng.uniform(4, 6.5)))
    leaves(h, frames, "Kelp", wide=0.55, curl=0.4, nu=1, nv=5)
    for s, y in ((-1, -150), (-1, -50)):
        pass
    k.lathe([(11.8, 0), (12.6, 2), (12.8, 9), (13.8, 10), (13.6, 11.4), (12.2, 11.2), (11.6, 9.4), (0, 9.2)], 48, M=T(0, -120, 47) @ SC(1.0, 3.6, 1.0), mat="Shell", ang=45)
    k.lathe([(11.6, 9.6), (5, 9.8), (0, 9.8)], 48, M=T(0, -120, 47) @ SC(1.0, 3.6, 1.0), mat="Water", ang=80)
    k.lathe([(3, 0), (3.4, 1), (2, 2.4), (2, 5)], 20, (0, -66, 47.5), mat="Brass")
    k.sweep(curve([(0, -66, 52), (0, -67, 57.6), (0, -76, 58.4), (0, -80, 56)], 14), 1.5, 12, mat="Brass")
    h.grow = lambda P: 0.7 * (1 - sm(0, 40, P[:, 2] + 14 * pn(P, 24, 7)))


# ---------------------------------------------------------------- Archway

def arch_bones(h, seed, stone="Shell"):
    """Way through 220 wide and 260 high, seen from both sides: piers of dressed blocks, a flat round arch, slates on top."""
    h.sill = None
    for s in (-1, 1):
        a, b = 111, 191
        z = 0
        for i, t in enumerate((46, 40, 36, 40, 36, 40, 22)):
            out = 18.5 if i == 0 else 14.5 if i < 6 else 17.5
            y0, y1 = a - (1.5 if i in (0, 6) else 0), b
            cut = None if i in (0, 6) else (a + (30 if i % 2 else 48))
            for lo, hi in ([(y0, y1)] if cut is None else [(y0, cut - 0.6), (cut + 0.6, y1)]):
                p, q = sorted((s * lo, s * hi))
                h.stone((-out, p, z + 0.5), (out, q, z + t - 0.5), 1.9, r=3.0, rough=0.9, bites=1.2, corners=1.0, skip=("-z",) if i == 0 else (), seed=seed + i * 3 + s + lo * 0.01, mat="Slate" if i in (0, 6) else stone, crack=0.35)
            z += t
        p, q = sorted((s * 191, s * 200))
        zz = 0
        for t in (52,) * 5 + (50,):                           # the strip that all walls share
            h.stone((-13, p, zz + (0.4 if zz else 0)), (13, q, zz + t - 0.4), 2.0, r=1.4, rough=0.4, bites=0, corners=0, split=0.4, skip=("-z",), rim=("-y" if s < 0 else "+y",), seed=7, mat="Slate", crack=0, part=0.0)
            zz += t
    # the ring: from (±110, 258) over (0, 284)
    R = (110 ** 2 + 26 ** 2) / (2 * 26)
    cz = 284 - R
    lim = math.degrees(math.asin(112 / R))
    n = 13
    for i in range(n):
        a0, a1 = lerp(-lim, lim, i / n), lerp(-lim, lim, (i + 1) / n)
        key = i == n // 2
        am = math.radians((a0 + a1) / 2)
        half = R * math.radians(a1 - a0) / 2 - 0.5
        m = T(0, math.sin(am) * R, cz + math.cos(am) * R) @ RX(-math.degrees(am))
        d = 17.5 if key else 15.5 - 0.8 * (i % 2)
        h.stone((-d, -half, -3 if key else 0), (d, half, 27 if key else 22 - 0.6 * (i % 3)), 1.7, r=2.4, rough=0.8, bites=1.0, corners=0.8, seed=seed + 40 + i, mat="Slate" if key or i % 2 else stone, crack=0.2, M=m)
    def spandrel(U, W):
        P = np.stack([U, W], -1)
        row = np.floor((W - 254) / 21).astype(int)
        q = (U + 200 + 17 * (row % 2)) % 38
        ins = np.minimum(np.minimum(q, 38 - q), np.minimum((W - 254) % 21, 21 - (W - 254) % 21)) - 0.7
        H = 11.8 - 2.2 * sm(1.6, 0.1, ins) + 0.7 * fbm(P, 14, seed + 5) + 0.35 * facets(P, 11, seed + 6, 0.1)
        return dict(h=H, part=0.3 + 0.1 * (row % 2), shade=1 - 0.4 * sm(1.4, 0.2, ins), keep=np.hypot(U, W - cz) > R + 6)
    for turn in (0, 180):
        inner = hc.Hd(h.row)
        inner.mats = h.mats
        inner.field("x", -192, 192, 256, 298, 1.8, spandrel, stone, skirt=0)
        join(h, inner, RZ(turn))
    h.k.box((22, 382, 14), (0, 0, 301), c=0, mat="Slate", sh=0.5, part=0.0)
    party(h, 296)
    party_back(h)
    for sgn in (1, -1):                                       # slates on both sides
        slates(h, -190, 190, (sgn * 18.4, 297.5), (sgn * 1.0, 313.0), 2, 16, "Slate", seed + sgn, "flat", lost=0.01, slip=0.03)
    ridge_tiles(h, 0, 313.6, 11, r=5.6)


def party_back(h):
    pass


def arch_lamp(h):
    """A lamp hangs from the key stone, a small dial sits above it on either side."""
    arch_bones(h, 61)
    k = h.k
    for s in (1, -1):
        clock_face(h, T(s * 16.5, 0, 299) @ RZ(90 * s) @ RX(90), 11, 5.25)
        for q in (-1, 1):
            bracket_y = q * 148
            m = T(s * 14.5, bracket_y, 196) if s > 0 else T(-14.5, bracket_y, 196) @ RZ(180)
            k.lathe([(3.6, 0), (3.8, 1), (2, 2)], 20, M=m @ RY(90), mat="Steel")
            lantern(h, m @ Vector((5.0 - 2, 0, -14)), 2.9)
    k.sweep([(0, 0, 282), (0, 0, 268)], 0.7, 8, mat="Steel")
    lantern(h, (0, 0, 246), 7.6)
    for s in (-1, 1):                                         # tulips in pots at the foot
        k.lathe([(9, 0), (9.6, 1), (13, 18), (14.4, 19), (14.4, 23), (12.6, 23.4), (12, 21), (0, 21)], 36, (5, s * 127, 0) if False else (4, s * 128, 0), mat="Shell", ang=40)
        for q in range(7):
            p = polar(7, 51 * q)
            tulip(h, (4 + p[0], s * 128 + p[1], 21), h.rng.uniform(12, 22), FLOWERS[q % 6], 4, 2)
    h.grow = lambda P: 0.55 * (1 - sm(0, 70, P[:, 2] + 24 * pn(P, 36, 3))) + 0.3 * sm(0.1, 0.5, pn(P, 40, 9)) * sm(285, 300, P[:, 2])


def arch_gate(h):
    """Half a gate of iron stands open, a vine of stamped tin has climbed the other side and hangs in the way."""
    arch_bones(h, 62)
    k = h.k
    # The leaf is open flat against the pier, so the way stays 220 wide.
    m = T(17.2, -112, 6) @ RZ(-90)
    W, H = 84, 226
    for x in (0, W):
        k.box((3.0, 3.0, H if x == 0 else H - 26), M=m @ T(x, 0, (H if x == 0 else H - 26) / 2), c=0.5, mat="Steel")
    for z in (4, 78, 88):
        k.box((W, 2.4, 3), M=m @ T(W / 2, 0, z), c=0.4, mat="Steel")
    top = lambda x: H - 2 - 26 * (x / W) ** 1.6
    k.sweep([m @ Vector((x, 0, top(x))) for x in np.linspace(0, W, 24)], 1.4, 8, mat="Steel")
    for i in range(1, 9):
        x = W * i / 9
        k.sweep([m @ Vector((x, 0, 4)), m @ Vector((x, 0, top(x) + 8))], 0.95, 8, mat="Steel")
        k.lathe([(1.6, 0), (2.4, 3), (0, 10)], 12, M=m @ T(x, 0, top(x) + 6), mat="Brass")
        if i % 2:
            scroll_iron(h, m @ T(x, 0, 60), 6.2, t=0.7)
            scroll_iron(h, m @ T(x, 0, 24) @ RY(180), 6.2, t=0.7)
    k.lathe([(12, -0.8), (13, 0), (12, 0.8), (10.8, 0.8), (10.8, -0.8)], 40, M=m @ T(W / 2, 0.6, 140) @ RX(90), closed=True, mat="Brass")
    frames, g = [], h.rng
    for v in range(7):                                        # the vine
        y = 118 + 10 * v * 0.9
        pts = [(16.5, y, 0)]
        for i in range(1, 9):
            pts.append((16.4 + 1.2 * math.sin(i + v), min(188, max(114, y + 16 * math.sin(i * 0.8 + v * 1.9))), min(262, i * (24 + 3 * (v % 4)))))
        if v < 3:
            pts += [(18, 100 - 18 * v, 270 + 2 * v), (18.4, 78 - 24 * v, 272 + 4 * v), (18.4, 66 - 26 * v, 250 + 6 * v)]
        line = curve(pts, 80)
        h.tube(np.array([tuple(p) for p in line]), [1.7, 1.4, 1.0, 0.5], 9, "Steel", 0.12, 5, drop=False)
        for i, p in enumerate(line):
            if i > 3 and g.random() < 0.72:
                for _ in range(2):
                    frames.append(leaf_frame(p, (0.7, g.uniform(-0.9, 0.9), g.uniform(-0.9, 0.5)), g.uniform(8, 13), up=(1, 0, 0.4)))
    leaves(h, frames, "Kelp", wide=0.44, curl=0.5, fold=0.3, nu=2, nv=4, drop=False)
    for i in range(12):
        p = (18, g.uniform(116, 186), g.uniform(60, 240))
        k.ball(4.4, p, 14, 9, mat="Amber", sh=0.7)
    k.sweep([(0, 0, 282), (0, 0, 272)], 0.7, 8, mat="Steel")
    bell(h, T(0, 0, 272), 8.0)
    h.grow = lambda P: 0.6 * (1 - sm(0, 80, P[:, 2] + 24 * pn(P, 36, 5)))


PIECES = {
    "SM_Town_Wall_HD": (wall_plaster, 6400, 1024),
    "SM_Town_Wall_HD2": (wall_timber, 6400, 1024),
    "SM_Town_Wall_HD3": (wall_oriel, 7000, 1024),
    "SM_Town_WallAlt_HD": (shop_hats, 7400, 1024),
    "SM_Town_WallAlt_HD2": (shop_clocks, 7600, 1024),
    "SM_Town_WallAlt_HD3": (shop_closed, 6400, 1024),
    "SM_Town_ShopFront_HD": (shop_baker, 7600, 1024),
    "SM_Town_ShopFront_HD2": (shop_jars, 7600, 1024),
    "SM_Town_ShopFront_HD3": (shop_horns, 7600, 1024),
    "SM_Town_WallLow_HD": (low_tulips, 4200, 1024),
    "SM_Town_WallLow_HD2": (low_rail, 3600, 1024),
    "SM_Town_WallLow_HD3": (low_trough, 3400, 1024),
    "SM_Town_Archway_HD": (arch_lamp, 6000, 1024),
    "SM_Town_Archway_HD2": (arch_gate, 7200, 1024),
}
