/* The order of things: the choice of controls, the title, the rounds of a game
 * and its end. The texts are the original's, by their addresses. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "game/flow.h"
#include "game/machine.h"
#include "game/pages.h"
#include "rules/rules.h"
#include "tune/tune.h"
#include "view/view.h"
#include "view/tiles.h"

/* The original's texts. */
#define TEXT_NAME       0xF893          /* of the menus */
#define TEXT_CHOOSE     0xF918
#define TEXT_CONTROL    0xF934          /* four, 12 bytes apart but for the last */
#define TEXT_KEYS       0xF8AD
#define TEXT_LEFT       0xF8C6          /* the five questions, 11 bytes apart */
#define TEXT_ROUND      0x9A06
#define TEXT_READY      0x9A11
#define TEXT_HURRY      0x9A1C
#define TEXT_WELL_DONE  0x9A27
#define TEXT_TO_PLAY    0x9A76
#define TEXT_GAME_OVER  0x9A95
#define TEXT_PERFECT    0x9A9F
#define TEXT_NICE       0x9AA9
#define TEXT_CREDIT     0x9AB8
#define TEXT_SCORES     0x85C1

#define KEY_CODES       0xF9E8          /* the keys of cursor, Sinclair 2 and 1 */

static uint8_t key;


static void say_at(uint16_t from, uint8_t row, uint8_t col, uint8_t colour)
{
    text.from = from;
    text.row = row;
    text.col = col;
    text.colour = colour;
    sp_far16((sp_far16_fn_t)view_text, PAGE_VIEW);
}

static void put_char(uint8_t c, uint8_t row, uint8_t col, uint8_t colour)
{
    text.from = c;
    text.row = row;
    text.col = col;
    text.colour = colour;
    sp_far16((sp_far16_fn_t)view_char, PAGE_VIEW);
}

static void blank(uint8_t row, uint8_t col, uint8_t n)
{
    text.from = n;
    text.row = row;
    text.col = col;
    sp_far16((sp_far16_fn_t)view_blank, PAGE_VIEW);
}

static uint8_t tune_next;

static void tune(uint8_t n)
{
    tune_next = 0;
    sound_tune = n;
    sound_playing = 1;
}

/* Another tune when this one has come to its end. */
static void tune_after(uint8_t n)
{
    sound_playing = 1;
    tune_next = n;
}
static void tune_step(void)
{
    if (tune_next && !sound_playing)
        tune(tune_next);
}

static void wait(uint8_t n)
{
    while (n--) {
        frame_wait();
        tune_step();
    }
}

static void no_keys(void)
{
    while (key_code())
        frame_wait();
    key_hit();
}

/* ---- the controls ------------------------------------------------------- */

/* The row and the bit of a key. */
static void key_of(uint8_t code, key_t *k)
{
    static const char rows[] = "\1ZXCVASDFGQWERT1234509876POIUY\rLKJH \2MNB";
    uint8_t n = 0;

    while (rows[n] != code)
        ++n;
    k->port = 0xFF ^ 1 << n / 5;
    k->mask = 1 << n % 5;
}

/* A key for one line, as the original shows it. */
static uint8_t ask_key(uint8_t n, uint8_t row, uint8_t colour)
{
    uint8_t c;

    say_at(TEXT_LEFT + 11 * n, row, 10, colour);
    do {
        frame_wait();
        tune_step();
        c = key_hit();
    } while (c != ' ' && c != '\r' && (c < '0' || c > 'Z'));
    sound_fx(FX_POP);
    put_char(c == ' ' ? '_' : c == '\r' ? ']' : c, row, text.col - 1, C_WHITE);
    return c;
}

static void menu_top(uint8_t player)
{
    sp_far16((sp_far16_fn_t)view_empty, PAGE_VIEW);
    say_at(TEXT_NAME, 1, 3, C_GLOW);
    (void)player;
}

static void ask_keys(uint8_t i)
{
    static const uint8_t place[4] = { 0, 1, 3, 2 };     /* asked: left, right, fire, jump */
    uint8_t n;

    do {
        menu_top(i);
        say_at(TEXT_KEYS, 5, 3, C_YELLOW);
        put_char('1' + i, 5, text.col - 1, C_YELLOW);
        for (n = 0; n < 4; ++n)
            key_of(ask_key(n, 8 + 3 * n, C_BLUE + n), &controls[i][place[n]]);
    } while (ask_key(4, 20, C_WHITE) != 'Y');
}

/* The choice of each player. The second cannot take what the first has, but for
 * the Sinclair joystick, of which there are two. */
static void choose_controls(void)
{
    static const uint8_t joystick[4] = { 2, 1, 8, 16 };
    uint8_t i, n, c, taken = 0;
    uint16_t codes;

    for (i = 0; i < PLAYERS; ++i) {
        menu_top(i);
        say_at(TEXT_CHOOSE, 5, 2, C_YELLOW);
        put_char('1' + i, 5, text.col - 1, C_YELLOW);
        for (n = 1; n < 5; ++n)
            if (n != taken)
                say_at(TEXT_CONTROL + 12 * (n - 1), 6 + 3 * n, 9, C_BLUE + n - 1);
        no_keys();
        do {
            frame_wait();
            tune_step();
            c = key_hit();
        } while (c < '1' || c > '4' || c - '0' == taken);
        sound_fx(FX_POP);
        c -= '0';
        if (c == 1)
            ask_keys(i);
        else
            for (n = 0; n < 4; ++n) {
                if (c == 3) {
                    controls[i][n].port = 0x1F;
                    controls[i][n].mask = joystick[n];
                    continue;
                }
                codes = c == 4 ? KEY_CODES : i && taken == 0xF0 ? KEY_CODES + 8 : KEY_CODES + 4;
                key_of(orig_byte(codes + n), &controls[i][n]);
            }
        taken = c == 2 ? 0xF0 : c;
    }
}

/* ---- the title ---------------------------------------------------------- */

/* Returns 1 for two players. */
static uint8_t title(void)
{
    uint8_t n = 0;

    sp_far16((sp_far16_fn_t)view_title, PAGE_VIEW);
    tune(TUNE_TITLE);
    say_at(TEXT_CREDIT, 25, 23, C_BLUE);
    no_keys();
    for (;;) {
        frame_wait();
        ++n;
        /* "1 or 2 to play", in four colours. */
        if (!(n & 7))
            say_at(TEXT_TO_PLAY, 23, 9, C_GLOW + (n >> 3 & 3));
        key = key_hit();
        if (key == '1' || key == '2')
            return key == '2';
    }
}

/* ---- a game ------------------------------------------------------------- */

static uint8_t two_players;

static uint8_t last_frame, part;

/* How many ticks have gone by: one a frame, or five for six frames at 60 Hz. */
static uint8_t ticks_due(void)
{
    uint8_t due = 0, now, n;

    do
        now = frames;
    while (now == last_frame);
    n = now - last_frame;
    last_frame = now;
    if (n > 4)
        n = 4;
    if (!slow) {
        view_part = 5;
        return n;
    }
    for (; n; --n) {
        part += 5;
        if (part >= 6) {
            part -= 6;
            ++due;
        }
    }
    view_part = part;
    return due;
}

static void sounds_step(void)
{
    static uint8_t blew[2];
    uint8_t i, n;
    event_t *e = events;

    for (i = events_n; i; --i, ++e)
        switch (e->what) {
        case EV_POP:
            if (e->n & 0x80)
                sound_fx(FX_POP);
            break;
        case EV_ITEM:
            sound_fx(FX_ITEM);
            break;
        case EV_FLASH:
        case EV_QUAKE:
            sound_fx(FX_THUNDER);
            view_flash = e->what == EV_FLASH ? 25 : 4;
            break;
        }
    for (i = 0; i < PLAYERS; ++i) {
        n = players[i].breath;
        if (n == 1 && blew[i] != 1)
            sound_fx(players[i].rate == 3 ? FX_BLOW_FAST : FX_BLOW);
        blew[i] = n;
        n = things[i].phase;
        n = things[i].flags & F_ON && !(players[i].flags & P_DIES) && n && n != 0xFF ? n + 1 : 0;
        if (i)
            sound_jump2 = n;
        else
            sound_jump = n;
    }
    sound_fast = g.hurry || (g.left == THINGS - PLAYERS && g.round_clock >= 0x300);
}

static void draw(void)
{
    sp_far16((sp_far16_fn_t)view_sprites, PAGE_VIEW);
    sprites_ready = 1;
    sp_far16((sp_far16_fn_t)view_tiles, PAGE_VIEW);
}

/* A tick of the clock, and all that belongs to it. */
static void step(void)
{
    keys_read();
    sp_far16((sp_far16_fn_t)tick, PAGE_RULES);
}

static void step_end(void)
{
    sounds_step();
    sp_far16((sp_far16_fn_t)view_step, PAGE_VIEW);
    events_n = 0;
}

/* Time goes on for n ticks with nothing that moves. */
static void hold(uint8_t n)
{
    uint8_t due;

    while (n) {
        for (due = ticks_due(); due && n; --due, --n) {
            sp_far16((sp_far16_fn_t)tick, PAGE_RULES);
            step_end();
        }
        draw();
        tune_step();
    }
}

static void quiet(void)
{
    sound_jump = sound_jump2 = 0;
}

/* "Hurry up": the text comes up from the ground, waits, and goes on up. */
static void hurry(void)
{
    uint8_t row = 22, n;

    sound_fx(FX_HURRY);
    for (; row > 12; --row) {
        say_at(TEXT_HURRY, row, 11, C_YELLOW);
        hold(1);
        blank(row, 11, 10);
    }
    for (n = 0; n < 6; ++n) {
        say_at(TEXT_HURRY, 12, 11, n & 1 ? C_YELLOW : C_RED);
        hold(2);
    }
    for (; row > 1; --row) {
        say_at(TEXT_HURRY, row, 11, C_YELLOW);
        hold(1);
        blank(row, 11, 10);
    }
}

/* SYMBOL SHIFT stops the game until CAPS SHIFT. */
static void pause(void)
{
    uint8_t now = sound_tune;

    if (!key_down(PORT_SPACE, 2))
        return;
    quiet();
    tune(TUNE_NONE);
    zx_border(4);
    while (!key_down(PORT_CAPS, 1))
        frame_wait();
    zx_border(0);
    tune(now);
    last_frame = frames;
}

/* The next round comes up from below. */
static void next_round(void)
{
    uint8_t first = g.round == 0, n;

    quiet();
    sp_far16((sp_far16_fn_t)round_number, PAGE_ROUND);
    sp_far16((sp_far16_fn_t)round_start, PAGE_ROUND);
    sp_far16((sp_far16_fn_t)view_tiles_clear, PAGE_VIEW);
    sp_far16((sp_far16_fn_t)view_no_sprites, PAGE_VIEW);
    sprites_ready = 1;
    sp_far16((sp_far16_fn_t)view_round, PAGE_VIEW);
    say_at(TEXT_SCORES, 0, 0, C_WHITE);
    if (first)
        sp_far16((sp_far16_fn_t)view_show_round, PAGE_VIEW);
    else
        for (view_rolled = 0; view_rolled < 192; )
            sp_far16((sp_far16_fn_t)view_roll, PAGE_VIEW);
    n = g.round;
    if (n != 81) {
        if (n >= 10)
            put_char('0' + n / 10, 2, 0, C_WHITE);
        put_char('0' + n % 10, 2, 1, C_WHITE);
        say_at(TEXT_ROUND, 10, 12, C_WHITE);
        if (n >= 10)
            put_char('0' + n / 10, 10, 20, C_WHITE);
        put_char('0' + n % 10, 10, 21, C_WHITE);
        say_at(TEXT_READY, 12, 12, C_WHITE);
    }
    if (first)
        tune_after(TUNE_LEVEL);
    else if (n == 80)
        tune(TUNE_BOSS);
    else if (sound_tune != TUNE_LEVEL)
        tune(TUNE_LEVEL);
    last_frame = frames;
    events_n = 0;
}

/* A scene with a text while the game stands still. */
static void scene(uint16_t from, uint8_t row, uint8_t col, uint8_t n)
{
    while (n--) {
        say_at(from, row, col, C_GLOW + (n & 3));
        hold(8);
    }
}

static void nice(uint8_t player)
{
    uint8_t n;

    quiet();
    tune(TUNE_EXTEND);
    tune_after(TUNE_SCENE);
    for (n = 53; n; --n) {
        say_at(TEXT_NICE, 11, 9, C_GLOW + (n & 3));
        put_char('1' + player, 11, 19, C_GLOW + (n & 3));
        hold(8);
    }
    g.who = player;
    sp_far16((sp_far16_fn_t)letters_done, PAGE_RULES);
}

/* The 32 diamonds or so of the bonus wait for the end of their first tune. */
static void bonus(void)
{
    static uint8_t was;

    if (g.bonus && !was) {
        quiet();
        tune(TUNE_SCENE);
        g.things_run = g.bubbles_run = 0;
        while (sound_playing)
            hold(1);
        tune(TUNE_ITEM);
        g.things_run = g.bubbles_run = 1;
    }
    was = g.bonus;
}

static void game(void)
{
    uint8_t due, go, ready, n;

    g.who = two_players;
    sp_far16((sp_far16_fn_t)game_start, PAGE_ROUND);
    g.game_over = 0;
    tune(TUNE_START);
    no_keys();
    for (;;) {
        next_round();
        ready = 50;             /* ticks with the text over the round, and no pass */
        go = GO_ON;
        while (go == GO_ON) {
            due = ticks_due();
            for (; due && go == GO_ON; --due) {
                step();
                if (ready) {
                    if (!--ready) {
                        blank(10, 12, 10);
                        blank(12, 12, 10);
                    }
                    step_end();
                    continue;
                }
                go = (uint8_t)(uint16_t)sp_far16((sp_far16_fn_t)pass, PAGE_RULES);
                if (go == GO_HURRY) {
                    quiet();
                    hurry();
                    sp_far16((sp_far16_fn_t)hurry_done, PAGE_RULES);
                    go = (uint8_t)(uint16_t)sp_far16((sp_far16_fn_t)pass_end, PAGE_RULES);
                    due = 1;
                }
                step_end();
            }
            bonus();
            if (g.heart && sound_tune != TUNE_ITEM)
                tune(TUNE_ITEM);
            draw();
            tune_step();
            pause();
            for (n = 0; n < PLAYERS; ++n)
                if (key_down(PORT_1_5, 1 << n) && !(things[n].flags & F_ON) && !g.game_over) {
                    g.who = n;
                    sp_far16((sp_far16_fn_t)join, PAGE_ROUND);
                }
            /* CAPS SHIFT and SPACE end the game. */
            if (key_down(PORT_CAPS, 1) && key_down(PORT_SPACE, 1))
                go = GO_GAME_OVER;
        }
        quiet();
        switch (go) {
        case GO_GAME_OVER:
            return;
        case GO_LETTERS_1:
        case GO_LETTERS_2:
            nice(go - GO_LETTERS_1);
            break;
        case GO_WON:
            tune(TUNE_SCENE);
            tune_after(TUNE_EXTEND);
            scene(TEXT_WELL_DONE, 10, 11, 40);
            break;
        case GO_PERFECT:
            scene(TEXT_PERFECT, 10, 11, 4);
            break;
        }
    }
}

/* Shorter when the players lost than when the keys ended the game. */
static void game_over(void)
{
    uint8_t n;

    g.things_run = g.bubbles_run = 0;
    tune(TUNE_TITLE);
    for (n = g.game_over ? 10 : 32; n; --n) {
        say_at(TEXT_GAME_OVER, 10, 12, C_YELLOW);
        wait(8);
    }
}

void flow(void)
{
    sp_far16((sp_far16_fn_t)tables_load, PAGE_ROUND);
    sp_far16((sp_far16_fn_t)view_start, PAGE_VIEW);
    g.seed = 0x2A;
    g.fourth = 3;
    g.score[0][2] = 2;
    g.boss_dx = g.boss_dy = 1;
    choose_controls();
    for (;;) {
        two_players = title();
        game();
        game_over();
    }
}
