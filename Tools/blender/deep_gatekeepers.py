"""Articulated keepers, rival gate bosses and ordinary foes of the deep routes.
python Tools/blender_gate.py -- --python-exit-code 1 -P Tools/blender/deep_gatekeepers.py -- --sheet Saved/Gatekeepers/deep_cast.png

One centre-pivot mesh per animated joint set. All lengths, bind transforms and material slots
come from the game. The artwork uses +X forward and -Y for the creature's right wing.
"""
import argparse
import math
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gatekeepers import (T, RX, RY, RZ, SC, SRC, ROOT, SIDES, Kit, crystal, lens, spur, ribs,
                         folded, polar, rivets, crest, reset_scene, render_cast, export_fbx,
                         read_mesh_list)


def fire(name):
    if name in ("Bear", "Bellows", "Acolyte", "Wasp", "Hound", "Guard", "Moth", "Drill",
                "Eel", "Empress", "Judge", "Mantis", "Crab", "Scorpion", "Diver", "Skater"):
        return "Teal"
    return "Amber"


def plate_mail(k, row, mantle, band="Brass"):
    """Segmented shoulder armour over a narrow support."""
    k.tube(19, 65, (0,0,-38), 10, r2=23, mat="Ink")
    for i in range(row):
        z = -31 + i * (54/(row-1))
        r = 24 + i * 3
        k.lathe([(r-6,-8),(r,-6),(r,2),(r-3,9)], 12, at=(0,0,z), mat=mantle, sh=.78+.07*i)
        k.ring(r+1.4,3,3,(0,0,z-4),12,mat=band)
    for s in SIDES:
        k.tube(13,15,seg=10,M=T(3,s*33,18) @ RX(-s*90),mat=band)
        k.ring(15,4,3,seg=10,M=T(3,s*40,18) @ RX(-s*90),mat="Steel")
        k.rivet((3,s*42,18),(0,s,0),5,mat="Amber")


def bead_chain(k, points, mat="Brass", radius=2.1):
    k.sweep(points,radius*.61,5,mat="Ink")
    for p in points: k.ball(radius*2,p,7,4,mat=mat)


def petals(k, centre, count, span, mat, centre_mat="Amber"):
    for i in range(count):
        turn=T(*centre) @ RZ(i*360/count) @ RY(-25)
        k.ball((span*1.69,span*.76,span*.46),(span*.66,0,0),9,5,M=turn,mat=mat)
        k.sweep([(0,0,0),(.68*span,0,.18*span),(span*1.46,0,.17*span)],
                (1.8,2.1,.3),5,M=turn,mat="Bone")
    k.ball(span,(0,0,span*.37),9,6,M=T(*centre),mat=centre_mat)


def jaws(k, length, wide, mat, bottom=False):
    """The lower jaw is a separate puppet joint. Upper teeth face down."""
    sgn=1 if bottom else -1
    k.ball((length,wide,wide*.36),(4,0,0),12,6,mat=mat)
    k.ball((length*.86,wide*.77,wide*.18),(6,0,sgn*wide*.11),11,5,mat="Ink")
    for s in SIDES:
        for i in range(5):
            u=(i-2)*.18
            p=(4+length*u,s*wide*(.38-u*u*.6),sgn*wide*.10)
            crystal(k,p,(p[0]-2,p[1]*.87,p[2]+sgn*(8+3*(i%2))),3.2,"Bone")


def bloom(k, length=45, mat="Kelp"):
    for s in SIDES:
        for i in range(3):
            p=[(4-i*12,s*7,14),(-3-i*12,s*13,21),(3-i*21,s*23,29),(6-i*length*.5,s*25,42-i*4)]
            spur(k,p,7,mat,.46)


def coil(k,r,z,mat,turns=2):
    path=[polar(r,360*turns*i/29,z+19*i/29) for i in range(30)]
    k.sweep(path,2.8,6,mat=mat)


def body(k,n):
    m=k.main
    glow=fire(n)
    if n in ("Eel","Drake","Hound","Worm","Skater"):
        ribs(k,-56,51,26,8 if n!="Worm" else 6,m)
        k.ball((93,46,37),(0,0,4),12,6,mat="Ink")
        for i in range(6):
            x=32-i*13
            h=13 if n in ("Eel","Skater") else 21
            spur(k,[(x,0,17),(x-4,0,25),(x-10,0,24+h),(x-16,0,25+h)],6,
                 "Steel" if n=="Hound" else "Rust" if n=="Drake" else "Kelp" if n=="Eel" else glow,.58)
        for s in SIDES:
            bead_chain(k,[(x,s*(24-abs(x)*.23),10) for x in range(-43,43,9)],glow,2.4)
            if n in ("Worm","Skater"):
                lens(k,(42,s*12,7),8,glow,"Steel",s*28)
        if n=="Drake":
            for i in (-2,0,2): k.ring(27-abs(i)*2,4,5,(0,0,i*17),12,M=RY(90),mat="Brass")
        if n=="Hound":
            for s in SIDES:
                for x in (-29,29):
                    k.gear(13,8,4,M=T(x,s*20,-4) @ RX(90),mat="Brass")
    elif n in ("Drill","Lumber","Diver","Bellows","Abbot","Mill","Guard"):
        plate_mail(k,5 if n in ("Abbot","Mill") else 4,m,"Wood" if n=="Lumber" else "Brass")
        if n=="Drill":
            for a in range(0,360,45):
                crystal(k,polar(25,a,18),polar(39,a,46),9,"Crystal" if a%90 else "Coral")
            lens(k,(33,0,13),13,glow,"Steel")
        elif n=="Diver":
            k.lathe([(39,-45),(41,-39),(34,-29),(32,12),(37,23),(21,38)],14,mat=m)
            k.ring(42,5,5,(0,0,-39),14,mat="Steel")
            for i in range(9):
                a=i*40
                lens(k,polar(32,a,0),8,glow,"Steel",a,False)
        elif n=="Lumber":
            for i in range(8):
                k.box((16,15,44),M=RZ(45*i) @ T(29,0,0) @ RY((i%2)*9),c=3.3,mat="Wood",sh=.76+.08*(i%3))
            bloom(k,mat="Moss")
            k.gear(18,9,8,M=T(35,0,4) @ RY(90),mat="Brass")
        elif n=="Mill":
            for s in SIDES:
                k.gear(20,12,6,M=T(0,s*31,-11) @ RX(90),mat="Rust")
            k.box((48,46,29),(-16,0,37),c=3,taper=(1.42,1.47),mat="Wood")
            k.box((54,53,4),(-16,0,51),c=.8,mat="Ink")
            for i in range(-2,3): k.ball((13,13,12),(-14,i*8,53+4*(i%2)),8,4,mat="Amber")
        elif n=="Bellows":
            for s in SIDES:
                k.lathe([(9,-29),(13,-24),(12,23),(16,29),(15,32),(8,32),(8,22)],10,at=(-24,s*21,12),mat="Steel")
                k.ring(14,4,5,(-24,s*21,22),10,mat=glow)
                crystal(k,(-24,s*21,31),(-33,s*24,63),10,"Ice")
            lens(k,(31,0,12),14,"Teal","Steel",0,False)
        elif n=="Abbot":
            k.lathe([(41,-49),(35,-42),(22,-18),(19,3)],12,mat="Rust")
            k.ring(41,5,4,(0,0,-46),14,mat=m)
            bead_chain(k,[(33,28-i*7,9-19*math.sin(i*math.pi/8)) for i in range(9)],"Bone",3.3)
            k.gear(16,10,5,M=T(33,0,18) @ RY(90),mat="Brass")
        else:
            k.box((32,57,49),(16,0,-2),c=4,mat="Steel")
            crystal(k,(23,0,-14),(40,0,24),12,"Teal")
    elif n in ("Rook","Quill","Mantis","Hornet","Wasp","Moth"):
        if n in ("Hornet","Wasp"):
            k.ball((76,43,46),(-11,0,1),12,7,mat=m)
            for x in range(-34,11,14):
                k.ring(24-abs(x+11)*.14,6,6,M=T(x,0,1) @ RY(90),seg=12,mat="Ink" if n=="Hornet" else "Brass")
            k.ball((39,42,44),(23,0,4),10,6,mat="Cinder")
        elif n=="Mantis":
            k.ball((58,40,86),(-5,0,-3),12,7,M=RY(22),mat=m)
            for i in range(4):
                k.ring(21-i*1.7,4,4,M=T(0,0,-5-i*9) @ RY(22),seg=10,mat="Teal" if i==0 else "Steel")
            crest(k,13,7,16,31,"Crystal")
        elif n=="Moth":
            k.ball((54,40,81),(-6,0,-9),12,7,mat=m)
            for a in range(0,360,60): crystal(k,polar(13,a,0),polar(33,a,-39),8,"Crystal")
            k.torus(21,3,(0,0,16),14,5,mat="Brass")
        else:
            k.ball((85,56,66),(-7,0,-2),13,8,mat=m)
            for s in SIDES:
                for i in range(4):
                    x=18-i*13
                    spur(k,[(x,s*9,23),(x-8,s*18,26),(x-14,s*26,17),(x-24,s*29,4)],9,m,.56)
            if n=="Quill":
                for i in range(-3,4): k.box((28,4,48),(3,i*7,0),c=1.8,M=RY(i*7),mat="Paper")
                k.box((18,41,9),(28,0,3),c=3,mat="Ink")
            else:
                k.gear(16,9,8,M=T(30,0,0) @ RY(90),mat="Steel")
        for s in SIDES:
            if n in ("Wasp","Moth"):
                lens(k,(35,s*11,12),11,"Teal" if n=="Moth" else "Amber","Brass",s*25)
                spur(k,[(27,s*5,18),(31,s*9,25),(36,s*16,31),(41,s*21,29)],3,"Brass")
            for i in range(2 if n in ("Rook","Quill") else 3):
                x=15-i*12
                spur(k,[(x,s*10,-7),(x+4,s*22,-16),(x+6,s*21,-29),(x+4,s*13,-38)],3.6,"Brass")
    elif n in ("Empress","Judge","Porter","Acolyte","Sun"):
        k.lathe([(12,-45),(28,-31),(21,-11),(23,3),(33,21),(23,33),(11,39)],12,mat=m)
        for i in range(10):
            a=i*36
            pts=[polar(20,a,5),polar(24,a+5,-13),polar(29,a+12,-33),polar(23,a+28,-52-(i%3)*6)]
            spur(k,pts,9,m if i%3 else "Brass",.53)
        k.ring(34,5,5,(0,0,20),12,mat="Brass")
        k.ring(24,5,7,(0,0,-8),12,mat="Steel")
        for i in range(8):
            a=i*45
            if n=="Porter":
                k.box((21,13,43),M=RZ(a) @ T(21,0,-14) @ RY(-8),c=2,mat="Wood")
                k.rivet(polar(28,a,-11),polar(1,a),2.5,mat="Brass")
            elif n=="Empress":
                k.ball(9,polar(33,a,17),9,5,mat="Bone")
            elif n=="Sun":
                crystal(k,polar(22,a,28),polar(40,a,44),7,"Amber")
            else: crystal(k,polar(26,a,25),polar(36,a,37),7,"Crystal" if n=="Judge" else "Ice")
        lens(k,(27,0,7),12,glow,"Brass")
    elif n in ("Crab","Scorpion","Opal","Charge","Vine"):
        if n=="Charge":
            k.ball(67,(0,0,0),14,8,mat=m)
            for i in range(9):
                a=i*40
                crystal(k,polar(27,a),polar(45,a),7,"Rust")
            for z in (-13,13): k.ring(34,4,5,(0,0,z),15,mat="Brass")
            lens(k,(32,0,0),14,"Amber","Steel",0,False)
        else:
            k.ball((86,72,43),(-3,0,0),12,7,mat=m)
            for i in range(-2,3):
                x=i*16
                k.ball((28,77-8*abs(i),42-7*abs(i)),(x,0,4),10,5,mat=m,sh=.88+.05*(i+2))
            for s in SIDES:
                for i in range(3):
                    x=17-i*17
                    crystal(k,(x,s*24,5),(x-13,s*(40+i*5),22),8,"Crystal" if n!="Vine" else "Kelp")
                if n in ("Opal","Vine"): lens(k,(37,s*12,5),8,glow,"Brass",s*24)
            if n=="Vine": bloom(k,mat="Wood")
            elif n=="Opal":
                for i in range(-1,2): crystal(k,(-8,i*14,9),(-25,i*20,49-8*abs(i)),12,"Coral")
            elif n=="Scorpion":
                for i in range(-2,3): k.rivet((i*13,0,24-4*abs(i)),r=4.2,mat="Teal")
    elif n in ("Bear","Stag","Elephant","Mossback","Toad"):
        k.ball((102,64,58),(-5,0,1),14,8,mat=m)
        for s in SIDES:
            for x in (-31,27): k.ball((43,31,49),(x,s*22,-6),10,6,mat=m)
        if n=="Bear":
            for s in SIDES:
                for x in range(31,-38,-13):
                    spur(k,[(x,s*9,24),(x-9,s*21,21),(x-13,s*30,11),(x-18,s*34,0)],9,"Ice",.68)
        elif n=="Stag":
            k.ball((39,37,64),(32,0,19),10,6,M=RY(21),mat="Wood")
            bloom(k,mat="Kelp")
            for x in (-24,17): k.ring(31,4,6,M=T(x,0,0) @ RY(90),seg=12,mat="Brass")
        elif n=="Toad":
            for i in range(10): k.ball(10,polar(23,i*36,23),7,4,mat="Moss" if i%2 else "Silt")
            for s in SIDES: k.ball((43,22,37),(13,s*26,7),11,6,mat="Teal")
        elif n=="Elephant":
            k.box((63,71,22),(-6,0,19),c=5,mat="Rust")
            for i in range(-2,3): k.box((6,71,41),(i*13-9,0,9),c=2.2,mat="Brass")
            k.gear(21,11,5,(-8,0,33),mat="Bone")
        else:
            for i in range(5): k.ball((26,59,44),(-35+i*16,0,9),8,5,mat="Wood")
    elif n=="Hydra":
        k.lathe([(16,-34),(31,-17),(35,8),(21,29),(14,44)],12,mat=m)
        for i in range(6):
            a=i*60
            spur(k,[polar(20,a,4),polar(36,a+11,13),polar(45,a+14,32),polar(41,a+32,46)],9,"Kelp",.64)
            crystal(k,polar(26,a,-14),polar(22,a+33,-52),9,"Wood")
        petals(k,(0,0,31),6,19,"Coral")
    elif n=="Snail":
        k.ball((112,51,39),(-7,0,0),14,6,mat=m)
        k.ball((53,43,52),(31,0,12),11,6,mat="Silt")
        for s in SIDES:
            lens(k,(51,s*10,15),8,"Amber","Brass",s*31)
            bead_chain(k,[(x,s*19,4) for x in range(-43,30,9)],"Teal",2)
    elif n=="Mask":
        k.ball((38,66,75),(-3,0,0),11,8,mat=m)
        for s in SIDES:
            lens(k,(13,s*14,8),10,"Amber","Steel",s*15)
            crystal(k,(0,s*21,21),(-11,s*31,46),10,"Brass")
        for i in range(-2,3): k.box((9,4,18),(14,6*i,-17),c=1,mat="Ink")
    else:
        raise KeyError(n)


def head(k,n):
    m=k.main
    glow=fire(n)
    if n in ("Bear","Stag","Hound","Drake","Eel","Mossback"):
        k.ball((59,56,49),(-14,0,6),12,7,mat=m)
        if n in ("Eel","Drake"):
            jaws(k,89,53,m)
            k.box((63,21,15),(2,0,10),c=4,mat="Ink")
        else:
            k.ball((55,35,33),(17,0,-4),11,6,mat=m)
            k.ball((17,29,15),(39,0,1),9,5,mat="Ink")
            k.box((41,31,4),(19,0,-10),c=1.6,mat="Ink")
            for s in SIDES: crystal(k,(28,s*14,-5),(30,s*15,-17),4,"Bone")
        if n=="Bear":
            for s in SIDES:
                k.ball((17,16,19),(-23,s*19,25),9,5,mat="Ice")
                k.ball((10,10,12),(-18,s*20,27),9,5,mat="Steel")
        elif n=="Stag":
            k.sweep([(-21,0,-48),(-17,0,-22),(-12,0,5)],(18,23,21),9,mat="Wood")
            for s in SIDES: spur(k,[(-20,s*14,16),(-31,s*25,27),(-36,s*29,32)],8,"Kelp",.64)
        elif n=="Hound":
            for s in SIDES:
                crystal(k,(-22,s*15,17),(-29,s*23,52),12,"Steel")
                k.gear(12,9,5,M=T(-21,s*25,2) @ RX(90),mat="Brass")
                crystal(k,(21,s*8,-4),(31,s*9,-20),4,"Teal")
        elif n=="Mossback":
            for s in SIDES:
                spur(k,[(17,s*13,-8),(26,s*24,0),(39,s*30,16)],6,"Bone")
            bloom(k,mat="Moss")
        elif n=="Drake":
            crest(k,-8,19,19,36,"Rust",29)
            for s in SIDES:
                k.ring(12,6,7,M=T(41,s*13,4) @ RY(90),seg=10,mat="Steel")
                k.tube(6,3,M=T(43,s*13,4) @ RY(90),seg=8,mat="Amber")
        else:
            for s in SIDES: spur(k,[(14,s*14,7),(28,s*29,0),(32,s*38,9),(26,s*43,17)],3,"Teal")
        for s in SIDES:
            lens(k,(7,s*17,12),8.4,glow,"Brass" if n!="Stag" else "Wood",s*32)
            k.box((26,12,7),M=T(0,s*17,19) @ RZ(s*38) @ RY(-17),c=2,mat=m)
    elif n in ("Rook","Quill"):
        k.ball((54,52,54),(-13,0,6),12,7,mat=m)
        spur(k,[(1,0,8),(19,0,11),(37,0,4),(45,0,-13)],15,"Brass" if n=="Rook" else "Ink",.82)
        k.plate([(-2,-14),(26,-9),(37,0),(26,9),(-2,14)],6,M=T(0,0,-5),mat="Steel")
        for s in SIDES:
            lens(k,(8,s*16,17),9,glow,"Steel",s*24)
            for i in range(3): spur(k,[(-5,s*18,14-i*6),(-22,s*27,24-i*9),(-41,s*22,39-i*13)],6,m if i%2 else "Paper",.61)
        if n=="Rook":
            crystal(k,(-15,0,18),(-40,0,57),10,"Teal")
        else:
            k.sweep([(0,0,15),(4,0,25),(0,0,33),(-18,0,40)],(7,6,5,1),8,mat="Paper")
    elif n in ("Crab","Scorpion","Mantis","Hornet","Toad"):
        k.ball((51,75,38),(-4,0,1),11,6,mat=m)
        for s in SIDES:
            if n=="Toad":
                k.ball((29,34,26),(7,s*21,17),9,6,mat=m)
                lens(k,(18,s*21,18),13,glow,"Kelp",s*27)
                k.rivet((25,s*8,5),(1,0,0),2.2,mat="Ink")
                k.ball((42,37,31),(0,s*28,-3),9,6,mat="Kelp")
            else:
                lens(k,(13,s*19,6),13,glow,"Ink",s*27,False)
                spur(k,[(8,s*13,-8),(20,s*21,-19),(31,s*14,-23),(34,s*4,-15)],7,"Bone" if n!="Scorpion" else "Glass")
                crystal(k,(-13,s*14,11),(-25,s*32,29),8,m)
                if n in ("Mantis","Hornet"):
                    k.sweep([(0,s*11,15),(9,s*13,30),(0,s*21,47),(-13,s*24,52)],(2.4,2.7,1.8,.6),6,mat="Brass")
                    k.ball(7,(-13,s*24,52),8,4,mat=glow)
        if n=="Crab": crystal(k,(0,0,17),(-18,0,45),13,"Coral")
    elif n=="Elephant":
        k.ball((63,67,67),(-9,0,16),13,7,mat=m)
        k.sweep([(5,0,14),(22,0,0),(24,0,-27),(17,0,-48),(34,0,-55),(48,0,-40)],
                (20,16,12,10,9,7),10,mat=m)
        for i in range(4): k.ring(14-i,4,3,(23-i,0,-8-7*i),10,mat="Bone")
        for s in SIDES:
            lens(k,(11,s*19,16),8,glow,"Bone",s*28)
            spur(k,[(-7,s*19,26),(3,s*32,24),(10,s*35,15)],6,"Bone")
        k.plate([(-21,25),(0,3),(21,25),(12,49),(-12,49)],8,c=1,M=T(15,0,1) @ RZ(90) @ RX(90),mat="Brass")
        lens(k,(21,0,27),7,glow,"Rust",0,False)
    elif n=="Hydra":
        k.sweep([(-25,0,-41),(-8,0,-21),(-12,0,1),(4,0,15)],(12,17,14,21),10,mat="Kelp")
        for i in range(8):
            k.ball((34,22,19),M=T(8,0,15) @ RX(i*45) @ T(0,24,0) @ RZ(30),seg=9,rows=5,mat=m)
        lens(k,(24,0,15),18,"Amber","Ink")
        crystal(k,(-14,0,22),(-21,0,51),9,m)
    elif n in ("Diver","Drill","Bellows","Mill","Lumber","Abbot"):
        k.lathe([(25,-27),(33,-21),(32,9),(25,24),(11,29)],13,mat=m)
        k.ring(34,6,5,(0,0,-21),14,mat="Brass")
        if n=="Diver":
            lens(k,(29,0,0),23,"Teal","Brass",0,False)
            for y in (-11,0,11):
                k.box((5,4,37),(46,y,0),c=1,mat="Brass")
            for s in SIDES:
                lens(k,(0,s*31,0),14,"Teal","Steel",90*s,False)
            k.torus(12,4,seg=14,M=T(0,0,30) @ RX(90),mat="Brass")
        elif n=="Lumber":
            for i in range(9):
                k.box((21,17,51),M=RZ(40*i) @ T(20,0,3),c=4,mat="Wood")
            for s in SIDES:
                lens(k,(27,s*11,7),10,glow,"Moss",s*22)
                spur(k,[(-11,s*18,18),(-20,s*34,34),(3,s*39,57)],7,"Wood")
            bloom(k,mat="Moss")
        elif n=="Drill":
            for i in range(7): crystal(k,polar(19,i*51,16),polar(31,i*51,48+(i%2)*9),11,m)
            lens(k,(27,0,2),16,"Teal","Steel")
            k.gear(20,12,5,M=T(0,0,-29),mat="Brass")
        elif n=="Abbot":
            k.lathe([(33,11),(36,14),(26,19),(19,38),(7,48)],12,mat="Brass")
            k.torus(8,3,seg=12,M=T(0,0,51) @ RX(90),mat=m)
            for s in SIDES: lens(k,(29,s*11,0),9,glow,"Rust",s*21)
            for i in range(-2,3): k.box((9,4,23),(29-i*i,6*i,-13),c=1,mat="Steel")
        else:
            for s in SIDES:
                lens(k,(28,s*11,1),10,glow,"Brass",s*21)
                k.tube(10,31,(-13,s*17,12),9,mat="Steel")
                k.ring(11,4,6,(-13,s*17,43),9,mat=m)
                k.rivet((-13,s*17,45),r=5,mat=glow)
            for y in range(-12,14,6): k.box((8,4,15),(30,y,-13),c=1,mat="Ink")
            if n=="Mill": k.gear(19,9,4,(2,0,29),mat="Rust")
    elif n in ("Guard","Acolyte","Porter","Judge","Empress","Sun"):
        k.ball((51,59,63),(-7,0,0),11,7,mat=m)
        k.plate([(0,-37),(21,-14),(22,17),(0,28),(-22,17),(-21,-14)],8,c=2,M=T(17,0,3) @ RZ(90) @ RX(90),mat="Bone" if n!="Porter" else "Steel")
        if n=="Sun": lens(k,(22,0,1),16,glow,"Brass")
        else:
            for s in SIDES: lens(k,(21,s*10,6),7,glow,"Brass",s*11)
        k.ring(32,7,7,(0,0,17),13,mat="Brass")
        if n=="Empress":
            for i in range(7):
                a=360*i/7
                crystal(k,polar(23,a,13),polar(37,a,45+12*(i%2)),8,"Brass")
                k.ball(9,polar(32,a,24),9,5,mat="Teal")
        elif n=="Acolyte":
            k.lathe([(32,11),(34,16),(17,40),(5,43)],10,mat=m)
            for s in SIDES: crystal(k,(8,s*21,7),(10,s*26,-38),7,"Ice")
        elif n=="Guard":
            crest(k,9,8,25,50,"Coral",28)
            k.box((39,4,19),(-2,0,30),c=1.3,mat="Brass")
        elif n=="Porter":
            k.lathe([(41,15),(44,18),(26,23),(31,49),(28,53)],11,mat="Ink")
            k.ring(29,6,7,(0,0,28),11,mat="Rust")
            lens(k,(28,0,30),8,"Amber","Brass")
        elif n=="Judge":
            k.box((15,82,14),(1,0,29),c=2.3,mat="Brass")
            for s in SIDES: crystal(k,(2,s*31,24),(8,s*35,52),10,"Crystal")
        else:
            for i in range(8):
                angle=math.radians(i*45)
                c,s=math.cos(angle),math.sin(angle)
                crystal(k,(0,18*c,18*s),(0,47*c,47*s),7,"Amber")
    else:
        raise KeyError(n)


def tail(k,n):
    m=k.main
    if n=="Scorpion":
        curve=[(26,0,-44),(-28,0,-30),(-39,0,7),(-26,0,44),(18,0,52),(49,0,27)]
        k.sweep(curve,(14,18,14,12,11,6),9,mat=m)
        for i,p in enumerate(curve[1:-1]):
            k.ball(34-i*3,p,9,5,mat="Glass" if i%2 else m)
            for s in SIDES: k.rivet((p[0],s*(16-i),p[2]),(0,s,0),4,mat="Teal")
        spur(k,[(33,0,43),(49,0,39),(57,0,24),(43,0,-4)],10,"Bone")
    elif n in ("Hornet","Wasp"):
        k.lathe([(13,-17),(21,-12),(22,6),(16,11),(3,51)],10,M=RY(-90),mat=m)
        for x in (-17,-4,9):
            k.ring(18+x*.36,4,6,M=T(x,0,0) @ RY(90),seg=10,mat="Ink")
        lens(k,(-6,0,15),6,"Amber","Brass")
    elif n in ("Rook","Stag","Quill"):
        for i in range(-2,3):
            p=[(36,0,0),(20,i*6,7),(-11,i*12,4),(-41+6*abs(i),i*16,-9)]
            spur(k,p,10,m if i%2 else ("Paper" if n=="Quill" else "Wood" if n=="Stag" else "Starstone"),.43)
            k.sweep(p,1.7,4,mat="Brass")
        if n=="Quill":
            for s in SIDES: crystal(k,(-28,s*4,0),(-64,s*8,-8),7,"Brass")
    elif n=="Diver":
        for s in SIDES:
            k.sweep([(25,s*11,7),(-12,s*33,6),(-29,s*31,-11),(-26,s*20,-23)],4,7,mat="Steel")
            k.box((42,21,11),(-7,s*13,-4),c=2,mat=m)
        k.gear(21,11,6,M=T(-28,0,3) @ RY(90),mat="Brass")
    elif n=="Hound":
        points=[(51,0,-31),(13,0,-12),(-30,0,16),(-20,0,42),(9,0,52)]
        k.sweep(points,(11,8,9,7,1),7,mat=m)
        for x,y,z in points[:-1]:
            k.ball((17,24,16),(x,y,z),9,5,mat="Brass")
            k.rivet((x,-12,z),(0,-1,0),4,mat=m)
    else:
        ribs(k,-43,41,15,6,m)
        if n=="Drake":
            for i in range(4):
                crystal(k,(28-16*i,0,9),(16-16*i,0,31+i*3),8,"Steel")
            spur(k,[(-34,0,0),(-45,0,4),(-58,0,18)],11,"Cinder")
        elif n=="Worm":
            for i in range(-2,3): k.ring(15-abs(i),4,4,M=T(i*12,0,0) @ RY(90),seg=10,mat="Amber")
        else:
            for s in SIDES:
                folded(k,[(7,0),(-37,s*16),(-63,s*44),(-53,s*4),(-31,0)],7,m,M=RX(12*s))
                bead_chain(k,[(-25-6*i,s*(6+6*i),4) for i in range(5)],"Teal")


def arm(k,n):
    """A visible pin at the inner end and the weapon on its own shaft."""
    m=k.main
    k.ball(28,(-19,0,12),10,6,mat="Steel")
    k.tube(9,35,M=T(-19,17,12) @ RX(90),seg=9,mat="Brass")
    if n=="Drill":
        k.lathe([(21,-27),(24,-16),(23,6),(15,21),(.6,53)],11,M=RY(90),mat=m)
        for i in range(6):
            k.ring(23-i*3,5,5,M=T(1+i*8,0,0) @ RY(90),seg=8,mat="Steel")
        crystal(k,(35,0,0),(65,0,0),10,"Crystal")
    elif n=="Lumber":
        k.box((54,21,24),(-4,0,-4),c=4,mat="Wood")
        k.gear(35,17,7,M=T(27,0,-8) @ RX(90),mat=m)
        k.tube(9,19,seg=10,M=T(27,9,-8) @ RX(90),mat="Brass")
        k.rivet((27,-10,-8),(0,-1,0),5,mat="Amber")
    elif n=="Mantis":
        k.sweep([(-20,0,9),(2,0,33),(39,0,32)],(11,9,6),8,mat="Starstone")
        spur(k,[(34,0,34),(46,0,12),(19,0,-29),(-17,0,-41)],11,m,.76)
        for i in range(4):
            crystal(k,(37-i*7,0,7-i*10),(26-i*8,0,6-i*9),4,"Teal")
    elif n=="Bellows":
        k.lathe([(16,-36),(23,-31),(24,18),(20,24),(16,25)],10,at=(3,0,0),mat="Steel")
        for i in range(6): crystal(k,polar(14,i*60,-19),polar(19,i*60,-54),8,m)
        coil(k,23,-8,"Teal")
    elif n=="Abbot":
        k.sweep([(-18,0,10),(-9,0,8),(0,0,1)],9,7,mat="Steel")
        k.lathe([(25,-34),(29,-30),(24,-24),(17,2),(8,9)],12,mat=m)
        k.ring(30,5,5,(0,0,-29),13,mat="Rust")
        k.ball(14,(0,0,-34),9,5,mat="Amber")
    elif n=="Diver":
        k.sweep([(-21,0,19),(-18,0,-14),(4,0,-29)],(15,17,13),9,mat=m)
        k.ring(17,5,7,(-18,0,-11),11,mat="Brass")
        for s in SIDES: spur(k,[(0,s*6,-27),(13,s*11,-31),(29,s*10,-19),(22,s*5,-12)],8,"Steel")
    elif n=="Mill":
        k.sweep([(-19,0,15),(-15,0,-6),(10,0,-19)],(13,13,9),9,mat="Wood")
        k.lathe([(12,-22),(17,-18),(17,15),(12,19)],11,M=T(13,0,-24) @ RX(90),mat=m)
        for i in range(7):
            x,z,_=polar(15,i*360/7)
            k.box((6,36,6),(x+13,0,z-24),c=1,mat="Brass")
    elif n=="Guard":
        k.box((21,27,36),(-12,0,1),c=4,mat=m)
        k.tube(4,89,seg=8,M=T(-29,0,4) @ RY(90),mat="Brass")
        crystal(k,(56,0,4),(87,0,4),10,"Bone")
        k.gear(24,9,6,M=T(1,-11,0) @ RX(90),mat="Steel")
    else:
        k.sweep([(-22,0,9),(-15,0,-21),(18,0,-15)],(9,11,7),8,mat=m)
        k.tube(4,71,(18,0,-41),8,mat="Brass")
        k.ring(9,4,7,(18,0,-19),8,mat="Steel")
        if n=="Porter":
            k.torus(14,4,seg=14,M=T(18,0,39) @ RX(90),mat=m)
            for z in (-43,-33): k.box((15,9,5),(26,0,z),c=1.2,mat="Brass")
        elif n=="Judge":
            k.lathe([(11,-19),(13,-15),(11,-9),(11,9),(13,15),(11,19)],9,M=T(18,0,33) @ RY(90),mat=m)
            for x in (2,34): k.ring(14,4,4,M=T(x,0,33) @ RY(90),seg=10,mat="Crystal")
        elif n=="Empress":
            for i in (-1,0,1):
                k.sweep([(18,0,20),(18+i*12,0,30),(18+i*12,0,44)],(4,3,2),7,mat=m)
                crystal(k,(18+i*12,0,37),(18+i*14,0,55-abs(i)*5),5,"Teal")
        elif n=="Acolyte":
            crystal(k,(18,0,18),(18,0,49),10,"Ice")
            k.ring(11,4,7,(18,0,24),8,mat="Brass")


def wing(k,n):
    m=k.main
    if n in ("Hornet","Wasp","Moth","Mantis"):
        for i in range(2):
            outline=[(0,0),(-7,-37),(-34,-77),(-60,-85),(-57,-61),(-25,-11)]
            frame=T(8-18*i,0,-5*i) @ RZ(21-i*28) @ SC(1-.25*i)
            folded(k,outline,4,m,M=frame)
            k.sweep([(0,0,2),(-20,-36,2),(-32,-68,2),(-53,-81,2)],1.6,5,M=frame,mat="Brass")
            if n=="Moth":
                k.torus(11,3,(-27,-50,2),12,5,M=frame,mat="Starstone")
                k.ball((12,12,7),(-27,-50,4),9,5,M=frame,mat="Amber")
            if n=="Mantis":
                for u in range(3): crystal(k,(-15,-21-u*14,1),(-51+u*3,-37-u*14,1),5,"Crystal")
    elif n=="Drake":
        k.plate([(7,0),(17,-36),(7,-68),(-17,-87),(-22,-57),(-50,-64),(-43,-32),(-64,-24),(-28,-4)],6,c=1,mat=m)
        for x,y in ((-19,-87),(-50,-64),(-64,-24)):
            k.sweep([(0,0,3),(12,-31,11),(x*.43,y*.72,6),(x,y,2)],(6,5,3,1),6,mat="Rust")
        spur(k,[(0,0,0),(13,-37,9),(32,-47,25)],6,"Brass")
    else:
        for i in range(6):
            x=12-8*i
            span=79-6*i
            vane=[(x,0),(x+8,-24),(x-11,-span+6),(x-30,-span),(x-14,-29)]
            folded(k,vane,5,m if i%2==0 else ("Brass" if n=="Sun" else "Steel" if n=="Rook" else "Paper"),M=T(0,0,1.7*i))
            k.rivet((x-8,-32,3+1.7*i),r=2.8,mat=fire(n))
        k.sweep([(2,0,3),(14,-12,5),(15,-37,3),(-2,-69,1)],(9,7,4,1),7,mat="Brass")
        if n=="Sun":
            for i in range(4): crystal(k,(-i*9,-15,7),(-28-i*14,-28-i*9,26),6,"Amber")


def crown(k,n):
    m=k.main
    glow=fire(n)
    if n in ("Vine","Mill","Lumber","Bellows","Hound","Charge"):
        k.gear(42,19 if n in ("Mill","Vine") else 13,8,hole=.33,spokes=6,mat=m)
        k.ring(29,4,5,(0,0,4),16,mat="Brass")
        k.tube(12,21,(0,0,-10),10,mat="Steel")
        k.ball((17,17,11),(0,0,10),8,5,mat=glow)
        if n=="Hound": coil(k,17,6,glow)
        if n=="Vine":
            for i in range(9): crystal(k,polar(33,i*40,0),polar(51,i*40+15,0),6,"Steel")
        if n=="Charge":
            for i in range(4):
                a=i*90
                k.box((24,9,7),M=RZ(a) @ T(28,0,7) @ RX(26),c=1.2,mat="Brass")
    else:
        k.ring(39,5,6,(0,0,0),20,mat=m)
        k.ring(29,3,5,(0,0,-1),18,mat="Brass")
        count=12 if n=="Sun" else 7 if n=="Judge" else 9
        for i in range(count):
            a=i*360/count
            alt=i%2
            if n in ("Judge","Drill","Sun"):
                crystal(k,polar(25,a,-2),polar(52+6*alt,a,16+19*alt),8,glow if n=="Sun" else m)
            elif n=="Mask":
                k.box((17,5,9),M=RZ(a) @ T(35,0,2),c=2,mat="Brass")
            else:
                k.ball(13,polar(35,a,4),8,5,mat="Bone")
            k.rivet(polar(30,a,5),r=3.3,mat=glow)
        k.tube(11,19,(0,0,-14),10,mat=m)
        for i in range(4): k.box((22,4,4),M=RZ(i*90) @ T(19,0,-2),mat="Brass")


def sculpt(k,key):
    hit=re.fullmatch(r"(.+?)(Body|Head|Arm|Jaw|Wing|Hang|Fin|Pincer|Spine|Tail|Spin1|Feeler)",key)
    if not hit: raise KeyError(key)
    n,joint=hit.groups()
    m=k.main
    if joint=="Body": body(k,n)
    elif joint=="Head": head(k,n)
    elif joint=="Arm": arm(k,n)
    elif joint=="Spin1": crown(k,n)
    elif joint=="Tail": tail(k,n)
    elif joint=="Wing": wing(k,n)
    elif joint=="Jaw":
        jaws(k,94 if n=="Eel" else 59,59 if n!="Toad" else 84,m,True)
        if n=="Vine":
            for i in range(-2,3): crystal(k,(15,i*9,3),(32,i*9,17),5,"Steel")
    elif joint=="Fin":
        if n=="Elephant":
            k.ball((43,14,67),(0,0,0),11,7,mat=m)
            k.ball((34,11,55),(4,-4,2),11,7,mat="Coral")
            k.torus(9,3,seg=10,M=T(0,0,-32) @ RX(90),mat="Brass")
        else:
            for i in range(4):
                spur(k,[(6,0,0),(-5-i*6,-13,6),(-16-i*11,-28,4),(-13-i*14,-49,17-i*6)],9,m,.51)
            k.sweep([(6,0,0),(1,-24,10),(-11,-46,18)],(6,4,1),7,mat="Brass" if n=="Empress" else fire(n))
    elif joint=="Pincer":
        if n=="Elephant":
            spur(k,[(-44,0,7),(-9,0,-17),(21,0,-12),(43,0,24)],12,m)
            for x,z in ((-28,-3),(-22,-8)): k.ring(14,5,4,M=T(x,0,z) @ RY(121),seg=9,mat="Brass")
        else:
            k.ball((45,42,32),(-22,0,0),10,6,mat=m)
            for s in SIDES:
                spur(k,[(-19,s*8,0),(8,s*24,0),(29,s*22,3),(47,s*5,0)],13,m if s==1 else "Crystal" if n=="Scorpion" else "Bone")
            k.gear(15,10,8,(-22,0,12),mat="Brass")
            k.ball(11,(-22,0,16),8,4,mat=fire(n))
    elif joint=="Feeler":
        if n=="Hydra":
            head(k,n)
        elif n=="Stag":
            spur(k,[(19,0,-41),(-3,-19,-12),(-28,-24,14),(-36,-20,47)],7,m)
            for i in range(3):
                spur(k,[(-i*9,-20,12*i-14),(-i*7+14,-29,12*i-6),(-i*7+23,-23,12*i+26)],5,m)
            k.ring(10,5,8,(17,0,-32),9,mat="Brass")
        else:
            k.sweep([(0,0,0),(6,-3,19),(9,-6,42)],(5,4,2),7,mat="Ink")
            k.ball(14,(9,-6,42),8,4,mat=m)
    elif joint=="Hang":
        for i in range(4): k.torus(6,2.1,seg=10,M=T(0,0,31-10*i) @ (RX(90) if i%2==0 else RY(90)),mat="Brass")
        if n=="Porter":
            k.tube(5,41,(0,0,-44),9,mat=m)
            for z in (-39,-28): k.box((21,7,7),(8,0,z),c=1.5,mat="Brass")
        elif n=="Toad":
            k.ball((27,27,39),(0,0,-25),10,6,mat=m)
            for z in (-37,-16): k.ring(15,6,5,(0,0,z),10,mat="Brass")
            for i in range(4): k.tube(2,28,polar(13,90*i,-38),6,mat="Steel")
        else:
            k.lathe([(18,-42),(18,-36),(13,-27),(13,-18),(7,-9)],10,mat=m)
            for z in (-39,-21): k.ring(19 if z==-39 else 15,5,5,(0,0,z),10,mat="Steel")
            for i in range(6): k.rivet(polar(15,60*i,-29),polar(1,60*i),3,mat="Teal" if n=="Bear" else "Amber")
            k.ball(15,(0,0,-44),9,5,mat="Brass")
    elif joint=="Spine":
        if n=="Snail":
            p=[(math.cos(i*.39)*(4+i*1.13),0,math.sin(i*.39)*(4+i*1.13)) for i in range(32)]
            k.ball((77,43,74),(0,0,0),12,7,mat="Ink")
            for s in SIDES: k.sweep([(x,s*16,z) for x,y,z in p],(2,5,7,9),8,mat=m)
            k.rivet((0,-23,0),(0,-1,0),7,mat="Amber")
        elif n=="Mossback":
            for i in range(-2,3): petals(k,(i*12,i%2*14,0),6,14,m,"Amber")
        else:
            for i in range(9):
                crystal(k,polar(19,40*i,0),polar(44,40*i,31+17*(i%2)),10,m)
            crystal(k,(0,0,0),(0,0,62),16,"Teal" if n=="Bear" else "Bone")
    else: raise KeyError(key)


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--sheet")
    parser.add_argument("--no-export",action="store_true")
    parser.add_argument("--only",default="")
    args=parser.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])
    reset_scene()
    rows=read_mesh_list(os.path.join(SRC,"GloamMeshListDeepKeepers.inl"))
    out=os.path.join(ROOT,"Art","Export")
    os.makedirs(out,exist_ok=True)
    parts={}
    for row in rows:
        mesh=row["name"]
        if not mesh.startswith("SM_GK_Deep"+args.only): continue
        k=Kit(mesh,row["mat"])
        sculpt(k,mesh[len("SM_GK_Deep"):])
        k.fit(row["size"],row["pivot"],warn=float("inf"))
        obj=k.finish(rays=12)
        assert mesh not in parts and row["pivot"]=="Centre" and row["collision"]=="Off"
        assert obj.data.uv_layers and obj.data.color_attributes["Col"]
        assert max(abs(x-y) for x,y in zip(obj.dimensions,row["size"]))<.05, mesh
        assert all(len(face.vertices)==3 for face in obj.data.polygons),mesh
        assert 0 in {face.material_index for face in obj.data.polygons},mesh
        print(f"{mesh} {len(obj.data.polygons)} triangles, {len(k.mats)} slots")
        parts[mesh]=obj
    assert parts
    if not args.no_export:
        for mesh,obj in parts.items():
            export_fbx([obj],os.path.join(out,mesh+".fbx"))
        if not args.only:
            with open(os.path.join(ROOT,"Saved","vigil_deep_bodies.txt"),"w",encoding="utf-8") as f:
                f.write("\n".join(parts)+"\n")
    print(f"{len(parts)} pieces, {sum(len(o.data.polygons) for o in parts.values())} triangles")
    if args.sheet: render_cast(parts,args.sheet)


if __name__=="__main__":
    main()
