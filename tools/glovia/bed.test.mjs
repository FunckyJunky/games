// when sleep mode begins (public/glovia/bed.js): node tools/glovia/bed.test.mjs
import '../../public/glovia/bed.js';import assert from 'assert';const B=globalThis.Bed;
for(const x of['Welterusten Glovia','ik ga slapen','Ik ga nu naar bed.','slaap lekker','goedenacht','good night','I\'m going to bed','Добраніч','я йду спати','trusten'])assert(B.night(x),x);
for(const x of['Ik ga nog niet slapen','heb je lekker geslapen','wat is slaapmodus?','ik kon gisteren niet slapen','goedemorgen','','ik ga straks naar bed'])assert(!B.night(x),x);
const sim=(b,from,sec,v,h,jit=.02)=>{let hit=0;for(let t=from;t<from+sec*1000;t+=50)if(b.feel(v[0]+Math.sin(t)*jit,v[1],v[2]+Math.cos(t)*jit,t,h))hit++;return hit};
{const b=new B();assert.equal(sim(b,1e6,5,[0,-7,-6],23),0);assert.equal(sim(b,1005000,2.5,[0,0,9.8],23),0,'not at once');assert.equal(sim(b,1007500,60,[0,0,9.8],23),1,'once');assert.equal(sim(b,2e6,5,[0,0,-9.8],23),0);assert.equal(sim(b,2005000,10,[0,0,9.8],23),1,'and again after it was picked up');}
{const b=new B();sim(b,1e6,3,[0,0,-9.8],13);assert.equal(sim(b,1003000,30,[0,0,9.8],13),0,'not at noon');}
{const b=new B();assert.equal(sim(b,1e6,30,[0,0,9.8],23),0,'it lay so from the beginning');}
{const b=new B();sim(b,1e6,3,[0,0,-9.8],23);assert.equal(sim(b,1003000,30,[0,0,9.8],23,2),0,'in a moving bag');}
{const b=new B(),q=6e4;sim(b,1e12,10,[0,0,-9.8],23);const m=b.moved;assert(!b.late(m+14*q,23));assert(b.late(m+15*q,23));assert(!b.late(m+15*q,15),'not in the afternoon');b.touch(m+15*q);assert(!b.late(m+20*q,23));assert(b.late(m+31*q,23));b.ask(m+31*q);assert(!b.late(m+99*q,23));b.answer(false,m+32*q);b.touch(m+40*q);assert(!b.late(m+90*q,1),'no is no for this night');assert(b.late(m+40*q+24*60*q,23),'the next night she may again');}
assert.equal(B.yes('Ja, doe maar'),true);assert.equal(B.yes('nee nog niet'),false);assert.equal(B.yes('hoe laat is het'),null);
// the night
{const N=globalThis.Night,t0=1e12,run=(n,from,sec,f)=>{const o=[];for(let t=from;t<from+sec*1000;t+=50){const r=f(n,t,(t-from)/1000);if(r)o.push(r)}return o},lie=(n,t)=>n.feel(Math.sin(t)*.02,0,-9.8+Math.cos(t*1.3)*.02,t);
let n=new N(t0);assert.deepEqual(run(n,t0,600,lie),[]);assert(n.still(t0+6e5)>9);
const turn=(n,t,s)=>n.feel(s<1.6?Math.sin(t*.02)*.5:0,s<1.6?Math.cos(t*.013)*.4:0,-9.8,t);assert.deepEqual(run(n,t0+6e5,6,turn),['turn']);let T=t0+61e4;const L=[];for(let i=0;i<3;i++){L.push(...run(n,T,6,turn));T+=1e5}assert.deepEqual(L,['turn','turn','woel'],L.join());
assert.deepEqual(run(n,T,3,(n,t,s)=>n.feel(-6*Math.min(1,s),0,-9.8+4*Math.min(1,s)+Math.sin(t)*.3,t)),['up']);assert.deepEqual(run(n,T+3000,8,lie),['down']);
n=new N(t0);const quiet=(n,t)=>n.hear(-62+Math.sin(t)*2,500,t);assert.deepEqual(run(n,t0,120,quiet),[]);assert.deepEqual(run(n,t0+12e4,4,(n,t,s)=>n.hear(s>1&&s<1.2?-12:-62,1500,t)),['bang']);
assert.deepEqual(run(n,t0+13e4,5,(n,t,s)=>n.hear((s>1&&s<1.3)||(s>1.7&&s<2)?-38+Math.min(0,(s%1)*0):-62,1700,t)),['cough']);
assert.deepEqual(run(n,t0+15e4,40,(n,t,s)=>n.hear(s%4<1.2?-44:-62,260,t)),['snore','snore']);
n=new N(t0);run(n,t0,60,quiet);assert.equal(run(n,t0+6e4,60,(n,t,s)=>n.hear(s%4<.2?-12:-62,1500,t)).length,2,'a party is no fright');n=new N(t0);run(n,t0,60,quiet);n.hers(t0+6e4,5000);assert.deepEqual(run(n,t0+6e4,5,(n,t)=>n.hear(-20,900,t)),[],'her own voice is not his');
n=new N(t0);assert.deepEqual(run(n,t0,300,(n,t)=>n.hear(-45+3*Math.sin(t/7e3),400,t)),[],'a fan or the rain');
assert(n.may('cough',t0));assert(!n.may('snore',t0+2e4));assert(n.may('snore',t0+6e4));assert(!n.may('cough',t0+3e5));assert(n.may('cough',t0+5e5));}
console.log('bed: all good');
