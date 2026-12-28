/* Inside the bank of the panel, the texts and the scenes. */
#ifndef FLOW_H
#define FLOW_H

#include <stdint.h>
#include "game/game.h"

void *flow_entry(void *request);

/* text.c */
enum { ON_SPACE, ON_WORLD, ON_PANEL };
void text_init(void);
void text_on(uint8_t where);
void cell(uint8_t x, uint8_t y, uint8_t code, uint8_t look);
void cells_clean(uint8_t x, uint8_t y, uint8_t w, uint8_t h);   /* the space again */
void space_clean(void);                         /* all of it */
void print(uint16_t address, uint8_t x, uint8_t y);
extern uint16_t swap_at;                        /* print takes the byte here as swap_to */
extern uint8_t swap_to;
void figures(uint16_t n, uint8_t places, uint8_t x, uint8_t y);
void figures_plain(uint16_t n, uint8_t x, uint8_t y);
uint8_t *pixel(uint8_t x, uint8_t y);           /* on the place of text_on, in WIN_B */
void picture_at(uint8_t n, uint8_t x, uint8_t y);

/* panel.c */
void panel_make(void);
void panel_all(void);
void panel_step(void);
void panel_slow(uint8_t n);                     /* the lamps while the game waits, n frames */

/* scenes.c */
void intro(void);
void controls_ask(void);
void title(void);
void message(uint16_t address, uint8_t x, uint8_t y, uint8_t tune_no);
uint8_t event_do(uint8_t n);
void screen_clear(void);

/* shop.c, tunnel.c */
uint8_t shop(void);                             /* 1: the end of the game */
void tunnel(void);

#endif
