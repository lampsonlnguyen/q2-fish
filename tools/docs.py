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
      [f"{n} ({sum(1 for s in SPECIES if s['habitat'] == h and not s['trash'])} fish)" for h, n in zip(HABITATS, HABITAT_NAMES)],
      3, OUT / "scenes.png")
# rods, cropped to the rod and reel
rods = ["Bamboo", "Fiberglass", "Graphite", "Carbon", "Legend"]
sheet([Image.open(PPM / f"rod-{t}.ppm").convert("RGB").crop((0, 80, 160, 320)) for t in range(5)],
      [f"{n} Rod" for n in rods], 5, OUT / "rods.png", scale=2)
reels = ["Old Reel", "Spin Reel", "Baitcaster", "Pro Reel", "Golden Reel"]
sheet([Image.open(PPM / f"reel-{t}.ppm").convert("RGB").crop((0, 190, 120, 320)) for t in range(5)],
      reels, 5, OUT / "reels.png", scale=3)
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
# lures, bait balls, tackle box
sheet([shot(n) for n in ("13b-shop-lures", "13c-shop-balls", "19-tackle-box", "19b-tackle-box-ball", "20-bait-ball", "13-shop")],
      ["Shop: lures", "Shop: bait balls and rod repair", "Tackle box: equip a lure", "Tackle box: throw a bait ball",
       "Bait ball in the water (timer in the top bar)", "Shop: gear"], 3, OUT / "items.png")
# the six legendaries
myth = sorted([s for s in SPECIES if s["legendary"]], key=lambda s: (s["rarity"] == 4, HABITATS.index(s["habitat"])))
sheet([shot("21-mythic-shadow"), shot("22-mythic-caught"), shot("22b-legendary-carp")], ["A legendary shadow glints", "Legendary catch", "The Magical Carp, anywhere"], 3, OUT / "mythic.png")
ims = []
for s in myth:
    im = Image.open(ROOT / f"art/fish/{s['id']}.png").convert("RGBA")
    ims.append(im.crop(im.getbbox()))
k2 = [max(1, min(2, 150 // max(i.width, i.height))) for i in ims]
cell_w = max(max(i.width * k for i, k in zip(ims, k2)) + 24, 230)
canvas = Image.new("RGB", (cell_w * 3, (max(i.height * k for i, k in zip(ims, k2)) + 60) * 2), BG)
d = ImageDraw.Draw(canvas)
row_h = canvas.height // 2
for k, (im, sp) in enumerate(zip(ims, myth)):
    big = im.resize((im.width * k2[k], im.height * k2[k]), Image.NEAREST)
    cx, cy = (k % 3) * cell_w, (k // 3) * row_h
    canvas.paste(big, (cx + (cell_w - big.width) // 2, cy + 12 + (row_h - 60 - big.height) // 2), big)
    where = "anywhere" if sp["id"] == "magicalcarp" else dict(zip(HABITATS, HABITAT_NAMES))[sp["habitat"]]
    d.text((cx + 12, cy + row_h - 46), sp["name"], fill=GOLD, font=font(16))
    d.text((cx + 12, cy + row_h - 26), f"{where}, {'*' * sp['rarity']}", fill=(200, 220, 235), font=font(14))
canvas.save(OUT / "mythic-fish.png")
# daily challenges
sheet([shot(n) for n in ("23-daily", "24-daily-done", "25-pause-daily")],
      ["Daily challenges", "A challenge done: reward paid at once", "Pause menu: open challenges counted"], 3, OUT / "daily.png")

# effects: a still from each
fx = sorted((ROOT / "docs/screenshots").glob("fx-*.png"))
sheet([Image.open(p) for p in fx], [p.stem[6:].replace("-", " ").capitalize() for p in fx], 4, OUT / "effects.png")
