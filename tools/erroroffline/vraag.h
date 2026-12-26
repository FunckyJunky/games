/* vraag.h - how the morning talk looks and moves; its words are in vraag_words.h */
static void qstart(void){qph=Q_ASK;qt=0;qpt=0;qpop=0;voxf(qstep==6?VON:QV0+qstep);}
static int bmode;static void bopen(void),bphone(void);
static void qopen(void){qwob=0;qcard=0;bmode=0;if(qstep<QN){if(!qstep&&tslot()>=3)bopen();else qstart();}else voxf(1130);}
static void qsave(void){hist[0].date=DAY_NUM;for(int i=0;i<QN;i++)hist[0].v[i]=qv[i];}
static void qkey(int k,int lr,int ud){
 if(qstep>=QN){if(k==K_A&&qcard>.6f){play(S_PAGE);bopen();}if(k==K_X){play(S_OPEN);bphone();}return;}
 if(k==K_X){play(S_OPEN);bphone();return;}
 if(qph==Q_ASK){int d=lr?lr:-ud,n=QM[qstep],*v=&qv[qstep],o=*v;if(!lr&&!ud&&k!=K_A)return;
  if(k==K_A){qph=Q_WRITE;qpt=0;play(S_PEN);return;}
  if(qstep==0||qstep==3)*v=cl(*v+d,0,n-1);else if(qstep==5){if(lr)*v=*v%3+lr<0?*v+2:*v%3+lr>2?*v-2:*v+lr;if(ud)*v=(*v+3)%6;}else if(qstep==6)*v=(*v+(ud?ud:lr)+n)%n;else *v=(*v+(lr?lr:ud)+n)%n;
  if(o!=*v){qwob=.3f;play(S_BLIP);}return;}
 if(k==K_A){if(qph==Q_WRITE)qpt=9;else qpt=99;}}
/* --- small pictures, all drawn round a middle point --- */
static void qblob(float cx,float cy,float rx,float ry,u32 a,u32 b){for(int j=-ry-1;j<=ry+1;j++)for(int i=-rx-1;i<=rx+1;i++){float x=i/rx,y=j/ry,d=x*x+y*y;if(d<=1)put(cx+i,cy+j,(x*.6f+y+((B4[(int)(cy+j)&3][(int)(cx+i)&3]-8)*.02f)>.25f)?b:a);}}
static void qglow(float cx,float cy,float R,u32 c,float k){for(int j=-R;j<=R;j++)for(int i=-R;i<=R;i++){float d=sqrtf(i*i+j*j)/R;int X=cx+i,Y=cy+j;if(d<1&&X>=0&&X<W&&Y>=0&&Y<202&&(B4[Y&3][X&3]+.5f)/16<k*(1-d)){u8*p=fb[Y][X];put(X,Y,mix(p[0]<<16|p[1]<<8|p[2],c,.42f));}}}
static void qcloud(float x,float y,float k,u32 a,u32 b){qblob(x-9*k,y+2*k,8*k,6*k,a,b);qblob(x+9*k,y+2*k,9*k,6*k,a,b);qblob(x,y-3*k,9*k,8*k,a,a);qblob(x+1*k,y+3*k,12*k,5*k,a,b);}
static void qsun(float x,float y,float r){for(int k=0;k<10;k++){float a=k*.6283f+ot*.35f;for(int q=0;q<4;q++)rect(x+(r+4+q)*cosf(a),y+(r+4+q)*sinf(a),2,2,q<2?0xffe08a:0xf6b04a);}qblob(x,y,r,r,0xfff0a8,0xf6c050);}
static void qweather(int w,float x,float y,float k){float q=floorf(ot*12)/12;
 if(w<2)qsun(x+(w?-7*k:0),y-(w?5*k:0),(w?8:12)*k);if(w==1)qcloud(x+6*k,y+5*k,k*.8f,0xffffff,0xc8d4e4);if(w==2){qcloud(x-7*k+2*sinf(ot),y-3*k,k*.8f,0xb8c4d2,0x93a2b6);qcloud(x+5*k-2*sinf(ot),y+4*k,k,0xe2e8ee,0xb0bccb);}
 if(w>=3){u32 a=w==3?0x9aa8bc:0x6a7088,b=w==3?0x71809a:0x474c66;for(int i=0;i<9;i++){float z=fmodf(q*1.6f+hf(i,3),1);rect(x+(-15+i*3.8f)*k-z*4*k,y+(7+z*15)*k,1+(k>1.4f),3*k,0x7fb4e0);}qcloud(x,y-3*k,1.1f*k,a,b);if(w==4&&fmodf(ot,1.7f)<.42f){int X=x+2*k,Y=y+4*k;for(int j=0;j<15*k;j++){float z=j/k;int i=(z<6?-z*.7f:z<8?-4+(z-6)*2.5f:1-(z-8)*.7f)*k;rect(X+i,Y+j,2+(k>1.4f),1,0xfff0a0);}}}}
static void qicon(int s,int v,float x,float y,float k){ /* the answer as a picture; k 1 = about 26 high */
 #define R_(a,b,w,h,c) rect(x+(a)*k,y+(b)*k,(w)*k<1?1:(w)*k,(h)*k<1?1:(h)*k,c)
 if(s==0){float z=v/10.f;if(z<.5f){qblob(x,y,9*k,9*k,0xf4ecd0,0xc8c0b0);qblob(x+4*k,y-3*k,7.5f*k,7.5f*k,0x2a3560,0x2a3560);}else qsun(x,y,(5+4*z)*k);}
 else if(s==1){qcloud(x,y,1.15f*k,0xf0eefc,0xc4c0e0);if(v==0){for(int e=-1;e<2;e+=2)qblob(x+e*2.6f*k,y-2*k,3.1f*k,3.1f*k,0xe86a86,0xc84a68);for(int j=0;j<6;j++)R_(-5+j,-1+j,10-2*j,1.2f,0xd85a78);}
  if(v==1){qblob(x,y-1*k,7*k,3.6f*k,0x6ac0b0,0x3f8a86);R_(6,-4,3,6,0x3f8a86);R_(-4,-3,1.6f,1.6f,0x101820);R_(-3,2,1.4f,5,0xf2bd98);R_(2,2,1.4f,5,0xf2bd98);R_(-4,6,3,1.4f,0xc83a4a);R_(1,6,3,1.4f,0xc83a4a);}
  if(v==2){for(int i=0;i<3;i++)R_(-6+i*5,-1,2,2,0x8a86b0);}}
 else if(s==2)qweather(v,x,y,k*.72f);
 else if(s==3){float f=.3f+v*.16f;R_(-6,6,12,3,0xb07a30);R_(-4,9,8,2,0x7a4a20);R_(-5,-8,10,14,0x3a4a5c);R_(-4,-7,8,12,0x24303e);int h=12*f;R_(-2.5f,4-h*.9f,5,h,0xf79b3a);R_(-1.5f,5-h*.6f,3,h*.6f,0xfff0a0);R_(-6,-10,12,2,0xb07a30);R_(-1,-13,2,3,0xb07a30);}
 else if(s==4){if(v==0){for(int e=0;e<2;e++){float o=e*9-9;R_(o,-9,6,12,e?0xf0c040:0xd8a830);R_(o,2,9,5,e?0xf0c040:0xd8a830);R_(o,-9,6,2,0x2a3a5a);R_(o,7,9,2,0x5a4020);}}
  if(v==1){R_(-9,-3,15,10,0xf0e6d8);R_(-9,-3,15,2,0xffffff);R_(6,-1,4,6,0xe0d0c0);R_(-9,7,15,2,0xb8a898);qblob(x-1.5f*k,y-1*k,5*k,1.4f*k,0x8a4a28,0x8a4a28);for(int i=0;i<3;i++){float a=fmodf(ot*.6f+i*.33f,1);R_(-6+i*4+sinf(a*7),-6-a*8,1.5f,2,0xd8d0e0);}}
  if(v==2){R_(-1,-12,2,22,0x8a7a6a);R_(-5,9,10,2,0x6a5a4a);float a=.6f*sinf(ot*1.7f);for(int i=-10;i<=10;i++)R_(i*cosf(a),-6+i*sinf(a)*.4f,1.6f,i>5?4:2,i>5?0xe05a4a:0xf0c060);R_(-2,-14,4,3,0xe05a4a);}}
 else if(s==5){switch(v){
  case 0:R_(-8,2,16,8,0xc88a50);R_(-8,2,16,2,0xe8b070);R_(-5,-9,3,11,0xf0c040);R_(-5,-12,3,3,0xf0d0b0);R_(1,-7,2,9,0xc0c8d0);R_(-1,-11,7,4,0x8a94a0);break;
  case 1:R_(-10,-8,18,17,0xf4ead4);R_(-10,-8,18,1,0xffffff);R_(-8,-6,14,3,0x3a2a24);R_(-8,-1,6,7,0x9ab0c0);for(int i=0;i<4;i++)R_(0,-1+i*2,6,1,0xa89080);R_(8,-5,2,14,0xd8c8a8);break;
  case 2:qblob(x,y+4*k,11*k,4*k,0x7a90b8,0x566a92);qblob(x-6*k,y,5*k,3*k,0xf4f0ea,0xd0ccd8);for(int i=0;i<2;i++){float a=fmodf(ot*.5f+i*.5f,1);T("z",x+(2+i*3+a*3)*k,y-(10+a*8)*k,1,0xc8d4f0);}break;
  case 3:{float b=fabsf(sinf(ot*4))*2;R_(-4,-9-b*.5f,2,13,0xf6d080);R_(6,-11-b*.5f,2,13,0xf6d080);R_(-4,-11-b*.5f,12,3,0xf6d080);qblob(x-5*k,y+(5-b*.5f)*k,3.6f*k,2.8f*k,0xffe8a8,0xd8a030);qblob(x+5*k,y+(3-b*.5f)*k,3.6f*k,2.8f*k,0xffe8a8,0xd8a030);}break;
  case 4:for(int e=0;e<2;e++){float o=e*8-9,u=((int)(ot*5)+e)&1?-3:0;R_(o,-3+u,7,8,e?0xe05a5a:0xc84a4a);R_(o,3+u,11,5,e?0xe05a5a:0xc84a4a);R_(o,8+u,11,2,0xf4f0ea);R_(o+1,0+u,5,1,0xf4f0ea);}break;
  case 5:for(int e=-1;e<2;e++){float o=e*8,j=e?0:-3;static const u32 CC[3]={0x5f8fc0,0xe08a96,0x6aa87a};qblob(x+o*k,y+(-4+j)*k,3.8f*k,4*k,e?0xe8b890:0xf6cba8,0xc89068);R_(o-4,1+j,8,9-j,CC[e+1]);R_(o-4,1+j,8,1,dk(CC[e+1],1.25f));}break;}}
 else{static const u32 PC[3]={0xf6d080,0x9fd0c0,0xf0a0a8};R_(-8,-10,16,20,PC[v%3]);R_(-8,-10,16,2,0xffffff);R_(-1,-13,3,4,0xd63a3a);for(int i=0;i<4;i++)R_(-5,-4+i*3,i==3?6:10,1,dk(PC[v%3],.6f));}
 #undef R_
}
/* --- the picture in which you choose --- */
#define SX_ 86
#define SY_ 62
#define SW_ 148
#define SH_ 100
static void qstage(float dt){int v=qv[qstep];float q=floorf(ot*12)/12,wb=qwob>0?sinf(qwob*30)*qwob*8:0;(void)dt;
 static const u32 G[QN][3]={{0x10183a,0xf0a060,0x8fc4e8},{0x2a2450,0x6a5a98,0xa888c0},{0x33486a,0x6f94b8,0xb8d4e4},{0x140d18,0x3a2028,0x6a3a28},{0x3a5a58,0x86a890,0xd8d8a8},{0x4a2c48,0x9a4c60,0xe89a70},{0x24364a,0x4a7080,0x90b0a8}};
 for(int y=0;y<SH_;y++)for(int x=0;x<SW_;x++){float a=y/(float)SH_+(B4[y&3][x&3]-7.5f)*.012f;u32 c;
  if(qstep==0){float z=v/10.f;static const u32 S0[4]={0x0c1230,0x24244e,0x7a4a72,0x6fb4e4},S1[4]={0x1c2450,0x6a3c66,0xf0a060,0xd8f0f4};float f=z*3;int i=f>=3?2:(int)f;f-=i;c=mix(mix(S0[i],S0[i+1],f),mix(S1[i],S1[i+1],f),floorf(a*7)/7);}
  else{float b=floorf(a*8)/8;c=b<.5f?mix(G[qstep][0],G[qstep][1],b*2):mix(G[qstep][1],G[qstep][2],b*2-1);}
  put(SX_+x,SY_+y,c);}
 int cx=SX_+SW_/2,cy=SY_+44;
 if(qstep==0){float z=v/10.f;static float zz=.6f;zz+=(z-zz)*fminf(1,dt*7);if(z<.55f)for(int i=0;i<26;i++)if(hf(i,9)>z*1.3f){int x=SX_+4+hf(i,1)*140,y=SY_+4+hf(i,2)*52;put(x,y,((int)(ot*2)+i)%5?0xc8d0f0:0xffffff);if(i%6==0){put(x+1,y,0x8a94c8);put(x-1,y,0x8a94c8);put(x,y+1,0x8a94c8);put(x,y-1,0x8a94c8);}}
  float a=3.1416f*(1-zz),X=cx+56*cosf(a),Y=SY_+64-46*sinf(a);for(int i=0;i<40;i++)if(i&1)put(cx+56*cosf(3.1416f*i/39),SY_+64-46*sinf(3.1416f*i/39),0xffffff);
  if(zz<.5f){qglow(X,Y,24,0xc8d0ff,.5f);qblob(X,Y,9,9,0xfff8e0,0xd0c8b0);for(int j=-8;j<=8;j++)for(int i=-8;i<=8;i++){float dx=i+4,dy=j+3;if(i*i+j*j<=81&&(i-4)*(i-4)+(j+3)*(j+3)<62){(void)dx;(void)dy;put(X+i,Y+j,mix(0x0c1230,0x7a4a72,cl(zz*2,0,1)));}}}else{qglow(X,Y,34,0xfff0a0,.8f);qsun(X,Y,9);}
  /* a bed under the arc: the calmer the night, the smoother the blanket */
  rect(SX_+30,SY_+58,5,28,0x6a4028);rect(SX_+113,SY_+66,4,20,0x6a4028);rect(SX_+34,SY_+74,80,8,0xe8dcc8);qblob(SX_+48,SY_+70,11,6,0xffffff,0xd8d0dc);qblob(SX_+50,SY_+66,6,6,SKIN,dk(SKIN,.85f));qblob(SX_+49,SY_+62,7,4,HAIR,dk(HAIR,.8f));for(int i=0;i<62;i++){float bump=(1-z)*(4*fabsf(sinf(i*.31f+q*(1-z)*3)))+6*sinf(i/62.f*3.14f);rect(SX_+54+i,SY_+76-bump,1,8+bump,((i/7)&1)?0x8a5a9a:0xa878b0);}
  if(v>=5)for(int i=0;i<3;i++){float b=fmodf(ot*.35f+i*.33f,1);T(i&1?"Z":"z",SX_+60+b*26,SY_+42-b*24,1,b<.7f?0xffffff:0xc8c0e0);}else{float b=fmodf(ot,1.2f);if(b<.6f){T("!",SX_+62,SY_+42,1,0xffb0a0);}}
  for(int k=0;k<11;k++){int X_=SX_+15+k*12;rect(X_-2,SY_+91,5,5,k<=v?0xfff0a8:0x1a1430);if(k==v)rect(X_-3,SY_+90,7,7,0xffffff),rect(X_-2,SY_+91,5,5,0xe86a86);}}
 else if(qstep==1||qstep==4){for(int i=0;i<3;i++){int on=i==v;float X=SX_+27+i*47,Y=cy+(on?-4+wb:4);if(qstep==1){for(int e=0;e<2;e++)qblob(X-3-e*4,SY_+76+e*7,3-e,2.4f-e,0xd8d4f0,0xb0acd0);}
   if(on)qglow(X,Y,30,qstep==1?0xffffff:0xfff0b0,.55f);qicon(qstep,i,X,Y,on?1.75f:1.05f);if(!on)for(int y=SY_+8;y<SY_+90;y++)for(int x=X-22;x<X+22;x++)if((x+y)&1&&x>=SX_&&x<SX_+SW_&&(qstep==4)){u8*p=fb[y][x];put(x,y,dk(p[0]<<16|p[1]<<8|p[2],.8f));}}
  if(qstep==4)for(int x=0;x<SW_;x++){int h=6+4*ns(x*.05f,3)+(hf(x,8)>.6f?1:0);rect(SX_+x,SY_+SH_-h,1,h,(x&3)?0x2a4a40:0x3a6050);}}
 else if(qstep==2){static float wsl=0;wsl+=(0-wsl)*fminf(1,dt*9);qweather(v,cx,cy+2,2.1f);
  /* the outline of a head, the weather inside it */
  for(int k=0;k<90;k++){float a=2.0f+k/89.f*5.44f-1.05f;put(cx+58*cosf(a),cy+4+41*sinf(a),0xffffff);put(cx+59*cosf(a),cy+4+41*sinf(a),0xffffff);}
  for(int k=0;k<5;k++){int X=cx-32+k*16;rect(X-3,SY_+90,7,5,k==v?0xfff0a8:0x24364e);}}
 else if(qstep==3){static float lv=3;lv+=(v-lv)*fminf(1,dt*7);float f=.25f+lv*.15f,fl=.93f+.09f*ns(ot*8,2)+.05f*ns(ot*17,5);qglow(cx,cy+2,(30+lv*13)*fl,0xffb050,.25f+lv*.13f);
  rect(cx-24,SY_+70,48,5,0xb07a30);rect(cx-24,SY_+70,48,1,0xf0c060);qblob(cx,SY_+80,21,9,0xc88a38,0x8a5a20);rect(cx-14,SY_+88,28,4,0x7a4a20);rect(cx-20,SY_+92,40,3,0x5a3418);
  for(int j=0;j<52;j++){float w=15+4*sinf(j/52.f*3.1f)-(j<9?(9-j)*.7f:0);for(int i=-w;i<=w;i++){int e=fabsf(i)>w-1.6f;int X=cx+i,Y=SY_+18+j;u8*p=fb[Y][X];if(e)put(X,Y,0xd8e8f0);else if(i==(int)(-w+4)&&j>6&&j<44)put(X,Y,mix(p[0]<<16|p[1]<<8|p[2],0xffffff,.5f));}}
  {float h=44*f*fl;for(int j=0;j<h;j++){float u=j/h,w=(7+lv*.7f)*sinf(cl(u*1.05f+.12f,0,1)*3.05f)*(1-u*.25f);float o=2*sinf(ot*7+u*4)*u;for(int i=-w;i<=w;i++){float d=fabsf(i)/(w+.5f);put(cx+i+o,SY_+68-j,d<.35f&&u<.6f?0xfff8d0:d<.7f?0xffc850:0xf07a28);}}}
  rect(cx-13,SY_+13,26,5,0xb07a30);rect(cx-8,SY_+8,16,5,0xd8a040);for(int k=0;k<24;k++){float a=3.1416f*k/23;rect(cx+18*cosf(a),SY_+14-10*sinf(a),2,2,0x8a5a20);}
  for(int k=0;k<6;k++){int Y=SY_+88-k*13;rect(SX_+10,Y-9,9,10,0x1a1014);rect(SX_+11,Y-8,7,8,k<=v?(k<2?0xe86a3a:k<4?0xf6b040:0xfff0a0):0x3a2428);}}
 else if(qstep==5){for(int i=0;i<6;i++){int on=i==v,X=SX_+27+(i%3)*47,Y=SY_+27+(i/3)*47;rect(X-21,Y-20,42,41,on?0xfff0c8:0x5a3450);rect(X-20,Y-19,40,39,on?0xe8a868:0x3a2440);if(on){rect(X-20,Y-19,40,2,0xffd090);}qicon(5,i,X,Y+(on?wb-1:1),on?1.2f:1.f);}}
 else{for(int i=0;i<3;i++){int on=i==v,Y=SY_+6+i*31,o=on?4+wb*.5f:0;rect(SX_+9+o,Y+2,130,26,0x1a2430);static const u32 PC[3]={0xf6d080,0x9fd0c0,0xf0a0a8};rect(SX_+7+o,Y,130,26,on?0xfff8e4:dk(PC[i],.78f));rect(SX_+7+o,Y,6,26,PC[i]);if(on)rect(SX_+7+o,Y,130,1,0xffffff);T(DAY_QA[i],SX_+22+o,Y+3,1,0x3a2430);}}
 /* frame and what is chosen now */
 for(int e=0;e<3;e++){u32 c=e==0?0x2a1814:e==1?0xd6a24a:0x7a4a28;int a=e+1;rect(SX_-a,SY_-a,SW_+2*a,1,c);rect(SX_-a,SY_+SH_+a-1,SW_+2*a,1,c);rect(SX_-a,SY_-a,1,SH_+2*a,c);rect(SX_+SW_+a-1,SY_-a,1,SH_+2*a,c);}
 const char*l=qlabel(qstep,v);if(qstep<6){char s[32];if(qstep==0)sprintf(s,"%d - %s",v,l);else sprintf(s,"%s",l);int w=tlen(s,1),X=cx-w/2;rect(X-8,SY_+SH_+5,w+16,19,0x2a1814);rect(X-7,SY_+SH_+6,w+14,17,0xfff0dc);T(s,X,SY_+SH_+5,1,0x4a2430);int b=(int)(ot*3)&1;for(int j=0;j<5;j++){if(!((qstep==0||qstep==3)&&v==0))rect(X-20-b+j,SY_+SH_+14-j,1,2*j+1,0xf6d080);if(!((qstep==0||qstep==3)&&v==QM[qstep]-1))rect(X+w+19+b-j,SY_+SH_+14-j,1,2*j+1,0xf6d080);}}}
/* --- her notebook: every answer in pencil, the newest while you watch --- */
static void qline(int s,char*o){if(s==0)sprintf(o,"%s: %d, %s",QW[s],qv[0],qlabel(0,qv[0]));else sprintf(o,"%s: %s",QW[s],qlabel(s,qv[s]));}
static void qbook(float in,float wr){int y0=SY_-4+(int)((1-in)*(1-in)*150),X=SX_-4;for(int j=0;j<126;j++){int Y=y0+j;if(Y>201)break;for(int i=0;i<154;i++){float v=9.8f+(ns(i*.05f,j*.05f)-.5f)*1.2f-(i<10?(10-i)*.12f:0)-(j>122?2:0);u32 c=rp(SEP,12,v,i,j);if(j>14&&(j-14)%15==13)c=mix(c,0x7f94b8,.55f);if(i==16)c=mix(c,0xc8505a,.6f);put(X+i,Y,c);}}
 for(int j=8;j<120;j+=11){if(y0+j>197)break;rect(X-3,y0+j,8,3,0xb8b8c0);rect(X-3,y0+j,8,1,0xf0f0f4);rect(X+5,y0+j,3,3,0x3b1c1a);}
 for(int s=0;s<=qstep&&s<QN;s++){int Y=y0+8+s*16;if(Y>186)break;char b[48];qline(s,b);int n=strlen(b);if(s==qstep){n=cl(wr*26,0,n);b[n]=0;}
  /* a hand, not a printer: letters dance a little */
  int x=X+21;for(const char*p=b;*p;p++){char c[2]={*p,0};T(c,x,Y+((h2(p-b,s*7+3)%5)==0),1,s==qstep?0x2f3a66:0x5a6284);x+=fw[(u8)*p-32];if(x>X+146)break;}
  if(s==qstep&&wr<9&&wr*26<strlen(b)+n+1&&n<48&&in>=1&&qph==Q_WRITE){int w=(int)(ot*14)&1;for(int k=0;k<15;k++)rect(x+3+k*.6f,Y+12-k-w*2,3,1,k<3?0x2a2028:k<12?0xf0b030:0xe08a96);}}}
static void qkeycap(const char*l,const char*t,int*x,int y){int w=tlen(l,1);rect(*x,y+2,w+8,16,0x7a4a28);rect(*x+1,y+1,w+6,16,0xf6d080);T(l,*x+4,y-1,1,0x3a1c14);*x+=w+13;T(t,*x,y-1,1,0xe8d0c0);*x+=tlen(t,1)+14;}
static int qkeysw(const char*const*k,int n){int w=-14;for(int i=0;i<n;i++)w+=tlen(k[i*2],1)+13+tlen(k[i*2+1],1)+14;return w;}
static void qkeys(const char*const*k,int n){rect(0,202,W,38,0x1c1014);rect(0,202,W,1,0xd6a24a);rect(0,203,W,1,0x4a2a1c);int x=(W-qkeysw(k,n))/2;for(int i=0;i<n;i++)qkeycap(k[i*2],k[i*2+1],&x,212);}
static void qbubble(const char*a,const char*b,float n,int who){int h=b?41:24,y=b?17:24;for(int j=0;j<h;j++){int e=j<1||j>=h-1?3:j<2||j>=h-2?1:0;rect(6+e,y+j,228-2*e,1,j>h-3?0xe0c8b0:0xfff4e2);}for(int j=0;j<9;j++)rect(44+j/2,y+h+j,10-j,1,0xfff4e2);
 int c=n;for(int l=0;l<2;l++){const char*z=l?b:a;if(!z)continue;char s[64];int k=strlen(z);if(c<k)k=c<0?0:c;memcpy(s,z,k);s[k]=0;c-=strlen(z);T(s,18,y+1+l*18,1,who?0x9a3a4c:0x4a2430);}}
/* --- the card of the day --- */
static void qcarddraw(float dt){qcard+=dt;float in=ss(0,.6f,qcard);for(int y=0;y<202;y++)for(int x=0;x<W;x++)put(x,y,rp(BRK,7,1.7f+(ns(x*.03f,y*.4f)-.5f)*1.6f+1.2f*expf(-((x-120)*(x-120)+(y-90)*(y-90))/9000.f),x,y));
 int Y=8+(int)((1-in)*(1-in)*220);rect(12,Y+4,220,190,0x140a0c);if(Y<202){rect(8,Y,224,188,0xfff8ea);rect(8,Y,224,1,0xffffff);
  /* a landscape made of your answers: sleep is the sun, your head the sky, your lamp the lighthouse */
  float z=qv[0]/10.f;int wv=qv[2];static const u32 A1[5]={0x6fb4e4,0x86b4d8,0x8a9cb4,0x667a94,0x3a4260},B1[5]={0xffe0a8,0xf0dcc0,0xc8ccd0,0x98a6b4,0x6a6c88};
  for(int y=0;y<84;y++)for(int x=0;x<136;x++){int YY=Y+8+y;if(YY>201)continue;float a=y/52.f+(B4[y&3][x&3]-7.5f)*.014f;u32 c=y<52?mix(A1[wv],B1[wv],floorf(cl(a,0,1)*7)/7):rp(SEA,11,(wv>2?3.4f:5.4f)+1.3f*sinf(y*1.1f+x*.06f+ot*1.6f)-(y-52)*.05f,x,y);if(y>66+3*sinf(x*.05f))c=rp(GRS,9,4.2f+2*ns(x*.4f,y*.5f)-(y-66)*.1f,x,y);put(16+x,YY,c);}
  if(Y<20){qsun(38,Y+52-34*z,5+z*3);for(int y=60;y<74;y++)for(int x=0;x<0;x++)put(x,y,0);
   {int X=116,b=Y+74;for(int j=0;j<34;j++){float w=4+j*.07f;for(int i=-w;i<=w;i++)put(X+i,b-34+j,((j/7)&1)?(i<0?0xf4ead8:0xc8bcb0):(i<0?0xd6493a:0x8a2a2c));}rect(X-4,b-41,9,7,0xfff2c0);rect(X-5,b-43,11,2,0x8a2a2c);rect(X-3,b-46,7,3,0xb03a34);float R=8+qv[3]*7;qglow(X,b-38,R,0xffe890,.35f+qv[3]*.1f);if(qv[3]>1){float a=ot*.9f,c=cosf(a);for(int i=6;i<20+qv[3]*13;i++)for(int j=-i/9-1;j<=i/9+1;j++){int x=X+(c>0?i:-i)*fabsf(c),y=b-38+j;if(x>=16&&x<152&&(B4[y&3][x&3]+.5f)/16<.5f*fabsf(c))put(x,y,0xfff2b0);}}}
   if(wv>0&&wv<4){qcloud(66+4*sinf(ot*.3f),Y+24,.9f,wv<2?0xffffff:0xd8dee6,wv<2?0xd8e4f0:0xaab6c4);if(wv>1)qcloud(98-4*sinf(ot*.3f),Y+18,.7f,0xc8d0da,0x9aa8b8);}if(wv>=3)for(int i=0;i<26;i++){float a=fmodf(ot*1.4f+hf(i,2),1);rect(18+hf(i,1)*130-a*6,Y+22+a*52,1,3,0xb8d4ec);}if(wv==4)qweather(4,74,Y+24,1);
   if(qv[4]==0){int X=60+(int)(8*sinf(ot*.5f)),b=Y+79;rect(X-2,b-12,5,8,DRESS);rect(X-2,b-4,1,4,SKIN);rect(X+1,b-4,1,4,SKIN);rect(X-2,b-17,5,5,HAIR);rect(X-1,b-15,3,3,SKIN);}else{rect(40,Y+60,22,14,0x8a5a3a);for(int i=0;i<8;i++)rect(39+i,Y+59-i,24-2*i,1,0x5a2a2a);rect(47,Y+64,6,6,0xfff0a0);rect(56,Y+48,3,7,0x5a3a2a);for(int i=0;i<3;i++){float a=fmodf(ot*.4f+i*.33f,1);qblob(57+a*9,Y+46-a*16,2+a*2,2+a*2,0xf0ece8,0xd0ccd0);}}}
  for(int x=15;x<153;x++){put(x,Y+7,0x6a4a3a);if(Y+92<202)put(x,Y+92,0x6a4a3a);}for(int y=7;y<93&&Y+y<202;y++){put(15,Y+y,0x6a4a3a);put(152,Y+y,0x6a4a3a);}
  /* stamp and date */
  if(Y<20){rect(186,Y+8,38,42,0xf0d8c0);for(int i=0;i<10;i++){rect(185,Y+9+i*4,2,2,0xfff8ea);rect(223,Y+9+i*4,2,2,0xfff8ea);}rect(189,Y+11,32,36,0xc85a5a);qblob(205,Y+34,9,10,0xf6cba8,0xe0a884);qblob(205,Y+23,10,6,HAIR,dk(HAIR,.9f));rect(195,Y+24,3,16,HAIR);rect(212,Y+24,3,16,HAIR);rect(201,Y+33,2,3,0x3a1c1c);rect(208,Y+33,2,3,0x3a1c1c);put(202,Y+39,0xa03a3a);rect(203,Y+40,5,1,0xa03a3a);put(208,Y+39,0xa03a3a);T(CODE,204-tlen(CODE,1)/2,Y+50,1,0xb08a78);
   T(DAY_SHORT,160,Y+74,1,0x8a5a4a);for(int k=0;k<18;k++){float a=k*.349f;put(172+13*cosf(a),Y+28+13*sinf(a),0x8a7a90);put(172+9*cosf(a),Y+28+9*sinf(a),0x8a7a90);}for(int k=0;k<3;k++)for(int i=0;i<30;i++)put(178+i,Y+22+k*6+(int)(1.5f*sinf(i*.5f)),0x8a7a90);
   for(int s=0;s<3;s++){static const u8 Z[3]={1,5,6};static const int XX[3]={28,90,156};int X=XX[s];qicon(Z[s],qv[Z[s]],X,Y+108,s==0?.62f:.72f);const char*t=s==0?(const char*[]){"mooi","raar","stil"}[qv[1]]:s==1?(const char*[]){"maken","nieuws","rust","muziek","gaan","mensen"}[qv[5]]:DAY_QA[qv[6]];if(s==2&&!strncmp(t,"een ",4))t+=4;T(t,X+14,Y+99,1,0x5a3a40);}
   /* the week: how you slept, and the weather in your head */
   rect(16,Y+122,208,1,0xe0ccb0);T("jouw week",16,Y+122,1,0xa8846a);static const char*DD="zmdwdvz";for(int d=0;d<7;d++){int X=92+d*20,k=-1;for(int i=0;i<7;i++)if(hist[i].date==DAY_NUM-6+d)k=i;char c[2]={DD[(DAY_DOW+1+d)%7],0};T(c,X-3,Y+166,1,d==6?0xc8505a:0xa8846a);if(k<0){for(int i=0;i<8;i+=2)rect(X-4+i,Y+162,1,1,0xd0b8a0);continue;}int h=2+hist[k].v[0]*1.9f;h=(int)(h*ss(.4f+d*.08f,.9f+d*.08f,qcard));rect(X-5,Y+165-h,10,h,d==6?0xe08a96:0xc8b0c8);rect(X-5,Y+165-h,10,1,0xffffff);if(d==6||hist[k].v[2]>=0)qweather(hist[k].v[2],X,Y+133,.30f);}
   T("slaap en weer",16,Y+142,1,0xc8ac94);}}
 const char*K_[6]={"A","vragen","X","telefoon","B","terug"};qkeys(K_,3);}
static void a_vraag(float dt){qwob=fmaxf(0,qwob-dt);
 if(qstep>=QN){qcarddraw(dt);return;}
 qt+=dt;qpt+=dt;
 /* the corner of the hut: planks, a string of seven lamps that go on one by one, the morning outside gets lighter */
 float dn=(qstep+(qph?cl(qpt,0,1):0))/7.f;for(int y=0;y<202;y++)for(int x=0;x<W;x++){int r=y%21;float v=2.0f+dn*.9f+(r<2?-1.1f:r<4?.6f:0)+(ns(x*.03f+y/21*9,y*.35f)-.5f)*1.5f+(1.8f+dn)*expf(-((x-44)*(x-44)*1.2f+(y-120)*(y-120))/3600.f);if(y>186)v=3.0f+dn-(y-186)*.05f+(ns(x*.06f,y*.9f)-.5f);if(y==186)v=.4f;put(x,y,rp(BRK,7,v,x,y));}
 for(int x=0;x<W;x++)put(x,2+(int)(5*fabsf(sinf((x-9)*3.1416f/37))),0x2a1814);for(int k=0;k<7;k++){int X=9+k*37,Y=3,on=k<qstep||(k==qstep&&qph==Q_REACT),now=k==qstep;rect(X-1,Y,3,2,0x2a1814);if(on)qglow(X,Y+6,13,0xffd070,.7f);qblob(X,Y+6,now?4.2f:3.4f,now?4.8f:4,on?0xfff0a0:now?0xe08a96:0x6a4038,on?0xf6b040:now?0xa84a5a:0x3a2020);}
 plate(5,64);
 /* Glovia: listens, writes, answers */
 float sc=voxt<voxl?(sinf(ot*19)>-.2f):0;int bl=fmodf(ot,3.4f)<.13f,r=qph==Q_REACT;int ri=qstep<6?qreact(qstep,qv[qstep]):0;sit=arm=0;sway=0;float up=0;
 if(qph==Q_WRITE){arm=3;sway=1.2f*sinf(ot*6);bl=fmodf(ot,1.1f)<.7f;}else if(r){int glad=ri==2||ri==3||ri==6||ri==11||ri==12||ri>=15&&ri!=17||qstep==6,soft=ri==0||ri==8||ri==9||ri==17;arm=glad?1:soft?0:5;if(glad)up=6*fabsf(sinf(qpt*7))*(qpt<1.4f);if(ri==4)bl=1;sway=soft?2:0;}else{arm=qt<1.2f?0:qstep==3?1:5;if(qt>4)arm=0;sway=qwob>0?2:.7f*sinf(ot*1.3f);}
 for(int j=-4;j<=4;j++)for(int i=-28;i<=28;i++)if(i*i/784.f+j*j/16.f<1&&((i+j)&1))put(44+i,196+j,0x1a0c0c);
 glovia(0,0,-1,!qph&&qt<1.2f&&!qstep?1:0,bl,0,sc);blit(44-72,64-(int)up,2,0,0,0);
 if(qph==Q_WRITE||r){int bx=30,by=132-(int)up;if(qph==Q_WRITE){rect(bx,by,30,22,0x7a2f3a);rect(bx+1,by+1,28,20,0xa8404c);rect(bx+12,by+7,7,7,0xf6d080);int w=(int)(ot*14)&3;for(int k=0;k<12;k++)rect(bx+24+k*.7f+w,by-2-k,3,1,k<2?0x2a2028:k<10?0xf0b030:0xe08a96);}
  if(r&&arm==1)for(int k=0;k<6;k++){float a=fmodf(qpt*.7f+k*.17f,1);if(qpt>k*.12f&&a<.9f)heart(18+hf(k,3)*52+4*sinf(a*7+k),84-a*30,k&1?0xf6d080:0xe86a86);}sway=0;}
 arm=0;sway=0;
 float in=qph==Q_ASK?(qt<.25f&&qstep?1-qt/.25f:0):cl(qpt/.3f,0,1);if(qph==Q_ASK||in<1)qstage(dt);if(in>0){if(qph==Q_ASK){qstep--;qbook(in,99);qstep++;}else qbook(in,r?99:qpt-.35f);}
 if(r){const char*a=qstep<6?QRT[ri][0]:DAY_QR[qv[6]][0],*b=qstep<6?QRT[ri][1]:DAY_QR[qv[6]][1];qbubble(a,b,qpt*34,1);}else qbubble(qstep<6?QT_[qstep][0]:DAY_Q[0],qstep<6?QT_[qstep][1]:DAY_Q[1],qt*30,0);
 if(qph==Q_ASK){const char*K_[4]={qstep==6?"^v":"< >","kies","A","schrijf op"};qkeys(K_,2);}else{const char*K_[2]={"A",r?"verder":"..."};qkeys(K_,1);}
 if(qph==Q_WRITE){char b[48];qline(qstep,b);if(qpt>.6f+strlen(b)/26.f){qph=Q_REACT;qpt=0;voxf(qstep<6?QV0+6+ri:VON+1+qv[6]);qsave();if(qstep<QN)answers++;}}
 else if(r&&qpt>voxl+.7f&&(qpt>50||voxt>=voxl)){qstep++;if(qstep<QN)qstart();else{qcard=0;qsave();voxf(QV0+27);play(S_WIN);}}}
