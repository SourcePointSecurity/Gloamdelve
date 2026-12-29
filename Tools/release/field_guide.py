"""Make a portable field guide using the exported game tables and full-size WebP art.
Used by the 2.0 Windows release. Never needs an internet connection at runtime.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import re

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]


def build(target, jobs=4):
    text = (ROOT / "Docs" / "FIELD_GUIDE.html").read_text(encoding="utf-8-sig")
    tables = json.loads(text.split('<script id="tables" type="application/json">')[1].split("</script>")[0])
    keys = ["T_" + view + "_" + r["id"] for r in tables["heroes"] for view in ("Figure", "Action")]
    keys.extend("T_Spell_" + r["id"] for r in tables["skills"])
    keys.extend("T_Lens_" + k for k in sorted({s["element"] for s in tables["skills"]}))
    keys.extend("T_Item_" + r["id"] for r in tables["gear"])
    keys.extend("T_Icon_Path_" + r["icon" + k] for r in tables["skills"] for k in ("1", "2"))
    keys.extend("T_Keystone_" + r["keystone"] for r in tables["masteries"] if r["keystone"] != "None")
    keys.extend(r["icon"] for r in tables["pairs"])
    assert len(set(keys)) == len(keys) == 7010
    path = target / "FieldGuide"
    path.mkdir(parents=True, exist_ok=True)

    def picture(key):
        if not re.fullmatch(r"T_[A-Za-z0-9_]+", key):
            raise ValueError("unexpected icon ID " + key)
        source = ROOT / "Art" / "Export" / (key + ".png")
        output = path / (key + ".webp")
        with Image.open(source) as image:
            if min(image.size) < 1080:
                raise ValueError("smaller than Full HD " + key)
            if not output.is_file() or output.stat().st_mtime_ns < source.stat().st_mtime_ns:
                temporary = path / (key + ".tmp")
                image.save(temporary, format="WEBP", method=4, quality=90, alpha_quality=100)
                os.replace(temporary, output)
            with Image.open(output) as test:
                test.load()
                if test.size != image.size or test.mode != "RGBA" or test.getchannel("A").tobytes() != image.getchannel("A").tobytes():
                    raise ValueError("alpha or framing changed " + key)
        return output.stat().st_size

    with ThreadPoolExecutor(max_workers=jobs) as pool:
        total = 0
        for n, size in enumerate(pool.map(picture, keys), 1):
            total += size
            if n % 100 == 0:
                print("Art", n, "/", len(keys), flush=True)
    install_page(target, text)
    print("Verified", len(keys), "full-resolution images and alpha masks", round(total / 1e6, 1), "MB")


def install_page(target, text):
    text=text.replace("const companionLinks=false","const companionLinks=true")
    text = text.replace("../Art/Export/T_", "FieldGuide/T_").replace(".png", ".webp")
    assert "../Art" not in text and "FieldGuide/T_" in text
    text = text.replace('</main>', '</main><footer class="page" style="padding-block:2em">'
                        '<a href="ATLAS.html" style="color:var(--teal)">World atlas</a> &nbsp; '
                        '<a href="BESTIARY.html" style="color:var(--teal)">Bestiary</a> &nbsp; '
                        '<a href="HOW TO PLAY.html" style="color:var(--teal)">How to play</a></footer>', 1)
    (target / "FIELD_GUIDE.html").write_bytes(text.encode("utf8"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    build(args.folder, args.jobs)
