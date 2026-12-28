/* What the parts of the game share. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "rules/rules.h"
#include "game/pages.h"

/* An array in a 16K bank.
 * WORKAROUND(z88dk #3217): the plain form is the array alone. An index into it makes
 * z80asm warn "integer range", because the bank is in the high bits of its address. */
#define BANK_ARRAY(type, name, size) \
    static type name##_body[size]; \
    static type *const name = name##_body
#define BANK_TABLE(type, name) static const type *const name = name##_body     /* after name_body[] */

/* --- main memory: src/game/machine.c ---------------------------------------*/
extern volatile uint8_t frames;         /* counts the interrupts */
extern uint8_t sixty;                   /* the video is 60 Hz */
extern uint8_t control;                 /* 0 to 5: keyboard, Kempston, Interface 2, cursor, Protek, own keys */
extern uint8_t own_keys[18];            /* port, bit, letter: left, right, up, down, fire, pause */

void machine_on(void);
void frame_next(void);                  /* waits for the next interrupt */
void wait(uint8_t n);                   /* n fiftieths of a second */
uint8_t keys_read(void);                /* KEY_*, with the player's controls */
uint8_t any_key(void);
uint8_t key_row(uint8_t high);          /* a half row, 1 for a key that is down */
void keys_up(void);                     /* waits until no key is down */
uint8_t orig_byte(uint16_t address);
uint16_t orig_word(uint16_t address);

/* --- the rules: src/rules/, bank BANK_RULES --------------------------------*/
enum { R_NEW, R_BEGIN, R_REST, R_PLACE, R_BUY, R_WEAPON_FIRST, R_WEAPON_NEXT, R_ENERGY, R_RANDOM };
uint8_t rules(uint8_t what, uint8_t n);

extern uint8_t tube_shape[512];         /* the panel's code leaves it for the view, in PAGE_WORLD */

/* --- the view: src/view/, bank BANK_VIEW -----------------------------------*/
enum { V_INIT, V_ON, V_OFF, V_PLACE, V_PASS, V_MAKE, V_SHOW, V_STILL, V_FALL_APART, V_FLASH, V_FLYER, V_FLYER_OFF };
void view(uint8_t what, uint8_t n);

extern uint8_t space_x, space_y;        /* the scroll of the space */
extern uint8_t sprites_used, patterns_sent;     /* of the last picture */
extern uint16_t pictures_made, pictures_late;

/* --- the panel, texts and scenes: src/flow/, bank BANK_FLOW ----------------*/
enum { F_INIT, F_INTRO, F_PANEL_ALL, F_PANEL, F_TITLE, F_EVENT, F_TUNNEL, F_CLEAR_ALL, F_FONT };
uint8_t flow(uint8_t what, uint8_t n);

/* --- the sound: src/audio/, page PAGE_SOUND --------------------------------*/
enum { E_SHOT, E_SHOT2, E_SHOT3, E_BLAST, E_SELECT, E_PUMP, E_CHARGE, E_SAFE, E_PAD, E_HIT, E_CLICK, E_JET, E_SPARKS, EFFECTS };
extern volatile uint8_t tune_ask;       /* a tune to start, 0x80 + n; 0x40 stops */
extern volatile uint8_t tune_on;
extern volatile uint8_t effect_ask[3];  /* one for each channel of the second AY, the effect + 1 */
void tune(uint8_t n);
void tune_stop(void);
void tune_wait(void);                   /* until it ends, or a key */
void effect(uint8_t n);

#endif
