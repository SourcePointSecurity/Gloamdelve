"""Field Book with an incomplete collection, using real face and trigger actions."""
import re
import sys
from vigil_output import SAVED, verify

name = sys.argv[1]
verify(name,(1920,1080),"frames")
data=(SAVED/(name+".log")).read_text(encoding="utf8",errors="replace")
groups=[(int(leaf),int(group),int(count),focus) for leaf,group,count,focus in
        re.findall(r"BOOK filter (\d) (\d) size (\d+) focus (\w+)",data)]
print("Filter results",groups)
assert len(groups)==12,groups
assert [x[:3] for x in groups[:5]]==[(0,1,2),(0,2,96),(0,3,97),(0,0,193),(1,1,1)]
assert groups[0][3]==groups[1][3]=="Foe_SunBelow"
assert groups[2][3]==groups[3][3] and groups[4][3]=="Region_DrownedHalls"
assert groups[5][:3]==(1,2,72) and groups[6][:3]==(0,1,2)
assert groups[7][:2]==(2,2) and groups[7][2]>0
assert groups[8][:2]==(4,1) and groups[9][:2]==(4,2) and 0<groups[9][2]<=groups[8][2]
assert groups[10][:3]==(1,0,72) and groups[-1][:3]==(0,2,96)
assert data.count("TOUR > shot groups_")==23
print("PASS full roster, discovered, bosses, seal hunt, class goals, focus, keyboard and skip empty")
