/* Replays the calls that rules.lua wrote. usage: replay CALLS MEMORY, or replay size */
#include <stdio.h>
#include <string.h>
#include "rules/rules.h"

uint8_t memory[65536];
static uint8_t randoms[256];
static int n_random, at_random;
uint8_t rnd_r(void) { return at_random < n_random ? randoms[at_random++] : (++at_random, 0); }
uint8_t orig_byte(uint16_t a) { return memory[a]; }
void halt(void) { }

#pragma pack(8)                 /* this one has pointers */
static struct { const char *name; void *v; int size; } parts[] = {
    { "things", things, sizeof things }, { "players", players, sizeof players }, { "bubbles", bubbles, sizeof bubbles },
    { "shots", shots, sizeof shots }, { "bolts", bolts, sizeof bolts }, { "skull", &skull, sizeof skull }, { "items", items, sizeof items },
    { "cells", cells, 768 }, { "attr", attr, 768 }, { "g", &g, sizeof g }, { "keys", keys, sizeof keys } };
#define PARTS (int)(sizeof parts / sizeof *parts)

int main(int argc, char **argv)
{
    static uint8_t now[4096];
    int size = 0, call, last = 0, n = 0, count[10] = { 0 };
    FILE *f, *m;

    for (int i = 0; i < PARTS; ++i)
        size += parts[i].size;
    if (argc < 3)
        return printf("%d\n", (int)sizeof g), 0;
    f = fopen(argv[1], "rb");
    m = fopen(argv[2], "rb");
    if (!f || !m || fread(memory, 1, 65536, m) != 65536)
        return 2;
    tables_load();
    while ((call = fgetc(f)) != EOF) {
        n_random = fgetc(f);
        if (fread(randoms, 1, n_random, f) != (size_t)n_random || fread(now, 1, size, f) != (size_t)size)
            break;
        at_random = 0;
        switch (last) {
        case 1: tick(); break;
        case 2: pass(); break;
        case 3: pass_end(); break;
        case 4: hurry_done(); break;
        case 5: letters_done(); break;
        case 6: join(); break;
        case 7: round_number(); break;
        case 8: round_start(); break;
        }
        uint8_t *p = now;
        for (int i = 0; i < PARTS; p += parts[i++].size) {
            /* The flow of the game sets the keys and these three. */
            if (last && parts[i].v != keys) {
                if (parts[i].v == &g) {
                    game_t *t = (game_t *)p;
                    t->things_run = g.things_run;
                    t->bubbles_run = g.bubbles_run;
                    g.who = t->who;
                }
                for (int k = 0; k < parts[i].size; ++k)
                    if (((uint8_t *)parts[i].v)[k] != p[k]) {
                        printf("call %d (%d), round %d, clock %d: %s+%d is %02X here and %02X on the Next\n", n, last, g.round, g.clock,
                               parts[i].name, k, ((uint8_t *)parts[i].v)[k], p[k]);
                        return 1;
                    }
            }
        }
        p = now;
        for (int i = 0; i < PARTS; p += parts[i++].size)
            memcpy(parts[i].v, p, parts[i].size);
        if (last && at_random != n_random)
            return printf("call %d (%d): %d random numbers here, %d on the Next\n", n, last, at_random, n_random), 1;
        events_n = 0;
        ++count[call];
        last = call == 9 ? 0 : call;
        ++n;
    }
    printf("%d calls are equal: %d ticks, %d passes, %d rounds, the last %d\n", n, count[1], count[2], count[8], g.round);
    return n < 100;
}
