# plays a role by itself: srv.py id seconds [from] [lazy]    walks with the keys along the yellow line, presses E, answers, steers
from vy import *
import time
BOT="""()=>{const h=__h,v=h.voy,S=v.serve,K=h.keys,me=h.me,W=window.BT={n:0,log:[],stuck:0,lx:0,lz:0,mode:'play',last:'',ans:0,cap:0};
window.botStep=(dt)=>{for(const k of ['KeyW','KeyA','KeyD','KeyS','ShiftLeft'])K[k]=false;if(!S.on||W.mode=='idle')return;const a=S.a;if(W.cool>0)W.cool-=dt;
 const nm=a.op?(a.op.k+':'+(a.op.id||'')+':'+(a.op.way||'')):'-';if(nm!=W.last){W.last=nm;W.log.push(v.hour.toFixed(2)+' '+(a.duty||'')+' '+(a.team?.n||(a.meet?'M':''))+' '+nm)}
 if(S.ask){if((W.ans+=dt)>1){W.ans=0;const Q=S.ask;let n=1;if(/dials/.test(Q.q)){const m=/Engine (\\d)/.exec(Q.q)[1],e=h.ST.eng[[0,1,0,3,2][+m]],t=`oil ${e.oilP.toFixed(1)}, water ${Math.round(e.water)}`;n=1+Math.max(0,Q.o.findIndex(q=>q.includes(t)))}if(/listened/.test(Q.q))n=Q.c.hiss?2:1;if(/smoke/.test(Q.q))n=/to the right of/.test(Q.q)?1:2;if(/board says/.test(Q.q))n=/heavy/.test(Q.q)&&+/(\\d+) kilo/.exec(Q.q)[1]>200?1:/light/.test(Q.q)&&+/(\\d+) kilo/.exec(Q.q)[1]>200?2:3;W.log.push('ASK '+Q.q.slice(0,60)+' -> '+n);S.digit(n)}return}
 if(S.hand){const H=S.hand,d=H.dev||0;if(H.k=='helm'){const t=-d*1.6-(v.yaw||0)*8;K[t>H.w+.6?'KeyD':t<H.w-.6?'KeyA':'x']=true}else{const t=-d*.03-v.vs*.3;K[t>H.w+.1?'KeyW':t<H.w-.1?'KeyS':'x']=true}return}
 if(S.held)return;if(h.climb){K.KeyW=true;return}const c=a.op;if(!c)return;
 if((c.k=='way'&&c.id&&c.here&&!c.on&&c.s<1e6||c.k=='sit'&&!a.down&&Math.hypot(c.q.stand.x-me.p.x,c.q.stand.z-me.p.z)<1.4&&Math.abs(c.q.stand.y-me.p.y)<.9||c.k=='lie')&&!(W.cool>0)){W.cool=.5;h.act();return}
 if(c.on||c.k=='way'&&(c.here||!c.id))return;const R=S.pts;if(!R||!S.goal)return;const g=S.goal;if(S.lad!=null&&h.link.L&&h.links.indexOf(h.link.L[0])==S.lad&&!(W.cool>0)){W.cool=.5;h.take();return}
 const F=(p)=>Math.hypot(p.x-me.p.x,p.z-me.p.z);let i=1;const lad=R.findIndex(e=>e.lad!=null);while(i<R.length-1&&i!=lad-1&&i+1!=lad&&F(R[i].p)<(W.stuck>1?.34:.16))i++;let q=R[i].p;if(lad>0&&i>=lad-1&&F(R[lad-1].p)<.5){const l=h.links[R[lad].lad].l;if(l)q={x:l[0],z:l[1]}}
 const y=Math.atan2(q.z-me.p.z,q.x-me.p.x);me.yaw=y;const d=F(q);if(d>.12)K.KeyW=true;if(S.len>8&&d>1.8)K.ShiftLeft=true;
 W.stuck+=dt;if(Math.hypot(me.p.x-W.lx,me.p.z-W.lz)>.5||Math.abs(me.p.y-(W.ly||0))>.5){W.stuck=0;W.lx=me.p.x;W.lz=me.p.z;W.ly=me.p.y}if(W.stuck>5){W.stuck=0;W.nst=(W.nst||0)+1;{const p=me.p;for(let z=-.45;z<=.46;z+=.1){let q='';for(let x=-.6;x<.61;x+=.1){const f=h.floorAt(p.x+x,p.z+z,p.y);q+=Math.abs(x)<.05&&Math.abs(z)<.06?'@':Number.isNaN(f)?'?':h.hits(p.x+x,p.z+z,f)?'#':'.'}W.log.push('      '+q)}W.log.push('   near '+v.crew.list.filter(b=>!b.you&&b.p.distanceTo(p)<1.5).map(b=>[b.id,b.way,b.op?.k]).join('; '));if(v.phase!=13)h.rescue()}W.log.push('STUCK '+me.p.toArray().map(e=>e.toFixed(1))+' to '+(c.id||c.k)+' '+[g.x,g.y,g.z].map(e=>e.toFixed(1))+' lad '+S.lad+' pts '+R.slice(0,4).map(e=>e.p.toArray().map(k=>k.toFixed(1)).join('/')+(e.lad!=null?'L'+e.lad:'')))}}}"""
RUN="async n=>{const h=__h;for(let i=0;i<n;i++){botStep(.05);h.tick(.05);for(let q=0;q<6;q++)await null}const v=h.voy,S=v.serve,L=BT.log.splice(0),D=S.rec?S.rec.log.map(e=>e.t):[];return {L,el:v.el,hr:v.hour,t:v.t,ph:v.phase,rec:S.rec&&{...S.rec,log:0},D,sag:+S.sag.toFixed(0),late:+(v.late||0).toFixed(2),y:+v.pose.y.toFixed(0),w:S.woes?.map(w=>[w.s,w.st,w.by]),task:document.querySelector('#srv section')?.innerText.replace(/\\n+/g,' | ').slice(0,420),v:S.v&&[S.v.b.id,S.v.st],p:h.me.p.toArray().map(e=>+e.toFixed(1)),nst:BT.nst||0}}"
def begin(p,role,frm='way',w=960,h=600):
    b,pg=open_page(p,w,h); pg.evaluate("window.addEventListener('unhandledrejection',e=>console.error('REJ '+(e.reason?.stack||e.reason).slice(0,500)))"); pg.evaluate(f"__h.voyage(null,{{id:'{role}',from:'{frm}'}})"); pg.wait_for_timeout(300); pg.evaluate(BOT); return b,pg
def go(pg,sec,n=200,show=True,stop=None):
    t=0; r=None; seen=0
    while t<sec:
        r=pg.evaluate(RUN,n); t+=n*.05; pg.wait_for_timeout(2)
        if show:
            for l in r['L']: print('   ',l[:230],flush=True)
            for d in r['D'][seen:]: print('  **',d[:230],flush=True)
            seen=len(r['D'])
        if stop and stop(r): break
    return r
def pic(pg,name): pg.evaluate("__h.relight();for(const l of __h.pool)if(l.userData.l)l.intensity=l.userData.l.i*1.36;__h.sunFocus();__h.draw()"); pg.screenshot(path=f's/{name}.jpg',type='jpeg',quality=86)
if __name__=='__main__':
    role=sys.argv[1]; sec=float(sys.argv[2]); frm=sys.argv[3] if len(sys.argv)>3 else 'way'; lazy=len(sys.argv)>4
    with sync_playwright() as p:
        b,pg=begin(p,role,frm); print('start',{k:v for k,v in pg.evaluate(RUN,2).items() if k!='D'})
        if lazy: pg.evaluate("BT.mode='idle'")
        pg.evaluate("(()=>{const S=__h.voy.serve,l=new Set;const t=()=>{const v=S.v,k=v?v.b.id+' '+v.st+' '+v.k:'';if(k!=BT.vk){BT.vk=k;BT.log.push('VISIT '+__h.voy.hour.toFixed(2)+' '+(k||'over'))}for(const q of __h.voy.lines){if(!l.has(q)&&(q.a==(v&&v.b)||S.v&&q.a==S.v.b||/watch|place|quick|chief|somewhere|lonely|else/.test(q.text)&&q.a!=S.a)){l.add(q);BT.log.push('SAID '+q.l.who+': '+q.text)}}};const f=window.botStep;window.botStep=d=>{t();f(d)}})()")
        r=go(pg,sec); r.pop('L'); r.pop('D'); print(json.dumps(r,ensure_ascii=False)); pic(pg,'srv_'+role); b.close()
