/* the pictures on the news screen in the radio show of 27 December 2026: news_draw(p,u,q). p 2 Den Helder and Texel, 3 the Netherlands, 4 the world, 5 a hundred years ago. NW2..NW4 = when the second half of the news starts */
#define NW2 (.56f*(RP[3]-RP[2]))
#define NW3 (.52f*(RP[4]-RP[3]))
#define NW4 (.50f*(RP[5]-RP[4]))
static void nbk(const u32*r,int n,float a,float b,float am,float q,int h){for(int y=0;y<h;y++)for(int x=0;x<104;x++)nb(x,y,rp(r,n,a+(b-a)*y/h+am*(fbm(x*.03f+q*.05f,y*.07f)-.5f),x,y));}
static void news_draw(int p,float u,float q){PX=nb;
 if(p==2&&u<NW2){ /* the glass house on Willemsoord, in the evening */
  nbk(NAV,8,1,4,2,q,60);for(int k=0;k<5;k++){int x=k*23-4,h=30+h2(k,4)%9;nr(x,60-h,20,h,0x5a2c28);for(int i=0;i<10;i++)nr(x+i,60-h-i,20-2*i,1,0x3a2028);for(int w=0;w<4;w++)nr(x+4+(w&1)*8,60-h+5+(w>>1)*10,4,6,hf(k,w)>.4f?0xf6c561:0x2a2030);}
  for(int y=58;y<74;y++)for(int x=0;x<104;x++)nb(x,y,rp(PTH,8,2.6f+((x+y*3)%13==0||y%5==0?-1:0)+1.6f*expf(-powf((x-54)/30.f,2)),x,y));
  nr(24,24,62,37,0xf8dc90);for(int y=0;y<37;y++)for(int x=0;x<62;x++)if((B4[y&3][x&3]+.5f)/16<.35f+.2f*sinf(q+x*.1f))nb(24+x,24+y,0xfff4d0);nr(22,21,66,4,0xc8322a);nr(22,21,66,1,0xf08070);
  for(int k=0;k<3;k++){int X=36+k*19,b=(int)(1.5f+1.5f*sinf(ot*5+k*2));u32 c=(const u32[]){0x3a7a8a,0xc8505a,0x5a7a40}[k];nr(X-4,43-b,9,12,c);pl(X+4,44-b,X+8,38-b+3*sinf(ot*8+k),2,c);po(X,38-b,4,4.6f,0xffdcb8,0xf0c09a,0xc89070);nr(X-4,33-b,9,3,(const u32[]){0x5a3420,0x2a2024,0xc89a40}[k]);nr(X-6,36-b,2,5,0x2a2a34);nr(X+5,36-b,2,5,0x2a2a34);}
  nr(26,53,58,8,0x6a4030);nr(26,53,58,1,0xa87050);for(int k=0;k<5;k++)nr(24+k*15,24,2,37,0xd8e8ec);for(int i=0;i<30;i++)nb(30+i/2,28+i,0xffffff);
  for(int k=0;k<9;k++){int X=4+k*12,b=(int)(ot*3+k)%2;nr(X-3,66-b,7,8,k&1?0x2a3044:0x3a2430);po(X,63-b,3,3,0x5a4a50,0x2a2030,0x2a2030);}
  if(u>6){int n=fminf((u-6)*12000,36760);char s[12];sprintf(s,"%d.%03d",n/1000,n%1000);int w=tlen(s,1)+18;nr(52-w/2,2,w,17,0x141a2c);nr(52-w/2,2,w,1,0xf6c561);T("\214",120-w/2+3,19,1,0xf6c561);T(s,120-w/2+13,19,1,0xfff2c0);}
 }else if(p==2){ /* the tractors with lamps on Texel */
  nbk(NAV,8,.8f,3.6f,2,q,52);for(int i=0;i<24;i++)nb(hf(i,1)*104,hf(i,2)*34,(i+(int)(q*2))%6?0xa6cdd2:0xffffff);
  nr(88,14,7,38,0xb03a34);nr(88,14,2,38,0xe06a50);nr(86,10,11,5,0xfff2c0);{float b=cosf(q*.8f);for(int r=3;r<60;r++)for(int j=-r/9;j<=r/9;j++)if((B4[(12+j)&3][r&3]+.5f)/16<.5f-r*.008f)nb(91-r*(b>0?1:-1),12+j-r*.06f,0xf6d080);}
  for(int y=52;y<74;y++)for(int x=0;x<104;x++)nb(x,y,y<57?rp(GRN,9,1.6f+ns(x*.2f,y)*1.4f,x,y):rp(PTH,8,2+(ns(x*.2f-0,y*.5f)-.5f)+(y==65&&((int)(x+q*24)%14)<7?3:0),x,y));
  for(int k=0;k<3;k++){float X=fmodf(q*10+k*56,170)-34;tractor(X,68,.72f,q+k);}
 }else if(p==3&&u<NW3){ /* the bird */
  nbk(AIR,11,5,8.6f,2.4f,q,74);for(int x=0;x<104;x++){int h=20+6*ns(x*.05f+q*.02f,3);for(int y=74-h;y<74;y++)nb(x,y,rp(GRN,9,3.4f+(ns(x*.3f,y*.2f)-.5f)*3,x,y));}
  for(int k=0;k<13;k++){float b=2.4f*sinf(q*1.1f+k*.7f);int X=4+k*8;pl(X,74,X+b,20+h2(k,2)%16,1,k&1?0xc8a860:0x8a7a40);po(X+b,20+h2(k,2)%16,1.6f,5,0xa87848,0x7a5030,0x5a3820);}
  {float X=52+1.2f*sinf(q*1.1f),Y=39,h=(fmodf(q,2.7f)<.4f)?-2:0;int bl=fmodf(ot,3)<.12f;pl(50,74,X+3,50,2,0xa89050);pl(X-15,Y+9,X-29,Y+19,5,0x5a4630);pl(X-15,Y+10,X-28,Y+21,2,0xe8dcc0);po(X-2,Y+4,16,11,0xe8dc78,0xd8c458,0xa8923c);po(X-6,Y+1,13,7,0xa8865a,0x7a5c3a,0x503a28);for(int i=0;i<5;i++)pl(X-14+i*4,Y-2+i*.4f,X-18+i*4,Y+5,1,i&1?0x3a2a20:0xd8bc88);for(int i=0;i<5;i++)pl(X+2+i*2,Y+6+i%2*2,X+1+i*2,Y+9+i%2*2,1,0x8a7430);
   po(X+11,Y-7+h,8.6f,7.6f,0xa8b088,0x84906a,0x5e6a4e);po(X+15,Y-6+h,4,4.6f,0x2a2420,0x1c1814,0x14100e);pb(X+18,Y-6+h,5,2,0x8a8a94);pb(X+18,Y-4+h,4,1,0xd8a8a0);pb(X+13,Y-9+h,2,bl?1:2,bl?0x5e6a4e:0xffffff);pb(X+14,Y-8+h,1,1,0x000000);po(X+12,Y-1+h,4,2,0xf0e480,0xe0d060,0xc0ac48);pl(X-1,Y+14,X,Y+19,1,0xd89a80);pl(X+3,Y+14,X+3,Y+19,1,0xd89a80);
   if(sinf(q*1.7f)>.2f)for(int k=0;k<3;k++)pl(X+27+k*4,Y-9-k*2+h,X+27+k*4,Y-3+k*2+h,1,0xffffff);}
 }else if(p==3){ /* the people with binoculars */
  nbk(AIR,11,5,8,2.4f,q,46);for(int y=40;y<74;y++)for(int x=0;x<104;x++)nb(x,y,rp(GRN,9,3.6f+(ns(x*.15f,y*.3f)-.5f)*3+(y==40)*2,x,y));nr(76,27,20,14,0x8a3a34);for(int i=0;i<8;i++)nr(74+i,27-i,24-2*i,1,0x5a2a30);nr(83,33,6,8,0x3a2024);
  for(int k=0;k<5;k++){int X=12+k*17,Y=46+(k&1)*5,b=(int)(ot*1.3f+k*.7f)%5==0;u32 c=(const u32[]){0x3a7a8a,0xd0a030,0x7a4a8a,0x4a6a3a,0xc05a4a}[k];nr(X-3,Y+16,3,8,0x2a3044);nr(X+2,Y+16,3,8,0x2a3044);nr(X-5,Y+3,11,14,c);nr(X-5,Y+3,2,14,mix(c,0xffffff,.35f));po(X,Y-2-b,5,5.4f,0xffdcb8,0xf0c09a,0xc89070);nr(X-5,Y-7-b,11,3,mix(c,0x000000,.3f));pl(X-4,Y+6,X+4,Y-1-b,2,c);nr(X+2,Y-4-b,7,3,0x1c1c24);nr(X+8,Y-4-b,2,4,0x9fd0e8);}
  T("11x",140,19,1,0xfff6da);
 }else if(p==4){ /* the flower inside the stone */
  nbk(PTH,8,1.4f,3.2f,1.4f,0,74);float sc=u>NW4?1:0;po(52,42,41,26,0xb89a78,0x927458,0x5e4838);for(int i=0;i<220;i++){float a=hf(i,1)*6.28f,r=sqrtf(hf(i,2));int X=52+39*r*cosf(a),Y=42+24*r*sinf(a);nb(X,Y,i&1?0xd0b48c:0x4a3830);}for(int k=0;k<3;k++)pl(18+k*16,30+k*4,34+k*17,26+k*9,1,0x5e4838);
  float open=sc?cl((u-NW4)*.5f,0,1):.5f+.5f*sinf(q*.7f);float X=52,Y=42;for(int y=-17;y<=17;y++)for(int x=-25;x<=25;x++){float d=x*x/625.f+y*y/289.f;if(d<1&&(B4[(y+20)&3][(x+28)&3]+.5f)/16<open*(1.2f-d))nb(X+x,Y+y,d>.72f?0x24504e:0x0e2a30);}
  if(open>.2f){for(int k=0;k<6;k++){float a=k*1.0472f+q*.12f,o=k&1?1:.72f;for(float r=2;r<13*o;r+=.5f){float w=3.6f*sinf(r/(13*o)*3.1f);for(float e=-w;e<=w;e+=.6f){int x_=X+r*cosf(a)-e*sinf(a),y_=Y+(r*sinf(a)+e*cosf(a))*.86f;nb(x_,y_,k&1?(e<0?0xf8a8b8:0xd87890):(e<0?0x9ae0a0:0x5aa870));}}}for(int k=0;k<6;k++){float a=k*1.0472f+.5f+q*.12f;pl(X,Y,X+6*cosf(a),Y+5*sinf(a),1,0xfff2a0);nr(X+6*cosf(a)-1,Y+5*sinf(a)-1,2,2,0xffd040);}po(X,Y,2.6f,2.6f,0xffffff,0xf8e8a0,0xd8b850);}
  if(sc){int L=14+fmodf(q*22,78);for(int y=14;y<70;y++){nb(L,y,0x7fffe0);if((y+(int)(ot*9))&1){nb(L-1,y,0x3aa898);nb(L-2,y,0x3aa898);}}}
  if(!sc&&u>3.4f){const char*s="100.000.000";T(s,120-tlen(s,1)/2+1,75,1,0x1a1010);T(s,120-tlen(s,1)/2,74,1,0xfff2c0);}else if(sc){T("1,5 mm",99,74,1,0xc8fff0);}
 }else{ /* 1926 */
  for(int y=0;y<74;y++)for(int x=0;x<104;x++){float v=y<50?7+2.6f*y/50.f+3*(fbm(x*.03f+q*.02f,y*.08f)-.5f):4.6f+1.3f*sinf(y*1.7f+x*.08f+q*2)+(ns(x*.2f,y*.6f)-.5f)*2;nb(x,y,rp(SEP,12,v,x,y));}
  for(int x=0;x<104;x++)nr(x,50-(int)(3*ns(x*.08f,2)),1,4,0x8f6b46);nr(12,34,4,14,0x5d412a);nr(11,32,6,2,0x322216);steamer(56+4*sinf(q*.2f),60+sinf(q*1.3f),1.05f,q,3,1);
  for(int k=0;k<3;k++){float X=104-fmodf(q*7+k*37,120);int f=(int)(q*4+k)&1;for(int i=1;i<4;i++){nb(X-i,16+k*5-(f?i:0),0x46301f);nb(X+i,16+k*5-(f?i:0),0x46301f);}nb(X,16+k*5,0x46301f);}
  for(int y=0;y<74;y++)for(int x=0;x<104;x++){if(hf(x+(int)(ot*7)*3,y)>.996f)nb(x,y,0x21160f);}}
 PX=put;}
