"""Verify a Gloam.Catalogue export and build the offline player guides from that exact build."""
import argparse
from collections import Counter
import csv
import itertools
import json
import math
from pathlib import Path
import re

ROOT=Path(__file__).resolve().parents[1]
TABLES="heroes skills masteries crossroads gear foes regions reactions pairs".split()
BUTTONS=("RT","X","Y","RB","LB","LT","Reserve 1","Reserve 2")
TARGETS=dict(heroes=60,skills=480,masteries=1260,crossroads=180,gear=1720,foes=193,regions=72,reactions=45,pairs=3540)

def read(folder):
    data={}
    for t in TABLES:
        with (folder/(t+".tsv")).open(encoding="utf-8-sig",newline="") as fd:
            data[t]=list(csv.DictReader(fd,delimiter="\t",quoting=csv.QUOTE_NONE))
    # GloamRules::HitElement uses the catalogue element at rank 5 except for the hound.
    for s in data["skills"]:
        s["ranked"]="Ember" if s["id"]=="HoundCall" else s["element"]
        s["third"]=s["id"] in {"ArcKnife","ForgeBlow"}
    from release.bestiary import catalogue
    details={item["id"]:item for item in catalogue(True)["entries"]}
    photos=ROOT/"Docs"/"Portraits"/"foes.json"
    portraits=json.loads(photos.read_text(encoding="utf8")) if photos.exists() else {}
    for foe in data["foes"]:
        entry=details[foe["id"]]
        foe["portrait"]=foe["id"] in portraits
        assert entry["boss"]==(foe["boss"]=="1")
        assert entry["weapon"]["hide"]==foe["hide"]
        for key in ("counter","part","role","tell","signature","observation","regions"):
            foe[key]=entry.get(key,"")
        foe["weak"]=entry["weapon"]["weak"]
        foe["strong"]=entry["weapon"]["strong"]
    frames=json.loads((ROOT/"Docs"/"Atlas"/"arrivals.json").read_text(encoding="utf8"))
    assert [d["code"] for d in frames]==[d["id"] for d in data["regions"]]
    for region,frame in zip(data["regions"],frames):
        for key in ("event","state","floor","rooms","chests","traps","objects","secrets","style"):
            region[key]=frame[key]
    return data

def validate(data):
    def unique(values,what):
        values=list(values)
        dupes=[k for k,v in Counter(values).items() if v>1 or not k]
        if dupes:raise ValueError(f"{what} empty or duplicates {dupes[:12]}")
    for t in TABLES:
        table=data[t]
        assert len(table)==TARGETS[t],(t,len(table))
        assert all(None not in row and None not in row.values() for row in table),t
        for key in ("id","name"):
            if key in table[0]:unique((r[key] for r in table),t+" "+key)
    H={r["id"] for r in data["heroes"]}
    pairs=data["pairs"]
    assert {(p["first"],p["second"]) for p in pairs}==set(itertools.permutations(H,2)), "Missing directional pair"
    unique((p["icon"] for p in pairs),"calling seal")
    for pair in pairs:
        assert pair["title"].strip() and pair["knot"].strip(),pair
        assert pair["icon"]=="T_Icon_Calling_"+pair["first"]+pair["second"],pair
        assert .69<float(pair["spend"])<1.41 and .79<float(pair["hit"])<1.11 and abs(float(pair["gain"])-.7)<.0001,pair
        assert (ROOT/"Art"/"Export"/(pair["icon"]+".png")).is_file(),pair
    print("PASS 3,540 ordered class pairings, 3,540 matching seals and borrowed-skill modifiers")
    G={r["id"]:r for r in data["gear"]}
    S=data["skills"]
    unique((r['body'] for r in data["heroes"]),"hero bodies")
    unique((r['weapon'] for r in data["heroes"]),"starting weapons")
    unique((r[k] for k in ("path1","path2") for r in S),"path names")
    unique((r[k] for k in ("icon1","icon2") for r in S),"path ids")
    for h in data["heroes"]:
        hero=h["id"]
        w=G[h['weapon']]
        assert w['slot']=='Weapon' and hero in w['wearers'].split('|'),hero
        spells=[r for r in S if r["hero"]==hero]
        assert tuple(s["button"] for s in spells)==BUTTONS,hero
        assert [int(s["level"]) for s in spells]==[1]*6+[11,14],hero
        for s in spells:
            for k in ("name","effect","effect1","effect2","rank5","rank10","element","path1","path2"):
                assert s[k].strip(),(hero,k,s["id"])
            for k in ("cost","damage","cooldown","reach","radius","time","count"):
                assert math.isfinite(float(s[k])),(hero,k)
        nodes=[r for r in data["masteries"] if r["hero"]==hero]
        assert len(nodes)==21 and sum(n['keystone']!='None' for n in nodes)==3,hero
        assert len([r for r in data["crossroads"] if r["hero"]==hero])==3,hero
        for b in range(3):
            assert h["branch"+str(b+1)].strip(),hero
            assert sorted(int(n["tier"]) for n in nodes if int(n["branch"])==b)==list(range(7)),hero
    elements={s["element"] for s in S}
    assert len(elements)==10,elements
    expected={frozenset(a) for a in itertools.combinations(elements,2)}
    mix={frozenset((r["first"],r["second"])) for r in data["reactions"]}
    assert mix==expected,(mix-expected,expected-mix)
    assert all(s["hits"] in ("0","1") for s in S)
    assert all(s["opening"] in elements for s in S)
    assert {s["id"] for s in S if s["opening"]!=s["ranked"]}=={"HoundCall","SeedBurst","ArcKnife","ForgeBlow"}
    for h in data["heroes"]:
        attacks=[s for s in S if s["hero"]==h["id"] and s["hits"]=="1" and s["level"]=="1"]
        assert len(attacks)>=2 and attacks[0]["button"]=="RT",h
    assert all(r["effect"] and 0<=float(r["duration"])<=20 for r in data["reactions"])
    assert sum(r["boss"]=="1" for r in data["foes"])==96
    assert sum(r["boss"]=="0" for r in data["foes"])==97
    assert Counter(r["hide"] for r in data["foes"])==dict(Hard=88,Soft=57,Wrapped=48)
    counters={"Weight":("Hard","Wrapped"), "Point":("Wrapped","Soft"), "Edge":("Soft","Hard")}
    for r in data["gear"]:
        if r["slot"]=="Weapon":
            good,bad=counters[r["attack"]]
            assert r["match"].split()==[r["attack"],good,"+15%",bad,"-10%"],r["id"]
        else:
            assert not r["attack"] and not r["match"], r["id"]
    print("PASS direct attack notes for 535 weapons and all 193 creature hides")
    counts=Counter(r["slot"] for r in data["gear"])
    assert counts==dict(Weapon=535,Offhand=250,Helmet=166,Chest=167,Gloves=167,Boots=167,RingLeft=160,Amulet=108),counts
    made={p.stem for p in (ROOT/"Content"/"Meshes").glob("*.uasset")}
    for row in data["gear"]:
        assert row["wearers"] and set(row["wearers"].split("|"))<=H,row["id"]
        assert row["stats"],row
        assert (ROOT/"Content"/"Icons"/("T_Item_"+row["id"]+".uasset")).is_file(),row["id"]
        if row["slot"] in ("Weapon","Offhand","Helmet","Chest","Boots","Gloves"):
            assert row["mesh"] and any(row["mesh"]+tag in made for tag in ("","_HD","_LT")),row
        if row["slot"] in ("Helmet","Chest","Boots","Gloves"):
            assert row["mesh"].endswith("Crest_"+row["id"]),row
    for slots,n in (({"Weapon"},535),({"Offhand"},250),({"Helmet","Chest","Gloves","Boots"},667)):
        mesh_names=[r["mesh"] for r in data["gear"] if r["slot"] in slots]
        unique(mesh_names,"equipment mesh")
        assert len(mesh_names)==n
    print("PASS 535 weapons, 250 off-hands, 667 distinct armour castings with matching exported art")
    print("PASS 60 classes, 60 bodies, 60 starters, 480 actives, 960 paths, 1260 masteries, 180 crossroads, 45 reactions")
    print("PASS 72 regions, 360 floors, 96 bosses, 97 ordinary enemy types")
    print("PASS",sum(counts.values()),"item bases",dict(counts))
    for slot in ("Weapon","Offhand"):
        print(slot,len({r["mesh"] for r in data["gear"] if r["slot"]==slot}),"distinct plain-tier held mesh keys")

def label(row):
    return row["name"].removeprefix("The ")

def button(skill):
    return skill["button"] if skill["level"]=="1" else "Level "+skill["level"]

def guide(data):
    lines=[
        "# Gloamdelve class and skill guide","",
        "**Press L3 or F2 on the roster** to find a hero by element, starter weapon, speed, durability or attack style. Choose a filter with left or right. Press Y to inspect a match or X to suggest another. Press A to highlight that hero on the roster. B restores your previous choice.","",
        "A class determines your starting weapon, resource, eight active skills and three mastery branches. Pick a portrait and press Y to inspect its skills before starting a save. Use LT and RT to browse skills, LB and RB to change class, and R3 to turn on the animated model. Press L3 or P to cycle between the skill overview, its two paths and your mastery keystones.","",
        "Six attacks and spells start on the controller. Learn two more at levels 11 and 14 and assign them in Skills. At skill rank 6, choose one of two paths. At hero level 30, a second calling lets you borrow three skills from another class.","",
        "[Open the illustrated field guide](FIELD_GUIDE.html) for skill costs, upgrades, masteries, gear, elemental reactions and enemy lists.","",
        "## Xbox quick reference","",
        "| Class | RT | X | Y | RB | LB | LT | Level 11 | Level 14 |",
        "|---|---|---|---|---|---|---|---|---|"]
    def get(t,h):
        return [r for r in data[t] if r["hero"]==h["id"]]
    def cell(x):return x.replace("|",r"\|").replace("\n"," ")
    def row(*s):return "| "+" | ".join(map(cell,s))+" |"
    for h in data["heroes"]:
        a=re.sub(r"[^\w -]","",label(h).lower()).replace(" ","-")
        lines.append(row(f"[{label(h)}](#{a})",*[s["name"] for s in get("skills",h)]))
    gear={x["id"]:x["name"] for x in data["gear"]}
    for h in data["heroes"]:
        lines.extend(["","## "+label(h),"",h["role"],"",
            f"**{h['gauge']}** powers this class. Start with **{gear[h['weapon']]}**. Mastery branches are {h['branch1']}, {h['branch2']} and {h['branch3']}.","",
            row("Button or unlock","Skill","Element","Effect"),"|---|---|---|---|"])
        spells=get("skills",h)
        for s in spells:
            kind=s["opening"]
            if kind!=s["ranked"]:
                if s["third"]:kind+=", "+s["ranked"]+" on every third strike"
                kind+=". "+s["ranked"]+" from rank 5"
            lines.append(row(button(s),"**"+s["name"]+"**",kind,s["effect"]))
        lines.extend(["","### Skill paths","",row("Skill","First path","Second path"),"|---|---|---|"])
        for s in spells:
            lines.append(row(s["name"],*[f"**{s['path'+k]}** {s['effect'+k]}" for k in "12"]))
        lines.extend(["","### Crossroads",""])
        for r in get("crossroads",h):lines.append(f"- **{r['name']}** {r['effect']}")
        lines.extend(["","[Back to the controller chart](#xbox-quick-reference)"])
    return "\n".join(lines)+"\n"

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("export",type=Path,help="Saved/Catalogue from the Unreal run")
    p.add_argument("--write",action="store_true",help="Rebuild both player guides")
    args=p.parse_args()
    data=read(args.export)
    validate(data)
    if not args.write:return
    docs=ROOT/"Docs"
    docs.mkdir(exist_ok=True)
    html=(ROOT/"Tools"/"vigil_field.html").read_text(encoding="utf-8-sig")
    script=(ROOT/"Tools"/"guide_controller.js").read_text(encoding="utf-8-sig")
    assert html.count("__CONTROLLER__")==1 and "</script>" not in script
    html=html.replace("__CONTROLLER__",script)
    for token,name in (("__OUTFIT__","guide_outfit.js"),("__KIT_STYLE__","guide_outfit.css"),("__REACT__","guide_reactions.js"),("__REACT_STYLE__","guide_reactions.css"),("__VIEWS__","guide_views.js"),("__VIEW_STYLE__","guide_views.css")):
        snippet=(ROOT/"Tools"/name).read_text(encoding="utf-8-sig")
        assert html.count(token)==1 and "</script>" not in snippet and "</style>" not in snippet
        html=html.replace(token,snippet)
    assert html.count("__CATALOGUE__")==1
    tables=json.dumps(data,ensure_ascii=False,separators=(",",":")).replace("<",r"\u003c")
    (docs/"FIELD_GUIDE.html").write_bytes(html.replace("__CATALOGUE__",tables).encode("utf-8"))
    (docs/"CLASSES.md").write_bytes(guide(data).encode("utf-8"))
    print("Wrote Docs/FIELD_GUIDE.html and Docs/CLASSES.md")

if __name__=="__main__":main()
