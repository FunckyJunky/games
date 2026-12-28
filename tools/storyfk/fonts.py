#!/usr/bin/env python3
# fonts.py: the two typefaces as small grey pictures, and the moving logo: data/fonts.bin, data/logo.bin
import os,struct,glob,io,base64,asyncio,sys
from fontTools.ttLib import TTFont
from PIL import Image,ImageFont,ImageDraw
Z='/home/claude/sandman/';GG=os.environ['G']
def ttf(p,o):f=TTFont(glob.glob(Z+p)[0]);f.flavor=None;f.save(o);return o
A=ttf('f1/package/files/*latin-400-normal.woff2','/tmp/vt.ttf');B=ttf('f2/package/files/*latin-400-normal.woff2','/tmp/fell.ttf')
CH=[chr(c) for c in range(32,127)]+list('éëïöü—“”')
out=struct.pack('<I',4)
for path,size in((A,16),(B,18),(B,27),(A,32)):
    F=ImageFont.truetype(path,size);asc,desc=F.getmetrics();G=b'';off=0;tab=b'';bits=b''
    for c in CH:
        if path==B and c=="'":c='’'
        x0,y0,x1,y1=F.getbbox(c);w,h=max(0,x1-x0),max(0,y1-y0);adv=round(F.getlength(c)*4)
        if w and h:
            im=Image.new('L',(w,h));d=ImageDraw.Draw(im);d.fontmode='1' if path==A else 'L';d.text((-x0,-y0),c,font=F,fill=255);q=im.tobytes()
            if path==B:q=bytes(min(255,int(v*1.25)) for v in q)
        else:q=b'';w=h=0
        tab+=struct.pack('<IHbbBB2x',len(bits),adv,x0,y0,w,h);bits+=q
    while len(bits)%4:bits+=b'\0'
    out+=struct.pack('<iiii',size,asc+desc,len(CH),len(bits))+tab+bits
open(GG+'/data/fonts.bin','wb').write(out);print('fonts',len(out))
async def logo():
  from playwright.async_api import async_playwright
  async with async_playwright() as p:
    b=await p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox']);g=await b.new_page();await g.set_content('<canvas id=c width=240 height=104></canvas>');js='const rnd=i=>{const v=Math.sin(i*127.1+311.7)*43758.5453;return v-Math.floor(v)},mix=(a,b,t)=>a+(b-a)*t,clamp=(v,a,b)=>v<a?a:v>b?b:v,ease=t=>t*t*(3-2*t);'+open('/home/claude/st/shared/letters.js').read()+open('/home/claude/st/%s/logo.js'%GG).read();js=js.replace('#e8b441',{'sig':'#e23424','pri':'#e8b441'}[GG]);await g.add_script_tag(content=js+";window.drawLogo=drawLogo")
    fr=[];L={'intro':4.4,'idle':13};P=[('intro',i/12) for i in range(int(L['intro']*12)+1)]+[('idle',i/8*1.0) for i in range(int(L['idle']*8))]
    for ph,t in P:
      u=await g.evaluate("([ph,t])=>{const e=document.getElementById('c'),c=e.getContext('2d');c.setTransform(1,0,0,1,0,0);c.fillStyle='#000';c.fillRect(0,0,240,104);drawLogo(c,120,42,37,ph==='intro'?0:1,t);return e.toDataURL()}",[ph,t]);fr.append(Image.open(io.BytesIO(base64.b64decode(u.split(',')[1]))).convert('RGB'))
    d=struct.pack('<iiii',240,104,int(L['intro']*12)+1,len(P))
    for im in fr:
      q=im.tobytes();n=bytearray()
      for i in range(0,len(q),6):
        v=0
        for k in(0,3):
          r,gr,bl=q[i+k:i+k+3];l=max(r,gr,bl);a=8 if l>24 and bl<r*.62 else 0;v|=(a|min(7,(l*7+100)//235))<<(4*(k//3))
        n.append(v)
      d+=bytes(n)
    open(GG+'/data/logo.bin','wb').write(d);print('logo',len(d),len(P));S=Image.new('RGB',(240*6,104*3));[S.paste(fr[i],((k%6)*240,(k//6)*104)) for k,i in enumerate([0,6,12,18,24,30,36,42,48,52,60,70,80,90,100,120,140,len(fr)-1]) if i<len(fr)];S.save('/tmp/logo.png')
asyncio.run(logo())
