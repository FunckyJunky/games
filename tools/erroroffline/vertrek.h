/* vertrek.h - only on the phone (the one app): Glovia leaves the hut, climbs into her drone and flies to him. vlieg(1) starts it, it stays among the clouds until the page of the
 * drone is ready, vlieg(2) lets the clouds close, vlieg(0) stops it. vliegt(): 0 nothing, 1 busy, 2 among the clouds, 3 everything is white: now the drone may take over.
 * The drone is the one of tools/drone/bake/atlas.py, pixel for pixel, but with her as she looks now. */
static int vlsn=0; /* 1: the drone waits already, so she hurries (three seconds in all) */
static float vl=-1,vlk=0,vle=-1;static int vlr=0,vls=0;
static u32 vp_[104][112];static u8 vm_[104][112];
static void vr_(int x,int y,int w,int h,u32 c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)if(x+i>=0&&x+i<112&&y+j>=0&&y+j<104){vp_[y+j][x+i]=c;vm_[y+j][x+i]=1;}}
static void vring(int x,int y,int b,int k,int on){static const int RW_[8]={13,11,8,4,2,5,9,12};int w=on?RW_[k&7]:13;if(on){vr_(x-14,y,29,3,b?0x7a5a88:0x4f78b8);vr_(x-14,y,29,1,b?0x4f78b8:0x86b8e0);vr_(x-w,y-2,2*w+1,1,0xffffff);vr_(x-14,y+2,29,1,b?0x27315f:0x3a4b86);}else{vr_(x-14,y,29,2,0x3a4b86);vr_(x-14,y,29,1,0x86b8e0);}vr_(x-2,y-3,5,3,0xf6d080);vr_(x-1,y+3,3,3,0x14101f);}
/* seat: is she in it; k: turn of the propellers, on: do they turn */
static void vdrone(int seat,int k,int on){memset(vm_,0,sizeof vm_);const int cx=56,cy=68;for(int s=-1;s<2;s+=2){for(int q=0;q<18;q++)vr_(cx+s*(18+q),cy-1-q/9,1,3,0x1b1f3f);vring(cx+s*32,cy-9,1,k,on);}
 if(seat)for(int y=0;y<72;y++)for(int x=0;x<72;x++)if(sm[y][x]&&y+cy-54<cy+4)vr_(x+cx-36,y+cy-54,1,1,sp[y][x]);
 for(int j=0;j<24;j++){int w=24*sqrtf(fmaxf(0,1-powf(j/25.f,2.2f)));for(int x=-w;x<=w;x++){u32 c=x<w*.35f?0xfff0dc:x<w*.75f?0xcbb8b8:0x7a5a88;if(j>=4&&j<=9)c=x<-w*.55f?0x86b8e0:x<w*.5f?0x4f78b8:0x3a4b86;if(j<2)c=x<w*.4f?0xf6d080:0xd8c078;if(x==w||x==-w)c=0x14101f;vr_(cx+x,cy+j,1,1,c);}if(j==23)vr_(cx-w,cy+24,2*w+1,1,0x14101f);}
 for(int x=-23;x<24;x++)if(!vm_[cy-1][cx+x])vr_(cx+x,cy-1,1,1,0x14101f);{static const int L[7]={2,3,4,4,4,3,2},I[5]={2,3,3,3,2};for(int i=0;i<7;i++)vr_(cx-L[i],cy+12+i,2*L[i]+1,1,0xd2603a);for(int i=0;i<5;i++)vr_(cx-I[i],cy+13+i,2*I[i]+1,1,0xf6d080);vr_(cx-2,cy+14,2,2,0xfff0dc);}
 for(int s=-1;s<2;s+=2){vr_(cx+s*13-1,cy+21,2,8,0x14101f);vr_(cx+s*13-8,cy+29,17,2,0x7a5a88);vr_(cx+s*13-8,cy+31,17,1,0x14101f);for(int q=0;q<18;q++){vr_(cx+s*(23+q),cy+5+q/8,1,3,0x27315f);vr_(cx+s*(23+q),cy+5+q/8,1,1,0x3a4b86);}vring(cx+s*38,cy+7,0,k+3,on);}
 vr_(cx-21,cy-17,1,17,0xcbb8b8);vr_(cx-22,cy-20,3,3,((int)(ot*3)&1)?0xff6fae:0xa8647a);}
/* the drone on the screen: x,y = the middle under its feet, k = size, tilt = how far it leans */
static void vshow(float x,float y,float k,float tilt,float li){int R=58*k+4,U=104*k;for(int j=-U;j<=2*k+2;j++)for(int i=-R;i<=R;i++){int X=x+i,Y=y+j+i*tilt;if(X<0||X>=W||Y<0||Y>=H)continue;int a=fm_fi(i/k-j*tilt*.4f/k+56),b=fm_fi(j/k+100);if(a<0||a>=112||b<0||b>=104||!vm_[b][a])continue;put(X,Y,li<.99f?dk(vp_[b][a],li):vp_[b][a]);}}
/* she herself out of doors, feet at x,y */
static void vher(float x,float y,float k,int flip,float li){int R=36*k+1;for(int j=-66*k-1;j<=6*k;j++)for(int i=-R;i<=R;i++){int X=x+i,Y=y+j;if(X<0||X>=W||Y<0||Y>=H)continue;int a=fm_fi(i/k+36),b=fm_fi(j/k+66);if(flip)a=71-a;if(a<0||a>=72||b<0||b>=72||!sm[b][a])continue;put(X,Y,li<.99f?dk(sp[b][a],li):sp[b][a]);}}
static void vshade(float x,float y,float w,float h){for(int j=-h;j<=h;j++)for(int i=-w;i<=w;i++){int X=x+i,Y=y+j;if(i*i/(w*w)+j*j/(h*h)<1&&((X+Y)&1)&&X>=0&&X<W&&Y>=0&&Y<H){u8*p=fb[Y][X];p[0]*=.45f;p[1]*=.45f;p[2]*=.55f;}}}
/* flying through clouds, straight at us. a = how thick */
static void vclouds(float a){float d=dayl_();u32 A=mix(0x4a5878,0xffffff,d),B=mix(0x2c3850,0xcfe0ea,d);for(int i=0;i<11;i++){float z=fmodf(ot*.62f+i/11.f,1),r=z*z*(150+60*hf(i,2)),an=hf(i,1)*6.28f+(int)(ot*.62f+i/11.f)*2.4f;if(hf(i,3)>a)continue;qcloud(120+r*1.2f*cosf(an),96+r*sinf(an),.3f+z*z*4.2f,A,B);}}
#define VT0 1.15f /* she leaves the room */
#define VT1 3.05f /* she is at the drone */
#define VT2 4.55f /* off the ground */
#define VT3 6.7f  /* among the clouds */
static void vlieg_teken(float dt){if(vlsn&&vl<VT3)dt*=vl<VT0?1.7f:vl<VT1?2.4f:vl<VT2?3.6f:2.8f;vl+=dt;float t=vl,d=dayl_(),li=.62f+.38f*d;int pk=(int)(ot*24)&7;static float vx_=0;ncap=0;sit=0;int bl=fmodf(ot,2.9f)<.13f,tk=voxt<voxl&&sinf(ot*19)>-.2f;voxt+=dt;
 if(vlr&&t<VT0){float g=t-.42f;room();if(t<dt*1.5f)vx_=0;arm=g<0?1:0;int x=(int)gx-(int)cam;if(g<0)glovia(0,0,-1,0,0,0,0);else glovia(t*17,1,-1,0,0,1,0);lit_blit(x-(g>0?(int)(g*g*420):0),gy-(g<0?(int)(9*fabsf(sinf(t*15))):0),0,1);arm=0;mword("Ik pak de drone!",0);if(t<VT0-.18f)return;}
 if(t<VT3+.12f){ /* outside, in front of the hut */
  float q=ss(VT0,VT1,t),up=ss(VT2,VT3,t),z=1.25f+.75f*q-.62f*ss(VT2,VT3-.5f,t),cx=mixf_(236,204,q),cy=mixf_(236,272,q)-46*ss(VT2,VT3,t);const float DX=178,DY=322;
  static u8 k[H][W][3];int mixi=vlr&&t<VT0+.02f;if(mixi)memcpy(k,fb,sizeof fb);
  outside(cx,cy,z,0,1);float x,y;
  #define VX(X) (((X)-cx)*z+120)
  #define VY(Y) (((Y)-cy)*z+101)
  /* the door: warm light inside, the leaf folds to the left */{float o=ss(VT0+.05f,VT0+.35f,t)*(1-.0f);int a=VX(216),b=VX(236),c=VY(234),e=VY(274);if(o>0){rect(a,c,(int)((b-a)*1.f),e-c,0xf6b450);for(int j=c;j<e;j++)for(int i=a;i<b;i++)if(i>=0&&i<W&&j>=0&&j<H&&(B4[j&3][i&3]+.5f)/16<(j-c)/(float)(e-c)*.8f)put(i,j,0xc8702c);int w=(b-a)*(1-o*.72f);rect(a,c,w,e-c,dk(0xc85a50,.5f+.4f*d));for(int i=0;i<3;i++)rect(a,c+(e-c)*(i*13+2)/40,w,1,0x7a2a28);
    /* the light on the ground */for(int j=0;j<26*z;j++)for(int i=-j*.3f;i<(b-a)+j*.3f;i++){int X=a+i,Y=e+4*z+j;if(X>=0&&X<W&&Y>=0&&Y<H&&(B4[Y&3][X&3]+.5f)/16<.42f*(1-j/(26*z))*(1-d*.6f))put(X,Y,0xe8a850);}}}
  /* she walks to it, and hops over the edge */
  float w_=cl((t-VT0-.38f)/(VT1-VT0-.75f),0,1),hop=cl((t-VT1+.37f)/.42f,0,1);int in=hop>=1;x=mixf_(226,DX+24,w_);y=mixf_(275,DY-2,w_*w_*.4f+w_*.6f);
  float sq=in?expf(-(t-VT1)*7)*sinf((t-VT1)*24)*2.2f:0;int on=t>VT1+.35f;float shk=on&&up<=0?.7f*sinf(ot*41):0;
  arm=in&&t<VT2?1:0;if(in){sway=0;glovia(0,0,-1,arm,bl,0,tk);}vdrone(in,on?pk:0,on);
  float X=VX(DX)+shk,Y=VY(DY)+sq*z,K=z*.62f,tl=0;
  if(up>0){float u=(t-VT2)/(VT3-VT2),e=u*u;/* first straight up, then a bow through the sky and right at us */float rise=ss(0,.42f,u),near_=ss(.45f,1,u);X=mixf_(VX(DX),62,rise);X=mixf_(X,120,near_);Y=VY(DY)-(14+66*z)*rise*.9f;Y=mixf_(Y,206,near_*near_);K=z*.62f+3.1f*powf(near_,2.6f);tl=.16f*sinf(u*6.0f)*(1-near_*.5f);(void)e;}
  if(up<.5f){float s=1-up*1.4f;vshade(VX(DX),VY(DY)+2*z,26*z*s,4*z*s);}
  if(on&&up<.6f)for(int i=0;i<26;i++){float a=fmodf(ot*(1.6f+hf(i,2))+hf(i,1),1),s=i&1?1:-1;fr_(VX(DX)+s*(12+a*46)*z,VY(DY)-a*13*z*hf(i,3),2,i%3?1:2,i%3?mix(0x3a4a30,0xa8b870,d):mix(0x5a5068,0xe8dcc0,d));}
  if(!in&&w_>=0&&t>VT0+.36f){int run=w_<1;glovia(t*17,run?1:0,-1,0,bl,run?1:0,0);float hy=hop>0?-34*sinf(hop*3.14f)-14*hop:0,hx=hop>0?-24*hop:0;if(hop<.5f){vshow(X,Y,K,0,li);vshade(VX(x+hx),VY(y)+1,8*z,2*z);vher(VX(x+hx),VY(y+hy),z*.62f,1,li);}else{vher(VX(x+hx),VY(y+hy),z*.62f,1,li);vshow(X,Y,K,0,li);}}else vshow(X,Y,K,tl,li);arm=0;
  if(t>VT2-.25f&&t-dt<=VT2-.25f)voxf(GC(9));
  mword(t<VT1?"Ik pak de drone!":t<VT2-.3f?"Riem vast...":t<VT3-.7f?"Kijk uiiiit!":0,0);
  if(t>VT3-.55f)vclouds(ss(VT3-.55f,VT3,t));
  if(mixi)for(int yy=0;yy<H;yy++)for(int xx=0;xx<W;xx++){float p=cl((t-VT0+.18f)/.18f,0,1);if((B4[yy&3][xx&3]+.5f)/16>p)memcpy(fb[yy][xx],k[yy][xx],3);}
  if(t>VT3-.14f){float p=ss(VT3-.14f,VT3+.04f,t);u32 c=mix(0x4a5878,0xffffff,d);for(int yy=0;yy<H;yy++)for(int xx=0;xx<W;xx++)if((B4[yy&3][xx&3]+.5f)/16<p)put(xx,yy,c);}return;}
 /* among the clouds, on the way to him */
 u32 S0=mix(0x141c34,0x5a9cd0,d),S1=mix(0x2c3858,0xcfe8f4,d);for(int y=0;y<H;y++)for(int x=0;x<W;x++)put(x,y,(B4[y&3][x&3]+.5f)/16<y/200.f?S1:S0);if(d<.4f)for(int i=0;i<50;i++)put(hf(i,1)*W,hf(i,2)*150,0xfff2c0);
 vclouds(.62f);arm=((int)(t*.31f)&1)&&fmodf(t,3.2f)<1.7f?1:0;sway=1.5f*sinf(ot*1.7f);glovia(0,0,-1,arm,bl,0,0);sway=0;vdrone(1,pk,1);vshow(120+20*sinf(ot*.9f),176+7*sinf(ot*1.9f),1.5f,.10f*cosf(ot*.9f),fmaxf(li,.8f));arm=0;
 {float d2=dayl_();u32 A=mix(0x4a5878,0xffffff,d2),B=mix(0x2c3850,0xcfe0ea,d2);for(int i=0;i<4;i++){float z=fmodf(ot*.8f+i*.25f,1);if(z<.35f)continue;float s=i&1?1:-1;qcloud(120+s*(70+z*z*150),190+z*40-i*9,1+z*z*4,A,B);}}
 for(int i=0;i<14;i++){float a=fmodf(ot*1.3f+hf(i,1),1),an=hf(i,2)*6.28f;for(int r=0;r<7;r++)put(120+(40+a*130+r)*cosf(an),100+(40+a*130+r)*sinf(an),0xffffff);}
 mword("Ik kom naar je toe!",0);if(vlk<.25f){vlk+=dt;float p=1-cl(vlk/.25f,0,1);for(int y=0;y<H;y++)for(int x=0;x<W;x++)if((B4[y&3][x&3]+.5f)/16<p)put(x,y,mix(0x4a5878,0xffffff,d));}
 if(vle>=0){vle+=dt;float p=cl(vle/.4f,0,1);for(int y=0;y<H;y++)for(int x=0;x<W;x++)if((B4[y&3][x&3]+.5f)/16<p)put(x,y,mix(0x4a5878,0xffffff,d));}}
EXP(vlieg) void vlieg(int v){if(v==1){if(vl>=0)return;vl=0;vlk=0;vle=-1;vlr=scr==0&&app<0&&!mon&&!menu&&quit<=0&&iris>=1;if(vlr)istop();else vl=VT0;xtk=-1;menu=0;}else if(v==2){if(vle<0)vle=0;if(vl<VT3)vl=VT3+.13f;}else{vl=vle=-1;vlsn=0;xtk=-1;sit=arm=0;}}
EXP(vliegsnel) void vliegsnel(int v){vlsn=v;}
/* she comes home: in at the door, and walks into the room */
EXP(thuis) void thuis(void){if(app>=0||menu||mon||quit>0)return;istop();gx=OX[0]+6;gy=188;gdir=1;mkx=OX[3]+20;mky=188;mvx=mvy=0;cam=0;}
EXP(vliegt) int vliegt(void){return vl<0?0:vle>(vlsn?.24f:.45f)?3:vl>VT3+(vlsn?.12f:.4f)?2:1;}
