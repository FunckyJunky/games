#!/usr/bin/env python3
"""preview.py: the animated picture for the flasher page, played by the simulator (same code as the knob).
   python3 -I sim/preview.py <doomdemo binary> <tex.bin> <out folder>  ->  preview.webp (animated, 240 px) and screen.png (480 px)"""
import os, subprocess, sys, tempfile
from PIL import Image, ImageDraw

SIM, TEX, OUT = sys.argv[1:4]
script = """
film 0.11
at 1.4
state 1 18 100 260
view 48 2 -50
at 1.7
press
at 1.8
aim 52.5 13.4
at 2.3
press
at 2.4
aim 40.4 -3.7
at 2.9
press
at 3.0
aim 45.5 9.2
at 3.2
turn 1
at 3.35
turn 1
at 3.7
press
at 4.1
press
at 4.8
state 1 19 100 255
aim 50 19
at 5.0
turn 1
at 5.12
turn 1
at 5.24
turn 1
at 5.6
press
at 5.9
state 1 19 100 100
press
at 10.4
"""
with tempfile.TemporaryDirectory() as tmp:
    subprocess.run([SIM, TEX, tmp], input=script, text=True, check=True)
    names = sorted(x for x in os.listdir(tmp) if x.startswith('film'))
    mask = Image.new('L', (480, 480), 0)
    ImageDraw.Draw(mask).ellipse((0, 0, 479, 479), fill=255)
    frames = []
    for name in names:
        im = Image.open(os.path.join(tmp, name)).convert('RGB')
        bg = Image.new('RGB', (480, 480), (17, 19, 24))
        bg.paste(im, (0, 0), mask)
        frames.append(bg)
    os.makedirs(OUT, exist_ok=True)
    frames[int(len(frames) * 0.62)].save(os.path.join(OUT, 'screen.png'))
    small = [fr.resize((240, 240), Image.LANCZOS) for fr in frames]
    small[0].save(os.path.join(OUT, 'preview.webp'), save_all=True, append_images=small[1:], duration=110, loop=0, quality=60, method=6)
    print('frames', len(frames))
