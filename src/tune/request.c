/* What the game asks of the sound. In main memory: every bank reaches it. */
#include "tune/tune.h"

volatile uint8_t sound_tune, sound_playing, sound_fast, sound_jump, sound_jump2;
volatile uint8_t sound_asked[FX_COUNT];

void sound_fx(uint8_t n)
{
    sound_asked[n] = 1;
}
