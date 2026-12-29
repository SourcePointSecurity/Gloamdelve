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
    try:
        from PIL import Image
    except ImportError:
        pass
    else:
        with Image.open(png) as im:
            pixels=im.convert("RGB").load()
            seen = [sum(pixels[x,y])/3 for y in range(0,im.height,16) for x in range(0,im.width,16)]
            mean=sum(seen)/len(seen)
            return mean, (sum((v-mean)**2 for v in seen)/len(seen))**0.5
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


def files(game, stage=False):
    shipping = game / "Gloamdelve/Binaries/Win64/Gloamdelve-Win64-Shipping.exe"
    release = shipping.exists()
    print("ok   built as Shipping" if release else "     this is a Development package, not the one for players")
    real = shipping if release else game / "Gloamdelve/Binaries/Win64/Gloamdelve.exe"
    if not judge(real.exists(), f"the program itself: {real.name}"): return
    judge(next((game / "Gloamdelve/Content/Paks").glob("*.utoc"), None) is not None, "the content is packed")
    judge(not (game / "Gloamdelve/Content/Stories").exists(), "the stories are packed too, not lying open")
    if stage:
        if not judge(release, "staged Win64 Shipping executable"): return
        # Unreal stages the playable files before the release assembly step adds manuals and notices.
        required = ["Gloamdelve/Content/Splash/Splash.bmp", "Engine/Extras/Redist/en-us/vc_redist.x64.exe"]
        required += ["Gloamdelve/Content/Paks/" + part for part in
                     ("global.utoc", "global.ucas", "Gloamdelve-Windows.utoc", "Gloamdelve-Windows.ucas", "Gloamdelve-Windows.pak")]
        for name in required:
            path = game / name
            judge(path.is_file() and path.stat().st_size > 0, "staged " + name)
        return
    if not release: return
    left = [p.relative_to(game).as_posix() for p in unwanted(game)]
    judge(not left, "nothing that only developers need" + (": " + ", ".join(left[:6]) if left else ""))
    for name in ("HOW TO PLAY.html", "LICENSES.txt"): judge((game / name).exists(), f"{name} lies beside the game")
    if game.name != "Gloamdelve 1.0":
        splash = game / "Gloamdelve/Content/Splash/Splash.bmp"
        if judge(splash.is_file(), "the launch splash is packaged"):
            bmp = splash.read_bytes()
            judge(bmp[:2]==b"BM" and len(bmp)>54 and struct.unpack_from("<ii",bmp,18)==(1920,1080), "1920 x 1080 launch splash")
            source = HERE.parent / "Content/Splash/Splash.bmp"
            if source.exists():
                judge(bmp==source.read_bytes(), "the splash matches the source art")
        judge((game / "Engine/Extras/Redist/en-us/vc_redist.x64.exe").is_file(), "the x64 runtime installer is present")
        for name in ("global.utoc", "global.ucas", "Gloamdelve-Windows.utoc", "Gloamdelve-Windows.ucas", "Gloamdelve-Windows.pak"):
            part = game / "Gloamdelve/Content/Paks" / name
            judge(part.is_file() and part.stat().st_size>0, "packed " + name)
        for name in ("FIELD_GUIDE.html", "ATLAS.html", "BESTIARY.html", "WHAT'S NEW.html", "RELEASE NOTES.txt"):
            judge((game / name).is_file(), f"{name} lies beside the game")
        judge(len(list((game / "FieldGuide").glob("T_*.webp"))) == 7010, "the field guide includes 7,010 images")
        judge((game / "Atlas").is_dir(), "atlas art is packed with the offline guide")
        judge(len(list((game / "Encounters").glob("*.webp")))==193, "all 193 encounter pictures are included")
        from whats_new import PAGES
        frames = {p.stem for p in (game / "FirstDescent").glob("*.png")}
        judge({row[0] for row in PAGES} == frames, "all illustrated tour pictures are present")
    for exe in (game / "Gloamdelve.exe", real):
        said = properties(exe)
        judge("Epic" not in str(said.get("Company")) and "Fill out" not in str(said.get("Copyright")), f"{exe.name}: made by '{said.get('Company')}', '{said.get('Copyright')}'")
        judge(said.get("Product") == "Gloamdelve" and ("1.0" if game.name == "Gloamdelve 1.0" else "2.0") in str(said.get("Version")), f"{exe.name}: '{said.get('Product')}', version '{said.get('Version')}'")
    body = real.read_bytes()
    for name in {os.environ.get("USERNAME", "")} - {""}:
        many = body.count(("Users\\" + name).encode()) + body.count(("Users\\" + name).encode("utf-16-le"))
        print(f"     the program names the folder Users\\{name} {many} times (paths of the engine's source; harmless, but it is seen)")


def mine(mark):
    """Process numbers of what this check has started: only those carry the folder made a moment ago on their command line."""
    ask = "Get-CimInstance Win32_Process | Where-Object { $_.CommandLine -like ('*' + $env:GLOAM_MARK + '*') -and $_.Name -like 'Gloamdelve*' } | ForEach-Object { $_.ProcessId }"
    out = subprocess.run(["powershell", "-NoProfile", "-Command", ask], capture_output=True, text=True, env={**os.environ, "GLOAM_MARK": mark})
    return [int(n) for n in out.stdout.split()]


def start(game, own, number, limit, gpu=None, pad=False, size=(1920,1080), cap=45):
    page = own / f"check_{number}.txt"
    began = time.time()
    job = subprocess.Popen([str(game / "Gloamdelve.exe"), f"-userdir={own.as_posix()}/", "-GloamCheck", f"-GloamCheckCap={cap}", "-corelimit=6", "-unattended", "-windowed", "-RenderOffscreen", "-NoSplash", "-NoGamepad", f"-ResX={size[0]}", f"-ResY={size[1]}", "-ForceRes"] + (["-GloamCheckPad"] if pad else []) + ([f"-graphicsadapter={gpu}", "-noraytracing"] if gpu is not None else []), cwd=str(game), creationflags=subprocess.CREATE_NO_WINDOW)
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
        judge(f"window {size[0]} x {size[1]}" in text, f"the viewport is {size[0]} by {size[1]}")
        if pad:
            sequence = [line.split("Pad ",1)[1].split(" ",1)[0] for line in text.splitlines() if "Pad " in line]
            judge(sequence == [f"{i:02d}" for i in range(1,13)], f"{len(sequence)} controller transitions in order")
            required = ("bindings","reactions","field","filtered","satchel","skills","attributes")
            missing = [s for s in required if not (own / f"{number}_{s}.png").is_file()]
            judge(not missing, "all menu screens were captured" if not missing else f"Missing screens {missing}")
    end = own / "Saved/LastRun.txt"
    judge(end.exists() and "ended by itself" in end.read_text(encoding="utf-8", errors="replace"), "it says itself that it closed as it should")
    crashes = [p.name for p in (own / "Saved/Crashes").glob("*")] if (own / "Saved/Crashes").exists() else []
    judge(not crashes and not job.returncode, "no crash" if not crashes else f"crashed: {crashes}")


def verify_views(own, size):
    from PIL import Image, ImageChops, ImageStat
    for number in (1,2):
        views = {}
        for kind in ("bindings","reactions","field","filtered","satchel","skills","attributes"):
            png = own / f"{number}_{kind}.png"
            if not judge(png.is_file(),f"frame {number} {kind}"): continue
            with Image.open(png) as frame:
                if frame.size != size:
                    judge(False, f"{png.name} is {frame.size}, expected {size}")
                views[kind] = frame.convert("L").resize((160,90),Image.Resampling.BOX)
        if len(views)==7:
            # A controller press can leave the same top-level screen active.
            # Check rendered output as well as the underlying menu state.
            diff, pair = min((ImageStat.Stat(ImageChops.difference(a,b)).mean[0],(k,j))
                             for k,a in views.items() for j,b in views.items() if k<j)
            judge(diff>0.75, f"seven distinct controller views, closest {pair} differ by {diff:.2f}")


def main():
    ask = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ask.add_argument("--stage", action="store_true", help="Test a Win64 Shipping stage before the guides and notices have been added")
    ask.add_argument("--pad",action="store_true",help="Send simulated controller inputs through Slate and verify menu transitions on both launches")
    ask.add_argument("--size", choices=("1280x720","1024x768","1600x900","1920x1080","2560x1440","2560x1080","3440x1440"), default="1920x1080")
    ask.add_argument("--cap",type=int,choices=(30,36,45,60),default=45)
    ask.add_argument("game", nargs="?", default=str(HERE.parent / "Dist/Gloamdelve 2.0"))
    ask.add_argument("--adapter",type=int,choices=range(8),help="Choose a DirectX adapter and use software tracing for a compatibility test")
    ask.add_argument("--files", action="store_true"); ask.add_argument("--keep", action="store_true"); ask.add_argument("--minutes", type=float, default=12.0)
    how = ask.parse_args(); game = Path(how.game).resolve()
    if not judge((game / "Gloamdelve.exe").exists(), f"the game: {game}"): sys.exit(1)
    files(game, stage=how.stage)
    if not how.files:
        own = Path(tempfile.mkdtemp(prefix="gloam_check_"))
        (own / "gloam_check.txt").write_text("A folder for the check of a release. It may be deleted.\n")
        heroes = Path(os.environ["LOCALAPPDATA"]) / "Gloamdelve/Saved/SaveGames"
        before, inside = listing(heroes), listing(game)
        size = tuple(map(int,how.size.split('x')))
        for number in (1, 2): start(game, own, number, how.minutes * 60, how.adapter, how.pad, size, how.cap)
        print("--- afterwards")
        judge(listing(heroes) == before, f"the heroes of this computer were not touched ({len(before)} files)")
        new = [n for n, v in listing(game).items() if inside.get(n) != v]
        if (game / "Gloamdelve/Binaries/Win64/Gloamdelve-Win64-Shipping.exe").exists(): judge(not new, "the game writes nothing into its own folder" + (": " + ", ".join(new[:4]) if new else ""))
        judge(next((own / "Saved/SaveGames").glob("Hero_*.sav"), None) is not None, "heroes lie in the folder for saves")
        shots = sorted(own.glob("*.png"))
        judge(len(shots) >= (19 if how.pad else 5), f"{len(shots)} pictures")
        if how.pad:
            verify_views(own, size)
        for shot in shots:
            seen = light(shot)
            if seen: judge(seen[0] > 25 and seen[1] > 15, f"{shot.name}: brightness {seen[0]:.0f}, spread {seen[1]:.0f}")
            else: print(f"     {shot.name} could not be measured, look at it")
        if bad or how.keep: print("pages and pictures:", own)
        else: shutil.rmtree(own, ignore_errors=True)
    print(("STAGE PASSED" if how.stage else "THE RELEASE IS WELL") if not bad else f"{bad} THINGS ARE WRONG")
    sys.exit(min(bad, 99))


if __name__ == "__main__": main()
