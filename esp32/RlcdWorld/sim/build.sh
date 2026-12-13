#!/usr/bin/env bash
# WORLD.EXE on a PC: makes a test song (sections, beats, a melody), scans it into a score the way the board does
# (saved and read back), then draws the world from it while the song "plays": out/w_*.pbm -> out/*.gif,
# out/preview.gif (for error.blue/rlcd), out/sheet.png.
set -e
cd "$(dirname "$0")"
rm -rf out && mkdir -p out
g++ -O2 -Wall -std=c++17 -o out/sim sim.cpp ../analysis.cpp ../analysis_scan.cpp ../score.cpp ../world.cpp ../notes.cpp ../menu.cpp ../font.cpp ../gfx.cpp ../battery.cpp
./out/sim "$@"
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
groups = sorted({p.split('/')[-1].rsplit('_', 1)[0] for p in glob.glob('out/w*_*.pbm')})
preview, sheet = [], Image.new('RGB', (1200, 300 * ((len(groups) + 2) // 3)))
for k, g in enumerate(groups):
    frames = [load(p) for p in sorted(glob.glob(f'out/{g}_*.pbm'))]
    frames[0].save(f'out/{g}.gif', save_all=True, append_images=frames[1:], duration=50, loop=0, optimize=False)
    preview += frames[::3][:24]
    sheet.paste(frames[len(frames) // 2].convert('RGB'), ((k % 3) * 400, (k // 3) * 300))
preview[0].save('out/preview.gif', save_all=True, append_images=preview[1:], duration=100, loop=0, optimize=False)
sheet.save('out/sheet.png')
for x in sorted(glob.glob('out/x*.pbm')): load(x).convert('RGB').save(x[:-4] + '.png')
PY
ls -la out/preview.gif out/sheet.png
