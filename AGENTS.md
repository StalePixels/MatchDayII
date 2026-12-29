# Match Day II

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
- `make` builds `build/debug/MatchDayII.nex`. `make release` builds `build/release/MatchDayII.nex`,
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

## The game

The rules are those of the original, one pass at a time, and give the same result for the same keys and the same dice. The display is new. `docs/map.md` has the original, `test/README.md` the comparisons.

| Where | What |
|---|---|
| `src/main.c` | the way through the program, the interrupt, the keys, the queue of sounds |
| `src/rules/` | bank 16: `rules.c` the players, goalkeepers, set pieces, clock, `ball.c` how things move and what stops them, the flight, the original's camera. `bank.c` is the way in |
| `src/rules/state.c`, `common.c` | main memory: the state of a match, and what the rules share with the computer players |
| `src/foe/foe.c` | bank 22: what the computer presses for a player |
| `src/view/` | bank 17: `view.c` the picture of a match, `start.c` the hardware, the colours, the pictures as patterns and tiles |
| `src/menu/` | bank 18: `menu.c` the menus and the way through a match, `cup.c` the cup, the league and the codes |
| `src/tunes/` | bank 19: the player of the AY music, and `bank.c`, which the interrupt calls |
| `src/game/text.c` | main memory: the original's texts on the tilemap |
| `src/game/game.h` | the pages of RAM, and the functions that main memory calls in the banks |

`computer`, `rules.c` and `ball.c` never write to the screen. `view.c` never changes the state.

## Time

- A pass of the rules is 3 frames at 50 Hz. The original takes 2.9 interrupts on average: 2.4 when nothing scrolls, 3.4 when it does. `rate` is what a frame adds, in 1/18 of a pass: 6 at 50 Hz, 5 at 60 Hz.
- `view_pass` shows everybody between the last place and the new one, so the movement has 50 or 60 pictures a second. When a picture takes too long, the next one is further on.
- The interrupt counts frames and gives the sound a step 50 times a second. It maps bank 19 and puts back what was there.

- A kick-off waits for a key (`ready` in `src/main.c`), after a goal and after a pause too. The whistle comes after it.

## The picture

- The player sees the original's window: 256 by 192, with the same part of the ground, and the crowd, the kickometer, the clock and the score line in their places. Never show more than that. The computer plays for a player who is outside the window.
- Layer 2 is in its mode of 320 by 256, for its scroll and because a column is 256 bytes in a row. The clip windows of Layer 2, the sprites and the tilemap cut everything to columns 32 to 287 and rows 32 to 223.
- The ground is 992 columns of 256 bytes, and a new column is one DMA copy. Layer 2 is a ring of 320 columns, and the scroll registers turn it.
- Row 40 of the ground is y 0 of the rules, column 0 is x 0x610.
- All 84 patterns of the outfield players stay in pattern RAM. The two goalkeepers have 6 patterns each, which change with the picture. On the right half they are mirrored.
- Sprite 0 is on top. The arrows are first, then everybody from the nearest to the farthest, then the shadows.
- Sprite palette: 16 colours each for the teams, the goalkeepers, the ball, the two arrows. `view_colours` writes them for the scheme.
- The coats with entries 54 to 69 of Layer 2 change all the time, faster after a goal.

## Rules for a change

- The tables that the rules read come from the player's file (`tables` in `src/rules/bank.c`). Do not write one in the source.
- After a change in `src/rules` or `src/foe`, run `test/rules/lockstep.c`. After one in `src/tunes`, `test/sound/lockstep.c`. After one in `src/menu/cup.c`, `test/rules/codes.c`.
- A bank cannot call a function of another bank. `COMPUTER` in `src/rules/parts.h` shows how the rules reach bank 22.
- The program reads nothing from the card after the start. From then on, the pages at 0x0000 to 0x3FFF are windows for data.
