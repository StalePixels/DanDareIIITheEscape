/* The state of the rules. It is in main memory, where every bank reads it. */
#include "rules.h"

/* The player's tables. On the Next they are in PAGE_WORLD, which stays at
 * 0x0000 while the game runs: src/rules/world.asm. */
#ifdef HOST
uint8_t map[64 * 64];
uint8_t object_data[3 * OBJECTS];
uint8_t pad_data[19];
uint8_t script[SCRIPT_LEN];
uint8_t thing_data[THING_LEN];
uint8_t spawn_data[SPAWN_LEN];
#endif

thing_t things[THINGS];
uint8_t shown[THINGS], fresh[THINGS];
spark_t sparks[SPARKS];
uint8_t spark_glyph[SPARKS];
puff_t puffs[PUFFS];
uint8_t puff_shown[PUFFS];
uint8_t bubbles[2 * BUBBLES];

uint8_t px, py, pose, facing, clock, dying, safe;
uint8_t lives, ammo, bombs, nukes, pods, energy, fuel_tens, fuel_units;
int16_t fuel_change;
uint16_t score, power;
uint8_t pending, charge, damage, smart, boom_time, weapon, level, pad_now, pad_to;
uint8_t weapon_on[7];
uint8_t here, below, above, left, right, moved, chance, rising, select_down, fire_down;
uint16_t seed = 0x13F3;
uint8_t keys, events[EVENTS], event_count, sounds, map_changed;
