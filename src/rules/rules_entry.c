/* What the rest of the program asks of this bank. */
#include "game/game.h"

void *rules_entry(void *request)
{
    uint8_t what = ((uint8_t *)request)[0], n = ((uint8_t *)request)[1], r = 0;

    switch (what) {
    case R_NEW:
        game_new();
        break;
    case R_BEGIN:
        r = pass_begin();
        break;
    case R_REST:
        pass_rest();
        break;
    case R_PLACE:
        place_taken();
        break;
    case R_BUY:
        r = buy(n);
        break;
    case R_WEAPON_FIRST:
        weapon_first();
        break;
    case R_WEAPON_NEXT:
        weapon_after();
        break;
    case R_ENERGY:
        r = energy_turn(n);
        break;
    case R_RANDOM:
        r = rnd();
        break;
    }
    return (void *)(uint16_t)r;
}
