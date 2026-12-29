"""Bake the fitted hero-only fallback moves at the authored 60 Hz."""
from pathlib import Path
import argparse
import csv
import sys
sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
sys.path[:0]=[str(HERE),str(HERE.parent)]
import numpy as np
import kit_people as K
import make_people
from aurora_finish import sampler,same
from aurora_rig_audit import ROOT

def main():
    options=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("names",nargs="*")
    config=ap.parse_args(options)
    clips=ROOT/"Saved/aurora_regrip_clips"
    cache=ROOT/"Saved/aurora_regrip_cache"
    plan=ROOT/"Saved/aurora_regrip_plan.csv"
    clips.mkdir(exist_ok=True)
    with plan.open() as rows:sequence=[row["clip"] for row in csv.DictReader(rows)]
    assert len(sequence)==len(set(sequence))>0
    rig=make_people.bare_rig()
    poser=K.Poser(rig)
    for i,clip in enumerate(sequence):
        if config.names and clip not in config.names:continue
        assert clip.startswith("A_Grip_") and clip.isidentifier()
        with np.load(cache/(clip+".npz"),allow_pickle=False) as data:
            order=data["names"].tolist()
            off=data["offset"]
            rot=data["rotation"]
        assert set(rig.standard)==set(order)-{"root"}
        path=clips/(clip+".fbx")
        if path.exists() and same(path,order,off,rot):continue
        move=K.Move(clip,(off.shape[1]-1)/60.,{},[(0,{})],loop=clip.endswith(("_Spin","_Crank")))
        move.pose=sampler(order,off,rot)
        move.bake(poser,fps=60,folder=str(clips))
        assert same(path,order,off,rot),clip
        K.say(f"Hero grips {i+1}/{len(sequence)} {clip}")
    K.say("Fitted fallback export complete")

if __name__=="__main__":main()
