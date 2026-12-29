"""Shared symbols for the Reach. Each mark is modelled in 3D, as are both routes on each technique.
Blender background job. The generated manifest can be passed to Tools/ue_vigil.py.
"""
import sys, os, time, json, math
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0,os.path.dirname(sys.path[0]))
import vigil_icons as V
from vigil_icons import (C,T,RX,SC,polar,placed,flat,crescent,star,halo,rod,clash,BRASS,IRON,SILVER,IVORY,
                         AMBER,STEEL,EMBER,leaf,bits,dot,jewel,flash,hammer,shield)
from reach_build import ROOT,NAMES,CASES,skills,key_name,TINTS,element
HEROES=V.HEROES+NAMES
COL=V.COL+["Reach"+s for s in NAMES]
for n,hue in enumerate(TINTS):
    i=n+10
    tint=tuple(min(1,x*x) for x in hue)
    C.kc.MATS[COL[i]]=(tint,.30,.02,.57)
    C.kc.MATS["IcPlate"+NAMES[n]]=(tuple(.018+.075*x for x in tint),.37,.3,0)
    C.GLOWING.add(COL[i])

def seal(k,i):
    if i<10:
        V.mark(k,i)
        return
    m=COL[i]
    if i==10: # open sun
        star(k,39,21,10,T(0,0,0),m)
        halo(k,19,6,8,(7,0,0),mat=BRASS)
        dot(k,9,0,0,12,IVORY)
    if i==11: # cairn
        for z,w in [(-23,62),(-6,48),(11,32),(28,15)]:
            k.box((22,w,15),(0,0,z),c=4,mat=STEEL if z<0 else m)
        jewel(k,AMBER,13,0,-9,.72)
    if i==12: # falcon
        placed(k,SC(.97),C.seagull,m)
        crescent(k,32,201,336,7,BRASS,thick=6)
    if i==13: # ice flower
        for a in range(0,360,60):
            y,z=polar(19,a)[:2]
            jewel(k,m,0,y,z,1.15,a-90)
        dot(k,9,0,0,8,IVORY)
    if i==14: # prism
        for r,x,c in [(43,0,BRASS),(31,6,m),(19,12,STEEL)]:
            flat(k,[polar(r,a)[:2] for a in [90,210,330]],7,at=(x,0,-5),c=1.3,mat=c)
        star(k,10,3,4,T(18,0,-2),IVORY)
    if i==15: # eye
        for q in (-1,1):
            k.sweep([(0,-38,0),(0,-16,q*20),(0,16,q*20),(0,38,0)],[2,7,7,2],mat=IVORY)
        dot(k,0,0,0,14,m)
        jewel(k,IRON,13,0,0,.65)
    if i==16: # sunken anchor
        placed(k,SC(1.02),C.anchor,BRASS)
        C.wavecrest(k,T(14,0,-22)@SC(.58),m,'IcIce')
    if i==17: # dunes
        dot(k,0,-8,12,19,m)
        for j in range(2):
            k.sweep([(7,-38,-23+j*13),(7,-9,-19+j*14),(7,17,-5+j*15),(7,39,-10+j*14)],[2,8,6,1],mat=IVORY if j else BRASS)
    if i==18: placed(k,SC(1.08),C.moth,m)
    if i==19:
        placed(k,SC(.8)@RX(-17),C.magnet,STEEL,BRASS)
        flash(k,m,T(10,8,2)@SC(.71))
    if i==20:
        star(k,35,14,5,T(0,0,0),m)
        halo(k,36,4,5,(0,0,0),mat=BRASS)
        dot(k,9,23,24,7,IVORY)
    if i==21:
        for a in range(-72,73,24):
            y,z=polar(47,90+a)[:2]
            k.sweep([(0,0,-24),(2,y*.61,z*.61-18),(0,y*.83,z-19)],[4,8,4],mat=m if abs(a)%48 else BRASS)
        dot(k,8,0,-18,10,IVORY)
    if i==22:
        for q in [-1,0,1]: leaf(k,m,T(0,17*q,-5*abs(q))@RX(-q*45)@SC(1.39))
        C.ripples(k,[(31,3,.88)],-24,BRASS)
    if i==23:
        flat(k,[(-35,36),(-7,17),(7,17),(35,36),(25,-10),(0,-33),(-25,-10)],12,c=1.7,mat=m)
        for s in [-1,1]:
            jewel(k,IVORY,9,s*15,-3,.7,-s*57)
        dot(k,10,0,-22,5,IRON)
    if i==24: # flask
        k.lathe([(0,-31),(23,-31),(26,-12),(11,14),(11,29),(14,30),(14,35),(0,35)],20,mat=m)
        k.torus(11,4,(0,0,24),mat=BRASS)
        C.drop(k,T(25,0,-10)@SC(.7),IVORY)
    if i==25:
        for q in [-1,1]:
            rod(k,(0,0,-26),(0,0,-5),5,BRASS)
            k.sweep([(0,0,-4),(0,16*q,-4),(0,16*q,33)],[6,5,4],mat=m)
            dot(k,5,16*q,33,5,AMBER)
        dot(k,4,0,-26,7,BRASS)
    if i==26:
        shield(k,STEEL)
        C.cog(k,20,7,mat=m)
        star(k,11,4,4,T(16,0,0),AMBER)
    if i==27:
        crescent(k,34,55,292,15,m,lean=.39,thick=10)
        star(k,17,5,4,T(7,12,3),IVORY)
    if i==28:
        C.skull(k,T(0,0,-3)@SC(1.37),eyes=m)
        bits(k,m,[35,90,145,190,350])
    if i==29:
        for a,b in [((-23,-29),(22,29)),((-23,29),(22,-29)),((0,-35),(0,35))]:
            rod(k,(0,*a),(0,*b),5,m)
            dot(k,2,*b,6,BRASS)
        jewel(k,AMBER,9,0,0,.9)

def symbol(k,i,j):
    form,spell=skills(i-10)[j]
    mat=COL[i]
    tone={"Ember":EMBER,"Brine":"IcIce","Frost":"IcIce","Shade":COL[9],"Radiance":IVORY,"Wind":SILVER,
          "Volt":COL[8],"Earth":BRASS,"Force":IVORY,"Venom":COL[7]}[element(i-10,j)]
    if form in ("Ray","Line","Piercer","SweepRay"):
        n={"Ray":1,"Line":2,"Piercer":3,"SweepRay":4}[form]
        for p in range(n):
            a=32+(p-.5*(n-1))*(8 if form=="Piercer" else 22)
            y,z=polar(40,a)[:2]
            rod(k,(p*3,-29,-21),(p*3,y,z),4 if n<3 else 2.75,mat)
            star(k,10,3,4,T(5,y,z),tone)
        placed(k,T(7,-25,-19)@SC(.47),seal,i)
    elif form in ("Twin","Cross","Sweep","Slam","Quake"):
        if form in ("Sweep","Slam","Quake"):
            placed(k,RX(-48 if form=="Sweep" else 26)@SC(.91),hammer,mat)
            if form=="Sweep":crescent(k,39,186,360,8,tone)
            else:
                clash(k,(10,9,-23),16,tone)
                if form=="Quake":
                    for q in [-1,1]:C.zig(k,(7,6,-19),(7,39*q,-33),mat,n=4)
        else:
            for q in [-1,1]:
                placed(k,T(4*q,0 if form=="Cross" else q*17,0)@RX(q*42 if form=="Cross" else -22),C.knife,mat,BRASS)
            clash(k,(9,0,-1),13,tone)
    elif form in ("Arrow","Needle","Fan","Volley","Bolts"):
        n={"Arrow":1,"Needle":2,"Fan":5,"Volley":4,"Bolts":3}[form]
        if n==1:
            C.bolt(k,C.across(43,size=1.65),head=mat,shaft=BRASS)
            crescent(k,36,123,311,6,tone)
        for p in range(n if n>1 else 0):
            z=(p-(n-1)/2)*15
            C.arrow(k,(-32,z*(.3 if n==5 else 1)-9),(35,z+8),mat if p%2==0 else tone,r=3.6,head=16,at=3*p)
    elif form in ("Shell","Parry","Veil","Mantle"):
        if form=="Shell":shield(k,BRASS)
        elif form=="Parry":
            placed(k,RX(-48),C.knife,SILVER,mat)
            placed(k,T(5,6,1)@SC(.91),shield,STEEL)
        elif form=="Veil":
            for a in [90,270]:crescent(k,36,a-85,a+85,13,mat,lean=.35)
        else:
            for a in [-48,0,48]:leaf(k,mat,T(0,0,-23)@RX(a)@T(0,0,26)@SC(1.46))
        placed(k,T(16,0,0)@SC(.5),seal,i)
    elif form in ("Blink","Dash","Jump","Lunge","Retreat"):
        sign=-1 if form=="Retreat" else 1
        for q in [-1,0,1]:
            z=(18*q)
            C.arrow(k,(-35*sign,z),(sign*(35-abs(q)*13),z+(14 if form=="Jump" else 0)),mat if q else tone,r=4,head=19)
        if form=="Blink":halo(k,34,4,6,(-7,0,0),mat=BRASS)
        elif form=="Lunge":clash(k,(9,31,0),16,tone)
        else:placed(k,T(11,-12*sign,0)@SC(.47),seal,i)
    elif form in ("Trap","Snare","Turret","Field","Vortex","Maelstrom","Cyclone"):
        if form=="Trap":
            C.cog(k,37,10,mat=STEEL)
            jewel(k,mat,12,0,0,1.56)
        elif form=="Snare":
            C.net(k,w=60,h=61,n=5,mat=BRASS)
            placed(k,T(9,0,0)@SC(.63),seal,i)
        elif form=="Turret":
            placed(k,SC(.96),C.turret)
            bits(k,mat,[36,61,88,117,143])
        elif form in ("Vortex","Cyclone"):
            for n in range(4):
                C.ripples(k,[(39-n*7,4,1)],24-14*n,mat if n%2==0 else tone)
            if form=="Vortex":jewel(k,BRASS,13,0,7,1.1)
        else:
            C.ripples(k,[(42,5,1),(26,3,1)],-20,mat)
            placed(k,T(4,0,3)@SC(.79),seal,i)
            if form=="Maelstrom":C.arcarrow(k,42,8,168,tone,w=5,head=17)
    elif form in ("Spark","Chain","Hook","Cone"):
        if form=="Chain":
            for q in [-1,1]:
                C.zig(k,(2,0,0),(2,30*q,25*q),mat,n=4)
                dot(k,3,30*q,25*q,10,tone)
            dot(k,6,0,0,11,AMBER)
        elif form=="Spark":
            star(k,41,13,8,T(0,0,0),mat)
            flash(k,tone,T(11,0,0)@SC(.7))
        elif form=="Hook":
            crescent(k,25,134,360,10,mat,at=(0,0,-8))
            rod(k,(0,25,-7),(0,25,34),4,BRASS)
            jewel(k,tone,8,-21,13,.95)
        else:
            for q in range(3):crescent(k,23+q*13,-46,53,7,mat if q%2==0 else tone,at=(0,-18,0))
            clash(k,(7,-27,0),16,BRASS)
    elif form in ("Hunt","Rain","Star"):
        if form=="Rain":C.cloud(k,[(-20,26,24,.8),(0,26,31,1),(19,22,25,.87)],tone)
        if form=="Hunt":placed(k,T(0,0,16)@SC(.78),C.seagull,mat)
        if form=="Star":star(k,44,18,6,T(0,0,0),mat)
        for q in [-1,0,1]:
            jewel(k,tone if q==0 else mat,10,q*21,-9-abs(q)*5,1,168)
    elif form in ("Ring","Orbit","Wake"):
        if form=="Wake":
            for p in range(2): C.wavecrest(k,T(3*p,-8+15*p,9-19*p)@SC(.84),mat,tone)
        else:
            halo(k,34,5,6,(-6,0,0),mat=mat)
            placed(k,T(4,0,0)@SC(.58),seal,i)
            if form=="Orbit":
                for a in [30,150,270]:dot(k,4,*polar(34,a)[:2],9,tone)
            else:bits(k,tone,[45,135,225,315])
    else:raise ValueError(form)
    # Tiny inlaid class hallmark so the same type of attack reads differently across heroes.
    if j!=4:
        for p in range((i%4)+1):
            a=215+p*12
            dot(k,12,*polar(42,a)[:2],2.8,mat)


def pin(k,i,j):
    C.badge(k,HEROES[i])
    placed(k,T(6,0,1)@SC(.77),symbol,i,j)

def keystone(k,i,j):
    halo(k,42,4,7,(-9,0,0),mat=BRASS)
    if j==0:
        star(k,41,22,8,T(-6,0,0),STEEL)
    if j==1:
        placed(k,T(-4,0,0)@SC(.96),shield,STEEL)
    if j==2:
        for a in (90,210,330):
            y,z=polar(34,a)[:2]
            jewel(k,AMBER,11,y,z,.77,a-90)
    placed(k,T(7,0,0)@SC(.72),seal,i)
    bits(k,COL[i],[45,135,225,315],43,x=6)

def pair(k,a,b):
    for who,size,x,y,z in [(a,1.,-9,-16,10),(b,.81,7,21,-13)]:
        flat(k,[polar(34*size,t)[:2] for t in range(0,360,12)],7,at=(x,y,z),c=1.3,mat="IcPlate"+HEROES[who])
        halo(k,35*size,4.5*size,7,(x+1,y,z),mat=BRASS)
        halo(k,31*size,1.9*size,3,(x+4,y,z),mat=COL[who])
        placed(k,T(x+8,y,z)@SC(size*.65),seal,who)
    star(k,8,3,4,T(25,-2,-6),AMBER)

def path(k,i,j,s):
    placed(k,T(1,3 if s else -3,-3 if s else 3)@SC(.85),symbol,i,j)
    if s:
        C.arcarrow(k,46,201,373,AMBER,w=4,head=15,at=(12,0,0))
        for a in [213,236]:jewel(k,COL[i],16,*polar(42,a)[:2],.47,a)
    else:
        C.arcarrow(k,46,3,169,'IcIce',w=4,head=15,at=(12,0,0))
        star(k,10,4,4,T(14,-1,44),COL[i])

def define():
    for n,who in enumerate(NAMES[:20]):
        i=n+10
        for j,(f,spell) in enumerate(skills(n)):
            C.icon("T_Spell_"+spell,spell)(lambda k,i=i,j=j:symbol(k,i,j))
            for s,suffix in enumerate("AB"):
                C.icon("T_Icon_Path_Reach"+spell+suffix,spell+suffix,yaw=5,pitch=10)(lambda k,i=i,j=j,s=s:path(k,i,j,s))
        for j in range(3):
            key=key_name(n,j)
            C.icon("T_Keystone_"+key,key)(lambda k,i=i,j=j:keystone(k,i,j))
        for j,s in zip([0,2,4,7],["First","Surge","Guard","Crown"]):
            key="Reach"+who+s
            C.icon("T_Icon_Goal_"+key,key)(lambda k,i=i,j=j:pin(k,i,j))
    for a,lead in enumerate(HEROES[:30]):
        for b,borrow in enumerate(HEROES[:30]):
            if a!=b and max(a,b)>=10:
                C.icon("T_Icon_Calling_"+lead+borrow,lead+borrow,yaw=2,pitch=4)(lambda k,a=a,b=b:pair(k,a,b))
    assert len(C.ICONS)==1400

def main():
    define()
    opt=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    out=ROOT/"Art"/"Export"
    report={}
    for i,name in enumerate(C.ICONS):
        file=out/(name+".png")
        if "--check" in opt:
            kit=C.Kit(name,BRASS)
            C.ICONS[name][0](kit)
        elif "--resume" not in opt or not file.exists():
            report[name]=C.render(name,str(file),size=320,samples=24,threads=5)
        if i%20==0:print("REACH",i,name,flush=True)
    if "--check" not in opt:
        (ROOT/"Saved"/"reach_symbols.txt").write_text("\n".join(C.ICONS)+"\n",encoding="utf8")
        (ROOT/"Saved"/"reach_symbols.json").write_text(json.dumps(report,indent=2),encoding="utf8")
    print("REACH DONE",len(C.ICONS),flush=True)
if __name__=="__main__":main()
