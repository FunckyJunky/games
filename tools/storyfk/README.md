# Story games for the FunKey S: The Signal-Man (sig) and The Happy Prince (pri)

One engine for both, made from `tools/zandman`. A story is a folder with `cfg.h` (name, colour, sung lines), `poses.h`, `home.txt`, `tcap.h`,
`openlen.h`, icon, desktop file and `data/` (made, not in git). Everything comes from the browser game (`/home/claude/st/<g>`, sources in `tools/stories`).

Data, per story (`G=sig` or `pri`, page built first so that `/tmp/<g>.js` exists):
`node mkposes.js $G` · `G=$G python3 pack.py` · `G=$G python3 story.py` · `G=$G python3 fonts.py` · `python3 audio.py $G` · `python3 opening.py $G` · `python3 trailer.py $G`
Then `./build.sh $G pc`, `cd $G && tst thumbs <picture per chapter>` (sig 1 10 17, pri 3 24 26), `./build.sh $G` -> `/tmp/storyfk/<g>/<app>.opk`.

New next to the Sand-Man (`story.h`, `r3d.h`): birds and flying (`wait fly`), the train that follows the bend, smoke, water with a moving mirror,
reeds, gold, sun in the sky, places up to 11,200 faces (what is out of sight or smaller than a third of a pixel is left out first).
Lessons: the "tops win" depth trick of the Sand-Man (1.002) makes rows of specks on far house fronts, so it is off here.
Tests: `tst sheet <ch> <real 0|imagined 1> [from to]`, `tst run <ch> <seg> <t> <gap> <n> [keys]`, `tst robot 1 3 <-1|2>`, `tst time <ch>`, `tst ui`, `tst mix`.
