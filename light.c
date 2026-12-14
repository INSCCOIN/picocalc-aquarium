/*
 * light.c - depth, day and night (see light.h). Portable C, integer only.
 *
 * The world's rows are cut into LIGHT_BANDS bands. Each band has three small
 * tables that multiply a pixel's red, green and blue by the band's factors:
 * the depth's (deep water keeps more blue than green, more green than red)
 * times the time of day's (at night only a dim blue light is left). The
 * tables are made again only when the light has changed by LIGHT_STEP, which
 * redraws the whole screen, so a slow day costs almost nothing.
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "fixmath.h"
#include "light.h"
#include "render.h"
#include "settings.h"

static uint32_t phase32 = (uint32_t)4000u << 16;    /* morning            */
static uint32_t step32;                             /* added a tick       */
static int      level = 256;                        /* the light now      */
static int      made_level = -1;                    /* the tables' light  */
static int      force;                              /* make them again    */
static uint16_t sky = SKY_DAY;

static uint8_t  tab_r[LIGHT_BANDS][32];
static uint8_t  tab_g[LIGHT_BANDS][64];
static uint8_t  tab_b[LIGHT_BANDS][32];
static uint8_t  identity[LIGHT_BANDS];

static int phase(void)
{
    return (int)(phase32 >> 16);
}

static int level_at(int ph)
{
    if (ph < (int)DUSK_START)
        return 256;
    if (ph < (int)NIGHT_START)
        return 256 - (ph - (int)DUSK_START) * 256 / (int)(NIGHT_START - DUSK_START);
    if (ph < (int)NIGHT_END)
        return 0;
    return (ph - (int)NIGHT_END) * 256 / (int)(DAWN_END - NIGHT_END);
}

static uint16_t blend(uint16_t a, uint16_t b, int t)    /* t 0..256 */
{
    int ar = a >> 11, ag = (a >> 5) & 63, ab = a & 31;
    int br = b >> 11, bg = (b >> 5) & 63, bb = b & 31;

    return (uint16_t)(((ar + (br - ar) * t / 256) << 11) |
                      ((ag + (bg - ag) * t / 256) << 5) |
                      (ab + (bb - ab) * t / 256));
}

static void make_tables(void)
{
    for (int b = 0; b < LIGHT_BANDS; b++) {
        int mr = 256, mg = 256, mb = 256;

        if (b >= LIGHT_SKY_BANDS) {
            int t = (b - LIGHT_SKY_BANDS) * 256 / (LIGHT_BANDS - 1 - LIGHT_SKY_BANDS);
            int nr = NIGHT_R + (256 - NIGHT_R) * level / 256;
            int ng = NIGHT_G + (256 - NIGHT_G) * level / 256;
            int nb = NIGHT_B + (256 - NIGHT_B) * level / 256;

            mr = (256 - (256 - DEPTH_R_MIN) * t / 256) * nr / 256;
            mg = (256 - (256 - DEPTH_G_MIN) * t / 256) * ng / 256;
            mb = (256 - (256 - DEPTH_B_MIN) * t / 256) * nb / 256;
        }
        identity[b] = mr >= 256 && mg >= 256 && mb >= 256;
        for (int i = 0; i < 32; i++) {
            tab_r[b][i] = (uint8_t)(i * mr / 256);
            tab_b[b][i] = (uint8_t)(i * mb / 256);
        }
        for (int i = 0; i < 64; i++)
            tab_g[b][i] = (uint8_t)(i * mg / 256);
    }
    if (level >= 256)
        sky = SKY_DAY;
    else if (level <= 0)
        sky = SKY_NIGHT;
    else if (level < 128)
        sky = blend(SKY_NIGHT, SKY_DUSK, level * 2);
    else
        sky = blend(SKY_DUSK, SKY_DAY, (level - 128) * 2);
    made_level = level;
}

void light_apply_settings(void)
{
    int len = DAY_LENGTH_MIN[clamp(settings_count(ROW_DAY), 0, DAY_LENGTHS - 1)];

    step32 = len ? 0xFFFFFFFFu / ((uint32_t)len * 60u * TICKS_PER_SEC) : 0;
    if (made_level < 0)
        make_tables();
}

int light_update(uint32_t tick)
{
    phase32 += step32;
    if (!force && tick % LIGHT_CHECK_TICKS != 0)
        return 0;
    level = level_at(phase());
    if (!force && iabs(level - made_level) < LIGHT_STEP &&
        !(level != made_level && (level == 0 || level == 256)))
        return 0;
    force = 0;
    make_tables();
    return 1;
}

int light_level(void)
{
    return level;
}

int light_is_night(void)
{
    return level < NIGHT_LIGHT;
}

uint16_t light_sky_col(void)
{
    return sky;
}

void light_next(void)
{
    int ph = phase();

    for (int k = 0; k < 4; k++) {
        if ((int)DAY_JUMP[k] > ph + 500) {
            phase32 = DAY_JUMP[k] << 16;
            force = 1;
            return;
        }
    }
    phase32 = DAY_JUMP[0] << 16;
    force = 1;
}

const char *light_phase_name(void)
{
    int ph = phase();

    if (ph < (int)DUSK_START)
        return "DAY";
    if (ph < (int)NIGHT_START)
        return "DUSK";
    if (ph < (int)NIGHT_END)
        return "NIGHT";
    return "DAWN";
}

void light_tint(Canvas *c)
{
    for (int y = c->y; y < c->y + c->h; y++) {
        int b = y / LIGHT_BAND_ROWS;

        if (b < 0 || b >= LIGHT_BANDS || identity[b])
            continue;

        const uint8_t *R = tab_r[b], *G = tab_g[b], *B = tab_b[b];
        uint16_t *p = c->px + (y - c->y) * c->w;

        for (int i = 0; i < c->w; i++) {
            uint16_t v = p[i];
            p[i] = (uint16_t)((R[v >> 11] << 11) | (G[(v >> 5) & 63] << 5) | B[v & 31]);
        }
    }
}
