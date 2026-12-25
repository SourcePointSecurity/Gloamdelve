"""Contact sheets of the Salt Stair and the Rootwell, and a check of what was exported. Runs in ordinary Python:
python Tools\\blender\\art4b_lands_sheet.py <folder with the pictures of art4b_lands.py --shots>"""
import glob
import json
import os
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LANDS, SHEETS = os.path.join(ROOT, "Art", "Export5", "Lands"), os.path.join(ROOT, "Docs", "ArtSheets")
KINDS = "Floor Floor2 FloorAlt FloorPath Wall Wall2 WallAlt WallLow Pillar Light Big Tall Low Clutter Breakable".split()
SHEET = {
    "salt_kit": ["SM_Salt_" + k for k in KINDS],
    "root_kit": ["SM_Root_" + k for k in KINDS],
    "salt_rooms": ["SM_Salt_Landmark", "SM_ShipRibs", "SM_SaltMill", "SM_SaltMillSails", "SM_SaltPans", "SM_DigRig", "SM_HazardCrust", "SM_HazardCrustSunk", "SM_HazardBoom", "SM_HazardBoomArm"],
    "root_rooms": ["SM_Root_Landmark", "SM_RootDoor", "SM_RootDoorHalf", "SM_RootStair", "SM_WellMouth", "SM_SapPress", "SM_HazardSnare", "SM_HazardSnareShut", "SM_HazardTap", "SM_HazardTapRoot"],
    "salt_props": ["SM_Salt_" + k for k in "Anchor Sledge Blocks Cone WindVane WindVaneHead Cask Tools Figurehead Tent FishBones Dinghy DigMound".split()],
    "root_props": ["SM_Root_" + k for k in "Bucket BudShut BudOpen Shelf Ladder HangLamp Cocoon Pump Stake Barrow Curtain Stump".split()],
}


def sheets(shots, facts):
    font, small = ImageFont.truetype("arialbd.ttf", 15), ImageFont.truetype("arial.ttf", 13)
    for sheet, names in SHEET.items():
        w, h, cols = 364, 301, 2
        rows = -(-len(names) // cols)
        page = Image.new("RGB", (cols * 3 * w, rows * (h + 22) + 22), (28, 34, 38))
        pen = ImageDraw.Draw(page)
        pen.text((8, 3), f"art4b_lands {sheet}: rich from the front, rich from the game's camera, light version", fill=(235, 225, 200), font=font)
        for i, n in enumerate(names):
            x, y = (i % cols) * 3 * w, 22 + (i // cols) * (h + 22)
            rich, light = facts.get(n + "_HD"), facts.get(n)
            pen.text((x + 8, y + 3), n, fill=(255, 255, 255), font=font)
            if rich and light:
                pen.text((x + 250, y + 4), f"{' x '.join('%g' % round(v) for v in light['size'])} cm;  {rich['tris']:,} / {light['tris']:,} triangles", fill=(190, 200, 205), font=small)
            for j, kind in enumerate(("front", "game", "light")):
                path = os.path.join(shots, f"{n}_{kind}.png")
                if os.path.exists(path):
                    page.paste(Image.open(path).convert("RGB").resize((w, h), Image.LANCZOS), (x + j * w, y + 22))
        page.save(os.path.join(SHEETS, f"art4b_lands_{sheet}.jpg"), quality=86)
        print("sheet", sheet, page.size)
    for path in glob.glob(os.path.join(shots, "scene_*.png")):
        Image.open(path).convert("RGB").save(os.path.join(SHEETS, "art4b_lands_" + os.path.basename(path)[:-4] + ".jpg"), quality=90)
        print("scene", os.path.basename(path))


def check(facts):
    bad = []
    for name, f in sorted(facts.items()):
        if not os.path.exists(os.path.join(LANDS, name + ".fbx")):
            bad.append(name + ": no file")
        water = name.endswith("_Water")
        if name.endswith("_HD"):
            if set(f["slots"]) & {"Glow", "Veil", "Water"}:
                bad.append(name + ": see-through slot in a rich mesh")
            if name[:-3] not in facts:
                bad.append(name + ": no light version")
        elif not water:
            if f["tris"] > 8000:
                bad.append(f"{name}: {f['tris']} triangles")
            if name + "_HD" not in facts:
                bad.append(name + ": no rich version")
            for p in f.get("pictures", ["?"]):
                if not os.path.exists(os.path.join(LANDS, "Textures", p + ".png")):
                    bad.append(f"{name}: no picture {p}")
    for names in SHEET.values():
        bad += [n + ": not made" for n in names if n not in facts]
    lone = {os.path.basename(p)[:-4] for p in glob.glob(os.path.join(LANDS, "*.fbx"))} - set(facts)
    bad += [n + ": file without a row" for n in lone]
    print(len(facts), "meshes;", "no problems" if not bad else "\n".join(bad))


if __name__ == "__main__":
    with open(os.path.join(LANDS, "manifest_lands.json"), encoding="utf-8") as f:
        facts_ = json.load(f)
    check(facts_)
    if len(sys.argv) > 1:
        sheets(sys.argv[1], facts_)
