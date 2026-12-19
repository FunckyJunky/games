# fkp8: PICO-8 games as FunKey S OPKs

One OPK per game: the cart(s) plus **fkp8**, a FunKey build of the open-source PICO-8 player
[fake-08](https://github.com/jtothebell/fake-08) (MIT) with its own FunKey host. Made 2026-12-18.

| OPK | Game | Licence | On error.blue |
|---|---|---|---|
| `pwr.opk` | Pico World Race by PAK-9 | CC BY-NC-SA 4.0 | yes |
| `airpico.opk` | Air Pico by Mot (two carts that load each other) | CC BY-NC-SA 4.0 | yes |
| `lowmemsky.opk` | Low Mem Sky by Paul Nicholas (Liquidream) | none given (all rights reserved) | no, own FunKey only |
| `winterwood.opk` | Winterwood by Henry "Jusiv" Stadolnik | none given (all rights reserved) | no, own FunKey only |
| `dotgames.opk` | DOT Games: all 10 DOT games (error.blue's own PICO-8 games on a 32×32 LED dot display, made with Claude) in one app, with a game list (`dotgames.p8`) | the author's own | yes |

## On the FunKey

| Button | Does |
|---|---|
| D-pad | PICO-8 arrows |
| A or Y | PICO-8 O (Z key) |
| B or X | PICO-8 X |
| START | the pause menu: continue, the game's own items, reset cart, exit game |
| R | screen: SMOOTH (default; 128 → 240 with soft pixel edges, no thin columns) or SHARP (plain nearest pixels) |
| L | FPS and CPU readout in the corner (red above 100 %) |
| MENU | quit |

- **Saves** (each game's `cartdata`) go to `/mnt/FunKey/.fkp8/cdata/<key>.p8d.txt`: within 2 s of the game saving, on quit and on lid close. The screen choice is in `/mnt/FunKey/.fkp8/settings.txt`.
- **Lid close:** saves are written and Instant Play starts the game again when the lid opens (from its title: PICO-8 games can't be frozen mid-play).
- **Speed:** when a frame runs late, the next `_draw` is skipped (never two in a row), like PICO-8 itself does, so the game keeps its speed and only the picture rate drops.

## How the carts were taken out

The PICO-8 exports (Raspberry Pi / Windows) keep the cart in `data.pod`: a `CPOD` archive of `CFIL` entries (`CFIL`, 4 bytes, 4-byte size, 64-byte name, data). The entry named `<game>.p8` is the plain 32 KB cart ROM (code at 0x4300 in PICO-8's `\0pxa` compression); a multi-cart game has more `.p8`/`.p8.png` entries. `tools/rom2png.py` wraps a ROM in a `.p8.png` (each byte in the low 2 bits of A, R, G, B of one pixel). Low Mem Sky came as a `.p8.png` already. `tools/pxa.py` decompresses the code for reading.

## Building

```bash
bash setup-funkey-env.sh                      # FunKey SDK, SDL 1.2 for the PC, mksquashfs, qemu
tools/get_fake08.sh                           # fake-08 at the pinned commit + z8lua, patched (tools/patch_fake08.py)
export PATH=/opt/sdl12/bin:$PATH && make      # fkp8 for the PC (tests)
export PATH=/opt/FunKey-sdk-2.3.0/bin:$PATH && make funkey   # fkp8.funkey
tools/mkopk.sh                                # opk/<id>.opk for every line of games.txt
tools/mkopk.sh dotgames                       # only these ids
```

**DOT Games:** `dotgames.p8` is the list; it starts a game with `load("<cart>.p8")`. The DOT carts in `carts/` are the project's carts with a pause-menu item "all dot games" (slot 5) added by `tools/dotpack.py <dot carts> carts/`, which loads the list again (fake-08's own load breadcrumb is added in the old cart's sandbox, where its helper doesn't exist, so it never shows). New DOT versions: run `tools/dotpack.py` on them, then `tools/mkopk.sh dotgames`. Lines starting with `__` end a .p8's code section in fake-08, so the added code avoids them.

A new game: put its cart(s) in `carts/`, a 32×32 icon in `opk/icons/<id>.png`, a line in `games.txt`, run `tools/mkopk.sh`. If its licence allows sharing, publish it with `tools/funkey-opkpub.sh opk/<id>.opk --about "…" --shot shot.png` in the error.blue repo.

**The patches to fake-08** (`tools/patch_fake08.py`): pause menu "exit game" quits instead of opening fake-08's cart browser; `_draw` can be skipped when late (`__fk_skip`, also put into the cart sandbox); saves written within 2 s of `dset()`; log file off unless `-DFK_LOG=1`.

**FunKey maths:** the FunKey's libm returns `floor()` unchanged and gets `exp2f`/`pow`/`powf` (about 1 %) and `sin`/`cos`/`sincosf` (beyond ±7 rad) wrong. fake-08's sound uses all of them (note pitch is `exp2`), so the FunKey build links with `-Wl,--wrap=…` and `host/fkmathwrap.c` answers instead (bit tricks and series; matches the PC to ~1e-16). The C++ runtime is linked statically (the FunKey's own `libgcc_s` / `libstdc++` aren't relied on).

**Test hooks** (PC and qemu): `FK_FRAMES=n` (unthrottled), `FK_KEYS="start+len:KEYS,…"` (L R U D O X P S F M), `FK_SHOTS=dir` with `FK_SHOT=f1,f2` or `FK_SHOT_EVERY=n` (240×240 PNGs), `FK_WAV=file` (sound rendered per frame), `FK_PROF=1`, `FK_SCREEN=smooth|sharp`, `FK_HOME`.

## Tested (2026-12-18, without the device)

- DOT Games: the list → each game → START → all dot games → the list (no boot, last game kept) → the next game, also from the unpacked OPK; DOT Tolk's font and Ukrainian cards after `load()`.
- The DOT carts (.p8 text carts: sprite-sheet canvas via `poke(0x5f55,0)`, LED dots poked to screen RAM, secret palette, P8SCII wide/tall text, sfx built at run time, DOT Tolk's custom font with Ukrainian letters) played headless on the PC build with scripted buttons: boot, menus, play, maps, drills, word games; 0.06–0.17 ms per frame on average.

- All four games played headless on the PC with scripted buttons: menus, races, planets, the walk, flights; sound rendered (all four make sound).
- The FunKey binary under qemu with the FunKey's C library, run from the unpacked OPKs: frames identical to the PC build for Pico World Race (all compared frames); the other three differ only where the games use the clock (`t()`) or the C library's `rand()` (noise channel). Saves written; START menu and "exit game"; SHARP/SMOOTH and the FPS readout; lid signal → saves written and exit.
- Wrapped maths checked against the PC's libm on the FunKey C library under qemu.
- Time per frame on the PC (Xeon 2.1 GHz): Pico World Race 0.5 ms (95 % under 0.7), Low Mem Sky 0.9 ms (1.2), Winterwood and Air Pico 0.5 ms average with up to 1.4 and 1.6 ms on the frames they update (they run at 30 fps). The FunKey's Cortex-A7 is roughly 8–10× slower, so 60 fps for Pico World Race should hold, Low Mem Sky is close (the draw skipping covers it), Winterwood and Air Pico have twice the time per frame.

**Not tested yet:** the real speed and sound on the FunKey; Instant Play's relaunch; fake-08 isn't a perfect PICO-8, so an odd glitch in a game is possible (Air Pico once drew stray long lines after a crash on the PC too).
