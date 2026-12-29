# Tests

The first three run on the computer. They play the original's own code in a small Z80 interpreter (`rules/z80.h`) and compare it with the sources of the game. They need the original in `original/` and a C compiler. Make its memory first:

```
mkdir -p build/map
python3 tools/map/dump.py build/map/run.bin build/map/bank1.bin
```

| Test | What it compares |
|---|---|
| `rules/lockstep.c` | whole halves with the same keys and the same dice: everything that the rules know, and the sounds that they ask for, after each pass |
| `rules/codes.c` | the cup, the league, their tables and their codes |
| `sound/lockstep.c` | the registers of the AY in each frame, for every sound and for sounds one after the other |

```
R="src/rules/rules.c src/rules/ball.c src/rules/state.c src/rules/common.c src/foe/foe.c"
cc -std=gnu99 -O2 -w -Isrc -o build/map/lockstep test/rules/lockstep.c $R
build/map/lockstep build/map/run.bin 1 12 5000
cc -std=gnu99 -O2 -w -Isrc -o build/map/codes test/rules/codes.c src/menu/cup.c $R
build/map/codes build/map/run.bin
cc -std=gnu99 -O2 -w -o build/map/sounds test/sound/lockstep.c src/tunes/tunes.c
build/map/sounds build/map/bank1.bin
```

The numbers after the memory are the first seed, how many halves, and the passes of each. A program ends with 0 when all is equal, and prints what differs.

## On the Next

`next/run.sh SCENARIO [PROBE]` starts the program from NextZXOS on an emulated Next. It needs pinesy-harness, MAME's ROMs for `tbblue`, and an SD card image. It names the variable of the shell that is missing.

| Command | What it prints |
|---|---|
| `next/run.sh play.scn play.lua` | a match with the computer on both sides, one line for each second: passes, late pictures, clock, zone, camera, score. There are 16 or 17 passes, and no late picture during play |
| `NEXT_TEXT=21,25,31 next/run.sh cup.scn text.lua` | the text on the screen at those seconds |
