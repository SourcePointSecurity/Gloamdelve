"""Create or verify AI combat tours for all 97 ordinary foes.

A temporary hero on floor four exercises the actual brain in groups of three.
No move is injected. Commands only place the actors, count their meshes and
log their own choices. The standalone C++ pack lab separately exercises both
attacks and checks cooldowns at multiple frame rates.
python Tools/pack_tours.py --write
python Tools/pack_tours.py --log Saved/AuroraPacks.log
--group classic targets the 49 creatures before BonePilot.
--group all covers both catalogues. --only BonePilot,GlazeTick creates or
checks a focused rerun. The default remains the 48 ocean creatures.
"""
import argparse
from pathlib import Path
import re

from gate_tours import ROSTER, TOOLS, check_frames

ACTORS = [row[5] for row in ROSTER]
SWARM = re.compile(r"TOUR > Gloam\.Swarm (\w+) 1 (\d+) ")
MOTION = re.compile(r"PACK MOVE (\w+) (\d+) (\d+) (\d+) (warn|strike|rise|emerge|recover|cut) ([\d.]+) ([\d.]+) ([\d.]+) ([\d.]+) ([\d.]+) (\d+)")
BURST = re.compile(r"PACK BURST (\w+) (\d+) ([\d.]+)")
FUSE = re.compile(r"PACK FUSE (\d+) ([\d.]+) ([\d.]+) ([-\d.]+) ([\d.]+) ([\d.]+)")
# The trace rounds each clock and delay to 0.1 ms. Allow for two
# timestamps, recovery and rest, while still catching a single lost tick.
EARLY_SLACK = .0005
ORIGINAL = """Siltling BrassUsher WickAngler ChimeTender Swellcap GlassHeron
KelpHound LanternCrab GutterEel CinderMoth GlassUrchin InkRay DrownedDiver TideCantor
BellJelly RustBoar MirrorEelet StarOwl ShieldBailiff WickPriest BombRunner TinWarden
Shutterback WaxDancer ClingLamprey PearlDigger Dreamcalf HookMan LampThief""".split()
EARLIER = """AshGunner ThornDrone RimeOarsman GiltDecoy WireMite PaperKite BoneLancer TarLeech
SiltSkater OpalCrab RiggingWasp VineSaw RimeAcolyte PearlGuard DepthCharge Mossback
CoalWorm StarMoth InkSnail ChoirMask""".split()
CLASSIC = ORIGINAL + EARLIER
ALL = CLASSIC + ACTORS
assert len(ALL) == len(set(ALL)) == 97
GROUPS = {"ocean": ACTORS, "classic": CLASSIC, "all": ALL}
# The two self-destructing enemies can hit their own allies. Give each its
# own wave so that interrupted neighbours cannot mask genuine failures.
SOLO = {"BombRunner","Swellcap"}
REACH = {
    "Siltling":145, "BrassUsher":136, "WickAngler":375, "ChimeTender":145, "Swellcap":122, "GlassHeron":388,
    "KelpHound":199, "LanternCrab":155, "GutterEel":116, "CinderMoth":210, "GlassUrchin":333,"InkRay":287,
    "DrownedDiver":159, "TideCantor":414, "BellJelly":126, "RustBoar":291, "MirrorEelet":224, "StarOwl":370,
    "ShieldBailiff":151,"WickPriest":421,"BombRunner":123,"TinWarden":157,"Shutterback":180,
    "WaxDancer":137,"ClingLamprey":182,"PearlDigger":242,"Dreamcalf":193,"HookMan":133,"LampThief":288,
    "AshGunner":378,"ThornDrone":206,"RimeOarsman":127,"GiltDecoy":340,"WireMite":167,"PaperKite":387,
    "BoneLancer":183,"TarLeech":131,"SiltSkater":315,"OpalCrab":136,"RiggingWasp":408,"VineSaw":136,
    "RimeAcolyte":275,"PearlGuard":190,"DepthCharge":195,"Mossback":148,"CoalWorm":256,"StarMoth":321,
    "InkSnail":389,"ChoirMask":370,
}
assert set(REACH)==set(CLASSIC)
CONTROLS = (180,360,540,720,900)
INDEX = (TOOLS.parent/"Source/Gloamdelve/Foes/GloamOuterFoes.h").read_text(encoding="utf8")
ATTACKS = [s.strip() for s in re.search(r"enum EAttack[^{]+\{([^}]+)\}",INDEX)[1].split(",")]
FIRST = ATTACKS.index("BaleenFlight")
assert len(ACTORS)==48 and ATTACKS.index("AttackCount")==FIRST+2*len(ACTORS)


def floor(name):
    return CONTROLS[(ACTORS if name in ACTORS else CLASSIC).index(name)%len(CONTROLS)]


def tour_text(names):
    steps = [
        "# Actual AI selection, warnings, strikes and recovery on a temporary -GloamAuto=4 -GloamSeed=1234 hero.",
        "ready 120", "Gloam.God", "Gloam.Peace 0", "calm", "Gloam.KillAll", "wait 0.7", "Gloam.KillAll",
        "wait 0.45", "Gloam.PackTrace 1",
    ]
    grouped = [s for s in names if s not in SOLO]
    waves = [grouped[i:i+3] for i in range(0,len(grouped),3)]+[[s] for s in names if s in SOLO]
    for n,wave in enumerate(waves):
        start=n*3
        steps += ["# " + ", ".join(wave)]
        for i,name in enumerate(wave):
            gap = REACH[name] if name in REACH else 142 if (ACTORS.index(name)+start//3)%2==0 else 360
            steps += [f"Gloam.Swarm {name} 1 {floor(name)} {gap} {i*120}"]
        steps.append("wait 0.35")
        steps += ["Gloam.FoeCheck "+name for name in wave]
        # A suicide attacker has already spent its fuse by 1.07 s.
        # Capture it while the barrel and the warning are both visible.
        steps += ["wait 0.32" if set(wave)&SOLO else "wait 0.72", "shot pack_%02d_%s"%(1+start//3,wave[0]), "wait 4.65" if set(wave)&set(CLASSIC) else "wait 3.35",
                  "Gloam.KillAll","wait 0.42","Gloam.KillAll","wait 0.28"]
    steps += ["Gloam.PackTrace 0", "report", "calm"]
    return "\n".join(steps)+"\n"


def generate(names):
    tag = next((g for g,seq in GROUPS.items() if seq==names),"focus")
    path=TOOLS/"tours"/("aurora_packs.txt" if tag=="ocean" else f"aurora_packs_{tag}.txt")
    path.write_bytes(tour_text(names).encode("utf8"))
    print(path)


def verify(log,names):
    problems = []
    starts, completed, cuts, marks, combos = {}, set(), 0, 0, set()
    successes=0
    # The Tide Cantor can legitimately bring back three earlier enemies at
    # its own rank. Verify those actors too, but never count a resurrection
    # as a successful trial of an original actor.
    primary, wave, buried, returned = set(), set(), set(), set()
    summoned_rank, extra_moves = None, 0
    barrels={}
    margins={}
    for line in log.splitlines():
        placement=SWARM.search(line)
        if placement:
            enemy,rank=placement.groups()
            wave.add(enemy)
            if enemy in names and int(rank)!=floor(enemy):
                problems.append(f"{enemy} request used rank {rank}")
        if "TOUR > Gloam.KillAll" in line:
            buried.update(wave)
            wave.clear()
            summoned_rank=None
        if re.search(r"FOE CHECK FAIL|Fatal error:|Assertion failed:|Ensure condition failed:",line):
            problems.append(line)
        # A Bomb Runner projects its own circle, independent of the
        # attack brain. Require proof from the effects pool on every tick.
        sample=FUSE.search(line)
        if sample and "BombRunner" in names:
            actor=sample[1]
            start=starts.get(("BombRunner",actor))
            when,left,shown,step,pace=map(float,sample.groups()[1:])
            if not start or start[0]!="warn" or when<start[2]:
                problems.append(f"BombRunner {actor} unexpected fuse")
            elif shown<0 or abs(shown-left)>.0001:
                problems.append(f"BombRunner {actor} mark at {when:.4f}s reports {shown:.4f}, fuse {left:.4f}")
            prior=barrels.get(actor)
            if prior and when<prior[0]:
                problems.append(f"BombRunner {actor} samples out of order")
            barrels[actor]=(when,left,step)
            continue
        burst = BURST.search(line)
        if burst and burst[1] in names:
            name,obj,when=burst.groups()
            before=starts.pop((name,obj),None)
            if name=="BombRunner":
                sample=barrels.pop(obj,None)
                if not sample or abs(float(when)-sample[0])>.0002 or sample[1]>sample[2]+.0001:
                    problems.append(f"{name} missing final fuse or circle at burst")
                else:
                    marks+=1
            # BombRunner uses its own 1.05 s fuse. Swellcap detonates
            # synchronously in StrikeBegan, after its complete windup.
            if not before or (name=="BombRunner" and (before[0]!="warn" or float(when)-before[2]<1.049)) or (name=="Swellcap" and before[0]!="strike"):
                problems.append(f"{name} burst without a full arming cycle")
            else:
                completed.add(name)
                successes+=1
                combos.add((name,before[1]))
            continue
        match=MOTION.search(line)
        if not match:
            continue
        name,obj,level,idnum,stage,time,warm,active,recovery,rest,count=match.groups()
        if name not in names:
            continue
        now=float(time)
        key=(name,obj)
        move=int(idnum)
        lane=int(count)
        first=(FIRST + 2*ACTORS.index(name) if name in ACTORS else 1 + 2*EARLIER.index(name) if name in EARLIER else None)
        if stage=="warn" and key not in primary and key not in returned:
            if name in buried and name not in wave and summoned_rank is not None and int(level)==summoned_rank:
                returned.add(key)
                if len(returned)>3:
                    problems.append("TideCantor raised more than three enemies")
            else:
                primary.add(key)
        expected=floor("TideCantor") if key in returned else floor(name)
        if (first is not None and move not in (first,first+1)) or int(level)!=expected:
            problems.append(f"{name} unexpected floor {level} or attack {move}")
        before=starts.get(key)
        if stage=="cut":
            if before:
                cuts+=1
            starts.pop(key,None)
            continue
        if stage=="warn":
            if before and before[0]!="recover":
                problems.append(f"{name} replaced an active move {before[1]}")
            if before:
                remaining=now-before[2]-before[3]
                margins.setdefault("recovery + rest",[]).append(remaining)
                if remaining < -EARLY_SLACK:
                    problems.append(f"{name} new warning within cooldown")
            limit=(0,16) if name in ORIGINAL else (1,6)
            if not limit[0]<=lane<=limit[1] or min(float(warm),float(active))<=0 or min(float(recovery),float(rest))<0:
                problems.append(f"{name} invalid warning, {lane} marks")
            starts[key]=(stage,move,now,float(warm),lane)
            continue
        # Pearl Digger's dive has a maximum duration and a separate clock.
        # It may recover as soon as the second warning and impact finish.
        # Both the initial burrow and the circle must run to their minima.
        dive=name=="PearlDigger" and move==2
        if stage in {"rise","emerge"} and (not dive or lane!=1):
            problems.append(f"{name} unexpected rise sequence")
            continue
        needed={"strike":"warn","rise":"strike","emerge":"rise","recover":"emerge" if dive else "strike"}[stage]
        if not before or before[0]!=needed or before[1]!=move:
            problems.append(f"{name} {stage} out of sequence")
            continue
        remaining=now-before[2]-before[3]
        margins.setdefault(before[0],[]).append(remaining)
        if remaining < -EARLY_SLACK:
            problems.append(f"{name} {stage} came early, elapsed {now-before[2]:.3f} expected {before[3]:.3f}")
        if stage=="strike":
            if name=="TideCantor" and move==1 and name in wave and int(level)==floor(name):
                summoned_rank=int(level)
            if lane!=before[4]:
                problems.append(f"{name} announced {before[4]} but used {lane} marks")
            marks+=lane
            starts[key]=(stage,move,now,.35 if dive else float(active),lane)
        elif stage in {"rise","emerge"}:
            if stage=="rise":
                marks+=lane
            starts[key]=(stage,move,now,.95 if stage=="rise" else 0.,lane)
        else:
            if name in SOLO:
                problems.append(f"{name} finished without its expected burst")
            if key in returned:
                extra_moves+=1
            else:
                completed.add(name)
                combos.add((name,move))
                successes+=1
            starts[key]=(stage,move,now,float(recovery)+float(rest),0)
    for name in names:
        if f"FOE CHECK OK {name}," not in log:
            problems.append("no active assembled "+name)
        if name not in completed:
            problems.append("no completed move for "+name)
    for phase,deltas in sorted(margins.items()):
        print(f"{phase}: {len(deltas)} transitions, shortest margin {min(deltas)*1000:.2f} ms")
    print(f"{len(completed)} of {len(names)} species, {successes} completed moves, {len(combos)} distinct moves, {marks} marks, {cuts} interruptions, {len(returned)} summoned actors with {extra_moves} additional moves")
    if problems:
        raise SystemExit("\n".join(problems))


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    action=parser.add_mutually_exclusive_group(required=True)
    action.add_argument("--write",action="store_true")
    action.add_argument("--log",type=Path)
    parser.add_argument("--only")
    parser.add_argument("--shots",help="Optional folder with the rendered screenshots")
    parser.add_argument("--group",choices=tuple(GROUPS),default="ocean")
    opt=parser.parse_args()
    wanted=opt.only.split(",") if opt.only else GROUPS[opt.group]
    if len(set(wanted))!=len(wanted) or not set(wanted)<=set(ALL):
        parser.error("Use unique ordinary IDs from EGloamFoeKind")
    if opt.write:
        generate(wanted)
    else:
        if opt.shots:
            issues=check_frames(opt.shots,tour_text(wanted))
            if issues:
                raise SystemExit("\n".join(issues))
        verify(opt.log.read_text(encoding="utf8",errors="replace"),wanted)
