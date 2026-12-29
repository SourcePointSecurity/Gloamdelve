"""Read back the exported FBX geometry and sampled animation, without opening the editor.

Run with Python and NumPy. Uses Blender's installed, standalone binary FBX
reader. Pass --reader to point to fbx2json.py from another Blender installation.
Nothing is re-exported. A CSV of geometry, movement and seam checks goes to Saved.

    python -B Tools/aurora_rig_audit.py
    python -B Tools/aurora_rig_audit.py --partial Wizard Sunweaver Cloudbinder
"""
import os
os.environ["OPENBLAS_NUM_THREADS"]="1"
from pathlib import Path
import argparse
import csv
import hashlib
import importlib.util
import sys
sys.dont_write_bytecode=True
import numpy as np
from aurora_art_audit import ROOT, FBX, UI, starters, values

READER=Path("C:/Program Files/Blender Foundation/Blender 5.3/5.3/scripts/addons_core/io_scene_fbx/fbx2json.py")
TICKS=46186158000
HANDS=["hand_l","hand_r"]
CONTACT=HANDS+["foot_l","foot_r","head"]
BODY={"root","pelvis","spine_05","neck_01",*CONTACT}
for side in ("l","r"):
    BODY.update(b+"_"+side for b in ("upperarm","lowerarm","calf","thigh","clavicle"))

def need(value,why):
    if not value: raise ValueError(why)

def parse(path,reader):
    # The standalone module stores the version of one input in its globals.
    # Start with a new module for each file, including mixed FBX versions.
    spec=importlib.util.spec_from_file_location("fbx2json",reader)
    mod=importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    tree,ver=mod.parse(str(path))
    sections={n.id:n.elems for n in tree.elems}
    return sections[b"Objects"],[r.props for r in sections[b"Connections"]]

def channel(n,key):
    a=next(k.props[0] for k in n.elems if k.id==key)
    return np.asarray(a)

def label(n):
    return n.props[1].split(b"\0")[0].decode("utf-8")

def model_map(objects,links):
    ids={n.props[0]:label(n) for n in objects if n.id==b"Model" and n.props[2]!=b"Mesh"}
    need(BODY<=set(ids.values()),"Missing required joints "+str(sorted(BODY-set(ids.values()))))
    need(len(ids)==len(set(ids.values())),"Duplicate joint name")
    parent={ids[a]:ids[b] for typ,a,b,*_ in links if typ==b"OO" and a in ids and b in ids}
    need(set(ids.values())-parent.keys()=={"root"},"More than one root")
    return ids,parent

def bind_pose(objects,links):
    # UE Interchange can choose time zero when validating an FBX bind pose.
    # Reconstruct time zero directly from each joint's local transform, then
    # compare every bone, including the custom cloth, to the exported bind.
    ids,parent=model_map(objects,links)
    models={}
    for item in objects:
        if item.id!=b"Model" or item.props[0] not in ids: continue
        attrs=next(n.elems for n in item.elems if n.id==b"Properties70")
        data={n.props[0]:n.props[4:] for n in attrs}
        need(not {b"PreRotation",b"PostRotation",b"RotationPivot",b"RotationOrder"}.intersection(data),
             "Unexpected FBX transform convention")
        m=np.eye(4)
        m[:3,:3]=rotations(np.array(data.get(b"Lcl Rotation",[0,0,0])))@np.diag(data.get(b"Lcl Scaling",[1,1,1]))
        m[:3,3]=data.get(b"Lcl Translation",[0,0,0])
        models[ids[item.props[0]]]=m
    bind=next(n for n in objects if n.id==b"Pose")
    given={}
    for part in bind.elems:
        if part.id!=b"PoseNode": continue
        props={n.id:n.props[0] for n in part.elems}
        node=props[b"Node"]
        if node in ids: given[ids[node]]=np.asarray(props[b"Matrix"]).reshape(4,4).T
    need(given.keys()==models.keys(),"Incomplete bind pose")
    need(not any(n.id==b"AnimationStack" for n in objects),"Body should contain no baked movement")
    current={}
    def solve(key):
        if key not in current:
            current[key]=solve(parent[key])@models[key] if key in parent else models[key]
        return current[key]
    diff=np.array([solve(n)-m for n,m in given.items()])
    gap=float(np.max(np.linalg.norm(diff[:,:3,3],axis=-1)))
    need(gap<.001 and np.abs(diff[:,:3,:3]).max()<.0001,f"Bind differs from time zero ({gap:.6f} cm)")
    return models,gap

def mesh(objects,links,actor):
    shapes=[n for n in objects if n.id==b"Geometry" and n.props[2]==b"Mesh"]
    need(len(shapes)==1,"Expected one combined mesh")
    shape=shapes[0]
    v=channel(shape,b"Vertices").reshape(-1,3)
    poly=channel(shape,b"PolygonVertexIndex")
    ends=np.flatnonzero(poly<0)
    indices=np.where(poly<0,~poly,poly)
    need(len(ends)>0 and ends[-1]==len(poly)-1 and indices.min()>=0 and indices.max()<len(v),"Invalid mesh index")
    need(np.isfinite(v).all() and np.ptp(v,axis=0).min()>0,"Invalid vertex position")
    triangles=len(poly)-2*len(ends)
    need(triangles>=16,"Empty mesh")
    uv=[n for n in shape.elems if n.id==b"LayerElementUV"]
    need(uv,"No UV channel")
    atlas=channel(uv[0],b"UV")
    need(np.isfinite(atlas).all(),"Non-finite UV")
    signature=hashlib.sha256(v.tobytes()+poly.tobytes()).hexdigest()
    if not actor: return (len(v),triangles),signature
    bounds=np.ptp(v,axis=0)
    need(145<bounds[2]<255 and triangles>20000,"Body height or triangle count out of range")
    need(len(uv)>1 and atlas.min()>=-.001 and atlas.max()<=1.001,"Invalid body atlas")
    uvindex=channel(uv[0],b"UVIndex")
    need(len(uvindex)==len(poly) and uvindex.min()>=0 and uvindex.max()<len(atlas)//2,"Missing UV face")
    ids,parent=model_map(objects,links)
    bones=set(ids.values())
    skin=np.zeros(len(v))
    count=np.zeros(len(v),dtype=np.int32)
    for part in objects:
        if part.id!=b"Deformer" or part.props[2]!=b"Cluster": continue
        joint=label(part)
        need(joint in bones,"Weight map has no joint "+joint)
        names={n.id for n in part.elems}
        if b"Indexes" not in names and b"Weights" not in names: continue
        ix=channel(part,b"Indexes")
        w=channel(part,b"Weights")
        need(len(ix)==len(w) and np.all(w>=0) and np.isfinite(w).all(),"Invalid weights at "+joint)
        if len(ix)==0: continue
        need(ix.min()>=0 and ix.max()<len(v),"Out of range skin index")
        np.add.at(skin,ix,w)
        np.add.at(count,ix,1)
    worst=np.abs(skin-1).max()
    need(worst<.001 and count.min()>0 and count.max()<=8,f"Unbound vertex or invalid skin weights, max error {worst:g}")
    bind,residual=bind_pose(objects,links)
    return (len(v),triangles,len(bones),int(count.max()),round(float(bounds[2]),2),parent),signature,bind,residual

def rotations(v):
    # XYZ Euler local channels in Blender's FBX export order, applied as
    # Rz @ Ry @ Rx. Matrix distances ignore unimportant full-turn wraps.
    x,y,z=np.moveaxis(np.radians(v),-1,0)
    sx,sy,sz=np.sin(x),np.sin(y),np.sin(z)
    cx,cy,cz=np.cos(x),np.cos(y),np.cos(z)
    return np.stack([cz*cy,cz*sy*sx-sz*cx,cz*sy*cx+sz*sx,
                     sz*cy,sz*sy*sx+cz*cx,sz*sy*cx-cz*sx,
                     -sy,cy*sx,cy*cx],axis=-1).reshape(v.shape[:-1]+(3,3))

def angle(left,right):
    trace=np.sum(left*right,axis=(-1,-2))
    return np.degrees(np.arccos(np.clip((trace-1.)*.5,-1,1)))

def reexport_error(left,right):
    """Stable near zero even with the tiny scale drift of Blender float matrices.

    FBX stores rotations only. IK plans include products of Blender's 32-bit
    rest transforms. A trace-only acos incorrectly reports non-zero angles
    when the intended matrix is a few millionths short of unit length.
    """
    delta=left@right.swapaxes(-2,-1)
    skew=delta-delta.swapaxes(-2,-1)
    sin=np.linalg.norm(skew,axis=(-1,-2))/np.sqrt(2.)
    cos=np.trace(delta,axis1=-2,axis2=-1)-1.
    # Check scale independently, so badly deformed matrices cannot pass.
    if np.max(np.abs(delta@delta.swapaxes(-2,-1)-np.eye(3)))>.0001:
        raise ValueError("Non-rigid FBX export")
    return float(np.max(np.rad2deg(np.arctan2(sin,cos))))

def channels(objects,links,body=None):
    ids,parent=model_map(objects,links)
    if body is not None:
        need(parent.items()<=body.items(),"Animated joints disagree with the character rig")
    nodes={a:(ids[b],prop) for kind,a,b,prop in (r for r in links if len(r)==4) if kind==b"OP" and b in ids}
    inputs={a:(*nodes[b],axis) for kind,a,b,axis in (r for r in links if len(r)==4) if kind==b"OP" and b in nodes}
    curves={}
    times=None
    for line in objects:
        if line.id!=b"AnimationCurve": continue
        key=inputs[line.props[0]]
        ticks=channel(line,b"KeyTime")
        data=channel(line,b"KeyValueFloat")
        if times is None: times=ticks
        need(len(ticks)==len(data) and np.array_equal(ticks,times),"Missing animation keys")
        need(key not in curves,"Duplicate curve")
        curves[key]=data
    need(times is not None and len(times)>10 and times[0]==0,"Animation is empty")
    need(np.max(np.abs(np.diff(times)-TICKS/60))<2,"Animation is not sampled at 60 Hz")
    order=sorted(ids.values())
    need(len(curves)==len(order)*9,"Missing local channels")
    take=np.array([[[curves[name,prop,axis] for axis in (b"d|X",b"d|Y",b"d|Z")]
                   for name in order] for prop in (b"Lcl Translation",b"Lcl Rotation",b"Lcl Scaling")],dtype=float)
    need(np.isfinite(take).all(),"Non-finite key")
    loc,euler,scale=take.transpose(0,1,3,2)
    need(np.max(np.abs(scale-1))<.001,"Unexpected scaling on joint")
    return order,parent,times,loc,rotations(euler)

def palms(objects,links):
    # Recover the wrist's grip point and shaft direction from the actual bind
    # skeleton, independent of the animation exporter's IK calculations.
    ids,_=model_map(objects,links)
    pose=next(n for n in objects if n.id==b"Pose")
    m={}
    for part in pose.elems:
        if part.id!=b"PoseNode": continue
        props={n.id:n.props[0] for n in part.elems}
        node=props[b"Node"]
        if node in ids: m[ids[node]]=np.asarray(props[b"Matrix"]).reshape(4,4).T
    out={}
    def unit(v): return v/np.linalg.norm(v)
    for side in ("l","r"):
        def at(name): return m[name+"_"+side][:3,3]
        forward=unit(at("middle_01")-at("hand"))
        across=at("index_01")-at("pinky_01")
        thumb=unit(across-forward*across.dot(forward))
        normal=np.cross(forward,thumb)
        if normal.dot(at("middle_03")-at("middle_01"))<0: normal=-normal
        local=np.linalg.inv(m["hand_"+side][:3,:3])
        out["hand_"+side]=(local@thumb,local@(forward*8.2+normal*2.6))
    return out

def motion(objects,links,body,stance,holds=None):
    order,parent,times,loc,rot=channels(objects,links,body)
    need(np.max(np.abs(loc[:,0]-loc[:,-1]))<.001,"Local translation seam")
    seam=float(angle(rot[:,0],rot[:,-1]).max())
    need(seam<.1,f"Rotation seam {seam:.2f} deg")
    world={}
    def solve(name):
        if name in world: return world[name]
        j=order.index(name)
        position,axis=loc[j],rot[j]
        if name in parent:
            point,basis=solve(parent[name])
            position=point+np.einsum("ijk,ik->ij",basis,position)
            axis=basis@axis
        world[name]=position,axis
        return position,axis
    samples=np.array([solve(n)[0] for n in CONTACT])
    need(np.max(np.linalg.norm(samples,axis=-1))<300,"Joint is outside character envelope")
    seam_cm=float(np.max(np.linalg.norm(samples[:,0]-samples[:,-1],axis=-1)))
    need(seam_cm<.2,f"World seam {seam_cm:.2f} cm")
    hands=samples[:2]
    distance=float(np.max(np.linalg.norm(hands[:,0:1]-hands,axis=-1)))
    need(distance>(.09 if stance else 5.),f"Static grip ({distance:.2f} cm)")
    jump=float(np.max(np.linalg.norm(np.diff(hands,axis=1),axis=-1)))
    active=sorted(BODY|{f"lowerarm_twist_{i:02d}_{side}" for i in (1,2) for side in "lr"})
    q=rot[[order.index(n) for n in active]]
    delta=angle(q[:,1:],q[:,:-1])
    joint,frame=np.unravel_index(delta.argmax(),delta.shape)
    biggest=delta[joint,frame]
    # Finger, cloth and object metadata cannot turn duplicate body motion into
    # a distinct clip. Hash only the sampled body transforms.
    sig=hashlib.sha256(np.round(q,5).tobytes()+np.round(loc,4).tobytes()).hexdigest()
    report=(len(times),round(distance,3),round(jump,3),round(seam_cm,5),round(seam,5),
            round(float(biggest),2),active[joint],int(frame+1))
    landmarks=[]
    if holds:
        for key,(thumb,pivot) in holds.items():
            point,axes=solve(key)
            landmarks.extend((point+axes@pivot,axes@thumb))
    return report,sig,samples[:,0],q[:,0],np.array(landmarks)


def check(args):
    all_heroes=values("HeroClass")
    casts=dict(zip(all_heroes,starters()))
    clips={}
    for label in ("vigil","aurora"):
        for name in (FBX/(label+"_clips.txt")).read_text().split():
            clips.setdefault(name.split("_")[2],[]).append(name)
    heroes=args.heroes or all_heroes
    need(set(heroes)<=set(casts),"Unknown hero")
    bodies,actions,weapons={}, {}, {}
    backup=ROOT/"Saved/aurora_unfiltered_motion"
    prior=ROOT/"Saved/aurora_before_clearance"
    retargeted=set()
    for manifest in ("aurora_fitted.txt","aurora_grip_fitted.txt"):
        fitted=ROOT/"Saved"/manifest
        if fitted.is_file():retargeted.update(fitted.read_text().split())
    holds=palms(*parse(FBX/"SK_Wizard.fbx",args.reader)) if backup.is_dir() else None
    preserved=[]
    residuals=[]
    base,_=bind_pose(*parse(FBX/"SK_Wizard.fbx",args.reader))
    clip=FBX/"A_Vigil_Tidecaller_Stance.fbx"
    standard=set(model_map(*parse(clip,args.reader))[0].values()) if clip.is_file() else BODY
    faults=[]
    missing=[]
    lines=[]
    def distinct(sigs,sig,name):
        if sig in sigs: faults.append(f"{name} duplicates {sigs[sig]}")
        sigs[sig]=name
    def read(path,fn):
        if not path.is_file():
            missing.append(path.stem)
            return None
        try: return fn(*parse(path,args.reader))
        except Exception as ex:
            faults.append(f"{path.stem}: {type(ex).__name__} {ex}")
            return None
    for hero in heroes:
        kit="SM_Held"+casts[hero]
        sk="SK_"+hero
        weapon=read(UI/(kit+".fbx"),lambda o,c: mesh(o,c,False))
        body=read(FBX/(sk+".fbx"),lambda o,c: mesh(o,c,True))
        if weapon: distinct(weapons,weapon[1],kit)
        if body:
            distinct(bodies,body[1],sk)
            residuals.append(body[3])
            for joint in standard:
                if joint not in body[2] or np.max(np.abs(body[2][joint]-base[joint]))>.001:
                    faults.append(f"{sk} incompatible rest pose on {joint}")
        intro=body[0][:-1] if body else ("",)*5
        rest=None
        if args.bodies_only: continue
        need(len(clips[hero])==4,"Expected four personal clips for "+hero)
        for name in clips[hero]:
            stance=name.endswith("_Stance")
            def measure(o,c): return motion(o,c,body[0][-1] if body else None,stance,holds)
            item=read(FBX/(name+".fbx"),measure)
            if not item: continue
            report,sig,start,rot,palms_now=item
            earlier=backup/(name+".fbx")
            if earlier.is_file():
                old=read(earlier,measure)
                if old:
                    # Pole stabilization preserves the authored grip exactly.
                    # Body clearance and wrist fitting later move the hands. Compare
                    # the two pre-contact versions here. The staged FBX verifier
                    # checks each fitted result against its own transform plan.
                    if name in retargeted:
                        first=read(prior/(name+".fbx"),measure)
                        if first: palms_now=first[4]
                    if palms_now.shape!=old[4].shape: faults.append(f"{name}: duration changed")
                    else:
                        delta=np.linalg.norm(palms_now-old[4],axis=-1)
                        gap,axis=delta[::2].max(),delta[1::2].max()
                        preserved.append((gap,axis))
                        if gap>.01 or axis>.001:
                            faults.append(f"{name}: shaft shifted by {gap:.5f} cm, axis error {axis:.6f}")
            distinct(actions,sig,name)
            if stance: rest=start,rot
            diff="" if rest is None else round(float(np.max(np.linalg.norm(rest[0]-start,axis=-1))),4)
            turn="" if rest is None else round(float(angle(rest[1],rot).max()),4)
            lines.append((hero,*intro,name,*report,diff,turn))
            if rest is not None and (diff>.2 or turn>.2):
                faults.append(f"{name} fails to match stance ({diff} cm, {turn} degrees)")
            if report[5]>args.max_angle:
                faults.append(f"{name} {report[6]} jumps {report[5]} degrees at frame {report[7]}")
            if args.verbose: print(name,report,"stance",diff,turn,flush=True)
    if lines and not args.heroes:
        out=ROOT/"Saved"/("aurora_rig_partial.csv" if args.partial else "aurora_rig_verified.csv")
        with out.open("w",newline="",encoding="utf-8") as csvfile:
            writer=csv.writer(csvfile)
            writer.writerow("hero vertices triangles bones max_influences height_cm clip frames reach_cm "
                            "max_step_cm seam_cm seam_deg max_turn_deg joint joint_step stance_cm stance_deg".split())
            writer.writerows(lines)
    print(f"Distinct FBX data: {len(bodies)} bodies, {len(weapons)} weapons, {len(actions)} animations")
    if residuals:
        print(f"Checked {len(standard)} common joints and all cloth bindings. Worst bind vs time-zero difference {max(residuals):.6f} cm.")
    if lines:
        print("Evaluated",sum(r[7] for r in lines),"frames at 60 Hz. Largest world seam",max(r[10] for r in lines),"cm.")
        print("Largest per-frame grip movement",max(r[9] for r in lines),"cm.")
        print("Largest per-frame joint change",max(r[12] for r in lines),"degrees.")
    if preserved:
        print(f"Checked {len(preserved)} retouched clips against originals. Worst grip error {max(x[0]for x in preserved):.5f} cm.")
    if missing: print(len(missing),"missing:",", ".join(missing[:5]))
    if faults:
        print(len(faults),"faults")
        for why in faults[:18]: print(why)
    return int(bool(faults or (missing and not args.partial)))

if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("heroes",nargs="*")
    cli.add_argument("--partial",action="store_true",help="Allow assets still being generated")
    cli.add_argument("--verbose",action="store_true")
    cli.add_argument("--bodies-only",action="store_true",help="Check geometry, UVs, bindings and weapons only")
    cli.add_argument("--max-angle",type=float,default=60.,help="Largest allowed single-frame joint rotation in degrees")
    cli.add_argument("--reader",type=Path,default=READER)
    sys.exit(check(cli.parse_args()))
