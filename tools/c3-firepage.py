#!/usr/bin/env python3
"""c3-firepage.py: the CAMPFIRE board's page (esp32/C3Fire/fire_page.h) at https://error.blue/c3/fire/ too.

The board serves the page itself (http://campfire.local/). An iPhone only lets a page use the microphone over
https, so the same page is here, with relay.js in front: its requests go to the board through error.blue's
Home Front relay. Run it whenever fire_page.h changes, then push.

    python3 tools/c3-firepage.py
"""
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
SRC = os.path.join(ROOT, "esp32", "C3Fire", "fire_page.h")
OUT = os.path.join(ROOT, "public", "c3", "fire", "index.html")

src = open(SRC, encoding="utf-8").read()
m = re.search(r'FIRE_PAGE\[\] PROGMEM = R"HTML\((.*?)\)HTML"', src, re.S)
if not m:
    sys.exit("fire_page.h: no FIRE_PAGE")
page = m.group(1)
if page.count("<head>") != 1:
    sys.exit("fire_page.h: expected one <head>")
page = page.replace("<head>", '<head><script src="relay.js"></script>', 1)
os.makedirs(os.path.dirname(OUT), exist_ok=True)
open(OUT, "w", encoding="utf-8").write(page)
print("wrote", os.path.relpath(OUT, ROOT), len(page), "bytes")
