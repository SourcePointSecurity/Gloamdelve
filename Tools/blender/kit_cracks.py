"""Seeded fracture geometry shared by the Blender art kit and game surface export."""
import math
import random
import numpy as np


def crack_pattern(size, seed):
    """Distance in pixels to the nearest crack over its half width there (below 1 = inside), one square."""
    rng = random.Random(seed)
    field = np.full((size, size), 9.0, np.float32)

    def line(a, b, wa, wb):
        pad = 14 + max(wa, wb) * 9
        x0, x1 = int(max(0, min(a[0], b[0]) - pad)), int(min(size, max(a[0], b[0]) + pad))
        y0, y1 = int(max(0, min(a[1], b[1]) - pad)), int(min(size, max(a[1], b[1]) + pad))
        if x1 <= x0 or y1 <= y0:
            return
        yy, xx = np.mgrid[y0:y1, x0:x1].astype(np.float32)
        dx, dy = b[0] - a[0], b[1] - a[1]
        t = np.clip(((xx - a[0]) * dx + (yy - a[1]) * dy) / max(dx * dx + dy * dy, 1e-6), 0, 1)
        far = np.hypot(xx - (a[0] + t * dx), yy - (a[1] + t * dy))
        field[y0:y1, x0:x1] = np.minimum(field[y0:y1, x0:x1], far / np.maximum(wa + (wb - wa) * t, 0.35))

    half = size / 2
    unit = size / 1024
    nodes = []

    def walk(at, way, long, wide, deep):
        steps = max(3, int(long / (30 * unit)))
        p, trail = at, [at]
        for i in range(steps):
            way += rng.uniform(-0.55, 0.55)
            home = math.atan2(p[1] - half, p[0] - half)          # always tends outward
            way += 0.35 * math.sin(home - way)
            q = (p[0] + math.cos(way) * long / steps, p[1] + math.sin(way) * long / steps)
            if math.hypot(q[0] - half, q[1] - half) > half * 0.94:
                break
            f0, f1 = 1 - i / steps, 1 - (i + 1) / steps
            line(p, q, wide * f0 ** 0.7, wide * f1 ** 0.7)
            if deep < 2 and rng.random() < 0.30:
                walk(q, way + rng.choice((-1, 1)) * rng.uniform(0.5, 1.1), long * f1 * rng.uniform(0.35, 0.7), wide * 0.6 * f0, deep + 1)
            p = q
            trail.append(q)
        if deep == 0:
            nodes.append(trail)

    arms = rng.randint(7, 9)
    for i in range(arms):
        a = math.tau * (i + rng.uniform(-0.3, 0.3)) / arms
        start = (half + math.cos(a) * 26 * unit, half + math.sin(a) * 26 * unit)
        walk(start, a, half * rng.uniform(0.62, 0.95), rng.uniform(5.0, 8.5) * unit, 0)
    for ring in (0.13, 0.27, 0.45):                              # broken circles between the arms
        for i in range(len(nodes)):
            if rng.random() > 0.95 - ring:
                continue
            def on(trail):
                return min(trail, key=lambda p: abs(math.hypot(p[0] - half, p[1] - half) - half * ring * rng.uniform(0.92, 1.08)))
            a, b = on(nodes[i]), on(nodes[(i + 1) % len(nodes)])
            mid = ((a[0] + b[0]) / 2 + rng.uniform(-14, 14) * unit, (a[1] + b[1]) / 2 + rng.uniform(-14, 14) * unit)
            wide = rng.uniform(2.2, 4.2) * unit
            line(a, mid, wide, wide * 0.8)
            line(mid, b, wide * 0.8, wide)
    return field


def crack_maps(big=2048):
    """Four independent decals, sampled at 2x on both axes with matching normal maps."""
    if big not in (1024, 2048):
        raise ValueError("Expected 1024 or 2048")
    size = big // 2
    mask = np.zeros((big, big, 4), np.float32)
    normal = np.zeros((big, big, 4), np.float32)
    rng = np.random.default_rng(5)
    for k in range(4):
        field = crack_pattern(size * 2, 900 + k)                 # drawn twice as large and averaged down
        fine = np.clip(1.25 - field, 0, 1)
        gap = np.clip(fine * 1.6, 0, 1)
        crumble = np.clip(1.0 - (field - 1.0) / 2.6, 0, 1) * (field > 0.9)
        grain = rng.random((size * 2, size * 2)).astype(np.float32)
        for _ in range(2):
            grain = (grain + np.roll(grain, 1, 0) + np.roll(grain, 1, 1) + np.roll(grain, -1, 0) + np.roll(grain, -1, 1)) / 5
        grain = np.clip((grain - 0.5) * 5 + 0.5, 0, 1)
        height = -7.0 * gap - 1.6 * crumble * (0.4 + grain)
        # Heights are measured in units of the 1024 px artwork. Different
        # pixel spacing must not halve a fracture's apparent depth.
        gy, gx = np.gradient(height, 1024 / big)

        def down(a):
            return a.reshape(size, 2, size, 2).mean((1, 3))
        yy, xx = np.mgrid[0:size, 0:size].astype(np.float32)
        out = np.hypot(xx - size / 2 + 0.5, yy - size / 2 + 0.5) / (size / 2)
        edge = np.clip((0.97 - out) / 0.06, 0, 1)                # nothing touches the border of its square
        y0, x0 = (k // 2) * size, (k % 2) * size
        gap, crumble = down(gap) * edge, down(crumble * (0.35 + 0.65 * grain)) * edge
        mask[y0:y0 + size, x0:x0 + size, 0] = gap
        mask[y0:y0 + size, x0:x0 + size, 1] = np.clip(out, 0, 1)
        mask[y0:y0 + size, x0:x0 + size, 2] = crumble
        nx, ny = -down(gx) * edge * 0.55, -down(gy) * edge * 0.55
        nz = 1 / np.sqrt(1 + nx * nx + ny * ny)
        normal[y0:y0 + size, x0:x0 + size, 0] = nx * nz * 0.5 + 0.5
        normal[y0:y0 + size, x0:x0 + size, 1] = ny * nz * 0.5 + 0.5
        normal[y0:y0 + size, x0:x0 + size, 2] = nz * 0.5 + 0.5
    mask[..., 3] = normal[..., 3] = 1
    return mask, normal
