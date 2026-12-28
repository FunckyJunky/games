#!/usr/bin/env python3
"""online.py: public/error.online/day.json: which OPK belongs to this engine, the songs of the other parts of the day, and what is in the hut today in plain words (that is what
the real Glovia knows of it). online.sh runs it."""
import json,os,hashlib,re,glob,datetime
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));P=R+'/../../public';W=P+'/error.online';D=json.load(open(R+'/day/day.json'))
c=json.load(open(P+'/funkey/catalog.json'));a=next(p for p in c['programs'] if p['id']=='erroroffline');wasm=hashlib.sha256(open(W+'/eo.wasm','rb').read()).hexdigest()[:12]
L=lambda l:' '.join(x for x in l if x)
def words(k):
    t=D.get('takes',{}).get(k)
    return re.sub(r'\[[^\]]*\]\s*','',' '.join(t['paras'])) if t and 'paras' in t else ''
know={'krant':[L(p['head'])+': '+L(p['body']) for p in D['paper']],'brief':L(D['letter']['lines']),'lied':D['song']['name'],'vraag':L(D['question']['ask']),'dagboek_glovia':str(L(sum((b[1] if isinstance(b[1],list) else [str(b[1])] for b in D['diary']['before'][:1]),[]))),
 'hoorspel':words('hoorspel')[:900],'tijdmachine':words('tijd')[:900],'documentaire':words('docu')[:900],'raadsel':L(D['riddle']['lines']),'sterren':L(D['star_tip']) if isinstance(D['star_tip'],list) else str(D['star_tip'])}
songs=[s for s in D.get('songs',[]) if os.path.exists(f"{W}/songs/{s['f']}")]
json.dump({'date':D['date'],'version':a['version'],'opk':'/funkey/opk/erroroffline.opk','sha':a['sha256'],'size':a['size'],'wasm':wasm,'kijk':hashlib.sha256(open(W+'/kijk.wasm','rb').read()).hexdigest()[:12],'at':datetime.datetime.now(datetime.timezone.utc).strftime('%Y-%m-%dT%H:%M:%SZ'),'clips':[open(f,'rb').read(120)[56:120].split(b'\0')[0].decode('utf-8','replace') for f in sorted(glob.glob(R+'/assets/clips/*.eoclip'))],'song':D['song']['name'],'songs':songs,'know':know},open(W+'/day.json','w'),ensure_ascii=False,indent=1);print('error.online:',D['date'],a['version'],wasm,len(songs),'songs')
