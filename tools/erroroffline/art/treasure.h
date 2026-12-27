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
/* today's find (2: the old photo), big, on the velvet cushion: x = middle, y = top of the cushion */
static void treasure_big(int x,int y){ /* the old photo, leaning on the cushion: the hut when it was young, and somebody with a lantern */
 float q=floorf(ot*12)/12;const int w=84,h=62;int X=x-w/2,Y=y-h-2;for(int j=0;j<h+8;j++)for(int i=0;i<w+8;i++)if((i+j)&1)put(X-1+i,Y+j,0x140a10);
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){int e=i<4||j<4||i>=w-4||j>=h-4;float v;if(e)v=9.6f+(ns(i*.2f,j*.2f)-.5f)*1.6f;else if(j<41){v=7.4f+(ns(i*.09f,j*.11f)-.5f)*2.4f-j*.02f;}else v=4.4f+(ns(i*.2f,j*.5f)-.5f)*2.4f;v-=1.8f*((i-w/2)*(i-w/2)/1764.f+(j-h/2)*(j-h/2)/961.f);if(i-j>w-12)v=3;put(X+i,Y+j,rp(SEP,12,v,i,j));}
 /* the hut, with a straight roof and a young pine tree */int hx=X+16,hy=Y+46;for(int j=0;j<19;j++)for(int i=0;i<38;i++)put(hx+i,hy-19+j,rp(SEP,12,(j%4==0?2.4f:4.8f)-i*.03f,i,j));for(int j=0;j<13;j++)rect(hx-5+j,hy-19-j,48-2*j,1,j==0?0x21160f:0x46301f);rect(hx+27,hy-36,5,9,0x322216);rect(hx+5,hy-13,8,7,0xf8eacb);rect(hx+8,hy-13,1,7,0x46301f);rect(hx+5,hy-10,8,1,0x46301f);rect(hx+20,hy-15,9,15,0x21160f);
 for(int k=0;k<6;k++){float a=fmodf(q*.12f+k/6.f,1);int r=1+a*3;for(int j=-r;j<=r;j++)for(int i=-r;i<=r;i++)if(i*i+j*j<=r*r&&(B4[j&3][i&3]+.5f)/16<.7f*(1-a)&&hy-37-a*9+j>Y+3)put(hx+29+a*7+i,hy-37-a*9+j,0xead3a9);}
 for(int j=0;j<20;j++)rect(X+68-j/4,Y+22+j,1+j/2,1,j%5<2?0x46301f:0x5d412a);rect(X+68,Y+42,2,5,0x322216);
 /* who is that? */int fx=hx+38,fy=hy+7;rect(fx-3,fy-13,7,11,0x21160f);rect(fx-3,fy-2,2,5,0x140d0a);rect(fx+2,fy-2,2,5,0x140d0a);disc(fx+.5f,fy-16,3,3.4f,SEP+5,5,2.4f,1.4f);rect(fx-4,fy-20,9,2,0x140d0a);rect(fx-2,fy-22,5,2,0x140d0a);rect(fx+4,fy-11,4,2,0x21160f);rect(fx+8,fy-10,4,6,0x322216);{int g=1+((int)(ot*6)%3==0);rect(fx+9,fy-9,2,4,0xfff2c0);for(int j=-9;j<=9;j++)for(int i=-9;i<=9;i++){float d=sqrtf(i*i+j*j);if(d>2&&d<8+g&&(B4[j&3][i&3]+.5f)/16<.6f*(1-d/(8+g))&&fy-7+j<Y+h-4)put(fx+10+i,fy-7+j,0xfccb62);}}
 /* a clip of copper, and light that slides over the glossy paper */rect(x-5,Y-3,10,6,0x8a4a28);rect(x-5,Y-3,10,1,0xf0b060);{int s=(int)(fmodf(ot*26,190))-20;for(int j=3;j<h-3;j++)for(int i=0;i<5;i++){int px=s-j/2+i;if(px>3&&px<w-4&&((i+j)&1)){u8*p=fb[Y+j][X+px];p[0]=cl(p[0]+38,0,255);p[1]=cl(p[1]+34,0,255);p[2]=cl(p[2]+26,0,255);}}}}
