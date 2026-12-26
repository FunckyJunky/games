/* the picture of today's episode of the radio play: play_draw(t), t = seconds in the sound */
static void play_draw(float t){float q=floorf(ot*12)/12;int HZ_=112;for(int y=0;y<HZ_+20;y++)for(int x=0;x<W;x++){float v=.9f+2.6f*powf(y/112.f,2)+2.8f*(fbm(x*.02f+q*.35f,y*.05f)-.5f);put(x,y,rp(NAV,8,v,x,y));}
 float lt_=ss(9.2f,10.4f,t);if(t>13.8f)lt_*=.35f+.65f*(sinf(t*4.4f)>0);if(lt_>0)for(int j=-26;j<=26;j++)for(int i=-40;i<=40;i++){float d=sqrtf(i*i*.5f+j*j);u32 c=d<2.4f?0xfff2c0:d<4?0xfccb62:0;int X=202+i,Y=102+j;if(c&&lt_>.5f)put(X,Y,c);else if((B4[Y&3][X&3]+.5f)/16<lt_*.62f*expf(-d/9.f))put(X,Y,0x8a6a4a);}
 for(int L=0;L<4;L++){float sp_=.6f+L*.5f,am=5+L*4.5f,yb=110+L*20;for(int x=0;x<W;x++){float h=am*sinf(x*(.035f-.004f*L)+q*sp_+L*2)+am*.45f*sinf(x*.083f-q*sp_*1.3f+L);int top=yb+h;for(int y=top;y<202;y++){float v=(.9f+L*.42f)+(y-top<2?3.2f:y-top<4?1.4f:0)-(y-top)*.022f+(ns(x*.06f+L*9,(y-top)*.2f)-.5f)*1.2f;if(lt_>.4f&&L<3&&fabsf(x-202)<6+L*4&&((y+(int)(q*6))%4)==0)v+=2.6f;put(x,y,rp(SEA,11,v,x,y));}}
  if(L==1){float bxx=84+t*.8f;float h=am*sinf(bxx*(.035f-.004f*L)+q*sp_+L*2)+am*.45f*sinf(bxx*.083f-q*sp_*1.3f+L);float a=.24f*cosf(bxx*.031f+q*sp_+2);int by=yb+h-3;
   #define BP(X,Y,c) put(bxx+(X)*cosf(a)-(Y)*sinf(a),by+(X)*sinf(a)+(Y)*cosf(a),c)
   for(int j=0;j<14;j++)for(float i=-30+j*.7f;i<30-j*1.1f;i+=.5f){BP(i,-10+j+(i>18?-(i-18)*.35f:0),j<2?0xd6c8a8:j<4?0x8a3a34:j<9?0x2c3a4c:0x5a1c22);}
   for(int j=0;j<15;j++)for(float i=-20;i<-4;i+=.5f)BP(i,-25+j,j<2?0x8a93a6:(j>4&&j<9&&i>-18&&i<-7&&((int)(i+30)%5)>0)?0xfccb62:0x9aa09c);for(float j=0;j<40;j+=.5f)BP(6,-10-j,0x4a3a34);for(float j=0;j<30;j+=.5f){BP(6+j*.72f,-48+j*1.25f,0x6a6458);BP(6-j*.4f,-48+j*.8f,0x6a6458);}for(int j=-1;j<2;j++)for(int i=-1;i<2;i++)BP(6+i,-51+j,0xfff2c0);
   /* Harmen at the helm */for(int j=0;j<9;j++)for(float i=-2.5f;i<3;i+=.5f)BP(-1+i,-19+j,0xe0b040);for(int j=0;j<5;j++)for(float i=-2;i<2.5f;i+=.5f)BP(-1+i,-24+j,j<2?0xe0b040:j==2?0xd89a6c:0xe8e4d8);}}
 for(int i=0;i<90;i++){float y=fmodf(hf(i,1)*210+q*230,210),x=fmodf(hf(i,2)*280+y*.5f+q*60,280)-20;if(y<200){put(x,y,0x5f8aa6);put(x-.5f,y-1,0x3a5c82);put(x+.5f,y+1,0x3a5c82);}}
 }
