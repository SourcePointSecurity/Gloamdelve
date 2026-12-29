"""Audit the 60 equipped heroes, independent of a running Unreal editor.

python Tools/aurora_art_audit.py [--with-imports] [--with-spells]
python Tools/aurora_art_audit.py --inventory    # export and staging dimensions
Use --partial while Blender is still baking. Missing outputs are then counted
but only malformed or duplicate outputs fail the check. Pillow, when present,
also checks the transparent margins around weapons, headgear and boots.
"""
from pathlib import Path
from collections import Counter,defaultdict
import csv
import hashlib
import argparse
import json
import re
import sys
import shutil
from aurora_preview import ROOT, TOOLS, values

try:
    from PIL import Image
except ImportError:
    Image=None

ART=ROOT/"Art"
FBX=ART/"Bodies"
UI=ART/"Export"
ENGINE=ROOT/"Content"
PORTRAITS={"Class":(1152,1152),"Portrait":(1152,1152),"Figure":(1080,1692),"Action":(1152,1152)}
SPELL=(1152,1152)

def inventory():
    stage=ROOT/"Saved/aurora_previews"
    def size(path):
        if not path.is_file(): return "missing"
        with path.open("rb") as fh: h=fh.read(32)
        if not h.startswith(b"\x89PNG"): return "invalid"
        return str(int.from_bytes(h[16:20],"big"))+"x"+str(int.from_bytes(h[20:24],"big"))
    listed=values("HeroClass")
    spells=values("Spell")
    assert len(listed)==60 and len(spells)==len(listed)*8
    summary=defaultdict(Counter)
    output=ROOT/"Saved/aurora_art_inventory.csv"
    with output.open("w",newline="",encoding="utf-8") as target:
        out=csv.writer(target)
        out.writerow(["hero","art","name","expected","export","staged","UE_package_exists"])
        for i,name in enumerate(listed):
            files=[(group,name,dims)for group,dims in PORTRAITS.items()]
            files.extend(("Spell",key,SPELL)for key in spells[i*8:i*8+8])
            for group,key,dimensions in files:
                item=f"T_{group}_{key}"
                expected="x".join(str(v)for v in dimensions)
                live=size(UI/(item+".png"))
                staged=size(stage/(item+".png")) if group!="Spell" else "-"
                present=(ENGINE/"Icons"/(item+".uasset")).is_file()
                out.writerow([name,group,item,expected,live,staged,int(present)])
                counts=summary[group]
                counts["total"]+=1
                counts["HD exports"]+=live==expected
                counts["HD staged"]+=staged==expected
                counts["UE packages"]+=present
                counts["missing exports"]+=live=="missing"
    for kind,row in summary.items(): print(kind,dict(row))
    print("Wrote",output)

def ue_tag(value):
    """UE stores display spellings in AssetRegistry and enum spellings in its Python API."""
    return value.replace("_","").casefold() if isinstance(value,str) else value

def registry(path,spells):
    """Read UE's saved metadata independently of the PNGs on disk."""
    rows=json.loads(path.read_text(encoding="utf-8-sig"))
    actors=values("HeroClass")
    expected={kind:(actors,size) for kind,size in PORTRAITS.items()}
    if spells:expected["Spell"]=(values("Spell"),SPELL)
    errors=[]
    for kind,(names,(width,height)) in expected.items():
        counts=Counter()
        for name in names:
            key=f"/Game/Icons/T_{kind}_{name}"
            if key not in rows:
                counts["missing"]+=1
                errors.append(key+" missing")
                continue
            row=rows[key]
            want={"width":width,"height":height,"CompressionSettings":"TC_BC7","LODGroup":"TEXTUREGROUP_UI",
                  "MipGenSettings":"TMGS_SimpleAverage","Filter":"TF_Trilinear","NeverStream":"True"}
            diff=[field for field,value in want.items() if ue_tag(row.get(field))!=ue_tag(value)]
            if 0<int(row.get("MaxTextureSize",0))<max(width,height):
                diff.append("MaxTextureSize")
            if diff:
                counts.update(diff)
                errors.append(key+" "+", ".join(diff))
            else: counts["passed"]+=1
        print(kind,dict(counts))
    if errors:
        for error in errors[:8]:print(error)
        print(len(errors),"textures need attention.")
        return 1
    print("Dimensions, per-asset caps, compression, filters, mipmaps and UI group passed.")
    return 0

def starters():
    names=["Lampstaff","ClapperMaul","ReelBow","WickKnives","WindingKey",
           "SaltCrook","AnvilHammer","BriarBow","ArcKnives","MourningStaff"]
    for file in ["vigil_roster.txt","aurora_roster.txt"]:
        names.extend(row.split("|")[2] for row in (TOOLS/"blender"/file).read_text(encoding="utf-8-sig").splitlines() if row)
    return names

def original_gestures(source):
    """Read the five native kits, including the moving and combo alternatives."""
    def cpp(name):
        return (source/("Gloam"+name+".cpp")).read_text(encoding="utf-8-sig")
    def acts(row): return tuple(re.findall(r"EGloamAct::(\w+)",row))
    rows={}
    wizard=cpp("SpellCaster").split("FGesture Gesture(",1)[1].split("\n\t}",1)[0]
    for spell,line in re.findall(r"case EGloamSpell::(\w+):\s*return ([^;]+);",wizard):
        rows[spell]=acts(line)
    # Little Orrery uses Gesture's final default, after explicit spell timing.
    if "case EGloamSpell::LittleOrrery: CastOrrery();" in cpp("SpellCaster"):
        rows.setdefault("LittleOrrery",acts(wizard.split("default:",1)[1]))
    for file in ("HarrierKit","WickKit","WrightKit"):
        text=cpp(file)
        for spell,line in re.findall(r"case EGloamSpell::(\w+):\s*return (\{[^;]+EGloamAct::\w+[^;]*\});",text):
            rows[spell]=acts(line)
        if file=="WickKit" and re.search(r"case EGloamSpell::WickCut:(?:(?!\bcase\b).)*?CutTiming\(",text,re.S):
            rows["WickCut"]=acts(text.split("FTiming CutTiming(",1)[1].split("\n\t}",1)[0])
    warden=cpp("WardenKit")
    body=warden.split("switch (Spell)",1)[-1]
    for spell,part in re.findall(r"case EGloamSpell::(\w+):([\s\S]*?)(?=\n\tcase |\n\tdefault:|\n\t})",body):
        pose=re.search(r"\bPose\(([^;]+);",part)
        if not pose: continue
        options=acts(pose[1])
        if spell=="MaulSwing" and "SwingA" in options:
            # The fresh combo starts at zero. The charged finisher is tested first.
            options=("SwingA",*(op for op in options if op!="SwingA"))
        rows[spell]=options
    if re.search(r"case EGloamSpell::BrassGuard:\s*Guard\(",warden):
        rows["BrassGuard"]=acts(warden.split("void UGloamWardenKit::Guard(",1)[1].split("\n}",1)[0])
    return rows

class Audit:
    def __init__(self):
        self.faults=[]
        self.pending=Counter()
        self.found=Counter()
        self.hashes=defaultdict(dict)

    def check(self,test,why):
        if not test: self.faults.append(why)

    def file(self,path,key,minimum=128,distinct=False):
        if not path.is_file():
            self.pending[key]+=1
            return False
        self.found[key]+=1
        self.check(path.stat().st_size>=minimum,f"{path.name} below {minimum} bytes")
        if distinct:
            sig=hashlib.sha256(path.read_bytes()).hexdigest()
            groups=self.hashes[key]
            self.check(sig not in groups,f"{path.name} duplicates {groups.get(sig)}")
            groups[sig]=path.name
        return True

    def png(self,path,key,dimensions,transparent=False,margin=False):
        if not self.file(path,key,4096,True): return
        with path.open("rb") as image:
            h=image.read(32)
            image.seek(-12,2)
            self.check(h.startswith(b"\x89PNG") and b"IEND" in image.read(),path.name+" PNG is incomplete")
        dims=int.from_bytes(h[16:20],"big"),int.from_bytes(h[20:24],"big")
        self.check(dims==dimensions,f"{path.name} is {dims} instead of {dimensions}")
        if not transparent: return
        self.check(h[25]==6,path.name+" needs RGBA")
        if Image is None: return
        with Image.open(path) as picture:
            if "A" not in picture.getbands(): return
            alpha=picture.getchannel("A")
            self.check(alpha.getextrema()==(0,255),path.name+" missing opaque or clear area")
            box=alpha.getbbox()
            if box:
                x,y,u,v=box
                self.check((u-x)*(v-y)>dims[0]*dims[1]*.13,path.name+" occupies too little of frame")
                if margin: self.check(x>1 and y>1 and u<dims[0]-1 and v<dims[1]-1,f"{path.name} reaches an image edge {box}")
            else: self.faults.append(path.name+" entirely empty")

    def bindings(self):
        # The original five classes dispatch their spells through dedicated
        # C++ kits. The other 55 share a gesture table in spell-enum order.
        source=ROOT/"Source/Gloamdelve/Hero"
        table=(source/"GloamVigilKit.cpp").read_text(encoding="utf-8-sig")+"\n"+(source/"GloamReachGestures.inl").read_text(encoding="utf-8-sig")
        entries=re.findall(r"\{\s*EGloamSpell::(\w+),\s*EGloamAct::(\w+),\s*EGloamCue::(\w+),\s*EGloamMote::(\w+),",table)
        spells=values("Spell")
        heroes=values("HeroClass")
        self.check([e[0] for e in entries]==spells[40:],"Gesture sequence differs from spell enumeration")
        gestures={spell:(action,) for spell,action,cue,mote in entries}
        native=original_gestures(source)
        self.check(set(native)==set(spells[:40]),"Unexpected native kit spells "+str(set(native)^set(spells[:40])))
        gestures.update(native)
        self.check(all("None" not in row[1:] for row in entries),"Missing combat action, sound or effect")
        common=set(re.findall(r'EHold::(\w+),\s*EDo::(\w+),\s*TEXT\("',(source/"GloamBodyAnim.cpp").read_text(encoding="utf-8-sig")))
        profiles=defaultdict(list)
        holds={}
        for file in ("GloamVigilMotion.inl","GloamAuroraMotion.inl"):
            cpp=(source/file).read_text(encoding="utf-8-sig")
            for grip,action,hero,caption in re.findall(r'EHold::(\w+),\s*EDo::(\w+),\s*TEXT\("A_Vigil_(\w+?)_(\w+)"\)',cpp):
                self.check(action==caption,hero+" clip name disagrees with the animation event")
                self.check(holds.get(hero,grip)==grip,hero+" conflicting weapon grips")
                profiles[hero].append(action)
                holds[hero]=grip
        self.check(set(profiles)==set(heroes),"Some heroes have no personal gesture pack")
        routes=Counter()
        for i,hero in enumerate(heroes):
            hand=("Staff","Maul","Bow","Knives","Tool")[i%5] if hero!="Gravebinder" else "Staff"
            self.check(holds.get(hero)==hand,hero+" animation does not fit the starter")
            notes=profiles[hero]
            if len(notes)!=3:
                self.faults.append(hero+" expected three personal attacks")
                continue
            rows=[gestures.get(s,()) for s in spells[i*8:i*8+8]]
            self.check(set(notes)<=set(a for row in rows for a in row),hero+" has an unreachable personal gesture")
            for name,options in zip(spells[i*8:i*8+8],rows):
                self.check(bool(options),name+" has no combat gesture")
                for act in options:
                    if act in notes: routes["personal"]+=1
                    elif (hand,act) in common: routes["weapon"]+=1
                    elif ("Count",act) in common: routes["shared"]+=1
                    else: self.faults.append(f"No animation for {hero}, {name}, {act}")
            self.check(bool(rows[0]) and notes[0]==rows[0][0],hero+" basic attack differs from preview")
        print(len(gestures),"skills,",sum(routes.values()),"gesture routes including combos and walking casts",dict(routes))

    def run(self,imports,spells=False):
        self.bindings()
        heroes=values("HeroClass")
        weapons=starters()
        assert len(heroes)==len(weapons)==60
        slots=json.loads((FBX/"slots.json").read_text(encoding="utf-8-sig"))
        valid={"Cloth","Leather","Brass","Steel","Amber","Teal","Skin","Fur","Bone"}
        for i,(hero,weapon) in enumerate(zip(heroes,weapons)):
            actor="SK_"+hero
            if self.file(FBX/(actor+".fbx"),"characters",400000,True):
                self.check(actor in slots and set(slots[actor])<=valid,hero+" missing material slots")
            for kind in ["C","N"]:
                self.png(FBX/f"T_{hero}_{kind}.png",kind+" maps",(2048,2048))
            self.file(UI/f"SM_Held{weapon}.fbx","starter weapons",512)
            for art,size in PORTRAITS.items():
                item=f"T_{art}_{hero}"
                self.png(UI/(item+".png"),art,size,True,art!="Portrait")
                if imports: self.file(ENGINE/"Icons"/(item+".uasset"),"UE character art")
            if imports:
                self.file(ENGINE/"Bodies"/(actor+".uasset"),"UE bodies")
                for channel in ("C","N"):
                    self.file(ENGINE/"Bodies"/f"T_{hero}_{channel}.uasset","UE body maps")
                for slot in slots.get(actor,[]):
                    self.file(ENGINE/"Bodies"/f"MI_{hero}_{slot}.uasset","UE body materials")
                self.file(ENGINE/"Meshes"/f"SM_Held{weapon}.uasset","UE starter weapons")
        if imports or spells:
            for name in values("Spell"):
                if spells: self.png(UI/f"T_Spell_{name}.png","skill art",SPELL,True)
                if imports: self.file(ENGINE/"Icons"/f"T_Spell_{name}.uasset","UE skill icons")
        profiles=defaultdict(list)
        for group,source in (("vigil","GloamVigilMotion.inl"),("aurora","GloamAuroraMotion.inl")):
            manifest=(FBX/(group+"_clips.txt")).read_text().split()
            cpp=(ROOT/"Source/Gloamdelve/Hero"/source).read_text()
            self.check(re.findall(r'"(A_Vigil_\w+)"',cpp)==manifest,"Unreal names and FBX manifest disagree for "+group)
            for clip in manifest:
                _,_,actor,move=clip.split("_")
                profiles[actor].append(move)
                self.file(FBX/(clip+".fbx"),"animations",10240,True)
                if imports: self.file(ENGINE/"Bodies/Clips"/(clip+".uasset"),"UE clips")
            proof=ROOT/"Saved"/(group+"_motion_qa.csv")
            if proof.is_file():
                with proof.open() as source_file:
                    rows=list(csv.DictReader(source_file))
                self.check([r["clip"] for r in rows]==manifest,group+" motion proof out of date")
                for row in rows:
                    self.check(float(row["seam_cm"])<.2,row["clip"]+" does not return to ready pose")
                    self.check(float(row["grip_distance_cm"])>.09,row["clip"]+" is static")
        self.check(set(profiles)==set(heroes),"Hero list and animation profiles disagree")
        for actor,row in profiles.items():
            self.check(len(row)==len(set(row))==4 and "Stance" in row,actor+" missing personal attack or stance")
        print("Located",dict(self.found))
        if self.pending: print("Pending",dict(self.pending))
        if self.faults:
            print("Faults",len(self.faults))
            for text in self.faults[:20]: print(text)

def check_stage(heroes,publish,group='all',manifest_name=None):
    stage=ROOT/"Saved/aurora_previews"
    backup=ROOT/"Saved/aurora_original_art"
    audit=Audit()
    known=set(values("HeroClass"))
    assert heroes and set(heroes)<=known
    batch=[]
    for hero in heroes:
        for kind,size in PORTRAITS.items():
            if group=="base" and kind=="Action": continue
            if group=="actions" and kind!="Action": continue
            path=stage/f"T_{kind}_{hero}.png"
            audit.png(path,kind,size,True,kind!="Portrait")
            batch.append(path)
    print("Staged",dict(audit.found))
    if audit.pending: print("Missing",dict(audit.pending))
    for problem in audit.faults[:24]: print(problem)
    if audit.faults or audit.pending: return 1
    if publish:
        backup.mkdir(parents=True,exist_ok=True)
        for path in batch:
            dst=UI/path.name
            original=backup/path.name
            if dst.is_file() and not original.is_file(): shutil.copy2(dst,original)
            shutil.copy2(path,dst)
        manifest="aurora_studio_export" if group=="all" else "aurora_studio_"+group+"_export"
        (ROOT/"Saved"/((manifest_name or manifest)+".txt")).write_bytes("".join(p.stem+"\n" for p in batch).encode())
        print("Published",len(batch),"verified textures. Superseded art retained under",backup)
    return 0

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--partial",action="store_true")
    parser.add_argument("--with-imports",action="store_true")
    parser.add_argument("--with-spells",action="store_true",help="Also check every 1152 square spell PNG")
    parser.add_argument("--inventory",action="store_true",help="List live and staged dimensions with import presence in Saved")
    parser.add_argument("--bindings",action="store_true",help="Check starter weapon, pose and combat event routing only")
    parser.add_argument("--stage",nargs="*",help="Inspect one or more staged heroes, or all when omitted")
    parser.add_argument("--group",choices=("all","base","actions"),default="all",help="Staged textures to check")
    parser.add_argument("--publish",action="store_true",help="Copy verified staged PNGs to Art/Export, backing up prior files")
    parser.add_argument("--manifest",help="Write the staged subset list to a separate Saved/<name>.txt")
    parser.add_argument("--registry",type=Path,help="Check UE dimensions and texture flags, optionally --with-spells")
    args=parser.parse_args()
    if args.registry:sys.exit(registry(args.registry,args.with_spells))
    if args.inventory: sys.exit(inventory())
    if args.manifest and (not args.publish or not re.fullmatch("aurora_cast_[a-z_]+",args.manifest)):
        parser.error("Use --manifest aurora_cast_<name> with --stage --publish")
    if args.stage is not None: sys.exit(check_stage(args.stage or values("HeroClass"),args.publish,args.group,args.manifest))
    if args.publish: parser.error("Use --publish with --stage")
    audit=Audit()
    if args.bindings:
        audit.bindings()
        for why in audit.faults[:20]: print(why)
        sys.exit(int(bool(audit.faults)))
    audit.run(args.with_imports,args.with_spells)
    sys.exit(1 if audit.faults or (not args.partial and audit.pending) else 0)
