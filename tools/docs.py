#!/usr/bin/env python3
"""Build the README picture sheets from the host screenshots and the art.

usage: docs.py PPMDIR   (run `make docs`; needs `make screenshots` output)
"""
import pathlib, sys
from PIL import Image, ImageDraw, ImageFont

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "data"))
from species import SPECIES, HABITATS, HABITAT_NAMES  # noqa: E402

PPM = pathlib.Path(sys.argv[1])
SHOTS = ROOT / "docs/screenshots"
OUT = ROOT / "docs"
BG, GOLD, TEXT = (16, 40, 62), (255, 224, 112), (220, 235, 245)


def font(size):
    try:
        return ImageFont.load_default(size=size)
    except TypeError:          # Pillow < 10.1
        return ImageFont.load_default()


def sheet(images, captions, cols, out, scale=1, pad=12, cap=28):
    w = max(i.width for i in images) * scale
    h = max(i.height for i in images) * scale
    rows = (len(images) + cols - 1) // cols
    s = Image.new("RGB", (pad + cols * (w + pad), pad + rows * (h + cap + pad)), BG)
    d = ImageDraw.Draw(s)
    f = font(16)
    for k, (im, c) in enumerate(zip(images, captions)):
        x = pad + (k % cols) * (w + pad)
        y = pad + (k // cols) * (h + cap + pad)
        s.paste(im.resize((im.width * scale, im.height * scale), Image.NEAREST), (x, y))
        d.text((x + 2, y + h + 6), c, fill=GOLD, font=f)
    s.save(out)


def shot(name):
    return Image.open(SHOTS / f"{name}.png").convert("RGB")


# locations
sheet([Image.open(ROOT / f"art/scene_{h}.png").convert("RGB") for h in HABITATS],
      [f"{n} ({sum(1 for s in SPECIES if s['habitat'] == h)} fish)" for h, n in zip(HABITATS, HABITAT_NAMES)],
      3, OUT / "scenes.png")
# rods, cropped to the rod and reel
rods = ["Bamboo", "Fiberglass", "Graphite", "Carbon", "Legend"]
sheet([Image.open(PPM / f"rod-{t}.ppm").convert("RGB").crop((0, 80, 160, 320)) for t in range(5)],
      [f"{n} Rod" for n in rods], 5, OUT / "rods.png", scale=2)
# a round of fishing, start to finish
sheet([shot(n) for n in ("03-aim", "04-nibble", "05-bite", "06-reel", "07-pullup", "09-caught")],
      ["1. Aim near a shadow", "2. Nibbles: wait...", "3. Bite! Press Centre", "4. Reel with the wheel",
       "5. Pull-up reveal", "6. Catch card"], 3, OUT / "gameplay.png")
# menus
sheet([shot(n) for n in ("01-title", "14-travel-unlocked", "10-pause", "11-fishpedia", "12-fishpedia-unknown", "13-shop")],
      ["Title", "Travel", "Pause menu", "Fishpedia", "Fishpedia: not caught yet", "Tackle shop"], 3, OUT / "menus.png")
# the three locations in play
sheet([shot(n) for n in ("03-aim", "15-river", "16-sea")],
      ["Sunset Lake", "Pine River", "Coral Bay (shark fin)"], 3, OUT / "locations.png")
# quick-time events during the fight
sheet([shot(n) for n in ("06a-jump", "06b-run", "06c-sprint", "06d-tug", "06e-perfect", "06-reel")],
      ["JUMP! Press Centre as the rings meet", "RUNNING! Stop reeling, give line", "REEL! Spin as fast as you can",
       "TUG OF WAR! Press Centre again and again", "Result banner", "Between events: the catch bar"], 3, OUT / "challenges.png")
