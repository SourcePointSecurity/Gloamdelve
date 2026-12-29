"""The outer 36 chart entries. Model in centimetres, +X toward the viewer.
python Tools/blender_gate.py -- --python-exit-code 1 --python Tools/blender/aurora_landmarks.py
Optional suffix -- 0 12 exports the first twelve ports for preview.
"""
from math import sin, cos, pi, tau
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).parent))
from vigil_sconces import branch, globe, rim, foot, export, SIDES
from vigil_coast import kc, ki, OUT, SHEETS, partial
from kit_common import T, RX, RY, RZ, SC, curve

# Each group has its own silhouette, palette, and small material.
PORTS = """
WhaleRoad BaleenComb Bone
CopperMarsh ReedCopper Kelp
MirrorDock GlassKeel Glass
KilnBay FireGlaze Cinder
PoppyBanks ScarletPollen Coral
CompassCourt LodestoneNeedle Brass
MothBelfry SilkBell Cloth
CandleDrift PrayerWick Amber
JettyNine DockHook Rust
EelRun EelFilament Glow
LilySteps LilyPearl Moss
Sundial ShadowHand Brass
MarbleBaths FoamStone Shell
GullRookery GullBead Bone
Fumarole SulphurBloom Cinder
SpindleWood SpindleBark Wood
RubyFissure RubySplinter Crystal
PaperFleet FoldedSail Paper
Cistern CisternChain Slate
CoralKilns CoralGlass Coral
ReefHunt TornBarb Bone
WindFarm FurlingPin Cloth
UrchinBed HollowSpine Crystal
AmberWake ResinDrop Amber
ChalkMaze ChalkFossil Shell
MoonPool EclipseRing Starstone
PumiceReach FloatStone Basalt
DyeWorks IndigoPearl Ink
SwordGarden SteelGrass Kelp
Icebreaker FrostRivet Ice
ConchHall ShellTrumpet Shell
SharkTeeth SerratedTooth Bone
OysterBanks OysterLock Shell
ThunderHead StormWire Steel
GlassComet CometTail Crystal
WorldAnchor AnchorSeal Brass
""".strip().splitlines()

B, W, G, C, Z = "Brass", "Glow", "Amber", "Crystal", "Teal"


def line(k, p, q, r, m, **kw):
    k.sweep([p, q], r, 7, mat=m, **kw)


def ray(k, y, z, a, length, w, colour, x=0):
    """Raised wedge, angle zero points up."""
    k.sweep([(x,y,z),(x,y+length*.45*sin(a),z+length*.45*cos(a)),
             (x,y+length*sin(a),z+length*cos(a))], [w*.56,w,.4], 7, mat=colour, flat=.76)


def beads(k, y, z, r, n, m, size=5, x=5, start=0.0, span=tau):
    for j in range(n):
        a=start+span*j/n
        globe(k, (x,y+r*sin(a),z+r*cos(a)), size, m)


def stem(k, height=49, m=B, light=G):
    k.lathe([(0,13),(15,13),(14,20),(9,25),(7,height-8),(14,height),(0,height)],9,mat=m)
    k.ring(13,4,6,(0,0,23),seg=10,mat=light)


def whale(k):
    # A baleen arch with twin flukes above its crown.
    for s in SIDES:
        branch(k,[(0,19*s,13),(0,s*45,28),(0,s*45,65),(0,0,86)],
               [8,9,8,4],"Bone")
        for j in range(4):
            y=(j*8+7)*s
            h=85-j*4
            line(k,(0,y,h),(0,y*.85,h-14-j*3),[4,.8],"Bone")
        branch(k,[(0,0,80),(0,10*s,97),(0,29*s,102),(0,s*42,114)],[4,12,11,.5],Z)
    k.lathe([(12,14),(20,25),(16,30),(0,30)],10,mat=B)
    globe(k,(9,0,40),24,W)
    rim(k,(8,0,40),17,3)


def penny(k):
    # A malachite marsh snail. A slim spiral rises off the back of the shell.
    k.lathe([(23,14),(22,26),(11,32),(0,34)],11,mat="Kelp")
    branch(k,[(-2,-46,23),(0,0,29),(2,43,34),(5,38,57)],[.5,16,15,12],"Kelp")
    globe(k,(0,-7,57),(40,62,63),Z)
    coil=[(18,-7+(2+i*.78)*sin(i*.35),57+(2+i*.78)*cos(i*.35)) for i in range(42)]
    k.sweep(coil,3,6,mat=B)
    for j in SIDES:
        branch(k,[(0,38,51),(7*j,41,69),(11*j,40,84+j*19)],[5,2,1],B)
        globe(k,(11*j,40,84+j*19),10,G)
    globe(k,(20,-7,57),11,W)


def looking_glass(k):
    stem(k,37,light=W)
    # Two canted silver ovals in the same rocking cradle.
    for s in SIDES:
        pivot=T(0,22*s,74) @ RX(-12*s) @ RZ(-s*18) @ SC(1,.53,1)
        k.ring(37,7,6,M=pivot @ RY(90),seg=16,mat=B)
        k.tube(33,4,M=pivot @ RY(90),seg=16,mat="Glass")
        line(k,(4,-11,-18),(4,10,20),2.5,W,M=pivot)
        line(k,(4,-6,-20),(4,12,9),1.4,C,M=pivot)
        branch(k,[(0,0,22),(-9,s*36,21),(-8,s*44,59)],[6,4,2],B)
        globe(k,(-8,s*44,59),9,W)


def clay(k):
    k.lathe([(0,14),(24,14),(29,22),(29,55),(24,68),(13,76),(12,94),(0,94)],14,mat="Cinder")
    for z,r in ((19,29),(61,29),(87,15)):
        k.ring(r,6,6,(0,0,z),seg=14,mat=B)
    for s in SIDES:
        branch(k,[(0,21*s,25),(0,50*s,39),(0,52*s,71),(0,12*s,82)],[5,6,5,3],"Rust")
    k.lathe([(0,92),(12,92),(29,104),(30,110),(24,110),(19,105),(0,103)],12,mat=B)
    globe(k,(0,0,106),(45,45,12),G)
    for j in (-1,0,1):
        k.box((8,6,24),(28,j*13,43),c=2,mat=G)
    k.ring(16,5,6,(0,0,74),seg=10,mat=Z)


def poppy(k):
    branch(k,[(0,0,11),(0,-9,31),(-7,2,59),(0,0,76)],[10,8,6,5],"Kelp")
    for s in SIDES:
        ray(k,0,22,-1.05*s,46,10,"Kelp")
    for j in range(6):
        pivot=T(1,0,76) @ RX(j*60)
        k.sheet(lambda u,v:(-10*sin(v*pi)+8*v+6*sin(u*pi), (u-.5)*(9+39*v),
                             6+v*(26+8*sin(u*pi))),7,5,t=3,M=pivot,mat="Coral")
        branch(k,[(5,0,18),(4,1,29),(4,0,35)],[1.6,1.2,.4],G,seg=5,count=6,M=pivot)
    globe(k,(9,0,75),(18,32,31),B)
    beads(k,0,75,14,8,G,6,18)
    globe(k,(19,0,75),15,W)


def north(k):
    stem(k,40)
    rim(k,(0,0,70),39,5)
    rim(k,(0,0,70),34,2,"Steel")
    for j in range(8):
        a=j*pi/4
        ray(k,0,70,a,47 if j%2==0 else 27,6,B if j%2 else "Steel")
    for j in SIDES:
        ray(k,0,70,.44+(pi if j==1 else 0),40,8,G if j>0 else Z,10)
    globe(k,(15,0,70),15,W)
    beads(k,0,70,39,8,G,5,4,pi/8)


def silk(k):
    stem(k,55,"Cloth")
    for q in SIDES:
        for j in range(2):
            pivot=T(0,0,74) @ RX(q*(44 if j==0 else 128))
            k.sheet(lambda u,v:(10*cos(v*pi/2)*sin(u*pi),
                                (u-.5)*(14+32*sin(v*pi)), 4+v*(42+10*sin(u*pi)-8*j)),
                    9,7,t=2.5,M=pivot,mat="Cloth")
            globe(k,(10,0,34-6*j),(9,15,18),C,M=pivot)
            line(k,(10,0,3),(11,0,27),1.5,B,M=pivot)
        branch(k,[(0,0,84),(1,6*q,108),(0,19*q,114)],[3,2,.7],B)
    globe(k,(8,0,74),(16,19,51),B)
    globe(k,(10,0,91),15,G)
    k.lathe([(0,23),(23,23),(23,27),(16,31),(10,44),(4,49)],12,mat=B)
    globe(k,(0,0,21),14,W)


def votive(k):
    k.lathe([(12,13),(23,20),(29,34),(31,39),(0,39)],11,mat=B)
    k.ring(29,6,4,(0,0,31),seg=11,mat=G)
    for i,(x,y,h) in enumerate(((1,-28,62),(-5,-12,81),(-11,7,92),(-3,28,73),(13,10,59))):
        k.tube(9,h-33,(x,y,33),seg=11,mat="Shell")
        branch(k,[(x,y,h-2),(x,y-1,h+9),(x+2,y+3,h+22)],[4,7,.1],G)
        globe(k,(x+4,y,h+6),7,W)
        line(k,(x+8,y,h),(x+8,y,h-8-i*3),[2.5,1],"Shell")
    for s in SIDES:
        branch(k,[(0,0,20),(0,s*28,31),(0,s*47,54)],[5,4,.7],B)


def crane(k):
    # Braced dockside jib with a swinging lamp.
    k.box((37,46,17),(0,0,19),c=3,mat="Rust")
    for x in SIDES:
        for s in SIDES:
            line(k,(x*13,s*15,16),(x*9,-20+s*7,102),[5,3],"Rust")
        line(k,(x*10,-15,51),(x*10,36,101),3,B)
    k.box((25,91,11),(0,3,104),c=2,mat="Rust")
    k.box((27,17,26),(0,-31,96),c=3,mat="Steel")
    rim(k,(14,-19,91),13,4,B)
    for s in SIDES:
        line(k,(0,37+6*s,100),(0,37+6*s,58),1.5,"Steel")
    k.box((18,19,7),(0,37,55),c=1,mat=B)
    globe(k,(0,37,43),(19,19,24),G)
    k.tube(10,5,(0,37,32),seg=9,mat=B)
    globe(k,(14,-19,91),11,Z)


def eel(k):
    # Winding around an electrified rod.
    stem(k,94,light=Z)
    k.ring(15,4,7,(0,0,93),seg=10,mat=B)
    globe(k,(0,0,101),25,W)
    p=[(18*sin(i*.29),39*cos(i*.29),16+1.83*i) for i in range(43)]
    k.sweep(p,[.4,5,9,10],8,mat=Z)
    k.sweep([(x+5,y,z+6) for x,y,z in p],[.4,2,2,2],5,mat=G)
    globe(k,p[-1],(20,27,21),"Glow")
    globe(k,(p[-1][0]+10,p[-1][1]+5,p[-1][2]+3),6,B)


def lily(k):
    for i in range(3):
        a=i*2*pi/3
        y=13*cos(a)
        z=44+18*i
        branch(k,[(0,0,14),(0,y*1.1,29),(0,y,z)],[5,4,3],"Moss")
        k.tube(24,5,(0,y,z),seg=12,mat="Moss")
        k.ring(23,4,4,(0,y,z+2),seg=12,mat=Z)
    for j in range(7):
        q=RZ(j*360/7)
        k.sweep([(0,-9,81),(12,-9,89),(23,-9,110)],[3,10,.1],7,M=q,mat="Coral")
    globe(k,(0,0,98),21,G)


def dial(k):
    stem(k,41)
    k.tube(34,6,M=T(-3,0,71) @ RY(77),seg=16,mat="Slate")
    rim(k,(0,0,70),39,5)
    for j in range(12):
        a=j*pi/6
        line(k,(7,sin(a)*26,70+cos(a)*26),(8,sin(a)*35,70+cos(a)*35),2.1,G)
    k.sweep([(18,-25,58),(17,2,64),(18,11,100)],[2,10,.1],6,mat=B)
    globe(k,(20,1,64),14,W)
    for s in SIDES:
        ray(k,0,28,1.27*s,46,7,"Slate")

def baths(k):
    k.lathe([(20,12),(17,17),(9,34),(25,42),(26,52),(17,63),(0,67)],12,mat="Shell")
    k.ring(27,6,5,(0,0,50),seg=12,mat=B)
    k.tube(20,3,(0,0,64),seg=11,mat=Z)
    for s in SIDES:
        k.tube(8,58,(0,s*33,19),seg=10,c=2,mat="Shell")
        k.box((23,23,9),(0,s*33,80),c=2,mat=B)
        branch(k,[(0,s*33,82),(0,s*32,102),(0,s*12,114),(0,0,110)],[5,7,6,6],"Shell")
        branch(k,[(0,s*33,25),(0,s*24,34),(0,s*14,38)],[8,7,9],B)
        globe(k,(7,s*33,49),8,Z)
    for j in range(5):
        globe(k,(0,12*sin(j*2),66+j*8),14-j,W)


def gull(k):
    # A brass gull catching a polished fish in the updraft.
    stem(k,47,"Bone")
    line(k,(0,0,43),(-5,0,78),5,"Bone")
    for s in SIDES:
        pivot=T(-5,0,77) @ RX(-13*s)
        k.sheet(lambda u,v:(17*sin(u*pi)-10-20*v,
                            s*(4+45*u), sin(u*pi)*16-u*7-11*v*abs(sin(4*pi*u))),
                15,5,t=3,M=pivot,mat="Bone")
        branch(k,[(8,0,80),(13,19*s,98),(0,46*s,96)],[6,5,1],"Steel")
    globe(k,(4,0,78),(39,19,22),"Bone")
    globe(k,(19,0,86),18,"Bone")
    line(k,(23,0,86),(35,0,81),[5,.2],G)
    for s in SIDES:
        globe(k,(23,s*7,89),4,B)
    globe(k,(10,0,43),(16,47,17),Z)
    for a in (1,2.2):
        ray(k,17,43,a,22,6,Z,10)
    globe(k,(16,-12,46),6,G)


def sulphur(k):
    for i in range(7):
        h=(83,53,99,69,81,52,63)[i]
        rot=RZ(i*360/7)
        k.lathe([(12,0),(9,h*.5),(13,h-6),(14,h),(9,h+1),(8,h-10),(0,h-12)],
                8,M=rot @ T(16,0,14) @ RY(10),mat="Cinder")
        k.ring(14,4,5,M=rot @ T(16,0,14) @ RY(10) @ T(0,0,h-3),seg=9,mat=G)
        globe(k,(16+h*.18,0,h+17),(14,14,11),W,M=rot)
    for s in SIDES:
        branch(k,[(0,26*s,24),(0,41*s,50),(0,35*s,78)],[6,12,1],"Basalt")


def spinwood(k):
    for j in range(3):
        phase=j*tau/3
        p=[(14*cos(phase+i*.3),17*sin(phase+i*.3),10+i*3.2) for i in range(26)]
        k.sweep(p,[8,11,8,6],8,mat="Wood")
        k.sweep([(1.49*x,1.49*y,z) for x,y,z in p],2,6,mat=Z)
    for s in SIDES:
        branch(k,[(0,4*s,40),(0,38*s,55),(0,s*50,77),(0,s*37,99)],[7,5,4,1],"Wood")
        globe(k,(0,s*45,81),(16,11,25),"Moss")
        ray(k,s*31,51,s*.33,27,8,"Moss")
    k.lathe([(15,79),(22,89),(19,96),(0,96)],9,mat=B)
    globe(k,(0,0,100),27,G)


def ruby(k):
    for j in range(-2,3):
        z=96-15*abs(j)-4*(j%2)
        pivot=T(5-abs(j)*5,j*9,17) @ RX(-j*13)
        k.lathe([(0,0),(10,7),(14,z-19),(4,z-4),(0,z)],6,M=pivot,mat="Crystal")
        line(k,(12,0,10),(13,0,z-17),2.8,"Coral",M=pivot)
        k.ring(13,4,7,M=pivot @ T(0,0,z-21),seg=6,mat=B)
    branch(k,[(20,-36,29),(25,-4,43),(25,21,32),(23,36,45)],[3,3,3,3],G)
    globe(k,(24,0,41),12,W)


def paper(k):
    k.lathe([(20,13),(23,25),(12,33),(0,33)],9,mat="Ink")
    line(k,(0,0,22),(0,0,113),2.7,B)
    for s in SIDES:
        k.sheet(lambda u,v:(s*(5+v*16), (u-.5)*(63+39*v),24+28*v+5*abs(u-.5)),
                2,2,t=2,mat="Paper")
        k.sweep([(s*20,-48,54),(s*23,0,49),(s*20,48,54)],2,5,mat=Z)
        k.sheet(lambda u,v:(s*(4+15*sin(v*pi)),s*(1+32*u*(1-.86*v)),54+53*v-9*u),
                4,7,t=1.9,mat="Paper")
        line(k,(s*8,0,100),(s*15,s*24,56),2.5,"Ink")
    globe(k,(0,0,111),11,G)
    rim(k,(24,0,37),10,3)
    globe(k,(25,0,37),10,G)


def urn(k):
    stem(k,47,"Slate",W)
    for s in SIDES:
        branch(k,[(0,24*s,13),(0,46*s,68),(0,34*s,106),(0,0,113)],[7,5,5,7],"Slate")
        for n in range(3):
            k.ring(8,3,5,M=T(0,s*(14+4*n),99-11*n) @ RY(90) @ RZ(n*20),seg=10,mat=B)
    k.lathe([(0,36),(12,38),(22,47),(26,69),(17,75),(14,80),(21,83),(22,86),(16,86),(0,82)],14,mat="Slate")
    for z,r in ((45,22),(67,27),(84,23)):
        k.ring(r,4,5,(0,0,z),seg=12,mat=B)
    globe(k,(0,0,84),(38,38,10),Z)
    globe(k,(25,0,55),(11,15,21),W)


def furnace(k):
    k.lathe([(24,13),(30,30),(27,54),(15,71),(12,103),(0,107)],11,mat="Coral")
    for s in SIDES:
        branch(k,[(0,18*s,26),(0,s*49,47),(0,25*s,70),(0,s*32,97)],[7,8,4,1],"Coral")
        globe(k,(0,s*32,96),11,Z)
        branch(k,[(0,s*40,40),(0,47*s,65),(0,43*s,72)],[5,3,1],"Coral")
    for j in range(5):
        k.sweep([(3*cos(j),3*sin(j),55),(20*cos(j),20*sin(j),97),
                 (27*cos(j),27*sin(j),110)], [4,7,2],7,mat=B)
    for j in range(7):
        k.box((9,8,24),(27,0,40),c=3,M=RZ(j*360/7),mat=G)
    k.ring(30,5,5,(0,0,55),seg=11,mat=B)
    globe(k,(0,0,105),24,W)


def whaler(k):
    stem(k,37,"Bone")
    for s in SIDES:
        pivot=T(4*s,-20*s,15) @ RX(-32*s)
        k.tube(4,78,seg=8,M=pivot,mat="Wood")
        k.sweep([(0,0,75),(0,0,89),(0,0,117)],[3,10,.3],7,M=pivot,mat="Steel")
        k.sweep([(0,0,89),(0,18*s,76)],[6,.3],7,M=pivot,mat="Steel")
        k.ring(6,4,7,M=pivot @ T(0,0,73),seg=8,mat=B)
        branch(k,[(0,0,57),(0,s*35,19),(0,s*40,43),(0,s*19,80)],[3,3,3,3],"Bone")
    rim(k,(10,0,55),21,6)
    globe(k,(13,0,55),27,G)


def mill(k):
    k.lathe([(18,15),(16,35),(9,83),(0,83)],10,mat="Wood")
    globe(k,(0,0,70),27,B)
    for n in range(4):
        pivot=T(14,0,70) @ RX(15+n*90)
        k.box((5,4,49),(0,0,25),c=1,M=pivot,mat="Wood")
        k.sheet(lambda u,v:(7*sin(v*pi),1+u*(8+15*v),10+38*v),
                5,6,t=2,M=pivot,mat="Cloth")
        k.box((3,17,5),(1,8,39),c=.6,M=pivot,mat=Z)
    k.ring(20,6,9,(0,0,30),seg=10,mat=B)
    globe(k,(21,0,70),20,G)


def urchin(k):
    stem(k,39,"Crystal",Z)
    globe(k,(0,0,67),(52,60,65),"Crystal")
    for n in range(14):
        a=n*tau/14
        ray(k,15*sin(a),67+15*cos(a),a,36 if n%2 else 30,5,"Coral")
        ray(k,10*sin(a),67+10*cos(a),a+.23,25,4,W,15)
    rim(k,(24,0,67),18,5)
    globe(k,(24,0,67),23,Z)


def fossil(k):
    stem(k,38,"Amber",W)
    # An insect suspended inside a faceted amber prism.
    k.lathe([(0,25),(19,41),(28,68),(25,92),(0,116)],7,mat="Amber")
    for j in SIDES:
        line(k,(0,0,20),(0,41*j,70),[4,7],B)
        line(k,(0,41*j,70),(0,0,112),[7,4],B)
        for n in range(2):
            branch(k,[(24,0,63),(24,17*j,56+26*n),(24,21*j,47+42*n)],[3,9,1],"Shell")
        line(k,(24,0,81),(24,j*10,97),[2,.2],"Ink")
    globe(k,(24,0,66),(12,12,45),"Ink")
    globe(k,(24,0,81),13,W)


def chalk(k):
    # A hand-cut spiral in a weathered limestone plaque.
    stem(k,37,"Shell",Z)
    k.box((24,77,78),(0,0,70),c=11,mat="Shell")
    p=[(14,36,38),(14,36,104),(14,-33,104),(14,-33,41),(14,22,41),
       (14,22,91),(14,-19,91),(14,-19,54),(14,9,54),(14,9,78),(14,-6,78),(14,-6,66)]
    for a,b in zip(p,p[1:]):
        line(k,a,b,3,B)
    for x,y,z in p[1:-1]:
        globe(k,(x,y,z),8,Z)
    globe(k,(17,-6,65),13,G)
    k.box((36,86,7),(0,0,109),c=1,mat=B)
    k.box((36,86,7),(0,0,29),c=1,mat=B)


def eclipse(k):
    stem(k,41,"Starstone")
    rim(k,(0,0,70),39,4)
    rim(k,(0,0,70),43,2,W)
    arc=[(0,31*cos(.85+i*.166),70+31*sin(.85+i*.166)) for i in range(29)]
    k.sweep(arc,[.3,7,13,7,.3],10,flat=.7,mat="Shell")
    globe(k,(4,11,71),27,G)
    for j in range(5):
        ray(k,11,71,tau*j/5,24,4,W,9)


def pumice(k):
    for j in range(3):
        y=(0,21,-4)[j]
        h=(23,54,89)[j]
        r=(28,21,26)[j]
        k.lathe([(15,-17),(r,-5),(r,6),(r*.66,14),(0,15)],9,at=(0,y,h),mat="Basalt")
        for n in (-1,0,1):
            globe(k,(r*.9,y+n*11,h+n*4),7 if n!=0 else 11,"Cinder")
        k.ring(r,4,4,(0,y,h-8),seg=9,mat=G)
    branch(k,[(0,-23,18),(0,-46,40),(0,-31,83),(0,-14,104)],[7,8,5,2],B)
    line(k,(0,12,29),(0,12,81),5,B)
    globe(k,(0,-4,105),(31,31,11),W)


def dye(k):
    k.lathe([(20,13),(29,21),(28,62),(31,66),(29,70),(23,69),(0,67)],12,mat="Ink")
    for h in (26,58):
        k.ring(30,4,7,(0,0,h),seg=12,mat=B)
    globe(k,(0,0,69),(52,52,13),Z)
    for j in SIDES:
        line(k,(0,j*9,66),(0,j*37,111-j*4),[5,3],"Wood")
        k.sweep([(0,9*j,98),(0,7*j,80),(0,16*j,70),(16,16*j,49)],[1,10,10,9],
                7,flat=.4,mat=C)
    k.sheet(lambda u,v:(19+13*sin(v*pi),23*(u-.5),77-42*v+5*sin(u*pi)),
            6,8,t=2,mat=Z)
    for j in range(3):
        globe(k,(21,9*j-9,84+j*8),9,C)


def blades(k):
    for n in range(-2,3):
        height=94-9*abs(n)
        pivot=T(0,n*6,15) @ RX(-n*15)
        k.tube(4,24,seg=8,M=pivot,mat=B)
        k.box((10,28,5),(0,0,22),c=1,M=pivot,mat=B)
        k.sweep([(0,0,23),(0,0,32),(0,0,height-13),(0,0,height)],[5,8,7,.2],4,
                flat=.66,M=pivot,mat="Steel")
        line(k,(5,0,32),(4,0,height-8),1.3,G,M=pivot)
    for s in SIDES:
        ray(k,0,21,s*1.14,51,10,"Kelp",11)
        ray(k,0,21,s*.47,38,7,Z,13)


def ice_ship(k):
    k.lathe([(0,15),(19,27),(28,51),(30,58),(0,58)],11,mat="Steel")
    k.ring(32,6,8,(0,0,53),seg=11,mat=B)
    k.sweep([(17,0,22),(28,0,46),(36,0,69)],[6,5,.7],5,mat="Ice")
    for j in SIDES:
        k.sweep([(0,j*21,17),(4,j*31,34),(2,j*47,73)],[13,10,.5],6,mat="Ice")
        line(k,(0,j*27,52),(0,0,87),1.7,B)
    k.box((31,42,18),(0,0,65),c=2,mat="Steel")
    k.box((34,46,6),(0,0,77),c=1,mat="Ice")
    for y in (-12,0,12):
        globe(k,(16,y,66),9,G)
    k.tube(9,27,(0,0,80),seg=9,mat="Steel")
    k.ring(10,4,7,(0,0,106),seg=9,mat=Z)


def conch(k):
    stem(k,43,"Shell",Z)
    # The sound chamber opens into a flared horn to starboard.
    p=[(0,5+(4+i*.48)*sin(i*.27),70+(4+i*.48)*cos(i*.27)) for i in range(66)]
    k.sweep(p,[3,5,9,12,17],9,mat="Shell")
    k.sweep([(12+0.13*i,y,z) for i,(_,y,z) in enumerate(p)],[.5,3,4,5],6,mat=B)
    pivot=T(0,13,70) @ RX(-66)
    k.lathe([(10,0),(13,19),(25,32),(30,35),(32,38),(29,39),(12,23),(0,17)],13,M=pivot,mat="Shell")
    k.ring(32,5,6,M=pivot @ T(0,0,37),seg=13,mat=B)
    globe(k,(0,0,25),28,W,M=pivot)
    globe(k,(19,5,70),19,Z)


def jaws(k):
    stem(k,38,"Bone",G)
    for j in SIDES:
        branch(k,[(0,0,30),(0,39*j,38),(0,52*j,83),(0,29*j,107),(0,4*j,107)],
               [7,8,5,8,7],"Bone")
        for n in range(5):
            a=(n+1)*pi/6
            r=41 if n%2 else 39
            line(k,(0,j*r*sin(a),69+r*cos(a)),(0,j*22*sin(a),69+22*cos(a)),[7,.3],"Shell")
    rim(k,(0,0,70),15,4)
    globe(k,(6,0,70),22,G)
    line(k,(0,0,82),(0,0,106),2,B)


def oyster(k):
    k.lathe([(13,14),(19,27),(28,37),(24,50),(0,54)],10,mat="Shell")
    k.ring(27,5,6,(0,0,45),seg=10,mat=B)
    for j in range(-4,5):
        pivot=T(-9,0,41) @ RX(j*11) @ RY(-13)
        h=66-7*abs(j)
        k.lathe([(3,0),(10,h*.63),(10,h-9),(6,h-1),(0,h)],8,M=pivot,mat="Shell")
        line(k,(9,0,3),(9,0,h-4),1.8,Z,M=pivot)
    for j in SIDES:
        branch(k,[(0,0,31),(17,28*j,32),(20,41*j,54),(12,41*j,63)],[5,7,6,1],B)
    globe(k,(13,0,64),34,W)
    beads(k,0,61,23,8,G,6,19,pi*.55,pi)


def storm(k):
    stem(k,50,"Steel",Z)
    for y,z,r in ((-30,88,30),(0,99,35),(31,85,31),(8,76,36),(-18,75,34)):
        globe(k,(0,y,z),(26,r,r),"Steel")
    for s in SIDES:
        branch(k,[(0,s*10,16),(0,s*43,33),(0,s*40,60),(0,s*31,80)],[6,4,3,2],B)
        globe(k,(0,s*40,57),13,C)
    for a,b in zip(((20,4,99),(20,-17,63),(20,13,68)),((20,-17,63),(20,13,68),(20,-6,30))):
        line(k,a,b,[6,4],W)
    for n in range(3):
        line(k,(18,20*n-18,26),(18,20*n-18,35),2,Z)


def comet(k):
    stem(k,38,"Crystal",Z)
    globe(k,(0,-12,51),52,"Crystal")
    for n in range(5):
        end=(0,12+8*n,114-4*n)
        branch(k,[(0,-26+n*8,58),(-4,-23+n*12,82),end],[7,8,.3],Z if n%2 else W)
    for n in range(5):
        ray(k,-12,52,n*tau/5,23,6,G,22)
    globe(k,(22,-12,52),17,W)
    for s in SIDES:
        globe(k,(3,s*41,52+s*8),10,G)


def anchor(k):
    k.lathe([(11,12),(14,16),(7,28),(7,95),(0,96)],10,mat=B)
    k.box((15,65,9),(0,0,79),c=2,mat=B)
    rim(k,(0,0,99),16,6,"Steel")
    for s in SIDES:
        branch(k,[(0,0,16),(0,36*s,32),(0,45*s,59)],[8,7,4],B)
        k.sweep([(0,s*42,44),(0,s*42,52),(0,s*37,68)],[4,10,.3],5,mat="Steel")
        globe(k,(0,32*s,79),13,G)
    p=[(13*sin(i*.39),13*cos(i*.39),23+2.1*i) for i in range(26)]
    k.sweep(p,2.5,6,mat=Z)
    globe(k,(0,0,99),20,W)


DESIGNS = (
    (whale, 'hull', W), (penny, 'garden', G), (looking_glass, 'arch', W),
    (clay, 'kiln', G), (poppy, 'garden', G), (north, 'clock', Z),
    (silk, 'arch', G), (votive, 'tide', G), (crane, 'chain', G),
    (eel, 'tide', Z), (lily, 'garden', Z), (dial, 'clock', G),
    (baths, 'arch', Z), (gull, 'seam', G), (sulphur, 'kiln', G),
    (spinwood, 'garden', Z), (ruby, 'seam', G), (paper, 'hull', Z),
    (urn, 'chain', Z), (furnace, 'kiln', G), (whaler, 'hull', G),
    (mill, 'clock', Z), (urchin, 'tide', W), (fossil, 'seam', W),
    (chalk, 'arch', G), (eclipse, 'clock', W), (pumice, 'seam', G),
    (dye, 'kiln', Z), (blades, 'garden', G), (ice_ship, 'hull', G),
    (conch, 'tide', W), (jaws, 'seam', G), (oyster, 'tide', G),
    (storm, 'chain', Z), (comet, 'seam', Z), (anchor, 'chain', G),
)

# A matching engineering base puts the light above the parapet at a distance.
# The architectural vocabulary of each district carries through to the large figure.
def dais(k, i, material, light, kind):
    k.lathe([(0,0),(93,0),(99,11),(95,19),(84,28),(78,31),(75,39),(0,39)],12,mat=material)
    k.ring(93,7,6,(0,0,22),seg=12,c=1,mat=B)
    k.ticks(78,16,(16,6,4),z=39,mat=light)
    if kind=='hull':
        k.lathe([(52,37),(39,51),(17,80),(0,90)],10,mat=material)
        for s in SIDES:
            line(k,(0,0,69),(0,96*s,131),[29,9],material)
            for n in range(5):
                y=s*(n*16+8)
                branch(k,[(0,y,62+7*n),(47,y,80+n*7),(55,y,145+5*n)],
                       [7,12,4],material)
                line(k,(49,y,130+5*n),(52,y,145+5*n),7,B)
            branch(k,[(53,0,90),(63,s*49,101),(53,s*91,166)],[4,5,3],light)
        k.box((121,185,14),(0,0,155),c=3,mat=B)
    elif kind=='chain':
        k.tube(17,105,(0,0,32),seg=12,mat=material)
        for s in SIDES:
            for j in range(4):
                x = 3 + 16*cos(i+j)
                k.ring(21,9,11,M=T(x,s*(51+4*j),52+32*j) @ RY(90) @ RX(13*s) @ RZ(20*j) @ SC(1.35,1,1),
                       seg=11,mat=B if j%2==0 else material)
            globe(k,(0,54*s,153),27,light)
        k.lathe([(23,111),(65,137),(76,152),(0,152)],12,mat=material)
        k.ring(64,8,8,(0,0,132),seg=12,mat=light)
    elif kind=='garden':
        k.lathe([(42,33),(36,50),(22,97),(26,151)],10,mat=material)
        for j in range(8):
            rot=RZ(j*45)
            h=104+25*(j%3)
            k.sweep([(10,0,41),(40,-12,57),(64,4,h),(79,18,h+40)], [9,24,19,.2],8,flat=.6,M=rot,mat=material)
            k.sweep([(12,0,43),(45,-9,68),(74,6,h),(79,18,h+40)], [1,3,2,.2],6,M=rot,mat=light)
        k.ring(33,7,21,(0,0,139),seg=9,mat=B)
    elif kind=='arch':
        for s in SIDES:
            k.box((84,29,99),(0,s*53,86),c=4,mat=material)
            k.box((111,40,13),(0,s*53,57),c=3,mat=B)
            for n in range(3):
                k.tube(7,80,(-29+n*29,70*s,61),seg=7,mat=material)
        for j in range(-3,4):
            k.box((98,25,22),M=T(0,0,95) @ RX(j*25) @ T(0,0,53),taper=(1,1.23),c=2,mat=material)
        k.box((126,154,17),(0,0,146),c=4,mat=B)
        line(k,(24,0,133),(24,0,110),3,B)
        globe(k,(24,0,92),(41,41,51),light)
    elif kind=='clock':
        k.box((42,108,124),(-13,0,91),c=4,mat=material)
        for j in SIDES:
            k.tube(15,117,(0,j*63,34),seg=10,r2=10,mat=material)
            k.box((71,34,8),(0,j*63,112),c=3,mat=B)
            k.gear(41 if j>0 else 31,10,12,M=T(29,j*30,89+18*j) @ RY(90),mat=B)
            globe(k,(36,30*j,89+18*j),24,light)
        k.box((105,133,13),(0,0,150),c=3,mat=B)
    elif kind=='seam':
        for j in range(7):
            h=(118,93,137,74,171,161,112)[(j+i)%7]
            rot=RZ(j*360/7)
            k.lathe([(23,0),(28,16),(24,h*.68),(13,h*.91),(0,h)],6,
                    M=rot @ T(53,0,27) @ RY(10),mat=material)
            k.sweep([(70,0,44),(88,0,30+h*.68),(80,0,27+h)],[5,6,.3],6,M=rot,mat=light)
        k.tube(30,127,(0,0,33),seg=10,mat=B)
    elif kind=='tide':
        k.lathe([(62,37),(29,79),(26,125),(54,149),(0,153)],11,mat=material)
        for j in range(6):
            rot=RZ(j*60)
            k.sweep([(11,54,38),(68,20,66),(62,-35,111),(0,-76,146),(-15,-69,169)],
                    [18,21,19,11,.4],9,mat=material,M=rot)
            k.sweep([(11,72,42),(88,20,66),(82,-40,112),(1,-86,147),(-15,-69,170)],
                    [3,6,5,4,.4],6,mat=light,M=rot)
    elif kind=='kiln':
        k.lathe([(66,36),(72,50),(62,85),(63,101),(52,124),(35,131),(41,159)],12,mat=material)
        for j in range(9):
            rot=RZ(j*40)
            k.box((9,14,53),(64,0,83),c=4,M=rot,mat=light)
            k.box((13,7,62),(60,20,81),c=3,M=rot,mat=B)
        k.ring(75,10,7,(0,0,52),seg=12,mat=B)
        k.ring(69,10,7,(0,0,108),seg=12,mat=B)
    else:
        raise ValueError(kind)
    k.lathe([(25,143),(60,152),(62,164),(53,171),(0,171)],11,mat=material)
    k.ring(62,7,4,(0,0,164),seg=11,mat=B)


def build(k,i,big):
    _,_,material=PORTS[i].split()
    fn,base,light=DESIGNS[i]
    # Only small inlays glow, so the base cannot wash out route markings.
    if material in ("Amber","Glow","Teal"): material=B
    if not big:
        foot(k,material)
        fn(k)
        return
    dais(k,i,material,light,base)
    start=k.mark()
    fn(k)
    k.warp(start,lambda v:(v.x*2.25,v.y*2.15,v.z*2.17+139))


def main():
    args=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else []
    a,b=map(int,args[:2]) if len(args)>=2 else (0,36)
    assert 0<=a<b<=len(PORTS)==36 and len(DESIGNS)>=b
    group='' if (a,b)==(0,36) else '_%02d_%02d'%(a,b)
    names=[]
    for large in (False,True):
        prefix='SM_Vigil_' if large else 'SM_Sconce_'
        dims=(219,219,400,10000,5) if large else (60,100,116,4050,5)
        kc.reset_scene()
        pics=[]
        for i in range(a,b):
            region,_,material=PORTS[i].split()
            k=kc.Kit(prefix+region, material)
            build(k,i,large)
            pics.append((region,[export(k,*dims)]))
            names.append(k.name)
        topic='AuroraMonuments' if large else 'AuroraLights'
        kc.contact_sheet(pics,str(SHEETS/(topic+group+'.png')),yaw=25,pitch=23,
                         columns=6 if b-a>12 else 4,cell=305 if large else 266,samples=12)
    if 'icons' in args or group=='':
        jobs=[('T_Icon_Part_'+PORTS[i].split()[1],(partial(keepsake,i=i),21,15,18,B)) for i in range(a,b)]
        print(ki.render_icons(jobs,str(OUT),str(SHEETS/('AuroraMaterials'+group+'.png')),size=320,
                              samples=18,columns=6 if b-a>12 else 4))
        names.extend(name for name,_ in jobs)
    assert all((OUT/(n+('.fbx' if n.startswith('SM_') else '.png'))).stat().st_size>1024 for n in names)
    manifest=OUT.parents[1]/'Saved'/('aurora_ports'+group+'.txt')
    manifest.write_text(''.join(n+'\n' for n in names),encoding='utf-8')
    print('ATLAS',len(names),'exports ready',manifest,flush=True)


def keepsake(k, i):
    # Sized for a square inventory tile. The gesture and readable outline come first.
    if i==0:  # A comb cut across a baleen plate.
        k.box((10,58,13),(0,0,17),c=4,mat="Bone")
        for n in range(-3,4):
            line(k,(0,n*8,13),(0,n*8,-23+abs(n)*2),[4.5,1],"Bone")
        k.box((4,57,6),(5,0,18),c=1,mat=B)
        globe(k,(8,0,18),11,Z)
    elif i==1:  # Copper coins still attached to their reeds.
        for j in (-1,0,1):
            line(k,(0,0,-22),(0,18*j,19-j*j*12),[4,2],"Kelp")
            k.tube(13,4,M=T(j*3,18*j,19-j*j*12) @ RY(90),seg=13,mat=Z)
            rim(k,(j*3+3,18*j,19-j*j*12),12,4,B)
        k.ring(8,4,9,(0,0,-15),seg=8,mat=B)
    elif i==2:
        k.lathe([(5,-30),(14,-11),(21,11),(9,25),(0,28)],5,mat="Glass")
        branch(k,[(10,-11,21),(14,0,-17),(0,0,-32)],[5,4,1],B)
        line(k,(12,0,14),(4,13,13),3,W)
        globe(k,(20,1,2),14,C)
    elif i in (3,20,27):  # Bottle of glaze, an iron barb, and a blue pearl.
        if i==20:
            for j in SIDES:
                line(k,(0,-10,-26),(0,13,22),[5,8],"Steel")
                line(k,(0,13,22),(0,j*16+4,3),[7,.4],"Steel")
            rim(k,(0,-10,-26),10,4)
            globe(k,(7,9,14),10,"Rust")
        else:
            shade="Cinder" if i==3 else "Ink"
            k.lathe([(0,-24),(16,-23),(22,-11),(20,5),(9,13),(10,20),(0,20)],9,mat=shade)
            k.tube(8,9,(0,0,18),seg=7,mat="Wood")
            k.ring(12,6,6,(0,0,16),seg=9,mat=B)
            if i==3:
                for j in range(4):
                    k.sweep([(17,-9+j*6,7),(23,-9+j*6,-j*4)],[4,2],6,mat=G)
            else:
                globe(k,(19,0,-7),22,C)
                rim(k,(17,0,-7),14,3)
    elif i==4:
        for j in range(6):
            ray(k,0,0,j*pi/3,29,13,"Coral")
        globe(k,(7,0,0),24,"Ink")
        beads(k,0,0,9,7,G,5,17)
    elif i==5:
        rim(k,(0,0,0),20,5)
        for j in SIDES:
            line(k,(0,14*j,0),(0,24*j,0),3,"Steel")
            ray(k,0,0,0 if j>0 else pi,34,9,"Rust" if j>0 else "Steel",6)
        globe(k,(11,0,0),14,Z)
    elif i in (6,30):
        # Open the bell into a trumpet when it comes from Conch Hall.
        colour="Cloth" if i==6 else "Shell"
        k.lathe([(0,-17),(21,-22),(25,-17),(19,-10),(13,12),(5,20),(0,21)],11,mat=colour)
        k.ring(23,5,6,(0,0,-15),seg=11,mat=B)
        if i==6:
            rim(k,(0,0,21),8,3)
            globe(k,(0,0,-22),10,G)
            for j in SIDES: ray(k,0,7,j*1.05,32,9,C)
        else:
            coil=[(17,(2+.38*j)*cos(j*.29),1+(2+.38*j)*sin(j*.29)) for j in range(36)]
            k.sweep(coil,3,7,mat=Z)
            line(k,(0,0,17),(0,0,29),5,B)
    elif i==7:
        k.tube(16,29,(0,0,-24),seg=12,mat="Shell")
        k.ring(16,5,6,(0,0,-16),seg=12,mat=B)
        branch(k,[(0,0,4),(0,-5,19),(0,5,35)],[4,10,.3],G)
        globe(k,(7,-2,13),11,W)
    elif i==8:
        k.sweep([(0,19,1),(0,19,-16),(0,3,-23),(0,-16,-16),(0,-15,0),(0,1,12)],
                [.2,6,9,10,8,5],8,mat="Rust")
        rim(k,(0,0,20),11,5)
        k.ring(8,5,6,(0,0,8),seg=9,mat="Steel")
    elif i==9:
        for n in range(3):
            p=[(8*cos(j*.28+n*2.09),22*sin(j*.28+n*2.09),-25+j*1.68) for j in range(31)]
            k.sweep(p,3.2,6,mat=(Z,B,"Steel")[n])
        globe(k,(0,0,0),22,W)
    elif i==10:
        for n in range(6):
            ray(k,0,-8,n*pi/3,32,11,"Moss")
        globe(k,(8,0,0),31,"Shell")
        rim(k,(7,0,0),19,3,B)
    elif i==11:
        k.ring(21,6,8,M=RY(90),seg=14,mat=B)
        k.tube(15,4,M=T(-4,0,0) @ RY(90),seg=14,mat="Slate")
        ray(k,0,-8,.29,42,10,G,9)
        globe(k,(9,0,-7),13,B)
        beads(k,0,0,18,8,"Steel",5,4)
    elif i==12:
        k.rock((47,47,34),(0,0,-8),n=16,mat="Shell")
        for j in range(7):
            globe(k,(14*sin(j*1.7),15*cos(j*1.7),4+j*2),17-j,Z if j%2 else W)
    elif i==13:
        globe(k,(0,0,0),41,"Bone")
        k.ring(23,5,8,(0,0,0),seg=11,mat=B)
        for j in SIDES:
            ray(k,0,2,.98*j,33,8,"Cloth",10)
        globe(k,(19,0,2),13,C)
    elif i in (14,16,25,34):
        shade={14:"Cinder",16:"Coral",25:"Crystal",34:Z}[i]
        if i==25:
            rim(k,(0,0,0),27,8,"Starstone")
            rim(k,(3,7,3),22,5,B)
            globe(k,(8,-6,0),19,shade)
            return
        for j in [-1,0,1]:
            pivot=T(0,j*5,-21) @ RX(-j*(35 if i==14 else 22))
            h=55-13*abs(j)
            k.lathe([(0,0),(10,8),(12,h-13),(0,h)],6,M=pivot,mat=shade)
            line(k,(10,0,9),(11,0,h-14),1.8,G if i!=34 else W,M=pivot)
        k.ring(18,6,7,(0,0,-14),seg=9,mat=B)
    elif i==15:
        for j in range(4):
            p=[(16*sin(n*.29+j*pi/2),16*cos(n*.29+j*pi/2),n*2-24) for n in range(25)]
            k.sweep(p,[5,8,3],7,mat="Moss" if j==0 else "Wood")
        k.ring(20,4,8,(0,0,-16),seg=9,mat=B)
    elif i==17:
        k.tube(3,62,(0,-17,-30),seg=7,mat=B)
        k.sheet(lambda u,v:(12*sin(v*pi)+6*sin(u*pi),-16+48*u*(1-.78*v),-16+42*v),8,7,t=4,mat="Paper")
        k.sweep([(7,-17,14),(12,8,2),(9,22,-11)],[3,3,1],7,mat=Z)
    elif i==18:
        for j in (-1,0,1):
            k.ring(13,6,9,M=T(0,0,j*19) @ RY(90) @ RX(j*32) @ SC(1.31,1,1),
                   seg=12,mat=B if j==0 else "Slate")
    elif i==19:
        for s in SIDES:
            branch(k,[(0,0,-19),(0,s*18,0),(0,s*15,21)],[9,7,1],"Coral")
            globe(k,(0,s*15,21),11,Z)
            ray(k,13*s,-3,.83*s,19,5,C)
        k.ring(13,5,8,(0,0,-17),seg=10,mat=B)
    elif i==21:
        k.gear(16,9,8,M=RY(90),mat=B)
        for j in range(4):
            pivot=T(3,0,0) @ RX(90*j)
            k.box((6,13,24),(0,4,19),c=2,M=pivot,mat="Cloth")
            k.box((6,18,6),(0,4,24),c=2,M=pivot,mat=Z)
        globe(k,(9,0,0),15,G)
    elif i in (22,28,31):
        if i==31:
            for n in range(5):
                ray(k,n*2-5,n*7-15,1.15,12,5,"Bone")
            branch(k,[(0,-13,-29),(0,0,10),(0,10,30)],[1,16,7],"Bone")
            globe(k,(2,9,21),15,"Rust")
        else:
            for j in range(-2,3):
                pivot=T(0,j*5,-24) @ RX(-j*12)
                k.sweep([(0,0,0),(0,0,11),(0,0,59-8*abs(j))],[4,8,.2],5,M=pivot,mat=C if i==22 else "Steel")
                line(k,(9,0,10),(2,0,55-8*abs(j)),1.7,"Coral" if i==22 else "Kelp",M=pivot)
        k.ring(14,7,8,(0,0,-14),seg=9,mat=B)
    elif i==23:
        k.lathe([(0,-25),(15,-18),(22,-6),(18,10),(0,34)],10,mat=G)
        for s in SIDES:
            ray(k,0,-7,s*.78,21,7,"Shell",19)
        globe(k,(20,0,1),(7,9,19),"Ink")
    elif i==24:
        k.rock((22,51,45),(0,0,0),n=16,mat="Shell")
        spiral=[(12,(2+j*.48)*sin(j*.34),(2+j*.48)*cos(j*.34)) for j in range(39)]
        k.sweep(spiral,3,6,mat="Slate")
        globe(k,(14,0,0),8,G)
    elif i==26:
        k.rock((41,49,47),(0,0,0),n=18,mat="Basalt")
        for y,z,r in ((7,6,8),(-7,-8,7),(-10,10,5),(10,-9,4)):
            rim(k,(18,y,z),r,3,"Cinder")
            globe(k,(18,y,z),r,G)
    elif i==29:
        k.lathe([(7,-23),(10,-12),(10,9),(21,10),(21,19),(14,25),(0,25)],8,mat="Steel")
        for n in range(3):
            k.ring(12,5,6,(0,0,-16+n*9),seg=8,mat="Ice")
        globe(k,(17,0,19),16,Z)
        for s in SIDES:
            ray(k,0,2,s*2.1,32,7,"Ice")
    elif i==32:
        rim(k,(0,0,11),19,7,"Steel")
        k.box((25,46,32),(0,0,-10),c=5,mat="Shell")
        globe(k,(14,0,-4),14,G)
        k.box((4,7,14),(14,0,-14),c=1,mat=B)
    elif i==33:
        for j in [-1,0,1]:
            line(k,(0,-6+j*9,-24),(0,6+j*9,22),4,"Steel")
            globe(k,(0,6+j*9,22),10,C)
        coil=[(16*cos(j*.46),18*sin(j*.46),-18+j*.68) for j in range(51)]
        k.sweep(coil,3,7,mat=B)
    elif i==35:
        k.tube(23,7,M=T(-7,0,0) @ RY(90),seg=18,mat="Rust")
        rim(k,(1,0,0),24,4)
        rim(k,(6,0,12),6,3,"Shell")
        k.sweep([(6,-15,1),(6,0,-16),(6,15,1)],3,6,mat=G)
        line(k,(6,0,-14),(6,0,7),3,G)
    else:
        raise ValueError(i)


if __name__=='__main__':
    main()
