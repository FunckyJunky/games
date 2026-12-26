#!/usr/bin/env python3
"""fetch.py result.json [...] : put finished ElevenLabs results (saved with _save_result_to_file) in the cache of takes.
Every take is recognised by its text: day.json 'takes' says which text belongs to which name. Says what still has to be transcribed."""
import glob,re,difflib
from lib import *
D=json.load(open(ROOT+'/day/day.json'));os.makedirs(CACHE+'/takes',exist_ok=True);date=D['date']
FX=json.load(open(ROOT+'/assets/fixed.json'));T={date+'-'+k:v for k,v in D.get('takes',{}).items()}
if '--fixed' in sys.argv:T.update(FX['takes']);sys.argv.remove('--fixed') # the remarks that stay: only after a change in assets/fixed.json
files=[f for a in sys.argv[1:] for f in (glob.glob(a+'/**/*',recursive=True) if os.path.isdir(a) else [a]) if os.path.isfile(f)]
med=[];tr=[]
for f in files:
    try:j=json.load(open(f))
    except Exception:continue
    if isinstance(j,dict):med+=j.get('media') or [];tr+=j.get('transcripts') or []
sq=lambda t:re.sub(r'\s+',' ',t).strip()
bad=0
for name,t in T.items():
    p=CACHE+'/takes/'+name
    if os.path.exists(p+'.json') and json.load(open(p+'.json')).get('words'):continue
    text=sq(' '.join(t['paras'])) if 'paras' in t else sq(t['prompt']);m=[x for x in med if sq(x.get('prompt',''))==text and x.get('url')]
    if not m:
        if not os.path.exists(p+'.mp3'):print('MISSING  ',name,'- not generated yet, or the text in day.json is not what was sent');bad=1;continue
    else:
        m=sorted(m,key=lambda x:'words' in x)[-1];subprocess.run(['curl','-sS','-f','-m','120','-o',p+'.mp3',m['url']],check=True)
    words=(m or {}).get('words') if m else None
    if 'paras' in t and not words:
        c=[(difflib.SequenceMatcher(None,norm(z.get('text','')),norm(plain(text)),autojunk=False).ratio(),i) for i,z in enumerate(tr)];c=max(c) if c else (0,0)
        if c[0]>.55:words=tr[c[1]]['words']
        else:print('TRANSCRIBE',name,'- node',(m or {}).get('node_id','?'),'(creative_transcribe_audio with connect_from), then run fetch.py again');bad=1
    if t.get('lyrics'):
        c=[(difflib.SequenceMatcher(None,norm(z.get('text','')),norm(' '.join(a+' '+b for a,b in t['lyrics'])),autojunk=False).ratio(),i) for i,z in enumerate(tr)];c=max(c) if c else (0,0)
        if c[0]>.5:words=tr[c[1]]['words']
        else:print('TRANSCRIBE',name,'(the song) - node',(m or {}).get('node_id','?'));bad=1
    json.dump({'paras':t.get('paras'),'lyrics':t.get('lyrics'),'words':words or ([] if 'paras' not in t and not t.get('lyrics') else None)},open(p+'.json','w'),ensure_ascii=False);print('ok       ',name)
sys.exit(bad)
