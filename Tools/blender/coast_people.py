"""Create the twenty coast heroes on the shared Gloamdelve skeleton.

python Tools/blender_gate.py -- --python-exit-code 7 -P Tools/blender/coast_people.py -- Sunweaver Anchorite
Add --skip to keep existing FBXs. Use --pictures after exporting held items.
Use --icons to regenerate only the transparent class icons.
"""
from pathlib import Path
from math import sin, cos, radians, pi
import argparse
import sys
import time

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy
import numpy as np
from mathutils import Vector
from vigil_bodies import K, P, P3, V, G, EXPORT
from kit_people import Clay, F, block, cone, dye, egg, hoop, path, patina, rigid, rod, step01

ROSTER = [tuple(line.split("|")) for line in Path(__file__).with_name("vigil_roster.txt").read_text(encoding="utf-8-sig").splitlines() if line]
IDS = [r[0] for r in ROSTER]
BASE = ("Wizard", "Bellwarden", "Harrier", "Wickblade", "Clockwright")
assert len(IDS) == len(set(IDS)) == 20
assert not set(IDS).intersection({"Cantor", "Diver", "Bailiff", "Chime", "Usher", "Lampwright", "Priest", "Choirmaster", "Runner"})
assert all(r[1] == BASE[i % 5] for i, r in enumerate(ROSTER))
SCULPT = (P.wizard, P.bellwarden, P.harrier, P3.wickblade, P3.clockwright)
HOLDS = (("Staff", "r", (0, 0, 8)), ("Maul", "r", (0, 0, 28)),
         ("Bow", "l", (-9, 0, 0)), ("Knife", "r", (0, 0, 20)), ("Key", "r", (0, 0, 14)))
# Diffuse, second woven colour, metal or keratin, emissive crystal. Linear RGB.
COLOURS = [
    ((.68,.61,.44), (.62,.16,.025), (.83,.49,.081), (1,.40,.03)),      # sun
    ((.031,.045,.049), (.025,.155,.119), (.25,.32,.27), (.022,.97,.48)),
    ((.228,.061,.022), (.70,.52,.281), (.73,.39,.07), (1,.69,.083)),
    ((.058,.244,.345), (.40,.65,.80), (.56,.78,.91), (.16,.91,1)),
    ((.56,.165,.204), (.12,.466,.458), (.79,.63,.53), (.052,.885,.98)),
    ((.044,.143,.132), (.229,.302,.15), (.48,.412,.22), (.24,1,.67)),
    ((.061,.111,.112), (.376,.108,.042), (.54,.234,.092), (.043,.81,.738)),
    ((.356,.158,.048), (.69,.463,.19), (.55,.32,.139), (.025,.87,.79)),
    ((.162,.029,.227), (.68,.55,.336), (.741,.592,.35), (.976,.415,.878)),
    ((.024,.065,.314), (.384,.157,.026), (.743,.29,.057), (.16,.557,1)),
    ((.018,.027,.082), (.121,.135,.312), (.482,.601,.731), (.486,.764,1)),
    ((.635,.565,.410), (.037,.073,.301), (.855,.509,.101), (.133,.592,1)),
    ((.071,.124,.027), (.527,.239,.018), (.315,.276,.091), (.859,.689,.04)),
    ((.486,.052,.018), (.020,.014,.015), (.721,.487,.235), (1,.278,.033)),
    ((.034,.207,.125), (.188,.031,.165), (.552,.387,.193), (.407,.954,.031)),
    ((.263,.021,.058), (.49,.139,.053), (.678,.405,.112), (1,.581,.023)),
    ((.029,.034,.044), (.153,.058,.016), (.23,.264,.302), (1,.208,.026)),
    ((.068,.044,.202), (.263,.334,.534), (.551,.628,.803), (.54,.777,1)),
    ((.025,.019,.028), (.089,.113,.062), (.439,.412,.295), (.285,1,.028)),
    ((.025,.065,.238), (.280,.117,.035), (.563,.296,.092), (.047,.711,1)),
]

def stone(c, x, y, z, r, length):
    c.add(cone((x,y,z-length), (x,y,z), .15, r))
    c.add(cone((x,y,z), (x,y,z+length), r, .1))

def circle(c,x,y,z,r,width):
    c.add(hoop((x,y,z),r,width,(90,0,0)))

def brow(c, coords, t=.82):
    for sign in (-1,1):
        c.add(path([(sign*x,y,z) for x,y,z in coords], [t]*len(coords)))

def visor(c, z=169.5, depth=-14, scale=1., angle=8.):
    for sign in (-1, 1):
        c.add(egg((sign*4.1,depth,z),(2.3*scale,.94,1.09*scale),(0,-sign*angle,0)))

def ring_points(x,y,z,r,count,offset=0):
    for j in range(count):
        a = j*2*pi/count+offset
        yield x+r*cos(a),y,z+r*sin(a)

def triangle(c,x,y,z,size,width,turn=0.):
    pts = list(ring_points(x,y,z,size,3,pi/2+turn))
    for a,b in zip(pts,pts[1:]+pts[:1]):
        c.add(cone(a,b,width,width),.4)

def pinion(c,root,tip,width):
    a = Vector(root)
    b = Vector(tip)
    split = a.lerp(b,.44)
    c.add(cone(a,split,1.17,width),.53)
    c.add(cone(split,b,width,.21),.49)

def tailor(i,fig,*,colours=COLOURS):
    j=i%5
    primary,secondary,trim,gem=colours[i]
    # Every family keeps the weighting and hem bones that fit its gait.
    remove={"face","beard","hood","helm","hair","braid","bell","ports","hoses","pin","hairpin","goggles","lenses"}
    if j == 4: remove.update(("strap","shoulder"))
    fig.pieces = [p for p in fig.pieces if p.name not in remove]
    def weave(c,x,y,z,n,b):
        w=0.88+0.12*np.cos((z+.36*x)*8.3)*np.sin((y+x*.6)*3.6)
        # A patterned selvedge with a fine second border.
        zed=z+1.19*np.sin(x*.51+y*.32+i)
        rows = 20+(i%4)*3.3
        d=np.abs(np.mod(zed-3,rows)-rows*.5)
        k = step01(1.1,.61,d) + step01(.58,.24,np.abs(d-2.43))*.86
        k *= step01(117,101,z)*(.78+.22*np.sin(.42*x+y*.43))
        return K.mix(c*w[:,None],np.array(trim,F)[None],k[:,None])
    for p in fig.pieces:
        if p.mat == "Cloth":
            alt = p.name in ("under","shirt","scarf","kilt","sash","mantle") or p.name.startswith(("end_","lame_"))
            tone=secondary if alt else primary
            if p.name in ("legs","trousers","under") and j != 0: tone=tuple(v*.48 for v in tone)
            p.paint=dye(tone,1.47,.59,.145,8,i+2,(30,(.023,.021,.018),.64),weave)
        elif p.mat == "Skin":
            p.mat="Leather"
            p.paint=dye((.061,.045,.032),1.55,.6,.225,4)
        elif p.mat in ("Teal","Amber"):
            p.paint=dye(gem,1.13,.8,.075,4)
        elif p.mat in ("Brass","Steel"):
            p.paint=patina(trim,tuple(v*.47 for v in secondary),amount=.41,seed=i+3)
        elif p.name in ("cuirass","apron","shroud"):
            p.paint=dye(tuple(v*.55 for v in secondary),1.43,.59,.19,5)

def first_five(i,mask,trim,jewel,cloth,wing):
    if i == 0:
        circle(trim,0,9,171,23.4,1.68)
        circle(jewel,0,8,171,21.12,.57)
        for k,(x,y,z) in enumerate(ring_points(0,9,171,23,16)):
            long=(1.49 if k%2==0 else 1.28) if z>152 else 1.04
            trim.add(cone((x,y,z),(x*long,8,171+(z-171)*long),2.59,.21))
            jewel.add(egg((x,7.2,z),(.99,1,1)))
        for s in (-1,1):
            trim.add(cone((s*6,-11,177),(s*12,-5,191),2.27,.27))
            trim.add(path([(s*13,-4,174),(s*10,-11,170),(s*9,-9,158),(s*4,-7,152)],[1.55,1.43,.86,.38]))
            wing.add(egg((s*8,-11,178),(2.8,1.95,7.65),(0,23*s,0)))
        brow(trim,[(0,-14.1,175),(7,-13,178),(12,-6.5,177)])
        stone(jewel,0,-14.56,178,2.6,5.21)
        visor(jewel)
    if i == 1:
        for z,w,x in ((161,11,0),(172,13.4,0),(181,11.7,-1.5),(188,9,1.25),(193.5,6,-.65)):
            h=6 if z<177 else 4.14 if z<188 else 3.18
            wing.add(block((x,0,z),(w,14.9 if z<182 else w+1,h),(0,2*x,3*x),1.81),.47)
        wing.cut(block((0,-14,170),(11,2.93,2.1),None,.82))
        jewel.add(block((0,-12.4,170),(9.42,1.24,.82),None,.47))
        for sign in [-1,1]:
            wing.add(block((sign*14.5,1,163),(3.21,9,5.19),(0,sign*8,sign*4),1.02))
            trim.add(path([(6*sign,-14.6,181),(10*sign,-14.5,178),(8*sign,-14.6,174)],[.82]*3))
            trim.add(block((sign*13,-10.2,163),(1,2,7),None,.72))
        trim.add(block((0,-15,161),(3.16,1.07,4.7),(0,45,0),.57))
        stone(jewel,0,-16.35,161,1.34,2.13)
        for z in (176,185.14): trim.add(hoop((0,0,z),13.14 if z<180 else 10.5,.83,None,1.19))
    if i == 2:
        visor(jewel,171,-14.8,1.04,19)
        for s in [-1,1]:
            wing.add(egg((7*s,-12.82,174.7),(8.1,2.1,2.5),(0,26*s,0)))
            for k in range(4):
                pinion(wing if k%2 == 0 else trim,(s*(8+k),-9,171-k*3),(s*(16+3*k),10+k,193-8*k),2.36)
            trim.add(path([(s*7.9,-13,171),(s*8.5,-12.8,167),(s*7,-12,161)],[1.18,1.26,.34]))
            cloth.add(egg((s*10,1,177),(5.2,9,10),(0,21*s,0)))
        trim.add(cone((0,-12,168),(0,-21,164),4.89,2.41),.9)
        trim.add(cone((0,-21,164),(0,-20,157),2.48,.11),.7)
        trim.add(cone((0,-11,174),(0,-11,192),3.62,.24),.34)
        stone(jewel,0,-14.76,177,1.91,3.42)
    if i == 3:
        visor(jewel,170,-14.15,1.22,-7)
        for s in [-1,1]:
            wing.add(cone((s*6,-13,165),(s*8,-15,151),2.74,.18))
            wing.add(cone((s*10,-7,169),(s*16,-5,156),2.57,.17))
            wing.add(cone((s*10,-2,176),(s*19,3,188),2.74,.21))
            trim.add(egg((s*7,-12,164),(7.0,2.7,2.54),(0,16*s,0)))
            trim.add(path([(s*3,-14,173),(s*11,-9,177),(s*14,7,179)],[1.3,1.3,1.54]))
            for k in range(3):
                wing.add(cone((s*9,6+k,173-k*3.4),(s*(12.2+4*k),19+k,191-5*k),3.1,.25))
        for k in range(4):
            wing.add(cone((0,-9+5*k,180),(0,-7+10*k,199-2*k),3.92,.13))
        stone(jewel,0,-13,178,2.7,5.6)
        cloth.add(hoop((0,0,157),10,3.94,None,1.1))
    if i == 4:
        for s in [-1,1]:
            trim.add(rod((s*11,0,171),5,4,(0,90,0)))
            trim.add(cone((s*14,0,171),(s*20.4,1,188),1.52,.72))
            stone(jewel,s*20.4,1,190,2,4.33)
            circle(trim,s*5.54,-13.7,169.1,5.22,.85)
            jewel.add(rod((s*5.54,-13.66,169.1),4.51,1.15,(90,0,0)))
            trim.add(path([(0,-15,174),(s*6,-14.5,175),(s*12,-6,173)],[.81,1.11,1.03]))
            wing.add(block((s*7,-11.44,162),(2.7,1.61,4.2),(0,22*s,-24*s),.85))
        triangle(trim,0,-12,182,8.4,1.11)
        triangle(trim,0,-12,182,5.76,.58)
        stone(jewel,0,-13.2,181,2.22,3.84)
        trim.add(block((0,-12.9,163),(2.82,1.66,2.82),(0,45,0),.58))
        for k in range(4):
            wing.add(cone((0,-7+5*k,179),(0,-6+7*k,194-k),3.51,.2))


def headdress(i, fig):
    a,b,c,d=COLOURS[i]
    head=rigid("head")
    mask=Clay((-15,-18,145),(15,15,186),.33)
    mask.add(egg((0,-2.4,169.5),(10.36,11.44,12.24)))
    mask.add(cone((0,-1,150),(0,-1,165),7.8,7.5),2.5)
    cloth=Clay((-27,-20,142),(27,26,200),.36)
    cloth.add(egg((0,2,171.5),(13,14.9,14.6)))
    cloth.add(egg((0,5,158.6),(14.5,12.8,12.6)),3)
    cloth.cut(egg((0,-12.5,168.3),(10,12.8,12.5)),.9)
    if i%5!=1:
        cloth.push(lambda x,y,z: .28*K.noise(x,y,z,6,3)+.2*np.sin(.86*x+.45*y+.51*z))
        for s in (-1,1):
            cloth.add(path([(0,-9,182),(s*8.5,-10,176),(s*11,-9,171),(s*11.5,-9,161),(s*14,-8,153)],
                           [1.88,2.35,2.45,3.22,4.21]),2.24)
    trim,wing,jewel=[Clay((-38,-29,139),(38,33,212),t) for t in (.37,.41,.34)]
    if i<5: first_five(i,mask,trim,jewel,cloth,wing)
    elif i<10: next_five(i,mask,trim,jewel,cloth,wing)
    elif i<15: third_five(i,mask,trim,jewel,cloth,wing)
    else: last_five(i,mask,trim,jewel,cloth,wing)
    # Keep the black inner mask on metal helms. The face is recessed behind a real opening.
    fig.piece("visor","Leather",mask,2000,dye((.009,.011,.016),1.3,.45,.15,3.1),head,small=1.6)
    fig.piece("head_cowl","Cloth" if i%5!=1 else "Steel",cloth,3900,dye(a,1.42,.55,.18,4),head)
    fig.piece("crown","Brass" if c[0]>=c[2] else "Steel",trim,4800,patina(c,tuple(t*.42 for t in a),amount=.43,seed=i+1),head,small=1.48)
    fig.piece("plume","Bone" if i%5!=1 else "Steel",wing,3400,dye(b if i%5!=1 else a,1.53,.51,.135,5.2),head,small=1.36)
    fig.piece("embers","Amber" if d[0]>=d[2] else "Teal",jewel,1600,dye(d,1.14,.75,.03,5.2),head,small=1.62)

def harness(i,fig):
    a,b,c,d=COLOURS[i]
    j=i%5
    depth=(-21.6,-22.2,-19.4,-20.3,-21.6)[j]
    boss=Clay((-22,-29,114),(22,0,156),.35)
    glow=Clay((-8,-29,124),(8,-10,150),.24)
    boss.add(rod((0,depth+2,137),5.28,3.12,(90,0,0)))
    if j==0: circle(boss,0,depth,137,6.6,.91)
    if j==1: boss.add(block((0,depth+2,137),(5.1,2.7,5.1),(0,45,0),.84))
    if j==2:
        for s in (-1,1):
            for k in range(3):
                pinion(boss,(s*3,depth,137-k*2.4),(s*(14-k),depth+3,137+5.6-k*4.3),1.32)
    if j==3: triangle(boss,0,depth,137,8.8,.86,pi)
    if j==4: triangle(boss,0,depth,137,8.8,.86)
    if i//5 in (0,2): stone(glow,0,depth-1.7,137,3.63,5.41)
    else: glow.add(egg((0,depth-1.68,137),(3.27,1.81,3.27)))
    for s in (-1,1):
        boss.add(path([(0,depth,137),(s*10,depth+2.4,141),(s*16,depth+6,146),(s*18,-9,150)],[.87,1.4,1.21,1.03]))
    fig.piece("seal_mount","Brass" if c[0]>c[2] else "Steel",boss,2230,patina(c,amount=.31),rigid("spine_05"))
    fig.piece("seal","Amber" if d[0]>=d[2] else "Teal",glow,400,dye(d),rigid("spine_05"))
    for s,side in [(-1,"r"),(1,"l")]:
        p=Clay((-47,-25,122),(47,23,174),.41)
        x=25 if j==1 else 23
        p.add(egg((s*x,-3.4,145),(10.6,12.7,8.1),(0,23*s,0)))
        p.both(lambda X,Y,Z:144-Z-.49*(s*X-x))
        p.add(hoop((s*x,-3.4,144.4),10.25,.78,(0,24*s,0),1.17))
        if j==0:
            if i==0:
                for a1 in (-35,0,35):
                    p.add(cone((s*24,-3,151),(s*30,-3+9*sin(radians(a1)),154+6*cos(radians(a1))),1.72,.29))
            elif i==5:
                p.add(path([(s*24,-4,148),(s*29,-2,155),(s*28,-4,162)],[2.54,1.8,.7]))
                p.add(cone((s*26,-3,150),(s*35,-4,155),1.82,.42))
            elif i==10:
                p.add(hoop((s*24,-3,148),10.3,1.14,(0,30*s,0)))
                p.add(egg((s*26,-4,153),(3,3,3)))
            else:
                for k in range(3):
                    p.add(rod((s*(24+k*3),-3,152-k),1.52,6-k*.66))
        elif j==1:
            if i in (1,16):
                for k in range(3):
                    p.add(block((s*(23+k*4),-2,150-2*k),(4,9,3.42),(0,18*s,0),1.02))
            elif i==6:
                for k in range(6):
                    p.add(egg((s*(17+k*2.86),-14.1+abs(k-2.5),148-k),(1.29,1.59,1.28)))
            elif i==11:
                for k in range(5):
                    p.add(egg((s*(25+2.08*k),-3+k,145.5-k*1.21),(2.65,7,8),(12,28*s,0)),.6)
        elif j==2:
            if i==2:
                for k in range(4):
                    pinion(p,(s*(22+k*2.1),-2,149-k*1.9),(s*(30+k*4),14,163-k*5.4),2.91)
            elif i==7:
                p.add(path([(s*25,-1,149),(s*32,-1,153),(s*34,-8,156),(s*32,-14,153)],[3.2,2.58,1.62,.16]))
            elif i==12:
                for k in range(5):
                    p.add(egg((s*(21+k*1.5),-7+2.4*k,151),(2,1.9,2.4)),.3)
            else:
                circle(p,s*26,-3,150,7.72,1.26)
        elif j==3:
            for k in range(4):
                pinion(p,(s*(21+k*2.3),-3,147-k*2.1),(s*(28+k*4),5+3.5*k,160-(2+i//5)*k),2.83)
        elif i==14:
            for k in range(2):
                p.add(egg((s*(24+k*5),-3,150),(3.9,4.2,4.4)))
                p.add(rod((s*(24+k*5),-3,154),1.68,2.05))
        else:
            for k in range(3):
                p.add(block((s*(23+k*2.5),-4,150-1.6*k),(3.2,6.5,2.75),(0,34*s,0),.55))
        fig.piece("pauldron_"+side,"Steel" if j in (1,4) else "Bone",p,2100,
                  patina(c,tuple(v*.53 for v in a),amount=.38),
                  lambda v,r,side=side:{"clavicle_"+side:np.full(len(v),.75,F),"upperarm_"+side:np.full(len(v),.25,F)})

def build(i,size=2048):
    hero=IDS[i]
    t=time.time()
    K.say("Sculpt "+hero)
    fig=SCULPT[i%5]()
    fig.name="SK_"+hero
    tailor(i,fig)
    headdress(i,fig)
    harness(i,fig)
    fig.build(64000)
    fig.bake(size,K.ART)
    fig.export(K.ART)
    K.say(f"{hero} ready in {time.time()-t:.1f}s")


def fitted_collar(hero,tone,full):
    """Finish the cropped bust with a closed, fabric-lined gorget."""
    # The later expedition's hoods already include outer collars. Only a
    # recessed lining is needed behind them. The original armour is cut lower.
    lined=full or hero=="Bellwarden"
    profiles=[
        (0.2,158.1),(6.1,159.5),(7.8,158.2),(8.2,156.4),
        (9.2,154.9),(10.1,154.4),(10.5,153.9),(10.6,153.5),
        (10.3,153.2),(10.1,152.0),(10.4,151.7),(10.2,151.4),
        (10.,150.8),(9.6,150.2),(8.3,149.8),(5.7,149.5),(.15,149.4)]
    if lined:
        profiles=[(.2,158.6),(6.,159.2),(7.,157.8),(7.6,155.1),(7.5,152.5),(6.7,151.7),(.2,151.6)]
    n=80
    vertices=[]
    faces=[]
    bands=[]
    for i,(radius,z) in enumerate(profiles):
        for j in range(n):
            u=2*pi*j/n
            fold=.115*cos(7*u+.23*z) if not lined else .06*cos(9*u)
            front=max(cos(u),0.)
            drop=front**8*(1.75 if not lined else .24)
            # The sides rise to meet the temples, leaving the chin and
            # original beard free. Narrow double brass seams follow the fold.
            h=z-drop+.85*sin(u)**2+.07*cos(6*u)
            vertices.append(((radius+fold)*sin(u),.5-(radius+fold)*1.08*cos(u),h))
            if i:
                a=(i-1)*n+j
                b=(i-1)*n+(j+1)%n
                faces.append((a,a+n,b+n,b))
                bands.append(0 if lined else 2 if i in (7,11) else 1 if i in (5,6,8,9,10,12,13) else 0)
    faces.extend([tuple(range(n)),tuple(reversed(range((len(profiles)-1)*n,len(profiles)*n)))])
    bands.extend((0,0))
    data=bpy.data.meshes.new("Gorget")
    data.from_pydata(vertices,[],faces)
    data.update()
    lower=bpy.data.objects.new("Gorget",data)
    bpy.context.scene.collection.objects.link(lower)
    tints={"Wizard":(.18,.029,.02),"Bellwarden":(.085,.05,.035),
           "Harrier":(.036,.084,.043),"Wickblade":(.095,.024,.033),"Clockwright":(.02,.06,.08)}
    sleeve=tints.get(hero,tuple(.018+.075*c for c in tone))
    for name,tint,rough,metal in [("Lining",(.008,.011,.017),.96,0.),("Collar",sleeve,.57,0.),
                                   ("Piping",(.55,.32,.115),.28,.71)]:
        item=bpy.data.materials.new(name)
        item.use_nodes=True
        surf=next(q for q in item.node_tree.nodes if q.type=="BSDF_PRINCIPLED")
        surf.inputs["Base Color"].default_value=(*tint,1.)
        surf.inputs["Roughness"].default_value=rough
        surf.inputs["Metallic"].default_value=metal
        data.materials.append(item)
    for polygon,mat in zip(data.polygons,bands):
        polygon.material_index=mat
        polygon.use_smooth=True
    return lower

def render(i,samples=32,icons=False,*,roster=ROSTER,colours=COLOURS,
           manifest_name="vigil_coast_figures.txt",large=False,human=False,pose=None,
           output=EXPORT,override=None,optix=False,full_collar=False,equipment_only=False):
    from people3_moves import KEY,KNIFE
    from vigil_figures import dressed,light,framing
    import bmesh
    hero,_,weapon,*_=roster[i]
    family=i%5 if override is None else override
    from aurora_render import configure,shoot
    grip=[
        dict(P.STAFF,grip=(42,24,104),axis=(.06,-.04,1),look=(3,1)),
        dict(P.MAUL,grip=(13,39,118),axis=(.71,.12,.81),haft=(-36,),look=(-3,0)),
        dict(P.BOW,left=(-34,29,109),laxis=(.04,.2,1),look=(1,0)),
        dict(KNIFE,grip=(32,20,110),axis=(.21,.49,.9),left=(-31,29,108),laxis=(-.24,.7,.69),look=(4,0)),
        dict(KEY,grip=(36,27,111),axis=(.15,.32,.94),left=(-24,18,103),look=(-3,2))
    ][family]
    pose=pose or K.Move("Show",3.,grip,[(0,{})],loop=True)
    mesh,changes=dressed(family,pose,outfit=(hero,weapon,HOLDS[family]))
    light(family,samples,rim=colours[i][3])
    yaw,pitch=[(-15,6),(-9,7),(11,5),(-14,7),(26,7)][family]
    scene=bpy.context.scene
    if large: configure(optix)
    if not icons:
        if large:
            scene.render.resolution_x=1080
            scene.render.resolution_y=1692
        target,height=framing(yaw,pitch)
        shoot(K,output/f"T_Figure_{hero}.png",target,yaw,pitch,1600,ortho=height)
        scene.render.resolution_x=scene.render.resolution_y=1152 if large else 768
        target=changes["head"]@Vector((-3 if family in (0,1,4) else 2,0,150))
        shoot(K,output/f"T_Portrait_{hero}.png",target,yaw-4,pitch,1600,ortho=121)
        if equipment_only: return

    # Isolate the weighted helmet to make a legible transparent class icon.
    # Keep it in the bind pose so that all roster icons have the same eye line.
    for o in scene.objects:
        if o.type=="MESH" and o is not mesh: o.hide_render=True
    for modifier in list(mesh.modifiers):
        if modifier.type=="ARMATURE": mesh.modifiers.remove(modifier)
    bones=mesh.vertex_groups["head"].index
    marked={v.index for v in mesh.data.vertices if any(g.group==bones and g.weight>.96 for g in v.groups)}
    bm=bmesh.new()
    bm.from_mesh(mesh.data)
    # Keep entire hair, beard and hood islands. Their tips often share
    # weights with the neck and otherwise get clipped by a weight threshold.
    if hero in BASE:
        marked=set()
        seen=set()
        for v in bm.verts:
            if v.co.z<161 or v in seen: continue
            group={v}
            work=[v]
            while work:
                at=work.pop()
                for edge in at.link_edges:
                    u=edge.other_vert(at)
                    if u not in group:
                        group.add(u)
                        work.append(u)
            seen.update(group)
            if min(x.co.z for x in group)>145 and max(abs(x.co.x) for x in group)<26:
                marked.update(x.index for x in group)
    elif not human:
        # The masked figures have a black backing that reaches under the
        # torso. Hide only the low central backing, retaining the complete
        # outer cowl and every decorative tassel.
        seen=set()
        for v in bm.verts:
            if v not in seen and v.index in marked and v.co.z<151.5:
                group={v}
                work=[v]
                while work:
                    at=work.pop()
                    for edge in at.link_edges:
                        u=edge.other_vert(at)
                        if u not in group and u.index in marked:
                            group.add(u)
                            work.append(u)
                seen.update(group)
                if max(abs(x.co.x) for x in group)<10.8:
                    marked.difference_update(x.index for x in group if x.co.z<152.7)
    def keep(v):
        return v.index in marked and v.co.z>141.
    bmesh.ops.delete(bm,geom=[v for v in bm.verts if not keep(v)],context="VERTS")
    bm.to_mesh(mesh.data)
    bm.free()
    lower=fitted_collar(hero,colours[i][3],full_collar and human)
    bpy.context.view_layer.update()
    scene.render.resolution_x=scene.render.resolution_y=1152 if large else 256
    scene.cycles.samples=48 if large else 40
    y,p=-8.,4.
    yy,pp=radians(y),radians(p)
    d=Vector((sin(yy)*cos(pp),-cos(yy)*cos(pp),sin(pp)))
    q=(-d).to_track_quat("-Z","Y")
    right,up=q@Vector((1,0,0)),q@Vector((0,1,0))
    verts=K.verts_of(mesh.data)
    coif=K.verts_of(lower.data)@np.array(lower.matrix_world.to_3x3()).T+np.array(lower.location)
    proj=np.concatenate((verts,coif))@np.array([right,up]).T
    low,high=np.min(proj,axis=0),np.max(proj,axis=0)
    center=(low+high)*.5
    target=right*float(center[0])+up*float(center[1])
    span=max(high-low)
    assert 26<span<80,(hero,low,high)
    shoot(K,output/f"T_Class_{hero}.png",target,y,p,1600,ortho=float(span*1.07))
    if icons:
        K.say(f"Class icon complete for {hero}")
        return
    if not manifest_name: return
    manifest=Path(K.ROOT)/"Saved"/manifest_name
    manifest.write_text("".join(f"T_{k}_{h}\n" for h,*_ in roster for k in ("Class","Portrait","Figure")
                               if (output/f"T_{k}_{h}.png").exists()),encoding="utf-8")
    K.say(f"Figure, portrait and class icon complete for {hero}")



def next_five(i,mask,trim,jewel,cloth,wing):
    if i==5:
        # The reef veil covers both eyes. A stone leviathan eye looks over it.
        cloth.add(egg((0,-11,169),(12.2,4.7,6.5)))
        for s in (-1,1):
            trim.add(path([(s*6,7,171),(s*15,6,181),(s*20,5,192),(s*20,-1,198)],[3.5,2.83,1.9,.5]))
            for x,y,z,dx,dz in [(14,6,180,10,3),(17,5,185,-3,12),(20,5,192,6,5),(21,6,182,6,7)]:
                trim.add(path([(s*x,y,z),(s*(x+dx*.6),y+1,z+dz*.43),(s*(x+dx),y,z+dz)],[1.94,1.22,.43]))
                jewel.add(egg((s*(x+dx),y,z+dz),(1.17,1.12,1.33)))
            for k in range(5):
                x=1.25+2.2*k
                z=163+1.18*k
                wing.add(path([(s*x,-14+.21*k,z),(s*(x+.75),-14+.31*k,z-5),(s*(x+.4),-11+.4*k,z-11-.58*k)],[1.26,1.17,.23]))
            trim.add(path([(s*4,-16,170),(s*8,-13,173),(s*12,-8,177),(s*13,2,179)],[.8,1.25,1.79,2.2]))
            wing.add(egg((s*9,-7,181),(3,3.7,10),(0,27*s,0)))
        circle(trim,0,-16.1,170,5.1,1.02)
        jewel.add(egg((0,-16,170),(4.31,1.62,4.31)))
        trim.add(egg((0,-17.5,170),(1.11,.91,3.83)))
        stone(jewel,0,-13,180,1.8,3.8)
    if i==6:
        # Pressurised copper shell with gridded windows, side valves and a pressure tube.
        wing.add(egg((0,1,170),(16.1,18.4,16.6)))
        wing.add(rod((0,1,157),17.25,3.1))
        wing.add(rod((0,1,184),10.47,3.35))
        wing.cut(rod((0,-16,170),9.41,6.3,(90,0,0)))
        circle(trim,0,-15.7,170,10.41,2.35)
        circle(trim,0,-17.3,170,8.82,.88)
        jewel.add(rod((0,-15.66,170),8.98,1.73,(90,0,0)))
        trim.add(hoop((0,1,158),17.29,1.24))
        trim.add(hoop((0,1,186),10.43,1.12))
        for x in [-5.4,-1.8,1.8,5.4]:
            trim.add(block((x,-17.52,170),(.82,1.2,9),None,.77))
        for z in (166.7,173.3):
            trim.add(block((0,-17.67,z),(9,1.12,.74),None,.72))
        for x,y,z in ring_points(0,-18,170,10.95,10): wing.add(egg((x,y,z),(.96,.96,.96)))
        for s in (-1,1):
            trim.add(rod((s*16,1,171),6.81,3,(0,90,0)))
            jewel.add(rod((s*19,1,171),4.3,.85,(0,90,0)))
            trim.add(path([(s*14,-8,165),(s*20,-11,161),(s*21,-11,154),(s*17,-8,149)],[2.3,2.42,2.81,2.32]))
            trim.add(rod((s*9,2,188),2.4,3.1))
    if i==7:
        # A fully articulated scorpion tail curls from the back over the hero's turban.
        for k in range(5):
            cloth.add(hoop((0,1,177+k*1.82),12.97-k*.93,2.16,(k*2,(k%2-.5)*17,0),1.12))
        tail=[(-9,9,168),(-13,14,180),(-9,14,190),(-4,11,197),(2,5,200),(5,-3,199),(6,-9,195)]
        trim.add(path(tail,[3.6,3.6,3.28,3,2.61,2.64,2.45]))
        for k,(x,y,z) in enumerate(tail[1:]):
            r=5.1-.29*k
            wing.add(egg((x,y,z),(r,r,r)))
        jewel.add(cone(tail[-1],(4,-17,190),2.43,.9))
        jewel.add(cone((4,-17,190),(1,-17,184),1.02,.12))
        visor(jewel,170,-14.11,1.12,10)
        brow(trim,[(0,-15,174),(8,-13.4,175),(14,-6,176)])
        for s in (-1,1):
            cloth.add(egg((s*4,-11.2,161),(8.68,4.42,6.53),(0,24*s,0)))
            trim.add(path([(s*1,-15.1,162),(s*9,-14.2,164),(s*14,-12.6,161),(s*14,-14.4,156),(s*11,-16,153)],[1.01,2.03,2.48,1.98,.23]))
            trim.add(cone((s*12,-14,162),(s*9,-17,157),1.5,.27))
        stone(jewel,0,-15,176,2.32,4.06)
    if i==8:
        # Ivory moth wings, jewel eyes and feathery antennae.
        for s in (-1,1):
            wing.add(egg((s*18,-3,182),(7.5,2.54,17.2),(12,42*s,0)))
            wing.add(egg((s*16,-2,164),(6.91,2.44,11.6),(-14,-36*s,0)))
            for k in range(3):
                trim.add(path([(s*8,-12,171),(s*18,-5.1,177+k*3),(s*(29-k*3),-2,188+k*3)],[1.1,.8,.38]))
                trim.add(cone((s*10,-8,170),(s*(15+k*4),-3,154+k*3),1.13,.38))
            circle(trim,s*21,-5.15,184,4.2,.84)
            jewel.add(egg((s*21,-5.24,184),(2.57,1.14,2.65)))
            jewel.add(egg((s*5.4,-13.2,170),(2.74,1.66,5.29),(0,s*31,0)))
            wing.add(egg((s*4,-10.3,170),(7.2,2.6,9.1),(0,17*s,0)))
            trim.add(path([(s*2,-10,179),(s*3,-10,188),(s*6,-10,195),(s*14,-7,199)],[1.23,1.18,.87,.51]))
            for j in range(5):
                trim.add(cone((s*(3.5+j*1.3),-10,190+1.6*j),(s*(7+j*2),-10,190+1.2*j),.8,.25))
            trim.add(cone((s*3,-13,164),(s*6,-12,152),1.59,.22))
        stone(jewel,0,-13.36,180,1.78,4)
    if i==9:
        # Two induction stacks suspended from the side brackets.
        for s in (-1,1):
            wing.add(rod((s*16,2,172),5.97,4,(0,90,0)))
            wing.add(rod((s*20,2,184),2.38,12.3))
            trim.add(rod((s*20,2,176),5.06,1.4))
            trim.add(rod((s*20,2,193),4.85,1.38))
            for j in range(5):
                trim.add(hoop((s*20,2,179+j*2.86),3.84,.96,(0,s*9,0)))
            jewel.add(rod((s*20,2,185),2.98,8))
            jewel.add(egg((s*20,2,197),(3.5,3.5,3.6)))
            trim.add(egg((s*6,-12,162),(4.1,3.44,5.91),(0,23*s,0)))
            trim.add(path([(s*2,-13,174),(s*6,-14,174),(s*13,-7,175),(s*16,2,175)],[1.34,1.26,1.81,2.03]))
        wing.add(block((0,-12,170),(11.86,3.13,3.2),None,2.28))
        jewel.add(block((0,-15.13,170),(9,1.06,1.15),None,.67))
        trim.add(path([(3,-12,186),(-3,-13.6,180),(2,-14.21,180),(-3,-14.62,173)],[.57,1.6,1.42,.5]))
        for j in range(-2,3):
            wing.add(block((1.88*j,-14,162),(.63,1.5,3.7),None,.54))



def third_five(i,mask,trim,jewel,cloth,wing):
    if i==10:
        # A pair of oblique orbital rings with a small comet and a line of star pins.
        trim.add(hoop((0,6,174),22.6,1.22,(64,38,6),1.17))
        trim.add(hoop((0,6,174),22.3,1.13,(112,-39,4),1.13))
        for s in (-1,1):
            wing.add(egg((s*9,2,178),(5.9,8,12),(0,34*s,0)))
            trim.add(path([(0,-13,173),(s*7,-12.4,177),(s*14,-6,181)],[1.03,1.35,1.81]))
            trim.add(cone((s*10,-10,168),(s*12,-11,153),1.31,.18))
        visor(jewel,169.34,-13.8,.93,5)
        stone(jewel,0,-13.9,178,2.11,6.64)
        jewel.add(cone((-4.64,-14.03,178),(0,-14.1,178),.08,1.32))
        jewel.add(cone((4.64,-14.03,178),(0,-14.1,178),.08,1.32))
        wing.add(egg((14,-2,191),(5,5,5)))
        jewel.add(egg((14,-4.1,191),(4.7,4.7,4.7)))
        for j in range(3):
            trim.add(path([(13,-2,191),(-1,2+j,198-j),(-17-j*3,9,198-j*4)],[2.21-j*.41,1.5-j*.19,.21]))
        for x,y,z in [(-17,-1,185),(20,3,177),(-10,0,192),(-6,0,189)]:
            jewel.add(egg((x,y,z),(1.33,1.33,1.33)))
    if i==11:
        # A scalloped shell cap and scale-mail cheek guards.
        for k in range(-5,6):
            a=k*.207
            x,z=26*sin(a),168+27*cos(a)
            wing.add(egg((x*.72,3,168+(z-168)*.72),(4.11,3.9,11.82),(0,57.296*a,0)),.49)
            trim.add(cone((0,-7,171),(x*1.05,-1,z+1),1.21,.46))
            jewel.add(egg((x*.93,-1,z-1),(1.06,.95,1.03)))
        for s in (-1,1):
            wing.add(block((s*7,-11,162),(4.83,4.2,5.92),(0,19*s,-13*s),2.67))
            trim.add(block((s*8.93,-13,163),(1.31,2,6.22),(0,23*s,-13*s),1.1))
            trim.add(path([(0,-15.8,172),(s*7,-14.8,175),(s*13,-10,174),(s*16,-3,173)],[1.11,1.56,2.24,1.63]))
            for j in range(3):
                trim.add(cone((s*2,-15,161+j*2.34),(s*9,-14,159+j*2.34),.68,.72))
        visor(jewel,169.77,-14.1,.93,17)
        trim.add(block((0,-15,167),(1.32,1.53,6.78),None,.86))
        circle(trim,0,-14.7,179,3.8,.94)
        jewel.add(egg((0,-14.99,179),(3.3,2.74,3.31)))
    if i==12:
        # The round amphibian eyes sit over a wide, curved mouth.
        wing.add(egg((0,-11,169.2),(15.1,6.89,5.4)))
        cloth.add(egg((0,-11,162.1),(13.54,6.51,4.39)))
        for s in (-1,1):
            cloth.add(egg((s*8.55,-6,179),(8.06,8.93,8.22)),1.6)
            circle(trim,s*8.55,-13,179,5.71,1.53)
            jewel.add(egg((s*8.55,-13.9,179),(4.7,2.71,4.68)))
            trim.add(egg((s*8.55,-16.1,179),(3.83,1.14,1.22),(0,-8*s,0)))
            trim.add(path([(0,-17.3,165),(s*6,-16.6,165.2),(s*12,-14,166),(s*14,-10,169)],[.92,.95,1.38,1.45]))
            trim.add(egg((s*3.7,-17.64,171),(1.1,.8,.72)))
            for j in range(3):
                wing.add(egg((s*(11+1.7*j),-4+j*3,164),(1.62,4.8,10),(8,-18*s,0)))
                jewel.add(egg((s*(11+1.7*j),-8+j*3,164),(1,.98,1)))
        for j in range(5):
            cloth.add(egg((0,j*3.6,185-j*.97),(2,2,1.46)),.36)
    if i==13:
        # A low fox muzzle under the flared ears. Tufts of fur sweep behind the jaw.
        for s in (-1,1):
            wing.add(cone((s*8,-2,180),(s*18,-4,199),6.9,.44))
            trim.add(cone((s*8,-6,180),(s*17,-6,197),4.03,.34))
            for j in range(3):
                wing.add(cone((s*9,-8,167+j*2.3),(s*(18+j*2),1,157+7*j),4,.11))
            trim.add(egg((s*5.6,-12.41,165),(5.24,3.67,4.65),(0,25*s,0)))
            wing.add(egg((s*5.93,-11.84,171),(6.6,3.77,2.86),(0,-s*25,0)))
            jewel.add(egg((s*5.93,-15.35,171),(3,1.01,1.15),(0,-s*25,0)))
            trim.add(path([(0,-13.1,175),(s*6,-12.71,178),(s*11,-9,179)],[.81,.97,.71]))
            jewel.add(cone((s*3,-15.16,164),(s*6,-15.89,161),.73,.14))
        trim.add(cone((0,-12,167),(0,-20,163.3),4.78,2.86))
        wing.add(egg((0,-20,163.91),(2.87,2.1,1.52)))
        stone(jewel,0,-14.21,178.1,1.72,3.88)
    if i==14:
        # The filter beak has a side valve and two stoppered glass flasks.
        for s in (-1,1):
            circle(trim,s*5.61,-13,171,5.1,1.14)
            jewel.add(egg((s*5.61,-13.1,171),(4.44,2.39,4.4)))
            trim.add(path([(0,-14,176),(s*8,-13,176),(s*14,-4,175),(s*14,3,172)],[1.04,1.3,1.67,1.21]))
            wing.add(rod((s*15,0,171),4.6,3.19,(0,90,0)))
            trim.add(path([(s*15,0,169),(s*17,-5,166),(s*19,-13,165)],[1.5,1.29,1.34]))
            wing.add(egg((s*16,-9,157),(4.4,4.4,5.11)))
            jewel.add(egg((s*16,-9,155.4),(4.1,4.6,3.8)))
            trim.add(rod((s*16,-9,162),2.08,2.79))
            trim.add(hoop((s*16,-9,163),2.36,.88))
        wing.add(cone((0,-11,166),(0,-22,161),5.76,3.23),.76)
        wing.add(cone((0,-22,161),(0,-24,153),3.23,.18),.61)
        trim.add(hoop((0,-17.5,163),4.41,.68,(115,0,0)))
        trim.add(rod((0,1,183),17.7,1.34))
        trim.add(rod((0,1,186),10.36,2.63))
        wing.add(egg((0,2,187),(10.67,10.83,7.34)))
        jewel.add(egg((0,-10,187),(2.6,2,2.69)))



def last_five(i,mask,trim,jewel,cloth,wing):
    if i==15:
        # A tuning fork catches the sound of graduated organ pipes.
        for s in (-1,1):
            wing.add(egg((s*8,-3,174),(6.54,11,14.75),(0,-21*s,0)))
            trim.add(path([(0,-14,175),(s*6,-12,181),(s*7,-8,190),(s*7,-6,201)],[2.1,1.7,1.6,1.57]))
            trim.add(rod((s*7,-6,201),2.3,1.72))
            jewel.add(rod((s*7,-6,203),1.95,1.21))
            for k in range(3):
                x=s*(12.8+k*3.33)
                z=187-k*4.2
                wing.add(rod((x,1,z-9),1.63,10.6))
                trim.add(rod((x,1,z),2.04,1.37))
                trim.add(rod((x,1,z-9),2,.58))
                jewel.add(block((x,-.82,z-4.6),(.88,.78,2.6),None,.33))
            trim.add(path([(0,-14.22,174),(s*8,-12.65,174),(s*13,-9,175),(s*18,-2,173)],[.82,1.21,1.79,1.67]))
            cloth.add(egg((s*5,-11.1,161),(8,4.2,5.71),(0,23*s,0)))
            for k in range(3):
                trim.add(cone((s*(1.16+k*3.08),-15,165),(s*(1.16+k*3.08),-13.6,153+k*2.2),.96,.29))
        visor(jewel,170,-13.95,1.15,-12)
        stone(jewel,0,-12,184,2.73,5.39)
    if i==16:
        # Black iron battlements with a slotted grille and rows of glowing rivets.
        wing.add(block((0,0,169),(14,15,14),None,5.6))
        wing.add(block((0,1,182),(15,14.7,3.63),None,2.23))
        wing.cut(block((0,-14.8,170),(10.73,2.91,2.34),None,.38))
        jewel.add(block((0,-14.25,170),(10.24,1.04,1.62),None,.69))
        for x in (-11,-4,4,11):
            wing.add(block((x,0,187),(2.52,12,2.82),None,1.02))
            trim.add(block((x,-12,187),(2.45,1.96,2.59),None,.82))
        for x in (-9,-5,-1,3,7):
            trim.add(block((x+1,-14.9,162),(1.03,2,5.21),None,.71))
            jewel.add(egg((x+1,-16,178),(1.29,1.22,1.29)))
            jewel.add(block((x+1,-16.62,162),(.55,.68,3.64),None,.36))
        for s in (-1,1):
            trim.add(rod((s*14,0,171),6.91,3.78,(0,90,0)))
            trim.add(rod((s*18,0,171),3.53,1.72,(0,90,0)))
            for z in (158,165,174,181):
                trim.add(egg((s*12.47,-13.76,z),(1.62,1.58,1.57)))
        trim.add(block((0,-15.68,171),(1.35,1.72,5),None,.69))
    if i==17:
        # A cut-away crescent with a single floating pearl in the inner arc.
        wing.add(rod((0,5,176),23.92,2.3,(90,0,0)))
        wing.cut(rod((5.6,5,186),21.7,5.43,(90,0,0)))
        for k in range(11):
            a=radians(126+k*20.7)
            trim.add(egg((20*cos(a),2.25,176+20*sin(a)),(1.11,1.03,1.12)))
        trim.add(path([(-12,2,183),(-16,2,187),(-10,2,193),(1,2,191)],[1.5,1.24,1.07,1.0]))
        jewel.add(egg((2,2,192),(4.04,4.04,4.04)))
        for s in (-1,1):
            trim.add(path([(0,-13.42,174),(s*7,-13,176),(s*12,-8,179),(s*14,1,181)],[1.2,1.21,1.52,1.93]))
            trim.add(path([(s*8,-11,166),(s*11,-13,162),(s*10,-14,156)],[1.52,1.11,.63]))
            jewel.add(egg((s*10,-14,156),(1.66,1.64,1.76)))
            cloth.add(egg((s*3,-10,161),(8.86,5.12,6.4),(0,24*s,0)))
        visor(jewel,169.84,-14.1,1.07,9)
        stone(jewel,0,-14.21,178.21,2.43,4.11)
    if i==18:
        # A fractured half skull with bone teeth and a ragged, asymmetric spirit flame.
        trim.add(egg((1.2,-9.51,172),(12.67,6.61,12.86)))
        trim.cut(block((-6,-11,172),(7.2,10,15),(0,-14,0),.14))
        trim.cut(egg((5.62,-14,171),(4.68,4.4,4.57)))
        trim.cut(egg((.8,-15.3,166),(2.32,2.92,2.68)))
        for k in range(4):
            trim.add(cone((2.05+k*2.27,-13.26,165),(2.05+k*2.32,-14.21,157+k*1.66),1.54,.39))
        wing.add(path([(8,5,176),(12,5,189),(9,4,195),(13,4,202)],[5.2,3,1.95,.25]))
        wing.add(path([(-10,1,171),(-16,4,183),(-14,6,190),(-18,6,193)],[4.9,3.8,2.5,.38]))
        jewel.add(path([(-8,-8,175),(-13,-7,182),(-11,-9,189),(-14,-9,197)],[2.72,1.97,1.51,.29]))
        jewel.add(path([(6,0,183),(9,0,191),(6,0,196)],[2.71,1.93,.36]))
        jewel.add(egg((5.61,-13.45,171),(1.99,1.61,2.09)))
        jewel.add(egg((-5.5,-13.76,170),(3.36,1.23,1.42),(0,25,0)))
        for k in range(4):
            wing.add(cone((-8-k,-5,169-k*3.54),(-17-k*2,-6,157-k*3.15),3.58,.22))
    if i==19:
        # The lapis tablet bears a luminous, angular glyph. Bronze keys turn behind it.
        wing.add(block((0,-12.7,170),(11.47,3.59,12.1),None,2.22))
        for x in (-10.84,10.84): trim.add(block((x,-16,170),(1.21,1.37,12.56),None,.59))
        for z in (158,182): trim.add(block((0,-16,z),(12.06,1.36,1.21),None,.54))
        jewel.add(path([(0,-16.41,160),(0,-16.41,178),(6,-16.41,173),(0,-16.41,169),(-6,-16.41,173),(0,-16.41,178)],[.81,1.1,.95,1.04,.95,1.1]))
        for s in (-1,1):
            jewel.add(cone((0,-16.47,169),(s*6,-16.47,164),1.1,.83))
            trim.add(rod((s*14,2,170),7.02,4.1,(0,90,0)))
            trim.add(cone((s*11,3,172),(s*17,0,192),2.43,2.12))
            for z in (182,187): trim.add(block((s*(10+(z-180)*.3),0,z),(4.6,1.98,1.41),None,.42))
            circle(trim,s*18,0,195,4.46,1.36)
            jewel.add(egg((s*18,0,195),(3,2.6,3)))
        wing.add(block((0,0,186),(7,9.1,4.9),None,2.13))
        stone(jewel,0,-10.1,186,2.08,3.56)


def main():
    import gc
    words=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    ap=argparse.ArgumentParser()
    ap.add_argument("heroes",nargs="*")
    ap.add_argument("--skip",action="store_true")
    ap.add_argument("--size",type=int,default=2048)
    ap.add_argument("--pictures",action="store_true")
    ap.add_argument("--icons",action="store_true")
    args=ap.parse_args(words)
    for name in args.heroes or IDS:
        i=IDS.index(name)
        if args.pictures or args.icons:
            render(i,icons=args.icons)
        elif not args.skip or not Path(K.ART,f"SK_{name}.fbx").exists():
            build(i,args.size)
        gc.collect()

if __name__=="__main__":
    main()
