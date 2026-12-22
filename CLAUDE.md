# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

Battalion 2004: a C / OpenGL (fixed pipeline) / GLUT game where the player is a giant monster destroying cities. Originally by Andrew Johnson (1994-96); the 2004 release by J. Alemany added GLUT, OpenAL, levels and TGA textures. Comments mix English and Spanish.

License (`README.txt`): non-commercial redistribution only, and modified versions may not be distributed without the author's consent.

## Branches

- `dev` starts from the original 2004 import (`993bf53`), with OpenAL sound enabled in the Makefile.
- `master` has one more commit, "Remove sound": the `#ifdef SOUND` blocks are deleted from `main.c` for the most part, and OpenAL is commented out in the Makefile.

## Build and run

Dependencies on Ubuntu: `freeglut3-dev`, `libglu1-mesa-dev`, and for sound `libopenal-dev` and `libalut-dev`.

Plain `make` fails with recent GCC, because the code relies on implicit function declarations. Without modifying the sources, use:

```sh
# with sound (dev); the Makefile omits -lalut
make CC="gcc -std=gnu89 -D_GNU_SOURCE" AUDIOLIB="-lopenal -lalut"

# without sound (master)
make CC="gcc -std=gnu89 -D_GNU_SOURCE"

make clean                # removes the .o files, not the binary
```

- `-D_GNU_SOURCE` is required: without it `cuserid()` has no prototype, its pointer is truncated on 64-bit, and `initialization()` can segfault.
- The Makefile has no header dependencies: run `make clean` after editing a `.h` or changing flags.
- On `dev`, building without `SOUND` fails: `id()` in `main.c` calls `playMusic()` outside any `#ifdef SOUND`.
- Compile options: `-DSOUND`, `-DSPANISHLANG` (via `LANGUAGEDEF`), `-DWIN32`. `NETPLAY` is dead code (there is no `net.c`).
- `Makefile.win` and the `.dev` files are for Dev-C++ on Windows.

Run from the repository root:

```sh
./battalion
./battalion -f 1024x768:32    # full screen, GLUT game mode string
```

Sounds are always loaded from `battalion.data/` relative to the current directory. Other data can be relocated with `BATTALIONDATADIR`, and scores with `BATTALIONSCOREDIR` (default `.`). `battalion_hiscore` is tracked by git and rewritten when a monster dies.

There are no tests and no linter.

## Architecture

**Main loop (`main.c`)**: `id()`, the GLUT idle callback, drives everything at about 25 fps: apply `keycontrol` (bitmask of held keys, set and cleared by the key callbacks), run `autopilot()` for computer monsters, call `doUpdate()` for the simulation, then `doDisplay()` → `doDrawing()`. Simulation and rendering share this tick, so speeds and timers are expressed in frames.

**Modes**: the game starts in `DEMOMODE` (computer-played, also the menu). Keys 6-9 pick a monster and start `PLAYMODE`; the monster's death returns to demo mode.

**Coordinates**: the player's monster (`Googelon`, whichever type is chosen) always stays at the origin and the world scrolls around it (`globalxshift` / `globalzshift`). Rival monsters are in the `targets` list. Monster and view angles are in tenths of a degree (0-3600); use `BIG_DEG_TO_RAD`.

**State**: almost entirely globals at the top of `main.c`, accessed elsewhere through `extern`. Entities are linked lists with a dummy head node (`tanklist`, `slaglist` for wrecks, `treelist`, `projectFlight`, `projectboom`, `targets`), so iterate from `->next`. Each frame, nearby or active entities are copied into fixed-size arrays (`allTanksOnPlane`, `allTreesOnPlane`) for drawing and collisions.

**"Tree" means any scenery**: `struct tree` covers trees, buildings, lakes and hills, distinguished by `type` and `treeshape`.

**Update code is split**: despite its name, `update.c` only holds beam/gun handling, monster parameters and helpers. Tanks, projectiles, explosions, trees and targets are updated in `main.c`.

**Rendering layers**: `gprim.c` (primitives) → `objects.c` (`make*()` functions returning display lists) → `graphics.c` (`makeObjects()` builds all the lists and loads textures once at startup; `draw*()` functions use them). `text.c` draws the HUD, menus and scores with the stroke font in `font.c`. Many objects have several variants by level of detail (`lod`, from -1 to 2).

Adding a building shape therefore touches `makebuildingN()` in `objects.c`, `makeObjects()` and `drawtrees()` in `graphics.c`, `buildingHeight()` in `update.c`, and the level files.

**Audio (`audio.c`)**: OpenAL source 0 is the player's monster, source 1 the music, and the rest a pool obtained with `getFreeSource()`. Buffer indices must match the sound constants in `battalion.h`; music starts at `MUSIC_OFFSET`.

**Text**: user-visible strings live in `language.h`, in both a Spanish and an English block; add new ones to both.

## Levels

`battalion.data/data/battalion.levels` holds the number of levels, then one name per line (no spaces: read with `%s`). `loadLevel(n)` reads `roadNN.data`, `treeNN.data` and `tankNN.data`, with `NN` starting at `00`. The versions without a number are not loaded.

Each file is a list of numeric rows ended by a row of zeros; everything after that is ignored and documents the format and type codes. A level is won when every `type 1` entry (building) in the tree file is destroyed.

## Known bug

In `loadLevel()`, `szLevelNumber[4]` is too small for `"00.data"` (8 bytes). With GCC's stack protector, enabled by default on Ubuntu, this aborts with "stack smashing detected".
