"""Measure central relief, edge coverage and icon identity in the actual UE lens wheel."""
from pathlib import Path
import argparse
import re
import numpy as np
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]


def names():
    content=(ROOT/"Source/Gloamdelve/GloamTypes.h").read_text(encoding="utf8")
    body=content.split("enum class EGloamLens : uint8",1)[1].split("Count",1)[0]
    kinds=re.findall(r"(\w+),",body)
    assert len(kinds)==22 and kinds[0]=="None"
    return kinds[1:]


def standardize(cell):
    # Preserve each RGB channel and centre the whole image together.
    x=cell.astype(np.float64).flatten()
    x-=np.mean(x)
    assert np.std(x)>12,("blank",np.std(x))
    return x/np.linalg.norm(x)


def check(tag=None,folder=None):
    glyphs=names()
    refs=[]
    dx,dy=np.indices((79,79))-39
    # Shared brass rim must not raise the score on an unrelated lens.
    disk=dx**2+dy**2 < 25**2
    for k in glyphs:
        with Image.open(ROOT/"Art/Export"/("T_Lens_"+k+".png")) as image:
            assert image.size==(1152,1152) and image.mode=="RGBA",k
            hist=image.getchannel("A").histogram()
            assert sum(hist[1:255])>300 and hist[0]>5000,(k,sum(hist[1:255]))
            rgb=np.asarray(image.convert("RGB").resize((79,79),Image.Resampling.LANCZOS))
            refs.append(standardize(rgb[disk]))
    refs=np.asarray(refs)
    self_match=refs@refs.T
    np.fill_diagonal(self_match,0.)
    high=np.unravel_index(np.argmax(self_match),self_match.shape)
    print("Closest centre relief",glyphs[high[0]],glyphs[high[1]],round(self_match[high],4))
    assert self_match[high]<.965
    if folder:
        for k in 'Force Ember Brine Volt Frost Venom Shade Radiance Earth Wind'.split():
            with Image.open(folder/("T_Lens_"+k+".webp")) as image:
                assert image.size==(1152,1152) and image.mode=="RGBA",k
                rgb=np.asarray(image.convert("RGB").resize((79,79),Image.Resampling.LANCZOS))
                assert (refs[glyphs.index(k)]@standardize(rgb[disk]))>.98,k
        print("PASS 10 offline lens icons")
    if tag:
        path=ROOT/"Saved"/("QA_"+tag)/"Saved/Tour/lens_03_owned.png"
        with Image.open(path) as shot:
            assert shot.size==(1920,1080)
            screen=np.asarray(shot.convert("RGB"))
        matches=[]
        for i,k in enumerate(glyphs):
            left,top=66+354*(i%3),140+124*(i//3)
            variants=[]
            for y in range(top-1,top+2):
                for x in range(left-1,left+2):
                    variants.append(standardize(screen[y:y+79,x:x+79][disk]))
            scores=(refs@np.asarray(variants).T).max(axis=1)
            winner=glyphs[scores.argmax()]
            matches.append((round(scores[i],3),k,winner))
        print("Weakest in-game matches",sorted(matches)[:4])
        assert all(n>.76 and k==other for n,k,other in matches),matches
        print("PASS 21 live game cells matched the correct relief")
    print("PASS all 21 native 1152px lens casts have antialiased edges and distinct symbols")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tag")
    parser.add_argument("--field",type=Path)
    args=parser.parse_args()
    check(args.tag,args.field)
