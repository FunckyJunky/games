#!/bin/bash
# knob-fwpub.sh <sketch folder> <build folder> [tex.bin]: put a build of a program for the ELECROW 2.1" rotary knob on the
# site, for the Chrome flasher at error.blue/knob. Reads <sketch>/program.json (id, name, versionDefine, about, shot),
# copies the build's .bins (and tex.bin, the map data at 0x310000, if given) to public/knob/programs/<id>/ and writes its
# entry in public/knob/programs.json (new programs go before FACTORY.BIN, which stays last). Every part gets its md5;
# parts with "skipIfSame" (tex.bin) aren't written again when the board already has exactly that.
#   tools/knob-fwpub.sh esp32/KnobEarth /tmp/kebuild /tmp/tex.bin
# Build first:  arduino-cli compile --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" \
#                 --library <GFX_Library_for_Arduino 1.6.7> --library <PCF8574_library 2.3.7> \
#                 --build-path <build folder> esp32/KnobEarth      (the sketch's own partitions.csv is used)
# tex.bin:      python3 -I esp32/KnobEarth/tools/make_tex.py <sources> /tmp/tex.bin
# picture:      python3 -I esp32/KnobEarth/sim/preview.py <earthsim> /tmp/tex.bin esp32/KnobEarth/sim/out
set -e
G=$(cd "$(dirname "$0")/.." && pwd)
S=$(cd "$1" && pwd); B=$2; T=${3:-}; SK=$(basename "$S")
python3 -I - "$G" "$S" "$B" "$SK" "$T" <<'PY'
import hashlib, json, os, re, shutil, sys, datetime
G, S, B, SK, T = sys.argv[1:]
meta = json.load(open(os.path.join(S, 'program.json')))
pid = meta['id']
src = open(os.path.join(S, meta.get('versionFile', SK + '.ino'))).read()
ver = re.search(r'#define\s+' + meta['versionDefine'] + r'\s+"([^"]+)"', src).group(1)
R = os.path.join(G, 'public', 'knob'); F = os.path.join(R, 'programs', pid)
os.makedirs(F, exist_ok=True)
for a, b in [(SK + '.ino.bin', pid + '.bin'), (SK + '.ino.partitions.bin', 'partitions.bin'),
             (SK + '.ino.bootloader.bin', 'bootloader.bin'), ('boot_app0.bin', 'boot_app0.bin')]:
    shutil.copy(os.path.join(B, a), os.path.join(F, b))
md5 = lambda p: hashlib.md5(open(p, 'rb').read()).hexdigest()
parts = [("bootloader.bin", 0), ("partitions.bin", 0x8000), ("boot_app0.bin", 0xe000), (pid + ".bin", 0x10000)]
if T:
    shutil.copy(T, os.path.join(F, 'tex.bin'))
if os.path.exists(os.path.join(F, 'tex.bin')):
    parts.append(("tex.bin", 0x310000))
elif meta.get('texFrom'):   # the same map data as another program: flashed from there (and skipped if already on the board)
    parts.append((f"../{meta['texFrom']}/tex.bin", 0x310000))
entry = {"id": pid, "name": meta['name'], "version": ver, "built": datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%d')}
if 'about' in meta: entry['about'] = meta['about']
shot = meta.get('shot')
if shot and os.path.exists(os.path.join(S, shot)):
    name = 'screen' + os.path.splitext(shot)[1]
    shutil.copy(os.path.join(S, shot), os.path.join(F, name))
    entry['shot'] = f'programs/{pid}/{name}'
entry['md5'] = md5(os.path.join(F, pid + '.bin'))
entry['parts'] = []
for name, off in parts:
    fp = os.path.normpath(os.path.join(F, name))
    p = {"path": os.path.relpath(fp, R), "offset": off, "size": os.path.getsize(fp), "md5": md5(fp)}
    if name.endswith('tex.bin'): p['skipIfSame'] = True; p['label'] = 'map data'
    entry['parts'].append(p)
path = os.path.join(R, 'programs.json')
d = json.load(open(path)) if os.path.exists(path) else {"device": "ELECROW CrowPanel 2.1\" rotary display", "chip": "ESP32-S3", "programs": []}
progs = d['programs']
i = next((k for k, p in enumerate(progs) if p.get('id') == pid), None)
if i is not None: progs[i] = entry
else:
    f = next((k for k, p in enumerate(progs) if p.get('id') == 'factory'), len(progs))
    progs.insert(f, entry)
json.dump(d, open(path, 'w'), indent=2); open(path, 'a').write('\n')
print(f"published {meta['name']} {ver} (md5 {entry['md5']})")
PY
