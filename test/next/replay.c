/* replay MEMORY KEYS SEED: runs src/rules with one byte of keys for each pass,
 * and writes the state before each pass, as next.lua does on the Next. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/rules/rules.h"

static uint8_t m[65536];

static void put(const void *p, int n) { fwrite(p, 1, n, stdout); }
static void word(uint16_t v) { putchar(v & 255); putchar(v >> 8); }

int main(int c, char **v)
{
    FILE *f = c > 3 ? fopen(v[1], "rb") : 0, *k = c > 3 ? fopen(v[2], "rb") : 0;
    int i, key;

    if (!f || !k || fread(m, 1, 65536, f) != 65536) return 2;
    memset(map, 0x80, sizeof map);
    for (i = 0; i < MAP_W * MAP_H; ++i) map[i] = m[0xF500 + m[0x9400 + i]];
    memcpy(object_data, m + 0xE135, sizeof object_data);
    memcpy(pad_data, m + 0x9122, sizeof pad_data);
    memcpy(script, m + SCRIPT_AT, SCRIPT_LEN);
    memcpy(thing_data, m + THING_AT, THING_LEN);
    memcpy(spawn_data, m + 0xBD00, SPAWN_LEN);
    facing = 1;
    game_new();
    seed = atoi(v[3]);
    while ((key = getc(k)) != EOF && lives) {
        word(seed); putchar(px); putchar(py); putchar(pose); putchar(clock); putchar(dying); putchar(safe); putchar(lives);
        putchar(ammo); putchar(energy); putchar(fuel_tens); putchar(fuel_units); word(fuel_change); word(score); word(power);
        putchar(pending); putchar(charge); putchar(damage); putchar(boom_time); putchar(weapon); putchar(here); putchar(chance);
        put(bubbles, sizeof bubbles); put(puffs, sizeof puffs); put(things, sizeof things);
        keys = key;
        pass_begin();
        pass_rest();
    }
    return 0;
}
