"""Check discovery gates, contextual shortcuts, journal paging and both input modes."""
import re
import sys

from vigil_output import SAVED, verify

name = sys.argv[1]
verify(name, (1920, 1080), "frames")
log = (SAVED / (name + ".log")).read_text(encoding="utf-8", errors="replace")
pages = re.findall(r"BOOK leaf (\d) id (\w+) index (\d+) notes (\d) known (\d)", log)
changes = re.findall(r"BOOK toggled (\w+) notes (\d)", log)
print("Opened pages", pages)
print("Toggles", changes)
assert len(pages) == 8, pages
local = pages[0]
assert local[0] == "1" and local[1].startswith("Region_") and local[3:] == ("1", "1")
assert pages[1][0:2] == ("0", "Foe_BrassUsher") and pages[1][3:] == ("1", "1")
assert pages[2] == local and pages[1] == pages[3]
assert pages[4][1] == pages[5][1] == "Foe_OldMeridian"
assert pages[4][3:] == ("0", "0") and pages[5][3:] == ("0", "1")
assert pages[6][1] == "Foe_SunBelow" and int(pages[6][2]) > 96 and pages[6][3:] == ("0", "1")
assert pages[7] == local
assert changes == [(local[1], "0"), ("Foe_BrassUsher", "0"), ("Foe_BrassUsher", "1"),
                   ("Foe_OldMeridian", "1"), ("Foe_SunBelow", "1")]
assert len(re.findall("TOUR > shot inspect_", log)) == 14
print("PASS foe, region, return, hidden, first and late boss, keyboard")
