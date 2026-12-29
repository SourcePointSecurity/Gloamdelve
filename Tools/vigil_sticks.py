"""Both analog sticks, including right-only zoom after a held diagonal."""
import re
import sys
from PIL import Image, ImageChops,ImageStat
from vigil_output import SAVED, verify

name=sys.argv[1]
verify(name,(1920,1080),"frames")
folder=SAVED/("QA_"+name)/"Saved"
data=(SAVED/(name+".log")).read_text("utf8",errors="replace")
casts=re.findall(r"PREVIEW page 1 hero Wizard skill (\d+) (\w+)",data)
assert casts==[("1","LampDart"),("2","GlassLance"),("6","LensWard")],casts
assert re.findall(r"TOUR facts: floor \d+, .*?screen (\d+),",data)==["3","1"]
assert not list((folder/"SaveGames").glob("Hero_*.sav"))
def model(index):
    with Image.open(next((folder/"Tour").glob("sticks_"+str(index)+"*.png"))) as img:
        return img.crop((125,260,667,843)).convert("L")
change=[ImageStat.Stat(ImageChops.difference(model(a),model(b))).mean[0] for a,b in [(1,2),(3,4)]]
assert min(change)>1.,change
print("PASS both sticks in live profile, two skill changes, turn and zoom, no hero created",change)
