"""Prove Twin Stars requires the arena boss and a run without a successful tonic."""
from vigil_output import SAVED,verify
import re
import sys
label=sys.argv[1]
body=(SAVED/(label+".log")).read_text(encoding="utf8",errors="replace")
assert body.count("TOUR ends with 0")==1 and "BOSS CHECK FAIL" not in body
trials=body.split("TOUR > Gloam.Boss OldMeridian")[1:]
assert len(trials)==3
for i,fight in enumerate(trials):
    assert re.findall(r"BOSS CHECK OK OldMeridian (\w+)",fight)==["enter","1","2","down"]
    reward=re.findall(r"TWINSTARS floor (\d+) seed (-?\d+) sign (\w+) pieces (\d+) of (\d+)",fight)
    print(i+1, reward)
    assert len(reward)==int(i!=1)
    if reward: assert 0<int(reward[0][3])<=min(2,int(reward[0][4]))
if "TOUR > shot" in body:verify(label,(1920,1080),"frames")
print("PASS no tonic, refused tonic and successful tonic, all boss phases")
