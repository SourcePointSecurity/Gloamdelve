"""Create the quick-reference sheet directly from the live spell and class tables."""
from pathlib import Path
import sys

# The archived Reach tables cover 30 callings only. The normal entry point
# uses the same in-game TSV export as the current illustrated field guide.
if __name__ == "__main__" and "--legacy" not in sys.argv:
    from vigil_catalogue import main
    main()
    raise SystemExit(0)

from vigil_pad import kits, SOURCE
from reach_heroes import CASES, element, words
from reach_patterns import PATTERNS
from reach_build import TALENTS,gear
import re

PLAY=[
    "Cast beams, pools and wards from range.",
    "Stand your ground with a maul, charges and shockwaves.",
    "Hunt behind a hound with arrows, snares and a harpoon.",
    "Dodge between targets with knives and explosive lamps.",
    "Deploy turrets and clockwork allies.",
    "Use water, ice and waves to control the battlefield.",
    "Swing a heavy hammer through fire and steam.",
    "Bind targets with thorn patches and spread seeds.",
    "Fight on the move with lightning and blades.",
    "Collect souls to fuel rites and spectral attacks.",
]
KEYS=["RT","X","Y","RB","LB","LT","Level 11","Level 14"]
def data():
    source = "\n".join((SOURCE / "Rules" / name).read_text(encoding="utf-8-sig") for name in ("GloamTables.cpp","GloamVigilSpells.inl"))
    first={s:(e,n,b) for s,e,n,b in re.findall(r'MakeSpell\(EGloamSpell::(\w+), EGloamElement::(\w+),[^\n]+\n\s*LOCTEXT\("[^"]+",\s*"([^"]+)"\),\s*LOCTEXT\("[^"]+",\s*"([^"]+)"',source)}
    heroes=[]
    for i,(k,ids) in enumerate(kits().items()):
        play=PLAY[i] if i<10 else CASES[i-10][7]+". "+CASES[i-10][8]
        cards=[]
        for j,s in enumerate(ids):
            if i<10:
                e,n,b=first[s]
            else:
                e=element(i-10,j)
                n=words(s)
                form=CASES[i-10][-1].split()[j].split(':')[0]
                b=PATTERNS[form][7]
            cards.append((KEYS[j],n,e,b))
        heroes.append((k,play,cards))
    return heroes

def run():
    out=["# Gloamdelve class and skill guide","",
         "Choose one of 60 classes. Each starts with six active skills. Learn two more at levels 11 and 14 and assign them in Skills. At level 30, a second calling lets you borrow three skills from another class.",
         "","## Xbox quick reference","","| Class | RT | X | Y | RB | LB | LT | Level 11 | Level 14 |","|---|---|---|---|---|---|---|---|---|"]
    heroes=data()
    for name,desc,cards in heroes:
        out.append("| ["+name+"](#"+name.lower()+") | "+" | ".join(c[1] for c in cards)+" |")
    for pos,(name,desc,cards) in enumerate(heroes):
        out.extend(["","## "+name,"",desc,""])
        if pos>=10:
            crew=CASES[pos-10]
            perks=TALENTS[pos-10]
            out.extend(["Start with **"+words(gear(pos-10)[0])+"**. Build "+crew[1]+" and specialize in "+crew[2]+" and "+crew[3]+".","",
                        "| Mastery | "+crew[4]+" | "+crew[5]+" | "+crew[6]+" |","|---|---|---|---|",
                        "| Keystone | "+perks[0]+" | "+perks[2]+" | "+perks[3]+" |","",
                        "**"+perks[0]+"** "+perks[1],""])
        out.extend(["| Button or unlock | Skill | Element | Effect |","|---|---|---|---|"])
        for a,b,c,d in cards:out.append(f"| {a} | **{b}** | {c} | {d} |")
        if pos>=10:
            out.extend(["","| Skill | First path | Second path |","|---|---|---|"])
            for j,entry in enumerate(crew[-1].split()):
                form,spell=entry.split(":")
                pa,ba,pb,bb=PATTERNS[form][8:]
                left=crew[4+j%3]+" "+pa
                right=crew[4+(j+2)%3]+" "+pb
                out.append(f"| {words(spell)} | **{left}** {ba} | **{right}** {bb} |")
        out.extend(["","[Back to the controller chart](#xbox-quick-reference)"])
    legacy = SOURCE.parents[1] / "Saved" / "CLASSES_REACH.md"
    legacy.parent.mkdir(exist_ok=True)
    legacy.write_text("\n".join(out)+"\n",encoding="utf8")
if __name__=="__main__":run()
