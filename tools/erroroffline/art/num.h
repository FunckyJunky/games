static int numw(int v){char s[12];sprintf(s,"%d",v);return tlen(s,2);}
static int num(int v,int x,int y,u32 c,float p,int d){char s[12];(void)d;sprintf(s,"%d",v);title(s,2,x,y,c,p);return x+tlen(s,2);}
