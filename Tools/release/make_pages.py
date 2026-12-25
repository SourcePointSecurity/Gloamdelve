"""Writes the two pages that lie beside the game: HOW TO PLAY.html, made from HOW TO PLAY.md, and LICENSES.txt, gathered from the engine's folder.

  python Tools/release/make_pages.py <release folder> [engine folder]

HOW TO PLAY.md is the only text to change. Understands what that page uses: headings, paragraphs, lists, tables, bold, code.
"""
import html, re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENGINE = Path("C:/Program Files/Epic Games/UE_5.9")

STYLE = """
:root { color-scheme: dark; }
* { box-sizing: border-box; }
body { margin: 0; background: #0b0f11; color: #d9d2c3; font: 17px/1.6 "Segoe UI", Roboto, Arial, sans-serif; }
main { max-width: 860px; margin: 0 auto; padding: 48px 24px 96px; }
h1 { color: #ffc981; font-size: 44px; letter-spacing: .12em; text-transform: uppercase; margin: 0 0 8px; }
h2 { color: #ffc981; font-size: 25px; margin: 52px 0 12px; padding-bottom: 8px; border-bottom: 1px solid #5b4a2c; }
p { margin: 0 0 14px; } li { margin: 0 0 9px; } ul, ol { padding-left: 24px; }
b { color: #f2e6cd; }
code { background: #1a2124; border-radius: 4px; padding: 1px 6px; font: 15px Consolas, monospace; overflow-wrap: anywhere; }
nav { margin: 20px 0 0; display: flex; flex-wrap: wrap; gap: 6px 18px; } a { color: #c4a669; }
.wide { overflow-x: auto; }
table { border-collapse: collapse; width: 100%; margin: 6px 0 18px; }
th { text-align: left; color: #c4a669; font-weight: 600; } th, td { padding: 8px 14px 8px 0; border-bottom: 1px solid #232b2e; vertical-align: top; }
""".strip()

# What is in the game, and the text of its license in Engine/Source/ThirdParty/Licenses. A name that is not there any more stops the packaging.
LICENSES = [
    ("Roboto and Droid Sans Fallback, the letters of the menus (Apache License 2.0; font data copyright Google)", "ROBOTO_License.txt"),
    ("FreeType", "Freetype2.14.1_License.TXT"),
    ("HarfBuzz", "Harfbuzz_v12.2.0.license"),
    ("ICU", "ICU_v78.1.license"),
    ("zlib", "madler_zlib_v1.3.1.license"),
    ("libpng", "libPNG_v1.6.44_License.txt"),
    ("Ogg", "libOgg_v1.3.5.LICENSE.txt"),
    ("Vorbis", "libvorbis_v1.3.7.LICENSE.txt"),
    ("Opus", "Opus_v1.5.LICENSE"),
    ("oneTBB", "oneTBB_LICENSE.txt"),
    ("MsQuic", "MsQuic_License.txt"),
    ("ONNX Runtime", "Onnxruntime_v1.24.1.license"),
    ("DirectML", "DirectML_v1.15.4.license"),
    ("DirectX 12 Agility SDK", "AgilitySDK_v1.619.3.license"),
    ("mimalloc", "microsoft-mimalloc_v2.1.1.license"),
    ("xxHash", "xxHash_License.txt"),
    ("LZ4", "LZ4_License.txt"),
]

NOTICE = """GLOAMDELVE 1.0

Gloamdelve uses Unreal\u00ae Engine. Unreal\u00ae is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.
Unreal\u00ae Engine, Copyright 1998 - 2026, Epic Games, Inc. All rights reserved.

People move with motion capture from the sample characters that come with Unreal Engine, by Epic Games, Inc.

Portions of this software are copyright \u00a9 The FreeType Project (www.freetype.org). All rights reserved.
This software is based in part on the work of the Independent JPEG Group.

Unreal Engine contains software by others, each under a license of its own. The texts below are those of the parts that come with this game.
"""


def words(text):
    parts = re.split(r"(`[^`]+`)", text)
    out = []
    for p in parts:
        if p.startswith("`") and p.endswith("`") and len(p) > 1: out.append("<code>" + html.escape(p[1:-1].strip()) + "</code>")
        else: out.append(re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", html.escape(p, quote=False)))
    return "".join(out)


def page(text):
    out, heads, kind, rows = [], [], None, []

    def close():
        nonlocal kind, rows
        if kind == "table":
            cells = [[c.strip() for c in r.strip().strip("|").split("|")] for r in rows]
            body = [r for r in cells[1:] if not all(re.fullmatch(r":?-+:?", c) for c in r)]
            out.append('<div class="wide"><table><tr>' + "".join(f"<th>{words(c)}</th>" for c in cells[0]) + "</tr>")
            out.extend("<tr>" + "".join(f"<td>{words(c)}</td>" for c in r) + "</tr>" for r in body)
            out.append("</table></div>")
        elif kind in ("ul", "ol"): out.append(f"<{kind}>" + "".join(f"<li>{words(r)}</li>" for r in rows) + f"</{kind}>")
        elif kind == "p": out.append(f"<p>{words(' '.join(rows))}</p>")
        kind, rows = None, []

    for line in text.splitlines():
        if not line.strip(): close(); continue
        if m := re.match(r"(#+) (.+)", line):
            close()
            if len(m[1]) == 1: out.append(f"<h1>{words(m[2])}</h1>"); continue
            heads.append(m[2]); out.append(f'<h2 id="p{len(heads)}">{words(m[2])}</h2>'); continue
        new, rest = ("table", line) if line.startswith("|") else ("ul", line[2:]) if line.startswith("- ") else ("ol", line.split(". ", 1)[1]) if re.match(r"\d+\. ", line) else ("p", line)
        if new != kind: close(); kind = new
        rows.append(rest)
    close()
    links = "<nav>" + "".join(f'<a href="#p{i + 1}">{words(h)}</a>' for i, h in enumerate(heads)) + "</nav>"
    at = next(i for i, l in enumerate(out) if l.startswith("<h2"))
    out.insert(at, links)
    return ('<!DOCTYPE html>\n<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">\n'
            f"<title>How to play Gloamdelve</title>\n<style>\n{STYLE}\n</style></head><body><main>\n" + "\n".join(out) + "\n</main></body></html>\n")


def licenses(engine):
    folder = engine / "Engine/Source/ThirdParty/Licenses"
    lost = [f for _, f in LICENSES if not (folder / f).exists()]
    if lost: sys.exit("no such license any more in " + str(folder) + ": " + ", ".join(lost))
    out = [NOTICE]
    for name, file in LICENSES:
        text = (folder / file).read_bytes()
        try: text = text.decode("utf-8-sig")
        except UnicodeDecodeError: text = text.decode("cp1252", "replace")
        out.append("\n" + "=" * 100 + "\n" + name + "\n" + "=" * 100 + "\n\n" + text.replace("\r\n", "\n").strip() + "\n")
    return "".join(out)


def main():
    if len(sys.argv) < 2: sys.exit(__doc__)
    to = Path(sys.argv[1]); engine = Path(sys.argv[2]) if len(sys.argv) > 2 else ENGINE
    (to / "HOW TO PLAY.html").write_text(page((ROOT / "HOW TO PLAY.md").read_text(encoding="utf-8-sig")), encoding="utf-8")
    (to / "LICENSES.txt").write_text(licenses(engine), encoding="utf-8-sig", newline="\r\n")
    print("HOW TO PLAY.html and LICENSES.txt written")


if __name__ == "__main__": main()
