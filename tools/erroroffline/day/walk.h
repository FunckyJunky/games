/* the place of today's sound walk: a cloud forest in Costa Rica at one in the night, with tree frogs and fireflies */
static const u32 JUN[9]={0x040a10,0x08141a,0x0e2226,0x163430,0x204a3a,0x306444,0x4a8250,0x72a25c,0xa8c878};
static void leaf(float x,float y,float a,float len,float wd,float v){float ca=cosf(a),sa=sinf(a);for(float s=0;s<1;s+=.92f/len){float w=wd*sinf(3.1416f*powf(s,.75f));for(float e=-w;e<=w;e+=.92f){float X=x+ca*s*len-sa*e,Y=y+sa*s*len+ca*e+s*s*len*.16f;if(X<0||X>=W||Y<0||Y>=202)continue;float k=v+(fabsf(e)<.7f?1.6f:e<0?.8f:-.5f)+(((int)(s*len*.35f+fabsf(e)*.5f))%3==0?-.5f:0);put(X,Y,rp(JUN,9,k,(int)X,(int)Y));}}}
static void frog(float x,float y,int k,float ph,u32 a,u32 b){float br=.6f*sinf(ot*2.6f+ph),call=fmodf(ot*.55f+ph,1);PX=put;pl(x-5*k,y+k,x-8*k,y+4*k,k,b);pl(x-8*k,y+4*k,x-3*k,y+4*k,k,b);po(x,y+k*.5f,6*k,3.6f*k+br,mix(a,0xffffff,.35f),a,b);po(x+5*k,y-2*k,3.6f*k,3*k,mix(a,0xffffff,.35f),a,b);if(call<.42f)po(x+7*k,y+1.4f*k,(1+3.2f*sinf(call*7.4f))*k,(1+2.6f*sinf(call*7.4f))*k,0xfff0c0,0xf0d890,0xc0a860);pl(x+4*k,y+2*k,x+7*k,y+4.4f*k,k,b);pb(x+7*k,y+4*k,3*k,k,0xf08030);pb(x-9*k,y+4*k,3*k,k,0xf08030);po(x+6*k,y-4.4f*k,1.8f*k,1.8f*k,0xff6a50,0xd8302c,0x8a1a1a);pb(x+6*k-.5f,y-5.4f*k,k*.7f,2.4f*k,0x140a0a);}
static void walk_draw(void){float q=floorf(ot*12)/12;static u8 bg_[202][W][3];static float bq_=-9;if(fabsf(ot-bq_)>.16f||bq_>ot){bq_=ot;
 for(int y=0;y<202;y+=2)for(int x=0;x<W;x+=2){float d=sqrtf((x-168)*(x-168)+(y-34)*(y-34));float v=.8f+3.0f*expf(-d/52.f)+2.6f*(fbm(x*.014f+q*.035f,y*.035f)-.42f)+(d<13?4.6f:0);PUT2(NAV,8,v);}
 /* far trunks in the mist, layer behind layer */
 for(int L=0;L<3;L++){for(int k=0;k<5+L;k++){int x=hf(k,L*7+2)*250-6,w=5+L*4+h2(k,L)%4;for(int y=0;y<190;y++){float mist=fbm(x*.02f+q*(.05f+.02f*L),y*.03f+L*4);int c0=x+(int)(3*sinf(y*.03f+k));for(int i=0;i<w;i++){float v=1.9f-L*.55f+(i<2?1.5f-.2f*L:0)+(ns(i*.4f+k*9,y*.12f)-.5f)*1.4f;if((B4[y&3][(c0+i)&3]+.5f)/16<(mist-.36f)*2.6f)continue;put(c0+i,y,L<1?rp(NAV,8,v,c0+i,y):rp(JUN,9,v+.5f,c0+i,y));}}}
  for(int y=78+L*30;y<120+L*34&&y<202;y+=2)for(int x=0;x<W;x+=2){float n=fbm(x*.017f+q*(.09f+.04f*L)+L*5,y*.05f+L*3);if(n>.5f)for(int e=0;e<4;e++){int X=x+(e&1),Y=y+(e>>1);if(Y<202&&(B4[Y&3][X&3]+.5f)/16<(n-.5f)*2.4f)put(X,Y,L==2?0x274064:0x3a5c82);}}}
 memcpy(bg_,fb,sizeof bg_);}else memcpy(fb,bg_,sizeof bg_);
 /* lianas and wet leaves in front */
 for(int k=0;k<4;k++){float x=30+k*58;for(int y=0;y<92+20*sinf(k*3.f);y++){float X=x+16*sinf(y*.025f+k*2)+1.2f*sinf(q*.7f+k);put(X,y,0x08141a);put(X+1,y,0x204a3a);if(y%13==k)leaf(X,y,(y&1)?.5f:2.6f,9,3,3);}}
 float sw=.03f*sinf(q*.8f);leaf(-14,30,.35f+sw,88,17,2.6f);leaf(-10,-6,.75f-sw,84,15,1.8f);leaf(250,70,2.75f+sw,96,18,2.5f);leaf(246,16,2.4f-sw,78,14,1.7f);leaf(-12,196,-.38f+sw,112,20,3.7f);leaf(252,206,3.58f-sw,104,19,3.5f);
 for(int k=0;k<9;k++)leaf(20+k*27,214,-1.9f+hf(k,3)*.75f+sw,42+hf(k,5)*22,7,2.3f+hf(k,6));
 /* branch with the choir */
 for(int x=22;x<222;x++){float y=134+7*sinf(x*.021f)+.02f*x;for(int j=0;j<8;j++)put(x,y+j,rp(PTH,8,(j<2?4.6f:2.6f-j*.25f)+(ns(x*.2f,j*.8f)-.5f)*2,x,(int)y+j));if(hf(x,9)>.6f)for(int j=0;j<2+hf(x,2)*5;j++)put(x,y-1+(hf(x,4)>.5f?-j:8+j),JUN[4+(x+j)%3]);}
 #define BY(x) (134+7*sinf((x)*.021f)+.02f*(x))
 frog(98,BY(98)-13,3,0,0x6ac84a,0x2f7a3a);frog(152,BY(152)-5,1,.37f,0x58b8a0,0x2a6a6a);frog(62,BY(62)-9,2,.7f,0xd8c048,0x8a7a2a);frog(200,BY(200)-9,2,.15f,0x7ad058,0x3a803a);
 #undef BY
 /* fireflies */
 for(int i=0;i<15;i++){float a=q*(.2f+.2f*hf(i,1))+i*2.4f,X=120+(hf(i,2)-.5f)*210+18*sinf(a*1.3f),Y=104+(hf(i,3)-.5f)*130+12*cosf(a);float l=sinf(ot*(1.1f+hf(i,4))+i*3);if(l>.1f){glow(X,Y,4+5*l,0xe8f068,.55f*l);rect(X,Y,2,1,0xfbffc0);}}
 /* drops: from the leaf tips into a pool */
 for(int i=0;i<8;i++){float a=fmodf(ot*(.5f+.2f*hf(i,1))+hf(i,2),1),X=26+i*27;float Y=70+hf(i,5)*30+a*a*130;if(Y<196){rect(X,Y,1,3,0xa6cdd2);}if(a>.9f)for(int e=-4;e<=4;e+=2)put(X+e,196-abs(e)/2,0xa6cdd2);}}
