"""Render a standalone portrait of every non-boss creature in an isolated playtest."""
import argparse
from pathlib import Path
import re
from pack_tours import ALL, REACH, SOLO, floor, TOOLS, check_frames

TOUR=TOOLS/'tours/vigil_portraits.txt'
CLOSE=TOOLS/'tours/vigil_closeups.txt'
PILOT=TOOLS/'tours/vigil_examples.txt'


def script():
    lines=["# Enemy encounters. Cinematic samples with one foe at a time.",
           "ready 120","Gloam.God","Gloam.Peace 0","calm"]
    routes=[("DrownedHalls",3),("KelpGardens",8),("BoilerDeeps",13),("GlassReef",18),
            ("WhaleRoad",183),("CopperMarsh",188),("MirrorDock",193),("ThunderHead",348)]
    for i,kind in enumerate(ALL):
        if i in (0,13,25,37,49,61,73,85):
            room,n=routes.pop(0)
            lines += [f"Gloam.Regions.Go {room} {n}","ready 90","Gloam.Peace 0","wait 1.2",
                      "Gloam.KillAll","wait 0.5","Gloam.KillAll","wait 0.5"]
        gap=REACH.get(kind,240)
        lines+=[f"Gloam.Swarm {kind} 1 {floor(kind)} {max(165,gap)} 0","wait 0.35",f"Gloam.FoeCheck {kind}",
                "wait 0.26" if kind in SOLO else "wait 0.47",f"shot encounter_{kind}",
                "wait 0.10","Gloam.KillAll","wait 0.47","Gloam.KillAll","wait 0.37"]
    lines+=["report","calm"]
    assert len(ALL)==97
    return "\n".join(lines)+"\n"


def closeups(sample=False):
    lines=[]
    select=set([ALL[i] for i in [0,1,2,3,4,7,9,13,16,26,49,50]])
    enabled=True
    for line in script().splitlines():
        if line.startswith("Gloam.Regions.Go"):
            enabled=True
            if sample and not any(k in line for k in ("DrownedHalls","KelpGardens","BoilerDeeps","WhaleRoad")):
                enabled=False
        if line.startswith("Gloam.Swarm"):
            current=line.split()[1]
            enabled=not sample or current in select
            # Enough room for a clean three-quarter angle before the enemy steps in.
            line=line.split(" 1 ")[0]+" 1 "+str(floor(current))+" 355 0"
        if line=="report":enabled=True
        if line=="Gloam.Peace 0":line="Gloam.Peace 1"
        if not enabled:continue
        if line in ("wait 0.26","wait 0.47") and lines[-1].startswith("Gloam.FoeCheck"):
            lines.extend(["portrait "+current,"wait 0.63"])
        elif line.startswith("shot encounter_"):
            lines.extend(["shot close_"+current,"portrait end"])
        else:lines.append(line)
    return "\n".join(lines)+"\n"


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--write",action="store_true")
    p.add_argument("--close",action="store_true")
    p.add_argument("--pilot",action="store_true")
    p.add_argument("--surface",action="store_true")
    p.add_argument("--log",type=Path)
    p.add_argument("--shots",type=Path)
    a=p.parse_args()
    if a.write:
        TOUR.write_bytes(script().encode("utf8"))
        CLOSE.write_bytes(closeups().encode("utf8"))
        PILOT.write_bytes(closeups(True).encode("utf8"))
    elif a.surface:
        log=a.log.read_text(encoding="utf8",errors="replace")
        report=re.findall(r"PORTRAIT GutterEel eye .*",log)
        assert len(report)==3,report
        assert any("X=34.000 Y=34.000" not in row for row in report)
        assert "PACK MOVE GutterEel" in log
        problems=check_frames(a.shots,(TOOLS/"tours/vigil_surface.txt").read_text(encoding="utf8"))
        assert not problems,problems
        print("PASS Gutter Eel burst, recovery and portrait timing",report)
    else:
        log=a.log.read_text(encoding="utf8",errors="replace")
        names=re.findall(r"FOE CHECK OK (\w+),",log)
        plan=closeups(a.pilot) if a.close else script()
        wanted=re.findall(r"^Gloam.FoeCheck (\w+)$",plan,re.M)
        if a.close:
            eyes=re.findall(r"PORTRAIT (\w+) eye",log)
            assert eyes==wanted,(len(eyes),set(wanted)-set(eyes))
        assert names==wanted,(len(names),set(wanted)-set(names))
        assert (PILOT if a.pilot else CLOSE if a.close else TOUR).read_text(encoding="utf8")==plan
        issues=check_frames(a.shots,plan)
        assert not issues,issues[:3]
        print("PASS",len(names),"distinct full HD captures and active enemy mesh checks")
