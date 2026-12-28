import json,difflib,os,time; from asr import *; from split import norm
R=rec(); L=json.load(open('/tmp/vt/lines.json')); o=open('ver.txt','w'); t=time.time()
Y=lambda t:t.replace('yeah','ja').replace('yah','ja').replace('ya','ja')
for n,l in enumerate(L):
    x=load(f"out/{l['id']}.mp3"); h=norm(hear(R,np.concatenate([np.zeros(3200,np.float32),x,np.zeros(6400,np.float32)])).text); T=norm(l['text'].replace('{TOWN}, by the chart','Right where the chart puts it')); r=max(difflib.SequenceMatcher(None,a,T,autojunk=False).ratio() for a in (h,Y(h)))
    o.write(f"{r:.3f}\t{len(x)/16000:.2f}\t{len(T)}\t{l['id']}\t{l['who']}\t{l['text']}\t{h}\n"); o.flush()
print('done',time.time()-t)
