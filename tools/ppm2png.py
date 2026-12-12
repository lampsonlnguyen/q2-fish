#!/usr/bin/env python3
"""Convert the host screenshot dumps (PPM) to PNG. usage: ppm2png.py IN OUT"""
import pathlib, sys
from PIL import Image
src, dst = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
dst.mkdir(parents=True, exist_ok=True)
for p in sorted(src.glob("*.ppm")):
    if p.stem.startswith("rod-"):
        continue   # rod frames feed docs/rods.png only
    Image.open(p).save(dst / (p.stem + ".png"))
