/* The flood, the earthquake, the prize that falls, the boss. */
#include "rules/rules.h"

static void fill(uint16_t c, uint16_t n, uint8_t keep, uint8_t set)
{
    for (; n; --n, ++c)
        attr[c] = (attr[c] & keep) | set;
}

void storm_pass(void)
{
    uint8_t n;

    if (g.seen_storm == U8(g.clock))
        return;
    g.seen_storm = U8(g.clock);
    if (g.flood) {
        n = U8(g.flood + 3);
        if (n < 3) {
            g.flood = 0;
            return;
        }
        if (n < 0xAF)           /* the water comes up, a row at a time */
            fill(0x2E0 - ((uint16_t)(n & 0xF8) << 2), WIDTH, 0, 0x2F);
        else {
            n -= 2;             /* and stays for a while */
            if (n >= 0xC8 && n < 0xCA)
                burst_all();
        }
        g.flood = n;
        return;
    }
    if (!g.quake)
        return;
    n = ++g.quake;
    if (n >= 0xF0)
        burst_all();
    if (!n)
        colours_again();
    else if (n >= 0xFD)
        fill(64, 704, 0, A_FIRE);
    else if (!(n & 31)) {
        /* The last of four random inks stays. Red kills. */
        for (n = 4; n; --n)
            fill(64, 704, 0xF8, rnd() & 3);
        say(EV_QUAKE, 0, 0, 0);
    }
}

/* Kind 1 and 3 are prizes, 4 is the boss. */
void prize_start(uint8_t kind)
{
    g.prize_kind = kind;
    g.prize_x = 14;
    g.prize_y = 3;
}

/* The player that stands in the 4x4 cells of it, or 0xFF. */
static uint8_t prize_touched(void)
{
    uint8_t i = PLAYERS;

    while (i--)
        if (things[i].flags & F_ON && U8((things[i].y >> 3) - g.prize_y) < 4
            && U8((things[i].x >> 3) - g.prize_x) < 4)
            return i;
    return 0xFF;
}

void prize_pass(void)
{
    uint8_t i;

    if (!g.prize_y || g.seen_prize == U8(g.clock))
        return;
    g.seen_prize = U8(g.clock);
    if (g.round == 80)
        return;
    if (g.prize_y != 19)
        ++g.prize_y;
    i = prize_touched();
    if (i == 0xFF)
        return;
    points(U8(i + 1), (uint16_t)tab.prize_points[g.prize_kind >> 1] << 8, 0);
    say(EV_ITEM, U8(g.prize_x << 3), U8(g.prize_y << 3), 32);
    g.prize_kind = 0;
    g.prize_y = 0;
    colours_again();
}

/* It goes a cell on both axes at every 32nd turn. */
static uint8_t boss_to(int8_t *step, uint8_t at, uint8_t low, uint8_t high)
{
    uint8_t to = U8(at + *step);

    if (to < low || to >= high) {
        *step = -*step;
        to = U8(at + *step);
    }
    return to;
}

void boss_pass(void)
{
    uint8_t i;

    if (g.round != 80)
        return;
    if (!g.prize_y) {
        prize_start(4);
        return;
    }
    g.boss_gate = U8(U8(g.clock) - g.boss_gate);
    if (!g.boss_gate)
        return;
    g.boss_turn = U8(g.boss_turn + 1) & 31;
    if (g.boss_turn)
        return;
    g.prize_x = boss_to(&g.boss_dx, g.prize_x, 2, 27);
    g.prize_y = boss_to(&g.boss_dy, g.prize_y, 3, 20);
    i = prize_touched();
    if (i != 0xFF && !(players[i].flags & P_DIES))
        hit_player(i, 0);
}
