"""Build a local, offline QA atlas using the original Unreal captures.
Run after the two arrival tours. No screenshot, texture or sound is copied.

    python Tools/atlas_gallery.py Saved/VigilTidesOne.log Saved/VigilTidesTwo.log
    python Tools/atlas_gallery.py --live Saved/VigilTidesOne.log
"""
from argparse import ArgumentParser
from pathlib import Path
from urllib.parse import quote
import csv
import json
import os
import re
import wave

from atlas_review import ROOT, SRC, arrivals, material_icons, regions, require, text


def rows(markdown, heading):
    section = markdown.split("## " + heading, 1)[1].split("\n## ", 1)[0]
    return [line.strip().strip("|").strip().split(" | ")
            for line in section.splitlines() if line.startswith("|")][2:]


def score_chapters():
    """Check player bookmarks against the actual in-game synth render and guide."""
    folder = ROOT / "Docs/Audio"
    with wave.open(str(folder / "Gloamdelve-Atlas.wav"), "rb") as audio:
        require(audio.getnchannels() == 2 and audio.getsampwidth() == 2, "Unexpected score format")
        duration = audio.getnframes() / audio.getframerate()
    with (folder / "AtlasChapters.csv").open(encoding="utf-8-sig", newline="") as stream:
        marks = list(csv.DictReader(stream))
    guide = rows(text(ROOT / "Docs/ATLAS.md"), "Music and ambient sound")
    names = dict(re.findall(r'case EGloamBiome::(\w+):\s*return LOCTEXT\("\w+",\s*"([^"]+)"\)',
                            text(SRC / "Rules/GloamTables.cpp")))
    require(len(guide) == len(marks) == 5 and float(marks[0]["Seconds"]) == 0, "Missing score chapters")
    entries = []
    for (stamp, region, floor, voices), mark in zip(guide, marks):
        when = float(mark["Seconds"])
        seconds = round(when)
        require((not entries or entries[-1]["start"] < when) and 0 <= when < duration, "Invalid score bookmark")
        require(stamp == f"{seconds//60}:{seconds%60:02}" and floor == mark["Floor"] and
                region == names[mark["Region"]], "Score guide differs from the rendered preview")
        entries.append(dict(start=when, name=region, seconds=stamp, floor=int(floor), voices=voices,
                            bpm=round(float(mark["BPM"])), meter=int(mark["Meter"])))
    return entries


def forecasts(codes):
    """Read both the initial hand-written rules and the Atlas macro calls."""
    by_region = {k: {} for k in codes}
    for suffix in ["", "Lands"]:
        body = text(SRC / ("Rules/GloamConditionRows" + suffix + ".cpp"))
        pattern = (r'Row\.Id = TEXT\("(\w+)"\);[^\n]+Row\.Biome = EGloamBiome::(\w+);'
                   r'\s*Row\.Name = LOCTEXT\("\w+",\s*"([^"]+)"\);[^\n]+'
                   r'\s*Row\.Line = LOCTEXT\("\w+",\s*"([^"]+)"\)')
        for key, region, title, advice in re.findall(pattern, body):
            by_region[region][key] = [title, advice]
    body = text(SRC / "Rules/GloamConditionRowsAtlas.cpp")
    pattern = r'GLOAM_CURRENT\((\w+),\s*"([^"]+)",\s*(\w+),[^\n]+\s*"([^"]+)",'
    for region, title, key, advice in re.findall(pattern, body):
        by_region[region][key] = [title, advice]
    for k, values in by_region.items():
        require(len(values) == 3, "Missing condition in " + k)
    return by_region


def keeper_loot(parts):
    """Read signatures and trophy mappings from the tables used by the chart."""
    book = text(SRC / "Rules/GloamTables.cpp") + text(SRC / "Rules/GloamSeaBestiary.inl")
    names = dict(re.findall(r'MakeFoe\(EGloamFoeKind::(\w+),\s*LOCTEXT\("\w+",\s*"([^"]+)"\)', book))
    cases = text(SRC / "Rules/GloamParts.cpp").split("EGloamPart GloamParts::OfBoss(")[1].split("}")[0]
    tokens = dict(re.findall(r'case EGloamFoeKind::(\w+):\s*return EGloamPart::(\w+)', cases))
    profile = {k: (place, kind) for k, place, kind in re.findall(
        r'EKind::(\w+), EGloamBiome::(\w+), EGloamElement::(\w+)', text(SRC / "Foes/GloamGatekeepers.cpp"))}
    signature = dict(re.findall(r'case EGloamFoeKind::(\w+):\s*return \{ EGloamElement::(\w+)',
                                text(SRC / "Foes/GloamBossMoods.cpp")))
    signature["OldMeridian"] = "Force"  # LookOf default
    signature.update({k: kind for k, (_, kind) in profile.items()})
    require(len(tokens) == len(set(tokens.values())) == 96 and tokens.keys() == signature.keys(),
            "Keeper or trophy mismatch")
    trophies = {names[k]: dict(name=names[k], element=signature[k], part=parts[token],
                               icon="T_Icon_Part_" + token) for k, token in tokens.items()}
    present = {names[k]: place for k, (place, _) in profile.items()}
    present.update({names["MayorOfTin"]: "Town", names["TheDream"]: "Maw"})
    return trophies, present


def references(codes):
    names = dict(re.findall(r'case EGloamBiome::(\w+):\s*return LOCTEXT\("\w+",\s*"([^"]+)"\)',
                            text(SRC / "Rules/GloamTables.cpp")))
    parts = dict(re.findall(r'case EGloamPart::(\w+):\s*return LOCTEXT\("\w+",\s*"([^"]+)"\)',
                            text(SRC / "Rules/GloamParts.cpp").split("FText GloamParts::Name(")[1].split("}")[0]))
    trophies, homes = keeper_loot(parts)
    roaming = [r for name, r in trophies.items() if name not in homes]
    stations = text(SRC / "World/GloamWaystations.cpp")
    tools = {place: [one, two] for place, one, two in re.findall(r'B::(\w+), U::(\w+), U::(\w+)', stations)}
    verbs = dict(re.findall(r'SM_Station_(\w+)"\), LOCTEXT\("Use\w+", "([^"]+)"\)', stations))
    require(len(verbs) == 18 and len(roaming) == 6, "Missing waystation tool or roaming keeper")
    forecast = forecasts(codes)
    guide = text(ROOT / "Docs/ATLAS.md")
    # Use only the first passage players see on arrival. Later field book
    # entries and personal stories still need discovering in the game.
    primary_hazards = {
        "DrownedHalls": "Volt coils", "KelpGardens": "Snares", "BoilerDeeps": "Steam vents",
        "GlassReef": "Glass shards", "StarVault": "Rifts", "InkArchive": "Ink hands",
        "FrostedPumps": "Falling ice", "Town": "Trams and leaks", "Maw": "Gulps and sour pools",
        "Salt": "Swinging booms", "Rootwell": "Root loops and tap roots",
    }
    kinds = {"Vent": "steam vents", "Shards": "glass shards", "Ice": "falling ice", "Snare": "snares",
             "InkHand": "ink hands", "Rift": "rifts"}
    pairs = re.findall(r"case B::(\w+):\s*return bOther \? H::(\w+) : H::(\w+);",
                       text(SRC / "World/GloamHazards.cpp"))
    primary_hazards.update({place: kinds[early].capitalize() + " → " + kinds[late] for place,late,early in pairs})
    require(primary_hazards.keys() == set(codes), "Missing hazard profile")
    openings = dict(re.findall(r'GLOAM_REGION\((\w+),\s*\w+,\s*"[^"]+",\s*"([^"]+)",',
                               text(SRC / "Rules/GloamFieldBookTexts.cpp")))
    require(openings.keys() == set(codes), "Missing journal entry")
    lands = rows(guide, "New destinations")
    require([r[0] for r in lands] == [names[k] for k in codes[11:]], "Atlas guide is out of date")
    rivals = {}
    for first, a, second, b in rows(guide, "Returning to a region"):
        rivals.update({first: a, second: b})
    require(len(rivals) == 30, "Rival count")
    data = {}
    for i, (k, icon) in enumerate(zip(codes, material_icons(codes))):
        name = names[k]
        item = parts[icon[len("T_Icon_Part_"):]]
        top = {"Town": "The Mayor of Tin", "Maw": "The Dream"}.get(k, "Rotating boss")
        threats = conditions = ""
        if i >= 11:
            _, top, label, threats, conditions = lands[i - 11]
            require(item == label, "Atlas guide material mismatch for " + name)
            require(threats == primary_hazards[k], "Atlas hazard mismatch for " + name)
        outlook = ", ".join(title for title, _ in forecast[k].values())
        require(not conditions or conditions == outlook, "Forecast mismatch at " + name)
        instrument = [[re.sub(r"(?<=[a-z])([A-Z])", r" \1", t), " ".join(verbs[t].split())] for t in tools[k]]
        rival = rivals.get(name, "")
        for keeper in (top, rival):
            if keeper and keeper != "Rotating boss":
                require(homes.get(keeper) == k, "Guide keeper mismatch at " + name)
        data[k] = dict(id=i + 1, code=k, name=name, item=item, icon=icon, boss=top,
                       rival=rival, hazards=primary_hazards[k], conditions=outlook, outlook=forecast[k],
                       opening=openings[k],
                       instruments=instrument, first=[trophies[top]] if top in trophies else roaming,
                       returning=[trophies[rival]] if rival else [])
    require({r["name"] for d in data.values() for r in d["first"] + d["returning"]} == trophies.keys(),
            "A trophy is not found on any route")
    return data



def log_labels(enum):
    definition = text(SRC / "GloamTypes.h").split("enum class EGloam" + enum + " : uint8", 1)[1]
    names = [s.strip() for s in definition.split("{", 1)[1].split("Count UMETA", 1)[0].split(",") if s.strip()]
    labels = dict(re.findall(r'case EGloam' + enum + r'::(\w+):\s*return LOCTEXT\("\w+",\s*"([^"]+)"\)',
                             text(SRC / "Rules/GloamTables.cpp")))
    return [labels.get(k, re.sub(r"(?<=[a-z])([A-Z])", r" \1", k)) if k != "None" else "" for k in names]


def below_labels(enum):
    definition = text(SRC / "Rules/GloamBelowSave.h").split("enum class EGloam" + enum + " : uint8", 1)[1]
    names = definition.split("{", 1)[1].split("Count", 1)[0].split(",")
    words = {"None": "", "Walk": "", "Falling": "Falling floor", "Barge": "Barge journey"}
    return [words.get(name.strip(), name.strip()) for name in names if name.strip()]


def collect(paths, page, live):
    codes = regions()
    arrivals(codes, paths, live)
    data = references(codes)
    styles, events = log_labels("FloorStyle"), log_labels("Event")
    journeys, mechanisms = below_labels("Journey"), below_labels("MachineKind")
    def link(file):
        require(file.is_file(), "Missing " + str(file))
        return quote(Path(os.path.relpath(file.resolve(), page.parent.resolve())).as_posix(), safe="/.")
    pictures = {}
    for path in paths:
        folder = path.parent / ("QA_" + path.stem) / "Saved/Tour"
        if not folder.is_dir() and not live:
            folder = path.parent
        for photo in folder.glob("*_region_*.png"):
            pictures[photo.stem] = photo
        for block in text(path).split("TOUR > Gloam.Regions.Go ")[1:]:
            code, depth = block.splitlines()[0].split()[:2]
            capture = re.search(r"TOUR > shot ((?:vigil|aurora)_region_\d+_\w+)", block)
            seed = re.search(r"Atlas checked \w+ floor \d+ seed (-?\d+)", block)
            if live and (not seed or not capture or capture[1] not in pictures):
                continue
            require(capture and seed and capture[1] in pictures, "No verified capture at " + code)
            expected = data[code]
            require(capture[1].endswith(f"_{expected['id']:02}_{code}"), "Unexpected frame " + capture[1])
            metrics = re.search(r"Plan of floor \d+, seed -?\d+: (\d+ x \d+).*?journey (\d+), machine (\d+), "
                                r"state (\w+), cells (\w+),"
                                r".*?rooms (\d+) \w+, chests (\d+) \w+, hazards (\d+) ", block)
            require(metrics, "Unrecognized layout log at " + code)
            grid, journey, machine, state, cells, rooms, chests, traps = metrics.groups()
            state = expected["outlook"][state][0] if state != "None" else ""
            floor = re.search(r"Floor (\d+): seed (-?\d+), biome (\d+), style (\d+), event (\d+), "
                              r"(\d+ x \d+) cells, (\d+) rooms, (\d+) secrets, (\d+) things to break", block)
            require(floor and floor[1] == depth and floor[2] == seed[1] and int(floor[3]) + 1 == expected["id"]
                    and floor[6] == grid and floor[7] == rooms, "Level report differs from the layout at " + code)
            features = [journeys[int(journey)], events[int(floor[5])], mechanisms[int(machine)]]
            expected.update(style=styles[int(floor[4])], event=" · ".join(filter(bool, features)),
                            secrets=floor[8], objects=floor[9])
            path_id = re.search(r"Atlas vigil \w+ floor \d+ path (\d+)", block)
            route = ["", "Steady", "Closing", "Orbit", "Tide", "Crossing", "Pulse"]
            for entry in expected["first"] + expected["returning"]:
                entry["src"] = link(ROOT / "Art/Export" / (entry["icon"] + ".png"))
            expected.update(src=link(pictures[capture[1]]), seed=seed[1], floor=int(depth),
                            replay=f"Gloam.Regions.Go {code} {depth} {seed[1]}",
                            emblem=link(ROOT / "Art/Export" / (expected["icon"] + ".png")),
                            grid=grid, state=state, cells=cells, rooms=rooms, chests=chests,
                            traps=traps, vigil=route[int(path_id[1])] if path_id else "")
    selected = [row for row in data.values() if "src" in row]
    require(selected, "Waiting for the first complete arrival frame")
    require(live or len(selected) == 36 * len(paths), "Wrong number of regions")
    return selected


PAGE = r"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Gloamdelve · Orla's Atlas</title>
<style>
:root{color-scheme:dark;--paper:#f4eee0;--mark:#ebc78b;--line:#354443;--weak:#a8b7b3;--teal:#85d7c5;--deep:#0d171a}
*{box-sizing:border-box}
body{margin:0;background:linear-gradient(120deg,#16262a,var(--deep) 68%);color:var(--paper);font:15px/1.45 "Segoe UI",sans-serif}
h1,h2,p,dl,dd,figure{margin:0}
h1,h2{font:normal 35px/1.16 Georgia,serif}
h1{font-size:26px}
a{color:var(--mark)}
a:focus-visible,button:focus-visible,input:focus-visible,select:focus-visible{outline:3px solid var(--teal);outline-offset:2px}
button,input,select{font:inherit;color:inherit;background:#132125;border:1px solid var(--line);border-radius:4px;padding:.56rem .78rem}
button{cursor:pointer}
button:hover,select:hover{border-color:var(--mark)}
button:disabled{opacity:.45;cursor:default}
header{display:flex;justify-content:space-between;align-items:center;gap:20px;padding:18px 26px;border-bottom:1px solid var(--line);background:#0c171ad9}
.kicker,dt,.tiny{font-size:11px;font-weight:600;letter-spacing:.15em;text-transform:uppercase}
.kicker{color:var(--mark);margin-bottom:4px}
header div:first-child{display:flex;align-items:center;gap:17px}
header span{letter-spacing:.23em;color:var(--mark);font-size:12px;font-weight:600}
header a,.weak{color:var(--weak);font-size:13px}
header a{text-underline-offset:4px}
header div:last-child{display:flex;align-items:center;flex-wrap:wrap;gap:9px 14px}
#music{font-size:13px;color:var(--mark);padding:7px 11px}
#soundtrack{display:flex;align-items:center;gap:16px;flex-wrap:wrap;padding:14px 26px;background:#122124;border-bottom:1px solid var(--line)}
#soundtrack audio{width:min(360px,100%);height:40px;display:block}
#soundtrack label{display:flex;gap:12px;align-items:center}
#soundtrack select{width:auto;max-width:min(420px,78vw);margin:0}
#track{color:var(--teal);font-size:14px}
#audionotes{margin-left:auto}
#padhelp[hidden]+#soundtrack #audionotes{display:none}
#pad{font-size:13px;padding:7px 11px;color:var(--mark)}
#pad[aria-pressed=true]{border-color:var(--teal);color:var(--teal)}
#padhelp{padding:10px 22px;background:#162727;border-bottom:1px solid var(--line);font-size:14px;line-height:1.6}
#padstatus{color:var(--teal);margin-right:14px}
#enlarged{margin:auto;padding:0;border:0;color:var(--paper);background:#000;max-height:100vh;max-width:100vw}
#enlarged::backdrop{background:#010508f2}
#largephoto{width:100vw;height:100vh;display:block;object-fit:contain}
#enlarged[data-view=art]{background:radial-gradient(ellipse at 50% 40%,#354842,#0c161e 68%,#03070b)}
#enlarged[data-view=art] #largephoto{padding:34px 15px 102px}
#album{position:absolute;left:0;bottom:13px;width:100%;display:flex;align-items:center;justify-content:center;gap:18px;padding:0 16px}
#artname{font:clamp(17px,2.3vw,26px) Georgia,serif;color:var(--mark);text-align:center}
#artname small{display:block;font:14px/1.4 "Segoe UI",sans-serif;color:var(--weak);margin-top:5px}
#album button{flex:none}
#material,.token{padding:0;background:transparent;border-color:transparent;cursor:zoom-in;line-height:0}
#material:hover,.token:hover{background:#152829;border-color:var(--teal)}
#dismiss{position:absolute;right:16px;top:16px;background:#081417d9;font-size:14px}
#shell{display:grid;grid-template-columns:clamp(240px,20vw,335px) minmax(0,1fr)}
aside{background:#0f1c20;border-right:1px solid var(--line);padding:20px 12px 12px;min-height:calc(100vh - 70px)}
label{display:block}
input{width:100%;background:#0a1417}
select{width:100%;font-size:14px;margin-top:9px}
#count{padding:14px 8px 9px;color:var(--weak)}
nav{height:calc(100vh - 255px);min-height:180px;overflow:auto;scrollbar-color:#416165 transparent;scrollbar-width:thin;padding:4px}
nav button{display:flex;align-items:center;width:100%;gap:12px;border:1px solid transparent;background:transparent;padding:10px 8px;text-align:left}
nav button[aria-current=true]{background:#213735;border-color:#3e6e62;color:#f5d39f}
nav button span{color:var(--weak);font:13px Consolas,monospace}
nav button b{font-size:10px;color:var(--teal);letter-spacing:.08em;font-weight:600;margin-left:auto}
main{min-width:0;padding:21px 3vw 36px;max-width:1800px;width:100%;margin:auto}
#place{display:flex;justify-content:space-between;align-items:center;margin-bottom:17px;gap:14px}
.controls{display:flex;gap:8px;align-items:center}
.controls button{min-height:41px;width:48px;font-size:20px;line-height:1;padding:.45rem}
.controls a{font-size:13px;margin-right:10px;text-underline-offset:4px}
article{display:grid;grid-template-columns:minmax(0,1fr) minmax(252px,23%);gap:clamp(16px,2vw,32px)}
figure{min-width:0}
#view{width:100%;aspect-ratio:16/9;display:block;object-fit:contain;background:#071012;border:1px solid #58645c}
#zoom{cursor:zoom-in}
figcaption{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:10px 0}
#route{padding:13px 0;border-top:1px solid var(--line)}
#stats{display:grid;grid-template-columns:repeat(6,1fr);gap:12px 5px;margin-top:4px}
#stats>div{border-left:1px solid var(--line);padding-left:14px}
#stats>div:first-child{border-left:0;padding-left:0}
#stats dd{font-size:22px;font-variant-numeric:tabular-nums}
#opening{max-width:74ch;border-left:2px solid #537c70;margin:20px 0 16px;padding:0 15px;color:#d4c8aa;font:italic 17px/1.5 Georgia,serif}
dt{color:var(--weak);font-size:10px;margin:0 0 4px}
dd{font-size:15px}
#details{border-top:1px solid var(--line);padding-top:12px}
#details>div{margin:0 0 14px}
#details .item{display:flex;align-items:center;gap:15px;padding-bottom:14px;border-bottom:1px solid var(--line)}
.item img{width:72px;height:72px;object-fit:contain;filter:drop-shadow(0 4px 4px #0005)}
.item dd{color:var(--mark);font:21px Georgia,serif}
#vigil{color:var(--teal)}
summary{color:var(--paper);cursor:pointer;line-height:1.7}
summary:hover,summary:focus-visible{color:var(--mark)}
details p{font-size:14px;color:#bbc9c5;padding:2px 2px 7px 17px}
details[open] summary{color:var(--teal)}
.trophy{display:flex;gap:8px;font-size:14px;align-items:center;padding-block:3px}
.trophy img{width:40px;height:40px;object-fit:contain}
.trophy span{color:var(--weak);font-size:13px}
#copyline{display:flex;align-items:center;gap:12px;flex-wrap:wrap;margin:8px 0}
#seed{flex:1;min-width:120px;font:14px/1.4 Consolas,monospace;color:#d7ece5}
#copy{font-size:14px;color:var(--mark)}
#keys{margin-top:10px}
[hidden]{display:none!important}
@media(min-width:1051px){aside{position:sticky;top:0;align-self:start}}
@media(max-width:1220px){main{padding-inline:18px}article{display:block}#details{display:grid;grid-template-columns:1fr 1fr;gap:8px 16px}#details .item{grid-column:1/-1}}
@media(max-width:830px){header{padding:13px;flex-wrap:wrap;gap:9px}header div:first-child{display:block}#shell{display:flex;flex-direction:column}aside{min-height:0;padding:11px 12px}nav{display:flex;height:auto;min-height:0;overflow-x:auto}nav button{white-space:nowrap;width:auto}#count{padding-block:7px}#filters{display:flex;gap:8px}#filters label{flex:1}select{width:auto;margin:0}main{padding:15px}h2{font-size:26px}.controls a{display:none}#stats{grid-template-columns:repeat(3,1fr)}#stats>div:nth-child(4){padding-left:0;border:0}#stats dd{font-size:17px}#stats>div{padding-left:7px}}
</style>
</head>
<body>
<header><div><span>GLOAMDELVE</span><h1>Orla's Atlas</h1></div><div><button id="pad" aria-pressed="false" aria-controls="padhelp">Xbox controls</button><button id="music" aria-expanded="false" aria-controls="soundtrack">Listen to the score</button>@fieldguide@</div></header>
<div id="padhelp" hidden><span id="padstatus" role="status">Press a button on your controller.</span>
D-pad left/right or LS to browse &nbsp; · &nbsp; LB/RB skip 12 &nbsp; · &nbsp; D-pad up/down or RS to scroll &nbsp; · &nbsp; A full frame &nbsp; · &nbsp; LT/RT view loot &nbsp; · &nbsp; X notes &nbsp; · &nbsp; Y filter &nbsp; · &nbsp; View score &nbsp; · &nbsp; B close or clear</div>
<section id="soundtrack" hidden aria-label="Original game score">
<audio id="player" controls preload="none" src="@score@" aria-label="Gloamdelve score preview"></audio>
<label><select id="chapters" aria-label="Score chapter"></select></label>
<div id="track"></div><div id="audionotes" class="weak">Menu plays or pauses · Press LS or RS to change chapter</div>
</section>
<dialog id="enlarged" aria-label="Full frame"><img id="largephoto" alt=""><button id="dismiss">Close · B</button>
<div id="album" hidden><button id="older" aria-label="Previous item">←</button><div id="artname" aria-live="polite"></div><button id="newer" aria-label="Next item">→</button></div></dialog>
<div id="shell">
<aside>
<div id="filters"><label><input id="search" type="search" aria-label="Search the atlas" placeholder="Region, item, keeper…"></label>
<select id="group" aria-label="Filter regions"><option value="all">All regions</option><option value="first">Regions 01–36</option><option value="last">Regions 37–72</option><option value="vigils">Vigil found</option></select></div>
<div id="count" class="tiny" aria-live="polite"></div>
<nav id="rail" aria-label="Regions"></nav>
</aside>
<main>
<p id="empty" hidden>No regions found. Try the name of a region, keeper, tool, hazard or material.</p>
<section id="current">
<div id="place"><div><p id="number" class="kicker"></p><h2 id="title"></h2></div>
<div class="controls"><a id="original" target="_blank" rel="noopener">Full frame ↗</a><button id="prev" aria-label="Previous region">←</button><button id="next" aria-label="Next region">→</button></div></div>
<article>
<figure>
<a id="zoom" target="_blank" rel="noopener"><img id="view" alt=""></a>
<figcaption class="weak"><span id="caption"></span><span id="vigil"></span></figcaption>
<dl id="stats"><div><dt>Grid</dt><dd id="grid"></dd></div><div><dt>Rooms</dt><dd id="rooms"></dd></div><div><dt>Chests</dt><dd id="chests"></dd></div><div><dt>Hazards</dt><dd id="traps"></dd></div><div><dt>Secrets</dt><dd id="secrets"></dd></div><div><dt>Breakables</dt><dd id="objects"></dd></div></dl>
<p id="opening" aria-label="From the field book"></p>
</figure>
<dl id="details"><div class="item"><button id="material" title="Enlarge material"><img id="icon" alt=""></button><div><dt>Local material</dt><dd id="item"></dd></div></div>
<div><dt>On this floor</dt><dd id="event"></dd></div><div><dt>First keeper</dt><dd id="boss"></dd></div><div><dt>Returning rival</dt><dd id="rival"></dd></div>
<div><dt>Typical hazards</dt><dd id="hazards"></dd></div><div><dt>Possible conditions</dt><dd id="conditions"></dd></div>
<div><dt>Common tools</dt><dd id="instruments"></dd></div></dl>
</article>
<div id="route">@revisit@
<p class="weak" id="keys">← / → Browse &nbsp; · &nbsp; / Search &nbsp; · &nbsp; Esc Clear filters</p></div>
</section>
</main></div>
<script type="application/json" id="source">@records@</script>
<script>
"use strict";
const $=id=>document.getElementById(id);
const all=JSON.parse($("source").textContent);
const two=n=>String(n).padStart(2,"0");
const chapters=@bookmarks@;
function markScore(i,seek){
  const entry=chapters[i], player=$("player");
  $("chapters").selectedIndex=i;
  $("track").textContent=entry.voices+" · "+entry.bpm+" bpm · "+entry.meter+" beats per bar";
  if(seek) player.currentTime=entry.start;
}
for(const c of chapters){
  const option=document.createElement("option");
  option.textContent=c.seconds+"    "+c.name+"   ·   Floor "+c.floor;
  $("chapters").append(option);
}
markScore(0,false);
$("chapters").onchange=()=>markScore($("chapters").selectedIndex,true);
$("player").ontimeupdate=()=>{
  const count=chapters.filter(x=>x.start<=$("player").currentTime).length;
  const index=Math.max(0,count-1);
  if($("chapters").selectedIndex!==index)markScore(index,false);
};
function scorePanel(show){
  $("soundtrack").hidden=!show;
  $("music").setAttribute("aria-expanded",String(show));
  $("music").textContent=show?"Close score":"Listen to the score";
  if(show){
    // Load the short local reel on demand so seeking works without restarting
    // an in-progress file request for each chapter.
    $("player").preload="auto";
    window.scrollTo(0,0);
  }else $("player").pause();
}
$("music").onclick=()=>scorePanel($("soundtrack").hidden);
let visible=all, focus=0, closeup=-1;
function preview(index){
  if(!visible.length)return;
  const dialog=$("enlarged"), r=visible[focus];
  const items=[{src:r.emblem,part:r.item,name:r.name,element:"Local material"},...r.first,...r.returning];
  closeup=index<0?-1:index%items.length;
  const item=items[closeup];
  $("album").hidden=!item;
  dialog.setAttribute("data-view",item?"art":"scene");
  dialog.setAttribute("aria-label",item?item.part:r.name);
  $("largephoto").src=item?item.src:r.src;
  $("largephoto").alt=item?item.part:$("view").alt;
  if(item){
    const note=document.createElement("small");
    note.textContent=item.name+" · "+item.element+" · "+(closeup+1)+" / "+items.length;
    $("artname").replaceChildren(item.part,note);
  }
  if(!dialog.open&&dialog.showModal)dialog.showModal();
}
function turnItem(direction){
  if(!visible.length)return;
  const r=visible[focus], n=1+r.first.length+r.returning.length;
  const from=$("enlarged").open&&closeup>=0?closeup:direction>0?-1:0;
  preview((from+direction+n)%n);
}
$("material").onclick=()=>preview(0);
$("older").onclick=()=>turnItem(-1);
$("newer").onclick=()=>turnItem(1);
function folded(row,label,open=false){
  const box=document.createElement("details"),title=document.createElement("summary");
  box.open=open;
  title.textContent=label;
  box.append(title);
  row.append(box);
  return box;
}
function notes(row,label,text,open){
  const p=document.createElement("p");
  p.textContent=text;
  folded(row,label,open).append(p);
}
function keepers(row,list,start){
  row.replaceChildren();
  row.parentElement.hidden=!list.length;
  const body=list.length>1?folded(row,"Six rotating keepers"):row;
  for(const [i,k] of list.entries()){
    const line=document.createElement("div"),icon=document.createElement("img"),
          label=document.createElement("div"),trait=document.createElement("span"),button=document.createElement("button");
    line.className="trophy";
    icon.src=k.src;
    icon.alt="";
    button.className="token";
    button.title="Enlarge "+k.part;
    button.setAttribute("aria-label",button.title);
    button.onclick=()=>preview(start+i);
    button.append(icon);
    trait.textContent=k.element+" · "+k.part;
    label.append(k.name,document.createElement("br"),trait);
    line.append(button,label);
    body.append(line);
  }
}
function change(index,scroll=true){
  if(!visible.length)return;
  focus=((index%visible.length)+visible.length)%visible.length;
  const r=visible[focus];
  const button=$("rail").children[focus];
  for(const entry of $("rail").children)entry.setAttribute("aria-current",entry===button?"true":"false");
  if(scroll){
    const rect=button.getBoundingClientRect(), frame=$("rail").getBoundingClientRect();
    if(rect.top<frame.top||rect.bottom>frame.bottom)$("rail").scrollTop+=rect.top-frame.top-frame.height*.38;
    if(rect.left<frame.left||rect.right>frame.right)$("rail").scrollLeft+=rect.left-frame.left-frame.width*.2;
  }
  $("number").textContent="Region "+two(r.id)+"   ·   Floor "+r.floor+"   ·   "+r.style;
  $("title").textContent=r.name;
  $("view").alt=r.name+" in Gloamdelve, floor "+r.floor;
  $("view").src=$("zoom").href=$("original").href=r.src;
  $("icon").src=r.emblem;
  $("material").setAttribute("aria-label","Enlarge "+r.item);
  $("caption").textContent=(r.state?r.state+"    ·    ":"")+"Seed "+r.seed;
  $("vigil").textContent=r.vigil?r.vigil+" vigil":"";
  if($("seed")){$("seed").value=r.replay;$("copy").textContent="Copy command";}
  for(const field of ["item","grid","traps","chests","rooms","secrets","objects","event","hazards","opening"]){
    const node=$(field);
    node.textContent=r[field];
    if(["hazards","event"].includes(field))node.parentElement.hidden=!r[field];
  }
  keepers($("boss"),r.first,1);
  keepers($("rival"),r.returning,1+r.first.length);
  $("conditions").replaceChildren();
  for(const [name,note] of Object.values(r.outlook)){
    notes($("conditions"),name,note,name===r.state);
  }
  $("instruments").replaceChildren();
  r.instruments.forEach(([name,verb],i)=>notes($("instruments"),(i?"4th":"2nd")+" floor · "+name,"A  ·  "+verb,false));
  if(location.hash.slice(1)!==r.code)location.replace("#"+r.code);
}
function filter(){
  const q=$("search").value.toLowerCase().trim(), group=$("group").value;
  visible=all.filter(r=>(group==="all"||(group==="first"&&r.id<=36)||(group==="last"&&r.id>36)||(group==="vigils"&&r.vigil))&&
    [r.name,r.code,r.item,r.event,r.style,r.instruments.flat().join(" "),r.hazards,r.conditions,r.state,r.vigil,r.opening,
     r.first.concat(r.returning).map(k=>[k.name,k.part,k.element].join(" ")).join(" "),
     r.boss,r.rival,r.seed,"Floor "+r.floor,two(r.id)].join(" ").toLowerCase().includes(q));
  $("count").textContent=visible.length+" of "+all.length+" arrivals";
  $("rail").replaceChildren();
  $("empty").hidden=!!visible.length;
  $("current").hidden=!visible.length;
  $("next").disabled=$("prev").disabled=visible.length<2;
  visible.forEach((r,i)=>{
    const b=document.createElement("button"), id=document.createElement("span");
    id.textContent=two(r.id);
    b.append(id,r.name);
    if(r.vigil){const tag=document.createElement("b");tag.textContent="VIGIL";b.append(tag);}
    b.onclick=()=>change(i,false);
    $("rail").append(b);
  });
  const saved=visible.findIndex(r=>r.code===location.hash.slice(1));
  if(visible.length)change(Math.max(0,saved));
}
$("search").oninput=filter;
$("group").onchange=filter;
$("next").onclick=()=>change(focus+1);
$("prev").onclick=()=>change(focus-1);
if($("copy")) $("copy").onclick=async()=>{
  const code=$("seed").value;
  try{await navigator.clipboard.writeText(code);if(code===$("seed").value)$("copy").textContent="Copied";}
  catch{ $("seed").select();$("copy").textContent="Press Ctrl+C"; }
};
window.addEventListener("keydown",e=>{
  if(e.ctrlKey||e.metaKey||e.altKey)return;
  if($("enlarged").open){
    if(closeup>=0&&(e.key==="ArrowLeft"||e.key==="ArrowRight")){
      e.preventDefault();turnItem(e.key==="ArrowRight"?1:-1);
    }
    return;
  }
  if(e.key==="Escape"){
    if(!$("soundtrack").hidden){scorePanel(false);return;}
    $("search").value="";$("group").value="all";filter();$("search").blur();return;
  }
  if(["INPUT","SELECT"].includes(e.target.tagName))return;
  if(e.key==="/"){e.preventDefault();$("search").focus();}
  if(e.key==="ArrowLeft"||e.key==="ArrowRight"){e.preventDefault();change(focus+(e.key==="ArrowRight"?1:-1));}
});
filter();
@controller@
</script>
</body></html>
"""


def render(records, page, guide, score, developer=False, manual="", bestiary=""):
    payload = json.dumps(records, ensure_ascii=True, separators=(",", ":")).replace("<", "\\u003c")
    guide_link = ('<a href="' + quote(guide, safe="/.") + '" target="_blank" rel="noopener">Field guide ↗</a>') if guide else ""
    if bestiary:
        guide_link += '<a href="' + quote(bestiary, safe="/.") + '" target="_blank" rel="noopener">Bestiary ↗</a>'
    if manual:
        guide_link += '<a href="' + quote(manual, safe="/.") + '" target="_blank" rel="noopener">How to play ↗</a>'
    dev = """<label for="seed" class="kicker">Revisit this layout</label>
<div id="copyline"><input id="seed" readonly><button id="copy">Copy command</button></div>
<p class="weak">Use the development console with a temporary hero. Floors shown here are test visits. Your campaign route can differ.</p>"""
    help_text = """<p class="weak">These are real floors from one set of journeys.
Your route, encounters and loot can vary. At the Mooring, press LB or Q on the chart to browse your own discoveries.</p>"""
    marks = json.dumps(score_chapters(), ensure_ascii=True, separators=(",", ":")).replace("<", "\\u003c")
    html = PAGE.replace("@records@", payload).replace("@fieldguide@", guide_link).replace("@bookmarks@", marks)
    scripts = ("guide_controller.js", "atlas_controller.js")
    html = html.replace("@controller@", "\n".join(text(ROOT / "Tools" / script) for script in scripts))
    html = html.replace("@revisit@", dev if developer else help_text)
    html = html.replace("@score@", quote(score, safe="/."))
    page.parent.mkdir(exist_ok=True, parents=True)
    page.write_bytes(html.encode("utf-8"))
    print(f"{len(records)} verified arrivals in {page}")


def build(logs, page, live=False):
    records = collect(logs, page, live)
    docs = Path(os.path.relpath(ROOT / "Docs/ATLAS.md", page.parent.resolve())).as_posix()
    score = Path(os.path.relpath(ROOT / "Docs/Audio/Gloamdelve-Atlas.wav", page.parent.resolve())).as_posix()
    render(records, page, docs, score, developer=True)


if __name__ == "__main__":
    args = ArgumentParser(description=__doc__)
    args.add_argument("logs", nargs="+", type=Path)
    args.add_argument("--live", action="store_true", help="Include only captured and verified arrivals so far")
    args.add_argument("--output", type=Path, default=ROOT / "Saved/Atlas.html")
    options = args.parse_args()
    build(options.logs, options.output, options.live)
