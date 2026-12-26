// suits.js: outfits that are painted on her own body as tight cloth, in up to three colours. The skirt outfit is real cloth (skirt.js); these switch it off.
// Every point of her body knows where it lies in the model (vP), so an edge is a clean line whatever the triangles do.
import * as T from 'three';
export const SUITS = { hero: 1, swim: 2 };
// where things are on each body: collar, glove, boot, belt, emblem, the upper edge of a swimsuit on her chest, the leg line, and where the toes begin
const Y = { grace: { collar: 1.468, glove: 1.1, boot: .4, belt: 1.09, sign: 1.322, leg: .962, toe: -.012, arm: .125 }, doll: { collar: 1.452, glove: 1.02, boot: .37, belt: 1.06, sign: 1.29, leg: .925, toe: .02, arm: .135 } };
export function createSuits(kind, M) {
  const U = { sF: { value: 0 }, sA: { value: new T.Color() }, sB: { value: new T.Color() }, sC: { value: new T.Color() }, sS: { value: new T.Color(M.head.color) } }, y = Y[kind], f = n => `(${n.toFixed(4)})`;
  const GL = `uniform float sF;uniform vec3 sA,sB,sC,sS;varying vec3 vP;
float sl(float d){float w=fwidth(d);return smoothstep(-w,w,d);}
vec3 suit(vec3 own,float cloth,float limb){vec3 p=vP;float x=abs(p.x);if(sF<.5)return own;
 float arm=${kind == 'grace' ? `max(limb*step(1.05,p.y),step(${f(y.arm)},x)*step(.7,p.y)*step(p.y,1.05))` : 'step(.104+(1.38-p.y)*.1,x)*step(.7,p.y)*step(p.y,1.42)'},fr=step(0.,p.z);
 if(sF<1.5){vec3 c=sA;float w=.056+.03*smoothstep(1.16,1.36,p.y)+.05*(1.-smoothstep(1.,1.13,p.y));
  if(arm<.5&&p.y>${f(y.leg - .11)})c=mix(c,sB,sl(x-w));
  if(arm<.5&&p.y<=1.02&&p.y>${f(y.boot)})c=mix(c,sB,sl(x-.106+.03*(1.-smoothstep(.6,1.02,p.y))));
  if(arm<.5){c=mix(c,sC,sl(.0105-abs(p.y-${f(y.belt)}+.012*(1.-smoothstep(0.,.05,x))*fr)));vec2 q=vec2(x,abs(p.y-${f(y.sign)}))/vec2(.03,.04);c=mix(c,sC,sl(1.-pow(q.x+1e-4,.62)-pow(q.y+1e-4,.62))*fr);}
  if(arm>.5){float g=p.y-${f(y.glove)}-.012*sin(p.z*60.);c=mix(c,sB,sl(-g));c=mix(c,sC,sl(.0045-abs(g)));}
  float b=p.y-${f(y.boot)}-.35*max(0.,p.z+.01);if(p.y<.6){c=mix(c,sB,sl(-b));c=mix(c,sC,sl(.0055-abs(b)));c=mix(c,sS,sl(p.z-${f(y.toe)}+.25*(x-.04))*sl(.045-p.y));}
  float k=p.y-${f(y.collar)}+.012*smoothstep(0.,.03,p.z);c=mix(c,sC,sl(k+.007));return mix(c,sS,sl(k));}
 vec3 c=sS;if(arm>.5)return c;float up=${kind == 'grace' ? 'mix(1.25-p.y,1.,cloth)' : '1.35-p.y+.05*smoothstep(.03,.09,x)'},lo=p.y-${f(y.leg)}-.018*smoothstep(.05,.13,x);${kind == 'grace' ? 'if(cloth>.5&&p.y>1.1)lo=1.;' : ''}
 if(p.y>.85){vec3 s=sA;float w=.05+.034*smoothstep(1.15,1.36,p.y)+.045*(1.-smoothstep(.98,1.13,p.y));s=mix(s,sB,sl(x-w));s=mix(s,sC,sl(.0032-abs(x-w)));s=mix(s,sC,sl(.005-lo));c=mix(c,s,sl(min(up,lo)));}return c;}`;
  for (const k in M) if (k != 'head') { const m = M[k], cloth = k == 'top' || k == 'shorts' || k == 'suit' ? '1.' : '0.', limb = kind == 'grace' ? (k == 'limbs' ? '1.' : '0.') : (k == 'skin' || k == 'ball' ? '1.' : '0.'); m.onBeforeCompile = q => { Object.assign(q.uniforms, U); q.vertexShader = q.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vP;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvP=position;'); q.fragmentShader = q.fragmentShader.replace('#include <common>', '#include <common>\n' + GL).replace('#include <color_fragment>', `#include <color_fragment>\ndiffuseColor.rgb=suit(diffuseColor.rgb,${cloth},${limb});`); }; m.customProgramCacheKey = () => 'suit' + kind + cloth + limb; }
  return { U, set(name, c = {}) { U.sF.value = SUITS[name] || 0; for (const [u, k] of [['sA', 'a'], ['sB', 'b'], ['sC', 'c']]) if (c[k]) U[u].value.set(c[k]); } };
}
