# Match Day II Enhancer

The football game of 1987 for the ZX Spectrum, by Jon Ritman and Bernie Drummond for Ocean, as a program of its own for the ZX Spectrum Next. The rules, the computer players, the menus, the cup, the league, their codes and the sounds are those of the original. The pictures have 256 colours, and the ground and everybody on it move smoothly, 50 or 60 pictures a second. Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/goal.png" width="256" height="192" alt="A goalkeeper waits in front of his goal, with players of both teams around the ball"> <img src="docs/screenshots/play.png" width="256" height="192" alt="Players of both teams run for the ball"> <img src="docs/screenshots/menu.png" width="256" height="192" alt="The menu, with the ground in the evening behind it">

## Get the game

The game is on SPUN, the Next's package manager: [Match Day II Enhancer](https://spun.nextbestnetwork.com/catalogue/fu9prj). On a Next with SPUN:

```
.spun get fu9prj
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/fu9prj/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/match_day_ii](https://www.stalepixels.com/dev/spooge/match_day_ii/).

## What you need

- A ZX Spectrum Next, with 1 MB or 2 MB.
- `MatchDayII.nex`.
- The original disk file, `Matchday 2.dsk`, 214784 bytes. The program reads its players, texts, tunes and tables from it. Put it in the folder of `MatchDayII.nex`. When it is not there and the Next is on a WiFi network, the program downloads it at the first start.

You must own the original or be allowed to use it. It belongs to its owners.

## Controls

| What | Player 1 | Player 2 |
|---|---|---|
| left, right | O or 6, P or 7 | 1, 2 |
| up, down | Q or 9, A or 8 | 4, 3 |
| kick | 0, CAPS SHIFT, Z, X, C, V, SYMBOL SHIFT, B, N, M | 5 |
| pause | H | H |

Player 1 can also use a joystick in the first port, and player 2 one in the second. The menus change the keys.

In a menu, ENTER or the fire button takes a line, and any other key goes to the next one.

## How to play

You control the player with the arrow over his head. He is the one who is nearest to the ball.

- Any key starts play at a kick-off.
- Run into the ball to have it. Press kick to pass or to shoot in the direction that he faces.
- The kickometer at the top goes up and down. Its place when you press kick is the strength of the kick. Below zero, the ball goes backwards. The arrow shows the strength too.
- Press kick when the ball is high in front of him, and he jumps for a header.
- When a shot comes at your goal, the goalkeeper is yours: a direction and kick make him dive, kick alone makes him jump.
- For a corner, a throw-in and a goal kick, wait for the player to be ready. Then press a direction and kick.

"Matchday options" has the length of a half, the kickometer, the skill of the computer, and who controls the goalkeepers. A cup and a league give a code after each match. Type it with "Start old" to go on another day.

## Build

You need Docker, git, GNU make and Python 3.9 or later. After a clone, get the framework:

```
git submodule update --init
```

```
make            build/debug/MatchDayII.nex
make release    build/release/MatchDayII.nex
```

The build does not need the original. The tools for the pictures, the map and the tests read it in `original/`, which git ignores.

## More

- [AGENTS.md](AGENTS.md): how the program works.
- [docs/map.md](docs/map.md): the original, its data and its rules.
- [gfx/README.md](gfx/README.md): pictures and masks. [tools/art/README.md](tools/art/README.md): the programs that paint them.
- [test/README.md](test/README.md): the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).

The original game belongs to its owners.
