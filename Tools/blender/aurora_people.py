"""The Aurora expedition. Native rig, tailored portraits, and two-channel 2K bakes.

python Tools/blender_gate.py -- --python-exit-code 7 -P Tools/blender/aurora_people.py -- [hero ...]
Add --skip for incremental exports. Add --pictures to render the three selector
textures per hero after the corresponding held weapon is available.
"""
import argparse
import gc
import math
from math import cos, sin, radians, pi
from pathlib import Path
import sys
import time

sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import numpy as np
import bpy
from coast_people import K, P, EXPORT, BASE, ROSTER as COAST, SCULPT, tailor, render
from coast_people import stone, circle, brow, visor, ring_points, triangle, pinion
from kit_people import Clay, F, Face, block, cone, dye, egg, hoop, path, patina, rigid, rod, step01

ROSTER=[tuple(line.split("|")) for line in Path(__file__).with_name("aurora_roster.txt").read_text(encoding="utf-8-sig").splitlines() if line]
IDS=[r[0] for r in ROSTER]
assert len(IDS)==len(set(IDS))==30 and all(r[1]==BASE[i%5] for i,r in enumerate(ROSTER))
assert not set(IDS).intersection([r[0] for r in COAST]+list(BASE))

# Dyed weave, lining/plumes, forged details, concentrated light in stone or glass.
COLOURS=[
    ((.372,.674,.656),(.019,.067,.162),(.751,.812,.826),(.182,.866,1.)),
    ((.294,.024,.021),(.861,.724,.462),(.612,.313,.082),(.98,.445,.077)),
    ((.024,.107,.571),(.86,.077,.034),(.648,.373,.105),(.926,.731,.042)),
    ((.014,.117,.055),(.737,.064,.018),(.432,.278,.072),(.793,.999,.043)),
    ((.476,.221,.045),(.067,.06,.037),(.795,.525,.174),(1.,.663,.139)),
    ((.047,.037,.212),(.43,.268,.645),(.642,.561,.832),(.791,.508,1.)),
    ((.6,.62,.616),(.305,.088,.314),(.739,.647,.598),(.79,.451,1.)),
    ((.041,.05,.053),(.394,.061,.012),(.416,.505,.583),(1.,.26,.017)),
    ((.328,.034,.015),(.022,.016,.019),(.551,.318,.113),(1.,.11,.033)),
    ((.683,.281,.022),(.093,.029,.011),(.764,.522,.146),(1.,.663,.024)),
    ((.011,.179,.225),(.563,.726,.773),(.357,.584,.744),(.173,.917,1.)),
    ((.022,.024,.029),(.108,.075,.059),(.216,.212,.195),(1.,.189,.016)),
    ((.047,.174,.061),(.687,.503,.085),(.46,.39,.129),(.469,.933,.144)),
    ((.477,.012,.104),(.925,.343,.041),(.818,.584,.121),(1.,.286,.441)),
    ((.023,.273,.247),(.133,.046,.023),(.59,.237,.062),(.021,1.,.827)),
    ((.484,.016,.17),(.104,.225,.038),(.761,.483,.127),(1.,.302,.608)),
    ((.064,.284,.52),(.698,.767,.803),(.521,.618,.689),(.397,.767,1.)),
    ((.022,.104,.04),(.152,.058,.016),(.642,.257,.092),(.922,.588,.122)),
    ((.043,.177,.185),(.189,.033,.261),(.695,.653,.633),(.206,1.,.909)),
    ((.013,.019,.031),(.034,.055,.218),(.688,.738,.824),(.377,.739,1.)),
    ((.366,.037,.017),(.033,.184,.133),(.763,.459,.074),(.221,1.,.726)),
    ((.434,.606,.723),(.832,.795,.706),(.384,.559,.681),(.175,.822,1.)),
    ((.114,.217,.315),(.678,.716,.683),(.427,.518,.597),(.367,.783,.991)),
    ((.139,.011,.118),(.863,.092,.012),(.704,.279,.067),(1.,.364,.016)),
    ((.052,.029,.082),(.698,.557,.357),(.395,.393,.397),(.511,.299,1.)),
    ((.067,.311,.421),(.031,.355,.206),(.569,.811,.637),(.113,1.,.52)),
    ((.137,.019,.21),(.407,.173,.022),(.815,.467,.066),(1.,.61,.069)),
    ((.013,.017,.027),(.146,.175,.234),(.511,.651,.775),(.376,.703,.994)),
    ((.077,.098,.139),(.024,.092,.237),(.447,.502,.556),(.168,.583,1.)),
    ((.053,.293,.276),(.724,.136,.159),(.827,.569,.291),(1.,.305,.361)),
]
assert len(COLOURS)==len(ROSTER)
# Facial geometry, skin, hair and kohl. The underlying proportions are those of
# the game's original fully sculpted face, including eye sockets and eyelids.
FACES={
    0: (dict(fem=.87,age=.43,bags=.2,smile=.08,nose=.97),(.30,.141,.072),(.63,.664,.705),.67),
    2: (dict(fem=.22,age=.26,jaw=.52,open_=1.08,smile=.17),(.464,.234,.125),(.047,.021,.013),.53),
    5: (dict(fem=.74,age=.33,wide=.98,nose=.84,lips=1.12),(.545,.295,.187),(.154,.079,.237),.68),
    7: (dict(fem=.1,age=.54,brow=.73,nose=1.11,hook=.27,bags=.57),(.268,.116,.055),(.096,.059,.034),.46),
    12:(dict(fem=.98,age=.28,jaw=.13,nose=1.08,lips=1.15,smile=.04),(.129,.061,.029),(.051,.031,.018),.72),
    13:(dict(fem=.64,age=.29,open_=1.06,smile=.21,lips=1.1),(.348,.174,.092),(.061,.029,.013),.98),
    15:(dict(fem=1.,age=.47,nose=.89,wide=1.06,bags=.16,smile=.16),(.497,.212,.143),(.112,.013,.042),.68),
    17:(dict(fem=.08,age=.4,brow=.18,wide=1.04,jaw=.52,smile=.1),(.418,.243,.139),(.221,.065,.024),.36),
    20:(dict(fem=.32,age=.82,bags=.52,nose=1.17,hook=.46,brow=.37,gaunt=.68),(.331,.174,.113),(.395,.377,.32),.74),
    22:(dict(fem=.88,age=.35,gaunt=.31,lips=1.1,wide=.99),(.194,.086,.04),(.035,.018,.011),.7),
    25:(dict(fem=.93,age=.27,nose=.9,lips=1.14,smile=.08),(.534,.329,.235),(.398,.512,.557),.77),
    28:(dict(fem=.09,age=.51,bags=.23,jaw=.49,nose=1.04,brow=.47),(.161,.076,.042),(.04,.051,.073),.64)
}

def human(i,fig):
    form,skin,hair,kohl=FACES[i]
    face=Face(fig.rig.at,h=.22,**form)
    iris=tuple(x*.32+.017 for x in COLOURS[i][3])
    paint=face.paint(skin,hair,iris,stubble=.76 if i in (7,17,20,28) else .07,
                     brow=1.25,freckles=.58 if i in (2,15,17,22) else .16,kohl=kohl)
    fig.piece("face","Skin",face.clay,7800,paint,rigid("head"),small=2.32)
    locks=Clay((-21,-15,145),(21,21,196),.31)
    locks.add(egg((0,2.7,174.7),(9.76,9.61,8.78)))
    locks.add(egg((0,5.3,167.3),(9.51,7.86,9.1)),2.35)
    locks.cut(egg((0,-7.7,166.5),(7.9,11.4,10.3)),1.35)
    for s in (-1,1):
        locks.add(path([(s*3,-4,178),(s*7,-4.7,175),(s*8.2,-3.8,170),(s*8.1,-3.3,164)],
                       [2.3,2.6,1.86,.51]),1.48)
        if i in (0,5,13,15,22,25):
            for n in range(3):
                locks.add(path([(s*(7+n),-.3+n*2,173),(s*(9+n),-2.4+n*3,161),
                                (s*(12+n),-3+n*4,155),(s*(13+n),-7+n*4,149+n)],
                               [3.44,2.94,2.4,.28]),.79)
    locks.push(lambda x,y,z:.23*np.cos(2*x+.8*y+.24*z+.3*np.sin(z*.47)))
    fig.piece("tresses","Fur",locks,3200,dye(hair,1.6,.42,.19,2.7),rigid("head"),small=1.4)

def star(c,x,y,z,r,arms=5):
    # Bevelled star. Join every ray to a central turned pin.
    c.add(rod((x,y,z),r*.44,r*.21,(90,0,0)))
    for tip in ring_points(x,y,z,r,arms,pi/2): c.add(cone((x,y,z),tip,r*.34,.15),.46)

def pearl(c,x,y,z,r): c.add(egg((x,y,z),(r,)*3))

def diamond(c,x,y,z,w,h,thickness):
    verts=[(x-w,y,z),(x,y,z+h),(x+w,y,z),(x,y,z-h)]
    c.add(path(verts+verts[:1],[thickness]*5))

def filigree(c,x,y,z,r,n=6):
    circle(c,x,y,z,r,.92)
    for tip in ring_points(x,y,z,r,n):
        pearl(c,*tip,1.27)

def plume(c,s,x,y,z,width,lift,run,rise=0):
    c.add(path([(s*x,y,z),(s*(x+run*.57),y+1.5,z+lift*.56),
                (s*(x+run),y+6,z+lift),(s*(x+run+2),y+11,z+lift+rise)],
               [width*.45,width,width*.62,.19]),.68)


def regalia(i,fig):
    """Different hero silhouettes at the gameplay camera angle.

    The shoulders have part of each sleeve's weight. On the upper back,
    details projected from above must follow the spine instead of the head.
    """
    a,b,c,d=COLOURS[i]
    f=i%5
    motif=i//5
    alloy="Steel" if c[2]>c[0] else "Brass"
    light="Teal" if d[2]>d[0] else "Amber"
    y=(-21.7,-22.62,-19.45,-20.7,-21.7)[f]
    harness=Clay((-28,-29,98),(28,27,162),.42)
    lens=Clay((-20,-29,109),(20,-9,152),.33)
    for s in (-1,1):
        harness.add(path([(0,y,136),(s*11,y+2,141),(s*16,-11,148),(s*17,-1,150),(s*13,13,144),(s*5,18,140)],
                        [.95,1.37,1.63,1.6,1.52,1.14]))
        for k in range(3): pearl(harness,s*(4+k*3.4),y+.7*k,137.76+1.57*k,1.42)
    harness.add(rod((0,y+1.45,136),6.24,2.37,(90,0,0)))
    if motif==0:
        diamond(harness,0,y,136,8,11,1.1)
        stone(lens,0,y-2,136,3.59,5.6)
    if motif==1:
        filigree(harness,0,y-.7,136,6.94,8)
        pearl(lens,0,y-1,136,3.9)
    if motif==2:
        for s in (-1,1):
            for k in range(4): pinion(harness,(s*3,y,135-k),(s*(17-k*2),y+4,141-k*4),1.7)
        star(lens,0,y-1.8,136,5.39,6)
    if motif==3:
        for k in range(6):
            angle=pi*k/3
            harness.add(egg((sin(angle)*6.6,y-1,136+cos(angle)*6.6),(2.22,1.67,4.64),(0,60*k,0)))
        pearl(lens,0,y-1.85,136,3.11)
    if motif==4:
        for k in range(3):
            harness.add(rod((0,y+.84*k,128-8*k),3.78,1.72,(90,0,0)))
            circle(lens,0,y-1.41+.84*k,128-8*k,1.84,.65)
        star(lens,0,y-1.7,136,4.6)
    if motif==5:
        for k in range(3): triangle(harness,0,y,136,7.97+k*1.82,.85,k*pi/3)
        triangle(lens,0,y-1.84,136,4.19,.92,pi)
    if i==7:
        for k in range(7):
            x=-11+3.27*k
            harness.add(rod((x,y+abs(x)*.31,126-x*.58),1.36,4.12,(0,31,0)))
            lens.add(cone((x+1.6,y+abs(x)*.33,129-x*.58),(x+3.4,y+abs(x)*.33,132-x*.58),1.17,.26))
    fig.piece("pectorale",alloy,harness,2700,patina(c,amount=.28,seed=i+32),rigid("spine_05"))
    fig.piece("locket",light,lens,750,dye(d),rigid("spine_05"),small=1.27)
    for s,side in [(-1,"r"),(1,"l")]:
        x=26 if f==1 else 23
        plate=Clay((s*x-29,-22,119),(s*x+29,30,181),.42)
        lining=Clay((s*x-29,-24,120),(s*x+29,33,181),.41)
        plate.add(egg((s*x,-2,145),(11.72,13.1,8.12),(0,26*s,0)))
        plate.both(lambda X,Y,Z:143.9-Z-.5*(s*X-x))
        lining.add(hoop((s*x,-2,144.3),10.77,1.26,(0,26*s,0),1.2))
        if i in (0,1,6,21):
            for k in range(4):
                lining.add(egg((s*(x+2.62*k),-8+k*3,150-k*.9),(4,6.38,4.9),(12,s*18,0)),.94)
                if i==1: plate.add(cone((s*(x+2.62*k),-8+k*3,150-k*.9),(s*(x+6+3*k),-6+k*3,161-k),1.7,.18))
        elif i in (2,10,16,23,27):
            for k in range(4):
                plume(plate if k%2 else lining,s,x+2*k,-5+k*2,150-k*2,2.64,18-4*k,11+k*2,3)
        elif i in (3,12,15,17,29):
            for k in range(4):
                tip=(s*(x+4+4*k),-5+3*k,166-3*k)
                pinion(lining,(s*(x+2*k),-2,149-k),tip,2.85)
                if i in (3,29): pearl(plate,*tip,1.8)
                if i==15: plate.add(egg((s*(x+4),-9,151),(5.3,3.41,6.2),(0,s*24,0)))
        elif i in (4,7,9,14,19,24):
            at=(s*(x+5),-1,150)
            plate.add(rod(at,7.26,2.5,(90,0,0)))
            circle(lining,at[0],-4,150,5.86,1.21)
            for px,py,pz in ring_points(at[0],-3,150,7.44,9):
                plate.add(block((px,py,pz),(1.41,1.43,1.28),None,.63))
            star(lining,at[0],-4,150,4.25)
        elif i in (5,13,20,26):
            for k in range(3):
                px,py,pz=s*(x+k*4),-4+k*2,151-k*1.63
                plate.add(rod((px,py,pz),4.26,1.45,(90,0,0)))
                circle(lining,px,py-1.49,pz,3.58,.72)
        elif i==18:
            for k in range(3):
                lining.add(path([(s*(x+2*k),-3+k*5,149),(s*(x+6+3*k),-4+k*6,154),
                                 (s*(x+14+2*k),-6+k*7,153),(s*(x+16+k*3),-8+k*7,140+k*2)],
                                [2.3,2.8,2,.42]),1)
        elif i in (22,25):
            for k in range(3):
                plume(lining,s,x+k*2,-5+k*3,146,2.91,16-k*4,6+k*3,-7)
        else:
            for k in range(4):
                layer=plate if k%2 else lining
                layer.add(block((s*(x+2.84*k),-3,152-k*2.12),(3.11,8.7,3.2),
                                (0,s*(13+4*k),0),.86))
                pinion(plate,(s*(x+k*2),-3,150-k),(s*(x+4+4*k),-3+k*2,161-k*3),1.84)
        def lift(v,r,side=side):
            return {"clavicle_"+side:np.full(len(v),.74,F),"upperarm_"+side:np.full(len(v),.26,F)}
        fig.piece("epaulette_"+side,alloy,plate,1750,patina(c,tuple(v*.37 for v in a),amount=.36),lift)
        fig.piece("epaulette_edge_"+side,"Bone",lining,1510,dye(b,1.49,.62,.13,4.75),lift)

def headwear(i,fig):
    a,b,c,d=COLOURS[i]
    head=rigid("head")
    inner=Clay((-23,-30,142),(23,23,192),.32)
    hood=Clay((-29,-23,142),(29,35,212),.38)
    trim,glow,plumes=[Clay((-38,-32,139),(38,38,216),step) for step in (.36,.34,.4)]
    if i in FACES:
        human(i,fig)
        # A high folded collar physically closes the neckline all the way around.
        hood.add(hoop((0,1,154),10.7,3.76,(0,1,0),1.11))
        hood.add(hoop((0,2.5,152),13,2.78,(6,-3,0),1.03),1.44)
        hood.add(egg((0,7,164),(12.1,9.4,12.5)))
        hood.cut(egg((0,-4.6,169),(10.96,10.36,14.21)))
        for s in (-1,1):
            trim.add(hoop((s*8.21,-3.92,164.7),2.44,.68,(90,0,0)))
            pearl(glow,s*8.21,-4.12,162.3,1.09)
    else:
        inner.add(egg((0,-2.5,169.5),(10.36,11.44,12.24)))
        inner.add(cone((0,-1,148),(0,-1,165),8.28,7.5),2.5)
        hood.add(egg((0,2,171.35),(13.21,15.12,14.64)))
        hood.add(egg((0,4,158.6),(14.34,12.92,12.71)),3.2)
        hood.cut(egg((0,-12.7,168.3),(10.1,12.8,12.51)),.84)
        if i%5!=1:
            for s in (-1,1):
                hood.add(path([(0,-9,182),(s*8.7,-10,176),(s*11,-9,170),(s*11.5,-9,161),(s*14,-8,153)],
                              [1.92,2.3,2.43,3.2,4.12]),2.12)
        hood.add(hoop((0,1,154),11.3,3.25,(1,-2,0),1.1))
    (thunder,vesper,trail,garden,tide,pole)[i//5](i,inner,hood,trim,glow,plumes)
    if i not in FACES:
        fig.piece("shade","Leather",inner,2040,dye((.009,.011,.016),1.38,.54,.15,3.7),head,small=1.51)
    fig.piece("cowl_aurora","Steel" if i%5==1 else "Cloth",hood,4600,dye(a,1.41,.57,.16,5.1),head,small=1.16)
    fig.piece("filigree","Brass" if c[0]>=c[2] else "Steel",trim,5900,patina(c,tuple(v*.22 for v in b),amount=.27,seed=i),head,small=1.48)
    fig.piece("plumes","Bone",plumes,4620,dye(b,1.45,.53,.136,4.5),head,small=1.4)
    fig.piece("lucent","Amber" if d[0]>d[2] else "Teal",glow,1840,dye(d,1.13,.85,.04,4.23),head,small=1.72)


def thunder(i,inner,hood,m,g,p):
    if i==0: # Cloudbinder's billowing thunderhead and forked lightning
        hood.add(egg((0,4,179.9),(12.2,12,9)))
        for k,(x,y,z,r) in enumerate([(-14,5,183,6),(-10,4,189,7),(0,4,193,8.6),(9,5,189,7),(16,7,184,6.2)]):
            hood.add(egg((x,y,z),(r,r*.96,r*.93)),1.6)
            pearl(p,x+1.27,y-r*.81,z-1,r*.58)
        for s in (-1,1):
            m.add(path([(0,-8.7,175),(s*8,-7,177.2),(s*12,0,180),(s*17,2,184)],[1.06,1.39,1.84,1.18]))
            g.add(path([(s*15,0,182),(s*19,0,174),(s*14,-1,175),(s*21,-2,163)],[1.58,1.16,1.22,.12]))
            for k in range(3): pearl(m,s*(8+k),-7,177.6+2.26*k,1.08)
        stone(g,0,-9.35,177,2.07,4.44)
    if i==1: # Tuskguard's two long ivory defenders
        visor(g,170,-14.2,1.16,9)
        hood.add(egg((0,-9,160),(10.7,7.02,6.57)))
        for s in (-1,1):
            p.add(path([(s*7,-10,159),(s*14,-16,156),(s*19,-15,164),(s*20,-9,176),(s*18,-5,182)],
                       [4.33,3.83,3.02,1.42,.15]),1.02)
            m.add(egg((s*8,-12.6,163),(7.17,4.04,4.11),(0,17*s,0)))
            m.add(egg((s*7,-12,174.8),(7.23,2.74,2.32),(0,24*s,0)))
            m.add(rod((s*13,1,170),6.92,2.4,(0,90,0)))
            m.add(path([(s*3,-15,165),(s*8,-13,180),(s*3,-6,186)],[1.04,1.43,1.2]))
            g.add(cone((s*1.5,-16.1,160),(s*4,-16,164),.82,.92))
        m.add(hoop((0,1,179),13.09,1.58,None,1.09))
        m.add(egg((0,-14.8,168.2),(2.54,3.21,5.21)))
        p.add(egg((0,2.5,183.72),(3.4,13,6.8)))
        stone(g,0,-14.49,178,2.06,4.64)
    if i==2: # Kitewarden's split streamers and taut kite frame
        hood.add(egg((0,2,178.7),(11.23,12.72,6.68)))
        m.add(hoop((0,1.7,175.6),11.54,1.32,None,1.1))
        for s in (-1,1):
            x=s*13
            diamond(m,x,6,183,10.62,14.4,1.14)
            p.add(egg((x,6,183),(6.44,1.1,9.03)))
            p.add(cone((x,6,176),(x,6,170),3.71,.28))
            p.add(cone((x,6,189),(x,6,196),3.71,.28))
            m.add(cone((x,4.3,170),(x,4.3,196),.73))
            m.add(cone((x-9,4.3,183),(x+9,4.3,183),.69))
            pearl(g,x,3.17,183,1.8)
            for j in range(2):
                p.add(path([(x+s*j,6,170),(x+s*(6+j),4,166),(x+s*(4+j*4),6,159),(x+s*(8+j*6),5,154+j*2)],
                           [1.38,1.47,1.11,.26]))
        diamond(m,0,-10.71,177,3.41,5.66,1.1)
        stone(g,0,-10.78,177,1.77,3.77)
    if i==3: # Thornveil's poison rose and thorned wire
        visor(g,169.8,-14.2,1.04,14)
        p.add(egg((0,-11.3,161.66),(10.62,4.16,5.54)))
        for s in (-1,1):
            for k in range(4):
                m.add(path([(s*1.2,-14,173),(s*(8+k),-11,176-3.71*k),
                            (s*(13+2*k),-7,181-4*k),(s*(8+4*k),-2,194-4*k)],
                           [1.1,1.65,1.43,.27]))
                pinion(p,(s*(12+2*k),-7,181-4*k),(s*(17+3*k),-10,185-k*4),1.5)
        for k in range(7):
            r=pi*2*k/7
            p.add(egg((6.74*sin(r),-9.2,185.5+6.74*cos(r)),(3.28,2.84,5.22),(0,360*k/7,14)))
        filigree(m,0,-11,185.5,4.61,7)
        pearl(g,0,-12,185.5,3.2)
        for k in range(4):
            s=(-1)**k
            m.add(cone((s*6,-15.1,165-k*2.19),(-s*6,-15.1,161-k*2.1),.69))
    if i==4: # Sandwright carries the last glowing grain under brass
        for s in (-1,1):
            filigree(m,s*5.48,-13.4,169.6,4.82)
            g.add(rod((s*5.48,-13.25,169.6),4.02,1.27,(90,0,0)))
            m.add(rod((s*13,1,170),7.41,2.99,(0,90,0)))
            p.add(rod((s*16,1,170),4.34,1.08,(0,90,0)))
            m.add(cone((s*8,-2,181),(s*8,-2,204),1.21))
            m.add(cone((s*9,-11,175),(s*7,-9,182),1.45))
        for z in (182,204):
            p.add(rod((0,-1,z),10.12,1.31))
            m.add(hoop((0,-1,z),9.88,1.03))
        m.add(cone((0,-1,183),(0,-1,193),6.93,.95))
        m.add(cone((0,-1,193),(0,-1,203),.94,6.95))
        g.add(cone((0,-8,185),(0,-8,189),4.55,.36))
        g.add(cone((0,-8,197),(0,-8,201),2.1,4.81))
        g.add(cone((0,-8,189),(0,-8,197),.61))
        p.add(block((0,-12,161),(8.12,3.94,4.16),None,1.72))
        for k in range(-2,3): m.add(rod((k*2.71,-16,161),.78,3.62))

class LocalClay(Clay):
    """Sparse trilinear lookup for the costume's many small independent pieces.

    During AO integration most samples for a particular gem or buckle lie well
    outside that component. Reject them before computing the eight grid weights.
    """
    def __init__(self,old):
        self.h,self.lo,self.n,self.f=old.h,old.lo,old.n,old.f
        self.bound=self.n-1.001
        self.pitch=self.n[2]*self.n[1]
        self.field=self.f.ravel()

    def sample(self,p):
        q=(np.asarray(p,F)-self.lo)/self.h
        x,y,z=q.T
        inside=(x>=0)&(x<=self.bound[0])&(y>=0)&(y<=self.bound[1])&(z>=0)&(z<=self.bound[2])
        sparse=not inside.all()
        if sparse:
            vals=np.full(len(p),self.FAR,F)
            if not inside.any(): return vals
            q=q[inside]
        whole=q.astype(np.int32)
        x,y,z=(q-whole).T
        idx=(whole[:,0]*self.n[1]+whole[:,1])*self.n[2]+whole[:,2]
        f=self.field
        def plane(k):
            n=k+self.n[2]
            return (f[k]*(1-z)+f[k+1]*z)*(1-y)+(f[n]*(1-z)+f[n+1]*z)*y
        result=(plane(idx)*(1-x)+plane(idx+self.pitch)*x).astype(F)
        if not sparse: return result
        vals[inside]=result
        return vals

    def verify(self,other,rng):
        points=self.lo+(rng.random((1024,3))*1.3-.15)*self.h*self.n
        reference=other.sample(points)
        probe=self.sample(points)
        assert np.allclose(reference,probe,rtol=1e-6,atol=1e-6),np.max(np.abs(reference-probe))

def build(i,size):
    hero=IDS[i]
    start=time.time()
    K.say("Sculpt "+hero)
    fig=SCULPT[i%5]()
    fig.name="SK_"+hero
    tailor(i,fig,colours=COLOURS)
    # Keep this cast independent from the diving pack and original guard lames.
    fig.pieces=[p for p in fig.pieces if p.name!="air" and not p.name.startswith("lame_")]
    for piece in fig.pieces:
        if piece.name in ("over","coat","kilt","apron"):
            def hem(x,y,z):
                # On a thin fabric shell a negative push squeezes both sides
                # inward. Retain a full voxel of cloth in every trough so the
                # lower skirt and the archer's coat cannot develop pinholes.
                wave=np.sin(np.arctan2(y,x)*(6+i//5)+i+.04*z)
                relief=.77+.69*wave if i%5 in (0,2) else .58+.93*wave
                return relief*step01(82,38,z)
            piece.clay.push(hem)
    headwear(i,fig)
    regalia(i,fig)
    rng=np.random.default_rng(31337+i)
    for part in fig.pieces:
        fast=LocalClay(part.clay)
        fast.verify(part.clay,rng)
        part.clay=fast
    fig.build(72000,hide=1.54)
    fig.bake(size,K.ART)
    fig.export(K.ART)
    K.say(f"{hero} ready in {time.time()-start:.1f}s")

def main():
    words=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    ap=argparse.ArgumentParser()
    ap.add_argument("heroes",nargs="*")
    ap.add_argument("--skip",action="store_true")
    ap.add_argument("--size",type=int,default=2048)
    ap.add_argument("--pictures",action="store_true")
    ap.add_argument("--optix",action="store_true")
    ap.add_argument("--icons",action="store_true")
    ap.add_argument("--samples",type=int,default=27)
    args=ap.parse_args(words)
    for name in args.heroes or IDS:
        i=IDS.index(name)
        if args.pictures or args.icons:
            if args.skip and all((EXPORT/f"T_{k}_{name}.png").exists() for k in ("Class","Portrait","Figure")): continue
            render(i,samples=args.samples,icons=args.icons,roster=ROSTER,colours=COLOURS,
                   manifest_name="aurora_figures.txt",large=True,human=i in FACES,optix=args.optix,full_collar=True)
        elif not args.skip or not Path(K.ART,f"SK_{name}.fbx").exists(): build(i,args.size)
        gc.collect()

def vesper(i,inner,hood,m,g,p):
    if i==5: # Dreamteller's velvet sleep mask, silver moon, swinging tassels
        for s in (-1,1):
            p.add(egg((s*3.78,-9.5,169.68),(4.97,2.33,3.55),(0,12*s,0)))
            m.add(path([(0,-11.5,172),(s*4.44,-11.16,173),(s*8.2,-8.6,171),
                        (s*5,-11,166.71),(s*1.76,-11.51,168.5)],[.69,.76,.67,.67,.6]))
            g.add(path([(s*1.92,-11.73,170.26),(s*4,-11.92,169.35),(s*6.7,-11.43,170.56)],[.24,.57,.33]))
            for k in range(3):
                z=174+5*k
                m.add(cone((s*(11+k),-2,z),(s*(11+k),-2,z-13),.42))
                star(g,s*(11+k),-2,z-13,2.66)
        hood.add(path([(0,3,175),(0,3,184),(5,3,192),(13,2,195),(19,1,192),(21,-2,184)],
                      [10,10.4,7.7,5.6,3.85,.71]),2.05)
        m.add(hoop((0,2,181),10.77,1.43,None,1.13))
        circle(m,21,-2,180,4.48,.88)
        star(g,21,-2.39,180,2.91)
        p.add(rod((-3,-8,183),7.7,1.26,(90,0,0)))
        p.cut(rod((-.21,-8,185.8),6.04,3.06,(90,0,0)))
        star(m,-.47,-8.93,185.17,3.45)
    if i==6: # Pearlguard's radial shell, with a scalloped outer margin
        visor(g,169,-14.12,1.2,5)
        for k in range(-5,6):
            a=k*10
            x,z=27.8*sin(radians(a)),174+27.8*cos(radians(a))
            p.add(egg((x*.64,5,174+(z-174)*.64),(3.29,2.84,11.87),(0,a,0)),.72)
            m.add(cone((0,2,174),(x,3,z),.77,1.13))
            pearl(hood,x,3,z,2.14)
        for s in (-1,1):
            for k in range(5):
                p.add(egg((s*(6+1.52*k),-12.36+k*1.8,159+k*.7),(2,3.92,6.08),
                          (0,32*s,0)),.58)
                pearl(m,s*(1.65+k*2.84),-13.4+k*.72,175+k*.92,1.72)
            m.add(cone((s*7,-13.35,167),(s*1,-15.1,153),1.32,.46))
        filigree(m,0,-13.63,179,5.77,8)
        pearl(g,0,-14,179,4.16)
    if i==7: # Flintlock, powder-black cocked hat, feather and cartridge belt
        hood.add(egg((0,2,181),(14,13.45,7.88)))
        hood.add(egg((0,-2,177.84),(22.2,16.9,2.45),(6,0,-4)))
        hood.add(block((0,12,183),(20.3,4.21,7.97),(0,-3,0),3.84))
        for s in (-1,1):
            m.add(path([(0,-16,178),(s*11,-14,180),(s*18,-7,182),(s*20,6,187),(s*15,11,189)],
                       [.85,1.05,1.23,1.35,1.2]))
        p.add(egg((11,2,190),(3.44,3.91,13.77),(11,37,0)))
        m.add(cone((5,1.3,181),(21,2,202),1.08,.12))
        circle(m,-3.7,-10.3,169.5,3.2,.74)
        g.add(rod((-3.7,-10.24,169.5),2.54,.96,(90,0,0)))
        m.add(path([(-6.6,-10,171),(-8.65,-3,173),(-11,2,175)],[.68,.76,1.01]))
        p.add(egg((0,-8.9,158.16),(5.58,2.28,4.86)))
        for s in (-1,1): p.add(egg((s*2.4,-11.54,163),(3.56,1.26,1.14),(0,s*13,0)))
        filigree(m,0,-16.94,179.7,3.21)
        star(g,0,-17,179.7,2.63)
    if i==8: # Oathbreaker's split crown and stitched mouth
        visor(g,170,-14.11,1.1,15)
        m.add(hoop((0,1,178),13.64,1.84,None,1.15))
        for k in range(9):
            theta=2*pi*k/9
            x,y=13.14*sin(theta),1-15*cos(theta)
            h=(8,17,6,13,15,12,4,11,7)[k]
            m.add(cone((x,y,178),(x*1.22,y*1.18,178+h),2.83,.22 if h>10 else 1.98))
            if h>10: pearl(g,x*1.16,y*1.12,175+h,1.14)
        m.cut(block((-4.3,-13,181),(1.63,4,9),(0,-27,0),.12))
        for s in (-1,1):
            p.add(egg((s*7,-13.25,163.1),(5.96,2.24,5.49),(0,s*32,0)))
            m.add(cone((s*9,-12,172),(s*2,-15,156),1.02,.61))
            for k in range(3):
                x=s*(1.81+2.53*k)
                m.add(cone((x,-15,165),(x*.94,-15,159+k*1.1),.62))
        g.add(path([(-4.28,-14.3,177),(0,-14.73,172),(-1.8,-14.47,168),(2,-15.68,163)],[.91,.73,.69,.28]))
        p.add(path([(0,2,181),(4,6,192),(12,11,197),(21,9,194),(25,8,183)],
                   [4.14,4.37,3.77,2.23,.26]),1.6)
    if i==9: # Swarmkeeper's leather comb hood and layered bee eyes
        for s in (-1,1):
            p.add(egg((s*6.2,-11.1,169.48),(5.9,4.24,7.42),(0,s*21,0)))
            for x,y,z in ring_points(s*6.21,-15,169.5,3.36,6):
                pearl(g,x,y,z,1.32)
            pearl(g,s*6.2,-15.26,169.5,1.72)
            m.add(path([(s*4,-8,179),(s*8,-9.6,190),(s*14,-8,197),(s*19,-6,197)],[1.22,1.08,.91,1.34]))
            pearl(g,s*19,-6,197,1.84)
            for k in range(2):
                p.add(egg((s*(15+k*2),4,177-k*8),(4.4,2.84,9.12),(0,s*(27+k*19),0)))
        for k in range(4):
            (m if k%2 else p).add(hoop((0,1,178+k*3.41),12.8-k*2.43,2.36,None,1.09))
        for x,z in [(0,161),(-5.1,158.3),(5.1,158.3)]:
            pts=list(ring_points(x,-12.13,z,3.16,6,pi/2))
            m.add(path(pts+pts[:1],[.89]*7))
            pearl(g,x,-12.15,z,1.74)
def trail(i,inner,hood,m,g,p):
    if i==10: # Cometseer's white ice and rising vapour trail
        visor(g,169.72,-14.05,1.14,12)
        hood.add(path([(0,2,177),(1,4,185),(6,6,192),(11,9,193),(19,14,191)],
                      [9.11,8.5,6.31,4.63,.21]))
        for k in range(5):
            x=k*3.13-8
            p.add(path([(x,-7,176),(x,-6,187),(x+4,1,196),(x+11,5,201),
                        (x+20+k*.69,12,203-k*2)],[2.71,3.12,2.91,1.61,.15]))
        for s in (-1,1):
            m.add(path([(0,-14.16,175),(s*9,-12,176),(s*14,-3,180),(s*8,7,188)],
                       [.92,1.33,1.24,.37]))
            for k in range(3): p.add(cone((s*(4+k*3),-12+k,165),(s*(2+k*5),-14+k,153-k),2.56,.12))
            g.add(cone((s*10,-12,179),(s*8.4,-6,190),.94,.27))
        circle(m,0,-14.03,179.11,5.87,.93)
        star(g,0,-14.17,179.11,5.19,4)
    if i==11: # Basaltborn's split obsidian pillars
        for k in range(7):
            x=(k-3)*4.52
            h=[15,21,18,24,20,16,13][k]
            top=174+h
            p.add(block((x,1,top-11),(2.97,11.31,11),(0,(k-3)*4,0),.86))
            m.add(block((x,-10,top-2.4),(2.44,2.62,3.14),(0,(k-3)*4,0),.82))
            g.add(path([(x,-12,176),(x-1,-12,182),(x+.85,-11.62,184),(x,-11.88,top-3)],
                       [.93,.63,.71,.43]))
        for s in (-1,1):
            hood.add(block((s*10,-9,164.6),(5.13,6.61,7.81),(0,14*s,0),1.59))
            m.add(block((s*8,-11,174),(8.1,5.88,2.17),(0,s*14,0),.63))
            g.add(block((s*6.9,-15.97,170),(6.11,.97,.81),(0,s*14,0),.47))
            g.add(path([(s*10,-15.72,169),(s*7,-16,165),(s*10,-15.98,161),(s*9,-14,158)],
                       [1.04,.84,.91,.45]))
            for k in range(3): p.add(block((s*(3+k*3.9),-12-.63*k,162-k*2.62),(2.71,3.11,3.8),(0,-s*20,0),.61))
        g.add(path([(0,-16.91,174),(-2,-16,160),(0,-14,155)],[1.01,.79,.34]))
    if i==12: # Fenrider's hood of reeds and willow leaves
        hood.add(egg((0,3,180),(12.88,12.64,7.31)))
        m.add(hoop((0,1,177),11.73,1.12,None,1.05))
        for s in (-1,1):
            for k in range(4):
                x=s*(9+k*2.51)
                z=191-5*k
                m.add(cone((s*8,-6,175),(x,4,z),1.07,.46))
                p.add(egg((x,4,z),(2.24,1.96,7.08),(0,s*(17+k*9),0)))
                p.add(egg((s*(9+k*2.82),-4+k*3,171-3*k),(1.66,1.86,6.42),(0,-s*(18+k*8),0)))
                pearl(g,x,-2.2,z-3,1.02)
            m.add(path([(0,-8.14,175),(s*6,-8.21,176),(s*11,-1,175),(s*12,2,165)],[.84,1.01,1.26,.82]))
        for k in range(3):
            x=4*k-4
            m.add(cone((x,4,181),(x*1.45,7,198-k*3.3),.77))
            p.add(rod((x*1.45,7,198-k*3.3),1.46,3.54))
        stone(g,0,-8.92,176.6,1.84,3.31)
    if i==13: # Mirage, bright veil, mirrored discs and coin fringe
        hood.add(egg((0,2,181),(13.32,13.71,7.68)))
        hood.add(hoop((0,1,181),10.32,4.22,(11,-9,0),1.06))
        hood.add(hoop((0,1,179),10.04,3.92,(-7,10,0),1.08))
        p.add(hoop((0,1,178),12.14,1.29,(8,-4,0),1.12))
        for s in (-1,1):
            m.add(rod((s*12.4,-.74,169.55),7.85,1.42,(90,0,0)))
            circle(p,s*12.4,-2,169.55,6.71,1.03)
            circle(g,s*12.4,-2.42,169.55,4.24,.59)
            for k in range(4):
                x=s*(9+k*2.34)
                m.add(cone((x,-2,164),(x,-1.13,153+1.72*k),.62))
                m.add(rod((x,-1.13,153+1.72*k),1.72,.77,(90,0,0)))
            for k in range(3):
                plume(p,s,3+k*3,2,182,1.66,14-3*k,7+k*2,-2)
        m.add(rod((0,-12.31,180),5.76,1.61,(90,0,0)))
        star(g,0,-14.2,180,4.2)
        stone(p,0,-11,174,1.28,3.56)
    if i==14: # Wirewalker's insulated spools, arced copper leads
        for s in (-1,1):
            m.add(rod((s*12,-1,171),8.64,5,(0,90,0)))
            for k in range(5):
                p.add(hoop((s*(11.34+1.7*k),-1,171),7.79,1,(0,90,0)))
            g.add(rod((s*18,-1,171),5.2,1.5,(0,90,0)))
            for k in range(3):
                m.add(path([(s*(15-k),1,178),(s*(18+k*3),1,183),(s*(19+k*2),2,190+k*2),
                            (s*(13+k*2),3,197+k*1.2),(s*(8+k*2),1,196+k*1.1),(s*3,-3,182)],
                           [.88,1,1,1,.82,.73]))
            m.add(egg((s*5.6,-12.8,169.65),(6.21,2.41,4.74),(0,s*16,0)))
            g.add(egg((s*5.6,-13.64,169.65),(4.52,2.31,2.95),(0,s*16,0)))
            m.add(cone((s*5,-10,179),(s*9,-5,191),1.21))
            pearl(g,s*9,-5,191,1.94)
        for z in (157,161,165):
            p.add(hoop((0,-2.5,z),10.72,1.46,(7,0,0),1.14))
        circle(m,0,-12.81,178.42,3.26,.86)
        pearl(g,0,-13.7,178.42,2.43)
def garden(i,inner,hood,m,g,p):
    if i==15: # Orchidist. Hanging buds and asymmetrical orchid sprays.
        m.add(hoop((0,1,176.7),10.6,1.11,None,1.04))
        for s in (-1,1):
            for k in range(3):
                p.add(egg((s*(8+k*1.87),2+k*3,182-k*1.21),(3.57,2.96,12.1),
                          (0,s*(31+k*11),0)))
            m.add(path([(s*4,-7,175),(s*8,-7,181),(s*17,2,191),(s*23,4,184),(s*24,3,177)],
                       [1.13,1.44,1.12,.89,.62]))
            for k in range(3):
                px=s*(20+2.15*k)
                hood.add(egg((px,4,181-k*3.19),(2.12,2.13,3.5)))
                pearl(g,px,2,180-k*3.19,1.18)
        for k in range(5):
            a=2*pi*k/5
            hood.add(egg((6.34*sin(a),-6.75,184.24+6.34*cos(a)),(4.29,2.45,7.32),(0,72*k,0)),.42)
        m.add(egg((0,-9.18,183.8),(4.24,1.93,4.41)))
        for s in (-1,1): pearl(g,s*2,-11.12,183.26,1.78)
        stone(g,0,-11.16,185.47,1.54,3.4)
    if i==16: # Galeheart. Swept silver wings and an eagle's plated beak.
        visor(g,169.5,-14.1,1.01,12)
        for s in (-1,1):
            for k in range(5):
                layer=m if k==0 or k==4 else p
                plume(layer,s,9+k*.7,1+k*2,177-k*3.1,3.4,22-k*3,12+k*2.4,6-k*2)
                pinion(p,(s*8,-11,168-k),(s*(12.44+k),-6,164-k*3.31),1.76)
            brow(m,[(0,-14.56,175),(s*7,-13,175),(s*15,-6,181)],1.26)
            p.add(egg((s*7.2,-12,173.88),(8.1,2.64,2.14),(0,18*s,0)))
            m.add(rod((s*13.6,-1.08,170),5.75,2.29,(0,90,0)))
            g.add(rod((s*16.12,-1.08,170),3.31,.74,(0,90,0)))
        m.add(cone((0,-11,172),(0,-20,166),3.5,2.68))
        m.add(cone((0,-20,166),(0,-18,157.62),2.74,.2))
        stone(g,0,-14.87,178,1.92,4.61)
        p.add(egg((0,4,185),(3.81,13.48,5.98),(-19,0,0)))
    if i==17: # Stagcaller. Two weathered copper beams with cut tines.
        hood.add(egg((0,3,179),(11.47,12.51,6.81)))
        m.add(hoop((0,1,176),10.23,1.19,None,1.12))
        for s in (-1,1):
            p.add(egg((s*15.5,4,176.9),(3.42,3.43,8.19),(0,s*56,0)))
            m.add(path([(s*6,-4,176),(s*10,0,182),(s*16,2,187),(s*23,3,195),(s*28,6,205)],
                       [2.97,3.42,2.34,1.64,.27]),1.23)
            for k,(x,z) in enumerate([(10,182),(16,187),(23,195)]):
                y=k+1
                m.add(path([(s*x,y,z),(s*(x-1.96),y-2,z+6),(s*(x-1.16),y-1,z+12.6-k)],
                           [1.97,1.42,.16]),.83)
                pearl(g,s*(x+.44),y-2,z+1.2,1.01)
            m.add(path([(0,-9.7,175),(s*6.46,-7.38,178),(s*11,0,180)],[.85,1.26,1.72]))
            p.add(egg((s*3.4,-9.1,159.51),(2.08,1.94,3.67),(0,-22*s,0)))
        stone(g,0,-10.03,175.92,1.91,3.41)
    if i==18: # Cuttleblade. Subtle crown ridges, hooked arms and siphons.
        hood.add(egg((0,7,182),(13.46,16.81,13.8),(29,0,0)),3.19)
        for s in (-1,1):
            p.add(egg((s*7,-12.31,170.54),(5.51,3.63,4.27),(0,s*13,0)))
            g.add(egg((s*7,-14.87,170.54),(3.84,1.73,2.05),(0,s*13,0)))
            inner.add(egg((s*7,-16.22,170.54),(1.04,.73,2.1)))
            for k in range(4):
                x=2.16+4*k
                y=-13+2*k
                rootz=164+1.8*k
                points=[(s*x,y,rootz),(s*(x+1.41),y-2,157),(s*(x+5.76),y-2.6,150+k*.4),
                        (s*(x+11),y-1.4,153+k),(s*(x+12),y+1.46,160+k)]
                p.add(path(points,[3.28,2.7,2.24,1.39,.41]),.83)
                for j in (1,2,3):
                    u,v,w=points[j]
                    pearl(m,u,v-2.03,w,1.13)
            m.add(path([(s*8,-7,177),(s*12,-1,182),(s*8,7,193),(s*5,17,193)],[1.14,1.31,1.04,.34]))
        stone(g,0,-12.66,178,2.27,4.64)
    if i==19: # Starforger's nested armillary and riveted black-chrome hood
        hood.add(block((0,-1,168),(11.19,12.64,11.11),None,4.82))
        for s in (-1,1):
            p.add(egg((s*9.01,-10.42,164),(3.81,3.37,7.7),(0,s*17,0)))
            m.add(rod((s*13,0,171),6.22,2.51,(0,90,0)))
            m.add(cone((s*12,0,176),(s*9,4,192),1.18))
            g.add(block((s*5.13,-14.16,170.32),(4.26,.87,.92),(0,s*7,0),.71))
        m.add(block((0,-13.92,164.44),(5.46,1.35,2.56),None,1.3))
        for k in range(-1,2): g.add(rod((k*2.87,-15.14,164.44),.62,1.73))
        for k in range(3):
            m.add(hoop((0,3,187),14.23+2.64*k,1.21,(57+k*19,17*k,k*22)))
        for k,(x,y,z) in enumerate(ring_points(0,3,187,19.43,7)):
            pearl(p,x,y,z,2.38)
            star(g,x,y-2.05,z,2.22,4)
        star(m,0,-12.23,180,7.21,6)
        star(g,0,-13.42,180,4.27,6)
def tide(i,inner,hood,m,g,p):
    if i==20: # Tollkeeper's copper tally crown, hanging coin strings
        hood.add(egg((0,3,182),(11.51,13.88,9.24)))
        p.add(hoop((0,1,178.56),11.14,2.37,None,1.04))
        for k in range(7):
            theta=2*pi*k/7
            x,y=10.23*sin(theta),1-12.63*cos(theta)
            m.add(rod((x,y,182+2*(k%2)),4.44,1.1,(90,0,360*k/7)))
            pearl(g,x,y-1.06,182+2*(k%2),1.22)
        for s in (-1,1):
            for k in range(2):
                x=s*(11.71+4*k)
                m.add(cone((s*9,-2,179),(x,-5,167),1.05))
                for j in range(3):
                    m.add(rod((x,-5,167-j*5.13+2.56*k),2.64,.86,(90,0,0)))
                    pearl(p,x,-5.84,167-j*5.13+2.56*k,.98)
            p.add(egg((s*2.73,-10.48,163),(3.49,1.67,1.15),(0,14*s,0)))
        p.add(path([(0,-9.46,160),(0,-11.4,156),(0,-13,149)],[3.15,2.44,.86]))
        m.add(hoop((0,-12.8,151),1.71,.71))
        m.add(cone((0,2,186),(0,2,196),2.48,2.08))
        circle(m,0,2,200,4.72,1.78)
        pearl(g,0,2,200,2.31)
    if i==21: # Glacierborn. A polar bear head carved into a padded helm.
        hood.add(egg((0,2.04,174.92),(15.45,14.5,13.93)))
        p.add(egg((0,-6.63,169.51),(13.72,10.16,14.11)))
        p.add(egg((0,-15.42,164.23),(8.24,7.42,6.19)),2.41)
        inner.add(egg((0,-21.94,166.81),(5.19,3.93,2.8)))
        for s in (-1,1):
            p.add(egg((s*11.4,1,183.71),(5.17,3.41,5.76)))
            inner.add(egg((s*11.4,-1.62,183.71),(3.44,1.71,3.99)))
            inner.add(egg((s*6.84,-15.24,170.04),(3.83,1.87,2.01),(0,s*16,0)))
            pearl(g,s*6.87,-16.34,170.07,1.43)
            for k in range(4):
                pinion(p,(s*(9+k*.61),-9+k*4,168+k*1.2),(s*(13+k*1.41),-12+k*4.2,151+k*2.26),3.63)
            m.add(path([(s*12,-9,173),(s*16,1,173),(s*16,1,163),(s*8,-12,159)],[1.89,2.43,2.26,1.32]))
            m.add(cone((s*5,-18.12,161),(s*5.24,-17.64,155),1.37,.2))
        m.add(hoop((0,2,181.01),13.71,1.41,None,1.19))
        diamond(m,0,-14.95,179.21,4.24,6.1,1.12)
        stone(g,0,-15.17,179.21,2.56,3.86)
    if i==22: # Spindrifter, the crest of a breaking wave
        hood.add(egg((0,3,180.2),(11.81,12.98,6.91)))
        hood.add(path([(-8,3,176),(-10,3,187),(-5,3,195),(3,2,198),(11,2,195),(13,3,190),(10,3,187)],
                      [6.71,5.88,5.36,4.48,3.46,2.82,.36]),1.43)
        p.add(path([(-12,-1,177),(-9,-2,189),(-5,-3,196),(3,-3,199),(11,-1,196),(13,0,191)],
                   [1.65,2.32,2.5,2.39,2.19,.64]))
        for k in range(8):
            a=k*.34-.27
            r=14.1+(k%3)*1.71
            x,z=-r*cos(a),186+r*sin(a)
            pearl(p,x,-3,z,1.74)
            pearl(g,x-.61,-4,z+1.16,.92)
        for s in (-1,1):
            m.add(path([(0,-9,175),(s*7,-7.67,177),(s*11,-3,176),(s*13,-4,166)],
                       [1.17,1.37,1.66,.86]))
            for k in range(3): plume(p,s,8+k*1.66,-4,174-k*3.44,2.22,6+2*k,8+k*3,-4)
        filigree(m,0,-10.62,177.96,3.36)
        pearl(g,0,-11.56,177.96,1.96)
    if i==23: # Scorchwing. Swept fire-feathered mask
        visor(g,170.32,-14.55,1.21,21)
        for s in (-1,1):
            for k in range(5):
                plume(p if k%2==0 else m,s,7+k*1.06,-7+2*k,174-k*2.51,3.42,23-k*2.06,9+k*2.8,3)
                pinion(m,(s*7,-12,169-k),(s*(9+2*k),-10+2*k,153-k*1.3),1.76)
            m.add(egg((s*6.4,-13,174),(7.4,2.56,2.45),(0,19*s,0)))
            g.add(path([(s*4,-14.1,174),(s*9,-13.7,177),(s*13,-7.4,185),(s*17,1,191)],[.81,1.16,.92,.26]))
        m.add(cone((0,-13.04,172),(0,-20.48,164),2.97,1.65))
        m.add(cone((0,-20.48,164),(0,-17.04,158),1.66,.22))
        p.add(path([(0,-11.4,178),(0,-7.41,190),(2,2,197),(-1,9,202)],[3.11,4.46,2.84,.23]))
        stone(g,0,-14.81,180,1.98,4.81)
    if i==24: # Gravetinker's bone wheels and articulated ivory jaw
        p.add(egg((0,-7,174),(11.66,10.07,11.69)))
        for s in (-1,1):
            p.cut(egg((s*5.72,-15.31,170.33),(4.96,4.76,4.2)))
            g.add(egg((s*5.72,-14.01,170.33),(2.94,2.44,2.6)))
            circle(m,s*13,3,181,11.84,1.27)
            for x,y,z in ring_points(s*13,3,181,11.15,7):
                p.add(cone((s*13,3,181),(x,y,z),1.21,.88))
                pearl(p,x,y,z,1.7)
            m.add(rod((s*13,3,181),3.84,2.4,(90,0,0)))
            pearl(g,s*13,0,181,2.17)
            m.add(path([(s*9,-10,166),(s*12,-8,160),(s*8,-11,155),(s*4,-13,156)],[1.54,2.11,1.64,1.46]))
        p.cut(egg((0,-15.36,165.68),(1.92,3.2,2.2)))
        for k in range(-3,4):
            p.add(block((k*2.09,-12.8,161.04),(1.02,2.19,3.63),None,.67))
        m.add(rod((0,1,184),8.88,2.1))
        m.add(rod((0,1,190),5.28,4.23))
        g.add(hoop((0,1,191),5.36,.95))
def pole(i,inner,hood,m,g,p):
    if i==25: # Aurorist. Curved silk veils over a polar circlet.
        hood.add(egg((0,4,181),(11.47,12.67,7.4)))
        for s in (-1,1):
            for k in range(3):
                x=s*(4+3.42*k)
                y=-5+4*k
                z=183-2.45*k
                points=[(x,y,z),(x+s*6,y+1,z+8),(x+s*6.6,y+4,z+15),(x+s*2,y+7,z+19),(x+s*2.1,y+11,z+23)]
                p.add(path(points,[2.2,3.11,2.74,1.92,.26]),.59)
                g.add(path([(u,v-2.08,w) for u,v,w in points],[.72,.95,.83,.72,.16]))
            m.add(path([(0,-9,174),(s*7,-8,178),(s*11,-5,181),(s*13,-2,188)],[.97,1.61,1.12,.25]))
            g.add(cone((s*12,-5,175),(s*11,-6,165),.8,.47))
            stone(g,s*11,-6,164.31,1.38,2.88)
        star(m,0,-10.61,178.03,6.11,6)
        star(g,0,-11.64,178.03,3.53,6)
    if i==26: # Goldhand. Minted fine gold scales and crowned helm
        m.add(hoop((0,1,178.22),13.81,2.91,None,1.1))
        for k in range(12):
            t=2*pi*k/12
            x,y=13.5*sin(t),1-14.81*cos(t)
            z=197 if k%2==0 else 190
            m.add(cone((x,y,178),(x*1.22,y*1.22,z),3.49,1.28))
            pearl(p,x*1.22,y*1.22,z,2.07)
            pearl(g,x*1.21,y*1.21,z+.85,1.34)
        p.add(egg((0,2,181),(11.09,13.84,10.45)))
        for s in (-1,1):
            m.add(egg((s*6,-12.16,173.81),(7.36,3.31,2.11),(0,s*12,0)))
            g.add(egg((s*4.33,-14.91,169.67),(3.17,1.31,1.36),(0,s*17,0)))
            for n in range(3):
                x,y,z=s*(7+n*2.4),-12+n*3.26,163-n*2.47
                m.add(rod((x,y,z),5.14,2.4,(90,0,0)))
                circle(p,x,y-2.13,z,4.03,.74)
                star(g,x,y-2.77,z,2.51,5)
        m.add(egg((0,-12.83,164.43),(4.81,3.69,7.43)))
        for k in range(-2,3): inner.add(rod((1.61*k,-16,163.12),.5,2.92))
        filigree(m,0,-15.51,181.53,5.81,10)
        pearl(g,0,-16.31,181.53,3.62)
    if i==27: # Nightjar. Large dark sockets ringed with silver quills
        for s in (-1,1):
            x=s*5.91
            p.add(egg((x,-11.71,169.61),(7.12,4.38,7.63)))
            circle(m,x,-15.42,169.61,5.98,1.17)
            inner.add(egg((x,-15.41,169.61),(5.01,2.35,5.01)))
            g.add(egg((x,-17.46,169.61),(2.92,1.37,3.51)))
            inner.add(egg((x,-18.5,169.61),(1.27,.84,2.72)))
            for k in range(5):
                layer=m if k%2==0 else p
                layer.add(egg((s*(9.52+k),-2+k*2.8,174.67-k*2.2),(2.61,3.31,13.84-k*.6),
                              (17,s*(36+k*17),0)))
                pinion(layer,(s*(4+k),-8,166),(s*(3.11+k*2.33),-10,155-k),1.89)
            m.add(path([(0,-15.2,174.18),(s*6,-15.1,177),(s*13,-12,179),(s*19,-7,186)],
                       [.97,1.69,1.3,.36]))
        m.add(cone((0,-14,169),(0,-21.12,166.36),2.49,1.87))
        m.add(cone((0,-21.12,166.36),(0,-19.1,161.11),1.87,.11))
        p.add(egg((0,-9.41,178.71),(3.61,5.13,8.91)))
        stone(g,0,-14.16,179.24,1.37,3.14)
    if i==28: # Stormscar. The scar crosses skin and continues across a broken steel diadem.
        for k in range(5):
            x=k*3.71-7.42
            p.add(path([(x,-4,178),(x-1.3,-2,184),(x+1.2,5,191),(x+3.1,12,197-1.61*k)],
                       [2.66,3.02,1.83,.21]),.64)
        for s in (-1,1):
            m.add(path([(s*2,-8.5,175.1),(s*7,-7.15,175.6),(s*10,-1,172.21),(s*13,3,166.42)],
                       [.77,1.48,2.46,1.8]))
            m.add(rod((s*10,.13,168),4.36,2.47,(0,90,0)))
            g.add(path([(s*7.5,-5,177),(s*14,-3,182),(s*11,0,183),(s*19,4,190)],
                       [.51,1.18,1.11,.23]))
        g.add(path([(-4.74,-8.77,177),(-2.12,-10.24,172),(-4.61,-9.56,171.46),
                    (-2.54,-9.36,168),(-5.24,-8.32,166.63),(-3.1,-9.2,162.34)],
                   [.71,.62,.57,.49,.58,.21]))
        m.add(hoop((0,2.33,154.7),12.63,1.51,(-6,12,0),1.17))
    if i==29: # Coralwright. Pink branching coral, tiny trapped bubbles and a sea star
        for s in (-1,1):
            m.add(rod((s*13.91,0,169),6.23,2.95,(0,90,0)))
            circle(m,s*5.81,-13.86,170.11,5.36,1.12)
            g.add(rod((s*5.81,-13.86,170.11),4.37,1.41,(90,0,0)))
            p.add(path([(s*7,0,176),(s*11,1,184),(s*14,4,190),(s*13,5,198),(s*16,5,203)],
                       [3.53,3.21,2.7,2.13,1.31]),1.53)
            for k in range(3):
                u=s*(9+k*1.83)
                v=2+k*1.23
                w=182+k*6
                p.add(path([(u,v,w),(u+s*6,v-1,w+1),(u+s*10,v-2,w+5),(u+s*10,v-2,w+9)],
                           [2.96,2.31,1.61,1.16]),1.61)
                pearl(g,u+s*10,v-2,w+9,1.36)
            m.add(cone((s*9,-10,165),(s*5,-13.5,158),1.71))
            for k in range(3): pearl(p,s*(3+k*3.34),-13,161.21-k*1.12,1.82)
        star(p,0,-11.42,182,9.37)
        star(m,0,-13.24,182,6.86)
        pearl(g,0,-14.11,182,2.86)

if __name__=="__main__":
    main()
