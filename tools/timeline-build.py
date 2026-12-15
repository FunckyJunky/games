#!/usr/bin/env python3
"""TIMELINE.EXE: refresh the update chart in public/timeline/index.html from this repo's git history.

Counts the commits per day and sorts each one by what it touched (from its message): APP, XR (glasses and
handhelds), GAME or BOARD (boards and firmware). The result replaces the `const COMMITS = [...]` line.

    python3 tools/timeline-build.py            # needs the full history (a shallow clone undercounts)
    python3 tools/timeline-build.py --plus-one # also counts the commit you are about to make, today, as APP

The log itself (EV, DEV, STY, ERA) is written by hand in the page.
"""
import collections, datetime, json, pathlib, re, subprocess, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
PAGE = ROOT / 'public' / 'timeline' / 'index.html'

XR = r'[Gg]lasses|GeoLock|GEOLOCK|DEVIL|DRUNK|ROOM404|COMS \(|SYNTH\.EXE|Yaro|Dot Flight|SPECTRUM|Святий|HUD|XREAL|\bVR\b'
APP = (r'BEAT-CUBE|JAM ?BOX|Jam Box|FLASH\.EXE|SLEEVE|TRAINS|ERROR-TUBE|FEED|CROSSFADE|Mind Map|Mend|FUNDA|Funda|Speech trainer|'
       r'^README|^Menu:|ERROR-CHAT|ERROR-DOS|Initial commit|Game Lab|scores database|APPS folder|Rename FK|installable as|domain|'
       r'workers\.dev|TIMELINE')
BOARD = (r'CUBE|[Cc]ube|BIOS|C3|c3|ERROR-OLED|ErrorLink|ERROR-LINK|MATRIX|[Mm]atrix|Home ?Front|HOMEFRONT|HomeFront|HOME FRONT|'
         r'RLCD|MUSIC\.EXE|MP3\.EXE|NOTIFY|RADIO\.EXE|VOYAGE\.EXE|VOYAGE LINK|Voyage link|EARTH\.EXE|DOOMSDAY|EINK|CLOCK\.EXE|'
         r'LAMP\.EXE|IrLamp|SHOW\.EXE|LOG-CUBE|CAMPFIRE|BIRD\.EXE|SIGNAL|SERVO|WORLD\.EXE|pocket\.DOS|NEWS|TOLK|SD cards|knob|'
         r'FIREPLACE|stand-in voice|speaker')


def kind(subject):
    if re.search(XR, subject): return 'XR'
    if re.search(APP, subject): return 'APP'
    if re.search(BOARD, subject): return 'BOARD'
    return 'GAME'


def main():
    shallow = subprocess.run(['git', '-C', str(ROOT), 'rev-parse', '--is-shallow-repository'], capture_output=True, text=True).stdout.strip()
    if shallow == 'true':
        print('note: shallow clone, older days may be missing (git fetch --depth=3000 --filter=blob:none origin main)', file=sys.stderr)
    log = subprocess.run(['git', '-C', str(ROOT), 'log', '--format=%ad|%s', '--date=format:%Y-%m-%d'], capture_output=True, text=True, check=True).stdout
    per = collections.defaultdict(collections.Counter)
    for line in log.splitlines():
        day, _, subject = line.partition('|')
        per[day][kind(subject)] += 1
    if '--plus-one' in sys.argv:
        per[datetime.date.today().isoformat()]['APP'] += 1
    rows = [[d[5:]] + [per[d][k] for k in ('APP', 'XR', 'GAME', 'BOARD')] for d in sorted(per) if d.startswith('2026')]
    html = PAGE.read_text(encoding='utf-8')
    new, n = re.subn(r'const COMMITS = .*?;   //', 'const COMMITS = ' + json.dumps(rows, separators=(',', ':')) + ';   //', html, count=1)
    if n != 1:
        sys.exit('COMMITS line not found in ' + str(PAGE))
    PAGE.write_text(new, encoding='utf-8')
    print(f'{len(rows)} days, {sum(sum(r[1:]) for r in rows)} commits -> {PAGE.relative_to(ROOT)}')


if __name__ == '__main__':
    main()
