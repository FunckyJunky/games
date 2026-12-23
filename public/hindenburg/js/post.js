// Final picture: contact shading worked out from depth, a soft glow round the lamps, film tone curve.
import * as THREE from 'three';
/* The country lies behind the ship, always. So the ship is drawn first, into the near half of the depth range, and the country into the far half: whatever the ship covers is thrown away before it costs anything
   (in a cabin or in the hall that is nearly everything). It is drawn between the ship's solid parts and her glass, so windows still tint what is outside. */
export function drawBoth(renderer, scene, camera, back) { const gl = renderer.getContext(); let A = scene.userData.halves; if (!A) { const mk = (transparent, f) => { const m = new THREE.Mesh(new THREE.PlaneGeometry(1e-6, 1e-6), new THREE.MeshBasicMaterial({ colorWrite: false, depthWrite: false, transparent })); m.name = 'slide'; m.renderOrder = -1e9; m.frustumCulled = false; m.castShadow = false; m.onBeforeRender = f; m.raycast = () => { }; m.visible = false; scene.add(m); return m; };
    A = scene.userData.halves = { a: mk(false, () => { if (A.on) gl.depthRange(0, .5); }), b: mk(true, () => { if (!A.on || A.busy) return; A.busy = 1; const c = renderer.autoClear, s = renderer.shadowMap.enabled; gl.depthRange(.5, 1); renderer.autoClear = false; const T = renderer.getRenderTarget(), n = T?.samples; if (T) T.samples = 0; /* else the picture is smoothed twice, and on Windows smoothing the depth takes 40 ms */ try { A.back(); } finally { if (T) T.samples = n; renderer.autoClear = c; renderer.shadowMap.enabled = s; gl.depthRange(0, .5); A.busy = 0; } }) }; }
  A.on = 1; A.back = back; A.a.visible = A.b.visible = true; A.a.position.copy(camera.position); A.b.position.copy(camera.position); try { renderer.render(scene, camera); } finally { gl.depthRange(0, 1); A.on = 0; A.a.visible = A.b.visible = false; } }
export function makePost(renderer, light) {
  const size = new THREE.Vector2(), mk = (o = {}) => new THREE.WebGLRenderTarget(4, 4, { type: THREE.HalfFloatType, ...o });
  const main = mk({ samples: 4 }); main.depthTexture = new THREE.DepthTexture(4, 4, THREE.UnsignedIntType); const ao = mk({ type: THREE.UnsignedByteType }), ao2 = mk({ type: THREE.UnsignedByteType }), b1 = mk(), b2 = mk();
  const cam = new THREE.OrthographicCamera(-1, 1, 1, -1, 0, 1), quad = new THREE.Mesh(new THREE.PlaneGeometry(2, 2)), sc = new THREE.Scene(); quad.frustumCulled = false; sc.add(quad);
  const vs = 'varying vec2 u;void main(){u=uv;gl_Position=vec4(position.xy,0.,1.);}', mat = (fs, un) => new THREE.ShaderMaterial({ vertexShader: vs, fragmentShader: 'varying vec2 u;' + fs, uniforms: Object.fromEntries(Object.entries(un).map(([k, v]) => [k, { value: v }])), depthTest: false, depthWrite: false, toneMapped: false });
  const N = light ? 7 : 11;
  const mAO = mat(`uniform sampler2D d;uniform mat4 pi;uniform vec2 px;uniform float n,f,pr,ds;
float lin(float z){return n*f/(f-z*(f-n));} vec3 P(vec2 q){float z=min(1.,texture2D(d,q).x*ds);vec4 v=pi*vec4(q*2.-1.,z*2.-1.,1.);return v.xyz/v.w;}
void main(){float z=min(1.,texture2D(d,u).x*ds);if(z>.99999){gl_FragColor=vec4(1.);return;}vec3 p=P(u);
vec3 r=P(u+vec2(px.x,0.))-p,l=p-P(u-vec2(px.x,0.)),t=P(u+vec2(0.,px.y))-p,b=p-P(u-vec2(0.,px.y));vec3 dx=abs(r.z)<abs(l.z)?r:l,dy=abs(t.z)<abs(b.z)?t:b;vec3 nn=normalize(cross(dx,dy));
float D=-p.z,a=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))*6.2832,O=1.;
// twice: the wide shade of a corner or a table, and the narrow one where a foot meets the floor
for(int m=0;m<2;m++){float R=m==0?clamp(.62+D*.04,.62,2.8):clamp(.1+D*.012,.1,.5),s=clamp(R*pr/D,.003,m==0?.2:.05),o=0.;for(int i=0;i<${N};i++){float k=(float(i)+.5)/${N}.;float g=a+float(i)*2.39996+float(m)*1.7;vec2 q=u+vec2(cos(g)*px.x/px.y,sin(g))*s*sqrt(k);vec3 v=P(q)-p;float L=length(v);o+=max(0.,dot(nn,v)/(L+1e-4)-.07-D*.0004)*smoothstep(R*1.5,R*.25,L);}O*=clamp(1.-(m==0?1.7:1.15)*o/${N}.,0.,1.);}
gl_FragColor=vec4(vec3(O),1.);}`, { d: null, pi: new THREE.Matrix4(), px: new THREE.Vector2(), n: .1, f: 100, pr: 1, ds: 1 });
  const mBl = mat(`uniform sampler2D t,d;uniform vec2 dir;uniform float n,f,ds;float lin(float z){z=min(1.,z*ds);return n*f/(f-z*(f-n));}void main(){float z=lin(texture2D(d,u).x),s=0.,w=0.;for(int i=-3;i<=3;i++){vec2 q=u+dir*float(i);float k=exp(-float(i*i)*.12)*max(0.,1.-abs(lin(texture2D(d,q).x)-z)/(z*.03+.02));s+=texture2D(t,q).x*k;w+=k;}gl_FragColor=vec4(vec3(s/max(w,1e-3)),1.);}`, { t: null, d: null, dir: new THREE.Vector2(), n: .1, f: 100, ds: 1 });
  const mBr = mat('uniform sampler2D t;uniform vec2 px;void main(){vec3 c=vec3(0.);for(int i=0;i<4;i++){vec3 s=min(texture2D(t,u+(vec2(i&1,i>>1)-.5)*px*4.).rgb,vec3(6.));float l=max(s.r,max(s.g,s.b));c+=s*smoothstep(1.25,2.6,l);}gl_FragColor=vec4(c*.25,1.);}', { t: null, px: new THREE.Vector2() });
  const mG = mat('uniform sampler2D t;uniform vec2 dir;void main(){vec3 c=vec3(0.);float w=0.;for(int i=-6;i<=6;i++){float k=exp(-float(i*i)*.06);c+=texture2D(t,u+dir*float(i)).rgb*k;w+=k;}gl_FragColor=vec4(c/w,1.);}', { t: null, dir: new THREE.Vector2() });
  const mF = mat(`uniform sampler2D t,a,b;uniform float seed,kA,kG;void main(){vec3 c=texture2D(t,u).rgb;float o=mix(1.,texture2D(a,u).x,kA),l=dot(c,vec3(.3,.6,.1));vec3 al=c/(max(c.r,max(c.g,c.b))+1e-3)*.72,mb=max(vec3(o),((o*(2.0404*al-.3324)+(-4.7951*al+.6417))*o+(2.7552*al+.6903))*o);c*=mix(mb,vec3(1.),smoothstep(1.4,3.4,l));c+=texture2D(b,u).rgb*.5*kG;vec2 q=u-.5;c*=1.-dot(q,q)*.38;gl_FragColor=vec4(c,1.);
#include <tonemapping_fragment>
#include <colorspace_fragment>
gl_FragColor.rgb+=(fract(sin(dot(gl_FragCoord.xy+seed,vec2(12.9898,78.233)))*43758.5453)-.5)*.018;}`, { t: null, a: null, b: null, seed: 0, kA: 1, kG: 1 }); mF.toneMapped = true;
  const pass = (m, rt) => { quad.material = m; renderer.setRenderTarget(rt); renderer.render(sc, cam); }; let W = 0, H = 0, fr = 0;
  const opt = { ao: 1, glow: 1 }; return { opt, async prepare(scene, camera, tell) { renderer.setRenderTarget(main); let p; try { p = renderer.compileAsync(scene, camera); } finally { renderer.setRenderTarget(null); } const L = renderer.info.programs, t = tell && setInterval(() => { try { tell(L.filter(q => q.isReady()).length / L.length); } catch (e) { clearInterval(t); } }, 160); await p; clearInterval(t); }, // all shaders at once, side by side, instead of one by one at the first look
    render(scene, camera, under) { // under(): draws what lies far behind the scene
    renderer.getDrawingBufferSize(size); if (size.x != W || size.y != H) { W = size.x; H = size.y; main.setSize(W, H); const h = [W >> 1, H >> 1]; ao.setSize(...h); ao2.setSize(...h); b1.setSize(W >> 2, H >> 2); b2.setSize(W >> 2, H >> 2); }
    const d = main.depthTexture; renderer.setRenderTarget(main); if (under) drawBoth(renderer, scene, camera, under); else renderer.render(scene, camera); mAO.uniforms.ds.value = mBl.uniforms.ds.value = under ? 2 : 1;
    let U = mAO.uniforms; U.d.value = d; U.pi.value.copy(camera.projectionMatrixInverse); U.px.value.set(1 / W, 1 / H); U.pr.value = camera.projectionMatrix.elements[5] * .5; pass(mAO, ao);
    U = mBl.uniforms; U.d.value = d; U.n.value = camera.near; U.f.value = camera.far; U.t.value = ao.texture; U.dir.value.set(2 / W, 0); pass(mBl, ao2); U.t.value = ao2.texture; U.dir.value.set(0, 2 / H); pass(mBl, ao);
    mBr.uniforms.t.value = main.texture; mBr.uniforms.px.value.set(1 / W, 1 / H); pass(mBr, b1); for (const k of [1, 2.2]) { mG.uniforms.t.value = b1.texture; mG.uniforms.dir.value.set(4 * k / W, 0); pass(mG, b2); mG.uniforms.t.value = b2.texture; mG.uniforms.dir.value.set(0, 4 * k / H); pass(mG, b1); }
    U = mF.uniforms; U.t.value = main.texture; U.a.value = ao.texture; U.b.value = b1.texture; U.seed.value = fr++ % 64; U.kA.value = opt.ao; U.kG.value = opt.glow; pass(mF, null);
  } };
}
