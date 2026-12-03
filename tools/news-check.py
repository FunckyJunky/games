#!/usr/bin/env python3
"""news-check.py: checks a NEWS paper (public/news/days/DATE.json + its game) before it goes live.

  python3 tools/news-check.py                  today's paper (Europe/Berlin date)
  python3 tools/news-check.py 2026-12-01       that day's paper
  python3 tools/news-check.py --no-sim DATE    only the text checks (fast)

1. The paper: every field the NEWS app reads, the text limits of the cube's screen (the same line wrapping as
   public/cube/apps/news.js), each story's game data, unique ids, the game file.
2. The game file: plain ES5 (the cube runs Duktape: no let / const / => / `template` / class / ...).
3. The simulator (esp32/ErrorCube/sim/newssim, built if missing): the real NEWS app on the cube's real drawing code
   and JavaScript engine, on this paper: the cover, the weather, every story's game started and poked at, today's game
   played for a minute with random tilts and taps. Any JavaScript error = failed.
   Screenshots: /tmp/news-check/*.png and /tmp/news-check/sheet.png (look at them).
Exit code 0 = good to publish.
"""
import json, os, re, sys, shutil, subprocess, random, calendar, datetime

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..'))
OUT = '/tmp/news-check'
errors, warns = [], []
def err(m): errors.append(m)
def warn(m): warns.append(m)

def wrap(s, n, mx=0):
    """the app's wrap(): words into lines of at most n letters"""
    w = re.sub(r'\s+', ' ', str(s or '')).strip().split(' ')
    out, l = [], ''
    for x in w:
        if not x: continue
        while len(x) > n:
            if l: out.append(l); l = ''
            out.append(x[:n - 1] + '-'); x = x[n - 1:]
        if not l: l = x
        elif len(l) + 1 + len(x) <= n: l += ' ' + x
        else: out.append(l); l = x
    if l: out.append(l)
    return out

def lines(what, s, n, mx):
    k = len(wrap(s, n))
    if k > mx: err(f'{what}: too long for the screen ({k} lines of {n} letters, max {mx}): {s!r}')

ICONS = set('globe flag nl money chart vote science atom space rocket health sport climate leaf tech chip train car house building '
            'people music food animal paw book energy bolt law ship plane fire water drop peace ice snow game question'.split())
BIG_OK = re.compile(r"^[\x20-\x7e°À-ÿŁŚŠŽŹŻČĆŘŐŰĞİŞŒĘĄŃĚŮĎŤ‘’“”–—…€]*$")

def check_game(where, g):
    if not isinstance(g, dict) or 'type' not in g: err(f'{where}: no game'); return
    t = g['type']
    if t == 'quiz':
        lines(f'{where} quiz q', g.get('q'), 28, 4)
        o = g.get('options') or []
        if not 2 <= len(o) <= 4: err(f'{where}: quiz needs 2-4 options')
        for x in o:
            if len(str(x)) > 25: err(f'{where}: quiz option longer than 25 letters: {x!r}')
        if not isinstance(g.get('answer'), int) or not 0 <= g['answer'] < len(o): err(f'{where}: quiz answer must be the index of an option')
    elif t == 'truefalse':
        st = g.get('statements') or []
        if not 2 <= len(st) <= 5: err(f'{where}: truefalse needs 2-5 statements')
        for x in st:
            if not isinstance(x.get('t'), bool): err(f'{where}: each statement needs t: true/false')
            lines(f'{where} statement', x.get('s'), 22, 6)
            if x.get('why'): lines(f'{where} why', x['why'], 28, 3)
    elif t == 'guess':
        lines(f'{where} guess q', g.get('q'), 28, 3)
        try:
            lo, hi, a = float(g['min']), float(g['max']), float(g['answer'])
            if not lo < hi or not lo <= a <= hi: err(f'{where}: guess needs min < max and the answer between them')
            if g.get('log') and lo <= 0: err(f'{where}: log needs min > 0')
            if len(str(int(abs(hi)))) > 6: err(f'{where}: guess numbers too big for the screen (max 6 digits)')
        except Exception: err(f'{where}: guess needs min, max, answer (numbers)')
        if len(str(g.get('unit', ''))) > 20: err(f'{where}: guess unit longer than 20 letters')
    elif t == 'order':
        lines(f'{where} order q', g.get('q'), 28, 3)
        it = g.get('items') or []
        if not 3 <= len(it) <= 5: err(f'{where}: order needs 3-5 items')
        for x in it:
            if len(str(x)) > 22: err(f'{where}: order item longer than 22 letters: {x!r}')
        if len(set(map(str, it))) != len(it): err(f'{where}: order items must differ')
    elif t == 'scramble':
        lines(f'{where} scramble q', g.get('q'), 28, 3)
        w = str(g.get('word', ''))
        if not re.fullmatch(r'[A-Za-z]{4,10}', w): err(f'{where}: scramble word must be 4-10 letters A-Z: {w!r}')
        elif len(set(w.upper())) < 3: err(f'{where}: scramble word needs 3+ different letters')
    elif t == 'catch':
        lines(f'{where} catch q', g.get('q'), 28, 2)
        gd, bd = g.get('good') or [], g.get('bad') or []
        if len(gd) < 4 or len(bd) < 3: err(f'{where}: catch needs 4+ good and 3+ bad words')
        for x in gd + bd:
            if len(str(x)) > 14: err(f'{where}: catch word longer than 14 letters: {x!r}')
    else:
        err(f'{where}: unknown game type {t!r} (quiz truefalse guess order scramble catch)')

def check_item(where, it, kind):
    for k in ('id', 'cat', 'teaser', 'game'):
        if not it.get(k): err(f'{where}: needs {k}')
    head = it.get('headline') or it.get('title')
    body = it.get('summary') or it.get('fact')
    if not head: err(f'{where}: needs a ' + ('headline' if kind == 'news' else 'title'))
    if not body: err(f'{where}: needs a ' + ('summary' if kind == 'news' else 'fact'))
    if head:
        if not BIG_OK.match(head): err(f'{where}: the headline has letters the big font can\'t show: {head!r}')
        lines(f'{where} headline', head, 21, 3)
    lines(f'{where} teaser', it.get('teaser'), 28, 3)
    if len(str(it.get('cat', ''))) > 16: err(f'{where}: cat longer than 16 letters')
    if body:
        n = len(wrap(body, 27))
        if n < 3: warn(f'{where}: a very short story ({n} lines)')
        if n > 16: err(f'{where}: story too long ({n} lines of 27, max 16)')
    if kind == 'news' and len(str(it.get('source', ''))) > 28: err(f'{where}: source longer than 28 letters')
    if it.get('icon') and it['icon'] not in ICONS: warn(f'{where}: unknown icon {it["icon"]!r} (a ? is drawn)')
    check_game(where, it.get('game'))

ES6 = [(r'(^|[^.\w])(let|const)\s', 'let/const'), (r'=>', 'arrow function'), (r'`', 'template string'), (r'(^|\W)class\s+\w', 'class'),
       (r'\.\.\.\w', 'spread'), (r'(^|\W)(async|await)\s', 'async/await'), (r'for\s*\([^)]*\sof\s', 'for...of'), (r'\*\*', '** operator')]

def check_js(path):
    src = open(path, encoding='utf-8').read()
    code = re.sub(r'//[^\n]*', '', src)
    code = re.sub(r'/\*.*?\*/', '', code, flags=re.S)
    code = re.sub(r"'(\\.|[^'\\\n])*'|\"(\\.|[^\"\\\n])*\"", "''", code)
    for pat, what in ES6:
        if re.search(pat, code): err(f'{os.path.basename(path)}: {what} is not ES5 (the cube runs Duktape)')
    if not re.search(r'\bvar\s+GAME\s*=', src): err(f'{os.path.basename(path)}: needs "var GAME = ..."')
    for bad in ('exit(', 'fps(', 'stayAwake(', 'save(', 'load('):
        if re.search(r'(^|[^\w.])' + re.escape(bad), code): err(f'{os.path.basename(path)}: must not call {bad[:-1]}() (that belongs to the paper)')
    if os.path.getsize(path) > 60000: err(f'{os.path.basename(path)}: bigger than 60 KB')

def check_pack(date):
    p = os.path.join(ROOT, 'public/news/days', date + '.json')
    if not os.path.exists(p): err(f'no paper at {p}'); return None
    try: d = json.load(open(p, encoding='utf-8'))
    except Exception as e: err(f'{p}: not JSON: {e}'); return None
    if d.get('date') != date: err(f'date is {d.get("date")!r}, should be {date}')
    if not re.match(r'^\d{4}-\d\d-\d\dT\d\d:\d\d', str(d.get('made', ''))): err('made: when it was made, like 2026-12-01T05:40+01:00')
    pl = d.get('place') or {}
    if not isinstance(pl.get('lat'), (int, float)) or not isinstance(pl.get('lon'), (int, float)): err('place needs lat and lon')
    lines('hello', d.get('hello'), 28, 2)
    news, learn = d.get('news') or [], d.get('learn') or []
    # 18 at most: NEWS-CUBE keeps every story's voice (mp3) and picture on its drive C: (9.9 MB), two days at once
    # during the morning download. More needs a firmware change first (delete yesterday's files before downloading).
    if not 4 <= len(news) <= 18: err(f'{len(news)} news stories (4-18)')
    if not 1 <= len(learn) <= 4: err(f'{len(learn)} things to learn (1-4)')
    ids = [x.get('id') for x in news + learn]
    if len(set(ids)) != len(ids): err('ids must be unique')
    for i, it in enumerate(news): check_item(f'news[{i}] {it.get("id")}', it, 'news')
    for i, it in enumerate(learn): check_item(f'learn[{i}] {it.get("id")}', it, 'learn')
    # the mix (DAILY.md): the war in Ukraine, world, the Netherlands, tech; never sport
    cats = [str(x.get('cat', '')).upper() for x in news]
    if any(c == 'SPORT' or x.get('icon') == 'sport' for c, x in zip(cats, news)): err('no sport stories (the paper has TECH instead)')
    if 'UKRAINE' not in cats: err('no story about the war in Ukraine ("cat": "UKRAINE")')
    if 'TECH' not in cats: err('no tech story ("cat": "TECH")')
    for c in ('WORLD', 'NETHERLANDS'):
        if c not in cats: warn(f'no {c} story')
    types = [x.get('game', {}).get('type') for x in news]
    if len(news) >= 4 and len(set(types)) < 3: warn('the stories use fewer than 3 kinds of game: mix them')
    elif len(news) >= 12 and len(set(types)) < 5: warn('the stories use fewer than 5 kinds of game: mix them')
    g = d.get('game')
    if not g: err('no game of the day')
    else:
        if not g.get('name') or len(g['name']) > 21: err('game name: 1-21 letters')
        elif not BIG_OK.match(g['name']): err('game name has letters the big font can\'t show')
        lines('game how', g.get('how'), 28, 3)
        f = str(g.get('file', ''))
        if not f.startswith('/news/days/') or not f.endswith('.js'): err('game file must be /news/days/DATE.js')
        else:
            fp = os.path.join(ROOT, 'public', f.lstrip('/'))
            if not os.path.exists(fp): err(f'game file missing: {fp}')
            else: check_js(fp)
    return d

# ------------------------------------------------------------------ the simulator
def sim(date, d):
    ec = os.path.join(ROOT, 'esp32/ErrorCube')
    exe = os.path.join(ec, 'sim/newssim')
    if not os.path.exists(exe):
        print('building the simulator...')
        r = subprocess.run(['sh', 'sim/build-news.sh'], cwd=ec, capture_output=True, text=True)
        if not os.path.exists(exe): err('simulator build failed: ' + r.stderr[-800:]); return
    shutil.rmtree(OUT, ignore_errors=True)
    web = os.path.join(OUT, 'web')
    os.makedirs(os.path.join(web, 'news/days'))
    shutil.copy(os.path.join(ROOT, 'public/news/days', date + '.json'), os.path.join(web, 'news/today.json'))
    shutil.copytree(os.path.join(ROOT, 'public/news/days', date), os.path.join(web, 'news/days', date))   # pictures
    gf = d['game']['file'].lstrip('/')
    if not os.path.exists(os.path.join(web, gf)): shutil.copy(os.path.join(ROOT, 'public', gf), os.path.join(web, gf))
    # the test weather, moved to this date
    wx = json.load(open(os.path.join(ROOT, 'esp32/NewsCube/test/wx.json')))
    base = datetime.date.fromisoformat(wx['h0'][:10]); day = datetime.date.fromisoformat(date)
    wx['h0'] = date + 'T00:00'; wx['at'] = date + 'T06:30'
    for i, x in enumerate(wx['days']): x['d'] = (day + datetime.timedelta(days=i)).isoformat()
    json.dump(wx, open(os.path.join(OUT, 'wx.json'), 'w'))
    epoch = calendar.timegm(datetime.datetime(day.year, day.month, day.day, 5, 30).timetuple())   # 06:30 in Berlin (winter)
    rng = random.Random(date)
    S = ['wait 17000', 'shot 00-cover', 'msg {"cmd":"scroll","y":330}', 'wait 300', 'shot 00b-cover-down', 'msg {"cmd":"scroll","y":2000}', 'wait 300', 'shot 00c-cover-end',
         'msg {"cmd":"scroll","y":0}', 'key next', 'wait 600', 'shot 01-weather']
    secs = []
    for it in d['news'] + d['learn']:
        c = 'LEARN' if it in d['learn'] else (it.get('cat') or 'NEWS').upper()
        if c not in secs: secs.append(c)
    for k, c in enumerate(secs): S += ['msg {"cmd":"topic","s":"%s"}' % c, 'wait 500', f'shot 00t{k}-topic-{c.lower()}']
    S += ['msg {"cmd":"topic","s":"ALL"}', 'wait 300']
    n = len(d['news']) + len(d['learn'])
    for i in range(n):
        S += ['msg {"cmd":"page","n":%d}' % (i + 2), 'wait 600', f'shot {i + 2:02d}-a-intro', 'key ok', 'wait 700', f'shot {i + 2:02d}-b-game']
        for k in range(10):
            S += [f'tap {rng.randint(60, 420)} {rng.randint(120, 440)}', f'tilt {rng.uniform(-7, 7):.1f} 0', 'wait 300']
        S += ['key next', 'wait 200', 'key prev', 'wait 200', 'key ok', 'wait 600', 'tilt 0 0', 'wait 2500', f'shot {i + 2:02d}-c-after']
    S += ['msg {"cmd":"page","n":%d}' % (n + 2), 'wait 800', 'shot 90-game-page', 'key ok', 'wait 2500', 'shot 91-game']
    for k in range(40):
        S += [f'tilt {rng.uniform(-6, 6):.1f} {rng.uniform(-3, 3):.1f}', f'tap {rng.randint(90, 440)} {rng.randint(90, 440)}' if k % 3 == 0 else 'wait 10', 'wait 1400']
        if k in (8, 25): S.append(f'shot 9{2 + (k > 8)}-game')
    S += ['key next', 'key prev', 'wait 1000', 'shot 94-game', 'key back', 'wait 500', 'msg {"cmd":"page","n":%d}' % (n + 3), 'wait 800', 'shot 95-score',
          'msg {"cmd":"page","n":0}', 'wait 800', 'shot 96-cover']
    # the newsreel: one story through, then all of them, skipping
    S += ['msg {"cmd":"reel","n":0}', 'wait 900', 'shot 80-reel-countdown', 'wait 3000', 'shot 81-reel-topic', 'wait 2500', 'shot 82-reel-title',
          'wait 4000', 'shot 83-reel-fact', 'wait 9000', 'shot 84-reel-end', 'wait 6000', 'msg {"cmd":"reel"}', 'wait 5000']
    for k in range(n): S += ['wait 1500', 'key next']
    S += ['wait 1000', 'msg {"cmd":"reel","n":%d}' % (n - 1), 'wait 12000', 'shot 85-reel-last', 'tap 240 240', 'wait 400', 'shot 86-reel-paused', 'key back', 'wait 500', 'shot 87-after-reel']
    # the slideshow: the whole paper, hands-free (front page, weather, each story's page and newsreel, ...)
    S += ['msg {"cmd":"show"}', 'wait 6000', 'shot 70-show-front', 'wait 9000', 'shot 71-show-weather', 'wait 6000', 'shot 72-show-story',
          'wait 5000', 'shot 73-show-reel', 'tap 240 240', 'wait 400', 'shot 74-show-paused', 'tap 240 240', 'key next', 'key next', 'wait 1500',
          'shot 75-show-next', 'key back', 'wait 800', 'shot 76-show-stopped']
    # a stand-in for error.blue's read-aloud (/api/news/say): 6 seconds of a tone
    say = os.path.join(OUT, 'say.mp3')
    subprocess.run(['ffmpeg', '-v', 'quiet', '-y', '-f', 'lavfi', '-i', 'sine=frequency=330:duration=6', '-ar', '24000', '-ac', '1', '-b:a', '48k', say])
    env = dict(os.environ, SIM_EPOCH=str(epoch), SIM_WEB=web, SIM_WX=os.path.join(OUT, 'wx.json'), SIM_FETCHLOG='1')
    if os.path.exists(say): env['SIM_SAY'] = say
    subprocess.run(['rm', '-rf', '/tmp/cubesim/c/appdata/news.json', '/tmp/cubesim/c/appdata/news', '/tmp/cubesim/sd/NEWS'])
    try:
        r = subprocess.run([exe, '--out', OUT, '--apps', os.path.join(ROOT, 'public/cube/apps')], input='\n'.join(S) + '\n',
                           capture_output=True, text=True, timeout=240, env=env)
    except subprocess.TimeoutExpired:
        err('the simulator hung (an endless loop in the game?)'); return
    log = r.stdout + r.stderr
    open(os.path.join(OUT, 'sim.log'), 'w').write(log)
    for l in log.splitlines():
        if '[news]' in l: err('JavaScript: ' + l.strip())
        if l.startswith('GET') and not l.endswith('200'): err('download failed in the simulator: ' + l)
        if l.startswith('DL') and l.endswith('FAILED'): err('the cube\'s morning download failed: ' + l)
    if r.returncode != 0: err(f'simulator exit code {r.returncode}')
    # the morning download: the whole day on the cube (C:\appdata\news), so it works without WiFi
    cdir = '/tmp/cubesim/c/appdata/news'
    def cname(p): return re.sub(r'^news/days/', '', p.split('?')[0].lstrip('/')).replace('/', '_')
    need = ['day.json', 'wx.json', cname(d['game']['file'])] + [cname(it['pic']) for it in d['news'] + d['learn'] + [d['game']] if it.get('pic')]
    if os.path.exists(say): need += [f"{date}_{it['id']}.mp3" for it in d['news'] + d['learn']]
    for f in need:
        if not os.path.exists(os.path.join(cdir, f)): err(f'not on the cube after the morning download: {f}')
    if os.path.exists(os.path.join(cdir, 'day.json')) and json.load(open(os.path.join(cdir, 'day.json'))).get('date') != date:
        err('the paper on the cube is not the paper of ' + date)
    # then the same day without WiFi (outside, 14:00): it must still open the paper, the pictures, the game
    S2 = ['wait 17000', 'shot 97-offline-cover', 'msg {"cmd":"page","n":1}', 'wait 800', 'shot 98-offline-weather',
          'msg {"cmd":"page","n":2}', 'wait 800', 'shot 99-offline-story', 'key ok', 'wait 900', 'shot 99b-offline-game',
          'msg {"cmd":"page","n":%d}' % (n + 2), 'wait 800', 'shot 99c-offline-gameday']
    env2 = dict(os.environ, SIM_EPOCH=str(epoch + int(7.5 * 3600)), SIM_AWAY='1', SIM_FETCHLOG='1')
    try:
        r2 = subprocess.run([exe, '--out', OUT, '--apps', os.path.join(ROOT, 'public/cube/apps')], input='\n'.join(S2) + '\n',
                            capture_output=True, text=True, timeout=120, env=env2)
        log2 = r2.stdout + r2.stderr
        open(os.path.join(OUT, 'sim-offline.log'), 'w').write(log2)
        for l in log2.splitlines():
            if '[news]' in l: err('JavaScript (no WiFi): ' + l.strip())
            if l.startswith('GET') and '/news/today.json' in l: err('without WiFi it still wanted the paper from error.blue: ' + l)
            if l.startswith('GET') and ('.pic' in l or (d['game']['file'] in l)): err('without WiFi a file was missing on the cube: ' + l)
    except subprocess.TimeoutExpired:
        err('the simulator hung without WiFi')
    # PNGs + a contact sheet
    try:
        from PIL import Image, ImageDraw
        fs = sorted(f for f in os.listdir(OUT) if f.endswith('.ppm'))
        # the screen has round corners (~56 px): black them out, as the cube shows it, so cut-off things show up
        mask = Image.new('L', (480, 480), 0); ImageDraw.Draw(mask).rounded_rectangle([0, 0, 479, 479], radius=56, fill=255)
        black = Image.new('RGB', (480, 480), (0, 0, 0))
        for f in fs: Image.composite(Image.open(os.path.join(OUT, f)).convert('RGB'), black, mask).save(os.path.join(OUT, f[:-4] + '.png'))
        cols = 6; rows = (len(fs) + cols - 1) // cols; W = 240
        sh = Image.new('RGB', (cols * (W + 6), rows * (W + 20)), (40, 40, 40)); dr = ImageDraw.Draw(sh)
        for i, f in enumerate(fs):
            im = Image.open(os.path.join(OUT, f[:-4] + '.png')).resize((W, W)); x = (i % cols) * (W + 6); y = (i // cols) * (W + 20)
            sh.paste(im, (x, y + 18)); dr.text((x + 2, y + 3), f[:-4], fill=(255, 255, 0))
        sh.save(os.path.join(OUT, 'sheet.png'))
        for f in fs: os.remove(os.path.join(OUT, f))
    except Exception as e:
        warn(f'no PNGs ({e}); the .ppm files are in {OUT}')

def main():
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    if a: date = a[0]
    else:
        try:
            from zoneinfo import ZoneInfo
            date = datetime.datetime.now(ZoneInfo('Europe/Berlin')).date().isoformat()
        except Exception: date = datetime.date.today().isoformat()
    d = check_pack(date)
    if d and not errors and '--no-sim' not in sys.argv: sim(date, d)
    for w in warns: print('WARN ', w)
    for e in errors: print('ERROR', e)
    if errors: print(f'\nFAILED: {len(errors)} problem(s) in the paper for {date}'); sys.exit(1)
    print(f'OK: the paper for {date} is good to publish' + ('' if '--no-sim' in sys.argv else f' (screenshots: {OUT}/sheet.png)'))

if __name__ == '__main__':
    main()
