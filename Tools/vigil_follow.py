"""Read cues seen during a duel. Skill and effect messages come from the combat path."""
import re
import sys
from vigil_output import SAVED, verify
name = sys.argv[1]
verify(name,(1920,1080),"frames")
log=(SAVED/(name+".log")).read_text("utf-8",errors="replace")
pattern=r"FOLLOW (\w+) with (\w+) for ([a-zA-Z ]+) \+([0-9]+)% left ([0-9.]+)"
# A cue can end during a wait. Read the rendered frame immediately before
# each shot, including the frame counter wrapping every 1000 engine frames.
snapshots=list(re.finditer(r"\[\s*(\d+)\]LogGloam: TOUR > shot follow_[0-9]+_[a-z]+",log))
assert len(snapshots)==10,len(snapshots)
prior=0
shots=[]
seen=[]
for point in snapshots:
    block=log[prior:point.start()]
    shots.append(block)
    prior=point.end()
    hits=re.findall(r"\[\s*(\d+)\]LogGloam: Display: "+pattern,block)
    tail=[h[1:] for h in hits if (int(point[1])-int(h[0])) % 1000 <= 1]
    seen.append(tail[-1] if tail else None)
print("Cues before capture",seen)
assert not any(seen[i] for i in (0,3,5,7,9)),seen
assert all(seen[i] and seen[i][:4]==("Ember","RB","Detonation","38") for i in (1,2)),seen
assert 0 < float(seen[2][-1]) < float(seen[1][-1]) <= 3.25,seen
assert seen[4] and seen[4][:4]==("Ember","X","Flashpoint","36"),seen
assert seen[6] and seen[6][0]=="Ember" and seen[6][1] in {"X","Y","RB","LB"},seen
assert seen[8] and seen[8][0]=="Ember" and seen[8][1] in {"RMB","1","2","3"},seen
assert "REACTION Detonation, +38 percent" in shots[3],shots[3][-800:]
assert "REACTION Flashpoint, +36 percent" in shots[5],shots[5][-800:]
print("PASS timed follow-ups, highest bonus, cooldown fallback, two real reactions, timeout, keyboard, unlock")
