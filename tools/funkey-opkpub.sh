#!/bin/bash
# funkey-opkpub.sh: put a FunKey S app (OPK) on error.blue, for error.sync's Auto OPK upload and error.blue/funkey.
#
#   tools/funkey-opkpub.sh <app.opk> [--id ID] [--version V] [--about TEXT] [--notes TEXT] [--shot screen.png] [--folder Applications]
#   tools/funkey-opkpub.sh --errorsync <errorsync-windows.zip> --version V [--notes TEXT]
#
# An app: copies the OPK to public/funkey/opk/<id>.opk, its 32x32 icon (named by Icon= in its .funkey-s.desktop) to
# public/funkey/icons/<id>.png and the screenshot to public/funkey/shots/<id>.png, and writes its entry in
# public/funkey/catalog.json: id (from the desktop file's name), name, about (Comment=), category, version, built, size,
# sha256. The version goes up by itself (1.0, 1.1, ...) when the OPK changed and --version isn't given; publishing the
# same file again changes nothing. New apps go to the top of the list.
# error.sync: copies the zip to public/funkey/errorsync/errorsync-windows.zip and writes the "errorsync" entry, so older
# copies of error.sync say a new one is out.
# Needs unsquashfs (squashfs-tools 4.4 or newer; setup-funkey-env.sh builds it). Push to main to publish.
set -e
G=$(cd "$(dirname "$0")/.." && pwd)
python3 - "$G" "$@" <<'PY'
import argparse, datetime, hashlib, json, os, re, shutil, subprocess, sys
G = sys.argv[1]
ap = argparse.ArgumentParser(prog='funkey-opkpub.sh')
ap.add_argument('opk', nargs='?')
ap.add_argument('--errorsync')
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

if not a.opk: sys.exit('give an .opk (or --errorsync)')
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
shutil.copy(opk, os.path.join(F, 'opk', pid + '.opk'))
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
if entry_old:
    cat['programs'][cat['programs'].index(entry_old)] = e
else:
    cat['programs'].insert(0, e)
save()
print(f"published {e['name']} {e['version']} ({e['size']} bytes, sha256 {h[:12]}…)")
PY
