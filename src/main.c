/* Start-up, the loads, and the loop of the play. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "spooge.h"
#include "game/game.h"

/* --- loads -----------------------------------------------------------------*/

/* Copies n bytes of the original, to main memory or to PAGE_WORLD in WIN_A. */
static void world_copy(uint8_t *to, uint16_t from, uint16_t n)
{
    for (; n; --n, ++from) {
        ZXN_WRITE_MMU1(ORIG_PAGE(from));
        *to++ = *AT(WIN_B + ORIG_OFS(from));
    }
}

static void world_make(void)
{
    static uint8_t codes[0x2A];
    uint16_t n;

    ZXN_WRITE_MMU0(PAGE_WORLD);
    world_copy(object_data, 0xE135, 3 * OBJECTS);
    world_copy(pad_data, 0x9122, sizeof pad_data);
    world_copy(script, SCRIPT_AT, SCRIPT_LEN);
    world_copy(thing_data, THING_AT, THING_LEN);
    world_copy(spawn_data, 0xBD00, SPAWN_LEN);
    world_copy(own_keys, 0xDEB9, sizeof own_keys);
    /* the map, with each code changed through a table, and solid below it */
    world_copy(map, 0xF500, sizeof codes);
    memcpy(codes, map, sizeof codes);
    world_copy(map, 0x9400, MAP_W * MAP_H);
    for (n = 0; n < MAP_W * MAP_H; ++n)
        map[n] = codes[map[n]];
    memset(map + MAP_W * MAP_H, 0x80, MAP_W * (64 - MAP_H));
}

/* The clean copy of the space, before anything is drawn on it. */
static void space_keep(void)
{
    uint8_t n;

    for (n = 0; n < 6; ++n) {
        ZXN_WRITE_MMU0(PAGE_CLEAN + n);
        ZXN_WRITE_MMU1(PAGE_SPACE + n);
        memcpy(AT(WIN_A), AT(WIN_B), 0x2000);
    }
    ZXN_WRITE_MMU0(PAGE_WORLD);
}

static void loads(void)
{
    uint8_t bad = load_group(GROUP_TILES);

    bad |= load_group(GROUP_THINGS);
    bad |= load_group(GROUP_MENU);
    bad |= load_palette(SET_TILES, RPC_SELECT_TILEMAP_PALETTE_0);
    bad |= load_palette(SET_THINGS, RPC_SELECT_SPRITES_PALETTE_0);
    bad |= load_palette(SET_SPACE, RPC_SELECT_LAYER_2_PALETTE_1);
    if (bad) {
        ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);  /* the card failed after the start-up */
        ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, 40);
        for (;;)
            ;
    }
}

/* --- the play --------------------------------------------------------------*/

/* The original's pass takes about 267,700 T-states of 3.5 MHz. A frame of the
 * Next has 311 lines of 228 of them at 50 Hz, and 264 lines at 60 Hz. */
#define STEP_50     17359       /* 65536ths of a pass in a frame */
#define STEP_60     14736

uint16_t pictures_made, pictures_late;
static uint32_t phase;
static uint8_t before;

static void clock_start(void)
{
    phase = 0;
    frame_next();
    before = frames;
}

/* One picture at the present phase, and the time that goes by. */
static void picture(void)
{
    uint8_t n;

    view(V_MAKE, (uint8_t)(phase >> 8));
    frame_next();
    view(V_SHOW, 0);
    n = frames - before;
    before = frames;
    ++pictures_made;
    if (n > 1) {
        ++pictures_late;
        if (n > 3)
            n = 3;
    }
    for (; n; --n)
        phase += sixty ? STEP_60 : STEP_50;
}

static void sounds_play(void)
{
    static uint8_t charged;

    if (sounds & S_SHOT)
        effect(weapon == 2 ? E_SHOT2 : charged >= 8 ? E_SHOT3 : charged >= 4 ? E_SHOT2 : E_SHOT);
    charged = charge;
    if (sounds & S_BLAST)
        effect(E_BLAST);
    else if (sounds & S_SPARKS)
        effect(E_SPARKS);
    if (sounds & S_CHARGE)
        effect(E_CHARGE);
    if (sounds & S_SELECT)
        effect(E_SELECT);
    else if (sounds & S_PUMP)
        effect(E_PUMP);
    else if (sounds & S_SAFE)
        effect(E_SAFE);
    else if (sounds & S_JET)
        effect(E_JET);
}

/* From one pad to another. */
static void jump(void)
{
    uint8_t n;

    effect(E_PAD);
    for (n = 0; n < 90; ++n) {
        view(V_MAKE, 255);
        frame_next();
        view(V_SHOW, 0);
        view(V_FALL_APART, n);
    }
    flow(F_TUNNEL, 0);
    if (!dying)
        rules(R_PLACE, 0);
    view(V_PLACE, 1);
}

static void nuke(void)
{
    uint8_t n;

    effect(E_HIT);
    for (n = 0; n < 24; ++n) {
        view(V_FLASH, n & 2);
        view(V_MAKE, 255);
        frame_next();
        view(V_SHOW, 0);
    }
    view(V_FLASH, 0);
}

/* Until the game ends. */
static void play(void)
{
    uint8_t n, e;

    view(V_PLACE, 0);
    flow(F_PANEL_ALL, 0);
    clock_start();
    for (;;) {
        view(V_STILL, 0);
        keys = keys_read();
        e = rules(R_BEGIN, 0);
        if (e != EV_NONE) {
            view(V_MAKE, 255);
            frame_next();
            view(V_SHOW, 0);
            if (e == EV_PAD)
                jump();
            else {
                if (flow(F_EVENT, e))
                    return;
                view(V_PLACE, 1);
            }
            keys = keys_read();
            clock_start();
        }
        rules(R_REST, 0);
        sounds_play();
        view(V_PASS, 0);
        flow(F_PANEL, 0);
        for (n = 0; n < event_count; ++n) {
            e = events[n];
            if (e == EV_LIFE_LOST)
                continue;
            if (e != EV_GAME_OVER) {    /* that one leaves the last picture */
                view(V_MAKE, 255);
                frame_next();
                view(V_SHOW, 0);
            }
            if (e == EV_NUKE)
                nuke();
            else
                flow(F_EVENT, e);
            if (e == EV_GAME_OVER)
                return;
            clock_start();
        }
        n = key_row(0x7F);
        n &= key_row(0xFE);
        if (!pending && n & 1) {
            flow(F_EVENT, EV_ABORT);
            return;
        }
        if (key_row(own_keys[15]) & own_keys[16]) {     /* the pause */
            keys_up();
            while (!any_key())
                ;
            clock_start();
        }
        if (phase >= 0x10000)
            phase -= 0x10000;
        while (phase < 0x10000)
            picture();
    }
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    loads();
    /* No file calls from here on: the program takes all of the memory. */
    flow(F_FONT, 0);
    space_keep();
    world_make();
    ZXN_NEXTREG(REG_PERIPHERAL_3, 0x5A);    /* three AYs, the DACs, no contention */
    facing = 1;
    machine_on();
    flow(F_INIT, 0);
    view(V_INIT, 0);
    while (frames < 150)                    /* the loading screen, for 3 seconds at least */
        ;
    flow(F_CLEAR_ALL, 0);
    ZXN_NEXTREG(REG_LAYER_2_RAM_BANK, BANK_SPACE);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_ENABLE_LAYER_2_PALETTE_1);
    flow(F_INTRO, 0);
    rules(R_NEW, 0);
    flow(F_PANEL_ALL, 0);
    view(V_ON, 0);
    for (;;) {
        rules(R_NEW, 0);
        flow(F_PANEL_ALL, 0);
        flow(F_TITLE, 0);
        play();
        view(V_OFF, 0);
    }
}
