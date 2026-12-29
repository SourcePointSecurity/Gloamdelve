"""Verify the real controller's menu paths against an isolated in-game practice visit."""
from pathlib import Path
import re
import sys
from vigil_output import SAVED, verify

def check(name):
    log=(SAVED/(name+".log")).read_text(encoding="utf8",errors="replace")
    checks=[tuple(map(int,row)) for row in re.findall(r"RAFT live (\d+) level (\d+) points (\d+) build (\d+) floor (\d+)",log)]
    verify(name,(1920,1080),"frames")
    images=SAVED/("QA_"+name)/"Saved/Tour"
    expected=set(re.findall(r"^shot (\w+)",(Path(__file__).parent/"tours/vigil_raft.txt").read_text(),re.M))
    assert {i.stem for i in images.glob("*.png")}==expected
    assert len(checks)==16,checks
    before,arrive,b,deep,lower,back,wrap,*rest=checks
    assert before[0]==0 and arrive[:3]==(1,20,before[2]) and arrive[3]==0, checks
    assert b[3]==1 and b[1:3]==before[1:3], checks
    assert [s[4] for s in (deep,lower,back,wrap)]==[360,350,360,1],checks
    assert [s[1] for s in rest[:4]]==[40,80,120,150] and all(s[3]==1 for s in rest[:4]),checks
    assert all(s[2]>t[2] for t,s in zip([wrap]+rest[:3],rest[:4])),checks
    high=rest[3]
    assert [(s[3],s[1],s[2]) for s in rest[4:-1]]==[(2,*high[1:3]),(0,*before[1:3]),(1,*high[1:3]),(1,*high[1:3])],checks
    assert rest[-1][:3]==before[:3],checks
    print("PASS all 4 borrowed levels, 360 floor jumps, A/B/C build swaps and clear while on B, original hero points restored")
    print("States",checks)
    hits=re.findall(r"Gloam\.Practice: run [^\r\n]+",log)
    assert hits and "build B, floor 60" in hits[-1] and re.search(r"\b[1-9]\d* hits\b",hits[-1]), hits
    assert any(spell in hits[-1] for spell in ("Reef Bolt", "Coral Bed")), hits[-1]
    print("Damage run:",hits[-1][:300])
    from PIL import Image, ImageStat, ImageChops
    with Image.open(images/"raft_1_desk.png") as empty, Image.open(images/"raft_4_results.png") as board:
        area=(718,155,1848,870)
        change=ImageStat.Stat(ImageChops.difference(empty.crop(area).convert("RGB"),board.crop(area).convert("RGB")).convert("L")).mean[0]
        assert change > 4, ("Board still showing instructions",change)
    print("PASS damage board visibly replaced instructions",round(change,2))

if __name__=="__main__":
    check(sys.argv[1])
