"""Distinctive ornaments for the ocean creatures, measured in the local sculpt space of each kit.
Changes on a moving joint keep its existing dimensions, pivot and primary material.
"""
import math

from gatekeepers import T, RX, RY, RZ, SIDES, crystal, spur, folded, polar, lens, rivets
from deep_gatekeepers import petals, bead_chain

# The keys also delimit partial FBX exports. No unmodified part is re-exported in that mode.
FEATURES = {
    "poppy":"Spin1", "bride":"Head Arm", "bud":"Head", "canvas":"Wing", "bell":"Wing", "whisper":"Wing",
    "resin":"Wing", "cord":"Wing", "amber":"Wing Head", "blade":"Wing WingTip", "solar":"Wing",
    "coin":"Spine", "penny":"Spine", "conch":"Spine", "mirror":"Spine", "icebreaker":"Spine",
    "grave":"Spine", "harpoon":"Spine", "net":"Spine", "votive":"Spine", "winch":"Spine",
    "ward":"Spine", "anvil":"Spine", "lace":"Spine", "dye":"Spine", "eclipse":"Spin2", "egg":"Spin1 Spin2",
    "jackal":"Body", "soot":"Head", "viper":"Head", "otter":"Head", "drill":"Head", "lotus":"Head",
    "glaze":"Fin", "chalk":"Fin", "raft":"Fin", "jailer":"Head", "oyster":"Body", "heir":"Head",
    "rod":"Arm", "page":"Head", "katana":"Arm", "dueller":"Head", "sedge":"Head", "ivory":"Head",
    "saw":"Head", "razor":"Head", "blue":"Head", "narwhal":"Head", "shadow":"Body", "anchor":"Body"
}


def corrected_uv(obj, materials):
    """Glow stores its rim mask in U, so a collapsed UV has no tangent direction.
    A tiny right triangle stays within 1/512 of that flag, even in half precision.
    Distinguish identical corner UVs only on emissive faces, leaving all mapped
    surface materials and vertex colours untouched.
    """
    mesh=obj.data
    flags={i for i,name in enumerate(materials) if name in ("Glow","Veil")}
    if not flags: return False
    data=mesh.uv_layers.active.data
    changed=0
    for tri in mesh.polygons:
        if tri.material_index not in flags: continue
        ids=tri.loop_indices
        u,v=data[ids[0]].uv
        if any(abs(data[j].uv.x-u)>1e-6 or abs(data[j].uv.y-v)>1e-6 for j in ids): continue
        ds=1/512
        data[ids[1]].uv=(u-ds if u>=.5 else u+ds,v)
        data[ids[2]].uv=(u,v+ds)
        changed+=1
    if changed:
        mesh.update()
        mesh.calc_tangents()
        assert all(math.isfinite(w.tangent.length) and w.tangent.length>.95 for w in mesh.loops),obj.name
        mesh.free_tangents()
        print(f"Repaired {changed} flat mask coordinates on {obj.name}",flush=True)
    return bool(changed)


def shield(k,d):
    # A complete scallop fan covers each shoulder. The swords remain free to swing.
    for s in SIDES:
        for i in range(7):
            frame=T(1,24*s,16) @ RX(90*s) @ RZ(-70+i*23)
            folded(k,[(-4,-7),(6,1),(11,27),(-1,36),(-8,28)],6,d.trim if i%2 else "Bone",frame)
        k.torus(12,2,seg=12,M=T(1,30*s,12) @ RX(90),mat="Brass")
        k.ball((16,13,16),(1,31*s,12),10,6,mat="Glass")


def wing(k,d,tip):
    n,b,m,g=d.motif,d.body,k.main,d.glow
    if n=="canvas":
        # Scalloped sails with knotted cords between the battens.
        pts=[(28,-2),(48,-61),(22,-81),(0,-65),(-19,-69),(-29,-48),(-47,-36),(-26,-8)]
        k.plate(pts,5,c=1.2,mat=m)
        for i in [1,2,4,6]:
            x,y=pts[i]
            k.sweep([(7,0,1),(x*.47,y*.53,7),(x,y,1)],(4,3,1),7,mat="Wood")
        for i in range(6):
            x=32-i*11
            k.sweep([(x,-53+i*3,3),(x-3,-44+i*3,6)],1.6,6,mat="Cloth")
        k.torus(9,2,(15,-38,4),12,mat="Brass")
    elif n=="whisper":
        # Long, pale tails and scalloped eyelids.
        for i,(x,y) in enumerate([(17,-45),(-10,-36),(-23,-27)]):
            k.ball((39,79-i*19,9),(x,y,0),11,5,mat=m)
            k.sweep([(0,0,0),(x,-27,6),(x-6,y*1.6,4)],(4,2,1),6,mat="Cloth")
        k.ball((20,8,5),(17,-48,5),11,5,mat="Ink")
        for i in range(3):k.ball(5,(-17+i*6,-36,4),8,4,mat="Teal")
        spur(k,[(-16,-29,0),(-33,-51,-3),(-46,-63,1),(-55,-81,-6)],8,m,.47)
    elif n=="bell":
        # Three fan blades with separate brass bells on the ends.
        for i in range(3):
            frame=T(0,0,i*2) @ RZ(-36+i*35)
            leaf=[(-6,-3),(7,-6),(17,-47),(2,-75),(-15,-49)]
            folded(k,leaf,6,m,frame)
            k.torus(9,2.1,(0,-47,4),12,M=frame,mat="Brass")
            k.ball((11,11,7),(0,-47,5),8,5,M=frame,mat=g)
            k.lathe([(9,-14),(5,-9),(4,-4),(1,0)],9,M=frame @ T(0,-60,0),mat="Brass")
    elif n in ("resin","cord","amber"):
        cnt={"resin":2,"cord":2,"amber":3}[n]
        for i in range(cnt):
            shift=(i-(cnt-1)*.5)
            frame=T(0,0,3*i) @ RZ((28 if n!="cord" else 45)*shift)
            if n=="amber":
                folded(k,[(-6,0),(7,-4),(16,-51),(6,-83),(-13,-64)],7,m,frame)
                k.ring(10,2,3,seg=6,M=frame @ T(1,-41,4),mat="Brass")
                k.ball(9,(0,-40,5),8,5,M=frame,mat="Ink")
            elif n=="cord":
                points=[(-3,-2),(22,-41),(0,-83),(-19,-39),(-3,-2)]
                k.sweep([(x,y,0) for x,y in points],3.7,7,M=frame,mat=m)
                for x in (-9,0,9):k.sweep([(0,0,0),(x,-39,4),(0,-79,0)],2.3,6,M=frame,mat="Brass")
            else:
                k.ball((26,86-i*18,9),(-5,-42+i*9,0),11,6,M=frame,mat=m)
                k.sweep([(0,0,0),(-1,-37,5),(-10,-77+i*15,1)],(3,2,1),6,M=frame,mat="Ink")
                for j in range(3):k.ball(5,(-1,-20-j*14,6),8,4,M=frame,mat="Bone")
    elif n=="blade":
        # The heron's outer elbow drives a second group of edged feathers.
        for i in range(4 if tip else 5):
            x=29-i*15
            y=55+i*10
            frame=RZ(-i*6)
            folded(k,[(x,0),(x+7,-17),(x+1,-y),(x-8,-y+16),(x-5,-22)],5,m,frame)
            k.sweep([(x+5,-14,3),(x+2,-y*.8,3),(x,-y,2)],(2.4,1.1,.5),6,M=frame,mat="Steel")
            k.box((16,5,6),(x,-14,3),c=.7,M=frame,mat="Brass")
    elif n=="solar":
        # A wheel of golden pinions with one long white centre.
        for i in range(8):
            frame=T(0,0,i*1.7) @ RZ(-68+i*16)
            length=105-11*abs(3-i)
            folded(k,[(-4,0),(6,-11),(9,-length+16),(0,-length),(-8,-length+12)],6,m if i%3 else "Brass",frame)
            k.ball(7,(0,-length+13,5),9,5,M=frame,mat="Glass")
        k.ring(18,4,7,(0,-9,6),12,mat="Brass")
    else: raise KeyError(n)


def mast(k,d):
    n,m=d.motif,k.main
    if n=="harpoon":
        # A fully rigged deck ballista, not a square sail.
        k.tube(14,57,(0,0,-54),12,mat=m)
        k.gear(23,10,10,(0,0,1),mat="Brass")
        k.box((68,17,15),(0,0,14),c=2,mat="Wood")
        k.sweep([(-14,-55,28),(6,-34,21),(13,0,14),(6,34,21),(-14,55,28)],(2,6,7,6,2),7,mat=m)
        k.sweep([(-14,-55,28),(-37,0,18),(-14,55,28)],1.5,5,mat="Linen")
        crystal(k,(-32,0,17),(47,0,36),7,"Steel")
        for s in SIDES:crystal(k,(37,0,34),(19,s*13,28),4,"Steel")
        return
    k.tube(4,104,(0,0,-50),9,mat="Wood")
    if n=="mirror":
        # Gimballed silver discs.
        for i in range(3):
            x,y,z=0,(i-1)*31,22 if i==1 else 6
            M=T(x,y,z) @ RZ((i-1)*24) @ RY(90)
            k.torus(19,3,seg=16,M=M,mat="Steel")
            k.tube(17,4,(0,0,-2),14,M=M,mat=m)
            k.ball((26,26,5),(0,0,3),12,6,M=M,mat="Ice")
            k.box((19,4,1),(0,-3,6),c=.4,M=M @ RZ(42),mat="Shell")
            k.sweep([(0,0,-39),(x,y,z-17)],3,7,mat="Brass")
    elif n=="grave":
        # The dead pilot rows under an open fan of ribs.
        for s in SIDES:
            for i in range(4):
                z=34-i*16
                path=[(0,0,z),(3,19*s,z+11),(5,(36+i)*s,z+8),(1,(52-i*3)*s,z-11)]
                spur(k,path,6,"Bone")
                k.ring(7,3,6,(0,0,z-2),9,mat=m)
        k.ball((19,25,28),(0,0,45),11,6,mat="Bone")
        for s in SIDES:lens(k,(7,s*7,46),4.7,"Amber","Ink",s*24)
    elif n=="icebreaker":
        for i in range(5):
            y=(i-2)*22
            crystal(k,(0,y*.57,-32),(7,y,59-abs(i-2)*19),14,m)
            k.ball(8,(13,y*.83,13),9,5,mat="Glass")
        k.sweep([(6,-39,-19),(13,0,-17),(6,39,-19)],(2,4,2),6,mat="Steel")
    elif n=="net":
        k.tube(3.4,106,seg=9,M=T(0,53,41) @ RX(90),mat="Wood")
        for i in range(7):
            y=-46+i*15
            k.sweep([(0,y,41),(6,y*.9,9),(0,y*.56,-32)],2.1,6,mat=m)
            k.sweep([(0,-42+i*2,39-i*11),(6,0,35-i*11),(0,42-i*2,39-i*11)],2,6,mat="Steel")
            k.ball(8,(0,y*.55,-32),8,4,mat="Brass")
    elif n=="votive":
        k.box((26,95,11),(0,0,-23),c=2,mat="Wood")
        for i in range(5):
            y=-38+i*19
            h=65-abs(2-i)*14
            k.tube(7,h,(3,y,-17),10,mat="Linen")
            k.ring(9,3,4,(3,y,-9),9,mat="Brass")
            spur(k,[(3,y,h-17),(2,y,h-12),(-3,y,h-4),(3,y,h+6)],6,"Amber")
    else: raise KeyError(n)


def back(k,d):
    n,m=d.motif,k.main
    if n=="penny":
        # A coin purse, scales instead of a second spiral.
        k.lathe([(16,-31),(27,-23),(31,3),(23,21),(12,25),(19,34)],15,
                lobe=lambda a,t:1+.1*math.cos(5*a),mat="Leather")
        k.torus(15,4,(0,0,23),12,mat=m)
        for i in range(6):
            a=60*i
            frame=RZ(a) @ T(26,0,3) @ RY(90)
            k.tube(13,6,seg=12,M=frame,mat=m)
            k.torus(10,2.3,(0,0,5),11,M=frame,mat="Brass")
            k.box((8,8,3),(0,0,7),M=frame,mat="Teal")
    elif n=="coin":
        # A gilded gear protects the crown on the big snail.
        for x,z,r in [(0,0,31),(-20,22,16),(20,21,16)]:
            frame=T(x,0,z) @ RX(90)
            k.tube(r,25,(0,0,-12),16,M=frame,mat=m)
            for s in SIDES:
                face=frame @ T(0,0,13*s)
                k.gear(r*1.13,12,7,M=face,mat="Brass")
                k.ball((r*.84,r*.84,r*.52),(0,0,3*s),12,6,M=face,mat="Kelp")
                k.torus(r*.66,2.1,(0,0,2*s),14,M=face,mat="Teal")
                for i in range(6):
                    p=polar(r*.74,60*i,5*s)
                    k.ball(5,p,8,4,M=face,mat="Glass")
    elif n=="conch":
        path=[]
        for i in range(46):
            t=i/45
            path.append(((3+17*t)*math.cos(t*16),(3+17*t)*math.sin(t*16),42-t*61))
        k.sweep(path,(4,12,19,23),10,mat=m)
        for i in range(8):
            x,y,z=path[13+i*4]
            crystal(k,(x,y,z),(x*1.9,y*1.9,z+17),8,"Shell")
        for s in SIDES:
            k.lathe([(9,-11),(9,8),(19,18),(22,27),(18,27),(7,15)],12,M=T(5,19*s,-11) @ RX(-90*s),mat="Brass")
            k.ball((20,15,20),(6,36*s,-12),12,6,mat="Ink")
    elif n=="lace":
        for i in range(8):
            theta=i*45
            k.sweep([(0,0,17),polar(25,theta,3),polar(43,theta,18)],(4,2,3),6,mat="Brass")
            k.ball(8,polar(43,theta,18),8,4,mat="Teal")
        for r in (13,25,36):
            path=[polar(r*(1 if not i%2 else .83),i*22.5,3+abs(25-r)) for i in range(17)]
            k.sweep(path,2.6,6,mat=m)
        k.lathe([(9,-22),(13,-5),(9,13),(2,24)],10,mat="Glass")
        for i in range(5):
            k.tube(2.6,24,polar(19,i*72,-18),7,mat=m)
    elif n=="dye":
        k.tube(16,52,(0,0,-25),13,mat=m)
        for z in (-23,21):k.gear(35,10,6,(0,0,z),mat="Brass")
        rope=[(24*math.cos(i*.39),24*math.sin(i*.39),i*.4-20) for i in range(99)]
        k.sweep(rope,4.1,6,mat=m)
        for a in range(0,360,90):
            crystal(k,polar(22,a,18),polar(31,a,38),5,"Crystal")
        k.torus(12,3,(0,0,26),13,mat="Teal")
    elif n=="winch":
        for s in SIDES:
            k.gear(32,11,9,M=T(0,s*19,6) @ RX(90),mat=m)
            lens(k,(0,s*23,6),12,"Amber","Steel",s*90)
        k.tube(19,38,seg=12,M=T(0,19,6) @ RX(90),mat="Wood")
        path=[(20*math.cos(i*.4),-14+i*.44,6+20*math.sin(i*.4)) for i in range(66)]
        k.sweep(path,3.5,7,mat="Steel")
        for i in range(3):
            k.torus(8,2.9,seg=10,M=T(-16,0,-9-i*13) @ RZ(90*i) @ RX(90),mat=m)
    elif n=="ward":
        k.tube(6,60,(0,0,-31),8,mat=m)
        k.torus(12,4,seg=12,M=T(0,0,36) @ RY(90),mat="Brass")
        k.box((12,61,9),(0,0,9),c=1.8,mat="Steel")
        for s in SIDES:
            spur(k,[(0,0,-31),(3,23*s,-30),(2,39*s,-19),(1,41*s,6)],9,m)
            crystal(k,(0,41*s,-7),(0,23*s,1),5,"Brass")
    elif n=="anvil":
        k.box((49,53,9),(0,0,-21),c=2,mat="Steel")
        k.box((34,26,36),(0,0,-7),c=3,taper=(.77,.85),mat="Basalt")
        k.box((42,66,17),(0,0,13),c=2.5,mat="Steel")
        for i in range(4):
            y=i*15-22
            crystal(k,(3,y,16),(2,y*1.21,36+9*(i%2)),7,m)
        k.torus(15,3,(0,0,24),11,mat="Brass")
        k.ball((21,21,14),(0,0,24),10,5,mat="Amber")
    else: raise KeyError(n)


def spinning(k,d,part):
    n,m=d.motif,k.main
    if n=="poppy":
        for i in range(6):
            frame=RZ(i*60) @ T(6,0,5) @ RY(-22)
            k.ball((53,36,12),(18,0,0),11,6,M=frame,mat=m)
            for j in (-1,0,1):
                k.sweep([(3,0,2),(14,7*j,7),(36,9*j,4)],(2,1,.2),6,M=frame,mat="Coral")
        k.ball((24,24,18),(0,0,8),10,6,mat="Ink")
        rivets(k,10,13,14,"Amber",2.4)
    elif n=="eclipse":
        # One open crescent sweeps around the orb.
        path=[(39*math.cos(i*.23),39*math.sin(i*.23),2*math.cos(i*.23)) for i in range(21)]
        k.sweep(path,(1,9,13,9,1),8,mat=m)
        k.sweep([(x*.87,y*.87,z+4) for x,y,z in path],(1,3,2,.2),6,mat="Crystal")
        for i in (0,5,10,15,20):k.ball(9,path[i],9,5,mat="Glass")
    elif n=="egg":
        if part=="Spin1":
            k.ring(38,4,7,seg=14,mat=m)
            for i in range(5):
                frame=RZ(i*72) @ T(35,0,0)
                k.ball((18,17,28),(0,0,3),10,5,M=frame,mat="Brass")
                k.ball((14,14,22),(3,0,8),11,6,M=frame,mat="Glass")
        else:
            for i in range(3):
                k.torus(36-i*4,3.5,seg=18,M=RZ(60*i) @ RX(46),mat=m)
                k.ball(11,polar(36,i*60),8,4,mat="Teal")
    else: raise KeyError(n)


def beetle_foil(k,d):
    n,m=d.motif,k.main
    if n=="chalk":
        for i in range(5):
            frame=T(21-11*i,0,0) @ RY(-22)
            k.ball((27,37,13),(0,0,0),8,4,M=frame,mat=m)
            for j in (-1,1):k.ball(5,(0,9*j,6),6,4,M=frame,mat="Bone")
    elif n=="glaze":
        k.plate([(40,-6),(26,-19),(-17,-21),(-39,-4),(-34,14),(21,18)],9,c=2.1,mat=m)
        for i in range(3):k.torus(9,2.8,(-19+i*19,0,5),12,5,mat="Cinder")
        k.ball((12,12,7),(0,0,7),9,5,mat="Amber")
    elif n=="raft":
        for i in range(3):k.ball((34,34,23),(21-i*21,-7+8*(i%2),0),7,5,mat=m)
        for i in range(4):crystal(k,(25-i*13,0,0),(16-i*13,0,15),5,"Basalt")
    else: raise KeyError(n)



def adorn(k,d,part):
    n,m,t,g=d.motif,k.main,d.trim,d.glow
    if n=="bride":
        if part=="Arm":
            for i in range(2):
                vine=[(4+j*.12+12*math.cos(.45*j+math.pi*i),-j*.3+12*math.sin(.45*j+math.pi*i),-27+j*1.9) for j in range(35)]
                k.sweep(vine,(4,3,2),7,mat="Kelp")
                for x,y,z in vine[::7]:
                    crystal(k,(x,y,z),(x*1.63,y*1.63,z+11),4,"Bone")
            petals(k,(6,-10,40),7,20,"Linen","Coral")
        else:
            for i in range(9):
                theta=75+i*26
                x,y,_=polar(25,theta)
                k.sweep([(x*.5,y*.5,57),(1.72*x,1.72*y,43),(1.83*x,1.83*y,6),(2*x,2*y,-29)],
                        (8,13,12,6),8,mat="Linen",flat=.7)
                k.ball(9,(x*2,y*2,-29),9,5,mat="Coral")
            petals(k,(0,0,53),8,29,"Shell","Coral")
    elif n=="bud":
        for i in range(7):
            frame=RZ(44+i*45)
            folded(k,[(7,-29),(29,-16),(44,11),(41,43),(13,89),(2,69),(8,25)],13,"Moss",frame @ RX(90))
            k.sweep([(42,0,8),(40,0,46),(13,0,88)],(3,4,.3),7,M=frame,mat="Kelp")
        k.ball((26,26,41),(0,0,68),10,6,mat="Amber")
    elif n=="amber":
        for i in range(5):
            y=(i-2)*19
            z=40-3*abs(i-2)
            frame=T(-8,y,z) @ RZ(-14*(i-2)) @ RY(90)
            k.ring(13,4,13,(0,0,-4),6,M=frame,mat="Brass")
            k.ball((17,17,15),(0,0,1),7,5,M=frame,mat="Amber")
            crystal(k,(-7,y,z+5),(-15,y*1.03,z+27-5*abs(i-2)),4,"Bone")
    elif n=="jackal":
        k.torus(37,5,seg=21,M=T(-11,0,34) @ RY(71),mat="Brass")
        k.ball((18,61,61),(-11,0,34),13,8,mat="Amber")
        for i in range(14):
            y,z,_=polar(36,360*i/14)
            crystal(k,(-11,y,z+34),(-17,y*1.43,z*1.43+34),5,t)
    elif n=="anchor":
        for s in SIDES:
            for i in range(11):
                x,y,z=polar(49,15+i*15)
                frame=T(x,s*y,31-8*min(i,10-i)) @ RZ(s*(15+i*15)) @ RX(90 if i%2 else 0)
                k.torus(10,3.7,seg=10,M=frame,mat="Brass" if i%3==0 else "Steel")
            lens(k,(0,51*s,-10),16,"Teal","Brass",90*s,False)
    elif n=="soot":
        # Blackened upper jaw with an iron gorget and smoking flue teeth.
        k.box((37,47,11),(28,0,-6),c=3,mat="Basalt")
        for s in SIDES:
            for i in range(5):
                y=(20+i*3)*s
                crystal(k,(-i*7,y,11),(13-i*16,y*1.37,44-i*5),9,"Cinder")
                k.ball(7,(-i*7,y,16),8,4,mat="Amber")
            crystal(k,(36,s*15,-1),(38,s*20,-29),7,"Steel")
    elif n=="viper":
        for s in SIDES:
            frame=T(-15,0,0) @ RZ(90*s) @ RX(90)
            folded(k,[(4,-33),(11,35),(41,53),(65,41),(71,18),(53,-7)],13,"Starstone",frame)
            lens(k,(-6,47*s,22),15,"Crystal","Teal",s*25)
            for j in range(3):
                k.sweep([(-5,s*30,5+j*8),(-8,s*46,-8+j*6),(-13,s*54,-2+j*5)],3,6,mat="Steel")
    elif n=="otter":
        for s in SIDES:
            k.ball((39,36,42),(-16,s*24,31),12,6,mat="Fur")
            k.ball((16,23,26),(-2,s*27,32),10,6,mat="Shell")
            k.ball((26,21,19),(34,s*10,-8),10,6,mat="Fur")
            k.ball((14,12,9),(45,s*5,-4),9,5,mat="Ink")
            for i in range(4):
                crystal(k,(-15,22*s,-17),(-47+i*16,(38-2*i)*s,-37+i*3),9,"Ice")
    elif n=="drill":
        for i in range(2):
            helix=[(29+j*.83,*polar(17-j*.26,j*19+i*180)[:2]) for j in range(51)]
            k.sweep(helix,(4.4,3.7,1.8),6,mat="Coral")
        for i in range(5):
            y=i*14-28
            crystal(k,(-9,y,18),(-21,y*1.3,52-abs(2-i)*9),8,"Crystal")
    elif n=="lotus":
        frame=T(-16,0,33) @ RY(20)
        k.plate([(-38,-22),(-11,-38),(17,-33),(35,-11),(14,0),(37,8),(29,25),(1,36),(-28,24)],6,c=1.3,M=frame,mat="Kelp")
        for j in (0,1):
            petals(k,(-16,0,39+13*j),8-j*2,29-j*9,"Shell" if not j else "Coral","Amber")
        k.ball(15,(-16,0,58),10,6,mat="Brass")
    elif n=="jailer":
        for i in range(5):
            y=(i-2)*16
            crystal(k,(-12,y,9),(-21,y*1.37,70-abs(i-2)*13),14,"Crystal")
            k.ring(11,4,5,(-13,y,27),7,mat="Steel")
        k.gear(16,9,5,M=T(17,0,29) @ RY(90),mat="Brass")
    elif n=="oyster":
        shield(k,d)
    elif n=="heir":
        for s in SIDES:
            spur(k,[(2,s*22,19),(-1,s*51,30),(-5,s*55,61),(-16,s*42,74)],9,"Ice")
            for j in range(3):
                crystal(k,(-2,s*50,33+j*11),(4,s*(74-j*3),46+j*15),5,"Ice")
            bead_chain(k,[(6,s*32,14),(14,s*39,-12),(10,s*27,-29)],"Brass",3.1)
    elif n=="rod":
        for s in SIDES:
            x=23*s
            k.sweep([(2,-9,0),(x,-11,19),(x,-11,49),(x*.7,-11,72)],(5,4,3,2),8,mat="Steel")
            for j in range(3):
                k.ring(7,4,4,(x,-11,23+j*9),9,mat="Glass")
            k.ball(11,(x*.7,-11,73),8,5,mat="Teal")
    elif n=="page":
        k.plate([(-27,-6),(-11,33),(32,49),(36,8)],7,c=1,M=T(-15,0,32) @ RX(90),mat="Paper")
        for y in (-14,14):
            k.tube(11,79,M=T(-9,y,11) @ RY(12),seg=11,mat="Paper")
            for z in (27,61): k.ring(13,4,5,(-9+z*.2,y,z),11,mat="Ice")
            k.torus(8,2.5,(7,y,88),12,mat="Steel")
    elif n=="katana":
        folded(k,[(9,-12),(18,4),(42,24),(53,63),(58,87),(64,64),(54,32),(37,5)],6,"Steel",T(0,-11,0) @ RX(90))
        k.sweep([(9,-15,-12),(42,-15,11),(57,-15,38),(64,-15,64),(58,-15,87)],(2,3,1,.2),6,mat="Coral")
        petals(k,(2,-14,-8),6,16,"Cloth","Brass")
    elif n=="dueller":
        k.torus(29,5,seg=17,M=T(-8,0,38) @ RY(90),mat="Silt")
        k.ball((19,40,40),(-8,0,38),12,6,mat="Slate")
        for s in SIDES:
            spur(k,[(15,s*20,-9),(23,s*28,-23),(41,s*34,-14),(44,s*30,-4)],7,"Bone")
            k.ball((26,20,20),(5,45*s,20),8,5,mat="Silt")
    elif n=="sedge":
        for s in SIDES:
            frame=T(-10,19*s,14) @ RZ(s*114) @ RX(90)
            folded(k,[(-9,-5),(1,8),(14,53),(48,84),(34,42),(11,3)],7,"Kelp",frame)
            k.sweep([(-5,14*s,19),(-8,39*s,36),(-17,54*s,82)],(5,3,.5),7,mat="Moss")
            k.ball(8,(-17,54*s,82),8,5,mat="Amber")
    elif n=="ivory":
        for s in SIDES:
            spur(k,[(23,s*23,-3),(49,s*21,1),(72,s*14,12),(88,s*5,27)],9,"Bone")
            for i in range(3):
                crystal(k,(21-i*13,s*18,16),(6-i*18,s*23,39-i*3),6,"Shell")
    elif n=="saw":
        # A flat, double-sided rostrum distinct from the reef hunter's hooked dorsal.
        k.box((84,16,11),(65,0,1),c=2,taper=(.98,1),mat="Steel")
        for s in SIDES:
            for j in range(8):
                x=39+j*9
                crystal(k,(x,6*s,6),(x+7,(27-j*1.5)*s,3),5,"Bone")
            k.ball(8,(32,12*s,12),8,5,mat="Brass")
    elif n=="razor":
        for s in SIDES:
            frame=T(-5,21*s,7) @ RX(90-s*22)
            folded(k,[(-22,-16),(-12,4),(-1,31),(-44,57),(-23,18),(-39,-17)],8,"Steel",frame)
            k.sweep([(-8,14*s,23),(-31,34*s,48),(-49,49*s,65)],(4,3,.4),7,mat="Ice")
    elif n=="blue":
        frame=T(-12,0,23) @ RY(17)
        k.gear(26,12,7,M=frame,mat="Steel")
        k.ball((32,32,17),(0,0,7),10,5,M=frame,mat="Teal")
        crystal(k,(-19,0,31),(21,0,45),6,"Ice")
        for s in SIDES: spur(k,[(-9,s*9,18),(-11,s*33,20),(-17,s*41,41),(-4,s*33,50)],5,"Bone")
    elif n=="narwhal":
        for s in SIDES:
            for i in range(4):
                x,y,z=-20+i*11,(18+i)*s,18
                crystal(k,(x,y,z),(x-8,y*1.8,52-i*7),9,"Ice")
            k.sweep([(29,21*s,-4),(40,36*s,1),(46,34*s,15)],(6,4,.2),7,mat="Bone")
        k.torus(19,3.5,seg=14,M=T(28,0,1) @ RY(90),mat="Brass")
    elif n=="shadow":
        for s in SIDES:
            path=[(-7+39*math.cos(i*.2),s*24,18+44*math.sin(i*.2)) for i in range(21)]
            k.sweep(path,(1,9,12,9,.3),8,mat="Starstone")
            k.sweep([(x,y*1.24,z) for x,y,z in path],(.3,2,3,1,.3),6,mat="Crystal")
    else: raise KeyError(n)


def variant(k,d,part,standard):
    if part not in FEATURES.get(d.motif,"").split():
        standard(k,d,part)
        return False
    if part in ("Wing","WingTip"): wing(k,d,part=="WingTip")
    elif part=="Spine": (mast if d.family=="skiff" else back)(k,d)
    elif part in ("Spin1","Spin2"): spinning(k,d,part)
    elif part=="Fin": beetle_foil(k,d)
    else:
        standard(k,d,part)
        adorn(k,d,part)
    return True
