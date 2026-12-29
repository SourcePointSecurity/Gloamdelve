"""Check Small on a simulated low-VRAM start on a discrete card."""
import re
import sys
from vigil_output import SAVED, verify

name=sys.argv[1]
verify(name,(1920,1080),"frames")
text=(SAVED/(name+".log")).read_text(encoding="utf-8",errors="replace")
assert "low available VRAM uses fallback geometry" in text
assert not re.search(r"Virtual Shadow Map Page Pool overflow|Picture quality: .*(?:can only change at start|does not exist)|Invalid material \[|missing usage flag",text)
samples=re.findall(r"SAMPLING AA (\d+), anisotropy (\d+), TSR history (\d+), mip bias (-?\d+)",text)
levels=re.findall(r"QUALITY level (\w+) .*?window (\d+)x(\d+) at ([\d.]+) percent.*?average ([\d.]+) ms",text)
assert len(samples)==len(levels)==4,(levels,samples)
assert all(aa=="4" and aniso=="16" and int(history)>=100 and bias=="0" for aa,aniso,history,bias in samples)
assert all(name=="Small" and int(w)==1920 and int(h)==1080 and float(p)>=99.9 for name,w,h,p,t in levels),levels
print("PASS fallback lighting, native 1080 input with TSR and 16x filtering",levels)
