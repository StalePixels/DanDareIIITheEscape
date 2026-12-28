/* The terminal: text that is typed at the bottom and scrolls up. */
#include <string.h>
#include <arch/zxn.h>

#include "flow/flow.h"

#define ACROSS 28
BANK_ARRAY(uint8_t, page, 16 * ACROSS); /* the text on the screen, rows 8 to 23 */
#define AT_CELL(y, x) ((uint16_t)(y) * ACROSS + (x))
static uint8_t column;

static void line_show(uint8_t y)
{
    uint8_t x;

    for (x = 0; x < ACROSS; ++x)
        cell(x, 8 + y, page[AT_CELL(y, x)], 0x44);
}

static void line_new(void)
{
    uint8_t y, x, v;

    for (y = 0; y < 15; ++y)
        for (x = 0; x < ACROSS; ++x) {
            v = page[AT_CELL(y + 1, x)];
            if (v == page[AT_CELL(y, x)])
                continue;
            page[AT_CELL(y, x)] = v;
            cell(x, 8 + y, v, 0x44);
        }
    memset(page + AT_CELL(15, 0), 0x40, ACROSS);
    line_show(15);
    column = 0;
}

/* The down key shows the next weapon, once for a press. */
static uint8_t held;
static void look_on(void)
{
    frame_next();
    view(V_MAKE, 0);
    view(V_SHOW, 0);
    if (!(keys_read() & KEY_DOWN))
        held = 0;
    else if (!held) {
        held = 1;
        effect(E_SELECT);
        rules(R_WEAPON_NEXT, 0);
    }
    panel_step();
    text_on(ON_SPACE);
}

static void type(uint16_t at)
{
    uint8_t v;

    line_new();
    while ((v = orig_byte(at++)) != 0xFF) {
        if (v == 0xF2) {
            cell(column, 23, 0x40, 0x44);
            line_new();
            continue;
        }
        if (v == ' ')
            v = 0x40;
        page[AT_CELL(15, column)] = v;
        cell(column++, 23, v, 0x44);
        if (column < ACROSS)
            cell(column, 23, 0x40, 0x7F);       /* the cursor */
        effect(E_CLICK);
        look_on();
    }
    if (column < ACROSS)
        cell(column, 23, 0x40, 0x44);
}

static uint8_t choice(void)
{
    uint8_t v, n;

    keys_up();
    for (;;) {
        look_on();
        v = key_row(0xF7);
        for (n = 1; n < 6; ++n, v >>= 1)
            if (v & 1)
                return n;
        if (key_row(0xEF) & 0x10)
            return 6;
    }
}

static void say(uint16_t at)
{
    type(at);
    wait(78);                           /* the original's delay */
    keys_up();
}

uint8_t shop(void)
{
    static const uint16_t full[5] = { 0, 0, 0xE574, 0x7D9D, 0x7D7C };
    static const uint8_t sings[5] = { 0, 5, 1, 5, 5 };
    uint8_t n, r;

    screen_clear();
    memset(page, 0x40, 16 * ACROSS);
    held = 1;
    rules(R_WEAPON_FIRST, 0);
    for (;;) {
        type(0x7C17);
again:
        n = choice();
        if (n == 6)
            return 0;
        if (n == 5) {
            if (pods < 50) {
                say(0x9335);
                continue;
            }
            type(0x7DC8);
            tune(0);
            tune_wait();
            return 1;
        }
        r = rules(R_BUY, n);
        if (r) {
            say(r == 1 ? 0xE598 : full[n]);
            continue;
        }
        panel_step();
        text_on(ON_SPACE);
        tune(sings[n]);
        tune_wait();
        rules(R_WEAPON_FIRST, 0);
        panel_step();
        text_on(ON_SPACE);
        goto again;
    }
}
