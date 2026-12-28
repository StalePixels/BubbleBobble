/* A game and its rounds start: the state from the original's tables. The part
 * of the original from 0x6000 to 0x7FFF is at its own address here. */
#include <string.h>
#include "rules/rules.h"

#ifdef HOST
extern uint8_t memory[65536];
#define ORIG(a) (memory + (a))
#else
#define ORIG(a) ((const uint8_t *)(a))
#endif

#define WALLS       0x61A8      /* one round after the other */
#define MONSTERS    0x7491      /* 16 bytes a round, and one that is not used */
#define DELAYS      0x7461
#define AIR         0x79AF
#define AIR_SIZE    0x7C23
#define SPECIALS    0x7E4B      /* four lists of rounds */
#define OPENINGS    0x7E1A

static void take(uint8_t *to, uint16_t from, uint8_t n)
{
    while (n--)
        *to++ = orig_byte(from++);
}

void tables_load(void)
{
    uint8_t n = 0;

    take(tab.rise, 0xB57D, 32);
    take(tab.leap, 0xB59D, 64);
    take(tab.hop, 0xB5DD, 32);
    tab.hop[32] = 0xEF;         /* the original reads a byte of the chosen keys here */
    take(tab.item_colour, 0x861D, 32);
    take(tab.item_points, 0x8649, 32);
    take(tab.rounds_item, 0x8A62, 22);
    take(tab.rounds_place, 0x860F, 14);
    take(tab.place, 0xFF90, 81);
    take(tab.colours, 0x858C, 15);
    take(tab.symmetry, 0x8543, 11);
    take(tab.letter_bit, 0xB80E, 8);
    take(tab.prize_points, 0xAAE9, 1);
    take(tab.prize_points + 1, 0xA9EB, 2);
    do
        tab.below[n] = orig_byte(0xFB00 + n);
    while (++n);
    take(attr + 768, 0xE000, 128);
    take(attr + 768 + 128, 0xE080, 128);
    take(cells + CELLS, 0x70C0, 128);
}

void game_start(void)
{
    uint8_t i;

    memset(g.score[1], 0, 4);
    memset(g.score[2], 0, 4);
    g.round = 0;
    g.pattern = 4;
    g.colour = 14;
    g.credits = 5;
    g.things_n = PLAYERS;       /* round 80 leaves it as it is */
    g.clock = g.round_clock = 0;
    tab.rounds_item[20] = 0x2A;
    for (i = 0; i < PLAYERS; ++i) {
        things[i].flags = i && !g.who ? 0 : F_ON;
        players[i].flags = 0;
        players[i].letters = 0;
        players[i].lives = 3;
        players[i].rate = 7;
        players[i].breath = 0;
        players[i].reach = 8;
        players[i].speed = 2;
    }
}

/* The next round. Every 20 rounds a life, and the bonus round when the first
 * player in the game has never lost a life. */
void round_number(void)
{
    uint8_t n;

    if (++g.round == 82)
        g.round = g.next_round;
    n = U8(g.round + 1);
    if (n == 82)
        n = U8((rnd_r() & 31) + 30);
    g.next_round = n;
    if (n != 21 && n != 41 && n != 61)
        return;
    ++players[0].lives;
    ++players[1].lives;
    n = 0;
    if (players[0].flags & P_LOST) {
        if (players[1].flags & P_LOST)
            return;
        n = 1;
    }
    if (things[n].flags & F_ON)
        g.round = 81;
}

static uint8_t symmetrical(uint8_t n)
{
    return U8(tab.symmetry[n >> 3] << (n & 7)) & 0x80;
}

static void walls(void)
{
    const uint8_t *from = ORIG(WALLS);
    uint8_t n, bit = 0, bits = 0, row, wide, w;
    uint16_t c;

    memset(cells, C_WALL, 768);
    for (c = 9; c < 64; c += 32) {
        memset(cells + c, 0, 4);
        memset(cells + c + 10, 0, 4);
    }
    for (n = 0; n < U8(g.round - 1); ++n)
        from += symmetrical(n) ? 39 : 77;
    wide = symmetrical(n) ? 14 : 28;
    for (row = 22, c = 66; row; --row, c += WIDTH) {
        for (w = 0; w < wide; ++w) {
            if (!bit) {
                bits = *from++;
                bit = 8;
            }
            n = bits & 0x80 ? C_WALL : 0;
            cells[c + w] = n;
            if (wide == 14)
                cells[c + 27 - w] = n;
            bits <<= 1;
            --bit;
        }
    }
    memcpy(cells + 768, tab.below, 256);
}

/* The original keeps the wall's tile of 16x16 pixels after the colours. */
static void tile_after(void)
{
    uint8_t *to = attr + 768, n, b, k, v;

    for (n = 0; n < 32; n += 2) {
        if (g.large) {
            b = orig_byte(0xE680 + (g.pattern << 3) + (n >> 2));
            for (k = v = 0; k < 4; ++k, b <<= 1)
                v = U8(v << 2) | (b & 0x80 ? 3 : 0);
            to[n] = v;
            for (k = v = 0; k < 4; ++k, b <<= 1)
                v = U8(v << 2) | (b & 0x80 ? 3 : 0);
            to[n + 1] = v;
        } else
            to[n] = to[n + 1] = orig_byte(0xE680 + (g.pattern << 3) + (n >> 1 & 7));
    }
    memset(to, 0, 20);
}

static void air_fill(uint8_t way, uint8_t col, uint8_t wide, uint8_t row, uint8_t rows)
{
    uint8_t *c, n;

    way <<= 6;
    for (; rows; --rows, ++row) {
        c = cells + ((uint16_t)row << 5) + col;
        for (n = wide; n; --n, ++c)
            *c = (*c & 0x3F) | way;
    }
}

static const uint8_t *bits_at;
static uint8_t bits_n, bits_v;
static uint8_t two_bits(void)
{
    uint8_t v;

    if (!bits_n) {
        bits_v = *bits_at++;
        bits_n = 4;
    }
    --bits_n;
    v = bits_v >> 6;
    bits_v <<= 2;
    return v;
}

static void air(void)
{
    const uint8_t *at;
    uint8_t n, k, row, way, holes, first;
    uint8_t *c, *d;

    air_fill(0, 0, 16, 0, 24);
    air_fill(2, 0, 16, 0, 3);
    air_fill(1, 0, 2, 2, 21);
    if (g.round == 81)
        return;
    k = g.round;
    do {
        at = ORIG(AIR);
        for (n = 0; n < k; ++n)    /* the first is for no round */
            at += *at >= 0xF0 ? 2 : *ORIG(AIR_SIZE + (*at & 15));
        first = *at;
        k = at[1];
    } while (first >= 0xF0);
    holes = first >> 4;
    bits_at = at + 1;
    bits_n = 0;
    at += *ORIG(AIR_SIZE + 16 + (first & 15));
    for (n = U8((first & 15) + 1); n; --n, at += 2) {
        row = U8(two_bits() << 3) | (at[1] & 7);
        way = two_bits();
        air_fill(way, at[0] & 15, at[0] >> 4, row, at[1] >> 3);
    }
    /* The right half is the mirror. */
    c = cells;
    for (row = 24; row; --row, c += WIDTH) {
        d = c + 31;
        for (n = 0; n < 16; ++n, --d) {
            way = c[n] & C_AIR;
            if (way & 0x40)
                way ^= 0x80;
            *d = (*d & 0x3F) | way;
        }
    }
    bits_at = ORIG(OPENINGS + holes);
    bits_n = 0;
    for (n = 0; n < 4; ++n) {
        way = two_bits();
        if (way != 1)
            air_fill(way, n & 1 ? 19 : 9, 4, n < 2 ? 0 : 23, n < 2 ? 3 : 1);
    }
}

static uint8_t special_of(uint8_t round)
{
    const uint8_t *at = ORIG(SPECIALS);
    uint8_t n;

    for (n = 2; n < 6; ++at)
        if (!*at)
            ++n;
        else if (*at == round)
            break;
    if (n == 5)
        return U8((rnd_r() & 7) + 5);
    return n == 6 ? 0 : n;
}

static void monsters(void)
{
    const uint8_t *at = ORIG(MONSTERS + ((uint16_t)g.round << 4)), *d;
    uint8_t n, type, second;
    thing_t *t = &things[PLAYERS];

    /* From this monster on they go for player 2. */
    second = things[0].flags & F_ON ? (things[1].flags & F_ON ? 3 : 100) : 0;
    for (n = 0; n < THINGS - PLAYERS && at[0] & 0xF8; ++n, ++t, at += 2) {
        type = at[0] & 7;
        g.types[n] = type;
        t->x = at[0] & 0xF8;
        g.targets[n] = at[1] & 0xF8;
        g.mix += 0x5D;
        t->timer = g.mix;
        t->flags = F_ON | (at[1] & F_RIGHT);
        if (n >= second)
            t->flags |= F_P2;
    }
    g.things_n = U8(PLAYERS + n);
    g.limit = g.round == 56 ? 350 : g.round == 72 ? 30000 : g.round > 72 ? 1000 : 1500;
    at = ORIG(MONSTERS + ((uint16_t)g.round << 4));
    g.hold = U8(-at[15]);
    d = ORIG(DELAYS + ((at[14] & 7) << 3));
    for (n = 0; n < 8; ++n)
        g.delays[n] = U8(d[n] + 30);
}

/* Both players at their places, also one that is not in the game. */
static void player_start(uint8_t i)
{
    thing_t *t = &things[i];
    player_t *p = &players[i];

    p->flags = (p->flags & P_LOST) | i;
    p->breath = 0;
    p->special = 0;
    t->state = 0;
    t->y = 0xA8;
    t->x = i ? 0xD8 : 0x18;
    t->flags &= p->speed & 1 ? F_ON | F_FAST : F_ON;
    if (!i)
        t->flags |= F_RIGHT;
}

void join(void)
{
    uint8_t n, i = g.who;

    if (!g.credits || things[i].flags & F_ON)
        return;
    player_start(i);
    for (n = 0; n < 4; ++n)
        g.score[i + 1][n] = 0;
    --g.credits;
    players[i].flags |= P_LOST | P_SAFE;
    players[i].lives = 3;
    things[i].timer = 0x50;
    things[i].flags |= F_ON;
}

void round_start(void)
{
    uint8_t n, v, x, a, b;

    g.things_run = g.bubbles_run = 0;
    g.hurry = g.over = g.prize_kind = g.no_hurry = g.angry = g.bonus = g.flood = g.quake = 0;
    g.heart = g.prize_y = g.wave = g.fire = g.watch = g.letters_n = g.left = g.burst_kind = 0;
    skull.flags = 0;

    if (++g.pattern == 5)
        g.pattern = 0;
    if (++g.colour == 15)
        g.colour = 0;
    v = tab.colours[g.colour];
    g.large = v >> 7;
    g.wall_attr = v | 0x40;
    g.wall_attr &= 0x7F;
    g.air_attr = (v & 7) | 0x40;
    walls();
    tile_after();
    number_cells(0);
    colours_again();
    number_cells(0);

    a = things[0].flags;
    b = things[1].flags;
    memset(things, 0, sizeof things);
    things[0].flags = a;
    things[1].flags = b;
    if (g.round < 80)
        monsters();
    player_start(1);
    player_start(0);
    memset(shots, 0, sizeof shots);
    memset(bolts, 0, sizeof bolts);
    g.speed = 2;
    g.intro = g.round == 1 ? 0x14 : 0x58;
    g.food = 0xFF;
    g.food_step = 1;
    g.food_mask = 7;
    air();
    if (g.round != 81)
        g.special = special_of(g.round);
    for (n = 0; n < BUBBLES; ++n) {
        bubbles[n].flags = bubbles[n].monster = bubbles[n].kind = 0;
        bubbles[n].cell = NONE;
    }

    memset(items, 0, sizeof items);
    v = tab.place[g.round - 1];
    x = v >> 1 & 0x70;
    a = U8(v << 4) >> 1 | 1;
    for (n = 0; n < 13; ++n)
        if (tab.rounds_place[n] == g.round)
            a |= 0x80;
    items[0].y = items[1].y = a;
    g.placed = 0;
    if (g.round & 1 && g.round != 81) {
        g.place_x1 = U8(0xF0 - x);
        g.place_x2 = x;
    } else {
        g.place_x1 = x;
        g.place_x2 = U8(0xF0 - x);
    }
    g.boss_hits = 0x2A;
    g.clock = g.round_clock = 0;
    g.things_run = g.bubbles_run = 1;
}
