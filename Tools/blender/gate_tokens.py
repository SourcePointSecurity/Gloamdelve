"""Model the 16 boss tokens. Render each pickup as its own transparent, 256px inventory icon.
blender -b --factory-startup --python-exit-code 1 -P Tools/blender/gate_tokens.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit_common as kc
from gate_icons_hd import recipe, previews
from gatekeepers import T, RX, RY, RZ, SC, SRC, SIDES, crystal, spur, folded, polar


def sculpt(k, name):
    if name=="KilnAnchor":
        k.torus(7,2.6,seg=14,M=T(0,0,38) @ RX(90),mat="Brass")
        k.box((6,6,31),(0,0,17),c=1,mat="Rust")
        k.box((25,8,5),(0,0,26),c=1,mat="Brass")
        for s in SIDES:
            k.sweep([(0,0,3),(10*s,0,6),(17*s,0,15)],(5,3.5,2),6,mat="Rust")
            k.plate([(s*10,13),(s*20,10),(s*20,21)],6,c=.8,M=RX(90),mat="Amber")
        k.rivet((0,-4,26),(0,-1,0),2,mat="Amber")
    elif name=="WidowSpur":
        spur(k,[(0,0,0),(10,0,7),(16,0,18),(12,0,31),(2,0,36)],9,"Kelp")
        for i in range(3):
            spur(k,[(14,0,12+i*6),(6,0,14+i*6),(2,0,18+i*6)],3,"Bone")
        k.ball((19,17,12),(0,0,2),10,5,mat="Coral")
        k.ball(8,(0,-7,4),8,5,mat="Teal")
    elif name=="OarBlade":
        k.plate([(-11,0),(-12,22),(-3,32),(3,32),(12,22),(11,0)],7,c=1,M=RX(90),mat="Ice")
        k.tube(3,21,(0,0,23),8,mat="Wood")
        k.tube(6,5,(0,0,30),10,mat="Brass")
        for i in range(-1,2):
            crystal(k,(i*5,-3,4),(i*6,-4,26-abs(i)*7),3.3,"Glass" if i else "Teal")
    elif name=="BrokersWeight":
        k.lathe([(11,0),(14,4),(14,9),(9,23),(4,25)],10,mat="Brass")
        k.ring(15,3,4,(0,0,7),10,mat="Ink")
        k.torus(7,2.8,M=T(0,0,29) @ RX(90),seg=12,mat="Brass")
        k.plate([(-5,16),(0,22),(5,16),(0,10)],4,c=.7,M=T(0,-11,0) @ RX(90),mat="Amber")
    elif name=="SaintsKnuckle":
        k.lathe([(7,0),(10,4),(6,13),(5,25),(9,30),(9,37),(7,40)],9,mat="Bone")
        k.ring(8,5,6,(0,0,16),10,mat="Brass")
        for s in SIDES:
            k.ball(12,(s*5,0,35),8,6,mat="Bone")
            spur(k,[(0,0,6),(6*s,3,12),(15*s,3,17),(16*s,2,26)],4,"Coral")
        k.rivet((0,-8,16),(0,-1,0),3.5,mat="Teal")
    elif name=="CopperSpool":
        k.lathe([(15,0),(15,6),(9,8),(9,25),(15,27),(15,33),(6,33),(6,22)],12,mat="Brass")
        for i in range(5):
            k.torus(10,2,(0,0,9+3.5*i),14,6,mat="Teal" if i%2 else "Steel")
        k.tube(5,3,(0,0,22),10,mat="Teal")
        k.sweep([(0,-9,16),(-13,-12,19),(-16,-11,13),(-15,-10,6)],1.6,6,mat="Brass")
    elif name=="FrozenQuill":
        k.sweep([(0,0,0),(1,0,12),(4,1,23),(11,0,43)],(2,2.6,2,1),6,mat="Brass")
        for s in SIDES:
            for i in range(4):
                crystal(k,(i+1,0,12+i*6),(s*(10-i)+i*2+4,0,20+i*7),5,"Ice" if s<0 else "Glass")
        k.tube(4,4,(0,0,9),7,mat="Teal")
    elif name=="RoyalSting":
        spur(k,[(-6,0,32),(-1,0,20),(8,0,8),(20,0,5),(28,0,13)],9,"Amber")
        for i in range(3):
            k.tube(12-i,4,seg=6,M=T(-6+2*i,0,34-i*7) @ RY(-19),mat="Brass")
        k.tube(9,4,seg=6,M=T(-6,0,36) @ RY(-19),mat="Ink")
        k.ball(10,(-7,0,38),8,4,mat="Amber")
    elif name=="StarShackle":
        k.torus(14,4,seg=14,M=T(0,0,21) @ RX(90),mat="Steel")
        k.box((20,13,12),(0,0,6),c=2,mat="Brass")
        for s in SIDES:
            k.box((8,10,7),(14*s,0,21),c=1.3,mat="Brass")
        crystal(k,(0,-7,1),(0,-7,16),5)
        k.ring(5,2,12,(0,0,30),8,mat="Steel")
    elif name=="BogFlame":
        k.lathe([(13,0),(14,4),(10,8),(5,10)],12,mat="Brass")
        k.sweep([(0,0,8),(1,0,15),(-2,0,23),(3,0,31),(3,0,39)],(7,11,9,4,.8),8,mat="Teal",tip=True)
        k.sweep([(0,-5,8),(2,-9,14),(-3,-8,24)],(4,6,.5),7,mat="Amber",tip=True)
        for s in SIDES:
            spur(k,[(0,0,4),(12*s,0,8),(16*s,0,15),(16*s,0,21)],4,"Kelp")
    elif name=="IvoryCrown":
        k.ring(17,5,8,(0,0,4),14,c=1,mat="Brass")
        for i in range(8):
            a=45*i
            spur(k,[polar(14,a,4),polar(19,a,15),polar(16,a,21 if i%2 else 27)],4,"Bone")
            k.ball(5,polar(17,a,5),8,4,mat="Amber")
    elif name=="SilverTongue":
        k.lathe([(5,0),(9,4),(9,9),(4,14),(4,29),(6,31),(6,37),(4,39)],12,mat="Steel")
        k.ring(6,3,5,(0,0,17),12,mat="Crystal")
        k.torus(5,2,seg=10,M=T(0,0,42) @ RX(90),mat="Brass")
        for i in range(4):
            k.ball(3,polar(9,i*90,7),7,4,mat="Teal")
    elif name=="HeronSpine":
        crystal(k,(0,0,0),(8,0,42),7,"Ice")
        for s in SIDES:
            for i in range(3):
                crystal(k,(1+i,0,6+i*8),(4+s*(12-i),2,14+i*8),4,"Glass" if i%2 else "Ice")
        crystal(k,(2,-5,4),(3,-5,25),4)
    elif name=="BlackKeel":
        for i in range(4):
            k.plate([(-16,-6),(7,-9),(20,0),(7,9),(-16,6)],4,c=.5,
                    M=T(0,0,2+i*3) @ SC(.7+i*.1,.7+i*.1,1),mat="Wood")
        k.tube(2,17,(-2,0,11),seg=8,mat="Brass")
        k.plate([(-2,15),(-2,28),(11,16)],3,c=.5,M=RX(90),mat="Rust")
        for x in [-9,-2,5,12]:
            k.ball(3,(x,-7 if x<8 else -4,9),7,4,mat="Amber")
    elif name=="BlackSun":
        k.tube(14,6,seg=14,M=T(0,3,20) @ RX(90),mat="Ink")
        k.ring(16,4,9,seg=14,M=T(0,0,20) @ RX(90),mat="Brass")
        for i in range(8):
            k.lathe([(4,0),(3,4),(.3,10)],5,M=T(0,0,20) @ RY(45*i) @ T(0,0,13),mat="Amber" if i%2 else "Brass")
        k.ball((13,7,13),(0,-3,20),10,5,mat="Crystal")
    elif name=="LivingPrism":
        k.lathe([(4,0),(14,13),(11,32),(.5,42)],6,mat="Crystal",ang=20)
        k.ring(16,5,5,(0,0,13),6,mat="Brass")
        for i in range(3):
            crystal(k,polar(10,i*120,6),polar(17,i*120,28),5,"Glass")
            k.ball(6,polar(13,i*120+60,17),8,5,mat="Teal")
    else:
        raise KeyError(name)


def main():
    kc.reset_scene()
    folder=os.path.join(kc.ROOT,"Art","Export")
    reports=os.path.join(kc.ROOT,"Saved","Gatekeepers")
    os.makedirs(reports,exist_ok=True)
    rows=kc.read_mesh_list(os.path.join(SRC,"GloamMeshListGatekeepers.inl"))
    jobs=[]
    names=[]
    for row in rows:
        mesh=row["name"]
        if not mesh.startswith("SM_GK_Token"):
            continue
        part=mesh[len("SM_GK_Token"):]
        k=kc.Kit(mesh,row["mat"])
        sculpt(k,part)
        obj=k.finish(row["size"],row["pivot"],rays=10)
        assert max(abs(x-y) for x,y in zip(obj.dimensions,row["size"]))<.05, mesh
        assert 0 in {face.material_index for face in obj.data.polygons},mesh
        kc.export_fbx([obj],os.path.join(folder,mesh+".fbx"))
        icon="T_Icon_Part_"+part
        jobs.append((icon,recipe(sculpt,part,row["mat"],len(jobs),"Gatekeepers")))
        names.extend([mesh,icon])
    assert len(jobs)==16
    issues=previews(jobs,folder,reports,"tokens.png",4)
    assert not issues,issues
    with open(os.path.join(kc.ROOT,"Saved","vigil_boss_tokens.txt"),"w",encoding="utf-8") as f:
        f.write("\n".join(names)+"\n")


if __name__=="__main__":
    main()
