"""Check a real Gloam.FittingCheck controller tour and captured live views."""
import argparse
from pathlib import Path
import re
import numpy as np
from PIL import Image

def read(path):
    with Image.open(path) as p:
        assert p.width>=1920 and p.height>=1080, (path,p.size)
        x,y=p.width/1920,p.height/1080
        region=tuple(round(i*j) for i,j in zip((96,126,920,947),(x,y,x,y)))
        return np.asarray(p.crop(region).convert('RGB'),dtype=np.int16)

def diff(a,b):
    return float((np.amax(np.abs(a-b),axis=-1)>21).mean())

def main(log,shots):
    data=log.read_text(encoding="utf-8",errors="replace")
    checks={
        'FITTING 8 additions':1, 'FITTING open hero':9, 'FITTING close':9,
        'FITTING snapshot':8,'FITTING compare worn':8,'FITTING compare trial':8,
        'FITTING inventory identical':8,
    }
    issues=[]
    for key,n in checks.items():
        count=data.count(key)
        if count!=n: issues.append(f"{key} expected {n} got {count}")
    for word in ["Error:","FITTING equipment changed","Fatal error","Assertion failed","Ensure condition failed","Failed to find object"]:
        if word in data:issues.append(f"Found {word}")
    casts=re.findall(r'STUDIO MOTION hero (\w+) skill (\w+) handTravel ([0-9.]+)',data)
    if len(casts)<16 or any(float(n)<1.5 for _,_,n in casts):
        issues.append(f"Missing or weak motion over {len(casts)} samples")
    rows=re.findall(r'FITTING open hero \d+ candidate (\w+)',data)
    for j in range(1,9):
        paths=[shots/f"room_{j}_{s}.png" for s in ("trial","worn","cast","rotate")]
        if any(not x.is_file() for x in paths):
            issues.append(f"missing view at {j}")
            continue
        a,b,c,d=map(read,paths)
        area=np.amax(a,axis=2)>60
        ca,cb,cc=diff(a,b),diff(a,c),diff(c,d)
        print(j,rows[j-1] if j<=len(rows) else "-",f"filled {area.mean():.1%}, gear change {ca:.2%}, cast {cb:.1%}, turn {cc:.1%}")
        if not .03<area.mean()<.78:issues.append(f"bad framing {j}")
        # Rings carry stats without displaying a separate mesh.
        if (j<7 or "Gloam.FittingCheck harbour" in data) and ca<.00018:issues.append(f"gear did not change {j}")
        if cb<.005 or cc<.015:issues.append(f"cast or turn did not move {j}")
    for name in ("room_satchel","room_equipped"):read(shots/(name+".png"))
    if issues:raise SystemExit("\n".join(issues))
    print(f"PASS 9 opens, 16 gear swaps, 8 exact inventory comparisons, {len(casts)} live motion checks, 34 captures")

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("name",help="Unreal test run, e.g. VigilFitting")
    p.add_argument("--root",type=Path,default=Path(__file__).resolve().parents[1]/"Saved")
    a=p.parse_args()
    main(a.root/(a.name+".log"),a.root/("QA_"+a.name)/"Saved"/"Tour")
