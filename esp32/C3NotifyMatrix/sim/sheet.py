# a contact sheet of chosen moments: sheet.py frames.bin out.png t1,t2,... (seconds)
import sys, numpy as np
from PIL import Image, ImageFilter, ImageDraw
src, out, ts = sys.argv[1], sys.argv[2], [float(x) for x in sys.argv[3].split(',')]
d = np.fromfile(src, np.uint8).reshape(-1, 16, 16, 3).astype(np.float32) / 255.0
C = 14
yy, xx = np.mgrid[0:C, 0:C]
r = np.sqrt((xx - C / 2 + .5) ** 2 + (yy - C / 2 + .5) ** 2)
dot = np.clip(1.3 - r / (C * 0.36), 0, 1) ** 1.5
def led(fr):
    big = np.kron(fr, np.ones((C, C, 1))) * np.tile(dot, (16, 16))[..., None]
    base = np.tile((r < C * 0.38).astype(np.float32) * 0.05, (16, 16))[..., None]
    im = Image.fromarray((np.clip(big + base, 0, 1) * 255).astype(np.uint8))
    glow = im.filter(ImageFilter.GaussianBlur(5))
    return Image.fromarray(np.clip(np.asarray(im, np.float32) + np.asarray(glow, np.float32) * 0.7, 0, 255).astype(np.uint8))
W = 16 * C; cols = min(8, len(ts)); rows = (len(ts) + cols - 1) // cols
sh = Image.new('RGB', (cols * (W + 8), rows * (W + 22)), (24, 24, 24))
dr = ImageDraw.Draw(sh)
for k, t in enumerate(ts):
    i = min(len(d) - 1, int(t * 30))
    x, y = (k % cols) * (W + 8), (k // cols) * (W + 22)
    sh.paste(led(d[i]), (x, y + 18)); dr.text((x + 4, y + 3), f"{t:.2f}s", fill=(200, 200, 200))
sh.save(out)
