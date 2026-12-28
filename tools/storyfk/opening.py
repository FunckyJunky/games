# opening.py <sig|pri>: the silent film of the opening, from the website's own opening, 24 pictures a second -> <g>/data/open.mpg, openlen.h
import sys,asyncio,http.server,threading,base64,subprocess
from playwright.async_api import async_playwright
g=sys.argv[1]
class H(http.server.SimpleHTTPRequestHandler):
    def __init__(s,*a,**k):super().__init__(*a,directory=f'/home/claude/st/{g}/dist',**k)
    def log_message(s,*a):pass
s=http.server.ThreadingHTTPServer(('127.0.0.1',0),H);P=s.server_port;threading.Thread(target=s.serve_forever,daemon=True).start()
async def main():
  async with async_playwright() as p:
    b=await p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist'])
    q=await b.new_page(viewport={'width':300,'height':300},device_scale_factor=1);q.on('pageerror',lambda e:print('ERR',e.stack[:400]))
    await q.add_init_script('window.TEST=1');await q.goto(f'http://127.0.0.1:{P}/index.html');await q.wait_for_function('window.zm&&zm.get().ready',timeout=90000)
    # the player draws the disc itself: here the bare picture, never black at the two ends
    await q.evaluate("()=>{const r=render;render=(w,h,f,O)=>{delete O.iris;delete O.hg;O.dim=1;if(pt<LA+THRU||pt>OPL())O.black=0;r(w,h,f,O)}}")
    LA_,E=await q.evaluate('[LA,OPL()+2.6]');n=int(round((E-LA_)*24));print(g,LA_,E,n,flush=True)
    while await q.evaluate('pt')<LA_-1e-3:await q.evaluate(f"zm.step(Math.min(.05,{LA_}-pt+1e-4))")
    for i in range(300):
        if await q.evaluate('!!(BK&&!BK.load&&BK.pl)'):break
        await asyncio.sleep(.1)
    f=subprocess.Popen(['ffmpeg','-v','error','-y','-f','image2pipe','-framerate','24','-c:v','mjpeg','-i','-','-vf','scale=240:240:flags=lanczos','-c:v','libx264','-crf','4','-preset','veryfast','-pix_fmt','yuv444p',f'/tmp/open_{g}.mp4'],stdin=subprocess.PIPE)
    for i in range(n):
        for k in range(100):
            if not await q.evaluate('!!(BK&&BK.load)'):break
            await asyncio.sleep(.05)
        u=await q.evaluate("()=>{zm.step(1/24);return cv.toDataURL('image/jpeg',.96)}");f.stdin.write(base64.b64decode(u.split(',')[1]))
    f.stdin.close();f.wait();await b.close()
    subprocess.run(['ffmpeg','-v','error','-y','-i',f'/tmp/open_{g}.mp4','-c:v','mpeg1video','-b:v','900k','-maxrate','1400k','-bufsize','600k','-g','24','-bf','2','-an','-r','24',f'{g}/data/open.mpg'],check=True)
    open(f'{g}/openlen.h','w').write('#define OP_END %.3ff\n'%(n/24))
asyncio.run(main())
