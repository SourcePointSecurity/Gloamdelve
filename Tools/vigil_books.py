"""Check the five offline pages and all packaged illustrations from a fresh folder.

    python -B Tools/vigil_books.py "D:/Gloamdelve Releases/Gloamdelve 2.0"
    python -B Tools/vigil_books.py Saved/GuidePreview --images-only

This touches no player state. Browser tests use temporary profiles. Tests that
need an image from the game take an optional --wheel-tag pointing to a prior
isolated lens-wheel run. Individual test reports are returned on stdout.
"""
import argparse
from collections import Counter
from hashlib import sha256
import json
import os
from pathlib import Path
import subprocess
import sys
from PIL import Image

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parent
PAGES = ["FIELD_GUIDE.html", "ATLAS.html", "BESTIARY.html", "HOW TO PLAY.html", "WHAT'S NEW.html"]


def assets(path):
    for page in PAGES:
        text = (path/page).read_text(encoding="utf-8-sig")
        assert len(text)>2000 and "\x00" not in text and "QA_" not in text, page
        assert "../Art/Export" not in text and "file:///" not in text and "/Saved/" not in text, page
    field = (path/PAGES[0]).read_text(encoding="utf-8-sig")
    data = json.loads(field.split('<script id="tables" type="application/json">')[1].split("</script>")[0])
    assert len(data["heroes"])==60 and len(data["skills"])==480 and len(data["gear"])==1720
    assert sum(bool(row["portrait"]) for row in data["foes"])==97
    assert all((r["boss"]=="0")==r["portrait"] for r in data["foes"])
    assert (path/"Atlas/Gloamdelve-Atlas.wav").read_bytes()==(ROOT/"Docs/Audio/Gloamdelve-Atlas.wav").read_bytes()
    recorded={r["id"] for r in data["foes"]}
    portraits={r["id"] for r in data["foes"] if r["portrait"]}
    regions={r["id"] for r in data["regions"]}
    assert len(regions)==72 and len(recorded)==193 and len(portraits)==97
    expected = {
        "Encounters": recorded,
        "Portraits": portraits,
        "FirstDescent": {x.stem for x in (ROOT/"Docs/Release_2_0").glob("*.png")},
    }
    assert len(expected["FirstDescent"])==22
    seen=set()
    total=0
    for section in ("Atlas","Encounters","Portraits","FirstDescent","FieldGuide"):
        folder=path / section
        names={p.stem:p for p in folder.glob("*.png" if section=="FirstDescent" else "*.webp")}
        if section in expected:
            assert set(names)==expected[section],section
        if section=="Atlas":
            assert len(names)==240 and regions<=names.keys()
        if section=="FieldGuide":
            assert len(names)==7010
        sizes=Counter()
        for key,pic in names.items():
            if not pic.resolve().is_relative_to(path):
                raise AssertionError(pic)
            with Image.open(pic) as im:
                sizes[im.size]+=1
                if section=="FieldGuide":
                    assert im.mode=="RGBA" and min(im.size)>=1080,pic
                elif section=="Atlas" and key not in regions:
                    assert im.mode=="RGBA" and im.size==(1152,1152),pic
                else:
                    assert im.size==(1920,1080),pic
                    if section!="FirstDescent":
                        assert pic.read_bytes()==(ROOT/"Docs"/section/pic.name).read_bytes(),pic
                        stamp=sha256(pic.read_bytes()).digest()
                        assert stamp not in seen,pic
                        seen.add(stamp)
                    else:
                        assert pic.read_bytes()==(ROOT/"Docs/Release_2_0"/pic.name).read_bytes(),pic
                im.load()
            total+=1
        print("PASS",section,len(names),"pictures",dict(sizes),flush=True)
    assert total==7562, total
    print("PASS",total,"full resolution images and recorded atlas score",flush=True)


def run(folder, wheel):
    pages=[str(folder/p) for p in PAGES]
    field, atlas, book, manual, intro=pages
    python=[sys.executable,"-B","-u"]
    commands=[
       ["node", "release/atlas_test.js", atlas],
       ["node", "test_bestiary.js", book, "--weapon-match", "--browser"],
       ["node", "test_vigil_manual.js", manual],
       python+["test_vigil_intro.py", intro],
       python+["test_vigil_atlas.py",atlas,"--field",field,"--sizes","1920x1080,1280x720,1024x768,390x844,360x800"],
       python+["test_vigil_bar.py",field],
       python+["test_vigil_gallery.py",field],
       python+["test_vigil_openings.py","--guide",field],
       python+["test_vigil_guide.py","--full","--guide",field],
       python+["test_vigil_outfit.py","--full",field],
       python+["test_vigil_jewels.py","--released","--source",str(folder/"FieldGuide")],
       python+["test_vigil_lenses.py","--field",str(folder/"FieldGuide")]+(["--tag",wheel] if wheel else []),
    ]
    failed=[]
    for cmd in commands:
        i=1 if cmd[0]=="node" else 3
        title=cmd[i]
        cmd[i]=str(TOOLS/title)
        print("\nChecking",title,flush=True)
        try:
            subprocess.run(cmd,check=True,timeout=600,cwd=ROOT,env={**os.environ,"PYTHONIOENCODING":"utf8","OPENBLAS_NUM_THREADS":"1"})
        except (OSError,subprocess.CalledProcessError,subprocess.TimeoutExpired) as err:
            failed.append(title)
            print("Error running",title,err,flush=True)
    if failed: raise SystemExit("See above for "+", ".join(failed))
    print("PASS all",len(commands),"offline guide checks",flush=True)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder",type=Path)
    parser.add_argument("--images-only",action="store_true")
    parser.add_argument("--wheel-tag")
    args=parser.parse_args()
    folder=args.folder.resolve(strict=True)
    assets(folder)
    if not args.images_only:
        run(folder,args.wheel_tag)


if __name__=="__main__":
    main()
