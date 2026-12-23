#!/bin/bash
# xiao-fwpub.sh <sketch folder> <build folder>: put a build of a Seeed XIAO ESP32S3 Sense program on the site, for the Chrome
# flasher at error.blue/xiao. Reads <sketch>/program.json (id, name, versionDefine, about), copies the build's .bins to
# public/xiao/programs/<id>/ and writes its entry in public/xiao/programs.json.
#   arduino-cli compile --fqbn "espressif:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=8M,PSRAM=opi,PartitionScheme=default_8MB" \
#     --build-path /tmp/xiao-build esp32/XiaoMicro
#   tools/xiao-fwpub.sh esp32/XiaoMicro /tmp/xiao-build
set -e
G=$(cd "$(dirname "$0")/.." && pwd)
S=$(cd "$1" && pwd)
python3 - "$G" "$S" "$2" "$(basename "$S")" <<'PY'
import datetime, glob, hashlib, json, os, re, shutil, sys
G, S, B, SK = sys.argv[1:]
meta = json.load(open(os.path.join(S, 'program.json')))
pid = meta['id']
src = ''.join(open(f).read() for f in sorted(glob.glob(S + '/*.ino') + glob.glob(S + '/*.h')))
ver = re.search(r'#define\s+' + meta['versionDefine'] + r'\s+"([^"]+)"', src).group(1)
R = os.path.join(G, 'public', 'xiao'); F = os.path.join(R, 'programs', pid)
os.makedirs(F, exist_ok=True)
for a, b in [(SK + '.ino.bin', pid + '.bin'), (SK + '.ino.partitions.bin', 'partitions.bin'),
             (SK + '.ino.bootloader.bin', 'bootloader.bin'), ('boot_app0.bin', 'boot_app0.bin')]:
    shutil.copy(os.path.join(B, a), os.path.join(F, b))
entry = {'id': pid, 'name': meta['name'], 'version': ver, 'built': datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%d'),
         'about': meta['about'], 'md5': hashlib.md5(open(os.path.join(F, pid + '.bin'), 'rb').read()).hexdigest(),
         'parts': [{'path': f'programs/{pid}/{n}.bin', 'offset': o} for n, o in
                   (('bootloader', 0), ('partitions', 0x8000), ('boot_app0', 0xe000), (pid, 0x10000))]}
path = os.path.join(R, 'programs.json')
d = json.load(open(path)) if os.path.exists(path) else {'device': 'Seeed XIAO ESP32S3 Sense', 'chip': 'ESP32-S3', 'programs': []}
d['programs'] = [p for p in d['programs'] if p['id'] != pid] + [entry]
open(path, 'w').write(json.dumps(d, indent=2, ensure_ascii=False) + '\n')
print('published', meta['name'], ver, entry['md5'])
PY
