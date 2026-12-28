/* What the monsters throw, the lightning that a player breathes, and the skull
 * that comes after "hurry up". */
#include "rules/rules.h"

/* pictures of a shot */
enum { SHOT_STONE, SHOT_FIRE_LEFT = 2, SHOT_FIRE_RIGHT = 4, SHOT_BOTTLE = 6, SHOT_BEAM = 10 };

static void shot_end(shot_t *s)
{
    s->flags &= U8(~F_ON);
    if (s->kind != 8)
        things[s->from].flags &= U8(~F_SHOT);
}

/* A shot in the same cell as a player. */
static void shot_hits(shot_t *s)
{
    uint8_t i;

    if (s->kind == 8)
        return;
    for (i = 0; i < PLAYERS; ++i)
        if (((things[i].x ^ s->x) & 0xF8) == 0 && ((things[i].y ^ s->y) & 0xF8) == 0
            && !(players[i].flags & (P_SAFE | P_CARRIED | P_DIES))) {
            players[i].flags |= P_DIES;
            things[i].timer = 100;
        }
}

static void aside(shot_t *s, uint8_t step)
{
    s->x = s->flags & F_RIGHT ? U8(s->x + step) : U8(s->x - step);
}

/* The four cells of the lightning burn. */
static void burns(shot_t *s, uint8_t on)
{
    uint16_t c = cell_at(s->y, s->x);
    uint8_t n;

    for (n = 0; n < 4; ++n) {
        attr[c] = on ? A_FIRE : cells[c] & C_WALL ? g.wall_attr : g.air_attr;
        c += n == 1 ? WIDTH - 1 : 1;
    }
}

static void shot_moves(shot_t *s)
{
    uint8_t n;
    uint16_t c;

    switch (s->kind) {
    case 1:                     /* a stone. It waits first, and lets the monster go at the end of its count */
        n = s->y & 7;
        if (n) {
            n = U8(n + 1) & 7;
            s->y = (s->y & 0xF8) | n;
            if (!n) {
                things[s->from].flags &= U8(~F_SHOT);
                return;
            }
            if (n < 3)
                return;
        }
        aside(s, 4);
        s->pic = U8(SHOT_STONE + (s->x & 4 ? 1 : 0));
        c = cell_at(s->y, s->x);
        if ((cells[c] | cells[c + WIDTH]) & C_WALL || s->x < 0x10 || s->x >= 0xE0) {
            shot_end(s);
            return;
        }
        break;
    case 5:                     /* a bottle: to a wall, and back to its place */
        aside(s, 8);
        s->pic = U8(SHOT_BOTTLE + (g.seen_shots >> 1 & 3));
        if (cells[cell_at(s->y, s->x)] & C_WALL) {
            if (s->flags & F_FAST) {
                shot_end(s);
                return;
            }
            s->flags ^= F_FAST | F_RIGHT;
        } else if (s->flags & F_FAST && (s->x & 0xF8) == s->home) {
            shot_end(s);
            return;
        }
        break;
    case 8:                     /* lightning. It kills by the colour of its cells */
        burns(s, 0);
        /* fall through */
    case 6:                     /* a ball of fire */
        aside(s, 8);
        s->pic = U8((s->flags & F_RIGHT ? SHOT_FIRE_RIGHT : SHOT_FIRE_LEFT) + (g.seen_shots >> 1 & 1));
        c = cell_at(s->y, s->x);
        if (s->x < 0x10 || s->x >= 0xE0 || (s->kind != 8 && cells[c] & cells[c + WIDTH] & C_WALL)) {
            shot_end(s);
            return;
        }
        if (s->kind == 8)
            burns(s, 1);
        break;
    case 7:                     /* a beam falls */
        s->y += 8;
        if (s->y >= 0xC0) {
            shot_end(s);
            return;
        }
        s->pic = U8(SHOT_BEAM + (g.seen_shots >> 1 & 1));
        break;
    default:
        s->kind = 0;
        return;
    }
    shot_hits(s);
}

/* One random monster looks at player i, and throws. */
static void shot_starts(shot_t *s, uint8_t i)
{
    uint8_t n, type;
    thing_t *t;

    if (!(things[i].flags & F_ON) || players[i].flags & P_DIES)
        return;
    n = rnd() & 7;
    if (!n || --n > U8(g.things_n - 3))
        return;
    type = g.types[n];
    if ((type != 1 && type < 5) || g.delays[n])
        return;
    t = &things[PLAYERS + n];
    s->from = U8(PLAYERS + n);
    if ((t->flags & (F_ON | F_DEAD | F_SHOT)) != F_ON || t->phase || t->y & 7)
        return;
    if (type != 7 && (t->y ^ things[i].y) & 0xF8)
        return;
    s->kind = type;
    t->flags |= F_SHOT;
    s->flags = U8((t->flags & F_RIGHT) | F_ON | 0x40);
    s->y = (t->y & 0xF8) | 1;
    s->x = t->x;
    s->home = t->x & 0xF8;
}

/* On every other tick. */
void shots_pass(void)
{
    uint8_t n;
    shot_t *s;

    if (g.seen_shots == U8(g.clock))
        return;
    g.seen_shots = U8(g.clock);
    g.shot_turn ^= 1;
    if (!g.shot_turn)
        return;
    for (n = 0; n < 2; ++n) {
        s = &shots[n];
        if (s->flags & F_ON) {
            shot_moves(s);
            continue;
        }
        shot_starts(s, 0);
        if (!(s->flags & F_ON))
            shot_starts(s, 1);
    }
}

/* A player breathes lightning. The second shot gives its place to it. */
static void zap(void)
{
    uint8_t i = U8(g.zap - 1), y;
    shot_t *s = shots;

    if (!g.zap)
        return;
    g.zap = 0;
    if (s->flags & F_ON) {
        ++s;
        if (s->flags & F_ON) {
            if (s->kind == 8)
                return;
            shot_end(s);
        }
    }
    y = things[i].y & 0xF8;
    if (y < 0x10 || y >= 0xB2)
        return;
    s->y = y;
    s->kind = 8;
    s->x = things[i].x & 0xF8;
    s->flags = U8(things[i].flags & (F_ON | F_RIGHT));
    if (i)
        s->flags |= F_P2;
}

/* The skull. It rests for 256 passes, then goes 15 steps along one axis. */
static void skull_to(void)
{
    do
        g.target_turn ^= 1;
    while (!(things[g.target_turn].flags & F_ON) && things[g.target_turn ^ 1].flags & F_ON);
}

static uint8_t skull_step(uint8_t to, uint8_t at)
{
    uint8_t d = U8(to - at);

    at = to < at ? U8(at - 8) : U8(at + 8);
    if (d & 0x80)
        d = U8(-d);
    if (d < 8)
        g.skull_moves = 0;
    return at;
}

static void skull_turn(void)
{
    if (!g.skull_moves) {
        if (!++g.skull_wait) {
            g.skull_half ^= 1;
            if (!g.skull_half) {
                skull.flags |= F_ON;
                g.skull_moves = 1;
                skull.timer = U8(skull.timer << 1 | skull.timer >> 7);
                if (skull.timer & 1)
                    skull.timer = 0x40;
                g.skull_count = skull.timer;
                g.skull_axis ^= 1;
                return;
            }
        }
        skull.flags |= F_ON;
        halt();
        return;
    }
    --g.skull_count;
    g.skull_steps = U8(g.skull_steps + 1) & 15;
    if (!g.skull_steps) {
        g.skull_moves = 0;
        return;
    }
    if (g.skull_axis)
        skull.x = skull_step(things[g.target_turn].x, skull.x);
    else
        skull.y = skull_step(things[g.target_turn].y, skull.y);
    halt();
}

/* "Hurry up", then the skull. Returns 1 when the text has to be shown. */
uint8_t skull_pass(void)
{
    if (g.round == 80 || g.clock <= g.limit || g.no_hurry)
        return 0;
    if (!g.hurry) {
        g.things_run = g.bubbles_run = 0;
        g.hurry = 1;
        return 1;
    }
    if (g.clock > g.limit + 500)
        skull_turn();
    return 0;
}

void hurry_done(void)
{
    g.skull_moves = 0;
    g.skull_wait = 0;
    skull.x = 0x18;
    skull.y = 0xA8;
    skull.timer = 2;
    skull_to();                 /* the text goes over the screen twice, and each time chooses */
    skull_to();
    g.things_run = g.bubbles_run = 1;
    get_angry();
}

/* The lightning of special bubbles: across the screen, 8 pixels at a time. */
static uint8_t near15(uint8_t at, uint8_t of)
{
    at = U8((at & 0xF8) - 15);
    of &= 0xF8;
    return at < of && U8(at + 30) >= of;
}

static void bolt_moves(thing_t *b)
{
    thing_t *t, *hit = 0;
    uint8_t n, x, player = b->flags & F_P2 ? 2 : 1;

    if (!(b->flags & F_ON))
        return;
    if (g.round == 80) {
        /* It stays where it hits the boss, and hits again. */
        x = b->x >> 3;
        n = U8((b->y >> 3) - g.prize_y);
        if ((x == g.prize_x || U8(x + 3) == g.prize_x) && n >= 0xFD) {
            --g.boss_hits;
            g.hit_by = player;
            points(player, 0x100, 0);
            return;
        }
    } else
        for (t = &things[PLAYERS]; t < &things[g.things_n]; ++t)
            if (t->flags & F_ON && near15(b->y, t->y) && near15(b->x, t->x))
                hit = t;
    b->x = b->flags & F_RIGHT ? U8(b->x + 8) : U8(b->x - 8);
    if (b->x < 0x0F || b->x >= 0xE7) {
        b->flags &= U8(~F_ON);
        return;
    }
    if (hit) {
        kill(hit);
        g.hit_by = player;
        points(player, 0x100, 0);
    }
}

/* The effects of special bubbles. Each has its part here. */
static void wave_step(void);
static void fire_step(void);

void effects_pass(void)
{
    zap();
    if (g.seen_effects == U8(g.clock))
        return;
    g.seen_effects = U8(g.clock);
    g.effect_turn ^= 1;
    if (!g.effect_turn)
        return;
    if (g.fire)
        ++g.fire;
    if (g.round == 80 || g.special == 3) {
        bolt_moves(&bolts[0]);
        bolt_moves(&bolts[1]);
    } else if (g.special == 2)
        wave_step();
    else if (g.special == 4)
        fire_step();
}

/* Water. Its head takes the free cell below, or goes to the side. */
static uint8_t wave_to(uint16_t c)
{
    uint8_t n, i, out;

    if (cells[c & (CELLS - 1)] & C_WALL)
        return 0;
    for (n = TRAIL - 1; n; --n)
        g.trail[n] = g.trail[n - 1];
    g.trail[0] = c;
    out = c >= 768;
    if (!out)
        attr[c] = 0x2D;
    c = g.trail[TRAIL - 1];
    if (c >= 768) {
        g.wave = 0;
        out = 1;
    } else
        attr[c] = (g.air_attr & 7) | 0x40;
    if (out) {
        players[0].flags &= U8(~P_CARRIED);
        players[1].flags &= U8(~P_CARRIED);
    }
    c = g.trail[1];
    for (i = 0; i < PLAYERS; ++i)
        if (players[i].flags & P_CARRIED) {
            things[i].x = U8(c << 3);
            things[i].y = U8((U8(c >> 2) & 0xF8) - 8);
        }
    return 1;
}

static void wave_step(void)
{
    uint16_t c = g.trail[0];

    if (!g.wave || g.seen_water == U8(g.clock))
        return;
    g.seen_water = U8(g.clock);
    if (wave_to(c + WIDTH))
        return;
    if (!wave_to(g.wave_dir & 1 ? c + 1 : c - 1))
        g.wave_dir ^= 1;
}

static void wave_start(uint16_t c)
{
    uint8_t n;

    g.wave_dir = rnd_r();
    for (n = 22; cells[c & (CELLS - 1)] & C_WALL; c += WIDTH)
        if (!--n)
            return;
    g.wave = 1;
    for (n = 0; n < TRAIL - 1; ++n)
        g.trail[n] = c;
}

/* Fire. g.fire is 1 and up while the drop falls, then 0x2A to 0xFA. */
static uint8_t fire_side(int8_t step)
{
    uint8_t n;
    uint16_t c = g.fire_cell;

    for (n = 0; n < 4; ++n) {
        c += step;
        if (!(cells[c + WIDTH] & C_WALL) || cells[c] & C_WALL)
            break;
    }
    return n;
}

static void fire_step(void)
{
    uint8_t n;
    uint16_t c;

    if (!g.fire)
        return;
    n = U8(g.fire + 1);
    if (n < 0x20) {
        c = cell_at(g.fire_y, g.fire_x);
        if (!(cells[c] & C_WALL) && cells[c + WIDTH] & C_WALL) {
            g.fire_cell = c;
            n = fire_side(-1);
            g.fire_n = U8(n + 1 + fire_side(1));
            g.fire_cell -= n;
            g.fire = 0x2A;
            return;
        }
        g.fire_y += 8;
        if (g.fire_y >= 0xBF)
            g.fire = 0;
        return;
    }
    g.fire = n;
    c = g.fire_cell;
    if (n >= 0xFA) {
        g.fire = 0;
        for (n = g.fire_n; n; --n)
            attr[c++] = g.air_attr | 0x40;
        return;
    }
    for (n = g.fire_n; n; --n)
        attr[c++] = A_FIRE;
}

/* A special bubble burst: its effect starts. */
void burst_pass(void)
{
    thing_t *b;
    uint8_t i, kind = g.burst_kind;

    g.bubbles_run = 1;
    g.burst_kind = 0;
    if (!kind)
        return;
    i = U8(g.burst_player - 1);
    switch (kind) {
    case 2:
        if (g.wave || g.flood)
            break;
        wave_start(cell_at(U8(g.burst_y + 9), U8(g.burst_x + 8)));
        break;
    case 3:
        b = bolts;
        if (b->flags & F_ON) {
            ++b;
            if (b->flags & F_ON)
                break;
        }
        b->x = g.burst_x & 0xF8;
        b->y = g.burst_y & 0xF8;
        b->flags = U8((things[i].flags & F_RIGHT) ^ F_RIGHT) | F_ON;
        if (i)
            b->flags |= F_P2;
        break;
    case 4:
        if (g.fire)
            break;
        g.fire = 1;
        g.fire_x = U8(g.burst_x + 8) & 0xF8;
        g.fire_y = U8(g.burst_y + 15) & 0xF8;
        break;
    }
}
