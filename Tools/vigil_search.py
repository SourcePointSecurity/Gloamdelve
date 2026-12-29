"""Check 23 roster groups, preview focus, no save creation, and both input schemes."""
import re
import sys
from pathlib import Path
from vigil_output import SAVED, verify
from PIL import Image,ImageChops,ImageStat


def check(name):
    log=(SAVED/(name+".log")).read_text(encoding="utf8",errors="replace")
    qa=SAVED/("QA_"+name)/"Saved"
    verify(name,(1920,1080),"frames")
    shots=qa/"Tour"
    frames=set(re.findall(r"^shot (\w+)",(Path(__file__).parent/"tours/vigil_search.txt").read_text(),re.M))
    assert frames=={p.stem for p in shots.glob("*.png")}
    counts=(19,17,20,17,8,10,10,13,11,12,12,34,14,13,12,12,12,11,10,14,16,12,10)
    events=[(op,)+tuple(map(int,v)) for op,*v in re.findall(r"FINDHERO (\w+) filter (\d+)/(\d+) result (\d+)/(\d+) hero (\d+) original (\d+)",log)]
    assert events, "Missing hero search events"
    for op,group,total,row,size,hero,old in events:
        assert total==23 and size==counts[group-1] and 1<=row<=size and 0<=hero<60 and 0<=old<60, (op,group,row,size,hero)
    assert set(e[1] for e in events)==set(range(1,24)),events
    def hits(op):
        return [e for e in events if e[0]==op]
    first=events[0]
    assert first[0]=="open" and first[5:]==(0,0),first
    page=hits("page")
    assert len(page)==2 and page[0][3]==first[3]+7 and page[1][3]==first[3],page
    steps=hits("step")
    assert steps[0][3]==first[4] and steps[1][3]==1,steps[:2]
    trial=hits("random")[0]
    assert trial[3]!=first[3]
    assert hits("preview")[0][1:]==trial[1:]
    assert hits("browse")[0][1:]==hits("return")[0][1:] and hits("browse")[0][5]!=trial[5]
    assert len(hits("cancel"))==1 and hits("cancel")[0][6]==0
    assert len(hits("open"))==3 and hits("open")[1][5:]==(0,0)
    chosen=hits("select")[0]
    assert chosen[5]==hits("open")[-1][5]==hits("open")[-1][6]
    skills=re.findall(r"PREVIEW page \d+ hero (\w+) skill (\d+)",log)
    assert len(skills)>=5 and skills[-1][1]=="6" and skills[-2][1]=="1" and skills[-1][0]==skills[-2][0],skills
    assert not list((qa/"SaveGames").glob("Hero_*.sav"))
    # The results, reasons and images change in the central column for each filter.
    panels=[]
    for p in sorted(shots.glob("search_08_group*")):
        with Image.open(p) as im:
            panels.append(im.crop((444,145,1022,962)).convert("RGB").resize((250,352)))
    assert len(panels)==23
    changes=[ImageStat.Stat(ImageChops.difference(a,b).convert("L")).mean[0] for a,b in zip(panels,panels[1:]+panels[:1])]
    assert min(changes)>2,changes
    print("PASS 23 filters, %d matching rows, wrap, paging, random choice, class and skill preview, keyboard, cancel and select. No save created."%sum(counts))


if __name__=="__main__":
    check(sys.argv[1])
