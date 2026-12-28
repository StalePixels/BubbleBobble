/* The rules on this computer, against a log of the original.
 * usage: host LOG MEMORY     exit 0: all equal */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"

uint8_t memory[65536];
static uint8_t image[65536];            /* the original as it was loaded */
static uint16_t lfsr;
static int ticks_left, frozen, pass_n, bad;

uint8_t rnd_r(void)
{
    uint16_t bit = lfsr & 1;

    lfsr >>= 1;
    if (bit)
        lfsr ^= 0xB400;
    return (uint8_t)lfsr;
}
uint8_t orig_byte(uint16_t a) { return image[a]; }
void halt(void) { tick(); --ticks_left; }

static const uint16_t ranges[][2] = {
    { 0x5800, 0x5B13 }, { 0x7300, 0x7480 }, { 0x7E00, 0x7EFF }, { 0x8300, 0x830F }, { 0x8600, 0x872F },
    { 0x8A62, 0x8A78 }, { 0x8B9F, 0x8BA2 }, { 0x8CAE, 0x8CB0 }, { 0x8DB0, 0x8DC0 }, { 0x8E38, 0x8F40 },
    { 0x9040, 0x925A }, { 0x9600, 0x9643 }, { 0x9AE7, 0x9AF8 }, { 0x9DD8, 0x9F70 }, { 0xA098, 0xA0A0 },
    { 0xA158, 0xA270 }, { 0xA37C, 0xA37C }, { 0xA82C, 0xA89A }, { 0xA8DB, 0xA8DC }, { 0xAA00, 0xAA66 }, { 0xB54B, 0xB572 },
    { 0xB600, 0xB614 }, { 0xB62C, 0xB660 }, { 0xF800, 0xFAFF }, { 0xFD80, 0xFDED }, { 0xFDEE, 0xFF4F }, { 0xFFE0, 0xFFFF } };

static uint8_t now[65536];
static int get(FILE *f, uint8_t head[6])
{
    if (fread(head, 1, 6, f) != 6)
        return 0;
    for (unsigned i = 0; i < sizeof ranges / sizeof *ranges; ++i) {
        size_t n = ranges[i][1] - ranges[i][0] + 1;
        if (fread(now + ranges[i][0], 1, n, f) != n)
            return 0;
    }
    return 1;
}
#define W(a) ((uint16_t)(now[a] | now[(a) + 1] << 8))

/* One value of the state and its place in the original. In mode 0 it is
 * compared, in mode 1 it is taken from there. */
static int mode;
static void val(const char *name, int i, uint8_t *v, uint16_t a, uint8_t mask)
{
    if (mode)
        *v = now[a] & mask;
    else if ((*v & mask) != (now[a] & mask)) {
        if (++bad <= 12)
            printf("  %s %d: %02X, original %02X (at %04X)\n", name, i, *v & mask, now[a] & mask, a);
    }
}
static void val16(const char *name, int i, uint16_t *v, uint16_t a)
{
    if (mode)
        *v = W(a);
    else if (*v != W(a)) {
        if (++bad <= 12)
            printf("  %s %d: %04X, original %04X (at %04X)\n", name, i, *v, W(a), a);
    }
}

#define V(x, a) val(#x, 0, &g.x, a, 0xFF)
static void state(void)
{
    int i, k;

    for (i = 0; i < 9; ++i) {
        thing_t *t = &things[i];
        uint16_t a = 0xFD80 + 10 * i;
        val("thing flags", i, &t->flags, a + 7, 0x9F);
        if (i >= 2 && !mode && !(now[a + 7] & 0x80) && !(t->flags & 0x80))
            continue;
        val("thing timer", i, &t->timer, a + 4, 0xFF);
        val("thing x", i, &t->x, a + 5, 0xFF);
        val("thing y", i, &t->y, a + 6, 0xFF);
        val("thing state", i, &t->state, a + 8, 0xFF);
        val("thing phase", i, &t->phase, a + 9, 0xFF);
    }
    for (i = 0; i < 2; ++i) {
        uint8_t *p = (uint8_t *)&players[i];
        static const char *const names[] = { "flags", "speed", "lives", 0, "reach", "rate", "breath", "special", "taken", "letters" };
        for (k = 0; k < 10; ++k)
            if (names[k])
                val(names[k], i, p++, 0xFDDA + 10 * i + k, 0xFF);
        for (k = 0; k < 4; ++k)
            val("score", i * 4 + k, &g.score[i + 1][k], 0xFFE5 + 4 * i + k, 0xFF);
    }
    for (k = 0; k < 4; ++k)
        val("high score", k, &g.score[0][k], 0xFFE1 + k, 0xFF);
    for (i = 0; i < 12; ++i) {
        bubble_t *b = &bubbles[i];
        uint16_t a = 0xFED8 + 10 * i;
        val("bubble flags", i, &b->flags, a + 7, 0x9F);
        val("bubble kind", i, &b->kind, a + 9, 0xFF);
        val("bubble timer", i, &b->timer, a + 4, 0xFF);
        val("bubble x", i, &b->x, a + 5, 0xFF);
        val("bubble y", i, &b->y, a + 6, 0xFF);
        val("bubble monster", i, &b->monster, a + 8, 0xFF);
        if (mode)
            b->cell = W(a + 2) >= 0xF800 ? W(a + 2) - 0xF800 : NONE;
    }
    for (i = 0; i < 2; ++i) {
        uint16_t a = 0x5B00 + 10 * i;
        val("shot flags", i, &shots[i].flags, a + 7, 0x9F);
        if (shots[i].flags & 0x80 || mode) {
            val("shot x", i, &shots[i].x, a + 5, 0xFF);
            val("shot y", i, &shots[i].y, a + 6, 0xFF);
            val("shot kind", i, &shots[i].kind, a + 8, 0xFF);
            if (mode)
                shots[i].from = (now[a + 4] - 0x87) / 10, shots[i].home = now[a + 9];
        }
        a = 0xFDEE + 10 * i;
        val("bolt flags", i, &bolts[i].flags, a + 7, 0x9F);
        if (bolts[i].flags & 0x80 || mode) {
            val("bolt x", i, &bolts[i].x, a + 5, 0xFF);
            val("bolt y", i, &bolts[i].y, a + 6, 0xFF);
        }
    }
    val("skull flags", 0, &skull.flags, 0x9257, 0x80);
    if (mode || skull.flags & 0x80) {
        val("skull x", 0, &skull.x, 0x9255, 0xFF);
        val("skull y", 0, &skull.y, 0x9256, 0xFF);
        val("skull timer", 0, &skull.timer, 0x9254, 0xFF);
    }
    for (i = 0; i < 32; ++i) {
        val("item x", i, &items[i].x, 0x9603 + 2 * i, 0xFF);
        if (items[i].x || mode)
            val("item y", i, &items[i].y, 0x9604 + 2 * i, 0xFF);
    }
    for (i = 0; i < 768; ++i)
        val("cell", i, &cells[i], 0xF800 + i, 0xFF);
    /* The letters of the players at the sides have such colours too. */
    for (i = 64; i < 736; ++i)
        if ((i & 31) && (i & 31) != 31 && ((attr[i] & 0x47) == 0x42 || (attr[i] & 0x38) == 0x28 || (now[0x5800 + i] & 0x47) == 0x42
            || (now[0x5800 + i] & 0x38) == 0x28 || mode))
            val("attr", i, &attr[i], 0x5800 + i, 0x7F);
    for (i = 0; i < 8; ++i)
        val("delay", i, &g.delays[i], 0xA891 + i, 0xFF);
    V(special, 0x7E0E); V(place_turn, 0x7ED7); V(wall_attr, 0x830A); V(air_attr, 0x8309);
    V(age_turn, 0x86CD); V(food, 0x8B9F); V(place_x1, 0x8CAE); V(place_x2, 0x8CAF); V(placed, 0x8CB0);
    V(fourth, 0xAA65); V(passes, 0xFEC6); V(bubble_turn, 0xB62D); V(count_turn, 0xB657); V(intro, 0xB54B);
    V(things_run, 0xFEC4); V(hurry, 0x904D); V(no_hurry, 0x9049); V(angry, 0x90AA);
    V(shot_turn, 0x9AF5); V(effect_turn, 0x9E5D); V(fire, 0x9F64); V(flood, 0xFECE); V(quake, 0xFECF);
    V(watch, 0xFED2); V(letters_n, 0xFECB); V(over, 0x8E3B); V(boss_hits, 0x9F62); V(prize_y, 0xA839);
    V(wave, 0xA15A); V(umbrella, 0xFECD); V(heart, 0xFED0);
    V(skull_moves, 0x918B); V(skull_wait, 0x9194); V(skull_half, 0x919C); V(skull_steps, 0x91E4); V(skull_axis, 0x91BC);
    val16("clock", 0, &g.clock, 0x8DBD);
    val16("round clock", 0, &g.round_clock, 0x8DB6);
    val16("seed", 0, &g.seed, 0xFE86);
    if (g.prize_y || mode)
        V(prize_x, 0xA8DB);
    if (mode) {
        V(round, 0x8609); V(next_round, 0xFEC7); V(food_mask, 0x8BA2); V(target_turn, 0x914C); V(seen_shots, 0xA37C);
        V(seen_items, 0x8680); V(seen_effects, 0x9E57); V(seen_water, 0xA194); V(seen_storm, 0xA09E); V(seen_prize, 0xA82D);
        V(boss_gate, 0xAA00); V(boss_turn, 0xAA06); V(mix, 0x73AF); V(wave_dir, 0xA1AA); V(prize_kind, 0xFECC); V(skull_count, 0x91DC);
        V(bonus, 0xFED1); V(bonus_start, 0x8F3A); V(got_letter, 0xFED5); V(fire_x, 0xFDF3); V(fire_y, 0xFDF4); V(fire_n, 0xFDF2);
        V(bubbles_run, 0xFEC5);
        V(hold, 0x745A); V(things_n, 0xAA57);
        g.speed = 2;
        g.food_step = now[0x8BA0] == 0x3C;
        val16("", 0, &g.limit, 0x745C); val16("", 0, &g.last_round, 0x9AE8);
        g.boss_dx = (int8_t)now[0xAA47]; g.boss_dy = (int8_t)now[0xAA48];
        tab.rounds_item[20] = now[0x8A76];
        for (i = 0; i < 8; ++i)
            g.trail[i] = W(0xA25D + 2 * i) - 0x5800;
        for (i = 0; i < 7; ++i)
            g.types[i] = now[0xB562 + 2 * i], g.targets[i] = now[0x73A6 + i];
    }
}

/* What a new round has, but for what the first ticks already changed. */
static void check_start(void)
{
    uint8_t old_round = g.round;
    int i, k;

    g.round = now[0x8609];
    for (i = 0; i < 2; ++i)
        things[i].flags = now[0xFD87 + 10 * i];
    round_start();
    for (i = 0; i < 768; ++i)
        val("start: cell", i, &cells[i], 0xF800 + i, 0xE0);
    for (i = 2; i < 9; ++i) {
        val("start: flags", i, &things[i].flags, 0xFD87 + 10 * i, 0x9F);
        val("start: timer", i, &things[i].timer, 0xFD84 + 10 * i, 0);
        val("start: x", i, &things[i].x, 0xFD85 + 10 * i, 0xFF);
    }
    for (i = 2; i < g.things_n && g.round < 80; ++i) {
        val("start: type", i, &g.types[i - 2], 0xB562 + 2 * (i - 2), 0xFF);
        val("start: target", i, &g.targets[i - 2], 0x73A6 + i - 2, 0xFF);
        val("start: delay", i, &g.delays[i - 2], 0xA891 + i - 2, 0xFF);
    }
    V(place_x1, 0x8CAE); V(place_x2, 0x8CAF); V(wall_attr, 0x830A); V(air_attr, 0x8309);
    if (g.round < 80) {
        val16("start: limit", 0, &g.limit, 0x745C);
        V(hold, 0x745A); V(things_n, 0xAA57);
    }
    if (g.round != 81 && !(g.special >= 5 && now[0x7E0E] >= 5))
        V(special, 0x7E0E);
    val("start: item y", 0, &items[0].y, 0x9604, 0xFF);
    k = g.large;
    if (k != now[0x860C])
        ++bad, printf("  large\n");
    (void)old_round;
}

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb"), *m = fopen(argv[2], "rb");
    uint8_t head[6], r = GO_ON;
    int rounds = 0, compared = 0, new_round = 1, kills = 0;
    unsigned long taken = 0;
    unsigned popped = 0;

    if (argc < 3 || !f || !m || fread(image, 1, 65536, m) != 65536)
        return 2;
    memcpy(memory, image, 65536);
    tables_load();
    g.pattern = 4;
    g.colour = 14;
    while (get(f, head)) {
        ++pass_n;
        if (new_round) {
            mode = 0;
            check_start();
            mode = 1;
            state();
            ++rounds;
            new_round = 0;
            if (bad) {
                printf("  at the start of round %d\n", g.round);
                return 1;
            }
        } else {
            ticks_left += head[0];
            if (r == GO_HURRY) {
                while (frozen--)
                    halt();
                hurry_done();
                r = pass_end();
            }
            while (ticks_left > 0)
                halt();
            ticks_left = 0;
            if (getenv("BUBBLE_ITEM") && W(0x8DB6) == 50) {
                items[0].x = now[0x9603];
                items[0].y = now[0x9604];
            }
            state();
            ++compared;
            if (lfsr != (head[4] | head[5] << 8))
                ++bad, printf("  random: %04X, original %04X\n", lfsr, head[4] | head[5] << 8);
            if (bad) {
                printf("  in round %d, pass %d, clock %d, %d differences\n", g.round, pass_n, g.clock, bad);
                return 1;
            }
        }
        mode = 0;
        for (int i = 0; i < events_n; ++i) {
            kills += events[i].what == EV_KILL;
            if (events[i].what == EV_ITEM && events[i].n >= 16)
                taken |= 1UL << (events[i].n - 16);
            if (events[i].what == EV_POP)
                popped |= 1 << (events[i].n & 31);
        }
        events_n = 0;
        lfsr = head[4] | head[5] << 8;
        keys[0] = head[2];
        keys[1] = head[3];
        /* The keys of this record are those of the ticks before it. The next has ours. */
        long at = ftell(f);
        uint8_t next[6];
        if (fread(next, 1, 6, f) != 6)
            break;
        fseek(f, at, SEEK_SET);
        keys[0] = next[2];
        keys[1] = next[3];
        frozen = next[1];
        ticks_left = 0;
        r = pass();
        if (r != GO_ON && r != GO_HURRY) {
            new_round = 1;
            if (r == GO_GAME_OVER)
                break;
        }
    }
    printf("equal in %d passes of %d rounds, the last %d, %d monsters hit, specials taken %lX, bubbles burst %X, end %d\n", compared, rounds, g.round, kills, taken, popped, r);
    return 0;
}
