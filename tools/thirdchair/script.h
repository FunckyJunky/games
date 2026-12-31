/* script.h - the whole story as a list of small steps.  Every step knows its own goal line and its own help, so the screen can always say what to do */
enum { K_DAY, K_MOOD, K_SONG, K_ACT, K_PUT, K_CAM, K_VO, K_SAY, K_TALK, K_PICK, K_MEAN, K_MAKE, K_PAIRS, K_CHAT, K_CELL, K_WALK, K_OVER, K_STORM, K_FIND, K_ASK, K_NEW, K_FACE, K_NEWSAY, K_SERVE, K_DARK, K_FIN };
enum { S_P, S_W, S_B, S_T, S_YOU, S_NONE };                        /* who speaks: the order of voices.h is P W B T */
enum { A_O = 1, A_K = 2, A_P = 4, A_KO = 8, A_KK = 16, A_W = 32, A_CH = 64 };
enum { CM_WIDE, CM_O, CM_K, CM_P, CM_TO, CM_TK, CM_KIDS, CM_DINE, CM_TITLE };
enum { AC_NONE, AC_OPEN, AC_PUSH, AC_NO, AC_HAPPY, AC_SLEEP, AC_BIG, AC_SELF, AC_YOU, AC_WAVE, AC_AWAY, AC_ANGRY, AC_SAD, AC_DRINK };     /* what the hands do */
typedef struct { uint8_t k; int8_t who; int16_t v; const char *t, *goal, *help; int8_t w[9]; int8_t a[8][5]; int8_t th, act, n; } Step;
#define X_ C_END
#define WD(...) .w = { __VA_ARGS__, X_ }
#define VOICE(id) { .k = K_VO, .v = id }
#define SAY(who_, s) { .k = K_SAY, .who = who_, .t = s }
#define DAY(n_, a_, b_) { .k = K_DAY, .v = n_, .t = a_, .goal = b_ }
#define MOOD(m) { .k = K_MOOD, .v = m }
#define SONG(s, b) { .k = K_SONG, .v = s, .n = b }
#define ACT(m) { .k = K_ACT, .v = m }
#define PUT(...) { .k = K_PUT, WD(__VA_ARGS__) }
#define CAMR(c) { .k = K_CAM, .v = c }
#define FACE(o, k_) { .k = K_FACE, .v = o, .n = k_ }
#define TALK(l, th_, act_, s, ...) { .k = K_TALK, .who = l, .th = th_, .act = act_, .t = s, WD(__VA_ARGS__) }
#define PICK(l, ans, g, h, ...) { .k = K_PICK, .who = l, .v = ans, .goal = g, .help = h, WD(__VA_ARGS__) }
#define MEAN(l, c, o1, o2, o3, g, h) { .k = K_MEAN, .who = l, .v = c, .goal = g, .help = h, WD(o1, o2, o3) }
#define ANS(...) { __VA_ARGS__, X_ }
#define CH0_ 0
static const Step ST[] = {
/* ------------------------------------------------ day 1 */
#define ST_DAY1 0
DAY(1, "Day 1", "The chair"), MOOD(0), SONG(SG_NIGHT, 66), ACT(A_P), PUT(TH_NONE), CAMR(CM_P),
VOICE(V_a1), SAY(S_YOU, "I only came to bring the chair."), VOICE(V_a2), SONG(SG_MORN, 92), ACT(A_P | A_O), CAMR(CM_O), VOICE(V_a3),
SAY(S_P, "Her language is round. Every word she says, you see on a stone. Watch her eyes, and listen."), PUT(TH_WATER, TH_FISH, TH_STONE),
TALK(L_O, TH_WATER, 0, "She looks at the water.", C_WATER), TALK(L_O, TH_FISH, 0, "She looks at the fish.", C_FISH), TALK(L_O, TH_STONE, 0, "She looks at the stone.", C_STONE),
PICK(L_O, TH_FISH, "Give her what she says", "She said this word before. She looked at one thing then. Choose that thing with the arrows and give it with A. Press X to hear her again.", C_FISH),
PICK(L_O, TH_STONE, "Give her what she says", "This is a different word. Which thing did she look at when she said it? Choose it with the arrows. A gives it.", C_STONE),
SAY(S_P, "Yes. She eats stones. Do not ask."),
TALK(L_O, 0, AC_OPEN, "She holds her hand open.", C_FISH, C_HAND), TALK(L_O, 0, AC_OPEN, "Her hand is still empty.", C_WATER, C_HAND),
MEAN(L_O, C_HAND, C_SLEEP, C_SUN, C_BIG, "What does the word mean?", "She said two words. One is a thing on the table. The other word is new, and she holds her hand open. What does she want from you?"),
PICK(L_O, TH_WATER, "Give her what she wants", "You know both words now. One is: give. The other is the thing she wants. Choose the thing with the arrows, and press A.", C_HAND, C_WATER),
SAY(S_P, "She may have my lunch too. It is a very good leaf."),
TALK(L_O, TH_TREE, AC_NO, "She pushes the leaf away.", C_NO), TALK(L_O, TH_STONE, AC_NO, "She has had enough stones.", C_STONE, C_NO),
MEAN(L_O, C_NO, C_GOOD, C_FISH, C_CHILD, "What does the word mean?", "She says this word when she does not want something. She turns her head away."),
TALK(L_O, TH_WATER, AC_HAPPY, "She drinks, and she smiles.", C_WATER, C_GOOD),
MEAN(L_O, C_GOOD, C_FIRE, C_NO, C_SLEEP, "What does the word mean?", "She drinks the water, she smiles, and she says: water, and one new word. How is the water?"),
PICK(L_O, TH_FISH, "What does she want?", "Read all the words. One thing she does not want: the word NO stands next to it. The other thing she does want.", C_STONE, C_NO, C_HAND, C_FISH),
TALK(L_O, TH_STONE, AC_PUSH, "She puts a stone in front of you. It is a present.", C_HAND, C_STONE), VOICE(V_a4), SAY(S_YOU, "One word, and it goes both ways."),
SAY(S_P, "You may talk with her now, if you like. She loves small talk."), { .k = K_CHAT, .who = L_O }, VOICE(V_a5),
/* ------------------------------------------------ day 2 */
DAY(2, "Day 2", "The fast one"), MOOD(1), SONG(SG_KRIT, 116), ACT(A_P | A_K), PUT(TH_FIRE, TH_WATER, TH_FISH, TH_STONE), CAMR(CM_K), VOICE(V_b1),
SAY(S_P, "His language is all lines and corners. New words, new stones. Listen."),
TALK(L_K, TH_FIRE, 0, "He looks at the fire.", C_FIRE), TALK(L_K, TH_FISH, 0, "He looks at the fish.", C_FISH), TALK(L_K, TH_STONE, 0, "He looks at the stone.", C_STONE),
PICK(L_K, TH_FIRE, "Give him what he says", "He said this word before, and he looked at one thing. Choose that thing with the arrows, and press A. X: hear him again.", C_FIRE),
PICK(L_K, TH_STONE, "Give him what he says", "Which thing did he look at when he said this word? Choose it with the arrows, and press A.", C_STONE),
TALK(L_K, TH_FISH, AC_OPEN, "He wants to have it.", C_GIVE, C_FISH), TALK(L_K, TH_FISH, AC_PUSH, "It smells. He pushes it back to you.", C_TAKE, C_FISH),
MEAN(L_K, C_GIVE, C_TAKE, C_FIRE, C_GOOD, "He held his hand open. So?", "First he wanted the fish, and he said this word. What did he ask you to do?"),
MEAN(L_K, C_TAKE, C_GIVE, C_WATER, C_BIG, "He pushed it back. So?", "Then he pushed the fish to you, and he said this word. What did he ask you to do?"), VOICE(V_b2),
TALK(L_K, 0, AC_WAVE, "He waves. Pell comes nearer.", C_COME), MEAN(L_K, C_COME, C_SLEEP, C_NO, C_FIRE, "What does the word mean?", "He waves to Pell, and Pell comes nearer. What did he say to Pell?"),
TALK(L_K, 0, AC_NONE, "Now the same word, turned around.", C_GO), MEAN(L_K, C_GO, C_COME, C_GIVE, C_STONE, "Turned around! What is it?", "A Krit word that is turned around means the opposite. You know the word COME. What is the opposite of COME?"),
TALK(L_K, TH_FIRE, AC_HAPPY, "He warms his hands.", C_FIRE, C_GOOD), TALK(L_K, TH_FISH, AC_NO, "He holds his nose. Or something like a nose.", C_FISH, C_NO),
MEAN(L_K, C_GOOD, C_NO, C_BIG, C_GO, "What does he think of fire?", "He warms his hands and he looks happy. He says: fire, and one new word. How is the fire?"),
MEAN(L_K, C_NO, C_GOOD, C_COME, C_MANY, "And what about fish?", "He does not like the fish at all. He says: fish, and one new word."),
PICK(L_K, TH_STONE, "What does he want?", "Read all the words. One thing he does not want: NO stands next to it. The other thing he does want.", C_FIRE, C_NO, C_GIVE, C_STONE),
PICK(L_K, TH_WATER, "A new word! Which thing?", "You do not know the first word yet. But you know the words for fire, fish and stone, and it is none of those. So which thing is left?", C_WATER, C_GIVE),
ACT(A_P | A_O | A_K), CAMR(CM_WIDE), VOICE(V_b3), TALK(L_O, TH_WATER, AC_DRINK, "She drinks. She speaks to Tsk.", C_WATER, C_GOOD),
{ .k = K_MAKE, .who = L_K, .n = 2, .goal = "Say it to Tsk", .help = "Boluma said two words. Choose the stones with the same meaning in the language of Tsk. The arrows choose, A puts a stone down, B takes it back.", WD(C_WATER, C_GOOD), .a = { ANS(C_WATER, C_GOOD) } },
TALK(L_K, TH_WATER, AC_HAPPY, "He tries it. He says it back to her!", C_WATER, C_GOOD), VOICE(V_b4), TALK(L_K, TH_FISH, AC_NO, "Then he sees the fish.", C_FISH, C_NO),
{ .k = K_MAKE, .who = L_O, .n = 2, .goal = "Say it to Boluma", .help = "Now the other way. Tsk said two words. Choose the same two words in the round language of Boluma.", WD(C_FISH, C_NO), .a = { ANS(C_FISH, C_NO) } },
TALK(L_O, TH_FISH, AC_HAPPY, "About fish they will never agree.", C_FISH, C_GOOD), TALK(L_O, TH_FISH, AC_OPEN, "The fish is on his side. Her hand is open.", C_HAND, C_FISH),
{ .k = K_MAKE, .who = L_K, .n = 2, .goal = "What must Tsk do?", .help = "Her word goes both ways: give, or take. Tsk has the fish, and her hand is open. So what must Tsk do with the fish? Choose that word, and the fish.", WD(C_HAND, C_FISH), .a = { ANS(C_GIVE, C_FISH) } },
TALK(L_O, TH_WATER, AC_PUSH, "Now she pushes her water to him.", C_HAND, C_WATER),
{ .k = K_MAKE, .who = L_K, .n = 2, .goal = "The same word. And now?", .help = "She says the same word again. But now she pushes the water to Tsk. It is for him. So what must Tsk do with the water?", WD(C_HAND, C_WATER), .a = { ANS(C_TAKE, C_WATER) } },
TALK(L_K, TH_WATER, AC_HAPPY, "He takes it. He is very surprised.", C_GOOD), SAY(S_P, "The same word, and you looked at her hands to know which one. Good. Very good. Somebody should have... Never mind."), { .k = K_CHAT, .who = L_K },
/* ------------------------------------------------ day 3 */
DAY(3, "Day 3", "No word for that"), MOOD(1), SONG(SG_WORK, 88), ACT(A_P | A_O | A_K), PUT(TH_NONE), CAMR(CM_O),
TALK(L_O, 0, AC_SLEEP, "She closes three eyes and makes a big noise.", C_SLEEP), MEAN(L_O, C_SLEEP, C_WAR, C_STONE, C_GO, "What does the word mean?", "Her eyes were closed and she made a big, slow noise. What was she doing?"),
TALK(L_O, TH_NIGHT, 0, "She thinks of the night.", C_SUN, C_SLEEP), MEAN(L_O, C_SUN, C_FISH, C_HOUSE, C_NO, "Night: the ... sleeps", "She thinks of the night. She says: something sleeps. What sleeps when it is night?"),
TALK(L_O, TH_TREE, 0, "She thinks of a tree.", C_TREE), TALK(L_O, TH_FOREST, 0, "Now it is a forest.", C_TREE, C_MANY), MEAN(L_O, C_MANY, C_SLEEP, C_NO, C_WATER, "What does the word mean?", "First there was one tree. Then there was a forest. She used the word for tree again, with one new word. One tree is not a forest. What is a forest?"),
TALK(L_O, TH_HOUSE, 0, "She thinks of home.", C_HOUSE), TALK(L_O, TH_BIG, AC_BIG, "Her arms go wide. Very wide.", C_HOUSE, C_BIG), MEAN(L_O, C_BIG, C_FIRE, C_COME, C_NO, "What does the word mean?", "She talks about her house, and she opens her arms as wide as she can. What is her house like?"),
ACT(A_P | A_O | A_K | A_KO), CAMR(CM_TO), TALK(L_O, 0, AC_HAPPY, "Somebody was under the table.", C_CHILD), TALK(L_O, 0, AC_SELF, "She points to herself. She has more.", C_WE, C_CHILD, C_MANY),
MEAN(L_O, C_CHILD, C_SUN, C_STONE, C_WORD, "Who is under the table?", "A very small Oomu looks over the table. She looks proud. What is it?"), MEAN(L_O, C_WE, C_YOU, C_FISH, C_SLEEP, "And the other word?", "She points to herself and says: somebody has many children. Who has many children?"),
TALK(L_O, 0, AC_YOU, "Now she points to Tsk.", C_YOU), MEAN(L_O, C_YOU, C_WE, C_HOUSE, C_GOOD, "What does this word mean?", "First she pointed to herself. Now she points to somebody else."),
{ .k = K_PAIRS, .t = "Tsk listened. He writes the same words in his language.", WD(C_SLEEP, C_SUN, C_TREE, C_MANY), .goal = "New words: look at them", .help = "Left is the word of Boluma. Right is the word of Tsk. In the middle is the meaning. You know them all now. You can always see them again: MENU, and then: my words." },
{ .k = K_PAIRS, .t = "He knows more. He is showing off.", WD(C_HOUSE, C_BIG, C_CHILD, C_YOU), .goal = "New words: look at them", .help = "Left is the word of Boluma, right is the word of Tsk. In the middle is the meaning." },
TALK(L_K, 0, AC_SELF, "YOU, but turned around.", C_WE), MEAN(L_K, C_WE, C_YOU, C_WAR, C_TREE, "YOU, turned around. So?", "You just saw his word for YOU. This is the same word, turned around. In his language that means the opposite. What is the opposite of YOU?"),
CAMR(CM_K), TALK(L_K, TH_ICE, 0, "He thinks of his cold home. There is no word for it.", C_HOUSE), VOICE(V_c1),
{ .k = K_MAKE, .who = L_O, .n = 2, .th = TH_ICE, .t = "ice", .goal = "Build a word for ice", .help = "There is no word for ice. Say it with two words that you have. Think: what is ice made of? And how does it feel when you touch it?", .a = { ANS(C_WATER, C_STONE), ANS(C_WATER, C_SLEEP), ANS(C_STONE, C_SLEEP) } },
{ .k = K_VO, .v = V_c2, .n = 1 }, CAMR(CM_O), TALK(L_O, TH_STAR, 0, "She thinks of a small light in the night.", C_SUN),
{ .k = K_MAKE, .who = L_K, .n = 2, .th = TH_STAR, .t = "star", .goal = "Build a word for star", .help = "There is no word for star. A star is very small, and it gives light. What else gives light? And which word means: somebody very small?", .a = { ANS(C_SUN, C_CHILD), ANS(C_SUN, C_MANY), ANS(C_FIRE, C_CHILD), ANS(C_FIRE, C_MANY), ANS(C_SUN, C_STONE), ANS(C_FIRE, C_SUN) } },
TALK(L_K, TH_SHIP, 0, "He came here in something. It went over the water.", C_WE, C_COME),
{ .k = K_MAKE, .who = L_O, .n = 2, .th = TH_SHIP, .t = "ship", .goal = "Build a word for ship", .help = "There is no word for ship. You can live in a ship, and this house is not on land. So where is it? More than one answer is good.", .a = { ANS(C_HOUSE, C_WATER), ANS(C_HOUSE, C_GO), ANS(C_TREE, C_WATER), ANS(C_TREE, C_GO), ANS(C_WATER, C_GO), ANS(C_BIG, C_FISH) } },
MOOD(2), SONG(SG_MORN, 84), CAMR(CM_WIDE), TALK(L_O, 0, AC_YOU, "She has a question for Tsk.", C_YOU, C_CHILD),
{ .k = K_MAKE, .who = L_K, .n = 2, .goal = "Say it to Tsk", .help = "She asks Tsk about his children. Choose the same two words in his language. Look well: YOU and WE are the same stone, turned around.", WD(C_YOU, C_CHILD), .a = { ANS(C_YOU, C_CHILD) } },
ACT(A_P | A_O | A_K | A_KO | A_KK), CAMR(CM_KIDS), TALK(L_K, 0, AC_SELF, "Somebody else was under the table too.", C_WE, C_CHILD, C_MANY),
{ .k = K_MAKE, .who = L_O, .n = 3, .goal = "Say it to Boluma", .help = "Tsk talks about his children. There are three words. Say the same three words in the round language of Boluma.", WD(C_WE, C_CHILD, C_MANY), .a = { ANS(C_WE, C_CHILD, C_MANY) } },
PUT(TH_NONE, TH_TOY, TH_NONE), CAMR(CM_KIDS), TALK(L_O, 0, AC_HAPPY, "The children do not need an interpreter.", C_CHILD, C_GOOD), VOICE(V_c3), { .k = K_CHAT, .who = L_BOTH },
/* ------------------------------------------------ day 4: dinner */
DAY(4, "Day 4", "Dinner for two"), MOOD(2), SONG(SG_KRIT, 104), ACT(A_P | A_O | A_K), PUT(TH_FISH, TH_STONE, TH_TREE, TH_FIRE, TH_ICE, TH_STAR, TH_SHIP), CAMR(CM_WIDE), SAY(S_P, "Tonight they eat together. It was my idea. I am sorry about it already."),
SAY(S_P, "They will both order, at the same time. And listen well: they use the words that YOU built."),
{ .k = K_SERVE, .goal = "B: to Boluma    A: to Tsk", .help = "Left is the order of Boluma, right is the order of Tsk. Choose a thing with the left and right arrows. Press B to give it to Boluma, or A to give it to Tsk. Ice, star and ship: you built those words yesterday." },
CAMR(CM_TK), PUT(TH_NONE, TH_FISH, TH_NONE), TALK(L_K, TH_FISH, AC_DRINK, "Tsk closes five eyes, and tries the fish.", C_FISH), TALK(L_K, TH_FISH, AC_HAPPY, "Nobody speaks. Then:", C_FISH, C_GOOD), CAMR(CM_WIDE), ACT(A_P | A_O | A_K | A_KO | A_KK), PUT(TH_NONE), FACE(1, 1), CAMR(CM_KIDS), TALK(L_O, 0, AC_HAPPY, "Something loud comes out of her. It is a laugh.", C_GOOD, C_GOOD, C_GOOD), SAY(S_P, "They laughed. Did you hear that? Both of them!"),
TALK(L_O, 0, AC_OPEN, "It is late. She holds out a hand to the small Krit.", C_HAND, C_CHILD), SAY(S_NONE, "The children go out together. Tsk is asleep in his chair. He did not hear it."),
/* ------------------------------------------------ night: the cellar */
DAY(5, "That night", "The cellar"), MOOD(2), SONG(SG_CELL, 58), { .k = K_CELL, .v = 0 },
SAY(S_YOU, "Everybody sleeps. But there is a light under the cellar door."), { .k = K_WALK, .v = 1, .goal = "Walk to the light", .help = "You are in the cellar under the long hall. Walk to the right with the arrow button. Something shines there. Press A when you are next to it." }, VOICE(V_d1),
{ .k = K_WALK, .v = 2, .goal = "Find the broken stones", .help = "Walk to the right with the arrow button, to the next light. Press A when you are next to it. The old chairs can be read too: press A next to a chair." }, VOICE(V_d2),
{ .k = K_OVER, .v = C_SUN, .n = 0, .goal = "Put the halves together", .help = "The round half lies still. Move the straight half with the arrows until the two make one picture. The small arrow shows where to go." },
VOICE(V_d3), SAY(S_YOU, "A round half and a straight half. Together it is a sun!"),
{ .k = K_WALK, .v = 3, .goal = "Walk to the next light", .help = "Walk to the right with the arrow button, to the next light, and press A." },
{ .k = K_OVER, .v = C_HEART, .n = 1, .goal = "Put the halves together", .help = "Move the straight half with the arrows. It is turned the wrong way: press A to turn it. When it fits, it stays." },
MEAN(L_BOTH, C_HEART, C_FISH, C_WAR, C_HOUSE, "A new word! What is it?", "Now look at the whole picture, not at the halves. What do you see?"),
{ .k = K_OVER, .v = C_SONG, .n = 2, .goal = "Which half fits?", .help = "There are three straight halves now. Press B for another one. Turn it with A, and move it with the arrows. Only one makes a picture." },
MEAN(L_BOTH, C_SONG, C_TREE, C_STONE, C_TAKE, "A new word! What is it?", "Look at the whole picture. You see it on paper when somebody makes music."),
{ .k = K_WALK, .v = 4, .goal = "Walk to the next light", .help = "Walk to the right with the arrow button, to the next light, and press A." },
{ .k = K_OVER, .v = C_WORD, .n = 2, .goal = "Which half fits?", .help = "Press B for another straight half, A to turn it, and move it with the arrows. Only one of the three makes a picture." },
MEAN(L_BOTH, C_WORD, C_SUN, C_FISH, C_SLEEP, "A new word! What is it?", "It is an open mouth, and something comes out of it. What comes out of a mouth when you speak?"),
{ .k = K_OVER, .v = C_WAR, .n = 2, .goal = "Which half fits?", .help = "Press B for another straight half, A to turn it, and move it with the arrows. Only one of the three makes a picture." },
MEAN(L_BOTH, C_WAR, C_GOOD, C_WATER, C_CHILD, "A new word! What is it?", "A dark cloud with lightning. It is not about the weather. What is the worst thing between two peoples?"),
{ .k = K_WALK, .v = 5, .goal = "Go to the last door", .help = "Walk to the right with the arrow button until you stand at the big door. Then press A." }, SAY(S_YOU, "Locked."), VOICE(V_d4),
SAY(S_YOU, "The floor is wet here. A shiny line goes under the door."),
/* ------------------------------------------------ day 4 */
DAY(6, "Day 5", "Too many words"), MOOD(3), SONG(SG_STORM, 104), ACT(A_P | A_O | A_K), PUT(TH_NONE), CAMR(CM_WIDE), FACE(-1, -1), SAY(S_P, "The small Krit slept in Boluma's house. It was only a visit. But Tsk woke up, and the bed was empty."), VOICE(V_e1),
{ .k = K_PAIRS, .t = "A few words, before it starts.", WD(C_GO, C_FIRE, C_GOOD, C_GIVE), .goal = "Look at them again", .help = "You will need these words very soon. Look at them again. Left is Boluma, right is Tsk." },
{ .k = K_STORM, .who = L_O, .v = 10, .n = 0, .goal = "Send each word to Tsk", .help = "A word flies to you. Below are three words in the other language. Press the arrow that stands next to the same meaning: left, up or right. You have time." },
SAY(S_P, "The storm! The lamp is out. Nobody moves!"), MOOD(5), SONG(SG_CELL, 60), SAY(S_YOU, "I see only eyes. But every word has its own sound. I can listen."),
{ .k = K_DARK, .n = 5, .goal = "Which word do you hear?", .help = "It is dark, so you do not see the stones they say. But every word always sounds the same. Go left and right: you hear each stone. X: hear the giant again. When the two sounds are the same, press A." },
SAY(S_P, "I found the matches."), MOOD(3), SONG(SG_STORM, 112),
TALK(L_K, TH_WAR, AC_ANGRY, "Tsk is angrier than she is.", C_WAR, C_WORD, C_MANY), SAY(S_P, "Some of his words are red and sharp. Those must not reach her. Swallow them. It is part of the job."),
{ .k = K_STORM, .who = L_K, .v = 16, .n = 1, .goal = "Send words, swallow red", .help = "Left, up or right sends the word with the same meaning. When a word is red and sharp, press DOWN: you swallow it, and nobody hears it." },
SONG(SG_NIGHT, 70), CAMR(CM_K), TALK(L_K, 0, AC_ANGRY, "Now he speaks slowly. That is worse.", C_YOU, C_TAKE, C_WE, C_CHILD), VOICE(V_e2), CAMR(CM_O), TALK(L_O, 0, AC_SAD, "She does not understand. She says it again and again.", C_NO, C_HAND, C_HAND),
CAMR(CM_WIDE), TALK(L_O, TH_SHIPS, AC_AWAY, "She stands up.", C_WE, C_GO), TALK(L_K, TH_SHIPS, AC_AWAY, "He stands up too.", C_WE, C_GO),
{ .k = K_MAKE, .who = L_O, .n = 2, .t = "Please stay one more night", .goal = "Quick! Make her stay", .help = "Nobody gave you a sentence now. These are your own words. Find two words that make her wait until the morning. More than one answer is good: not go, or first sleep.", .a = { ANS(C_NO, C_GO), ANS(C_SLEEP, C_GO), ANS(C_SLEEP, C_GOOD), ANS(C_NO, C_WAR), ANS(C_SLEEP, C_HOUSE), ANS(C_SLEEP, C_WAR), ANS(C_SLEEP, C_YOU), ANS(C_SUN, C_GO) } },
SAY(S_P, "They will sleep one night. Only one. Then they go."), VOICE(V_e3), PUT(TH_NONE, TH_KEY, TH_NONE), CAMR(CM_P), SAY(S_P, "I must go. I am... slow today."), ACT(0), SAY(S_YOU, "Something fell on the table. It is a key."),
/* ------------------------------------------------ night 2 */
DAY(7, "The last night", "The first page"), MOOD(2), SONG(SG_CELL, 54), { .k = K_CELL, .v = 1 }, { .k = K_WALK, .v = 6, .goal = "Open the last door", .help = "You have the key now. Walk to the right with the arrow button, to the big door at the end, and press A." },
SAY(S_YOU, "One big stone. Above, the words of Boluma's people. Below, the same words for the people of Tsk. The first words they ever said."),
{ .k = K_FIND, .v = 0, .goal = "One word is wrong. Which?", .help = "The top row and the row below must mean the same. Go through the words with the arrows, and read them. Look for a word that can go both ways. Which stone below makes something terrible of it?" },
SAY(S_YOU, "TAKE. He wrote TAKE. We take your children."), { .k = K_FIND, .v = 1, .goal = "What did she really say?", .help = "The word of the Oomu goes both ways: give, or take. The first interpreter chose TAKE. What is the other one? Choose it, and press A." },
SAY(S_YOU, "We GIVE you our children. To play. To learn. To be friends. It was a present!"), { .k = K_WALK, .v = 7, .goal = "Who is there?", .help = "Somebody is behind you. Press A." }, VOICE(V_f1), SAY(S_YOU, "Who wrote this?"), VOICE(V_f2), VOICE(V_f3), SAY(S_YOU, "And then there was war."), VOICE(V_f4),
/* ------------------------------------------------ the last morning */
DAY(8, "Sunrise", "One word"), { .k = K_CELL, .v = -1 }, MOOD(4), SONG(SG_NIGHT, 64), ACT(A_P | A_O | A_K), PUT(TH_NONE), CAMR(CM_WIDE), FACE(-1, -1), TALK(L_K, TH_SHIPS, AC_AWAY, "The ships are warm.", C_GO), TALK(L_O, TH_SHIPS, AC_AWAY, "Nobody looks at anybody.", C_GO), CAMR(CM_P), VOICE(V_g1),
{ .k = K_MAKE, .who = L_K, .n = 4, .t = "The first words, 300 years ago", .goal = "Tell Tsk what she really said", .help = "Say the first words again to Tsk, all four of them. But this time with the right word. She did not take his children. She wanted to give him hers.", WD(C_WE, C_HAND, C_YOU, C_CHILD), .a = { ANS(C_WE, C_GIVE, C_YOU, C_CHILD) } },
SONG(SG_NONE, 60), CAMR(CM_K), FACE(0, 0), TALK(L_K, 0, AC_SAD, "He does not move for a long time.", C_GIVE), TALK(L_K, 0, AC_YOU, "He says it to her. Very softly.", C_YOU, C_GIVE, C_CHILD),
{ .k = K_MAKE, .who = L_O, .n = 3, .goal = "Say it to Boluma", .help = "Tsk said three words. Say the same three words to Boluma. In her language there is only one word for GIVE. You know which one.", WD(C_YOU, C_GIVE, C_CHILD), .a = { ANS(C_YOU, C_HAND, C_CHILD) } },
CAMR(CM_O), TALK(L_O, TH_HEART, AC_SAD, "All three eyes are wet.", C_WE, C_HEART, C_YOU, C_CHILD), CAMR(CM_WIDE), SONG(SG_NIGHT, 60), SAY(S_NONE, "Then they both look at you. They want to know who said the wrong word."),
{ .k = K_ASK, .t = "It was Pell.|It was somebody very young.", .goal = "What do you say?", .help = "Both answers are true. The story goes on with both. Choose with up and down, and press A." }, CAMR(CM_WIDE), { .k = K_SAY, .who = S_NONE, .n = 1, .t = "They look at Pell. For a very long time. Then Boluma moves his cushion a little closer." }, { .k = K_SAY, .who = S_NONE, .n = 2, .t = "They look at Pell. They know. Giants are slow, but they are not stupid." }, CAMR(CM_P), VOICE(V_g2),
SAY(S_YOU, "Some things have no word. Then you must build one. You taught me that."), VOICE(V_g3),
{ .k = K_NEW, .goal = "Build the word", .help = "This word is yours. Choose any two words that feel right to you. The round half of the first and the straight half of the second will become one new word. There is no wrong answer." },
{ .k = K_NEWSAY, .who = S_P }, SONG(SG_NONE, 60), { .k = K_NEWSAY, .who = S_B }, { .k = K_NEWSAY, .who = S_T }, CAMR(CM_O), VOICE(V_g4), CAMR(CM_K), VOICE(V_g5), CAMR(CM_WIDE), FACE(1, 1), SAY(S_NONE, "Outside, the ships go dark. One after the other."),
MOOD(1), SONG(SG_END, 92), ACT(A_O | A_K | A_P | A_KO | A_KK | A_CH), FACE(1, 1), CAMR(CM_KIDS), VOICE(V_g6), ACT(A_O | A_K | A_P | A_KO | A_KK | A_CH | A_W), VOICE(V_g7), VOICE(V_t3), { .k = K_FIN } };
#define NST ((int)(sizeof ST / sizeof ST[0]))
/* ---- small talk: two words that make something.  Nobody has to do this ---- */
typedef struct { int8_t a, b, th; const char *t; } Talk2;
static const Talk2 T2[] = {
    { C_WATER, C_STONE, TH_ICE, "Ice! The answer is a long, cold story. You understand four words of it." }, { C_SUN, C_CHILD, TH_STAR, "A star. Everybody at the table looks up for a moment." }, { C_SUN, C_SLEEP, TH_NIGHT, "Night. The answer is a very big yawn. Pell yawns too." }, { C_HOUSE, C_WATER, TH_SHIP, "A ship! You get a drawing of one. It has a kitchen, and nothing else." },
    { C_TREE, C_MANY, TH_FOREST, "A forest. There is one at home. It moves in summer." }, { C_FISH, C_FIRE, TH_FISH, "Cooked fish? First: shock. Then: a very long, hungry silence." }, { C_FISH, C_BIG, TH_BIG, "A big fish! THIS big. The arms go wide. That is not true, but it is polite to nod." }, { C_FISH, C_MANY, TH_FISH, "Many fish. That is how you say: a good birthday." },
    { C_FISH, C_STONE, TH_STONE, "A stone fish. You get one to hold. It is older than the war." }, { C_FISH, C_SLEEP, TH_BED, "A sleeping fish. The best kind, they say. It does not talk back." }, { C_FISH, C_GOOD, TH_FISH, "Fish good? You are either a very good friend now, or a very bad one." }, { C_WATER, C_FIRE, TH_WATER, "Tea! Everybody wants tea. The meeting stops for one hour." }, { C_WATER, C_BIG, TH_SHIP, "The sea. You hear a long, low sound. That is the sea, in the language of somebody who misses it." },
    { C_WATER, C_SUN, TH_RAIN, "Rain and sun together. They have a rainbow at home too. It has nine colours." }, { C_WATER, C_TREE, TH_TREE, "Tree water. Pell drinks it every morning. He says it keeps him young. He is not young." }, { C_WATER, C_MANY, TH_RAIN, "Rain. There is a word for the sound of it, but it takes until tomorrow to say it." }, { C_HOUSE, C_FIRE, TH_HOUSE, "A house with a fire in it. That is how you say: come in, you must be cold." }, { C_HOUSE, C_BIG, TH_HOUSE, "A big house. You both look at the hall. It has forty rooms and one toilet." },
    { C_HOUSE, C_CHILD, TH_KIDO, "A house for children. School! The answer is a groan. It is the same groan everywhere." }, { C_HOUSE, C_HEART, TH_HEART, "Home. The real word. Nobody says anything for a while, and that is fine." }, { C_CHILD, C_BIG, TH_KIDK, "A big child. A long finger points at you." }, { C_CHILD, C_MANY, TH_MANY, "How many children? Many fingers go up. Then more. Eleven!" }, { C_CHILD, C_SLEEP, TH_BED, "Shhh. A sleeping child. Everybody whispers now, even in the drawing." },
    { C_CHILD, C_TREE, TH_TREE, "A tree child. A seed! You get one. It is still in your pocket." }, { C_CHILD, C_WATER, TH_RAIN, "A small water. You think: a drop. They think: a baby that needs a dry cloth." }, { C_TREE, C_FIRE, TH_FIRE, "Wood and fire. They tell you a story that you tell at a camp fire. It ends badly for a snail. Pell coughs." }, { C_TREE, C_BIG, TH_TREE, "A big tree. Every people has one, and every people says that theirs is the biggest." }, { C_STONE, C_FIRE, TH_FIRE, "Hot stone. A mountain that burns. You decide not to visit." },
    { C_STONE, C_SUN, TH_SUN, "A sun stone. Gold! They use it to stop doors from closing." }, { C_STONE, C_MANY, TH_STONE, "Many stones. That is how you say: breakfast." }, { C_WE, C_YOU, TH_HEART, "We, you. The answer is slow. It is the same two words, the other way around." }, { C_WE, C_GOOD, TH_HEART, "We are good? A hand comes over the table and touches your head. It is very heavy." }, { C_YOU, C_GOOD, TH_SUN, "You are good! That is a big thing to say here. You get a small, wet smile." },
    { C_YOU, C_BIG, TH_BIG, "You are big. Yes. They know." }, { C_SONG, C_SLEEP, TH_SONG, "A song to sleep. They hum it for you. You know this tune. How can you know this tune?" }, { C_SONG, C_WATER, TH_SONG, "A water song. Pell hums it. He stops when he sees you listening." }, { C_HEART, C_STONE, TH_STONE, "A stone in the heart. Nobody laughs now. They know this one well." }, { C_HEART, C_FIRE, TH_HEART, "Love! They look at each other, and then very fast at the table." }, { C_HEART, C_BIG, TH_HEART, "A big heart. That is the nicest thing you can say about a giant." },
    { C_WORD, C_GOOD, TH_SUN, "A good word. They have one for you too. It means: the one on the chair." }, { C_WORD, C_NO, TH_EMPTY, "No word. That is how you say: silence. You try it together. It is nice." }, { C_WORD, C_MANY, TH_SONG, "Many words. They point at Pell." }, { C_NO, C_WAR, TH_HEART, "No war. They say it after you. Quietly, as if it could break." }, { C_NO, C_GOOD, TH_EMPTY, "Not good? The answer is a tired hand that goes: so, so." }, { C_NO, C_SLEEP, TH_NIGHT, "No sleep. You show your eyes. They show all of theirs." } };
#define NT2 ((int)(sizeof T2 / sizeof T2[0]))
