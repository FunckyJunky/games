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
/* today's find (6: a shell with a date and no year), big, on the velvet cushion: x = middle, y = top of the cushion */
static void treasure_big(int x,int y){static const u32 SC[10]={0x4a2a2c,0x743f3c,0x9c5c50,0xbc7c68,0xd49a80,0xe6b698,0xf2ceb2,0xfae2cc,0xfff4e6,0xffffff};int X=x,Y=y-6+(int)roundf(sinf(ot*1.1f));for(int j=0;j<8;j++)for(int i=-46;i<47;i++)if(((i+j)&1)&&fabsf(i)<46-j*2)put(x+i,y-2+j,0x140a10);
 /* it was cut once: kept, only the light walks over it */static u8 vv_[60][100];static int ok_=0;if(!ok_){ok_=1;for(int j=0;j<60;j++)for(int i=0;i<100;i++){float a=atan2f(i-50.f,60.f-j),r=sqrtf((i-50.f)*(i-50.f)+(60.f-j)*(60.f-j)),lim=57-9*a*a-1.6f*fabsf(sinf(a*8));vv_[j][i]=0;if(fabsf(a)>1.05f||r>lim||r<5)continue;float v=4.3f+1.6f*cosf(a*16)-1.5f*a+.7f*sinf(r*.34f)+(r>lim-2?1.4f:0)-(r<14?1.3f:0);vv_[j][i]=1+(int)(cl(v,0,9)*20);}}
 float gl=fmodf(ot*34,190)-40;for(int j=0;j<60;j++)for(int i=0;i<100;i++)if(vv_[j][i]){float v=(vv_[j][i]-1)/20.f,d=i+j*.6f-gl;if(d>0&&d<9)v+=1.7f;put(X-50+i,Y-58+j,rp(SC,10,v,i,j));}
 for(int s=-1;s<2;s+=2)for(int j=0;j<7;j++)rect(X+(s<0?-15:5)+s*j*.4f,Y-5+j,11,1,0xbc7c68);
 /* scratched with a small knife */{const char*A="9 juni";int w=tlen(A,1);for(int p=0;p<2;p++)T(A,X-w/2+(p?0:1),Y-42+(p?0:1),1,p?0x4a2a2c:0xffffff);for(int i=0;i<w;i++)put(X-w/2+i,Y-23+(int)(1.4f*sinf(i*.8f)),0x743f3c);}
 /* sand that still falls out, and a bit of sea that you can hear */for(int k=0;k<5;k++){float a=fmodf(ot*.5f+k*.2f,1);rect(X+18+k*3,Y-2+a*a*16,1,2,0xf2d898);}for(int k=0;k<3;k++){float r=fmodf(ot*.4f+k*.33f,1);for(int i=-8;i<9;i++)if((B4[i&3][k&3]+.5f)/16<1-r){put(X+(52+r*12)*cosf(i*.07f),Y-30+(52+r*12)*sinf(i*.07f),0x86c8d0);put(X-(52+r*12)*cosf(i*.07f),Y-30+(52+r*12)*sinf(i*.07f),0x86c8d0);}}}
