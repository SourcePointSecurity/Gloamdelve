"""Make the standalone field companion with python -B Tools/release/bestiary.py OUT.

Reads only shipped project sources, the 72 archived room images and game art.
All the guide's data and pictures are embedded. No editor or save file is needed.
"""
import argparse
import base64
import io
import json
from pathlib import Path
import re
import sys

from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from atlas_gallery import keeper_loot, rows
from atlas_review import ROOT, SRC, regions, require, text


def src(name):
    return text(SRC / name)


def switch(body, key):
    cases = body.split("EGloamPart GloamParts::" + key + "(", 1)[1].split("}")[0]
    return {actor: item for cluster, item in re.findall(
        r'((?:case EGloamFoeKind::\w+:\s*)+)return EGloamPart::(\w+)', cases)
            for actor in re.findall(r'EGloamFoeKind::(\w+)', cluster)}


def emblem(sign):
    # Field Book pen strokes are in a 20-unit design space. Pass only
    # validated numbers to SVG, never a string of markup from the source.
    shapes = []
    for path in sign.split("|"):
        if path[0] in "od":
            coords = [float(v) for v in path[1:].split(",")]
            require(len(coords) == 3 and coords[-1] > 0, "Broken circle")
            shapes.append([path[0], *coords])
        else:
            coords = [float(v) for v in re.split(r'[ ,]+', path.strip())]
            require(len(coords) >= 4 and len(coords) % 2 == 0, "Broken line")
            shapes.append(["l", *coords])
        require(all(abs(n) <= 14 for n in coords), "Out of frame emblem")
    return shapes


def foes(tables):
    aliases = dict(re.findall(r'FGloamBiomeMask (\w+) = BiomeBit\(EGloamBiome::(\w+)\)', tables))
    pattern = r'Put(?:In)?\(MakeFoe\(EGloamFoeKind::(\w+),\s*LOCTEXT\("\w+",\s*"([^"]+)"\),\s*([^)]+)\)(.*?)\);'
    out = {}
    for key, name, numbers, places in re.findall(pattern, tables):
        values = numbers.split(",")
        boss = values[-1].strip() == "true"
        home = []
        if places and 'Anywhere' not in places:
            for term in places.split(",")[1].split("|"):
                value = re.sub(r'BiomeBit\(EGloamBiome::(\w+)\)', r'\1', term.strip())
                home.append(aliases.get(value, value))
        require(key not in out, "Duplicate " + key)
        out[key] = dict(id=key, name=name, boss=boss, regions=home)
        if not boss:
            out[key]["floor"] = int(values[-1])
    require(len(out) == 193 and len({r["name"] for r in out.values()}) == 193, "Missing creature")
    return out


def roles(monsters):
    # Use the same traits as the group planner, including both ocean moves.
    mode = src("World/GloamGameMode.cpp")
    def initial(fn):
        body = mode.split("bool GloamRoomPlan::" + fn + "(", 1)[1].split("}")[0]
        return set(re.findall(r'Kind == K::(\w+)', body))
    aides, heavy = initial("IsSupport"), initial("IsHeavy")
    sea = src("Foes/GloamSeaForms.inl")
    moves = {}
    groups = re.split(r'// (\w+)\n', sea)[1:]
    for key, block in zip(groups[::2], groups[1::2]):
        forms = re.findall(r'\{\s*\{\s*(\w+),[^}]+},\s*EMark::(\w+), EGloamElement::(\w+), EGloamCue::\w+, [^,]+, ([-.\d]+)f,[^\n]*EFollow::(\w+)', block)
        require(len(forms) == 2, "Expected two attacks for " + key)
        moves[key] = []
        for attack, shape, element, push, follow in forms:
            if follow in ("Mend", "Haste"):
                aides.add(key)
            if shape in ("Rush", "Jump") and float(push) >= 250:
                heavy.add(key)
            moves[key].append(dict(name=words(attack), element=element, shape=shape, follow=follow))
    require(len(moves) == 48 and len(aides) == 15 and len(heavy) == 21, "Room traits changed")
    require((aides | heavy | moves.keys()) <= monsters.keys(), "Unexpected boss in a pack")
    for key, item in monsters.items():
        item["role"] = "Support" if key in aides else "Heavy" if key in heavy else "Regular"
        item["heavy"] = key in heavy
        if key in moves:
            item["patterns"] = moves[key]


def words(key):
    return re.sub(r'(?<=[a-z])(?=[A-Z])', ' ', key)


def bosses(out, parts, tokens, places):
    guide = text(ROOT / "Docs/GATEKEEPERS.md")
    by_name = {r['name']: r for r in out.values()}
    trophies, homes = keeper_loot(parts)
    old = rows(guide, "The first eight")
    for name, where, hint, prize in old:
        row = by_name[name]
        row.update(role="Original", tell=hint, regions=[homes[name]] if name in homes else [])
        require(prize == parts[tokens[row["id"]]], "Original token mismatch " + name)
    visits = {}
    for title, role in (("First visit", "First visit"), ("Challengers on a return visit", "Return visit")):
        for region, name, guard, hint, token, seconds in rows(guide, title):
            visits[name] = region, guard, hint, token, seconds, role
    require(len(old) == 8 and len(visits) == 88, "Missing keeper guide rows")
    actors = src("Foes/GloamGateActors.cpp")
    tells = {int(i): s for i, s in re.findall(r'"KeeperTell(\d+)", "([^"]+)"', actors)}
    long = set(re.findall(r'GloamBossMove::(\w+)', actors.split("const bool bLong =")[1].split(";")[0]))
    require(len(tells) == 88 and 'Uncover(bLong ? 2.6f : 1.85f)' in actors and
            "Exposed    +30% damage" in actors, "Check counter durations")
    plans = re.findall(r'\{ EKind::(\w+), EGloamBiome::(\w+), EGloamElement::(\w+), [^\n]+?EKind::(\w+), [^\n]+?GloamBossMove::(\w+)', src("Foes/GloamGatekeepers.cpp"))
    require(len(plans) == 88, "Missing encounter plans")
    for i, (key, place, element, helper, skill) in enumerate(plans):
        row = out[key]
        region, guard, hint, token, seconds, role = visits[row["name"]]
        opening = 2.6 if skill in long else 1.85
        require(places[place] == region and by_name[guard]["id"] == helper and not out[helper]["boss"]
                and element == trophies[row["name"]]["element"] and token == parts[tokens[key]]
                and float(seconds.split()[0]) == opening, "Keeper guide mismatch " + key)
        row.update(regions=[place], guard=helper, tell=tells[i], opening=opening, role=role, signature=words(skill))
    moods = src("Foes/GloamBossMoods.cpp")
    pools = re.findall(r'\{ EGloamFoeKind::(\w+),\s*\{([^}]*)\},\s*(\d+),\s*\{([^}]*)\},\s*(\d+)\s*\}', moods)
    require(len(pools) == 96 and "UsualTurns[2] = { 0.66f, 0.33f }" in moods and
            "EarlyTurns[2] = { 0.85f, 0.55f }" in moods, "Check phase data")
    for key, earlier, take, newer, more in pools:
        row = out[key]
        choices = [words(v) for v in re.findall(r'[A-Za-z]\w*', earlier + " " + newer)]
        require(len(choices) == len(set(choices)) and row.get("signature", choices[0]) == choices[0], "Move pool mismatch " + key)
        row.update(moves=choices, drawn=int(take) + int(more), element=trophies[row["name"]]["element"])
    traits = re.findall(r'case EGloamBossMood::(\w+):\s*return LOCTEXT\("\w+", "([^"]+)"', moods)
    require(len(traits) == 8, "Missing fight moods")
    return [s.split(": ", 1) for _, s in traits]


def matchups(rows, rules):
    hides = {}
    for key, hide in re.findall(r'K::(\w+),\s*EGloamHide::(\w+)', rows.split("GloamArmoury::Hides()")[1]):
        hides.setdefault(key, hide)  # C++ FindByPredicate returns the first match.
    good, poor = {}, {}
    require("Good = 1.15f" in rules and "Poor = 0.90f" in rules, "Check attack multipliers")
    for attack, bonus, penalty in re.findall(
            r'case EGloamHurt::(\w+):\s*return Hide == EGloamHide::(\w+) \? Good : Hide == EGloamHide::(\w+) \? Poor', rules):
        good[bonus] = attack
        poor[penalty] = attack
    return {key: dict(hide=hide, strong=good[hide], weak=poor[hide])
            for key, hide in hides.items() if hide in good and hide in poor}


def catalogue(weapon_match=False):
    tables = src("Rules/GloamTables.cpp") + "\n" + src("Rules/GloamSeaBestiary.inl")
    out = foes(tables)
    codes = regions()
    names = dict(re.findall(r'case EGloamBiome::(\w+):\s*return LOCTEXT\("\w+",\s*"([^"]+)"\)', tables))
    require(len(codes) == 72 and names.keys() == set(codes), "Missing regions")
    book = src("Rules/GloamFieldBookTexts.cpp") + "\n" + src("Rules/GloamSeaPages.inl")
    pages = re.findall(r'GLOAM_FOE\((\w+),\s*(\w+),\s*"([^"]*)",\s*"([^"]*)",\s*"([^"]*)",\s*"([^"]*)"\s*\)', book)
    require(len(pages) == len(out) and {r[0] for r in pages} == out.keys(), "Missing encounter page")
    drops = src("Rules/GloamParts.cpp")
    parts = dict(re.findall(r'case EGloamPart::(\w+):\s*return LOCTEXT\("\w+",\s*"([^"]+)"\)', drops.split("FText GloamParts::Name(")[1].split("}")[0]))
    tokens, materials = switch(drops, "OfBoss"), switch(drops, "OfFoe")
    monsters = {k: v for k, v in out.items() if not v["boss"]}
    require(materials.keys() == monsters.keys() and len(materials) == 97 and
            tokens.keys() == out.keys() - monsters.keys() and len(set(tokens.values())) == 96, "Inconsistent drops")
    if weapon_match:
        for key, choice in matchups(src("Rules/GloamArmouryRows.cpp"), src("Rules/GloamArmoury.cpp")).items():
            if key in out:
                out[key]["weapon"] = choice
    roles(monsters)
    traits = bosses(out, parts, tokens, names)
    for key, author, sign, tell, counter, quote in pages:
        item = out[key]
        drop = (tokens if item["boss"] else materials)[key]
        item.update(author=author, emblem=emblem(sign), observation=tell, counter=counter, quote=quote,
                    part=parts[drop], token=drop)
        require(item["role"] and set(item["regions"]) <= names.keys() and min(len(tell), len(counter)) > 18, "Invalid " + key)
    return dict(entries=list(out.values()), regions={k: names[k] for k in codes}, moods=traits)


def artwork(data):
    art = {}
    def image(key, file, size, room=False):
        with Image.open(file) as im:
            if room:
                require(im.size == (1920, 1080), "Invalid capture " + key)
                # Upper centre of the arrival frame, away from HUD and captions.
                im = im.crop((345, 66, 1460, 415)).convert("RGB")
            else:
                require(min(im.size) >= 192 and im.mode == "RGBA", "Missing transparent art " + key)
            im.thumbnail(size, Image.Resampling.LANCZOS)
            stream = io.BytesIO()
            im.save(stream, "WEBP", quality=83 if room else 90, method=3)
            art[key] = "data:image/webp;base64," + base64.b64encode(stream.getvalue()).decode("ascii")
    for code in data["regions"]:
        image(code, ROOT / "Docs/Atlas" / (code + ".webp"), (820, 260), True)
    for prefix, attr in [("T_Icon_Part_", "token"), ("T_Talk_", "author")]:
        for key in sorted({r[attr] for r in data["entries"]}):
            image(prefix + key, ROOT / "Art/Export" / (prefix + key + ".png"), (236, 236))
    return art


def build(target, weapon_match=False):
    target = Path(target)
    target.mkdir(parents=True, exist_ok=True)
    data = catalogue(weapon_match)
    page = text(HERE / "bestiary.html")
    art = artwork(data)
    for tag, body in [("@@DATA@@", data), ("@@ART@@", art)]:
        require(page.count(tag) == 1, "Missing template insert")
        page = page.replace(tag, json.dumps(body, ensure_ascii=False, separators=(",", ":")).replace("<", r"\u003c"))
    out = target / "BESTIARY.html"
    temporary = out.with_suffix(".html.tmp")
    temporary.write_text(page, encoding="utf-8")
    temporary.replace(out)
    print(f"{out}  |  96 bosses, 97 monsters, {len(art)} embedded pictures  |  {out.stat().st_size / 1e6:.1f} MB")
    return out


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    parser.add_argument("--weapon-match", action="store_true", help="Show direct basic attack hide modifiers in compatible builds")
    args = parser.parse_args()
    build(args.directory, args.weapon_match)
