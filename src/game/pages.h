/* The page plan of the game. src/spooge.h has the pages below 48 that the
 * start-up and the disk code use. */
#ifndef PAGES_H
#define PAGES_H

#define PAGE_TUNE   31          /* code: src/tune/ */
#define PAGE_RULES  32          /* code: src/rules/, bank 16, pages 32 and 33 */
#define PAGE_VIEW   34          /* code: src/view/, bank 17, pages 34 and 35 */
#define PAGE_ROUND  36          /* code: src/rules/round.c, bank 18, pages 36 and 37 */
#define PAGE_OWN    43          /* our own tiles: src/art/ */

/* The original's memory from 0x6000 to 0xFFFF. PAGE_ORIG + n in MMU slot 3 + n
 * puts each byte at the address that it has in the original. */
#define PAGE_ORIG   48          /* to 52 */
#define PAGE_ORIG_E 52          /* 0xE000: the music, the players, items */

/* 54 to 56 and 57: the finished pictures, as gfx/pictures.json says. 54 to 56 are
 * free when the tiles are in the pattern RAM. */
#define PAGE_BACK   60          /* to 65: the round as it is drawn, with no items */
#define PAGE_TITLE  66          /* to 71: the loading screen, for the title */

/* The low half of the memory while the game runs:
 *   0x0000  a page of pictures, for the drawing
 *   0x2000  a page of Layer 2, for the drawing, or of the original (orig_byte)
 *   0x4000  page 10: the tilemap and its tiles
 *   0x6000  page PAGE_ORIG, for the rules */
#define TILE_MAP    0x4000
#define TILE_DEFS   0x4C00

#endif
