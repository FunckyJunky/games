// made by the setup step: the drawn logos of the story games
export const sand=(()=>{// ==== THE LOGO. Two shapes: a crescent (moon and eyelid) and a disc (iris) with an hourglass for a pupil. Letters are single strokes.
// drawLogo(ctx, cx, cy, u, phase, seconds, {name:'en'|'nl', look:[x,y], word:true}) - u = half the width of the eye
const LOGO_T={intro:4.4,idle:12,outro:3.6},BONE_='#efe8d6',AMB_='#e8b441';
const lz=t=>{t=t<0?0:t>1?1:t;return t*t*(3-2*t)},lc=(v,a=0,b=1)=>v<a?a:v>b?b:v,lh=i=>{const v=Math.sin(i*127.1+311.7)*43758.5453;return v-Math.floor(v)};
// an arc through (-1,0) and (1,0) with height b (negative is up)
function sag(c,b,back){if(Math.abs(b)<.004){c.lineTo(back?-1:1,0);return}const R=(1+b*b)/(2*Math.abs(b)),y=b<0?b+R:b-R,a=Math.atan2(-y,1),A=Math.atan2(-y,-1);if(b<0)back?c.arc(0,y,R,a,A,true):c.arc(0,y,R,A,a,false);else back?c.arc(0,y,R,a,A,false):c.arc(0,y,R,A,a,true)}
function crescent(c,b1,b2){c.beginPath();c.moveTo(-1,0);sag(c,b1,false);sag(c,b2,true);c.closePath();c.fill()}
const RI=.4;
// open 1..0; sand 0..1 = how much has run; turn = angle of the glass
function mark(c,x,y,u,o={}){const op=lc(o.open??1,-.05,1.1),k=1-op,b1=-.98+k*1.30,b2=-.52+k*1.16;c.save();c.translate(x,y);c.rotate(o.rot||0);c.scale(u,u);
 if(op>.03&&o.disc!==0){c.save();c.beginPath();c.moveTo(-1,0);sag(c,b2,false);c.lineTo(1.2,3);c.lineTo(-1.2,3);c.closePath();c.clip();c.translate((o.look?o.look[0]:0)*.16,-.02+(o.look?o.look[1]:0)*.1);c.scale(RI*(o.disc??1),RI*(o.disc??1));c.rotate(o.turn||0);c.fillStyle=o.amb||AMB_;c.beginPath();c.arc(0,0,1,0,7);c.fill();if(!o.hole)glass(c,o.sand||0,o.amb||AMB_,o.dark||'#050505');c.restore()}
 c.fillStyle=o.bone||BONE_;crescent(c,b1,b2);c.restore()}
function glass(c,s,amb,dark){const w=.5,h=.64,n=.045;c.fillStyle=dark;c.beginPath();c.moveTo(-w,-h);c.lineTo(w,-h);c.lineTo(n,0);c.lineTo(w,h);c.lineTo(-w,h);c.lineTo(-n,0);c.closePath();c.fill();
 if(s==null)return;c.save();c.clip();c.fillStyle=BONE_;const f=1-s;if(f>.01){const y=-h*Math.sqrt(f)*.86;c.beginPath();c.moveTo(-1,y);c.quadraticCurveTo(0,y+.1*Math.min(1,s*6),1,y);c.lineTo(1,0);c.lineTo(-1,0);c.fill();c.fillRect(-.03,-.02,.06,h)}if(s>.01){const y=h-h*.72*Math.sqrt(s);c.beginPath();c.moveTo(-1,h+.02);c.lineTo(-w*1.1,h+.02);c.quadraticCurveTo(0,2*y-h,w*1.1,h+.02);c.fill()}c.restore()}
// ---- letters: height 1, drawn from the middle of the name outwards
const LET={T:[.74,[[0,0],[.74,0]],[[.37,0],[.37,1]]],H:[.72,[[0,0],[0,1]],[[0,.5],[.72,.5]],[[.72,0],[.72,1]]],E:[.56,[[.56,0],[0,0],[0,1],[.56,1]],[[0,.5],[.48,.5]]],A:[.86,[[0,1],[.43,0],[.86,1]]],N:[.72,[[0,1],[0,0],[.72,1],[.72,0]]],Z:[.68,[[0,0],[.68,0],[0,1],[.68,1]]],M:[.92,[[0,1],[0,0],[.46,.72],[.92,0],[.92,1]]],
 D:[.74,[[0,0],...Array.from({length:49},(_,i)=>[.24+.5*Math.sin(i/48*3.14159),.5-.5*Math.cos(i/48*3.14159)]),[0,1],[0,0],[.12,0]]],
 S:[.6,Array.from({length:81},(_,i)=>{const q=i/80;if(q<.5){const a=-.55-q*2*3.9;return[.3+.29*Math.cos(a),.255+.255*Math.sin(a)]}const a=-1.5708+(q-.5)*2*3.9;return[.3+.3*Math.cos(a),.755+.245*Math.sin(a)]})]};
const NAMES={en:'THE SAND.MAN',nl:'DE.ZANDMAN'},WM={};
function word(n){if(WM[n])return WM[n];const gap=.36,P=[];let x=0,dot=0;for(const q of NAMES[n]){if(q==' '){x+=.42;continue}if(q=='.'){dot=x+.06;x+=.12+gap;continue}const L=LET[q];for(const s of L.slice(1))P.push(s.map(([a,b])=>[a+x,b]));x+=L[0]+gap}const w=x-gap;for(const s of P){for(const p of s)p[0]-=w/2;let l=0;s.len=s.slice(1).reduce((a,p,i)=>a+Math.hypot(p[0]-s[i][0],p[1]-s[i][1]),0);s.mid=s.reduce((a,p)=>a+p[0],0)/s.length}
 const pts=[];let i=0;for(const s of P)for(let k=0;k+1<s.length;k++){const a=s[k],b=s[k+1],d=Math.hypot(b[0]-a[0],b[1]-a[1]);for(let t=0;t<d;t+=.022)for(let j=0;j<2;j++){i++;pts.push([a[0]+(b[0]-a[0])*t/d+(lh(i)-.5)*.09,a[1]+(b[1]-a[1])*t/d+(lh(i+9e3)-.5)*.09,lh(i+4e3)])}}
 return WM[n]={P,w,dot:dot-w/2,pts}}
// sc = height of the letters; draw 0..1 writes them, blow > 0 turns them to sand
function wordmark(c,x,y,sc,n,draw,blow=0,fall=0){const W=word(n);c.save();c.translate(x,y);c.scale(sc,sc);c.strokeStyle=BONE_;c.lineWidth=.105;c.lineJoin='miter';c.miterLimit=3;const half=W.w/2,X0=-half-.4,front=blow>0?X0+blow*(W.w+1.6):-1e9;
 if(!fall&&draw>0){c.save();if(blow>0){c.beginPath();c.rect(front,-1,W.w*3,4);c.clip()}for(const s of W.P){const st=Math.abs(s.mid-W.dot)/(half+Math.abs(W.dot))*.62,f=lz((draw-st)/.38);if(f<=0)continue;c.setLineDash([s.len*f+.0001,s.len*2]);c.beginPath();s.forEach((p,i)=>c[i?'lineTo':'moveTo'](p[0],p[1]));c.stroke()}c.restore()}
 const g=Math.max(.026,1/sc);if(blow>0||fall>0){c.fillStyle=BONE_;for(const[a,b,r]of W.pts){let q=blow>0?(front-a-r*.5)*.75:fall*1.7-r*.5-(1-b)*.35;if(blow>0&&a>front)continue;if(q<=0){c.globalAlpha=1;c.fillRect(a,b,g,g);continue}if(q>1)continue;c.globalAlpha=(1-q)*(1-q*.4);if(blow>0)c.fillRect(a+q*(1.1+r*2.6),b-q*q*(.2+r*1.1)+Math.sin(q*7+r*20)*.12*q,g,g);else c.fillRect(a+(r-.5)*q*.5,b+q*q*(5+r*3),g,g)}c.globalAlpha=1}
 c.restore();return W}
function drawLogo(c,cx,cy,u,ph,s,o={}){const n=o.name||'en',W=word(n),sc=o.sc||u*.5,wy=cy+u*1.28,dx=cx+W.dot*sc,dy=wy+sc*.5,dr=sc*.1;
 const grain=(x,y,a=1)=>{if(o.dot===false)return;c.globalAlpha=a;c.fillStyle=AMB_;c.beginPath();c.arc(x,y,dr,0,7);c.fill();c.globalAlpha=1};
 if(ph=='intro'){// a moon hangs in the dark; it turns on its back and becomes the lid of an eye
  const r=lz((s-.5)/1.15),op=s<1.7?1-lz((s-1.42)/.28):lz((s-1.7)/.36),jt=Math.sin(lc((s-1.9)/.8)*9.4)*.06*(1-lc((s-1.9)/.8)),rise=(1-r)*.12;c.globalAlpha=lc(s/.12);
  mark(c,cx,cy-u*rise,u*(1+.1*(1-lz(s/1.7))),{rot:(1-r)*1.02,open:op,disc:s<1.7?0:1+jt,sand:0,look:[0,0]});c.globalAlpha=1;
  const f=lc((s-2.1)/.55),y0=cy+u*RI*.9;if(f>0){const q=f*f,b=s>2.65?Math.abs(Math.sin(lc((s-2.65)/.32)*3.1416))*sc*.35*(1-lc((s-2.65)/.32)):0;const x=cx+(dx-cx)*lz(f);for(let i=1;i<6&&f<1;i++)grain(x-(dx-cx)*.02*i,y0+(dy-y0)*Math.max(0,q-i*.05),.35-i*.06);grain(x,y0+(dy-y0)*q-b)}
  if(o.word!==false)wordmark(c,cx,wy,sc,n,lc((s-2.65)/1.5))}
 else if(ph=='idle'){// the sand runs for ten seconds, then the glass turns over; it looks about and blinks
  const q=s%12,turn=lz((q-10.6)/1.1)*3.1416,sand=lc(q/10.4),bl=t=>{const d=(q-t)/.17;return d>0&&d<2?Math.sin(d*1.5708)**.6:0},B=Math.max(bl(3.1),bl(7.6),bl(7.95));const k=(a,b)=>lz((q-a)/.22)-lz((q-b)/.22),L=o.look||[-(k(3.3,5.4))*.95+k(5.4,7.7)*.9,k(5.4,7.7)*.25];
  mark(c,cx,cy+Math.sin(s*6.2832/6)*u*.012,u,{open:1-B,sand,turn,look:L});grain(dx,dy,.8+.2*Math.cos(s*6.2832/3));if(o.word!==false)wordmark(c,cx,wy,sc,n,1)}
 else{// the name blows away, the lid closes, and only a thin moon is left, which goes out
  const cl=lz((s-1.0)/.55),r=lz((s-1.6)/1.0),go=lz((s-2.7)/.75);if(o.word!==false&&s<2.4)wordmark(c,cx,wy,sc,n,1,Math.max(.0001,s/1.5));if(s<.9)grain(dx+Math.pow(lc((s-.5)/.4),2)*u*1.2,dy-Math.pow(lc((s-.5)/.4),2)*u*.3,1-lc((s-.55)/.35));
  if(s<1.6)mark(c,cx,cy,u,{open:1-cl,sand:.6,look:[0,cl*.4]});else{// closed eye turns into a waning moon
   c.save();c.translate(cx,cy+u*.32*(1-r)-u*.05*r);c.rotate(-r*2.12);c.scale(u*(1-.18*r),u*(1-.18*r));c.fillStyle=BONE_;c.globalAlpha=1-go*.4;crescent(c,.32+.6*r,mixL(.64,.92+.0-.38*(1-go),r));c.restore();c.globalAlpha=1}}
 return{x:cx,y:cy-u*.02,r:u*RI}}
const mixL=(a,b,t)=>a+(b-a)*t;
function logoSVG(n,word_=true,bg){const W=word(n),K=100,sc=.5*K,f=v=>(v*K).toFixed(2),arc=(b,sw)=>{const R=f((1+b*b)/(2*Math.abs(b)));return`A${R} ${R} 0 0 ${sw} `},w=W.w*.25+.3,L=W.P.map(s=>'M'+s.map(q=>(q[0]*sc).toFixed(2)+' '+(1.28*K+q[1]*sc).toFixed(2)).join('L')).join(''),h=RI*.64,g=RI*.5,m=RI*.045,vb=(word_?[-w,-1.25,2*w,3.3]:[-1.3,-1.25,2.6,1.9]).map(f);
 return`<svg xmlns="http://www.w3.org/2000/svg" viewBox="${vb.join(' ')}">${bg?`<rect x="${vb[0]}" y="${vb[1]}" width="${vb[2]}" height="${vb[3]}" fill="${bg}"/>`:''}<path fill="${AMB_}" fill-rule="evenodd" d="M${f(-RI)} -2a${f(RI)} ${f(RI)} 0 1 0 ${f(2*RI)} 0a${f(RI)} ${f(RI)} 0 1 0 ${f(-2*RI)} 0zM${f(-g)} ${f(-h-.02)}H${f(g)}L${f(m)} -2L${f(g)} ${f(h-.02)}H${f(-g)}L${f(-m)} -2z"/><path fill="${BONE_}" d="M-100 0${arc(-.98,1)}100 0${arc(-.52,0)}-100 0z"/>${word_?`<path fill="none" stroke="${BONE_}" stroke-width="${.105*sc}" stroke-miterlimit="3" d="${L}"/><circle cx="${(W.dot*sc).toFixed(2)}" cy="153" r="5" fill="${AMB_}"/>`:''}</svg>`}

return drawLogo})();
export const sig=(()=>{const rnd=i=>{const v=Math.sin(i*127.1+311.7)*43758.5453;return v-Math.floor(v)},mix=(a,b,t)=>a+(b-a)*t,clamp=(v,a,b)=>v<a?a:v>b?b:v,ease=t=>t*t*(3-2*t);// ==== single stroke letters
const BONE_='#efe8d6',AMB_='#e23424',LOGO_T=4.4;const lz=t=>{t=t<0?0:t>1?1:t;return t*t*(3-2*t)},lc=(v,a=0,b=1)=>v<a?a:v>b?b:v,lh=rnd;
const arcP=(cx,cy,rx,ry,a,b,n=28)=>Array.from({length:n+1},(_,i)=>{const t=a+(b-a)*i/n;return[cx+rx*Math.cos(t),cy+ry*Math.sin(t)]}),PI2=Math.PI/2;
const LET={T:[.74,[[0,0],[.74,0]],[[.37,0],[.37,1]]],H:[.72,[[0,0],[0,1]],[[0,.5],[.72,.5]],[[.72,0],[.72,1]]],E:[.56,[[.56,0],[0,0],[0,1],[.56,1]],[[0,.5],[.48,.5]]],A:[.86,[[0,1],[.43,0],[.86,1]]],N:[.72,[[0,1],[0,0],[.72,1],[.72,0]]],M:[.92,[[0,1],[0,0],[.46,.72],[.92,0],[.92,1]]],I:[.02,[[.01,0],[.01,1]]],L:[.54,[[0,0],[0,1],[.54,1]]],
 S:[.6,Array.from({length:81},(_,i)=>{const q=i/80;if(q<.5){const a=-.55-q*2*3.9;return[.3+.29*Math.cos(a),.255+.255*Math.sin(a)]}const a=-1.5708+(q-.5)*2*3.9;return[.3+.3*Math.cos(a),.755+.245*Math.sin(a)]})],
 G:[.84,[...arcP(.46,.5,.46,.5,-.75,-Math.PI*2+.0,52),[.92,.5],[.5,.5]]],C:[.78,arcP(.46,.5,.46,.5,-.75,-Math.PI*2+.75,48)],P:[.6,[[0,1],[0,0],[.32,0],...arcP(.32,.28,.28,.28,-PI2,PI2,24),[0,.56]]],R:[.66,[[0,1],[0,0],[.32,0],...arcP(.32,.28,.28,.28,-PI2,PI2,24),[0,.56]],[[.3,.56],[.66,1]]],Y:[.8,[[0,0],[.4,.5],[.8,0]],[[.4,.5],[.4,1]]]};
const WM={};function word(n){if(WM[n])return WM[n];const g=.36,P=[];let x=0,dot=null;for(const q of n){if(q==' '){x+=.42;continue}if(q=='.'){dot=x+.06;x+=.12+g;continue}const L=LET[q];for(const s of L.slice(1))P.push(s.map(([a,b])=>[a+x,b]));x+=L[0]+g}const w=x-g;for(const s of P){for(const p of s)p[0]-=w/2;s.len=s.slice(1).reduce((a,p,i)=>a+Math.hypot(p[0]-s[i][0],p[1]-s[i][1]),0);s.mid=s.reduce((a,p)=>a+p[0],0)/s.length}return WM[n]={P,w,dot:dot==null?0:dot-w/2}}
function wordmark(c,x,y,sc,n,draw){const W=word(n),half=W.w/2;c.save();c.translate(x,y);c.scale(sc,sc);c.strokeStyle=BONE_;c.lineWidth=.105;c.lineJoin='miter';c.miterLimit=3;if(draw>0)for(const s of W.P){const st=Math.abs(s.mid-W.dot)/(half+Math.abs(W.dot))*.62,f=lz((draw-st)/.38);if(f<=0)continue;c.setLineDash([s.len*f+.0001,s.len*2]);c.beginPath();s.forEach((p,i)=>c[i?'lineTo':'moveTo'](p[0],p[1]));c.stroke()}c.restore();return W}
const wordSc=(u,n)=>Math.min(u*.5,u*5.95/word(n).w);
// ==== logo: a tunnel mouth, and in the dark of it one red lamp
const LN_='THE SIGNAL.MAN',DR=.235,logoDisc=L=>({x:L.x,y:L.y+.10*L.u,r:DR*L.u});
function drawLogo(c,cx,cy,u,ph,s,o={}){const D={x:cx,y:cy+.10*u},intro=ph==0,W=word(LN_),sc=wordSc(u,LN_),wy=cy+u*1.12;c.save();
 // the lamp comes up the line: far, small and shaking, then it stands still
 const k=intro?lz((s-.25)/2.1):1,r=DR*u*(intro?Math.exp(mix(Math.log(.05),0,k)):1),fl=intro?1:1-.10*Math.max(0,Math.sin(s*5.1)*Math.sin(s*3.3+1)*Math.sin(s*.9));
 if(o.disc!==0){const a=intro?lc(s/.3):1,g=c.createRadialGradient(D.x,D.y,r*.5,D.x,D.y,r*3.6);g.addColorStop(0,'rgba(226,52,36,'+.42*a*fl+')');g.addColorStop(1,'rgba(226,52,36,0)');c.save();if(!intro||s>2.2){c.beginPath();arch(c,cx,cy,u,.80);c.clip()}c.fillStyle=g;c.fillRect(D.x-r*4,D.y-r*4,r*8,r*8);c.restore();c.globalAlpha=a*fl;c.fillStyle='#e23424';c.beginPath();c.arc(D.x+(intro?(1-k)*Math.sin(s*31)*u*.006:0),D.y,r,0,7);c.fill();c.globalAlpha=1;
  // someone steps in front of the light, now and then
  if(!intro){const q=s%13,m=lc((q-8.2)/.9)*lc((10.6-q)/.7);if(m>0){const X=D.x+mix(-.62,.62,(q-8.2)/2.4)*u;c.save();c.beginPath();arch(c,cx,cy,u,.80);c.clip();c.fillStyle='#050404';c.globalAlpha=.94;c.beginPath();c.ellipse(X,D.y-.03*u,.062*u,.080*u,0,0,7);c.fill();c.beginPath();c.moveTo(X-.15*u,D.y+.8*u);c.lineTo(X-.125*u,D.y+.12*u);c.quadraticCurveTo(X,D.y+.0*u,X+.125*u,D.y+.12*u);c.lineTo(X+.15*u,D.y+.8*u);c.fill();c.restore()}}}
 // the ring of stones, laid one by one from both feet to the keystone
 const n=13,R0=.80,R1=.99,ay=cy+.18*u,dr=intro?lc((s-1.5)/1.35):1;for(let i=0;i<n;i++){const j=Math.min(i,n-1-i),f=lz((dr*1.35-j/6)/.35);if(f<=0)continue;const a=Math.PI+Math.PI*(i+.04)/n,b=Math.PI+Math.PI*(i+.96)/n,e=(1-f)*.16*u,key=i==6?.07:0;c.globalAlpha=f;c.fillStyle=BONE_;c.beginPath();c.arc(cx,ay,(R1+key)*u+e,a,b);c.arc(cx,ay,R0*u+e,b,a,true);c.closePath();c.fill()}
 for(const q of[-1,1])for(let i=0;i<3;i++){const f=lz((dr*1.35+.45-i*.15)/.35);if(intro&&s<1.4||f<=0)continue;c.globalAlpha=intro?f*lc((s-1.4)/.3):1;c.fillStyle=BONE_;c.fillRect(q<0?cx-R1*u:cx+R0*u,ay+(.02+.205*i)*u,(R1-R0)*u,.185*u)}c.globalAlpha=1;
 if(o.word!==false){wordmark(c,cx,wy,sc,LN_,intro?lc((s-2.65)/1.5):1);const a=intro?lc((s-3.0)/.4):1;c.globalAlpha=a*fl;c.fillStyle='#e23424';c.beginPath();c.arc(cx+W.dot*sc,wy+sc*.5,sc*.115,0,7);c.fill();c.globalAlpha=1}c.restore()}
function arch(c,cx,cy,u,r){const ay=cy+.18*u;c.moveTo(cx-r*u,ay+.63*u);c.lineTo(cx-r*u,ay);c.arc(cx,ay,r*u,Math.PI,2*Math.PI);c.lineTo(cx+r*u,ay+.63*u);c.closePath()}

return drawLogo})();
export const pri=(()=>{const rnd=i=>{const v=Math.sin(i*127.1+311.7)*43758.5453;return v-Math.floor(v)},mix=(a,b,t)=>a+(b-a)*t,clamp=(v,a,b)=>v<a?a:v>b?b:v,ease=t=>t*t*(3-2*t);// ==== single stroke letters
const BONE_='#efe8d6',AMB_='#e8b441',LOGO_T=4.4;const lz=t=>{t=t<0?0:t>1?1:t;return t*t*(3-2*t)},lc=(v,a=0,b=1)=>v<a?a:v>b?b:v,lh=rnd;
const arcP=(cx,cy,rx,ry,a,b,n=28)=>Array.from({length:n+1},(_,i)=>{const t=a+(b-a)*i/n;return[cx+rx*Math.cos(t),cy+ry*Math.sin(t)]}),PI2=Math.PI/2;
const LET={T:[.74,[[0,0],[.74,0]],[[.37,0],[.37,1]]],H:[.72,[[0,0],[0,1]],[[0,.5],[.72,.5]],[[.72,0],[.72,1]]],E:[.56,[[.56,0],[0,0],[0,1],[.56,1]],[[0,.5],[.48,.5]]],A:[.86,[[0,1],[.43,0],[.86,1]]],N:[.72,[[0,1],[0,0],[.72,1],[.72,0]]],M:[.92,[[0,1],[0,0],[.46,.72],[.92,0],[.92,1]]],I:[.02,[[.01,0],[.01,1]]],L:[.54,[[0,0],[0,1],[.54,1]]],
 S:[.6,Array.from({length:81},(_,i)=>{const q=i/80;if(q<.5){const a=-.55-q*2*3.9;return[.3+.29*Math.cos(a),.255+.255*Math.sin(a)]}const a=-1.5708+(q-.5)*2*3.9;return[.3+.3*Math.cos(a),.755+.245*Math.sin(a)]})],
 G:[.84,[...arcP(.46,.5,.46,.5,-.75,-Math.PI*2+.0,52),[.92,.5],[.5,.5]]],C:[.78,arcP(.46,.5,.46,.5,-.75,-Math.PI*2+.75,48)],P:[.6,[[0,1],[0,0],[.32,0],...arcP(.32,.28,.28,.28,-PI2,PI2,24),[0,.56]]],R:[.66,[[0,1],[0,0],[.32,0],...arcP(.32,.28,.28,.28,-PI2,PI2,24),[0,.56]],[[.3,.56],[.66,1]]],Y:[.8,[[0,0],[.4,.5],[.8,0]],[[.4,.5],[.4,1]]]};
const WM={};function word(n){if(WM[n])return WM[n];const g=.36,P=[];let x=0,dot=null;for(const q of n){if(q==' '){x+=.42;continue}if(q=='.'){dot=x+.06;x+=.12+g;continue}const L=LET[q];for(const s of L.slice(1))P.push(s.map(([a,b])=>[a+x,b]));x+=L[0]+g}const w=x-g;for(const s of P){for(const p of s)p[0]-=w/2;s.len=s.slice(1).reduce((a,p,i)=>a+Math.hypot(p[0]-s[i][0],p[1]-s[i][1]),0);s.mid=s.reduce((a,p)=>a+p[0],0)/s.length}return WM[n]={P,w,dot:dot==null?0:dot-w/2}}
function wordmark(c,x,y,sc,n,draw){const W=word(n),half=W.w/2;c.save();c.translate(x,y);c.scale(sc,sc);c.strokeStyle=BONE_;c.lineWidth=.105;c.lineJoin='miter';c.miterLimit=3;if(draw>0)for(const s of W.P){const st=Math.abs(s.mid-W.dot)/(half+Math.abs(W.dot))*.62,f=lz((draw-st)/.38);if(f<=0)continue;c.setLineDash([s.len*f+.0001,s.len*2]);c.beginPath();s.forEach((p,i)=>c[i?'lineTo':'moveTo'](p[0],p[1]));c.stroke()}c.restore();return W}
const wordSc=(u,n)=>Math.min(u*.5,u*5.95/word(n).w);
// ==== logo: a drop falls and becomes a disc of gold; a swallow comes to sit on it
const LN_='THE HAPPY.PRINCE',DR=.52,logoDisc=L=>({x:L.x,y:L.y+.20*L.u,r:DR*L.u});
// a swallow from two crescents and a fork; w -1..1 is the beat of the wings, f 1 = folded
function swallow(c,x,y,s,rot,w,f=0){c.save();c.translate(x,y);c.rotate(rot);c.scale(s,s);c.fillStyle=BONE_;
 if(f<.99){for(const q of[-1,1]){c.save();c.scale(q,1);c.globalAlpha*=1-f;c.beginPath();const t=-.62*w;c.moveTo(.02,-.10);c.quadraticCurveTo(.42,-.34+t*.55,1.12,-.02+t);c.quadraticCurveTo(.52,-.06+t*.6,.06,.20);c.closePath();c.fill();c.restore()}
  c.save();c.globalAlpha*=1-f;c.beginPath();c.moveTo(0,-.36);c.quadraticCurveTo(.13,-.26,.10,.0);c.quadraticCurveTo(.10,.28,.22,.86);c.quadraticCurveTo(.05,.52,0,.40);c.quadraticCurveTo(-.05,.52,-.22,.86);c.quadraticCurveTo(-.10,.28,-.10,.0);c.quadraticCurveTo(-.13,-.26,0,-.36);c.fill();c.restore()}
 if(f>.01){c.globalAlpha*=f;c.beginPath();c.moveTo(-.50,-.34);c.quadraticCurveTo(-.30,-.52,-.12,-.40);c.quadraticCurveTo(.10,-.32,.30,-.02);c.quadraticCurveTo(.62,.30,1.06,.52);c.quadraticCurveTo(.72,.48,.52,.38);c.quadraticCurveTo(.74,.60,.80,.70);c.quadraticCurveTo(.40,.52,.20,.36);c.quadraticCurveTo(-.12,.36,-.24,.08);c.quadraticCurveTo(-.32,-.06,-.32,-.22);c.closePath();c.fill()}
 c.restore()}
function drawLogo(c,cx,cy,u,ph,s,o={}){const D={x:cx,y:cy+.20*u,r:DR*u},intro=ph==0,W=word(LN_),sc=wordSc(u,LN_),wy=cy+u*1.12;c.save();
 const land=1.05;if(o.disc!==0){
  if(intro&&s<land){const q=lc((s-.15)/(land-.15)),y=mix(cy-2.6*u,D.y,q*q),r=.075*u;c.globalAlpha=lc(s/.2);c.fillStyle=AMB_;c.beginPath();c.moveTo(D.x,y-r*2.5);c.quadraticCurveTo(D.x+r*.35,y-r*1.1,D.x+r*.86,y-r*.4);c.arc(D.x,y,r,-.5,Math.PI+.5);c.quadraticCurveTo(D.x-r*.35,y-r*1.1,D.x,y-r*2.5);c.fill();c.globalAlpha=1}
  else{const t=intro?s-land:99,k=lz(t/.75),b=t<2?1+.10*Math.sin(t*11)*Math.exp(-t*3.2):1,r=D.r*Math.max(.12,k)*b;c.fillStyle=AMB_;c.beginPath();c.ellipse(D.x,D.y,r*(t<2?1+.07*Math.sin(t*13+1)*Math.exp(-t*3):1),r,0,0,7);c.fill();
   if(t<1.6){c.strokeStyle=AMB_;c.lineWidth=u*.012;for(const e of[0,.22]){const q=(t-e)/1.2;if(q>0&&q<1){c.globalAlpha=(1-q)*.8;c.beginPath();c.ellipse(D.x,D.y+D.r*.98,D.r*(.5+1.7*q),D.r*(.08+.24*q),0,0,7);c.stroke()}}c.globalAlpha=1}
   // a leaf of the gold comes loose, and turns as it falls
   if(!intro)for(const p of[3.2,9.4]){const q=((s%13)-p)/3.4;if(q>0&&q<1){const X=D.x+D.r*(p<5?-.72:.70)+Math.sin(q*9)*.10*u,Y=D.y+D.r*.55+q*q*1.6*u;c.save();c.globalAlpha=1-lc((q-.7)/.3);c.translate(X,Y);c.rotate(Math.sin(q*8)*.9);c.scale(1,Math.abs(Math.cos(q*13))*.85+.15);c.fillStyle='#f6cf72';c.fillRect(-.045*u,-.045*u,.09*u,.09*u);c.restore()}}}}
 // the swallow
 const sit={x:D.x+.06*u,y:D.y-D.r-.205*u},S=.36*u;let X=sit.x,Y=sit.y,R=0,F=1,w=0,a=1;
 if(intro){const q=lz((s-1.55)/1.5);if(s<1.55)a=0;const an=(1-q);X=sit.x+an*(2.9*u)*Math.cos(an*1.1)+(o.disc===0?0:0);Y=sit.y-an*1.05*u-Math.sin(q*3.14)*.35*u;R=-1.15*an-.15*Math.sin(q*3.14);w=Math.sin(s*24)*(.35+.65*q);F=lz((s-3.0)/.25)}
 else{const q=s%13;const up=lz((q-6.6)/.25)*(1-lz((q-8.0)/.3));F=1-up;w=Math.sin(s*26);Y=sit.y-up*.16*u;X=sit.x-Math.sin(lc((q-6.8)/1.2)*3.14)*.05*u}
 if(a){swallow(c,X,Y,S,R,w,F)}
 if(o.word!==false){wordmark(c,cx,wy,sc,LN_,intro?lc((s-2.65)/1.5):1);const b=intro?lc((s-3.0)/.4):1;c.globalAlpha=b;c.fillStyle=AMB_;c.beginPath();c.arc(cx+W.dot*sc,wy+sc*.5,sc*.115,0,7);c.fill();c.globalAlpha=1}c.restore()}

return drawLogo})();
