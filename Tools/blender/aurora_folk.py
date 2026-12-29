"""Bake the 60 non-player character parts whose source sheets were 1024 square.

Run headless via Tools/blender_gate.py. The 48 crew pieces reuse the original
procedural kit in Ahead/V6/crew. The nine older models use make_people and the
three companion bodies use the light topology of art4b_companions_people.
Native 2048 colour/roughness and normal masters go under Art/Bodies/FolkHD.
Copies of the earlier sources are never changed.
"""
import argparse
import gc
import json
from pathlib import Path
import sys
import time

sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
CREW=ROOT/"Ahead"/"V6"/"crew"
BASE=ROOT/"Art"/"Bodies"
OUT=BASE/"FolkHD"
sys.path[:0]=[str(HERE),str(HERE.parent),str(CREW/"Tools")]
import numpy as np
import kit_people as K
import people3
import make_people
import kit_common
from aurora_people import LocalClay
from aurora_rig_audit import parse,channel,READER
# Import the local shared kit before the legacy crew kit. A historical search
# path in that kit points to a separate development machine.
import crew_core
import crew_heads as H
import crew_gear as G
import art4b_companions_people as companions

K.ART=str(BASE)
K.WORK=str(BASE/"Work")
companions.HOME=str(OUT)
TRADERS=tuple(make_people.ONE_K)
FRIENDS=tuple(companions.FIGURES)
HEADS=tuple("SM_CrewHead_"+n for n in H.HEADS)
GEAR=tuple("SM_CrewGear_"+n for n in G.GEAR)
IDS=TRADERS+FRIENDS+HEADS+GEAR
assert len(IDS)==len(set(IDS))==60

def source(name):
    if name in HEADS+GEAR: return CREW/"Art"/(name+".fbx")
    if name in FRIENDS: return ROOT/"Art"/"Export5"/"Companions"/(name+".fbx")
    return BASE/(name+".fbx")

def reuse_atlas(fig):
    """When face topology agrees, bake directly on the original corner UVs."""
    old=source(fig.name)
    if not old.is_file(): return "no local FBX"
    objects,_=parse(old,READER)
    mesh=next(o for o in objects if o.id==b"Geometry" and o.props[2]==b"Mesh")
    ix=channel(mesh,b"PolygonVertexIndex")
    ix=np.where(ix<0,~ix,ix)
    data=fig.obj.data
    if len(ix)!=len(data.loops): return "face count changed"
    target=np.empty(len(ix),np.int32)
    data.loops.foreach_get("vertex_index",target)
    if not np.array_equal(ix,target): return "corner order changed"
    atlas=next(o for o in mesh.elems if o.id==b"LayerElementUV")
    uv=channel(atlas,b"UV").reshape(-1,2)[channel(atlas,b"UVIndex")]
    assert np.isfinite(uv).all() and uv.min()>-.001 and uv.max()<1.001
    data.uv_layers[0].data.foreach_set("uv",np.ascontiguousarray(uv,np.float32).ravel())
    data.update()
    return "reused source UVs"

def bake(fig):
    rng=np.random.default_rng(7059)
    for part in fig.pieces:
        accelerated=LocalClay(part.clay)
        accelerated.verify(part.clay,rng)
        part.clay=accelerated
    fig.source_uvs=reuse_atlas(fig)
    K.say(fig.name+" "+fig.source_uvs)
    original_bake(fig,2048,str(OUT))

original_bake=K.Figure.bake
K.Figure.bake=lambda fig,size,folder: bake(fig)

def render(name):
    if name in FRIENDS:
        # Preserve LOD and parent bones. Rebuilding the hero-sized alternate
        # version here would not match the default companion's UVs.
        obj=companions.FIGURES[name]()
        fig=companions.grade(obj,name,companions.LIGHT,2048)
        fig.export(str(OUT))
        record={}
    elif name in TRADERS:
        fig=people3.FIGURES[name]()
        fig.build(make_people.BUDGET[name])
        bake(fig)
        fig.export(str(OUT))
        record={}
    else:
        key=name.rsplit("_",1)[1]
        if name in HEADS:
            rig,J,fig=H.head(key)
            H.HEADS[key](fig,J)
            bone,budget="head",H.BUDGET
        else:
            rig=K.Rig()
            fig=K.Figure(name,rig)
            G.GEAR[key](fig,rig.at,G.Back(key))
            bone,budget="spine_04",9500 if key=="Dunns" else 7000
        record=crew_core.finish_static(fig,bone,budget,2048,str(OUT))[name]
    record["source_uvs"]=fig.source_uvs
    record["slots"]=[m.name.split(".")[0] for m in fig.obj.data.materials]
    record["tris"]=len(fig.obj.data.loop_triangles)
    assert record["slots"] and record["tris"]>0
    return record

def valid(name):
    for ch in "CN":
        file=OUT/("T_"+name[3:]+"_"+ch+".png")
        if not file.is_file() or file.stat().st_size<10000: return False
        with file.open("rb") as fp:
            header=fp.read(26)
            fp.seek(-12,2)
            if b"IEND" not in fp.read(): return False
        if header[16:24]!=b"\0\0\x08\0"*2: return False
    return (OUT/(name+".fbx")).is_file()

def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("names",nargs="*")
    cli.add_argument("--skip",action="store_true")
    args=cli.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])
    names=args.names or IDS
    assert names and set(names)<=set(IDS)
    OUT.mkdir(parents=True,exist_ok=True)
    manifest=OUT/"folk.json"
    rows=json.loads(manifest.read_text()) if manifest.is_file() else {}
    for name in names:
        if args.skip and name in rows and valid(name): continue
        K.say("Folk baking "+name)
        start=time.perf_counter()
        record=render(name)
        assert valid(name),name
        rows[name]=record
        for target,data in [(manifest,rows),(OUT/"slots.json",{k:v["slots"] for k,v in rows.items()})]:
            pending=target.with_suffix(".pending")
            pending.write_text(json.dumps(data,indent=1,sort_keys=True))
            pending.replace(target)
        K.say(f"Folk ready {name}, {len(rows)}/60, {time.perf_counter()-start:.1f} s")
        gc.collect()

if __name__=="__main__": main()
