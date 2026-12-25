"""Contact sheets and manifest of the icons, with ordinary Python and Pillow.
python art4b_icons_sheet.py [--kind Path] [--out FILE] [--cell 128]"""
import argparse, glob, json, os
from PIL import Image, ImageDraw
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
ap = argparse.ArgumentParser()
ap.add_argument("--kind", default="")
ap.add_argument("--only", default="")
ap.add_argument("--dir", default=os.path.join(ROOT, "Art", "Export5", "Icons"))
ap.add_argument("--out", default="")
ap.add_argument("--cell", type=int, default=128)
ap.add_argument("--columns", type=int, default=8)
ap.add_argument("--manifest", action="store_true")
a = ap.parse_args()
facts = {os.path.basename(f)[:-5]: json.load(open(f, encoding="utf-8")) for f in glob.glob(os.path.join(a.dir, "_facts", "*.json"))}
if a.manifest:
    rows = {f"T_Icon_{n}": dict(kind=n.split("_")[0], file=f"T_Icon_{n}.png", size=[256, 256], alpha=True, srgb=True, filled=d["cover"], shows=d["text"]) for n, d in sorted(facts.items())}
    json.dump(rows, open(os.path.join(a.dir, "manifest_icons.json"), "w", encoding="utf-8"), indent=1, ensure_ascii=False)
    print(len(rows), "rows")
if a.out:
    order = {n: i for i, n in enumerate(open(os.path.join(a.dir, "_facts", "order.txt")).read().split())} if os.path.exists(os.path.join(a.dir, "_facts", "order.txt")) else {}
    names = [n for n in facts if (not a.kind or n.split("_")[0] in a.kind.split(",")) and (not a.only or n.split("_", 1)[1] in a.only.split(","))]
    names.sort(key=lambda n: (order.get(n, 9999), n))
    c, small, cols = a.cell, 48, a.columns
    w, h = c + small + 14, c + 20
    page = Image.new("RGB", (cols * w, -(-len(names) // cols) * h), (22, 27, 32))
    pen = ImageDraw.Draw(page)
    for i, n in enumerate(names):
        x, y = i % cols * w + 4, i // cols * h + 2
        pic = Image.open(os.path.join(a.dir, f"T_Icon_{n}.png")).convert("RGBA")
        for s, at in ((c, (x, y)), (small, (x + c + 4, y + c - small))):
            p = pic.resize((s, s), Image.LANCZOS)
            page.paste(p, at, p)
        pen.text((x + 2, y + c + 3), n.split("_", 1)[1], fill=(200, 205, 210))
    page.save(a.out, quality=90)
    print(page.size, len(names))
