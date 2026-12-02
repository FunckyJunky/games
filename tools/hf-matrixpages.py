#!/usr/bin/env python3
"""hf-matrixpages.py: the LED MATRIX's own pages (GAMES & ART, FIREPLACE, MUSIC STUDIO) for Home Front.

The matrix (an ESP32 + 16x16 WS2812B LEDs, sketch "matrix3d") serves these pages itself at http://matrix3d.local:
/apps, /fire and /music. Home Front shows the very same pages on a phone anywhere (error.blue/thuisfront, the
LED MATRIX's panel): this script copies them out of the sketch into public/thuisfront/matrix/, with mx.js in front,
which sends their requests (/fs, /fx?poke=1, ...) to the matrix through Home Front instead of the local network.

    python3 tools/hf-matrixpages.py /path/to/matrix3d        (the sketch folder: apps.h, fire.h, musicpage.h)

Run it again whenever one of the pages changes in the sketch, then push.
"""
import os
import re
import sys

PAGES = [("apps.h", "APPS_PAGE", "apps.html"), ("fire.h", "FIRE_PAGE", "fire.html"), ("musicpage.h", "MUSIC_PAGE", "music.html")]
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "public", "thuisfront", "matrix")


def page(sketch, header, name):
    src = open(os.path.join(sketch, header), encoding="utf-8").read()
    m = re.search(r"char " + name + r'\[\] = R"HTML\((.*?)\)HTML"', src, re.S)
    if not m:
        sys.exit(f"{header}: no {name}")
    return m.group(1)


def adapt(h, header):
    # links between the pages, and back to Home Front instead of the matrix's WiFi page
    for p in ("apps", "fire", "music"):
        h = h.replace(f'href="/{p}"', f'href="{p}.html"').replace(f"location.href = '/{p}'", f"location.href = '{p}.html'")
    h = h.replace('<a href="/">WiFi and Home Front setup</a>', '<a href="/thuisfront/" data-mx="back">&larr; HOME FRONT</a>')
    left = [x for x in re.findall(r'href="/[^"]*"', h) if x != 'href="/thuisfront/"']
    if left:
        sys.exit(f"{header}: links left over: {left}")
    if h.count("<head>") != 1:
        sys.exit(f"{header}: no <head>")
    head = (f'<head>\n<!-- Made by tools/hf-matrixpages.py from the LED MATRIX sketch ({header}): change it there, then run that. -->\n'
            '<meta name="robots" content="noindex">\n<script src="mx.js"></script>\n')
    return h.replace("<head>", head, 1)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    os.makedirs(OUT, exist_ok=True)
    for header, name, out in PAGES:
        h = adapt(page(sys.argv[1], header, name), header)
        with open(os.path.join(OUT, out), "w", encoding="utf-8", newline="\n") as f:
            f.write(h)
        print(f"{out}: {len(h)} bytes")


if __name__ == "__main__":
    main()
