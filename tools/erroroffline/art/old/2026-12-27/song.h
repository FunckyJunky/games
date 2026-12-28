/* the picture under the song of today: sun, one shower, a rainbow and a red umbrella. song_draw(t), t = seconds in the song */
static void song_draw(float t){float c=LY[2].a,r=LY[4].a;float rain=ss(c-9,c,t)*(1-.75f*ss(SOLEN-9,SOLEN-1,t)),bow=ss(r-2.5f,r+1.5f,t)*(1-ss(SOLEN-7,SOLEN-1,t));sunrain(t,rain,bow);dikewalk(t,1);
 float p=cl(ss(1,1.7f,t)-ss(LY[1].a-.6f,LY[1].a,t),0,1);title("derde kerstdag, zondag",1,-1,10,0xfff6da,p);title("Zon met",2,-1,26,0xfff6da,p);title("een buitje",2,-1,58,0xf6d858,p);
 p=cl(ss(c-.2f,c+.4f,t)-ss(LY[3].a,LY[3].a+.6f,t),0,1);title("9 graden, windkracht 5",1,-1,6,0xfff6da,p);p=ss(SOLEN-7,SOLEN-6,t)*(1-ss(SOLEN-1.4f,SOLEN-.6f,t));title("en morgen weer een ander",1,-1,8,0xfff6da,p);}
