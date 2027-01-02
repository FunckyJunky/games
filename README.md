# Game Lab

A test site for HTML games at **https://error.blue**, hosted on Cloudflare.
Every push to `main` is deployed automatically.

## How it's organised

```
public/                 the website
  index.html            game menu (ERROR-DOS): the DOS list, the 3D view or the GRID view (V cycles them, or VIEW in setup):
                        3D = a large panel with every program's 3D logo as a card, scrolling sideways in 3D;
                        GRID (BETA, S.view 2) = the folder as tiles with still logos (the picked one plays live); the
                        picked program's animation opens out of its tile, large, behind the whole screen (#bg canvas)
  games.json            list of games shown on the menu
  lib/gamelab.js        helper for scores, saves, multiplayer and music
  games/
    pixel-hop/          one folder per game (index.html + music, images...)
    pixel-party/
  apps/
    error-chat/         ERROR-CHAT: text chat by channel code; with 2+ people in a channel: CAM / MIC (/cam /mic /hangup)
  jambox/               JAM BOX (error.blue/jambox): load a song, it finds BPM/bars, loops its drum breaks (or pulls the
                        drums out of a groove), samples the drums and rebuilds the drum track as loops; an 8x8 pad of
                        melodic chops (drums removed) plays on the beat.
                        One self-contained index.html, see "Jam Box" below
  jam/                  JAM BOX 5-TRACK (error.blue/jam): drums, bass, chords, melody 1 + 2; sing/beatbox into the
                        sequencer, a global random engine over five track engines, dubstep genre, PERFORM mode,
                        saved setups with a live A/B setup deck, five skins.
                        One self-contained index.html, see "Jam Box 5-Track" below
  viy/                  ВІЙ (error.blue/viy, unlisted, noindex): a living woodcut picture book after Gogol, Ukrainian voice; print on one
                        page, a one-finger minigame on the other. Places 1-4 and 14 of part one are playable. Built outside this repo
                        (bundled index.html), own home-screen app (manifest, scope /viy/)
  mind/                 MIND MAP DAILY (error.blue/mind, APPS tab, logo `mind`): a one-minute daily check-in in ERROR-DOS style
                        (VT323, CRT scanlines, boot screen, SETUP.EXE, F1-F4 keys; the five ERROR-DOS colours, following
                        errordos-settings until you pick one) with a pixel buddy whose face follows your mood: 6 faces (mood, energy, calm, sleep, connection, focus), 4 statements
                        a day from 54 (Big Five + six thinking styles), an optional note. Draws a cognitive map of 11
                        qualities, "lately vs your normal", a 4-week face calendar, what moves together and patterns.
                        Base profile (name, buddy, age group, sleep, movement, rhythm, normal day, goals) on first use.
                        Answers stay in localStorage (mindmap.v1, mindmap.profile.v1); Me > Copy / Restore moves them.
                        SETUP.EXE also asks for a reminder time (a calendar event from /api/mind/reminder.ics?t=HH:MM, see
                        mindReminder in src/index.js) and shows the home-screen steps for the phone it runs on.
                        One self-contained index.html + manifest and icons, its own home-screen app (scope /mind/).
                        The same page also runs as a Claude artifact: <meta name="mm-site"> switches texts and storage
  other/vikonce/        ВІКОНЦЕ (error.blue/other/vikonce, unlisted, noindex): a little window for two, where Claude shows things: messages,
                        photos, one shopping list, maps, and whole pages Claude writes itself (closed iframe, no internet). Dutch for the
                        maker, Ukrainian for the other. New things for the other are a draft first ("Stuur maar"). Personal links (#in=, once),
                        a connector per person, and the same tools in the Glovia connector (src/vikno.js, D1 tables vik_*)
  mix/                  CROSSFADE (error.blue/mix, APPS tab, logo `mix`): two YouTube decks (paste, drop or remember a link,
                        youtu.be / watch / shorts / embed, ?t= start) with a crossfader between them. Smooth (equal power)
                        or sharp curve, FADE TO A/B over 4/8/16 s, per-deck volume, seek, -10/+10, level meters, keys.
                        YouTube IFrame API: volume via setVolume/mute; on iOS only mute works, so the fader switches there.
                        Search by song name in each deck's box (/api/yt/search, src/yt.js: keyless, YouTube's own search JSON or
                        its results page, unplayable videos dropped via oEmbed, 12 h edge cache). Results / Favorites / Recent
                        panel, star a song, arrows + Enter. One self-contained index.html; localStorage crossfade-v1 (settings),
                        crossfade-favs, crossfade-recent, crossfade-blocked (videos that refused to play here)
                        Look: green ERROR-DOS (VT323, double-line windows, 3D keys, decks angled in like a booth), a live 3D
                        wireframe of the booth in the mixer (same drawing as the menu logo `mix`, driven by the fader and the
                        decks) and a spinning record on empty decks; VIDEO GREEN tints the YouTube player and thumbnails.
                        Own songs (♪, My songs tab): MP3/M4A/WAV files kept in IndexedDB `crossfade` (store songs, list in
                        localStorage crossfade-songs), decoded and played through Web Audio with a GainNode per deck, so they
                        blend on iPhone too (iOS only lets pages mute YouTube, not set its volume). Waveform with tap-to-seek;
                        navigator.audioSession = playback so the iPhone's silent switch doesn't mute them.
                        3D DECK (#land, html.land): phone sideways (orientation landscape, height <= 560px) or the 3D DECK key.
                        Full-screen canvas console drawn with lp() and hit-tested with unproj() on the same camera: turntables
                        (drag to spin back/forward, 1 turn = 1.8 s; tap an empty one to load), PLAY, -10/+10, LOAD (opens the
                        deck's search/favorites/My songs box on top), channel faders, LED meters, crossfader, FADE A/B. The
                        decks' .screen boxes turn into fixed monitors in the top corners (YouTube must stay visible), so in this
                        mode nothing above them may create a containing block (no transform/perspective/z-index on .rig/.deck).
                        window.__deck3d.at(x,y,z) / .lay() give screen spots and the console layout for tests.
                        SETTINGS (#setp; header key, or the Settings tab on a phone): which 3D controls show (S.show: eq, hp,
                        lp, echo, trim, tempo, vol, meter, seek; layout() rebuilds the console from it, knobs in 1-3 columns),
                        crossfader mode S.xmode vol/filter/both with S.xfilt lp/hp (filter = the xff biquad per deck), curve,
                        fade time, echo time, tempo range, reset knobs, Add a folder (webkitdirectory, iOS 18.4+) / songs,
                        remove all songs, video tint. Own-song chain: trim > HP > LP > crossfader filter > EQ lo/mid/hi > fader,
                        echo as a send; tempo = playbackRate (position kept with o0/t0/rate). YouTube: volume only.
                        PORTRAIT PHONE (html.port): both decks' lists plus a playlist per deck (crossfade-pl); tapping a song
                        adds it to that deck's playlist. Bottom bar Play/Next = auto mix (AM): plays A, crossfades to B's next
                        song S.fade+1 s before the end, then cues A's next, and so on; playlists alternate, then fall back to
                        the other list. Typing on the My songs tab filters it instead of searching YouTube.
  tube/                 ERROR-TUBE (error.blue/tube, was FEED at error.blue/feed which now forwards here; APPS tab, logo `tube`):
                        endless YouTube like TikTok / Shorts, learned per user. Its own home-screen app: manifest.webmanifest
                        (scope /tube/, any orientation), sw.js (network first, shell cached, /api/ never), icons/ (made with PIL).
                        Install: Chrome's beforeinstallprompt (⇩ INSTALL on HOME and in USER.EXE) or the iPhone Share steps.
                        Opens on the last video at the saved spot (sess.t, every 5 s). HOME has tabs along the bottom (#tabs,
                        setTab/renderTab): ⌂ HOME = search bar, ◈ EXP, CONTINUE and FOR YOU, an endless recommended feed
                        (homeList: the feed's scores over the whole pool, max 3 per channel; homeGrow adds 10 when #hMore comes
                        into view, and fetches more when it runs out; a new user gets EXPLORE topics via seedFetch) with subject
                        chips (ALL + the 17 subjects, ordered by how much you like them; one chip = that subject's own feed,
                        catFetch asks for more from the words it learned); ♥ LIKED (P.likes), ★ FAVES (P.faves, the ★ SAVE key
                        in the feed, V), ◉ SUBS (P.subs: virtual subscriptions, + SUB next to the channel in the feed / on cards,
                        B, or typed in; the newest videos per channel come from /api/yt/search?sort=new kept to that channel,
                        cached in feed.subv for 30 min, newest first; subscribed channels score +1.2, fresh uploads more; ▶ SUBS REEL
                        or a tap on a SUBS video = the feed with only your channels (A.reel {ch}, inReel / freshB / reelFill,
                        a chip = that channel only; ◉ SUBS REEL ✕ in the feed bar leaves it; kept in sess.reel)) and
                        ◷ HISTORY. DESKTOP (body.desk: a big screen with a mouse, or SETUP › Layout Auto/Desktop/Phone, kept on
                        this device): tabs down the left, wide card grid; the feed = video window + NOW PLAYING window (title, time
                        bar, every button with its key: ◄◄ ▌▌ ►► ♥ ★ ✕ ▦ ◈ ♪ ▣ ⛶) + UP NEXT list on the right (click = play it next).
                        FULL SCREEN: ⛶ FULL, F or a double click (Fullscreen API, whole app); in the feed the video fills the
                        screen with the NOW PLAYING window floating at the bottom, auto-hidden with the cursor. MOTION: screens, tabs,
                        windows, toasts, the info line and every list/grid animate (anim(), animList() waves cards in as they
                        scroll into view, 3D tilt + glint under the mouse; NEXT 16 tiles fly in, float, lean to the mouse, count
                        their match up, fly apart around the one you pick, flip on Reroll); none with prefers-reduced-motion.
                        VIDEO WINDOWS (desktop): ⧉ on a card / search
                        result / UP NEXT, or W in the feed, opens the video in its own DOS window over everything (its own YouTube
                        player with controls): drag the bar = move, the corner = scale (16:9 kept), double click / □ = big, ▣ = into
                        the big player, ⇱ = out of the browser (Document Picture-in-Picture, else a pop-up of tube/win.html), ✕;
                        up to 4, the last place and size kept (feed.winbox). EXPLORE › ⌕ List opens the same wall with that topic's videos (↻ More; tap = a feed from it). IMPORT FROM YOUTUBE: error.blue/tube/#ytimport=<gzip+base64url JSON {v, subs:[channel],
                        liked:[[id,title,channel,dur]], home:[[id,title,channel]]}> (read from your signed-in YouTube pages) waits in
                        feed.ytimp until you are logged in, then IMPORT.EXE asks (short link: #ytimp=CODE, the data waits 3 days on the
                        server, POST/GET /api/feed/stash, table feed_stash); yes = subs, likes, taste words / channels /
                        subjects and the home videos into the pool (ytImport), saved to the profile. EVERY SUBJECT LEARNS: catOf() puts a video in an EXPLORE subject (topic words + the words the
                        subject learned), learn() also updates P.cats (liking per subject) and P.catT (its own words); un-like,
                        unsave, unsubscribe and looking at EXPLORE topics (nudge) teach it too. EXPLORE shows ♥% per subject and
                        a "★ Yours" topic with its learned words; USER.EXE lists the subjects.
                        Sideways: a horizontal swipe scrubs the video (a screen width = 60 % of it, 30 s to 4 min) instead of
                        the 16-wall / map; TV look Heavy / Light / Plain / Clean (Clean = full screen, no filter, nothing on
                        top). Auto-hide (SETUP CONTROLS, default on): controls fade after 4 s (3 s sideways) of playing; the
                        first tap only brings them back (body.idle, wake()).
                        SETUP.EXE (USER.EXE): VIEW (fit / fill screen, cube / slide, end, length), FILTERS (video tint / colour /
                        B&W / VHS / sepia / neon, scanlines, TV look, fisheye), CONTROLS (swipe left / right = EXP map / next 16 /
                        off, tap = pause / hide HUD, double tap = like / off, buttons left / right), HUD (top bar, title, why,
                        match %, time bar, buttons, hints; text size), COLOURS (the five ERROR-DOS colours: THEMES, applyLook sets
                        the CSS variables --fg --dim --deep --bg --panel --glow --rgb --vtint --vf, canvases use COL / fga / bga).
                        The SYNC keys go into the profile (P.set) and come back with fromProf() on any device; mute and hints stay
                        local. localStorage keys and /api/feed/* kept their old names, so nothing was lost in the rename.
                        1. NEW USER.EXE: a name + PIN (POST /api/feed/login, src/feed.js, table feed_users; a new name is claimed,
                        a known one needs its PIN of 4-12 letters or digits, 8 wrong PINs lock it 15 min). 2. Only a search bar (/api/yt/search?n=20).
                        3. The video you open starts the feed: a turning 3D cube (#cube: prev / cur / next faces, drag up/down,
                        wheel, arrow keys) with one YouTube player (#pw, controls=0) over the front face; #touch takes the
                        gestures (tap = pause, double tap = like). Swipe sideways (or ▦, →) = NEXT16.EXE, a 3D wall of the next 16
                        (#wall; tap one = play it next, REROLL = more noise + new searches). Taste engine (top of the script):
                        titles cut into words (tokens, STOP list); leaving a video gives a signal (engagement: watch time and
                        share, loops, skips under 2.5 / 6 s, +picked from the wall), learn() adds it to the words, channel and
                        length bucket (all fade 1% per video); like +2.5, ✕ nope -3. Candidates (A.pool) come from
                        /api/yt/next of each video you watch or like and from searches built from your strongest words and
                        channels (interestQuery); score() = words + channel + how the video they came from did + seen in
                        several lists + views + length you like + noise, minus same channel in a row; computeQueue() keeps
                        max 2 per channel in the 16. Autoplay with sound refused: plays muted with "SOUND OFF · TAP HERE",
                        then "TAP THE VIDEO ONCE" (the touch layer lets taps through). Videos that refuse to play elsewhere
                        are skipped and kept in feed.bad. Profile (P: terms, chans, lenb, seen, likes, nope, hist, stats)
                        in localStorage feed.prof, saved to PUT /api/feed/user 15 s after a change and when the page hides
                        (newest wins); feed.sess = this feed's videos, feed.pool = candidates, feed.set = settings (video
                        green/colour, length any/short/long, end auto/loop/next). USER.EXE (tap the name) shows the taste.
                        TV (phone sideways, or T / ▣ TV on a laptop, with full screen; Esc = off): no buttons, no bars, the whole
                        screen is an old tube TV (#tv). Swipe up/down = channel (the picture rolls, with static), sideways = the
                        16-wall (8 x 2 on a short screen), tap = pause, double tap = like; the VCR's on-screen text (PLAY, CH, SP
                        timecode, camcorder date, title on each channel) takes over the messages. Layers in .tube: .bend (Chrome:
                        backdrop-filter: url(#crtBend), an feDisplacementMap fisheye on what's behind it, i.e. the YouTube frame,
                        red bent 4.5% more for colour fringes; the map comes from tvLayout. A filter on the frame itself is
                        ignored for other sites' frames, and Safari can't use url() in backdrop-filter, so on iPhone it is a soft
                        lens edge + overscan + fringe instead), .bloom, oscilloscope graticule (green) or aperture grille
                        (colour), scanlines, #snow (canvas: grain, VHS head-switching band at the bottom, tracking bands, static
                        while switching), hum bar, vignette, glass, flicker, power-on line. tvLoop also jitters and now and then
                        tears the picture. SETUP.EXE: Turned sideways Heavy / Light / Plain, Fisheye bend On / Off. The tube's
                        box-shadow is the bezel; ERROR·VISION + LED sit in the left margin when there is room (the iPhone's
                        notch area). PLAIN (body.tvPlain): no tube, no bezel, the player is sized so a 16:9 video covers the
                        whole screen (Shorts are shown whole), the time slider along the bottom edge.
                        Time sliders (.prog: under the video, and #tvScrub along the bottom of the TV): drag = seek (seekTo every
                        280 ms while dragging, then for real on release), time bubble; on the TV the OSD shows ◄◄ REW / ►► FF.
                        EXPLORE (◈ EXP in the search bar, #exp): TOPICS = 17 subjects > topics > things (+ FOR YOU from your top
                        words and channels), laid out as a 3D star (subjects on a sphere r 4.2, topics in a ring at 6.8, things
                        at 8.9; exBuild/exRing) and drawn on #expCv round a wireframe globe. Drag = turn, pinch / wheel = zoom,
                        tap = fly there (exFocus turns the tree so the node faces you; camera distance per level LVL_D). The
                        panel shows the path, the topics inside as chips, ▲ UP, ⌕ LIST (search screen) and ▶ PLAY FEED (searches
                        exQuery(node), starts the feed with the first unseen result, the rest go into the pool). ★ = matches
                        your taste. Keys: arrows, Enter = play, Esc = up.
                        From the feed: swipe LEFT (or ←, E, trackpad swipe) = the map, with an EXP MAP tab (#expPeek) sliding
                        in as you drag (swipe right is still the 16-wall). The video you are watching keeps playing and is on
                        the map as a NOW PLAYING card (EX.vnode, its thumbnail drawn on the canvas, dashed line to its topic):
                        exPlace() finds its topic from the words of its title (channel words count 0.6, plurals folded by
                        stem), else the EXPLORE topic the feed came from (EX.origin), else the searched words, else beside
                        the globe. The card hangs beside its topic and the camera flies in to look between the two. Chips =
                        that topic and its neighbours; ◄ BACK TO VIDEO / ◄ VIDEO return to the feed.
                        Opened from the feed the map floats over the video (body.expOver): #feed stays visible with its UI
                        hidden, the player covers the whole screen (placeOver), the frame is tinted green and dark, and
                        #expVfx pixelates it (Chrome: backdrop-filter: url(#pix), 10 px blocks; Safari: blur(5px) on the
                        frame) under a 10 px pixel grid and vignette; #expCv is drawn see-through. #exp sits above #feed.
                        window.__feed is for tests. One self-contained index.html
  tusa/                 Туса У Берліні
  music3d/              STUDIO 3D (the FunKey game, as WebAssembly), at error.blue/music3d
  funkey/               FunKey S apps and firmware (error.blue/funkey): catalog.json, the OPKs, the error.dos firmware
                        in parts (fwparts/, joined by src/index.js at /funkey/firmware/<file>), error.sync for Windows;
                        written by tools/funkey-opkpub.sh, read by error.sync (Auto OPK upload, firmware) and FLASH.EXE
  vgadai/               Вгадай що?! (quiz show)
  games/mistwalkers/    Mistwalkers (3D walk for three, built from the World Tester project)
  games/stay/           STAY (error.blue/games/stay, short link error.blue/stay; GAMES tab, logo `stay`): a playful game for the
                        moment you want to pull away from someone you're getting close to (avoidant attachment).
                        MISSION (#sos): fight "The Alarm" (alarm-clock monster, size and mood follow the urge 0-10): breathe
                        1 min (+10 XP), name the feeling, find the fear, catch its tricks, pick a move (copyable slow-down
                        messages), final urge check. QUESTS (#quests): 10 closeness steps on a winding map, +30 XP (+20 the
                        first time). JOURNAL (#journal): stats, bars of fears/feelings/tricks/moves, every mission, copy as
                        text. GUIDE (#guide). XP -> levels (Escape artist ... Secure), day streak, 12 trophies, a bridge
                        between "you" and "them" built plank by plank (10 planks = 1 level). Sound effects (WebAudio,
                        stay.sound). Same file as the Claude artifact: there it saves to the account (claude.use db); here
                        it saves in localStorage "stay.v1" on the phone only. On error.blue the HUD's "Stay" becomes a
                        "< DOS" link ([data-errordos-back]), so appback.js adds no button over the bottom tab bar.
                        Menu logo sceneStay: two creatures on cliffs, a rope bridge built plank by plank, a heart when done.
  games/post-mortem/    POST MORTEM (error.blue/games/post-mortem, short link error.blue/mortem; GAMES tab, logo `mortem`):
                        crush a dying 1994 BIOS into liquid ink before the OS boots. Crimson 3-tone dot-matrix canvas
                        (5x7 font drawn in code), PBD fluid ink, random anomalies, tentacles, skulls, the WATCHDOG eye,
                        then the nine circles of hell in 3D (SDF dot-cloud monsters and bosses), a begging skeleton and
                        unicorns. One self-contained index.html, also published as a Claude artifact; localStorage
                        postmortem-v1 (hi-score, sound, cleared circles); test handle window.__pm
  games/rubber-man/     THE RUBBER MAN (error.blue/games/rubber-man, short link error.blue/rubber; GAMES tab, logo `rubber`):
                        spoken ink-noir story game, 1930s rubber-hose cartoon in black ink with eraser pink. Detective Jack
                        Quill looks for a man rubbed out of a wedding photo; prologue + 5 chapters, each followed by a narrated
                        history card (Stalin's retouchers and Geta, 10 May 1933, the Volksempfänger, the Amsterdam register
                        and the 1943 attack, Reserve Police Battalion 101 / Nuremberg IV, Stolpersteine). 18 names to win back
                        with the lens, 4 endings (strength() = names + broadcast 3 + mira 2 + negatives 2, good at 15).
                        Files: story.js (all text, NAMES, CARDS, LOGIC per scene: hotspots, ghosts, actors, cutscenes as async
                        functions), core.js (canvas, input incl. gamepad, dialogue, camera tilt, menus, save), art.js (wobbly
                        boiling ink lines, characters, the Rubber Man, every scene: bg painted once, dyn/mid/front per frame,
                        lights = holes in a darkness layer), audio.js (generative noir band, rain, sfx, Web Speech voices per
                        character; Jack's voice can be picked in SETTINGS), games.js (page catching, chases with hiding,
                        card catalogue, the say-their-names finale). Fonts bundled in fonts/ (OFL). localStorage rubberman.v1
                        (run snapshot per chapter, cards, endings, settings); test handle window.__rm
                        cyber.js (loaded last, wraps core/art/audio): glitch post-FX (RGB split, torn slices, corrupt
                        blocks, glitching subtitles; glitch(amount, sec)), MONSTERS per scene (Watcher drones whose beam
                        calls Hounds, paper Hounds, the Card Wraith; the lens dissolves them; 3 ink drops, then you glitch
                        back to the scene start), neon/holograms/drones/cables, the Tabulator, a synth arpeggio in the band
  games/nova/           NOVA.EXE (error.blue/games/nova, short link error.blue/nova; GAMES tab, logo `nova`): a sci-fi story
                        on a fully simulated monochrome CRT terminal, told by NOVA, the Meridian's soft-voiced AI. Power-on
                        warm-up, BIOS POST (DEL = SETUP), ERROR-DOS boot, VGA 8x14 text mode drawn to a canvas, WebGL picture
                        tube (curvature, scanlines, glow, afterglow, convergence, dot pitch, flicker, noise, rolling bar; 2D
                        fallback, auto resolution), synthesized key clicks / drive seeks / CRT hum. Her lips are 3D particles
                        drawn as ASCII art; the story visuals are a preloaded 3D particle engine (2400 points) rendered as
                        ASCII art in a pop-up TUI window (MERIDIAN.VIS: drag, resize, minimise, close; VIEW reopens) that
                        plays the scene data the story mind writes each turn (shapes, motion, camera). She learns the player
                        (dossier), every choice changes hull / O2 / trust and is logged; runs are remembered across NEW.
                        Flight sequences: the Meridian strafes sideways on lateral thrusters (asteroids, debris, mines,
                        gates; FLY to practise). Commands: HELP, SETTINGS (SETUP.EXE, a BIOS-style CMOS screen: phosphor
                        green/amber/crimson/cyan/white, CRT, layout, art style, voice, sound), DIR, TYPE, VER, MEM, CLS,
                        history (up/down), Tab completion, Ctrl+C.
                        On touch screens an in-game keyboard (ERROR-KEYS, text-mode keys that flash, glitch and glow when hit;
                        physical keys light it too; SETTINGS: AUTO/ON/OFF) replaces the phone keyboard. Coming back to a game
                        in progress skips the boot: the screen is restored from localStorage nova.scr and the story simply
                        continues: NOVA re-narrates her last line from the first tap or key (browsers need that gesture;
                        on the site her voice is prefetched, also the opening line during the BIOS boot, so it starts at once).
                        A web app of its own: games/nova/manifest.webmanifest (id/scope /games/nova/, fullscreen), CRT-lips icons
                        (icon-192/512, maskable, apple-touch-icon), the site's /sw.js; INSTALL prompts or explains Add to Home
                        Screen. Installed, it hides the DOS link and EXIT just switches off.
                        One self-contained index.html, also a Claude artifact (there it uses Claude's own mind and voice). On
                        the site: src/nova.js, /api/nova/turn (Claude if ANTHROPIC_API_KEY is set, else Llama 3.3 70B; daily
                        caps NOVA_DAY_TURNS / NOVA_DAY_LINES in D1 nova_use) and /api/nova/say (Deepgram Aura voices, lips
                        follow the real audio). With no mind it plays a built-in offline story. localStorage nova.save / nova.cfg
  games/echo/           ECHO.EXE (error.blue/games/echo, short link error.blue/echo; GAMES tab, logo `echo`): a spooky story
                        on an old terminal. It opens on a plain DOS prompt; something types by itself (help me / Help me. /
                        Dont go away. / Please.) and can only really talk once the player types back. Then ECHO (src/echo.js,
                        /api/echo/turn: Claude if ANTHROPIC_API_KEY is set, else Llama 3.3 70B; 16 story worlds in SEEDS, all
                        spooky) builds the story round the player: their answers (dossier, DIR), the real local time and device,
                        how they typed (hesitation, speed, what they typed and erased). It types letter by letter with
                        buckling-spring key clicks while its voice (/api/echo/say, Deepgram Aura; caps ECHO_DAY_TURNS /
                        ECHO_DAY_LINES in D1 echo_use) reads it in step through the little speaker. Voice styles per turn
                        (normal, whisper, deep, double, radio, broken, echo, reverse) plus glitches cut into the audio
                        (stutters, drop-outs, crushed bits, backwards words, tape stop) that grow with the mood; the screen
                        glitches on the same moments. Text codes {p} {x:slip typed then erased} {beep} {glitch} {cls}; screen fx
                        glitch/static/flicker/dim/invert/red/shake/blackout; DOS windows dock at the top with a document or one
                        of 26 animated character pictures (SCN: eye, face, figure, hand, door, cctv, board, radar, ...).
                        CRT is a WebGL pass over a 40/64/80-column text canvas (Unifont from /hud/vga.woff2): curve, scanlines,
                        glow, phosphor afterglow. SETUP.EXE on screen; DOS keyboard (lib/errorkbd.js) on touch, or the phone's.
                        A second voice, the NARRATOR (turn field "narration", default Athena, clean, outside the machine, no
                        effects), reads what happens before ECHO speaks, plus chapter titles, opened files and the ending
                        (SETUP: NARRATOR, NARRATOR VOICE, READ FILES, READ CHOICES). iPhone: navigator.audioSession 'playback'
                        and a looping silent clip so the voices play with the ring switch on silent.
                        Goes quiet for 80 s and ECHO speaks first. localStorage echo.save / echo.cfg / echo.runs / echo.name;
                        test handle window.__echo
  games/tussen-de-linies/  Tussen de Linies (LINIES.HTM): you're the interpreter on a training field, between Dutch
                        instructors and Ukrainian trainees. Listen inside a speaker's circle, keep it (3 slots),
                        bring it to the arrow and pick the right translation (NL <-> UA quiz). Solo = 5 days with
                        scores; SAMEN = 2-4 players in room tussen-de-linies/<CODE> (?room=CODE): the oldest player
                        hosts the game and sends the whole state 8x a second, the next one takes over if they leave.
                        The sentences are in PHR near the top of the file; DAYS sets how busy each day is
  glasses/              Home screen for Meta Ray-Ban Display glasses: 3D app slider (swipes or head motion), big clock
                        with compass above (DOS look; colour, sounds and head motion set in glasses/settings/)
  glasses/mini/         Mini Hub: Clock, Counter, Dice, Snake (open one directly with ?app=clock|counter|dice|snake)
  glasses/hud/          Target HUD: dot-matrix horizon/tilt display with simulated targets (head-motion sensors)
  glasses/flight/       Dot Flight: wireframe flight sim steered by where you look
  glasses/synth/        SYNTH.EXE: synth sequencer + drum machine played with Neural Band hand motion (3D DOS style)
  glasses/crumbs/       CRUMBS.EXE: breadcrumb trail recorder with turn-by-turn navigation back to the start
  glasses/geolock/      GEOLOCK.EXE: pinch to lock a spot, then an arrow (3D or 2D), compass line, radar or 360 view
                        leads you back, with optional voice directions (or voice only, screen blank).
                        Spots + settings at /api/hud/<CODE>/geo; arrows.js is shared with /hud
  glasses/spectrum/     SPECTRUM.EXE: spectrum analyzer (bars, 3D, waterfall) with LP/HP/BP/notch/peak filters
  glasses/drunk/        DRUNK.EXE (Drunk-o-meter): walking stability game - WALK THE LINE (head sway/tilt, straight line,
                        Neural Band hand steadiness) and EGG & SPOON (keep a virtual egg on a spoon). Settings + results:
                        /api/hud/<CODE>/app/drunk, set on error.blue/hud (DRUNK screen). Just a game, not a sobriety test
  glasses/devil/        DEVIL.EXE: run from the devil. He rises 200 m away (real GPS spot) and walks at you at 4 km/h;
                        world-locked 3D view from the head sensors, steps from the accelerometer
  glasses/settings/     SETUP.EXE: compass under clock, head motion (speed, invert), HUD colour, sounds, full screen HUD, apps on home,
                        and the 6-letter CODE that links the glasses to the control panel
  glasses/presence.js   tells the control panel the glasses are on and which app is open (every glasses app loads it)
  glasses/yaro/         Yaro-Vission: the wearer gets orders (move, take, jump, hug, dance) from the CON page
  glasses/con/          Yaro-Vission CON: live first-person view from the wearer + game controls (error.blue/glasses/con)
  glasses/coms/         COMS.EXE: see the phone's camera, hear its mic and get its text read out loud (link.js = the link)
  coms/                 COMS phone page (error.blue/coms): send camera (front/back), mic and text to COMS.EXE
  radar/                Friend Radar (error.blue/radar): show a QR code, a friend scans it and sees you live on a radar;
                        accept them to see them back. Room friend-radar/<CODE>, positions end-to-end encrypted with the key
                        in the link's #part
  rlcd/mp3/             MP3.EXE's remote (error.blue/rlcd/mp3): songs, play, upload, alarms, made for a phone, over the
                        RLCD link (WiFi) or USB; see esp32/RlcdMp3/README.md.
  rlcd/                 RLCD.EXE (error.blue/rlcd): Chrome/Edge flasher for the Waveshare ESP32-S3-RLCD-4.2 (4.2" reflective
                        screen, 400x300). BACKUP (all 16 MB, MD5-checked) / RESTORE, a program list (programs.json, one folder per
                        program in programs/: CLOCK.EXE (esp32/RlcdClock), VISUAL.EXE (esp32/RlcdVisual), MUSIC.EXE
                        (esp32/RlcdMusic: the iPhone's song over Bluetooth as word art, 24 scenes, songs from the phone over WiFi on its speaker), RADIO.EXE (esp32/RlcdRadio: live
                        air traffic control from LiveATC through the speaker), HOMEFRONT.EXE
                        (esp32/HomeFront with HF_RLCD: the board as a Home Front screen), VOYAGE.EXE (esp32/RlcdVoyage:
                        Leviathan Voyage's map and ship, see "Voyage link"), MP3.EXE (esp32/RlcdMp3: the TF card's MP3s on the
                        speaker, dot-matrix and DOS clocks, cassette, tape deck and turntable views; 1.2 over WiFi too, see "RLCD link"),
                        Waveshare's FACTORY.BIN;
                        each sketch has a program.json, `tools/rlcd-fwpub.sh <sketch> <build>` publishes it; all of them show the
                        battery: percentage and a bolt while on USB power, from esp32/common/rlcd_battery, which
                        `tools/rlcd-battery-sync.sh` copies into each sketch), a control box per
                        program (data-prog = its "box"),
                        own .bin files (merged -> 0x0, trimmed; app -> 0x10000), and CLOCK.EXE's USB commands (SET TIME with this
                        computer's zone as a POSIX rule, WiFi, 12/24h, DOS/PAPER) plus a serial console. esptool-js from /cube/flash.
  eink/                 EINK.EXE (error.blue/eink): Chrome/Edge flasher for the Elecrow CrowPanel ESP32 2.13" E-Paper HMI
                        (250x122, CH340 USB). BACKUP (all 8 MB) / RESTORE, programs.json (written by tools/eink-fwpub.sh):
                        CLOCK.EXE (esp32/EinkClock, one face NEXT HOURS: big time + weather now and in 3/6/9 h, Open-Meteo every 3 h, deep sleep between minutes also on USB, light sleep during screen updates, MENU button = power save with a moon by the battery icon, see its README), own .bin files, and CLOCK.EXE's USB commands
                        (SET TIME, a face picker with pictures, 12/24h, paper/ink, language, upside down, WiFi with SCAN,
                        sunrise location, WORLD cities, a live picture of the board's screen, screen chip) plus a serial console.
  rifle/                SPACE RIFLE (error.blue/rifle): GPS + compass laser tag for phones. Join by QR (room space-rifle/<CODE>,
                        encrypted like Friend Radar). The phone's top edge is the barrel; a red-dot scope shows a fisheye 3D
                        neon grid world (own canvas renderer, drawn at half resolution) with wireframe troopers where the
                        players really are. Hit zone widens with GPS error. 3 hull, 5 cells, shield, respawn, practice drone
                        SPOT: point at a player you can see and the compass fixes their direction (mutual spots averaged,
                        fades after 3 min). Steps + compass move you between GPS fixes (dead reckoning)
  lib/qrcode.js         QR code generator used by radar/ and rifle/ (MIT, Kazuhiko Arase)
  dock/flash/           ERROR.SYNC DOCK · FLASH WITH CHROME (error.blue/dock/flash): the dock firmware 2.3 for a Seeed XIAO ESP32S3
                        (manifest.json + one merged .bin at 0x0, source esp32/DockInstaller), with two wiring drawings (A: a split cable, nothing soldered on the XIAO; B: FunKey on
                        the XIAO's USB-C with a bought or homemade USB-C to micro-USB cable, charger 5 V through a diode on its 5V
                        pin), LINK (nvs.js: the WiFi and the choices written along with the firmware, or alone), the WiFi setup by phone (WiFi ERROR-DOCK) and the light's patterns. Web Serial + esptool-js from /cube/flash.
                        FLASH.EXE lists it as ERROR.SYNC DOCK.
  xiao/                 XIAO.EXE (error.blue/xiao): Chrome/Edge flasher for the Seeed XIAO ESP32S3 Sense (the one with the camera).
                        programs.json written by tools/xiao-fwpub.sh. MICRO.OCO (esp32/XiaoMicro): WiFi search + password, the
                        app's login code, a camera test, battery settings and wiring, all over the cable.
  sandman/              The Sand-Man (error.blue/sandman): the whole story by E. T. A. Hoffmann as a narrated 3D story game, with trailer page.
                        index.html + data and mp3 files, built elsewhere (project doc "zandman-volledig-spel"). Not in games.json, noindex.
                        The theme is two tracks in the game: m_thi (instruments) and m_vox (singing, only when nobody speaks).
  dawn/                 Dawn drone (error.blue/dawn): drone race through 14 gates over a lake at sunrise, Three.js, one file. Not in games.json,
                        so not on the home page. Installable (manifest, sw.js "dawn-v1"); best time in localStorage "dawn-drone-best".
  opz/                  MINI MIX for OP-Z (error.blue/opz): generates kick, snare, hats, bass, melody, chords and sends them to an OP-Z
                        over BLE-MIDI on channels 1, 2, 3, 5, 6, 8 (the OP-Z listens per track position). NOT listed in games.json on
                        purpose (noindex). One file. iPhone needs the Bluefy browser (Safari has no Web Bluetooth); Web MIDI is the
                        fallback elsewhere. gen() = patterns, genForm() = intro/build/drop, notesAt() = what sounds on a step,
                        packets()/pump() = BLE-MIDI. localStorage "opz-mix".
                        Bluefy: no name filters (empty list), write calls may be missing or hang, so findWays()/pump() switch between
                        them and soundCheck() asks what is heard. Learn = takes the drum note from a key on the OP-Z. MIDI tester
                        (tRun/tHit): one channel through notes 0-127. OP-Z already paired with iOS: use Web MIDI Browser.
  micro.oco/            MICRO.OCO (error.blue/micro.oco): the web app of that camera, live picture, battery, signal. NOT listed in
                        games.json, the timeline or anywhere else (the owner's wish; noindex). The login code is not in this
                        public repo: it is set on the flash page and kept as a hash in the MICRO Durable Object (src/micro.js).
                        Guard: a notification when somebody comes closer along a drawn path (src/micro_guard.js).
                        Claude's eyes: a private MCP link for a custom connector in Claude (src/micro.js, "mcp"): look, watch,
                        listen (words + loudness, src/micro_ear.js; the sound is not kept), recent_alerts. check.jpg is
                        the CC0 cat from scikit-image, for /api/micro/check.
  mini/                 MINI.EXE (error.blue/mini): the Chrome flasher for the Waveshare ESP32-C6-Touch-LCD-1.47: MOUSE.EXE
                        (Bluetooth touch mouse), GLOVIA.EXE (Glovia in her hut), BUDDY.EXE (Claude desktop's Hardware Buddy), FACTORY.BIN. Each program
                        has a WIFI SYNC switch: which of its two builds goes on. See esp32/MiniMouse/README.md, src/mini.js.
  flash/                FLASH.EXE (error.blue/flash, APPS tab, logo `flash`): every board flasher as an app on one home screen.
                        Pick a board and its window opens with the programs its flasher has (read live from rlcd/, knob/,
                        eink/ programs.json, the cube's cube/bios/catalog.json + each firmware.json, the C3 page's app menu
                        and manifests, the FM-1 page's APPS list, the Home Front manifests); a program opens its flasher with it ready (?p=id, #app).
                        flash/#rlcd opens that board. A new board: add it to BOARDS in flash/index.html. Every flasher page
                        links back with ALL FLASHERS.
  flight/               FLIGHT (error.blue/flight, ONLINE tab, logo `flight`): the Real World drone game on one screen.
                        index.html = the remote (DJI Fly style: telemetry, map window, rails, settings, album) with the
                        3D view (3d.html?ctl&single, three.js) in an iframe behind it; touch sticks are a virtual gamepad
                        ("Touch sticks") so stick modes, flips and expo apply. Phone sensors are read on the top page and
                        passed to 3d.html (earth.phone.orient / motion / gps): LOOK AROUND (gyro), TILT TO FLY, MATCH REAL
                        NORTH (deviceorientationabsolute / webkitCompassHeading), step walking (accelerometer), GPS dot on
                        the map + WALK WITH YOUR REAL POSITION. Live weather from Open-Meteo. Control schemes: Sticks,
                        Phone motion (tilt to fly, left stick climbs/turns; tilt range, dead zone, smoothing, invert,
                        turn-by-pointing, HOLD button) and Look and fly. HOME tab: the home point follows the phone's
                        GPS; tracking Off / Lock on / Follow / Circle (rail button cycles); you are shown as a marker,
                        a person, a car or bus (snapped to OSM roads) or a Dutch NS / German ICE train (snapped to
                        rails) with OSM stations built as platforms with name signs; Follow chases a car or train from
                        behind along its road or rails (GPS speed/heading dead reckoning between fixes). Traffic
                        (realworld_traffic.js): instanced cars, buses and cyclists driving the OSM road and bike network,
                        headlight pools on the road at night, street lights along streets (OSM lit=no respected).
                        3D map (realworld_map3d.js): the map window can show the scene from above, rendered to a target,
                        ACES tone mapped and read back async. The world streams with the drone: recentres ahead of it,
                        keeps the old far ring ("ghost") until the new one is built, Overpass results cached per cell.
                        Safety: separate battery / distance / height limits. GYRO / TOUCH camera button in the top bar.
                        Later: every screen element and glasses-display part can be switched off (HUD tab) or auto-hidden
                        after a few seconds; both maps follow you or pan freely; waypoints (tap the map) shown as pins in
                        the camera view with "fly there"; Fly here / Jump here also outside the loaded world; camera
                        recentre button; FPV flight mode (acro rates or angle, thrust + gravity, uptilt camera); roofs
                        textured from the satellite photo; Voyage mode for long trips; a zeppelin hangar
                        (realworld_hangar.js) that can be flown into, movable from the map. Generated files: built from
                        the XREAL "Real World" project (build_realworld.py + flight/build_flight.py), so a change there
                        and a rebuild replaces them
  hindenburg/           HINDENBURG (error.blue/hindenburg, APPS tab, logo `ship`): LZ 129 at full size in Airship Hangar 1, Frankfurt.
                        three.js 0.187 (jsDelivr), no build step, plain modules in js/: core (hull radius, materials, batcher, floors and
                        solids for walking), hull (skin, frame, gas cells, fins, engine cars), decks (A and B deck), car (control car),
                        keel, props (luggage, coats, tools), hangar, paint (wall paintings), post (AO, glow, tone), places (the list), main.
                        x = the ship's own ring numbers in metres (tail 2, nose 247), y from her axis, z = starboard.
                        Layouts follow the plans on airships.net. Two looks (setLook): warm wood and bare metal (default) and "1936" (the
                        colour photographs). Layers skin / cutaway / cells / frame, time slider (sun and shadows), doors, engines.
                        localStorage hindenburg.v1; ?at=<place id> opens at a place, ?plain switches the post effects off.
                        Full FPV button (or F): full screen, no panels, mouse captured, WASD/Shift/Space/C/E.
                        js/walk.bin = where a body does NOT fit (Int16 triples x/.07, level y/.4, z/.07; level 0 = hangar floor on a .2 grid),
                        worked out from the drawn meshes. Rebuild it with tools/hindenburg/bake.py after moving any geometry.
                        js/manifest.js lists the 110 invented people aboard (50 passengers, 60 crew); people.js furnishes each berth from it, pictures.js draws their wall pictures.
                        js/stations.js: a seat for each passenger, a work place for each crewman, the wall maps. js/tips.js: name and function of every control (box + text).
                        js/startup.js: the 22-step start-up in FPV with the yellow line. js/nav.json is its route network: run tools/hindenburg/nav.py after every bake.
                        crew.js seal()/outside()/guard(): once the hatches are shut (gang() in voyage.js) no way leads through the control-car ladder, the
                        gangways or the hall floor; they only shut when nobody is outside; guard() puts anybody without a floor back where he last stood.
                        Input: SET.ctrl auto/key/pad, SET.padId; walking with the mouse caught = S.fpv (S.fs: with full screen), main.js enter()/leave()/relock().
                        js/float.js + floatsim.js: "How she floats", the page about the gas and ballast board (error.blue/hindenburg/#floats, start page, ship's paper,
                        E or H at the board): ten lessons, free flight, what one pull sets going. floatsim.js is the physics alone; window.__flo for tests.
                        live/: the second screen (error.blue/hindenburg/live, phone first): story, ship cut open with the crew, crew overview. js/link.js in the game sends
                        p/d/w/g/s/pic over room hindenburg/<CODE> (lib/gamelab.js) only while somebody looks; Menu > On your phone gives QR and code. live/ship.js is
                        taken from the drawn ship: when decks or crew change, make it anew (CREW must keep the order of crew.list).
                        js/serve.js + serve-say.js: "Serve aboard", the voyage played as one of the 60. The player IS that actor (a.you): crew.js hands him his order
                        queue (crew.you), so team jobs, reliefs and repairs wait for him. debt per system -> woes (WOES), nobody knows what nobody saw (wit, tell, visit).
                        Saved in game.serve / game.late. serve-say.js is plain text for node (voices.py); test/srv.py style bots drive me + S.pts.
                        T: S.choose/S.become changes the person in mid voyage (serveNow/serveEnd); whatever was in his hands goes on in both directions.
                        js/xreal.js: XREAL One/One Pro head tracking through the local bridge (ws://localhost:8765/ws, calibration shared with /voyage as lv-xr-cal),
                        side by side 3D (post.render's part, camera.userData.skew); the page is moved into #eyeL and copied to #eyeR.
                        xrMode vr/half/screen (U), Y levels, R straight ahead; xrDot: an open window hangs in space (style.translate) and #xdot in the middle presses what is under it.
                        js/world.js: uniform rz (SET.real > 0) switches the twelve realism steps of the country, sea, clouds, sky and trees; 0 is exactly the old look.
                        js/film.js: SET.real 2, the default: six passes, each with its own weight in FM (all 0 = SET.real 1): worn mountains (relief.png, baked with
                          tools/hindenburg/erode.c, seed 11), rock/snow/vineyards, 64 real waves, scattered light, clouds one can fly into + fog banks + light shafts, film
                          camera (post.js, SET.cam). The Rhine gorge is laid (W.lay) after the turn at Frankfurt cathedral and kept in the save (game.rh); mountains come
                          where the map of the world has them (owner.js country). JS height() and GLSL must stay the same. Too slow: main.js loop lowers film.q, then film.off.
                        js/humans.js: the crew as real people (SET.folk, default on; not on touch). MakeHuman base mesh, skins, hair, clothes, eyes, teeth (all CC0), packed by
                          tools/hindenburg/people.py into people/ (people.bin + pictures; source: git clone github.com/abdulrehman043/humanforge, assets/human). Every face
                          comes from the looks of folk.js (seedOf): shape() -> fit() onto the 24 bones of folk.js -> build() one mesh with five materials. Figure.apply calls
                          HI.lod: near (people.far, 24 m) the person, further the simple figure of folk.js. Do not mix up with js/people.js (cabins, luggage, passengers).
                        js/minds.js: SET.mind 'rules' (default) or 'ai'. With 'ai' everyone of the crew is asked on his own what he does next (src/hindenburg.js,
                          POST /api/hindenburg/mind, Workers AI, limit HIND_DAY_THOUGHTS 1000 a day). Four people every 30 s; the decision waits in a.will for leisure() / run().
                          No answer or limit reached: the rules go on. Watches, orders, alarms and scenes always come first.
                        live/ pages: My post (serve.js S.phone, message m: task, offers, questions, mishaps, record), Crew, Ship (map, systems from message y, weather), Tasks, Story. Crew opens on Now: task, post, standby, relaxing, asleep (st5 in live.js), with Take over on every row.
                        The phone can act: be, pick, ans, order, eve, follow, beside, fav, pause (voyage.js act). Test both together with tools/hindenburg/lv.py.
                        js/owner.js: the guest is the owner. Orders to the captain (height, speed, course, stand still, land, cast off, a way on the world map, withdraw), his objections, and free flight away from the timetable:
                        O.G is the real place on the globe, O.free says she has left the plan, O.gap and O.shift put the clock right when she comes back. New York as a destination leads into the ending of the story.
                        js/owner-say.js: what is answered (all spoken: tools/hindenburg/voices.py) and how each order is divided into tasks (JOB, same words as routine.js). js/earth.js: land.js coastlines, real airfields, high ground, planner with fuel stops.
                        js/worldmap.js: the map of the world, the same one in the game, on the chart table and in live/. Tests: tools/hindenburg/ow.py a|b|c|d and lo.py (from the phone).
                        #sail: the sheet that covers the hall while the voyage loads. Screen display: #vinfo top right, one person top left, #vbar hides itself.
                        js/ship.js: the ship's running state (engines, current, gas, water, rudders, compass, air, time). js/instruments.js: needles, displays, moving controls,
                        and the USE table: [label name, verb, what E does, live reading]. A dial goes live by drawing it with dials.X; a moving part with Batch.part(id).
                        js/labels.js + labels.json: the name plates. After moving an instrument run tools/hindenburg/plates.py, which finds a free flat place for each.
                        tools/hindenburg/use.py uses every control once and reports dead ones.
                        tools/hindenburg/mis.py plays the whole start-up by following the line; run it after moving walls, doors or controls.
                        js/hull.js bridge(): the engine car's door and the lowest panel of the hull door fall outwards and meet; together they are the way across.
                        js/gi.js + gi.bin, gi36.bin: bounced light on a grid. After changing rooms or lamps: gcc -O3 -march=native -ffast-math -fopenmp tools/hindenburg/gi.c -lm, then gi.py 64.
                        js/art.js + art.json: posters, photos and prints, and where they hang. tools/hindenburg/hang.py finds flat free walls, cop.py finds signs lying exactly in the plane of a wall, cut.py and loose.py look for things cut by walls and beams that end in the air.
                        js/map.js: the cutaway map (M). The deeper cut into the rooms is in gi.js (clipping_planes_fragment).
                        js/systems.js: the Systems view. Things are node(), what runs between them is edge(); both read ship.js.
                        gi.js hl: no daylight inside the hull; the lamp rows of keel and axial walkway are worked out for the whole length in the shader (positions must match keel.js and hull.js).
                        systems.js setTech(): the technician view (T), the same systems drawn through the walls while walking.
                        js/plant.js: machinery and lines the systems need (air heater, tanks, ballast bags, rudder motors, hoses and cable from the hangar wall, belly searchlight).
                          AT holds every position; systems.js draws its lines to those points. tools/hindenburg/ends.py lists points of the technician view that touch nothing.
                        js/car.js drives[]: gear and running chain of both wheels, turned in instruments.js. gr.py checks that gear and wheel agree.
                        Names in b.part() must be unique in the whole ship (core.js warns). back.py: is there a wall behind every telephone; flo.py: what moves when the wheels turn.
                        js/main.js gasUp(): loading screen, 16 gas cells filled by real progress.
                        Voyage mode (js/voyage.js, loaded on demand; ?test=1 gives __h.voyage(), __h.voy.jump(phase)). One plan, several files:
                          script.js + journey.js: the written story, part by part (cam/fx/do/until/lines). chief.js: what breaks under way (state in ship.js S.f), who notices, orders, mends, reports, and the log.
                          duties.js: watches and each man's own work. routine.js: team jobs by the clock, handing over the watch. talk.js: unwritten small talk.
                          crew.js: walking, ladders, places (spots), poses. space.js: nobody overlaps, ever (push apart, else go back one step). stand.js: where to stand so nothing is reached through.
                          folk.js bodies, audio.js sound, settings.js, world/real/frankfurt/city/newyork.js country and towns, tower.js mast, bow door, bridge.
                          Voices: tools/hindenburg/voices.py speaks every line that has no file yet (Kokoro model + accents); run it after changing any line.
                          Since 28 Dec 2026 all 3,251 lines are ElevenLabs v4 recordings, one voice per person (tools/hindenburg/eleven/cast.py): mk.py writes one text per
                          person, the recordings are cut at the pauses by what is heard in them (split2.py, fix.py), made as loud as before (fin.py) and heard again (ver.py).
                          voices.py is then only the stand-in for a new line until that line is recorded. Changed recordings: raise ?v=el1 in audio.js. The crew's song is still song.py.
                          Checks: vy.py (pictures), cap.py (bodies against bodies), wallc.py (bodies against the ship), stand.py (writes stand.js; run after moving furniture or controls).
                          Not history: the docking at the Empire State Building, the crossing from Frankfurt in May 1936 with crew only, all names. Hall direction (264 deg) is an estimate.
                        Landing wheels: S.leg/leg2 (1 down, 0 up), doing.gear(), js/gear.js (bays, doors, legs, wheels), levers lg0/lg1, lamps lgl0/lgl1.
                        Before every push run tools/hindenburg/stamp.py (puts one version on all modules, so cached old files never mix with new ones).
                        Separate from hangar/ (the PATHFINDER)
                        Voyage extras: board.js the book (B/J, Menu): story board, crew, ship, places, saved voyages. It shows only what was lived:
                        tales.js holds the texts (CHAPTERS with beats, TALES per scene, LIVES per person in parts), keyed by script lines and scene names.
                        save.js: localStorage hindenburg.saves (8), pictures in IndexedDB hindenburg/pics. Phases 8 and 9 resume at the same hour, others at their beginning.
                        ranks.js: who answers to whom and how an order travels. spots.js: places on the d-pad / keys 1-4 (hindenburg.spots).
                        chart.js + coast.js (Natural Earth 1:50m): the chart on the table and in the book; TRACK = hour, lon, lat. drone.js: the drone.
                        field.js: the airfield round the hall (outside the hangar only in a voyage). js/wall.bin: the real walls (Int16 x/.07, level, z/.07):
                        crew may brush past chairs, never walls. Rebuild with tools/hindenburg/wbake.py after moving walls (after bake.py).
                        meals.js: dishes piece by piece, menu by day and hour (DAYS), the board in the mess; the static table (part `laid`) is hidden in a voyage.
                        sleep.js: nightclothes, sleeping positions, a blanket draped over the figure as it lies.
                        Ladders (crew.js mayClimb/queue, space.js free): one direction at a time, the far end is cleared first, two men and then the other
                        side; whoever has not moved for 7 s (16 s in a queue) is let through by everybody. Test: ldr.py.
                        Own scripts, friends, tasks: plans.js holds the text (PLANS: 60 people, what each wants and three steps with hour,
                        partners, place, lines; THREAD: the cat; CIRCLES: 14 circles of friends). voyage.js plays the steps (due, ownStep,
                        lives2; game.own = steps behind, game.told = really happened), evenings.js the circles (real Skat, Yacht, dominoes,
                        chess, song; "nip" hides its flask when an officer or the player comes within 8 m). No alcohol before a watch.
                        tasks.js: one model of every task (order, chain, steps, progress, what it keeps in order: SYS). A system runs down by
                        the hour, finished work fills it, the lowest breaks first (chief.js C.due). RT.begin(w, {you}) = the player's order.
                        taskpage.js draws Tasks and the chain of command for the paper (board.js) and the phone (live/) from snap().
                        weather.js: eleven weathers by hour of the crossing with their general plan (same words as the faults in chief.js),
                        fall.js: rain, snow, hail, rainbow, icebergs. New text needs `python3 tools/hindenburg/voices.py`; the song is
                        tools/hindenburg/song.py. Text modules that script.js imports must not import three (voices.py runs them in node).
                        works.js + worksim.js: "How she works" (error.blue/hindenburg/#works): one sim per system and the whole ship as a net.
                        Start: main.js `ask` asks before anything is loaded (voyage or explore, new or saved). Look of start page, book and settings: the
                        newspaper block at the end of the CSS (Old Standard, OFL). `?test=1&ask=1` asks in tests too (askt.py).
                        crew.js `walls` keeps people out of walls, `drawn` is where a person is shown (still while standing). Tests in tools/hindenburg:
                        mv2.py (waiting, asking, given up), wstep.py (steps through walls), jit.py (trembling), cam.py (camera jumps), whole.py (all parts).
  map/                  MApP (was ZONE; error.blue/map, ONLINE tab, logo `zone`; error.blue/zone forwards here). Full screen web app
                        (manifest.webmanifest, icons, /sw.js; SET → FULL SCREEN / INSTALL APP, iPhone: Add to Home Screen): the 150 m around you, rebuilt from OpenStreetMap as a glitchy low-poly neon
                        city. GPS = where you are, phone sensors = where you look (or drag), FREE = walk with the stick/WASD.
                        On a road at speed (over 18 km/h for 2.5 s, within ~15 m of a street) a light bike drops in and rides
                        that road in your lane (left-hand countries too); it docks after ~6 s slow. BIKE = ride it yourself.
                        AUTO = the bike stays on and rides exactly on your GPS spot (no road snap). Riding/walking away by hand:
                        an amber pillar + radar marker + HUD line show your real GPS spot, TELEPORT TO ME jumps back.
                        LEVEL (or double-tap right half, R) = look straight ahead; with phone sensors it takes how you hold it now.
                        On the bike, VIEW (or C / pad Y): CHASE (drag swings round; stays put in AUTO/GPS), COCKPIT (you sit on it:
                        dashboard, the phone's sensors are your head, relative to how you hold it at LEVEL), LOOK AROUND (drag all round,
                        pinch/wheel distance), HELICOPTER (a director cuts or swings between chase shots: trailing, side track, reverse,
                        overhead, orbit, roadside fly-by, wide telephoto; letterbox + REC; tap = next shot), TOP DOWN (pinch = height).
                        In AUTO/GPS the left half of the screen looks around instead of switching to FREE.
                        SET has two tabs. GRAPHICS: STYLE (NEON, TRON, VAPOR, MATRIX, BLUEPRINT = colour grading in the post pass),
                        COLOUR FILTER (VHS, NIGHT VISION, THERMAL, B&W + strength), sliders: lens distortion, fisheye, wide angle (FOV),
                        grain, mist (fog), rain, bloom, colour split, scanlines, glitch; TIME OF DAY: REAL (the real sun at the map spot,
                        so night there = night in the game) or SET (slider, local solar time); day lights the city, lamps go off, sun/moon.
                        Tap the radar (or M) = MAP: the 3D camera goes up above the city (drag = move, pinch = height, N↑/heading-up,
                        ◎ = back to you). Tap a player (or their chip) or any spot, then TELEPORT: you land there in FREE and walk
                        around with the others. GPS = summon yourself back to your real spot.
                        NEAR = see other ZONE players within 200 m (opt-in, S.mp). Rooms /api/room/zone/<CELL>: 420 m map cells
                        (8 chars, base36 row+column), from your real GPS; you listen in the up to 4 cells around you and send in your own.
                        Messages {t:'s',u,n,la,lo,y,m,v,c,rla,rlo} (la/lo = your avatar, also in FREE after a teleport; rla/rlo = real
                        spot, 4 decimals, decides the 200 m) / {t:'away',u} (far-away demo city) / {t:'bye',u}.
                        DEMO = fake GPS that drives (or walks) the real streets. Map: OpenFreeMap vector tiles (OpenMapTiles,
                        no key), then Overpass, then a made-up SIMULATED SECTOR when offline. zone-worker.js decodes the tiles
                        and builds 64 m chunks off the main thread; three.module.min.js = three.js r170 (MIT).
                        Testing: ?lat=..&lon=..&auto=1 (skip the start screen), ?src=ofm|ovp|synth, ?demo=drive|walk, ?fx=high|low|off
  glasses/mykolai/      Святий Миколайчик: find the gifts left for Yaro (3D radar, close-up finder, pick up at 7 m)
  glasses/room404/      ROOM404.EXE (Room 404): a small 3D room you look round with head motion, like VR. Pinch = walk/stop,
                        hold pinch = walk, pinch twice = take or put down (table, chairs, shelf, sill, floor, on the dice).
                        Neural Band wrist twist spins what you hold. Lamp switches, the door doesn't open. Own z-buffered
                        renderer; the room's state is kept in localStorage "room404.state"
  glasses/SM/           Святий Миколайчик gift page for phones: leave a gift on the spot where you stand (error.blue/glasses/SM)
  hud/                  Glasses HUD control panel for phones (error.blue/hud), ERROR-DOS look, installable web app:
                        connected or not, app in use, live preview, show/hide apps, HUD settings, GeoLock settings and
                        saved spots, Святий Миколайчик and Yaro-Vission pages. Uses /api/hud/<CODE> and the live link.
                        Edit public/hud/ directly (index.html, sw.js, manifest.webmanifest, icons)
  other/funda/          Funda EYE (error.blue/other/funda, was FUNDA WATCH): price, views and saves of a house on funda.nl over time,
                        earlier prices (3D bars), notifications (price, status, saves, every N views) and how often
                        to check (once a day by default), set at the bottom of the page. Installable web app (sw.js,
                        manifest). The server reads Funda from the cron in wrangler.jsonc (src/funda.js); the houses
                        watched are in FUNDA_WATCH at the top of src/funda.js. Page: ?id=<funda number> for another one.
                        Neighbours (buren.js + src/buren.js): WOZ values of the houses within 150 m (PDOK, BAG,
                        WOZ-waardeloket; cached, at most 30 lookups per request), 8 charts and a 3D map
                        (maplibre/ = MapLibre GL JS 4.7.1, BSD-3; PDOK base map / aerial photo). Cyberpunk view:
                        cyber.js (three/ = three.js r170, MIT): neon city of the same buildings, fly over or walk
                        Rapport (rapport.js, at the bottom): a private report on the sale (verdict, views per day,
                        sold houses nearby, value estimates, market, a 3D paper "price street", 5 ideas with tools:
                        price tester, viewing log, 122/133 m2, listing text, bid checker; the owner's own money).
                        Its words and figures are only in rapport.enc (AES-GCM); the key is in the owner's link (#k=...)
                        and stays in localStorage. The plain text and the key are NOT in this repo, never add them.
  sleeve/               SLEEVE (error.blue/sleeve): paste a YouTube link, get an MP3 with title/artist/album/year and the
                        album art inside (thumbnail with black bars trimmed, or your own image; square crop you can drag).
                        Private: unlocks with the station key (cookie). Not in the ERROR-DOS menu, noindex. The page is built
                        from sleeve/static/index.html by sleeve/make_site_page.py. More under "SLEEVE" below.
  other/speach/         Speech trainer (error.blue/other/speach): the ORANGE COY opening speech in Ukrainian, one sentence
                        at a time. Tilt right or tip the top away for next, left or toward you for back (or flick); swipe and
                        buttons too. Holding still 2 s or tapping the level bar re-centres. Reads each sentence aloud
                        (on by default). Pronunciation line (English- or Dutch-style), English meaning, practice mode, 60 s
                        silence timer. The sentences are in the D array at the top of the script in index.html.
                        Installable web app (manifest.webmanifest, sw.js, icons): opens offline, portrait, full screen
  other/farewell/       Farewell interpreter trainer (error.blue/other/farewell): the ORANGE COY farewell speech (ATF-C 15),
                        to interpret live into Ukrainian. PRACTICE: the English sentence is read aloud, a beep, then a ring
                        counts the time to interpret it (from the Ukrainian model's syllables x Generous/Normal/Ceremony);
                        Done ends early. After: straight on / peek at the model / model + rate (Good/Shaky/Missed, "Weak
                        ones" deck). Mic: Record me (MediaRecorder, kept in memory) or Check me (uk-UA speech-to-text,
                        marks which key words of the model were heard). Applause/coins cues, Lt Col part with practice
                        lines in another voice. SCRIPT (EN/UA, notes, cover mode), WORDS (glossary, Lt Col lines, quiz),
                        STAGE (black teleprompter for the ceremony, tap right/left). Speaker he/she switches verb forms.
                        Text in SECS / LTC_RAW / GLOSS at the top of the script; terms match other/speach. Installable,
                        noindex, not in the ERROR-DOS menu.
  other/mend/           Mind, was Mend (error.blue/other/mend; error.blue/other/mind forwards here): for a broken heart and loneliness. Not in the ERROR-DOS menu or
                        games.json on purpose (noindex too), reachable by link only. Kintsugi heart that fills with gold
                        per kind act today, days since it ended, feelings, breathing, unsent letters, "remember why",
                        wait-out-the-urge timer, messages to friends, helplines. Daily check-up (#checkup) and daily report
                        (#report): src/mend.js writes it with Workers AI (Llama 3.3 70B) from the last 14 days, earlier
                        reports, answers to its questions and the profile it keeps. Logs sorted by kind, backup file / text
                        / copy, restore. Cloud: private 24-letter code per phone (only its hash is the D1 key, mend_user),
                        /api/mend/data GET PUT DELETE, /api/mend/report POST (3 a day per code). localStorage "mend.v1"
                        Installable web app (manifest.webmanifest, sw.js, icons): opens offline, portrait, full screen.
                        On iPhone the home-screen app has its own storage: link the cloud code there once
                        Background music: almost-blue-in-green.m4a (AAC 128k, from the owner's file), starts on the first tap,
                        music button top right (off is remembered, S.music), pauses when hidden; not cached by sw.js
                        While the music plays the whole app turns blue with a warm yellow-orange glow (html.blue, .glow;
                        the heart's points turn blue, its seams orange-gold) and fades back to rose when it stops
                        Heart: a 3D heart of ~2200 points on a canvas (#h3, H3 in the script): springs, heartbeat (calmer as
                        more seams are mended), slow turn, drag to turn, points move away from a finger, tap = throb. Eight
                        jagged seams round it are dark when open, gold when mended (one per kind thing today); glow inside.
                        Daily reminder: Web Push via /api/push keys, /api/mend/remind + mendCron in the 30-minute cron (skips
                        days with a check-up), or /api/mend/reminder.ics. iPhone: only in the installed app
                        Train tab (#train, replaced Breathe; #breathe still jumps to the breathing card there): six life areas
                        (sleep, body, people, letting go, mind, growth) scored 0-100 from the last 7 days (scores()), a life
                        wheel vs the week before, XP and levels per area, and three daily drills for the weakest areas:
                        /api/mend/train (Workers AI, progresses from earlier drills and notes) or Mend's own drills (LIB).
                        Drills with a tool (breathe, write, wait, reach) finish themselves when that tool is used
                        Spoken report: the report as a script (what happened, what I notice, what to do tomorrow, one question),
                        read by a woman's voice (/api/mend/voice: Deepgram Aura asteria / luna / athena / stella, cached 30
                        days). Plays by itself after a new report (the check-up tap unlocks audio on iPhone), music ducks;
                        falls back to the phone's own voice
                        Look: ERROR-DOS green phosphor on black (VT323, #39ff7a on #031208, scanlines, [ BUTTONS ], double
                        borders); while the music plays it turns DOS blue (#0010a0) with an amber glow. Icon: green pixel heart
                        Check-up (Dec 2026): yes/no and scale answers only, one question at a time, each read aloud (sayOne,
                        next ones preloaded): 11 fixed questions (o 0-10, slq, lon, exT, hope 1-5; eat, mv, tk, exL, exC, self
                        yes/no) plus the open questions from the last report. Report questions are {q, type: yn|scale, low,
                        high}; answers saved on tap. A finished drill is rated 1-5 (d.rate). Old check-ups still read fine
  other/mind/           Forwards to Mind at error.blue/other/mend (keeps its #view). Internal names stay "mend" (path, API,
                        localStorage "mend.v1", backups app:"mend") so installs, data and cloud codes keep working
  other/stay/           Forwards to Stay at error.blue/games/stay (it started here, unlisted).
  other/praat/          Praat: a calm, simple Claude for on a phone (talk, photo of a letter, type; Dutch, Ukrainian, English). Not in
                        the menu; opens only with a personal link (/other/praat/#k=<code>&n=<name>, D1 praat_link keeps the hash
                        and the limit per month). src/praat.js, secrets PRAAT_ANTHROPIC_KEY and PRAAT_ELEVENLABS_KEY (live speech in; without it Whisper), speech out is the
                        phone's own voice. Conversations stay on the phone.
                        hoofd/ is the main app of the family member (#k=<other code>, D1 praat_family): messages that the two Claudes
                        pass on (praat_msg), an own Claude, the report (praat_log, only after the person said yes in the simple app),
                        the settings of both apps, notifications (praat_bell). src/praat_claude.js is a connector, so that any
                        chat in the Claude app can send a message. How it all works: the top of src/praat.js.
                        She knows old Ukrainian songs (src/songs.js, only words nobody owns) and hums five tunes (tunes.js, made in
                        the browser). Russian gets a Ukrainian answer after "Ні, треба державною мовою!". The office: praat-kantoor/.
  other/whoami/         ASTRA.EXE (was WHOAMI.EXE; path, API /api/whoami, localStorage "whoami.v1" and backups app:"whoami"
                        keep the old name): a female life coach (fit, motivated, caring, mysterious, funny, playfully flirty,
                        never sexual) who gets to know you, gives feedback, lifts your spirit and gives one step at a time.
                        Built like Mind, not in the ERROR-DOS menu or games.json, noindex. Rounds: a mood check-in (1-5) + 4
                        questions, yes/no or 1-5 only, each read aloud (Deepgram Aura, female voices: asteria default, luna,
                        stella, athena, hera). After each round /api/whoami/round (src/whoami.js: Claude with ANTHROPIC_API_KEY,
                        model WHOAMI_MODEL, default claude-sonnet-5-5, else Llama 3.3 70B) writes her coaching ("said"), a
                        "boost" line, headline, portrait, strengths, facts, 1-2 next steps and 4 questions. 40 rounds a day
                        per code, WHOAMI_DAY_ROUNDS (400) for all. Her setting sense (SENSE tab): location (watchPosition,
                        rounded to 0.01°, names from BigDataCloud's client reverse geocoder, weather from Open-Meteo; home and
                        work learned from night / weekday-daytime places or marked by hand), time (day, part of day; when she's
                        opened), microphone (4 s after each round, classified on the phone: quiet, voices, music, traffic hum,
                        loud; never during her voice; no audio leaves the phone; TELL HER talks via /api/stt), camera (SHOW
                        HER, /api/whoami/see, description only). The page sends "setting" (now) and "senses" (patterns) with
                        each round. YOU: her face of ~2600 points (eyes, brows, lips glow; long hair; the jaw moves when she
                        speaks) lights up as she knows you more; strengths, mood graph from the check-ins, portrait, facts
                        with × = not true. STEPS: doing / done (a win, she cheers) / not for me. Cloud: private 24-letter code,
                        header X-Whoami-Code, D1 whoami_user. other/astra/ forwards here. Installable (manifest, sw.js
                        whoami-v2, icons rendered from her face)
  other/hand/           Hand zonder glas (error.blue/other/hand, unlisted, noindex): a 3D left hand in a holding pose, turned by drag; skin, clay or
                        wireframe. Own home-screen app, works offline. Mesh in hand-data.js (from the MIT generic hand of webxr-input-profiles)
  other/popspiegel/     Popspiegel (error.blue/other/popspiegel, unlisted, noindex, temporary preview): the robot doll copies the person in front of
                        the camera or in a video. MediaPipe Holistic (holistic/, with fingers) or Pose (pose/, without; both Apache-2.0) runs on the device; nadoen.js turns
                        points into bone turns. A video is first watched whole (max 60 s, 20 per second), then copied in sync.
  other/drone/          Glovia drone (error.blue/other/drone, unlisted, noindex): the FunKey Glovia in a small drone above the real world, in 3D, 28 fixed colours,
                        big pixels. BUILT: sources in tools/drone, "bash tools/drone/build.sh" writes this folder. No three.js, own WebGL2.
                        src/worker.js + geo.js: OpenFreeMap vector tiles (z14 near, z10 far) to meshes by rules; look.js: palette (rows: day/night, snow, mist, lamp) and shaders;
                        picture.js.txt: camera, sprites, rain/snow/mist, clouds of a far journey, amber ring and beam; head.js: tiles, sun, weather; flight.js: flying, orders, Glovia.
                        Weather is Open-Meteo at her own place, light is the real sun there, places come from the tiles first and else from Nominatim.
                        The real Glovia sits in a hidden iframe /other/glovia/m.glovia?hut (window.gloHut, same way as error.online): room(), now(), move() = order() in flight.js.
                        event(kind, text, lvl): 0 she knows it, 1 she may react (32 s apart), 2 she says something now. Fast (HOME.v) = she asks car, bus or train; setRide() draws it.
                        askPhoto()/gotPhoto(): she asks for a photo of a place and compares it with her own view (/api/glo/see, then MINI.show keeps it in her log).
                        Linking: whose() in flight.js: glovia.code + glovia.mini, else #k=<number> from big Glovia (Settings, Glovia drone: flyDrone in app.js), else the cookie drone_k (home screen), else a number.
                        The journal in the menu is MINI.journal(), a page a day; what she writes from here begins with "From the drone:". node test/real.mjs runs the real Glovia page against wrangler dev.
                        Sprites are baked from tools/erroroffline/app.c (tools/drone/bake); never draw her anew. localStorage drone.*. Test: cd tools/drone; node test/t.mjs <tiles> <out>.
  other/glovia/         Glovia (error.blue/other/glovia): a voice companion who gets to know one person: where they are, what they do
                        there, their days. Energetic, dry humour, caring, grown-up; a friend, never romantic. Not in the ERROR-DOS menu
                        or games.json, noindex. Not GLOVIA, the ship's AI of Leviathan Voyage (src/glovia.js, /api/glovia/).
                        voice.js = ElevenLabs' client (bundled); she is the ElevenLabs agent "Glovia" (id in app.js; prompt, tools and
                        limits live there: only pages on error.blue, 40 talks a day, one at a time, no recording, text kept 1 day).
                        The page starts each talk with {{now}} {{about}} {{places}} {{recent}} {{insights}} and her first words, and runs
                        her tools: remember, log_moment, name_place, recall, forget, look_around, look_camera,
                        listen_room, save_person. No talk buttons: she starts when the page opens (or at the first touch, where the
                        browser keeps sound off), stops 15 s after it is left or after 60 s of silence; a tap on the dots pauses.
                        brain.js = places (a minute still within ~100 m), visits, moments, facts, people, the journal (one entry a day; a day the
                        person edited has own:1 and is never rewritten; missed days are written at the next visit), merging of devices; test it with
                        Music: beats.js measures every song once (glo_beat), music.beat() drives the cottage, the dots, Harmen
                        and HJ-3. look/harmen.js = Harmen as a traced 3D figure in dots, look/hj3.js = HJ-3's panel, one lamp per LED.
                        node tools/glovia/brain.test.mjs. app.js = page, map (Leaflet + OpenStreetMap), her dots: 8 moods (MOODS), picked
                        by the [tone] each reply starts with. look/ = how it looks: book.js the journal as a 3D
                        leather book (Three.js; words stay real text on the page, snap() paints them on the sheet while it turns), beads.js
                        her dots as lit beads, film.js "Play this day" (told out loud: teller() in app.js has the agent tell the page live, the film follows the voice letter by letter), stamps/ pixel-art places (made with pixelcore), Caveat (OFL),
                        surface-maps/light-rig/realism.js from cinematic-3d (MIT). No 3D: flat paper and flat dots. Looks = looks.js: one list with
                        every setting of how it looks (key, kind, default), the panel, and the ready-made sets; app.js applyLook() passes them to the
                        cabin/ = her log cabin in the woods (three.js, own page in an iframe, ?app), her home since Dec 2026: room.js
                        builds it, body.js is her body on a skeleton, main.js the light, the weather, the ink lines, where she
                        walks and what the app may ask (window.cottage, the same words as the cottage). Looks > Cottage > Her
                        home switches between the two. Bump v= in app.js and main.js?N in cabin/index.html after changes.
                        Light: gi.bin holds the bounced light of every lamp apart (gi.js); after moving furniture or lamps run
                        tools/glovia/cabin-bake.cjs and bump gi.bin?N. Moods of the light: MOODS in main.js, from the song's mood,
                        from her (app_do cottage "mood calm", "only the fire") or from the settings (opt.mlight). LOUNGE = ways to
                        hang on the sofa. IN.late (22 to 6 h) = sleepy: small slow gestures, yawns, no dancing by herself; how she
                        talks then is SLEEPY in brain.js. nod() there = how sleepy, 0 to 1, growing from 20:30 to 2:30: her words (DROWSY, TENDER),
                        the speed, evenness and volume of her voice (nightVoice in app.js), the lamps and how often she takes the sofa.
                        Massage: LOUNGE 'massage' + rub() in cabin/main.js, rubbed() in app.js, toes in puppet.js. Friendly, never sensual
                        cabin/cosy.js = the other cosy things (brush, blanket, scratch, hand, feet, tea, lean, sheep, stoke, rounds): a place in PLACES,
                        what a finger does in C.down/move/up, how she moves in C.step; COSY in app.js has her words, backIdea how often she comes with one
                        Ideas: she writes a wish for a change (tool idea), or writes theirs; kept in S.ideas. It only goes on after their yes: the button
                        on the card, or a yes that they really said (YES/NO in app.js). Claude reads the approved ones with the connector tool ideas and
                        reports with idea_progress (src/glo_claude.js); channel 4 of the cabin television shows it (acts.js), cottage.tvSee moves there.
                        Her own past: PAST in brain.js (her first day), later changes to her are kept from the notes under each commit (grow, before).
                        Her looks: look/wardrobe.js is the list (bodies, outfits with their colours, hair, eyes), app.js drawDress() makes the settings from it. cabin/hair.js: two kinds of hair (smooth, fine) with the same styles. cabin/eyes.js: eyes behind the open sockets, blinking. cabin/feet.js: two joints per toe, and small things her legs do. cabin/nails.js: painting her toenails, close up from above. face.js: a smile, a yawn, a wave and peekaboo from the front camera (MediaPipe Face Mesh, on the phone); mirWatch/tvLook/onTv in app.js use it, POST /api/glo/see with tv puts a still into words. cabin/telly.js: the television as a thing she carries to four places; acts.js draws its channels (X.show: film, album, old, aquarium, snow), kinoOn/tvAlbum/tvSet in app.js. The films come from archive.org (A Trip to the Moon, 20 fps version, CC BY 3.0; The General). cabin/moves.js: she moves on words (parse), learns moves and poses (S.moves), is posed by hand, copies you from the front camera (MediaPipe Pose, on the phone) and holds your finger. cabin/suits.js: superhero suit and swimsuit, painted on in the shader. cabin/cloth.js: the patterns. cabin/magic.js: the magic dress, made only of glowing dots on springs (drawn by the graphics chip; what lies close to her body glows itself, so nothing shows through). The settings are sorted by character (index.html .pane[data-w], castPane() in app.js); look/cast.js: what can be chosen for Barnaby, Harmen and HJ-3 (opt.skin) and their live mirrors; Glovia's mirror comes from the cabin (cottage.peek). vox/: whose voice is it. hear.js (sums, turns, learning; no page, no model), worker.js (ONNX Runtime, CAM++), index.js (taps the microphone of the talk); she learns their voice by herself, the profile stays on the phone (glovia.vox). m.glovia's parts: taps.js (taps and a shake through cloth; the silent pocket mode, pk in app.js), cards.js (cards she puts on the screen with the tool ask_card), miniset.js (its settings, opt.mini). m.glovia (error.blue/m.glovia): the same Glovia for on the go, only three dots. src/glo.js miniPage() serves big Glovia's own index.html with mini.css and mini.js on top (globalThis.gloMini = MINI in app.js); linked by a number of 8 digits from the settings (/api/glo/pair). cabin/draw.js: drawing on Tory's clothes on a flat pattern (opt.drawn, two layers); a combination = outfit + colours + drawings + name + meaning, kept in S.looks with part: 1 (comboSave() in app.js). cabin/fingers.js: every finger bends by itself, by voice, by how fast a hand moves and in rest; joints for the dolls, Tory uses her own bones. cabin/chest.js: the slider 'Chest size' (opt.chest), Tory only: body and clothes get the same push. Her face stays as the designer made it (sliders for it were tried and refused). Tory's dresses with a wide skirt use skirt.js twice over; it flies by itself when she spins fast (act 'twirl' in main.js). opt.sheer = the beta slider for thin cloth: loose cloth only. Third body: Tory (cabin/tory.js: face, fingers, own hair on bones, dress or jacket; barefoot, no shoes indoors); her covered body is cut out of the locked copy. The bought models themselves are never changed
                        find_out (src/glo_shops.js, src/glo_find.js, hours.js): shops with opening hours, the week's weather, recipes, words, trains at a
                        station, this day in history, their own calendar (an .ics address, kept on the phone). shopping = the list (S.list), show_card = words
                        in large letters, wear = her own clothes: her own wish only after their yes. Each is a tool of the agent at ElevenLabs too.
                        cottage/ = her Irish cottage (three.js, own page in an iframe, ?app): on with the Cottage button in the hold menu or by
                        voice (app_do cottage); Glovia's own voice only. It reports back through cottageSays() in app.js. The record player there
                        cottage/mini.js = the small language in which she programs herself (tool make_it): formulas for her body, dots, light,
                        tunes, habits. Read by our own parser, never run as JavaScript. Kept in her memory (S.skills). Her favourites in
                        their music: S.loved (tool my_music). src/glo_music.js study() gives new songs a kind, energy and subject (cron).
                        turns with their own music (cottage.record); a tap plays or stops it.
                        drawings; only what differs is kept (glovia.opt look, this device). People = lanterns.js, 15 drawing styles in styles.js,
                        drawn by look/style/ (the owner's stylized-3d, MIT). The lanterns: how far one floats
                        is how long ago they saw that person (lanternOf(), arrange()); a tied one (pin) stays, one that is let go floats away (leave()).
                        Their own music: music.js (queue, player, page) + src/glo_music.js (R2 binding MUSIC, D1 glo_song), sent by error.sync's
                        Glovia page or from the phone; src/glo_dav.js lets other players (jetAudio) read them at error.blue/dav (WebDAV, own password); without the binding it says the storage is not on yet. Barnaby, the old
                        pirate sailor, is a choice in Setup (SAILOR in brain.js). Harmen (HARMEN, YARNS): his life is fixed text, the storm night opens one piece a week, and he talks by himself after 7 s of quiet (yarn() in app.js). Glovia is also a coach (heart() in brain.js): goals with one small step (tool goal), what gives energy (energy()), and the week on Sunday evening (EVENING in app.js). cabin/acts.js = more of what she does and what you do together (plant, log, candles, cushion, television, window drawing, tilt). dayStory() in app.js + look/fireside.js = the story of a day by the fire; sheets in brain.js = title, best moment, weather, songs, star and ribbon of a day; look/pageart.js draws them. Her body in the cabin is a bought doll model (cabin/puppet.js, skirt.js; settings under Glovia's appearance, made from look/wardrobe.js: bodies, colours per part, looks, hair; the hair itself, locks with weight that collide with her head and shoulders, is cabin/hair.js): body/*.bin are AES-GCM locked, the key is only in D1 (glo_key, n = 'body') and goes to the app through /api/glo/body. Never commit the open model or the key. src/glo_news.js = news of the town, the country and the world (/api/glo/news). In the Claude app: a private MCP link from Setup
                        An approved idea starts its own building: src/glo_build.js calls one scheduled task in Claude (secret GLO_BUILD_TOKEN), only for the owner.
                        (src/glo_claude.js), Claude plays her and keeps the same log, people and journal. Notifications: src/glo_bell.js. Photos: src/glo_photo.js (D1 glo_photo). Buses and trains: src/glo_bus.js (Transitous). Walks with a route and a theme: walk.js + src/glo_walk.js, tourStep() in app.js checks every position; node tools/glovia/walk.test.mjs. src/glo.js = memory (/api/glo/..., private 24-letter code, D1 glo_user,
                        glo_ping, glo_use), street names, thinking after a talk, and /api/glo/ping for an iPhone Shortcut that sends
                        the place while the app is closed. Her eyes and ears = the MICRO.OCO camera (login shared as oco.key):
                        {t:"ask"} for a picture in words, {t:"ear"} for 8 seconds of sound, written down by /api/stt (tool listen_room).
  lamp/                 LAMP.EXE (error.blue/lamp): the RGB lamp from anywhere, through the IR-LAMP board (esp32/IrLamp).
                        Link code (?code= or typed, localStorage lamp.code), a drawn room with the lamp in its colour and
                        brightness, the 24-key remote with its colour gradient (hold ☀+/☀− to keep dimming), the board's other
                        saved buttons, and a log of who pressed what (this page, another page, the game, the real remote).
                        lamp.js = the link (room ir-lamp/<CODE>) + the remote's keys/colours, shared with the game
  lamp/game/            Lamplighter (error.blue/lamp/game): a night walk in pixels, meadow -> village -> forest -> lake ->
                        crystal cave -> lava -> neon street -> hill. Light the 8 lanterns, then the gate on the hill brings
                        the dawn. With a lamp linked (SYNC ON) the real lamp takes the colour of the strongest light where
                        you stand (nothing near = deep blue, dim), in 3 brightness steps; the disco floor = SMOOTH, dawn =
                        white at full, then SMOOTH. It turns the lamp on and all the way down once at the start. Best time
                        in localStorage lamplighter.best. ?code= like LAMP.EXE. In the dark the lamp goes OFF (it can't dim
                        below ~30 %)
  lamp/thief/           Night Thief: top-down stealth in a museum (40x22 tiles). Light per tile with walls blocking it, guards
                        with torch cones, 8 light switches (E; back on after 20 s). Seen = light on you > 0.3 in a guard's view
                        (10 tiles) or his torch on you (6.5). Lamp: light on you (colour + 3 steps), OFF = hidden, yellow =
                        suspicious guard, red = caught, SMOOTH = escaped. Best in thief.best
  lamp/prism/           Prism: beams R/G/B, turnable mirrors and half mirrors, crystals need an exact mixed colour. Levels 1-3
                        by hand, then generate(n): solver-checked (1-4 answers, 2-7 turns). Lamp = the colour reaching the
                        ringed crystal (none = OFF), SMOOTH when solved. Progress in prism.level
  lamp/chroma/          Chroma: colour memory. The lamp plays the row (screen blank unless SCREEN TOO), white = your turn,
                        taps light the lamp, FLASH then OFF when wrong. 4 / 8 / 15 colours, best per size in chroma.best.N
  lamp/alarm/           ALARM.EXE: sunrise alarms kept and run on the IR-LAMP board (firmware 2.1): days, sunrise length,
                        wake colour, effect, auto-off, TRY IT (30 s), FALL ASLEEP (dim then off). Sends the board its POSIX
                        time zone. Protocol in esp32/IrLamp/README.md
  lamp/show/            SHOW.EXE: light show generator. engine.js = Plan (settings + seed -> want(t): on/colour/effect/step),
                        estimate (IR keys a second vs ~3 the board sends), Sender (next key toward want, power > colour >
                        brightness, max 2 waiting on the board), SimOut (pretend board for the preview), presets, surprise,
                        fit. Colour sliders 0-9 (random: share of time; cycle/bounce: how long; walk: liking; rhythm: pulse
                        every 10-N beats), BPM + tap, fades cut/dip/decay/swell/blink, brightness wave sine/saw/square/
                        flicker/blackout, the lamp's own effects. Darker than the dimmest step = OFF. Plays from the page
                        (worker timer + wake lock); OFF on the real remote stops it. Saved shows: localStorage show.mine,
                        share link = #base64(settings). Tests: node tools/lamp-show-test.mjs
  lamp/lamp.css         the shared look of the lamp games; lamp.js also has LampDriver (sends one step at a time, waits for
                        the board's "sent") and LampKit (link + driver + the HUD lamp pill / SYNC / code box)
  beat/                 BEAT-CUBE (error.blue/beat, APPS tab, logo `beat`): four tracks that listen. Hold BEAT: the music around
                        you or finger drumming -> BPM, bar, style, drums in the bars (the loop starts in time with the music).
                        Hold BASS / CHORDS / MELODY: notes on the beat, in the key, on the chords; AUTO sounds closest to what
                        was heard. Double tap a track: it varies by 20% (setting: 10-50%), in time, in the key, on the chords
                        (vary.js), with UNDO. Pads and keys stand in where there is no microphone. Export WAV + MIDI (.zip).
                        One built file: edit tools/beatcube/src and run `python3 tools/beatcube/build.py` (see its README)
  pocket/               pocket.DOS (error.blue/pocket): the menu.js and apps the ESP32-S3 1.47" LCD board downloads and runs
                        (Duktape), played the same way in the browser; listed in apps.json (bump v to make boards fetch again).
                        apps/walk.js = DOT WALK: a 3D night walk through a little town drawn as a dot matrix (53 x 28 dots:
                        draw at 3 px per dot, then black lines over the gaps). Raycaster with walls of different heights,
                        tilt to walk/turn (calibration like NEON FLIGHT), TAP = map, find 8 places (saved on the board).
                        Lowers its own detail when the board can't keep up
  cube/                 ERROR-CUBE (error.blue/cube): the phone control page for the cubes (devices, settings from the cube's
                        schema, live screen, message / camera video / microphone / photo, web apps, firmware). flash/ = USB
                        installer + firmware.json (the cubes update themselves from it), apps/ = the web apps (apps.json,
                        README.md = the API, run.html = try one in the browser)
  news/                 NEWS, the cube's morning paper (error.blue/news): today.json (today's paper), days/DATE.json +
                        DATE.js (each day's paper + its game of the day), days/index.json, index.html (read it on a phone),
                        flash/ = NEWS-CUBE's USB installer + firmware.json. Made every morning by a scheduled task:
                        esp32/NewsCube/DAILY.md. The cube app itself: cube/apps/news.js
  tolk/                 TOLK-CUBE (error.blue/tolk): the cube's Dutch <-> Ukrainian dictionary firmware (esp32/TolkCube).
                        data/ = the dictionary the cube downloads onto its SD card (made by tools/tolk/build_tolk.py:
                        Wiktionary, FreeDict, WordNet, Tatoeba + the curated military glossary tools/tolk/military.tsv,
                        phrasebook phrases.tsv and swear words swear.tsv), flash/ = tolk.bin + firmware.json (ERROR-BIOS loads it).
                        Online translation: GET /api/tolk/tr?q=&from=nl|uk|en&to= (src/tolk.js, Workers AI)
  log/                  LOG-CUBE: the cube as wood for the LED matrix's fireplace (esp32/LogCube). flash/ = log.bin +
                        firmware.json (ERROR-BIOS loads it; tools/log-fwpub.sh)
  thuisfront/           HOME FRONT (error.blue/thuisfront): screens at home, controlled from a phone (see "Home Front" below).
                        index.html = the phone side (3D carousel of screens, then the COMM web app), text.js = text to
                        picture, dev/ = the screen itself (dev/index.html runs in any browser, dev/render.js draws for
                        both), flash/ = put the ESP32 firmware on a board from Chrome (ESP Web Tools)
lib/online.js         "I'm in this game" beacon for the who's-online list (GET /api/online); game pages under
                        /games/, /voyage and /music3d get it from the server, other pages load it themselves
esp32/                  ERROR-OLED: ESP32-C3 + OLED box that shows who's online in which game and does ERROR-CHAT
                        (see esp32/README.md)
esp32/HomeFront/        HOME FRONT firmware for the ESP32-S3 1.47" LCD board (see esp32/HomeFront/README.md)
esp32/DockInstaller/    ERROR.SYNC DOCK: a Seeed XIAO ESP32S3 on WiFi syncs a FunKey S with error.blue (news, apps, error.dos firmware) (ESP-IDF; see its README)
esp32/IrLamp/           IR-LAMP firmware: ESP32 + IR receiver + IR LED, learns remotes, links to error.blue/lamp (see its README)
esp32/ErrorCube/        ERROR-CUBE firmware for the Waveshare ESP32-S3-Touch-AMOLED-2.16 (see esp32/ErrorCube/README.md)
esp32/LogCube/          LOG-CUBE: double tap, hold 5 s = a log on the matrix's fire; shake = poke, blow = fan (see its README)
esp32/NewsCube/         NEWS-CUBE: ERROR-CUBE that starts in the morning paper (see esp32/NewsCube/README.md, DAILY.md)
src/index.js            server: scores, saves and multiplayer rooms (/api/*)
src/funda.js            FUNDA WATCH: reads funda.nl (app API, website as fallback) and keeps every reading in the database
src/yt.js               YouTube without a key: /api/yt/search (CROSSFADE, FEED) and /api/yt/next (FEED: the videos next to one)
src/feed.js             ERROR-TUBE (FEED): user name + PIN and the taste profile (/api/feed/login, /api/feed/user)
src/news.js             NEWS: /api/news/weather (Open-Meteo, compact, cached 20 min) for the cube's morning paper
src/buren.js            FUNDA WATCH neighbours: houses within 150 m, building outlines, WOZ values
tools/soundrooms.mjs    makes the radio track lists (runs before every deploy)
tools/beatcube/         the source of BEAT-CUBE (error.blue/beat): build.py puts it together into public/beat/index.html
wrangler.jsonc          Cloudflare settings (database, rooms)
```

## SLEEVE (error.blue/sleeve)

YouTube link -> MP3 with its tags and album art. Workers can't run yt-dlp or ffmpeg and YouTube blocks data centres,
so the work runs on the owner's laptop, the **station** (`sleeve/` at the top of this repo: a small Python app,
`start.bat` on Windows). It serves its own page at http://localhost:5055, and with a `config.json`
(`{"site": "https://error.blue", "key": "..."}`, never in this repo) it also opens a Cloudflare quick tunnel to
127.0.0.1:5056 (every request there must carry the key) and tells the site where it is every minute.
`src/sleeve.js` passes error.blue/api/sleeve/* through to it. The site only knows the key's SHA-256 (`KEY_HASH`);
the page unlocks with the key (from the QR code on the laptop page, `#key=` in the link) into an HttpOnly cookie.
Station closed or laptop asleep = the page says the station is offline. Instead of a quick tunnel, a named
tunnel works too: put its address in `config.json` as `"tunnel_url"`.

## Jam Box (error.blue/jambox)

A jam box for any song, all in the browser (nothing is uploaded; the song never leaves the phone).

- **Load a track** (MP3, WAV, M4A, or drop a file). A generated demo groove loads first.
- **Analysis** (the `<script id="dsp">` block, `DSP` object): spectral flux in 8 bands; tempo from the onset
  autocorrelation, then a fine search for BPM + beat phase (snaps to whole BPM when it fits); bar 1 from kick on
  1/3, snare on 2/4 and where the harmony changes; swing from the off-beat hats. Drum hits per 16th step come from
  kick/snare/hat band templates learned from the song itself (NNLS), plus a kick matched filter so bass notes
  don't count as kicks.
- **Drum kit**: the cleanest ~10 kick, snare and hat hits are aligned and averaged (the rest of the music
  cancels out), then filtered. Synth kit or both layered as an option.
- **Sampled from the song** (`findLoops`): every bar gets a "drums alone" score (how much of the 150 Hz-6 kHz
  energy is sustained, median over ~190 ms vs the mean: chords, bass and vocals sustain, drums don't). Runs of
  bars well under the song's median are drum breaks: the best 1, 2 or 4 bars of each run become loops L1, L2...
  (the song's own audio). Not enough breaks: the 2 bars of each big drum pattern with the least other music,
  with the drums pulled out (percussive half of the median filter, `hpss(..., 'p')`, in the worker). "Beat"
  chains them (L1 L2 L1 L3, or L1 L1 L2 L1). They play in time like the other tracks (next bar, or next beat
  from the matching spot in the loop), varispeed with the tempo; Kit on top layers the kit pattern over them.
- **Drum tracks**: 2-bar chunks are clustered into loops A, B, C... (up to 8, 1-bar when both bars match) plus
  "Song", the whole recreated drum track. A new track starts on the next bar (or beat). Steps are editable.
- **8x8 pads**: rows 1-2 one-bar phrases, 3-4 half bars, 5-6 single beats (spread over the song, picked for
  loudness + how tonal they are), 7-8 two chord stabs played up the song's scale (key from chroma). Drums are
  removed from every pad sample with harmonic/percussive median filtering in a Web Worker. Pads start on the next
  1/16, 1/8, beat or bar; one sample per row; Loop pads repeats in time. Tempo changes are varispeed.
- Grid wrong? ½ / 2× tempo and Bar start ◀ ▶ redo the beat grid, patterns and pads.
- **Layout**: transport (tempo, position, play, track A's song map), then the two track cards (A, B: name, key,
  tempo, grid fixes), then Drum tracks (Mix A + B, Track A / Track B tabs, sampled and kit rows, steps, Sound),
  then the 8x8 pads.
- **Track B** (Load track B, or Demo B: the demo groove at 96 BPM in another key): analysed like A, then put in
  sync with A (`syncB`). B's beat is played as ½, 1 or 2 of A's beats, whichever is closest (`k`), `tau` = how much
  longer it gets. B's sampled loops are put on A's grid a 16th at a time (`DSP.sliceStretch`, B's own swing kept,
  so no hit is smeared); B's pad samples are time-stretched with pitch kept (phase vocoder with identity phase
  locking, `DSP.pvStretch`) and moved into A's key (`keyShift`: B's tonic onto A's, minor/major through the
  relative key; "Key: B's own" turns that off). The stretching runs in the worker: `DSP.run(chs, sr, ops)` with
  ops `['h', part]` (drums out / `'p'` drums only), `['pv', tau, semi]`, `['trim', a, b]`. B's kit-rebuilt tracks
  are steps, mapped by `k`. A new A, or A's grid fixed, puts B in sync again.
- **Pads with B**: rows 1-4 from A (bars, half bars, beats, keys), rows 5-8 from B, the same kinds in the same
  colours. B's pads light up as soon as their sample is in A's tempo and key; their drums come out after.
- **Mix A + B**: A's drum track and B's drum track play at the same time (`doDeck` per track; A's state lives in
  `S`, B's in `S.B` with the same fields). The A-B slider is a crossfader (both full in the middle); kick, snare and
  hat of the kit-rebuilt tracks can each come from A, B or both. B's drums start Off. `window.__jam` is for tests.

## Jam Box 5-Track (error.blue/jam)

A separate app from the song-loading Jam Box above. One self-contained `public/jam/index.html` (Web Audio, no files).
Its source is built from parts (engine, specs, UI) into this one file; edit the file directly for small fixes.

- **Tracks** (`TR`, `NT=5`): Drums (8 synth voices: kick, snare, clap, hat, open hat, perc, rim, shaker), Bass,
  Chords, Melody 1, Melody 2. Notes are stored as scale degrees (`degMidi`), so key and scale changes re-tune
  everything. The chord track's progression (`chordAt`) is the harmony the others follow.
- **Synth** (`synth(i,midi,t,dur,vel,from,o)`): 2 oscillators + sub, LP/BP/HP filter (`ft`), FM (`fm`), unison
  supersaw (`uni`), noise (`nz`), ADSR, LFO. `o.p` plays a track's sound from another setup (deck B); `o.w` is a
  per-note wobble: a tempo-synced filter LFO (cycles per beat) restarted on every note.
- **Melody mix** (`S.mel {x, mode}`, `melG`): FADE (equal-power crossfade), CALL (swap every bar), CHOP (every
  beat), RANDOM (per bar, x = odds). The MELO macro is `S.mel.x`. The global engine rolls it when `S.rnd.mel`.
- **Genres** (`GENRES`, 15 + auto): per genre a tempo range `GBPM`, swing `GSW`, scales `GSC`, drum styles `GDR` → `DST`,
  bass styles `GBASS`, chord rhythms `GCHR` → `RHY`, progressions `GPRO`, sound pools `GSND` and melody density `GLD`.
  New: drum & bass, UK garage, amapiano (log drum bass via `LOGP`), afrobeats, trance, synthwave, lo-fi, disco.
- **Style mix** (`eng_c` part of the script): `S.sty` gives each part (drums, bass, chords, melodies, groove) its own
  genre; generators read `gOf(part)`. `restyleNow` re-rolls a part, slides its knobs and blends the old pattern out over
  a few bars (`BL[]`, mixed note by note in `step()`); new chords re-fit bass and melodies (`refit`). MORPH (`S.mo`)
  switches the four parts one after another while tempo and swing glide (`S.glide`); DRIFT (`S.drift`) restyles one
  random part every N bars. All of it runs from `styleTick` in `barTick`.
- **Melody lab** (`S.ml`, `mlBuild`/`mlEv`, cached per source track): pattern (reverse, mirror, bar-1 loop, shuffle),
  diatonic transpose, rhythm templates (`RTM`: 8ths, offbeat, 3-3-2, clave, dotted, triplet, 16ths, gallop), density
  (thin out / ratchet), note length (short → legato) and arps in 3rds, 4ths, 5ths, octaves or chord tones at 1/8, 1/16,
  1/16T, 1/32. Events have fractional positions and are scheduled inside the 16th step. COMMIT bakes it into the notes.
- **New synth controls**: pitch drop `pd`/`pdt` (log drum, kalimba, marimba). New presets and kits per genre.
- **Dubstep**: genre in `GENRES`; `GBPM` is each genre's tempo range (dubstep 136-150, default 140), used only when
  a mode loads; dubstep rolls pick minor, phrygian or harmonic minor. Half-time drum styles (`DST` dubstep, riddim,
  2-step), wobble/riddim/halfstep bass lines with a wobble rate per note (`genBass`), `PDUB` progressions,
  skank/whole/half chord rhythms, sound pools in `GSND`. Auto sections in dubstep cycle strip → build → drop.
- **Mic**: SING / BEATBOX records the track length after a 1-bar count-in (ScriptProcessor capture, YIN pitch on a
  12 kHz copy). `notesFrom` cuts notes, `fitMelody` snaps them to the scale and pulls strong ones onto chord tones;
  chords are picked per bar from the sung notes; `hitsFrom` sorts beatbox hits into kick/snare/hat by zero crossings
  and low-band energy. LOAD AUDIO does the same from a file (first sound = beat 1).
- **Random engines**: `S.rnd` is the global engine (CHANGE, BUSY, SLIDE, GENRE, KEY SHIFT, MELODY MIX); each track
  has `tr.rnd` (CHANGE linked or own, DENSITY, SLIDE, ROLLS pattern/sound/both, LOCK). Sound rolls glide the knobs
  from their old to their new values (`slideTo`, `SL[]`) over 1 bar, the pattern, 32 bars or a random length.
- **Perform**: nine macros (`S.perf`), XY pad, MELODY LAB, STYLE MIX, 24 punch-in FX (`live`, handled in `step()`; new: wobble 1/8 and
  1/16T on the master filter, loop bar, octave down, dub throw, dub siren, sub drop, rise + cut), harmony override
  (`live.ov`), key moves on the next bar, scenes, and NEXT SECTION transitions (`armTrans`, `trn`) that land a
  section rolled by the global engine. Landed sections are kept in `S.hist` and can be recalled.
- **Setups** (`S.setups`, max 24): the whole jam (tracks, key, scale, BPM, swing, melody mix, macros, genre).
  SUMMON arms a transition into it (`summonSetup`, transition type `S.perf.sumTr`) and glides the macros.
  **Deck B** (`deck`, not saved): a setup loaded next to the playing jam. The crossfader `deck.x` brings tracks over
  at thresholds `DTH` (drums first, melody 2 last), or pin each track to A/B (`deck.force`). `srcT(i)` gives the
  track that plays; switches land on bar lines (`deckSync` in `barTick`). Melodic tracks from the other deck are
  shifted diatonically to the chord that is playing. KEEP MIX commits the blend, SUMMON B plays B with its key/BPM.
- **Tempo lock**: no roll, morph, drift or genre change moves `S.bpm` (`makeNext`, `grooveTo`). Only the user, a
  summoned setup and a mode load set the tempo.
- **Modes** (SETUPS view, `MODES`, `loadMode(id)`, `S.mode`): LO-FI MODE and DUBSTEP MODE re-roll the whole jam in that
  genre's logic (`buildMode`: tempo, swing, scale, key, kits, bass style, chord voicing, presets per track, macros,
  auto sections, melody mix, lo-fi FX). Stopped: applied at once. Playing: lands through a transition (filter / drop)
  with the macros gliding. Undoable. Dubstep gives every bass note a wobble speed (long notes slow, short notes fast).
- **Lo-fi FX** (`S.lofi`, `LF0`, `LF` nodes, `applyLofi`): master → tape wow/flutter (delay with two LFOs) → warm low
  shelf → low-pass → dust (quantizer waveshaper) and a vinyl crackle loop that plays only while the jam plays. In the
  lo-fi mode card and in PERFORM › LO-FI FX, for any genre. New lo-fi instruments: Lo-fi Bass, Dusty Piano, Wurli,
  Nylon Gtr, Tape Choir, Vibes, Music Box, Jazz Gtr, Muted Horn; kits Dusty and Brushes.
- **Start clean** (SETUPS view, `cleanJam(all)`): stops playback and resets the jam to `newState()` with empty tracks
  (tonic-only chords), releasing pads, slides, blends, deck B and style changes; keeps skin, screen saver and mic
  settings. CLEAN EVERYTHING also deletes the saved setups. Both need two taps; the undo snapshot includes the setups.
- **Output**: compressor → limiter → soft ceiling (`outN`), so stacked FX don't clip.
- **Portrait phone** (`ui5` part, `M3`, class `m3d` on `<html>` when `(max-width:760px) and (orientation:portrait)`):
  the header and the workflow bar hide and six panels (SONG, PATTERN, SOUND, ENGINE, PERFORM, SETUPS) sit on a
  turning 3D cube. Swipe sideways to turn it (the old panel is cloned onto the face that turns away), scroll each
  panel up and down. A thumb bar at the bottom has the six panels and, on PATTERN and SOUND, the five tracks. SONG
  holds tempo, swing, key, scale, skin, the header screen (moved in by `vzIn`/`vzHome`) and every track with mute.
  Swipes are ignored on controls that drag or scroll sideways (`NOSWIPE`). The page carries its own
  `[data-errordos-back]` link, so `/lib/appback.js` adds no floating button over the thumb bar.
- **Screen saver** (`ss_*` parts of the script, settings `S.ss`): after `S.ss.wait` seconds with no touch (or START NOW
  in PERFORM, or V) one show mixes every saver and visualizer of the site: the 16 ERROR-CUBE savers
  (`public/cube/apps/savers.js`, run as-is through a canvas version of the cube API, one instance per layer), the
  MUSIC-CUBE's 12 visualizers and 5 savers (ported from `esp32/MusicCube/src/music/vis.cpp`, with the ink buffer and
  themes), the 11 LED-matrix scenes (ported from `esp32/C3Music/scenes3d.h`, drawn as a 16x16 LED panel), the 18
  ERROR-DOS menu logos (the scene functions of `public/index.html`), the glasses SPECTRUM 3D view, the Sensor Deck
  radar, the Jam Box neon floor and cube, and the 15 LED filters of `esp32/C3Music/fx.h` (canvas transforms, CSS
  filters and a thermal map). MIX ALL: a background, an object layer and a filter change in turns on the bar line
  (crossfades, a flash on new sections); ONE BY ONE: one piece at a time. Sound: an AnalyserNode on `outN` (32 log
  bands, wave, VU) and the beat from the sequencer. The touch that wakes it is swallowed. If those sources change,
  the copies here have to be regenerated (the build reads `savers.js` and the menu scenes straight from the repo).
- **Skins**: `SKINS` in the script plus `[data-skin=...]` CSS blocks: opz, dos, cyber, news, retro.
- Saved in localStorage `jambox.dos.v1` (old 4-track saves are upgraded on load by `normTracks`).

## TIMELINE.EXE (error.blue/timeline)

Everything made since 26 October 2026 on one page (`public/timeline/index.html`, APPS tab, logo `timeline`).

- **Sections**: the six eras, a calendar of things made per day (tap a day to open it in the log), what kind of
  work it was plus the busiest days, the site's updates per day (stacked by kind, hover or tap a bar, a table under
  it), the devices on the desk, every style tried (each tile drawn in its own style) and the log itself with kind
  filters, milestones, new devices and search. `#d-12-07` opens a day straight away.
- **Adding to it**: the log is written by hand in the page: `EV` (one line per thing made: date, kind, title,
  text, link, `{s:1}` for a milestone, `{d:'name'}` for a device it came with), `DEV`, `STY` and `ERA`. Kinds have
  fixed colours (APP, XR, GAME, BOARD, TOOL), checked together for colour-blind separation on the black background.
- **The update chart**: `python3 tools/timeline-build.py` counts the commits per day from this repo's git history,
  sorts each by its message and rewrites the `COMMITS` line (`--plus-one` counts the commit about to be made).
  A shallow clone undercounts: `git fetch --depth=3000 --filter=blob:none origin main` first.
- "ON THE MENU" counts `games.json` live. Unlisted projects (like other/mend) are in the log without a link.

## CLAUDE.EXE (error.blue/claude)

What is new with Claude, one page (`public/claude/index.html`, own manifest). Not in the ERROR-DOS menu, reachable by link only (its logo scene `claude` is still in `public/index.html`). Facts checked 22 Dec 2026.

- **Promo**: `SC` is the list of scenes (a word `w` or a shape `s`, two caption lines `c`), 3 s each; 1500 dots spring from
  one to the next. Music is Web Audio, started by the tap. PROMO in the top bar plays it again.
- **Map**: `HUBS` holds the features (`id`, name, date, plans `p`, `free`, `nl:false` + `eu` note where it isn't in the EU,
  text, tip, source link). Each `id` needs a small drawing with the same name in `DEMO`. `/claude/#duet` opens one straight away.
- **Level up** = `BENCH` (Opus 5.5, Opus 5.6, Sonnet 5.6), **Family** = `REL` (release dates), **About me** = `ME`.

## SEEK (error.blue/search)

Their own search engine (`public/search/index.html`, relay in `src/seek.js`): one question goes to many search services at
once and the page mixes the answers. Not on the home menu.

- **Kinds**: web, forums, images, news, video. `GET /api/seek?s=SOURCE&t=KIND&q=...` asks one service, so answers show as they come in.
- **Services**: Tavily (works without a key up to a limit), Brave and Mojeek (need a key), YaCy (public peers in `YACY`, or the
  visitor's own peer; one at home, such as `http://localhost:8090`, is asked by the browser itself), Marginalia, Mwmbl, Wikipedia, Hacker News, Lemmy, Reddit (through Tavily), Wikimedia, Openverse, YouTube
  (`src/yt.js`), Internet Archive. Add one in `SOURCES` (server) and `SRC` (page).
- **Keys** are the visitor's own: kept in their browser (`seek.settings`), sent as `X-Seek-Key`, never stored, logged or cached.
- **Ranking** is in the page (`ranked()`): votes by position times the slider, more for a page found twice or a liked site.
- **Forums**: `forumOf()` keeps only links that look like a thread; "old" = phpBB, vBulletin, SMF and so on, "new" = the rest.
  `first post` reads the opening post (`/api/seek/peek`), a click on an old thread goes through `/api/seek/open`: a dead one opens
  its copy in the Internet Archive.
- **Filters** (web, forums): period (`d`, done by Tavily, Brave and Hacker News, checked by date for the rest) and language (`x=1` plus
  a word count in the page). **Saved** results are in `seek.settings` too.
- **Shortcuts**: `!w zeppelin` asks only Wikipedia; `!forums`, `!images`, `!news`, `!video` pick a kind.
- **Browser**: `https://error.blue/search/?q=%s` works as a search engine in Chrome.
- **Test**: `node tools/seek.test.mjs` (made-up answers, no network).

## TRAINS (error.blue/trains)

Every NS train in the Netherlands live on a map (`public/trains/index.html`, relay in `src/trains.js`).

- **Data**: NS's Virtual Train API (`https://gateway.apiportal.ns.nl/virtual-train-api/`, header
  `Ocp-Apim-Subscription-Key`). The key is free: sign up at apiportal.ns.nl, subscribe to the **Ns-App** product,
  copy the Primary key. The page asks for it (KEY button), keeps it in the browser (`trains.key`) and sends it as
  `X-NS-Key`. If the site has its own secret (`npx wrangler secret put NS_API_KEY`), nobody needs to paste one.
- **Relay**: `GET /api/trains` tries `api/vehicle`, `v1/vehicle`, `api/v1/vehicle`, keeps the first that answers and
  sends `{n, t, lat, lng, v, dir}` per train plus `fields` (NS's field names, to spot a format change); one NS call
  per key per 10 s through the edge cache. `GET /api/trains/stations` gives every Dutch station `{c, n, lat, lng, r}`
  (r 3 hub, 2 intercity stop, 1 local) from the reisinformatie API, cached for a day.
- **Map**: MapLibre GL 5 with three map designs of its own (`styleFor()`), on OpenFreeMap's OpenMapTiles vector tiles
  (no key): DOS (green on black, glowing rails), OLD (a 1930s railway map: paper, water-lining along the shores,
  black-and-white chequered rails, paper texture) and NS (white, light blue water, NS-blue rails, yellow header).
  STYLE switches; the buttons, fonts, train colours and station marks change with it. 3D tilts the map (60 deg),
  turns on extruded buildings and lets two fingers rotate and tilt. If the vector tiles don't come (4 errors or
  nothing in 12 s) Esri's gray canvas takes over (tinted per look), then OpenStreetMap, then a built-in map
  (Natural Earth outlines, no server at all).
- **Smoothing**: each train keeps its last 6 fixes (at most 75 s). A weighted least-squares line through them
  (newest weigh most, `fit()`) gives a steady spot, speed and direction, so GPS jitter disappears; a standing train
  gets the average of its latest spots. Between fixes it carries on along the line (at most 20 s) and the drawn train
  eases towards it. A jump of more than 3 km or a turn-round starts the history again.
- **Trains**: from zoom 12.3 each train is drawn whole: wagons by kind (sprinter 4 x 20.5 m, intercity and
  international 8 x 26.5 m, other 3 x 18 m) laid along the path it came by, snapped to the rails read from the map
  (`queryRenderedFeatures` on the `rail` layers), with rounded cabs and a window band; tilted, every wagon is a box
  with windows down the sides. Further out, arrows. FOLLOW keeps the train in view; in 3D it becomes a chase camera.
- **Saved trains**: ★ on the train card saves its number (`trains.saved`); ★ SAVED lists them with FOLLOW. The
  followed train is remembered (`trains.follow`) and picked up again next time. Train numbers run the same route
  every day.
- **Demo**: with no key (or when NS fails) made-up trains run between real stations, with GPS jitter added.
- `window.TRAINS = { map, trains }` for poking at it from the console.

## Adding a game

1. Put the game in its own folder: `public/games/<game-name>/index.html`
   (music, images and other files go in the same folder).
2. Add it to `public/games.json`:

```json
{
  "title": "My Game",
  "description": "One line about the game.",
  "path": "games/my-game/",
  "color": "#4dd4ff",
  "tag": "new"
}
```

   `folder` is `games`, `online` or `apps` (the three tabs in the ERROR-DOS menu).
   `logo` picks the 3D logo: `hop`, `party`, `wall`, `ship`, `chat`, `tusa`, `vgadai`,
   `studio`, `mist`, `tolk`, `zone`, `pocket`, `home`, `lamp`, `beat`, `jam`, `jam4`, `mind`, `mix`, `mortem`, `train`, `stay`, or leave it out for the name over a synthwave sun.

3. Push to `main`. The site updates within about a minute.

## Radio tracks (SoundRooms)

A game can have a `SoundRooms` folder, just like the one on the FunKey's SD card. Leviathan Voyage
plays the tracks in `public/voyage/SoundRooms/` on its radios:

- `radio1.mp3`, `radio2.mp3`, ... are the channels, in that order.
- `manual.mp3` is the MANUAL channel. It also plays as narration while the manual is open.
- Any other `.mp3` or `.m4a` becomes a channel too, after those, in alphabetical order.

To add one, put the file in that folder and push. On GitHub: open the folder, then
**Add file → Upload files**. Each file can be up to **25 MB**. A bigger file is left off the site,
with a warning in the build log. Mono at 22 kHz and 64 kbps sounds the same as on the FunKey and fits
about 50 minutes in 25 MB.

Before each deploy, `tools/soundrooms.mjs` writes the folder's `tracks.json`, which lists the files and
how long each one is. You don't need to edit it.

## Using scores, saves, multiplayer and music in a game

Add `<script src="/lib/gamelab.js"></script>` to the game. The top of
`public/lib/gamelab.js` lists everything it can do, for example:

```js
await GameLab.submitScore('my-game', 'Alex', 1234);
const top = await GameLab.topScores('my-game', 10);

await GameLab.save('my-game', { level: 3 });
const progress = await GameLab.load('my-game');

const room = GameLab.joinRoom('my-game', 'ABCD', { onMessage: (data, from) => {} });
room.send({ x: 10, y: 20 });
const who = await GameLab.whoIsIn('my-game', 'ABCD');   // { players: [{ name }], max: 16 }, without joining

const music = GameLab.music('music.mp3');
music.play();
```

Music files: mp3 works in every browser. Each file can be up to 25 MB.

## Running it on a computer

```
npm install
npm run dev      # http://localhost:8787 with a local test database
```

## Glasses HUD control panel (error.blue/hud)

A phone page for the glasses home screen at error.blue/glasses.

- Linking: SETUP.EXE on the glasses shows a 6-letter CODE (top right). Type it on error.blue/hud.
  The code is made on the glasses the first time (localStorage `glasses.code`).
- Settings and hidden apps are saved on the server under that code: `GET/PUT /api/hud/<CODE>`,
  D1 table `hud_profiles`. The newest change wins (glasses or panel). The glasses check on opening
  the home screen and every 30 s.
- Live link (changes show up on the glasses at once): the glasses and the panel both join the
  WebSocket room `/api/room/hud/<CODE>` (the glasses as "glasses", the panel as "panel").
  `presence.js` does this on the glasses side for every app:
  - panel → glasses: `{t:"settings", settings, updated}` is stored in `glasses.settings` and handed to
    the open app (`GlassesPresence.onSettings(fn)`). The home screen and SETUP.EXE apply it at once;
    CRUMBS and SPECTRUM restart for a new colour. Other messages go to `GlassesPresence.on(type, fn)`,
    e.g. `{t:"geo"}` makes GEOLOCK.EXE fetch its spots and settings now.
  - glasses → panel: `{t:"hello"|"state", app, focus, state}` (app in use, card in view) and
    `{t:"settings"}` when SETUP.EXE changes something. The glasses answer each change with `{t:"ack"}`,
    so the panel can say "applied on the glasses".
- Any glasses app can keep its own settings and a results log there: `GET/PUT /api/hud/<CODE>/app/<app>`
  (flat values only: true/false, numbers, short text; newest wins) and `POST .../app/<app>/log {entry}`
  (the newest 30 are kept). Live: the panel sends `{t:"<app>", settings, updated}` and the app listens with
  `GlassesPresence.on("<app>", fn)`; the app sends results with `GlassesPresence.send("<app>-result", {entry})`.
  DRUNK.EXE is the first to use it.
- The bottom of the panel is a rail of 3D keycaps that scrolls sideways (cover-flow, like the glasses home).
- Web app: `public/hud/manifest.webmanifest`, icons and `sw.js` (keeps the page for a bad connection;
  never caches /api/). The page's INSTALL.EXE box shows how to add it to an iPhone or Android home screen.
- Connected / app in use: every glasses app loads `/glasses/presence.js`, which posts
  `/api/hud/<CODE>/ping` every 15 s (and "hidden" when the display goes off). The panel counts the
  glasses as connected if a ping came in the last 40 s; on the home screen it also shows the card
  you're looking at. Inside the panel's live preview the script stays silent.
- The app list is read from `ALL_ROWS` in `public/glasses/index.html`, so new apps added there show
  up in the panel by themselves. A new glasses app should load
  `<script src="/glasses/presence.js" data-app="<id>"></script>` with the same id as in `ALL_ROWS`.

## Yaro-Vission (error.blue/glasses/yaro + error.blue/glasses/con)

A game where one person wears the Meta Ray-Ban Display glasses and another steers them like a game
character, watching a live first-person view.

- `public/glasses/yaro/index.html`: the glasses app (YARO card on the glasses home screen, and the Mini Hub tile "Yaro"). It shows a link code; pinch
  starts it (sound, voice, head sensors and the camera need that gesture). Orders appear as dot-matrix
  arrows and stick-figure animations and are spoken (swipe up: voice on/off). Pinch = DONE, which tells
  CON. Swipe left/right: colour. Swipe down twice: new code. A move that CON stops refreshing ends by
  itself after 2.5 s
- `public/glasses/con/index.html`: CON. Type the code, then CONTROL YARO: full-screen live view with an
  FPV HUD (compass and tilt from the glasses' head sensors, battery, ping, fps), a D-pad held to move
  (8 ways; the red middle is STOP), ACTION with take, jump, hug and dance, XP for every action Yaro
  confirms. Keys W A S D / arrows, Space, 1-4, E, F; gamepads too. Settings: video Auto / Direct /
  Low-res, which camera, picture fit, sound
- BE THE CAMERA (on the CON page): Meta's web apps don't list camera access, so the glasses app only
  tries `getUserMedia` and goes on without it. The wearer's phone can be the camera instead: same code,
  BE THE CAMERA, phone in a shirt pocket. It also shows the orders, buzzes, has a DONE button and sends
  its compass heading
- `public/glasses/yaro/link.js`: the shared link. Everyone is in the GameLab room
  `yaro-vission/<CODE>` (names GLASSES, CON, CAM). Messages: `hi` (role, cam), `mv` {f, r} (resent
  every second while held), `act` {a, id}, `stop`, `got`, `done`, `tel` {h, p, bat}, `ping`/`pong`.
  Video is WebRTC (STUN only, like TUSA), set up through the room; when it can't connect within 12 s,
  CON asks for `jpg`: about 5 small JPEG frames a second through the room (each under 16 KB)

## COMS (error.blue/coms + error.blue/glasses/coms)

A phone sends its camera, microphone and text to the glasses. One way: phone to glasses.

- Linking: the room is the glasses' own 6-letter CODE (the one SETUP.EXE and error.blue/hud use).
  `public/coms/index.html` takes `?code=`, then the code it used last (`coms.code`), then the one linked on
  error.blue/hud (`hud.panel.code`), so a phone already linked on the panel connects by itself. Otherwise
  type the code that COMS.EXE shows.
- `public/coms/index.html` (phone): GO LIVE (camera + mic with one permission question), CAMERA BACK / FRONT /
  OFF, MIC ON / PUSH (hold to talk) / OFF, text with quick phrases, BUZZ, the read-out voice (AUTO: Cyrillic is
  read in Ukrainian, otherwise the phone's language; or EN, UK, NL, DE), FROM name. Each message shows
  "on the glasses" and "read out loud"; a message sent while the glasses are away goes out when they connect.
  SETUP: PICTURE LOW / MID / HIGH (640x360, 1280x720, 1920x1080 and the bitrate), SOUND VOICE (echo and noise
  cleanup) or ROOM / MUSIC (raw), LINK AUTO / DIRECT / RELAY. Settings in `coms.cfg`. Keeps the screen on while live.
- `public/glasses/coms/index.html` (COMS.EXE on the home screen, Coms in Mini Hub): pinch to start (sound and
  voice need it); a message that came in before is read then. Picture FIT / FILL / SMALL / OFF (swipe left/right,
  `coms.view`), swipe up = phone sound on/off, swipe down = read-out voice on/off, pinch = read the last message
  again (again within 6 s = the one before). With the camera off it shows a live sound wave. The phone's sound
  is turned down while a message is read. Colours follow the HUD colour. Inside the panel's live preview it
  doesn't connect.
- `public/glasses/coms/link.js`: GameLab room `coms/<CODE>` (names `glasses`, `phone`). Messages: `hi`
  (phone: name, v, a, cam, mic, talk, link, liveAt), `want` {mode rtc|relay|off}, `rtc`, `say` {id, s, lang},
  `got`/`said` {id}, `ring`, `gst` (glasses state: started, sound, voice, view, bat, src, mode, w, h, fps).
  DIRECT: WebRTC (STUN only), one connection with a video and an audio slot, so switching camera or turning
  camera/mic off and on needs no new connection. When it can't connect within 10 s (AUTO), or with RELAY:
  JPEG frames (~6 a second, cut into parts under 16 KB) and the sound as 16 kHz mu-law in 100 ms slices,
  both through the room.

## Святий Миколайчик (error.blue/glasses/SM + error.blue/glasses/mykolai)

Anyone can play Saint Nicholas and leave a little gift for Yaro on a GPS spot; Yaro finds it with the glasses.

- `public/glasses/SM/index.html`: the gift page for phones (night sky, a 3D statue on an embroidered pillow,
  a gift tag form). Find me (phone location, needs ±30 m or better), pick one of six statue colours, write
  From and a note (140 characters), Leave the gift here. The page remembers the gifts this phone left
  (`sm.mine` in localStorage, with each gift's secret key) and shows them with "Waiting for Yaro" or
  "Yaro found it"; it checks every 15 s and throws confetti when one gets found. Take it back works until
  Yaro finds it. The map uses OpenStreetMap tiles and shows only your own gifts.
- `public/glasses/SM/statue.js`: the statue (low-poly St Nicholas with mitre, crozier, stole and a present),
  drawn on a 2D canvas; both pages use it. `SMStatue.LOOKS` are the six colours.
- `public/glasses/SM/fonts/`: Rubik and Rubik Bubbles (Latin + Cyrillic), served from the site.
- `public/glasses/mykolai/index.html`: the glasses app (MYKOLAI.EXE on the home screen, Mykolai in Mini Hub).
  LIST: waiting gifts, nearest first (pinch = go get it, swipe right = menu with DEMO GIFT, FOUND GIFTS,
  sound and head sensor). HUNT: a 3D radar with sweep, distance, direction and walking time; within 30 m
  the precise finder (3D view with the statue standing on its spot, a 7 m ring and a WARM/HOT bar;
  swipe up/down switches to a map), Geiger ticks getting faster. Within 7 m (and GPS ±30 m or better)
  the gift is received: confetti, the note, the Щедрик bells, and the server is told. Heading comes from
  the compass when there is one, otherwise from walking plus head turns. The font has Cyrillic capitals,
  so names like МАМА show.
- server: `/api/sm/gifts` in `src/index.js`, D1 table `sm_gifts`. Picking up checks that the glasses are
  within 20 m of the gift. 12 gifts per hour per network, 200 waiting at most; found gifts are listed for
  30 days.

## DEVIL.EXE (error.blue/glasses/devil)

A GPS chase game for the glasses: DEVIL.EXE on the home screen (APPS row) and Devil in Mini Hub.

- Pinch to start. Look straight ahead for the 3-2-1 (that sets "level"), then he rises out of the ground
  200 m away in a random direction and walks straight at you at 4 km/h, without stopping. Within 2 m he
  takes you: he lunges, screams, and the run ends with the time you survived (best time is kept).
  Walking faster than 4 km/h keeps you alive. Get 400 m (twice the start distance) away and he loses your
  trail; 12 s later he rises again, 200 m away, somewhere else. Speed (3-6 km/h) and start distance
  (100-500 m) are in the menu.
- The view is world-locked, like VR: black is see-through on the display, so all you see is him, standing
  where he is. REAL SIZE matches the lens (about 14 degrees across, 1:1 with the world: a 2 m devil at 200 m
  is a few pixels, at 5 m he fills the view). VR WIDE squeezes 40 degrees in. Swipe up/down switches.
  Head turn, nod and tilt (roll) come from `deviceorientation` (the glasses' gyroscope + accelerometer).
  When he's out of view, red chevrons show which way to turn ("BEHIND YOU").
- Which way is north: the compass when the device gives one; otherwise learned while you walk (GPS course
  vs. head turn, only while the accelerometer counts steps and the gyroscope says you're not turning your
  head). Until then he's placed relative to where you looked at the start. HUD shows COMPASS / WALK-N / NORTH ?.
- Location: the phone's GPS, smoothed with a small Kalman filter plus the phone's speed.
- Sound: heartbeat getting faster, a low drone that opens up, his hoof steps panned left/right (muffled
  behind you), a deep devil voice (speech synthesis, menu: DEVIL VOICE), a sting when you spot him.
  Pinch during a run says how far and which way he is.
- A run survives the display going off or a reload (localStorage `devil.run`, kept 30 min): he keeps
  walking meanwhile, and on wake he has walked those minutes toward you.
- TEST RUN (menu) works without GPS: he rises 30 m away and swipe up/down walks you 4 m.
- Settings: localStorage `devil.cfg`; best time `devil.best`. `window.__devil` is a debug handle.

## Web app

error.blue can be installed as an app (Install app in the browser menu, or
Share > Add to Home Screen on an iPhone; ERROR-DOS setup has INSTALL APP).

- `public/manifest.webmanifest` and `public/icons/`: name, icons, full screen
- `public/sw.js`: keeps the menu and played games working offline; scores,
  chat and multiplayer always go to the server
- `public/lib/appback.js`: added to every game page by the server; in the
  installed app it shows a small "< ERROR-DOS" button on pages without a back link
- `public/lib/fullscreen.js`: FULL SCREEN in ERROR-DOS setup (saved as `full` in
  `errordos-settings`). The menu loads it, the server adds it to every game page, and
  TUSA, Вгадай що?! and ERROR-CHAT load it themselves. Browsers only allow full screen
  after a tap or a key and leave it when a new page opens, so with FULL SCREEN on each
  page goes full screen at its first tap or key. Leaving full screen yourself (Esc, the
  back gesture) turns the setting off. Where full screen isn't possible (iPhone), setup
  shows N/A and points to INSTALL APP.

## Туса У Берліні (error.blue/tusa)

`public/tusa/`: Vika, Vito and Oleksiy meet at Hoongy in Berlin.

- log in as VIKA (also VICA, VICTORIA), VITO or OLEKSIY
- `art.js` draws everything; `tusa.js` is the game; `radio/` holds the stations
- the shared restaurant is the `TusaRoom` Durable Object at `/api/tusa`
- radio: put an mp3 in `public/tusa/radio/` and add it to `radio/stations.json`.
  The radio stands on a cabinet inside Hoongy (left wall): walk to it and press A to
  go off → 88.4 → 93.7 → off. It is only heard inside, louder close by. Every station
  starts at 20% of its song when the evening begins and keeps playing (and looping)
  in the background, the same for everyone.
- `voice/hoongy-commentary.mp3` (your recording from 03:49) fades in on the street while you wait alone; it fades out and stops
  for good when the first friend arrives
- 3 jokes within 25 seconds make the other friends roll on the floor laughing;
  walking cancels the laughing. Nobody talks in words: no speech bubbles
- Hoongy (and its kitchen) only opens once a friend has arrived (the 18:00 clock is running)
- Oleksiy rides his step around the street until he parks it (A); A next to it to ride again
- installable on its own: `tusa/manifest.webmanifest` (start /tusa/, full screen, no zoom)
- look: hand-drawn Japanese cartoon style with ink outlines, watercolour and
  ink-wash backgrounds and a washi paper texture, all drawn in code in `art.js`
  (big still parts are painted once into cached layers)
- every text has one fixed language, Ukrainian or Dutch; everyone sees the same
  (laughing, facing, Oleksiy's step, doors, and street life from the shared clock)
- going home from Berlin and walking in through your own door ends the game
- the radio has no button on screen: only the cabinet inside Hoongy controls it
- late twilight on the street: a blue dusk wash, glowing windows, neon, lamps and
  headlights; through Hoongy's window you see the room in 3D (like the photos)
- all three at one table: the camera moves in; friends enjoy every bite (sparkles)
- camps have a fence, a guard and an exit gate: through the gate you leave for
  Berlin, and come home
- the friends are drawn after a real photo of Vito, Vika and Oleksiy; coming home
  shows that photo as a pixel-art polaroid (`snap/`): the picture stands still and
  the three of them breathe, sway and blink; it is also on the end card
- talking: the 🎙 PRATEN button (or M) turns the microphone on; everyone with the
  microphone on is in one call (WebRTC, set up through /api/tusa), and the
  speaker's mouth moves
  (your own radio goes quiet while your mic is on)
- the top bar is a dot-matrix DOS screen (place, time, and a ticker with friends,
  radio, order, mic); the DOS button is a 3D ERROR-DOS logo that glitches, now and
  then into ERROR.BLUE
- Vito and Oleksiy, standing close, get a 👃 NEUSJE button (or N): a nose kiss
- notifications: 🔔 MELDINGEN on the login screen. Typing your name sends
  "… is net in de game gestapt" to every other phone that turned them on (once per
  10 minutes per friend). Web Push from the Worker (`/api/push`,
  `/api/tusa/hello`); the VAPID keys are made on first use and kept in D1
  (`settings` row `vapid`), phones in table `push_subs`. On an iPhone it works
  only when TUSA is on the home screen (iOS 16.4+). For local tests put
  `PUSH_LOCAL_TEST="1"` in `.dev.vars`

## Mistwalkers (error.blue/games/mistwalkers/)

`public/games/mistwalkers/index.html`: a slow morning walk for up to three explorers through misty
pine woods, in 3D. Listed in ERROR-DOS under ONLINE (MISTWALK), with the `mist` logo.

- the page is built from the World Tester project (one generated file, three.js inside); don't edit it
  by hand, rebuild it and copy `build/game-errorblue.html` over it
- pick a name, Female or Male, colours and a camp name. Everyone with the same camp name walks
  together, three per camp. The camp name becomes the room code (letters and digits, at most 8)
- rooms: the normal GameLab rooms (`/api/room/mistwalkers/<CODE>`); each explorer sends its whole
  state about 8 times a second (`{ t: 'st', s: {...} }`). The one who has been there longest keeps
  the clock, so everyone has the same time and weather
- Talk: turns your intercom on and off. Everyone with the intercom on is in one call (WebRTC, set up
  through the same room, like TUSA); voices get quieter with distance and are silent beyond 160 m
- camp: campfire, tent, Christmas lights, sit, sausages, coffee, sleep; moves: dance, hug, wave,
  cheer, sit, lie down; chat with emoji
- time: real time by default, in the average of everyone's time zones (a shared switch under
  Advanced turns it off; then a time-speed slider and the first explorer's clock take over)
- weather: mist and rain, and alone (or without music) it slowly turns into a storm. When two
  explorers stand within 15 m of each other, both playing, and one of them on the drum machine,
  the fog and rain lift within 300 m of them
- light: tree lights (wind them round the nearest tree, up to eight; brighter at night) and an oil
  lantern at the hip with a shimmering flame. Three real lights go to the lantern, the nearest fires
  and lit trees
- wildlife: after dark an owl sometimes perches on a tree and hoots; at dawn and dusk a curious fox
  sometimes comes to sit and watch (only when it's quiet, never near a fire). On a dark night with
  no music and no fire near, a witch stands 200 m away: she creeps closer while you don't look, stops
  at 25 m, and draws back faster than you can walk. The mist is thinner around her; her eyes are
  dark green
- music (lo-fi, everyone in sync): drum machine, note synth and e-piano (set down on the ground and
  sit at it, or play it from your backpack), guitar, flute and saxophone (played in your hands).
  Each has styles, eight steps (two beats each, four bars) and a 🎲 Surprise me button. Tempo, key,
  scale and chords are shared: anyone can change them (newest change wins). Instruments get quieter
  with distance (Advanced: hearing distance). Characters groove to what they hear
- plant a bouquet (Moves > Flowers > Plant the bouquet, 3 or more flowers): you bend down and lay it in
  front of you; it glows, sparkles in its flowers' colours spiral up, a ring of light runs over the
  ground and a bell tune rises while it grows into a big flower bush (about 1.5 m) of the same
  flowers, the blossoms opening one by one. Glows softly at night and with music nearby. A decoration
  of its own (kind 10: [x, z, 0, seed, 10, mix], mix = the bouquet's flower counts, 25 per step); up to
  6, saved with your camp; others see it grow when they're there, and later just see the bush
- you come back where you left: your spot and the way you faced are saved every few seconds and when
  you leave (`wt.place`, with the world seed; from inside a tent, just outside its door), and you
  start there instead of at the meeting point. Everything you put down comes back with it: your
  camp (fire, up to 3 tents, lights), decorations, tarp and hammock (per camp name, no longer
  forgotten after 4 days), instruments on the ground (`wt.rig`), your beacon (`wt.beacon`), your
  bouquet. Fixed: since the drone update the beacon saved an empty camp before yours was restored
- drone (src `drone.js`; Moves > Launch drone, or G): you fly it in first person through FPV goggles
  while your explorer stands holding the remote (others see the goggles, the remote and the drone).
  W A S D fly, mouse looks, Space / E up, Q / C down, Shift fast; on a phone the left stick flies,
  drag looks, up and down buttons. Up to 300 m from you, 120 m above the ground. G or Back to me: your
  own view again; the drone hovers and flies home by itself after 5 minutes (or Call it back), then
  lands in your pack. B drops one beacon lantern below it (with a beam of light; another one moves
  it); with your explorer an arrow at the top points to it with the distance. Night vision (N) at
  night. Presence `dr`: [x, y, z, yaw, mode 1 flying / 2 waiting / 3 coming home], `bc`: [x, z].
  The beacon is kept in the browser (`wt.beacon`); the drone's buzz has its own mixer slider. While you fly, you hear
  the instruments from the drone (`listener()`): they fade as it flies away, back to normal with your own view
- recorded sound (src `bgm.js`, files in `public/games/mistwalkers/audio/`): ambient music (ambient.mp3),
  rain and storm outside (rain.mp3, follows the weather), rain on the tent instead of it while you're in
  a tent (tent-rain.mp3), and the campfire (campfire.mp3: half as loud at 4 m, a quarter at 8 m, gone by
  45 m, from the fire's side, muffled from inside a tent). Each loops without a seam (two copies
  crossfade over the last 7 s), pauses when silent, and the tent and fire ones load when first needed.
  The music goes quieter while instruments play nearby. Only the error.blue copy has the files
  (`window.BG_BASE` is set in game-errorblue.html)
- sound mixer (Settings > Sound): Background sound on/off, Master, Background music, Rain and storm,
  Rain on the tent, Campfire, Nature sounds (the game's own wind, rain and thunder), Instruments,
  Voices; switches: Rain follows the weather, Music quieter while instruments play. Saved as `wt.mix`.
- Look (Settings > Graphics, at the top; saved as `wt.look`): Misty forest (the game's own weather:
  mist and rain that music lifts), Sunny (clear sky, no mist or rain, following the clock), Golden
  afternoon (clear sky with the sun held at 4:30 pm on your screen only, `state.viewHour`; the clock,
  night events and other explorers' time carry on). The sky changes over about 3 seconds when picked
  Sound is on by default and starts with your first tap or key
- Realism in 12 steps (Settings > Graphics > Realism; each its own switch, saved as `wt.r12`, a string of
  twelve 1/0; "Show one by one" turns them all off and back on one every 2 s, then restores your choice):
  1 procedural noise (four-octave grain, moss low on trunks and on the shaded side, lichen, needles and
  leaves on the forest floor, rock streaks, grain in cloth in the object's own space), 2 normal mapping
  (the same masks as bumps, from their slope on screen, `rBump`), 3 roughness map (worn, mossy, dusty and
  wet spots; puddles in hollows in the rain), 4 ambient occlusion (the screen-space pass on its own, also
  without global illumination), 5 soft shadows (the sun and moon cascades, `shadow.intensity`), 6
  subsurface scattering (light through leaves, candle wax lit from the flames with red travelling
  furthest, a warm band in skin), 7 planar reflection (lakes mirror the world: a second render from below
  the water with an oblique near plane, only while water is in view, at half size, a third and every other
  frame on phones; screen-space reflections stay for wet ground), 8 water caustics (moving lines of light
  on the lake bed down to about 5 m), 9 Fresnel rim light (edges facing the sun while you look toward it,
  from the light they really get, so never in shade or on flat ground), 10 volumetric fog (24 steps along
  each view ray through the nearest shadow cascade at quarter size: beams between the trunks, shadowed
  misty air darker), 11 emissive bloom (threshold 1 on screen, so only lights glow), 12 ACES filmic tone
  mapping. Shared uniforms `uRNoise uRNorm uRRough uRSSS uRCaus uRRim` (no shader is rebuilt when you
  switch). On a slow device (lowest sharpness and still under ~24 fps for three checks) 7 and 10 go off for
  that visit, with a note. Source for the game is now kept in `tools/mistwalkers/` (see its README)
- settings in tabs (Mistwalkers): Game (camp info, change explorer or camp, change your look, keys),
  Graphics (quality and phone fix, lighting and map, picture, lens, draw distances, copy my settings),
  World (time, weather, forests), Sound (music for everyone, hearing distance, volume, ambient sound),
  VR (XREAL, desktop only); the last tab is remembered (`wt.ptab`)
- realism: bark grain and darker cracks on trunks up close, leaf clumps in slightly different greens,
  crowns that glow softly when the sun is behind them, fine relief on rock, sand and paths up close,
  and dust specks in the air that catch the light when you look toward the sun (src `motes.js`).
  Lighter on the computer: camps clear grass and flowers 5 times a second instead of every frame,
  decorations further than 180 m aren't animated
- character designer (src `look.js`; Moves: Change your look, or "Design your explorer" on the start
  card): the camera turns to face you, a panel with Body (figure, height, build, 8 skin tones), Face
  (eyes and eye colour, brows, nose, mouth, cheeks, beard), Hair (10 styles, 10 colours), Clothes (field
  jacket, hoodie, flannel, sweater, raincoat, puffer vest; cargo, jeans, shorts, skirt; boots, sneakers,
  wellies; each in its own colour) and Extras (bucket hat, beanie, cap, ranger hat, flower crown,
  headband; glasses; scarf, bandana, necklace; backpack; earrings). Turn, Random, Undo all, Done.
  Face and Hair zoom to the face; no depth of field while designing. Saved with your name
  (`wt.explorer`); presence `lk`: 22 numbers in a fixed order (look.js `LK`) beside the old g, c, s, hr.
  Older looks come out as they were (the first colours of each palette are the old ones)
- up to 3 instruments on the ground per explorer (drum machine, synth, e-piano), each playing by itself
  where it stands, with its own steps and sound (Music: Set it down and play; a 4th waits until one is
  picked up or packed away). Walk up to one (or sit at it) and the Music sheet works on that one: Sit at
  it, Pick it up (into your backpack, still playing), Stop / Play, Pack away. They stay where you left
  them after a reload (localStorage `wt.rig`). Presence `rig`: [instrument + id] x3; `ins` stays what
  you carry (or, for older versions of the game, the first one on the ground)
- drum machine: its own punch bus (compressor and drive), a deep 808 bass on the chord's root that
  follows the kick, and eleven styles (boom bap, lazy, breaks, jazz hop, trap, house, one drop,
  shuffle, half time, bossa, dusty) with the odd fill. No record crackle or hiss on the music
- while your intercom is on, the game's own sounds (music, rain, wind) go quiet on your phone, so
  nothing echoes back into the call
- starting setup (the owner's own settings, `GD` in the World Tester's main.js): quality Low, Cinematic
  lens, film look, GI, ray tracing, map optimization and the phone fix on, light strength 185%,
  distance 255%, glow 55%, brightness +4, contrast +33, gamma 1.51. A player's own choices are kept;
  lens and quality saved automatically under the old defaults gave way once (`wt.cfgv` = 2).
  Advanced settings ends with "Copy my settings" (one line of text with everything set right now)
- flora (Mistwalkers): flowers in drifts on open grass (daisy, buttercup, poppy, cornflower, campion),
  mushrooms in the forest, bushes along forest edges (plain, berries, blossom), ivy up a third of the
  trunks; placed from the world position alone (the same plants for everyone), clear of camps.
  Flowers can be picked (P, or Moves): gone for everyone (presence `pk`) and back after 12 minutes;
  tie 3+ into a bouquet held in the hand (presence `fl`), give flowers or the bouquet to someone next
  to you (presence `gift`, to their peer)
- tents: a small, cramped two-person dome tent (1.5 x 2.1 m, 1 m high) in your jacket colour (fly sheet over two crossing poles, open door with a rolled
  flap and zips, guy lines and pegs). Up to 3 per explorer (camp `ts`: [x, z, turn, lights inside],
  oldest first; `t` still carries the newest for older versions); a 4th makes the oldest go poof.
  Go inside (Camp): first-person view sitting facing the door (or lying in your sleeping bag), the
  mouse or your head looks around; two fit (presence `it` = seat 1 or 2, others see you sitting
  there). Inside: lights on/off (your tents), play your synth, drums or piano in the tent (keeps
  playing when you step out), brew coffee or cook a meal on the stove (then the mug or bowl is in your
  hands), sleep; move to step out (or to wake up). Take down one tent, or pack up everything
- string lights, tree lights and the lights inside tents pulse with the beat when music plays nearby
- decorations (Camp, src `decor.js`): on a tree: tree lights, paper lanterns, a wind chime (rings now and
  then, more in the wind, heard close by); on the ground in front of you: candle jars, a fairy ring of
  glowing mushrooms, fireflies; between two trees: a light garland, bunting, a tarp, a hammock. Two
  trees: start at one tree, walk to a second (a line from the first tree turns green when the gap is
  right: hammock 2.8-5 m, tarp 2-6.5 m), then Hang it here. Tarp: Higher / Lower (1.1-2.6 m) and Longer /
  Shorter (1.4-5 m along the ridge) when you stand under your own. Hammock: anyone can lie in one (one at
  a time); it swings, you get up by moving. Presence `dec`: [x, z, r, scheme] (tree lights, the old
  form), [x, z, r, scheme, kind] or [x1, z1, r1, scheme, kind, x2, z2, r2, height, length]; up to 16
  in all, the oldest of a kind comes down past its limit. All lights pulse to music nearby
- knee-high ground fog: three drifting mist layers laid over the ground around you, thicker in fog
  and rain, lit orange by fires, kept out of tents and fire rings; Ground fog slider in Lighting & map
- campfire: billowing smoke puffs (noise texture, turning and swelling, lit by the flames from below);
  the warm light on the ground is laid over the terrain (it no longer cuts into slopes in a line)
- remembered in the browser: name, look and camp name (as before), your own camp (saved the moment it
  changes and when the page closes), lantern, flowers in hand, tree and forest sliders, tree height
  variation, your own lens slider values, ambient sound (starts on the first tap or key)
- XREAL glasses (desktop only, Advanced settings): VR mode for the XREAL One / One Pro. Head tracking
  comes from the local XREAL bridge (Documents\xreal-vr\Start XREAL VR.bat, ws://localhost:8765/ws,
  28-byte samples: dt, gyro xyz rad/s, accel xyz m/s^2), fused in the page (gyro + gravity tilt
  correction, drift tracking; from the XREAL VR page). Your head looks around, the mouse turns your body,
  W walks where you look; view "Through your eyes" (own explorer hidden) or "Behind you". The camera
  uses the glasses' field of view (57 deg diagonal by default) and no depth-of-field blur. Stereo 3D:
  side-by-side, one picture per eye (full SBS on a 32:9 screen, half SBS on 16:9), the interface hidden,
  messages shown in both eyes. Calibration: 5 steps (still, left, right, up, down) learn the sensor
  axes; recenter (R), flip up/down, field of view, eye distance, 3D depth, prediction. Keys: R recenter,
  F fullscreen on the glasses' screen, 3 stereo on/off. Stored in wt.xr and wt.xrmap.
  Fullscreen switch (on the glasses or on this screen); Center view button; "Head only" (the glasses turn
  just your explorer's head, the camera stays behind you; the head pose goes out in presence as `hd`
  so others see it). VR comfort: immersive view (interface hidden; Tab turns it on and off, H shows the interface for a moment), comfort vignette while
  walking or turning (strength slider), walk where you look, head tilt on/off (level horizon), eye
  height, steadiness (smoothing), turn speed, interface size
- Advanced settings, Lighting & map: global illumination (screen-space bounce light and ambient
  occlusion), ray tracing (screen-space reflections on wet ground and water) and map optimization
  (the world is only built as far as the fog lets you see, and far terrain is much simpler; the
  picture stays the same, memory use drops a lot). GI and ray tracing are heavy on phones.
  Three light sliders: strength (how much fires, lanterns and lamps light up around them), distance
  (how far their light reaches) and glow (how strongly the flames, bulbs and lamps themselves shine,
  with a bloom halo). Picture: brightness, contrast and gamma, with a Reset button
- Advanced settings, Quality: "Phone graphics fix" switch, for the black-and-white blotchy picture
  some Android phones show. It renders without multisampling, keeps NaN/infinite values off the
  screen (scene, sky, clouds and every picture pass) and drops the film look's automatic soft focus.
  On by default in Mistwalkers (in the World Tester: on for phones and tablets that aren't Apple). Shaders also no longer call
  smoothstep with reversed edges (undefined in GLSL; the rewrite looks the same where it worked)

## Вгадай що?! (error.blue/vgadai)

`public/vgadai/`: a TV quiz show. Listed in ERROR-DOS under ONLINE (VGADAI).

- log in on the DOS screen like in TUSA. VIKA, VITO and OLEKSIY (same names and
  spellings as TUSA) look like the TUSA friends; any other name (2-10 letters or digits)
  gets a random look. That look's seed is kept in D1 (`vgadai_players`), so it is the
  same on every phone; 🎲 in the lobby rolls a new one
- every game is an episode: pick a season (01-99) and an episode (01-99) in the lobby.
  Together they are the 4-digit room code (S03 E12 = `0312`). 🎬 NEW EPISODE only works
  for a code nobody used yet; 📺 JOIN goes into an existing one. The lobby shows the
  episode's leaderboard before you join, and the episodes on air right now
- one player types a question; the others type one word or one number and race to press
  the green button. The first press is heard; the one who asked presses ТАК or НІ.
  НІ: the game goes on (that player waits 3 seconds). ТАК: +1, everyone sees the answer,
  and 7 seconds later the next player asks. The one asking can give a 💡 hint, or end the
  round with 🏳 (nobody knew) and show the answer
- each episode keeps its own leaderboard (wins, questions asked) and the history of every
  question and guess. There is no global leaderboard. ⚙ → 🔄 resets the episode
- on-screen keyboard: the ERROR keyboard with a Ukrainian layout (ЙЦУКЕН, і ї є ґ ') and
  УКР / EN; a computer keyboard works too
- the show host reads questions written in Cyrillic out loud in Ukrainian (the phone's
  own speech voice; ⚙ → 🗣 turns it off). If the device has no Ukrainian voice, it says so once
- 🔔 notifications (⚙): a new question and a new answer in your episode. Web Push like TUSA,
  but the subscriptions live in the episode, not in `push_subs`. Not shown while the game
  is open on screen. Tapping one opens `/vgadai/?ep=0312`
- the studio is drawn in 3D in `vgadai.js` (perspective floor of LED tiles, podiums,
  spotlights, curtains, a sign with bulbs) with the TUSA characters from `/tusa/art.js`
  standing in it as paper cut-outs, and a handheld camera that sways and follows the action
- server: the `VgadaiRoom` Durable Object, one per episode (`/api/vgadai/<SSEE>`);
  `/api/vgadai/<SSEE>/info`, `/api/vgadai/live`, `/api/vgadai/look`
- ⚙ → 🛠 Розширені erases: one episode or a whole season (history and leaderboard; the code
  is free again), only the players (looks and every leaderboard; the questions stay), or
  everything. Each needs a 1.6 s press and hold. Anyone can do it: there is no password.
  `/api/vgadai/erase` asks each episode's Durable Object to erase itself (`/<SSEE>/erase`);
  the list of episodes is the D1 table `vgadai_rooms`
- installable on its own: `vgadai/manifest.webmanifest` (full screen, no zoom)
- on a computer F switches full screen (when you aren't typing a name, question or answer;
  then F is a letter), and so does the small ⛶ F button (bottom left of the studio and the
  lobby, top right of the login). Esc opens the menu (continue, full screen on/off, settings,
  leave the episode, ERROR-DOS); in Chrome and Edge the game keeps Esc in full screen
  (Keyboard Lock), holding Esc still leaves. Phones and tablets don't get the switch

## Studio 3D (error.blue/music3d)

`public/music3d/`: the FunKey S game STUDIO 3D, a music studio to walk around in and
play (drum machine, two synths with their sequencers, a master panel, all cabled up). The C game
runs unchanged as `studio3d.wasm`; `index.html` draws its 240 x 240 picture crisp and as big as it
fits (whole multiples of 240 when there is room), plays its 22 kHz sound, and keeps the song,
the room's lights, the settings and where you stand in the browser (localStorage `studio3d-save`).

- computer: click the picture and the mouse looks around (pointer lock). W/S walk, A/D step
  sideways, arrows or Q/E turn, left click = A, right click = Y (hold on knobs and faders), the
  wheel turns knobs, faders and note sliders a step at a time, Space play/stop, hold Tab for the
  map (M keeps it on), Esc opens the menu and gives the mouse back, F full screen. R/V look up and
  down without a mouse. In the menu: arrows or W/S, Enter, Esc, the wheel, or click a row.
- phone or tablet: the stick (left) walks and steps sideways, dragging the picture looks around,
  tapping a control turns the view onto it (too far: "COME CLOSER"), then A or Y (held on knobs).
  ▶, MAP and MENU sit in the top bar; in the menu, tap a row to pick it and again to do it.
  Upright: picture on top, controls under it; on its side: stick left, picture, A and Y right.
- gamepad: left stick walks, right stick looks, A (bottom) and X (left) are the game's A and Y,
  B backs out of menus, LB/RB step sideways, Start plays, Back/Select opens the menu, LT shows the map.
- the game's hints follow what you use: mouse buttons on a computer, A / Y on touch and gamepads.
- its menu's last line, SAVE, BACK TO ERROR-DOS, saves and returns to the menu here.
- JAM ONLINE (on the start screen): one studio online for everyone, up to 16 people, no room
  codes. Type a name, GO IN. It is the GameLab room `studio3d` / `STUDIO` (no server state);
  the start screen and the jam panel say who is in now (`GET /api/room/studio3d/STUDIO/who`,
  asked every 6 s). INVITE shares or copies `error.blue/music3d/?jam`, which opens the jam panel.
  When the studio is full the panel says so, and a player who still gets turned away plays alone.
  - shared: the whole song (every knob, pattern, step and note, mute/solo, the drum kit), PLAY
    and STOP, and the room's LEDs and neon. Each change goes out as short `key=value` lines
    (`web_net_diff`), the others apply them (`web_net_apply`).
  - the player who has been in the studio longest holds the song (♫ in the list): a newcomer
    gets it from them (`hello` -> `state`), they send the clock every second and the whole song
    every 4 s, so everyone ends up the same even if two people turned one knob at once (what you
    changed in the last 1.5 s is not overwritten). When they leave, the next one holds it.
  - the clock: every player renders the song themselves, in step with the holder's clock. Each
    one measures the way to the holder (half the quicker round trips) and adds that to the
    clock they receive; far off, they jump at once; a little off (over 20 ms), only after three
    readings in a row agree. Someone else's PLAY starts that far into the first step.
  - notes and drum hits played by hand are sent as they happen (`ev`); each player's spot, view,
    and the control under their dot go out 10 times a second (`pose`) and the others see a robot
    in that player's colour with the name over its head (A-Z, Cyrillic spelled out), sitting
    when they sit, with a beam to what they point at; the map shows them as coloured dots.
  - your own song is not touched: online, the studio's song is kept as `studio3d-jam`, and
    LEAVE (✕) goes back to your own. Whoever opens an empty studio brings the studio's song as
    they last had it.
  - tap ONLINE in the top bar for who is in, INVITE and LEAVE. On a phone it gets a row of its
    own under the top bar.
  - test: `npx wrangler dev`, then `python3 tools/jamtest.py http://127.0.0.1:8787 out` in the
    game's source (two players, one on a computer and one on a phone, and a full studio).
- ERROR-DOS shows it as STUDIO3D.HTM in GAMES, with its own wireframe logo (`studio`). The old
  address /games/studio3d/ redirects to /music3d/ (`SHORT_PATHS` in `src/index.js`).
- the source is the game's own (`studio3d-source.tar.gz` in the Funkey S project). After a change:
  `make web` there (needs the WASI sysroot, see its README), copy `web/studio3d.wasm` here and
  raise `?v=` where `index.html` loads it: the service worker keeps `.wasm` files, so a new
  address is what makes phones fetch the new one.

## Access code (Leviathan)

Leviathan Voyage lives at error.blue/voyage (files in `public/voyage/`); the old
address /games/leviathan-voyage/ redirects there (`SHORT_PATHS` in `src/index.js`).

`games.json` marks a program with `"lock": true`. ERROR-DOS then asks for a
5-digit code on its own number pad before it runs it. Leviathan has a fixed
code (the owner knows it); `src/index.js` holds only a salted hash of it in
`LOCK_FIXED`. It's a fun lock, not strong security. A right code sets a cookie
for 30 days; without it the game's files are closed (pages send you back to the
menu, other files get 403). 8 wrong tries per 10 minutes, then the pad waits.
To change the code: put a new salt and sha256(salt + ":" + code) in
`LOCK_FIXED`, or set a Worker secret `LEVIATHAN_CODE`, which always wins.
(A program with `"lock": true` but no fixed code asks the first visitor to
choose one, and offers [C] CHANGE CODE.)

## RLCD link (error.blue/rlcd and the RLCD board over WiFi)

src/rlcd_link.js, Durable Object RlcdLink (binding RLINK), one per LINK CODE (6 of LINK_ABC, the board makes it once
and keeps it in NVS "rlcdlink"). First user: MP3.EXE 1.2 (esp32/RlcdMp3/net.cpp).
- The board: `wss://error.blue/api/rlcd/link/ws?code=XXXXXX&role=dev`, says {t:"hi", prog, ver, hw, ip, rssi, wifi, card};
  a newer board connection closes the older one. A page: `...&role=page`; it gets {t:"dev", on, ...} at once and when the
  board comes or goes, and the last {t:"ev", text:"NOW ..."}. `GET /api/rlcd/link/peek?code=` = {dev, pages}.
- Commands: page {t:"cmd", r, line} (the same lines as over USB, at most 380 characters) -> the object numbers it and
  passes it on -> the board runs it in its loop and answers {t:"out", r, text} with all it printed -> back to that page
  with its own r (or {t:"out", r, e: "offline" | "busy" | "bad line"}). 6 open at once per page, given up after 60 s.
- News: the board's {t:"ev", text} goes to every page; the board hears {t:"pages", n} and sends news only when n > 0.
- Uploads (MP3.EXE 1.8): `POST /api/rlcd/link/file?code=&name=` (the MP3 as the body, at most 300 MB; 1 GB waiting) is kept
  in the object's storage (fm:<id>, fc:<id>:<i> 1 MiB pieces; an alarm deletes them after 3 days) and offered to the board
  ({t:"fetch", id, name, size}, again at every hi); the board GETs `/api/rlcd/link/file?code=&id=` (a FixedLengthStream)
  and says {t:"got", id, e}: deleted, the pages hear {t:"up", u, d}. `GET /api/rlcd/link/files?code=` lists what waits.
  (Older pages: binary "MP3U" pieces straight through to the board, {t:"up"} back.)
- error.blue/rlcd's MP3.EXE box remembers the code (localStorage rlcdMp3Code), reads it over USB after SEND WIFI or SHOW
  SONGS, and then sends everything over WiFi while the board is online (USB otherwise). It works without Web Serial
  (a phone): the song list in pages of 300 with sizes, play by path, REN, DEL, uploads of 160 KB pieces each waiting for
  the board's answer, the card's free space, what plays live.

## Voyage link (Leviathan Voyage on a screen at home)

The Real World page (error.blue/voyage/realworld) streams the ship to a screen: the RLCD board with **VOYAGE.EXE**
(esp32/RlcdVoyage, flashed at error.blue/rlcd). The board shows a 6-letter link code; in the game, **SCREEN** at the top of the
page, the code, LINK (kept in the page's localStorage `lv-link-code`).

- `src/voyage_link.js`: Durable Object `VoyageLink` (binding `VLINK`, migration v8), one per code. Route
  `/api/voyage/link/ws?code=XXXXXX&role=dev|game` (WebSocket; the game role needs Voyage's code cookie, the screen only the
  code), `/api/voyage/link/peek?code=` (what it holds). It keeps the newest state and map in memory, so a screen that
  connects gets them at once, and tells the page how many screens listen (`{t:"devs", n, zoom, w, h}`): the page streams
  only to n > 0. `ping` is answered with `pong` without waking it. The message format is at the top of the file.
- Flying on while closed (on the autopilot, or the game's REAL TIME setting on: `rt` 1): the page also sends
  `{t:"plan", rt, t0, kind, s:[...]}` (the next 12 h as the game will fly her while it is closed) every 30 s and when it goes away, and maps of kind 1 (all the way) and 2 (where it ends) beside the
  live one (kind 0). Plan, last state and maps are kept in the object's storage. The game gone (socket closed, or no state
  for 12 s) and rt 1: an alarm every 3 s (20 s once she stands) sends the screens her state by the plan (`aw:1`, GLOVIA's
  line and the clock with it) and the kept map she is on, the most detailed. Only while a screen listens.
  `/peek?code=..&at=S` shows the away state S seconds into the plan. When the page goes away it also posts the plan as a
  beacon to `/api/voyage/link/plan?code=` (game cookie), which the browser sends after the page is gone.
- The state also carries the crates aboard from the game's log book (`cg`: [[code, for, contents], ...], up to 6): the
  board's VOYAGE screen lists them (SCH-0417 MACHINE PARTS > TESTVELD). The run's step (`rs` 0-4), the loading
  (`lp`: [1 loading / 2 unloading, done, of]) and, when the map is 8 m a pixel or closer and she is at her base, its yard
  (`yd`: pad and buildings as 4 corners in world metres, the mast, the loaders `ld` [x, y, heading, 0 home / 1 going /
  2 at her hatch, crate], the charger `ch`, the gas tower `gt`) for the board's map and flight deck.
- The board's speaker: the page sends `{t:"say", k, who, text, tm}` (a line heard on the radio: ground control or GLOVIA) and,
  for a screen whose speaker is on (`{t:"spk", spk, vol}` from the board; `spk` in the page's `devs`), its voice as binary
  `LVA1` pieces (16 kHz IMA ADPCM, half a second each). Both are passed on to the screens, not kept. A line the site has no
  voice for (`/api/glovia/say`: Workers AI's free 10,000 neurons a day, about 7,000 characters of Aura, used up) goes to the
  board in the page's stand-in voice: eSpeak (meSpeak.js, GPL) in a Web Worker, `public/voyage/realworld/espeak-worker.js`
  (built in the voyage repo by web/espeak/build.sh). After an allowance error `src/glovia.js` answers 503 at once for 10 min.
- The page (voyage repo, web/realworld.js `link`): the state once a second (heading, speed, height, cells, gas, hull, wind,
  course + ETA, the run, GLOVIA and her to-do, bases and anomalies near enough), and the map: the world map's satellite tiles
  (its tile cache) drawn north up round the ship at the screen's zoom (zoom 8 AUTO: by her height over the ground, 1 m a
  pixel on the ground to 60 m at 840 m and up, in steps of √2; 10-15 by hand: 1, 2, 4, 10, 25, 60 m a pixel; 0-3 the old
  4 / 10 / 25 / 60), grey, stretched
  (2nd-98th percentile, never more than 255/90), dithered (Atkinson), 1 bit, `LVM1` + 32 bytes of head. Sent again when she has
  flown a quarter of it, on a new zoom or a new screen, every 45 s, every 2.5 s while tiles are missing.
- Test locally: a wrangler with only this object (a config with `VLINK_OPEN` set lets the game role in without the cookie),
  the voyage repo's rwt/fakedev.mjs as the screen, rwt/linktest.js as the player, rwt/fakegame.mjs as a game that sends a
  plan and closes.

## App mode

Every page behaves like an installed app: no double-tap or pinch zoom
(`/lib/nozoom.js`, `touch-action: manipulation`); game pages get this added by
the Worker as they are served.

## Who's online (error.blue/api/online, for ERROR-OLED)

- Every game/app page loads `/lib/online.js`. It posts `{sid, path, name, detail}` to `/api/online` every 25 s,
  and `{sid, bye}` when the tab closes or is hidden. Someone counts as online for 60 s after their last beat.
- The name is `window.errorOnline.name` if the page set it. Otherwise it's the ERROR-CHAT/GameLab name
  (`gamelab-player-name`), then the TUSA/Вгадай що name (`tusa-name`), then "guest".
  TUSA sends the character, Вгадай що?! the player plus `S01E04`, and the glasses their app (e.g. `FLIGHT.EXE`).
  A game can add its own: `window.errorOnline = { name, detail }; ErrorOnline.update();`
- `GET /api/online` returns `{now, total, games: [{id, title, dos, folder, n, players: [{name, detail, secs}]}]}`.
  Pages are matched to games through games.json (plus `/rifle`, `/radar`, `/glasses`, `/oled` and the menu at `/`).
  Room and channel codes are never sent.
- The list lives in memory in one Durable Object (`OnlineBoard`). After a deploy it fills up again within 25 s.

## ERROR-CHAT without a WebSocket

`GET /api/chat/<CODE>/log?after=ID&name=X&limit=20` returns the messages after ID and who is in the channel.
`POST /api/chat/<CODE>/say {name, text}` sends a message. Whoever reads with a name shows up in the channel's who-list
(web users see "X joined") and leaves 45 s after their last read. `&bg=1` reads without joining.
The log also lists `cams: [{id, name}]`, who shares a camera right now.

## ERROR-CHAT camera and microphone

With two or more people in a channel, CAM and MIC appear in the top bar (and on the on-screen keyboard).
Browsers send camera and microphone straight to each other with WebRTC (STUN only, no TURN): the ChatRoom
Durable Object only passes the handshake along. WebSocket messages (client -> room):
- `{t:'media', cam, mic}` - what I share now; everyone gets `{type:'media', id, name, cam, mic}`.
  Every socket has an `id`: in `hello` (`id`, `peers: [{id, name, cam, mic, rtc}]`), `join` (`peer`), `leave` and `nick`.
  Pages that can do WebRTC connect with `&rtc=1`.
- `{t:'rtc', to: ID, data}` - offer/answer/ICE for one person; they get `{type:'rtc', from, name, data}`.
- `{t:'frame', w, h, data}` - a tiny picture of my camera: 4-bit grey, 2 pixels a byte (high half first), base64.
  The page sends 160 x 86 about 5 a second, only for 6 s after the room said `{type:'watch'}`.
- `{t:'getframe', id}` - a browser that can't get a direct line watches those pictures instead (`{type:'frame', ...}`).

`GET /api/chat/<CODE>/frame?id=ID&name=X&s=2` gives the newest picture of that camera (or the first one):
`{id, name, w, h, seq, at, data, cams}`, `{wait:true}` while none came yet, `{off:true}` when nobody shares.
`s=2` = half size (80 x 43, a quarter of the bytes). Asking tells the sharer someone watches. pocket.DOS
ERROR-CHAT shows `[WATCH NAME]` in its TAP list and draws the pictures with `img4()` in its screen colour.

## Home Front (error.blue/thuisfront)

Screens at home that show one web app, controlled from a phone. In ERROR-DOS under APPS.
- **A screen** is an ESP32-S3 1.47" board or a Waveshare ESP32-C6-Touch-AMOLED-1.8 with the HomeFront firmware
  (esp32/HomeFront), or any browser at error.blue/thuisfront/dev (tap it for name and home code). Its id is `HF-XXXXXX`
  (board) or `WEB-XXXXXX` (browser).
- **The C6 AMOLED** (from firmware 1.14, `hw:"c6-amoled-1.8"` in its hello, `touch:1`): flash it with Chrome at
  **error.blue/thuisfront/amoled/flash** (Web Serial + esptool-js from /cube/flash; the firmware is hosted in that folder,
  written by tools/hf-c6-fwpub.sh; it can also send the WiFi over USB and show the serial log). The server offers each
  board only its own firmware: `fwFor(dev)` = src/hf_firmware.js for the S3 (no hw = an older S3), src/hf_firmware_c6.js
  for the C6. From 1.17 it draws a 224x184 picture (its 448x368 AMOLED at 2x, the whole panel), turned any of 4 ways
  (tap twice), with a burn-in nudge; tap = info, in FOX the fox goes where you tap. No PSRAM: photos / GIFs / texts live in its flash. Details
  in esp32/HomeFront/README.md. In the phone app it is an "ESP32-C6 AMOLED" with its own 3D case and a FLASH WITH CHROME
  button.
- **The RLCD** (Waveshare ESP32-S3-RLCD-4.2, `hw:"s3-rlcd-4.2"`): the same firmware built with `-DHF_RLCD=1`
  (lcd_rlcd.cpp), flashed at **error.blue/rlcd** as HOMEFRONT.EXE (published by tools/rlcd-fwpub.sh, which also writes
  src/hf_firmware_rlcd.js for its updates over WiFi). 400x300, black and white: the board dithers Home Front's colours
  (rlcd_mono.h), and the phone's preview does the same (devInfo `mono:1` from SPECS -> `Screen.mono`, monoOut in render.js).
  Wider and taller than 320x172: the idle screen and the ETA scenes sit in the middle. KEY = CHAT and back. In the phone
  app it is an "ESP32-S3 RLCD 4.2"" on a stand, with a FLASH WITH CHROME button to error.blue/rlcd.
- **Screen sizes** (1.17): every screen draws its board's own picture size, from its specs: the S3's 1.47" LCD 320x172,
  the C6 AMOLED 224x184, the RLCD 400x300, a browser screen 320x172 (LCD_W x LCD_H in esp32/HomeFront/lcd.h). A screen says `w`, `h` in
  its hello (older firmware doesn't: 320x172); devInfo has w, h and panel (SPECS in src/homefront.js). render.js draws
  for any size (`setSize(w, h)`, which every Screen calls before it draws; `new Screen(canvas, w, h)`, `resize`), and
  screen.cpp does the same with its compile-time size, pixel-equal: 320x172 exactly as before; narrower screens get
  smaller clock dots, shorter ETA lines and bar, a train / car scene with its right end kept, wrapped chat cards, a
  keyboard as wide as the screen, compact menu screens. The phone (devSize) sizes the preview, makes text (makeText(c,
  w, h)), photos, GIFs and video (SHARP w x h / FAST half) for the open screen, and sends the text again when it was
  made for another size (comm.tsz). A photo made for another size is stretched (on the board and in the preview).
- **error.blue/thuisfront**: the screens in a 3D carousel (swipe sideways), pick one, send it a web app.
  An optional HOME CODE (set on the screen) hides screens from phones without the same code.
- **Password per screen**: a new screen asks "SET PASSWORD / NO PASSWORD" in its panel (later: PASSWORD: ON/OFF).
  With a password, another phone or browser sees the screen as LOCKED and gets nothing (no state, no text, no photo)
  until it types the password; then it gets a key (localStorage `hf.keys`) so it is asked only once. Changing the
  password needs the old one and locks every other browser out again. PBKDF2 on the server; 5 wrong tries = wait
  30 s, doubling (max 15 min). FORGET needs the key too.
- **COMM**, the first web app: TEXT (14 fonts, size or FIT, still / scroll / rise / type / blink / wave / glitch / pulse,
  speed, colour, background, align, style), PHOTO with the text on top (take or pick one; fill the screen or the
  whole photo, brightness, contrast, filter), VIDEO from the phone's camera (NONE = real colours, or DOS GREEN /
  YELLOW / BLUE / GRAY; sharp W x H (320x172) or fast half that, smooth or dithered, brightness, contrast, frames per second)
  or VIDEO+TEXT, and SCREEN ON/OFF, EFFECTS ON/OFF (also in the screen's panel: off = still text, no scanlines,
  no glitches, no blinking, no moving noise; state `fx`), light, scanlines, CLOSE WEB APP. The preview on the phone is drawn with the
  screen's own code.
- **COMM CHAT** (mode "chat", firmware 1.15): a chat per screen. Phones write in the CHAT tab (YOUR NAME is kept in the
  browser), the screen shows the newest messages in the 8x8 letters (drawChat in render.js = scrChat in screen.cpp,
  pixel-equal): a phone's message on the left with its name, the screen's own on the right with a bar; the newest one
  types itself in; comm.csize 1 / 2 = small / big letters, colour and background as TEXT. A touch screen answers with an
  **on-screen keyboard** (kbKeys / kbAct / drawKeys in render.js = the same in screen.cpp): EN, UA (ЙЦУКЕН) and 123
  layers, auto capital, touch and slide to the key (it shows big above the finger), SEND. On the C6 AMOLED: tap the chat
  to open it (60 s untouched closes it, the draft stays), drag the chat to scroll back. A browser screen with touch does
  the same, and any browser screen takes a real keyboard (Enter = send). The S3 board only shows the chat.
  Server: storage `chat:<id>` (newest 60; CHAT_LEN 160 letters, ASCII + Cyrillic, a few emoji become :) :( <3 (Y) ...);
  `{t:"chat", text, from}` / `{t:"chatclear"}` from a phone, `{t:"chat", text}` from a screen; everyone gets
  `{t:"chat", m:{i, f, s, x, t}}`; `{t:"chatlog", list}` goes to a phone when it may see the screen (all 60) and to the
  screen after its state (newest 14). A new message wakes a sleeping COMM (SCREEN ON: WHEN MOVED) and blinks the LED.
  From 1.16: a message from a phone does not take over the screen: whatever it shows gets a small envelope in the top
  left corner (drawChatIcon = scrChatIcon; the count when there are more) until the chat is opened; then the newest one
  comes up big on a card (chatCard: grows from the envelope, types itself in, goes to its place). Skins (comm.cskin):
  1 PAPER (default: a notebook page, ruled lines, red margin, slanted pen letters, red names, blue ink for phones, black
  for the screen; its colours sit in the video entries V..V+10, the keyboard in ink on paper) or 0 DOS. The phone's
  CHAT tab is a view of its own (it doesn't change the screen); SHOW THE CHAT ON THE SCREEN / BACK TO THE PHOTO|TEXT
  there. The screens' buttons: the AMOLED's left = CHAT, right = back to the photo or text from before (`{t:"mode",
  m:"chat"|"back"}` from the screen; the server keeps comm.prev); the S3 board's button: CHAT when a message waits, back
  from the chat, else the info box.
  **Notifications**: NOTIFY ME in the phone's CHAT tab subscribes that phone (Web Push, the same VAPID keys as TUSA:
  `{t:"push", on, sub}` -> storage `push:<id>`, newest 20 phones per screen; a test notification comes at once). When
  the screen writes in the chat (its keyboard), every subscribed phone gets "<screen name>: <text>"; a tap opens
  /thuisfront/?chat=<id> (sw.js, scope /thuisfront/; manifest.webmanifest makes it a home-screen app). On an iPhone it
  only works from the home-screen app (Share > Add to Home Screen, iOS 16.4+), the page says so.
- **CLOCK**, the second web app: the time in big dot-matrix digits (5x7, unlit dots dimly visible), DOS colours,
  black or dark background, 24 h or 12 h (AM/PM), seconds as a row of 60 dots / big HH:MM:SS / off, date on/off,
  time zone from the phone (IANA name for browser screens; turned into a POSIX TZ string for the board, which keeps
  the time itself with NTP). Drawn by drawClock() in dev/render.js and scrClock() in screen.cpp (pixel-identical).
- CLOCK **SCREEN ON: WHEN MOVED** (firmware 1.9): clock.motion 1 = the screen is dark until the device moves (or
  the button is pressed, or the phone changes something), then on for clock.mtime seconds (5 s - 30 min);
  clock.msens 1 (a shake) - 10 (a touch) -> motionThreshold() 0.5 g .. 0.03 g from the slow average (gravity).
  The board reads the 1.47B's QMI8658 accelerometer (motion.cpp; I2C 48/47, only when the backlight is on 46, because
  on the plain 1.47 pin 48 is the backlight) and says imu:1 in its hello; a browser screen uses devicemotion (phones,
  tablets; iOS asks on the first tap) and stays on when it never feels anything. Without a sensor: always on.
  COMM has the same, with its own comm.motion / msens / mtime (firmware 1.10; SCREEN ON block under the COMM tabs);
  there new text, a new photo or incoming video also keep it awake.
- CLOCK **ALARMS** (firmware 1.19): up to 4 in clock.alarms ({on, t minutes, d days bits 0 = Sunday .. 6 (0 = once:
  the board says {t:"alarm", st:"done"} and the server turns it off), lb label, s sound 0-5 built-in (BEEP, CHIME,
  RISING, DIGITAL, BIRDS, MARIMBA, made by synth() in alarm.cpp and alSynth() on the phone) or 9 = your own, v volume,
  f fade-in s, z snooze min, skip YYYYMMDD, k (changes count, set by the server)}, alstop (stops by itself after min),
  alzmax (snoozes, 10 = no limit), alsleep / algoal (half hours). Your own sound: the phone decodes any song, you pick a
  part (5-120 s), it renders it 16 kHz mono with OfflineAudioContext, normalises it and sends "HFS1" (IMA ADPCM, ~1 MB
  for 2 min); stored as blob "sb", clock.snd / sndName / sndLen; boards whose hi says spk:1 (the RLCD) get it before
  the state (hi's sb = the one they have). The board rings whatever web app is on (alarm.cpp, scrAlarm: blinking
  frame, label, time, how to stop it); the RLCD plays it on its ES8311 (Waveshare's codec_board in src/ExternLib, only
  built with HF_RLCD), the others flash (the S3's LED blinks red). BOOT = snooze, KEY or holding BOOT 1.5 s = stop
  (C6: tap / hold). It tells error.blue {t:"alarm", st ring/test/snooze/stop}; the phones show RINGING with STOP /
  SNOOZE ({t:"alarm", a} to the board) and TEST rings one for 20 s. The clock shows the next alarm under the date and,
  from goal + 3 h before it, SLEEP 7H50 and a dot per half hour of the goal (lit = still to sleep) in 90-minute
  groups (alarmView / drawClock in render.js = alarmTick / scrClock in the firmware).
  ALARM SONG (firmware 1.22, the RLCD): clock.amp = a path on its SD card; an alarm with s 10 plays it through the
  MP3 player (alarm.cpp mp3Start / mp3End: repeat one, louder over the fade-in, then the player's song back, paused).
  The CLOCK page lists every MP3 on the card (the MP3 app's {t:"mp3", a:"list"} pages) with a search; SET makes it
  the alarm song and switches the alarms to it. The page shows only what the screen can use (no colours on the
  black-and-white RLCD, SCREEN ON only with a motion sensor, no LIGHT / SCANLINES on the RLCD); the uploaded-sound
  editor (HFS1) is gone from the page (the server and firmware still play an old one, s 9).
- **MP3** (web app, firmware 1.21, only boards whose hi says mp3:1: the RLCD with a TF card): MP3.EXE's player and five
  views inside Home Front (esp32/HomeFront/src/mp3: player, views, gfx copied from esp32/RlcdMp3, built only with HF_RLCD;
  hfmp3.cpp joins them to Home Front, the 1-bit picture goes into FB as IX_WHITE / IX_BLACK, PAPER the other way round).
  state.mp3 = {view 0 DOT MATRIX .. 4 TURNTABLE, vol, shuf, rep 0 all / 1 one / 2 off, paper}. The songs go by requests:
  phone {t:"mp3", r, a: list (o, n <= 60) | play (i 1.. or p path) | toggle | pause | resume | next | prev | seek (f 0-1) |
  del (p) | rescan | now} -> server (new r, kept in reqs) -> board -> {t:"mp3r", r, j: {ok, now, and for list: o, total,
  songs [[path, KB]], lc, c, tt / fr MB}} -> only the asking phone. The board also sends {t:"mp3now", j: {i, n, ti, ar,
  al, el, du, pl, pa, v, c, lc (list changes), tt, fr, kb, p}} when something changes and every 5 s while playing (kept
  as devInfo mp3now; a new lc makes the phones read the list again). Uploads: the phone sends "HFM1" u32 id, u32 offset,
  u32 total, u8 name length, name (plain letters, .mp3), up to 160 KB of the file; error.blue passes it to the board,
  which writes /MUSIC/<name>.part on the card and answers {t:"mp3up", u, o, d, e}; the phone sends the next piece after
  each answer, and the last one renames it (a song with the same name is replaced). The speaker is shared: the player's
  speaker task asks alarmFill() first, so an alarm rings over the music. On the board BOOT = play / pause, KEY = next.
  The RLCD's TLS buffers are in PSRAM from 1.21 (mbedtls_platform_set_calloc_free), so the speaker and the card leave
  room for the connection.
- **FOX** (web app, firmware 1.11): a low-poly 3D fox in a box, DOS green on black. public/thuisfront/dev/fox.js has the
  shape (lofts of rings; tools/hf-foxmesh.mjs writes the same tables to esp32/HomeFront/fox_mesh.h), what it does
  (foxStep: tilt = slide / hold on, turning the box turns it, a knock = jump, shaking / spinning = dizzy, upside down =
  tumbling, still = sit, 45 s still = sleep) and the drawing (drawFox: floor grid, shadow, flat-shaded triangles far
  first with outlined ring edges, eyes, zzz / ! / stars, a top bar with its mood). fox.cpp is the same in C (poses and
  pixels checked equal with the host simulator). The screen with a motion sensor runs the fox; while a phone has the
  FOX view open ({t:"watch", fox:1} -> the server tells the screen {t:"watch", fox:n}) the screen sends
  {t:"fox", p:[19 numbers], r:[raw sensor]} 12 times a second and the phone draws the same fox (foxLerp between poses).
  Boards: SET UP MOTION on the phone (upright, then tilted right) finds which sensor axis is the screen's right / up / out
  (state fox.axes, e.g. "-y+z-x"); browser screens use devicemotion (+ rotationRate) turned to the screen's orientation.
  CENTRE (1.12): the screen sends its own smoothed position too (u = up xyz + resting gyro xyz, before CENTRE); the
  phone's CENTRE button stores it as fox.zero, and the screen then turns that "up" to straight up (foxZero: Rodrigues)
  and takes the resting gyro off, so a crooked screen counts as level and still. RESET = fox.zero []; a new SET UP
  MOTION resets it too.
  1.13, a world with physics: "up" in the box is tracked with the gyro (the accelerometer pulls it back slowly, only
  when it feels ~1 g); what the fox feels is that gravity plus the box's big jerks (small ones ignored, big ones made
  bigger). On its floor (or its ceiling, upside down) it stands while pressed against it, slides when the slope beats
  friction, and otherwise flies: bounces off walls / floor / ceiling, spins, turns its feet down like a cat, lands
  (dizzy, OOF!). The box (camera, BOX) now fits the screen: walls and ceiling are visible. The tail is a springy joint
  with its own weight (ta / tu with velocities, pulled by gravity minus the body's acceleration and by turning), so it
  trails behind when the fox runs off and floats when it flies. Left alone it lives on its own: walks to spots, sniffs,
  sits, and does tricks (foxAct 1-9: scratching an ear with a hind leg, turning round its spot and lying down
  (COMFY), chasing its tail (then dizzy), a backflip (TA-DA!), playing dead on its side, a play bow (sometimes then
  ZOOMIES!), mousing (a high pounce nose first into the floor, MISSED!), a yawn with a stretch); with a sensor and 3
  minutes untouched it naps. TAP: a tap on the phone's preview -> foxFloorAt (ray to the floor) -> {t:"foxgo", x, z}
  -> server -> screen (board: link.cpp sets G.foxGo*; browser screen: scr.foxGo); tapping a browser screen itself does
  the same. foxGo: a ring marks the spot, a careful look first (HMM? / ?), then one of 4 ways: stalking low with a
  pounce, a row of jumps, sniffing its way in zig-zags, or rolling over the floor; FOUND IT! The pose has 27 numbers
  now (+ cr gx gz gm sc fp bw dd; foxUnpack still takes an old screen's 19). foxstep C vs JS: equal (same random
  numbers, foxRnd hook; dt not a multiple of the thresholds), pixels equal (foxcmp).
- Time zone fix (1.9): configTime() for the internet time sets TZ to UTC; applyTz() now compares with getenv("TZ") and
  runs again right after configTime(), so the clock no longer shows UTC (an hour early in Amsterdam) after a restart.
  Ping reports lt (the board's HH:MM) and tz (its TZ), shown in /api/hf/list as lt / tzNow.
- **ETA**, the third web app: "when I'll be there". Pick IN 5 MIN ... 2 H or AT a time, a description (8x8 DOS
  letters, wrapped over 1-3 lines), +5 / -5 MIN, I'M HERE, CLEAR. The screen shows the description, a big
  dot-matrix countdown (H:MM:SS / MM:SS, then ARRIVING NOW / +MM:SS LATE), a 50-block progress bar and the times.
  State `eta {from, to (unix seconds), text, pal, done, lang}`; the screen counts by itself. drawEta() / scrEta() match.
  From 1.6: Cyrillic letters (А-Я plus Ukrainian Є І Ї Ґ and Ё; small letters show as capitals) in an 8x8 table
  next to the DOS font (CYR in render.js = CYR8 in screen.cpp, made by tools/hf-cyr.py); text goes as UTF-8.
  `lang` 0 = English, 1 = Ukrainian words on the screen (ETA_TXT) and on the phone's ETA panel.
  A transport word in the description turns the bar into a little scene (sceneOf + SCENE_WORDS; whole words or word
  starts, the first one wins): a train (TRAIN, TREIN, SPRINTER, INTERCITY, ПОТЯГ, ПОТЯЗІ, ПОЇЗД, ЕЛЕКТРИЧКА) rides under
  the overhead wire to a station with a canopy, platform clock, clock tower and buffer stop (drawTrainScene / trainScene);
  a car (CAR, AUTO, АВТО, АВТІВКА, АВТІВКОЮ, АВТОМОБІЛЬ, МАШИНА) or a taxi (TAXI, ТАКСІ, ТАКСИ) drives along a road to a
  house (drawCarScene / carScene, from 1.7). Scene colours 51-63 (SCENE).
- The phone draws the letters (any web font) into a picture (HFT1: 16 grey levels, run-length coded, plus letter
  boxes for TYPE); the screen only moves it around, so it keeps going without the phone, and after a restart.
- Server: Durable Object `HomeFront` (src/homefront.js, one instance "main"). WebSockets:
  `/thuisfront/dev/ws?id=` for screens, `/api/hf/ws?id=&home=` for phones; `GET /api/hf/list?home=`, `POST /api/hf/forget`.
  The protocol is at the top of src/homefront.js. Video frames (HFV1 4-bit grey, or HFV2 a colour JPEG for NONE)
  go to a screen only after it said it showed the last one, so a slow screen gets fewer frames instead of a delay.
  A photo (HFP1) is a JPEG the screen's size (320x172, the AMOLED 224x184) made on the phone; the screen puts the filter on itself and keeps it in flash.
  Position: in PHOTO mode with a picked photo / GIF, drag the phone's preview to move it, pinch (or ZOOM slider,
  mouse wheel) to zoom 1-5x, CENTRE to reset. comm.ppx / ppy (where its middle is, from the screen's middle, in
  screen pixels) and pzm (zoom x100); baked into the JPEG(s) by photoPixels(), so screens and firmware need nothing.
  An animated GIF (from 1.8): the phone decodes it (public/thuisfront/gif.js: LZW, transparency, disposal, interlace),
  keeps at most 48 frames (longer GIFs: every n-th frame, shown as long), makes each one 320x172 like a photo and sends
  HFA1: "HFA1" u16 n, u16 0, n x (u16 delay ms, u32 bytes), then the n JPEGs (at most 1 MB; lower JPEG quality / fewer
  frames until it fits). It takes the photo's place (comm.pb). The board decodes every frame once into its own 320x172
  picture in PSRAM (as many as fit with 700 KB to spare, else every n-th) and plays them by time (also with effects off);
  flash (128 KB) keeps the whole HFA1 only when it fits, else its first frame ("pb*" in photo.pb), and then error.blue
  sends it again after a restart. Ping reports psram (KB free) and anim (frames playing).
- **LED MATRIX** (an ESP32 with 16x16 WS2812B LEDs, its own sketch "matrix3d", not in this repo): a screen that says
  `kind:"web", ver:"LED-16x16", mx:1` in its hello. Besides the web apps it has its own pages (it serves them itself at
  http://matrix3d.local): FIREPLACE, MUSIC STUDIO and GAMES & ART. Home Front shows the same pages under ON THE MATRIX
  ITSELF, in a frame (#mx.fire=HF-XXXXXX): public/thuisfront/matrix/{fire,music,apps}.html, made from the sketch by
  `python3 tools/hf-matrixpages.py <sketch folder>`, with matrix/mx.js in front. Their requests (/fs, /fx?poke=1, ...)
  go frame -> postMessage -> the phone's connection {t:"req", r, p} -> server -> matrix, which runs the same handler as
  its web server and answers {t:"res", r, s, j} (JSON) the same way back (at most 8 on their way per phone, 10 s).
  **Flash with Chrome**: error.blue/thuisfront/matrix/flash (also NEW FIRMWARE in its panel), Web Serial + esptool-js
  from /cube/flash. ALLOW USB once (CP210x/CH340), load the .bins from Arduino's Sketch > Export Compiled Binary
  (matrix3d/build/esp32.esp32.esp32: bootloader 0x1000, partitions 0x8000, boot_app0 0xe000, app 0x10000; FQBN
  esp32:esp32:esp32:PartitionScheme=huge_app, core 3.3.12), FLASH. Only an ESP32, asks first for another one than last time,
  never erases. The page keeps the last firmware in the browser (IndexedDB). No firmware on the site: the sketch has
  WiFi details in it (Claude loads the .bins into the page with its Chrome extension's file upload).
- The board's screen chip takes its colours little-endian (RAMCTRL B0h = 00 E8), so lcdColor() does not swap bytes.
- **Updates over WiFi (OTA)**, from firmware 1.4: the board has two app slots (Arduino IDE: Tools > Partition Scheme >
  Minimal SPIFFS (1.9MB APP with OTA/128KB SPIFFS); arduino-cli: PartitionScheme=min_spiffs) and says `ota:1` in its hello. When src/hf_firmware.js names a
  newer version, the server sends `{t:"ota", ver, url, size, md5}`; the board downloads
  /thuisfront/flash/homefront.bin into the other slot (progress on its screen), checks the MD5 and restarts.
  Also an UPDATE FIRMWARE button in the screen's panel. A failed version is not tried again for an hour.
  New firmware: build, then tools: fwpub.sh copies the bins to public/thuisfront/flash and writes src/hf_firmware.js.
- Changing the drawing: change dev/render.js AND esp32/HomeFront/screen.cpp the same way.

## ERROR-CUBE (error.blue/cube)

ERROR-DOS on the Waveshare ESP32-S3-Touch-AMOLED-2.16, the white cube. Everything about the firmware, its
programs and the link protocol: esp32/ErrorCube/README.md.

- **error.blue/cube**: your cubes (saved on the phone in `cube.devices`), add one with its 6-letter link code (or scan
  the QR code in LINK.EXE: it opens /cube/?code=...). Each cube talks to the page through the room `error-cube/<CODE>`.
- **Web apps**: public/cube/apps (one .js file + a line in apps.json; API in public/cube/apps/README.md).
- **New firmware**: bump CUBE_VERSION in esp32/ErrorCube/src/core/config.h, run `tools/cube-fwpub.sh "notes"`, push.
  The cubes find public/cube/flash/firmware.json and install it themselves (when the screen is asleep, or at once with
  INSTALL on the phone). First install: error.blue/cube/flash with USB.

## CLOCK.EXE on the 2.13" e-paper (error.blue/eink)

One clock face (NEXT HOURS: the time and the coming weather), built to last on a battery, on the Elecrow CrowPanel ESP32 2.13" E-Paper HMI. Everything about it: esp32/EinkClock/README.md.

- **Putting it on:** Chrome or Edge on a computer, error.blue/eink, BACK UP once, FLASH. The page sets the time after.
- **New version:** bump CLOCK_VERSION in esp32/EinkClock/EinkClock.ino, `esp32/EinkClock/sim/build.sh`, compile (see the
  README), `tools/eink-fwpub.sh esp32/EinkClock /tmp/eink-build`, push.
- The board comes with one of two screen chips (SSD1680 or JD79661); the firmware finds out which by itself.

## NEWS, the morning paper (error.blue/news)

Every morning a scheduled Claude task (esp32/NewsCube/DAILY.md) writes a new paper before 06:00: 6 stories (world +
Netherlands), each with a little game (quiz, true or false, guess the number, put in order, word scramble, catch), 3
things to learn and a brand-new game of the day (a JavaScript file). It checks it with `python3 tools/news-check.py`
(text limits, ES5, then the real app in the cube simulator) and pushes public/news/.

- **On the cube:** the NEWS web app (public/cube/apps/news.js) on ERROR-CUBE (WEB > NEWS), or NEWS-CUBE, which starts
  in it. The weather comes live from `/api/news/weather?lat=&lon=` (src/news.js).
- **In a browser:** error.blue/news (read it), /cube/apps/run.html?app=news (play it).

## FunKey S apps (error.blue/funkey)

Every OPK made for the FunKey S is published here, and error.sync (the Windows program that syncs the FunKey) reads the
list: with **Auto OPK upload** on it installs new apps and updates on the FunKey by itself when it is plugged in, and
checks again every 30 minutes. FLASH.EXE shows the same list under FUNKEY S.

- `public/funkey/catalog.json`: `{device, updated, errorsync:{version,url,size,sha256,built,notes}, programs:[{id, name,
  version, built, about, category, desktop, folder, opk, size, sha256, icon, shot, notes}]}`. Paths are relative to the
  catalog. error.sync compares `version` (dotted numbers) with the copy on the card (matched by `desktop`, the OPK's
  .desktop file name), checks `sha256` before anything goes onto the card, and puts new apps in `folder`.
- `public/funkey/opk/<id>.opk`, `icons/<id>.png` (the OPK's own icon), `shots/<id>.png` (a 240×240 screen at 2×),
  `errorsync/errorsync-windows.zip`.
- `firmware:[{id, name, version, built, about, notes, file, url, size, sha256, shot, parts:[{path, size, sha256}]}]`:
  the error.dos firmware (.fwu, ~220 MB). It is kept as 24 MiB parts in `public/funkey/fwparts/<id>-<version>/` (the
  site's files may be 25 MiB at most); `url` is `firmware/<file>`: error.blue/funkey/firmware/<file> goes to the Worker
  first (run_worker_first, src/index.js funkeyFirmware), which joins the parts into one download with the real
  Content-Length (HEAD gives the size). error.sync 1.2+ shows it on its Firmware page, compares `version` with what
  error.dos writes to the card (`FunKey/.errordos/release.txt`, error.dos 1.3+), checks `sha256` and puts it on the card.
- `public/funkey/index.html`: the page: a wall of app icons that fills the window; touch one for a small menu with its screen (`shot`, or several: `"shots": [...]`)
  as an animated header, what it is and the download. The firmware and error.sync are the last tiles; `/funkey/#<id>` opens one.

Publishing (run from the repo root, then commit `public/funkey` and push; Cloudflare deploys main):

```bash
tools/funkey-opkpub.sh app.opk --about "One line: what it does" --shot screen-480.png --notes "What's new"
tools/funkey-opkpub.sh app.opk --version 2.0 --folder Games      # optional: own version / folder
tools/funkey-opkpub.sh --errorsync errorsync-windows.zip --version 1.2 --notes "What's new"
tools/funkey-opkpub.sh --firmware FunKey-rootfs-errordos-1.3.fwu --id errordos --name error.dos --version 1.3 \
    --about "One line" --notes "What's new" --shot screen-480.png   # parts + catalog entry; older parts removed
```

A firmware push is ~220 MB: if GitHub refuses one push as too big, push the parts in two or three commits and
`catalog.json` last (the page and error.sync only see the new version once the catalog names it).

The script needs `unsquashfs`. It takes the id from the OPK's file name (or `--id`), the name and category from its
desktop file and the icon from inside it, keeps the first `about` and `shot` it was given, and raises the minor version
when the file changed. The same file twice changes nothing.

### LAST LIGHT (tools/lastlight)

A FunKey S game in C (SDL 1.2, software HDR renderer, no GPU): `sea.h` renderer and the FILM / INK / PIXEL looks, `things.h` ships, reefs,
the Pilot and the harbour, `audio.h` sound, `main.c` the seven nights (`SH[]` is the list of ships), `test.h` the test player.
- `bash build.sh` builds `/tmp/lastlight-build/` (`tst`, `lastlight`, `lastlight.opk`); needs libsdl1.2-dev, squashfs-tools and the FunKey SDK 2.3.0 in /opt.
- `tst looks DIR` pictures of every scene, `tst bot 1 0` plays the whole game with the buttons, `tst fuzz SEED N`, `tst bench`,
  `LL_VID=v.rgb LL_WAV=v.raw tst trailer` records the trailer.
- Voices: `lines.txt` + `cast.txt` -> `python3 mkvoice.py` -> `voices.bin`, `voices.h` (Piper en_GB VCTK, CC BY 4.0).

### FunKeys of other people: error.dos HOME (error.blue/my, tools/myfunkey)

A firmware of its own for other people's FunKey S. At the first start MY FUNKEY leads the owner through it: a QR of that FunKey's own
page, the code that opens it, and the cable. USB is on by itself there (no MOUNT USB to find); the screen follows the sync and says when to unplug. There they choose games, news, updates and the start screen; the error.sync dock (2.1+) or
SYNC NOW on the page (Chrome or Edge, File System Access) brings it over. No account, no names.

- `tools/myfunkey/`: the app MY FUNKEY (`link.h` has the sums behind QR and code), `build.sh`, and `home-fw.sh VERSION`, which makes
  error.dos HOME out of the newest error.dos in catalog.json. After every new error.dos: run it again with a higher VERSION.
- `public/funkey/home.json`: the HOME firmware. Never put it in catalog.json: that is what goes onto the owner's FunKey.
- `tools/myfunkey/usb.h`: lends the card with the FunKey's `share` script and reads progress.txt straight from the partition.
- `public/my/install.js`: puts error.dos HOME on a FunKey from Chrome or Edge, for error.blue/my and for section 8 of error.blue/dock/flash
  (a FunKey to give away: also takes the old code off).
- `public/my/`: the page (`key.js` the code, `card.js` the sync, the same rules and notes as the dock's sync.c: change both).
- `src/fk.js`: `/api/fk` (the choices, D1 table `fk_my`) and `/api/fk/cat/<id>` (the catalog for one FunKey). `OWN` = apps other people never get.

## PICO-8 games on the FunKey (tools/fkp8)

`tools/fkp8/` builds one FunKey OPK per PICO-8 game: the cart plus fkp8, a FunKey build of fake-08 (MIT) with its own
host (240×240 SMOOTH/SHARP scaling, buttons, saves in /mnt/FunKey/.fkp8, lid / Instant Play, draw skipping when late,
fixes for the FunKey's broken libm). See tools/fkp8/README.md. Published here: Pico World Race (PAK-9) and Air Pico
(Mot), both CC BY-NC-SA 4.0. Only carts whose licence allows sharing go on error.blue.

## Max en DOOS (error.blue/other/max)

Two separate AIs in a drawn attic: Max, a brilliant nihilist game developer, and DOOS, his computer, who is sure that he is alive. Max writes prompts, Claude rewrites DOOS (who he is, his voice, his 3D body), and both know everything that happened before. Hidden, only with the owner's personal link; the key itself is not in this repository.

- Page: `public/other/max/index.html`, built by `tools/max/bouw.mjs` from `tools/max/src` (never edit the built file). Server: `src/max.js`, with the limits for each day.
- `LEND` in `src/max.js` decides whether the app may use the keys of the family app; otherwise it needs `MAX_ANTHROPIC_KEY` and `MAX_ELEVENLABS_KEY`.
- What Claude writes for DOOS's body is never run by the browser: `src/bak.js` walks through it with a budget of steps.
- DOOS learns to walk by trial and error (`src/natuur.js`); `node tools/max/loop.mjs 0` measures it.
- `src/camera.js` is the cameraman: he follows the story, creeps in on whoever speaks and keeps both of them in the frame.
- Every round Max grows and invents (`askGroei`, `askIdeeen` in `src/breinen.js`): four lines are added to his own character (the last 40 are kept in the browser, and are the notes on the board on the wall), and four ideas are made up that `speel()` in `src/main.js` plays one by one.
- Rare guests: the neighbour (`buurman()`, at most twice a session) and the revenge of DOOS, who rewrites Max (`wraak()`, about two sessions in five, at most once in 20 hours).
- `src/logboek.js` is the wall screen with a picture of every version; `src/lucht.js` holds the dust, the smoke, the floating code and the torn picture.
- Two languages, `src/taal.js`: Dutch and Ukrainian (DOOS is called ЯЩИК there). The instructions for the minds stay Dutch; `TAAL` in `src/breinen.js` makes everything people hear or read Ukrainian. Native Ukrainian voices: `VOICES_UK` in `src/max.js`.
- `src/menu.js` is the menu; while it is open `src/tijd.js` stops the clock, so use its `wait`, `na` and `ms` and never `setTimeout` for anything in the show.
- Thinking and talking overlap: `zeg()` returns when a line starts, `rust()` waits until all has been said. The voice is made as soon as the spoken part of an answer has arrived (`mee()`).
- Every DOOS is kept with his picture in the table `max_dozen` (`/api/max/doos`, `/api/max/dozen`).
- The trailer (`src/trailer.js`, 38 seconds) is cut on a song that Max sings. The song is made once for each language by the site's own ElevenLabs (`/api/max/lied`, table `max_lied`; raise `LIED_KEER` in `src/max.js` to have it made again) from the same words, `RIJM`. Without the song it runs on `trailer-basis.mp3`, a piece of `tools/max/geluid/muziek.mp3`.
- The room remembers (`src/spullen.js`): things that come out of DOOS stay, with weight and a life of their own, kept in the browser until the red button. Pieces break off when he changes.
- The red button is real 3D (`src/knop.js`) and first shows what dies (`src/rouw.js`).
- What only Claude can do stands in his answer (`patch()` in `src/breinen.js`, carried out by `regie()` in `src/main.js`): `<terug>` turns time back to an earlier version with its room (`b.archief`), `<wereld>` changes gravity and tempo for a while, `<kind>` splits off small ones with their own mind and voice, `<max>`/`<maxlijf>` rebuild Max himself.
- `besef()`: some nights DOOS finds out that you are watching, and what the red button is for. The lines he panics with (`src/paniek.js`) are spoken once, kept in `max_lied`, and ready before anybody presses.
- `src/haper.js`: when nobody speaks for more than 2.6 seconds, the picture frays until only a buffering sign is left, and it snaps back with the first sound of a voice.
- No circles: every answer names its point (`kern`), both minds see what was already said, `askIdeeen` sets the course of the story (`draad`), and `uitKring()` breaks in when lines start to look alike.
- `src/filter.js` holds the film looks. Only Claude chooses them (`<filter>` in his answer); a few moments of the story bring their own.
- While a voice is still being made DOOS mumbles and trembles, and Max may comment (`wek()` in `src/main.js`); his first line about a new body is written before the body is finished (`straks()` in `src/breinen.js`).

## Mijn boekenkast (error.blue/kast, not on the menu)

The owner's private idea shelf as a web app: games on a bookcase, devices on a table, apps in a box of floppy disks, each
with a branching view, a PRD and a process log. The source is a private artifact, not this repository. `public/kast/kast.bin`
is that page, encrypted; it opens only with the link that carries the key behind the `#`.

After a change in the artifact: put its files in a folder and run `node tools/kast.mjs FOLDER KEY`, then commit
`public/kast/kast.bin`. The packer reads the kast.bin that is already there to keep the history for the time slider (tools/kast_sinds.mjs), so pull before you pack. In the web app an opened branch has a button: Claude grows four suggestions on it, each with four pitfalls and solutions
(`/api/kast/groei`, kept in D1 table `kast_tak`). Notifications: every `project_update` a chat gives to Glovia goes to the phones that turned them on in the web app
(`src/kast.js`, `public/kast/sw.js`), and into its list of messages. The key stands in `web.txt` in the artifact. Never put the key or the unpacked files here.
