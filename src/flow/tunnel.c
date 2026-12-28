/* The way between two pads: squares that come nearer. docs/map.md has its rules. */
#include <arch/zxn.h>

#include "flow/flow.h"

#define TURNS   375
#define SQUARES 4
#define STARS   50
#define LAST    88              /* the size at which a square passes him */
#define SHADES  208             /* 16 of them: tools/art/colours.py */
#define STAR    199
#define HE_X    108
#define HE_Y    124

typedef struct { uint8_t on, x, y, w, h; } square_t;
typedef struct { uint8_t on, x, y; int8_t dx, dy; } star_t;

static square_t squares[SQUARES];
BANK_ARRAY(star_t, stars, STARS);
static uint8_t to_x, to_y, step_x, step_y, step_wait, star_count;

/* What is drawn, so that it can go away: the pages and addresses of its pixels,
 * in PAGE_SCRATCH, which is in WIN_A while a turn draws. */
#define DOTS 1500
#define dot_page AT(WIN_A)
#define dot_at ((uint8_t **)AT(WIN_A + DOTS))
static uint16_t dots;

/* A pixel of the view, lines 64 to 191 and columns 0 to 191 as in the original. */
static void dot(uint8_t x, uint8_t y, uint8_t colour)
{
    uint8_t *p, page;

    if (x >= 192 || y < 64 || y >= 192 || dots == DOTS)
        return;
    page = PAGE_SPACE + (y >> 5);
    ZXN_WRITE_MMU1(page);
    p = AT(WIN_B) + ((uint16_t)(y & 31) << 8) + x;
    *p = colour;
    dot_page[dots] = page;
    dot_at[dots++] = p;
}

static void dots_off(void)
{
    uint8_t v;
    uint16_t n;

    for (n = 0; n < dots; ++n) {
        ZXN_WRITE_MMU1(dot_page[n] + (PAGE_CLEAN - PAGE_SPACE));
        v = *dot_at[n];
        ZXN_WRITE_MMU1(dot_page[n]);
        *dot_at[n] = v;
    }
    dots = 0;
}

static void square_draw(square_t *q)
{
    uint8_t n, colour = SHADES + (q->w >= 80 ? 15 : (q->w >> 3) + 5);
    int16_t x = q->x - (q->w >> 1), y = q->y - (q->h >> 1), i;

    for (n = 0; n < q->w; ++n) {
        i = x + n;
        if (i < 0 || i > 191)
            continue;
        if (y >= 64)
            dot((uint8_t)i, (uint8_t)y, colour);
        if (y + q->h - 1 < 192)
            dot((uint8_t)i, (uint8_t)(y + q->h - 1), colour);
    }
    for (n = 1; n < q->h - 1; ++n) {
        i = y + n;
        if (i < 64 || i > 191)
            continue;
        if (x >= 0)
            dot((uint8_t)x, (uint8_t)i, colour);
        if (x + q->w - 1 < 192)
            dot((uint8_t)(x + q->w - 1), (uint8_t)i, colour);
    }
}

static uint8_t inside(uint8_t he, uint8_t middle, uint8_t size)
{
    uint8_t first = middle - (size >> 1);

    return he >= first && he < (uint8_t)(first + size);
}

/* Returns 6 when he hits a square. */
static uint8_t squares_step(uint8_t held)
{
    int8_t dx = held & KEY_LEFT ? 1 : held & KEY_RIGHT ? -1 : 0, dy = held & KEY_UP ? 1 : held & KEY_DOWN ? -1 : 0, m;
    uint8_t n, grow, v, hit = 0;
    square_t *q = squares;

    if (!(clock & 7))
        for (n = SQUARES; n; --n, ++q)
            if (!q->on) {
                if (step_wait)
                    --step_wait;
                else {
                    step_wait = (rules(R_RANDOM, 0) & 15) + 2;
                    step_x = (rules(R_RANDOM, 0) & 15) + 8;
                    step_y = (rules(R_RANDOM, 0) & 15) + 14;
                }
                q->on = 1;
                q->x = to_x;
                q->y = to_y;
                v = to_x + step_x + 2 * dx;
                if (v >= 8 && v < 185)
                    to_x = v;
                else
                    step_x = -step_x;
                v = to_y + step_y + 2 * dy;
                if (v >= 72 && v < 185)
                    to_y = v;
                else
                    step_y = -step_y;
                q->w = q->h = (rules(R_RANDOM, 0) & 3) + 8;
                break;
            }
    for (n = SQUARES, q = squares; n; --n, ++q) {
        if (!q->on)
            continue;
        grow = q->h >> 3;
        q->h += grow;
        q->w += grow;
        if (q->h >= LAST) {
            q->on = 0;
            v = inside(HE_X, q->x, q->w);
            v &= inside(HE_Y, q->y, q->h);
            if (!v) {
                effect(E_HIT);
                hit = 6;
            }
            continue;
        }
        m = dx < 0 ? -(int8_t)grow : dx ? grow : 0;
        v = q->x + m;
        if (v >= 8 && v < 184)
            q->x = v;
        m = dy < 0 ? -(int8_t)grow : dy ? grow : 0;
        v = q->y + m;
        if (v >= 72 && v < 184)
            q->y = v;
        square_draw(q);
    }
    return hit;
}

static void stars_step(void)
{
    star_t *s = stars;
    uint8_t n, v;

    if (star_count < STARS)
        ++star_count;
    for (n = star_count; n; --n, ++s) {
        if (!s->on) {
            s->on = 1;
            s->x = to_x;
            s->y = to_y;
            do {
                v = rules(R_RANDOM, 0);
                s->dx = (int8_t)(v & 7) - 4;
                v = rules(R_RANDOM, 0);
                s->dy = (int8_t)(v & 7) - 4;
            } while (!s->dx && !s->dy);
        } else {
            if (!(clock & 7)) {
                if (s->dx)
                    s->dx += s->dx < 0 ? -1 : 1;
                if (s->dy)
                    s->dy += s->dy < 0 ? -1 : 1;
            }
            s->x += s->dx;
            s->y += s->dy;
            if (s->x >= 192 || s->y >= 192 || s->y < 64) {
                s->on = 0;
                continue;
            }
        }
        dot(s->x, s->y, STAR);
    }
}

void tunnel(void)
{
    uint16_t turns;
    uint8_t n, hit, left = 0, was;

    screen_clear();
    for (n = 0; n < SQUARES; ++n)
        squares[n].on = 0;
    for (n = 0; n < STARS; ++n)
        stars[n].on = 0;
    to_x = 0x30;
    to_y = 0x80;
    step_x = step_y = step_wait = star_count = 0;
    dots = 0;
    view(V_FLYER, 0);
    was = frames;
    for (turns = TURNS; turns; ) {
        /* a turn is 44 ms: 11 frames of 50 Hz for 5 turns */
        frame_next();
        n = frames - was;
        was = frames;
        view(V_MAKE, 255);
        view(V_SHOW, 0);
        left += sixty ? n * 8 : n * 10;
        if (left < 22)
            continue;
        left -= 22;
        if (left > 22)
            left = 0;
        --turns;
        view(V_STILL, 0);
        ZXN_WRITE_MMU0(PAGE_SCRATCH);
        dots_off();
        hit = squares_step(keys_read());
        stars_step();
        ZXN_WRITE_MMU0(PAGE_WORLD);
        if (rules(R_ENERGY, hit))
            break;
        panel_step();
        text_on(ON_SPACE);
    }
    ZXN_WRITE_MMU0(PAGE_SCRATCH);
    dots_off();
    ZXN_WRITE_MMU0(PAGE_WORLD);
    view(V_FLYER_OFF, 0);
}
