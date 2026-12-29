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
/* today's find (4: a letter that was never sent), big, on the velvet cushion: x = middle, y = top of the cushion */
static void treasure_big(int x,int y){static const u32 PA[8]={0x5a4630,0x82684a,0xa88c66,0xc8ae84,0xe0caa0,0xf0e0bc,0xfaf0d6,0xfffaec};static const u32 LK[6]={0x3a0c12,0x6a161c,0x9a2428,0xc83c38,0xe8705c,0xffc0a8};int X0=x-46,Y0=y-50+(int)roundf(sinf(ot*1.1f));const int w=92,h=54;
 for(int j=0;j<8;j++)for(int i=-48;i<50;i++)if(((i+j)&1)&&fabsf(i)<48-j*2)put(x+i,y-1+j,0x140a10);
 #define SK(i,j) ((i)*.985f+(j)*.12f)
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){int X=X0+i-(int)(j*.10f),Y=Y0+j+(int)(i*.07f)-3;float v=5.3f-(i+j)*.012f+(ns(i*.12f,j*.12f)-.5f)*1.5f-(ns(i*.05f+9,j*.05f)>.66f?.9f:0);
  /* the flap and the folds */float f=j-(i<46?i:92-i)*.62f;if(fabsf(f)<.8f&&j<30)v-=2.4f;else if(f<0)v+=.6f;float g=(h-1-j)-(i<46?i:92-i)*.5f;if(fabsf(g)<.7f&&j>30)v-=1.2f;if(i<1||j<1)v=7;if(i>w-2||j>h-2)v-=2.2f;put(X,Y,rp(PA,8,v,X,Y));}
 /* blue and red along the edge, worn by salt water */for(int i=0;i<w;i+=2)if((i/5)&1&&hf(i,3)>.25f){int j=h-3;rect(X0+i-(int)(j*.10f),Y0+j+(int)(i*.07f)-3,2,2,(i/10)&1?0x8a3a44:0x3a5a80);}
 /* the stamp: a small lighthouse, and waves of a postmark that stop half way */{int sx=X0+68,sy=Y0+8;rect(sx-1,sy-1,18,21,0xfffaec);for(int k=0;k<9;k++){put(sx-1+k*2,sy-1,0xc8ae84);put(sx-1+k*2,sy+19,0xc8ae84);}rect(sx+1,sy+1,14,17,0x4a7a8a);for(int j=0;j<11;j++)rect(sx+7-j/5,sy+6+j,3+j/5*2-1,1,(j/3)&1?0xf4ead0:0xb03a34);rect(sx+6,sy+4,5,2,((int)(ot*1.6f)%3)?0xfff0a0:0xd09a40);rect(sx+1,sy+15,14,3,0x24485a);}
 /* one line of old ink */for(int i=0;i<34;i++){int X=X0+8+i;put(X-2,Y0+13+(int)(1.6f*sinf(i*1.3f)+i*.07f),0x5a4630);if(i%5<3&&i<22)put(X-3,Y0+19+(int)(1.4f*sinf(i*1.7f)+i*.07f),0x82684a);}
 /* red wax, still whole, with a shell pressed in it */{float cx=x-2,cy=Y0+32;for(int j=-12;j<=12;j++)for(int i=-13;i<=13;i++){float a=atan2f(j,i),r=sqrtf(i*i+j*j),e=10.4f+1.5f*sinf(a*5+1)+.8f*sinf(a*9);if(r<e){float v=2.9f-(i*.55f+j*.8f)*.11f+(r>7.4f&&r<9?.9f:0)-(r>e-1.6f)*1.f;if(r<7&&j<4){float s=fabsf(sinf(a*4.5f));v+=s>.75f?1.1f:-.7f;}put(cx+i,cy+j,rp(LK,6,v,(int)cx+i,(int)cy+j));}}float g=fmodf(ot*.5f,1.8f);if(g<1)for(int k=-3;k<4;k++)put(cx-9+g*18+k,cy-6+g*8-k,0xffffff);}
 /* salt, and a drop that will not dry */for(int k=0;k<16;k++)put(X0+hf(k,1)*88,Y0+34+hf(k,2)*18,0xfffaec);{float a=fmodf(ot*.3f,1);if(a<.6f)rect(X0+84,Y0+54+a*3,2,1+a*3,0x9ad0e8);else{float r=(a-.6f)/.4f;rect(X0+84,Y0+57+r*r*16,2,3,0x9ad0e8);}}
 #undef SK
}
