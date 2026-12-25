"""mkvoice.py: the voices (Piper, en_GB VCTK voices, CC BY 4.0) -> voices.bin (8-bit u-law, 11025 Hz) + voices.h"""
import onnxruntime, json, subprocess, unicodedata, re, numpy as np, sys
from scipy.signal import resample_poly, butter, sosfilt
M='/home/claude/dl/vits-piper-en_GB-vctk-medium/'
S=onnxruntime.InferenceSession(M+'en_GB-vctk-medium.onnx'); J=json.load(open(M+'en_GB-vctk-medium.onnx.json')); PM=J['phoneme_id_map']
def gen(t,s,sp):
    out=[]                                       # espeak-ng gives the sounds, sentence by sentence; Piper speaks them
    for part in re.findall(r'[^.!?]+[.!?]',t):
        p=subprocess.run(['espeak-ng','-v',J['espeak']['voice'],'-q','--ipa',part],capture_output=True,text=True).stdout.strip().replace('\n',', ')
        p=re.sub(r'\([^)]*\)','',p).replace('\u200d',''); p=unicodedata.normalize('NFD',p)+part[-1]
        ids=PM['^']+PM['_']
        for c in p:
            if c in PM: ids=ids+PM[c]+PM['_']
        ids=ids+PM['$']
        r=S.run(None,{'input':np.array([ids],dtype=np.int64),'input_lengths':np.array([len(ids)],dtype=np.int64),'scales':np.array([.667,1/sp,.8],dtype=np.float32),'sid':np.array([s],dtype=np.int64)})[0].squeeze()
        out+=[r,np.zeros(4400,dtype=np.float32)]
    return np.concatenate(out),22050
def f0(x,sr):
    r=[]
    for i in range(0,len(x)-2048,2048):
        w=x[i:i+2048]*np.hanning(2048)
        if np.abs(w).max()<.05: continue
        c=np.fft.irfft(np.abs(np.fft.rfft(w,4096))**2)[:2048]; lo,hi=sr//330,sr//65; k=lo+c[lo:hi].argmax()
        if c[k]>.45*c[0]: r.append(sr/k)
    return float(np.median(r)) if r else 0
if len(sys.argv)>1:
    for s in range(0,109,2):
        x,sr=gen('Lighthouse, is anybody up there tonight? The water is very cold.',s,.9); print(s,round(f0(x,sr)),round(len(x)/sr,2))
    sys.exit()
V={k:(int(a),float(b)) for k,a,b in (l.split() for l in open('cast.txt') if l.strip())}
rows=[];blob=bytearray()
for l in open('lines.txt'):
    if l.startswith('#') or not l.strip(): continue
    i,v,t=[q.strip() for q in l.split('|')]; x,sr=gen(t,*V[v]); x=resample_poly(x,1,2)
    q=np.abs(x)>.012; a=np.argmax(q); b=len(q)-np.argmax(q[::-1]); x=x[max(0,a-300):b+900]
    if v!='k': x=sosfilt(butter(4,[280,4300],'band',fs=11025,output='sos'),x)      # the radio, for real
    else: x=sosfilt(butter(2,150,'high',fs=11025,output='sos'),x)
    x=x/np.sqrt((x[np.abs(x)>.02]**2).mean())*.2; x=np.tanh(x*1.05)*.92
    u=np.sign(x)*np.log1p(255*np.abs(x))/np.log(256); u=np.clip(np.round(u*127)+128,1,255).astype(np.uint8)
    rows.append((i,len(blob),len(u),v=='k',t)); blob+=u.tobytes(); print(i,round(len(u)/11025,2))
open('voices.bin','wb').write(blob)
h=open('voices.h','w'); h.write('/* made by mkvoice.py */\nenum { '+', '.join('V_'+r[0] for r in rows)+', NVOICE };\nstatic const struct { int off, len, keeper; const char *t; } VO[NVOICE] = {\n'+''.join('  { %d, %d, %d, "%s" },\n'%(r[1],r[2],r[3],r[4]) for r in rows)+'};\n')
print(len(blob))
