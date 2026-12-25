"""Writes the fitting table and the colours of the classes from art4b_armour_wear.py into Source/Gloamdelve/Hero/GloamVisibleGear.cpp. Plain python."""
import os
import re

HERE = os.path.dirname(os.path.abspath(__file__))
FILE = os.path.join(HERE, "..", "..", "Source", "Gloamdelve", "Hero", "GloamVisibleGear.cpp")
with open(os.path.join(HERE, "art4b_armour_wear.py"), encoding="utf-8") as f:
    text = f.read()
space = {}
exec(text[text.index("FIT = {"):text.index("OWN = {}")] + text[text.index("LIVERY = {"):], space)
CLASSES = ("Wizard", "Bellwarden", "Harrier", "Wickblade", "Clockwright")          # the order of EGloamHeroClass
PLACES = ("Head", "Shoulder", "Chest", "Glove", "Hand", "Boot", "Foot", "Belt", "Back", "Lantern")
out = ["\tconst FFit Fits[%d][PlaceCount] = {" % len(CLASSES)]
for c in CLASSES:
    out.append("\t\t{   // %s" % c)
    for p in PLACES:
        s, o = space["FIT"][c][p]
        out.append("\t\t\t{ FVector(%.3f, %.3f, %.3f), FVector(%.2f, %.2f, %.2f) },   // %s" % (*s, o[0], -o[1] + 0.0, o[2], p))
    out.append("\t\t},")
out += ["\t};", "", "\tstruct FLivery { FLinearColor Cloth; FLinearColor Linen; };", "\tconst FLivery Liveries[%d] = {" % len(CLASSES)]
for c in CLASSES:
    a, b = space["LIVERY"][c]
    out.append("\t\t{ FLinearColor(%.3ff, %.3ff, %.3ff), FLinearColor(%.3ff, %.3ff, %.3ff) },   // %s" % (*a, *b, c))
out.append("\t};")
with open(FILE, encoding="utf-8") as f:
    code = f.read()
code = re.sub(r"(// FIT TABLE BEGINS\n).*?(\t// FIT TABLE ENDS)", lambda m: m[1] + "\n".join(out) + "\n" + m[2], code, flags=re.S)
with open(FILE, "w", encoding="utf-8", newline="\n") as f:
    f.write(code)
print("written", len(out), "lines")
