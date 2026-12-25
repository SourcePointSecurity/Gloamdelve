"""Mesh lists and names of the art in Art/Export5. Plain Python, needs neither Blender nor Unreal:  python Tools/art4b_names.py [--list]

  --list    writes the rows of all meshes of Art/Export5 that stand in no other list:
              Source/Gloamdelve/GloamMeshListArt4b.inl     for GloamMeshList.inl
              Source/Gloamdelve/GloamMeshListArt4bHd.inl   rich versions that GloamHdProps::Find takes by itself on the better levels
  Always    compares the names in the C++ with the lists and the files, and prints what is missing or not used.
"""
import collections
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCE = os.path.join(ROOT, "Source", "Gloamdelve")
ART = os.path.join(ROOT, "Art")
OURS = ("GloamMeshListArt4b.inl", "GloamMeshListArt4bHd.inl")
# Parts whose rich pieces are found through the plain name. Weapons and armour choose their version themselves, and a name such as
# SM_HeldAnchor_Plain_HD in that list would be taken for a grade of a piece SM_HeldAnchor, which does not exist.
BY_PLAIN_NAME = ("Lands", "Companions")
STAND_INS = {"Trim": "Brass", "Heart": "Amber", "Pane": "Glass", "BiscuitFur": "Fur", "Ribbon": "Linen", "DoorPaint": "Wood", "PaintPale": "Linen",
             "PaintSlate": "Slate", "Cork": "Wood", "OldShell": "Shell", "Eye": "Leather", "Pearl": "Shell", "Lining": "Coral", "Hide": "Skin"}
ROW = re.compile(r"^GLOAM_MESH\((\w+),", re.M)


def read(path):
    with open(path, encoding="utf-8", errors="replace") as handle:
        return handle.read()


def art():
    """part -> name -> facts, meshes that stand still in their file only."""
    found = {}
    for path in sorted(glob.glob(os.path.join(ART, "Export5", "*", "manifest_*.json"))):
        data = json.loads(read(path))
        found[os.path.basename(os.path.dirname(path))] = {k: v for k, v in data.items() if k.startswith("SM_")}
    return found


def rows(skip=()):
    out = {}
    for path in glob.glob(os.path.join(SOURCE, "*.inl")):
        if os.path.basename(path) not in skip:
            out.update({name: os.path.basename(path) for name in ROW.findall(read(path))})
    return out


def row(part, name, facts, materials):
    size, pivot = [max(1, round(v)) for v in facts["size"]], facts.get("pivot", "Base")
    if pivot not in ("Base", "Top"):                           # hangs on a joint or a grip: a box around that point
        if "low" in facts:
            size = [max(1, round(2 * max(abs(a), abs(b)))) for a, b in zip(facts["low"], facts["high"])]
        pivot = "Centre"
    slot = facts.get("mat") or facts["slots"][0]
    slot = STAND_INS.get(slot.split("_")[0], slot)
    if slot not in materials:
        sys.exit("%s: no EGloamMat for %s, add it to STAND_INS" % (name, slot))
    shape = "None" if part in ("Companions", "Armour") else facts.get("standin", "Box")
    block = "Off" if not facts["hulls"] else "Solid" if facts["hulls"] == 1 else "Frame"
    return "GLOAM_MESH(%s, %d, %d, %d, %s, %s, %s, %s)" % (name, *size, pivot, shape, slot, block)


def write_lists(parts):
    materials = re.findall(r"\w+", re.sub(r"UMETA\(.*?\)", "", re.search(r"enum class EGloamMat : uint8\s*\{(.*?)\}", read(os.path.join(SOURCE, "GloamTypes.h")), re.S).group(1)))
    known, plain, rich = rows(skip=OURS), [], []
    for part, meshes in parts.items():
        new = {name: row(part, name, facts, materials) for name, facts in sorted(meshes.items()) if name not in known}
        for out, wanted in ((plain, False), (rich, True)):
            mine = [line for name, line in new.items() if (part in BY_PLAIN_NAME and re.search(r"_HD\d?$", name) is not None) == wanted]
            if mine:
                out += ["// " + part] + mine
    heads = ("// Art of Art/Export5 that stands in no other list, in the format of GloamMeshList.inl, which includes this. Written by",
             "// Rich versions of pieces in GloamMeshListArt4b.inl, for Rules/GloamHdProps.cpp: the plain name is the light version. Written by")
    for file, head, lines in zip(OURS, heads, (plain, rich)):
        with open(os.path.join(SOURCE, file), "w", encoding="utf-8", newline="\n") as handle:
            handle.write("\n".join([head, "// Tools/art4b_names.py --list from the manifests; do not edit. See Docs/ART_V4B.md."] + lines) + "\n")
        print("%s: %d rows" % (file, sum(line.startswith("GLOAM") for line in lines)))


def compare(parts):
    code = ""
    for folder, _, files in os.walk(SOURCE):
        for file in files:
            if file.endswith((".cpp", ".h")):
                code += re.sub(r"//.*", "", read(os.path.join(folder, file)))
    meshes = {name for part in parts.values() for name in part}
    listed = rows()
    drawn = {os.path.basename(p)[:-4] for p in glob.glob(os.path.join(ART, "Export*", "**", "SM_*.fbx"), recursive=True)}
    icons = {os.path.basename(p)[:-4] for p in glob.glob(os.path.join(ART, "Export*", "**", "T_*.png"), recursive=True)}
    print("\nMeshes of Export5 without a row: %d" % len(meshes - set(listed)), sorted(meshes - set(listed))[:20])
    print("Rows without a file (Export5 only):", sorted(n for n, f in listed.items() if n not in drawn and re.search("Bosses|Foes4|Harbour|Art4b|Town|Maw", f)))
    said = set(re.findall(r'TEXT\("((?:SM|T_Icon)_\w+?)"\)', code))
    pieces = set(re.findall(r'TEXT\("((?:SM|T_Icon)_[\w%]*)"\)', code))
    everything = meshes | drawn | icons | set(listed)
    lost = sorted(n for n in said if n not in everything and not any(e.startswith(n) for e in everything))
    print("Full names in the C++ that nothing has:", lost)
    begun = tuple(re.split("%", p)[0] for p in pieces)
    idle = collections.Counter()
    for name in meshes:
        base = re.sub(r"_HD\w?\d?$", "", name)
        if not any(len(b) > 5 and base.startswith(b) for b in begun):
            idle[re.match(r"SM_[A-Z][a-z]+(?:_[A-Z][a-z]+)?", name).group(0)] += 1
    print("Meshes whose beginning no C++ says, by kind:", dict(sorted(idle.items())))


if __name__ == "__main__":
    ALL = art()
    if "--list" in sys.argv:
        write_lists(ALL)
    compare(ALL)
