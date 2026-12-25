"""GLOAMDELVE: The Sleeper in detail. Runner; the shapes are in art4b_maw_walls.py and art4b_maw_things.py, names and sizes in art4b_maw_rows.py.

python Tools\\blender_gate.py --limit 900 -- --python Tools\\blender\\art4b_maw_hd.py -- [options]
  --only NAMES     comma separated names or beginnings of names (without SM_Maw_), e.g. Wall_HD,Light
  --look           pictures only, no light version, nothing exported
  --shots DIR      where the small pictures go
  --redo           make pieces again that are already in the manifest and younger than the scripts (default: skip those with --skip)
  --skip           leave out what is already exported
"""
import argparse
import json
import math
import os
import sys
import time
import traceback

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import numpy as np  # noqa: E402
import art4b_maw_rows as names  # noqa: E402
import art4b_maw_walls as walls  # noqa: E402
import kit_common as kc  # noqa: E402
import kit_hd_core as hc  # noqa: E402

PIECES = dict(walls.PIECES)
FIT = ("Light", "Clutter", "Breakable", "Low")
try:
    import art4b_maw_things as things
    PIECES.update(things.PIECES)
except ModuleNotFoundError:
    pass


def ledger(entries):
    """Several Blenders may write at once: one after the other."""
    lock = names.MANIFEST + ".lock"
    os.makedirs(names.OUT, exist_ok=True)
    for _ in range(600):
        try:
            handle = os.open(lock, os.O_CREAT | os.O_EXCL)
            break
        except OSError:
            time.sleep(0.1)
    else:
        raise RuntimeError("manifest is locked: " + lock)
    try:
        kc.update_manifest(names.OUT, entries, os.path.basename(names.MANIFEST))
    finally:
        os.close(handle)
        os.remove(lock)


def pictures(objs, name, shots, wall, samples=20):
    hc.shot(objs, os.path.join(shots, name + "_front.png"), 24 if wall else 32, 22 if wall else 28, samples=samples)
    hc.shot(objs, os.path.join(shots, name + "_game.png"), 45 if wall else 45, 50, samples=samples)


def one(row, make, args):
    began = time.time()
    kc.reset_scene()
    h = hc.Hd(row, tile=row["pivot"] == "Top")
    make(h)
    h._take_kit()
    clean = [h.mats.index(m) for m in ("Shell", "Bone", "Amber", "Glass", "Paper", "Linen", "Steel", "Cinder") + (("Slate", "Basalt") if row["name"].startswith("SM_Maw_Low") else ()) if m in h.mats]   # nothing grows on these
    for i, (F, M) in enumerate(zip(h.F, h.M)):
        hit = np.isin(M, clean)
        if hit.any():
            base = sum(len(v) for v in h.V[:i])
            h.cover[i][np.unique(F[hit] - base)] = -1.0
    if row["name"].split("_HD")[0][7:] in FIT:                 # drawn a little too wide: the whole piece shrinks, nothing is pressed flat
        P = np.concatenate(h.V)
        lo, hi = P.min(0), P.max(0)
        mid = (lo + hi)[:2] / 2
        q = min(1.0, (row["size"][0] - 0.4) / (hi - lo)[0], (row["size"][1] - 0.4) / (hi - lo)[1], (row["size"][2] - 0.1) / hi[2])
        h.V = [(v - (mid[0], mid[1], 0)) * q for v in h.V]
    if h.grow is not None:
        plain, bare = h.grow, np.concatenate(h.cover) < -0.5
        h.grow = lambda P: np.where(np.concatenate([bare, np.zeros(len(P) - len(bare), bool)]), 0.0, plain(P))   # finish() adds the sill
    clock = [time.time()]
    obj = h.finish(samples=10 if args.look else 16)
    clock.append(time.time())
    tris = len(obj.data.polygons)
    lo, hi = h.verts.min(0), h.verts.max(0)
    if args.shots:
        os.makedirs(args.shots, exist_ok=True)
    wall = row["size"][1] > 300 and row["size"][0] < 90
    small = None
    if args.look:
        pictures([obj], row["name"], args.shots, wall, 12)
    else:
        size = [round(float(b - a), 2) for a, b in zip(lo, hi)]
        used = [m for i, m in enumerate(h.mats) if (h.slots == i).any()]
        facts = {row["name"]: dict(tris=tris, slots=h.mats, hulls=0, size=size, sill=kc.SILL_DEPTH if h.sill else 0, base=row["name"].split("_HD")[0], hint=row["collision"], what=row["what"])}
        if used != h.mats:
            h.notes.append("slots without triangles: " + ",".join(set(h.mats) - set(used)))
        small = h.light(row["light"], os.path.join(names.OUT, "Textures"), row["dots"])
        clock.append(time.time())
        print("MAW-TIME", row["name"][7:], "shape", int(clock[0] - began), "finish", int(clock[1] - clock[0]), "light", int(clock[2] - clock[1]), flush=True)
        facts[small.name] = dict(facts[row["name"]], tris=len(small.data.polygons), slots=list(h.mats), pictures=["T_" + small.name[3:] + "_N", "T_" + small.name[3:] + "_P"])
        for o in (obj, small):
            hulls = kc.add_hulls(o, dict(row, name=o.name))
            facts[o.name]["hulls"] = len(hulls)
            kc.export_fbx([o] + hulls, os.path.join(names.OUT, o.name + ".fbx"))
            for u in hulls:
                bpy.data.objects.remove(u)
        ledger(facts)
        if args.shots:
            for o in (obj, small):                            # only the view of the game, small and cheap
                hc.shot([o], os.path.join(args.shots, o.name + "_game.png"), 45, 50, 416, 344, 8)
    print(f"MAW {row['name'][7:]:<18} {tris:>7} tris, light {len(small.data.polygons) if small else 0:>5}, slots {','.join(h.mats)}; {time.time() - began:.0f} s. {'; '.join(h.notes)}", flush=True)


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--shots", default="")
    ap.add_argument("--look", action="store_true")
    ap.add_argument("--skip", action="store_true")
    args = ap.parse_args(argv)
    want = [w for w in args.only.split(",") if w]
    done = {}
    if args.skip and os.path.exists(names.MANIFEST):
        with open(names.MANIFEST, encoding="utf-8") as f:
            done = json.load(f)
    bad = []
    tried, notes = [], os.path.join(args.shots, "tried.txt") if args.shots and args.skip else ""
    if notes and os.path.exists(notes):
        with open(notes, encoding="utf-8") as f:
            tried = f.read().split()
    order = sorted(names.rows().items(), key=lambda x: tried.count(x[0]))   # what ran out of time before comes last
    for name, row in order:
        short = name[7:]
        if want and not any(short == w or (w.endswith("*") and short.startswith(w[:-1])) for w in want) or name not in PIECES:
            continue
        if args.skip and names.light_name(name) in done:
            continue
        if notes:
            os.makedirs(args.shots, exist_ok=True)
            with open(notes, "a", encoding="utf-8") as f:
                f.write(name + "\n")
        try:
            one(row, PIECES[name], args)
        except Exception:
            traceback.print_exc()
            bad.append(name)
    print("MAW DONE", "problems: " + ", ".join(bad) if bad else "no problems", flush=True)


main()
