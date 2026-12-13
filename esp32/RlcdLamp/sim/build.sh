#!/usr/bin/env bash
# LAMP.EXE on a PC: the IR test (sim/irtest.cpp), then its screens (the remote, sending, the lamp off, an effect, a scene) as out/*.pbm -> out/preview.gif
set -e
cd "$(dirname "$0")"
rm -rf out && mkdir -p out
g++ -O2 -Wall -std=c++17 -I. -o out/irtest irtest.cpp ../irtx.cpp ../lamp.cpp ../gfx.cpp ../font.cpp ../battery.cpp
./out/irtest
g++ -O2 -Wall -std=c++17 -o out/sim sim.cpp ../lamp.cpp ../menu.cpp ../font.cpp ../gfx.cpp ../battery.cpp
./out/sim
python3 - <<'PY'
import glob
from PIL import Image
LIGHT, DARK = (206, 208, 198), (28, 30, 30)
def load(p):
    data = open(p, 'rb').read()
    raw = data[data.index(b'\n', data.index(b'\n') + 1) + 1:]
    im = Image.frombytes('1', (400, 300), raw)
    pal = Image.new('P', im.size)
    pal.putpalette(list(DARK) + list(LIGHT) + [0] * 762)
    pal.putdata([1 if v else 0 for v in im.getdata()])
    return pal
fr = [load(p) for p in sorted(glob.glob('out/f_*.pbm'))]
fr[0].save('out/preview.gif', save_all=True, append_images=fr[1:], duration=100, loop=0, optimize=False)
sheet = Image.new('RGB', (1200, 600))
for k, p in enumerate(sorted(glob.glob('out/x_*.pbm'))[:6]):
    sheet.paste(load(p).convert('RGB'), ((k % 3) * 400, (k // 3) * 300))
sheet.save('out/sheet.png')
PY
ls -la out/preview.gif out/sheet.png
