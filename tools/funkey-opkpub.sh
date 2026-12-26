#!/bin/bash
# funkey-opkpub.sh: put a FunKey S app (OPK) on error.blue, for error.sync's Auto OPK upload and error.blue/funkey.
#
#   tools/funkey-opkpub.sh <app.opk> [--id ID] [--version V] [--about TEXT] [--notes TEXT] [--shot screen.png] [--folder Applications]
#   tools/funkey-opkpub.sh --errorsync <errorsync-windows.zip> --version V [--notes TEXT]
#   tools/funkey-opkpub.sh --firmware <FunKey-rootfs-x.fwu> --id errordos --name error.dos --version V \
#                          [--about TEXT] [--notes TEXT] [--shot screen.png]
#
# An app: copies the OPK to public/funkey/opk/<id>.opk, its 32x32 icon (named by Icon= in its .funkey-s.desktop) to
# public/funkey/icons/<id>.png and the screenshot to public/funkey/shots/<id>.png, and writes its entry in
# public/funkey/catalog.json: id (from the desktop file's name), name, about (Comment=), category, version, built, size,
# sha256. The version goes up by itself (1.0, 1.1, ...) when the OPK changed and --version isn't given; publishing the
# same file again changes nothing. New apps go to the top of the list.
# An app bigger than the site's 25 MiB a file is cut into parts (public/funkey/opkparts/<id>/, "parts" in its entry);
# error.blue/funkey/opk/<id>.opk joins them (src/index.js funkeyOpk), so nothing changes for whoever downloads it.
# error.sync: copies the zip to public/funkey/errorsync/errorsync-windows.zip and writes the "errorsync" entry, so older
# copies of error.sync say a new one is out.
# Firmware: a .fwu is ~220 MB, too big for one of the site's files (25 MiB each), so it is cut into 24 MiB parts in
# public/funkey/fwparts/<id>-<version>/ (the older version's parts are removed: one firmware per id) and the
# catalog's "firmware" list gets {id, name, version, built, about, notes, file, url: firmware/<file>, size, sha256,
# shot, parts:[{path, size, sha256}]}. error.blue/funkey/firmware/<file> joins the parts back into the one file as it
# sends it (src/index.js funkeyFirmware), so error.sync and the page only see one download. Commit and push the parts
# in a few pushes if one is refused as too big (catalog.json last).
# Needs unsquashfs (squashfs-tools 4.4 or newer; setup-funkey-env.sh builds it). Push to main to publish.
set -e
G=$(cd "$(dirname "$0")/.." && pwd)
python3 - "$G" "$@" <<'PY'
import argparse, datetime, hashlib, json, os, re, shutil, subprocess, sys
G = sys.argv[1]
ap = argparse.ArgumentParser(prog='funkey-opkpub.sh')
ap.add_argument('opk', nargs='?')
ap.add_argument('--errorsync')
ap.add_argument('--firmware'); ap.add_argument('--name')
ap.add_argument('--id'); ap.add_argument('--version'); ap.add_argument('--about'); ap.add_argument('--notes')
ap.add_argument('--shot'); ap.add_argument('--folder', default='Applications')
a = ap.parse_args(sys.argv[2:])
F = os.path.join(G, 'public', 'funkey')
CAT = os.path.join(F, 'catalog.json')
now = datetime.datetime.now(datetime.timezone.utc)
cat = json.load(open(CAT)) if os.path.exists(CAT) else {"device": "FunKey S", "programs": []}

def sha(p): return hashlib.sha256(open(p, 'rb').read()).hexdigest()
def bump(v):
    m = re.match(r'^(.*?)(\d+)$', v or '')
    return f'{m.group(1)}{int(m.group(2)) + 1}' if m else '1.0'
def save():
    cat['updated'] = now.strftime('%Y-%m-%dT%H:%MZ')
    json.dump(cat, open(CAT, 'w'), indent=2, ensure_ascii=False); open(CAT, 'a').write('\n')

if a.errorsync:
    if not a.version: sys.exit('--version is needed for error.sync')
    os.makedirs(os.path.join(F, 'errorsync'), exist_ok=True)
    dst = os.path.join(F, 'errorsync', 'errorsync-windows.zip')
    shutil.copy(a.errorsync, dst)
    cat['errorsync'] = {"version": a.version, "url": "errorsync/errorsync-windows.zip", "size": os.path.getsize(dst),
                        "sha256": sha(dst), "built": now.strftime('%Y-%m-%d')}
    if a.notes: cat['errorsync']['notes'] = a.notes
    save(); print(f"published error.sync {a.version}"); sys.exit(0)

if a.firmware:
    fw = a.firmware
    fn = os.path.basename(fw)
    if not re.fullmatch(r'FunKey-[A-Za-z0-9._-]+\.fwu', fn): sys.exit('the file must be named FunKey-<something>.fwu')
    if not a.id or not re.fullmatch(r'[a-z0-9._-]{1,64}', a.id): sys.exit('--id is needed (for example errordos)')
    if not a.version or not re.fullmatch(r'[0-9A-Za-z._-]{1,32}', a.version): sys.exit('--version is needed')
    if open(fw, 'rb').read(6) not in (b'070702', b'070701'): sys.exit(fn + ' is not a SWUpdate (.fwu) file')
    h = sha(fw); size = os.path.getsize(fw)
    lst = cat.setdefault('firmware', [])
    old = next((x for x in lst if x['id'] == a.id), None)
    PART = 24 * 1024 * 1024                       # the site's files may be 25 MiB at most
    pdir = os.path.join(F, 'fwparts')
    os.makedirs(pdir, exist_ok=True)
    # one firmware per id on the site: the older version's parts go
    for d in os.listdir(pdir):
        if d.startswith(a.id + '-') and d != f'{a.id}-{a.version}':
            shutil.rmtree(os.path.join(pdir, d)); print('removed the parts of', d)
    vdir = os.path.join(pdir, f'{a.id}-{a.version}')
    if os.path.isdir(vdir): shutil.rmtree(vdir)
    os.makedirs(vdir)
    parts = []
    with open(fw, 'rb') as f:
        k = 0
        while True:
            chunk = f.read(PART)
            if not chunk: break
            pn = f'{fn}.{k:03d}'
            open(os.path.join(vdir, pn), 'wb').write(chunk)
            parts.append({"path": f'fwparts/{a.id}-{a.version}/{pn}', "size": len(chunk), "sha256": hashlib.sha256(chunk).hexdigest()})
            k += 1
    os.makedirs(os.path.join(F, 'shots'), exist_ok=True)
    e = {"id": a.id, "name": a.name or (old or {}).get('name') or a.id, "version": a.version, "built": now.strftime('%Y-%m-%d'),
         "about": a.about or (old or {}).get('about', ''), "file": fn, "url": f'firmware/{fn}',
         "size": size, "sha256": h, "parts": parts}
    if a.notes: e['notes'] = a.notes
    if a.shot:
        shutil.copy(a.shot, os.path.join(F, 'shots', a.id + '.png')); e['shot'] = f'shots/{a.id}.png'
    elif old and old.get('shot'): e['shot'] = old['shot']
    if old: lst[lst.index(old)] = e
    else: lst.insert(0, e)
    save(); print(f"published {e['name']} {a.version} firmware: {size} bytes in {len(parts)} parts, sha256 {h[:12]}…"); sys.exit(0)

if not a.opk: sys.exit('give an .opk (or --errorsync / --firmware)')
opk = a.opk
names = subprocess.run(['unsquashfs', '-l', '-d', '', opk], capture_output=True, text=True, check=True).stdout.split()
names = [n.lstrip('/') for n in names if n.strip() and n.strip() != 'squashfs-root']
desk = next((n for n in names if n.endswith('.funkey-s.desktop')), None) or next((n for n in names if n.endswith('.desktop')), None)
if not desk: sys.exit('no .desktop file inside ' + opk)
d = {}
for line in subprocess.run(['unsquashfs', '-cat', opk, desk], capture_output=True, text=True, check=True).stdout.splitlines():
    if '=' in line and not line.startswith('#'):
        k, v = line.split('=', 1); d.setdefault(k.strip(), v.strip())
pid = a.id or re.sub(r'\.funkey-s\.desktop$|\.desktop$', '', desk).lower()
if not re.fullmatch(r'[a-z0-9._-]{1,64}', pid) or '..' in pid: sys.exit('bad id: ' + pid)
cats = d.get('Categories', '').lower()
entry_old = next((p for p in cat['programs'] if p['id'] == pid), None)
h = sha(opk)
if entry_old and entry_old.get('sha256') == h and not (a.version or a.about or a.notes or a.shot):
    print(f"{d.get('Name', pid)} {entry_old.get('version')}: already published, nothing changed"); sys.exit(0)
for sub in ('opk', 'icons', 'shots'): os.makedirs(os.path.join(F, sub), exist_ok=True)
PART, BIG = 24 * 1024 * 1024, 26000000                      # the site's files may be 25 MiB (26,214,400) at most
one = os.path.join(F, 'opk', pid + '.opk'); pdir = os.path.join(F, 'opkparts', pid); parts = []
if os.path.isdir(pdir): shutil.rmtree(pdir)
if os.path.getsize(opk) <= BIG: shutil.copy(opk, one)
else:
    data = open(opk, 'rb').read(); os.makedirs(pdir)
    if os.path.exists(one): os.remove(one)
    for k in range(0, len(data), PART):
        c = data[k:k + PART]; pn = f'{pid}-{h[:12]}.{k // PART:03d}'                 # the sum in the name: never an old part from a cache
        open(os.path.join(pdir, pn), 'wb').write(c)
        parts.append({"path": f'opkparts/{pid}/{pn}', "size": len(c), "sha256": hashlib.sha256(c).hexdigest()})
e = {"id": pid, "name": d.get('Name', pid), "version": a.version or (entry_old['version'] if entry_old and entry_old.get('sha256') == h else bump(entry_old['version']) if entry_old else '1.0'),
     "built": now.strftime('%Y-%m-%d'), "about": a.about or d.get('Comment', ''),
     "category": 'game' if 'game' in cats else 'emulator' if 'emulator' in cats else 'app',
     "desktop": desk, "folder": a.folder, "opk": f"opk/{pid}.opk", "size": os.path.getsize(opk), "sha256": h}
icon = d.get('Icon', '')
if icon:
    want = icon if icon.lower().endswith('.png') else icon + '.png'
    hit = next((n for n in names if n.lower() == want.lower()), None)
    if hit:
        png = subprocess.run(['unsquashfs', '-cat', opk, hit], capture_output=True, check=True).stdout
        open(os.path.join(F, 'icons', pid + '.png'), 'wb').write(png); e['icon'] = f'icons/{pid}.png'
if a.shot:
    shutil.copy(a.shot, os.path.join(F, 'shots', pid + '.png')); e['shot'] = f'shots/{pid}.png'
elif entry_old and entry_old.get('shot'):
    e['shot'] = entry_old['shot']
if a.notes: e['notes'] = a.notes
if parts: e['parts'] = parts
if entry_old:
    cat['programs'][cat['programs'].index(entry_old)] = e
else:
    cat['programs'].insert(0, e)
save()
print(f"published {e['name']} {e['version']} ({e['size']} bytes, sha256 {h[:12]}…)")
PY
