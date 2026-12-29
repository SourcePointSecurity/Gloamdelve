"""Audit the registry saved by ue_vigil_textures and each matching UI master.

python Tools/vigil_texture_review.py Saved/VigilTexturesFinal.json --detail --decode
Without --decode only the headers of UI source images are read. --detail
requires the slower UObject readback to have been run in Unreal first.
"""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]


def source_check(row):
    path, dims, decode = row
    problems = []
    try:
        with Image.open(path) as image:
            if image.size != dims:
                problems.append("dimensions differ from export " + str(image.size))
            if path.stem == "T_Observatory":
                # This is the full-bleed opaque title painting, not an alpha cutout.
                image.load()
                if image.size != (2048, 1152) or image.mode not in ("RGBA", "RGB"):
                    problems.append("bad title background")
                elif image.mode == "RGBA" and image.getchannel("A").getextrema() != (255, 255):
                    problems.append("transparent title background")
            elif image.mode != "RGBA":
                problems.append("expected RGBA, got " + image.mode)
            elif decode:
                alpha = image.getchannel("A")
                lo, hi = alpha.getextrema()
                if lo == hi or hi < 100:
                    problems.append("flat or missing opacity")
                counts = alpha.histogram()
                if sum(counts[1:255]) < 100:
                    problems.append("hard cutout without enough antialiased edges")
                if path.name.startswith(("T_Figure_", "T_Action_")):
                    x0, y0, x1, y1 = alpha.point(lambda x: 255 if x > 32 else 0).getbbox()
                    if min(x0, y0, image.width - x1, image.height - y1) < 2:
                        problems.append("figure touches edge")
    except (OSError, TypeError, ValueError, SyntaxError) as e:
        problems.append(str(e))
    return [(path.stem, message) for message in problems]


def audit(data, detail=False, decode=False, jobs=2):
    # UE's Python enum names contain extra underscores in some versions.
    def normalized(value):
        return str(value).replace("_", "").lower()

    problems, sources = [], []
    counts, dimensions = Counter(), Counter()
    keys = set()
    for key, row in data.items():
        def expect(prop, *options):
            if normalized(row.get(prop)) not in map(normalized, options):
                problems.append((key, prop + "=" + str(row.get(prop))))

        if not key.startswith("/Game/"):
            problems.append((key, "unexpected package root"))
            continue
        asset = ROOT / "Content" / (key[6:] + ".uasset")
        if not asset.is_file():
            problems.append((key, "missing uasset"))
        group = key.split("/")[2]
        counts[group] += 1
        dimensions[group, row["Dimensions"]] += 1
        dims = row["width"], row["height"]
        ui = group == "Icons"
        if min(dims) < (1080 if ui else 2048):
            problems.append((key, "resolution " + row["Dimensions"]))
        if 0 < int(row["MaxTextureSize"]) < max(dims):
            problems.append((key, "MaxTextureSize=" + row["MaxTextureSize"]))
        expect("NeverStream", ui)
        if detail:
            expect("LODBias", 0)
            if ui or key.endswith("_C"):
                expect("SRGB", True)
            elif key.endswith(("_N", "_P", "_R")):
                expect("SRGB", False)
        if ui:
            expect("LODGroup", "TEXTUREGROUP_UI")
            expect("CompressionSettings", "TC_BC7")
            expect("Filter", "TF_Trilinear")
            expect("MipGenSettings", "TMGS_SimpleAverage")
            keys.add(asset.stem)
            sources.append((ROOT / "Art" / "Export" / (asset.stem + ".png"), dims, decode))
        else:
            role = {"Textures": "World", "Bodies": "Character"}.get(group, "Unknown")
            normal = key.endswith("_N") and not key.startswith("/Game/Textures/Hd/")
            expect("LODGroup", "TEXTUREGROUP_" + role + ("NormalMap" if normal else ""))
            expect("CompressionSettings", "TC_Normalmap" if normal else "TC_BC7")
            expect("Filter", "TF_Default", "TF_Trilinear")
            expect("MipGenSettings", "TMGS_SimpleAverage", "TMGS_FromTextureGroup")
    for png in (ROOT / "Art" / "Export").glob("T_*.png"):
        if png.stem not in keys:
            problems.append((png.stem, "source missing in registry"))
    for folder in ("Textures", "Bodies", "Icons"):
        if not counts[folder]:
            problems.append((folder, "empty category"))
        for path in (ROOT / "Content" / folder).rglob("T_*.uasset"):
            package = "/Game/" + path.relative_to(ROOT / "Content").with_suffix("").as_posix()
            if package not in data:
                problems.append((package, "package missing in registry"))
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        for details in pool.map(source_check, sources):
            problems.extend(details)
    for group, number in sorted(counts.items()):
        print(group, number, sorted((dim, n) for (g, dim), n in dimensions.items() if g == group))
    return problems


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("registry", type=Path)
    parser.add_argument("--decode", action="store_true")
    parser.add_argument("--detail", action="store_true")
    parser.add_argument("--jobs",type=int,choices=range(1,9),default=2)
    args = parser.parse_args()
    data = json.loads(args.registry.read_text(encoding="utf-8-sig"))
    problems = audit(data, args.detail, args.decode, args.jobs)
    target = args.registry.with_suffix(".issues.tsv")
    target.write_text("".join(f"{name}\t{explanation}\n" for name, explanation in problems), encoding="utf8")
    print(len(data), "textures,", len(problems), "issues", Counter(msg for _, msg in problems).most_common(15))
    if problems:
        for item in problems[:5]:
            print(*item)
        raise SystemExit(1)


if __name__ == "__main__":
    main()
