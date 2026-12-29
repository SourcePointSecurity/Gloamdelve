"""Refit the legacy hero gestures, keeping game events and original clips intact.

python -B Tools/aurora_regrip.py --fit --variants
python Tools/blender_gate.py -- --python-exit-code 7 -P Tools/blender/aurora_regrip_export.py
python -B Tools/aurora_regrip.py --check --publish

The fit uses the actual held mesh vertices. Contact volumes are conservative
inside the head, cuirass and hips. These local checks complement live tests
of the upper-body mix, scenery and attachments in aurora_crossgrip.
"""
import argparse
import csv
from functools import lru_cache
import shutil
import sys
sys.dont_write_bytecode=True
from aurora_poise import (ROOT,FBX,READER,OFFSETS,values,starters,channels,parse,
    rig,weapon_vertices,global_pose,evaluate,steps,length,transform,tr,
    tool_profile,arms,body,solve_rigid,patch_arm,ARMS,free_arm,stride,spread,shoulder)
from aurora_palm import anchored,align
from aurora_rig_audit import reexport_error,UI
import aurora_contact_audit as audit
import numpy as np

STAGE=ROOT/"Saved/aurora_regrip_clips"
CACHE=ROOT/"Saved/aurora_regrip_cache"
MANIFEST=FBX/"aurora_regrip_clips.txt"
GROUPS={
    "Staff":("Staff","CastBoth CastOneB Slam SwingA"),
    "Maul":("Maul","SwingA SwingB SwingC Slam Spin Throw Cheer"),
    "Bow":("Bow","Place Throw Cheer"),
    "Knives":("Knife","Blink Cross Fan Hush Cheer"),
    "Tool":("Key","Build Shoot Swing Crank"),
    "Spear":("Spear","Throw Thrust"),
    "Gun":("Gun","Shoot Up"),
}
CLIPS={f"A_Grip_{prefix}_{action}":(group,f"A_{prefix}_{action}")
       for group,(prefix,acts) in GROUPS.items() for action in acts.split()}
READER_GROUPS=["Staff","Maul","Bow","Knives","Tool"]

@lru_cache(None)
def profile(group):
    pegs=[]
    kind=READER_GROUPS.index(group) if group in READER_GROUPS else 4
    if group in READER_GROUPS:
        for i,hero in enumerate(values("HeroClass")):
            if (0 if hero=="Gravebinder" else i%5)!=kind:continue
            pegs.append(weapon_vertices(starters()[i],READER))
    else:
        # Forward on firearms is the palm's X, unlike the other long weapons.
        extra={"Spear":[("BoatPike",(0,0,0)),("HeronLance",(0,0,0))],
               "Gun":[("HarpoonGun",(30,0,9)),("RivetGun",(12.5,0,8)),
                      ("TwinCrossbow",(26,0,8))]}
        for gear,delta in extra[group]:
            archived=group=="Spear"
            try:
                if archived:audit.UI=ROOT/"Ahead/V6/arms/Art/Arms6"
                mesh=weapon_vertices(gear+("_Wondrous_HD" if archived else ""),READER,fitted=False)
            finally:audit.UI=UI
            pegs.append(mesh+(np.array(delta)-OFFSETS[kind]))
    # Keep exterior samples along long handles, even when only the two
    # endpoints have vertices. Pool the fitted samples in socket space.
    union=np.concatenate(pegs)
    _,keep=np.unique(np.rint(union/1.7),axis=0,return_index=True)
    return kind,union[keep]

def gun_adjust(order,parent,t,loc,old,hands,rest,variant):
    world=global_pose(order,parent,loc,old)
    r=old.copy()
    right=arms(world,hands,"r")
    # Seat the stock against the shoulder, clear of the breastplate.
    # Lead with both arms and keep the original barrel aim.
    raised=np.clip((right[0][:,1]-106)/16.,0,1)
    weight=raised*raised*(3-2*raised)
    delta=np.array([(-6.5,0.,4.),(-7.,0.,6.),(-8.,0.,6.5),(-9.,0.,7.),(-12.,0.,11.)][variant])
    pitch=np.tile(np.eye(3),(len(t),1,1))
    for side in ("r","l"):
        wrist=arms(world,hands,side)[2]
        patch_arm(side,wrist+weight[:,None]*delta,pitch,order,loc,r,world,rest,hands,parent)
    return r

def plant(order,parent,loc,old,rest):
    loc,r=stride(order,parent,loc,old,rest)
    w=global_pose(order,parent,loc,r)
    for side in "lr":
        ankle,axis=w("foot_"+side)
        ref,frame=rest("foot_"+side)
        shoe=ref[0].copy()
        shoe[1]=.5
        shoe[2]-=5
        heel=ankle+axis@(frame[0].T@(shoe-ref[0]))
        sole=np.stack((heel,w("ball_"+side)[0]),axis=1)
        # Fit a horizontal correction curve for each planted interval.
        # Heel-toe rocking is allowed while the heel is in the air.
        speed=np.diff(sole[...,::2],axis=0)
        weight=np.clip((1.6-np.maximum(sole[1:,:,1],sole[:-1,:,1]))/.35,0.,1.)
        if np.max(weight*length(speed))<.58:continue
        n=len(sole)
        velocity=np.diff(np.eye(n),axis=0)
        accel=np.diff(velocity,axis=0)
        penalty=np.eye(n)*.008
        penalty[[0,-1],[0,-1]]=10000.
        objective=penalty+velocity.T@(weight.sum(axis=1)[:,None]*velocity)+accel.T@accel*.28
        shift=np.zeros((n,3))
        shift[:,::2]=np.linalg.solve(objective,-velocity.T@(weight[:,:,None]*speed).sum(axis=1))
        shift[[0,-1]]=0.
        ids=[order.index(joint+"_"+side) for joint in ("thigh","calf","foot")]
        U,L,F=r[ids]
        _,e,k=loc[ids]
        pos=transform(U,e)+transform(U@L,k)
        target=pos+transform(tr(w(parent["thigh_"+side])[1]),shift)
        up,lo=shoulder(U,U@L,e,k,pos,target)
        r[ids]=[up,tr(up)@lo,tr(lo)@U@L@F]
        r[ids,0]=old[ids,0]
        r[ids,-1]=old[ids,-1]
    return loc,r

def maul_arc(lead,brace,variant):
    """Guide the end-over-end hammer through vertical instead of flipping
    156 degrees during a single key. Preserve the two original contact points."""
    from scipy.spatial.transform import Rotation,Slerp
    grip,basis,wrist,shoulder,reach=lead
    off,palm,other,elbow,span=brace
    start,stop=(19,29)
    pivot=(23.5,24.,23.,22.5,24.25)[variant]
    idx=np.arange(start,stop+1)
    target=grip[idx].copy()
    # Lift the hands away from the chin at the back of the arc. The trail
    # hand can travel an extra 31 cm behind this point at full extension.
    falloff=np.sin(np.pi*(idx-start)/(stop-start))**2
    target[:,2]+=falloff*(19.-variant*.9)
    target[:,0]-=falloff*(6.-variant)
    target[:,1]+=falloff*3.
    guide=Rotation.from_euler("y", -12.+variant*5.,degrees=True).as_matrix() @ np.array([[1.,0.,0.],[0.,0.,1.],[0.,-1.,0.]])
    curve=Slerp([start,pivot,stop],Rotation.from_matrix(np.stack([basis[start],guide,basis[stop]])))
    heading=curve(idx).as_matrix()
    # Use a common rigid rotation for both palms and the weapon.
    change=heading@tr(basis[idx])
    new_grip=grip.copy()
    new_grip[idx]=target
    new_off=off.copy()
    new_off[idx]=target-31.*heading[:,:,2]
    def adjusted(hand,new):
        point,b,hook,org,total=hand
        out=b.copy()
        out[idx]=change@b[idx]
        arm=hook.copy()
        arm[idx]=new[idx]+transform(change,hook[idx]-point[idx])
        return new,out,arm,org,total
    full=np.tile(np.eye(3),(len(grip),1,1))
    full[idx]=change
    return adjusted(lead,new_grip),adjusted(brace,new_off),full

def fit(name,group,base,hands,rest,kind,part,variant):
    order,parent,t,loc,old=base
    r=old.copy()
    world=global_pose(order,parent,loc,r)
    if group=="Gun":
        r=gun_adjust(*base,hands,rest,variant)
    else:
        shape=tool_profile(part+OFFSETS[kind],kind)
        guts=body(world,rest)
        # The off-hand opens to throw or salute. Do not lock it to the shaft.
        coupled=group=="Maul" and not name.endswith(("_Throw","_Cheer"))
        for side in ("l" if group=="Bow" else "rl" if group=="Knives" else "r"):
            lead=arms(world,hands,side)
            support=arms(world,hands,"l") if coupled else None
            spin=np.eye(3)
            if name=="A_Grip_Maul_SwingC":
                lead,support,spin=maul_arc(lead,support,variant)
            goal=solve_rigid(lead,support,shape,guts,side,variant)
            if goal:
                patch_arm(side,goal[0][0],goal[0][1]@spin,order,loc,r,world,rest,hands,parent)
                if support:
                    patch_arm("l",goal[1][0],goal[1][1]@spin,order,loc,r,world,rest,hands,parent)
        active="lr" if coupled or group=="Knives" else "l" if group=="Bow" else "r"
        for side in "lr":
            if side in active:
                anchored(order,loc,r,side,hands)
                continue
            goal=free_arm(arms(world,hands,side))
            if goal:patch_arm(side,*goal,order,loc,r,world,rest,hands,parent)
            align(order,loc,r,side,hands)
            for joint in ARMS:
                idx=order.index(joint+"_"+side)
                for _ in range(3):
                    fixed=spread(r[idx],[0,len(t)-1],40.)
                    if fixed is None:break
                    r[idx]=fixed
            align(order,loc,r,side,hands,cap=76.)
    if group=="Bow":
        # Clear the inner string even when a broad riser twists at release.
        # Shift the entire left arm toward the outside of the body. The
        # right hand remains free to actually toss or place the gadget.
        w=global_pose(order,parent,loc,r)
        pos=arms(w,hands,"l")[2]
        ease=np.minimum(1.,np.minimum(np.arange(len(t)),np.arange(len(t))[::-1])/10.)
        weight=ease*ease*(3.-2.*ease)
        correction=np.array([[5.,0.,2.],[7.,0.,2.],[9.,0.,2.],[8.,0.,5.],[12.,0.,4.]][variant])
        Q=np.tile(np.eye(3),(len(t),1,1))
        patch_arm("l",pos+weight[:,None]*correction,Q,order,loc,r,w,rest,hands,parent)
        if name.endswith("_Place"):anchored(order,loc,r,"l",hands)
    if group=="Gun":
        align(order,loc,r,"l",hands,cap=80.)
    # The shared loops spin or crank under a sustained button. Single hits
    # blend from and back to the original ready pose. Keep their joins exact.
    if name.endswith(("_Spin","_Crank")):
        r[:,-1]=r[:,0]
    else:
        r[:,(0,-1)]=old[:,(0,-1)]
    # Legacy rig transforms include small single-precision scale residues.
    # Project to proper rotations before Blender's quaternion conversion.
    u,s,vt=np.linalg.svd(r)
    assert np.max(np.abs(s-1))<.0005 and np.min(np.linalg.det(u@vt))>0.
    return u@vt

def metrics(name,base,hands,rest,kind,part,r):
    order,parent,t,loc,old=base
    p=evaluate(name,order,parent,t,loc,r,hands,rest,part,kind)
    speeds=np.array([steps(m) for m in r])
    j,k=np.unravel_index(speeds.argmax(),speeds.shape)
    p.update(peak=round(float(speeds.max()),2),joint=order[j],sample=int(k),
             seam=round(float(reexport_error(r[:,0],r[:,-1])),3))
    return p

def cost(m):
    return (max(0,m["inside"])*8+max(0,.35-m["tool_floor"])*7+
            max(0,m["peak"]-44.)*.3+max(0,m["wrist_degrees"]-94.)*.1+
            max(0,m["seam"]-.1))

def work(args):
    hands,rest=rig(READER)
    results=[]
    CACHE.mkdir(exist_ok=True)
    for name,(group,src) in CLIPS.items():
        if args.names and name not in args.names and group not in args.names:continue
        base=channels(*parse(FBX/(src+".fbx"),READER))
        order,parent,t,loc,old=base
        kind,part=profile(group)
        before=metrics(src,base,hands,rest,kind,part,old)
        loc,old=plant(*base[:2],loc,old,rest)
        base=(order,parent,t,loc,old)
        if args.fit:
            best=None
            for v in (range(5) if args.variants else [args.variant]):
                changed=fit(name,group,base,hands,rest,kind,part,v)
                m=metrics(name,base,hands,rest,kind,part,changed)
                if best is None or cost(m)<cost(best[0]):best=m,changed,v
                if cost(m)<.0001:break
            chosen,r,variant=best
            np.savez(CACHE/(name+".npz"),names=np.array(order),offset=loc,rotation=r,variant=variant)
        else:
            with np.load(CACHE/(name+".npz"),allow_pickle=False) as data:
                r=data["rotation"]
                variant=int(data["variant"])
            if args.check:
                names,p,f,off,new=channels(*parse(STAGE/(name+".fbx"),READER))
                assert names==order and len(f)==len(t) and np.max(abs(off-loc))<.001
                assert reexport_error(r,new)<.01
                r=new
            chosen=metrics(name,base,hands,rest,kind,part,r)
        chosen.update(old_inside=before["inside"],old_floor=before["tool_floor"],
                      old_peak=before["peak"],old_wrist=before["wrist_degrees"],variant=variant)
        results.append(chosen)
        print(name[7:],variant,*[chosen[x] for x in ("inside","tool_floor","offhand","peak","joint","wrist_degrees","seam")],flush=True)
    if not args.names:
        path=ROOT/"Saved"/("aurora_regrip_verified.csv" if args.check else "aurora_regrip_plan.csv")
        with path.open("w",newline="") as out:
            writer=csv.DictWriter(out,fieldnames=list(results[0]))
            writer.writeheader()
            writer.writerows(results)
    if args.check:
        for m in results:
            name=m["clip"]
            assert m["inside"]<1 and m["tool_floor"]>=0 and m["overlap_frames"]==0,name
            assert m["peak"]<50 and m["seam"]<.02 and m["wrist_degrees"]<98,name
            assert m["lowest_sole"]>=0 and m["sole_step"]<1.1 and m["both_off"]<=1.25,name
            if name.startswith("A_Grip_Maul") and not name.endswith(("_Throw","_Cheer")):
                assert m["offhand"]<.2,name
    if args.publish:
        assert args.check and not args.names and len(results)==len(CLIPS)
        for name in CLIPS:shutil.copy2(STAGE/(name+".fbx"),FBX/(name+".fbx"))
        MANIFEST.write_text("".join(name+"\n" for name in CLIPS),encoding="utf-8")

if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("names",nargs="*")
    ap.add_argument("--fit",action="store_true")
    ap.add_argument("--variants",action="store_true")
    ap.add_argument("--variant",type=int,choices=range(5),default=0)
    ap.add_argument("--check",action="store_true")
    ap.add_argument("--publish",action="store_true")
    work(ap.parse_args())
