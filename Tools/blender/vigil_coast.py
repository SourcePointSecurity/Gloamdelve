"""Monuments and keepsakes for the nineteen reaches, modelled in centimetres.
python Tools/blender_gate.py -- --python Tools/blender/vigil_coast.py
"""
import os, sys, math
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from vigil_gear import kc,ki,OUT,SHEETS,partial,T,RX,RY,RZ,SC,curve,hoop,jewel
from math import sin,cos,pi,tau
regions='AshQuay PearlCourt BlackOrchard WhiteFerry BrassAbbey MoonMarket CoralGrave StormLoom PaleLibrary Hive StarPrison EmberMill LanternFen BoneFlats EchoWells NeedleSea TarWharf TideClock LastLight'.split()
parts='QuayCinder CourtOpal ThornSeed FerryFare AbbeyClapper MoonCoin GraveCoral StormSilk WhiteLeaf RoyalWax StarChain MillChar FenReed GiantRib EchoStone NeedleIce BlackPitch HourHand DawnGlass'.split()
stones='Basalt Shell Wood Ice Steel Wood Bone Basalt Slate Rust Starstone Rust Moss Bone Slate Ice Wood Steel Starstone'.split()
lights='Amber Crystal Teal Glow Amber Crystal Teal Teal Glow Amber Crystal Amber Teal Amber Glow Teal Amber Crystal Teal'.split()
def path(k,points,r,m):
    k.sweep(curve(points,16),r,8,mat=m)
def lantern(k,p,g,r):
    x,y,z=p
    k.ball((r*1.7,r*1.7,r*2.4),p,mat=g)
    for s in [-1,1]: k.ring(r,r*.5,r*.4,(x,y,z+s*r*.9),seg=8,mat='Brass')
    for n in range(4):
        a=n*pi/2
        k.sweep([(x+cos(a)*r*.8,y+sin(a)*r*.8,z+s*r) for s in [-1,1]],r*.1,5,mat='Steel')
def sprig(k,n,m):
    p=[(0,0,20),(32*cos(n),32*sin(n),135),(60*cos(n+1),60*sin(n+1),242),(86*cos(n),86*sin(n),349)]
    path(k,p,[26,17,11,2],m)
    for a in range(3):
        x,y,z=p[1]
        angle=n+1.6*(a-1)
        end=(94*cos(angle),94*sin(angle),211+42*a)
        path(k,[(x,y,z),(68*cos(angle),68*sin(angle),166+32*a),end],[11,8,1],m)
        if m=='Bone': k.ball((24,24,29),end,mat='Coral')
        else: jewel(k,end,9,'Teal')
def monument(k,i):
    m,g=stones[i],lights[i]
    k.lathe([(0,0),(98,0),(103,13),(94,22),(89,27),(81,45),(0,45)],12,mat=m)
    k.ring(95,8,5,(0,0,24),seg=12,c=1,mat='Brass')
    k.ticks(80,16,(16,7,5),z=46,mat=g)
    if i in (0,11,16):
        # Steam stacks, mill wheel, and tar crane
        for a in range(3):
            h=[350,275,227][a] if i==0 else [270,159,128][a]
            x,y=52*cos(a*tau/3),52*sin(a*tau/3)
            k.lathe([(36,33),(34,59),(24,h-42),(32,h-33),(32,h),(22,h),(22,h-29),(0,h-29)],12,(x,y,0),mat='Rust' if i!=16 else 'Wood')
            for z in [74,h-38,h-12]:k.ring(35,7,9,(x,y,z),seg=12,mat='Steel')
            k.ball((42,42,25),(x,y,h-15),mat=g)
            path(k,[(x,y,89),(x+22,y+29,159),(0,0,205)],[7,8,6],'Brass')
        if i==11:
            k.gear(86,22,22,M=T(69,0,267)@RY(90),mat='Wood')
            hoop(k,(83,0,267),65,g,6)
            for n in range(8):
                k.box((38,32,10),M=T(69,0,267)@RX(45*n)@T(0,83,0),c=2,mat='Brass')
        if i==16:
            k.box((35,220,28),(50,0,280),mat='Wood')
            for n in range(5):hoop(k,(50,82,264-22*n),14,'Steel',4)
            lantern(k,(50,82,133),g,24)
            path(k,[(50,52,263),(38,75,290),(12,75,350)],[6,5,4],'Steel')
    elif i in (1,10,14,17,18):
        k.lathe([(69,42),(40,85),(24,155),(55,182),(58,196),(0,197)],16,mat=m,lobe=lambda a,t:1+.09*cos(8*a))
        for z,r in [(79,49),(157,35),(190,62)]: k.ring(r,10,9,(0,0,z),mat='Brass')
        hoop(k,(0,0,286),93,'Brass',9)
        if i==1:
            k.ball((103,103,103),(0,0,280),mat='Glass')
            for n in range(9):
                k.ball((21,29,132),M=RZ(n*40)@T(0,60,243)@RX(-19),mat='Shell')
        elif i==10:
            for n in range(9):
                k.ring(86,7,10,M=T(0,0,286)@RZ(n*20)@RY(90),mat='Steel')
            jewel(k,(0,0,286),42,g)
        elif i==14:
            for n in range(7):
                y=(n-3)*23
                h=208+120*(1-abs(n-3)/4)
                k.sweep([(0,y,183),(0,y,h)],9,10,mat='Brass')
                k.ring(12,4,6,(0,y,h),mat='Shell')
                k.ball((14,14,14),(0,y,h+11),mat=g)
        elif i==17:
            k.ticks(74,36,(11,4,11),long_every=3,M=T(0,0,286)@RY(90),mat='Shell')
            k.gear(46,16,10,M=T(-7,0,286)@RY(90),mat=m)
            for y,z in [(-24,340),(56,253)]:
                k.sweep([(13,0,286),(13,y,z)],[9,2],7,mat=g)
            hoop(k,(16,0,286),16,'Brass',5)
        else:
            for n in range(12):
                a=n*tau/12
                k.sweep([(0,50*sin(a),286+50*cos(a)),(0,111*sin(a),286+111*cos(a))],[9,.3],7,mat='Shell')
            k.ball((64,89,89),(0,0,286),mat=g)
            hoop(k,(0,0,286),56,g,5)
    elif i in (2,6,12):
        for n in range(4):
            a=n*pi/2
            if i==12:
                x,y=71*cos(a),71*sin(a)
                path(k,[(0,0,31),(x,y,145),(x*.66,y*.66,261+n*24),(x*.56,y*.56,349-n*23)],[15,12,9,4],'Kelp')
                lantern(k,(x*.56,y*.56,346-n*23),g,25)
                k.ball((97,23,35),M=RZ(n*90)@T(60,0,152)@RY(-35),mat='Moss')
            else:sprig(k,a,m)
        if i==6:
            k.box((30,41,287),(0,0,172),c=6,mat='Bone')
            k.box((30,152,31),(0,0,254),c=6,mat='Bone')
            hoop(k,(17,0,253),36,'Teal',7)
    elif i in (3,5,8):
        k.lathe([(40,29),(25,107),(12,354),(0,378)],12,mat=m)
        for z in [100,205,322]:
            k.box((16,188,14),(0,0,z),c=2,mat='Wood')
            for s in [-1,1]:
                lantern(k,(0,s*87,z-24),g,16)
        if i==3:
            for z in [102,208]:
                k.sheet(lambda u,v: (32*sin(v*pi),164*(u-.5),z+100*v+6*sin(3*pi*u)),16,12,t=3,mat='Linen')
            k.sweep([(0,-85,96),(-56,0,41),(0,85,96)],[11,35,11],9,mat='Wood')
        elif i==5:
            for n in range(3):
                z=95+n*107
                k.lathe([(97,z-5),(106,z+9),(79,z+5),(31,z+62),(0,z+70)],8,mat='Cloth' if n%2 else 'Water')
                k.ring(106,7,6,(0,0,z+9),seg=8,mat='Brass')
        else:
            for n in range(18):
                k.book((56,39,13),M=RZ(n*67)@T(64,0,58+n*16)@RY(-24),mat='Water' if n%2 else 'Cloth')
    elif i==4:
        for s in [-1,1]:
            k.box((41,38,247),(0,76*s,157),c=6,mat=m)
            k.lathe([(34,274),(31,302),(0,388)],8,(0,76*s,0),mat='Brass')
        k.box((45,192,23),(0,0,272),mat='Brass')
        k.lathe([(56,130),(54,143),(41,157),(33,206),(20,233),(8,237),(8,272)],28,mat='Brass')
        k.ball((31,31,33),(0,0,125),mat=g)
        for z in [154,169,185]:k.ring(47-(z-154)*.26,5,4,(0,0,z),mat='Steel')
    elif i==7:
        for s in [-1,1]:
            k.lathe([(40,40),(21,115),(23,316),(0,335)],12,(0,s*62,0),mat=m)
            for n in range(8):k.ring(39,18,10,(0,s*62,119+22*n),mat='Brass')
            k.ball((62,62,62),(0,s*62,327),mat='Steel')
        k.sweep([(0,-59,329),(0,-9,369),(0,-21,322),(0,33,341),(0,59,329)],7,7,mat=g)
    elif i==9:
        for n in range(5):
            for j in [-1,0,1]:
                if abs(j)==1 and n==4:continue
                p=T(0,j*59,83+57*n+abs(j)*28)
                k.ring(39,7,71,M=p@RY(90),seg=6,mat='Brass')
                k.ball((63,52,52),M=p,mat=g if (j+n)%3==0 else 'Rust')
    elif i==13:
        for n in range(8):
            z=58+n*37
            k.ball((58,60,48),(-37,0,z),mat='Bone')
            for s in [-1,1]:
                path(k,[(-37,0,z),(-11,s*99,z+6),(56,s*87,z-13),(80,s*57,z-32)],[15,12,7,1],'Bone')
        k.ball((124,129,100),(-5,0,344),mat='Bone')
        for s in [-1,1]:
            k.ball((47,44,39),(42,s*29,340),mat='Ink')
            k.ball((26,27,26),(55,s*29,340),mat='Amber')
    else:
        for n in range(10):
            r=0 if not n else 52
            k.lathe([(25,31),(39,64),(21,340-23*n),(0,391-26*n)],6,M=RZ(n*140)@T(r,0,0)@RY(11 if n else 0),mat='Ice' if n%2 else 'Teal')
def keepsake(k,i):
    g,m=lights[i],stones[i]
    # miniature relief, different on both sides
    if i in (0,1,9,11,14,15,16,18):
        k.lathe([(0,-26),(17,-12),(21,6),(10,19),(0,28)],6+i%5,mat=m)
        for n in range(1+i%4):
            k.ring(22-n,3,3,M=T(0,0,6-n*6)@RY(14),seg=8,mat='Brass')
        jewel(k,(20,0,1),7,g)
    elif i in (3,5,10,17):
        k.gear(24,8+i,6,M=RY(90),mat='Brass')
        hoop(k,(4,0,0),16,m,4)
        jewel(k,(5,0,0),7,g)
        if i==17:k.sweep([(8,0,-7),(8,7,27)],[4,1],7,mat='Amber')
    elif i==4:lantern(k,(0,0,0),g,20)
    elif i==7:
        for n in range(6):hoop(k,(n*3,0,0),20-n,g if n%2 else m,2)
    elif i==13:
        path(k,[(0,-16,-25),(0,-21,0),(0,-9,21),(0,19,21)],[5,8,7,2],m)
        hoop(k,(1,-14,12),8,'Brass',3)
    else:
        for j in [-1,0,1]:
            k.sweep([(0,0,-24),(0,11*j,5),(0,20*j,28-abs(j)*12)],[3,7,1],7,mat=m if j else g)
        k.ball((15,15,21),(6,0,-8),mat='Brass')
        jewel(k,(13,0,-8),5,g)
def main():
    kc.reset_scene()
    pics=[]
    for i,region in enumerate(regions):
        k=kc.Kit('SM_Vigil_'+region,stones[i])
        monument(k,i)
        lo,hi=k.bounds()
        scale=min(1.,219/max(hi.x-lo.x,hi.y-lo.y))
        obj=k.finish(((hi.x-lo.x)*scale,(hi.y-lo.y)*scale,400),rays=6)
        kc.export_fbx([obj],str(OUT/(k.name+'.fbx')))
        pics.append((region,[obj]))
    kc.contact_sheet(pics,str(SHEETS/'VigilCoast.png'),columns=5,cell=320,samples=12)
    jobs=[('T_Icon_Part_'+name,(partial(keepsake,i=i),24,16,24,'Brass')) for i,name in enumerate(parts)]
    print('checks',ki.render_icons(jobs,str(OUT),str(SHEETS/'VigilKeepsakes.png'),size=256,samples=20,columns=5))
if __name__=='__main__':main()
