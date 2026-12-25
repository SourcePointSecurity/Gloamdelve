"""The Sleeper in detail: names, sizes and words of every piece. Plain Python, no Blender.

python art4b_maw_rows.py     writes Source/Gloamdelve/GloamMeshListHdMaw.inl and this part's section of Docs/ART_V4B.md
                             (sizes, triangles and slots come from Art/Export5/MawHd/manifest_maw_hd.json, as far as it is there)
"""
import json
import os
import time

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT = os.path.join(ROOT, "Art", "Export5", "MawHd")
MANIFEST = os.path.join(OUT, "manifest_maw_hd.json")
LIST = os.path.join(ROOT, "Source", "Gloamdelve", "GloamMeshListHdMaw.inl")
DOC = os.path.join(ROOT, "Docs", "ART_V4B.md")

# old piece: size, pivot, stand-in, main slot, collision, triangles of the light version, dots of its pictures, words for _HD, _HD2, _HD3
OLD = {
    "SM_Maw_Wall": ((40, 400, 320), "Base", "Box", "Coral", "Solid", 7000, 1024, (
        "long hanging folds, two ivory ribs through them, honey light in five parted creases",
        "folds gathered in three knots like a drawn curtain, pearls in the knots, a frill at the foot",
        "level folds one over the other, parted by four long creases of honey light, small pearls along them")),
    "SM_Maw_WallAlt": ((40, 400, 320), "Base", "Box", "Coral", "Solid", 7600, 1024, (
        "a great oval window of thin skin, honey light behind it, dark branching vessels across it",
        "seven ribs with thin lit skin stretched between them, like a lantern as wide as a street",
        "three round windows of different size, baleen hanging between them")),
    "SM_Maw_WallLow": ((40, 400, 60), "Base", "Box", "Coral", "Solid", 3400, 1024, (
        "a soft ridge with ten blunt ivory pegs",
        "two rolls of lining twisted over each other, pearls in the gaps",
        "a row of cushions with one long rib lying along them")),
    "SM_Maw_Pillar": ((90, 90, 320), "Base", "Tube", "Coral", "Solid", 5000, 1024, (
        "five cords twisted together, ivory and lining, light between them",
        "a column of six vertebrae, held by folds at foot and head",
        "a fluted trunk of folds, drawn in at its waist by a ring, with three lit slits")),
    "SM_Maw_Floor": ((400, 400, 20), "Top", "Box", "Coral", "Solid", 4200, 1024, (
        "dark pads pressed together, fine wrinkles",
        "long soft swells that wind and join",
        "pads round one flat rosette of folds")),
    "SM_Maw_FloorAlt": ((400, 400, 20), "Top", "Box", "Coral", "Solid", 4200, 1024, (
        "small pads with pearls in the joints",
        "flat plates of mother of pearl, grown into the lining",
        "small pads round a coil of ivory set flush in the ground")),
    "SM_Maw_FloorPath": ((400, 400, 20), "Top", "Box", "Bone", "Solid", 4600, 1024, (
        "ivory slats over a trough. The way runs along X, as on the simple piece",
        "a row of flat vertebrae, wing beside wing. Along X",
        "ship's planks that sank in, with nails. Along X")),
    "SM_Maw_Light": ((60, 60, 220), "Base", "Tube", "Coral", "Solid", 4000, 512, (
        "a nodding stalk with three drops of light. Lights at (17,0,176), (2,17,142), (0,-16,112)",
        "an upright stem of ivory with a crown of five buds. Light at (0,0,186)",
        "a rib bent into a hook, one large lit sac hangs from it. Light at (8,0,146)")),
    "SM_Maw_Big": ((260, 200, 240), "Base", "Box", "Wood", "Solid", 7800, 1024, (
        "bow of a swallowed boat, tongues of lining climb over it",
        "a ship's anchor that fell back into the folds, stock and chain still on it",
        "a paddle wheel, half sunk in the lining")),
    "SM_Maw_Tall": ((110, 110, 280), "Base", "Cone", "Bone", "Solid", 6400, 1024, (
        "fronds of baleen with a hem of bristles",
        "a stand of curled fronds, small lit pods at their feet",
        "seven tall ribs that lean together over a small light")),
    "SM_Maw_Low": ((160, 160, 70), "Base", "Ball", "Shell", "Solid", 5200, 1024, (
        "stomach stones, some turned to pearl",
        "a heap of cushions, one of them folded open on a pearl",
        "two great vertebrae and pebbles")),
    "SM_Maw_Clutter": ((120, 120, 30), "Base", "Ball", "Bone", "Off", 4800, 512, (
        "a boot, a spoon, a bottle, coins, small bones",
        "a tea cup, its saucer, spectacles, a key, a pocket watch",
        "a ship's lantern on its side, a coil of rope, a fork, pearls")),
    "SM_Maw_Breakable": ((80, 80, 90), "Base", "Tube", "Coral", "Solid", 4400, 512, (
        "a sac that keeps a dream, in six leaves with ivory seams",
        "a sac in a net of cords, something small and dark asleep inside",
        "three small sacs leaning together")),
}
# new pieces: size, stand-in, main slot, collision, light triangles, dots, words, how to use it
NEW = {
    "SM_Maw_Landmark": ((660, 660, 820), "None", "Coral", "Off", 8000, 1024, "The Cradle: eleven ribs as high as a house bend over one great lit sac that hangs in folds",
                        "one for the region, like the other SM_<Region>_Landmark. Whoever places it blocks its ground (radius 280). Light at (0,0,400)"),
    "SM_Maw_RibArch": ((80, 420, 360), "None", "Bone", "Frame", 7600, 1024, "two ribs that meet at a vertebra, feet in folds",
                       "free opening 220 wide along Y, 260 high; you walk through along X. Stands across a doorway or alone"),
    "SM_Maw_FoldCurtain": ((40, 400, 320), "None", "Coral", "Frame", 7600, 1024, "a curtain of folds, drawn to both sides by ivory hooks",
                           "the doorway of this region: takes the place of SM_WallArch, opening 220 by 260"),
    "SM_Maw_PearlNest": ((220, 220, 90), "Ball", "Shell", "Solid", 6800, 1024, "a ring of folds with nine pearls in it, one as big as a head",
                         "ground piece for a room of its own. The great pearl lies at (0,0,46)"),
    "SM_Maw_SwallowedCart": ((260, 170, 140), "Box", "Wood", "Solid", 8000, 1024, "a pedlar's cart on its side, one wheel in the air, barrels, lining over the shafts",
                             "ground piece, front along +X"),
    "SM_Maw_SwallowedTower": ((320, 320, 440), "Box", "Slate", "Solid", 8000, 1024, "the top of a watch tower with a dull green dome and four windows, sunk to its waist and leaning",
                              "ground piece for large rooms; higher than 170, so it has to fade or stand at the far wall. Lit window towards +X at (118,0,210)"),
    "SM_Maw_BaleenGate": ((60, 400, 320), "None", "Bone", "Frame", 7000, 1024, "an ivory arch on gums, the frame of a gate",
                          "opening 220 by 260. Its door is SM_Maw_BaleenGateComb"),
    "SM_Maw_BaleenGateComb": ((26, 226, 266), "Box", "Bone", "Solid", 7000, 1024, "the door: a comb of baleen plates that hang from a bar",
                              "same place and turn as the frame. Shut at Z 0, open at Z +240 or scaled to 0.12 in Z about its upper end (Z 266)"),
    "SM_Maw_LightPods": ((150, 150, 130), "Tube", "Coral", "Solid", 6400, 1024, "seven pods on short stalks, four of them open and lit",
                         "small light for corners. Light at (0,0,96)"),
    "SM_Maw_BoneStairs": ((320, 260, 140), "None", "Bone", "Solid", 7600, 1024, "seven bowed slabs of ivory between two long ribs, dark between them, up along +X",
                          "seven steps of 20, each 42 deep, the last one a landing; low end at X -160. Set dressing: heroes do not climb"),
    "SM_Maw_NerveCords": ((150, 150, 320), "Tube", "Coral", "Solid", 7600, 1024, "thin cords from floor to roof, joined by knots with a small light in each",
                          "in place of a pillar where a secret is near. Knots with light at Z 96, 164, 226"),
    "SM_Maw_SleepingEye": ((400, 320, 170), "Ball", "Coral", "Solid", 8000, 1024, "a closed eye as long as a boat: two lids, a seam of light, lashes of baleen, three folds of brow",
                           "ground piece; the lashes point to +X, the brow lies at -X. Seam of light along Y at about (56,0,86)"),
}


def rows():
    """name of the rich piece -> dict(size, pivot, standin, mat, collision, group, light, dots, what)"""
    out = {}
    for base, (size, pivot, standin, mat, blocks, light, dots, words) in OLD.items():
        for tail, what in zip(("_HD", "_HD2", "_HD3"), words):
            out[base + tail] = dict(name=base + tail, size=size, pivot=pivot, standin=standin, mat=mat, collision=blocks, group="Maw", light=light, dots=dots, what=what)
    for base, (size, standin, mat, blocks, light, dots, what, use) in NEW.items():
        out[base + "_HD"] = dict(name=base + "_HD", size=size, pivot="Base", standin=standin, mat=mat, collision=blocks, group="Maw", light=light, dots=dots, what=what, use=use)
    return out


def light_name(name):
    return name.replace("_HD", "_HDL")


def write_list():
    lines = ["// The Sleeper in detail, written by Tools/blender/art4b_maw_rows.py. Do not edit by hand.",
             "// Same rows and names as GloamMeshListHd.inl: the old piece + _HD, _HD2, _HD3 (rich) or _HDL, _HDL2, _HDL3 (light version of the same).",
             "// The last twelve have no older piece. Files: Art/Export5/MawHd, pictures in its folder Textures."]
    table = rows()
    for tail, title in ((False, "// Rich"), (True, "// Light")):
        lines.append(title)
        for r in table.values():
            size = ", ".join(f"{s:g}" for s in r["size"])
            lines.append(f"GLOAM_MESH({light_name(r['name']) if tail else r['name']}, {size}, {r['pivot']}, {r['standin']}, {r['mat']}, {r['collision']})")
    with open(LIST, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("list:", 2 * len(table), "rows")


def section():
    facts = {}
    if os.path.exists(MANIFEST):
        with open(MANIFEST, encoding="utf-8") as f:
            facts = json.load(f)
    table = rows()
    out = ["## maw-hd: The Sleeper in detail", "",
           "Files `Art/Export5/MawHd/SM_*.fbx`, `manifest_maw_hd.json` (same fields as `Export4/Hd/manifest_hd.json`), pictures of the light versions in its folder `Textures`"
           " (`T_Maw_<X>_HDL_N` normal in the piece's own space, `T_Maw_<X>_HDL_P` paint). List rows: `Source/Gloamdelve/GloamMeshListHdMaw.inl`.",
           "",
           "Rich = `_HD`, `_HD2`, `_HD3` (Nanite). Light = the same with `_HDL`, `_HDL2`, `_HDL3`. Size, pivot and collision are those of the old `SM_Maw_*` piece, so they may be exchanged one for one."
           " No sockets: the places of lights are given in cm from the pivot. Walls face +X and join at Y -200 and 200; every variant may stand beside every other. +X is the front of all things.",
           "Slots carry the names of `EGloamMat`; slot 0 is the one in the list. `Amber` is the light inside: how strong it glows is in the paint, so the breath of the region can scale it as a whole.",
           "", "| Name | What it is | Size, cm | Triangles rich / light | Slots |", "|---|---|---|---|---|"]
    for r in table.values():
        a, b = facts.get(r["name"]), facts.get(light_name(r["name"]))
        tris = f"{a['tris']:,} / {b['tris']:,}" if a and b else f"to come / at most {r['light']:,}"
        what = r["what"] + (". " + r["use"] if r.get("use") else "")
        out.append(f"| `{r['name']}` | {what} | {' x '.join(f'{s:g}' for s in r['size'])}, pivot {r['pivot']}, {r['collision']} | {tris} | {', '.join(a['slots']) if a else r['mat'] + ' first'} |")
    out += ["", "How parts hang together: only `SM_Maw_BaleenGate` + `SM_Maw_BaleenGateComb` belong together (same place, same turn; the comb is what moves). `Frame` pieces have two posts and a lintel as collision, opening 220 wide and 260 high."]
    return "\n".join(out)


def write_doc():
    """Replaces only our own section; others may write at the same moment, so it is short and tries again."""
    a, b = "<!-- maw-hd begin -->", "<!-- maw-hd end -->"
    mine = f"{a}\n{section()}\n{b}\n"
    for _ in range(40):
        try:
            text = ""
            if os.path.exists(DOC):
                with open(DOC, encoding="utf-8") as f:
                    text = f.read()
            if a in text and b in text:
                text = text[:text.index(a)] + mine + text[text.index(b) + len(b):].lstrip("\n")
                with open(DOC, "w", encoding="utf-8", newline="\n") as f:
                    f.write(text)
            else:
                with open(DOC, "a", encoding="utf-8", newline="\n") as f:
                    f.write(("" if text else "# Art of round four, second half\n\nOne section for each artist. Append your own, leave the others.\n") + "\n" + mine)
            break
        except OSError:
            time.sleep(0.3)
    print("doc:", DOC)


if __name__ == "__main__":
    write_list()
    write_doc()
