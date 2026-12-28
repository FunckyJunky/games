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
