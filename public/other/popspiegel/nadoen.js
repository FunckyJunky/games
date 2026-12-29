// Zet lichaamspunten uit het beeld om naar draaiingen van de botten.
import * as T from 'three';
const V=(x,y,z)=>new T.Vector3(x,y,z), Q=()=>new T.Quaternion(), clamp=(x,a,b)=>Math.min(b,Math.max(a,x));
const zacht=(x,a,b)=>{const t=clamp((x-a)/(b-a),0,1);return t*t*(3-2*t)};
// basis met y langs de richting, x zo dicht mogelijk bij het scharnier
function basis(y,x){y=y.clone().normalize();x=x.clone().addScaledVector(y,-x.dot(y));if(x.lengthSq()<1e-8)x.set(y.y,y.z,y.x).cross(y);x.normalize();const z=x.clone().cross(y);return Q().setFromRotationMatrix(new T.Matrix4().makeBasis(x,y,z))}
const verschil=(y0,x0,y1,x1)=>basis(y1,x1).multiply(basis(y0,x0).invert());

const VINGERS=['duim','wijsvinger','middelvinger','ringvinger','pink'];

export class Pop{
  constructor(scene){this.s=scene;this.b={};
    scene.traverse(o=>{if(o.isBone||/^(heupen|buik|borst|nek|hoofd|(schouder|sleutelbeen|bovenarm|elleboog|onderarm|hand|bovenbeen|knie|onderbeen|voet|(duim|wijsvinger|middelvinger|ringvinger|pink)[123])[._]?[RL])$/.test(o.name))this.b[o.name.replace(/[._]/g,'')]=o});
    for(const n of'RL')if(!this.b['schouder'+n])this.b['schouder'+n]=this.b['sleutelbeen'+n];
    const mis=['heupen','buik','borst','nek','hoofd','bovenarmR','onderarmR','bovenbeenR','onderbeenR','voetR','bovenarmL','onderarmL','bovenbeenL','onderbeenL','voetL','handR','handL'].filter(n=>!this.b[n]);
    if(mis.length)throw new Error('Dit bestand mist botten: '+mis.join(', '));
    this.rust()}
  rust(){this.s.updateMatrixWorld(true);this.q0={};this.p0={};this.l0={};
    for(const n in this.b){this.q0[n]=this.b[n].getWorldQuaternion(Q());this.p0[n]=this.b[n].getWorldPosition(V());this.l0[n]={q:this.b[n].quaternion.clone(),p:this.b[n].position.clone()}}
    this.vloer=Math.min(this.p0.voetR.y,this.p0.voetL.y);this.d={};this.schuif=0;this.maatHanden()}
  naarRust(){for(const n in this.b){this.b[n].quaternion.copy(this.l0[n].q);this.b[n].position.copy(this.l0[n].p)}}
  zet(n,D){ // D = draaiing in de wereld ten opzichte van rust
    const b=this.b[n];if(!b)return;b.parent.updateWorldMatrix(true,false);
    b.quaternion.copy(b.parent.getWorldQuaternion(Q()).invert().multiply(D).multiply(this.q0[n]));b.updateMatrixWorld(true);this.d[n]=D}
  /** p: 33 punten {x,y,z,v} in meters; spiegel: links van de mens = rechts van de pop */
  doe(p,spiegel,midden,dt,handen){
    const m=i=>V(spiegel?-p[i].x:p[i].x,-p[i].y,-p[i].z), v=(...i)=>Math.min(...i.map(k=>p[k].v)), p0=this.p0;
    // R/L van de pop -> nummers van de mens
    const k=n=>{const l=(n==='L')!==spiegel;return l?{s:11,e:13,w:15,wijs:19,pink:17,h:23,k:25,a:27,hiel:29,teen:31,oor:7}:{s:12,e:14,w:16,wijs:20,pink:18,h:24,k:26,a:28,hiel:30,teen:32,oor:8}}, R=k('R'),L=k('L');
    // heupbreedte van de mens omrekenen naar die van de pop, anders kruisen haar benen
    const hz=m(23).add(m(24)).multiplyScalar(.5),lang=(a,b,c)=>a.distanceTo(b)+b.distanceTo(c);
    const popW=p0.bovenbeenR.distanceTo(p0.bovenbeenL)/lang(p0.bovenbeenR,p0.onderbeenR,p0.voetR),mensW=m(23).distanceTo(m(24))/Math.max(.3,(lang(m(23),m(25),m(27))+lang(m(24),m(26),m(28)))/2);
    const smal=clamp(popW/Math.max(mensW,.05),.5,1.3),heup=i=>m(i).sub(hz).multiplyScalar(smal).add(hz);
    const X=V(1,0,0),Y=V(0,1,0),I=Q();
    const sm=m(11).add(m(12)).multiplyScalar(.5),hm=m(23).add(m(24)).multiplyScalar(.5),op=sm.clone().sub(hm);
    const heupX=m(L.h).sub(m(R.h)),schX=m(L.s).sub(m(R.s));
    const benen=zacht(v(23,24),.4,.7);
    let H=basis(op.clone().lerp(Y.clone().multiplyScalar(op.length()),.45),heupX);H=I.clone().slerp(H,benen);
    let B=basis(op,schX);
    this.zet('heupen',H);this.zet('buik',H.clone().slerp(B,.5));this.zet('borst',B);
    // hoofd: oren en neus
    const oren=m(L.oor).sub(m(R.oor)),voor=m(0).sub(m(7).add(m(8)).multiplyScalar(.5));
    let K=basis(voor.clone().cross(oren),oren);K.multiply(Q().setFromAxisAngle(X,-.30));K=B.clone().slerp(K,zacht(v(0),.4,.8));
    const hoek=B.angleTo(K);if(hoek>1.2)K=B.clone().slerp(K,1.2/hoek);
    this.zet('nek',B.clone().slerp(K,.4));this.zet('hoofd',K);
    for(const n of'RL'){const c=n==='R'?R:L;
      this.lid(n,['bovenarm','elleboog','onderarm','hand'],m(c.s),m(c.e),m(c.w),V(-1,0,0),B,v(c.s,c.e,c.w),true);
      // hand: richting en stand van de handpalm
      const D=this.d['onderarm'+n],hr=m(c.wijs).add(m(c.pink)).multiplyScalar(.5).sub(m(c.w)),br=m(c.wijs).sub(m(c.pink));
      const h0=p0['hand'+n].clone().sub(p0['onderarm'+n]);let E=verschil(h0,V(0,0,1),hr,br);const a=D.angleTo(E);if(a>1.1)E=D.clone().slerp(E,1.1/a);
      const mens=(n==='L')!==spiegel?'L':'R',hd=handen?.[mens];
      if(hd&&this.vh[n])this.vingers(n,hd,spiegel,D);
      else{this.zet('hand'+n,D.clone().slerp(E,.75*zacht(v(c.wijs,c.pink),.5,.85)));this.vingersRust(n)}
      this.lid(n,['bovenbeen','knie','onderbeen','voet'],heup(c.h),m(c.k),m(c.a),X,H,v(c.h,c.k,c.a),false);
      const S=this.d['onderbeen'+n],t=m(c.teen).sub(m(c.hiel));let F=basis(Y,V(t.z,0,-t.x));// plat, tenen vooruit
      const stand=Q().setFromUnitVectors(V(0,0,1),t.clone().normalize());F.copy(stand);const u=S.angleTo(F);if(u>.9)F=S.clone().slerp(F,.9/u);
      this.zet('voet'+n,S.clone().slerp(F,.8*zacht(v(c.teen,c.hiel),.5,.85)))}
    // laagste voet op de vloer, en opzij meelopen
    const h=this.b.heupen;h.position.copy(this.l0.heupen.p);h.updateMatrixWorld(true);
    const y=Math.min(...['R','L'].map(n=>this.b['voet'+n].getWorldPosition(V()).y));
    this.schuif+=(clamp((midden-.5)*(spiegel?-1.6:1.6),-.7,.7)-this.schuif)*Math.min(1,dt*8);
    const w=h.getWorldPosition(V());w.y+=this.vloer-y;w.x+=this.schuif;h.position.copy(h.parent.worldToLocal(w));h.updateMatrixWorld(true)}
  // --- vingers: 21 punten per hand (0 pols, dan per vinger 4 punten van knokkel naar top)
  maatHanden(){this.vh={};for(const n of'RL'){if(!this.b['pink3'+n])continue;const g=x=>this.p0[x+n];
      const op=g('middelvinger1').clone().sub(g('hand')),opzij=g('wijsvinger1').clone().sub(g('pink1')),r={palm:basis(op,opzij),v:{}};
      for(const v of VINGERS){const a=g(v+1).clone(),b=g(v+2).clone(),c=g(v+3).clone(),d1=b.clone().sub(a).normalize(),d2=c.clone().sub(b).normalize();
        // naar de handpalm toe buigen; de duim buigt voor de palm langs
        const naar=v==='duim'?opzij.clone().negate():V(n==='R'?1:-1,0,0),as=d1.clone().cross(naar).normalize();r.v[v]={d1,as,h1:Math.max(0,Math.atan2(d1.clone().cross(d2).dot(as),d1.dot(d2)))}}
      this.vh[n]=r}}
  vingersRust(n){if(!this.vh[n])return;for(const v of VINGERS)for(const i of[1,2,3]){const b=this.b[v+i+n];b.quaternion.slerp(this.l0[v+i+n].q,.15)}this.b['hand'+n].updateMatrixWorld(true)}
  vingers(n,h,spiegel,D){const r=this.vh[n],m=i=>V((spiegel?-1:1)*h[i*3],-h[i*3+1],-h[i*3+2]),pols=m(0);
    const op=m(9).sub(pols),opzij=m(5).sub(m(17)),P=basis(op,opzij);let E=P.clone().multiply(r.palm.clone().invert());
    // draaien om de onderarm verdelen over onderarm en pols
    const as=this.p0['hand'+n].clone().sub(this.p0['onderarm'+n]).normalize(),L=D.clone().invert().multiply(E);if(L.w<0)L.set(-L.x,-L.y,-L.z,-L.w);
    let t=2*Math.atan2(L.x*as.x+L.y*as.y+L.z*as.z,L.w);if(t>Math.PI)t-=2*Math.PI;if(t<-Math.PI)t+=2*Math.PI;t=clamp(t,-2.4,2.4);
    const draai=Q().setFromAxisAngle(as,t),knik=L.clone().multiply(draai.clone().invert()),kn=2*Math.acos(clamp(Math.abs(knik.w),0,1));if(kn>1.25)knik.slerp(Q(),1-1.25/kn);
    const O=D.clone().multiply(Q().setFromAxisAngle(as,t*.6));this.zet('onderarm'+n,O);E=D.clone().multiply(knik).multiply(draai);this.zet('hand'+n,E);
    VINGERS.forEach((v,k)=>{const j=1+k*4,q=r.v[v],a=m(j),b=m(j+1),c=m(j+2),e=m(j+3);
      const d1=b.clone().sub(a).normalize(),d2=c.clone().sub(b).normalize(),d3=e.clone().sub(c).normalize();
      // eerste kootje: richting ten opzichte van de handpalm
      const doel=d1.clone().applyQuaternion(P.clone().invert()).applyQuaternion(r.palm);let A=Q().setFromUnitVectors(q.d1,doel);const mx=v==='duim'?.9:1.75,w=2*Math.acos(clamp(A.w,-1,1));if(w>mx)A=Q().slerp(A,mx/w);if(v==='duim')A=Q().slerp(A,.8);
      const h1=clamp(Math.acos(clamp(d1.dot(d2),-1,1)),0,1.9),h2=clamp(Math.acos(clamp(d2.dot(d3),-1,1)),0,1.4);
      const F1=E.clone().multiply(A),F2=F1.clone().multiply(Q().setFromAxisAngle(q.as,(v==='duim'?.7:1)*(h1-q.h1))),F3=F2.clone().multiply(Q().setFromAxisAngle(q.as,(v==='duim'?.7:1)*(h2-.15)));
      this.zet(v+1+n,F1);this.zet(v+2+n,F2);this.zet(v+3+n,F3)})}
  lid(n,[a,b,c,e],A,E,W,h0,ouder,zicht,arm){
    const p0=this.p0,g=x=>p0[x+n],u=E.clone().sub(A).normalize(),f=W.clone().sub(E).normalize();
    const u0=(p0[b+n]?g(b):g(c)).clone().sub(g(a)),f0=g(e).clone().sub(g(c));
    const nrm=u.clone().cross(f),buig=nrm.length(),std=Q().setFromUnitVectors(u0.clone().normalize().applyQuaternion(ouder),u).multiply(ouder);
    const hs=h0.clone().applyQuaternion(std),hx=buig>1e-4?nrm.divideScalar(buig):hs.clone();
    if(hx.dot(hs)<-.2&&buig<.5)hx.copy(hs);
    const as=hs.lerp(hx,zacht(buig,.18,.5)).normalize();
    let U=verschil(u0,h0,u,as),F=verschil(f0,h0,f,as);const z=zacht(zicht,.35,.65);
    U=ouder.clone().slerp(U,z);F=ouder.clone().slerp(F,z);
    if(arm&&this.b['schouder'+n]){const s=Q().slerp(U.clone().multiply(ouder.clone().invert()),.12);this.zet('schouder'+n,s.multiply(ouder))}
    this.zet(a+n,U);if(this.b[b+n])this.zet(b+n,U.clone().slerp(F,.5));this.zet(c+n,F)}
}
// One-euro-filter: rustig bij stilstaan, snel bij beweging
export class Rustig{constructor(min=1.4,beta=1.1){this.min=min;this.beta=beta;this.x=null}
  doe(x,dt){if(!this.x){this.x=[...x];this.dx=x.map(()=>0);return this.x}
    const al=fc=>{const r=2*Math.PI*fc*dt;return r/(r+1)},ad=al(1);
    for(let i=0;i<x.length;i++){const d=(x[i]-this.x[i])/dt;this.dx[i]+=ad*(d-this.dx[i]);this.x[i]+=al(this.min+this.beta*Math.abs(this.dx[i]))*(x[i]-this.x[i])}return this.x}}
