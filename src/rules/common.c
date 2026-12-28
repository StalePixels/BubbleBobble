/* What all the rules use: cells, points, random numbers. */
#include "rules/rules.h"

/* Above row 3 the original takes this place for the cells under a thing. It is
 * in the walls of the last rounds, copied after the 1024 cells. */
#define NO_CELL (CELLS + 0x6F)

/* The seed is two bytes, and the result is the new low one. */
uint8_t rnd(void)
{
    uint8_t h = U8(g.seed >> 8), l = U8(g.seed);

    h = U8(h << 1 | h >> 7);
    h = U8((h ^ l) + 0xFE);
    l ^= U8(h >> 1 | h << 7);
    g.seed = (uint16_t)h << 8 | l;
    return l;
}

void say(uint8_t what, uint8_t x, uint8_t y, uint8_t n)
{
    event_t *e;

    if (events_n >= EVENTS)
        return;
    e = &events[events_n++];
    e->what = what;
    e->x = x;
    e->y = y;
    e->n = n;
}

/* The cell of a place. */
uint16_t cell_at(uint8_t y, uint8_t x)
{
    return (uint16_t)(y & 0xF8) << 2 | x >> 3;
}

/* The same, but the top of the screen has no walls. */
uint16_t cell_below(uint8_t y, uint8_t x)
{
    return y < 0x18 ? NO_CELL : cell_at(y, x);
}

/* One BCD byte with the carry of the last. */
static uint8_t carry;
static uint8_t bcd_add(uint8_t a, uint8_t b)
{
    uint8_t low = U8((a & 15) + (b & 15) + carry);
    uint8_t high = U8((a >> 4) + (b >> 4));

    if (low > 9) {
        low -= 10;
        ++high;
    }
    carry = 0;
    if (high > 9) {
        high -= 10;
        carry = 1;
    }
    return U8(high << 4 | low);
}

/* Only a player that is in the game gets points. The last digit on the screen
 * is always 0, so 1 here is 10 points. */
void points(uint8_t player, uint16_t low, uint16_t high)
{
    uint8_t *s, i;

    if (player < 1 || player > 2 || !(things[player - 1].flags & F_ON))
        return;
    s = g.score[player];
    carry = 0;
    s[0] = bcd_add(s[0], U8(low));
    s[1] = bcd_add(s[1], U8(low >> 8));
    s[2] = bcd_add(s[2], U8(high));
    s[3] = bcd_add(s[3], U8(high >> 8));
    for (i = 3; i && g.score[0][i] == s[i]; --i)
        ;
    if (g.score[0][i] < s[i])
        for (i = 0; i < 4; ++i)
            g.score[0][i] = s[i];
}

/* A monster is hit: it flies away, turning. */
void kill(thing_t *t)
{
    uint8_t up = U8((rnd() & 7) + 8);

    t->state = U8((U8((rnd() & 3) + 1) << 4) | up);
    t->pic = LOOK_DEAD;
    t->phase = 0xFF;
    t->timer = 0;
    t->flags = F_ON | F_DEAD | F_FAST | U8(g.seed >> 8 & 1);
    t->x &= 0xF8;
    t->y &= 0xF8;
    say(EV_KILL, t->x, t->y, 0);
}

/* The first monster that touches something at x, y. */
thing_t *monster_near(uint8_t x, uint8_t y)
{
    thing_t *t = &things[PLAYERS];
    uint8_t n;
    uint8_t right = U8(x + 14), bottom = U8(y + 14);

    x += 2;
    y += 2;
    for (n = U8(g.things_n - PLAYERS); n; --n, ++t) {
        if ((t->flags & (F_ON | F_DEAD)) != F_ON)
            continue;
        if (t->y >= bottom || U8(t->y + 15) < y || t->x >= right || U8(t->x + 15) < x)
            continue;
        return t;
    }
    return 0;
}

/* The number of the round stands in the wall, and its cells are open. */
void number_cells(uint8_t v)
{
    if (g.round == 81)
        return;
    cells[65] = v;
    if (g.round >= 10)
        cells[64] = v;
}

/* All colours of the cells again, by the walls. */
void colours_again(void)
{
    uint16_t c;

    for (c = 64; c < 768; ++c)
        attr[c] = cells[c] & C_WALL ? g.wall_attr : g.air_attr;
    number_cells(7);
    say(EV_CELLS, 0, 0, 0);
}
