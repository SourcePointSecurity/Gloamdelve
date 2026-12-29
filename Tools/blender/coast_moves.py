"""The 25 Vigil and Reach adventurers' clips, generated on the game skeleton.

python Tools/blender/coast_moves.py --metadata
python Tools/blender_gate.py -- --python-exit-code 7 -P Tools/blender/coast_moves.py -- [--skip] [hero ...]

The poses below are in centimetres in the character's frame (right, forward, up).
Each action is eased through the exact gather and hit fractions exported to Unreal.
The class's extra layer is selected only with its own weapon family. Inventory
swaps still use the existing animations for the other grip.
"""
import sys
from pathlib import Path
import argparse
import math
import time
from dataclasses import dataclass

sys.dont_write_bytecode=True
HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
BODY=ROOT/"Art"/"Bodies"
sys.path.insert(0,str(HERE))

# The order here corresponds to the character-specific movement notes below.
GROUPS={
    "Staff":("Tidecaller","Sunweaver","Mistseer","Starcaller","Hymnist","Gravebinder"),
    "Maul":("Ashsmith","Anchorite","Wreckdiver","Saltknight","Ironclad"),
    "Bow":("Thornkeeper","Falconer","Dunestalker","Marshwarden","Moonhunter"),
    "Knives":("Stormrunner","Rimeblade","Mothdancer","Emberfox","Revenant"),
    "Tool":("Glasswright","Sparkmason","Brewkeeper","Runesmith"),
}
IDS=[h for names in GROUPS.values() for h in names]
assert len(IDS)==len(set(IDS))==25
assert set(IDS)=={"Tidecaller","Ashsmith","Thornkeeper","Stormrunner","Gravebinder"}.union(
    line.split("|")[0] for line in (HERE/"vigil_roster.txt").read_text(encoding="utf-8-sig").splitlines() if line)
HANDS={hero:(name,i) for name,group in GROUPS.items() for i,hero in enumerate(group)}

@dataclass
class Motion:
    action:str
    wind:float
    blow:float
    keys:list
    seconds:float=1.
    whole:bool=False

    def clip(self,hero):
        return f"A_Vigil_{hero}_{self.action}"

    def move(self,hero,stance,K):
        if self.action=="Stance":
            return K.Move(self.clip(hero),3.,stance,[(0.,{}),*self.keys,(1.,dict(K.Move.BASE,**stance))],loop=True)
        assert 0.0<self.wind<self.blow<1.
        assert self.wind in [s for s,v in self.keys] and self.blow in [s for s,v in self.keys]
        assert all(a[0]<b[0] for a,b in zip(self.keys,self.keys[1:]))
        return K.Move(self.clip(hero),self.seconds,stance,[(0.,{}),*self.keys,(1.,dict(K.Move.BASE,**stance))])

def rise(stance,amount):
    """Offset a grip without moving or twisting the wrist."""
    return (stance[0],stance[1],stance[2]+amount)

def breathe(base,strength,sway):
    # Place a soft shift under the grip, in time with the breathing phase in K.Move.
    # Both endpoints use the same bind and root. Feet have no horizontal slide.
    h=base["pel"]
    sides=[]
    for t,d in ((.25,1),(.5,0),(.75,-1)):
        lift=d*strength
        key=dict(grip=rise(base["grip"],lift),pel=(h[0]+d*sway,h[1],h[2]+lift*.44))
        if "left" in base: key["left"]=rise(base["left"],lift*.83)
        sides.append((t,key))
    return Motion("Stance",0.,0.,sides,3.)

def staffs(i):
    # Tidecaller pushes water across an open hand. The Sunweaver lowers a disk from
    # overhead. The seer draws a veil aside. The astronomer makes an orbit. The singer
    # sets the pitch with a baton. The gravebinder lifts a weight out of the earth.
    base=[
        dict(grip=(31,18,106),axis=(.17,.06,1),left=(-27,30,116),laxis=(.41,.54,.7),hip=(-14,2,0),spine=(8,6,-3)),
        dict(grip=(36,16,110),axis=(.04,.03,1),left=(-26,27,137),laxis=(.17,.46,.9),hip=(-4,0,0),spine=(8,-4,0),lcurl=(.1,)),
        dict(grip=(29,27,105),axis=(-.04,.24,1),left=(-21,30,128),laxis=(-.49,.4,.82),hip=(-22,4,0),spine=(7,8,3),pel=(0,2,-6)),
        dict(grip=(38,8,112),axis=(.21,-.08,1),left=(-38,19,125),laxis=(0,.24,.96),hip=(-9,0,0),spine=(4,-3,-5),lcurl=(.0,)),
        dict(grip=(24,31,124),axis=(.21,.14,1),left=(-14,31,122),laxis=(.74,.05,.79),hip=(1,0,0),spine=(8,1,3)),
        dict(grip=(33,12,103),axis=(.24,.12,.99),left=(-31,26,99),laxis=(.68,.86,-.2),hip=(-18,5,0),spine=(-5,11,-3),pel=(0,1,-8)),
    ][i]
    wind=[.24,.29,.28,.33,.19,.31][i]
    hit=[.45,.48,.44,.5,.38,.47][i]
    # Right hand, staff direction, left hand. Every movement has a different source and destination.
    prep,release,trail=[
        (((37,1,110),(.6,-.4,.78),(-15,23,95)),((31,46,132),(.03,.98,.32),(-25,51,121)),((27,50,125),(-.25,1,.19),(-40,33,111))),
        (((31,11,154),(.07,-.31,1),(-39,20,145)),((16,50,141),(-.1,.94,.39),(-14,41,134)),((18,51,129),(.04,.95,.22),(-22,37,119))),
        (((26,-8,102),(.41,-.41,.84),(-6,36,153)),((26,24,109),(.31,.21,.88),(-6,54,144)),((36,23,103),(.56,.17,.87),(-36,52,119))),
        (((36,8,141),(.75,-.6,.54),(-30,28,136)),((-8,42,128),(-.22,.91,.53),(-43,8,133)),((-21,35,119),(-.67,.76,.24),(-34,-8,124))),
        (((24,26,128),(.03,.39,.98),(-34,19,159)),((18,44,129),(.12,.82,.74),(-12,54,126)),((19,45,117),(.19,.81,.64),(-23,35,112))),
        (((33,28,91),(.34,.86,.24),(-23,33,79)),((14,44,133),(-.02,.88,.44),(-23,41,151)),((10,46,146),(-.13,.89,.62),(-32,40,163)))
    ][i]
    startturn=(-28,-17,-24,-38,7,-16)[i]
    turn=(15,25,-16,39,-12,23)[i]
    def hands(hold,**kw):
        return dict(grip=hold[0],axis=hold[1],left=hold[2],**kw)
    dart=Motion("CastOne",wind,hit,[
        (wind, hands(prep,spine=(startturn,[-3,-12,7,-5,-8,24][i],3),hip=(-16,1,0),pel=(0,-4,-15 if i==5 else -5),lcurl=(.74,))),
        (hit,hands(release,hip=(turn*.27,3,0),spine=(turn,8,-4),pel=(0,9,-6),laxis=(.43,.87,.21),lcurl=(.02,))),
        (hit+.14,hands(trail,spine=(turn*1.08,11,-2),pel=(0,7,-7))),
        (.8,dict(pel=(0,3,-5),hip=(0,1,0),spine=(turn*.23,5,0),left=(-33,26,111)))
    ])
    # Channel on one side or the other, then push along the axis with both hands.
    side=(1,-1,1,-1,1,-1)[i]
    reach=(9,4,12,-3,16,-5)[i]
    high=(124,148,119,132,140,116)[i]
    start=[(28,9,143),(5,31,151),(38,19,108),(-9,35,142),(21,31,139),(-12,33,105)][i]
    axis=[(.5,-.4,.8),(-.44,.15,.9),(.74,.32,.72),(-.67,.22,.74),(.18,.1,1),(-.58,.56,.58)][i]
    both=Motion("CastBoth",.33,.49,[
        (.16,dict(grip=(18,34,123),left=(-10,34,103),axis=(.33,.33,.89),two=(.56,),haft=(-29,))),
        (.33,dict(grip=start,axis=axis,hip=(-14*side,1,0),spine=(-24*side,-8+i*3,4*side),pel=(0,-7,-6),two=(1,),haft=(-31,))),
        (.49,dict(grip=(reach,51,high),axis=(.16*side,.99,.26),hip=(4*side,5,0),spine=(17*side,14,-3*side),pel=(0,11,-10),haft=(-33,))),
        (.64,dict(grip=(reach-5*side,55,high-6),axis=(.03*side,1,.09),pel=(0,14,-12),spine=(21*side,18,-3*side))),
        (.82,dict(grip=(23,38,115),axis=(.31,.64,.71),spine=(-3,6,1),hip=(-6,1,0),pel=(0,5,-6),two=(.42,)))
    ])
    to_sky=[
        ((18,23,164),(.3,.28,.9),(-49,20,148)),((21,15,184),(.12,.05,.98),(-22,10,186)),
        ((38,19,149),(.48,.11,.88),(-11,34,180)),((49,21,151),(.82,.18,.63),(-48,22,167)),
        ((13,26,174),(-.16,.12,.98),(-40,21,154)),((39,11,162),(.52,.16,.9),(-19,39,162))
    ][i]
    up=Motion("CastUp",.31,.5,[
        (.18,dict(left=(-21,41,124),grip=(29,29,121),spine=(11*side,8,0),lcurl=(.65,))),
        (.31,dict(grip=(16,31,93+i),left=(-13,34,90),axis=(.04,.38,1),pel=(0,1,-17),spine=(16*side,26,-4),look=(0,18))),
        (.5,hands(to_sky,pel=(0,0,-1),spine=(-9*side,-15,-5*side),hip=(4,0,0),laxis=(.37,-.14,.96),lcurl=(0,),look=(0,-23))),
        (.69,dict(grip=rise(to_sky[0],1.8),left=rise(to_sky[2],3.6),spine=(-12*side,-17,-3*side))),
        (.83,dict(grip=(31,17,143),left=(-39,16,135),pel=(0,1,-4),spine=(-6,-4,0),look=(0,-4)))
    ],1.1)
    return base,[dart,both,up]


def mauls(i):
    base=[
        dict(grip=(21,25,110),axis=(.69,.26,.72),pel=(1,1,-7),spine=(-14,8,0)),
        dict(grip=(12,36,122),axis=(.55,.12,.92),pel=(0,0,-9),hip=(-7,1,0),spine=(2,7,0)),
        dict(grip=(23,21,119),axis=(.57,-.21,.87),spine=(-12,11,3),pel=(0,1,-10)),
        dict(grip=(10,33,125),axis=(.31,.21,.95),hip=(-11,0,0),spine=(7,1,0)),
        dict(grip=(23,30,106),axis=(.74,.47,.44),hip=(-19,4,0),spine=(-7,15,3),pel=(0,3,-13)),
    ][i]
    # Ashsmith strikes laterally as if drawing iron out of a hearth. The anchorite
    # strikes a short descending arc. The diver hooks up from the floor. The salt
    # knight starts on the left. The ironclad heaves with a low, wide base.
    side=-1 if i==3 else 1
    start,axis,impact,through,trail=[
        ((31,4,127),(.86,-.47,.39),111,106,114),
        ((24,14,146),(.55,-.37,.87),104,87,87),
        ((32,9,95),(.81,-.44,.19),110,131,146),
        ((-13,25,122),(-.9,-.21,.42),113,103,115),
        ((35,2,106),(.69,-.63,.3),91,84,90),
    ][i]
    wind=(.28,.31,.35,.32,.38)[i]
    hit=(.43,.45,.46,.47,.52)[i]
    strike=Motion("SwingA",wind,hit,[
        (wind,dict(spine=(-46*side,[-1,-8,21,5,14][i],7*side),hip=(-25*side,0,0),pel=(4*side,-7,-6-i),
                   grip=start,axis=axis,look=(4*side,1),haft=(-31,))),
        (hit,dict(spine=(1*side,14,1),hip=(0,5,0),pel=(0,9,-11-i),grip=(7,47,impact),
                  axis=(.09*side,.98,(through-impact)/84),look=(0,5),lfoot=(-7,21,0,3))),
        (hit+.12,dict(spine=(33*side,10,-3*side),hip=(20*side,4,0),grip=(-11 if side==1 else 27,38,through),
                      axis=(-.81*side,.55,(trail-impact)/95),pel=(-3*side,7,-10))),
        (hit+.22,dict(spine=(39*side,7,-6*side),hip=(23*side,3,0),grip=(-16 if side==1 else 32,24,trail),
                      axis=(-.98*side,-.14,.2),pel=(-4*side,4,-10))),
        (.86,dict(spine=(11*side,7,0),hip=(6,1,0),grip=(6,34,117),axis=(-.33*side,.53,.81),pel=(0,2,-8)))
    ])
    # Lift from the hip, use the off hand as a fulcrum, then strike diagonally.
    side=(1,-1,-1,1,1)[i]
    height=(161,153,138,171,146)[i]
    impact=(87,104,117,84,77)[i]
    heavy=Motion("HeavySwing",.36,.52,[
        (.2,dict(grip=(12,34,125),axis=(.22*side,.42,.88),spine=(-8*side,6,0),haft=(-29,))),
        (.36,dict(grip=(20 if side==1 else -8,18,height),axis=(.62*side,-.58,.6),
                  spine=(-32*side,-10,4*side),hip=(-14*side,0,0),pel=(3*side,-7,-3),look=(0,-4))),
        (.52,dict(grip=(6,48,impact),axis=(-.06*side,.94,-.27),spine=(7*side,23,-5*side),hip=(5*side,8,0),
                  pel=(-2*side,11,-17),look=(0,13),haft=(-34,),lfoot=(-5,26,0,-4))),
        (.65,dict(grip=(5-side*19,40,impact-6),axis=(-.7*side,.64,-.31),
                  spine=(27*side,26,-4),hip=(14*side,9,0),pel=(-5*side,13,-20))),
        (.83,dict(grip=(7,37,108),axis=(.03,.85,.53),spine=(8*side,12,-1),pel=(0,5,-10)))
    ],1.12)
    start,high,tip,depth=[
        ((21,9,166),( .35,-.84,.47),(.06,.78,-.61),72),
        ((10,20,174),(-.16,-.57,.85),(-.24,.71,-.68),74),
        ((29,13,153),(.74,-.52,.54),(.18,.84,-.52),66),
        ((4,25,172),(-.46,-.27,.84),(-.12,.79,-.6),72),
        ((20,0,161),(.26,-.92,.39),(.01,.75,-.64),70),
    ][i]
    crush=Motion("Slam",.39,.55,[
        (.19,dict(grip=(24,23,112),axis=(.61,.31,.78),pel=(0,-3,-13),spine=(-12,19,4))),
        (.39,dict(grip=start,axis=high,spine=(-21*side,-15,4),hip=(-11*side,-2,0),pel=(0,-7,-1),
                  haft=(-24,),look=(0,-8),rfoot=(7,-14,0,-29))),
        (.47,dict(grip=(14,39,138),axis=(.07,.42,.96),pel=(0,4,-6),spine=(-7,9,1),hip=(-3,4,0),look=(0,6))),
        (.55,dict(grip=(7,46,depth),axis=tip,spine=(8*side,34,0),hip=(5*side,11,0),pel=(0,14,-27),
                  haft=(-33,),look=(0,16),lfoot=(-6,28,0,4))),
        (.63,dict(grip=(7,45,depth+4),axis=(tip[0],tip[1],tip[2]+.07),spine=(10*side,31,-1),pel=(0,13,-25))),
        (.72,dict(grip=(7,45,depth+1),axis=tip,pel=(0,12,-24))),
        (.86,dict(grip=(18,40,99),axis=(.41,.88,.19),spine=(2,12,0),hip=(-3,4,0),pel=(0,4,-11),look=(0,6)))
    ],1.2,True)
    return base,[strike,heavy,crush]

def bows(i):
    base=[
        dict(left=(-33,23,109),laxis=(.27,.16,.96),grip=(14,27,118),hip=(-18,1,0),spine=(4,7,0)),
        dict(left=(-29,26,120),laxis=(.03,.12,1),grip=(16,28,128),spine=(0,2,-3)),
        dict(left=(-27,32,112),laxis=(.46,.06,.9),grip=(18,22,105),hip=(-24,5,0),spine=(7,12,1),pel=(0,1,-9)),
        dict(left=(-34,18,102),laxis=(-.43,.29,.81),grip=(22,16,103),hip=(-17,6,0),spine=(10,18,2),pel=(0,2,-13)),
        dict(left=(-27,22,114),laxis=(-.16,.23,.95),grip=(12,26,128),hip=(-28,0,0),spine=(-7,2,-4)),
    ][i]
    # Draw beside the face. The arrow runs from the right hand to the left in UE.
    # Preserve a clear 44 cm pull at full extension for both the level and high shots.
    def draw(action,tilt,level,up,breadth,drop,wind,hit):
        arc=(tilt,0.,1.) if up==0 else (tilt,-up/48,1.)
        turn=-33-2*i
        x=1+tilt*4
        rise=max(0,up*.3)
        shoulder=(7+tilt*5,15,level-rise)
        target=(x,58-rise,level+up)
        spine=(turn,-up*.45+drop*.4,tilt*12)
        key=[
            (.15,dict(spine=(-17,6+drop*.43,tilt*8),hip=(-28,1,0),left=(-6,47,level-7),laxis=arc,
                      grip=(5,38,level-6),axis=(-tilt*.32,0,1),rpole=(.5,-.75,-.14),rcurl=(.89,),pel=(0,-2,-5-drop*.4))),
            (wind,dict(spine=spine,hip=(-29,1,0),pel=(1,-3,-5-drop),left=target,grip=shoulder,laxis=arc,
                       look=(0,-up*.85),rpole=(.7,-1,.24),rcurl=(.96,))),
            (hit,dict(grip=(shoulder[0]+4,9,shoulder[2]),rcurl=(.11,),spine=(turn-5,spine[1]-2,spine[2]),
                      left=(x+1,59-rise,level+up+1))),
            (hit+.09,dict(grip=(22,-3,level-rise+3),left=(x+breadth,58-rise,level+up+3),spine=(turn-9,spine[1]-4,spine[2]),rcurl=(0,))),
            (hit+.21,dict(grip=(26,2,level-rise-2),left=(x+breadth*1.3,56-rise,level+up-6),pel=(0,1,-4-drop*.6),
                          spine=(turn-5,spine[1],spine[2]),look=(0,-up*.4))),
            (.85,dict(grip=(24,18,117),left=(-18,36,119),laxis=(tilt*.6,.23,1),hip=(-21,0,0),spine=(-12,7,1),pel=(0,1,-7)))
        ]
        return Motion(action,wind,hit,key,.83 if action=="Shoot" else 1.04)
    shot=draw("Shoot",(.12,-.16,.62,-.63,-.25)[i],(142,146,138,128,145)[i],0,(-3,6,3,-7,1)[i],
              (1,0,5,14,0)[i],(.37,.34,.31,.38,.42)[i],(.44,.40,.4,.46,.49)[i])
    fan=draw("Volley",(-.36,.43,-.57,.57,.14)[i],(137,145,140,130,144)[i],(8,6,4,2,12)[i],
             (-21,16,-14,14,-17)[i],(6,1,4,11,0)[i],.35,.42)
    sky=draw("CastUp",(.21,-.22,.43,-.34,.11)[i],(142,146,139,133,144)[i],(24,31,19,21,34)[i],
             (-4,3,6,-9,2)[i],(3,0,6,10,1)[i],.42,.49)
    return base,[shot,fan,sky]


def knives(i):
    # A pair of long knives must pass at different heights. The alternating hand
    # order changes the leading shoulder and which foot braces the lunge.
    base=[
        dict(grip=(35,16,107),axis=(.27,.91,.34),left=(-33,19,115),laxis=(-.36,.89,.3),spine=(9,15,3)),
        dict(grip=(21,31,124),axis=(-.17,.67,.73),left=(-33,12,100),laxis=(-.08,.87,-.48),hip=(-8,3,0),spine=(13,8,0)),
        dict(grip=(38,7,122),axis=(.38,.56,.75),left=(-38,7,120),laxis=(-.35,.67,.71),hip=(0,3,0),spine=(1,6,0),pel=(0,0,-6)),
        dict(grip=(26,9,94),axis=(.41,.83,-.39),left=(-21,34,119),laxis=(-.02,.83,.54),spine=(4,21,-4),pel=(-4,4,-16)),
        dict(grip=(29,12,93),axis=(.5,.73,-.45),left=(-33,14,99),laxis=(-.39,.88,-.21),spine=(-6,18,4),hip=(-19,5,0),pel=(0,3,-12)),
    ][i]
    side=(1,1,-1,-1,1)[i]
    start=(114,149,129,89,91)[i]
    hit=(113,121,135,106,122)[i]
    finish=(122,88,98,141,151)[i]
    def paired(side,r,ra,l,la,**kw):
        mirror=lambda v:(-v[0],v[1],v[2])
        if side<0: r,ra,l,la=mirror(l),mirror(la),mirror(r),mirror(ra)
        return dict(grip=r,axis=ra,left=l,laxis=la,**kw)
    cut=Motion("CutA",.24,.42,[
        (.24,paired(side,(42,5,start),(.8,-.21,.53),(-21,27,109),(-.25,.91,.31),pel=(4*side,-2,-10),
                    spine=(-34*side,10,6*side),hip=(-26*side,3,0))),
        (.42,paired(side,(1,55,hit),(-.27,.96,(finish-start)/116),(-42,2,104),(-.67,.67,.18),pel=(0,12,-13),
                    spine=(21*side,19,-4*side),hip=(6*side,5,0),lfoot=(-7,23,0,3))),
        (.55,paired(side,(-23,38,finish),(-.93,.24,(finish-hit)/72),(-33,-9,89),(-.75,.65,-.2),
                    spine=(40*side,17,-6*side),hip=(15*side,5,0),pel=(-3*side,10,-12))),
        (.76,paired(side,(14,31,114),(.04,.86,.46),(-29,18,105),(-.07,.91,.31),spine=(11*side,12,-2),hip=(3,2,0),pel=(0,4,-9)))
    ],.78)
    lo=(93,103,97,91,89)[i]
    hi=(139,141,154,133,144)[i]
    fan=Motion("KnifeFan",.29,.44,[
        (.29,paired(side,(-11,32,hi),(-.75,.41,.41),(11,32,lo),(.67,.66,-.33),hip=(-7*side,5,0),spine=(-4*side,18,-3),pel=(0,-3,-15))),
        (.44,paired(side,(18,48,124),(.25,.95,.15),(-18,47,117),(-.35,.93,.05),
                    spine=(5*side,7,0),hip=(1,2,0),pel=(0,5,-7))),
        (.55,paired(side,(51,24,hi),(.87,.26,.37),(-51,24,lo+9),(-.86,.42,-.3),spine=(9*side,-4,1),pel=(0,7,-4))),
        (.68,paired(side,(54,7,hi-5),(.97,.1,.15),(-51,7,lo),(-.93,-.02,-.21),spine=(14*side,-5,3),pel=(0,5,-6))),
        (.83,dict(grip=(37,19,107),left=(-37,17,109),axis=(.53,.72,.41),laxis=(-.48,.81,.32),spine=(6,9,1),pel=(0,3,-8)))
    ])
    # X-shaped follow-through leaves a clean gap between the two wrists.
    right=(144,152,162,138,113)[i]
    low=(94,87,108,88,148)[i]
    cross=Motion("CrossCut",.33,.46,[
        (.17,dict(grip=(34,24,118),left=(-33,21,110),spine=(-7,14,4),pel=(0,3,-14))),
        (.33,paired(side,(49,5,right),(.75,-.16,.69),(-49,6,low),(-.82,-.07,-.42),
                    spine=(-15*side,4,6*side),hip=(-5*side,0,0),pel=(0,-4,-6))),
        (.46,paired(side,(4,53,117),(-.39,.82,-.34),(-6,46,132),(.43,.83,.41),
                    spine=(9*side,20,-3),hip=(4,6,0),pel=(0,13,-15),lfoot=(-6,25,0,1))),
        (.6,paired(side,(-26,31,lo),(-.89,.35,-.24),(19,38,hi),(.78,.46,.34),
                   spine=(18*side,23,-4),hip=(9*side,7,0),pel=(0,12,-16))),
        (.78,paired(side,(-4,35,101),(-.21,.86,.24),(0,38,135),(.51,.73,.44),
                    spine=(11*side,12,0),pel=(0,6,-11)))
    ],1.0)
    return base,[cut,fan,cross]

def tools(i):
    base=[
        dict(grip=(31,23,117),axis=(.06,.28,1),left=(-18,27,124),laxis=(.61,.32,.71),hip=(-4,0,0),spine=(7,2,0)),
        dict(grip=(39,8,108),axis=(.37,.25,.91),left=(-31,23,109),hip=(-17,1,0),spine=(3,9,2)),
        dict(grip=(22,28,113),axis=(-.06,.17,1),left=(-11,27,119),laxis=(.5,.19,.94),spine=(9,8,3),pel=(1,0,-6)),
        dict(grip=(26,21,104),axis=(.32,.44,.86),left=(-26,30,125),hip=(-13,1,0),spine=(-6,9,-4)),
    ][i]
    # Refraction, a snapping discharge, a vial toss and a stamp. The hand off
    # the tool mirrors the activation on the glass, coil, flask or rune face.
    gather,tip,release,free=[
        ((24,24,141),(.31,.05,.9),(9,47,136),(-11,42,127)),
        ((39,5,117),(.81,-.12,.64),(24,49,127),(-31,10,109)),
        ((26,2,134),(.23,-.48,.83),(15,48,143),(-33,10,110)),
        ((17,32,151),(.01,-.13,.91),(8,46,111),(-20,31,106)),
    ][i]
    turn=(-17,-32,-26,5)[i]
    pitch=(.21,.03,.37,-.14)[i]
    shot=Motion("Shoot",.24,.42,[
        (.24,dict(grip=gather,axis=tip,spine=(turn,-5,4),hip=(-12,0,0),pel=(0,-4,-4),left=(-10,33,127),lcurl=(.83,))),
        (.42,dict(grip=release,axis=(-.06,.99,pitch),spine=(22,9,-2),hip=(5,3,0),pel=(0,8,-6),
                  left=free,lcurl=(0,),laxis=(.29,.87,.21))),
        (.51,dict(grip=(release[0]+3,40,release[2]+5),axis=(.02,.97,pitch+.21),spine=(15,7,1),pel=(0,4,-4))),
        (.68,dict(grip=(release[0]+2,45,release[2]-2),axis=(.11,.98,pitch),spine=(20,9,0),pel=(0,6,-5))),
        (.81,dict(grip=(28,35,114),axis=(.17,.61,.84),spine=(9,5,0),left=(-21,26,111)))
    ],.9)
    high=(159,169,149,151)[i]
    side=(1,1,-1,-1)[i]
    invoke=Motion("CastBoth",.33,.49,[
        (.2,dict(grip=(13,35,126),axis=(.21,.14,.94),left=(-12,37,129),laxis=(.76,.14,.57),hip=(0,1,0))),
        (.33,dict(grip=(4,34,114),axis=(.04,.17,.96),left=(-11,36,116),pel=(0,-4,-11),spine=(8*side,16,4),lcurl=(.71,))),
        (.49,dict(grip=(18+3*i,29,high),axis=(.17,.29,.88),left=(-29-i*4,26,high-4),laxis=(.05,.22,1),
                  spine=(-17*side,-8,-2),pel=(0,0,-2),lcurl=(.02,),look=(0,-12))),
        (.67,dict(grip=(33,29,high-9),axis=(.49,.51,.68),left=(-43,22,high-12),spine=(-9*side,-12,3))),
        (.81,dict(grip=(29,28,132),left=(-33,18,119),spine=(7,-2,0),look=(0,-3),pel=(0,2,-4)))
    ])
    plant=Motion("Place",.3,.46,[
        (.3,dict(grip=(31,12,high-11),axis=(.47,-.17,.91),left=(-13,38,121),spine=(-18,1,4),
                 hip=(-14,0,0),pel=(3,-3,-6),look=(0,6))),
        (.46,dict(grip=(5+4*i,43,67+i*3),axis=(-.07,.74,-.61),left=(-31,34,88+8*i),laxis=(.42,.71,-.53),
                  hip=(3,12,0),spine=(16,31,-3),pel=(0,11,-24),look=(0,22),lcurl=(.02,),lfoot=(-5,23,0,3))),
        (.62,dict(grip=(5+4*i,47,65+i*3),axis=(.03,.69,-.7),left=(-42,22,96+8*i),spine=(19,34,-2),pel=(0,12,-25))),
        (.77,dict(grip=(22,43,85),axis=(.18,.97,-.09),left=(-31,31,114),spine=(14,18,-1),look=(0,12),pel=(0,7,-17))),
        (.88,dict(grip=(26,32,104),axis=(.28,.69,.68),hip=(-5,5,0),spine=(8,8,0),pel=(0,3,-10)))
    ],1.1,True)
    return base,[shot,invoke,plant]


def choreography(hero):
    family,i=HANDS[hero]
    base,acts={"Staff":staffs,"Maul":mauls,"Bow":bows,"Knives":knives,"Tool":tools}[family](i)
    return family,i,base,acts

def make_moves(hero,K,P):
    import people3_moves as other
    family,i,base,acts=choreography(hero)
    template={"Staff":P.STAFF,"Maul":P.MAUL,"Bow":P.BOW,"Knives":other.KNIFE,"Tool":other.KEY}[family]
    stance=dict(template,**base)
    rest=breathe(stance,{"Staff":1.2,"Maul":.8,"Bow":1.1,"Knives":1.48,"Tool":1.04}[family],.47+.12*i)
    return [(m,m.move(hero,stance,K)) for m in (rest,*acts)]

def write_metadata():
    lines=["// Generated by Tools/blender/coast_moves.py --metadata. Weapon grip, stance and timed attacks."]
    clips=[]
    for hero in IDS:
        family,_,_,acts=choreography(hero)
        assert len({a.action for a in acts})==len(acts)==3
        stance=f"A_Vigil_{hero}_Stance"
        clips.append(stance)
        lines.append('\t\t{ FName(TEXT("SK_%s")), EHold::%s, TEXT("%s"), {'%(hero,family,stance))
        for a in acts:
            clips.append(a.clip(hero))
            flags="GBF_Whole" if a.whole else "GBF_None"
            lines.append('\t\t\t{ EHold::%s, EDo::%s, TEXT("%s"), %.2ff, %.2ff, %s },'%(family,a.action,a.clip(hero),a.wind,a.blow,flags))
        lines.append("\t\t} },")
    assert len(set(clips))==len(clips)==100
    (BODY/"vigil_clips.txt").write_bytes(("\n".join(clips)+"\n").encode())
    (ROOT/"Source/Gloamdelve/Hero/GloamVigilMotion.inl").write_bytes(("\n".join(lines)+"\n").encode())
    print("Wrote",len(clips),"clip names and",len(IDS),"actor profiles.")

def check_pose(poser,act,move):
    # Sample IK on the actual skeleton and verify the loop seam, impact and rebound.
    phases=[0,.25,.5,.75,1.] if move.loop else [0.,act.wind,(act.wind+act.blow)*.5,act.blow,act.blow+.12,1.]
    grips=[]
    for t in phases:
        pose=move.pose(poser,t,t*move.seconds)
        points=[pose.grip.translation,pose.lgrip.translation,pose.world("head").translation,
                pose.world("foot_l").translation,pose.world("foot_r").translation]
        assert all(math.isfinite(c) for v in points for c in v),move.name
        assert all(0<x.length<300 for x in points[:3]),(move.name,points)
        grips.append(points)
    seam=max((u-v).length for u,v in zip(grips[0],grips[-1]))
    assert seam<.2,(move.name,seam)
    delta=max((u-v).length for u,v in zip(grips[0][:2],grips[3][:2]))
    assert delta>(.1 if move.loop else 5.),(move.name,delta)
    return delta,seam

def main(words=None):
    if words is None:
        words=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else sys.argv[1:]
    ap=argparse.ArgumentParser()
    ap.add_argument("heroes",nargs="*")
    ap.add_argument("--metadata",action="store_true")
    ap.add_argument("--skip",action="store_true")
    ap.add_argument("--validate",action="store_true")
    ap.add_argument("--retouch",action="store_true",help="Re-export only clips improved by steady_grip")
    args=ap.parse_args(words)
    if args.metadata:
        write_metadata()
        return
    import kit_people as K
    import make_people as P
    import steady_grip
    poser=K.Poser(P.bare_rig())
    updated=[]
    total=time.time()
    lines=["clip,seconds,grip_distance_cm,seam_cm"]
    for hero in args.heroes or IDS:
        for act,move in make_moves(hero,K,P):
            delta,seam=check_pose(poser,act,move)
            lines.append(f"{move.name},{move.seconds:.3f},{delta:.3f},{seam:.4f}")
            path=BODY/(move.name+".fbx")
            if not args.validate and not (args.skip and path.is_file()):
                if steady_grip.bake(poser,act,move,changed_only=args.retouch and path.is_file(),
                                    backup=ROOT/"Saved/aurora_unfiltered_motion",existing=path):
                    updated.append(move.name)
                    if args.retouch:
                        (ROOT/"Saved/vigil_motion_repaired.txt").write_bytes(("\n".join(updated)+"\n").encode())
                assert path.stat().st_size>10240
            K.say(f"{move.name} {move.seconds:.2f}s move {delta:.1f} cm seam {seam:.3f} cm")
    if not args.heroes:
        (ROOT/"Saved/vigil_motion_qa.csv").write_text("\n".join(lines)+"\n",encoding="utf-8")
    K.say(f"{len(lines)-1} motions checked in {time.time()-total:.1f}s")

if __name__=="__main__":
    main()
