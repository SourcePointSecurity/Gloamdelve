"""Extract ordinary map seeds where an optional event actually had space."""
from pathlib import Path
import re
import sys
data=Path(sys.argv[1]).read_text(encoding="utf-8-sig", errors="replace")
rows=re.split(r"TOUR > Gloam\.Regions\.Go (\w+) (\d+) (-?\d+)",data)[1:]
seen={}
for key, floor, seed, words in zip(*[iter(rows)]*4):
    m=re.search(r"Atlas vigil SM_Vigil_(\w+) floor (\d+) path (\d+) lit 0",words)
    if m:
        assert (key, floor)==m.groups()[:2]
        seen.setdefault(m[3],[]).append((key,floor,seed))
print("Sites found", seen)
assert set(seen) >= {"1","4"}
