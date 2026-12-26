/* pictures in the paper: paper_pic(k) paints the whole screen; the paper prints a strip of it (120 by 62, half size) in ink. PICY = where the strip starts */
static const int PICY[]={16,14};
static void paper_pic(int k){if(k==0){OLD=0;scene(20,.4f,.95f);}else fuji(5);}
/* the picture of the sliding puzzle: the part x 52..231, y 18..197 is used */
static void slide_draw(void){OLD=0;scene(15,.4f,1.0f);}
