#!/usr/bin/env python3
"""Paint pixel-art fish sprites from the `look` parameters in data/species.py.

usage: fishart.py OUTDIR [--force] [--sheet sheet.png]

Every sprite faces left, has a transparent background and a dark outline.
Existing PNGs are kept unless --force is given, so hand-edited sprites
survive regeneration.
"""
import math, pathlib, random, sys
from PIL import Image

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent / "data"))
from species import SPECIES  # noqa: E402


def rgb(h):
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def mix(a, b, t):
    return tuple(round(a[i] + (b[i] - a[i]) * t) for i in range(3))


def paint(look, seed):
    rnd = random.Random(seed)
    L, H = look["length"], look["height"]
    W, CH = L + 6, H + 10
    cy = CH // 2 + 1
    body_len = round(L * 0.78)
    tail_len = L - body_len
    x0 = 2
    hmax = H / 2
    top, mid, belly = rgb(look["top"]), rgb(look["mid"]), rgb(look["belly"])
    fin, pat = rgb(look["fin"]), rgb(look["pattern_color"])
    outline = mix(top, (16, 22, 30), 0.72)
    hump = look.get("hump", 0.0)
    px = {}          # (x,y) -> colour
    region = {}      # (x,y) -> 'body' | 'fin'

    def profile(t):
        if look.get("long_snout"):
            front = 0.22 + 0.78 * min(1, t / 0.45) ** 0.8
        else:
            front = 0.36 + 0.64 * math.sqrt(max(0.0, 1 - (1 - min(1, t / 0.4)) ** 2))
        if t < 0.4 or (look.get("long_snout") and t < 0.45):
            return front
        k = (t - 0.4) / 0.6
        return 0.34 + 0.66 * math.cos(k * math.pi / 2) ** 1.3

    def half(t, upper):
        h = hmax * profile(t)
        if upper:
            h *= 1 + hump * math.exp(-((t - 0.38) / 0.18) ** 2)
            if look.get("flat_head") and t < 0.3:
                h *= 0.82 + 0.18 * t / 0.3
        return h

    # ---- fins (drawn first, body paints over) ----
    def put_fin(x, y, c=None):
        if 0 <= x < W and 0 <= y < CH:
            shade = c or (mix(fin, outline, 0.22) if (x % 2) else fin)
            px[(x, y)] = shade
            region[(x, y)] = "fin"

    d0, d1 = (0.58, 0.8) if look.get("dorsal_back") else (0.3, 0.68)
    for x in range(x0 + round(d0 * body_len), x0 + round(d1 * body_len) + 1):
        t = (x - x0) / body_len
        k = (t - d0) / (d1 - d0)
        fh = hmax * 0.42 * math.sin(math.pi * min(1, k * 0.85 + 0.15)) ** 0.8 + 0.5
        if look.get("spiny") and k < 0.5:
            fh += 1 if x % 2 == 0 else -0.5
        base = cy - half(t, True)
        for y in range(math.floor(base - fh), math.ceil(base) + 1):
            put_fin(x, y)
    # anal + pelvic
    for (a, b, s) in ((0.62, 0.76, 0.35), (0.3, 0.38, 0.3)):
        for x in range(x0 + round(a * body_len), x0 + round(b * body_len) + 1):
            t = (x - x0) / body_len
            k = (t - a) / (b - a)
            fh = hmax * s * (k / 0.75 if k < 0.75 else (1 - k) / 0.25 * 0.6) + 0.5
            base = cy + half(t, False) - 0.5
            for y in range(math.floor(base), math.ceil(base + fh) + 1):
                put_fin(x, y)
    # tail
    tx = x0 + body_len - 1
    ped = hmax * 0.34
    kind = look.get("tail", "fork")
    tlen = tail_len + (3 if kind == "flowing" else 0)
    for dx in range(0, tlen + 1):
        k = dx / max(1, tlen)
        if kind == "round":
            spread = ped + (hmax * 1.0 - ped) * math.sin(min(1, k * 1.25) * math.pi / 2) - max(0, k - 0.75) * hmax * 2.4
        elif kind == "flowing":
            spread = ped + hmax * 1.05 * math.sin(k * math.pi * 0.85)
        else:
            spread = ped + (hmax * 1.05 - ped) * k
        for y in range(math.floor(cy - spread), math.ceil(cy + spread) + 1):
            dy = abs(y - cy)
            if kind == "fork" and k > 0.45 and dy < (k - 0.45) * spread * 1.6:
                continue
            if kind == "flowing":
                wave = math.sin(dx * 0.9 + (y - cy) * 0.5)
                if k > 0.6 and dy < (k - 0.6) * spread * 1.3 + wave * 0.6:
                    continue
            ray = mix(fin, outline, 0.12 if kind == "flowing" else 0.25) if (y - cy) % 3 == 0 else fin
            put_fin(tx + dx, y, ray)

    # ---- body ----
    for x in range(x0, x0 + body_len):
        t = (x - x0 + 0.5) / body_len
        up, dn = half(t, True), half(t, False)
        for y in range(math.floor(cy - up), math.ceil(cy + dn) + 1):
            dyc = y - cy + 0.5
            if dyc < -up or dyc > dn:
                continue
            v = dyc / (up if dyc < 0 else dn)  # -1 top .. +1 belly
            if v < -0.35:
                c = top
            elif v < 0.3:
                c = mid
            else:
                c = belly
            # checker dither at band edges
            if -0.5 < v < -0.25 and (x + y) % 2:
                c = mix(top, mid, 0.5)
            if 0.18 < v < 0.4 and (x + y) % 2:
                c = mix(mid, belly, 0.5)
            px[(x, y)] = c
            region[(x, y)] = ("body", t, v)

    def body_at(x, y):
        r = region.get((x, y))
        return r if isinstance(r, tuple) else None

    # ---- patterns ----
    p = look.get("pattern")
    for (x, y), r in list(region.items()):
        if not isinstance(r, tuple):
            continue
        _, t, v = r
        if p == "bars":
            for bt in (0.32, 0.45, 0.58, 0.71):
                if abs(t - bt) < 0.045 and v < 0.35:
                    px[(x, y)] = mix(px[(x, y)], pat, 0.75)
        elif p == "spots" and v < 0.3 and t > 0.18 and rnd.random() < 0.22:
            px[(x, y)] = mix(px[(x, y)], pat, 0.8)
        elif p == "stripe" and t > 0.2 and abs(v - 0.02 + 0.12 * math.sin(t * 22)) < 0.2:
            px[(x, y)] = mix(px[(x, y)], pat, 0.85)
        elif p == "rainbow":
            if t > 0.15 and -0.12 < v < 0.25:
                px[(x, y)] = mix(px[(x, y)], pat, 0.7)
            if t > 0.25 and v < 0.05 and rnd.random() < 0.12:
                px[(x, y)] = rgb(look["spots"])
        elif p == "specks" and t > 0.25 and v < 0.25 and rnd.random() < 0.08:
            px[(x, y)] = pat
        elif p == "chain" and t > 0.2 and -0.6 < v < 0.35 and (x // 2 + (y // 2) * 2) % 3 == 0 and rnd.random() < 0.8:
            px[(x, y)] = mix(px[(x, y)], pat, 0.8)
        elif p == "scales" and t > 0.22 and v < 0.35 and (x + 2 * y) % 4 == 0:
            px[(x, y)] = mix(px[(x, y)], pat, 0.6)
        elif p == "koi" and t > 0.12:
            n = math.sin(t * 13 + 1.3) + math.sin(v * 4 + t * 7)
            if n > 0.9:
                px[(x, y)] = mix(pat, (255, 240, 220), 0.3)
            elif n < -1.2 and v < 0:
                px[(x, y)] = (232, 96, 40)
    # tail spots for trout
    if p == "rainbow":
        for (x, y), r in region.items():
            if r == "fin" and x > tx and rnd.random() < 0.18:
                px[(x, y)] = rgb(look["spots"])

    # highlight stripe along the back, darker belly rim
    for (x, y), r in list(region.items()):
        if isinstance(r, tuple):
            _, t, v = r
            if 0.15 < t < 0.7 and -0.62 < v < -0.45:
                px[(x, y)] = mix(px[(x, y)], (255, 255, 240), 0.28)
            if v > 0.8:
                px[(x, y)] = mix(px[(x, y)], outline, 0.2)

    # gill line
    gx = x0 + round(body_len * (0.24 if not look.get("long_snout") else 0.3))
    for y in range(CH):
        r = body_at(gx, y)
        if r and -0.7 < r[2] < 0.75:
            xx = gx + (1 if abs(r[2]) > 0.45 else 0)
            if body_at(xx, y):
                px[(xx, y)] = mix(px[(xx, y)], outline, 0.55)
    if look.get("gill_spot"):
        for (dx, dy) in ((1, -1), (2, -1), (1, 0), (2, 0)):
            if body_at(gx + dx, cy + dy):
                px[(gx + dx, cy + dy)] = rgb(look["gill_spot"])
    # pectoral fin
    for (dx, dy) in ((2, 1), (3, 1), (4, 2), (3, 2), (5, 2)):
        if body_at(gx + dx, cy + dy):
            px[(gx + dx, cy + dy)] = mix(fin, outline, 0.15)
    # eye
    ex = x0 + max(2, round(body_len * (0.1 if not look.get("long_snout") else 0.13)))
    ey = cy - max(1, round(hmax * 0.3))
    big = H >= 12
    for (dx, dy) in ((0, 0), (1, 0), (0, 1), (1, 1)) if big else ((0, 0), (1, 0)):
        px[(ex + dx, ey + dy)] = (18, 20, 26)
    px[(ex, ey)] = (250, 250, 245)
    # mouth
    my = cy + (1 if not look.get("big_mouth") else 0)
    mlen = 4 if look.get("big_mouth") else (3 if look.get("long_snout") else 1)
    for dx in range(mlen):
        if body_at(x0 + dx, my):
            px[(x0 + dx, my)] = mix(outline, mid, 0.2)
    # barbels
    if look.get("barbels"):
        n = 6 if look.get("long_barbels") else 3
        for i in range(n):
            bx, by = x0 - 1 - i // 2, my + 1 + i // 2
            if (bx, by) not in px:
                px[(bx, by)] = outline
        if look.get("long_barbels"):
            for i in range(5):
                bx, by = x0 + 1 - i, cy - 2 - i // 3
                if (bx, by) not in px:
                    px[(bx, by)] = outline
    # shine
    if look.get("shiny"):
        for (dx, dy) in ((round(body_len * 0.35), -round(hmax * 0.5)), (round(body_len * 0.55), -round(hmax * 0.2))):
            px[(x0 + dx, cy + dy)] = (255, 255, 255)

    # ---- outline ----
    filled = set(px)
    out = {}
    for (x, y) in filled:
        for (dx, dy) in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            q = (x + dx, y + dy)
            if q not in filled:
                out[q] = outline
    px.update(out)
    xs = [x for x, _ in px]; ys = [y for _, y in px]
    minx, miny = min(xs), min(ys)
    img = Image.new("RGBA", (max(xs) - minx + 1, max(ys) - miny + 1), (0, 0, 0, 0))
    for (x, y), c in px.items():
        img.putpixel((x - minx, y - miny), c + (255,))
    return img


def main():
    out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
    force = "--force" in sys.argv
    sheet = sys.argv[sys.argv.index("--sheet") + 1] if "--sheet" in sys.argv else None
    imgs = []
    for i, s in enumerate(SPECIES):
        path = out / f"{s['id']}.png"
        if force or not path.exists():
            paint(s["look"], 1000 + i).save(path)
        imgs.append((s["name"], Image.open(path).convert("RGBA")))
    if sheet:
        scale, cols = 4, 3
        cw = max(im.width for _, im in imgs) * scale + 24
        chh = max(im.height for _, im in imgs) * scale + 24
        rows = (len(imgs) + cols - 1) // cols
        sh = Image.new("RGBA", (cw * cols, chh * rows), (40, 92, 120, 255))
        for i, (_, im) in enumerate(imgs):
            big = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
            x = (i % cols) * cw + (cw - big.width) // 2
            y = (i // cols) * chh + (chh - big.height) // 2
            sh.alpha_composite(big, (x, y))
        sh.save(sheet)


if __name__ == "__main__":
    main()
