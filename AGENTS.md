# DanDareIIITheEscape

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/DanDareIIITheEscape.nex`. `make release` builds `build/release/DanDareIIITheEscape.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

An enhancer of Dan Dare III: The Escape, Virgin Mastertronic, 1990, from its +3 disk. `docs/map.md` is the map of the original and its rules. All data of the game comes from the player's file.

### Files

| Place | What it is | Where it runs |
|---|---|---|
| `src/main.c` | the loads, and the loop of the play | main memory |
| `src/game/machine.c` | the interrupt, time, keys, the way into the banks | main memory |
| `src/game/game.h`, `pages.h` | what the parts share, and the pages | |
| `src/rules/` | the rules. `state.c` has the state, in main memory | bank 16 |
| `src/view/` | the picture of the play: `cells.c` the world, `stars.c`, `patterns.c` the sprites, `view.c` the rest | bank 17 |
| `src/flow/` | `text.c` letters and print strings, `panel.c`, `scenes.c`, `shop.c`, `tunnel.c` | bank 18 |
| `src/audio/audio.c` | tunes and effects, called by the interrupt | page 38 |
| `src/packed`, `spacebank*`, `panelbank` | data: `data/*.msk` and `data/space*.bin` | |

Main memory calls a bank with one request: `rules()`, `view()` and `flow()` in `machine.c`. One bank can ask another through them.

### Memory

`src/game/pages.h` has every page. While the game runs there is no ROM: `WIN_A` at 0x0000 has `PAGE_WORLD`, with the map and the tables of the rules, and `WIN_B` at 0x2000 has whatever a function needs. A function that takes `WIN_A` puts `PAGE_WORLD` back. The file calls need the ROM and page 10, so everything loads at the start, and there is no file call after `loads()`.

### Time

A pass of the rules is one turn of the original's main loop, 76.5 ms, which is a little under 4 frames of 50 Hz. `picture()` in `main.c` adds the frames that go by to `phase`, and a pass runs when it is over 65536. Between two passes the view shows everything on its way from the old place to the new one, so there is a new picture in each frame and the rules keep their speed, also at 60 Hz.

The original waits for its short sounds, so a pass with a shot or a blast is a little longer there. Here each pass has the same length.

### The picture

- **World:** the tilemap, 40 x 32 cells as a ring, 4 bit tiles. `tiles_make` cuts the pictures of the tiles into cells and keeps each different one once: 512 at most.
- **Space:** Layer 2, banks 33 to 35, scrolled at a sixteenth of the world's speed. 96 near stars are pixels on it. `PAGE_CLEAN` has it with nothing drawn on it.
- **Panel:** Layer 2, bank 36, lines 0 to 63. The copper changes the bank and the scroll at line 64.
- **Things:** sprites, 4 bit. The first are on top: bubbles, the tube, things, the player, smoke, sparks. When all 128 are in use, sparks are lost first. Pattern RAM is a cache of `PATTERNS` patterns.
- **Text** has Layer 2 priority colours, so it is in front of the world and the sprites.
- Palettes: Layer 2 palette 0 has the loading screen and palette 1 the game. The second palette of the tilemap is the flash of the nuke.

### Art

`tools/art/` paints everything. `colours.py` has all colours, `paint.py` reads the original's shapes and colours them, `structure.py` draws the walls, `space.py` the space, `palettes.py` writes the palettes, and `packed.py` makes the masks of what is packed in the original. After a change:

```
python3 tools/art/space.py && python3 tools/art/palettes.py && python3 tools/art/paint.py
python3 tools/art/packed.py && tools/masks.py make
```

Entry 3 of each group of 16 colours is transparent on the tilemap and in sprites.

### Rules for a change

- The rules never draw, and the view never changes the state of the rules.
- `src/rules` must stay equal to the original, random numbers too. Run `test/rules/run.sh` after each change there.
- Write no text of the original in a source file. `print` takes it from the loaded data.
- An array in a 16K bank is a `BANK_ARRAY` (`game.h`). A `static` with a first value goes at the level of the file, not in a function.
- `tools/map/items.py` writes `map.json`, `check.py` checks it, and `tables.py` writes `gfx/pictures.json`.
- `test/README.md` has the tests.
