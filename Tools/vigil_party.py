"""Run a roster through real Unreal floors without reading anyone's savegames.

  python -B Tools/vigil_party.py First --exe Saved/VigilStage_Dev01/Windows --party Wizard,Bellwarden,Harrier
  python -B Tools/vigil_party.py Deck --exe Saved/VigilStage_Dev01/Windows --party all --floors 2 --seed 1234
  python -B Tools/vigil_party.py Deck --check

Development only. Uses the same controls, weapon dispatch and UMG navigation
as play. The headless driver advances the UI guard and hold clocks in simulated
time. Use rendered tours for timing, presentation, and physical device checks.
"""
import argparse
from collections import Counter
import csv
import json
import os
import re
import subprocess
from pathlib import Path
from vigil_pad import kits
from vigil_session import ROOT,SAVED,engine


def check(folder):
    job = json.loads((folder/"job.json").read_text(encoding="utf-8"))
    expected = job["party"]
    rows = []
    for path in sorted(folder.glob("*.csv")):
        with path.open(encoding="utf-8-sig",newline="") as f:
            rows.extend(csv.DictReader(f))
    ends = [r for r in rows if r["what"]=="run"]
    assert ends,folder
    done = {r["class"] for r in ends if r["end"]=="done"}
    assert len(ends)==len({r["class"] for r in ends}),"Duplicate run"
    bad = [r for r in rows if r["what"] in ("PAGE","BROKEN","ERROR","CARRIED","STUCK","UNFINISHED","FOE","LOAD","WALL","warning")]
    log=(folder/"play.log").read_text(encoding="utf-8",errors="replace")
    fatal=re.findall(r".*(?:Fatal error|Assertion failed|Ensure condition failed|Error: ).*",log)
    totals=Counter()
    for r in ends:
        m=re.search(r"(\d+) pages, .*?(\d+) kills, (\d+) filings, deepest floor (\d+)",r["note"])
        assert m,r
        totals.update(dict(pages=int(m[1]),kills=int(m[2]),filings=int(m[3]),items=int(r["items"]),deaths=int(r["deaths"])))
        if r["end"]=="done":assert int(m[4])>=job["start"]+job["floors"],r
    unusual = Counter(r["what"] for r in bad)
    total_time = sum(float(r["seconds"]) for r in ends)
    result=dict(completed=len(done),expected=len(expected),remaining=[p for p in expected if p not in done],
                incomplete={r["class"]:r["end"] for r in ends if r["end"]!="done"},
                seed=job["seed"],start=job["start"],floors=job["floors"],simulated_seconds=total_time,
                totals=dict(totals),issues=dict(unusual),errors=fatal[:5])
    (folder/"summary.json").write_text(json.dumps(result,indent=2),encoding="utf-8")
    print(folder.name,len(done),"/",len(expected),"finished,",round(total_time/60,1),"simulated minutes",dict(totals))
    if bad:
        print("Check these simulation events:",dict(unusual))
        for row in bad[:4]:print(row["class"],row["what"],row["floor"],row["note"][:142])
    if fatal:print("Engine error:",fatal[0][:200])
    if result["remaining"]:print("Runs requiring review:",result["remaining"][:18])
    return int(bool(bad or fatal or result["remaining"]))


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("tag")
    cli.add_argument("--exe",type=Path,help="Development package")
    cli.add_argument("--party",default="all",help="Comma-separated class keys")
    cli.add_argument("--start",type=int,default=1)
    cli.add_argument("--floors",type=int,default=2)
    cli.add_argument("--minutes",type=float,default=2.)
    cli.add_argument("--speed",type=float,default=1.5)
    cli.add_argument("--seed",type=int,default=1234)
    cli.add_argument("--skill",default="sharp",choices=["new","fair","sharp"])
    cli.add_argument("--check",action="store_true")
    a=cli.parse_args()
    if not re.fullmatch(r"[a-zA-Z][a-zA-Z0-9_-]{0,48}",a.tag):cli.error("Use a short run label")
    folder=SAVED/("Party_"+a.tag)
    if not a.check:
        heroes=list(kits())
        party=heroes if a.party=="all" else a.party.split(",")
        if not party or len(set(party))!=len(party) or set(party)-set(heroes):cli.error("Invalid roster")
        if not (1<=a.start<=500 and 1<=a.floors<=500 and .5<=a.minutes<=600 and 1<=a.speed<=4):cli.error("Plan outside supported range")
        job=dict(party=party,seed=a.seed,start=a.start,floors=a.floors,minutes=a.minutes,skill=a.skill,speed=a.speed)
        command=engine(a.exe)
        folder.mkdir(parents=True,exist_ok=False)
        (folder/"job.json").write_text(json.dumps(job,indent=2),encoding="utf8")
        command += ["-corelimit=5","-NoSplash","-NoLiveCoding","-NullRHI","-RenderOffscreen","-NoSound","-NoGamepad","-unattended","-Multiprocess","-GloamHeadlessPad",
                    "-UseFixedTimeStep","-FPS=30","-GloamTraceWeapons",f"-UserDir={folder.as_posix()}/",f"-abslog={folder}/play.log",
                    "-GloamPlayer="+",".join(party),f"-GloamPlayerFloors={a.floors}",f"-GloamPlayerFrom={a.start}",f"-GloamPlayerMinutes={a.minutes}",
                    f"-GloamPlayerSkill={a.skill}",f"-GloamPlayerSpeed={a.speed}",f"-GloamPlayerSeed={a.seed}",f"-GloamSeed={a.seed}",f"-GloamPlayerOut={folder}"]
        if not a.exe:command += [f"-AssetRegistryCacheRootFolder={ROOT/'Intermediate'}","-NoAssetRegistryCacheWrite","-ModelContextProtocolPort=8063"]
        print("Running",folder,"with",len(party),"classes",flush=True)
        subprocess.run(command,check=True,cwd=ROOT,creationflags=subprocess.CREATE_NO_WINDOW,
                       timeout=300+int((a.minutes*60+100)*len(party)),env={**os.environ,"UE_SKIP_UBT_SDK_SETUP":"1"})
    return check(folder)


if __name__=="__main__":raise SystemExit(main())
