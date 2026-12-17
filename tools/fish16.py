"""16-bit sprite toolkit for Q2 Fishing.

Each catch is drawn from a short hand-written spec (tools/fish16_specs.py):
shapes are laid out in sprite pixels, drawn 4x supersampled, then brought down
to the sprite size and finished like SNES-era pixel art: a small palette, light
from above, a darker self-coloured outline ("sel-out") and a glint in the eye.

Run: python3 tools/fish16.py [id ...]   (writes art/fish-16bit/<id>.png, the 16-bit set kept aside; the game uses art/fish/)
"""
import math
import random
import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

S = 4                                   # supersampling
ROOT = Path(__file__).resolve().parent.parent


def hexc(c):
    if isinstance(c, tuple):
        return c
    c = c.lstrip("#")
    if len(c) == 3:
        c = "".join(ch * 2 for ch in c)
    return tuple(int(c[i:i + 2], 16) for i in (0, 2, 4))


def mix(a, b, t):
    a, b = hexc(a), hexc(b)
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def shade(c, f):
    c = hexc(c)
    return tuple(max(0, min(255, int(v * f))) for v in c)


class Art:
    """A sprite being drawn: w x h sprite pixels, layers composited in order."""

    def __init__(self, w, h):
        self.w, self.h = w, h
        self.img = np.zeros((h * S, w * S, 4), np.float32)

    # -- masks ---------------------------------------------------------
    def mask(self, fn):
        m = Image.new("L", (self.w * S, self.h * S), 0)
        fn(ImageDraw.Draw(m), S)
        return np.asarray(m, np.float32) / 255.0

    def poly_mask(self, pts):
        return self.mask(lambda d, s: d.polygon([(x * s, y * s) for x, y in pts], fill=255))

    def ellipse_mask(self, cx, cy, rx, ry):
        return self.mask(lambda d, s: d.ellipse([(cx - rx) * s, (cy - ry) * s, (cx + rx) * s, (cy + ry) * s], fill=255))

    def line_mask(self, pts, width):
        def f(d, s):
            d.line([(x * s, y * s) for x, y in pts], fill=255, width=max(1, int(width * s)), joint="curve")
            r = width * s / 2
            for x, y in pts:
                d.ellipse([x * s - r, y * s - r, x * s + r, y * s + r], fill=255)
        return self.mask(f)

    # -- painting ------------------------------------------------------
    def paint(self, m, color, alpha=1.0, clip=None):
        """color: rgb, or a function (X, Y) -> HxWx3 array in sprite px."""
        if clip is not None:
            m = m * clip
        a = m * alpha
        if callable(color):
            ys, xs = np.mgrid[0:self.h * S, 0:self.w * S].astype(np.float32) / S
            rgb = color(xs, ys)
        else:
            rgb = np.array(hexc(color), np.float32)
        dst = self.img
        out_a = a + dst[..., 3] * (1 - a)
        for i in range(3):
            ch = rgb[..., i] if callable(color) else rgb[i]
            dst[..., i] = np.where(out_a > 0, (ch * a + dst[..., i] * dst[..., 3] * (1 - a)) / np.maximum(out_a, 1e-6), dst[..., i])
        dst[..., 3] = out_a
        return m

    def vgrad(self, y0, y1, stops):
        """vertical gradient through colour stops [(t, color), ...]"""
        stops = [(t, np.array(hexc(c), np.float32)) for t, c in stops]

        def f(xs, ys):
            t = np.clip((ys - y0) / max(1e-6, y1 - y0), 0, 1)
            out = np.zeros(ys.shape + (3,), np.float32)
            for (t0, c0), (t1, c1) in zip(stops, stops[1:]):
                k = np.clip((t - t0) / max(1e-6, t1 - t0), 0, 1)[..., None]
                sel = ((t >= t0) & (t <= t1))[..., None]
                out = np.where(sel, c0 + (c1 - c0) * k, out)
            return out
        return f

    def hgrad(self, x0, x1, c0, c1):
        c0, c1 = np.array(hexc(c0), np.float32), np.array(hexc(c1), np.float32)

        def f(xs, ys):
            t = np.clip((xs - x0) / max(1e-6, x1 - x0), 0, 1)[..., None]
            return c0 + (c1 - c0) * t
        return f

    # -- finish --------------------------------------------------------
    def finish(self, colors=40, outline=0.52, light=True, glints=()):
        img = self.img
        h, w = self.h, self.w
        # box-filter down, premultiplied
        a = img[..., 3].reshape(h, S, w, S).mean(axis=(1, 3))
        rgb = (img[..., :3] * img[..., 3:4]).reshape(h, S, w, S, 3).sum(axis=(1, 3)) / np.maximum(img[..., 3].reshape(h, S, w, S).sum(axis=(1, 3)), 1e-6)[..., None]
        solid = a >= 0.45
        rgb = np.clip(rgb, 0, 255)
        if light:   # light from above: rim light on top edges, shadow on bottom edges
            up = np.zeros_like(solid); up[1:] = solid[:-1]
            dn = np.zeros_like(solid); dn[:-1] = solid[1:]
            top = solid & ~up
            bot = solid & ~dn
            rgb[top] = rgb[top] * 1.12 + 14
            bot2 = solid & ~np.roll(dn, -1, axis=0) & ~bot
            rgb[bot] *= 0.78
            rgb[bot2 & solid] *= 0.92
            rgb = np.clip(rgb, 0, 255)
        # small palette
        pts = rgb[solid].astype(np.uint8)
        if len(pts):
            pal_img = Image.fromarray(pts.reshape(1, -1, 3), "RGB").quantize(colors=min(colors, max(2, len(pts))), method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
            q = np.asarray(pal_img.convert("RGB")).reshape(-1, 3)
            rgb[solid] = q
        # sel-out: the outer ring takes a dark version of its own colour
        if outline:
            nb = np.zeros_like(solid)
            nb[1:] |= ~solid[:-1]; nb[:-1] |= ~solid[1:]
            nb[:, 1:] |= ~solid[:, :-1]; nb[:, :-1] |= ~solid[:, 1:]
            nb[0, :] = True; nb[-1, :] = True; nb[:, 0] = True; nb[:, -1] = True
            ring = solid & nb
            rgb[ring] = rgb[ring] * outline
        out = np.zeros((h, w, 4), np.uint8)
        out[..., :3] = np.clip(rgb, 0, 255).astype(np.uint8)
        out[..., 3] = np.where(solid, 255, 0)
        for x, y, c in glints:
            xi, yi = int(round(x)), int(round(y))
            if 0 <= xi < w and 0 <= yi < h and solid[yi, xi]:
                out[yi, xi, :3] = hexc(c)
        img = Image.fromarray(out, "RGBA")
        bb = img.getbbox()
        if bb:
            img = img.crop((max(0, bb[0] - 1), max(0, bb[1] - 1), min(w, bb[2] + 1), min(h, bb[3] + 1)))
        return img


# ---------------------------------------------------------------- fish --

DEF = dict(
    L=56, H=22, back=0.52, peak=0.38, nose=0.5, ped=0.32, belly=1.0,
    tail="fork", tail_len=0.30, tail_h=1.0, tail_notch=0.55,
    dorsal=[(0.30, 0.62, 0.45, "round")], anal=[(0.62, 0.80, 0.25, "round")],
    pelvic=True, pectoral=True, adipose=False,
    col_back="#3c6", col_side="#6c8", col_belly="#eed", col_fin=None, col_tail=None,
    fin_rays=True, fin_alpha=1.0,
    eye=2.2, eye_col="#111", iris=None, eye_y=0.42, eye_x=0.13,
    mouth="normal", gill=True, lateral=False,
    pattern=[], barbels=0, bill=0, extras=None, colors=40,
    tilt=0.0, seed=1,
)


def body_profile(p, x0, mid):
    """top and bottom outline points of a fish body from the nose (x0) back."""
    L, H = p["L"], p["H"]
    ht, hb = H * p["back"], H * (1 - p["back"]) * p["belly"]
    ped = p["ped"]
    top, bot = [], []
    n = 40
    for i in range(n + 1):
        t = i / n
        # bulge: rises fast to the peak, tapers to the peduncle
        if t < p["peak"]:
            k = t / p["peak"]
            b = math.sin(k * math.pi / 2) ** (0.35 + 0.9 * (1 - p["nose"]))
        else:
            k = (t - p["peak"]) / (1 - p["peak"])
            b = 1 - (1 - ped) * (k ** 1.6)
        top.append((x0 + t * L, mid - ht * b))
        bot.append((x0 + t * L, mid + hb * b))
    return top, bot


def fin_poly(base_pts, height, shape, up=True, rake=0.35):
    """a fin standing on a run of outline points."""
    (xa, ya), (xb, yb) = base_pts[0], base_pts[-1]
    s = -1 if up else 1
    span = xb - xa
    if shape == "round":
        pts = [(xa, ya)]
        for i in range(1, 12):
            t = i / 12
            pts.append((xa + span * (t + rake * 0.3 * math.sin(t * math.pi)), ya + (yb - ya) * t + s * height * math.sin(t * math.pi) ** 0.8))
        pts.append((xb, yb))
    elif shape == "spike":     # spiny: a saw edge
        pts = [(xa, ya)]
        k = max(3, int(span / 3))
        for i in range(k):
            t0, t1 = i / k, (i + 0.5) / k
            env = math.sin(min(1, (t1 + 0.15)) * math.pi) ** 0.6
            pts.append((xa + span * t1 + rake * 2, ya + (yb - ya) * t1 + s * height * env))
            pts.append((xa + span * (i + 1) / k, ya + (yb - ya) * (i + 1) / k + s * height * env * 0.55))
        pts.append((xb, yb))
    elif shape == "sail":
        pts = [(xa, ya), (xa + span * 0.08, ya + s * height), (xa + span * 0.6, ya + s * height * 0.92), (xb, yb + s * height * 0.2), (xb, yb)]
    elif shape == "tri":       # swept back
        pts = [(xa, ya), (xa + span * (0.35 + rake), ya + s * height), (xb, yb)]
    elif shape == "long":      # low ribbon all along
        pts = [(xa, ya)] + [(xa + span * t, ya + (yb - ya) * t + s * height) for t in (0.05, 0.95)] + [(xb, yb)]
    elif shape == "flag":      # tall at the back (eel/catfish adipose-ish)
        pts = [(xa, ya), (xa + span * 0.7, ya + s * height), (xb, yb + s * height * 0.4), (xb, yb)]
    else:
        raise ValueError(shape)
    return pts


def tail_poly(p, x, ytop, ybot):
    mid = (ytop + ybot) / 2
    tl = p["L"] * p["tail_len"]
    th = p["H"] * p["tail_h"] / 2
    kind = p["tail"]
    if kind == "fork":
        n = p["tail_notch"]
        return [(x - 1, ytop), (x + tl, mid - th), (x + tl * (1 - n * 0.75), mid), (x + tl, mid + th), (x - 1, ybot)]
    if kind == "lunate":
        return [(x - 1, ytop), (x + tl * 0.6, mid - th * 0.5), (x + tl, mid - th), (x + tl * 0.45, mid), (x + tl, mid + th), (x + tl * 0.6, mid + th * 0.5), (x - 1, ybot)]
    if kind == "square":
        return [(x - 1, ytop), (x + tl, mid - th), (x + tl * 1.04, mid), (x + tl, mid + th), (x - 1, ybot)]
    if kind == "round":
        pts = [(x - 1, ytop)]
        for i in range(13):
            a = -math.pi / 2 + math.pi * i / 12
            pts.append((x + tl * 0.35 + tl * 0.65 * math.cos(a), mid + th * math.sin(a)))
        pts.append((x - 1, ybot))
        return pts
    if kind == "point":        # eel / ribbon end
        return [(x - 1, ytop), (x + tl, mid), (x - 1, ybot)]
    if kind == "fan":          # fancy goldfish: wide double fan
        return [(x - 1, ytop), (x + tl * 0.5, mid - th * 1.1), (x + tl, mid - th * 0.9), (x + tl * 0.8, mid - th * 0.2), (x + tl * 0.62, mid), (x + tl * 0.8, mid + th * 0.25), (x + tl * 1.02, mid + th * 0.95), (x + tl * 0.45, mid + th * 1.15), (x - 1, ybot)]
    if kind == "shark":        # heterocercal: long upper lobe
        return [(x - 1, ytop), (x + tl * 0.55, mid - th * 0.7), (x + tl, mid - th * 1.25), (x + tl * 0.72, mid - th * 0.1), (x + tl * 0.62, mid + th * 0.15), (x + tl * 0.7, mid + th * 0.65), (x - 1, ybot)]
    if kind == "none":
        return None
    raise ValueError(kind)


def draw_fish(spec):
    p = dict(DEF)
    p.update(spec)
    rng = random.Random(p["seed"])
    L, H = p["L"], p["H"]
    tl = L * p["tail_len"] if p["tail"] != "none" else 0
    fin_room = max([d[2] for d in p["dorsal"]] + [0]) * H + 2
    anal_room = max([d[2] for d in p["anal"]] + [0]) * H + 2
    tail_room = max(0, p["H"] * p["tail_h"] / 2 * (1.25 if p["tail"] == "shark" else 1.15 if p["tail"] == "fan" else 1) - H / 2) + 1
    bill = p["bill"]
    pad = 2
    w = int(math.ceil(L + tl + bill + pad * 2 + 1))
    top_room = max(fin_room, tail_room)
    h = int(math.ceil(H + top_room + max(anal_room, tail_room, 3 if p["pelvic"] else 0) + pad * 2))
    x0 = pad + bill
    mid = pad + top_room + H * p["back"]
    art = Art(w, h)
    top, bot = body_profile(p, x0, mid)
    fin_col = hexc(p["col_fin"] or shade(p["col_side"], 0.85))
    tail_col = hexc(p["col_tail"] or fin_col)

    def fin_fill(xa, xb, ya, yb, col):
        return art.vgrad(ya, yb, [(0, shade(col, 1.12)), (1, shade(col, 0.82))])

    def rays(poly, col):
        if not p["fin_rays"]:
            return
        m = art.poly_mask(poly)
        (xa, ya) = poly[0]
        xs = [q[0] for q in poly]; ys = [q[1] for q in poly]
        cx, cy = sum(xs) / len(xs), sum(ys) / len(ys)
        line = art.mask(lambda d, s: [d.line([(px * s, py * s), (px * s + (px - cx) * s * 3, py * s + (py - cy) * s * 3)], fill=255, width=max(1, s // 2)) for px, py in poly[1:-1:2]])
        art.paint(line, shade(col, 0.72), 0.55, clip=m)

    # tail and fins behind the body
    if p["tail"] != "none":
        tp = tail_poly(p, top[-1][0], top[-1][1], bot[-1][1])
        m = art.poly_mask(tp)
        art.paint(m, art.hgrad(top[-1][0], top[-1][0] + tl, shade(tail_col, 0.9), shade(tail_col, 1.1)), p["fin_alpha"])
        rays(tp, tail_col)
    for (a, b, hh, shape) in p["dorsal"]:
        i0, i1 = int(a * 40), int(b * 40)
        fp = fin_poly(top[i0:i1 + 1], hh * H, shape, True)
        art.paint(art.poly_mask(fp), fin_fill(0, 0, min(q[1] for q in fp), top[i0][1], fin_col), p["fin_alpha"])
        rays(fp, fin_col)
    for (a, b, hh, shape) in p["anal"]:
        i0, i1 = int(a * 40), int(b * 40)
        fp = fin_poly(bot[i0:i1 + 1], hh * H, shape, False)
        art.paint(art.poly_mask(fp), fin_fill(0, 0, bot[i0][1], max(q[1] for q in fp), fin_col), p["fin_alpha"])
        rays(fp, fin_col)
    if p["pelvic"]:
        i = int(0.36 * 40)
        bx, by = bot[i]
        fp = [(bx - 2, by - 1), (bx + H * 0.28, by + H * 0.22), (bx + H * 0.34, by + H * 0.08), (bx + 3, by - 1)]
        art.paint(art.poly_mask(fp), shade(fin_col, 0.95), p["fin_alpha"])
    if p["adipose"]:
        i = int(0.82 * 40)
        bx, by = top[i]
        art.paint(art.ellipse_mask(bx, by, 2.2, 1.6), fin_col)

    # body
    body = top + bot[::-1]
    nose_x = x0 - 0.5
    body_m = art.poly_mask(body)
    yt, yb = mid - H * p["back"], mid + H * (1 - p["back"]) * p["belly"]
    art.paint(body_m, art.vgrad(yt, yb, [(0, p["col_back"]), (0.45, p["col_side"]), (0.72, mix(p["col_side"], p["col_belly"], 0.6)), (1, p["col_belly"])]))
    for pat in p["pattern"]:
        kind = pat[0]
        if kind == "bars":            # vertical bands: (bars, n, color, width, x0, x1, alpha)
            _, n, col, bw, a, b, al = (pat + (0.2, 0.85, 0.85))[:7] if len(pat) < 7 else pat
            for i in range(n):
                t = a + (b - a) * (i + 0.5) / n
                x = x0 + L * t
                jag = [(x - bw / 2 + rng.uniform(-0.6, 0.6), yt - 2 + k * (H + 4) / 6) for k in range(7)]
                jag2 = [(x + bw / 2 + rng.uniform(-0.6, 0.6), yt - 2 + k * (H + 4) / 6) for k in range(6, -1, -1)]
                art.paint(art.poly_mask(jag + jag2), col, al, clip=body_m)
        elif kind == "stripe":        # horizontal band: (stripe, y_frac, thick, color, x0, x1, alpha)
            _, yf, th, col, a, b, al = pat
            y = yt + (yb - yt) * yf
            pts = [(x0 + L * a, y - th / 2), (x0 + L * b, y - th / 2 * 0.7), (x0 + L * b, y + th / 2 * 0.7), (x0 + L * a, y + th / 2)]
            art.paint(art.poly_mask(pts), col, al, clip=body_m)
        elif kind == "spots":         # (spots, n, color, r0, r1, y_lo, y_hi, x_lo, x_hi, alpha)
            _, n, col, r0, r1, ylo, yhi, xlo, xhi, al = pat
            for i in range(n):
                cx = x0 + L * rng.uniform(xlo, xhi)
                cy = yt + (yb - yt) * rng.uniform(ylo, yhi)
                r = rng.uniform(r0, r1)
                art.paint(art.ellipse_mask(cx, cy, r, r * rng.uniform(0.75, 1.0)), col, al, clip=body_m)
        elif kind == "blotch":        # big irregular patches (koi, trout parr): (blotch, n, color, r0, r1, alpha)
            _, n, col, r0, r1, al = pat
            for i in range(n):
                cx = x0 + L * rng.uniform(0.15, 0.85)
                cy = yt + (yb - yt) * rng.uniform(0.0, 0.6)
                r = rng.uniform(r0, r1)
                pts = [(cx + r * math.cos(a) * rng.uniform(0.7, 1.25), cy + r * 0.8 * math.sin(a) * rng.uniform(0.7, 1.25)) for a in [k * math.pi / 5 for k in range(10)]]
                art.paint(art.poly_mask(pts), col, al, clip=body_m)
        elif kind == "lateral":       # lateral line dashes: (lateral, color)
            _, col = pat
            pts = [(x0 + L * t, yt + (yb - yt) * (0.42 + 0.06 * math.sin(t * 3))) for t in np.linspace(0.18, 0.97, 30)]
            art.paint(art.line_mask(pts, 0.7), col, 0.8, clip=body_m)
        elif kind == "scales":        # scale arcs: (scales, color, alpha)
            _, col, al = pat
            def f(d, s):
                for gx in np.arange(x0 + L * 0.2, x0 + L * 0.95, 3.2):
                    for gy in np.arange(yt, yb, 2.6):
                        off = 1.6 if int((gx - x0) / 3.2) % 2 else 0
                        d.arc([(gx - 1.6) * s, (gy + off - 1.6) * s, (gx + 1.6) * s, (gy + off + 1.6) * s], 300, 60, fill=255, width=max(1, s // 2))
            art.paint(art.mask(f), col, al, clip=body_m)
        elif kind == "gradx":         # colour wash toward head or tail: (gradx, color, from_t, to_t, alpha)
            _, col, a, b, al = pat
            xa, xb = x0 + L * a, x0 + L * b
            def grad(xs, ys, col=col):
                return np.broadcast_to(np.array(hexc(col), np.float32), xs.shape + (3,))
            m = art.mask(lambda d, s: [d.rectangle([(xa + (xb - xa) * k / 8) * s, 0, (xa + (xb - xa) * (k + 1) / 8) * s, art.h * s], fill=int(255 * (1 - k / 8))) for k in range(8)])
            art.paint(m, col, al, clip=body_m)
        elif kind == "belly":         # bright belly flash (colour): (belly, color, alpha)
            _, col, al = pat
            m = art.poly_mask([(x0 + L * 0.08, mid + H * 0.05), (x0 + L * 0.75, mid + H * 0.12), (x0 + L * 0.75, yb + 2), (x0, yb + 2)])
            art.paint(m, col, al, clip=body_m)
        elif kind == "custom":
            pat[1](art, dict(x0=x0, L=L, H=H, mid=mid, yt=yt, yb=yb, top=top, bot=bot, body=body_m, rng=rng))
    # sheen: a soft highlight along the upper flank, a shadow under the belly
    if p.get("sheen", 0.22):
        sh = [(x0 + L * t, yt + (yb - yt) * (0.16 + 0.10 * math.sin(t * math.pi))) for t in np.linspace(0.12, 0.8, 16)]
        art.paint(art.line_mask(sh, max(1.2, H * 0.12)), "#ffffff", p.get("sheen", 0.22), clip=body_m)
    # gill plate
    gx = x0 + L * (p["eye_x"] + 0.14)
    if p["gill"]:
        g = [(gx + 1.6 * math.cos(a), mid + (H * 0.36) * math.sin(a)) for a in np.linspace(-1.2, 1.2, 12)]
        art.paint(art.line_mask(g, 0.8), shade(p["col_side"], 0.62), 0.75, clip=body_m)
    if p["pectoral"]:
        px, py = gx + 2.0, mid + H * 0.08
        ln = H * 0.42
        fp = [(px, py - 0.9), (px + ln * 0.55, py - 0.2), (px + ln, py + ln * 0.28), (px + ln * 0.7, py + ln * 0.42), (px, py + 1.3)]
        art.paint(art.poly_mask(fp), shade(fin_col, 1.08), 0.72)
        art.paint(art.line_mask([(px + 0.5, py), (px + ln * 0.85, py + ln * 0.3)], 0.6), shade(fin_col, 0.75), 0.5)
    # mouth
    mx, my = x0 + 0.4, mid + H * (0.02 if p["mouth"] != "down" else 0.18)
    if p["mouth"] == "big":
        art.paint(art.line_mask([(mx, my), (mx + L * 0.12, my + H * 0.08)], 0.9), shade(p["col_side"], 0.45))
    elif p["mouth"] == "up":
        art.paint(art.line_mask([(mx, my - H * 0.1), (mx + L * 0.07, my)], 0.8), shade(p["col_side"], 0.45))
    elif p["mouth"] != "none":
        art.paint(art.line_mask([(mx, my), (mx + L * 0.07, my + H * 0.03)], 0.8), shade(p["col_side"], 0.5))
    if p["barbels"]:
        for k in range(p["barbels"]):
            ln = H * (0.9 - 0.2 * k)
            pts = [(mx + 1, my + 0.5)] + [(mx + 1 - ln * t * 0.5, my + 0.5 + ln * t * (0.5 + 0.3 * k) + math.sin(t * 4 + k) * 1.2) for t in np.linspace(0.1, 1, 8)]
            art.paint(art.line_mask(pts, 1.3), shade(p["col_back"], 0.6))
    if bill:
        art.paint(art.poly_mask([(x0 + 1, mid - H * 0.12), (x0 - bill, mid - H * 0.02), (x0 + 1, mid + H * 0.06)]), shade(p["col_back"], 0.85))
    if p["extras"]:
        p["extras"](art, dict(x0=x0, L=L, H=H, mid=mid, yt=yt, yb=yb, top=top, bot=bot, body=body_m, rng=rng, w=w, h=h))
    # eye
    ex, ey = x0 + L * p["eye_x"], yt + (yb - yt) * p["eye_y"]
    r = p["eye"]
    art.paint(art.ellipse_mask(ex, ey, r + 0.5, r + 0.5), shade(p["col_side"], 0.5))
    art.paint(art.ellipse_mask(ex, ey, r, r), p["iris"] or "#e8e0c0")
    art.paint(art.ellipse_mask(ex - r * 0.1, ey + r * 0.05, r * 0.68, r * 0.72), p["eye_col"])
    glint = (ex - r * 0.35, ey - r * 0.4, "#ffffff")
    return art.finish(colors=p["colors"], glints=[glint])


# ------------------------------------------------------------- output --

def main(argv):
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import fish16_specs as specs
    out = ROOT / "art" / "fish-16bit"
    if argv[:1] == ["--out"]:
        out = Path(argv[1]); argv = argv[2:]
        out.mkdir(parents=True, exist_ok=True)
    ids = argv or list(specs.ART)
    for ident in ids:
        img = specs.ART[ident]()
        img.save(out / f"{ident}.png")
        print(f"{ident:24s} {img.width}x{img.height}")


if __name__ == "__main__":
    main(sys.argv[1:])
