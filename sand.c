/*
 * sand.c - tracks in the sand and puffs of sand (see sand.h). Portable C,
 * integer only.
 *
 * A track is a few pixels of the sand drawn darker; it fades in three steps
 * and is gone after TRACK_LIFE ticks. A puff is a handful of grains that
 * fly up and out, slow down, sink and thin out. Both are kept in small rings:
 * when they are full the oldest makes way.
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "fixmath.h"
#include "render.h"
#include "sand.h"
#include "tank.h"
#include "world.h"

typedef struct {
    int16_t  x, y;          /* the sand's top where it was made           */
    uint16_t age;
    uint8_t  kind, live;
} Track;

typedef struct {
    int32_t  x, y;          /* 1/256 pixel                                */
    int16_t  vx, vy;
    int16_t  kx, ky;        /* where it was last drawn                    */
    uint8_t  age, life, live;
} Grain;

static Track    tracks[TRACKS_MAX];
static Grain    grains[GRAINS_MAX];
static int      next_track, next_grain;
static uint16_t puff_col = SAND_PUFF_COL;
static uint32_t rng_state = 23;

void sand_set_colour(uint16_t col)
{
    puff_col = col;
}

static void mark_track(const Track *t)
{
    rd_dirty_world(t->x - 3, t->y, 7, 4);
}

static void mark_grain(const Grain *g)
{
    rd_dirty_world(g->kx - 1, g->ky - 1, 3, 3);
}

void sand_reset(void)
{
    for (int i = 0; i < TRACKS_MAX; i++)
        tracks[i].live = 0;
    for (int i = 0; i < GRAINS_MAX; i++)
        grains[i].live = 0;
}

void sand_track(int x, int kind)
{
    Track *t = &tracks[next_track];

    next_track = (next_track + 1) % TRACKS_MAX;
    if (t->live)
        mark_track(t);
    t->x = (int16_t)wrap_x(x);
    t->y = (int16_t)tank_sand_top(t->x);
    t->age = 0;
    t->kind = (uint8_t)kind;
    t->live = 1;
    mark_track(t);
}

void sand_puff(int x, int y, int n, int power)
{
    for (int k = 0; k < n; k++) {
        Grain *g = &grains[next_grain];

        next_grain = (next_grain + 1) % GRAINS_MAX;
        if (g->live)
            mark_grain(g);
        g->x = (int32_t)wrap_x(x + rng_range(&rng_state, -3, 3)) * 256;
        g->y = (int32_t)(y - 1) * 256;
        g->vx = (int16_t)(rng_range(&rng_state, -90, 90) * power);
        g->vy = (int16_t)(-rng_range(&rng_state, 30, 90) * power);
        g->age = 0;
        g->life = (uint8_t)rng_range(&rng_state, GRAIN_LIFE_MIN, GRAIN_LIFE_MAX);
        g->kx = (int16_t)(g->x >> 8);
        g->ky = (int16_t)(g->y >> 8);
        g->live = 1;
        mark_grain(g);
    }
}

void sand_update(void)
{
    for (int i = 0; i < TRACKS_MAX; i++) {
        Track *t = &tracks[i];

        if (!t->live)
            continue;
        int was = t->age * 3 / TRACK_LIFE;

        t->age++;
        if (t->age >= TRACK_LIFE) {
            t->live = 0;
            mark_track(t);
        } else if (t->age * 3 / TRACK_LIFE != was) {
            mark_track(t);
        }
    }
    for (int i = 0; i < GRAINS_MAX; i++) {
        Grain *g = &grains[i];

        if (!g->live)
            continue;
        g->vx = (int16_t)(g->vx * 14 / 16);
        g->vy = (int16_t)(g->vy * 14 / 16 + GRAIN_SINK);
        g->x = wrap_x256(g->x + g->vx);
        g->y += g->vy;
        int xi = (int)(g->x >> 8), yi = (int)(g->y >> 8);

        if (++g->age >= g->life || yi >= tank_sand_top(xi)) {
            g->live = 0;
            mark_grain(g);
            continue;
        }
        if (xi != g->kx || yi != g->ky || g->age == g->life / 2) {
            mark_grain(g);
            g->kx = (int16_t)xi;
            g->ky = (int16_t)yi;
            mark_grain(g);
        }
    }
}

/* the canvas pixel at a world point, darkened to f/256 */
static void darken(Canvas *c, int x, int y, int f)
{
    if (x < c->x || x >= c->x + c->w || y < c->y || y >= c->y + c->h)
        return;
    uint16_t *p = &c->px[(y - c->y) * c->w + (x - c->x)];
    int r = (*p >> 11) * f >> 8, g = ((*p >> 5) & 63) * f >> 8, b = (*p & 31) * f >> 8;

    *p = (uint16_t)((r << 11) | (g << 5) | b);
}

void sand_compose_tracks(Canvas *c, int shift)
{
    static const uint8_t SHADE[3] = { 150, 186, 220 };     /* fading      */

    for (int i = 0; i < TRACKS_MAX; i++) {
        const Track *t = &tracks[i];

        if (!t->live)
            continue;
        int x = t->x + shift, y = t->y;

        if (!cv_overlaps(c, x - 3, y, x + 3, y + 3))
            continue;
        int f = SHADE[t->age * 3 / TRACK_LIFE];

        if (t->kind == TRACK_FEET) {        /* little prints, legs apart  */
            darken(c, x - 2, y + 1, f);
            darken(c, x, y + 2, f);
            darken(c, x + 2, y + 1, f);
        } else {                            /* a scuff where it landed    */
            for (int k = -2; k <= 2; k++)
                darken(c, x + k, y + 1 + (iabs(k) == 2), f);
        }
    }
}

void sand_compose_puffs(Canvas *c, int shift)
{
    for (int i = 0; i < GRAINS_MAX; i++) {
        const Grain *g = &grains[i];

        if (!g->live)
            continue;
        int x = g->kx + shift, y = g->ky;

        if (!cv_overlaps(c, x - 1, y - 1, x + 1, y + 1))
            continue;
        cv_pixel(c, x, y, puff_col);
        if (g->age < g->life / 2)           /* a young grain is a clump   */
            cv_pixel(c, x + 1, y, puff_col);
    }
}
