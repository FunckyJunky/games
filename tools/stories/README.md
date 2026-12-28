# Story games: The Signal-Man (sig) and The Happy Prince (pri) — SPOILERS inside
Work folder: /home/claude/st. Needs the Sand-Man sources in /home/claude/site and /home/claude/book (skill `sandman`, scripts/restore.sh).
Voices, sounds, music, baked places: public/signalman and public/happyprince (voices there are n_*.mp3, here voice/*.mp3; sounds go in snd/).
- `python3 <g>/people.py`, `python3 <g>/places.py [name]` (bakes light), `python3 shared/build.py <g>`, `python3 shared/compile.py <g>`
- Tests: `G=<g> python3 shared/view.py 1 2 3`, `shared/robot.py`, `shared/shots.py` (L=1 for landscape), `shared/cont.py`
- `deploy.sh` puts both online. The next chapter: more text in text.txt, voices, words.json, script.txt.

## Trailers
`tr/<g>/edit.py` holds shots, voice cuts and captions; `python3 tr/film.py <g> stills`, then `film 0 FRAMES tr/<g>/pic.mp4`, `python3 tr/mix.py <g>`, join with ffmpeg. `tr/<g>/score.mp3` is the trailer score.

## Sand-Man fix (28 December 2026)
`sandman/` holds the corrected book.js, s2.txt and s3.txt. After the skill's restore.sh, copy them over /home/claude/book/ and run compile.py.
