# The painters

Each program needs Pillow. The first two read the original's pixels from `original/` and have none of them in them.

| Program | What it paints |
|---|---|
| `people.py` | the 42 pictures of a player and the 14 of a goalkeeper, `art/player` and `art/keeper`. A line from the head to the feet divides each picture into hair, face, shirt, shorts, legs, socks and boots |
| `screen.py` | the loading screen and the font, `art/loading` and `art/font` |
| `world.py` | the ground with its stand, boards, lines and goals: `data/world.bin` and `data/world.nxp`. It is drawn from numbers |
| `small.py` | the ball, the shadows, the arrows and the tiles of the panel: `data/small.bin` and `data/panel.bin` |

After `people.py` or `screen.py`:

```
tools/masks.py palette kit art/player/f00.png
tools/masks.py palette text art/font/chars.png
tools/masks.py palette loading art/loading/screen.png
tools/masks.py make
tools/masks.py check
```

The 16 colours of `kit` are only for the PNGs. The game gives each team its own, in `src/view/start.c`: a colour scheme of the original has a ground and two teams.
