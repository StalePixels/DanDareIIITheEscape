/* The world on the tilemap. The 40 x 32 cells are a ring: a cell of the world is
 * always at its X modulo 40 and Y modulo 32, and the scroll registers move the
 * window over them. */
#include <arch/zxn.h>

#include "spooge.h"
#include "palette/palette.h"
#include "view/view.h"

#define COLUMNS 40
#define ACROSS  29              /* cells that a view between two cells shows */
#define DOWN    17

BANK_ARRAY(uint8_t, cell_tile, 41 * 16);        /* tile number */
BANK_ARRAY(uint8_t, cell_look, 41 * 16);        /* attribute */
BANK_ARRAY(uint8_t, mod40, 256);
BANK_ARRAY(uint8_t, made, 32);
BANK_ARRAY(uint16_t, sums, 512);

/* Makes the 8 x 8 tiles from the pictures, each different one once. */
void tiles_make(void)
{
    uint16_t tiles = 0, n, sum, cell = 0;
    uint8_t tile, part, y, x, v, colours, *to, *p;
    pic_t pic;

    for (tile = 0; tile < 41; ++tile) {
        pic_get(PICS_TILES + tile, &pic);
        for (part = 0; part < 16; ++part, ++cell) {
            ZXN_WRITE_MMU1(pic.page);
            p = AT(WIN_B) + pic.off + ((uint16_t)(part >> 2) << 8) + ((part & 3) << 3);
            to = made;
            colours = 0;
            sum = 0;
            for (y = 8; y; --y, p += 24)
                for (x = 4; x; --x) {
                    v = *p++;
                    if (v != PIC_TRANSPARENT)
                        colours = v & 0xF0;
                    *to = v << 4;
                    v = *p++;
                    if (v != PIC_TRANSPARENT)
                        colours = v & 0xF0;
                    *to |= v & 0x0F;
                    sum = (sum << 1 | sum >> 15) ^ *to;
                    ++to;
                }
            for (n = 0; n < tiles; ++n) {
                if (sums[n] != sum)
                    continue;
                ZXN_WRITE_MMU1(PAGE_TILES_A + (uint8_t)(n >> 8));
                p = AT(WIN_B) + ((n & 0xFF) << 5);
                for (y = 0; y < 32 && p[y] == made[y]; ++y)
                    ;
                if (y == 32)
                    break;
            }
            if (n == tiles) {
                sums[n] = sum;
                ZXN_WRITE_MMU1(PAGE_TILES_A + (uint8_t)(n >> 8));
                p = AT(WIN_B) + ((n & 0xFF) << 5);
                for (y = 0; y < 32; ++y)
                    p[y] = made[y];
                ++tiles;
            }
            cell_tile[cell] = (uint8_t)n;
            cell_look[cell] = colours | (uint8_t)(n >> 8);
        }
    }
    for (n = 0; n < 256; ++n)
        mod40[n] = (uint8_t)(n % COLUMNS);
}

static uint16_t cell_of(uint8_t x, uint8_t y)
{
    uint8_t t = map[((uint16_t)(y >> 2) << 6) + (x >> 2)] & 0x7F;

    if (t >= 41)
        t = 0;
    return ((uint16_t)t << 4) + (uint8_t)((y & 3) << 2) + (x & 3);
}

static void row_draw(uint8_t x, uint8_t y, uint8_t n)
{
    uint8_t c = mod40[x], *line = AT(WIN_B) + (uint16_t)(y & 31) * (2 * COLUMNS), *to = line + 2 * c;
    uint16_t cell;

    ZXN_WRITE_MMU1(PAGE_TMAP);
    for (; n; --n, ++x) {
        cell = cell_of(x, y);
        *to++ = cell_tile[cell];
        *to++ = cell_look[cell];
        if (++c == COLUMNS) {
            c = 0;
            to = line;
        }
    }
}

static void column_draw(uint8_t x, uint8_t y, uint8_t n)
{
    uint8_t *top = AT(WIN_B) + 2 * mod40[x], *to = top + (uint16_t)(y & 31) * (2 * COLUMNS);
    uint16_t cell;

    ZXN_WRITE_MMU1(PAGE_TMAP);
    for (; n; --n) {
        cell = cell_of(x, y);
        to[0] = cell_tile[cell];
        to[1] = cell_look[cell];
        to += 2 * COLUMNS;
        if (!(++y & 31))
            to = top;
    }
}

void cells_all(void)
{
    uint8_t n;

    for (n = 0; n < DOWN; ++n)
        row_draw(px, py + n, ACROSS);
}

/* The view goes from x0, y0 to px, py: the cells that come in. */
void cells_move(uint8_t x0, uint8_t y0)
{
    int8_t dx = px - x0, dy = py - y0;
    uint8_t n, x = dx < 0 ? px : x0, y = dy < 0 ? py : y0;
    uint8_t w = ACROSS + (dx < 0 ? -dx : dx), h = DOWN + (dy < 0 ? -dy : dy);

    for (n = 0; dx > 0; --dx, ++n)
        column_draw(x0 + ACROSS + n, y, h);
    for (n = 0; dx < 0; ++dx, ++n)
        column_draw(px + n, y, h);
    for (n = 0; dy > 0; --dy, ++n)
        row_draw(x, y0 + DOWN + n, w);
    for (n = 0; dy < 0; ++dy, ++n)
        row_draw(x, py + n, w);
}

/* --- colours that change ---------------------------------------------------
 * Each entry: the palette (0 tiles, 1 things), the index, how many passes a step
 * takes as a shift, and 4 colours. */
#define C(r, g, b) ((uint16_t)(r) * 32 | (uint16_t)(g) * 4 | (uint16_t)(b) >> 1 | ((uint16_t)(b) & 1) << 8)
typedef struct { uint8_t select, index, slow; uint16_t colour[4]; } glow_t;

#define TILES_0     RPC_SELECT_TILEMAP_PALETTE_0
#define THINGS_0    RPC_SELECT_SPRITES_PALETTE_0

static const glow_t glows[] = {
    /* the beam */
    { TILES_0, 0xA9, 0, { C(6,4,0), C(7,6,1), C(7,7,4), C(7,6,1) } },
    { TILES_0, 0xA7, 0, { C(5,1,4), C(7,3,6), C(7,5,7), C(7,3,6) } },
    { TILES_0, 0xA5, 0, { C(1,3,5), C(0,2,4), C(1,3,5), C(3,5,7) } },
    /* the lamps' middle, the console's button, the lamp of the pad */
    { TILES_0, 0x2D, 1, { C(2,4,0), C(4,7,0), C(7,4,0), C(6,1,0) } },
    { TILES_0, 0x5F, 1, { C(6,1,0), C(7,5,0), C(6,1,0), C(3,0,0) } },
    { TILES_0, 0x5D, 1, { C(1,4,0), C(2,5,0), C(3,7,2), C(2,5,0) } },
    { TILES_0, 0x5E, 1, { C(3,6,1), C(5,7,3), C(6,7,5), C(5,7,3) } },
    /* the wheel, the jet of the pack */
    { THINGS_0, 0x2E, 0, { C(6,1,0), C(7,4,0), C(7,7,2), C(7,4,0) } },
    { THINGS_0, 0x9D, 0, { C(6,1,0), C(7,6,1), C(7,3,0), C(7,7,4) } },
};

void palettes_step(void)
{
    const glow_t *g = glows;
    uint8_t n;

    for (n = sizeof glows / sizeof glows[0]; n; --n, ++g)
        sp_pal_9bit_load(g->select, g->index, (const uint8_t *)&g->colour[(clock >> g->slow) & 3], 1);
}

/* The nuke: the world in its second palette, white hot. */
void flash(uint8_t on)
{
    ZXN_NEXTREGA(REG_TILEMAP_CONTROL, on ? TMAP_ON | RTC_SELECT_PALETTE_1 : TMAP_ON);
}
