/* The effects: the original's beeper sounds, made with two AYs.
 *
 * An AY channel with its tone and its noise off gives a steady level, the
 * volume. That is what the speaker's bit does, so channel A of CHIP_BEEPER is
 * the speaker, and the clicks are the same steps up and down. */
#include "tune/tune.h"
#include "tune/chip.h"
#include "game/pages.h"

#define JUMP_TABLE    0xB57D    /* the steps of a jump, by its phase */
#define JUMP_PHASES   64
#define PAGE_JUMP     (PAGE_ORIG + 2)

#define SHAPE_FALL    0x00      /* down, then low */
#define SHAPE_RISE    0x0D      /* from low up, then high */
#define SHAPE_FALLS   0x08      /* down, again and again */

/* An envelope of period 1 lasts 256 clocks of the AY, 0.144 ms. */
#define POP_TIME      8         /* 1.1 ms */
#define CLICK_TIME    1
#define ITEM_TIME     69        /* 10 ms */
#define JUMP_TIME     13        /* a burst each 1.9 ms */

#define ITEM_TONE_1   143       /* the first half of the sweep */
#define ITEM_TONE_2   77        /* the second half */

#define HURRY_FRAMES  18

static uint8_t speaker;         /* the volume register of the speaker's channel */
static uint8_t item;            /* frames that are left of the item's sound */
static uint8_t hurry;
static uint8_t blow_step[2], blow_last[2], blow_odd[2];
static uint8_t jump_now[2];
static uint8_t jump_tone[JUMP_PHASES];

static void level(uint8_t v)
{
    if (v != speaker) {
        speaker = v;
        ay(8, v);
    }
}

/* Runs the envelope once. The item's tone uses it too, and gives way. */
static void envelope(uint8_t time, uint8_t shape)
{
    ay(11, time);
    ay(13, shape);
}

/* The speaker goes low, and up again after a time. */
static void click(uint8_t time)
{
    if (item == 2) {
        item = 0;
        ay(9, 0);
    }
    envelope(time, SHAPE_RISE);
    level(BY_ENVELOPE);
}

void effects_stop(void)
{
    uint8_t i;

    item = 0;
    hurry = 0;
    blow_step[0] = 0;
    blow_step[1] = 0;
    jump_now[0] = 0;
    jump_now[1] = 0;
    for (i = 0; i != FX_COUNT; ++i)
        sound_asked[i] = 0;
    chip_select(CHIP_BEEPER);
    speaker = 0;
    ay(8, 0);
    ay(9, 0);
    chip_select(CHIP_JUMP);
    ay(8, 0);
    ay(9, 0);
}

void effects_init(void)
{
    const uint8_t *steps;
    int8_t d;
    uint8_t i;

#ifdef HOST
    steps = ORIGINAL(JUMP_TABLE);
#else
    steps = ORIGINAL(JUMP_TABLE | 0xE000);
    ZXN_WRITE_REG(REG_MMU7, PAGE_JUMP);
#endif
    for (i = 0; i != JUMP_PHASES; ++i) {
        d = (int8_t)(steps[i] - 16);
        if (d < 0)
            d = -d;
        jump_tone[i] = d + 2;
    }
#ifndef HOST
    ZXN_WRITE_REG(REG_MMU7, PAGE_ORIG_E);
#endif

    effects_stop();
    chip_select(CHIP_BEEPER);
    ay(7, MIX_ALL_OFF & ~MIX_TONE_B);
    ay(12, 0);
    chip_select(CHIP_JUMP);
    ay(7, MIX_ALL_OFF & ~(MIX_TONE_A | MIX_TONE_B));
    ay(1, 0);
    ay(3, 0);
    ay(11, JUMP_TIME);
    ay(12, 0);
    ay(13, SHAPE_FALLS);
}

static uint8_t asked(uint8_t n)
{
    if (!sound_asked[n])
        return 0;
    sound_asked[n] = 0;
    return 1;
}

static void item_frame(void)
{
    if (asked(FX_ITEM)) {
        item = 3;
        level(0);
        ay(2, ITEM_TONE_1);
        ay(3, 0);
        ay(9, 15);
    } else if (item) {
        --item;
        if (item == 2) {
            ay(2, ITEM_TONE_2);
            envelope(ITEM_TIME, SHAPE_FALL);
            ay(9, BY_ENVELOPE);
            level(0);
        } else if (item == 1) {
            item = 0;
            ay(9, 0);
        }
    }
}

/* Each player's bubble has a counter that steps in every second frame. Its bit 1
 * is the speaker. */
static void blow_start(uint8_t last)
{
    uint8_t i = blow_step[0] ? 1 : 0;

    blow_step[i] = 1;
    blow_last[i] = last;
    blow_odd[i] = 0;
}

static void blow_frame(void)
{
    uint8_t i, s;

    if (asked(FX_BLOW))
        blow_start(7);
    if (asked(FX_BLOW_FAST))
        blow_start(3);
    for (i = 0; i != 2; ++i) {
        s = blow_step[i];
        if (!s)
            continue;
        blow_odd[i] ^= 1;
        if (!blow_odd[i])
            continue;
        level(s & 2 ? 15 : 0);
        blow_step[i] = s == blow_last[i] ? 0 : s + 1;
    }
}

static void hurry_frame(void)
{
    if (asked(FX_HURRY)) {
        hurry = HURRY_FRAMES;
        level(15);
    }
    if (hurry) {
        --hurry;
        if (hurry == 12 || hurry == 6 || !hurry)
            click(CLICK_TIME);
    }
}

static void jump_frame(uint8_t player, uint8_t phase)
{
    if (phase == jump_now[player])
        return;
    jump_now[player] = phase;
    /* Phase 0 of the original, 1 here, has no tone. */
    if (phase < 2 || phase > JUMP_PHASES) {
        ay(8 + player, 0);
    } else {
        ay(player + player, jump_tone[phase - 1]);
        ay(8 + player, BY_ENVELOPE);
    }
}

void effects_frame(void)
{
    chip_select(CHIP_BEEPER);
    item_frame();
    if (asked(FX_THUNDER))
        level(0);
    blow_frame();
    hurry_frame();
    if (asked(FX_POP))
        click(POP_TIME);

    chip_select(CHIP_JUMP);
    jump_frame(0, sound_jump);
    jump_frame(1, sound_jump2);
}
