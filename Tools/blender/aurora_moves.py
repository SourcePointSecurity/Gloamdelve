"""The northern expedition plus the five original callings.

python Tools/blender/aurora_moves.py --metadata
python Tools/blender_gate.py -- --python-exit-code 7 -P Tools/blender/aurora_moves.py -- [--skip] [hero ...]

All paths are authored on the actual game skeleton. The starting and ending
transforms of every action agree with the hero's three-second ready cycle.
"""
import argparse
import math
from math import pi, sin, cos, radians
from pathlib import Path
import sys
import time

sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
BODY=ROOT/"Art"/"Bodies"
sys.path.insert(0,str(HERE))
import coast_moves as C
from coast_moves import Motion

OLD=("Wizard","Bellwarden","Harrier","Wickblade","Clockwright")
NORTH=[tuple(row.split("|")) for row in (HERE/"aurora_roster.txt").read_text(encoding="utf-8-sig").splitlines() if row]
IDS=[*OLD,*[r[0] for r in NORTH]]
assert len(IDS)==len(set(IDS))==35 and not set(IDS).intersection(C.IDS)
assert all(r[1]==OLD[i%5] for i,r in enumerate(NORTH))
FAMILY=("Staff","Maul","Bow","Knives","Tool")
# Each row follows a weapon family from the original adventurer through the six
# waves of the northern roster. Tuples below use the game's right/forward/up axes.
# Family drill, shoulder turn, recoil arc, elbow height, stance depth and tempo.
PROFILES=(
    ((0,12,-6,4,1,.96),(1,-12,15,8,-2,1.08),(2,15,-9,10,0,1.14),(3,-10,-12,-6,3,.9),
     (5,-15,12,3,2,1.16),(4,8,-14,-9,4,1.04),(3,7,14,6,-3,.93)),
    ((0,-12,9,3,4,1.06),(2,14,7,-5,6,1.13),(3,9,13,5,0,.97),(4,-7,-14,-6,5,1.17),
     (1,-14,15,10,-2,.91),(2,-11,3,1,8,1.16),(3,10,-12,6,1,1.02)),
    ((0,-8,-4,2,4,.93),(1,10,14,6,1,1.08),(3,-12,-11,-7,7,.86),(2,12,5,1,4,1.03),
     (4,-14,13,-5,6,1.07),(0,12,-13,-3,3,.89),(2,-9,-15,7,-1,.94)),
    ((0,9,12,4,4,.98),(3,-12,-11,-6,3,.87),(1,-9,14,7,2,1.11),(2,11,-14,6,1,.93),
     (4,7,13,-7,5,1.03),(2,-12,9,9,2,1.06),(3,9,-9,1,1,.81)),
    ((1,8,4,2,1,.94),(3,6,-12,-8,3,1.16),(2,-7,-9,6,4,1.04),(1,-13,12,-4,3,.91),
     (0,12,11,8,-2,1.11),(2,9,12,-7,6,1.13),(3,-7,9,7,1,.92))
)

def add(v,w):
    return tuple(a+b for a,b in zip(v,w))

def turn(v,angle):
    a=radians(angle)
    return v[0]*cos(a)-v[1]*sin(a),v[1]*cos(a)+v[0]*sin(a),v[2]

def change(clip,position,**pose):
    t,k=clip.keys[position]
    k.update(pose)
    return k

def windup(clip,j):
    return next(k for t,k in clip.keys if t==(clip.wind if j==0 else clip.blow))

def conduit(j,clip):
    # Strike a spark. Call thunder. Draw a dream veil. Spin an ice comet.
    # Open a bud with the empty hand. Weigh a coin. Sweep ribbons of the aurora.
    ready,charge,pole,left,impact,release,off,follow,finish=[
        ((35,15,109),(22,22,149),(.31,-.23,.97),(-30,27,115),(12,47,129),(.02,.97,.22),(-36,31,119),(20,45,122),(.14,1,.03)),
        ((31,20,120),(28,19,168),(.13,-.33,.92),(-24,16,154),(4,49,115),(-.16,.96,-.12),(-17,46,138),(-8,46,94),(-.41,.89,-.17)),
        ((37,3,112),(41,1,127),(.76,-.32,.64),(-32,17,161),(29,25,119),(.34,.29,.84),(-12,54,145),(41,26,133),(.43,.18,.9)),
        ((24,29,107),(17,38,91),(.41,.92,.06),(-12,38,103),(21,48,134),(.31,.87,.46),(-29,38,112),(3,49,151),(-.24,.76,.56)),
        ((29,21,107),(28,25,95),(.33,.51,.77),(-3,35,105),(21,34,139),(.09,.76,.68),(-27,49,146),(23,25,154),(-.03,.59,.86)),
        ((24,30,119),(15,34,140),(.16,.37,.91),(-12,39,145),(3,48,120),(.02,.97,.27),(-20,29,115),(-11,41,109),(-.35,.96,.18)),
        ((43,11,106),(42,4,119),(.91,-.18,.39),(-41,8,111),(-4,46,149),(-.18,.89,.44),(-35,28,151),(-24,35,154),(-.77,.45,.43))
    ][j]
    windup(clip,0).update(grip=charge,axis=pole,left=left,look=(3,-4))
    windup(clip,1).update(grip=impact,axis=release,left=off)
    change(clip,2,grip=follow,axis=finish,left=add(off,(-3,-5,4)))
    return dict(grip=ready,axis=(.12+.04*j,.14-.035*j,1),left=(-32+j,29,115+j*3))

def breaker(j,clip):
    # Diagonal shoulder cut, rising tusks, reverse shell sweep, basalt crush,
    # turning gust, a low bear hook, overhand mint strike. The off hand always
    # stays on the haft, measured from the right hand at impact.
    ready,up,charge,pole,z,tail,swing=[
        ((17,29,116),(.62,.4,.7),(25,11,135),(.73,-.34,.66),103,91,1),
        ((24,24,101),(.78,.26,.56),(27,12,84),(.73,-.53,-.26),117,148,1),
        ((7,37,121),(.42,.13,.93),(-9,27,146),(-.76,-.09,.69),108,92,-1),
        ((22,31,98),(.65,.32,.61),(16,14,155),(.36,-.68,.65),87,72,1),
        ((21,29,128),(.53,.2,.76),(34,4,141),(.85,-.45,.37),128,129,1),
        ((24,23,109),(.71,.13,.62),(30,8,89),(.79,-.51,-.08),100,127,1),
        ((8,32,126),(.22,.21,.96),(-7,24,161),(-.49,-.41,.74),91,81,-1)
    ][j]
    windup(clip,0).update(grip=charge,axis=pole,spine=(-39*swing,(122-charge[2])*.47,4*swing),haft=(-30,))
    windup(clip,1).update(grip=(6,48,z),axis=(swing*.13,.98,(tail-z)/95),haft=(-34,))
    change(clip,2,grip=(7-16*swing,40,tail),axis=(-.73*swing,.58,(tail-z)/82))
    change(clip,3,grip=(3-23*swing,34,tail+6),axis=(-.93*swing,.14,(tail-z)/63+.15))
    return dict(grip=ready,axis=up,haft=(-35,))

def aim(j,clip):
    # Vary the opening and the cant. The arrow is always attached to the
    # nocking hand until the real projectile is released in game.
    cant,anchor,high,bend,lead,drop=[
        (.1,8,142,2,1,2),(-.35,5,149,-4,-3,0),(.12,9,128,3,4,11),(.69,13,136,1,8,6),
        (-.24,6,142,-5,-6,3),(-.66,4,134,4,-7,8),(.38,11,145,-1,3,1)
    ][j]
    arc=(cant,-bend/42.,1.)
    change(clip,0,grip=(8,31,high-11),left=(-8,44,high-12),laxis=arc)
    windup(clip,0).update(left=(lead,58,high+bend),grip=(anchor,14,high),laxis=arc,
                          rpole=(.6,-1,.1+.23*cant),pel=(0,-3,-5-drop),look=(0,-bend))
    windup(clip,1).update(left=(lead+1,59,high+bend+1),grip=(anchor+4,8,high),rcurl=(.08,))
    change(clip,3,left=(lead*1.24,57,high+2),grip=(23,-4,high+3))
    change(clip,4,left=(lead*1.21,55,high-4),grip=(26,3,high-2))
    return dict(grip=(14+anchor*.4,20,high-23),left=(-29+lead,25,high-32),laxis=(cant,.16,1.))


def cut(j,clip):
    # Whipping cut. Low thorn. Crown fall. Mirrored sweep. Ink flick.
    # A rising scorching edge and a thunderbolt descending in two stages.
    side,start,hit,follow,reach,elbow,rest=[
        (1,121,117,105,51,19,112),(-1,85,109,146,54,21,103),(1,154,123,81,50,14,132),
        (-1,139,131,105,53,9,124),(1,91,128,139,48,17,101),(-1,82,130,159,52,18,114),
        (1,147,110,75,54,22,107)
    ][j]
    def pose(main,point,support,angle):
        if side>0: return dict(grip=main,axis=point,left=support,laxis=angle)
        def reflect(v): return -v[0],v[1],v[2]
        return dict(grip=reflect(support),axis=reflect(angle),left=reflect(main),laxis=reflect(point))
    windup(clip,0).update(**pose((37,3,start),(.83,-.3,(start-95)/80),(-22,31,117),(-.18,.72,.68)),
                          spine=(-39*side,6+(133-start)*.19,6*side),hip=(-19*side,1,0))
    windup(clip,1).update(**pose((5,reach,hit),(-.1,.96,(follow-start)/141),(-41,0,103),(-.74,.59,.1)),
                          spine=(22*side,elbow,-4*side),hip=(7*side,4,0),pel=(-1*side,11,-10-j))
    change(clip,2,**pose((-24,39,follow),(-.93,.24,(follow-hit)/84),(-35,-5,97),(-.67,.65,-.19)),
           spine=(37*side,elbow,-7*side),hip=(19*side,7,0))
    change(clip,3,**pose((13,34,114),(.11,.83,.52),(-26,21,105),(-.11,.89,.33)),
           spine=(12*side,11,0),hip=(1,1,0))
    return pose((31,14,rest),(.42,.88,.29),(-29,24,218-rest),(-.43,.74,.6))

def machine(j,clip):
    # Trigger the key. Rotate a tumbler. Release a swarm. Pay out wire.
    # Fire a forge star. Plant a bone gear. Push the reef loom away.
    rest,load,orient,aim,tilt,palm=[
        ((28,25,119),(29,21,146),(.26,-.12,.96),(14,46,133),.15,(-24,31,118)),
        ((29,17,110),(18,31,143),(.02,-.24,.97),(7,45,114),-.19,(-16,35,125)),
        ((29,24,122),(32,0,108),(.65,-.45,.59),(26,42,147),.61,(-36,19,112)),
        ((32,12,97),(37,0,128),(.69,-.34,.68),(22,47,125),.17,(-41,-1,114)),
        ((21,27,116),(15,28,161),(.04,.21,.97),(1,51,139),.28,(-23,48,143)),
        ((31,14,105),(26,22,151),(.44,.19,.88),(9,43,102),-.37,(-26,23,126)),
        ((26,28,117),(17,31,109),(.03,.5,.71),(13,45,136),.34,(-12,46,132))
    ][j]
    windup(clip,0).update(grip=load,axis=orient,look=(0,3))
    windup(clip,1).update(grip=aim,axis=(-.13,.99,tilt),left=palm)
    change(clip,2,grip=add(aim,(3,-8,6)),axis=(.04,.95,tilt+.24))
    change(clip,3,grip=add(aim,(6,-1,-3)),axis=(.16,.97,tilt-.04))
    return dict(grip=rest,axis=(.11+.02*j,.18,.99),left=(-26,24,119-j*2))

def accent(clip,yaw,sweep,lift,depth,speed,primary):
    """Transfer the gait into a class-specific shoulder and release path.

    The wind-up is counterrotated. The arc then unwinds with the wrist, the
    weighted hips follow and the hands return on a different path. Turn both
    hands around the same origin to preserve strings and two-hand constraints.
    """
    for t,key in clip.keys:
        f=min(1.,t/clip.wind)
        if t<=clip.wind: turn_by=-yaw*f
        elif t<=clip.blow: turn_by=-yaw*(clip.blow-t)/(clip.blow-clip.wind)
        else: turn_by=sin(pi*(t-clip.blow)/(1-clip.blow))*sweep
        low=sin(t*pi)
        height=lift*low
        if "spine" in key:
            key["spine"]=add(key["spine"],(turn_by*.71,depth*.84*low,-turn_by*.26))
        if "pel" in key:
            key["pel"]=add(key["pel"],(-turn_by*.26,depth*.31*low,-depth*low))
        if "hip" in key: key["hip"]=add(key["hip"],(turn_by*.29,0,turn_by*.081))
        if primary: continue
        for name in ("grip","left","axis","laxis"):
            if name not in key: continue
            pivot=turn(key[name],turn_by*.85)
            key[name]=pivot if name in ("axis","laxis") else add(pivot,(0,0,height))
    # Preserve all key fractions in the UE attack windows. The anim instance
    # stretches the wind-up/strike portions to the cast's actual dispatch time.
    clip.seconds=round(clip.seconds*speed*60.)/60.

def choreography(hero):
    j,f=divmod(IDS.index(hero),5)
    drill,yaw,sweep,lift,depth,speed=PROFILES[f][j]
    base,acts=(C.staffs,C.mauls,C.bows,C.knives,C.tools)[f](drill)
    base.update((conduit,breaker,aim,cut,machine)[f](j,acts[0]))
    base["pel"]=add(base.get("pel",(0,0,-6)),(-yaw*.18,depth*.34,-depth*.66))
    base["spine"]=add(base.get("spine",(0,0,0)),(yaw*.57,depth*.61,-sweep*.27))
    base["hip"]=add(base.get("hip",(0,0,0)),(yaw*.4,0,0))
    base["look"]=(yaw*.21,depth*.35)
    for n,act in enumerate(acts):
        accent(act,yaw,sweep,lift if n!=2 else -lift*.72,depth,speed,n==0)
    if hero=="Clockwright":
        # Original starter Rivet Shot, Great Orrery and Spitter Turret. Leave
        # Crank on its native continuous loop so channeled skills keep spinning.
        for m,act in zip(acts,("CastOne","CastUp","Build")): m.action=act
    return FAMILY[f],j,base,acts

def make_moves(hero,K,P):
    import people3_moves as other
    family,j,base,acts=choreography(hero)
    template={"Staff":P.STAFF,"Maul":P.MAUL,"Bow":P.BOW,"Knives":other.KNIFE,"Tool":other.KEY}[family]
    stance=dict(template,**base)
    rest=C.breathe(stance,[1.02,.81,1.28,1.42,.97][FAMILY.index(family)],.44+.124*j)
    return [(motion,motion.move(hero,stance,K)) for motion in (rest,*acts)]

def metadata():
    lines=["// Generated by Tools/blender/aurora_moves.py --metadata. Each stance matches three strike clips."]
    clips=[]
    signatures=set()
    for name in IDS:
        family,j,base,acts=choreography(name)
        assert len({a.action for a in acts})==len(acts)==3
        stance=f"A_Vigil_{name}_Stance"
        clips.append(stance)
        lines.append('\t\t{ FName(TEXT("SK_%s")), EHold::%s, TEXT("%s"), {'%(name,family,stance))
        signatures.add(repr(base))
        for a in acts:
            signatures.add(repr(a.keys))
            assert 0<a.wind<a.blow<1 and a.seconds>.5 and a.seconds<1.8
            assert all(k[0]<l[0] for k,l in zip(a.keys,a.keys[1:]))
            clips.append(a.clip(name))
            flags="GBF_Whole" if a.whole else "GBF_None"
            lines.append('\t\t\t{ EHold::%s, EDo::%s, TEXT("%s"), %.2ff, %.2ff, %s },'%(family,a.action,a.clip(name),a.wind,a.blow,flags))
        lines.append("\t\t} },")
    assert len(signatures)==len(set(clips))==len(clips)==140
    (BODY/"aurora_clips.txt").write_bytes(("\n".join(clips)+"\n").encode())
    (ROOT/"Source/Gloamdelve/Hero/GloamAuroraMotion.inl").write_bytes(("\n".join(lines)+"\n").encode())
    print("Wrote",len(clips),"clip names and",len(IDS),"actor profiles.")

def main():
    words=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else sys.argv[1:]
    ap=argparse.ArgumentParser()
    ap.add_argument("heroes",nargs="*")
    ap.add_argument("--metadata",action="store_true")
    ap.add_argument("--skip",action="store_true")
    ap.add_argument("--validate",action="store_true")
    ap.add_argument("--retouch-coast",action="store_true",help="Also refresh earlier personal clips with unstable IK roll")
    args=ap.parse_args(words)
    if args.metadata:
        metadata()
        return
    import kit_people as K
    import make_people as P
    import steady_grip
    poser=K.Poser(P.bare_rig())
    total=time.time()
    rows=["clip,seconds,grip_distance_cm,seam_cm"]
    for hero in args.heroes or IDS:
        for act,move in make_moves(hero,K,P):
            delta,seam=C.check_pose(poser,act,move)
            rows.append(f"{move.name},{move.seconds:.3f},{delta:.3f},{seam:.4f}")
            path=BODY/(move.name+".fbx")
            if not args.validate and not (args.skip and path.is_file()):
                steady_grip.bake(poser,act,move)
                assert path.stat().st_size>10240
            K.say(f"{move.name} {move.seconds:.2f}s move {delta:.1f} cm seam {seam:.3f} cm")
    if not args.heroes:
        (ROOT/"Saved/aurora_motion_qa.csv").write_text("\n".join(rows)+"\n",encoding="utf-8")
    K.say(f"{len(rows)-1} motions checked in {time.time()-total:.1f}s")
    if args.retouch_coast and not args.validate and not args.heroes:
        C.main(["--retouch"])

if __name__=="__main__":
    main()
