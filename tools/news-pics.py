#!/usr/bin/env python3
"""news-pics.py: the pictures of a NEWS paper, printed like an old newspaper (halftone ink dots).

  python3 tools/news-pics.py DATE

For every story / thing to learn in public/news/days/DATE.json (and the game of the day):
  - "map": {"focus": ["ESP"], "mark": [[40.42, -3.70, "Madrid"]]}   a locator map (Natural Earth, public domain):
       focus = ISO 3166 alpha-3 codes (shaded darker), mark = dots with a name. Optional "pad" (1 = snug, default 1.6).
  - or a drawing: public/news/days/DATE/art/<id>.svg (viewBox 0 0 440 150, black outlines, grey fills for tones,
       white = paper). The game's drawing: art/game.svg.
writes public/news/days/DATE/<id>.pic (what the cube draws: {"w", "h", "bpp": 1, "s": 1, "d": base64}) and <id>.png
(a preview, for error.blue/news), and sets "pic": "/news/days/DATE/<id>.pic" in DATE.json (and today.json if it's the
same day). Never use photos from the news, and never draw real people: draw places, things, symbols, maps.
"""
import base64, gzip, json, math, os, subprocess, sys
from PIL import Image, ImageDraw, ImageFont
import numpy as np

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
HERE = os.path.join(ROOT, 'tools', 'news')
W, H = 440, 150
PAPER, INK = (239, 230, 207), (28, 26, 22)

def halftone(gray, cell=4.0, solid=0.72):
    """gray: H x W floats, 0 = black ink .. 1 = paper -> 1 bit (True = ink). Dark lines stay solid, tones become a
    45 degree dot screen like a newspaper photo."""
    k = 1.0 - gray
    h, w = k.shape
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    a = math.radians(45)
    u = (x * math.cos(a) + y * math.sin(a)) / cell
    v = (-x * math.sin(a) + y * math.cos(a)) / cell
    t = (2 + np.cos(2 * np.pi * u) + np.cos(2 * np.pi * v)) / 4          # 1 in a dot's middle, 0 between dots
    ink = (t > 1 - k * 1.05) & (k > 0.06)
    return ink | (k >= solid)

def pack(bits):
    flat = bits.astype(np.uint8).flatten()
    pad = (-len(flat)) % 8
    if pad: flat = np.append(flat, np.zeros(pad, np.uint8))
    return base64.b64encode(np.packbits(flat).tobytes()).decode()

def save(bits, base):
    h, w = bits.shape
    json.dump({'w': w, 'h': h, 'bpp': 1, 's': 1, 'd': pack(bits)}, open(base + '.pic', 'w'), separators=(',', ':'))
    im = Image.new('RGB', (w, h), PAPER)
    px = np.array(im); px[bits] = INK
    Image.fromarray(px).save(base + '.png')

def svg_gray(path):
    png = path[:-4] + '.render.png'
    r = subprocess.run(['rsvg-convert', '-w', str(W), '-h', str(H), '-b', 'white', '-o', png, path], capture_output=True, text=True)
    if r.returncode: raise SystemExit(f'{path}: {r.stderr.strip()}')
    g = np.asarray(Image.open(png).convert('L'), dtype=np.float32) / 255.0
    os.remove(png)
    return g

_countries = None
def countries():
    global _countries
    if _countries is None: _countries = json.load(gzip.open(os.path.join(HERE, 'countries.json.gz')))
    return _countries

def map_gray(spec):
    C = countries()
    focus = [c.upper() for c in spec.get('focus', [])]
    marks = spec.get('mark', [])
    xs, ys = [], []
    for c in focus:
        if c not in C: raise SystemExit(f'map: no country {c} (use ISO alpha-3, e.g. NLD, DEU, ESP)')
        for r in C[c]['r']:
            # the main part only for countries far from home (no overseas islands)
            xs += r[0::2]; ys += r[1::2]
    for m in marks: ys.append(m[0]); xs.append(m[1])
    if not xs: raise SystemExit('map: give focus and/or mark')
    if focus and len(focus) == 1 and C[focus[0]]['r']:
        big = max(C[focus[0]]['r'], key=len)                 # the mainland, not far islands
        xs = big[0::2] + [m[1] for m in marks]; ys = big[1::2] + [m[0] for m in marks]
    lon0, lon1, lat0, lat1 = min(xs), max(xs), min(ys), max(ys)
    cl = math.cos(math.radians((lat0 + lat1) / 2))
    pad = float(spec.get('pad', 1.6))
    cx, cy = (lon0 + lon1) / 2, (lat0 + lat1) / 2
    sw, sh = max((lon1 - lon0) * cl, 0.6) * pad, max(lat1 - lat0, 0.6) * pad
    if sw / sh < W / H: sw = sh * W / H
    else: sh = sw * H / W
    def P(lon, lat): return ((lon - cx) * cl / sw + 0.5) * W, (0.5 - (lat - cy) / sh) * H
    im = Image.new('L', (W, H), 255)
    d = ImageDraw.Draw(im)
    for code, c in C.items():
        shade = 150 if code in focus else 222
        for r in c['r']:
            pts = [P(r[i], r[i + 1]) for i in range(0, len(r), 2)]
            if all(p[0] < -50 or p[0] > W + 50 for p in pts) or all(p[1] < -50 or p[1] > H + 50 for p in pts): continue
            d.polygon(pts, fill=shade)
    for code, c in C.items():
        for r in c['r']:
            pts = [P(r[i], r[i + 1]) for i in range(0, len(r), 2)]
            if all(p[0] < -50 or p[0] > W + 50 for p in pts) or all(p[1] < -50 or p[1] > H + 50 for p in pts): continue
            d.line(pts + [pts[0]], fill=0, width=2 if code in focus else 1)
    d.rectangle([0, 0, W - 1, H - 1], outline=0, width=2)
    # marks and names on top, printed solid (not screened): 0 nothing, 1 paper (a halo), 2 ink
    ov = Image.new('L', (W, H), 0)
    o = ImageDraw.Draw(ov)
    font = ImageFont.truetype(os.path.join(HERE, 'OldStandard-Bold.ttf'), 18)
    boxes = []
    for m in marks:
        x, y = P(m[1], m[0])
        o.ellipse([x - 7, y - 7, x + 7, y + 7], fill=1); o.ellipse([x - 4, y - 4, x + 4, y + 4], fill=2)
        boxes.append((x - 7, y - 7, x + 7, y + 7))
    for m in marks:
        if len(m) < 3 or not m[2]: continue
        x, y = P(m[1], m[0])
        tw = o.textlength(m[2], font=font)
        for tx, ty in ((x + 11, y - 12), (x - 11 - tw, y - 12), (x - tw / 2, y - 32), (x - tw / 2, y + 9), (x + 11, y + 4), (x + 11, y - 26)):
            b = (tx - 3, ty, tx + tw + 3, ty + 22)
            if b[0] >= 4 and b[2] <= W - 4 and b[1] >= 4 and b[3] <= H - 4 and not any(b[0] < q[2] and q[0] < b[2] and b[1] < q[3] and q[1] < b[3] for q in boxes):
                break
        boxes.append(b)
        o.text((tx, ty), m[2], font=font, fill=1, stroke_width=3, stroke_fill=1)
        o.text((tx, ty), m[2], font=font, fill=2)
    return np.asarray(im, dtype=np.float32) / 255.0, np.asarray(ov)

def main():
    if len(sys.argv) < 2: raise SystemExit(__doc__)
    date = sys.argv[1]
    days = os.path.join(ROOT, 'public', 'news', 'days')
    pj = os.path.join(days, date + '.json')
    pack_ = json.load(open(pj, encoding='utf-8'))
    out = os.path.join(days, date); art = os.path.join(out, 'art')
    os.makedirs(out, exist_ok=True)
    made = 0
    items = [(it, it['id']) for it in pack_.get('news', []) + pack_.get('learn', [])]
    if pack_.get('game'): items.append((pack_['game'], 'game'))
    for it, iid in items:
        svg = os.path.join(art, iid + '.svg')
        ov = None
        if it.get('map'): g, ov = map_gray(it['map'])
        elif os.path.exists(svg): g = svg_gray(svg)
        else:
            print(f'no picture for {iid} (add "map" or art/{iid}.svg): the app draws its icon'); it.pop('pic', None); continue
        bits = halftone(g)
        if ov is not None: bits[ov == 1] = False; bits[ov == 2] = True
        save(bits, os.path.join(out, iid))
        it['pic'] = f'/news/days/{date}/{iid}.pic'
        made += 1
        print(f'{iid}: {os.path.getsize(os.path.join(out, iid + ".pic"))} bytes')
    txt = json.dumps(pack_, indent=2, ensure_ascii=False) + '\n'
    open(pj, 'w', encoding='utf-8').write(txt)
    tj = os.path.join(ROOT, 'public', 'news', 'today.json')
    try:
        if json.load(open(tj, encoding='utf-8')).get('date') == date: open(tj, 'w', encoding='utf-8').write(txt)
    except Exception: pass
    print(f'{made} pictures for {date} (previews: public/news/days/{date}/*.png)')

if __name__ == '__main__':
    main()
