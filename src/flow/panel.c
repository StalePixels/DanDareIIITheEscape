/* The panel: Layer 2 lines 0 to 63 in a bank of their own. */
#include <arch/zxn.h>

#include "spooge.h"
#include "palette/palette.h"
#include "flow/flow.h"
#include "flow/thing_colours.h"

BANK_TABLE(uint8_t, thing_colours);

#define LAMPS   236             /* 6 rows of 2 shades: tools/art/colours.py */
#define SPARK   248             /* 3 lights that blink */
#define BAR_X   96
#define BAR_Y   59

static uint8_t bar_paper;       /* the colour of the empty bar */
static uint16_t lamp_at = 0x82A6;
static uint8_t lamp_phase;
/* what the panel shows now */
static uint8_t was_weapon, was_count, was_tens, was_units, was_charge, was_lives, was_level, was_low;
static uint16_t was_score, was_power;

/* --- the picture -----------------------------------------------------------
 * The original has it packed, as a map of 32 x 24 cells and then the cells. The
 * bank has the mask of lines 0 to 63 when the program starts. */
void panel_make(void)
{
    uint8_t *map_of = AT(WIN_B), *shapes = AT(WIN_B + 768);         /* in PAGE_SCRATCH */
    uint8_t mark, v, n, *to = map_of, x, y, bit, *p;
    uint16_t a = 0xEEE3, c;

    ZXN_WRITE_MMU1(PAGE_SCRATCH);
    mark = orig_byte(a++);
    for (;;) {
        v = orig_byte(a++);
        n = 1;
        if (v == mark) {
            v = orig_byte(a);
            if (v == mark)
                break;
            n = orig_byte(a + 1);
            a += 2;
        }
        for (; n; --n) {
            if (to == map_of + 768)
                to = shapes;            /* the map is full, and the cells begin */
            *to++ = v;
        }
    }
    map_of = AT(WIN_A);                 /* the same page, while pixel() uses WIN_B */
    shapes = AT(WIN_A + 768);
    ZXN_WRITE_MMU0(PAGE_SCRATCH);
    text_on(ON_PANEL);
    for (y = 0; y < 64; ++y) {
        p = pixel(0, y);
        for (x = 0; x < 32; ++x) {
            c = ((uint16_t)(y >> 3) << 5) + x;
            v = shapes[9 * map_of[c] + 1 + (y & 7)];
            for (bit = 0x80; bit; bit >>= 1, ++p)
                if (v & bit)
                    *p = ~*p;
        }
    }
    ZXN_WRITE_MMU0(PAGE_WORLD);
    ZXN_WRITE_MMU1(PAGE_SCRATCH);
    map_of = AT(WIN_B);
    shapes = AT(WIN_B + 768);
    p = tube_shape;
    for (y = 0; y < 128; ++y)
        for (x = 28; x < 32; ++x)
            *p++ = shapes[9 * map_of[((uint16_t)((y >> 3) + 8) << 5) + x] + 1 + (y & 7)];
    bar_paper = *pixel(BAR_X + 4, 57);
}

/* --- its parts -------------------------------------------------------------*/

BANK_ARRAY(uint8_t, line, 32);

void picture_at(uint8_t n, uint8_t x, uint8_t y)
{
    pic_t pic;
    uint8_t i, j, *p;

    pic_get(PICS_THINGS + n, &pic);
    for (j = 0; j < 32; ++j) {
        ZXN_WRITE_MMU1(pic.page);
        p = AT(WIN_B) + pic.off + ((uint16_t)j << 5);
        for (i = 0; i < 32; ++i)
            line[i] = p[i];
        p = pixel(x, y + j);
        for (i = 0; i < 32; ++i)
            p[i] = line[i] == PIC_TRANSPARENT ? 0 : thing_colours[line[i]];
    }
}

static uint8_t count_of(void)
{
    return weapon == 1 ? ammo : weapon == 2 ? bombs : weapon == 3 ? nukes : 0xFF;
}

static void weapon_show(void)
{
    uint16_t a = 0xC750 + 20 * weapon;

    print(a + 6, 1, 1);
    print(a + 13, 1, 6);
    picture_at((uint8_t)((orig_word(a + 2) - 0xA600) >> 7), 16, 16);
    if (weapon == 6)
        cell(6, 6, level, 0x47);
    if (weapon == 4)
        figures(pods, 2, 1, 6);
    was_power = ~power;
}

static const uint8_t round_body[8] = { 11, 13, 14, 15, 15, 14, 13, 11 };
BANK_TABLE(uint8_t, round);

static void wheel_show(uint8_t x, uint8_t turn)
{
    uint8_t y, v, bit, *p;

    for (y = 0; y < 8; ++y) {
        v = orig_byte(0xA271 + turn + y);
        p = pixel(x, 40 + y);
        for (bit = 0x80; bit; bit >>= 1)
            *p++ = v & bit ? round[y] : 0;
    }
}

static void charge_show(void)
{
    uint8_t x, y, *p, n = charge << 3, v;

    for (y = 0; y < 4; ++y) {
        p = pixel(BAR_X, BAR_Y + y);
        for (x = 0; x < 64; ++x, ++p) {
            v = bar_paper;
            if (x < n && (x & 3) != 3)
                /* yellow to red, lighter in the middle */
                v = (x < 32 ? 40 : x < 48 ? 88 : 48) + (y == 1 || y == 2 ? 6 : 4);
            *p = v;
        }
    }
}

static void lives_show(void)
{
    uint8_t n;

    for (n = 0; n < 4; ++n)
        print(n < lives ? 0xA4F5 : 0xBAF7, 26 + ((n & 1) << 1), 2 + (n & 2));
}

/* Row 7 is the only part of the tube that is in the panel: its red goes away
 * with the first unit, and comes back. */
static uint8_t red[6 * 16];

static void tube_top(uint8_t full)
{
    uint8_t x, y, *p, *keep = red, v;

    for (y = 58; y < 64; ++y) {
        p = pixel(240, y);
        for (x = 0; x < 16; ++x, ++p, ++keep) {
            v = *p;
            if (full)
                *p = *keep;
            else {
                *keep = v;
                if ((v >= 48 && v < 56) || (v >= 64 && v < 72))     /* red and crimson */
                    *p = 0;
            }
        }
    }
}

/* A lamp row's colour from the original's, as two shades. */
static const uint16_t bright_body[8] = { 0x0124, 0x0047, 0x00E4, 0x01A7, 0x005D, 0x011F, 0x01F8, 0x01FF };
BANK_TABLE(uint16_t, bright);

static void lamps_step(void)
{
    static uint16_t colours[2];
    uint8_t n, v;
    uint16_t a = lamp_at;

    if (orig_byte(a) == 0xFF)
        a = 0x82A6;
    lamp_at = a + 6;
    for (n = 0; n < 6; ++n) {
        v = orig_byte(a++);
        colours[0] = bright[v & 7];
        colours[1] = (bright[v & 7] >> 1) & 0x6D;
        if (!(v & 0x40))
            colours[0] = colours[1];
        sp_pal_9bit_load(RPC_SELECT_LAYER_2_PALETTE_1, (uint8_t)(LAMPS + 2 * n), (uint8_t *)colours, 2);
    }
    ++lamp_phase;
    colours[0] = bright[lamp_phase & 1 ? 6 : 2];
    sp_pal_9bit_load(RPC_SELECT_LAYER_2_PALETTE_1, SPARK, (uint8_t *)colours, 1);
    colours[0] = bright[lamp_phase & 7];
    sp_pal_9bit_load(RPC_SELECT_LAYER_2_PALETTE_1, (uint8_t)(SPARK + 1), (uint8_t *)colours, 1);
    colours[0] = bright[~lamp_phase & 7];
    sp_pal_9bit_load(RPC_SELECT_LAYER_2_PALETTE_1, (uint8_t)(SPARK + 2), (uint8_t *)colours, 1);
}

static uint8_t lamps_wait;

void panel_slow(uint8_t n)
{
    if (n < lamps_wait)
        lamps_wait -= n;
    else {
        lamps_wait = 4;
        lamps_step();
    }
}

/* What changed since the last time. */
void panel_step(void)
{
    uint8_t n;

    text_on(ON_PANEL);
    n = weapon;
    if (level != was_level) {
        was_level = level;
        was_weapon = 0xFF;
    }
    if (n != was_weapon) {
        was_weapon = n;
        weapon_show();
    }
    n = count_of();
    if (n != was_count) {
        was_count = n;
        if (n == 0xFF)
            print(0xBAB4, 13, 5);
        else
            figures(n, 2, 13, 5);
    }
    if (!weapon && power != was_power) {
        was_power = power;
        print(0xBBEE, 3, 6);
        figures_plain(power, 2, 6);
    }
    if (fuel_tens != was_tens) {
        was_tens = fuel_tens;
        wheel_show(17 * 8, fuel_tens);
    }
    if (fuel_units != was_units) {
        was_units = fuel_units;
        wheel_show(18 * 8, fuel_units);
    }
    if (charge != was_charge) {
        was_charge = charge;
        charge_show();
    }
    if (lives != was_lives) {
        was_lives = lives;
        lives_show();
    }
    if (score != was_score) {
        was_score = score;
        figures(score, 4, 13, 1);
    }
    if (!was_low && energy >= 7) {
        was_low = 1;
        tube_top(0);
    } else if (was_low && energy < 7) {
        was_low = 0;
        tube_top(1);
    }
    lamps_step();
}

void panel_all(void)
{
    text_on(ON_PANEL);
    print(0xBAA9, 13, 1);               /* 6 zeros, of which the score is 4, and the word */
    was_weapon = was_lives = was_level = 0xFF;
    was_count = 0xFE;
    was_tens = was_units = was_charge = 0xFF;
    was_score = ~score;
    was_power = ~power;
    panel_step();
}
