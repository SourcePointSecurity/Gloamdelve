"""Writes the section of the armour in Docs/ART_V4B.md (between its two marks) from the manifest and the fit table. Plain python."""
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..", "..")
DOC = os.path.join(ROOT, "Docs", "ART_V4B.md")
with open(os.path.join(ROOT, "Art", "Export5", "Armour", "manifest_armour.json"), encoding="utf-8") as f:
    M = json.load(f)
M = M.get("meshes", M)
with open(os.path.join(HERE, "art4b_armour_wear.py"), encoding="utf-8") as f:
    text = f.read()
space = {}
exec(text[text.index("FIT = {"):text.index("OWN = {}")] + text[text.index("LIVERY = {"):], space)
GRADES = ("Plain", "Fine", "Wondrous")
CLASSES = ("Wizard", "Bellwarden", "Harrier", "Wickblade", "Clockwright")
KINDS = [("Head", "Heads"), ("Shoulder", "Shoulders (left; the right one is the mirror)"), ("Chest", "Chests"), ("Glove", "Bracers (left)"), ("Hand", "Hand plates (left)"), ("Boot", "Shins (left)"), ("Foot", "Insteps and soles (left)"),
         ("Belt", "Belts"), ("Back", "Backs"), ("Lantern", "Lanterns")]


def seat(f):
    a = f["anchor"]
    return "`%s` (%.2f, %.2f, %.2f)" % (f["bone"], a[0], -a[1] + 0.0, a[2])


out = ["<!-- armour:begin -->", "## Armour to see (art4b_armour)", "", """Files `Art/Export5/Armour/`, facts in `manifest_armour.json`, pictures in `Docs/ArtSheets/art4b_armour.jpg`. **This list is written by `Tools/blender/art4b_armour_docs.py` from the manifest.**

* **Names:** `SM_Gear<Piece>_<Grade>` is the light version, the same with `_HD` the rich one (Nanite). Grades: `Plain` (rarities Plain and Etched), `Fine` (Gilded, Moonlit), `Wondrous` (Storied, Matched, Abyssal); each grade has more on it than the one before, not only another colour.
* **Slots:** ordinary skins `MI_<Slot>`, and in each mesh `Trim_<Grade>` and `Heart_<Grade>` (exported as Plain, Gilded, Storied). The game puts `MI_Trim_<Rarity>` and `MI_Heart_<Rarity>` on them, and dyes `Cloth` and `Linen` in the colour of the class. Vertex paint `Col` as on all pieces: shade, wear, cover, part.
* **Space:** as the bodies at rest: +Y ahead, +X the hero's left (Unreal). The origin is the anchor on the body (table below), except lanterns: theirs is the point they hang from. Shoulders, bracers, hands, shins and feet are made for the LEFT side; the right one is the same mesh with X scale -1. Bracers and shins are modelled along their bone: Z along it, X ahead.
* **How it hangs:** `Hero/GloamVisibleGear` puts every piece at the place its anchor has now: bone turn since rest x offset, then the scale of the class. Not at sockets, because the bone axes of the five bodies differ. Shoulders turn 45% with the arm, 55% with the collar bone; cloaks, packs and lanterns swing on a weak spring.
* **Use:** `UGloamVisibleGear::Wear(Body, Hero)`; nobody else places these meshes. `Gloam.Look.VisibleGear 0` shows the bare figure. The Wizard gets no `Boot` pieces (shins), only `Foot`: his robe reaches the ground."""]
n = 0
for kind, title in KINDS:
    names = []
    for key, f in M.items():
        if f.get("kind") == kind and key.endswith("_Plain"):
            names.append(key[7:-6])
    if not names:
        continue
    first = M["SM_Gear%s_Plain" % names[0]]
    out += ["", "### %s: %s" % (title, "origin = hanging point, turn of `pelvis` left out, place from the table of the classes" if kind == "Lantern" else "bone and anchor " + seat(first)), "",
            "| Piece | Weight | What it is | Size cm (Plain / Wondrous) | Triangles rich (P/F/W) | light | Skins besides Trim and Heart |", "|---|---|---|---|---|---|---|"]
    for name in names:
        fs = [M.get("SM_Gear%s_%s" % (name, g)) for g in GRADES]
        hs = [M.get("SM_Gear%s_%s_HD" % (name, g)) for g in GRADES]
        n += sum(x is not None for x in fs + hs)
        slots = sorted({s for f in hs if f for s in f["slots"] if not s.startswith(("Trim_", "Heart_"))})
        size = lambda f: " x ".join("%.0f" % v for v in f["size"]) if f else "-"
        out.append("| %s | %s | %s | %s / %s | %s | %s | %s |" % (name, fs[0]["weight"], fs[0]["says"], size(hs[0]), size(hs[2]), " / ".join("%dk" % round(f["tris"] / 1000) if f else "-" for f in hs),
                                                              " / ".join("%.1fk" % (f["tris"] / 1000) if f else "-" for f in fs), ", ".join(slots)))
out += ["", "### Fit of each class: scale, then shift in cm (Unreal axes, left side)", "", "Comes from `Tools/blender/art4b_armour_wear.py`; after a change there run `art4b_armour_table.py`, which writes it into the .cpp.", "",
        "| Place | " + " | ".join(CLASSES) + " |", "|---|" + "---|" * 5]
for kind, _ in KINDS:
    row = []
    for c in CLASSES:
        s, o = space["FIT"][c][kind]
        row.append("%.2f %.2f %.2f; %.1f %.1f %.1f" % (*s, o[0], -o[1] + 0.0, o[2]))
    out.append("| %s | %s |" % (kind, " | ".join(row)))
out += ["", "%d meshes in the manifest." % n, "<!-- armour:end -->"]
with open(DOC, encoding="utf-8") as f:
    doc = f.read()
a, b = doc.index("<!-- armour:begin -->"), doc.index("<!-- armour:end -->") + len("<!-- armour:end -->")
with open(DOC, "w", encoding="utf-8", newline="\n") as f:
    f.write(doc[:a] + "\n".join(out) + doc[b:])
print("written", n, "meshes")
