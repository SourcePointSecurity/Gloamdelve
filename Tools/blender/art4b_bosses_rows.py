"""Writes the section "Bosses" of Docs/ART_V4B.md from what was really exported. Plain Python, no Blender.
python Tools\\blender\\art4b_bosses_rows.py            (only the text between BOSSES BEGIN and BOSSES END is touched)
"""
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, "Art", "Export5", "Bosses")
DOC = os.path.join(ROOT, "Docs", "ART_V4B.md")
F = json.load(open(os.path.join(OUT, "manifest_bosses.json"), encoding="utf-8"))
F = F.get("meshes", F) if isinstance(F, dict) else {r["name"]: r for r in F}

MOVES = {
    "Mayor": {
        "Body": "hollow coat of tin plates, open in front between the doors", "Works": "slides 0 to +36 along X and +5 up, and tips pitch 0 to 24 when the doors are open; a fire burns behind the wheels", "SpinWheel": "turns about its own Z",
        "DoorL": "his waistcoat; yaw 0 to +118 opens", "DoorR": "yaw 0 to -118 opens", "Chain": "chain of office with tram bells, lies on the shoulders", "HangBell": "the great bell, swings, pivot at its top; roll 74 throws it aside so that the works can be seen",
        "TailL": "coat tail of plates, spring", "TailR": "", "Head": "", "Jaw": "pitch 0 to -20 opens", "Hat": "the clock tower; four small dials with fixed hands; in it a carillon that one sees when the lid is up",
        "HatLid": "the roof with the great dial; hinge at the back, pitch 0 to 62 opens; the crier on his spring hangs in it", "HandHour": "child of the LID: turns about its own Z (yaw) over the great dial", "HandMinute": "the same, 1.7 higher",
        "ArmL": "", "ArmR": "", "ElbowL": "", "ElbowR": "", "WristL": "white glove, drawn for the left hand", "Baton": "staff of office, lies along X, pivot in the grip", "WristR": "socket of the key instead of a hand", "Key": "winding key, 119 wide, turns about Z",
        "LegL": "", "LegR": "", "KneeL": "spat and shoe, sole at -58", "KneeR": ""},
    "Dream": {
        "Body": "breast and shoulders, a shawl over a body wound in cloth", "HangSkirt": "bell of folds, spring", "Head": "hood: one endless strip of cloth wound round the face, with a ring of brass the face turns in",
        "Face": "turns about its own Z in the ring: 0 asleep, 180 shows the hollow side with its stars", "Heart": "child of the FACE: a bud of cloth round a light, sits in the hollow of the mask: the weak spot, seen only when the face has turned",
        "ArmL": "", "ArmR": "", "ElbowL": "wide hanging sleeve; it is drawn for a forearm raised by about 58 degrees", "ElbowR": "", "WristL": "open hand; swap for `SM_Dream_HandShut` in the strike", "WristR": "",
        "SpinMist1": "mist, turns slowly about Z", "SpinMist2": "mist, turns the other way"},
}


def fact(name, key, other="-"):
    return F.get(name, {}).get(key, other)


def size(name):
    s = fact(name, "size", None)
    return " x ".join("%.0f" % x for x in s) if s else "-"


def tris(name):
    a = [fact(name + e, "tris", None) for e in ("", "_HD", "_Hurt", "_Hurt_HD")]
    return " / ".join("-" if x is None else str(x) for x in a)


def slots(name):
    return ", ".join(fact(name + "_HD", "slots", fact(name, "slots", [])))


def table(boss):
    J = json.load(open(os.path.join(OUT, "joints_%s.json" % boss.lower()), encoding="utf-8"))
    out = ["| Joint | Parent | Offset | Rest (pitch, yaw, roll) | Part | What it is, what moves |", "|---|---|---|---|---|---|"]
    total = 0
    for r in J["joints"]:
        roll, pitch, yaw = r["roll_pitch_yaw"]
        rest = "-" if not any((roll, pitch, yaw)) else "%g, %g, %g" % (pitch, yaw, roll)
        total += fact(r["mesh"], "tris", 0)
        out.append("| %s | %s | %s | %s | `%s`%s | %s |" % (r["joint"], r["parent"] or "-", ", ".join("%g" % x for x in r["offset"]), rest, r["mesh"], " M" if r["mirror_y"] else "", MOVES[boss].get(r["joint"], "")))
    out.append("")
    for name, pose in J["poses"].items():
        out.append("Pose \"%s\", added to the rest (roll, pitch, yaw; \"offset\" moves the joint): " % name + "; ".join("%s %s" % (k, ", ".join("%g" % x for x in v)) for k, v in pose.items()) + ".  ")
    return "\n".join(out), total, J


def parts(names):
    out = ["| Part | Size, cm | Triangles: light / rich / light hurt / rich hurt | Slots of the rich one |", "|---|---|---|---|"]
    for n in names:
        out.append("| `%s` | %s | %s | %s |" % (n, size(n + "_HD" if n + "_HD" in F else n), tris(n), slots(n)))
    return "\n".join(out)


whole = sorted(n for n in F if not n.endswith("_HD") and not n.endswith("_Hurt"))
mayor, mt, _ = table("Mayor")
dream, dt, DJ = table("Dream")
loose = {"SM_Dream_Book", "SM_Dream_Lamp", "SM_Dream_Bow", "SM_Dream_Door", "SM_Dream_Clock"}
body = sum(fact(r["mesh"], "tris", 0) for r in DJ["joints"] if r["mesh"] not in loose)
text = f"""## Bosses: the Mayor of Tin and the Dream

Files: `Art/Export5/Bosses/SM_*.fbx`, `manifest_bosses.json`, `joints_mayor.json`, `joints_dream.json` (the tables below for a program), `Textures/T_*_N.png` and `_P.png` for the light versions. Scripts: `art4b_mayor.py`, `art4b_dream.py`, `art4b_bosses_arena.py`, shared `art4b_bosses_core.py`; this text is written by `art4b_bosses_rows.py`. Pictures: `Docs/ArtSheets/art4b_bosses.jpg`, `art4b_bosses_mayor.jpg`, `art4b_bosses_dream.jpg`, `art4b_bosses_arena.jpg`, `art4b_bosses_arena_light.jpg`.

**Endings.** `<name>` light and whole, `<name>_HD` rich and whole (Nanite), `<name>_Hurt` light and damaged, `<name>_Hurt_HD` rich and damaged. Same pivot in all four, so `SwapPart` is enough. Mist has no damaged state.
**Pivots.** The pivot of a part IS its joint; axes as in the game (+X forward, +Y right, +Z up). No seat offset. Parts marked M are drawn for the RIGHT side; `bMirrorY = true` for the left.
**Light versions** stand alone. They carry two pictures in the manner of `ue_hd.py`: `T_<name without SM_>_N` (normal in the part's own space) and `_P` (the paint), on the second UV channel "Bake". Without the pictures they still have paint and slots, only less relief.
**Veil** faces are paler in the paint towards their edges (red = how thick the mist is), so opacity has to be multiplied by vertex red.

### The Mayor of Tin (about 420 high, soles on z = 0)
{mayor}

All parts of one light Mayor together: {mt} triangles.

{parts([n for n in whole if n.startswith("SM_Mayor_")])}

### The Dream (about 500 high, floats over z = 0)
{dream}

All parts of one light Dream together: {body} triangles, and {dt - body} for the five loose things. `SM_Dream_Clock` is a clock of the sky, an armillary sphere. Book, Lamp, Bow, Door and Clock belong to no joint: they float in orbit round it, pivot in their middle, and can be thrown; the offsets are only those of the pictures.

{parts([n for n in whole if n.startswith("SM_Dream_")])}

### Arena pieces and tokens
Pivot in the middle of the foot, z = 0 on the floor; the wind post's cap and the tokens have it in the middle of what turns. Fronts look along +X. `SM_MayorArena_WindPostCap` sits at 0, 0, 150 of `SM_MayorArena_WindPost` and turns about Z while a machine runs; the square peg for the key is at 32, 0, 96 of the post. The medallion rises 6 over the floor and reaches 4.8 under it, the pool rises 12: no collision, one walks over them. The stair floats; its lowest stone is 4 over the floor. Solid pieces carry ONE box of collision over their whole size: the Dream's door and the stair cannot be walked through, and the box of the ballot box, the statue and the rostrum includes papers, ladder and steps.

{parts([n for n in whole if "Arena_" in n or "Token_" in n])}
"""
doc = open(DOC, encoding="utf-8").read()
new = re.sub(r"(<!-- BOSSES BEGIN -->\n).*?(<!-- BOSSES END -->)", lambda m: m.group(1) + text + m.group(2), doc, flags=re.S)
assert new != doc or text in doc
with open(DOC, "w", encoding="utf-8", newline="\n" if "\r\n" not in doc else None) as f:
    f.write(new)
print("Mayor", mt, "Dream", body, "+", dt - body, "files", len(F))
for n, r in sorted(F.items()):
    if n.endswith("_HD") and not 30000 <= r["tris"] <= 300000 or not n.endswith("_HD") and r["tris"] > 8000:
        print("size?", n, r["tris"])
