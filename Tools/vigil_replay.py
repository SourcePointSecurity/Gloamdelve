"""Recreate every floor from a live Atlas run on an isolated temporary hero.

python Tools/vigil_replay.py Saved/VigilTidesOne.log --out Saved/vigil_tides_replay.txt
python Tools/vigil_replay.py Saved/VigilTidesOne.log --check Saved/VigilReplay.log
"""
from argparse import ArgumentParser
from pathlib import Path
import re

GO = re.compile(r"TOUR > Gloam\.Regions\.Go (\w+) (\d+)")
PLAN = re.compile(r"Plan of floor (\d+), seed (-?\d+): [^\n]*?biome (\d+), [^\n]*?cells ([0-9a-fA-F]+),")


def read(path, final):
    data = path.read_text(encoding="utf8", errors="replace")
    assert "TOUR ends with 0" in data and not re.search("Fatal error|Error: |Ensure condition failed", data)
    if final:
        bad = re.findall(r"(?:Invalid material|Failed to find object|Missing material).*", data)
        assert not bad, bad[:3]
    parts = GO.split(data)
    rows = {}
    for region, floor, block in zip(parts[1::3], parts[2::3], parts[3::3]):
        plan = PLAN.search(block)
        shot = re.search(r"TOUR > shot (\w+)", block)
        assert plan and plan[1] == floor and shot, (region, floor)
        seed = plan[2]
        assert int(seed) and f"Atlas checked {region} floor {floor} seed {seed}" in block
        assert region not in rows
        rows[region] = (floor, seed, plan[3], plan[4], shot[1])
    assert len(rows) == 36
    return rows


if __name__ == "__main__":
    p = ArgumentParser(description=__doc__)
    p.add_argument("source", type=Path)
    op = p.add_mutually_exclusive_group(required=True)
    op.add_argument("--out", type=Path)
    op.add_argument("--check", type=Path)
    a = p.parse_args()
    rows = read(a.source, False)
    if a.out:
        steps = ["# Generated from " + a.source.name + " with Tools/vigil_replay.py",
                 "ready 120", "DisableAllScreenMessages", "Gloam.Peace 1", "Gloam.God"]
        for region, (floor, seed, _, _, shot) in rows.items():
            steps += [f"Gloam.Regions.Go {region} {floor} {seed}", "ready 90", "Gloam.Peace 1", "wait 5.4",
                      f"Gloam.Regions.Report {region} {floor}", "report", f"shot {shot}"]
        a.out.write_text("\n".join(steps) + "\n", encoding="utf8")
        print("Wrote", len(rows), "seeds to", a.out)
    else:
        new = read(a.check, True)
        changes = [(k, before, new.get(k)) for k, before in rows.items() if new.get(k) != before]
        if changes:
            raise SystemExit(f"{len(changes)} changed layouts or seeds. First differences {changes[:3]}")
        print("PASS", len(rows), "floors with matching biome, seed, grid and captured view. No invalid materials.")
