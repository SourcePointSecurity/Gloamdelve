"""Blender source for the five new crews. Coordinates in cm, grip at origin.
python Tools/blender_gate.py -- --python Tools/blender/vigil_gear.py
"""
import os, sys, math
from functools import partial
from pathlib import Path
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import kit_common as kc
from kit_common import RX,RY,RZ,T,SC,curve
kc.MATS["PicNight"]=((.012,.015,.02),.9,0,0)
import kit_icons as ki

ROOT=Path(kc.ROOT)
OUT=ROOT/'Art'/'Export'
SHEETS=ROOT/'Docs'/'ArtSheets'
HEROES=['Tidecaller','Ashsmith','Thornkeeper','Stormrunner','Gravebinder']
PIECES=[
 'SaltCrook BreakwaterRod UndertideStaff FoamGlass MoonShell ShoalCrown ShoalMantle ShoalGrips ShoalTreads',
 'AnvilHammer CinderRam FurnaceMallet CoalScuttle SlagShield KilnMask KilnPlate KilnFists KilnSabatons',
 'BriarBow RoseRecurve YewLongbow SporePod ThornSheaf GroveHood GroveCoat GroveWraps GroveShoes',
 'ArcKnives SurgeFangs FlashBlades CoilGuard SparkSpool RelayVisor RelayVest RelayCuffs RelayBoots',
 'MourningStaff BoneSpire DirgeCrook SoulCage VeilBell WakeMask WakeShroud WakeGauntlets WakeSoles']
FOURTH=['WhorlSceptre','ForgeHeart','FoxgloveBow','SkyShears','NightCrozier']
BODY=['Water','Rust','Kelp','Starstone','Ink']
GEM=['Teal','Amber','Teal','Glow','Crystal']
TRIM=['Shell','Steel','Wood','Steel','Bone']
kc.MATS.update({'SeaSilk':((.015,.25,.30),.5,0,0),'Kiln':((.38,.085,.026),.4,.3,0),
 'Grove':((.12,.23,.036),.68,0,0),'Storm':((.025,.1,.24),.36,.3,0),'Violet':((.14,.036,.24),.64,0,0)})
FIBRE=['SeaSilk','Kiln','Grove','Storm','Violet']
def jewel(k,p,r,m):
    k.lathe([(0,-r*1.42),(r,-.32*r),(.85*r,.52*r),(0,r*1.42)],7,p,mat=m)
def hoop(k,p,r,m,w=1.4):
    k.ring(r,w,2*w,M=T(*p)@RY(90),seg=28,c=w*.22,mat=m)
def staff(k,i,j):
    g,t=GEM[i],TRIM[i]
    k.lathe([(0,-82),(4,-79),(3,-67),(2.6,11),(4,46),(6,51),(3,56)],12,mat=t)
    for z in [-72,-62,-12,12,36,42,49]:
        k.ring(4.4 if z<30 else 5.7,2.1,3,(0,0,z),seg=12,c=.45,mat='Brass')
    k.sweep([(3.7*math.sin(n*.4),3.7*math.cos(n*.4),n-12) for n in range(25)],.85,6,mat='Leather')
    if i==1:
        k.box((29,48+5*j,30),(0,0,61),c=4,mat='Basalt')
        for s in [-1,1]:
            k.box((33,8,34),(0,s*(24+2.5*j),61),c=2,mat='Steel')
            k.box((30,3,31),(0,s*16,61),c=.5,mat=g)
            if j!=0:k.sweep([(0,s*21,76),(0,s*(26+6*j),89)], [6,.4],7,mat='Brass')
        k.gear(13,10,4,M=T(16,0,61)@RY(90),mat='Brass')
        k.ball((10,13,13),(18,0,61),mat=g)
        return
    if j!=1:hoop(k,(0,0,68),17,'Brass',3)
    for s in [-1,1]:
        path=[(0,0,44),(2,s*21,57),(-3,s*(25-4*j),78),(0,s*(8+7*j),90+3*j)]
        k.sweep(curve(path,19),[4.8,3.8,2.7,.35],9,mat=t)
        if i==4:
            for h in range(3):
                k.sweep([(0,s*16,61+h*6),(0,s*(27-h*2),71+h*6)],[3,.2],6,mat='Bone')
        else:
            k.sweep([(4,s*6,50),(5,s*15,56),(4,s*14,66)],[2,2,.4],7,mat=g)
    jewel(k,(0,0,68),10,g)
    if j==2:hoop(k,(3,0,68),12,'Steel',1.5)
def item(k,i,j):
    t,g=TRIM[i],GEM[i]
    if j==9:
        item(k,i,0)
        for s in [-1,1]:
            z=38*s if i==2 else 13 if i==3 else 52
            size=.5 if i==3 else 1
            k.gear(10*size,9,4*size,M=T(4,10*size*s,z)@RY(90),mat='Brass')
            jewel(k,(6,10*size*s,z),4*size,g)
        return
    if j<3:
        if i==2:
            for s in (-1,1):
                k.sweep(curve([(0,0,0),(0,19,32*s),(0,-20,63*s),(0,-23,76*s)],21),[3,5,3,.6],10,mat='Wood')
                for n in range(3+j):
                    k.sweep([(0,8-n*3,(18+n*8)*s),(0,21-n*3,(25+n*9)*s)],[4,.3],6,mat='Kelp' if n%2 else 'Brass')
                jewel(k,(2,6,24*s),4.5,g)
            k.sweep([(0,-23,-76),(0,-23,76)],.7,6,mat='Linen')
            k.lathe([(4,-13),(4,13)],12,mat='Leather')
        elif i==3:
            k.lathe([(0,-15),(3,-13),(2.5,6),(4,10)],10,mat='Leather')
            k.sweep([(0,-13,16),(0,0,9),(0,13,6)],[.5,4,.5],8,mat='Brass')
            k.sweep([(0,0,10),(0,-3,21),(0,j*3+2,34),(0,9-j*6,54)],[5,7,5,.2],6,flat=.36,mat='Steel')
            k.sweep([(2,0,10),(2,-2,20),(2,3+j,25),(1,0,34),(0,9-j*6,54)],[1.5,1.2,.8,.5,.1],5,mat='Teal')
            jewel(k,(3,0,10),3,g)
        else:staff(k,i,j)
    elif j<5:
        if j==3:
            k.lathe([(0,-19),(6,-14),(14,-6),(13,5),(6,11),(7,16),(0,18)],10,mat=BODY[i])
            for n in range(6):
                k.sweep([(0,0,-18),(0,15,-6),(0,14,6),(0,5,16)],1.4,6,M=RZ(n*60),mat='Brass')
            k.ring(9,4,4,(0,0,15),mat=t)
            jewel(k,(14,0,0),5,g)
        else:
            k.lathe([(0,-4),(18,-4),(20,1),(13,4),(0,6)],8,M=RY(90),mat=t)
            hoop(k,(4,0,0),16,'Brass',2)
            for n in range(4+i):
                a=math.tau*n/(4+i)
                k.ball((4,4,4),(6,16*math.cos(a),16*math.sin(a)),mat=g)
            jewel(k,(7,0,0),8,g)
    elif j==5: head(k,i)
    elif j==6:
        k.lathe([(10,0),(20,-5),(30,-12),(33,-21),(32,-34),(0,-34)],28,mat=FIBRE[i],warp=lambda p:(p.x*.52,p.y,p.z))
        k.ring(13,4,6,(0,0,0),mat='Brass')
        for s in [-1,1]:
            k.ball((27,24,20),(0,s*25,-13),mat=t)
            k.sweep([(6,s*24,-8),(17,0,-21)],2,7,mat='Brass')
        jewel(k,(18,0,-21),6,g)
    else:
        for s in [-1,1]:
            k.lathe([(7,-10),(8,0),(11,16),(9,21)],12,(0,s*12,0),mat=FIBRE[i])
            k.ring(12,3,4,(0,s*12,16),mat='Brass')
            k.ball((28 if j==8 else 17,17,14),(8 if j==8 else 0,s*12,-13),mat=t)
            if j==7:
                for n in range(4): k.ball((7,4,15),(1,s*(6+4*n),-20),mat='Leather')
            jewel(k,(10,s*12,5),4,g)
def head(k,i):
    c,g,t=FIBRE[i],GEM[i],TRIM[i]
    k.ball((31,33,37),(-3,0,17),20,14,mat=c)
    k.ball((17,26,28),(7,0,15),20,12,mat='PicNight')
    for s in [-1,1]:
        k.sweep(curve([(12,0,31),(13,s*15,23),(12,s*14,7),(6,s*20,-6)],20),[3,3,4,6],9,mat=c)
        k.ball((3.6,5,2.7),(15,s*5,17),mat=g)
        k.sweep([(12,0,28),(12,s*12,26),(0,s*17,21)],1.6,7,mat='Brass')
        if i in [0,2,4]:
            k.sweep(curve([(0,s*13,16),(0,s*20,27),(-6,s*(22+i),41)],15),[5,3,.25],8,mat=t)
            for n in range(3):
                k.sweep([(-1,s*(15+n*2),20+n*4),(-4,s*(24+i+n),25+n*6)],[3,.15],7,mat=t if i!=2 else c)
        elif i==1:
            hoop(k,(16,6*s,17),6,'Brass',1.7)
            k.box((7,8,16),(12,8*s,5),c=2,mat='Steel')
        else:
            for n in range(3):
                k.sweep([(10,s*12,16+n*3),(-12,s*(21+n),21+n*6)],[3,.3],7,mat=t)
    jewel(k,(14,0,29),3.6,g)
    if i==4: hoop(k,(-9,0,21),25,'Brass',1.3)
    if i==3:k.lathe([(10,-6),(16,2),(17,13),(12,8)],22,(0,0,0),mat='Water')
def portrait(k,i):
    item(k,i,6)
    head(k,i)
    b=k.mark()
    item(k,i,0)
    k.repeat(b,[T(17,35,0)@RX(-7)@SC(.87 if i==3 else .56)],keep=False)
    k.ball((10,11,12),(18,34,-6),mat='Leather')
    for n in range(4):k.ball((6,9,2.6),(22,34,-10+n*2.5),mat='Leather')
def icon(k,i,j):
    start=k.mark()
    item(k,i,j)
    if j<3 or j==9:
        if i==3:
            k.repeat(start,[T(-3,-22,0)@RX(14)])
        else:
            for p in k.v:
                p.z*=.65
                p.y*=1.25
def make():
    for i,row in enumerate(PIECES):
        for j,name in enumerate(row.split()+[FOURTH[i]]):
            if 5<=j<9:continue
            kc.reset_scene()
            k=kc.Kit('SM_Held'+name,'Brass')
            item(k,i,j)
            if i in (2,3) and (j<3 or j==9): k.v=[RZ(90).to_3x3()@p for p in k.v]
            obj=k.finish(rays=6)
            kc.export_fbx([obj],str(OUT/(k.name+'.fbx')))
    for prefix,fn,size in [('T_Portrait_',portrait,768),('T_Class_',head,256),('T_Item_',item,256)]:
        if "--items" in sys.argv and fn!=item:continue
        jobs=[]
        for i,row in enumerate(PIECES):
            if fn==item:
                jobs += [(prefix+name,(partial(icon,i=i,j=j),20,12,-36 if j<3 or j==9 else 0,'Brass')) for j,name in enumerate(row.split()+[FOURTH[i]])]
            else:jobs.append((prefix+HEROES[i],(partial(fn,i=i),17,7,0,'Brass')))
        print('checks',ki.render_icons(jobs,str(OUT),str(SHEETS/(prefix+'Vigil.png')),size=size,samples=18,columns=5 if fn!=item else 10))
if __name__=='__main__': make()
