# mkfont.py <vt323-latin-400-normal.woff2>: font.h, VT323 (SIL OFL) at 16 px, 8 by 16 a letter, one byte a row
import sys, io
from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont
t = TTFont(sys.argv[1]); t.flavor = None; b = io.BytesIO(); t.save(b); b.seek(0); f = ImageFont.truetype(b, 16)
o = ["/* VT323 by Peter Hull, SIL Open Font License 1.1 (made by mkfont.py) */", "static const unsigned char FONT[95][16]={"]
for c in range(32, 127):
    im = Image.new("1", (8, 16)); ImageDraw.Draw(im).text((0, 0), chr(c), 1, font=f)
    o.append("{" + ",".join(str(sum(128 >> x for x in range(8) if im.getpixel((x, y)))) for y in range(16)) + "},")
open("font.h", "w").write("\n".join(o + ["};", ""]))
