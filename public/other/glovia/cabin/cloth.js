// cloth.js: patterns for clothes, drawn in the shader: hearts, daisies, dots, stripes, knitting and stitches. Everything goes by where a point lies on her body in the model (vP),
// so a pattern runs on from one piece of cloth to the next. Used by suits.js (the dolls) and tory.js.
export const PAT = `
float sl(float d){float w=max(fwidth(d),1e-5);return smoothstep(-w,w,d);}
float heart(vec2 p){p.x=abs(p.x);p.y+=.52;if(p.y+p.x>1.)return .3536-length(p-vec2(.25,.75));vec2 a=p-vec2(0.,1.),b=p-.5*max(p.x+p.y,0.);return -sqrt(min(dot(a,a),dot(b,b)))*sign(p.x-p.y);}
float daisy(vec2 p){float a=atan(p.y,p.x),r=length(p);return .3+.12*cos(a*6.)-r;}
vec2 cell(vec2 q){float r=floor(q.y);q.x+=.5*mod(r,2.);return fract(q)-.5;}
// round her waist: n patches in a circle, h high; round a leg; along a sleeve
vec2 torso(vec3 p,float n,float h){return vec2(atan(p.x,p.z+.01)/6.28318*n,p.y/h);}
vec2 leg(vec3 p,float cx,float n,float h){return vec2(atan(abs(p.x)-cx,p.z+.02)/6.28318*n,p.y/h);}
vec2 sleeve(vec3 p,float cy,float n,float h){return vec2(abs(p.x)/h,atan(p.y-cy,p.z+.034)/6.28318*n);}
float knit(vec2 q){float f=max(fwidth(q.x),fwidth(q.y));vec2 c=vec2(fract(q.x)-.5,q.y+abs(fract(q.x)-.5)*1.1);return 1.-(.2*smoothstep(.2,.5,abs(c.x))+.13*smoothstep(.25,.5,abs(fract(c.y)-.5)))*(1.-smoothstep(.25,.7,f));}
`;
