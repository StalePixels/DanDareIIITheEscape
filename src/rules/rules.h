/* The rules of the game. They change the state and never the screen.
 * One pass is one turn of the original's main loop. docs/map.md has the rules
 * in words, with the original's addresses. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* --- the player's data ------------------------------------------------------
 * Copies of the original's tables, filled from the player's file. */
#define MAP_W       64
#define MAP_H       48
#define OBJECTS     100
#define SCRIPT_AT   0xD0EF      /* the original's address of script[0] */
#define SCRIPT_LEN  888
#define THING_AT    0xCBD3      /* the original's address of thing_data[0] */
#define THING_LEN   323
#define SPAWN_LEN   224

extern uint8_t map[64 * 64];            /* rows 48 to 63 are solid */
extern uint8_t object_data[3 * OBJECTS]; /* address in the original's map, code */
extern uint8_t pad_data[19];            /* X, Y, next */
extern uint8_t script[SCRIPT_LEN];
extern uint8_t thing_data[THING_LEN];
extern uint8_t spawn_data[SPAWN_LEN];

/* --- things ----------------------------------------------------------------*/
#define THINGS      22
#define SHOT_FIRST  16          /* the last 6 are the player's shots */

typedef struct {
    uint8_t x, y;               /* in cells of the world */
    uint8_t f1, f2;
    uint8_t unused, life;       /* passes to live, 0 for ever */
    uint16_t pic, move;         /* scripts, as addresses of the original */
    uint8_t score, hp, item, power;
    uint16_t loop;
} thing_t;

/* f1 */
#define F_LIVE      0x01
#define F_BLAST     0x02        /* an explosion: harmless */
#define F_LEFT      0x04        /* the script's X is turned round */
#define F_UP        0x08
#define F_ITEM      0x10
#define F_MINE      0x20        /* the player's shot */
#define F_HOMING    0x40
#define F_BULLET    0x80        /* ends at a wall */
/* f2 */
#define F_SHOOTS    0x01
#define F_HIDDEN    0x02
#define F_PROOF     0x04        /* the nuke does nothing to it */
#define F_BOUNCE    0x08
#define F_GHOST     0x10        /* not drawn, and touches nothing */
#define F_DEADLY    0x20
#define F_BOSS      0x80

extern thing_t things[THINGS];
#define NO_PICTURE  0xFF
extern uint8_t shown[THINGS];           /* picture in this pass, or NO_PICTURE */
extern uint8_t fresh[THINGS];           /* made in this pass: no movement to show */

/* --- small pieces ----------------------------------------------------------*/
#define SPARKS 75
typedef struct { uint8_t x, y, dx, dy, colour; } spark_t;
extern spark_t sparks[SPARKS];          /* x is 0x80 or more: none. y in pixels */
extern uint8_t spark_glyph[SPARKS];     /* 0x11 to 0x18, or 0: not in view */
#define PUFFS 16
typedef struct { uint8_t x, y, glyph; } puff_t;
extern puff_t puffs[PUFFS];             /* the jet of the pack. x 0xFF: none */
extern uint8_t puff_shown[PUFFS];       /* the glyph in this pass, or 0 */
#define BUBBLES 9
extern uint8_t bubbles[2 * BUBBLES];    /* x, y on the 256 x 192 screen */

/* --- state -----------------------------------------------------------------*/
extern uint8_t px, py;                  /* the view's corner in the world, cells */
extern uint8_t pose;                    /* 0 stand, 1 fly, 2 dead, 3 fall */
extern uint8_t facing;                  /* 1 right, 0xFF left */
extern uint8_t clock;                   /* passes */
extern uint8_t dying, safe;             /* safe: passes that nothing hurts */
extern uint8_t lives, ammo, bombs, nukes, pods;
extern uint8_t energy;                  /* 6 full to 0x16 empty */
extern uint8_t fuel_tens, fuel_units;   /* eighths of a digit, 0 to 0x50 */
extern int16_t fuel_change;
extern uint16_t score, power;
extern uint8_t pending, charge, damage, smart;
extern uint8_t boom_time;
extern uint8_t weapon;                  /* 0 to 6 */
extern uint8_t weapon_on[7];
extern uint8_t level;                   /* '0' to '4', then 'N' */
extern uint8_t pad_now, pad_to;
extern uint8_t here, below, above, left, right, moved, chance;
extern uint8_t rising, select_down, fire_down;
extern uint16_t seed;

/* --- keys ------------------------------------------------------------------*/
#define KEY_RIGHT   0x01
#define KEY_LEFT    0x02
#define KEY_DOWN    0x04
#define KEY_UP      0x08
#define KEY_FIRE    0x10
extern uint8_t keys;

/* --- what a pass asks for ---------------------------------------------------
 * In the order in which it happened. */
enum { EV_NONE, EV_SHOP, EV_PAD, EV_DOOR_OPEN, EV_DOOR_CLOSED, EV_NUKE, EV_FALL,
       EV_LIFE_LOST, EV_GAME_OVER, EV_AMMO, EV_POD, EV_LEVEL,
       EV_ABORT };             /* the player ends the game: not from the rules */
#define EVENTS 8
extern uint8_t events[EVENTS], event_count;

enum { S_SHOT = 1, S_BLAST = 2, S_SELECT = 4, S_PUMP = 8, S_CHARGE = 16, S_SAFE = 32, S_JET = 64, S_SPARKS = 128 };
extern uint8_t sounds;                  /* asked for in this pass */
extern uint8_t map_changed;             /* a cell of the map is new */

/* --- calls -----------------------------------------------------------------*/
void game_new(void);
/* The start of a pass. Its event, or EV_NONE, comes before the rest. */
uint8_t pass_begin(void);
void pass_rest(void);
void place_taken(void);                 /* the player arrives at pad pad_to */
void bubbles_new(void);
uint8_t rnd(void);
void weapon_first(void);
void weapon_after(void);
uint8_t energy_turn(uint8_t n);

/* The shop. */
enum { BUY_OK, BUY_POOR, BUY_FULL };
uint8_t buy(uint8_t item);              /* 1 nuke, 2 life, 3 bombs, 4 ammo */

#endif
