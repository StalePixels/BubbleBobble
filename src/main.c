/* Start-up, then the game. Interrupts are off until machine_start. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "spooge.h"
#include "disk/pics.h"
#include "game/flow.h"
#include "game/machine.h"
#include "game/pages.h"

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_SPRITES);
    load_group(GROUP_SCENERY);
    load_palette(SET_SPRITES, RPC_SELECT_SPRITES_PALETTE_0);
    load_palette(SET_COMMON, RPC_SELECT_LAYER_2_PALETTE_1);
    /* Nothing is read from the card after this. */
    ZXN_NEXTREG(REG_MMU3, PAGE_ORIG);
    machine_start();
    flow();
    return 0;
}
