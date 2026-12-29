"""Build the twenty crews' held equipment and independent inventory icons.
Use --starters for the portrait artists, --held for all held FBXs and --icons for the item plates.
The local Z axis follows the handle. Every grip is at zero in the original weapon's orientation.
"""
from pathlib import Path
import math, sys
from functools import partial
here=Path(__file__).resolve().parent
sys.path[:0]=[str(here),str(here.parent)]
import kit_common as kc
import kit_icons as ki
from kit_common import T, RX, RY, RZ, SC, curve
import vigil_gear as vg
from reach_gear import PEOPLE, MOTIFS, gear, ROOT
OUT=ROOT/"Art/Export"
SHEETS=ROOT/"Docs/ArtSheets"
SAVED=ROOT/"Saved"
def insignia(k,i,j,at,r):
    ground,gem,trim=MOTIFS[i].split()[-3:]
    mode=i//5
    def axis(angle): return T(*at) @ RX(angle) @ RY(90)
    if mode==0:
        k.gear(r,7+(i+j)%5,0.23*r,M=axis(0),mat=trim,hole=.58)
        for n in range(5):
            k.sweep([(0,r*.8,0),(0,1.4*r,.18*r)],[r*.17,.15],6,M=T(*at)@RX(72*n),mat=trim)
    elif mode==1:
        for s in [-1,1]:
            k.sweep(curve([(0,0,-r),(0,s*r,-r*.3),(0,s*r,r*.6),(0,0,1.5*r)],14),
                    [1,r*.17,.12*r,.1],7,M=T(*at),mat=trim)
    elif mode==2:
        for n in (0,1):
            k.ring(r*(1-.22*n),r*.14,r*.2,seg=28,M=axis(n*40)@RX(40*n),mat=trim)
        for a in (0,120,240): k.ball((.36*r,)*3,(0,r,0),M=T(*at)@RX(a),mat=gem)
    elif mode>=4:
        # The Aurora guilds use open silhouettes visible at distance. Rings, feather
        # vanes, lattice, saw teeth, sunburst, twin nautilus.
        if mode==4:
            for d in (0,1):
                k.ring(r*(1-.4*d),r*.16,r*.31,seg=8,M=axis(22.5+45*d),mat=trim)
            for n in range(4):
                k.sweep([(0,r*.55,0),(0,r*1.4,0)],[r*.16,.15],7,M=T(*at)@RX(90*n+45),mat=gem)
        elif mode==5:
            for sign in (-1,1):
                for n in range(3):
                    k.sweep(curve([(0,0,-r*.7),(0,sign*r*.5,(n-1)*r*.38),(0,sign*r*(1.33-.22*n),r*(.2+n*.56))],10),
                            [.5,r*.19,.05],7,M=T(*at),mat=trim if n%2==0 else ground)
        elif mode==6:
            for d in range(3):
                k.ring(r,r*.13,r*.22,seg=3,M=axis(d*40),mat=trim)
        elif mode==7:
            k.gear(r,11,r*.36,M=axis(0),mat=trim,hole=.58,spokes=3)
            for n in range(3):
                k.ball((r*.33,)*3,(0,r*.79,0),M=T(*at)@RX(n*120),mat=gem)
        elif mode==8:
            for n in range(9):
                k.sweep([(0,r*.23,0),(0,r*.88,0),(0,r*(1.15+(n%2)*.23),0)],[r*.16,r*.21,.05],6,M=T(*at)@RX(n*40),mat=trim if n%2 else ground)
        else:
            for m in (0,1):
                k.sweep([(0,r*(n+2)/21*math.cos(n*.21),r*(n+2)/21*math.sin(n*.21)) for n in range(28)],
                    [r*.1,r*.16,.1],7,M=T(*at)@RX(m*180),mat=trim)
    else:
        for a in (0,90,180,270):
            k.sweep([(0,r,0),(0,0,r)],[.18*r,.12*r],6,M=T(*at)@RX(a),mat=trim)
            k.sweep([(0,r,0),(0,1.5*r,0)],[.24*r,.1],6,M=T(*at)@RX(a),mat=trim)
    vg.jewel(k,at,r*.46,gem)

def weapon(k,i,j):
    b,g,t=MOTIFS[i].split()[-3:]
    f=i%5
    q=i//5 if i<20 else (i//5-4)%4
    a=j%3
    style=j//3
    h=(1.,.85,.92,1.1,1.06,1.22,.97,.88,1.18)[j]
    if f==2:
        r=66*h
        end=-17-3.5*style
        for s in (-1,1):
            k.sweep(curve([(0,0,0),(0,14+a*6,.38*r*s),(0,end-5,.72*r*s),(0,end,r*s)],24),
                    [3.1,5.,3.,1.3],9,mat=t)
            k.sweep(curve([(0,1,0),(0,24+a*6,.36*r*s),(0,end+4,.74*r*s),(0,end,r*s)],19),
                    [1,2.5,2.,.3],7,mat=b)
            for p in range(1+q):
                k.sweep([(0,8+a*3,(16+4*p)*s),(0,26+2*p+a*3,(19+8*p)*s)],[3,.2],6,mat=t)
            k.sweep([(0,end,r*s),(0,end-9,0)],.56,5,mat='Linen')
            if style==1:k.sweep([(1,-8,41*s),(0,15,38*s),(0,20,54*s)],[3,2,.15],6,mat=b)
            if style==2:k.gear(10,12,3,M=T(0,end,s*r*.85)@RY(90),mat=t)
            insignia(k,i,j,(3,9+a*3,21*s),7)
        k.lathe([(3,-13),(3.2,13)],12,mat='Leather')
    elif f==3:
        k.lathe([(0,-15),(3.7,-11),(2.1,7),(4,10)],10,mat="Leather")
        k.sweep([(0,-12,8-4*style),(0,0,10),(0,13,6+5*a)],[.35,3,.45],8,mat=t)
        for side in range(1+(style==2)):
            end=(1-2*side)*(a*6+4-q*2)
            for d in [0,1]:
                k.sweep([(d,0,9),(d,3-a*3,19),(d,end*.7,33*h),(0,end*1.4,52*h)],
                        [5,6+a,3+style,.2] if not d else [1.6,.75,1,.1],7,flat=.34,mat=t if not d else g)
        if style==1:
            for z in (18,24,30):k.sweep([(0,0,z),(0,-9,z-6)],[3,.2],5,mat=b)
        insignia(k,i,j,(2,0,10),4.5)
    elif f==4:
        k.lathe([(0,-48),(3,-42),(3,-14),(2.4,13),(3.5,28),(1,35)],12,mat=t)
        for n in range(2+a):
            k.box((13+3*(n%2),4,3),(3,0,-40+n*5),c=.6,mat=b)
        for n in range(2+style):
            k.ring(4.4,1.8,2.4,(0,0,12+4*n),mat='Brass')
        k.gear(16 if style!=1 else 12, 10+2*q,4,hole=.58,spokes=5,M=T(0,0,36)@RX(90),mat=t)
        for s in (-1,1):
            k.sweep([(0,0,19),(s*15,0,22),(s*(16+a*3),0,39),(s*13,0,48+style*5)],[3,3,2.5,.3],7,mat=b)
        m=k.mark()
        insignia(k,i,j,(0,0,36),11)
        k.repeat(m,[RZ(90)],keep=False)
        k.sweep([(4*math.cos(t*.62),4*math.sin(t*.62),10+t*.61) for t in range(34)],.75,6,mat=g)
    else:
        k.lathe([(0,-78*h),(3,-75*h),(3.8,-66*h),(2.7,0),(3.1,39*h),(5,50*h),(0,53*h)],12,mat=t)
        k.lathe([(2.95,-14),(3,14)],10,mat='Leather')
        k.sweep([(3*math.cos(n*.7),3*math.sin(n*.7),n*.68-14) for n in range(42)],.6,6,mat=b)
        for z in (-65*h,-16,16,34*h,42*h):
            k.ring(4.8,2.1,3,(0,0,z),mat="Brass")
        if f==0:
            for s in (-1,1):
                k.sweep(curve([(0,0,43*h),(-2,20*s,55*h),(0,s*(19-4*a),75*h),(0,s*(4+4*q),86*h)],15),
                        [4.5,3.4,2.4,.4],9,mat=b)
                if style==1:k.sweep([(0,s*14,56*h),(0,s*28,63*h),(0,s*31,83*h)],[4,2,.2],6,mat=t)
                if style==2:k.ring(9,2,3,M=T(0,s*15,79*h)@RY(90),mat=t)
            insignia(k,i,j,(0,0,66*h),14+1.2*a)
        elif f==1:
            z=61*h
            if style==1:
                k.lathe([(0,-27),(15,-25),(17,-20),(15,17),(10,26),(0,30)],8,M=T(0,0,z)@RX(90),mat=b)
            else:
                k.box((28,42+a*7,30),(0,0,z),c=4,mat=b)
            for s in (-1,1):
                k.box((30,5,32),(0,s*(21+3*a),z),c=1.6,mat=t)
                if style==2:
                    for l in (-1,1):
                        k.sweep([(0,s*19,z+l*13),(0,s*36,z+l*25)],[5,.5],8,mat=t)
                if q in (1,2):k.sweep([(0,s*12,z+11),(0,s*16,z+30)],[5,.5],7,mat=t)
            insignia(k,i,j,(15,0,z),13)
    if f in (2,3): k.v=[RZ(90).to_3x3()@p for p in k.v]

def offhand(k,i,j):
    b,g,t=MOTIFS[i].split()[-3:]
    if j in (9,12):
        k.lathe([(0,-20),(7,-15),(12,-8),(12,7),(6,12),(4,18),(0,18)],8 if j==12 else 14,mat=b)
        for n in range(4+i%4):
            k.sweep([(0,3,-17),(0,14,-6),(0,14,6),(0,5,16)],1.6,6,M=RZ(n*360/(4+i%4)),mat=t)
        if j==9:k.ring(7,2,3,M=T(0,0,22)@RY(90),mat='Brass')
        else:vg.jewel(k,(0,0,18),6,g)
        insignia(k,i,j,(14,0,0),8)
    else:
        k.lathe([(0,-3),(19,-3),(22,0),(17,4),(0,6)],6+i%5,M=RY(90),mat=b)
        k.ring(20,3,3,seg=6+i%5,M=T(2,0,0)@RY(90),mat=t)
        if j==11:
            for a in (0,90,180,270):
                k.sweep([(1,18,0),(2,24,4),(0,29,7)],[3,2,.2],8,M=RX(a),mat=t)
        insignia(k,i,j,(6,0,0),14)

def artifact(k,i,j):
    b,g,t=MOTIFS[i].split()[-3:]
    if j<9:
        weapon(k,i,j)
        if i%5 in (2,3):
            rot=RZ(-90).to_3x3()
            k.v=[rot@p for p in k.v]
        if i%5==3:k.repeat((0,0),[T(0,-18,0)@RX(12)])
        elif i%5!=4:
            for p in k.v:p.z*=.68;p.y*=1.25
        return
    if j<13:return offhand(k,i,j)
    if j>=25:
        import vigil_jewels
        return vigil_jewels.make(k,i,j,insignia)
    form=(j-13)//4
    part=(j-13)%4
    mode=i%5
    vg.BODY[mode]=b
    vg.FIBRE[mode]=b
    vg.TRIM[mode]=t
    vg.GEM[mode]=g
    vg.item(k,mode,5+part)
    if part==0:
        for s in (-1,1):
            k.sweep([(0,s*10,11),(0,s*(15+form*5),17),(0,s*(17+form*5),22+form*6)],[3,2,.3],7,mat=t)
        insignia(k,i,j,(16,0,11),6+form)
    elif part==1:
        for s in (-1,1):
            for n in range(form+1):k.ball((29,20,12),(0,s*(23+3*n),-8-n*8),mat=t if n%2==0 else b)
        insignia(k,i,j,(20,0,-22),9)
    else:
        for s in (-1,1):
            for z in range(1+form):k.ring(12,2,4,(0,s*12,4+5*z),mat=t)
            insignia(k,i,j,(11,s*12,3),6)

def bake():
    starters="--starters" in sys.argv
    icons="--icons" in sys.argv
    aurora="--aurora" in sys.argv
    ids=range(20,50) if aurora else range(20)
    if "--crew" in sys.argv:ids=[int(sys.argv[sys.argv.index("--crew")+1])]
    done=[]
    for i in ids:
        jobs=[]
        for j,name in enumerate(gear(i)):
            if icons:
                jobs.append(("T_Item_"+name,(partial(artifact,i=i,j=j),15 if i%5!=4 or j>=9 else 72,10,-32 if j<9 else 0,"Brass")))
                done.append("T_Item_"+name)
                continue
            if (starters and j!=0) or j>=13:continue
            kc.reset_scene()
            k=kc.Kit("SM_Held"+name,"Brass")
            if j<9:weapon(k,i,j)
            else:offhand(k,i,j)
            obj=k.finish(rays=6)
            kc.export_fbx([obj],str(OUT/(k.name+".fbx")))
            done.append(k.name)
        if icons:
            if "--resume" in sys.argv:
                jobs=[p for p in jobs if not (OUT/(p[0]+".png")).exists()]
            if not jobs:continue
            bad=ki.render_icons(jobs,str(OUT),str(SHEETS/("Armour_"+PEOPLE[i][0]+".png")),size=1152 if "--hd" in sys.argv else 320,samples=12 if "--hd" in sys.argv else 18,columns=6)
            print("CHECK",PEOPLE[i][0],bad,flush=True)
    category="icons" if icons else "starters" if starters else "held"
    if "--crew" not in sys.argv:
        (SAVED/(("aurora_" if aurora else "reach_")+category+".txt")).write_text("\n".join(done)+"\n",encoding="utf-8")
    print("REACH OK",category,len(done),flush=True)
if __name__=="__main__":bake()
