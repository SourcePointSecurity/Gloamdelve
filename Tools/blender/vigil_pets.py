"""Separate wing roots for animation. Local +X is forward. UE mirrors Blender Y."""
import os,sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from vigil_gear import kc,ki,OUT,SHEETS,partial,T,RX,RY,RZ,SC,curve,hoop,jewel
names=['Pip','Bracken','Cinder','Rill','Vesper']
hide=['Fur','Kelp','Rust','Water','Starstone']
lights=['Amber','Teal','Amber','Glow','Crystal']
def body(k,i):
    h,g=hide[i],lights[i]
    k.ball((43,24,27),(-4,0,0),18,12,mat=h)
    k.ball((29,32,32),(10,0,6),18,12,mat='Bone' if i in [0,4] else h)
    k.ball((29,25,22),(13,0,6),16,9,mat='Ink')
    for s in [-1,1]:
        k.ball((7,7,8),(25,6*s,8),mat=g)
        k.ball((2,2,2),(28,6*s,10),mat='Glow')
        k.sweep([(10,s*9,14),(8,s*14,20),(-6,s*18,27+i)],[7,6,.4],8,mat=h)
        k.sweep([(9,s*12,18),(2,s*17,25+i)],[3,.1],6,mat=g)
        k.ball((11,8,9),(0,s*7,-10),mat=h)
    if i==0:
        k.sweep([(26,0,6),(32,0,3)],[3,.3],6,mat='Brass')
        k.ring(11,4,3,(-4,0,-15),mat='Brass')
        k.ball((14,14,16),(-4,0,-20),mat=g)
    if i==1:
        for n in range(7):k.ball((8,11,22),M=T(2,0,21)@RZ(n*51)@RY(50)@T(0,0,9),mat='Moss')
        jewel(k,(2,0,30),6,'Amber')
    if i==2:
        k.gear(15,11,4,(-4,0,12),mat='Brass')
        k.lathe([(7,10),(5,23),(8,25),(8,28),(0,28)],8,(-10,0,0),mat='Steel')
        k.ball((9,9,9),(-10,0,28),mat=g)
    if i==3:
        for s in [-1,1]:
            k.sweep(curve([(22,s*7,0),(24,s*23,-4),(2,s*31,-16)],10),[2,1,.4],6,mat='Teal')
        k.sweep([(-12,0,4),(-21,0,24),(-27,0,28)],[7,5,1],6,mat='Glass')
    if i==4:
        k.ring(20,3,3,(4,0,31),mat='Brass')
        for n in [-1,0,1]:jewel(k,(18,n*10,22),4,g)
    k.sweep(curve([(-13,0,2),(-26,0,1),(-35,0,-8),(-48,0,-4)],11),[10,6,5,.3],8,mat=h)
    k.ball((11,8,8),(-40,0,-6),mat=g)
def wing(k,i):
    h,g=hide[i],lights[i]
    if i==2:
        for n in range(3):
            k.box((33-n*5,10,4),M=T(-6,8+n*10,1)@RZ(20),c=1,mat=h)
            k.ball((4,4,4),(1,8+n*10,3),mat='Brass')
        return
    for j in range(5):
        p=[(0,0,0),(6-4*j,17,4),(10-9*j,40-j*3,2-j)]
        k.sweep(curve(p,9),[4,7,.3],7,flat=.36,mat=h if j%2==0 else ['Linen','Moss','Brass','Glass','Ink'][i])
    k.sweep([(0,0,0),(6,17,6),(10,39,4)],[3,2,.45],6,mat=g)
    k.ball((8,9,4),(-4,23,5),mat='Brass')
    k.ball((6,6,5),(-4,23,6),mat=g)
def both(k,i):
    body(k,i)
    b=k.mark()
    wing(k,i)
    k.repeat(b,[T(0,s*9,3)@SC(1,s,1)@RX(15) for s in [-1,1]],keep=False)
if __name__=='__main__':
    jobs=[]
    for i,n in enumerate(names):
        for fn,suffix in [(body,''),(wing,'Wing')]:
            kc.reset_scene()
            k=kc.Kit('SM_Familiar_'+n+suffix,hide[i])
            fn(k,i)
            o=k.finish(rays=7)
            kc.export_fbx([o],str(OUT/(k.name+'.fbx')))
        jobs.append(('T_Familiar_'+n,(partial(both,i=i),32,24,0,hide[i])))
    print('checks',ki.render_icons(jobs,str(OUT),str(SHEETS/'VigilPets.png'),size=384,samples=24,columns=5))
