/* Inside the bank of the view. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>
#include "game/game.h"

void *view_entry(void *request);

/* 0x83. ZXN_NEXTREG takes a number only */
#define TMAP_ON (RTC_ENABLE_TILEMAP | RTC_ACTIVATE_512_TILE_MODE | RTC_FORCE_TILEMAP_OVER_ULA)

/* cells.c: the world on the tilemap */
void tiles_make(void);
void cells_all(void);
void cells_move(uint8_t x0, uint8_t y0);
void palettes_step(void);
void flash(uint8_t on);

/* stars.c */
void stars_make(void);
void stars_off(void);
void stars_show(void);
extern int16_t drift_x, drift_y;

/* patterns.c: the pictures as sprite patterns, and which are in pattern RAM */
#define P_THINGS    0           /* 35 x 4 */
#define P_PLAYER    140         /* 4 x 4 */
#define P_RAIL      156         /* 8 */
#define P_TUBE      164         /* 8 x (full, half, empty) */
#define P_SPARK     188         /* 8 */
#define P_PUFF      196         /* 8 */
#define P_BUBBLE    204
#define P_FLYER     205         /* 4 */
#define PATTERNS    209
void patterns_make(void);
void patterns_clear(void);      /* pattern RAM has nothing */
extern uint8_t *const pattern_colours;      /* the palette group, or 0xFF: empty */
uint8_t slot_get(uint8_t pattern);          /* a slot for this picture, 0xFF: none left */
void patterns_hold(const uint8_t *sprites, uint8_t n);
void patterns_send(void);
void patterns_picture(void);                /* a new picture begins */
void fall_apart(uint8_t step);
void player_again(void);

#endif
