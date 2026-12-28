/* The clock, the keys, and the way into the banks. In main memory. */
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#include "game/game.h"

void *rules_entry(void *request);
void *view_entry(void *request);
void *flow_entry(void *request);
void *audio_tick(void);

volatile uint8_t frames;
uint8_t sixty, control, space_x, space_y, sprites_used, patterns_sent;
uint8_t own_keys[18];           /* the original's from the start, until the player chooses others */

/* --- the interrupt ---------------------------------------------------------*/

static uint8_t vectors[63];             /* 32-byte aligned, inside this */

/* The sound works in its own page and reads the tunes from the original's
 * memory, at the addresses that they had. */
static void frame_isr(void)
{
    uint8_t old = sp_mmu_slot_get(7);

    ++frames;
    ZXN_WRITE_MMU7(ORIG_PAGE(0xE000));
    sp_far8(audio_tick, PAGE_SOUND);
    ZXN_WRITE_MMU7(old);
}

void machine_on(void)
{
    sixty = sp_video_is_60hz();
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame_isr);
}

/* --- time ------------------------------------------------------------------*/

static uint8_t seen;

void frame_next(void)
{
    while (frames == seen)
        ;
    seen = frames;
}

void wait(uint8_t n)
{
    uint8_t from = frames;

    if (sixty)
        n += n / 5;
    while ((uint8_t)(frames - from) < n)
        ;
    seen = frames;
}

/* --- keys ------------------------------------------------------------------*/

uint8_t key_row(uint8_t high)
{
    return (uint8_t)~z80_inp((uint16_t)high << 8 | 0xFE) & 0x1F;
}

/* Right, left, down, up, fire: a half row and its bit. */
static const uint8_t key_sets[3][10] = {
    { 0xDF, 0x01, 0xDF, 0x02, 0xFD, 0x01, 0xFB, 0x01, 0x7F, 0x04 },     /* keyboard */
    { 0xEF, 0x08, 0xEF, 0x10, 0xEF, 0x04, 0xEF, 0x02, 0xEF, 0x01 },     /* Interface 2 */
    { 0xEF, 0x04, 0xF7, 0x10, 0xEF, 0x10, 0xEF, 0x08, 0xEF, 0x01 },     /* cursor and Protek */
};

uint8_t keys_read(void)
{
    const uint8_t *k;
    uint8_t bit, out = 0;

    if (control == 1)
        return z80_inp(0x001F) & 0x1F;
    if (control == 5) {
        static const uint8_t order[5] = { 1, 0, 3, 2, 4 };
        for (bit = 0; bit < 5; ++bit) {
            k = own_keys + 3 * order[bit];
            if (key_row(k[0]) & k[1])
                out |= 1 << bit;
        }
        return out;
    }
    k = key_sets[control ? control == 2 ? 1 : 2 : 0];
    for (bit = 1; bit != 0x20; bit <<= 1, k += 2)
        if (key_row(k[0]) & k[1])
            out |= bit;
    return out;
}

uint8_t any_key(void)
{
    return key_row(0x00);
}

void keys_up(void)
{
    uint8_t down;

    do {
        frame_next();
        down = any_key();
        if (control == 1)
            down |= keys_read();
    } while (down);
}

/* --- the original's bytes --------------------------------------------------*/

uint8_t orig_byte(uint16_t address)
{
    uint8_t v;

    ZXN_WRITE_MMU0(ORIG_PAGE(address));
    v = *AT(WIN_A + ORIG_OFS(address));
    ZXN_WRITE_MMU0(PAGE_WORLD);
    return v;
}

uint16_t orig_word(uint16_t address)
{
    uint8_t lo = orig_byte(address);

    return (uint16_t)orig_byte(address + 1) << 8 | lo;
}

/* --- the banks -------------------------------------------------------------*/

/* One request at a time in each bank: a bank never asks itself. */
uint8_t rules(uint8_t what, uint8_t n)
{
    static uint8_t request[2];

    request[0] = what;
    request[1] = n;
    return (uint8_t)(uint16_t)sp_far16_ptr(rules_entry, request, SP_BANK16(BANK_RULES));
}

void view(uint8_t what, uint8_t n)
{
    static uint8_t request[2];

    request[0] = what;
    request[1] = n;
    sp_far16_ptr(view_entry, request, SP_BANK16(BANK_VIEW));
}

uint8_t flow(uint8_t what, uint8_t n)
{
    static uint8_t request[2];

    request[0] = what;
    request[1] = n;
    return (uint8_t)(uint16_t)sp_far16_ptr(flow_entry, request, SP_BANK16(BANK_FLOW));
}

/* --- the sound -------------------------------------------------------------*/

volatile uint8_t tune_ask, tune_on, effect_ask[3];

void tune(uint8_t n)
{
    tune_on = 1;
    tune_ask = 0x80 | n;
}

void tune_stop(void)
{
    tune_ask = 0x40;
    tune_on = 0;
}

void tune_wait(void)
{
    while (tune_on && !any_key())
        ;
    tune_stop();
    seen = frames;
}

void effect(uint8_t n)
{
    static const uint8_t channel[EFFECTS] = { 0, 0, 0, 1, 2, 2, 0, 2, 2, 1, 2, 2, 1 };

    effect_ask[channel[n]] = n + 1;
}
