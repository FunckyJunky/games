#!/usr/bin/env bash
# Draws NOTIFY.EXE screens on a PC with made-up notifications (see sim.cpp): out/sNN.gif per screen,
# out/preview.gif (all views, for error.blue/rlcd), out/sheet.png and out/extras.png.
set -e
cd "$(dirname "$0")"
rm -rf out && mkdir -p out
g++ -O2 -Wall -std=c++17 -o out/sim sim.cpp ../views.cpp ../font.cpp ../gfx.cpp ../battery.cpp ../inbox.cpp
./out/sim "$@"
python3 - <<'EOF'
import glob
from PIL import Image
LIGHT, DARK = (206, 208, 198), (28, 30, 30)
def load(p):
    data = open(p, 'rb').read()
    raw = data[data.index(b'\n', data.index(b'\n') + 1) + 1:]   # after "P4\nW H\n"
    im = Image.frombytes('1', (400, 300), raw)                   # bit 1 -> 255 (our "lit")
    pal = Image.new('P', im.size)
    pal.putpalette(list(DARK) + list(LIGHT) + [0] * 762)
    pal.putdata([1 if v else 0 for v in im.getdata()])
    return pal
modes = sorted({p.split('/')[-1][:3] for p in glob.glob('out/s*_*.pbm')})
preview, durs, sheet = [], [], Image.new('RGB', (1200, 900))
for k, m in enumerate(modes):
    frames = [load(p) for p in sorted(glob.glob(f'out/{m}_*.pbm'))]
    frames[0].save(f'out/{m}.gif', save_all=True, append_images=frames[1:], duration=100, loop=0, optimize=False)
    sheet.paste(frames[min(len(frames) - 1, 12)].convert('RGB'), ((k % 3) * 400, (k // 3) * 300))
    if m == 's06': continue
    step = 2 if m in ('s04',) else 5
    for f in frames[::step][:8]: preview.append(f); durs.append(100 * step)
preview[0].save('out/preview.gif', save_all=True, append_images=preview[1:], duration=durs, loop=0, optimize=False)
sheet.save('out/sheet.png')
xs = sorted(glob.glob('out/x*_000.pbm'))
ex = Image.new('RGB', (2000, 300 * ((len(xs) + 4) // 5)))
for k, p in enumerate(xs): ex.paste(load(p).convert('RGB'), ((k % 5) * 400, (k // 5) * 300))
ex.save('out/extras.png')
EOF
ls -la out/preview.gif out/sheet.png
