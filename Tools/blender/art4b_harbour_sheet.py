"""Puts pictures of the harbour together to contact sheets (plain Python with PIL, no Blender).
python art4b_harbour_sheet.py <folder with pictures> ; writes Docs/ArtSheets/art4b_harbour*.jpg"""
import os
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SHEETS = os.path.join(ROOT, "Docs", "ArtSheets")
try:
    FONT = ImageFont.truetype("C:/Windows/Fonts/georgia.ttf", 17)
except OSError:
    FONT = ImageFont.load_default()


def sheet(name, cells, cols, size):
    """cells: (file, words). Pictures that are missing leave a gap that says so."""
    w, h = size
    rows = -(-len(cells) // cols)
    out = Image.new("RGB", (cols * (w + 6) + 6, rows * (h + 30) + 6), (18, 24, 30))
    d = ImageDraw.Draw(out)
    for i, (path, words) in enumerate(cells):
        x, y = 6 + (i % cols) * (w + 6), 6 + (i // cols) * (h + 30)
        if os.path.exists(path):
            im = Image.open(path).convert("RGB")
            k = max(w / im.width, h / im.height)
            im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
            a, b = (im.width - w) // 2, (im.height - h) // 2
            out.paste(im.crop((a, b, a + w, b + h)), (x, y))
        else:
            d.text((x + 20, y + 20), "no picture", font=FONT, fill=(150, 120, 90))
        d.text((x + 4, y + h + 5), words, font=FONT, fill=(222, 208, 180))
    os.makedirs(SHEETS, exist_ok=True)
    out.save(os.path.join(SHEETS, name + ".jpg"), quality=88)
    print(name, out.size)


def main(folder):
    f = lambda n: os.path.join(folder, n + ".png")
    places = ("garden", "kennel", "dock", "museum")
    sheet("art4b_harbour", [(f(f"scene_{p}{n}_0"), f"{p.capitalize()} {n}") for p in places for n in (1, 2, 3)], 3, (640, 500))
    sheet("art4b_harbour_light", [(f(f"scene_{p}{n}_light_0"), f"{p.capitalize()} {n}, light version") for p in places for n in (1, 3)], 2, (640, 500))
    sheet("art4b_harbour_things", [(f(n), w) for n, w in (
        ("scene_cases1_0", "Six cases with what the bosses left"), ("scene_calling1_0", "Calling ring with four signs"), ("scene_chart1_0", "Chart table and sheet"),
        ("Noticeboard_HD_0", "Noticeboard"), ("AirBell_HD_0", "Air bell"), ("GullRoost_HD_0", "Gull roost"),
        ("scene_plants1_0", "Pots and plants"), ("scene_life1_0", "Small life"), ("Pot_Hanging_HD_0", "Hanging pot"))], 3, (640, 500))
    names = [n + "_HD_0" for n in ("Sign_Wizard", "Sign_Bellwarden", "Sign_Harrier", "Sign_Wickblade", "Sign_Clockwright", "Token_MeridianEye", "Token_BloomHeart", "Token_LampwrightsKey",
                                   "Token_NacrePearl", "Token_EbbsBaton", "Token_OrphanValve", "Life_Gull", "Life_Kittens", "Life_Crab", "Life_Snail", "Life_Bucket", "Life_Moth", "Museum3_Stand", "Dock3_Lens", "Dock2_Arm")]
    sheet("art4b_harbour_small", [(f(n), n[:-5].replace("_", " ")) for n in names], 5, (400, 330))


main(sys.argv[1])
