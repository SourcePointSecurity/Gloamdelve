"""A hero protected by Twice Drowned survives exactly one lethal blow."""
import re
import sys
from vigil_output import SAVED, verify
name=sys.argv[1]
verify(name,(1920,1080),"frames")
data=(SAVED/(name+".log")).read_text("utf-8", errors="replace")
hits=[tuple(map(int,m)) for m in re.findall(r"HURT result (\d+) of (\d+), standing ([01])",data)]
assert len(hits)==3 and "TOUR facts: floor 358," in data,hits
hp=hits[0][1]
assert hp > 2**25 and hits[0]==(1,hp,1),hits
assert hits[1][0]>=1 and hits[1][-1]==1 and hits[2]==(0,hp,0),hits
print("PASS lethal blow on floor 358 left exactly 1 of",hp,"HP. Protected during the volley, then fell to a new blow.")
