"""Check the continuous parts of the cast's robe and coat shells for perforations.

Use Python with NumPy. Reads the exported FBX, traces each horizontal cloth
cross-section in polar coordinates, and tests for sharp, narrow gaps exposing
the lining beneath. Deliberate openings at the front or back are excluded.
Quarter-turn panel slits on the short armored kilt are intentional and that
different garment construction is not subject to this check.
"""
from pathlib import Path
import argparse
import sys
sys.dont_write_bytecode=True
from aurora_rig_audit import FBX, READER, parse, channel, values
import numpy as np

def radial_surface(triangles,lower,upper):
    depth=720
    points=triangles[(triangles[:,:,2].min(axis=1)<upper)&(triangles[:,:,2].max(axis=1)>lower)]
    a,b=points,points[:,[1,2,0]]
    rows=[]
    for z in np.arange(lower,upper,.35):
        keep=(a[...,2]<z)!=(b[...,2]<z)
        u,w=a[keep],b[keep]
        p=(u+(w-u)*((z-u[:,2])/(w[:,2]-u[:,2]))[:,None]).reshape(-1,2,3)
        # Each triangle contributes a segment with two endpoints.
        t=np.arctan2(p[...,0],-p[...,1])/(np.pi*2)*depth
        delta=t[:,1]-t[:,0]
        t[:,1]=t[:,0]+(delta+depth/2)%depth-depth/2
        radius=np.linalg.norm(p[...,:2],axis=-1)
        line=np.zeros(depth)
        lo=np.ceil(t.min(axis=1)).astype(int)
        hi=np.floor(t.max(axis=1)).astype(int)
        for n in range(max(0,(hi-lo).max()+1)):
            pick=lo+n<=hi
            x=lo[pick]+n
            change=t[pick,1]-t[pick,0]
            k=np.divide(x-t[pick,0],change,out=np.zeros(len(x)),where=np.abs(change)>1e-9)
            outer=radius[pick,0]*(1-k)+radius[pick,1]*k
            np.maximum.at(line,x%depth,outer)
        rows.append(line)
    return np.array(rows)

def check(hero,style,reader):
    objects,_=parse(FBX/f"SK_{hero}.fbx",reader)
    geo=next(o for o in objects if o.id==b"Geometry")
    v=channel(geo,b"Vertices").reshape(-1,3)
    q=channel(geo,b"PolygonVertexIndex")
    t=np.where(q<0,~q,q).reshape(-1,3)
    field=radial_surface(v[t],17 if style==0 else 56,68)
    # Assess the front-side and rear panels separately from the splits.
    # A local radius change of more than two cm reveals a different layer.
    window=np.lib.stride_tricks.sliding_window_view(np.pad(field,((2,2),(7,7)),mode="edge"),(5,15))
    median=np.median(window,axis=(2,3))
    holes=field<median-2.
    edge=64 if style==0 else 103
    holes[:,:edge]=False
    holes[:,-edge:]=False
    if style==2: holes[:,325:395]=False
    return int(holes.sum())

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("heroes",nargs="*")
    ap.add_argument("--reader",type=Path,default=READER)
    ap.add_argument("--verbose",action="store_true")
    args=ap.parse_args()
    suits={n:(0 if n=="Gravebinder" else i%5)for i,n in enumerate(values("HeroClass")) if i%5 in (0,2) or n=="Gravebinder"}
    rows=[]
    for name in args.heroes or suits:
        result=check(name,suits[name],args.reader)
        rows.append(result)
        if result or args.verbose: print(f"{name}: {result} discontinuous samples",flush=True)
    print("Checked",len(rows),"robes and coats. Largest gap count:",max(rows))
    sys.exit(int(max(rows)>4))

if __name__=="__main__": main()
