"""Says whether a packaged release is well: looks at its files, starts it twice, and lets it prove itself.

  python Tools/check_release.py [release folder] [--files] [--keep] [--minutes 12]

The game plays its own check (Source/Gloamdelve/Dev/GloamSelfCheck.cpp): title, a new hero, the harbor, floor 1, back to the title, quit; then it is started
again, finds hero, options and finds, survives a broken save file, and quits. That needs three things at once that no player has by accident: the switch
-GloamCheck, a folder of its own for saves (-userdir), and a file with a certain name in that folder. The heroes of this computer are never touched, and
this script looks whether that is so.

--files   only the files, nothing is started        --keep   keep the folder with pages and pictures even when all is well
Exit code: how many things are wrong. Works for a Development package as well, where a clean folder is not asked for.
"""
import argparse, json, os, shutil, struct, subprocess, sys, tempfile, time, zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / "release"))
from make_release import unwanted                                   # noqa: E402  one list for both

bad = 0


def judge(good, what):
    global bad
    bad += not good
    print(("ok   " if good else "BAD  ") + what, flush=True)
    return good


def listing(folder):
    return {p.relative_to(folder).as_posix(): (p.stat().st_size, p.stat().st_mtime_ns) for p in folder.rglob("*") if p.is_file()} if folder.exists() else {}


def properties(exe):
    ask = "$v = (Get-Item -LiteralPath $env:GLOAM_EXE).VersionInfo; @{ Company = $v.CompanyName; Product = $v.ProductName; Version = $v.ProductVersion; Copyright = $v.LegalCopyright } | ConvertTo-Json"
    out = subprocess.run(["powershell", "-NoProfile", "-Command", ask], capture_output=True, text=True, env={**os.environ, "GLOAM_EXE": str(exe)})
    try: return json.loads(out.stdout)
    except ValueError: return {}


def light(png):
    """Mean and spread of brightness of a PNG of 8 bits, on every 16th row or so. None when it cannot be read."""
    data = png.read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n": return None
    at, body, head = 8, b"", None
    while at < len(data):
        n, kind = struct.unpack(">I4s", data[at:at + 8]); part = data[at + 8:at + 8 + n]; at += 12 + n
        if kind == b"IHDR": head = struct.unpack(">IIBBBBB", part)
        elif kind == b"IDAT": body += part
    w, h, depth, color = head[:4]
    if depth != 8 or color not in (2, 6) or head[6]: return None
    step = 3 if color == 2 else 4
    raw, line, before, seen = zlib.decompress(body), w * step, bytearray(w * step), []
    for y in range(h):
        how, row = raw[y * (line + 1)], bytearray(raw[y * (line + 1) + 1:(y + 1) * (line + 1)])
        if how:
            for i in range(line):
                a, b, c = row[i - step] if i >= step else 0, before[i], before[i - step] if i >= step else 0
                if how == 1: add = a
                elif how == 2: add = b
                elif how == 3: add = (a + b) >> 1
                else:
                    p = a + b - c; pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                    add = a if pa <= pb and pa <= pc else b if pb <= pc else c
                row[i] = (row[i] + add) & 255
        before = row
        if y % 16 == 0: seen += [sum(row[x:x + 3]) / 3 for x in range(0, line, step * 16)]
    mean = sum(seen) / len(seen)
    return mean, (sum((v - mean) ** 2 for v in seen) / len(seen)) ** 0.5


def files(game):
    shipping = game / "Gloamdelve/Binaries/Win64/Gloamdelve-Win64-Shipping.exe"
    release = shipping.exists()
    print("ok   built as Shipping" if release else "     this is a Development package, not the one for players")
    real = shipping if release else game / "Gloamdelve/Binaries/Win64/Gloamdelve.exe"
    if not judge(real.exists(), f"the program itself: {real.name}"): return
    judge(next((game / "Gloamdelve/Content/Paks").glob("*.utoc"), None) is not None, "the content is packed")
    judge(not (game / "Gloamdelve/Content/Stories").exists(), "the stories are packed too, not lying open")
    if not release: return
    left = [p.relative_to(game).as_posix() for p in unwanted(game)]
    judge(not left, "nothing that only developers need" + (": " + ", ".join(left[:6]) if left else ""))
    for name in ("HOW TO PLAY.html", "LICENSES.txt"): judge((game / name).exists(), f"{name} lies beside the game")
    for exe in (game / "Gloamdelve.exe", real):
        said = properties(exe)
        judge("Epic" not in str(said.get("Company")) and "Fill out" not in str(said.get("Copyright")), f"{exe.name}: made by '{said.get('Company')}', '{said.get('Copyright')}'")
        judge(said.get("Product") == "Gloamdelve" and "1.0" in str(said.get("Version")), f"{exe.name}: '{said.get('Product')}', version '{said.get('Version')}'")
    body = real.read_bytes()
    for name in {os.environ.get("USERNAME", "")} - {""}:
        many = body.count(("Users\\" + name).encode()) + body.count(("Users\\" + name).encode("utf-16-le"))
        print(f"     the program names the folder Users\\{name} {many} times (paths of the engine's source; harmless, but it is seen)")


def mine(mark):
    """Process numbers of what this check has started: only those carry the folder made a moment ago on their command line."""
    ask = "Get-CimInstance Win32_Process | Where-Object { $_.CommandLine -like ('*' + $env:GLOAM_MARK + '*') -and $_.Name -like 'Gloamdelve*' } | ForEach-Object { $_.ProcessId }"
    out = subprocess.run(["powershell", "-NoProfile", "-Command", ask], capture_output=True, text=True, env={**os.environ, "GLOAM_MARK": mark})
    return [int(n) for n in out.stdout.split()]


def start(game, own, number, limit):
    page = own / f"check_{number}.txt"
    began = time.time()
    job = subprocess.Popen([str(game / "Gloamdelve.exe"), f"-userdir={own.as_posix()}/", "-GloamCheck", "-unattended", "-windowed", "-ResX=1280", "-ResY=720"], cwd=str(game))
    done = lambda: page.exists() and "DONE" in page.read_text(encoding="utf-8", errors="replace")
    quiet = 0
    while time.time() - began < limit:
        time.sleep(2)
        if done() and job.poll() is not None and not mine(own.name): break
        # The small program at the top may end before the game does. Without either of them nothing more will come.
        if not done() and job.poll() is not None:
            quiet = 0 if mine(own.name) else quiet + 1
            if quiet >= 5: break
    left = mine(own.name)
    if left:
        for pid in left: subprocess.run(["taskkill", "/PID", str(pid), "/F"], capture_output=True)
    if job.poll() is None: job.kill()
    print(f"--- start {number}: {time.time() - began:.0f} s")
    judge(not left, "the game closed by itself" if not left else "the game had to be stopped")
    if judge(page.exists(), "the game wrote its page"):
        global bad
        text = page.read_text(encoding="utf-8", errors="replace"); print(text.rstrip())
        bad += sum(l.startswith("BAD") for l in text.splitlines())
        judge("DONE" in text, "it came to the end of its check")
    end = own / "Saved/LastRun.txt"
    judge(end.exists() and "ended by itself" in end.read_text(encoding="utf-8", errors="replace"), "it says itself that it closed as it should")
    crashes = [p.name for p in (own / "Saved/Crashes").glob("*")] if (own / "Saved/Crashes").exists() else []
    judge(not crashes and not job.returncode, "no crash" if not crashes else f"crashed: {crashes}")


def main():
    ask = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ask.add_argument("game", nargs="?", default=str(HERE.parent / "Dist/Gloamdelve 1.0"))
    ask.add_argument("--files", action="store_true"); ask.add_argument("--keep", action="store_true"); ask.add_argument("--minutes", type=float, default=12.0)
    how = ask.parse_args(); game = Path(how.game).resolve()
    if not judge((game / "Gloamdelve.exe").exists(), f"the game: {game}"): sys.exit(1)
    files(game)
    if not how.files:
        own = Path(tempfile.mkdtemp(prefix="gloam_check_"))
        (own / "gloam_check.txt").write_text("A folder for the check of a release. It may be deleted.\n")
        heroes = Path(os.environ["LOCALAPPDATA"]) / "Gloamdelve/Saved/SaveGames"
        before, inside = listing(heroes), listing(game)
        for number in (1, 2): start(game, own, number, how.minutes * 60)
        print("--- afterwards")
        judge(listing(heroes) == before, f"the heroes of this computer were not touched ({len(before)} files)")
        new = [n for n, v in listing(game).items() if inside.get(n) != v]
        if (game / "Gloamdelve/Binaries/Win64/Gloamdelve-Win64-Shipping.exe").exists(): judge(not new, "the game writes nothing into its own folder" + (": " + ", ".join(new[:4]) if new else ""))
        judge(next((own / "Saved/SaveGames").glob("Hero_*.sav"), None) is not None, "heroes lie in the folder for saves")
        shots = sorted(own.glob("*.png"))
        judge(len(shots) >= 5, f"{len(shots)} pictures")
        for shot in shots:
            seen = light(shot)
            if seen: judge(seen[0] > 25 and seen[1] > 15, f"{shot.name}: brightness {seen[0]:.0f}, spread {seen[1]:.0f}")
            else: print(f"     {shot.name} could not be measured, look at it")
        if bad or how.keep: print("pages and pictures:", own)
        else: shutil.rmtree(own, ignore_errors=True)
    print("THE RELEASE IS WELL" if not bad else f"{bad} THINGS ARE WRONG")
    sys.exit(min(bad, 99))


if __name__ == "__main__": main()
