// lens.js: the camera seen in Glovia's own dots. Every dot is a lit bead; the brighter the picture, the bigger the bead.
//   const l = lens(canvas, video); l.draw(open 0..1, colour [r, g, b], mirror); l.still() -> a picture of the dots now; l.end()
//   sketch(canvas) -> a canvas: the picture as a pen drawing with a thin wash, on nothing (white), for the logbook when the drawing AI is away
const VS = 'attribute vec2 a;void main(){gl_Position=vec4(a,0.,1.);}';
const FS = `precision highp float;uniform sampler2D v;uniform vec2 R,C;uniform float S,k,lo,hi,m;uniform vec3 bg,tn;
float lum(vec2 u){vec3 c=texture2D(v,u).rgb;return dot(c,vec3(.3,.59,.11));}
void main(){vec2 p=vec2(gl_FragCoord.x,R.y-gl_FragCoord.y);float h=S*.866,row=floor(p.y/h);vec2 best=vec2(0.);float bd=1e9;
for(int j=-1;j<=1;j++){float y=row+float(j),o=mod(y,2.)*.5;vec2 c=vec2((floor(p.x/S-o+.5)+o)*S,(y+.5)*h);float d=distance(p,c);if(d<bd){bd=d;best=c;}}
float z=max(R.x/C.x,R.y/C.y);vec2 u=(best-R*.5)/(C*z)+.5,e=vec2(S*.3)/(C*z);if(m>.5)u.x=1.-u.x;
float l=(lum(u)*2.+lum(u+e*vec2(1.,1.))+lum(u+e*vec2(-1.,1.))+lum(u+e*vec2(1.,-1.))+lum(u-e))/6.;l=clamp((l-lo)/max(.08,hi-lo),0.,1.);
float g=length(R)*.5,w=clamp((k*1.35*g-distance(best,R*.5))/(g*.3),0.,1.);float r=S*.5*(.13+.89*pow(l,.62))*w*w*(3.-2.*w);
vec2 n=(p-best)/max(r,.01);float a=smoothstep(r+.8,r-.8,bd),sh=smoothstep(r+S*.16,r-S*.05,distance(p,best+S*vec2(.09,.12)))*.34;
float t=clamp(dot(n,vec2(-.62,-.78))*.5+.5,0.,1.);vec3 bead=mix(tn*.5,mix(tn,vec3(1.),.42),t);
gl_FragColor=vec4(mix(mix(bg,bg*.42,sh),bead,a*step(.3,r)),1.);}`;
export function lens(canvas, video) {
  const gl = canvas.getContext('webgl', { alpha: false, antialias: false }), D = Math.min(3, devicePixelRatio || 1), t = document.createElement('canvas'), tx = (t.width = t.height = 24, t.getContext('2d', { willReadFrequently: true })); let lo = .05, hi = .9, at = 0, P = null, U = {}, last = [1, [255, 220, 160], false];
  if (gl) {
    const sh = (k, s) => { const o = gl.createShader(k); gl.shaderSource(o, s); gl.compileShader(o); return o; }; P = gl.createProgram(); gl.attachShader(P, sh(gl.VERTEX_SHADER, VS)); gl.attachShader(P, sh(gl.FRAGMENT_SHADER, FS)); gl.linkProgram(P); if (!gl.getProgramParameter(P, gl.LINK_STATUS)) throw new Error('lens: ' + gl.getProgramInfoLog(P)); gl.useProgram(P);
    gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 3, -1, -1, 3]), gl.STATIC_DRAW); const a = gl.getAttribLocation(P, 'a'); gl.enableVertexAttribArray(a); gl.vertexAttribPointer(a, 2, gl.FLOAT, false, 0, 0);
    gl.bindTexture(gl.TEXTURE_2D, gl.createTexture()); for (const [k, v] of [[gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE], [gl.TEXTURE_MIN_FILTER, gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR]]) gl.texParameteri(gl.TEXTURE_2D, k, v);
    for (const n of ['R', 'C', 'S', 'k', 'lo', 'hi', 'm', 'bg', 'tn']) U[n] = gl.getUniformLocation(P, n);
  }
  // how dark and how bright the view is now: the dots use their whole range, in a dim room too
  function level(now) { if (now - at < 300) return; const first = !at; at = now; try { tx.drawImage(video, 0, 0, 24, 24); const d = tx.getImageData(0, 0, 24, 24).data, l = []; for (let i = 0; i < d.length; i += 4) l.push((d[i] * .3 + d[i + 1] * .59 + d[i + 2] * .11) / 255); l.sort((a, b) => a - b); const q = first ? 1 : .3; lo += (l[17] - lo) * q; hi += (l[558] - hi) * q; } catch {} }
  function draw(open = 1, tone = [255, 220, 160], mirror = false) {
    const w = Math.round(canvas.clientWidth * D), h = Math.round(canvas.clientHeight * D), vw = video.videoWidth, vh = video.videoHeight; if (!w || !vw) return; if (canvas.width != w || canvas.height != h) { canvas.width = w; canvas.height = h; } level(performance.now()); last = [open, tone, mirror]; const S = Math.max(4.6, canvas.clientWidth / 84) * D, bg = [.027, .024, .043];
    if (gl) { gl.viewport(0, 0, w, h); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGB, gl.RGB, gl.UNSIGNED_BYTE, video); gl.uniform2f(U.R, w, h); gl.uniform2f(U.C, vw, vh); gl.uniform1f(U.S, S); gl.uniform1f(U.k, open); gl.uniform1f(U.lo, lo); gl.uniform1f(U.hi, hi); gl.uniform1f(U.m, mirror ? 1 : 0); gl.uniform3f(U.bg, ...bg); gl.uniform3f(U.tn, ...tone.map(v => v / 255)); gl.drawArrays(gl.TRIANGLES, 0, 3); return; }
    const x = canvas.getContext('2d'), T = S * 1.35, nx = Math.ceil(w / T), ny = Math.ceil(h / T), z = Math.max(w / vw, h / vh); t.width = nx; t.height = ny; at = 0; if (mirror) { tx.translate(nx, 0); tx.scale(-1, 1); } tx.drawImage(video, (vw - w / z) / 2, (vh - h / z) / 2, w / z, h / z, 0, 0, nx, ny); const d = tx.getImageData(0, 0, nx, ny).data; t.width = t.height = 24;
    x.fillStyle = `rgb(${bg.map(c => c * 255 | 0)})`; x.fillRect(0, 0, w, h); x.fillStyle = `rgb(${tone.map(Math.round)})`; x.beginPath(); for (let j = 0; j < ny; j++) for (let i = 0; i < nx; i++) { const o = (j * nx + i) * 4, l = (d[o] * .3 + d[o + 1] * .59 + d[o + 2] * .11) / 255, r = T * .5 * (.12 + .88 * l ** .7) * open, X = (i + .5) * T, Y = (j + .5) * T; x.moveTo(X + r, Y); x.arc(X, Y, r, 0, 7); } x.fill();
  }
  return { draw, still() { draw(...last); const c = document.createElement('canvas'); c.width = canvas.width; c.height = canvas.height; c.getContext('2d').drawImage(canvas, 0, 0); return c; }, end() { gl?.getExtension('WEBGL_lose_context')?.loseContext(); } };
}

export function sketch(src, side = 720) {
  const k = Math.min(1, side / Math.max(src.width, src.height)), w = Math.round(src.width * k), h = Math.round(src.height * k), c = document.createElement('canvas'); c.width = w; c.height = h; const x = c.getContext('2d', { willReadFrequently: true }); x.drawImage(src, 0, 0, w, h); const im = x.getImageData(0, 0, w, h), d = im.data, n = w * h, L = new Float32Array(n); for (let i = 0; i < n; i++) L[i] = d[i * 4] * .3 + d[i * 4 + 1] * .59 + d[i * 4 + 2] * .11;
  const blur = (a, r) => { const go = (s, W, H, ix) => { const o = new Float32Array(n); for (let y = 0; y < H; y++) { let q = 0; for (let i = -r; i <= r; i++) q += s[ix(Math.min(W - 1, Math.max(0, i)), y)]; for (let i = 0; i < W; i++) { o[ix(i, y)] = q / (2 * r + 1); q += s[ix(Math.min(W - 1, i + r + 1), y)] - s[ix(Math.max(0, i - r), y)]; } } return o; }; return go(go(a, w, h, (i, y) => y * w + i), h, w, (i, y) => i * w + y); };
  const fine = blur(L, 1), wide = blur(blur(L, 4), 4), soft = [0, 1, 2].map(j => { const a = new Float32Array(n); for (let i = 0; i < n; i++) a[i] = d[i * 4 + j]; return blur(blur(a, 7), 7); });
  for (let y = 0; y < h; y++) for (let X = 0; X < w; X++) {
    const i = y * w + X, line = Math.min(1, Math.max(0, (wide[i] - fine[i] - 3) / 20)), dark = 1 - wide[i] / 255, hatch = (dark > .58 && (X + y) % 6 < 1.5 ? .34 : 0) + (dark > .76 && (X - y + 6e3) % 7 < 1.5 ? .3 : 0), ink = Math.min(1, line * .95 + hatch), e = Math.min(X, y, w - 1 - X, h - 1 - y) / (Math.min(w, h) * .14) + (Math.sin(X * .05) + Math.sin(y * .063 + 2)) * .13, f = Math.max(0, Math.min(1, e));
    for (let j = 0; j < 3; j++) { const q = Math.round(soft[j][i] / 36) * 36, wash = 255 - (255 - Math.min(255, q * 1.08 + 22)) * .52 * f; d[i * 4 + j] = wash * (1 - ink * f) + [58, 38, 34][j] * ink * f; } d[i * 4 + 3] = 255;
  }
  x.putImageData(im, 0, 0); return c;
}

/** white becomes see-through: the colour stays the same on white paper, and takes the tone of any other paper */
export function inkOnly(im, side = 900) {
  const k = Math.min(1, side / Math.max(im.width, im.height)), w = Math.round(im.width * k), h = Math.round(im.height * k), c = document.createElement('canvas'); c.width = w; c.height = h; const x = c.getContext('2d', { willReadFrequently: true }); x.drawImage(im, 0, 0, w, h); const p = x.getImageData(0, 0, w, h), d = p.data;
  const edge = []; for (let i = 0; i < w; i += 5) edge.push(i * 4, ((h - 1) * w + i) * 4); for (let j = 0; j < h; j += 5) edge.push(j * w * 4, (j * w + w - 1) * 4); const white = [0, 1, 2].map(j => { const v = edge.map(i => d[i + j]).sort((a, b) => a - b); return Math.max(205, Math.min(250, v[Math.floor(v.length * .6)] - 4)); });   // the paper it was drawn on is seldom quite white
  for (let i = 0, y = 0; y < h; y++) for (let X = 0; X < w; X++, i += 4) { const r = Math.min(1, d[i] / white[0]), g = Math.min(1, d[i + 1] / white[1]), b = Math.min(1, d[i + 2] / white[2]), a = 1 - Math.min(r, g, b), f = Math.min(1, Math.min(X, y, w - 1 - X, h - 1 - y) / (Math.min(w, h) * .07)); if (a > .004) { d[i] = (r - 1 + a) / a * 255; d[i + 1] = (g - 1 + a) / a * 255; d[i + 2] = (b - 1 + a) / a * 255; } d[i + 3] = a * f * 255; }
  x.putImageData(p, 0, 0); return c;
}
