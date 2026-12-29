# The map of the original

`Matchday 2.dsk`, an extended DSK of 214784 bytes. Addresses are those of the running game. `tools/map/orig.py` gives the memory of the game from the file, with the place in the file of each byte.

## From the disk to memory

Track 0 has 9 sectors of 512 bytes: the boot sector and a Speedlock +3 loader, which decodes itself with a running XOR. Tracks 1 to 39 have 5 sectors of 1024 bytes, and the game is on tracks 1 to 9 in plain form. The loader has a table of what to read:

| Part | Track, sector | Sectors | Address |
|---|---|---|---|
| the loading screen | 1, 1 | 7 | 0x4000 |
| high | 2, 3 | 16 | 0xC000 |
| low | 5, 4 | 18 | 0x7800 |

It starts the game at 0xA05C, with bank 0 at 0xC000.

The start-up of the game then does this:

- 0x78FB to 0x96F2 (0x1DF8 bytes) go to 0x5C00. The rest of this map gives the addresses after this move.
- 0x9FB4 (0x5A bytes) go to 0xF17A: texts and tables of the joystick menu.
- 0x5B00 becomes a table of 256 bytes, each with its bits in the opposite order.
- The 42 pictures of outfield players at 0x7170 are made again 2, 4 and 6 pixels to the right, 3 bytes wide, at 0x79F8, 0x86C4 and 0x9390.
- On a 128K, 0x983A (0x77A bytes) go to bank 1 at 0xC000: the player and the data of the AY music. 0x9802 (0x38 bytes) go to 0xAAC8 in place of the start of the beeper player.

The byte at 0xBC74 is 0x89 in this disk image, and 0xC9 on the tapes, which are otherwise the same. It is the number of the first text of the option "kickometer", so the original on this disk shows wrong words there. The game puts the bit right.

## Things

A thing has 27 bytes. The table at 0xA24A has 20: the shadow of the ball, four markers, the ball (0xA2D1), then 14 players from 0xA2EC.

| Offset | What |
|---|---|
| 0 | number. Bit 7 is the team. 0 is the goalkeeper, 1 to 6 the outfield players. In the ball: 0 |
| 1 | bit 0 drawn, bit 1 hidden, bit 2 the ball, bit 3 still, bit 4 does not hit others, bit 5 dribbles past, bit 6 jumps up, bit 7 foot |
| 2 | bit 0 ready for a throw-in, bit 1 at the goal, bit 2 (ball) goes in its main direction only or (player) must turn, bit 3 pressed the same key, bit 4 drawn two times, bit 5 pushed |
| 3, 4 | x along the pitch, even numbers |
| 5 | y across the pitch, larger is nearer |
| 6 | z, the height |
| 7 | picture |
| 8 | x of the picture from x of the thing, signed |
| 9 | step of the walk, 0 to 5. In a marker or a shadow: the width |
| 10 | radius |
| 11 | directions that the last pass left free |
| 12 | bits 0 to 3 the direction of the move, 8 is none. Bits 4 to 6 the direction that it faces. Bit 7 stands |
| 13 | bits 6 and 7 which of the four control slots, bits 0 to 5 passes that control stays |
| 14 | bits 0 to 2 passes to go on in the same direction, bits 4 to 7 and bit 3 a counter that turns the player around an obstacle |
| 15 to 20 | copy of 3 to 8 for the drawing |
| 21 to 26 | what the last drawing used |

Directions: 0 down, 1 right and down, 2 right, 3 right and up, 4 up, 5 left and up, 6 left, 7 left and down. A step is 2 in x and 1 in y.

## The pitch

Lines of the screen are `y - z`. A pixel of the screen is `x - camera`. The camera goes from about 0x640 to 0x8C0. The centre spot is at 0x800, 0x64. The goal lines slant: on the left line `x + y` is 0x708, on the right one `x - y` is 0x8F6. The mouth of a goal goes from y 0x50 to 0x7C and is 0x21 high. The side lines are at y 0x27 and 0xB7.

## The pass

The main loop is at 0xA0BE. A pass takes at least 2 interrupts (0xA142 waits for the counter at 0xA141). In each pass, in this order:

1. The sound of the crowd (0xA17C).
2. Two rotating masks (0xA155: 0xD5 and 0x55) say who moves: the player with the ball in 4 of 8 passes, all others in 5 of 8.
3. The four control slots (0xA57A): for a team, the nearest player to the place where the ball comes down, and the second nearest.
4. The 14 players (0xCC0A).
5. The ball (0xE7D6).
6. Where the ball will be (0xE5E0), the same flight done ahead.
7. The camera (0xAED8), when the counter at 0xCB5F says so.
8. The kickometer (0xB75C), each third or fourth pass.
9. The clock (0xA227), when play goes on.
10. The keys, the pause key and the end of a goal or a half.
11. The drawing gets a copy of what it needs (0xA492).

## Zones and formations

0xE0C9 has the zone: 0 to 14 are 3 rows of 5 on the pitch, 15 is the kick-off, 16 to 19 the corners and 20 to 25 the throw-ins and goal kicks. A formation is 26 zones of 6 players, one byte each: bits 3 to 7 are x / 4 from the own end, bits 0 to 2 are y / 16 from 0x32. There are three: 0x5C00 for a team with the ball, 0x5C9C for a team without it, 0x5D38 for the defensive tactics.

## Tables that the rules read

| Address | What |
|---|---|
| 0xA20D | level of the crowd for each zone |
| 0xD0CB | direction for each joystick value |
| 0xD117 | x and y of a step for each direction |
| 0xD127 | first picture for each direction |
| 0xD19E | the routine, the mask and the second routine of a collision for each direction |
| 0xD2DB | reach of the goalkeeper for each of his dive pictures |
| 0xCFFA, 0xD016, 0xD024, 0xD034 | time, y, x of the pictures and heights of a dive |
| 0xCE4B, 0xCE57, 0xCE63 | speeds of a kick for each of the four strengths |
| 0xDBAB | where the goalkeeper dives |
| 0xDF7A | directions around a neighbour |
| 0xE376 | joystick value for each direction |
| 0xE451, 0xE463 | push that a body gives to the ball |
| 0xE514 | speeds of corners, throw-ins and goal kicks |
| 0xA76D | colours of the six colour schemes |

## Pictures

| Address | What | Format |
|---|---|---|
| 0x5DD4 | font, 42 characters | 8 bytes, top first |
| 0x5F24 | 14 pictures of a goalkeeper, sizes in the table at 0xA9EF | column after column, each from its bottom row up, 0x493 bytes. Again at 0x63B7, 0x684A and 0x6CDD, each 2 pixels more to the right |
| 0x7170 | 42 pictures of an outfield player | 2 bytes wide, 26 high. The left column first, each from its bottom row up |
| 0xA8D4 | the ball at 4 places, 5 high | column after column, from the bottom row up |
| 0xF36A | the goals and the boards, by the tables at 0xB04F to 0xB2D5 | top first |
| 0xB912 | the crowd | top first |

All of them are drawn with XOR.

## The rules

`src/rules` and `src/foe` have each of these with all of its limits.

**Control.** Each pass finds, for each team, the outfield player nearest to the ball, by the larger of the distance in y and half of the distance in x. The place is where the ball comes below 0x1E, when somebody can be there in time: the distance is under half of that time plus 0x10. Otherwise it is where the ball first hits the ground. The player with the ball keeps the control of his team. A player who loses it goes on under it for 20 passes, or 8 when it is the computer's. With two people in a team, the second nearest is the other one's, and they change places as little as possible. A player who is outside the 256 pixels of the screen is played by the computer.

**A move.** 2 in x, 1 in y. Two bodies touch when they are nearer than the sum of their radii in y and two times that in x. The player then tries another way for up to 5 passes. The way that is closed stays closed for the next pass. The edges of the ground let a player go along them. The posts, the sides and the net of a goal stop everybody.

**To have the ball.** A player who touches it below 5 above his feet has it. It then keeps 2 steps in front of him. A higher ball bounces off him with half of its speed, plus a push in the direction of his run.

**A kick.** The kickometer goes from its low end to 5 and back, a step every fourth pass, or every third pass with "all kicks". Its value when the button goes down gives one of four strengths: (value + 2) / 2. Each strength has a speed up, along an axis, and along a diagonal. Three tables: for a player who runs, for one who stands, and for the first touch. Below 0 the ball goes backwards.

**The flight.** Speeds are in 1/256 for a pass. Gravity takes 0x14 from the speed up in each pass. On the ground a bounce gives back half. After the first passes of a kick, the ground takes a quarter of the speed in each pass. The bar, the posts and the goalkeeper turn the ball back. A head at the ball's height gives it a push, and a jump 0x40 more.

**The goalkeeper.** He keeps between the ball and the goal, 1 for each pass. A table for each of his dive pictures says where his hands, body and feet are. The computer dives by a table of the place, height and time at which the ball will cross the line, and it waits 9, 5 or 1 passes, by its skill, before it can.

**The computer.** With the ball: it shoots when the place, the kickometer and the goalkeeper allow it, then passes to a spot of 32 by 16 with a player of its own and, at the highest skill, no other one near, then runs around who is in front of it. Without the ball: it goes to where the ball comes down, or cuts the way of the player who has it. Players 4 to 6 stay between him and their goal.

**Set pieces.** The ball is out at the side lines and at the goal lines. The team that did not touch it last has it. Its player walks to the place, waits until the picture stands still and 64 passes at most, and kicks with a speed from a table. A throw-in cannot go straight into a goal.

**The clock.** A minute is 80, 160 or 240 passes in which play goes on. Halves end at 45 and 90, extra time at 15 and 30. Extra time is only for friendly matches and the cup, when the scores are equal.

**The skill of the computer** in a match is the larger of the option and: 0 in a friendly match, 0, 1 and 2 in the quarter finals, semi finals and final of the cup, and by chance in the league.

**Random numbers.** 32 bits, times 5 with the carries of the shifts, plus 1 when the top is positive. The low 16 bits are the result. The seed moves while a menu waits.

## Texts

A text ends with 0xFF, and its number is its place after 0xC57B, from 0x7E on. Numbers 0x60 to 0x7D count from 0xF14E, and 0x08 to 0x1F from 0xC998. In a text, 0x20 to 0x5F is a character, other numbers from 8 on are another text, and 0 to 7 are: clear, new line, spaces to the end, small letters, tall letters, colour, place, colour scheme.

## Codes

The bits of the numbers, the lowest first, go into fives. Each five is changed by the one before it: the character is ((last + 7) and 31) xor the five. The last character makes the xor of all fives 0. The characters are 0 to 9 and A to Z without I, O and V. A cup has the 8 teams in 3 bits and the 14 scores in 8 bits: 29 characters. A league has the wins and draws of each team in 4 bits, then the round and the match: 15 characters.

## Sounds

On a 128K they come from the AY. `src/tunes/tunes.c` has the format. A number asks for a sound: bits 6 and 7 are the voice, and 3 is a tune for all three voices, which nothing can stop.

| Number | When |
|---|---|
| 0x00 to 0x07 | the crowd, louder near a goal |
| 0x40 to 0x42 | a shout |
| 0x44 | the referee's whistle |
| 0x80 | the ball on the ground, and a menu |
| 0x81 | the ball on a player |
| 0x82, 0x83, 0x85 | the net, a head or the bar, a post |
| 0x84 | a kick |
| 0xC0 | pause |
| 0xC1 | the start of a half |
| 0xC2 | a goal |
| 0xC3 | the whistle of a kick-off, and of the end |

## Faults of the original that the game keeps

- The goalkeeper who is off the screen is the computer's, also when the option says that a person has him.
- With "all kicks", a computer player looks at the kickometer as a number without a sign in some places, so it takes a kick backwards for a strong one.
