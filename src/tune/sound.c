/* The sound's two entries. */
#include "tune/tune.h"
#include "tune/chip.h"

static uint8_t quiet;           /* the effects have stopped for TUNE_NONE */

void sound_init(void)
{
    uint8_t i;

#ifndef HOST
    /* Three chips, each with its channels in stereo as the player set them, but
     * the two for the effects in mono: a beeper is in the middle. */
    ZXN_WRITE_REG(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | RP3_ENABLE_TURBOSOUND);
    ZXN_WRITE_REG(REG_PERIPHERAL_4, (ZXN_READ_REG(REG_PERIPHERAL_4) & 0x1F) | 0xC0);
#endif
    sound_tune = TUNE_NONE;
    sound_playing = 0;
    sound_fast = 0;
    sound_jump = 0;
    sound_jump2 = 0;
    effects_init();
    quiet = 1;
    chip_select(CHIP_MUSIC);
    for (i = 0; i != 13; ++i)
        ay(i, i == 7 ? MIX_ALL_OFF : 0);
    music_init();
}

void sound_frame(void)
{
    if (sound_tune == TUNE_NONE) {
        if (!quiet) {
            effects_stop();
            quiet = 1;
        }
    } else {
        quiet = 0;
        effects_frame();
    }
    chip_select(CHIP_MUSIC);
    music_frame();
}
