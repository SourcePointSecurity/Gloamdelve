"""Drive all classes with simulated controller input, one process at a time.

Use a freshly staged Development build. The test exercises normal Enhanced
Input and gameplay without a GPU. The separate rendered tours test Slate.

  python -B Tools/vigil_cast_matrix.py Matrix --exe Saved/VigilStage_Dev10/Windows
  python -B Tools/vigil_cast_matrix.py Matrix --check
"""
import argparse
from contextlib import redirect_stdout
import io
from pathlib import Path
import re
import subprocess

from vigil_pad import generate, verify
from vigil_session import engine, ROOT, SAVED


def run(tag, exe, check):
    target = SAVED / ("Casts_" + tag)
    if not check:
        target.mkdir()
    bad = []
    variants = [(1,0), (6,1), (6,2), (40,1), (40,2)]
    for rank, path in variants:
        trial = f"rank{rank}_path{path}"
        own = target / trial
        script, log = target / (trial+".txt"), target / (trial+".log")
        if not check:
            print("Running",trial,flush=True)
            own.mkdir()
            script.write_text(generate(rank,False,path), encoding="utf-8")
            cmd = engine(exe) + ["-corelimit=5","-NoSplash","-unattended","-NoSound","-NoGamepad",
                "-NoLiveCoding","-Multiprocess","-NullRHI","-RenderOffscreen","-GloamHeadlessPad",
                "-UseFixedTimeStep","-FPS=30","-GloamTraceCasts","-GloamSeed=1234","-GloamAuto=4",
                f"-UserDir={own}", f"-abslog={log}", f"-GloamTour={script}"]
            subprocess.run(cmd,check=True,cwd=ROOT,timeout=850,creationflags=subprocess.CREATE_NO_WINDOW)
        output=io.StringIO()
        with redirect_stdout(output):
            status=verify(log, rank, path)
        source=log.read_text(encoding="utf-8",errors="replace")
        issues=re.findall(r".*(?:Error: |Ensure condition failed|Assertion failed|Fatal error|Invalid material \[|Failed to find object).*",source)
        assert "TOUR headless controller test" in source and not issues,issues[:3]
        lines=output.getvalue().splitlines()
        relevant=[line for line in lines if "8/8" not in line]
        print("\n".join(relevant[:15]),flush=True)
        if not check:
            (target/(trial+"_verification.txt")).write_text(output.getvalue(),encoding="utf-8")
        if status:
            bad.append(trial)
    if bad:
        raise SystemExit("Check "+", ".join(bad))
    print(f"PASS {len(variants)} complete runs, {480*len(variants)} controller casts, all starting and alternate bars")


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tag")
    parser.add_argument("--exe",type=Path)
    parser.add_argument("--check",action="store_true")
    args=parser.parse_args()
    if not re.fullmatch(r"[a-zA-Z0-9_-]+",args.tag):parser.error("Use a short label")
    if not args.check and not args.exe:parser.error("--exe needs a staged Windows folder")
    run(args.tag, args.exe, args.check)
