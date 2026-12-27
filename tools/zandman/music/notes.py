import numpy as np,librosa,onnxruntime as ort,sys,json,warnings;warnings.filterwarnings('ignore')
s=ort.InferenceSession('/usr/local/lib/python3.13/dist-packages/basic_pitch/saved_models/icassp_2022/nmp.onnx');I=s.get_inputs()[0].name;print([ (o.name,o.shape) for o in s.get_outputs()])
def run(y):
    N=43844;ov=30*256;hop=N-ov;y=np.concatenate([np.zeros(ov//2,'f4'),y,np.zeros(N,'f4')]);R={}
    for a in range(0,len(y)-N,hop):
        for o,v in zip(s.get_outputs(),s.run(None,{I:y[a:a+N].reshape(1,-1,1).astype('f4')})):R.setdefault(v.shape[-1] if v.shape[-1]!=88 else o.name,[]).append(v[0][15:-15])
    return {k:np.concatenate(v) for k,v in R.items()}
def notes(p,on_t,fr_t,mn,lo=21,hi=108):
    y,_=librosa.load(p,sr=22050);R=run(y);ks=[k for k in R if k!=264]
    from basic_pitch.note_creation import output_to_notes_polyphonic as f
    A,B=R[ks[0]],R[ks[1]]
    if A.mean()<B.mean():A,B=B,A   # frames are denser than onsets
    ev=f(A,B,on_t,fr_t,mn,True,librosa.midi_to_hz(hi),librosa.midi_to_hz(lo),True)
    ev=[(a/86.1328,b/86.1328,int(m),float(v)) for a,b,m,v in ev];ev.sort();return ev,len(y)/22050
if __name__=='__main__':
    for n,src in(('walk','/home/claude/site/dist/m_walk.mp3'),('doll','/home/claude/site/dist/m_doll.mp3'),('thi','/tmp/calm/m_thi.wav'),('vox','/tmp/calm/m_vox.wav')):
        e,d=notes(src,.5,.3,11);json.dump([e,d],open('/tmp/calm/n_%s.json'%n,'w'));print('##',n,round(d,1),len(e));print(' '.join('%.2f:%s%s'%(a,librosa.midi_to_note(m,unicode=False),'!' if v>.6 else '') for a,b,m,v in e if a<32))
