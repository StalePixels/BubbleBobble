/* The state of the game. The rules in src/rules/ change it and draw nothing.
 * The drawing reads it. docs/map.md has the rules in words. */
#ifndef STATE_H
#define STATE_H

#include <stdint.h>

#define WIDTH       32
#define CELLS       1024        /* 24 rows of the screen, then 8 below it */
#define NONE        0xFFFF

/* cells[]: what is in a character cell */
#define C_WALL      0x20
#define C_BUBBLE    0x1F        /* the number of the bubble there, 12 - its index */
#define C_AIR       0xC0        /* 0 up, 1 right, 2 down, 3 left */

/* attr[]: the colours that the original has in a cell. The rules find fire and
 * water by them. */
#define A_FIRE      0x42        /* of 0x47 */
#define A_WATER     0x28        /* of 0x38 */

/* flags of a thing */
#define F_RIGHT     0x01
#define F_DOWN      0x02        /* a flying monster */
#define F_SHOT      0x02        /* another monster: its shot is in the air */
#define F_FAST      0x04
#define F_DEAD      0x08        /* in a bubble, or flying away */
#define F_P2        0x10        /* goes for player 2, or belongs to it */
#define F_FALLS     0x10        /* a dead one that comes down */
#define F_ON        0x80

/* flags of a bubble */
#define B_BURST     0x02        /* somebody burst it: points and a chain */
#define B_FLOATS    0x04
#define B_BURSTS    0x08        /* on its next turn */

/* flags of a player */
#define P_TWO       0x01
#define P_BLOWN     0x02        /* its bubble still flies */
#define P_DIES      0x04
#define P_SAFE      0x08
#define P_CARRIED   0x10
#define P_LIGHTNING 0x20        /* breathes it */
#define P_CHARGED   0x40        /* its bubbles have it */
#define P_LOST      0x80        /* has lost a life, or came in late */

/* the keys of a player */
#define K_FIRE      0x01
#define K_JUMP      0x02
#define K_RIGHT     0x04
#define K_LEFT      0x08

/* pictures of a thing. A picture that looks both ways has two, the one to the
 * right first. */
enum {
    LOOK_NONE,
    LOOK_WALKER,                 /* the monsters, by type */
    LOOK_THROWER = LOOK_WALKER + 2,
    LOOK_FLYER = LOOK_THROWER + 2,
    LOOK_WHALE = LOOK_FLYER + 2,
    LOOK_HOPPER = LOOK_WHALE + 1,
    LOOK_DRUNK = LOOK_HOPPER + 2,
    LOOK_WIZARD = LOOK_DRUNK + 2,
    LOOK_INVADER = LOOK_WIZARD + 2,
    LOOK_DEAD = LOOK_INVADER + 1, /* three */
    LOOK_PLAYER = LOOK_DEAD + 3,  /* two each: stands, breath, open mouth */
    LOOK_DYING = LOOK_PLAYER + 6, /* two */
    LOOK_COUNT = LOOK_DYING + 2
};

typedef struct {
    uint8_t pic, timer, x, y, flags;
    uint8_t state;              /* a player: the keys, those of the tick before in the high half */
    uint8_t phase;              /* of a jump. 0 on the ground, 0xFF falls */
} thing_t;

typedef struct {
    uint8_t flags, speed, lives, reach, rate, breath, special, taken, letters;
} player_t;

typedef struct {
    uint16_t cell;              /* where its number is in cells[], or NONE */
    uint8_t timer, x, y, flags, monster;
    uint8_t kind;               /* 0, 1 with a monster, 2 water, 3 lightning, 4 fire, 5 and up a letter */
} bubble_t;

typedef struct {
    uint8_t x, y, flags, kind, home;
    uint8_t from;               /* the monster that threw it, in things[] */
    uint8_t pic;
} shot_t;

typedef struct { uint8_t x, y; } item_t;    /* x with the kind, y with the age */

#define PLAYERS     2
#define THINGS      9           /* two players, then seven monsters */
#define BUBBLES     12
#define ITEMS       32          /* the first is the special one */
#define TRAIL       8

typedef struct {
    /* the round */
    uint8_t round, next_round;
    uint8_t things_run, bubbles_run;
    uint8_t intro;              /* ticks until the monsters are in their places */
    uint8_t things_n;           /* of things[], with the players */
    uint8_t special;            /* what its special bubbles are: 0 none, then as bubble_t.kind */
    uint8_t pattern, colour;    /* of the walls, in turn */
    uint8_t large;              /* the pattern is drawn twice as large */
    uint8_t wall_attr, air_attr;
    uint8_t hold;               /* how long a bubble holds a monster, negative */
    uint16_t limit;             /* the clock when "hurry up" comes */
    uint16_t clock, round_clock, last_round;
    uint8_t over;               /* the monsters are gone */
    uint8_t left;               /* monsters */
    uint8_t delays[8];
    uint8_t types[THINGS - 2], targets[THINGS - 2];
    /* the turns of the interrupt */
    uint8_t fourth, passes, bubble_turn, count_turn, speed, seen_shots, seen_effects, seen_items;
    uint8_t seen_storm, seen_prize, seen_water, boss_gate, mix, shot_turn, effect_turn, boss_turn, age_turn, target_turn, place_turn;
    /* "hurry up" and the skull */
    uint8_t hurry, no_hurry, angry, skull_reset;
    uint8_t skull_moves, skull_wait, skull_half, skull_steps, skull_axis, skull_count;
    /* effects */
    uint8_t burst_kind, burst_x, burst_y, burst_player;     /* the first special burst of a tick */
    uint8_t wave, wave_dir;
    uint16_t trail[TRAIL];
    uint8_t fire, fire_x, fire_y, fire_n;
    uint16_t fire_cell;
    uint8_t flood, quake, heart, watch, bonus, bonus_start, umbrella, prize_kind;
    uint8_t prize_x, prize_y;   /* the cell of the 32x32 thing. y is 0 when there is none */
    uint8_t boss_hits, hit_by;
    int8_t boss_dx, boss_dy;
    uint8_t got_letter, letters_n;
    uint8_t zap;                /* 1 + the player that breathes lightning now */
    /* items */
    uint8_t place_x1, place_x2, placed, food, food_step, food_mask;
    /* the game */
    uint8_t credits, game_over;
    uint8_t who;                /* for game_start: 1 for two players. For join and letters_done: the player */
    uint8_t score[3][4];        /* BCD, low byte first: the high score, player 1, player 2 */
    uint16_t seed;
} game_t;

extern thing_t things[THINGS];
extern player_t players[PLAYERS];
extern bubble_t bubbles[BUBBLES];
extern shot_t shots[2];
extern thing_t bolts[2], skull;
extern item_t items[ITEMS];
extern uint8_t cells[CELLS + 128];
extern uint8_t attr[768 + 320];  /* and what the original has after them. The last 64 are 0 */
extern game_t g;
extern uint8_t keys[PLAYERS];   /* K_ bits, set before each tick */

/* What the drawing and the sound have to know and the state does not say. */
enum {
    EV_POP = 1,                 /* a bubble burst at x, y */
    EV_CELLS,                   /* the walls or their colours changed: all again */
    EV_ITEM,                    /* a player took an item at x, y */
    EV_FLASH,
    EV_QUAKE,
    EV_KILL
};
typedef struct { uint8_t what, x, y, n; } event_t;
#define EVENTS 32
extern event_t events[EVENTS];
extern uint8_t events_n;        /* the reader sets it to 0 */

#endif
