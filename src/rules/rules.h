/* The rules. They are in bank `rules`, but for round.c, which has bank `round`,
 * and common.c and state.c in main memory. The game calls the functions of the
 * first part, with sp_far16. */
#ifndef RULES_H
#define RULES_H

#include "rules/state.h"

/* What pass() tells the game to do. */
enum {
    GO_ON,
    GO_NEXT_ROUND,              /* load the next one */
    GO_GAME_OVER,
    GO_HURRY,                   /* show the text, then hurry_done() and pass_end() */
    GO_LETTERS_1, GO_LETTERS_2, /* a player has all letters: show it, letters_done(), the next round */
    GO_WON,                     /* the boss is dead: show it, then the next round */
    GO_PERFECT                  /* the bonus is all taken: show it, then the next round */
};

/* bank round */
void game_start(void);          /* g.who: 1 for two players */
void round_start(void);         /* the state of round g.round, from the original's tables */
void round_number(void);        /* sets g.round to the next one */
void join(void);                /* player g.who comes in while a game runs */
/* bank rules */
void tick(void);                /* one fiftieth of a second: all that moves */
uint8_t pass(void);             /* once after each tick: collisions, items, effects */
uint8_t pass_end(void);
void hurry_done(void);
void letters_done(void);        /* of player g.who */

/* The original's tables, with 0x6000 to 0x7FFF at its own address, and copies
 * of small ones from above that (tables_load). */
typedef struct {
    uint8_t rise[32];           /* 0xB57D: a player's jump */
    uint8_t leap[64];           /* 0xB59D: a monster's jump, up then over a gap */
    uint8_t hop[33];            /* 0xB5DD: the one that hops */
    uint8_t item_colour[32];    /* 0x861D */
    uint8_t item_points[32];    /* 0x8649 */
    uint8_t rounds_item[24];    /* 0x8A62 */
    uint8_t rounds_place[14];   /* 0x860F */
    uint8_t place[81];          /* 0xFF90 */
    uint8_t colours[15];        /* 0x858C */
    uint8_t symmetry[11];       /* 0x8543 */
    uint8_t below[256];         /* 0xFB00: what the rules find below the screen */
    uint8_t letter_bit[8];      /* 0xB80E */
    uint8_t prize_points[3];    /* 0xA9EA, and before it the byte that kind 1 takes */
} tables_t;
extern tables_t tab;

void tables_load(void);         /* once, after the original is in RAM */
extern uint8_t orig_byte(uint16_t address);     /* main memory: any byte of the original */

/* Between the files of the rules. */
#define U8(v) ((uint8_t)(v))
extern uint8_t rnd_r(void);     /* a random number, in the place of the refresh register */
extern void halt(void);         /* the original waits here for an interrupt. Empty but in the test */
uint8_t rnd(void);
void say(uint8_t what, uint8_t x, uint8_t y, uint8_t n);
void points(uint8_t player, uint16_t low, uint16_t high);   /* player 1 or 2, BCD */
uint16_t cell_at(uint8_t y, uint8_t x);
uint16_t cell_below(uint8_t y, uint8_t x);                  /* no walls above row 3 */
void walk(thing_t *t);
extern uint8_t walk_b, walk_c;
void player_turn(uint8_t i);
void monster_turn(uint8_t i, uint8_t type);
void dead_turn(uint8_t i);
void kill(thing_t *t);
thing_t *monster_near(uint8_t x, uint8_t y);                /* 0 when there is none */
void bubbles_turn(void);
void bubble_burst(uint8_t i);
void food_add(uint8_t x, uint8_t y);
void items_pass(void);
void shots_pass(void);
void effects_pass(void);
void storm_pass(void);
void prize_pass(void);
void prize_start(uint8_t kind);
void boss_pass(void);
void special_bubble_pass(void);
void burst_pass(void);
uint8_t skull_pass(void);
void get_angry(void);
void hit_player(uint8_t i, thing_t *by);
void colours_again(void);
void number_cells(uint8_t v);
void burst_all(void);
void bonus_start(void);
void monsters_calm(void);

#endif
