# RLCD-MP3 (MP3.EXE)

An MP3 player for the **Waveshare ESP32-S3-RLCD-4.2** (4.2" reflective LCD, 400x300): the songs on its **TF card**, on its
own speaker. Flash it with Chrome at **error.blue/rlcd**; that page sets the time, lists the songs (press one to play it),
and has play / pause / back / next, volume, go-to, the eleven views, shuffle / repeat, 12/24h, DOS / PAPER, upside down,
swap buttons and a sleep timer.

**Card:** FAT32 or exFAT, MP3 files anywhere on it (up to 6 folders deep, 3000 songs), played in path order. Titles,
artists and albums come from the ID3 tags (v2.2/2.3/2.4, Latin-1 / UTF-8 / UTF-16; v1 as a fallback), else from the file
name: `Artist - Title.mp3`, `01 - Artist - Title.mp3`, `01 - Title.mp3`. The length from the Xing / Info / VBRI header
(VBR files too), else from the bitrate. It remembers the song and where in it it was (and whether it was playing).
Put the card in before switching on, or READ CARD AGAIN.

**Sound:** Helix decodes the MP3 (any MPEG-1/2/2.5 layer III, 8 to 48 kHz, mono or stereo); a linear resampler makes it
44.1 kHz stereo into a 2 s ring in PSRAM; the speaker task mixes it to the one speaker (ES8311) with the volume
(-30 .. 0 dB). Only the speaker is opened, not the microphones (they would hold the I2S at 16 kHz); if 44.1 kHz can't be
opened it falls back to 16 kHz. The views see the sound itself, in stereo (the analysis of VISUAL.EXE at 14.7 kHz).

| # | view | |
|---|------|-|
| 1 | DOT MATRIX | the whole screen an 80x60 LED dot panel: the time in Oswald figures made of dots (a new minute dissolves in), 60 seconds dots, a 40-bar spectrum with falling peaks, the song and the date running past, the song's progress, the battery |
| 2 | DOS | ERROR-DOS: block clock with shadows and seconds, a 48-band spectrum window (kbps, kHz), `C:\MUSIC>PLAY ...`, a progress bar |
| 3 | CASSETTE | only the cassette, as big as the screen allows: a C-90 to scale (100.4 x 63.8 mm) with the title, artist and album on its label and the two reels turning at 4.76 cm/s (the left pack shrinks, the right one grows with the song). 1.3: six cassettes (smoke, white, jet black with stripes, clear, metal with a black label, retro with diagonal stripes), a new one with every song (all six before any comes again); a dark one lies on white, a light one on black |
| 4 | TAPE DECK | brushed aluminium: the cassette behind the smoked door, two VU meters (300 ms), a counter with rolling drums, a VFD with the song, LED peak meters, TAPE lamps, a progress row (elapsed, a bar with tenths, what is left; 1.3), piano keys (PLAY / PAUSE / STOP pressed in) |
| 5 | TURNTABLE | from above: the platter with strobe dots, the record with grooves, gaps and a still shine, the label (title, artist) turning at 33 1/3 and running up / down, the tone arm swinging in from its rest to the groove where the song is (lifted when paused), cue lever, pitch slider |

| 6 | VU METERS | (1.9, views2.cpp) two big analogue meters on brushed black: a backlit face (brighter in the middle), the printed dB scale (-20 .. +3, the red part a thick band) and % scale, "VU", the needles on springs (they swing past and settle, as real ones do) with their shadows, peak lamps that light above +1 dB, the song, a progress slider |
| 7 | SPECTRUM | a 24-band hi-fi LED analyzer behind glass: 20 segments a band, the unlit ones faintly visible, the top four "red" ones hatched, peaks that hold and fall, dB and Hz scales, PEAK HOLD / AGC lamps |
| 8 | OSCILLOSCOPE | a CRT with graticule: the waveform held still by a rising-edge trigger, the phosphor's afterglow fading out, the frequency read from the zero crossings, knobs, RUN / STOP |
| 9 | REEL TO REEL | an open-reel deck from above: two metal reels with three cut-outs (the tape pack seen through them, spun-aluminium shine), the left pack shrinks and the right one grows with the song and the emptier reel turns faster, the tape round the guides over the heads, capstan and pinch roller, a rolling counter, PLAY / PAUSE lamps |
| 10 | SPEAKER | a woofer and a tweeter in a black cabinet, shaded in 3D (light from the top left): the cone, its dust cap and the rubber surround move out with the bass (on a spring), the tweeter's dome shivers with the treble |
| 11 | SPECTROGRAM | the last 8 seconds of sound, 40 Hz .. 7.6 kHz up the side (log), scrolling left at 40 px a second, Hz and seconds scales |
| 12 | SKYLINE | (2.0, views3.cpp; 3D: frequency = left to right, loudness = height, time = depth) a night city in perspective: the street at the front is scaffolding that follows the spectrum live; on every beat it is built (each building as tall as its band was loudest) and the streets move back, the oldest into the haze; windows lit, setback towers, water tanks, an aerial with a blinking light on the tallest, the camera drifting sideways |
| 13 | SCULPTURE | (frequency = the angle round an axis, mirrored, loudness = radius, time = height) a sculpture printed on a plate, six layers a second, turning (faster after a beat): rings with the back dotted, ribs, a 3D printer's gantry and head going round the newest layer; once full it sinks as it grows |
| 14 | PLANET | (frequency = latitude: bass at the equator, treble at the poles, loudness = mountains, time = longitude) the planet turns and is raised by the music where it faces you, so it carries the last 12 s all the way round; lit from the left (the night side sparse), a thin atmosphere, a ring of dust breathing with the bass |
| 15 | CRYSTAL | (each band pushes out its own corners) an icosphere of 80 faces, bass at the bottom, treble at the top, flat-shaded and outlined, spinning faster on beats, sparkles, over a perspective floor with its shadow |
| 16 | NOTES | (notes.cpp) the notes heard as a piano roll, C2 .. B6: a keyboard with the sounding keys pressed, bars as long as the notes lasted (named when long enough), lines at every C and on the beat, the notes now and the chord in big letters, the tempo |
| 17 | COMETS | a flight through space (the stars stream past faster when it is loud): every note is a comet coming at you, from its direction (C at the top, then round like a clock: the twelve names are round the rim) and its distance from the middle (the octave); while the note sounds its tail stays where it started, so the tail is as long as the note; the notes and the chord along the bottom |

- **Notes (2.0, analysis.cpp + notes.cpp):** the analysis also measures each semitone from C2 (65 Hz) to B6 (1976 Hz):
  a Goertzel filter per note over a Hann window 17 of its periods long (C2: 0.26 s, so a semitone apart is told
  apart), a quarter of the notes at each analysis, so ~14 times a second, with its own automatic gain (`note[60]`,
  `noteFrames`). notes.cpp: a note counts when it stands out from the semitones around it (its direct neighbours left
  out), after the overtones of the notes below it (+12, +19, +24, +28, +31 semitones) are taken off, twice in a row;
  it lasts until it fades; 6 at once at most; every note gets an id, a start and an end. The chord: the sounding pitch
  classes against the major / minor triads. Tested on made-up music (sim/test_notes.cpp): a melody A4 C5 E5 D5 C5,
  a C major chord, an A minor chord over an A2 bass come out right, about 0.1 s late. A full band mix gives its
  loudest lines.

- **Buttons (1.9).** The board has BOOT, PWR and KEY; PWR only switches it on and off (the chip can't read it), so the two
  buttons are LEFT and RIGHT: BOOT = LEFT, KEY = RIGHT (the other way round when the screen is upside down; SWAP turns
  it round once more). LEFT click = volume down 5, RIGHT click = volume up 5, LEFT double = back (to the start, or the
  song before), RIGHT double = next song, hold RIGHT = play / pause, hold LEFT = MENU.
- **MENU (1.9, menu.cpp):** big tiles in a row that slide: LEFT / RIGHT move (straight away, no waiting for a double
  click), hold RIGHT = choose, hold LEFT = back; 30 s untouched = back to the music. VISUALIZER: every view live behind a
  strip with its name (hold RIGHT keeps it); SETTINGS: shuffle, repeat (all / one / off), colours (DOS / PAPER), screen
  (normal / upside down), buttons (swap), clock (24 / 12 h), sleep timer (off / 15 / 30 / 60 / 90 min, then the music
  pauses); INFO: version, card, battery, WiFi, link code, next alarm, sleep timer, the buttons.
- Upside down (1.9): `ROT 1` turns the picture as it goes to the screen (gfx::pack), the buttons follow. `SWAP 1`
  swaps LEFT and RIGHT. `SLEEP <minutes>` (0 = off). INFO also says `views= rot= swap= sleep=` (minutes left).
- USB (115200, one command per line): `HELLO`, `LIST` (`SONG n|path` ... `END LIST n`), `PLAY [n]`, `PAUSE`, `RESUME`,
  `TOGGLE`, `NEXT`, `PREV`, `SEEK <0-100>`, `VOL <0-100>`, `VIEW <1-17>`, `PAPER 0|1`, `SHUFFLE 0|1`,
  `REPEAT ALL|ONE|OFF`, `H12 0|1`, `RESCAN`, `TZ <posix rule>`, `TIME <unix>`, `NOW` (`NOW n|total|title|artist|album|
  elapsed|duration|playing|paused|vol|view|name`, also sent with every new song), `INFO`.
- Reels (1.3): the hubs are drawn in pure black and white (no dither, not dimmed, no smoke over them in the deck), and they
  turn at most 0.4 rad a frame, so a slow frame never makes them look as if they turn backwards. 1.4: their angles stay
  within one turn and the pattern wraps negative angles (before, once a reel had turned ~66 rad, a minute or less into a
  song, fmodf went negative and its hub froze into solid rings: "stuck").
- Reels (1.6): both turn the same, half a turn a second, clockwise, by an even step each frame. The hubs come from a
  map made once per size (each pixel's angle 0..65535 and what part of the hub it is), so a frame is a subtraction and a
  compare per pixel; the window with the tape packs is kept with the background and drawn again only as the packs
  change. The CASSETTE view takes about a tenth of the time it did (on a PC: 0.6 ms -> 0.06 ms), so its frames are even.
- Adding songs (1.8, taken out of the pages in 1.9: copy songs onto the card instead): the page POSTs the MP3 to error.blue (`/api/rlcd/link/file?code=&name=`: kept in the RLCD
  LINK's storage in 1 MiB pieces, at most 300 MB a song, 1 GB waiting, 3 days), which offers it to the board
  (`{t:"fetch", id, name, size}`, again with every hi until done). net.cpp's fetch task (core 0) downloads it in one go
  over its own HTTPS (`GET /api/rlcd/link/file?code=&id=`), writes it through player::upload in 32 KB pieces, tells the
  pages how far it is (`{t:"up"}` every 256 KB) and says `{t:"got", id}` (or `e`); then error.blue deletes it. The phone
  only waits for its own upload; songs sent while the board is off arrive when it comes online.
- Volume (1.7): 0..100 = -40 dB .. 0 dB (was -30 dB), so low numbers are really quiet; INFO also says h12.
- The remote app (1.7): **error.blue/rlcd/mp3** (public/rlcd/mp3/index.html), made for a phone: PLAYING (cassette,
  seek, play/pause, volume, shuffle / repeat, the screen's view, light or dark, 1.9: upside down, sleep timer, the
  buttons and SWAP), SONGS (search, tap to play, ⋯ = wake me with it / rename / delete), ALARMS (the time, on/off, days, the song from a picker, volume with HEAR IT,
  how fast it gets louder, snooze; a new one starts at the music's volume; RINGING with STOP / SNOOZE), BOARD (link code,
  USB, the board's WiFi over USB, set the time, 12/24 h, what the board says about itself). Over WiFi through the RLCD
  LINK, or USB (Web Serial); the same command lines as here.
- Alarm clock (1.5, alarms.cpp): up to 4 alarms kept on the board (NVS "mp3al": time, days (0 = once: off after it
  rang), song path, volume, fade-in, snooze minutes), set on error.blue/rlcd's MP3.EXE box (over WiFi or USB):
  `ALARMS` (`ALARM n|on|minutes|days|vol|fade|snooze|path` ... `END ALARMS <count> IDLE | RING n | SNOOZE n <s>`),
  `ALARM n<TAB>on<TAB>minutes<TAB>days<TAB>vol<TAB>fade<TAB>snooze<TAB>path`, `ALARM DEL n`, `ALARM TEST n` (30 s),
  `ALARM STOP`, `ALARM SNOOZE`. It rings with its song through the player (repeat one, from a tenth of the volume up
  over the fade-in), a flashing box over the view (the time, the song, LEFT: SNOOZE RIGHT: STOP); snoozing = a strip at
  the top (RIGHT there = off). Stop / snooze put back the song the player had, where it was, paused. 10 minutes without
  anyone: it stops; 3 snoozes at most. The pages hear `ALARM RING|TEST|SNOOZE|STOP n`. On WiFi it takes the time from
  pool.ntp.org (configTzTime with its zone) once and writes the clock chip.
- Covers (1.4, art.cpp): the song's cover from its ID3 tag (APIC / PIC, the front cover first; not from an
  unsynchronised, compressed or encrypted frame) is read by its own task, decoded with the ROM's tjpgd at 1/2-1/8 while
  decoding, cropped square, shrunk to 96 x 96 grey and level-stretched; the CASSETTE view prints it on the label's top
  left (15 mm, Floyd-Steinberg) and moves the writing right. PNG or progressive JPEG covers: none (the side box, as before).
- Time: the PCF85063 clock chip (as CLOCK.EXE: SET TIME writes it), the zone of its own or CLOCK.EXE's.
- 1.2: `PLAY </path>`, `LIST <from> <count>` (`SONG n|path|KB`), every `END LIST` also says `<list changes> <free MB>
  <card MB>`, `DEL <path>`, `REN <path><TAB><new name>` (same folder; a playing song goes on where it was), `WIFI
  <name><TAB><password>` / `WIFI OFF`, `SCAN` (`NET dBm|channel|open|name` ... `END SCAN n`), `NET` (`NET state|wifi|ip|
  rssi|code|pages`), `CODE` / `CODE NEW`. The list holds up to 10,000 songs, folders 10 deep.
- **Over WiFi (1.2, net.cpp):** with WiFi (its own from `WIFI`, else what RADIO / VOYAGE / CLOCK / MUSIC.EXE saved) the
  board keeps `wss://error.blue/api/rlcd/link/ws?role=dev&code=XXXXXX` open (src/rlcd_link.js). The LINK CODE is made
  once at random (NVS `rlcdlink`) and shown on the start screen. error.blue/rlcd joins the same code (it reads it over
  USB, or you type it) and sends the same command lines as `{t:"cmd", r, line}`; the loop runs them and all they print
  goes back as `{t:"out", r, text}`. News for open pages: `{t:"ev", text:"NOW ..."}` (new song, play / pause, volume,
  every 10 s while playing) and `LIST CHANGED <n> <songs>`. Uploads: binary `MP3U` u32 id, u32 offset, u32 total, u8
  name length, name, up to 160 KB of the file; written to `/MUSIC/<name>.part`, renamed when complete, answered with
  `{"t":"up","u","o","d","e"}`. TLS buffers live in PSRAM. Toasts: ONLINE CODE ..., ERROR.BLUE/RLCD CONNECTED, NEW SONG.

```
RlcdMp3.ino      start-up, buttons, USB / WiFi commands, the clock chip, saving where it was, the frame loop
net.cpp/.h       WiFi, the link code, the WebSocket to error.blue (core 0, below the card task); certs.h its roots
art.cpp/.h       the song's cover: ID3 picture -> ROM JPEG decoder -> 96 x 96 grey, on its own task
alarms.cpp/.h    the alarm clock
player.cpp/.h    the card (SD_MMC 1-bit: CLK 38, CMD 21, D0 39), the song list, tags and length, Helix, resampler,
                 uploads, delete, rename,
                 the card task (core 0) and the speaker task (core 1), the analysis
views.cpp/.h     the first five views and the toast (no Arduino code)
views2.cpp       1.9: VU METERS, SPECTRUM, OSCILLOSCOPE, REEL TO REEL, SPEAKER, SPECTROGRAM
views3.cpp       2.0: SKYLINE, SCULPTURE, PLANET, CRYSTAL (3D), NOTES, COMETS
notes.cpp/.h     2.0: the notes heard, their lengths, the chord
vhelp.h          drawing helpers of views2/views3
menu.cpp/.h      1.9: the menu's tiles, the visualizer picker, the INFO page
font.cpp/.h      Oswald bitmap fonts (fontdata.h, from MUSIC.EXE; SIL OFL)
analysis.cpp/.h  sound -> bands, levels, beats (from VISUAL.EXE)
battery.cpp/.h   the battery (esp32/common/rlcd_battery)
gfx, rlcd        1-bit framebuffer + ST7305 screen (from VISUAL.EXE)
src/ExternLib    Waveshare's codec_board / esp_codec_dev (ES8311)
sim/             a made-up song, clock and battery through the same views on a PC: ./build.sh -> sim/out/*.gif, sheet.png
```

Arduino IDE: board **ESP32S3 Dev Module**, USB CDC On Boot **Enabled**, Flash Size **16MB**, PSRAM **OPI PSRAM**,
Partition Scheme **16M Flash (3MB APP/9.9MB FATFS)**, library **arduino-libhelix** (pschatzmann). Publish a build for the
flasher: `tools/rlcd-fwpub.sh esp32/RlcdMp3 /tmp/rlcdmp3`.

## 2.1: songs over USB

`UPLOAD <bytes> <crc32 hex> <name.mp3>` (over USB only): the board says `READY`, takes the file's bytes as they are (the
page keeps at most 8 KB on the way; the board acknowledges every 4 KB with `A <bytes>`; its USB receive buffer is
16 KB), writes them to `/MUSIC` with the player's upload code (a `.part` file, renamed when it is all in), shows how far
it is on the screen, and answers `OK UPLOAD /MUSIC/name.mp3` if the CRC-32 matches, else deletes it (`ERR UPLOAD ...`).
error.blue/rlcd (the MP3.EXE box) and error.blue/rlcd/mp3 (the SONGS tab: + ADD SONGS, each song's ✕ deletes it)
send songs this way; while they do, the page sends no other command (it would end up in the song).

