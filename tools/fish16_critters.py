"""Q2 Fishing: the catches that are not plain fish (eels, crabs, shells,
frogs, turtles, mammals, junk...), drawn with tools/fish16.py's Art."""
import math
import numpy as np
from fish16 import Art, shade, mix, hexc


# ----------------------------------------------------------- helpers --

def grad_v(a, y0, y1, c0, c1, c2=None):
    stops = [(0, c0), (1, c1)] if c2 is None else [(0, c0), (0.5, c1), (1, c2)]
    return a.vgrad(y0, y1, stops)


def blob(a, cx, cy, rx, ry, col, top=None, bot=None, alpha=1.0, clip=None):
    m = a.ellipse_mask(cx, cy, rx, ry)
    fill = grad_v(a, cy - ry, cy + ry, top or shade(col, 1.18), col, bot or shade(col, 0.7))
    a.paint(m, fill, alpha, clip=clip)
    return m


def poly(a, pts, col, top=None, bot=None, alpha=1.0, clip=None):
    m = a.poly_mask(pts)
    ys = [p[1] for p in pts]
    a.paint(m, grad_v(a, min(ys), max(ys), top or shade(col, 1.15), col, bot or shade(col, 0.72)), alpha, clip=clip)
    return m


def stroke(a, pts, w, col, alpha=1.0, clip=None):
    m = a.line_mask(pts, w)
    a.paint(m, col, alpha, clip=clip)
    return m


def tube(a, pts, widths, col, top=None, bot=None, clip=None):
    """a soft tapered body along a path: circles of the given widths"""
    m = a.mask(lambda d, s: [d.ellipse([(x - r) * s, (y - r) * s, (x + r) * s, (y + r) * s], fill=255) for (x, y), r in zip(pts, widths)])
    # fill gaps between circles
    seg = a.mask(lambda d, s: [d.line([(x0 * s, y0 * s), (x1 * s, y1 * s)], fill=255, width=max(1, int(min(r0, r1) * 2 * s))) for ((x0, y0), r0), ((x1, y1), r1) in zip(zip(pts, widths), zip(pts[1:], widths[1:]))])
    m = np.maximum(m, seg)
    ys = [p[1] - r for p, r in zip(pts, widths)] + [p[1] + r for p, r in zip(pts, widths)]
    a.paint(m, grad_v(a, min(ys), max(ys), top or shade(col, 1.2), col, bot or shade(col, 0.68)), clip=clip)
    return m


def eye(a, x, y, r, iris="#f0e8c8", pupil="#111", ring=None):
    a.paint(a.ellipse_mask(x, y, r + 0.5, r + 0.5), ring or "#222")
    a.paint(a.ellipse_mask(x, y, r, r), iris)
    a.paint(a.ellipse_mask(x - r * 0.1, y + r * 0.05, r * 0.65, r * 0.7), pupil)
    return (x - r * 0.35, y - r * 0.4, "#ffffff")


def dots(a, rng, n, x0, x1, y0, y1, r0, r1, col, clip, alpha=0.9):
    for _ in range(n):
        r = rng.uniform(r0, r1)
        a.paint(a.ellipse_mask(rng.uniform(x0, x1), rng.uniform(y0, y1), r, r * rng.uniform(0.7, 1)), col, alpha, clip=clip)


class R:
    def __init__(self, seed):
        import random
        self.r = random.Random(seed)

    def uniform(self, a, b):
        return self.r.uniform(a, b)


ART = {}


def reg(ident):
    def deco(fn):
        ART[ident] = fn
        return fn
    return deco


# ------------------------------------------------------------- eels --

def eel(L=110, H=12, col=("#5a6a2a", "#8a9a3a", "#b8c060"), fin="#6a7a2a", wave=3.0, waves=1.2,
        head=1.15, pattern=None, fin_h=3.0, anal=True, tail="point", seed=1, extras=None, eye_r=1.8,
        mouth=True, colors=40, crest=None, belly_band=False):
    rng = R(seed)
    w, h = int(L + 6), int(H + wave * 2 + fin_h * 2 + 8)
    a = Art(w, h)
    mid = h / 2
    n = 48
    pts, wid = [], []
    for i in range(n + 1):
        t = i / n
        x = 3 + t * L
        y = mid + math.sin(t * math.pi * 2 * waves + 0.6) * wave * min(1, t * 3)
        r = H / 2 * (head if t < 0.12 else 1.0) * (1 - max(0, t - 0.55) / 0.45 * (0.85 if tail == "point" else 0.5))
        r = max(r, 0.8)
        if t < 0.06:
            r *= 0.6 + t / 0.06 * 0.4
        pts.append((x, y)); wid.append(r)
    # fin ribbon along the back (and belly)
    if fin_h:
        stroke(a, [(x, y - r) for (x, y), r in zip(pts[8:], wid[8:])], fin_h, fin, 0.95)
        if anal:
            stroke(a, [(x, y + r) for (x, y), r in zip(pts[24:], wid[24:])], fin_h * 0.8, fin, 0.95)
    if crest:
        crest(a, pts, wid)
    body = tube(a, pts, wid, col[1], top=col[0], bot=col[2])
    if belly_band:
        stroke(a, [(x, y + r * 0.6) for (x, y), r in zip(pts, wid)], H * 0.35, col[2], 0.8, clip=body)
    if pattern:
        pattern(a, pts, wid, body, rng)
    hx, hy = pts[2]
    if mouth:
        stroke(a, [(pts[0][0] + 0.5, hy + wid[2] * 0.25), (pts[0][0] + L * 0.06, hy + wid[2] * 0.2)], 0.8, shade(col[1], 0.4))
    if extras:
        extras(a, pts, wid)
    g = eye(a, pts[0][0] + L * 0.045, hy - wid[2] * 0.3, eye_r)
    return a.finish(colors=colors, glints=[g])


def bands(col, n=12, w=2.0):
    def f(a, pts, wid, body, rng):
        for i in range(n):
            t = 0.12 + 0.85 * i / n
            k = int(t * (len(pts) - 1))
            (x, y), r = pts[k], wid[k]
            stroke(a, [(x, y - r - 1), (x + 0.8, y + r + 1)], w, col, 0.95, clip=body)
    return f


def mottle(col, n=30, r0=1.0, r1=2.2):
    def f(a, pts, wid, body, rng):
        for _ in range(n):
            k = int(rng.uniform(0.05, 0.95) * (len(pts) - 1))
            (x, y), r = pts[k], wid[k]
            rr = rng.uniform(r0, r1)
            a.paint(a.ellipse_mask(x + rng.uniform(-2, 2), y + rng.uniform(-r, r * 0.6), rr, rr * 0.8), col, 0.85, clip=body)
    return f


ART["moray"] = lambda: eel(L=112, H=14, col=("#4a5a22", "#7a8a32", "#a8b058"), fin="#5a6a26", head=1.25, pattern=mottle("#e8e0a0", 40, 0.8, 1.6), eye_r=2.0,
                           extras=lambda a, p, w: stroke(a, [(p[0][0] + 1, p[2][1] + 1.6), (p[0][0] + 7, p[2][1] + 2.6)], 1.2, "#2a2010"))
ART["ribboneel"] = lambda: eel(L=112, H=8, col=("#1a3aa8", "#2a5ad8", "#3a6ae8"), fin="#f0d020", wave=4, waves=1.6, fin_h=2.2, eye_r=1.6,
                               extras=lambda a, p, w: (poly(a, [(p[0][0] - 1, p[2][1] - 1), (p[0][0] - 4, p[2][1] - 4), (p[0][0] - 1.5, p[2][1] - 2.5)], "#f0d020"),
                                                       poly(a, [(p[0][0], p[2][1] + 1), (p[0][0] + 6, p[2][1] + 1.5), (p[0][0] + 5, p[2][1] + 2.8), (p[0][0], p[2][1] + 2)], "#f0d020")))
ART["oarfish"] = lambda: eel(L=124, H=13, col=("#a8b4c8", "#dce2ec", "#f4f6fa"), fin="#e0402a", wave=2.5, waves=0.8, fin_h=3.4, anal=False, tail="point", eye_r=2.0,
                             pattern=lambda a, p, w, b, r: (mottle("#8a98b0", 40, 0.5, 0.9)(a, p, w, b, r), [stroke(a, [(x, y - rr * 0.2), (x + 3, y + rr * 0.3)], 0.6, "#7a8aa8", 0.7, clip=b) for (x, y), rr in list(zip(p, w))[6::3]]),
                             crest=lambda a, p, w: [poly(a, [(p[k][0] - 1, p[k][1] - w[k]), (p[k][0] - 3 - i * 0.6, p[k][1] - w[k] - 8 - i), (p[k][0] + 1, p[k][1] - w[k])], "#e0402a") for i, k in enumerate((3, 4, 5, 6))])
ART["mudfish"] = lambda: eel(L=96, H=14, col=("#5a4224", "#98794f", "#e7cfa3"), fin="#7a5e38", wave=1.5, waves=0.6, tail="round", pattern=mottle("#4a3820", 30), eye_r=1.8)
ART["electriceel"] = lambda: eel(L=118, H=15, col=("#3a3226", "#6e664a", "#e8a050"), fin="#5a5036", wave=2, waves=0.7, fin_h=0, tail="point", belly_band=True, eye_r=1.6,
                                 extras=lambda a, p, w: [stroke(a, [(x + 2, y + rr + 2), (x + 4, y + rr + 4), (x + 3, y + rr + 4.6), (x + 5, y + rr + 7)], 0.9, "#ffe84a") for (x, y), rr in list(zip(p, w))[18:40:9]])
ART["fresheel"] = lambda: eel(L=104, H=11, col=("#2e3e32", "#5e7048", "#d3cba1"), fin="#4a5e44", wave=3, waves=1.0, belly_band=True, eye_r=1.6)
ART["conger"] = lambda: eel(L=118, H=14, col=("#3a4250", "#7e8c9c", "#dce1dc"), fin="#5a6a7a", wave=2.5, waves=0.9, belly_band=True, eye_r=2.2,
                            pattern=lambda a, p, w, b, r: [a.paint(a.ellipse_mask(x, y, 0.5, 0.5), "#f0f0f0", clip=b) for (x, y), rr in list(zip(p, w))[6:44:2]])
ART["watersnake"] = lambda: eel(L=104, H=10, col=("#4e3f2a", "#a48653", "#e9d2a2"), fin="#745638", fin_h=0, wave=4, waves=1.3, tail="point", eye_r=1.4,
                                pattern=bands("#5c392b", 11, 3.0), extras=lambda a, p, w: stroke(a, [(p[0][0] - 1, p[1][1] + 1), (p[0][0] - 4, p[1][1] + 1.8), (p[0][0] - 5, p[1][1] + 0.6)], 0.5, "#c83a3a"))
ART["seasnake"] = lambda: eel(L=104, H=10, col=("#22384a", "#e4dfc0", "#f5e9d4"), fin="#526a72", fin_h=0, wave=4, waves=1.3, tail="round", eye_r=1.4,
                              pattern=bands("#1e3040", 13, 3.2),
                              extras=lambda a, p, w: poly(a, [(p[-6][0], p[-6][1] - 3), (p[-1][0] + 2, p[-1][1] - 5), (p[-1][0] + 3, p[-1][1] + 4), (p[-6][0], p[-6][1] + 3)], "#22384a"))


def dragon_extras(a, p, w):
    hx, hy = p[1]
    poly(a, [(hx + 2, hy - w[1]), (hx + 5, hy - w[1] - 9), (hx + 6, hy - w[1] - 1)], "#f0e0b0")       # horns
    poly(a, [(hx + 5, hy - w[1]), (hx + 9, hy - w[1] - 7), (hx + 9, hy - w[1])], "#e8d0a0")
    stroke(a, [(hx - 2, hy + 1), (hx - 7, hy + 4), (hx - 9, hy + 9), (hx - 6, hy + 13)], 1.0, "#e9a7bc")  # whiskers
    stroke(a, [(hx, hy + 2), (hx - 3, hy + 7), (hx - 1, hy + 12)], 1.0, "#e9a7bc")
    for k in (14, 30):                                                                            # little legs
        x, y = p[k]
        stroke(a, [(x, y + w[k] - 1), (x - 2, y + w[k] + 4), (x - 4, y + w[k] + 5)], 1.6, "#4e8359")


def dragon_crest(a, p, w):
    for k in range(6, len(p) - 4, 3):
        x, y = p[k]
        poly(a, [(x - 2, y - w[k] + 1), (x - 3, y - w[k] - 5), (x + 2, y - w[k] + 1)], "#e9a7bc")


ART["lotusdragon"] = lambda: eel(L=124, H=16, col=("#3e7349", "#a5d89f", "#fff1c4"), fin="#e9a7bc", fin_h=0, wave=5, waves=1.0, tail="point", eye_r=2.4,
                                 pattern=lambda a, p, w, b, r: [a.paint(a.ellipse_mask(x, y - rr * 0.3, 1.6, 1.0), "#c9edb2", 0.6, clip=b) for (x, y), rr in list(zip(p, w))[3::2]],
                                 crest=dragon_crest, extras=dragon_extras, belly_band=True)


# ----------------------------------------------------- seahorse etc --

@reg("seahorse")
def seahorse():
    a = Art(40, 64)
    body = "#f0b05a"
    path = [(24, 12), (25, 18), (24, 24), (22, 30), (21, 36), (22, 42), (24, 47), (25, 52), (23, 56), (19, 57), (17, 54), (19, 52), (21, 53)]
    widths = [5, 6, 7, 7.5, 7, 6, 5, 3.6, 2.6, 2.0, 1.6, 1.3, 1.2]
    stroke(a, [(26, 30), (31, 26), (32, 32), (27, 36)], 1.0, "#f8d8a0")              # dorsal fin
    poly(a, [(27, 26), (33, 24), (33, 34), (27, 36)], "#f8d8a0", alpha=0.85)
    m = tube(a, path, widths, body, top="#f8c878", bot="#c8803a")
    for i, ((x, y), r) in enumerate(zip(path, widths)):
        if i < 9:
            stroke(a, [(x - r, y), (x + r, y + 0.6)], 0.6, "#a8602a", 0.7, clip=m)
    head = tube(a, [(24, 8), (19, 10), (13, 12), (9, 13)], [5.5, 4, 2.2, 2.0], body, top="#f8c878")
    poly(a, [(22, 4), (24, 0), (27, 4)], "#e8a04a")                                     # coronet
    g = eye(a, 22, 8, 1.6)
    dots(a, R(3), 14, 16, 30, 14, 46, 0.4, 0.7, "#fff0c0", m)
    return a.finish(glints=[g])


@reg("flounder")
def flounder():
    a = Art(84, 40)
    poly(a, [(4, 22)] + [(10 + 64 * t, 20 - 15 * math.sin(t * math.pi) ** 0.8) for t in np.linspace(0, 1, 20)] + [(78, 21)] + [(10 + 64 * t, 22 + 14 * math.sin(t * math.pi) ** 0.8) for t in np.linspace(1, 0, 20)], "#7a6a48")   # fringe fin
    poly(a, [(70, 21), (82, 13), (83, 29)], "#7a6a48")
    m = blob(a, 40, 21, 33, 12, "#8a7a50", top="#9a8a5e", bot="#6a5c3a")
    rng = R(4)
    dots(a, rng, 20, 10, 70, 12, 30, 1.6, 3.2, "#5e5238", m, 0.8)
    dots(a, rng, 30, 10, 70, 12, 30, 0.5, 1.0, "#d8c89a", m, 0.8)
    stroke(a, [(12, 21), (70, 21)], 0.6, "#5a4c30", 0.6, clip=m)
    g1 = eye(a, 12, 15, 1.8); g2 = eye(a, 16, 12.5, 1.8)
    stroke(a, [(7, 22), (11, 24)], 0.8, "#4a3c28")
    return a.finish(glints=[g1, g2])


# ---------------------------------------------------- cephalopods ---

def cephalopod(kind, col, light, dark, w=70, h=40, n=8, arm_len=30, seed=1, spots=True, mantle_len=None, fins=False, curl=1.0):
    rng = R(seed)
    a = Art(w, h)
    if kind == "octopus":
        cx, cy = w * 0.5, h * 0.3
        for i in range(n):
            t = i / (n - 1)
            ang = math.radians(-10 + 200 * t)          # fan out under and around the mantle
            pts = []
            for j in range(14):
                q = j / 13
                r = 6 + q * arm_len * (0.75 + 0.25 * math.sin(i * 1.7))
                bend = math.sin(q * 3.2 * curl + i) * 0.5 * q
                x = cx + r * math.cos(ang + bend) * 1.15
                y = cy + 7 + r * math.sin(ang + bend) * 0.55 + q * 6
                pts.append((x, y))
            tube(a, pts, [3.2 * (1 - q * 0.85) + 0.6 for q in np.linspace(0, 1, 14)], col if i % 2 else shade(col, 0.88), top=light, bot=dark)
        mant = blob(a, cx, cy, 12, 11, col, top=light, bot=dark)
        if spots:
            dots(a, rng, 12, cx - 10, cx + 10, cy - 10, cy + 6, 0.6, 1.4, dark, mant, 0.7)
        g = eye(a, cx - 5, cy + 4, 2.2, iris="#f0d878", pupil="#1a1a1a")
        return a.finish(glints=[g])
    # squid / cuttlefish: mantle horizontal, arms trailing left
    ml = mantle_len or w * 0.6
    x1 = w - 3
    x0 = x1 - ml
    cy = h * 0.45
    for i in range(n):
        t = i / (n - 1)
        pts = [(x0 + 2, cy - 2 + t * 4)] + [(x0 + 2 - s * arm_len, cy - 4 + t * 8 + math.sin(s * 4 + i) * 1.5 * s + (t - 0.5) * 6 * s) for s in np.linspace(0.1, 1, 10)]
        tube(a, pts, [2.0 * (1 - k / 11) + 0.5 for k in range(11)], col if i % 2 else shade(col, 0.88), top=light, bot=dark)
    if fins == "tri":
        poly(a, [(x1 - ml * 0.3, cy), (x1 + 1, cy - h * 0.32), (x1 + 1, cy + h * 0.32)], shade(col, 0.95), top=light)
    elif fins == "skirt":
        blob(a, x0 + ml / 2, cy, ml / 2 + 1, h * 0.34, shade(col, 0.9), top=light, alpha=0.9)
    body = a.poly_mask([(x0, cy - h * 0.2), (x0 + ml * 0.5, cy - h * 0.24), (x1 - 4, cy - h * 0.12), (x1, cy), (x1 - 4, cy + h * 0.12), (x0 + ml * 0.5, cy + h * 0.24), (x0, cy + h * 0.2)]) if kind == "squid" else a.ellipse_mask(x0 + ml / 2, cy, ml / 2, h * 0.24)
    a.paint(body, grad_v(a, cy - h * 0.25, cy + h * 0.25, light, col, dark))
    if spots:
        dots(a, rng, 26 if kind == "squid" else 40, x0, x1, cy - h * 0.25, cy + h * 0.25, 0.4, 1.1, dark, body, 0.6)
    if kind == "cuttle":
        for i in range(9):
            stroke(a, [(x0 + 4 + i * ml / 10, cy - h * 0.2), (x0 + 6 + i * ml / 10, cy - h * 0.05)], 1.0, "#f0e0c8", 0.55, clip=body)
    g = eye(a, x0 + 3, cy, 2.4, iris="#f0d878" if kind != "cuttle" else "#e0e0d0")
    return a.finish(glints=[g])


ART["octopus"] = lambda: cephalopod("octopus", "#c8644d", "#e08a6a", "#963c36", 72, 50, 8, 24)
ART["giantoctopus"] = lambda: cephalopod("octopus", "#b34d33", "#d07048", "#7a2e22", 104, 70, 8, 38, seed=3)
ART["squid"] = lambda: cephalopod("squid", "#f0c0b8", "#f8dcd4", "#c88a84", 84, 30, 10, 28, fins="tri")
ART["cuttlefish"] = lambda: cephalopod("cuttle", "#a8846c", "#c8a88e", "#72534a", 64, 34, 8, 16, fins="skirt", mantle_len=44)


@reg("kraken")
def kraken():
    a = Art(124, 92)
    rng = R(7)
    cx, cy = 58, 24
    for i in range(10):
        t = i / 9
        ang = math.radians(-15 + 210 * t)
        pts = []
        for j in range(18):
            s_ = j / 17
            r = 10 + s_ * 52
            bend = math.sin(s_ * 3 + i) * 0.45 * s_
            pts.append((cx + r * math.cos(ang + bend) * 0.95, cy + 12 + r * math.sin(ang + bend) * 0.6 + s_ * 8))
        m = tube(a, pts, [5.2 * (1 - q * 0.85) + 0.8 for q in np.linspace(0, 1, 18)], "#c83a4a" if i % 2 else "#b0303e", top="#e05a64", bot="#6a1a24")
        for (x, y), s in zip(pts[2:16:2], np.linspace(0.1, 0.9, 7)):
            a.paint(a.ellipse_mask(x, y + 2.6 * (1 - s), 1.0, 0.8), "#f0a0a0", clip=m)
    mant = blob(a, cx, cy, 24, 20, "#c83a4a", top="#e85a64", bot="#6a1a24")
    dots(a, rng, 20, cx - 20, cx + 18, cy - 18, cy + 12, 1.0, 2.2, "#5a0a1a", mant, 0.7)
    g = eye(a, cx - 10, cy + 8, 4.2, iris="#ffd84a", pupil="#1a0a0a")
    stroke(a, [(cx - 14, cy + 2), (cx - 6, cy + 3)], 1.0, "#5a0a1a")
    return a.finish(glints=[g])


@reg("nautilus")
def nautilus():
    a = Art(56, 46)
    cx, cy = 30, 22
    shell = blob(a, cx, cy, 20, 19, "#f0dcc0", top="#fff2e0", bot="#c8a888")
    for k in range(9):           # tiger stripes from the top
        ang = -2.6 + k * 0.32
        stroke(a, [(cx + 6 * math.cos(ang), cy + 6 * math.sin(ang)), (cx + 21 * math.cos(ang + 0.25), cy + 21 * math.sin(ang + 0.25))], 2.2, "#b06a3a", 0.85, clip=shell)
    spiral = [(cx + 2 + (2 + t * 1.6) * math.cos(t), cy + 2 + (2 + t * 1.6) * math.sin(t)) for t in np.linspace(0, 9, 40)]
    stroke(a, spiral, 0.8, "#8a5a3a", 0.6, clip=shell)
    for i in range(7):
        stroke(a, [(12, cy + 2 + i * 1.3), (3 - i * 0.3, cy + 6 + i * 2.2)], 1.1, "#e8c8a0")
    poly(a, [(14, cy - 4), (9, cy - 2), (9, cy + 8), (14, cy + 10)], "#d8a878")
    g = eye(a, 13, cy, 1.8, iris="#222")
    return a.finish(glints=[g])


# ----------------------------------------------------------- turtles --

def turtle(shell, skin, plastron, pattern="plates", w=70, h=40, flippers=False, seed=1, extra=None, beak=False):
    rng = R(seed)
    a = Art(w, h)
    cx, cy = w * 0.52, h * 0.48
    rx, ry = w * 0.34, h * 0.32
    # legs / flippers
    if flippers:
        poly(a, [(cx - rx * 0.4, cy + 2), (cx - rx * 1.15, cy + ry * 1.25), (cx - rx * 0.65, cy + ry * 1.3), (cx - rx * 0.1, cy + 4)], skin)
        poly(a, [(cx + rx * 0.5, cy + 2), (cx + rx * 1.05, cy + ry * 1.0), (cx + rx * 0.75, cy + ry * 1.1), (cx + rx * 0.3, cy + 4)], skin)
    else:
        for lx in (-0.55, 0.55):
            blob(a, cx + rx * lx, cy + ry * 0.75, 3.6, 4.6, skin)
            for k in range(3):
                a.paint(a.ellipse_mask(cx + rx * lx - 2 + k * 2, cy + ry * 0.75 + 4.2, 0.6, 0.8), "#f0e8d0")
    tail = poly(a, [(cx + rx * 0.9, cy + 1), (cx + rx * 1.25, cy + 4), (cx + rx * 0.9, cy + 5)], skin)
    # head
    hx, hy = cx - rx - 4, cy - 1
    tube(a, [(cx - rx + 4, cy + 1), (hx + 2, hy), (hx - 2, hy - 1)], [4.2, 4.0, 3.6], skin)
    if extra:
        extra(a, hx, hy)
    # shell: plastron edge then carapace dome
    a.paint(a.ellipse_mask(cx, cy + 1.5, rx + 1, ry * 0.75), plastron)
    dome = a.mask(lambda d, s: d.pieslice([(cx - rx) * s, (cy - ry * 1.15) * s, (cx + rx) * s, (cy + ry * 1.15) * s], 180, 360, fill=255))
    dome = np.maximum(dome, a.ellipse_mask(cx, cy, rx, ry * 0.45))
    a.paint(dome, grad_v(a, cy - ry * 1.15, cy + ry * 0.4, shade(shell, 1.3), shell, shade(shell, 0.72)))
    if pattern == "plates":
        for k in range(-2, 3):
            x = cx + k * rx * 0.36
            stroke(a, [(x, cy + ry * 0.25), (x + k * 1.2, cy - ry * 0.85 + abs(k) * 2.4)], 0.9, shade(shell, 0.62), 0.8, clip=dome)
        stroke(a, [(cx - rx * 0.85, cy - ry * 0.35), (cx + rx * 0.85, cy - ry * 0.35)], 0.9, shade(shell, 0.62), 0.7, clip=dome)
    elif pattern == "ridges":
        for k in range(-3, 4):
            x = cx + k * rx * 0.26
            poly(a, [(x - 2, cy - ry * 0.8 + abs(k) * 2), (x, cy - ry * 1.05 + abs(k) * 2), (x + 2, cy - ry * 0.8 + abs(k) * 2)], shade(shell, 0.85), clip=dome)
        dots(a, rng, 20, cx - rx, cx + rx, cy - ry, cy, 0.8, 1.5, shade(shell, 0.7), dome, 0.6)
    elif pattern == "scutes":
        for k in range(-2, 3):
            for j in range(2):
                x = cx + k * rx * 0.36
                y = cy - ry * (0.65 - j * 0.45)
                a.paint(a.poly_mask([(x - rx * 0.16, y), (x, y - ry * 0.2), (x + rx * 0.16, y), (x, y + ry * 0.2)]), shade(shell, 1.18), 0.6, clip=dome)
    stroke(a, [(cx - rx, cy + 0.5), (cx + rx, cy + 0.5)], 1.0, shade(plastron, 0.7), 0.8)
    if beak:
        poly(a, [(hx - 2, hy - 1), (hx - 6, hy + 1), (hx - 2, hy + 2)], shade(skin, 0.7))
    g = eye(a, hx - 1, hy - 1.5, 1.4, iris="#e8c040")
    stroke(a, [(hx - 3.5, hy + 1.2), (hx, hy + 1.5)], 0.6, shade(skin, 0.5))
    return a.finish(glints=[g])


ART["laketurtle"] = lambda: turtle("#4a6a3e", "#71964a", "#c6c87e", "plates", 64, 36)
ART["slider"] = lambda: turtle("#4a6a36", "#83a64b", "#d7c883", "plates", 66, 38,
                               extra=lambda a, x, y: (stroke(a, [(x + 4, y - 1), (x + 0.5, y - 0.6)], 2.0, "#e04a2a"), stroke(a, [(x + 6, y + 2), (x - 1, y + 2.6)], 0.7, "#f0e070")))
ART["snappingturtle"] = lambda: turtle("#4a5238", "#687452", "#b9ad78", "ridges", 82, 46, beak=True,
                                       extra=lambda a, x, y: dots(a, R(2), 10, x - 2, x + 8, y - 3, y + 3, 0.4, 0.7, "#3b432d", a.ellipse_mask(x + 2, y, 6, 4), 0.8))
ART["seaturtle"] = lambda: turtle("#5a6e3e", "#8a9a68", "#dbd0a1", "scutes", 96, 58, flippers=True,
                                  extra=lambda a, x, y: dots(a, R(5), 8, x - 3, x + 6, y - 3, y + 3, 0.8, 1.2, "#5a6a4a", a.ellipse_mask(x + 1, y, 6, 4), 0.7))


# ---------------------------------------------------- crustaceans ---

def legs(a, x, y, n, span, length, col, side=1, thick=1.1, bend=1.0):
    for i in range(n):
        lx = x + (i - (n - 1) / 2) * span
        knee = (lx + side * 0.0 + (i - (n - 1) / 2) * 1.2, y + length * 0.55)
        foot = (lx + (i - (n - 1) / 2) * 2.4 * bend, y + length)
        stroke(a, [(lx, y), (knee[0] - 1.5, knee[1] - length * 0.2), knee, foot], thick, col)


def claw(a, x, y, size, col, top, bot, flip=False, open_=0.35):
    s = -1 if flip else 1
    stroke(a, [(x, y), (x + s * size * 0.4, y - size * 0.25)], size * 0.22, col)
    cx, cy = x + s * size * 0.75, y - size * 0.45
    m = blob(a, cx, cy, size * 0.45, size * 0.3, col, top=top, bot=bot)
    poly(a, [(cx + s * size * 0.2, cy - size * 0.2), (cx + s * size * 0.85, cy - size * (0.28 + open_ * 0.3)), (cx + s * size * 0.5, cy - size * 0.02)], col, top=top, bot=bot)
    poly(a, [(cx + s * size * 0.2, cy + size * 0.12), (cx + s * size * 0.8, cy + size * 0.1), (cx + s * size * 0.4, cy + size * 0.28)], shade(col, 0.9), top=top, bot=bot)


def crab(col, top, bot, w=64, h=42, claw_size=13, big_claw=None, spiky=False, leg_len=14, seed=1, pattern=None, legcol=None, eyes_long=False):
    a = Art(w, h)
    cx, cy = w / 2, h * 0.5
    legcol = legcol or shade(col, 0.85)
    for side in (-1, 1):
        for i in range(4):
            lx = cx + side * (6 + i * 3.2)
            stroke(a, [(lx, cy + 2), (lx + side * (5 + i * 1.3), cy - 1 + i * 2), (lx + side * (9 + i * 1.2), cy + leg_len - i * 1.5)], 1.6, legcol)
            if spiky:
                for k in range(3):
                    a.paint(a.ellipse_mask(lx + side * (3 + k * 2.2), cy + 1 + i * 1.5 - k * 0.4, 0.5, 0.5), "#f0e0d0")
    cs = claw_size
    claw(a, cx - w * 0.22, cy - 2, big_claw or cs, col, top, bot, flip=True)
    claw(a, cx + w * 0.22, cy - 2, cs, col, top, bot)
    shell = blob(a, cx, cy, w * 0.27, h * 0.22, col, top=top, bot=bot)
    if spiky:
        dots(a, R(seed), 30, cx - w * 0.25, cx + w * 0.25, cy - h * 0.2, cy + h * 0.1, 0.5, 1.0, "#f8d8c0", shell, 0.9)
    if pattern:
        pattern(a, cx, cy, shell)
    gl = []
    for side in (-1, 1):
        ex = cx + side * 4
        stalk = 5 if eyes_long else 2.5
        stroke(a, [(ex, cy - h * 0.18), (ex + side * 0.5, cy - h * 0.18 - stalk)], 1.0, shade(col, 0.8))
        gl.append(eye(a, ex + side * 0.5, cy - h * 0.18 - stalk - 0.5, 1.3, iris="#111", pupil="#111", ring="#111"))
    return a.finish(glints=gl)


ART["crab"] = lambda: crab("#e45b3b", "#f88a5a", "#a72e2a", 60, 40, 12)
ART["mudcrab"] = lambda: crab("#4a6a4c", "#79916a", "#2e4436", 72, 46, 16, legcol="#53794c")
ART["bluecrab"] = lambda: crab("#5a8a94", "#8ab4b0", "#315b74", 74, 42, 13, legcol="#3a8ec4",
                               pattern=lambda a, x, y, m: (poly(a, [(x - 22, y), (x - 26, y - 1), (x - 20, y + 2)], "#7da9a4"), poly(a, [(x + 22, y), (x + 26, y - 1), (x + 20, y + 2)], "#7da9a4")))
ART["fiddlercrab"] = lambda: crab("#d68c50", "#f0b07a", "#815335", 62, 44, 6, big_claw=19, eyes_long=True, legcol="#c07a48")
ART["kingcrab"] = lambda: crab("#c85a3c", "#e8885a", "#7a2a22", 90, 58, 15, spiky=True, leg_len=22, legcol="#b24732")


@reg("hermitcrab")
def hermitcrab():
    a = Art(56, 46)
    shell = blob(a, 32, 22, 17, 15, "#f0d4a8", top="#fff0d0", bot="#b8946a")
    spiral = [(33 + (1.5 + t * 1.8) * math.cos(t), 21 + (1.5 + t * 1.8) * math.sin(t)) for t in np.linspace(0, 8.2, 40)]
    stroke(a, spiral, 1.4, "#b65b37", 0.85, clip=shell)
    for i in range(3):
        stroke(a, [(18, 28 + i), (12 - i * 2, 34 + i * 3)], 1.6, "#c08050")
    claw(a, 17, 24, 11, "#d3ad79", "#f0d0a0", "#866742", flip=True)
    stroke(a, [(17, 19), (12, 12)], 0.8, "#866742")
    g = eye(a, 12, 12, 1.3, iris="#111", pupil="#111", ring="#111")
    stroke(a, [(15, 20), (6, 14)], 0.5, "#b65b37")
    return a.finish(glints=[g])


def crayfish(col, top, bot, L=72, h=36, claws=True, spiny=False, antenna=1.0, legcol=None, pattern=None, mantis=False):
    a = Art(L + 12, h)
    cy = h * 0.5
    x0 = 18
    legcol = legcol or shade(col, 0.85)
    for i in range(4):
        lx = x0 + 10 + i * 3.2
        stroke(a, [(lx, cy + 2), (lx + 1, cy + 7), (lx - 1, cy + 11)], 1.0, legcol)
    # tail fan
    tx = x0 + L * 0.85
    for k, dy in enumerate((-5, 0, 5)):
        poly(a, [(tx, cy - 1), (tx + 9, cy + dy - 3), (tx + 10, cy + dy + 3), (tx, cy + 2)], shade(col, 0.95), top=top, bot=bot)
    # abdomen segments
    for i in range(6):
        sx = x0 + L * 0.38 + i * L * 0.08
        blob(a, sx, cy + 0.5, L * 0.06, h * 0.15 - i * 0.3, col, top=top, bot=bot)
    cara = blob(a, x0 + L * 0.2, cy, L * 0.2, h * 0.19, col, top=top, bot=bot)
    if spiny:
        dots(a, R(3), 26, x0, x0 + L * 0.4, cy - h * 0.18, cy + h * 0.1, 0.4, 0.8, "#f8e0b8", cara, 0.9)
    if pattern:
        pattern(a, x0, cy, cara)
    stroke(a, [(x0 + 2, cy - 1), (x0 - 4, cy - 2)], 1.2, col)            # rostrum
    a_len = 26 * antenna
    stroke(a, [(x0, cy - 2), (x0 - a_len * 0.4, cy - 8), (x0 - a_len * 0.2, cy - 14), (x0 + a_len * 0.4, cy - 17)], 0.7, shade(col, 0.8))
    stroke(a, [(x0, cy - 1), (x0 - a_len * 0.5, cy - 5), (x0 - a_len * 0.6, cy - 11)], 0.6, shade(col, 0.8))
    if claws and not mantis:
        claw(a, x0 + 4, cy + 3, 12 if not spiny else 0.1, col, top, bot, flip=True, open_=0.5)
    if mantis:
        stroke(a, [(x0 + 3, cy + 3), (x0 - 3, cy + 6), (x0 + 3, cy + 9)], 2.0, "#e86245")
        poly(a, [(x0 + 3, cy + 9), (x0 - 4, cy + 10), (x0 + 3, cy + 11)], "#e86245")
    g = eye(a, x0 + 1, cy - 4, 1.4, iris="#111", pupil="#111", ring="#111")
    return a.finish(glints=[g])


ART["crayfish"] = lambda: crayfish("#c86f43", "#e8955e", "#893b27", 64, 34)
ART["redswampcrawfish"] = lambda: crayfish("#d74b31", "#f07a52", "#8d2424", 62, 34, pattern=lambda a, x, y, m: dots(a, R(4), 20, x, x + 30, y - 6, y + 4, 0.4, 0.7, "#5f2820", m, 0.9))
ART["signalcrawfish"] = lambda: crayfish("#9a7152", "#bd9473", "#544337", 66, 34, pattern=lambda a, x, y, m: a.paint(a.ellipse_mask(x - 2, y + 4, 2.2, 1.2), "#f0f0e8"))
ART["bluecrawfish"] = lambda: crayfish("#4689e0", "#7ab0f0", "#25468a", 62, 34)
ART["lobster"] = lambda: crayfish("#3a5a4c", "#58796a", "#203a30", 94, 44, legcol="#476c58")
ART["spinylobster"] = lambda: crayfish("#cb8055", "#e8a676", "#8e4533", 94, 44, claws=False, spiny=True, antenna=1.8)
ART["mantisshrimp"] = lambda: crayfish("#4aa878", "#7ebf6f", "#307e68", 70, 32, claws=False, mantis=True, antenna=0.7,
                                       pattern=lambda a, x, y, m: dots(a, R(9), 14, x, x + 40, y - 5, y + 5, 0.5, 0.9, "#e86245", m, 0.8))


def shrimp(col, top, bot, L=56, h=30, translucent=False, stripe=None, antenna=1.2, fan_col=None):
    a = Art(L + 14, h)
    cy = h * 0.5
    x0 = 12
    pts = [(x0 + L * t, cy - math.sin(t * math.pi) * h * 0.18 + t * h * 0.15) for t in np.linspace(0, 0.9, 14)]
    wid = [h * 0.17 * (1 - 0.6 * t) + 0.8 for t in np.linspace(0, 1, 14)]
    for i in range(5):
        x, y = pts[3 + i]
        stroke(a, [(x, y + wid[3 + i] - 0.5), (x - 1, y + wid[3 + i] + 4)], 0.8, shade(col, 0.85))
    tx, ty = pts[-1]
    poly(a, [(tx - 1, ty - 1), (tx + 8, ty - 4), (tx + 9, ty + 4), (tx - 1, ty + 2)], fan_col or shade(col, 0.95), top=top, bot=bot)
    body = tube(a, pts, wid, col, top=top, bot=bot)
    for i in range(2, 13, 2):
        x, y = pts[i]
        stroke(a, [(x, y - wid[i]), (x + 0.6, y + wid[i])], 0.6, shade(col, 0.7), 0.6, clip=body)
    if stripe:
        stroke(a, [(x, y - wid[k] * 0.9) for k, (x, y) in enumerate(pts)], 1.0, stripe, 0.9, clip=body)
    stroke(a, [(x0 - 1, cy - 1), (x0 - 6, cy - 3)], 0.9, shade(col, 0.9))
    stroke(a, [(x0, cy - 1), (x0 - 10 * antenna, cy - 8), (x0 - 2, cy - 13), (x0 + 16 * antenna, cy - 14)], 0.5, shade(col, 0.75))
    stroke(a, [(x0, cy), (x0 - 12 * antenna, cy + 2), (x0 - 16 * antenna, cy - 4)], 0.5, shade(col, 0.75))
    g = eye(a, x0 + 2, cy - 2.5, 1.4, iris="#111", pupil="#111", ring="#222")
    return a.finish(glints=[g])


ART["freshshrimp"] = lambda: shrimp("#c8c0a4", "#e6e0cc", "#817b58", 48, 26)
ART["seashrimp"] = lambda: shrimp("#f3a38b", "#fcd0b8", "#c96c62", 60, 30)
ART["krill"] = lambda: shrimp("#f0a8a4", "#fce0d4", "#c76f76", 34, 18, antenna=0.7)
ART["cherryshrimp"] = lambda: shrimp("#ec4b45", "#f88a7a", "#9c272d", 36, 20, antenna=0.8)
ART["bambooshrimp"] = lambda: shrimp("#b8956b", "#e4c5a0", "#89623d", 48, 26, stripe="#f0e0c0", antenna=0.6)


@reg("horseshoecrab")
def horseshoecrab():
    a = Art(84, 40)
    stroke(a, [(54, 20), (82, 21)], 2.2, "#5f5539")                   # telson
    poly(a, [(36, 12), (58, 14), (60, 20), (58, 27), (36, 28)], "#8a7448", top="#a89060", bot="#5f5539")
    m = a.mask(lambda d, s: d.pieslice([4 * s, 4 * s, 44 * s, 36 * s], 90, 270, fill=255))
    m = np.maximum(m, a.poly_mask([(24, 4), (40, 6), (40, 34), (24, 36)]))
    a.paint(m, grad_v(a, 4, 36, "#b8a06a", "#9a8250", "#5f5539"))
    stroke(a, [(10, 20), (38, 20)], 0.8, "#6a5a3a", 0.7, clip=m)
    stroke(a, [(18, 9), (34, 10)], 0.8, "#6a5a3a", 0.6, clip=m)
    stroke(a, [(18, 31), (34, 30)], 0.8, "#6a5a3a", 0.6, clip=m)
    g1 = eye(a, 22, 12, 1.2, iris="#222", pupil="#111")
    g2 = eye(a, 22, 28, 1.2, iris="#222", pupil="#111")
    return a.finish(glints=[g1, g2])


# --------------------------------------------------- sea creatures --

@reg("jellyfish")
def jellyfish():
    a = Art(44, 60)
    for i in range(7):
        x = 8 + i * 4.6
        stroke(a, [(x, 18)] + [(x + math.sin(k * 0.8 + i) * 2.2, 18 + k * 5.2) for k in range(1, 8)], 0.9, "#c5bafa", 0.85)
    for i in range(3):
        x = 16 + i * 6
        tube(a, [(x, 18)] + [(x + math.sin(k * 0.6 + i) * 3, 18 + k * 3.4) for k in range(1, 8)], [2.2, 2.0, 1.8, 1.6, 1.4, 1.2, 1.0, 0.8], "#f2dafa", top="#ffffff", bot="#a393e0")
    bell = a.mask(lambda d, s: d.pieslice([4 * s, 2 * s, 40 * s, 34 * s], 180, 360, fill=255))
    bell = np.maximum(bell, a.ellipse_mask(22, 17, 18, 3.2))
    a.paint(bell, grad_v(a, 2, 20, "#f2e4ff", "#c5bafa", "#777dc4"), 0.92)
    for i in range(4):
        a.paint(a.ellipse_mask(13 + i * 6, 11, 2.2, 2.6), "#e0a0f0", 0.75, clip=bell)
    return a.finish()


@reg("starfish")
def starfish():
    a = Art(48, 46)
    cx, cy = 24, 24
    pts = []
    for k in range(10):
        ang = -math.pi / 2 + k * math.pi / 5
        r = 21 if k % 2 == 0 else 8
        pts.append((cx + r * math.cos(ang), cy + r * math.sin(ang)))
    m = poly(a, pts, "#f18a45", top="#ffb070", bot="#b84d2e")
    dots(a, R(2), 40, 4, 44, 4, 44, 0.5, 0.9, "#ffd8a0", m, 0.9)
    for k in range(5):
        ang = -math.pi / 2 + k * 2 * math.pi / 5
        stroke(a, [(cx, cy), (cx + 16 * math.cos(ang), cy + 16 * math.sin(ang))], 1.2, "#c85a30", 0.5, clip=m)
    return a.finish()


@reg("sanddollar")
def sanddollar():
    a = Art(44, 44)
    m = blob(a, 22, 22, 20, 20, "#d8cbb4", top="#f5edd8", bot="#9a8976")
    for k in range(5):
        ang = -math.pi / 2 + k * 2 * math.pi / 5
        pet = a.ellipse_mask(22 + 7 * math.cos(ang), 22 + 7 * math.sin(ang), 2.2 + 1.6 * abs(math.cos(ang)), 2.2 + 1.6 * abs(math.sin(ang)))
        a.paint(pet, "#b8a888", 0.8)
        dots(a, R(k), 6, 22 + 7 * math.cos(ang) - 3, 22 + 7 * math.cos(ang) + 3, 22 + 7 * math.sin(ang) - 3, 22 + 7 * math.sin(ang) + 3, 0.3, 0.5, "#8a7a62", pet, 0.9)
    for k in range(5):
        ang = -math.pi / 2 + (k + 0.5) * 2 * math.pi / 5
        a.paint(a.ellipse_mask(22 + 14 * math.cos(ang), 22 + 14 * math.sin(ang), 0.9, 2.2), "#9a8976", clip=m)
    return a.finish()


@reg("seaurchin")
def seaurchin():
    a = Art(50, 46)
    cx, cy = 25, 26
    for k in range(34):
        ang = math.pi * (1.05 + k / 33 * 0.9) if k < 28 else math.pi * (0.1 + (k - 28) * 0.14)
        ang = -math.pi + k * 2 * math.pi / 34
        stroke(a, [(cx, cy), (cx + 22 * math.cos(ang), cy + 18 * math.sin(ang))], 0.9, "#72558b" if k % 2 else "#88659f")
    m = blob(a, cx, cy, 12, 10, "#88659f", top="#b090c8", bot="#453058")
    dots(a, R(3), 30, cx - 11, cx + 11, cy - 9, cy + 9, 0.4, 0.7, "#c5a8cf", m, 0.9)
    return a.finish()


@reg("seacucumber")
def seacucumber():
    a = Art(72, 30)
    pts = [(6 + t * 60, 16 + math.sin(t * 3.0) * 2.5) for t in np.linspace(0, 1, 16)]
    m = tube(a, pts, [6, 8, 9, 9.5, 9.5, 9.5, 9.2, 9, 8.8, 8.5, 8, 7.6, 7, 6.4, 5.6, 4.6], "#92795c", top="#b0987a", bot="#51453a")
    rng = R(5)
    for (x, y) in pts[1::1]:
        for _ in range(2):
            px, py = x + rng.uniform(-2, 2), y - rng.uniform(3, 8)
            a.paint(a.poly_mask([(px - 1, py + 1.6), (px, py - 1.6), (px + 1, py + 1.6)]), "#c9b398", clip=None)
    dots(a, rng, 30, 6, 66, 8, 24, 0.5, 1.0, "#6a5644", m, 0.8)
    for i in range(6):
        stroke(a, [(5, 16), (1 - i * 0.4, 10 + i * 2.6)], 0.8, "#c9b398")
    return a.finish()


@reg("nudibranch")
def nudibranch():
    a = Art(58, 30)
    pts = [(6 + t * 46, 18 - math.sin(t * math.pi) * 3) for t in np.linspace(0, 1, 14)]
    m = tube(a, pts, [4, 5.4, 6, 6.2, 6.2, 6, 5.8, 5.4, 5, 4.4, 3.8, 3.0, 2.2, 1.4], "#8e71d3", top="#b098f0", bot="#6638a0")
    stroke(a, [(x, y - 3) for x, y in pts[1:12]], 1.2, "#f8dc72", clip=m)
    stroke(a, [(x, y + 4) for x, y in pts[1:13]], 1.4, "#f5a835")
    for i in range(7):
        x, y = pts[7] if i < 1 else (pts[7][0] + math.cos(i) * 2, pts[7][1])
        stroke(a, [(pts[8][0], pts[8][1] - 4), (pts[8][0] - 4 + i * 1.4, pts[8][1] - 10 - (i % 2) * 2)], 1.0, "#f5a835")
    stroke(a, [(pts[1][0], pts[1][1] - 4), (pts[1][0] - 2, pts[1][1] - 10)], 1.2, "#e0c2f8")
    stroke(a, [(pts[2][0] + 1, pts[2][1] - 4), (pts[2][0] + 1, pts[2][1] - 10)], 1.2, "#e0c2f8")
    return a.finish()


# ----------------------------------------------------------- shells --

def snail(shell, body, w=52, h=40, ramshorn=False, conch=False, stripe=None):
    a = Art(w, h)
    # foot
    tube(a, [(4, h - 8), (w * 0.45, h - 7), (w - 6, h - 9)], [3.2, 4.0, 3.0], body)
    stroke(a, [(7, h - 10), (3, h - 18)], 0.9, body)
    stroke(a, [(10, h - 10), (8, h - 18)], 0.9, body)
    gl = [eye(a, 3, h - 18.5, 0.9, iris="#111", pupil="#111"), eye(a, 8, h - 18.5, 0.9, iris="#111", pupil="#111")]
    cx, cy = w * 0.56, h * 0.45
    if conch:
        pts = [(w * 0.22, h * 0.62), (w * 0.4, h * 0.2), (w * 0.62, h * 0.1), (w * 0.86, h * 0.24), (w * 0.96, h * 0.5), (w * 0.8, h * 0.72), (w * 0.4, h * 0.76)]
        m = poly(a, pts, shell, top=shade(shell, 1.25), bot=shade(shell, 0.7))
        for i in range(5):
            poly(a, [(w * (0.45 + i * 0.1), h * 0.16 - i * 0.2), (w * (0.48 + i * 0.1), h * 0.02), (w * (0.52 + i * 0.1), h * 0.16)], shell)
        a.paint(a.ellipse_mask(w * 0.36, h * 0.52, w * 0.12, h * 0.16), "#f8c8c0", clip=m)
        return a.finish(glints=gl)
    r = min(w, h) * 0.38
    m = blob(a, cx, cy, r, r, shell, top=shade(shell, 1.25), bot=shade(shell, 0.7))
    turns = 3.2 if ramshorn else 2.4
    spiral = [(cx + (r * 0.95) * (1 - t / (turns * 6.3)) * math.cos(t + 1.2), cy + (r * 0.95) * (1 - t / (turns * 6.3)) * math.sin(t + 1.2)) for t in np.linspace(0, turns * 6.3, 80)]
    stroke(a, spiral, 1.0, stripe or shade(shell, 0.55), 0.9, clip=m)
    if not ramshorn:
        poly(a, [(cx + r * 0.2, cy - r * 0.7), (cx + r * 0.55, cy - r * 1.45), (cx + r * 0.8, cy - r * 0.55)], shell, top=shade(shell, 1.25))
    return a.finish(glints=gl)


ART["pondsnail"] = lambda: snail("#a08550", "#c8b088", 48, 44)
ART["ramshorn"] = lambda: snail("#d98a50", "#e8b090", 50, 40, ramshorn=True, stripe="#884433")
ART["conch"] = lambda: snail("#e8b090", "#d79c77", 66, 44, conch=True)


@reg("abalone")
def abalone():
    a = Art(60, 34)
    m = blob(a, 30, 18, 27, 14, "#638d83", top="#9ac0b0", bot="#385b58")
    for i in range(7):
        a.paint(a.ellipse_mask(10 + i * 6.5, 13 - math.sin(i * 0.5) * 2, 1.4, 1.4), "#2a4a48", clip=m)
    for k in range(5):
        stroke(a, [(6 + k * 3, 22), (54 - k * 2, 9 + k * 3)], 0.8, "#c8e0e8", 0.45, clip=m)
    a.paint(a.ellipse_mask(30, 28, 24, 4), "#e0c8f0", 0.9)
    return a.finish()


def bivalve(col, top, bot, w=52, h=40, ribs=7, fan=False, pearl=False, rough=False, long_=False):
    a = Art(w, h)
    cx, cy = w / 2, h * 0.55
    if fan:
        pts = [(cx, h - 4)] + [(cx + (w * 0.48) * math.cos(ang), h * 0.6 + (h * 0.55) * math.sin(ang)) for ang in np.linspace(-math.pi * 0.95, -math.pi * 0.05, 24)]
        m = poly(a, pts, col, top=top, bot=bot)
        poly(a, [(cx - 9, h - 6), (cx - 13, h - 1), (cx + 13, h - 1), (cx + 9, h - 6)], col, top=top, bot=bot)
        for i in range(ribs):
            ang = -math.pi * 0.92 + i * math.pi * 0.84 / (ribs - 1)
            stroke(a, [(cx, h - 4), (cx + w * 0.5 * math.cos(ang), h * 0.6 + h * 0.55 * math.sin(ang))], 1.4, shade(col, 0.72), 0.8, clip=m)
        return a.finish()
    if long_:
        m = a.poly_mask([(4, cy + 4), (w * 0.3, cy - h * 0.35), (w - 4, cy - h * 0.25), (w - 6, cy + h * 0.2), (w * 0.4, cy + h * 0.3)])
        a.paint(m, grad_v(a, cy - h * 0.35, cy + h * 0.3, top, col, bot))
        for i in range(4):
            stroke(a, [(8 + i * 2, cy + 2), (w - 8 - i * 3, cy - h * 0.2 + i * 2.6)], 0.8, "#6a8aa0", 0.5, clip=m)
        return a.finish()
    m = blob(a, cx, cy, w * 0.46, h * 0.4, col, top=top, bot=bot)
    if rough:
        dots(a, R(2), 30, 2, w, 2, h, 1.0, 2.6, shade(col, 0.8), m, 0.7)
        dots(a, R(3), 20, 2, w, 2, h, 0.8, 1.6, shade(col, 1.2), m, 0.6)
    for i in range(ribs):
        r = (i + 1) / (ribs + 1)
        stroke(a, [(cx + w * 0.46 * r * math.cos(t), cy + h * 0.4 * r * math.sin(t) + h * 0.1 * (1 - r)) for t in np.linspace(math.pi * 1.05, math.pi * 1.95, 12)], 0.7, shade(col, 0.72), 0.7, clip=m)
    stroke(a, [(cx - w * 0.44, cy + h * 0.1), (cx + w * 0.44, cy + h * 0.1)], 1.0, shade(col, 0.55), 0.9, clip=m)
    if pearl:
        blob(a, cx, cy + h * 0.18, 3.2, 3.2, "#f4f0f8", top="#ffffff", bot="#c8c0d8")
    poly(a, [(cx - 5, cy - h * 0.38), (cx, cy - h * 0.46), (cx + 5, cy - h * 0.38)], shade(col, 0.85))
    return a.finish()


ART["freshclam"] = lambda: bivalve("#a18b67", "#c8b08a", "#5c4b35", 46, 36, 5)
ART["clam"] = lambda: bivalve("#cbbd9e", "#f6ead3", "#76684f", 50, 40, 6)
ART["oyster"] = lambda: bivalve("#a8a394", "#d8d0c0", "#55544d", 54, 40, 3, rough=True, pearl=True)
ART["mussel"] = lambda: bivalve("#303d4a", "#5a7090", "#1a2430", 58, 30, long_=True)
ART["scallop"] = lambda: bivalve("#eaa78a", "#f9e1b8", "#a85f50", 54, 46, 9, fan=True)


# ------------------------------------------------------- amphibians --

def frog(col, top, bot, belly, w=60, h=44, spots=None, eye_col="#e8c040", bumpy=False, red_eye=False, seed=1):
    a = Art(w, h)
    cx, cy = w * 0.52, h * 0.55
    # back leg
    tube(a, [(cx + w * 0.22, cy + 2), (cx + w * 0.38, cy + h * 0.22), (cx + w * 0.1, cy + h * 0.34), (cx - w * 0.04, cy + h * 0.36)], [6, 5, 3, 2.2], col, top=top, bot=bot)
    for k in range(3):
        stroke(a, [(cx - w * 0.04, cy + h * 0.36), (cx - w * 0.13 - k * 1.2, cy + h * 0.33 + k * 2)], 1.0, col)
    body = a.poly_mask([(cx - w * 0.38, cy - h * 0.12), (cx - w * 0.2, cy - h * 0.3), (cx + w * 0.15, cy - h * 0.26), (cx + w * 0.38, cy), (cx + w * 0.28, cy + h * 0.24), (cx - w * 0.1, cy + h * 0.26), (cx - w * 0.36, cy + h * 0.08)])
    a.paint(body, grad_v(a, cy - h * 0.3, cy + h * 0.26, top, col, belly))
    rng = R(seed)
    if spots:
        dots(a, rng, 12, cx - w * 0.3, cx + w * 0.35, cy - h * 0.28, cy + h * 0.05, 1.2, 2.4, spots, body, 0.85)
    if bumpy:
        dots(a, rng, 26, cx - w * 0.3, cx + w * 0.35, cy - h * 0.28, cy + h * 0.1, 0.6, 1.2, shade(col, 0.7), body, 0.8)
    # front leg
    tube(a, [(cx - w * 0.16, cy + h * 0.08), (cx - w * 0.2, cy + h * 0.32)], [2.6, 2.0], col, top=top, bot=bot)
    for k in range(3):
        a.paint(a.ellipse_mask(cx - w * 0.24 + k * 2, cy + h * 0.34, 1.0, 0.8), shade(col, 1.1))
    stroke(a, [(cx - w * 0.36, cy + h * 0.04), (cx - w * 0.12, cy + h * 0.06)], 0.8, shade(col, 0.5))
    ex, ey = cx - w * 0.2, cy - h * 0.28
    blob(a, ex, ey + 1, 4.4, 4.0, col, top=top, bot=bot)
    g = eye(a, ex, ey, 3.0, iris="#d8283a" if red_eye else eye_col, pupil="#111")
    if not red_eye:
        a.paint(a.ellipse_mask(ex - 0.3, ey, 2.4, 1.0), "#111")
    return a.finish(glints=[g])


ART["bullfrog"] = lambda: frog("#5e8e40", "#75a34d", "#35542e", "#e6d08b", 66, 48, spots="#354c30")
ART["treefrog"] = lambda: frog("#5ab83a", "#8ae05a", "#326a30", "#f2e7a1", 52, 40, red_eye=True)
ART["toad"] = lambda: frog("#8a6e44", "#ab9060", "#59482e", "#d8c298", 60, 44, bumpy=True)


@reg("tadpole")
def tadpole():
    a = Art(46, 22)
    pts = [(14 + t * 30, 11 + math.sin(t * 7) * 2.6 * t) for t in np.linspace(0, 1, 14)]
    stroke(a, pts, 4.0, "#8aa070", 0.8)
    tube(a, pts, [3.0 * (1 - t) + 0.6 for t in np.linspace(0, 1, 14)], "#5a6a40")
    m = blob(a, 11, 11, 8, 6.5, "#405138", top="#73864a", bot="#2e3a28")
    dots(a, R(1), 8, 4, 18, 5, 17, 0.5, 1.0, "#7a8a5a", m, 0.8)
    g = eye(a, 7, 9, 1.4, iris="#e0d080")
    return a.finish(glints=[g])


def salamander(col, top, bot, w=80, h=30, gills=None, spots=None, wide_head=False, flat=False, belly=None, legs_=True, seed=1, eye_r=1.4):
    a = Art(w, h)
    cy = h * 0.5
    pts = [(6 + t * (w - 10), cy + math.sin(t * 5) * 1.5 * t) for t in np.linspace(0, 1, 20)]
    wid = []
    for t in np.linspace(0, 1, 20):
        if t < 0.15:
            r = h * (0.2 if not wide_head else 0.24)
        elif t < 0.55:
            r = h * (0.2 if not flat else 0.22)
        else:
            r = h * 0.2 * (1 - (t - 0.55) / 0.45 * 0.9)
        wid.append(r + 0.5)
    stroke(a, [(x, y - r) for (x, y), r in zip(pts[11:], wid[11:])], 2.4, shade(col, 0.9), 0.9)
    stroke(a, [(x, y + r) for (x, y), r in zip(pts[12:], wid[12:])], 2.0, shade(col, 0.9), 0.9)
    if legs_:
        for k in (5, 11):
            x, y = pts[k]
            tube(a, [(x, y + wid[k] - 1), (x - 3, y + wid[k] + 4), (x - 5, y + wid[k] + 5)], [2.0, 1.6, 1.3], col, top=top, bot=bot)
    gill_later = []
    if gills:
        x, y = pts[3]
        for i, ang in enumerate((-1.35, -0.85, -0.35)):
            sy0 = y - wid[3] * 0.4 + i * 2.2
            end = (x + 4 + 12 * math.cos(ang), sy0 - 1 + 12 * math.sin(ang) - wid[3] * 0.4)
            gill_later.append(((x + 2, sy0), end))
    m = tube(a, pts, wid, col, top=top, bot=bot)
    for (sx, sy), (ex_, ey_) in gill_later:
        stroke(a, [(sx, sy), (ex_, ey_)], 1.8, gills)
        for k in range(1, 5):
            px, py = sx + (ex_ - sx) * k / 5, sy + (ey_ - sy) * k / 5
            stroke(a, [(px, py), (px - 1.6, py - 1.4)], 0.8, shade(gills, 1.15))
            stroke(a, [(px, py), (px + 1.6, py - 1.2)], 0.8, shade(gills, 1.15))
    if belly:
        stroke(a, [(x, y + r * 0.6) for (x, y), r in zip(pts[2:], wid[2:])], h * 0.12, belly, 0.9, clip=m)
    if spots:
        dots(a, R(seed), 26, 6, w - 10, cy - h * 0.25, cy + h * 0.15, 0.6, 1.4, spots, m, 0.85)
    stroke(a, [(pts[0][0] + 0.5, pts[0][1] + 1.2), (pts[2][0], pts[2][1] + 1.6)], 0.7, shade(col, 0.45))
    g = eye(a, pts[1][0] + 1, pts[1][1] - wid[1] * 0.45, eye_r, iris="#222", pupil="#111")
    return a.finish(glints=[g])


ART["axolotl"] = lambda: salamander("#f5bfcc", "#ffe3dc", "#d4839d", 70, 34, gills="#e5678b", wide_head=True)
ART["newt"] = lambda: salamander("#7a7a4a", "#959a5a", "#51492b", 64, 22, spots="#3e422a", belly="#f6b34b")
ART["mudpuppy"] = lambda: salamander("#9c7758", "#b89070", "#5d4634", 78, 32, gills="#9c5440", spots="#503a29", wide_head=True)
ART["japanesegiantsalamander"] = lambda: salamander("#7a6448", "#9a8260", "#4a3e2e", 110, 32, spots="#3b3026", wide_head=True, flat=True, eye_r=1.0, seed=4)
ART["sirensalamander"] = lambda: salamander("#5e6e4e", "#7a8a62", "#394536", 96, 22, gills="#b0705a", legs_=False, spots="#42523e")


# -------------------------------------------------------- reptiles ---

def croc(col, top, bot, belly, L=118, h=34, snout=0.2, broad=False, spots=None, scutes_col=None, mossy=False, glow=None, seed=1):
    a = Art(L + 6, h)
    cy = h * 0.46
    x0 = 3
    body = []
    wid = []
    for t in np.linspace(0, 1, 30):
        x = x0 + t * L
        y = cy + (math.sin(t * 3 + 1) * 1.5 if t > 0.5 else 0)
        if t < snout:
            r = h * (0.08 + 0.06 * t / snout) * (1.3 if broad else 1)
        elif t < snout + 0.08:
            r = h * 0.16
        elif t < 0.55:
            r = h * 0.22
        else:
            r = h * 0.22 * (1 - (t - 0.55) / 0.45 * 0.92)
        body.append((x, y)); wid.append(max(r, 0.8))
    for k in (int(30 * (snout + 0.14)), int(30 * 0.5)):
        x, y = body[k]
        for dx in (-1.5, 2.5):
            tube(a, [(x + dx, y + wid[k] - 1), (x + dx - 2, y + wid[k] + 5), (x + dx - 4, y + wid[k] + 6)], [2.4, 2.0, 1.6], shade(col, 0.85 if dx > 0 else 1.0), top=top, bot=bot)
    m = tube(a, body, wid, col, top=top, bot=bot)
    stroke(a, [(x, y + r * 0.65) for (x, y), r in zip(body[2:], wid[2:])], h * 0.08, belly, 0.85, clip=m)
    for k in range(int(30 * (snout + 0.1)), 29):
        x, y = body[k]
        a.paint(a.poly_mask([(x - 1.2, y - wid[k] + 0.6), (x, y - wid[k] - 1.6), (x + 1.2, y - wid[k] + 0.6)]), scutes_col or shade(col, 0.7))
    if spots:
        dots(a, R(seed), 30, x0, x0 + L, cy - h * 0.2, cy + h * 0.15, 0.5, 1.2, spots, m, 0.8)
    if mossy:
        dots(a, R(seed + 1), 40, x0 + L * 0.2, x0 + L * 0.9, cy - h * 0.25, cy - h * 0.05, 0.8, 1.8, "#7ab84a", m, 0.75)
    # jaw line and teeth
    jx = body[int(30 * (snout + 0.06))][0]
    stroke(a, [(x0 + 1, cy + 1), (jx, cy + 1.6)], 0.8, shade(col, 0.4))
    for i in range(int((jx - x0) / 3)):
        a.paint(a.poly_mask([(x0 + 2 + i * 3, cy + 1), (x0 + 2.8 + i * 3, cy + 2.6), (x0 + 3.6 + i * 3, cy + 1)]), "#f8f4e0")
    ex = x0 + L * (snout + 0.03)
    blob(a, ex, cy - wid[int(30 * snout)] - 0.4, 2.6, 2.0, col, top=top)
    g = eye(a, ex, cy - wid[int(30 * snout)] - 0.8, 1.5, iris=glow or "#d8c040", pupil="#111")
    return a.finish(glints=[g])


ART["alligator"] = lambda: croc("#4a5e3e", "#68784b", "#2a3a24", "#c4b990", 116, 32, snout=0.16, broad=True)
ART["crocodile"] = lambda: croc("#717a46", "#8a9058", "#4a5233", "#d5c68e", 120, 32, snout=0.2, spots="#3e482d")
ART["caiman"] = lambda: croc("#5a7a48", "#74965a", "#3c5130", "#d9d6a4", 96, 28, snout=0.16, spots="#34442d", seed=3)
ART["swampguardian"] = lambda: croc("#2e5a4c", "#4a7a64", "#1c3a32", "#cbe0aa", 124, 40, snout=0.18, broad=True, mossy=True, glow="#9af07a", scutes_col="#2a4a3c", seed=5)


# --------------------------------------------------------- mammals ---

def sea_mammal(col, top, bot, belly, L=96, h=36, kind="dolphin", seed=1, extras=None, eye_y=0.42, pad=3):
    a = Art(L + 7 + pad, h)
    cy = h * 0.48
    x0 = pad
    pts, wid = [], []
    shapes = {
        "dolphin": (0.06, 0.32, 0.22),
        "whale": (0.0, 0.3, 0.34),
        "orca": (0.02, 0.3, 0.26),
        "seal": (0.0, 0.35, 0.28),
        "manatee": (0.0, 0.4, 0.34),
        "narwhal": (0.0, 0.32, 0.24),
    }
    beak, peak, hh = shapes[kind]
    for t in np.linspace(0, 1, 34):
        x = x0 + t * L
        if t < beak:
            r = h * 0.06
        elif t < peak:
            k = (t - beak) / (peak - beak)
            r = h * hh * (0.45 + 0.55 * math.sin(k * math.pi / 2)) if kind not in ("whale",) else h * hh * (0.85 + 0.15 * k)
        else:
            k = (t - peak) / (1 - peak)
            r = h * hh * (1 - k ** 1.5 * 0.88)
        pts.append((x, cy + (t - 0.5) * (-2 if kind == "seal" else 0))); wid.append(max(r, 0.8))
    tx, ty = pts[-1]
    if kind in ("seal",):
        poly(a, [(tx - 1, ty - 1), (tx + 7, ty - 6), (tx + 8, ty), (tx + 7, ty + 6), (tx - 1, ty + 1)], shade(col, 0.85), top=top, bot=bot)
    elif kind == "manatee":
        blob(a, tx + 4, ty, 6, 7, col, top=top, bot=bot)
    else:
        poly(a, [(tx - 2, ty - 1), (tx + 6, ty - 8), (tx + 9, ty - 9), (tx + 5, ty), (tx + 9, ty + 9), (tx + 6, ty + 8), (tx - 2, ty + 1)], shade(col, 0.9), top=top, bot=bot)
    if kind in ("dolphin", "orca"):
        x, y = pts[15]
        poly(a, [(x - 4, y - wid[15] + 1), (x + 2, y - wid[15] - h * (0.32 if kind == "orca" else 0.2)), (x + 6, y - wid[15] + 1)], shade(col, 0.85), top=top, bot=bot)
    m = tube(a, pts, wid, col, top=top, bot=bot)
    stroke(a, [(x, y + r * 0.55) for (x, y), r in zip(pts[1:28], wid[1:28])], h * 0.16, belly, 0.95, clip=m)
    if kind == "orca":
        a.paint(a.ellipse_mask(pts[6][0] + 2, cy - wid[6] * 0.3, 4.2, 2.0), "#f3f6f4", clip=m)
        a.paint(a.ellipse_mask(pts[17][0], cy - wid[17] * 0.6, 4.0, 1.6), "#c8ccd0", 0.8, clip=m)
    # flipper
    fx, fy = pts[int(34 * (peak - 0.04))]
    if kind == "seal":
        poly(a, [(fx, fy + 2), (fx - 3, fy + h * 0.36), (fx + 4, fy + h * 0.34), (fx + 5, fy + 2)], shade(col, 0.8), top=top, bot=bot)
    else:
        poly(a, [(fx, fy + 2), (fx + 4, fy + h * 0.32), (fx + 8, fy + h * 0.3), (fx + 6, fy + 2)], shade(col, 0.8), top=top, bot=bot)
    if extras:
        extras(a, pts, wid, m)
    ex = x0 + L * (beak + (0.07 if kind != "whale" else 0.05))
    g = eye(a, ex, cy - h * (0.5 - eye_y) * 0.6, 1.5, iris="#222", pupil="#111")
    return a.finish(glints=[g])


ART["dolphin"] = lambda: sea_mammal("#6a88a2", "#8daac1", "#425a70", "#dce8ef", 98, 34, "dolphin",
                                    extras=lambda a, p, w, m: stroke(a, [(p[0][0] + 0.5, p[1][1] + 0.6), (p[4][0], p[4][1] + 1.6)], 0.7, "#2a3a4a"))
ART["orca"] = lambda: sea_mammal("#1a2230", "#2e3a4a", "#0e1420", "#f3f6f4", 108, 40, "orca")
ART["narwhal"] = lambda: sea_mammal("#8a9cae", "#a6bbc6", "#5a6a7e", "#e3ecee", 86, 34, "narwhal", pad=30,
                                    extras=lambda a, p, w, m: (stroke(a, [(p[1][0], p[1][1] + 0.5), (p[0][0] - 27, p[0][1] - 1.5)], 1.4, "#f4ecd8"),
                                                               [stroke(a, [(p[0][0] - 25 + k * 3, p[0][1] - 2.5), (p[0][0] - 24 + k * 3, p[0][1] + 0.5)], 0.4, "#b8a888") for k in range(8)],
                                                               dots(a, R(2), 30, p[4][0], p[28][0], p[4][1] - 10, p[4][1] + 2, 0.6, 1.2, "#56677a", m, 0.8)))
ART["seal"] = lambda: sea_mammal("#8a9294", "#a0a7a8", "#5e6468", "#e2d8c9", 74, 30, "seal",
                                 extras=lambda a, p, w, m: (dots(a, R(3), 20, p[6][0], p[28][0], p[6][1] - 8, p[6][1] + 2, 0.6, 1.2, "#4e555b", m, 0.8),
                                                            [stroke(a, [(p[1][0] + 1, p[1][1] + 1), (p[1][0] - 3, p[1][1] + k)], 0.4, "#e8e8e0") for k in (-1, 1, 3)]))
ART["manatee"] = lambda: sea_mammal("#7c8c81", "#9ca9a1", "#505e56", "#b8c2ba", 96, 40, "manatee",
                                    extras=lambda a, p, w, m: dots(a, R(4), 16, p[2][0], p[30][0], p[2][1] - 12, p[2][1] + 10, 0.8, 1.6, "#6a786e", m, 0.7))
def _sperm_head(a, p, w, m):
    x0, y = p[0]
    L = p[-1][0] - x0
    hd = a.poly_mask([(x0 + 2, y - w[8] * 0.95), (x0 + L * 0.38, y - w[10] * 1.0), (x0 + L * 0.38, y + w[10] * 0.4), (x0 + 2, y + w[8] * 0.55), (x0, y + w[8] * 0.2), (x0, y - w[8] * 0.7)])
    a.paint(hd, grad_v(a, y - w[8], y + w[8] * 0.6, "#ffffff", "#eef2f6", "#c8d0da"))
    stroke(a, [(x0 + 4, y + w[8] * 0.62), (x0 + L * 0.3, y + w[8] * 0.66)], 2.2, "#d0d8e0")


ART["mobydick"] = lambda: sea_mammal("#e8ecf0", "#ffffff", "#b8c0ca", "#d8dee6", 128, 52, "whale", eye_y=0.55,
                                     extras=lambda a, p, w, m: (_sperm_head(a, p, w, m),dots(a, R(5), 30, p[2][0], p[30][0], p[2][1] - 18, p[2][1] + 12, 0.6, 2.0, "#a8b0bc", m, 0.6),
                                                                stroke(a, [(p[0][0] + 1, p[0][1] + 8), (p[9][0], p[9][1] + 9)], 0.9, "#8a94a0"),
                                                                [stroke(a, [(p[k][0], p[k][1] - w[k] * 0.2), (p[k][0] + 4, p[k][1] + w[k] * 0.4)], 0.6, "#9aa2ae", 0.7, clip=m) for k in (12, 16, 21)]))


def narwhal_tusk(img_fn):
    def f():
        return img_fn()
    return f


@reg("walrus")
def walrus():
    a = Art(86, 46)
    cy = 26
    pts = [(10 + t * 70, cy + (0 if t < 0.3 else (t - 0.3) * 6)) for t in np.linspace(0, 1, 20)]
    wid = [11, 13, 14, 15, 15, 15, 14.5, 14, 13.5, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3]
    poly(a, [(78, cy + 4), (85, cy - 2), (86, cy + 8), (84, cy + 12)], "#846653")
    tube(a, [(26, cy + 6), (22, cy + 18), (16, cy + 20)], [4, 3.4, 2.6], "#846653")
    m = tube(a, pts, wid, "#9b7963", top="#b8957c", bot="#674b40")
    dots(a, R(4), 30, 12, 76, 14, 38, 0.6, 1.4, "#7a5a4a", m, 0.6)
    for k in range(6):
        stroke(a, [(4 + k * 0.8, cy + 2 + k * 0.6), (8, cy + 1)], 0.5, "#e9d6b9")
    blob(a, 8, cy + 3, 5, 3.6, "#b08a70")
    poly(a, [(6, cy + 5), (9, cy + 22), (11, cy + 22), (11, cy + 5)], "#f8f0e0", top="#ffffff", bot="#d8cfb8")
    g = eye(a, 12, cy - 4, 1.3, iris="#222", pupil="#111")
    return a.finish(glints=[g])


def otter(col, top, bot, belly, w=82, h=34, swim=False, tail_flat=False, seed=1, extra=None):
    a = Art(w, h)
    cy = h * 0.5
    pts = [(10 + t * (w - 14), cy + math.sin(t * 2.5) * 1.5) for t in np.linspace(0, 1, 22)]
    wid = []
    for t in np.linspace(0, 1, 22):
        if t < 0.15:
            r = h * 0.2
        elif t < 0.6:
            r = h * 0.24
        else:
            r = h * 0.24 * (1 - (t - 0.6) / 0.4 * 0.8)
        wid.append(r)
    for k in (5, 13):
        x, y = pts[k]
        tube(a, [(x, y + wid[k] - 1), (x - 2, y + wid[k] + 5), (x - 4, y + wid[k] + 6)], [2.6, 2.0, 1.8], shade(col, 0.85), top=top, bot=bot)
    if tail_flat:
        tx, ty = pts[-1]
        blob(a, tx + 2, ty, 8, 3.6, shade(col, 0.6), top=shade(col, 0.8), bot=shade(col, 0.4))
    m = tube(a, pts, wid, col, top=top, bot=bot)
    stroke(a, [(x, y + r * 0.55) for (x, y), r in zip(pts[0:12], wid[0:12])], h * 0.14, belly, 0.9, clip=m)
    hx, hy = pts[0]
    blob(a, hx + 3, hy - wid[0] - 0.5, 1.6, 1.6, col)
    if extra:
        extra(a, pts, wid, m)
    else:
        a.paint(a.ellipse_mask(hx - 1.5, hy + 0.5, 1.4, 1.2), "#1a1210")
        for k in (-1, 1, 2.5):
            stroke(a, [(hx, hy + 1.5), (hx - 5, hy + 1 + k)], 0.4, "#e8e0d0")
    g = eye(a, hx + 1, hy - wid[0] * 0.35, 1.3, iris="#111", pupil="#111")
    return a.finish(glints=[g])


ART["riverotter"] = lambda: otter("#7a5a3c", "#9c7751", "#503c2c", "#e7caa0", 84, 30)
ART["seaotter"] = lambda: otter("#6e5238", "#8d6b4b", "#49372c", "#e4d1aa", 76, 32,
                                extra=lambda a, p, w, m: (blob(a, p[0][0] + 1, p[0][1], 6, 5.6, "#e4d1aa", top="#f6ead0", bot="#b8a07a"),
                                                          a.paint(a.ellipse_mask(p[0][0] - 3.5, p[0][1] + 0.8, 1.4, 1.1), "#1a1210")))
ART["platypus"] = lambda: otter("#6a5240", "#977553", "#45362d", "#d8b991", 72, 30, tail_flat=True,
                                extra=lambda a, p, w, m: poly(a, [(p[0][0] + 2, p[0][1] - 2), (p[0][0] - 8, p[0][1] - 1.2), (p[0][0] - 9, p[0][1] + 1.6), (p[0][0] + 2, p[0][1] + 2.4)], "#3a3430", top="#5a524a", bot="#241e1a"))


@reg("hippo")
def hippo():
    a = Art(92, 56)
    for x in (24, 34, 62, 72):
        tube(a, [(x, 38), (x, 50)], [5, 4.6], "#837786", top="#a090a0", bot="#594f5e")
    m = blob(a, 52, 30, 36, 18, "#938395", top="#b4a4b6", bot="#655d72")
    stroke(a, [(22, 40), (80, 40)], 4, "#d6aeb5", 0.7, clip=m)
    head = blob(a, 16, 28, 14, 12, "#938395", top="#b4a4b6", bot="#655d72")
    blob(a, 8, 32, 8, 8, "#a08ea2", top="#c0aec2", bot="#6a5e72")
    a.paint(a.ellipse_mask(5, 28, 1.2, 0.8), "#3a3040")
    blob(a, 21, 17, 2.4, 2.6, "#938395")
    stroke(a, [(2, 36), (12, 37)], 0.8, "#4a4052")
    a.paint(a.poly_mask([(5, 36), (6, 39), (7, 36)]), "#fff8e8")
    g = eye(a, 16, 21, 1.6, iris="#222", pupil="#111")
    a.paint(a.ellipse_mask(16, 26, 4, 1.5), "#d6aeb5", 0.4, clip=head)
    return a.finish(glints=[g])


@reg("penguin")
def penguin():
    a = Art(40, 62)
    tube(a, [(14, 54), (11, 59)], [2.4, 1.8], "#e5a84f")
    tube(a, [(24, 54), (27, 59)], [2.4, 1.8], "#e5a84f")
    m = blob(a, 20, 33, 13, 22, "#253a57", top="#3a5772", bot="#14223a")
    blob(a, 21, 36, 9, 17, "#f5f5e8", top="#ffffff", bot="#d0d0c4", clip=m)
    blob(a, 19, 14, 9, 9, "#253a57", top="#3a5772", bot="#14223a")
    a.paint(a.ellipse_mask(21, 18, 5, 3), "#f8d070", 0.7)
    poly(a, [(31, 26), (37, 42), (33, 44), (29, 30)], "#253a57", top="#3a5772")
    poly(a, [(11, 14), (4, 16), (11, 18)], "#e5a84f")
    g = eye(a, 15, 12, 1.4, iris="#222", pupil="#111")
    return a.finish(glints=[g])


@reg("nessy")
def nessy():
    a = Art(120, 82)
    col, top, bot = "#3f7a64", "#5a9a80", "#1e4a3e"
    neck = [(26 + math.sin(t * 2.2) * 6 - t * 10, 64 - t * 54) for t in np.linspace(0, 1, 16)]
    poly(a, [(90, 58), (118, 50), (116, 60), (92, 66)], col, top=top, bot=bot)                     # tail
    for x in (44, 88):                                                                                 # flippers
        poly(a, [(x - 4, 66), (x - 14, 78), (x - 2, 76), (x + 6, 66)], shade(col, 0.85), top=top, bot=bot)
    body = blob(a, 64, 60, 34, 14, col, top=top, bot=bot)
    stroke(a, [(34, 66), (96, 66)], 3.2, "#a9c9a0", 0.6, clip=body)
    m = tube(a, neck, [7.5 - t * 3.6 for t in np.linspace(0, 1, 16)], col, top=top, bot=bot)
    stroke(a, [(x + 3, y) for x, y in neck[1:14]], 1.6, "#a9c9a0", 0.6, clip=m)
    hx, hy = neck[-1]
    blob(a, hx - 4, hy, 8, 5, col, top=top, bot=bot)
    for k in range(5):
        x = 50 + k * 8
        poly(a, [(x - 2, 47), (x, 43), (x + 2, 47)], shade(col, 0.8))
    stroke(a, [(hx - 11, hy + 1.6), (hx - 4, hy + 2.2)], 0.7, "#1a3a30")
    g = eye(a, hx - 5, hy - 1.6, 1.4, iris="#f0e070", pupil="#111")
    return a.finish(glints=[g])


# ------------------------------------------------------------- rays --

def ray(col, top, bot, belly, w=84, h=54, spots=None, manta=False):
    a = Art(w + 30, h)
    cx, cy = w * 0.45, h / 2
    stroke(a, [(cx + w * 0.3, cy), (w + 28, cy + 2)], 1.4 if not manta else 1.0, shade(col, 0.6))
    if not manta:
        poly(a, [(cx + w * 0.55, cy - 1), (cx + w * 0.62, cy - 4), (cx + w * 0.6, cy + 1)], shade(col, 0.8))
    pts = [(cx - w * 0.38, cy)]
    for t in np.linspace(0, 1, 16):
        pts.append((cx - w * 0.38 + w * 0.6 * t, cy - h * 0.48 * math.sin(t * math.pi) ** (0.6 if manta else 0.9) - (h * 0.1 * t if manta else 0)))
    pts.append((cx + w * 0.28, cy))
    for t in np.linspace(1, 0, 16):
        pts.append((cx - w * 0.38 + w * 0.6 * t, cy + h * 0.48 * math.sin(t * math.pi) ** (0.6 if manta else 0.9) + (h * 0.1 * t if manta else 0)))
    m = poly(a, pts, col, top=top, bot=bot)
    a.paint(a.ellipse_mask(cx - w * 0.05, cy, w * 0.2, h * 0.16), shade(col, 1.12), 0.6, clip=m)
    if spots:
        dots(a, R(2), 30, cx - w * 0.3, cx + w * 0.2, cy - h * 0.4, cy + h * 0.4, 0.6, 1.4, spots, m, 0.8)
    if manta:
        poly(a, [(cx - w * 0.38, cy - 3), (cx - w * 0.46, cy - 7), (cx - w * 0.36, cy - 6)], shade(col, 0.8))
        poly(a, [(cx - w * 0.38, cy + 3), (cx - w * 0.46, cy + 7), (cx - w * 0.36, cy + 6)], shade(col, 0.8))
        a.paint(a.ellipse_mask(cx - w * 0.12, cy, w * 0.1, h * 0.1), belly, 0.7, clip=m)
    g1 = eye(a, cx - w * 0.22, cy - 3.5, 1.3, iris="#222", pupil="#111")
    g2 = eye(a, cx - w * 0.22, cy + 3.5, 1.3, iris="#222", pupil="#111")
    return a.finish(glints=[g1, g2])


ART["stingray"] = lambda: ray("#8a9898", "#a8b4b4", "#54636b", "#dce1d6", 76, 50, spots="#6a7a7e")
ART["mantaray"] = lambda: ray("#2e4a62", "#4f6a7d", "#18283a", "#e9e9e3", 96, 64, manta=True)


# ------------------------------------------------------- plants, junk --

@reg("kelp")
def kelp():
    a = Art(48, 70)
    for k, x in enumerate((14, 24, 34)):
        stem = [(x + math.sin(t * 4 + k) * 3, 68 - t * 64) for t in np.linspace(0, 1, 18)]
        stroke(a, stem, 1.6, "#355f3b")
        for i in range(3, 17, 3):
            sx, sy = stem[i]
            s = 1 if (i + k) % 2 else -1
            poly(a, [(sx, sy), (sx + s * 8, sy - 6), (sx + s * 10, sy - 2), (sx, sy + 3)], "#4d8050", top="#93ad58", bot="#254c35")
            a.paint(a.ellipse_mask(sx + s * 1.4, sy + 0.5, 1.6, 1.6), "#93ad58")
    return a.finish()


@reg("trashboot")
def trashboot():
    a = Art(58, 50)
    m = poly(a, [(20, 4), (40, 4), (40, 30), (54, 36), (56, 44), (8, 44), (8, 36), (20, 30)], "#795340", top="#a57a56", bot="#44372f")
    poly(a, [(6, 43), (57, 43), (57, 48), (6, 48)], "#302b28")
    stroke(a, [(20, 6), (40, 6)], 2.0, "#5a3e30", clip=m)
    for i in range(4):
        stroke(a, [(22, 12 + i * 4), (38, 12 + i * 4)], 0.7, "#e0d0b0", 0.7, clip=m)
    a.paint(a.ellipse_mask(44, 37, 4, 2), "#5a3e30", 0.7, clip=m)
    stroke(a, [(10, 18), (4, 12), (9, 8)], 0.8, "#4d8050")
    poly(a, [(4, 12), (0, 6), (6, 7)], "#4d8050")
    return a.finish()


@reg("trashcan")
def trashcan():
    a = Art(34, 50)
    m = poly(a, [(5, 6), (29, 6), (29, 44), (5, 44)], "#9a9c9b", top="#c8c9be", bot="#6a6c70")
    a.paint(a.mask(lambda d, s: d.rectangle([5 * s, 0, 17 * s, 50 * s], fill=255)), "#ffffff", 0.18, clip=m)
    stroke(a, [(5, 18), (29, 18)], 7, "#b55e35", clip=m)
    stroke(a, [(9, 18), (25, 18)], 1.2, "#f0e0c0", 0.8, clip=m)
    blob(a, 17, 6, 12, 2.6, "#aaaca8", top="#d8d8d0", bot="#6a6c70")
    blob(a, 17, 44, 12, 2.6, "#8a8c8b")
    stroke(a, [(14, 5), (20, 4)], 1.2, "#55585b")
    a.paint(a.poly_mask([(22, 26), (28, 30), (26, 36)]), "#6a6c70", 0.6, clip=m)
    return a.finish()


@reg("trashbottle")
def trashbottle():
    a = Art(64, 26)
    m = poly(a, [(4, 7), (40, 7), (50, 10), (56, 11), (56, 15), (50, 16), (40, 19), (4, 19)], "#78b8ab", top="#b8e3d3", bot="#366f68", alpha=0.85)
    poly(a, [(56, 10), (61, 10), (61, 16), (56, 16)], "#aac7a0")
    stroke(a, [(8, 9.5), (44, 9.5)], 1.2, "#ffffff", 0.6, clip=m)
    poly(a, [(14, 8), (34, 8), (34, 18), (14, 18)], "#f0ead0", alpha=0.9)
    stroke(a, [(17, 12), (31, 12)], 0.8, "#3a786f", 0.8)
    stroke(a, [(17, 14.5), (27, 14.5)], 0.8, "#3a786f", 0.8)
    return a.finish()
