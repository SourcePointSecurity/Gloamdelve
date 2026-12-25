"""Icons of round four, second part: parts, roads, paths, callings, friends, places, elite traits, goals.

    python Tools\\blender_gate.py --limit 900 -- --python Tools\\blender\\art4b_icons.py -- [--only A,B] [--kind Path,Part] [--share 0/3] [--out DIR] [--samples 48]

Writes T_Icon_<name>.png (256 x 256, clear background) into Art\\Export5\\Icons and one facts file per share.
art4b_icons_sheet.py (ordinary Python) joins the facts into manifest_icons.json and lays the contact sheets.
"""
import argparse
import json
import os
import sys
import time
import traceback

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import art4b_icons_core as core  # noqa: E402
import art4b_icons_paths  # noqa: E402,F401
import art4b_icons_things  # noqa: E402,F401
import kit_common as kc  # noqa: E402

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
ap = argparse.ArgumentParser()
ap.add_argument("--only", default="")
ap.add_argument("--kind", default="")
ap.add_argument("--share", default="0/1")
ap.add_argument("--out", default=os.path.join(kc.ROOT, "Art", "Export5", "Icons"))
ap.add_argument("--samples", type=int, default=48)
args = ap.parse_args(argv)
names = [n for n in core.ICONS if (not args.only or n in args.only.split(",") or n.split("_", 1)[1] in args.only.split(",")) and (not args.kind or n.split("_")[0] in args.kind.split(","))]
i, n = map(int, args.share.split("/"))
names = names[i::n]
facts_dir = os.path.join(args.out, "_facts")
os.makedirs(facts_dir, exist_ok=True)
again = os.path.join(facts_dir, "again.txt")          # names written here while a job waits for its place are made too
if os.path.exists(again):
    with open(again, encoding="utf-8") as handle:
        wanted = handle.read().split()
    names += [n for n in core.ICONS if n not in names and (n in wanted or n.split("_")[0] in wanted)]
    os.remove(again)
with open(os.path.join(facts_dir, "order.txt"), "w") as handle:
    handle.write("\n".join(core.ICONS))
start = time.time()
for name in names:
    try:
        facts = core.render(name, os.path.join(args.out, f"T_Icon_{name}.png"), samples=args.samples)
        facts["text"] = core.ICONS[name][4]
        with open(os.path.join(facts_dir, name + ".json"), "w", encoding="utf-8") as handle:
            json.dump(facts, handle)
        print(f"ICON {name:<34} tris {facts['tris']:>6} cover {facts['cover']:.2f} light {facts['light']:.2f} shape {facts['shape']:.2f} {'; '.join(facts['bad'])}", flush=True)
    except Exception:
        print(f"PROBLEM {name}")
        traceback.print_exc()
print(f"ICONS4B {len(names)} pictures in {time.time() - start:.0f} s")
