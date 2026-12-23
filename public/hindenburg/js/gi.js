// Light that has bounced: worked out beforehand by tools/hindenburg/gi.py on a grid of points in the passenger decks and the control car.
// Each point knows how much lamp light and window light reaches it, in which colour and mainly from where, and what part of the lamps it can see.
// Every surface in there takes its soft light from this grid instead of one flat fill, so there is shade under the tables and the carpet colours the walls.
import * as THREE from 'three'; import { keelY, Y0 } from './core.js';
class Shared extends THREE.Data3DTexture { clone() { return this; } }
const W = 102, H = 20, D = 202, data = new Uint8Array(W * H * D * 4), T = new Shared(data, W, H, D); T.format = THREE.RGBAFormat; T.minFilter = T.magFilter = THREE.LinearFilter; T.unpackAlignment = 1; T.needsUpdate = true;
export const gi = { L: { x: 1, y: 1, z: 1, w: 0 }, S: { x: 1, y: 1, z: 1, w: .55 } }; // L: lamps on the decks, lamps in the car, window light, switched on; S: colour of the daylight, shine
const U = { giT: { value: T }, giL: { value: gi.L }, giS: { value: gi.S } }; Object.assign(THREE.ShaderLib.standard.uniforms, U); Object.assign(THREE.ShaderLib.physical.uniforms, U);
const C = THREE.ShaderChunk, put = (k, a, b) => { if (!C[k].includes(a)) return console.warn('gi: no place in', k); C[k] = C[k].replace(a, b); };
const fresh = new URLSearchParams(location.search).get('fresh'); // ?fresh=1234 measures the first visit: no shader comes from the browser's cache
if (fresh) C.common += `\nconst float FR${+fresh} = ${+fresh}.;\n`;
C.lights_physical_pars_fragment += `
#if defined( STANDARD ) && ! defined( GI_OFF )
#define GI_ON
uniform highp sampler3D giT; uniform vec4 giL, giS;
vec4 giG(vec3 g,float z){return texture(giT,(g+vec3(0.,0.,z))/vec3(${W}.,${H}.,${D}.));}
vec3 giSum(vec4 a,vec4 b,vec3 n){return a.rgb*a.rgb*12.566*max(.16,1.+2.*dot(b.xyz*2.-1.,n));}
void giAt(vec3 p,vec3 n,out vec3 e,out float w,out float v){ e=vec3(0.);w=0.;v=1.;if(giL.w<.5)return; vec3 lo,st,N;float z0,lk; if(p.x<190.){lo=vec3(173.,4.45,-12.);st=vec3(.3,.25,.3);N=vec3(51.,20.,81.);z0=0.;lk=giL.x;w=smoothstep(172.93,173.,p.x)*smoothstep(188.08,188.,p.x)*smoothstep(4.3,4.36,p.y)*smoothstep(9.3,9.2,p.y)*smoothstep(12.3,11.8,abs(p.z));}
else{lo=vec3(199.6,2.95,-1.9);st=vec3(.2);N=vec3(51.,13.,20.);z0=162.;lk=giL.y;w=smoothstep(199.4,199.8,p.x)*smoothstep(209.8,209.5,p.x)*smoothstep(2.7,2.84,p.y)*smoothstep(5.5,5.3,p.y)*smoothstep(2.1,1.8,abs(p.z));}
if(w<=0.)return; vec3 g=clamp((p+n*.13-lo)/st+.5,vec3(.5),N-.5);vec4 a=giG(g,z0),b=giG(g+vec3(N.x,0.,0.),z0),c=giG(g,z0+N.z),d=giG(g+vec3(N.x,0.,0.),z0+N.z);e=giSum(a,b,n)*lk+giSum(c,d,n)*giL.z*giS.rgb;v=mix(1.,smoothstep(.02,.92,a.a),w);}
#endif
`;
put('lights_fragment_begin', 'IncidentLight directLight;', `#ifdef GI_ON
vec3 giE; float giW, giV; { mat3 iv=transpose(mat3(viewMatrix)); giAt(iv*(-vViewPosition)+cameraPosition,normalize(iv*geometryNormal),giE,giW,giV); }
#endif
IncidentLight directLight;`);
put('lights_fragment_begin', `getPointLightInfo( pointLight, geometryPosition, directLight );`, `getPointLightInfo( pointLight, geometryPosition, directLight );
		#if defined( GI_ON ) && ( ! defined( USE_SHADOWMAP ) || ( UNROLLED_LOOP_INDEX >= NUM_POINT_LIGHT_SHADOWS ) )
		directLight.color *= giV;
		#endif`);
const both = (...L) => L.flatMap(([a, b]) => [[a, b, 1], [a, b, -1]]), ROOM = [...both([66, 68.6], [68.8, 71.4], [159, 161.6], [161.8, 164.4], [164.6, 167.2], [167.4, 170], [209.5, 212.1], [212.4, 215]), [215.3, 217.9, 1], [215.6, 218.6, -1], [199.8, 203.6, 1], [199.8, 203.2, -1], [144.6, 150.6, -1], [151.5, 155.3, -1]]; // rooms beside the walkway, as in keel.js
// the map cuts deeper where there are rooms, so that one looks into them and not at the corridor's wall (only the map uses two clipping planes)
C.clipping_planes_fragment += `
#if NUM_CLIPPING_PLANES > 1
{ vec3 q=transpose(mat3(viewMatrix))*(-vClipPosition)+cameraPosition;float d=-q.z*sign(cameraPosition.z);
if(q.x>172.5&&q.x<188.5&&(abs(q.x-172.9)<.4||abs(q.x-188.1)<.4)&&q.y>4.44&&q.y<6.5&&d<4.5)discard; // the bulkheads, where the walkway goes through them into the deck
if(q.x>172.9&&q.x<188.1){if(q.y>4.44&&q.y<9.35&&d<(q.y>6.72?5.46:.66))discard;} // the corridor keeps its floor
${ROOM.map(([a, b, s]) => `else if(q.x>${(a - .03).toFixed(2)}&&q.x<${(b + .03).toFixed(2)}&&cameraPosition.z*${s}.<0.&&d<.64&&q.y>${(keelY((a + b) / 2) + Y0 - .5).toFixed(3)}&&q.y<${(keelY((a + b) / 2) + Y0 + 2.2).toFixed(3)})discard;`).join('\n')} // in front of a room neither its wall nor the sloping walkway: one sees its own level floor
else if(q.x>58.&&q.y<14.&&d<.64&&d>.452&&!(q.x>199.&&q.x<210.&&q.y<5.45))discard; }
#endif
`;
C.lights_fragment_end = `#if defined( GI_ON ) && defined( RE_IndirectDiffuse )
irradiance = mix( irradiance, giE, giW );
#if defined( USE_ENVMAP ) && defined( STANDARD ) && defined( ENVMAP_TYPE_CUBE_UV )
iblIrradiance *= 1. - giW;
#endif
#if defined( RE_IndirectSpecular )
radiance *= mix( 1., clamp( dot( giE, vec3( .33 ) ) * giS.w, .02, 1.8 ), giW );
#endif
#endif
` + C.lights_fragment_end;
put('lights_pars_begin', 'max( pow( lightDistance, decayExponent ), 0.01 )', '( pow( lightDistance, decayExponent ) + .06 )'); // a lamp is a globe, not a point: no burnt spot beside it
const cache = {}; let want = '';
export async function giLoad(url) { want = url; const u = url.split('?')[0]; try { cache[u] ||= (async () => new Uint8Array(await new Response((await fetch(url)).body.pipeThrough(new DecompressionStream('gzip'))).arrayBuffer()))(); const d = await cache[u]; if (want != url || d.length != W * H * D * 4) return; const q = W * H * D; for (let i = 0; i < q; i++) { data[i * 4] = d[i]; data[i * 4 + 1] = d[q + i]; data[i * 4 + 2] = d[2 * q + i]; data[i * 4 + 3] = d[3 * q + i]; } T.needsUpdate = true; gi.L.w = 1; } catch (e) { console.warn('gi', e.message); } }
