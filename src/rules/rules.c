/* The rules of the game: see rules.h and docs/map.md. */
#include "rules.h"

static uint16_t here_at;                /* the cell of the map that `here` came from */
static uint16_t boom_at;                /* y * 256 + x */
static uint8_t shot_made;               /* one enemy shot in a pass */
/* what is round a thing */
static uint8_t t_left, t_right, t_below, t_above, t_wall;

#define SOLID(v)    ((v) & 0x80)
/* One cell to the side, in the original's 256-byte pages. */
#define PREV(at)    (((at) & 0xFF00) | (uint8_t)((at) - 1))
#define NEXT(at)    (((at) & 0xFF00) | (uint8_t)((at) + 1))
#define MAP_AT      0x9400

/* Templates that no table names. */
#define T_PLASMA    0
#define T_BOUNCE    3
#define T_ENEMY_SHOT 0xCCBB
#define T_BLAST     0xCD08
#define T_LEVEL_POD 0xCC4C
#define SWAY        (0xD442 - SCRIPT_AT)    /* Y step of the bouncing bomb */

#define FULL        0x48                    /* a digit 9 */
#define TURN        0x50                    /* the wheel is round */

uint8_t rnd(void)
{
    uint32_t n = ((uint32_t)seed << 8) - ((uint32_t)seed << 1) + 0xFD;
    uint16_t lo = (uint16_t)n;
    uint8_t hi = (uint8_t)(n >> 16);

    seed = lo - hi;
    if (lo < hi)
        ++seed;
    return hi;
}

static void event(uint8_t n)
{
    if (event_count < EVENTS)
        events[event_count++] = n;
}

/* --- energy, fuel, bubbles -------------------------------------------------*/

static void die(void)
{
    dying = 1;
    py &= 0xFC;
}

static void bubbles_rise(void);

static void energy_step(void)
{
    if (!damage)
        return;
    --damage;
    if (!(clock & 1))
        return;
    if (++energy == 0x16)
        die();
}

/* In the tunnel: n more units if there are any, then a turn of the damage and of
 * the bubbles. Returns 1 when he dies. */
uint8_t energy_turn(uint8_t n)
{
    if (n)
        damage = n;
    ++clock;
    bubbles_rise();
    energy_step();
    return dying;
}

static void fuel_step(void)
{
    if (!fuel_change)
        return;
    if (fuel_change > 0) {
        --fuel_change;
        if (fuel_units == TURN) {
            if (fuel_tens == FULL)
                return;
            fuel_units = 0;
        }
        if (++fuel_units <= FULL)
            return;
        if (fuel_tens == TURN)
            fuel_tens = 0;
        ++fuel_tens;
    } else {
        ++fuel_change;
        if (!fuel_units)
            fuel_units = TURN;
        if (--fuel_units < FULL)
            return;
        if (!fuel_tens)
            fuel_tens = TURN;
        --fuel_tens;
    }
}

void bubbles_new(void)
{
    uint8_t n, v, *b = bubbles;

    for (n = BUBBLES; n; --n) {
        do v = (rnd() & 0x0F) + 0xF2; while (v >= 0xFE);
        *b++ = v;
        do v = (rnd() & 0x7F) + 0x38; while (v >= 0xB5);
        *b++ = v;
    }
}

static void bubbles_rise(void)
{
    uint8_t n, v, top = (uint8_t)((energy + 1) << 3), *b = bubbles;

    if (dying)
        return;
    for (n = BUBBLES; n; --n) {
        do v = rnd() & 3; while (v == 3);
        v += *b - 1;
        if (v < 0xF2)
            v = 0xF2;
        if (v >= 0xFD)
            v = 0xFD;
        *b++ = v;
        v = *b - 3;
        *b++ = v < top ? 0xB5 : v;
    }
}

/* --- weapons ---------------------------------------------------------------*/

static void weapon_next(uint8_t from)
{
    while (from < 7 && !weapon_on[from])
        ++from;
    if (from == 7)
        for (from = 0; !weapon_on[from]; ++from)
            ;
    weapon = from;
}

void weapon_first(void)
{
    weapon_next(0);
}

/* The down key in the shop. */
void weapon_after(void)
{
    weapon_next(weapon + 1);
}

/* --- making things ---------------------------------------------------------*/

static uint8_t slot_free(void)
{
    uint8_t n;

    for (n = 0; n < SHOT_FIRST; ++n)
        if (!(things[n].f1 & F_LIVE))
            break;
    return n;
}

static void thing_fill(uint8_t slot, uint8_t x, uint8_t y, uint16_t from, uint8_t count)
{
    uint8_t *to = (uint8_t *)&things[slot], n;
    const uint8_t *s = thing_data + (from - THING_AT);

    *to++ = x;
    *to++ = y;
    for (n = 0; n < 14; ++n)
        *to++ = n < count ? *s++ : 0;
    fresh[slot] = 1;
}

static uint8_t thing_make(uint8_t x, uint8_t y, uint16_t from)
{
    uint8_t slot = slot_free();

    if (slot == SHOT_FIRST)
        return SHOT_FIRST;
    thing_fill(slot, x, y, from, 14);
    return slot;
}

static void blast(uint8_t x, uint8_t y)
{
    sounds |= S_BLAST;
    thing_make(x, y, T_BLAST);
}

static uint16_t spawn_word(uint8_t n)
{
    uint8_t *s = spawn_data + ((uint16_t)n << 2);
    return s[0] | (uint16_t)s[1] << 8;
}

/* --- the player ------------------------------------------------------------*/

static void look(void)
{
    uint8_t r = py + 6, c = px + 12;
    uint16_t at = ((uint16_t)(r >> 2) << 6) + (c >> 2), to;

    r &= 3;
    c &= 3;
    to = c ? at : PREV(at);
    left = map[to];
    if (r)
        left |= map[to + 64];
    to = NEXT(at);
    right = map[to];
    if (r)
        right |= map[to + 64];
    to = at + 64;
    below = map[to];
    if (c)
        below |= map[NEXT(to)];
    to = r ? at : at - 64;
    above = map[to];
    if (c)
        above |= map[NEXT(to)];
    if (r)
        at += 64;
    here = map[at];
    here_at = at;
}

static void fall(void)
{
    if (rising || SOLID(below))
        return;
    py += dying ? 2 : 1;
    look();
}

static void go_left(void)
{
    if (SOLID(left))
        return;
    moved |= 1;
    --px;
}

static void go_right(void)
{
    if (SOLID(right))
        return;
    moved |= 2;
    ++px;
}

static void steer(void)
{
    moved = 0;
    rising = 0;
    if (dying)
        return;
    if (!(fuel_tens | fuel_units))
        die();
    else if (keys & KEY_UP) {
        if (!(clock & 7))
            fuel_change -= 8;
        moved |= 4;
        if (!SOLID(above)) {
            --py;
            rising = 1;
        }
    }
    if (keys & KEY_LEFT) {
        facing = 0xFF;
        go_left();
    } else if (keys & KEY_RIGHT) {
        facing = 1;
        go_right();
    }
}

static void puff_new(void)
{
    puff_t *p = puffs;
    uint8_t n;

    for (n = PUFFS; n; --n, ++p)
        if (p->x == 0xFF) {
            /* the original adds one to X and Y as one number */
            uint16_t at = (((uint16_t)py << 8) | px) + 0x100D;
            p->x = (uint8_t)at + (facing == 0xFF);
            p->y = (uint8_t)(at >> 8);
            p->glyph = 0x11;
            return;
        }
}

static void puffs_move(void)
{
    puff_t *p = puffs;
    uint8_t n, v;

    for (n = 0; n < PUFFS; ++n, ++p) {
        puff_shown[n] = 0;
        v = p->x - px;
        if (v < 0x1C) {
            v = p->y - py;
            if (v >= 9 && v < 0x18) {
                puff_shown[n] = p->glyph;
                if (p->glyph != 0x18) {
                    ++p->glyph;
                    continue;
                }
            }
        }
        p->x = 0xFF;
    }
}

static void posture(void)
{
    if (!dying) {
        pose = moved || !SOLID(below);
        if (moved & 4 && !SOLID(below)) {
            puff_new();
            sounds |= S_JET;
        }
        return;
    }
    pose = 2;
    if (dying == 3)
        event(EV_FALL);
    if (!SOLID(below)) {
        pose = 3;
        return;
    }
    if (dying != 5) {
        ++dying;
        return;
    }
    dying = 0;
    damage = 0;
    safe = 35;
    fuel_tens = 0x40;
    ammo = 90;
    energy = 6;
    if (!--lives) {
        event(EV_GAME_OVER);
        return;
    }
    event(EV_LIFE_LOST);
    bubbles_new();
}

/* --- firing ----------------------------------------------------------------*/

static uint8_t shoot(uint8_t kind)
{
    thing_t *t = things + SHOT_FIRST;
    uint8_t n;

    for (n = SHOT_FIRST; n < THINGS; ++n, ++t)
        if (!(t->f1 & F_LIVE)) {
            sounds |= S_SHOT;
            thing_fill(n, px + 15, py + 14, spawn_word(kind), 14);
            if (facing != 1)
                t->f1 |= F_LEFT;
            return 1;
        }
    return 0;
}

/* A weapon that fires once for each press. */
static uint8_t pressed(void)
{
    if (!(keys & KEY_FIRE)) {
        fire_down = 0;
        return 0;
    }
    if (fire_down)
        return 0;
    fire_down = 1;
    return 1;
}

static void fire(void)
{
    uint8_t n;

    if (dying) {
        charge = 0;
        return;
    }
    if (weapon == 3) {
        if (!pressed())
            return;
        smart = 1;
        event(EV_NUKE);
        if (!--nukes) {
            weapon_on[3] = 0;
            weapon_first();
        }
        return;
    }
    if (weapon == 2) {
        if (!pressed() || !shoot(T_BOUNCE))
            return;
        script[SWAY] = -script[SWAY];
        if (!--bombs) {
            weapon_on[2] = 0;
            weapon_first();
        }
        return;
    }
    if (!ammo) {
        charge = 0;
        return;
    }
    if (keys & KEY_FIRE) {
        weapon = 1;
        if (charge != 8)
            ++charge;
        return;
    }
    if (!charge)
        return;
    n = charge >> 2;
    charge = 0;
    if (n == 2) {                       /* the large shot pushes back */
        if (facing == 0xFF)
            go_right();
        else
            go_left();
        pose = 0;
    }
    if (shoot(T_PLASMA + n))
        --ammo;
}

/* --- scripts ---------------------------------------------------------------*/

#define JUMP        0x80
#define OP_FIRST    0x82
#define OP_LOOP     0x8C
#define OP_LAST     0xD2

#define BYTE(at)    script[(at) - SCRIPT_AT]
#define WORD(at)    (BYTE(at) | (uint16_t)BYTE((at) + 1) << 8)

/* The script of the movement. */
static void thing_move(thing_t *t)
{
    uint16_t at = t->move;
    uint8_t v, dx, dy;

    for (;;) {
        v = BYTE(at);
        ++at;
        if (v == JUMP) {
            at = WORD(at);
            continue;
        }
        if (v < OP_FIRST || v >= OP_LAST)       /* a step */
            break;
        if (v >= OP_LOOP) {             /* the start of a loop */
            t->power = v - OP_LOOP;
            t->loop = at;
            continue;
        }
        if (v == 0x82)                  /* a value that nothing uses */
            ++at;
        else if (v == 0x83) {           /* the end of a loop */
            t->move = at;
            if (!t->power)
                return;
            --t->power;
            at = t->loop;
        } else if (v == 0x84)
            t->f1 ^= F_LEFT;
        else if (v == 0x85)
            t->f1 ^= F_UP;
        else if (v == 0x86) {
            t->pic = WORD(at);
            at += 2;
        } else if (v == 0x89)
            t->f2 |= F_HIDDEN;
        else if (v == 0x8A)
            t->f2 &= ~F_HIDDEN;
        else if (v == 0x8B) {
            v = thing_make(t->x, t->y, T_ENEMY_SHOT);
            if (v != SHOT_FIRST) {
                things[v].f1 |= F_LEFT;
                shot_made = 2;
            }
        }
    }
    dx = v;
    dy = BYTE(at);
    t->move = at + 1;
    if (t->f1 & F_LEFT)
        dx = -dx;
    if (!(t->f2 & F_BOUNCE)) {
        t->x += dx;
        t->y += t->f1 & F_UP ? -dy : dy;
        return;
    }
    if (dx) {
        if (SOLID(dx == 1 ? t_right : t_left))
            t->f1 ^= F_LEFT;
        else
            t->x += dx;
    }
    if (t->f1 & F_UP)
        dy = -dy;
    if (dy) {
        if (SOLID(dy == 1 ? t_below : t_above))
            t->f1 ^= F_UP;
        else
            t->y += dy;
    }
}

/* The script of the pictures: the picture for this pass. */
static uint8_t thing_picture(thing_t *t)
{
    uint16_t at = t->pic;
    uint8_t v;

    for (;;) {
        v = BYTE(at);
        ++at;
        if (v == JUMP)
            at = WORD(at);
        else if (v == 0x87) {           /* the end */
            t->pic = at;
            t->f1 &= ~F_LIVE;
            return 0;
        } else if (v == 0x88) {         /* stay, most of the time */
            v = BYTE(at - 2);
            if (chance >= BYTE(at))
                t->pic = at + 1;
            return v;
        } else {
            t->pic = at;
            return v;
        }
    }
}

/* What is round a thing: see look(). */
static void thing_look(thing_t *t)
{
    uint8_t r = t->y - 8, c = t->x - 3;
    uint16_t at = ((uint16_t)(r >> 2) << 6) + (c >> 2), to;

    r &= 3;
    c &= 3;
    if (!(t->f2 & F_BOUNCE) && t->f1 & (F_BULLET | F_MINE)) {
        if (r)
            at += 64;
        t_wall = map[at] | map[at + 1];
        return;
    }
    to = c ? at : PREV(at);
    t_left = map[to];
    if (r)
        t_left |= map[to + 64];
    to = NEXT(at);
    t_right = map[to];
    if (r)
        t_right |= map[to + 64];
    to = at + 64;
    t_below = map[to];
    if (c)
        t_below |= map[NEXT(to)];
    to = r ? at : at - 64;
    t_above = map[to];
    if (c)
        t_above |= map[NEXT(to)];
}

/* A step to the player, or away from him when he dies. */
static void thing_home(thing_t *t)
{
    uint8_t to, step;

    if (clock & 1)
        return;
    thing_look(t);
    to = px + 15;
    if (to != t->x) {
        step = (to < t->x) == !dying ? 0xFF : 1;
        if (SOLID(step == 1 ? t_right : t_left))
            t->f1 ^= F_LEFT;
        else
            t->x += step;
    }
    to = py + 14;
    if (to != t->y) {
        step = (to < t->y) == !dying ? 0xFF : 1;
        if (SOLID(step == 1 ? t_below : t_above))
            t->f1 ^= F_UP;
        else
            t->y += step;
    }
}

/* --- touches ---------------------------------------------------------------*/

static void bosses_end(void)
{
    uint8_t n;

    for (n = 0; n < SHOT_FIRST; ++n)
        if (things[n].f2 & F_BOSS)
            things[n].f1 &= ~F_LIVE;
}

static void boom_new(thing_t *t, uint8_t x, uint8_t y)
{
    spark_t *s = sparks;
    uint8_t n, v;

    boom_time = 24;
    for (n = SPARKS; n; --n, ++s) {
        s->x = (rnd() & 3) + x;
        s->y = (rnd() & 15) + y;
        do v = rnd() & 3; while (v == 3);
        s->dx = v - 1;
        s->dy = (rnd() & 15) - 24;
        s->colour = rnd() & 0x47;
    }
    boom_at = (((uint16_t)t->y << 8) | t->x) + 0xFDFD;
}

static void item_take(thing_t *t)
{
    t->f1 &= ~F_LIVE;
    switch (t->item) {
    case 1:
        ammo += 50;
        if (ammo >= 100)
            ammo = 99;
        event(EV_AMMO);
        break;
    case 2:
        pods += 10;
        weapon = 4;
        pending += 50;
        event(EV_POD);
        break;
    case 3:
        weapon_on[6] = 1;
        if (++level == '5')
            level = 'N';
        weapon = 6;
        event(EV_LEVEL);
        break;
    }
}

/* c and b: the thing's place in the view, in cells and in pixels. */
static void thing_touch(thing_t *t, uint8_t c, uint8_t b)
{
    thing_t *s;
    uint8_t n;

    if (t->f1 & (F_MINE | F_BLAST))
        return;
    if (!dying && !safe && c >= 12 && c < 19 && b >= 0x58 && b < 0x90) {
        if (t->f1 & F_ITEM) {
            item_take(t);
            return;
        }
        if (t->f2 & F_DEADLY) {
            die();
            return;
        }
        if (t->f1 & F_BULLET) {
            damage = 2;
            t->f1 &= ~F_LIVE;
            blast(t->x, t->y);
            return;
        }
        damage = 1;
    }
    if (t->f1 & F_ITEM)
        return;
    for (n = SHOT_FIRST, s = things + SHOT_FIRST; n < THINGS; ++n, ++s) {
        if (!(s->f1 & F_LIVE) || (uint8_t)(t->x - s->x + 2) >= 4 || (uint8_t)(t->y - s->y + 4) >= 8)
            continue;
        blast(t->x, t->y);
        s->f1 &= ~F_LIVE;
        t->hp -= s->power;
        if (!(t->hp & 0x80))
            continue;
        t->f1 &= ~F_LIVE;
        if (t->f1 & F_BULLET)
            continue;
        pending += t->score;
        if (t->f2 & F_BOSS) {
            if (t->f2 & F_PROOF)
                thing_make(t->x, t->y, T_LEVEL_POD);
            power += 625;
            bosses_end();
        }
        power += 125;
        boom_new(t, c - 3, b + 20);
    }
}

static void things_pass(void)
{
    thing_t *t = things;
    uint8_t n, c, b, v;

    shot_made = 0;
    for (n = 0; n < THINGS; ++n, ++t) {
        shown[n] = NO_PICTURE;
        if (!(t->f1 & F_LIVE))
            continue;
        if (t->f1 & F_HOMING)
            thing_home(t);
        if (t->f2 & F_BOUNCE)
            thing_look(t);
        thing_move(t);
        if (t->f1 & F_BULLET || (t->f1 & F_MINE && !(t->f2 & F_BOUNCE))) {
            thing_look(t);
            if (SOLID(t_wall)) {
                t->f1 &= ~F_LIVE;
                blast(t->x, t->y);
            }
        }
        if (t->life && !--t->life) {
            t->f1 &= ~F_LIVE;
            if (!(t->f1 & F_BLAST))
                blast(t->x, t->y);
            continue;
        }
        if (!(t->f1 & F_LIVE) || t->f2 & F_HIDDEN)
            continue;
        c = t->x - px;
        b = t->y - py;
        if (c >= 31 || b < 6 || b >= 24)
            continue;
        b <<= 3;
        if (t->f2 & F_SHOOTS && !shot_made && rnd() < 20) {
            v = thing_make(t->x, t->y, T_ENEMY_SHOT);
            if (v != SHOT_FIRST) {
                if (c >= 15)
                    things[v].f1 |= F_LEFT;
                shot_made = 2;
            }
        }
        if (t->f2 & F_GHOST)
            continue;
        thing_touch(t, c, b);
        v = thing_picture(t);
        if (!(t->f1 & F_LIVE))
            continue;
        if (!(t->f2 & F_BOUNCE) && (t->f1 & (F_MINE | F_LEFT)) == (F_MINE | F_LEFT))
            ++v;
        shown[n] = v;
        if (smart && !(t->f2 & F_PROOF) && !(t->f1 & F_ITEM)) {
            t->f1 &= ~F_LIVE;
            power += 125;
            if (t->f2 & F_BOSS) {
                smart = 100;
                power += 750;
            }
            if (!(t->f1 & F_BLAST))
                blast(t->x, t->y);
        }
    }
    if (smart == 100)
        bosses_end();
    smart = 0;
}

static void boom_pass(void)
{
    spark_t *s = sparks;
    uint8_t n, v, live = 0;

    if (!boom_time)
        return;
    if (--boom_time & 1) {
        v = rnd() & 7;
        v += (uint8_t)boom_at;
        n = rnd() & 7;
        n += (uint8_t)(boom_at >> 8);
        blast(v, n);
    }
    for (n = 0; n < SPARKS; ++n, ++s) {
        spark_glyph[n] = 0;
        if (s->x & 0x80)
            continue;
        s->x += s->dx;
        if (s->x >= 28) {
            s->x = 0xFF;
            continue;
        }
        s->dy += 3;
        s->y += s->dy;
        v = s->y >> 3;
        if (v >= 24) {
            s->x = 0xFF;
            continue;
        }
        if (v >= 9)
            spark_glyph[n] = ((uint8_t)(boom_time + SPARKS - n) & 7) + 0x11;
        ++live;
        rnd();
        sounds |= S_SPARKS;
    }
    if (!live)
        boom_time = 0;
}

/* --- what stands in the map ------------------------------------------------*/

static void boss_part(uint8_t x, uint8_t y, uint16_t from)
{
    thing_fill(slot_free(), x, y, from, 11);
}

static void appear(void)
{
    uint8_t n, x, y, *s, slot;
    uint16_t from;

    if (here < 0x29 || here >= 0x80)
        return;
    if (here >= 0x63) {
        for (n = 0, slot = 0; slot < SHOT_FIRST; ++slot)
            if (!(things[slot].f1 & F_LIVE))
                ++n;
        if (n < 4)
            return;
        map[here_at] = 0;
        n = here - (here >= 0x71 ? 0x71 : 0x63);
        from = spawn_word(n);
        s = spawn_data + ((uint16_t)n << 2);
        x = s[2];
        y = s[3];
        for (n = here >= 0x71 ? 3 : 2; n; --n, y += 4) {
            boss_part(x, y, from);
            boss_part(x + 4, y, from + 11);
            from += 22;
        }
        return;
    }
    slot = slot_free();
    if (slot == SHOT_FIRST)
        return;
    map[here_at] = 0;
    n = here - 0x29;
    s = spawn_data + ((uint16_t)n << 2);
    x = s[2];
    y = s[3];
    if (!x)
        x = px + 8 + (chance & 15);
    if (!y)
        y = chance & 1 ? py + 24 : py;
    thing_fill(slot, x, y, spawn_word(n), 14);
}

static void objects_put(void)
{
    uint8_t n, *o = object_data;

    for (n = OBJECTS; n; --n, o += 3)
        map[(o[0] | (uint16_t)o[1] << 8) - MAP_AT] = o[2];
    map_changed = 1;
}

/* The lever and its two door cells are the last three objects. */
static void door_turn(void)
{
    uint8_t *o = object_data + 3 * (OBJECTS - 3), v = here ^ 3;

    map[(o[0] | (uint16_t)o[1] << 8) - MAP_AT] ^= 0x9D;
    map[(o[3] | (uint16_t)o[4] << 8) - MAP_AT] ^= 0x9D;
    map[(o[6] | (uint16_t)o[7] << 8) - MAP_AT] = v;
    map_changed = 1;
}

static uint8_t pad_find(void)
{
    uint8_t *p = pad_data, to = level == 'N' ? '5' : level;

    while (p[0] != px || p[1] != py) {
        p += 3;
        if (*p == 0xFF)
            return 0;
    }
    if (weapon == 5) {                  /* to the store */
        if (pad_now == '0')
            return 0;
        pad_now = '0';
        to = '0';
    } else if (pad_now == to)
        return 0;
    pad_to = to;
    return 1;
}

void place_taken(void)
{
    uint8_t *p = pad_data + (uint8_t)(3 * (pad_to - '0')), n;

    px = p[0] + 2;
    py = p[1];
    pad_now = p[2] - 1;
    boom_time = 0;
    for (n = 0; n < THINGS; ++n)
        things[n].f1 &= ~F_LIVE;
}

/* --- the pass --------------------------------------------------------------*/

uint8_t pass_begin(void)
{
    uint8_t n;

    event_count = 0;
    sounds = 0;
    for (n = 0; n < THINGS; ++n)
        fresh[n] = 0;
    if (dying)
        return EV_NONE;
    if (!(keys & KEY_DOWN)) {
        select_down = 0;
        return EV_NONE;
    }
    if (here == 0x1B)
        return EV_SHOP;
    if (here == 0x26 || here == 0x25) {
        door_turn();
        return here == 0x25 ? EV_DOOR_OPEN : EV_DOOR_CLOSED;
    }
    if (below == 0x8A)
        return pad_find() ? EV_PAD : EV_NONE;
    if (here == 0x11) {                 /* the pump */
        if (clock & 1 && fuel_tens != FULL) {
            *(uint8_t *)&fuel_change += 8;      /* the low byte only, as the original does */
            sounds |= S_PUMP;
        }
        for (n = 4; n; --n)
            fuel_step();
        return EV_NONE;
    }
    if (!select_down) {
        select_down = 1;
        charge = 0;
        sounds |= S_SELECT;
        weapon_next(weapon + 1);
    }
    return EV_NONE;
}

void pass_rest(void)
{
    energy_step();
    fuel_step();
    bubbles_rise();
    posture();
    if (!lives)
        return;                         /* the game is over at once */
    fire();
    look();
    fall();
    steer();
    puffs_move();
    things_pass();
    boom_pass();
    appear();
    if (pending) {
        --pending;
        ++score;
    }
    if (charge == 8)
        sounds |= S_CHARGE;
    chance = rnd();
    ++clock;
    if (safe) {
        --safe;
        sounds |= S_SAFE;
    }
}

void game_new(void)
{
    uint8_t n;

    for (n = 0; n < PUFFS; ++n)
        puffs[n].x = 0xFF;
    for (n = 0; n < THINGS; ++n)
        things[n].f1 = things[n].f2 = 0;
    objects_put();
    here = below = above = left = right = moved = chance = rising = 0;
    select_down = fire_down = clock = pose = dying = safe = 0;
    pending = charge = damage = smart = boom_time = 0;
    pods = bombs = nukes = 0;
    score = 0;
    fuel_change = 0;
    power = 20000;
    px = 0;
    py = 2;
    fuel_tens = 0x40;
    fuel_units = 0;
    ammo = 90;
    energy = 6;
    lives = 4;
    for (n = 0; n < 7; ++n)
        weapon_on[n] = 1;
    weapon_on[2] = weapon_on[3] = weapon_on[6] = 0;
    level = pad_now = pad_to = '0';
    weapon_first();
    bubbles_new();
}

/* --- the shop --------------------------------------------------------------*/

static uint8_t pay(uint16_t n)
{
    if (!power || (power - n) & 0x8000)
        return 1;
    power -= n;
    return 0;
}

uint8_t buy(uint8_t item)
{
    switch (item) {
    case 1:
        if (pay(1000))
            return BUY_POOR;
        weapon_on[3] = 1;
        ++nukes;
        weapon = 3;
        break;
    case 2:
        if (lives == 4)
            return BUY_FULL;
        if (pay(2000))
            return BUY_POOR;
        ++lives;
        break;
    case 3:
        if (bombs >= 94)
            return BUY_FULL;
        if (pay(150))
            return BUY_POOR;
        bombs += 10;
        if (bombs >= 100)
            bombs = 99;
        weapon_on[2] = 1;
        weapon = 2;
        break;
    case 4:
        if (ammo >= 94)
            return BUY_FULL;
        if (pay(100))
            return BUY_POOR;
        weapon = 1;
        ammo = 99;
        break;
    }
    return BUY_OK;
}
