/* The bubbles: 25 turns a second, on the ticks between those of the monsters. */
#include "rules/rules.h"

#define STILL 4                 /* a way that does not move */

/* A step with the air: up, right, down or left. */
static int8_t air_x(uint8_t way) { return way == 1 ? 1 : way == 3 ? -1 : 0; }
static int8_t air_y(uint8_t way) { return way == 0 ? -1 : way == 2 ? 1 : 0; }

/* The number leaves the cells. */
static void unlink(bubble_t *b)
{
    if (b->cell != NONE)
        cells[b->cell] &= U8(~C_BUBBLE);
}

static void stop(bubble_t *b)
{
    b->timer = 20;
    b->flags = U8((b->flags | B_FLOATS) & 0xBF);
    b->cell = NONE;
    players[b->flags & F_P2 ? 1 : 0].flags &= U8(~P_BLOWN);
}

/* A bubble that is blown: 8 pixels a turn, until a wall, a monster or its end. */
static void blown(bubble_t *b)
{
    uint8_t x = b->x;
    uint16_t c;
    thing_t *t;

    b->x = b->flags & F_RIGHT ? U8(x + 8) : U8(x - 8);
    t = monster_near(b->x, b->y);
    if (t) {
        b->monster = U8(t - &things[PLAYERS]);
        b->kind = 1;
        t->flags |= F_DEAD;
        stop(b);
        b->timer = g.hold;
        return;
    }
    c = cell_at(b->y, b->x);
    if ((cells[c] | cells[c + WIDTH] | cells[c + 1] | cells[c + WIDTH + 1]) & C_WALL) {
        if (b->timer < 2)
            b->flags |= B_BURSTS;
        b->x = x & 0xF8;
        stop(b);
    }
    if (b->timer >= players[b->flags & F_P2 ? 1 : 0].reach)
        stop(b);
}

/* A player starts one. */
static void blow(uint8_t i)
{
    player_t *p = &players[i];
    thing_t *t = &things[i];
    bubble_t *b = bubbles;
    uint8_t n, oldest;

    if (p->breath != 1 && !(p->breath == 2 && t->flags & F_FAST))
        return;
    if (p->flags & P_DIES || (p->rate != 3 && p->flags & P_BLOWN))
        return;
    if (p->special == 15)
        points(U8(i + 1), 0x50, 0);
    if (p->flags & P_LIGHTNING) {
        g.zap = U8(i + 1);
        return;
    }
    for (n = 0; n < BUBBLES && b->flags & F_ON; ++n)
        ++b;
    if (n == BUBBLES) {
        /* All are in use: the oldest of the empty ones goes. */
        oldest = 0;
        b = bubbles;
        for (n = 0; n < BUBBLES; ++n)
            if (!bubbles[n].kind && bubbles[n].timer > oldest) {
                b = &bubbles[n];
                oldest = b->timer;
            }
        bubble_burst(U8(b - bubbles));
    }
    b->kind = p->flags & P_CHARGED ? 3 : 0;
    b->monster = 0;
    b->flags = U8((t->flags & (F_ON | F_RIGHT)) | 0x40);
    if (i)
        b->flags |= F_P2;
    b->timer = 1;
    b->x = t->x;
    b->y = t->y;
    b->cell = NONE;
    p->flags |= P_BLOWN;
}

/* The place where the bubble is looked for. The original keeps it in registers
 * that the first player's part can change, so the second player can miss a bubble
 * or meet one that is not there. */
static uint8_t seen_x, seen_y;

/* A player beside the bubble, or in it. Returns the way that the bubble goes. */
static uint8_t meet(bubble_t *b, uint8_t i, uint8_t way)
{
    thing_t *t = &things[i];
    uint8_t ahead, right;

    if (!(t->flags & F_ON) || players[i].flags & P_DIES)
        return way;
    if (U8(t->y - 16) >= seen_y || U8(t->y + 8) < seen_y)
        return way;
    if (U8(t->x - 16) >= seen_x || U8(t->x + 15) < seen_x)
        return way;
    right = t->flags & F_RIGHT;
    if (right ? U8(t->x + 13) >= seen_x : U8(t->x - 11) < seen_x) {
        b->flags = U8((b->flags & ~F_P2) | B_BURSTS | B_BURST);
        if (i)
            b->flags |= F_P2;
        b->timer = 20;
        return way;
    }
    /* In front of its nose. */
    ahead = right ? 1 : 3;
    seen_y = U8(ahead * 2);
    if (t->state & (right ? K_RIGHT : K_LEFT)) {
        seen_x = U8(way * 2);
        b->x += U8(right ? 2 : -2);
        if (b->x < 0x10)
            b->x = 0x11;
        else if (b->x >= 0xE1)
            b->x = 0xE0;
        return way == 1 || way == 2 ? STILL : way;
    }
    if (way == ahead || !g.bubble_turn)
        return way;
    if (way == 1 || way == 3) {
        t->state = way == 1 ? K_RIGHT : K_LEFT;
        walk(t);
        seen_x = walk_c;
        seen_y = walk_b;
    } else
        seen_x = 8;
    /* The original means to put the keys back here, and takes a wrong byte.
     * So the player walks both ways for the next bubble, and cannot jump. */
    t->state = 0xFD;
    return way;
}

static void floats(bubble_t *b, uint8_t number)
{
    uint8_t way, air, x = b->x, y = b->y, n;
    uint16_t c;

    unlink(b);
    c = cell_at(y, x);
    air = way = cells[c] >> 6;
    seen_x = x;
    seen_y = y;
    way = meet(b, 0, way);
    way = meet(b, 1, way);
    b->x += air_x(way);
    b->y += air_y(way);
    if (!b->y)
        b->y = 0xB7;
    else if (b->y >= 0xC0)
        b->y = 1;
    c = cell_at(b->y, b->x);
    if ((cells[c] | cells[c + WIDTH + 1]) & C_BUBBLE) {
        /* Another one is here: a random way from the old place. */
        n = rnd_r() >> 1 & 3;
        if (n == air)
            n ^= 3;
        b->x = U8(x + air_x(n));
        b->y = U8(y + air_y(n));
        n = b->y;
        if (n >= 0xC0)
            b->y = 0;
        c = cell_at(b->y, b->x);
    } else
        c += WIDTH + 1;         /* its number is in the cell of its middle */
    cells[c] = U8((cells[c] & ~C_BUBBLE) | number);
    b->cell = c;
    if (b->x < 0x10)
        b->x = 0x11;
    else if (b->x >= 0xE1)
        b->x = 0xE0;
}

/* The bubble ends. When a player burst it there are points, and the bubbles
 * around it burst too. */
void bubble_burst(uint8_t i)
{
    bubble_t *b = &bubbles[i], *o;
    uint8_t kind = b->kind, player, row, col, n;
    uint16_t c;

    if (!(b->flags & B_FLOATS))
        return;
    unlink(b);
    n = b->flags;
    b->flags &= U8(~(F_ON | B_BURSTS | B_FLOATS));
    b->kind = 0;
    if (b->y >= 0x10 && b->y < 0xAF)
        say(EV_POP, b->x, b->y, (n & B_BURST ? 0x80 : 0) | kind);
    if (!(n & B_BURST))
        return;
    player = n & F_P2 ? 2 : 1;
    if (!g.burst_kind) {
        g.burst_kind = kind;
        g.burst_player = player;
        g.burst_x = b->x;
        g.burst_y = b->y;
    }
    if (kind >= 5) {
        players[player - 1].letters |= tab.letter_bit[kind - 5];
        g.got_letter = 1;
    }
    if (kind == 1)
        kill(&things[PLAYERS + b->monster]);
    if (b->cell != NONE) {
        c = b->cell - WIDTH - 1;
        for (row = 4; row; --row) {
            for (col = 4; col; --col, ++c) {
                /* Above the screen the original reads the last line of the
                 * floor's picture in the place of numbers. */
                if (c >= 0xFFC0)
                    n = cells[736 + (c & 31)] & C_WALL ? attr[768 + 30 + (c & 1)] & 31 : 0;
                else
                    n = cells[c] & C_BUBBLE;
                if (!n || n > BUBBLES)
                    continue;
                o = &bubbles[BUBBLES - n];
                if ((o->flags & (F_ON | B_FLOATS)) == (F_ON | B_FLOATS))
                    o->flags = U8((o->flags & ~F_P2) | B_BURSTS | B_BURST | (player == 2 ? F_P2 : 0));
            }
            c += WIDTH - 4;
        }
    }
    points(player, kind == 1 ? 0x100 : kind ? 0x10 : 1, 0);
}

/* The monster in it is free again, and fast. */
static void let_go(bubble_t *b)
{
    thing_t *t = &things[PLAYERS + b->monster];

    t->flags = U8((t->flags & ~(F_DEAD | 0x40)) | F_FAST);
    t->x = b->x & 0xF8;
    t->y = b->y & 0xF8;
    t->state = 0;
    t->phase = 0;
    unlink(b);
    b->flags &= U8(~F_ON);
}

void bubbles_turn(void)
{
    bubble_t *b = bubbles;
    uint8_t number;

    g.bubble_turn ^= 1;
    blow(0);
    blow(1);
    for (number = BUBBLES; number; --number, ++b) {
        if (!(b->flags & F_ON))
            continue;
        if (!(b->flags & B_FLOATS)) {
            blown(b);
            ++b->timer;
            continue;
        }
        if (b->flags & B_BURSTS) {
            bubble_burst(U8(BUBBLES - number));
            continue;
        }
        floats(b, number);
        g.count_turn ^= 1;
        if (g.count_turn)
            continue;
        if (!b->kind) {
            if (++b->timer & 0x80)
                bubble_burst(U8(BUBBLES - number));
        } else if (b->kind == 1 && !++b->timer)
            let_go(b);
    }
}

/* In a round of its kind, or for letters: a special bubble at every 256th tick. */
void special_bubble_pass(void)
{
    bubble_t *b;
    uint8_t n, i;

    if (!g.special || g.over || U8(g.clock) != 0x2A)
        return;
    n = 0;
    for (i = 0; i < BUBBLES; ++i)
        if (bubbles[i].kind >= 2)
            ++n;
    if (n >= (g.special < 5 ? 4 : 1))
        return;
    for (i = 0, b = bubbles; b->flags & F_ON; ++b)
        if (++i == BUBBLES)
            return;
    halt();
    if (b->flags & F_ON)
        return;
    n = g.place_turn = U8(g.place_turn + 1) & 3;
    /* The four places: at the top or the bottom, to the left or the right. The
     * cell has to be open. */
    i = n & 1 ? 10 : 0;
    if (!(cells[(n & 2 ? 0x2EA : 0x4A) + i] & C_WALL)) {
        b->x = n & 1 ? 0xA0 : 0x50;
        b->y = n & 2 ? 0xBF : 1;
        b->kind = g.special;
        b->cell = NONE;
        b->flags = F_ON | B_FLOATS;
    }
}

/* All bubbles burst, for nobody's points but in player 1's name. */
void burst_all(void)
{
    uint8_t i;

    for (i = 0; i < BUBBLES; ++i) {
        bubbles[i].cell = NONE;
        bubbles[i].flags |= B_BURSTS | B_BURST;
    }
}
