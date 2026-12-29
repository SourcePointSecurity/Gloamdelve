"""Read back foot planting, off-hand alignment and weapon travel from the FBXs.

The character envelopes below sit inside the skin and padding. A positive
penetration identifies frames to review, not an exact cloth collision. This
checks the default equipped clips in their own space, before the live mix
with locomotion, spring cloth, terrain and combat reactions.
"""
from pathlib import Path
import argparse
import csv
import sys
sys.dont_write_bytecode=True
from aurora_rig_audit import (FBX,ROOT,UI,READER,parse,channel,channels,
                              model_map,bind_pose,palms,values,starters)
import numpy as np

OFFSETS=((0,0,8),(0,0,28),(-9,0,0),(0,0,20),(0,0,14))
# Coordinates in FBX bind space. X points left, Y up and Z forward.
ZONES={"head":((0,169,1),(7.6,8.8,7.2)),
       "spine_05":((0,139,1),(14,10,9)),
       "spine_03":((0,123,.5),(13,10,8)),
       "spine_01":((0,109,.3),(12,9,8)),
       "pelvis":((0,96,.5),(14,9,9))}

def unit(x):
    return x/np.maximum(np.linalg.norm(x,axis=-1,keepdims=True),1.e-7)

def bend(order,loc,rot,side,hands):
    j=order.index("hand_"+side)
    _,axes=hands["hand_"+side]
    ahead=rot[j]@axes[:,0]
    fore=unit(loc[j])
    return np.degrees(np.arccos(np.clip(np.sum(fore*ahead,axis=-1),-1.,1.)))

def global_pose(order,parent,loc,rot):
    cache={}
    def solve(name):
        if name not in cache:
            i=order.index(name)
            p,r=loc[i],rot[i]
            if name in parent:
                x,u=solve(parent[name])
                p=x+np.einsum("fij,fj->fi",u,p)
                r=u@r
            cache[name]=p,r
        return cache[name]
    return solve

def rig(reader):
    objs,links=parse(FBX/"SK_Wizard.fbx",reader)
    bind,_=bind_pose(objs,links)
    _,parent=model_map(objs,links)
    local=np.array(list(bind.values()))
    rest=global_pose(list(bind),parent,local[:,None,:3,3],local[:,None,:3,:3])
    hands={}
    for hand,(thumb,pivot) in palms(objs,links).items():
        wrist,m=rest(hand)
        ahead=unit(rest(hand.replace("hand","middle_01"))[0][0]-wrist[0])
        front=m[0].T@ahead
        hands[hand]=(pivot,np.stack([front,np.cross(thumb,front),thumb],axis=1))
    return hands,rest

def at_socket(name,points):
    from blender.aurora_grips import for_probe
    family=starters().index(name)%5 if name!="MourningStaff" else 0
    return for_probe(points,name,family,OFFSETS[family])

def weapon_vertices(name,reader,*,fitted=True):
    """The first IK pass keeps the weapon family's authored rest pivots.
    The final wrist pass and all in-game probes use the actual handle."""

    objs,_=parse(UI/f"SM_Held{name}.fbx",reader)
    geo=next(o for o in objs if o.id==b"Geometry")
    v=channel(geo,b"Vertices").reshape(-1,3)
    indices=channel(geo,b"PolygonVertexIndex")
    # Include mid-edges so long haft surfaces remain represented between rings.
    ix=np.where(indices<0,~indices,indices)
    tail=np.flatnonzero(indices<0)
    nxt=np.arange(len(ix))+1
    nxt[tail]=np.r_[0,tail[:-1]+1]
    a,b=v[ix],v[ix[nxt]]
    long=np.linalg.norm(b-a,axis=1)>3
    a,b=a[long],b[long]
    pieces=[v]
    for fraction in np.arange(.08,.99,.08):
        pieces.append(a+(b-a)*fraction)
    joined=np.concatenate(pieces)
    _,keep=np.unique(np.rint(joined/1.8),axis=0,return_index=True)
    return at_socket(name,joined[keep]) if fitted else joined[keep]

def row(path,hands,rest,part,kind,reader):
    return evaluate(path.stem,*channels(*parse(path,reader)),hands,rest,part,kind)

def evaluate(name,order,parent,t,loc,rot,hands,rest,part,kind):
    world=global_pose(order,parent,loc,rot)
    grips={}
    for hand,(pivot,frame) in hands.items():
        pos,axis=world(hand)
        grips[hand]=pos+axis@pivot,axis@frame
    probe=[]
    for s in ("l","r"):
        ball=world("ball_"+s)[0]
        ankle,axis=world("foot_"+s)
        bind,rest_axis=rest("foot_"+s)
        sole=bind[0].copy()
        sole[1]=.5
        sole[2]-=5
        heel=ankle+axis@(rest_axis[0].T@(sole-bind[0]))
        probe.append(np.stack([heel,ball],axis=1))
    probe=np.stack(probe,axis=1)
    floor=probe[...,1]
    contact=floor.min(axis=-1)
    foot_move=np.linalg.norm(np.diff(probe[...,::2],axis=0),axis=-1)
    planted=(floor[:-1]<1.25)&(floor[1:]<1.25)
    slide=np.where(planted,foot_move,0).max()
    hovering=contact.min(axis=1)
    grip_error=0.
    if kind==1:
        shaft=grips["hand_r"][1][:,:,2]
        gap=grips["hand_l"][0]-grips["hand_r"][0]
        grip_error=np.linalg.norm(np.cross(gap,shaft),axis=-1).max()
    lead=grips["hand_l" if kind==2 else "hand_r"]
    tools=[lead]
    if kind==3: tools.append(grips["hand_l"])
    contact_cloud=np.concatenate([p[:,None,:]+(part+OFFSETS[kind])[None,:,:]@np.swapaxes(r,1,2)
                                  for p,r in tools],axis=1)
    ground=contact_cloud[:,:,1].min(axis=1)
    breach=[]
    for joint,(center,radii) in ZONES.items():
        anchor,bind=rest(joint)
        pos,axis=world(joint)
        local=(contact_cloud-pos[:,None,:])@(axis@bind[0].T)
        local+=(anchor[0]-center)
        local/=radii
        distance=np.sqrt(np.einsum("ijk,ijk->ij",local,local).min(axis=1))
        breach.append((1-distance)*min(radii))
    breach=np.array(breach)
    zone,frame=np.unravel_index(breach.argmax(),breach.shape)
    extension=max(bend(order,loc,rot,side,hands).max() for side in ("l","r"))
    return dict(clip=name,frames=len(t),wrist_degrees=round(float(extension),4),lowest_sole=round(float(floor.min()),3),
                both_off=round(float(hovering.max()),3),sole_step=round(float(slide),3),
                offhand=round(float(grip_error),3),tool_floor=round(float(ground.min()),3),
                floor_frame=int(ground.argmin()),inside=round(float(breach.max()),3),
                zone=list(ZONES)[zone],frame=int(frame),overlap_frames=int((breach.max(axis=0)>1).sum()))

def run(args):
    first=rig(args.reader)
    heroes=values("HeroClass")
    cast=dict(zip(heroes,starters()))
    listing=[name for group in ("aurora","vigil")for name in (FBX/(group+"_clips.txt")).read_text().split()]
    all_rows=[]
    for hero in args.heroes or heroes:
        kind=heroes.index(hero)%5 if hero!="Gravebinder" else 0
        tool=weapon_vertices(cast[hero],args.reader)
        for name in listing:
            if name.split("_")[2]!=hero: continue
            path=FBX/(name+".fbx")
            if args.partial and not path.is_file(): continue
            item=row(path,*first,tool,kind,args.reader)
            all_rows.append(item)
            if args.verbose: print(item,flush=True)
    if not all_rows: return 1
    output=ROOT/"Saved"/("aurora_contact_partial.csv" if args.partial or args.heroes else "aurora_contact.csv")
    with output.open("w",newline="") as sink:
        out=csv.DictWriter(sink,fieldnames=list(all_rows[0]))
        out.writeheader()
        out.writerows(all_rows)
    print(len(all_rows),"clips,",sum(r["frames"] for r in all_rows),"frames")
    for key in ("lowest_sole","both_off","sole_step","offhand","tool_floor","inside"):
        ranked=sorted(all_rows,key=lambda x:x[key],reverse=key not in ("tool_floor","lowest_sole"))
        print(key,[(r["clip"][8:],r[key])for r in ranked[:4]])
    print("Maximum wrist angle",max(x["wrist_degrees"]for x in all_rows),"degrees")
    print("Wrote",output)
    if args.strict:
        faults=[]
        for clip in all_rows:
            for key,limit in (("inside",0.),("both_off",.65),("sole_step",.75),("offhand",.1),("wrist_degrees",100.)):
                if not clip[key]<=limit:faults.append((clip["clip"],key,clip[key]))
            if min(clip["tool_floor"],clip["lowest_sole"])<0.:faults.append((clip["clip"],"floor"))
        if faults:
            print(f"{len(faults)} contact failures",faults[:12])
            return 1
    return 0

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("heroes",nargs="*")
    p.add_argument("--verbose",action="store_true")
    p.add_argument("--strict",action="store_true",help="Require the final wrist, planting and contact limits")
    p.add_argument("--partial",action="store_true")
    p.add_argument("--reader",type=Path,default=READER)
    sys.exit(run(p.parse_args()))
