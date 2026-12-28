/* The pictures of what moves, as 4 bit sprite patterns in RAM, and pattern RAM
 * as a cache of them. */
#include <arch/zxn.h>

#include "spooge.h"
#include "sprite/sprite.h"
#include "view/view.h"

#define SLOTS   128
#define NONE    0xFF

static uint8_t pattern_colours_body[PATTERNS];
uint8_t *const pattern_colours = pattern_colours_body;  /* as BANK_ARRAY in game.h */
BANK_ARRAY(uint8_t, slot_of, PATTERNS); /* NONE: not in pattern RAM */
BANK_ARRAY(uint8_t, pattern_in, SLOTS); /* the pattern in each slot, or NONE */
BANK_ARRAY(uint8_t, used_at, SLOTS);    /* the picture that used it last */
BANK_ARRAY(uint8_t, to_send, SLOTS);
static uint8_t sending;
static uint8_t picture, next_slot;

static uint8_t *pattern_at(uint8_t n)
{
    ZXN_WRITE_MMU0(PAGE_PATTERNS + (n >> 6));
    return AT(WIN_A) + ((uint16_t)(n & 63) << 7);
}

/* 16 x 16 pixels of a picture in WIN_B. */
static void pattern_make(uint8_t n, const uint8_t *from, uint8_t row)
{
    uint8_t *to = pattern_at(n), y, x, v, colours = NONE, full = 0;

    for (y = 16; y; --y, from += row - 16)
        for (x = 8; x; --x) {
            v = *from++;
            if (v != PIC_TRANSPARENT) {
                colours = v & 0xF0;
                full = 1;
            }
            *to = v << 4;
            v = *from++;
            if (v != PIC_TRANSPARENT) {
                colours = v & 0xF0;
                full = 1;
            }
            *to++ |= v & 0x0F;
        }
    pattern_colours[n] = full ? colours : NONE;
}

static void four(uint8_t n, const uint8_t *from)
{
    pattern_make(n, from, 32);
    pattern_make(n + 1, from + 16, 32);
    pattern_make(n + 2, from + 512, 32);
    pattern_make(n + 3, from + 528, 32);
}

BANK_ARRAY(uint8_t, work, 1024);        /* a picture of 32 x 32 */

/* The player's frame: the original's runs, then the mask over them. */
static void player_make(uint8_t f)
{
    uint16_t a = orig_word(0xBB00 + 2 * f), n;
    uint8_t v, count, row = 0xFF, x, bit, *to;

    for (n = 0; n < 1024; ++n)
        work[n] = 0;
    while ((v = orig_byte(a++)) != 0) {
        count = orig_byte(a++);
        row += v >> 2;
        to = work + ((uint16_t)row << 5) + ((v & 3) << 3);
        for (; count; --count) {
            v = orig_byte(a++);
            for (bit = 0x80; bit; bit >>= 1)
                *to++ = v & bit ? 0xFF : 0;
        }
    }
    x = PAGE_PACKED + (PACKED_PLAYER >> 13);
    ZXN_WRITE_MMU1(x);
    to = AT(WIN_B) + ((uint16_t)f << 10);
    for (n = 0; n < 1024; ++n)
        work[n] ^= to[n];
    four(P_PLAYER + 4 * f, work);
}

/* The tube at the right, 16 lines from row * 16 on, in work: the bits that the
 * panel's code left in PAGE_WORLD, with the mask of the full or the empty tube. */
static void tube_part(uint8_t row, uint8_t empty)
{
    const uint8_t *shape = tube_shape + ((uint16_t)row << 6);
    uint8_t *mask = AT(WIN_B) + PACKED_TUBE + ((uint16_t)row << 9), *to = work, n, v, bit;

    if (empty)
        mask += 4096;
    ZXN_WRITE_MMU0(PAGE_WORLD);
    ZXN_WRITE_MMU1(PAGE_PACKED);
    for (n = 64; n; --n)
        for (v = *shape++, bit = 8; bit; --bit, v <<= 1)
            *to++ = (v & 0x80 ? 0xFF : 0) ^ *mask++;
}

BANK_ARRAY(uint8_t, full, 256);         /* 8 lines of 32 */

static void tube_make(void)
{
    uint8_t row, n;

    for (row = 0; row < 8; ++row) {
        tube_part(row, 0);
        pattern_make(P_RAIL + row, work, 32);
        pattern_make(P_TUBE + row * 3, work + 16, 32);
        n = 0;
        do full[n] = work[256 + n]; while (++n);
        tube_part(row, 1);
        pattern_make(P_TUBE + row * 3 + 2, work + 16, 32);
        do work[256 + n] = full[n]; while (++n);
        pattern_make(P_TUBE + row * 3 + 1, work + 16, 32);
    }
}

/* A glyph of 8 x 8 in the first corner. inner and outer are pixel values. */
static void glyph_make(uint8_t n, uint8_t code, uint8_t inner, uint8_t outer)
{
    uint8_t *to = pattern_at(n), y, x, v, near, k;
    uint8_t rows[8];

    for (y = 0; y < 128; ++y)
        to[y] = 0x33;
    for (y = 0; y < 8; ++y)
        rows[y] = orig_byte(0xBF7E + 8 * code + y);
    to = pattern_at(n);
    for (y = 0; y < 8; ++y)
        for (x = 0; x < 8; ++x) {
            if (!(rows[y] & (0x80 >> x)))
                continue;
            near = (y > 1 && y < 6) && (x > 1 && x < 6);
            v = near ? inner : outer;
            k = to[(y << 3) + (x >> 1)];
            to[(y << 3) + (x >> 1)] = x & 1 ? (k & 0xF0) | v : (k & 0x0F) | v << 4;
        }
    pattern_colours[n] = 0;
}

/* The flyer in the tunnel: 3 x 3 glyphs from code 3 on. */
static const uint8_t shade_body[18] = { 5, 4, 11, 10, 5, 4, 5, 6, 5, 4, 5, 6, 12, 13, 5, 4, 12, 13 };
BANK_TABLE(uint8_t, shade);

static void flyer_make(void)
{
    uint16_t n;
    uint8_t c, y, x, v;

    for (n = 0; n < 1024; ++n)
        work[n] = PIC_TRANSPARENT;
    for (c = 0; c < 9; ++c)
        for (y = 0; y < 8; ++y) {
            v = orig_byte(0xBF7E + 8 * (3 + c) + y);
            for (x = 0; x < 8; ++x, v <<= 1)
                if (v & 0x80)
                    work[((uint16_t)((c / 3 << 3) + y) << 5) + ((c % 3) << 3) + x] = 0xF0 | shade[2 * c + ((x ^ y) & 4 ? 1 : 0)];
        }
    four(P_FLYER, work);
}

static const uint8_t cool_body[9] = { 1, 2, 4, 5, 6, 7, 8, 9, 9 };
BANK_TABLE(uint8_t, cool);

void patterns_make(void)
{
    uint8_t n;
    uint8_t *to;
    pic_t pic;

    for (n = 0; n < 35; ++n) {
        pic_get(PICS_THINGS + n, &pic);
        ZXN_WRITE_MMU1(pic.page);
        four(P_THINGS + 4 * n, AT(WIN_B) + pic.off);
    }
    for (n = 0; n < 4; ++n)
        player_make(n);
    tube_make();
    for (n = 0; n < 8; ++n) {
        glyph_make(P_SPARK + n, 0x11 + n, 6, 4);
        glyph_make(P_PUFF + n, 0x11 + n, cool[n], cool[n + 1]);
    }
    flyer_make();
    glyph_make(P_BUBBLE, 0x11, 12, 11);
    to = pattern_at(P_BUBBLE);
    for (n = 0; n < 128; ++n)
        to[n] = 0x33;
    to[0] = 0x39; to[1] = 0x93;                 /* a ring of 4 pixels with a light */
    to[8] = 0x97; to[9] = 0x69;
    to[16] = 0x96; to[17] = 0x69;
    to[24] = 0x39; to[25] = 0x93;
    patterns_clear();
    ZXN_WRITE_MMU0(PAGE_WORLD);
}

void patterns_clear(void)
{
    uint8_t n;

    for (n = 0; n < SLOTS; ++n)
        pattern_in[n] = NONE;
    for (n = 0; n < PATTERNS; ++n)
        slot_of[n] = NONE;
    sending = 0;
}

/* The player's patterns in pattern RAM are not whole: send them again. */
void player_again(void)
{
    uint8_t n, s;

    for (n = 0; n < 16; ++n) {
        s = slot_of[P_PLAYER + n];
        if (s != NONE)
            pattern_in[s] = NONE;
        slot_of[P_PLAYER + n] = NONE;
    }
}

void patterns_picture(void)
{
    ++picture;
    sending = 0;
}

/* The patterns of n sprites that stay as they are: used in this picture too. */
void patterns_hold(const uint8_t *sprites, uint8_t n)
{
    uint8_t s;

    for (sprites += 3; n; --n, sprites += 5) {
        s = (uint8_t)(sprites[0] << 1);
        if (sprites[1] & 0x40)
            s |= 1;
        used_at[s & (SLOTS - 1)] = picture;
    }
}

uint8_t slot_get(uint8_t pattern)
{
    uint8_t s = slot_of[pattern], tries;

    if (s == NONE) {
        for (tries = SLOTS, s = next_slot; tries; --tries) {
            if (pattern_in[s] == NONE || used_at[s] != picture)
                break;
            s = (s + 1) & (SLOTS - 1);
        }
        if (!tries)
            return NONE;
        /* what the last picture shows is still on the screen: take another first */
        if (pattern_in[s] != NONE) {
            uint8_t o = s;
            for (tries = SLOTS; tries; --tries) {
                if (used_at[o] != picture && used_at[o] != (uint8_t)(picture - 1)) {
                    s = o;
                    break;
                }
                o = (o + 1) & (SLOTS - 1);
            }
            slot_of[pattern_in[s]] = NONE;
        }
        next_slot = (s + 1) & (SLOTS - 1);
        pattern_in[s] = pattern;
        slot_of[pattern] = s;
        to_send[sending++] = pattern;
    }
    used_at[s] = picture;
    return s;
}

void patterns_send(void)
{
    uint8_t n;

    for (n = 0; n < sending; ++n)
        sp_spr_4bpp_pattern_upload(slot_of[to_send[n]], 1, pattern_at(to_send[n]));
    patterns_sent = sending;
    sending = 0;
    ZXN_WRITE_MMU0(PAGE_WORLD);
}

static uint16_t chaos;

static uint8_t noise(void)
{
    chaos = chaos * 25173 + 13849;
    return chaos >> 8;
}

/* The player at a pad: pixels go away at random from his 4 patterns in pattern
 * RAM. step 0 starts, and later steps take more. */
void fall_apart(uint8_t step)
{
    uint8_t n, k, *p;
    uint16_t c;

    p = pattern_at(P_PLAYER);
    if (!step) {
        for (c = 0; c < 512; ++c)
            work[c] = p[c];
    }
    for (c = 0; c < 40; ++c) {
        k = noise();
        n = noise();
        p = work + (((uint16_t)(n & 1) << 8) | k);
        *p = n & 2 ? (*p & 0xF0) | 3 : (*p & 0x0F) | 0x30;
    }
    ZXN_WRITE_MMU0(PAGE_WORLD);
    for (n = 0; n < 4; ++n)
        if (slot_of[P_PLAYER + n] != NONE)
            sp_spr_4bpp_pattern_upload(slot_of[P_PLAYER + n], 1, work + ((uint16_t)n << 7));
}
