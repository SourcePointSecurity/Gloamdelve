"""Check the 1080p SDR entrance captures and Bomb Runner warning shots.

Run python Tools/encounter_frames.py --shots Saved/QA_<run>/Saved/Tour
Requires NumPy, OpenCV. Reads original PNGs. Use gate_tours.py or barrel_tour.py
separately for the expected file names, exact gameplay checks and timing.
"""
import argparse
from pathlib import Path

import cv2
import numpy as np


def pixels(image,low,high):
    return cv2.inRange(image,low,high)>0


def load(path):
    image=cv2.imread(str(path),cv2.IMREAD_COLOR)
    if image is None or image.shape[0]<1080 or image.shape[1]<1920:
        raise ValueError(f"{path}: need a 1080p or larger PNG")
    return image


def entrance(image):
    # The UE HUD scales from a minimum 1440x1080 coordinate space.
    # Use the opaque interior of the original GloamStyle amber glyphs.
    h,w=image.shape[:2]
    s=min(h/1080,w/1440)
    def amber(y0,y1):
        area=image[round(y0):round(y1),round(w*.5-394*s):round(w*.5+394*s)]
        return pixels(area,(126,197,252),(132,203,255))
    def mass(mask):
        return int(np.count_nonzero(mask)/(s*s))
    head=amber(5*s,61*s)
    sub=amber(62*s,98*s)
    middle=amber(h*.22,h*.22+87*s)
    errors=[]
    if mass(head)<500:
        errors.append("missing gold title above the bar")
    if mass(sub)<150:
        errors.append("missing subtitle")
    if mass(middle)>250:
        errors.append("gold title over the arena")
    return (mass(head),mass(sub),mass(middle)),errors


def circle(image):
    # A warning circle projects to an ellipse. Ignore the UI, then sample
    # the actual coral rim in 180 angular sectors. A runner or the hero
    # can obscure a few sectors. The brass plate used to cover a whole arc.
    h,w=image.shape[:2]
    scale=h/1080.
    blue,green,red=image.astype(np.int16).transpose(2,0,1)
    mask=((red>240)&(green>145)&(green<232)&(blue>90)&(green-blue<41)&
          (green-blue>2)&(red-green>20)).astype(np.uint8)
    mask[:int(.24*h)]=0
    mask[int(.91*h):]=0
    mask[:,:int(.19*w)]=0
    mask[:,int(.81*w):]=0
    _,labels,stats,_=cv2.connectedComponentsWithStats(mask)
    ids=np.flatnonzero(stats[1:,cv2.CC_STAT_AREA]>800*scale*scale)+1
    if not len(ids):
        return 0.,360
    def coords(keep):
        return np.column_stack(np.nonzero(keep)[::-1]).astype(np.float32)
    points=coords(np.isin(labels,ids))
    candidates=[points]+[coords(labels==i) for i in ids]
    best=(0.,360)
    for sample in candidates:
        (mx,my),(width,height),angle=cv2.fitEllipse(sample)
        short,long=sorted((width/scale,height/scale))
        if not (260<short<590 and 340<long<840 and .6<short/long<.96):
            continue
        c,s=np.cos(np.deg2rad(angle)),np.sin(np.deg2rad(angle))
        dx,dy=(points-np.array((mx,my))).T
        x=(dx*c+dy*s)/(width/2)
        y=(-dx*s+dy*c)/(height/2)
        edge=np.abs(np.hypot(x,y)-1)<.05
        sector=np.floor((np.arctan2(y,x)+np.pi)*90/np.pi).astype(int)%180
        hits=np.bincount(sector[edge],minlength=180)>10*scale*scale
        active=np.flatnonzero(hits)
        quality=float(np.mean(hits))
        if len(active) and quality>best[0]:
            gap=int(np.max(np.diff(np.append(active,active[0]+180))))-1
            best=(quality,2*gap)
    return best


def lower_hud(image):
    # This particular trial drops an item at the hero's feet. Its lit
    # interaction glyph is useful evidence of the prompt position. The
    # XP number is below this strip and the spell buttons are to the right.
    h,w=image.shape[:2]
    scale=min(h/1080,w/1440)
    def glyph(y):
        part=image[round(h-(y+20)*scale):round(h-(y-20)*scale),
                   round(w*.5-360*scale):round(w*.5+360*scale)]
        return np.count_nonzero(pixels(part,(126,197,252),(132,203,255)))/(scale*scale)
    middle=image[round(h*.22+10*scale):round(h*.22+76*scale),
                 round(w*.5-212*scale):round(w*.5+212*scale)]
    gold=pixels(middle,(105,168,205),(147,218,255))
    title=np.count_nonzero(gold.sum(axis=1)>30*scale)>20*scale
    return glyph(101)>25,glyph(170)>25,title


def run(folder):
    entrances=sorted(folder.glob("*_entrance.png"))
    fuses=sorted(folder.glob("fuse_*.png"))
    for name in ("BombRunner","Swellcap"):
        fuses.extend(sorted(folder.glob(f"pack_*_{name}.png")))
    if not entrances and not fuses:
        return ["no entrance or barrel captures"]
    metrics=[]
    errors=[]
    for path in entrances:
        points,issues=entrance(load(path))
        metrics.append(points)
        errors.extend(f"{path.name}: {issue}" for issue in issues)
    if metrics:
        print(f"{len(metrics)} entrances, title coverage min {min(a for a,b,c in metrics)}, "
              f"subtitle min {min(b for a,b,c in metrics)}, duplicate max {max(c for a,b,c in metrics)}")
    for path in fuses:
        image=load(path)
        coverage,gap=circle(image)
        present,raised,title=lower_hud(image)
        badge="lower" if present else "raised" if raised else "none"
        print(f"{path.name}: {coverage:.1%} of rim visible, longest gap {gap} degrees, badge {badge}")
        if raised and not present:
            errors.append(f"{path.name}: prompt near the warning rim")
        if title:
            errors.append(f"{path.name}: review banner over the upper arc")
        if coverage<.85 or gap>30:
            errors.append(f"{path.name}: review warning rim for obstruction")
    return errors


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--shots",required=True,type=Path)
    opt=parser.parse_args()
    problems=run(opt.shots)
    if problems:
        raise SystemExit("\n".join(problems))
