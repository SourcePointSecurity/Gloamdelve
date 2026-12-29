"""Original wearable cast-metal fittings for the fifty guilds, 600 meshes.
Use Blender background --check before --export. Each object keeps its rig origin.
Sample jobs use --range FIRST LAST (half-open crew indices).
"""
from pathlib import Path
import sys, json, argparse, math, time
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
import reach_armour as ar
from reach_armour import ROOT,gear,MOTIFS,kc,RX,RY,RZ,T,SC,curve

SEATS=("Head","Shoulder","Glove","Boot")
SAVE=ROOT/"Saved"
EXPORT=ROOT/"Art"/"Export"
# Materials already used in the handheld models. Keep any glass inserts solid.
SOLID={"Water":"Teal","Glass":"Crystal","Glow":"Amber"}

def motif(k,i,j,matrix,scale):
    mark=k.mark()
    ar.insignia(k,i,j,(0,0,0),scale)
    k.repeat(mark,[matrix],keep=False)

def vane(k,pts,width,mat,flat=.45):
    k.sweep(curve(pts,10),[width,.9*width,.48*width,.16],7,flat=flat,mat=mat)

def cap(k,i,j,w,d,base,gem,trim):
    # In the rest pose the helmet centre is 9.4 cm above the head pivot, +Y is back.
    # A split brow leaves room for the eyes and a coif. Marks face -Y.
    wide=11.5+w*.47
    deep=12.9+w*.46
    for s in (-1,1):
        pts=[]
        for q in range(11):
            a=math.radians(5+q*13)
            pts.append((s*wide*math.sin(a),1.65-deep*math.cos(a),12+math.cos(a)*2+.8*w))
        k.sweep(pts,[2.3,1.9,1.2,.42],8,mat=trim,flat=.72)
        flank=1.7*d-.7
        for layer in range(1+w):
            side=s*(8+.9*layer)
            vane(k,[(side,-6+layer*2,14),(side*1.26,-5,20+layer),
                    (side*1.43,flank+layer*3,21+d),(side*(1.2+.11*d),2+layer*4+flank,23+d*1.43+w-layer*1.7)],
                 1.5+.38*w,trim if not layer else base)
        k.ball((3.3,3.3,3.3),(s*(wide-.4),-.4,13+.65*w),seg=9,rows=5,mat=gem)
    k.ball((7,4,7),(0,-10.7-.3*w,14.7+w),seg=12,rows=6,mat=base)
    motif(k,i,j,T(0,-12.3-w*.47,15+w)@RZ(-90)@RX(d*13),3.4+.54*w)

def mantel(k,i,j,w,d,base,gem,trim):
    # The game blends clavicle and upper arm motion and mirrors the left piece.
    slip=1.4*d-2
    for layer in range(1+w):
        x=5+layer*2.6
        k.ball((16+1.5*w,22.7+1.8*w-1.65*layer,10.6-layer),
            (x,0,4.0-layer*3.1),seg=12+2*d,rows=6,mat=base if layer!=1 else trim)
        mark=k.mark()
        k.ring(8.2-.28*layer,.88+.17*w,1.28,seg=18,mat=trim)
        k.repeat(mark,[T(x+.5,0,4.6-layer*3.1)@RY(15)@SC(1,1.34,1)],keep=False)
    for n in range(2+d%3):
        y=(n-.5*(1+d%3))*4.
        vane(k,[(4,y,6),(8,y,9),(9+slip,y+1,10+w),(12+w*1.7,y+3+n,10+(n%2)*2.2+w*1.62)],
             1.45+.3*w,trim if n%2==0 else base)
    motif(k,i,j,T(10,-4,7.8)@RZ(-31)@RY(-32)@RX(slip*4),3.95+.38*w)

def cuff(k,i,j,w,d,base,gem,trim,boot):
    # X faces the front of the shin. Both limbs run down local +Z.
    distance=19.8 if boot else 15.1
    size=(8.4 if boot else 6.6)+.48*w
    length=18 if boot else 12
    ang=(9+d*3 if boot else -45+d*8)
    for n in range(2+w):
        z=distance-length*.47+length*.94*n/(1+w)
        k.ring(size*(1.03-.075*n),.72+.13*w,1.5+.27*w,(0,0,z),seg=16+2*d,mat=trim if n in (0,1+w) else base)
    panel=RZ(ang)@T(size-.4,0,distance)
    k.ball((3.3,8+1.2*w,length+4),seg=12,rows=7,mat=base,M=panel)
    for sign in (-1,1):
        m=k.mark()
        vane(k,[(.12,sign*1,-length*.48),(.62,sign*(3+w*.4),-length*.14),
                (1.26,sign*(3.4+w*.67),length*.39),(.1,sign*(3.5+.63*d),length*.61)],
             .83+.2*w,trim)
        k.repeat(m,[panel],keep=False)
    motif(k,i,j,panel@T(1.85,0,-.9)@RX(20*d),3.37+.3*w)

def build(i,j,name):
    w,slot=divmod(j-13,4)
    d=i%5
    materials=[SOLID.get(m,m) for m in MOTIFS[i].split()[-3:]]
    k=kc.Kit("SM_Gear"+SEATS[slot]+"Crest_"+name,materials[0])
    if slot==0:cap(k,i,j,w,d,*materials)
    elif slot==1:mantel(k,i,j,w,d,*materials)
    else:cuff(k,i,j,w,d,*materials,slot==3)
    # Keep emblem cuts consistent with the corresponding inventory plates.
    k.mats[:]=[SOLID.get(m,m) for m in k.mats]
    assert len(k.v)>75 and all(math.isfinite(x) and abs(x)<46 for point in k.v for x in point),k.name
    return k

def main(args):
    t=time.monotonic()
    data={}
    first,last=args.range
    assert 0<=first<last<=50
    key=f"fittings_{first}_{last}"
    for i in range(first,last):
        for j in range(13,25):
            if args.export:kc.reset_scene()
            k=build(i,j,gear(i)[j])
            assert k.name not in data
            record={"verts":len(k.v),"materials":list(k.mats)}
            if args.export:
                dst=EXPORT/(k.name+".fbx")
                if not args.resume or not dst.exists():
                    obj=k.finish(rays=6)
                    obj.data.calc_loop_triangles()
                    record["triangles"]=len(obj.data.loop_triangles)
                    assert record["triangles"]<=6500, (k.name,record["triangles"])
                    kc.export_fbx([obj],str(dst))
                assert dst.is_file() and dst.stat().st_size>12000,k.name
            data[k.name]=record
        print("FITTINGS",i,len(data),round(time.monotonic()-t,1),flush=True)
    assert len(data)==(last-first)*12
    (SAVE/(key+".json")).write_text(json.dumps(data,indent=1))
    if args.export:(SAVE/(key+".txt")).write_text("\n".join(data)+"\n")
    print("FITTINGS DONE",key,len(data),round(time.monotonic()-t,1),flush=True)

if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("--range",type=int,nargs=2,default=(0,50))
    cli.add_argument("--export",action="store_true")
    cli.add_argument("--check",action="store_true")
    cli.add_argument("--resume",action="store_true")
    main(cli.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []))
