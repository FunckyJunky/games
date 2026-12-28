/* montage.h - opening the app: the camera dives from the dike into the hut and catches Glovia at something silly; closing it: she calls goodbye and the
 * camera backs out of the window until the hut is a light by the sea. Ten of each, a different one every time. Any button skips. */
#define NG 10
#if NG!=NG_
#error NG_ in leven.h
#endif
#define GC(g) ((g)<NG?G0+(g):WV0+57-25+(g)-NG) /* NG: she lies on the sofa already; NG+1: she comes with the tea. Only when she expected him */
static const char*GT[NG+2][2]={{"Oeps!","Jij bent er al!"},{"Haha!","Dat heb je niet gezien!"},{"Eh...","microfoontest."},{"Wie deed het licht uit?",0},{"Dat zeg je niet!","O, hoi."},{"Mmpf! Ik eet niks!",0},{"Ik sliep niet!","Ik dacht na."},{"Ho... ho...","oeps."},{"Au!","Goed gemikt van mezelf."},{"Kijk uiiiit!",0},{"Sst. Ik lag al op","je te wachten."},{"Daar ben je!","Thee staat klaar."}};
static const char*BT_[NG+2][2]={{"Doei!",0},{"Tot strakkies!",0},{"Later, aardappel!",0},{"Deur dicht, het tocht!","Doei!"},{"H\200! Niet stiekem weggaan!","Doei."},{"Ik mis je nu al.","Grapje. Een beetje."},{"Vergeet je jas niet!",0},{"Zwaai dan! Doeiii!",0},{"Mooi. Nu zijn alle koekjes","van mij."},{"Tot gauw!","Ik ruim niks op!"},{"Slaap lekker.",0},{"Welterusten.","Ik doe het licht uit."}};
static int mon=0,mcnt=0,mgag=0,mbye=0;static float mot=0,qend=3;
static float mixf_(float a,float b,float t){return a+(b-a)*t;}
#define XW 480
#define XH 440
#define WX_ 262      /* the middle of the window of the hut */
#define WY_ 226
static u32 xt[XH][XW];static int xtk=-1;
static void xp(int x,int y,u32 c){if(x>=0&&y>=0&&x<XW&&y<XH)xt[y][x]=c;}
static void xb(int x,int y,int w,int h,u32 c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)xp(x+i,y+j,c);}
static void xbake(void){float d=dayl_();float gw=(wx==WX_SUN?1:wx==WX_GREY||wx==WX_WIND?.55f:.2f)*glow_();int key=(int)(nowm/6)*8+wx+1;if(key==xtk)return;xtk=key;
 static const u32 DS_[8]={0x7f9cbc,0x8fb0cc,0xa2c2d8,0xb6d2e0,0xcadfe6,0xdde9e6,0xf0ecd8,0xfff2d0},GS_[8]={0x56626e,0x687581,0x7a8892,0x8c99a1,0x9eaab0,0xb0babd,0xc2c9ca,0xd4d8d6};const u32*DR=wx==WX_SUN?DS_:GS_;int hz=196;
 for(int y=0;y<hz;y++)for(int x=0;x<XW;x++){float n=fbm(x*.012f,y*.05f)-.45f;u32 a=rp(SKY,12,.4f+4.6f*powf(y/(float)hz,2)+n*2.2f,x,y),b=rp(DR,8,1+y*.028f+n*5,x,y);u32 c=(B4[y&3][x&3]+.5f)/16<d?b:a;if(gw>.04f){static const u32 DW[6]={0x5a4a72,0x8a5a7a,0xc87272,0xf0986a,0xf8c078,0xfff0b8};float q=gw*(.25f+.95f*y/(float)hz);if((B4[(y+1)&3][(x+2)&3]+.5f)/16<q)c=rp(DW,6,5.2f*y/(float)hz+n*3,x,y);}if(d<.3f&&wx!=WX_RAIN&&wx!=WX_SNOW&&wx!=WX_GREY&&h2(x,y)%331==0)c=0xfff2c0;xp(x,y,c);}
 for(int y=hz;y<XH;y++)for(int x=0;x<XW;x++){float v=2+4*d+1.4f*sinf(y*.9f+x*.03f)+1.6f*(ns(x*.05f,y*.3f)-.5f)-(y-hz)*.02f;xp(x,y,rp(SEA,11,v,x,y));}
 /* the lighthouse far away */for(int j=0;j<58;j++){float w=4+j*.06f;for(int i=-w;i<=w;i++)xp(74+i,152+j,((j/12)&1)?rp(RED,8,3.2f-i*.5f+d*1.5f,i&1,j&1):dk(0xd8d0c4,.55f+.4f*d-.03f*i));}xb(69,143,11,8,0xfff2c0);xb(68,140,13,3,0x581c28);xb(71,136,7,4,0x7a262b);for(int x=30;x<130;x++){int h=6*sinf((x-30)*.0314f)+3*ns(x*.2f,4);xb(x,212-h,1,h+4,GRS[2+(int)(d*2)]);}
 /* the dune the hut stands on */
 for(int x=0;x<XW;x++){float h=62*ss(120,215,x)*(1-.35f*ss(330,470,x))+3*ns(x*.08f,3);int top=330-h;for(int y=top;y<XH;y++){float v=1.7f+2.4f*d+(y==top?1.8f:0)+(ns(x*.2f,y*.3f)-.5f)*2.4f-(y-top)*.012f;xp(x,y,wx==WX_SNOW&&y<top+5+6*ns(x*.1f,1)?0xe4ecf4:rp(GRS,9,v,x,y));}if(hf(x,3)>.6f&&!(x>196&&x<340))for(int k=0;k<3+hf(x,4)*7;k++)xp(x+k/3,top-k,GRS[2+(int)(d*3)]);}
 for(int y=272;y<XH;y++){float z=(y-272)/120.f;int m=226-z*z*70+6*sinf(z*7),w=5+z*22;for(int x=m-w;x<m+w;x++)if(hf(x,y)>.06f)xp(x,y,rp(PTH,8,2+2.2f*d+(ns(x*.2f,y*.4f)-.5f)*2.2f,x,y));}
 /* the hut: logs, door, window, roof, chimney */
 for(int y=0;y<62;y++)for(int x=0;x<132;x++){int r=y%9;float v=1.9f+2.0f*d+(r<1?-1.4f:r<3?.9f:0)-(r>6?.6f:0)+(ns(x*.05f+y/9*7,y*.5f)-.5f)*1.6f;xp(200+x,212+y,rp(BRK,7,v,x,y));}
 for(int y=0;y<62;y+=9){disc(0,-99,1,1,BRK,7,0,0);for(int e=0;e<2;e++){int X=e?333:198;for(int j=-4;j<=4;j++)for(int i=-4;i<=4;i++)if(i*i+j*j<=16)xp(X+i,217+y+j,i*i+j*j>9?0x4a2a1c:dk(0xb98050,.5f+.5f*d));}}
 xb(214,232,24,42,0x3a1c18);xb(216,234,20,40,dk(0xc85a50,.55f+.5f*d));for(int i=0;i<3;i++)xb(216,236+i*13,20,1,dk(0x7a2a28,.6f+.4f*d));xb(231,254,3,3,0xf6d080);xb(210,274,32,4,dk(0x9a7a58,.5f+.5f*d));
 xb(WX_-17,WY_-15,34,30,0x4a2a1c);xb(WX_-15,WY_-13,30,26,0xf6b450);xb(WX_-20,WY_+14,40,4,dk(0xd8c8b0,.5f+.5f*d));for(int e=-1;e<=1;e+=2){xb(e<0?WX_-27:WX_+18,WY_-15,9,30,dk(0x5f8088,.55f+.5f*d));for(int k=0;k<5;k++)xb(e<0?WX_-26:WX_+19,WY_-12+k*6,7,1,0x2a3f48);}for(int k=0;k<5;k++){xb(WX_-16+k*7,WY_+11,4,3,(const u32[]){0xe05a6a,0xf6d080,0xe08a96}[k%3]);}
 xb(308,206,16,14,0x4a2a1c);xb(310,208,12,10,0xf6b450);xb(315,208,2,10,0x4a2a1c);
 for(int j=0;j<44;j++){int w=80-j*1.35f;for(int x=-w;x<=w;x++){float v=2.0f+1.8f*d+((j%6)==0?1.2f:(j%6)==5?-1.1f:0)+(((x+j/6*5)%11)==0?-.8f:0)+(x<0?.5f:-.2f)+(ns(x*.2f,j*.2f)-.5f);xp(266+x,213-j,wx==WX_SNOW?rp((const u32[]){0x8a9ab4,0xa8b8cc,0xc4d2e0,0xdce6f0,0xf4f8fc},5,1.4f+2*d+ns(x*.1f,j*.2f)*1.6f,x,j):rp(RED,8,v,x,j));}}
 xb(300,150,16,30,dk(0x8a6a5a,.55f+.5f*d));for(int j=0;j<30;j+=5)xb(300,150+j,16,1,0x3a2a2a);xb(298,146,20,5,dk(0xa88a74,.55f+.5f*d));
 {xb(190,236,2,40,0x4a3028);xb(186,234,10,2,0x4a3028);}
}
/* the world outside, seen by a camera at cx,cy with zoom z; who: 0 nobody in the window, 1 her shadow, 2 she waves. lit: the light inside */
static void outside(float cx,float cy,float z,int who,float lit){xbake();float iz=1/z,d=dayl_();
 for(int y=0;y<H;y++){int Y=fm_fi(cy+(y-101)*iz);Y=Y<0?0:Y>=XH?XH-1:Y;const u32*r=xt[Y];float X=cx-120*iz;for(int x=0;x<W;x++,X+=iz){int q=fm_fi(X);put(x,y,r[q<0?0:q>=XW?XW-1:q]);}}
 #define SX(X) (((X)-cx)*z+120)
 #define SY(Y) (((Y)-cy)*z+101)
  /* sun and moon stand where they stand at this hour; clouds hide them on a grey day */
 {float s=(nowm-srise)/(sset-srise);int day=s>-.02f&&s<1.02f;float m_=nowm<sset?nowm+1440:nowm,u=day?s:(m_-sset)/(1440-(sset-srise));float X=SX(30+u*420),Y=SY(186-150*sinf(cl(u,0,1)*3.1416f)*(day?.62f:.8f)),R=(day?10:8)*z;if(z<3&&(day?wx==WX_SUN||wx==WX_WIND:wx!=WX_RAIN&&wx!=WX_SNOW&&wx!=WX_GREY)&&Y<SY(194)+R){for(int j=-R*2.4f;j<=R*2.4f;j++)for(int i=-R*2.4f;i<=R*2.4f;i++){int x=X+i,y=Y+j;if(x<0||x>=W||y<0||y>=SY(196))continue;float q=sqrtf(i*i+j*j)/R;if(q<=1){if(day||(i+R*.45f)*(i+R*.45f)+(j+R*.2f)*(j+R*.2f)>R*R*.8f)put(x,y,day?0xfff6c8:0xfff2d0);}else if((B4[y&3][x&3]+.5f)/16<(2.4f-q)*(day?.30f:.16f))put(x,y,day?0xffe8a0:0x7f8cb4);}}}
 if(z<.9f&&vuur_()>0)vuurwerk(4,12,112,66,20,0,0);
 if(wx==WX_GREY||wx==WX_WIND||wx==WX_RAIN)for(int k=0;k<7;k++){float sp=wx==WX_WIND?26:5,X=fmodf(k*83+ot*sp*(1+k%3*.3f),640)-80,Y=36+(k*37)%110;u32 a=mix(0x2c3850,wx==WX_RAIN?0x8c98a6:0xe4e8ec,d),b=mix(0x1e283c,wx==WX_RAIN?0x6c7888:0xb4bec8,d);float R=(1.1f+(k%3)*.35f)*z;if(z<3&&SX(X)>-60*z&&SX(X)<W+60*z)qcloud(SX(X),SY(Y),R,a,b);}
 if(wx==WX_WIND)for(int i=0;i<16;i++){float a=fmodf(ot*(1.1f+hf(i,3)*.8f)+hf(i,1),1);int y=hf(i,2)*200;for(int k=0;k<22;k++){int x=a*320-40+k,Y=y+(int)(3*sinf((x+i*30)*.05f));if(((k+i)&3)&&Y<200)put(x,Y,mix(0x6a7890,0xffffff,d));}}
 float bl=fm_mod(ot,5)*1.2566f;{float c=cosf(bl);if(d<.6f)for(int i=8;i<150;i++){int w=1+i/9;float X=74+(c>0?i:-i)*fabsf(c);for(int j=-w;j<=w;j++){int x=SX(X),y=SY(147+j);if(x>=0&&x<W&&y>=0&&y<H&&(B4[y&3][x&3]+.5f)/16<.42f*(1-i/150.f)*(1-d))put(x,y,0xf6e0a0);}}}
 if(rn_[0]>.05f)for(int k=0;k<9;k++){float a=fmodf(ot*.22f+k*.111f,1),R=(3+a*9)*z,X=SX(308+a*a*(wx==WX_WIND?150:46)+3*sinf(a*9+k)),Y=SY(143-a*(wx==WX_WIND?20:62));if(R<1||R>60)continue;for(int j=-R;j<=R;j++)for(int i=-R;i<=R;i++){int x=X+i,y=Y+j;if(i*i+j*j<R*R&&x>=0&&x<W&&y>=0&&y<H&&(B4[y&3][x&3]+.5f)/16<.55f*(1-a))put(x,y,d>.5f?0xeef0f2:0x7d8896);}}
 /* the window: fire light that flickers, the cross, and somebody small */
 float fl=.86f+.12f*ns(ot*7,2);int x0=SX(WX_-15),x1=SX(WX_+15),y0=SY(WY_-13),y1=SY(WY_+13);u32 wa=lit>.5f?dk(0xf6b450,fl):0x1a2030,wb=lit>.5f?dk(0xffe09a,fl):0x263048;
 for(int y=y0<0?0:y0;y<y1&&y<H;y++)for(int x=x0<0?0:x0;x<x1&&x<W;x++){float u=(x-x0)/(float)(x1-x0),v=(y-y0)/(float)(y1-y0);float g=1.2f-1.3f*sqrtf((u-.5f)*(u-.5f)+(v-.35f)*(v-.35f));put(x,y,(B4[y&3][x&3]+.5f)/16<g-.3f?wb:lit>.5f&&v>.72f?dk(0xb0602a,fl):wa);}
 if(who&&lit>.5f&&z>.9f){sit=0;arm=who==2?1:0;sway=0;ncap=0;glovia(0,0,-1,who==2,fmodf(ot,2.7f)<.13f,0,voxt<voxl&&sinf(ot*19)>-.2f);float k=z*.40f;int bx=SX(WX_),by=y1+k*17;for(int y=y0<0?0:y0;y<y1&&y<H;y++)for(int x=x0<0?0:x0;x<x1&&x<W;x++){int i=fm_fi((x-bx)/k+36),j=fm_fi((y-by)/k+66);if(i>=0&&i<72&&j>=0&&j<72&&sm[j][i])put(x,y,z<1.6f?0x5a2a24:sp[j][i]);}arm=0;}
 for(int y=y0;y<y1;y++){for(int k=0;k<(int)fmaxf(1,z*1.5f);k++)put((x0+x1)/2+k,y,0x4a2a1c);}for(int x=x0;x<x1;x++)for(int k=0;k<(int)fmaxf(1,z*1.5f);k++)put(x,(y0+y1)/2+k,0x4a2a1c);
 if(lit>.5f&&d<.7f){float R=46*z;for(int y=0;y<H;y+=1)for(int x=0;x<W;x++){float dx=x-SX(WX_),dy=y-SY(WY_);if(x>=x0&&x<x1&&y>=y0&&y<y1)continue;float q=dx*dx+dy*dy;if(q<R*R&&(B4[y&3][x&3]+.5f)/16<.34f*(1-sqrtf(q)/R)*(1-d)){u8*p=fb[y][x];put(x,y,mix(p[0]<<16|p[1]<<8|p[2],0xf6b050,.45f));}}}
 if(wx==WX_RAIN)for(int i=0;i<70;i++){float y=fmodf(hf(i,1)*240+ot*260,240),x=fmodf(hf(i,2)*280+y*.4f,280)-20;put(x,y,0xa8c0d4);put(x+1,y+2,0x7d96ac);put(x+1,y+3,0x7d96ac);}
 if(wx==WX_SNOW)for(int i=0;i<70;i++){float y=fmodf(hf(i,1)*240+ot*40,240),x=fmodf(hf(i,2)*260+9*sinf(ot+i),250);rect(x,y,2,2,0xffffff);}
}
static void mword(const char*a,const char*b){rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);if(!a)return;TC(a,b?202:211,1,0xfff0dc);if(b)TC(b,219,1,0xfff0dc);}
/* zoom the finished picture round a point, whole pixels only */
static void fzoom(float cx,float cy,float z){if(z<=1.01f)return;static u8 k[H][W][3];memcpy(k,fb,sizeof fb);float iz=1/z;for(int y=0;y<H;y++){int Y=cy+(y-cy)*iz;for(int x=0;x<W;x++){int X=cx+(x-cx)*iz;memcpy(fb[y][x],k[Y<0?0:Y>=H?H-1:Y][X<0?0:X>=W?W-1:X],3);}}}
static void lit_blit(int x,int fy,int flipv,int flip){if(!flipv){blit(x-36,fy-66,1,flip,1,(int)gx);return;}static u32 a[72][72];static u8 m[72][72];memcpy(a,sp,sizeof a);memcpy(m,sm,sizeof m);for(int j=0;j<72;j++){memcpy(sp[j],a[71-j],sizeof a[0]);memcpy(sm[j],m[71-j],72);}blit(x-36,fy-52,1,flip,1,(int)gx);}
static float SAY[NG+2]={.95f,.85f,1.0f,.9f,.75f,.8f,1.0f,.7f,.75f,.25f,1.2f,.7f}; /* when she notices you */
static void gag(int g,float t,float ts){room();if(g!=4){kat_teken((int)cam,0,0);kat_teken((int)cam,1,0);}float u=t-ts;int x=(int)gx-(int)cam,y=gy,said=u>=0;float tk=voxt<voxl&&said?sinf(ot*19)>-.2f:0;sit=arm=0;sway=0;ncap=0;int bl=fmodf(ot,2.9f)<.13f;const u32 A_=0xfff0dc,Y_=0xf6d080;
 for(int j=-3;j<=3;j++)for(int i=-13;i<=13;i++)if(i*i/169.f+j*j/9.f<1&&((i+j)&1)&&x+i>=0&&x+i<W&&y+j<202&&g!=9){u8*p=fb[y+j][x+i];p[0]*=.45f;p[1]*=.45f;p[2]*=.5f;}
 switch(g){
 case 0:if(!said){arm=0;glovia(t*7,.55f,-1,0,0,0,0);lit_blit(x+(int)(2*sinf(t*6)),y,1,0);}else{float f=cl(u/.25f,0,1);sit=1;arm=f<1?1:5;sway=u<.8f?2*sinf(u*14):0;glovia(0,0,-1,0,u<.3f,0,tk);lit_blit(x,y-(int)(10*(1-f)),0,0);if(u<.5f)for(int k=0;k<8;k++)fr_(x+(k-4)*(3+u*26),y-2-(int)(u*24*hf(k,2)),3,2,0xd8b898);}break;
 case 1:{float b=t*11;if(!said){arm=((int)(t*5)&1)?1:5;sway=3*sinf(b);glovia(b,.7f,-1,0,1,0,0);lit_blit(x+(int)(9*sinf(t*6)),y-(int)(6*fabsf(sinf(b))),0,sinf(t*6)<0);notes(x-10,y-54,ot*1.8f);notes(x+18,y-50,ot*1.6f+2);}else{arm=2;sway=u<.4f?-2:0;glovia(0,0,-1,0,u>.2f&&u<.8f,0,tk);lit_blit(x,y,0,0);}}break;
 case 2:arm=2;sway=!said?2.5f*sinf(t*5):0;if(said)arm=5;glovia(0,0,-1,0,!said,0,!said?sinf(ot*13)>-.3f:tk);lit_blit(x,y,0,0);if(!said){fr_(x+7,y-33,2,12,0xb07a48);fr_(x+5,y-39,6,7,0xc89058);notes(x+16,y-50,ot*2);T("LAAA",x-44,y-66+(int)(2*sinf(ot*9)),1,Y_);}else fr_(x-13,y-26,2,11,0xb07a48);break;
 case 3:{float w=said?0:12*sinf(t*5);arm=said?1:2;glovia(said?0:t*9,said?0:.8f,-1,0,0,0,0);lit_blit(x+w,y,0,0);int X=x+w,Y=y-48+(said?(int)(fabsf(sinf(u*7))*-3*(u<1)):0);for(int j=0;j<22;j++){int h=9+j/5;for(int i=-h;i<=h;i++)fr_(X+i,Y+j,1,1,j<2||j>19?0xd8e0e8:dk(0x8a9ab0,1.15f-.03f*(i+h)));}fr_(X-6,Y-3,12,3,0x6a7a90);for(int k=0;k<3;k++)if(!said){float a=t*6+k*2.1f;fr_(X+15*cosf(a),Y-5+4*sinf(a),3,3,Y_);}}break;
 case 4:{int m=(int)(t*7)&1;arm=said&&u>1.1f?0:5;sway=said&&u<1.1f?-2.5f:0;glovia(0,0,-1,0,0,u<1.1f?1:0,tk);lit_blit(x-14,y,0,u<1.1f?0:0);cat(x+20,y,-1,u>1.1f?2:1,t);if(!said||u<1.1f){rect(x+16,y-52-m,44,16,A_);rect(x+22,y-37-m,4,4,A_);T(m?"MIAUW":"miauw",x+19,y-54-m,1,0x4a2430);}}break;
 case 5:arm=3;glovia(0,0,-1,0,0,0,!said?sinf(ot*22)>0:tk);lit_blit(x,y,0,0);fr_(x-7,y-30,15,13,0xa8c4d0);fr_(x-7,y-30,15,2,0xc83a4a);for(int k=0;k<6;k++)fr_(x-5+k%3*4,y-26+k/3*4,3,3,k&1?0xc88a50:0xa86a38);fr_(x-10,y-39,3,3,SKIN);fr_(x+7,y-39,3,3,SKIN);for(int k=0;k<9;k++){float a=fmodf(t*1.7f+hf(k,1),1);fr_(x-8+hf(k,2)*18,y-36+a*34,2,2,0xc88a50);}break;
 case 6:ncap=1;if(!said){sway=2.5f*sinf(t*1.6f);glovia(0,0,-1,0,1,0,0);lit_blit(x,y,0,0);for(int k=0;k<3;k++){float a=fmodf(t*.7f+k*.33f,1);T(k&1?"Z":"z",x+10+a*16,y-58-a*22,1,A_);}fr_(x+8,y-38,2+(int)(2+2*sinf(t*4)),3,0xb8dcf0);}else{float h=u<.3f?12*sinf(u/.3f*3.14f):0;arm=u<.5f?1:5;glovia(0,0,-1,0,0,0,tk);lit_blit(x,y-(int)h,0,0);if(u<.6f)TO("!",x-3,y-76-(int)h,1,Y_);}ncap=0;break;
 case 7:{arm=1;sway=(said&&u>.7f)?0:2.4f*sinf(t*7);if(said&&u>1.0f)arm=0;glovia(0,0,-1,0,said&&u>1.2f&&u<1.5f,0,tk);lit_blit(x,y,0,0);float fall=said?fmaxf(0,u-.55f):0;static const u32 BC2[6]={0xc8505a,0x5f8fc0,0xf0c050,0x6aa87a,0x8a68b8,0xe8a07a};for(int k=0;k<6;k++){float o=sinf(t*7-.3f*k)*(1+k)*.9f;float X=x-9+o+fall*(k-2.5f)*26,Y=y-52-k*5-3*(k)*0+fall*fall*190-fall*30*(k&1);if(Y>y-4-(k%3)*4)Y=y-4-(k%3)*4;fr_(X,Y,18,4,BC2[k]);fr_(X+1,Y+1,16,1,dk(BC2[k],1.3f));fr_(X+15,Y+1,3,2,A_);}}break;
 case 8:{arm=said?(u<.7f?2:5):0;sway=said&&u<.4f?-3:0;glovia(0,0,-1,0,said&&u<.7f,0,tk);lit_blit(x,y,0,0);float q=t/ts,X,Y;if(!said){float a=q*7.6f;X=x+(70-58*q)*cosf(a)+8;Y=y-70+20*sinf(a)+q*14;}else{X=x+8+u*16;Y=y-52+u*u*120;if(Y>y-3)Y=y-3;}for(int i=0;i<13;i++)fr_(X-6+i,Y-i/3,1,1+i/4,i&1?0xffffff:0xd8e0ec);fr_(X-2,Y+1,7,1,0xa8b4c8);if(said&&u<.35f)for(int k=0;k<6;k++)fr_(x+16*cosf(k)*u*4,y-52+16*sinf(k)*u*4,3,3,Y_);}break;
 case 9:{float X=x+(t<1.0f?-150+t*250:t<1.25f?100:100-(t-1.25f)*110);int back=t>1.25f;if(back&&X<x)X=x;arm=1;sway=back?1:-3.5f;int st=back&&X<=x;glovia(st?0:floorf(t*20)/2,st?0:back?.8f:.2f,-1,0,0,st?0:1,tk);lit_blit(X,y,0,back&&!st);if(!back){fr_(X-9,y-2,8,3,0xf0a0c0);fr_(X+3,y-2,8,3,0xf0a0c0);for(int k=0;k<12;k++){float a=fmodf(t*2+hf(k,1),1);int r=1+a*3;fr_(X-10-k*6-a*8,y-3-a*12*hf(k,2),r,r,0xe8f4ff);}}}break;}
 if(g==NG){idl=I_COZY;idt=2+t;cozk=said&&u>.3f?0:2;cozydraw(x,y,cozk==2||bl,tk);idl=0;}
 if(g==NG+1){arm=3;sway=said?0:1.2f*sinf(t*3);glovia(said?0:t*7,said?0:.5f,-1,0,bl,0,tk);lit_blit(x,y,0,0);for(int e=0;e<2;e++){int X=x+(e?8:-15),Y=y-30-(e&&said?(int)(3*fabsf(sinf(u*4))):0);fr_(X,Y,8,8,0xe8e0d0);fr_(X,Y,8,2,0xffffff);fr_(X+8,Y+2,2,4,0xd8ccb8);fr_(X+1,Y+3,6,1,e?0x5f86a4:0xc8505a);damp(X+3,Y-3);}}
 sit=arm=0;sway=0;}
/* the phone waits for a tap (without one there is no sound): it waits on the very first picture of the opening of the FunKey, and the tap lets the camera go */
static void wacht_(void){float sh=1.6f/.62f;outside(WX_-24+sh*sinf(ot*9*.15f),152+sh*sinf(ot*11*.15f+1),.62f,1,!donker());title("error",3,-1,6,0xfff0dc,1);title(".offline",3,-1,48,0xe08a96,1);}
static void montage_in(float dt){float t=mot+=dt;float ts=SAY[mgag],R0=1.12f;cam=cl(gx-120,0,RW-W);int c=GC(mgag);
 if(t<R0+.12f){float q=cl(t/R0,0,1);q=q*q*(3-2*q);float z=.62f*expf(q*q*2.25f+q*.0f);float sh=1.6f*(1-q)*(1/z);outside(mixf_(WX_-24,WX_,cl(q*1.5f,0,1))+sh*sinf(ot*9),mixf_(152,WY_,cl(q*1.5f,0,1))+sh*sinf(ot*11+1),z,1,!donker());if(t<.75f){float p=(ONL_?1:cl(t/.12f,0,1))-ss(.5f,.75f,t);title("error",3,-1,6,0xfff0dc,p);title(".offline",3,-1,48,0xe08a96,p);}
  if(t>R0-.1f){static u8 k[H][W][3];memcpy(k,fb,sizeof fb);gag(mgag,0,ts);fzoom((int)gx-(int)cam,gy-34,2.6f);float p=cl((t-R0+.1f)/.2f,0,1);for(int y=0;y<H;y++)for(int x=0;x<W;x++)if((B4[y&3][x&3]+.5f)/16>p)memcpy(fb[y][x],k[y][x],3);}return;}
 float g=t-R0-.12f;gag(mgag,g,ts);if(g-dt<ts&&g>=ts)voxf(c);mword(g>=ts?GT[mgag][0]:0,g>=ts?GT[mgag][1]:0);float z=1+1.6f*(1-ss(0,.5f,g));{static u8 b[38][W][3];memcpy(b,fb[202],sizeof b);fzoom((int)gx-(int)cam,gy-34,z);memcpy(fb[202],b,sizeof b);}
 if(g>ts+VOL_[c]+.35f){mon=0;if(mgag==4){kop=0;kx=gx+20;ky=gy;kdir=-1;kstil(KS_ZIT,5);}if(mgag==NG){istart(I_COZY);idt=3;}hello();}}
EXP(opening) void opening(void){start();mon=1;mot=0;mgag=(mcnt*7+DAY_NUM)%NG;{int g=aankomst();mgagv=g>=0;if(g>=0)mgag=g;}mcnt=(mcnt+1)%40;xtk=-1;}
static void drawquit(float dt){if(quit<=0.0101f){mbye=tslot()==4||tslot()==3&&nowm>1320?NG+(mcnt&1):(mcnt*3+DAY_NUM)%NG;mcnt=(mcnt+1)%40;xtk=-1;qend=fmaxf(2.7f,VOL_[G0+NG+mbye]+.9f);voxf(G0+NG+mbye);}
 quit+=dt;voxt+=dt;float t=quit,a=.95f;
 if(t<a+.12f){cam=cl(gx-120,0,RW-W);room();kat_teken((int)cam,0,0);kat_teken((int)cam,1,0);sit=arm=0;sway=1.2f*sinf(ot*5);int x=(int)gx-(int)cam;glovia(0,0,-1,1,fmodf(ot,2.7f)<.13f,0,voxt<voxl?sinf(ot*19)>-.2f:0);blit(x-36,gy-66-(int)(4*fabsf(sinf(t*8))),1,0,1,(int)gx);sway=0;mword(BT_[mbye][0],BT_[mbye][1]);if(t<a-.05f)return;}
 static u8 k[H][W][3];int mixi=t<a+.12f;if(mixi)memcpy(k,fb,sizeof fb);
 float q=cl((t-a)/(qend-a-.35f),0,1);q=q*q*(3-2*q);float z=5.6f*expf(-2.2f*q);int off=tslot()>=3&&t>qend-.55f;outside(mixf_(WX_,WX_-24,q),mixf_(WY_,166,q),z,2,off||donker()?0:1);if(!mixi&&t<qend-.6f&&(voxt<voxl+.2f)){const char*A=BT_[mbye][0],*B=BT_[mbye][1];TCO(A,B?203:211,1,0xfff0dc);if(B)TCO(B,220,1,0xfff0dc);}
 if(mixi){float p=cl((t-a+.05f)/.17f,0,1);for(int y=0;y<H;y++)for(int x=0;x<W;x++)if((B4[y&3][x&3]+.5f)/16>p)memcpy(fb[y][x],k[y][x],3);}
 if(t>qend-.35f){float p=(t-qend+.35f)/.33f;for(int y=0;y<H;y++)for(int x=0;x<W;x++)if((B4[y&3][x&3]+.5f)/16<p)put(x,y,0x0a0608);if(t>qend+.4f){TC(NAME_ " is afgesloten",92,1,0xb89a88);TC("A opent hem weer",118,1,0x7a5a60);}}}
