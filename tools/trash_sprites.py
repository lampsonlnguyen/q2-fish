"""Draw the trash sprites in the game's chunky pixel style (art/fish/trash*.png).

python3 tools/trash_sprites.py [ID...]   (Old Boot, Rusty Can and Empty Bottle are
older hand-made sprites and are not drawn here.) Each sprite is a pixel map:
one character per pixel, '.' transparent, the rest from its palette.
"""
import sys
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent

SPRITES = {
    "trashbag": ({
        "o": "6a7480", "w": "e8eef2", "H": "ffffff", "g": "b8c4cc", "s": "8a96a2",
    }, """
..oo........oo....
.o..o......o..o...
.o..o......o..o...
..oooooooooooo....
.oHHHwwwwwwwwwo...
oHHwwwwwwgwwwwwo..
oHwwwwwwwgwwwwwwo.
owwwgwwwwwwwwwwwo.
owwwwgwwwwwwwgwwo.
owwwwwwwwwwwwgwwo.
.owwwwwwgwwwwwwgo.
.ogwwwwwwgwwwwwso.
..oggwwwwwwwggso..
...oosgggggssoo...
......oooooo......
"""),
    "trashtire": ({
        "o": "0c0c10", "r": "2c2c32", "R": "46464e", "H": "62626c", "t": "1c1c20",
    }, """
.......oooooooo.......
.....ooHHRRRRrroo.....
....oHHRRtRRtRRrro....
...oHRtRRRRRRRRtrro...
..oHRRRRooooooRRRrro..
..oRRRoo......oorrro..
.oHRtRo........ortrro.
.oRRRo..........orrro.
.oRRRo..........orrro.
.oRtro..........ortro.
.oRrro..........orrro.
.orrro..........orrro.
..orrroo......oorrro..
..orrrrroooooorrrrro..
...ortrrrrrrrrrrtro...
....orrrtrrrrtrrro....
.....oorrrrrrrroo.....
.......oooooooo.......
"""),
    "trashumbrella": ({
        "o": "5a1414", "R": "e04040", "r": "a82828", "w": "f2eee6", "s": "c8c0b4", "k": "2a2a30", "h": "6a4a2a",
    }, """
..........oo..........
.......ooowwRooo......
.....ooRRwwwwRRRoo....
....oRRRRwwwwwRRRRo...
...oRRRRRwwwwwwRRRRo..
..oRRRRRRwwwwwwRRRRRo.
.orrrrrrrsssssrrrrrrro
.oooo.ooooookooooo.ooo
...........k....o.....
...........k.....o....
...........k..........
...........k..........
...........k..........
........h..k..........
........hhhk..........
.........hh...........
"""),
    "trashnet": ({
        "o": "2a4a3a", "n": "6a9a6a", "N": "9ac08a", "f": "e05a2a", "F": "ffa060", "d": "802a10", "k": "3a7a4a",
    }, """
......oooo.........ooo..
....oonNnNoooo....odFFo.
...onNonNonNonoo.odFFFfo
..onoNnoNnonNnono.dfffo.
.onNoNonNoNonNnNo..ooo..
.oNonNoNonoNnoNnoo......
onNoNnoNonNoNonNnNo.....
oNonNkoNnoNkoNonNoNo....
onNoNnoNnkNonNoNnNnNo...
.oNnoNonNoNonNnoNoNo....
..onNoNnoNnoNonNoNo.....
...ooNnoNoNnoNnoNo......
.....oooNonNoNoNo.......
........oooooooo........
"""),
    "trashcart": ({
        "o": "2c3238", "s": "a8b0b8", "S": "d4dae0", "d": "6c7680", "k": "16181c", "r": "e04a3a", "g": "8a929a",
    }, """
oo........................
.rro......................
..ro......................
...ooooooooooooooooooooooo
...oSsSsSsSsSsSsSsSsSsSsSo
...os.s.s.s.s.s.s.s.s.s.so
....oSsSsSsSsSsSsSsSsSsSo.
....os.s.s.s.s.s.s.s.s.so.
.....oSsSsSsSsSsSsSsSsSo..
.....os.s.s.s.s.s.s.s.so..
......oddddddddddddddddo..
......o...............o...
......oooooooooooooooooo..
.......d..............d...
......kgk............kgk..
......kkk............kkk..
"""),
    "trashsock": ({
        "o": "6a2a2a", "w": "f0ece2", "W": "ffffff", "s": "c8c0b0", "r": "d84040", "R": "f06060",
    }, """
.oooooooo......
.oRRRRRRo......
.owWwwwso......
.orrrrrro......
.owWwwwso......
.owwwwwso......
.orrrrrro......
.owWwwwsoo.....
.owwwwwwsoooo..
.owwwwwwwwwwsoo
.owwwww..wwwwso
.owwwww..wwwwso
..owwwwwwwwwwso
..orrrrrrrrrrro
...oooooooooooo
"""),
    "trashpaper": ({
        "o": "5a5a52", "w": "e8e4d4", "W": "f6f4ea", "g": "c0bba6", "k": "3a3a36", "K": "7a786c",
    }, """
.oooooooooooooooooo.
oWWWWWWWWWWWWWWWWWgo
oWkkkkkkkkkkkkkkkWgo
oWkkkkkkkkkkkkkkkWgo
oWWWWWWWWWWWWWWWWWgo
oWKKKKKKK.KKKKKKKWgo
owwwwwwwwwwwwwwwwwgo
owKKKKKK.wKKKKKKKwgo
owwwwwwwwwwwwwwwwwgo
owKKKKKKKwKKKKK.wwgo
.owwwwwwwwwwwwwwwwgo
..ooggwwwwwwwggwwwgo
....oooggggggoooggo.
.........oooooo..oo.
"""),
    "trashbucket": ({
        "o": "3a2410", "r": "b0602a", "R": "d4844a", "H": "e8a868", "d": "7a3a18", "m": "5a4a2a", "M": "7a6a3a", "s": "8a8e92",
    }, """
...ssssssssss...
..s..........s..
.s............s.
oooooooooooooooo
oMmmMmmmMmmmMmmo
oHRRRrrrrrrrrrdo
.oHRrRrrrdrrrdo.
.oHRRrrdrrrrrdo.
.oRRrrrrrrrdrdo.
..oRrrdrrrrrdo..
..oRrrrrrrdrdo..
..oRRrrrrrrrdo..
...oddddddddo...
...oooooooooo...
"""),
}


def draw(name):
    pal, rows = SPRITES[name]
    rows = [r for r in rows.strip("\n").split("\n")]
    w = max(len(r) for r in rows)
    im = Image.new("RGBA", (w, len(rows)), (0, 0, 0, 0))
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch in ". ":
                continue
            c = pal[ch]
            im.putpixel((x, y), (int(c[0:2], 16), int(c[2:4], 16), int(c[4:6], 16), 255))
    im.save(ROOT / "art" / "fish" / f"{name}.png")
    return im


if __name__ == "__main__":
    for n in sys.argv[1:] or SPRITES:
        draw(n)
        print("art/fish/%s.png" % n)
