/* The tiles in the sprites' pattern RAM, 4 bits a pixel. The first come from the
 * pictures of the group `sprites` in their order, the last from src/art/. */
#ifndef TILES_H
#define TILES_H

#include "disk/pics.h"
#include "rules/state.h"

#define TILE_WALK       6                           /* to the picture of a player: its other step */
#define TILE_DYING      PIC_BUB_DIES1
#define TILE_DEAD       PIC_DEAD_1
#define TILE_SKULL      PIC_SKULL_1
#define TILE_SHOT       PIC_SHOT_STONE1
#define TILE_BOLT       PIC_SHOT_BOLT1
#define TILES_SMALL     PIC_BIG_BOSS                /* so many of 16x16 */
#define TILE_BOSS       TILES_SMALL                 /* four each */
#define TILE_DIAMOND    (TILE_BOSS + 4)
#define TILE_FRUIT      (TILE_DIAMOND + 4)
#define TILE_BUBBLE     (TILE_FRUIT + 4)            /* grows 1, 2, full 1, 2 */
#define TILE_OLD        (TILE_BUBBLE + 4)
#define TILE_POP        (TILE_BUBBLE + 6)           /* three */
#define TILE_LETTER     (TILE_BUBBLE + 9)           /* E X T N D */
#define TILE_SPECIAL    (TILE_BUBBLE + 14)          /* water, lightning, fire */
#define TILES_OWN       17

extern const uint8_t tile_of[LOOK_COUNT];            /* of a picture of the rules */
extern const uint8_t frames_of[LOOK_COUNT];          /* 2 steps, 3 two that change in time, 4 four */
extern const uint8_t type_of[LOOK_COUNT];            /* the monster's type */
extern const uint8_t pic_of_type[8];
extern const uint8_t letter_tile[8];                /* of a letter's kind less 5 */

/* Tiles of the tilemap. A letter is its code less 32. */
#define T_FLAME     96
#define T_WATER     98
#define T_SURFACE   100
#define T_DROP      102
#define T_LIFE      103
#define T_LETTER    104                             /* E X T N D */
#define T_NO_LETTER 109

/* Its palettes. */
enum { C_WHITE, C_GREEN, C_BLUE, C_RED, C_YELLOW, C_MAGENTA, C_FIRE, C_WATERS, C_LIFE1, C_LIFE2, C_LETTER1, C_LETTER2, C_GLOW };

#endif
