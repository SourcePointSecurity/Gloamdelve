"""Check read-only searches and the two equipped ring comparisons on a real satchel."""
import sys
import re
from PIL import Image, ImageChops, ImageStat
from vigil_output import SAVED, verify

label=sys.argv[1]
verify(label,(1920,1080),"frames")
body=(SAVED/(label+".log")).read_text(encoding="utf8",errors="replace")
folder=SAVED/("QA_"+label)/"Saved/Tour"
groups=[list(map(int,m)) for m in re.findall(r"FINDER filter (\d+) results (\d+) cell (-?\d+) slot (\d+)",body)]
assert re.findall(r"FITTING stars helmet (-?\d+) chest (-?\d+)",body)==[("0","-1"),("0","-1")]
assert [r[0] for r in groups[:14]]==[0,1,2,3,4,5,6,7,7,7,8,9,10,11],groups
assert groups[0][1:3]==[7,1] and groups[3][1:3]==[1,1],groups[:4]
assert [r[1] for r in groups[4:14]]==[0,1,1,4,4,4,1,0,0,1],groups[4:14]
assert [r[2] for r in groups[7:10]]==[1,4,1],groups[7:10]
assert groups[15][:3]==[11,1,1],groups[14:16]
assert [r[1] for r in groups[16:] if r[0]==8]==[3,2,1],groups[16:]
assert body.count("FITTING open hero")==2 and body.count("FITTING close")==2
def change(a,b,box):
    with Image.open(folder/("find_"+a+".png")) as x, Image.open(folder/("find_"+b+".png")) as y:
        return ImageStat.Stat(ImageChops.difference(x.crop(box).convert("RGB"),y.crop(box).convert("RGB")).convert("L")).mean[0]
assert change("00_lock","04_selected",(1392,130,1872,977))<.4
assert change("06_ring_left","07_ring_right",(603,704,1357,984))>.5
assert change("06_ring_left","09_ring_again",(603,704,1357,984))<.5
assert change("09_ring_again","10_swap",(513,335,1340,713))>3.
assert change("07b_right_offer","10_swap",(640,435,1280,680))>.5
shots=re.findall(r"^shot (\w+)", (SAVED.parent/"Tools/tours/vigil_finder.txt").read_text(encoding="utf8"),re.M)
assert len(shots)==23 and sorted(shots)==sorted(p.stem for p in folder.glob("*.png"))
print("PASS 12 filters, 3-to-1 ring search, wrap, no accidental salvage or equip, live fitting and ring choice.")
