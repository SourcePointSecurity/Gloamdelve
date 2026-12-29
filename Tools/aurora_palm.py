
"""Finish finger and wrist direction with the expansion weapons attached.

Run on the frames exported by the contact pass. Preserve body and foot tracks.
"""
import argparse
import csv
import shutil
import sys
sys.dont_write_bytecode=True
from aurora_poise import (ROOT, FBX, READER, OFFSETS, ARMS, values, starters, channels, parse,
    rig, weapon_vertices, global_pose, evaluate, steps, length, unit, turn, transform, tr, dot,
    swivel, spread, shoulder, smooth, tool_profile, arms, body, solve_rigid, patch_arm, match_neutral)
from aurora_contact_audit import bend
import numpy as np

BEFORE=ROOT/"Saved"/"aurora_grip_prior"
TEST=ROOT/"Saved"/"aurora_grip_stage"
PLAN=ROOT/"Saved"/"aurora_grip_plan.csv"

def align(order,loc,rot,side,hands,cap=66.):
    idx=order.index("hand_"+side)
    pivot,axes=hands["hand_"+side]
    hand=rot[idx].copy()
    fore=unit(loc[idx])
    angles=bend(order,loc,rot,side,hands)
    if max(angles)<83.:return
    for i in range(5):
        ahead=hand@axes[:,0]
        ang=np.arccos(np.clip(dot(fore,ahead),-1.,1.))
        excess=np.maximum(0,ang-np.deg2rad(cap-4))
        if max(excess)<np.deg2rad(3):break
        ax=unit(np.cross(ahead,fore))
        correction=smooth(ax*excess[:,None],max(.5,1.8-i*.45))
        hand=turn(unit(correction),length(correction))@hand
    # Keep the hand trajectory continuous near a fully flexed wrist.
    for _ in range(3):
        new=spread(hand,[0,len(hand)-1],39)
        if new is None:break
        hand=new
    roll=swivel(hand@tr(rot[idx]),fore)
    for f,k in enumerate(("lowerarm_twist_01_","lowerarm_twist_02_")):
        tid=order.index(k+side)
        rolled=turn(fore,roll*(.68 if f==0 else .34))@rot[tid]
        new=spread(rolled,[0,len(rolled)-1],39)
        rot[tid]=new if new is not None else rolled
    rot[idx]=hand



def anchored(order,loc,rot,side,hands):
    """Keep both points on a shaft fixed. Only twist about the haft and
    swing the elbow around the reach axis. Select a continuous path through
    the admissible solutions where either joint approaches full flexion.
    """
    idx=[order.index(b+"_"+side)for b in ARMS]
    U,L,H,T1,T2=rot[idx]
    old=rot[idx].copy()
    _,e,w,*_=loc[idx]
    pivot,axes=hands["hand_"+side]
    x,thumb=axes[:,0],axes[:,2]
    F=U@L
    hand=F@H
    wrist=transform(U,e)+transform(F,w)
    grip=wrist+transform(hand,pivot)
    base=bend(order,loc,rot,side,hands)
    if max(base)<85.:return
    length_n=len(w)
    flags=np.zeros(length_n,bool)
    for j in np.flatnonzero(base>80.):
        flags[max(1,j-9):min(length_n-1,j+10)]=True
    fine=np.deg2rad(np.arange(-155.,156.,10.))
    rolls=np.sort(np.r_[0.,fine])
    swings=np.deg2rad(np.arange(-45.,46.,15.))
    roll=turn(thumb,rolls)
    orig=np.stack([U,L,H],axis=1)
    results=orig.copy()
    def candidates(i):
        if not flags[i]:
            return orig[i:i+1],np.zeros(1)
        tip=hand[i]@roll
        goal=grip[i]-transform(tip,pivot)
        a,b=length(e[i]),length(w[i])
        keep=(length(goal)>=abs(a-b)+1.)&(length(goal)<=(a+b)*.9985+.0001)
        keep[len(rolls)//2]=True
        goal,tip=goal[keep],tip[keep]
        upper,fore=shoulder(U[i],F[i],e[i],w[i],wrist[i],goal)
        arc=turn(unit(goal)[:,None],swings)
        upper,fore=arc@upper[:,None],arc@fore[:,None]
        opts=np.stack([upper,tr(upper)@fore,tr(fore)@tip[:,None]],axis=2).reshape(-1,3,3,3)
        angle=np.arccos(np.clip(dot(opts[:,2]@x,unit(w[i])),-1.,1.))
        bias=np.sum((3-np.sum(opts*orig[i],axis=(2,3)))*.5,axis=1)
        cost=.018*bias+8.*np.maximum(0,angle-np.deg2rad(67.))**2
        active=np.argsort(cost)[:110]
        return opts[active],cost[active]
    start=np.flatnonzero(flags&~np.roll(flags,1))
    stop=np.flatnonzero(flags&~np.roll(flags,-1))
    for a,b in zip(start,stop):
        past=results[a-1:a]
        score=np.zeros(1)
        history=[]
        for i in range(a,b+2):
            opts,cost=candidates(i)
            prev=past.reshape(len(past),3,9).transpose(1,0,2)
            nxt=opts.reshape(len(opts),3,9).transpose(1,0,2)
            dist=(3-prev@tr(nxt))*.5
            penalty=np.sum(dist+140.*np.maximum(dist-.15,0.)**2,axis=0)+score[:,None]
            pick=np.argmin(penalty,axis=0)
            score=penalty[pick,np.arange(len(opts))]+cost
            history.append((i,opts,pick))
            past=opts
        j=0
        for i,opts,pick in history[::-1]:
            results[i]=opts[j]
            j=pick[j]
    roll=swivel(results[:,2]@tr(old[2]),unit(w))
    for f,k in enumerate((T1,T2)):
        rolled=turn(unit(w),roll*(.68 if f==0 else .34))@k
        n=spread(rolled,[0,len(rolled)-1],42)
        rot[idx[3+f]]=n if n is not None else rolled
    rot[idx[:3]]=np.swapaxes(results,0,1)

def fit(order,parent,t,loc,old,hands,rest,part,kind,variant):
    rot=old.copy()
    sides="lr" if kind==3 else "l"
    for side in sides:
        if kind==1:continue
        align(order,loc,rot,side,hands)
    if kind==3:
        shape=tool_profile(part+OFFSETS[kind],kind)
        w=global_pose(order,parent,loc,rot)
        guts=body(w,rest)
        for side in "lr":
            main=arms(w,hands,side)
            goal=solve_rigid(main,None,shape,guts,side,variant)
            if goal:patch_arm(side,*goal[0],order,loc,rot,w,rest,hands,parent)
    if kind in (0,1,4):anchored(order,loc,rot,'r',hands)
    if kind==1:anchored(order,loc,rot,'l',hands)
    return rot

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("names",nargs="*")
    ap.add_argument("--variant",type=int,default=0,choices=range(5))
    ap.add_argument("--save",action="store_true")
    ap.add_argument("--all",action="store_true")
    ap.add_argument("--snapshot",action="store_true",help="Preserve the first fitted pass")
    ap.add_argument("--seams",action="store_true",help="Join each move to the ready pose")
    args=ap.parse_args()
    hands,rest=rig(READER)
    heroes=values("HeroClass")
    cast=dict(zip(heroes,starters()))
    listing=[name for group in ("aurora","vigil")for name in (FBX/(group+"_clips.txt")).read_text().split()]
    if args.snapshot:
        BEFORE.mkdir(exist_ok=True)
        for name in listing:
            path=BEFORE/(name+".fbx")
            if not path.exists():shutil.copy2(FBX/path.name,path)
    if not BEFORE.exists():ap.error("Run --snapshot to preserve the fitted source before this pass.")
    rows=[]
    if args.seams and not args.save:ap.error("Use --save when matching seams.")
    for hero in heroes:
        kind=heroes.index(hero)%5 if hero!="Gravebinder" else 0
        if args.names and not any(k==hero or k==str(kind)for k in args.names):continue
        part=weapon_vertices(cast[hero],READER)
        for name in listing:
            if name.split("_")[2]!=hero:continue
            order,parent,t,loc,old=channels(*parse(BEFORE/(name+".fbx"),READER))
            worst=lambda r:max(float(bend(order,loc,r,s,hands).max()) for s in "lr")
            report=evaluate(name,order,parent,t,loc,old,hands,rest,part,kind)
            before=worst(old)
            rot=fit(order,parent,t,loc,old,hands,rest,part,kind,args.variant)
            updated=evaluate(name,order,parent,t,loc,rot,hands,rest,part,kind)
            delta=np.array([steps(m)for m in rot])
            j,k=np.unravel_index(delta.argmax(),delta.shape)
            changed=np.max(np.abs(rot-old))>.0001
            row=dict(updated,max_angle=round(float(delta.max()),2),joint=order[j],joint_frame=int(k),
                changed=changed,old_inside=report["inside"],old_floor=report["tool_floor"],old_offhand=report["offhand"])
            rows.append(row)
            after=worst(rot)
            if args.all or after>90. or row["inside"]>0 or delta.max()>55 or row["tool_floor"]<0:
                print(name[8:],"bend",round(before,1),round(after,1),"body",row["inside"],"peak",row["joint"],row["max_angle"],"floor",row["tool_floor"],flush=True)
            if args.save:
                TEST.mkdir(exist_ok=True)
                np.savez_compressed(TEST/(name+".npz"),names=order,rotation=rot,offset=loc)
    if args.save and args.names and PLAN.is_file():
        before={x["clip"]:x for x in csv.DictReader(PLAN.open())}
        before.update({x["clip"]:x for x in rows})
        rows=list(before.values())
    if args.seams:
        assert len(rows)==240
        match_neutral(rows,READER,work=TEST,source=BEFORE,fitted=True)
    report=PLAN if args.save and len(rows)==240 else ROOT/"Saved/aurora_palm_trial.csv"
    with report.open("w",newline="")as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]))
        w.writeheader()
        w.writerows(rows)
    print("Updated",sum(str(r["changed"])=="True"for r in rows),"of",len(rows),flush=True)

if __name__=="__main__":
    main()
