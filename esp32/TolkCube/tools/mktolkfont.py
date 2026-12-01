#!/usr/bin/env python3
"""mktolkfont.py: TOLK-CUBE's letters -> src/tolk/tolkfont.h

TOLK-CUBE is printed like an old newspaper (as NEWS-CUBE): Old Standard TT (SIL OFL 1.1) for the text, with all of
Ukrainian (ґ є і ї ʼ) and Dutch, UnifrakturMaguntia (SIL OFL 1.1) for the masthead. The IPA letters (pronunciations)
come from DejaVu Serif (free licence, Bitstream Vera). The stress mark (U+0301) isn't a letter here: tgfx.cpp draws
it over the vowel before it. Proportional, anti-aliased (4-bit alpha, two pixels a byte), for mText() in tgfx.cpp.
  0 SMALL  Old Standard Italic 17    captions, labels, the short answer in lists, IPA
  1 BODY   Old Standard Regular 20   meanings
  2 SEMI   Old Standard Bold 21      list rows, translations
  3 TITLE  Old Standard Bold 27      what you type, the cards' sentences, page headlines
  4 HEAD   Old Standard Bold 40      the word of an entry
  5 KEY    Old Standard Bold 24      the keyboard
  6 CAPS   Old Standard Bold 14      section headings (in capitals)
  7 MAST   UnifrakturMaguntia 54     the masthead "De Tolk"
  8 ITAL   Old Standard Italic 20    examples
  9 SMALLR Old Standard Regular 17   small Ukrainian (italic Cyrillic letters look too different: т, и, п, д)
Symbols neither has (★ ☆ ✓ ⇄): DejaVu Sans.
Fonts: ../../ErrorCube/tools/fonts (NEWS-CUBE's). Run: python3 tools/mktolkfont.py
"""
import os
from PIL import Image, ImageDraw, ImageFont
import numpy as np
from fontTools.ttLib import TTFont

HERE = os.path.dirname(os.path.abspath(__file__))
F = os.path.join(HERE, '..', '..', 'ErrorCube', 'tools', 'fonts')
DJ = '/usr/share/fonts/truetype/dejavu/'
OUT = os.path.join(HERE, '..', 'src', 'tolk', 'tolkfont.h')

def rng(a, b): return list(range(a, b + 1))
SYMS = [0x2018, 0x2019, 0x201A, 0x201C, 0x201D, 0x201E, 0x2013, 0x2014, 0x2026, 0x20AC, 0x2022, 0x00B7, 0x00B0,
        0x2190, 0x2192, 0x2191, 0x2193, 0x2194, 0x21C4, 0x2713, 0x2212, 0x00D7, 0x2248, 0x2116, 0x2605, 0x2606,
        0x2039, 0x203A, 0x2032, 0x02BC, 0x02B9, 0x2027, 0x2010, 0x2011]
LAT = rng(0x20, 0x7E) + rng(0xA0, 0xFF) + rng(0x100, 0x17F)
CYR = rng(0x400, 0x45F) + [0x490, 0x491]
IPA = rng(0x250, 0x2AF) + rng(0x2B0, 0x2FF) + [0x3B8, 0x3B2, 0x3C7, 0x1D7B, 0x1D4A, 0x2C71]
TEXT = LAT + CYR + SYMS
MASTC = [ord(c) for c in ' DeTolkTOLK-'] + rng(0x41, 0x5A) + rng(0x61, 0x7A)
FONTS = [
    dict(n='SMALL', f='OldStandard-Italic.ttf', fb='DejaVuSerif-Italic.ttf', size=17, chars=TEXT + IPA),
    dict(n='BODY', f='OldStandard-Regular.ttf', fb='DejaVuSerif.ttf', size=20, chars=TEXT + IPA),
    dict(n='SEMI', f='OldStandard-Bold.ttf', fb='DejaVuSerif-Bold.ttf', size=21, chars=TEXT),
    dict(n='TITLE', f='OldStandard-Bold.ttf', fb='DejaVuSerif-Bold.ttf', size=27, chars=TEXT),
    dict(n='HEAD', f='OldStandard-Bold.ttf', fb='DejaVuSerif-Bold.ttf', size=40, chars=TEXT),
    dict(n='KEY', f='OldStandard-Bold.ttf', fb='DejaVuSerif-Bold.ttf', size=24, chars=rng(0x20, 0x7E) + CYR + [0x2019, 0x02BC, 0x2190, 0x2192, 0x00D7]),
    dict(n='CAPS', f='OldStandard-Bold.ttf', fb='DejaVuSerif-Bold.ttf', size=14, chars=TEXT),
    dict(n='MAST', f='UnifrakturMaguntia-Book.ttf', fb='DejaVuSerif-Bold.ttf', size=54, chars=MASTC),
    dict(n='ITAL', f='OldStandard-Italic.ttf', fb='DejaVuSerif-Italic.ttf', size=20, chars=TEXT + IPA),
    dict(n='SMALLR', f='OldStandard-Regular.ttf', fb='DejaVuSerif.ttf', size=17, chars=TEXT),
]

def make(D):
    main = os.path.join(F, D['f']); fb = os.path.join(DJ, D['fb'])
    font = ImageFont.truetype(main, D['size']); cmap = set(TTFont(main).getBestCmap())
    ffont = ImageFont.truetype(fb, D['size'] - 1); fcmap = set(TTFont(fb).getBestCmap())
    sym = os.path.join(DJ, 'DejaVuSans.ttf'); sfont = ImageFont.truetype(sym, D['size'] - 2); scmap = set(TTFont(sym).getBestCmap())
    asc, desc = font.getmetrics()
    glyphs = []; nfb = 0
    for cp in sorted(set(D['chars'])):
        if cp in cmap or cp == 0x20: fo = font
        elif cp in fcmap: fo = ffont; nfb += 1
        elif cp in scmap: fo = sfont; nfb += 1
        else: continue
        ch = chr(cp)
        adv = int(round(fo.getlength(ch)))
        x0, y0, x1, y1 = fo.getbbox(ch, anchor='ls')
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        if w == 0 or h == 0:
            glyphs.append((cp, 0, 0, 0, 0, adv, b'')); continue
        im = Image.new('L', (w, h), 0)
        ImageDraw.Draw(im).text((-x0, -y0), ch, fill=255, font=fo, anchor='ls')
        a = np.round(np.asarray(im, dtype=np.float32) / 255.0 * 15).astype(np.uint8).flatten()
        if len(a) % 2: a = np.append(a, 0)
        glyphs.append((cp, x0, y0, w, h, adv, ((a[0::2] << 4) | a[1::2]).astype(np.uint8).tobytes()))
    return asc, desc, glyphs, nfb

out = ['// tolkfont.h: made by tools/mktolkfont.py (Old Standard TT, UnifrakturMaguntia: SIL OFL 1.1; IPA: DejaVu Serif). Do not edit.',
       '// 4-bit alpha, two pixels a byte (high nibble first), rows of w pixels. x / y = where the box starts from the pen',
       '// on the baseline; adv = how far the pen moves.',
       '#pragma once', '#include <stdint.h>',
       'struct MGlyph { uint16_t cp; int8_t x, y; uint8_t w, h, adv; uint32_t off; };',
       'struct MFont { uint8_t size, asc, desc, lh; uint16_t n; const MGlyph* g; const uint8_t* data; };', '']
total = 0
for D in FONTS:
    asc, desc, gl, nfb = make(D)
    data = bytearray(); recs = []
    for cp, x, y, w, h, adv, b in gl:
        recs.append('{0x%04X,%d,%d,%d,%d,%d,%d}' % (cp, x, y, w, h, min(255, adv), len(data)))
        data += b
    total += len(data); n = D['n']
    out.append('static const uint8_t TF_%s_DATA[%d] = {' % (n, max(1, len(data))))
    for i in range(0, len(data), 48): out.append(','.join(str(v) for v in data[i:i + 48]) + ',')
    out.append('};')
    out.append('static const MGlyph TF_%s_GLYPHS[%d] = {' % (n, len(recs)))
    for i in range(0, len(recs), 6): out.append(','.join(recs[i:i + 6]) + ',')
    out.append('};')
    out.append('static const MFont TFN_%s = {%d, %d, %d, %d, %d, TF_%s_GLYPHS, TF_%s_DATA};' % (n, D['size'], asc, desc, int(round(D['size'] * 1.28)), len(recs), n, n))
    out.append('')
    print('%s: %d glyphs (%d from DejaVu), %d bytes' % (n, len(recs), nfb, len(data)))
out.append('static const MFont* const TOLK_FONTS[] = {%s};' % ', '.join('&TFN_' + D['n'] for D in FONTS))
open(OUT, 'w').write('\n'.join(out) + '\n')
print('total', total, 'bytes ->', OUT)
