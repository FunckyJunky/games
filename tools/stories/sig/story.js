// ==== The Signal-Man: what is special about this place
const OPEN=[[0,0,1,4.2],[0,0,27.5,4],[0,0,66.5,5.6],[1,0,56,4.4],[2,0,63,3.2]];
function flyStart(){}function flyStep(){}
function storyDots(B){if(B.pn!='cut')return;const cold=GC[2],warm=GW[0];
 // the hand before the eyes takes the sun away
 if(B.sunp){const k=B.Pm.shade||0;if(B.sun0==null)B.sun0=B.sunp[3];B.sunp[3]=B.sun0*(1-.62*k)}
 // the lamp itself
 {const k=(B.danger??1)*GW[1];dot(2.75,3.57,-17.05,.10,1.5*k,.1,1.5*k);dot(2.75,3.57,-17.03,.052,.9*k,.1,1.7*k)}
 // water that seeps and falls
 for(let i=0;i<70;i++){const u=rnd(i+3),v=rnd(i+50),q=(T*(.35+.3*u)+v*7)%1,s=i%2?1:-1,z=-19+28*rnd(i+90),x=s*(3.6-.35*u)-(s<0?0:.0),h=5.5*u+1.2;const d=Math.hypot(x-cam.x,z-cam.z);if(d>11||z>-7&&s>0)continue;dot(x,h*(1-q*q),z,.007,0,.02,.55*cold+.1)}
 // the version in which you believe it: the lamp has someone near it
 if(im>.3&&B.ghost){const q=.5+.5*Math.sin(T*.7);for(let i=0;i<90;i++){const v=rnd(i),w=rnd(i+9),y=v*1.75,r=(y>1.45?.10:.2-.03*y)*(w-.5)*2;dot(2.05+r+.01*Math.sin(T*3+i),y,-16.6+.06*Math.sin(i),.045,.0,0,.10*im*B.ghost*q)}}}
function storyDraw(){}

// soft clouds: from the funnel, and the vapour that climbs out of the trench
function puff(U,x,y,z,r,w,c){P_halo.set({uP:[x,y,z,r],uL:[w,c],uHard:0});gl.drawArrays(gl.TRIANGLE_STRIP,0,4)}
function storyAir(U){const B=BK,k=B.Pm.train??9,cold=GC[2],warm=GW[0],W=GW[1];if(!B.steam&&!(k>-.6&&k<1.5))return;gl.enable(gl.BLEND);gl.blendFuncSeparate(gl.ONE,gl.ONE_MINUS_SRC_COLOR,gl.ZERO,gl.ONE);gl.depthMask(false);gl.bindVertexArray(VAO0);P_halo.set({...U,uFlat:0});
 if(k>-.6&&k<1.5)for(let i=0;i<70;i++){const a=(i/70+T*.31)%1,z=3.5+60*k-a*30,e=Math.max(0,z-13);if(z<-20)continue;const w=.3+a*2.2,f=Math.min(1,a*9)*(1-a);puff(U,e*e*.075+w*(rnd(i)-.5)*1.3,3.9+a*6*(.55+.6*rnd(i+20)),z+w*(rnd(i+40)-.5),.55+2.0*a,.10*f*W+(a>.55?.22*f*warm:0),.42*f*(cold+.25))}
 if(B.steam)for(let i=0;i<46;i++){const a=(i/46+T*.045)%1,f=(1-a)*Math.min(1,a*4)*B.steam;puff(U,-2+12*rnd(i)+a*2.5,6+a*7,-19+27*rnd(i+30),1.1+2.2*a,.13*f*warm,.12*f*cold)}
 gl.depthMask(true);gl.disable(gl.BLEND)}
