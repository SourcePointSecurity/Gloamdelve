"""Sixty-seven starter and harbour fittings. Coordinates are cm in the existing armour rig.
Use Blender -b -t 4 -P Tools/blender/vigil_foundry.py -- --export.
Each symbol is modelled in its own plane, then fixed to the band using a local mount.
"""
from pathlib import Path
import sys, math, hashlib, json, argparse
sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.dont_write_bytecode = True
import bpy
import kit_common as kc
from kit_common import T, RX, RY, RZ, SC, curve

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'Art' / 'Export'
SAVE = ROOT / 'Saved'
SEATS = ('Head', 'Shoulder', 'Glove', 'Boot')

# Trade, weight, backing, enamel, rim. The four IDs map to the seats above.
WORKS = """
quill 0 Ink Amber Brass ReadingHood OilclothRobe WaxedGloves FeltSlippers
port 1 Teal Crystal Steel DiversCowl DiversJacket WireMitts SiltWaders
flame 0 Rust Amber Brass WickCap SailclothJerkin LinesmansGrips OilskinOvershoes
shell 2 Basalt Shell Steel BarnacleHelm BarnacleMantle BarnacleGrips BarnacleBoots
wing 0 Bone Teal Brass GullMask GullfeatherCloak GullfeatherCuffs GullfootBoots
star 0 Kelp Crystal Brass ChartCap SignalCoat ThimbleGloves ReedSlippers
gear 2 Rust Amber Steel KettleHelm BulkheadPlate ViceGauntlets BallastBoots
net 1 Kelp Teal Bone NetCoif NetmendersVest SplicingGloves NetShoes
quill 1 Ink Crystal Steel UshersShako UshersCoat UshersGloves UshersShoes
port 2 Rust Teal Brass BoilerHelm BoilerplateCoat HaulersGauntlets LeadSoles
bell 2 Steel Amber Brass BellCasque BellmetalCuirass BellmetalFists BellmetalGreaves
shell 1 Coral Teal Shell ShoalCrown ShoalMantle ShoalGrips ShoalTreads
flame 2 Basalt Amber Rust KilnMask KilnPlate KilnFists KilnSabatons
leaf 0 Moss Teal Bone GroveHood GroveCoat GroveWraps GroveShoes
gear 1 Steel Crystal Brass RelayVisor RelayVest RelayCuffs RelayBoots
wing 1 Ink Teal Bone WakeMask WakeShroud WakeGauntlets WakeSoles
net 0 Cloth Amber Bone - FeltCoat FeltGloves DocksideBoots
"""
def seal(k, code, matrix, size, face, stone, metal):
    """Face out of local Z. Separate raised emblems keep a crisp silhouette when gilded."""
    start = k.mark()
    k.tube(1., .42, seg=12, c=.12, mat=face)
    k.torus(.93, .095, (0,0,.17), seg=18, sides=6, mat=metal)
    if code in ('quill','wing','leaf'):
        # Pierced sprig and fan of feathers.
        for i in (-1,1):
            for j in range(3):
                h = -.53 + j*.38
                spread = (.84 if code=='wing' else .52) - .065*j
                k.sweep([(0,h,.27),(i*spread*.48,h+.32,.42),(i*spread,h+.51,.36)],
                        [.105,.20,.022],6,flat=.6,mat=metal if j!=1 else stone)
        k.sweep([(0,-.87,.23),(.01,.34,.44),(-.09,.87,.38)],[.08,.11,.02],6,mat=stone)
    elif code in ('gear','port'):
        k.gear(.82,9,.19, (0,0,.33),hole=.55,spokes=3,mat=metal) if code=='gear' else k.ring(.76,.18,.18,(0,0,.32),seg=12,mat=metal)
        k.ball((.91,.91,.56),(0,0,.34),seg=10,rows=6,mat=stone)
        if code=='port':
            for i in range(6):
                k.ball((.14,)*3,(.68,0,.42),seg=6,rows=4,M=RZ(i*60),mat=face)
    elif code in ('bell','shell'):
        if code=='bell':
            k.lathe([(0,-.53),(.59,-.53),(.53,-.35),(.42,-.17),(.38,.27),(.3,.45),(.14,.57),(0,.62)],
                    seg=12,M=T(0,.08,.27)@RX(-90)@SC(1,.55,1),mat=metal)
            k.ball((.32,.32,.38),(0,-.59,.33),seg=8,rows=5,mat=stone)
        else:
            for i in range(7):
                angle=math.radians(-56+i*18.67)
                k.sweep([(0,-.55,.36),(.62*math.sin(angle),.70*math.cos(angle)-.41,.52),(.9*math.sin(angle),1.18*math.cos(angle)-.43,.24)],
                        [.065,.145,.12],5,flat=.72,mat=metal if i%2==0 else stone)
            k.ball((.58,.45,.42),(0,-.48,.37),seg=9,rows=5,mat=stone)
    elif code=='net':
        for i in (-1,1):
            for j in (-1,0,1):
                k.box((1.5 if not j else 1.26,.12,.12),(0,.42*j,.23+(i+1)*.05),c=.04,M=RZ(i*45),mat=metal)
        k.ball((.45,.45,.31),(0,0,.4),seg=9,rows=5,mat=stone)
    elif code=='flame':
        for i in (-1,0,1):
            k.sweep(curve([(0,-.59,.27),(i*.63,-.25,.3),(i*.39,.33,.42),(i*.29+.19,.87-abs(i)*.54,.27)],9),
                    [.16,.27,.12,.02],7,flat=.71,mat=stone if i==0 else metal)
    elif code=='star':
        for i in range(8):
            k.sweep([(0,0,.27),(.34,0,.42),(.87 if i%2==0 else .59,0,.26)],
                    [.13,.16,.02],5,flat=.62,M=RZ(i*45),mat=metal)
        k.ball((.47,.47,.37),(0,0,.46),seg=8,rows=5,mat=stone)
    else:
        raise ValueError(code)
    k.repeat(start,[matrix@SC(size,size,size)],keep=False)

def piece(i, seat, name, code, w, face, stone, metal):
    k=kc.Kit("SM_Gear"+SEATS[seat]+"Crest_"+name,face)
    etch=i%4
    if seat==0:
        # Low brow band. Avoid the eyes, ears and the upper silhouettes of the stock helmets.
        h=14.3+.89*w+etch*.38
        for side in (-1,1):
            points=[]
            for a in range(0,131,10):
                angle=math.radians(a)
                points.append((side*(11.76+.53*w)*math.sin(angle),
                               1.2-(13.51+.39*w)*math.cos(angle),h+math.sin(1.9*angle)*1.46-.19*a/10))
            k.sweep(points,[1.16+.18*w,1.29,.86,.23],7,flat=.7,mat=metal)
            for j in range(1+w):
                angle=math.radians(42+j*20+etch*3)
                x=side*math.sin(angle)*11.88
                y=1.2-13*math.cos(angle)
                k.sweep([(x,y,h+1.1),(x*1.05,y+.9,h+3.25),(x*1.09,y+2.17,h+4.6+.71*etch-j)],
                        [.91,1.03,.10],6,flat=.47,mat=stone if j==0 else metal)
        m=T(0,-12.32-.56*w,h+.63)@RX(83)@RZ(13 if code in ('leaf','quill') else 0)
        size=3.4+.52*w
    elif seat==1:
        # A curved outer pauldron; local origin and pairing match the clavicle blend.
        k.ball((15.4+1.35*w,22.65+1.77*w,10.61),(5.71,.74,4.92),seg=14,rows=7,mat=face)
        for i in range(2+w):
            x=4.72+2.62*i
            k.sweep(curve([(x-1,-10,4.22),(x+2.21,-7.45,7.62),(x+2.74,3,9.91-i*.83),(x-2.1,10,4.42)],11),
                    [.81,1.21,.72,.36],6,mat=metal)
        m=T(10.22-.25*w,-5.92,8.85+.11*etch)@RZ(-31)@RY(37)@RZ(8*etch)
        size=4.32+.41*w
    else:
        boot=seat==3
        rise=19.8 if boot else 15.1
        radius=(8.38 if boot else 6.68)+w*.43
        run=(17 if boot else 12)
        for n in (-1,1):
            k.ring(radius*(1-.052*n),.83+.2*w,1.63+.24*w,(0,0,rise+n*run*.39),seg=18,c=.14,mat=metal)
        stand=RZ((10+etch*3) if boot else (-45+etch*9))@T(radius-.3,0,rise)
        k.box((2.1,5.41+w,run),(0,0,0),M=stand,c=.83,mat=face)
        for sign in (-1,1):
            k.sweep([(0,sign*1.41,-run*.47),(.88,sign*(3+.32*w),.12*run),(.5,sign*(3.31+.48*etch),.57*run)],
                    [.64,.89,.17],6,M=stand,mat=metal)
        m=stand@T(1.16,0,-.54)@RY(90)@RZ(12*etch)
        size=3.92+.22*w if boot else 3.17+.3*w
    seal(k, code, m, size, face, stone, metal)
    assert all(math.isfinite(x) and abs(x)<43 for point in k.v for x in point), name
    return k

def build(export):
    rows={}
    signatures=set()
    for i,row in enumerate(WORKS.strip().splitlines()):
        code,w,face,stone,metal,*ids=row.split()
        assert len(ids)==4
        for j,name in enumerate(ids):
            if name=='-': continue
            kc.reset_scene()
            k=piece(i,j,name,code,int(w),face,stone,metal)
            signature=hashlib.sha256(str([tuple(p) for p in k.v]).encode()).hexdigest()
            assert signature not in signatures, name
            signatures.add(signature)
            obj=k.finish(rays=6)
            obj.data.calc_loop_triangles()
            tris=len(obj.data.loop_triangles)
            assert 140<tris<6200,(name,tris)
            assert all((ROOT/'Content'/'Materials'/('MI_'+m+'.uasset')).is_file() for m in k.mats)
            if export:
                path=OUT/(k.name+'.fbx')
                kc.export_fbx([obj],str(path))
                assert path.is_file() and path.stat().st_size>12000
            rows[k.name]={'seal':code,'triangles':tris,'materials':list(k.mats),'signature':signature}
    assert len(rows)==len(signatures)==67
    if export:
        (SAVE/'vigil_foundry.txt').write_text('\n'.join(rows)+'\n',encoding='ascii')
        (SAVE/'vigil_foundry.json').write_text(json.dumps(rows,indent=2))
    print('FOUNDRY VERIFIED',len(rows),'castings',len(signatures),'shapes', 'export',export)

if __name__=='__main__':
    build('--export' in sys.argv)
