/* The sound: the music and the effects. docs/sound.md has the formats.
 *
 * The code is in page PAGE_TUNE and runs at 0xC000. The requests below are in
 * main memory, so that the code of any bank can make them. */
#ifndef TUNE_H
#define TUNE_H

#include <stdint.h>

/* Silence, and the three AYs ready. PAGE_TUNE in slot 6, PAGE_ORIG_E in slot 7,
 * interrupts off. The original's memory must be loaded. */
void sound_init(void);

/* One fiftieth of a second of sound. The interrupt handler calls it with
 * PAGE_TUNE in slot 6, PAGE_ORIG_E in slot 7 and interrupts off. */
void sound_frame(void);

#define TUNE_NONE    0          /* silence: the pause; effects stop too */
#define TUNE_LEVEL   1
#define TUNE_EXTEND  2
#define TUNE_SCENE   3
#define TUNE_ITEM    4
#define TUNE_TITLE   5
#define TUNE_BOSS    6
#define TUNE_START   7

/* The tune wanted. Another number starts that tune from its beginning at the
 * next frame; the same number changes nothing. Every tune starts again at its
 * end. */
extern volatile uint8_t sound_tune;

/* 1 when a tune starts, 0 when it reaches its end. To wait for an end, set it to
 * 1 after sound_tune, and wait for 0. That also works for the next end of a tune
 * that goes on. */
extern volatile uint8_t sound_playing;

/* TUNE_LEVEL plays two frames of every three. 1 plays every frame. */
extern volatile uint8_t sound_fast;

/* The tone while a player is in the air: the original's phase of the jump + 1, or
 * 0 for none. The tone goes on until the variable changes. One for each player. */
extern volatile uint8_t sound_jump, sound_jump2;

#define FX_ITEM       0         /* a player takes an item */
#define FX_POP        1         /* bubbles burst */
#define FX_BLOW       2         /* a player blows a bubble */
#define FX_BLOW_FAST  3         /* the same, with the item for fast bubbles */
#define FX_THUNDER    4         /* the screen flashes, or is drawn again */
#define FX_HURRY      5         /* HURRY UP */
#define FX_COUNT      6

/* Asks for an effect. It starts at the next frame. */
void sound_fx(uint8_t n);

/* The effects asked for: sound_frame clears each one as it starts it. */
extern volatile uint8_t sound_asked[FX_COUNT];

#endif
