"""Make Q2 Fishing's sound files: python3 tools/sound.py [music|sfx|NAME...]

Writes sound/music/NAME.wav (22.05 kHz mono loops) and sound/sfx/NAME.wav
(44.1 kHz mono), with the names from src/sfx.h. Replace any file with your
own WAV of the same name; this script only rewrites the ones you ask for
(all of them with no arguments).
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from soundlib import master, write_wav  # noqa: E402
import songs  # noqa: E402
import sfx_designs  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent


def names(kind):
    text = (ROOT / "src/sfx.h").read_text()
    block = text[text.index(f"#define {kind}_LIST(X)"):]
    block = block[:block.index("\n\n")]
    return re.findall(r'X\((\w+), "([\w-]+)"\)', block)


def main(argv):
    want = set(argv)
    (ROOT / "sound/music").mkdir(parents=True, exist_ok=True)
    (ROOT / "sound/sfx").mkdir(parents=True, exist_ok=True)
    for _, name in names("MUSIC"):
        if want and not (want & {"music", name}):
            continue
        song, fx = songs.SONGS[name]()
        buf = song.render()
        out = master(buf, song.loop_n, song.sr, **fx)
        write_wav(ROOT / f"sound/music/{name}.wav", out, song.sr)
        print(f"music/{name}.wav  {len(out) / song.sr:5.1f} s")
    for _, name in names("SFX"):
        if want and not (want & {"sfx", name}):
            continue
        y = sfx_designs.make(name)
        write_wav(ROOT / f"sound/sfx/{name}.wav", y, sfx_designs.SR)
        print(f"sfx/{name}.wav  {len(y) / sfx_designs.SR:4.2f} s")


if __name__ == "__main__":
    main(sys.argv[1:])
