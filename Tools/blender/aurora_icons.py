"""Sculpt the Aurora insignia, skill portraits, route markers and paired medallions.
Run inside Blender with --skills or --pairs, --hd, --resume. --check builds
every variant in memory before committing time to the final render.
"""
import json, sys, os
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import reach_icons as base
from reach_icons import (ROOT,NAMES,HEROES,C,T,RX,SC,polar,placed,flat,crescent,star,halo,rod,clash,BRASS,IRON,
  SILVER,IVORY,AMBER,STEEL,EMBER,leaf,bits,dot,jewel,flash,hammer,shield,skills,key_name,element,COL)

older_seal,older_symbol=base.seal,base.symbol

def crest(k,i):
    if i<30:return older_seal(k,i)
    m=COL[i]
    if i==30:  # storm cloud
        C.cloud(k,[(-18,12,23,.88),(0,18,32,1),(21,8,20,.83)],m)
        flash(k,AMBER,T(9,0,-14)@SC(.72))
    elif i==31: # tusks
        for s in (1,-1):
            pts=[(s*y,z) for y,z in [(2,26),(24,17),(25,-9),(16,-29),(1,-37),(9,-21),(10,-11)]]
            flat(k,pts if s>0 else list(reversed(pts)),9,mat=IVORY)
        jewel(k,m,7,0,18,1.33)
    elif i==32:
        flat(k,[(0,38),(28,14),(0,-18),(-28,14)],9,mat=m)
        for a,b in [((-23,14),(23,14)),((0,32),(0,-25)),((0,-25),(17,-37))]:
            rod(k,(7,*a),(7,*b),2.8,BRASS)
        dot(k,9,0,14,5,AMBER)
    elif i==33:
        for a in range(0,360,60):leaf(k,m,RX(a)@T(0,0,23)@SC(.89))
        star(k,20,11,7,T(7,0,0),EMBER)
        dot(k,13,0,0,7,AMBER)
    elif i==34:
        for s in (-1,1):
            rod(k,(0,-25,s*31),(0,25,s*31),5,BRASS)
            flat(k,[(-21,s*25),(21,s*25),(0,0)],7,mat=m)
        for s in (-1,1):rod(k,(2,22*s,26),(2,-22*s,-26),3,IVORY)
    elif i==35:
        crescent(k,33,79,287,20,m,lean=.53)
        star(k,23,10,5,T(3,9,5),IVORY)
        bits(k,BRASS,[35,69,301])
    elif i==36:
        crescent(k,37,176,364,14,m,lean=.43)
        dot(k,8,0,6,19,IVORY)
        for s in (-1,1):leaf(k,BRASS,T(1,s*24,9)@RX(-s*42)@SC(.86))
    elif i==37:
        for s in (-1,1):
            rod(k,(s*4,24*s,-27),(s*4,-24*s,23),7,BRASS)
            rod(k,(s*4,24*s,-27),(s*4,10*s,-12),8,m)
        clash(k,(13,0,14),21,EMBER)
    elif i==38:
        flat(k,[(-33,22),(-11,9),(0,35),(12,9),(33,22),(22,-20),(-22,-20)],9,mat=m)
        C.zig(k,(9,4,27),(9,-7,-28),IRON,r=4,n=5)
        rod(k,(0,-21,-26),(0,18,-26),4,BRASS)
    elif i==39:
        for y,z in [(-15,-7),(15,-7),(0,18)]:
            halo(k,17,4,7,(0,y,z),mat=BRASS,seg=6)
            dot(k,5,y,z,10,m)
    elif i==40:
        star(k,24,11,6,T(9,13,-12),m)
        for s in (-1,0,1):rod(k,(0,-30+s*11,31),(0,9+s*8,-9),3.4,SILVER if s else m)
    elif i==41:
        flat(k,[(-39,-21),(-13,18),(12,18),(39,-21)],8,mat=IRON)
        C.zig(k,(6,1,22),(6,3,-21),m,r=4)
        clash(k,(5,0,22),16,EMBER)
    elif i==42:
        for s in (-1,0,1):
            leaf(k,m,T(0,s*17,1)@RX(-s*23)@SC(1.35))
        C.ripples(k,[(32,3,1),(26,4,1)],-21,BRASS)
    elif i==43:
        for s in (-1,1):
            halo(k,23,5,6,(s*3,s*13,s*9),mat=BRASS if s<0 else m)
            star(k,15,6,4,T(8,s*16,s*11),IVORY)
    elif i==44:
        for s in (-1,1):C.cog(k,18,9,at=(-3,s*20,s*18),mat=BRASS)
        C.zig(k,(9,-22,23),(9,23,-26),m,r=4)
    elif i==45:
        for a in (0,72,144,216,288):
            leaf(k,m,RX(a)@T(0,0,21)@SC(1.14))
        jewel(k,AMBER,7,0,-4,1.33)
    elif i==46:
        placed(k,T(0,0,7)@SC(1.02),C.seagull,m)
        for a in [-45,0,45]:leaf(k,SILVER,T(8,0,-7)@RX(a)@T(0,0,-11)@SC(.84))
    elif i==47:
        for s in (-1,1):
            rod(k,(0,0,-24),(0,s*29,7),4.6,m)
            for j in range(3):
                y=s*(11+j*10)
                rod(k,(1,y,j*10-14),(1,y+s*5,19+j*6),3.1,BRASS)
        jewel(k,AMBER,9,0,-14,1.24)
    elif i==48:
        jewel(k,m,0,0,17,1.75)
        for j in range(5):
            y=(j-2)*13
            C.zig(k,(2,y*.67,10),(2,y,-30+abs(y)*.37),m if j%2 else SILVER,r=3,n=4)
    elif i==49:
        C.cog(k,35,11,mat=STEEL)
        star(k,27,13,6,T(7,0,0),m)
        dot(k,12,0,0,9,AMBER)
    elif i==50:
        halo(k,16,6,8,(0,10,20),mat=m)
        rod(k,(0,4,8),(0,-24,-32),5,BRASS)
        rod(k,(0,-19,-25),(0,-3,-29),4,m)
    elif i==51:
        for s in (-1,0,1):
            jewel(k,m if s else IVORY,6-abs(s)*7,20*s,7-13*abs(s),1.82,-s*16)
        crescent(k,32,193,347,5,SILVER)
    elif i==52:
        C.wavecrest(k,T(0,-6,0)@SC(1.38),m,IVORY)
        jewel(k,SILVER,9,18,22,.81)
    elif i==53:
        for j in [-2,-1,0,1,2]:
            leaf(k,EMBER if j%2 else m,RX(j*27)@T(0,0,22)@SC(1.21))
        star(k,23,11,6,T(7,0,-6),AMBER)
    elif i==54:
        C.cog(k,32,12,mat=m)
        for s in [-1,1]:
            rod(k,(7,-21,s*24),(7,21,-s*24),4,IVORY)
            for z in [-1,1]:dot(k,9,21*z,-s*24*z,7,IVORY)
    elif i==55:
        for j in range(4):C.zig(k,(j*3,-34,5+j*11),(j*3,33,-28+j*11),m if j%2 else SILVER,r=3,n=3)
        star(k,14,4,4,T(17,16,25),IVORY)
    elif i==56:
        halo(k,32,6,7,mat=BRASS)
        dot(k,-8,0,0,26,AMBER)
        star(k,19,8,5,T(19,0,0),m)
    elif i==57:
        crescent(k,32,151,364,8,m)
        placed(k,T(1,0,9)@SC(.84),C.seagull,SILVER)
        star(k,12,4,4,T(8,18,26),IVORY)
    elif i==58:
        halo(k,33,5,6,mat=STEEL)
        flash(k,m,T(8,0,0)@SC(1.24))
    elif i==59:
        for j in (-1,0,1):
            y=22*j
            rod(k,(0,0,-30),(0,y,15-abs(j)*10),5,m)
            for s in (-1,1):
                rod(k,(0,y,15-abs(j)*10),(0,y+s*11,31-abs(j)*10),3.7,m)
                dot(k,4,y+s*11,31-abs(j)*10,5,IVORY)
    else:raise IndexError(i)


def symbol(k,i,j):
    form,spell=skills(i-10)[j]
    mat=COL[i]
    b={"Ember":EMBER,"Brine":"IcIce","Frost":"IcIce","Shade":COL[9],"Radiance":IVORY,"Wind":SILVER,
       "Volt":COL[8],"Earth":BRASS,"Force":IVORY,"Venom":COL[7]}[element(i-10,j)]
    if form=="Fork":
        for s in (-1,1):C.arrow(k,(-33,-13),(32,s*23+7),b if s<0 else mat,r=5,head=19)
        star(k,15,6,4,T(5,-26,-10),BRASS)
    elif form in ("Scissor","Jaw","Execution"):
        for s in (-1,1):
            placed(k,T(s*3,s*8 if form!="Jaw" else 19*s,0)@RX(s*43 if form!="Jaw" else -s*23),C.knife,mat,b)
        if form=="Jaw":crescent(k,39,190,348,7,BRASS)
        if form=="Execution":halo(k,32,5,6,(-7,0,0),mat=BRASS)
        star(k,17,6,4,T(12,0,0),b)
    elif form in ("Cascade","Barrage","Avalanche"):
        n={"Cascade":3,"Barrage":4,"Avalanche":5}[form]
        for p in range(n):
            y=(p-.5*(n-1))*(55/(n-1))
            z=9-abs(y)*.5 if form!="Barrage" else 0
            if form=="Avalanche":dot(k,p*2,y,z+9,14-abs(y)*.18,STEEL if p%2 else mat)
            else:C.arrow(k,(y-9,z+31),(y+3,z-17),mat if p%2 else b,r=3.7,head=14,at=p*3)
            clash(k,(12,y,z-22),11,mat if not p%2 else b)
    elif form in ("Tether","Stake","Ricochet"):
        points=[(-28,-20),(19,28)] if form=="Tether" else [(-28,-20),(-10,28),(28,-8)]
        for p,(y,z) in enumerate(points):
            if p:
                if form=="Ricochet":C.arrow(k,points[p-1],(y,z),b,r=3.5,head=15)
                else:C.zig(k,(0,*points[p-1]),(0,y,z),b,r=4,n=5)
            if form=="Stake":jewel(k,mat,3,y,z,1.22)
            else:dot(k,4,y,z,12,mat)
        if form=="Tether":halo(k,32,3,6,(-9,0,0),mat=BRASS)
    elif form=="Cairn":
        for z,w in [(-25,55),(-5,42),(14,29)]:
            k.box((21,w,13),(0,0,z),c=4,mat=mat if z<0 else b)
        star(k,14,6,4,T(9,0,27),BRASS)
    elif form=="Harvest":
        crescent(k,39,-26,165,12,mat,lean=.42)
        rod(k,(2,27,21),(2,-20,-32),4.6,BRASS)
        jewel(k,b,7,-16,-2,1.14)
    elif form in ("Blossom","Garden"):
        origins=[(0,0,1.13)] if form=="Blossom" else [(-19,-13,.66),(19,-13,.66),(0,20,.66)]
        for y,z,s in origins:
            for a in range(0,360,60):leaf(k,mat,T(0,y,z)@SC(s)@RX(a)@T(0,0,21)@SC(.95))
            dot(k,7,y,z,12*s,b)
    elif form=="Flood":
        for p in range(3): C.wavecrest(k,T(5*p,-13+p*14,13-14*p)@SC(.77),mat,b)
    elif form=="Mine":
        C.cog(k,28,9,at=(0,0,-7),mat=IRON)
        star(k,22,9,7,T(8,0,-7),mat)
        C.zig(k,(0,5,10),(0,16,34),BRASS,r=3.8)
        clash(k,(5,18,33),13,b)
    elif form=="Nest":
        for p in range(3):crescent(k,33-p*5,170,366,6,mat,at=(p*2,0,6+p*5))
        for y in (-17,0,17):jewel(k,b,9,y,19-abs(y)*.57,.88)
    elif form in ("Hurricane","Orrery"):
        for a in range(0,360,120):
            if form=="Hurricane":C.arcarrow(k,35,a,a+112,mat,w=7,head=19)
            else:
                dot(k,3,*polar(36,a)[:2],10,b)
                rod(k,(0,0,0),(0,*polar(36,a)[:2]),3.6,BRASS)
        if form=="Orrery":halo(k,35,4,6,(-6,0,0),mat=mat)
        star(k,19,8,6,T(8,0,0),b)
    elif form=="Meridian":
        for jx in range(4):
            z=jx*15-24
            rod(k,(jx*3,-32,z),(jx*3,28,z+3),3,mat)
            jewel(k,b,14,28,z+4,.66,90)
        star(k,23,8,4,T(12,0,0),AMBER)
    elif form=="Meteor":
        for p in (-12,0,12):rod(k,(0,p-22,31),(0,p+12,-11),4,b)
        star(k,27,15,8,T(6,7,-11),mat)
        dot(k,10,7,-11,12,BRASS)
    elif form=="Lattice":
        C.net(k,w=58,h=58,n=4,mat=mat)
        for y in (-29,29):
            for z in (-29,29):jewel(k,b,10,y,z,.81)
    elif form=="Haven":
        crescent(k,39,2,178,8,mat)
        C.ripples(k,[(39,6,1),(28,4,1)],-19,b)
        placed(k,SC(.56),shield,BRASS)
    else:
        return older_symbol(k,i,j)
    for p in range(i%4+1): dot(k,12,*polar(42,215+p*12)[:2],2.8,mat)

def define(pairs):
    base.seal=crest
    base.symbol=symbol
    if pairs:
        for a,lead in enumerate(HEROES):
            for b,borrow in enumerate(HEROES):
                if a!=b and max(a,b)>=30:
                    C.icon("T_Icon_Calling_"+lead+borrow,lead+borrow,yaw=2,pitch=4)(lambda k,a=a,b=b:base.pair(k,a,b))
        assert len(C.ICONS)==2670
    else:
        for i in range(30,60):
            for j,(f,spell) in enumerate(skills(i-10)):
                C.icon("T_Spell_"+spell,spell)(lambda k,i=i,j=j:symbol(k,i,j))
                for s,suffix in enumerate("AB"):
                    C.icon("T_Icon_Path_Reach"+spell+suffix,spell+suffix,yaw=5,pitch=10)(lambda k,i=i,j=j,s=s:base.path(k,i,j,s))
            for j in range(3):
                key=key_name(i-10,j)
                C.icon("T_Keystone_"+key,key)(lambda k,i=i,j=j:base.keystone(k,i,j))
            for j,s in zip([0,2,4,7],["First","Surge","Guard","Crown"]):
                key="Reach"+HEROES[i]+s
                C.icon("T_Icon_Goal_"+key,key)(lambda k,i=i,j=j:base.pin(k,i,j))
        assert len(C.ICONS)==930

def main():
    opt=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    check="--check" in opt
    pairs="--pairs" in opt
    full="--hd" in opt
    define(pairs)
    dest="aurora_pairs" if pairs else "aurora_abilities"
    start,stop=(0,len(C.ICONS))
    if "--range" in opt:
        p=opt.index("--range")
        start,stop=map(int,opt[p+1:p+3])
        dest+=f"_{start}_{stop}"
    out=ROOT/"Art"/"Export"
    names=list(C.ICONS)[start:stop]
    report={}
    for i,name in enumerate(names):
        file=out/(name+".png")
        if check:
            k=C.Kit(name,BRASS)
            C.ICONS[name][0](k)
        elif "--resume" not in opt or not file.exists():
            report[name]=C.render(name,str(file),size=1152 if full else 384,samples=10 if full else 24,threads=4)
        if i%20==0: print("AURORA",i,name,flush=True)
    if not check:
        assert all((out/(name+".png")).is_file() for name in names)
        (ROOT/"Saved"/(dest+".txt")).write_text("\n".join(names)+"\n",encoding="utf8")
        (ROOT/"Saved"/(dest+".json")).write_text(json.dumps(report,indent=2))
    print("AURORA DONE",len(names),flush=True)
if __name__=="__main__":main()
