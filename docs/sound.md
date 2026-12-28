# Sound

The original has AY music that the interrupt plays, and beeper sounds that the main program and the interrupt make with port 0xFE. The code in `src/tune/` plays the music from the original's data in RAM and makes the effects with two more AYs.

An address here is one in the file's memory (`tools/map/orig.py`). The start-up copies 0xE6A8 to 0xF5BB to the 128K's bank 1 at 0xC350, and the original plays it there. The address in bank 1 is 0x2358 lower. All addresses inside the music's data are bank 1 addresses.

`tools/map/sound.py` decodes every tune and lists the parts.

## The music

| What | File's memory | Bank 1 |
|---|---|---|
| Tracks | 0xE6A8 to 0xF2D7 | 0xC350 to 0xCF7F |
| Play one frame | 0xF2D8 | 0xCF80 |
| Start tune A | 0xF4BF | 0xD167 |
| Variables | 0xF53A | 0xD1E2 |
| Table of tunes | 0xF546 | 0xD1EE |
| Unused | 0xED39, and 0xF59A to 0xF5BB | 0xC9E1, and 0xD242 to 0xD263 |

### The table

12 bytes for each tune, tune 1 first. For AY channels A, B and C in turn: the address where the track starts, and the address where it starts again. The two are the same in every tune.

### A track

There are no patterns. A track is one run of commands and notes, and each track has its own position and its own wait. The first byte says what follows:

| Byte | Then | Meaning |
|---|---|---|
| 1 | | End of a loop. Back to its start, until it has played the number of times. |
| 2 | times | Start of a loop. 0 is 256 times. Loops do not nest. |
| 3 | register, value, ..., 3 | Writes to the AY, up to a 3 in the place of a register. |
| 4 | | Turns "strike" on or off. It is off when a tune starts. |
| 0xFF | | End. The whole tune starts again, at the next frame. |
| other | high byte, frames | A note. The byte is the low byte of the tone's period. 0 frames is 256. |

With strike on, each note first writes the track's last envelope shape to register 13 again. That shape is the value for register 13 in the track's own type 3 command.

There is no table of notes and no table of envelopes. A note is a period for the AY of the 128K, at 1.7734 MHz. A volume is fixed or comes from the AY's own envelope.

Each frame plays the tracks in the order C, A, B. A track that waits does nothing. The first track that reaches its end starts all three again, and the tracks after it do not play in that frame. So the shortest track sets the length of a tune. The registers keep their values when a tune starts, and so does the shape of each track.

### Speed

The interrupt at 0x8DC4 plays one frame, 50 times a second. In tune 1 it leaves out every third frame. It plays all frames of tune 1 in either of these cases:

- HURRY UP has been shown (0x904D is not 0).
- 768 frames of the level have passed (0x8DB6) and 0xFECA, the number of enemies, is 7.

`sound_fast` is that choice.

### The tunes

A time is for one pass, at the speed of the game.

| Tune | Frames | Time | When | Until |
|---|---|---|---|---|
| 1 | 1536 | 46.1 s, fast 30.7 s | A level. Level 1 waits for the end of tune 7. | It goes round until another tune starts. |
| 2 | 192 | 3.8 s | A player has all the letters of EXTEND (0x94C2). In the scene after the last level, after tune 3. | One pass, then the caller goes on. |
| 3 | 82 | 1.6 s | After tune 2 in the scene of EXTEND (0x953C). The scene of the item at 0x890D. The scene after the last level (0x8E60). | One pass or more, by the caller. |
| 4 | 256 | 5.1 s | The item at 0x8859. The scene of the item at 0x890D, after tune 3. | The next tune. |
| 5 | 513 | 10.3 s | The title (0x8CDC). | It goes round until a game starts. |
| 6 | 649 | 13.0 s | Level 80. | It goes round until another tune starts. |
| 7 | 289 | 5.8 s | A game starts (0x97AB). | One pass, then tune 1. |

Every tune starts again at its end. A tune that plays once is one that the caller replaces: 0x8E05 waits for the end of the running tune and then starts tune A, and 0x8E0A starts tune A at once. Neither starts a tune that already runs. The number of the tune is in 0xFED4. The player's answer is in 0x8E06: 1 in the frame in which a tune ends, else 0.

Tune 0 turns all channels off. The pause at 0x8FE7 uses it, with interrupts off, and starts the tune again from its beginning after the pause.

## The effects

Bit 4 of port 0xFE is the speaker. A sound is a row of steps up and down. A single step is a click. Times are at 3.5469 MHz.

| Effect | When | How the original makes it | Pitch and time |
|---|---|---|---|
| Item | A player takes an item (0x8CB1, C = 0x28) | 40 steps with a shorter wait each time. The speaker ends low. | A sweep up from 670 Hz to over 10 kHz in 15.7 ms. An interrupt can make it longer. |
| Jump | A player is in the air (0x8FA5) | Two waves in each pass of the main loop. The pitch comes from the table at 0xB57D by the phase of the jump: 32 x (the distance of the entry from 16, + 1) + 40 clocks for a wave. Phase 0 and 0xFF have no sound. | Bursts of 5.0 to 7.8 kHz. A pass is about 1.9 ms while little happens, so the bursts are a buzz of about 530 Hz. The interrupt breaks it. |
| Blow | A player blows a bubble (0xACA5) | The interrupt writes a counter x 8, once in two frames, from 1 to the mask at IY+95: 7, or 3 with the item for fast bubbles. The speaker is bit 1 of the counter. | Clicks at frames 2, 6 and 10, or at frame 2. One more at the start when the speaker is high. It ends high. |
| Pop | Bubbles burst (0xB78B) | Low, the score is added, high. | A pulse of 1.1 ms. The speaker stays high. |
| HURRY UP | 0x9068 | High for 120 waits of 3.8 ms. Low for a moment at 96, 64 and 32 waits left, when the text changes colour. | A click at the start, and pulses of 0.1 ms at frames 5, 11 and 17. |
| Flash | Thunder and the flash of the screen (0xA0AE, 0xA0E0), and the level drawn again (0x8C28) | A border colour, with the speaker's bit 0. | One click, when the speaker is high. |

The start-up and the pause also write to the port. They set the border, and leave the speaker low.

## The effects on the Next

The music is on the first AY. The second AY has the speaker and the item, and the third has the jump. Neither stops the other or the music.

An AY channel with its tone and its noise off gives a steady level, set by its volume. Channel A of the second AY is the speaker: volume 15 is high and 0 is low. Blow and flash are the same steps as in the original. Pop and HURRY UP use the envelope that rises and stays high, which gives the low pulse and leaves the speaker high.

The item is a tone of 775 Hz for one frame and one of 1439 Hz that fades in 10 ms. The original's sweep is shorter than a frame, so these are the mean pitches of its two halves.

The jump is a tone with the pitch of the wave, and an envelope that falls again every 1.9 ms. Each player has a channel. The buzz has no breaks, because the Next's interrupt does not hold it up.

A tone on the Next is 1.3% lower than on a 128K, because its AYs run at 1.75 MHz.
