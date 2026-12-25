// beads.js: Glovia's dots as small lit beads floating in the dark. app.js decides where they are (the same rings, moods and springs); this gives
// them a body, light from the upper left, and a soft glow of its own colour around each. One draw call for the beads, one for the glows.
import * as T from 'three';
import { roomLight, pickQuality } from './light-rig.js';

export function createBeads(canvas, n) {
  const low = pickQuality() === 'low', gl = new T.WebGLRenderer({ canvas, antialias: true, powerPreference: 'low-power' }); gl.setClearColor(0x07060b, 1); gl.toneMapping = T.ACESFilmicToneMapping; gl.toneMappingExposure = 1.35;
  const scene = new T.Scene(), cam = new T.OrthographicCamera(-1, 1, 1, -1, -500, 500), sun = new T.DirectionalLight(0xfff4e2, 2.5), fill = new T.DirectionalLight(0xa8b8ff, .7); sun.position.set(-.55, .75, .8); fill.position.set(.7, -.6, .35); scene.add(sun, fill);
  scene.environment = roomLight(new T.PMREMGenerator(gl), { walls: 0x14121c, panels: [{ at: [-7, 9, 9], size: [5, 5], color: 0xfff3e0, power: 9 }, { at: [9, -4, 6], size: [3, 6], color: 0x9fb4ff, power: 2.2 }] }); scene.environmentIntensity = .75;
  const mat = new T.MeshPhysicalMaterial({ color: 0xffffff, roughness: .34, clearcoat: .7, clearcoatRoughness: .18 }), beads = new T.InstancedMesh(new T.SphereGeometry(1, low ? 14 : 20, low ? 10 : 14), mat, n);
  const c = document.createElement('canvas'); c.width = c.height = 64; const x = c.getContext('2d'), g = x.createRadialGradient(32, 32, 0, 32, 32, 32); g.addColorStop(0, '#5a5a5a'); g.addColorStop(.3, '#2b2b2b'); g.addColorStop(.62, '#0c0c0c'); g.addColorStop(1, '#000'); x.fillStyle = g; x.fillRect(0, 0, 64, 64); const st = new T.CanvasTexture(c); st.colorSpace = T.SRGBColorSpace;
  const shade = new T.InstancedMesh(new T.PlaneGeometry(2, 2), new T.MeshBasicMaterial({ map: st, transparent: true, depthWrite: false, toneMapped: false, blending: T.AdditiveBlending }), n); shade.renderOrder = -1; for (const o of [beads, shade]) { o.frustumCulled = false; o.instanceMatrix.setUsage(T.DynamicDrawUsage); scene.add(o); }
  // what is behind her: stars, northern light, mist, dawn, embers, and still water below her that shows her back
  const B = { m: { value: 0 }, k: { value: 1 }, v: { value: 1 }, t: { value: 0 }, w: { value: 0 }, res: { value: new T.Vector2(1, 1) }, hz: { value: .2 }, cy: { value: .5 }, c: { value: new T.Color(1, .8, .5) } };
  const back = new T.Mesh(new T.PlaneGeometry(2, 2), new T.ShaderMaterial({ uniforms: B, depthTest: false, depthWrite: false, vertexShader: 'varying vec2 u;void main(){u=uv;gl_Position=vec4(position.xy,.999,1.);}', fragmentShader: `varying vec2 u;uniform float m,k,v,t,w,hz,cy;uniform vec2 res;uniform vec3 c;
float h(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+1.),f.x),f.y);}float fb(vec2 p){return n(p)*.55+n(p*2.1+3.)*.28+n(p*4.3+7.)*.17;}
vec3 stars(vec2 q){vec3 s=vec3(0.);for(int i=0;i<2;i++){float z=i==0?34.:17.;vec2 p=q/z,g=floor(p),o=.2+.6*vec2(h(g+3.),h(g+9.));float r=h(g+float(i)*31.),d=length(p-g-o)*z;s+=mix(vec3(.7,.8,1.),vec3(1.,.85,.65),h(g+5.))*step(.8,r)*smoothstep(1.+h(g+2.)*.7,.2,d)*(.35+.65*h(g+7.))*(.72+.28*sin(t*(.6+r*2.)+r*90.));}return s;}
vec3 sky(vec2 q,float y){vec2 a=q/res.y;vec3 s=vec3(.0021,.0018,.0033);float T=t*v;
if(m<.5)return s;if(m<1.5)return s+vec3(.004,.006,.016)*fb(a*3.+2.)+stars(q+vec2(T*1.2,0.))*.55*k;
if(m<2.5){float f=fb(vec2(a.x*3.2+T*.03,a.y*.7+T*.012)),e=smoothstep(.34,.72,f)*smoothstep(.02,.35,y)*smoothstep(1.05,.45,y),r=.6+.4*n(vec2(a.x*34.+f*7.,T*.3));return s+stars(q)*.35+mix(vec3(.02,.34,.19),vec3(.16,.07,.42),smoothstep(.4,.95,y+f*.25))*e*r*.62*k;}
if(m<3.5){float f=fb(a*vec2(1.8,2.6)+vec2(T*.03,-T*.012)+fb(a*3.-T*.02));return s+c*f*f*.1*k+vec3(.008,.008,.016)*k;}
if(m<4.5){vec3 g=mix(vec3(.52,.2,.13),vec3(.05,.045,.13),smoothstep(.0,.42,y));g=mix(g,vec3(.008,.01,.035),smoothstep(.3,1.,y));return s+(g*.55+c*.05*exp(-y*4.))*k+stars(q)*.3*smoothstep(.45,.9,y);}
vec3 e=s+vec3(.05,.012,.003)*exp(-y*3.)*k;for(int i=0;i<3;i++){float z=30.+float(i)*22.;vec2 p=(q+vec2(sin(q.y*.012+T*.5+float(i))*16.,-T*(16.+float(i)*9.)))/z,g=floor(p),o=.2+.6*vec2(h(g+1.),h(g+4.));float r=h(g+float(i)*17.);e+=vec3(1.,.36,.08)*step(.86,r)*exp(-length(p-g-o)*z*1.1)*smoothstep(1.,.1,y)*(.5+.5*sin(T*3.+r*60.))*k*1.3;}return e;}
void main(){vec2 q=(u-vec2(.5,cy))*res;float y=u.y,H=cy-hz;if(w>.5&&u.y<H){float d=(H-u.y)/max(.05,H);float r=(n(vec2(q.x*.035/(.35+d),(H-u.y)*120./(.25+d)+t*v*.7))-.5)*.02*(.4+d);vec3 s=sky(vec2(q.x+r*900.,(H*2.-u.y-cy)*res.y),clamp((d*.6+r)*(1.-H)+.02,0.,1.));float L=smoothstep(.62,.8,n(vec2(q.x*.03/(.3+d),(H-u.y)*190./(.2+d)+t*v*.5)));s=s*.6+c*(.016+.13*L*exp(-pow(q.x/(res.x*.3),2.)))*(1.-d*.75);s*=1.-.35*d;gl_FragColor=vec4(s,1.);}else{vec3 s=sky(q,w>.5?(y-H)/(1.-H):y);if(w>.5)s+=c*.03*exp(-(y-H)*28.);gl_FragColor=vec4(s,1.);}
#include <colorspace_fragment>
}` })); back.renderOrder = -10; back.frustumCulled = false; scene.add(back);
  const deep = new T.InstancedMesh(new T.PlaneGeometry(2, 2), new T.MeshBasicMaterial({ map: st, transparent: true, depthWrite: false, toneMapped: false, blending: T.AdditiveBlending }), n); deep.frustumCulled = false; deep.renderOrder = -3; deep.visible = false; deep.instanceMatrix.setUsage(T.DynamicDrawUsage); deep.setColorAt(0, new T.Color(1, 1, 1)); scene.add(deep);
  const FIN = { pearl: [.34, 0, .7, .75, 0, 1], glass: [.05, .1, 1, 1.9, .12, 1], metal: [.2, 1, .3, 2.1, 0, 1], wax: [.7, 0, .1, .4, .3, 1], clay: [.95, 0, 0, .35, .06, 1], light: [1, 0, 0, 0, 1.5, .02] }, O = { finish: 'pearl', scene: 'stars', k: 1, v: 1, water: true, glow: 1, size: 1, px: 0 };
  let sw = 1, sh = 1, sc = .5, fin = FIN.pearl; const sized = () => { const p = O.px ? 1 / (O.px * 1.6 + 1) : Math.min(globalThis.gloQuality == 'low' ? 1.25 : 2, devicePixelRatio || 1); gl.setPixelRatio(p); gl.setSize(sw, sh, false); canvas.style.imageRendering = O.px ? 'pixelated' : ''; };
  const m = new T.Matrix4(), tc = new T.Color(), t0 = performance.now();
  return {
    /** what is chosen in Looks: finish, scene, k and v (how strong and fast it is), water, glow, size (of a bead), px (big pixels) */
    look(o) { Object.assign(O, o); fin = FIN[O.finish] || FIN.pearl; [mat.roughness, mat.metalness, mat.clearcoat, scene.environmentIntensity] = fin; sun.intensity = 2.5 * fin[5]; fill.intensity = .7 * fin[5]; mat.emissiveIntensity = fin[4]; B.m.value = Math.max(0, ['night', 'stars', 'aurora', 'mist', 'dawn', 'embers'].indexOf(O.scene)); B.k.value = O.k; B.v.value = O.v; B.w.value = O.water ? 1 : 0; deep.visible = O.water; sized(); },
    size(w, h, cy = .5) { sw = w; sh = h; sc = cy; sized(); B.res.value.set(w, h); B.cy.value = 1 - cy;  cam.left = -w / 2; cam.right = w / 2; cam.top = h * cy; cam.bottom = -h * (1 - cy); cam.updateProjectionMatrix(); },
    /** P: dots with x, y (px from the middle, y down) and q (radius); st: the widest a dot gets; rgb: their colour */
    draw(P, st, rgb) {
      mat.color.setRGB(rgb[0] / 255, rgb[1] / 255, rgb[2] / 255, T.SRGBColorSpace); shade.material.color.copy(mat.color).multiplyScalar(O.glow); mat.emissive.copy(mat.color); B.c.value.copy(mat.color); B.t.value = (performance.now() - t0) / 1000;
      const R = st * 12, line = Math.min(sh * (1 - sc) * .62, R * 1.42); B.hz.value = line / sh; if (O.water) deep.material.color.copy(mat.color).multiplyScalar(1.5 + 1.1 * O.glow);
      P.forEach((p, i) => { const r = Math.max(1, Math.min(st * (.5 + .25 * Math.max(0, O.size - 1)), p.q * 1.42 * O.size)), up = r * .4 + Math.max(0, p.q - st * .2) * 2.2; m.makeScale(r, r, r).setPosition(p.x, -p.y, up); beads.setMatrixAt(i, m); const s = r * 3.4; m.makeScale(s, s, 1).setPosition(p.x, -p.y, -40); shade.setMatrixAt(i, m);
        if (O.water) { const d = (line - p.y) * .62, far = d / R, wob = Math.sin(d * .11 + B.t.value * 1.3 * O.v) * (1.5 + far * 5), f = Math.max(0, 1 - far * .72); m.makeScale(r * (2.4 + far * 1.6), r * 1.25, 1).setPosition(p.x * (1 + far * .04) + wob, -line - d, -30); deep.setMatrixAt(i, m); deep.setColorAt(i, tc.setScalar(p.y > line ? 0 : f * f)); } });
      deep.instanceMatrix.needsUpdate = deep.instanceColor.needsUpdate = beads.instanceMatrix.needsUpdate = shade.instanceMatrix.needsUpdate = true; gl.render(scene, cam);
    }
  };
}
