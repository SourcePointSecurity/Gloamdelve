"""Pack 193 real, single-encounter Windows captures and verify the offline gallery.

Run once per changed set after the Development game tours. Ordinary releases
only use the archived art. Every frame stays at its native size.
    python -B Tools/release/encounters.py --bosses VigilBosses1 VigilBosses2 DeepBosses3 DeepBosses4
    python -B Tools/release/encounters.py --foes Pack42Encounters
    python -B Tools/release/encounters.py --target Saved/GuidePreview
"""
import argparse
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import shutil
import sys

from PIL import Image

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE.parent))
from release.bestiary import catalogue

ROOT=HERE.parents[1]
STORE=ROOT/"Docs"/"Encounters"


def trial(tag):
    if not re.fullmatch(r"[\w-]+",tag): raise ValueError("Use a test label")
    return ROOT/"Saved"/("QA_"+tag)/"Saved"/"Tour"


def export(job, boss, close=False):
    tags={x["id"]:x for x in catalogue(True)["entries"] if x["boss"]==boss}
    if set(job)!=set(tags): raise ValueError("Incomplete test set")
    dest=STORE.parent/"Portraits" if close else STORE
    dest.mkdir(exist_ok=True)
    rows={}
    for n,(key,(source,attack)) in enumerate(job.items(),1):
        record=tags[key]
        if boss and "signature" in record and attack!=record["signature"].replace(" ",""):
            raise ValueError(f"Different signature {key} {attack}")
        file=dest/(key+".webp")
        with Image.open(source) as im:
            im.load()
            if im.size!=(1920,1080) or im.mode not in ("RGB","RGBA"):
                raise ValueError(str(source))
            temp=file.with_suffix(".tmp")
            im.convert("RGB").save(temp,format="WEBP",method=4,quality=94)
            os.replace(temp,file)
        rows[key]={"attack":attack,"sha256":sha256(file.read_bytes()).hexdigest()}
        if n%20==0: print("Archived",n,"of",len(tags),flush=True)
    output=dest/("bosses.json" if boss else "foes.json")
    temp=output.with_suffix(".tmp")
    temp.write_bytes((json.dumps(rows,sort_keys=True,indent=1)+"\n").encode("utf8"))
    os.replace(temp,output)
    print("Archived",len(tags),"boss attacks" if boss else "enemy portraits")


def bosses(tags):
    from gate_tours import split_fights
    job={}
    for group,label in zip(("original","deep","1","2"),tags):
        for boss,section in split_fights(group,group.isdigit()).items():
            attack=re.search(r"^Gloam\.BossMove (\w+)$",section,re.M)[1]
            shot=re.findall(r"^shot (\w+)$",section,re.M)[1]
            if not shot.endswith("_"+attack): raise ValueError(f"Unexpected attack frame {shot}")
            job[boss]=(trial(label)/(shot+".png"),attack)
    export(job,True)


def foes(tag,close=False,surface=None):
    from pack_tours import ALL
    src=trial(tag)
    report=(ROOT/"Saved"/(tag+".log")).read_text(encoding="utf8",errors="replace")
    if re.findall(r"FOE CHECK OK (\w+),",report)!=ALL or report.count("TOUR ends with 0")!=1:
        raise ValueError("Check the encounters tour first")
    if close:
        if re.findall(r"PORTRAIT (\w+) eye",report)!=ALL: raise ValueError("Missing camera frames")
    key="close" if close else "encounter"
    jobs={kind:(src/f"{key}_{kind}.png","") for kind in ALL}
    if surface:
        label,shot=surface
        if not close or shot not in {"close_EelFirst","close_EelSecond","close_EelThird"}:raise ValueError("Use an eel portrait")
        proof=(ROOT/"Saved"/(label+".log")).read_text(encoding="utf8",errors="replace")
        poses=re.findall(r"PORTRAIT GutterEel eye .*",proof)
        idx=["close_EelFirst","close_EelSecond","close_EelThird"].index(shot)
        if len(poses)!=3 or "X=34.000 Y=34.000" in poses[idx] or "TOUR ends with 0" not in proof:
            raise ValueError("No surfaced body on this frame")
        jobs["GutterEel"]=(trial(label)/(shot+".png"),"surfaced")
    if close and not surface and re.search(r"PORTRAIT GutterEel eye .*X=34.000 Y=34.000",report):
        raise ValueError("Photographed before surfacing. Use --surface")
    export(jobs,False,close)


def install(where):
    output=where/"Encounters"
    if output.resolve()==STORE.resolve(): raise ValueError("Keep the archive separate")
    output.mkdir(parents=True,exist_ok=True)
    seen=set()
    entries=catalogue(True)["entries"]
    for boss in (True,False):
        rows=json.loads((STORE/("bosses.json" if boss else "foes.json")).read_text(encoding="utf8"))
        if set(rows)!={e["id"] for e in entries if e["boss"]==boss}: raise ValueError("Encounter membership differs")
        for key,meta in rows.items():
            src=STORE/(key+".webp")
            out=output/src.name
            shutil.copyfile(src,out)
            digest=sha256(out.read_bytes()).hexdigest()
            if digest!=meta["sha256"] or digest in seen: raise ValueError(f"Changed or repeated capture {key}")
            seen.add(digest)
            with Image.open(out) as im:
                im.load()
                if im.size!=(1920,1080) or im.format!="WEBP": raise ValueError(str(out))
    if len(seen)!=193: raise ValueError("Expected 193 unique encounters")
    print("PASS 96 boss attacks and 97 enemy captures, all unique at 1920 x 1080")
    # Only use the alternate camera after an approved full portrait session.
    extra=STORE.parent/"Portraits"
    if (extra/"foes.json").exists():
        library=json.loads((extra/"foes.json").read_text(encoding="utf8"))
        if set(library)!={e["id"] for e in entries if not e["boss"]}: raise ValueError("Expected one portrait per creature")
        dest=where/"Portraits"
        if dest.resolve()==extra.resolve(): raise ValueError("Archive is the source")
        dest.mkdir(exist_ok=True)
        for key,meta in library.items():
            out=dest/(key+".webp")
            shutil.copyfile(extra/out.name,out)
            check=sha256(out.read_bytes()).hexdigest()
            if check!=meta["sha256"] or check in seen: raise ValueError(f"Bad portrait {key}")
            seen.add(check)
            with Image.open(out) as im:
                im.load()
                if im.size!=(1920,1080) or im.format!="WEBP": raise ValueError(str(out))
        print("PASS 97 extra full-resolution close-ups")


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--target",type=Path)
    p.add_argument("--bosses",nargs=4)
    p.add_argument("--foes")
    p.add_argument("--closeups")
    p.add_argument("--surface",nargs=2,metavar=("TAG","FRAME"))
    a=p.parse_args()
    if a.bosses: bosses(a.bosses)
    if a.foes: foes(a.foes)
    if a.closeups: foes(a.closeups,True,a.surface)
    if a.target: install(a.target)
    if not any((a.foes,a.target,a.bosses,a.closeups)): p.error("Use an export or target")
