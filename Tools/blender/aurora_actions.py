"""One equipped combat portrait for each of the sixty adventurers.

These are posed with the same moves, hand sockets, timing windows and equipment
used for the FBX exports and Unreal animation dispatch.

python Tools/blender_gate.py -- --python-exit-code 7 -P Tools/blender/aurora_actions.py -- [--skip] [hero ...]
"""
import argparse
from pathlib import Path
import sys
import gc
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
from mathutils import Vector
import coast_people as coast
import vigil_bodies as first
import vigil_figures as show
import coast_moves
import aurora_people as north
import aurora_moves
from vigil_bodies import K,P,V,EXPORT

STARTERS=("Lampstaff","ClapperMaul","ReelBow","WickKnives","WindingKey")
ORIGINS=((.4,.51,1),(.99,.5,.11),(.33,1,.26),(1,.15,.25),(.34,.88,1))
IDS=[*aurora_moves.OLD,*first.HEROES,*coast.IDS,*north.IDS]
assert len(set(IDS))==len(IDS)==60

def suit(hero):
    n=IDS.index(hero)
    family=n%5
    if n<5: return family,(hero,STARTERS[family],coast.HOLDS[family]),ORIGINS[family],aurora_moves
    if n<10:
        i=n-5
        return family if i!=4 else 0,(hero,first.G.PIECES[i].split()[0],first.HOLDS[i]),first.LIGHT[i],coast_moves
    if n<30:
        return family,(hero,coast.ROSTER[n-10][2],coast.HOLDS[family]),coast.COLOURS[n-10][3],coast_moves
    return family,(hero,north.ROSTER[n-30][2],coast.HOLDS[family]),north.COLOURS[n-30][3],aurora_moves

def arrow(mesh,changes):
    rest={b.name:b.matrix_local.copy() for b in mesh.parent.data.bones}
    def palm(side):
        bone,at=V.seat(rest,side,(0,0,0))
        return (changes[bone]@at).translation
    string=palm("r")
    direction=(palm("l")-string).normalized()
    shaft=bpy.data.objects.new("Arrow",V.prop({},"SM_HeldArrow"))
    bpy.context.scene.collection.objects.link(shaft)
    shaft.matrix_world=V.frame(direction,Vector((0,0,1)),string+direction*38.5)
    bpy.context.view_layer.update()

# On these attacks a straight-on camera hides the eyes behind a raised
# tool. Turn around the stance without changing the timing of the swing.
VIEWS={
    "Brewkeeper":(-52,14), "Hymnist":(-56,12), "Swarmkeeper":(27,8),
    "Cometseer":(25,12), "Orchidist":(26,9), "Cuttleblade":(28,12)
}

def render(hero,samples,optix=False,output=EXPORT):
    from aurora_render import configure,shoot
    family,outfit,tone,moves=suit(hero)
    event,pose=moves.make_moves(hero,K,P)[1]
    moment=event.wind if family==2 else event.blow
    from aurora_finish import equipped
    pose,moment=equipped(pose,moment)
    model,changes=show.dressed(family,pose,moment,outfit=outfit,draw=family==2)
    if family==2: arrow(model,changes)
    show.W=show.H=1152
    show.light(family,samples,rim=tone)
    configure(optix)
    # Angles measured around the caster facing forward. Keep the tip by the
    # edge of the frame, away from the face, for even very long staff heads.
    yaw,pitch=((-39,9),(-37,12),(-51,8),(-27,8),(-33,10))[family]
    yaw,pitch=VIEWS.get(hero,(yaw,pitch))
    target,span=show.framing(yaw,pitch)
    shoot(K,output/f"T_Action_{hero}.png",target,yaw,pitch,1600,ortho=span)
    K.say(f"Preview {hero} using {outfit[1]} and {pose.name} at {moment:.2f}")

def main():
    words=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    ap=argparse.ArgumentParser()
    ap.add_argument("heroes",nargs="*")
    ap.add_argument("--skip",action="store_true")
    ap.add_argument("--optix",action="store_true")
    ap.add_argument("--samples",type=int,default=24)
    args=ap.parse_args(words)
    keys=args.heroes or IDS
    assert all(n in IDS for n in keys)
    for hero in keys:
        if args.skip and (EXPORT/f"T_Action_{hero}.png").is_file(): continue
        render(hero,args.samples,optix=args.optix)
        gc.collect()
        (Path(K.ROOT)/"Saved"/"aurora_actions.txt").write_text(
            "".join(f"T_Action_{name}\n" for name in IDS if (EXPORT/f"T_Action_{name}.png").is_file()),
            encoding="utf-8")

if __name__=="__main__":
    main()
