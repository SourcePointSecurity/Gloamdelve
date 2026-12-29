"""Check the controller journey, including the name inside a real UE save."""
import re
import sys
from vigil_output import SAVED, verify
from vigil_migration import contents

name = sys.argv[1]
verify(name, (1920,1080), "frames")
data = (SAVED / (name+".log")).read_text("utf8", errors="replace")
trace = [(op, int(n), int(pos), int(sel)) for op,n,pos,sel in re.findall(
    r"NAMEPAD (\w+) length (\d+) caret (\d+) selected (\d)", data)]
opened = [item[1:] for item in trace if item[0]=="open"]
assert len(opened)==4 and opened[0]==opened[1] and opened[0][2]==1 and opened[2:]==[(9,9,0)]*2,trace
assert ("deny",0,0,0) in trace and ("edit",8,8,0) in trace,trace
assert [item[1:] for item in trace if item[0]=="cancel"]==[(0,0,0),(10,10,0)],trace
assert [item[1:] for item in trace if item[0]=="cursor"]==[(9,8,0),(9,7,0),(9,8,0)],trace
assert [item[1:] for item in trace if item[0]=="apply"]==[(9,9,0)]*2,trace
screens = re.findall(r"TOUR facts: floor (\d+), .*?screen (\d+),",data)
assert screens==[("0","3")]*10+[("1","0"),("0","1")],screens
folder = SAVED/("QA_"+name)/"Saved/SaveGames"
live = [p for p in folder.glob("Hero_*.sav") if not p.stem.endswith("_bak")]
assert len(live)==1 and (folder/"HeroSlots.order").is_file(), live
for file in (live[0],live[0].with_stem(live[0].stem+"_bak")):
    body = contents(file).replace(b"\0",b"")
    assert b"Iris Gale" in body and b"Iris Galeq" not in body and b"IrIs" not in body, file
print("PASS controller name, selection, empty rejection, shift, space, delete, cursor, two cancels, both finish buttons, one hero and CRC-checked backup")
