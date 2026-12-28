/* kijk.c - the window into Glovia's hut for error.blue/glovia: the same C as on the FunKey S (tools/erroroffline/app.c), without its sound, letters and day. The page gives it how the hut
 * stands (the save), the hour, the settings that he is just trying, and draws the picture without the bars. No font is loaded, so no word can appear in it.  Build: tools/glovia/build.sh */
#include "../erroroffline/app.c"
/* minute of the day, day since 1 January 2000, weather 0 sun 1 grey 2 rain 3 wind 4 snow (-1: as the hut knows), degrees */
EXP(kijk) void kijk(int day,float minute,int w,int temp,int n){init();if(n>0)load(n);start();clockday=day;tell(minute,-1,w<0?0:w,temp);osnd=0;bgs=P_NONE;greet=-1;hi=-1;menu=0;obri=1;}
/* a picture of the hut; her clothes are always the ones that are set now */
EXP(beeld) u8*beeld(float dt){int b=obri;obri=1;osnd=0;osay=0;hi=-1;klq=-1;khint=9;menu=0;app=-1;act=-1;next=-2;iris=1.2f;bgs=P_NONE;tick(dt,-1);obri=b;return frame_();}
/* he taps the floor: she goes there */
EXP(loop) void loop_(int x,int y){mkx=cl(cam+x,44,RW-44);mky=cl(y,170,198);}
/* only her, twice as big, for choosing clothes: 100 x 170 of the frame, from the left upper corner */
EXP(pas) u8*pas(float t,float dt){ot+=dt;for(int y=0;y<H;y++)for(int x=0;x<W;x++){float d=((x-50)*(x-50)*1.4f+(y-76)*(y-76))/3400.f;put(x,y,y>146?rp(BRK,7,3.2f-(y-146)*.05f+(ns(x*.09f,y*.8f)-.5f),x,y):rp(BRK,7,1.0f+3.0f*expf(-d)+((y%15)==0?-1:0),x,y));}
 for(int j=-5;j<=5;j++)for(int i=-26;i<=26;i++)if(i*i/676.f+j*j/25.f<1&&((i+j)&1))put(50+i,156+j,0x1a1018);
 float c=fmodf(t,6);sit=arm=0;ncap=0;sway=.5f*sinf(ot*1.4f);glovia(0,0,c>3.6f&&c<5.1f?(c-3.6f)/1.5f:-1,c<1.4f&&t<2,fmodf(ot,3.7f)<.13f,0,0);sway=0;blit(50-72,156-132,2,0,0,0);return frame_();}
