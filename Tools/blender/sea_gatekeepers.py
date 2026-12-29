"""Sculpt, light and export the articulated sea creatures.

python Tools/blender_gate.py -- --python-exit-code 1 -P Tools/blender/sea_gatekeepers.py -- --group bosses --sheet
Use --group foes to build the matching regular monsters. --check runs the geometry
checks without writing FBX or starting the studio render. --only limits to one actor.
Use --polish to export only revised silhouettes or corrected UVs, with a separate manifest.
"""
from pathlib import Path
import argparse
import math
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from aurora_shapes import BASE, SAVED, cast, rig
from gatekeepers import (T, RX, RY, RZ, SC, SRC, SIDES, Kit, crystal, lens, spur, ribs, folded,
                         polar, rivets, crest, render_cast, reset_scene, export_fbx, read_mesh_list)
from deep_gatekeepers import plate_mail, petals, bead_chain, coil, bloom
from sea_reliefs import FEATURES, variant, corrected_uv


def anchor(k, off, r, mat):
    x,y,z=off
    k.torus(r*.34, r*.11, M=T(x,y,z+r*.87) @ RY(90), seg=12, mat="Brass")
    k.tube(.12*r,1.35*r,(x,y,z-r*.78),8,mat=mat)
    k.box((r*.25,r*1.27,r*.2),(x,y,z+r*.45),c=.6,mat=mat)
    for s in SIDES:
        spur(k,[(x,y,z-r*.7),(x,y+s*r*.51,z-r*.64),(x,y+s*r*.77,z-r*.3),(x,y+s*r*.8,z+r*.14)],.17*r,mat)


def jewelled_band(k,d,r,z,n=8):
    k.ring(r,3,5,(0,0,z),n*2,mat=d.trim)
    for i in range(n):
        az=360*i/n
        k.rivet(polar(r,az,z),polar(1,az),2.8,mat=d.glow if i%2 else "Brass")


def hook(k,off,mat):
    x,y,z=off
    path=[(x+u,y,z+v) for u,v in [(0,22),(-2,5),(1,-12),(12,-18),(24,-14),(29,2)]]
    k.sweep(path,[6,5,6,5,4,.25],7,mat=mat,tip=True)
    k.torus(8,2.5,seg=11,M=T(x,y,z+23) @ RX(90),mat="Brass")


def plates(k,d):
    """Overlapping breastplates and a hollow waist belt."""
    plate_mail(k,4,d.body,d.trim)
    for s in SIDES:
        k.plate([(-10,-12),(5,-14),(16,0),(12,14),(-6,11)],5,c=1,
                M=T(24,s*12,8) @ RY(90) @ RZ(s*22),mat=d.mask)
    jewelled_band(k,d,25,-23,6)
    k.torus(13,2.8,seg=14,M=T(32,0,10) @ RY(90),mat="Brass")
    k.ball((9,18,18),(33,0,10),9,5,mat=d.glow)


def body(k,d):
    f,n,b,t,m,g=d.family,d.motif,d.body,d.trim,d.mask,d.glow
    if f in ("whale","fish","shark","ray"):
        # Countershade the belly, sweep a lateral line towards the gills.
        k.ball((112,59,55),(1,0,1),16,8,mat=b)
        k.ball((90,52,32),(6,0,-13),14,7,mat="Shell" if n!="shadow" else "Ink")
        for s in SIDES:
            k.sweep([(-51,s*9,3),(-30,s*24,3),(-3,s*30,2),(23,s*28,3),(44,s*19,8)],(1,3,2),6,mat=t)
            for i in range(4):
                x=20+4*i
                k.sweep([(x,s*(24-i),-9),(x-6,s*(28-i),2),(x+1,s*(23-i),14)],(1.7,2,.5),5,mat="Ink")
            for i in range(5): k.ball(3.5,(-26+8*i,s*24,10+(i%2)*3),7,4,mat=g)
        if f=="whale":
            k.lathe([(8,0),(9,4),(8,8),(5,8),(5,5)],12,at=(15,0,24),mat=m)
            for i in range(3): k.ring(24-i*2,3,3,M=T(-24-i*6,0,2) @ RY(90),seg=12,mat=t)
        elif f=="ray":
            for s in SIDES:
                k.gear(14,9,5,(0,s*16,20),mat="Brass")
                coil(k,8,18,t)
        else:
            folded(k,[(-24,19),(3,26),(-16,51),(-17,37)],7,t,M=RX(90))
            if n=="battery":
                for x in [-17,2]: k.tube(6,10,(x,0,24),9,mat="Brass")
            if n=="ivory": k.ring(30,4,6,M=T(5,0,2) @ RY(90),seg=12,mat=m)
            if n=="razor" or n=="saw":
                for i in range(5): crystal(k,(-12-i*7,0,19-i),(-20-i*7,0,33-i*3),5,"Steel")
    elif f=="snail":
        k.ball((112,61,32),(0,0,-12),13,6,mat=b)
        k.ball((98,49,42),(0,0,0),12,6,mat=b)
        for s in SIDES:
            for i in range(7):
                k.ball((22,15,18),(-42+i*13,s*20,-11+4*(i%2)),8,5,mat=t if i%3==0 else b)
            bead_chain(k,[(x,s*21,8) for x in range(-32,36,7)],g,2.3)
        k.ring(22,4,6,(29,0,13),12,mat=m)
    elif f=="skiff":
        # Carvel strakes, a raised gunwale and brass ports.
        for i in range(5):
            start=k.mark()
            k.lathe([(22+i*3,-16+i*7),(26+i*3,-12+i*7),(26+i*3,-9+i*7)],12,mat=b,sh=.59+.08*i)
            k.warp(start,lambda p:(p.x*1.72,p.y*.81,p.z+.009*p.x*p.x))
        k.box((92,51,4),(0,0,17),c=1,mat="Wood")
        for s in SIDES:
            for i in range(5): lens(k,(i*19-38,s*(27-abs(2-i)*3),8),5.7,g,m,90*s,False)
            k.sweep([(-61,s*11,28),(-35,s*25,20),(0,s*31,19),(35,s*25,20),(62,s*9,29)],3.3,6,mat=t)
        k.plate([(34,6),(66,0),(84,21),(56,44)],10,M=RX(90),mat=m)
        if n=="icebreaker":
            for i in range(5): crystal(k,(50,0,13),(94-4*i,0,25-i*9),7,t)
        elif n in ("grave","harpoon"): anchor(k,(-51,0,36),16,m)
        elif n=="votive": k.tube(10,43,(-30,0,19),11,mat="Linen")
        else: k.torus(11,2.6,seg=10,M=T(-48,0,26) @ RY(90),mat="Brass")
    elif f in ("beast","turtle","frog"):
        k.ball((117,69,59),(-2,0,2),14,7,mat=b)
        k.ball((70,75,60),(21,0,5),13,7,mat=b)
        k.ball((42,57,43),(-33,0,-2),11,6,mat=b)
        for s in SIDES:
            for x in (-33,25):
                k.ball((34,20,47),(x,s*25,-7),10,6,mat=b)
            if f=="frog":
                for i in range(6): k.ball((13,11,9),(-31+i*11,s*(16+i%2*6),23),8,4,mat=t)
                if n=="lotus": petals(k,(-10,0,31),7,21,"Kelp","Amber")
            else:
                k.sweep([(-41,s*23,9),(-16,s*33,-6),(4,s*34,12),(25,s*36,9)],(3,5,3,2),6,mat=m)
        if f=="beast":
            k.ring(38,6,11,seg=14,M=T(28,0,5) @ RY(78),mat=t)
            for i in range(7):
                x=-34+i*9
                spur(k,[(x,0,18),(x-3,0,28),(x-9,0,37),(x-13,0,39+4*(i%2))],6,
                     "Cinder" if n in ("soot","pup") else m,.77)
        if f=="turtle":
            for i in range(6):
                x=-43+17*i
                k.ring(32,3,7,seg=10,M=T(x,0,3) @ RY(90),mat=m)
    elif f in ("knight","statue","giant","imp","mantis"):
        plates(k,d)
        if f=="giant":
            for s in SIDES:
                k.box((39,29,41),(-4,29*s,16),c=4,taper=(1.25,.78),mat=d.body)
                k.gear(16,10,4,M=T(-4,s*42,14) @ RX(s*90),mat=t)
            if n=="ward": anchor(k,(38,0,8),23,"Brass")
        elif f=="imp":
            for s in SIDES:
                spur(k,[(0,24*s,17),(-3,34*s,26),(-9,38*s,29),(-16,43*s,34)],9,t)
        elif f=="statue":
            k.lathe([(34,-51),(38,-46),(29,-35),(23,-22)],12,mat=b)
            for i in range(9): k.box((8,9,28),c=1,M=RZ(i*40) @ T(29,0,-35) @ RY(-18),mat=t)
        elif f=="mantis": bloom(k,34,d.trim)
        else:
            for i in range(8):
                k.box((8,20,22),c=1.6,M=RZ(i*45) @ T(24,0,-34) @ RY(-21),mat=b if i%3 else m)
            if n in ("heir","page","sailor"):
                for s in SIDES:
                    bead_chain(k,[(27,s*y,13+.5*y) for y in range(0,31,6)],"Brass",2.6)
    elif f in ("bird","bat","moth","wasp"):
        k.ball((99,55,46),(0,0,0),14,7,mat=b)
        if f in ("bird","bat"):
            for s in SIDES:
                for i in range(4):
                    x=24-i*15
                    spur(k,[(x,s*9,8),(x-5,s*15,19),(x-12,s*17,22),(x-23,s*16,24)],10,
                         t if i%3==1 else b,.53)
                for i in range(3): k.ball((15,17,32),(13-i*14,s*15,-7),8,5,mat=m if i==1 else b)
            k.ring(22,5,6,seg=13,M=T(29,0,7) @ RY(72),mat=t)
        else:
            ribs(k,-55,24,30,7,b)
            for x in (-34,-8,17): k.ring(29 if x==-8 else 25,4,5,M=T(x,0,0) @ RY(90),seg=14,mat=t)
            for s in SIDES:
                for i in range(3):
                    x=23-i*17
                    k.sweep([(x,s*19,-4),(x+3,s*29,-14),(x+8,s*22,-22)],(4,4,1),6,mat=m)
            if n=="bell":
                for x in (-29,-12,5):
                    k.lathe([(9,0),(6,9),(5,14),(3,17)],9,at=(x,0,-37),mat="Brass")
                    k.ball(6,(x,0,-37),7,4,mat=g)
            if n=="amber": crystal(k,(-28,0,0),(-41,0,41),19,t)
    elif f in ("jelly","flower","tree"):
        if f=="tree":
            k.lathe([(39,-46),(31,-29),(25,0),(22,28),(31,43)],11,mat=b)
            for i in range(8):
                k.sweep([polar(36,45*i,-42),polar(30,45*i+55,0),polar(26,45*i+80,27),polar(38,45*i+93,39)],
                        (6,7,5,4),5,mat=t if i%2 else b)
            bloom(k,52,m)
        elif f=="jelly":
            k.lathe([(40,-22),(46,-12),(42,14),(33,24),(23,32),(8,36)],16,mat=b)
            for i in range(12):
                a=30*i
                k.ball((12,14,20),polar(40,a,-13),8,4,mat=t if i%3==0 else b)
                k.rivet(polar(43,a,2),polar(1,a),3.5,mat=g)
            if n=="wax":
                for i in range(6): k.tube(6,20+i%2*8,polar(21,60*i,25),8,mat="Linen")
            if n=="sextant": anchor(k,(38,0,0),25,"Brass")
        else:
            petals(k,(0,0,16),9,32,b,t)
            k.lathe([(19,-38),(31,-29),(28,0),(16,26)],13,mat="Kelp")
            petals(k,(0,0,-32),6,24,t,g)
            for i in range(7): crystal(k,polar(21,51*i,-24),polar(46,51*i+22,-14),9,m)
        jewelled_band(k,d,31,-24,7)
    elif f=="snake":
        k.ball((92,57,49),(3,0,0),13,7,mat=b)
        ribs(k,-55,38,31,8,b)
        for i in range(5):
            x=-22+i*13
            spur(k,[(x,0,15),(x-2,0,24),(x-7,0,29),(x-14,0,35+5*(i%2))],6,t)
        for s in SIDES: bead_chain(k,[(x,s*(29-abs(x)*.17),4) for x in range(-39,40,9)],g,2.7)
        if n=="sulfur":
            for x in (-23,5): k.lathe([(9,0),(7,18),(11,25),(7,25),(7,17)],10,at=(x,0,16),mat=m)
    elif f in ("crab","spider","beetle","urchin","oyster"):
        k.ball((91,77,59),(0,0,0),12,7,mat=b)
        for s in SIDES:
            for i in range(4):
                x=i*16-24
                k.ball((18,21,16),(x,s*29,-10+4*(i%2)),8,4,mat=t if i%3==1 else b)
        if f in ("crab","oyster"):
            k.lathe([(31,0),(47,9),(41,17),(28,24),(15,29)],12,at=(-8,0,3),mat=b)
            for i in range(12): crystal(k,polar(22,30*i,23),polar(42,30*i,31+i%2*8),6,t)
            if n=="smith": k.gear(21,9,6,(0,0,26),mat=m)
        elif f=="urchin":
            for i in range(18): crystal(k,polar(28,20*i,-6),polar(48,20*i,12*(i%3-1)),6,t)
            rivets(k,9,24,22,g,3.6)
        elif f=="beetle":
            k.sweep([(-39,0,1),(-29,0,24),(0,0,32),(26,0,22),(42,0,7)],4,6,mat=m)
            if n=="scarab": k.torus(13,3,(6,0,31),14,mat="Brass")
        elif f=="spider":
            jewelled_band(k,d,36,11,6)
            for s in SIDES: k.ball((28,18,15),(16,s*30,12),8,4,mat=m)
    elif f in ("seraph","celestial","leviathan"):
        k.ball((83,83,83),(0,0,0),16,8,mat=b)
        if n in ("comet","meteor"):
            for i in range(14):
                a=i*360/14
                crystal(k,polar(24,a,1),polar(46,a,17*(i%3-1)),11,t if i%2 else b)
        else:
            for a in range(0,360,45):
                k.sweep([polar(14,a,-36),polar(42,a,-12),polar(40,a+15,14),polar(17,a+30,39)],
                        (3,6,4,2),7,mat=t)
                k.rivet(polar(42,a+7,2),polar(1,a+7),4.2,mat=g)
        jewelled_band(k,d,34,22,9)
        if n=="anchor": anchor(k,(40,0,-6),29,"Steel")
        if f=="seraph": k.lathe([(20,-55),(33,-43),(25,-12)],12,mat=b)
    else: raise ValueError(d)


def head(k,d):
    f,n,b,t,m,g=d.family,d.motif,d.body,d.trim,d.mask,d.glow
    if f in ("fish","whale","shark","ray"):
        k.ball((91,78,55),(2,0,0),15,8,mat=m)
        if f=="whale":
            k.box((50,67,35),(26,0,-6),c=11,taper=(.86,.78),mat=b)
            k.ball((81,70,18),(12,0,-21),14,5,mat="Ink")
            for s in SIDES:
                for i in range(8):
                    x=-11+8*i
                    k.sweep([(x,s*30,-10),(x+1,s*32,-21),(x+2,s*29,-30)],(3,2.5,.5),5,mat="Bone")
            if n=="baleen": coronet(k,d,(-4,0,21),24,8)
            else: k.gear(19,12,7,(0,0,23),mat=t)
        else:
            if f=="shark" or n=="ivory": crystal(k,(20,0,3),(77,0,4),15,t)
            k.ball((62,62,14),(18,0,-12),12,5,mat="Ink")
            for s in SIDES:
                for i in range(5):
                    x=5+i*8
                    crystal(k,(x,s*(28-i*2),-7),(x+3,s*(26-i*2),-18-4*(i%2)),3.6,"Bone")
                spur(k,[(-4,s*21,9),(-12,s*27,22),(-24,s*34,26),(-36,s*38,24)],7,t,.6)
            if n in ("pilot","blue","electric"): crest(k,-7,9,17,25,t,13)
        for s in SIDES: lens(k,(19,s*30,9),10,g,b,s*48)
    elif f in ("snail","frog","turtle"):
        k.ball((74,85,47),(0,0,0),13,7,mat=m)
        k.ball((57,72,24),(10,0,-9),12,5,mat="Ink")
        k.ball((53,76,17),(9,0,-17),11,6,mat=b)
        for s in SIDES:
            k.ball((31,33,39),(13,s*23,18),11,6,mat=b)
            lens(k,(24,s*29,20),12,g,t,s*31)
            for i in range(3): k.ball(4+i,(7-i*9,s*37,6),7,4,mat=t)
        if n in ("lotus","lily"):
            petals(k,(-8,0,26),6 if d.large else 4,15,t,"Amber")
        elif n=="trumpet":
            k.lathe([(9,-10),(7,7),(18,21),(19,25),(14,25),(4,4)],14,M=T(33,0,-4) @ RY(90),mat=t)
        elif n in ("coin","penny"):
            for i in (-1,0,1):
                k.gear(13,7,5,M=T(-9,i*12,23) @ RY(31*i),mat=t)
        else:
            for i in range(4): crystal(k,(-13,i*11-16,16),(-34,(i*11-16)*1.3,38),7,t)
    elif f=="beast":
        k.ball((61,65,63),(-7,0,1),13,7,mat=m)
        k.ball((61,42,35),(17,0,-5),11,6,mat=b)
        k.ball((32,36,21),(32,0,-7),10,5,mat="Ink")
        k.ball((43,38,15),(16,0,-20),10,5,mat=t)
        for s in SIDES:
            lens(k,(14,23*s,9),9,g,"Steel",36*s)
            spur(k,[(-18,s*16,11),(-22,s*21,26),(-18,s*28,37),(-19,s*29,48)],12,b,.57)
            if n in ("bull","ram","antler","jackal"):
                crystal(k,(21,s*13,-7),(29,s*19,10),5,"Bone")
            elif n=="otter":
                for i in range(3): k.sweep([(36,s*9,-6),(34,s*24,-5),(30,s*38,i*5-11)],(.95,.7,.2),5,mat="Shell")
            else:
                for i in range(3): crystal(k,(24-i*8,s*18,-7),(23-i*8,s*18,-22),4,"Bone")
        if n=="bull": k.torus(10,2.2,M=T(46,0,-16) @ RY(90),seg=12,mat="Brass")
        if n in ("jackal","antler"): crystal(k,(15,0,19),(20,0,47),9,t)
    elif f in ("bird","bat","moth","wasp","mantis"):
        k.ball((62,66,61),(-5,0,0),12,7,mat=m)
        if f=="bird":
            # Beak, upper ridge and separate lower cutting edge.
            length=81 if n=="blade" else 58 if n in ("basalt","swift") else 47
            spur(k,[(7,0,5),(29,0,4),(length-3,0,-2),(length,0,-13)],14,t,.72)
            k.sweep([(10,0,-8),(31,0,-11),(length-3,0,-9)],(11,8,.4),6,mat="Ink")
            for s in SIDES:
                lens(k,(11,22*s,11),9,g,b,s*42)
                for i in range(3):
                    folded(k,[(0,0),(-12,6),(-31-i*5,8),(-16,-7)],5,b if i%2 else t,
                           M=T(-6,s*13,19-i*10) @ RZ(-s*19) @ RX(65*s))
            if n=="origami": folded(k,[(-22,-11),(-25,37),(12,12)],5,"Paper",M=RX(90))
        else:
            for s in SIDES:
                lens(k,(17,s*21,6),16,g,b,s*30,False)
                spur(k,[(13,12*s,-9),(25,15*s,-15),(29,8*s,-24),(23,4*s,-28)],7,t)
                if f=="bat": spur(k,[(0,16*s,18),(-5,19*s,31),(-14,24*s,43),(-15,27*s,54)],11,b,.62)
            if n in ("canvas","cord","amber"): k.gear(13,7,5,(0,0,27),mat="Brass")
            elif n=="dream": petals(k,(-8,0,24),5,10,t)
            else: crest(k,-3,7,24,22,t,12)
    elif f in ("snake","spider","beetle","crab","urchin","oyster"):
        k.ball((75,75,54),(0,0,0),12,6,mat=m)
        for s in SIDES:
            for i in range(2 if f=="spider" else 1):
                lens(k,(23-i*9,s*(19+i*11),12),10-i*2,g,b,s*(29+i*23))
            if f=="snake":
                spur(k,[(24,13*s,-4),(32,14*s,-11),(33,14*s,-22),(28,s*12,-29)],6,"Bone")
                crest(k,1,14,19,31,t,21) if s==1 else None
            else: spur(k,[(20,s*17,-8),(36,22*s,-12),(44,11*s,-6),(42,s*3,6)],9,t)
        if n=="drill":
            k.lathe([(14,0),(13,13),(.2,42)],10,M=T(31,0,0) @ RY(90),mat="Steel")
            for i in range(4): k.ring(15-i*3,4,4,M=T(32+i*9,0,0) @ RY(90),seg=10,mat=t)
        elif n in ("scarab","spindle","raft","chalk"):
            crystal(k,(13,0,14),(37,0,45),9,t)
            k.gear(12,9,5,(-9,0,22),mat=b)
        elif n in ("spine","barb","cage"):
            coronet(k,d,(-7,0,14),21,7)
        elif n in ("sulfur","viper","ribbon"):
            crystal(k,(15,0,13),(15,0,34),6,g)
    elif f in ("celestial","jelly","leviathan","flower","tree"):
        k.ball((68,75,65),(0,0,2),13,7,mat=m)
        lens(k,(28,0,2),24,g,t,0,f!="jelly")
        if f in ("celestial","leviathan"):
            k.torus(36,4,seg=18,M=T(4,0,0) @ RY(90),mat=t)
            for i in range(10):
                a=i*36
                mat=t if i%2 else b
                crystal(k,(4,*polar(29,a)[:2]),(-10,*polar(52 if i%2 else 41,a+11)[:2]),6,mat)
            if n=="anchor": anchor(k,(40,0,2),18,"Brass")
        elif f=="jelly":
            coronet(k,d,(-8,0,21),22,9)
            if n=="wax":
                for i in range(6):
                    x,y,z=polar(17,i*60,22)
                    k.tube(5,21,(x,y,z),8,mat="Linen")
                    crystal(k,(x,y,z+21),(x+2,y,z+36),4,"Amber")
        else:
            for i in range(8):
                x,y,z=polar(27,i*45,19)
                spur(k,[(x,y,z),(x*1.2,y*1.2,z+8),(x*1.31,y*1.31,z+24),(x,y,z+39)],10,t if i%2 else b,.71)
            if n=="bride":
                for s in SIDES: petals(k,(-3,31*s,20),5,11,"Cloth","Amber")
    else:
        k.ball((59,62,71),(0,0,0),13,7,mat="Ink")
        k.lathe([(34,2),(37,9),(34,24),(23,33),(9,36)],12,mat=m)
        k.ring(37,4,6,(0,0,7),12,mat="Brass")
        k.box((24,48,32),(14,0,-12),c=5,taper=(1.1,1.37),mat=m)
        for s in SIDES:
            k.box((31,12,37),(4,s*24,-10),c=4,mat=b)
            lens(k,(26,s*16,-1),9,g,t,s*23)
        if f=="skiff":
            k.lathe([(38,0),(44,8),(29,11),(24,25)],6,at=(0,0,19),mat=t)
            anchor(k,(29,0,33),11,"Brass")
        elif f=="giant":
            for i in range(4): k.box((9,5,21),(24,-13+i*9,-17),c=1.2,mat=t)
            if n in ("anvil","crane"): k.gear(18,9,5,(0,0,34),mat=t)
            else: coronet(k,d,(0,0,26),21,5)
        elif n in ("katana","dueller","sailor","page"):
            k.lathe([(51,0),(49,6),(9,25)],12,at=(-5,0,14),mat=t)
            k.ring(51,2,4,(-5,0,16),12,mat="Brass")
            if n=="katana":
                for s in SIDES: spur(k,[(30,0,12),(31,s*20,11),(25,s*38,23),(22,s*47,46)],6,"Brass")
        elif n in ("diver","jailer","oyster"):
            lens(k,(28,0,-7),22,t,"Steel",0,False)
            for i in (-1,0,1): k.box((6,3,31),(40,i*9,-7),c=1,mat=b)
        elif f=="seraph" or n in ("heir","prism","rod"):
            coronet(k,d,(0,0,23),29,9)
            for s in SIDES: crystal(k,(6,s*24,11),(-14,s*49,39),9,t)
        else:
            crest(k,6,17,24,33,t,27)
            crystal(k,(17,0,20),(28,0,52),8,t)


def coronet(k,d,off,r,n):
    x,y,z=off
    k.ring(r,4,9,off,n*2,mat="Brass")
    for i in range(n):
        a=360*i/n
        p=polar(r-2,a)
        crystal(k,(x+p[0],y+p[1],z),(x+p[0]*1.19,y+p[1]*1.19,z+13+7*(i%2)),4.9,d.trim)
        k.rivet((x+p[0],y+p[1],z),polar(1,a),3,mat=d.glow)


def arms(k,d):
    f,n,b,t,m,g=d.family,d.motif,d.body,d.trim,d.mask,d.glow
    # The arm socket is the proximal end. The outer tool always turns with it.
    if f=="skiff":
        k.sweep([(-51,0,19),(0,-7,5),(45,-16,-17)],(4,5,3),8,mat=m)
        k.ring(10,4,8,seg=10,M=T(4,-9,3) @ RY(107),mat="Brass")
        if n in ("harpoon","grave","icebreaker"):
            crystal(k,(27,-13,-9),(74,-19,-31),12,t)
            for s in SIDES: spur(k,[(48,-15,-23),(40,-17,-26+s*9),(35,-18,-19+s*15),(23,-18,-8+s*20)],5,t)
        else:
            folded(k,[(0,-9),(13,4),(43,3),(43,-18),(17,-20)],8,m,M=T(19,-11,-5) @ RX(87) @ RZ(-18))
    elif f=="giant":
        k.sweep([(0,0,47),(5,-3,25),(11,-7,1),(29,-7,-34)],(18,21,16,14),9,mat=t)
        for i in range(3):
            k.ring(22-i*2,6,9,(5+4*i,-i*3,27-i*12),10,mat=b)
        k.ball((34,33,32),(29,-7,-32),10,6,mat=m)
        if n in ("crane","winch"):
            hook(k,(35,-5,-47),t)
            k.gear(17,9,6,M=T(10,-24,14) @ RX(90),mat="Brass")
        elif n=="anvil":
            k.box((66,39,27),(31,-6,-46),c=4,taper=(.69,.92),mat=b)
            for i in range(3): crystal(k,(17+i*12,-6,-51),(16+i*14,-6,-72),7,"Cinder")
        elif n=="ward": anchor(k,(32,-8,-45),26,b)
        else:
            k.lathe([(13,-25),(24,-9),(20,4),(13,16),(17,22)],12,at=(30,-6,-35),mat="Shell")
            k.ring(21,4,6,(30,-6,-32),12,mat="Brass")
    elif f in ("tree","flower"):
        k.sweep([(0,0,-38),(6,-2,-17),(9,-9,13),(22,-17,41)],(11,13,9,6),8,mat=m)
        for i in range(4):
            k.sweep([(7,-4,2),(7,-8,i*7),(12-i*7,-22,22),(26-i*9,-29,29+i*8)],(5,7,4,.5),6,mat=t)
        if f=="flower": petals(k,(21,-14,40),5,11,b,g)
        else: coil(k,13,-20,"Kelp",2)
    elif f=="statue" or f=="leviathan":
        k.sweep([(0,0,39),(7,-8,6),(30,-11,-14),(39,-8,-32)],(17,19,14,12),9,mat=m)
        for i in range(3):
            k.ring(21,5,5,(i*4,-i*3,31-i*10),11,mat=t)
        if n=="anchor":
            anchor(k,(40,-10,-42),28,m)
        elif n=="prism":
            for i in range(4): crystal(k,(31,-8,-22),(66-i*8,-25+i*9,-51),7,t)
        else:
            for i in range(8): k.ball(13+i%3*6,(28+i*4,-10+10*math.cos(i),-31-11*math.sin(i)),9,5,mat=m if i%2 else t)
    else:
        k.sweep([(-42,0,20),(-30,-4,0),(-12,-8,-26),(0,-11,-22)],(14,13,11,8),8,mat=t)
        for i in range(2):
            k.ring(16,5,5,(-39+i*7,-i*4,19-i*12),9,mat=b)
        k.ball(21,(1,-11,-20),10,6,mat=m)
        k.tube(3,76,(1,-11,-47),8,mat="Wood")
        if n in ("katana","dueller","compass","sailor","heir"):
            k.ring(12,9,4,M=T(10,-11,-10) @ RY(38),seg=12,mat="Brass")
            k.sweep([(8,-11,-13),(32,-11,12),(44,-10,41),(45,-11,57)],(7,7,5,.3),6,flat=.39,mat=t)
            k.sweep([(10,-13,-10),(34,-13,12),(47,-12,41),(45,-11,57)],(1.2,2,.15),5,mat=g)
        elif n in ("lodestone","rod","oyster","diver","jailer"):
            k.gear(22,10,6,M=T(4,-11,6) @ RX(90),mat=m)
            lens(k,(6,-15,6),13,g,t,-90,False)
            crystal(k,(0,-11,22),(4,-11,58),8,t)
        else:
            k.ball(21,(0,-11,32),10,7,mat=g)
            for s in SIDES: spur(k,[(0,-11,21),(s*14,-11,27),(s*16,-11,38),(s*9,-11,46)],6,b)


def sails(k,d):
    n,b,t,m,g=d.motif,d.body,d.trim,d.mask,d.glow
    k.tube(4,106,(0,0,-50),9,mat="Wood")
    k.tube(3,103,seg=9,M=T(0,51,39) @ RX(90),mat="Brass")
    if n in ("mirror","grave","net"):
        for i in range(3):
            p=(5,30*i-30,11)
            k.plate([(-14,-29),(12,-30),(14,26),(-10,30)],5,c=1,M=T(*p) @ RY(90) @ RZ(90),mat=t)
            k.torus(11,2,seg=12,M=T(8,p[1],12) @ RY(90),mat=m)
        for s in SIDES: k.sweep([(0,0,43),(0,s*36,24),(3,s*49,-33)],1.8,5,mat=b)
    else:
        for i in range(4):
            # Overlapping bands give the canvas a curved profile even at very low LOD.
            k.box((5,80-i*7,21),(14*math.sin(math.pi*i/4),0,30-i*16),c=1,taper=(.96,1.14),mat=t)
        anchor(k,(17,0,6),18,m)
        if n=="icebreaker":
            for i in range(7): crystal(k,(2,i*11-33,-25),(5,i*11-33,-39-i%2*11),4,"Ice")


def wings(k,d,tip):
    f,n,b,t,m,g=d.family,d.motif,d.body,d.trim,d.mask,d.glow
    main=k.main
    if f in ("bird","seraph"):
        for i in range(6):
            x=21-9*i
            length=61+7*i if not tip else 48+6*i
            folded(k,[(x,0),(x+8,-12),(x-11,-length),(x-16,-length+16),(x-12,-16)],4.8,
                   main if i%3 else m,M=T(-i,0,i*.81) @ RZ(-5-i*.8))
        k.sweep([(22,0,1),(19,-24,2),(12,-48,6),(0,-70,2)],(8,7,4,.8),7,mat=b)
        if n in ("solar","dawn","blade"): bead_chain(k,[(19-i*4,-i*9,5) for i in range(7)],g,2.3)
    elif f=="ray":
        k.plate([(37,0),(23,-51),(-31,-91),(-26,-37),(-45,-5)],7,c=2,mat=main)
        for i in range(5):
            k.sweep([(24-i*13,0,3),(13-i*9,-28,7),(-21-i*2,-73+i*7,5)],(5,3,.5),5,mat=g if i%2 else b)
    elif f=="bat":
        points=[(32,0),(43,-37),(28,-66),(7,-93),(-11,-68),(-29,-63),(-29,-38),(-48,-24),(-26,-5)]
        k.plate(points,4.4,c=1.2,mat=main)
        for i in [1,3,5,7]:
            x,y=points[i]
            k.sweep([(11,0,0),(x*.52,y*.41,7),(x,y,1)],(5,4,1),6,mat=m)
    else:
        for i in range(2):
            x=17-34*i
            k.ball((45,89-i*21,9),(x,-37+i*6,2-i*3),12,6,mat=main)
            for j in range(3):
                k.sweep([(4,-2,3),(x-7+j*7,-27,7),(x-12+j*10,-64+i*13,3)],(2,2,.5),5,mat=b)
            if f=="moth":
                k.torus(11-i*2,2.2,(x,-51+i*16,4),11,mat=m)
                k.ball((12,12,6),(x,-51+i*16,5),8,4,mat=g)
            if n=="resin" or n=="cord":
                k.sweep([(x+21,-24,4),(x,-35,8),(x-19,-29,3)],(1.6,2,.6),5,mat="Brass")


def sculpt(k,d,part):
    f,n,b,t,m,g=d.family,d.motif,d.body,d.trim,d.mask,d.glow
    main=k.main
    if part=="Body": body(k,d)
    elif part=="Head": head(k,d)
    elif part=="Arm": arms(k,d)
    elif part in ("Wing","WingTip"): wings(k,d,part=="WingTip")
    elif part=="Spine":
        if f=="skiff": sails(k,d)
        elif f=="snail":
            k.ball((74,49,74),(0,0,0),13,7,mat=b)
            for s in SIDES:
                path=[(math.cos(a*.34)*(2+a*1.07),s*(26-a*.37),math.sin(a*.34)*(2+a*1.07)) for a in range(36)]
                k.sweep(path,(4,6,9,10),8,mat=main)
                for a in range(0,360,30):
                    x,z,_=polar(32,a)
                    k.rivet((x,s*17,z),(0,s,0),3,mat=g)
                if n in ("coin","penny"):
                    k.gear(13,11,6,M=T(0,s*26,0) @ RX(90),mat="Brass")
                else:
                    for i in range(4): crystal(k,(-17+i*9,s*8,24),(-24+i*12,s*9,39),6,t)
        elif f=="turtle":
            k.ball((94,86,36),(0,0,-3),13,7,mat=main)
            for i in range(8):
                p=polar(28,45*i,8)
                if n=="ruby": crystal(k,p,polar(48,45*i,24+13*(i%2)),13,"Coral" if i%2 else "Crystal")
                else: k.ball((25,27,24),p,7,5,mat="Basalt")
            if n=="pumice": k.lathe([(17,0),(13,32),(9,32),(9,14)],10,mat=b)
            else: crystal(k,(0,0,4),(0,0,43),19,"Crystal")
        elif f=="spider" or f=="giant":
            if n in ("crane","winch"):
                k.box((42,25,64),c=3,mat=main)
                k.box((76,29,15),(-18,0,29),c=3,mat=b)
                hook(k,(-50,0,0),t)
            elif n in ("anvil","ward"):
                for s in SIDES:
                    k.lathe([(13,-32),(15,-26),(12,17),(19,30),(11,30),(9,4)],10,at=(0,s*16,1),mat=main)
                    k.ring(17,4,6,(0,s*16,18),11,mat=t)
            else:
                k.lathe([(19,-26),(34,-17),(36,8),(21,22),(27,28),(21,28),(19,18)],14,mat=main)
                for z,r in [(-16,33),(8,36),(25,26)]: k.ring(r+1,5,5,(0,0,z),15,mat=t)
                if f=="spider": coil(k,36,-12,"Linen",4)
                else:
                    for s in SIDES: k.torus(10,3.6,seg=12,M=T(0,s*33,11) @ RY(90),mat="Brass")
        elif f=="oyster":
            k.ball((76,81,55),(0,0,0),14,7,mat="Shell")
            for a in range(0,360,30): k.sweep([polar(39,a,-4),polar(31,a,21),polar(3,a,31)],3.2,5,mat=main)
            k.ball(29,(0,0,39),11,6,mat="Glow")
        elif n=="narwhal":
            crystal(k,(-53,0,0),(63,0,0),14,main)
            path=[(-51+105*i/51,*polar(13-i*.2,45*i)[:2]) for i in range(52)]
            k.sweep(path,(2.4,2,.5),6,mat=t)
        else:
            for i in range(5): crystal(k,(i*12,0,0),(i*12-8,0,23-2*abs(i-2)),9,main)
    elif part in ("Spin1","Spin2"):
        if f=="tree" or f=="flower":
            petals(k,(0,0,0),7 if n=="bride" else 10 if f=="tree" else 5,30,main,g)
            for a in range(0,360,30): crystal(k,polar(16,a,0),polar(32,a+24,24),4,b)
        elif f=="urchin":
            k.torus(23,6,(0,0,0),14,mat=main)
            for i in range(18): crystal(k,polar(19,20*i,0),polar(47,20*i,14*(i%3-1)),6,main if i%2 else b)
        else:
            count={"compass":4,"sextant":6,"eclipse":12,"anchor":9,"prism":8,"solar":16,"dawn":8,"egg":5}.get(n,7)
            k.ring(39,6,5,(0,0,0),24,mat=main)
            k.torus(31,2.5,(0,0,-1),19,mat="Brass")
            for i in range(count):
                a=360*i/count
                if n=="anchor":
                    k.torus(7,2,seg=10,M=RZ(a) @ T(44,0,2) @ RY(90),mat="Brass")
                else:
                    crystal(k,polar(31,a),polar(58 if i%2 else 49,a+9,4+i%2*6),5,main if i%2 else m)
                k.rivet(polar(35,a,3),r=3,mat=g)
    elif part=="Jaw":
        k.ball((79,61,24),(0,0,-2),11,6,mat=main)
        k.ball((69,56,17),(5,0,4),10,5,mat="Ink")
        for s in SIDES:
            for i in range(6):
                x=27-i*11
                crystal(k,(x,s*(26-abs(x)*.18),5),(x+2,s*(24-abs(x)*.2),17+5*(i%2)),3.7,"Bone")
    elif part=="Tail":
        if f in ("fish","whale","shark"):
            k.sweep([(43,0,0),(10,0,0),(-18,0,2),(-36,0,0)],(19,17,10,5),9,mat=b)
            for s in SIDES:
                folded(k,[(-7,0),(-23,s*28),(-56,s*47),(-48,s*23),(-37,0)],7,main,M=RX(0 if f=="whale" else 90))
        elif f in ("bird","moth","bat"):
            for i in range(-2,3):
                folded(k,[(9,0),(-16,12),(-58,0),(-32,-9)],6,main if i%2 else m,M=T(0,0,3-abs(i)) @ RZ(i*17))
        elif f=="celestial":
            for i in range(7): crystal(k,polar(15,i*51,0),(-45+i*2,21*math.sin(i),16*math.cos(i)),10,main if i%2 else t)
        else:
            path=[(52,0,0),(28,2,-8),(-6,12,-5),(-31,10,11),(-47,-7,34)]
            k.sweep(path,(22,19,12,8,3),9,mat=main)
            for x,y,z in path[1:4]:
                k.torus(16 if x>0 else 10,2.3,seg=11,M=T(x,y,z) @ RY(68),mat=m)
            if f in ("wasp","ray","snake"): crystal(k,(-36,8,14),(-56,-14,61),8,m)
            else: spur(k,[(-29,11,5),(-41,2,19),(-51,-9,33),(-58,-13,51)],8,t,.8)
    elif part=="Feeler":
        if f=="beast" and n=="ram":
            path=[(19*math.cos(i*.37),-4-i*1.3,21*math.sin(i*.37)) for i in range(23)]
            k.sweep(path,(13,10,7,2),9,mat=main)
            for p in path[::4]: k.ball(15,p,8,5,mat=b)
        elif f=="beast":
            k.sweep([(18,0,-30),(5,-12,-9),(-12,-23,4),(-22,-34,31)],(14,12,7,.6),8,mat=main)
            if n=="antler":
                for i in range(3): crystal(k,(4-11*i,-12-8*i,-7+12*i),(19-7*i,-15-11*i,22+i*14),5,"Glow")
            if n=="jackal": folded(k,[(18,-19),(-22,27),(-8,-17)],4,b,M=RX(90))
            k.ring(14,5,6,seg=9,M=T(16,-2,-25) @ RY(-20),mat="Brass")
        else:
            k.sweep([(20,0,0),(1,-7,15),(-12,-10,41)],(6,5,2),7,mat=main)
            k.ball(15,(-12,-10,41),9,5,mat=g)
            k.torus(9,2,(-12,-10,41),10,mat="Brass")
    elif part=="Pincer":
        k.ball((39,32,36),(-22,0,0),10,6,mat=main)
        if f=="mantis":
            spur(k,[(-33,0,-10),(-8,-3,18),(26,-4,27),(58,-8,-21)],12,t,.65)
            for i in range(3): crystal(k,(26+i*8,-4,24-i*9),(18+i*8,-4,7-i*8),4,"Bone")
        else:
            for s in SIDES: spur(k,[(-24,0,0),(-3,s*18,-3),(22,s*19,1),(38,s*6,9)],12,main if s==-1 else m)
            k.rivet((-22,0,17),r=7,mat=g)
    elif part=="Fin":
        if f in ("knight","imp"):
            for i in range(3):
                folded(k,[(0,0),(-8,-17),(-23-i*10,-61),(-34,-9)],6,main if i!=1 else t,M=T(0,-11*i,3*i) @ RX(74))
        elif f=="beetle":
            k.ball((78,31,21),(0,0,0),11,6,mat=main)
            for i in range(4): k.rivet((18-i*11,0,11),r=3.1,mat=g)
        else:
            for i in range(4):
                spur(k,[(16-i*6,0,0),(10-i*11,-17,4),(2-i*15,-31,8),(-7-i*16,-56,10-i*5)],9,main if i%3 else b,.54)
            k.sweep([(12,0,0),(9,-27,12),(0,-49,15)],(5,3,1),6,mat=m)
    elif part in ("Hang","HangBack"):
        if f=="jelly":
            for i in range(4):
                k.sweep([(12-i*9,0,39),(21-i*12,-8,14),(1-i*11,-9,-14),(13-i*11,-11,-39)],
                        (7,5,3,1),7,mat=main if i%3 else b)
                k.ball(8,(13-i*11,-11,-39),8,4,mat=g)
        elif f=="frog":
            k.ball((61,42,57),(0,0,0),13,7,mat=main)
            for i in range(3): k.ring(27-i*4,3,6,seg=12,M=T(i*7,0,0) @ RY(90),mat=g)
        else:
            for i in range(5):
                k.torus(9,3,seg=12,M=T(0,0,29-i*14) @ (RX(90) if i%2 else RY(90)),mat=main)
            if n=="anchor": anchor(k,(0,0,-41),19,"Brass")
            else: k.ball(22,(0,0,-39),10,5,mat=m)
    else: raise ValueError(part)


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--group",choices=["all","bosses","foes"],default="all")
    p.add_argument("--only",default="")
    p.add_argument("--sheet",action="store_true")
    p.add_argument("--check",action="store_true")
    p.add_argument("--polish",action="store_true")
    args=p.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])
    reset_scene()
    SAVED.mkdir(exist_ok=True,parents=True)
    src=Path(SRC)
    rows={r["name"]:r for r in read_mesh_list(str(src/"GloamMeshListSeaKeepers.inl"))}
    out=BASE/"Art/Export"
    parts={}
    errors=[]
    changed=set()
    targets={(n,p) for n,parts in FEATURES.items() for p in parts.split()}
    for d in cast():
        if args.only and d.actor!=args.only: continue
        if args.group!="all" and d.large!=(args.group=="bosses"): continue
        for piece in rig(d)[0]:
            name=piece.mesh(d)
            row=rows[name]
            k=Kit(name,row["mat"])
            try:
                if variant(k,d,piece.name,sculpt):
                    changed.add(name)
                    targets.discard((d.motif,piece.name))
                assert 0 in k.fm,name+" missing primary material"
                k.fit(row["size"],row["pivot"],warn=float("inf"))
                assert max(max(abs(a) for a in v) for v in k.v)<290,name
            except Exception as exc:
                if not args.check: raise
                errors.append(f"{name}: {exc!r}")
                continue
            if args.check:
                print(f"Checked {name} {len(k.f)} faces")
                continue
            obj=k.finish(rays=12)
            if corrected_uv(obj,k.mats): changed.add(name)
            assert name not in parts and row["pivot"]=="Centre" and row["collision"]=="Off"
            assert obj.data.uv_layers and obj.data.color_attributes["Col"]
            assert max(abs(x-y) for x,y in zip(obj.dimensions,row["size"]))<.05,name
            assert all(len(face.vertices)==3 for face in obj.data.polygons),name
            assert 0 in {face.material_index for face in obj.data.polygons},name
            parts[name]=obj
            print(f"{name} {len(obj.data.polygons)} triangles, {len(k.mats)} slots",flush=True)
    if not args.only and args.group=="all": assert not targets,targets
    if args.check:
        for error in errors: print("FAILED "+error,flush=True)
        assert not errors, f"{len(errors)} invalid parts"
        return
    assert parts
    out.mkdir(exist_ok=True,parents=True)
    export_names=[n for n in parts if not args.polish or n in changed]
    label=("polish" if args.group=="all" else args.group+"_polish") if args.polish else args.group
    for name in export_names:
        export_fbx([parts[name]],str(out/(name+".fbx")))
    if not args.only:
        (BASE/"Saved"/f"aurora_{label}_pieces.txt").write_text("\n".join(export_names)+"\n",encoding="utf8")
    print(f"{len(export_names)} pieces exported, {sum(len(parts[n].data.polygons) for n in export_names)} triangles",flush=True)
    if args.sheet:
        render_cast(parts,str(SAVED/f"sea_{args.only or label}.png"),"GloamSeaBodies.inl")


if __name__=="__main__":
    main()
