/* bake.c: Glovia's own hut (tools/erroroffline), drawn once on a computer for the mini board: bake.sh runs it.
 * out/<season><light>.raw = 24 pictures (two seconds, 12 a second) of the whole room, 886x202 rgb; .lum = how the light falls on her, every 4 pixels.
 * The flicker of the fire on the walls stands still (bake.sh takes it out of litpx), the board gives that back by itself. */
#include "app_still.c"
static u8 P_[RH][RW][3];
int main(int c,char**v){FILE*f=fopen(v[1],"rb");if(!f||!fread(blob,1,D_LEN,f))return 1;fclose(f);init();char b[300];
 static const int DAY_[2]={0,41};static const float MIN_[3]={720,1150,1430};
 for(int s=0;s<2;s++)for(int l=0;l<3;l++){
  clockday=DAY_NUM+DAY_[s];tell(MIN_[l],-1,WX_GREY,9);start();for(int i=0;i<5;i++)rw_[i]=rn_[i]=i==4?0:l==2&&i?0:1;tooi();iris=1;gx=440;
  snprintf(b,sizeof b,"%s/%d%d.raw",v[2],s,l);f=fopen(b,"wb");
  for(int k=0;k<24;k++){ot=2.f*3+k/12.f;for(int x=0;;x+=200){cam=cl(x,0,RW-W);room();for(int y=0;y<RH;y++)memcpy(P_[y][(int)cam],fb[y],W*3);if(cam>=RW-W)break;}fwrite(P_,1,sizeof P_,f);}
  fclose(f);snprintf(b,sizeof b,"%s/%d%d.lum",v[2],s,l);f=fopen(b,"wb");
  for(int y=0;y<RH;y+=4)for(int x=0;x<RW;x+=4){float L[3];litpx(0,y,x,L);for(int k=0;k<3;k++){int q=(.38f+L[k]*.80f)*100;u8 o=q>255?255:q;fwrite(&o,1,1,f);}}
  fclose(f);}
 return 0;}
