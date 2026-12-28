/* Plays the original's tunes, from its own data. */
#include "tune/tune.h"
#include "tune/chip.h"

#define TABLE   0xF546          /* 12 bytes for each tune */
#define MOVED   0x2358          /* the table's addresses are those of the 128K's bank 1 */

/* What a byte of a track means; any other is the low byte of a note's period. */
#define LOOP_END   1
#define LOOP       2
#define REGISTERS  3
#define ENVELOPE   4
#define END        0xFF

struct track {
    const uint8_t *at;          /* what comes next */
    const uint8_t *back;        /* the start of the loop */
    uint8_t wait;               /* frames to the next note */
    uint8_t times;              /* how often the loop still plays */
    uint8_t shape;              /* the last envelope shape that the track set */
    uint8_t strike;             /* each note starts the envelope again */
};

/* The tracks in the order in which they play: C, A, B. That order says which
 * value stays in a register that two tracks set. */
static struct track tracks[3];
static const uint8_t tone_reg[3] = {4, 0, 2};
static const uint8_t table_at[3] = {8, 0, 4};
static uint8_t current;         /* the tune that plays, 0 = none */
static uint8_t slow;            /* frames until one without music */

void music_init(void)
{
    uint8_t i;

    for (i = 0; i != 3; ++i) {
        tracks[i].times = 0;
        tracks[i].shape = 0;
    }
    current = 0;
    slow = 2;
}

static void begin(void)
{
    const uint8_t *entry;
    struct track *t = tracks;
    uint8_t i;

    for (i = 0; i != 3; ++i, ++t) {
        entry = ORIGINAL(TABLE - 12 + current * 12 + table_at[i]);
        t->at = ORIGINAL((entry[0] | (uint16_t)entry[1] << 8) + MOVED);
        t->wait = 1;
        t->strike = 0;
    }
}

/* Reads a track up to its next note. Returns 0 at the end of the tune. */
static uint8_t advance(struct track *t, uint8_t reg)
{
    const uint8_t *p = t->at;
    uint8_t b;

    for (;;) {
        b = *p++;
        if (b > ENVELOPE)
            break;
        if (b == LOOP) {
            t->times = *p++;
            t->back = p;
        } else if (b == LOOP_END) {
            if (t->times != 1) {
                --t->times;
                p = t->back;
            }
        } else if (b == REGISTERS) {
            while ((b = *p++) != REGISTERS) {
                if (b == 13)
                    t->shape = *p;
                ay(b, *p);
                ++p;
            }
        } else {
            t->strike ^= 1;
        }
    }
    if (b == END)
        return 0;
    if (t->strike)
        ay(13, t->shape);
    ay(reg, b);
    b = *p++;
    ay(reg + 1, b);
    t->wait = *p++;
    t->at = p;
    return 1;
}

void music_frame(void)
{
    struct track *t;
    uint8_t i;

    i = sound_tune;
    if (i != current) {
        current = i;
        if (!i) {
            ay(7, MIX_ALL_OFF);
        } else {
            begin();
            sound_playing = 1;
        }
    }
    if (!current)
        return;
    if (current == TUNE_LEVEL && !sound_fast && !--slow) {
        slow = 3;
        return;
    }
    t = tracks;
    for (i = 0; i != 3; ++i, ++t) {
        if (--t->wait)
            continue;
        if (!advance(t, tone_reg[i])) {
            begin();
            sound_playing = 0;
            return;
        }
    }
}
