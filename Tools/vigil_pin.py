"""A pinned, weaker pair wins only when ready. The fallback survives normal play."""
from pathlib import Path
import re
import sys
from vigil_output import verify, SAVED

name=sys.argv[1]
verify(name,(1920,1080),"frames")
text=(SAVED/(name+".log")).read_text(encoding="utf-8")
pins=re.findall(r"PAIRBOOK pinned (\w+)",text)
shots=list(re.finditer(r"\[\s*(\d+)\]LogGloam: TOUR > shot pin_(\d+)_(\w+)",text))
assert len(shots)==8
choices={}
previous=0
for frame in shots:
    candidates=re.findall(r"\[\s*(\d+)\]LogGloam: Display: FOLLOW (\w+) with (\w+) for (\w+) \+(\d+)%",text[previous:frame.start()])
    previous=frame.end()
    tail=[x[1:] for x in candidates if (int(frame[1])-int(x[0]))%1000<=1]
    if tail:choices[int(frame[2])]=tail[-1]
print("Pins",pins,"answers",choices)
assert pins==["Steam","none"]
assert choices[4]==("Ember","Y","Steam","20")
assert "REACTION Steam, +20 percent" in text
assert choices[8]==("Ember","RB","Detonation","38")
if sys.argv[2:]==["limited"]:
    assert "Gloam.Lens StillPool Force" in text
    assert choices[5]==choices[8]
else:
    # Both Tidal Ring and Still Pool can land Brine. Prefer another way
    # to satisfy a pin before giving up on the player's plan.
    assert choices[5]==("Ember","LB","Steam","20")
print("PASS Steam beats Detonation when pinned, cooldown fallback, reopened pin, cleared after reversing and restored normal priority")
