import json,glob,difflib; from asr import *; from split import norm; from split2 import energy
R=rec(); X={}
def near(gen):
    if gen not in X: x=load(f'raw/{gen}.mp3'); e=energy(x); w=e<-26; G=[];st=0
    else: return X[gen]
    p=0
    while p<len(w):
        if w[p]:
            s=p
            while p<len(w) and w[p]: p+=1
            if p-s>=26: G.append((s/200,p/200))
        else: p+=1
    X[gen]=(x,[(0,0)]+G+[(len(x)/16000,)*2]); return X[gen]
Y=lambda t:t.replace('yeah','ja').replace('yahya','jaja').replace('yaya','jaja').replace('yah','ja')
for f in sorted(glob.glob('cut/*.json')):
    O=json.load(open(f)); ch=0
    for o in O:
        if o['q']>=.24 and o['b']>o['a']: continue
        x,G=near(o['gen']); L=norm(o['t']); best=(-1,)
        A=[g for g in G if abs(g[1]-o['a'])<(3 if o["q"]==0 else 1.3)]; B=[g for g in G if abs(g[0]-o['b'])<(3 if o["q"]==0 else 1.3)]
        for ga in A:
            for gb in B:
                if not .2<gb[0]-ga[1]<30: continue
                y=x[int(max(0,ga[1]-.04)*16000):int((gb[0]+.08)*16000)]; h=Y(norm(hear(R,np.concatenate([np.zeros(3200,np.float32),y,np.zeros(6400,np.float32)])).text)); r=difflib.SequenceMatcher(None,h,L,autojunk=False).ratio()
                if r>best[0]: best=(r,ga[1],gb[0],min(ga[1]-ga[0] or 9,gb[1]-gb[0] or 9),h)
        if best[0]>.6 or best[0]>o['r']: o.update(r=round(best[0],3),a=best[1],b=best[2],q=round(best[3],3),h=best[4]); ch+=1; print(o['who'],round(best[0],2),round(best[3],2),o['t'][:60],'|',best[4][:60])
        else: print('STILL',o['who'],o['t'],best)
    if ch: json.dump(O,open(f,'w'),ensure_ascii=False,indent=0)
