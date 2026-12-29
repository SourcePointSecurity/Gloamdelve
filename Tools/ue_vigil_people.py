"""Import the new playable cast onto Gloamdelve's shared skeleton.

Run with Tools/unreal_gate.ps1 after the Blender exports. VIGIL_CAST selects
"original" (five Vigil heroes), "coast" (twenty Reach heroes), "clips" (their 100 actions),
"aurora" (thirty northern heroes) or "aurora_clips" (140 actions for Aurora and the original five).
An optional VIGIL_CAST_ONLY selects a comma-separated subset of the chosen group.
"""
from pathlib import Path
import json
import os
import re
import sys
import unreal

project = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
sys.path.insert(0, str(project / "Tools"))
import ue_bodies as body

group = os.environ.get("VIGIL_CAST", "original")
hero_ids = ["Tidecaller", "Ashsmith", "Thornkeeper", "Stormrunner", "Gravebinder"]
is_clips = group in ("clips", "aurora_clips")
if group in ("coast", "aurora"):
    roster = "vigil" if group == "coast" else "aurora"
    expected = 20 if group == "coast" else 30
    hero_ids = [row.split("|")[0] for row in (project / ("Tools/blender/" + roster + "_roster.txt")).read_text(encoding="utf-8-sig").splitlines() if row.strip()]
    body.need(len(set(hero_ids)) == len(hero_ids) == expected, "expected %d distinct heroes" % expected)
    body.need(not set(hero_ids).intersection({"Cantor","Diver","Runner","Usher","Bailiff","Priest","Chime","Choirmaster"}), "hero would replace a foe")
elif not is_clips and group != "original":
    raise ValueError("Unknown cast " + group)
art = project / "Art/Bodies"
if is_clips:
    names = (art / ("vigil_clips.txt" if group == "clips" else "aurora_clips.txt")).read_text(encoding="utf-8-sig").splitlines()
    body.need(names and all(re.fullmatch(r"A_Vigil_[A-Za-z0-9]+_[A-Za-z0-9]+", n) for n in names), "bad clip manifest")
else:
    names = ["SK_" + hero for hero in hero_ids]
    body.need(all(re.fullmatch(r"SK_[A-Za-z]+", n) for n in names), "bad mesh name")

only = {s.strip() for s in os.environ.get("VIGIL_CAST_ONLY", "").split(",") if s.strip()}
if only:
    names = [n for n in names if n in only or n[3:] in only]
    body.need(names and len(names) == len(only), "subset includes invalid or unknown names")

slots = json.loads((art / "slots.json").read_text(encoding="utf-8-sig"))
for name in names:
    body.need((art / (name + ".fbx")).is_file(), "missing mesh or clip " + name)
    if is_clips:
        continue
    body.need(name in slots and set(slots[name]).issubset(body.SLOTS), "no material map " + name)
    for channel in "CN":
        path = art / ("T_" + name[3:] + "_" + channel + ".png")
        with path.open("rb") as fh:
            header = fh.read(24)
            body.need(int.from_bytes(header[16:20], "big") == int.from_bytes(header[20:24], "big") == 2048, "not 2K " + str(path))

os.environ["GLOAM_BODY_ONLY"] = ",".join(names)
os.environ["GLOAM_BODY_STEPS"] = "clips,check" if is_clips else "materials,bodies,check"
body.SHARP = tuple(set(body.SHARP).union(names))
body.main()
body.say("VIGIL CAST OK %s %d" % (group, len(names)))
