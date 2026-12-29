"""Check NPC geometry, UV reuse, socket alignment and native 2K sheets.

Run after Tools/blender/aurora_folk.py. Use --partial to audit in-progress
batches. A successful complete run generates the manifest used by Unreal.
"""
from pathlib import Path
import sys
import json
import hashlib
import argparse
import re
sys.dont_write_bytecode=True
from aurora_rig_audit import ROOT,FBX,READER,parse,channel,need,label,mesh,bind_pose
from aurora_art_audit import ENGINE
import numpy as np
from PIL import Image

OUT=FBX/"FolkHD"
CREW=ROOT/"Ahead"/"V6"/"crew"/"Art"
ORIGINAL=ROOT/"Art"/"Export5"/"Companions"
ALLOWED=("Bailiff Bram Choirmaster Corvin Isolt Marrow Orla Pell Priest Runner Tobit Wenna").split()

def groups():
    data=json.loads((CREW/"manifest_crew.json").read_text())
    source={key:CREW for key in data if re.fullmatch(r"SM_Crew(?:Head|Gear)_\w+",key)}
    assert len(source)==48
    for hero in ALLOWED:
        source["SK_"+hero]=ORIGINAL if hero in ("Wenna","Isolt","Corvin") else FBX
    assert len(source)==60
    return source

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def surface(path,reader):
    objects,links=parse(path,reader)
    (_,count),sig=mesh(objects,links,False)
    geo=next(o for o in objects if o.id==b"Geometry" and o.props[2]==b"Mesh")
    vertex=channel(geo,b"Vertices").reshape(-1,3)
    faces=channel(geo,b"PolygonVertexIndex")
    uv=next(o for o in geo.elems if o.id==b"LayerElementUV")
    coords=channel(uv,b"UV").reshape(-1,2)[channel(uv,b"UVIndex")]
    need(np.isfinite(coords).all() and coords.min()>-.001 and coords.max()<1.001,"UV outside atlas")
    need(len(coords)==len(faces)==count*3,"UV count or triangulation differs")
    materials=[label(o) for o in objects if o.id==b"Material"]
    if path.name.startswith("SK_"):
        bind_pose(objects,links)
        need(np.ptp(vertex,axis=0)[2]>130,"Short body")
    return vertex,faces,coords,materials,sig

def compare_pixels(new,old):
    # At pixel centers the original was sampled half a texel from any point
    # on the 2K grid. The four nearest samples should agree on the broad
    # shapes of cloth, skin and hair. Normal maps can change at fine seams.
    with Image.open(old) as before:
        need(before.size==(1024,1024),"Unexpected earlier dimensions")
        ref=np.asarray(before,dtype=np.float32)[...,:3]
    sample=new[...,:3].reshape(1024,2,1024,2,3).mean(axis=(1,3))
    return float(np.abs(sample-ref).mean())

def verify(name,folder,record,reader):
    current=OUT/(name+".fbx")
    original=folder/current.name
    v,ix,uv,mats,sig=surface(current,reader)
    need(mats==record["slots"],"Material slots differ from Blender record")
    need(record["tris"]==len(ix)//3 and len(ix)>4500,"Incomplete mesh")
    replace=True
    if original.is_file():
        old,prev,tex,prior,_=surface(original,reader)
        need(set(mats)==set(prior),"Materials differ from earlier export")
        gap=np.abs(np.array([v.min(0),v.max(0)])-np.array([old.min(0),old.max(0)])).max()
        need(gap<1.0,f"Bounds moved by {gap:.3f} cm")
        if np.array_equal(ix,prev) and old.shape==v.shape:
            offset=np.abs(v-old).max()
            error=np.abs(uv-tex).max()
            replace=bool(offset>.002 or error>.00001)
    if name.startswith("SM_"):
        need(record["bone"]==("head" if "Head_" in name else "spine_04"),"Unexpected socket")
        need(np.abs(np.array([v.min(0),v.max(0)])-np.array([record["low"],record["high"]])).max()<.02,
             "Socket bounds disagree")
    need((ENGINE/("Meshes" if name.startswith("SM_") else "Bodies")/(name+".uasset")).is_file(),"No matching Unreal mesh")
    outputs={current.name:digest(current)}
    errors=[]
    for kind in "CN":
        path=OUT/f"T_{name[3:]}_{kind}.png"
        need((ENGINE/"Bodies"/(path.stem+".uasset")).is_file(),"No matching Unreal texture")
        with Image.open(path) as image:
            need(image.mode=="RGBA" and image.size==(2048,2048),"Expected 2048 square RGBA")
            data=np.asarray(image,dtype=np.float32)
        if kind=="C":
            need(data[...,:3].std()>6 and data[...,3].std()>3,"Missing paint or roughness")
        else:
            norm=np.linalg.norm(data[...,:3]/127.5-1.,axis=-1)
            need(np.abs(norm-1).max()<.012 and data[...,:2].std()>1,"Invalid normal map")
        if not replace and (folder/path.name).is_file():
            e=compare_pixels(data,folder/path.name)
            errors.append(e)
            need(e<11,f"Large disagreement with retained source UVs, {e:.2f} levels")
        outputs[path.name]=digest(path)
    return dict(reimport=replace,slots=mats,files=outputs,triangles=len(ix)//3,
                old_sheet_error=round(max(errors),3) if errors else None),sig

def verify_registry(path):
    """Test the saved asset flags after a UE import, including older sheets."""
    from aurora_rig_audit import values
    from aurora_art_audit import ue_tag
    registry=json.loads(path.read_text(encoding="utf-8-sig"))
    sources=[name[3:]for name in groups()]
    players=values("HeroClass")
    others="Cantor Chime Lampwright Crew_Broad Crew_Old Crew_Round Crew_Slim Crew_Small Crew_Tall".split()
    wanted={f"/Game/Bodies/T_{actor}_{kind}" for actor in sources+players+others for kind in "CN"}
    known={k for k in registry if re.fullmatch("/Game/Bodies/T_.*_[CN]",k)}
    issues=[]
    for key in sorted(wanted|known):
        normal=key.endswith("_N")
        expected={"width":2048,"height":2048,
                  "CompressionSettings":"TC_Normalmap" if normal else "TC_BC7",
                  "LODGroup":"TEXTUREGROUP_CharacterNormalMap" if normal else "TEXTUREGROUP_Character",
                  "MipGenSettings":"TMGS_FromTextureGroup","NeverStream":"False"}
        if key not in registry:
            issues.append(key+" missing")
            continue
        entry=registry[key]
        problems=[k for k,v in expected.items() if ue_tag(entry.get(k))!=ue_tag(v)]
        cap=int(entry.get("MaxTextureSize","0"))
        if 0<cap<2048: problems.append(f"capped at {cap}")
        if problems: issues.append(key+" "+", ".join(problems))
    print(f"{len(known)} actor sheets in registry. {len(players)} heroes, {len(sources)} replaced NPC parts and {len(others)} uncapped actors expected.")
    if issues:
        print(len(issues),"registry problems")
        for issue in issues[:12]:print(issue)
        return 1
    print("Native 2K resolution, compression, normal groups, mip and streaming settings confirmed.")
    return 0

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--reader",type=Path,default=READER)
    ap.add_argument("--partial",action="store_true")
    ap.add_argument("--verbose",action="store_true")
    ap.add_argument("--registry",type=Path,help="Check the post-import UE asset registry instead of Blender output")
    args=ap.parse_args()
    if args.registry:return verify_registry(args.registry)
    sources=groups()
    rows=json.loads((OUT/"folk.json").read_text()) if (OUT/"folk.json").exists() else {}
    need(set(rows)<=set(sources),"Unexpected NPC names")
    done={}
    signatures=set()
    faults=[]
    for name,source in sorted(sources.items()):
        if name not in rows: continue
        try:
            desc,sig=verify(name,source,rows[name],args.reader)
            need(sig not in signatures,"Duplicate mesh")
            for path,h in desc["files"].items():
                need(h not in signatures,"Duplicate asset "+path)
                signatures.add(h)
            signatures.add(sig)
            done[name]=desc
            if args.verbose: print(name,"mesh" if desc["reimport"] else "textures",desc["old_sheet_error"],flush=True)
        except Exception as ex: faults.append(f"{name}: {ex!r}")
    new_meshes=[name for name,desc in done.items() if desc["reimport"]]
    print(f"Verified {len(done)*2} native 2048 sheets and {len(done)} meshes. {len(sources)-len(rows)} pairs pending.")
    print("Meshes to import",len(new_meshes),", ".join(new_meshes))
    scores=[desc["old_sheet_error"] for desc in done.values() if desc["old_sheet_error"] is not None]
    if scores: print("Worst mean difference against original UV paint and normals",max(scores),"of 255")
    for fault in faults: print(fault)
    if faults or (not args.partial and len(done)!=len(sources)): return 1
    if len(done)==len(sources):
        (OUT/"verified.json").write_text(json.dumps(done,indent=1,sort_keys=True))
    return 0

if __name__=="__main__": sys.exit(main())
