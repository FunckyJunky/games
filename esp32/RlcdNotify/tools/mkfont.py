#!/usr/bin/env python3
# Makes fontdata.h for NOTIFY.EXE: 1-bit bitmap fonts drawn from
#   Inter (SIL Open Font License 1.1, tools/Inter-OFL.txt): the notifications' text (titles, messages, names), with
#     Latin, Latin-1 and Latin Extended-A accents, Greek and Cyrillic, so most European messages come out right;
#   Oswald (SIL Open Font License 1.1, tools/Oswald-OFL.txt): the big clock (digits only).
# Run: python3 tools/mkfont.py   (needs Pillow and fontTools)
import os
from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont

HERE = os.path.dirname(os.path.abspath(__file__))
TEXT = (list(range(0x20, 0x7F)) + list(range(0xA0, 0x180)) + list(range(0x218, 0x21C)) + list(range(0x384, 0x3CF)) +
        list(range(0x400, 0x460)) + [0x490, 0x491] + list(range(0x2010, 0x2027)) + [0x2030, 0x2039, 0x203A, 0x20AC, 0x20BD,
        0x20B4, 0x2116, 0x2122, 0x2190, 0x2191, 0x2192, 0x2193, 0x2022, 0x2713])
CLOCK = [ord(c) for c in ' -0123456789:AMP']


def make(name, file, size, cps, wght=None, desc=''):
    path = os.path.join(HERE, file)
    have = TTFont(path).getBestCmap()
    f = ImageFont.truetype(path, size)
    if wght is not None:
        try: f.set_variation_by_axes([wght])
        except Exception: pass
    asc, dsc = f.getmetrics()
    glyphs, data = [], bytearray()
    for cp in cps:
        if cp not in have: continue
        ch = chr(cp)
        adv = int(round(f.getlength(ch)))
        box = f.getbbox(ch)   # relative to the origin at the top of the ascent
        w, h = max(0, box[2] - box[0]), max(0, box[3] - box[1])
        if not (w and h): box = (0, 0, 0, 0); w = h = 0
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
        assert 0 <= w < 256 and 0 <= h < 256 and -128 <= box[0] < 128 and -128 <= box[1] < 128 and adv < 256, (name, cp)
        glyphs.append((cp, w, h, box[0], box[1], adv, len(data)))
        data += bits
    out = [f'// {name}: {desc or file} at {size} px, 1 bit, rows padded to bytes. Made by tools/mkfont.py.',
           f'static const FtGlyph FT_{name}_G[] = {{']
    for g in glyphs: out.append('  {%d, %d, %d, %d, %d, %d, %d},' % g)
    out.append('};')
    out.append(f'static const uint8_t FT_{name}_D[] = {{')
    for i in range(0, len(data), 24): out.append('  ' + ', '.join('0x%02x' % b for b in data[i:i + 24]) + ',')
    out.append('};')
    out.append(f'static const FtFont FT_{name} = {{FT_{name}_G, {len(glyphs)}, FT_{name}_D, {asc}, {dsc}}};')
    print(name, len(glyphs), 'glyphs', len(data), 'bytes, ascent', asc, 'descent', dsc)
    return '\n'.join(out)


hdr = ['// NOTIFY.EXE fonts, made by tools/mkfont.py from Inter and Oswald (both SIL Open Font License 1.1, see tools/).',
       '#pragma once', '#include "font.h"', '']
hdr.append(make('CLOCK', 'Oswald.ttf', 120, CLOCK, 500, 'Oswald (wght 500)'))
hdr.append(make('NAME', 'Inter-Bold.otf', 34, TEXT))
hdr.append(make('TITLE', 'Inter-Bold.otf', 23, TEXT))
hdr.append(make('BODY', 'Inter-SemiBold.otf', 19, TEXT))
hdr.append(make('SMALL', 'Inter-SemiBold.otf', 15, TEXT))
open(os.path.join(HERE, '..', 'fontdata.h'), 'w').write('\n'.join(hdr) + '\n')
