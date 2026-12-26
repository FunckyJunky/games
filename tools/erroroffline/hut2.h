/* hut2.h - reading the paper on the sofa or by the fire, the way from the radio play through the flames back into the room, and the book that goes back on its shelf */
static u8 dsnap[H][W][3],rsnap[H][W][3];
static void chill(void){hi=-1;twt=-1;act=-1;cst=C_REST;gx=mkx=OX[5]+24;gy=mky=188;gdir=-1;mvs=0;idl=I_CHILL;idt=0;icnt++;cam=cl(gx-120,0,RW-W);}
static void say_bye(void){idl=I_WAVE;idt=0;}
static void krstep(float dt){float tx=krk==6?OX[6]-2:OX[5]+26;cst=C_REST;krt+=dt;
 if(krs==1){float d=tx-gx;gy+=(188-gy)*fminf(1,dt*4);if(fabsf(d)>2){gdir=sgn(d);gx+=gdir*fminf(96*dt,fabsf(d));gph+=dt*12;mvs+=(1-mvs)*fminf(1,dt*12);}else{krs=2;krt=0;mvs=0;gph=0;gdir=1;readp(S_K0+krp);}}
 else if(!reading()&&krt>1.2f){krp++;krt=0;if(krp>=NP){krs=0;krp=0;play(S_STOP);say_bye();}else readp(S_K0+krp);}
 mkx=gx;mky=gy;}
static void krpose(void){arm=3;if(krs==1)return;sit=1;if(krk==6)idley=-13;sway=.6f*sinf(ot*.9f);idtalk=reading();}
static void krprops(int x,int y){int by=y-(sit?25:33);if(krs==1){fr_(x-5+gdir*5,by+8,11,7,0xe9dfc6);fr_(x-5+gdir*5,by+8,11,1,0xffffff);for(int k=0;k<2;k++)fr_(x-3+gdir*5,by+10+k*2,7,1,0x9a8f7e);return;}
 int f=krt<.35f?(int)(6*sinf(krt/.35f*3.14f)):0;fr_(x-18,by,36,17,0xe9dfc6);fr_(x-18,by,36,1,0xffffff);fr_(x,by,1,17,0xb8a888);for(int k=0;k<5;k++){fr_(x-16,by+3+k*3,13,1,k?0x9a8f7e:0x3a3230);fr_(x+3,by+3+k*3,13,1,0x9a8f7e);}fr_(x+4,by+5,7,6,0x7d7466);if(f)for(int j=0;j<17;j++)fr_(x-f+j/5,by-f+j,f*2,1,0xfffaf0);for(int e=-1;e<=1;e+=2)fr_(x+e*18-1,by+9,3,3,SKIN);
 if(krk==5)for(int k=0;k<4;k++){float a=fmodf(ot*.5f+k*.25f,1);fp(x-22-4*sinf(a*6+k),y-14-a*22,a<.5f?0xf6b050:0xc8603a);}}
/* flames at any size: u = pixels from the middle of the hearth, y = height in the room (108..166) */
static float vuurv(float u,float y,float q){float h=(164-y)/44.f,w=1-powf(fabsf(u)/21.f,2),n=fbm(u*.12f+3,y*.09f+q*3.6f);return (w*1.15f-h*1.05f+(n-.42f)*1.7f)*7.5f;}
static int logs_(float i,float y,int x,int Y,u32*c){for(int k=2;k>=0;k--){float a=i+13-(k==1?0:k*3-3),b=y-153-k*3+(k==1?4:0);if(a>=0&&a<26&&b>=0&&b<5){float z=ns(a*.9f+k*7,b*2.2f);*c=b<1?(z>.45f?0xf07a30:0xb93a1e):z>.72f?0xe5682a:b>4?0x1c0e10:dk(0x4a2622,.8f+.5f*z);return 1;}}return 0;}
/* the hearth, Z times as big; u 0 = the fire fills the picture, 1 = the room as it is */
static void vuur(float u,float scene_){float Z=expf(1.65f*(1-u)),q=floorf(ot*12)/12,px=OX[5]-cam,py=138;px+=(120-px)*u;py+=(101-py)*u;float fx=OX[5]-cam,s_=1-.80f*ss(0,1,scene_),glow=.85f+.15f*ns(ot*6,2);int up=scene_>0&&scene_<1;
 for(int y=0;y<202;y+=2)for(int x=0;x<W;x+=2){float X=px+(x-119)/Z,Y=py+(y-100)/Z,i=X-fx,a=Y<126?(126-Y)/18.f:0;int in=Y>=108&&Y<166&&a*a+powf(i/22.f,2)<1;float v=-9;u32 lc=0;int lg_=0;
  if(in||up){v=vuurv(in?i:i*.8f,up&&!in?cl(Y,96,170):Y,q);if(in&&u<.98f)lg_=logs_(i,Y,x,y,&lc);}
  for(int b=0;b<2;b++)for(int c=0;c<2;c++){int xx=x+c,yy=y+b;u8*d=fb[yy][xx];
   int sx=120+(xx-120)/s_,sy=104+(yy-116)/s_;float e=up?ss(.72f,1,scene_):1;int inS=up&&sx>=0&&sx<W&&sy>=0&&sy<202&&(B4[yy&3][xx&3]+.5f)/16>e&&(B4[yy&3][xx&3]+.5f)/16<fminf(fminf(sx,W-sx),fminf(sy,202-sy))/(4+40*scene_);
   if(inS){float lim=6.4f-9.f*scene_+4.5f*(1-yy/202.f);if(v>lim&&v>.8f)put(xx,yy,rp(LAV,7,v,xx,yy));else memcpy(d,dsnap[sy][sx],3);}
   else if(in){if(u>=.98f){int rx=X,ry=Y;memcpy(d,rsnap[(int)cl(ry,0,201)][(int)cl(rx,0,W-1)],3);}else if(lg_)put(xx,yy,lc);else put(xx,yy,v>.8f?rp(LAV,7,v,xx,yy):rp(ASH,9,.35f+(Y>150?1.2f:0)+.4f*glow,xx,yy));}
   else{float RX=px+(xx-120)/Z,RY=py+(yy-101)/Z;int rx=cl(RX,0,W-1),ry=cl(RY,0,201);u8*z=rsnap[ry][rx];if(u<.9f){float k=1+.35f*(1-u)*(glow-.7f);d[0]=fminf(255,z[0]*k+6*(1-u));d[1]=fminf(255,z[1]*k);d[2]=z[2];}else memcpy(d,z,3);}}}
 if(u<.95f)for(int i=0;i<16;i++){float a=fmodf(q*(.35f+.3f*hf(i,5))+hf(i,3),1);float X=fx-17+hf(i,1)*34+4*sinf(a*7+i),Y=158-a*52;int x=120+(X-px)*Z,y=101+(Y-py)*Z;int k=Z>3?3:Z>1.6f?2:1;rect(x,y,k,k,a<.5f?0xfccb62:0xe5682a);}}
static void home(float dt);
static void rshot(void){int a=app;app=-1;home(0);app=a;memcpy(rsnap,fb,sizeof fb);}
static void a_hoor(float dt){float len=TR_[S_HO].len,t=fminf(mt,len);int klaar=!hoor();
 if(fz!=fzt){float o=fz,sp_=dt/(fzt>fz?1.5f:1.1f);fz=fzt>fz?fminf(fz+sp_,fzt):fmaxf(fz-sp_,fzt);if(o<=0){chill();}}
 if(fz<1){play_draw(t);if(fz<=0){TCO(DAY_PLAY,2,1,0xfff2c0);TCO(DAY_PLAYSUB,18,1,0xd6a24a);}}
 if(fz>0){static float last=-9;if(fz<1)memcpy(dsnap,fb,sizeof fb);if(fz>1||fz<.06f||fabsf(ot-last)>1.2f||last>ot){rshot();last=ot;}vuur(ss(0,1,fz-1),fz<1?fz:1);}
 if(fz>=2&&fzt>=2){app=-1;greet=-1;chill();return;}
 if(!klaar&&fz<1.2f)cappanel(mt);else{rect(0,202,W,38,0x140d10);rect(0,202,W,1,0x4a2a1c);TC(fz>=.5f?(tslot()>2?"Zo stil, hier bij het vuur.":"Lekker warm hier."):"Morgen meer.",203,1,0xfff0dc);TC(fz>=.5f?"^ hoorspel   v kamer   B terug":"v vuur   A opnieuw   B terug",220,1,0xd6a24a);}
 if(!klaar&&appt<4.5f&&fz<=0){const char*z="v naar het vuur   B terug";TO(z,(W-tlen(z,1))/2,184,1,0xf6d080);}}
/* ---- the podcast ---- */
static char podname[96];static float podold=0;
static float podwhere(int i){return i>=0&&i<npod&&podold>5&&!strcmp(pod[i],podname)?podold:0;}
static void a_pod(void){int on_=bgs==P_POD,run=on_&&!bgp;for(int y=0;y<222;y++)for(int x=0;x<W;x++){float r=sqrtf((x-120)*(x-120)+(y-58)*(y-58));float v=.8f+2.8f*expf(-r/60.f)+.3f*sinf(r*.18f-ot*(run?4:.5f));put(x,y,rp(NAV,8,v,x,y));}
 for(int k=0;k<150;k++){float a=3.1416f*k/149;for(int w=0;w<6;w++)rect(120+(44-w)*cosf(a),52-(46-w)*sinf(a),2,2,w<2?0x9aa6bc:0x4a5468);}for(int s=-1;s<=1;s+=2){disc(120+s*42,62,11,19,(const u32[]){0x5a1c2a,0x8a2c3c,0xc8505a,0xf09a90},4,1.6f,1.4f);disc(120+s*33,62,6,16,(const u32[]){0x1c2030,0x2a3044,0x3c4458,0x4a5468},4,1.4f,1);}
 for(int k=0;k<15;k++){int h=run?4+20*fabsf(sinf(ot*(3+hf(k,1)*4)+k))*hf(k,(int)(ot*8)):2;rect(92+k*4,62-h/2,2,h,0x7fe0c0);}
 if(npod){for(int k=0;k<3&&k<npod;k++){int q=npod<4?k:(podsel+k-1+npod)%npod,on=q==podsel,cur_=on&&psl<npod;char b[30];int n=0;for(const char*s=pod[q];*s&&n<28;s++)b[n++]=*s;b[n]=0;while(n&&tlen(b,1)>206)b[--n]=0;if(on)rect(8,91+k*18,224,18,cur_?0x3a6088:0x22344e);if(on_&&q==podon){rect(13,96+k*18,3,8,run?0x7fe0c0:0xf6d080);}T(b,20,89+k*18,1,cur_?0xfff0dc:on?0xc8d4e0:0x7f9ab0);}
  rect(20,150,200,4,0x274064);if(podon==podsel&&podlen>0)rect(20,150,200*cl(pgt/podlen,0,1),4,0xe08a96);char t[40];if(on_&&podon==podsel&&podlen>0)sprintf(t,"%d:%02d van %d:%02d",(int)pgt/60,(int)pgt%60,(int)podlen/60,(int)podlen%60);else if(podwhere(podsel)>0)sprintf(t,"verder vanaf %d:%02d",(int)podold/60,(int)podold%60);else sprintf(t,ONL_?"%d van internet":"%d op je kaart",npod);TC(t,154,1,0xd6a24a);}
 else{TC("Nog geen podcasts.",96,1,0xfff0dc);TC(ONL_?"Ik haal ze op van internet.":"Zet ze met error.sync op de kaart",116,1,0x9fc4d8);TC(ONL_?"":"(map Music/Podcasts).",133,1,0x9fc4d8);}
 for(int i=0;i<2;i++){int y=176+i*22,on=psl==npod+i;if(on)rect(8,y-1,224,20,0x3a6088);T(i?"muziek erbij":"podcast",14,y-2,1,on?0xfff0dc:0x9fb4c8);slbar(100,y+6,124,i?vpm:vpo,on);}
 plate(4,4);hint(psl>=npod?"< > zachter en harder   B terug":run&&podon==podsel?"A pauze   < > 15 sec   B speelt door":"^ v kies   A speel   B terug");}
/* ---- the morning song: goes round until you switch it off ---- */
#ifdef ONLINE
static void lsongcap(void);
#endif
static void a_lied(void){float t=lsong?6+fmodf(bgt,SOLEN-9):fminf(bgt,SOLEN-.1f);song_draw(t);if(bgp)for(int y=0;y<202;y++)for(int x=0;x<W;x++){u8*q=fb[y][x];q[0]*=.45f;q[1]*=.45f;q[2]*=.55f;}panel(t,SOLEN);
#ifdef ONLINE
 if(lsong)lsongcap();
#endif
 if(bgp){TCO("uitgezet",84,2,0xf6d080);}
 if(dkey<2.2f&&dkey<appt-.05f&&!bgp){rect(18,138,204,46,0x140d10);rect(18,138,204,1,0x5a3a48);for(int i=0;i<2;i++){T(i?"^v muziek":"<> zang",26,139+i*21,1,0xfff0dc);slbar(110,148+i*21,104,i?vsm:vso,1);}}

#ifdef ONLINE
 if(appt>4.2f&&appt<9&&!bgp){const char*z="X zing zelf voor morgen";TO(z,(W-tlen(z,1))/2,182,1,0xf6d080);}
#endif
 if(!(dkey<2.2f&&dkey<appt-.05f&&!bgp)&&(appt<4.2f||bgp)){const char*z=bgp?"A aan   B terug":"A uit   <> zang   ^v muziek";TO(z,(W-tlen(z,1))/2,182,1,0xf6d080);}}
/* words in rows, as many cards of two as needed; f 0..1 = how far */
static void flowt(const char*s,float f,u32 col){static char r[10][64];int n=0,l=0,L[10],tot=strlen(s),c0=0;const char*p=s;r[0][0]=0;
 while(*p&&n<10){const char*e=p;while(*e&&*e!=' ')e++;int k=e-p;char t[64];if(l+k+2>62)k=62-l-2;memcpy(t,r[n],l);if(l)t[l]=' ';memcpy(t+l+(l>0),p,k);t[l+(l>0)+k]=0;if(l&&tlen(t,1)>226){L[n]=c0+l;c0=L[n];if(++n>9)break;l=0;r[n][0]=0;continue;}l+=(l>0)+k;memcpy(r[n],t,l+1);p=e;while(*p==' ')p++;}
 if(n<10){L[n]=tot;n++;}int k=0;while(k+2<n&&f*tot>L[k+1])k+=2;rect(0,202,W,34,0x140d10);rect(0,202,W,1,0x4a2a1c);int one=k+1>=n;TC(r[k],one?210:202,1,col);if(!one)TC(r[k+1],219,1,col);}
