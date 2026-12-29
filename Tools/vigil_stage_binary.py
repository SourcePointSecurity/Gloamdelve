"""Make a separate code-only Development playtest from a successful Windows cook.

Only for changes to native C++ without serialized asset or reflected layout
changes. Shipping always goes through a fresh BuildCookRun. This tool never edits
the earlier stage. It shares the large packaged content containers read-only.

python -B Tools/vigil_stage_binary.py Dev01 Dev02
"""
from pathlib import Path
from argparse import ArgumentParser
import os
import re
from shutil import copy2

ROOT=Path(__file__).resolve().parents[1]
STAGE=ROOT/"Saved"
PROGRAM=Path("Gloamdelve/Binaries/Win64/Gloamdelve.exe")
PACKS=Path("Gloamdelve/Content/Paks")


def stage(name):
    if not re.fullmatch(r"[A-Za-z0-9_-]+",name):raise ValueError("Use a simple staging tag")
    result=STAGE/("VigilStage_"+name)/"Windows"
    if not result.resolve().is_relative_to(STAGE.resolve()):raise ValueError("Outside test area")
    return result


def main():
    p=ArgumentParser(description=__doc__)
    p.add_argument("base")
    p.add_argument("destination")
    args=p.parse_args()
    base,out=stage(args.base),stage(args.destination)
    binary=ROOT/"Binaries/Win64/Gloamdelve.exe"
    if not (base/PROGRAM).is_file() or not binary.is_file() or not (base/"Gloamdelve.exe").is_file():
        raise ValueError("Expected Development game binary, stage and launcher")
    if out.parent.exists():raise FileExistsError(out.parent)
    if binary.stat().st_mtime_ns<=(base/PROGRAM).stat().st_mtime_ns:raise ValueError("Build a new Development binary first")
    if not list((base/PACKS).glob("*.utoc")):raise ValueError("Missing containers")
    content_time=max(f.stat().st_mtime_ns for f in (base/PACKS).glob("*.utoc"))
    stale=[f for directory in ("Content","Config","Plugins") for f in (ROOT/directory).rglob("*")
           if f.is_file() and f.suffix.lower() in {".umap",".uasset",".ini",".usf",".ush",".locres",".txt",".bmp"}
           and f.stat().st_mtime_ns>content_time]
    if stale:raise ValueError(f"Content changed after cook. Rebuild normally. {stale[:4]}")
    files,shared=0,0
    for origin in base.rglob("*"):
        if not origin.is_file():continue
        rel=origin.relative_to(base)
        if "Saved" in rel.parts:continue
        if not origin.resolve().is_relative_to(base.resolve()):raise ValueError(rel)
        dest=out/rel
        dest.parent.mkdir(parents=True,exist_ok=True)
        if rel.parent==PACKS and origin.suffix in {".ucas",".utoc",".pak"}:
            os.link(origin,dest)
            shared+=origin.stat().st_size
        else:
            copy2(binary if rel==PROGRAM else origin,dest)
        files+=1
    print(out,files,"files,",round(shared/1e9,2),"GB shared in immutable containers")


if __name__=="__main__":main()
