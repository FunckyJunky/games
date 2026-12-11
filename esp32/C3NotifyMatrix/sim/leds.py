# turns sim frames (16x16 RGB, 30/s) into an LED-panel-looking GIF and a contact sheet of a few frames
import sys, numpy as np
from PIL import Image, ImageFilter
src, gif, sheet = sys.argv[1], sys.argv[2], sys.argv[3]
step = int(sys.argv[4]) if len(sys.argv) > 4 else 2
d = np.fromfile(src, np.uint8).reshape(-1, 16, 16, 3).astype(np.float32) / 255.0
C = 18
yy, xx = np.mgrid[0:C, 0:C]
r = np.sqrt((xx - C / 2 + .5) ** 2 + (yy - C / 2 + .5) ** 2)
dot = np.clip(1.3 - r / (C * 0.36), 0, 1) ** 1.5
def led(fr):
    big = np.kron(fr, np.ones((C, C, 1))) * np.tile(dot, (16, 16))[..., None]
    base = np.tile((r < C * 0.38).astype(np.float32) * 0.05, (16, 16))[..., None]
    im = Image.fromarray((np.clip(big + base, 0, 1) * 255).astype(np.uint8))
    glow = im.filter(ImageFilter.GaussianBlur(6))
    return Image.fromarray(np.clip(np.asarray(im, np.float32) + np.asarray(glow, np.float32) * 0.8, 0, 255).astype(np.uint8))
frames = [led(f) for f in d[::step]]
frames[0].save(gif, save_all=True, append_images=frames[1:], duration=int(1000 * step / 30), loop=0)
picks = np.linspace(0, len(d) - 1, 12).astype(int)
W = 16 * C
sh = Image.new('RGB', (W * 6 + 50, W * 2 + 10), (20, 20, 20))
for k, i in enumerate(picks):
    sh.paste(led(d[i]), ((k % 6) * (W + 10), (k // 6) * (W + 10)))
sh.save(sheet)
print(len(d), 'frames ->', gif, sheet)
