"""Makes Content/Learned: what the regions and the classes need at once, learned in our own play. The game ships these two texts
(Config/DefaultGame.ini, DirectoriesToAlwaysStageAsUFS), so that a new player's very first floors are read ahead like ours.

    python Tools/learned.py [--content <folder with the .uasset files>] [<project or Saved folder> ...]
    python Tools/learned.py --check

Without folders it reads this project's own Saved/Gloam. Give the newest folder last: its rows win. Content/Learned as it is now is always
read too, so nothing that was learned once is lost. Then:
  Arrivals.txt   Place|picture level|age|package. The regions are learned at the level we play at; the other two levels get the same rows
                 with the names their shapes have there (rich _HD and _HD2, light _LT and _HDL).
  FirstUses.txt  class|region|package.
Rows whose package is not in the content folder are left out. --check changes nothing; exit code 1 when a region, the Mooring or a class is missing.
Play for it (or let the tours do it) at every region and with every class; the lines at the end say what is missing.
"""
import os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "Content", "Learned")
PER_PLACE, USES_MOST, LEVELS = 260, 1600, 3


def lines(path):
    try:
        with open(path, encoding="utf-8-sig") as f: return [l.strip() for l in f if l.strip()]
    except OSError:
        return []


def names_of(enum):
    text = open(os.path.join(ROOT, "Source", "Gloamdelve", "GloamTypes.h"), encoding="utf-8").read()
    body = re.search(r"enum class " + enum + r"\s*:\s*uint8\s*\{(.*?)\}", text, re.S).group(1)
    body = re.sub(r"//[^\n]*|/\*.*?\*/|UMETA\([^)]*\)", "", body, flags=re.S)
    out = [p.split("=")[0].strip() for p in body.split(",") if p.strip()]
    return out[: out.index("Count")] if "Count" in out else out


def main():
    args, check, content, folders = sys.argv[1:], False, os.path.join(ROOT, "Content"), []
    while args:
        a = args.pop(0)
        if a == "--check": check = True
        elif a == "--content": content = args.pop(0)
        elif a.startswith("-"): sys.exit(__doc__)
        else: folders.append(a)
    if not folders and not check: folders = [ROOT]
    if not os.path.isdir(os.path.join(content, "Meshes")): sys.exit("There are no meshes in %s. Name the full project's Content folder with --content." % content)

    def there(package):
        # Letters large and small as on the disk: the names inside the packed game are not forgiving everywhere.
        return package.startswith("/Game/") and os.path.isfile(os.path.join(content, *package[6:].split("/")) + ".uasset")

    def at_level(package, level):
        """The same thing at another picture level, or None."""
        light = package.endswith("_LT") or re.search(r"_HDL\d?$", package)
        if level == 0:
            if light or not re.search(r"_HD\d?$", package): tries = [package]
            else: tries = [re.sub(r"_HD(\d?)$", r"_HDL\1", package), re.sub(r"_HD\d?$", "_LT", package), re.sub(r"_HD\d?$", "", package)]
        else:
            if not light: tries = [package]
            else: tries = [re.sub(r"_HDL(\d?)$", r"_HD\1", package), re.sub(r"_LT$", "_HD", package), re.sub(r"_(LT|HDL\d?)$", "", package)]
        return next((t for t in tries if there(t)), None)

    sources = [OUT]
    for f in folders:
        found = [p for p in (f, os.path.join(f, "Gloam"), os.path.join(f, "Saved", "Gloam")) if os.path.isfile(os.path.join(p, "Arrivals.txt")) or os.path.isfile(os.path.join(p, "FirstUses.txt"))]
        if not found: print("nothing learned in", f)
        sources += found

    regions, classes = names_of("EGloamBiome"), names_of("EGloamHeroClass")
    learned, gone = {}, set()                       # (place, level) -> package -> age
    for src in sources:
        fresh = {}
        for l in lines(os.path.join(src, "Arrivals.txt")):
            p = l.split("|")
            if len(p) != 4 or p[0] not in regions + ["Mooring"] or not p[1].isdigit() or not p[2].isdigit(): continue
            if not there(p[3]): gone.add(p[3]); continue
            fresh.setdefault((p[0], int(p[1])), {})[p[3]] = int(p[2])
        for key, rows in fresh.items():
            old = {k: v + 1 for k, v in learned.get(key, {}).items()}
            for k, v in rows.items(): old[k] = min(v, old.get(k, v))
            learned[key] = old
    rows = []
    for place in ["Mooring"] + regions:
        for level in range(LEVELS):
            mine = dict(learned.get((place, level), {}))
            own = bool(mine)
            for other in range(LEVELS):             # what only another level has seen
                for package, age in learned.get((place, other), {}).items():
                    same = at_level(package, level)
                    if same: mine[same] = min(mine.get(same, 99), age + (0 if other == level else 1 if own else 0))
            best = sorted(mine.items(), key=lambda kv: (kv[1], kv[0]))[:PER_PLACE]
            rows += ["%s|%d|%d|%s" % (place, level, min(age, 11), package) for package, age in best]

    uses, seen = [], set()
    for src in reversed(sources):                   # the newest first, and they are kept
        for l in reversed(lines(os.path.join(src, "FirstUses.txt"))):
            p = l.split("|")
            if len(p) != 3 or not p[0].isdigit() or int(p[0]) >= len(classes) or not re.fullmatch(r"-1|\d+", p[1]) or int(p[1]) >= len(regions): continue
            if not there(p[2]): gone.add(p[2]); continue
            if l not in seen: seen.add(l); uses.append(l)
    uses = uses[:USES_MOST][::-1]                   # the game reads the newest at the end

    missing = [p for p in ["Mooring"] + regions if not any(r.startswith(p + "|0|") for r in rows)]
    lacking = [c for i, c in enumerate(classes) if sum(u.startswith("%d|" % i) for u in uses) < 10]
    print("%d rows of %d places, %d first uses; %d packages no longer exist" % (len(rows), 1 + len(regions) - len(missing), len(uses), len(gone)))
    print("regions nobody has been to:", ", ".join(missing) or "none")
    print("classes with little or nothing:", ", ".join(lacking) or "none")
    if check:
        held = lines(os.path.join(OUT, "Arrivals.txt"))
        if not held or not lines(os.path.join(OUT, "FirstUses.txt")): print("Content/Learned is empty"); sys.exit(1)
        sys.exit(1 if missing or lacking else 0)
    os.makedirs(OUT, exist_ok=True)
    for name, text in (("Arrivals.txt", rows), ("FirstUses.txt", uses)):
        with open(os.path.join(OUT, name), "w", encoding="utf-8", newline="\n") as f: f.write("\n".join(text) + "\n")
        print("wrote", os.path.join(OUT, name))
    print("Into git (Content is left out of it by this computer's .git/info/exclude):  git add -f Content/Learned")


main()
