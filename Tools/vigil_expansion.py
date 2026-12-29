"""Check actual controller events, screenshots and postconditions in the 2.0 live tests."""
import argparse
from pathlib import Path
import re
from PIL import Image, ImageChops, ImageStat

from vigil_output import SAVED, verify


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("label")
    p.add_argument("case", choices=("stars","rally","attributes","seals"))
    label, case = vars(p.parse_args()).values()
    source = SAVED / (label+".log")
    folder = SAVED / ("QA_"+label) / "Saved/Tour"
    log = source.read_text(encoding="utf8", errors="replace")
    verify(label,(1920,1080),"frames")
    assert not re.search(r"Invalid material \[|Failed to find object|Fatal error:",log), source
    capture = re.findall(r"TOUR > shot (\w+)",log)
    assert sorted(capture)==sorted(path.stem for path in folder.glob("*.png")),capture
    def changes(first,second,region):
        with Image.open(folder/(first+".png")) as a, Image.open(folder/(second+".png")) as b:
            assert ImageStat.Stat(ImageChops.difference(a.crop(region).convert("RGB"),b.crop(region).convert("RGB")).convert("L")).mean[0]>.32,(first,second,"unchanged preview")
    if case=="seals":
        assert len(capture)==10, capture
        assert "TIDESEAL no approach" not in log
        ready=re.findall(r"TIDESEAL ready floor \d+ seed (-?\d+) crate \d+ verb Open for ward +/ +Smash to (\w+)",log)
        opening=re.findall(r"TIDESEAL open floor \d+ seed (-?\d+) ward ([\d.]+) -> ([\d.]+) life ([\d.]+)", log)
        smashed=re.findall(r"TIDESEAL smash floor \d+ seed (-?\d+) pulse (\d+) targets (\d+) eligible (\d+)",log)
        spent=re.findall(r"TIDESEAL absent or spent floor \d+ seed (-?\d+)",log)
        assert [v for _,v in ready]==["root","chill","root","weaken","expose"],ready
        assert len(opening)==1 and opening[0][0]==ready[0][0],opening
        _,before,after,life=opening[0]
        assert abs(float(after)-max(float(before),float(life)*.15))<.03 and float(after)>0,opening
        assert [v[0] for v in smashed]==[v[0] for v in ready[1:]] and spent==[v[0] for v in ready], (ready,smashed,spent)
        for idx,(seed,kind,count,total) in enumerate(smashed):
            assert int(kind)==idx and 0<int(count)<=6 and int(count)==min(6,int(total)),smashed
        assert "tap Gamepad_FaceButton_Bottom" in log
        print("PASS five one-time seals, A for ward and four regional pulses",opening,smashed)
    if case=="attributes":
        info=re.findall(r"TOUR stats (\d+) points (\d+) filings (\d+) familiar (\d+) vigor",log)
        assert len(info)==27 and len(capture)==26,(len(info),len(capture))
        rows={name.removeprefix("aurora_attributes_"):list(map(int,entry)) for name,entry in zip(capture,info)}
        assert [rows[k][0] for k in ("empty","before","two","last","spent","price","cancel","insight")]==[0,12,2,1,0,0,0,123],rows
        assert [rows[k][3] for k in ("before","two","last","spent")]==[5,15,16,17],rows
        assert rows["price"]==rows["confirm"]==rows["cancel"] and rows["price"][1]>=500,rows
        assert [rows[k][2] for k in ("familiar","rest","follow")]==[0,5,1],rows
        names=["insight","vigor","clarity","reflex","fortune","fortitude","spirit","might","cunning","discipline","agility","bond","familiar","rest","follow"]
        for a,b in zip(names,names[1:]):
            changes("aurora_attributes_"+a,"aurora_attributes_"+b,(920,126,1837,420))
        print("PASS 12 distinct attribute forecasts, 10+1+1 points, refund cancel, familiar rest and return")
    if case=="stars":
        info=re.findall(r"FITTING stars helmet (-?\d+) chest (-?\d+) damage ([\d.]+)",log)
        assert len(capture)==5 and "FITTING 8 signed items ready" in log
        assert [(int(x),int(y)) for x,y,v in info]==[(0,-1),(0,0),(0,2)],info
        assert all(float(v)>0 for x,y,v in info)
        for a,b in zip(capture,capture[1:4]):
            changes(a,b,(1393,112,1860,980))
        print("PASS 8 signed items, a linked Lantern pair and replacement with Chalice",info)
    if case=="rally":
        rows=re.findall(r"RALLY (\w+) ([^\r\n]+?) targets (\d+) hits (\d+) ward ([\d.]+) cooldown ([\d.]+)",log)
        assert len(capture)==9 and [row[0] for row in rows]==["Pip","Bracken","Cinder","Rill","Vesper"],rows
        choices=re.findall(r"FITTING familiar (\d)",log)
        assert choices==list("012345"),choices
        chunks=log.split("FITTING familiar ")[1:]
        for i,chunk in enumerate(chunks):
            assert "RALLY " not in chunk.split("TOUR > down Gamepad_FaceButton_Bottom")[0],i
            assert chunk.count("TOUR > down Gamepad_FaceButton_Bottom")==2,i
            assert chunk.count("RALLY ")==(i<5),i
        assert float(rows[0][4])>0,rows
        for row,limit in zip(rows[1:],(4,5,5,3)):
            assert 0<int(row[3])<=int(row[2])<=limit and float(row[5])>=9, row
        print("PASS 5 pet abilities, single taps, repeated holds, rest and active cooldowns",rows)


if __name__=="__main__":
    main()
