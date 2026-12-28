#!/usr/bin/env python3
# audio.py: voices, music and sounds as small mono mp3s made for the one little speaker: no deep bass, clear voices, one loudness
import subprocess,glob,os,sys,concurrent.futures as cf
G=sys.argv[1];D='/home/claude/st/%s/'%G;O=G+'/data/a/';os.makedirs(O,exist_ok=True)
V='highpass=f=170:p=2,highpass=f=120,equalizer=f=2900:t=q:w=1:g=3,acompressor=threshold=-24dB:ratio=3:attack=6:release=140:makeup=4,'
M='highpass=f=160:p=2,equalizer=f=1800:t=q:w=.8:g=2,'
def job(a):
    src,dst,f,kb,lufs=a
    r=subprocess.run(['ffmpeg','-v','error','-y','-i',src,'-ac','1','-af',f+'loudnorm=I=%s:TP=-1.5:LRA=9,aresample=22050,alimiter=limit=.93'%lufs,'-ar','22050','-c:a','libmp3lame','-b:a',kb+'k','-write_xing','0','-id3v2_version','0','-map_metadata','-1',dst],capture_output=True,text=True)
    return dst,r.stderr[:200]
J=[]
for p in sorted(glob.glob(D+'voice/*.mp3')):J.append((p,O+os.path.basename(p),V,'32','-13'))
for p in sorted(glob.glob(D+'snd/s_*.mp3')):J.append((p,O+os.path.basename(p),'highpass=f=130:p=2,','40','-15'))
J.append((D+'snd/m_walk.mp3',O+'m_walk.mp3',M,'40','-16'))
J.append((D+'snd/m_calm.mp3',O+'m_calm.mp3',M,'40','-17'))
J.append(('/home/claude/st/tr/%s/trailer.mp4'%G,O+'trailer.mp3',M,'48','-13'))
def gain(src,f,want):
    r=subprocess.run(['ffmpeg','-hide_banner','-i',src,'-ac','1','-af',f+'ebur128','-f','null','-'],capture_output=True,text=True).stderr
    return want-float(r[r.rindex('I:'):].split()[1])
# the theme in two files, the instruments and the singing: one and the same gain, so that together they stay the song
g=gain(D+'snd/m_song.mp3',M,-15)
for a,b in(('m_thi','m_theme'),('m_vox','m_vox')):
    subprocess.run(['ffmpeg','-v','error','-y','-i',D+'snd/%s.mp3'%a,'-ac','1','-af',M+'volume=%.1fdB,aresample=22050,alimiter=limit=.93:level=0'%g,'-ar','22050','-c:a','libmp3lame','-b:a','40k','-write_xing','0','-id3v2_version','0','-map_metadata','-1',O+b+'.mp3'],check=True)
with cf.ThreadPoolExecutor(2) as ex:
    for d,e in ex.map(job,J):
        if e:print(d,e)
print('theme gain %.1f'%g,len(J),sum(os.path.getsize(x) for x in glob.glob(O+'*')))
