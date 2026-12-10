# RLCD-MUSIC (MUSIC.EXE)

A music visualizer for the **Waveshare ESP32-S3-RLCD-4.2** (4.2" reflective LCD, 400x300) that knows what your iPhone plays.
Flash it with Chrome at **error.blue/rlcd**; that page also has buttons for every scene, AUTO, colours, play/pause/skip,
mic gain, "what's playing" and a box to type a song when there is no phone.

**Phone:** Bluetooth LE. The board advertises as **RLCD MUSIC**, a Bluetooth media remote (HID consumer control: an iPhone
only lists accessories with a profile it knows in Settings > Bluetooth) that also asks for Apple Media Service (AMS).
Pair it once: iPhone **Settings > Bluetooth > RLCD MUSIC** (under OTHER DEVICES) **> Pair**; it reconnects by itself after
that. From then on any app's song (title, artist, album, length, where it is,
playing or paused) comes to the board, and the board can send play / pause / next / back. Android phones have no AMS:
use `TRACK` over USB instead.

**Speaker (WiFi):** the ESP32-S3 has no Bluetooth Classic, so it can't be a Bluetooth (A2DP) speaker. Instead it plays songs
sent over WiFi. Give it the WiFi once (SCAN WIFI / SEND WIFI on error.blue/rlcd, or `WIFI <name><TAB><password>` over USB;
it also tries the networks RADIO.EXE, VOYAGE.EXE and CLOCK.EXE saved). NOW PLAYING then shows a QR code for
`http://<board>/` (or `http://rlcd-music.local/`): open it on the phone (same WiFi), ADD SONGS from Files / iCloud Drive /
downloads (MP3, M4A, WAV... ; Apple Music songs are locked and can't be picked) and press PLAY. The page decodes each song
in the phone's browser, makes it 16 kHz mono (the speaker shares its sound chip with the 16 kHz microphones) and sends it
over a WebSocket (port 81) about 1.6 s ahead; the board keeps up to 8 s in PSRAM and plays it on its speaker. The page
has play/pause, back/next, shuffle, a seek bar, volume, every scene and AUTO. While it plays, the scenes move to the song
itself (not the microphones) and show its title and progress. Keep the page open with the phone's screen on.

**Scenes** (the title is the word art in all of them; AUTO, on at first, moves to the next every 30 s and with every new song):

| # | scene | the song's progress | the title |
|---|-------|---------------------|-----------|
| 01 | NOW PLAYING | bar with times, sparks off its head | big word art, artist, album, mini spectrum |
| 02 | WORD ART | line at the bottom | 4 styles (turning extrusion, waving chrome flag, arch, leaning back) on a sunburst; letters hop on the beat, sparks rain on them and knock them |
| 03 | WATER | the water rises from the bottom to the top, with a minute gauge | floats on the surface, tilts with the waves, dips on the beat and makes waves; under water it wobbles; rain drops splash off it, bubbles rise |
| 04 | LEAVES | a tree (grown from the title) drops its leaves one by one; bare at the end | stands in front; the leaves land and pile up on the letters and the ground, and blow about with the bass |
| 05 | SWARM | the title builds itself from ~1100 particles from left to right; the rest flock ahead of the line | beats blow it apart |
| 06 | FIREWORKS | a fuse burns along the bottom | rockets on the beat burst into the title's letters, one by one; the sparks rain onto the word art |
| 07 | EQUALIZER | floor line | each letter rides on the bars and gets thrown up by them |
| 08 | PULSAR | line at the bottom | pressed up through the ridgelines (Unknown Pleasures style) |
| 09 | SYNTHWAVE | the sun sets | chrome word art on the horizon, reflected in the grid floor |
| 10 | TUNNEL | the light at the end grows | wrapped round the tunnel walls |
| 11 | GLOBE | the globe fills up from the south pole | letters orbit the globe |
| 12 | CASSETTE | the tape winds from one reel to the other | on the label |
| 13 | VINYL | the tone arm moves in | round the label, turning with the record |
| 14 | FIRE | the title burns from left to right (Doom fire) | the flames rise from the letters' tops, embers fly |
| 15 | RADAR | an aircraft flies in and lands (callsign, flight level) | the letters are the targets round the scope; beats leave blips |
| 16 | LIFE | the generation count | Conway's Game of Life seeded from the title, reseeded on the edges every 8 beats |
| 17 | SPIROGRAPH | the pen draws the pattern (a different one for every song) | small in the middle |
| 18 | KALEIDOSCOPE | more mirrors (3 to 12) | word art and a spectrum ring, mirrored; zooms on the beat |
| 19 | HOURGLASS | the sand runs through; full bottom at the end | on the left with artist and time; beats shake the glass |
| 20 | CODE RAIN | the columns lock in from the left | shows up as solid blocks where the rain passes |
| 21 | HYPERSPACE | a planet grows (rings or not) | the letters fly at you on the beat; the title at the bottom |
| 22 | HYPERCUBE | the tesseract's edges turn solid | turning inside the 4D cube; sparks at the corners |
| 23 | PLINKO | balls drop through the pegs into 20 bins | the balls bounce and roll off the letters |
| 24 | SCOPE | a cursor along the graticule | written by an oscilloscope beam with afterglow, between Lissajous figures |

- **KEY** click = next scene · **KEY** hold = AUTO on/off · **BOOT** click = play / pause (the WiFi player, else the phone) · **BOOT** hold = next song.
- USB (115200, one command per line): `HELLO`, `SCENE <1-24>`, `NEXT`, `AUTO 0|1`, `PAPER 0|1`, `HUD 0|1`, `GAIN <0-37>`,
  `PLAY`, `PAUSE`, `TOGGLE`, `SKIP`, `BACK`, `FORGET`, `TRACK <title>|<artist>|<seconds>` (`TRACK` alone stops it), `SCAN` (WiFi networks), `WIFI <name><TAB><password>`,
  `WIFI OFF`, `VOL <0-100>` (speaker), `INFO` (song, WiFi, player link, speaker, memory).
- Without sound at the microphones (headphones on the phone) it keeps a steady 120 bpm while a song plays.

```
RlcdMusic.ino    start-up, sound task (core 0), buttons, USB commands, AUTO, the song box
ams.cpp/.h       Apple Media Service client on NimBLE (the board is the peripheral, the phone's AMS is read over the same link)
wifi.cpp/.h      saved networks (its own first, then RADIO/VOYAGE/CLOCK's), joining, scan, mDNS rlcd-music.local
stream.cpp/.h    the player: web page on :80, WebSocket on :81, 8 s PSRAM ring, speaker task with software volume
player.html      the phone's player page (tools/mkplayer.py gzips it into player_html.h; run it after editing the page)
scenes.cpp/.h    the 24 scenes, the word art (title -> 1 or 2 lines -> perspective / wave / arch -> extruded, keylined,
                 dithered faces, composed a byte at a time), top bar, song box (no Arduino code)
parts.cpp/.h     sparks, drops, bubbles and leaves that collide with whatever is drawn (and the word art's own mask)
font.cpp/.h      Oswald bitmap fonts (fontdata.h from tools/mkfont.py, SIL OFL), UTF-8 (Latin, accents, Cyrillic)
analysis.cpp/.h  sound -> bands, levels, beats (from VISUAL.EXE)
gfx, rlcd        1-bit framebuffer + ST7305 screen (from VISUAL.EXE)
sim/             a made-up song and track through the same code on a PC: ./build.sh -> sim/out/*.gif, preview.gif, sheet.png
```

Arduino IDE: board **ESP32S3 Dev Module**, USB CDC On Boot **Enabled**, Flash Size **16MB**, PSRAM **OPI PSRAM**,
Partition Scheme **16M Flash (3MB APP/9.9MB FATFS)**, libraries **NimBLE-Arduino 2.x** and **WebSockets** (Links2004). Publish a build for the flasher:
`tools/rlcd-fwpub.sh esp32/RlcdMusic /tmp/rlcdmusic`.
