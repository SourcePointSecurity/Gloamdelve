"""Sculpt and render the 24 keepsakes carried by the deep keepers and chart rivals.
python Tools/blender_gate.py -- --python-exit-code 1 -P Tools/blender/deep_tokens.py
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit_common as kc
from gate_icons_hd import recipe, previews
from gatekeepers import T, RX, RY, RZ, SC, SRC, SIDES, crystal, spur, folded, polar, lens, rivets


def sculpt(k, name):
    m = k.main
    face = RX(90)
    if name == "SableFang":
        spur(k, [(-6, 0, 38), (-4, 0, 22), (4, 0, 7), (16, 0, 0)], 9, m)
        k.tube(10, 6, (-6, 0, 31), 9, mat="Brass")
        k.ball((14, 14, 10), (-6, 0, 39), 10, 4, mat="Ink")
        for i in range(3):
            k.rivet((-5 + i * 2, -7 + i, 29 - 6 * i), (0, -1, 0), 2.4, mat="Teal")
    elif name == "OpalHeart":
        for s in SIDES:
            k.ball((19, 19, 22), (s*7, 0, 22), 7, 4, mat=m)
            crystal(k, (s*7, 0, 19), (0, 0, 0), 10, m)
        k.torus(11, 2.2, (0, 0, 16), 10, 5, mat="Brass")
        k.plate([(0,9),(6,18),(0,23),(-6,18)], 4, M=T(0,-9,0) @ face, mat="Coral")
    elif name == "StormPinion":
        k.sweep([(0,0,0), (1,0,18), (8,0,40)], (2,2,1), 6, mat="Brass")
        for s in SIDES:
            for i in range(4):
                h, x = 7+i*6, i*1.5
                spur(k,[(x,0,h),(x+s*6,0,h+3),(x+s*9,0,h+8),(x+s*10,1,h+13)],4.4,m if i!=2 else "Teal",.45)
        k.torus(4,1.8,(0,0,5),9,5,M=face @ T(0,5,-4), mat="Brass")
    elif name == "ChlorophyllGear":
        k.gear(18,11,6,M=T(0,0,17) @ face,mat=m)
        for a in (45,135,225,315):
            k.plate([(0,0),(4,7),(1,14),(-4,6)],4,M=T(0,-4,17) @ face @ RZ(a),mat="Kelp",c=.8)
        k.ball((13,9,13),(0,-5,17),10,5,mat="Amber")
        k.torus(7,1.6,(0,0,0),12,5,M=T(0,-7,17) @ face,mat="Brass")
    elif name == "FrostCenser":
        k.lathe([(6,0),(10,5),(15,15),(15,19),(10,24),(3,30)],12,mat=m)
        for z,r in [(4,11),(17,16),(23,12)]: k.ring(r,3,3,(0,0,z),12,mat="Brass")
        k.torus(6,2.2,seg=10,M=T(0,0,35) @ face,mat="Steel")
        for a in range(0,360,45):
            crystal(k,polar(12,a,16),polar(11,a,6),3,"Teal")
    elif name == "RegaliaPearl":
        k.ball(25,(0,0,16),15,9,mat=m)
        k.lathe([(11,0),(16,8),(16,12)],10,mat="Brass")
        for i in range(7):
            crystal(k,polar(12,i*360/7,8),polar(16,i*360/7,22+i%2*7),4.5,"Brass")
        for i in range(6): k.ball(5,polar(14,i*60+15,8),7,4,mat="Teal")
    elif name == "DivingBell":
        k.lathe([(18,0),(18,6),(14,10),(12,23),(8,28),(3,29)],14,mat=m)
        k.ring(19,3.5,5,(0,0,4),14,mat="Steel")
        k.torus(5,2.5,seg=12,M=T(0,0,34) @ face,mat="Brass")
        lens(k,(0,-13,15),6,"Teal","Steel",-90,False)
    elif name == "CrownAntler":
        for s in SIDES:
            spur(k,[(0,0,3),(10*s,0,10),(14*s,1,28),(10*s,0,40)],4.4,m)
            for i in range(2):
                spur(k,[(12*s,0,14+i*10),(6*s,0,17+i*10),(4*s,0,22+i*10)],3.1,"Bone")
        k.ball((13,11,12),(0,0,6),10,5,mat="Brass")
        k.rivet((0,-6,7),(0,-1,0),3.4,mat="Teal")
    elif name == "IronScale":
        for i in range(3):
            z = 7+i*9
            k.plate([(-12,6),(12,6),(9,-3),(0,-10),(-9,-3)],6,c=1.1,M=T(0,-3*i,z) @ face,mat=m if i!=1 else "Rust")
            for s in SIDES: k.rivet((s*7,-3*i-3,z),(0,-1,0),1.9,mat="Amber")
    elif name == "ShardPincer":
        k.ball((18,16,19),(-8,0,9),9,5,mat=m)
        for s in SIDES:
            spur(k,[(-8,0,10),(1,0,9+8*s),(14,0,9+9*s),(21,0,9+s)],6,m if s==1 else "Crystal")
        k.tube(6,20,seg=10,M=T(-8,10,9) @ face,mat="Brass")
        k.rivet((-8,-10,9),(0,-1,0),3.7,mat="Teal")
    elif name == "PhaseBlade":
        k.sweep([(11,0,1),(-3,0,3),(-11,0,17),(-9,0,31),(4,0,42),(13,0,42)],
                (1,5,7,6,4,.5),7,flat=.57,mat=m)
        k.sweep([(8,-2,4),(-5,-2,7),(-7,-2,22),(1,-2,36),(10,-2,41)],
                (.6,2.5,3,2,.7),5,flat=.68,mat="Brass")
        k.ball(12,(6,0,23),9,5,mat="Crystal")
        k.rivet((6,-6,23),(0,-1,0),2.7,mat="Teal")
    elif name == "ScriptStone":
        k.box((26,10,33),(0,0,16),c=2.5,taper=(.82,.85),mat=m)
        for i in range(4):
            k.box((14+(i%2)*6,3,2),(i%2*2-2,-5,8+i*6),c=.5,mat="Ink")
        k.tube(6,4,seg=10,M=T(5,-5,10) @ face,mat="Coral")
        k.rivet((5,-9,10),(0,-1,0),2,mat="Amber")
    elif name == "IceValve":
        k.tube(6,18,seg=10,M=T(0,9,15) @ face,mat="Steel")
        k.gear(16,8,6,M=T(0,-6,15) @ face,mat=m)
        for i in (-1,0,1):
            crystal(k,(i*7,-6,9),(i*7,-6,-5+abs(i)*6),3,"Teal")
        k.rivet((0,-9,15),(0,-1,0),4,mat="Brass")
    elif name == "SaltRuby":
        k.lathe([(.3,0),(12,13),(12,21),(6,30)],7,mat=m,ang=16)
        for i in range(6):
            crystal(k,polar(8,60*i,8),polar(14,60*i,23+i%2*6),4,"Bone")
        k.ring(14,4,4,(0,0,12),7,mat="Brass")
    elif name == "OrchidEye":
        for a in range(0,360,60):
            k.ball((17,13,12),M=T(0,0,8) @ RZ(a) @ T(10,0,0) @ RY(-19),mat=m)
        k.ball(17,(0,0,13),12,6,mat="Amber")
        k.ball((4,11,6),(0,0,20),8,4,mat="Ink")
        k.torus(9,1.7,(0,0,14),12,5,mat="Brass")
    elif name == "JurySeal":
        k.lathe([(14,0),(12,3),(8,5),(6,14),(7,19)],10,mat="Brass")
        k.ball((24,19,21),(0,0,22),8,5,mat=m)
        for s in SIDES:
            k.box((13,3,3),M=T(0,-9,23) @ RY(46*s),mat="Brass")
        k.rivet((0,-11,23),(0,-1,0),3,mat="Teal")
    elif name == "AbbeyGong":
        k.lathe([(3,0),(9,2),(15,2),(18,4),(18,6),(14,6),(6,5),(5,9)],14,M=T(0,3,17) @ face,mat=m)
        for i in range(9):
            x,z,_=polar(13,i*40)
            k.rivet((x,-4,z+17),(0,-1,0),1.75,mat="Rust")
        k.torus(4,1.8,seg=10,M=T(0,1,36) @ face,mat="Steel")
    elif name == "BurntGrain":
        k.tube(2,35,(0,0,3),8,mat=m)
        for i in range(4):
            for s in SIDES:
                k.ball((8,8,15),M=T(s*5,0,10+i*7) @ RY(s*45),seg=8,rows=4,mat=m if i%2 else "Amber")
        k.ball((8,8,13),(0,0,39),8,4,mat="Cinder")
    elif name == "PortersKey":
        k.torus(10,3.2,seg=10,M=T(0,0,36) @ face,mat=m)
        k.tube(3,27,(0,0,1),8,mat=m)
        for i in range(2): k.box((10+i*3,6,5),(5,0,5+i*8),c=.9,mat=m)
        k.ring(5,2.5,6,(0,0,22),7,mat="Steel")
        k.ball(9,(0,0,36),8,4,mat="Starstone")
    elif name == "SilkJaw":
        spur(k,[(-18,0,24),(-12,0,8),(0,0,4),(12,0,8),(18,0,24)],5,m)
        for i in (-1,0,1):
            crystal(k,(i*9,0,7),(i*10,0,16+7*abs(i)),4,"Teal")
        k.ball((13,12,9),(0,0,5),8,5,mat="Brass")
    elif name == "RoyalComb":
        for x,z in [(0,14),(-13,14),(13,14),(-6,25),(6,25),(-6,3),(6,3)]:
            k.ring(8,2.6,8,seg=6,M=T(x,0,z) @ face,mat="Brass")
            k.tube(6,6,seg=6,M=T(x,0,z) @ face,mat=m)
        k.ball((10,8,12),(0,-4,15),9,5,mat="Coral")
    elif name == "MarshCandle":
        k.tube(9,22,(0,0,0),10,mat="Kelp")
        k.ring(11,4,5,(0,0,5),10,mat="Brass")
        k.tube(2,11,(0,0,18),7,mat="Ink")
        spur(k,[(0,0,24),(0,0,31),(-3,0,38),(3,0,45)],7,m)
        k.ball((6,7,12),(0,-4,30),8,5,mat="Amber")
    elif name == "TuskKnife":
        k.tube(4,19,(0,0,0),8,mat="Wood")
        for i in range(3): k.ring(5,2,2,(0,0,4+5*i),8,mat="Brass")
        k.box((22,8,5),(0,0,19),c=1.1,mat="Brass")
        spur(k,[(0,0,19),(-2,0,31),(1,0,41),(12,0,50)],7,m,.53)
    elif name == "CrownJewel":
        k.lathe([(12,0),(15,4),(15,8),(13,13)],12,mat="Brass")
        for i in range(8): crystal(k,polar(14,45*i,8),polar(19,45*i,23+6*(i%2)),5,"Brass")
        k.lathe([(7,9),(13,23),(10,33),(.4,43)],8,mat=m,ang=11)
        k.torus(12,1.5,(0,0,26),12,5,mat="Bone")
    else:
        raise KeyError(name)


def main():
    kc.reset_scene()
    folder=os.path.join(kc.ROOT,"Art","Export")
    reports=os.path.join(kc.ROOT,"Saved","Gatekeepers")
    os.makedirs(reports,exist_ok=True)
    rows=kc.read_mesh_list(os.path.join(SRC,"GloamMeshListDeepKeepers.inl"))
    jobs=[]
    names=[]
    for row in rows:
        mesh=row["name"]
        if not mesh.startswith("SM_GK_Token"):
            continue
        part=mesh[len("SM_GK_Token"):]
        k=kc.Kit(mesh,row["mat"])
        sculpt(k,part)
        k.fit(row["size"],row["pivot"],warn=float("inf"))
        obj=k.finish(rays=12)
        assert max(abs(x-y) for x,y in zip(obj.dimensions,row["size"]))<.05, mesh
        assert 0 in {face.material_index for face in obj.data.polygons},mesh
        kc.export_fbx([obj],os.path.join(folder,mesh+".fbx"))
        icon="T_Icon_Part_"+part
        jobs.append((icon,recipe(sculpt,part,row["mat"],len(jobs),"DeepKeepers")))
        names.extend([mesh,icon])
    assert len(jobs)==24
    issues=previews(jobs,folder,reports,"deep_tokens.png",6)
    assert not issues,issues
    with open(os.path.join(kc.ROOT,"Saved","vigil_deep_tokens.txt"),"w",encoding="utf-8") as f:
        f.write("\n".join(names)+"\n")


if __name__=="__main__":
    main()
