/* cosy.h - near the fire she settles down in front of it, near the sofa she lies down on it: under a blanket, with tea, with a book, asleep, or with the cat.
 * She stays there until you walk on, also while she talks to you. cozk: 0 1 2 = the sofa: legs up with tea, with a book the other way round, asleep; 3 4 5 = the fire: wrapped up, lying down, with the cat */
/* the night (slaap.h): which side she lies on, how far her knees are up, a dream, a mumble, just woken; and Clover on the foot end */
static int kant_=0,droomw_=0;static float kn2_=0,draait_=0,droomt_=0,droomn_=0,momt_=0,wakt_=0;static float beeld_=0,beeldn_=0;static void verbeeld(int x,int y);
#ifdef ONLINE
static void droom(int hx,int hy);
#else
static void droom(int hx,int hy){}
static void verbeeld(int x,int y){}
#endif
static int cozk=0,cozl=-1;static float cozo=0,cozx=0,cozy_=0;
static void cozypick(int n){int k=(h2(icnt*13+5,(int)nowm+DAY_NUM)&255)%3;if(tslot()==4&&icnt%2)k=n==6?2:1;if(n==6&&k==2&&lcall)k=0;if(n==5&&k==1&&lcall)k=0;if((n==6?0:3)+k==cozl)k=(k+1)%3;if(lcall&&((n==6&&k==2)||(n==5&&k==1)))k=0;cozk=cozl=(n==6?0:3)+k;istart(I_COZY);}
static void lq(int x,int y,u32 c){if(x<0||x>=W||y<0||y>=202)return;float L[3];litpx(0,y>=RH?RH-1:y,x+(int)cam,L);const float m=.42f-.22f*dke;quant(x,y,((c>>16)&255)*(m+L[0]*.76f),((c>>8)&255)*(m+L[1]*.76f),(c&255)*(m+L[2]*.76f));}
/* her sprite on its side: the head at x going to dir, y the middle of her body; only the first n rows, so the head and the shoulders */
static int blk_=1;static void blitside(int x,int y,int dir,int n){for(int j=0;j<72;j++)for(int i=0;i<72;i++)if(sm[j][i]&&j-17<n)lq(x+dir*(j-17),y-(i-36)*blk_,sp[j][i]);}
/* a blanket over somebody: from x going to dir, len long, by = where it ends below. a = how far it is pulled up, 0..1 */
static void deken(int x,int by,int dir,int len,float a,int kind,int knees){len*=a;const u32 A=kind?0xb0525a:0x4f6f9a,B=kind?0xe8d3a8:0xf0e2c0,C=kind?0x7a3040:0xd69a4a;float br=.8f*sinf(ot*1.7f);const float K=knees?1:kind?kn2_:0;if(kind&&draait_>0)br+=2.5f*sinf(draait_*9);
 for(int i=0;i<len;i++){float u=i/(float)(len>1?len-1:1),h=9.5f+br*(1-u)+K*6.5f*expf(-powf((u-.47f)/.15f,2))+(1-K)*2.0f*expf(-powf((u-.30f)/.2f,2))+3.2f*expf(-powf((u-.93f)/.05f,2));if(i<2)h-=2-i;if(i>len-3)h-=(i-len+3)*2.2f;int top=roundf(by-4-h);
  int hang=by+((i/3)%2?1:0);for(int y=top;y<=hang;y++){float v=(y-top)/(float)(hang-top+1);int p=(i/5+(y-by+60)/5)&1;u32 c=p?A:B;if((i%10)==4||((y-by+60)%10)==4)c=C;float g=1.16f-.42f*v;float s=K>.5f?(u-.47f):0;if(K>.5f&&s>0&&s<.22f)g*=.86f;if(y==top)g*=1.12f;if(y>by-1)g*=.85f;lq(x+dir*i,y,dk(c,g));}}}
static void teen(int x,int y,int dir){for(int k=0;k<2;k++){int w=(int)(1.2f*sinf(ot*2.1f+k*1.7f));for(int j=0;j<6;j++)for(int i=0;i<4;i++)if(!((j==0||j==5)&&i==3))lq(x+dir*(i+k),y-7-k*3+j+w,dk(SKIN,k?1.0f:.88f));lq(x+dir*(3+k),y-7-k*3+w,0xf6d8c0);}}
static void kussen(int x,int y,u32 c){for(int j=0;j<13;j++)for(int i=-8;i<=8;i++){if((j<2||j>10)&&abs(i)>7-(j==0||j==12))continue;lq(x+i,y+j,dk(c,1.12f-.03f*j-.01f*i));}}
static void damp(int x,int y){for(int k=0;k<3;k++){float a=fmodf(ot*.5f+k*.33f,1);if(a<.85f)fr_(x+2*sinf(a*6+k),y-a*16,a<.4f?2:1,2,a<.5f?0xf4ead8:0xa89a90);}}
static void zzz(int x,int y,float t){for(int k=0;k<3;k++){float a=fmodf(t*.30f+k/3.f,1);if(a<.9f)TB_(k==1?"Z":"z",x+a*14+2*sinf(a*7),y-a*26,1,k&1?0xc8e4ff:0xfff0dc);}}
static void upper(int x,int by,int dir,int bl,float talk,int ar,int rows){sit=1;arm=ar;sway=.7f*sinf(ot*.8f);glovia(0,0,-1,0,bl,ar==3||dir>0?0:0,talk);for(int j=rows;j<72;j++)memset(sm[j],0,sizeof sm[j]);blit(x-36,by-66,1,dir<0,1,x+(int)cam);sit=arm=0;sway=0;}
static void cozydraw(int gsx,int fy,int bl,float talk){float t=idt;int bank=cozk<3,cx=OX[6]-(int)cam,by=159,late_=t>16&&(tslot()==4||tslot()==0)&&!lcall;
 int tx=bank?(cozk==1?cx+25:cozk==2?cx-20:cx-25):gsx,ty=bank?by:fy;cozx=tx-gsx;cozy_=ty-fy;cozo=1;
 if(t<.42f){float a=t/.42f;arm=1;sway=0;int d=tx<gsx?-1:1;glovia(0,0,-1,0,0,0,1);blit(gsx+(tx-gsx)*a-36,fy+(ty-fy)*a-16*4*a*(1-a)*(bank?1:.4f)-66,1,d<0,1,gx);arm=0;return;}
 float a=cl((t-.42f)/.55f,0,1);a=a*a*(3-2*a);bl|=(fmodf(t,11)>7.5f&&!lcall)||late_;
 switch(cozk){
 case 0:case 1:{int d=cozk?-1:1;if(cozk)kussen(tx+9,by-26,0x9c6a86);upper(tx,by,d,bl,talk,3,60);deken(tx-d*8,by+2,d,62,a,0,1);if(a>=1)teen(tx+d*53,by,d);
   if(!cozk){int z=fmodf(t,5)>3.6f&&fmodf(t,5)<4.6f&&talk<.3f,my=by-21-(z?7:0);fr_(tx-4,my,8,8,0xe8e0d0);fr_(tx-4,my,8,2,0xffffff);fr_(tx+4,my+2,2,4,0xd8ccb8);fr_(tx-3,my+3,6,1,0xc8505a);damp(tx-1,my-3);}
   else{int y=by-22,f=fmodf(t,4.4f)<.26f;if(!late_){fr_(tx-10,y-1,19,11,0x2c4a5a);fr_(tx-9,y-2,8,10,0xfff6e0);fr_(tx,y-2,8,10,0xf4e6c8);fr_(tx-1,y-1,1,10,0xb09a78);for(int k=0;k<3;k++){fr_(tx-8,y+k*3,5,1,0x9a8a90);fr_(tx+1,y+k*3,5,1,0x9a8a90);}if(f)for(int j=0;j<9;j++)fr_(tx-3+j/4,y-7+j,4,1,0xffffff);if(!lcall&&fmodf(t,18)>9&&fmodf(t,18)<10.4f)TB_("hihi",tx-30,by-52,1,0xfff0dc);}
    else{fr_(tx-9,by-17,18,3,0x2c4a5a);fr_(tx-8,by-18,16,1,0xfff6e0);}}
   if(late_)zzz(tx+(d>0?10:-20),by-46,t);break;}
 case 2:{int y=by-11;kussen(tx-9,by-17,0xc8705a);sit=arm=0;glovia(0,0,-1,0,talk<.3f&&!(t>1&&t<2.2f),0,talk);blitside(tx-20,y,1,26);deken(tx,by+2,1,54,a,0,0);if(a>=1&&fmodf(t,23)>12)teen(tx+48,by-1,1);if(t>2.4f&&talk<.3f)zzz(tx-6,by-26,t);break;}
 case 3:{int d=gx>OX[5]?-1:1;upper(gsx,fy,d,wakt_>0?(fmodf(wakt_,2.6f)>.5f):bl,talk,wakt_>0?(wakt_>.7f?8:0):fmodf(t,13)>6?2:0,72);int h=20*a;for(int j=0;j<h;j++){float w=10+j*.38f;for(int i=-w;i<=w;i++)if(abs(i-d*2)>3||j>7){int p=((i+40)/5+j/5)&1;lq(gsx+i,fy-23+j,dk(p?0xe8d3a8:0xb0525a,1.12f-.018f*j-.012f*i*d));}}
   for(int k=0;k<5;k++){float q=fmodf(t*.5f+k*.2f,1);fp(gsx+d*(18+3*sinf(q*6+k)),fy-14-q*20,q<.5f?0xf6b050:0xc8603a);}if(!lcall&&fmodf(t,17)>4&&fmodf(t,17)<5.6f)TB_("mmm",gsx-14,fy-59,1,0xfff0dc);if(late_)zzz(gsx+10,fy-42,t);verbeeld(cl(gsx,30,W-52)-46,fy);break;}
 case 4:{if(momt_>0&&talk<.3f)talk=sinf(ot*11)>.1f;blk_=kant_?-1:1;int d=1,x=cl(gsx,30,W-52);kussen(x-14,fy-15,0x5f7a58);glovia(0,0,-1,0,(talk<.3f&&fmodf(t,9)>2.5f)||momt_>0||droomt_>0||draait_>0,0,talk);blitside(x-26,fy-9-(draait_>0?(int)(2.5f*fabsf(sinf(draait_*4.2f))):0),d,26);blk_=1;deken(x-6,fy+3,d,54,a,1,0);if(a>=1)teen(x+42,fy,d);if(t>9&&talk<.3f&&droomt_<=0)zzz(x-12,fy-24,t);if(kant_)kn2_=fminf(1,kn2_+.04f);else kn2_=fmaxf(0,kn2_-.04f);droom(x-12,fy-26);verbeeld(x-46,fy);
   if(!lcall&&t>1.6f&&t<3.2f)TB_("mmm",x-22,fy-38,1,0xfff0dc);break;}
 case 5:{int d=gx>OX[5]?-1:1,X=gsx-d*21;upper(gsx,fy,-d,bl,talk,katbij()?4:0,72);for(int j=0;j<12*a;j++){float w=13+j*.5f;for(int i=-w;i<=w;i++){int p=((i+40)/5+j/5)&1;lq(gsx+i,fy-10+j,dk(p?0x8a9c6a:0xf0e2c0,1.1f-.03f*j));}}
   (void)X;break;}}
 sit=arm=0;sway=0;}
