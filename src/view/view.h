/* The drawing, in bank `view`. It reads the state and never changes it. Call
 * these with sp_far16 from main memory. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>

void view_start(void);          /* once: palettes, tiles, the title's copy */
void view_round(void);          /* draws the round in the hidden pages */
void view_show_round(void);     /* the whole of it at once */
void view_roll(void);           /* four rows more of the roll. view_rolled: how many are done */
extern uint8_t view_rolled;
void view_title(void);          /* the title's picture */
void view_empty(void);          /* black, and no text */

void view_step(void);           /* after each tick: where things go */
void view_sprites(void);        /* fills sprites[] for this moment */
void view_no_sprites(void);
void view_tiles(void);          /* scores, lives, letters, water, fire, items */
void view_tiles_clear(void);

/* A text of the original at `from`, up to a byte below 32 or an `@`. It is in
 * main memory variables, because sp_far16 has no arguments. */
typedef struct { uint16_t from; uint8_t row, col, colour; } text_t;
extern text_t text;
void view_text(void);
void view_char(void);           /* one character: text.from is its code */
void view_blank(void);          /* text.from cells from text.row, text.col */

extern uint8_t view_part;       /* sixths of a tick since the last one, at 60 Hz */
extern uint8_t view_flash;      /* frames of a flash that are left */

#endif
