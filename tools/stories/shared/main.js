// ==== the page: logo, silent film, logo with Play; then the story
let pt=0,di=-1,demoT=0,endT=0,going=false,FOCP=1;const COARSE=matchMedia('(pointer:coarse)').matches;
const put=(id,s)=>{const e=$(id);if(e.dataset.s!==s){e.dataset.s=s;e.textContent=s}};
const logoAt=()=>{const u=Math.min(VW*.86/5.95,VH*.17,130);return{x:VW/2,y:CH/2-u*.55,u}};
const LA=4.7,THRU=2,EYE=2.4,OPL=()=>LA+OPEN.reduce((a,s)=>a+s[3],0),canAct=()=>!!(BK&&(BK.wait&&['hold','tap','beat','fly'].includes(BK.wait.k)||BK.keep));
function gameFoc(){return LAND?Math.max(.9*IH,.46*IW):Math.max(.98*IW,.42*IH)}
function demo(i){if(di==i)return;di=i;demoT=0;const s=OPEN[i];mode='poster';chapter(s[0],s[1],s[2]).catch(e=>console.error(e));BK.demo=1}
function ui(){document.body.dataset.m=mode;document.documentElement.classList.add('lock');$('poster').hidden=mode!='poster';$('end').hidden=mode!='end';$('bMenu').hidden=$('bAct').hidden=mode!='play';if(mode!='play')$('bSub').hidden=true}
function contBtn(){const s=store.get('auto')||store.get('save');$('pl').textContent=s&&s.b&&(s.ch||s.t>8)?t_('cont'):'Play'}
async function playGame(){if(!ready||going||mode!='poster')return;going=true;const w=wake();try{vSetup();vEl.src=SIL;vEl.dataset.f='';vEl.play().catch(()=>{})}catch(e){}$('bPlay').classList.add('busy');await w;const s=store.get('auto')||store.get('save');stopBook();SD.on=SD.done=false;for(const k in key)key[k]=0;
 if(s&&s.b){mode='play';bookLoad(s)}else{BK=null;mode='play';chapter(0).catch(e=>console.error(e))}
 const B=BK;while((B.load||!B.pl)&&BK===B)await new Promise(r=>setTimeout(r,50));$('bPlay').classList.remove('busy');OV=0;took=true;morph=0;going=false;ui()}
const SIL='data:audio/wav;base64,UklGRiYAAABXQVZFZm10IBAAAAABAAEAQB8AAEAfAAABAAgAZGF0YQIAAACAgA==';
function openChapter(i){const o=BK;stopAll();music(null,.3);BK=newBK();BK.on=false;if(o){BK.sc=o.sc;BK.img=o.img}chapter(i).catch(e=>console.error(e))}
function setDream(v){dream=+v;if(BK){BK.sc=v?1:0;BK.img=v?.7:0}}
function quit(){calmOff();if(BK){store.set('auto',bookSnap());stopBook()}MENU=null;$('menu').hidden=true;hold=false;if(AC)AC.resume();stopAll();music(null,.8);SD.on=false;mode='poster';pt=OPL()+EYE;di=-1;demo(OPEN.length-1);contBtn();ui()}
function endGame(){quit()}
function again(d){const s=d;mode='play';BK=null;took=true;OV=0;morph=0;SD.on=SD.done=false;music(null,.8);chapter(0).then(()=>{setDream(s)});BK.sc=s?1:0;BK.img=s?.7:0;dream=s;ui()}
function fit(w,h){if(cv.width!=w||cv.height!=h){cv.width=w;cv.height=h}}
function step(dt){musicStep();if(!MENU)singStep(dt);T+=dt;const c=overlay(),O={};let lg=null,th=0;
 if(!ready){gl.bindFramebuffer(gl.FRAMEBUFFER,null);gl.clearColor(.02,.02,.02,1);gl.clear(gl.COLOR_BUFFER_BIT);pt=Math.min(pt+dt,LA-.02);c.save();c.setTransform(HS,0,0,HS,0,0);const L=logoAt();drawLogo(c,L.x,L.y,L.u,pt<LOGO_T?0:1,pt<LOGO_T?pt:pt-LOGO_T);c.restore();$('load').textContent=loaded<0?t_('fail'):pt>3.5?t_('loading')+'…':'';return}
 $('load').textContent='';let iris=null;const L0=logoAt(),D0=logoDisc(L0),far=Math.hypot(VW,CH)*.62;
 if(mode=='poster'){if(calm&&pt<OPL())pt=OPL()+EYE;pt+=dt;
  if(pt<LA){if(pt>LA-1.4||di<0)demo(0);O.black=1;lg=pt}
  else{let t=pt-LA,i=0;while(i<OPEN.length-1&&t>=OPEN[i][3]){t-=OPEN[i][3];i++}const last=pt>=OPL();if(last){i=OPEN.length-1;t=pt-LA-(OPL()-LA-OPEN[i][3])}if(di!=i&&!last)demo(i);
   if(BK&&!BK.load){if(last){const q=clamp((pt-OPL())/EYE,0,1),R=Math.exp(mix(Math.log(far),Math.log(D0.r*.985),ease(q)));iris=[mix(VW/2,D0.x,ease(q)),mix(CH/2,D0.y,ease(q)),R];O.dim=1-.0*q;th=R/D0.r;lg=pt-OPL()-EYE;if(q>=1){O.black=clamp(lg*1.4,0,1);iris=[D0.x,D0.y,D0.r]}}
    else{if(t<.35&&i)O.black=1-t/.35;if(OPEN[i][3]-t<.35&&i<OPEN.length-1)O.black=1-(OPEN[i][3]-t)/.35;if(!i&&t<THRU){const q=t/THRU,R=Math.exp(mix(Math.log(D0.r),Math.log(far),ease(q)));iris=[mix(D0.x,VW/2,ease(q)),mix(D0.y,CH/2,ease(q)),R];th=R/D0.r;O.black=Math.max(O.black||0,1-q*4)}}}
    else O.black=1}
  if(BK&&!BK.load&&pt<OPL()+EYE+2)bookUpdate(dt);const b=$('bPlay'),big=pt>OPL()+EYE*.55;b.classList.toggle('big',big);const tb=$('bTr');tb.hidden=!big;const wp=b.offsetWidth,wt=big?tb.offsetWidth:0,gp=12,x=big?VW/2-(wt+gp)/2:VW-58,y=big?L0.y+L0.u*1.78+Math.min(64,VH*.1):34;b.style.transform=`translate(${x|0}px,${y|0}px) translate(-50%,-50%) scale(${big?1:.84})`;b.classList.toggle('off',pt>OPL()&&!big);if(big)tb.style.transform=`translate(${VW/2+(wp+gp)/2|0}px,${y|0}px) translate(-50%,-50%)`}
 else if(mode=='play'){OV+=dt;if(!MENU)bookUpdate(dt);if(mode=='play'&&BK){O.black=BK.pl&&!BK.load?BK.dark:1;O.flash=Math.max(0,flash)*.9}if(OV<2){const q=OV/2,R=Math.exp(mix(Math.log(D0.r),Math.log(far),ease(q)));iris=[mix(D0.x,VW/2,ease(q)),mix(D0.y,CH/2,ease(q)),R];th=R/D0.r;O.black=Math.min(O.black,.35+.65*(1-Math.min(1,q*3)))}morph=clamp((OV-1.6)/1.2,0,1)}
 else{endT+=dt;O.black=1;lg=endT}
 if(iris){O.iris=[iris[0]/VW*IW,(1-iris[1]/CH)*IH,iris[2]/VW*IW,0];O.hg=1}
 fit(IW,IH);FOCP=gameFoc();render(IW,IH,FOCP,O);hc.style.opacity=1;c.save();c.setTransform(HS,0,0,HS,0,0);
 if(th&&th<9){const a=clamp(1.25-Math.log(th)*.9,0,1);c.save();c.globalAlpha=a;c.translate(iris[0],iris[1]);c.scale(th,th);c.translate(-D0.x,-D0.y);drawLogo(c,L0.x,L0.y,L0.u,1,.2,{disc:0,word:th<1.6});c.restore()}
 if(lg!=null&&lg>=0){const intro=mode!='poster'||pt<LA;drawLogo(c,L0.x,L0.y,L0.u,intro&&lg<LOGO_T?0:1,intro?(lg<LOGO_T?lg:lg-LOGO_T):lg,{disc:1})}c.restore();
 if(mode=='play'&&BK){bookRing(c);bookTitle(c);if(OV>2)drawSpot(c,FOCP);avail+=((canAct()?1:0)-avail)*Math.min(1,dt*6);sandTick(c,dt);words2(c,dt)}
 let s='',h='';if(mode=='play'&&!MENU){if(SET.sub)s=bookSub();h=bookHint()}put('cap',s);put('hint',h);const io=mode=='play'&&!MENU&&!SET.sub;if($('bSub').hidden==io)$('bSub').hidden=!io;$('hint').style.top=(s&&h?$('cap').offsetTop+$('cap').offsetHeight+8:LAND?22:62)+'px'}
let hold=false,slowN=0,slowT=0,loadSt=0;
function frame(n){const dt=Math.min(.06,(n-last)/1000||0);last=n;if(!document.hidden&&!hold&&!window.TRAILER&&!window.TEST){if(ready){slowT+=dt;if(++slowN==50){if(slowT/50>.03&&QF>170){QF=QF>250?230:165;PT_.forEach((a,i)=>PT_[i]=a.filter((_,k)=>k%4));SETS.clear();size()}slowN=slowT=0}}try{step(dt)}catch(e){console.error(e);window.ERR=e.stack}}requestAnimationFrame(frame)}
setInterval(()=>{if(mode=='play'&&BK&&!BK.load&&!BK.ask&&BK.on)store.set('auto',bookSnap())},8000);
$('bPlay').onclick=()=>playGame();$('bMenu').onclick=()=>openMenu();$('bcR').onclick=()=>belief(0);$('bcI').onclick=()=>belief(1);$('cR').onclick=()=>again(0);$('cI').onclick=()=>again(1);
document.addEventListener('visibilitychange',()=>{if(!MENU&&mode=='play')document.hidden?vPause():vGo();if(AC&&!MENU)document.hidden?AC.suspend():AC.resume()});
addEventListener('trailer',()=>{if(AC)window.TRAILER?AC.suspend():AC.resume()});
addEventListener('resize',size);size();
function setLang(l){lang=l;store.set('lang',l);document.documentElement.lang=l;document.querySelectorAll('[data-t]').forEach(e=>e.textContent=t_(e.dataset.t));contBtn()}setLang(store.get('lang')||((navigator.language||'').startsWith('nl')?'nl':'en'));ui();
(async()=>{try{await Promise.all([loadBook(),loadFigs(),document.fonts.load('16px VT323').catch(()=>{}),document.fonts.load('20px "IM Fell English"').catch(()=>{})]);await Promise.all([...new Set(OPEN.map(s=>s[0]))].flatMap(c=>BOOK.ch[c].places).map(getPlace));ready=true}catch(e){loaded=-1;console.error(e)}})();
window.zm={sim(d){T+=d;bookUpdate(d);world()},step,chapter,openChapter,belief,run,BOOK:()=>BOOK,BK:()=>BK,cam,key,hit,SET,get:()=>({mode,ready,pt,OV,menu:MENU}),pt:v=>pt=v,OPL,EYE,playGame,again,store,playMode(){mode='play';OV=99;morph=1;took=true;ui()},snd:()=>({mus:mus&&mus.n,sing:!!(mus&&mus.sing),ac:AC&&AC.state})};
requestAnimationFrame(frame);
