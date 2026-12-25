"""GLOAMDELVE: Bellglass Town in detail. Workshop: kit_hd_core.py; names and sizes: art4b_town_hd_rows.py.

python Tools/blender_gate.py --limit 900 -- --python Tools/blender/art4b_town_hd.py -- [options]
  --only NAMES     comma separated, e.g. SM_Town_Wall_HD,SM_Town_Floor_HD2
  --look           only build and take small pictures into --shots; no light version, nothing exported
  --shots DIR      where the small pictures go
  --view V         game, front or both (default both)
  --todo DIR       build what stands in DIR/todo.txt and has no file in DIR/done yet; several jobs may share it; starts nothing new after 10 minutes
  --lit            with --look: make the light version as well, and picture it
"""
import argparse
import importlib
import json
import os
import sys
import time
import traceback

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import bpy  # noqa: E402
import kit_common as kc  # noqa: E402
import kit_hd_core as hc  # noqa: E402
import art4b_town_hd_rows as names  # noqa: E402

PARTS = ("walls", "ground", "props", "street")


def table():
    out = {}
    for part in PARTS:
        try:
            out.update(importlib.import_module("art4b_town_hd_" + part).PIECES)
        except ModuleNotFoundError as error:
            if "art4b_town_hd_" + part not in str(error):
                raise
    return out


def note(facts):
    """Several jobs may finish at once: wait for the lock file."""
    path = os.path.join(names.OUT, "manifest_town_hd.json")
    lock = path + ".lock"
    for _ in range(300):
        try:
            os.close(os.open(lock, os.O_CREAT | os.O_EXCL))
            break
        except FileExistsError:
            time.sleep(0.2)
    try:
        kc.update_manifest(names.OUT, facts, "manifest_town_hd.json")
    finally:
        if os.path.exists(lock):
            os.remove(lock)


def one(name, make, target, picture, args):
    began = time.time()
    row = names.row(name)
    kc.reset_scene()
    h = hc.Hd(row, tile=row["pivot"] == "Top")
    make(h)
    obj = h.finish(samples=10 if args.look else 24)
    tris = len(obj.data.polygons)
    lo, hi = h.verts.min(0), h.verts.max(0)
    base = name.split("_HD")[0]
    what = names.ROWS[base][5][int(name.split("_HD")[1] or 1) - 1]
    fact = dict(tris=tris, slots=h.mats, hulls=0, size=[round(float(b - a), 2) for a, b in zip(lo, hi)], sill=kc.SILL_DEPTH if h.sill else 0, base=base, pivot=row["pivot"], collision=row["collision"], what=what)
    facts = {name: fact}
    built = time.time() - began
    small = None
    if not args.look or args.lit:
        small = h.light(target, os.path.join(args.shots if args.look else names.OUT, "Textures"), picture)
        facts[small.name] = dict(fact, tris=len(small.data.polygons), pictures=["T_" + small.name[3:] + "_N", "T_" + small.name[3:] + "_P"])
    if not args.look:
        for o in [obj] + ([small] if small else []):
            hulls = kc.add_hulls(o, dict(row, name=o.name))
            facts[o.name] = dict(facts[o.name], hulls=len(hulls))
            kc.export_fbx([o] + hulls, os.path.join(names.OUT, o.name + ".fbx"))
            for u in hulls:
                bpy.data.objects.remove(u)
        note(facts)
    if args.shots:
        sx, sy, sz = row["size"]
        wall = sy > 300 and sx < 80
        if args.view != "front":
            hc.shot([obj], os.path.join(args.shots, name + "_game.png"), 45 if wall else 40, 50, 640, 530, 32)
        if args.view != "game":
            hc.shot([obj], os.path.join(args.shots, name + "_front.png"), 24 if wall else 32, 22 if wall else 28, 640, 530, 32)
        if small:
            hc.shot([small], os.path.join(args.shots, small.name + "_front.png"), 24 if wall else 32, 22 if wall else 28, 640, 530, 16)
    print(f"HD {name:<26} {tris:>7} tris, light {len(small.data.polygons) if small else 0:>5}, slots {','.join(h.mats)}; built {built:.0f} s, all {time.time() - began:.0f} s. {'; '.join(h.notes)}", flush=True)


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--shots", default="")
    ap.add_argument("--view", default="both")
    ap.add_argument("--look", action="store_true")
    ap.add_argument("--lit", action="store_true")
    ap.add_argument("--todo", default="")
    args = ap.parse_args(argv)
    os.makedirs(names.OUT, exist_ok=True)
    if args.shots:
        os.makedirs(args.shots, exist_ok=True)
    pieces, bad = table(), []
    began = time.time()
    if args.todo:
        os.makedirs(os.path.join(args.todo, "done"), exist_ok=True)
        args.only = ",".join(open(os.path.join(args.todo, "todo.txt")).read().split())
    for name in [n for n in args.only.split(",") if n] or list(pieces):
        mark = os.path.join(args.todo, "done", name)
        if args.todo:
            if os.path.exists(mark) and (os.path.getsize(mark) or time.time() - os.path.getmtime(mark) < 900):
                continue
            if time.time() - began > 520:
                break
            open(mark, "w").close()
        try:
            one(name, *pieces[name], args)
            if args.todo:
                open(mark, "w").write("done")
        except Exception:
            traceback.print_exc()
            bad.append(name)
    print("TOWN HD DONE", "problems: " + ", ".join(bad) if bad else "no problems", flush=True)
    if bad:
        raise SystemExit(3)


main()
