"""Waystation instruments. +X faces the aisle, built inside a 100 by 124 cm footprint.
python Tools/blender_gate.py -- --python-exit-code 1 --python Tools/blender/aurora_stations.py
"""
import sys
from pathlib import Path
from math import sin, cos, pi, tau
sys.path.insert(0, str(Path(__file__).parent))
from aurora_landmarks import kc, OUT, SHEETS, branch, globe, rim, export, SIDES, T, RX, RY, RZ, SC
from aurora_landmarks import line, ray, foot, B, W, G, C, Z
WOOD, IRON, RUST = "Wood", "Steel", "Rust"


def bench(k, h=37, m=WOOD, w=91):
    # Trestle table with a low stretcher, high apron and bronze toes.
    for side in SIDES:
        for x in (-22,22):
            line(k,(x,side*w*.4,0),(x*.73,side*w*.33,h),[6,8],m)
            k.tube(7,7,(x,side*w*.4,0),seg=7,mat=B)
        line(k,(-21,side*w*.35,14),(21,side*w*.35,14),4,m)
    k.box((7,w*.82,9),(0,0,14),c=1,mat=m)
    k.box((56,w*.86,10),(0,0,h-6),c=2,mat=m)
    k.box((68,w,9),(0,0,h),c=3,mat=m)
    k.box((5,w*.94,7),(33,0,h),c=1,mat=B)


def flask(k, p, size, m, top=WOOD):
    k.lathe([(0,0),(8,0),(12,3),(13,14),(6,21),(5,27),(7,28),(7,31),(0,31)],
            10,M=T(*p) @ SC(size,size,size),mat=m)
    k.tube(4*size,6*size,(p[0],p[1],p[2]+30*size),seg=8,mat=top)


def sextant(k):
    foot(k,B)
    k.lathe([(18,12),(20,22),(7,29),(7,42),(17,49)],9,mat=IRON)
    # Fan of bronze supports below the telescopic sight.
    path=[(0,79*sin(i*.068),111-79*cos(i*.068)) for i in range(-13,14)]
    k.sweep(path,6,8,mat=B)
    for n in [-12,-4,5,12]:
        line(k,(0,0,111),path[13+n],4,B)
    for n in range(-12,13,2):
        p=path[13+n]
        line(k,(6,p[1],p[2]),(6,p[1]*1.13,p[2]+.13*(p[2]-111)),1.9,G if n%4==0 else IRON)
    globe(k,(0,0,111),17,B)
    line(k,(6,0,111),(6,-32,27),4,Z)
    globe(k,(7,-32,27),11,G)
    line(k,(0,-48,98),(0,38,118),[5,9],IRON)
    line(k,(0,30,116),(0,43,119),[12,12],B)
    globe(k,(0,43,119),16,W)


def chart(k):
    bench(k,46)
    # Parchment on a sloping lectern with two scroll rolls and a dotted course.
    for s in SIDES:
        line(k,(-23,29*s,46),(-23,29*s,89),6,WOOD)
    board=T(0,0,73) @ RY(33)
    k.box((84,100,8),c=2,M=board,mat=WOOD)
    k.box((74,76,3),(0,0,5),c=1,M=board,mat="Paper")
    for s in SIDES:
        line(k,(-38,s*36,9),(38,s*36,9),7,"Paper",M=board)
        line(k,(37,s*36,9),(43,s*36,9),5,B,M=board)
    for j in range(9):
        p=(-23+j*6,11*sin(j*.63),7)
        globe(k,p,5,"Ink",M=board)
    for s in SIDES:
        line(k,(12,12+7*s,7),(27,12-7*s,7),2.8,G,M=board)
    globe(k,(-18,-21,7),17,B,M=board)
    line(k,(-24,-21,16),(-9,-21,16),[4,.3],"Ink",M=board)


def lead(k):
    foot(k,IRON)
    branch(k,[(-8,0,11),(-11,-42,29),(-9,-44,93),(-2,-22,114),(0,15,114)],[11,9,6,5,4],B)
    rim(k,(0,14,106),13,5,IRON)
    line(k,(0,14,97),(0,14,64),3,WOOD)
    k.lathe([(0,22),(18,45),(20,52),(10,63),(5,70),(0,70)],9,at=(0,14,0),mat=IRON)
    for j in range(3):
        k.ring(16+j*2,5,3,(0,14,38+j*6),seg=10,mat=G)
    globe(k,(18,14,49),9,W)
    # The sounding line returns to a small coil by the base.
    branch(k,[(0,25,111),(0,38,92),(0,40,35),(0,17,15)],[3,2,2,3],WOOD)
    for z in (16,21,26):
        k.torus(15,3,(0,0,z),seg=12,sides=5,mat=WOOD)


def dressings(k):
    bench(k,53)
    k.box((54,87,20),(0,0,65),c=4,mat=WOOD)
    k.box((9,86,49),(-24,0,92),c=4,mat=WOOD)
    for s in SIDES:
        k.box((55,7,19),(0,30*s,66),c=1,mat=B)
        k.box((11,7,53),(-24,30*s,92),c=2,mat=B)
    # Wound linen rolls and a bronze leaf clasp.
    for y,z in ((-25,85),(-5,85),(-15,102)):
        k.tube(10,34,seg=11,M=T(-14,y,z) @ RY(90),mat="Paper")
        k.tube(4,2,seg=8,M=T(20,y,z) @ RY(90),mat=WOOD)
        rim(k,(4,y,z),11,3,Z)
    flask(k,(0,21,74),1.18,G)
    for s in SIDES:
        ray(k,0,65,s,14,6,Z,30)
    globe(k,(31,0,65),8,B)


def condenser(k):
    foot(k,B)
    k.lathe([(0,14),(24,14),(30,23),(30,29),(13,34),(13,89),(23,96),(18,112),(0,114)],14,mat="Glass")
    for s in SIDES:
        branch(k,[(0,20*s,22),(0,35*s,47),(0,34*s,83),(0,17*s,96)],[7,5,5,8],B)
    helix=[(22*cos(n*.29),22*sin(n*.29),32+n*.78) for n in range(81)]
    k.sweep(helix,3,6,mat=Z)
    k.ring(24,9,6,(0,0,95),seg=14,mat=B)
    k.ring(32,7,5,(0,0,26),seg=14,mat=B)
    globe(k,(0,0,115),22,W)
    for n in (1,2,3):
        globe(k,(16,0,32+14*n),10,C)


def still(k):
    bench(k,33)
    k.lathe([(15,36),(21,43),(22,61),(18,74),(7,81),(6,100),(9,102)],12,at=(0,-20,0),mat=B)
    k.ring(24,5,6,(0,-20,59),seg=12,mat=RUST)
    line(k,(0,-20,103),(0,-20,111),6,WOOD)
    branch(k,[(0,-20,100),(0,-4,109),(0,22,105),(0,22,84)],[7,5,4,3],B)
    flask(k,(0,22,36),1.1,"Glass")
    globe(k,(0,22,80),7,G)
    rim(k,(21,-20,59),10,3)
    globe(k,(23,-20,59),13,G)
    for j in range(3):
        k.ring(9,3,4,(0,-20,85+6*j),seg=10,mat=RUST)


def bell(k):
    for s in SIDES:
        k.box((65,16,9),(0,44*s,5),c=3,mat=B)
        line(k,(0,44*s,6),(0,39*s,106),[7,5],"Shell")
        globe(k,(0,40*s,113),14,G)
    branch(k,[(0,-52,98),(0,0,116),(0,52,98)],[3,8,3],B)
    rim(k,(0,0,95),12,5,B)
    k.lathe([(0,88),(14,85),(23,72),(26,53),(36,35),(32,32),(23,43),(0,50)],
            14,mat="Shell",lobe=lambda a,z:1+.07*cos(a*8))
    k.ring(37,6,5,(0,0,34),seg=16,mat=B)
    k.ring(27,8,6,(0,0,63),seg=16,mat=Z)
    globe(k,(0,0,30),19,G)
    for s in SIDES:
        ray(k,0,47,s*.44,20,6,B,27)


def frost(k):
    foot(k,"Ice")
    k.tube(14,43,(0,0,12),seg=10,mat=B)
    rim(k,(0,0,67),42,6,IRON)
    for j in range(8):
        pivot=T(0,0,67) @ RX(45*j)
        line(k,(0,0,0),(0,0,40),4,B,M=pivot)
        k.sweep([(0,0,33),(0,0,43),(0,0,60)],[5,10,.6],6,M=pivot,mat="Ice")
        line(k,(9,0,43),(2,0,56),2,C,M=pivot)
    globe(k,(2,0,67),30,"Ice")
    rim(k,(14,0,67),15,5,B)
    globe(k,(16,0,67),14,W)


def net(k):
    for s in SIDES:
        k.box((70,14,10),(0,s*40,6),c=3,mat=WOOD)
        for x in (-24,24):
            line(k,(x,s*40,9),(0,s*40,78),7,WOOD)
        globe(k,(0,s*40,78),17,B)
        k.tube(37,7,seg=16,M=T(0,s*33+3,76) @ RX(90),mat=RUST)
    line(k,(0,-32,76),(0,32,76),27,Z)
    for turn in range(8):
        for s in SIDES:
            a=turn*tau/8
            path=[(28*cos(a+n*.11*s),n*5-30,76+28*sin(a+n*.11*s)) for n in range(13)]
            k.sweep(path,1.75,5,mat="Paper")
    for s in SIDES:
        line(k,(0,s*40,75),(0,s*55,75),6,B)
    line(k,(0,52,75),(0,52,104),4,B)
    globe(k,(0,52,104),12,Z)


def mirror(k):
    foot(k,Z)
    k.tube(11,26,(0,0,12),seg=8,mat=B)
    for s in SIDES:
        branch(k,[(0,0,30),(0,37*s,46),(0,46*s,74)],[8,5,5],B)
        globe(k,(0,46*s,74),13,G)
    pivot=T(0,0,75) @ RY(-15)
    k.tube(38,9,seg=22,M=pivot @ T(-5,0,0) @ RY(90),mat="Glass")
    k.ring(43,6,10,seg=22,M=pivot @ RY(90),mat=B)
    for j in range(8):
        line(k,(0,39,0),(0,55,0),[6,.5],B,M=pivot @ RX(45*j))
    for x,y,z in ((5,-12,-12),(5,-12,4),(5,5,-11)):
        line(k,(x,y,z),(x,y+15,z+17),2.6,W,M=pivot)
    globe(k,(8,0,0),13,G,M=pivot)


def bellows(k):
    bench(k,33)
    k.box((45,83,8),(0,0,42),c=3,mat=RUST)
    k.box((45,92,9),c=3,M=T(0,-4,68) @ RX(-26),mat=RUST)
    for j in range(5):
        turn=RX(-4.9*j)
        k.box((46,65,8),c=3,M=T(0,-2,47+j*4.8) @ turn,mat="Cloth")
        k.box((42,63,9),c=3,M=T(0,-2,49+j*4.8) @ turn,mat=WOOD)
    for s in SIDES:
        line(k,(0,-25,53+30*s*.5),(0,-51,52+36*s),4,WOOD)
        globe(k,(0,-51,52+36*s),12,B)
    line(k,(0,32,45),(0,61,53),[9,4],B)
    rim(k,(23,-20,61),9,4)
    for n in range(4):
        globe(k,(0,62-2*n,62+9*n),6+n*2,"Slate")


def press(k):
    k.box((70,95,14),(0,0,8),c=3,mat=IRON)
    for s in SIDES:
        k.tube(8,75,(0,s*33,14),seg=9,mat=IRON)
        k.tube(11,10,(0,s*33,14),seg=9,mat=B)
        k.gear(12,9,6,M=T(9,s*33,77) @ RY(90),mat=B)
    k.box((33,92,18),(0,0,77),c=4,mat=RUST)
    k.tube(8,60,(0,0,47),seg=10,mat=IRON)
    for z in range(51,106,8):
        k.ring(11,4,4,seg=9,M=T(0,0,z) @ RY(11),mat=B)
    k.box((48,50,12),(0,0,44),c=2,mat=IRON)
    line(k,(0,-38,108),(0,38,108),4.4,WOOD)
    for s in SIDES:
        globe(k,(0,37*s,108),14,B)
    for y in (-16,1,17):
        k.rock((29,21,19),(0,y,24),n=13,mat=G if y==1 else RUST)


def tray(k):
    k.lathe([(38,0),(37,7),(20,16),(15,29),(19,38),(41,44),(41,50),(0,50)],10,mat="Slate")
    for z,r in ((11,32),(31,18),(49,44)):
        k.ring(r,6,5,(0,0,z),seg=10,mat=B)
    for j in range(7):
        pivot=RZ(360*j/7) @ T(0,21,46) @ RX(-16)
        h=44+j%3*8
        k.lathe([(9,0),(12,h*.70),(9,h*.78),(0,h)],6,M=pivot,mat=C if j%2 else Z)
        line(k,(0,11,h*.72),(0,0,h),1.8,W,M=pivot)
    globe(k,(0,0,86),29,W)
    k.ring(21,4,4,seg=16,M=T(0,0,86) @ RY(36),mat=B)


def specimen(k):
    bench(k,39)
    k.tube(26,7,(0,0,42),seg=12,mat=B)
    k.tube(26,7,(0,0,107),seg=12,mat=B)
    k.tube(17,8,(0,0,113),seg=10,c=1,mat=WOOD)
    for x in SIDES:
        for y in SIDES:
            line(k,(17*x,17*y,46),(17*x,17*y,110),2,"Glass")
    # Three preserved coral fingers between the brass supports.
    k.rock((34,32,16),(0,0,53),n=14,mat=Z)
    for j in (-1,0,1):
        branch(k,[(0,0,54),(2,j*14,70),(4,j*10,79),(0,j*14,102-10*abs(j))],[6,5,3,1],"Coral")
        globe(k,(0,j*14,101-10*abs(j)),8,"Coral")
    for y in SIDES:
        flask(k,(8,34*y,42),.72,Z)


def winch(k):
    k.box((68,92,12),(0,0,7),c=4,mat=WOOD)
    k.box((36,76,26),(-8,0,25),c=4,mat=RUST)
    for y in SIDES:
        k.gear(20,9,8,M=T(16,20*y,33) @ RY(90),mat=B)
        globe(k,(20,y*20,33),10,IRON)
    line(k,(-10,-15,31),(-12,-42,107),10,WOOD)
    line(k,(-10,-42,106),(-10,45,106),7,WOOD)
    line(k,(-13,-40,72),(-13,5,106),4,RUST)
    rim(k,(-6,27,102),14,5,B)
    line(k,(0,39,103),(0,39,68),3,IRON)
    branch(k,[(0,39,70),(0,44,55),(0,31,47),(0,21,62)],[6,5,5,.5],B)
    globe(k,(0,40,68),11,IRON)
    for z in (51,60,69):
        k.ring(13,6,4,seg=10,M=T(-10,-15-(z-31)*.35,z),mat=B)


def casket(k):
    bench(k,34)
    for s in SIDES:
        y=s*23
        k.box((53,41,34),(0,y,58),c=4,mat=WOOD)
        k.box((16,42,37),c=3,M=T(-29,y,89) @ RY(-23),mat=Z)
        for t in SIDES:
            k.box((53,5,38),(0,y+t*14,59),c=2,mat=B)
        k.box((5,17,18),(28,y,63),c=2,mat=B)
        globe(k,(30,y,64),9,G)
        if s>0:
            for j in range(4):
                pivot=T(4,y,71) @ RZ(90*j) @ RY(22)
                k.lathe([(6,0),(8,17),(0,32)],7,M=pivot,mat=C)
        else:
            for t in SIDES:
                k.tube(8,19,(0,y+t*8,74),seg=10,mat=G)
                k.ring(9,3,5,(0,y+t*8,86),seg=10,mat=B)


def gong(k):
    for s in SIDES:
        k.box((68,18,10),(0,47*s,5),c=3,mat=WOOD)
        k.box((12,12,100),(0,47*s,56),c=2,mat=RUST)
        k.box((16,14,13),(0,47*s,104),c=2,mat=B)
        line(k,(0,18*s,87),(0,27*s,113),3,WOOD)
    k.box((17,117,11),(0,0,112),c=3,mat=WOOD)
    pivot=T(-4,0,58) @ RY(90)
    k.lathe([(0,0),(40,0),(41,6),(35,8),(21,7),(16,16),(0,17)],20,M=pivot,mat=B)
    rim(k,(4,0,58),33,4,Z)
    for j in range(8):
        ray(k,0,58,tau*j/8,29,6,G,6)
    globe(k,(12,0,58),25,B)
    line(k,(15,47,16),(20,28,80),4,WOOD)
    globe(k,(20,28,80),18,RUST)


def flare(k):
    for j in range(3):
        pivot=RZ(j*120)
        line(k,(0,38,2),(0,8,56),[5,7],RUST,M=pivot)
        k.tube(8,7,(0,38,0),seg=8,M=pivot,mat=B)
    k.lathe([(16,26),(18,35),(15,42),(22,60),(35,69),(35,75),(23,67),(0,64)],12,mat="Cinder")
    for h,r in ((35,20),(55,23),(71,37)):
        k.ring(r,5,5,(0,0,h),seg=12,mat=B)
    for j in range(6):
        pivot=RZ(60*j)
        branch(k,[(0,11,68),(1,19,83),(-4,15,94),(0,23,106+10*(j%2))],[9,9,6,.25],G,M=pivot)
    k.lathe([(14,70),(12,102),(0,125)],9,mat=W)
    for s in SIDES:
        line(k,(0,29*s,69),(0,36*s,98),[6,3],B)
        globe(k,(0,36*s,98),8,W)


STATIONS = [
    ("Sextant", "Brass", sextant),
    ("TreasureChart", "Paper", chart),
    ("SoundingLead", "Steel", lead),
    ("DressingCase", "Wood", dressings),
    ("Condenser", "Glass", condenser),
    ("TonicStill", "Brass", still),
    ("WardBell", "Shell", bell),
    ("FrostWheel", "Ice", frost),
    ("NetDrum", "Wood", net),
    ("SignalMirror", "Glass", mirror),
    ("SmokeBellows", "Rust", bellows),
    ("OrePress", "Steel", press),
    ("PrismTray", "Crystal", tray),
    ("SpecimenCase", "Wood", specimen),
    ("SalvageWinch", "Rust", winch),
    ("TradeCasket", "Brass", casket),
    ("ReefGong", "Brass", gong),
    ("SignalFlare", "Cinder", flare),
]


def main():
    assert len(STATIONS)==18
    kc.reset_scene()
    pics=[]
    names=[]
    for ident, m, build in STATIONS:
        k=kc.Kit("SM_Station_"+ident,m)
        build(k)
        pics.append((ident,[export(k,100,124,128,4900,5)]))
        names.append(k.name)
    kc.contact_sheet(pics,str(SHEETS/'AuroraTools.png'),yaw=25,pitch=29,columns=6,cell=267,samples=12)
    assert all((OUT/(n+'.fbx')).stat().st_size>1024 for n in names)
    manifest=OUT.parents[1]/'Saved'/'aurora_stations.txt'
    manifest.write_text(''.join(n+'\n' for n in names),encoding='utf-8')
    print('ATLAS',len(names),'exports ready',manifest,flush=True)


if __name__=='__main__':
    main()
