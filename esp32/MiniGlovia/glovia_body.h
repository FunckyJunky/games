// Glovia and her cat, word for word out of tools/erroroffline/app.c (tools/mini/glovia/pack.py). Her look is not to be changed here.
#pragma once
static u32 dk(u32 c,float k){int r=0;for(int s=0;s<24;s+=8){int v=((c>>s)&255)*k;r|=(v>255?255:v)<<s;}return r;}
static u32 mix(u32 a,u32 b,float t){t=cl(t,0,1);int r=0;for(int s=0;s<24;s+=8){float x=(a>>s)&255,y=(b>>s)&255;r|=(int)(x+(y-x)*t)<<s;}return r;}
static u32 sp[72][72];static u8 sm[72][72];
static void sp1(int x,int y,u32 c){if(x<0||y<0||x>=72||y>=72)return;sp[y][x]=c;sm[y][x]=1;}
static void sdisc(float cx,float cy,float rx,float ry,u32 c,float sh){for(int y=cy-ry-1;y<=cy+ry+1;y++)for(int x=cx-rx-1;x<=cx+rx+1;x++){float a=(x+.5f-cx)/rx,b=(y+.5f-cy)/ry;if(a*a+b*b<=1){float l=a*.7f+b*.6f;sp1(x,y,l>sh?dk(c,.74f):l<-.62f?dk(c,1.16f):c);}}}
static void slimb(float x0,float y0,float x1,float y1,int w,u32 c){for(int i=0;i<=16;i++){float t=i/16.f;int x=floorf(x0+(x1-x0)*t-w/2.f+.5f),y=floorf(y0+(y1-y0)*t+.5f);for(int k=0;k<w;k++)sp1(x+k,y,k==w-1&&w>1?dk(c,.78f):c);}}
/* her looks and the options */
enum{L_HAIR,L_CUT,L_DRESS,L_PAT,L_BOW,L_EYE,L_N};static int lk[L_N]={0,0,0,0,0,0};static int oplay=1,obub=1,osay=1,osnd=1,oclk=1,obri=1;
static const u32 HC[7]={0x9a4a2c,0x5a3424,0xd8a24c,0x2e2430,0xc8a8b4,0x7a4a8a,0x3f7a86},DC_[8]={0xe08a96,0xc8404a,0xf0c050,0x6aa87a,0x5f8fc0,0x8a6ab8,0xf0e6d8,0x3a3a56},BC_[6]={0xf6d080,0xe05a6a,0x7fc8d8,0xffffff,0x9a7ad0,0},EC_[5]={0x35506a,0x3f6a3c,0x5a3a24,0x6a4a8a,0x2a2a30};
static const u8 LN_[L_N]={7,4,8,4,6,5};
#define HAIR HC[lk[L_HAIR]]
#define SKIN 0xf2bd98
#define DRESS DC_[lk[L_DRESS]]
/* walk phase ph, moving 0..1, twirl -1 or 0..1, wave, blink, face 0 front 1 side, talk */
static int opkijk=0; /* she looks up, thinking */
static int sit=0,arm=0;static float sway=0,armx=1,army=0; /* idle pose: on the floor; arms 1 up, 2 to the fire, 3 book, 4 petting, 5 on hips, 6 pointing along armx,army */
static void glovia(float ph,float mv,float tw,float wv,int blink,int side,float talk){memset(sm,0,sizeof sm);float cx=36;float sw=sinf(ph),bob=mv*fabsf(sw)*1.4f+(1-mv)*.5f*(1+sinf(ot*2.2f));bob=roundf(bob);float tA=tw>=0?tw*6.2832f*2:0;float open=tw>=0?sinf(cl(tw,0,1)*3.1416f):0;int back=tw>=0&&cosf(tA)<-.2f;float sx=tw>=0?sinf(tA):0;float Y=66;
 float hy=Y-16-bob;if(sit)hy=Y-7-(bob>0); /* hip */
 float hair=(mv*1.6f)+open*3.f*(sx>0?1:-1);
 /* hair behind */
 for(int j=0;j<(lk[L_CUT]==1?17:lk[L_CUT]>1?13:29);j++){float w=lk[L_CUT]==1&&j>9?9.6f:j<14?8.6f:8.6f-(j-14)*.10f-(j>25?(j-25)*1.2f:0);float off=-hair*(j/14.f)+.7f*sinf(ot*2+j*.3f)*(j/20.f);for(int x=-w;x<=w;x++){float a=x/w;sp1(cx+x+off-side*1.2f,hy-31+j,dk(HAIR,.92f-.22f*a+(((x+20)%4)==0?-.12f:0)));}}
 if(lk[L_CUT]==2)sdisc(cx+sway*.8f,hy-34,4.6f,4.2f,HAIR,.6f); /* bun */
 if(lk[L_CUT]==3)for(int e=-1;e<=1;e+=2)for(int j=0;j<21;j++){float o=e*(8.4f+j*.10f)-hair*(j/14.f)+.7f*sinf(ot*2+j*.3f)*(j/20.f);int wd=j>18?1:2;for(int x=-wd;x<=wd;x++)sp1(cx+o+x,hy-19+j,j==17?(BC_[lk[L_BOW]]?BC_[lk[L_BOW]]:0xf6d080):dk(HAIR,1.05f-.12f*x-((j+(x>0))%4==0?.28f:0)));} /* two braids */
 /* legs, bare feet */
 if(sit)for(int k=0;k<2;k++){int d=k?1:-1;slimb(cx+d*3,Y-4,cx+d*10,Y-3,3,k?SKIN:dk(SKIN,.9f));slimb(cx+d*10,Y-3,cx+d*2,Y-1,3,k?SKIN:dk(SKIN,.84f));}
 else for(int k=0;k<2;k++){float p=ph+(k?3.1416f:0);float f=mv*sinf(p)*5.f,l=mv*cl(cosf(p),0,1)*3.f;float x0=cx+(k?1.7f:-1.7f)*(1-.6f*side*mv);float fx=x0+f+(tw>=0?(k?1:-1)*open*1.2f:0);u32 c=k?SKIN:dk(SKIN,.84f);slimb(x0,hy,x0+f*.6f+l*.5f,hy+8-l*.5f,3,c);slimb(x0+f*.6f+l*.5f,hy+8-l*.5f,fx-l*.6f,Y-2-l,3,c);sp1(fx-l*.6f-1,Y-1-l,c);sp1(fx-l*.6f,Y-1-l,c);sp1(fx-l*.6f+1,Y-1-l,c);sp1(fx-l*.6f+(side?2:k?2:-2),Y-1-l,dk(c,.9f));}
 /* dress */
 float wind=mv*1.4f;for(int j=0;j<20;j++){float y=hy-13+j;float w=j<3?4.6f-j*.2f:j<7?3.7f:3.9f+(j-7)*(.52f+open*.62f);if(sit&&j>7){if(j>15)break;w+=(j-7)*.5f;}float lift=j>7?open*(j-7)*.34f:0;float lag=j>7?-wind*(j-7)/12.f+(j-7)*.10f*sinf(ph*2)*mv:0;for(int x=-floorf(w);x<=floorf(w);x++){float a=x/(w+.01f);int fold=j>7&&(((int)(x*1.0f+40+lag*2+sx*6))%4==0);u32 c=dk(DRESS,1.08f-.24f*a-(fold?.16f:0)+(j==19?.1f:0));{int P_=lk[L_PAT],xx=(int)(x+40),jj=j;u32 pc=lk[L_DRESS]==6?0xe08a96:0xfff0dc;if(P_==1&&j>7&&((xx+(jj/4&1)*3)%6)<2&&jj%4<2)c=dk(pc,1.0f-.2f*a);if(P_==2&&(jj%5)<2)c=mix(c,pc,.7f);if(P_==3&&j>7&&((xx%6)<2||(jj%6)<2))c=mix(c,(xx%6)<2&&(jj%6)<2?0x2a1a30:pc,.45f);}if(j==7)c=0xfff0dc;if(j>=18)c=mix(c,0xfff0dc,.55f);sp1(cx+x+lag,y-lift,c);}}
 if(!back){sp1(cx-1,hy-12,0xfff0dc);sp1(cx+1,hy-12,0xfff0dc);sp1(cx,hy-11,0xfff0dc);}
 /* arms */
 {float a=mv*sinf(ph+3.1416f)*3.2f;float ax=cx-4.6f,bx2=cx+4.4f,sy=hy-11;if(tw>=0){slimb(ax,sy,ax-6*open-1,sy+4-3*open,2,SKIN);slimb(bx2,sy,bx2+6*open+1,sy+4-3*open,2,SKIN);}
  else if(arm==1){float u=sinf(ot*3)*.8f;slimb(ax,sy,ax-5,sy-7,2,dk(SKIN,.9f));slimb(ax-5,sy-7,ax-5+u,sy-17,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+5,sy-7,2,SKIN);slimb(bx2+5,sy-7,bx2+5+u,sy-17,2,SKIN);}
  else if(arm==2){float u=sinf(ot*5)*.8f;slimb(ax,sy,cx+4,sy+4,2,dk(SKIN,.9f));slimb(cx+4,sy+4,cx+10+u,sy+2,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+4,sy+3,2,SKIN);slimb(bx2+4,sy+3,bx2+8-u,sy,2,SKIN);}
  else if(arm==3){slimb(ax,sy,ax-2,sy+5,2,dk(SKIN,.9f));slimb(ax-2,sy+5,cx-4,sy+7,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+2,sy+5,2,SKIN);slimb(bx2+2,sy+5,cx+4,sy+7,2,SKIN);}
  else if(arm==4){float u=sinf(ot*6)*2;slimb(ax,sy,ax-1,sy+7,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+5,sy+4,2,SKIN);slimb(bx2+5,sy+4,bx2+10+u,sy+6,2,SKIN);}
  else if(arm==5){slimb(ax,sy,ax-5,sy+4,2,dk(SKIN,.9f));slimb(ax-5,sy+4,ax,sy+8,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+5,sy+4,2,SKIN);slimb(bx2+5,sy+4,bx2,sy+8,2,SKIN);}
  else if(arm==6){float r=10.5f+1.2f*sinf(ot*7);slimb(ax,sy,ax-4,sy+4,2,dk(SKIN,.9f));slimb(ax-4,sy+4,ax,sy+8,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+armx*r,sy+army*r,3,SKIN);sp1(bx2+armx*(r+1.6f),sy+army*(r+1.6f),SKIN);sp1(bx2+armx*(r+2.6f),sy+army*(r+2.6f),SKIN);}
  else if(arm==8){float u=1.2f*sinf(ot*8),v=1.2f*cosf(ot*8);slimb(ax,sy,ax-4,sy-1,2,dk(SKIN,.9f));slimb(ax-4,sy-1,cx-3+u,sy-8+v,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+4,sy-1,2,SKIN);slimb(bx2+4,sy-1,cx+4-u,sy-8+v,2,SKIN);} /* both fists in her eyes */
  else if(arm==7){float u=sinf(ot*5.2f)>.55f?-1:0;slimb(ax,sy,ax+1,sy+6,2,dk(SKIN,.9f));slimb(ax+1,sy+6,cx+3,sy+5,2,dk(SKIN,.9f));slimb(bx2,sy,bx2+4,sy+4,2,SKIN);slimb(bx2+4,sy+4,cx+side*2+2,sy-2+u,2,SKIN);} /* a finger at her chin */
  else{slimb(ax,sy,ax-1+a*.7f,sy+9,2,dk(SKIN,.9f));if(wv>0){float w=sinf(ot*9)*2*wv;slimb(bx2,sy,bx2+4,sy-4,2,SKIN);slimb(bx2+4,sy-4,bx2+5+w,sy-11,2,SKIN);}else slimb(bx2,sy,bx2+1-a*.7f,sy+9,2,SKIN);}sp1(ax,sy-1,DRESS);sp1(ax-1,sy,DRESS);sp1(bx2,sy-1,DRESS);sp1(bx2+1,sy,DRESS);}
 /* head */
 float hx=cx+side*.8f+sway,hY=hy-22;sdisc(hx,hY-1,9.4f,9.2f,HAIR,.72f);if(!back){sdisc(hx+side*1.2f,hY+1,7.6f,7.2f,SKIN,.8f);
  for(int x=-8;x<=8;x++){int d=4-abs(x+3-side*2)/3+((x&3)==0?1:0);for(int j=0;j<d;j++)sp1(hx+x,hY-7+j,dk(HAIR,1.12f-.03f*x-(j==d-1?.2f:0)));}for(int s=-1;s<=1;s+=2)for(int j=0;j<9-(s>0?side*4:0);j++)sp1(hx+s*8,hY-3+j,dk(HAIR,s<0?1.1f:.8f));
  int ex=hx+side*2;for(int s=-1;s<=1;s+=2){int x=ex+(s<0?-4:2)+(side&&s<0?1:0);if(blink){sp1(x,hY+3,0x5a2a20);sp1(x+1,hY+3,0x5a2a20);}else{for(int j=0;j<4;j++)for(int i=0;i<2;i++)sp1(x+i,hY+j-opkijk,j==0?0x3a1c1c:EC_[lk[L_EYE]]);sp1(x,hY+1-opkijk,0xffffff);}sp1(x+(s<0?-1:1),hY+5,0xf09a90);sp1(x+(s<0?0:2),hY+5,0xf09a90);}
  if(talk>.3f){sp1(ex-1,hY+6,0x9a3a3a);sp1(ex,hY+6,0x9a3a3a);sp1(ex-1,hY+7,0xd86a6a);sp1(ex,hY+7,0xd86a6a);}else{sp1(ex-2,hY+5,0xb0505a);sp1(ex-1,hY+6,0xb0505a);sp1(ex,hY+6,0xb0505a);sp1(ex+1,hY+5,0xb0505a);}}
 else for(int x=-6;x<=6;x+=3)for(int j=0;j<10;j++)sp1(hx+x,hY-5+j,dk(HAIR,.82f));
 if(ncap){for(int j=0;j<7;j++){float w=9.4f-j*.75f;for(int x=-w;x<=w;x++)sp1(hx+x,hY-5-j,dk(((j/2)&1)?0x5f78b8:0x8fa6dc,1.08f-.03f*x));}for(int x=-9;x<=9;x++)sp1(hx+x,hY-4,0xf4f0ea);for(int k=0;k<11;k++){float a=k/10.f;for(int q=0;q<4-k/4;q++)sp1(hx+2+a*10,hY-11-3*sinf(a*3.1f)+a*9+q,dk(0x7f96cc,1-.02f*k));}sdisc(hx+13,hY-1+(int)(.8f*sinf(ot*3)),2.2f,2.2f,0xffffff,.7f);}
 /* small bow */
 if(!back&&!ncap&&BC_[lk[L_BOW]]){u32 bw=BC_[lk[L_BOW]],bd=dk(bw,.88f);int b=hx-6;sp1(b,hY-8,bw);sp1(b-1,hY-9,bw);sp1(b+1,hY-9,bw);sp1(b-2,hY-8,bw);sp1(b+2,hY-8,bw);sp1(b-1,hY-7,bd);sp1(b+1,hY-7,bd);}
}

static void note(float x,float y,int k,u32 c){int X=x,Y=y;for(int o=1;o>=0;o--){u32 q=o?0x24141c:c;fr_(X+o,Y+5+o,3,2,q);fr_(X+2+o,Y+o,1,6,q);if(k&1){fr_(X+6+o,Y+4+o,3,2,q);fr_(X+8+o,Y-1+o,1,6,q);fr_(X+2+o,Y-1+o,7,2,q);}else fr_(X+3+o,Y+o,2,2,q);}}
static void notes(int x,int y,float t){static const u32 C[3]={0xf6d080,0xe08a96,0x9fc4d8};for(int k=0;k<3;k++){float a=fmodf(t*.55f+k/3.f,1);if(t*.55f+k/3.f<1&&k)continue;if(a>.9f)continue;note(x+(k&1?-24:14)+4*sinf(a*7+k),y-a*34,k,C[k]);}}

static void lq(int x,int y,u32 c);static const int katl=1;
static void cat(int x,int y,int dir,int pose,float t){u32 a=0xe08a3c,b=0xb0602a,w=0xfff0dc;
 #define CP(i,j,c) (katl?lq(x+(i)*dir,y+(j),c):(void)fp(x+(i)*dir,y+(j),c))
 if(pose==3){float br=.7f*sinf(t*1.6f);for(int j=-11;j<=0;j++)for(int i=-11;i<=11;i++){float X=i/11.f,Y=(j+5.2f)/(5.6f+br*.5f);if(X*X+Y*Y>1)continue;CP(i,j,j>-2?w:((i+22)%5==0&&j<-4)?b:a);}for(int k=0;k<15;k++){float A=.5f+k*.17f;CP((int)(11.5f*cosf(A)),(int)(-2+3.2f*sinf(A)),k>11?w:b);CP((int)(11.5f*cosf(A)),(int)(-3+3.2f*sinf(A)),a);}
  for(int i=3;i<=11;i++)for(int j=-10;j<=-4;j++)if(!((i==3||i==11)&&(j==-10||j==-4)))CP(i,j,j>-6?w:a);for(int j=0;j<3;j++){CP(4,-11-j,b);CP(10,-11-j,b);}CP(5,-7,0x241620);CP(6,-7,0x241620);CP(8,-7,0x241620);CP(9,-7,0x241620);CP(7,-6,0xd0606a);return;}
 int lk5=pose==5?3:0;if(pose==5){pose=0;y+=0;}int was=pose==4;if(was)pose=2;
 if(pose==0){int s=((int)(t*9))&3;for(int i=-9;i<=6;i++)for(int j=-11;j<=-5;j++){if((i==-9||i==6)&&(j==-11||j==-5))continue;CP(i,j,(((i+20)%4)==0&&j<-7)?b:j==-5?w:a);}for(int k=0;k<4;k++){int X=k<2?-7+k*3:2+(k-2)*3,o=((k+s)&1)?1:-1;for(int j=-4;j<=0;j++)CP(X+(j>-2?o:0),j,j==0?w:k&1?b:a);}for(int k=0;k<9;k++)for(int q=0;q<2;q++)CP(-10-k/3+q,-10-k+(int)(sinf(t*4+k*.4f)),k>6?w:a);
  y+=lk5;for(int i=5;i<=12;i++)for(int j=-17;j<=-10;j++){if((i==5||i==12)&&(j==-17||j==-10))continue;CP(i,j,a);}for(int j=0;j<3;j++){CP(6,-18-j,b);CP(11,-18-j,b);if(j<2){CP(7,-18-j,a);CP(10,-18-j,a);}}CP(8,-14,0x241620);CP(11,-14,0x241620);CP(10,-12,0xd0606a);CP(9,-11,w);CP(11,-11,w);}
 else{for(int j=-12;j<=0;j++){int h=j<-8?4:j<-3?5:6;for(int i=-h;i<=h-1;i++)CP(i,j,(((j+20)%4)==0&&i<0)?b:(i>0&&j>-9)?w:a);}for(int k=0;k<10;k++)CP(-6-(k<6?k/2:3),-k/2-(k>5?(int)(1.5f+1.5f*sinf(t*3)):0),a);
  for(int i=-4;i<=5;i++)for(int j=-21;j<=-12;j++){if((i==-4||i==5)&&(j==-21||j==-12))continue;CP(i,j,j==-20&&(i&1)?b:a);}for(int j=0;j<3;j++){CP(-3,-22-j,b);CP(4,-22-j,b);if(j<2){CP(-2,-22-j,a);CP(3,-22-j,a);}}int cl_=pose==2;for(int e=0;e<2;e++){int X=e?3:-1;CP(X,-17,0x241620);if(cl_)CP(X-1,-16,0x241620),CP(X+1,-16,0x241620);else CP(X,-16,0x241620);}CP(1,-15,0xd0606a);CP(0,-14,w);CP(2,-14,w);if(was){int o=(int)(t*5)&1;for(int k=0;k<6;k++){CP(5-k/3,-8-k-o,a);CP(6-k/3,-8-k-o,b);}CP(3,-14-o,w);CP(4,-14-o,w);}}}

static void heart(int x,int y,u32 c){static const u8 HB[5]={0x1b,0x1f,0x1f,0x0e,0x04};for(int o=1;o>=0;o--)for(int j=0;j<5;j++)for(int i=0;i<5;i++)if(HB[j]>>i&1)fp(x+i+o,y+j+o,o?0x24141c:c);}
