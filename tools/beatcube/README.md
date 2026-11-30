# BEAT-CUBE (web) — the source of error.blue/beat

Four tracks that listen: BEAT, BASS, CHORDS, MELODY. Hold a track to listen, tap it to edit.
The page is one file, built from these parts:

    python3 tools/beatcube/build.py        # -> public/beat/index.html

- `src/theory.js` keys, scales, chords (as degrees of the key), progressions, voicing, the 15 drum styles and 5 kits
- `src/dsp.js` listening: onsets, tempo, beat tracking, bar/meter/swing, the drum pattern, pitch (YIN), notes, chroma, key, chords (Viterbi)
- `src/gen.js` parts from theory (progression, bass, melody) and fitting heard notes into the bars, the scale and the chords
- `src/engine.js` Web Audio: the drum kits (computed), the instruments, the loop player, WAV + MIDI + zip export
- `src/model.js` the song and what follows from a change (grid, bars, key, AUTO sounds, saving)
- `src/vary.js` double tap: change about 20% of a part the way a player would (drums keep the one and the backbeat,
  notes on the beat stay on the chord, chords swap for ones with the same job, bass and melody follow them)
- `src/listen.js` microphone, pads/keys, and turning a take into a part (grids: loop clock locked to the beat heard, or the take's own beat)
- `src/ui.js` the phone screen: cards, editors, settings, the listening screen
- `template.html` the styles and the page; `vt323-latin-400-normal.woff2` the font (SIL Open Font License), put inline

The microphone needs the page opened on its own (not inside the Claude app's frame); there the pads and keys stand in.
