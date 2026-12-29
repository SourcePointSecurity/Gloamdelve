"""Inventory models for rings, bands, signets, chains and pendants.
The icon camera sits on +X and looks into the YZ plane. Keep the opening
visible, including on a 32 px item card. All dimensions are in display units.
"""
import math
from kit_common import T, RX, RY, RZ, SC
from reach_gear import MOTIFS
from reach_build import TINTS
from kit_common import MATS

FACE = RY(90)


def palette(i):
    ground, original, trim = MOTIFS[i].split()[-3:]
    # Match the jewel to its home class. Leave the setting and inlays in
    # regional materials, and keep the facets shaded on the brightest stones.
    tone = "Cabochon"+str(i)
    tint = tuple(.83*c**2.6 + .06*b for c,b in zip(TINTS[i],MATS[original][0]))
    MATS[tone] = (tint, .21, .19, .23)
    return ground, tone, trim


def cut_stone(k, m, size, gem, trim, shape):
    # A backed setting, a cut stone with a table, and four retaining claws.
    sides = (6, 8, 5, 7, 4)[shape]
    setting = m @ SC(size) @ FACE @ RZ(45 if shape == 1 else 0)
    k.lathe([(0, -3.5), (6.7, -2.2), (7.3, -.3), (6.9, .65), (0, .65)],
            sides, M=setting, mat=trim)
    k.lathe([(0, .65), (5.65, .7), (5.65, 1.1), (3.22, 3.75), (0, 3.75)],
            sides, M=setting, mat=gem, ang=18)
    for i in range(4):
        pos=setting @ RZ(i*90) @ T(5.85, 0, .91)
        k.ball((2.05, 1.72, 2.95), M=pos, seg=7, rows=5, mat=trim)


def finger(k, i, style):
    ground, gem, trim = palette(i)
    family, facet = divmod(i, 5)
    inlay = ("Brass", "Shell", "Steel", "Amber", "Bone")[facet]
    if inlay == trim:
        inlay = "Shell" if trim != "Shell" else "Brass"
    if trim in ("Kelp", "Wood", "Ink", "Basalt"):
        trim, inlay = inlay, trim
    # A three-quarter view shows the inner rim, shoulders and bed of the stone.
    radius = (22., 24., 21.)[style]
    angle = (-19, -11, 4, 11, 17)[facet]
    frame = RZ(-17 + 3*style) @ RX(angle) @ RY((13, 9, 17)[style])
    band = frame @ FACE
    sides = (56, 16+2*(family%4), 48)[style]
    w, depth = ((4.9, 8.2), (5.7, 9.6), (3.8, 6.5))[style]
    k.ring(radius, w, depth, seg=sides, M=band, mat=trim, c=.72)
    # Chased rims, exterior inlay, and small hand-set stones around the front.
    k.ring(radius+.27, .69, depth*.42, seg=sides, M=band, mat=ground, c=.16)
    for side in (-1, 1):
        k.torus(radius-1.5, .64, seg=sides, M=band @ T(0,0,side*depth*.49), mat=inlay)
    n = 8+family
    for dot in range(1, n):
        a = dot*360/n
        if min(a,360-a)<30:continue
        pos = frame @ RX(a) @ T(depth*.5,0,radius-w*.57)
        if style==1:
            k.box((1.76, 3.35, 2.8), M=pos @ RX(45), c=.39, mat=gem if dot%2 else inlay)
        elif style==0:
            k.ball(1.85, M=pos, seg=7, rows=4, mat=inlay)
    for s in (-1,1):
        shoulder=frame @ RX(s*32)
        if style==0:
            k.box((9.3, 5.6, 8.1), M=shoulder @ T(0,0,radius-.12), c=1.1, mat=trim)
            k.box((2., 3.4, 4.1), M=shoulder @ T(4.7,0,radius-.12), c=.62, mat=inlay)
        elif style==2:
            for a in range(2):
                pos=frame @ RX(s*(25+a*16)) @ T(1.1,0,radius+1.15)
                k.ball((6.,6.,6.), M=pos, seg=10, rows=6, mat=inlay if a else gem)
    if style==1:
        for s in (-1,1):
            k.torus(3.25, 1.26, M=frame @ RX(s*22) @ T(2.5,0,radius-.7) @ FACE, mat=inlay)
        cut_stone(k, frame @ T(5.75,0,radius-1) @ RY(-22), .96, gem, inlay, facet)
        return
    crown = frame @ T(1,0,radius+1.5)
    if style==0:
        bezel=crown @ RY(-26)
        k.ring(11.5, 3.7, 5.6, seg=8+2*(family%3), M=bezel @ FACE, mat=inlay, c=.8)
        cut_stone(k, bezel @ T(3.15,0,0), 1.44, gem, trim, facet)
    else:
        k.lathe([(0,-3),(6.8,-3),(8.6,2),(0,2)],10,M=crown,mat=trim)
        cut_stone(k, crown @ T(2.8,0,3.3) @ RY(-40), 1.35, gem, trim, facet)
        for s in (-1,1):
            k.sweep([(1, s*3, 1), (0,s*7,4), (1,s*10,8+family%4)],
                    [2.1,1.74,.15],7,M=crown,mat=inlay)


def neck(k, i, style, mark):
    ground, gem, trim = palette(i)
    family, facet = divmod(i,5)
    accent = "Brass" if trim!="Brass" else "Steel"
    # Link count, bend and colour identify the crafters even at a distance.
    rx=28 if style==3 else 23
    rz=22 if style==3 else 20
    count=30+2*facet
    frame=RZ(-6) @ RX((facet-2)*3)
    def point(a):
        return (0,math.sin(a)*rx,rz-rz*math.cos(a))
    if style==3:
        for index in range(count):
            a=math.tau*index/count
            tangent=math.degrees(math.atan2(rz*math.sin(a),rx*math.cos(a)))
            m=frame @ T(*point(a)) @ RX(tangent) @ RZ(36 if index%2 else -36)
            k.torus(3.12,1.03,seg=12,sides=6,M=m @ SC(1.,1.29,.74) @ FACE,
                    mat=trim if index%2 else accent)
    else:
        k.torus(rz,1.47,seg=48,M=frame @ T(0,0,rz) @ SC(1.,rx/rz,1.) @ FACE,mat=accent)
        for index in range(count):
            a=math.tau*index/count
            size=3.65 if index%3 else 5.24
            m=frame @ T(*point(a))
            k.ball(size,M=m,seg=9,rows=5,mat=ground if index%3 else trim)
    k.torus(4.27,1.34,M=frame @ T(0,0,-3.62) @ RZ(-28) @ FACE,mat=accent)
    origin=frame @ T(0,0,-21)
    k.box((4.2,5.8,8.),M=origin @ T(0,0,13.75),mat=trim,c=.89)
    if style==3:
        k.lathe([(0,-3.1),(11.4,-3.1),(13.7,-1.3),(13.7,1.),(12.8,2.2),(0,2.2)],
                (8,10,12,24,6)[facet],M=origin @ FACE,mat=ground)
        k.torus(12.58,1.34,seg=26,M=origin @ T(2,0,0) @ FACE,mat=accent)
        m=k.mark()
        mark(k,i,28,(0,0,0),8.3)
        k.repeat(m,[origin @ T(3.24,0,0)],keep=False)
        cut_stone(k,origin @ T(6.,0,0),.61,gem,trim,facet)
        for s in (-1,1):
            k.ball(3.66,M=origin @ T(3.2,12.2*s,0),mat=gem,seg=9,rows=6)
    else:
        # Different openwork surrounds for teardrops, suns, spindles and prisms.
        m=k.mark()
        mark(k,i,29,(0,0,0),14.)
        k.repeat(m,[origin],keep=False)
        cut_stone(k, origin @ T(4.,0,0),1.19,gem,accent,facet)
        for s in (-1,1):
            k.sweep([(0,0,15),(0,11*s,6.7),(0,12.8*s,-4),(0,0,-17)],
                    [1.26,2.27,1.48,.28],7,M=origin,mat=trim)
        k.ball((4.5,4.5,6.87), M=origin @ T(0,0,-17.4), mat=gem,seg=7,rows=5)


def make(k,i,j,mark):
    if 25<=j<28:
        finger(k,i,j-25)
    elif j in (28,29):
        neck(k,i,j-25,mark)
    else:
        raise ValueError(j)
