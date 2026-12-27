#!/usr/bin/env python3
"""songs.py: the songs of the afternoon, the evening and the night for error.online (public/error.online/songs). The morning song is in the FunKey app itself. Takes middaglied, avondlied
and nachtlied in day.json, each with name, prompt and lyrics; fetch.py puts them in the cache like every take. A song that is missing is left out: the phone then plays the morning song. pub.sh runs it."""
import glob
from lib import *
W=ROOT+'/../../public/error.online/songs';os.makedirs(W,exist_ok=True);p=ROOT+'/day/day.json';D=json.load(open(p));date=D['date'];S=[]
for slot,k in enumerate(('middaglied','avondlied','nachtlied'),1):
    t=D.get('takes',{}).get(k);f=f'{CACHE}/takes/{date}-{k}'
    if not t or not os.path.exists(f+'.mp3'):print('no',k);continue
    s=load(f+'.mp3');s=s*(.13/np.sqrt((s**2).mean()));out=f'{date}-{slot}.mp3';enc(s,W+'/'+out,kb=64,lufs=None);L=[]
    if os.path.exists(f+'.json'):
        raw=[(w['text'].strip(),w['start'],w['end']) for w in json.load(open(f+'.json')).get('words') or [] if w.get('type','word')=='word' and w['text'].strip() and w['text'].strip()[0] not in '[(']
        ps=[(a+' '+b).strip() for a,b in t['lyrics']]
        try:
            o,ok=retext(raw,ps)
            if ok>.45:L=[[round(max(0,w[0][1]-.3),2),round(w[-1][2]+.8,2),x] for w,x in zip(o,ps) if w]
        except Exception as e:print(k,'words not timed:',e)
    S.append({'slot':slot,'f':out,'name':t.get('name') or k,'len':round(len(s)/SR,2),'lines':L})
if not S and D.get('songs') and all(os.path.exists(W+'/'+s['f']) for s in D['songs']):print('no takes here: the songs that are on the site stay');sys.exit(0) # an engine change only, see regen.py
D['songs']=S;json.dump(D,open(p,'w'),ensure_ascii=False,indent=1)
for x in glob.glob(W+'/*.mp3'):
    if os.path.basename(x) not in [q['f'] for q in S] and S:os.remove(x)
print('songs for the phone:',[q['name'] for q in S])
