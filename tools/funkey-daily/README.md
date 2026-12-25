# A new FunKey S game every morning

Oleksiy asked (2026-12-25) for a new game in error.sync every morning at 07:00. This folder is what each night's run needs.

## Hard facts
- FunKey S: 240x240 screen, one ARM Cortex-A7 at 1.2 GHz, 64 MB RAM, no GPU, mono speaker (little below 200 Hz). SDL 1.2, C. About 15-25 times slower than the build machine: keep a frame at 1-1.5 ms there.
- Buttons arrive as keys: D-pad u/d/l/r, A a, B b, X x, Y y, L m, R n, START s, FN k, MENU q. MENU must reach a pause menu with quit.
- The device's libm is broken (floor, sin, cos, exp, pow, lround). Use the maths in `../summers/gfx.h` (only sqrtf is safe).
- Lid close sends SIGUSR1: save at once, then Instant Play. Copy it from `../summers/main.c`. Saves go in /mnt/FunKey/.<id>/.

## Steps
1. `bash setup-env.sh` (SDK in /opt/FunKey-sdk-2.3.0, SDL in /opt/sdl12, mksquashfs, qemu-arm-static, /opt/armroot). fonttools and Pillow come from pip.
2. `../summers/` is a complete working example: engine (gfx.h), sound (audio.h), build.sh, tests (test.h), guide (guide.h). Reuse the engine, not the look or the idea.
3. Put the new source in `tools/<id>/`, with `<id>.funkey-s.desktop` (must end with an empty line) and a 32x32 icon.
4. Publish: `tools/funkey-opkpub.sh <id>.opk --version 1.0 --about "..." --notes "..." --shot screen-480.png`, commit `funkey: <id> 1.0`, push to main, wait for the check run to succeed, then read the live catalog. If main moved: fetch --unshallow, rebase, take their catalog.json and run opkpub again.
5. Add a line to GAMES.md in the same commit.

## The trailer
Oleksiy asked (2026-12-25) that every game starts with a short trailer: 20-35 seconds before the title screen, drawn live by the game's own engine (no video file), with its own music, camera moves, cuts and a few big words, ending on the title. It shows the mood and the best looks, but not the ending, the twist or any solution. Any button skips it. It plays by itself on the first start only; after that the title screen has "trailer" to watch it again. Never play it when the game resumes after lid close.

## Must be true before publishing
- The trailer looked at as a row of frames, plays on both builds, can be skipped, and spoils nothing.
- A test player that only follows the on-screen guide finishes the game (button presses only), on the PC build and on the FunKey build under qemu.
- AddressSanitizer/UBSan clean over that playthrough and over random buttons.
- Frames looked at as pictures: every place, menus, text fits, nothing covers the guide line.
- Save, lid close and resume work.
