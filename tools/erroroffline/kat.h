/* kat.h - Clover, Glovia's ginger cat (a she), lives in the hut. She has a will of her own: she is tired, wants to play, wants to be seen, and goes where that is best (kat_kies). She knows where Glovia is:
 * looks at her, follows, asks for her hand, jumps aside when she comes running, lies down by her; and Glovia knows where Clover is: calls her, strokes her, throws the ball, sends her off her place on the sofa.
 * kx, ky = her feet in the room; kop = what she sits on (0 the floor). Kept from visit to visit (state.h). katdoe() is what others can ask of her: the visitor with the buttons, Glovia, the real Glovia. */
enum{KS_ZIT,KS_LOOP,KS_SLAAP,KS_WAS,KS_SPRONG,KS_LOER,KS_AAI,KS_ANGST};enum{KO_VLOER,KO_BANK,KO_RAAM,KO_KAST};enum{KW_KOM=1,KW_BAL,KW_SLAAP,KW_RAAM,KW_AF,KW_BANK,KW_AAI};
static const short KOP[4][2]={{0,0},{424,152},{104,113},{668,103}};
static float ky=184,kt=0,kdu=4,ktx=430,kty=184,ksn=46,kjx=0,kjy=0,kjt=0,kph=0,kmoe=.4f,kspl=.3f,kaan=.3f,ktr=0,kv=0;static int kst=KS_ZIT,kna=KS_ZIT,kop=0,knop=0,kdir=1,kgeen=0,krn=7,ktip=0,kzei=0,kbz=0;static float khint=9;
static float balx=0,baly=0,balh=0,balvx=0,balvh=0;static int bal=0; /* 0 none, 1 rolls, 2 she has it */
static float krnd(void){krn=(krn*1103515245u+12345u)&0x7fffffff;return (krn>>8&1023)/1023.f;}
static void ksnd(int i){if(!ONL_&&osnd&&osay&&voxt>=voxl&&hi<0&&app<0&&!mon)voxq=2000+NKL*3+4+i;} /* 0 meow 1 trill 2 purr */
static void kga(float x,float y,int na,int nop,float sn){ktx=cl(x,30,RW-26);kty=y;kna=na;knop=nop;ksn=sn;kt=0;if(kop){kjx=kx;kjy=ky;kst=KS_SPRONG;kjt=0;kmoe+=.02f;}else kst=KS_LOOP;}
static void kstil(int s,float du){kst=s;kt=0;kdu=du;}
static int kwakker(void){return kst!=KS_SLAAP&&kst!=KS_ANGST;}
/* what now: the strongest wish wins, with a bit of whim */
static void kat_kies(void){float d=gx-kx,nacht=tslot()==4?.25f:0,w[6];int warm=rn_[0]>.1f,ligt=idl==I_COZY;w[0]=kmoe*1.5f+(warm?.15f:0)-nacht*.5f;w[1]=kaan*1.2f;w[2]=kspl*.9f+nacht;w[3]=.38f+(wx==WX_SNOW||wx==WX_RAIN?.12f:0)+(dayl_()>.4f?.08f:0);w[4]=.40f;w[5]=.30f;
 for(int i=0;i<6;i++)w[i]+=.42f*krnd();if(kgeen>=0&&kgeen<6)w[kgeen]-=.35f;int b=0;for(int i=1;i<6;i++)if(w[i]>w[b])b=i;kgeen=b;
 switch(b){
 case 0:if(ligt&&cst==C_REST)kga(cozk<3?OX[6]+52:gx+(gx>OX[5]?34:-34),cozk<3?181:gy-3,KS_SLAAP,0,38);else if(warm&&(krnd()<.65f||fabsf(gx-KOP[1][0])<70))kga(OX[5]+38+8*krnd(),180,KS_SLAAP,0,40);else kga(KOP[1][0],178,KS_SLAAP,KO_BANK,40);break;
 case 1:kga(gx+(d>0?-24:24),cl(gy-2,176,195),KS_ZIT,0,52);kbz=1;break;
 case 2:{float x=60+krnd()*(RW-120);kga(x,180+krnd()*14,KS_LOER,0,nacht>0?150:96);break;}
 case 3:kga(KOP[2][0]+26,178,KS_ZIT,KO_RAAM,44);break;
 case 4:kstil(KS_WAS,4+3*krnd());break;
 default:if(krnd()<.3f)kga(KOP[3][0]+20,178,KS_ZIT,KO_KAST,44);else kga(cl(kx+(krnd()-.5f)*260,40,RW-40),178+krnd()*16,KS_ZIT,0,34);}}
/* somebody asks something of her. 0 = she does not want to */
static int katdoe(int w){if(vuur_()>.3f&&w!=KW_AF)return 0;switch(w){case KW_KOM:case KW_AAI:kga(gx+(gx>RW-60?-19:19),cl(gy,176,196),KS_ZIT,0,58);kbz=1;return 1;case KW_BAL:if(kst==KS_SLAAP&&kmoe>.75f)return 0;bal=1;balx=gx+12*(gdir<0?-1:1);baly=gy;balh=20;balvx=(gx>RW/2?-1:1)*(110+60*krnd());balvh=70;kmoe+=.1f;if(kst==KS_SLAAP)kstil(KS_ZIT,.3f);return 1;
 case KW_SLAAP:kmoe=1;kga(rn_[0]>.1f?OX[5]+42:KOP[1][0],180,KS_SLAAP,rn_[0]>.1f?0:KO_BANK,40);return 1;case KW_RAAM:kga(KOP[2][0]+26,178,KS_ZIT,KO_RAAM,50);return 1;case KW_BANK:kga(KOP[1][0],178,KS_ZIT,KO_BANK,50);return 1;case KW_AF:if(!kop)return 0;kga(kx+40,184,KS_ZIT,0,60);return 1;}return 0;}
static int katbij(void){return kst==KS_AAI;}
static int katdicht(float r){return !kop&&fabsf(gx-kx)<r&&fabsf(gy-ky)<22;}
/* when the visitor comes in: where she was, or, after some hours, where a cat is at this time */
static void kat_kom(void){krn=clockday*977+(int)nowm*31+7;bal=0;ktip=0;khint=9;kbz=0;if(gapm<0||gapm>240){kmoe=.3f+.5f*krnd();kspl=.2f+.5f*krnd();kaan=wegd>=2?1:.3f+.4f*krnd();float r=krnd();kop=r<.45f?0:r<.7f?KO_BANK:KO_RAAM;if(kop==0){kx=OX[5]+44;ky=180;kstil(KS_SLAAP,20+20*krnd());}else{kx=KOP[kop][0];ky=KOP[kop][1];kstil(kop==KO_BANK?KS_SLAAP:KS_ZIT,12+15*krnd());}}else if(kst!=KS_SLAAP||kop>3){kop=kop>3?0:kop;kstil(KS_ZIT,3);}kjt=0;}
static int voet_=0;static float voeth=0;
#ifdef ONLINE
static void kat_voet(float dt);
#else
static void kat_voet(float dt){}
#endif
static void kat_stap(float dt){if(dt<=0||mon)return;if(voet_){kat_voet(dt);return;}kt+=dt;khint+=dt;if(kst!=KS_SLAAP)kmoe=fminf(1,kmoe+dt*.0032f);kspl=fminf(1,kspl+dt*.006f);kaan=fminf(1,kaan+dt*.005f);float d=gx-kx,ad=fabsf(d);int los=kst!=KS_SPRONG;
 if(bal==1){balx+=balvx*dt;balh+=balvh*dt;balvh-=260*dt;if(balh<0){balh=0;balvh=balvh<-40?-balvh*.45f:0;balvx*=.8f;}balvx*=expf(-dt*(balh>0?.2f:1.1f));if(balx<30||balx>RW-28){balx=cl(balx,30,RW-28);balvx*=-.7f;}}
 /* fireworks: under the writing desk */
 if(vuur_()>.3f&&los&&kst!=KS_ANGST&&!(kst==KS_LOOP&&kna==KS_ANGST)){bal=0;kga(OX[2]-6,173,KS_ANGST,0,190);}else if(kst==KS_ANGST){if(vuur_()<.2f)kstil(KS_ZIT,3);return;}
 /* Glovia comes running: away */
 if(los&&!kop&&kst!=KS_AAI&&(cst==C_RUN||cst==C_POUNCE||cst==C_SKID)&&ad<34&&d*gdir<0&&fabsf(gy-ky)<16&&idl!=I_CAT){kst=KS_SPRONG;kjt=0;kjx=kx;kjy=ky;knop=0;ktx=cl(kx+gdir*(38+20*krnd()),32,RW-28);kty=gy>187?178:194;kna=KS_ZIT;ksnd(1);kv=1;return;}
 /* Glovia strokes her, or lies by the fire with her */
 int wil=cst==C_REST&&act<0&&!krs&&(idl==I_CAT||(idl==I_COZY&&cozk==5));if(wil&&kst!=KS_AAI&&los){float tx=idl==I_CAT?gx+19:gx-(gx>OX[5]?-1:1)*21,ty=gy;if(!kop&&fabsf(kx-tx)<3&&fabsf(ky-ty)<3){kstil(KS_AAI,99);kdir=gx>kx?1:-1;ktr=fminf(99,ktr+1);ksnd(2);}else if(kst!=KS_LOOP||fabsf(ktx-tx)>3)kga(tx,ty,KS_ZIT,0,62);}
 if(kst==KS_AAI){kaan=fmaxf(0,kaan-dt*.2f);kdir=gx>kx?1:-1;if(!wil)kstil(KS_ZIT,3+3*krnd());return;}
 if(bal==1&&los&&kst!=KS_SLAAP&&!wil&&(kst!=KS_LOOP||kna!=KS_LOER||fabsf(ktx-balx)>10))kga(balx,cl(baly,178,194),KS_LOER,0,132);
 if(bal==1&&!kop&&los&&fabsf(kx-balx)<9&&balh<8){bal=2;kspl=fmaxf(0,kspl-.45f);kstil(KS_ZIT,4);ksnd(1);if(idl==I_BAL)idt=fmaxf(idt,IL[I_BAL]-2.6f);}
 if(bal==2&&kst!=KS_ZIT)bal=0;
 /* the yellow spot moves close by: that has to be caught */
 if(kwakker()&&los&&!kop&&!bal&&!wil&&kspl>.62f&&fabsf(mvx)>40&&fabsf(mkx-kx)<80&&kst!=KS_LOOP){kga(mkx,mky,KS_LOER,0,140);kspl-=.12f;}
 switch(kst){
 case KS_LOOP:{if(kna==KS_LOER&&!bal&&fabsf(mvx)>40&&fabsf(ktx-mkx)<60)ktx=mkx;float dx=ktx-kx,s=ksn*dt;if(fabsf(dx)>1)kdir=dx>0?1:-1;kph+=dt*ksn*.16f;ky+=cl(kty-ky,-26*dt,26*dt);if(fabsf(dx)<=s){kx=ktx;if(fabsf(kty-ky)>1&&kt<20)break;if(knop){kst=KS_SPRONG;kjt=0;kjx=kx;kjy=ky;break;}if(kna==KS_LOER)kstil(KS_LOER,.7f+.5f*krnd());else if(kna==KS_SLAAP)kstil(KS_SLAAP,25+40*krnd());else kstil(kna,3.5f+6*krnd());if(kbz){kbz=0;if(ad<44)ksnd(kaan>.6f?0:1);}}else kx+=cl(dx,-s,s);break;}
 case KS_SPRONG:{float L=.42f;kjt+=dt/L;float a=fminf(1,kjt);int naar=knop&&!kop;float ex=naar?KOP[knop][0]:kop?cl(kjx+(ktx>kjx?22:-22),32,RW-28):ktx,ey=naar?KOP[knop][1]:kop?182:kty;kdir=ex>=kjx?1:-1;kx=kjx+(ex-kjx)*a;ky=kjy+(ey-kjy)*a-(kop||naar?14:16)*4*a*(1-a);if(kjt>=1){kx=ex;ky=ey;kv=0;if(naar){kop=knop;if(kna==KS_SLAAP)kstil(KS_SLAAP,25+40*krnd());else kstil(kna,8+10*krnd());}else if(kop){kop=0;kst=KS_LOOP;kt=0;}else kstil(KS_ZIT,2.5f);}break;}
 case KS_SLAAP:kmoe=fmaxf(0,kmoe-dt*.014f);if(ad<16&&!kop&&cst!=C_REST&&kt>2){kstil(KS_ZIT,2);ksnd(1);break;}if(kt>kdu&&kmoe<.35f)kstil(KS_WAS,3);break;
 case KS_LOER:if(kt>kdu){float x=kx+kdir*(bal?0:26);if(krnd()<.75f&&!bal){kst=KS_SPRONG;kjt=0;kjx=kx;kjy=ky;knop=0;ktx=cl(x,32,RW-28);kty=ky;kspl=fmaxf(0,kspl-.25f);}else kstil(KS_ZIT,2);}break;
 default:if(ad<130&&kst==KS_ZIT&&!kop&&bal!=2)kdir=d>0?1:-1;if(kst==KS_ZIT&&kaan>.8f&&ad<60&&kt>1.5f&&kt-dt<=1.5f)ksnd(0);if(kt>kdu)kat_kies();}}
/* Glovia's side: 1 = she does something with the cat now instead of what she was going to do */
static int kat_en_zij(int n){float ad=fabsf(gx-kx);if(vuur_()>.3f)return 0;if(n==6&&kop==KO_BANK&&!ONL_){katdoe(KW_AF);zegk=72;istart(I_ZEG);ictx=-1;return 1;}if(n==6&&kop==KO_BANK)katdoe(KW_AF);
 if(kst==KS_SLAAP&&ad<60&&!kop&&kzei!=clockday&&!ONL_){kzei=clockday;zegk=tslot()==4?76:75;istart(I_ZEG);return 1;}if(kst==KS_SLAAP||idl||ilast==I_CAT||ilast==I_BAL)return 0;float r=krnd();if(kaan>.55f&&ad<90&&r<.6f){istart(I_CAT);return 1;}if(kspl>.6f&&ad<150&&r>.7f){istart(I_BAL);return 1;}return 0;}
static void bal_gooi(float t,float dt){if(t>=.5f&&t-dt<.5f&&!katdoe(KW_BAL))idt=IL[I_BAL]-.2f;}
static void kat_teken(int c,int voor,float dt){int op=kop||(kst==KS_SPRONG&&ky<164);if(voor!=(!op&&ky>gy))return;int x=(int)kx-c,y=(int)(ky-voeth);
 if(bal){int bx_=bal==2?x+kdir*13:(int)balx-c,by=(bal==2?y:(int)baly)-(bal==1?(int)balh:0);if(bx_>-5&&bx_<W+5){for(int j=-3;j<=3;j++)for(int i=-3;i<=3;i++)if(i*i+j*j<12)lq(bx_+i,by-3+j,dk((i+j+(int)(balx*.3f)+30)%3?0xd0404a:0xf0808a,1.1f-.05f*(i+j)));}}
 if(x<-24||x>W+24)return;if(!op&&voeth<=0)for(int i=-9;i<=9;i++)for(int j=-2;j<=1;j++)if(i*i/81.f+j*j/4.f<1&&((i+j)&1)&&x+i>=0&&x+i<W&&kty+j<202){int Y=(kst==KS_SPRONG?(int)(kjy+(kty-kjy)*fminf(1,kjt)):y)+j;if(Y<202){u8*p=fb[Y][x+i];p[0]*=.55f;p[1]*=.55f;p[2]*=.6f;}}
 int dicht=0,ho=kst==KS_LOOP||kst==KS_SPRONG;katl=1;if(kst==KS_SLAAP){cat(x,y,kdir,3,ot);dicht=1;}else if(kst==KS_ANGST)cat(x+((int)(ot*18)&1),y,1,5,0);else if(kst==KS_LOER)cat(x+(kt>kdu-.35f?(int)(ot*20)&1:0),y,kdir,5,ot);else if(ho)cat(x,y,kdir,0,kst==KS_SPRONG?.1f:kph);else if(kst==KS_WAS){cat(x,y,kdir,4,ot);dicht=1;}else{dicht=kst==KS_AAI||fmodf(ot+2,4.7f)<.14f||(kst==KS_ZIT&&kmoe>.8f&&fmodf(ot,3)<1.6f);cat(x,y,kdir,dicht?2:1,ot);}katl=0;
 if(dke>.25f&&!dicht){int p0=ho||kst==KS_LOER||kst==KS_ANGST,q=kst==KS_LOER||kst==KS_ANGST?3:0;for(int e=0;e<2;e++)for(int j=0;j<2;j++){int X=x+(p0?e?11:8:e?3:-1)*kdir,Y=y+(p0?-14+q:-17)+j;if(X>=0&&X<W&&Y>0&&Y<202)put(X,Y,0xb8f060);}}
 if(kst==KS_SLAAP)for(int k=0;k<2;k++){float a=fmodf(ot*.28f+k*.5f,1);if(a<.85f&&dke<.6f)TO("z",x+kdir*10+a*9,y-22-(int)(a*16),1,0xc8e4ff);}
 if(kst==KS_AAI){float t=kt;for(int k=0;k<2;k++){float a=fmodf(t*.6f+k*.5f,1);if(t*.6f>k*.5f&&a<.85f)heart(x-6+k*9+2*sinf(a*6),y-30-a*18,k?0xe08a96:0xe05a6a);}if(t>1&&t<3.2f&&obub)TO("prrr",(int)cl(x+4,0,W-34),y-44,1,0xf6d080);}
 (void)dt;}
