# plays a whole story twice (real / imagined), helped by the automatic hand; reports errors, waits, lost sound
import sys,os,asyncio,http.server,threading,time
from playwright.async_api import async_playwright
G=os.environ['G']
class H(http.server.SimpleHTTPRequestHandler):
    def __init__(s,*a,**k):super().__init__(*a,directory=f'/home/claude/st/{G}/dist',**k)
    def log_message(s,*a):pass
s=http.server.ThreadingHTTPServer(('127.0.0.1',0),H);P=s.server_port;threading.Thread(target=s.serve_forever,daemon=True).start()
async def main():
  async with async_playwright() as p:
    b=await p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist','--autoplay-policy=no-user-gesture-required'])
    g=await b.new_page(viewport={'width':240,'height':240},device_scale_factor=1);bad=[]
    g.on('pageerror',lambda e:print('ERR',e.stack[:700]));g.on('console',lambda m:print('C',m.text[:500]) if m.type=='error' and '404' not in m.text else 0);g.on('response',lambda r:bad.append(r.url) if r.status>=400 else 0)
    await g.goto(f'http://127.0.0.1:{P}/index.html');await g.wait_for_function('window.zm&&zm.get().ready',timeout=60000)
    await g.evaluate("window.TEST=1;zm.playGame()");await g.wait_for_function("zm.get().mode=='play'&&zm.BK()&&!zm.BK().load");await g.evaluate("window.FAST=6")
    for turn in(0,1):
      last=None;seen=[];t0=time.time()
      while time.time()-t0<200:
        r=await g.evaluate("""()=>{const o=[];for(let i=0;i<20;i++){zm.step(.05);const B=zm.BK();if(!B)break;if(B.load)break;if(![zm.cam.x,zm.cam.y,zm.cam.z,zm.cam.yaw].every(Number.isFinite))o.push('cam NaN '+B.ch+' '+B.seg+' '+B.t)}const B=zm.BK();return{ch:B&&B.ch,seg:B&&B.seg,t:B&&+B.t.toFixed(1),o,w:B&&B.wait&&B.wait.k+' '+B.wait.l,ask:B&&!!B.ask,mode:zm.get().mode,err:window.ERR}}""")
        if r['o'] or r.get('err'):print(r['o'][:2],r.get('err'));break
        if r['w'] and r['w'] not in seen:seen.append(r['w'])
        if r['ch']!=last and r['ch'] is not None:last=r['ch'];print('hoofdstuk',last+1,round(time.time()-t0),flush=True)
        if r['ask']:print('vraag',r);await g.evaluate(f"zm.belief({turn})")
        if r['mode']=='end':print('EINDE',round(time.time()-t0));break
        await g.wait_for_timeout(5)
      print('laatste',r,'\nwachten:',seen,'404:',set(x.split('/')[-1] for x in bad))
      if r['mode']!='end':break
      await g.evaluate("zm.again(1)");await g.wait_for_timeout(500)
asyncio.run(main())
