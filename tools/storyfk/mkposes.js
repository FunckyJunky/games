const fs=require('fs'),g=process.argv[2];const s=fs.readFileSync('/tmp/'+g+'.js','utf8');
const i=s.indexOf('const Z=o=>'),L=s.slice(i);const zl=L.split('\n')[0];
const pi=s.indexOf('const POSE={');let d=0,j=pi+11;do{if(s[j]=='{')d++;if(s[j]=='}')d--;j++}while(d);const P=eval('(()=>{'+zl+';'+s.slice(pi,j)+';return POSE})()');
const grab=n=>{const k=s.indexOf('const '+n+'={');let d=0,j=k+('const '+n+'=').length;do{if(s[j]=='{')d++;if(s[j]=='}')d--;j++}while(d);return eval('('+s.slice(k+('const '+n+'=').length,j)+')')};
const FI=grab('FI'),ALI=grab('ALI'),fem=/clara|olimpia|mother|guestw|girl|maid|child/;const f=v=>{v=+(+v).toFixed(3);return (Number.isInteger(v)?v:v+'f')},A=a=>'{'+a.map(f).join(',')+'}';
let o='/* made by mkposes.js: poses and people */\ntypedef struct{float h,r,c[3],n[3],L[4],R[4],l[3],k[3];}Pose;\nstatic const struct{const char*n;Pose p;}POSES[]={\n';
const N=['stand',...Object.keys(P).filter(x=>x!='stand')];for(const n of N){const p=P[n];o+=`{"${n}",{${f(p.h)},${f(p.r)},${A(p.c)},${A(p.n)},${A(p.L)},${A(p.R)},${A(p.l)},${A(p.k)}}},\n`}
o+='};\ntypedef struct{const char*n;float h,hs,iris,brow;int old,st;const char*v;int fem;float gold;}Who;\nstatic const Who WHO[]={\n';
for(const n in FI){const w=FI[n];o+=`{"${n}",${f(w.h||1)},${f(w.hs||1)},${f(w.iris??.2)},${f(w.brow||0)},${w.old||0},${w.st||0},"${w.v||''}",${fem.test(n)?1:0},${f(w.gold||0)}},\n`}
o+='};\nstatic const char*const ALI[][2]={'+(Object.entries(ALI).map(([a,b])=>`{"${a}","${b}"}`).join(',')||'{"-","-"}')+'};\n#define NALI (int)(sizeof ALI/sizeof ALI[0])\n';
fs.writeFileSync(g+'/poses.h',o);console.log(g,N.length,Object.keys(FI));
