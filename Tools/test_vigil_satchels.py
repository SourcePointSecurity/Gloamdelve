"""Compare freshly imported item icons in a 1080p Unreal satchel with Blender renders."""
from pathlib import Path
import re
import sys

import numpy as np
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]


def check(tag):
    log=(ROOT/"Saved"/(tag+".log")).read_text(encoding="utf-8-sig")
    shots=sorted((ROOT/"Saved"/("QA_"+tag)/"Saved"/"Tour").glob("jewel_*.png"))
    names=re.findall(r"Gloam\.Arms\.Give (\w+) 65",(ROOT/"Tools/tours/vigil_jewels.txt").read_text())
    assert len(names)==len(set(names))==log.count("In the pack:")==24
    assert len(shots)==7 and log.count("TOUR ends with 0")==1
    # Each 88 px cell starts 96 px apart, leaving 10% padding for the icon.
    # Mask the item-level label and the lower right rarity indicator.
    refs=[]
    for name in names:
        with Image.open(ROOT/"Art/Export"/("T_Item_"+name+".png")) as image:
            alpha=image.getchannel("A").resize((70,70),Image.Resampling.LANCZOS)
            refs.append(np.asarray(alpha,dtype=float)/255.)
    mask=np.ones((70,70),dtype=bool)
    mask[46:,40:]=False
    scores=[]
    for shot in shots:
        with Image.open(shot) as image:
            assert image.size==(1920,1080)
            rgb=np.asarray(image.convert("RGB"),dtype=float)
        for i,reference in enumerate(refs):
            x,y=609+96*(i%8),145+96*(i//8)
            cell=rgb[y:y+70,x:x+70].mean(axis=2)
            plate=np.median(cell[reference<.01])
            ink=np.clip(np.abs(cell-plate)/70,0.,1.)
            score=np.corrcoef(ink[mask],reference[mask])[0,1]
            scores.append((round(score,3),names[i],shot.name))
    print("Matches",len(scores),"average",round(np.mean([s[0] for s in scores]),3),"weakest",sorted(scores)[:4])
    if any(not s[0]>.54 for s in scores):
        print("Inspect",sorted({s[1] for s in scores if not s[0]>.54}))
        raise SystemExit(1)
    print("PASS 24 in-game satchel icons across seven controller selections")


if __name__=="__main__":
    check(sys.argv[1])
