"""Native FBX export of fitted, 60 Hz player clips.

Run Tools/aurora_poise.py --snapshot --save after the first Blender export.
This pass reads its fitted local transforms, bakes true Blender keyframes,
then reads back the staged FBX to confirm every matrix before publication.
The selector renderers also read the final curves directly from disk.
"""
from pathlib import Path
from types import SimpleNamespace
from copy import copy
import argparse
import csv
import sys

sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
sys.path[:0]=[str(HERE),str(HERE.parent)]
import numpy as np
from mathutils import Matrix
import kit_people as K
import make_people
from aurora_rig_audit import FBX,ROOT,READER,parse,channels,reexport_error

STAGE=ROOT/"Saved/aurora_finished_clips"
CACHE=ROOT/"Saved/aurora_pose_cache"
PLAN=ROOT/"Saved/aurora_pose_plan.csv"

def sampler(order,loc,rot):
    # FBX's outer root is the Blender armature object. Local rotations of
    # the eighty-eight bones under it are already in the rig's own space.
    joints=[(i,n) for i,n in enumerate(order) if n!="root"]
    count=loc.shape[1]-1
    full=np.broadcast_to(np.eye(4),(*rot.shape[:2],4,4)).copy()
    full[:,:,:3,:3]=rot
    full[:,:,:3,3]=loc
    viewed={}
    def select(poser,fraction,seconds):
        idx=max(0,min(count,round(fraction*count)))
        if idx not in viewed:
            viewed[idx]=SimpleNamespace(local={name:Matrix(full[i,idx].tolist()) for i,name in joints})
        return viewed[idx]
    return select

def equipped(move,fraction):
    """Pose from the same FBX sampled in Unreal, with one cloth settle pass."""
    path=FBX/(move.name+".fbx")
    if not path.is_file(): raise FileNotFoundError(f"Export {move.name} before the gallery")
    order,_,t,loc,rot=channels(*parse(path,READER))
    count=len(t)-1
    fitted=copy(move)
    fitted.seconds=count/60.
    fitted.pose=sampler(order,loc,rot)
    # drape() runs to floor(60 * when). Hit the intended sample exactly,
    # including when an event falls between two original Blender keys.
    return fitted,min(1.,(round(fraction*count)+.15)/count)

def same(path,order,off,rot):
    names,_,t,newpos,newrot=channels(*parse(path,READER))
    if order!=names or off.shape!=newpos.shape:return False
    gap=float(np.max(np.abs(newpos-off)))
    tilt=reexport_error(newrot,rot)
    if gap>.001 or tilt>.01:
        K.say(f"Mismatch {path.name}, {gap:.6f} cm, {tilt:.5f} degrees")
        return False
    return True

def main():
    args=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("heroes",nargs="*")
    ap.add_argument("--skip",action="store_true")
    ap.add_argument("--grip",action="store_true",help="Export the final palm and bowstring pass")
    config=ap.parse_args(args)
    stage=ROOT/"Saved/aurora_grip_clips" if config.grip else STAGE
    cache=ROOT/"Saved/aurora_grip_stage" if config.grip else CACHE
    plan=ROOT/"Saved/aurora_grip_plan.csv" if config.grip else PLAN
    rows=list(csv.DictReader(plan.open()))
    assert len(rows)==len(set(row["clip"]for row in rows))==240
    selected=[row for row in rows if row["changed"]=="True" and
              (not config.heroes or row["clip"].split("_")[2] in config.heroes)]
    assert selected
    stage.mkdir(exist_ok=True)
    rig=make_people.bare_rig()
    poser=K.Poser(rig)
    names=set(rig.standard)
    for i,row in enumerate(selected):
        clip=row["clip"]
        out=stage/(clip+".fbx")
        with np.load(cache/(clip+".npz"),allow_pickle=False) as f:
            order=f["names"].tolist()
            off,rot=f["offset"],f["rotation"]
        assert names==set(order)-{"root"}
        if config.skip and out.exists() and same(out,order,off,rot):continue
        move=K.Move(clip,(off.shape[1]-1)/60.,{},[(0,{})],loop=clip.endswith("_Stance"))
        move.pose=sampler(order,off,rot)
        move.bake(poser,fps=60,folder=str(stage))
        assert same(out,order,off,rot),clip
        K.say(f"Fitted {i+1}/{len(selected)} {clip}")
    K.say(f"Finished {len(selected)} native clips")

if __name__=="__main__":main()
