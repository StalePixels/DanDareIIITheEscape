/* The near stars: single pixels on Layer 2, over the space that the hardware
 * scrolls. The first places are the original's, and so are the speeds: an
 * eighth, a quarter or a half of the world's. */
#include <arch/zxn.h>

#include "spooge.h"
#include "view/view.h"

#define STARS   96

int16_t drift_x, drift_y;       /* the way of the view, in pixels, with no jumps */

uint8_t star_first[2 * STARS];          /* x, y */
uint8_t star_under[4 * STARS];          /* page, address, and the pixel that a star hides */
uint8_t star_count;                     /* how many of them */
uint8_t star_way[8];                    /* for each speed: x, y */
static int16_t shown_x = 0x7FFF, shown_y;

void stars_make(void)
{
    uint8_t n;
    uint8_t *to = star_first;
    uint16_t a = 0xBB08;

    for (n = 2 * STARS; n; --n)
        *to++ = orig_byte(a++);
}

/* Puts back what the stars hide, the last one first:
 *
 *     while (star_count) {
 *         --star_count;
 *         p = star_under + 4 * star_count;
 *         ZXN_WRITE_MMU1(p[0]);
 *         *(uint8_t *)(p[1] | p[2] << 8) = p[3];
 *     } */
static void under_back(void) __naked __preserves_regs(iyl,iyh)
{
    __asm
    ld      a,(_star_count)
    or      a
    ret     z
    ld      b,a
    ld      l,a
    ld      h,0
    add     hl,hl
    add     hl,hl
    ld      de,_star_under
    add     hl,de
    dec     hl
under_loop:
    ld      c,(hl)
    dec     hl
    ld      d,(hl)
    dec     hl
    ld      e,(hl)
    dec     hl
    ld      a,(hl)
    dec     hl
    nextreg 0x51,a
    ld      a,c
    ld      (de),a
    djnz    under_loop
    xor     a
    ld      (_star_count),a
    ret
    __endasm;
}

/* Draws all stars and keeps what they hide:
 *
 *     for (n = 0; n < STARS; ++n) {
 *         x = star_first[2 * n] - star_way[2 * (n & 3)];
 *         y = star_first[2 * n + 1] - star_way[2 * (n & 3) + 1];
 *         if (x >= 225)
 *             continue;
 *         x += space_x;
 *         y = (y & 127) + 64 + space_y;           modulo the 192 lines
 *         page = PAGE_SPACE + (y >> 5);
 *         p = WIN_B + ((y & 31) << 8) + x;
 *         keep page, p and *p in star_under;
 *         *p = 193 + 2 * (n & 3);                 4 stars of 2 shades: tools/art/colours.py
 *     } */
static void stars_put(void) __naked __preserves_regs(iyl)
{
    __asm
    push    ix
    ld      ix,_star_way
    ld      hl,_star_first
    ld      de,_star_under
    ld      b,96
star_loop:
    ld      a,(hl)
    inc     hl
    sub     a,(ix+0)
    cp      225
    jr      nc,star_out
    ld      c,a
    ld      a,(_space_x)
    add     a,c
    ld      c,a                 ; the low byte of the address
    ld      a,(hl)
    inc     hl
    push    hl
    sub     a,(ix+1)
    and     127
    add     a,64
    ld      hl,_space_y
    add     a,(hl)
    jr      c,star_wrap
    cp      192
    jr      c,star_line
star_wrap:
    sub     a,192
star_line:
    ld      l,a
    and     31
    or      0x20
    ld      h,a                 ; the high byte
    ld      a,l
    rlca
    rlca
    rlca
    and     7
    add     a,66
    nextreg 0x51,a
    ld      l,c
    ld      (de),a
    inc     de
    ld      a,l
    ld      (de),a
    inc     de
    ld      a,h
    ld      (de),a
    inc     de
    ld      a,(hl)
    ld      (de),a
    inc     de
    ld      a,b
    neg
    and     3
    add     a,a
    add     a,193
    ld      (hl),a
    ld      hl,_star_count
    inc     (hl)
    pop     hl
star_next:
    inc     ix
    inc     ix
    ld      a,b
    dec     a
    and     3
    jr      nz,star_same
    ld      ix,_star_way
star_same:
    djnz    star_loop
    pop     ix
    ret
star_out:
    inc     hl
    jr      star_next
    __endasm;
}

void stars_off(void)
{
    under_back();
    shown_x = 0x7FFF;
}

void stars_show(void)
{
    uint8_t v;

    if (drift_x == shown_x && drift_y == shown_y)
        return;
    under_back();
    shown_x = drift_x;
    shown_y = drift_y;
    star_way[0] = (uint8_t)(drift_x >> 3);
    star_way[1] = (uint8_t)(drift_y >> 3);
    v = (uint8_t)(drift_x >> 2);
    star_way[2] = v;
    star_way[4] = v;
    v = (uint8_t)(drift_y >> 2);
    star_way[3] = v;
    star_way[5] = v;
    star_way[6] = (uint8_t)(drift_x >> 1);
    star_way[7] = (uint8_t)(drift_y >> 1);
    stars_put();
}
