/* The items: food, and the special one of the round. */
#include "rules/rules.h"

/* A dead monster turns into food at x, y. */
void food_add(uint8_t x, uint8_t y)
{
    uint8_t i;

    g.food = U8(g.food + g.food_step) & g.food_mask;
    for (i = 2; i < ITEMS; ++i)
        if (!items[i].x) {
            items[i].x = (x & 0xF0) | g.food;
            items[i].y = (y & 0xF8) | 1;
            return;
        }
}

/* The place of a kind in a part of the table of rounds, or `n`. */
static uint8_t find(uint8_t what, uint8_t at, uint8_t n)
{
    uint8_t i;

    for (i = 0; i < n; ++i)
        if (tab.rounds_item[at + i] == what)
            return i;
    return n;
}

/* Two items come when it is their time: food at 512 ticks, better food after a
 * fast round, and the special one at 1024. */
static void place(void)
{
    uint8_t time = U8(g.round_clock >> 8), kind;

    if (g.round < 80 && time != 4) {
        if (time != 2 || g.placed & 2)
            return;
        g.placed |= 2;
        time = U8(g.last_round >> 8);
        kind = time >= 12 ? 0 : time ? U8(12 - time) : 11;
        items[1].x = g.place_x2 | kind;
        return;
    }
    if (g.round == 80)
        g.placed = 0;
    if (g.placed & 1)
        return;
    g.placed |= 1;
    if (g.round == 80)
        kind = 13;
    else if (g.round == 81)
        kind = 12;
    else if (find(g.round, 0, 16) < 15) {
        kind = U8((rnd_r() & 3) + 2);
        if (kind == 2)
            kind = 3;
    } else {
        kind = rnd_r() & 15;
        if (find(kind, 16, 6) < 5)
            kind = 0;
    }
    if (kind == 6)
        tab.rounds_item[20] = 6;        /* one umbrella a game */
    if (kind == 7 && g.special == 2)
        kind = 14;
    items[0].x = g.place_x1 | kind;
}

/* The colours of the item's cells: its own ink, or its air again. */
static void cells_ink(uint8_t x, uint8_t y, uint8_t ink)
{
    uint16_t c = cell_at(y, x);
    uint8_t n;

    for (n = 0; n < 4; ++n) {
        if (ink != 0xFF)
            attr[c] = (attr[c] & 0x38) | ink;
        else
            attr[c] = cells[c] & C_WALL ? g.wall_attr : g.air_attr;
        c += n == 1 ? WIDTH - 1 : 1;
    }
}

static void special_taken(uint8_t i, uint8_t kind)
{
    player_t *p = &players[i];
    uint8_t n;

    p->special = kind;
    switch (kind) {
    case 2:
        p->reach = 16;
        /* fall through */
    case 0:
        p->rate = 3;
        break;
    case 1:
        p->reach = 16;
        break;
    case 3:
        g.prize_kind = 1;
        break;
    case 4:
    case 5:
        g.prize_kind = 3;
        break;
    case 6:
        n = rnd() & 3;
        g.umbrella = U8((n < 2 ? 0 : n - 1) * 2 + 3);
        say(EV_FLASH, 0, 0, 0);
        for (n = 0; n < 5; ++n) {
            halt();
            halt();
        }
        colours_again();
        break;
    case 7:
        g.flood = 1;
        g.no_hurry = 1;
        g.wall_attr = g.air_attr = 0x2F;
        goto same_food;
    case 8:
        g.quake = 1;
        goto same_food;
    case 9:
        p->flags |= P_LIGHTNING;
same_food:
        g.food = 9;
        g.food_step = 0;
        g.food_mask = 0xFF;
        break;
    case 10:
        g.heart = 1;
        players[0].flags |= P_SAFE;
        players[1].flags |= P_SAFE;
        things[0].flags |= F_FAST;
        things[1].flags |= F_FAST;
        goto still;
    case 11:
        g.watch = 1;
still:
        for (n = 0; n < 8; ++n)
            g.delays[n] = 0xFF;
        g.clock = 0;
        break;
    case 12:
        bonus_start();
        break;
    case 13:
        players[0].flags |= P_CHARGED;
        players[1].flags |= P_CHARGED;
        break;
    case 14:
        things[i].flags |= F_FAST;
        p->speed = 3;
        break;
    }
}

/* Player i at the item. The x of the item has the high bit of its kind. */
static void touch(uint8_t i, item_t *it, uint8_t special)
{
    thing_t *t = &things[i];
    uint8_t x = it->x & 0xF8, y = it->y & 0xF8, kind;

    if (!(t->flags & F_ON) || x >= U8(t->x + 15) || U8(x + 15) < t->x
        || y >= U8(t->y + 15) || U8(y + 15) < t->y)
        return;
    if (players[i].flags & P_CHARGED)
        return;
    ++players[i].taken;
    kind = it->x & 15;
    say(EV_ITEM, it->x & 0xF0, y, special ? U8(kind + 16) : kind);
    if (!g.flood)
        cells_ink(it->x & 0xF0, y, 0xFF);
    it->x = 0;
    points(U8(i + 1), tab.item_points[kind << 1] | (uint16_t)tab.item_points[(kind << 1) + 1] << 8, 0);
    if (special)
        special_taken(i, kind);
}

static void item(uint8_t n)
{
    item_t *it = &items[n];
    uint8_t ink, age;

    touch(1, it, !n);
    if (!it->x)
        return;
    touch(0, it, !n);
    if (!it->x)
        return;
    if (!g.age_turn && !g.bonus) {
        age = U8(it->y + 1) & 7;
        if (age == 4) {
            if (!g.flood)
                cells_ink(it->x & 0xF0, it->y & 0xF8, 0xFF);
            it->x = 0;
            return;
        }
        it->y = (it->y & 0xF8) | age;
    }
    if (g.flood || g.quake)
        return;
    ink = tab.item_colour[n ? (it->x & 15) + 16 : it->x & 15];
    if (ink & 0x80)
        ink = rnd_r() & 7;
    cells_ink(it->x & 0xF0, it->y & 0xF8, ink);
}

void items_pass(void)
{
    uint8_t n;

    place();
    if (!((players[0].flags | players[1].flags) & P_CARRIED)) {
        if (g.seen_items == U8(g.round_clock))
            return;
        g.seen_items = U8(g.round_clock);
        ++g.age_turn;
    }
    for (n = 1; n < ITEMS; ++n)
        if (items[n].x)
            item(n);
    if (items[0].x)
        item(0);
}

/* The bonus: diamonds wherever a thing of 2x2 cells has room, 7 x 6 places. */
void bonus_start(void)
{
    uint8_t row, col, n = 1, r, k, first = g.round == 81 ? 0 : 1;
    uint16_t at = 0x84, c;

    g.things_run = g.bubbles_run = 0;
    for (r = 0; r < 2; ++r) {
        shots[r].flags = 0;
        bolts[r].flags = 0;
    }
    players[0].taken = players[1].taken = 0;
    g.bonus = 1;
    g.no_hurry = 1;
    g.bonus_start = U8(g.clock >> 8);
    for (r = PLAYERS; r < THINGS; ++r)
        things[r].flags &= U8(~F_ON);
    for (r = 0; r < BUBBLES; ++r)
        bubbles[r].flags &= U8(~F_ON);
    colours_again();
    for (row = 0; row < 6; ++row, at += 0x44)
        for (col = 0; col < 7; ++col, at += 4) {
            for (r = 0; r < 3; ++r) {
                c = at - 1 + (r ? (r - 1) * WIDTH : first ? -WIDTH : 0);
                for (k = 0; k < 3; ++k)
                    if (cells[c + k] & C_WALL)
                        goto no_room;
            }
            items[n].x = U8((col + 1) << 5) | (g.round == 81 ? 9 : 1);
            items[n].y = U8(row * 24 + 32);
            if (++n == ITEMS)
                return;
no_room:    ;
        }
    g.things_run = g.bubbles_run = 1;
}
