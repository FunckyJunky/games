#!/usr/bin/env python3
# topng.py <dir>: turns the sim's .pbm screens into e-paper-coloured PNGs, 2x, and a contact sheet of the faces.
import glob, os, sys
from PIL import Image, ImageDraw, ImageFont

PAPER, INK = (232, 230, 223), (30, 30, 32)
d = sys.argv[1] if len(sys.argv) > 1 else 'out'
NAMES = ["BIG", "ERROR-DOS", "CLASSIC", "ANALOG", "BAUHAUS", "FLIP", "SEGMENT", "DOT MATRIX", "NIXIE", "WORDS",
         "LETTER GRID", "BINARY", "ROMAN", "SERIF", "POSTER", "CALENDAR", "PROGRESS", "RINGS", "24 HOUR", "WORLD",
         "GEEK", "DOTS", "WEATHER", "FORECAST", "DAY GRAPH", "WEATHER DIAL", "DOS WEATHER", "BIG + WEATHER",
         "SKYLINE", "HORIZON", "ENSO", "WEATHER TYPE", "TOPO", "HALFTONE"]


def paper(img, scale):
    img = img.convert('L')
    img = img.resize((img.width * scale, img.height * scale), Image.NEAREST)
    rgb = Image.new('RGB', img.size, PAPER)
    rgb.paste(Image.new('RGB', img.size, INK), mask=img.point(lambda v: 255 if v < 128 else 0))
    return rgb


faces = []
for p in sorted(glob.glob(os.path.join(d, '*.pbm'))):
    im = Image.open(p)
    paper(im, 2).save(p[:-4] + '.png')
    paper(im, 1).save(p[:-4] + '_1x.png')
    if os.path.basename(p).startswith('face'):
        faces.append(im)
    os.remove(p)

if faces:
    cols, pad = 3, 16
    w, h = 250 * 2, 122 * 2
    rows = (len(faces) + cols - 1) // cols
    sheet = Image.new('RGB', (cols * (w + pad) + pad, rows * (h + pad + 22) + pad), (40, 40, 40))
    dr = ImageDraw.Draw(sheet)
    try:
        f = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 15)
    except Exception:
        f = None
    for i, im in enumerate(faces):
        x = pad + (i % cols) * (w + pad)
        y = pad + (i // cols) * (h + pad + 22)
        dr.text((x, y), f'{i + 1:02d} {NAMES[i] if i < len(NAMES) else ""}', fill=(220, 220, 210), font=f)
        sheet.paste(paper(im, 2), (x, y + 20))
    sheet.save(os.path.join(d, 'sheet.png'))
