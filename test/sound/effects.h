/* What the test asks of the effects. The file that includes it has frames(),
 * which plays n frames with a name for each. */
static void frames(const char *name, uint8_t n);

static void effects(void)
{
    static const char *const names[FX_COUNT] = {"item", "pop", "blow", "blow-fast", "thunder", "hurry"};
    static char name[] = "jump00";
    uint8_t i;

    sound_tune = TUNE_TITLE;
    for (i = 0; i != FX_COUNT; ++i) {
        sound_fx(i);
        frames(names[i], 24);
    }
    for (i = 1; i != 33; ++i) {
        name[4] = '0' + i / 10;
        name[5] = '0' + i % 10;
        sound_jump = i + 1;
        frames(name, 1);
    }
    sound_jump = 0;
    frames("jump-end", 1);
    sound_jump2 = 5;
    frames("two", 1);
    /* The sweep's tail and a pop share the envelope. */
    sound_fx(FX_ITEM);
    sound_fx(FX_POP);
    frames("item-pop", 4);
    sound_fx(FX_ITEM);
    frames("item-then", 2);
    sound_fx(FX_POP);
    frames("pop-in-item", 3);
    sound_fx(FX_BLOW);
    frames("blow-one", 3);
    sound_fx(FX_BLOW_FAST);
    frames("blow-two", 14);
    sound_fx(FX_ITEM);
    sound_tune = TUNE_NONE;
    frames("pause", 2);
}
