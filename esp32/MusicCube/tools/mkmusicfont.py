#!/usr/bin/env python3
"""mkmusicfont.py: MUSIC-CUBE's letters (Inter) -> src/music/musicfont.h

Proportional, anti-aliased (4-bit alpha, two pixels a byte), for mText() in src/music/mgfx.cpp.
  0 SMALL  Inter Medium 15        times, the status line, small labels
  1 BODY   Inter Regular 19       list rows, the artist
  2 SEMI   Inter SemiBold 21      settings rows, list titles
  3 TITLE  Inter Bold 27          the song's title
  4 HEAD   Inter Bold 34          page headings
  5 CLOCK  Inter Display Thin 120 the clock screensaver (digits)
  6 VOL    Inter Display Light 64 the volume number
Fonts: SIL Open Font License 1.1 (tools/fonts/Inter-OFL.txt).   Run: python3 tools/mkmusicfont.py
"""
import os
from PIL import Image, ImageDraw, ImageFont
import numpy as np
from fontTools.ttLib import TTFont

HERE = os.path.dirname(os.path.abspath(__file__))
F = os.path.join(HERE, 'fonts')
OUT = os.path.join(HERE, '..', 'src', 'music', 'musicfont.h')

def rng(a, b): return list(range(a, b + 1))
SYMS = [0x2018, 0x2019, 0x201C, 0x201D, 0x2013, 0x2014, 0x2026, 0x20AC, 0x2022, 0x00B7, 0x00B0, 0x2190, 0x2192, 0x2191, 0x2193, 0x2713, 0x266A, 0x266B, 0x2212, 0x00D7]
TEXT = rng(0x20, 0x7E) + rng(0xA0, 0xFF) + rng(0x100, 0x17F) + rng(0x400, 0x45F) + SYMS
DIG = [ord(c) for c in '0123456789:%-. ']
FONTS = [
    dict(n='SMALL', f='Inter-Medium.otf', size=15, chars=TEXT),
    dict(n='BODY', f='Inter-Regular.otf', size=19, chars=TEXT),
    dict(n='SEMI', f='Inter-SemiBold.otf', size=21, chars=TEXT),
    dict(n='TITLE', f='Inter-Bold.otf', size=27, chars=TEXT),
    dict(n='HEAD', f='Inter-Bold.otf', size=34, chars=rng(0x20, 0x7E) + rng(0xA0, 0xFF)),
    dict(n='CLOCK', f='InterDisplay-Thin.otf', size=120, chars=DIG),
    dict(n='VOL', f='InterDisplay-Light.otf', size=64, chars=DIG),
]

def make(D):
    path = os.path.join(F, D['f'])
    font = ImageFont.truetype(path, D['size'])
    cmap = set(TTFont(path).getBestCmap())
    asc, desc = font.getmetrics()
    glyphs = []
    for cp in sorted(set(D['chars'])):
        if cp not in cmap and cp != 0x20: continue
        ch = chr(cp)
        adv = int(round(font.getlength(ch)))
        x0, y0, x1, y1 = font.getbbox(ch, anchor='ls')
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        if w == 0 or h == 0:
            glyphs.append((cp, 0, 0, 0, 0, adv, b'')); continue
        im = Image.new('L', (w, h), 0)
        ImageDraw.Draw(im).text((-x0, -y0), ch, fill=255, font=font, anchor='ls')
        a = np.round(np.asarray(im, dtype=np.float32) / 255.0 * 15).astype(np.uint8).flatten()
        if len(a) % 2: a = np.append(a, 0)
        glyphs.append((cp, x0, y0, w, h, adv, ((a[0::2] << 4) | a[1::2]).astype(np.uint8).tobytes()))
    return asc, desc, glyphs

out = ['// musicfont.h: made by tools/mkmusicfont.py (Inter: SIL OFL 1.1). Do not edit.',
       '// 4-bit alpha, two pixels a byte (high nibble first), rows of w pixels. x / y = where the box starts from the pen',
       '// on the baseline; adv = how far the pen moves.',
       '#pragma once', '#include <stdint.h>',
       'struct MGlyph { uint16_t cp; int8_t x, y; uint8_t w, h, adv; uint32_t off; };',
       'struct MFont { uint8_t size, asc, desc, lh; uint16_t n; const MGlyph* g; const uint8_t* data; };', '']
total = 0
for D in FONTS:
    asc, desc, gl = make(D)
    data = bytearray(); recs = []
    for cp, x, y, w, h, adv, b in gl:
        recs.append('{0x%04X,%d,%d,%d,%d,%d,%d}' % (cp, x, y, w, h, min(255, adv), len(data)))
        data += b
    total += len(data); n = D['n']
    out.append('static const uint8_t MF_%s_DATA[%d] = {' % (n, max(1, len(data))))
    for i in range(0, len(data), 48): out.append(','.join(str(v) for v in data[i:i + 48]) + ',')
    out.append('};')
    out.append('static const MGlyph MF_%s_GLYPHS[%d] = {' % (n, len(recs)))
    for i in range(0, len(recs), 6): out.append(','.join(recs[i:i + 6]) + ',')
    out.append('};')
    out.append('static const MFont MFN_%s = {%d, %d, %d, %d, %d, MF_%s_GLYPHS, MF_%s_DATA};' % (n, D['size'], asc, desc, int(round(D['size'] * 1.25)), len(recs), n, n))
    out.append('')
    print('%s: %d glyphs, %d bytes' % (n, len(recs), len(data)))
out.append('static const MFont* const MUSIC_FONTS[] = {&MFN_SMALL, &MFN_BODY, &MFN_SEMI, &MFN_TITLE, &MFN_HEAD, &MFN_CLOCK, &MFN_VOL};')
open(OUT, 'w').write('\n'.join(out) + '\n')
print('total', total, 'bytes ->', OUT)
