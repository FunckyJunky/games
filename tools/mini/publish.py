#!/usr/bin/env python3
# publish.py <repo> <sketch>: the two builds in /tmp/mini-<sketch>-usb and -wifi go to public/mini/programs/<id>/ and into
# public/mini/programs.json (called by build.sh). An entry without "wifi" can't take part in wifi sync; "nowifi" says why.
import datetime, glob, hashlib, json, os, re, shutil, sys
G, SK = sys.argv[1:3]
S = os.path.join(G, 'esp32', SK); meta = json.load(open(S + '/program.json')); pid = meta['id']
ver = re.search(r'#define\s+' + meta['versionDefine'] + r'\s+"([^"]+)"', open(f'{S}/{SK}.ino').read()).group(1)
R = os.path.join(G, 'public', 'mini'); F = f'{R}/programs/{pid}'; os.makedirs(F, exist_ok=True)
def put(src, name):
    shutil.copy(src, f'{F}/{name}'); b = open(f'{F}/{name}', 'rb').read()
    return {'path': f'programs/{pid}/{name}', 'size': len(b), 'md5': hashlib.md5(b).hexdigest()}
U, W = f'/tmp/mini-{SK}-usb', f'/tmp/mini-{SK}-wifi'
assert open(f'{U}/{SK}.ino.partitions.bin', 'rb').read() == open(f'{W}/{SK}.ino.partitions.bin', 'rb').read()
usb, wifi = open(f'{U}/{SK}.ino.bin', 'rb').read(), open(f'{W}/{SK}.ino.bin', 'rb').read()
assert b'/api/mini/next' in wifi and b'/api/mini/next' not in usb, 'the builds are mixed up'
base = [{**put(f'{U}/{SK}.ino.bootloader.bin', 'bootloader.bin'), 'offset': 0}, {**put(f'{U}/{SK}.ino.partitions.bin', 'partitions.bin'), 'offset': 0x8000},
        {**put(f'{U}/boot_app0.bin', 'boot_app0.bin'), 'offset': 0xe000}]
e = {'id': pid, 'name': meta['name'], 'version': ver, 'built': datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%d'), 'about': meta['about'],
     **({'net': True} if meta.get('net') else {}), 'shot': f'programs/{pid}/screen.png', 'parts': base + [{**put(f'{U}/{SK}.ino.bin', f'{pid}.bin'), 'offset': 0x10000}], 'wifi': {**put(f'{W}/{SK}.ino.bin', f'{pid}-wifi.bin'), 'offset': 0x10000}}
p = R + '/programs.json'; d = json.load(open(p)) if os.path.exists(p) else {'device': 'Waveshare ESP32-C6-Touch-LCD-1.47', 'chip': 'ESP32-C6', 'programs': []}
i = next((i for i, x in enumerate(d['programs']) if x['id'] == pid), None)
if i is None: d['programs'].insert(sum(x['id'] != 'factory' for x in d['programs']), e)
else: d['programs'][i] = e
open(p, 'w').write(json.dumps(d, indent=2, ensure_ascii=False) + '\n'); print('published', meta['name'], ver)
