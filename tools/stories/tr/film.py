# film.py <g> stills t,t,... | film from to out.mp4   (24 pictures a second, 640x268 world, shown three times as large in 1920x1080)
import sys,asyncio,http.server,threading,io,json,base64,subprocess,importlib.util
from playwright.async_api import async_playwright
from PIL import Image,ImageDraw
g=sys.argv[1];sp=importlib.util.spec_from_file_location('e',f'/home/claude/st/tr/{g}/edit.py');E=importlib.util.module_from_spec(sp);sp.loader.exec_module(E)
class H(http.server.SimpleHTTPRequestHandler):
    def __init__(s,*a,**k):super().__init__(*a,directory=f'/home/claude/st/{g}/dist',**k)
    def log_message(s,*a):pass
s=http.server.ThreadingHTTPServer(('127.0.0.1',0),H);P=s.server_port;threading.Thread(target=s.serve_forever,daemon=True).start()
W,Hh=640,268;FPS=24
JS=r"""()=>{const S=document.createElement('canvas');S.width=1920;S.height=1080;const c=S.getContext('2d');c.imageSmoothingEnabled=false;
const ov=n=>arcP(.46,.5,.46,.5,-Math.PI/2,Math.PI*1.5,56);Object.assign(LET,{O:[.92,ov()],Q:[.92,ov(),[[.6,.72],[.92,1.04]]],U:[.72,[[0,0],[0,.64],...arcP(.36,.64,.36,.36,Math.PI,0,24),[.72,0]]],W:[1.12,[[0,0],[.28,1],[.56,.2],[.84,1],[1.12,0]]],K:[.66,[[0,0],[0,1]],[[.64,0],[0,.58]],[[.2,.42],[.66,1]]],V:[.84,[[0,0],[.42,1],[.84,0]]],F:[.54,[[.54,0],[0,0],[0,1]],[[0,.5],[.46,.5]]]});window.TR={cap(txt){if(!txt)return;c.font='italic 42px "IM Fell English",serif';c.font='42px "IM Fell English",serif';c.textAlign='center';c.textBaseline='middle';c.fillStyle='rgba(239,232,214,.92)';c.fillText(txt,960,1012)},
 async shot(ch,seg,at,cm,d,dream){window.FAST=0;await chapter(ch,seg,at);BK.demo=1;BK.title=null;BK.wait=null;BK.dark=BK.darkT=0;BK.ei=1e9;BK.nd=d;mode='play';BK.sc=dream?2:-1;BK.img=dream?.7:0;im=0;for(const x of cm)run(x);BK.dark=BK.darkT;if(BK.cam){BK.cam.t=0;BK.cam.d=d*1.02}},
 go(dt){T+=dt;im=dream=BK.img>.5?1:0;BK.imo=im;BK.t=0;BK.wait=null;BK.idle=99;bookUpdate(dt)},
 pic(o){fit(%d,%d);const O={black:o.k||0,flash:o.f||0};render(%d,%d,%d*(o.z||.80),O);c.fillStyle='#050405';c.fillRect(0,0,1920,1080);c.filter=BK.img>.5?'contrast(1.45) brightness(.86)':'none';c.drawImage(cv,0,138,1920,804);c.filter='none';TR.cap(o.cap);return S.toDataURL('image/jpeg',.94)},
 logo(ph,s,o){c.fillStyle='#050405';c.fillRect(0,0,1920,1080);c.globalAlpha=o.a??1;c.save();drawLogo(c,960,o.end?360:400,200,ph,s,{disc:1});c.restore();c.globalAlpha=(o.a??1);if(o.end){c.globalAlpha*=o.end;c.textAlign='center';c.textBaseline='middle';c.fillStyle='#efe8d6';c.font='46px "IM Fell English",serif';c.fillText(o.l1,960,796);c.fillStyle='#a79f8c';c.font='36px "IM Fell English",serif';c.fillText(o.l2,960,866)}c.globalAlpha=1;TR.cap(o.cap);return S.toDataURL('image/jpeg',.94)},
 card(t,q,amb){c.fillStyle='#050405';c.fillRect(0,0,1920,1080);c.save();const W=word(t),sc=Math.min(120,1500/W.w*1);wordmark(c,960,540-sc*.5,sc*(1+.03*q),t,1);c.restore();return S.toDataURL('image/jpeg',.94)},
 black(cap){c.fillStyle='#050405';c.fillRect(0,0,1920,1080);TR.cap(cap);return S.toDataURL('image/jpeg',.94)}}}"""%(W,Hh,W,Hh,W)
def cap_at(t):
    for a,b,x in E.CAPS:
        if a<=t<b:return x
    return ''
async def main():
  async with async_playwright() as p:
    b=await p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist'])
    q=await b.new_page(viewport={'width':960,'height':540},device_scale_factor=1)
    q.on('pageerror',lambda e:print('ERR',e.stack[:500]));q.on('console',lambda m:print('C',m.text[:300]) if m.type=='error' and '404' not in m.text else 0)
    await q.add_init_script('window.TEST=1;window.KEEP=1');await q.goto(f'http://127.0.0.1:{P}/index.html');await q.wait_for_function('window.zm&&zm.get().ready',timeout=90000)
    await q.evaluate(JS);cur=None;pos=0
    async def frame(t):
        nonlocal cur,pos
        i=max(k for k,x in enumerate(E.X) if x[0]<=t+1e-6);x=E.X[i];end=E.X[i+1][0] if i+1<len(E.X) else E.DUR;k=x[1];loc=t-x[0]
        if k=='black':return await q.evaluate('a=>TR.black(a)',cap_at(t))
        if k=='card':return await q.evaluate('a=>TR.card(...a)',[x[2],loc/(end-x[0])])
        if k=='logo':
            o=dict(x[2]);u=loc-E.LOGO;end_=max(0,min(1,(u-.3)/1.2));fade=min(1,max(0,(E.DUR-t)/1.2));return await q.evaluate('a=>TR.logo(...a)',[0 if u<0 else 1,loc if u<0 else u,dict(a=fade,end=0,cap=cap_at(t)) if end_<=0 else dict(a=fade,end=end_,l1=o['l1'],l2=o['l2'])])
        o=x[6] if len(x)>6 else {}
        if cur!=i:
            cm=[z.split() for z in x[5].split(';') if z.strip()];await q.evaluate('a=>TR.shot(...a)',[x[2],x[3],x[4],cm,end-x[0],o.get('dream')]);cur=i;pos=0
            for _ in range(o.get('warm',6)):await q.evaluate('TR.go(1/24)')
            await q.evaluate('()=>{if(BK.cam)BK.cam.t=0;BK.cam&&bookUpdate(0);for(let i=0;i<9;i++)TR.pic({})}')
        while pos<loc+1/48:
            await q.evaluate('TR.go(1/24)');pos+=1/24
        kk=max(0,1-loc/o['in']) if o.get('in') else 0
        if o.get('out'):kk=max(kk,1-(end-t)/o['out'])
        fl=max(0,.85-loc*7) if o.get('flash') else 0
        return await q.evaluate('a=>TR.pic(a)',dict(k=max(0,min(1,kk)),f=fl,z=o.get('z',.80),cap=cap_at(t)))
    im=lambda u:base64.b64decode(u.split(',')[1])
    if sys.argv[2]=='stills':
        L=[float(v) for v in sys.argv[3].split(',')] if len(sys.argv)>3 else [ (x[0]+(E.X[i+1][0] if i+1<len(E.X) else E.DUR))/2 for i,x in enumerate(E.X)]
        I=[]
        for t in L:
            m=Image.open(io.BytesIO(im(await frame(t)))).convert('RGB').resize((480,270),Image.LANCZOS);ImageDraw.Draw(m).text((4,4),'%.2f'%t,fill=(255,255,0));I.append(m)
        R=(len(I)+3)//4;S=Image.new('RGB',(1920,R*270));[S.paste(m,(i%4*480,i//4*270)) for i,m in enumerate(I)];S.save(f'/home/claude/st/tr/{g}/stills.jpg',quality=88);print(len(I))
    else:
        a,z=int(sys.argv[3]),int(sys.argv[4]);o=sys.argv[5];f=subprocess.Popen(['ffmpeg','-v','error','-y','-f','image2pipe','-c:v','mjpeg','-framerate','24','-i','-','-c:v','libx264','-preset','veryfast','-crf','20','-pix_fmt','yuv420p',o+'.part.mp4'],stdin=subprocess.PIPE)
        for n in range(a,z):f.stdin.write(im(await frame(n/24)))
        f.stdin.close();f.wait();import os;os.rename(o+'.part.mp4',o);print('klaar',a,z)
asyncio.run(main())
