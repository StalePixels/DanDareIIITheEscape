/* The picture of the game: it reads the state of the rules and never changes it.
 *
 * V_PASS takes the state after a pass. V_MAKE works out one picture between the
 * last two passes, and V_SHOW puts it on the screen right after the interrupt. */
#include <arch/zxn.h>
#include <string.h>

#include "spooge.h"
#include "copper/copper.h"
#include "sprite/sprite.h"
#include "tilemap/tilemap.h"
#include "palette/palette.h"
#include "view/view.h"

/* --- places ----------------------------------------------------------------
 * World pixels are cells times 8. The view's corner is at screen 0, 64. */
#define VIEW_W  224
#define VIEW_Y  64

static uint8_t old_px, old_py;                  /* the pass before */
BANK_ARRAY(uint8_t, now_x, THINGS);
BANK_ARRAY(uint8_t, now_y, THINGS);
BANK_ARRAY(uint8_t, old_x, THINGS);
BANK_ARRAY(uint8_t, old_y, THINGS);
BANK_ARRAY(uint8_t, spark_x, SPARKS);           /* the pass before */
BANK_ARRAY(uint8_t, spark_y, SPARKS);
BANK_ARRAY(uint8_t, bubble_x, BUBBLES);
BANK_ARRAY(uint8_t, bubble_y, BUBBLES);
static int16_t cam_x, cam_y;
static uint8_t on, flyer;

/* --- sprites ---------------------------------------------------------------*/

static uint8_t attributes[128 * 5];
static uint8_t *put_at;

/* Sends n * 5 bytes of attributes from sprite 0 on. */
static void attributes_send(uint8_t n) __naked __z88dk_fastcall
{
    (void)n;
    __asm
    ld      a,l
    or      a
    ret     z
    ld      d,a
    xor     a
    ld      bc,0x303B
    out     (c),a
    ld      hl,_attributes
    ld      bc,0x0057
send:
    outi
    outi
    outi
    outi
    outi
    dec     d
    jr      nz,send
    ret
    __endasm;
}

/* A sprite at x, y of the screen. look is attribute byte 2 without its X bit:
 * the colours and the mirror. */
static int16_t put_x;
static uint8_t put_y;

static void put(uint8_t pattern, uint8_t look)
{
    uint8_t s, *p;

    if (sprites_used == 128)
        return;
    s = slot_get(pattern);
    if (s == 0xFF)
        return;
    p = put_at;
    *p++ = (uint8_t)put_x;
    *p++ = put_y;
    *p++ = look | (uint8_t)((uint16_t)put_x >> 8);
    *p++ = 0xC0 | (s >> 1);
    *p++ = s & 1 ? 0xC0 : 0x80;
    put_at = p;
    ++sprites_used;
}

/* A picture of 32 x 32: the parts that are in view and not empty. */
static void put_four(int16_t x, int16_t y, uint8_t pattern, uint8_t mirror)
{
    uint8_t sy, c;
    uint8_t *colours = pattern_colours + pattern;
    uint8_t first = mirror ? 1 : 0;

    if (x <= -32 || x >= VIEW_W || y <= VIEW_Y - 32 || y >= 192)
        return;
    sy = (uint8_t)y + 32;
    if (y > VIEW_Y - 16) {
        put_y = sy;
        if (x > -16) {
            c = colours[first];
            if (c != 0xFF) {
                put_x = x + 32;
                put(pattern + first, c | mirror);
            }
        }
        if (x < VIEW_W - 16) {
            c = colours[first ^ 1];
            if (c != 0xFF) {
                put_x = x + 48;
                put(pattern + (first ^ 1), c | mirror);
            }
        }
    }
    if (y < 192 - 16) {
        put_y = sy + 16;
        if (x > -16) {
            c = colours[first + 2];
            if (c != 0xFF) {
                put_x = x + 32;
                put(pattern + first + 2, c | mirror);
            }
        }
        if (x < VIEW_W - 16) {
            c = colours[(first ^ 1) + 2];
            if (c != 0xFF) {
                put_x = x + 48;
                put(pattern + (first ^ 1) + 2, c | mirror);
            }
        }
    }
}

/* --- between two passes ----------------------------------------------------*/

uint8_t part;                   /* how far to the new pass, in 256ths */

/* d * part, with d from -128 to 127:  return (int16_t)(int8_t)d * part; */
static int16_t scale(uint8_t d) __naked __z88dk_fastcall __preserves_regs(b,c,iyl,iyh)
{
    (void)d;
    __asm
    ld      a,(_part)
    ld      e,a
    ld      a,l
    or      a
    jp      m,scale_back
    ld      d,a
    mul     d,e
    ex      de,hl
    ret
scale_back:
    neg
    ld      d,a
    mul     d,e
    xor     a
    ld      l,a
    ld      h,a
    sbc     hl,de
    ret
    __endasm;
}

/* 8 pixels a cell, on the way from a to b. */
static int16_t between(uint8_t a, uint8_t b)
{
    uint8_t d = b - a;
    int16_t at = (int16_t)((uint16_t)a << 3);

    if (d)
        at += scale(d) >> 5;
    return at;
}

/* The same for pixels, from a to b. */
static uint8_t between_pixels(uint8_t a, uint8_t b)
{
    return a + (uint8_t)((uint16_t)scale(b - a) >> 8);
}

/* More than 4 cells between two places: a jump, with no way to show. */
#define APART(a, b) ((uint8_t)((uint8_t)((b) - (a)) + 4) > 8)

static void things_take(void)
{
    uint8_t n, jump;

    for (n = 0; n < THINGS; ++n) {
        old_x[n] = now_x[n];
        old_y[n] = now_y[n];
        now_x[n] = things[n].x;
        now_y[n] = things[n].y;
        jump = fresh[n];
        if (APART(old_x[n], now_x[n]))
            jump = 1;
        if (APART(old_y[n], now_y[n]))
            jump = 1;
        if (jump) {
            old_x[n] = now_x[n];
            old_y[n] = now_y[n];
        }
    }
}

/* --- the parts of a picture ------------------------------------------------*/

/* The 16 sprites of the tube stay as they are until the energy changes. */
static uint8_t tube_sprites[80];
static uint8_t tube_energy;

static void tube_make(void)
{
    uint8_t n, row, v, *keep = put_at, used = sprites_used;

    put_at = tube_sprites;
    for (n = 0, row = 8; n < 8; ++n, row += 2) {
        put_y = (row << 3) + 32;
        put_x = 256;
        put(P_RAIL + n, 0xE0);
        v = energy > row ? 2 : energy == row ? 1 : 0;
        put_x = 272;
        put(P_TUBE + n * 3 + v, 0xE0);
    }
    put_at = keep;
    sprites_used = used;
    tube_energy = energy;
}

static void tube_put(void)
{
    uint8_t n, *b = bubbles;

    for (n = 0; n < BUBBLES; ++n) {
        put_x = between_pixels(bubble_x[n], *b++) + 31;
        /* a bubble that starts again at the bottom does not glide there */
        put_y = (*b > bubble_y[n] ? *b : between_pixels(bubble_y[n], *b)) + 31;
        ++b;
        put(P_BUBBLE, 0xE0);
    }
    if (tube_energy != energy)
        tube_make();
    patterns_hold(tube_sprites, 16);
    memcpy(put_at, tube_sprites, sizeof tube_sprites);
    put_at += sizeof tube_sprites;
    sprites_used += 16;
}

static void things_put(void)
{
    uint8_t n = THINGS;

    do {
        --n;
        if (shown[n] == NO_PICTURE)
            continue;
        put_four(between(old_x[n], now_x[n]) - 24 - cam_x, between(old_y[n], now_y[n]) - cam_y, shown[n] << 2, 0);
    } while (n);
}

static const uint8_t spark_colours_body[8] = { 0xB0, 0xB0, 0xA0, 0xC0, 0xC0, 0xB0, 0xA0, 0xA0 };
BANK_TABLE(uint8_t, spark_colours);

static void small_put(void)
{
    uint8_t n, look, v;
    int16_t x, y;
    puff_t *p = puffs;
    spark_t *s = sparks;

    for (n = 0; n < PUFFS; ++n, ++p) {
        v = puff_shown[n];
        if (!v)
            continue;
        x = ((int16_t)p->x << 3) - cam_x;
        y = ((int16_t)p->y << 3) - cam_y;
        if (x > -8 && x < VIEW_W && y >= VIEW_Y - 8 && y < 192) {
            put_x = x + 32;
            put_y = (uint8_t)y + 32;
            put(P_PUFF - 0x11 + v, 0xD0);
        }
    }
    if (!boom_time)
        return;
    for (n = 0; n < SPARKS; ++n, ++s) {
        v = spark_glyph[n];
        if (!v)
            continue;
        look = spark_colours[s->colour & 7];
        put_x = between(spark_x[n], s->x) + 32;
        put_y = between_pixels(spark_y[n], s->y) + 32;
        put(P_SPARK - 0x11 + v, look);
    }
}

static void picture_make(uint8_t how_far)
{
    int16_t x, y;

    part = how_far;
    x = between(old_px, px);
    y = between(old_py, py);
    if (on) {
        drift_x += x - cam_x;
        drift_y += y - cam_y;
    }
    cam_x = x;
    cam_y = y;
    patterns_picture();
    put_at = attributes;
    sprites_used = 0;
    tube_put();
    if (flyer)
        put_four(96, 96, P_FLYER, 0);
    if (!on)
        return;
    things_put();
    if (!(safe & 1))
        put_four(96, 112, P_PLAYER + (pose << 2), facing == 1 ? 0 : SP_SPR_XMIRROR);
    small_put();
}

/* --- on the screen ---------------------------------------------------------*/

static uint8_t sprites_were;
static uint8_t scroll_x_high, scroll_x, scroll_y;

/* Below the panel, Layer 2 shows the space, with a scroll of its own. */
static void copper_set(uint8_t start)
{
    static uint16_t list[9];

    list[0] = SP_COPPER_WAIT(63, 40);
    list[1] = SP_COPPER_MOVE(0x12, BANK_SPACE);
    list[2] = SP_COPPER_MOVE(0x16, space_x);
    list[3] = SP_COPPER_MOVE(0x17, space_y);
    list[4] = SP_COPPER_WAIT(191, 40);
    list[5] = SP_COPPER_MOVE(0x12, BANK_PANEL);
    list[6] = SP_COPPER_MOVE(0x16, 0);
    list[7] = SP_COPPER_MOVE(0x17, 0);
    list[8] = SP_COPPER_HALT;
    if (start) {
        sp_copper_mode(SP_COPPER_STOP);
        sp_copper_load(0, list, 9);
        sp_copper_mode(SP_COPPER_FRAME);
    } else
        sp_copper_load(2, list + 2, 2);
}

static void picture_show(void)
{
    uint8_t n;
    uint8_t *p;
    int16_t v;

    if (on) {
        /* the tilemap's pixel at display 32, 96 is the view's corner */
        v = (cam_x - 32) % 320;
        if (v < 0)
            v += 320;
        ZXN_NEXTREGA(REG_TILEMAP_OFFSET_X_MSB, (uint8_t)(v >> 8));
        ZXN_NEXTREGA(REG_TILEMAP_OFFSET_X_LSB, (uint8_t)v);
        ZXN_NEXTREGA(REG_TILEMAP_OFFSET_Y, (uint8_t)(cam_y - 96));
        space_x = (uint8_t)(drift_x >> 4);
        v = (drift_y >> 4) % 192;
        space_y = (uint8_t)(v < 0 ? v + 192 : v);
        copper_set(0);
    }
    /* the sprites of the last picture that this one does not have */
    for (n = sprites_used, p = put_at; n < sprites_were; ++n) {
        *p++ = 0;
        *p++ = 0;
        *p++ = 0;
        *p++ = 0x40;
        *p++ = 0;
    }
    attributes_send(sprites_used > sprites_were ? sprites_used : sprites_were);
    sprites_were = sprites_used;
    patterns_send();
    if (on)
        stars_show();
}

/* --- requests --------------------------------------------------------------*/

static void pass_after(void)
{
    static uint8_t last_x, last_y;
    uint8_t jump = 0;

    old_px = last_x;
    old_py = last_y;
    if (APART(old_px, px))
        jump = 1;
    if (APART(old_py, py))
        jump = 1;
    if (jump) {
        old_px = px;
        old_py = py;
        cam_x = (int16_t)px << 3;
        cam_y = (int16_t)py << 3;
        cells_all();
    } else if (map_changed)
        cells_all();
    if (px != last_x || py != last_y)
        cells_move(old_px, old_py);
    map_changed = 0;
    last_x = px;
    last_y = py;
    things_take();
    palettes_step();
}

/* Before the pass: what the pass will move. */
static void small_keep(void)
{
    uint8_t n;

    for (n = 0; n < SPARKS; ++n) {
        spark_x[n] = sparks[n].x;
        spark_y[n] = sparks[n].y;
    }
    for (n = 0; n < BUBBLES; ++n) {
        bubble_x[n] = bubbles[2 * n];
        bubble_y[n] = bubbles[2 * n + 1];
    }
}

static uint8_t white[2];

static void init(void)
{
    uint8_t n;

    tiles_make();
    patterns_make();
    stars_make();
    /* the second palette of the tilemap: a flash */
    for (n = 0; n < 240; ++n) {
        white[1] = 1;
        white[0] = n & 1 ? 0xFF : n & 2 ? 0xFC : 0xF4;
        sp_pal_9bit_load(RPC_SELECT_TILEMAP_PALETTE_1, n, white, 1);
    }
    sp_spr_transparency_set(0xE3);
    ZXN_NEXTREG(REG_TILEMAP_TRANSPARENCY_INDEX, 0x03);
    ZXN_NEXTREG(REG_TILEMAP_BASE_ADDRESS, 0x80);        /* the start of page 14 */
    ZXN_NEXTREG(0x6F, 0x00);           /* the tiles, at 0x4000 */
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0x00);
    sp_tmap_clip_set(16, 127, 96, 223);
    sp_spr_clip_set(0, 255, 64, 191);
    sp_spr_hide_all(0, 127);
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SUL | 0x40);
}

void *view_entry(void *request)
{
    uint8_t what = ((uint8_t *)request)[0], n = ((uint8_t *)request)[1];

    switch (what) {
    case V_INIT:
        init();
        break;
    case V_ON:                          /* the panel at the top, the space below */
        copper_set(1);
        break;
    case V_OFF:                         /* no world, no things */
        on = 0;
        ZXN_NEXTREG(REG_TILEMAP_CONTROL, 0);
        stars_off();
        space_x = space_y = 0;
        copper_set(0);
        break;
    case V_PLACE:                       /* the world, at a new place */
        on = 1;
        map_changed = 1;
        player_again();
        tube_energy = 0;
        for (n = 0; n < THINGS; ++n)
            shown[n] = NO_PICTURE;
        small_keep();
        pass_after();
        old_px = px;
        old_py = py;
        cam_x = (int16_t)px << 3;
        cam_y = (int16_t)py << 3;
        ZXN_NEXTREG(REG_TILEMAP_CONTROL, 0x83);
        break;
    case V_STILL:
        small_keep();
        break;
    case V_PASS:
        pass_after();
        break;
    case V_MAKE:
        picture_make(n);
        break;
    case V_SHOW:
        picture_show();
        break;
    case V_FALL_APART:
        fall_apart(n);
        break;
    case V_FLASH:
        flash(n);
        break;
    case V_FLYER:
        flyer = 1;
        break;
    case V_FLYER_OFF:
        flyer = 0;
        break;
    }
    return 0;
}
