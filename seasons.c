/*
 * seasons.c - the seasons and coral spawning (see seasons.h). Portable C,
 * integer only.
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "decor.h"
#include "fixmath.h"
#include "life.h"
#include "light.h"
#include "motes.h"
#include "render.h"
#include "seasons.h"
#include "settings.h"
#include "tank.h"
#include "world.h"

typedef struct {
    int32_t x, y;           /* world position, 1/256 pixel                */
    int16_t vy;             /* rising speed (negative)                    */
    int16_t vx;             /* its own drift sideways                     */
    int16_t kx, ky;         /* where it was last drawn                    */
    uint16_t age;
    uint8_t col, ph, live;
} Speck;

static Speck    specks[SPAWN_SPECKS];
static int      season = -2;            /* -2: not worked out yet         */
static int      spawning, was_night = -1, told;
static uint32_t rng_state = 11;

/* the water's tint in each season, 256 leaves a colour as it is */
static const int16_t SEASON_TINT[4][3] = {
    { 236, 256, 230 },                  /* spring: green with plankton    */
    { 256, 256, 256 },                  /* summer: clear                  */
    { 256, 224, 178 },                  /* autumn: amber                  */
    { 212, 230, 256 },                  /* winter: cold and blue          */
};
static const uint8_t SEASON_SNOW[4] = { 140, 90, 110, 70 };
static const char *const SEASON_SHOWN[4] = { "SPRING", "SUMMER", "AUTUMN", "WINTER" };
static const uint16_t SPECK_COLS[4] = {
    PIX(255, 190, 220), PIX(255, 240, 230), PIX(255, 170, 120), PIX(250, 120, 170)
};

static int work_out(void)
{
    int m = clamp(settings_count(ROW_SEASON), 0, SEASON_MODES - 1);

    if (m == SEASON_OFF)
        return SEA_NONE;
    if (m == SEASON_AUTO)
        return (int)((light_days() / SEASON_DAYS) % 4u);
    return m - SEASON_SPRING;
}

static void set_season(int s)
{
    if (s == season)
        return;
    season = s;
    if (s == SEA_NONE)
        light_set_season(256, 256, 256);
    else
        light_set_season(SEASON_TINT[s][0], SEASON_TINT[s][1], SEASON_TINT[s][2]);
    motes_apply_settings();             /* more or less plankton          */
}

void seasons_apply_settings(void)
{
    int s = work_out();

    if (season != -2 && s != season && s != SEA_NONE)
        life_notice(SEASON_SHOWN[s]);
    set_season(s);
}

void seasons_next(void)
{
    settings_set_count(ROW_SEASON, (settings_count(ROW_SEASON) + 1) % SEASON_MODES);
    set_season(work_out());
}

int seasons_now(void)
{
    return season < 0 ? SEA_NONE : season;
}

const char *seasons_name(void)
{
    int m = clamp(settings_count(ROW_SEASON), 0, SEASON_MODES - 1);

    if (m == SEASON_OFF)
        return "SEASONS OFF";
    return SEASON_SHOWN[seasons_now() == SEA_NONE ? 0 : seasons_now()];
}

int seasons_snow_pct(void)
{
    return season < 0 || season == SEA_NONE ? 100 : SEASON_SNOW[season];
}

int seasons_spawning(void)
{
    return spawning;
}

static void mark(const Speck *p)
{
    rd_dirty_world(p->kx - 1, p->ky - 1, 3, 3);
}

/* tonight's the night? */
static int spawn_night(void)
{
    int m = clamp(settings_count(ROW_SPAWNING), 0, SPAWN_MODES - 1);

    if (m == SPAWN_OFF || decor_coral_count() == 0)
        return 0;
    if (m == SPAWN_NIGHTLY)
        return 1;
    return light_moon_phase() == MOON_PHASES / 2;
}

/* a speck from a coral near the view, or none if no coral is near */
static void let_go(Speck *p, int view_x, int view_y)
{
    int n = decor_coral_count();
    int i = (int)(rng_next(&rng_state) % (uint32_t)n);
    int x, y;

    decor_coral(i, &x, &y);
    if (iabs(wrap_dx(view_x + rd_view_w() / 2, x)) > rd_view_w() / 2 + 40 ||
        y < view_y - 40 || y > view_y + rd_view_h() + 60)
        return;
    x += rng_range(&rng_state, -16, 16);
    y -= rng_range(&rng_state, 0, 10);
    p->x = (int32_t)wrap_x(x) * 256;
    p->y = (int32_t)y * 256;
    p->vy = (int16_t)-rng_range(&rng_state, SPECK_RISE_MIN, SPECK_RISE_MAX);
    p->vx = (int16_t)rng_range(&rng_state, -60, 60);
    p->col = (uint8_t)(rng_next(&rng_state) & 3);
    p->ph = (uint8_t)rng_next(&rng_state);
    p->age = 0;
    p->kx = (int16_t)(p->x >> 8);
    p->ky = (int16_t)(p->y >> 8);
    p->live = 1;
    mark(p);
}

void seasons_update(uint32_t tick, int view_x, int view_y)
{
    int night = light_is_night();

    if (tick % (TICKS_PER_SEC * 2) == 0) {
        int s = work_out();

        if (s != season) {
            if (s != SEA_NONE && season != -2)
                life_notice(SEASON_SHOWN[s]);
            set_season(s);
        }
    }
    if (night != was_night || tick % (TICKS_PER_SEC * 2) == 1) {
        was_night = night;
        spawning = night && spawn_night();
        if (spawning && !told)
            life_notice("CORAL SPAWNING TONIGHT");
        if (!night)
            told = 0;
        else if (spawning)
            told = 1;
    }

    for (int i = 0; i < SPAWN_SPECKS; i++) {
        Speck *p = &specks[i];

        if (!p->live) {
            if (spawning && (rng_next(&rng_state) % SPAWN_ODDS) == 0)
                let_go(p, view_x, view_y);
            continue;
        }
        int xi = (int)(p->x >> 8), yi;

        p->x = wrap_x256(p->x + tank_current_at(xi, (int)(p->y >> 8)) / 2 + p->vx +
                         sin_q8((int)(tick * 3) + p->ph * 7) / 3);
        p->y += p->vy;
        p->age++;
        xi = (int)(p->x >> 8);
        yi = (int)(p->y >> 8);
        if (yi < SURFACE_Y + 12 || p->age > SPECK_LIFE ||
            (!night && p->age > SPECK_LIFE / 4)) {
            mark(p);
            p->live = 0;
            continue;
        }
        if (xi != p->kx || yi != p->ky || ((tick + p->ph) & 7) == 0) {
            mark(p);
            p->kx = (int16_t)xi;
            p->ky = (int16_t)yi;
            mark(p);
        }
    }
}

void seasons_compose(Canvas *c, int shift)
{
    uint32_t t = tank_ticks();

    for (int i = 0; i < SPAWN_SPECKS; i++) {
        const Speck *p = &specks[i];
        int x = p->kx + shift, y = p->ky;

        if (!p->live || !cv_overlaps(c, x - 1, y - 1, x + 1, y + 1))
            continue;
        cv_pixel(c, x, y, SPECK_COLS[p->col]);
        if (((t / 8 + p->ph) & 3) == 0) {   /* a little twinkle           */
            cv_pixel(c, x - 1, y, SPECK_COLS[p->col]);
            cv_pixel(c, x + 1, y, SPECK_COLS[p->col]);
            cv_pixel(c, x, y - 1, SPECK_COLS[p->col]);
        }
    }
}
