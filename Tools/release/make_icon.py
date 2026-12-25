"""Draws the game's lantern (the emblem of FGloamGui::Lantern in Ui/GloamWidgets.cpp) as the icon of the program and as the picture that stands
while it starts. Only needed again when the emblem changes; both results are kept with the source.

  python Tools/release/make_icon.py            writes Build/Windows/Application.ico and Content/Splash/Splash.bmp, and a sheet to look at
"""
import io, math, struct, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[2]
SIZES = (16, 20, 24, 32, 40, 48, 64, 96, 128, 256)


def tone(r, g, b):                                                  # the game's colors are linear
    return tuple(round(255 * (12.92 * c if c <= 0.0031308 else 1.055 * c ** (1 / 2.4) - 0.055)) for c in (r, g, b))


AMBER, BRASS, NIGHT, PLATE = tone(1.0, 0.58, 0.22), tone(0.55, 0.38, 0.14), tone(0.006, 0.008, 0.010), tone(0.020, 0.030, 0.034)


def lantern(size, middle, tall, simple=False, big=8):
    """The emblem on glass, drawn eight times too large. simple: for the smallest sizes, without the teeth and the fine lines."""
    many = max(1, min(big, 4096 // max(size)))
    w, h = size[0] * many, size[1] * many
    x, y, u = middle[0] * many, middle[1] * many, tall * many / 10.0
    at = lambda px, py: (x + px * u, y + py * u)
    glow = Image.new("RGBA", (w, h), AMBER + (0,))
    shine = Image.new("L", (w, h), 0)
    ImageDraw.Draw(shine).ellipse([*at(-4.2, -3.2), *at(4.2, 5.2)], fill=95)
    glow.putalpha(shine.filter(ImageFilter.GaussianBlur(u * 1.5)))
    top = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(top)
    glass = [at(-1.6, -1.4), at(1.6, -1.4), at(2.3, 1.2), at(1.7, 3.4), at(-1.7, 3.4), at(-2.3, 1.2)]
    d.polygon(glass, fill=tuple(round(a * 0.42 + n * 0.58) for a, n in zip(AMBER, NIGHT)) + (255,))
    flame = [(0, -0.9), (0.95, 1.3), (0, 2.8), (-0.95, 1.3)] if simple else [(0, -0.5), (0.7, 1.3), (0, 2.5), (-0.7, 1.3)]
    if not simple: d.line([at(0, -1.4), at(0, 3.4)], fill=BRASS + (140,), width=max(1, round(u * 0.12)))
    d.polygon([at(*p) for p in flame], fill=(255, 226, 170, 255) if simple else AMBER + (255,))
    if not simple: d.polygon([at(0, 0.5), at(0.36, 1.4), at(0, 2.1), at(-0.36, 1.4)], fill=(255, 232, 190, 255))
    d.line(glass + [glass[0], glass[1]], fill=BRASS + (255,), width=round(u * (0.42 if simple else 0.24)), joint="curve")
    d.polygon([at(-0.8, -2.8), at(0.8, -2.8), at(2.1, -1.4), at(-2.1, -1.4)], fill=BRASS + (255,))
    d.rectangle([*at(-2.0, 3.4), *at(2.0, 4.2)], fill=BRASS + (255,))
    ring = 0.95
    thick = 0.5 if simple else 0.26
    d.ellipse([*at(-ring - thick / 2, -3.7 - ring - thick / 2), *at(ring + thick / 2, -3.7 + ring + thick / 2)], outline=BRASS + (255,), width=round(u * thick))
    if not simple:
        for i in range(8):
            a = math.radians(i * 45)
            d.line([at(ring * math.cos(a), -3.7 + ring * math.sin(a)), at(1.38 * math.cos(a), -3.7 + 1.38 * math.sin(a))], fill=BRASS + (255,), width=round(u * 0.32))
    return Image.alpha_composite(glow, top).resize(size, Image.LANCZOS)


def plate(size, cut):
    """A dark plate with two corners cut, as in the menus."""
    big = 8
    n, c = size * big, cut * big
    e = max(big, round(n / 48))
    out = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(out)
    d.polygon([(c, 0), (n - 1, 0), (n - 1, n - 1 - c), (n - 1 - c, n - 1), (0, n - 1), (0, c)], fill=BRASS + (255,))
    k = round(c + e * 0.42)
    d.polygon([(k, e), (n - 1 - e, e), (n - 1 - e, n - 1 - k), (n - 1 - k, n - 1 - e), (e, n - 1 - e), (e, k)], fill=PLATE + (255,))
    return out.resize((size, size), Image.LANCZOS)


def icon(size):
    small = size <= 32
    face = plate(size, size * 0.16)
    # The emblem reaches from -5.1 to 4.2, so its middle lies a little above.
    return Image.alpha_composite(face, lantern((size, size), (size / 2, size * (0.545 if small else 0.54)), size * (0.93 if small else 0.84), small))


def write_ico(path, pictures):
    """Small ones as plain bitmaps, which every program can read, 256 as PNG, as Windows wants it."""
    blocks = []
    for p in pictures:
        n = p.width
        if n >= 256:
            b = io.BytesIO(); p.save(b, "PNG", optimize=True); blocks.append(b.getvalue()); continue
        rows = b"".join(p.crop((0, y, n, y + 1)).tobytes("raw", "BGRA") for y in range(n - 1, -1, -1))
        mask = bytearray()
        for y in range(n - 1, -1, -1):
            row = bytearray(((n + 31) // 32) * 4)
            for x in range(n):
                if p.getpixel((x, y))[3] < 128: row[x // 8] |= 0x80 >> (x % 8)
            mask += row
        blocks.append(struct.pack("<IiiHHIIiiII", 40, n, n * 2, 1, 32, 0, len(rows) + len(mask), 0, 0, 0, 0) + rows + bytes(mask))
    at = 6 + 16 * len(blocks)
    head = struct.pack("<HHH", 0, 1, len(blocks))
    for p, b in zip(pictures, blocks):
        head += struct.pack("<BBBBHHII", p.width % 256, p.width % 256, 0, 0, 1, 32, len(b), at); at += len(b)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(head + b"".join(blocks))


def splash():
    w, h = 800, 450
    out = Image.new("RGBA", (w, h), NIGHT + (255,))
    d = ImageDraw.Draw(out)
    for y in range(h):
        k = y / h
        d.line([(0, y), (w, y)], fill=tuple(round(a + (b - a) * k) for a, b in zip(tone(0.004, 0.006, 0.008), tone(0.017, 0.022, 0.025))) + (255,))
    out = Image.alpha_composite(out, lantern((w, h), (w / 2, 178), 215))
    d = ImageDraw.Draw(out)
    font = next((ImageFont.truetype(str(f), 44) for f in (Path("C:/Program Files/Epic Games/UE_5.9/Engine/Content/Slate/Fonts/Roboto-Bold.ttf"), Path("C:/Windows/Fonts/arialbd.ttf")) if f.exists()), None)
    word, gap = "GLOAMDELVE", 9
    wide = sum(d.textlength(c, font=font) for c in word) + gap * (len(word) - 1)
    x = (w - wide) / 2
    for c in word: d.text((x, 330), c, font=font, fill=AMBER); x += d.textlength(c, font=font) + gap
    d.rectangle([w / 2 - 150, 398, w / 2 + 150, 399], fill=BRASS)
    d.rectangle([0, 0, w - 1, h - 1], outline=BRASS)
    return out.convert("RGB")


def main():
    pictures = [icon(n) for n in SIZES]
    write_ico(ROOT / "Build/Windows/Application.ico", pictures)
    start = splash()
    (ROOT / "Content/Splash").mkdir(parents=True, exist_ok=True)
    start.save(ROOT / "Content/Splash/Splash.bmp")
    if len(sys.argv) > 1:
        sheet = Image.new("RGB", (1400, 760), (128, 128, 128))
        x = 10
        for p in pictures: sheet.paste(p, (x, 10), p); x += p.width + 14
        x = 10
        for p in pictures[:4]: q = p.resize((p.width * 6, p.width * 6), Image.NEAREST); sheet.paste(q, (x, 290), q); x += q.width + 14
        sheet.paste(start.resize((640, 360)), (750, 290))
        sheet.save(sys.argv[1])
    print("icon with", ", ".join(map(str, SIZES)), "and splash written")


main()
