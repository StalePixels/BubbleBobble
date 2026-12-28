/* The two halves of the rules: tick() moves everything, pass() looks at what
 * happened. */
#include "rules/rules.h"

/* The monsters come down to their places. */
static void intro_turn(void)
{
    uint8_t n;
    thing_t *t = &things[PLAYERS];

    --g.intro;
    for (n = 0; n < U8(g.things_n - PLAYERS); ++n, ++t) {
        if (t->y != g.targets[n])
            ++t->y;
        if (t->y != g.targets[n])
            ++t->y;
    }
}

static void things_turn(void)
{
    uint8_t i, n, k = 0;
    thing_t *t = things;

    ++g.passes;
    if (!--g.fourth)
        g.fourth = 4;
    if (g.intro) {
        intro_turn();
        return;
    }
    /* k counts the monsters that have a turn. A monster that waits does not
     * count, so those after it then move by the rules of another type. The
     * original does this too. */
    for (i = 0; i < g.things_n; ++i, ++t) {
        n = U8(i - PLAYERS);
        if (i >= PLAYERS && g.delays[n]) {
            --g.delays[n];
            if (t->phase != 0xFF)
                goto edges;
        }
        if (t->flags & F_ON) {
            if (t->flags & F_DEAD) {
                if (t->phase == 0xFF)
                    dead_turn(i);
            } else {
                n = t->flags & F_FAST;
                if (i < PLAYERS) {
                    player_turn(i);
                    if (n)
                        player_turn(i);
                } else {
                    monster_turn(i, g.types[k]);
                    if (n)
                        monster_turn(i, g.types[k]);
                }
            }
        }
        if (i >= PLAYERS)
            ++k;
edges:
        t->x &= 0xFE;
        if (t->x < 0x10)
            t->x = 0x10;
        if (t->x >= 0xE0)
            t->x = 0xE0;
        if (t->y >= 0xC8)
            t->y = t->y < 0xDC ? 0 : 0xC0;
    }
}

void tick(void)
{
    ++g.round_clock;
    ++g.clock;
    if (g.clock & 1) {
        if (g.things_run)
            things_turn();
    } else if (g.bubbles_run)
        bubbles_turn();
}

void get_angry(void)
{
    uint8_t n;

    if (g.angry)
        return;
    g.angry = 1;
    for (n = PLAYERS; n < g.things_n; ++n) {
        things[n].flags |= F_FAST;
        things[n].x &= 0xF8;
    }
    g.things_run = g.bubbles_run = 1;
}

void monsters_calm(void)
{
    uint8_t n;

    for (n = PLAYERS; n < g.things_n; ++n) {
        things[n].flags &= U8(~F_FAST);
        things[n].x &= 0xF8;
    }
}

static uint8_t is_water(uint8_t a) { return (a & 0x38) == A_WATER; }
static uint8_t is_fire(uint8_t a) { return (a & 0x47) == A_FIRE; }

/* What a thing stands in: 0, A_WATER or A_FIRE. */
static uint8_t stands_in(thing_t *t)
{
    uint16_t c;

    if ((t->flags & (F_ON | F_DEAD)) != F_ON || t->y < 0x10)
        return 0;
    c = cell_at(t->y, t->x);
    if (is_water(attr[c]))
        return A_WATER;
    if (is_fire(attr[c]))
        return A_FIRE;
    if (is_water(attr[c + WIDTH + 1]))
        return A_WATER;
    if (is_fire(attr[c + WIDTH + 1]) || is_fire(attr[c + WIDTH]))
        return A_FIRE;
    return 0;
}

static void colours_pass(void)
{
    uint8_t i;

    /* In the hole at the bottom a monster finds the monsters' shots in the
     * place of colours, and can die of them. */
    attr[768 + 9] = shots[0].home;
    attr[768 + 19] = shots[1].home;
    for (i = PLAYERS; i < g.things_n; ++i)
        if (stands_in(&things[i]))
            kill(&things[i]);
    for (i = 0; i < PLAYERS; ++i) {
        if (players[i].flags & P_CARRIED) {
            if (i)
                return;
            continue;
        }
        if (stands_in(&things[i]) != A_WATER)
            continue;
        if (!g.flood && !(things[i].state & K_JUMP)) {
            players[i].flags |= P_CARRIED;
            things[i].state = 0;
            things[i].phase = 0;
        }
        return;
    }
}

/* The monsters are gone: a last few seconds for the items. */
static void round_over(void)
{
    uint8_t n;

    g.over = 1;
    g.skull_reset = 1;
    g.placed = 0xFF;
    g.age_turn = 0xFF;
    items[0].y |= 3;
    items[1].y |= 3;
    g.last_round = g.round_clock;
    g.clock = 0;
    g.no_hurry = 1;
    for (n = 0; n < BUBBLES; ++n) {
        bubbles[n].kind = 0;
        bubbles[n].timer = 0x7F;
    }
    if (g.prize_kind)
        prize_start(g.prize_kind);
}

static uint8_t bonus_pass(void)
{
    uint8_t n, left = 0, a, b;

    for (n = 1; n < ITEMS; ++n)
        if (items[n].x)
            left = 1;
    if (left)
        return U8(U8(g.clock >> 8) - g.bonus_start) == 8 ? GO_NEXT_ROUND : GO_ON;
    a = players[0].taken;
    b = players[1].taken;
    points(1, a < b ? 0x5000 : 0, a < b ? 0 : 1);
    points(2, a > b ? 0x5000 : 0, a > b ? 0 : 1);
    return GO_PERFECT;
}

static uint8_t end_pass(void)
{
    uint8_t n;

    if (!g.over) {
        if (g.bonus)
            return bonus_pass();
        if (g.round == 80) {
            if (g.boss_hits && g.boss_hits < 0x80)
                return GO_ON;
            points(g.hit_by, 0, 0x10);
            players[0].flags &= U8(~P_LOST);
            players[1].flags &= U8(~P_LOST);
            g.things_run = g.bubbles_run = 0;
            return GO_WON;
        }
        g.left = 0;
        for (n = PLAYERS; n < g.things_n; ++n)
            if (things[n].flags & F_ON)
                ++g.left;
        if (g.left) {
            if (g.left == 1)
                get_angry();
            return GO_ON;
        }
        round_over();
    }
    return g.clock >= 0x177 && g.clock < 0x200 ? GO_NEXT_ROUND : GO_ON;
}

uint8_t pass(void)
{
    uint8_t n;

    if (g.game_over)
        return GO_GAME_OVER;
    if (g.umbrella) {
        --g.umbrella;
        return GO_NEXT_ROUND;
    }
    if (g.heart)
        for (n = 0; n < 8; ++n)
            g.delays[n] = 100;
    if (g.watch) {
        for (n = 0; n < 7 && !g.delays[n]; ++n)
            ;
        if (n == 7) {
            g.watch = 0;
            colours_again();
        }
    }
    boss_pass();
    if (g.skull_reset) {
        g.skull_reset = 0;
        skull.flags = 0;
        g.hurry = 0;
        g.clock = 0;
    }
    if (g.got_letter) {
        g.got_letter = 0;
        for (n = 0; n < PLAYERS; ++n)
            if (players[n].letters == 0x3F) {
                g.things_run = g.bubbles_run = 0;
                return U8(GO_LETTERS_1 + n);
            }
        if (g.letters_n < 3) {
            ++g.letters_n;
            g.special = U8((rnd_r() & 7) + 5);
        }
    }
    special_bubble_pass();
    burst_pass();
    effects_pass();
    storm_pass();
    prize_pass();
    items_pass();
    if (skull_pass())
        return GO_HURRY;
    return pass_end();
}

/* The rest of a pass. The game calls it itself after "hurry up". */
uint8_t pass_end(void)
{
    uint8_t n;

    for (n = 0; n < PLAYERS; ++n)
        if (things[n].flags & F_ON && !(players[n].flags & P_DIES)) {
            thing_t *t = monster_near(things[n].x, things[n].y);
            if (t)
                hit_player(n, t);
        }
    colours_pass();
    shots_pass();
    if (!((things[0].flags | things[1].flags) & F_ON))
        g.game_over = 1;
    return end_pass();
}

void letters_done(void)
{
    ++players[g.who].lives;
    players[g.who].letters = 0;
}
