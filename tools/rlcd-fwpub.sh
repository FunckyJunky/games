#!/bin/bash
# rlcd-fwpub.sh <sketch folder> <build folder> [program json]: put a build of one of the RLCD board's programs on the site,
# for the Chrome flasher at error.blue/rlcd. Reads <sketch>/program.json, or the json given (id, name, versionDefine,
# versionFile (default <sketch>.ino), about, shot, settime, box, ota: {js, export} for a program that updates itself over
# WiFi: that file in src/ gets {ver, path, size, md5}),
# copies the build's .bins and the picture to public/rlcd/programs/<id>/ and writes its entry in public/rlcd/programs.json
# (new programs go before FACTORY.BIN, which stays last).
#   tools/rlcd-fwpub.sh esp32/RlcdClock  /tmp/rlcdbuild
#   tools/rlcd-fwpub.sh esp32/RlcdVisual /tmp/rlcdvisual
#   tools/rlcd-fwpub.sh esp32/HomeFront  /tmp/hfrlcd esp32/HomeFront/rlcd-program.json   (built with -DHF_RLCD=1, min_spiffs)
# Build first (from the sketch folder), and draw its picture with sim/build.sh:
#   arduino-cli compile --fqbn "espressif:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB" \
#     --build-path <build folder> .
set -e
G=$(cd "$(dirname "$0")/.." && pwd)
S=$(cd "$1" && pwd); B=$2; SK=$(basename "$S"); J=${3:-$S/program.json}
python3 - "$G" "$S" "$B" "$SK" "$J" <<'PY'
import hashlib, json, os, re, shutil, sys, datetime
G, S, B, SK, J = sys.argv[1:]
meta = json.load(open(J))
pid = meta['id']
src = open(os.path.join(S, meta.get('versionFile', SK + '.ino'))).read()
ver = re.search(r'#define\s+' + meta['versionDefine'] + r'\s+"([^"]+)"', src).group(1)
R = os.path.join(G, 'public', 'rlcd'); F = os.path.join(R, 'programs', pid)
os.makedirs(F, exist_ok=True)
for src, dst in [(SK + '.ino.bin', pid + '.bin'), (SK + '.ino.partitions.bin', 'partitions.bin'),
                 (SK + '.ino.bootloader.bin', 'bootloader.bin'), ('boot_app0.bin', 'boot_app0.bin')]:
    shutil.copy(os.path.join(B, src), os.path.join(F, dst))
entry = {"id": pid, "name": meta['name'], "version": ver, "built": datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%d')}
for k in ('settime', 'box', 'about'):
    if k in meta: entry[k] = meta[k]
shot = meta.get('shot')
if shot and os.path.exists(os.path.join(S, shot)):
    name = 'screen' + os.path.splitext(shot)[1]
    shutil.copy(os.path.join(S, shot), os.path.join(F, name))
    entry['shot'] = f'programs/{pid}/{name}'
entry['md5'] = hashlib.md5(open(os.path.join(F, pid + '.bin'), 'rb').read()).hexdigest()
entry['parts'] = [{"path": f"programs/{pid}/bootloader.bin", "offset": 0},
                  {"path": f"programs/{pid}/partitions.bin", "offset": 0x8000},
                  {"path": f"programs/{pid}/boot_app0.bin", "offset": 0xe000},
                  {"path": f"programs/{pid}/{pid}.bin", "offset": 0x10000}]
path = os.path.join(R, 'programs.json')
d = json.load(open(path)) if os.path.exists(path) else {"device": "Waveshare ESP32-S3-RLCD-4.2", "chip": "ESP32-S3", "programs": []}
progs = d['programs']
i = next((k for k, p in enumerate(progs) if p.get('id') == pid), None)
if i is not None: progs[i] = entry
else:
    f = next((k for k, p in enumerate(progs) if p.get('id') == 'factory'), len(progs))
    progs.insert(f, entry)
json.dump(d, open(path, 'w'), indent=2); open(path, 'a').write('\n')
if meta.get('ota'):
    o = meta['ota']; size = os.path.getsize(os.path.join(F, pid + '.bin'))
    open(os.path.join(G, o['js']), 'w').write(
        f"// The newest {meta['name']} for the RLCD board (written by tools/rlcd-fwpub.sh). Boards that say its hw and run an\n"
        f"// older version get {{t:\"ota\"}} with this when they connect.\n"
        f"export const {o['export']} = {{ ver: \"{ver}\", path: \"/rlcd/programs/{pid}/{pid}.bin\", size: {size}, md5: \"{entry['md5']}\" }};\n")
print(f"published {meta['name']} {ver} (md5 {entry['md5']})")
PY
