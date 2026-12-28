# The map of the original

`Bubble Bobble.dsk`, the +3 version by Software Creations. This page has the places, the formats and the rules. `tools/map/map.json` has each item with its place in the file, and `tools/map/check.py` decodes all of them. The music and the sounds are in [sound.md](sound.md).

Addresses are those of the running game. "Cell" is a character cell of 8x8 pixels. Coordinates are pixels from the top left of the Spectrum screen, and a thing's place is its top left corner.

## The file

| Tracks | What |
|---|---|
| 1 to 3 | the directory and four +3DOS files: a BASIC loader, a second one that starts it, the loading screen, and the loader in machine code |
| 31 to 39 | the game: 80 sectors of 512 bytes, read in order to 0x6000. The sectors have the "deleted" mark, which the loader checks |

A track has 9 sectors of 512 bytes. The loading screen is in one +3DOS file with a header of 128 bytes. The game starts at 0xF5BC. Nothing is packed or scrambled. `tools/map/orig.py` gives the memory with the offset of each byte.

## What the start-up moves

| From | To | What |
|---|---|---|
| 0xE000, 0x6A8 bytes | 0x5B00 | a large picture, Zen-chan to the right, the items, the wall patterns |
| 0xE6A8, 0xF14 bytes | 0xC350 in bank 1 | the music and its player |

The memory from 0xE000 is then a copy of the background: pixels at 0xE000 to 0xF7FF, and at 0xF800 one byte for each cell. In a cell byte, bit 5 is a wall, bits 0 to 4 are the number of the bubble that is there, and bits 6 and 7 are the direction of the air.

Addresses in this page are those of the file's memory, before the move.

## Pictures

All are one bit for each pixel, top row first. "Masked" is an AND byte before each OR byte.

| Address | Size | What |
|---|---|---|
| 0xE000 | 32x32, plain | a diamond: the prize of item 3 |
| 0xE080 | 16x16, masked | Zen-chan to the right |
| 0xE200 | 16x16, plain, 32 bytes each | the items. 0 to 9 are the special ones, by the table at 0x8639, and 10 + kind the food. 22 and 23 have no use |
| 0xE500 | 16x16, plain, 32 bytes each | the shots: stone (2), fire to the left (2) and to the right (2), bottle (4), beam (2) |
| 0xE680 | 8x8, plain, 8 bytes each | five wall patterns |
| 0xA37D | 16x16, plain | the lightning |
| 0xA39D, 0xA3A5 | 8x8, plain | two pictures of the fire on the floor |
| 0xB624 | 8x8, plain | the drop of fire |
| 0x8584 | 8x8, plain | the row under a screen that rolls up |
| 0x85A1, 0x85B1 | 8x8 and a mask | a life, and an empty place for a life |
| 0xC080 | 32x32, plain | a fruit: the prize of items 4 and 5 |
| 0xFE02 | 32x32, plain | the boss |
| 0xC700, 0xD340, 0xD360 | 16x16, plain | a dead monster that flies |
| 0xC6C0, 0xD300 | 16x16, masked | a player that dies |
| 0xFF50 | 16x16, masked | the skull |
| 0xC780, 0xC900 | 24x16 | bubbles, at 8 places of a pixel each. Their rows go to the right and to the left in turn |

| Monster | To the right | To the left |
|---|---|---|
| 0 Zen-chan | 0xE080 | 0xC100 |
| 1 Mighta | 0xD040 | 0xD1A0 |
| 2 Monsta | 0xCD80 | 0xCEE0 |
| 3 Pulpul | 0xC260 | the same |
| 4 Banebou | 0xC3C0 | 0xC520 |
| 5 Drunk | 0xCAC0 | 0xCC20 |
| 6 Hidegons | 0xD500 | 0xD660 |
| 7 Invader | 0xC680, one copy only | the same |
| Player: stands, breathes, mouth open | 0xD7C0, 0xDA80, 0xDD40 | 0x160 after each |

A monster or a player has four copies of each picture. The first is 16x16 and masked, 64 bytes. The other three are 24x16 and masked, 96 bytes each, the same picture 2, 4 and 6 pixels to the right. One picture with its copies has 352 bytes, and the one that looks to the left is 352 bytes after the one that looks to the right.

## The game's levels

Rounds 1 to 80, and round 81 for the bonus round.

- **Walls**: from 0x61A8, one after the other. A bit is a cell, set for a wall, high bit first, 22 rows from screen row 2. A symmetrical round has columns 2 to 15, 14 bits in a row, 39 bytes in all, and columns 16 to 29 are the mirror of them. Another round has 28 bits in a row, 77 bytes. The rows are not aligned to bytes. The bits at 0x8543 say which: bit 7 - (n and 7) of byte n / 8 for round n + 1, set for symmetrical.
- **The frame**: columns 0, 1, 30 and 31 are wall. Rows 0 and 1 are the scores. Openings in row 2 and row 23 come from the walls' bits.
- **Patterns and colours**: the five wall patterns take turns, one for each round played. The 15 colours at 0x858C do the same. Bits 0 to 6 are the attribute. With bit 7, the pattern's bits are drawn twice as wide and high, 16x16 pixels for a tile. Each wall throws a shadow to the right and below, a half-tone pattern of 4 pixels.
- **The air**: from 0x79AF, one record a round, after one that no round uses. A record starts with a byte. When its high four bits are all set, the second byte is the number of another round with the same air. Else the low four bits are n: the record's size is entry n of 0x7C23, and the 2-bit values follow the first byte. The high four bits choose the openings. At the offset in entry 16 + n are n + 1 rectangles of 2 bytes: byte 1 has the column in bits 0 to 3 and the width in bits 4 to 7; byte 2 has the low 3 bits of the row in bits 0 to 2 and the height in bits 3 to 7. Each rectangle takes two 2-bit values, high bits first: bits 3 and 4 of its row, then its direction.
  First all of columns 0 to 15 go up, rows 0 to 2 go down, and columns 0 and 1 go right in rows 2 to 22. Then the rectangles go over that. Columns 16 to 31 are the mirror, with left and right exchanged. The openings are 4 cells wide at columns 9 and 19: rows 0 to 2, then row 23. The byte at 0x7E1A + the choice has their four directions. A 1 leaves the cells as they are.
- **Directions**: 0 up, 1 right, 2 down, 3 left.
- **Monsters**: at 0x7491 + 16 x round. Seven pairs: x in bits 3 to 7 with the type in bits 0 to 2, then the y in bits 3 to 7 with the direction in bit 0. A pair with x = 0 ends the list. Byte 14, bits 0 to 2, chooses the start delays, a row of 8 at 0x7461. Byte 15 is how long a bubble holds a monster.
- **What a round is about**: 0x7E4B has four lists of rounds, each with a 0 at its end. In the first, special bubbles have water. In the second lightning, in the third fire. In the fourth letters. A round in no list has no special bubbles.
- **Places of the special items**: byte n at 0xFF90 for round n + 1. x1 = bits 1 to 7 shifted to bits 4 to 6. x2 = 0xF0 - x1. Both have y = bits 0 to 3 as bits 3 to 6, plus 0x80 when the round is in the list at 0x860F and is not its last. In an odd round x1 and x2 change places.

## Time

An interrupt comes 50 times a second and does all the movement:

- on odd ticks the players and the monsters, 25 times a second,
- on even ticks the bubbles, 25 times a second,
- the music on every tick.

The program itself goes round a loop, as often as the interrupts leave time, from a quarter of a time to five times for each tick. The loop has the collisions, the items and the effects. What must keep time there looks at the clock and runs once a tick. The new game goes round it once a tick.

The clock at 0x8DBD counts ticks from the start of a round, or from a life lost, and the one at 0x8DB6 from the start of the round only.

Scenes, in ticks: the roll 43, "hurry up" 34, all letters 427, "PERFECT !" 30, the umbrella's flash 25, the bonus until its first tune ends. The clocks go on in these.

## Random numbers

0xFE85: H and L are the seed, 0x002A at the start and at 0xFE86. A = H, rotate left, XOR L, add 0xFE, this is the new H. Rotate it right, XOR L, this is the new L and the result.

Other places take the refresh register: the bump of bubbles, the letter bubbles, the monsters that turn for no reason, items, and the water's first side.

## Records

A thing has 10 bytes. The players are at 0xFD80 and 0xFD8A, the monsters at 0xFD94 and on (7), the lightning at 0xFDEE and 0xFDF8, the bubbles at 0xFED8 (12), the monsters' shots at 0x5B00 and 0x5B0A, the skull at 0x9250.

| Byte | What |
|---|---|
| 0, 1 | the picture |
| 2, 3 | old y and x, to rub it out. For a bubble that floats: the cell where its number is |
| 4 | a timer or the animation |
| 5, 6 | x and y |
| 7 | flags |
| 8, 9 | the state and the phase of a jump. For a bubble, the monster in it and what it holds |

Flags of a player or a monster: bit 0 looks right, bit 1 goes down (types 2, 3 and 7), or a shot is in the air (the others), bit 2 fast: its rules run twice, or for a player that has lost a life see byte 90, bit 3 dead and flying, bit 4 goes for player 2 or, when dead, falls, bits 5 and 6 are the drawing's, bit 7 is there.

A player has more, 90 bytes after its record: 90 flags, 91 speed, 92 lives, 93, 94 how far a bubble flies, 95 how fast bubbles follow, 96 the breath, 97 the last special item, 98 items taken, 99 letters. The flags at 90: bit 0 player 2, bit 1 its bubble still flies, bit 2 dies, bit 3 cannot be hit, bit 4 the water carries it, bit 5 breathes lightning, bit 6 its bubbles have lightning, bit 7 has lost a life in this game, or came in late.

## A round starts

1. The round's number goes up by one. After the bonus round it is the one after the last normal round.
2. After rounds 20, 40 and 60, that is when the number of the next round but one is 21, 41 or 61, both players get a life. When the first of the two players that is in the game has never lost a life, the bonus round comes in the place of the round.
3. The screen rolls up to the new round, 8 pixels at a time, but not for round 1.
4. The players stand at (0x18, 0xA8) looking right and (0xD8, 0xA8) looking left. Speed: fast stays from the round before when byte 91 is odd.
5. "ROUND n READY !" stands over the round for 50 ticks, and the main loop does not run in that time.
6. Monsters come down from the top row to their y, 2 pixels on each of their ticks. 0x58 ticks later (0x14 in round 1) the play starts. The tune starts then: 1, or 6 for the boss, and in round 1 the one before it plays to its end.

Monsters that are higher in the list than the third go for player 2 when both play. With one player, all go for that one.

## Players

A tick: x and y stay in 0x10 to 0xE0. y from 0xC8 to 0xDB becomes 0, and above that 0xC0.

- **Controls**: left, right, jump, bubble. Left wins against right when both are down in the reading order: left sets bit 3 and looks left, else right sets bit 2.
- **Walk**: 2 pixels. At a place with x and 7 < 2 on the way left, or a new cell on the way right, the cells beside the feet row (y + 15) and the row above stop it. While it goes up in a jump, at a y that is not a multiple of 8, there is no stop. When it goes up at a multiple of 8, a wall at the feet row with a free cell above lets it go in.
- **Jump**: when bubbles do not matter, only from the ground, and only when the key was up on the tick before. Phases 1 to 32 each add an entry of 0xB57D to y: -4 at the start, +4 at the end. From phase 16 on it can land. In a jump the direction of the start stays, but it can look the other way, and a turn changes the fall to a straight one.
- **Fall**: 2 pixels a tick, and sideways only on every fourth tick. y above 0xBF becomes 2 or 0: the hole in the floor leads to the top.
- **Land**: a wall under the two or three cells at y + 16, when none is in the row above it.
- **A bubble under the feet**: with the jump key down, the player jumps on from it. With the key up, the bubble bursts and it falls on.
- **Breath**: the key starts it when byte 96 is 0. Byte 96 then counts up and wraps with the mask in byte 95: 7, or 3 with item 0. The mouth is open in the middle of the count. A bubble starts at count 1, or 2 while the player is fast.
- **Hit**: by a monster that is not dead, when x and y are each less than 14 + 15 apart: mx < x + 14, mx + 15 >= x + 2, the same for y. Then the player dies for 0x50 ticks and starts again at its place, cannot be hit for 0x50 ticks, and the round's clock starts again. With no life left it is out.
- **Join**: the other player starts with its key, 1 or 2, at any time, with 3 lives and no points, when it was not in the game. There is one credit less each time. A game has 6, and the start takes one.

## Bubbles

12 for both players and the round. When all are used, the oldest of those that float bursts.

- **Blown**: 8 pixels a tick, for byte 94 ticks: 8, or 16 with item 1. A wall stops it. A bubble that starts in a wall bursts. It takes the first monster it meets, when x and y are near as for a hit. In its first two ticks it can catch and does not stop.
- **Float**: 1 pixel a tick with the air of the cell at its place. y 0 becomes 0xB7 and y above 0xBF becomes 1.
- **Its number** is in the cell below and right of its place. **Many in one place**: when the cell or the one below and right of it has another bubble, it goes from its old place by one pixel in a random direction that is not the air's.
- **Life**: a counter starts at 20 and goes up on every other turn of the bubbles. Every bubble that floats changes the turn. At 128 it bursts. With a monster it starts at the negative of the round's value, and at 0 the monster is free, and fast.
- **Burst by a player**: py - 16 < by <= py + 8, and px - 16 < bx <= px + 13 when it looks right, or px - 11 < bx <= px + 15 when it looks left. In the 2 or 5 pixels in front of it the player pushes the bubble 2 pixels when its key is down. With no key, air that goes sideways takes the player along on every other tick of the bubbles.
- **Chain**: a burst also bursts the bubbles with numbers in the 4x4 cells around it, on the next tick.
- **Points**: 10, a monster 1000, a special bubble 100. A bubble that bursts by itself gives none.

A monster that bursts with its bubble flies: up or down in arcs of random steps of 8 to 32 pixels sideways, back from the sides, for 8 to 15 steps up, then 8 to 15 down the screen again, then it falls 2 pixels a tick. On ground with two free rows above it becomes food. The kinds of food take turns, eight of them.

### Special bubbles

In a round of water, lightning or fire, one comes every 256 ticks when fewer than 4 are there. In a round with letters, when there is none. They come from four places in turn: (0x50, 1), (0xA0, 1), (0x50, 0xBF), (0xA0, 0xBF), when that cell is open.

| Byte 9 | What | What it does |
|---|---|---|
| 2 | water | 8 cells of water run down from it, a cell a tick on every other tick, and sideways on the ground, back at a wall. It takes players along and kills monsters. One at a time |
| 3 | lightning | goes across the screen, away from where the player looks, 8 pixels every 2 ticks. It kills what is less than 16 pixels away, 1000 points |
| 4 | fire | a drop falls, and spreads up to 4 cells to each side on the ground. It burns for about 200 ticks and kills monsters |
| 5 to 12 | a letter | the letter goes to the player's list. All six: a life, and the next round |

## Monsters

Speed: 2 pixels a tick to the side, or a half or double of it as below. "Fast" runs the rules twice.

| Type | Name | Rules | Shot |
|---|---|---|---|
| 0 | Zen-chan | walks | |
| 1 | Mighta | walks, and stands while its shot flies | a stone, 4 pixels every 2 ticks, ends at a wall |
| 2 | Monsta | flies in diagonals, 2 pixels, back from walls | |
| 3 | Pulpul | the same, 2 pixels to the side and 1 up or down | |
| 4 | Banebou | hops: always in a jump of 32 ticks | |
| 5 | Drunk | walks as type 1 | a bottle that turns, 8 pixels every 2 ticks, and comes back from a wall |
| 6 | Hidegons | walks, turns sometimes for no reason, never jumps over a gap | a ball of fire, 8 pixels every 2 ticks, it ends at a wall |
| 7 | Invader | walks twice as fast, never jumps to the player | a beam that falls 8 pixels every 2 ticks |

The exact numbers of the code are in the comments of `src/rules/monster.c`.

- **Walk**: until a wall turns it. At the edge of the ground it jumps over the gap (phase 0x81) when the player is not below, else it falls. After some ticks on the ground, 0x16 or 0x2C when it is fast, it looks for a floor above, two to five rows higher, and jumps there when the player is higher. It stops for 12 ticks before, and turns its head twice.
- **Angry**: when one monster is left, or after "HURRY UP !", all are fast.
- **Hurry up**: the clock passes 1500 ticks, 1000 from round 72 on, 350 in round 56, and 30000 in round 72. 500 ticks later the skull comes. It moves towards the players, along one axis at a time, 8 pixels a step. It goes when a player loses a life or when the round ends.
- **Shots**: two at a time. On every other tick each free shot looks at one random monster. All but type 7 need the player in the same row of cells.

## Items

A list of 32 pairs at 0x9603: x with the kind in bits 0 to 3, y with an age in bits 0 to 2. The first is the special item, the others food. All ages go up at every 256th tick, and an item goes at age 4.

A player takes an item when the places are less than 15 pixels apart. In this test x has bit 3 of the kind, so the kinds 8 and up are 8 pixels to the right of their picture.

- After 512 ticks a food comes to place 2. Its kind is 12 less the time of the round before, in units of 256 ticks, and 0 at least.
- After 1024 ticks the special item comes to place 1. Its kind: 13 with the boss, 12 in the bonus round. In the first 15 rounds of the list at 0x8A62: 3, 3, 4 or 5. In other rounds: 0 to 15 at random, and 0 in place of 13, 3, 4, 5 and of 6 after its first time. 7 becomes 14 in a round with water.

Points are at 0x8649, 2 bytes for a kind, for both.

| Special | What it does |
|---|---|
| 0 | bubbles follow twice as fast |
| 1 | bubbles fly twice as far |
| 2 | both |
| 3 | after the round a diamond falls. It gives 56000 points: the original takes a byte of its code in the place of one of the table at 0xA9EA |
| 4, 5 | the same with a fruit, 20000 points |
| 6 | an umbrella: 3, 3, 5 or 7 rounds on |
| 7 | the flood: water comes up from the ground and kills the monsters. Bubbles all burst. No "hurry up". Food is of kind 9 |
| 8 | an earthquake. In its last ticks it kills the monsters |
| 9 | the player breathes lightning |
| 10 | the heart: monsters stand still, and a player kills them by touch, 10000 points each. It has tune 4 |
| 11 | the clock: monsters stand still for 510 ticks |
| 12 | the bonus: 31 diamonds or so on the grounds. In the bonus round for 2048 ticks. With all taken: 100000 for the player with more, 50000 for the other, 100000 for both when equal |
| 13 | bubbles of both players have lightning |
| 14 | the player is fast |
| 15 | nothing |

## The boss

Round 80. A picture of 32x32 that moves one cell on both axes every 32 ticks, and turns at columns 2 and 26 and rows 3 and 19. A touch kills. Lightning hits it. Lightning that hits stays where it is and hits again. After 42 hits: "WELL DONE !", 1000000 points for the player of the last hit, the bonus round, and then a round from 31 to 62 at random. The special item 13 comes again and again.

## The end

When no player is in the game: "GAME OVER" with tune 5 for 76 ticks, 256 when the keys ended it, and the title. CAPS SHIFT with SPACE ends a game. SYMBOL SHIFT pauses it, with no music and a green border, until CAPS SHIFT.

## Screens

- **Controls**: first for player 1, then for player 2: keyboard, Sinclair, Kempston, cursor. Player 2 cannot take the same joystick. The keyboard asks for left, right, fire, jump and then for "ALL OK", with Y.
- **Title**: the name, the makers, the question for the number of players in changing colours, and stars: 1024 pixels at random places, and cells that change their colour.
- **Scores**: 8 digits and a 0. The high score starts at 200000 and changes when a player passes it.

## Faults that the new game keeps

- The skull does not hurt anybody.
- A bubble that air takes to the right or down stands still when a player pushes it.
- The x of items of kinds 8 and up.
- A monster that waits at the start of a round makes those after it move by the rules of its neighbour in the list.
- When the air pulls a player along, the original puts a wrong byte in the place of the keys. The player then walks to both sides for the next bubble, and cannot jump.
- The part for player 2 looks for a bubble with values that the part for player 1 has changed.
- What is above or below the screen comes from other data: walls above row 3 from the walls of the last rounds, colours below row 23 from pictures, and the numbers of bubbles above row 0 from the picture of the floor.
- In the hole at the bottom, the place where a shot started can kill a monster.

## Faults that it does not have

- For the first 8 seconds after the program starts, a counter runs through the code that looks for a touch of the boss or a prize.
- When player 1 stands in fire, the original looks for player 2's cell in the ROM.
- When the flood or the earthquake bursts the bubbles, the original looks for the neighbours of each one in the ROM, so the points can go to the other player.
- The original gets slower when its interrupt takes longer than a frame.
