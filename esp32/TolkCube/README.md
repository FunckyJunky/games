# TOLK-CUBE

A Dutch ↔ Ukrainian dictionary firmware for the Waveshare ESP32-S3-Touch-AMOLED-2.16 cube, for interpreters: words,
translations, Ukrainian stress and Latin letters, pronunciation (IPA), meanings in English and Dutch, word forms,
example sentences, synonyms, a military glossary and a phrasebook. ERROR-BIOS lists it (id `tolk`).
Printed like an old newspaper (as NEWS-CUBE): cream paper, ink, Old Standard TT, the masthead "De Tolk" in blackletter,
ruled sections, typewriter keys; Ukrainian always upright (italic Cyrillic letters look too different for a learner).
ERROR-BIOS only (like MUSIC-CUBE): at 3.4 MB it goes into ERROR-BIOS's 4 MB slot.

- **The dictionary is on the SD card** (`A:\TOLK`, about 40 MB). The first start with WiFi downloads it from
  error.blue/tolk/data (Settings › Dictionary: download, update, delete). After that everything works offline.
- **Search:** type on the keyboard (NL letters, or УКР for the Ukrainian ones: й ц у к е н г ш щ з х ї / ф і в а п р о л
  д ж є / я ч с м и т ь б ю ґ '). Results come as you type: Dutch, Ukrainian and English words, ★ glossary cards and ¶
  phrases. A word form finds its word ("liep" → lopen, "танка" → танк). A sentence, or nothing found: "Translate
  online" (error.blue, Workers AI).
- **A word:** the glossary's cards, the translations grouped by meaning (tap one: that word), meanings, forms (Dutch
  plural / past tense / participle, the Ukrainian cases and verb forms with stress), examples (Tatoeba, with the
  translation), phrases and glossary lines with the word, synonyms. ☆ keeps it (Saved).
- **Front page:** the masthead, the search box, then ★ Militair (the glossary in 22 topics: ranks, units, weapons, range commands, drill, tactics, terrain,
  navigation, radio, first aid / TCCC, vehicles, kit, drones / air defence / EW, artillery, CBRN, mines, camp life,
  abbreviations, front slang, the NATO alphabet), ¶ Zinnen (the phrasebook), #! Scheldwoorden (Dutch and Ukrainian
  swear words: word for word, what you'd really say in the other language, how coarse it is), Telegram (online
  translation), Bewaard, Geschiedenis, Instellingen, Over.
- **Buttons:** - / + the previous / next row or link; hold +: open it; hold -: back. PWR: screen off / on; twice: the
  settings; held: off.

```
TolkCube.ino             setup / loop (as MusicCube.ino: ERROR-BIOS hook, watchdog)
src/tolk/tolk_config.h   name, version, FW_ID, where the dictionary is
src/tolk/tolk.cpp        the screens: search + keyboard, a word / card, topics, saved, online, dictionary, WiFi, settings
src/tolk/tolkdb.cpp      the dictionary on the card: search, entries (zlib: the ROM's inflate), the download, saved words
src/tolk/tgfx.cpp/.h     the drawing kit (MUSIC-CUBE's mgfx with these letters and the paper's colours; draws the stress mark)
src/tolk/tolkfont.h      made by tools/mktolkfont.py (Old Standard TT + UnifrakturMaguntia, SIL OFL, NEWS-CUBE's: ErrorCube/tools/fonts;
                         IPA from DejaVu Serif)
src/* (others)           symlinks to ../ErrorCube/src (board, WiFi, downloads, updates, the shared interface)
```

The dictionary: `tools/tolk/` in the repo (fetch_sources.sh gets the open sources, build_tolk.py makes
public/tolk/data, lookup.py searches the result like the cube does). military.tsv, phrases.tsv and swear.tsv are the
curated glossary, phrasebook and swear words: plain tables, fix and add lines there, then build again.
Online translation: src/tolk.js (`GET /api/tolk/tr?q=&from=nl|uk|en&to=`).

Simulator: `sh esp32/ErrorCube/sim/build-tolk.sh` (dictionary: copy public/tolk/data to /tmp/cubesim/sd/TOLK, or run
with SIM_WEB pointing at a folder with tolk/data and it "downloads"). Build + publish: `tools/tolk-fwpub.sh "notes"`.
