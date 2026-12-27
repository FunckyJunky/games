/* made by pipe/klets.py from assets/klets.json */
#define NKL 40
enum{KC_NIET,KC_VUUR,KC_STIL,KC_LICHT,KC_DONKER,KC_KRANT,KC_HELDER,KC_DRUK,KC_WINTER,KC_BOOM};
enum{KD_NIET,KD_HOOG,KD_LIED,KD_UIT,KD_AAN,KD_DANS,KD_KRANT,KD_RAAM,KD_THEE,KD_STIL,KD_MEER,KD_PAUZE,KD_BANK,KD_DRAAI};
typedef struct{const char*t[3][2];u8 s,als,a[2];signed char na[2];short rust;u8 doe,licht;}Kl;
static const Kl KLQ[NKL]={
{{{"Heb je het warm genoeg?",0},{"Mooi. Ik ook.",0},{"Dan gooi ik er een blok op.",0}},31,1,{1,0},{-1,-1},2,1,0},
{{{"Zal ik muziek opzetten?",0},{"Goed! Deze is mooi.",0},{"Stilte is ook muziek.",0}},31,2,{0,2},{-1,-1},1,1,0},
{{{"Zal ik het licht uitdoen?",0},{"Welterusten, lampen!",0},{"Dan blijft het gezellig.",0}},24,3,{0,3},{-1,-1},1,1,0},
{{{"Zal ik de lampen weer aandoen?",0},{"Tada! Daar gaan we.",0},{"Het donker is ook lekker.",0}},31,4,{0,4},{-1,-1},0,1,0},
{{{"Zal ik voor je dansen?",0},{"Let op mijn voeten!",0},{"Jammer. Ik had geoefend.",0}},14,0,{0,5},{-1,-1},2,1,0},
{{{"Zal ik de krant voorlezen?",0},{"Ik pak hem even.",0},{"Goed. Het nieuws loopt niet weg.",0}},7,5,{0,6},{-1,-1},1,1,0},
{{{"Zullen we naar de sterren kijken?",0},{"Kom mee naar het raam!",0},{"Ze wachten wel op ons.",0}},24,6,{0,7},{-1,-1},2,1,0},
{{{"Lust je ook thee?",0},{"Ik schenk in.",0},{"Dan drink ik die van jou.",0}},31,0,{0,8},{-1,8},2,1,0},
{{{"Een koekje erbij?",0},{"Eentje. Goed, twee.",0},{"Meer voor mij!",0}},0,0,{0,0},{-1,-1},0,1,0},
{{{"Zal ik even stil zijn?",0},{"Ik zeg niks meer. Echt niet.",0},{"Gelukkig. Ik heb nog","zoveel te zeggen."}},31,7,{0,9},{-1,-1},3,1,0},
{{{"Heb je vandaag al gelachen?",0},{"Mooi. Dat telt dubbel.",0},{"Wat is groen en springt?","Een erwt met haast!"}},28,0,{0,0},{-1,-1},3,0,1},
{{{"Ben je vandaag buiten geweest?",0},{"Ik ruik de zee aan je jas.",0},{"Morgen dan. De zee blijft.",0}},12,0,{0,0},{-1,-1},2,0,0},
{{{"Heb je lekker geslapen?",0},{"Dat zie ik. Je haar ook.",0},{"Dan doen we vandaag zachtjes.",0}},3,0,{0,0},{-1,-1},1,0,0},
{{{"Heb je al iets gegeten?",0},{"Was het lekker? Vast wel.",0},{"Pak maar wat. Ik pas op het vuur.",0}},14,0,{0,0},{-1,-1},2,0,0},
{{{"Denk je nu aan je werk?",0},{"Leg het even bij de deur.",0},{"Goed zo. Hier is geen werk.",0}},31,0,{0,0},{-1,-1},4,0,0},
{{{"Hou je van regen?",0},{"Ik ook. Vooral van binnenuit.",0},{"Het dak ook niet.",0}},31,0,{0,0},{-1,-1},60,0,1},
{{{"Geloof je in geesten?",0},{"Ik ook. Er woont er een in de klok.",0},{"Zeg dat maar niet te hard.",0}},24,0,{0,0},{-1,-1},60,0,1},
{{{"Zou je op een boot willen wonen?",0},{"Dan word ik de kapitein.",0},{"Harmen ook niet.","Hij wordt zeeziek."}},31,0,{0,0},{-1,-1},60,0,1},
{{{"Ben jij een ochtendmens?",0},{"Dan zet jij de koffie.",0},{"Dan praat ik wat zachter.",0}},31,0,{0,0},{-1,-1},60,0,1},
{{{"Kun je goed koken?",0},{"Dan kom ik eten!",0},{"Ik brand zelfs water aan.",0}},31,0,{0,0},{-1,-1},60,0,1},
{{{"Zou jij een kat willen?",0},{"De mijne is te huur.",0},{"Hij heeft je gehoord, hoor.",0}},31,0,{0,0},{-1,-1},60,0,1},
{{{"Mis je iemand vandaag?",0},{"Stuur een berichtje. Dat helpt.",0},{"Dan is iedereen dichtbij.",0}},31,0,{0,0},{-1,-1},7,0,0},
{{{"Is het druk in je hoofd?",0},{"Adem even mee. In... en uit.",0},{"Heerlijk. Een leeg strand.",0}},31,0,{0,0},{-1,-1},3,0,0},
{{{"Heb je vandaag iets gemaakt?",0},{"Trots op je! Bewaar het goed.",0},{"Niks doen is ook een kunst.",0}},28,0,{0,0},{-1,-1},3,0,1},
{{{"Zing jij onder de douche?",0},{"Ha! Ik wist het!",0},{"Probeer het eens.","Daar klinkt alles beter."}},31,0,{0,0},{-1,-1},60,0,1},
{{{"Zal ik je een geheim vertellen?",0},{"Harmen breit. Mutsen.","Niet doorvertellen."},{"Goed. Dan bewaar ik het nog.",0}},31,0,{0,0},{-1,-1},60,1,0},
{{{"Vind jij Harmen ook","een brombeer?"},{"Dat ga ik hem vertellen!",0},{"Dan ken je hem nog niet lang.",0}},31,0,{0,0},{-1,-1},60,0,1},
{{{"Zou je willen vliegen?",0},{"Ik hou je jas wel vast.",0},{"Slim. Meeuwen zijn zo jaloers.",0}},31,0,{0,0},{-1,-1},60,0,1},
{{{"Kun je een geheim bewaren?",0},{"Mooi. Dan vraag ik later iets.",0},{"Eerlijk. Dat is ook wat waard.",0}},31,0,{0,0},{-1,25},60,0,1},
{{{"Heb je zin in morgen?",0},{"Dan zit ik vast klaar.",0},{"Dan maken we er iets kleins van.",0}},24,0,{0,0},{-1,-1},3,0,0},
{{{"Ben je moe?",0},{"Kruip maar onder de deken.",0},{"Dan blijven we nog even op.",0}},24,0,{0,12},{-1,-1},2,0,0},
{{{"Ligt je telefoon ver weg?",0},{"Wat rustig, h\205?",0},{"Leg hem eens op zijn buik.",0}},31,0,{0,0},{-1,-1},7,0,0},
{{{"Hou jij van sneeuw?",0},{"Dan bouwen we een","sneeuw-Harmen."},{"Ik heb nog sokken voor je.",0}},31,8,{0,0},{-1,-1},60,0,1},
{{{"Mag de boom nog even blijven?",0},{"Joepie! De kat is ook blij.",0},{"Nog een paar dagen. Toe?",0}},31,9,{0,0},{-1,-1},60,1,0},
{{{"Vind je het hier gezellig?",0},{"Daar word ik rood van.",0},{"Wacht, ik schud de kussens op!",0}},31,0,{0,0},{-1,-1},14,0,1},
{{{"Zal ik mijn haar anders doen?",0},{"Kies maar, in de opties!",0},{"Dan blijft het lekker zo.",0}},31,0,{0,0},{-1,-1},30,1,0},
{{{"Heb je vandaag iemand geholpen?",0},{"Ik klap. Hoor je het?",0},{"Morgen is er weer een kans.",0}},28,0,{0,0},{-1,-1},4,0,1},
{{{"Speel jij een instrument?",0},{"Dan beginnen we een band!",0},{"Ik speel triangel. Soms raak.",0}},31,0,{0,0},{-1,-1},60,0,1},
{{{"Zullen we nog even kletsen?",0},{"Fijn! Ik weet er nog een.",0},{"Goed. Dan zijn we samen stil.",0}},31,7,{11,10},{-1,-1},0,1,0},
{{{"Heb je nu iets te vieren?",0},{"Gefeliciteerd! Ik doe een rondje!",0},{"Dan vieren we gewoon vandaag.",0}},31,0,{0,13},{-1,-1},14,0,1}};
static const char*KLX[4][2]={{"L is ja, en R is nee.",0},{"O! Vorige keer zei je nog nee.",0},{"O! Vorige keer zei je nog ja.",0},{"Geeft niet. Ik vraag","het later nog eens."}};
static const float KLA[]={0.300f,2.060f,3.914f,5.617f,7.264f,9.747f,12.073f,13.839f,15.758f,17.458f,19.507f,21.540f,23.753f,25.299f,26.816f,29.259f,31.131f,32.508f,34.843f,36.938f,38.577f,40.425f,41.832f,43.115f,44.977f,46.882f,49.183f,50.683f,52.511f,54.877f,58.070f,59.960f,62.019f,65.909f,67.941f,70.160f,72.540f,74.251f,76.631f,78.781f,80.501f,82.691f,84.848f,86.653f,88.413f,90.918f,92.700f,95.328f,97.107f,99.140f,101.852f,103.745f,105.789f,107.688f,110.999f,112.719f,114.374f,116.295f,117.730f,119.220f,121.443f,123.065f,124.698f,126.486f,128.304f,130.696f,132.618f,134.553f,139.706f,142.576f,144.470f,146.858f,148.951f,151.331f,153.372f,156.334f,158.274f,161.768f,163.988f,166.346f,168.142f,169.972f,171.768f,173.512f,176.302f,178.373f,180.928f,183.569f,185.112f,187.011f,189.037f,190.235f,192.044f,193.830f,195.741f,197.325f,199.015f,201.151f,203.273f,205.059f,207.404f,209.834f,212.357f,213.995f,215.951f,218.033f,219.851f,221.812f,223.488f,225.541f,227.482f,229.390f,231.131f,232.916f,235.468f,237.218f,239.558f,242.055f,243.799f,246.586f,248.583f,251.184f,253.643f,256.164f,258.661f,259.530f,260.329f},KLL[]={1.460f,1.554f,1.403f,1.347f,2.183f,2.026f,1.466f,1.620f,1.400f,1.749f,1.733f,1.913f,1.245f,1.217f,2.144f,1.572f,1.077f,2.035f,1.795f,1.339f,1.548f,1.107f,0.983f,1.562f,1.605f,2.001f,1.200f,1.528f,2.066f,2.893f,1.590f,1.759f,3.591f,1.731f,1.919f,2.080f,1.411f,2.080f,1.849f,1.420f,1.890f,1.857f,1.505f,1.460f,2.205f,1.482f,2.328f,1.479f,1.733f,2.412f,1.592f,1.745f,1.599f,3.011f,1.420f,1.356f,1.620f,1.135f,1.190f,1.923f,1.322f,1.332f,1.488f,1.519f,2.092f,1.622f,1.636f,4.853f,2.570f,1.593f,2.089f,1.792f,2.080f,1.741f,2.662f,1.639f,3.194f,1.920f,2.058f,1.496f,1.530f,1.497f,1.443f,2.490f,1.771f,2.255f,2.341f,1.243f,1.599f,1.727f,0.898f,1.509f,1.486f,1.611f,1.284f,1.390f,1.836f,1.822f,1.486f,2.045f,2.130f,2.223f,1.338f,1.656f,1.782f,1.517f,1.661f,1.376f,1.753f,1.641f,1.608f,1.441f,1.485f,2.252f,1.450f,2.040f,2.197f,1.444f,2.487f,1.697f,2.301f,2.159f,2.221f,2.197f,0.569f,0.499f,2.725f};
