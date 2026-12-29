"""Audit the staged contact pass and optionally publish its verified FBX clips.

The first Blender pass lives in Saved/aurora_before_clearance. No current
clip is replaced unless all 240 are present, all curves agree with the fitted
matrices, every action joins its own stance, and all contact probes pass.
"""
from pathlib import Path
import argparse
import csv
import hashlib
import shutil
import sys
sys.dont_write_bytecode=True
from aurora_rig_audit import (FBX,ROOT,READER,channels,parse,angle,reexport_error,need,values,starters)
from aurora_contact_audit import evaluate,rig,weapon_vertices
import numpy as np

SAVED=ROOT/"Saved"
BASE=SAVED/"aurora_before_clearance"
STAGE=SAVED/"aurora_finished_clips"
CACHE=SAVED/"aurora_pose_cache"

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def check(args):
    groups={label:(FBX/f"{label}_clips.txt").read_text().split() for label in ("vigil","aurora")}
    plan_file=SAVED/("aurora_grip_plan.csv" if args.grip else "aurora_pose_plan.csv")
    stage=SAVED/"aurora_grip_clips" if args.grip else STAGE
    cache=SAVED/"aurora_grip_stage" if args.grip else CACHE
    base=SAVED/"aurora_grip_prior" if args.grip else BASE
    plan={r["clip"]:r for r in csv.DictReader(plan_file.open())}
    need(set(plan)==set(groups["vigil"]+groups["aurora"]),"Incomplete plan")
    changed={n for n,r in plan.items() if r["changed"]=="True"}
    heroes=values("HeroClass")
    roster=dict(zip(heroes,starters()))
    hands,rest=rig(args.reader)
    gear={}
    neutral={}
    samples=[]
    touched=[]
    pending=[]
    faults=[]
    for n in groups["vigil"]+groups["aurora"]:
        source=stage if n in changed else FBX
        path=source/(n+".fbx")
        if not path.is_file():
            pending.append(n)
            continue
        hero=n.split("_")[2]
        if args.heroes and hero not in args.heroes:continue
        kind=heroes.index(hero)%5 if hero!="Gravebinder" else 0
        if hero not in gear: gear[hero]=weapon_vertices(roster[hero],args.reader,fitted=args.grip)
        try:
            order,parent,t,loc,rot=channels(*parse(path,args.reader))
            if n in changed:
                with np.load(cache/(n+".npz"),allow_pickle=False) as data:
                    need(order==data["names"].tolist(),"Skeleton differs")
                    need(np.max(np.abs(loc-data["offset"]))<.001,"Translation differs")
                    need(reexport_error(rot,data["rotation"])<.01,"Rotation differs")
                original=base/path.name
                need(original.is_file() and digest(FBX/path.name) in (digest(original),digest(path)),
                     "Current FBX differs from the preserved source and this pass")
                touched.append(path)
            turn=float(angle(rot[:,1:],rot[:,:-1]).max())
            need(turn<60.,f"Fast joint {turn:.2f} degrees")
            if n.endswith("_Stance"):
                neutral[hero]=loc[:,0],rot[:,0]
            if hero in neutral:
                at,aim=neutral[hero]
                endpoints=np.abs(loc[:,[0,-1]]-at[:,None])
                angle_ends=reexport_error(rot[:,[0,-1]],aim[:,None])
                need(endpoints.max()<.05 and angle_ends<.2,"Pose seam")
            elif not args.partial: raise ValueError("No shared stance")
            row=evaluate(n,order,parent,t,loc,rot,hands,rest,gear[hero],kind)
            row["peak_degrees"]=round(turn,4)
            if args.grip:
                flexion=row["wrist_degrees"]
                need(flexion<100.,f"Wrist fold {flexion:.2f} degrees")
            for field,limit in [("inside",0.),("both_off",.65),("sole_step",.75),("offhand",.1)]:
                need(row[field]<=limit,f"{field} {row[field]} cm")
            need(min(row["tool_floor"],row["lowest_sole"])>=0.,"Floor crossing")
            samples.append(row)
        except Exception as error:
            faults.append(f"{n}: {error!r}")
    print(f"{len(samples)} clips and {sum(x['frames'] for x in samples)} sampled frames verified. {len(touched)} updated.")
    if pending: print(len(pending),"staged clips missing")
    for message in faults[:18]:print(message)
    if faults or (pending and not args.partial):return 1
    if not args.heroes and not args.partial:
        need(len(touched)==len(changed) and len(samples)==240,"Incomplete audit")
        with (SAVED/("aurora_grip_verified.csv" if args.grip else "aurora_fitted_verified.csv")).open("w",newline="") as f:
            out=csv.DictWriter(f,fieldnames=list(samples[0]))
            out.writeheader()
            out.writerows(samples)
        print("Worst measured clearances in cm")
        for field in ("inside","both_off","sole_step","offhand","tool_floor","lowest_sole"):
            extreme=min if field in ("lowest_sole","tool_floor") else max
            print(field,extreme(x[field] for x in samples))
        print("Maximum joint rotation",max(x["peak_degrees"]for x in samples),"degrees per frame")
        if args.grip: print("Maximum wrist angle",max(x["wrist_degrees"] for x in samples),"degrees")
        if args.publish:
            for entry in touched:
                dest=FBX/entry.name
                if digest(dest)!=digest(entry):
                    temp=dest.with_suffix(".working")
                    shutil.copy2(entry,temp)
                    need(digest(temp)==digest(entry),"Copy mismatch")
                    temp.replace(dest)
            (SAVED/("aurora_grip_fitted.txt" if args.grip else "aurora_fitted.txt")).write_text("".join(x.stem+"\n" for x in touched))
            prior=set((SAVED/"vigil_motion_repaired.txt").read_text().split()) if (SAVED/"vigil_motion_repaired.txt").exists() else set()
            for group,all_names in groups.items():
                refreshed=[n for n in all_names if n in changed or (not args.grip and n in prior)]
                target=SAVED/(group+("_clips_grip.txt" if args.grip else "_clips_final.txt"))
                target.write_text(",".join(refreshed))
                print(len(refreshed),group,"imports at",target)
    return 0

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("heroes",nargs="*")
    parser.add_argument("--reader",type=Path,default=READER)
    parser.add_argument("--publish",action="store_true")
    parser.add_argument("--grip",action="store_true",help="Audit the final wrist and socket pass")
    parser.add_argument("--partial",action="store_true")
    options=parser.parse_args()
    if options.publish and (options.partial or options.heroes): parser.error("Publish needs a full audit")
    sys.exit(check(options))
