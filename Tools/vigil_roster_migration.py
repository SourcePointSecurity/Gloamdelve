"""Exercise a full 15-slot import with real same-name legacy heroes.

Use --generate to make 15 independent heroes in the original 1.0 program,
then --release with the absolute Windows 2.0 game folder. All paths for
profiles are fixed under Saved/VigilMigration. No local player data is read.

    python -B Tools/vigil_roster_migration.py Full1 --generate
    python -B Tools/vigil_roster_migration.py Full1 --release "D:/Gloamdelve Releases/Gloamdelve 2.0"
"""

from pathlib import Path
import argparse
from hashlib import sha256
import json
import re
import shutil
import struct
import zlib
import vigil_migration as vm

TOTAL=15


def roster(folder):
    return [folder/f"legacy_{n+1:02d}" for n in range(TOTAL)]


def record(profile):
    guid=vm.check_book(profile)
    vm.need("DONE 0 bad" in (profile/"check_1.txt").read_text(encoding="utf-8-sig"), "Interrupted legacy fixture")
    return vm.profile_state(profile,guid,legacy=True)


def generate(folder):
    old=vm.program(old=True)
    folder.mkdir(exist_ok=False)
    results=[]
    for n,profile in enumerate(roster(folder)):
        vm.fresh(profile)
        elapsed=vm.launch(old,profile,1,False,None)
        row=record(profile)
        results.append(row)
        vm.need(len({r["id"] for r in results})==len(results),"Duplicate legacy hero")
        print("PASS",n+1,"/",TOTAL,"synthetic 1.0 heroes saved",elapsed,"seconds",flush=True)
    (folder/"first.json").write_text(json.dumps(results,indent=2),encoding="utf8")


def slots(profile):
    file=vm.files(profile)/"HeroSlots.order"
    if not file.is_file():
        # 1.0 never wrote an order. Until creation or deletion, Arrange
        # places live IDs in GUID order. A separate UI run checks a real
        # controller selection against this expectation.
        return sorted(p.stem[5:] for p in vm.files(profile).glob("Hero_*.sav")
                      if re.fullmatch(r"Hero_[A-F0-9]{32}",p.stem))
    raw=file.read_bytes()
    vm.need(len(raw)==248 and raw[:4]==b"SLT1","No slot map")
    vm.need(zlib.crc32(raw[:-4])==struct.unpack_from("<I",raw,244)[0],"Invalid slot map CRC")
    return ["".join(f"{w:08X}" for w in struct.unpack_from("<4I",raw,4+16*n)) for n in range(TOTAL)]


def combine(folder, rows):
    # Only copy QA heroes produced by this run. Keep all original profiles.
    target=folder/"combined"
    vm.fresh(target,roster(folder)[0])
    for src,info in zip(roster(folder)[1:],rows[1:]):
        for suffix in ("","_bak"):
            name="Hero_"+info["id"]+suffix+".sav"
            srcfile=vm.files(src)/name
            dst=vm.files(target)/name
            vm.need(srcfile.resolve().is_relative_to(folder) and not dst.exists(), "Bad QA fixture")
            shutil.copy2(srcfile,dst)
    return target


def confirm(profile,legacy,ids,changed):
    order=slots(profile)
    vm.need(set(order)==set(ids) and len(set(ids))==TOTAL, "Hero missing after import")
    contents=vm.digest(profile)
    copies=profile/"Saved/Before_2_0"
    manifest=(copies/"SNAPSHOT.txt").read_text(encoding="utf-8-sig").splitlines()
    archived={p.name:sha256(p.read_bytes()).hexdigest() for p in (copies/"SaveGames").glob("*.sav")}
    vm.need(archived==legacy and set(legacy)<=set(manifest),"Incomplete 1.0 backup")
    actors={k for k in contents if re.fullmatch(r"Hero_[A-F0-9]{32}\.sav",k)}
    vm.need(actors=={"Hero_"+guid+".sav" for guid in ids},"Incomplete post-import roster")
    for guid in ids:
        for suffix in ("","_bak"):
            name="Hero_"+guid+suffix+".sav"
            raw=vm.contents(vm.files(profile)/name)
            if guid not in changed:
                vm.need(contents[name]==legacy[name],"Unselected hero changed "+name)
            elif not suffix:
                vm.need(b"Lampstaff" in raw.replace(b"\0",b""),"Weapon missing")
                vm.need({"LampDart","GlassLance","TidalRing","VoltTether","StillPool","LensWard"}<=vm.names(raw,"Spell"),"Bar missing")
    print("PASS",profile.name,len(order),"distinct hero IDs,",len(archived),"exact original files,",
          len(changed),"upgraded and recovered,",len(ids)-len(changed),"untouched",flush=True)
    return order


def upgrade(folder,release):
    new=vm.program(release=release)
    rows=json.loads((folder/"first.json").read_text(encoding="utf8"))
    vm.need(len(rows)==TOTAL and rows==[record(p) for p in roster(folder)],"Legacy fixtures changed")
    ids=[r["id"] for r in rows]
    source=combine(folder,rows)
    original=vm.digest(source)
    vm.need(len(original)>=TOTAL*2 and all(k.endswith(".sav") for k in original),"Bad synthetic directory")
    previous=source
    order=None
    changed=set()
    reports=[]
    for idx,number in enumerate([0,TOTAL-1,TOTAL//2,0]):
        current=folder/f"test_{idx+1:02d}"
        vm.fresh(current,previous)
        guid=(order or sorted(ids))[number]
        (current/"check_hero.txt").write_text(guid,encoding="utf8")
        before=vm.digest(previous)
        elapsed=vm.launch(new,current,2,False,None)
        vm.need(before==vm.digest(previous) and original==vm.digest(source),"Modified prior profile")
        changed.add(guid)
        seen=confirm(current,original,ids,changed)
        if order:vm.need(order==seen,"Reordered slots")
        order=seen
        previous=current
        reports.append({"profile":current.name,"seconds":elapsed,"id":guid,"slots":order})
        (folder/"imports.json").write_text(json.dumps(reports,indent=2),encoding="utf-8")
    vm.need(rows==[record(p) for p in roster(folder)],"Input changed")
    print("PASS 15 legacy IDs, stable roster, one preserved archive, same-name choices, recovery and relaunch")


def control(folder,game,tag,choices):
    """Choose a slot with simulated gamepad input on a separate 1.0 profile copy."""
    from vigil_slots import play
    from vigil_session import engine
    import PIL.Image as Image
    import PIL.ImageStat as ImageStat
    source=folder/"combined"
    vm.need(source.resolve()==source and (folder/"first.json").is_file(),"Generate and import first")
    rows=json.loads((folder/"first.json").read_text(encoding="utf8"))
    vm.need(rows==[record(p) for p in roster(folder)],"Old profiles changed")
    ids=sorted(r["id"] for r in rows)
    initial=vm.digest(source)
    vm.need(len(ids)==TOTAL and ids==slots(source),"Incomplete 1.0 roster")
    for n in choices:
        vm.need(1<=n<=TOTAL,"Invalid slot")
        current=folder/f"buttons_{tag}_{n:02d}"
        vm.fresh(current,source)
        steps=["wait 5","shot roster_title","tap Gamepad_DPad_Down","wait 0.45",
               "tap Gamepad_FaceButton_Bottom","wait 1.10","shot roster_first"]
        for p in range((n-1)//5):
            steps+=["tap Gamepad_RightShoulder","wait 0.65",f"shot roster_page{p+2}"]
        for j in range((n-1)%5):
            steps+=["tap Gamepad_DPad_Down","wait 0.27"]
        steps+=["wait 0.5","shot roster_chosen","tap Gamepad_FaceButton_Bottom","wait 0.6","shot roster_home",
                "tap Gamepad_FaceButton_Bottom","wait 7","report","shot roster_arrived","wait 0.6"]
        test=current/"roster_buttons.txt"
        test.write_text("\n".join(steps)+"\n",encoding="ascii")
        log=current/"roster.log"
        program=engine(game)
        vm.need(len(program)==1 and "shipping" not in program[0].lower(),"Supply a packaged Development game")
        play(current,program,test,log)
        text=log.read_text(encoding="utf8",errors="replace")
        vm.need(not re.search(r"Ensure condition failed|Error: |Assertion failed",text),"Check "+str(log))
        pics=current/"Saved/Tour"
        for shot in (line.split()[-1] for line in steps if line.startswith("shot ")):
            with Image.open(pics/(shot+".png")) as image:
                vm.need(image.size==(1920,1080) and ImageStat.Stat(image.convert("L")).stddev[0]>8,"Invalid "+shot)
        vm.need(initial==vm.digest(source),"Control test affected its source")
        guid=ids[n-1]
        changed={k for k,v in vm.digest(current).items() if k.startswith("Hero_") and not k.endswith("_bak.sav") and initial.get(k)!=v}
        vm.need(changed=={"Hero_"+guid+".sav"},f"Slot {n} changed {changed}, expected {guid}")
        confirm(current,initial,ids,{guid})
        print("PASS controller slot",n,"loaded only the expected legacy ID and saved the upgraded skill bar")


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("tag",type=vm.valid_tag)
    opt=cli.add_mutually_exclusive_group(required=True)
    opt.add_argument("--generate",action="store_true")
    opt.add_argument("--release",type=Path)
    opt.add_argument("--controls",type=Path,help="Test against a Development build after import")
    cli.add_argument("--label",type=vm.valid_tag,default="UI")
    cli.add_argument("--slots",type=int,nargs="+",default=[1,8,15])
    a=cli.parse_args()
    directory=vm.HERE/("roster_"+a.tag)
    vm.need(directory.resolve()==directory, "Unexpected profile root")
    if a.generate:
        vm.HERE.mkdir(exist_ok=True)
        generate(directory)
    elif a.controls:
        control(directory,a.controls,a.label,a.slots)
    else:
        upgrade(directory,a.release)
