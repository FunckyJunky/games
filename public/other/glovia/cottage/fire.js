// fire.js: a real little fire. Hot gas is simulated on the graphics chip: heat rises, curls, cools and dies out.
// const fire = createFire(renderer); fire.step(dt, { power, wind, poke }); fire.heat is the picture of the heat (0..1), read by the flame planes.
import * as T from 'three';
const NOISE = 'float h(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+vec2(1,1)),f.x),f.y);}';
export function createFire(ren, { n = 128, m = 288 } = {}) {
  const rt = (s, f = T.LinearFilter) => new T.WebGLRenderTarget(s, s, { type: T.HalfFloatType, minFilter: f, magFilter: f, depthBuffer: false });
  let v = [rt(n), rt(n)], p = [rt(n), rt(n)], q = [rt(m), rt(m)]; const div = rt(n), curl = rt(n);
  const quad = new T.Mesh(new T.PlaneGeometry(2, 2)), cam = new T.OrthographicCamera(-1, 1, 1, -1, 0, 1); quad.frustumCulled = false;
  const pass = (u, body) => new T.ShaderMaterial({ depthTest: false, depthWrite: false, blending: T.NoBlending, uniforms: Object.fromEntries(['V', 'Q', 'P', 'D', 'C', ...u].map(k => [k, { value: null }])),
    vertexShader: 'varying vec2 u;void main(){u=uv;gl_Position=vec4(position.xy,0.,1.);}', fragmentShader: `precision highp float;varying vec2 u;uniform sampler2D V,Q,P,D,C;const float e=1./${n}.;${u.map(k => `uniform float ${k};`).join('')}${NOISE}${body}` });
  const S = {
    move: pass(['dt', 't', 'wind', 'power', 'poke', 'pokeX'], `void main(){vec2 a=texture2D(V,u).xy;vec2 w=texture2D(V,u-a*dt).xy*(1.-1.1*dt);float T=texture2D(Q,u).r;
      float c=texture2D(C,u).r,l=abs(texture2D(C,u-vec2(e,0)).r),r=abs(texture2D(C,u+vec2(e,0)).r),b=abs(texture2D(C,u-vec2(0,e)).r),d=abs(texture2D(C,u+vec2(0,e)).r);vec2 g=vec2(r-l,d-b);g/=length(g)+1e-3;
      w+=vec2(g.y,-g.x)*c*.03*dt*(.3+T)*3.;                                   // keeps the small curls alive
      w.y+=(T*(2.5+power*1.4)-.1)*dt;w.x+=wind*dt*(1.4+2.*u.y)*(.25+T);
      float s=n(vec2(u.x*7.,u.y*6.-t*2.3))-n(vec2(u.x*7.+9.,u.y*6.-t*2.3+4.));w.x+=s*dt*6.5*smoothstep(.02,.4,T);  // draught between the logs
      w.x+=(.5-u.x)*dt*.25*(1.-smoothstep(.0,.5,u.y));                          // cold air is drawn in at the foot
      float k=exp(-pow((u.x-pokeX)*9.,2.)-pow((u.y-.12)*9.,2.))*poke;w+=vec2(sign(u.x-pokeX)*.7,2.6)*k*dt*6.;
      w*=smoothstep(0.,.03,u.x)*smoothstep(1.,.97,u.x);if(u.y<.012)w.y=max(w.y,0.);gl_FragColor=vec4(clamp(w,-1.7,1.7),0.,1.);}`),
    curl: pass([], 'void main(){gl_FragColor=vec4((texture2D(V,u+vec2(e,0)).y-texture2D(V,u-vec2(e,0)).y-texture2D(V,u+vec2(0,e)).x+texture2D(V,u-vec2(0,e)).x)*.5*' + n + '.*.03);}'),
    div: pass([], 'void main(){gl_FragColor=vec4((texture2D(V,u+vec2(e,0)).x-texture2D(V,u-vec2(e,0)).x+texture2D(V,u+vec2(0,e)).y-texture2D(V,u-vec2(0,e)).y)*.5-.03*texture2D(Q,u).r*smoothstep(.22,.06,u.y));}'),
    jac: pass([], 'void main(){float a=texture2D(P,u+vec2(e,0)).r+texture2D(P,u-vec2(e,0)).r+texture2D(P,u+vec2(0,e)).r+texture2D(P,u-vec2(0,e)).r;gl_FragColor=vec4((a-texture2D(D,u).r)*.25*step(u.y,.995));}'),
    sub: pass([], 'void main(){vec2 w=texture2D(V,u).xy-.5*vec2(texture2D(P,u+vec2(e,0)).r-texture2D(P,u-vec2(e,0)).r,texture2D(P,u+vec2(0,e)).r-texture2D(P,u-vec2(0,e)).r);gl_FragColor=vec4(w,0.,1.);}'),
    heat: pass(['dt', 't', 'power', 'poke', 'pokeX'], `const float f=1./${m}.;void main(){vec2 a=texture2D(V,u).xy,b=u-a*dt;float A=texture2D(Q,b).r,H=texture2D(Q,u).r,c=texture2D(Q,b+texture2D(V,b).xy*dt).r;
      float w=texture2D(Q,b+vec2(f,0)).r,x=texture2D(Q,b-vec2(f,0)).r,y=texture2D(Q,b+vec2(0,f)).r,z=texture2D(Q,b-vec2(0,f)).r,lo=min(A,min(min(w,x),min(y,z))),hi=max(A,max(max(w,x),max(y,z)));
      float T=clamp(A+.32*(H-c),lo,hi);                                          // sharp edges stay sharp on their way up
      T-=dt*(3.1-power*1.5)*(.45+1.1*n(vec2(u.x*13.,u.y*9.-t*1.6)))*(.55+.9*(1.-T));
      float X=abs(u.x-.5)*2.,bed=.055+.028*sin(u.x*9.+1.)+.02*sin(u.x*23.);
      float lick=n(vec2(u.x*6.5,t*1.3))*.6+n(vec2(u.x*14.,t*2.6+5.))*.4,on=smoothstep(.35-power*.15,.55-power*.15,lick+.12*(1.-X));
      float s=smoothstep(.02,.0,abs(u.y-bed)-.03)*smoothstep(.9,.66,X)*on;T=max(T,s*(.82+.3*n(vec2(u.x*31.,t*7.))));
      T+=exp(-pow((u.x-pokeX)*11.,2.)-pow((u.y-.09)*16.,2.))*poke*dt*9.;gl_FragColor=vec4(clamp(T,0.,1.15)*smoothstep(1.,.9,u.y),0.,0.,1.);}`)
  };
  const run = (s, to, u) => { for (const k in u) s.uniforms[k].value = u[k]; quad.material = s; ren.setRenderTarget(to); ren.render(quad, cam); };
  let t = 7; const o = {
    heat: q[0].texture,
    step(dt, { power = .4, wind = 0, poke = 0, pokeX = .5, iters = 14 } = {}) {
      const was = ren.getRenderTarget(), ac = ren.autoClear; ren.autoClear = false; dt = Math.min(dt, 1 / 40); t += dt;
      run(S.curl, curl, { V: v[0].texture });
      run(S.move, v[1], { V: v[0].texture, Q: q[0].texture, C: curl.texture, dt, t, wind, power, poke, pokeX }); v.reverse();
      run(S.div, div, { V: v[0].texture, Q: q[0].texture });
      for (let i = 0; i < iters; i++) { run(S.jac, p[1], { P: p[0].texture, D: div.texture }); p.reverse(); }
      run(S.sub, v[1], { V: v[0].texture, P: p[0].texture }); v.reverse();
      run(S.heat, q[1], { V: v[0].texture, Q: q[0].texture, dt, t, power, poke, pokeX }); q.reverse(); o.heat = q[0].texture;
      ren.setRenderTarget(was); ren.autoClear = ac;
    }
  };
  return o;
}
/** One plane that shows the heat as flames. flat > 0: drawn flames in hard steps, with the colours c0..c2. */
export const flameMaterial = (k = 0) => new T.ShaderMaterial({
  transparent: true, depthWrite: false, toneMapped: false, blending: T.CustomBlending, blendSrc: T.OneFactor, blendDst: T.OneMinusSrcAlphaFactor,
  uniforms: { Q: { value: null }, t: { value: 0 }, flat_: { value: 0 }, c0: { value: new T.Color() }, c1: { value: new T.Color() }, c2: { value: new T.Color() } },
  vertexShader: 'varying vec2 u;void main(){u=uv;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',
  fragmentShader: `varying vec2 u;uniform sampler2D Q;uniform float t,flat_;uniform vec3 c0,c1,c2;${NOISE}
  const float f=1./288.;
  float at(vec2 p){if(p.x<0.||p.x>1.||p.y>1.)return 0.;float T=texture2D(Q,p).r,s=(texture2D(Q,p+vec2(f,0)).r+texture2D(Q,p-vec2(f,0)).r+texture2D(Q,p+vec2(0,f)).r+texture2D(Q,p-vec2(0,f)).r)*.25;return max(0.,mix(T,s,.35));}
  void main(){vec2 p=${k ? 'vec2(.96-u.x,u.y*1.2)' : 'u'};float far=${k ? '0.' : 'at(vec2(1.06-u.x*1.04,u.y*1.16+.004))*.86'};float T=at(p);
   float soft=(texture2D(Q,p+vec2(.02,.0)).r+texture2D(Q,p-vec2(.02,.0)).r+texture2D(Q,p-vec2(0.,.03)).r+texture2D(Q,p+vec2(0.,.02)).r)*.25;
   float front=smoothstep(.1,.5,T);T=mix(max(T,far),T,front*.75);
   T*=smoothstep(0.,.02,p.y);vec3 c;float al;
   if(flat_>.5){float w=fwidth(T)+.012;al=smoothstep(.16-w,.16+w,T);c=mix(c0,c1,smoothstep(.4-w,.4+w,T));c=mix(c,c2,smoothstep(.68-w,.68+w,T));al*=${k ? '.0' : '1.'};
    gl_FragColor=vec4(c,1.);
#include <colorspace_fragment>
    gl_FragColor=vec4(gl_FragColor.rgb*al,al);}
   else{c=vec3(.62,.035,.002)*smoothstep(.03,.34,T)+vec3(.5,.2,.008)*smoothstep(.2,.55,T)+vec3(.25,.34,.05)*smoothstep(.42,.8,T)+vec3(.1,.28,.26)*smoothstep(.74,1.08,T);
    c+=vec3(.35,.05,.004)*soft*.55;c+=vec3(.0,.012,.05)*smoothstep(.12,.05,p.y)*smoothstep(.05,.2,T)*(1.-smoothstep(.2,.5,T));al=smoothstep(.02,.62,T);
    gl_FragColor=vec4(c,1.);
#include <colorspace_fragment>
    gl_FragColor=vec4(gl_FragColor.rgb*${k ? '.5' : '1.'},al*${k ? '.3' : '.82'});}
  }`
});
