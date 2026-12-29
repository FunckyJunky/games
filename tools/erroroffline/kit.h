/* kit.h - the paint box: ramps, maps, worlds and effects that every day may use. */
#include "base.h"
static u8 cap[96][38][240];static float cs[96],ce[96],ct[96][20];static int cn[96],nc;
static u8 land[720][1440],nl[278][240],sun[169][240];
static float aenv[2400];static int na;
static u8 bk[H][W][3];
static float io(float t,float a,float b){return cl(ss(a,a+.7f,t)-ss(b-.7f,b,t),0,1);}
static const u32 SEP[12]={0x140d0a,0x21160f,0x322216,0x46301f,0x5d412a,0x765537,0x8f6b46,0xa98459,0xc29f70,0xd8b98b,0xead3a9,0xf8eacb};
static float AMB=0;
static void sepia(float t,float amt){
 for(int y=0;y<202;y++)for(int x=0;x<W;x++){if((B4[y&3][x&3]+.5f)/16>amt)continue;u8*p=fb[y][x];float l=(p[0]*.35f+p[1]*.5f+p[2]*.15f)/255.f;
  float dx=(x-120)/150.f,dy=(y-100)/125.f;float v=powf(l,.78f)*13.0f-.2f-2.2f*(dx*dx+dy*dy);u32 c=rp(SEP,12,v,x,y);put(x,y,c);}
 int k=(int)(t*7);if(amt>.6f){for(int i=0;i<2;i++)if(hf(k/3,i)>.6f){int x=hf(k/3,i+9)*240+(hf(k,i)>.5f);for(int y=0;y<202;y++)if(ns(y*.05f,k/3+i)>.42f)put(x,y,0xa98459);}
  for(int i=0;i<3;i++)if(hf(k,i+40)>.5f){int x=hf(k,i+50)*236,y=hf(k,i+60)*196;put(x,y,0x21160f);put(x+1,y,0x21160f);put(x+1,y+1,0x21160f);}}}
static void panel(float t,float end){
 for(int y=202;y<H;y++)for(int x=0;x<W;x++)put(x,y,y==202?0x323f58:y==203?0x141a2c:0x0c1120);
 for(int i=0;i<nc;i++)if(t>=cs[i]&&t<ce[i])for(int y=0;y<36;y++)for(int x=0;x<W;x++){int w=cap[i][y+1][x];if(w&&203+y<239)put(x,203+y,t>=ct[i][w-1]-.05f?0xfff0dc:0x51617a);}
 int pw=t/end*240;for(int x=0;x<W;x++)put(x,239,x<=pw?0xd98d3c:0x263148);}
static void fade(float f){if(f<1)for(int y=0;y<202;y++)for(int x=0;x<W;x++)if((B4[y&3][x&3]+.5f)/16>f)put(x,y,0x070a14);}
static void shake(int dx,int dy){memcpy(bk,fb,sizeof fb);for(int y=0;y<202;y++)for(int x=0;x<W;x++){int X=cl(x+dx,0,W-1),Y=cl(y+dy,0,201);memcpy(fb[y][x],bk[Y][X],3);}}
static void rect(int x,int y,int w,int h,u32 c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)put(x+i,y+j,c);}
/* ---- street with the station sign, 1926 ---- */
static const u32 BRK[7]={0x1b1016,0x33191a,0x552823,0x7a3b2c,0x9c5538,0xb97650,0xd29b72};
static void street(float t){float q=floorf(t*12)/12;
 for(int y=0;y<202;y++)for(int x=0;x<W;x++){float v=4.5f+4.6f*y/140.f+2.2f*(fbm(x*.02f+q*.05f,y*.06f)-.5f);float sx=x-196,sy=y-52,r=sqrtf(sx*sx+sy*sy);v+=r<10?5:3*expf(-(r-10)/22);put(x,y,rp(SKY,12,v,x,y));}
 /* back row of masts */
 for(int k=0;k<4;k++){int mx=18+k*61;for(int y=64;y<130;y++)put(mx,y,0x51617a);for(int i=-9;i<=9;i++){put(mx+i,78,0x51617a);if(abs(i)<7)put(mx+i,92,0x51617a);}for(int y=0;y<42;y++)if(y&1){put(mx-y/3,66+y,0x65748a);put(mx+y/3,66+y,0x65748a);}}
 int x0=-6;for(int k=0;k<6;k++){int w=38+(h2(k,1)%9),h=62+h2(k,2)%26,base=162,top=base-h;
  for(int y=top;y<base;y++)for(int x=0;x<w;x++){float v=3.3f+1.0f*hf(k,4)-(x<3?-1.1f:x>w-4?1.4f:0)+.5f*sinf(x*.12f);if((y%4)==0)v-=.8f;else if(((x+(y/4%2)*3)%6)==0)v-=.6f;v+=(ns((x0+x)*.2f,y*.2f)-.5f)*1.2f;put(x0+x,y,rp(BRK,7,v,x,y));}
  int st=w/2-4;for(int r=0;r*4<st;r++)for(int y=0;y<4;y++)for(int x=(h2(k,3)&1)?r*4:r*3+(y>1);x<w-((h2(k,3)&1)?r*4:r*3+(y>1));x++){float v=3.6f+(y==0?2:0)+(x<r*4+2?1:0);put(x0+x,top-4-r*4+y,rp(BRK,7,v,x,y));}
  for(int r=0;r<(h>74?3:2);r++)for(int c=0;c<3;c++){int wx=x0+4+c*(w-14)/2,wy=top+7+r*21;if(r==(h>74?2:1)&&c==1)continue;int lit=hf(k*7+r,c)>.45f;rect(wx-1,wy-1,9,13,0xd2c09c);rect(wx,wy,7,11,lit?0xf6c561:0x263148);rect(wx+3,wy,1,11,0xb3aea2);rect(wx,wy+4,7,1,0xb3aea2);if(!lit){put(wx+1,wy+1,0x65748a);put(wx+2,wy+1,0x65748a);}else rect(wx,wy+8,7,3,0xd98d3c);}
  rect(x0+w/2-4,base-19,9,19,0x141a2c);rect(x0+w/2-3,base-18,7,18,k&1?0x24455a:0x2a3f31);put(x0+w/2+2,base-9,0xf6c561);
  x0+=w;}
 for(int y=162;y<202;y++)for(int x=0;x<W;x++){float d=y-161;float z=60/d;float v=3.2f+(ns((x-120)*z*.12f+40,z*8)-.5f)*2.4f+1.6f*expf(-powf((x-196)/50.f,2));if(y<166)v=6;if(((int)(z*6))&1)v-=.5f;put(x,y,rp(PTH,8,v,x,y));}
 /* cyclist passes */
 {float cx=fmodf(q*26+100,330)-40;int gy=181;for(int w=0;w<2;w++)for(int a=0;a<28;a++){float A=a*6.2832f/28;put(cx+w*20+7*cosf(A),gy+7*sinf(A),0x141a2c);if(a%7==((int)(q*10))%7)for(int r=0;r<7;r++)put(cx+w*20+r*cosf(A),gy+r*sinf(A),0x51617a);}
  limb(cx,gy,cx+7,gy-10,1,0x141a2c,0x141a2c);limb(cx+7,gy-9,cx+17,gy-10,1,0x141a2c,0x141a2c);limb(cx+17,gy-13,cx+20,gy,1,0x141a2c,0x141a2c);limb(cx+9,gy,cx+17,gy-9,1,0x141a2c,0x141a2c);
  float p=q*7;limb(cx+7,gy-12,cx+12+2*cosf(p),gy-6+2*sinf(p),3,0x263148,0x404f69);limb(cx+12+2*cosf(p),gy-6+2*sinf(p),cx+9+3*cosf(p),gy+1+3*sinf(p),2,0x263148,0x404f69);
  limb(cx+7,gy-13,cx+11,gy-24,6,0x3b1624,0x7a262b);limb(cx+11,gy-22,cx+18,gy-14,2,0x3b1624,0x7a262b);disc(cx+13,gy-28,3.4f,3.6f,(const u32[]){0x6b4030,0xa86a4a,0xd89a6c,0xf0c090},4,1.7f,1);rect(cx+9,gy-33,8,3,0x1c2438);rect(cx+15,gy-31,4,1,0x1c2438);}
}

/* ---- old map ---- */

/* ---- Japan ---- */
static void fuji(float t){float q=floorf(t*12)/12;
 for(int y=0;y<202;y++)for(int x=0;x<W;x++){float v=3.6f+6.4f*powf(y/140.f,1.3f)+1.6f*(fbm(x*.018f+q*.03f,y*.09f)-.5f);float sx=x-168,sy=y-62,r=sqrtf(sx*sx+sy*sy);if(r<21)v=11.4f;else v+=2.4f*expf(-(r-21)/18);
   if(y>44&&y<120){float b=fbm(x*.02f+q*.06f+9,y*.16f);if(b>.60f)v+=1.6f;}put(x,y,rp(SKY,12,v,x,y));}
 for(int x=0;x<W;x++){float a=fabsf(x-104);float h=74*expf(-a/47.f)*1.12f;if(a<9)h=74*expf(-9/47.f)*1.12f+(ns(x*.6f,3)-.5f)*2;int top=140-h;for(int y=top;y<142;y++){float sn=h-(y-top);float line=74*1.12f*.56f+6*(ns(x*.22f,1)-.5f)*2.4f;int snow=(140-y)>line-3+((x%7)<3?-5:3);float v=snow?(x<104?8.4f:10.4f):(x<104?2.6f:4.2f);v+=(ns(x*.3f,y*.12f)-.5f)*2.0f;(void)sn;put(x,y,rp(SKY,12,v,x,y));}}
 for(int y=140;y<202;y++)for(int x=0;x<W;x++){float d=y-139,z=50/d;float w=sinf(z*7+q*1.3f+x*.02f)+.7f*(ns(x*.05f*z-q*.4f,z*6)-.5f)*2;float v=4.6f+w*.7f;float mr=74*expf(-fabsf(x-104)/47.f)*1.12f;if(d*1.6f<mr)v-=1.5f;v+=3.6f*expf(-powf((x-168)/(12+d*.4f),2))*cl(w+.5f,0,1);put(x,y,rp(SEA,11,v,x,y));}
 /* far shore pines */
 for(int x=0;x<W;x++){int h=3+5*ns(x*.16f,5);if(x<70||x>205)rect(x,141-h,1,h+1,0x1c2438);}
 /* torii on the water */
 {int x=40,y=122;u32 a=0x9c342d,b=0xd66c43,c=0x581c28;rect(x,y,5,56,a);rect(x,y,1,56,b);rect(x+37,y,5,56,a);rect(x+37,y,1,56,b);rect(x-4,y+11,50,4,a);rect(x-4,y+11,50,1,b);for(int i=-9;i<51;i++){int u=(int)(powf((i-21)/30.f,2)*4);rect(x+i,y-5-u,1,3,0x141a2c);rect(x+i,y-2-u,1,3,a);}rect(x+19,y+1,5,10,c);
  for(int j=0;j<22;j++)if((j+(int)(q*3))%3){int o=2*sinf(j*.8f+q*2);rect(x+o,y+57+j,5,1,0x581c28);rect(x+37+o,y+57+j,5,1,0x581c28);}}
 /* bare branch with first buds */
 {float w=1.5f*sinf(q*.9f);limb(240,8,196,24+w*.4f,4,0x141a2c,0x323f58);limb(198,23+w*.4f,150,20+w,2,0x141a2c,0x323f58);limb(212,18,186,42+w,2,0x141a2c,0x323f58);limb(172,21+w,156,34+w,1,0x141a2c,0x141a2c);
  int B[7][2]={{150,19},{160,22},{156,34},{186,42},{178,20},{195,33},{168,24}};for(int i=0;i<7;i++){rect(B[i][0]-1,B[i][1]+w,3,2,0xe08a8a);put(B[i][0],B[i][1]+w-1,0xf6c0b0);}}
}


static const u32 NAV[8]={0x05070f,0x0a1020,0x111b33,0x1a2a4a,0x274064,0x3a5c82,0x5f8aa6,0xa6cdd2};
static const u32 LND[8]={0x120d14,0x241a1f,0x3c2c28,0x5b4532,0x7e643f,0xa38752,0xc8ae70,0xe8d59c};
static const u32 LAV[7]={0x3b1016,0x7a1f1c,0xb93a1e,0xe5682a,0xf79b3a,0xfccb62,0xfff2c0};
static const u32 ASH[9]={0x0d0a12,0x1a151d,0x2a232b,0x3e343a,0x55484a,0x70605c,0x8f7c70,0xb19c88,0xd4c0a4};
static void ll(float lat,float lon,float*v){float a=lat*.0174533f,b=lon*.0174533f;v[0]=cosf(a)*sinf(b);v[1]=sinf(a);v[2]=cosf(a)*cosf(b);}
static void globe(float t,float cx,float cy,float R,float clat,float clon,float ring,float ring2,int trail){
 float K[3];ll(-6.1f,105.4f,K);float a=clat*.0174533f,b=clon*.0174533f,ca=cosf(a),sa=sinf(a),cb=cosf(b),sb=sinf(b);
 for(int y=0;y<202;y++)for(int x=0;x<W;x++){float X=(x+.5f-cx)/R,Y=-(y+.5f-cy)/R,r2=X*X+Y*Y;
  if(r2>=1){float r=sqrtf(r2);float v=.35f+2.6f*expf(-(r-1)*9);int s=(h2(x/2,y/2)%331)==0&&!(x&1)&&!(y&1);u32 c=rp(NAV,8,v,x,y);if(s&&r>1.12f)c=((h2(x,y)>>5)%3)?0x5f8aa6:0xd4c0a4;put(x,y,c);continue;}
  float Z=sqrtf(1-r2);float y1=Y*ca+Z*sa,z1=-Y*sa+Z*ca;float x2=X*cb+z1*sb,z2=-X*sb+z1*cb;
  float lat=asinf(cl(y1,-1,1))*57.2958f,lon=atan2f(x2,z2)*57.2958f;int mx=(int)((lon+180)*4+1440)%1440,my=cl((90-lat)*4,0,719);
  float li=-.45f*X+.55f*Y+.72f*Z;float li2=cl(li,0,1);int L=land[my][mx];
  float dt=x2*K[0]+y1*K[1]+z2*K[2];float an=acosf(cl(dt,-1,1));
  float v;u32 c;float g=0;if(ring>0){float w=.030f;float e=fabsf(an-ring)/w;g=cl(1-e,0,1);if(trail)g=fmaxf(g,.22f*(an<ring?cl(1-(ring-an)*1.1f,0,1):0)*(.5f+.5f*sinf(an*70-t*8)));}
  if(ring2>0)g=fmaxf(g,cl(1-fabsf(an-ring2)/.03f,0,1));
  if(L){v=.8f+5.2f*li2+(fbm(lon*.25f,lat*.25f)-.5f)*2.4f;c=rp(LND,8,v,x,y);}else{v=.9f+3.6f*li2+(ns(lon*.2f,lat*.2f)-.5f)*.7f+2.6f*powf(cl(li-.05f,0,1),14);c=rp(NAV,8,v,x,y);}
  if(((int)floorf(lat/15)!=(int)floorf((lat+.9f)/15)||(int)floorf(lon/15)!=(int)floorf((lon+.9f/fmaxf(.2f,cosf(lat*.01745f)))/15))&&!L)c=rp(NAV,8,v+.7f,x,y);
  if(g>(B4[y&3][x&3]+.5f)/16)c=g>.75f?0xfff2c0:g>.4f?0xfccb62:0xe5682a;
  put(x,y,c);}
}
static int proj(float lat,float lon,float cx,float cy,float R,float clat,float clon,int*px,int*py){float v[3];ll(lat,lon,v);float a=clat*.0174533f,b=clon*.0174533f;float x=v[0]*cosf(b)-v[2]*sinf(b),z=v[0]*sinf(b)+v[2]*cosf(b);float y=v[1]*cosf(a)-z*sinf(a),zz=v[1]*sinf(a)+z*cosf(a);*px=cx+x*R;*py=cy-y*R;return zz>0;}
static void dot(int x,int y,u32 c,float t){rect(x-2,y-2,5,5,0x0a0e1a);rect(x-1,y-1,3,3,c);int r=4+((int)(t*4)%4);for(int k=0;k<20;k++)if(k%5<3)put(x+r*cosf(k*.314f),y+r*sinf(k*.314f),c);}
static float vprof(float x,float s){float a=fabsf(x);return s*(58*expf(-a/24.f)+10*expf(-a/62.f));}
/* mode 0 rumbling, boom>0 seconds since the blast, 2 = red memorial, 3 = Anak */
static void volcano(float t,float boom,int mode){float q=floorf(t*12)/12;const float HZ=134;float cx=128;
 float gr=mode==3?ss(54.4f,58.4f,t):1;float glow=boom>0?1:0;
 for(int y=0;y<HZ;y++)for(int x=0;x<W;x++){float v,g=y/HZ;u32 c;
  if(mode==2){v=.6f+4.6f*powf(g,1.7f)+2.2f*(fbm(x*.016f+q*.02f,y*.07f)-.5f);static const u32 RS[8]={0x140a18,0x2a1022,0x4a182a,0x74242c,0xa33c2e,0xcf6636,0xec9a4e,0xfad28a};float r=sqrtf((x-120)*(x-120)+(y-126)*(y-126)*1.f);v+=r<15?3.6f:2.6f*expf(-(r-15)/24);c=rp(RS,8,v,x,y);}
  else if(mode==3){v=3.0f+7.6f*powf(g,1.4f)+2.4f*(fbm(x*.018f+q*.03f,y*.08f)-.5f);float r=sqrtf((x-44)*(x-44)+(y-112)*(y-112));v+=r<11?5:2.6f*expf(-(r-11)/26);c=rp(SKY,12,v,x,y);}
  else{v=2.4f+5.2f*powf(g,1.5f)+2.6f*(fbm(x*.02f+q*.05f,y*.07f)-.5f)-(boom>0?ss(.6f,3.2f,boom)*2.2f*(1-g*.4f):0);c=rp(SKY,12,v,x,y);}
  put(x,y,c);}
 /* plume */
 if(mode!=2){float vh=vprof(6,gr);float top=HZ-vh*(mode==3?.62f:1);float str=mode==3?.45f*gr:boom>0?1:.5f;float rise=boom>0?boom*92+34:400;
  for(int y=0;y<HZ-2;y++)for(int x=0;x<W;x++){float h=top+4-y;if(h<0||h>rise)continue;float up=boom>0?boom:0;
   float wd=mode==3?3+h*.14f:boom>0?11+h*.24f+cl(h-50,0,60)*1.7f*ss(.4f,1.9f,boom):4+h*.17f;float lean=mode==3?h*.25f:boom>0?h*.04f:h*.32f;
   float e=(x-cx-lean+7*sinf(h*.05f-q*1.1f)*(h/90.f))/wd;float sp=boom>0?3.4f:1.3f;float n=fbm(x*.055f-lean*.02f,(y+q*sp*14)*.055f+4),n2=fbm((x-3)*.055f-lean*.02f,(y+3+q*sp*14)*.055f+4);
   float m=1-e*e*.9f+(n-.5f)*1.9f;if(h>rise-16)m-=(h-rise+16)*.07f;if(mode==3)m-=h*.012f;if(boom<=0&&mode==0)m-=h*.004f;if(m<.28f)continue;
   float v=(mode==3?5.4f:3.0f)+(n-n2)*22-e*1.6f+h*.008f;float hot=cl(1-h/(boom>0?64:20.f),0,1)*str;
   if(hot>.12f&&n>.42f-.1f*hot){float lv=hot*6.2f+(n-.5f)*6;put(x,y,rp(LAV,7,lv,x,y));}else put(x,y,rp(ASH,9,v+hot*1.6f,x,y));}}
 /* cone */
 if(mode!=2)for(int x=0;x<W;x++){float d=x-cx;float h=vprof(d,mode==3?gr*.62f:1);if(fabsf(d)<6)h=vprof(6,mode==3?gr*.62f:1)-(6-fabsf(d))*.5f;h+=(ns(x*.35f,2)-.5f)*2.2f*cl(h/20,0,1);if(h<1)continue;int top=HZ-h;
  for(int y=top;y<HZ;y++){float v=2.8f-(d/30.f)*(mode==3?-1.4f:1.0f)+(ns(x*.22f+(y-top)*.05f*(d>0?1:-1),y*.13f)-.5f)*3.0f+(y==top?1.3f:0);
   float lava=0;if(mode==0){float ch=fabsf(d-3-3.5f*sinf(y*.16f)-(y-top)*.10f);if(ch<1.6f+(boom>0?1.6f:0)&&(y-top)<(boom>0?60:30))lava=1;}
   if(lava)put(x,y,rp(LAV,7,3.2f+1.6f*sinf(y*.5f-q*5),x,y));else if(y>HZ-9-4*ns(x*.2f,7)&&mode!=3)put(x,y,rp(GRS,9,2.6f-d/40.f+(ns(x*.5f,y*.5f)-.5f)*2,x,y));else put(x,y,rp(ASH,9,v+(boom>0?1.0f*expf(-(y-top)/14.f):0),x,y));}}
 /* bombs with trails */
 if(boom>0&&mode==0)for(int i=0;i<16;i++){float t0=.05f+i*.13f,a=boom-t0;if(a<0)continue;a=fmodf(a,2.3f);float vx=(hf(i,3)-.5f)*120,vy=-(66+hf(i,4)*50);for(int k=0;k<5;k++){float b=a-k*.05f;if(b<0)continue;int X=cx+vx*b,Y=(HZ-60)+vy*b+62*b*b;if(Y<HZ)rect(X,Y,k?1:2,k?1:2,k==0?0xfff2c0:k<3?0xf79b3a:0x7a1f1c);}}
 /* sea */
 for(int y=HZ;y<202;y++)for(int x=0;x<W;x++){float d=y-HZ+1.5f,z=70/d;float w=sinf(z*5.5f+(x-120)*z*.02f+q*1.4f)+.6f*sinf(z*9-(x-120)*z*.06f+q*2)+1.5f*(ns((x-120)*z*.13f-q*.6f,z*7+q*.4f)-.5f);u32 c;
  if(mode==2){static const u32 RW[8]={0x0c0812,0x180d1a,0x2b1322,0x4a1c2a,0x7a302e,0xb0523a,0xe08a4c,0xfad28a};float v=1.2f+w*.55f+4.6f*expf(-powf((x-120)/(10+d*.45f),2))*cl(w*.6f+.6f,0,1)+1.2f*expf(-d/14);c=rp(RW,8,v,x,y);}
  else{float v=(mode==3?3.4f:2.2f)+w*.7f+1.5f*expf(-d/14);float gl=expf(-powf((x-(mode==3?44:cx+2))/(9+d*.5f),2));if(mode==3)v+=gl*3.4f*cl(w+.4f,0,1);c=rp(SEA,11,v,x,y);if(mode==0){float hot=gl*(boom>0?1.0f:.45f)*cl(w*.7f+.35f,0,1)*expf(-d/24);if(hot>.26f)c=rp(LAV,7,hot*5.5f,x,y);}}
  put(x,y,c);}
 if(mode==3&&gr<1&&gr>0)for(int i=0;i<40;i++){float a=hf(i,1)*6.28f+q;int X=cx+cosf(a)*(12+34*gr+4*hf(i,(int)(q*6))),Y=HZ+sinf(a)*4;rect(X,Y,3,1,0xecd49a);}
 /* shock wave */
 if(boom>0&&boom<3.2f&&mode==0){float r=boom*105;for(int y=0;y<202;y++)for(int x=0;x<W;x++){float dx=x-cx,dy=(y-(HZ-40))*(y<HZ?1.0f:2.4f);float e=fabsf(sqrtf(dx*dx+dy*dy)-r);if(e<3.2f&&(B4[y&3][x&3]+.5f)/16<(1-e/3.2f)*cl(1.5f-boom*.45f,0,1)){u8*p=fb[y][x];p[0]=cl(p[0]+84,0,255);p[1]=cl(p[1]+76,0,255);p[2]=cl(p[2]+58,0,255);}}}
 if(mode==0){ /* three-master in front */
  float bx=34+t*.9f-(boom>0?boom*3:0);float by=164+sinf(q*1.7f)*1.5f;for(int y=0;y<6;y++)for(int x=y;x<40-y*1.5f;x++)put(bx+x,by+y,y==0?0x7e643f:y==2?0xc8ae70:0x120d14);limb(bx+38,by,bx+48,by-5,1,0x120d14,0x120d14);
  for(int m=0;m<3;m++){int mx=bx+8+m*11,mh=m==1?34:29;rect(mx,by-mh,1,mh,0x120d14);for(int s=0;s<3;s++){int sw=8-s*1.5f,sy=by-9-s*8-(m==1?2:0);for(int j=0;j<7;j++)for(int i=-sw/2;i<=sw/2+1;i++)put(mx+i+(j>1&&j<6),sy-j+2,i<0?0xb19c88:0xe8d59c);}}
  for(int j=0;j<16;j++)if((j+(int)(q*4))%3)rect(bx+4+2*sinf(j+q*3),by+7+j,30-j,1,0x101d30);}
 if(mode==2)for(int i=0;i<13;i++){ /* floating lights */
  float d=.25f+hf(i,2)*.75f;int X=fmodf(hf(i,1)*260+q*(1.5f+2*d),260)-10,Y=140+d*54+sinf(q*1.2f+i)*1.2f;int s=1+(int)(d*2.6f);rect(X-s,Y,2*s+1,1,0x7a302e);rect(X-s+1,Y-2*s,2*s-1,2*s,0xf79b3a);rect(X,Y-2*s+1,s>1?s-1:1,s,0xfff2c0);for(int j=1;j<5*d+2;j++)if((j+(int)(q*3)+i)%3)rect(X-1,Y+j+1,2,1,0xe08a4c);}
}

/* ---- brushes that work on the screen and on the small news screen: PX = where a drawing goes, put or nb ---- */
static void (*PX)(int,int,u32)=put;
static void pb(float x,float y,float w,float h,u32 c){int X=floorf(x),Y=floorf(y),W_=w<1?1:(int)w,H_=h<1?1:(int)h;for(int j=0;j<H_;j++)for(int i=0;i<W_;i++)PX(X+i,Y+j,c);}
static void po(float cx,float cy,float rx,float ry,u32 a,u32 b,u32 c){for(int y=cy-ry-1;y<=cy+ry+1;y++)for(int x=cx-rx-1;x<=cx+rx+1;x++){float u=(x+.5f-cx)/rx,v=(y+.5f-cy)/ry;if(u*u+v*v<=1){float l=u*.6f+v*.75f+(B4[y&3][x&3]-7.5f)*.022f;PX(x,y,l<-.38f?a:l<.34f?b:c);}}}
static void pl(float x0,float y0,float x1,float y1,float w,u32 c){int n=fabsf(x1-x0)+fabsf(y1-y0)+1;for(int i=0;i<=n;i++){float t=i/(float)n;pb(x0+(x1-x0)*t-w/2+.5f,y0+(y1-y0)*t-w/2+.5f,w,w,c);}}
static void glow(float cx,float cy,float r,u32 c,float k){int R=(c>>16)&255,G=(c>>8)&255,B=c&255;for(int y=fmaxf(0,cy-r);y<=cy+r&&y<202;y++)for(int x=fmaxf(0,cx-r);x<=cx+r&&x<W;x++){float d=sqrtf((x-cx)*(x-cx)+(y-cy)*(y-cy))/r;if(d<1&&(B4[y&3][x&3]+.5f)/16<(1-d)*1.3f){float a=k*(1-d);u8*p=fb[y][x];p[0]=cl(p[0]+(R-p[0])*a,0,255);p[1]=cl(p[1]+(G-p[1])*a,0,255);p[2]=cl(p[2]+(B-p[2])*a,0,255);}}}
static const u32 AIR[11]={0x24384e,0x33506c,0x456a88,0x5b86a0,0x78a0b2,0x98b8be,0xb8ccc4,0xd6dac2,0xeee0b4,0xfbe9b8,0xfff6da};
static const u32 GRN[9]={0x14241e,0x1e3626,0x2b4a2e,0x3c6036,0x55783e,0x74904a,0x98a858,0xbcbc6c,0xdcd08c};
