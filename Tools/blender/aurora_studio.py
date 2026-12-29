"""Full portrait stage, designed to run via Tools/blender_gate.py.

--optix requests process-local NVIDIA rendering, with a CPU fallback.
--benchmark measures the same 1152 square pose in the two Cycles backends.
Original exports remain unchanged until the staged files are verified.
"""
from pathlib import Path
import gc
import argparse
import sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import aurora_actions as A
import aurora_people as N
import coast_people as C
import vigil_figures as V
import bpy

ROOT=Path(A.K.ROOT)
OUT=ROOT/"Saved"/"aurora_previews"
OUT.mkdir(parents=True,exist_ok=True)
PARTS=("Class","Portrait","Figure","Action")

def composed(hero,samples,gpu,icons=False,equipment_only=False):
    family,outfit,tone,_=A.suit(hero)
    person,weapon,hold=outfit
    assert C.HOLDS[family][1:]==hold[1:],hero
    is_face=(hero in A.aurora_moves.OLD and hero!="Bellwarden") or (hero in N.IDS and N.IDS.index(hero) in N.FACES)
    V.W,V.H=600,940
    C.render(0,samples=samples,icons=icons,roster=[(person,C.BASE[family],weapon)],
             colours=[(None,None,None,tone)],manifest_name=None,large=True,human=is_face,
             override=family,output=OUT,optix=gpu,full_collar=hero in N.IDS,equipment_only=equipment_only)

def main():
    words=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    cli=argparse.ArgumentParser()
    cli.add_argument("heroes",nargs="*")
    cli.add_argument("--samples",type=int,default=40)
    cli.add_argument("--skip",action="store_true")
    cli.add_argument("--benchmark",action="store_true")
    cli.add_argument("--compare-gpu",choices=A.IDS,help="Render the matching 32-sample test pose for an existing CPU timing")
    cli.add_argument("--optix",action="store_true")
    cli.add_argument("--omit-actions",action="store_true")
    cli.add_argument("--actions-only",action="store_true")
    cli.add_argument("--icons-only",action="store_true")
    cli.add_argument("--equipment-only",action="store_true",help="Repaint the views showing a weapon, keeping class icons")
    cli.add_argument("--grips",action="store_true",help="Redress the 22 mounted bow and dagger heroes and refresh any revised action")
    args=cli.parse_args(words)
    if args.grips:
        args.skip=True
        args.equipment_only=True
    wanted=args.heroes or A.IDS
    assert all(n in A.IDS for n in wanted)
    if args.benchmark:
        proof=ROOT/"Saved"/"aurora_cpu"
        proof.mkdir(exist_ok=True)
        A.render(wanted[0],args.samples,optix=False,output=proof)
    if args.compare_gpu:
        proof=ROOT/"Saved"/"aurora_gpu"
        proof.mkdir(exist_ok=True)
        A.render(args.compare_gpu,32,optix=True,output=proof)
    for hero in wanted:
        _,(_,weapon,_),_,moves=A.suit(hero)
        source=max(p.stat().st_mtime_ns for p in [Path(A.K.ART)/f"SK_{hero}.fbx",
            Path(A.K.ART)/f"T_{hero}_C.png",Path(A.K.ART)/f"T_{hero}_N.png",A.EXPORT/f"SM_Held{weapon}.fbx"])
        def exists(key):
            path=OUT/f"T_{key}_{hero}.png"
            latest=source
            if key=="Action":
                _,move=moves.make_moves(hero,A.K,A.P)[1]
                motion=Path(A.K.ART)/(move.name+".fbx")
                if not motion.is_file(): return False
                latest=max(latest,motion.stat().st_mtime_ns)
            if not path.is_file() or path.stat().st_mtime_ns<latest: return False
            with path.open("rb") as file:
                file.seek(-12,2)
                return b"IEND" in file.read()
        redress=args.grips and A.IDS.index(hero)>=5 and A.IDS.index(hero)%5 in (2,3)
        if redress or (not args.actions_only and not (args.skip and all(exists(k) for k in PARTS[:3]))):
            composed(hero,args.samples,args.optix,args.icons_only,args.equipment_only)
            gc.collect()
        if redress or (not (args.icons_only or args.omit_actions) and not (args.skip and exists("Action"))):
            A.render(hero,args.samples,optix=args.optix,output=OUT)
            gc.collect()
        print("GLOAM staged",hero,flush=True)
        (ROOT/"Saved"/"aurora_studio.txt").write_text(
            "".join(f"T_{k}_{name}\n" for name in A.IDS for k in PARTS if (OUT/f"T_{k}_{name}.png").is_file()),
            encoding="utf-8")
    print("GLOAM staged",len(wanted),"heroes",flush=True)

if __name__=="__main__":
    main()
