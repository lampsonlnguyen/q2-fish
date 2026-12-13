#!/usr/bin/env python3
"""Build a labelled reference sheet from source PNGs, never repaint sprites."""
from pathlib import Path
import sys
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "data"))
from species import SPECIES

def font(size):
    try:
        return ImageFont.truetype("DejaVuSans.ttf", size)
    except OSError:
        return ImageFont.load_default()

def main():
    paths = [ROOT / "art/fish" / (s["id"] + ".png") for s in SPECIES]
    images = []
    for path in paths:
        if not path.is_file():
            raise FileNotFoundError(path)
        with Image.open(path) as im:
            im = im.convert("RGBA")
            images.append(im.crop(im.getbbox() or (0, 0, im.width, im.height)))
    scale, cols = 2, 8
    label, title = font(16), font(30)
    cell_w = max(226, max(im.width for im in images) * scale + 24,
                 max(round(label.getlength(s["name"])) for s in SPECIES) + 20)
    cell_h = max(im.height for im in images) * scale + 62
    rows = (len(images) + cols - 1) // cols
    margin, header = 16, 72
    sheet = Image.new("RGBA", (cols * cell_w + 2 * margin, rows * cell_h + header + margin), "#10283e")
    d = ImageDraw.Draw(sheet)
    d.text((margin, 12), "Q2 FISHING  /  COMPLETE SPRITE CATALOGUE", font=title, fill="#ffe070")
    d.text((margin, 48), f"{len(images)} unique entries  |  source PNGs at 2x nearest-neighbor scale", font=label, fill="#dcebf5")
    for i, (im, sp) in enumerate(zip(images, SPECIES)):
        x = margin + (i % cols) * cell_w
        y = header + (i // cols) * cell_h
        d.rounded_rectangle((x+3, y+3, x+cell_w-4, y+cell_h-4), radius=7, fill="#285c78")
        big = im.resize((im.width * scale, im.height * scale), Image.Resampling.NEAREST)
        sheet.alpha_composite(big, (x+(cell_w-big.width)//2, y+(cell_h-42-big.height)//2))
        d.text((x+cell_w//2, y+cell_h-35), sp["name"], anchor="mt", font=label, fill="#ffffff")
        d.text((x+cell_w//2, y+cell_h-16), f"{i+1:03d} / {sp['id']}", anchor="mt", font=label, fill="#b9d9e8")
    out = ROOT / "docs/fish-sheet.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    sheet.convert("RGB").save(out, optimize=True)
    print(f"{len(images)} sprites -> {out}")

if __name__ == "__main__":
    main()
