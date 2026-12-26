/* the documentary of today: dc_draw(t), t = seconds in the sound */
#define WN 13
static const float WM[WN]={0.000f,7.260f,16.752f,20.675f,27.184f,31.182f,33.562f,39.442f,52.861f,63.278f,69.767f,74.256f,82.456f},WS[WN]={0.000f,4.850f,13.300f,16.570f,20.030f,22.950f,25.900f,29.430f,40.730f,48.430f,53.630f,57.800f,64.000f};
/* sound time -> picture time (only for this film: its pictures were made before its sound) */
static float dsc(float t){for(int i=1;i<WN;i++)if(t<WM[i])return WS[i-1]+(WS[i]-WS[i-1])*(t-WM[i-1])/(WM[i]-WM[i-1]);return 64;}
static void meter(float t,float t0){float q=t-t0;
 for(int y=0;y<202;y++)for(int x=0;x<W;x++){float v=1.6f+(((x+4)%30)<2?-.9f:0)+(ns(x*.5f,y*.03f)-.5f)*2.2f+3.2f*expf(-((x-190)*(x-190)+(y-10)*(y-10))/9000.f);if(y>172)v=3.0f-(y-172)*.06f+(ns(x*.06f,y*.9f)-.5f)*2;if(y==172)v=5;put(x,y,rp(LND,8,v,x,y));}
 /* window with plume far away */
 rect(8,28,54,74,0x120d14);for(int y=0;y<68;y++)for(int x=0;x<48;x++){float v=4+5*y/68.f;float e=(x-25-3*sinf(y*.1f-q))/(3+(56-y)*.22f);if(y<56&&e*e<1)put(11+x,31+y,rp(ASH,9,3+(fbm(x*.12f,(y+q*8)*.12f)-.5f)*7,x,y));else put(11+x,31+y,y>57?rp(SEA,11,3,x,y):rp(SKY,12,v,x,y));}rect(34,31,2,68,0x120d14);rect(11,63,48,2,0x120d14);
 float cx=146,cy=94,R=62;
 for(int y=cy-R-9;y<=cy+R+9;y++)for(int x=cx-R-9;x<=cx+R+9;x++){float dx=x+.5f-cx,dy=y+.5f-cy,r=sqrtf(dx*dx+dy*dy);if(r>R+8)continue;float li=(-dx*.6f-dy*.8f)/r;
  if(r>R){float k=(r-R)/8;float v=3.6f+li*2.6f*sinf(k*3.14f)+(k>.4f&&k<.6f?1:0);put(x,y,rp(LND,8,v,x,y));}
  else if(r>R-2)put(x,y,0x241a1f);else{float v=6.6f-.9f*(r/R)+li*.4f+(ns(x*.1f,y*.1f)-.5f)*.7f;u32 c=rp(LND,8,v,x,y);if(li>.2f&&fabsf(dx*.8f-dy*.6f+18)<4&&r<R-8)c=0xfaf0d0;put(x,y,c);}}
 for(int k=0;k<=30;k++){float A=2.36f+k*4.71f/30;for(float r=(k%5?R-10:R-15);r<R-5;r+=.5f){int X=cx+cosf(A)*r,Y=cy+sinf(A)*r;put(X,Y,k>23?0xb93a1e:0x241a1f);if(!(k%5))put(X+1,Y,k>23?0xb93a1e:0x241a1f);}}
 dialcode();
 float hit=q-3.0f;float p=.18f+.012f*sinf(q*3);if(hit>0)p=.18f+.74f*(1-expf(-hit*5)*cosf(hit*13))+.018f*sinf(hit*21)*expf(-hit*.6f);
 float A=2.36f+cl(p,0,1.02f)*4.71f;for(float r=-12;r<R-9;r+=.4f){float w=r<0?2.4f:1.8f-r/(R)*1.0f;for(float s=-w;s<=w;s+=.5f){int X=cx+cosf(A)*r-sinf(A)*s,Y=cy+sinf(A)*r+cosf(A)*s;put(X+1,Y+2,0x7e643f);}}
 for(float r=-12;r<R-9;r+=.4f){float w=r<0?2.4f:1.8f-r/(R)*1.0f;for(float s=-w;s<=w;s+=.5f)put(cx+cosf(A)*r-sinf(A)*s,cy+sinf(A)*r+cosf(A)*s,s<0?0x7a1f1c:0xb93a1e);}
 disc(cx,cy,5,5,LND,8,4,2.4f);
 title("Batavia, 160 km",1,-1,6,0xfccb62,io(t,t0+.6f,t0+9.2f));title("172 decibel",2,-1,162,0xfff2c0,io(t,25.9f,t0+9.2f));}
static void fdc(float t){float tl=0;
 if(t<4.8f){float r=fmodf(t*.55f,3.14f);globe(t,120,104,74,-6,80+t*5,t>.8f?fmodf((t-.8f)*.62f,3):0,0,0);title("DE GROTE KNAL",1,-1,8,0xfff2c0,io(t,.6f,4.7f));(void)r;tl=fminf(ss(0,1,t),1-ss(4.3f,4.8f,t));}
 else if(t<20){float bm=t-16.57f;volcano(t,bm,0);
  if(bm>0&&bm<2.6f){float a=3.4f*expf(-bm*1.3f);shake(roundf(a*sinf(bm*37)),roundf(a*cosf(bm*31)));}
  title("27 augustus 1883",1,-1,8,0xfccb62,io(t,5.2f,12.8f));title("Krakatau",2,-1,24,0xfff2c0,io(t,11.4f,16.4f));
  float m=io(t,8.7f,13.4f);if(m>0){int X=8,Y=96;for(int y=0;y<74;y++)for(int x=0;x<104;x++){if((B4[y&3][x&3]+.5f)/16>m)continue;int sx=x*2+16,sy=y*2+10;int L=sun[sy][sx]|sun[sy+1][sx+1];put(X+x,Y+y,(x==0||y==0||x==103||y==73)?0xfccb62:L?rp(LND,8,4.6f+(ns(x*.2f,y*.2f)-.5f)*2,x,y):rp(NAV,8,3.0f,x,y));}
   int kx=((105.42f-103.5f)*48-16)/2,ky=((-4.5f+6.10f)*48.3f-10)/2;if(m>.7f)dot(X+kx,Y+ky,0xe5682a,t);title("Sumatra",1,X+4,Y+3,0xfff0dc,m);title("Java",1,X+68,Y+52,0xfff0dc,m);}
  tl=fminf(ss(4.8f,5.3f,t),1-ss(19.5f,20,t));}
 else if(t<29.4f){meter(t,20);if(t>23&&t<24.2f){float a=2*expf(-(t-23)*3);shake(roundf(a*sinf(t*40)),0);}tl=fminf(ss(20,20.5f,t),1-ss(28.9f,29.4f,t));}
 else if(t<40.7f){float p=ss(29.8f,31.4f,t)*.0f+cl((t-30.0f)/5.0f,0,1);float ang=p*.7535f;float lon=105.4f-ss(29.6f,33.5f,t)*21;float R=76+44*ss(29.6f,32.5f,t);
  globe(t,120,102,R,-13,lon,ang,0,1);int x,y;if(proj(-6.1f,105.4f,120,102,R,-13,lon,&x,&y)){dot(x,y,0xe5682a,t);title("KRAKATAU",1,(int)cl(x-tlen("KRAKATAU",1)/2-8,2,232-tlen("KRAKATAU",1)),y-24,0xfff0dc,ss(30,30.7f,t));}
  if(proj(-19.7f,63.4f,120,102,R,-13,lon,&x,&y)){dot(x,y,0xa6cdd2,t);title("Rodrigues",1,x-22<4?4:x-22,y+8,0xfff0dc,ss(31.2f,31.9f,t));}
  float pp=io(t,30.2f,40.4f);if(pp>0){int v=((int)(4800*p))/10*10;int w=numw(v)+8+tlen("km",2);int X=num(v,(W-w)/2,6,0xfff2c0,pp,1);title("km",2,X+8,6,0xfccb62,pp);}
  tl=fminf(ss(29.4f,29.9f,t),1-ss(40.2f,40.7f,t));}
 else if(t<48.4f){float p=cl((t-41.0f)/6.8f,0,1);float tot=.7535f+p*(6.2832f*3.15f-.7535f);float m=fmodf(tot,6.2832f);float an=m<3.1416f?m:6.2832f-m;
  globe(t,120,112,80,-8+6*sinf(t*.5f),84-(t-40.7f)*42,an,0,0);int n=1+(int)(tot/6.2832f);if(n>3)n=3;float pp=io(t,43.2f,48.3f);if(pp>0){int w=numw(n)+8+tlen("keer",2);int X=num(n,(W-w)/2,-2,0xfff2c0,pp,1);title("keer",2,X+8,-2,0xfff2c0,pp);title("om de aarde",1,-1,184,0xfccb62,pp);}
  tl=fminf(ss(40.7f,41.2f,t),1-ss(47.9f,48.4f,t));}
 else if(t<53.6f){volcano(t,0,2);title("meer dan",1,-1,22,0xfad28a,io(t,49.6f,53.3f));title("36.000 mensen",2,-1,40,0xfff0dc,io(t,49.6f,53.3f));tl=fminf(ss(48.4f,49.2f,t),1-ss(52.9f,53.6f,t));}
 else{volcano(t,0,3);title("Anak Krakatau",2,-1,14,0xfff0dc,io(t,57.8f,62.8f));tl=fminf(ss(53.6f,54.3f,t),1-ss(62.6f,63.8f,t));}
 fade(tl);}
static void dc_draw(float t){fdc(fminf(dsc(t),63.9f));}
