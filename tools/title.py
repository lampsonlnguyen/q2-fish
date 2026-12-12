"""Convert full title artwork into row-major little-endian RGB565 for Q2."""
import struct
import sys
from pathlib import Path
from PIL import Image, ImageOps

source, output = map(Path, sys.argv[1:3])
image = Image.open(source).convert("RGB")
fit = ImageOps.contain(image, (375, 320), Image.Resampling.LANCZOS)
canvas = Image.new("RGB", (375, 320), (8, 26, 54))
canvas.paste(fit, ((375 - fit.width) // 2, (320 - fit.height) // 2))
pixels = bytearray()
for r, g, b in canvas.getdata():
    pixels += struct.pack("<H", ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3))
assert len(pixels) == 240000
output.write_bytes(pixels)
