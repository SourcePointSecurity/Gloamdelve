"""Puts pictures of the bosses together to contact sheets. Plain Python with Pillow, no Blender.
python Tools\\blender\\art4b_bosses_sheet.py <folder of pictures> <sheet.jpg> <columns> <cell width> name[=caption] ...
"""
import os
import sys

from PIL import Image, ImageDraw, ImageFont

folder, out, cols, width = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
cells = []
for item in sys.argv[5:]:
    name, _, caption = item.partition("=")
    path = os.path.join(folder, name + ".png")
    if not os.path.exists(path):
        print("missing", path)
        continue
    cells.append((Image.open(path).convert("RGB"), caption or name))
if not cells:
    sys.exit("no pictures")
high = max(int(im.height * width / im.width) for im, _ in cells)
font = ImageFont.truetype("C:/Windows/Fonts/segoeui.ttf", max(13, width // 28))
bar = max(20, width // 18)
rows = -(-len(cells) // cols)
sheet = Image.new("RGB", (cols * width, rows * (high + bar)), (18, 20, 24))
draw = ImageDraw.Draw(sheet)
for i, (im, caption) in enumerate(cells):
    x, y = i % cols * width, i // cols * (high + bar)
    s = min(width / im.width, high / im.height)
    small = im.resize((int(im.width * s), int(im.height * s)), Image.LANCZOS)
    sheet.paste(small, (x + (width - small.width) // 2, y + (high - small.height) // 2))
    draw.text((x + 8, y + high + 2), caption, fill=(220, 214, 200), font=font)
os.makedirs(os.path.dirname(out), exist_ok=True)
sheet.save(out, quality=90)
print(out, sheet.size, os.path.getsize(out) // 1024, "KB")
