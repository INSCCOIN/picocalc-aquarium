/*
 * food.c - flakes of food (see food.h). Portable C, integer only.
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "fixmath.h"
#include "food.h"
#include "render.h"
#include "tank.h"
#include "world.h"

typedef struct {
    int32_t  x, y;          /* world position, 1/256 pixel                */
    int16_t  vy;
    uint16_t settled;       /* ticks left on the sand; 0: still sinking   */
    int16_t  kx, ky;        /* where it was last drawn                    */
    uint8_t  col, live;
} Flake;

static Flake    flakes[FOOD_MAX];
static int      live_count;
static uint32_t rng_state = 99;

static void mark(const Flake *f)
{
    rd_dirty_world(f->kx - 1, f->ky - 1, 4, 3);
}

void food_drop(int x, int y)
{
    rng_state ^= tank_ticks() * 2654435761u;
    for (int n = 0, i = 0; n < FOOD_PINCH && i < FOOD_MAX; i++) {
        Flake *f = &flakes[i];

        if (f->live)
            continue;
        f->x = (int32_t)wrap_x(x + rng_range(&rng_state, -FOOD_SPREAD, FOOD_SPREAD)) * 256;
        f->y = (int32_t)(y + rng_range(&rng_state, 0, 6)) * 256;
        f->vy = (int16_t)rng_range(&rng_state, FOOD_SINK_MIN, FOOD_SINK_MAX);
        f->settled = 0;
        f->col = (uint8_t)(rng_next(&rng_state) & 3);
        f->kx = (int16_t)(f->x >> 8);
        f->ky = (int16_t)(f->y >> 8);
        f->live = 1;
        live_count++;
        mark(f);
        n++;
    }
}

void food_eat(int i)
{
    if (i < 0 || i >= FOOD_MAX || !flakes[i].live)
        return;
    mark(&flakes[i]);
    flakes[i].live = 0;
    live_count--;
}

int food_count(void)
{
    return live_count;
}

int food_nearest(int x, int y, int radius, int settled, int *fx, int *fy)
{
    int best = -1, best_d = radius + 1;

    if (live_count == 0)
        return -1;
    for (int i = 0; i < FOOD_MAX; i++) {
        const Flake *f = &flakes[i];

        if (!f->live || (settled >= 0 && (f->settled != 0) != (settled != 0)))
            continue;
        int dx = iabs(wrap_dx(x, f->kx)), dy = iabs(f->ky - y);
        int d = dx > dy ? dx + dy / 2 : dy + dx / 2;    /* about the distance */

        if (d < best_d) {
            best_d = d;
            best = i;
            *fx = f->kx;
            *fy = f->ky;
        }
    }
    return best;
}

void food_update(void)
{
    if (live_count == 0)
        return;
    for (int i = 0; i < FOOD_MAX; i++) {
        Flake *f = &flakes[i];

        if (!f->live)
            continue;
        if (f->settled) {
            if (--f->settled == 0) {        /* gone into the sand         */
                food_eat(i);
            }
            continue;
        }
        int xi = (int)(f->x >> 8), yi = (int)(f->y >> 8);

        f->x = wrap_x256(f->x + tank_current_at(xi, yi) * FOOD_CURRENT_PCT / 100 +
                         (sin_q8((int)(f->y >> 9) + i * 37) >> 3));
        f->y += f->vy;
        xi = (int)(f->x >> 8);
        yi = (int)(f->y >> 8);
        if (yi >= tank_sand_top(xi)) {
            yi = tank_sand_top(xi);
            f->y = (int32_t)yi * 256;
            f->settled = FOOD_SETTLED_TICKS;
        }
        if (xi != f->kx || yi != f->ky) {
            mark(f);
            f->kx = (int16_t)xi;
            f->ky = (int16_t)yi;
            mark(f);
        }
    }
}

void food_compose(Canvas *c, int shift, int settled_pass)
{
    if (live_count == 0)
        return;
    for (int i = 0; i < FOOD_MAX; i++) {
        const Flake *f = &flakes[i];
        int x = f->kx + shift;

        if (!f->live || (f->settled != 0) != (settled_pass != 0))
            continue;
        if (!cv_overlaps(c, x - 1, f->ky - 1, x + 2, f->ky + 1))
            continue;
        cv_hline(c, x, f->ky, 2, FOOD_COLS[f->col]);
        cv_pixel(c, x + (i & 1), f->ky - 1, FOOD_COLS[(f->col + 1) & 3]);
    }
}
