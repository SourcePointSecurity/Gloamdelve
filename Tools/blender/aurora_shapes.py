"""Bind poses for the 96 new creatures on the ocean circuit, in centimetres.

The mesh export, contact sheets and actor definitions use the same joint measurements.
Right halves use Blender -Y. The puppet flips them around Y to form the other side.
Run with plain Python to print/check the export inventory, or --stage to emit generated
parts of the runtime registry into Saved/Gatekeepers before integrating the new cast.
"""
from pathlib import Path
import argparse
from typing import NamedTuple

BASE = Path(__file__).resolve().parents[2]
SAVED = BASE / "Saved/Gatekeepers"
MANIFEST = Path(__file__).with_name("aurora_bestiary.txt")
GATES = [line.split(" | ") for line in MANIFEST.read_text(encoding="utf8").splitlines()
         if line and not line.startswith("#")]
assert len(GATES) == 48

# Actor, skeleton, sculpt motif, body, trim, mask, scale %, near and far combat distances.
# Ordering follows the immutable enum. A family determines the joints. The motif
# determines the creature's face, jewellery, surface cuts and the tools it holds.
BLUEPRINTS = """BaleenMonarch whale baleen Starstone Bone Brass 106 284 538
VerdigrisLord snail coin Kelp Rust Teal 106 238 505
SkiffOfMirrors skiff mirror Starstone Glass Steel 98 316 718
PottersBull beast bull Shell Cinder Steel 109 124 380
ScarletSleeper flower poppy Coral Cloth Moss 103 360 744
NorthDuelist knight compass Steel Brass Starstone 98 154 449
DustCantor moth bell Fur Linen Brass 97 352 671
MotherTallow jelly wax Linen Amber Shell 104 317 583
HookMarshal giant crane Rust Wood Steel 107 193 464
DynamoRay ray electric Ink Teal Steel 109 230 592
ReedBaron frog lotus Moss Kelp Brass 108 187 441
NoonJackal beast jackal Basalt Brass Amber 98 130 427
FoamSculptor statue foam Shell Glass Ice 98 309 641
BasaltAlbatross bird basalt Basalt Glow Bone 104 336 774
SulfurWyrm snake sulfur Cinder Rust Amber 104 158 429
ScrewPine tree spiral Wood Kelp Moss 106 278 547
RubyBehemoth turtle ruby Coral Steel Crystal 112 163 419
FoldedAdmiral bird origami Paper Ink Rust 103 336 701
JarBearer giant jars Silt Shell Brass 105 268 589
ReefSmith giant anvil Steel Coral Cinder 103 118 446
IronHarpoon skiff harpoon Wood Rust Steel 100 287 698
LaceWeaver spider lace Linen Brass Glass 96 338 689
SpineColossus urchin spine Starstone Teal Bone 112 287 546
FossilQueen wasp amber Rust Amber Shell 112 311 664
FossilRam beast ram Shell Bone Brass 99 142 420
UmbraOracle celestial eclipse Ink Crystal Starstone 99 346 694
CinderIsle turtle pumice Basalt Cinder Wood 106 236 493
IndigoSpinner spider dye Ink Crystal Brass 105 332 660
BladeHeron bird blade Steel Kelp Shell 99 193 479
FloeBreaker skiff icebreaker Steel Ice Rust 105 158 518
SpiralSinger snail conch Shell Coral Glass 107 329 715
SawtoothKing shark saw Slate Steel Bone 109 148 443
CageMother oyster cage Rust Shell Glass 103 308 535
LightningStag beast antler Steel Glow Crystal 98 240 570
EmeraldMeteor celestial comet Basalt Teal Glass 100 292 656
WorldChain leviathan anchor Ink Rust Steel 116 228 505
SootHound beast soot Cinder Rust Steel 101 116 379
ThornBride flower bride Moss Cloth Bone 105 273 593
OssifiedWhaler skiff grave Bone Starstone Cloth 104 308 682
WardenOfGlass statue prism Glass Steel Glow 103 302 604
Sailmaker moth canvas Cloth Linen Wood 109 273 667
DrownedHeir knight heir Ice Glass Brass 106 176 477
BoneNavigator jelly sextant Bone Ice Starstone 112 351 678
WestViper snake viper Starstone Crystal Steel 107 128 405
WhiteNarwhal whale narwhal Ice Bone Glow 100 176 485
StarCradle celestial egg Starstone Crystal Brass 97 361 725
PetalRonin knight katana Coral Basalt Linen 102 140 420
SunBelow seraph solar Brass Amber Shell 111 303 641
BonePilot fish pilot Bone Kelp Brass 39 216 423
PennySlug snail penny Silt Rust Teal 38 27 205
EchoSailor knight sailor Ink Glass Cloth 40 175 452
GlazeTick beetle glaze Cinder Shell Steel 34 18 173
DrowseBat bat dream Cloth Coral Ink 33 225 458
CompassSquire knight lodestone Brass Starstone Steel 39 21 222
HushMoth moth whisper Fur Linen Brass 34 282 501
WaxDrifter skiff votive Linen Wood Amber 34 260 540
ChainHauler giant winch Rust Steel Brass 38 29 281
BatteryFry fish battery Teal Steel Ink 33 247 422
LilyHopper frog lily Kelp Teal Moss 34 58 274
SunScarab beetle scarab Brass Amber Starstone 38 21 240
SoapJelly jelly soap Glass Glow Ice 35 267 578
CliffGull bird gull Shell Basalt Amber 34 228 456
VentImp imp vent Cinder Rust Bone 41 104 382
SpindleCrab crab spindle Moss Wood Kelp 36 25 219
GarnetBorer snake drill Coral Glass Steel 37 18 231
PaperSwift bird swift Paper Ink Teal 33 260 510
ChainPot spider pot Shell Steel Rust 37 19 192
CoralAnvil crab smith Coral Cinder Brass 40 12 223
NetRunner skiff net Wood Linen Steel 38 224 453
SailKite bat kite Linen Glass Wood 37 234 463
BarbCreeper urchin barb Ink Bone Teal 35 44 264
ResinWasp wasp resin Rust Amber Starstone 35 270 536
ChalkCrawler beetle chalk Shell Silt Bone 36 23 224
ShadowFry fish shadow Starstone Ink Crystal 33 261 452
RaftLouse beetle raft Basalt Rust Cinder 39 33 256
DyeLeech snake leech Ink Crystal Teal 36 49 278
SedgeMantis mantis sedge Kelp Steel Moss 41 10 218
IceOtter beast otter Fur Ice Cloth 35 81 288
TrumpetSnail snail trumpet Shell Brass Coral 39 252 522
RazorFin shark razor Slate Bone Steel 36 47 245
OysterKnight knight oyster Steel Shell Rust 40 22 233
RodKnight knight rod Ice Steel Teal 39 50 266
MeteorWisp celestial meteor Teal Basalt Glow 32 264 464
AnchorKeeper giant ward Steel Rust Starstone 40 27 234
AshProwler beast pup Cinder Basalt Rust 35 49 236
RotBud flower bud Kelp Coral Moss 36 215 463
GraveDiver knight diver Bone Ink Cloth 38 193 390
PrismJailer knight jailer Glass Brass Steel 38 238 451
CordWasp wasp cord Cloth Brass Linen 33 247 464
FrostPage imp page Ice Brass Shell 41 243 505
BluePilot fish blue Ice Glow Starstone 34 263 482
RibbonAdder snake ribbon Crystal Ink Glass 35 50 260
SpearFry fish ivory Bone Ice Steel 36 39 277
OrbitWisp celestial orbit Brass Starstone Amber 33 274 518
StoneDueller knight dueller Basalt Coral Shell 39 22 216
AnchorSeraph seraph dawn Shell Brass Glow 35 274 531"""

class Design(NamedTuple):
    actor: str
    family: str
    motif: str
    body: str
    trim: str
    mask: str
    scale: int
    near: int
    far: int

    @property
    def large(self):
        return self.scale > 70

    @property
    def glow(self):
        return "Teal" if self.trim in ("Rust","Crystal","Glass","Ice","Kelp","Basalt","Teal","Ink","Glow") or self.body in ("Starstone","Steel","Silt","Ice","Kelp") else "Amber"


def cast():
    out=[]
    for row in BLUEPRINTS.splitlines():
        r=row.split()
        out.append(Design(*r[:6], *map(int, r[6:])))
    assert [d.actor for d in out] == [row[1] for row in GATES]+[row[5] for row in GATES]
    assert len(set(d.motif for d in out)) == len(out)
    return out

class Joint(NamedTuple):
    name: str
    size: tuple
    material: str
    at: tuple = (0,0,0)
    seat: tuple = (0,0,0)
    pair: bool = False
    pitch: float = 0

    def mesh(self,d):
        return "SM_GK_Sea"+d.actor+self.name

def rig(d):
    """Measurements for the full-size skeleton. Resized together for each monster."""
    b,t,m=d.body,d.trim,d.mask
    f=d.family
    j=[]
    def add(*args): j.append(Joint(*args))
    # Body centre, gait, how many legs are attached. Wing beats are Hz and degrees.
    gait,legs,hz,amp="Float",0,5,19
    if f in ("whale","fish","shark","ray"):
        height=153 if f!="fish" else 125
        hz,amp=2.3,26
        add("Body",(291,164,143) if f!="ray" else (239,186,111),b)
        add("Head",(207,167,128) if f=="whale" else (153,145,110),m,(142,0,11))
        if f=="ray":
            add("Wing",(195,200,53),t,(0,59,9),(-17,86,0),True)
            add("Tail",(257,67,68),m,(-91,0,-12),(-103,0,0))
        else:
            add("Tail",(209,163,88) if f=="whale" else (187,63,156),t,(-119,0,7),(-80,0,2))
            add("Fin",(151,91,49),b,(15,61,-13),(-32,35,-11),True)
            if f=="shark" or d.motif=="baleen":
                add("Jaw",(147,133,61),t,(78,0,-28),(64,0,-12))
        if d.motif=="narwhal": add("Spine",(214,34,34),"Bone",(157,0,20),(102,0,7))
    elif f=="snail":
        height=91
        add("Body",(293,153,137),b)
        add("Head",(117,112,115),m,(122,0,36))
        add("Spine",(233,169,222),t,(-38,0,117))
        add("Feeler",(70,29,129),m,(119,31,74),(26,8,56),True)
        if d.motif=="conch": add("Fin",(105,128,55),b,(8,49,-16),(-8,56,8),True)
    elif f=="skiff":
        height=130
        add("Body",(331,185,151),b)
        add("Head",(132,133,132),m,(103,0,78))
        add("Arm",(195,52,130),m,(18,70,27),(0,54,-28),True)
        add("Spine",(105,203,198),t,(-32,0,52),(-8,0,74))
        if d.large: add("Hang",(77,62,117),t,(-96,53,-23),(0,5,-25),True)
    elif f in ("beast","turtle","frog"):
        gait,legs,height=("Hop",4,124) if f=="frog" else ("Crawl",4,151)
        add("Body",(250,210,147) if f=="frog" else (293,203 if f=="turtle" else 166,170),b)
        add("Head",(185,185,131) if f=="frog" else (172,157,157),m,(133,0,42 if f=="beast" else 23))
        if f!="frog": add("Tail",(145,73,77),t,(-118,0,7),(-52,0,8))
        if f=="turtle": add("Spine",(258,241,141),t,(-15,0,87))
        elif f=="frog": add("Hang",(89,119,91),t,(133,0,-26),(21,0,4))
        elif d.motif in ("bull","ram","antler","jackal"):
            add("Feeler",(141,118,168),t,(131,47,83),(-29,39,51),True)
        elif d.motif in ("soot","pup"): add("Spine",(170,123,74),m,(-18,0,84))
    elif f in ("knight","giant","statue","imp","mantis"):
        gait,legs,height=("Walk",2,214) if f!="imp" else ("Hop",2,153)
        add("Body",(213,231,223) if f=="giant" else (159,180,199),b)
        add("Head",(157,151,146),m,(25,0,121))
        if f=="giant":
            add("Arm",(165,98,206),t,(8,97,43),(35,27,-63),True)
            add("Spine",(132,181,152),m,(-68,0,82),(-22,0,34))
        elif f=="statue":
            add("Arm",(140,82,186),m,(0,75,41),(38,31,-57),True)
            add("Spin1",(269,269,49),t,(-11,0,191))
        elif f=="mantis":
            add("Pincer",(193,71,123),t,(18,62,31),(71,32,8),True)
            add("Fin",(169,65,77),m,(-26,49,32),(-46,22,-14),True)
        else:
            add("Arm",(198,57,175),t,(0,78,35),(68,25,-45),True)
            if d.large or f=="imp": add("Fin",(135,99,165),b,(-47,38,28),(-41,19,-52),True)
            if d.motif=="compass": add("Spin1",(155,155,41),t,(-41,0,114))
    elif f in ("moth","bird","wasp","bat","seraph"):
        height=204 if f=="seraph" else 170
        hz,amp={"moth":(9,32),"wasp":(14,27),"bird":(4,29),"bat":(7,36),"seraph":(3.2,22)}[f]
        add("Body",(242,147,139) if f!="seraph" else (164,166,216),b)
        add("Head",(149,140,144),m,(113,0,49) if f!="seraph" else (42,0,109))
        add("Wing",(170,215,64),t,(-5,55,28),(-24,91,2),True)
        if f=="bird" and d.large: add("WingTip",(137,141,43),b,(-45,181,7),(-37,51,6),True)
        if f=="seraph":
            add("Fin",(147,160,72),m,(-12,62,-35),(-26,57,-30),True)
            add("Spin1",(241,241,55),b,(0,0,188))
        else:
            add("Tail",(165,124,74),b,(-99,0,-7),(-58,0,-5))
            if f in ("moth","wasp"): add("Feeler",(81,44,98),m,(107,36,87),(-17,18,35),True)
    elif f in ("flower","tree","jelly"):
        height=215 if f!="tree" else 179
        if f=="tree": gait,legs="Crawl",6
        add("Body",(188,179,276) if f=="tree" else (201,201,186),b)
        add("Head",(201,199,157),m,(31,0,95))
        if f=="jelly":
            add("Hang",(108,105,194),t,(32,55,-38),(8,7,-65),True)
            add("HangBack",(88,77,162),m,(-59,48,-40),(-18,3,-60),True)
        else:
            add("Arm",(125,89,212),m,(11,75,15),(35,38,9),True)
            add("Fin",(144,124,98),t,(-52,51,11),(-19,25,-6),True)
        add("Spin1",(284,284,94),t,(-24,0,122))
    elif f=="snake":
        height=148
        add("Body",(239,163,164),b)
        add("Head",(182,138,131),m,(91,0,68))
        add("Jaw",(143,124,67),t,(97,0,29),(41,0,-15))
        add("Tail",(253,148,141),b,(-88,0,-18),(-110,0,-10))
        if d.large: add("Fin",(121,78,148),t,(68,52,43),(-28,31,14),True)
    elif f in ("spider","beetle","crab","urchin","oyster"):
        gait,legs,height="Crawl",8 if f=="spider" else 6,119
        add("Body",(221,213,151) if f!="urchin" else (226,226,197),b)
        add("Head",(119,137,118),m,(106,0,8))
        if f in ("crab","spider","oyster"):
            add("Pincer",(163,97,91),t,(66,68,1),(53,37,-2),True)
        if f=="oyster":
            add("Spine",(226,219,176),m,(-11,0,73))
        elif f=="urchin": add("Spin1",(292,292,152),t,(0,0,42))
        elif f=="spider":
            add("Spine",(154,154,168),b,(-68,0,51))
            if d.large: add("Spin1",(181,181,64),t,(-77,0,115))
        elif f=="beetle": add("Fin",(173,77,63),t,(-23,47,51),(-8,19,4),True)
    elif f in ("celestial","leviathan"):
        height=189
        add("Body",(225,225,219),b)
        add("Head",(160,160,159),m,(63,0,57))
        add("Spin1",(308,308,73),t,(-20,0,58))
        if f=="leviathan":
            add("Arm",(160,117,198),m,(12,85,39),(52,38,-70),True)
            add("Hang",(73,87,181),t,(0,68,-43),(8,8,-45),True)
        elif d.large:
            add("Spin2",(257,257,55),m,(-34,0,-48),(0,0,0),False,25)
            add("Tail",(151,116,147),b,(-74,0,0),(-61,0,14))
    else: raise ValueError(f)
    # Vary the starting angles by body size. The same skeletal pivot is used for every pose.
    return j,gait,legs,height,hz,amp

# Runtime bind poses and mesh registry. Each joint also has a fitted fallback in case
# a component is loading. The fallback is not used for the normal rendered cast.
PROXY = {
    "Body":("SM_MeridianCore",(160,160,160)), "Head":("SM_OwlHead",(45.9,51.8,45.4)),
    "Wing":("SM_OwlWing",(59.5,100.8,14.2)), "WingTip":("SM_OwlTip",(56.5,86,12)),
    "Tail":("SM_EelTail",(64,9,34)), "Spin1":("SM_MeridianRingInner",(280,280,20)),
    "Spin2":("SM_MeridianRingOuter",(332,332,22))
}

# Nominal museum prop dimensions. Most are hand-size, set with the flat side facing -Y.
PROPS = """Bone 40 31 34
Rust 31 12 35
Steel 23 14 50
Shell 28 16 41
Coral 27 26 43
Steel 17 16 53
Fur 22 14 44
Brass 41 17 39
Rust 31 16 46
Teal 38 23 31
Kelp 29 24 33
Brass 22 14 43
Shell 18 15 49
Basalt 28 16 46
Amber 28 24 39
Wood 26 26 41
Coral 22 16 42
Paper 32 23 41
Shell 29 28 42
Glass 41 27 31
Steel 27 19 46
Linen 22 18 42
Bone 25 24 46
Amber 33 15 42
Bone 29 20 42
Crystal 35 16 36
Basalt 31 29 34
Starstone 24 21 42
Steel 21 14 51
Ice 34 25 35
Shell 34 30 37
Bone 40 30 33
Rust 26 17 36
Steel 28 22 47
Teal 24 21 45
Steel 28 13 46
Rust 37 32 20
Cloth 35 26 39
Bone 18 14 44
Glass 33 15 39
Steel 19 14 49
Ice 38 30 30
Bone 39 15 37
Crystal 24 13 48
Bone 22 18 51
Crystal 29 26 36
Basalt 20 11 53
Brass 40 18 43"""

def props():
    for row,values in zip(GATES, PROPS.splitlines(), strict=True):
        main,*sizes=values.split()
        yield row[4],main,tuple(map(int,sizes))

def meshes():
    for d in cast():
        for joint in rig(d)[0]:
            yield joint.mesh(d),tuple(round(x*d.scale*.01) for x in joint.size),"Centre",joint.material
    for name,main,size in props():
        yield "SM_GK_Token"+name,size,"Base",main

def mesh_registry():
    lines = ["// Bind poses and trophies of the ocean circuit. See Tools/blender/aurora_shapes.py."]
    for mesh,size,pivot,mat in meshes():
        lines.append(f"GLOAM_MESH({mesh}, {size[0]}, {size[1]}, {size[2]}, {pivot}, Ball, {mat}, Off)")
    return "\n".join(lines)+"\n"

def class_declarations():
    lines=['// Ocean-circuit enemies. Each class owns its bind pose. Combat controllers are shared.',
           '#pragma once', '', '#include "GloamGateActors.h"', '#include "GloamSeaActors.generated.h"']
    for d in cast():
        parent="AGloamGateBoss" if d.large else "AGloamOuterFoe"
        lines += ["", "UCLASS()", "class AGloam"+d.actor+" : public "+parent,
                  "{", "\tGENERATED_BODY()", "protected:", "\tvirtual void BuildBody() override;", "};"]
    return "\n".join(lines)+"\n"

def bind_poses():
    lines=["// Bind poses generated by Tools/blender/aurora_shapes.py. A named part is an animated joint."]
    for d in cast():
        joints,gait,legs,height,hz,amp=rig(d)
        scale=d.scale*.01
        def vec(v,correction=(0,0,0)):
            return "FVector("+", ".join(str(round(x*scale)+adjust) for x,adjust in zip(v,correction))+")"
        length=round((194 if gait=="Walk" else 153 if gait=="Crawl" else 178)*scale)
        arm=.56 if d.family in ("giant","knight","imp","mantis","statue") else .31
        lines+=["", "void AGloam"+d.actor+"::BuildBody()", "{",
                f"\tNearLimit = {d.near}.f;",f"\tFarLimit = {d.far}.f;",
                f"\tconst GloamGateBodyLocal::FRig Body(*Puppet, EGloamGait::{gait}, {length}.f, Row.Speed, {round(height*scale)}.f, {arm:.2f}f, {hz:.1f}f, {amp:.1f}f);"]
        for joint in joints:
            old,size=PROXY.get(joint.name,("SM_HeronHead",(64,24,28)))
            ratio=", ".join(f"{round(length*scale)/base:.3f}" for length,base in zip(joint.size,size))
            pair="true" if joint.pair else "false"
            # The vessel's blade and mast must meet the hull even for
            # designs with narrow sides. Offsets measured on finished FBXs.
            at=seat=(0,0,0)
            if joint.name=="Arm":
                # Moving both pivot and seat retains the weapon's reach
                # during its attack as well as contact in the rest pose.
                at,seat={
                    "SkiffOfMirrors":((0,-6,0),(0,-26,0)),
                    "IronHarpoon":((-9,17,-22),(9,-51,22)),
                    "FloeBreaker":((0,0,0),(0,-30,0)),
                    "OssifiedWhaler":((-9,17,-22),(9,-59,22)),
                    "PetalRonin":((-9,-39,-42),(9,5,42)),
                    "ScrewPine":((0,-6,0),(0,0,0)),
                }.get(d.actor,(at,seat))
            if joint.name=="Spine" and d.actor in ("IronHarpoon","OssifiedWhaler"): at=(0,0,-18)
            extras="" if joint.name=="Body" else f", {vec(joint.at,at)}, {vec(joint.seat,seat)}, {pair}"
            if joint.pitch: extras+=f", {joint.pitch}.f"
            lines.append(f'\tBody.Part(TEXT("{joint.name}"), TEXT("{joint.mesh(d)}"), TEXT("{old}"), FVector({ratio}){extras});')
        if legs:
            if legs==2:
                upper,top,lower,bottom=("EngineThigh",142.4,"EngineShin",160.3) if d.large else ("UsherThigh",46,"UsherShin",46)
                hip,spread,width=height*.76,19,39 if d.family!="giant" else 60
            elif legs==4:
                upper,top,lower,bottom="BoarThigh",43.9,"BoarShank",40.8
                hip,spread,width=height*.82,91,57
            else:
                upper,top,lower,bottom=("NacreThigh",96,"NacreShin",124) if d.large else ("CrabThigh",42,"CrabShin",54)
                hip,spread,width=height*.84,67,66
            if d.actor=="ScrewPine": spread=width=50/scale
            lines.append(f'\tBody.Legs({legs}, {round(spread*scale)}.f, {round(width*scale)}.f, {round(hip*scale)}.f, TEXT("SM_{upper}"), {top:.1f}f, TEXT("SM_{lower}"), {bottom:.1f}f);')
        lines.append("}")
    return "\n".join(lines)+"\n"

def generate(dest):
    (dest/"Foes").mkdir(parents=True,exist_ok=True)
    for path,body in [("GloamMeshListSeaKeepers.inl",mesh_registry()),
                      ("Foes/GloamSeaActors.h",class_declarations()),
                      ("Foes/GloamSeaBodies.inl",bind_poses())]:
        (dest/path).write_bytes(body.encode("utf8"))

if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("--stage", action="store_true",help="write the generated tables in Saved/Gatekeepers")
    parser.add_argument("--apply", action="store_true",help="refresh only the three generated source files")
    args=parser.parse_args()
    rows=list(meshes())
    from kit_mats import MATS
    assert all(r[-1] in MATS for r in rows)
    assert len(set(r[0] for r in rows))==len(rows)
    print(f"{len(cast())} actors, {sum(row[2]=='Centre' for row in rows)} body parts, {sum(row[2]=='Base' for row in rows)} trophies")
    if args.stage: generate(SAVED)
    if args.apply: generate(BASE/"Source/Gloamdelve")
