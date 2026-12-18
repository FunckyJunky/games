#!/usr/bin/env python3
"""rom2png.py rom out.p8.png [label.png] - wrap a 32 KB PICO-8 ROM (from an export's data.pod)
in a 160x205 .p8.png: each byte goes into the low 2 bits of A, R, G, B of one pixel."""
import sys
from PIL import Image, ImageDraw
rom = open(sys.argv[1], 'rb').read()[:0x8000]
assert len(rom) == 0x8000
if len(sys.argv) > 3:
    im = Image.open(sys.argv[3]).convert('RGBA').resize((160, 205))
else:
    im = Image.new('RGBA', (160, 205), (32, 32, 40, 255))
    d = ImageDraw.Draw(im); d.rectangle([16, 24, 143, 151], fill=(0, 0, 0, 255))
data = rom + bytes([41, 0, 2, 7, 0x77]) + bytes(160 * 205 - 0x8005)   # version 41 (0.2.5)
px = im.load()
for i, b in enumerate(data):
    x, y = i % 160, i // 160
    r, g, bb, a = px[x, y]
    px[x, y] = ((r & ~3) | ((b >> 4) & 3), (g & ~3) | ((b >> 2) & 3), (bb & ~3) | (b & 3), (a & ~3) | ((b >> 6) & 3))
im.save(sys.argv[2])
