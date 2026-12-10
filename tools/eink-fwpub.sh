#!/bin/bash
# eink-fwpub.sh <sketch folder> <build folder>: put a build of a CrowPanel 2.13" e-paper program on the site, for the
# Chrome flasher at error.blue/eink. Reads <sketch>/program.json (id, name, versionDefine, about, settime, box),
# copies the build's .bins to public/eink/programs/<id>/, and for a program with "faces": true also the sim's pictures
# of every face (programs/<id>/faces/NN.png, 250x122) and an animated screen.gif of them. Writes its entry in
# public/eink/programs.json.
#   esp32/EinkClock/sim/build.sh          (draws the faces into esp32/EinkClock/sim/out)
#   arduino-cli compile --fqbn "espressif:esp32:esp32s3:CDCOnBoot=default,FlashSize=8M,PartitionScheme=default_8MB" \
#     --build-path /tmp/eink-build esp32/EinkClock
#   tools/eink-fwpub.sh esp32/EinkClock /tmp/eink-build
set -e
G=$(cd "$(dirname "$0")/.." && pwd)
S=$(cd "$1" && pwd); B=$2; SK=$(basename "$S")
python3 - "$G" "$S" "$B" "$SK" <<'PY'
import glob, hashlib, json, os, re, shutil, sys, datetime
from PIL import Image
G, S, B, SK = sys.argv[1:]
meta = json.load(open(os.path.join(S, 'program.json')))
pid = meta['id']
src = open(os.path.join(S, SK + '.ino')).read()
ver = re.search(r'#define\s+' + meta['versionDefine'] + r'\s+"([^"]+)"', src).group(1)
R = os.path.join(G, 'public', 'eink'); F = os.path.join(R, 'programs', pid)
os.makedirs(F, exist_ok=True)
for a, b in [(SK + '.ino.bin', pid + '.bin'), (SK + '.ino.partitions.bin', 'partitions.bin'),
             (SK + '.ino.bootloader.bin', 'bootloader.bin'), ('boot_app0.bin', 'boot_app0.bin')]:
    shutil.copy(os.path.join(B, a), os.path.join(F, b))
entry = {"id": pid, "name": meta['name'], "version": ver,
         "built": datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%d')}
for k in ('settime', 'box', 'about'):
    if k in meta: entry[k] = meta[k]
if meta.get('faces'):
    out = os.path.join(S, 'sim', 'out')
    shots = sorted(glob.glob(os.path.join(out, 'face[0-9][0-9]_1x.png')))
    if not shots: sys.exit('no faces in ' + out + ': run sim/build.sh first')
    fd = os.path.join(F, 'faces'); os.makedirs(fd, exist_ok=True)
    frames = []
    for i, p in enumerate(shots):
        shutil.copy(p, os.path.join(fd, f'{i + 1:02d}.png'))
        im = Image.open(p).convert('RGB')
        frames.append(im.resize((im.width * 2, im.height * 2), Image.NEAREST).convert('P', palette=Image.ADAPTIVE, colors=4))
    for old in glob.glob(os.path.join(fd, '[0-9][0-9].png')):  # pictures of faces the program no longer has
        if int(os.path.basename(old)[:2]) > len(shots): os.remove(old)
    frames[0].save(os.path.join(F, 'screen.gif'), save_all=True, append_images=frames[1:], duration=1400, loop=0, optimize=True)
    entry['shot'] = f'programs/{pid}/screen.gif'
    entry['faces'] = len(shots)
entry['md5'] = hashlib.md5(open(os.path.join(F, pid + '.bin'), 'rb').read()).hexdigest()
entry['parts'] = [{"path": f"programs/{pid}/bootloader.bin", "offset": 0},
                  {"path": f"programs/{pid}/partitions.bin", "offset": 0x8000},
                  {"path": f"programs/{pid}/boot_app0.bin", "offset": 0xe000},
                  {"path": f"programs/{pid}/{pid}.bin", "offset": 0x10000}]
path = os.path.join(R, 'programs.json')
d = json.load(open(path)) if os.path.exists(path) else {"device": "Elecrow CrowPanel ESP32 2.13\" E-Paper HMI", "chip": "ESP32-S3", "programs": []}
progs = d['programs']
i = next((k for k, p in enumerate(progs) if p.get('id') == pid), None)
if i is not None: progs[i] = entry
else: progs.append(entry)
json.dump(d, open(path, 'w'), indent=2, ensure_ascii=False); open(path, 'a').write('\n')
print(f"published {meta['name']} {ver} (md5 {entry['md5']})")
PY
