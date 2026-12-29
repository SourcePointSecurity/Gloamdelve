"""Check the default live-preview lens against the actual starter weapon paths.

Camera dimensions are in centimetres, matching AGloamHeroStage. This tests
the equipped weapon silhouette through the complete 60 Hz FBX sequences.
It reports any clipping at the default camera, including during wind-up,
which may be missed by a pair of tour screenshots.
"""
from pathlib import Path
import sys
import argparse
import csv
import math
import re
sys.dont_write_bytecode=True
from functools import lru_cache
from aurora_contact_audit import OFFSETS,rig,global_pose,at_socket,unit
from blender.aurora_grips import BOW_YAW
from aurora_rig_audit import FBX,UI,ROOT,READER,parse,channels,channel,values,starters
import numpy as np
from scipy.spatial import ConvexHull

def hull(weapon):
    objects,_=parse(UI/f"SM_Held{weapon}.fbx",READER)
    geo=next(o for o in objects if o.id==b"Geometry")
    v=channel(geo,b"Vertices").reshape(-1,3)
    return at_socket(weapon,v[ConvexHull(v).vertices])

@lru_cache(maxsize=1)
def bows():
    # Recover draw timing from the runtime animation bindings, not a
    # duplicated table of approximate per-class timings.
    source=ROOT/"Source/Gloamdelve/Hero"
    clips={}
    for data in ("GloamVigilMotion.inl","GloamAuroraMotion.inl"):
        rows=(source/data).read_text(encoding="utf-8")
        for name,wind,blow in re.findall(
                r'EHold::Bow, EDo::\w+, TEXT\("(A_Vigil_\w+)"\), ([.\d]+)f, ([.\d]+)f',rows):
            clips[name]=(float(wind),float(blow))
    assert len(clips)==36, "Missing archery bindings"
    sockets={}
    for weapon,x,z in re.findall(r'TEXT\("SM_Held(\w+)"\), FVector2D\(([.\d]+), ([.\d]+)\)',
                                (source/"GloamBowTies.inl").read_text(encoding="utf-8")):
        sockets[weapon]=float(x)+(0. if float(z)==76. else 9.)
    assert len(sockets)==94, "Missing string endpoints"
    objects,_=parse(UI/"SM_HeldArrow.fbx",READER)
    geo=next(o for o in objects if o.id==b"Geometry")
    v=channel(geo,b"Vertices").reshape(-1,3)
    assert -40.<v[:,0].min()<-38. and 38.<v[:,0].max()<40.
    return clips,sockets,v[ConvexHull(v).vertices]+(38.5,0.,0.)

def drawn(clip,t,hands,world,part,grip,axes,weapon):
    """Include the rolling bow, string and physical arrow in lens checks.

    Sample the authored wind-up and a 90 ms return at the source rate. Combat
    playback can retime these frames. Keep the original unturned shape too,
    covering the other end of a fast or interrupted return.
    """
    profiles,sockets,arrow=bows()
    if clip not in profiles:return None
    wind,blow=profiles[clip]
    phase=t/t[-1]
    weight=np.clip((phase/wind-.5)/.4,0.,1.)
    weight=weight*weight*(3.-2.*weight)
    active=phase<blow
    leave=np.flatnonzero(active)[-1]
    weight[~active]=np.maximum(0.,1.-(np.flatnonzero(~active)-leave)*11./60.)
    pos,frame=world("hand_r")
    pull=pos+frame@hands["hand_r"][0]
    local=np.einsum("fji,fj->fi",axes,pull-grip)
    local[~active]=local[leave]
    old=weapon=="ReelBow"
    extra=0. if old else 180.-BOW_YAW
    angle=np.degrees(np.arctan2(-local[:,1],-local[:,0]))+extra
    angle=np.radians(np.clip((angle+180.)%360.-180.,-82.,82.)*weight)
    c,s=np.cos(angle),np.sin(angle)
    roll=np.tile(np.eye(3),(len(t),1,1))
    roll[:,0,0]=c;roll[:,1,1]=c;roll[:,0,1]=-s;roll[:,1,0]=s
    frame=axes@roll
    tool=grip[:,None,:]+part@frame.swapaxes(1,2)
    # The resting nock is already transformed to the grip's local frame.
    yaw=math.radians(BOW_YAW)
    rest=np.array((-28.2,0.,0.)) if old else np.array((math.cos(yaw),math.sin(yaw),0.))*sockets[weapon]
    nock=(grip+frame@rest)*(1.-weight[:,None])+pull*weight[:,None]
    forward=unit(grip-nock)
    lateral=unit(np.cross((0.,1.,0.),forward))
    shaft=np.stack([forward,lateral,np.cross(forward,lateral)],axis=1)
    arrow_path=nock[:,None,:]+arrow@shaft
    arrow_path[~active|(weight<=.001)]=grip[~active|(weight<=.001),None,:]
    return np.concatenate((tool,arrow_path),axis=1)

def player(path,hands,part,kind,weapon):
    order,parent,t,loc,rot=channels(*parse(path,READER))
    world=global_pose(order,parent,loc,rot)
    tools=[]
    for hand in ("hand_l","hand_r") if kind==3 else (("hand_l",) if kind==2 else ("hand_r",)):
        point,axes=world(hand)
        pivot,basis=hands[hand]
        p,r=point+axes@pivot,axes@basis
        seat=part+OFFSETS[kind]
        tools.append(p[:,None,:]+seat[None,:,:]@r.swapaxes(1,2))
        if kind==2:
            draw=drawn(path.stem,t,hands,world,seat,p,r,weapon)
            if draw is not None: tools.append(draw)
    return np.concatenate(tools,axis=1)

def project(points,yaw,lens,height,elevation,fov):
    # The actor faces +Y at import. FBX axes in this reader are X left,
    # Y up, Z forward. The preview eye looks down at the actor from +X.
    angle=math.radians(yaw-90)
    ca,sa=math.cos(angle),math.sin(angle)
    wx=ca*points[...,0]-sa*points[...,2]
    right=-sa*points[...,0]-ca*points[...,2]
    wz=points[...,1]-height
    distance=math.hypot(lens,elevation)
    up=wz*lens-wx*elevation
    depth=(distance*distance-wx*lens-wz*elevation)*math.tan(math.radians(fov*.5))
    assert np.all(depth>0)
    x=right*distance/depth
    y=up/depth
    return np.stack([-x.min(axis=1),x.max(axis=1),y.max(axis=1),-y.min(axis=1)],axis=1)

def framing(sets,yaw,elevation,fov):
    """Solve the four perspective inequalities for a range of target heights.

    A camera looking down from (D,0,H+E) projects to X = lateral * R / depth,
    Y = ((up - H) * D - forward * E) / depth, where R is the lens distance.
    The four safe edges are linear in the unknown H at any fixed D.
    """
    angle=math.radians(yaw-90)
    ca,sa=math.cos(angle),math.sin(angle)
    points=np.concatenate([p.reshape(-1,3)for p in sets],axis=0)
    # Keep the plinth and silhouettes inside, even where the weapon is short.
    ring=np.linspace(0.,math.tau,48,endpoint=False)
    points=np.concatenate([points,*[np.stack([np.sin(ring)*r,np.full_like(ring,z),np.cos(ring)*r],axis=1)
        for r,z in [(74.,-11.),(43.,0.),(42.,212.)]]])
    points=points[ConvexHull(points).vertices]
    forward=ca*points[:,0]-sa*points[:,2]
    side=np.abs(-sa*points[:,0]-ca*points[:,2])
    z=points[:,1]
    # Reserve 3.45% of the panel for the fillet and the capture fades.
    t=math.tan(math.radians(fov*.5))*.931
    e=elevation
    for d in range(580,821,4):
        r2=d*d+e*e
        bottom=(z+(t*r2-(t*d+e)*forward)/(d-t*e)).min()
        top=(z+((t*d-e)*forward-t*r2)/(d+t*e)).max()
        horizontal=(z+(side*math.sqrt(r2)/t+d*forward-r2)/e).max()
        low=math.ceil(max(top,horizontal))
        high=math.floor(bottom)
        if low<=high:
            # Keep the base at a consistent height between roster changes.
            h=max(low,min(high,round(high-1)))
            return d,h
    raise RuntimeError("No suitable lens")

def save_presets(heroes,presets):
    assert set(heroes)==set(presets)
    target=ROOT/"Source/Gloamdelve/Ui/GloamStageLens.inl"
    lines=["// Generated by Tools/aurora_lens.py --presets. Distances in centimetres.",
           "// All 60 first-load lenses include weapon travel and plinth clearance."]
    for hero in heroes:
        d,h=presets[hero]
        lines.append(f"case EGloamHeroClass::{hero}: Distance={d}.f; Height={h}.f; break;")
    target.write_text("\n".join(lines)+"\n",encoding="utf-8")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("heroes",nargs="*")
    parser.add_argument("--yaw",type=float,default=-22.)
    parser.add_argument("--lens",type=float,default=556.)
    parser.add_argument("--height",type=float,default=104.)
    parser.add_argument("--elevation",type=float,default=74.)
    parser.add_argument("--fov",type=float,default=28.)
    parser.add_argument("--compare",action="store_true",help="Print five additional camera options")
    parser.add_argument("--presets",action="store_true",help="Regenerate the default stage camera table")
    parser.add_argument("--check-presets",action="store_true",help="Test the current game lenses against exported motion")
    args=parser.parse_args()
    if sum((args.presets,args.check_presets,args.compare))>1:parser.error("Choose one of --presets, --check-presets or --compare")
    if args.presets and (args.yaw,args.lens,args.height,args.elevation,args.fov)!=(-22.,556.,104.,74.,28.):parser.error("Generate presets with the matching game camera settings.")
    heroes=values("HeroClass")
    if args.check_presets:
        source=(ROOT/"Source/Gloamdelve/Ui/GloamStageLens.inl").read_text(encoding="utf-8")
        active={hero:(int(d),int(h)) for hero,d,h in re.findall(r"case EGloamHeroClass::(\w+): Distance=(\d+)\.f; Height=(\d+)\.f;",source)}
        assert set(heroes)==active.keys(),"Missing or unknown camera presets"
    names=[name for group in ("aurora","vigil") for name in (FBX/(group+"_clips.txt")).read_text().split()]
    hands,_=rig(READER)
    lenses=[(args.lens,args.height)]
    if args.compare: lenses.extend([(568,110),(580,112),(600,115),(616,118),(628,120)])
    results=[[] for _ in lenses]
    actors={}
    for i,(hero,tool) in enumerate(zip(heroes,starters())):
        if args.heroes and hero not in args.heroes:continue
        part=hull(tool)
        kind=i%5 if hero!="Gravebinder" else 0
        clips={name:player(FBX/(name+".fbx"),hands,part,kind,tool) for name in names if name.split("_")[2]==hero}
        if args.check_presets:lenses=[active[hero]]
        if args.presets:
            actors[hero]=framing(clips.values(),args.yaw,args.elevation,args.fov)
            lenses=[actors[hero]]
            print(hero,*actors[hero],flush=True)
        for name,points in clips.items():
            for poses,(lens,height) in zip(results,lenses):
                p=project(points,args.yaw,lens,height,args.elevation,args.fov)
                margin=(1.-p)*304.5
                y,x=np.unravel_index(margin.argmin(),margin.shape)
                poses.append({"clip":name,"family":kind,"frames":len(margin),
                    "outside":int((margin.min(axis=1)<0).sum()),"edge":("left","right","top","bottom")[x],
                    "minimum_px":round(float(margin[y,x]),2),"frame":int(y),
                    **{k:round(float(v),2)for k,v in zip(("left","right","top","bottom"),margin.min(axis=0))}})
    if not results[0]:parser.error("No matching heroes")
    if args.presets:
        assert all(row["minimum_px"]>=18.27 for row in results[0])
        if not args.heroes:save_presets(heroes,actors)
    for index,(poses,(lens,height)) in enumerate(zip(results,lenses)):
        total=sum(p["frames"] for p in poses)
        clipped=sum(p["outside"]for p in poses)
        failed=sum(p["outside"]>0 for p in poses)
        framing_name="Fitted cameras" if args.presets or args.check_presets else f"Distance {lens:g}, target height {height:g}"
        print(f"{framing_name}. {failed}/{len(poses)} clips, {clipped}/{total} frames outside.")
        for family in range(5):
            rows=sorted((p for p in poses if p["family"]==family),key=lambda p:p["minimum_px"])
            if not rows:continue
            worst=rows[0]
            print(f"{family} {sum(p['outside'] for p in rows)} frames. Minimum {worst['minimum_px']} px at {worst['edge']} edge, {worst['clip']} frame {worst['frame']}.")
        if not index:
            target=ROOT/"Saved"/("aurora_lens_partial.csv" if args.heroes else "aurora_lens.csv" if args.check_presets or args.presets else "aurora_lens_trial.csv")
            with target.open("w",newline="") as f:
                writer=csv.DictWriter(f,fieldnames=list(poses[0]))
                writer.writeheader()
                writer.writerows(poses)
    if args.check_presets and any(row["minimum_px"]<18.27 for row in results[0]):
        print("Weapon crosses the 3% safety margin at the default lens.")
        return 1
    return 0

if __name__=="__main__": sys.exit(main())
