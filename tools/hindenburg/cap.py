# the hard test: every body as capsules along its bones, all pairs, in many moments of the voyage. args: phase secs [phase secs ...]
from vy import *
import sys
JS="""(secs)=>{const h=__h,v=h.voy,C=v.crew,L=C.list,o=[];const T3=h.THREE,V=()=>new T3.Vector3();
 const S=[['hips','chest',.125],['chest','neck',.12],['neck','head',.075],['head','head',.098],['aL','fL',.05],['fL','hL',.038],['hL','gL',.03],['aR','fR',.05],['fR','hR',.038],['hR','gR',.03],['tL','kL',.07],['kL','nL',.045],['tR','kR',.07],['kR','nR',.045]];
 const sd=(p,q,r,s)=>{const d1=q.clone().sub(p),d2=s.clone().sub(r),w=p.clone().sub(r),a=d1.dot(d1),e=d2.dot(d2),f=d2.dot(w);let u,t;const c=d1.dot(w);if(a<1e-9&&e<1e-9)return p.distanceTo(r);if(a<1e-9){u=0;t=Math.min(1,Math.max(0,f/e))}else if(e<1e-9){t=0;u=Math.min(1,Math.max(0,-c/a))}else{const b=d1.dot(d2),D=a*e-b*b;u=D>1e-9?Math.min(1,Math.max(0,(b*f-c*e)/D)):0;t=(b*u+f)/e;if(t<0){t=0;u=Math.min(1,Math.max(0,-c/a))}else if(t>1){t=1;u=Math.min(1,Math.max(0,(b-c)/a))}}return p.clone().addScaledVector(d1,u).distanceTo(r.clone().addScaledVector(d2,t))};
 h.SET.crewFar=1e9;C.all=1;C.space.log||={};const N=B=>v.B[B];for(let i=0;i<secs*20;i++){h.tick(.05);if(i%10)continue;
  for(const a of L){a.cap=null}const cap=a=>a.cap||=S.map(([x,y,r])=>{const p=V().setFromMatrixPosition(a.f.bones[N(x)].matrixWorld),q=V().setFromMatrixPosition(a.f.bones[N(y)].matrixWorld);if(x=='head')q.y+=.06;return[p,q,r*a.f.h,x]});
  for(let a=0;a<L.length;a++)for(let b=a+1;b<L.length;b++){const A=L[a],B=L[b];if(A.hide||B.hide||A.p.distanceTo(B.p)>1.7)continue;let w=0,n='';for(const x of cap(A))for(const y of cap(B)){const g=x[2]+y[2]-sd(x[0],x[1],y[0],y[1]);if(g>w){w=g;n=x[3]+'/'+y[3]}}if(w>.012)o.push([A.id+'+'+B.id,+w.toFixed(3),n,A.way+(A.down?'*':'')+(A.climb?'^':'')+'/'+B.way+(B.down?'*':'')+(B.climb?'^':''),+v.t.toFixed(1),A.p.toArray().map(q=>+q.toFixed(1)).join(',')])}}
 const n=C.space.n;return{log:C.space.log,o,n:{...n},stuck:L.filter(a=>a.op&&a.op.k=='go'&&a.op.t>70).map(a=>a.id+' '+(a.op.t|0)+'s at '+a.p.toArray().map(q=>q.toFixed(1))+' to '+a.op.to.toArray().map(q=>q.toFixed(1))+' held '+(a.held?.id||'')+(a.retreat?' retreat':''))}}"""
if __name__=='__main__':
  with sync_playwright() as p:
    b,pg=start(p,300,200); pg.evaluate("(async()=>{const m=await import('./js/folk.js');__h.voy.B=m.B})()"); pg.wait_for_timeout(300); A=sys.argv[1:]
    for ph,secs in zip(A[::2],A[1::2]):
        pg.evaluate(f"__h.voy.jump({ph})"); pg.wait_for_timeout(250); tot={}; n=0; T=int(secs)
        for k in range(0,T,20):
            r=pg.evaluate(JS,20); pg.wait_for_timeout(5)
            for q in r['o']: e=tot.setdefault((q[0],q[2],q[3]),[0,0,q[4],q[5]]); e[0]+=1; e[1]=max(e[1],q[1])
        print('phase',ph,secs,'s: overlaps/look %.2f'%(sum(e[0] for e in tot.values())/(T*2)),'deep(>5cm) %.2f'%(sum(e[0] for e in tot.values() if e[1]>.05)/(T*2)),r['n'])
        for k,e in sorted(tot.items(),key=lambda q:-q[1][1]*q[1][0])[:14]: print('   ',*k,'x',e[0],'max',e[1],'t',e[2],'at',e[3])
        print('   back:',sorted(r['log'].items(),key=lambda q:-q[1])[:25]); print('   stuck:','; '.join(r['stuck']),flush=True)
    b.close()
