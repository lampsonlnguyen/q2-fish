#!/usr/bin/env python3
"""Paint the pixel-art fishing scenes (375x320) used behind gameplay.

usage: paint_scene.py OUTDIR

Each scene is a function below; the game blits the PNG once and animates
water, fish shadows, bobber, rod and HUD on top.  Scenes share layout
constants with src/fish.h (HORIZON and the castable water box).
"""
import math, pathlib, random, sys
from PIL import Image, ImageDraw

W, H = 375, 320
HORIZON = 156


def rgb(h):
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def mix(a, b, t):
    return tuple(round(a[i] + (b[i] - a[i]) * t) for i in range(3))


def ramp(stops, t):
    t = min(max(t, 0.0), 1.0) * (len(stops) - 1)
    i = min(int(t), len(stops) - 2)
    return mix(stops[i], stops[i + 1], t - i)


class Canvas:
    def __init__(self):
        self.im = Image.new("RGB", (W, H))
        self.px = self.im.load()
        self.d = ImageDraw.Draw(self.im)

    def put(self, x, y, c):
        if 0 <= x < W and 0 <= y < H:
            self.px[x, y] = c

    def get(self, x, y):
        return self.px[x, y]

    def rect(self, x, y, w, h, c):
        if w > 0 and h > 0:
            self.d.rectangle([x, y, x + w - 1, y + h - 1], fill=c)

    def ellipse(self, cx, cy, rx, ry, c):
        for y in range(math.floor(cy - ry), math.ceil(cy + ry) + 1):
            for x in range(math.floor(cx - rx), math.ceil(cx + rx) + 1):
                if ((x - cx + 0.5) / rx) ** 2 + ((y - cy + 0.5) / ry) ** 2 <= 1:
                    self.put(x, y, c)


def posterized_gradient(cv, y0, y1, stops, bands):
    """Banded vertical gradient with one checker-dithered row pair between bands."""
    n = y1 - y0
    for y in range(y0, y1):
        t = (y - y0) / max(1, n - 1)
        b = t * bands
        lo = math.floor(b)
        frac = b - lo
        c0 = ramp(stops, lo / bands)
        c1 = ramp(stops, min(1, (lo + 1) / bands))
        for x in range(W):
            c = c1 if frac > 0.82 and (x + y) % 2 == 0 else c0
            cv.put(x, y, c)


def cloud(cv, x, y, w, lit, shade):
    rnd = random.Random(x * 7 + y)
    puffs = []
    cx = x
    while cx < x + w:
        r = rnd.randint(5, 9)
        puffs.append((cx + r, y - rnd.randint(0, 4), r))
        cx += r + rnd.randint(1, 5)
    for (px_, py, r) in puffs:
        cv.ellipse(px_, py + 2, r + 1, r * 0.6 + 1, shade)
    for (px_, py, r) in puffs:
        cv.ellipse(px_, py, r, r * 0.6, lit)
    cv.rect(x + 4, y + 2, w, 4, shade)


def mountains(cv, base, amp, freq, seed, color, cap=None, x_phase=0.0):
    rnd = random.Random(seed)
    phases = [rnd.random() * 6.28 for _ in range(3)]
    for x in range(W):
        u = x / W + x_phase
        h = amp * (0.55 + 0.25 * math.sin(u * freq * 6.28 + phases[0])
                   + 0.15 * math.sin(u * freq * 15.1 + phases[1])
                   + 0.06 * math.sin(u * freq * 33.0 + phases[2]))
        top = round(base - h)
        for y in range(top, HORIZON):
            c = color
            if cap and y < top + 2:
                c = cap
            cv.put(x, y, c)


def treeline(cv, y_base, seed, dark, mid, light):
    rnd = random.Random(seed)
    x = -4
    while x < W + 4:
        kind = rnd.random()
        h = rnd.randint(7, 15)
        if kind < 0.55:  # conifer
            for j in range(h):
                half = max(0, round((j / h) * (h * 0.38)))
                for i in range(-half, half + 1):
                    c = light if i < 0 and j % 3 == 0 else (dark if i > half // 2 else mid)
                    cv.put(x + i, y_base - h + j, c)
            x += rnd.randint(4, 7)
        else:  # round tree
            r = h * 0.45
            cv.ellipse(x, y_base - r, r + 0.5, r, dark)
            cv.ellipse(x - 1, y_base - r - 1, r - 0.5, r - 1, mid)
            cv.ellipse(x - 2, y_base - r - 2, r * 0.45, r * 0.4, light)
            x += rnd.randint(5, 9)
    cv.rect(0, y_base, W, HORIZON - y_base, dark)


def water(cv, top_stops, deep_stops):
    for y in range(HORIZON, H):
        t = (y - HORIZON) / (H - HORIZON)
        c = ramp(deep_stops, t)
        for x in range(W):
            cv.put(x, y, c)
    # sky reflection band near the horizon
    for y in range(HORIZON, HORIZON + 14):
        t = (y - HORIZON) / 14
        for x in range(W):
            if (x + y) % 2 == 0 or t < 0.45:
                cv.put(x, y, ramp(top_stops, t))


def reflection(cv, cx, y0, y1, colors):
    rnd = random.Random(5)
    for y in range(y0, y1, 2):
        t = (y - y0) / (y1 - y0)
        half = 10 + t * 26
        x = cx - half
        while x < cx + half:
            seg = rnd.randint(3, 9)
            if rnd.random() < 0.75 - t * 0.45:
                c = colors[0] if abs(x - cx) < half * 0.4 else colors[1]
                cv.rect(round(x), y, seg, 1, c)
            x += seg + rnd.randint(1, 4)


def streaks(cv, y0, y1, n, color, seed):
    rnd = random.Random(seed)
    for _ in range(n):
        y = rnd.randint(y0, y1)
        x = rnd.randint(0, W)
        cv.rect(x, y, rnd.randint(4, 14), 1, color)


def dock(cv):
    plank, plank_d, plank_l, edge = rgb("a8683f"), rgb("7a4528"), rgb("c98a55"), rgb("4a2818")
    post, post_d = rgb("8a5a36"), rgb("5a361f")
    # surface: trapezoid from the left edge into the lake
    top_y, bot_y = 214, 246
    for y in range(top_y, bot_y):
        t = (y - top_y) / (bot_y - top_y)
        right = round(96 + t * 30)
        for x in range(0, right):
            row = (y - top_y) // 5
            c = plank
            if (y - top_y) % 5 == 4:
                c = plank_d
            elif (y - top_y) % 5 == 0:
                c = plank_l
            if (x + row * 13) % 41 == 0:
                c = plank_d
            cv.put(x, y, c)
        cv.put(right, y, edge)
    cv.rect(0, bot_y, 128, 6, rgb("6a3b22"))
    cv.rect(0, bot_y + 6, 128, 1, edge)
    # posts
    for x in (14, 64, 112):
        cv.rect(x, bot_y - 3, 9, 34, post)
        cv.rect(x + 6, bot_y - 3, 3, 34, post_d)
        cv.ellipse(x + 4.5, bot_y - 3, 4.5, 2, plank_l)
        cv.rect(x, bot_y + 31, 9, 2, mix(post_d, rgb("1d6e9c"), 0.5))
        for k in range(4):  # reflection wiggle
            cv.rect(x + (k % 2), bot_y + 34 + k * 3, 8, 1, mix(post_d, rgb("1a6c9a"), 0.55))
    cv.rect(0, bot_y - 3, 9, 34, post)
    # bucket
    bx, by = 12, 196
    cv.rect(bx, by, 18, 20, rgb("b9c4cc"))
    cv.rect(bx + 12, by, 6, 20, rgb("8e9aa3"))
    cv.rect(bx - 1, by, 20, 3, rgb("dfe7ec"))
    cv.rect(bx + 3, by + 9, 12, 1, rgb("8e9aa3"))
    for i in range(10):
        cv.put(bx + 4 + i, by - 4 + abs(i - 5) // 2, rgb("6d7880"))
    # tackle box
    tx, ty = 38, 200
    cv.rect(tx, ty, 26, 16, rgb("d8403a"))
    cv.rect(tx + 18, ty, 8, 16, rgb("a52a2a"))
    cv.rect(tx, ty, 26, 3, rgb("f0716a"))
    cv.rect(tx, ty + 7, 26, 1, rgb("7a1e1e"))
    cv.rect(tx + 10, ty + 9, 6, 4, rgb("e8e8e8"))
    cv.rect(tx + 8, ty - 3, 10, 3, rgb("7a1e1e"))
    cv.rect(tx + 10, ty - 2, 6, 1, rgb("d8403a"))


def lily(cv, cx, cy, r, flower=False):
    pad, pad_d, pad_l = rgb("6cbf47"), rgb("3c8a35"), rgb("9ad85c")
    cv.ellipse(cx, cy + 1, r + 1, r * 0.42 + 1, pad_d)
    cv.ellipse(cx, cy, r, r * 0.42, pad)
    cv.ellipse(cx - r * 0.3, cy - r * 0.12, r * 0.35, r * 0.12, pad_l)
    # notch
    for i in range(round(r)):
        cv.put(round(cx + i * 0.7), round(cy + i * 0.12), mix(pad_d, rgb("1c7cb0"), 0.4))
    if flower:
        pink, pink_l, pink_d, gold = rgb("f48fc0"), rgb("ffd0e6"), rgb("c95a92"), rgb("ffd24a")
        fx, fy = cx - 2, cy - 6
        for (dx, dy, c) in ((-5, 2, pink_d), (5, 2, pink_d), (-3, -1, pink), (3, -1, pink),
                            (0, -4, pink_l), (-2, -4, pink_l), (2, -4, pink_l), (0, 1, pink)):
            cv.ellipse(fx + dx * 1.4, fy + dy * 1.4, 3.5, 4, c)
        cv.ellipse(fx, fy + 1, 2, 1.5, gold)


def cattails(cv, x0, side, seed):
    rnd = random.Random(seed)
    stalk, stalk_d = rgb("5aa13c"), rgb("3a7a2a")
    head, head_l = rgb("8a5228"), rgb("b0743a")
    for i in range(6):
        x = x0 + side * (i * 5 + rnd.randint(-2, 2))
        top = rnd.randint(118, 190)
        lean = side * rnd.uniform(-0.05, 0.12)
        for y in range(top, H):
            xx = round(x + (H - y) * lean)
            cv.put(xx, y, stalk if i % 2 else stalk_d)
            cv.put(xx + 1, y, stalk_d)
        hx = round(x + (H - top - 10) * lean)
        cv.rect(hx - 2, top + 4, 5, 18, head)
        cv.rect(hx - 2, top + 4, 2, 18, head_l)
        cv.rect(hx, top, 1, 5, stalk_d)
    # blades
    for i in range(9):
        bx = x0 + side * rnd.randint(0, 34)
        h = rnd.randint(40, 110)
        bend = side * rnd.uniform(4, 16)
        for j in range(h):
            t = j / h
            xx = round(bx + bend * t * t)
            cv.put(xx, H - 1 - j, stalk if j % 7 else stalk_d)
            if t < 0.6:
                cv.put(xx + 1, H - 1 - j, stalk_d)


def grass(cv):
    rnd = random.Random(9)
    g1, g2, g3 = rgb("2f7f3a"), rgb("4ea64a"), rgb("7ccc5a")
    for i in range(90):
        x = rnd.randint(-4, W + 4)
        h = rnd.randint(6, 20)
        bend = rnd.uniform(-5, 5)
        c = (g1, g2, g3)[i % 3]
        for j in range(h):
            t = j / h
            cv.put(round(x + bend * t * t), H - 1 - j, c)
            if t < 0.5:
                cv.put(round(x + bend * t * t) + 1, H - 1 - j, g1)
    # rocks bottom-left
    for (x, y, r) in ((26, 314, 14), (50, 318, 10)):
        cv.ellipse(x, y, r, r * 0.7, rgb("6f7480"))
        cv.ellipse(x - 2, y - 2, r * 0.75, r * 0.5, rgb("9aa0aa"))
        cv.ellipse(x - 4, y - 4, r * 0.35, r * 0.22, rgb("c4c9d0"))


def sunset_lake():
    cv = Canvas()
    sky = [rgb(h) for h in ("5f7ff0", "7f86f0", "a68ce6", "d393cf", "f6a1b4", "ffb79a", "ffd081")]
    posterized_gradient(cv, 0, HORIZON, sky, 12)
    sx, sy = 205, HORIZON - 26
    # rays
    for a in range(0, 360, 24):
        if 190 < a < 350:
            ang = math.radians(a)
            for r in range(30, 90):
                for w in (-2, -1, 0, 1, 2):
                    x = round(sx + math.cos(ang) * r + w * math.sin(ang))
                    y = round(sy + math.sin(ang) * r - w * math.cos(ang))
                    if 0 <= y < HORIZON and 0 <= x < W and (r // 2 + w) % 2 == 0:
                        cv.put(x, y, mix(cv.get(x, y), rgb("fff0b0"), 0.45))
    cv.ellipse(sx, sy, 26, 26, mix(rgb("ffd081"), rgb("fff2b8"), 0.4))
    cv.ellipse(sx, sy, 22, 22, rgb("ffe58a"))
    cv.ellipse(sx, sy - 2, 18, 18, rgb("fff4c0"))
    for (x, y, w) in ((18, 46, 46), (96, 22, 30), (262, 34, 52), (330, 70, 34), (60, 92, 28), (300, 104, 24)):
        cloud(cv, x, y, w, rgb("ffd7ec"), rgb("e4a6cf"))
    mountains(cv, 150, 44, 1.2, 3, rgb("7d8fd0"), rgb("a8b4ea"))
    mountains(cv, 154, 30, 1.7, 7, rgb("4f8fb0"), rgb("6fb0c8"), 0.3)
    mountains(cv, 156, 20, 2.3, 11, rgb("3c8a72"), rgb("58a882"), 0.6)
    treeline(cv, HORIZON, 21, rgb("1f5e40"), rgb("2f7d4a"), rgb("5aa85a"))
    water(cv, [rgb(h) for h in ("f7b6a8", "b8b8e0", "7cc0ea")],
          [rgb(h) for h in ("6cc2ee", "34a6de", "1d88c4", "136ea6", "0d5a8c")])
    reflection(cv, sx, HORIZON + 2, 250, (rgb("fff0a0"), rgb("ffc870")))
    streaks(cv, HORIZON + 16, 300, 70, rgb("8fd4f4"), 3)
    streaks(cv, HORIZON + 40, 305, 40, rgb("5cb8e8"), 4)
    for (x, y, r, f) in ((318, 236, 16, False), (338, 258, 18, True), (300, 280, 14, False), (348, 300, 15, False), (262, 304, 12, False)):
        lily(cv, x, y, r, f)
    dock(cv)
    cattails(cv, 2, 1, 31)
    cattails(cv, 372, -1, 37)
    grass(cv)
    return cv.im


SCENES = {"lake": sunset_lake}


def main():
    out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
    for name, fn in SCENES.items():
        fn().save(out / f"scene_{name}.png")


if __name__ == "__main__":
    main()
