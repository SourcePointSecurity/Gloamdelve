"""Check rendered resolution, AA, sampled assets, timing information and input traces in QA_* results."""
from argparse import ArgumentParser
from pathlib import Path
import re

from PIL import Image, ImageStat

SAVED = Path(__file__).resolve().parents[1] / "Saved"


def verify(label, size, mode):
    log = (SAVED / (label + ".log")).read_text(encoding="utf-8", errors="replace")
    folder = SAVED / ("QA_" + label) / "Saved/Tour"
    assert "TOUR ends with 0" in log and not re.search(r"(?:Error: |Fatal error:|Ensure condition failed)", log), label
    images = sorted(folder.glob("*.png"))
    assert images, folder
    for image in images:
        with Image.open(image) as shot:
            assert shot.size == size, (image.name, shot.size)
            sample = ImageStat.Stat(shot.convert("L"))
            assert sample.stddev[0] > 9, (image.name, sample.stddev)
    print(label, len(images), "readable frames", size)
    if mode == "quality":
        found = re.findall(r"QUALITY level (\w+) \(wish (\w+)\), window (\d+)x(\d+) at ([\d.]+) percent.*?average ([\d.]+) ms", log)
        sampling = re.findall(r"SAMPLING AA (\d+), anisotropy (\d+), TSR history (\d+), mip bias (-?\d+)", log)
        assert len(found) == len(sampling) == 6, (found, sampling)
        for shot, (level, wish, w, h, pct, ms), (aa, aniso, tsr, bias) in zip(range(6), found, sampling):
            print("  ", level, "at", pct, "%", "AA", aa, "anisotropy", aniso, "TSR", tsr, "mip bias", bias, "ms", ms)
            assert level.lower() == wish.lower() == ["small", "high", "ultra"][shot // 2], (level, wish)
            assert (int(w), int(h)) == size
            assert float(pct)*int(h)/100 >= min(int(h), 1080) - 2
            assert aa == "4" and aniso == "16" and int(tsr) >= 100 and int(bias) == 0
        assert len(images) == 3
    elif mode == "laptop":
        samples=re.findall(r"QUALITY level (\w+) .*?window (\d+)x(\d+) at ([\d.]+) percent .*?frames (\d+), average ([\d.]+) ms, worst ([\d.]+) ms.*?card ([\d.]+) ms",log)
        assert len(samples)==2*len(images)==12,len(samples)
        for image,row in zip(images,samples[1::2]):
            level,w,h,pct,n,ms,worst,gpu=row
            assert (int(w),int(h))==size and float(pct)>=99.9 and int(n)>=12,row
            print(f"  {image.stem} {n} frames, {ms} ms avg, {worst} ms max, {gpu} ms GPU")
        assert log.count("SAMPLING AA 4, anisotropy 16")==len(samples)
    elif mode == "auto":
        measured = re.findall(r"QUALITY level (\w+) \(wish (\w+)\), window (\d+)x(\d+) at ([\d.]+) percent.*?average ([\d.]+) ms", log)
        trace = re.findall(r"SAMPLING AA (\d+), anisotropy (\d+), TSR history (\d+), mip bias (-?\d+)", log)
        assert len(trace)==len(measured)==4 and len(images)==2,(measured,trace)
        for (level, wish, w, h, pct, ms), (aa, aniso, tsr, bias) in zip(measured,trace):
            assert wish.lower().startswith("auto") and (int(w),int(h))==size and float(pct)>=99.9
            assert aa=="4" and aniso=="16" and int(tsr)>=100 and int(bias)==0
            print(f"  {level} {w} x {h} at {pct}%, AA {aa}, {aniso}x filtering, {ms}ms/frame")
        assert not re.search(r"Virtual Shadow Map Page Pool overflow|Picture quality: .*(?:can only change at start|does not exist)",log)
    elif mode == "controller":
        snapshots = [(int(level), int(screen)) for level, screen in re.findall(r"TOUR facts: floor (\d+), .*?screen (\d+),", log)]
        # Current title focus survives the trip to Options. Guard against silently testing the wrong page.
        route = [(0, 9)] * 4 + [(0, 1), (0, 3), (0, 3), (1, 0), (1, 4), (1, 6), (1, 8), (1, 8), (0, 1)]
        assert snapshots == route, (snapshots, route)
        traces = re.findall(r"Gloam controller check (\d+)/18, input mask 0x([0-9a-f]+), move 0x([0-9a-f]+) aim 0x([0-9a-f]+) travel (\d+)/(\d+)", log)
        assert len(traces) == 1 and tuple(map(int, traces[0][:1])) == (18,), traces
        number, mask, left, right, lt, rt = traces[0]
        assert (int(mask, 16), int(left, 16), int(right, 16), int(lt), int(rt)) == (0x3ffff, 255, 255, 100, 100), traces
        assert all((folder / ("controller_" + key + ".png")).exists() for key in ("empty", "ranges", "released", "exit", "play", "saved"))
        slot = folder.parent / "SaveGames"
        heroes = list(slot.glob("Hero_*.sav"))
        assert len([x for x in heroes if "_bak" not in x.stem]) == 1 and (slot/"HeroSlots.order").is_file(), heroes
        print("  All controls pressed, both sticks 8/8, both trigger peaks 100%, one new hero saved")
    elif mode == "guard":
        status = re.findall(r"GUARD enabled (\d) attached (\d) paused (\d) speed ([0-9.]+) reason ([^\r\n]*)", log)
        screens = re.findall(r"TOUR facts: floor \d+, .*?screen (\d+), paused (\d+)", log)
        assert len(status) == 10 and len(images) == 3, status
        print("  Unreal reports a connected gamepad on", sum(x[1]=="1" for x in status), "of 10 samples")
        assert all(x[0] == "1" for x in status)
        assert screens == [("8", "1"), ("0", "0"), ("0", "0")] * 3, screens
        for index, keyword in enumerate(("pad is gone", "another window", "computer was asleep")):
            held, resumed, settled = status[3*index+1:3*index+4]
            print("  ", keyword, held[2:], resumed[2:], settled[2:])
            assert keyword in held[-1] and held[2] == "1", held
            assert resumed[2] == "0" and not resumed[4] and .01 < float(resumed[3]) < .95, resumed
            assert settled[2] == "0" and not settled[4] and abs(float(settled[3])-1.) < .005, settled
    elif mode in {"water", "water-old"}:
        import numpy as np
        states = re.findall(r"on, level (\d), field of (\d+) dots over (\d+) m, (\w+), (\d+) steps last frame, (\d+) wet tiles, (\d+) deep sheets, (\d+) in or from the water, (\d+) films", log)
        assert len(states) == 5, states
        level = int(states[0][0])
        expected = ([256, 512, 1024] if mode == "water-old" else [1088, 1152, 1536])[level]
        for tier, field, span, state, steps, cells, deep, bodies, films in states:
            assert int(tier) == level and int(field) == expected and int(cells) > 0, states
            assert state == "awake" and 0 <= int(steps) <= 5, states
        assert all(int(s[-1]) > 0 for s in states[1:3]), states
        frames = re.findall(r"QUALITY level (\w+).*?average ([\d.]+) ms, .*?card ([\d.]+) ms", log)
        assert len(images) == 9 and len(frames) == 3
        print("  Ripple field", expected, "timings (preset, frame ms, card ms)", frames)
        def center(name):
            with Image.open(folder / name) as source:
                w, h = size
                return np.array(source.crop((int(.25*w), int(.24*h), int(.75*w), int(.76*h))).convert("RGB"), dtype=np.int16)
        # Check the visible playfield, excluding the HUD, in addition to the simulator readback.
        prev = None
        for name in ("old_01", "new_01", "new_02_ring", "new_03_wake", "new_04_ice", "new_05_oil", "new_06_live", "new_07_blow", "new_08_prints"):
            shot = center(name + ".png")
            if prev is not None:
                pct = (np.max(np.abs(prev-shot), axis=2) >= 10).mean()
                assert pct > .005, (name, pct)
                print("  ", name, f"{pct:.1%} visible change")
            prev = shot
    elif mode == "lamp":
        facts = [(int(a), int(b), int(c)) for a, b, c in re.findall(r"TOUR facts: .*?health (\d+)/(\d+), mana (\d+)", log)]
        assert len(facts) == 6 and len(images) == 6, facts
        full, half, low, tonic, ward, dodge = facts
        assert full[0] == full[1] and full[0] > half[0] > low[0] > 0
        assert low[0] < low[1] * .3 and tonic[0] > low[0] and ward[2] < tonic[2]
        print("  Health, capacity and gauge", facts)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("label")
    parser.add_argument("mode", choices=("frames", "lamp", "quality", "auto", "laptop", "controller", "water-old", "water", "guard"))
    parser.add_argument("--size", default="1920x1080")
    args = parser.parse_args()
    verify(args.label, tuple(map(int, args.size.split("x"))), args.mode)
