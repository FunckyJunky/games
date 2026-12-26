// suits.js: outfits that are painted on her own body as tight cloth, in up to three colours. The skirt outfit is real cloth (skirt.js); these switch it off.
// Every point of her body knows where it lies in the model (vP), so an edge is a clean line whatever the triangles do.
import * as T from 'three'; import { PAT } from './cloth.js?1';
export const SUITS = { hero: 1, swim: 2 };
// where things are on each body: collar, glove, boot, belt, emblem, the upper edge of a swimsuit on her chest, the leg line, and where the toes begin
const Y = { grace: { collar: 1.468, glove: 1.1, boot: .4, belt: 1.09, sign: 1.322, leg: .962, toe: -.012, arm: .152 }, doll: { collar: 1.452, glove: 1.02, boot: .37, belt: 1.06, sign: 1.29, leg: .925, toe: .02, arm: .135 } };
export function createSuits(kind, M) {
  const U = { sF: { value: 0 }, sA: { value: new T.Color() }, sB: { value: new T.Color() }, sC: { value: new T.Color() }, sS: { value: new T.Color(M.head.color) } }, y = Y[kind], f = n => `(${n.toFixed(4)})`;
  const GL = `uniform float sF;uniform vec3 sA,sB,sC,sS;varying vec3 vP;varying float vH;
${PAT}vec3 suit(vec3 own,float cloth,float limb){vec3 p=vP;float x=abs(p.x);if(sF<.5)return own;
 float arm=${kind == 'grace' ? `max(limb*step(1.05,p.y),step(${f(y.arm)},x)*step(.7,p.y)*step(p.y,1.05))` : 'step(.104+(1.38-p.y)*.1,x)*step(.7,p.y)*step(p.y,1.42)'},fr=step(0.,p.z);arm=max(arm,step(.5,vH));
 vec3 white=mix(sB,vec3(1.),.35),back=vec3(0.,0.,${kind == 'grace' ? '.024*(1.-smoothstep(1.22,1.32,p.y))' : '0.'});
 if(sF<1.5){vec3 c=sA;vec2 t=torso(p-back,14.,.052);
  if(arm<.5&&p.y>${f(y.leg - .11)}){c=mix(c,white,sl(heart(cell(t)*2.6)*.4)*.55);
   float yoke=p.y-${f(y.sign)}-.052-.03*smoothstep(0.,.09,x)+.011*abs(sin(atan(p.x,p.z+.01)*9.));c=mix(c,sB,sl(yoke));c=mix(c,sC,sl(.0024-abs(yoke)));   // a round collar with a scalloped edge
   c=mix(c,sC,sl(.0085-abs(p.y-${f(y.belt)}+.008*(1.-smoothstep(0.,.05,x))*fr)));
   vec2 q=vec2(p.x,p.y-${f(y.sign)}+.012)/.058;float h=heart(q);c=mix(c,sB,sl(h+.16)*fr);c=mix(c,sC,sl(h)*fr);}
  if(arm>.5){vec2 v=vec2(abs(p.x)*14.,p.y/.05);float g=p.y-${f(y.glove)}-.012*abs(sin(p.z*70.));c=mix(c,sB,sl(-g));c=mix(c,sC,sl(.0035-abs(g)));}
  float b=p.y-${f(y.boot)}-.05-.016*abs(sin(atan(x-.06,p.z)*3.));if(p.y<.7){c=mix(c,sB,sl(-b));c=mix(c,sC,sl(.0045-abs(b)));vec2 k=vec2(x-.057,p.y-${f(y.boot)})/.03;c=mix(c,sC,sl(heart(k))*fr);c=mix(c,sS,sl(p.z-${f(y.toe)}+.25*(x-.04))*sl(.045-p.y));}
  float k=p.y-${f(y.collar)}+.012*smoothstep(0.,.03,p.z);return mix(c,sS,sl(k));}
 vec3 c=sS;if(arm>.5)return c;float up=${kind == 'grace' ? 'mix(1.25-p.y,1.,cloth)' : '1.35-p.y+.05*smoothstep(.03,.09,x)'},lo=p.y-${f(y.leg)}-.018*smoothstep(.05,.13,x)-.005*abs(sin(x*150.));${kind == 'grace' ? 'if(cloth>.5&&p.y>1.1)lo=1.;' : ''}
 if(p.y>.85){vec3 s=mix(sA,sB,sl(.24-length(cell(torso(p-back,20.,.032)))));
  float w=p.y-${f(y.belt)}-.03;s=mix(s,sC,sl(.011-abs(w)));vec2 bw=vec2(p.x,w)/.05;float bo=max(abs(bw.y)-.12-.42*abs(bw.x),abs(bw.x)-1.);s=mix(s,sC,sl(-bo)*fr);s=mix(s,sC*.78,sl(.2-length(bw))*fr);   // a ribbon with a bow
  s=mix(s,sC,sl(.006-lo));c=mix(c,s,sl(min(up,lo)));}return c;}`;
  for (const k in M) if (k != 'head') { const m = M[k], cloth = k == 'top' || k == 'shorts' || k == 'suit' ? '1.' : '0.', limb = kind == 'grace' ? (k == 'limbs' ? '1.' : '0.') : (k == 'skin' || k == 'ball' ? '1.' : '0.'); m.onBeforeCompile = q => { Object.assign(q.uniforms, U); q.vertexShader = q.vertexShader.replace('#include <common>', '#include <common>\nvarying vec3 vP;varying float vH;').replace('#include <begin_vertex>', '#include <begin_vertex>\nvP=position;\n#ifdef USE_SKINNING\nvH=skinIndex.x>32.5||(skinWeight.x>.6&&(abs(skinIndex.x-4.)<.5||abs(skinIndex.x-6.)<.5))?1.:0.;\n#else\nvH=0.;\n#endif'); q.fragmentShader = q.fragmentShader.replace('#include <common>', '#include <common>\n' + GL).replace('#include <color_fragment>', `#include <color_fragment>\ndiffuseColor.rgb=suit(diffuseColor.rgb,${cloth},${limb});`); }; m.customProgramCacheKey = () => 'suit' + kind + cloth + limb; }
  return { U, set(name, c = {}) { U.sF.value = SUITS[name] || 0; for (const [u, k] of [['sA', 'a'], ['sB', 'b'], ['sC', 'c']]) if (c[k]) U[u].value.set(c[k]); } };
}
