"""Measure 2K UV coverage, projection hits and agreement with the authored materials.
Audit without modifying assets. --write publishes an import manifest of complete pairs.
"""
import argparse
from pathlib import Path
import re
import statistics
import struct

def header(path):
    with path.open("rb") as f:
        return struct.unpack(">IIBB",f.read(26)[16:26])

def metrics(logs):
    for path in logs:
        for line in path.read_text(encoding="utf8",errors="replace").splitlines():
            cols=line.split()
            if len(cols)==22 and cols[0]=="BAKE":
                yield cols[1],list(map(float,cols[2:13]))

def main(args):
    records=dict(metrics(args.logs))
    wanted=[x for x in args.list.read_text(encoding="utf-8-sig").splitlines() if x.strip()]
    verified=[]
    for key in wanted:
        if key not in records:
            print("Incomplete",key)
            continue
        n,c,side,ss,low,high,uv,hits,dot,mae,time=records[key]
        names=[args.art/(f"T_{key}_{channel}.png") for channel in "NP"]
        if side not in (2048,4096) or ss!=4 or not all(p.is_file() for p in names) or [header(p) for p in names]!=[(side,side,8,2),(side,side,8,6)]:
            print("Bad output",key)
        # Count texels touched by the UV islands, excluding padded gutters.
        # A sparsely unwrapped tree needs a 4K image for the same coverage.
        elif uv*side*side<.025*2048*2048 or hits<.74 or dot<.75 or mae>31:
            print("Inspect",key,"UV",uv,"hits",hits,"normal agreement",dot,"linear byte difference",mae)
        else:
            verified.append(key)
    if records:
        for i,x in enumerate(["normals","paint","target","samples","low faces","source faces","coverage","hits","agreement","color","seconds"]):
            values=[v[i] for k,v in records.items() if k in wanted]
            if values: print(x,"min %.4f med %.4f max %.4f"%(min(values),statistics.median(values),max(values)))
    if args.write and verified:
        args.write.write_text("\n".join(verified)+"\n",encoding="ascii")
    print("Approved",len(verified),"of",len(wanted))
    return int(len(verified)!=len(wanted))

if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("logs",type=Path,nargs="+")
    cli.add_argument("--list",type=Path,default=Path("Saved/vigil_hires.txt"))
    cli.add_argument("--art",type=Path,default=Path("Art/Finish2K"))
    cli.add_argument("--write",type=Path)
    raise SystemExit(main(cli.parse_args()))
