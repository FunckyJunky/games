/* slaap.h - the night in the hut, for the real Glovia (his wish, 28 December 2026): Clover jumps on the foot of her blanket, she turns over, mumbles, and there is a small cloud with what she dreams.
 * Woken up she sits there and rubs her eyes. The page asks for it (public/error.online/app.js); on the FunKey nothing of this ever happens by itself. The state is in cosy.h, before the drawing */
static void wolkje(int cx,int cy,float a,int w,float t){static const signed char B_[7][3]={{0,0,13},{-12,3,9},{12,3,9},{-5,-6,10},{7,-6,9},{-18,6,5},{18,6,5}};
 for(int o=1;o>=0;o--)for(int k=0;k<7;k++){float r=(B_[k][2]+.6f*sinf(t*1.3f+k))*a+o;int X=cx+B_[k][0]*a,Y=cy+B_[k][1]*a;for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r)fr_(X+i,Y+j,1,1,o?0x3a3558:j>r*.35f?0xbcc4e4:0xe6eafa);}
 if(a<.98f)return;int s=3*sinf(t*1.1f);const u32 K_=0x2c2848;
 switch(w){
 case 0:fr_(cx-7,cy-5+s/2,15,2,0x4f6f9a);fr_(cx-9+((int)(t*20)&1),cy-7+s/2,5,1,K_);fr_(cx+5-((int)(t*20)&1),cy-7+s/2,5,1,K_);for(int j=0;j<6;j++)fr_(cx-5+j/2,cy-3+j+s/2,11-j/2*2,1,j<2?0x86b8e0:0xfff0dc);fr_(cx-1,cy-1+s/2,2,2,0xf6b050);break; /* her drone */
 case 1:for(int k=0;k<6;k++){int f=(int)(2.5f*sinf(t*5));fr_(cx-1-k,cy-(k<3?k:6-k)*f/3+s,1,2,0xffffff);fr_(cx+1+k,cy-(k<3?k:6-k)*f/3+s,1,2,0xffffff);}fr_(cx-1,cy+s,3,2,0xc8ccd8);fr_(cx+2,cy+1+s,2,1,0xf0a030);break; /* a gull */
 case 2:for(int j=0;j<5;j++)fr_(cx-8+j,cy+2+j+s/3,17-2*j,1,0xb0563c);fr_(cx,cy-9+s/3,1,11,0x6e3420);for(int j=0;j<8;j++)fr_(cx+2,cy-8+j+s/3,1+j,1,0xfff6e0);for(int k=-10;k<11;k++)fr_(cx+k,cy+7+((int)(k*.5f+t*2)&1),1,1,0x4f78b8);break; /* a little boat */
 case 3:for(int j=-6;j<=6;j++)for(int i=-6;i<=6;i++)if(i*i+j*j<=38&&(i-3)*(i-3)+(j+1)*(j+1)>26)fr_(cx+i-2,cy+j,1,1,0xf6d080);for(int k=0;k<3;k++)if(sinf(t*2+k*2)>-.3f)fr_(cx+4+k*3,cy-6+k*5,2,2,0xf0a030);break; /* moon and stars */
 case 4:for(int k=0;k<11;k++){float q=fmodf(t*.35f+k*.137f,1);fr_(cx-13+((k*7)%27)+2*sinf(t+k),cy-9+q*18,1+(k&1),1+(k&1),0x6a86c8);}fr_(cx-6,cy+6,13,2,0xffffff);break; /* it snows */
 case 5:fr_(cx-3,cy-9+s/3,7,6,0xf2bd98);fr_(cx-4,cy-10+s/3,9,3,0x6e3420);for(int j=0;j<9;j++)fr_(cx-4-j/4,cy-3+j+s/3,9+j/4*2,1,j%4==3?0xd8b040:0xf6cc50);fr_(cx-3,cy+6+s/3,3,3,K_);fr_(cx+2,cy+6+s/3,3,3,K_);break; /* somebody in a yellow raincoat */
 default:{int f=(int)(t*6)&1;for(int j=0;j<7;j++)fr_(cx-6+(j==0),cy-2+j+s,12-2*(j==0),1,j>4?0xfff0dc:0xe08a3c);fr_(cx+4,cy-6+s,6,6,0xe08a3c);fr_(cx+4,cy-8+s,2,2,0xb0602a);fr_(cx+8,cy-8+s,2,2,0xb0602a);fr_(cx+8,cy-4+s,1,1,K_);for(int k=0;k<6;k++)fr_(cx-4+k/2,cy-4-k+(f?0:k)+s,5-k/2,1,0xffffff);}break;}} /* Clover with wings */
static void droom(int hx,int hy){if(droomt_<=0)return;float in=cl((droomn_-droomt_)/1.6f,0,1),uit=cl(droomt_/1.2f,0,1),a=fminf(in,uit),t=droomn_-droomt_;for(int k=0;k<3;k++){if(t<k*.35f)continue;int r=1+k,b=sinf(t*2+k)*1.2f;for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r+1)fr_(hx+k*5+i,hy-k*7+j+b,1,1,0xe6eafa);}if(t>1.0f)wolkje(hx+24,hy-32,cl((t-1.0f)/.6f,0,1)*a,droomw_,ot);}
/* she imagines that he sleeps next to her, and knows that she does: a figure of little lights with a blanket of its own, head to head with her, soft and flickering. It turns when he turns in his real bed, and
 * when he is really there it comes apart and drifts away. beeldn_: where it goes, 0 or 1; beeld_: how much of it there is now */
static int vk_=0;static float vk2_=0;static void stip(int x,int y,float a,u32 c){if(x<0||x>=W||y<0||y>=202||a<=0)return;u8*p=fb[y][x];float b[3]={(c>>16)&255,(c>>8)&255,c&255};for(int k=0;k<3;k++)p[k]=p[k]+(b[k]-p[k])*fminf(1,a);}
static void verbeeld(int x,int y){if(beeld_<=0)return;vk2_+=(vk_-vk2_)*.06f;float weg=beeldn_>0?0:1-beeld_,br=.9f*sinf(ot*1.15f);int n=0;
 #define VP(X_,Y_,A_,C_) do{int q_=n++;float f_=.72f+.28f*sinf(ot*(1.3f+hf(q_,5)*2.2f)+q_*1.7f),z_=hf(q_,7);if(z_<beeld_*1.05f||weg>0)stip((int)((X_)+weg*14*(hf(q_,3)-.5f)),(int)((Y_)-weg*(6+22*hf(q_,4))),(A_)*f_*beeld_,C_);}while(0)
 for(int j=-7;j<=7;j++)for(int i=-7;i<=7;i++){int r=i*i+j*j;if(r>50)continue;int rand_=r>36,haar=(i>2||j<-4);if(!rand_&&((i+j)&1))continue;VP(x+i,y-7+j,rand_?.9f:.5f,haar?0xe0b070:0xfff0d0);}
 for(int k=0;k<3;k++){VP(x-3+k,y-8,1.0f,0x8a6a50);VP(x-3+k,y-4+(k==1),.6f,0xc88a70);}
 for(int i=0;i<54;i++){float u=i/53.f,h=10+br*(1-u)+vk2_*6.5f*expf(-powf((u-.47f)/.15f,2))+(1-vk2_)*2*expf(-powf((u-.3f)/.2f,2))+3*expf(-powf((u-.93f)/.05f,2));if(i<2)h-=2-i;if(i>50)h-=(i-50)*2.2f;int X=x-7-i,t=(int)(y-h);for(int Y=t;Y<=y+2;Y++){int rand_=Y==t||Y==y+2||i==0||i==53;if(!rand_&&((X+Y)&1))continue;VP(X,Y,rand_?.85f:.4f,rand_?0xffe9a8:((i/6+(Y-t)/5)&1)?0xf6cc50:0xffe9a8);}}
 for(int k=0;k<4;k++){float q=fmodf(ot*.16f+k*.25f,1);VP(x-10-k*13+3*sinf(ot+k),y-14-q*20,.7f*(1-q),0xfff0c0);}
 #undef VP
}
EXP(verbeeldt) void verbeeldt(int on){beeldn_=on?1:0;if(on)vk_=0;}
EXP(meedraai) void meedraai(void){vk_=!vk_;}
/* Clover at the foot of the blanket */
static void kat_voet(float dt){kt+=dt;float vx=gx+31,wx_=gx+66;int ligt=cst==C_REST&&idl==I_COZY&&cozk==4&&idt>1.2f;bal=0;
 if(voet_==1){kop=0;if(ky<176)ky=fminf(182,ky+dt*60);float d=wx_-kx;if(fabsf(d)>3){kst=KS_LOOP;kdir=d>0?1:-1;kph+=dt*52*.16f;kx+=cl(d,-52*dt,52*dt);ky+=cl(gy+2-ky,-20*dt,20*dt);kty=ky;}else{kst=KS_ZIT;kdir=-1;kdu=9;if(ligt&&kt>.6f){voet_=2;kjt=0;kjx=kx;}}if(fabsf(d)>3)kt=0;}
 else if(voet_==2){kjt+=dt/.5f;float a=fminf(1,kjt);kst=KS_LOER;kdu=9;kt=0;kdir=-1;kx=kjx+(vx-kjx)*a;ky=gy+2;voeth=13*a+30*a*(1-a);if(a>=1){voet_=3;voeth=13;kst=KS_SLAAP;kt=0;ksnd(1);}}
 else{kst=KS_SLAAP;kx=vx;ky=gy+2;kdir=-1;voeth=13;kmoe=.9f;if(!ligt){voet_=0;voeth=0;kx=gx+58;kstil(KS_ZIT,4);}}}
EXP(voet) int voet(int on){if(!on){if(voet_==3){kx=gx+58;ky=184;}voet_=0;voeth=0;kstil(on<0?KS_WAS:KS_ZIT,3);return 0;}if(vuur_()>.3f)return 0;voet_=1;kt=0;return 1;}
EXP(voetis) int voetis(void){return voet_;}
/* all the lights out, one after the other: she walks past them (licht.h). The fire stays */
EXP(doof) void doof(void){for(int i=1;i<4;i++)tw_[i]=0;}
EXP(draai) void draai(void){kant_=!kant_;draait_=1.5f;}
EXP(droomt) void droomt(int w,float sec){droomw_=((w%7)+7)%7;droomt_=droomn_=sec;}
EXP(mompel) void mompel(float sec){momt_=sec;}
/* woken: she sits up in her blanket and rubs her eyes */
EXP(wek) int wek(float sec){droomt_=momt_=draait_=0;kant_=0;if(idl!=I_COZY||cozk!=4||cst!=C_REST)return 0;cozk=cozl=3;idt=1;wakt_=sec;return 1;}
