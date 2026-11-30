#!/usr/bin/env python3
"""mkpaperfont.py: the newspaper fonts for web apps (ptext() in src/js/jsapp.cpp) -> src/js/paperfont.h

Proportional, anti-aliased (4-bit alpha, two pixels a byte), no glow: ink on paper.
  0 BODY  Old Standard TT Regular   story text
  1 ITAL  Old Standard TT Italic    teasers, captions
  2 BOLD  Old Standard TT Bold      labels, buttons
  3 HEAD  Old Standard TT Bold      headlines
  4 MAST  UnifrakturMaguntia        the masthead (blackletter)
  5 BIG   Old Standard TT Bold      big numbers (temperature, points)
Fonts: SIL Open Font License 1.1 (tools/fonts/*-OFL.txt).   Run: python3 tools/mkpaperfont.py
"""
import os, sys
from PIL import Image, ImageDraw, ImageFont
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
F = os.path.join(HERE, 'fonts')
OUT = os.path.join(HERE, '..', 'src', 'js', 'paperfont.h')

def rng(a, b): return list(range(a, b + 1))
SYMS = [0x2018, 0x2019, 0x201C, 0x201D, 0x2013, 0x2014, 0x2026, 0x20AC, 0x2022, 0x00B7, 0x00B0, 0x2190, 0x2192, 0x25BA, 0x25C4, 0x2713, 0x2717, 0x2116]
TEXT = rng(0x20, 0x7E) + rng(0xA0, 0xFF) + rng(0x100, 0x17F) + SYMS
FONTS = [
    dict(n='BODY', f='OldStandard-Regular.ttf', size=21, chars=TEXT),
    dict(n='ITAL', f='OldStandard-Italic.ttf', size=21, chars=TEXT),
    dict(n='BOLD', f='OldStandard-Bold.ttf', size=19, chars=TEXT),
    dict(n='HEAD', f='OldStandard-Bold.ttf', size=29, chars=TEXT),
    dict(n='MAST', f='UnifrakturMaguntia-Book.ttf', size=50, chars=rng(0x20, 0x7E)),
    dict(n='BIG', f='OldStandard-Bold.ttf', size=64, chars=[ord(c) for c in '0123456789-+.,:%/ '] + [0xB0, 0x2212]),
]

def make(D):
    font = ImageFont.truetype(os.path.join(F, D['f']), D['size'])
    cmap = set()
    try:
        from fontTools.ttLib import TTFont
        cmap = set(TTFont(os.path.join(F, D['f'])).getBestCmap())
    except Exception:
        cmap = None
    asc, desc = font.getmetrics()
    glyphs = []
    for cp in sorted(set(D['chars'])):
        if cmap is not None and cp not in cmap and cp != 0x20:
            continue
        ch = chr(cp)
        adv = int(round(font.getlength(ch)))
        box = font.getbbox(ch, anchor='ls')                  # relative to the pen on the baseline
        x0, y0, x1, y1 = box
        w, h = max(0, x1 - x0), max(0, y1 - y0)
        if w == 0 or h == 0:
            glyphs.append((cp, 0, 0, 0, 0, adv, b''))
            continue
        im = Image.new('L', (w, h), 0)
        ImageDraw.Draw(im).text((-x0, -y0), ch, fill=255, font=font, anchor='ls')
        a = np.round(np.asarray(im, dtype=np.float32) / 255.0 * 15).astype(np.uint8)
        flat = a.flatten()
        if len(flat) % 2: flat = np.append(flat, 0)
        packed = ((flat[0::2] << 4) | flat[1::2]).astype(np.uint8).tobytes()
        glyphs.append((cp, x0, y0, w, h, adv, packed))
    return asc, desc, glyphs

out = ['// paperfont.h: made by tools/mkpaperfont.py (Old Standard TT, UnifrakturMaguntia: SIL OFL 1.1). Do not edit.',
       '// Proportional newspaper letters for web apps (ptext): 4-bit alpha, two pixels a byte (high nibble first),',
       '// rows of w pixels. x / y = where the box starts from the pen on the baseline; adv = how far the pen moves.',
       '#pragma once', '#include <stdint.h>',
       'struct PaperGlyph { uint16_t cp; int8_t x, y; uint8_t w, h, adv; uint32_t off; };',
       'struct PaperFont { uint8_t size, asc, desc, lh; uint16_t n; const PaperGlyph* g; const uint8_t* data; };', '']
total = 0
for D in FONTS:
    asc, desc, gl = make(D)
    data = bytearray(); recs = []
    for cp, x, y, w, h, adv, b in gl:
        recs.append('{0x%04X,%d,%d,%d,%d,%d,%d}' % (cp, x, y, w, h, min(255, adv), len(data)))
        data += b
    total += len(data)
    n = D['n']
    lh = int(round(D['size'] * 1.22))
    out.append('static const uint8_t PF_%s_DATA[%d] = {' % (n, max(1, len(data))))
    for i in range(0, len(data), 48): out.append(','.join(str(v) for v in data[i:i + 48]) + ',')
    out.append('};')
    out.append('static const PaperGlyph PF_%s_GLYPHS[%d] = {' % (n, len(recs)))
    for i in range(0, len(recs), 6): out.append(','.join(recs[i:i + 6]) + ',')
    out.append('};')
    out.append('static const PaperFont PF_%s = {%d, %d, %d, %d, %d, PF_%s_GLYPHS, PF_%s_DATA};' % (n, D['size'], asc, desc, lh, len(recs), n, n))
    out.append('')
    print('%s: %d glyphs, %d bytes, size %d asc %d desc %d lh %d' % (n, len(recs), len(data), D['size'], asc, desc, lh))
out.append('static const PaperFont* const PAPER_FONTS[] = {&PF_BODY, &PF_ITAL, &PF_BOLD, &PF_HEAD, &PF_MAST, &PF_BIG};')
out.append('#define N_PAPER_FONTS 6')
open(OUT, 'w').write('\n'.join(out) + '\n')
print('total', total, 'bytes ->', OUT)
