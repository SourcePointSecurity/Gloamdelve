"""Run a capped, isolated Gloamdelve reaction-guide test or verify its own captures."""
import argparse
from pathlib import Path
import re
import sys

here = Path(__file__).resolve().parent
root = here.parent
sys.path.insert(0, str(root / "Tools"))


def verify(name):
    from PIL import Image, ImageChops, ImageStat
    from vigil_output import verify as frames

    log = (root / "Saved" / (name + ".log")).read_text(encoding="utf-8", errors="replace")
    folder = root / "Saved" / ("QA_" + name) / "Saved" / "Tour"
    frames(name, (1920, 1080), "frames")
    shots = re.findall(r"^shot (\w+)", (here / "tours/vigil_reactions.txt").read_text(), re.M)
    assert sorted(shots) == sorted(f.stem for f in folder.glob("*.png"))
    panels = [(int(s),int(p)) for s,p in re.findall(r"TOUR facts: floor \d+, .*?screen (\d+), paused (\d+)", log)]
    assert panels == [(8,1)] * 7 + [(4,1), (8,1), (8,1), (0,0)], panels
    stats = re.findall(r"TOUR stats \d+ points \d+ filings \d+ familiar \d+ vigor", log)
    assert len(stats) == len(panels) and len(set(stats)) == 1, stats
    for kind in ("loadout", "loot"):
        entries = re.findall(r"TOUR "+kind+r" [^\r\n]+",log)
        assert len(entries) == len(panels) and len(set(entries)) == 1, (kind,entries)
    def delta(a, b, crop):
        with Image.open(folder/(a+".png")) as ia, Image.open(folder/(b+".png")) as ib:
            return ImageStat.Stat(ImageChops.difference(ia.crop(crop).convert("RGB"), ib.crop(crop).convert("RGB")).convert("L")).mean[0]
    first = (113,307,453,952)
    middle = (507,307,1168,949)
    assert delta("react_00_pause","react_01_bar",first)>5
    assert delta("react_01_bar","react_02_reverse",first)>1
    assert delta("react_02_reverse","react_03_next",middle)>1
    lap = ["react_04_equipped"] + ["react_05_"+str(j) for j in range(1,10)]
    for a,b in zip(lap,lap[1:]+["react_06_wrap"]):
        assert delta(a,b,first)>1, (a,b)
    assert delta("react_04_equipped","react_06_wrap",first)<1
    assert delta("react_05_9","react_07_prev",first)<1
    # The animated frame around a focused option pulses with time. Inspect the three
    # button interiors instead and require only Satchel to have the gold selection.
    for box, selected in [((182,259,614,288),False),((180,318,643,348),True),((175,377,638,410),False)]:
        assert delta("react_00_pause","react_08_back",box) < 1.0
        for stamp in ("react_00_pause","react_08_back"):
            with Image.open(folder/(stamp+".png")) as page:
                red, _, blue = ImageStat.Stat(page.crop(box).convert("RGB")).mean
                assert (red - blue > 15 if selected else blue > red), (stamp, box, red, blue)
    assert delta("react_00_pause","react_10_desk",middle)>5
    print("PASS all ten first elements, reverse, next hit, pause return, satchel focus, keyboard, unchanged points and filings")


if __name__ == "__main__":
    verify(sys.argv[1])
