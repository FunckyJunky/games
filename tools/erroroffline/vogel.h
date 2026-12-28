/* vogel.h - the bird of light (an idea of Glovia herself, 26 December 2026, he said yes to it): a little cage of dark wood hangs by the window, and in it sits a bird made of small
 * points of light. It looks at Glovia now and then; when there is music it moves along with the beat and flutters its wings for a moment. It asks nothing and says nothing.
 * The beat: whoever plays the sound puts the loudness in vogel_luid() (audio.h on the FunKey, app.js on the phone). A song that cannot be heard here gets a quiet beat of its own. */
#define VGX 149
static volatile float vg_nu=0;static volatile int vg_n=0;static float vgt=-1,vgk=0,vgf=0,vgh=0,vgq=9,vgz=3,vgw=0,vgsl=0,vgfa=0,vgag=0;static int vgd=-1,vgla=0,vgr_=0;
static void vogel_luid(float r){vg_nu=r;vg_n++;}
static int vogel_muziek(void){return groove_||(bgs==P_SONG&&!bgp&&vmus()>0)||(bgs==P_RAD&&rk==R_REC&&!bgp&&vpg()>0);}
static void vogel_tik(int hard){vgh=1;vgq=0;if(++vgr_%4==0||hard)vgf=.55f;if(vgr_%8==0)vgd=-vgd;}
static void vogel_stap(float dt){static int seen_=0;vgq+=dt;vgag+=dt;if(vgh>0)vgh=fmaxf(0,vgh-dt*4.2f);if(vgf>0)vgf-=dt;int m=vogel_muziek();
 if(m){if(vg_n!=seen_){seen_=vg_n;vgag=0;float l=vg_nu;vgfa+=(l-vgfa)*.55f;vgsl+=(vgfa-vgsl)*fminf(1,dt*1.6f);if(vgq>.29f&&vgfa>vgsl*1.16f&&vgfa>.004f)vogel_tik(vgfa>vgsl*1.7f);}
  if(vgq>(vgag>1.f?.62f:1.3f))vogel_tik(0);return;}
 vgz-=dt;if(vgz<0){vgla=!vgla;if(vgla){vgd=gx<VGX?-1:1;vgz=2.2f+1.6f*hf((int)(ot*3),5);}else{vgz=4+5*hf((int)(ot*3),6);if(hf((int)(ot*3),7)<.5f)vgd=-1;if(hf((int)(ot*3),8)<.35f){vgh=1;vgf=hf((int)ot,9)<.5f?.4f:0;}}}if(vgla)vgd=gx<VGX?-1:1;}
static void vg_px(int x,int y,int c,u32 k){if(x<0||x>=W||y<0||y>=RH)return;float L[3];litpx(x,y,x+c,L);float g=.30f+1.05f*(L[0]+L[1])*.5f;quant(x,y,((k>>16)&255)*g,((k>>8)&255)*g,(k&255)*g);}
static void vogel(int c){float dt=vgt<0||ot<vgt||ot-vgt>1?0:ot-vgt;vgt=ot;if(dt>0)vogel_stap(dt);int X=VGX-c;if(X<-16||X>W+16)return;const u32 HO=0x6a4028,HD=0x452a1c;
 for(int y=11;y<20;y++)vg_px(X,y,c,(y&1)?0xd6a24a:0x8a6428);
 /* the light it gives: warm inside the cage, and a little on the wall behind it */
 {float gl=.50f+.06f*sinf(ot*2.3f)+.25f*vgh;for(int j=-17;j<=17;j++)for(int i=-17;i<=17;i++){int x=X+i,y=37+j;float d=sqrtf(i*i+j*j)/17;if(d>=1||x<0||x>=W||y<12)continue;int in=abs(i)<9&&y>27&&y<47;float a=(in?.62f:0)+(1-d)*gl;if((B4[y&3][x&3]+.5f)/16<a){u8*p=fb[y][x];int r=p[0]*(in?.75f:1)+(in?46:40),g=p[1]*(in?.7f:1)+(in?22:20),b=p[2]*(in?.7f:1)+(in?8:6);put(x,y,(r>255?255:r)<<16|(g>255?255:g)<<8|(b>255?255:b));}}}
 for(int i=-8;i<=8;i++)vg_px(X+i,44,c,0x5a3420);
 /* the bird: a body of small lights, one lit, one glowing. Rows from the perch up: from, to, as it looks to the right */
 {static const signed char R_[9][2]={{0,2},{-6,3},{-4,4},{-3,5},{-2,5},{0,5},{1,5},{1,5},{2,4}};int up=(int)roundf(3*sinf(vgh*3.1416f)),y0=43-up,k=vgla&&!vogel_muziek(),lift=vgf>0;
  put(X,43-(up?up-1:0),0xd9822e);put(X+vgd*2,43-(up?up-1:0),0xd9822e);
  for(int r=0;r<9;r++)for(int i=R_[r][0];i<=R_[r][1];i++){int x=X+vgd*(i-(r>5&&k?-1:0)),y=y0-1-r;if(r==1&&i==-3)continue;int pt=((i+r)&1)==0,br=i>2-(r<4)&&r>1&&r<6;float tw=.80f+.20f*sinf(ot*(2.1f+(i&3)*.6f)+r*1.7f+i);put(x,y,pt?dk(br?0xfff4d8:0xffdc90,tw):dk(br?0xf0a850:0xc87430,.9f+.1f*vgh));}
  int hx=X+vgd*(3+k),hy=y0-8;put(hx+vgd,hy,0x2a1410);put(X+vgd*(6+k),hy+1,0xff7a3a);put(X+vgd*(7+k),hy+1,0xd9582a);
  if(lift){int w=(int)(ot*15)&1;for(int n=0;n<6;n++){int wx=-n-(n>3),wy=w?-6-n:-3+n/3;for(int q=0;q<3-(n>3);q++)put(X+vgd*(wx+q),y0+wy+(w?0:q&1),q==0?0xfff0c0:0xf0b058);}}
  else for(int n=0;n<4;n++)put(X-vgd*(n-1),y0-4+n/2,0xa85a24);}
 /* front of the cage, dark wood: dome, four bars, rims */
 for(int s=-1;s<2;s+=2){static const signed char D[7]={2,4,6,7,8,9,9};for(int j=0;j<7;j++){vg_px(X+s*D[j],21+j,c,s<0?0x7a4a30:HD);vg_px(X+s*(D[j]-1),21+j,c,HD);if(j>1)vg_px(X+s*(1+j/2),21+j,c,HD);}for(int y=28;y<48;y++){vg_px(X+s*9,y,c,s<0?0x7a4a30:HD);put(X+s*4,y,0x24130e);}}
 for(int i=-10;i<=10;i++){vg_px(X+i,28,c,0x8a5636);put(X+i,29,0x24130e);vg_px(X+i,47,c,0x9a6240);vg_px(X+i,48,c,HO);if(abs(i)<10)vg_px(X+i,49,c,HO);if(abs(i)<9)vg_px(X+i,50,c,HD);}vg_px(X,20,c,0xf0c860);vg_px(X-1,20,c,0xd6a24a);vg_px(X+1,20,c,0xd6a24a);
}
