/* The sound, once for each interrupt: tunes on the first AY, effects on the
 * second. docs/map.md has the form of the tunes. Their data is the original's,
 * at the addresses that it had: MMU7 has that page. */
#include <arch/zxn.h>
#include <z80.h>

#include "game/game.h"

#define AY_1        0xFF        /* both sides, chip 0 */
#define AY_2        0xFE        /* both sides, chip 1 */
#define PERIODS     0xEA05
#define SONGS       0xEA41

#define BYTE(a)     (*(const uint8_t *)(a))
#define WORD(a)     (*(const uint16_t *)(a))

static uint8_t regs[14], sent[2][14];
static uint8_t set_up, part;

static void ay_send(uint8_t chip)
{
    uint8_t n, *old = sent[chip];

    z80_outp(0xFFFD, chip ? AY_2 : AY_1);
    for (n = 0; n < 11; ++n)
        if (regs[n] != old[n]) {
            old[n] = regs[n];
            z80_outp(0xFFFD, n);
            z80_outp(0xBFFD, regs[n]);
        }
}

/* --- tunes -----------------------------------------------------------------*/

typedef struct {
    uint16_t list, at;          /* the list of patterns, the place in the pattern */
    uint8_t ticks, length;      /* left of this note, of each note */
    uint8_t rate, wait;         /* ticks for each step of the fade */
    uint8_t level, step;        /* 16ths of a volume */
    uint16_t period;
} voice_t;

static voice_t voices[3];       /* two of notes, and the drums */
static uint16_t song;
static uint8_t tempo, move, drum, drum_age, drum_pitch, playing;

static void pattern_next(voice_t *v, uint8_t which)
{
    uint16_t a;

    for (;;) {
        a = WORD(v->list);
        v->list += 2;
        if (a) {
            v->at = a;
            return;
        }
        v->list = WORD(song + 1 + 2 * which);
    }
}

static void song_start(uint8_t n)
{
    uint8_t i;
    voice_t *v = voices;

    song = SONGS + 7 * n;
    tempo = BYTE(song);
    move = 0;
    drum = 0;
    for (i = 0; i < 3; ++i, ++v) {
        v->list = WORD(song + 1 + 2 * i);
        v->ticks = 1;
        v->length = i == 2 ? 7 : 14;
        v->rate = i ? 3 : 1;
        v->level = 0;
        pattern_next(v, i);
    }
    playing = 1;
}

static uint8_t times(uint8_t n)
{
    uint8_t r = 0;

    while (n--)
        r += tempo;
    return r;
}

static void note_next(voice_t *v, uint8_t which)
{
    uint8_t c, wide;

    for (;;) {
        c = BYTE(v->at++);
        if (c < 0x80) {
            c = BYTE(PERIODS + (uint8_t)(c + move));
            /* a count is 188 T-states of 3.5 MHz: 47 / 8 on the AY's 1.75 MHz / 16 */
            v->period = ((uint16_t)c * 47) >> 3;
            wide = which ? c >> 2 : c >> 3;
            if (!wide)
                wide = 1;
            v->level = 224;             /* 14 */
            v->step = 128 / wide;
            v->wait = v->rate;
            break;
        }
        switch (c) {
        case 0x80:
            pattern_next(v, which);
            continue;
        case 0x81:                      /* silence */
            v->level = 0;
            break;
        case 0x82:
            v->rate = BYTE(v->at++);
            continue;
        case 0x83:
            v->length = times(BYTE(v->at++));
            continue;
        case 0x84:
            move = BYTE(v->at++);
            continue;
        default:                        /* the end of the tune */
            playing = 0;
            return;
        }
        break;
    }
    v->ticks = v->length;
}

static void drum_next(voice_t *v)
{
    uint8_t c;

    for (;;) {
        c = BYTE(v->at++) & 0x7F;
        if (!c) {
            pattern_next(v, 2);
            continue;
        }
        if (c == 3) {
            v->length = times(BYTE(v->at++));
            continue;
        }
        break;
    }
    if (c == 7)
        drum_pitch = BYTE(v->at++);
    if (c != 1 && c != 5) {
        drum = c;
        drum_age = 0;
    }
    v->ticks = v->length;
}

static void tune_tick(void)
{
    uint8_t n;
    voice_t *v = voices;

    for (n = 0; n < 2; ++n, ++v) {
        if (!--v->ticks) {
            note_next(v, n);
            if (!playing)
                return;
        } else if (v->level > 96 && !--v->wait) {
            v->wait = v->rate;
            v->level = v->level - 96 > v->step ? v->level - v->step : 96;
        }
    }
    if (!--v->ticks)
        drum_next(v);
    else if (drum && drum_age < 12)
        ++drum_age;
}

static void tune_regs(void)
{
    uint8_t n, v;

    regs[7] = 0x3F;
    for (n = 0; n < 2; ++n) {
        regs[2 * n] = (uint8_t)voices[n].period;
        regs[2 * n + 1] = (uint8_t)(voices[n].period >> 8);
        regs[8 + n] = voices[n].level >> 4;
        if (voices[n].level)
            regs[7] &= ~(1 << n);
    }
    v = 0;
    switch (drum) {
    case 2:                             /* the snare */
        v = drum_age < 6 ? 13 - 2 * drum_age : 0;
        regs[6] = 9 + drum_age;
        break;
    case 4:                             /* the hat */
        v = drum_age < 3 ? 10 - 3 * drum_age : 0;
        regs[6] = 1;
        break;
    case 6:
        v = drum_age < 4 ? 11 - 2 * drum_age : 0;
        regs[6] = 5;
        break;
    case 7:                             /* a drum with a note that falls */
        v = drum_age < 7 ? 15 - 2 * drum_age : 0;
        regs[4] = (uint8_t)(drum_pitch << 3) + (drum_age << 5);
        regs[5] = 1 + (drum_age >> 1);
        break;
    }
    regs[10] = v;
    if (v)
        regs[7] &= drum == 7 ? ~0x04 : ~0x20;
}

/* --- effects ---------------------------------------------------------------*/

typedef struct {
    uint16_t tone;              /* the first period, 0 for none */
    int8_t change;              /* times 4, in each fiftieth */
    uint8_t noise;              /* its period, 0 for none */
    uint8_t loud, fade;         /* 16ths of a volume */
    uint8_t length, turn;       /* fiftieths; when the tone turns back */
} effect_t;

static const effect_t effects[EFFECTS] = {
    /* shot, middle, strong */
    { 24, 12, 0, 208, 28, 7, 0 },
    { 40, 15, 0, 224, 20, 11, 0 },
    { 60, 22, 10, 240, 13, 18, 0 },
    /* blast */
    { 0, 0, 12, 240, 17, 14, 0 },
    /* select, pump, charge, safe */
    { 330, -14, 0, 176, 24, 7, 0 },
    { 500, -7, 0, 176, 16, 9, 0 },
    { 107, 0, 0, 144, 40, 3, 0 },
    { 48, 4, 0, 96, 16, 4, 0 },
    /* pad, hit, click, jet, sparks */
    { 760, -8, 0, 192, 1, 60, 24 },
    { 1500, 40, 22, 240, 11, 20, 0 },
    { 150, 0, 0, 112, 60, 2, 0 },
    { 0, 0, 24, 96, 12, 6, 0 },
    { 0, 0, 4, 128, 20, 5, 0 },
};

typedef struct { uint8_t on, number, age, level; uint16_t tone; } sounding_t;
static sounding_t sounding[3];

static void effects_tick(void)
{
    uint8_t n, k;
    const effect_t *e;
    sounding_t *s = sounding;

    regs[7] = 0x3F;
    for (n = 0; n < 3; ++n, ++s) {
        k = effect_ask[n];
        if (k) {
            effect_ask[n] = 0;
            --k;
            /* the jet and the sparks come in each pass, and wait for the others */
            if (!s->on || k < E_JET || s->number >= E_JET) {
                s->on = 1;
                s->number = k;
                s->age = 0;
                s->level = effects[k].loud;
                s->tone = effects[k].tone;
            }
        } else if (s->on) {
            e = effects + s->number;
            if (++s->age >= e->length) {
                s->on = 0;
                s->level = 0;
            } else {
                s->level = s->level > e->fade ? s->level - e->fade : 0;
                if (e->turn && s->age >= e->turn)
                    s->tone -= (int16_t)e->change << 2;
                else
                    s->tone += (int16_t)e->change << 2;
            }
        }
        regs[8 + n] = 0;
        if (!s->on)
            continue;
        e = effects + s->number;
        regs[8 + n] = s->level >> 4;
        if (e->tone) {
            regs[2 * n] = (uint8_t)s->tone;
            regs[2 * n + 1] = (uint8_t)(s->tone >> 8) & 0x0F;
            regs[7] &= ~(1 << n);
        }
        if (e->noise) {
            regs[6] = (e->noise + (s->age >> 1)) & 31;
            regs[7] &= ~(8 << n);
        }
    }
}

/* --- the interrupt ---------------------------------------------------------*/

void *audio_tick(void)
{
    uint8_t n;

    if (!set_up) {
        set_up = 1;
        for (n = 0; n < 14; ++n)
            sent[0][n] = sent[1][n] = 0xAA;
    }
    /* 50 ticks a second at 60 Hz too */
    if (sixty && ++part == 6) {
        part = 0;
        return 0;
    }
    n = tune_ask;
    if (n) {
        tune_ask = 0;
        playing = 0;
        if (n & 0x80)
            song_start(n & 0x0F);
    }
    if (playing) {
        tune_tick();
        if (!playing)
            tune_on = 0;
    }
    if (playing)
        tune_regs();
    else {
        regs[7] = 0x3F;
        regs[8] = regs[9] = regs[10] = 0;
    }
    ay_send(0);
    effects_tick();
    ay_send(1);
    return 0;
}
