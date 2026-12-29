"""Six original, socketed offhands. The FBX and inventory portrait share one mesh.

From the project root, run Blender through Tools/blender_gate.py, with -P
Tools/blender/aurora_relics.py -- --optix. Outputs are staged in Saved/aurora_relics.
Run python -B Tools/aurora_relic_audit.py --publish before the UE import.
"""
from math import sin, cos, tau, radians, pi, sqrt
from pathlib import Path
import argparse
import sys

import bpy
from mathutils import Matrix

sys.path.insert(0, str(Path(__file__).resolve().parent))
import kit_common as kc
from kit_common import T, RX, RY, RZ, SC, curve, polar
import aurora_render

STAGE = Path(__file__).resolve().parents[2] / "Saved" / "aurora_relics"
# Plate coordinates (across, up, depth) -> model (+Y, +Z, +X). UE mirrors Y on import.
FACE = RY(90) @ RZ(90)


def plaque(k, points, depth, x, mat, y=0, z=0, c=.08, M=None, sh=1.):
    F = T(x, y, z) @ FACE
    k.plate(points, depth, c=c, mat=mat, M=F if M is None else M @ F, sh=sh)


def star(k, radius, arms, inner, depth, x, y, z, mat, **kw):
    pts = [polar(radius * (inner if n % 2 else 1), 90 + 180 * n / arms)[:2] for n in range(2 * arms)]
    plaque(k, pts, depth, x, mat, y, z, **kw)


def grip(k, metal="Brass", hide="Leather", stripe="Brass", cap=-1):
    """All five tools fit the ordinary 3.6 cm palm grasp. The shield has straps."""
    k.lathe([(1.72,-7.7),(1.96,-6.8),(1.75,-4.8),(1.69,0),(1.75,4.8),(1.96,6.8),(1.72,7.7)], 14, mat=hide)
    k.sweep([(1.74*cos(i*tau/10), 1.74*sin(i*tau/10), -6.26+12.52*i/80)
             for i in range(81)], .21, seg=5, mat=stripe)
    for s in (-1, 1):
        k.lathe([(1.75,-.87),(2.42,-.56),(2.42,.11),(2.2,.49),(1.91,.81)],
                seg=14, at=(0,0,s*7.12), mat=metal)
        k.torus(2.12, .17, (0,0,s*6.02), seg=14, sides=5, mat=metal, sh=1.35)
    k.ball((3.52,3.52,2.35), (0,0,cap*7.83), seg=12, rows=5, mat=metal)


def fog_chime(k):
    # A salvaged buoy bell, hollow right through to the crown of the casting.
    grip(k,"Brass","Leather","Brass",1)
    k.torus(2.32, .64, seg=20, sides=7, M=T(0,0,10.1) @ FACE, mat="Brass")
    k.tube(.41,4.31,(0,0,7.86),seg=8,mat="Brass")
    k.ball(2.40, (0,0,10.1), seg=10, rows=5, mat="Teal")
    k.lathe([(4.81,-19.8),(4.7,-16.7),(3.61,-13.5),(0.98,-12.2),
             (.98,-7.24),(2.75,-7.24),(3.35,-9.4),(5.81,-10.8),
             (6.74,-12.7),(7.34,-16.9),(8.66,-21.8),(10.86,-24.6),
             (11.80,-25.3),(11.74,-26.65),(11.12,-27.16),(9.65,-27.16),
             (8.03,-24.3),(6.87,-22.3)], seg=40, closed=True, mat="Brass", ang=47)
    k.lathe([(6.8,-18.7),(8.27,-18.7),(7.47,-14.2),(6.62,-14.2)], seg=32,
            closed=True, mat="Water")
    for r,zt,w in ((3.91,-9.6,.34),(6.83,-13.8,.44),(8.05,-18.9,.45),
                   (9.31,-22.74,.39),(11.58,-26.4,.4)):
        k.torus(r,w,(0,0,zt),seg=32,mat="Brass",sh=1.28)
    for a in range(0,360,45):
        M=RZ(a) @ T(7.66,0,-16.45) @ RY(-10)
        plaque(k,[(0,2.45),(2.12,0),(0,-2.45),(-2.12,0)],.67,0,"Brass",M=M,c=.18)
        k.ball((1.32,2.37,3.0),seg=8,rows=4,M=M @ T(.33,0,0),mat="Teal")
        k.sweep(curve([(2.5,0,-8.7),(5.8,0,-10.98),(6.97,0,-13)],6),
                [.21,.45,.69,.76,.56,.16],6,M=RZ(a),mat="Brass",sh=1.22)
    # Rolling relief on the lip, with each wave meeting the next one.
    k.sweep([polar(8.59 - .42*sin(i*pi/6), 3.75*i, -20.93 + .78*sin(i*pi/6))
             for i in range(97)],.22,seg=5,mat="Brass",sh=1.35)
    k.tube(.77,18.0,(0,0,-27.12),mat="Brass",sh=.65)
    k.ball((4.78,4.78,5.7),(0,0,-27.15),mat="Brass",seg=16,rows=8)
    k.torus(2.28,.26,(0,0,-27.52),mat="Teal")


def beacon_vane(k):
    grip(k,"Brass","Water","Brass")
    k.lathe([(2.24,7.25),(3.12,8.1),(3.08,9.18),(1.19,10.5),(1.03,24.0),
             (2.16,25.25),(.88,26.12),(.27,29.24)],14,mat="Brass")
    # Intentionally asymmetric pennon, balanced by a broad feathered tail.
    k.sweep([(0,-16,19),(0,16.9,19)],.68,10,mat="Brass")
    plaque(k,[(-8,2.78),(-10,3.55),(-16.9,5.64),(-14,1.18),(-16.5,-2.4),
              (-10,-1.07),(-8,0)],1.08,0,"Water",z=19,c=.18)
    for s in (-1,1):
        k.sweep([(0,-7.2,19),(0,-12.67,20.19+s*2.86),(0,-16.57,20.54+s*4)],
                [.69,.52,.26],8,mat="Brass")
        k.sweep([(0,-8.4,19),(0,-11.75,19+s*3.36)],.36,6,mat="Brass")
    plaque(k,[(19,19),(10.6,23.04),(12.51,19),(10.6,14.96)],1.88,0,"Brass",c=.30,sh=1.24)
    plaque(k,[(17.2,19),(12.6,21.14),(13.54,19),(12.6,16.86)],.72,.93,"Amber")
    for y in (-9.05,9.05):
        k.ball((2.1,2.5,2.1),(0,y,19),seg=10,rows=5,mat="Brass")
    for r,thick in ((7.89,.54),(6.8,.24)):
        k.torus(r,thick,seg=40,M=T(1.15,0,19) @ FACE,mat="Brass",sh=1.19)
    for a in range(0,360,45):
        M=T(1.15,0,19) @ RX(a) @ T(0,7.44,0)
        k.box((1.22,2.31,.57),c=.2,mat="Brass",M=M)
    star(k,8.22,4,.34,1.26,2.02,0,19,"Brass",c=.13)
    star(k,5.83,4,.24,1.18,2.63,0,19,"Amber",c=.10,M=T(0,0,19) @ RX(45) @ T(0,0,-19))
    k.tube(3.02,2.0,seg=16,c=.38,M=T(2.12,0,19) @ FACE,mat="Brass")
    k.ball((2.25,4.3,4.3),(4.11,0,19),seg=12,rows=6,mat="Water")
    k.ball(2.15,(0,0,25.33),seg=10,rows=5,mat="Amber")


def ember_cage(k):
    grip(k,"Brass","Basalt","Brass",1)
    k.ball((3.14,3.14,4.66),(0,0,9.97),seg=8,rows=4,mat="Amber")
    k.lathe([(7.27,-14.46),(9.0,-13.42),(8.97,-12.74),(5.47,-11.08),
             (4.1,-9.91),(3.87,-8.92),(2.51,-7.21)],seg=12,mat="Basalt")
    k.lathe([(1.15,-32.6),(4.87,-31.28),(8.17,-29.49),(8.36,-28.09),
             (6.5,-27.15)],seg=12,mat="Basalt")
    for z,r in ((-9.14,3.94),(-13.12,8.96),(-28.57,8.22),(-31.39,4.55)):
        k.torus(r,.45,(0,0,z),seg=12,mat="Brass",sh=1.24)
    for i in range(6):
        M=RZ(i*60+30)
        k.sweep(curve([(7,0,-28.25),(9.02,0,-24.8),(9.26,0,-19.47),
                       (7.68,0,-14.47),(7.8,0,-13.06)],11),
                [1,.95,.88,.83,.76,.66,.66,.73,.8,.97,1.04],8,mat="Basalt",M=M)
        k.sweep(curve([(8.0,0,-28.25),(9.9,0,-24.8),(9.96,0,-19.47),
                       (8.57,0,-14.47),(8.98,0,-13.06)],11),.24,6,mat="Brass",M=M)
        for s in (-1,1):
            k.sweep(curve([(8.04,0,-14.1),(8,1.87*s,-16.91),(9.35,2.43*s,-19.33),
                           (9.26,0,-20.58)],8), .33, 6, mat="Brass",M=M)
        k.ball((1.52,2.92,3.74),seg=8,rows=4,M=M @ T(9.32,0,-21.38),mat="Brass")
        k.ball((1.1,1.75,2.43),seg=8,rows=4,M=M @ T(9.99,0,-21.38),mat="Amber")
        k.sweep([(3.5,0,-9.5),(6,0,-11.2),(8.5,0,-12.5)],.34,6,M=M,mat="Brass")
    # Three pointed flames with separate silhouettes and a copper hearth.
    k.tube(4.85,1.94,(0,0,-27.99),seg=12,c=.41,mat="Brass")
    k.sweep(curve([(0,0,-26.37),(0,-.54,-23.9),(0,.42,-20.0),(0,-1.38,-16.2)],9),
            [2.46,3.86,4.16,3.65,2.5,1.92,1.02,.67,.081],9,mat="Amber")
    for s in (-1,1):
        k.sweep(curve([(0,s*2,-25.59),(.58,s*4,-23.64),(.9,s*4.69,-20.1),
                       (.22,s*3.56,-18.63+.7*s)],7),[1,1.9,1.57,1.22,.93,.51,.11],7,mat="Amber")
    k.ball((3.44,3.44,3.84),(0,0,-32.08),seg=8,rows=4,mat="Amber")
    k.torus(1.67,.22,(0,0,-32.18),seg=12,mat="Brass")


def moon_targe(k):
    # Raised lunette and star on a dark domed shield, riveted around both edges.
    k.lathe([(0,-2.93),(15,-2.84),(19.05,-2.1),(20.5,-.99),(20.29,1.55),
             (17.7,2.83),(13.4,4.16),(0,4.75)],seg=48,M=FACE,mat="Starstone")
    for r,t,d,x in ((20.64,1.81,4.15,.02),(17.16,.59,1.25,3.12),(14.64,.58,1.16,4.12)):
        k.ring(r,t,d,c=.18,seg=48,M=T(x,0,0) @ FACE,mat="Brass")
    k.torus(20.45,.56,seg=48,M=T(.56,0,0) @ FACE,mat="Steel",sh=1.35)
    for i in range(24):
        M=RX(15*i)
        k.ball((1.66,1.37,1.37),seg=8,rows=4,M=M @ T(2.05,19.67,0),mat="Brass",sh=1.38)
        if not i%3:
            plaque(k,[(0,14.84),(2.26,18.47),(0,22.88),(-2.26,18.47)],2.49,3.13,
                   "Brass",M=M,c=.32)
            k.ball((2.53,2.88,4.39),seg=8,rows=4,M=M @ T(4.28,0,18.84),mat="Crystal")
        else:
            k.box((.91,1.84,.48),M=M @ T(3.8,15.75,0),mat="Steel",c=.18)
    # Connect both arcs by hand. A concave n-gon can triangulate across the moon's bite.
    k.sheet(lambda u,v:(5.37,3.31-(15.87-7.96*v)*sin(.032+(pi-.064)*u),
                         12.42*cos(.032+(pi-.064)*u)),32,2,t=3.27,mat="Steel",sh=1.5)
    # Narrow brass rim offset from the silver moon to catch the key light.
    k.sweep([(6.79,3.31-15.2*sin(pi*i/24),11.72*cos(pi*i/24)) for i in range(1,24)],
            .39,7,mat="Brass",sh=1.45)
    star(k,7.38,4,.39,3.22,5.66,4.09,0,"Brass",c=.21)
    star(k,4.31,4,.36,1.21,7.52,4.09,0,"Crystal",c=.15)
    k.ball((3.91,4.96,4.96),(8.01,4.09,0),seg=10,rows=6,mat="Crystal")
    for y,z in ((9.38,6.08),(8.64,-6.42),(.82,-6.99),(-1.24,5.64)):
        star(k,1.52,4,.36,1.48,4.79,y,z,"Brass",c=.09)
    for s in (-1,1):
        k.sweep(curve([(-2.52,-7,6*s),(-4.52,-6,6*s),(-6.72,0,6*s),
                       (-4.52,6,6*s),(-2.52,7,6*s)],12),
                1.9,8,up=(0,0,1),flat=.43,mat="Leather")
        for y in (-7,7):
            k.box((2.68,3.44,4.78),(-3.06,y,6*s),c=.65,mat="Brass")


def reef_harp(k):
    grip(k,"Brass","Water","Brass")
    # Ribbed conch resonator behind the fan of six plucked strings.
    k.ball((6.99,16.94,9.47),(0,0,11.94),seg=20,rows=10,mat="Shell",sh=1.32)
    for i in range(-4,5):
        u=i/4
        k.sweep(curve([(0,0,7.26),(2.7,3.92*u,9.04),(3.37-1.75*u*u,6.96*u,12.2),
                       (1.7,7.72*u,14.45-u*u)],9),
                [.33,.41,.48,.52,.53,.56,.6,.7,.69],7,mat="Brass",sh=1.24)
    k.torus(2.42,.49,seg=16,M=T(3.69,0,11.89) @ FACE,mat="Brass")
    k.ball((3.21,4.36,4.36),(3.75,0,11.89),seg=10,rows=6,mat="Teal")
    # Hollow between arms. The outer tines grow like branching staghorn coral.
    for s in (-1,1):
        sweep=curve([(0,0,8.61),(0,s*7.12,12.02),(0,s*11.15,18.81),
                     (0,s*9.82,25.21),(0,s*10.34,29.96)],13)
        k.sweep(sweep,lambda t:1.96-.79*t,10,mat="Water")
        k.sweep([(p.x+1.39-.81*i/12,p.y,p.z) for i,p in enumerate(sweep)],.54,7,mat="Brass")
        for j in range(2):
            z=17.25+6.52*j
            k.sweep(curve([(0,10.54*s,z),(0,13.16*s,z+1.67),(0,(14.74-j)*s,z+4.32),
                           (0,(14-j)*s,z+6.3)],9),lambda t:1.1-.68*t,8,mat="Brass")
            k.sweep(curve([(0,(13.45-j)*s,z+2.42),(0,(16.5-j)*s,z+3.62),
                           (0,(17-j)*s,z+4.91)],5),[.95,.88,.68,.49,.31],7,mat="Brass")
            for y,h in ((14-j,6.3),(17-j,4.88)):
                k.ball(1.97,(0,y*s,z+h),seg=8,rows=4,mat="Teal")
        k.ball((4.11,3.86,3.86),(0,s*10.23,29.55),seg=10,rows=6,mat="Brass")
        k.ball((2.45,2.91,2.91),(1.45,s*10.23,29.55),seg=10,rows=5,mat="Teal")
    bridge=[(0,-10.3,29.53),(0,-6.4,30.08),(0,.42,27.29),(0,5.47,26.97),(0,10.31,29.55)]
    k.sweep(curve(bridge,23),1.16,10,mat="Brass",sh=1.16)
    k.sweep([(1,y,z) for _,y,z in curve(bridge,23)],.36,7,mat="Water")
    k.sweep([(0,-7.83,13.64),(0,0,15.47),(0,7.83,13.64)],1.17,10,mat="Brass")
    for n,(y,z) in enumerate(((-6.93,30.06),(-4.36,29.39),(-1.51,28.1),
                               (1.42,27.03),(4.43,26.83),(6.75,27.37))):
        k.sweep([(.2,.87*y,15.43-.18*abs(y)),(.2,y,z)],.18,7,mat="Brass",sh=1.52)
        k.ball((3.08,1.54,1.54),(.37,y,z),seg=8,rows=4,mat="Brass",sh=1.26)


def hailglass(k):
    grip(k,"Steel","Water","Steel")
    k.lathe([(2.46,7.27),(3.47,9.04),(4.8,9.86),(4.85,10.55),(3.03,12.14)],12,mat="Steel")
    # A frost lens with a six-point, cast-silver filigree snowflake and icicle shards.
    core=T(0,0,20.98)
    k.lathe([(0,-3.04),(7.65,-2.23),(9.48,-.72),(9.48,.82),
             (7.58,2.55),(0,3.25)],24,M=core @ FACE,mat="Ice",ang=24)
    k.ring(11.26,2.32,3.77,c=.37,seg=36,M=core @ FACE,mat="Steel")
    for x,r,t in ((2.32,9.11,.58),(1.95,10.79,.44),(-1.99,10.74,.45)):
        k.torus(r,t,seg=36,M=core @ T(x,0,0) @ FACE,mat="Steel",sh=1.38)
    for i in range(6):
        M=core @ RX(i*60.)
        star(k,1.81,4,.39,1.37,2.22,0,10.18,"Glow",M=M,c=.11)
        k.sweep([(3.06,0,0),(3.06,0,5.83),(2.83,0,9.27)],[.8,.48,.26],7,mat="Glow",M=M)
        for s in (-1,1):
            k.sweep([(3.05,0,4.27),(3.05,1.91*s,5.8),(3.06,2.16*s,6.82)],
                    [.56,.51,.19],7,mat="Glow",M=M)
        if i!=3:
            k.lathe([(1.39,10.07),(2.14,11.9),(.17,13.02 if i==0 else 15.17)],
                    seg=6,M=M,mat="Ice",sh=1.4)
            for s in (-1,1):
                k.lathe([(1,9.8),(1.42,11.01),(.11,12.91)],seg=5,
                        M=M @ RX(s*13.6),mat="Steel",sh=1.36)
    k.ball((3.91,5.16,5.16),(3.62,0,20.98),rows=4,seg=8,mat="Glass",sh=1.25)
    k.torus(2.47,.33,seg=16,M=T(3.81,0,20.98) @ FACE,mat="Steel",sh=1.42)


# Each camera looks into the face of the real item. Native Cycles sample AA is
# evaluated before transparent edge coverage and PNG encoding.
RELICS={
    "FogChime":   (fog_chime,"Brass", -8,-11, 28),
    "BeaconVane": (beacon_vane,"Brass",-18,11, 17),
    "EmberCage":  (ember_cage,"Brass",  7, 12,-14),
    "MoonTarge":  (moon_targe,"Starstone",-18,12,  9),
    "ReefHarp":   (reef_harp,"Brass",  -15,11, -6),
    "Hailglass":  (hailglass,"Steel", -16, 10, 39),
}


def make_icon(obj, path, yaw, pitch, roll, optix):
    scene=kc.setup_render(1152,1152,64,transparent=True,world=.71)
    cam,right,up,away=kc.ortho_camera(yaw,pitch,100)
    turn=Matrix.Rotation(radians(roll),4,away)
    cam.rotation_quaternion=turn.to_quaternion() @ cam.rotation_quaternion
    right,up=turn.to_3x3() @ right,turn.to_3x3() @ up
    xs=[v.co.dot(right) for v in obj.data.vertices]
    ys=[v.co.dot(up) for v in obj.data.vertices]
    cam.data.ortho_scale=max(max(xs)-min(xs),max(ys)-min(ys))*1.099
    cam.location=right*(max(xs)+min(xs))/2+up*(max(ys)+min(ys))/2+away*2000
    kc.add_sun(-(away*.8+up-right*.8),4.65,(1.,.95,.86),angle=9)
    kc.add_sun(-(right+up*.5-away*.5),3.1,(.55,.85,1.),angle=7)
    aurora_render.configure(optix)
    scene.render.filepath=str(path)
    try:
        bpy.ops.render.render(write_still=True)
    except RuntimeError:
        if scene.cycles.device!="GPU": raise
        scene.cycles.device="CPU"
        bpy.ops.render.render(write_still=True)
    if scene.cycles.device=="GPU": aurora_render._warm=True
    print("RELIC",obj.name,len(obj.data.polygons),path.name,flush=True)


def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("--optix",action="store_true")
    ap.add_argument("--only",nargs="+",choices=list(RELICS))
    ap.add_argument("--mesh-only",action="store_true")
    args=ap.parse_args(sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else [])
    STAGE.mkdir(parents=True,exist_ok=True)
    for name in args.only or RELICS:
        fn,material,yaw,pitch,roll=RELICS[name]
        kc.reset_scene()
        kit=kc.Kit("SM_Held"+name,material)
        fn(kit)
        obj=kit.finish(rays=14)
        kc.export_fbx([obj],str(STAGE/(kit.name+".fbx")))
        if not args.mesh_only: make_icon(obj,STAGE/("T_Item_"+name+".png"),yaw,pitch,roll,args.optix)


if __name__=="__main__":
    main()
