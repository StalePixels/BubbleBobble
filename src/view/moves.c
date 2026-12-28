/* The sprites: everything that moves. A thing goes from place to place in a few
 * ticks, and is drawn on the way between them. */
#include <stdint.h>
#include <string.h>

#include "game/machine.h"
#include "rules/state.h"
#include "view/view.h"
#include "view/tiles.h"

/* What is followed: things, bubbles, shots, bolts, the skull. */
#define AT_BUBBLES  THINGS
#define AT_SHOTS    (AT_BUBBLES + BUBBLES)
#define AT_BOLTS    (AT_SHOTS + 2)
#define AT_SKULL    (AT_BOLTS + 2)
#define FOLLOWED    (AT_SKULL + 1)

typedef struct {
    uint8_t on;
    uint8_t x, y;               /* where it goes */
    int8_t dx, dy;              /* from where it was */
    uint8_t since;              /* ticks since it left there */
    uint8_t time;               /* ticks for the way */
} follow_t;
static follow_t follow[FOLLOWED];

#define POPS 8
typedef struct { uint8_t x, y, age; } pop_t;
static pop_t pops[POPS];
static uint8_t pop_n;
static pop_t *pop_next;        /* the place for the next one */
static uint8_t clock;

/* The first sprite is on top. Every kind has its own. */
#define S_BUBBLES   0
#define S_POPS      12
#define S_SHOTS     20
#define S_PLAYERS   24
#define S_SKULL     26
#define S_CAUGHT    27
#define S_MONSTERS  39
#define S_BIG       46

static void to(uint8_t n, uint8_t on, uint8_t x, uint8_t y, uint8_t time)
{
    follow_t *f = &follow[n];
    int16_t dx, dy;

    if (!on) {
        f->on = 0;
        return;
    }
    if (f->on && x == f->x && y == f->y) {
        if (f->since < 100)
            ++f->since;
        return;
    }
    dx = (int16_t)x - f->x;
    dy = (int16_t)y - f->y;
    f->since = 0;
    f->time = time;
    /* A jump to the other end of the screen is no way. */
    if (!f->on || dx > 40 || dx < -40 || dy > 40 || dy < -40)
        dx = dy = 0;
    f->dx = (int8_t)dx;
    f->dy = (int8_t)dy;
    f->x = x;
    f->y = y;
    f->on = 1;
}

void view_step(void)
{
    uint8_t i;
    event_t *e = events;
    pop_t *p;

    ++clock;
    for (i = 0; i < THINGS; ++i)
        to(i, things[i].flags & F_ON, things[i].x, things[i].y, things[i].flags & F_DEAD && !(things[i].flags & F_FALLS) ? 4 : 2);
    for (i = 0; i < BUBBLES; ++i)
        to(AT_BUBBLES + i, bubbles[i].flags & F_ON, bubbles[i].x, bubbles[i].y, 2);
    for (i = 0; i < 2; ++i) {
        to(AT_SHOTS + i, shots[i].flags & F_ON, shots[i].x, shots[i].y & 0xF8, 2);
        to(AT_BOLTS + i, bolts[i].flags & F_ON, bolts[i].x, bolts[i].y, 2);
    }
    to(AT_SKULL, skull.flags & F_ON, skull.x, skull.y, 1);
    for (i = events_n; i; --i, ++e)
        if (e->what == EV_POP) {
            p = pop_next;
            p->x = e->x;
            p->y = e->y;
            p->age = 1;
            if (++pop_n == POPS) {
                pop_n = 0;
                p = pops;
            } else
                ++p;
            pop_next = p;
        }
    for (i = POPS, p = pops; i; --i, ++p)
        if (p->age && ++p->age > 12)
            p->age = 0;
}

static uint8_t *to_sprite;
static uint8_t at_x, at_y;

static void place(uint8_t x, uint8_t y, uint8_t tile, uint8_t group)
{
    uint8_t *s = to_sprite;

    *s++ = x + 32;
    *s++ = y + 32;
    *s++ = group << 4 | (x >= 224);
    *s++ = 0xC0 | tile >> 1;
    *s = tile & 1 ? 0xC0 : 0x80;
    to_sprite += 5;
    if (y >= 224)
        *s |= 1;                /* below the picture: hidden by the window */
}

static void none(void)
{
    to_sprite[3] = 0x40;
    to_sprite += 5;
}

/* The place of a followed thing now. */
static uint8_t now(uint8_t n)
{
    follow_t *f = &follow[n];
    uint8_t part;

    if (!f->on)
        return 0;
    at_x = f->x;
    at_y = f->y;
    if (f->since >= f->time || (!f->dx && !f->dy))
        return 1;
    /* What is still to go, in 256ths. The picture is at the end of the way when
     * the next step comes. */
    part = (uint8_t)((uint16_t)(f->time * 6 - f->since * 6 - 6 + 5 - view_part) * 43 / f->time);
    at_x -= (int8_t)(((int16_t)f->dx * part) >> 8);
    at_y -= (int8_t)(((int16_t)f->dy * part) >> 8);
    return 1;
}

/* The picture of a monster of this type. */
static uint8_t monster_tile(uint8_t i, uint8_t pic)
{
    uint8_t t = tile_of[pic];

    switch (frames_of[pic]) {
    case 2:                     /* steps as it goes */
        return t + ((things[i].x ^ things[i].y) >> 2 & 1);
    case 3:                     /* wings and the like move always */
        return t + (clock >> 3 & 1);
    case 4:
        return t + (clock >> 2 & 3);
    }
    return t;
}

static void monster(uint8_t i)
{
    uint8_t pic = things[i].pic, group, type;

    if (!pic) {
        /* It has had no turn yet. Types 3 and 7 look the same both ways. */
        type = g.types[i - PLAYERS];
        pic = pic_of_type[type] + (things[i].flags & F_RIGHT || (type & 3) == 3 ? 0 : 1);
    }
    if (things[i].flags & F_DEAD && pic >= LOOK_DEAD) {
        place(at_x, at_y, TILE_DEAD + pic - LOOK_DEAD, 14);
        return;
    }
    group = 2 + (type_of[pic] >> 1);
    if (things[i].flags & F_FAST)
        group += 4;
    place(at_x, at_y, monster_tile(i, pic), group);
}

static void player(uint8_t i)
{
    thing_t *t = &things[i];
    uint8_t tile;

    if (!now(i)) {
        none();
        return;
    }
    if (players[i].flags & P_DIES)
        tile = TILE_DYING + (clock >> 2 & 1);
    else {
        if (players[i].flags & P_SAFE && clock & 2) {
            none();
            return;
        }
        tile = t->pic < LOOK_PLAYER ? (t->flags & F_RIGHT ? 0 : 1) : t->pic - LOOK_PLAYER;
        if (tile < 2 && t->x & 4)
            tile += TILE_WALK;
    }
    place(at_x, at_y, tile, i);
}

static uint8_t bubble_tile(bubble_t *b)
{
    if (!(b->flags & B_FLOATS))
        return b->timer < 2 ? TILE_BUBBLE : b->timer < 4 ? TILE_BUBBLE + 1 : TILE_BUBBLE + 2;
    if (b->kind >= 5)
        return TILE_LETTER + letter_tile[b->kind - 5];
    if (b->kind >= 2)
        return TILE_SPECIAL + b->kind - 2;
    if (b->kind ? b->timer >= 0xE6 : b->timer >= 0x68)
        return TILE_OLD + (clock >> 2 & 1);
    return TILE_BUBBLE + 2 + (clock >> 4 & 1);
}

/* A picture of 32x32: the boss or a prize. */
static void big(void)
{
    uint8_t x = g.prize_x << 3, y = g.prize_y << 3, t, group = 13;

    if (!g.prize_y) {
        none(); none(); none(); none();
        return;
    }
    if (g.prize_kind == 4) {
        t = TILE_BOSS;
        group = 12;
    } else
        t = g.prize_kind == 1 ? TILE_DIAMOND : TILE_FRUIT;
    place(x, y, t, group);
    place(x + 16, y, t + 1, group);
    place(x, y + 16, t + 2, group);
    place(x + 16, y + 16, t + 3, group);
}

static void burst_bubbles(void)
{
    uint8_t i;
    pop_t *p;

    for (i = POPS, p = pops; i; --i, ++p)
        if (p->age)
            place(p->x, p->y, TILE_POP + ((p->age - 1) >> 2), 10);
        else
            none();
}

void view_sprites(void)
{
    uint8_t i;
    bubble_t *b = bubbles;

    to_sprite = sprites;
    for (i = 0; i < BUBBLES; ++i, ++b)
        if (now(AT_BUBBLES + i))
            place(at_x, at_y, bubble_tile(b), 10);
        else
            none();
    burst_bubbles();
    for (i = 0; i < 2; ++i)
        if (now(AT_SHOTS + i))
            place(at_x, at_y, shots[i].kind == 8 ? TILE_BOLT + (clock >> 1 & 1) : TILE_SHOT + shots[i].pic, 11);
        else
            none();
    for (i = 0; i < 2; ++i)
        if (now(AT_BOLTS + i))
            place(at_x, at_y, TILE_BOLT + (clock >> 1 & 1), 11);
        else
            none();
    player(0);
    player(1);
    if (now(AT_SKULL))
        place(at_x, at_y, TILE_SKULL + (clock >> 3 & 1), 14);
    else
        none();
    for (i = 0, b = bubbles; i < BUBBLES; ++i, ++b)
        if (b->kind == 1 && now(AT_BUBBLES + i))
            monster(PLAYERS + b->monster);
        else
            none();
    for (i = PLAYERS; i < THINGS; ++i)
        /* A monster in a bubble is drawn with the bubble. */
        if (things[i].flags & F_DEAD && things[i].phase != 0xFF || !now(i))
            none();
        else
            monster(i);
    big();
    while (to_sprite < sprites + sizeof sprites)
        none();
}

void view_no_sprites(void)
{
    memset(sprites, 0, sizeof sprites);
    for (to_sprite = sprites; to_sprite < sprites + sizeof sprites; )
        none();
    memset(follow, 0, sizeof follow);
    memset(pops, 0, sizeof pops);
    pop_next = pops;
    pop_n = 0;
}
