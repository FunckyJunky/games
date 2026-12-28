# the best take of every line -> voice/<id>.mp3, as loud as the file it replaces
import json,glob,os,subprocess,sys,numpy as np; from concurrent.futures import ThreadPoolExecutor
V='/home/claude/games/public/hindenburg/voice/'; OLD='/home/claude/el/old/'; OUT='/home/claude/el/out/'; os.makedirs(OUT,exist_ok=True)
if not os.path.exists(OLD): subprocess.run(['cp','-r',V,OLD])
SR=32000; T={}
for f in glob.glob('cut/*.json'):
    for o in json.load(open(f)): T.setdefault(o['id'],[]).append(o)
sc=lambda o:o['r']-(.5 if o['q']<.1 else 0)
def load(f): return np.frombuffer(subprocess.check_output(['ffmpeg','-v','error','-i',f,'-ac','1','-ar',str(SR),'-f','f32le','-']),np.float32)
def act(x):
    h=SR//50; n=max(1,len(x)//h); e=np.sqrt((x[:n*h].reshape(n,h)**2).mean(1))+1e-7; return float(np.sqrt((e[e>e.max()*.1]**2).mean()))
def level(i):
    try: return act(load(OLD+i+'.mp3'))
    except Exception: print('old file was empty:',i); return .15
def soft(x):
    a=np.abs(x); k=a>.7; y=x.copy(); y[k]=np.sign(x[k])*(.7+.27*np.tanh((a[k]-.7)/.27)); return y
def cut(x,o):
    a=max(0,o['a']-min(.05,o['q']/2)); b=o['b']+min(.16,o['q']/2); y=x[int(a*SR):int(b*SR)].copy(); n=int(.012*SR); y[:n]*=np.linspace(0,1,n); m=int(.05*SR); y[-m:]*=np.linspace(1,0,m); return y
def save(y,i,ref):
    y=y-y.mean(); y=soft(y*ref/act(y)); subprocess.run(['ffmpeg','-v','error','-y','-f','f32le','-ar',str(SR),'-ac','1','-i','-','-c:a','libmp3lame','-b:a','56k','-map_metadata','-1',OUT+i+'.mp3'],input=y.astype(np.float32).tobytes(),check=True)
if __name__=='__main__':
    by={}; bad=[]
    for i,L in T.items():
        if '~' in i: continue
        o=max(L,key=sc)
        if sc(o)<.8: bad.append(o)
        if o['b']>o['a']: by.setdefault(o['gen'],[]).append(o)
    def one(g):
        x=load(f'raw/{g}.mp3')
        for o in by[g]:
            f=OUT+o['id']+'.mp3'
            if not os.path.exists(f) or '-f' in sys.argv or os.path.getmtime(f)<max(os.path.getmtime(c) for c in glob.glob(f"cut/{o['who']}*.json")): save(cut(x,o),o['id'],level(o['id']))
        return len(by[g])
    with ThreadPoolExecutor(3) as p: print(sum(p.map(one,by)),'lines')
    # many throats: the same words of eight people, not quite together
    al={}
    for i,L in T.items():
        if '~' in i: o=max(L,key=sc); (al.setdefault(i.split('~')[0],[]).append(o) if sc(o)>.7 else 0)
    for i,L in al.items():
        ys=[cut(load(f"raw/{o['gen']}.mp3"),o) for o in L]; n=max(map(len,ys))+SR//4; m=np.zeros(n,np.float32)
        for k,y in enumerate(ys): s=int(SR*[0,.03,.07,.02,.1,.05,.12,.08][k%8]); m[s:s+len(y)]+=y/act(y)*[1,.9,.8,1,.7,.9,.6,.8][k%8]
        save(m,i,level(i)); print('together',i,len(L))
    json.dump([dict(id=o['id'],who=o['who'],t=o['t'],r=o['r'],q=o['q'],h=o['h']) for o in bad],open('bad.json','w'),ensure_ascii=False,indent=0)
    print('not good enough:',len(bad)); [print(o['who'],'|',o['t'],'|',o['h'],o['r'],o['q']) for o in bad]
