/* licht.h - every lamp and the fire: she walks round and does it herself. rw_ (app.c): 0 the fire, 1 the lamps, 2 the little lights, 3 the candle, 4 the curtains (1 = closed).
 * tw_ is how it has to be; where that is another than rw_ she goes there, the nearest first, and the fire last when all goes out. Who wants it: he does (Opties, Licht en vuur), or she does:
 * late in the evening, or at an hour that he made it dark before. Putting it on again soon after she did teaches her not to. Kept for six hours (state.h), after that she has lit it all again. */
static float tw_[5]={1,1,1,1,0},lic[5]={1,1,1,1,0};static signed char lu[24];static long lit_=0;static int lzelf=0,lwas=0;static long lzt=-9999;static float dnk=0;
static long nu_(void){return clockday*1440L+(long)nowm;}
static int donker(void){return rw_[0]<=0&&rw_[1]<=0&&rw_[2]<=0&&rw_[3]<=0;}
static void licht_stap(void){static float o=-1;float d=o<0||ot<o||ot-o>.2f?1:(ot-o)*.9f;o=ot;float w=donker()?1:0;dnk+=cl(w-dnk,-d,d);dke=dnk*(1-.72f*dayl_());if(dke<.004f)dke=0;ngx=gx+(gdir<0?-9:9);ngy=gy-24;}
/* when he comes in: as it was, or lit again */
static void licht_kom(void){static const float V[5]={1,1,1,1,0};long g=nu_()-lit_;int blijft=lit_>0&&g>=0&&g<360;for(int i=0;i<5;i++)rw_[i]=rn_[i]=tw_[i]=blijft?lic[i]:V[i];dnk=donker();lk_i=-1;lzelf=0;lwas=donker();}
static void leer_licht(int uit){int h=uur_();if(uit){int v=lu[h]+3;lu[h]=v>9?9:v;for(int e=-1;e<2;e+=2){int q=(h+e+24)%24;if(lu[q]<9)lu[q]++;}}else if(nu_()-lzt<6){int v=lu[h]-5;lu[h]=v<-9?-9:v;lzt=-9999;}}
/* he chooses in the menu: row 0 is everything */
static void lichtkies(int r,int d){static const float VU[4]={0,.4f,1,1.6f};float o[4];int was=1,nu=1;for(int i=0;i<4;i++){o[i]=tw_[i];if(o[i]>0)was=0;}
 if(r==0){int aan=was;for(int i=0;i<4;i++)tw_[i]=aan;}else if(r==1){int k=0;for(int i=0;i<4;i++)if(tw_[0]>=VU[i]-.05f)k=i;tw_[0]=VU[(k+d+4)%4];}else tw_[r-1]=tw_[r-1]>.5f?0:1;
 for(int i=0;i<4;i++)if(tw_[i]>0)nu=0;if(nu&&!was)leer_licht(1);else for(int i=0;i<4;i++)if(tw_[i]>o[i]){leer_licht(0);break;}lzelf=0;}
static void mrowd(int i,int y,int x,int w,const char*l,const char*v,int more);
static void lichtmenu(void){static const char*R_[6]={"Alles","Haardvuur","Lampen","Kleine lichtjes","Kaars","Gordijnen"};int uit=1;for(int i=0;i<4;i++)if(tw_[i]>0)uit=0;
 for(int i=0;i<6;i++){const char*v=i==0?uit?"uit":"aan":i==1?tw_[0]<=0?"uit":tw_[0]<.7f?"klein":tw_[0]<1.3f?"gewoon":"hoog":i==5?tw_[4]>.5f?"dicht":"open":tw_[i-1]>0?"aan":"uit";mrowd(i,39+i*22,14,212,R_[i],v,0);}rect(14,173,212,1,0x3a2430);
 int k=0;for(int i=0;i<5;i++)k+=fabsf(tw_[i]-rw_[i])>.02f;TC(k?"Glovia loopt er zo naartoe":msel==0?"alle lampen, de kaars en het vuur":"ze doet het zelf",180,1,k?0xf6c050:0xb89a88);}
static float lichtplek(int i){return i==0?OX[5]-26:i==1?OX[7]+16:i==2?OX[6]+34:i==3?OX[2]+26:OX[1]+30;}
static void licht_home(float dt){static float los=0,rust=0;int vast=held[K_L]||held[K_R]||held[K_U]||held[K_D];los=vast||menu||hi>=0||act>=0||krs||iris<1||hvt>=0||gop>=0?0:los+dt;rust=los>0&&cst==C_REST?rust+dt:0;if(vast)lk_i=-1;
 if(los<.7f||stay_||groove_||klq>=0)return;
 int open=0;for(int i=0;i<5;i++)open|=fabsf(tw_[i]-rw_[i])>.02f;
 if(!open){lk_i=-1;int h=uur_(),nacht=tslot()==4&&lu[h]>=0;
  if(!lzelf&&!lcall&&rust>(lu[h]>=3?25:70)&&(lu[h]>=3||nacht)&&!donker()&&vuur_()<=0&&fst!=F_OUD){lzelf=1;lzt=nu_();for(int i=1;i<4;i++)tw_[i]=0;tw_[0]=lu[h]>=3?0:fminf(rw_[0],.4f);if(!ONL_){istop();zegk=59;istart(I_ZEG);}}
  return;}
 if(idl==I_ZEG)return;
 if(lk_i<0||fabsf(tw_[lk_i]-rw_[lk_i])<=.02f){float b=1e9f;int alles=tw_[0]<=0&&tw_[1]<=0&&tw_[2]<=0&&tw_[3]<=0;lk_i=-1;for(int i=0;i<5;i++){if(fabsf(tw_[i]-rw_[i])<=.02f)continue;float d=fabsf(lichtplek(i)-gx)+(i==0&&alles?2000:0)-(i==0&&donker()?2000:0);if(d<b){b=d;lk_i=i;}}if(idl!=I_LICHT||idt>1.5f)istop();if(idl!=I_LICHT){mkx=lichtplek(lk_i);mky=186;mvx=mvy=0;}return;}
 if(cst!=C_REST||fabsf(gx-mkx)>=14)return;if(fabsf(mkx-lichtplek(lk_i))>3){mkx=lichtplek(lk_i);return;}
 if(idl!=I_LICHT){istop();ictx=near_();istart(I_LICHT);return;}
 if(idt>.8f){float o=rw_[lk_i];rw_[lk_i]=tw_[lk_i];lit_=nu_();for(int i=0;i<5;i++)lic[i]=rw_[i];play(tw_[lk_i]>o?S_OPEN:S_BACK);int nog=0;for(int i=0;i<5;i++)nog|=fabsf(tw_[i]-rw_[i])>.02f;int d=donker();
  if(!nog&&!ONL_&&idt<9){int z=d&&!lwas?60:!d&&lwas&&rw_[1]>0?61:lk_i==0&&o<=0&&rw_[0]>0?62:0;if(z){istop();zegk=z;istart(I_ZEG);}}if(!nog){lwas=d;if(lzelf==1){lzelf=2;}}}}
static void lichtprops(int x,int y,float t){int aan=tw_[lk_i<0?0:lk_i]>rw_[lk_i<0?0:lk_i]||(t>.8f&&rw_[lk_i<0?0:lk_i]>.05f),d=gx>OX[5]?-1:1;
 if(lk_i==1||lk_i==2){int Y=y-62+(t>.4f&&t<.8f?3:0);for(int k=lk_i==1?60:24;k<Y;k++)fp(x-6,k,0xb89a70);fr_(x-8,Y,5,4,0xd6a24a);}
 if(lk_i==0)for(int k=0;k<9;k++){float a=fmodf(t*1.1f+k*.11f,1);if(t<.5f)continue;int X=x+d*(20+hf(k,2)*14)+3*sinf(a*7+k),Y=y-14-a*34;if(aan)fr_(X,Y,2,2,a<.5f?0xfccb62:0xe5682a);else fr_(X,Y,a<.5f?2:3,2,a<.5f?0xa8a09c:0x6a6468);}
 if(lk_i==3&&t>.6f&&t<1.3f){int k0=x-12-(int)((t-.6f)*26);for(int k=0;k<5;k++)fr_(k0+k*3,y-40+(k&1),2,1,aan?0xf6d080:0xd8e4ec);}
 if(t>.8f&&t<1.6f){int Y=y-58;for(int k=0;k<6;k++){float a=k*1.047f,r=5+(t-.8f)*16;fr_(x+r*cosf(a),Y+r*.7f*sinf(a),2,2,aan?0xf6d080:0x7a86a8);}}}
/* the jar with a small light that she carries through the dark */
static void nachtlicht(int x,int y){if(dke<.25f)return;int X=x+(gdir<0?-12:9),Y=y-29+(int)(1.5f*sinf(ot*2.2f));fr_(X,Y,6,8,0x5a6a72);fr_(X+1,Y+1,4,6,0xffe9a0);fr_(X+2,Y+2,2,3,0xffffff);fr_(X,Y-2,6,2,0xb07a3a);}
