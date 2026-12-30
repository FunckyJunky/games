/* set 1: the copper lighthouse (26 December 2026 - 1 January 2027)
 * the seven finds of this week; bitem(k,x,y) draws find k in a 40x28 picture */
static void bitem(int k,int x,int y){ /* the find itself, in a 40x28 picture */
 u32 bg[7]={0x3a2438,0xb8a080,0x3f5a58,0xc8b088,0xd8c090,0x4f86a0,0x6d3a40};for(int j=0;j<26;j++)for(int i=0;i<38;i++)put(x+i,y+j,dk(bg[k],1.12f-.008f*i-.008f*j+.14f*(ns(i*.4f,j*.4f)-.5f)));int cx=x+19;
 if(k==0){for(int j=-11;j<12;j++)for(int i=-16;i<17;i++){float d=sqrtf(i*i+j*j);if((B4[j&3][i&3]+.5f)/16<.8f*expf(-d/8.f))put(cx+i,y+12+j,0xa0584a);}mini(cx,y+23,1);}
 if(k==1){for(int j=0;j<10;j++)rect(cx-12,y+13+j,20,1,j%3?0x6a5238:0x4a3828);for(int j=0;j<7;j++)rect(cx-13+j,y+12-j,22-2*j,1,0x3a2c20);rect(cx-6,y+16,5,7,0x2a1e16);rect(cx+10,y+13,3,10,0x3a2c20);rect(cx+10,y+10,3,3,0xe0d0b0);rect(x,y+23,38,3,0x8a7454);}
 if(k==2){for(int a=0;a<28;a++)rect(cx-9+5*cosf(a*.2244f),y+12+5*sinf(a*.2244f),2,2,a<14?0xb07a30:0xf6d080);rect(cx-3,y+12,17,2,0xf0c060);rect(cx-3,y+14,17,1,0x9a6a2c);rect(cx+9,y+14,2,4,0xe0a848);rect(cx+13,y+14,2,5,0xe0a848);}
 if(k==3){rect(cx-14,y+4,28,18,0xf4ead0);for(int i=0;i<14;i++){put(cx-14+i,y+4+i*.7f,0xa89070);put(cx+13-i,y+4+i*.7f,0xa89070);}disc(cx,y+14,3.4f,3.4f,(const u32[]){0x7a1f1c,0xb0323a,0xe05a50},3,1,1);}
 if(k==4){for(int i=0;i<38;i++){int h=9+5*ns(i*.16f,3);for(int j=h;j<26;j++)if(((i+j)&3)==0)put(x+i,y+j,0xa8905c);put(x+i,y+h,0x6a5238);}for(int i=0;i<16;i++)if(i%3)put(x+6+i,y+20-i*.5f+2*sinf(i*.7f),0x6a3a28);for(int i=-3;i<4;i++){rect(cx+8+i,y+13+i,2,1,0xc03a2a);rect(cx+8+i,y+13-i,2,1,0xc03a2a);}}
 if(k==5){for(int j=0;j<16;j++){float w=12*sinf((j+2)/18.f*2.4f);for(int i=-w;i<=w;i++)put(cx+i,y+5+j,((int)(i/(w+.1f)*5+20)&1)?0xf0b8a0:0xfff0dc);}rect(cx-3,y+20,7,2,0xe0a088);}
 if(k==6){disc(cx,y+11,7,8,(const u32[]){0x2a1420,0x3a1c2a,0x5a2c38},3,1,1);for(int j=0;j<9;j++)rect(cx-6-j*.7f,y+18+j*.9f,12+j*1.4f,1,0x2a1420);rect(cx-3,y+10,1,2,0xf6d080);rect(cx+3,y+10,1,2,0xf6d080);}
}
/* threads on the pin board: which finds belong together */
static const u8 SG[7][2]={{0,3},{1,3},{1,4},{2,4},{3,5},{3,4},{4,6}};
#define TRSN 7
/* today's find (5: a map with a cross near the lighthouse), big, on the velvet cushion: x = middle, y = top of the cushion */
static void treasure_big(int x,int y){static const u32 PA[9]={0x3a2a1c,0x5e4630,0x866848,0xa88c62,0xc8ac7c,0xdcc496,0xecd8ae,0xf8eaca,0xfffaea};int X0=x-52,Y0=y-60+(int)roundf(sinf(ot*1.1f));const int w=104,h=62;
 for(int j=0;j<8;j++)for(int i=-54;i<56;i++)if(((i+j)&1)&&fabsf(i)<54-j*2)put(x+i,y-1+j,0x140a10);
/* the sheet is painted once and then only laid down: it was the slowest thing of the day */static u32 sheet_[62][104];static u8 dip_[62][104],sea_[62][104];static int ok_=0;if(!ok_){ok_=1; for(int j=0;j<h;j++)for(int i=0;i<w;i++){float el=2+3*ns(j*.23f,3),er=w-2-3.4f*ns(j*.21f,9),et=1+2.6f*ns(i*.19f,5),eb=h-1-3*ns(i*.17f,11);if(i<el||i>er||j<et||j>eb)continue;/* four folds lift the sheet a little */float f=(i<26?i:i<52?52-i:i<78?i-52:104-i)*.09f,se=0,v=5.7f+(ns(i*.09f,j*.09f)-.5f)*1.8f+(((i/26)&1)?-.7f:.4f)-(j>30?.35f:0);if(i%26==0||j==31)v-=1.5f;if(i<el+1.5f||j<et+1.5f)v+=1.2f;if(i>er-1.6f||j>eb-1.6f)v-=2.4f;if(ns(i*.05f+7,j*.06f+2)>.66f)v-=.9f;
  /* the coast in ink: the sea with small waves, the land left bare */float c=40+9*sinf(i*.05f+.4f)+4*sinf(i*.13f)-(i>66?(i-66)*.42f:0);int land_=j>c;if(fabsf(j-c)<.9f)v=1.2f;else if(!land_&&c-j<4&&((int)(c-j)&1)==0&&(i&1))v-=1.6f;else if(!land_&&(j%7)==3)se=1;else if(land_&&((i*5+j*3)%17)<2)v-=1.4f;
  sheet_[j][i]=rp(PA,9,v,i,j);dip_[j][i]=1+(int)f;sea_[j][i]=se;}}
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)if(dip_[j][i])put(X0+i,Y0+j+dip_[j][i]-1,sea_[j][i]&&((i+j*3+(int)(ot*1.4f))%15)<5?0xa88c62:sheet_[j][i]);
 /* dashes from a small boat to the cross */{float px=16,py=16;pl(X0+px-6,Y0+py+3,X0+px+6,Y0+py+3,2,0x5e4630);pl(X0+px,Y0+py-7,X0+px,Y0+py+2,1,0x5e4630);pl(X0+px,Y0+py-7,X0+px+5,Y0+py-1,1,0x5e4630);int n=(int)(ot*5)%26;for(int i=0;i<18;i++){float z=i/18.f,X=X0+24+z*50,Y=Y0+20+11*sinf(z*4.4f)*.6f+z*9;rect(X,Y,2,1,i<n?0xb83028:0x866848);}}
 /* the lighthouse of the dike, drawn by a hand that knows it */{int X=X0+90,Y=Y0+36;for(int j=0;j<21;j++)rect(X-2-j/8,Y-21+j,5+j/4,1,(j/5)&1?0x3a2a1c:0xc8ac7c);rect(X-3,Y-25,7,4,0x3a2a1c);rect(X-1,Y-24,3,2,((int)(ot*1.7f)%3)?0xf8d060:0xecd8ae);for(int s=-1;s<2;s+=2)for(int i=0;i<3;i++)pl(X+s*6,Y-23,X+s*12,Y-27+i*4,1,0x866848);}
 /* the cross, twice as red as the rest */{int X=X0+78,Y=Y0+36;float p=1+.18f*sinf(ot*3.2f);for(int i=-6;i<7;i++){rect(X+i*p,Y+i*p,2,2,0xb02420);rect(X+i*p,Y-i*p,2,2,0xd03a30);}float r=fmodf(ot*.6f,1);for(int i=0;i<30;i++)if(r<.8f)put(X+(7+r*11)*cosf(i*.21f),Y+(7+r*11)*sinf(i*.21f),0xc04038);}
 /* a rose of the winds, and what is written in pencil */{int X=X0+22,Y=Y0+47;for(int k=0;k<8;k++){float a=k*.785f,r=k&1?4:8;pl(X,Y,X+r*cosf(a),Y+r*sinf(a),1,k&1?0x866848:0x3a2a1c);}rect(X,Y-11,1,2,0xb02420);}for(int i=0;i<26;i++)put(X0+40+i,Y0+52+(int)(1.6f*sinf(i*1.3f)),0x866848);
 /* it is still wet at one corner */{float a=fmodf(ot*.28f,1);if(a<.6f)rect(X0+97,Y0+58+a*3,2,1+a*3,0x9ad0e8);else{float r=(a-.6f)/.4f;rect(X0+97,Y0+61+r*r*14,2,3,0x9ad0e8);}}}
