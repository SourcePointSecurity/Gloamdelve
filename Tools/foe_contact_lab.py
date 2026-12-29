"""Measure enemy articulation directly from the exported FBX files.

Run python -B Tools/foe_contact_lab.py. Requires NumPy, SciPy and Blender's
binary fbx2json.py. Override its path with --reader. No Unreal instance or
re-export is needed. This reads the 156 modular enemy rigs, excluding the
earlier 37 custom actors. A CSV of bind heights and sampled attachment gaps
goes in Saved. Gaps are upper bounds from deterministic surface samples.
"""
from pathlib import Path
import argparse
import csv
from functools import lru_cache
import re
import sys
import zlib
from aurora_rig_audit import ROOT, UI, READER, channel, np, parse
from scipy.spatial import cKDTree

CODE=ROOT/"Source/Gloamdelve/Foes"
MESH=ROOT/"Content/Meshes"
FAMILIES={
    "TarAdmiral":{"Head","Arm","Hip"},
    "ScrewPine":{"Arm","Hip"},
    "IronHarpoon":{"Arm","Spine"},
    "SkiffOfMirrors":{"Arm","Spine"},
    "OssifiedWhaler":{"Arm","Spine"},
    "FloeBreaker":{"Arm","Spine"},
    "PetalRonin":{"Arm","Hip"},
    "WellSinger":{"HangBack"},
    "GlassScorpion":{"Pincer","Hip"},
    "SaltMatron":{"Pincer","Spine","Hip"},
    "PaperKite":{"Wing"},
    "ChoirMask":{"Hang"},
}


def require(ok,reason):
    if not ok:
        raise ValueError(reason)


@lru_cache(maxsize=96)
def geometry(name,reader,probe):
    """Read all face indices and vertices; densify selected surfaces by area."""
    path=UI/(name+".fbx")
    require(path.is_file(),f"missing source {path}")
    require((MESH/(name+".uasset")).is_file(),f"missing imported mesh {name}")
    try:
        objects,_=parse(path,reader)
        shapes=[n for n in objects if n.id==b"Geometry"]
        require(len(shapes)==1,f"expected one shape in {path}, found {len(shapes)}")
        raw=channel(shapes[0],b"Vertices").reshape(-1,3)*[1,-1,1]
        poly=channel(shapes[0],b"PolygonVertexIndex")
    except (ValueError,IndexError,StopIteration,OSError) as e:
        raise ValueError(f"invalid FBX {path}: {e}") from e
    require(len(raw)>3 and np.isfinite(raw).all() and np.ptp(raw,axis=0).min()>0,f"invalid extents in {name}")
    ends=np.flatnonzero(poly<0)
    indices=np.where(poly<0,~poly,poly)
    require(len(ends)>0 and ends[-1]==len(poly)-1 and indices.min()>=0 and indices.max()<len(raw),
            f"invalid polygon index in {name}")
    starts=np.r_[0,ends[:-1]+1]
    counts=ends-starts+1
    require(counts.min()>=3,f"short face in {name}")
    if not probe:
        return raw
    faces=[]
    for i in range(1,counts.max()-1):
        selected=starts[counts>i+1]
        faces.append(np.column_stack([indices[selected],indices[selected+i],indices[selected+i+1]]))
    tri=raw[np.vstack(faces)]
    areas=np.linalg.norm(np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0]),axis=1)
    require(areas.sum()>0,f"all faces are degenerate in {name}")
    rng=np.random.default_rng(zlib.crc32(name.encode("utf8")))
    chosen=rng.choice(np.arange(len(areas)),14000,p=areas/areas.sum())
    uv=rng.random((len(chosen),2))
    uv[uv.sum(axis=1)>1]=1-uv[uv.sum(axis=1)>1]
    dots=tri[chosen,0]+uv[:,:1]*(tri[chosen,1]-tri[chosen,0])+uv[:,1:]*(tri[chosen,2]-tri[chosen,0])
    return np.vstack((raw,dots))


def rot(pitch=0,yaw=0,roll=0):
    a=np.deg2rad([pitch,yaw,roll])
    cp,cy,cr=np.cos(a)
    sp,sy,sr=np.sin(a)
    return np.array([[cp*cy,-sy,-sp*cy],[cp*sy,cy,-sp*sy],[sp,0,cp]]) @ np.array([
        [1.,0.,0.],[0.,cr,sr],[0.,-sr,cr]])


def vec(s):
    return np.array([float(x.strip().removesuffix("f")) for x in s.split(",")])


def poses(kind,joint):
    """Local pitch, yaw and roll probes from GloamPuppet's movement range."""
    if joint not in FAMILIES.get(kind,()):
        return ()
    if joint=="Pincer":
        return [(x,0,0) for x in (0,8,17,25,30,38)]
    if joint=="Wing":
        return [(0,0,x) for x in (-68,-48,-28,-14,0,14,28,40)]
    if joint in ("Hang","HangBack"):
        return [(0,x,0) for x in (-18,-12,0,12,18)]
    if joint=="Arm":
        return [(x,0,-y) for x,y in ((0,0),(-20,3),(10,3),(25,7),(36,12),(48,17),(54,20),(32,35),(0,35),(-18,12))]
    if joint=="Head":
        return [(x,y,0) for x,y in ((-15,-26),(-5,0),(0,0),(10,16),(16,-22),(22,26))]
    if joint=="Hip":
        return [(x,0,0) for x in (-18,0,18)]
    if joint=="Spine":
        return [(0,x,0) for x in (-12,0,12)]
    raise ValueError(f"no pose probes for {kind}.{joint}")


def rig(kind,body,reader):
    setup=re.search(r"EGloamGait::(\w+), .*?Row.Speed, ([-\d.]+)f,",body)
    require(setup,f"missing gait or body height in {kind}")
    base=np.array([0.,0.,float(setup[2])])
    transforms={}
    rows=[]
    seen=set()
    surfaces=set()
    backups=set()
    segments=set()
    sampled=set()
    body_tree=None
    def add(label,role,mesh,at,local,offset,sign=1,scale=1.):
        nonlocal body_tree
        require(label not in seen,f"duplicate joint {kind}.{label}")
        seen.add(label)
        transforms[label]=(at,local)
        samples=poses(kind,role)
        points=geometry(mesh,reader,bool(samples) or role=="Body" and kind in FAMILIES)
        xyz=((points*[1,sign,1]*scale)+offset)@local.T+at
        if role=="Body" and kind in FAMILIES:
            body_tree=cKDTree(xyz)
        if role not in ("Hip","Knee"):
            surfaces.add(mesh)
        gap=0.
        for p,y,r in samples:
            require(body_tree is not None,f"missing torso before child {kind}.{label}")
            image=(xyz-at)@rot(p,y*sign,r*sign).T+at
            gap=max(gap,float(body_tree.query(image,distance_upper_bound=10.)[0].min()))
        if samples:
            sampled.add(role)
        rows.append((kind,label,mesh,round(float(xyz[:,2].min()),3),len(samples),round(gap,3)))
    for line in body.splitlines():
        if "Body.Part(" in line:
            joint,mesh,backup=re.findall(r'TEXT\("(\w+)"\)',line)
            require((MESH/(backup+".uasset")).is_file(),f"missing fallback {kind}.{joint} -> {backup}")
            backups.add(backup)
            vectors=[vec(s) for s in re.findall(r'FVector\(([^)]+)\)',line)]
            require(len(vectors) in (1,3),f"unsupported transform {kind}.{joint}")
            offset,seat=vectors[1:] if len(vectors)==3 else (np.zeros(3),np.zeros(3))
            spec=re.search(r'(false|true)(?:, ([\-\d.]+)f)?',line)
            pair=spec and spec[1]=="true"
            turn=rot(float(spec[2]) if spec and spec[2] else 0)
            for side in (("R","L") if pair else ("",)):
                sign=-1 if side=="L" else 1
                mirror=[1,sign,1]
                parent="Wing"+side if joint=="WingTip" else "Body"
                if joint=="Body":
                    pivot,rotation=base,np.eye(3)
                else:
                    require(parent in transforms,f"{kind}.{joint} before parent {parent}")
                    pivot,rotation=transforms[parent]
                add(joint+side,joint,mesh,pivot+rotation@(offset*mirror),rotation@turn,seat*mirror,sign)
        elif "Body.Legs(" in line:
            fields=re.sub(r'TEXT\("(\w+)"\)',r'\1',line.strip()[10:-2]).split(', ')
            require(len(fields)==8,f"unsupported legs in {kind}")
            count=int(fields[0])
            require(count in (2,4,6,8),f"unexpected leg count {kind}: {count}")
            spread,span,height=vec(",".join(fields[1:4]))
            upper,lower=fields[4],fields[6]
            top,bottom=float(fields[5][:-1]),float(fields[7][:-1])
            for mesh,length in ((upper,top),(lower,bottom)):
                xyz=geometry(mesh,reader,False)
                require(abs(xyz[:,2].min()+length)<.02 and abs(xyz[:,2].max())<.02,
                        f"{kind}: {mesh} actual length differs from {length}")
                segments.add(mesh)
            many=count>=4
            thigh=height*(.67 if many else .52)
            shin=height*(.65 if many else .54)
            for i in range(count):
                sign=1 if i%2 else -1
                along=1-2*(i//2)/(count//2-1) if many else 0.
                yaw=sign*(90-38*along) if many else 0.
                hip=np.array([spread*along,span*sign,height])
                turn=rot(56. if many else 20.,yaw)
                add("Hip"+str(i),"Hip",upper,hip,turn,np.zeros(3),sign,thigh/top)
                knee=hip+turn@np.array([0.,0.,-thigh])
                add("Knee"+str(i),"Knee",lower,knee,turn@rot(-69. if many else -39.),np.zeros(3),sign,shin/bottom)
    require("Body" in seen and len(seen)>=2,f"incomplete {kind} body")
    require(sampled==FAMILIES.get(kind,set()),f"unprobed joints on {kind}: {FAMILIES.get(kind,set())-sampled}")
    return rows,surfaces,backups,segments


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--reader",type=Path,default=READER)
    options=parser.parse_args()
    require(options.reader.is_file(),f"cannot open Blender's fbx2json.py at {options.reader}, pass --reader with its actual path")
    all_rows=[]
    species=set()
    surfaces=set()
    backups=set()
    segments=set()
    bindings=0
    for filename,target in (("GloamGateBodies.cpp",60),("GloamSeaBodies.inl",96)):
        text=(CODE/filename).read_text(encoding="utf8")
        found=re.findall(r"void AGloam(\w+)::BuildBody\(\)\s*\{([^}]+)\}",text)
        require(len(found)==target,f"{filename}: expected {target} modular rigs, found {len(found)}")
        for kind,body in found:
            require(kind not in species,f"duplicate rig {kind}")
            species.add(kind)
            bindings+=body.count("Body.Part(")
            rows,shapes,spares,limbs=rig(kind,body,options.reader)
            all_rows.extend(rows)
            surfaces.update(shapes)
            backups.update(spares)
            segments.update(limbs)
    bodies=[v for v in all_rows if not v[1].startswith(("Hip","Knee"))]
    feet=[v for v in all_rows if v[1].startswith("Hip")]
    require(set(FAMILIES)<=species,"missing checks for "+str(sorted(set(FAMILIES)-species)))
    expected=(156,621,787,276,1339,619,12,36)
    counts=(len(species),bindings,len(bodies),len(feet),len(all_rows),len(surfaces),len(segments),len(backups))
    require(counts==expected,f"check rig coverage: found {counts}, expected {expected}")
    out=ROOT/"Saved/FoeContacts.csv"
    out.parent.mkdir(parents=True,exist_ok=True)
    with out.open("w",newline="",encoding="utf8") as f:
        writer=csv.writer(f)
        writer.writerow(("actor","joint","mesh","lowest_cm","probe_count","worst_sampled_gap_cm"))
        writer.writerows(all_rows)
    print(f"{len(species)} rigs, {bindings} bindings, {len(bodies)} mounted parts, {len(feet)} jointed legs")
    print(f"{len(surfaces)} native shapes, {len(segments)} leg segments, {len(backups)} fallback names")
    probed=[v for v in all_rows if v[4]]
    print(f"{len(FAMILIES)} corrected actors, {len(probed)} attachment points, {sum(r[4] for r in probed)} pose probes, "
          f"max sampled gap {max(r[5] for r in probed):.2f} cm")
    print(f"Minimum nonleg rest height {min(r[3] for r in bodies):.2f} cm. Report {out}")
    issues=[f"{actor}.{joint} intersects the floor at {low:.2f} cm" for actor,joint,_,low,_,_ in bodies if low<-.02]
    issues.extend(f"{actor}.{joint} attachment gap {dist} cm" for actor,joint,_,_,_,dist in probed if dist>4.)
    require(not issues,"\n".join(issues))


if __name__=="__main__":
    try:
        main()
    except ValueError as e:
        sys.exit(str(e))
