/* Runs the original's code and src/rules side by side with the same keys, and
 * compares the state after each pass.
 *
 *   compare MEMORY SEED PASSES
 *
 * MEMORY is what tools/map/memory.py writes. The keys are random and held for
 * some passes. Now and then both games get the same new place, weapons or
 * energy, so that every thing, death and pad comes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "z80.h"
#include "../../src/rules/rules.h"

static int title;                       /* the title waits for key 1, the joystick */
static u8 port_in(u16 p) { return (p & 255) == 0x1F ? keys : title && p == 0xF7FE ? 0xFE : 0xFF; }
static u8 read_r(void) { return 0; }
static long passes;
static int games, seen[16], kinds[256];

static void until(u16 stop)
{
    unsigned long long end = ticks + 400000000ULL;
    do {
        step();
        Z.halted = 0;
        if (ticks > end || Z.pc < 0x4000) {
            printf("the original is lost at %04x, pass %ld\n", Z.pc, passes);
            exit(2);
        }
    } while (Z.pc != stop);
}

static const char *bad(void)
{
    static char t[200];
    int i, j;
#define SAME(name, mine, at) if ((uint8_t)(mine) != M[at]) { sprintf(t, "%s is %02x, the original has %02x", name, (uint8_t)(mine), M[at]); return t; }
#define SAME2(name, mine, at) if ((uint16_t)(mine) != rd16(at)) { sprintf(t, "%s is %04x, the original has %04x", name, (uint16_t)(mine), rd16(at)); return t; }
    SAME("px", px, 0x5E35) SAME("py", py, 0x5E36) SAME("pose", pose, 0x5E12) SAME("clock", clock, 0x5E14)
    SAME2("seed", seed, 0xDE34) SAME("dying", dying, 0x5E26) SAME("safe", safe, 0x5E27) SAME("lives", lives, 0x5E4B)
    SAME("ammo", ammo, 0x5E45) SAME("bombs", bombs, 0x5E47) SAME("nukes", nukes, 0x5E49) SAME("pods", pods, 0x5E5E)
    SAME("energy", energy, 0x5E4D) SAME("tens", fuel_tens, 0x5E2C) SAME("units", fuel_units, 0x5E2E)
    SAME2("fuel_change", fuel_change, 0x5E30) SAME2("score", score, 0x5E10) SAME2("power", power, 0x5E53)
    SAME("pending", pending, 0x5E1B) SAME("charge", charge, 0x5E1D) SAME("damage", damage, 0x5E21)
    SAME("boom", boom_time, 0x5E13) SAME("weapon", weapon, 0x5E59) SAME("level", level, 0xC7DA)
    SAME("pad", pad_now, 0x90B0) SAME("here", here, 0x5E22) SAME("below", below, 0x5E15) SAME("above", above, 0x5E16)
    SAME("left", left, 0x5E18) SAME("right", right, 0x5E19) SAME("moved", moved, 0x5E38) SAME("chance", chance, 0x5E1F)
    for (i = 0; i < 7; ++i) SAME("weapon_on", weapon_on[i], 0xC750 + 20 * i)
    for (i = 0; i < THINGS; ++i) {
        thing_t *q = things + i;
        u16 a = 0x5E7C + 16 * i;
        sprintf(t, "thing %d: ", i);
        if (!(q->f1 & 1) && !(M[a + 2] & 1)) continue;
        if (q->x != M[a] || q->y != M[a + 1] || q->f1 != M[a + 2] || q->f2 != M[a + 3] || q->life != M[a + 5] || q->pic != rd16(a + 6)
            || q->move != rd16(a + 8) || q->score != M[a + 10] || q->hp != M[a + 11] || q->power != M[a + 13]) {
            for (j = 0; j < 16; ++j) sprintf(t + strlen(t), " %02x", M[a + j]);
            sprintf(t + strlen(t), " mine %02x %02x %02x %02x life %02x pic %04x move %04x score %02x hp %02x power %02x", q->x, q->y, q->f1, q->f2, q->life, q->pic, q->move, q->score, q->hp, q->power);
            return t;
        }
        kinds[q->score * 7 % 256] = 1;
    }
    for (i = 0; i < PUFFS; ++i) {
        SAME("puff x", puffs[i].x, 0x5C29 + 3 * i)
        if (puffs[i].x != 0xFF) { SAME("puff y", puffs[i].y, 0x5C2A + 3 * i) SAME("puff glyph", puffs[i].glyph, 0x5C2B + 3 * i) }
    }
    if (boom_time) for (i = 0; i < SPARKS; ++i) {
        SAME("spark x", sparks[i].x, 0x5C59 + 5 * i)
        if (!(sparks[i].x & 0x80)) SAME("spark y", sparks[i].y, 0x5C5A + 5 * i)
    }
    for (i = 0; i < 2 * BUBBLES; ++i) SAME("bubble", bubbles[i], 0xBE22 + i)
    for (i = 0; i < MAP_W * MAP_H; ++i) if (map[i] != M[0x9400 + i]) {
        sprintf(t, "map %d,%d is %02x, the original has %02x", i % 64, i / 64, map[i], M[0x9400 + i]); return t; }
    return 0;
}

static void die_now(const char *t)
{
    printf("DIFFERENT at pass %ld, player at %d,%d, keys %02x, last events", passes, px, py, keys);
    { int i; for (i = 0; i < event_count; ++i) printf(" %d", events[i]); }
    printf(", dying %d here %02x weapon %d: %s\n", dying, here, weapon, t);
    exit(1);
}

static void check(void) { const char *t = bad(); if (t) die_now(t); }

static void ret_at(u16 a) { M[a] = 0xC9; }

static void both(void)                  /* a new place or state for both */
{
    int i;
    switch (rand() % 10) {
    case 0: case 1: case 2: {           /* near an object, or anywhere that is free */
        int x, y;
        if (rand() & 1) {
            i = rand() % 100;
            x = ((object_data[3 * i] | object_data[3 * i + 1] << 8) - 0x9400) % 64 * 4 - 12 + rand() % 3 - 1;
            y = ((object_data[3 * i] | object_data[3 * i + 1] << 8) - 0x9400) / 64 * 4 - 6 + rand() % 3 - 1;
        } else { x = rand() % 230; y = rand() % 180; }
        if (x < 0 || y < 0 || map[(y + 6) / 4 * 64 + (x + 12) / 4] & 0x80 || !map[(y + 6) / 4 * 64 + (x + 12) / 4]) return;
        px = M[0x5E35] = x; py = M[0x5E36] = y;
        break; }
    case 3: bombs = M[0x5E47] = 5; nukes = M[0x5E49] = 3; weapon_on[2] = M[0xC778] = 1; weapon_on[3] = M[0xC78C] = 1; break;
    case 4: energy = M[0x5E4D] = 6; fuel_tens = M[0x5E2C] = 8 * (rand() % 10); break;
    case 5: ammo = M[0x5E45] = rand() % 99; break;
    case 6: i = rand() % 6; px = M[0x5E35] = pad_data[3 * i]; py = M[0x5E36] = pad_data[3 * i + 1];
        level = M[0xC7DA] = rand() % 6 == 5 ? 'N' : '0' + rand() % 5; if (i & 1) { weapon_on[6] = M[0xC7C8] = 1; } break;
    case 8: case 9:                     /* a weak boss, and its pod at the player */
        for (i = 0; i < SHOT_FIRST; ++i) {
            thing_t *q = things + i;
            if ((q->f1 & 1) && (q->f2 & F_BOSS)) q->hp = M[0x5E7C + 16 * i + 11] = 0;
            if ((q->f1 & 0x51) == 0x51) { q->x = M[0x5E7C + 16 * i] = px + 15; q->y = M[0x5E7D + 16 * i] = py + 14; }
        }
        break;
    case 7: lives = M[0x5E4B] = 4; break;
    }
}

int main(int c, char **v)
{
    FILE *f = c > 3 ? fopen(v[1], "rb") : 0;
    long turns;
    int hold = 0, i;
    u8 k = 0, ev;

    if (!f || fread(M, 1, 65536, f) != 65536) { printf("compare MEMORY SEED PASSES\n"); return 2; }
    fclose(f);
    srand(atoi(v[2]));
    turns = atol(v[3]);

    /* The tables, as the program copies them from the file. */
    memset(map, 0x80, sizeof map);
    for (i = 0; i < MAP_W * MAP_H; ++i) map[i] = M[0xF500 + M[0x9400 + i]];
    memcpy(object_data, M + 0xE135, sizeof object_data);
    memcpy(pad_data, M + 0x9122, sizeof pad_data);
    memcpy(script, M + SCRIPT_AT, SCRIPT_LEN);
    memcpy(thing_data, M + THING_AT, THING_LEN);
    memcpy(spawn_data, M + 0xBD00, SPAWN_LEN);

    /* The original: the change of the map, then a new game. Tunes, waits for
     * keys, fades, the tunnel and the shop return at once. */
    Z.sp = 0x5E10;
    push(0x85CA);
    Z.pc = 0xF47D;
    until(0x85CA);
    for (i = 0; i < 9; ++i) ret_at((u16[]){ 0xE6D2, 0xDEEC, 0xDEDF, 0x9067, 0xC2B9, 0xBBC8, 0x7F4E, 0xC708, 0xDED8 }[i]);
    for (i = 0; i < 4; ++i) M[0x6000] = 0;
    facing = M[0xE5B1]; M[0xE5AE] = 1; M[0xE5B0] = facing;

new_game:
    ++games;
    keys = KEY_FIRE;
    seed = rand() % 65536;
    wr16(0xDE34, seed);
    if (Z.pc != 0x85CA) die_now("no new game");
    until(0xE261);                      /* before the first random number of the game */
    seed = rd16(0xDE34);
    game_new();
    title = 1;
    until(0x8695);
    title = 0;
    select_down = M[0x5E5C]; fire_down = M[0x5E1E];
    check();

    for (; passes < turns; ++passes) {
        if (!hold--) { k = (rand() & 31); if (rand() % 3) k &= ~KEY_DOWN; if (rand() % 3 == 0) k |= KEY_UP; hold = rand() % 25; }
        keys = k;
        if (rand() % 30 == 0) both();
        ev = pass_begin();
        seen[ev]++;
        if (ev == EV_PAD) place_taken();
        /* the original up to the rest of the pass */
        until(0x8698);
        if (ev == EV_PAD) seed = rd16(0xDE34);      /* its picture that falls apart takes many */
        pass_rest();
        for (i = 0; i < event_count; ++i) seen[events[i]]++;
        if (event_count && events[event_count - 1] == EV_GAME_OVER) { until(0x85CA); hold = 0; goto new_game; }
        until(0x8695);
        check();
    }
    printf("same: %ld passes, %d games, events", passes, games);
    for (i = 1; i < 12; ++i) printf(" %d", seen[i]);
    printf("\n");
    return 0;
}
