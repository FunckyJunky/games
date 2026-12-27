/* today's episode of the radio play: fog, a white rowing boat with nobody in it, hot coffee, and a bell. play_draw(t), t = seconds in the sound; ot goes on after the end */
static const u32 FOG[10]={0x060a12,0x0c141e,0x14202c,0x1e2e3c,0x2c4050,0x3e5666,0x54707e,0x70909a,0x94aeb2,0xbccac4};
static void fogbank(float q,float y0,float y1,float dens,float sp){for(int y=y0;y<y1;y+=2)for(int x=0;x<W;x+=2){float n=fbm(x*.013f+q*sp,y*.045f+sp*40);float e=sinf(3.14f*(y-y0)/(y1-y0));float k=(n-.40f)*3.f*e*dens;if(k<=0)continue;for(int j=0;j<4;j++){int X=x+(j&1),Y=y+(j>>1);if(Y<202&&(B4[Y&3][X&3]+.5f)/16<k){u8*p=fb[Y][X];p[0]=p[0]*.45f+38;p[1]=p[1]*.45f+52;p[2]=p[2]*.45f+60;}}}}
static void oillamp(float x,float y,int k,float q){pb(x-3*k,y-9*k,6*k,k,0x5a4028);pb(x-k*.5f,y-12*k,k,3*k,0x5a4028);pb(x-3*k,y-8*k,6*k,7*k,0xf8c850);pb(x-1.5f*k,y-7*k+.6f*k*sinf(q*9),3*k,5*k,0xfff8d0);pb(x-3*k,y-8*k,k*.6f,7*k,0x5a4028);pb(x+2.4f*k,y-8*k,k*.6f,7*k,0x5a4028);pb(x-4*k,y-k,8*k,1.4f*k,0x7a5a34);}
static void grietje(float x,float y,float q,float a){
 #define GP(X,Y,c) put(x+(X)*cosf(a)-(Y)*sinf(a),y+(X)*sinf(a)+(Y)*cosf(a),c)
 for(int j=0;j<19;j++)for(float i=-46+j*.8f;i<50-j*1.2f;i+=.5f){float sh=i>26?-(i-26)*.36f:i<-34?(-34-i)*-.2f:0;GP(i,-15+j+sh,j<2?0xb8b09a:j<5?0x7a3430:j<14?0x24323e:0x4a1c20);}
 for(int j=0;j<23;j++)for(float i=-32;i<-8;i+=.5f)GP(i,-38+j,j<2?0x8a93a0:(j>5&&j<13&&i>-29&&i<-11&&((int)(i+30)%7)>0)?0xf0bc58:0x6e7a80);
 for(float j=0;j<58;j+=.5f){GP(10,-15-j,0x3a3030);GP(11,-15-j,0x1c1a20);}for(float j=0;j<44;j+=.5f){GP(10+j*.8f,-72+j*1.2f,0x3e4a52);GP(10-j*.45f,-72+j*.8f,0x3e4a52);}for(int j=-1;j<2;j++)for(int i=-1;i<2;i++)GP(10+i,-74+j,0xfff2c0);
 #undef GP
}
static void rowboat(float x,float y,float k,float q,int oars){for(int j=0;j<(int)(10*k);j++){float z=j/(10*k);float l=(25-z*z*9)*k;for(int i=-l;i<=l;i++){float sh=2.6f*k*powf(fabsf(i)/(25*k),3);pb(x+i,y-10*k+j-sh,1,1,z<.14f?0xffffff:z<.3f?0xb8c4c4:((int)(z*9)&1)?0xe6ebe4:0xccd6d2);}}
 for(int i=-20*k;i<20*k;i++){pb(x+i,y-11.4f*k-2.2f*k*powf(fabsf(i)/(25*k),3),1,2*k,0x3a3a40);}pb(x-9*k,y-12.4f*k,7*k,1.8f*k,0x9a7650);pb(x+5*k,y-12.4f*k,7*k,1.8f*k,0x9a7650);if(oars){pl(x-18*k,y-13.4f*k,x+12*k,y-14.6f*k,k,0xc89a60);pl(x-14*k,y-12.6f*k,x+17*k,y-13.4f*k,k,0xa87a48);}}
static void sea0(float q,int hz,float lx,float lit,float ry){for(int y=hz;y<202;y++)for(int x=0;x<W;x++){float d=y-hz+1.5f,z=50/d;float w=sinf(z*4+q*.6f+x*.012f)+.8f*(ns(x*.03f*z-q*.15f,z*5+q*.2f)-.5f);float v=1.1f+w*.42f+1.5f*expf(-d/9.f);float g=expf(-powf((x-lx-2.4f*sinf(y*.45f+q*1.6f))/(3+d*.09f),2))*lit*expf(-d/70.f);if(y>ry&&g>.2f+.35f*(B4[y&3][x&3]/16.f))put(x,y,g>.62f?0xf8c850:0x9a7438);else put(x,y,rp(FOG,10,v,x,y));}}
static void play_draw(float t){float q=floorf(ot*12)/12;PX=put;const float A=HO_KOFFIE-1.6f,B=HO_BEL-3.6f;
 if(t<A){ /* the boat glides to the light */
  float go=ss(HO_GLAS-7,HO_ROEI,t),near_=ss(HO_ROEI-2.2f,HO_ROEI+1.2f,t),hook=ss(HO_HAAK-.5f,HO_HAAK+2.2f,t);float lx=206-22*near_-24*hook,k=.5f+near_*.75f,ly=112+near_*36;int two=t<HO_GLAS-6?(fmodf(t,3.6f)<.25f||(fmodf(t,3.6f)>.55f&&fmodf(t,3.6f)<.8f)):1;
  for(int y=0;y<112;y+=2)for(int x=0;x<W;x+=2){float d=sqrtf((x-lx)*(x-lx)*.5f+(y-104)*(y-104));float v=1.0f+2.6f*powf(y/112.f,2)+2.2f*(fbm(x*.014f+q*.03f,y*.03f)-.5f)+2.2f*expf(-d/(20+24*near_))*(two?1:.3f);PUT2(FOG,10,v);}
  sea0(q,110,lx,two?1:.25f,near_>.05f?ly:110);fogbank(q,70,140,1.1f,.07f);
  float bob=1.2f*sinf(q*1.1f);if(near_>.05f){for(int i=-20*k;i<20*k;i+=2)put(lx+i,ly+3+(int)(1.5f*sinf(i*.6f+q*2)),0x70909a);rowboat(lx,ly+bob,k,q,t>HO_ROEI+1);oillamp(lx,ly+bob-11*k,k>.95f?1:1,q);}else if(two){rect(lx-1,104,4,4,0xffffff);rect(lx-3,105,8,2,0xf8c850);}
  glow(lx,ly-14*k,26+30*near_,0xf8c850,two?.6f:.15f);
  float gx_=8+go*48+18*hook;grietje(gx_,158+sinf(q*.9f)*1.3f,q,.02f*sinf(q*.8f));/* Harmen on deck */{int hx=gx_+24,hy=130+sinf(q*.9f)*1.3f;rect(hx-3,hy,7,13,0xe0b040);rect(hx-3,hy,2,13,0xf6d878);rect(hx-2,hy-5,5,5,0xd89a6c);rect(hx-2,hy-2,5,3,0xe8e4d8);rect(hx-4,hy-7,9,3,0xe0b040);if(t>HO_HAAK-.6f){float ex=hx+4+(lx-22*k-hx-4)*hook,ey=hy+4+(ly-13*k-hy-4)*hook;pl(hx+2,hy+4,ex,ey,2,0xa87a48);pl(ex,ey,ex+3,ey+4,2,0xb8c4c4);}else if(t<HO_GLAS-5){int on=two;pb(hx+4,hy+3,3,3,on?0xffffff:0x8a7a4a);}}
  if(t>HO_GLAS+1&&t<HO_ROEI-2.4f){const char*s=t<HO_GLAS+4.6f?"Harmen, zijn we er al?":"Nee. Slapen!";int w=tlen(s,1)+12;rect(18,176,w,19,0xf4ead0);rect(18,176,w,1,0xffffff);rect(34,172,5,4,0xf4ead0);T(s,24,175,1,0x2a2430);}
  fogbank(q,120,196,.85f,.12f);
  /* the camera is close to him first, and goes back when the boat turns */{float z=1-ss(HO_GLAS-12,HO_GLAS-7,t);if(z>.01f){static u8 k_[202][W][3];memcpy(k_,fb,sizeof k_);float Z=1+z*1.05f,cx=120-64*z,cy=101+13*z;for(int y=0;y<202;y++)for(int x=0;x<W;x++){int X=cx+(x-120)/Z,Y=cy+(y-101)/Z;memcpy(fb[y][x],k_[Y<0?0:Y>201?201:Y][X<0?0:X>=W?W-1:X],3);}}}
 }else if(t<B){ /* on the bench: lantern and a cup that steams */
  float u=t-A;for(int y=0;y<202;y++)for(int x=0;x<W;x++){float d=sqrtf((x-72)*(x-72)+(y-84)*(y-84)*1.2f);float v;if(y<58){v=1.0f+3.4f*expf(-d/60.f)+1.6f*(fbm(x*.02f+q*.05f,y*.05f)-.5f);put(x,y,rp(FOG,10,v,x,y));}else{int pk=(y-58)/29;float e=(y-58)%29;v=2.0f+6.0f*expf(-d/82.f)+(ns(x*.03f+pk*9,e*.5f)-.5f)*1.7f+(e<2?-1.8f:e<4?1:0);put(x,y,rp(PTH,8,v,x,y));}}
  /* side of the white boat */for(int x=0;x<W;x++){int y0=40+(x-120)*(x-120)*.0012f;for(int y=y0;y<y0+17;y++)put(x,y,rp(FOG,10,(y<y0+3?8.6f:6.6f)-fabsf(x-72)/52.f,x,y));}
  oillamp(72,132,6,q);glow(72,104,84,0xf8c850,.35f);
  /* cup */{float cx=164,cy=134;for(int j=0;j<38;j++){float w=19-j*.10f;for(int i=-w;i<=w;i++){float a=i/w;u32 c=a<-.55f?0xf6f0dc:a<.3f?0xd8d0bc:0x8f8a86;if(j>11&&j<16)c=a<.1f?0x4a7aa0:0x2c4a68;put(cx+i,cy-20+j,c);}}for(int k=0;k<40;k++){float a=-1.4f+k*.07f;pb(cx+18+11*cosf(a),cy-3+12*sinf(a),4,4,a<.2f?0xc8c0ac:0x8f8a86);}po(cx,cy-20,19,5.4f,0xf6f0dc,0xe0d8c4,0xb8b0a0);po(cx,cy-19.4f,16,4,0x6a4228,0x4a2a1a,0x3a2014);
   float dm=ss(HO_DAMP-4,HO_DAMP,t);for(int k=0;k<26;k++){float a=fmodf(q*.30f+k/26.f,1);float X=cx+(k%3-1)*8+7*sinf(a*6+k*1.3f)*a*1.6f,Y=cy-24-a*84;int R=2+a*7;for(int j=-R;j<=R;j++)for(int i=-R;i<=R;i++)if(i*i+j*j<=R*R&&(B4[(int)(Y+j)&3][(int)(X+i)&3]+.5f)/16<(.3f+.5f*dm)*(1-a))put(X+i,Y+j,0xe6ebe4);}}
  /* his hand comes above it */{float h=ss(HO_KOFFIE+1.0f,HO_KOFFIE+2.6f,t);if(h>0){float X=258-h*78,Y=70+1.5f*sinf(q*2);pl(260,Y-10,X+20,Y+2,24,0xd0a030);pl(X+26,Y-9,X+26,Y+15,6,0xf0c858);po(X+7,Y+4,17,9,0xe8b088,0xc88a60,0x9a6444);for(int k=0;k<4;k++)pl(X-3+k*6,Y+8,X-7+k*6,Y+20-(k==0?4:0),5,k&1?0xd89a70:0xc88a60);}}
  if(u<.3f)fade(u/.3f);
 }else{ /* behind his back: the bell of his own ship */
  float u=t-B,ring=t>HO_BEL-.15f?1:0,z=t-HO_BEL;float sw=ring?(.5f*expf(-fmaxf(0,fminf(z,6))*.12f))*sinf(ot*5.2f):.02f*sinf(q);
  for(int y=0;y<202;y+=2)for(int x=0;x<W;x+=2){float d=sqrtf((x-150)*(x-150)+(y-70)*(y-70));float v=1.2f+1.9f*(y/202.f)+2.4f*(fbm(x*.013f+q*.05f,y*.03f)-.5f)+1.7f*expf(-d/60.f);PUT2(FOG,10,v);}
  fogbank(q,20,190,1.f,.08f);for(int y=172;y<202;y++)for(int x=0;x<W;x++)put(x,y,rp(PTH,8,2.6f+((x+(y-172)*2)%34<2?-1.4f:0)+(ns(x*.05f,y*.6f)-.5f)*1.6f,x,y));
  /* posts and beam */rect(98,14,7,160,0x3a2a24);rect(98,14,2,160,0x7a5a44);rect(196,14,7,160,0x3a2a24);rect(196,14,2,160,0x7a5a44);rect(92,8,117,9,0x4a342a);rect(92,8,117,2,0x9a765a);
  float ca=cosf(sw),sa=sinf(sw);
  #define QP(X,Y,c) put(150+(X)*ca-(Y)*sa,17+(X)*sa+(Y)*ca,c)
  for(float j=0;j<20;j+=.5f)for(float i=-2;i<2;i+=.5f)QP(i,j,0x5a4028);
  for(float j=0;j<52;j+=.6f){float w=8+j*.22f+(j>40?(j-40)*(j-40)*.075f:0)+(j<8?-(8-j)*.7f:0);for(float i=-w;i<=w;i+=.6f){float a=i/w;static const u32 BR[7]={0x3a2214,0x6a4020,0x9a682c,0xc8963c,0xe8bc58,0xfadc8c,0xfff6d0};int X=i,Y=j;QP(i,20+j,rp(BR,7,3.4f-2.6f*a-(a<-.75f?2:0)+(j>45?1:0)+(((int)j)%17==12?-1.4f:0),X+99,Y));}}
  for(float a=0;a<6.28f;a+=.16f)for(float r=0;r<5;r+=.7f)QP(-sinf(ot*5.2f+.7f)*9*ring+r*cosf(a),75+r*sinf(a),0x3a2214);QP(0,0,0);
  #undef QP
  if(ring)for(int k=0;k<3;k++){float a=fmodf(ot*.75f+k/3.f,1),R=40+a*76;for(int m=-24;m<=24;m++)for(int e=-1;e<=1;e+=2){float an=m*.035f;int X=150+e*R*cosf(an),Y=62+R*sinf(an);if(Y<202&&Y>=0&&(B4[Y&3][X&3]+.5f)/16<1-a){put(X,Y,0xf8dc8c);put(X,Y+1,0xc8963c);}}}
  /* Harmen seen from behind; at the bell he turns his head */{int tr=t>HO_BEL+.8f;int X=44,Y=112+(int)(sinf(q*.9f)*1.2f)-(ring&&z<.5f?5:0);for(int j=0;j<92&&Y+j<202;j++){float w=15+j*.24f;for(int i=-w;i<=w;i++){float a=i/w;put(X+i,Y+j,a>.55f?0xf6d070:a>-.35f?0xc89a34:0x7a5a24);}}po(X,Y-13,13,14,0xe8b088,0xb87a54,0x7a4c38);if(tr){pb(X+3,Y-16,3,3,0xf8f4e8);pb(X+10,Y-16,3,3,0xf8f4e8);pb(X+5,Y-15,2,2,0x1c1a20);pb(X+12,Y-15,2,2,0x1c1a20);po(X+7,Y-3,11,8,0xf4f0e4,0xd0ccc0,0x8a8a90);po(X+12,Y-9,4,3,0xf0a888,0xd08a68,0xa86a50);}else po(X,Y-6,13,6,0xb0b0b0,0x8a8a90,0x5a5a64);for(int j=0;j<10;j++)rect(X-14-(j>6?5:0),Y-28+j,28+(j>6?10:0),1,j<3?0xf6d070:0xc89a34);}
  if(t>HO_BEL+.4f&&t<HO_BEL+4){float p=cl((t-HO_BEL-.4f)*3,0,1);title("ting",2,170,96+(int)(3*sinf(ot*9)),0xfadc8c,p);}
  if(u<.3f)fade(u/.3f);}
}
