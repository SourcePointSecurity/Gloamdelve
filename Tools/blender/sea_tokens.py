"""Forty-eight keepsakes from the ocean circuit. Brushwork, gems and metal fittings are geometry.
python Tools/blender_gate.py -- --python-exit-code 1 -P Tools/blender/sea_tokens.py
Use -- --mesh-only NAME to export one repaired pickup without replacing any icons.
"""
import argparse
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit_common as kc
from gate_icons_hd import recipe, previews
from gatekeepers import T, RX, RY, RZ, SC, SRC, SIDES, crystal, spur, folded, polar, lens, rivets
from sea_reliefs import corrected_uv


def loop(k, x, z, radius, mat, w=1.7, y=0, angle=0):
    k.torus(radius,w,seg=15,sides=6,M=T(x,y,z) @ RZ(angle) @ RX(90), mat=mat)


def point(k, x, z, size, light="Teal", y=-5):
    k.ball((size,size*.73,size),(x,y,z),10,5,mat=light)
    loop(k,x,z,size*.56,"Brass",max(.9,size*.14),y=y+.6)


def crown(k,m,theme):
    if theme=="whale":
        k.ring(17,4,7,seg=16,c=.65,mat="Brass")
        for i in range(12):
            span=16+8*(i%3==1)
            a=i*30
            spur(k,[polar(15,a,5),polar(18,a,11),polar(18,a,span),polar(14,a,span+6)],3.9,m,.72)
            if i%3==1:k.rivet(polar(17,a,4),polar(1,a),2.4,mat="Teal")
    elif theme=="shark":
        k.ring(15,4,8,seg=13,c=.75,mat="Ink")
        k.ring(16,3,3,seg=13,mat="Rust")
        for i in range(9):
            a=i*40
            M=RZ(a) @ T(0,-14,0) @ RX(80)
            folded(k,[(-5,2),(5,3),(2,22+6*(i%3==0)),(-4,11)],5,m,M)
            k.ball(5,polar(14,a,6),7,4,mat="Coral")
    else:
        k.ring(15,4,7,seg=12,c=.6,mat="Steel")
        k.ring(17,2,2,(0,0,5),12,mat="Brass")
        for i in range(6):
            a=60*i
            crystal(k,polar(16,a,6),polar(20,a,18+5*(i%2)),4,m)
            k.ball(6,polar(13,a+30,9),9,5,mat="Glass")
        point(k,0,10,10,"Teal",-16)


def wrapped(k, first, last, width, grip="Leather"):
    k.tube(width,last-first,(0,0,first),9,mat=grip)
    for z in range(first,last,4):
        k.ring(width+1.35,2.1,2,(0,0,z),9,c=.3,mat="Brass" if (z-first)%8==0 else "Steel")


def sceptre(k,m,kind):
    wrapped(k,0,16,3.6,"Wood")
    if kind=="foil":
        k.tube(7,4,(0,0,15),10,r2=4,mat="Brass")
        k.sweep([(2,-1,2),(8,-1,4),(12,-1,11),(6,-1,16)],1.6,7,mat="Brass")
        crystal(k,(0,0,18),(0,0,54),3,m,4)
        point(k,0,16,4.1,"Teal",-5)
    elif kind=="sabre":
        k.box((18,7,4),(0,0,16),c=.7,mat="Brass")
        folded(k,[(-4,15),(4,16),(8,52),(-2,38)],6,m,RX(90))
        for z in (19,23,27):k.ring(4,2,1.8,(0,0,z),9,mat="Kelp")
        point(k,0,16,4,"Teal",-4)
    elif kind=="katana":
        k.tube(8,3,(0,0,15),8,mat="Brass")
        path=[(0,0,16),(-1,0,28),(3,0,46),(9,0,53)]
        k.sweep(path,[5,5,4,.45],6,flat=.56,mat=m)
        k.sweep([(x+3,-2,z) for x,y,z in path],(1.3,1.1,.4),5,mat="Shell")
        k.ball((9,9,6),(0,0,2),8,4,mat="Coral")
    elif kind=="barb":
        folded(k,[(-11,18),(-3,26),(0,47),(10,15),(0,21)],6,m,RX(90))
        crystal(k,(4,0,22),(14,0,10),4,m)
        loop(k,1,4,4,"Brass",1.6,-2)
        point(k,0,23,6,"Teal",-4)
    elif kind=="urchin":
        k.tube(3,15,(0,0,13),9,mat=m)
        k.ball(18,(0,0,31),11,6,mat="Ink")
        for i in range(9):
            a=i*40
            crystal(k,polar(6,a,30),polar(14,a,28+9*(i%2)),2.8,m)
        for i in range(4):crystal(k,polar(5,i*90,35),polar(7,i*90,46),2.7,"Teal")
        point(k,0,31,6,"Crystal",-9)


def sculpt(k,name):
    m=k.main
    face=RX(90)
    if name=="BaleenCrown":
        crown(k,m,"whale")
    elif name=="GreenPenny":
        k.tube(15,6,seg=16,c=.7,M=T(0,3,16) @ face,mat=m)
        loop(k,0,16,13,"Teal",1.8,-3)
        for i in range(6):
            a=math.radians(i*60)
            k.rivet((10*math.cos(a),-3,16+10*math.sin(a)),(0,-1,0),1.5,mat="Brass")
        k.plate([(0,7),(6,15),(0,26),(-6,15)],4,M=T(0,-4,0) @ face,c=.7,mat="Kelp")
        point(k,0,16,6,"Teal",-6)
    elif name=="SilverOar":
        k.tube(2.9,31,(0,0,14),9,mat="Wood")
        k.box((12,7,5),(0,0,44),c=1,mat="Brass")
        for h in (24,28,38):k.ring(4,2,2,(0,0,h),9,mat=m)
        folded(k,[(-10,1),(10,1),(7,18),(0,25),(-8,17)],6,m,face)
        k.plate([(-4,3),(5,3),(0,13)],2,M=T(0,-4,0) @ face,mat="Ink")
    elif name=="PorcelainHorn":
        path=[(-7,0,1),(-8,0,12),(-5,0,24),(3,0,35),(15,0,41)]
        k.sweep(path,(10,10,7,4,.25),10,mat=m)
        for z,r in ((3,11),(9,11),(17,9)):
            k.torus(r,1.6,(-7,0,z),12,5,mat="Brass")
        for x,z in [(-7,13),(-4,20),(2,28)]:k.rivet((x,-8,z),(0,-1,0),1.9,mat="Amber")
    elif name=="PoppyPistil":
        k.sweep([(0,0,0),(-3,1,8),(0,0,21)],(3,2,4),8,mat="Kelp")
        for i in range(7):
            k.plate([(-3,0),(4,0),(9,13),(0,17),(-8,11)],3,c=.8,M=RZ(i*360/7) @ T(0,-4,18) @ RX(124),mat=m)
        k.lathe([(4,20),(8,29),(6,35),(8,37)],12,mat="Ink")
        rivets(k,8,6,37,"Amber",1.6)
        k.ball(7,(0,0,37),9,5,mat="Teal")
    elif name=="NorthFoil":
        sceptre(k,m,"foil")
    elif name=="VelvetAntenna":
        for s in SIDES:
            k.sweep([(0,0,0),(s*2,0,12),(s*8,0,29),(s*6,0,42)],(2,3,2,.65),7,mat="Brass")
            for i in range(6):
                x=s*(2+i)
                spur(k,[(x,0,10+i*4),(x+4*s,-1,11+i*4),(x+6*s,-1,14+i*4),(x+7*s,1,19+i*4)],2,m,.6)
            k.ball(6,(s*6,0,42),8,5,mat="Amber")
        point(k,0,6,7,"Glass",-2)
    elif name=="VotiveHalo":
        loop(k,0,18,17,m,3)
        loop(k,0,18,12,"Shell",1.5)
        for i in range(8):
            t=i*math.pi/4
            k.ball(5,(15*math.cos(t),-2,18+15*math.sin(t)),8,4,mat="Amber" if i%2 else "Glass")
        k.tube(4,14,(0,0,2),10,mat="Linen")
        spur(k,[(0,0,15),(1,0,19),(-1,0,23),(2,0,28)],4,"Amber")
    elif name=="CraneHook":
        k.sweep([(-11,0,41),(-13,0,21),(-9,0,8),(1,0,3),(12,0,7),(17,0,18),(15,0,29)],
                (6,5,6,6,5,3,.8),9,mat=m)
        loop(k,-11,43,8,"Brass",2.6)
        k.ring(7,3,5,(-11,0,31),10,mat="Brass")
        crystal(k,(16,0,19),(6,0,13),4.7,"Steel")
        k.torus(5,1.2,seg=9,M=T(15,0,12) @ RY(26),mat="Brass")
        point(k,-11,29,6,"Teal",-5)
    elif name=="DynamoFin":
        k.sweep([(-17,0,2),(0,0,6),(17,0,28)],(4,5,1),7,mat="Steel")
        for i in range(4):
            x,h=-17+i*6,4+i*3
            folded(k,[(x,h),(x+7,h-2),(x+13,h+14),(x+3,h+18)],4,m if i%2==0 else "Glass",T(0,-i*.85,0) @ face)
        point(k,-4,9,9,"Teal",-4)
    elif name=="LilyTongue":
        k.lathe([(7,1),(14,3),(11,6),(6,7)],11,mat=m)
        for s in SIDES:
            folded(k,[(-3,-2),(8,-6),(17,0),(9,7)],3,"Kelp",RZ(90+64*s) @ T(2,0,3) @ RY(-29))
        k.ball((17,17,9),(2,0,7),10,6,mat="Kelp")
        path=[(9*math.cos(i*.3),9*math.sin(i*.3),7+i*.65) for i in range(32)]
        k.sweep(path,(3,4,3,2),7,mat="Coral")
        x,y,z=path[-1]
        k.ball((10,8,12),(x,y,z),10,5,mat="Amber")
        rivets(k,6,10,6,"Teal",1.7)
    elif name=="NoonFang":
        k.sweep([(0,0,40),(-3,0,31),(-2,0,16),(8,0,0)],(7,8,5,.23),8,mat=m)
        k.ring(9,4,6,(-2,0,31),10,mat="Basalt")
        loop(k,-2,37,6,m,1.7,-1)
        point(k,-2,32,8,"Amber",-9)
    elif name=="MarbleChisel":
        k.tube(5,21,(0,0,28),8,c=.7,mat="Wood")
        k.tube(7,3,(0,0,46),9,mat="Brass")
        k.plate([(-7,1),(7,1),(4,16),(4,29),(-4,29),(-4,16)],7,c=1,M=face,mat=m)
        k.box((15,8,3),(0,0,2),c=.5,mat="Steel")
        for z in (27,31):k.ring(6,3,3,(0,0,z),9,mat="Brass")
    elif name=="BasaltPlume":
        k.sweep([(0,0,1),(0,0,21),(4,0,45)],(2,2,1),7,mat="Steel")
        for s in SIDES:
            for i in range(5):
                x=i*.9
                z=8+i*5
                folded(k,[(x,z),(x+s*9,z+2),(x+s*(16-i),z+12),(x,z+6)],4,m if i!=3 else "Shell",face)
        k.ring(4,2,4,(0,0,4),8,mat="Brass")
    elif name=="SulfurGland":
        k.lathe([(5,0),(13,8),(14,17),(8,26),(4,34)],10,lobe=lambda a,t:1+.1*math.cos(a*4),mat=m)
        for s in SIDES:
            spur(k,[(s*3,0,0),(s*9,0,5),(s*14,0,17),(s*10,0,31)],4,"Cinder")
        k.torus(8,2,(0,0,25),10,mat="Rust")
        k.tube(5,9,(0,0,30),8,mat="Brass")
        point(k,0,13,6,"Teal",-13)
    elif name=="SpiralCone":
        k.lathe([(2,0),(9,7),(12,16),(9,29),(3,40)],9,mat=m)
        for i in range(19):
            radius=6+4*math.sin(math.pi*i/19)
            k.ball((10,8,12),polar(radius,i*137,6+i*1.4),7,4,mat="Kelp" if i%3 else "Shell")
        crystal(k,(0,0,32),(0,0,44),5,"Teal")
    elif name=="RubySpine":
        k.lathe([(5,0),(9,9),(10,18),(6,29),(.1,43)],7,spin=18,mat=m)
        for s in SIDES:
            crystal(k,(s*3,0,4),(s*11,0,26),4,m)
            crystal(k,(s*4,-4,7),(s*6,-6,19),3,"Crystal")
        k.ring(11,4,5,(0,0,6),8,mat="Brass")
        point(k,0,17,8,"Amber",-8)
    elif name=="FoldedFlag":
        k.tube(2.4,42,(-10,0,0),8,mat="Wood")
        k.ball(7,(-10,0,42),8,4,mat="Brass")
        for i in range(3):
            frame=T(-11+9*i,(i%2)*4,17) @ RZ(24 if i%2==0 else -24) @ face
            folded(k,[(0,0),(12,2-i),(12,21-i),(0,21)],3,m,frame)
            k.plate([(1,6),(10,10),(1,14)],2,M=frame @ T(0,0,2),mat="Ink")
    elif name=="BrimmingJar":
        k.lathe([(7,0),(10,3),(15,17),(13,24),(7,31),(10,35),(11,40),(6,40),(6,32)],14,mat=m)
        for z,r in ((2,11),(19,16),(36,12)):k.ring(r,3,3,(0,0,z),14,c=.4,mat="Brass")
        k.ball((15,15,5),(0,0,39),12,5,mat="Teal")
        for s in SIDES:loop(k,s*11,27,6,"Steel",2.1)
        for a in range(0,360,45):k.rivet(polar(15,a,14),polar(1,a),2,mat="Teal")
    elif name=="GlassAnvil":
        k.box((32,21,7),(0,0,2),c=1.3,taper=(.68,.70),mat="Steel")
        k.box((20,14,21),(0,0,6),c=2.2,taper=(.71,.78),mat=m)
        k.box((34,22,9),(1,0,23),c=1.8,mat=m)
        k.sweep([(-9,0,28),(-20,0,26),(-29,0,30)],(7,6,.3),8,mat=m)
        k.box((36,21,3),(0,0,21),c=.7,mat="Brass")
        point(k,2,15,8,"Teal",-8)
    elif name=="WhalersBarb":
        sceptre(k,m,"barb")
    elif name=="SailSpindle":
        k.tube(3,42,(0,0,0),9,mat="Wood")
        k.lathe([(4,5),(11,9),(10,15),(6,33),(3,37)],11,mat=m)
        for i in range(9):
            k.torus(10-i*.61,1.4,(0,0,11+i*2.5),12,5,mat="Cloth" if i in (1,7) else m)
        for z in (5,36):k.tube(8,3,(0,0,z),11,c=.45,mat="Brass")
    elif name=="UrchinSceptre":
        sceptre(k,m,"urchin")
    elif name=="AmberWing":
        frame=face
        pts=[(-12,1),(2,6),(13,24),(14,36),(6,44),(-5,41),(-13,19)]
        folded(k,pts,6,m,frame)
        k.sweep([(x,-2,z) for x,z in pts+[pts[0]]],1.8,6,mat="Rust")
        for i in range(3):
            k.sweep([(-10,-4,5),(-6+i*2,-4,18),(-7+i*9,-4,36)],(2,1,.5),5,mat="Brass")
        point(k,-7,9,6,"Ink",-5)
    elif name=="ChalkHorn":
        path=[(14*math.cos(i*.32),i*.5,23+15*math.sin(i*.32)) for i in range(23)]
        k.sweep(path,(9,8,5,.35),9,mat=m)
        for p in path[1:15:3]: k.ball(14,p,8,5,mat="Shell")
        k.tube(8,10,(14,0,19),9,mat="Brass")
        point(k,14,22,7,"Teal",-8)
    elif name=="EclipseLens":
        loop(k,0,18,16,"Brass",2.3)
        k.ball((30,11,30),(0,0,18),15,8,mat=m)
        k.ball((26,9,26),(4,-4,19),12,7,mat="Ink")
        for i in range(5):
            k.rivet((-10+i*5,-4,6-abs(2-i)),(0,-1,0),1.3,mat="Glass")
        point(k,0,1,6,"Amber",-3)
    elif name=="PumiceCore":
        k.ball((33,27,34),(0,0,17),10,6,mat=m)
        for i in range(9):
            a=i*40
            k.ball(11,polar(11,a,14+5*(i%2)),7,4,mat="Slate")
        k.torus(9,3,(0,0,30),10,6,mat=m)
        k.ball((12,12,6),(0,0,30),10,5,mat="Amber")
        for i in range(4):k.rivet(polar(14,i*90,11),polar(1,i*90),2.5,mat="Cinder")
    elif name=="IndigoBobbin":
        k.tube(5,44,(0,0,0),10,mat="Wood")
        for h in (4,35):k.tube(13,4,(0,0,h),11,c=.8,mat="Brass")
        k.tube(10,29,(0,0,7),12,mat=m)
        path=[(11*math.cos(i*.45),11*math.sin(i*.45),8+i*.41) for i in range(66)]
        k.sweep(path,1.7,6,mat="Ink")
        k.sweep([(3,-11,34),(6,-12,18),(11,-9,2)],(1.1,1.1,.5),6,mat="Teal")
    elif name=="ReedSabre":
        sceptre(k,m,"sabre")
    elif name=="FrostProw":
        hull=[(0,-14),(18,2),(16,11),(-16,11),(-18,2)]
        k.plate(hull,9,at=(0,0,10),c=1.2,mat="Wood")
        for s in SIDES:
            folded(k,[(0,3),(s*17,10),(s*15,28),(0,35)],5,m,T(0,-11,0) @ RZ(35*s) @ face)
            crystal(k,(s*9,-5,14),(s*16,-6,29),3.4,"Glass")
        k.tube(3,29,(0,-14,5),8,mat="Steel")
        point(k,0,19,7,"Glass",-16)
    elif name=="SingingConch":
        path=[]
        for i in range(42):
            t=i/41
            # Keep the inner lip wider than the tube so it cannot fold over at the apex.
            r=5.5+t*11
            path.append((r*math.cos(t*11),r*math.sin(t*11),35-t*25))
        k.sweep(path,(2.8,6,9,12),10,mat=m)
        for i in range(5):
            x,y,z=path[25+i*3]
            crystal(k,(x,y,z),(x*1.45,y*1.45,z+9),3.8,"Bone")
        x,y,z=path[-1]
        loop(k,x,z,11,"Brass",2.2,y=y)
        k.ball((15,6,15),(x,y-4,z),12,5,mat="Ink")
        point(k,x,z,7,"Teal",y-7)
    elif name=="SawtoothCrown":
        crown(k,m,"shark")
    elif name=="OysterLatch":
        loop(k,0,23,11,"Steel",3.7)
        k.box((26,14,21),(0,0,0),c=2.5,taper=(.86,1.0),mat=m)
        k.box((28,16,3),(0,0,16),c=1.2,mat="Brass")
        point(k,0,10,12,"Glass",-8)
        for x in (-9,9):k.rivet((x,-7,4),(0,-1,0),2,mat="Steel")
    elif name=="AntlerRod":
        wrapped(k,0,16,3.7,m)
        k.tube(4,21,(0,0,14),8,mat=m)
        for s in SIDES:
            path=[(0,0,18),(s*9,0,22),(s*13,0,31),(s*11,0,42)]
            k.sweep(path,(4,3,2,.3),7,mat=m)
            for i in range(2):crystal(k,(s*(5+i*6),0,21+i*6),(s*(5+i*9),0,32+i*7),2.2,"Brass")
        crystal(k,(0,0,29),(0,0,50),4.5,"Glass")
        point(k,0,19,6,"Teal",-4)
    elif name=="CometShard":
        k.lathe([(1,0),(9,11),(12,23),(6,29),(2,33)],8,mat=m)
        for i in range(6):
            x,y,z=polar(9,i*60,18)
            crystal(k,(x,y,z),(x+4,y,37+8*(i%2)),3.7,m if i%2 else "Glass")
        point(k,0,17,10,"Glass",-11)
    elif name=="WorldLink":
        path=[(11*math.cos(i*math.pi/9),0,22+19*math.sin(i*math.pi/9)) for i in range(19)]
        k.sweep(path,4.2,9,mat=m)
        for s in SIDES:
            k.tube(5.7,9,(s*11,0,17),8,mat="Brass")
            k.rivet((s*11,-5,22),(0,-1,0),2,mat="Teal")
        k.box((23,6,5),(0,0,19),c=1,mat=m)
    elif name=="SootCollar":
        k.ring(17,4,12,(0,0,3),14,c=.8,mat=m)
        for h in (3,14):k.torus(16,2,(0,0,h),14,6,mat="Leather")
        for a in range(0,360,45):crystal(k,polar(15,a,8),polar(21,a,14),3,"Steel")
        point(k,0,9,10,"Amber",-18)
    elif name=="ThornVeil":
        k.lathe([(17,0),(12,15),(13,28),(8,34),(2,36)],24,lobe=lambda a,t:1+.14*math.sin(a*6+t*5),mat=m)
        k.ball((19,10,23),(0,-8,18),10,6,mat="Ink")
        k.torus(12,2,(0,0,28),13,6,mat="Kelp")
        for a in range(0,360,40):
            crystal(k,polar(12,a,27),polar(17,a+15,36),3,"Kelp")
        for s in SIDES:k.ball(5,(4*s,-13,21),8,4,mat="Teal")
        point(k,0,29,8,"Coral",-14)
    elif name=="BoneWhistle":
        k.lathe([(7,0),(8,4),(5,9),(6,22),(5,31),(7,36),(4,43)],9,mat=m)
        for z in (7,31):k.ring(7,2,3,(0,0,z),9,c=.7,mat="Brass")
        for i in range(3):k.ball((4,3,4),(0,-5,13+6*i),7,4,mat="Ink")
        loop(k,6,34,5,"Rust",1.7,angle=25)
        k.tube(3,1,(0,0,43),8,mat="Ink")
    elif name=="PrisonLens":
        k.ball((26,13,31),(0,0,18),11,6,mat=m)
        for x in (-12,-6,0,6,12):
            h=29-abs(x)*.45
            k.tube(1.8,h,(x,-7,18-h*.5),7,mat="Steel")
        for z in (5,31):k.box((31,16,5),(0,0,z),c=1,mat="Brass")
        loop(k,0,36,5,"Rust",2)
        point(k,0,18,7,"Crystal",-10)
    elif name=="SailNeedle":
        k.lathe([(.2,0),(2.5,19),(3.2,38)],8,mat=m)
        loop(k,0,41,5,m,2.1)
        k.sweep([(-2,6,44),(0,0,40),(6,-5,31),(8,-1,22),(0,1,17),(-8,1,23)],2,7,mat="Linen")
        for z in (31,34):k.ring(4,2,1.7,(0,0,z),8,mat="Brass")
    elif name=="SunkenDiadem":
        crown(k,m,"frost")
    elif name=="BaleenSextant":
        path=[(21*math.cos(math.radians(t)),0,29+21*math.sin(math.radians(t))) for t in range(217,326,6)]
        k.sweep(path,3,7,mat=m)
        for i,p in enumerate(path):
            if i%2==0:k.rivet((p[0],-3,p[2]),(0,-1,0),1.7,mat="Brass")
        for x,y,z in [path[0],path[-1],path[6]]:
            k.sweep([(0,0,30),(x,y,z)],(2.3,2.4),8,mat="Brass")
        k.sweep([(-13,0,36),(13,0,27)],(3.4,4.7),10,mat=m)
        point(k,0,29,8,"Teal",-4)
    elif name=="WestNeedle":
        folded(k,[(0,0),(6,21),(0,48),(-6,21)],6,m,face)
        k.plate([(0,3),(3,21),(-2,21)],2,M=T(0,-4,0) @ face,mat="Ink")
        loop(k,0,24,11,"Steel",2)
        k.box((24,3,2),(0,-2,22),c=.55,mat="Brass")
        point(k,0,23,8,"Amber",-5)
    elif name=="SpiralTusk":
        k.lathe([(8,0),(9,11),(7,24),(4,37),(.1,51)],11,mat=m)
        path=[]
        for i in range(75):
            z=3+i*.60
            r=min(8+z/11,9-2*(z-11)/13,7-3*(z-24)/13,4-3.9*(z-37)/14)
            path.append((r*math.cos(i*.37),r*math.sin(i*.37),z))
        k.sweep(path,(1.8,1.4,.3),6,mat="Glass")
        k.ring(10,3,5,(0,0,2),10,mat="Steel")
        rivets(k,5,8,7,"Teal",1.3)
    elif name=="AstralEgg":
        k.lathe([(5,1),(12,9),(14,20),(10,30),(5,35),(.5,37)],13,mat=m)
        for i in range(3):
            k.torus(14,1.4,seg=17,M=T(0,0,18) @ RZ(i*120) @ RX(32),mat="Brass")
            k.ball(5,polar(15,i*120,19),9,4,mat="Amber")
        k.lathe([(13,0),(10,4),(13,7)],12,mat="Starstone")
    elif name=="StoneKatana":
        sceptre(k,m,"katana")
    elif name=="LostSun":
        k.ball((25,16,25),(0,0,21),12,8,mat="Amber")
        loop(k,0,21,14,m,2.7)
        for i in range(12):
            frame=T(0,0,21) @ face @ RZ(i*30)
            folded(k,[(-4,12),(3,12),(0,25 if i%2 else 21),(-3,17)],4,m,frame)
        loop(k,0,21,7,"Ink",1.6,-7)
        k.ball(9,(0,-8,21),9,6,mat="Starstone")
    else:
        raise KeyError(name)


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("--mesh-only")
    options=parser.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])
    kc.reset_scene()
    folder=os.path.join(kc.ROOT,"Art","Export")
    reports=os.path.join(kc.ROOT,"Saved","Gatekeepers")
    os.makedirs(reports,exist_ok=True)
    rows=kc.read_mesh_list(os.path.join(SRC,"GloamMeshListSeaKeepers.inl"))
    jobs=[]
    names=[]
    for row in rows:
        mesh=row["name"]
        if not mesh.startswith("SM_GK_Token"):
            continue
        part=mesh[len("SM_GK_Token"):]
        if options.mesh_only and part!=options.mesh_only: continue
        k=kc.Kit(mesh,row["mat"])
        sculpt(k,part)
        k.fit(row["size"],row["pivot"],warn=float("inf"))
        obj=k.finish(rays=12)
        corrected_uv(obj,k.mats)
        assert max(abs(x-y) for x,y in zip(obj.dimensions,row["size"]))<.05, mesh
        assert 0 in {face.material_index for face in obj.data.polygons},mesh
        assert obj.data.uv_layers and obj.data.color_attributes["Col"]
        if options.mesh_only:
            obj.data.calc_tangents()
            assert all(math.isfinite(w.tangent.length) and w.tangent.length>.95 for w in obj.data.loops),mesh
            assert min(p.area for p in obj.data.polygons)>1.e-5,mesh
            obj.data.free_tangents()
        kc.export_fbx([obj],os.path.join(folder,mesh+".fbx"))
        icon="T_Icon_Part_"+part
        jobs.append((icon,recipe(sculpt,part,row["mat"],len(jobs),"SeaKeepers")))
        names.extend([mesh,icon])
    if options.mesh_only:
        assert len(jobs)==1,options.mesh_only
        with open(os.path.join(kc.ROOT,"Saved","aurora_token_repair.txt"),"w",encoding="utf-8") as f:
            f.write(names[0]+"\n")
        return
    assert len(jobs)==48
    issues=previews(jobs,folder,reports,"sea_tokens.png",8)
    assert not issues,issues
    with open(os.path.join(kc.ROOT,"Saved","aurora_sea_tokens.txt"),"w",encoding="utf-8") as f:
        f.write("\n".join(names)+"\n")


if __name__=="__main__":
    main()
