#!/usr/bin/env python3
# Turns tools/Oswald.ttf (SIL Open Font License, tools/Oswald-OFL.txt) into fontdata.h: two 1-bit bitmap fonts for
# MUSIC.EXE: BIG (bold, for the word art and the titles; scaled down on the board with smoothing) and SMALL (artist,
# album, labels). Latin, Latin-1 accents and Cyrillic (Ukrainian too).  Run: python3 tools/mkfont.py
import os
from PIL import Image, ImageDraw, ImageFont
HERE = os.path.dirname(os.path.abspath(__file__))
CPS = list(range(0x20, 0x7F)) + list(range(0xA0, 0x100)) + list(range(0x400, 0x460)) + [0x490, 0x491, 0x2019, 0x201C, 0x201D, 0x2013, 0x2014, 0x2026]

def make(name, size, wght):
    f = ImageFont.truetype(os.path.join(HERE, 'Oswald.ttf'), size)
    try: f.set_variation_by_axes([wght])
    except Exception: pass
    asc, desc = f.getmetrics()
    glyphs, data = [], bytearray()
    for cp in CPS:
        ch = chr(cp)
        try: adv = int(round(f.getlength(ch)))
        except Exception: continue
        box = f.getbbox(ch)            # relative to the origin at the top of the ascent
        w, h = max(0, box[2] - box[0]), max(0, box[3] - box[1])
        bits = bytearray()
        if w and h:
            im = Image.new('L', (w, h), 0)
            ImageDraw.Draw(im).text((-box[0], -box[1]), ch, font=f, fill=255)
            px = im.load()
            for y in range(h):
                row = 0; n = 0
                for x in range(w):
                    row = (row << 1) | (1 if px[x, y] >= 128 else 0); n += 1
                    if n == 8: bits.append(row); row = 0; n = 0
                if n: bits.append(row << (8 - n))
        glyphs.append((cp, w, h, box[0], box[1], adv, len(data)))
        data += bits
    out = [f'// {name}: Oswald (wght {wght}) at {size} px, 1 bit, rows padded to bytes. Made by tools/mkfont.py.',
           f'static const FtGlyph FT_{name}_G[] = {{']
    for g in glyphs: out.append('  {%d, %d, %d, %d, %d, %d, %d},' % g)
    out.append('};')
    out.append(f'static const uint8_t FT_{name}_D[] = {{')
    for i in range(0, len(data), 24): out.append('  ' + ', '.join('0x%02x' % b for b in data[i:i + 24]) + ',')
    out.append('};')
    out.append(f'static const FtFont FT_{name} = {{FT_{name}_G, {len(glyphs)}, FT_{name}_D, {asc}, {desc}}};')
    print(name, len(glyphs), 'glyphs', len(data), 'bytes, ascent', asc, 'descent', desc)
    return '\n'.join(out)

hdr = ['// MUSIC.EXE fonts, made by tools/mkfont.py from Oswald (SIL Open Font License 1.1, see tools/Oswald-OFL.txt).',
       '#pragma once', '#include "font.h"', '']
hdr.append(make('BIG', 92, 700))
hdr.append(make('SMALL', 24, 500))
open(os.path.join(HERE, '..', 'fontdata.h'), 'w').write('\n'.join(hdr) + '\n')
