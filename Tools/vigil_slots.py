"""Verify the two-launch 15-slot test against the log, pictures and Unreal's saved order.

The only writable target is a brand-new QA folder under Saved. Use --verify to read an existing run.
    python -B Tools/vigil_slots.py Slots01 --exe Saved/VigilStage_Dev01/Windows
    python -B Tools/vigil_slots.py VigilTrial60 --verify --restart VigilTrialReload60
"""
import argparse
from pathlib import Path
import re
import struct
import subprocess
import sys
import zlib

from PIL import Image, ImageStat

from vigil_session import ROOT, SAVED, engine


def check(folder, first, second):
    expected = [
        ("seed", 15), ("shorttap", 15), ("kept", 15), ("cancelled", 15),
        ("cleared", 14), ("picker", 14), ("cleared", 14), ("picker", 14),
        ("replaced", 15), ("reload", 15)
    ]
    visits = []
    shots = []
    for log in (first, second):
        text = log.read_text(encoding="utf8", errors="replace")
        assert text.count("TOUR ends with 0") == 1, log
        assert not re.search("SLOT CHECK FAIL|SLOT GUARD|Error: |Ensure condition failed|Assertion failed", text), log
        visits += [(tag, int(n)) for tag, n in re.findall(r"SLOT CHECK PASS\s+(\w+)\s+(\d+)/15", text)]
        shots.extend(re.findall(r"TOUR > shot (slots\d+_\w+)", text))
    assert visits == expected, visits
    text = first.read_text(encoding="utf8", errors="replace")
    if "SLOT TRANSFER" in text:
        assert text.count("SLOT TRANSFER preserved hero, gear, build and one signed spare at capacity") == 1
        print("PASS equipped spare reconciled against shared storage on rollback")
    assert len(shots) == len(set(shots)) == 11, shots
    for shot in shots:
        with Image.open(folder / "Saved/Tour" / (shot + ".png")) as image:
            assert image.size == (1920, 1080) and ImageStat.Stat(image.convert("L")).stddev[0] > 8, shot
    print("PASS all 10 save checkpoints, including short press, cancel, confirmation, vacancy, replacement and restart")
    directory = folder / "Saved/SaveGames"
    raw = (directory / "HeroSlots.order").read_bytes()
    assert len(raw) == 248 and raw[:4] == b"SLT1"
    assert struct.unpack_from("<I", raw, 244)[0] == zlib.crc32(raw[:-4]), "Damaged slot order"
    heroes = set()
    for index in range(15):
        words = struct.unpack_from("<4I", raw, 4 + 16 * index)
        assert any(words)
        name = "Hero_" + "".join(f"{v:08X}" for v in words)
        assert name not in heroes
        heroes.add(name)
        assert (directory / (name + ".sav")).stat().st_size > 128
    assert heroes == {x.stem for x in directory.glob("Hero_*.sav") if not x.stem.endswith("_bak")}
    archived = {p.parent.name for p in (directory / "Backups").rglob("*.sav")} - heroes
    assert archived, "Deleted hero has no backup"
    print("PASS 15 unique IDs match their files, order checksum intact, recoverable older saves and 11 readable 1080p frames")


def play(folder, program, script, log, adapter=None):
    flags = ["-corelimit=6", "-ExecCmds=t.MaxFPS 36", "-RenderOffscreen", "-windowed", "-ForceRes", "-ResX=1920", "-ResY=1080", "-NoGamepad",
             "-NoLiveCoding", "-NoSound", "-Multiprocess", "-ModelContextProtocolPort=8042", "-unattended",
             "-NoSplash", "-GloamSlotTrial", "-GloamSeed=9977", "-GloamQuality=high",
             f"-GloamTour={ROOT / 'Tools/tours' / script}", f"-UserDir={folder.as_posix()}/", f"-abslog={log}"]
    if adapter is not None:
        flags.remove("-GloamQuality=high")
        flags += [f"-graphicsadapter={adapter}", "-noraytracing","-GloamQuality=small","-UseFixedTimeStep","-FPS=20"]
    if len(program) > 1:
        flags.extend([f"-AssetRegistryCacheRootFolder={ROOT / 'Intermediate'}", "-NoAssetRegistryCacheWrite"])
    print("Running", script, "under", folder, flush=True)
    subprocess.run(program + flags, cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW, check=True, timeout=660)
    if "TOUR ends with 0" not in log.read_text(encoding="utf8", errors="replace"):
        raise RuntimeError("Incomplete slot run. See " + str(log))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tag")
    parser.add_argument("--restart", help="Optional second log name")
    parser.add_argument("--verify", action="store_true")
    parser.add_argument("--exe", type=Path)
    parser.add_argument("--adapter",type=int,choices=range(8))
    args = parser.parse_args()
    again = args.restart or args.tag + "Reload"
    if not all(re.fullmatch("[A-Za-z][A-Za-z0-9_-]{0,50}", s) for s in (args.tag, again)) or again.lower() == args.tag.lower():
        parser.error("Use two unique short file stems")
    root = SAVED / ("QA_" + args.tag)
    log1, log2 = [SAVED / (s + ".log") for s in (args.tag, again)]
    if not args.verify:
        program = engine(args.exe)
        if root.exists() or log1.exists() or log2.exists():
            sys.exit("Choose a new tag to keep all previous saves and logs intact")
        root.mkdir(parents=True, exist_ok=False)
        (root / "gloam_slots.txt").touch(exist_ok=False)
        play(root, program, "vigil_slots.txt", log1, args.adapter)
        play(root, program, "vigil_slots_reload.txt", log2, args.adapter)
    check(root, log1, log2)
