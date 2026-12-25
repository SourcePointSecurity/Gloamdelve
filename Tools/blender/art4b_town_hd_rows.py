"""GLOAMDELVE round four b, part town-hd: the names, sizes and notes of the detailed Bellglass Town. No Blender needed.
python Tools/blender/art4b_town_hd_rows.py      writes Source/Gloamdelve/GloamMeshListHdTown.inl and the section of Docs/ART_V4B.md

ROWS: base -> (size, pivot, stand-in, main slot, collision, [what each version is])
"""
import json
import os
import re

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
LIST = os.path.join(ROOT, "Source", "Gloamdelve", "GloamMeshListHdTown.inl")
DOC = os.path.join(ROOT, "Docs", "ART_V4B.md")
OUT = os.path.join(ROOT, "Art", "Export5", "TownHd")
SHEETS = os.path.join(ROOT, "Docs", "ArtSheets")

ROWS = {
    # The thirteen kinds of the region: size, pivot and first slot as in GloamMeshListWorld4.inl
    "SM_Town_Floor": ((400, 400, 20), "Top", "Box", "Slate", "Solid", ["pillowed setts", "setts with an iron cover and a sunk patch", "setts mended with odd stones, tin clover in the gaps"]),
    "SM_Town_FloorAlt": ((400, 400, 20), "Top", "Box", "Shell", "Solid", ["eight-sided flags with worn rings", "flags round a brass dial of the hours", "flags that cracked and were stapled with brass"]),
    "SM_Town_FloorPath": ((400, 400, 20), "Top", "Box", "Slate", "Solid", ["lane with hollowed wheel flags and gutters", "lane with a cast drain and loose setts", "lane with fallen tin leaves in the gutters"]),
    "SM_Town_Wall": ((40, 400, 320), "Base", "Box", "Shell", "Solid", ["plaster house, one window lit, slate roof", "timbered house with a door under a tin canopy, shingles", "stone house with a lit oriel, parapet with pots"]),
    "SM_Town_WallAlt": ((40, 400, 320), "Base", "Box", "Wood", "Solid", ["hat shop with a striped awning", "clock mender's window full of dials", "closed shop: roller shutter, bills, a rolled awning"]),
    "SM_Town_WallLow": ((40, 400, 60), "Base", "Box", "Shell", "Solid", ["garden wall with tin tulips", "wall with a low iron railing", "wall with a drinking trough and a gap in the coping"]),
    "SM_Town_Pillar": ((90, 90, 320), "Base", "Tube", "Shell", "Solid", ["bill kiosk with a slate hat", "clock column with four dials", "column wound with a tin vine, bell on top"]),
    "SM_Town_Light": ((60, 60, 220), "Base", "Tube", "Steel", "Solid", ["crooked lamp with a street sign, warm", "straight lamp with two flower baskets and a ribbon, warm", "mended lamp, burns SEA-GREEN (slot Teal)"]),
    "SM_Town_Big": ((260, 200, 240), "Base", "Box", "Wood", "Solid", ["fruit stall with a striped roof", "clock and kettle stall under a round tin roof", "baker's hand cart with a sunshade"]),
    "SM_Town_Tall": ((110, 110, 280), "Base", "Cone", "Steel", "Solid", ["tin tree in three clipped crowns with wax pears", "spiral of clipped tin in a stone tub", "bare tin tree with bells and a few leaves"]),
    "SM_Town_Low": ((160, 160, 70), "Base", "Ball", "Shell", "Solid", ["round trough of tin tulips", "bench round a stump of tin", "trough of lilies with a small brass spout"]),
    "SM_Town_Clutter": ((120, 120, 30), "Base", "Ball", "Linen", "Off", ["basket, wax pears, hat, letters", "a suitcase that burst: shirts, a clock, a glove", "tools and a half wound toy horse"]),
    "SM_Town_Breakable": ((80, 80, 90), "Base", "Tube", "Paper", "Solid", ["hat boxes with ribbon", "milk cans and a crate", "stack of parcels in string"]),
    "SM_Town_Landmark": ((660, 660, 840), "Base", "None", "Shell", "Off", ["the Evening Sun: a brass sun with a lit heart on a toothed arc over a small town under glass"]),
    # Ten new pieces
    "SM_Town_ShopFront": ((40, 400, 320), "Base", "Box", "Wood", "Solid", ["baker: loaves of wax behind panes, brass sheaf", "apothecary: jars of light, brass mortar", "horn maker: tin horns and fiddles"]),
    "SM_Town_Balcony": ((100, 240, 160), "Base", "Box", "Steel", "Off", ["iron balcony with washing and tulips", "wooden balcony with a wicker chair and a telescope"]),
    "SM_Town_Archway": ((40, 400, 320), "Base", "None", "Shell", "Frame", ["round arch with a hanging lamp and a clock", "arch with half a gate and a climbing vine of tin"]),
    "SM_Town_TramStop": ((170, 340, 280), "Base", "Box", "Steel", "Solid", ["shelter of iron and glass with a bench, a clock and a time board"]),
    "SM_Town_Fountain": ((320, 320, 280), "Base", "Tube", "Shell", "Solid", ["two basins, brass fish that still run", "dry fountain full of coins and leaves, a tin swan"]),
    "SM_Town_Stairs": ((130, 380, 260), "Base", "Box", "Shell", "Solid", ["outer stairs along a wall to a landing over an arch with barrels"]),
    "SM_Town_ClothesLine": ((70, 800, 340), "Base", "None", "Linen", "Off", ["washing across a lane two cells wide", "festival line: pennants and paper lamps"]),
    "SM_Town_TinTree": ((220, 220, 340), "Base", "Cone", "Steel", "Off", ["plane tree with a wide crown of stamped leaves, iron grate", "willow of tin ribbons", "palm of long blades with a winding key"]),
    "SM_Town_Roofs": ((400, 400, 300), "Base", "Box", "Slate", "Off", ["gable with dormer and two chimneys", "mansard with a roof garden and a water tank", "dome of a small star house, telescope in its slit"]),
    "SM_Town_BellPost": ((90, 90, 320), "Base", "Tube", "Steel", "Solid", ["tram bell on a crooked post with a rope", "three bells in a wooden frame"]),
}
NOTES = """Notes for whoever places them
- Every rich piece is `<base>_HD`, `_HD2`, `_HD3`; its light version `_HDL`, `_HDL2`, `_HDL3` with the same size, pivot and slots, a second UV set and two pictures `T_<name without SM_>_N` (normal in the piece's own space) and `_P` (paint), the same as in Art/Export4/Hd. Files: `Art/Export5/TownHd/*.fbx`, `Textures/*.png`, `manifest_town_hd.json` (same fields as `manifest_hd.json` plus `pivot`, `collision`, `what`).
- `GloamHdStone.cpp` includes `GloamMeshListHdTown.inl` already. `ue_hd.py` does not know this part yet: its `HD` (Art/Export4/Hd), `LIST` and `manifest_hd.json` have to be joined by `Art/Export5/TownHd`, `GloamMeshListHdTown.inl` and `manifest_town_hd.json`. The ten new kinds have no simple piece and no code places them yet; `Tools/blender/art4b_town_hd_scene.py` is a pattern of placing.
- Walls (Wall, WallAlt, ShopFront, Archway) face +X and share one stone strip of 9 cm at both ends (y = -200 and 200), so any of them may stand beside any other. Archway has the size and collision of SM_WallArch: way through 220 wide, 260 high.
- ShopFront may be mixed in with Wall and WallAlt; `Archway` is meant to take the place of SM_WallArch in the town.
- Light: middle of the flame at (12, 0, 176) in all three. Version 3 is the sea-green one: give its lamp the colour (0.45, 0.95, 0.80).
- Balcony: hangs. Its back side is x = -50, two brackets reach from z = 0 to 41, one stands on the plate at z = 50, the rail ends at 146. Put it on a wall face with its foot at height 160 (its top then ends with the wall), facing +X like the wall, not over a door, an awning or an oriel: best on `SM_Town_Wall_HD`, `_HD2`.
- Stairs: back side x = -65 against a wall; steps rise towards -Y in Unreal (+Y in Blender) to a landing at z = 184, with an arch and barrels under it. Nobody can walk on them (one block).
- ClothesLine: runs along Y between two walls 800 apart (a lane of two cells); everything hangs above z = 205, so heroes walk below. No collision. Hang it only where the lane runs left to right on the screen or fade it like tall props.
- TinTree: trunk radius 14, crown above z = 150: block a circle of 40 at the trunk, not the whole size. Fade it like tall props.
- Roofs: stand BEHIND a wall on the side away from the camera, on solid cells, foot at z = 250. Never between camera and room.
- Fountain: water is the slot Water; the basin rim is 48 high.
- Landmark: the sun hangs on the arc at (163, 0, 619): put its light there, colour warm honey; a second faint one at (0, 0, 330) lights the small town. The disc of rays looks towards the game's camera (45 degrees between +X and -Y in Unreal), so do not turn this piece. Block a circle of 330, the lowest step is 24 high.
"""


def names(base):
    n = len(ROWS[base][5])
    return [base + "_HD" + ("" if i == 0 else str(i + 1)) for i in range(n)]


def row(name):
    base = name.split("_HD")[0]
    size, pivot, standin, mat, blocks, _ = ROWS[base]
    return dict(name=name, size=size, pivot=pivot, standin=standin, mat=mat, collision=blocks, group="Town")


def write_list():
    lines = ["// Detailed Bellglass Town, written by Tools/blender/art4b_town_hd_rows.py. Do not edit by hand.",
             "// Same rows as GloamMeshList.inl. Name = piece + _HD, _HD2, _HD3 (rich) or _HDL, _HDL2, _HDL3 (light version of the same).",
             "// The simple pieces of the first thirteen kinds are in GloamMeshListWorld4.inl; the other kinds have no simple piece."]
    for tail in ("_HD", "_HDL"):
        lines.append("// Town, " + ("rich" if tail == "_HD" else "light"))
        for base in ROWS:
            for name in names(base):
                r = row(name)
                lines.append(f"GLOAM_MESH({name.replace('_HD', tail)}, {', '.join(f'{s:g}' for s in r['size'])}, {r['pivot']}, {r['standin']}, {r['mat']}, {r['collision']})")
    with open(LIST, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    return sum(l.startswith("GLOAM_MESH") for l in lines)


def write_doc():
    """Replaces only our own section, between two marks."""
    a, b = "<!-- town-hd begin -->", "<!-- town-hd end -->"
    facts = {}
    path = os.path.join(OUT, "manifest_town_hd.json")
    if os.path.exists(path):
        facts = json.load(open(path, encoding="utf-8"))
    out = [a, "## town-hd: Bellglass Town in detail", "", "Made by `Tools/blender/art4b_town_hd.py`. Sizes in cm, +X forward. Pictures: `Docs/ArtSheets/art4b_town_hd*.jpg`.", "",
           "| Mesh | What it is | Size | Pivot | Collision | Triangles rich / light | Slots |", "|---|---|---|---|---|---|---|"]
    for base, (size, pivot, _, mat, blocks, what) in ROWS.items():
        for name, w in zip(names(base), what):
            rich, light = facts.get(name), facts.get(name.replace("_HD", "_HDL"))
            tris = f"{rich['tris']} / {light['tris'] if light else '-'}" if rich else "not built yet"
            out.append(f"| `{name}` | {w} | {' x '.join(f'{s:g}' for s in size)} | {pivot} | {blocks} | {tris} | {', '.join(rich['slots']) if rich else mat + ', ...'} |")
    out += ["", NOTES.strip(), b]
    text = "\n".join(out)
    for _ in range(3):
        old = open(DOC, encoding="utf-8").read() if os.path.exists(DOC) else None
        if old is None:
            new = "# Art of round four b\n\nEvery artist appends only their own section. Names are fixed; triangles and slots are filled in as pieces get done.\n\n" + text + "\n"
            try:
                with open(DOC, "x", encoding="utf-8", newline="\n") as f:
                    f.write(new)
                return
            except FileExistsError:
                continue
        if a in old:
            new = re.sub(re.escape(a) + r".*?" + re.escape(b), lambda _: text, old, flags=re.S)
            with open(DOC, "w", encoding="utf-8", newline="") as f:
                f.write(new)
        else:
            with open(DOC, "a", encoding="utf-8", newline="\n") as f:
                f.write("\n" + text + "\n")
        return


if __name__ == "__main__":
    print(write_list(), "rows")
    write_doc()
