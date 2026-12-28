/* The players: walk, jump, fall, breath, death. */
#include "rules/rules.h"

/* One step of 2 pixels to the side that t->state asks for. A wall at the feet
 * stops it, or one a row higher. While it goes up, at the start of a row, it
 * can enter below a floor. */
uint8_t walk_b, walk_c;         /* what the original has in two registers after it */

void walk(thing_t *t)
{
    uint8_t s = t->state & (K_LEFT | K_RIGHT);
    uint8_t x = t->x, y = U8(t->y + 15), phase = t->phase, low, high;
    uint16_t c;

    if (!s || s == (K_LEFT | K_RIGHT))
        return;
    walk_b = 2;
    if (s == K_LEFT) {
        walk_c = 8;
        if ((x & 7) >= 2)
            goto left;
        x -= 2;
    } else {
        x += 15;
        walk_c = x & 0xF8;
        if (((x ^ U8(x + 2)) & 0xF8) == 0)
            goto right;
        x += 2;
    }
    if (phase < 0x10)
        walk_c = phase;
    if (y >= 0x18) {
        walk_b = 0xF8;
        walk_c = 0;
    }
    c = cell_below(y, x);
    low = cells[c] & C_WALL;
    high = cells[c - WIDTH] & C_WALL;
    if (t->y & 7 || phase >= 0x10) {
        if (low || high)
            return;
    } else if (low && (!phase || high))
        return;
    if (s == K_RIGHT) {
right:
        t->x += 2;
        if (t->x >= 0xE0)
            t->x = 0xE0;
        return;
    }
left:
    t->x -= 2;
    if (t->x < 0x10)
        t->x = 0x10;
}

/* What is in the row of y, below x: 0 nothing, 1 a wall or a bubble that burst,
 * 2 a bubble to jump from. */
static uint8_t ground(uint8_t i, uint8_t y, uint8_t x, uint8_t mask)
{
    uint16_t c = cell_below(y, x);
    uint8_t v;
    bubble_t *b;

    v = cells[c] & mask;
    if (!v) {
        v = cells[c + 1];
        if (!(v & mask)) {
            if (!(x & 6))
                return 0;
            v = cells[c + 2];
            if (!(v & mask))
                return 0;
        }
    } else
        v = cells[c];
    if (v & C_WALL)
        return 1;
    if (things[i].state & K_JUMP) {
        things[i].phase = 1;
        return 2;
    }
    b = &bubbles[12 - (v & C_BUBBLE)];
    if (b->flags & F_ON) {
        b->flags = U8((b->flags & ~F_P2) | B_BURSTS | B_BURST);
        if (i)
            b->flags |= F_P2;
    }
    return 0;
}

static void fall(thing_t *t)
{
    t->phase = 0xFF;
    t->y += 2;
    if (t->y >= 0xBF)
        t->y = 2;
}

/* The end of a life, 81 turns after the hit. */
static void life_lost(uint8_t i)
{
    thing_t *t = &things[i];
    player_t *p = &players[i];

    if (p->lives-- == 0)
        t->flags &= U8(~F_ON);
    t->timer = 0x50;
    if (g.round == 80)
        g.placed = 0;
    p->flags = U8((p->flags & P_TWO) | P_SAFE | P_LOST);
    t->flags &= U8(~F_FAST);
    p->breath = 0;
    p->reach = 8;
    p->rate = 7;
    p->special = 0;
    t->state = 1;
    t->phase = 0;
    t->y = 0xA8;
    g.hurry = 0;
    g.skull_reset = 1;
    monsters_calm();
    if (i) {
        t->x = 0xD8;
        t->flags &= U8(~F_RIGHT);
    } else {
        t->x = 0x18;
        t->flags |= F_RIGHT;
    }
}

void player_turn(uint8_t i)
{
    thing_t *t = &things[i];
    player_t *p = &players[i];
    uint8_t s, right, k, y, n;

    if (p->flags & P_DIES) {
        t->pic = g.clock & 8 ? LOOK_DYING + 1 : LOOK_DYING;
        t->x &= 0xF8;
        if (--t->timer & 0x80)
            life_lost(i);
        return;
    }
    if (p->flags & P_SAFE && g.heart != 1 && --t->timer & 0x80)
        p->flags &= U8(~P_SAFE);

    k = keys[i];
    s = U8(t->state << 4);
    right = t->flags & F_RIGHT;
    if (k & K_LEFT) {
        s |= K_LEFT;
        right = 0;
    } else if (k & K_RIGHT) {
        s |= K_RIGHT;
        right = F_RIGHT;
    }
    s |= k & (K_JUMP | K_FIRE);

    /* In a jump the side stays. In its second half a turn ends the jump. */
    if (t->phase && t->phase != 0xFF) {
        n = s >> 4 & (K_LEFT | K_RIGHT);
        t->flags = U8((t->flags & ~F_RIGHT) | right);
        if (t->phase < 0x10)
            s = U8((s & ~(K_LEFT | K_RIGHT)) | n);
        else if ((s & (K_LEFT | K_RIGHT)) != n)
            t->phase = 0xFF;
        else
            goto turned;
        if (s & K_LEFT)
            right = 0;
        else if (s & K_RIGHT)
            right = F_RIGHT;
    }
turned:
    t->flags = U8((t->flags & ~F_RIGHT) | right);

    n = right ? LOOK_PLAYER : LOOK_PLAYER + 1;
    if (p->breath) {
        p->breath = U8(p->breath + 1) & p->rate;
        k = p->breath;
        n += p->rate == 3 ? (k == 2 ? 4 : 2) : (k >= 4 && k < 7 ? 4 : 2);
    } else if (!(s & K_FIRE << 4) && s & K_FIRE)
        p->breath = 1;
    t->pic = n;
    t->state = s;

    if (t->phase && t->phase < 0x80) {
        walk(t);
        n = t->phase;
        k = tab.rise[n - 1];
        t->phase = n == 0x20 ? 0xFF : U8(n + 1);
        if (t->phase >= 0x10) {
            n = ground(i, U8(t->y + 16 + k), t->x, C_WALL | C_BUBBLE);
            if (n == 2)
                return;
            if (n) {
                fall(t);
                return;
            }
        }
        t->y += k;
        if (t->y >= 0xC0)
            t->y = 0;
        return;
    }
    if (t->phase) {
        if (g.fourth == 1)
            walk(t);
    } else {
        walk(t);
        if (s & K_JUMP && !(s & K_JUMP << 4)) {
            t->phase = 1;
            p->flags &= U8(~P_CARRIED);
            return;
        }
    }
    t->y &= 0xFE;
    y = U8(t->y + 15);
    if (!ground(i, y, t->x, C_WALL)) {
        n = ground(i, U8(y + 1), t->x, C_WALL | C_BUBBLE);
        if (n == 2)
            return;
        if (n) {
            t->phase = 0;
            return;
        }
    }
    fall(t);
}

/* A player is touched by a monster, or by the boss (0). */
void hit_player(uint8_t i, thing_t *by)
{
    player_t *p = &players[i];

    if (g.heart && by) {
        kill(by);
        points(U8(i + 1), 0x1000, 0);
        return;
    }
    if (p->flags & (P_CARRIED | P_SAFE))
        return;
    p->flags |= P_DIES | P_LOST;
    things[i].timer = 0x50;
}
