"""Project personal strikes onto reachable weapon and foot contacts.

Read only the 60 Hz FK from the native animations. Resolve the two grip points
as one rigid tool, then solve each arm with its own pole. Fit across the clip,
so that changing a contact spreads over adjoining samples. Use the standard
Blender exporter to bake the resulting local rotations onto the native rig.
"""
from pathlib import Path
import sys
import argparse
import shutil
import csv
import os
os.environ["OPENBLAS_NUM_THREADS"]="1"
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent/"blender"))
from aurora_contact_audit import (ROOT,FBX,READER,ZONES,OFFSETS,values,starters,
    channels,parse,rig,weapon_vertices,global_pose,evaluate)
from steady_grip import (steps,length,unit,turn,transform,tr,dot,blend,ARMS,stabilize,swivel,spread,shoulder)
import numpy as np
from scipy.ndimage import gaussian_filter1d
from scipy.spatial import ConvexHull

ORIG=ROOT/"Saved"/"aurora_before_clearance"
WORK=ROOT/"Saved"/"aurora_pose_cache"
PROOF=ROOT/"Saved"/"aurora_pose_plan.csv"

def smooth(x,sigma):
    if sigma<.02: return x
    out=gaussian_filter1d(x,sigma,axis=0,mode="nearest")
    # The neutral pose is common to every move on this hero.
    out[0]=x[0]
    out[-1]=x[0]
    return out

def frame3(x,y):
    a=unit(x)
    b=unit(y-dot(a,y)[...,None]*a)
    return np.stack((a,b,np.cross(a,b)),axis=-1)

def inside_bounds(x,low,high):
    return np.clip(x,low,high)

def tool_profile(vertices,kind):
    # A chain of padded spheres down the shaft, enlarged where a ferrule,
    # guard or hammer head would touch. The exact convex hull sets the floor.
    points=[]
    rr=[]
    cuts=np.arange(np.floor(np.min(vertices[:,2])),np.max(vertices[:,2])+5,4.25)
    for lo,hi in zip(cuts,cuts[1:]):
        span=vertices[(vertices[:,2]>=lo)&(vertices[:,2]<hi)]
        if not len(span):continue
        p=(span.min(0)+span.max(0))*.5
        if kind==2:
            # Bowstrings are a long way from the bow's shaped limbs.
            for i in range(-3,4):
                strip=span[np.rint(span[:,0]/9)==i]
                if len(strip):
                    center=(strip.min(0)+strip.max(0))*.5
                    points.append(center)
                    rr.append(np.maximum(1,np.linalg.norm(strip-center,axis=1).max()*.9))
        else:
            points.append(p)
            radial=length(span[:,:2]-p[:2])
            rr.append(max(1.6,np.quantile(radial,.97)*.96))
    return np.array(points),np.array(rr),vertices[ConvexHull(vertices).vertices]

def body(world,rest):
    centers=[]
    radii=[]
    for name,(center,rad) in ZONES.items():
        point,axis=world(name)
        origin,ref=rest(name)
        points=[center]
        if name!="head":
            points=[np.array(center)+[7*sign,0,0] for sign in (-1,0,1)]
        for pos in points:
            centers.append(point+transform(axis@ref[0].T,np.array(pos)-origin[0]))
            radii.append((min(rad)+.9) if not name=="head" else 8.7)
    return np.stack(centers,axis=1),np.array(radii)

def arms(world,hands,side):
    scale="hand_"+side
    wrist,m=world(scale)
    pivot,orient=hands[scale]
    grip=wrist+m@pivot
    basis=m@orient
    shoulder=world("upperarm_"+side)[0]
    elbow=world("lowerarm_"+side)[0]
    span=length(wrist-elbow)+length(elbow-shoulder)
    return grip,basis,wrist,shoulder,span

def adj(delta,normal,lever,cost=33.):
    # Small-angle rotation around the handle plus grip translation.
    turn_cost=np.cross(lever,normal)/cost
    denom=1.+dot(turn_cost,turn_cost)
    amount=(delta/denom)[...,None]
    return normal*amount,turn_cost*amount/cost

def solve_rigid(main,support,shape,cloud,side,variant=0):
    grip,basis,wrist,shoulder,reach=main
    N=len(grip)
    idx=np.arange(N)
    axis=basis[:,:,2]
    pts,radii,hull=shape
    center,body_radius=cloud
    blocks=body_radius[:,None]+radii[None,:]+(.95 if variant==4 else .6)
    lower=17.5
    bounds=[(wrist-grip,shoulder,reach,lower)]
    if support is not None:
        off,_,fore,other,limit=support
        anchor=axis*dot(off-grip,axis)[:,None]
        bounds.append((anchor+(fore-off),other,limit,lower))
    # In a through-crossing the closest side is ambiguous. Prefer the
    # outside of the active wrist and the front of the breastplate.
    sign=1 if side=="l" else -1
    seed=np.array([(sign*.85,0,1.),(sign*1.85,0,1.),(-sign*.85,0,1.),(sign*.5,-.7,1.),(sign*.85,0,1.)][variant])
    at=grip.copy()
    Q=np.tile(np.eye(3),(N,1,1))
    active=False
    for step in range(18):
        current=Q@basis
        dt=np.zeros((N,3))
        dr=np.zeros((N,3))
        samples=at[:,None]+pts@tr(current)
        delta=samples[:,None]-center[:,:,None]
        radius=np.sqrt(np.einsum("ijkl,ijkl->ijk",delta,delta))
        violations=blocks[None,:,:]-radius
        worst=violations.reshape(N,-1).argmax(axis=-1)
        a,b=np.divmod(worst,len(pts))
        gap=violations[idx,a,b]
        if gap.max()>0:
            lever=samples[idx,b]-at
            move=unit(delta[idx,a,b])
            direction=current[:,:,2]
            guide=unit(seed-direction*dot(direction,seed)[:,None])
            # Keep the whole back of the weapon on one side of the actor.
            mix=np.clip((gap-1)/10,0,.87)
            corrected=unit(move*(1.-mix[:,None])+guide*mix[:,None])
            advance,rot=adj(np.maximum(0,gap),corrected,lever)
            dt+=advance
            dr+=rot
        # Floor support is computed on the actual mesh, including the tooth
        # on the longest side of a hammer. No cast may swing through the floor.
        heights=current[:,1,:]@hull.T
        j=heights.argmin(axis=1)
        penetration=np.maximum(.65-at[:,1]-heights[idx,j],0.)
        if penetration.max()>0:
            advance,rot=adj(penetration,np.array([0.,1.,0.]),transform(current,hull[j]))
            dt+=advance
            dr+=rot
        for pivot,origin,span,minimum in bounds:
            lever=transform(Q,pivot)
            swing=at+lever-origin
            d=length(swing)
            want=inside_bounds(d,minimum,span*.99845)
            # A fully folded elbow flips its palm. Keep the bent arm in
            # front of the shoulder when a wind-up passes close to it.
            outward=unit(swing+np.array([0.,-5.,12.])*np.clip((minimum-d)/9,0,1)[:,None])
            advance,rot=adj(want-d,outward,lever)
            dt+=advance
            dr+=rot
        if not active:
            active=bool(max(length(dt).max(),length(dr).max()*35)>.025)
            if not active: break
        sigma=max(.42,1.55-step*.085)
        dt=smooth(dt,sigma)
        dr=smooth(dr,sigma)
        at+=unit(dt)*np.minimum(length(dt)*.78,5.)[:,None]
        Q=turn(unit(dr),np.minimum(length(dr)*.78,.16))@Q
        if step<9:
            at=grip+smooth(at-grip,.84)
            U,_,V=np.linalg.svd(smooth(Q,.84))
            Q=U@V
    if not active: return None
    return [(at+transform(Q,pivot),Q) for pivot,_,_,_ in bounds]

def patch_arm(side,target,Q,order,loc,r,world,rest,hands,parent):
    joint=[order.index(b+"_"+side) for b in ARMS]
    before=r[joint].copy()
    ref=[rest(b+"_"+side) for b in ARMS[:3]]
    root,elbow,wrist=(p[0] for p,m in ref)
    a,b=length(root-elbow),length(wrist-elbow)
    origin=world("upperarm_"+side)[0]
    upper_parent=world(parent["upperarm_"+side])[1]
    current_elbow=world("lowerarm_"+side)[0]
    current_wrist,hand=world("hand_"+side)
    prior=unit(current_wrist-origin)
    desired=unit(target-origin)
    first=current_elbow-origin
    normal=unit(first-prior*dot(first,prior)[:,None])
    # Smooth only the pole in the singular, folded section.
    tight=length(current_wrist-origin)<17.
    if tight.any():
        filt=gaussian_filter1d(normal,1.45,axis=0)
        normal=np.where(tight[:,None],unit(filt),normal)
    pole=unit(normal-desired*dot(normal,desired)[:,None])
    distance=np.clip(length(target-origin),abs(a-b)+.5,(a+b)*.9985)
    along=(a*a+distance*distance-b*b)/(2*distance)
    upper=desired*along[:,None]+pole*np.sqrt(np.maximum(a*a-along*along,0))[:,None]
    lower=desired*distance[:,None]-upper
    default=elbow-(root+wrist)*.5
    def limb(v,base,ref_m):
        return frame3(v,pole)@frame3(base,default).T@ref_m
    u=limb(upper,elbow-root,ref[0][1][0])
    l=limb(lower,wrist-elbow,ref[1][1][0])
    new=[tr(upper_parent)@u,tr(u)@l,tr(l)@Q@hand]
    fore_axis=unit(loc[joint[2]])
    q=swivel(new[2]@tr(before[2]),fore_axis)
    for amount,m in zip((.68,.34),before[3:]):
        new.append(turn(fore_axis,q*amount)@m)
    new=np.array(new)
    pivot,axes=hands["hand_"+side]
    # The pole and palm roll can trade movement along a shaft. Recover the
    # least angular travel while maintaining its two contact points.
    if max(steps(ch).max() for ch in new)>44:
        new,changed,error=stabilize(new,loc[joint],(axes[:,2],pivot),[0,len(target)-1])
    r[joint]=new

def free_arm(source):
    grip,basis,wrist,origin,reach=source
    delta=wrist-origin
    d=length(delta)
    if d.min()>=13:return None
    # Sweep a tucked hand round the shoulder via the outside. This is
    # especially important for builders bringing the free arm across.
    p=wrist.copy()
    for _ in range(6):
        a=p-origin
        push=np.maximum(18-length(a),0.)
        diff=unit(a+np.array([0.,-3.,12.])*np.clip(push/7,0,1)[:,None])*push[:,None]
        p+=smooth(diff,1.15)
    return p,np.tile(np.eye(3),(len(p),1,1))


def stride(order,parent,loc,rot,rest):
    """Lift the travelling sole while the other takes the weight of the body."""
    world=global_pose(order,parent,loc,rot)
    shoes=[]
    for side in "lr":
        foot="foot_"+side
        toe=world("ball_"+side)[0]
        pos,basis=world(foot)
        ankle,ref=rest(foot)
        heel=ankle[0].copy()
        heel[1]=.5
        heel[2]-=5
        back=pos+basis@(ref[0].T@(heel-ankle[0]))
        shoes.append(np.stack((back,toe),axis=1))
    points=np.stack(shoes,axis=1)
    air=points[...,1].min(axis=2)
    # Retain the authored crouch. Lower the whole pose only when neither
    # leg can reach the floor, as in a very wide maul wind-up.
    sink=np.maximum(0,air.min(axis=1)-.48)
    if sink.max()>.01:
        sink=np.maximum(sink*.9,smooth(sink,1.0))
        sink=np.minimum(sink,np.maximum(air.min(axis=1)-.12,0))
    velocities=length(np.diff(points[...,::2],axis=0)).max(axis=2)
    speed=np.maximum(np.vstack((np.zeros(2),velocities)),np.vstack((velocities,np.zeros(2))))
    speed[[0,-1]]=0.
    if speed.max()<.6 and sink.max()<.01:
        return loc.copy(),rot.copy()
    score=np.clip((speed-.26)*2.2,0.,6.2)
    score=smooth(score,1.08)
    score=np.maximum(score-score.min(axis=1,keepdims=True),0.)
    lifted=np.maximum(score+.18-(air-sink[:,None]),0.)
    lifted[[0,-1]]=0.
    # On a long step the foot that used to be lowest may now be swinging.
    # Leave the opposite sole on the floor as the weight transfers.
    sink=np.maximum(sink,(air+lifted).min(axis=1)-.51)
    translation=loc.copy()
    out=rot.copy()
    down=np.zeros((len(air),3))
    down[:,1]=-sink
    translation[order.index("pelvis")]+=transform(tr(world(parent["pelvis"])[1]),down)
    for j,side in enumerate("lr"):
        if lifted[:,j].max()<.05:continue
        ids=[order.index(n+"_"+side) for n in ("thigh","calf","foot")]
        U,L,F=rot[ids]
        _,e,w=loc[ids]
        original=transform(U,e)+transform(U@L,w)
        delta=np.zeros_like(original)
        delta[:,1]=lifted[:,j]
        shift=transform(tr(world(parent["thigh_"+side])[1]),delta)
        thigh,calf=shoulder(U,U@L,e,w,original,original+shift)
        out[ids]=[thigh,tr(thigh)@calf,tr(calf)@U@L@F]
        out[ids,0]=rot[ids,0]
        out[ids,-1]=rot[ids,-1]
    return translation,out

def contacts(order,parent,t,loc,rot,hands,rest,part,kind,variant=0):
    loc,rot=stride(order,parent,loc,rot,rest)
    world=global_pose(order,parent,loc,rot)
    shape=tool_profile(part+OFFSETS[kind],kind)
    guts=body(world,rest)
    active={"l"} if kind==2 else {"r","l"} if kind in (1,3) else {"r"}
    out=rot.copy()
    for side in ("r","l"):
        if side=="l" and kind==1: continue
        main=arms(world,hands,side)
        support=arms(world,hands,"l") if kind==1 else None
        if side not in active:
            changed=free_arm(main)
            if changed: patch_arm(side,*changed,order,loc,out,world,rest,hands,parent)
            continue
        goal=solve_rigid(main,support,shape,guts,side,variant)
        if goal:
            patch_arm(side,*goal[0],order,loc,out,world,rest,hands,parent)
            if support:
                patch_arm("l",*goal[1],order,loc,out,world,rest,hands,parent)
    return loc.copy(),out

def test_clip(path,reader,hands,rest,part,kind,variant=0):
    base=channels(*parse(path,reader))
    order,parent,t,loc,r=base
    old=evaluate(path.stem,*base,hands,rest,part,kind)
    newloc,new=contacts(*base,hands,rest,part,kind,variant=variant)
    row=evaluate(path.stem,order,parent,t,newloc,new,hands,rest,part,kind)
    delta=np.array([steps(m) for m in new])
    joint,k=np.unravel_index(delta.argmax(),delta.shape)
    changed=max(np.max(np.abs(new-r)),np.max(np.abs(newloc-loc)))>.0001
    row.update(max_angle=round(float(delta.max()),2),joint=order[joint],joint_frame=int(k),changed=changed,
               old_inside=old["inside"],old_floor=old["tool_floor"],old_offhand=old["offhand"])
    return row,order,newloc,new

def match_neutral(rows,reader,work=WORK,source=ORIG,*,fitted=False):
    """Blend a common ready matrix over the six samples next to a seam."""
    hero_ids=values("HeroClass")
    roster=dict(zip(hero_ids,starters()))
    hands,rest=rig(reader)
    changed=0
    references={}
    for line in rows:
        key=line["clip"]
        path=work/(key+".npz")
        hero=key.split("_")[2]
        if hero not in references:
            with np.load(work/f"A_Vigil_{hero}_Stance.npz") as file:
                references[hero]=file["rotation"][:,0].copy()
        neutral=references[hero]
        with np.load(path) as file: rot=file["rotation"]
        if np.max(np.abs(rot[:,[0,-1]]-neutral[:,None]))<.0001:continue
        order,parent,t,loc,base=channels(*parse(source/(key+".fbx"),reader))
        with np.load(path) as file:
            assert order==file["names"].tolist()
            loc=file["offset"]
        for endpoint,step in ((0,1),(-1,-1)):
            for joint in np.flatnonzero(np.max(np.abs(neutral-rot[:,endpoint]),axis=(1,2))>.00001):
                inv=neutral[joint]@rot[joint,endpoint].T
                u=np.arange(6,dtype=float)/6
                fade=u*u*(3.-2.*u)
                ix=endpoint+np.arange(6)*step
                rot[joint,ix]=blend(inv,np.eye(3),fade)@rot[joint,ix]
        np.savez_compressed(path,names=order,rotation=rot,offset=loc)
        kind=hero_ids.index(hero)%5 if hero!="Gravebinder" else 0
        weapon=weapon_vertices(roster[hero],reader,fitted=fitted)
        updated=evaluate(key,order,parent,t,loc,rot,hands,rest,weapon,kind)
        delta=np.array([steps(m) for m in rot])
        j,k=np.unravel_index(delta.argmax(),delta.shape)
        line.update(updated)
        line.update(changed=True,max_angle=round(float(delta.max()),2),joint=order[j],joint_frame=int(k))
        changed+=1
    print("Matched",changed,"endpoints to the ready poses",flush=True)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("filter",nargs="*")
    p.add_argument("--reader",type=Path,default=READER)
    p.add_argument("--variant",type=int,choices=range(5),help="Override the side of the haft for pose experiments")
    p.add_argument("--snapshot",action="store_true",help="Preserve first-pass animation sources")
    p.add_argument("--save",action="store_true")
    p.add_argument("--seams-only",action="store_true",help="Finish a cached solve after evaluating all 240 animations")
    args=p.parse_args()
    if args.snapshot:
        ORIG.mkdir(exist_ok=True,parents=True)
        for group in ("vigil","aurora"):
            for name in (FBX/(group+"_clips.txt")).read_text().split():
                dst=ORIG/(name+".fbx")
                if not dst.exists(): shutil.copy2(FBX/dst.name,dst)
    if not ORIG.is_dir() or not any(ORIG.glob("A_Vigil_*.fbx")):
        p.error("Run --snapshot to preserve the first-pass FBXs before fitting.")
    heroes=values("HeroClass")
    ready=dict(zip(heroes,starters()))
    shape={}
    hands,rest=rig(args.reader)
    rows=list(csv.DictReader(PROOF.open())) if args.seams_only else []
    for path in [] if args.seams_only else sorted(ORIG.glob("A_Vigil_*.fbx")):
        if args.filter and not any(k in path.stem for k in args.filter):continue
        hero=path.stem.split("_")[2]
        k=heroes.index(hero)%5 if hero!="Gravebinder" else 0
        if hero not in shape:shape[hero]=weapon_vertices(ready[hero],args.reader,fitted=False)
        variant=0
        if path.stem[8:] in {"Goldhand_SwingA","Goldhand_HeavySwing","Pearlguard_SwingA","Saltknight_SwingA","Sunweaver_CastBoth"}:
            variant=2
        if hero=="Stagcaller":variant=4
        if args.variant is not None: variant=args.variant
        row,order,loc,rot=test_clip(path,args.reader,hands,rest,shape[hero],k,variant)
        rows.append(row)
        if args.save:
            WORK.mkdir(exist_ok=True,parents=True)
            np.savez_compressed(WORK/(path.stem+".npz"),names=order,rotation=rot,offset=loc)
        if row["changed"] or row["max_angle"]>60.:
            print(path.stem[8:],row["max_angle"],row["joint"],"gap",row["offhand"],"floor",row["tool_floor"],
                  "inside",row["old_inside"],"->",row["inside"],row["overlap_frames"],flush=True)
    if rows:
        if args.filter and args.save and PROOF.is_file():
            by_name={r["clip"]:r for r in csv.DictReader(PROOF.open())}
            by_name.update({r["clip"]:r for r in rows})
            rows=list(by_name.values())
        if args.seams_only or (args.save and len(rows)==240):
            assert len(rows)==240
            match_neutral(rows,args.reader)
        report=PROOF if len(rows)==240 and (args.save or args.seams_only) else WORK.parent/"aurora_pose_subset.csv"
        with report.open("w",newline="") as f:
            out=csv.DictWriter(f,fieldnames=list(rows[0]))
            out.writeheader()
            out.writerows(rows)
        print("Total",len(rows),"Changed",sum(str(r["changed"])=="True" for r in rows),flush=True)

if __name__=="__main__":main()
