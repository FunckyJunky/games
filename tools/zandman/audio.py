#!/usr/bin/env python3
# audio.py: voices, music and sounds as small mono mp3s made for the one little speaker: no deep bass, clear voices, one loudness
import subprocess,glob,os,sys,concurrent.futures as cf
D='/home/claude/site/dist/';os.makedirs('data/a',exist_ok=True)
V='highpass=f=170:p=2,highpass=f=120,equalizer=f=2900:t=q:w=1:g=3,acompressor=threshold=-24dB:ratio=3:attack=6:release=140:makeup=4,'
M='highpass=f=160:p=2,equalizer=f=1800:t=q:w=.8:g=2,'
def job(a):
    src,dst,f,kb,lufs=a
    r=subprocess.run(['ffmpeg','-v','error','-y','-i',src,'-ac','1','-af',f+'loudnorm=I=%s:TP=-1.5:LRA=9,aresample=22050,alimiter=limit=.93'%lufs,'-ar','22050','-c:a','libmp3lame','-b:a',kb+'k','-write_xing','0','-id3v2_version','0','-map_metadata','-1',dst],capture_output=True,text=True)
    return dst,r.stderr[:200]
J=[]
for p in sorted(glob.glob(D+'*.mp3')):
    n=os.path.basename(p)[:-4]
    if n.startswith('n_') or n[0]=='v' and n[1:].isdigit():J.append((p,'data/a/%s.mp3'%n.replace('n_',''),V,'32','-13'))
    elif n[:2]=='m_' and n not in('m_broll','m_rise'):J.append((p,'data/a/%s.mp3'%n,M,'40','-15'))
    elif n[:2]=='s_' and n!='s_riser':J.append((p,'data/a/%s.mp3'%n,'highpass=f=130:p=2,','40','-15'))
    elif n=='trailer':J.append((p,'data/a/trailer.mp3',M,'48','-13'))
with cf.ThreadPoolExecutor(2) as ex:
    for d,e in ex.map(job,J):
        if e:print(d,e)
print(len(J),sum(os.path.getsize(j[1]) for j in J))
