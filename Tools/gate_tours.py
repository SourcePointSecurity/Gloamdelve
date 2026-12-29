"""Create or verify rendered encounter runs for all four groups and the museum.

python Tools/gate_tours.py --write
python Tools/gate_tours.py --log Saved/Sea1.log --group 1
python Tools/gate_tours.py --group museum --log Saved/VigilMuseum.log --shots Saved/QA_VigilMuseum/Saved/Tour
python Tools/gate_tours.py --group original --only Underbloom,MotherNacre --write
Pass --full when generating scripts to force the optional attacks after each stage.
Unreal launch uses a temporary hero, -GloamAuto=4 -GloamSeed=1234 and the tour.
"""
import argparse
from pathlib import Path
import re

TOOLS = Path(__file__).resolve().parent
MOODS = ["Armoured", "Lights", "Mirrored", "EarlyRage", "Summoning", "Smoulder", "Pairs", "Restless"]
ROSTER = [[x.strip() for x in line.split("|")] for line in
          (TOOLS / "blender/aurora_bestiary.txt").read_text(encoding="utf8").splitlines()
          if line.strip() and not line.strip().startswith("#")]
assert len(ROSTER) == 48


def boss_pools():
    # Read the production pool so a valid strike from another creature
    # cannot make a malformed three-stage plan look legitimate.
    table=(TOOLS.parent/"Source/Gloamdelve/Foes/GloamBossMoods.cpp").read_text(encoding="utf8")
    rows=re.findall(r"EGloamFoeKind::(\w+),\s*\{([^}]*)\},\s*(\d+),\s*\{([^}]*)\},\s*(\d+)",table)
    def names(row):
        return [word for word in re.findall(r"\w+",row) if word!="0"]
    result={boss:(names(old),int(n),names(new),int(m)) for boss,old,n,new,m in rows}
    if len(rows)!=96 or len(result)!=96:
        raise ValueError("Could not read every boss attack pool")
    return result


POOLS=boss_pools()


def plan_errors(section,boss,mood,keeper):
    plans=re.findall(r"BOSS FIGHT .+?, mood "+re.escape(mood)+r", first third: ([\w ]+) \| second: ([\w ]+) \| last: ([\w ]+)",section)
    if len(plans)!=1:
        return [f"{boss}: expected one three-stage plan in mood {mood}"]
    rounds=[row.split() for row in plans[0]]
    old,n,new,m=POOLS[boss]
    attacks=set(rounds[0])
    if len(attacks)!=n+m or len(attacks.intersection(old))!=n or len(attacks.intersection(new))!=m:
        return [f"{boss}: invalid attacks in its natural plan {sorted(attacks)}"]
    if keeper and (new[0] not in rounds[0][:2] or not attacks.intersection(new[1:3])):
        return [f"{boss}: signature or other personal attack missing from the opening plan"]
    seen=set()
    for stage,row in enumerate(rounds):
        if set(row)!=attacks or len(row)!=n+m+1 or any(a==b for a,b in zip(row,row[1:]+row[:1])):
            return [f"{boss}: malformed attack rotation at stage {stage}"]
        first=min(tuple(row[i:]+row[:i]) for i in range(len(row)))
        if first in seen:
            return [f"{boss}: repeated attack rotation at stage {stage}"]
        seen.add(first)
    return []


def members(group):
    return range(24 * (group - 1), 24 * group)


def generate(group, full=False):
    text = [
        "# Ocean bosses %d-%d. Temporary hero -GloamAuto=4 -GloamSeed=1234." % (25 + group * 24, 48 + group * 24),
        "# Expect 96 BOSS CHECK OK, 24 FOE CHECK OK, no errors and all 24 signatures.",
        "ready 120", "Gloam.God", "Gloam.Peace 0", "calm",
    ]
    for i in members(group):
        region, boss, _, _, _, minion, _, signature, second, third = ROSTER[i]
        stem = "sea_%02d_" % (49 + i)
        text += [
            "# " + region, "Gloam.BossMood " + MOODS[i % len(MOODS)], "Gloam.Boss " + boss, "ready 90",
            "Gloam.Goto exit", "Gloam.FaceBoss", "Gloam.Entrance", "Gloam.BossCheck " + boss + " enter",
            "Gloam.BossMove " + signature, "wait 0.8", "shot " + stem + boss + "_entrance",
            "wait 2.55", "shot " + stem + signature, "wait 1.55", "Gloam.BossStage 1", "wait 1.5",
            "Gloam.BossCheck " + boss + " 1",
        ]
        if full:
            text += ["Gloam.BossMove " + second, "wait 5.75", "shot " + stem + second, "wait 2.6"]
        text += [
            "Gloam.Swarm %s 2 %d" % (minion, [180, 360, 540, 720][i % 4]),
            "wait 0.32", "Gloam.FoeCheck " + minion, "Gloam.Awake", "Gloam.BossStage 2", "wait 1.25",
            "Gloam.BossCheck " + boss + " 2", "shot " + stem + minion,
        ]
        if full:
            text += ["Gloam.BossMove " + third, "wait 5.75", "shot " + stem + third, "wait 2.6"]
        text += ["wait 1.1", "Gloam.KillAll", "wait 0.75", "Gloam.KillAll", "wait 0.5",
                 "Gloam.BossCheck " + boss + " down", "report", "calm"]
    text += ["Gloam.BossMood None", "Gloam.Boss"]
    name = "aurora_bosses_" + str(group) + ("_full" if full else "") + ".txt"
    (TOOLS / "tours" / name).write_bytes(("\n".join(text) + "\n").encode("utf8"))
    print(name)


def script_for(group,full=False):
    key=str(group)
    stem={"original":"vigil_bosses","deep":"vigil_deep_bosses","museum":"aurora_museum"}.get(key)
    if not stem:
        stem="aurora_bosses_"+key+("_full" if full else "")
    path=TOOLS/"tours"/(stem+".txt")
    if not path.is_file():
        raise SystemExit("Create the selected tour with --write first")
    return path.read_text(encoding="utf8")


def check_frames(folder,text):
    import hashlib
    import struct
    seen={}
    problems=[]
    for name in re.findall(r"^shot (\w+)$",text,re.M):
        path=Path(folder)/(name+".png")
        if not path.is_file():
            problems.append("missing image "+name)
            continue
        data=path.read_bytes()
        if not data.startswith(b"\x89PNG") or len(data)<8000 or data[-8:-4]!=b'IEND':
            problems.append("truncated frame "+name)
            continue
        width,height=struct.unpack(">II",data[16:24])
        if width<1920 or height<1080:
            problems.append(f"low resolution {name} ({width}x{height})")
        digest=hashlib.sha256(data).digest()
        if digest in seen:
            problems.append(f"duplicate screenshots {name}, {seen[digest]}")
        seen[digest]=name
    print(f"{len(seen)} distinct rendered frames checked")
    return problems


def split_fights(group,full=False):
    text=script_for(group,full)
    blocks=re.findall(r"(?ms)(^Gloam.BossMood (?!None).*?)(?=^Gloam.BossMood |\Z)",text)
    fights={}
    for section in blocks:
        boss=re.search(r"^Gloam.Boss (\w+)$",section,re.M)[1]
        assert boss not in fights
        phases=re.findall(r"^Gloam.BossCheck (\w+) (\w+)$",section,re.M)
        assert phases==[(boss,p) for p in ("enter","1","2","down")],boss
        fights[boss]=section
    assert len(fights)==24,(group,len(fights))
    if str(group) in {"1","2"}:
        assert list(fights)==[ROSTER[i][1] for i in members(int(group))]
    return fights


def tour_for(group,full,names):
    if not names:
        return script_for(group,full)
    fights=split_fights(group,full)
    if not set(names)<=fights.keys() or len(set(names))!=len(names):
        raise SystemExit("Use unique boss names from the selected group.")
    pre=["# Focused replay. Temporary hero on -GloamAuto=4 -GloamSeed=1234 only.",
         "ready 120","Gloam.God","Gloam.Peace 0","calm"]
    lines=pre+[fights[k].strip() for k in names]+["Gloam.BossMood None","Gloam.Boss"]
    return "\n".join(lines)+"\n"


def fight_checks(log,script,boss,keeper):
    # Isolate each encounter. A move in another hall, an unrelated group
    # of followers or a successful earlier retry cannot complete this one.
    errors=[]
    starts=list(re.finditer(r"TOUR > Gloam\.Boss "+re.escape(boss)+r"\s*$",log,re.M))
    if len(starts)!=1:
        return [f"{boss}: expected one loading request, found {len(starts)}"]
    section=log[starts[0].end():].split("TOUR > Gloam.BossMood ",1)[0]
    if "Gloam.BossMove <name>" in section:
        errors.append(f"{boss}: command rejected the requested move")
    stages=re.findall(r"BOSS CHECK OK "+re.escape(boss)+r" (\w+), (\d+) gatekeeper pieces",section)
    if [s for s,_ in stages]!=["enter","1","2","down"] or any((int(parts)>0)!=(s!="down") for s,parts in stages):
        errors.append(f"{boss}: phase or active body failure {stages}")
    mood=re.search(r"^Gloam\.BossMood (\w+)",script,re.M)[1]
    errors.extend(plan_errors(section,boss,mood,keeper))
    waves=re.findall(r"^Gloam\.Swarm (\w+) (\d+) (\d+)",script,re.M)
    if re.findall(r"TOUR > Gloam\.Swarm (\w+) (\d+) (\d+)",section)!=waves:
        errors.append(f"{boss}: missing or incorrect retinue")
    placed=re.findall(r"Gloam\.Swarm: (\d+)/(\d+) placed on clear ground",section)
    if placed!=[(count,count) for _,count,_ in waves]:
        errors.append(f"{boss}: incomplete placement {placed}")
    if waves and not re.search(r"Gloam\.Awake: [1-9]\d* of [1-9]\d* standing foes are awake",section):
        errors.append(f"{boss}: missing awareness report")
    for minion in re.findall(r"^Gloam\.FoeCheck (\w+)$",script,re.M):
        active=re.findall(r"FOE CHECK OK "+re.escape(minion)+r", (\d+)/(\d+) active with required meshes",section)
        wanted=sum(int(count) for actor,count,_ in waves if actor==minion)
        if len(active)!=1 or not max(1,wanted)<=int(active[0][0])<=int(active[0][1]):
            errors.append(f"{boss}: expected {wanted} active {minion}, found {active}")
    forced=re.findall(r"^Gloam\.BossMove (\w+)$",script,re.M)
    if re.findall(r"TOUR > Gloam\.BossMove (\w+)",section)!=forced:
        errors.append(f"{boss}: incomplete attack requests")
    if keeper:
        actor=None
        for stage,move in enumerate(forced):
            # A natural use before the request or an event in a different
            # stage cannot stand in for the commanded move.
            window=section.partition(f"TOUR > Gloam.BossMove {move}")[2]
            window=re.split(r"TOUR > Gloam\.(?:BossMove |BossStage |KillAll)|BOSS CHECK OK \w+ (?:down|1|2),",window,maxsplit=1)[0]
            found=re.search(r"GATE STRIKE Gloam"+re.escape(boss)+r"_(\d+) "+re.escape(move)+rf", stage {stage}, [1-9]\d* marks",window)
            if not found:
                errors.append(f"{boss}: missing stage {stage} strike {move} after its request")
            elif actor is None:
                actor=found[1]
            elif actor!=found[1]:
                errors.append(f"{boss}: replacement actor at stage {stage} for {move}")
    return errors


def verify(path,group,full=False,names=None,shots=None):
    log=Path(path).read_text(encoding="utf8",errors="replace")
    text=tour_for(group,full,names)
    bad=[line for line in log.splitlines() if re.search(r"(?:BOSS|FOE) CHECK FAIL|Fatal error:|Assertion failed:|Ensure condition failed:",line)]
    if shots:
        bad.extend(check_frames(shots,text))
    if group=="museum":
        counts=[int(n) for n in re.findall(r"HARBOR gives:.*?(\d+) tokens shown",log)]
        if counts[-2:]!=[3,96] or "HARBOR 93 tokens put into their cases" not in log:
            bad.append(f"unexpected museum totals {counts}, expected 3 and then 96")
        print("Museum displays",counts)
    else:
        roster=split_fights(group,full)
        wanted=names or list(roster)
        if str(group)=="original":
            keepers=set(list(roster)[8:])
        else:
            keepers=set(roster)
        for boss in wanted:
            bad.extend(fight_checks(log,roster[boss],boss,boss in keepers))
        print("%d boss checks, %d ordinary enemy checks, %d issues" %
              (log.count("BOSS CHECK OK"),log.count("FOE CHECK OK"),len(bad)))
    if bad:
        raise SystemExit("\n".join(bad))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    task=parser.add_mutually_exclusive_group(required=True)
    task.add_argument("--write",action="store_true")
    task.add_argument("--log")
    parser.add_argument("--group",choices=("original","deep","1","2","museum"))
    parser.add_argument("--full",action="store_true")
    parser.add_argument("--only",help="Comma-separated boss IDs for a focused replay")
    parser.add_argument("--shots",help="Optional screenshot folder for the selected tour")
    options=parser.parse_args()
    names=options.only.split(",") if options.only else []
    if options.full and options.group in ("original","deep","museum"):
        parser.error("Only groups 1 and 2 have extended three-move tours")
    if names and options.group in ("museum",None):
        parser.error("Specify a boss group with --only")
    if options.log:
        if not options.group:
            parser.error("Specify --group with --log")
        verify(options.log,options.group,options.full,names,options.shots)
    elif names:
        path=TOOLS/"tours"/"aurora_bosses_focus.txt"
        path.write_bytes(tour_for(options.group,options.full,names).encode("utf8"))
        print(path)
    elif options.group in ("original","deep","museum"):
        parser.error("These are hand-written tours. Use --only for a focused replay.")
    else:
        for g in ([int(options.group)] if options.group else [1,2]):
            generate(g,options.full)
