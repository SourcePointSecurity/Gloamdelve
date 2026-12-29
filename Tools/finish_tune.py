"""Test several projection distances against the original material for difficult surfaces.
Only replace the working PNG masters if the full-size validation passes. Unreal import
is a separate step. No outputs for the editor go into the pilot area.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from finish_review import metrics

root=Path(__file__).resolve().parents[1]
output=root/"Saved"/"SurfaceTrials"
output.mkdir(exist_ok=True)
engine=Path.home()/"Epic Games"/"UE_5.9"/"Engine"/"Binaries"/"Win64"
os.environ["PATH"]=str(engine)+os.pathsep+os.environ["PATH"]
def dist(k):
    return k[7]>.742 and k[8]>.755 and k[9]<30.75 and k[6]*k[2]*k[2]>.025*2048**2
def score(row):
    return row[8]+.19*row[7]-row[9]*.002
def run(keys,label,scale,side=512,ss=1):
    d=output/label
    d.mkdir(exist_ok=True)
    todo=d/"names.txt"
    todo.write_text("\n".join(keys)+"\n",encoding="ascii")
    log=d/"bake.log"
    with log.open('wb') as f:
        subprocess.run([str(root/"Saved"/"FinishBake.exe"),str(todo),"Saved/GloamFinish2K",str(d),str(side),str(ss),"3",str(scale)],cwd=root,stdout=f,check=True)
    return {k:(v,d) for k,v in metrics([log])}

def main():
    allkeys=[x.split()[1] for p in sorted((root/"Saved").glob("VigilFinish_*_review.log")) for x in p.read_text(encoding="utf-8-sig").splitlines() if x.startswith("Inspect ")]
    if not allkeys:return
    print(len(allkeys),"flagged pairs",flush=True)
    options={k:[] for k in allkeys}
    for step in [1.2,.68,1.5,1.9,2.35,2.85,3.6,5.0,7.0,9.0]:
        records=run(allkeys,"pilot_"+str(step),step)
        for key,(r,d) in records.items():
            options[key].append(((2 if dist(r) else 0)+score(r)+min(0,r[7]-.8),step))
    rows=[]
    for key in allkeys:
        best=None
        for _,gap in sorted(options[key],reverse=True):
            side=4096 if records[key][0][6] < .025 else 2048
            rec,d=run([key],"target_"+key,gap,side,4)[key]
            if dist(rec):
                for c in "NP":
                    name=f"T_{key}_{c}.png"
                    shutil.copy2(d/name,root/"Art"/"Finish2K"/name)
                best=(gap,rec)
                rows.extend((d/"bake.log").read_text().splitlines()[:1])
                break
        print(key,"approved" if best else "inspect",*(best[:1] if best else []),flush=True)
        (root/"Saved"/"VigilTuned.log").write_text("\n".join(rows)+"\n",encoding="ascii")
    if len(rows)!=len(allkeys):raise SystemExit(1)

if __name__=="__main__":main()
