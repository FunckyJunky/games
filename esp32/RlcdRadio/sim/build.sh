#!/bin/sh
# RADIO.EXE on a PC: a made-up ATC recording through the board's decoder, sound handling and screen.
# out/radio.gif (the whole recording), out/preview.gif (for error.blue/rlcd), out/sheet.png, out/extras.png.
set -e
cd "$(dirname "$0")"
mkdir -p out
rm -f out/*.pbm
H=${HELIX:-$HOME/Arduino/libraries/arduino-libhelix/src}
[ -f out/atc.mp3 ] || { python3 mkatc.py out/atc.wav && ffmpeg -loglevel error -y -i out/atc.wav -ac 1 -ar 22050 -b:a 16k out/atc.mp3; }
gcc -O2 -c -w -I"$H" -I"$H/libhelix-mp3" "$H"/libhelix-mp3/*.c && mv -f *.o out/
g++ -O2 -Wall -std=c++17 -DHELIX_LOGGING_ACTIVE=false -I"$H" -o out/sim sim.cpp ../analysis.cpp ../dsp.cpp ../gfx.cpp ../screen.cpp ../battery.cpp \
  ../stations.cpp "$H/utils/helix_memory.cpp" out/*.o
./out/sim
python3 - <<'PY'
import glob
from PIL import Image
def load(p):
    with open(p, 'rb') as f:
        f.readline(); f.readline(); data = f.read()
    im = Image.frombytes('1', (400, 300), data)
    return Image.eval(im.convert('L'), lambda v: 255 - v).point(lambda v: 210 if v else 28).convert('P')
fr = [load(p) for p in sorted(glob.glob('out/r*.pbm'))]
fr[0].save('out/radio.gif', save_all=True, append_images=fr[1:], duration=50, loop=0)
pv = fr[20:260:2]
pv[0].save('out/preview.gif', save_all=True, append_images=pv[1:], duration=100, loop=0)
sheet = Image.new('RGB', (1200, 600))
for k, i in enumerate([25, 60, 100, 150, 190, 300]):
    sheet.paste(fr[min(i, len(fr) - 1)].convert('RGB'), ((k % 3) * 400, (k // 3) * 300))
sheet.save('out/sheet.png')
xs = sorted(glob.glob('out/x*.pbm'))
ex = Image.new('RGB', (400 * len(xs), 300))
for k, p in enumerate(xs): ex.paste(load(p).convert('RGB'), (k * 400, 0))
ex.save('out/extras.png')
print('gifs ok', len(fr))
PY
