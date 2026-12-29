"""Inspect the resolved hit after filtering, not merely a UI label or a planned spell."""
from pathlib import Path
from PIL import Image, ImageStat
import re
import sys

root=Path(__file__).resolve().parents[1]/"Saved"
name=sys.argv[1]
text=(root/(name+".log")).read_text(encoding="utf8")
folder=root/("QA_"+name)/"Saved/Tour"
shots=sorted(folder.glob("*.png"))
assert len(shots)==9,len(shots)
for path in shots:
    with Image.open(path) as pic:
        assert pic.size==(1920,1080) and ImageStat.Stat(pic.convert("L")).stddev[0]>14,path
assert not re.search(r"Error: |Ensure condition failed|Fatal error|Assertion failed",text)
cases=text.split("TOUR > Gloam.PlayAs ")[1:]
assert len(cases)==9,len(cases)
faults=[]
for i,commands in enumerate(cases):
    clip=commands.split("TOUR > Gloam.KillAll")[0]
    casts=re.findall(r"ELEMENT cast (\w+) rank (\d+) lens (\d) as (\w+)",clip)
    hits=re.findall(r"ELEMENT landed (\w+) addedHeat (\d) scorching (\d)",clip)
    print(i,commands.splitlines()[0],casts,len(hits),"hits",hits[:5])
    if i<6:
        spell,base=[("ForgeBlow","Ember"),("ArcKnife","Volt"),("SeedBurst","Ember")][i//2]
        tints=[base] if i%2==0 else ["Force"] if spell=="SeedBurst" else ["Force","Force",base]
        expected=[(spell,"1",str(1-i%2),t) for t in tints]
        if expected!=casts:faults.append((i,"attack sequence",expected,casts))
        if not hits or hits[0][0]!=tints[0]:faults.append((i,"opening hit",tints,hits[:3]))
        if i%2==0 and not all(t[0]==base for t in hits):faults.append((i,"unexpected element",hits[:3]))
    else:
        planets=[t for t in hits if t[1]=="1"]
        if not planets or not all(t==("Frost","1","1") for t in planets):
            faults.append((i,"Pocket Sun",planets[:4]))
assert not faults,faults
print("PASS converted Forge Blow, Arc Knife and Seed Burst, original rank one cadence and Pocket Sun with Frost on three Orrery paths")
