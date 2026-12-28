/* The interrupt, the keys and the memory. All of it is in main memory. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "game/machine.h"
#include "game/pages.h"
#include "rules/rules.h"
#include "tune/tune.h"

volatile uint8_t frames;
uint8_t slow;
uint8_t sprites[SPRITES * 5];
volatile uint8_t sprites_ready;
key_t controls[2][4];
static uint8_t sixths;

/* The vectors have to start at a multiple of 32. */
static uint8_t vectors[64];

static void sprites_send(void) __naked
{
__asm
    ld bc,0x303b
    xor a
    out (c),a
    ld hl,_sprites
    ld bc,0x0057                ; 256 bytes, then the rest
    otir
    ld b,56*5-256
    otir
    ret
__endasm;
}

static void frame_interrupt(void)
{
    uint8_t seven;

    ++frames;
    if (sprites_ready) {
        sprites_send();
        sprites_ready = 0;
    }
    if (slow) {
        sixths += 5;
        if (sixths < 6)
            return;
        sixths -= 6;
    }
    seven = ZXN_READ_REG(REG_MMU7);
    ZXN_NEXTREGA(REG_MMU7, PAGE_ORIG_E);
    sp_far8((sp_far8_fn_t)sound_frame, PAGE_TUNE);
    ZXN_NEXTREGA(REG_MMU7, seven);
}

void machine_start(void)
{
    slow = sp_video_is_60hz();
    ZXN_NEXTREGA(REG_MMU7, PAGE_ORIG_E);
    sp_far8((sp_far8_fn_t)sound_init, PAGE_TUNE);
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame_interrupt);
}

void frame_wait(void)
{
    uint8_t now = frames;

    while (now == frames)
        ;
}

void page0(uint8_t page) { ZXN_NEXTREGA(REG_MMU0, page); }
void page1(uint8_t page) { ZXN_NEXTREGA(REG_MMU1, page); }

uint8_t orig_byte(uint16_t a)
{
    page1(PAGE_ORIG - 3 + (uint8_t)(a >> 13));
    return *(const uint8_t *)((a & 0x1FFF) | 0x2000);
}

/* A random number in the place of the refresh register. */
uint8_t rnd_r(void) __naked
{
__asm
    ld a,r
    ld l,a
    ld a,(_random_low)
    add a,l
    rlca
    xor l
    ld (_random_low),a
    and 0x7f
    ld l,a
    ret
    SECTION bss_user
_random_low:
    defs 1
    SECTION code_user
__endasm;
}

/* The original waits for an interrupt in a pass. Here a pass is once a tick. */
void halt(void)
{
}

uint8_t key_down(uint8_t port, uint8_t mask)
{
    if (port == 0x1F)
        return z80_inp(0x1F) & mask;
    return ~z80_inp((uint16_t)port << 8 | 0xFE) & mask;
}

void keys_read(void)
{
    uint8_t i, k;
    key_t *c = controls[0];

    for (i = 0; i < PLAYERS; ++i, c += 4) {
        k = 0;
        if (key_down(c[0].port, c[0].mask))
            k = K_LEFT;
        if (key_down(c[1].port, c[1].mask))
            k |= K_RIGHT;
        if (key_down(c[2].port, c[2].mask))
            k |= K_JUMP;
        if (key_down(c[3].port, c[3].mask))
            k |= K_FIRE;
        keys[i] = k;
    }
}

static const char key_names[] = "\1ZXCVASDFGQWERT1234509876POIUY\rLKJH \2MNB";

uint8_t key_code(void)
{
    const char *n = key_names;
    uint8_t row, port = 0xFE, v, bit;

    for (row = 8; row; --row) {
        v = ~z80_inp((uint16_t)port << 8 | 0xFE);
        for (bit = 5; bit; --bit, ++n) {
            if (v & 1)
                return *n;
            v >>= 1;
        }
        port = port << 1 | 1;
    }
    return 0;
}

uint8_t key_hit(void)
{
    static uint8_t last;
    uint8_t k = key_code();

    if (k == last)
        return 0;
    last = k;
    return k;
}
