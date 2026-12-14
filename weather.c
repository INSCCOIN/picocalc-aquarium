/*
 * weather.c - rain and storms (see weather.h). Portable C, integer only.
 *
 * Two amounts, rain and storm (0..256), ease towards what the weather wants,
 * so a storm builds and passes over a few seconds. Raindrops are only made
 * over the view: a drop falls through the sky to the surface and leaves a
 * dimple there that spreads into a small ring and is gone.
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "fixmath.h"
#include "light.h"
#include "render.h"
#include "sand.h"
#include "settings.h"
#include "tank.h"
#include "weather.h"
#include "world.h"

typedef struct {
    int16_t x, y;           /* a falling drop: world x, height in the sky */
    uint8_t live;
} Drop;

typedef struct {
    int16_t x;
    uint8_t age, live;
} Dimple;

static Drop     drops[DROPS_MAX];
static Dimple   dimples[DIMPLES_MAX];
static int      next_dimple;
static int      mode = WX_CLEAR;        /* the setting                   */
static int      now = WX_CLEAR;         /* what it is doing              */
static int      rain, storm;            /* amounts, 0..256               */
static uint32_t auto_left;              /* AUTO: ticks till it changes   */
static int      flash_t;
static uint32_t rng_state = 31;

static uint32_t rnd(void)
{
    return rng_next(&rng_state);
}

static void choose_auto(void)
{
    int r = (int)(rnd() % 100u);

    now = r < WX_AUTO_CLEAR_PCT ? WX_CLEAR
        : r < WX_AUTO_CLEAR_PCT + WX_AUTO_RAIN_PCT ? WX_RAIN : WX_STORM;
    auto_left = (uint32_t)rng_range(&rng_state, WX_AUTO_MIN_S, WX_AUTO_MAX_S) * TICKS_PER_SEC;
}

void weather_apply_settings(void)
{
    int m = clamp(settings_count(ROW_WEATHER), 0, WEATHER_MODES - 1);

    if (m == mode)
        return;
    mode = m;
    if (mode == WX_AUTO)
        choose_auto();
    else
        now = mode;
}

void weather_next(void)
{
    settings_set_count(ROW_WEATHER, (mode + 1) % WEATHER_MODES);
    weather_apply_settings();
}

const char *weather_name(void)
{
    static const char *const NOW[3] = { "CLEAR", "RAIN", "STORM" };
    static char buf[24];

    if (mode != WX_AUTO)
        return WEATHER_NAMES[mode];
    const char *n = NOW[now == WX_CLEAR ? 0 : now == WX_RAIN ? 1 : 2];
    int i = 0;

    for (const char *s = "AUTO: "; *s; s++)
        buf[i++] = *s;
    while (*n && i < (int)sizeof buf - 1)
        buf[i++] = *n++;
    buf[i] = 0;
    return buf;
}

int weather_raining(void)
{
    return rain > 16;
}

static int ease(int v, int want, int step)
{
    if (v < want)
        return v + step < want ? v + step : want;
    if (v > want)
        return v - step > want ? v - step : want;
    return v;
}

static void mark_sky(int view_x)
{
    rd_dirty_world(view_x, 0, rd_view_w(), SURF_BAND_BOT + 1);
}

void weather_update(uint32_t tick, int view_x, int view_y)
{
    int want_rain = now == WX_CLEAR ? 0 : now == WX_RAIN ? WX_RAIN_AMOUNT : 256;
    int want_storm = now == WX_STORM ? 256 : 0;
    int sky_seen = view_y < SURF_BAND_BOT;
    int was_raining = weather_raining();

    if (mode == WX_AUTO && auto_left && --auto_left == 0)
        choose_auto();
    if ((tick & 1) == 0) {
        rain = ease(rain, want_rain, 1);
        storm = ease(storm, want_storm, 1);
    }

    /* drops: new ones at the top of the sky over the view */
    for (int want = rain * DROPS_PER_TICK + (int)(rnd() & 255); want >= 256; want -= 256) {
        for (int i = 0; i < DROPS_MAX; i++)
            if (!drops[i].live) {
                drops[i].x = (int16_t)wrap_x(view_x + rng_range(&rng_state, -16, rd_view_w() + 16));
                drops[i].y = (int16_t)rng_range(&rng_state, 0, 6);
                drops[i].live = 1;
                break;
            }
    }
    for (int i = 0; i < DROPS_MAX; i++) {
        Drop *d = &drops[i];

        if (!d->live)
            continue;
        d->y = (int16_t)(d->y + DROP_SPEED);
        d->x = (int16_t)wrap_x(d->x - 1 - (storm >> 7));    /* the wind  */
        if (d->y >= tank_surface_y(d->x)) {
            Dimple *m = &dimples[next_dimple];

            next_dimple = (next_dimple + 1) % DIMPLES_MAX;
            m->x = d->x;
            m->age = 0;
            m->live = 1;
            d->live = 0;
        }
    }
    for (int i = 0; i < DIMPLES_MAX; i++)
        if (dimples[i].live && ++dimples[i].age >= DIMPLE_LIFE)
            dimples[i].live = 0;
    if (sky_seen && (rain > 0 || was_raining))
        mark_sky(view_x);

    /* lightning in a full storm, and the light under clouds */
    if (storm > 200 && rnd() % LIGHTNING_ODDS == 0 && flash_t == 0 &&
        !settings_count(ROW_MOTION))    /* CALM: no flashes            */
        flash_t = LIGHTNING_TICKS;
    int fl = 0;

    if (flash_t) {
        flash_t--;
        fl = flash_t > LIGHTNING_TICKS / 2 ? LIGHTNING_FLASH
           : (flash_t & 1) ? LIGHTNING_FLASH / 3 : 0;
    }
    light_set_weather(256 - rain * WX_RAIN_DIM / 256 - storm * WX_STORM_DIM / 256, fl);

    /* a storm stirs the sand in view */
    if (storm > 128 && tick % STORM_PUFF_TICKS == 0 &&
        view_y + rd_view_h() > SAND_MIN_Y) {
        int x = view_x + rng_range(&rng_state, 0, rd_view_w() - 1);

        sand_puff(x, tank_sand_top(x), 3 + (storm >> 7), 2);
    }
}

int weather_surface_dy(int wx)
{
    int dy = 0;

    for (int i = 0; i < DIMPLES_MAX; i++) {
        const Dimple *m = &dimples[i];

        if (!m->live)
            continue;
        int d = iabs(wrap_dx(m->x, wx));

        if (m->age < 4) {
            if (d == 0)
                dy += 2;                    /* the drop goes in           */
            else if (d == 1)
                dy += 1;
        } else if (d == m->age / 2 && d > 1) {
            dy -= 1;                        /* a little ring spreads      */
        }
    }
    return dy;
}

int weather_wave_gain(void)
{
    int g = 256 + storm * WX_WAVE_GAIN / 256 + rain / 8;

    return settings_count(ROW_MOTION) ? 128 + g / 4 : g;  /* CALM: gentle */
}

int weather_wave_steps(void)
{
    return storm > 128 && !settings_count(ROW_MOTION) ? 2 : 1;
}

int weather_current_gain(void)
{
    return 256 + storm * WX_CURRENT_GAIN / 256;
}

void weather_compose_sky(Canvas *c, int shift)
{
    if (c->y > SURF_BAND_BOT)
        return;
    for (int i = 0; i < DROPS_MAX; i++) {
        const Drop *d = &drops[i];

        if (!d->live)
            continue;
        int x = d->x + shift;

        if (!cv_overlaps(c, x - 3, d->y - 4, x + 3, d->y))
            continue;
        cv_line(c, x + 1 + (storm >> 7), d->y - 3, x, d->y, COL_RAIN);
    }
}
