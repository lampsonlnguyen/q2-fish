#!/usr/bin/env python3
"""Paint pixel-art fish sprites from the `look` parameters in data/species.py.

usage: fishart.py OUTDIR [--force] [--sheet sheet.png]

Every sprite faces left, has a transparent background and a dark outline.
Existing PNGs are kept unless --force is given, so hand-edited sprites
survive regeneration.

look keys (all optional except colours):
  body        fish (default), eel, puffer, flat, disc, shark, seahorse, squid
  length, height          body size in px (tail and bill come on top)
  top, mid, belly, fin    colours (hex)
  tail        fork, round, square, flowing, shark, none
  pattern     bars, spots, stripe, stripe_h, rainbow, specks, chain, scales,
              koi, blotches, parr, spots_light, bands, eyebar, surgeon, wavy,
              finlets, scutes, none        (pattern_color sets its colour)
  dorsal, anal              fin height multipliers
  dorsal_span, anal_span    (start, end) along the body, 0 head .. 1 tail
  extras      hump, flat_head, long_snout, dorsal_back, spiny, big_mouth,
              barbels, long_barbels, gill_spot, shiny, big_eye, hood,
              hooked_jaw, teeth, crest, hammer, bill (px), no_dorsal, spots
"""
import math, pathlib, random, sys
from PIL import Image

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent / "data"))
from species import SPECIES  # noqa: E402


def rgb(h):
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def mix(a, b, t):
    return tuple(round(a[i] + (b[i] - a[i]) * t) for i in range(3))


DARK = (16, 22, 30)

# Hand-drawn bodies. Letters: T top, M mid, B belly, F fin, P pattern,
# E eye (dark), W eye highlight; '.' transparent. Outline is added after.
SEAHORSE = """
....TTT.....
...TTTTT....
..TTMMEWT...
MMMMMMMMT...
....MMMMT...
....MMBMTF..
...MMBBMMTF.
...MBBBMMTF.
...MBPBMMTF.
...MBBBMMT..
...MBPBMMT..
....MBBMT...
....MBPMT...
.....MBMT...
.....MBT....
.....MMT....
..TT.MMT....
.TMMT.MT....
.TM..MMT....
..TMMMT.....
...TTT......
"""

SQUID = """
....................TT.....
.................TTTMMT....
..............TTTMMMMMTFF..
P...........TTMMMMPMMMMMFF.
.PP.......TTMMMMMMMMMPMMMFF
...PP...TTMMMMMMPMMMMMMMMFF
P....PPMEWMMMMMMMMMMMMMMMFF
.PPPPPPMMMMMMMMMMMMMMMMMMF.
PP...PPMBBBBBBBBBBBBBBBBFFF
..PPP..PBBBBBBBBBBBBBBBBFF.
.P...PP..BBBBBBBBBBBBBFFF..
P..PP...........BBBBBBF....
..P.....................
"""


KRAKEN = """
..................................TTTTT.....
...............................TTTMMMMMTT...
.............................TTMMMMMMMMMMTT.
...........................TTMMMMPMMMMMMMMMT
..........................TMMMMMMMMMMMPMMMMT
...F.F.......FF..........TMMMPMMMMMMMMMMMMMT
..F.F.F....FF..F.......TTMMMMMMMMMPMMMMMMMMT
.F...F.F..F.....F...TTMMEEWMMMMMMMMMMMMMMMT.
F.....F.FF..FF...FFMMMMEEEMMMMMMMMMPMMMMMT..
.F...F...F.F..F.FMMMMMMMMMMMMMMMMMMMMMMMT...
..FF....F...F..FMMMMMBBBBBBBBBBBBBBBBBMT....
.....FFF...F..FMMMMBBBBBBBBBBBBBBBBBBT......
....F...FFF..FMMMMBBPBBPBBPBBBBBBBT.........
...F......F.FMMFFMMBBBBBBBBBBBT.............
..F..FF...FMMF..FFMMMBBBBBT.................
.F..F..F.FMF......FFMMMM....................
F..F....FMF.........FFF.....................
..F....FF..F..........F.F...................
.F....F.....F..........F....................
F....F.......F..............................
"""


# Extra hand-drawn catches.
EXTRA_GRIDS = {
    "bluetang": """
.......TTTTTTTTT
.....TTPPPPPPPTTT
...TTPPMMMMMMPPTTT...FF
..TPPMMMMMMMMMPPTT..FFF
.TMMMWEMMMMMMMPPPTTFFFF
TMMMMEMMMMMMMPPTTTFFFFF
MMMMMMMMMMMMPPMMTTFFFFF
.MMMMMMMMMMPPBBMTTFFFFF
..MMBMMMMPPPBBBTT..FFFF
...TBBBBPPPBBBTT....FFF
.....TTBBBBBTT.......FF
.......TTTTT
""",
    "balloonfish": """
........F..F..F
........FF.F.FF
.........FFFFF
........TTTTTTT
.....TTTMMMMMMMTTT
...TTMMMMMMMMMMMMMTT
..TMMMPMMMMMMMMMMMMMT..P
.TMMMMMPMMMMMMMMMMMMMT.PW
.TMWEMMPPMMMMMMMMMMMMT.PWW
TMMMEMMPMMMMMMMMMMMMMMTPWW
QMMMMMMPPMMMMMMMMMMMMMTPWP
QQMFMMMPMMMMMMMMMMMMMMTPWW
.QMMFMMMPPMMMMMMMMMMMT.PW
.QMMMMMMPMMMMMMMMMMMMT.P
.TMMMMMMPPMMMMMMMMMMT
..TMMMMMPMMMMMMMMMMT
...TBBBBPBBBBBBBBBT
.....TTBBBBBBBBTT
.......TTTTTTTT
..........FFF
.........F.F.F
""",
    "laketurtle": """
........TTTTTTTT
......TTPPPPPPPPTT
.....TPMMPMMPMMMPPT
....TPMMMPMMPMMMMPTT
.FF.TPMMPPMMPPMMMPTT
FWEFTPMMPMMMPMMPPPTTF
FFFFTPPPPPPPPPPPPPTFFFF
....BBBBBBBBBBBBBB...F
.....FF..FF...FF..FF
....FF..FF...FF....FF
""",
    "crab": """
FF..FF.............FF..FF
FFF.FF.............FF.FFF
.FFFFF.....E.E.....FFFFF
...FFF.....W.W.....FFF
....FFF..TTTTTTT..FFF
.....FFTTMMMMMMMTTFF
..FF..TMMMMMMMMMMMT..FF
....FFTMMMMMMMMMMMTFF
..FF..TBBBBBBBBBBBT..FF
..F..F.TTTTTTTTTTT.F..F
....F.F...........F.F
""",
    "jellyfish": """
.......TTTTTT
....TTTMMMMMMTTT
...TMMMMMMMMMMMMT
..TMMBBMMMMBBMMMMT
.TMMBBMMMMMMBBMMMMT
TMMMMMMMMMMMMMMMMMMT
TBBBBBBBBBBBBBBBBBBT
.PPPPPPPPPPPPPPPPPP
...F..F..F..F..F
...F..F..F..F..F
....F.F...F.F...F
....F..F..F..F..F
...F...F...F...F
.......F
""",
    "starfish": """
..........T
.........TMT
.........TMT
........TMMMT
........TMPMT
TTTTTTTTTMMMTTTTTTTTT
.TMMMMMMMMMMMMMMMMMT
..TMMMPMMMMMPMMMMMT
...TTMMMMMMMMMMMTT
.....TMMMPMMMMMT
.....TMMMMMMMMMT
....TMMMTTTTMMMMT
....TMMT....TMMMT
...TMMT......TMMMT
...TMT........TMT
..TTT..........TTT
""",
    "kelp": """
...........TT
..TT......TMMT
.TMMT.....TMBT..TT
..TMMT...TMMT..TMMT
...TMMT..TMT..TMMT
....TMMT.TMT.TMMT
.....TMMTTMTTMMT
......TMMMMMMMT
...TT..TMMMMMT..TT
..TMMTTTMMMMTTTTMMT
...TMMMMMMMMMMMMMT
.....TTTMMMMMTTT
.......TMMMT
........TMT
........TMT
.......TTTTT
""",
    "trashboot": """
.......TTTTTTT
.......TMMMMMT
.......TPPPPMT
.......TMMMMMT
.......TPPPPMT
.......TMMMMMT
.......TMMMMMT
.......TMMMMMT
...TTTTTMMMMMT
..TMMMMMMMMMMMT
.TMMMMMMMMMMMMT
TBBBBBBBBBBBBBT
PPPPPPPPPPPPPPP
""",
    "trashcan": """
..TTTTTTTT
.TBBBBBBBBT
TBBPPPPBBBT
TMMMMMMMMMT
TMFFMMMMMMT
TMFFMFFFMMT
TMMMMFFFMMT
TMMMMMMMMMT
TMMFFMMMMMT
TMMFFMMMMMT
.TBBBBBBBBT
..TTTTTTTT
""",
    "trashbottle": """
.......FFFF
.......FFFF
........TT
........MT
.......TMMT
......TMMMMT
.....TMBMMMMT
.....TMBMMMMT
.....TMBMMMMT
.....TFFFFFFT
.....TFFFFFFT
.....TMMMMMMT
.....TMMMMMMT
.....TBBBBBBT
......TTTTTT
""",
}


EXTRA_GRIDS.update({
    "alligator": """
.....................T.T.T.T.T.T
...........TTTTTTTTTTTTTTTTTTTTTTTT
..TTTTTTTTTEWMMMMMMMMMMPMMPMMPMMTTTTTT
TTMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMTTTTTT
BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBTTT
......BBBBBBBBBBBBBBBBBBBBBBB....BBBBBBBBBTT
........FF....FF......FF....FF
.......FFF...FFF.....FFF...FFF
""",
    "frog": """
......TTT...TTT
.....TEWT...TEWT
....TMMMMTTTMMMT
...TMMMMMMMMMMMMT
..TMMMPMMMPMMMMMMT
.FFMMMMBBBBMMMMMFF
FF..BBBBBBBBBBB..FF
...FFF.....FFF
..FFFF.....FFFF
""",
    "crayfish": """
FFFF...FF
FMMF..FMF
.FFF.FFF
...FTTTT....P...P
..FTTEWTTTTPTTTPTTT
...FMMMMMMMMMMMMMMMTFF
....BBBBBBBBBBBBBBBFFF
.....F.F.F.F.F.....FF
....F.F.F.F.F
""",
})



# Aquatic animals: custom left-facing pixel silhouettes.
EXTRA_GRIDS.update({
    "tadpole": """
..TTTTT
.TMMEWMT
TMMMMMMT....TT
TBBBBBMTTTTTMTT
.TTTTTMMMMTT
.......TTT
""",
    "toad": """
....TTT....TTT
...TEWT....TEWT
..TMMMMTTTTMMMT
..TMPMMPMMPMMMT
.TMMMPMMPMMPMMMT
FFMMMMBBBBMMMMFF
F...BBBBBBBB...F
..FFF......FFF
""",
    "snail": """
.......TTTTTTT
.....TTMMMMMMMTT
....TMMPPPPPMMMT
...TMMPMMMMPMMMT
...TMMPMPMMPMMMT
...TMMPMPPPPMMMT
....TMMPMMMMMMT
..F..TTTTTTTTT
.EWFFBBBBBBBBBFF
FBBBBBBBBBBBBBBF
FFFFFFFFFFFFFFFF
""",
    "shrimp": """
...........TTTTT
........TTTMMMMTT
....TTTTMMPMMPMMTT
.F.TEWMMMMMMMMMMT
F.FTBBBBBBBBBBBT
..F..F.F.F.F.FT
...........TTMMT
.............TMMT
.............FFFFF
""",
    "bivalve": """
.......TTTT
....TTTMMMMTTT
..TTMMPMMPMMPMTT
.TMMPMMPMMPMMPMMT
TMMMMMMMMMMMMMMMMT
TBBBBBBBBBBBBBBBBT
.PPPPPPPPPPPPPPPP
..TTTTTTTTTTTTTT
""",
    "mussel": """
........TTTTTTTTTT
.....TTTMMMMMMMMMMTT
...TTMMPMMPMMPMMPMMMT
.TTMMMMMMMMMMMMMMMMMMT
TBBBBBBBBBBBBBBBBBBBBT
.TTTTTTTTTTTTTTTTTTT
""",
    "axolotl": """
.....F.F......F.F
......FF......FF
...TTTTFTTTTTTFTTT
..TEWMMMMMMMMMMMMMT
..TMMMMMMMMMMMMMMMMTTTTT
...BBBBBBBBBBBBBBBBMMMMTTTT
.......FF..FF...FF..FF..TTTT
......FFF..FF...FF...FFF
""",
    "newt": """
......TTTT
....TEWMMMTTTTTTTTT
...TMMMMMMPMMPMMPMMTTTTTTTT
....BBBBBBBBBBBBBBMMMMMMMMTTT
.......FF....FF...FF..FF...TT
......FFF...FFF...FF...FFF
""",
    "platypus": """
........TTTTT
......TTMEWMTTTTTTTTTT
FFFFFTMMMMMMMMMMMMMMMMTTT
FFFFFBBBBBBBBBBBBBBBBMMMTTTTTT
.....BBBBBBBBBBBBBBBBBBMMMMMMMT
.......FFF......FFF....TTTTTTTT
......FFFF.....FFFF
""",
    "otter": """
......TTT
....TTEWMT
...TMMMBMMTTTTTTTTTT
...TMMMMMMMMMMMMMMMMTTTTTT
....BBBBBBBBBBBBBBBBBMMMMMTTTT
........FF....FF......TTTTTTTT
.......FFF....FFF
""",
    "croc": """
..................T.T.T.T.T.T
..........TTTTTTTTTTTTTTTTTTTTTT
..TTTTTTTEWMMMMMPMMPMMPMMPMMMMTTTTTT
TTMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMTTTTTT
PBPBPBPBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBMMMTT
........FF..FF.........FF..FF......TTTTTT
.......FFF..FFF.......FFF..FFF
""",
    "hippo": """
.......TTT....TTT
....TTTEWTTTTTEWTTTTTTTTTT
..TTMMMMMMMMMMMMMMMMMMMMMMTTT
TMMMMMMMMMMMMMMMMMMMMMMMMMMMMTT
TMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMT
BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBT
..BBBBBBBBBBBBBBBBBBBBBBBBBBBBT
.....FF....FF........FF....FF
.....FF....FF........FF....FF
""",
    "mudskipper": """
....TTT.TTT
...TEWTTEWT
..TMMMMMMMMTTTTTTT
..TMMMMMMMMMMMMMMMTTT
...BBBBBBBBBBBBBBBFFFT
......FFF....FFF..FFFF
""",
    "dolphin": """
.................TTT
.................TFT
.........TTTTTTTTTFTTTTTTT
....TTTTTEWMMMMMMMMMMMMMMMTTTTTT...FF
TTTTMMMMMMMMMMMMMMMMMMMMMMMMMMMMTTFFFF
BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBTTFF
.......BBBBBFFFBBBBBBBBTTTTTTTT
............FFFF
""",
    "orca": """
...................TT
...................TFT
..................TTFT
........TTTTTTTTTTTTFTTTTTTTTT
...TTTTTEWMMMMMPPPMMMMMMMMMMMTTTTT....FF
TTMMMMMMMMMMMMPPPPPMMMMMMMMMMMMMMMTTFFFF
TMMMMMBBBBBBBBBBBBBMMMMMMMMMMMMMMMTTFFFF
..BBBBBBBBBBBBBBBBBBBBBBBBBBBBTTTT...FF
.......BBBBBFFFFFBBBBBTTTTTTT
............FFFFF
""",
    "octopus": """
........TTTTTTTT
.....TTTMMMMMMMMTTT
....TMMMMMMMMMMMMMMT
...TEWMMMMMMMMMMEWMT
...TMMMMMMMMMMMMMMMT
....TBBBBBBBBBBBBBT
.....FFFFFFFFFFFFF
..FFFF..FFF..FFF..FFFF
FFF..FF.F.F..F.F.FF..FFF
F.....FFF.F..F.FFF.....F
.....F....F..F....F
....FF...FF..FF...FF
""",
    "lobster": """
FF..FF....................FF..FF
FFF.FF....................FF.FFF
.FFFFF....................FFFFF
...FFF....TTTTTTTTTTTT....FFF
.....FFTTTEWMMMMMMMMMTTTTFF
......TMMMMMMMMMMPMMPMMMMTTT
.......BBBBBBBBBBBBBBBBBBMMMMTT
......F.F.F.F.F.F.F.F...FFFFFF
........................FFFFFF
""",
    "oyster": """
.......TTT..TT
....TTTMMMTTMMTT
..TTMMPMMMPMMPMMTT
.TMMMMMMPMMMMMMMPMT
TMMMPMMMMMPMMMMMMMT
.TBBBBBBBBBBBBBBBBT
..TTTPPTTTPPTTPTT
""",
    "seal": """
.......TTTTT
.....TEWMMMMTTTTTTTTTT
....TMMMMMMMMMMMMMMMMMTTT
...TBBBBMMMMMMMMMMMMMMMMMTTTT...FF
....BBBBBBBBBBBBBBBBBBBBBBBBMMTFFFF
........BBBBFFFFFBBBBBBBBTTTTT...FF
............FFFF
""",
    "penguin": """
........TTTT
.......TMEWT
....PPPTMMMMT
.......TBBBBT
......TBBBBBMT
.....TBBBBBBMMT
....TBBBBBBFMMT
....TBBBBBFFMMT
.....TBBBBFFMT
......TBBBBMT
.......PPTPP
""",
    "snake": """
..TTTTT
TEWMMMMTTTT
TBBPPMMMMMTTTTTTTT
...TTTPPPTMMMMMMMTTTT
.........TTTPPPMMMMMTTTTT
..............TTTMMMMMPPTTT
.................TTTTMMMMTTT
.....................TTTTTT
""",
    "scallop": """
...TT.TT.TT.TT
..TMMTMMTMMTMMT
.TMMMMMMMMMMMMMT
TMMMPMMPMMPMMPMMT
TMMMMMMMMMMMMMMMT
.TBBPBBPBBPBBPBT
..TBBBBBBBBBBBT
....TTTTTTTTT
.......TTT
""",
    "seaturtle": """
............TTTTTTTTTT
..........TTPMPMMPMPTT
........TTPMMPMMPMMPTT
...TTT.TTPMMPMMPMMPMPTTT
..TEWFTTPMPMMPMMPMMPMTTTFF
..FFFFBBBBBBBBBBBBBBBBTTFF
......FFFFF........FFFFF
......FFFF..........FFFF
""",
    "walrus": """
......TTTTT
....TEWMMMMTTTTTTTTTT
...TMMMMMMMMMMMMMMMMMTTT
..TMMMMBBBBMMMMMMMMMMMMMTTTT
...TBBBBBBBBBBBBBBBBBBBBBMMTTTFF
...PP..PP..BBBBFFFFFFBBBBTTTTFFF
...PP..PP......FFFFF
""",
    "manatee": """
.......TTTTTTTT
....TTTEWMMMMMMTTTTTTTTTT
..TTMMMMMMMMMMMMMMMMMMMMMTTT
TTMMMMMMMMMMMMMMMMMMMMMMMMMMTTTT
BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBTTTFFF
...BBBBBBBBBFFFFFFBBBBBBBBBTTTTTTFFFFF
............FFFFF
""",
    "narwhal": """
.................TTTTTTTTTTTTTTTT
.............TTTEWMMMMMMMMMMMMMMMTTTTT
PPPPPPPPPPPPTMMMMMPMMPMMPMMPMMPMMMMMMTT....FF
............TBBBBBBBBBBBBBBBBBBBBBBBBMMTTFFFF
...............BBBBBBBFFFFFBBBBBBBBTTTTTT..FF
......................FFFF
""",
})


# Additional shellfish and benthic creature silhouettes.
EXTRA_GRIDS.update({
    "fiddler": """
FF.FF
FFFFF...........FF.FF
.FFF......E.E...FFFF
..FFT.TTTTTTTTTTFF
...FTMMMMMMMMMMT
...TBBBBBBBBBBBT
..F.F.TTTTTTT.F.F
.F.F...........F.F
""",
    "hermit": """
........TTTTTT
......TTMMMMMMTT
.....TMMPPPPMMMT
....TMMPMMMPMMMT
...TTMMPMPPMMMMT
..FEWTMMPMMMMMT
FFFMMTTTTTTTTT
..FBBBBBBBBBF
.F.F.F.F.F.F
""",
    "kingcrab": """
FF.FF...................FF.FF
FFFFF........E.E........FFFFF
..FFFF...T.T.W.W.T.T...FFFF
....FFTTTTTTTTTTTTTTTFF
.....TMMMMMMMMMMMMMMMT
..FFFMMMMMMMMMMMMMMMMMFFF
FF..FBBBBBBBBBBBBBBBBBF..FF
..FF..TTTTTTTTTTTTTTT..FF
FF..FF...............FF..FF
..FF...................FF
""",
    "spinylobster": """
F....................F
.FF.................F
...FF...T.T.T.T....F
.....FFTEWMMMMTTTTF
......TMMMMMPMMPMMTTT
.......BBBBBBBBBBBBMMTT
......F.F.F.F.F.F...FFF
.....F.F.F.F.F.F.....FF
""",
    "horseshoe": """
.......TTTTTTTTTT
....TTTMMMMMMMMMMTTT
..TTMMMMMMMMMMMMMMMMT
.TMMMPMMPMMPMMPMMMMMT
TMMMMMMMMMMMMMMMMMMMMT
TBBBBBBBBBBBBBBBBBBBBTPPPPPPP
.TBBBBBBBBBBBBBBBBBBT
..TTTTTTTTTTTTTTTTTT
""",
    "cucumber": """
.....TTTTTTTTTTTTTT
..TTTMMMMMMMMMMMMMMTT
TTMMPMMPMMPMMPMMPMMMMTT
TMMMMMMMMMMMMMMMMMMMMMMT
TBBBBBBBBBBBBBBBBBBBBBBT
..TTTTTTTTTTTTTTTTTTTT
""",
    "urchin": """
.......F.F.F
...F..F.T.F..F
....FTTTTTTTF
..FTTMMMMMMMTTF
F.TMMMPMPMPMMMT.F
.FTMMPMPMPMPMMTF
F.TMMMMPMPMMMMT.F
..FTBBBBBBBBBTF
....FTTTTTTTF
...F..F.F.F..F
""",
    "sanddollar": """
.......TTTTTT
....TTTMMMMMMTTT
..TTMMMMMPMMMMMMTT
.TMMMPMPMPMPMPMMMT
TMMMMMMPPPMMMMMMMMT
TMMMMPPPPPPPMMMMMMT
.TMMMMMPMPMMMMMMMT
..TBBBBBBBBBBBBBT
....TTTTTTTTTTT
""",
    "slug": """
..F...F
...F.F....F.F.F.F
...TEWTTTFTFTFTFTTTT
..TMMMMMMMMMMMMMMMMMT
..TMMMPMMPMMPMMPMMMFT
...BBBBBBBBBBBBBBBBBT
....FFFFFFFFFFFFFFFF
""",
    "abalone": """
.......TTTTTTTTT
....TTTMMMMMMMMMTTT
..TTMPMPMPMPMMMMMMMT
.TMMMMMMMMMMMMMMMMMMT
TMMMPPPPPPPPPMMMMMMMT
TBBBBBBBBBBBBBBBBBBBBT
.TTTTTTTTTTTTTTTTTTT
""",
    "nautilus": """
........TTTTTTTT
......TTMMMMMMMMTT
.....TMMMPPPPPMMMMT
....TMMPMMMMMPMMM.T
....TMMPMPPPMPMMMMT
...TMMMPMPMMMPMMMMT
..FEWMMMPPPPPMMMMT
.FFMMBBBBBBBBBBBT
F.F.F.F.TTTTTTTT
F..F.F.F
""",
    "ray": """
...........TTT
.........TTMMMTT
.......TTMMMMMMMTT
.....TTMMMMMMMMMMMTT
...TTMMMMMMMMMMMMMMMTT
.TTMMMMMMMMMMMMMMMMMMMTT
TMMMMMMMMMMMMMMMMMMMMMMMTPPPPPPPPPP
.TTBBBBBBBBBBBBBBBBBBBTT
...TTBBBBBBBBBBBBBBBTT
.....TTTTTTTTTTTTTTT
""",
})

# Long-necked lake monster: head, humps, flippers and tapering tail.
EXTRA_GRIDS["nessy"] = """
...TTTTTT
.TTMMMMMTT
TEWMMMMMMT
TMMMMMMMT
.BBBBBMMT
......TMMT
......TMMT
......TMMT...........TTTTTTTT
.......TMMT........TTMMMMMMMMTT
.......TMMT......TTMMMMMMMMMMMMTT
........TMMTTTTTTMMMMMPMMPMMPMMMMTT............TTTT
.........TMMMMMMMMMMMMMMMMMMMMMMMMMTTTTTTTTTTTTMMT
..........TMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMMT
...........TBBBBBBBBBBBBBBBBBBBBBBBBBBBBBMMMMMTT
.............BBBBBBBBBBBBBBBBBBBBBBBBBTTTTTTTT
................FF..FFFF......FF..FFFF
...............FFFFFFFF......FFFFFFFF
..............FFFFFFF.......FFFFFFF
"""


def from_grid(grid, look):
    cols = {"T": rgb(look["top"]), "M": rgb(look["mid"]), "B": rgb(look["belly"]),
            "F": rgb(look["fin"]), "P": rgb(look["pattern_color"]), "E": (18, 20, 26), "W": (250, 250, 245), "Q": (238, 139, 150)}
    px = {}
    for y, row in enumerate(grid.strip("\n").split("\n")):
        for x, ch in enumerate(row):
            if ch in cols:
                px[(x + 2, y + 2)] = cols[ch]
    return px


def paint(look, seed):
    rnd = random.Random(seed)
    body = look.get("body", "fish")
    top, mid, belly = rgb(look["top"]), rgb(look["mid"]), rgb(look["belly"])
    fin, pat = rgb(look["fin"]), rgb(look["pattern_color"])
    outline = mix(top, DARK, 0.72)
    if body in EXTRA_GRIDS:
        return finish(from_grid(EXTRA_GRIDS[body], look), outline)
    if body == "seahorse":
        return finish(from_grid(SEAHORSE, look), outline)
    if body == "squid":
        return finish(from_grid(SQUID, look), outline)
    if body == "kraken":
        return finish(from_grid(KRAKEN, look), outline)
    if body == "whale":
        return whale(look, rnd, top, mid, belly, fin, pat, outline)

    L, H = look["length"], look["height"]
    bill = look.get("bill", 0)
    hmax = H / 2
    if body == "eel":
        body_len, tail_len = L, 0
    elif body in ("disc", "puffer", "flat"):
        body_len = round(L * 0.86); tail_len = L - body_len
    else:
        body_len = round(L * 0.78); tail_len = L - body_len
    x0 = 3 + bill + (3 if look.get("hammer") else 0)
    CH = H * 3 + 12
    cy = CH // 2
    hump = look.get("hump", 0.0)
    px, region = {}, {}

    def profile(t):
        if body == "eel":
            if t < 0.1:
                return 0.55 + 0.45 * math.sqrt(t / 0.1)
            if t > 0.65:
                return max(0.12, 1 - (t - 0.65) / 0.35 * 0.88)
            return 1.0
        if body in ("disc", "puffer", "flat"):
            u = 2 * t - 1
            e = math.sqrt(max(0.0, 1 - u * u))
            floor = 0.18 if body == "puffer" else (0.5 if body == "disc" else 0.3)
            return max(e, floor) if t > 0.5 else max(e, 0.3)
        if look.get("long_snout") or body == "shark":
            if t < 0.45:
                return 0.2 + 0.8 * min(1, t / 0.45) ** 0.75
            k = (t - 0.45) / 0.55
            return 0.3 + 0.7 * math.cos(k * math.pi / 2) ** 1.4
        front = 0.36 + 0.64 * math.sqrt(max(0.0, 1 - (1 - min(1, t / 0.4)) ** 2))
        if t < 0.4:
            return front
        k = (t - 0.4) / 0.6
        return 0.34 + 0.66 * math.cos(k * math.pi / 2) ** 1.3

    def half(t, upper):
        h = hmax * profile(t)
        if upper:
            h *= 1 + hump * math.exp(-((t - 0.38) / 0.18) ** 2)
            if look.get("flat_head") and t < 0.3:
                h *= 0.82 + 0.18 * t / 0.3
        elif body == "shark":
            h *= 0.85
        return h

    def put_fin(x, y, c=None):
        px[(x, y)] = c or (mix(fin, outline, 0.22) if (x % 2) else fin)
        region[(x, y)] = "fin"

    def fin_run(a, b, scale, upper, shape="round"):
        for x in range(x0 + round(a * body_len), x0 + round(b * body_len) + 1):
            t = min(1.0, (x - x0) / body_len)
            k = (t - a) / max(1e-6, b - a)
            if shape == "tri":
                fh = hmax * scale * (k / 0.6 if k < 0.6 else (1 - k) / 0.4 * 0.35)
            elif shape == "swept":
                fh = hmax * scale * (k / 0.75 if k < 0.75 else (1 - k) / 0.25 * 0.6)
            elif shape == "flat":
                fh = hmax * scale
            else:
                fh = hmax * scale * math.sin(math.pi * min(1, k * 0.85 + 0.15)) ** 0.8
            if look.get("spiny") and upper and k < 0.5:
                fh += 1 if x % 2 == 0 else -0.5
            fh += 0.5
            if upper:
                base = cy - half(t, True)
                for y in range(math.floor(base - fh), math.ceil(base) + 1):
                    put_fin(x, y)
            else:
                base = cy + half(t, False) - 0.5
                for y in range(math.floor(base), math.ceil(base + fh) + 1):
                    put_fin(x, y)

    # ---- fins ----
    dscale, ascale = look.get("dorsal", 1.0), look.get("anal", 1.0)
    if body == "eel":
        fin_run(0.18, 1.0, 0.45 * dscale, True, "flat")
        fin_run(0.45, 1.0, 0.4 * ascale, False, "flat")
        if look.get("crest"):
            for i in range(7):
                x = x0 + 2 + i * 2
                for y in range(round(cy - hmax - 2 - (7 - i) * 0.9), round(cy - hmax + 1)):
                    put_fin(x, y, fin)
    elif body == "disc":
        fin_run(0.62, 0.86, 1.4 * dscale, True, "swept")
        fin_run(0.62, 0.86, 1.4 * ascale, False, "swept")
    elif body == "flat":
        fin_run(0.06, 0.92, 0.3, True, "flat")
        fin_run(0.12, 0.92, 0.3, False, "flat")
    elif body == "shark":
        fin_run(0.34, 0.52, 1.25 * dscale, True, "tri")
        fin_run(0.74, 0.8, 0.4, True, "tri")
        fin_run(0.3, 0.44, 1.0, False, "tri")
        fin_run(0.72, 0.78, 0.35, False, "tri")
    elif body == "puffer":
        fin_run(0.7, 0.82, 0.35, True)
        fin_run(0.7, 0.82, 0.3, False)
    else:
        if not look.get("no_dorsal"):
            d0, d1 = look.get("dorsal_span", (0.58, 0.8) if look.get("dorsal_back") else (0.3, 0.68))
            fin_run(d0, d1, 0.42 * dscale, True)
        a0, a1 = look.get("anal_span", (0.62, 0.76))
        fin_run(a0, a1, 0.35 * ascale, False, "swept")
        fin_run(0.3, 0.38, 0.3, False, "swept")

    # ---- tail ----
    tx = x0 + body_len - 1
    ped = hmax * profile(1.0) * 0.95
    kind = look.get("tail", "fork")
    tlen = 0
    if body == "eel" or kind == "none":
        pass
    elif body == "disc":   # clavus: a short frill instead of a tail
        for y in range(round(cy - hmax * 0.55), round(cy + hmax * 0.55) + 1):
            for dx in range(1 + (y % 3 == 0)):
                put_fin(tx + 1 + dx, y)
    else:
        tlen = tail_len + (3 if kind == "flowing" else 0) + (2 if kind == "shark" else 0)
    for dx in range(0, tlen + 1 if tlen else 0):
        k = dx / max(1, tlen)
        if kind == "round":
            spread = ped + (hmax * 1.0 - ped) * math.sin(min(1, k * 1.25) * math.pi / 2) - max(0, k - 0.75) * hmax * 2.4
        elif kind == "flowing":
            spread = ped + hmax * 1.05 * math.sin(k * math.pi * 0.85)
        else:
            spread = ped + (hmax * 1.05 - ped) * k
        if kind == "shark":   # tall swept upper lobe, short lower lobe
            yu = cy - ped - hmax * 1.8 * k
            band = max(1.5, (2 * ped + 1) * (1 - k) * 1.1)
            for y in range(math.floor(yu), math.ceil(yu + band) + 1):
                put_fin(tx + dx, y, fin)
            if k < 0.55:
                yl = cy + ped * (1 - k) - 1
                depth = hmax * 1.1 * (k / 0.55) * (1 - k / 0.55) * 2 + 1
                for y in range(math.floor(yl), math.ceil(yl + depth) + 1):
                    put_fin(tx + dx, y, fin)
            continue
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
            v = dyc / (up if dyc < 0 else dn)
            c = top if v < -0.35 else mid if v < 0.3 else belly
            if body == "flat":
                c = top if v < -0.6 else mid
            if -0.5 < v < -0.25 and (x + y) % 2:
                c = mix(top, mid, 0.5)
            if 0.18 < v < 0.4 and (x + y) % 2 and body != "flat":
                c = mix(mid, belly, 0.5)
            px[(x, y)] = c
            region[(x, y)] = ("body", t, v)

    if look.get("hammer"):
        hw = round(hmax * 1.5)
        for x in range(x0 - 3, x0 + 3):
            for y in range(cy - hw, cy + 2):
                px[(x, y)] = top if y < cy - 1 else mid
                region[(x, y)] = ("body", 0.0, -0.2)
    for i in range(1, bill + 1):
        px[(x0 - i, cy - 1)] = mix(top, outline, 0.2)
        region[(x0 - i, cy - 1)] = ("body", 0.0, -0.3)
        if i < bill * 0.6:
            px[(x0 - i, cy)] = mid
            region[(x0 - i, cy)] = ("body", 0.0, 0.1)

    def body_at(x, y):
        r = region.get((x, y))
        return r if isinstance(r, tuple) else None

    # ---- patterns ----
    p = look.get("pattern", "none")
    for (x, y), r in list(region.items()):
        if not isinstance(r, tuple):
            continue
        _, t, v = r
        c = px[(x, y)]
        if p == "bars":
            for bt in (0.32, 0.45, 0.58, 0.71):
                if abs(t - bt) < 0.045 and v < 0.35:
                    c = mix(c, pat, 0.75)
        elif p == "spots" and v < 0.3 and t > 0.18 and rnd.random() < 0.22:
            c = mix(c, pat, 0.8)
        elif p == "stripe" and t > 0.2 and abs(v - 0.02 + 0.12 * math.sin(t * 22)) < 0.2:
            c = mix(c, pat, 0.85)
        elif p == "stripe_h" and t > 0.15 and -0.14 < v < 0.14:
            c = mix(c, pat, 0.8)
        elif p == "rainbow":
            if t > 0.15 and -0.12 < v < 0.25:
                c = mix(c, pat, 0.7)
            if t > 0.25 and v < 0.05 and rnd.random() < 0.12:
                c = rgb(look["spots"])
        elif p == "specks" and t > 0.2 and v < 0.25 and rnd.random() < 0.09:
            c = pat
        elif p == "chain" and t > 0.2 and -0.6 < v < 0.35 and (x // 2 + (y // 2) * 2) % 3 == 0 and rnd.random() < 0.8:
            c = mix(c, pat, 0.8)
        elif p == "scales" and t > 0.22 and v < 0.35 and (x + 2 * y) % 4 == 0:
            c = mix(c, pat, 0.6)
        elif p == "koi" and t > 0.12:
            n = math.sin(t * 13 + 1.3) + math.sin(v * 4 + t * 7)
            if n > 0.9:
                c = mix(pat, (255, 240, 220), 0.3)
            elif n < -1.2 and v < 0:
                c = pat if look.get("ghost") else (232, 96, 40)
        elif p == "blotches" and t > 0.1:
            n = math.sin(x * 0.9 + y * 0.4) + math.sin(x * 0.37 - y * 1.1) + math.sin(y * 0.8 + 2)
            if n > 1.1:
                c = mix(c, pat, 0.8)
        elif p == "parr" and 0.2 < t < 0.85 and abs(v) < 0.35:
            if abs(((t - 0.2) * 7) % 1 - 0.5) < 0.2:
                c = mix(c, pat, 0.7)
        elif p == "spots_light" and t > 0.15 and v < 0.35 and rnd.random() < 0.13:
            c = pat
        elif p == "bands":
            for bt, w in ((0.2, 0.06), (0.52, 0.07), (0.86, 0.045)):
                d = abs(t - bt)
                if d < w:
                    c = pat
                elif d < w + 0.035:
                    c = DARK
        elif p == "eyebar":
            if abs(t - 0.12) < 0.05:
                c = pat
            if abs(t - 0.78) < 0.05 and abs(v + 0.35) < 0.22:
                c = pat
        elif p == "surgeon":
            if -0.75 < v < -0.35 and 0.15 < t < 0.85:
                c = pat
            if 0.25 < t < 0.4 and -0.4 < v < 0.3:
                c = pat
        elif p == "wavy" and t > 0.2 and v < -0.2 and math.sin(x * 1.3 + y * 1.7) > 0.6:
            c = mix(c, pat, 0.7)
        elif p == "finlets" and t > 0.72 and abs(v) > 0.8 and x % 2 == 0:
            c = pat
        elif p == "scutes":
            for row in (-0.8, -0.05, 0.75):
                if abs(v - row) < 0.14 and x % 3 == 0 and t > 0.15:
                    c = pat
        px[(x, y)] = c
    if p == "rainbow":
        for (x, y), r in region.items():
            if r == "fin" and x > tx and rnd.random() < 0.18:
                px[(x, y)] = rgb(look["spots"])
    if p == "surgeon":
        for (x, y), r in region.items():
            if r == "fin" and x > tx:
                px[(x, y)] = (248, 216, 40)

    for (x, y), r in list(region.items()):
        if isinstance(r, tuple):
            _, t, v = r
            if 0.15 < t < 0.7 and -0.62 < v < -0.45 and body != "flat":
                px[(x, y)] = mix(px[(x, y)], (255, 255, 240), 0.28)
            if v > 0.8:
                px[(x, y)] = mix(px[(x, y)], outline, 0.2)
    if body == "puffer":
        for (x, y), r in list(region.items()):
            if isinstance(r, tuple) and abs(r[2]) > 0.85 and (x + y) % 4 == 0 and 0.1 < r[1] < 0.8:
                q = (x, y + (-1 if r[2] < 0 else 1))
                if q not in px:
                    px[q] = mix(belly, outline, 0.5)

    # gill
    gt = 0.3 if (look.get("long_snout") or body == "shark") else 0.24
    gx = x0 + round(body_len * gt)
    if body == "shark":
        for k in range(4):
            for y in range(round(cy - hmax * 0.4), round(cy + hmax * 0.3)):
                if body_at(gx + k * 2, y):
                    px[(gx + k * 2, y)] = mix(px[(gx + k * 2, y)], outline, 0.5)
    elif body not in ("eel", "flat"):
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
    if body not in ("eel", "shark", "flat", "disc"):
        for (dx, dy) in ((2, 1), (3, 1), (4, 2), (3, 2), (5, 2)):
            if body_at(gx + dx, cy + dy):
                px[(gx + dx, cy + dy)] = mix(fin, outline, 0.15)
    if look.get("hood"):
        for (x, y), r in list(region.items()):
            if isinstance(r, tuple) and r[1] < 0.28 and r[2] < -0.2 and (x + y) % 2 == 0:
                px[(x, y)] = mix((255, 120, 60), px[(x, y)], 0.4)
    # eye
    et = 0.13 if (look.get("long_snout") or body == "shark") else 0.1
    if body == "eel":
        et = 0.05
    ex = x0 + max(2, round(body_len * et))
    ey = cy - max(1, round(hmax * (0.3 if body != "flat" else 0.55)))
    if look.get("hammer"):
        ex, ey = x0 - 2, cy - round(hmax * 1.5) + 1
    if look.get("big_eye"):
        for dx in range(-1, 2):
            for dy in range(-2, 1):
                px[(ex + dx, ey + dy)] = (240, 236, 228)
        px[(ex, ey - 1)] = (18, 20, 26); px[(ex - 1, ey - 1)] = (18, 20, 26)
    else:
        big = H >= 12
        for (dx, dy) in ((0, 0), (1, 0), (0, 1), (1, 1)) if big else ((0, 0), (1, 0)):
            px[(ex + dx, ey + dy)] = (18, 20, 26)
        px[(ex, ey)] = (250, 250, 245)
    if body == "flat":
        px[(ex + 4, ey - 1)] = (18, 20, 26); px[(ex + 4, ey - 2)] = (250, 250, 245)
    # mouth
    my = cy + (1 if not look.get("big_mouth") else 0)
    if body == "shark":
        my = cy + round(hmax * 0.4)
    mlen = 5 if (look.get("big_mouth") or body == "shark") else (3 if look.get("long_snout") else 1)
    for dx in range(mlen):
        q = (x0 + dx + (2 if body == "shark" else 0), my)
        if body_at(*q):
            px[q] = mix(outline, mid, 0.2)
            if look.get("teeth") and dx % 2 == 0 and body_at(q[0], q[1] - 1):
                px[(q[0], q[1] - 1)] = (250, 250, 250)
    if look.get("hooked_jaw"):
        px[(x0 - 1, my)] = outline; px[(x0 - 1, my - 1)] = outline
    if look.get("barbels"):
        n = 6 if look.get("long_barbels") else 3
        for i in range(n):
            q = (x0 - 1 - i // 2, my + 1 + i // 2)
            if q not in px:
                px[q] = outline
        if look.get("long_barbels"):
            for i in range(5):
                q = (x0 + 1 - i, cy - 2 - i // 3)
                if q not in px:
                    px[q] = outline
    if look.get("shiny"):
        for (dx, dy) in ((round(body_len * 0.35), -round(hmax * 0.5)), (round(body_len * 0.55), -round(hmax * 0.2))):
            px[(x0 + dx, cy + dy)] = (255, 255, 255)
    return finish(px, outline)


def whale(look, rnd, top, mid, belly, fin, pat, outline):
    """A sperm whale: boxy head, low jaw, wrinkled body, horizontal flukes."""
    L, H = 64, 20
    cy, x0 = 14, 2
    px = {}

    def half_up(t):
        if t < 0.04:
            return H / 2 * (0.6 + 0.4 * t / 0.04)
        if t < 0.42:
            return H / 2
        return H / 2 * max(0.16, 1 - (t - 0.42) / 0.53 * 0.9)

    def half_dn(t):
        if t < 0.38:
            return H / 2 * (0.75 + 0.25 * min(1, t / 0.12))
        return half_up(t) * 0.95

    body_len = 54
    for x in range(x0, x0 + body_len):
        t = (x - x0 + 0.5) / body_len
        up, dn = half_up(t), half_dn(t)
        for y in range(round(cy - up), round(cy + dn) + 1):
            v = (y - cy) / (up if y < cy else dn)
            c = top if v < -0.5 else mid if v < 0.45 else belly
            if t > 0.4 and (x * 3 + y * 5) % 11 == 0:
                c = mix(c, pat, 0.7)               # wrinkles
            px[(x, y)] = c
    # scars
    for (sx, sy, n) in ((18, -4, 6), (30, -2, 5), (24, 2, 4)):
        for i in range(n):
            px[(x0 + sx + i, cy + sy + i // 2)] = pat
    # jaw line, eye, flipper
    for x in range(x0 + 2, x0 + 20):
        px[(x, cy + 6)] = mix(outline, mid, 0.3)
    for (dx, dy) in ((0, 0), (1, 0)):
        px[(x0 + 22 + dx, cy + 3 + dy)] = (24, 28, 36)
    for i in range(7):
        for j in range(3 - i // 3):
            px[(x0 + 26 + i, cy + 7 + j + i // 2)] = fin
    # flukes: wide horizontal tail seen from the side
    tx = x0 + body_len
    for dx in range(10):
        spread = 1 + dx * 0.7
        for y in range(round(cy + 5 - spread), round(cy + 5 + spread * 0.4) + 1):
            px[(tx + dx, y - 4)] = fin
    return finish(px, outline)


def finish(px, outline):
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
        scale, cols = 3, 6
        cw = max(im.width for _, im in imgs) * scale + 16
        chh = max(im.height for _, im in imgs) * scale + 16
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
