/* the place of today's sound walk: walk_draw() */
static void walk_draw(void){float q=floorf(ot*12)/12;for(int y=0;y<202;y++)for(int x=0;x<W;x++){float v=1.0f+2.4f*powf(cl(y/104.f,0,1),2)+1.6f*(fbm(x*.02f+q*.04f,y*.06f)-.5f);put(x,y,rp(NAV,8,v,x,y));}
 for(int x=0;x<W;x++){int h=20+16*ns(x*.018f+3,2)+6*ns(x*.07f,5);rect(x,104-h,1,h,0x0e1526);if(hf(x,6)>.86f)rect(x,104-(int)(hf(x,8)*h*.7f)-3,1,1,0xfccb62);}
 /* quay houses with lanterns */
 int LXX[5],LY[5];for(int k=0;k<5;k++){int x=6+k*47,w=42,hh=34+h2(k,5)%16;int y=112-hh;rect(x,y,w,hh+4,0x1c1620);for(int i=-5;i<w+5;i++){int u=(int)(powf(fabsf(i-w/2.f)/(w/2.f),3)*4);rect(x+i,y-6-u,1,4,0x2c2838);put(x+i,y-7-u,0x4a4660);}for(int i=0;i<3;i++){int on=hf(k,i+2)>.3f;rect(x+4+i*12,y+6,10,12,on?0xd98d3c:0x2a2430);if(on){rect(x+4+i*12,y+6,10,5,0xfccb62);rect(x+8+i*12,y+6,1,12,0x5a3324);rect(x+4+i*12,y+11,10,1,0x5a3324);}}rect(x+12,y+22,18,hh-18,0x3a1c24);rect(x+12,y+22,18,5,0x8a2c3c);LXX[k]=x+36;LY[k]=y+22+roundf(1.2f*sinf(q*1.6f+k));disc(LXX[k],LY[k]+4,4.6f,5.6f,(const u32[]){0x8a2c1c,0xd6493a,0xff8a50,0xffd890},4,2.1f,.8f);rect(LXX[k]-2,LY[k]-2,5,1,0x141a2c);
   for(int j=-20;j<=20;j++)for(int i=-20;i<=20;i++){float d=sqrtf(i*i+j*j);int X=LXX[k]+i,Y=LY[k]+4+j;if(d>6&&X>=0&&X<W&&(B4[Y&3][X&3]+.5f)/16<.42f*expf(-(d-6)/6)){u8*p=fb[Y][X];p[0]=cl(p[0]+60,0,255);p[1]=cl(p[1]+24,0,255);}}}
 rect(0,114,W,7,0x2a2430);rect(0,114,W,1,0x5a5068);
 for(int y=121;y<202;y++)for(int x=0;x<W;x++){float d=y-120,z=40/d;float w=sinf(z*9+q*1.1f+x*.015f)+1.2f*(ns(x*.07f*z-q*.3f,z*9+q*.3f)-.5f);float v=1.2f+w*.45f;u32 c=rp(NAV,8,v,x,y);for(int k=0;k<5;k++){float e=fabsf(x-LXX[k]-w*3)/(3+d*.07f);if(e<1&&d<52&&w>-.35f+d*.012f)c=e<.5f&&d<44?0xff8a50:0x9a3a34;}put(x,y,c);}
 /* moored boat */
 {int by=150+roundf(1.4f*sinf(q*1.3f));for(int j=0;j<9;j++)rect(140+j,by+j,74-2.4f*j,1,j<2?0x8a7460:j<5?0x3a4a5c:0x241c26);rect(160,by-15,24,15,0x5a5468);rect(163,by-11,7,6,0xfccb62);rect(174,by-11,7,6,0xfccb62);rect(198,by-34,1,34,0x4a4660);put(198,by-35,0xfff2c0);}
 for(int i=0;i<110;i++){float y=fmodf(hf(i,1)*205+q*190,205),x=fmodf(hf(i,2)*250+y*.14f,250);if(y<200){put(x,y,0x5f8aa6);put(x,y+1,0x3a5c82);}}for(int i=0;i<14;i++){float a=fmodf(q*1.5f+hf(i,4),1);int X=hf(i,(int)(q*1.5f+hf(i,4)))*236,Y=126+hf(i,(int)(q*1.5f+hf(i,4))+50)*72;int r=1+a*5;rect(X-r,Y,2,1,0x5f8aa6);rect(X+r-1,Y,2,1,0x5f8aa6);}
}
