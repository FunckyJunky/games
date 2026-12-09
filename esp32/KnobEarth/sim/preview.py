#!/usr/bin/env python3
"""preview.py: the animated picture for the flasher page, drawn by the simulator (same code as the knob).
   python3 -I sim/preview.py <earthsim binary> <tex.bin> <out folder>   ->  preview.webp (animated, 240 px) and screen.png (480 px)"""
import os, subprocess, sys, tempfile
from PIL import Image, ImageDraw

SIM, TEX, OUT = sys.argv[1:4]
lines = []
n = 0
def f(lon, tilt, sun, body, morph, fast=False):
    global n
    lines.append(f"f{n:03d}{'_fast' if fast else ''} {lon:.2f} {tilt:.2f} {sun:.2f} {body} {morph:.3f}")
    n += 1
for i in range(16):  f(10 - i * 2.0, 23, -34, 'earth', 1)                       # turning by itself
for i in range(14):  f(-22 - i * 0.5, 23, -34 + i * 11, 'earth', 1)             # knob: the sun goes round, night lights
for i in range(6):   f(-29, 23, 120 - i * 3, 'earth', 1)
for i in range(14):  f(-29 - i * 0.6, 23, 105 - i * 3.5, 'moon', i / 13)        # press: the Moon
for i in range(16):  f(-37 - i * 1.5, 23, 60 - i * 6, 'moon', 1)
with tempfile.TemporaryDirectory() as tmp:
    subprocess.run([SIM, TEX, tmp], input='\n'.join(lines) + '\n', text=True, check=True)
    names = sorted(x for x in os.listdir(tmp) if x.endswith('.ppm'))
    mask = Image.new('L', (480, 480), 0)
    ImageDraw.Draw(mask).ellipse((0, 0, 479, 479), fill=255)
    frames = []
    for name in names:
        im = Image.open(os.path.join(tmp, name)).convert('RGB')
        bg = Image.new('RGB', (480, 480), (17, 19, 24))
        bg.paste(im, (0, 0), mask)
        frames.append(bg)
    os.makedirs(OUT, exist_ok=True)
    frames[0].save(os.path.join(OUT, 'screen.png'))
    small = [fr.resize((240, 240), Image.LANCZOS) for fr in frames]
    small[0].save(os.path.join(OUT, 'preview.webp'), save_all=True, append_images=small[1:], duration=90, loop=0, quality=72, method=5)
print('frames', len(lines))
