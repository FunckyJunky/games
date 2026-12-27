/* the time machine of today: tm_draw(t, w). t = her story in seconds, w = the clock of the world: it goes on while she pauses */
static void sign(float t,float den){ /* enamel station sign */
 int y=100,x=42;rect(x+14,y+34,4,76,0x141a2c);rect(x+138,y+34,4,76,0x141a2c);rect(x+15,y+34,1,76,0x404f69);rect(x+139,y+34,1,76,0x404f69);
 rect(x-3,y-3,162,44,0x0c1524);rect(x-2,y-2,160,42,0xe8e4d4);rect(x+1,y+1,154,36,0x1a2f63);for(int i=0;i<154;i++)put(x+1+i,y+1,0x3d5a9c);rect(x+4,y+4,20,1,0x5c7cc0);
 T("HELDER",120-tlen("HELDER",2)/2,y,2,0xf4f0e0);(void)t;
 if(den>0){int dw=tlen("DEN",2),a=120-dw/2-7;rect(a-3,y-45,dw+20,36,0x0c1524);rect(a-2,y-44,dw+18,34,0xe8e4d4);rect(a,y-42,dw+14,30,0x1a2f63);title("DEN",2,120-dw/2,y-43,0x9fb0d8,1);
  int L=(dw+22)*cl((den-.3f)*1.5f,0,1);for(int i=0;i<L;i++){int Y=y-18-i*20/(dw+22);rect(a-4+i,Y,2,4,0xd6493a);put(a-4+i,Y+4,0x3b1016);}}
}
static void chart(float t,float t0){float q=t-t0;
 float z=.76f+.44f*ss(.2f,3.0f,q);float cx=120+(112-120)*ss(.2f,3.0f,q),cy=139+(152-139)*ss(.2f,3.0f,q);
 #define MX(lon) ((((lon)-4.2f)*120-cx)*z+120)
 #define MY(lat) (((53.6f-(lat))*198.6f-cy)*z+100)
 for(int y=0;y<202;y++)for(int x=0;x<W;x++){int mx=floorf((x-120)/z+cx),my=floorf((y-100)/z+cy);int L=(mx>=0&&my>=0&&mx<240&&my<278)?nl[my][mx]:(mx>=240||(my>=278&&mx>28));
  float n=fbm(x*.03f,y*.03f);
  int edge=0;for(int k=1;k<=6&&!edge;k++){int a=floorf((x-120+k)/z+cx),b=floorf((x-120-k)/z+cx),c=floorf((y-100+k)/z+cy),d=floorf((y-100-k)/z+cy);
   #define NN(X,Y) (((X)>=0&&(Y)>=0&&(X)<240&&(Y)<278)?nl[Y][X]:((X)>=240||((Y)>=278&&(X)>28)))
   if(NN(a,my)!=L||NN(b,my)!=L||NN(mx,c)!=L||NN(mx,d)!=L)edge=k;}
  if(L){float v=8.2f+n*2-(edge&&edge<3?1.2f:0);u32 c=rp(SEP,12,v,x,y);if(edge==1)c=0x46301f;put(x,y,c);}
  else{static const u32 S2[8]={0x1b3040,0x24455a,0x35596a,0x4a7079,0x628887,0x7f9f94,0x9fb5a0,0xc4cbae};float v=2.6f+n*1.6f;if(edge==2||edge==5)v+=1.8f;v+=((y+(int)(2*sinf(x*.12f+(q+AMB)*1.5f)))%9==0&&((x/7+y/9)&1))?1.0f:0;put(x,y,rp(S2,8,v,x,y));}}
 /* a barge crossing */
 {int bx=MX(5.30f)+6*sinf((q+AMB)*.25f)+q*1.4f,by=MY(52.78f)+(int)(sinf((q+AMB)*2));rect(bx-6,by,13,2,0x33191a);rect(bx-4,by+2,9,1,0x33191a);for(int i=0;i<13;i++){put(bx,by-1-i,0x33191a);for(int k=1;k<(13-i)/2+1;k++)put(bx+k,by-2-i,0xf4ead0);}}
 float d=ss(5.0f,7.6f,q);float x0=MX(5.06f),y0=MY(52.945f),x1=MX(5.385f),y1=MY(53.105f);
 for(int i=0;i<=80*d;i++){float s=i/80.f;if((i/4)&1)continue;int X=x0+(x1-x0)*s,Y=y0+(y1-y0)*s;rect(X-1,Y-1,3,3,0x33191a);rect(X,Y-1,2,2,0xd6493a);}
 float p=ss(2.2f,3,q);int hx=MX(4.76f),hy=MY(52.955f);if(p>.5f){rect(hx-2,hy-2,5,5,0x33191a);rect(hx-1,hy-1,3,3,0xd6493a);}
 title("Helder",1,(int)cl(hx-tlen("Helder",1)/2-6,3,200),hy-22,0xfff0dc,p);title("ZUIDERZEE",1,MX(5.36f)-tlen("ZUIDERZEE",1)/2-6,MY(52.62f)-8,0xfff0dc,p);title("start: januari 1927",1,-1,10,0xf6c561,ss(5.4f,6.1f,q));
 for(int i=0;i<W;i++){put(i,0,0x33191a);put(i,201,0x33191a);}}
static void rewindfx(float t,float a,float b){ /* year wheel */
 float p=cl((t-a)/(b-a),0,1);p=p*p*(3-2*p);int y=(int)roundf(2026-100*p);int w=numw(y);int X=(W-w)/2,Y=74;
 for(int j=-10;j<44;j++)for(int i=-34;i<34+w;i++){int x=X+i,yy=Y+j;put(x,yy,0x0a0e1a);}
 for(int i=-34;i<34+w;i++){put(X+i,Y-10,0xd98d3c);put(X+i,Y+43,0xd98d3c);}
 num(y,X,Y,0xfff0dc,1,1);
 for(int s=0;s<2;s++){float cx=s?X+w+16:X-18,cy=Y+16;for(int k=0;k<8;k++){float A=-(p*26)*(s?-1:1)+k*.7854f;for(int r=6;r<11;r++)put(cx+r*cosf(A),cy+r*sinf(A),0xd98d3c);}for(int k=0;k<40;k++){put(cx+7*cosf(k*.157f),cy+7*sinf(k*.157f),0xf6c561);put(cx+3*cosf(k*.157f),cy+3*sinf(k*.157f),0x9a5a2c);}}}
static void ftm(float t){
 float loud=aenv[(int)(t*30)<na?(int)(t*30):na-1];
 if(t<20.9f||t>45.5f){
  float a=5.4f,b=9.2f,st=t+4;OLD=0;float sp=0;
  if(t>=a&&t<b){float p=(t-a)/(b-a);st=a+4-(ss(0,1,p))*16+20;st=floorf(st*12)/12;OLD=p>.55f;sp=ss(.12f,.6f,p);}
  else if(t>=b&&t<21){OLD=1;st=t+12;sp=1;}
  else if(t>45.5f){sp=1-ss(47.6f,49.4f,t);OLD=t<48.5f;st=t+6;}
  scene(st+AMB,loud,.95f);
  if(t>=a&&t<b){float p=(t-a)/(b-a);int d=sinf(p*3.14f)*4;for(int y=0;y<202;y++)if(((y+(int)((t+AMB)*60))%34)<3)for(int x=0;x<W;x++){u8*q=fb[y][x];q[0]=q[0]*.7f+60;q[1]=q[1]*.7f+50;q[2]=q[2]*.7f+36;}(void)d;}
  if(sp>0)sepia(t+AMB,sp);
  if(t<a){title("TIJDMACHINE",2,-1,34,0xfff0dc,io(t,.7f,5.2f));title("26 december",1,-1,16,0xf6c561,io(t,.5f,5.2f));}
  if(t>=a&&t<b+.3f)rewindfx(t,a,b-.5f);
  if(t>9.4f&&t<21){title("zondag 26 december",1,-1,8,0xf8eacb,io(t,9.8f,15.1f));float p=io(t,9.8f,15.1f);if(p>0)num(1926,(W-numw(1926))/2,26,0xf8eacb,p,1);title("de hele dag vorst",1,-1,0,0xf8eacb,io(t,15.6f,20.9f));title("max -1,3\177   min -4,5\177",1,-1,16,0xead3a9,io(t,16.4f,20.9f));}
  if(t>45.5f)title("Tot morgen",2,-1,16,0xfff0dc,io(t,50.1f,54.6f));
  if(t>20)fade(t<21?1-ss(20.4f,20.9f,t):ss(45.5f,46.1f,t));
 }else if(t<26.7f){street(t+AMB);sepia(t+AMB,1);sign(t,t<23.0f?0:.001f+ss(23.6f,25.2f,t)*1.1f);fade(fminf(ss(20.9f,21.4f,t),1-ss(26.2f,26.7f,t)));}
 else if(t<36){chart(t,26.7f);fade(fminf(ss(26.7f,27.2f,t),1-ss(35.5f,36,t)));}
 else{fuji(t+AMB);sepia(t+AMB,.45f);title("Japan",2,-1,8,0xfff0dc,io(t,37.2f,44.9f)*0+io(t,37.2f,39.6f));title("keizer Hirohito, 25 jaar",1,-1,166,0xfff0dc,io(t,39.6f,45.2f));fade(fminf(ss(36,36.5f,t),1-ss(45,45.5f,t)));}
 fade(fminf(ss(0,1.1f,t),1-ss(53.6f,54.7f,t)));}
static void tm_draw(float t,float w){AMB=w-t;ftm(fminf(t,54.9f));}
/* moments without words at the start of a part: while she is silent the picture may run on to the second number */
static const float TMFREE[][2]={{0,1.1f},{5.3f,9.25f},{20.4f,21.4f},{26.2f,27.2f},{35.5f,36.5f},{45,46.1f},{-1,0}};
