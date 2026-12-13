#!/usr/bin/env python3
"""App icons: a bass leaping over a bobber ripple. usage: icons.py OUTDIR"""
import pathlib, sys
from PIL import Image, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parent.parent
out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
fish = Image.open(ROOT / "art/fish/bass.png").convert("RGBA")


def fit(f, room):
    """whole pixels up when the sprite is small, a clean downsample when it is big"""
    if f.width <= room:
        k = max(1, room // f.width)
        return f.resize((f.width * k, f.height * k), Image.NEAREST)
    k = room / f.width
    return f.convert("RGBa").resize((room, max(1, round(f.height * k))), Image.LANCZOS).convert("RGBA")


def icon(n):
    s = 4
    big = Image.new("RGBA", (n * s, n * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    r = n * s // 5
    d.rounded_rectangle([0, 0, n * s - 1, n * s - 1], r, fill=(246, 166, 150, 255))
    for i in range(n * s // 2, n * s):
        t = (i - n * s / 2) / (n * s / 2)
        c = (int(52 - 30 * t), int(166 - 60 * t), int(222 - 60 * t), 255)
        d.line([(0, i), (n * s, i)], fill=c)
    mask = Image.new("L", big.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, n * s - 1, n * s - 1], r, fill=255)
    sky = Image.new("RGBA", big.size, (0, 0, 0, 0))
    ImageDraw.Draw(sky).ellipse([n * s * .3, n * s * .28, n * s * .7, n * s * .68], fill=(255, 228, 138, 255))
    big.alpha_composite(sky)
    big.putalpha(mask)
    big = big.resize((n, n), Image.LANCZOS)
    f = fit(fish.transpose(Image.Transpose.FLIP_LEFT_RIGHT), n - 8).rotate(18, expand=True, resample=Image.NEAREST)
    big.alpha_composite(f, ((n - f.width) // 2, max(0, (n - f.height) // 2 - n // 10)))
    return big


def pane(n):
    f = fit(fish.transpose(Image.Transpose.FLIP_LEFT_RIGHT), n - 8)
    im = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    white = Image.new("RGBA", f.size, (255, 255, 255, 255))
    white.putalpha(f.getchannel("A"))
    im.alpha_composite(white, ((n - f.width) // 2, (n - f.height) // 2))
    return im


icon(52).save(out / "icon.png")
icon(40).save(out / "icon-40.png")
pane(96).save(out / "pane.png")
