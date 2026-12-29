"""Blender accessory variants for the ferryman and falconer. All dimensions in cm.
Unreal attaches the ledger to the left palm and the falconry glove by a belt ring.
"""
from pathlib import Path
import math
import sys
import os
here=Path(__file__).resolve().parent
root=here.parents[1]
sys.path.insert(0,str(here))
import kit_common as kc
from kit_common import T,RX,RY,RZ

def ledger(k,g,hi):
    # Two teal boards, port and starboard embossing, three leaves of tickets.
    n=18 if hi else 10
    for s in (-1,1):
        k.box((1.45,26,33),(s*3.52,0,0),c=.53,mat='Teal',sh=.49)
        for t in (-1,1):
            k.box((1.8,3.5,3.5),(s*3.62,11.5,t*15),c=.4,mat="Brass")
        face=T(4.37*s,0,0)@RY(90*s)@RZ(90)
        # A hull of chased brass, sail of stained amber.
        k.plate([(-8,-.9),(-5,-4),(5,-4),(8,-.9)],.75,c=.22,M=face,mat="Brass")
        k.box((.64,11,.72),M=face@T(0,4,0),mat="Brass",c=.21)
        k.plate([(.65,.4),(6.6,.4),(.65,8.65)],.52,M=face,mat="Amber" if g else "Linen")
        if g:
            k.plate([(-5,.9),(-.64,.9),(-.64,6.5)],.69,M=face,mat="Shell")
            for level in range(g+1):
                pts=[face@kc.Vector((i*1.68,-6-1.9*level+math.sin(i*1.53)*.55,.1)) for i in range(-5,6)]
                k.sweep(pts,.34,6 if hi else 4,mat="Glass")
        if g==2:
            k.ring(11,.52,.57,M=face,seg=n*2,mat="Brass")
            for z in (-14,14):
                k.ball((1.3,3,2.55),(4.2*s,0,z),seg=n,rows=5,mat="Amber")
    k.box((5.72,25.2,31.6),(0,.2,0),mat="Shell",c=.43)
    for idx in range(1 if not hi else 5):
        k.box((.24,25.3,31.7),(-2+idx,.3,0),c=.07,mat="Paper")
    k.sweep([(0,-12,-16.5),(0,-12,16.5)],4.23,n,mat="Leather")
    for z in (-11.7,0,11.7):
        k.ring(4.6,1.,1.42,(0,-12,z),seg=n,mat='Brass')
    if g:
        k.box((.55,5.,7.),M=T(.73,6,16.4)@RX(-13),mat="Cloth",c=.18)
        k.lathe([(0,0),(3.3,0),(3.3,1.17),(0,1.17)],n,M=T(3.8,12,2)@RY(90),mat="Brass")
        k.ball((1.45,3.4,3.4),(5,12,2),seg=n,rows=5,mat="Amber")

def glove(k,g,hi):
    # A single dropped gauntlet, not a second hand on the bow.
    n=16 if hi else 9
    k.lathe([(3.92,-1),(4.1,1.7),(6.4,10.7),(6.5,12.7),(5.45,13),(4.8,10.4),(3.6,1.5)],n,mat="Leather")
    k.ring(6.91,.9,1.2,(0,0,11.85),seg=n,mat="Brass")
    k.ring(4.42,.73,1.5,(0,0,1.46),seg=n,mat="Steel")
    k.ball((7.5,11.85,12.5),(0,0,-4.4),seg=n,rows=7 if hi else 5,mat="Leather")
    for j in range(4):
        y=(j-1.5)*2.57
        tip=-17.5+abs(j-1.43)*1.45
        k.sweep([(0,y,-7.2),(.33,y,-11),(1.6,y,tip+1),(3.75,y,tip)], [1.56,1.45,1.2,.8],n//2+2,mat="Leather")
        if g:
            k.ball((2.5,2.24,2.9),(2.25,y,-8.7),seg=n//2+2,rows=5,mat="Brass")
    k.sweep([(0,4,-2),(2,7,-4),(4.3,7,-8),(5,6.4,-9.5)],[2.1,2.,1.45,.7],n,mat="Leather")
    k.ring(2.7,.87,1.3,M=T(0,0,13.8)@RY(90),seg=n,mat="Brass")
    for sign in (-1,1):
        k.sweep([(4,-1*sign,-5),(5,3.9*sign,-3.1),(5,6*sign,.6)], [.6,1.35,.18],6,flat=.48,mat="Linen")
    if g:
        m=T(5.23,-1,6.7)@RX(37)
        k.lathe([(0,-6),(2,-6),(2,1),(2.6,1.2),(2.6,5),(0,5)],n,M=m,mat="Brass")
        k.ball((4.1,4.1,1.33),M=m@T(0,0,5.09),seg=n,rows=5,mat="Glass")
        k.ring(2.3,.66,1.53,M=m@T(0,0,-3.97),seg=n,mat="Slate")
    if g==2:
        for j in range(3):
            k.sweep([(5,2,-2),(6,4+j,3),(7,5+j*2,12-j*.9),(6,4+j*3,18-j)], [.4,1.41,1.04,.12],8,flat=.43,mat="Shell" if j==1 else "Teal")
        k.ball((2.6,4.3,4.3),(4.,0,-4.5),seg=n,rows=7,mat="Amber")

if __name__=="__main__":
    names=[]
    out=root/"Art"/"Export"
    for alias,fn in [("FerryLedger",ledger),("GullGlove",glove)]:
        for i,grade in enumerate(["Plain","Fine","Wondrous"]):
            for hd in (False,True):
                kc.reset_scene()
                name="SM_Held"+alias+"_"+grade+("_HD" if hd else "")
                k=kc.Kit(name,"Brass")
                fn(k,i,hd)
                obj=k.finish(rays=12 if hd else 4)
                kc.export_fbx([obj],str(out/(name+".fbx")))
                names.append(name)
                print("FITTED",name,len(obj.data.vertices),len(obj.data.polygons),flush=True)
    assert len(set(names))==12
    (root/"Saved"/"exhibit_accessories.txt").write_text("\n".join(names)+"\n",encoding="ascii")
