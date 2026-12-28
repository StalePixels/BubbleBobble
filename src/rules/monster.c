/* The monsters. A monster's turn comes 25 times a second, or twice in that
 * time when it is fast. */
#include "rules/rules.h"

static uint8_t target_x, target_y;      /* the player it goes for */
static uint8_t side, rise;              /* its speed: pixels a turn */
static uint8_t edges;                   /* 0: it falls from an edge and never jumps over */
static uint8_t stays;                   /* 1: no turn to the player in a fall, no jump up */

/* Bit 0: a wall in the row of cell c, below the thing. Bit 1: one in the row above. */
static uint8_t probe(uint16_t c, uint8_t x)
{
    uint8_t low = cells[c] | cells[c + 1], high = cells[c - WIDTH] | cells[c - WIDTH + 1];

    if (x & 6) {
        low |= cells[c + 2];
        high |= cells[c - WIDTH + 2];
    }
    return U8((high & C_WALL ? 2 : 0) | (low & C_WALL ? 1 : 0));
}

/* On the ground: looks for a floor to jump to, or walks a step. */
static void on_ground(thing_t *t)
{
    uint8_t n, x = t->x, y;
    uint16_t c;

    if (!stays && t->timer < (t->flags & F_FAST ? 0x2C : 0x16)) {
        c = cell_below(U8(t->y - 8), x);
        for (n = 3; n; --n) {
            if (probe(c, x) == 1) {
                if (rnd_r() == 0x2A || (t->y & 0xF8) > (target_y & 0xF8)) {
                    t->state = 12;
                    return;
                }
                break;
            }
            c -= WIDTH;
        }
    }
    y = U8(t->y + 15);
    if (t->flags & F_RIGHT) {
        n = U8(x + 15);
        if ((n ^ U8(n + side)) & 0xF8 && cells[cell_below(y, U8(n + side))] & C_WALL)
            goto turn;
        c = cell_below(U8(y + 2), x) + 2;
    } else {
        if ((x & 7) < side && cells[cell_below(y, U8(x - side))] & C_WALL)
            goto turn;
        c = cell_below(U8(y + 2), x) - 1;
    }
    /* The ground ends, and the player is not below: over the gap. */
    if (!(cells[c] & C_WALL) && (t->y & 0xF8) >= (target_y & 0xF8) && edges) {
        t->phase = 0x81;
        return;
    }
    t->x = t->flags & F_RIGHT ? U8(x + side) : U8(x - side);
    return;
turn:
    t->phase = 0;
    t->flags ^= F_RIGHT;
}

static void walker(thing_t *t)
{
    uint8_t x = t->x, n, low;
    int8_t d;

    if (t->state) {
        /* It looks around before it jumps up. */
        n = --t->state;
        if (!n)
            t->phase = 1;
        if (n == 11 || n == 5)
            t->flags ^= F_RIGHT;
        return;
    }
    if (!t->phase) {
        ++t->timer;
        n = probe(cell_below(U8(t->y + 17), x), x);
        if (n == 1) {
            on_ground(t);
            return;
        }
        t->phase = 0;
        t->y = U8(t->y + 2) & 0xFE;
        if (stays) {
            if (target_x >= x)
                t->flags |= F_RIGHT;
            else
                t->flags &= U8(~F_RIGHT);
        }
        return;
    }
    if (t->phase & 0x80) {
        /* Over a gap. A wall stops it. */
        n = U8(t->y + 15);
        if (t->flags & F_RIGHT) {
            low = U8(x + 15);
            if ((low ^ U8(low + side)) & 0xF8 && cells[cell_below(n, U8(low + side))] & C_WALL) {
                t->phase = 0;
                return;
            }
            t->x = U8(x + side);
        } else {
            if ((x & 7) < side && cells[cell_below(n, U8(x - side))] & C_WALL) {
                t->phase = 0;
                return;
            }
            t->x = U8(x - side);
        }
    }
    low = U8(t->phase - 1) & 0x7F;
    d = (int8_t)tab.leap[t->phase & 0x80 ? low + 32 : low];
    if (t->phase >= 0x11 && probe(cell_below(U8(d + 15 + t->y), t->x), t->x) == 1) {
        t->y &= 0xFE;
        t->phase = 0;
        on_ground(t);
        return;
    }
    t->y += d;
    if (low == 31)
        t->phase = 0;
    else
        ++t->phase;
}

/* The flyers: diagonals, back from walls. */
static uint8_t fx, fy, fdir;

static uint8_t row_wall(uint8_t y)
{
    uint16_t c = cell_at(y, fx);

    return (cells[c] | cells[c + 1] | (fx & 6 ? cells[c + 2] : 0)) & C_WALL;
}

static uint8_t column_wall(uint8_t x)
{
    uint16_t c = cell_at(fy, x);

    return (cells[c] | cells[c + WIDTH] | (fy & 6 ? cells[c + 2 * WIDTH] : 0)) & C_WALL;
}

static void fly_y(void)
{
    uint8_t n;

    if (fdir & F_DOWN) {
        n = U8(fy + 15);
        if ((n ^ U8(n + rise)) & 0xF8 && row_wall(U8(n + rise)))
            fdir &= U8(~F_DOWN);
        else
            fy += rise;
    } else if ((fy & 7) < rise && row_wall(U8(fy - rise)))
        fdir |= F_DOWN;
    else
        fy -= rise;
}

static void fly_x(void)
{
    uint8_t n;

    if (fdir & F_RIGHT) {
        n = U8(fx + 15);
        if ((n ^ U8(n + side)) & 0xF8 && column_wall(U8(n + side)))
            fdir &= U8(~F_RIGHT);
        else
            fx += side;
    } else if ((fx & 7) < side && column_wall(U8(fx - side)))
        fdir |= F_RIGHT;
    else
        fx -= side;
}

static void flyer(thing_t *t)
{
    fx = t->x;
    fy = t->y;
    fdir = t->flags;
    fly_y();                    /* for the direction only */
    fy = t->y;
    fly_x();
    fly_y();
    t->flags = fdir;
    t->x = fx;
    if (fy >= 0xC8)
        fy = fy < 0xDC ? 0 : 0xBE;
    t->y = fy;
}

/* The one that hops, always. */
static void hopper(thing_t *t)
{
    uint8_t n, x, near_edge = 0;
    int8_t d;

    ++t->timer;
    if (!t->phase) {
        n = probe(cell_below(U8(t->y + 17), t->x), t->x);
        if (n != 1) {
            t->y += 2;
            if (t->y >= 0xC0)
                t->y = 0;
            return;
        }
        t->state = 0;
        t->phase = 0x81;
        n = target_y & 0xF8;
        x = t->y & 0xF8;
        if (x == n) {
            if (rnd() < t->timer) {
                if (target_x < t->x)
                    t->flags &= U8(~F_RIGHT);
                else
                    t->flags |= F_RIGHT;
            }
        } else if (x > n)
            t->phase = 1;
        return;
    }
    n = U8(t->y + 15);
    x = t->x;
    if (t->flags & F_RIGHT) {
        x += 15;
        if ((x ^ U8(x + side)) & 0xF8 && cells[cell_below(n, U8(x + side))] & C_WALL)
            t->flags ^= F_RIGHT;
        else
            t->x += side;
    } else if ((x & 7) < side && cells[cell_below(n, U8(x - side))] & C_WALL)
        t->flags ^= F_RIGHT;
    else {
        t->x -= side;
        near_edge = t->x < 16;
    }
    d = (int8_t)(t->phase & 0x80 ? (t->state == 32 ? tab.hop[0] : tab.leap[32 + t->state]) : tab.hop[t->state]);
    if (!near_edge && probe(cell_below(U8(t->y + 15 + d), t->x), t->x) == 1) {
        t->phase = 0;
        return;
    }
    t->y += d;
    if (++t->state == 33)
        t->phase = 0;
}

void monster_turn(uint8_t i, uint8_t type)
{
    thing_t *t = &things[i];
    thing_t *to = &things[t->flags & F_P2 ? 1 : 0];

    target_x = U8(to->x + 8);
    target_y = to->y;
    side = rise = g.speed;
    edges = 1;
    stays = 0;
    switch (type) {
    case 0:
        walker(t);
        t->pic = LOOK_WALKER;
        break;
    case 1:
    case 5:
        if (!(t->flags & F_SHOT))
            walker(t);
        t->pic = type == 1 ? LOOK_THROWER : LOOK_DRUNK;
        break;
    case 2:
        flyer(t);
        t->pic = LOOK_FLYER;
        break;
    case 3:
        rise >>= 1;
        flyer(t);
        t->pic = LOOK_WHALE;
        return;
    case 4:
        hopper(t);
        t->pic = LOOK_HOPPER;
        if (t->y >= 0xBF)
            t->y = 0;
        break;
    case 6:
        edges = 0;
        walker(t);
        if (rnd_r() == 0x2A)
            t->flags ^= F_RIGHT;
        t->pic = LOOK_WIZARD;
        break;
    default:
        side <<= 1;
        edges = 0;
        stays = 1;
        walker(t);
        t->pic = LOOK_INVADER;
        return;
    }
    if (!(t->flags & F_RIGHT))
        ++t->pic;
}

/* A dead monster flies: up, then down through the screen, then it falls until
 * it lands and is food. */
void dead_turn(uint8_t i)
{
    thing_t *t = &things[i];
    uint8_t n, h;
    uint16_t c;

    if (!(t->flags & F_FALLS)) {
        if (g.passes & 1)
            return;
        if (++t->timer == 3)
            t->timer = 0;
        t->pic = U8(LOOK_DEAD + t->timer);
        if (t->flags & F_DOWN) {
            t->y += 8;
            if (t->y >= 0xC0)
                t->y = 0;
        } else {
            n = t->y;
            t->y -= 8;
            if (n < 8)
                t->y = 0xB8;
        }
        n = U8((t->state & 15) - 1);
        if (n & 0x80) {
            if (t->flags & F_DOWN) {
                t->flags |= F_FALLS;
                t->timer = 0;
                if (t->x < 0x10)
                    t->x = 0x10;
                if (t->x >= 0xDF)
                    t->x = 0xE0;
                t->x &= 0xF0;
                return;
            }
            t->flags |= F_DOWN;
            n = U8((rnd() & 7) + 8);
        }
        h = U8((t->state >> 4) - 1);
        if (!h)
            h = U8((rnd() & 3) + 1);
        t->state = U8(h << 4) | n;
        h <<= 3;
        t->x = t->flags & F_RIGHT ? U8(t->x + h) : U8(t->x - h);
        if (t->x < 0x10) {
            t->flags ^= F_RIGHT;
            t->x = 0x10;
        }
        if (t->x >= 0xE0) {
            t->flags ^= F_RIGHT;
            t->x = 0xE0;
        }
        return;
    }
    if (++t->timer) {
        t->pic = LOOK_DEAD;
        c = cell_below(U8(t->y + 16), t->x);
        /* It stays up until there is ground with two free rows above. */
        if (!((cells[c] | cells[c + 1]) & C_WALL)
            || (cells[c - WIDTH] | cells[c - WIDTH + 1]) & C_WALL
            || (cells[c - 2 * WIDTH] | cells[c - 2 * WIDTH + 1]) & C_WALL) {
            t->y += 2;
            return;
        }
    }
    t->state = 0;
    t->flags &= U8(~F_ON);
    food_add(t->x, t->y);
}
