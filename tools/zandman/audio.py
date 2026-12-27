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
T='/tmp/calm/' # the theme in two tracks and the calm piece (see README)
for p in sorted(glob.glob(D+'*.mp3')):
    n=os.path.basename(p)[:-4]
    if n in('m_thic','m_walkc','m_dollc','m_theme','m_thi','m_vox','m_calm','m_day','s_pen'):continue
    if n.startswith('n_') or n[0]=='v' and n[1:].isdigit():J.append((p,'data/a/%s.mp3'%n.replace('n_',''),V,'32','-13'))
    elif n[:2]=='m_' and n not in('m_broll','m_rise'):J.append((p,'data/a/%s.mp3'%n,M,'40','-15'))
    elif n[:2]=='s_' and n!='s_riser':J.append((p,'data/a/%s.mp3'%n,'highpass=f=130:p=2,','40','-15'))
    elif n=='trailer':J.append((p,'data/a/trailer.mp3',M,'48','-13'))
def fixed(src,dst,f,kb):
    r=subprocess.run(['ffmpeg','-v','error','-y','-i',src,'-ac','1','-af',f+'aresample=22050,alimiter=limit=.93:level=0','-ar','22050','-c:a','libmp3lame','-b:a',kb+'k','-write_xing','0','-id3v2_version','0','-map_metadata','-1',dst],capture_output=True,text=True)
    if r.stderr:print(dst,r.stderr[:200])
# fixed gains, no loudnorm: together the two tracks must stay the song
fixed(T+'m_thi.wav','data/a/m_theme.mp3',M+'volume=3.5dB,','40');fixed(T+'m_vox.wav','data/a/m_vox.mp3',M+'volume=0.5dB,','40')
for a,b in(('m_thic','m_themec'),('m_walkc','m_walkc'),('m_dollc','m_dollc')):fixed(D+a+'.mp3','data/a/%s.mp3'%b,'highpass=f=95:p=2,equalizer=f=1500:t=q:w=.8:g=3,loudnorm=I=-17:TP=-1.5:LRA=9,','40')
fixed(D+'m_day.mp3','data/a/m_day.mp3',M+'afade=t=out:st=53:d=3,loudnorm=I=-15:TP=-1.5:LRA=9,','40')
fixed(T+'calm_fk.wav','data/a/m_calm.mp3',M+'volume=-1dB,','40');fixed(D+'s_pen.mp3','data/a/s_pen.mp3','','32')
if len(sys.argv)>1:sys.exit()
with cf.ThreadPoolExecutor(2) as ex:
    for d,e in ex.map(job,J):
        if e:print(d,e)
print(len(J),sum(os.path.getsize(j[1]) for j in J))
