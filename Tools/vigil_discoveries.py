"""Verify paid discoveries and double reactions on copies in a seeded daily dive."""
from pathlib import Path
import re
import sys
from PIL import Image, ImageChops, ImageStat

root=Path(__file__).resolve().parents[1]/"Saved"
name=sys.argv[1]
daily=sys.argv[2:]==['daily']
data=(root/(name+".log")).read_text(encoding="utf8")
shots=root/("QA_"+name)/"Saved/Tour"
pictures=sorted(shots.glob("*.png"))
assert len(pictures)==(3 if daily else 9)
for path in pictures:
    with Image.open(path) as shot:
        assert shot.size==(1920,1080) and ImageStat.Stat(shot.convert("L")).stddev[0]>14,path
unlocks=re.findall(r"DISCOVERY (\d+) (.+?) quality (\d+) filings (\d+)",data)
events=re.findall(r"REACTION (.+?), \+(\d+) percent credit (\d)",data)
books=re.findall(r"PAIRBOOK found (\d+) daily (\d) scale ([\d.]+) lenses (\d+)",data)
print("Direct combinations",events)
print("New discoveries",unlocks)
print("Guide",books)
assert not re.search(r"Error: |Ensure condition failed|Fatal error|Assertion failed",data)
if daily:
    assert len(events)==2 and all(r==("Flashpoint","72","1") for r in events)
    assert not unlocks and len(books)==1 and books[0][:3]==("1","1","2.00")
    assert re.search(r"Dive on, hero lent, .* 1 kinds of reaction, twist Bad Chemistry",data)
    assert "Dive off, hero own" in data
    print("PASS two orders, one score, doubled bonus and no personal progress for a borrowed daily hero")
else:
    assert events[0]==("Flashpoint","36","0")
    assert events[1:]==[("Detonation","38","1"),("Flashpoint","36","1"),("Riptide","18","1"),("Thunderclap","16","1"),("Steam","20","1"),("Steam","20","1")],events
    assert len(unlocks)==5 and [int(r[0]) for r in unlocks]==[1,2,3,4,5]
    assert len({r[1] for r in unlocks})==5 and [int(r[2]) for r in unlocks]==[0,0,0,0,1]
    assert len(books)==2 and books[0][:3]==("0","0","1.00") and books[1][:3]==("5","0","1.00")
    assert int(books[1][-1])==int(books[0][-1])+1,books
    jump=re.findall(r"PAIRBOOK untried (.+)",data)
    assert len(jump)==1 and jump[0].strip() not in {r[1] for r in unlocks}
    with Image.open(shots/"pairs_7_book.png") as a, Image.open(shots/"pairs_8_missing.png") as b:
        box=(1205,200,1820,970)
        assert ImageStat.Stat(ImageChops.difference(a.crop(box).convert("RGB"),b.crop(box).convert("RGB")).convert("L")).mean[0]>3
    print("PASS no credits for a summon, all five discoveries, one lens, reverse order and Y to",jump[0])
