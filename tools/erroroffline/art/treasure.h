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
/* today's find (3: a key without a lock), big, on the velvet cushion: x = middle, y = top of the cushion */
static void treasure_big(int x,int y){static const u32 IR[8]={0x1a1210,0x33211a,0x553626,0x7e5430,0xa97a3c,0xd0a450,0xf0d080,0xfff4cc};float q=floorf(ot*12)/12;int Y=y-17;
 #define KV(a,b) (3.6f-(b)*1.9f-(a)*.6f+(ns((a)*3+40,(b)*3+q*0)-.5f)*1.6f)
 for(int j=0;j<9;j++)for(int i=-44;i<46;i++)if(((i+j)&1)&&fabsf(i)<44-j*2)put(x+i,y-7+j,0x140a10);
 /* the bow: three rings like a clover, with a small lighthouse cut out */for(int r_=0;r_<3;r_++){float cx=x-33+(r_==0?-9:4),cy=Y+(r_==0?0:r_==1?-11:11);for(int j=-13;j<=13;j++)for(int i=-13;i<=13;i++){float d=sqrtf(i*i+j*j);if(d<12.4f&&d>6.2f){float a=(d-9.3f)/3.1f;put(cx+i,cy+j,rp(IR,8,4.3f-(i*.5f+j*.9f)/d*2.f-a*a*1.6f+(ns(i*.3f+r_*9,j*.3f)-.5f)*1.6f,(int)cx+i,(int)cy+j));}}}
 /* the long stem, with rings */for(int i=-22;i<46;i++){float R=(i>-20&&i<-14)||(i>-10&&i<-7)?6.4f:(i>38&&i<41)?5.4f:3.6f;for(int j=-R;j<=R;j++)put(x+i,Y+j,rp(IR,8,4.2f-j/R*2.3f+(ns(i*.25f,j*.5f)-.5f)*1.8f,x+i,Y+j));}
 /* the bit: a strange pattern, no lock has it */static const char*BT[5]={"####.####","####.####","##.####.#","#..####..","#...##..."};for(int j=0;j<5;j++)for(int i=0;i<9;i++)if(BT[j][i]=='#')for(int b=0;b<3;b++)for(int a=0;a<2;a++)put(x+24+i*2+a,Y+4+j*3+b,rp(IR,8,4.4f-i*.26f-(b==2)*1.2f+(ns(i*.7f,j*.7f)-.5f)*1.6f,x+i,Y+j*3+b));
 /* wet sand in the holes, and a drop now and then */for(int k=0;k<46;k++){int s=k%3;float cx=x-33+(s==0?-9:4),cy=Y+(s==0?0:s==1?-11:11);put(cx-5+hf(k,1)*11,cy+2+hf(k,2)*4,k&1?0xc8a468:0x8a6a3c);}for(int k=0;k<14;k++)put(x-46+hf(k,3)*90,y-1-hf(k,4)*3,k&1?0xe0c088:0xa88450);{float a=fmodf(ot*.34f,1);if(a<.55f){float r=a/.55f;rect(x-28,Y+20+r*2,2,1+r*2,0x9ad0e8);}else if(a<.8f){float r=(a-.55f)/.25f;rect(x-28,Y+24+r*r*14,2,3,0x9ad0e8);}}
 /* a gleam that runs along the stem */{float a=fmodf(ot*.4f,1.6f);int X=x-24+a*72;if(a<1)for(int j=-3;j<0;j++){put(X+j,Y+j,0xffffff);put(X+j+1,Y+j,0xffffff);}int s=(int)(ot*3)%6;if(s<2){rect(x-46-1,Y-1-9,3,1,0xffffff);rect(x-46,Y-2-9,1,3,0xffffff);}}
 #undef KV
}
