/* 27 December 2026: things that several pictures of today share, the pictures in the paper, and the sliding puzzle.
 * PX = where a drawing goes: put (the screen) or nb (the small news screen). */
static void (*PX)(int,int,u32)=put;
static void pb(float x,float y,float w,float h,u32 c){int X=floorf(x),Y=floorf(y),W_=w<1?1:(int)w,H_=h<1?1:(int)h;for(int j=0;j<H_;j++)for(int i=0;i<W_;i++)PX(X+i,Y+j,c);}
static void po(float cx,float cy,float rx,float ry,u32 a,u32 b,u32 c){for(int y=cy-ry-1;y<=cy+ry+1;y++)for(int x=cx-rx-1;x<=cx+rx+1;x++){float u=(x+.5f-cx)/rx,v=(y+.5f-cy)/ry;if(u*u+v*v<=1){float l=u*.6f+v*.75f+(B4[y&3][x&3]-7.5f)*.022f;PX(x,y,l<-.38f?a:l<.34f?b:c);}}}
static void pl(float x0,float y0,float x1,float y1,float w,u32 c){int n=fabsf(x1-x0)+fabsf(y1-y0)+1;for(int i=0;i<=n;i++){float t=i/(float)n;pb(x0+(x1-x0)*t-w/2+.5f,y0+(y1-y0)*t-w/2+.5f,w,w,c);}}
static void glow(float cx,float cy,float r,u32 c,float k){int R=(c>>16)&255,G=(c>>8)&255,B=c&255;for(int y=fmaxf(0,cy-r);y<=cy+r&&y<202;y++)for(int x=fmaxf(0,cx-r);x<=cx+r&&x<W;x++){float d=sqrtf((x-cx)*(x-cx)+(y-cy)*(y-cy))/r;if(d<1&&(B4[y&3][x&3]+.5f)/16<(1-d)*1.3f){float a=k*(1-d);u8*p=fb[y][x];p[0]=cl(p[0]+(R-p[0])*a,0,255);p[1]=cl(p[1]+(G-p[1])*a,0,255);p[2]=cl(p[2]+(B-p[2])*a,0,255);}}}
static const u32 AIR[11]={0x24384e,0x33506c,0x456a88,0x5b86a0,0x78a0b2,0x98b8be,0xb8ccc4,0xd6dac2,0xeee0b4,0xfbe9b8,0xfff6da};
static const u32 GRN[9]={0x14241e,0x1e3626,0x2b4a2e,0x3c6036,0x55783e,0x74904a,0x98a858,0xbcbc6c,0xdcd08c};
/* the steamer Marsdiep of 1926: x = middle of the hull, y = waterline, k = size; sm = smoke; car = how many cars stand on the fore deck */
static void steamer(float x,float y,float k,float q,int car,int sm){
 if(sm)for(int i=0;i<18;i++){float a=fmodf(q*.22f+i/18.f,1);float R=(2+a*9)*k;float X=x+(2-a*46)*k+3*sinf(a*7+i),Y=y-(33+a*20)*k-2*sinf(i*2.f);u32 c=i%3?0x5a5658:0x77726f;for(int j=-R;j<=R;j++)for(int e=-R;e<=R;e++){int xx=X+e,yy=Y+j;if(e*e+j*j<=R*R&&(B4[yy&3][xx&3]+.5f)/16<.85f*(1-a))PX(xx,yy,j<-R*.3f?0x8f8a84:c);}}
 for(int j=0;j<(int)(11*k);j++){float z=j/(11*k);float l=(34-z*5)*k,r=(37-z*z*9)*k;for(int i=-l;i<=r;i++){float sh=2.2f*k*(i>18*k?(i-18*k)/(18*k):i<-22*k?(-22*k-i)/(16*k):0);int yy=y-11*k+j-sh;u32 c=z<.13f?0xe8dcc0:z<.72f?0x20242c:0x8a3430;if(i>r-2*k&&z<.72f)c=0x343a46;if(z>.3f&&z<.44f&&((int)(i/k+60))%6==0&&i<18*k)c=0xf4c868;PX(x+i,yy,c);}}
 pb(x-27*k,y-19*k,44*k,8*k,0xe6dcc6);pb(x-27*k,y-19*k,44*k,k,0xfff8e4);pb(x-27*k,y-12*k,44*k,k,0xa89a84);for(int i=0;i<9;i++){pb(x-25*k+i*4.8f*k,y-17*k,3*k,3*k,0x33506c);pb(x-25*k+i*4.8f*k,y-17*k,3*k,k,0xf4c868);}
 pb(x-24*k,y-23*k,34*k,1.2f*k,0x8a5a38);for(int i=0;i<12;i++)pb(x-24*k+i*3*k,y-22*k,.5f,3*k,0xd8ccb4);
 pb(x+3*k,y-29*k,9*k,10*k,0x9a5a34);pb(x+3*k,y-29*k,9*k,k,0xd89a60);pb(x+5*k,y-27*k,6*k,3*k,0xcfe0dc);
 for(int j=0;j<(int)(17*k);j++)pb(x-6*k-j*.12f,y-23*k-j,6*k,1,j>13*k?0x1c1e24:j>10*k?0xe6dcc6:0xc8963c);pb(x-6*k,y-39*k,k,16*k,0xf0c870);
 pb(x+22*k,y-42*k,1.2f*k,31*k,0x7a4a30);pb(x-30*k,y-32*k,k,21*k,0x7a4a30);for(int i=0;i<26;i++)if(i%2)PX(x+(22+i*.55f)*k,y-(41-i*1.1f)*k,0x3a3438);
 for(int j=0;j<(int)(5*k);j++){float o=k*sinf(q*5+j*.4f);pb(x-38*k+o*.4f,y-31*k+j,8*k,1,j<1.7f*k?0xb83a34:j<3.4f*k?0xf0ece0:0x34507a);}
 for(int c=0;c<car;c++){float X=x+(14+c*8)*k,Y=y-14*k-(c?k:0);pb(X,Y,7*k,3*k,0x20242c);pb(X+k,Y-3*k,4*k,3*k,0x3a4252);pb(X+2*k,Y-2*k,2*k,1.5f*k,0xcfe0dc);po(X+1.5f*k,Y+3*k,1.5f*k,1.5f*k,0x5a5048,0x141418,0x141418);po(X+5.5f*k,Y+3*k,1.5f*k,1.5f*k,0x5a5048,0x141418,0x141418);}}
/* a tractor full of little lamps: x = between the wheels, y = the road */
static void tractor(float x,float y,float k,float q){static const u32 L[5]={0xff5a4a,0xffd44a,0x5ae08a,0x5ab4ff,0xff8ad8};
 for(int i=0;i<7;i++){float a=fmodf(q*.6f+i/7.f,1);po(x+15*k-a*10*k,y-41*k-a*16*k,(1+a*3)*k,(1+a*3)*k,0x6a7084,0x4a5064,0x3a4054);}
 pb(x-12*k,y-24*k,34*k,10*k,0x9c2c2c);pb(x+2*k,y-28*k,21*k,10*k,0xc23a34);pb(x+2*k,y-28*k,21*k,1.4f*k,0xf08068);pb(x+21*k,y-27*k,2.4f*k,9*k,0x2a2e38);pb(x+14*k,y-40*k,1.6f*k,13*k,0x2a2e38);
 pb(x-14*k,y-42*k,17*k,2.4f*k,0xc23a34);pb(x-13*k,y-40*k,15*k,16*k,0x1c2a40);pb(x-12*k,y-39*k,13*k,12*k,0x4a6a88);pb(x-13.4f*k,y-40*k,1.4f*k,18*k,0x7a2424);pb(x+1.4f*k,y-40*k,1.4f*k,14*k,0x7a2424);
 po(x-6*k,y-32*k,2.6f*k,2.8f*k,0xf8d0a8,0xe0a880,0xb07a5a);pb(x-9*k,y-36*k,6.4f*k,2.2f*k,0x3a7a4a);pb(x-9*k,y-29.5f*k,6*k,6*k,0x34507a);
 for(int w=0;w<2;w++){float X=w?x+16*k:x-9*k,r=(w?7:13)*k,Y=y-r;po(X,Y,r,r,0x4a4e5a,0x23262e,0x14161c);po(X,Y,r*.52f,r*.52f,0xf0c050,0xd09a30,0x9a6a20);for(int s=0;s<10;s++){float a=q*2.2f+s*.6283f;pb(X+r*.93f*cosf(a)-.6f*k,Y+r*.93f*sinf(a)-.6f*k,1.4f*k,1.4f*k,0x5a606e);}pb(X-k*.6f,Y-k*.6f,1.4f*k,1.4f*k,0x5a3a18);}
 for(int i=0;i<38;i++){float a=i,X,Y;if(i<10){X=x-13*k+a*1.7f*k;Y=y-43*k+1.4f*k*sinf(a*1.1f);}else if(i<21){a-=10;X=x+3*k+a*1.95f*k;Y=y-29.5f*k+1.5f*k*sinf(a*1.2f);}else if(i<28){a-=21;X=x-14*k+(a>3?16*k:0);Y=y-39*k+(a>3?a-4:a)*3.7f*k;}else{a=(i-28)*.35f+3.3f;X=x-9*k+14.6f*k*cosf(a);Y=y-13*k+14.6f*k*sinf(a);}
  int on=((i+(int)(q*3))%5)!=0;u32 c=on?L[i%5]:0x3a3440;pb(X,Y,1.7f*k,1.7f*k,c);if(on)PX(X,Y,0xfffbe8);}
 pb(x+23*k,y-24*k,2.4f*k,3*k,0xfffbe0);}
/* sun and one shower: the weather of today. t = clock, rain 0..1 how far the shower is, bow 0..1 the rainbow */
static void sunrain(float t,float rain,float bow){float q=floorf(t*12)/12;const int HZ=122;float cx=292-rain*118;
 for(int y=0;y<HZ;y+=2)for(int x=0;x<W;x+=2){float g=y/(float)HZ,v=1.9f+4.5f*powf(g,1.25f);float sx=x-50,sy=y-44,r=sqrtf(sx*sx+sy*sy);v+=r<11?7:3.4f*expf(-(r-11)/24.f);
  float py=60.f/(HZ+16-y),u=(x-120)*py*.045f;float a=u+q*.10f+3,b=py*5.f,n=fbm(a,b),m=fbm(a+.06f,b+.2f);float d=ss(.47f,.64f,n);v=v*(1-d*.55f)+d*.55f*(5.9f+13*(n-m)+2.2f*expf(-r/60.f));
  float e=(x-cx+18*(ns(y*.05f,q*.2f)-.5f))/74.f,f=(y-26)/40.f,dc=1-e*e-f*f+(fbm(x*.03f-q*.12f,y*.05f+8)-.5f)*1.5f;if(dc>0){float k=cl(dc*2.2f,0,1);v=v*(1-k)+k*(1.5f+6.f*(fbm(x*.034f-q*.12f,y*.06f)-fbm(x*.034f-q*.12f+.09f,y*.06f+.12f))+.9f*g);}
  PUT2(AIR,11,v);}
 /* rays */for(int k=0;k<7;k++){float a=.25f+k*.27f+.03f*sinf(q*.4f+k);for(int r=20;r<120;r++){int w=1+r/16;for(int i=-w;i<=w;i++){int X=50+r*cosf(a)-i*sinf(a),Y=44+r*sinf(a)+i*cosf(a);if(X>=0&&X<W&&Y>=0&&Y<HZ&&(B4[Y&3][X&3]+.5f)/16<.24f*(1-r/120.f)){u8*p=fb[Y][X];p[0]=cl(p[0]+34,0,255);p[1]=cl(p[1]+28,0,255);p[2]=cl(p[2]+10,0,255);}}}}
 /* sea */
 for(int y=HZ;y<172;y++)for(int x=0;x<W;x++){float d=y-HZ+1.5f,z=60/d,wx=(x-120)*z*.05f;float w=sinf(z*5.f+wx*.6f+q*1.5f)+.6f*sinf(z*8.6f-wx*1.2f+q*2.1f)+1.4f*(ns(wx*2.4f-q*.6f,z*7+q*.5f)-.5f);float v=3.4f+1.7f*expf(-d/12)+w*.62f;v+=4.f*expf(-powf((x-50)/(10+d*.9f),2))*cl(w+.35f,0,1.3f);float sh=expf(-powf((x-cx)/62.f,2));v-=1.5f*sh;if(w>1.75f&&d>8)v+=2.4f;put(x,y,rp(SEA,11,v+1.2f,x,y));}
 for(int x=0;x<W;x++){int h=1+3*ns(x*.05f,3);if(x>96)rect(x,HZ-h,1,h,0x5b7a86);}
 /* rainbow, one foot in the sea */
 if(bow>0){static const u32 RB[7]={0xe85a4a,0xf09040,0xf6d858,0x78c868,0x58a8d8,0x5a70c8,0x9a68b8};for(int y=2;y<148;y++)for(int x=30;x<W;x++){float dx=x-176,dy=y-150;float r=sqrtf(dx*dx+dy*dy)-104;if(r<0||r>=17.5f)continue;float k=bow*(y<HZ?.62f:.62f*(148-y)/26.f)*(.75f+.25f*sinf(dx*.02f+q*.5f));if((B4[y&3][x&3]+.5f)/16>k+.25f)continue;u32 c=RB[6-(int)(r/2.5f)];u8*p=fb[y][x];p[0]=p[0]*.45f+(c>>16)*.55f;p[1]=p[1]*.45f+((c>>8)&255)*.55f;p[2]=p[2]*.45f+(c&255)*.55f;}}
 /* the shower itself */
 for(int i=0;i<170;i++){float a=fmodf(hf(i,1)+q*(1.1f+.4f*hf(i,3)),1);float X=cx-66+hf(i,2)*134-a*22,Y=52+a*104;if(X>0&&X<W){put(X,Y,0xd6e4e4);put(X-.4f,Y+1,0x98b8be);put(X-.8f,Y+2,0x98b8be);}}
 for(int g=0;g<5;g++){float X=fmodf(g*61+q*(11+g*3),290)-24,Y=36+g*13+6*sinf(q*.6f+g*2);gull(X,Y,(int)(q*4+g*1.7f),g<2,0xffffff,0x78a0b2);}
}
/* the dike in front of it, with a red umbrella on legs */
static void dikewalk(float t,int who){float q=floorf(t*12)/12,cam=floorf(t*8);
 for(int x=0;x<W;x++){float wx=x+cam;int top=163+3*sinf(wx*.02f)+2*sinf(wx*.05f+1);put(x,top-1,0xdcd08c);for(int y=top;y<202;y++){float d=y-top;int path=d>9&&d<21;if(path){float v=3.8f+(ns(wx*.3f,y*.8f)-.5f)*2;int pud=ns(wx*.045f,3)>.62f&&d>12&&d<18;if(pud)put(x,y,rp(AIR,11,5.6f+1.2f*sinf(wx*.4f+q*5),x,y));else put(x,y,rp(PTH,8,v+.8f,(int)wx,y));}else put(x,y,rp(GRN,9,4.6f-(d>21?(d-21)*.16f:d*.1f)+(ns(wx*.2f,y*.5f)-.5f)*3.4f,(int)wx,y));}
  int gi=(int)wx;if(hf(gi,71)>.5f){int gh=3+hf(gi,5)*6;float b=1.5f+1.8f*ns(wx*.03f-q*1.5f,1);for(int k=0;k<gh;k++){float s=k/(float)gh;put(x+(int)(b*s*s*2.8f),top-k,GRN[(int)cl(3+s*4,0,8)]);}}
  if(hf(gi,93)>.95f){put(x,201-(gi%9),0xfff6da);put(x+1,200-(gi%9),0xf6d858);}}
 {int x=250-(int)fmodf(cam,330);if(x>-50&&x<W){rect(x+18,150,3,20,0x5a3a28);rect(x,134,42,18,0x3a2418);rect(x+1,135,40,16,0xc08a54);rect(x+1,135,40,1,0xeabc80);T(CODE,x+21-tlen(CODE,1)/2,133,1,0x3a2010);}}
 if(who){float gy=163+3*sinf((92+cam)*.02f)+2*sinf((92+cam)*.05f+1)+15,ph=floorf(q*8*2)/2;float s=sinf(ph);int b=fabsf(s)*1.6f;PX=put;pl(90,gy-10,90+5*s,gy,2,0xe8b898);pl(92,gy-10,92-5*s,gy,2,0xc89878);pb(88+5*s,gy-1,5,2,0xd0a030);pb(90-5*s,gy-1,5,2,0xd0a030);for(int j=0;j<15;j++)pb(91-3-j*.22f,gy-24-b+j,7+j*.44f,1,j&1?0xe8a030:0xf0b848);po(91,gy-30-b,8,9,0xc86a3a,0xa84a28,0x7a3018);po(92.5f,gy-29-b,4.6f,5,0xffe0c0,0xf4c4a0,0xd89a78);pb(94,gy-30-b,1,2,0x2a2030);pb(95,gy-26-b,2,1,0xc04050);pl(97,gy-20-b,103,gy-27-b,2,0xf0b848);pl(103,gy-26-b,106,gy-54-b,1,0x4a3028);
  for(int i=-19;i<=19;i++){float a=i/19.f;int h=13*sqrtf(1-a*a);for(int j=0;j<=h;j++)put(106+i,gy-53-b-j-(int)(sinf(q*6)*(i/19.f)*1.5f),((i+40)/8)&1?(j>h-2?0xf08068:0xd0403c):(j>h-2?0xffffff:0xf0e6d2));}for(int i=0;i<7;i++){float a=fmodf(q*1.7f+i*.143f,1);put(90+i*5,gy-52+a*a*40,0xd6e4e4);}}
}
static const int PICY[]={18,18};
/* drawn for ink: big and plain. k 0 = sun, one shower and an umbrella; 1 = the new boat */
static void paper_pic(int k){PX=put;for(int y=0;y<202;y++)for(int x=0;x<W;x++){int v;if(k==0){float d=sqrtf((x-52)*(x-52)+(y-70)*(y-70));v=134-(int)(26*ns(x*.05f,y*.09f));if(d<30)v=165;else if(d<33)v=40;else if(d<62&&fabsf(sinf(atan2f(y-70,x-52)*7))>.93f)v=50;float e=(x-176)/60.f,f=(y-60)/22.f;float c=1-e*e-f*f+(ns(x*.06f,y*.1f)-.5f)*.9f;if(c>0)v=c<.12f?20:62+(int)(50*ns(x*.07f+3,y*.1f));else if(x>112&&x<236&&y>74&&y<140&&((x*2+y)%22)<4&&(y/13+x/11)&1)v=30;if(y>138){v=((y+(int)(3*sinf(x*.11f)))%8)<3?40:110;}}
  else{v=140-(int)(30*ns(x*.03f,y*.06f));if(y>146)v=((y+(int)(3*sinf(x*.09f)))%8)<4?46:100;else if(y>140-6*ns(x*.05f,2))v=84;}put(x,y,v<<16|v<<8|v);}
 if(k==0){const int X=122,Y=150;for(int j=0;j<34;j++)pb(X-9-j*.35f,Y-34+j,18+j*.7f,1,0x282828);po(X,Y-42,10,11,0x969696,0x8c8c8c,0x505050);po(X-2,Y-47,11,8,0x323232,0x282828,0x1e1e1e);pl(X+7,Y-30,X+20,Y-44,5,0x282828);pl(X+20,Y-40,X+24,Y-96,3,0x141414);for(int i=-42;i<=42;i++){float a=i/42.f;int h=30*sqrtf(1-a*a);for(int j=0;j<=h;j++)put(X+24+i,Y-84-j,(((i+84)/17)&1)?0x202020:(j>h-3||abs(i)>39||j<2)?0x202020:0xa0a0a0);}}
 else{steamer(112,152,2.2f,3,3,1);for(int y=0;y<202;y++)for(int x=0;x<W;x++)if(y>60&&y<153){int l=(fb[y][x][0]*3+fb[y][x][1]*5+fb[y][x][2]*2)/10;l=l>150?160:l<70?l/3:l*.8f;put(x,y,l<<16|l<<8|l);}rect(200,116,8,26,0x282828);rect(198,110,12,5,0x141414);}}
/* sliding puzzle: the tractor with all its lamps on a dark island road */
static void slide_draw(void){PX=put;for(int y=0;y<202;y++)for(int x=0;x<W;x++){if(y<150){float v=1.2f+3.4f*powf(y/150.f,2)+2.4f*(fbm(x*.02f,y*.05f)-.5f);u32 c=rp(NAV,8,v,x,y);if(h2(x/2,y/2)%211==0&&y<90)c=0xfff2c0;put(x,y,c);}else{float d=y-150;float v=d<4?3:2.2f+1.6f*expf(-powf((x-186)/52.f,2))+(ns(x*.16f,y*.6f)-.5f)*2;put(x,y,d<8?rp(GRN,9,v,x,y):rp(PTH,8,v+1,x,y));}}
 po(196,48,17,17,0xfffbe0,0xf4e8b8,0xd8c890);po(202,44,4,3,0xe8d8a4,0xd8c890,0xd8c890);glow(196,48,46,0xf4e8b8,.35f);
 /* village with a church tower */for(int k=0;k<7;k++){int x=52+k*27,h=17+h2(k,4)%11;rect(x,150-h,24,h,0x141c30);for(int i=0;i<13;i++)rect(x+i,150-h-i,24-2*i>0?24-2*i:1,1,0x1c2640);rect(x+5,150-h+5,5,6,0xf6c561);rect(x+14,150-h+5,5,6,k&1?0xf6c561:0x2a3654);}
 rect(66,92,15,58,0x1c2640);for(int i=0;i<24;i++)rect(66+i/3,92-i,15-2*(i/3),1,0x263250);rect(71,98,5,5,0xf6c561);
 /* beam */for(int x=168;x<232;x++)for(int j=-(x-168)/3-3;j<=(x-168)/3+4;j++){int y=134+(x-168)/5+j;if(y<200&&(B4[y&3][x&3]+.5f)/16<.6f-(x-168)*.006f)put(x,y,mix(0xfff2c0,0xd0a050,(x-168)/70.f));}
 tractor(128,178,1.75f,2.2f);for(int k=0;k<3;k++){int x=66+k*26-(k==2)*3,y=191;po(x,y-4,9,6,0xf8f4e8,0xd8d0c0,0x9a94a0);po(x+8,y-7,3.4f,3,0x4a4450,0x2a2630,0x1a1820);rect(x-5,y,2,4,0x2a2630);rect(x+3,y,2,4,0x2a2630);}
 for(int i=0;i<180;i+=9)rect(52+i,186-(i&1),5,1,0xbda076);}
