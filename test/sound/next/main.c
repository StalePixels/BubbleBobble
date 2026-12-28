/* The sound code on the Next, without the game. MAME's Lua script puts the
 * original's memory in place while `loaded` is WAITS, and logs the AY writes and the time from
 * BEGIN to DONE. */
#include <arch/zxn.h>
#include <intrinsic.h>
#include <stdint.h>
#include "tune/tune.h"
#include "game/pages.h"

/* Marks for the script, on the port of the border. The ROM never writes them. */
#define mark   IO_FE
#define BEGIN  0x41
#define DONE   0x42
#define CASE   0x43                /* a case starts */
#define END    0x45

#define WAITS  0x5A
volatile uint8_t loaded;           /* WAITS until the script has put the memory in place */

struct part {
    uint8_t tune;               /* 0 = the end of a case */
    uint16_t frames;
};

#include "parts.h"              /* the cases of run.py */

static void frames(const char *name, uint8_t n)
{
    (void)name;
    while (n--) {
        mark = BEGIN;
        sound_frame();
        mark = DONE;
    }
}

#include "../effects.h"

void main(void)
{
    const struct part *p = parts;
    uint8_t i;
    uint16_t n;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 3);        /* 28 MHz */
    ZXN_NEXTREG(REG_MMU6, PAGE_TUNE);
    ZXN_NEXTREG(REG_MMU7, PAGE_ORIG_E);
    loaded = WAITS;
    while (loaded == WAITS)
        ;
    for (i = 0; i != CASES; ++i) {
        sound_init();
        mark = CASE;
        sound_fast = fast[i];
        for (; p->tune; ++p) {
            sound_tune = p->tune;
            for (n = p->frames; n; --n) {
                sound_playing = 1;
                frames("", 1);
            }
        }
        ++p;
    }
    sound_init();
    mark = CASE;
    effects();
    mark = END;
    for (;;)
        ;
}
