/* The picture that stands still: the round on Layer 2, and the tilemap over it
 * with all texts, the water and the fire. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "sprite/sprite.h"
#include "palette/palette.h"
#include "tilemap/tilemap.h"
#include "spooge.h"
#include "game/machine.h"
#include "game/pages.h"
#include "rules/rules.h"
#include "view/view.h"
#include "view/tiles.h"

#define SOURCE      ((uint8_t *)0x0000)     /* MMU0: a page to read */
#define TARGET      ((uint8_t *)0x2000)     /* MMU1: a page to write */
#define WALL        160                     /* the ramp of the walls, 8 indexes */
#define SIDE        168                     /* a wall's side, and its lower side */
#define BLACK       170

/* The pictures of the rules, in the order of their names. */
const uint8_t tile_of[LOOK_COUNT] = {
    0, PIC_WALKER_R1, PIC_WALKER_L1, PIC_THROWER_R1, PIC_THROWER_L1, PIC_FLYER_R1, PIC_FLYER_L1, PIC_WHALE_1,
    PIC_HOPPER_R1, PIC_HOPPER_L1, PIC_DRUNK_R1, PIC_DRUNK_L1, PIC_WIZARD_R1, PIC_WIZARD_L1, PIC_INVADER_1,
    PIC_DEAD_1, PIC_DEAD_2, PIC_DEAD_3, 0, 1, 2, 3, 4, 5, PIC_BUB_DIES1, PIC_BUB_DIES2 };
const uint8_t frames_of[LOOK_COUNT] = { 1, 2, 2, 2, 2, 3, 3, 4, 3, 3, 2, 2, 2, 2, 3, 1, 1, 1 };
const uint8_t type_of[LOOK_COUNT] = { 0, 0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6, 7 };
const uint8_t pic_of_type[8] = { LOOK_WALKER, LOOK_THROWER, LOOK_FLYER, LOOK_WHALE, LOOK_HOPPER, LOOK_DRUNK, LOOK_WIZARD, LOOK_INVADER };
const uint8_t letter_tile[8] = { 0, 1, 2, 0, 3, 4, 0, 3 };

static uint8_t wall_tiles[4][64];           /* the four quarters of 16x16 */
static item_t shown[ITEMS];                 /* the items on Layer 2 */
static uint8_t shown_score[3][4], shown_lives[2], shown_letters[2], shown_attr;

/* ---- the start ---------------------------------------------------------- */

static uint8_t tile_buf[128];

/* A 16x16 part of a picture to a tile. The groups of 16 are in the palette
 * number of the sprite. */
static void tile_send(uint8_t tile, const uint8_t *from, uint16_t wide)
{
    uint8_t row, col, a, b, *to = tile_buf;

    for (row = 16; row; --row, from += wide - 16)
        for (col = 8; col; --col) {
            a = *from++;
            b = *from++;
            *to++ = a << 4 | (b & 15);
        }
    sp_spr_4bpp_pattern_upload(tile, 1, tile_buf);
}

static const uint8_t *picture(uint16_t n)
{
    static pic_t pic;

    pic_get(n, &pic);
    page0(pic.page);
    return SOURCE + pic.off;
}

static void copy_pages(uint8_t from, uint8_t to, uint8_t n)
{
    for (; n; --n, ++from, ++to) {
        page0(from);
        page1(to);
        memcpy(TARGET, SOURCE, 0x2000);
    }
}

/* The texts are in front of the sprites, but the water of the flood is behind. */
static void layers(uint8_t flood)
{
    sp_spr_layers_set(flood ? RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SUL | 0x40
                            : RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_USL | 0x40);
}

void view_start(void)
{
    uint8_t n;
    const uint8_t *p;

    copy_pages(SPO_PAGE_L2, PAGE_TITLE, 6);
    for (n = 0; n < TILES_SMALL; ++n)
        tile_send(n, picture(n), 16);
    for (n = 0; n < 3; ++n) {
        p = picture(PIC_BIG_BOSS + n);
        tile_send(TILE_BOSS + n * 4, p, 32);
        tile_send(TILE_BOSS + n * 4 + 1, p + 16, 32);
        tile_send(TILE_BOSS + n * 4 + 2, p + 512, 32);
        tile_send(TILE_BOSS + n * 4 + 3, p + 528, 32);
    }
    page0(PAGE_OWN);
    sp_spr_4bpp_pattern_upload(TILE_BUBBLE, TILES_OWN, SOURCE);
    p = SOURCE + TILES_OWN * 128;
    memset((void *)TILE_MAP, 0, 40 * 32 * 2);
    memcpy((void *)TILE_DEFS, p, 110 * 32);
    p += 110 * 32;
    sp_pal_9bit_load(RPC_SELECT_TILEMAP_PALETTE_0, 0, p, 128);
    sp_pal_9bit_load(RPC_SELECT_TILEMAP_PALETTE_0, 128, p + 256, 128);
    ZXN_NEXTREG(0x4C, 0);                   /* tilemap: index 0 is transparent */
    ZXN_NEXTREG(REG_ULA_CONTROL, 0x80);     /* no ULA picture */
    sp_tmap_setup((void *)TILE_MAP, 0x00, 0x0C, 0, RTC_ENABLE_TILEMAP | RTC_FORCE_TILEMAP_OVER_ULA);
    sp_tmap_clip_set(0, 159, 0, 255);
    sp_spr_transparency_set(0xE3);
    sp_spr_clip_set(0, 255, 0, 191);
    layers(0);
}

/* ---- Layer 2 ------------------------------------------------------------ */

static void show_palette(uint8_t second)
{
    ZXN_WRITE_REG(REG_PALETTE_CONTROL, second ? 0x04 : 0);
}

/* The colours of the walls, from the original's paper and ink of the round. */
static const uint8_t shades[8][4] = {       /* RRRGGGBB, dark to light */
    { 0x00, 0x24, 0x49, 0x6D }, { 0x01, 0x02, 0x07, 0x2F }, { 0x40, 0x80, 0xC4, 0xED }, { 0x41, 0x82, 0xC7, 0xEF },
    { 0x08, 0x10, 0x18, 0x7D }, { 0x09, 0x12, 0x1B, 0x9F }, { 0x64, 0xAC, 0xF4, 0xFD }, { 0x49, 0x92, 0xB6, 0xFF } };

static void wall_colours(void)
{
    uint8_t c[11], n;
    const uint8_t *paper = shades[g.wall_attr >> 3 & 7], *ink = shades[g.wall_attr & 7];

    for (n = 0; n < 4; ++n) {
        c[n] = paper[n];
        c[n + 4] = ink[n];
    }
    if (g.wall_attr == 0x2F)
        c[3] = 0x5F;
    c[8] = paper[0];
    c[9] = paper[0];
    c[10] = 0;
    sp_pal_8bit_load(RPC_SELECT_LAYER_2_PALETTE_1, WALL, c, 11);
    /* The load can select another palette for the display. */
    show_palette(1);
    shown_attr = g.wall_attr;
}

/* The wall's tile: four times the same picture, or one of twice the size. */
static void wall_picture(void)
{
    const uint8_t *from = picture(PIC_WALL_0 + g.pattern);
    uint8_t n, x, y;

    for (n = 0; n < 4; ++n)
        for (y = 0; y < 8; ++y)
            for (x = 0; x < 8; ++x)
                wall_tiles[n][y << 3 | x] = g.large
                    ? from[((y >> 1) + (n & 2 ? 4 : 0)) << 3 | ((x >> 1) + (n & 1 ? 4 : 0))] : from[y << 3 | x];
}

static uint8_t is_wall(uint8_t row, uint8_t col)
{
    return row >= 2 && ((row == 2 && col < 2) || cells[((uint16_t)row << 5) + col] & C_WALL);
}

/* The way to a row of a cell in the pages from `first`. */
static uint8_t *cell_row(uint8_t first, uint8_t row, uint8_t col)
{
    page1(first + (row >> 2));
    return TARGET + ((uint16_t)(row & 3) << 11) + (col << 3);
}

void view_round(void)
{
    uint8_t row, col, y, left, above, corner, *to;
    const uint8_t *from;

    wall_picture();
    for (row = 0; row < 24; ++row)
        for (col = 0; col < 32; ++col) {
            to = cell_row(PAGE_BACK, row, col);
            if (is_wall(row, col)) {
                from = wall_tiles[(row & 1) << 1 | (col & 1)];
                for (y = 0; y < 8; ++y, to += 256, from += 8)
                    memcpy(to, from, 8);
                continue;
            }
            left = col && is_wall(row, col - 1);
            above = row > 2 && is_wall(row - 1, col);
            corner = row > 2 && col && is_wall(row - 1, col - 1);
            for (y = 0; y < 8; ++y, to += 256) {
                memset(to, BLACK, 8);
                /* The sides of a wall, 4 pixels to the right and down. */
                if (left && (corner || y >= 1))
                    memset(to, SIDE, y < 4 && !corner ? y : 4);
                if (y < 4) {
                    if (above)
                        memset(to + (corner || left ? 0 : y), SIDE + 1, 8 - (corner || left ? 0 : y));
                    else if (corner && !left)
                        memset(to, SIDE + 1, 4 - y);
                }
            }
        }
    memset(shown, 0, sizeof shown);
}

static void scroll_to(uint8_t line)
{
    ZXN_WRITE_REG(REG_LAYER_2_OFFSET_Y, line);
}

static void round_window(void)
{
    /* The two rows of the scores are black. */
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 1);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 255);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 16);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 191);
}

void view_show_round(void)
{
    frame_wait();
    IO_LAYER_2_CONFIG = 0;
    show_palette(1);
    copy_pages(PAGE_BACK, SPO_PAGE_L2, 6);
    round_window();
    scroll_to(0);
    frame_wait();
    wall_colours();
    IO_LAYER_2_CONFIG = 0x02;
}

/* Four rows of the new round go in the place of the four at the top, and the
 * picture goes up by them. */
void view_roll(void)
{
    uint8_t y = view_rolled;

    frame_wait();
    scroll_to(y + 4 == 192 ? 0 : y + 4);
    page0(PAGE_BACK + (y >> 5));
    page1(SPO_PAGE_L2 + (y >> 5));
    memcpy(TARGET + ((uint16_t)(y & 31) << 8), SOURCE + ((uint16_t)(y & 31) << 8), 1024);
    view_rolled = y + 4;
    /* The colours change when the old round is half gone. */
    if (view_rolled == 96)
        wall_colours();
}

void view_empty(void)
{
    view_tiles_clear();
    view_no_sprites();
    sprites_ready = 1;
    frame_wait();
    IO_LAYER_2_CONFIG = 0;
}

void view_title(void)
{
    view_tiles_clear();
    view_no_sprites();
    sprites_ready = 1;
    frame_wait();
    IO_LAYER_2_CONFIG = 0;
    copy_pages(PAGE_TITLE, SPO_PAGE_L2, 6);
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 1);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 255);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 0);
    ZXN_NEXTREG(REG_CLIP_WINDOW_LAYER_2, 191);
    scroll_to(0);
    show_palette(0);
    IO_LAYER_2_CONFIG = 0x02;
}

/* ---- the items ---------------------------------------------------------- */

static void item_gone(uint8_t x, uint8_t y)
{
    uint8_t n;
    uint16_t at;

    for (n = 16; n && y < 192; --n, ++y) {
        page0(PAGE_BACK + (y >> 5));
        page1(SPO_PAGE_L2 + (y >> 5));
        at = (uint16_t)(y & 31) << 8 | x;
        memcpy(TARGET + at, SOURCE + at, 16);
    }
}

static void item_there(uint8_t x, uint8_t y, uint8_t n)
{
    const uint8_t *from = picture(PIC_ITEM_00 + n);
    uint8_t *to, row, col, v;

    for (row = 16; row && y < 192; --row, ++y) {
        page1(SPO_PAGE_L2 + (y >> 5));
        to = TARGET + ((uint16_t)(y & 31) << 8 | x);
        for (col = 16; col; --col, ++to) {
            v = *from++;
            if (v != PIC_TRANSPARENT)
                *to = v;
        }
    }
}

#define SPECIAL_PICTURES 0x8639             /* the original's table: the picture of each special item */

static void items_show(void)
{
    static item_t *was;
    uint8_t n, x, y, k, gone = 0;
    item_t *it = items;

    was = shown;

    for (n = ITEMS; n; --n, ++it, ++was)
        if (was->x && was->x != it->x) {
            item_gone(was->x & 0xF0, was->y);
            was->x = 0;
            gone = 1;
        }
    /* From the last to the first: the special one is on top. */
    for (n = ITEMS; n; --n) {
        --it;
        --was;
        x = it->x;
        if (!x)
            continue;
        y = it->y & 0xF8;
        if (was->x == x && was->y == y && !gone)
            continue;
        k = x & 15;
        if (n == 1)
            k = orig_byte(SPECIAL_PICTURES + k);
        else
            k = k < 12 ? k + 10 : 21;
        item_there(x & 0xF0, y, k);
        was->x = x;
        was->y = y;
    }
}

/* ---- the tilemap -------------------------------------------------------- */

#define AT(row, col) ((uint8_t *)TILE_MAP + ((uint16_t)(row) * 40 + (col)) * 2)

static void put(uint8_t row, uint8_t col, uint8_t tile, uint8_t colour)
{
    uint8_t *p = AT(row + 4, col + 4);

    p[0] = tile;
    p[1] = colour << 4;
}

void view_text(void)
{
    uint8_t c, col = text.col;

    for (;;) {
        c = orig_byte(text.from++);
        if (c < 32 || c == '@' || col >= 32)
            break;
        put(text.row, col++, c - 32, text.colour);
    }
    text.col = col;
}

void view_char(void)
{
    put(text.row, text.col, (uint8_t)text.from - 32, text.colour);
}

void view_blank(void)
{
    memset(AT(text.row + 4, text.col + 4), 0, text.from * 2);
}

/* Water, fire and the flood, new at each call. */
static uint16_t wet[TRAIL + 12];
static uint8_t wets, flood_row, flood_rows;

void view_tiles_clear(void)
{
    memset((void *)TILE_MAP, 0, 40 * 32 * 2);
    memset(shown_score, 0xFF, sizeof shown_score);
    shown_lives[0] = shown_lives[1] = shown_letters[0] = shown_letters[1] = 0xFF;
    wets = 0;
    flood_row = 22;
    flood_rows = 0;
}

/* Eight digits and a 0. Those in front are left out. */
static void score_show(uint8_t n, uint8_t row, int8_t col, uint8_t colour)
{
    uint8_t i, v, some = 0;
    uint8_t *s = g.score[n];

    if (!memcmp(s, shown_score[n], 4))
        return;
    memcpy(shown_score[n], s, 4);
    for (i = 0; i < 8; ++i, ++col) {
        v = s[3 - (i >> 1)];
        v = i & 1 ? v & 15 : v >> 4;
        if (v || i == 7)
            some = 1;
        if (col >= 0)
            put(row, col, some ? v + 16 : 0, colour);
    }
    put(row, col, 16, colour);
}

static void lives_show(uint8_t i)
{
    uint8_t n, v = things[i].flags & F_ON ? players[i].lives : 0;

    if (v == shown_lives[i])
        return;
    shown_lives[i] = v;
    for (n = 0; n < 5; ++n)
        put(23, i ? 31 - n : n, n < v ? T_LIFE : 0, C_LIFE1 + i);
}

static void letters_show(uint8_t i)
{
    uint8_t n, v = players[i].letters;

    if (v == shown_letters[i])
        return;
    shown_letters[i] = v;
    for (n = 0; n < 6; ++n, v >>= 1)
        if (v & 1)              /* E X T E N D */
            put(7 + 2 * n, i ? 31 : 0, T_LETTER + (n < 3 ? n : n == 3 ? 0 : n - 1), C_LETTER1 + i);
        else
            put(7 + 2 * n, i ? 31 : 0, 0, 0);
}

static uint8_t tick2;

static void cell_put(uint16_t c, uint8_t tile, uint8_t colour)
{
    uint8_t *p;

    if (c >= 768 || wets >= TRAIL + 12)
        return;
    wet[wets++] = c;
    p = AT((uint8_t)(c >> 5) + 4, (uint8_t)(c & 31) + 4);
    p[0] = tile;
    p[1] = colour << 4;
}

static void flood_line(uint8_t row, uint8_t top)
{
    uint8_t col, tile = 0, *p = AT(row + 4, 6);
    uint8_t *c = cells + ((uint16_t)row << 5) + 2;

    if (row >= top)
        tile = (row == top ? T_SURFACE : T_WATER) + (tick2 >> 3 & 1);
    for (col = 28; col; --col, ++c) {
        /* The walls below the surface stay. */
        *p++ = row > top && *c & C_WALL ? 0 : tile;
        *p++ = C_WATERS << 4;
    }
}

/* The flood: the rows from its top on are water. A few rows are written in each
 * frame, and its two top rows always. After it, all rows are cleared once. */
static void flood(void)
{
    uint8_t top = 24, n;

    if (g.flood) {
        top = 2;
        if (g.flood < 0xA8)
            top = 23 - (g.flood >> 3);
        flood_rows = 21;
        if (top < 22) {
            flood_line(top, top);
            flood_line(top + 1, top);
        }
    }
    for (n = 5; n && flood_rows; --n) {
        if (++flood_row > 22)
            flood_row = 2;
        flood_line(flood_row, top);
        if (!g.flood)
            --flood_rows;
    }
}

static void elements(void)
{
    uint8_t n, *p;
    uint16_t c;

    while (wets) {
        c = wet[--wets];
        p = AT((uint8_t)(c >> 5) + 4, (uint8_t)(c & 31) + 4);
        p[0] = p[1] = 0;
    }
    ++tick2;
    n = tick2 >> 2 & 1;
    if (g.wave)
        for (c = 0; c < TRAIL - 1; ++c)
            cell_put(g.trail[c], T_WATER + n, C_WATERS);
    if (g.fire) {
        if (g.fire < 0x2A)
            cell_put((uint16_t)(g.fire_y & 0xF8) << 2 | g.fire_x >> 3, T_DROP, C_FIRE);
        else
            for (n = 0; n < g.fire_n; ++n)
                cell_put(g.fire_cell + n, T_FLAME + ((tick2 >> 2) + n & 1), C_FIRE);
    }
    flood();
}

void view_tiles(void)
{
    score_show(1, 1, -1, C_GREEN);
    score_show(0, 1, 11, C_RED);
    score_show(2, 1, 20, C_BLUE);
    lives_show(0);
    lives_show(1);
    letters_show(0);
    letters_show(1);
    elements();
    layers(g.flood);
    items_show();
    if (shown_attr != g.wall_attr)
        wall_colours();
    if (view_flash) {
        --view_flash;
        /* The background goes light for some frames. */
        sp_pal_8bit_fill(RPC_SELECT_LAYER_2_PALETTE_1, BLACK, view_flash & 2 ? 0xB6 : 0, 1);
        show_palette(1);
    }
}
