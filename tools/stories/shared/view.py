# contact sheets: every picture of a chapter, in the middle of its time
import sys,asyncio,http.server,threading,io,json
from playwright.async_api import async_playwright
from PIL import Image,ImageDraw
class H(http.server.SimpleHTTPRequestHandler):
    def __init__(s,*a,**k):super().__init__(*a,directory='/home/claude/st/'+__import__('os').environ['G']+'/dist',**k)
    def log_message(s,*a):pass
s=http.server.ThreadingHTTPServer(('127.0.0.1',0),H);P=s.server_port;threading.Thread(target=s.serve_forever,daemon=True).start()
W,HH=int(__import__('os').environ.get('W',300)),int(__import__('os').environ.get('H',216))
async def main():
  async with async_playwright() as p:
    b=await p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist'])
    g=await b.new_page(viewport={'width':W,'height':HH},device_scale_factor=1)
    g.on('pageerror',lambda e:print('ERR',e.stack[:600]));g.on('console',lambda m:print('C',m.text[:600]) if m.type=='error' and '404' not in m.text else 0)
    await g.add_init_script('window.TEST=1;window.KEEP=1;window.FAST=1e-9')
    await g.goto(f'http://127.0.0.1:{P}/index.html');await g.wait_for_function('window.zm&&zm.get().ready',timeout=60000)
    await g.add_style_tag(content='#stage,#h,main{display:none!important}')
    for a in sys.argv[1:]:
      ch,_,rng=a.partition(':');ch=int(ch)-1
      await g.evaluate("""async ch=>{await zm.chapter(ch);zm.L=[];zm.BOOK().ch[ch].segs.forEach((S,s)=>S.ev.forEach((e,i)=>{if(['cam','on','trk'].includes(e[1][0]))zm.L.push([s,e[0],e[2],i])}))}""",ch)
      L=await g.evaluate('zm.L');r=range(len(L))
      if rng:x,y=rng.split('-');r=range(int(x),min(int(y)+1,len(L)))
      ims=[]
      for n in r:
        cp=await g.evaluate("""async([ch,n])=>{const[s,t,d,i]=zm.L[n];await zm.chapter(ch,s,t+.02);const B=zm.BK();B.title=null;B.dark=B.darkT;document.body.dataset.m='play';zm.playMode();B.wait=null;for(let k=0;k<4;k++)zm.step(.04);B.cam&&(B.cam.t=d*.6);
          // let people who are walking get on their way
          for(let k=0;k<(d>4?24:10);k++)zm.sim(.06);zm.step(.03);zm.step(.001);return document.getElementById('cap').textContent}""",[ch,n])
        q=await g.screenshot(type='jpeg',quality=80);im=Image.open(io.BytesIO(q)).convert('RGB');d=ImageDraw.Draw(im);d.rectangle((0,0,24,11),fill=(0,0,0));d.text((2,0),str(n),fill=(255,220,90));d.rectangle((0,HH-12,W,HH),fill=(0,0,0));d.text((2,HH-12),cp[:60],fill=(235,235,225));ims.append(im)
      c=6 if W>HH else 9;R=(len(ims)+c-1)//c;S=Image.new('RGB',(c*W,R*HH));[S.paste(m,((i%c)*W,(i//c)*HH)) for i,m in enumerate(ims)];S.save(f'/home/claude/st/{__import__("os").environ["G"]}/v{ch+1}.jpg',quality=85);print('blad',ch+1,len(ims))
asyncio.run(main())
