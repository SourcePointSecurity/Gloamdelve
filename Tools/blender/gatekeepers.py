"""Articulated clockwork, shell and deep-sea creatures for the later descents.

blender -b --factory-startup --python-exit-code 1 -P Tools/blender/gatekeepers.py
Append -- --sheet /path/to/keepers.png to render the cast after export.
Append -- --no-export for previews, --only Kiln for an individual set.
Dimensions, names and bind poses are read from the game, in centimetres.
Pieces have centre pivots. +X looks forward, -Y is a creature's right.
"""
import argparse
import math
import os
import re
import sys

import bpy
from mathutils import Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from kit_common import (Kit, ROOT, T, RX, RY, RZ, SC, aim, curve, polar, read_mesh_list,
                        reset_scene, export_fbx, contact_sheet)

SRC = os.path.join(ROOT, "Source", "Gloamdelve")
SIDES = (-1, 1)


def lens(k, centre, r, light="Teal", rim="Brass", angle=0, slit=True):
    """Turned bezel, dark socket, luminous lens and slit. Front points along X."""
    frame = T(*centre) @ RZ(angle) @ RY(90)
    k.tube(r * 1.12, r * .53, (0, 0, -r * .31), seg=10, r2=r * 1.04, M=frame, mat=rim)
    k.tube(r * .9, r * .24, (0, 0, r * .10), seg=10, M=frame, mat="Ink")
    k.ball((1.4 * r, 1.46 * r, r * .76), (0, 0, r * .35), 10, 5, M=frame, mat=light)
    if slit:
        k.ball((1.23 * r, .38 * r, .30 * r), (0, 0, .64 * r), 7, 4, M=frame, mat="Ink")


def spur(k, path, width, mat, flat=1, seg=6):
    k.sweep(path, (width, width * .94, width * .61, width * .16), seg=seg, flat=flat, mat=mat, tip=True, ang=28)


def crest(k, x, y, z, length, mat, height=20):
    for s in SIDES:
        spur(k, [(x, s*y, z), (x-length*.33, s*(y+8), z+height*.74),
                 (x-length*.63, s*(y+10), z+height), (x-length*.88, s*(y+8), z+height)], 7, mat, .66)


def ribs(k, x0, x1, max_rad, count, mat, offset=0):
    """Interlocking armoured ribs over a spindle."""
    for i in range(count):
        u = (i+.5)/count
        r = max_rad * (.53+.47*math.sin(math.pi*u))
        x = x0+(x1-x0)*u
        span = .58*(x1-x0)/count
        k.lathe([(r*.7, -span), (r, -span*.35), (r, span*.58), (r*.66, span)],
                12, M=T(x,0,offset) @ RY(90), mat=mat, sh=.65+.28*u)


def rivets(k, n, r, z, mat="Brass", size=2.7):
    for i in range(n):
        k.rivet(polar(r,360*i/n,z), r=size, mat=mat)


def crystal(k, a, b, r, mat="Crystal", sides=5):
    L = (Vector(b) - Vector(a)).length
    k.lathe([(r*.77, 0), (r, L*.32), (r*.82, L*.76), (.18, L)],
            sides, M=aim(Vector(b)-Vector(a),a), mat=mat, ang=17)


def folded(k, line, thick, mat, M=None):
    """Quill, feather or fluke with a raised midrib and two flat, bevelled vanes."""
    mark = k.mark()
    k.plate(line, thick, c=min(thick*.31, 1.3), M=M, mat=mat, sh=1.04)
    a, b = line[0], line[len(line)//2]
    k.sweep([(a[0],a[1],thick*.33), (b[0],b[1],thick*.42)], (thick*.4, thick*.1), seg=4,
            M=M, mat=mat, sh=.66, ang=11)
    return mark


def cannon(k, long=False, ember=True, small=False):
    """Bored muzzle and flared trunnion housing."""
    mat = k.main
    k.lathe([(11,-55),(20,-51),(22,-44),(22,-28),(18,-23),(14,31),
             (18,34),(18,44),(16,47),(11,47),(11,16)], 12, M=RY(90), mat=mat)
    k.tube(11, 2, (0,0,17), M=RY(90), mat="Ink")
    k.tube(7, 2, (0,0,19), M=RY(90), mat="Amber" if ember else "Teal")
    for x,r in [(-36,24),(-19,20),(26,17),(42,19)]:
        k.ring(r,4,5,(0,0,x),14,M=RY(90),mat="Brass")
    for s in SIDES:
        k.tube(11,11,seg=8,M=T(-34,s*16,0) @ RX(-s*90),mat="Steel")
        if not small:
            k.ring(9,3,2,seg=8,M=T(-34,s*27,0) @ RX(-s*90),mat="Brass")
            k.sweep([(-26,s*9,18),(-19,s*10,23),(10,s*10,19),(26,s*7,11)],2.9,seg=6,mat="Amber" if ember else "Rust")
    if long:
        k.box((22,5,9), (9,0,16), c=1.5, mat="Brass")
        k.plate([(-22,12),(8,10),(-6,27),(-12,22)], 5, M=RX(90), mat="Rust", c=.75)
    if small:
        lens(k,(-8,0,18),8,"Amber",slit=False)


def vessel(k, ice):
    """Keel, lapstrake planks, side rails, copper ports and ram."""
    for i in range(4):
        s = .70 + i*.10
        k.plate([(68,0),(34,28),(0,34),(-40,30),(-61,20),(-61,-20),(-40,-30),(0,-34),(34,-28)],
                11, c=1.4, M=T(0,0,-14+i*8) @ SC(s,s,1), mat="Wood", sh=.69+i*.08)
    for s in SIDES:
        path = [(65,0,30),(38,s*26,23),(0,s*33,19),(-38,s*30,20),(-60,s*20,29)]
        k.sweep(path, 3.2, seg=6, mat="Ice" if ice else "Brass")
        for i in range(4):
            x,y = -40+i*24, 28-abs(i-1.5)*2
            k.tube(6,6,seg=8,M=T(x,s*y,6) @ RX(-90*s),mat="Brass")
            k.tube(4,7,seg=8,M=T(x,s*y,6) @ RX(-90*s),mat="Teal" if ice else "Amber")
        for i in range(3):
            x = -34+i*31
            if ice:
                crystal(k,(x,s*28,17),(x-13,s*32,37-i*4),6,"Ice")
            else:
                spur(k,[(x,s*24,10),(x,s*30,13),(x+7,s*39,17)],7,"Rust")
    k.sweep([(47,0,11),(62,0,22),(70,0,38),(65,0,47)],(8,7,4,1),seg=6,mat="Ice" if ice else "Rust",tip=True)
    if not ice:
        for s in SIDES:
            k.lathe([(7,0),(10,6),(8,22),(12,24),(12,28),(9,28),(9,17)],10,(-41,15*s,14),mat="Steel")
            k.tube(9,1,(-41,15*s,18),seg=10,mat="Amber")


def mask(k, style):
    pair = style in ("PageMask","Widow","RegentMask","OarMask","LanceHelm","SaintSkull","KingSkull")
    face = "Bone" if style not in ("RegentMask","TwinFace") else "Brass"
    pupil = {"Widow":"Teal","PageMask":"Crystal","RegentMask":"Amber","KingSkull":"Amber",
             "OarMask":"Teal","LanceHelm":"Amber","SaintSkull":"Teal","BrokerMask":"Amber","TwinFace":"Crystal"}[style]
    k.ball((67,76,72),(0,0,0),14,8,mat=face)
    if pair:
        for s in SIDES:
            r = 19 if style == "PageMask" else 12
            lens(k,(28,19*s,6),r,pupil,"Ink",s*23)
            k.sweep([(21,34*s,21),(34,20*s,21),(37,4*s,12)],(7,5,4),seg=5,mat=face)
    else:
        lens(k,(31,0,3),24,pupil,"Brass")
    if style == "Widow":
        for s in SIDES:
            lens(k,(19,33*s,-10),6,"Teal","Ink",s*47,False)
            lens(k,(11,36*s,3),6,"Teal","Ink",s*70,False)
            spur(k,[(2,21*s,23),(1,32*s,36),(-12,37*s,43),(-37,50*s,41)],8,"Kelp")
            spur(k,[(2,31*s,32),(12,42*s,41),(3,48*s,56)],5,"Kelp")
        k.ball((23,32,17),(26,0,-17),mat="Ink")
    elif style == "PageMask":
        crest(k,4,27,22,40,"Paper",28)
        spur(k,[(32,0,-1),(41,0,-8),(44,0,-18)],11,"Brass",.66)
        k.book((42,43,11),M=T(-4,0,30) @ RY(-13),mat="Leather")
    elif style == "RegentMask":
        for s in SIDES:
            k.sweep([(12,16*s,28),(11,23*s,43),(-9,33*s,48),(-14,42*s,58)],(4,4,3,2),seg=6,mat="Ink")
            k.ball(10,(-14,42*s,58),8,4,mat="Amber")
            spur(k,[(21,18*s,-12),(37,21*s,-20),(46,17*s,-24),(53,8*s,-18)],7,"Brass")
        k.ring(18,6,7,(0,0,34),6,mat="Brass")
    elif style == "KingSkull":
        k.sweep([(12,0,-7),(32,0,-9),(57,0,-18)],(24,22,16),seg=8,flat=1.25,mat="Bone")
        for s in SIDES:
            k.ball((4,8,9),(58,7*s,-15),7,4,mat="Ink")
            spur(k,[(-10,23*s,12),(-18,35*s,26),(-21,48*s,54),(-12,45*s,69)],10,"Bone")
            spur(k,[(-16,36*s,26),(-4,48*s,37),(3,51*s,56)],7,"Bone")
            spur(k,[(-17,44*s,42),(-30,50*s,53),(-36,56*s,66)],6,"Bone")
        k.ring(24,7,9,(2,0,30),10,mat="Brass")
    elif style == "SaintSkull":
        for i in range(-2,3):
            k.box((17,7,19),(23,i*8,-22),c=2,mat="Bone",sh=.66+abs(i)*.14)
            crystal(k,(-8,14*i,25),(-16,20*i,67-abs(i)*8),9,"Coral")
        k.plate([(-5,-8),(-7,4),(5,4)],4,M=T(34,0,-9) @ RY(90),mat="Ink")
    elif style == "BrokerMask":
        k.lathe([(20,0),(36,9),(34,29),(21,33),(16,53),(3,63)],10,(-8,0,16),mat="Ink")
        k.ring(36,5,5,(-8,0,30),12,mat="Brass")
        for s in SIDES:
            k.torus(11,2.8,(0,0,0),12,5,M=T(5,35*s,-20) @ RY(90),mat="Brass")
            k.ball(11,(5,35*s,-32),8,5,mat="Amber")
    elif style == "TwinFace":
        k.ball((15,56,47),(27,0,-6),12,6,mat="Ink")
        for i in range(7):
            a = (i-3)*.55
            crystal(k,(4,29*math.sin(a),27*math.cos(a)),(-11,57*math.sin(a),54*math.cos(a)),8,"Crystal" if i<3 else "Amber")
        k.plate([(-25,-7),(-38,0),(-25,7)],6,M=T(30,0,-8) @ RY(90),mat="Amber")
    else:
        cap = "Ice" if style=="OarMask" else "Steel"
        k.lathe([(40,0),(44,5),(39,11),(29,21),(9,28)],10,(0,0,20),mat=cap)
        if style=="OarMask":
            for s in SIDES:
                crystal(k,(-15,20*s,27),(-26,31*s,52),8,"Ice")
        else:
            k.plate([(-31,23),(-39,48),(-14,62),(26,57),(25,43),(5,35)],7,c=2,M=RX(90),mat="Rust")


def crowns(k, name):
    if name == "KilnWheel":
        k.gear(46,12,8,spokes=6,mat="Brass")
        k.tube(12,13,(0,0,-6),seg=8,mat="Steel")
        k.tube(7,15,(0,0,-7),seg=8,mat="Amber")
        rivets(k,6,35,4,"Rust",3.5)
    elif name in ("BrokerCoin","DecoyCoin"):
        k.tube(46,10,(0,0,-5),16,c=1.5)
        k.ring(46,5,13,seg=16,mat="Brass",c=1)
        k.ring(26,5,2,(0,0,5),12,mat="Ink")
        k.plate([(-16,0),(0,-19),(16,0),(0,19)],3,(0,0,6),c=.7,mat="Amber")
        k.ticks(34,16,(7,3,3),z=5.4,mat="Ink")
    elif name == "SaintHalo":
        k.torus(43,3.7,seg=28,mat="Coral")
        k.ring(37,2,4,seg=24,mat="Brass")
        for i in range(12):
            a = 30*i
            crystal(k,polar(34,a),polar(57 if i%3==0 else 49,a),4.4,"Bone")
            if i%3==0:
                k.ball(7,polar(44,a,2),7,4,mat="Teal")
    elif name in ("LoomRing","MiteCoil"):
        k.ring(46,6,8,seg=20,mat="Brass")
        k.torus(40,2,(0,0,3),seg=20,sides=5,mat="Teal")
        for i in range(8):
            k.box((14,6,13),(42,0,0),c=1,M=RZ(45*i),mat="Steel")
            k.box((10,4,3),(42,0,6),c=.6,M=RZ(45*i),mat="Teal")
        if name=="MiteCoil":
            k.tube(23,9,(0,0,-3),8,mat="Steel")
            k.ball((29,29,18),(0,0,3),8,5,mat="Teal")
    elif name=="PrisonChain":
        for i in range(18):
            k.torus(10,2.5,seg=12,sides=5,M=RZ(i*20) @ T(48,0,0) @ RY(48 if i%2 else -28) @ SC(.72,1.08,1))
            if i%3==0:
                k.box((14,12,9),(48,0,0),c=2,M=RZ(i*20),mat="Brass")
                k.rivet(polar(48,i*20,5),r=3,mat="Crystal")
    elif name=="PrisonBand":
        k.ring(42,5,7,seg=24,mat="Brass",c=1)
        k.ring(34,2,4,seg=18,mat="Crystal")
        for i in range(6):
            k.box((14,10,9),(39,0,0),c=1.6,M=RZ(60*i),mat="Steel")
            k.rivet(polar(39,60*i,5),r=3,mat="Crystal")
    elif name=="BellCrown":
        k.ring(40,7,7,seg=20,mat="Brass",c=1)
        for i in range(10):
            crystal(k,polar(36,36*i),polar(47,36*i,21 if i%2 else 33),7,"Glass" if i%2 else "Crystal")
    elif name=="TwinSun":
        k.ring(44,6,6,seg=24,mat="Brass",c=1)
        for i in range(12):
            a=i*30
            crystal(k,polar(40,a),polar(59,a+8,3 if i%2 else -3),5,"Amber" if i%3 else "Brass")
    elif name=="TwinMoon":
        k.ring(41,5,7,seg=24,mat="Glass")
        for i in range(8):
            k.ball((12,12,12),polar(41,i*45),8,5,mat="Crystal" if i%2 else "Ink")
            k.ring(8,2,3,polar(41,i*45),seg=10,mat="Brass")
    elif name=="AuroraSky":
        for i in range(3):
            k.torus(28+i*8,1.6,seg=24,sides=5,mat="Glass",M=RY(i*10-10))
        for i in range(8):
            a = i*45
            base = 4*math.cos(math.radians(a))
            k.ball(9,polar(44,a,base),8,5,mat="Teal" if i%2 else "Crystal")
            crystal(k,polar(44,a,base+1),polar(44,a,base+13),3,"Glass")
    else:
        raise KeyError(name)


def flight(k, name):
    # Wings and fins are made on the right. The game mirrors their bind frame.
    if name in ("PageWing","PageTip","KiteWing"):
        outer = name=="PageTip"
        sheets = 3 if name=="KiteWing" else 5
        for i in range(sheets):
            t=i/(sheets-1)
            length = 87 - abs(t-.72)*30
            M = T(28-47*t,0,7-6*t) @ RZ(-24*t + (0 if outer else 12)) @ RX(12*t)
            folded(k,[(0,0),(16,-17),(9,-length*.84),(-3,-length),(-13,-length*.71),(-15,-19)],
                   4,"Paper",M)
            for line in range(2):
                k.box((9+line*2,2,1),(-1,-length+23+line*6,2.26),c=.2,M=M,mat="Ink")
        k.sweep([(-14,-4,6),(22,-7,11),(36,-42,6),(32,-70,0)],(5,4,3,1),seg=5,mat="Brass")
    elif name=="PageTail":
        for i in range(-2,3):
            folded(k,[(0,0),(-24,-14),(-63,-11),(-91,0),(-71,11),(-23,14)],5,"Paper",
                   T(0,-i*7,abs(i)*3) @ RZ(14*i))
            k.rivet((-15,i*9,7),r=3,mat="Brass")
    elif name in ("RegentWing","RegentVeil","DroneWing"):
        mat = "Kelp" if name=="DroneWing" else "Amber"
        edge = "Moss" if name=="DroneWing" else "Brass"
        outline = [(1,0),(17,-14),(22,-46),(19,-79),(8,-94),(-7,-88),(-17,-64),(-24,-43),(-17,-19)]
        k.plate(outline,4,c=.8,M=RZ(-15),mat=mat)
        k.sweep([(x,y,0) for x,y in outline+[outline[0]]],2.6,seg=6,M=RZ(-15),mat=edge)
        for j in range(3):
            for i in range(2 if j<2 else 1):
                k.ring(12,2.5,5,(i*20-10+(j%2)*6,-26-21*j,0),6,M=RZ(-15),mat=edge)
        k.sweep([(0,0,3),(11,-22,3),(14,-52,3),(9,-85,3)],(4,3,2,1),seg=5,M=RZ(-15),mat=edge)
    elif name in ("MireFin","AuroraWing"):
        line = [(27,0),(32,-39),(17,-72),(-6,-84),(-18,-57),(-46,-71),(-29,-17),(-18,-5)]
        k.plate(line,7,c=1.4,mat="Teal" if name=="AuroraWing" else "Moss")
        for i,(x,y) in enumerate(line[1:6]):
            k.sweep([(6-i*7,-6,2),(x*.63+9,y*.55,8),(x,y,1)],(4,2.7,.6),6,
                    mat="Glass" if name=="AuroraWing" else "Kelp")
        for i in range(4):
            k.ball((8-i,9-i,4),(-12+i*9,-19-7*i,5),7,4,mat="Crystal" if name=="AuroraWing" else "Teal")
    elif name=="AuroraTail":
        for s in SIDES:
            frame = SC(1,s,1) @ RY(7)
            folded(k,[(24,2),(17,29),(-5,52),(-32,63),(-58,55),(-31,41),(-38,21),(-23,0)],
                   8,"Crystal",frame)
            for i in range(3):
                k.sweep([(20,3,0),(-4,16+9*i,6),(-31,20+15*i,5)],(4,3,1),
                        5,mat="Glass",M=frame)
        k.ball((51,24,22),(9,0,0),10,6,mat="Starstone")
    elif name=="NeedleWing":
        for i in range(7):
            x,y = -9-13*i,-79+5*i
            crystal(k,(23-i*7,-1,0),(x,y,6-5*i),12,"Ice" if i%3 else "Crystal",5)
        k.sweep([(20,0,0),(22,-22,7),(5,-39,5),(-26,-45,0),(-66,-42,-10)],
                (13,12,8,6,2),seg=6,mat="Glass")
    elif name=="NeedleTail":
        for i in range(-2,3):
            crystal(k,(12,i*4,0),(-75+abs(i)*10,i*12,14-abs(i)*7),9,"Glass" if i%2 else "Ice")
    else:
        raise KeyError(name)


def sculpt(k, name):
    if name in ("PageMask","Widow","RegentMask","OarMask","LanceHelm","SaintSkull","KingSkull","BrokerMask","TwinFace"):
        mask(k,name)
    elif name in ("KilnWheel","BrokerCoin","DecoyCoin","SaintHalo","LoomRing","MiteCoil","PrisonChain",
                  "PrisonBand","BellCrown","TwinSun","TwinMoon","AuroraSky"):
        crowns(k,name)
    elif name.endswith(("Wing","Fin","Tip","Veil")) or name in ("PageTail","AuroraTail","NeedleTail"):
        flight(k,name)
    elif name in ("KilnGun","AdmiralCannon","Gun"):
        cannon(k,long=name=="AdmiralCannon",small=name=="Gun")
    elif name in ("Ferry","Admiral"):
        vessel(k,name=="Ferry")
    elif name=="Kiln":
        k.lathe([(25,-37),(40,-22),(41,19),(31,33),(18,39)],16)
        k.ring(42,7,7,(0,0,-19),16,c=1,mat="Steel")
        k.ring(41,7,7,(0,0,17),16,c=1,mat="Brass")
        rivets(k,12,36,21)
        for s in SIDES:
            k.lathe([(9,0),(9,21),(12,28),(12,35),(7,35),(7,20)],10,(-21,s*17,23),mat="Steel")
            k.tube(7,1,(-21,s*17,44),10,mat="Amber")
            k.sweep([(19,s*34,16),(8,s*45,7),(-18,s*44,10),(-27,s*18,30)],4,mat="Brass")
        lens(k,(41,0,0),18,"Amber","Steel",slit=False)
        for i in range(-2,3):
            k.box((6,3,22),(53,i*5,-1),c=.8,mat="Rust")
    elif name=="KilnHelm":
        k.lathe([(19,-26),(32,-13),(36,13),(29,26),(21,31)],14,mat="Steel")
        k.ring(42,14,6,(0,0,13),14,c=1,mat="Brass")
        k.ring(32,6,5,(0,0,-9),14,mat="Rust")
        for s in SIDES:
            lens(k,(31,s*13,2),9,"Amber","Ink",s*18,False)
            k.sweep([(-8,27*s,26),(-23,36*s,35),(-29,27*s,46)],(5,3,.8),6,mat="Amber")
        k.tube(11,11,(0,0,26),8,mat="Brass")
        k.torus(9,2.5,M=T(0,0,43) @ RX(90),seg=12,mat="Brass")
        k.sweep([(43,0,13),(42,0,-16),(33,0,-27)],(4,5,8),seg=6,mat="Steel")
    elif name=="Orchard":
        k.ball((104,83,73),(-6,0,0),14,8)
        for s in SIDES:
            for i in range(4):
                x=-34+i*19
                y=41-abs(i-1.5)*6
                k.ball((25,21,42),(x,s*y,3),8,6,mat="Kelp")
                spur(k,[(x,y*s,10),(x-7,(y+5)*s,23),(x-15,(y+9)*s,27)],6,"Moss")
                k.ball(8,(x,(y+10)*s,8),8,4,mat="Teal")
        k.lathe([(16,0),(26,16),(16,25)],10,(-16,0,14),mat="Coral")
    elif name=="WidowFang":
        spur(k,[(-40,0,24),(-12,-5,11),(17,-9,9),(27,-5,-9),(27,3,-21),(20,9,-29)],12,"Kelp",.82)
        for i in range(3):
            spur(k,[(-16+i*13,1,12),(-10+i*13,8,5),(-7+i*13,6,-2)],4.7,"Bone")
        k.ball(17,(-31,-4,19),8,5,mat="Coral")
    elif name=="Pollen":
        for i in range(8):
            folded(k,[(0,0),(15,-15),(36,-11),(49,0),(37,11),(14,13)],6,"Coral",
                   RZ(i*45) @ RY(-25 if i%2 else -12))
            k.ball(10,polar(16,i*45,11),8,4,mat="Amber")
        k.ball((29,29,31),(0,0,11),10,6,mat="Kelp")
        k.ring(12,4,5,(0,0,25),10,mat="Teal")
    elif name=="FerryPilot":
        k.lathe([(35,-43),(28,-27),(23,3),(34,18),(31,35),(19,49),(5,54)],12)
        k.ball((29,48,56),(18,0,18),10,8,mat="Ink")
        k.torus(26,4,seg=12,M=T(27,0,17) @ RY(90),mat="Glass")
        for s in SIDES:
            k.ball((7,7,16),(32,10*s,22),7,4,mat="Teal")
            for i in range(3):
                crystal(k,(-6+i*7,(24-i*3)*s,-4),(-16+i*14,(40-i*4)*s,-44),6,"Glass")
        k.sweep([(15,-26,0),(30,0,-22),(15,26,0)],4,mat="Brass")
    elif name=="FerryOar":
        k.sweep([(-42,0,0),(29,0,0),(51,0,0)],(3,4,5),seg=8,mat="Steel")
        k.plate([(-54,-8),(-45,-12),(-16,-7),(-6,0),(-16,7),(-45,12),(-54,8)],6,c=1.4,mat="Ice")
        for i in range(3):
            k.tube(6,4,M=T(-12+i*23,0,0) @ RY(90),mat="Brass",seg=8)
        k.sweep([(-51,0,3),(-40,0,5),(-12,0,3)],(2,2,.5),seg=5,mat="Teal")
    elif name=="FerryChain":
        for i in range(4):
            k.torus(9,2.8,seg=10,sides=5,M=T(0,0,36-i*15) @ RZ(90*i) @ RX(90),mat="Steel")
        crystal(k,(0,0,-15),(0,0,-46),10,"Teal")
    elif name=="FerryWake":
        for i in range(-2,3):
            k.sweep([(30,i*3,0),(4,i*11,7),(-31+abs(i)*4,i*15,13),(-44+abs(i)*7,i*18,22)],
                    (10,7,5,.45),seg=6,mat="Glass" if i%2 else "Teal",tip=True)
    elif name in ("Broker","Decoy"):
        k.lathe([(7,-48),(17,-33),(23,-9),(35,7),(38,22),(23,34),(16,37)],14,mat="Brass")
        k.ring(37,5,7,(0,0,8),14,mat="Steel")
        k.ring(26,7,5,(0,0,-6),14,mat="Ink")
        for i in range(8):
            k.sweep([polar(32,i*45,6),polar(33,i*45,-8),polar(8,i*45,-45)],(4,3,1.7),seg=5,mat="Brass")
            k.ball(9,polar(33,i*45,-8),7,4,mat="Amber" if i%2 else "Ink")
        if name=="Decoy":
            lens(k,(36,0,15),18,"Amber")
        else:
            k.plate([(6,-10),(17,0),(6,10),(-8,0)],4,M=T(35,0,7) @ RY(90),mat="Amber")
    elif name=="BrokerScales":
        k.sweep([(0,44,11),(0,10,26),(0,-28,22),(0,-48,12)],(4,6,4,3),mat="Brass")
        k.ball(17,(0,39,12),10,5,mat="Steel")
        for i in range(3):
            k.sweep([(0,-27,22),Vector(polar(22,120*i,-15))+Vector((0,-27,0))],1.4,5,mat="Brass")
        k.lathe([(9,-28),(19,-24),(25,-16),(25,-13),(21,-13),(10,-20)],12,(0,-27,0))
        k.ball((31,31,28),(0,-27,-8),10,6,mat="Amber")
    elif name=="Saint":
        k.lathe([(7,-53),(26,-23),(24,5),(33,33),(18,44)],14,mat="Ink")
        for i in range(10):
            a=i*36
            k.sweep([polar(24,a,36),polar(34,a,14),polar(25,a,-13),polar(15,a,-44)],(10,9,6,2),seg=6,mat="Bone",flat=.73)
            crystal(k,polar(24,a,18),polar(38,a,49 if i%2 else 38),5,"Coral")
        k.ring(32,12,6,(0,0,28),16,mat="Brass")
        k.sweep([(21,-23,23),(39,0,2),(21,23,23)],3,mat="Brass")
        crystal(k,(38,0,7),(35,0,-23),7,"Teal")
    elif name=="SaintHand":
        k.sweep([(-5,0,48),(-3,0,25),(2,0,10),(2,0,-7)],(8,6,12,11),mat="Bone")
        k.ring(15,6,9,(-1,0,17),10,mat="Brass")
        for i in range(4):
            y=6*(i-1.5)
            spur(k,[(4,y,-5),(4+i,y*1.4,-17),(12+i,y*1.3,-30),(17,y,-31)],4,"Bone")
        k.ball(13,(12,0,-9),8,5,mat="Teal")
    elif name=="Loom":
        k.lathe([(16,-27),(32,-17),(42,-4),(43,9),(32,22),(20,27)],16)
        for i in range(10):
            a=i*36
            k.sweep([polar(16,a,23),polar(33,a,21),polar(44,a,10),polar(44,a,-8),polar(23,a,-24)],
                    (3,5,4,3,2),seg=6,mat="Brass")
            k.ball(8,polar(42,a+18,-4),7,4,mat="Teal")
        k.ring(43,6,5,(0,0,5),16,mat="Steel")
    elif name in ("LoomEye","PrisonEye","BellFace"):
        k.ball((46,69,69),(-7,0,0),12,7,mat="Ink")
        lens(k,(8,0,0),31,k.main,"Brass")
        for i in range(6):
            a=math.pi*i/3
            k.ball(8,(22,31*math.sin(a),31*math.cos(a)),7,4,mat="Steel")
    elif name=="LoomCoil":
        k.lathe([(6,-42),(14,-38),(14,-31),(9,-29),(9,20),(15,24),(15,30),(6,35),(5,51)],10)
        for i in range(6):
            k.torus(11,2.4,(0,0,-25+i*8),10,4,mat="Teal" if i%2 else "Brass")
        crystal(k,(0,0,-36),(0,0,-61),9,"Teal")

    elif name in ("Page","Kite"):
        if name=="Page":
            k.ball((84,53,64),(0,0,0),12,7,mat="Ink")
            for i in range(3):
                k.book((76-i*7,48-i*4,11),M=T(-9,0,13*i-4) @ RZ(8-9*i),mat="Cloth" if i%2 else "Leather")
            for i in range(-2,3):
                folded(k,[(6,0),(-19,-9),(-47,0),(-18,9)],5,"Paper",T(37,i*9,-21) @ RY(-24) @ RZ(-9*i))
        else:
            k.plate([(-47,0),(-16,-25),(26,-21),(51,0),(26,21),(-16,25)],13,c=3,mat="Paper")
            k.sweep([(-47,0,0),(-5,0,19),(37,0,9),(51,0,0)],(3,7,4,1),6,mat="Ink")
            for s in SIDES:
                k.rivet((14,12*s,6),r=5,mat="Brass")
            lens(k,(24,0,10),10,"Teal","Ink",slit=False)
    elif name in ("Regent","Drone"):
        k.ball((102,47,54),(0,0,0),12,7,mat=k.main)
        ribs(k,-47,20,26,5,"Brass" if name=="Regent" else "Kelp")
        for i in range(3):
            k.torus(23-abs(i-1)*3,2.6,M=T(-30+i*15,0,0) @ RY(90),seg=12,sides=5,mat="Amber" if name=="Regent" else "Teal")
        if name=="Regent":
            for s in SIDES:
                for i in range(3):
                    spur(k,[(13-i*11,17*s,3),(14-i*11,28*s,-6),(28-i*11,33*s,-21)],4,"Brass")
        else:
            spur(k,[(-27,0,1),(-50,0,-4),(-62,0,-21)],9,"Bone")
            for s in SIDES:
                lens(k,(41,s*11,5),8,"Amber","Ink",s*28,False)
    elif name=="RegentSting":
        spur(k,[(39,0,15),(14,0,12),(-9,0,6),(-30,0,-11),(-34,0,-29)],17,"Bone")
        k.ring(22,10,9,M=T(19,0,14) @ RY(80),seg=10,mat="Brass")
        k.ring(17,8,5,M=T(-2,0,8) @ RY(70),seg=10,mat="Amber")
    elif name=="Prison":
        k.ball((84,84,84),(0,0,0),12,8,mat="Starstone")
        for i in range(8):
            a=45*i
            k.sweep([polar(5,a,-39),polar(34,a,-28),polar(44,a),polar(34,a,28),polar(5,a,39)],
                    (3,5,4,4,3),seg=5,mat="Steel")
            for s in SIDES:
                crystal(k,polar(34,a+22,15*s),polar(42,a+22,31*s),6,"Crystal")
        k.ring(44,7,7,(0,0,0),16,mat="Brass")
        for s in SIDES:
            crystal(k,(0,0,32*s),(0,0,57*s),13,"Crystal")
    elif name=="Mire":
        k.ball((120,82,72),(-4,0,0),16,8)
        k.ball((61,69,29),(30,0,-12),12,6,mat="Ink")
        for s in SIDES:
            k.ball((38,29,37),(25,s*22,17),10,6,mat="Moss")
            lens(k,(40,s*22,20),11,"Amber","Ink",s*28)
            for i in range(5):
                x=-41+12*i
                k.ball(9+2*(i%2),(x,s*(27+i*2),11),7,4,mat="Teal" if i%2 else "Moss")
            k.sweep([(38,s*26,-3),(49,s*19,1),(57,0,1)],5,mat="Moss")
        for i in range(-4,5):
            x=57-abs(i)*2
            y=i*5.5
            spur(k,[(x,y,1),(x+3,y,-3),(x+2,y,-9-(i%2)*4)],3,"Bone")
    elif name in ("MireJaw","LeechJaw","AuroraJaw"):
        k.plate([(-31,-31),(0,-42),(23,-34),(39,-14),(39,14),(23,34),(0,42),(-31,31)],11,c=2,mat=k.main)
        k.ball((54,62,13),(3,0,5),10,5,mat="Ink")
        for i in range(9):
            a=21*(i-4)
            x,y,_=polar(34,a)
            if name=="AuroraJaw":
                k.sweep([(x,y,3),(x-3,y,12),(x-6,y,17)],(4,3,1),seg=5,mat="Glass")
            else:
                spur(k,[(x,y,3),(x,y,12),(x-3,y,16+(i%2)*4)],4,"Bone")
    elif name=="MireLure":
        k.sweep([(-27,0,-48),(-32,0,-16),(-24,0,9),(-5,0,22),(18,0,20),(27,0,4)],
                (5,4,3,2.3),seg=6,mat="Kelp")
        k.ball((26,26,32),(27,0,-10),12,7,mat="Teal")
        k.ring(13,7,7,(27,0,1),10,mat="Brass")
        k.ball(13,(34,0,-14),8,5,mat="Amber")
    elif name=="MireTail":
        k.sweep([(44,0,0),(23,0,3),(11,0,12),(-31,0,8)],(19,14,9,2),seg=7,mat="Kelp")
        for s in SIDES:
            folded(k,[(7,12),(-8,29),(-38,43),(-28,20),(-39,7),(-21,0)],8,"Teal",RX(90*s))
    elif name=="Ribs":
        k.ball((94,48,48),(0,0,0),12,6,mat="Ink")
        ribs(k,-47,48,13,10,"Bone",25)
        for i in range(6):
            x=-36+i*14
            for s in SIDES:
                y=26-abs(i-2.5)*1.7
                path=[(x,0,30),(x+5,s*y*.81,18),(x+4,s*y,3),(x,s*(y-2),-12),(x-5,s*(y-18),-27)]
                k.sweep(path,(7,6,5,4,2),seg=6,mat="Bone")
            if i%2==0:
                spur(k,[(x,0,27),(x-7,0,37),(x-12,0,44)],6,"Bone")
        for s in SIDES:
            k.ball((25,9,11),(31,21*s,7),8,5,mat="Amber")
    elif name=="KingTusk":
        k.ball((47,53,24),(-14,0,-11),10,6,mat="Bone")
        for s in SIDES:
            spur(k,[(-8,16*s,-11),(21,22*s,-13),(39,34*s,-3),(43,42*s,11),(34,47*s,26)],11,"Bone")
            k.ring(13,6,7,M=T(14,21*s,-12) @ RZ(s*25) @ RY(90),seg=10,mat="Brass")
    elif name=="KingTail":
        k.sweep([(46,0,9),(17,0,-5),(-28,0,-11),(-47,0,11)],(6,4,3,1),seg=6,mat="Ink")
        for i in range(6):
            k.ball((18,15,16),(42-i*14,0,9-4*i),8,5,mat="Bone")
        spur(k,[(-25,0,-10),(-44,0,4),(-48,0,24)],11,"Bone")
    elif name=="Bell":
        k.lathe([(37,-46),(43,-45),(45,-40),(38,-32),(32,6),(30,27),(22,38),(12,43),(4,45)],18)
        for z,r in [(-34,41),(-26,36),(18,33),(31,29)]:
            k.ring(r,6,4,(0,0,z),18,mat="Steel")
        for i in range(10):
            a=i*36
            k.sweep([polar(27,a,30),polar(32,a,13),polar(35,a,-23)],(2,3,2),seg=5,mat="Brass")
            crystal(k,polar(32,a+18,-22),polar(34,a+18,11),5,"Crystal")
        k.ball((31,31,31),(0,0,-44),10,6,mat="Steel")
    elif name=="BellVoice":
        k.lathe([(3,-49),(12,-44),(12,-38),(8,-33),(8,10),(6,19),(3,23),(3,47)],10)
        k.ring(10,5,5,(0,0,7),10,mat="Glass")
        k.torus(9,3,seg=10,sides=5,M=T(0,0,44) @ RX(90),mat="Brass")
        crystal(k,(0,0,-42),(0,0,-61),7)
    elif name=="Needle":
        k.ball((104,57,56),(-3,0,0),12,7,mat="Ice")
        k.sweep([(21,0,-12),(42,0,4),(39,0,22),(24,0,39),(32,0,58)],(19,17,12,9,12),seg=8,mat="Crystal")
        for s in SIDES:
            for i in range(3):
                crystal(k,(23-i*9,10*s,16),(-11-i*17,21*s,24-i*8),9,"Glass")
    elif name=="NeedleMask":
        k.ball((55,38,37),(-13,0,1),12,7,mat="Ice")
        crest(k,-15,8,11,28,"Glass",15)
        for s in SIDES:
            lens(k,(-1,s*15,6),7,"Teal","Ink",s*46)
        crystal(k,(2,0,-3),(85,0,-16),11,"Glass")
        crystal(k,(2,0,1),(68,0,-9),6,"Crystal")
    elif name=="AdmiralHat":
        k.ball((59,65,53),(4,0,-14),12,7,mat="Rust")
        for s in SIDES:
            lens(k,(32,s*14,-10),10,"Amber","Ink",s*24)
            spur(k,[(12,17*s,-24),(14,27*s,-31),(23,39*s,-25),(31,42*s,-14)],8,"Steel")
        k.plate([(49,0),(-17,-52),(-42,-27),(-42,27),(-17,52)],11,(0,0,7),c=2.7,mat="Brass")
        k.lathe([(37,0),(34,13),(23,25),(13,29)],12,(-5,0,10),mat="Ink")
        k.ring(34,5,6,(-5,0,23),12,mat="Rust")
        k.torus(11,3,M=T(26,0,27) @ RY(90),seg=12,mat="Brass")
        k.sweep([(-5,-21,18),(-20,-32,37),(-43,-34,43),(-61,-37,38)],(4,8,5,.7),seg=6,flat=.6,mat="Rust")
    elif name=="AdmiralRudder":
        k.plate([(20,29),(-5,41),(-36,36),(-29,3),(-39,-31),(-8,-39),(14,-26)],15,c=2,mat="Wood",M=RX(90))
        k.tube(7,85,(13,0,-39),8,mat="Steel")
        for z in [-22,15]:
            k.box((48,20,6),(-9,0,z),c=1.7,mat="Brass")
            for s in SIDES:
                k.rivet((-22,10*s,z),(0,s,0),r=3,mat="Rust")
    elif name=="Twin":
        k.lathe([(4,-51),(23,-28),(22,-11),(35,12),(30,30),(11,49)],12,mat="Steel")
        for i in range(10):
            a=36*i
            k.sweep([polar(9,a,44),polar(29,a+18,29),polar(36,a+26,15),polar(18,a+42,-25),polar(7,a+55,-50)],
                    (7,10,7,6,1),seg=5,mat="Ink" if i%2 else "Brass")
            k.ball(9,polar(36,a+26,16),8,4,mat="Crystal" if i<5 else "Amber")
        k.ring(25,7,8,(0,0,-23),12,mat="Steel")
    elif name=="Aurora":
        k.sweep([(-87,0,3),(-62,0,3),(-35,0,2),(0,0,0),(31,0,0),(57,0,4),(73,0,1),(81,0,-3)],
                (14,19,29,36,39,35,26,14),seg=14,mat="Starstone")
        for s in SIDES:
            lens(k,(57,27*s,6),10,"Teal","Glass",s*51)
            for i in range(10):
                x=-59+i*11
                y=15+17*math.sin(i*.24)
                k.ball(5+i%3,(x,s*y,11+7*math.sin(i*.9)),7,4,mat="Teal")
            k.sweep([(77,0,0),(70,s*22,-6),(55,s*30,-11),(17,s*31,-18),(-47,s*16,-10)],
                    (4,3,3,4,1),6,mat="Glass")
            for i in range(4):
                crystal(k,(20-i*17,9*s,23),(-1-i*21,13*s,43-4*i),8,"Crystal" if i%2 else "Glass")
        k.ball((73,63,22),(35,0,-21),12,6,mat="Ink")
    elif name=="Gunner":
        k.lathe([(18,-34),(31,-26),(37,13),(25,26)],10,mat="Steel")
        k.ring(36,6,5,(0,0,-8),12,mat="Brass")
        for i in range(6):
            k.tube(7,39,polar(33,i*60,-19),seg=7,mat="Rust")
            k.tube(5,6,polar(33,i*60,19),seg=7,mat="Amber")
    elif name in ("Oarsman","Lancer"):
        k.lathe([(32,-39),(22,-17),(24,1),(34,20),(27,28),(13,36)],10)
        for s in SIDES:
            k.sweep([(16,22*s,17),(4,36*s,18),(6,46*s,1),(13,44*s,-19)],(11,12,8,7),seg=6)
            k.ball(19,(14,s*43,-19),8,5,mat="Steel")
            if name=="Oarsman":
                crystal(k,(-9,28*s,8),(-23,39*s,34),11,"Glass")
            else:
                spur(k,[(9,26*s,17),(-12,38*s,33),(-23,45*s,41)],9,"Bone")
        k.ring(26,6,8,(0,0,-13),10,mat="Brass")
        k.sweep([(15,-26,22),(29,0,2),(15,26,22)],4,seg=6,mat="Brass")
    elif name=="Oar":
        k.tube(4,93,(0,0,-46),8,mat="Wood")
        k.plate([(-12,-65),(-14,-25),(0,-12),(14,-25),(11,-65)],6,c=1.3,M=RX(90),mat="Ice")
        k.tube(7,7,(0,0,38),8,mat="Brass")
        k.ring(9,6,7,(0,0,-22),8,mat="Brass")
    elif name=="Mite":
        k.ball((73,61,54),(0,0,-4),10,6)
        lens(k,(32,0,0),14,"Teal","Brass",slit=False)
        crest(k,6,17,7,29,"Brass",16)
        for s in SIDES:
            k.ball(12,(-18,28*s,21),8,4,mat="Teal")
    elif name=="Lance":
        k.tube(4,98,seg=8,M=T(-59,0,0) @ RY(90),mat="Bone")
        crystal(k,(31,0,0),(68,0,0),11,"Steel")
        k.tube(9,6,seg=8,M=T(31,0,0) @ RY(90),mat="Brass")
        k.plate([(28,2),(28,-13),(2,-22),(6,-13),(-3,-7)],3,M=RX(90),mat="Rust")
    elif name=="Leech":
        k.ball((107,47,48),(0,0,0),12,6)
        ribs(k,-46,28,26,5,"Silt")
        for s in SIDES:
            lens(k,(39,13*s,8),7,"Amber","Ink",s*27,False)
            for i in range(3):
                k.ball(7,(-18+i*17,s*23,7),7,4,mat="Rust")
    elif name=="LeechTail":
        k.sweep([(34,0,0),(15,0,-4),(-9,0,-11),(-22,0,-5),(-28,0,14)],
                (17,15,10,6,3),seg=8,mat="Rust")
        k.ball(15,(-27,0,16),8,5,mat="Amber")
    else:
        raise KeyError(name)


def render_cast(parts, destination, poses="GloamGateBodies.cpp"):
    """Read the game bind poses and put each model together, including existing leg pieces."""
    def place(piece, transform):
        copy = piece.copy()
        copy.matrix_world = transform
        bpy.context.scene.collection.objects.link(copy)
        copies.append(copy)

    def leg_piece(name):
        from kit_common import preview_material
        if name not in old:
            path=os.path.join(ROOT,"Art","Export",name+".fbx")
            bpy.ops.import_scene.fbx(filepath=path)
            obj=next(obj for obj in bpy.context.selected_objects if obj.type=="MESH")
            for i,mat in enumerate(obj.data.materials):
                obj.data.materials[i]=preview_material(mat.name.split(".")[0])
            old[name]=obj
        return old[name]

    bodies,old=[],{}
    with open(os.path.join(SRC,"Foes",poses),encoding="utf-8") as handle:
        actors=re.split(r"void AGloam(\w+)::BuildBody\(\)",handle.read())[1:]
    for actor,block in zip(actors[::2],actors[1::2]):
        copies=[]
        points={}
        for row in re.findall(r"Body\.Part\((.*)\);",block):
            stem,mesh=re.findall(r'TEXT\("(\w+)"\)',row)[:2]
            if mesh not in parts:
                continue
            vec=[list(map(float,v.split(","))) for v in re.findall(r"FVector\(([-\d., ]+)\)",row)]
            pos,seat=vec[1:] or [(0,0,0),(0,0,0)]
            p=re.search(r"(?:true|false), ([-\d.]+)f",row)
            pitch=float(p.group(1)) if p else 0
            for side in ([1,-1] if "true" in row else [1]):
                parent=points.get(("Wing",side),T()) if stem=="WingTip" else T()
                points[stem,side]=parent @ T(pos[0],-side*pos[1],pos[2]) @ RY(-pitch)
                place(parts[mesh],points[stem,side] @ SC(1,side,1) @ T(seat[0],-seat[1],seat[2]))
        if not copies:
            continue
        legs=re.search(r"Body.Legs\((.*)\);",block)
        if legs:
            count,spread,across,hip,upper,top,lower,bottom=legs.group(1).replace('TEXT("','').replace('")','').split(", ")
            count=int(count)
            spread,across,hip,top,bottom=[float(n.strip("f")) for n in (spread,across,hip,top,bottom)]
            height=float(re.search(r"Row.Speed, ([-\d.]+)f",block).group(1))
            many=count>=4
            thigh=hip*(.67 if many else .52)
            shin=hip*(.65 if many else .54)
            for i in range(count):
                side=1 if i%2 else -1
                along=1-2*(i//2)/(count/2-1) if many else 0
                yaw=side*(90-38*along) if many else 0
                joint=T(spread*along,-across*side,hip-height) @ RZ(-yaw) @ RY(-56 if many else -20)
                place(leg_piece(upper),joint @ SC(1,side,1) @ SC(thigh/top))
                knee=joint @ T(0,0,-thigh) @ RY(69 if many else 39)
                place(leg_piece(lower),knee @ SC(1,side,1) @ SC(shin/bottom))
        label=re.sub(r"(?<!^)(?=[A-Z])"," ",actor)
        bodies.append((label,copies))
    bpy.context.view_layer.update()
    contact_sheet(bodies,os.path.abspath(destination),yaw=-37,pitch=31,columns=min(6,len(bodies)),cell=338,samples=12)


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--sheet")
    parser.add_argument("--only",default="")
    parser.add_argument("--no-export",action="store_true")
    args=parser.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])
    reset_scene()
    rows=read_mesh_list(os.path.join(SRC,"GloamMeshListGatekeepers.inl"))
    out=os.path.join(ROOT,"Art","Export")
    os.makedirs(out,exist_ok=True)
    parts={}
    for row in rows:
        mesh=row["name"]
        if mesh.startswith("SM_GK_Token") or not mesh.startswith("SM_GK_"+args.only):
            continue
        k=Kit(mesh,row["mat"])
        sculpt(k,mesh[6:])
        # Each drawing uses its own local units. Calibrate to the physical bind dimensions.
        k.fit(row["size"],row["pivot"],warn=float("inf"))
        obj=k.finish(rays=10)
        assert mesh not in parts and row["pivot"]=="Centre" and row["collision"]=="Off"
        assert obj.data.uv_layers and obj.data.color_attributes["Col"]
        assert max(abs(x-y) for x,y in zip(obj.dimensions,row["size"]))<.05, mesh
        assert all(len(face.vertices)==3 for face in obj.data.polygons),mesh
        assert 0 in {face.material_index for face in obj.data.polygons},mesh
        print(f"{mesh} {len(obj.data.polygons)} triangles, {len(k.mats)} slots")
        parts[mesh]=obj
    assert parts, "No gatekeeper pieces found"
    if not args.no_export:
        for mesh,obj in parts.items():
            export_fbx([obj],os.path.join(out,mesh+".fbx"))
    print(f"{len(parts)} pieces, {sum(len(o.data.polygons) for o in parts.values())} triangles")
    if args.sheet:
        render_cast(parts,args.sheet)


if __name__=="__main__":
    main()
