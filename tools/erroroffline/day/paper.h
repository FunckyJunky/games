/* 28 December 2026: what several pictures of today share (duck and friends, the airliner, the wind), the pictures in the paper, the sliding puzzle.
 * PX = where a drawing goes: put (the screen) or nb (the small news screen). */
static void (*PX)(int,int,u32)=put;
static void pb(float x,float y,float w,float h,u32 c){int X=floorf(x),Y=floorf(y),W_=w<1?1:(int)w,H_=h<1?1:(int)h;for(int j=0;j<H_;j++)for(int i=0;i<W_;i++)PX(X+i,Y+j,c);}
static void po(float cx,float cy,float rx,float ry,u32 a,u32 b,u32 c){for(int y=cy-ry-1;y<=cy+ry+1;y++)for(int x=cx-rx-1;x<=cx+rx+1;x++){float u=(x+.5f-cx)/rx,v=(y+.5f-cy)/ry;if(u*u+v*v<=1){float l=u*.6f+v*.75f+(B4[y&3][x&3]-7.5f)*.022f;PX(x,y,l<-.38f?a:l<.34f?b:c);}}}
static void pl(float x0,float y0,float x1,float y1,float w,u32 c){int n=fabsf(x1-x0)+fabsf(y1-y0)+1;for(int i=0;i<=n;i++){float t=i/(float)n;pb(x0+(x1-x0)*t-w/2+.5f,y0+(y1-y0)*t-w/2+.5f,w,w,c);}}
static void glow(float cx,float cy,float r,u32 c,float k){int R=(c>>16)&255,G=(c>>8)&255,B=c&255;for(int y=fmaxf(0,cy-r);y<=cy+r&&y<202;y++)for(int x=fmaxf(0,cx-r);x<=cx+r&&x<W;x++){float d=sqrtf((x-cx)*(x-cx)+(y-cy)*(y-cy))/r;if(d<1&&(B4[y&3][x&3]+.5f)/16<(1-d)*1.3f){float a=k*(1-d);u8*p=fb[y][x];p[0]=cl(p[0]+(R-p[0])*a,0,255);p[1]=cl(p[1]+(G-p[1])*a,0,255);p[2]=cl(p[2]+(B-p[2])*a,0,255);}}}
static const u32 AIR[11]={0x24384e,0x33506c,0x456a88,0x5b86a0,0x78a0b2,0x98b8be,0xb8ccc4,0xd6dac2,0xeee0b4,0xfbe9b8,0xfff6da};
static const u32 GRN[9]={0x14241e,0x1e3626,0x2b4a2e,0x3c6036,0x55783e,0x74904a,0x98a858,0xbcbc6c,0xdcd08c};
/* a rubber duck: x,y = the middle of the waterline, k = size, dir 1 looks right, c 0 yellow, 1 bleached white */
static void duck(float x,float y,float k,int dir,int c){u32 a=c?0xffffff:0xfff08a,b=c?0xe8e6da:0xf8cc38,d=c?0xb8b8b4:0xc88a1c;
 for(float s=0;s<1;s+=.12f)po(x-dir*(9+3*s)*k,y-(6+5*s)*k,(5-3*s)*k,(4-2*s)*k,a,b,d);po(x,y-4*k,12*k,7*k,a,b,d);po(x-dir*2*k,y-5*k,6*k,3.6f*k,b,d,d);po(x-dir*2.4f*k,y-6*k,5.4f*k,2.8f*k,a,b,b);
 po(x+dir*6*k,y-14*k,6.6f*k,6.4f*k,a,b,d);po(x+dir*13*k,y-12.4f*k,3.6f*k,1.9f*k,0xffa040,0xf07820,0xb84c14);pb(x+dir*8*k-k,y-17*k,2*k,2.6f*k,0x241a20);pb(x+dir*8*k-k,y-17*k,.9f*k,k,0xffffff);}
/* the three others: 1 beaver, 2 turtle, 3 frog (0 = the duck) */
static void beast(int w,float x,float y,float k,int dir){
 if(w==0){duck(x,y,k,dir,0);return;}
 if(w==1){po(x-dir*13*k,y-3*k,6*k,2.6f*k,0xa85a38,0x7a3a24,0x542418);po(x,y-4*k,11*k,7*k,0xf08a68,0xd05038,0x8c2c24);po(x+dir*6*k,y-13*k,6.4f*k,6*k,0xf08a68,0xd05038,0x8c2c24);po(x+dir*2*k,y-18*k,2*k,2*k,0xf08a68,0xd05038,0x8c2c24);pb(x+dir*8*k-k,y-15*k,2*k,2.4f*k,0x241a20);po(x+dir*11*k,y-11*k,3*k,2.2f*k,0xffd8b8,0xf0b090,0xc88068);pb(x+dir*11*k-k,y-9.4f*k,2*k,2.4f*k,0xffffff);}
 if(w==2){po(x+dir*12*k,y-6*k,4.6f*k,4.2f*k,0xa8dcf8,0x6cb4e0,0x3a78ac);pb(x+dir*13*k-k,y-8*k,1.8f*k,2.2f*k,0x241a20);po(x,y-5*k,12*k,8*k,0x78b0f0,0x3c74cc,0x244a90);for(int i=-1;i<2;i++)po(x+i*6*k,y-7*k+fabsf(i)*1.6f*k,2.4f*k,2*k,0xa8d0ff,0x78a8f0,0x5a88d8);po(x-dir*8*k,y+k,4*k,2*k,0xa8dcf8,0x6cb4e0,0x3a78ac);po(x+dir*7*k,y+k,4*k,2*k,0xa8dcf8,0x6cb4e0,0x3a78ac);}
 if(w==3){po(x,y-4*k,11*k,7*k,0xb0f088,0x5cc048,0x2f7a34);po(x+dir*3*k,y-10*k,9*k,5.6f*k,0xb0f088,0x5cc048,0x2f7a34);for(int i=-1;i<2;i+=2){po(x+(dir*3+i*5)*k,y-15.4f*k,3.2f*k,3.2f*k,0xffffff,0xf0f4e4,0xb8ccb0);pb(x+(dir*4+i*5)*k-k,y-16.4f*k,1.8f*k,2.4f*k,0x241a20);}pl(x+(dir*3-5)*k,y-8*k,x+(dir*3+5)*k,y-8*k,fmaxf(1,k),0x2f7a34);po(x-dir*8*k,y+k,5*k,2*k,0xb0f088,0x5cc048,0x2f7a34);}}
/* the airliner of 1926, a biplane with three engines */
static void hercules(float x,float y,float k,float q){
 for(int j=0;j<(int)(12*k);j++){float z=j/(12*k),l=(44-z*8)*k,r=(38-(z-.4f)*(z-.4f)*50)*k;for(int i=-l;i<=r;i++){float u=(i+l)/(l+r);if(u<.34f&&z>.38f+u*2.f)continue;PX(x+i,y-6*k+j,z<.22f?0xf0f4f4:z<.62f?0xb8c4cc:0x6c7884);}}
 for(int i=0;i<6;i++)pb(x-8*k+i*6*k,y-2.4f*k,3.4f*k,3*k,0xf8d070);pb(x+24*k,y-9*k,6*k,3*k,0x3a4a5c);
 pb(x-46*k,y-19*k,9*k,14*k,0xc83c34);pb(x-46*k,y-19*k,3*k,14*k,0x3a5a9c);pb(x-41*k,y-19*k,2.6f*k,14*k,0xf0f0ec);pb(x-50*k,y-8*k,17*k,2*k,0xe0e6e8);
 pb(x-14*k,y-24*k,32*k,2.6f*k,0xf4f6f4);pb(x-14*k,y-21.6f*k,32*k,k,0x7c8894);pb(x-12*k,y+5*k,29*k,2.6f*k,0xd8e0e2);pb(x-12*k,y+7.4f*k,29*k,k,0x6c7884);for(int i=0;i<4;i++)pl(x-9*k+i*7.6f*k,y-21*k,x-8*k+i*7.6f*k,y+5*k,fmaxf(1,.8f*k),0x5a4a3c);pl(x-9*k,y-21*k,x+14*k,y+5*k,1,0x8a94a0);
 po(x+3*k,y-8*k,6*k,3.6f*k,0x8a94a0,0x5a6470,0x343c48);po(x+4*k,y+k,6*k,3.6f*k,0x8a94a0,0x5a6470,0x343c48);po(x+38*k,y,3*k,4.4f*k,0x8a94a0,0x5a6470,0x343c48);
 {const float P[3][2]={{42,0},{11,-8},{12,1}};for(int p=0;p<3;p++){float s=sinf(q*31+p*2);for(float r=-9;r<=9;r+=.6f)PX(x+P[p][0]*k,y+(P[p][1]+r)*k,((int)(r+9+q*24)&1)?0xffffff:0xa8b4bc);PX(x+P[p][0]*k+1,y+(P[p][1]+8*s)*k,0x3a2a20);}}
 for(int i=0;i<2;i++){pl(x+(2+i*9)*k,y+7*k,x+(4+i*8)*k,y+12*k,fmaxf(1,k),0x4a4a54);}po(x+6*k,y+13*k,4*k,4*k,0x5a5a64,0x2a2a32,0x16161c);pb(x-42*k,y+4*k,2*k,4*k,0x4a4a54);}
/* the weather of today: big sun, white clouds that run, wind force six on the sea. rush 0..1 = how hard it blows, hz = horizon */
static void windsky(float t,float rush,int hz,int yend){float q=floorf(t*12)/12;
 for(int y=0;y<hz;y+=2)for(int x=0;x<W;x+=2){float g=y/(float)hz,v=2.6f+4.2f*powf(g,1.1f),sx=x-182,sy=y-40,r=sqrtf(sx*sx+sy*sy);v+=r<13?7:3.2f*expf(-(r-13)/26.f);
  float py=58.f/(hz+18-y),u=(x-120)*py*.04f,a=u-q*(.16f+.22f*rush),b=py*5.6f,n=fbm(a,b),m=fbm(a+.07f,b+.2f),d=ss(.50f,.60f,n);v=v*(1-d*.8f)+d*.8f*(7.4f+16*(n-m)-1.4f*(1-g));PUT2(AIR,11,v);}
 for(int y=hz;y<yend;y++)for(int x=0;x<W;x++){float d=y-hz+1.5f,z=62/d,wx=(x-120)*z*.05f;float w=sinf(z*5.f-wx*.6f+q*2.2f)+.7f*sinf(z*8.6f+wx*1.4f+q*3.1f)+1.7f*(ns(wx*2.2f-q*1.4f,z*7+q*.8f)-.5f);float v=4.f+1.5f*expf(-d/12)+w*.7f+3.4f*expf(-powf((x-182)/(12+d*.9f),2))*cl(w+.3f,0,1.3f);if(w>1.5f&&d>5)v+=3.2f;put(x,y,rp(SEA,11,v,x,y));}
 for(int x=0;x<W;x++){int h=1+3*ns(x*.05f+4,3);if(x<118)rect(x,hz-h,1,h,0x6a8a96);}
 for(int i=0;i<16;i++){float a=fmodf(hf(i,1)+q*(.5f+.3f*hf(i,2)),1);int X=a*330-60,Y=20+hf(i,4)*(yend-40)+5*sinf(a*9+i),l=10+hf(i,5)*20;for(int k=0;k<l;k++)if(((X+k+i)&1)==0&&hf(i,6)<.4f+rush)put(X+k,Y+1.6f*sinf(k*.2f),0xffffff);}
 for(int g=0;g<4;g++)gull(fmodf(g*77-q*(9+g*2)+900,280)-20,26+g*15+7*sinf(q*.9f+g*2),(int)(q*5+g*1.7f),g<2,0xffffff,0x78a0b2);}
/* grass dike in front, bent by the wind; cam = how far we walked */
static void windike(float t,float cam,int base){float q=floorf(t*12)/12;for(int x=0;x<W;x++){float wx=x+cam;int top=base+3*sinf(wx*.018f)+2*sinf(wx*.05f+2);put(x,top-1,0xdcd08c);
  for(int y=top;y<202;y++){float d=y-top;if(d>11&&d<24)put(x,y,rp(PTH,8,4.8f+(ns(wx*.3f,y*.8f)-.5f)*2-(d<13)*1.5f,(int)wx,y));else{float gust=ns(wx*.02f-q*2.2f,y*.05f);put(x,y,rp(GRN,9,3.6f+3.f*(gust-.4f)-(d>24?(d-24)*.12f:0)+(ns(wx*.2f,y*.5f)-.5f)*3,(int)wx,y));}}
  int gi=(int)wx;if(hf(gi,37)>.42f){int gh=4+hf(gi,5)*7;float b=2.2f+2.4f*ns(wx*.03f-q*2.6f,1);for(int k=0;k<gh;k++){float s=k/(float)gh;put(x+(int)(b*s*s*3.2f),top-k,GRN[(int)cl(3+s*5,0,8)]);}}}}
/* the wayside board with the numbers of today */
static void board(float x,float y){rect(x+19,y+16,3,24,0x4a3a34);rect(x,y,42,18,0x2a2430);rect(x+1,y+1,40,16,0x4a7a88);rect(x+1,y+1,40,1,0x9ad0d8);T(CODE,x+21-tlen(CODE,1)/2,y-1,1,0xf4fbf0);}
/* Glovia, small, leaning against the wind (lean pixels), seen a little from the side; arm: 0 down, 1 waves, 2 holds her hat */
static void gsmall(float x,float y,float ph,float lean,int arm){float s=sinf(ph);int b=fabsf(s)*1.6f;PX=put;pl(x-1,y-10,x-1+5*s,y,2,0xe8b898);pl(x+1,y-10,x+1-5*s,y,2,0xc89878);pb(x-3+5*s,y-1,5,2,0x3a6a8a);pb(x-1-5*s,y-1,5,2,0x3a6a8a);
 for(int j=0;j<15;j++)pb(x-3-j*.22f+lean*(1-j/15.f),y-24-b+j,7+j*.44f+(j>9?2+sinf(ot*9)*1.4f:0),1,j&1?0xe8a030:0xf0b848);for(int k=0;k<6;k++)pl(x+lean+2,y-34-b+k,x+lean+13+k%3*2,y-35-b+k*1.6f+2*sinf(ot*8+k),2,k&1?0xa84a28:0xc86a3a);po(x+lean,y-30-b,8,9,0xc86a3a,0xa84a28,0x7a3018);po(x+lean-1.5f,y-29-b,4.6f,5,0xffe0c0,0xf4c4a0,0xd89a78);pb(x+lean-4,y-30-b,1,2,0x2a2030);pb(x+lean-1,y-30-b,1,2,0x2a2030);pb(x+lean-3,y-26-b,2,1,0xc04050);
 if(arm==1)pl(x+lean+3,y-21-b,x+lean+11+3*sinf(ot*7),y-37-b,2,0xf0c8a0);else if(arm==2)pl(x+lean+4,y-21-b,x+lean+6,y-39-b,2,0xf0c8a0);else pl(x+lean+4,y-21-b,x+9,y-13-b,2,0xf0b848);}
static const int PICY[]={14,20};
/* drawn for ink, big and plain: 0 = wind that pushes a man and his hat, 1 = the scoreboard of Melbourne */
static void paper_pic(int k){PX=put;for(int y=0;y<202;y++)for(int x=0;x<W;x++){int v;if(k==0){float d=sqrtf((x-44)*(x-44)+(y-40)*(y-40));v=172;if(d<22)v=172;else if(d<26)v=30;else if(d<44&&fabsf(sinf(atan2f(y-40,x-44)*5))>.9f)v=40;for(int s=0;s<3;s++){float yy=100+s*24+7*sinf(x*.045f+s*2);if(fabsf(y-yy)<2.6f&&x>6&&x<70-s*8)v=60;}if(y>172)v=((x+y*2)%16)<6?40:120;if(y>169&&y<173)v=20;}
  else{v=150-(int)(26*ns(x*.03f,y*.06f));if(y>158)v=((y*3+x)%11)<3?74:118;else if(y>146)v=88;}put(x,y,v<<16|v<<8|v);}
 if(k==0){const float X=104,Y=170;pl(X-4,Y-50,X-30,Y-22,12,0x282828);pl(X-30,Y-22,X-44,Y-6,11,0x282828);pl(X+2,Y-50,X+22,Y-26,12,0x282828);pl(X+22,Y-26,X+18,Y-4,11,0x282828);pb(X+12,Y-8,26,9,0x0a0a0a);pb(X-54,Y-8,22,9,0x0a0a0a);for(int j=0;j<60;j++)pb(X-20-j*.35f+30*(1-j/60.f),Y-106+j,36+j*.2f,1,0x3c3c3c);for(int j=0;j<60;j+=12)pb(X+4-j*.6f,Y-104+j,16,3,0xa0a0a0);for(int k_=0;k_<3;k_++)pl(X-20,Y-60+k_*8,X-56-k_*3,Y-74+k_*12,8,0x3c3c3c);po(X+34,Y-122,16,17,0xaaaaaa,0xa0a0a0,0x646464);pb(X+42,Y-126,4,6,0x141414);pl(X+24,Y-96,X+66,Y-112,10,0x3c3c3c);po(X+70,Y-114,6,6,0xa0a0a0,0xa0a0a0,0x646464);po(X+96,Y-124,28,7,0x141414,0x141414,0x141414);po(X+96,Y-134,16,14,0x282828,0x1e1e1e,0x141414);}
 else{rect(38,40,8,112,0x282828);rect(194,40,8,112,0x282828);rect(26,24,188,92,0x141414);rect(31,29,178,82,0x3c3c3c);title("VICTORIA",1,-1,34,0xa0a0a0,1);title("1107",3,-1,50,0xaaaaaa,1);for(int i=0;i<11;i++){int x=14+i*21,h=11+i%3*3;po(x,160-h,6,7,0x969696,0x787878,0x3c3c3c);rect(x-8,167-h,17,h+6,i&1?0x282828:0x505050);rect(x-8,151-h,16,3,0x141414);}}}
/* sliding puzzle: the duck in the big bath */
static void slide_draw(void){PX=put;for(int y=0;y<202;y++)for(int x=0;x<W;x++){int g=(x%22<1)||(y%22<1);float v=5.6f+1.2f*(ns(x*.02f,y*.02f)-.5f)*2-(x+y)*.004f+(((x/22+y/22)&1)?.7f:0);put(x,y,g?0xd6dac2:rp(AIR,11,v,x,y));}
 rect(70,22,100,56,0xfff6da);for(int y=0;y<50;y++)for(int x=0;x<94;x++)put(73+x,25+y,rp(AIR,11,5+y*.06f+2.4f*ss(.5f,.66f,fbm(x*.04f,y*.08f)),x,y));rect(118,25,4,50,0xfff6da);po(148,40,9,9,0xffffff,0xfff0a0,0xf8d858);
 rect(34,120,172,82,0xf4f0e4);for(int j=0;j<62;j++){float w=86-j*j*.006f;for(int i=-w;i<=w;i++){float a=i/w;put(120+i,126+j,a<-.7f?0xffffff:a<.4f?0xe8ecec:a<.8f?0xb8c8d0:0x8ca0b0);}}
 for(int y=104;y<130;y++)for(int x=36;x<204;x++){float w=sinf(x*.09f+y*.3f)+ns(x*.1f,y*.3f);put(x,y+0,rp(SEA,11,6.4f+w,x,y));}
 duck(118,122,3.1f,1,0);for(int i=0;i<150;i++){float a=hf(i,1),X=38+a*166,Y=126-hf(i,2)*10-9*fabsf(a-.5f)*2,R=2+hf(i,3)*5;po(X,Y,R,R,0xffffff,0xecf6fa,0xb8d4e4);}for(int i=0;i<9;i++){float R=3+hf(i,6)*6;int X=40+hf(i,7)*160,Y=30+hf(i,8)*60;for(int a=0;a<40;a++)put(X+R*cosf(a*.157f),Y+R*sinf(a*.157f),0xffffff);put(X-R*.4f,Y-R*.4f,0xffffff);}
 rect(26,128,188,7,0xffffff);rect(26,134,188,2,0x8ca0b0);rect(196,84,7,46,0xd8a848);rect(196,84,2,46,0xffe8a0);rect(178,84,24,7,0xd8a848);rect(178,84,24,2,0xffe8a0);}
