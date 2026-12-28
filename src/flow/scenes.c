/* The scenes around the play: logo, controls, title, messages. */
#include <arch/zxn.h>

#include "spooge.h"
#include "flow/flow.h"

/* One frame while the game waits: the panel and the tube go on. */
static void idle(void)
{
    frame_next();
    view(V_MAKE, 0);
    view(V_SHOW, 0);
    panel_slow(1);
}

/* The view with nothing but space. */
void screen_clear(void)
{
    view(V_OFF, 0);
    text_on(ON_SPACE);
    cells_clean(0, 8, 28, 16);
}

/* --- the logo --------------------------------------------------------------*/

#define SPARKLES 255
#define LIGHT 199

/* In PAGE_SCRATCH, which is in WIN_A for the logo. */
#define sx AT(WIN_A)
#define sy AT(WIN_A + 256)
#define under AT(WIN_A + 512)
#define live AT(WIN_A + 768)
#define dx ((int8_t *)AT(WIN_A + 1024))
#define dy ((int8_t *)AT(WIN_A + 1280))

void intro(void)
{
    uint8_t n, v, left;

    space_clean();
    text_on(ON_SPACE);
    print(0xF52C, 13, 8);
    wait(79);
    ZXN_WRITE_MMU0(PAGE_SCRATCH);
    for (n = 0; n < SPARKLES; ++n) {
        live[n] = 1;
        do v = rules(R_RANDOM, 0) & 0x3F; while (v >= 0x30);
        sx[n] = v + 0x68;
        sy[n] = (rules(R_RANDOM, 0) & 15) + 0x40;
        v = rules(R_RANDOM, 0) & 15;
        dx[n] = v == 8 ? 1 : v - 8;
        dy[n] = (rules(R_RANDOM, 0) & 15) - 8;
    }
    effect(E_SELECT);
    cells_clean(13, 8, 6, 2);
    for (n = 0; n < SPARKLES; ++n) {
        under[n] = *pixel(sx[n], sy[n]);
    }
    do {
        frame_next();
        if (any_key())
            break;
        left = 0;
        for (n = SPARKLES; n--; )
            if (live[n])
                *pixel(sx[n], sy[n]) = under[n];
        for (n = 0; n < SPARKLES; ++n) {
            if (!live[n])
                continue;
            v = sx[n] + dx[n];
            if (v < 8 || (uint8_t)(sy[n] + dy[n]) >= 0xA7) {
                live[n] = 0;
                continue;
            }
            sx[n] = v;
            sy[n] += dy[n];
            left = 1;
            under[n] = *pixel(sx[n], sy[n]);
            *pixel(sx[n], sy[n]) = LIGHT;
        }
    } while (left);
    space_clean();
}

/* --- the controls ----------------------------------------------------------*/

/* The strings of the six choices are parts of one string. The first byte of
 * each is its colour, and the chosen one is green. */
static const uint16_t choice_at[5] = { 0xFB2D, 0xFB5D, 0xFB71, 0xFB88, 0xFB96 };
#define OWN 0xFBA8

BANK_ARRAY(uint8_t, icon, 24);

static void controls_show(void)
{
    uint8_t n, i, j, *p;
    pic_t pic;

    text_on(ON_SPACE);
    for (n = 0; n < 6; ++n) {
        pic_get(PICS_MENU + n, &pic);
        for (j = 0; j < 24; ++j) {
            ZXN_WRITE_MMU1(pic.page);
            p = AT(WIN_B) + pic.off + (uint16_t)j * 24;
            for (i = 0; i < 24; ++i)
                icon[i] = p[i];
            p = pixel(48, (n << 5) + j);
            for (i = 0; i < 24; ++i)
                p[i] = icon[i];
        }
    }
    swap_at = control == 5 ? OWN : choice_at[control];
    swap_to = 0xE9;
    print(0xFB2D, 11, 1);
    swap_at = 0;
}

static uint8_t pressed_key(uint8_t *port, uint8_t *bit)
{
    /* the letters of the keys are at 0x859A: a half row and 5 codes */
    uint16_t a = 0x859A;
    uint8_t row, n, v, m;

    for (row = 8; row; --row, a += 6) {
        v = orig_byte(a);
        n = key_row(v);
        for (m = 1; m < 0x20; m <<= 1, ++a)
            if (n & m) {
                *port = v;
                *bit = m;
                return orig_byte(a + 1);
            }
        a -= 5;
    }
    return 0xFF;
}

static void key_name(uint8_t code, uint8_t x, uint8_t y)
{
    uint16_t a = 0xFDB4;

    if (code > 3) {
        cell(x, y, code, 0x46);
        return;
    }
    while (code)
        if (orig_byte(a++) == 0xFF)
            --code;
    print(a, x, y);
}

static void keys_choose(void)
{
    uint8_t n, i, code, port, bit;

    space_clean();
    for (n = 0; n < 6; ++n)
        own_keys[3 * n + 2] = 0xFF;
    print(0xFCE8, 1, 1);
    for (n = 0; n < 6; ++n) {
        for (;;) {
            frame_next();
            code = pressed_key(&port, &bit);
            if (code == 0xFF)
                continue;
            for (i = 0; i < 6 && own_keys[3 * i + 2] != code; ++i)
                ;
            if (i == 6)
                break;
        }
        own_keys[3 * n] = port;
        own_keys[3 * n + 1] = bit;
        own_keys[3 * n + 2] = code;
        key_name(code, 18, 5 + 3 * n);
        effect(E_BLAST);
    }
    wait(78);
    space_clean();
}

void controls_ask(void)
{
    static const uint8_t keys[6][2] = { { 0xFD, 1 }, { 0x7F, 16 }, { 0xFE, 8 }, { 0xFD, 4 }, { 0xFB, 4 }, { 0xFD, 8 } };
    uint8_t n;

    controls_show();
    keys_up();
    for (;;) {
        frame_next();
        for (n = 0; n < 6; ++n)
            if (key_row(keys[n][0]) & keys[n][1])
                break;
        if (n < 5) {
            if (n == control)
                continue;
            control = n;
            effect(E_BLAST);
            controls_show();
        } else if (n == 5) {
            keys_choose();
            control = 5;
            controls_show();
        } else if (keys_read() & KEY_FIRE)
            break;
    }
    space_clean();
}

/* --- the title -------------------------------------------------------------*/

/* Random colours cover the view from the top, and then it is empty. */
static void fade(void)
{
    uint8_t row, x, *p, y, v;

    for (row = 8; row < 24; ++row) {
        for (x = 0; x < 224; x += 8) {
            v = 104 + (rules(R_RANDOM, 0) & 31);
            for (y = 0; y < 8; ++y) {
                p = pixel(x, (row << 3) + y);
                p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = p[6] = v;
            }
        }
        if (row > 8)
            cells_clean(0, row - 1, 28, 1);
        idle();
    }
    cells_clean(0, 23, 28, 1);
}

void title(void)
{
    uint8_t v, n;

    screen_clear();
    print(0x7B48, 0, 9);
    keys_up();
    tune(0);
    for (;;) {
        idle();
        if (keys_read() & KEY_FIRE)
            break;
        v = key_row(0xF7);
        for (n = 1; v; ++n, v >>= 1)
            if (v & 1) {
                control = n;
                goto start;
            }
    }
start:
    tune_stop();
    fade();
}

/* --- messages over the world -----------------------------------------------*/

void message(uint16_t address, uint8_t x, uint8_t y, uint8_t tune_no)
{
    text_on(ON_WORLD);
    print(address, x, y);
    keys_up();
    tune(tune_no);
    tune_wait();
    space_clean();
}

uint8_t event_do(uint8_t n)
{
    switch (n) {
    case EV_SHOP:
        n = shop();
        space_clean();
        return n;
    case EV_DOOR_OPEN:
        message(0xBAD5, 9, 16, 3);
        break;
    case EV_DOOR_CLOSED:
        message(0xBAE1, 8, 16, 3);
        break;
    case EV_FALL:
        keys_up();
        tune(3);
        tune_wait();
        break;
    case EV_GAME_OVER:
        panel_step();
        message(0xE561, 8, 11, 4);
        break;
    case EV_ABORT:
        message(0xBEE1, 6, 11, 4);
        text_on(ON_SPACE);
        screen_clear();
        break;
    case EV_AMMO:
        panel_step();
        tune(2);
        tune_wait();
        break;
    case EV_POD:
    case EV_LEVEL:
        panel_step();
        tune(2);
        tune_wait();
        tune(5);
        tune_wait();
        break;
    }
    text_on(ON_SPACE);
    return 0;
}

void *flow_entry(void *request)
{
    uint8_t what = ((uint8_t *)request)[0], n = ((uint8_t *)request)[1], r = 0;

    switch (what) {
    case F_INIT:
        panel_make();
        break;
    case F_FONT:
        text_init();
        break;
    case F_INTRO:
        intro();
        controls_ask();
        break;
    case F_PANEL_ALL:
        panel_all();
        break;
    case F_PANEL:
        panel_step();
        break;
    case F_TITLE:
        title();
        break;
    case F_EVENT:
        r = event_do(n);
        break;
    case F_TUNNEL:
        tunnel();
        break;
    case F_CLEAR_ALL:
        space_clean();
        break;
    }
    return (void *)(uint16_t)r;
}
