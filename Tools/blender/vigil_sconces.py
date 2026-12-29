"""Companion lights of the outer coast. +X faces the room. The level builder treats
the 60 by 100 by 116 centimetre envelope as a maximum, even on narrower designs.
Run with python Tools/blender_gate.py -- --python-exit-code 1 --python Tools/blender/vigil_sconces.py
"""
import os, sys
from math import sin, cos, pi, tau, radians

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from vigil_coast import kc, ki, OUT, SHEETS, regions, stones, partial, lantern
from kit_common import T, RX, RY, RZ, curve

BRASS = "Brass"
SIDES = (-1, 1)
WHITE = "Glow"
GOLD = "Amber"
IRIS = "Crystal"
GREEN = "Teal"


def branch(k, points, radii, m, seg=7, count=13, **kw):
    k.sweep(curve(points, count), radii, seg, mat=m, **kw)


def globe(k, p, size, m, **kw):
    k.ball(size, p, rows=6, seg=11, mat=m, **kw)


def rim(k, p, radius, thickness, m=BRASS, tilt=0):
    k.ring(radius, thickness, thickness*1.6, M=T(*p) @ RY(90) @ RX(tilt), seg=20, mat=m)


def foot(k, m):
    k.lathe([(0,0), (26,0), (28,4), (26,8), (24,9), (21,13), (21,16), (0,16)],
            seg=12, mat=m)
    k.ring(27, 4, 3, (0,0,7), seg=12, mat=BRASS)


def ash_quay(k):
    # A cast iron cup with a pierced cheek, dog irons and a three-coloured flame.
    k.lathe([(0,12),(14,12),(11,24),(12,32),(22,43),(28,46),(27,52),(0,52)], 12, mat="Rust")
    k.ring(27, 4, 7, (0,0,47), mat=BRASS)
    for i in range(10):
        a = i * tau/10
        k.sweep([(cos(a)*r,sin(a)*r,z) for r,z in ((24,45),(25,59),(28,70),(33,76))],
                [3,3,2,0.2], 6, mat="Basalt")
    for j in SIDES:
        branch(k, [(0,j*19,38),(0,j*42,53),(0,j*46,89)], [6,5,1], "Rust")
        for h in (54,64,74):
            k.sweep([(0,j*42,h),(0,j*34,h+11)], [3,0.4], 6, mat=BRASS)
    for i, (x,y,h) in enumerate(((0,-14,92),(-5,10,113),(9,6,79),(12,-10,85))):
        branch(k, [(x,y,47),(x+1,y,62),(x-3,y-7,h-16),(x,y+3,h)],
               [8,12,6,.25], GOLD if i in (1,3) else "Cinder", flat=.78)


def pearl_court(k):
    # A ridged fan of calcified nacre opening behind a cold pearl.
    k.lathe([(0,14),(18,14),(8,25),(16,35),(0,35)], 10, mat=BRASS)
    for j in range(-5,6):
        a = j * .212
        h = 74-17*abs(j/5)**2
        b = T(-6,0,32) @ RX(-a*180/pi) @ RY(-14)
        k.lathe([(0,0),(4,8),(8,h*.67),(7,h*.9),(5,h*.96),(0,h)], 9,
                M=b, mat="Shell")
        k.sweep([(6,0,7),(8,0,h*.63),(6,0,h*.93)], [1.1,1.6,.5], 5, M=b, mat=BRASS)
        if j%2 == 0: globe(k,(0,0,h-3),5,WHITE,M=b)
    for j in range(7):
        k.ball((9,9,34), seg=8, rows=6, M=RZ(180*(j/6-.5)) @ T(17,0,42) @ RY(33), mat="Shell")
    globe(k,(4,0,59),37,WHITE)
    rim(k,(4,0,59),24,2.3,IRIS)


def black_orchard(k):
    # Twin curling boughs and hollow, illuminated berries.
    for j in SIDES:
        branch(k, [(0,0,14),(j*6,j*8,33),(-5,j*3,61),(0,j*32,89),(6,j*42,102)],
               [11,9,6,4,.2], "Wood")
        branch(k, [(0,j*16,75),(2,j*8,93),(4,j*14,108),(3,j*20,111)], [5,3,2,.3], "Wood")
        branch(k, [(0,0,34),(-3,j*29,45),(2,j*41,65)], [7,5,.2], "Wood")
        for n,(y,z) in enumerate(((29,89),(25,43),(12,101))):
            p = (3,j*y,z)
            k.sweep([p,(8,j*y,z-13)], 1.5, 6, mat="Kelp")
            globe(k, (8,j*y,z-17), (14,15,18), GREEN if n!=1 else IRIS)
            k.ball((11,25,5),seg=9,rows=5,M=T(2,j*(y+5),z-5) @ RX(j*27),mat="Kelp")
        for n in range(3):
            k.sweep([(0,j*(10+n*8),69+n*7),(2,j*(19+n*8),64+n*7)], [2.8,.35], 5, mat="Wood")


def white_ferry(k):
    # The lantern carried by a swan-neck figurehead.
    k.lathe([(0,15),(15,15),(7,29),(16,39),(0,40)],12,mat="Ice")
    globe(k,(1,5,47),(38,58,33),"Ice")
    branch(k, [(0,-11,49),(0,-33,68),(0,-32,93),(0,-17,99)], [13,9,7,6], "Ice")
    globe(k,(0,-17,99),(16,20,14),"Ice")
    k.sweep([(0,-11,99),(3,-1,93)],[5,.8],7,mat=BRASS)
    for s in SIDES:
        globe(k,(6*s,-15,102),4,WHITE)
        for i in range(5):
            k.sweep([(s*10,3,46),(s*16,20,58),(s*(17-i*2),35+i*2,101-i*10)],
                    [5,7,.2],6,flat=.55,mat="Ice" if i%2==1 else WHITE)
    for r,z in ((11,59),(10,80)): k.ring(r,6,4,(3,0,z),seg=8,mat=BRASS)
    globe(k,(3,0,70),(18,18,22),GREEN)
    k.sweep([(3,0,78),(3,0,95)],1.6,6,mat=BRASS)


def brass_abbey(k):
    # A suspended reliquary with a fluted, many-windowed dome.
    for s in SIDES:
        branch(k, [(0,14*s,12),(0,37*s,35),(0,37*s,72),(0,22*s,95),(0,0,105)],
               [7,5,4,3,2], "Steel")
        for i in range(2):
            k.lathe([(5,0),(7,8),(5,14),(0,38)], 7, (0,s*(38+i*7),57-i*11),mat=BRASS)
    k.lathe([(0,21),(19,32),(26,53),(20,62),(0,64)],14,mat=BRASS)
    k.lathe([(0,56),(19,56),(19,78),(0,82)],16,mat=GOLD)
    for i in range(8):
        a=i*tau/8
        k.sweep([(cos(a)*r,sin(a)*r,z) for r,z in ((24,52),(21,66),(20,78),(4,88))],
                [3,3,2,1],6,mat=BRASS)
    k.lathe([(0,76),(23,76),(23,80),(11,85),(6,91),(3,104),(0,116)],
            16, mat=BRASS, lobe=lambda a,t:1+.08*cos(a*8))
    k.ring(25,4,4,(0,0,46),mat="Steel")
    rim(k,(24,0,46),7,2,"Steel")
    globe(k,(24,0,46),9,GOLD)


def moon_market(k):
    # Curved crescent suspending three coins on fine wires.
    pts = [(0,cos(a)*37,64+sin(a)*37) for a in [radians(51+j*254/25) for j in range(26)]]
    for n in (-1,0,1):
        k.sweep([(n*6,y,z) for x,y,z in pts],lambda t: .5+(10 if n==0 else 8)*sin(pi*t)**1.1,
                8,mat=IRIS if n==0 else BRASS)
    for y,z,r,tip in [(-9,65,11,98),(12,53,8,96),(36,82,9,100)]:
        k.sweep([(4,y,tip),(4,y,z+r*.72)],1,6,mat=BRASS)
        rim(k,(4,y,z),r,4,BRASS)
        globe(k,(6,y,z),r,IRIS)
    k.sweep([(0,14,97),(6,36,100),(2,45,96)],[3,2,.3],6,mat=BRASS)
    k.lathe([(0,14),(19,14),(13,23),(5,29),(0,29)],12,mat="Wood")


def coral_grave(k):
    # Coral and the brass skeleton of a reef fish.
    for s in SIDES:
        branch(k, [(-8,8*s,9),(-7,27*s,42),(-8,24*s,73),(-10,32*s,105)],
               [10,8,6,3], "Coral")
        for n in range(3):
            y,z = 25,38+n*18
            branch(k,[(-9,s*y,z),(-8,s*41,z+2),(-8,s*42,z+18)],[6,5,3],"Coral")
            globe(k,(-8,s*42,z+18),7,GREEN)
        branch(k,[(-10,s*26,84),(-9,s*10,90),(-8,s*7,109)], [5,4,2], "Bone")
    globe(k,(9,-21,62),(19,27,29),"Bone")
    globe(k,(17,-24,67),8,GREEN)
    k.sweep([(8,-20,62),(8,30,62)],[4,2],6,mat="Bone")
    for y in (-10,0,10,20):
        for s in SIDES: k.sweep([(9,y,62),(9,y+7,62+s*(15-y/4))],[3,.3],6,mat=BRASS)
    for s in SIDES:
        k.sweep([(8,27,62),(8,43,62+18*s)],[3,6],6,flat=.5,mat="Bone")
    k.sweep([(3,0,13),(4,0,62)],[4,2],8,mat=BRASS)


def storm_loom(k):
    # A lightning shuttle hangs between a bank of stretched warp wires.
    for s in SIDES:
        k.lathe([(0,13),(15,13),(11,25),(6,35),(6,92),(8,96),(0,116)], 8, (0,32*s,0), mat=BRASS)
        for z in range(44,82,8): k.ring(12,6,5,(0,32*s,z),seg=10,mat="Steel")
        globe(k,(0,32*s,99),16,WHITE)
    for z in (22,90):
        k.box((14,81,9),(0,0,z),c=2,mat="Steel")
    for y in range(-20,21,8):
        k.sweep([(-4,y,20),(-4,y,90)],1.3,5,mat=BRASS)
    k.sweep([(10,14,98),(10,-14,59),(10,10,66),(10,-12,24)],[.3,6,6,.25],6,mat=GREEN)
    for y,z in ((-14,59),(10,66)): globe(k,(9,y,z),11,GREEN)


def pale_library(k):
    # Splayed pages and an enormous feather pen.
    for n in range(3):
        k.book((44,57,10),M=T(0,0,17+n*10) @ RZ(23-18*n),mat="Paper")
    for s in SIDES:
        for n in range(4):
            tilt=.4+.23*n
            k.sheet(lambda u,v: (47*(u-.5),s*(v*43*cos(tilt)+2),
                                 39+v*43*sin(tilt)+6*sin(pi*v)+2.8*sin(pi*u)),
                    6,9,t=1.5,mat="Paper" if n<3 else WHITE)
        k.sweep([(21,0,42),(21,s*39,56)],1.6,6,mat=BRASS)
    k.sweep([(-22,21,52),(-13,-23,114)],[2,1.2],6,mat=BRASS)
    for i in range(7):
        y,z=7-i*4,72+i*6
        for s in SIDES:
            k.sweep([(-19+i,y,z),(-19+i,y+11*s-7,z+9+8*s)],[3.5,.35],6,mat="Paper")
    k.book((14,24,4),M=T(4,-6,93) @ RZ(-34) @ RY(50),mat="Paper")


def hive(k):
    # A honeycomb lantern and the queen's diadem.
    k.lathe([(0,13),(17,14),(11,23),(8,55),(0,57)],10,mat="Rust")
    for i in range(7):
        a=i*tau/6
        y=27*sin(a) if i else 0
        z=56+27*cos(a) if i else 56
        M=T(0,y,z) @ RY(90)
        k.ring(15,3,22,M=M,seg=6,mat=BRASS)
        k.lathe([(0,-10),(12,-10),(13,7),(8,12),(0,14)],seg=6,M=M,mat=GOLD if i%2 else "Cinder")
        if i in (2,3,5): globe(k,(16,y,z-4),(7,7,13),GOLD)
    for i in range(-2,3):
        y=i*12
        k.sweep([(0,y,86-abs(i)*5),(0,y*1.4,108-abs(i)*4)],
            [7,.5],6,mat=BRASS)
        globe(k,(0,y*1.4,108-abs(i)*4),8,GOLD)


def star_prison(k):
    # The iron orbit slices through a crystal star.
    k.lathe([(0,13),(16,15),(7,24),(13,34),(0,34)],10,mat="Starstone")
    for i in range(2):
        M=T(0,0,64) @ RZ(i*48-24) @ RY(90)
        k.ring(41,5,6,seg=24,M=M,mat="Steel")
        k.ticks(41,12,(8,5,10),M=M,mat=BRASS)
    for i in range(8):
        reach=29 if i%2 else 47
        M=T(0,0,64) @ RX(i*45)
        k.sweep([(0,0,2),(0,0,12),(0,0,reach)],[6,9,.08],6,M=M,mat=IRIS)
    globe(k,(0,0,64),31,WHITE)
    for s in SIDES:
        globe(k,(0,s*38,63),13,"Starstone")
        k.sweep([(3,s*23,64),(0,s*42,64)],2,5,mat=BRASS)


def ember_mill(k):
    # A screw press. Molten metal wells from the die.
    for s in SIDES:
        k.box((26,14,78),(0,33*s,51),c=3,mat="Rust")
        for z in (23,72): k.box((31,18,8),(0,33*s,z),c=1,mat=BRASS)
    k.box((38,81,13),(0,0,18),c=2,mat="Steel")
    k.box((33,89,14),(0,0,88),c=2,mat="Steel")
    k.lathe([(0,42),(21,42),(21,52),(14,62),(8,67),(8,116),(0,116)],10,mat="Rust")
    k.ring(20,6,7,(0,0,48),mat=BRASS)
    for z in range(65,115,8):
        k.ring(8,5,4,seg=10,M=T(0,0,z) @ RY(13),mat="Steel")
    k.sweep([(0,-38,109),(0,37,109)],3.5,8,mat=BRASS)
    for s in SIDES:
        globe(k,(0,37*s,109),10,"Rust")
        for z in (18,88): globe(k,(17,s*32,z),7,BRASS)
    k.lathe([(0,23),(24,23),(25,28),(14,33),(16,43),(0,43)],12,mat=GOLD)
    for i in range(3):
        k.sweep([(19,12*(i-1),29),(24,12*(i-1),13+i*3)],[4,1.5],7,mat=GOLD)


def lantern_fen(k):
    # Bracket fungi on a stump, surrounded by rushes.
    for n,(x,y,z,r,m) in enumerate(((0,-5,94,26,GREEN),(5,27,63,20,GOLD),
                                    (2,-31,46,17,GREEN),(-6,23,31,11,GREEN))):
        branch(k,[(0,0,14),(-6,y*.75,z*.52),(x,y,z)],[11,5,8],"Wood")
        k.lathe([(0,-4),(r*.9,0),(r,.19*r),(r*.71,.62*r),(r*.33,.79*r),(0,.82*r)],
                12,(x,y,z),mat="Moss",lobe=lambda a,t:1+.08*sin(4*a))
        k.lathe([(0,-6),(r,-1),(r,2),(0,2)],12,(x,y,z),mat=m)
        for i in range(5):
            a=i*tau/5
            globe(k,(x+r*.67*cos(a),y+r*.67*sin(a),z+r*.62),r*.24,m)
    for i in range(8):
        a=i*tau/8
        h=57+30*sin(3*a)
        k.sweep([(21*cos(a),21*sin(a),11),(18*cos(a),31*sin(a),h*.7),
                 (21*cos(a),44*sin(a),h)],[3,5,.05],5,flat=.54,mat="Moss")


def bone_flats(k):
    # Mammoth mask and recurved teeth.
    k.lathe([(0,12),(13,13),(7,49),(0,55)],10,mat=BRASS)
    globe(k,(0,0,74),(46,62,56),"Bone")
    for s in SIDES:
        globe(k,(17,s*15,74),(14,22,20),"Basalt")
        globe(k,(24,s*15,75),(7,11,8),GOLD)
        branch(k,[(6,s*17,63),(12,s*19,33),(16,s*39,30),(19,s*45,48),(18,s*40,65)],
                [8,6.5,5,3,.3],"Bone")
        k.sweep([(3,s*12,87),(-5,s*33,98),(-12,s*45,113)],[12,7,.4],8,mat=BRASS)
        k.sweep([(16,s*3,67),(16,s*8,40)],[6,4],7,mat="Bone")
    for h in (50,56): k.box((12,18,4),(16,0,h),c=.6,mat=BRASS)
    rim(k,(17,0,91),7,2)
    globe(k,(18,0,91),12,GOLD)


def echo_wells(k):
    # An old speaking trumpet doubles back over the well.
    k.lathe([(0,13),(18,13),(14,24),(27,34),(27,39),(21,39),(21,28),(0,28)],
           13,mat="Slate")
    globe(k,(0,0,30),(46,46,5),GREEN)
    branch(k,[(0,-12,28),(-6,-26,54),(-7,-15,76),(1,9,61),
              (1,30,52),(0,39,73),(0,16,83),(2,0,86)],
           [6,6,7,7,8,9,10,12],BRASS,count=26)
    M=T(0,0,85) @ RY(55) @ RX(24)
    k.lathe([(10,-7),(10,3),(14,9),(23,13),(28,13),(28,17),
             (25,17),(14,12),(6,3),(6,-7)],16,M=M,mat=BRASS)
    k.lathe([(0,3),(9,3),(7,7),(0,9)],12,M=M,mat=WHITE)
    k.ring(27,3,3,M=M @ T(0,0,17),mat=GREEN)
    for s in SIDES:
        k.sweep([(0,s*15,16),(0,s*44,31),(0,s*43,49)],[4,5,1],7,mat="Slate")
        globe(k,(0,s*43,45),8,WHITE)


def needle_sea(k):
    # A breaching narwhal above a crest of sea ice.
    branch(k,[(0,-29,26),(0,-8,30),(0,15,50),(0,11,72),(0,3,80)],
           [5,10,15,16,9],"Ice",seg=10)
    for s in SIDES:
        k.sweep([(0,-26,26),(s*13,-35,32),(s*21,-41,48)],[4,7,.2],7,flat=.45,mat="Ice")
        k.sweep([(s*8,15,56),(s*17,22,55),(s*24,39,44)],[5,7,.3],7,flat=.5,mat="Ice")
        globe(k,(s*10,9,71),7,WHITE)
    k.sweep([(0,5,76),(0,-39,114)],[6,.12],7,mat=WHITE)
    for i in range(6):
        a=i*tau/6
        k.sweep([(13*cos(a),18*sin(a),12),(20*cos(a),27*sin(a),24),
                 (23*cos(a),40*sin(a),33+12*sin(2*a))],[7,10,.2],6,mat=GREEN)
    for i in range(4): globe(k,(13,19+i*5,73+i*8),8-i,GREEN)


def tar_wharf(k):
    # An anchor in a pitch barrel.
    k.lathe([(0,11),(17,11),(23,20),(23,37),(20,45),(0,45)],12,mat="Wood")
    for h in (18,38): k.ring(22,4,5,(0,0,h),seg=12,mat=BRASS)
    k.lathe([(0,42),(21,42),(22,47),(0,48)],12,mat="Basalt")
    k.sweep([(0,0,42),(0,0,96)],[7,4],8,mat="Steel")
    k.sweep([(0,-27,81),(0,27,81)],4.5,6,mat=BRASS)
    rim(k,(0,0,100),11,5,"Steel")
    globe(k,(0,0,100),14,GOLD)
    for s in SIDES:
        branch(k,[(0,0,43),(0,23*s,44),(0,40*s,62)],[6,5,4],"Steel")
        k.sweep([(0,s*37,54),(0,s*37,65),(0,s*43,73)],[5,9,.2],5,mat="Steel")
        globe(k,(0,s*28,81),11,GOLD)
    for i in range(4):
        a=(i-1.5)*.69
        k.sweep([(22*cos(a),22*sin(a),45),(24*cos(a),24*sin(a),24+8*sin(i*2))],[4,2],6,mat="Basalt")


def tide_clock(k):
    # Paired glass bulbs held in a gimbal. The grains run upward.
    rim(k,(0,0,62),44,6,"Steel")
    k.ticks(44,24,(7,3,10),long_every=3,M=T(0,0,62) @ RY(90),mat=BRASS)
    for s in SIDES:
        k.sweep([(0,s*44,62),(0,s*22,62)],5,8,mat=BRASS)
        globe(k,(5,s*43,62),9,IRIS)
        M=T(0,0,62) @ RX(27+90*(s+1))
        k.lathe([(0,0),(3,0),(15,14),(17,21),(14,28),(0,28)],12,M=M,mat="Ice")
        k.lathe([(0,26),(20,26),(21,31),(0,31)],12,M=M,mat=BRASS)
        k.lathe([(0,0),(2,0),(14,15),(17,20),(15,25),(0,25)],12,
                M=M @ T(2,0,0),mat=GOLD if s<0 else IRIS)
        for j in SIDES: k.sweep([(0,j*19,0),(0,j*19,28)],2,6,M=M,mat=BRASS)
    globe(k,(0,0,62),11,GOLD)


def last_light(k):
    # A compass in a corona of gilded rays.
    k.lathe([(0,13),(16,13),(7,25),(7,47),(0,53)],10,mat="Starstone")
    rim(k,(0,0,66),29,5,BRASS)
    for i in range(16):
        M=T(0,0,66) @ RX(22.5*i)
        reach=49 if i%2==0 else 37
        k.sweep([(0,0,26),(0,0,32),(0,0,reach)],[5,6,.15],5,flat=.57,M=M,mat=GOLD if i%2==0 else BRASS)
    globe(k,(0,0,66),(36,48,48),GREEN)
    rim(k,(18,0,66),15,3,WHITE)
    for s in SIDES:
        k.sweep([(22,0,66),(22,-8*s,66+23*s)],[5,.12],5,mat=BRASS)
    globe(k,(24,0,66),8,WHITE)


def sable_delta(k):
    # A perfume bottle of ink floats in a bed of cattails.
    k.lathe([(0,13),(13,13),(23,28),(23,42),(10,57),(8,66),(0,70)],
            12,mat=IRIS,lobe=lambda a,t:1+.09*cos(a*6))
    k.ring(10,5,9,(0,0,64),seg=10,mat=BRASS)
    k.lathe([(0,66),(6,66),(8,73),(6,76),(0,76)],8,mat="Wood")
    for i in range(7):
        y=(i-3)*12
        if i==3: continue
        p=(-8+13*cos(i*2),y,51+14*sin(i*2)+8*i)
        branch(k,[(0,y*.42,12),(-8,y*.85,34),p],[3,2,1],"Kelp")
        globe(k,p,(6,7,23),GOLD if i%2 else BRASS)
    for s in SIDES:
        branch(k,[(8,0,13),(16,s*26,27),(16,s*45,33),(18,s*41,49)],[3,7,4,.2],"Kelp",flat=.45)


def opal_mine(k):
    # A tiny ore car carrying rough-cut opals.
    k.box((39,80,11),(0,0,17),c=2,mat="Steel")
    k.box((45,68,24),(0,0,41),taper=(1.2,1.2),c=2,mat="Rust")
    for h in (32,51): k.box((51,81,5),(0,0,h),c=1,mat=BRASS)
    for s in SIDES:
        for j in SIDES:
            M=T(23*s,25*j,22) @ RY(90)
            k.ring(10,6,8,seg=12,M=M,mat="Steel")
            globe(k,(26*s,25*j,22),9,BRASS)
    for i in range(-2,3):
        h=68-13*abs(i)
        M=T(8*sin(4*i),i*13,45) @ RX(-10*i)
        k.lathe([(0,0),(10,3),(12,h*.65),(8,h*.8),(0,h)],6,M=M,
                mat=IRIS if i%2==0 else GREEN)


def crows_nest(k):
    # A storm petrel stretched across a ship's pennant.
    k.lathe([(0,11),(14,11),(6,47),(0,47)],10,mat="Wood")
    k.box((30,73,6),(0,0,42),c=2,mat=BRASS)
    globe(k,(3,0,64),(32,27,43),"Basalt")
    globe(k,(7,0,84),26,"Basalt")
    k.sweep([(14,0,82),(28,0,79)],[7,.1],6,mat=BRASS)
    for s in SIDES:
        globe(k,(16,s*8,88),6,GOLD)
        k.sweep([(2,s*8,52),(2,s*8,41)],2.5,6,mat=BRASS)
        for i in range(6):
            y=46-i*4
            z=59+i*11
            k.sweep([(-5,s*7,58),(-2,s*24,69+i*2),(-9,s*y,z)],[5,8,.25],6,
                    flat=.6,mat="Basalt" if i%3 else "Steel")
        globe(k,(16,s*26,42),9,GOLD)


def verdant_engine(k):
    # Green shoots wind between meshing bronze wheels.
    k.lathe([(0,13),(14,13),(7,77),(0,80)],10,mat="Rust")
    for i,(y,z,r,t) in enumerate(((-12,48,32,14),(23,78,18,8))):
        M=T(3,y,z) @ RY(90) @ RZ(-2+20*i)
        k.gear(r,t,12,M=M,spokes=5,mat=BRASS)
        globe(k,(10,y,z),r*.60,GREEN)
    for s in SIDES:
        branch(k,[(-8,7*s,14),(-8,38*s,34),(-5,29*s,80),(5,5*s,99)],[8,5,3,.25],"Wood")
        for i in range(3):
            k.ball((9,31-3*i,11),seg=9,rows=5,M=T(11, (30-7*i)*s,77+13*i) @ RX(42*s),mat="Moss")
    globe(k,(7,0,102),17,GREEN)


def rime_temple(k):
    # An incense pot hangs in an arch of carved ice.
    for s in SIDES:
        k.lathe([(0,11),(12,11),(9,28),(6,73),(11,86),(0,86)],8,(0,s*32,0),mat="Ice")
        for z in (26,75): k.ring(10,4,6,(0,s*32,z),seg=8,mat=BRASS)
        k.sweep([(0,0,105),(0,s*32,85),(0,s*48,90)],[6,5,1],6,mat="Ice")
        k.sweep([(0,s*16,48),(0,0,90)],1.5,6,mat=BRASS)
        k.sweep([(0,s*21,88),(0,s*21,61)],[5,.1],6,mat=WHITE)
    k.lathe([(0,18),(7,24),(22,36),(19,46),(14,47),(0,47)],14,mat=BRASS)
    k.ring(20,4,5,(0,0,45),mat=WHITE)
    globe(k,(0,0,48),(29,29,13),GOLD)
    k.lathe([(0,89),(12,89),(6,103),(0,116)],8,mat=BRASS)
    for i in range(3): globe(k,(0,5*sin(2*i),59+9*i),8-2*i,WHITE)


def sunken_throne(k):
    # A coronet raised on six antlers of coral.
    k.lathe([(0,12),(15,15),(9,35),(21,51),(0,51)],10,mat="Shell")
    for i in range(6):
        M=RZ(i*60)
        branch(k,[(7,0,19),(21,0,32),(25,2,56),(20,0,70)],[8,6,5,2],"Coral",M=M)
        k.sweep([(24,0,51),(27,12,68)],[5,.9],6,M=M,mat="Coral")
    k.ring(24,6,16,(0,0,70),seg=12,mat=BRASS)
    k.ring(24,7,4,(0,0,66),seg=12,mat=GOLD)
    for i in range(8):
        M=RZ(i*45)
        z=95 if i%2 else 107
        k.sweep([(23,0,72),(25,0,82),(28,0,z)],[9,7,.6],6,M=M,mat=BRASS)
        globe(k,(28,0,z),10,WHITE,M=M)
    for s in SIDES:
        branch(k,[(0,12*s,13),(0,s*33,20),(0,s*42,55)],[6,4,1],"Coral")
        globe(k,(0,42*s,55),9,WHITE)



EAST = "SableDelta OpalMine CrowsNest VerdantEngine RimeTemple SunkenThrone".split()
KEEPSAKES = "DeltaInk MineOpal CrowQuill MossCog RimeIncense ThroneLace".split()
STONE = "Wood Slate Wood Rust Ice Shell".split()
LAMPS = (
    ash_quay, pearl_court, black_orchard, white_ferry, brass_abbey, moon_market, coral_grave,
    storm_loom, pale_library, hive, star_prison, ember_mill, lantern_fen, bone_flats, echo_wells,
    needle_sea, tar_wharf, tide_clock, last_light, sable_delta, opal_mine, crows_nest,
    verdant_engine, rime_temple, sunken_throne,
)


def delta_heron(k):
    # Court of the sand heron. Long bowed neck, quill crest, a river of ink at its feet.
    k.lathe([(0,46),(78,46),(74,55),(0,55)],16,mat=IRIS)
    for s in SIDES:
        k.sweep([(2,s*31,47),(-16,s*28,114),(2,s*28,186)],[7,6,8],8,mat=BRASS)
        globe(k,(-16,s*28,114),17,BRASS)
        for i in range(3):
            k.sweep([(4,s*31,52),(55,s*(7+23*i),59)],[4,.4],6,mat=BRASS)
        for i in range(4):
            a=(i+1)*.78
            h=98+57*(i%2)+9*i
            k.sweep([(4,42*s,47),(57*cos(a),67*s,80),(79*cos(a),87*s,h)],[4,9,.7],6,flat=.52,mat="Kelp")
    globe(k,(1,0,200),(128,93,87),"Shell")
    for i in range(-3,4):
        k.sweep([(-6,i*9,197),(-62,i*12,193),(-107,i*9,152-5*abs(i))],[11,16,.25],6,mat="Shell")
    branch(k,[(33,0,203),(60,0,242),(11,0,277),(-16,0,326),(18,0,349)],
           [32,22,16,11,16],"Shell",seg=10,count=25)
    globe(k,(22,0,347),(55,37,44),"Shell")
    for s in SIDES:
        globe(k,(29,16*s,352),13,IRIS)
        k.sweep([(7,s*4,354),(-16,7*s,372),(-67,17*s,394)],[6,9,.2],7,mat=BRASS)
        for n in range(6):
            k.sweep([(33,s*28,210),(17-n*6,s*(41+n),230-6*n),(-72-n*4,s*39,218-10*n)],
                     [8,14,.2],8,flat=.68,mat="Shell" if n%3 else BRASS)
    k.sweep([(41,0,342),(62,0,333),(110,0,303)],[11,9,.25],8,mat=BRASS)
    for h,r in ((287,12),(257,7)):
        globe(k,(104,0,h),(r,r,2*r),IRIS)


def opal_geode(k):
    # Split stone pried open by a cutting wheel. The jewel is caught in its teeth.
    for i in range(12):
        a=i*tau/12
        off=sin(i*5.1)
        M=T(0,0,257) @ RX(i*30)
        k.rock((61,66,83+off*24),(-26,0,89),n=13,M=M,mat="Slate")
        k.lathe([(0,46),(21,83),(26,104),(17,133+off*14),(0,151+off*14)],6,
                M=M @ T(1,0,0),mat=IRIS if i%3 else GREEN)
        k.sweep([(14,0,99),(13,0,55),(12,0,30+off*12)],[16,11,.1],6,M=M,mat=GREEN if i%3 else IRIS)
    M=T(24,0,257) @ RY(90)
    k.ring(111,10,14,M=M,seg=24,mat=BRASS)
    k.ticks(108,24,(19,9,17),M=M,mat=BRASS)
    k.lathe([(0,-43),(27,-12),(27,13),(0,43)],7,(30,0,257),mat=IRIS)
    for s in SIDES:
        branch(k,[(6,51*s,45),(0,s*73,89),(-11,61*s,178)],[26,19,19],"Slate")
        for j in range(3):
            k.lathe([(0,0),(22,8),(18,47+13*j),(0,86+j*14)],6,
                    M=T(41-41*j,32*s,53) @ RX(s*(14*j-17)),mat=GREEN if j==1 else IRIS)
        k.sweep([(48,50*s,42),(42,71*s,182)],8,8,mat=BRASS)


def lookout(k):
    # Bell mast, split yardarm, a wind-torn sail and a pair of signal lights.
    k.lathe([(0,45),(35,45),(34,62),(18,79),(8,350),(0,389)],12,mat="Wood")
    for h,r in ((76,20),(140,19),(250,17),(311,14),(358,11)):
        k.ring(r,8,9,(0,0,h),seg=12,mat=BRASS)
    for h in (134,248):
        k.sweep([(0,-99,h),(0,0,h),(0,98,h)],[4,8,4],8,mat="Wood")
    for s in SIDES:
        for j in range(2):
            k.sweep([(-48+89*j,s*53,46),(0,s*92,247)],2.7,5,mat="Steel")
        k.sheet(lambda u,v: (46*sin(v*pi)+7*sin(u*5),s*(11+78*u+6*sin(v*pi)),134+113*v+6*sin(u*pi)),
                10,10,t=3,mat="Cloth")
        k.sheet(lambda u,v: (50*sin(v*pi)+8*sin(u*5),s*(22+50*u+6*sin(v*pi)),177+21*v+7*sin(u*pi)),
                7,4,t=3,mat=BRASS)
        lantern(k,(0,88*s,107),GOLD,19)
        k.sweep([(0,88*s,127),(0,88*s,135)],3,6,mat="Steel")
    k.lathe([(16,257),(47,284),(49,304),(44,307),(40,286),(0,281)],12,mat="Wood")
    k.ring(49,6,6,(0,0,301),seg=12,mat=BRASS)
    for n in range(8):
        k.sweep([(45,0,296),(45,0,326)],3,6,M=RZ(n*45),mat="Wood")
    k.ring(45,5,6,(0,0,326),seg=12,mat="Wood")
    k.sheet(lambda u,v: (17*sin(2*pi*u),7+96*u,396-39*v-15*u+19*u*abs(2*v-1)),
            14,5,t=3,mat="Cloth")
    globe(k,(0,0,393),15,GOLD)


def heartwood(k):
    # A mill heart has rooted. Living drive belts and a palm canopy.
    k.lathe([(0,39),(52,39),(36,99),(26,245),(14,307),(0,338)],11,mat="Wood")
    for i in range(6):
        M=RZ(i*60)
        branch(k,[(75,0,40),(46,-9,101),(35,21,190),(19,3,293),(63,7,338)],
               [11,19,15,10,4],"Wood",M=M)
        for j in range(2):
            R=M @ RZ(j*30)
            h=337+28*(i%3)
            k.sweep([(0,0,310),(46,7,h),(78,9,h-6),(111,15,h-40)],[8,18,16,.6],
                    8,flat=.54,M=R,mat="Moss")
            k.sweep([(0,0,313),(46,7,h+9),(78,9,h+3),(110,15,h-40)],
                    [2,3,2,.4],6,M=R,mat=GREEN)
        globe(k,(44,0,306),23,GREEN,M=M)
    for i,(y,z,r,n) in enumerate(((-24,162,76,16),(37,245,42,9),(56,103,30,6))):
        M=T(52,y,z) @ RY(90) @ RZ(12+i*17)
        k.gear(r,n,19,M=M,spokes=6,mat=BRASS if i!=1 else "Rust")
        globe(k,(62,y,z),r*.51,GREEN)
    for s in SIDES:
        k.lathe([(0,51),(19,51),(15,79),(14,240),(20,247),(20,258),(0,258)],
                9,(-28,48*s,0),mat="Rust")
        for z in (73,216): k.ring(16,5,8,(-28,s*48,z),seg=9,mat=BRASS)


def pagoda(k):
    # The three roofs curl upward into bells and ice drops.
    for i in range(3):
        h,r=45+i*89,96-21*i
        k.lathe([(0,h),(r*.62,h),(r*.53,h+65),(0,h+65)],8,mat="Ice")
        for a in range(8):
            M=RZ(a*45)
            k.lathe([(0,0),(8,0),(6,17),(5,51),(9,58),(0,59)],7,M=M @ T(r*.61,0,h),mat=BRASS)
            k.ball((7,14,31),M=M @ RZ(22.5) @ T(r*.55,0,h+30),mat=GOLD)
            k.sweep([(r*.52,0,h+60),(r,0,h+63),(r*1.1,0,h+84)],[8,6,.2],7,M=M,mat=BRASS)
            k.sweep([(r,0,h+60),(r,0,h+28+14*sin(a+5*i))],[5,.1],6,M=M,mat=WHITE)
        k.lathe([(0,h+57),(r,h+57),(r,h+66),(r*.79,h+68),(r*.49,h+84),(r*.36,h+93),(0,h+93)],
                8,mat="Ice")
        k.ring(r,7,6,(0,0,h+63),seg=8,mat=WHITE)
    k.lathe([(0,311),(29,311),(18,327),(8,377),(0,396)],8,mat=BRASS)
    for i in range(3):
        k.ring(19-i*4,7,9,(0,0,333+i*16),seg=8,mat=WHITE)


def throne(k):
    # An empty seat of pearl towered over by the crown of the sea.
    for z,w in ((47,141),(62,118),(77,96)):
        k.box((w,w,17),(0,0,z),c=4,mat="Shell")
    k.box((100,127,39),(0,0,101),c=7,mat=BRASS)
    k.box((107,134,19),(0,0,130),c=5,mat="Shell")
    k.box((31,134,142),(-38,0,189),taper=(1.1,1.17),c=6,mat="Shell")
    for s in SIDES:
        k.sweep([(-43,s*44,76),(-43,s*66,229),(-43,s*55,295)],[13,12,8],8,mat=BRASS)
        k.box((107,22,23),(4,s*57,167),c=6,mat=BRASS)
        globe(k,(42,57*s,151),30,WHITE)
        branch(k,[(-5,59*s,50),(-43,s*80,120),(-34,s*88,207),(-13,s*103,280)],
               [15,13,9,3],"Coral")
        for i in range(3):
            z=126+i*40
            branch(k,[(-36,s*83,z),(-8,s*88,z+12),(4,s*82,z+38)],[9,6,2],"Coral")
            globe(k,(4,s*82,z+38),11,WHITE)
    rim(k,(-13,0,209),31,7)
    globe(k,(-18,0,209),49,WHITE)
    k.ring(62,13,28,(-27,0,279),seg=14,mat=BRASS)
    k.ring(65,11,8,(-27,0,272),seg=14,mat=GOLD)
    for i in range(10):
        M=T(-27,0,286) @ RZ(i*36)
        h=99 if i%2==0 else 66
        k.sweep([(62,0,0),(69,0,21),(74,0,h)],[19,15,1],7,M=M,mat=BRASS)
        globe(k,(74,0,h),16,WHITE,M=M)


def keepsake(k, i):
    if i==0:  # Ink bottle stoppered with a reed
        k.lathe([(0,-26),(15,-26),(23,-15),(22,1),(10,13),(9,23),(0,23)],9,mat=IRIS)
        k.ring(11,5,7,(0,0,18),seg=9,mat=BRASS)
        k.lathe([(0,20),(7,20),(9,31),(0,31)],7,mat="Wood")
        globe(k,(19,0,-7),12,GREEN)
        rim(k,(21,0,-7),8,2)
    elif i==1:  # Uncut fire opal, seam of milky stone
        k.lathe([(0,-23),(22,-14),(25,3),(17,16),(0,29)],7,mat=IRIS)
        k.ring(22,5,7,M=RY(-12),seg=8,mat=GREEN)
        k.sweep([(23,0,5),(19,-6,16),(6,2,25)],[4,3,.1],5,mat=GOLD)
    elif i==2:  # A quill still in its silver ferrule
        k.sweep([(0,-17,-29),(0,8,10),(0,13,29)],[2,3,.2],6,mat=BRASS)
        for s in SIDES:
            for n in range(6):
                y,z=-8+3*n,-15+6*n
                k.sweep([(0,y,z),(0,y+13*s+2,z+10),(0,y+9*s+4,z+18)],[3,5,.1],
                        6,flat=.6,mat="Steel" if n%3 else GREEN)
        globe(k,(0,-13,-19),8,GOLD)
    elif i==3:  # The wheel has put out two leaves
        k.gear(26,10,9,M=RY(90),mat=BRASS)
        globe(k,(4,0,0),14,GREEN)
        for s in SIDES:
            k.sweep([(9,0,-19),(10,s*14,-3),(11,s*19,18)],[2,9,.1],7,flat=.6,mat="Moss")
    elif i==4:  # Three incense sticks in a pierced brass bowl
        k.lathe([(0,-23),(9,-22),(21,-5),(23,2),(0,2)],13,mat=BRASS)
        k.ring(21,4,5,(0,0,-3),seg=12,mat="Ice")
        for n in range(-1,2):
            k.sweep([(0,n*7,0),(0,n*13,25-n*3)],3,6,mat="Wood")
            globe(k,(0,n*13,25-n*3),8,GOLD)
        globe(k,(17,0,-11),10,WHITE)
    elif i==5:  # A knot of pearls in royal lace
        for j in range(4):
            a=j*tau/4
            rim(k,(0,15*cos(a),15*sin(a)),11,4,"Shell")
            globe(k,(0,24*cos(a),24*sin(a)),10,WHITE)
        rim(k,(1,0,0),15,4)
        globe(k,(4,0,0),21,GOLD)


MONUMENTS = (delta_heron, opal_geode, lookout, heartwood, pagoda, throne)
GEMS = (IRIS, GREEN, GOLD, GREEN, WHITE, GOLD)


def export(k, width, depth, height, tris, slots):
    lo,hi=k.bounds()
    extent=hi-lo
    scale=min(1.,width/extent.x,depth/extent.y)
    shape=k.finish((extent.x*scale,extent.y*scale,height),rays=6)
    count=sum(len(face.vertices)-2 for face in shape.data.polygons)
    print('ATLAS', k.name, count, 'triangles',len(k.mats),'materials', k.mats,flush=True)
    assert count<=tris and len(k.mats)<=slots, k.name
    assert all(a<=b+.01 for a,b in zip(shape.dimensions,(width,depth,height)))
    kc.export_fbx([shape],str(OUT/(k.name+'.fbx')))
    return shape


def main():
    assert len(LAMPS)==len(regions+EAST)==25
    assert len(EAST)==len(KEEPSAKES)==len(MONUMENTS)==6
    names=[]
    pics=[]
    kc.reset_scene()
    for region,style,shape in zip(regions+EAST,stones+STONE,LAMPS):
        # The frame on the ore cart doubles as its base.
        if region=='OpalMine': style='Steel'
        k=kc.Kit('SM_Sconce_'+region,style)
        foot(k,style)
        shape(k)
        pics.append((region,[export(k,60,100,116,4050,5)]))
        names.append(k.name)
    kc.contact_sheet(pics,str(SHEETS/'VigilSconces.png'),yaw=27,pitch=24,columns=5,cell=264,samples=12)
    kc.reset_scene()
    pics=[]
    for region,style,light,shape in zip(EAST,STONE,GEMS,MONUMENTS):
        k=kc.Kit('SM_Vigil_'+region,style)
        k.lathe([(0,0),(98,0),(103,13),(94,22),(89,27),(81,45),(0,45)],12,mat=style)
        k.ring(95,8,5,(0,0,24),seg=12,c=1,mat=BRASS)
        k.ticks(80,16,(16,7,5),z=46,mat=light)
        shape(k)
        pics.append((region,[export(k,219,219,400,10000,5)]))
        names.append(k.name)
    kc.contact_sheet(pics,str(SHEETS/'VigilEast.png'),yaw=26,pitch=25,columns=3,cell=370,samples=14)
    jobs=[('T_Icon_Part_'+name,(partial(keepsake,i=i),24,16,24,BRASS)) for i,name in enumerate(KEEPSAKES)]
    print('checks',ki.render_icons(jobs,str(OUT),str(SHEETS/'VigilEastKeepsakes.png'),size=256,samples=20,columns=3))
    names.extend(name for name,_ in jobs)
    assert all((OUT/(name+('.fbx' if name.startswith('SM_') else '.png'))).stat().st_size>1024 for name in names)
    manifest=OUT.parents[1]/'Saved'/'vigil_sconces.txt'
    manifest.write_text(''.join(n+'\n' for n in names), encoding='utf-8')
    print('ATLAS',len(names),'exports ready',str(manifest), flush=True)


if __name__=='__main__':
    main()
