/* leven2.h - what leven.h decides, drawn: the corners that grow and the things of the season go into the painted room itself (tooi, once when he comes in), so the light falls on them;
 * what moves is drawn over it every frame (sfeer): fireworks, falling leaves, dust and webs, confetti, sparkles. x is the place in the room (0..886). */
static void pbox(int x,int y,int w,int h,u32 c){for(int j=0;j<h;j++)for(int i=0;i<w;i++)pr(x+i,y+j,dk(c,(j==0?1.25f:j==h-1?.62f:1)*(i==0?1.1f:i==w-1?.72f:1)));}
static void pster(int x,int y,int r,u32 c){for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++){int a=abs(i),b=abs(j);if(a+b<=r&&(a*3<=r||b*3<=r||a+b<=r*2/3))pr(x+i,y+j,dk(c,1.1f-.05f*(i+j)));}}
static void phart(int x,int y,u32 c){static const u8 HB[7]={0x36,0x7f,0x7f,0x7f,0x3e,0x1c,0x08};for(int j=0;j<7;j++)for(int i=0;i<7;i++)if(HB[j]>>i&1)pr(x+i,y+j,dk(c,1.15f-.05f*(i+j)));}
static void pei(int x,int y,u32 c,u32 b){for(int j=0;j<9;j++){static const u8 E[9]={1,2,3,3,4,4,4,3,2};for(int i=-E[j];i<=E[j];i++)pr(x+i,y-9+j,dk(j==4||j==6?b:c,1.1f-.07f*i-.02f*j));}}
static void pblad(int x,int y,int k){static const u32 C[5]={0xd8742c,0xb8442c,0xe0a83c,0x9a5a2c,0xc8582c};u32 c=C[h2(k,3)%5];int f=h2(k,5)&1;for(int i=0;i<4;i++){pr(x+i,y-(f?i/2:(3-i)/2),c);if(i==1||i==2)pr(x+i,y+1-(f?i/2:(3-i)/2),dk(c,.75f));}}
static void pboek(int x,int y,int w,int n,int s){static const u32 C[6]={0xb0525a,0x5f8088,0xd6a24a,0x6d3a52,0x7a8f5a,0x3f5f86};for(int k=0;k<n;k++){int o=h2(k,s)%3;u32 c=C[h2(k,s+4)%6];pbox(x+o,y-3-k*3,w-o,3,c);bx(x+o+w-o-2,y-2-k*3,1,1,0xf0e0b8);}}
static void ptulp(int x,int y,int h,u32 c){ln(x,y-h,x,y,1,0x5f8a48);ln(x,y-2,x-2,y-h/2,1,0x4f7a40);bx(x-1,y-h-3,3,4,c);pr(x-1,y-h-4,c);pr(x+1,y-h-4,c);pr(x-1,y-h-2,dk(c,1.3f));}
/* a paper chain along the ceiling, from post to post */
static void slinger(const u32*C,int n,int kind){for(int x=12;x<RW-6;x++){float u=fmodf(x-12,51)/51;int y=13+(int)(13*4*u*(1-u));if(x>298&&x<362&&kind!=1)y-=0;pr(x,y,0xe8dcc0);int k=(x-12)/9,o=(x-12)%9;if(kind==1){if(o==4)phart(x-3,y+1,C[k%n]);}else if(o<8){int d=o<4?o:7-o;for(int j=1;j<=2+d*2;j++)pr(x,y+j,dk(C[k%n],1.12f-.04f*j-(o>4?.12f:0)));}}}
/* ---- the corners that fill up */
static void groei_teken(void){
 if(gr[0]){pbox(68,169,17,4,0xe0d4b8);for(int k=0;k<6;k++){int o=h2(k,7)%3;bx(67+o,167-k*2,16,2,dk(k&1?0xd8ccb0:0xf0e8d2,.95f));bx(69+o,168-k*2,9,1,0x9a8f7e);}}
 if(gr[0]>1){bx(72,149,8,7,0xe8e0d0);bx(80,151,2,3,0xd8ccb8);bx(72,149,8,2,0xffffff);bx(73,152,5,1,0x5f86a4);}
 if(gr[1])for(int k=0;k<4;k++){static const u8 L_[4]={26,38,31,20};int x=147+k*13;for(int y=11;y<11+L_[k];y++)pr(x,y,0x8a7a68);pster(x,14+L_[k],4,k&1?0xf6d080:0xfff0c0);}
 if(gr[1]>1){for(int y=11;y<34;y++)pr(208,y,0x8a7a68);for(int j=-9;j<=9;j++)for(int i=-9;i<=9;i++)if(i*i+j*j<82&&(i-5)*(i-5)+(j+2)*(j+2)>58)pr(208+i,43+j,dk(0xf6d890,1.05f+.02f*(i-j)));}
 if(gr[2]){wbox(152,157,27,16,0xa8743c,5);for(int k=0;k<5;k++){int x=154+k*5;bx(x,151+(k&1)*2,4,7,k%2?0xefe4c8:0xe8b0b0);bx(x,151+(k&1)*2,4,1,0xffffff);}bx(161,162,8,5,0xf0e0b8);bx(163,164,4,1,0x7a6a80);}
 if(gr[2]>1){bx(186,109,13,9,0xf6eeda);bx(187,110,11,4,0x5f86a4);bx(190,107,2,2,0xe04a4a);bx(194,120,13,9,0xf6eeda);bx(195,121,11,7,0xd8a24c);ball(200,124,2,2,0xfff0b4);bx(200,118,2,2,0x5fa0c8);}
 if(gr[3])for(int k=0;k<3;k++){int x=207+k*7;pbox(x,153,6,5,(const u32[]){0x5f86a4,0xd6a24a,0xb0525a}[k]);bx(x+1,155,4,1,0xf0e8d2);}
 if(gr[3]>1){wbox(230,152,11,21,0x4a3024,3);ball(235.5f,157,3,3,0x2a2020);ball(235.5f,166,4,4,0x2a2020);ball(235.5f,166,1.5f,1.5f,0x8a93a6);}
 if(gr[4]){for(int i=0;i<2;i++)bx(262+i*13,142,2,33,dk(0xb07a48,i?.8f:1.1f));bx(262,143,15,3,0xc89058);bx(262,149,15,2,0xa86e40);pbox(260,159,19,4,0xc8505a);bx(260,163,2,12,0x9a6240);bx(277,163,2,12,0x7a4a30);}
 if(gr[4]>1){wbox(282,159,17,15,0x9a6240,8);for(int k=0;k<6;k++)bx(283+k*2+k/2,153+(k*5)%3,2,8,(const u32[]){0x3f5f86,0xd6a24a,0xb0525a,0x7a8f5a,0x6d3a52,0xe8d3a8}[k]);bx(283,164,15,1,0x6a4230);}
 if(gr[5])for(int j=0;j<9;j++)for(int i=0;i<21;i++)if(!((j==0||j==8)&&(i<2||i>18)))pr(296+i,168+j,dk((i+j)%7==0?0xf6d080:0x7a5a8a,1.18f-.05f*j));
 if(gr[5]>1){bx(355,60,8,2,0x3a3a42);ln(356,60,359,56,1,0x3a3a42);ln(362,60,359,56,1,0x3a3a42);emis=1;bx(356,62,6,9,0xf6b450);bx(358,64,2,6,0xfff2c0);emis=0;bx(355,62,1,9,0x3a3a42);bx(362,62,1,9,0x3a3a42);bx(354,71,10,3,0x3a3a42);}
 if(gr[6])for(int j=0;j<14;j++)for(int i=0;i<15;i++)if(!((j==0||j==13)&&(i==0||i==14)))pr(393+i,140+j,dk((i+20-j)%6<2?0xf0e2c0:0x4f6f9a,1.12f-.02f*i-.015f*j));
 if(gr[6]>1){for(int j=0;j<13;j++){int w=12-(j<3?3-j:j>10?j-10:0);for(int i=-w;i<=w;i++)pr(424+i,165+j,dk((i+20)%8==0?0xb8743a:0xd8984c,1.2f-.05f*j-.012f*i));}bx(423,164,3,2,0x8a4a28);}
 if(gr[7])pboek(475,173,17,6,31);
 if(gr[7]>1){pbox(486,130,6,8,0x5f86a4);for(int k=0;k<4;k++)ln(487+k,130,485+k*3,122+(k&1)*2,1,(const u32[]){0xe0a040,0xc8505a,0x7a8f5a,0xf0e0b8}[k]);}
 if(gr[8]){for(int y=88;y<96;y++)pr(497,y,(y&1)?0xd6a24a:0x9a6a2c);ball(497,101,5,5,0xd6a24a);ball(497,101,3.4f,3.4f,0xfff6e0);bx(497,99,1,3,0x3a241c);bx(497,101,2,1,0x3a241c);}
 if(gr[8]>1){wbox(488,63,17,19,0x8a5a38,4);bx(490,65,13,15,0xd8c49a);ball(496.5f,70,2.6f,2.8f,0x8a6a48);for(int j=0;j<7;j++)bx(496-2-j/3,73+j,4+j/3*2,1,0x6a4a34);bx(490,65,13,1,0xf0e0b8);}
 if(gr[9])pboek(548,64,20,3,12);
 if(gr[9]>1){for(int j=0;j<4;j++)bx(576+j,60+j,20-j*2,1,0x5f86a4);bx(585,44,1,16,0x3a241c);for(int j=0;j<12;j++)bx(586,46+j,j*.7f+1,1,0xf6ecd0);for(int j=0;j<9;j++)bx(584-j*.5f,49+j,j*.5f+1,1,0xe0d0a8);}
 if(gr[10])for(int j=0;j<9;j++)for(int i=0;i<9;i++){static const u32 C[6]={0xc8404a,0x5f8fc0,0xf0c050,0x6aa87a,0xf0e6d8,0xe8843a};pr(609+i,123+j,i%3==2||j%3==2?0x1a1418:dk(C[h2(i/3,j/3+2)%6],1.15f-.02f*(i+j)));}
 if(gr[10]>1){bx(622,119,7,6,0xf0c050);bx(620,120,2,3,0xd6a24a);bx(629,120,2,3,0xd6a24a);bx(624,125,3,4,0xd6a24a);bx(622,129,7,3,0x8a5a2c);bx(623,120,1,4,0xfff2c0);}
 if(gr[11])for(int k=0;k<3;k++){int x=671+k*9;bx(x,91,2,2,0x8a93a6);ball(x+1,95,2,2,k==1?0xb0b8c4:0xd6a24a);bx(x,96,1,8,k==1?0xb0b8c4:0xd6a24a);bx(x+1,101,2,1,k==1?0xb0b8c4:0xd6a24a);bx(x+1,103,2,1,k==1?0xb0b8c4:0xd6a24a);}
 if(gr[11]>1){ball(697,99,4.5f,4.5f,0x5fa06a);ball(692,96,3.4f,3,0x6fb07a);pr(690,95,0x1a1418);bx(695,92,2,3,0xf0c050);bx(699,93,2,3,0xf0c050);ln(701,101,706,97,2,0x5fa06a);bx(695,100,4,4,0xe8dca0);}
 if(gr[12]){for(int j=0;j<13;j++){int w=7-j/5;bx(774-w,161+j,w*2+1,1,dk(0x5f9fc8,1.15f-.05f*j));}bx(767,161,15,2,0xf0f0f0);for(int k=0;k<4;k++)ball(769+k*3.4f,159-(k&1)*2,2.4f,2,(const u32[]){0xf0b0a0,0xfff0dc,0xe8a07a,0xf6d8c0}[k]);}
 if(gr[12]>1)for(int k=0;k<3;k++){int x=794+k*9,l=8+(k*7)%6;for(int y=91;y<91+l;y++)pr(x,y,0xb89a70);ball(x,94+l,3,3,k==1?0xfff0dc:0xf0b0a0);for(int i=-2;i<=2;i+=2)pr(x+i,95+l,0xc88a7a);}
 if(gr[13]){pbox(840,157,21,4,0xb0525a);ln(842,161,840,175,2,0x8a5a38);ln(857,161,859,175,2,0x6a4230);bx(843,168,15,2,0x6a4230);}
 if(gr[13]>1)for(int j=0;j<3;j++)for(int i=0;i<4;i++){int x=829+i*6,y=90+j*5;pbox(x,y,5,4,0x8a93a6);pr(x+2,y+1,0x4a5060);}
 if(gr[14]){ln(722,78,742,74,1,0xd0303a);ln(742,74,757,92,1,0xd0303a);ln(757,92,728,110,1,0xd0303a);ln(728,110,722,78,1,0xd0303a);}
 if(gr[14]>1){for(int x=712;x<772;x++)pr(x,126+(int)(5*4*(x-712)/60.f*(772-x)/60.f),0xd8c8a8);for(int k=0;k<4;k++){int x=717+k*14,y=128+(k==1||k==2?3:1);bx(x,y,9,9,0xf6eeda);bx(x+1,y+1,7,5,(const u32[]){0x5f86a4,0xd98d3c,0x6f8f50,0x8a6ab8}[k]);bx(x+4,y-2,1,3,0xc89058);}}
 if(gr[15]&1){emis=5;for(int x=20;x<RW;x+=11){int y=27+5*sinf(fmodf(x+40,102)/102.f*3.1416f);if(x>294&&x<366)continue;bx(x,y,2,2,(const u32[]){0xffd48a,0xfff0c0,0xffb870}[(x/11)%3]);}emis=0;}
 if(gr[15]&2){bx(82,107,10,7,0xc8705a);bx(81,106,12,2,0xe08a6a);for(int k=0;k<4;k++){ln(87,106,82+k*3,97+(k&1)*3,1,0x5f8a48);ball(82+k*3,96+(k&1)*3,2,2,k&1?0xfff0dc:0xf0a0b8);}}}
/* ---- seasons and feasts */
static void seizoen_teken(void){static const u32 CN[5]={0xf0c050,0xe05a6a,0x5fa8d0,0xf0e6d8,0x9a7ad0},CO[3]={0xf08a2c,0xffa840,0xf6e6c8},CH[3]={0xe05a6a,0xf09ab0,0xf6d8d8},CP_[4]={0xf6e08a,0xa8d8a0,0xf0b0c8,0xa8c8e8};
 if(szn==0)for(int k=0;k<3;k++){int x=304+k*20;u32 c=k==1?0x5f8088:k?0xd6a24a:0xb0525a;bx(x,81,7,3,0xf0ece0);for(int j=3;j<12;j++)bx(x+1,81+j,6,1,dk(j%4==1?0xf0ece0:c,1.1f-.02f*j));bx(x+1,93,9,4,c);bx(x+7,94,3,3,0xf0ece0);}
 if(szn==1){for(int j=0;j<9;j++)bx(119-j/4,105+j,8+j/4*2,1,dk(0x5f86a4,1.2f-.05f*j));ptulp(120,105,13,0xe05a6a);ptulp(123,104,18,0xf6c840);ptulp(126,105,14,0xe08ab8);ptulp(117,106,10,0xf08a4c);}
 if(szn==2){for(int j=-8;j<=8;j++)for(int i=-8;i<=8;i++)if(i*i+j*j<66){float a=atan2f(j+3,i+2)*2.2f;pr(131+i,165+j,dk((const u32[]){0xe05a4a,0xf6f0e0,0x5fa8d0,0xf6c840}[((int)(a+14))&3],1.12f-.03f*(i+j)));}bx(119,106,3,8,0x8a6a48);for(int k=0;k<12;k++){float a=k*.5236f;bx(120+6*cosf(a)-1,99+6*sinf(a)-1,3,3,0xf6c840);}ball(120.5f,99.5f,3.6f,3.6f,0x6a4228);}
 if(szn==3){for(int k=0;k<46;k++){float a=hf(k,11);pblad(24+a*a*150,176+hf(k,12)*20,k);}for(int j=-7;j<=7;j++)for(int i=-10;i<=10;i++)if(i*i/100.f+j*j/49.f<1)pr(131+i,166+j,dk(0xe08030,1.18f-.03f*i-.035f*j-(abs(i)%4==3?.2f:0)));bx(130,156,3,4,0x5f7a38);}
 if(boom){int X=774,Y=174;shad(X,Y,20,4,.4f);pbox(X-6,Y-9,13,9,0xb0525a);bx(X-1,Y-14,3,6,0x5a3826);for(int l=0;l<4;l++){int y0=Y-64+l*12,h=20;for(int j=0;j<h;j++){float w=1+j*(.42f+l*.13f);for(int i=-w;i<=w;i++)pr(X+i,y0+j-(((i+40)%3)==0&&j==h-1),dk(((i*3+j*5)%7)==0?0x4a8a5a:0x2f6a48,1.15f-.022f*(i+w)-(j>h-4?.25f:0)));}}
  static const signed char B[11][2]={{-3,-50},{4,-43},{-6,-37},{7,-31},{0,-34},{-10,-25},{4,-22},{12,-19},{-4,-16},{-14,-14},{9,-14}};for(int k=0;k<11;k++){if(k&1){emis=5;bx(X+B[k][0],Y+B[k][1],2,2,0xffe8a0);emis=0;}else ball(X+B[k][0]+.5f,Y+B[k][1]+.5f,2,2,k%4?0xe0b050:0xd0404a);}emis=1;pster(X,Y-67,5,0xffe8a0);emis=0;
  if(fst==F_KERST){pbox(X-26,Y-10,13,11,0x5f8fc0);bx(X-20,Y-10,2,11,0xf6d080);pbox(X+12,Y-8,12,9,0xc8404a);bx(X+17,Y-8,2,9,0xfff0dc);bx(X-22,Y-12,6,2,0xf6d080);}}
 if(fst==F_SLINGER||fst==F_OUD||fst==F_NIEUW){slinger(CN,5,0);for(int k=0;k<15;k++){static const u8 R_[15]={0,1,2,3,4,0,1,2,3,0,1,2,0,1,0};int row=k<5?0:k<9?1:k<12?2:k<14?3:4,i=R_[k];if(row<3)ball(327+i*3.4f+row*1.7f,71-row*3,2.3f,2.1f,h2(k,3)%3?0xc08040:0xa86a30),pr(326+i*3+row*2,69-row*3,0xfff6ea),pr(328+i*3+row*2,70-row*3,0xfff6ea);}bx(324,73,19,1,0xf0ece0);}
 if(fst==F_NIEUW)for(int k=0;k<230;k++)bx(14+hf(k,21)*(RW-30),166+hf(k,22)*35,1+(k&1),1,CN[k%5]);
 if(fst==F_KONING){slinger(CO,3,0);for(int j=0;j<3;j++)bx(476,60+j*7,22,7,(const u32[]){0xc83a44,0xf4f0e6,0x3a5a9a}[j]);bx(474,58,2,40,0xd6a24a);bx(474,56,22,2,0xf08a2c);pbox(449,133,11,2,0xf09ab0);bx(449,135,11,2,0xfff6e0);bx(449,137,11,1,0xc89058);}
 if(fst==F_VAL)slinger(CH,3,1);
 if(fst==F_PASEN){slinger(CP_,4,0);static const short E_[7][2]={{204,173},{278,132},{377,141},{500,161},{601,173},{711,173},{822,142}};for(int k=0;k<7;k++)pei(E_[k][0],E_[k][1],CP_[k&3],CP_[(k+1)&3]);}
 if(fst==F_HALLO){static const u32 CB[2]={0xf08a2c,0x4a3458};slinger(CB,2,0);emis=1;for(int e=-1;e<=1;e+=2)for(int j=0;j<3;j++)bx(131+e*4-1-(2-j)/2,162+j,3-j/2,1,0xffe08a);bx(126,168,11,2,0xffe08a);bx(128,170,7,1,0xffe08a);emis=0;for(int k=0;k<5;k++){int x=(const short[]){160,250,430,610,800}[k],y=44+(k*13)%16;bx(x-1,y,3,4,0x1a1220);for(int i=1;i<8;i++){bx(x-1-i,y+abs(i-4)/2,1,3,0x1a1220);bx(x+1+i,y+abs(i-4)/2,1,3,0x1a1220);}}}
 if(fst==F_MAARTEN){for(int y=11;y<40;y++)pr(424,y,0x8a7a68);emis=1;for(int j=-9;j<=9;j++){int w=sqrtf(82-j*j)*1.25f;for(int i=-w;i<=w;i++)pr(424+i,50+j,(j&3)==0?0xe0702c:abs(i)<w/2?0xffe08a:0xf6a040);}emis=0;bx(420,39,9,2,0x5a3826);bx(420,60,9,2,0x5a3826);}
 if(fst==F_SINT||fst==F_PAK){bx(349,160,13,6,0x6a3a28);bx(349,156,6,5,0x7a4630);bx(350,155,4,1,0x2a1814);bx(360,163,4,3,0x6a3a28);ln(352,155,357,146,2,0xf08a2c);bx(356,143,1,4,0x6f9a48);bx(358,144,1,3,0x6f9a48);}
 if(fst==F_PAK){for(int j=0;j<30;j++){int w=j<4?4:j<7?3:7+(j<14?(j-7)*.7f:5)-(j>27?j-27:0);for(int i=-w;i<=w;i++)pr(84+i,144+j,dk(((i+j)&1)?0xb08a58:0xa07a4a,1.15f-.03f*i));}bx(80,150,9,2,0xc8404a);pbox(98,163,12,11,0xc8404a);bx(103,163,2,11,0xf6d080);pbox(75,137,10,9,0x5f8fc0);}}
static int wandf=0; /* error.online: a photo hangs above the stool (live.h, wall) */
static void tooi(void){datum();static unsigned k_=~0u;unsigned k=0;for(int i=0;i<16;i++)k=k*5+gr[i];k=k*13+clockday*31+fst;if(k==k_)return;
 /* the bare room is kept once, so what belongs to yesterday can go again. Not at midnight itself: then things only come */
 static u8 al0[RH][RW][3],em0[RH][RW];static int f0=0,s0=0;if(!f0){f0=1;for(int y=0;y<RH;y++)for(int x=0;x<RW;x++){for(int c=0;c<3;c++)al0[y][x][c]=cl(al[y][x][c],0,255);em0[y][x]=em[y][x];}}
 else if(!(s0==F_OUD&&fst==F_NIEUW))for(int y=0;y<RH;y++)for(int x=0;x<RW;x++){if(wandf&&x>=186&&x<246&&y>=54&&y<108)continue;for(int c=0;c<3;c++)al[y][x][c]=al0[y][x][c];em[y][x]=em0[y][x];}
 s0=fst;k_=k;groei_teken();seizoen_teken();}
/* ---- what moves */
static void knal(int cx,int cy,int k,float a,int r,int glas,int c){static const u32 C[6]={0xffe08a,0xff7a8a,0x8ad0ff,0xb8f09a,0xf0a0ff,0xffffff};int s=h2(k,7)&1023;if(a<.28f){int y=cy+r+8-(int)((a/.28f)*(r+8));for(int j=0;j<5;j++){int x=cx,Y=y+j;if(x<0||x>=W||Y<0||Y>=202||(glas&&em[Y][x+c]!=2))continue;put(x,Y,j<2?0xfff2c0:0xc87a3c);}return;}
 float u=(a-.28f)/.72f,R=r*(1-(1-u)*(1-u));int n=14+s%8;for(int i=0;i<n;i++)for(int q=0;q<3;q++){float A=i*6.2832f/n+s,z=R*(q?q>1?.84f:.6f:1);int x=cx+z*cosf(A),y=cy+z*sinf(A)*.9f+u*u*r*.45f;if(x<0||x>=W||y<0||y>=202||(glas&&(x+c<0||em[y][x+c]!=2)))continue;if(u>.7f&&((i+(int)(ot*14))&1))continue;put(x,y,u>.8f?dk(C[(s+q*2)%6],.6f):C[(s+q*2)%6]);}}
static void vuurwerk(int x0,int y0,int w,int h,int r,int glas,int c){float v=vuur_();if(v<=0)return;for(int k=0;k<5;k++){float t=ot*.62f+k*.41f;int e=t;if(hf(e*5+k,9)>v)continue;knal(x0+hf(e,k+1)*w,y0+hf(e,k+31)*h,e*7+k,t-e,r+h2(e,k)%(r/2+1),glas,c);}}
static void stof_teken(int c){for(int i=0;i<56;i++){float s=stv[i];int X=i*16-c;if(s<=.02f||X<-16||X>=W)continue;for(int y=164;y<200;y++)for(int x=0;x<16;x++){int q=X+x;if(q<0||q>=W||hf(i*16+x,y)>s*.30f)continue;u8*p=fb[y][q];p[0]=p[0]*.6f+68;p[1]=p[1]*.6f+64;p[2]=p[2]*.6f+62;}}
 static const short WB[8][3]={{11,12,1},{136,12,-1},{198,72,1},{362,83,-1},{449,143,1},{545,66,1},{780,60,-1},{875,12,-1}};for(int k=0;k<8;k++){int x=WB[k][0],d=WB[k][2],b=x/16;float s=stv[b<0?0:b>55?55:b];int X=x-c;if(s<.05f||X<-30||X>W+30)continue;for(int r=5;r<=20;r+=5)for(int i=0;i<=r*2;i++){float A=i/(r*2.f)*1.571f,z=r*(1-.12f*sinf(A*6));int px=X+d*z*cosf(A),py=WB[k][1]+z*sinf(A);if(px>=0&&px<W&&py<202&&s>.3f+.02f*(i%9))put(px,py,0xb8b0b0);}for(int q=0;q<3;q++)for(int r=0;r<21;r++){float A=q*.785f;int px=X+d*r*cosf(A),py=WB[k][1]+r*sinf(A);if(px>=0&&px<W&&py<202)put(px,py,0xa8a0a4);}}}
static void sfeer(int c){float q=floorf(ot*12)/12;datum();int X=OX[1]-c;
 if(X>-40&&X<W+40){vuurwerk(X-19,56,38,24,10,1,c);
  if(szn==3&&dayl_()>.2f)for(int i=0;i<5;i++){float a=fmodf(q*(.16f+.05f*hf(i,3))+hf(i,1),1);int x=X-22+fmodf(hf(i,2)*44+a*26+4*sinf(a*14+i),44),y=49+a*58;if(x>=0&&x<W-2&&em[y][x+c]==2)for(int k=0;k<3;k++)put(x+k,y+((k+(int)(q*3+i))&1),k==1?0xb8442c:0xe0903c);}
  if(szn==0&&wtemp<=2)for(int y=49;y<109;y++)for(int s=0;s<2;s++)for(int i=0;i<9;i++){int x=s?X+21-i:X-22+i;float z=(y>79?y-79:79-y)/30.f;if(x>=0&&x<W&&em[y][x+c]==2&&(B4[y&3][x&3]+.5f)/16<z*1.2f-.25f-i*.09f)put(x,y,0xdce8f4);}}
 if(szn==1&&dayl_()>.4f&&!stoffig()){float a=ot*.31f;int x=OX[1]+40+60*sinf(a)+18*sinf(a*3.1f)-c,y=92+22*sinf(a*2.3f+1);int f=(int)(ot*9)&1;if(x>3&&x<W-4){for(int k=1;k<=(f?1:3);k++){rect(x-k,y-k/2,1,3,0xf6c840);rect(x+k,y-k/2,1,3,0xf6c840);}rect(x,y,1,3,0x3a241c);}}
 if(wegd>=3){int n=wegd>20?20:wegd;for(int k=0;k<n;k++){int x=449+(k%10)*4+(k%10)/5*3-c,y=100+k/10*13;if(x<0||x>W-8)continue;if(k%5==4)for(int i=-15;i<2;i++){if(x+i>=0)put(x+i,y+8+i/3,0xe8e4d8);}else for(int j=0;j<9;j++)put(x+((j*3+k)%7==0),y+j,((j+k)%5)==4?0xa8a49a:0xe8e4d8);}}
 if(klaar>=0||(nieuw>=0&&nieuw<N)){int o=klaar>=0?klaar:nieuw,x0=OX[o]-c;if(x0>-40&&x0<W+40)for(int k=0;k<7;k++){float a=fmodf(ot*.6f+hf(k,41),1);int x=x0-24+hf(k+(int)(ot*.6f+hf(k,41))*7,42)*48,y=168-hf(k,43)*74;if(x<2||x>W-3||a>.55f)continue;u32 z=a<.3f?0xfff6d8:0xf6d080;rect(x-1,y,3,1,z);rect(x,y-1,1,3,z);}}
 if(wegd>=3)stof_teken(c);
 if(nwt>0&&nwt<30)for(int k=0;k<60;k++){float a=fmodf(nwt*(.16f+.1f*hf(k,51))+hf(k,52),1);if(nwt*.2f<hf(k,52)*.5f)continue;int x=hf(k,53)*W+7*sinf(a*11+k),y=a*200;rect(x,y,(int)(ot*6+k)&1?2:1,2,(const u32[]){0xf0c050,0xe05a6a,0x5fa8d0,0xf0e6d8,0x9a7ad0}[k%5]);}}
/* the pan by the fire on the last day of the year */
static void olie(int x,int y,float t){int d=gx>OX[5]?-1:1,X=x+d*17,Y=y-23;fr_(X-9,Y,18,3,0x2a2a32);fr_(X-8,Y+3,16,3,0x1a1a20);for(int k=0;k<9;k++)fp(X-d*(9+k),Y+1,0x4a4a54);for(int k=0;k<3;k++){float a=fmodf(t*.9f+k*.33f,1);int h=14*4*a*(1-a);for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++)if(i*i+j*j<6)fp(X-5+k*5+i,Y-2-h+j,(i+j)<-1?0xe0a858:0xb87434);}for(int k=0;k<4;k++){float a=fmodf(t*.5f+k*.25f,1);if(a<.85f)fr_(X-5+k*3+2*sinf(a*6+k),Y-12-a*20,a<.4f?2:1,2,a<.5f?0xf4ead8:0xa89a90);}}
