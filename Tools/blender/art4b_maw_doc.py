"""Writes the table of sizes of part maw-foes into Docs/ART_V4B.md from its manifest, between two marks. Plain Python: python Tools\\blender\\art4b_maw_doc.py"""
import json
import os

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
A, B = "<!-- maw-foes sizes begin -->", "<!-- maw-foes sizes end -->"
with open(os.path.join(ROOT, "Art", "Export5", "MawFoes", "manifest_maw_foes.json"), encoding="utf-8") as f:
    rows = json.load(f)
out = [A, "### Sizes and slots of maw-foes", "Low and high are the corners of the box seen from the pivot (X forward, Y right, Z up). Slots stand in the order of the mesh; the light one may lack a slot that lost its last triangle.", "",
       "| Mesh | Low | High | Triangles rich / light | Slots |", "|---|---|---|---|---|"]
for name in sorted(n for n in rows if n.startswith("SM_") and not n.endswith("_HD")):
    r, h = rows[name], rows[name + "_HD"]
    out.append(f"| `{name}` | {', '.join(f'{x:g}' for x in h['low'])} | {', '.join(f'{x:g}' for x in h['high'])} | {h['tris']:,} / {r['tris']:,} | {', '.join(h['slots'])} |")
out.append(B)
path = os.path.join(ROOT, "Docs", "ART_V4B.md")
with open(path, encoding="utf-8") as f:
    text = f.read()
if A in text:
    text = text[:text.index(A)] + "\n".join(out) + text[text.index(B) + len(B):]
else:
    # right after our own section: before the next section, or at the end
    at = text.index("## maw-foes")
    ends = [i for i in (text.find("\n## ", at + 5), text.find("\n<!-- ", at + 5)) if i > 0]
    cut = min(ends) if ends else len(text)
    text = text[:cut].rstrip("\n") + "\n\n" + "\n".join(out) + "\n" + text[cut:]
with open(path, "w", encoding="utf-8", newline="\n") as f:
    f.write(text)
print(len(out) - 7, "meshes")
