"""Check offhand stow placement against dressed rest-pose FBX geometry.

Run with Python, NumPy, SciPy and Blender's standalone FBX reader. No assets
are modified. Use aurora_offhands_full to inspect the actual animated poses.

The cloth estimate looks for a wider piece of the coat at a nearby height
and depth. It is a local 2.5D silhouette check, not a cloth simulation or a
triangle intersection test. A little contact is expected at the belt loop.
"""
import argparse
import csv
from pathlib import Path
import re
import sys

sys.dont_write_bytecode=True
from aurora_rig_audit import FBX,UI,ROOT,READER,parse,channel,label,np,values
from scipy.spatial import cKDTree

ROLES=("Staff","TwoHanded","Bow","Knives","OneHanded")
PENDANTS=("FogChime","EmberCage","BeaconVane","ReefHarp","Hailglass")
BOOKS=("Lens","Logbook","FerryLedger_Plain","FerryLedger_Fine","FerryLedger_Wondrous")
CARGO=PENDANTS+BOOKS+("TideGlobe",)


def vertices(path,reader):
    objs,_=parse(path,reader)
    block=next(n for n in objs if n.id==b"Geometry")
    # Raw mesh points, before the armature's axis conversion. Match the
    # component-space translation in Unreal, including mirrored Y.
    raw=channel(block,b"Vertices").reshape(-1,3)
    if path.stem.startswith("SK_"):
        # Project only points bound to the garment, belt and legs. The
        # hanging sleeve moves independently, sometimes over the same YZ
        # area as a small portion of an accessory in a side view.
        coverage=np.zeros(len(raw))
        for cluster in objs:
            if cluster.id!=b"Deformer" or cluster.props[2]!=b"Cluster":continue
            if not label(cluster).startswith(("pelvis","spine_","robe_","sash_","lantern_","thigh_","calf_")):continue
            if not any(e.id==b"Indexes" for e in cluster.elems):continue
            coverage[channel(cluster,b"Indexes")]+=channel(cluster,b"Weights")
        raw=raw[coverage>=.5]
    return raw*[1,-1,1]


def seats():
    body=(ROOT/"Source/Gloamdelve/Hero/GloamBody.cpp").read_text()
    table=body.split("const auto FitFor =",1)[1].split("const FFit Fit =",1)[0]
    fit={}
    for who,nums in re.findall(r"(?:case EGloamStance::(\w+)|default):\s*return \{([^}]+)\}",table):
        fit[who or "Staff"]=tuple(map(float,nums.split(",")))
    if set(ROLES)!=set(fit):raise ValueError("Review the belt table and hero stances")
    hang={}
    for n in PENDANTS:
        raw=next(row for row in body.splitlines() if '"SM_Held'+n+'"' in row and "EBeltStyle::Pendant" in row)
        tip=re.search(r"FVector\(([^)]+)\)",raw)
        hang[n]=-1 if float(tip[1].split(",")[-1])>0 else 1
    for n in ("TideGlobe","BottledStorm","PocketOrrery"):
        if not any('"SM_Held'+n+'"' in line and "EBeltStyle::Round" in line for line in body.splitlines()):
            raise ValueError("Missing round vessel shape "+n)
    return fit,hang


def unit(x):
    return x/np.linalg.norm(x)


def mount(vertices,item,seat,hang):
    side,hook,round_width,flat,rear,pitch,facing=seat
    if item in hang:
        z=unit(np.array([-.55*side,.26,1.]))*hang[item]
        x=np.array([side,-.33,0.])
        at=[side*hook,-8.5,97.]
    elif item=="TideGlobe":
        z=np.array([0.,0.,1.])
        x=np.array([side,-.33,0.])
        at=[side*round_width,-8.5,85.]
    else:
        z=unit(np.array([-side*pitch,.08,1.]))
        x=np.array([side,facing,0.])
        at=[side*flat,rear,85.]
    x=unit(x-z*(x@z))
    return vertices@np.vstack((x,np.cross(z,x),z))+at


def check(reader,output):
    fits,hang=seats()
    cases=values("HeroClass")
    motion="".join(p.read_text() for p in (ROOT/"Source/Gloamdelve/Hero").glob("Gloam*Motion.inl"))
    grips=dict(re.findall(r'FName\(TEXT\("SK_(\w+)"\)\), EHold::(\w+),',motion))
    if set(grips)!=set(cases):raise ValueError("Class list and motion grips disagree.")
    items={item:vertices(UI/f"SM_Held{item}.fbx",reader) for item in CARGO}
    rows=[]
    for who in cases:
        role={"Tool":"OneHanded","Maul":"TwoHanded"}.get(grips[who],grips[who])
        seat=fits[role]
        sign=seat[0]
        v=vertices(FBX/f"SK_{who}.fbx",reader)
        belt=v[(v[:,0]*sign>0)&(np.abs(v[:,0])<41)&(v[:,2]>50)&(v[:,2]<116)]
        if len(belt)<12:raise ValueError("Not enough weighted coat points on "+who)
        side=cKDTree(belt[:,1:3])
        surface=cKDTree(belt)
        for item,raw in items.items():
            points=mount(raw,item,seat,hang)
            distance,match=side.query(points[:,1:3],k=12)
            outer=(np.abs(belt[match,0])-distance).max(axis=1)
            free=points[:,0]*sign-outer
            rows.append(dict(actor=who,role=role,item=item,inside_pct=round(float((free<0).mean()*100),3),
                             depth=round(float(max(0,-free.min())),3),nearest=round(float(surface.query(points)[0].min()),3)))
    with output.open("w",newline="") as stream:
        out=csv.DictWriter(stream,fieldnames=list(rows[0]))
        out.writeheader()
        out.writerows(rows)
    for role in ROLES:
        bucket=[r for r in rows if r["role"]==role]
        print(role,len(bucket),"seats, mean silhouette intrusion %.2f%%, max nearest sample %.2fcm"%(
              np.mean([r["inside_pct"] for r in bucket]),max(r["nearest"] for r in bucket)))
    print("Largest overlap",max(rows,key=lambda r:r["inside_pct"]))
    print("Most distant nearest point",max(rows,key=lambda r:r["nearest"]))
    findings=[r for r in rows if r["inside_pct"]>5 or r["nearest"]>1.5 or r["depth"]>4]
    print(len(cases),"heroes",len(items),"mesh variants",len(rows),"seats",len(findings),"for review")
    return int(bool(findings))


if __name__=="__main__":
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--reader",type=Path,default=READER)
    ap.add_argument("--csv",type=Path,default=ROOT/"Saved"/"aurora_belts.csv")
    args=ap.parse_args()
    sys.exit(check(args.reader,args.csv))
