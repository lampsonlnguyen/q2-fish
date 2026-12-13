"""Q2 Fishing's catches, drawn by tools/fish16.py. One entry per species id.

Sizes are in sprite pixels (a large fish ~90 wide, a minnow ~40); faces left.
Magical Carp keeps its own supplied artwork (not listed here).
"""
from fish16 import draw_fish, Art, shade, mix, hexc
import math

import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "data"))
from species import SPECIES

LOOK = {s["id"]: s["look"] for s in SPECIES}
ART = {}


def fish(ident, **spec):
    """a fish from the template; colours default to the species' look"""
    look = LOOK.get(ident, {})
    full = dict(col_back="#" + look.get("top", "666666"), col_side="#" + look.get("mid", "999999"),
                col_belly="#" + look.get("belly", "dddddd"), col_fin="#" + look.get("fin", "888888"))
    full.update(spec)
    ART[ident] = lambda spec=full: draw_fish(spec)


def custom(ident):
    def deco(fn):
        ART[ident] = fn
        return fn
    return deco


# Pattern shorthands
def bars(n, col, w=3.0, a=0.2, b=0.88, al=0.8): return ("bars", n, col, w, a, b, al)
def stripe(y, th, col, a=0.05, b=1.0, al=0.85): return ("stripe", y, th, col, a, b, al)
def spots(n, col, r0=0.5, r1=1.0, ylo=0.0, yhi=0.75, xlo=0.15, xhi=0.95, al=0.9): return ("spots", n, col, r0, r1, ylo, yhi, xlo, xhi, al)
def blotch(n, col, r0=3, r1=5, al=0.9): return ("blotch", n, col, r0, r1, al)
def scales(col, al=0.35): return ("scales", col, al)
def wash(col, a=0.6, b=1.0, al=0.7): return ("gradx", col, a, b, al)
def lateral(col): return ("lateral", col)
def cust(fn): return ("custom", fn)


def gill_slits(n=5):
    def f(a, k):
        for i in range(n):
            x = k["x0"] + k["L"] * (0.2 + i * 0.03)
            a.paint(a.line_mask([(x, k["mid"] - k["H"] * 0.12), (x + 0.6, k["mid"] + k["H"] * 0.16)], 0.6), shade(a_col(k), 0.6), clip=k["body"])
    return cust(f)


def a_col(k):
    return (90, 100, 110)


def wavy(col):
    def f(a, k):
        for j in range(5):
            pts = [(k["x0"] + k["L"] * t, k["yt"] + 1 + j * 1.6 + math.sin(t * 40 + j) * 1.0) for t in [0.2 + i * 0.03 for i in range(26)]]
            a.paint(a.line_mask(pts, 0.8), col, 0.9, clip=k["body"])
    return cust(f)


def eyespot(col, ring="#fff", t=0.82, y=0.3, r=2.2):
    def f(a, k):
        cx, cy = k["x0"] + k["L"] * t, k["yt"] + (k["yb"] - k["yt"]) * y
        a.paint(a.ellipse_mask(cx, cy, r + 0.8, r + 0.8), ring, clip=None)
        a.paint(a.ellipse_mask(cx, cy, r, r), col)
    return cust(f)


def eyebar(col, w=3.0):
    def f(a, k):
        x = k["x0"] + k["L"] * 0.13
        a.paint(a.poly_mask([(x - w / 2, k["yt"] - 3), (x + w / 2, k["yt"] - 3), (x + w / 2 + 1, k["yb"] + 3), (x - w / 2 + 1, k["yb"] + 3)]), col, clip=k["body"])
    return cust(f)


def finlets(col, n=7):
    def f(a, k):
        for i in range(n):
            t = 0.7 + i * 0.04
            for (pts, up) in ((k["top"], True), (k["bot"], False)):
                x, y = pts[int(t * 40)]
                a.paint(a.poly_mask([(x - 0.8, y), (x + 1.2, y + (-2.2 if up else 2.2)), (x + 1.4, y)]), col)
    return cust(f)


def teeth(col="#fff"):
    def f(a, k):
        x, y = k["x0"] + 0.8, k["mid"] + k["H"] * 0.05
        for i in range(4):
            a.paint(a.poly_mask([(x + i * 1.6, y), (x + i * 1.6 + 0.8, y + 1.6), (x + i * 1.6 + 1.6, y)]), col)
    return cust(f)


def scutes(col, rows=(0.1, 0.45, 0.8)):
    def f(a, k):
        for r in rows:
            for t in [0.2 + i * 0.07 for i in range(11)]:
                x = k["x0"] + k["L"] * t
                y = k["yt"] + (k["yb"] - k["yt"]) * r
                a.paint(a.poly_mask([(x - 1.2, y), (x, y - 1.2), (x + 1.2, y), (x, y + 1.2)]), col, clip=k["body"])
    return cust(f)


def chain(col):
    def f(a, k):
        for j, yy in enumerate((0.25, 0.5)):
            for t in [0.2 + i * 0.06 for i in range(13)]:
                x = k["x0"] + k["L"] * (t + 0.03 * j)
                y = k["yt"] + (k["yb"] - k["yt"]) * yy
                a.paint(a.ellipse_mask(x, y, 1.5, 1.0), col, clip=k["body"])
    return cust(f)


def iridescent(col, y=0.35, al=0.6):
    return stripe(y, 3.0, col, 0.15, 0.95, al)


# --------------------------------------------------------- lake ---------
fish("bluegill", L=44, H=27, peak=0.42, nose=0.7, ped=0.34, tail="fork", tail_len=0.26, tail_notch=0.3,
     dorsal=[(0.30, 0.56, 0.24, "spike"), (0.56, 0.84, 0.30, "round")], anal=[(0.58, 0.86, 0.28, "round")],
     col_back="#34586a", col_side="#6a8f7a", col_belly="#f2b04a", col_fin="#4d6a74",
     pattern=[bars(6, "#2a4454", 3.2, 0.22, 0.88, 0.5), cust(lambda a, k: a.paint(a.ellipse_mask(k["x0"] + k["L"] * 0.27, k["mid"] - 2, 2.8, 2.2), "#1b2633"))],
     eye=2.6)
fish("perch", L=52, H=20, peak=0.4, nose=0.45, ped=0.36, tail="fork", tail_len=0.24, tail_notch=0.35,
     dorsal=[(0.26, 0.52, 0.5, "spike"), (0.56, 0.76, 0.36, "round")], anal=[(0.64, 0.80, 0.3, "round")],
     col_back="#4a5a24", col_side="#cfc45a", col_belly="#f0ecd0", col_fin="#e86a2a",
     pattern=[bars(6, "#323c18", 3.4, 0.2, 0.9, 0.75)], eye=2.4, iris="#e8c84a")
fish("crappie", L=46, H=26, peak=0.46, nose=0.55, ped=0.32, mouth="up", tail="fork", tail_len=0.26, tail_notch=0.4,
     dorsal=[(0.42, 0.84, 0.42, "spike")], anal=[(0.42, 0.86, 0.38, "spike")],
     col_back="#4e6460", col_side="#b8c4b6", col_belly="#eef2ea", col_fin="#6e8078",
     pattern=[spots(40, "#2e3c38", 0.6, 1.3, 0.0, 0.85)], eye=2.8)
fish("carp", L=70, H=26, peak=0.42, nose=0.5, ped=0.38, tail="fork", tail_len=0.26, tail_notch=0.4, barbels=1,
     dorsal=[(0.34, 0.82, 0.32, "long")], anal=[(0.68, 0.82, 0.3, "round")],
     col_back="#5e4a1e", col_side="#b58b3a", col_belly="#ecd48a", col_fin="#8a5a2a",
     pattern=[scales("#6e521e", 0.55)], eye=2.4, iris="#d8b050")
fish("bass", L=62, H=24, peak=0.36, nose=0.45, ped=0.34, mouth="big", tail="square", tail_len=0.26,
     dorsal=[(0.26, 0.50, 0.42, "spike"), (0.52, 0.78, 0.36, "round")], anal=[(0.64, 0.82, 0.28, "round")],
     col_back="#2f5a2a", col_side="#6f9a4a", col_belly="#e8ecc6", col_fin="#5d7c3c",
     pattern=[stripe(0.48, 3.4, "#24401f", 0.1, 0.98, 0.75), scales("#3b5e2c", 0.3)], eye=2.8, iris="#e8c84a")
fish("trout", L=66, H=18, peak=0.42, nose=0.5, ped=0.38, tail="square", tail_len=0.22, adipose=True,
     dorsal=[(0.36, 0.56, 0.42, "round")], anal=[(0.66, 0.8, 0.32, "round")],
     col_back="#4c6a52", col_side="#b8c8a8", col_belly="#f3ede0", col_fin="#8a9a7a",
     pattern=[stripe(0.52, 4.2, "#e2709a", 0.06, 1.0, 0.75), spots(34, "#2a3a2c", 0.5, 0.9, 0.0, 0.7, 0.12, 1.0)], eye=2.2)
fish("catfish", L=74, H=22, peak=0.2, nose=0.9, ped=0.42, back=0.5, mouth="big", tail="fork", tail_len=0.2, tail_notch=0.45,
     dorsal=[(0.20, 0.30, 0.55, "tri")], anal=[(0.55, 0.92, 0.3, "long")], adipose=True,
     col_back="#3e4852", col_side="#7f8a94", col_belly="#e6e2d6", col_fin="#4d5660",
     pattern=[spots(20, "#2e363e", 0.5, 1.0, 0.05, 0.5, 0.2, 0.9)], barbels=3, eye=2.0, eye_y=0.36, eye_x=0.1)
fish("pike", L=88, H=17, peak=0.6, nose=0.2, ped=0.5, back=0.5, mouth="big", tail="fork", tail_len=0.16, tail_notch=0.4,
     dorsal=[(0.78, 0.92, 0.6, "round")], anal=[(0.78, 0.93, 0.55, "round")],
     col_back="#34502a", col_side="#7a9a52", col_belly="#ecebc8", col_fin="#9a6a3a",
     pattern=[spots(46, "#d8e0a0", 0.7, 1.3, 0.12, 0.72, 0.18, 0.96, 0.85)], eye=2.2, eye_x=0.09, iris="#e8c84a")
fish("koi", L=64, H=22, peak=0.42, nose=0.6, ped=0.36, tail="fork", tail_len=0.3, tail_notch=0.35, tail_h=1.2,
     dorsal=[(0.32, 0.78, 0.30, "round")], anal=[(0.66, 0.82, 0.25, "round")], barbels=1,
     col_back="#fbf6ea", col_side="#fbf6ea", col_belly="#f4eedc", col_fin="#f6efe0", fin_alpha=0.92,
     pattern=[blotch(4, "#e04a28", 4.0, 6.5, 1.0), blotch(2, "#202020", 2.0, 3.0, 0.9)], seed=7, eye=2.2)
fish("bitterling", L=34, H=15, peak=0.45, nose=0.6, ped=0.4, tail="fork", tail_len=0.26,
     dorsal=[(0.42, 0.64, 0.42, "round")], anal=[(0.56, 0.78, 0.36, "round")],
     col_fin="#d4708e", pattern=[stripe(0.55, 1.6, "#4a7ab0", 0.45, 1.0, 0.9), wash("#c87aa0", 0.0, 0.5, 0.35)], eye=2.0)
fish("goldfish", L=34, H=22, peak=0.45, nose=0.75, ped=0.45, tail="fan", tail_len=0.85, tail_h=1.6,
     dorsal=[(0.25, 0.75, 0.55, "round")], anal=[(0.62, 0.86, 0.3, "round")],
     col_back="#f0661e", col_side="#ff8a2a", col_belly="#ffd08a", col_fin="#ff9a3a", fin_alpha=0.88, eye=2.4)
fish("popeye", L=34, H=22, peak=0.45, nose=0.7, ped=0.45, tail="fan", tail_len=0.85, tail_h=1.6,
     dorsal=[(0.25, 0.75, 0.5, "round")], anal=[(0.62, 0.86, 0.3, "round")],
     col_back="#1a1a24", col_side="#30303c", col_belly="#55556a", col_fin="#2a2a38", fin_alpha=0.9,
     eye=4.0, eye_y=0.3, iris="#3a3a48", eye_col="#0a0a10")
fish("ranchu", L=36, H=26, peak=0.5, nose=0.95, ped=0.45, tail="fan", tail_len=0.7, tail_h=1.3,
     dorsal=[], anal=[(0.62, 0.86, 0.25, "round")],
     col_back="#e03a20", col_side="#f05a30", col_belly="#fff0e0", col_fin="#ffb090", fin_alpha=0.9,
     pattern=[blotch(2, "#fff4ea", 4, 6, 0.95), cust(lambda a, k: a.paint(a.ellipse_mask(k["x0"] + 4, k["yt"] + 4, 5, 4.5), "#ff7a50", clip=k["body"]))], seed=3, eye=2.2)
fish("crucian", L=50, H=24, peak=0.45, nose=0.6, ped=0.38, tail="fork", tail_len=0.26,
     dorsal=[(0.36, 0.82, 0.3, "long")], anal=[(0.68, 0.84, 0.3, "round")],
     col_back="#4e4e22", col_side="#a09a50", col_belly="#e6dca6", col_fin="#6e6034", pattern=[scales("#5e5a2a", 0.45)], eye=2.4)
fish("killifish", L=30, H=12, peak=0.45, nose=0.5, ped=0.45, tail="round", tail_len=0.3,
     dorsal=[(0.6, 0.86, 0.5, "round")], anal=[(0.5, 0.86, 0.5, "round")],
     col_fin="#e0b04a", pattern=[spots(12, "#c84a3a", 0.5, 0.8, 0.2, 0.8, 0.3, 0.95)], eye=2.0)
fish("snakehead", L=84, H=16, peak=0.3, nose=0.7, ped=0.55, back=0.5, mouth="big", tail="round", tail_len=0.16,
     dorsal=[(0.3, 0.96, 0.32, "long")], anal=[(0.5, 0.96, 0.28, "long")],
     col_back="#2e2e22", col_side="#6e6e4e", col_belly="#d8d0b0", col_fin="#4a4a3a",
     pattern=[blotch(8, "#2a2a1c", 2.5, 3.6, 0.9), scales("#3a3a2a", 0.3)], seed=5, eye=2.2)
fish("palechub", L=36, H=13, peak=0.4, nose=0.45, ped=0.36, tail="fork", tail_len=0.28,
     dorsal=[(0.42, 0.6, 0.5, "tri")], anal=[(0.66, 0.84, 0.5, "tri")],
     col_fin="#c8b8c8", pattern=[bars(9, "#8a7aa0", 2.0, 0.2, 0.9, 0.45), wash("#e0a0b8", 0.3, 0.9, 0.25)], eye=2.0)
fish("dace", L=48, H=15, peak=0.4, nose=0.45, ped=0.36, tail="fork", tail_len=0.26,
     dorsal=[(0.42, 0.6, 0.48, "tri")], anal=[(0.66, 0.82, 0.42, "tri")],
     col_fin="#d06a4a", pattern=[stripe(0.62, 2.0, "#d8584a", 0.1, 0.9, 0.7)], eye=2.2)
fish("loach", L=52, H=11, peak=0.4, nose=0.8, ped=0.6, back=0.5, mouth="down", tail="round", tail_len=0.16, barbels=2,
     dorsal=[(0.5, 0.64, 0.5, "round")], anal=[(0.74, 0.86, 0.4, "round")],
     pattern=[spots(30, "#5a4a2a", 0.5, 1.0, 0.0, 0.9, 0.1, 1.0)], eye=1.6, gill=False)
fish("goby", L=38, H=14, peak=0.3, nose=0.9, ped=0.5, back=0.48, tail="round", tail_len=0.22,
     dorsal=[(0.3, 0.46, 0.5, "round"), (0.55, 0.82, 0.4, "round")], anal=[(0.58, 0.82, 0.3, "round")],
     pattern=[blotch(5, "#5a5a3a", 2, 3, 0.85), spots(16, "#4a4a2a", 0.4, 0.7, 0, 1)], seed=4, eye=2.4, eye_y=0.25)
fish("cherrysalmon", L=58, H=18, peak=0.42, nose=0.5, ped=0.36, tail="square", tail_len=0.22, adipose=True,
     dorsal=[(0.36, 0.56, 0.42, "round")], anal=[(0.66, 0.8, 0.32, "round")],
     col_back="#3e4e5e", col_side="#b8a8b0", col_belly="#f6e8ec", col_fin="#c87a8a",
     pattern=[bars(7, "#6a5a7a", 3.0, 0.2, 0.9, 0.5), spots(18, "#2a3040", 0.4, 0.7, 0.0, 0.4)], eye=2.2)
fish("char", L=60, H=18, peak=0.42, nose=0.5, ped=0.38, tail="square", tail_len=0.22, adipose=True,
     dorsal=[(0.36, 0.56, 0.42, "round")], anal=[(0.66, 0.8, 0.32, "round")],
     col_back="#2e4e4e", col_side="#6a8a7a", col_belly="#f08a4a", col_fin="#e06a2a",
     pattern=[spots(30, "#f0e0a0", 0.6, 1.0, 0.0, 0.6), spots(8, "#e04a3a", 0.5, 0.8, 0.3, 0.6)], eye=2.2)
fish("goldtrout", L=60, H=18, peak=0.42, nose=0.5, ped=0.38, tail="square", tail_len=0.22, adipose=True,
     dorsal=[(0.36, 0.56, 0.42, "round")], anal=[(0.66, 0.8, 0.32, "round")],
     col_back="#b08a20", col_side="#f4cc40", col_belly="#ff9a5a", col_fin="#ffd870",
     pattern=[stripe(0.55, 3.6, "#ff6a4a", 0.08, 1.0, 0.75), bars(8, "#c8902a", 2.6, 0.2, 0.9, 0.45)], eye=2.2)
fish("salmon", L=80, H=22, peak=0.42, nose=0.35, ped=0.34, mouth="big", tail="square", tail_len=0.2, adipose=True,
     dorsal=[(0.36, 0.54, 0.4, "round")], anal=[(0.66, 0.8, 0.3, "round")],
     col_back="#3c4e60", col_side="#c86a5a", col_belly="#f2d6c8", col_fin="#7a5a5a",
     pattern=[spots(24, "#1e2a34", 0.4, 0.8, 0.0, 0.35, 0.2, 1.0)], eye=2.2)
fish("kingsalmon", L=96, H=26, peak=0.42, nose=0.35, ped=0.34, mouth="big", tail="square", tail_len=0.2, adipose=True,
     dorsal=[(0.36, 0.54, 0.4, "round")], anal=[(0.66, 0.8, 0.3, "round")],
     col_back="#2e3e4e", col_side="#b05a4a", col_belly="#f0d8c8", col_fin="#6a4a4a",
     pattern=[spots(40, "#1a222c", 0.5, 1.0, 0.0, 0.4, 0.15, 1.0), wash("#5a6a7a", 0.0, 0.3, 0.4)], eye=2.4)
fish("piranha", L=40, H=26, peak=0.4, nose=0.6, ped=0.34, mouth="big", tail="fork", tail_len=0.26, tail_notch=0.45, adipose=True,
     dorsal=[(0.42, 0.6, 0.35, "round")], anal=[(0.6, 0.86, 0.28, "long")],
     col_back="#4a5a5a", col_side="#9aa8a8", col_belly="#e85a3a",
     pattern=[spots(30, "#c8d4d4", 0.4, 0.7, 0.0, 0.5), teeth()], eye=2.6, iris="#e84a2a")
fish("angelfish", L=36, H=30, peak=0.42, nose=0.6, ped=0.32, tail="fork", tail_len=0.36, tail_notch=0.3,
     dorsal=[(0.25, 0.75, 0.75, "tri")], anal=[(0.25, 0.75, 0.75, "tri")], pelvic=False,
     col_back="#c8c0a0", col_side="#f0ecd8", col_belly="#fffff0", col_fin="#e8e0c0",
     pattern=[bars(3, "#2a2a2a", 3.0, 0.2, 0.9, 0.85)], eye=2.4, iris="#d84a2a")
fish("arowana", L=90, H=20, peak=0.4, nose=0.3, ped=0.55, back=0.4, mouth="up", tail="round", tail_len=0.18, barbels=0,
     dorsal=[(0.72, 0.96, 0.4, "long")], anal=[(0.6, 0.96, 0.4, "long")],
     col_back="#a8a898", col_side="#e8e4d0", col_belly="#fff8e8", col_fin="#d8b05a",
     pattern=[scales("#c8a050", 0.7), wash("#e8c870", 0.5, 1.0, 0.3)], eye=2.4,
     extras=lambda a, k: a.paint(a.line_mask([(k["x0"] + 1, k["mid"] - k["H"] * 0.3), (k["x0"] - 3, k["mid"] - k["H"] * 0.55)], 0.9), "#8a7a4a"))
fish("sturgeon", L=104, H=20, peak=0.4, nose=0.0, ped=0.38, back=0.45, mouth="down", tail="shark", tail_len=0.18, tail_h=1.3, barbels=2,
     dorsal=[(0.78, 0.86, 0.45, "tri")], anal=[(0.78, 0.86, 0.35, "tri")], bill=6,
     col_back="#3e444c", col_side="#727880", col_belly="#d8d8d0", col_fin="#5a6068",
     pattern=[scutes("#c8ccd0")], eye=1.6, gill=True)
fish("gar", L=104, H=14, peak=0.5, nose=0.2, ped=0.55, back=0.5, mouth="none", tail="round", tail_len=0.14, bill=16,
     dorsal=[(0.84, 0.94, 0.6, "round")], anal=[(0.82, 0.94, 0.55, "round")],
     pattern=[spots(30, "#3a4a2a", 0.6, 1.2, 0.1, 0.8, 0.5, 1.0), scales("#5a6a4a", 0.35)], eye=1.8)
fish("dorado", L=88, H=26, peak=0.16, nose=1.0, ped=0.26, back=0.52, tail="fork", tail_len=0.28, tail_notch=0.6,
     dorsal=[(0.12, 0.94, 0.28, "long")], anal=[(0.55, 0.94, 0.22, "long")],
     col_back="#2a8a6a", col_side="#e8c830", col_belly="#fff0a0", col_fin="#2a7aa0",
     pattern=[spots(30, "#3a8ad0", 0.5, 0.9, 0.1, 0.6), wash("#40b070", 0.0, 0.5, 0.35)], eye=2.2)
fish("anchovy", L=40, H=10, peak=0.42, nose=0.3, ped=0.38, tail="fork", tail_len=0.26, tail_notch=0.6, mouth="big",
     dorsal=[(0.42, 0.56, 0.6, "tri")], anal=[(0.66, 0.8, 0.4, "tri")],
     pattern=[stripe(0.48, 1.6, "#e8f0f6", 0.2, 1.0, 0.9)], eye=2.0, sheen=0.35)
fish("mackerel", L=56, H=14, peak=0.42, nose=0.35, ped=0.3, tail="fork", tail_len=0.26, tail_notch=0.7,
     dorsal=[(0.3, 0.44, 0.6, "tri"), (0.58, 0.68, 0.4, "tri")], anal=[(0.6, 0.7, 0.35, "tri")],
     col_back="#1e5a6a", col_fin="#5a8a8a", pattern=[wavy("#123a44"), finlets("#d8c060", 5)], eye=2.2, sheen=0.3)
fish("butterflyfish", L=36, H=30, peak=0.45, nose=0.3, ped=0.36, tail="square", tail_len=0.24, back=0.5,
     dorsal=[(0.25, 0.88, 0.2, "long")], anal=[(0.45, 0.88, 0.2, "long")], pelvic=False,
     col_back="#f0d020", col_side="#fff060", col_belly="#fffbe0", col_fin="#f8e040",
     pattern=[eyebar("#1a1a1a", 3.0), eyespot("#1a1a1a", "#fff8d0", 0.8, 0.35, 2.2)], eye=2.0, gill=False)
fish("surgeonfish", L=42, H=26, peak=0.45, nose=0.7, ped=0.34, tail="lunate", tail_len=0.26, back=0.5,
     dorsal=[(0.2, 0.92, 0.16, "long")], anal=[(0.42, 0.92, 0.14, "long")],
     col_back="#1a4ab8", col_side="#2a6ae8", col_belly="#4a8af0", col_fin="#1a2a6a",
     pattern=[stripe(0.3, 1.4, "#f0d040", 0.1, 0.9, 0.9), cust(lambda a, k: a.paint(a.ellipse_mask(k["x0"] + k["L"] * 0.96, k["mid"], 2.4, 1.2), "#ffd23a"))], eye=2.2, gill=False)
fish("puffer", L=40, H=30, peak=0.5, nose=0.9, ped=0.4, back=0.5, tail="round", tail_len=0.24,
     dorsal=[(0.74, 0.86, 0.25, "round")], anal=[(0.74, 0.86, 0.22, "round")], pelvic=False,
     pattern=[spots(30, "#6a5a2a", 0.6, 1.1, 0.0, 0.6),
              cust(lambda a, k: [a.paint(a.poly_mask([(x - 0.7, y), (x, y - 2.2), (x + 0.7, y)]), "#a0905a") for x, y in k["top"][4:30:3]])],
     eye=3.0, mouth="none", gill=False)
fish("seabass", L=80, H=22, peak=0.38, nose=0.4, ped=0.34, mouth="big", tail="square", tail_len=0.22,
     dorsal=[(0.26, 0.48, 0.45, "spike"), (0.54, 0.76, 0.36, "round")], anal=[(0.64, 0.8, 0.3, "round")],
     pattern=[lateral("#4a5868"), scales("#5a6878", 0.25)], eye=2.6, sheen=0.3)
fish("snapper", L=64, H=24, peak=0.4, nose=0.45, ped=0.34, tail="fork", tail_len=0.26, tail_notch=0.4,
     dorsal=[(0.24, 0.5, 0.42, "spike"), (0.5, 0.8, 0.3, "round")], anal=[(0.62, 0.82, 0.3, "round")],
     pattern=[scales("#c84a4a", 0.4)], eye=2.8, iris="#f8d040")
fish("tuna", L=98, H=30, peak=0.42, nose=0.35, ped=0.18, tail="lunate", tail_len=0.26, tail_h=1.3,
     dorsal=[(0.3, 0.42, 0.45, "tri"), (0.56, 0.64, 0.45, "tri")], anal=[(0.58, 0.66, 0.4, "tri")],
     col_back="#142446", col_side="#6a82a0", col_belly="#e8eef4", col_fin="#f0c830",
     pattern=[finlets("#f0c830", 7), stripe(0.38, 1.4, "#3a6ab0", 0.1, 0.8, 0.6)], eye=2.6, sheen=0.3)
fish("marlin", L=100, H=22, peak=0.34, nose=0.25, ped=0.28, tail="lunate", tail_len=0.28, tail_h=1.6, bill=20,
     dorsal=[(0.12, 0.5, 1.0, "sail")], anal=[(0.66, 0.78, 0.4, "tri")],
     col_back="#1a2e6a", col_side="#3a6ab8", col_belly="#eaf0f6", col_fin="#22409a",
     pattern=[bars(9, "#8ab8f0", 1.6, 0.2, 0.86, 0.6)], eye=2.4)
# ------------------------------------------------------------- sea --
fish("clownfish", L=38, H=20, peak=0.42, nose=0.8, ped=0.45, tail="round", tail_len=0.3,
     dorsal=[(0.26, 0.48, 0.35, "spike"), (0.5, 0.82, 0.4, "round")], anal=[(0.6, 0.85, 0.35, "round")],
     col_back="#ff7a1a", col_side="#ff8a24", col_belly="#ffa040", col_fin="#ff7a1a",
     pattern=[("bars", 1, "#ffffff", 4.0, 0.14, 0.24, 1.0), ("bars", 1, "#ffffff", 4.6, 0.48, 0.58, 1.0), ("bars", 1, "#ffffff", 2.6, 0.95, 1.0, 1.0)],
     eye=2.2, gill=False)
fish("bluetang", L=46, H=28, peak=0.45, nose=0.7, ped=0.36, tail="lunate", tail_len=0.26, tail_h=0.9, back=0.5,
     dorsal=[(0.2, 0.92, 0.16, "long")], anal=[(0.42, 0.92, 0.14, "long")],
     col_back="#1c46c8", col_side="#2a6aee", col_belly="#3a7af2", col_fin="#1c3aa0", col_tail="#ffd22a",
     pattern=[("custom", lambda a, k: a.paint(a.line_mask([(k["x0"] + k["L"] * t, k["mid"] - k["H"] * (0.28 - 0.25 * math.sin(t * 3.4))) for t in [0.22 + i * 0.05 for i in range(15)]], 2.6), "#111a3a", clip=k["body"]))],
     eye=2.4, gill=False)


def hammer(a, k):
    """the cephalofoil, seen a little from above: a wide blade across the head"""
    x, m, H = k["x0"], k["mid"], k["H"]
    blade = a.poly_mask([(x - 1, m - H * 0.95), (x + 6, m - H * 1.0), (x + 7, m - H * 0.2), (x + 7, m + H * 0.4), (x + 5, m + H * 0.55), (x - 1, m + H * 0.45)])
    a.paint(blade, a.vgrad(m - H, m + H * 0.6, [(0, "#a8b4c0"), (0.5, "#8a98a6"), (1, "#5a6a78")]))
    for yy in (m - H * 0.85, m + H * 0.38):
        a.paint(a.ellipse_mask(x + 1.2, yy, 1.4, 1.4), "#0e1218")
        a.paint(a.ellipse_mask(x + 0.8, yy - 0.5, 0.45, 0.45), "#ffffff")


fish("hammerhead", L=104, H=20, peak=0.36, nose=0.4, ped=0.25, back=0.55, tail="shark", tail_len=0.26, tail_h=1.5,
     dorsal=[(0.3, 0.42, 1.1, "tri"), (0.74, 0.8, 0.35, "tri")], anal=[(0.7, 0.76, 0.3, "tri")], pelvic=False,
     pattern=[gill_slits()], gill=False, mouth="none", eye=0, extras=hammer)
fish("greatwhite", L=110, H=28, peak=0.38, nose=0.3, ped=0.2, back=0.55, mouth="big", tail="lunate", tail_len=0.26, tail_h=1.6,
     dorsal=[(0.32, 0.46, 0.85, "tri"), (0.78, 0.82, 0.25, "tri")], anal=[(0.74, 0.78, 0.2, "tri")], pelvic=False,
     col_belly="#f4f6f8", pattern=[gill_slits(5), teeth()], gill=False, eye=1.8, eye_col="#050505", iris="#101418")
fish("ghostkoi", L=72, H=24, peak=0.42, nose=0.6, ped=0.36, tail="fan", tail_len=0.55, tail_h=1.5, barbels=1,
     dorsal=[(0.32, 0.78, 0.32, "round")], anal=[(0.66, 0.82, 0.25, "round")],
     col_back="#c8e8f0", col_side="#e8f8ff", col_belly="#ffffff", col_fin="#b8e0f0", fin_alpha=0.7,
     pattern=[blotch(3, "#9ad0ff", 4, 6, 0.55), blotch(2, "#d8b8ff", 3, 5, 0.5)], seed=11, eye=2.4, iris="#9af0ff", eye_col="#2a4a8a", sheen=0.4)
fish("oldwhiskers", L=110, H=30, peak=0.2, nose=0.95, ped=0.42, back=0.5, mouth="big", tail="round", tail_len=0.18,
     dorsal=[(0.2, 0.3, 0.5, "tri")], anal=[(0.55, 0.94, 0.28, "long")], adipose=True,
     col_back="#30291e", col_side="#6a5e44", col_belly="#c8b890", col_fin="#4a4232",
     pattern=[blotch(9, "#2a2418", 3, 5, 0.75), spots(30, "#8a7a5a", 0.5, 1.0, 0.1, 0.6)], barbels=4, eye=2.2, iris="#d8a030", seed=9)
fish("betta", L=30, H=14, peak=0.4, nose=0.6, ped=0.5, tail="fan", tail_len=1.1, tail_h=2.2,
     dorsal=[(0.5, 0.9, 1.0, "round")], anal=[(0.35, 0.95, 1.1, "round")], fin_alpha=0.92,
     col_back="#4a2068", col_side="#8a3aaa", col_belly="#c88ad8", col_fin="#d83a7a", col_tail="#c83a8a", eye=1.8)
fish("guppy", L=24, H=10, peak=0.4, nose=0.6, ped=0.5, tail="fan", tail_len=1.0, tail_h=2.0,
     dorsal=[(0.5, 0.75, 0.6, "round")], anal=[(0.6, 0.8, 0.3, "round")],
     col_fin="#f68c36", col_tail="#f06a2a", pattern=[spots(4, "#2a3a6a", 0.8, 1.2, 0.3, 0.7, 0.5, 0.9)], eye=1.6)
fish("molly", L=32, H=14, peak=0.45, nose=0.6, ped=0.5, tail="round", tail_len=0.34,
     dorsal=[(0.4, 0.8, 0.8, "sail")], anal=[(0.6, 0.78, 0.3, "round")],
     col_back="#2a2c30", col_side="#40444a", col_belly="#8a8e90", col_fin="#e6b25d", pattern=[spots(10, "#c8c8c0", 0.4, 0.6, 0.1, 0.7)], eye=1.8)
fish("platy", L=28, H=14, peak=0.45, nose=0.6, ped=0.5, tail="round", tail_len=0.34,
     dorsal=[(0.45, 0.72, 0.5, "round")], anal=[(0.6, 0.78, 0.3, "round")],
     col_back="#c84a1a", col_side="#ff8a34", col_belly="#ffce94", col_fin="#e05030", eye=1.8, sheen=0.3)
fish("neontetra", L=26, H=10, peak=0.45, nose=0.5, ped=0.45, tail="fork", tail_len=0.3, adipose=True,
     dorsal=[(0.48, 0.62, 0.5, "tri")], anal=[(0.6, 0.8, 0.4, "tri")],
     col_back="#22384a", col_side="#9ab0b8", col_belly="#f4f4f0", col_fin="#b8d8e0", fin_alpha=0.75,
     pattern=[stripe(0.4, 1.8, "#3ae8ff", 0.12, 0.9, 1.0), stripe(0.66, 2.4, "#ff3a4a", 0.45, 1.0, 1.0)], eye=1.8)
fish("swordtail", L=32, H=12, peak=0.45, nose=0.5, ped=0.45, tail="square", tail_len=0.4,
     dorsal=[(0.45, 0.7, 0.6, "round")], anal=[(0.6, 0.78, 0.3, "round")],
     col_back="#a8401a", col_side="#ff7a2a", col_belly="#ffd5a0", col_fin="#dd5330",
     pattern=[stripe(0.5, 1.4, "#b54225", 0.1, 1.0, 0.8)], eye=1.8,
     extras=lambda a, k: a.paint(a.poly_mask([(k["x0"] + k["L"] * 1.0, k["mid"] + k["H"] * 0.3), (k["x0"] + k["L"] * 1.75, k["mid"] + k["H"] * 0.75), (k["x0"] + k["L"] * 1.0, k["mid"] + k["H"] * 0.55)]), "#1a1a1a"))
fish("zebradanio", L=30, H=9, peak=0.45, nose=0.5, ped=0.45, tail="fork", tail_len=0.3,
     dorsal=[(0.5, 0.66, 0.5, "tri")], anal=[(0.6, 0.8, 0.4, "tri")],
     col_back="#3b5174", col_side="#c8d4e4", col_belly="#f3e4b2", col_fin="#9aa8ba",
     pattern=[stripe(0.3, 1.0, "#2a4a8a", 0.1, 1.0, 0.95), stripe(0.5, 1.2, "#2a4a8a", 0.1, 1.0, 0.95), stripe(0.7, 1.0, "#2a4a8a", 0.2, 1.0, 0.95)], eye=1.8)
fish("gourami", L=34, H=20, peak=0.45, nose=0.6, ped=0.4, tail="round", tail_len=0.3,
     dorsal=[(0.5, 0.85, 0.4, "round")], anal=[(0.3, 0.9, 0.4, "long")],
     col_back="#a0402a", col_side="#4aa8b0", col_belly="#e8d6a0", col_fin="#cf6345",
     pattern=[bars(7, "#e06a3a", 2.4, 0.2, 0.9, 0.85)], eye=2.0,
     extras=lambda a, k: a.paint(a.line_mask([(k["x0"] + k["L"] * 0.3, k["mid"] + k["H"] * 0.4), (k["x0"] + k["L"] * 0.6, k["mid"] + k["H"] * 1.1), (k["x0"] + k["L"] * 0.9, k["mid"] + k["H"] * 1.3)], 0.8), "#e8b090"))
fish("corydoras", L=30, H=14, peak=0.3, nose=0.8, ped=0.45, back=0.6, mouth="down", tail="fork", tail_len=0.3, barbels=1, adipose=True,
     dorsal=[(0.3, 0.45, 0.8, "tri")], anal=[(0.7, 0.8, 0.3, "round")],
     pattern=[spots(14, "#3d4644", 0.5, 0.9, 0.0, 0.7)], eye=1.8, eye_y=0.3)
fish("pleco", L=50, H=14, peak=0.25, nose=0.95, ped=0.4, back=0.6, mouth="down", tail="lunate", tail_len=0.22,
     dorsal=[(0.25, 0.5, 0.9, "sail")], anal=[(0.7, 0.8, 0.3, "round")],
     col_back="#3a2e22", col_side="#6e5e46", col_belly="#a8946a", col_fin="#54483c",
     pattern=[spots(40, "#d0ae6f", 0.4, 0.7, 0.0, 0.9)], eye=1.6, eye_y=0.22)
fish("discus", L=38, H=34, peak=0.5, nose=0.85, ped=0.3, back=0.5, tail="round", tail_len=0.18,
     dorsal=[(0.2, 0.94, 0.12, "long")], anal=[(0.25, 0.94, 0.12, "long")], pelvic=False,
     col_back="#8a4a3a", col_side="#e1a157", col_belly="#f5dba3", col_fin="#64a9a8",
     pattern=[wavy("#4a9aa8"), bars(6, "#6c586b", 1.6, 0.15, 0.9, 0.5)], eye=2.2, iris="#e84a2a")
fish("bowfin", L=72, H=18, peak=0.35, nose=0.7, ped=0.55, back=0.5, mouth="big", tail="round", tail_len=0.18,
     dorsal=[(0.4, 0.96, 0.32, "long")], anal=[(0.8, 0.94, 0.3, "round")],
     pattern=[blotch(6, "#3b4e30", 2.5, 3.5, 0.7), eyespot("#1a1a1a", "#e8a030", 0.93, 0.32, 1.8)], seed=6, eye=2.0)
fish("mosquitofish", L=26, H=11, peak=0.45, nose=0.5, ped=0.5, mouth="up", tail="round", tail_len=0.3,
     dorsal=[(0.6, 0.76, 0.5, "round")], anal=[(0.5, 0.66, 0.4, "round")],
     pattern=[spots(8, "#485c43", 0.4, 0.6, 0.1, 0.6, 0.5, 1.0)], eye=1.8)
fish("warmouth", L=44, H=24, peak=0.4, nose=0.55, ped=0.34, mouth="big", tail="round", tail_len=0.24,
     dorsal=[(0.3, 0.84, 0.3, "spike")], anal=[(0.6, 0.86, 0.3, "round")],
     pattern=[blotch(6, "#554332", 2.4, 3.4, 0.8), cust(lambda a, k: [a.paint(a.line_mask([(k["x0"] + 2, k["mid"] - 2 + i * 2.4), (k["x0"] + 9, k["mid"] - 1 + i * 2.4)], 0.8), "#8a4a2a", clip=k["body"]) for i in range(3)])],
     eye=2.4, iris="#c83a2a", seed=8)
fish("alligatorgar", L=112, H=18, peak=0.45, nose=0.25, ped=0.55, back=0.5, mouth="none", tail="round", tail_len=0.13, bill=12,
     dorsal=[(0.84, 0.94, 0.55, "round")], anal=[(0.82, 0.94, 0.5, "round")],
     pattern=[scutes("#2e3a28", (0.2, 0.5, 0.8)), spots(20, "#3b4834", 0.8, 1.4, 0.1, 0.9, 0.5, 1.0)], eye=2.0,
     extras=lambda a, k: a.paint(a.line_mask([(k["x0"] - 11, k["mid"] - 0.2), (k["x0"] + 2, k["mid"] + 0.4)], 0.6), "#e8e0c0", 0.8))
fish("mangrovesnapper", L=60, H=22, peak=0.4, nose=0.45, ped=0.34, mouth="big", tail="fork", tail_len=0.24, tail_notch=0.3,
     dorsal=[(0.26, 0.5, 0.42, "spike"), (0.5, 0.78, 0.3, "round")], anal=[(0.62, 0.8, 0.3, "round")],
     pattern=[scales("#8a5a4a", 0.45), stripe(0.2, 1.0, "#6d493d", 0.0, 0.2, 0.9)], eye=2.6, iris="#e0a040")
fish("fatheadminnow", L=30, H=11, peak=0.3, nose=0.95, ped=0.45, tail="fork", tail_len=0.28,
     dorsal=[(0.45, 0.6, 0.5, "round")], anal=[(0.62, 0.78, 0.35, "round")],
     pattern=[stripe(0.5, 1.2, "#536350", 0.15, 1.0, 0.7)], eye=1.8)
fish("whitecloud", L=26, H=9, peak=0.45, nose=0.5, ped=0.45, tail="fork", tail_len=0.3,
     dorsal=[(0.5, 0.7, 0.8, "round")], anal=[(0.55, 0.8, 0.6, "round")],
     col_fin="#d44942", pattern=[stripe(0.45, 1.4, "#eedc8b", 0.12, 1.0, 1.0)], eye=1.6)
fish("cherrybarb", L=28, H=12, peak=0.45, nose=0.5, ped=0.45, tail="fork", tail_len=0.3, barbels=1,
     dorsal=[(0.45, 0.62, 0.5, "tri")], anal=[(0.62, 0.78, 0.35, "tri")],
     col_back="#8d2a2a", col_side="#e8524a", col_belly="#f4ae91", col_fin="#c84e36",
     pattern=[stripe(0.48, 1.4, "#582e37", 0.05, 1.0, 0.9)], eye=1.8)
fish("rasbora", L=30, H=12, peak=0.45, nose=0.5, ped=0.45, tail="fork", tail_len=0.3,
     dorsal=[(0.45, 0.62, 0.5, "tri")], anal=[(0.62, 0.78, 0.35, "tri")],
     col_back="#a06a48", col_side="#e8a878", col_belly="#f6d6b0", col_fin="#e08858",
     pattern=[cust(lambda a, k: a.paint(a.poly_mask([(k["x0"] + k["L"] * 0.5, k["mid"] - 1), (k["x0"] + k["L"] * 0.98, k["mid"] - 2), (k["x0"] + k["L"] * 0.98, k["mid"] + 2), (k["x0"] + k["L"] * 0.5, k["mid"] + 3)]), "#352e49", clip=k["body"]))], eye=1.8)
fish("medaka", L=26, H=9, peak=0.5, nose=0.4, ped=0.5, mouth="up", tail="square", tail_len=0.3, back=0.4,
     dorsal=[(0.72, 0.84, 0.4, "round")], anal=[(0.5, 0.86, 0.5, "long")],
     col_back="#d8a860", col_side="#f0c88a", col_belly="#fbf2d6", col_fin="#e7a66d", eye=2.2, iris="#c8d8e8")
fish("glasscat", L=40, H=10, peak=0.3, nose=0.6, ped=0.4, tail="fork", tail_len=0.3, barbels=1,
     dorsal=[], anal=[(0.3, 0.96, 0.4, "long")], pelvic=False, fin_alpha=0.5,
     col_back="#a8bcc8", col_side="#d4e4ea", col_belly="#eaf5ee", col_fin="#c4dadd", sheen=0.5,
     pattern=[cust(lambda a, k: a.paint(a.line_mask([(k["x0"] + k["L"] * 0.2, k["mid"]), (k["x0"] + k["L"] * 0.98, k["mid"] - 0.5)], 0.9), "#8a9da3", clip=k["body"])),
              cust(lambda a, k: a.paint(a.ellipse_mask(k["x0"] + k["L"] * 0.22, k["mid"] + 1.5, 2.5, 2), "#c8b0a0", 0.8, clip=k["body"]))], eye=1.8)
fish("hillstreamloach", L=36, H=10, peak=0.3, nose=0.9, ped=0.45, back=0.6, mouth="down", tail="fork", tail_len=0.26,
     dorsal=[(0.4, 0.58, 0.6, "round")], anal=[(0.7, 0.82, 0.3, "round")],
     pattern=[spots(30, "#475744", 0.6, 1.1, 0.0, 0.8), cust(lambda a, k: a.paint(a.ellipse_mask(k["x0"] + k["L"] * 0.3, k["mid"] + k["H"] * 0.45, k["L"] * 0.22, 2.0), "#87916c", 0.9))], eye=1.6, eye_y=0.22, gill=False)
fish("mudskipper", L=44, H=12, peak=0.18, nose=0.95, ped=0.5, back=0.55, tail="round", tail_len=0.18,
     dorsal=[(0.3, 0.42, 0.7, "sail"), (0.55, 0.9, 0.4, "long")], anal=[(0.55, 0.9, 0.3, "long")],
     pattern=[spots(30, "#3a3e2a", 0.4, 0.8, 0.0, 0.6), spots(10, "#5ab0e0", 0.3, 0.6, 0.0, 0.5)],
     eye=3.0, eye_y=0.05, eye_x=0.16, gill=False)
fish("sunfish", L=70, H=56, peak=0.5, nose=0.95, ped=0.92, back=0.5, tail="none",
     dorsal=[(0.62, 0.84, 0.55, "tri")], anal=[(0.62, 0.84, 0.55, "tri")], pelvic=False,
     pattern=[spots(30, "#9aa8b4", 0.8, 1.6, 0.0, 1.0), cust(lambda a, k: a.paint(a.poly_mask([(k["x0"] + k["L"] * 0.96, k["mid"] - k["H"] * 0.45), (k["x0"] + k["L"] * 1.1, k["mid"] - k["H"] * 0.3), (k["x0"] + k["L"] * 1.12, k["mid"] + k["H"] * 0.3), (k["x0"] + k["L"] * 0.96, k["mid"] + k["H"] * 0.45)]), "#8a98a6"))],
     eye=2.6, mouth="none", sheen=0.15)


from fish16_critters import ART as _CRITTERS  # noqa: E402
ART.update(_CRITTERS)
