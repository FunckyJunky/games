"""Copies the page to the site: public/sleeve/index.html on error.blue talks to /api/sleeve (src/sleeve.js)."""
import os, sys
here = os.path.dirname(os.path.abspath(__file__))
repo = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(here)
src = open(os.path.join(here, "static", "index.html"), encoding="utf-8").read()
head = ('<meta name="sleeve-api" content="/api/sleeve">\n<meta name="robots" content="noindex">\n'
        '<meta name="apple-mobile-web-app-capable" content="yes">\n<meta name="mobile-web-app-capable" content="yes">\n'
        '<meta name="apple-mobile-web-app-title" content="SLEEVE">\n<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">\n')
assert "<title>" in src
out = src.replace("<title>", head + "<title>", 1)
dst = os.path.join(repo, "public", "sleeve", "index.html")
os.makedirs(os.path.dirname(dst), exist_ok=True)
open(dst, "w", encoding="utf-8").write(out)
print("wrote", dst)
