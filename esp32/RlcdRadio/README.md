# RLCD-RADIO (RADIO.EXE)

An airband receiver for the **Waveshare ESP32-S3-RLCD-4.2**: live air traffic control from **LiveATC.net** over WiFi,
played through the board's speaker, on an old-school receiver screen. Flash it with Chrome at **error.blue/rlcd**; the
RADIO.EXE box there sends the WiFi, lists and picks stations, looks up airports, adds feeds and sets the volume.

**Stations.** LiveATC carries no German airports (rebroadcasting German ATC isn't allowed there), so it starts with the
nearest feeds to Berlin: Praha (LKPR), Copenhagen (EKCH), Warsaw (EPWA) and Amsterdam (EHAM), plus Dublin (EIDW, with London and Scottish
control). The first time it is online
it looks those airports up on liveatc.net for the current feed names, mounts and frequencies (`LOOKUP` does the same for any
ICAO codes). A feed that stays offline for 25 s is skipped. Any http(s) MP3 stream can be added as a station too.

**Screen:** the station (ICAO, city, position) and the UTC time; the frequency on an LCD with ghost segments; an **RX** lamp
and S-meter while somebody talks; **HEARD**: the last three transmissions (UTC start, a bar as long as they spoke); a
32-column LED spectrum analyzer of the voice band (solid / hatched / hollow LEDs, falling peaks); a scope; a tuning dial
(118-136 MHz) whose needle springs to the station's frequency and shivers while it tunes in. Static while tuning, NO SIGNAL
when a feed is down, a big volume box when it changes.

- **SCANNER** (on at first, `AUTO 0|1`): it hops from station to station by itself, stays while people talk, moves on
  after 75 s of quiet, after 8 s from a feed that is offline and after 25 s from one that never starts playing.
- **BOOT** (left) click = volume down, **KEY** (right) click = volume up (steps of 10); **hold** BOOT / KEY = the previous /
  next station. `SWAP 1` if they are the other way round on your board.
- USB (115200, one command per line): `HELLO`, `SCAN` (the WiFi networks it sees: `NET <dBm>|<channel>|<open>|<name>`
  ... `END SCAN <n>`), `WIFI <name><TAB><password>` / `WIFI OFF`, `LIST`, `STATION <n>`, `NEXT`,
  `PREV`, `VOL <0-100>`, `LOOKUP <ICAO>[,<ICAO>...]`, `ADD <icao>|<city>|<name>|<MHz>|<mount or URL>`, `DEL <n>`, `RESET`,
  `PAPER 0|1`, `SWAP 0|1`, `INFO`.
- WiFi: the network sent to RADIO.EXE first, then the ones VOYAGE.EXE / CLOCK.EXE saved on the board; one that does not
  join in 20 s makes way for the next (or is tried again). JOINING WIFI says why (wrong password?, not found ...). Channels
  shows the reason code too; `WIFI OFF` forgets RADIO.EXE's own (the others saved on the board still count).

```
RlcdRadio.ino   start-up, WiFi + UTC time, stations (saved), buttons, USB commands, the first lookup, the screen's data
radio.cpp/.h    the stream task (HTTP + LiveATC's redirects, libhelix MP3 decoder, resample to 16 kHz into a PSRAM ring,
                LiveATC lookup over HTTPS) and the speaker task (ES8311 as Waveshare's audio test drives it, volume in
                software, leveler, squelch, analysis)
dsp.cpp/.h      resampler, leveler (up to +18 dB for quiet feeds, soft limit), squelch (who is talking)     (no Arduino code)
stations.cpp/.h the station list, its text form, LiveATC's airport page parser                              (no Arduino code)
screen.cpp/.h   the receiver screen                                                                         (no Arduino code)
analysis, gfx, rlcd, src/ExternLib   from VISUAL.EXE / VOYAGE.EXE
sim/            a made-up ATC recording (mkatc.py, encoded like LiveATC: MP3 22 kHz mono 16 kbit/s) through the same
                decoder, sound handling and screen on a PC: ./build.sh -> sim/out/radio.gif, preview.gif, sheet.png
```

Arduino IDE: board **ESP32S3 Dev Module**, USB CDC On Boot **Enabled**, Flash Size **16MB**, PSRAM **OPI PSRAM**,
Partition Scheme **16M Flash (3MB APP/9.9MB FATFS)**, library **arduino-libhelix** (github.com/pschatzmann/arduino-libhelix).
Publish a build for the flasher: `tools/rlcd-fwpub.sh esp32/RlcdRadio /tmp/rlcdradio`.
