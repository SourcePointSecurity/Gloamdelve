"""Cross-check the actual in-game menus in two or more Windows game runs.

Run Tools/check_release.py with --keep --pad at each size. Pass the log files
as arguments, starting with a known-good 1080p run. We use a higher weight for
local contrast (text, fine rules, art silhouettes) than the live world behind
the menus. Each frame must match both its own page and the correct page out
of all 7 alternatives, with the proper placement on a 1920 by 1080 canvas.
This measures gross clipping/misalignment. Use the pictures to judge typography.
"""
from pathlib import Path
import re
import argparse

from PIL import Image, ImageFilter
import numpy as np

VIEWS=("bindings","reactions","field","filtered","satchel","skills","attributes")


def metadata(file):
    raw=file.read_bytes()
    body=raw.decode("utf16" if raw.startswith((b"\xff\xfe",b"\xfe\xff")) else "utf-8-sig")
    assert body.count("THE RELEASE IS WELL")==1 and body.count("DONE 0 bad")==2,file
    folder=Path(re.search(r"pages and pictures: (.*)",body)[1].strip())
    gpu=re.findall(r"^ +(.+), window (\d+) x (\d+)",body,re.M)
    assert len(gpu)==2 and gpu[0]==gpu[1],gpu
    for n in (1,2):
        assert (folder/f"check_{n}.txt").exists(),folder
    return folder,gpu[0][0],tuple(map(int,gpu[0][1:]))


def features(pic,expected):
    width,height=expected
    scale=min(width/1920,height/1080)
    x=(width-1920*scale)*.5
    y=(height-1080*scale)*.5
    with Image.open(pic) as image:
        assert image.size==expected,(pic,image.size,expected)
        small=image.convert("L").resize((480,270),Image.Resampling.LANCZOS,box=(x,y,width-x,height-y))
    base=np.asarray(small,dtype=np.float64)
    edges=base-np.asarray(small.filter(ImageFilter.GaussianBlur(radius=4)),dtype=np.float64)
    # Strongly compress highlights and minor differences in font rasterization.
    wide=np.asarray(small.filter(ImageFilter.GaussianBlur(radius=2)),dtype=np.float64)
    detail=np.tanh(edges/24)
    results=[]
    for chan in (wide,detail):
        chan-=chan.mean()
        length=np.sqrt(np.sum(chan**2))
        assert length>1,(pic,"flat")
        results.append((chan/length).ravel())
    return np.concatenate(results)/2**.5


def run(logs):
    ref=None
    checked=0
    issues=[]
    for file in logs:
        folder,gpu,res=metadata(file)
        if ref is None:assert res==(1920,1080),res
        print(file.name,gpu,res)
        for n in (1,2):
            current=np.array([features(folder/f"{n}_{k}.png",res) for k in VIEWS])
            if ref is None:ref=current
            ranked=current@ref.T
            minima=np.argmin(np.diag(ranked))
            for i,view in enumerate(VIEWS):
                if ranked[i].argmax()!=i or ranked[i,i]<.72:
                    issues.append((file.name,n,view,VIEWS[ranked[i].argmax()],round(float(ranked[i,i]),4)))
                checked+=1
            print(n,",".join(f"{v:.3f}" for v in np.diag(ranked)),"lowest",VIEWS[minima])
    if issues: raise SystemExit(f"Review {len(issues)} of {checked} menus {issues}")
    print("PASS",checked,"menu captures across",len(logs),"launch pairs")


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("logs",nargs="+",type=Path)
    run(ap.parse_args().logs)
