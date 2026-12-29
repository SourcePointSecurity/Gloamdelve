"""Re-render the original sculpted UI assets with native supersampling, in bounded batches.

Run as a Blender background process via blender_gate.py. All arguments after --.
--catalog audits source availability. --group NAME --range START STOP --gpu --resume
outputs into Art/Export with an import manifest and render record under Saved.
Older PNG masters are backed up only when a validated new render replaces one.
"""
import argparse
import json
import math
import os
from pathlib import Path
import shutil
import struct
import sys
import time
from functools import partial

sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
sys.path[:0]=[str(HERE),str(HERE.parent)]
import bpy
import kit_common as kc
import kit_icons as ki
import aurora_icons as aurora
from aurora_icons import C,base
from aurora_render import configure

OUT=ROOT/"Art"/"Export"
SAVE=ROOT/"Saved"
OLD=SAVE/"BeforeVigil"/"SmallIcons"
SCULPTS=("aurora_abilities","aurora_pairs","reach_symbols","vigil_symbols","original","armour","part4","keepers","forge_items","jewels")
SIZE=1152

def stock(group):
    # (style, builder details). Blender's two original icon renderers have distinct lighting.
    rows={}
    C.ICONS.clear()
    if group=="jewels":
        import reach_armour as gear
        for i in range(len(gear.PEOPLE)):
            for j,name in enumerate(gear.gear(i)):
                if j>=25:
                    rows["T_Item_"+name]=(partial(gear.artifact,i=i,j=j),15,10,0,"Brass")
        assert len(rows)==250
        return rows
    if group=="forge_items":
        import vigil_forge_art
        return vigil_forge_art.stock()
    if group=="keepers":
        import gate_icons_hd
        return gate_icons_hd.stock()
    if group.startswith("aurora_"):
        aurora.define(group.endswith("pairs"))
    if group=="reach_symbols":base.define()
    if group=="vigil_symbols":base.V.define()
    if group=="part4":
        import art4b_icons_paths,art4b_icons_things
        entries=dict(C.ICONS)
        C.ICONS.clear()
        C.ICONS.update({("T_Icon_"+n if not n.startswith("T_") else n):v for n,v in entries.items()})
    if group=="original":
        for prefix,books in [("T_Item_",ki.ITEMS),("T_Spell_",ki.SPELLS)]:
            for n,op in books.items():rows[prefix+n]=(*op,ki.MAIN.get(n,"Brass"))
        for prefix,books in C.m2.KINDS.values():
            if prefix.startswith(("T_Class","T_Portrait","T_Figure")):continue
            for n,op in books.items():rows[prefix+n]=(*op,C.m2.BRASS)
        import vigil_gear as vg
        for i,row in enumerate(vg.PIECES):
            for j,n in enumerate(row.split()+[vg.FOURTH[i]]):
                rows["T_Item_"+n]=(partial(vg.icon,i=i,j=j),20,12,-36 if j<3 or j==9 else 0,"Brass")
    if group=="armour":
        import reach_armour as gear
        for i in range(20):
            for j,n in enumerate(gear.gear(i)):
                rows["T_Item_"+n]=(partial(gear.artifact,i=i,j=j),15 if i%5!=4 or j>=9 else 72,10,-32 if j<9 else 0,"Brass")
    for n in C.ICONS:rows[n]=None
    return rows

def size(p):
    if not p.is_file():return (0,0)
    with p.open("rb") as f:
        h=f.read(24)
    return struct.unpack(">II",h[16:24]) if len(h)==24 and h.startswith(b"\x89PNG") else (0,0)

def snapshot():
    owned=set()
    groups={}
    for group in SCULPTS:
        names=sorted(stock(group))
        print("SYMBOL CATALOG",group,len(names),flush=True)
        groups[group]=names
        owned.update(names)
    pending={p.stem for p in (ROOT/"Content"/"Icons").glob("T_*.uasset") if not p.stem.startswith(("T_Action_","T_Figure_","T_Portrait_","T_Class_")) and min(size(OUT/(p.stem+".png")))<1080}
    groups["unclaimed"]=sorted(pending-owned)
    print("SYMBOL CATALOG unclaimed",len(groups["unclaimed"]),flush=True)
    (SAVE/"symbol_sources.json").write_text(json.dumps(groups,indent=2))

def install_stage(gpu):
    reset,setup=kc.reset_scene,kc.setup_render
    scene=reset()
    # Standard factory startup and object material setup, reused in this job only.
    # Avoid reinitializing Cycles and rebuilding material nodes for every cast.
    scene.render.engine="CYCLES"
    configure(gpu)
    device=scene.cycles.device
    def fresh():
        scene.camera=None
        scene.world=None
        remove=list(bpy.data.objects)+list(bpy.data.worlds)+list(bpy.data.lights)+list(bpy.data.cameras)+list(bpy.data.meshes)
        if remove:bpy.data.batch_remove(ids=remove)
        return scene
    def stage(*a,**kw):
        result=setup(*a,**kw)
        result.render.threads=4
        result.cycles.device=device
        result.render.use_persistent_data=True
        result.cycles.use_denoising=True
        result.cycles.denoiser="OPTIX" if device=="GPU" else "OPENIMAGEDENOISE"
        if hasattr(result.cycles,"denoising_use_gpu"):result.cycles.denoising_use_gpu=device=="GPU"
        result.render.image_settings.compression=45
        return result
    kc.reset_scene=fresh
    kc.setup_render=stage
    return device

def main(opt):
    if opt.catalog:
        snapshot()
        return
    jobs=stock(opt.group)
    left,right=opt.range or (0,len(jobs))
    assert 0<=left<right<=len(jobs)
    names=list(jobs)[left:right]
    if opt.only:
        wanted=set(Path(opt.only).read_text(encoding="utf-8-sig").splitlines())
        names=[n for n in names if n in wanted]
    assert names
    key=opt.manifest or "hd_"+opt.group+"_"+str(left)+"_"+str(right)
    assert key.replace("_","").isalnum()
    work=SAVE/"SymbolStage"/key
    work.mkdir(parents=True,exist_ok=True)
    OLD.mkdir(parents=True,exist_ok=True)
    start=time.perf_counter()
    device=install_stage(opt.gpu)
    reports={}
    done=0
    print("SYMBOL STAGE",key,len(names),device,"samples",opt.samples,flush=True)
    for i,n in enumerate(names):
        assert n.startswith("T_") and n.replace("_","").isalnum()
        dest=OUT/(n+".png")
        if opt.resume and min(size(dest))>=SIZE:continue
        p=work/dest.name
        if jobs[n] is None:
            meta=C.render(n,str(p),size=SIZE,samples=opt.samples,threads=4)
        else:
            bad=ki.render_icons([(n,jobs[n])],str(work),"",size=SIZE,samples=opt.samples)
            meta={"bad":bad}
        if size(p)!=(SIZE,SIZE) or p.stat().st_size<2500:raise RuntimeError("Bad render "+n)
        reports[n]=meta
        if meta["bad"]: print("SYMBOL REVIEW",n,meta["bad"],flush=True)
        if not opt.preview:
            backup=SAVE/"BeforeVigil"/"EdgeOn" if opt.group=="jewels" else OLD
            backup.mkdir(parents=True,exist_ok=True)
            if dest.exists() and not (backup/dest.name).exists():shutil.copy2(dest,backup/dest.name)
            os.replace(p,dest)
        done+=1
        if done<5 or done%10==0:
            (SAVE/(key+".json")).write_text(json.dumps(reports,indent=2))
            duration=time.perf_counter()-start
            print("SYMBOL PROGRESS",i+1,len(names),n,round(duration,2),round(duration/done,2),device,flush=True)
    assert all(min(size((work if opt.preview else OUT)/(n+".png")))>=SIZE for n in names)
    (SAVE/(key+".json")).write_text(json.dumps(reports,indent=2))
    (SAVE/(key+".txt")).write_text("\n".join(names)+"\n")
    print("SYMBOL DONE",key,len(names),done,round(time.perf_counter()-start,2),flush=True)

if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--catalog",action="store_true")
    cli.add_argument("--preview",action="store_true",help="Render in Saved/SymbolStage only")
    cli.add_argument("--resume",action="store_true")
    cli.add_argument("--gpu",action="store_true")
    cli.add_argument("--samples",type=int,default=16)
    cli.add_argument("--group",choices=SCULPTS,default=SCULPTS[0])
    cli.add_argument("--range",type=int,nargs=2)
    cli.add_argument("--only")
    cli.add_argument("--manifest")
    main(cli.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []))
