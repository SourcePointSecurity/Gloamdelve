"""Build the offline companion from recorded Unreal floors and original game art.

    python Tools/release/atlas.py <release folder>

The normal release only needs the project sources, art and Docs/Atlas. To
refresh the archive after running both tours, append
    --refresh Saved/VigilReplay.log Saved/VigilReplay2.log
Use --archive with a different folder to test a trial run in isolation.
"""
import argparse
import json
import os
from pathlib import Path
import re
from shutil import copyfile
import sys
from urllib.parse import unquote
import zlib

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from atlas_gallery import ROOT, collect, references, regions, render, require, text

ARCHIVE = ROOT / "Docs/Atlas"
LAYOUT = ("style", "event", "secrets", "objects", "seed", "floor", "grid", "state",
          "cells", "rooms", "chests", "traps", "vigil")
FULL = (1920, 1080)
ICON = (1152, 1152)


def webp(source, output, size):
    """Encode at source resolution. Preserve every alpha value on the icons."""
    icon = size == ICON
    with Image.open(source) as art:
        require(art.size == size and art.mode in ("RGBA", "RGB"), "Unexpected source " + str(source))
        if not icon and art.mode == "RGBA":
            require(art.getchannel("A").getextrema() == (255, 255), "Transparent frame " + str(source))
        require(not icon or art.mode == "RGBA", "Missing alpha in " + str(source))
        # A fresh pair of logs can refer to *older* PNGs. Always encode the
        # named arrivals so a manifest never gets paired with a different visit.
        if not icon or not output.is_file() or output.stat().st_mtime_ns < source.stat().st_mtime_ns:
            part = output.with_suffix(".tmp")
            art.save(part, format="WEBP", method=4, quality=90 if icon else 94, alpha_quality=100)
            os.replace(part, output)
        with Image.open(output) as check:
            check.load()
            require(check.size == size and check.format == "WEBP", "Failed to encode " + str(source))
            if icon:
                require(check.mode == "RGBA" and check.getchannel("A").tobytes() == art.getchannel("A").tobytes(),
                        "Alpha changed " + str(output))


def check_archive(rows, folder):
    codes = regions()
    require(len(rows) == len(codes) == 72 and [r["code"] for r in rows] == codes, "Incomplete atlas")
    require(len({r["cells"] for r in rows}) == len(rows), "Repeated floor layout")
    signatures = set()
    for i, row in enumerate(rows, 1):
        require(row["floor"] == 5 * i - 2 and all(k in row for k in LAYOUT), "Wrong floor " + row["code"])
        name = row["code"] + ".webp"
        path = folder / name
        stamp = "%08x" % zlib.crc32(path.read_bytes())
        require(stamp == row["crc"] and stamp not in signatures, "Missing or duplicate image " + name)
        signatures.add(stamp)
        with Image.open(path) as image:
            image.load()
            require(image.size == FULL and image.format == "WEBP", "Not full HD " + name)


def refresh(folder, logs):
    require(len(logs) == 2, "Use both halves of the atlas")
    folder.mkdir(parents=True, exist_ok=True)
    manifest = folder / "arrivals.json"
    records = collect(logs, manifest, live=False)
    rows = []
    for record in records:
        code = record["code"]
        out = folder / (code + ".webp")
        source = folder / unquote(record["src"])
        webp(source, out, FULL)
        row = {k: record[k] for k in ("code",) + LAYOUT}
        row["crc"] = "%08x" % zlib.crc32(out.read_bytes())
        rows.append(row)
        if len(rows) % 12 == 0:
            print("Archived", len(rows), "of 72 regions", flush=True)
    check_archive(rows, folder)
    draft = manifest.with_suffix(".tmp")
    draft.write_bytes((json.dumps(rows, ensure_ascii=False, indent=1) + "\n").encode("utf8"))
    os.replace(draft, manifest)


def build(target, archive=ARCHIVE):
    target, archive = target.resolve(), archive.resolve()
    out = target / "Atlas"
    require(out.resolve() != archive, "Keep release output separate from the source archive")
    rows = json.loads(text(archive / "arrivals.json"))
    check_archive(rows, archive)
    data = references(regions())
    out.mkdir(parents=True, exist_ok=True)
    icons = set()

    def picture(key):
        require(re.fullmatch(r"T_Icon_Part_[A-Za-z0-9_]+", key), "Invalid asset name")
        if key not in icons:
            webp(ROOT / "Art/Export" / (key + ".png"), out / (key + ".webp"), ICON)
            icons.add(key)
        return "Atlas/" + key + ".webp"

    for row in rows:
        code = row["code"]
        name = code + ".webp"
        copyfile(archive / name, out / name)
        dest = data[code]
        dest.update({k: row[k] for k in LAYOUT})
        require(not row["state"] or row["state"] in {note[0] for note in dest["outlook"].values()},
                "Stale condition at " + code)
        dest["src"] = "Atlas/" + name
        dest["emblem"] = picture(dest["icon"])
        for keeper in dest["first"] + dest["returning"]:
            keeper["src"] = picture(keeper["icon"])
    require(len(icons) == 72 + 96, "Expected 72 local materials and 96 trophies")
    score = "Gloamdelve-Atlas.wav"
    copyfile(ROOT / "Docs/Audio" / score, out / score)
    guide = "FIELD_GUIDE.html" if (target / "FIELD_GUIDE.html").is_file() else ""
    manual = "HOW TO PLAY.html" if (target / "HOW TO PLAY.html").is_file() else ""
    bestiary = "BESTIARY.html" if (target / "BESTIARY.html").is_file() else ""
    page = target / "ATLAS.html"
    render(list(data.values()), page, guide, "Atlas/" + score, manual=manual, bestiary=bestiary)
    html = text(page)
    require(not re.search(r"\.\./|Gloam\.Regions\.Go|/Saved/|@[a-z]+@", html), "Project reference in release")
    links = {unquote(src or link) for src, link in re.findall(r'"(?:src|emblem)":"([^"]+)"|(?:href|src)="([^"]+)"', html)}
    require(len(links) == 72 + len(icons) + 1 + bool(guide) + bool(manual) + bool(bestiary), "Unexpected release link count")
    for link in links:
        path = target / link
        require(path.resolve().is_relative_to(target) and path.is_file(), "Missing file " + str(path))
    total = page.stat().st_size + sum(p.stat().st_size for p in out.iterdir() if p.is_file())
    print("Verified 72 full HD frames, 168 unique 1152 px icons and original score.", round(total / 1e6, 1), "MB")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--archive", type=Path, default=ARCHIVE)
    parser.add_argument("--refresh", type=Path, nargs=2, metavar=("FIRST", "SECOND"))
    args = parser.parse_args()
    if args.refresh:
        refresh(args.archive, args.refresh)
    build(args.folder, args.archive)
