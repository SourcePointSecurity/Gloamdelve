"""Measure and validate the six socketed accessory FBXs and their inventory art.

    python -B Tools/aurora_relic_audit.py --publish
    python -B Tools/aurora_relic_audit.py --with-imports

The Blender exporter writes exclusively to Saved/aurora_relics. Publishing
copies a complete, validated set to Art/Export and writes the UE import list.
"""
from pathlib import Path
import argparse
import hashlib
import json
import shutil

from aurora_rig_audit import ROOT, READER, UI, parse, mesh, channel, label, need, np
from PIL import Image

TIPS={
    "FogChime":(0,0,-30), "BeaconVane":(0,-19,19), "EmberCage":(0,0,-34),
    "MoonTarge":(10,-4,0), "ReefHarp":(0,0,28), "Hailglass":(0,0,34)
}
STAGE=ROOT/"Saved/aurora_relics"


def check_fbx(path, name, reader):
    objects,links=parse(path,reader)
    (count,triangles),signature=mesh(objects,links,False)
    need(2000<triangles<10500,"Unexpected triangle count")
    geo=next(n for n in objects if n.id==b"Geometry")
    slots=[label(n) for n in objects if n.id==b"Material"]
    need(0<len(slots)<=5 and len(set(slots))==len(slots),"Unexpected material count")
    for slot in slots:
        need((ROOT/"Content/Materials"/("MI_"+slot+".uasset")).is_file(),"Missing material "+slot)
    # UE imports the models in centimetres, mirroring Y. Check socket/tip
    # contact independently of the Blender builders, including static UVs.
    v=channel(geo,b"Vertices").reshape(-1,3)*[1,-1,1]
    poly=channel(geo,b"PolygonVertexIndex")
    need(np.array_equal(np.flatnonzero(poly<0),np.arange(2,len(poly),3)),"Non-triangle in mesh")
    a,b,c=v[np.where(poly<0,~poly,poly).reshape(-1,3)].transpose(1,0,2)
    area=np.linalg.norm(np.cross(b-a,c-a),axis=1)/2
    need(area.min()>1.e-5,"Degenerate triangle")
    uv=next(n for n in geo.elems if n.id==b"LayerElementUV")
    uv_index=channel(uv,b"UVIndex")
    coords=channel(uv,b"UV").reshape(-1,2)
    need(len(uv_index)==len(poly) and uv_index.min()>=0 and uv_index.max()<len(coords),"Invalid UV index")
    need(np.isfinite(coords).all() and np.ptp(coords,axis=0).min()>0,"Flat or non-finite UV")
    minimum,maximum=v.min(axis=0),v.max(axis=0)
    dims=maximum-minimum
    need(dims.min()>5 and 30<=dims.max()<=55,"Centimetre bounds invalid")
    gap=float(np.linalg.norm(v-TIPS[name],axis=1).min())
    need(gap<1.75,f"Tip misses accessory by {gap:.3f} cm")
    if name=="MoonTarge":
        need(-9<minimum[0]<-5 and 8<maximum[0]<12 and np.all(dims[1:]>40),"Forearm straps or shield missing")
    else:
        hand=v[abs(v[:,2])<=5.8,:2]
        need(len(hand)>60 and np.linalg.norm(hand,axis=1).max()<2.5,"Palm grip blocked")
        need(np.max(np.abs(hand.min(axis=0)+hand.max(axis=0)))<.4,"Palm grip off centre")
    return dict(vertices=count,triangles=triangles,materials=slots,
                min=minimum.round(3).tolist(),max=maximum.round(3).tolist(),
                dimensions=dims.round(3).tolist(),tip=TIPS[name],tip_gap_cm=round(gap,3),
                geometry_sha256=signature)


def check_png(path):
    with Image.open(path) as pic:
        need(pic.size==(1152,1152) and pic.mode=="RGBA","Expected native RGBA 1152")
        values=np.asarray(pic)
        alpha=values[:,:,3]
        bbox=pic.getchannel("A").getbbox()
        need(bbox is not None,"Blank icon")
        margin=min(bbox[0],bbox[1],1152-bbox[2],1152-bbox[3])
        partial=int(np.count_nonzero((alpha>0)&(alpha<255)))
        cover=float(np.mean(alpha>=128))
        need(38<=margin<=65,"Clipping or excess padding")
        need(partial>500 and .10<cover<.85,"No antialiasing or invalid alpha")
        return dict(dimensions=pic.size,margin=margin,coverage=round(cover,4),antialiased=partial,
                    pixel_sha256=hashlib.sha256(values.tobytes()).hexdigest())


def check(args):
    folder=STAGE if args.publish or args.staged else UI
    records={}
    names=[]
    paths=[]
    for name in TIPS:
        fbx=folder/("SM_Held"+name+".fbx")
        png=folder/("T_Item_"+name+".png")
        data=check_fbx(fbx,name,args.reader)
        icon=check_png(png)
        records[name]=dict(mesh=data,icon=icon)
        paths.extend((fbx,png))
        names.extend((fbx.stem,png.stem))
        if args.with_imports:
            for lib,file in (("Meshes",fbx),("Icons",png)):
                ue=ROOT/"Content"/lib/(file.stem+".uasset")
                need(ue.is_file() and ue.stat().st_size>128,"Missing or empty import "+str(ue))
                need(ue.stat().st_mtime+2>=file.stat().st_mtime,"Older UE import "+str(ue))
        print(name,data["triangles"],data["materials"],data["min"],data["max"],data["dimensions"],
              f"tip gap {data['tip_gap_cm']:.2f} cm, {icon['coverage']:.1%} cover")
    need(len(set(t["mesh"]["geometry_sha256"] for t in records.values()))==6,"Duplicate geometry")
    need(len(set(t["icon"]["pixel_sha256"] for t in records.values()))==6,"Duplicate icon")
    if args.publish:
        for path in paths:
            shutil.copy2(path,UI/path.name)
        (ROOT/"Saved/aurora_relics.txt").write_bytes(("\n".join(names)+"\n").encode("utf-8"))
    (ROOT/"Saved/aurora_relics.json").write_bytes((json.dumps(records,indent=2)+"\n").encode("utf-8"))
    print("Verified",len(records),"grips,",len(paths),"files",("and imports" if args.with_imports else ""))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument("--publish",action="store_true")
    mode.add_argument("--staged",action="store_true")
    mode.add_argument("--with-imports",action="store_true")
    parser.add_argument("--reader",type=Path,default=READER)
    check(parser.parse_args())
