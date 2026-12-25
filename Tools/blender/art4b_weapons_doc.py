"""Writes the section of the weapons in Docs/ART_V4B.md and the rows for GloamBody.cpp, both out of manifest_weapons.json. Plain Python, no Blender:
python Tools/blender/art4b_weapons_doc.py"""
import ast
import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, "Art", "Export5", "Weapons")
DOC = os.path.join(ROOT, "Docs", "ART_V4B.md")
GRADES = ("Plain", "Fine", "Wondrous")

LIST = os.path.join(OUT, "manifest_weapons.json")
data = json.load(open(LIST, encoding="utf-8")) if os.path.exists(LIST) else {}
for f in sorted(os.listdir(OUT)):                             # what single runs noted down for each class
    if f.startswith("manifest_weapons_") and f.endswith(".part"):
        data.update(json.load(open(os.path.join(OUT, f), encoding="utf-8")))
with open(LIST, "w", encoding="utf-8") as handle:
    json.dump(dict(sorted(data.items())), handle, indent=1)
tree = ast.parse(open(os.path.join(HERE, "art4b_weapons.py"), encoding="utf-8").read())
KINDS = next(ast.literal_eval(n.value) for n in tree.body if isinstance(n, ast.Assign) and getattr(n.targets[0], "id", "") == "KINDS")
OFF = {"PocketOrrery": "Wizard", "PortholeShield": "Bellwarden", "BoltCase": "Harrier", "Censer": "Wickblade", "BoilerPack": "Clockwright"}

at = lambda p: "(%s)" % ", ".join("%g" % (x + 0.0) for x in p)
size = lambda f: " x ".join("%.0f" % x for x in f["size"])
lines = ['''## Weapons (art4b_weapons)

Forty kinds of weapon (eight a class) and twenty off-hands (four a class), each in three grades of richness, each grade in two versions: 360 files in `Art/Export5/Weapons/`, facts in `manifest_weapons.json`. This section is written by `Tools/blender/art4b_weapons_doc.py`.

**Names.** `SM_Held<Kind>_<Grade>` is the light version (at most 7,800 triangles, one-off shading normals taken from the rich one and kept in the mesh, no picture needed), `SM_Held<Kind>_<Grade>_HD` the rich one for Nanite. `<Grade>` is `Plain`, `Fine` or `Wondrous`. Brothers made by number: `SM_Held<Kind>_<Grade>_s07`.

**Pivot.** Weapons: the origin is the grip, middle of the right hand's fist (bows: the left), so `Shift` is (0,0,0). X to the knuckles (forward for guns and bows), Z to the thumb (up the shaft). Off-hands: the origin is the middle they were drawn round, X away from the body, Z up; their `Shift` is in the manifest and in the rows. Both hang on no socket of the mesh: the places below are cm from the pivot in Unreal's axes, in the manifest under `sockets`: `tip` (where shots and trails begin), `light` (where a small lamp or a flame belongs), `second` (left hand on a maul), `nock` (string of a bow).

**Slots.** Ordinary ones (Brass, Steel, Wood ...) and two that change with the rarity: `Trim_*` (ornament) and `Heart_*` (what glows). Files carry `_Plain`, `_Gilded`, `_Storied` for the three grades. At run time put `MI_Trim_<Rarity>` and `MI_Heart_<Rarity>` of the item on every slot whose name begins with `Trim_` or `Heart_`, so one mesh serves several rarities. Suggested: Plain and Etched wear `_Plain`; Gilded and Moonlit `_Fine`; Storied, Matched and Abyssal `_Wondrous`. `_Plain` often has no Trim slot; its glow is `Amber` or `Glass`. The light versions use at most six slots where that was possible, so read the slots of each file from the manifest and go by name, never by number.

**Vertex colours** `Col` as in the other kits: R shade, G 1 - wear, B 1 - cover, A part.

**Rows for `HeldRows`** in `Hero/GloamBody.cpp`: `Art/Export5/Weapons/HeldRows_weapons.txt`, one a kind. `FindHeld` compares whole names, so cut `_HD`, `_sNN` and the grade off before it looks, or add the rows three times.

**More of them by number.** `python Tools\\blender_gate.py --limit 900 -- --python Tools\\blender\\art4b_weapons.py -- --only RibBow --seeds 2-9`. A number changes the inner choices of each drawing (shaft, grip, pommel, number of blades or teeth, ornament motif, cut of stones), the proportions (length, thickness and bend of head, limbs or barrel, twist), the stuffs (bone, basalt, nacre, starstone, brass ... in place of wood, steel and leather) and hangs a trinket on it (floats, ribbon, cog, feathers, bell). The place of the hand never changes and the sockets move along; the same number gives the same piece in all three grades. Nothing else has to be drawn for hundreds of variants. `--motif wave|ray|fin|flame|feather|kelp|scroll` forces an ornament. About 4 to 12 s a piece with both versions.

The wondrous pieces have parts that float free (rings, splinters, beads of light); they belong to the mesh and do not move by themselves. A material that turns or lifts them would need its own mark; there is none in the vertex colours.

**Importing.** The scripts in `Tools` that brought in the first fifteen weapons look for other folder and suffixes (`_HD`/`_LT`): here the light version has no suffix. Nanite on for `_HD`, off for the light ones; no collision; keep the normals of the file (import normals, do not compute them), since the light versions carry those of the rich ones.

Pictures: `Docs/ArtSheets/art4b_weapons_*.jpg` (one or two a class, `offhands`, `gameview` at one scale from the camera's angle, `brothers` with numbers 2 to 7, `close`).
''']
rows, order, last = [], list(KINDS), None
group = None
for kind in order:
    f = {g: data.get("SM_Held%s_%s_HD" % (kind, g)) for g in GRADES}
    lt = {g: data.get("SM_Held%s_%s" % (kind, g)) for g in GRADES}
    if not all(f.values()):
        print("missing", kind)
        continue
    cls = f["Fine"]["class"]
    if cls == "Off":
        cls = "Off-hands, " + (OFF.get(kind) or group.split(", ")[1])
    if cls != group:
        group = cls
        lines.append("\n### %s\n\n| Kind | What it is | Where, hands | Size Plain / Fine / Wondrous, cm | Triangles rich P / F / W | Light at most | Slots of Fine | Places |\n|---|---|---|---|---|---|---|---|" % cls)
    q = f["Fine"]
    lines.append("| `%s` | %s | %s%s | %s / %s / %s | %s | %s | %s | %s |" % (
        kind, KINDS[kind][5], q["where"], "" if q["hands"] == "Count" else ", " + q["hands"], *[size(f[g]) for g in GRADES],
        " / ".join("{:,}".format(f[g]["tris"]) for g in GRADES), "{:,}".format(max(lt[g]["tris"] for g in GRADES)) if all(lt.values()) else "-", ", ".join(q["slots"]),
        "; ".join("%s %s" % (n, at(p)) for n, p in q["sockets"].items()) + ("" if q["shift"] == [0, 0, 0] else "; shift " + at(q["shift"]))))
    vec = lambda p: "FVector(%s)" % ", ".join("%g" % (x + 0.0) for x in p)
    rows.append('{ TEXT("SM_Held%s"), EWhere::%s, EGloamHands::%s, %s, %s },' % (kind, q["where"], q["hands"], vec(q["shift"]), vec(q["sockets"]["tip"])))
with open(os.path.join(OUT, "HeldRows_weapons.txt"), "w", encoding="utf-8") as handle:
    handle.write("\n".join(rows) + "\n")
with open(DOC, encoding="utf-8") as handle:                   # others write here too: read, change only our part, write at once
    text = handle.read()
a, b = "<!-- weapons:begin -->", "<!-- weapons:end -->"
head, rest = text.split(a, 1)
text = head + a + "\n" + "\n".join(lines) + "\n" + b + rest.split(b, 1)[1]
with open(DOC, "w", encoding="utf-8", newline="\n") as handle:
    handle.write(text)
print(len(rows), "kinds,", len(data), "files listed")
