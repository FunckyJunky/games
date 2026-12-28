// ==== logo: a tunnel mouth, and in the dark of it one red lamp
const LN_='THE SIGNAL.MAN',DR=.235,logoDisc=L=>({x:L.x,y:L.y+.10*L.u,r:DR*L.u});
function drawLogo(c,cx,cy,u,ph,s,o={}){const D={x:cx,y:cy+.10*u},intro=ph==0,W=word(LN_),sc=wordSc(u,LN_),wy=cy+u*1.12;c.save();
 // the lamp comes up the line: far, small and shaking, then it stands still
 const k=intro?lz((s-.25)/2.1):1,r=DR*u*(intro?Math.exp(mix(Math.log(.05),0,k)):1),fl=intro?1:1-.10*Math.max(0,Math.sin(s*5.1)*Math.sin(s*3.3+1)*Math.sin(s*.9));
 if(o.disc!==0){const a=intro?lc(s/.3):1,g=c.createRadialGradient(D.x,D.y,r*.5,D.x,D.y,r*3.6);g.addColorStop(0,'rgba(226,52,36,'+.42*a*fl+')');g.addColorStop(1,'rgba(226,52,36,0)');c.save();if(!intro||s>2.2){c.beginPath();arch(c,cx,cy,u,.80);c.clip()}c.fillStyle=g;c.fillRect(D.x-r*4,D.y-r*4,r*8,r*8);c.restore();c.globalAlpha=a*fl;c.fillStyle='#e8b441';c.beginPath();c.arc(D.x+(intro?(1-k)*Math.sin(s*31)*u*.006:0),D.y,r,0,7);c.fill();c.globalAlpha=1;
  // someone steps in front of the light, now and then
  if(!intro){const q=s%13,m=lc((q-8.2)/.9)*lc((10.6-q)/.7);if(m>0){const X=D.x+mix(-.62,.62,(q-8.2)/2.4)*u;c.save();c.beginPath();arch(c,cx,cy,u,.80);c.clip();c.fillStyle='#050404';c.globalAlpha=.94;c.beginPath();c.ellipse(X,D.y-.03*u,.062*u,.080*u,0,0,7);c.fill();c.beginPath();c.moveTo(X-.15*u,D.y+.8*u);c.lineTo(X-.125*u,D.y+.12*u);c.quadraticCurveTo(X,D.y+.0*u,X+.125*u,D.y+.12*u);c.lineTo(X+.15*u,D.y+.8*u);c.fill();c.restore()}}}
 // the ring of stones, laid one by one from both feet to the keystone
 const n=13,R0=.80,R1=.99,ay=cy+.18*u,dr=intro?lc((s-1.5)/1.35):1;for(let i=0;i<n;i++){const j=Math.min(i,n-1-i),f=lz((dr*1.35-j/6)/.35);if(f<=0)continue;const a=Math.PI+Math.PI*(i+.04)/n,b=Math.PI+Math.PI*(i+.96)/n,e=(1-f)*.16*u,key=i==6?.07:0;c.globalAlpha=f;c.fillStyle=BONE_;c.beginPath();c.arc(cx,ay,(R1+key)*u+e,a,b);c.arc(cx,ay,R0*u+e,b,a,true);c.closePath();c.fill()}
 for(const q of[-1,1])for(let i=0;i<3;i++){const f=lz((dr*1.35+.45-i*.15)/.35);if(intro&&s<1.4||f<=0)continue;c.globalAlpha=intro?f*lc((s-1.4)/.3):1;c.fillStyle=BONE_;c.fillRect(q<0?cx-R1*u:cx+R0*u,ay+(.02+.205*i)*u,(R1-R0)*u,.185*u)}c.globalAlpha=1;
 if(o.word!==false){wordmark(c,cx,wy,sc,LN_,intro?lc((s-2.65)/1.5):1);const a=intro?lc((s-3.0)/.4):1;c.globalAlpha=a*fl;c.fillStyle='#e8b441';c.beginPath();c.arc(cx+W.dot*sc,wy+sc*.5,sc*.115,0,7);c.fill();c.globalAlpha=1}c.restore()}
function arch(c,cx,cy,u,r){const ay=cy+.18*u;c.moveTo(cx-r*u,ay+.63*u);c.lineTo(cx-r*u,ay);c.arc(cx,ay,r*u,Math.PI,2*Math.PI);c.lineTo(cx+r*u,ay+.63*u);c.closePath()}
