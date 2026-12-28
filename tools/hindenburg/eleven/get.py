# finds the addresses in the saved answers, fetches the recordings: raw/<generation>.mp3
import json,glob,subprocess,os,re
for f in glob.glob('/tmp/claude-tool-results/*/*.txt')+glob.glob('urls*.txt'):
    s=open(f).read()
    for u in re.findall(r'"preview_url": "(https://elevenlabsusercontent[^"]+content\.mp3[^"]+)"',s):
        g=u.split('/content.mp3')[0].split('/')[-1]; o=f'raw/{g}.mp3'
        if not os.path.exists(o): subprocess.run(['curl','-sSf','-m','90','-o',o,u]); print(g,os.path.getsize(o) if os.path.exists(o) else 'failed')
