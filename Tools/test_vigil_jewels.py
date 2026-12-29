"""Check that each newly rendered trinket has an open silhouette and clear edges."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
from PIL import Image, ImageDraw
from reach_gear import ROOT, gear


def check(source, manifest, released=False):
    table=(ROOT/"Docs"/"FIELD_GUIDE.html").read_text(encoding="utf-8").split('<script id="tables" type="application/json">')[1].split('</script>')[0]
    slots={"T_Item_"+g["id"]:g["slot"] for g in json.loads(table)["gear"]}
    expected={"T_Item_"+name for i in range(50) for name in gear(i)[25:]}
    names=manifest.read_text(encoding="utf-8-sig").splitlines() if manifest else sorted(expected)
    assert len(set(names))==len(names)>0 and set(names)<=expected
    if not manifest:assert len(names)==250
    areas,prints,errors,coverage=Counter(),{},[],[]
    for name in names:
        actual=source/(name+(".webp" if released else ".png"))
        with Image.open(actual) as image:
            if image.mode!="RGBA" or image.size!=(1152,1152):
                errors.append((name,"format",image.mode,image.size))
                continue
            stamp=hashlib.sha256(image.tobytes()).hexdigest()
            if stamp in prints:errors.append((name,"repeated",prints[stamp]))
            prints[stamp]=name
            mask=image.getchannel("A")
            boundary=mask.getbbox()
            if boundary is None or any(d<25 for d in (*boundary[:2],*(1152-p for p in boundary[2:]))):
                errors.append((name,"framing",boundary))
            # Check the opening at icon size. The chain links themselves may be
            # separated, so the continuous aperture is required only of rings.
            small=mask.resize((64,64),Image.Resampling.LANCZOS).point(lambda a:255 if a>108 else 0)
            ImageDraw.floodfill(small,(0,0),127)
            clear,opaque=small.histogram()[0]/4096,small.histogram()[255]/4096
            if opaque<.105 or opaque>.82 or (slots[name]=='RingLeft' and clear<.105):
                errors.append((name,"shape",round(clear,3),round(opaque,3)))
            areas[slots[name]]+=1
            coverage.append((name,clear,opaque))
    print(len(names),"checked",dict(areas),len(prints),"distinct images")
    if coverage:
        print("Minimum ring opening",round(min(x[1] for x in coverage if slots[x[0]]=="RingLeft"),3),
              "minimum, maximum coverage",round(min(x[2] for x in coverage),3),round(max(x[2] for x in coverage),3))
    if errors:
        for e in errors[:14]:print(*e)
        raise SystemExit(f"{len(errors)} problems")
    if not manifest:assert areas=={"RingLeft":150,"Amulet":100}
    print("PASS open rings, HD silhouettes, distinct images and framing")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source",type=Path,default=ROOT/"Art/Export")
    parser.add_argument("--manifest",type=Path)
    parser.add_argument("--released",action="store_true")
    args=parser.parse_args()
    check(args.source,args.manifest,args.released)
