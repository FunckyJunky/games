#!/usr/bin/env python3
"""check.py [YYYY-MM-DD] : may this day go out? Looks for leftovers of the day before, things that are missing, and words that do not fit. Prints every problem; exit 0 = good."""
import datetime,hashlib
from lib import *
D=json.load(open(ROOT+'/day/day.json'));bad=[];warn=[]
def no(m):bad.append(m)
date=D['date'];dt=datetime.date.fromisoformat(date);want=sys.argv[1] if len(sys.argv)>1 else None
if want and want!=date:no(f'the date is {date}, not {want}')
OLD=sorted(x for x in os.listdir(ROOT+'/art/old') if os.path.exists(ROOT+f'/art/old/{x}/day.json') and x<date) if os.path.isdir(ROOT+'/art/old') else []
P=[json.load(open(ROOT+f'/art/old/{x}/day.json')) for x in OLD]
def walk(o,p=''):
    if isinstance(o,dict):
        for k,v in o.items():yield from walk(k,p+'.(key)');yield from walk(v,p+'.'+k)
    elif isinstance(o,list):
        for i,v in enumerate(o):yield from walk(v,f'{p}[{i}]')
    elif isinstance(o,str):yield p,o
txt=dict(walk(D))
for p,s in txt.items():
    if 'TODO' in s:no(f'still to do: {p}')
# nothing may be a leftover of an earlier day: these texts have to be new
FRESH=['.hello','.paper','.star_tip','.letter.lines','.play.sub','.riddle.lines','.riddle.answers','.walk','.diary.today','.question.ask','.question.answers','.question.reply','.tm.parts','.dc.parts','.song.name','.slide_done','.takes','.notes']
SAME=('Honderd jaar geleden','je ','tijdmachine')
for q in P:
    o={norm(s):p for p,s in walk(q)}
    for p,s in txt.items():
        if any(p.startswith(f) for f in FRESH) and '.sources' not in p and '.voice' not in p and '.kind' not in p and not p.endswith('(key)') and len(norm(s))>11 and not s.startswith(SAME) and norm(s) in o:no(f'the same words as on {q["date"]}: {p}: {s[:70]}')
    if q['code']==D['code']:no(f'the code is the one of {q["date"]}')
if P:
    q=P[-1];o=OLD[-1]
    for f in('tm.h','dc.h','song.h','play.h','walk.h','news.h','paper.h')+(('arrival.h',) if D['arrival']==5 else ()):
        a,b=open(ROOT+'/day/'+f).read(),open(ROOT+f'/art/old/{o}/{f}').read();r=difflib.SequenceMatcher(None,a.split('\n'),b.split('\n')).ratio() if a!=b else 1
        if r>.6:no(f'day/{f} is still (nearly) the picture of {o} ({r:.0%} the same lines)')
    if (dt-datetime.date.fromisoformat(o)).days==1:
        if not D['riddle_yesterday'] or D['riddle_yesterday']['solution']!=q['riddle']['solution']:no('yesterday\'s riddle gets no answer')
        if D['diary']['before'][0][0]!=o:no('the diary does not have the page of '+o)
    if D['treasure']['set']==q['treasure']['set'] and D['treasure']['all'][:len(q['treasure']['all'])]!=q['treasure']['all']:no('earlier finds of this week were changed')
# the news has to be real and of today
srcs=[s for p in D['paper'] for s in p['sources']]
if sum(s.startswith('http') for s in srcs)<(2 if not P else 4):no('the paper needs the addresses of its sources (at least 4 http links)')
if len(D['paper'])<4:no('the paper needs four pages')
w=D['weather'].get(date)
if not w:no('no weather for '+date)
if len(D['weather'])<5 and P:no('give the weather of at least 5 days, so the hut still knows it when the FunKey was not plugged in')
for k,v in D['weather'].items():
    if len(v)!=4 or not(0<=v[0]<=4 and 0<=v[1]<=4 and -25<v[3]<=v[2]<42):no(f'weather of {k} looks wrong: {v}')
y=str(dt.year-100)
if P and y not in json.dumps(D['tm'])+json.dumps(D['takes'].get('tijd',{}))+open(ROOT+'/day/tm.h').read():no('the time machine does not go to '+y)
if P and ('T("%s'%y not in open(ROOT+'/day/tm.h').read() and y not in open(ROOT+'/day/tm.h').read()):warn.append('the year is nowhere in the pictures of the time machine')
if D['letter']['lines'][0] and y not in D['letter']['lines'][0]:warn.append('the letter has no date of '+y)
dd=open(ROOT+'/art/diary.h').read()
for b in D['diary']['before']:
    if f"dd_{b[0].replace('-','')}(" not in dd:no('no drawing for the diary page of '+b[0])
tr=open(ROOT+'/art/treasure.h').read()
if not re.search(r'if\(k==%d\)'%(D['treasure']['n']-1),tr):no('art/treasure.h has no picture for find %d'%D['treasure']['n'])
if P and tr.count('treasure_big') and OLD and os.path.exists(ROOT+f'/art/old/{OLD[-1]}/treasure_big.txt') and open(ROOT+f'/art/old/{OLD[-1]}/treasure_big.txt').read()==re.search(r'static void treasure_big.*',tr,re.S)[0]:no('treasure_big still draws the find of '+OLD[-1])
if P:
    s=D['show']
    if len(s['starts'])!=8:no('the show needs 8 parts')
    T=D['takes'];n=sum(len(plain(' '.join(T[k]['paras'])).split()) for k in('showg','showh'));
    if n<230:no(f'the show has only {n} words: three minutes need 230 or more')
    for k,a in(('tijd',90),('docu',110),('hoorspel',90),('krant',60)):
        n=len(plain(' '.join(T[k]['paras'])).split())
        if n<a:no(f'{k} is short: {n} words, at least {a}')
# private things do not belong in a public repository
for p,s in txt.items():
    if re.search(r'\b(oma|Natasha|Omring|Oleksiy|Alex)\b',s,re.I):no(f'private name in {p}: {s[:60]}')
# the built app: same date, behaviour, widths, sound
g=ROOT+'/day.gen.h'
if not os.path.exists(g) or '#define DAY_DATE "%s"'%date not in open(g).read():no('make.py has not run for this day')
elif os.path.getmtime(g)<os.path.getmtime(ROOT+'/day/day.json'):no('day.json is newer than what make.py made: run it again')
t=ROOT+'/build/tst'
if os.path.exists(t):
    subprocess.run(['rm','-rf','/tmp/eo-check']);r=subprocess.run([t,'checks'],capture_output=True,text=True,errors='replace',env=dict(os.environ,EO_DATA=ROOT+'/build/data',EO_DIR='/tmp/eo-check'));
    for l in r.stdout.split('\n'):
        if l.startswith('FAIL'):no(l)
    if r.returncode and 'FAIL' not in r.stdout:no('build/tst checks stopped: '+r.stderr[-200:])
else:no('build/tst is missing: run build.sh')
o=ROOT+'/build/erroroffline.opk'
if not os.path.exists(o) or os.path.getmtime(o)<os.path.getmtime(ROOT+'/build/data/day.bin'):no('the OPK is older than the data: run build.sh')
elif os.path.getsize(o)>38e6:no('the OPK is over 38 MB')   # his clip alone is 12.5 MB; over 25 MiB pub.sh sends it in parts
for w in warn:print('look at:',w)
for b in bad:print('NO:',b)
print('this day may go out' if not bad else f'{len(bad)} things to fix');sys.exit(bool(bad))
