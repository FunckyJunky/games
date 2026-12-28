import json,sys,subprocess,os
F='/tmp/claude-tool-results/860a16d5-ec8c-5f5b-bc73-4bd3026d3eaf/'
K={'Victorian steam':'train','Bottom of':'cutting','Open grassy':'field','Victorian town':'square','Slow river':'river','High above':'high','One large':'drop','small bird':'flap','flock':'flock','Leather':'steps','Slow dark':'song_sig','quiet low solo':'walk_sig','Tender slow':'song_pri','Quiet tender':'walk_pri'}
n={}
for f in sys.argv[1:]:
    for m in json.load(open(F+f))['media']:
        k=next(v for a,v in K.items() if a in m['prompt']);n[k]=n.get(k,0)+1;o=f"raw/{k}{n[k]}.mp3"
        if not os.path.exists(o):subprocess.run(['curl','-sS','--fail','-o',o,m['url']],check=True)
        r=subprocess.run(['ffmpeg','-i',o,'-af','volumedetect','-f','null','-'],capture_output=True,text=True).stderr
        print(o,m['duration_secs'],[l.split('] ')[1] for l in r.split('\n') if 'mean_v' in l or 'max_v' in l])
