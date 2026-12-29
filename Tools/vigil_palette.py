"""A controller shopping trip followed by a Sandstorm in actual combat."""
from pathlib import Path
from PIL import Image, ImageStat
import re
import sys

root=Path(__file__).resolve().parents[1]/"Saved"
name=sys.argv[1]
text=(root/(name+".log")).read_text(encoding="utf8")
folder=root/("QA_"+name)/"Saved/Tour"
pictures=sorted(folder.glob("*.png"))
assert len(pictures)==9,len(pictures)
for path in pictures:
    with Image.open(path) as shot:
        assert shot.size==(1920,1080) and ImageStat.Stat(shot.convert("L")).stddev[0]>14,path
assert not re.search(r"Error: |Ensure condition failed|Fatal error|Assertion failed",text)
purchases=re.findall(r"PALETTE bought (.+?) for (\d+) now (\d+)",text)
equipped=re.findall(r"PALETTE set (.+?) on (.+?) slot (\d+)",text)
hits=re.findall(r"REACTION (.+?), \+(\d+) percent credit (\d)",text)
print("Bought",purchases,"fitted",equipped,"landed",hits)
assert [p[0] for p in purchases]==['Earth','Wind'],purchases
assert int(purchases[0][2])-int(purchases[1][2])==int(purchases[1][1])>0
assert equipped==[('Earth','Lamp Dart','0'),('Wind','Glass Lance','0')],equipped
assert hits==[('Sandstorm','21','1')],hits
assert "DISCOVERY 1 Sandstorm quality 0 filings 0" in text
assert "PAIRBOOK found 1 daily 0 scale 1.00 lenses 0" in text
assert "PAIRBOOK untried " in text and "PAIRBOOK untried Sandstorm" not in text
# Verify all 21 icons are in their own cells. Ignore the button outlines,
# label, hold progress and the quality marks below the cast.
with Image.open(folder/'lens_03_owned.png') as shot:
    marks=[]
    for i in range(21):
        x,y=48+354*(i%3)+21,128+124*(i//3)+15
        tile=shot.crop((x,y,x+73,y+72)).convert("RGB")
        assert ImageStat.Stat(tile.convert("L")).stddev[0]>20,(i,"empty cell")
        marks.append(tile.resize((24,24)).tobytes())
    assert len(set(marks))==21
print("PASS 21 visible casts, Earth and Wind bought on holds, two distinct sockets, Sandstorm from RT and X, discovery and guide")
