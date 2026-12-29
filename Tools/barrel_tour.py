"""Verify the short cold-start and guard trial in Tools/tours/aurora_barrel.txt.

Each PACK FUSE sample is taken by the actor before consuming that tick's
already-dilated delta. The mark is read back from UGloamFx, not inferred
from the actor's timer. See Docs/ENCOUNTER_TESTS.md.
"""
import argparse
from pathlib import Path
import re

from pack_tours import BURST, FUSE, MOTION, TOOLS, check_frames

SCRIPT=TOOLS/'tours/aurora_barrel.txt'
TRIALS=("cold","early guard","late guard")


def verify(log):
    issues=[]
    if re.search(r"FOE CHECK FAIL|Fatal error:|Assertion failed:|Ensure condition failed:",log):
        issues.append("Reported gameplay, mesh, or engine fault")
    parts=log.split("TOUR > Gloam.Swarm BombRunner 1 180 123 ")[1:]
    if len(parts)!=len(TRIALS):
        issues.append(f"Expected three isolated runners, found {len(parts)}")
    for n,(label,part) in enumerate(zip(TRIALS,parts)):
        def issue(text):
            issues.append(label+": "+text)
        if part.count("FOE CHECK OK BombRunner,")!=1:
            issue("failed mesh check")
        moves=[m for m in MOTION.finditer(part) if m[1]=="BombRunner" and m[5]=="warn"]
        blasts=[b for b in BURST.finditer(part) if b[1]=="BombRunner"]
        if len(moves)!=1 or len(blasts)!=1 or moves[0][2]!=blasts[0][2]:
            issue("no single matching warn and burst")
            continue
        actor=moves[0][2]
        start,end=float(moves[0][6]),float(blasts[0][3])
        data=[tuple(map(float,m.groups()[1:])) for m in FUSE.finditer(part) if m[1]==actor]
        if len(data)<5:
            issue("not enough live samples")
            continue
        # A fresh mark can be sampled on the creation tick. That delta
        # belongs to the frame before the mark was drawn.
        elapsed=0.
        scaled=0.
        previous=start
        slow=0.
        gap=0.
        maximum=0.
        missing=0
        first_slow=None
        for when,fuse,mark,dt,speed in data:
            if speed not in (1.,.4) or dt<0:
                issue("unexpected actor clock")
                break
            if when<previous or when>end+.0002:
                issue("samples out of order")
                break
            if abs(fuse-(1.05-scaled))>.002:
                issue(f"time lost between actor ticks at {when:.4f}")
                break
            if mark<0:
                missing+=1
            else:
                gap=max(gap,abs(mark-fuse))
            previous=when
            if when<=start+.00005:
                continue
            elapsed+=dt/speed
            scaled+=dt
            maximum=max(maximum,dt)
            if speed<1:
                if first_slow is None:
                    first_slow=when-start
                slow+=dt/speed
        if missing:
            issue(f"missing circle on {missing} actor ticks")
        if gap>.0001:
            issue(f"mark and fuse diverged by {gap*1000:.2f} ms")
        if abs(elapsed-(end-start))>.006 or scaled<1.049 or scaled>1.051+maximum or abs(previous-end)>.0002:
            issue(f"incomplete arming interval, {elapsed:.4f}s observed and {scaled:.4f}s on the fuse")
        if (n==0 and slow>0) or (n and (not first_slow or slow<.12 or end-start<1.12)):
            issue(f"wrong guard coverage, {slow:.3f}s slowed")
        if first_slow is not None and (n==1 and first_slow>.65 or n==2 and first_slow<.55):
            issue(f"guard started at unexpected time {first_slow:.3f}")
        print(f"{label}: {len(data)} readings, {end-start:.4f}s elapsed, {scaled:.4f}s fuse, "
              f"{slow:.4f}s slowed, {missing} missing marks, max drift {gap*1000:.2f}ms")
    return issues


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--log",required=True,type=Path)
    parser.add_argument("--shots")
    opt=parser.parse_args()
    failures=verify(opt.log.read_text(encoding="utf8",errors="replace"))
    if opt.shots:
        failures+=check_frames(opt.shots,SCRIPT.read_text(encoding="utf8"))
    if failures:
        raise SystemExit("\n".join(failures))
