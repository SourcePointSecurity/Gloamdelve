"""Read back the local frame cap written by the in-game menu."""
import re
import sys
from vigil_output import SAVED,verify
label=sys.argv[1]
verify(label,(1920,1080),"frames")
log=(SAVED/(label+".log")).read_text(encoding="utf8",errors="replace")
seen=re.findall(r"FRAMECAP saved (\d+)",log)
assert seen==["144","0","30","45","60"],seen
found=list((SAVED/("QA_"+label)).rglob("GameUserSettings.ini"))
assert any(re.search(r"^FrameRateLimit=60(?:\.0+)?\s*$",p.read_text(encoding="utf-8-sig",errors="ignore"),re.M) for p in found),found
print("PASS Options D-pad wrap and confirm, saved 60fps preference",seen)
