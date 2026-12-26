/* vraag.h - the morning talk: Glovia asks out loud, you choose in a little picture, she writes it down and answers.
 * Seven questions (the last one is new every day), then a card of your day with the week under it. */
#define QN 7
enum{Q_ASK,Q_WRITE,Q_REACT};
typedef struct{int date;signed char v[QN];}Hist;
static Hist hist[7];                       /* 0 = today; the days before it, newest first */
static int qstep=0,qph=0,qv[QN]={6,0,0,3,0,0,0},qpop=0,qsaid=-1;static float qt=0,qpt=0,qwob=0,qcard=0;
static const u8 QM[QN]={11,3,5,6,3,6,3};
static const int QR[QN]={6,9,12,15,18,21,0};
static void voxf(int i);
static const char*QT_[QN-1][2]={{"Hoe heb je geslapen?",0},{"Heb je gedroomd?",0},{"En welk weer is het","in je hoofd?"},{"Hoe vol is je lampje?",0},{"Ga je vandaag","naar buiten?"},{"En waar heb je zin in?",0}};
static const char*QA[QN-1][6]={{0},{"iets moois","iets raars","niets"},{"zon","half zon","bewolkt","regen","storm"},{"bijna leeg","een beetje","half","genoeg","bijna vol","helemaal vol"},{"ja!","nee, binnen","misschien"},{"iets maken","iets nieuws","rust","muziek","bewegen","mensen zien"}};
static const char*QS_[5]={"heel slecht","onrustig","ging wel","lekker","als een roosje"};
static const char*QW[QN]={"Slaap","Droom","Hoofd","Lampje","Buiten","Zin in",DAY_QTAG};
static const char*QRT[21][2]={{"Ach... dan doen we","vandaag zachtjes aan."},{"Dat is best ok\x80.",0},{"Als een roosje!","Mooi zo."},{"Oooh.","Bewaar hem goed."},{"Dat zijn de beste.",0},{"Dan had je hoofd","vrij vannacht."},{"Zon!","Ik schuif naast je."},{"Wolken drijven ook","weer over."},{"Kom maar onder","mijn paraplu."},{"Een klein vlammetje.","Ook goed."},{"Daar kun je een dag","op branden."},{"Zo!","Jij geeft licht!"},{"Neem je een schelp","voor me mee?"},{"Dan blijven we","lekker binnen."},{"We kijken eerst","wat de wind doet."},{"Maken!","Ik pak de lijm."},{"Nieuws!","Jij leest, ik schrik."},{"Rustig. Ik ben er","al stil van."},{"Muziek! Harder!",0},{"Bewegen! Wie er het","eerst bij de dijk is!"},{"Mensen!","Doe ze de groetjes."}};
static int qreact(int s,int v){switch(s){case 0:return v<4?0:v<8?1:2;case 1:return 3+v;case 2:return v==0?6:v<3?7:8;case 3:return v<2?9:v<4?10:11;case 4:return 12+v;case 5:return 15+v;}return -1;}
static const char*qlabel(int s,int v){return s==0?QS_[v<2?0:v<4?1:v<7?2:v<9?3:4]:s==6?DAY_QA[v]:QA[s][v];}
