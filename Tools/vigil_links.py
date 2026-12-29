"""Exercise all paired casts and inspect equipped geometry in a disposable game profile.
Run -GloamSeed=1234 -GloamAuto=4 -GloamTraceCasts -GloamQuality=high.
"""
from pathlib import Path
import argparse
from collections import Counter
import re
from vigil_pad import SOURCE, TOOLS, kits

def links():
    books={}
    raw=(SOURCE/"Rules/GloamLinks.cpp").read_text(encoding="utf8")
    for row in raw.splitlines():
        hero=re.search(r"\bGLOAM_BOOK\((\w+),",row)
        pairs=re.findall(r'GLOAM_LINK\("([^"]+)",(\d),(\d),(\w+)\)',row)
        if hero and pairs:
            assert len(pairs)==3
            books[hero.group(1)]=pairs
    assert list(books)==list(kits())[5:]
    return books

def tour(only=None):
    cards=kits()
    steps=["ready 120","Gloam.Peace 1","Gloam.God","Gloam.Mana","wait .4"]
    for hero,book in links().items():
        if only and hero not in only:continue
        steps+=["calm","Gloam.KillAll","wait .23","Gloam.PlayAs "+hero+" 1","wait .55","Gloam.Learn 8 1","wait .3"]
        for j,(title,a,b,_) in enumerate(book):
            bar=[]
            for n in [int(a),int(b),1,2,3,4,5]:
                if n and n not in bar:bar.append(n)
            def press(ix):
                button="RightTrigger" if ix=="0" else ("FaceButton_Left","FaceButton_Top")[bar.index(int(ix))]
                return ["down Gamepad_"+button,"wait .32","up Gamepad_"+button]
            steps+=["calm","Gloam.KillAll","wait .2","Gloam.Trial.Link "+str(j),"wait .38","report","Gloam.Trial.CheckFit "+str(j),
                "axis Gamepad_RightY -1","Gloam.Swarm BrassUsher 6 145","wait .3",*press(a),"wait .56","Gloam.Swarm BrassUsher 4 145","wait .22",*press(b),"wait .18",
                "Gloam.Trial.CheckFit "+str(j)]
            if j==1 or only:
                steps.append("shot paired_"+hero+"_"+str(j))
            steps+=["wait .75","calm"]
    steps+=["Gloam.KillAll","report","wait .6"]
    return "\n".join(steps)+"\n"

def verify(log,only=None):
    text=log.read_text(encoding="utf-8",errors="replace")
    registered=Counter(re.findall(r"TRIAL staged (.+?) index (\d)",text))
    triggered=Counter(re.findall(r"CROSSROAD (.+?) index (\d) released",text))
    fits=re.findall(r"FITTING (\w+) set (\d) worn (\d) visible (\d)",text)
    ok=Counter((name,j) for name,j,worn,total in fits if int(worn)>=3 and worn==total)
    missing=[]
    mistakes=[x for x in text.splitlines() if any(s in x for s in ("No armor piece ","LogGloam: Error:","Assertion failed","Ensure condition failed","Fatal error","Unhandled Exception"))]
    passed=worn=0
    for i,(hero,book) in enumerate(links().items()):
        if only and hero not in only: continue
        for j,(title,_,_,_) in enumerate(book):
            a,b=registered[(title,str(j))],triggered[(title,str(j))]
            if a==b==1:passed+=1
            else:missing.append((hero,title,a,b))
            if i>=5:
                if ok[(hero,str(j))]!=2:mistakes.append(f"{hero} set {j} attachment count {ok[(hero,str(j))]}/2")
                else:worn+=1
    print(passed,"ordered pairs released once,",worn,"complete outfits checked twice,",len(fits),"equipment samples")
    if mistakes or missing:
        print("Misses",missing[:15])
        print("Issues",len(mistakes),*mistakes[:6],sep="\n")
        raise SystemExit(1)

if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--only",type=lambda v:v.split(","))
    cli.add_argument("--out",type=Path,default=TOOLS/"tours"/"vigil_links.txt")
    cli.add_argument("--log",type=Path)
    args=cli.parse_args()
    if args.only and not set(args.only)<=set(links()):cli.error("unknown hero")
    if args.log:verify(args.log,args.only)
    else:args.out.write_text(tour(args.only),encoding="utf-8")
