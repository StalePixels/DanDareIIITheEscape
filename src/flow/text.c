/* Letters and glyphs on Layer 2, and the original's print strings: docs/map.md. */
#include <arch/zxn.h>
#include <string.h>

#include "spooge.h"
#include "flow/flow.h"

#define TEXT_COLOURS    104     /* 8 colours of 4 shades: tools/art/colours.py */
#define BEHIND     200     /* behind a text, in front of the world */
#define BEHIND_RED       201

BANK_ARRAY(uint8_t, letters, 96 * 8);   /* the ROM's, made bold as the original does */
BANK_ARRAY(uint8_t, glyph, 8);
BANK_ARRAY(uint8_t, keep, 8);
static uint8_t where, page_first, move_x, move_y;
#define USUAL_GLYPHS 0xBF7E
static uint16_t glyphs_at;      /* codes below 0x20: a print string can choose others */
uint16_t swap_at;
uint8_t swap_to;

/* Before anything is mapped over the ROM. */
void text_init(void)
{
    uint8_t *from = AT(0x3D00), *to = letters, v;
    uint16_t n;

    for (n = 0; n < 96 * 8; ++n) {
        v = *from++;
        *to++ = v | v << 1;
    }
    glyphs_at = USUAL_GLYPHS;
}

void text_on(uint8_t w)
{
    where = w;
    page_first = w == ON_PANEL ? PAGE_PANEL : PAGE_SPACE;
    move_x = w == ON_WORLD ? space_x : 0;
    move_y = w == ON_WORLD ? space_y : 0;
}

uint8_t *pixel(uint8_t x, uint8_t y)
{
    if (y >= (uint8_t)(192 - move_y))
        y -= (uint8_t)(192 - move_y);
    else
        y += move_y;
    x += move_x;
    ZXN_WRITE_MMU1(page_first + (y >> 5));
    return AT(WIN_B) + ((uint16_t)(y & 31) << 8) + x;
}

/* One line of 8 pixels of the space as it was. */
static void line_clean(uint8_t x, uint8_t y)
{
    uint8_t n, *to;

    if (y >= (uint8_t)(192 - move_y))
        y -= (uint8_t)(192 - move_y);
    else
        y += move_y;
    x += move_x;
    ZXN_WRITE_MMU1(PAGE_CLEAN + (y >> 5));
    for (n = 0; n < 8; ++n, ++x)
        keep[n] = *(AT(WIN_B + ((uint16_t)(y & 31) << 8) + x));
    ZXN_WRITE_MMU1(PAGE_SPACE + (y >> 5));
    x -= 8;
    to = AT(WIN_B) + ((uint16_t)(y & 31) << 8);
    for (n = 0; n < 8; ++n, ++x)
        to[x] = keep[n];
}

void cells_clean(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t i, j;

    x <<= 3;
    y <<= 3;
    for (j = h << 3; j; --j, ++y)
        for (i = 0; i < w; ++i)
            line_clean(x + (i << 3), y);
}

void space_clean(void)
{
    uint8_t n;

    for (n = 0; n < 6; ++n) {
        ZXN_WRITE_MMU0(PAGE_CLEAN + n);
        ZXN_WRITE_MMU1(PAGE_SPACE + n);
        memcpy(AT(WIN_B), AT(WIN_A), 0x2000);
    }
    ZXN_WRITE_MMU0(PAGE_WORLD);
}

/* 8 pixels: the colour in the high byte of look where its low byte has a set
 * bit, and those of `clean` elsewhere.
 *
 *     for (i = 8; i; --i, look <<= 1, ++clean, ++to)
 *         *to = look & 0x80 ? look >> 8 : *clean;      with the high byte as it was */
static void line_put(const uint8_t *clean, uint8_t *to, uint16_t look) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)clean; (void)to; (void)look;
    __asm
    pop     af
    pop     hl                  ; clean
    pop     de                  ; to
    pop     bc                  ; B the colour, C the bits
    push    af
    ld      a,b
    ld      b,8
line_pixel:
    rl      c
    jr      c,line_ink
    ldi
    inc     bc                  ; ldi took one from BC
    djnz    line_pixel
    ret
line_ink:
    ld      (de),a
    inc     de
    inc     hl
    djnz    line_pixel
    ret
    __endasm;
}

void cell(uint8_t x, uint8_t y, uint8_t code, uint8_t look)
{
    const uint8_t *s;
    uint8_t *to, row, bit, v, ink, paper = look >> 3 & 7, px0 = x << 3, i;

    if (code == 0x20)
        return;
    if (code == 0x40)
        s = letters;
    else if (code < 0x20) {
        for (row = 0; row < 8; ++row)
            glyph[row] = orig_byte(glyphs_at + ((uint16_t)code << 3) + row);
        s = glyph;
    }
    else
        s = letters + ((uint16_t)(code - 0x20) << 3);
    y <<= 3;
    if (where == ON_SPACE && !paper) {
        /* letters on the space: 8 lines in one page, from the clean copy */
        uint16_t from = ((uint16_t)(y & 31) << 8) + px0;
        uint8_t *clean = AT(WIN_A) + from;

        to = AT(WIN_B) + from;
        ZXN_WRITE_MMU0(PAGE_CLEAN + (y >> 5));
        ZXN_WRITE_MMU1(PAGE_SPACE + (y >> 5));
        for (row = 0; row < 8; ++row, clean += 256, to += 256)
            line_put(clean, to, (uint16_t)(uint8_t)(TEXT_COLOURS + ((look & 7) << 2) + (row >> 1)) << 8 | *s++);
        ZXN_WRITE_MMU0(PAGE_WORLD);
        return;
    }
    for (row = 0; row < 8; ++row, ++y) {
        v = *s++;
        ink = TEXT_COLOURS + ((look & 7) << 2) + (row >> 1);
        to = pixel(px0, y);
        i = (uint8_t)(uint16_t)to;
        to -= i;                        /* X goes round in its line */
        for (bit = 0x80; bit; bit >>= 1, ++i) {
            if (v & bit)
                to[i] = ink;
            else if (paper)
                to[i] = paper == 2 ? BEHIND_RED : TEXT_COLOURS + (paper << 2) + 1;
            else if (where == ON_PANEL)
                to[i] = 0;
            else
                to[i] = BEHIND;
        }
    }
}

/* A byte of a string. orig_byte puts WIN_A back. */
static uint16_t at;
static uint8_t next(void)
{
    uint8_t v = at == swap_at ? swap_to : orig_byte(at);

    ++at;
    return v;
}

void print(uint16_t address, uint8_t x, uint8_t y)
{
    uint8_t v, n, m, i, j, look = 0x47, count = 0;
    uint16_t again = 0;

    at = address;
    while ((v = next()) != 0xFF) {
        if (v < 0x5B)
            cell(x++, y, v, look);
        else if (v < 0x8C)
            y += v - 0x73;
        else if (v < 0xCD)
            x += v - 0xAC;
        else if (v < 0xE6) {
            for (n = v - 0xCD, m = next(); n; --n)
                cell(x, y++, m, look);
        } else if (v < 0xED)
            look = v - 0xA5;
        else if (v < 0xF4)
            look = v - 0xEC;
        else if (v == 0xF4) {
            count = next() - 1;
            again = at;
        } else if (v == 0xF5) {
            if (count) {
                --count;
                at = again;
            }
        } else if (v == 0xF6) {
            glyphs_at = orig_word(at);
            at += 2;
        } else if (v == 0xF7)
            at = orig_word(at);
        else if (v == 0xF8)
            look = next();
        else if (v == 0xF9) {
            n = next();
            m = next();
            v = next();
            for (j = 0; j < m; ++j)
                for (i = 0; i < n; ++i)
                    cell(x + i, y + j, v, look);
        } else if (v == 0xFA) {
            n = next();
            for (v = next(); n; --n)
                cell(x++, y, v, look);
        }
    }
}

static const uint16_t tens_body[5] = { 1, 10, 100, 1000, 10000 };
BANK_TABLE(uint16_t, tens);

/* All digits, bright white. */
void figures(uint16_t n, uint8_t places, uint8_t x, uint8_t y)
{
    uint8_t d;

    while (places) {
        --places;
        for (d = '0'; n >= tens[places]; ++d)
            n -= tens[places];
        cell(x++, y, d, 0x47);
    }
}

/* With no zeros in front. */
void figures_plain(uint16_t n, uint8_t x, uint8_t y)
{
    uint8_t places = 1;

    while (places < 5 && n >= tens[places])
        ++places;
    figures(n, places, x, y);
}
