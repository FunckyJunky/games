#!/usr/bin/env python3
# mkfonts.py: makes EinkClock/fonts.h, the clock faces' typefaces as 1-bit Adafruit-GFX-style fonts (GFXfont).
# Each font is rendered from a TTF/OTF at a pixel size picked so its digits (or capitals) are exactly the asked height,
# then thresholded to black and white. Only the characters a face needs are kept, so the big ones stay small in flash.
# Characters past '~' (0x7E) are the extras below, in that order, from 0x7F up: text.cpp maps UTF-8 onto them.
#   python3 tools/mkfonts.py            (from the EinkClock folder; writes fonts.h)
# Typefaces (all SIL Open Font License or similar, as installed on the build machine): Anton, Archivo Black, Inter, Lora,
# DejaVu Sans Mono.
import os, sys
from PIL import Image, ImageFont, ImageDraw

GF = '/usr/share/fonts/truetype/google-fonts/'
INTER = '/usr/share/fonts/opentype/inter/'
FILES = {
    'anton': GF + 'ofl/anton/Anton-Regular.ttf',
    'archivo': GF + 'ofl/archivoblack/ArchivoBlack-Regular.ttf',
    'inter-black': INTER + 'Inter-Black.otf',
    'inter-xbold': INTER + 'Inter-ExtraBold.otf',
    'inter-bold': INTER + 'Inter-Bold.otf',
    'inter-semi': INTER + 'Inter-SemiBold.otf',
    'inter-medium': INTER + 'Inter-Medium.otf',
    'inter': INTER + 'Inter-Regular.otf',
    'inter-light': INTER + 'Inter-Light.otf',
    'lora': (GF + 'Lora-Variable.ttf', 'Regular'),
    'lora-bold': (GF + 'Lora-Variable.ttf', 'Bold'),
    'lora-italic': (GF + 'Lora-Italic-Variable.ttf', 'Italic'),
    'lora-bolditalic': (GF + 'Lora-Italic-Variable.ttf', 'Bold Italic'),
    'mono': '/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',
}
EXTRAS = 'ÄÖÜäöüßéë°·'           # 0x7F .. 0x89
ASCII = ''.join(chr(c) for c in range(0x20, 0x7F))
FULL = ASCII + EXTRAS
DIGITS = '0123456789:'
UPPER = ' ABCDEFGHIJKLMNOPQRSTUVWXYZ' + 'ÄÖÜ'

# name, typeface, height of the measuring character in pixels, which character to measure, characters, threshold
FONTS = [
    ('F_HUGE',    'anton',        100, '0', DIGITS, 128),     # BIG
    ('F_FLIP',    'anton',         66, '0', DIGITS, 128),     # FLIP cards
    ('F_POSTER',  'anton',        136, '0', DIGITS, 128),     # POSTER (bleeds off the screen)
    ('F_POSTER2', 'archivo',       34, '0', DIGITS, 128),
    ('F_SERIF',   'lora-bold',     64, '0', DIGITS, 128),     # SERIF
    ('F_NUM56',   'inter-xbold',   56, '0', DIGITS, 128),     # CLASSIC, WORLD
    ('F_NUM40',   'inter-bold',    40, '0', DIGITS + '-', 128),
    ('F_NUM28',   'inter-bold',    28, '0', DIGITS + ' .-/%', 128),
    ('F_TEMP44',  'inter-xbold',   44, '0', DIGITS + '-°', 128),  # weather temperatures
    ('F_TEMP30',  'inter-xbold',   30, '0', DIGITS + '-°', 128),
    ('F_SERIF40', 'lora-bold',     40, '0', DIGITS + '-°', 128),  # ENSO
    ('F_SKY',     'anton',         40, '0', DIGITS, 128),     # SKYLINE
    ('F_ROMAN',   'lora-bold',     40, 'X', 'IVXLCDM:', 128),  # ROMAN
    ('F_H24',     'inter-black',   24, 'H', FULL, 128),       # headings, WORDS
    ('F_H18',     'inter-xbold',   18, 'H', FULL, 128),
    ('F_B13',     'inter-bold',    13, 'H', FULL, 128),
    ('F_B10',     'inter-bold',    10, 'H', FULL, 128),
    ('F_M8',      'inter-semi',     8, 'H', FULL, 112),       # small text (a bit bolder: e-ink)
    ('F_S6',      'inter-semi',     6, 'H', FULL, 100),       # tiny labels
    ('F_GRID',    'inter-bold',     9, 'H', UPPER, 112),      # LETTER GRID
    ('F_ITAL15',  'lora-italic',   15, 'H', FULL, 128),       # SERIF, LETTER
    ('F_ITAL11',  'lora-italic',   11, 'H', FULL, 120),
    ('F_SER13',   'lora-bold',     13, 'H', FULL, 128),
    ('F_MONO9',   'mono',           9, 'H', FULL, 116),       # GEEK
    ('F_MONO16',  'mono',          16, 'H', FULL, 128),
]


def code_of(ch):
    if ch in EXTRAS:
        return 0x7F + EXTRAS.index(ch)
    return ord(ch)


def load(face, size):
    f = FILES[face]
    if isinstance(f, tuple):
        font = ImageFont.truetype(f[0], size)
        font.set_variation_by_name(f[1])
        return font
    return ImageFont.truetype(f, size)


def ink_box(font, ch):
    img = Image.new('L', (font.size * 3, font.size * 3), 0)
    ImageDraw.Draw(img).text((font.size, font.size), ch, font=font, fill=255)
    return img.getbbox()


def pick_size(face, height, measure):
    lo, hi = 4, 600
    best = None
    while lo <= hi:
        mid = (lo + hi) // 2
        bb = ink_box(load(face, mid), measure)
        h = bb[3] - bb[1]
        if h <= height:
            best = mid; lo = mid + 1
        else:
            hi = mid - 1
    return best


def render_glyph(font, ch, thr):
    asc, desc = font.getmetrics()
    pad = font.size
    W, H = font.size * 3, font.size * 3
    img = Image.new('L', (W, H), 0)
    ImageDraw.Draw(img).text((pad, pad), ch, font=font, fill=255)
    adv = int(round(font.getlength(ch)))
    bw = img.point(lambda v: 255 if v >= thr else 0)
    bb = bw.getbbox()
    if not bb:
        return [], 0, 0, adv, 0, 0
    x0, y0, x1, y1 = bb
    w, h = x1 - x0, y1 - y0
    bits = []
    px = bw.load()
    for y in range(y0, y1):
        for x in range(x0, x1):
            bits.append(1 if px[x, y] else 0)
    # offsets relative to the pen position on the baseline
    xo = x0 - pad
    yo = y0 - (pad + asc)
    return bits, w, h, adv, xo, yo


def make(name, face, height, measure, chars, thr):
    size = pick_size(face, height, measure)
    font = load(face, size)
    codes = sorted(set(code_of(c) for c in chars))
    first, last = codes[0], codes[-1]
    by_code = {code_of(c): c for c in chars}
    bitmap = []
    glyphs = []
    ymin = 0; ymax = 0
    for code in range(first, last + 1):
        ch = by_code.get(code)
        if ch is None:
            glyphs.append((len(bitmap) // 8, 0, 0, 0, 0, 0))
            continue
        bits, w, h, adv, xo, yo = render_glyph(font, ch, thr)
        while len(bitmap) % 8:
            bitmap.append(0)
        off = len(bitmap) // 8
        bitmap.extend(bits)
        glyphs.append((off, w, h, adv, xo, yo))
        if w:
            ymin = min(ymin, yo); ymax = max(ymax, yo + h)
    while len(bitmap) % 8:
        bitmap.append(0)
    data = bytes(int(''.join(map(str, bitmap[i:i + 8])), 2) for i in range(0, len(bitmap), 8))
    asc, desc = font.getmetrics()
    yadv = asc + desc
    out = []
    out.append(f'// {name}: {face} {size}px ({measure!r} is {height} px tall), {len(data)} bytes')
    out.append(f'static const uint8_t {name}_bits[] PROGMEM = {{')
    for i in range(0, len(data), 24):
        out.append('  ' + ','.join(f'0x{b:02x}' for b in data[i:i + 24]) + ',')
    out.append('};')
    out.append(f'static const GFXglyph {name}_glyphs[] PROGMEM = {{')
    for g in glyphs:
        out.append('  {%d,%d,%d,%d,%d,%d},' % g)
    out.append('};')
    out.append(f'static const GFXfont {name}_font PROGMEM = {{(uint8_t*){name}_bits, (GFXglyph*){name}_glyphs, 0x{first:02x}, 0x{last:02x}, {yadv}}};')
    out.append(f'#define {name} (&{name}_font)')
    return '\n'.join(out), len(data) + 7 * len(glyphs)


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    dst = os.path.join(here, '..', 'fonts.h')
    parts = ['// fonts.h: written by tools/mkfonts.py. Do not edit by hand.',
             '// 1-bit fonts in the Adafruit GFX layout (gfxfont.h), rendered from Open Font License typefaces:',
             '// Anton, Archivo Black, Inter, Lora (SIL OFL 1.1), DejaVu Sans Mono (Bitstream Vera license).',
             '// Characters 0x7F-0x89 are: ' + EXTRAS,
             '#pragma once',
             '#include "gfxfont.h"', '']
    total = 0
    for spec in FONTS:
        src, n = make(*spec)
        parts.append(src); parts.append('')
        total += n
        print(f'{spec[0]:10s} {n:7d} bytes', file=sys.stderr)
    print(f'total {total} bytes', file=sys.stderr)
    open(dst, 'w').write('\n'.join(parts) + '\n')


if __name__ == '__main__':
    main()
