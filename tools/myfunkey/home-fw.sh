#!/bin/bash
# home-fw.sh VERSION [base.fwu]: error.dos HOME, the firmware for other people's FunKeys, from the owner's error.dos firmware.
# What is different: MY FUNKEY at the first start (QR and code of the FunKey's own page, error.blue/my), MY FUNKEY in Applications, error.dos as the
# first start screen, EDITION="home" and its own VERSION in /etc/errordos-release. Without base.fwu: the newest one in public/funkey (catalog.json).
# Writes $OUT/FunKey-rootfs-errordos-home-VERSION.fwu, its parts in public/funkey/fwparts/errordos-home-VERSION/ and public/funkey/home.json.
# home.json is apart from catalog.json on purpose: error.sync and the dock put whatever stands in catalog.json on the OWNER's FunKey.
# VERSION must go up each time (the dock compares it with release.txt). First: build.sh. Needs cpio, e2fsprogs; root.
set -e; cd "$(dirname "$0")"; V=$1; [[ "$V" =~ ^[0-9.]+$ ]] || { echo "home-fw.sh VERSION [base.fwu]"; exit 1; }
B=/tmp/myfunkey-build; O=${OUT:-/tmp/home-fw}; P=../../public/funkey; rm -rf "$O"; mkdir -p "$O/x"; O=$(cd "$O" && pwd)
if [ "$2" ]; then cp "$2" $O/base.fwu; else python3 -c "
import json;f=next(x for x in json.load(open('$P/catalog.json'))['firmware'] if x['id']=='errordos');print('\n'.join('$P/'+p['path'] for p in f['parts']))" | xargs cat > $O/base.fwu; fi
(cd $O/x && cpio -idm --no-absolute-filenames < ../base.fwu 2>/dev/null); gunzip -c $O/x/rootfs.ext2.gz > $O/r.ext2
get() { debugfs -R "dump $1 $2" $O/r.ext2 2>/dev/null; [ -s "$2" ] || { echo "missing $1"; exit 1; }; }
get /usr/local/sbin/frontend $O/frontend; get /etc/errordos-release $O/rel
python3 - "$O" "$V" <<'PY'
import re, sys
O, V = sys.argv[1:]
def ed(f, rs):
    s = open(f).read()
    for a, b, n in rs:
        assert s.count(a) == n, (f, a, s.count(a)); s = s.replace(a, b)
    open(f, 'w').write(s)
ed(O + '/frontend', [('DEFAULT_FRONTEND=skullray', 'DEFAULT_FRONTEND=errordos', 2),
 ('		    # Launch selected frontend\n', '''		    # error.dos HOME: MY FUNKEY at the first start (until it was done or skipped), and when
		    # it was asked for in the menu (Applications, MY FUNKEY leaves the file "show")
		    if [ -x /usr/games/myfunkey ] && { [ -f /mnt/FunKey/.errorlink/show ] || { [ ! -f /mnt/FunKey/.errorlink/done ] && [ -z "${mf_shown}" ]; }; }; then
			mf_shown=1
			rm -f /mnt/FunKey/.errorlink/show
			/usr/games/myfunkey
			pid erase
			termfix_all
			keymap default
		    fi

		    # Launch selected frontend
''', 1)])
s = open(O + '/rel').read(); s = re.sub(r'^VERSION=.*$', f'VERSION="{V}"', s, flags=re.M); s = re.sub(r'^EDITION=.*\n', '', s, flags=re.M) + 'EDITION="home"\n'; open(O + '/rel', 'w').write(s)
ed(O + '/x/update_partition', [('    case "$(head -1 /mnt/FunKey/.frontend 2>/dev/null)" in\n', '    [ -d /mnt/FunKey/.errorlink ] || rm -f /mnt/FunKey/.frontend   # error.dos HOME for the first time: start with error.dos\n    case "$(head -1 /mnt/FunKey/.frontend 2>/dev/null)" in\n', 1),
 ('echo skullray > /mnt/FunKey/.frontend', 'echo errordos > /mnt/FunKey/.frontend', 1), ('without one, Skull Ray OS.', 'without one, error.dos.', 1)])
PY
put() { debugfs -w -R "rm $2" $O/r.ext2 2>/dev/null; debugfs -w -R "write $1 $2" $O/r.ext2 2>/dev/null; debugfs -w -R "sif $2 mode 0100$3" $O/r.ext2 2>/dev/null; debugfs -w -R "sif $2 uid 0" $O/r.ext2 2>/dev/null; debugfs -w -R "sif $2 gid 0" $O/r.ext2 2>/dev/null; debugfs -R "dump $2 $O/back" $O/r.ext2 2>/dev/null; cmp "$1" $O/back; }
put $O/frontend /usr/local/sbin/frontend 755; put $O/rel /etc/errordos-release 644; put $B/myfunkey.funkey /usr/games/myfunkey 755; put $B/myfunkey.opk /usr/local/share/OPKs/Applications/myfunkey.opk 644
e2fsck -fn $O/r.ext2 | tail -3
gzip -9nc $O/r.ext2 > $O/x/rootfs.ext2.gz; touch -d @0 $O/x/*; F=FunKey-rootfs-errordos-home-$V.fwu
(cd $O/x && printf 'sw-description\nupdate_partition\nrootfs.ext2.gz\n' > ../names; L=$(cpio -it < ../base.fwu 2>/dev/null); echo "$L" | cpio -o -H crc > ../$F 2>/dev/null); rm -f $O/base.fwu
D=$P/fwparts/errordos-home-$V; rm -rf $P/fwparts/errordos-home-*; mkdir -p $D; split -b 25165824 -d -a 3 $O/$F $D/$F.
python3 - "$P" "$V" "$F" "$O/$F" <<'PY'
import sys, json, hashlib, glob, os, datetime
P, V, F, f = sys.argv[1:]; h = lambda p: hashlib.sha256(open(p, 'rb').read()).hexdigest()
ps = [{"path": os.path.relpath(p, P), "size": os.path.getsize(p), "sha256": h(p)} for p in sorted(glob.glob(f"{P}/fwparts/errordos-home-{V}/*"))]
json.dump({"firmware": [{"id": "errordos", "edition": "home", "name": "error.dos HOME", "version": V, "built": str(datetime.date.today()), "file": F, "url": "firmware/" + F, "size": os.path.getsize(f), "sha256": h(f), "parts": ps}]}, open(P + "/home.json", "w"), indent=2)
PY
ls -l $O/$F $D; head -12 $P/home.json
