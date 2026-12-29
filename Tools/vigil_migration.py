"""Prove a migration with two Windows builds, creating only fresh synthetic profiles.

From C:/Games/Gloamdelve:
 python -B Tools/vigil_migration.py Trial1 --stage Dev05
 python -B Tools/vigil_migration.py Ship1

The first run writes a 1.0 test hero, the second exercises the 2.0 backup
test on a separate copy, and the third reopens another copy of that result.
There is no argument for a user's save directory. No player data is inspected.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import time
import zlib

ROOT = Path(__file__).resolve().parents[1]
HERE = ROOT / "Saved" / "VigilMigration"
MARK = "Synthetic profile for Gloamdelve migration checks"
GUID = re.compile(r"[0-9a-fA-F]{32}")


def need(value, note):
    if not value:
        raise RuntimeError(note)


def valid_tag(tag):
    if not re.fullmatch(r"[A-Za-z][A-Za-z0-9_-]{0,47}", tag):
        raise argparse.ArgumentTypeError("Expected a short label starting with a letter")
    return tag


def program(stage=None, old=False, release=None):
    folder = ROOT / ("Saved/VigilStage_" + stage + "/Windows" if stage else
                     ("Dist/Gloamdelve 1.0" if old else "Dist/Gloamdelve 2.0"))
    if release is not None:
        need(not stage and not old and release.is_absolute() and release.name=="Gloamdelve 2.0","Use the absolute 2.0 release folder")
        folder=release
    folder = folder.resolve(strict=True)
    need(release is not None or folder.is_relative_to(ROOT), f"Unexpected stage {folder}")
    base = folder / "Gloamdelve/Binaries/Win64"
    binary = base / "Gloamdelve-Win64-Shipping.exe"
    if stage and not binary.exists():
        binary = base / "Gloamdelve.exe"
    binary = binary.resolve(strict=True)
    need(binary.is_file() and binary.is_relative_to(folder), f"Missing program in {folder}")
    return binary


def check_book(profile):
    return (profile / "check_hero.txt").read_text(encoding="utf-8-sig").strip()


def files(profile):
    return profile / "Saved/SaveGames"


def digest(profile):
    return {p.name: hashlib.sha256(p.read_bytes()).hexdigest()
            for p in files(profile).glob("*") if p.is_file()}


def contents(file):
    raw = file.read_bytes()
    need(len(raw) > 12 and raw[:4] == b"GLOM", f"Bad envelope {file}")
    size, checksum = struct.unpack_from("<II", raw, 4)
    body = raw[12:]
    need(size == len(body) and zlib.crc32(body) == checksum, f"CRC/length mismatch {file}")
    need(body.startswith(b"GVAS"), f"Unexpected UE save header {file}")
    return body


def names(body, word):
    # UE saves enum values as FNames. Accommodate either ANSI or wide literals.
    views = [body.decode("latin1"), body.decode("utf-16-le", "ignore"), body[1:].decode("utf-16-le","ignore")]
    return {item for text in views for item in re.findall(r"EGloam" + word + r"::([a-zA-Z0-9_]+)\x00", text)}


def profile_state(profile, guid, legacy):
    need(GUID.fullmatch(guid) and guid == check_book(profile), "Different hero ID")
    folder = files(profile)
    main = folder / ("Hero_" + guid + ".sav")
    backup = folder / ("Hero_" + guid + "_bak.sav")
    live = [p for p in folder.glob("Hero_*.sav") if not p.stem.lower().endswith("_bak")]
    need(live == [main], f"Expected exactly one synthetic hero in {folder}")
    body = contents(main)
    contents(backup)
    contents(folder / "Options.sav")
    need(b"Lampstaff" in body.replace(b"\0",b""), "Starter equipment missing")
    skills = names(body, "Spell")
    required = {"LampDart", "GlassLance"}
    if not legacy:
        required.update(("TidalRing", "VoltTether", "StillPool", "LensWard"))
    need(required <= skills, f"Missing Wizard spell names {required-skills}")
    tags = re.findall(rb"EGloam(?:Spell|Power)\x00.{0,94}?(?:ByteProperty|UInt16Property)\x00", body, re.S)
    widths = sorted({"byte" if b"ByteProperty" in t else "uint16" for t in tags})
    # The engine may use earlier tag layouts that do not include the underlying type.
    if widths:
        need(("byte" if legacy else "uint16") in widths, f"Unexpected enum tag width {widths}")
    return {"id": guid, "hero_bytes": len(body), "spell_names": sorted(skills),
            "enum_tags": widths, "powers": sorted(names(body, "Power")),
            "save_sha256": digest(profile)}


def fresh(path, source=None):
    path.mkdir(exist_ok=False)
    (path / "gloam_check.txt").write_text(MARK, encoding="utf-8")
    config = path / "Saved/Config/Windows"
    config.mkdir(parents=True)
    (config / "GameUserSettings.ini").write_text(
        "[/Script/Engine.GameUserSettings]\nVersion=5\nFrameRateLimit=30.000000\n"
        "bUseVSync=False\nFullscreenMode=2\nResolutionSizeX=1280\nResolutionSizeY=720\n",
        encoding="utf-8")
    if source is not None:
        # Copy only synthetic state. Never copy reports, screenshots or application logs.
        need(source.parent == path.parent and source != path, "Profile must be a sibling from this run")
        note = check_book(source)
        need(GUID.fullmatch(note), "Invalid first check note")
        (path / "check_hero.txt").write_text(note,encoding="utf-8")
        shutil.copytree(files(source), files(path))
        before = source / "Saved/Before_2_0"
        if before.is_dir():
            shutil.copytree(before,path / "Saved/Before_2_0")


def launch(binary, profile, number, render, adapter):
    page = profile / f"check_{number}.txt"
    need(not page.exists(), "No report may survive from a previous run")
    cmd = [str(binary), "-userdir=" + profile.as_posix() + "/", "-GloamCheck",
           "-GloamCheckCap=30", "-GloamQuality=small", "-corelimit=4",
           "-unattended", "-NoSplash", "-NoGamepad", "-NoSound", "-windowed",
           "-RenderOffscreen", "-ResX=1280", "-ResY=720", "-ForceRes"]
    if not render:
        cmd.append("-NullRHI")
    elif adapter is not None:
        cmd.extend([f"-graphicsadapter={adapter}", "-noraytracing"])
    print(profile.name, binary, "offscreen" if render else "NullRHI", flush=True)
    began = time.monotonic()
    # Run the actual Win64 executable, so timeout handling can affect only our child.
    run = subprocess.run(cmd, cwd=binary.parent, timeout=390,
                         creationflags=subprocess.CREATE_NO_WINDOW, check=False)
    need(run.returncode == 0, f"{binary.name} returned {run.returncode}")
    need(page.exists(), f"No {page}. If NullRHI is unavailable, use a fresh tag and --render.")
    text = page.read_text(encoding="utf-8-sig")
    print(text.rstrip(), flush=True)
    need("DONE 0 bad" in text and "BAD " not in text, f"Unsuccessful check {page}")
    req = ["the title page is open", "floor 1 stands", "the hero stands in the list"]
    if number == 1:
        req.extend(["Shipping, start 1", "a new hero was made and saved", "the harbor stands"])
    else:
        req.extend(["the options of the first start are there", "the hero of the first start is there",
                    "the first start left its note", "with a broken file the backup takes over"])
        coins = re.search(r"with what was found \((\d+) filings\)", text)
        need(coins and int(coins[1]) >= 777, "Filings lost")
    for token in req:
        need(token in text, f"Missing check {token}")
    # GloamLastRun::Begin skips !FApp::CanEverRender(). Headless checks
    # still require a zero process exit, full report and no crashes.
    if render:
        need("ended by itself" in (profile/"Saved/LastRun.txt").read_text(encoding="utf-8-sig"),
             f"Unclean shutdown in {profile}")
    need(not any((profile/"Saved/Crashes").glob("*")), f"Crash report in {profile}")
    return round(time.monotonic()-began,1)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tag", type=valid_tag)
    parser.add_argument("--release",type=Path,help="Full path when the new 2.0 folder is on another drive")
    parser.add_argument("--stage", type=valid_tag, help="Use this test stage for 2.0 (default: Dist/Gloamdelve 2.0)")
    parser.add_argument("--render", action="store_true", help="Opt into capped, offscreen rendering if NullRHI is unavailable")
    parser.add_argument("--adapter", type=int, choices=range(8),help="Adapter index in --render mode")
    args = parser.parse_args()
    if args.adapter is not None and not args.render:
        parser.error("--adapter requires --render")
    need(HERE.resolve() == HERE, "Unexpected test location")
    HERE.mkdir(parents=True, exist_ok=True)
    old = program(old=True)
    new = program(args.stage,release=args.release)
    need(old != new, "Use two different builds")
    folder = HERE / ("run_" + args.tag)
    folder.mkdir(exist_ok=False)
    report = {"legacy":str(old), "candidate":str(new), "profiles":{}}
    profiles=[]
    for i,label in enumerate(("legacy","upgraded","reopened")):
        profile = folder / label
        fresh(profile,profiles[-1] if i else None)
        elapsed = launch(old if i==0 else new, profile,1 if i==0 else 2,args.render,args.adapter)
        if i==0:
            guid=check_book(profile)
        state = profile_state(profile,guid,legacy=i==0)
        if i:
            before=profile/"Saved/Before_2_0"
            need((before/"SNAPSHOT.txt").is_file(),"No completed pre-upgrade archive")
            saved={p.name:hashlib.sha256(p.read_bytes()).hexdigest()
                   for p in (before/"SaveGames").glob("*.sav")}
            expected={k:v for k,v in report["profiles"]["legacy"]["save_sha256"].items() if k.endswith(".sav")}
            need(len(expected)>=4 and expected==saved,"Pre-upgrade file bytes changed or are missing")
            state["original_save_sha256"]=saved
            print("PASS exact original 1.0 files after",label,len(saved))
        state["wall_seconds"] = elapsed
        report["profiles"][label] = state
        profiles.append(profile)
        for previous in profiles[:-1]:
            need(report["profiles"][previous.name]["save_sha256"]==digest(previous), "Source copy changed")
        (folder/"evidence.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
    print("PASS same GUID, starter gear, skill names, options, currency, backup recovery and reopen")
    print(folder/"evidence.json")


if __name__ == "__main__":
    main()
