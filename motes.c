/*
 * motes.c - marine snow (see motes.h). Portable C, integer only.
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "fixmath.h"
#include "light.h"
#include "motes.h"
#include "render.h"
#include "seasons.h"
#include "settings.h"
#include "tank.h"
#include "world.h"

typedef struct {
    int32_t x, y;           /* world position, 1/256 pixel                */
    int16_t vy;             /* sinking speed                              */
    int16_t kx, ky;         /* where it was last drawn                    */
    uint8_t glow, ph, big, live;
} Mote;

static Mote     motes[MOTES_MAX];
static int      count, detail = -1;
static int      was_night = -1;
static uint32_t rng_state = 5;

void motes_reseed(uint32_t seed)
{
    rng_state = seed * 2654435761u + 5u;
}

static void mark(const Mote *m)
{
    rd_dirty_world(m->kx - 1, m->ky - 1, 3, 3);
}

/* a new place inside the view and its margin; from_top: at its top edge */
static void place(Mote *m, int vx, int vy, int from_top)
{
    int x = vx - MOTE_MARGIN + rng_range(&rng_state, 0, rd_view_w() + 2 * MOTE_MARGIN);
    int y0 = vy - MOTE_MARGIN, y1 = vy + rd_view_h() + MOTE_MARGIN;

    if (y0 < SURFACE_Y + 6)
        y0 = SURFACE_Y + 6;
    if (y1 > WORLD_H - 4)
        y1 = WORLD_H - 4;
    m->x = (int32_t)wrap_x(x) * 256;
    m->y = (int32_t)(from_top ? y0 : rng_range(&rng_state, y0, y1)) * 256;
    m->vy = (int16_t)rng_range(&rng_state, MOTE_SINK_MIN, MOTE_SINK_MAX);
    m->glow = (int)(rng_next(&rng_state) % 100u) < MOTE_GLOW_PERCENT;
    m->big = (rng_next(&rng_state) & 3) == 0;
    m->ph = (uint8_t)rng_next(&rng_state);
    m->kx = (int16_t)(m->x >> 8);
    m->ky = (int16_t)(m->y >> 8);
}

void motes_apply_settings(void)
{
    int n = settings_count(ROW_SNOW) * seasons_snow_pct() / 100;
    int d = settings_detail(ROW_SNOW);
    int vx, vy;

    if (n > MOTES_MAX)
        n = MOTES_MAX;
    tank_view(&vx, &vy);
    for (int i = 0; i < MOTES_MAX; i++) {
        Mote *m = &motes[i];

        if (i < n && !m->live) {
            place(m, vx, vy, 0);
            m->live = 1;
            mark(m);
        } else if ((i >= n && m->live) || (m->live && d != detail)) {
            mark(m);
            m->live = i < n;
        }
    }
    count = n;
    detail = d;
}

void motes_view_moved(int view_x, int view_y)
{
    (void)view_x;
    (void)view_y;               /* the update finds the ones left behind */
}

/* a mote glows at night if it is one that can, and always in the dark
 * zone, where more of them glow */
static int glows(const Mote *m, int y, int night)
{
    if (y > DARK_ZONE_Y)
        return m->glow || (m->ph & 3) == 0;
    return night && m->glow;
}

void motes_update(int view_x, int view_y)
{
    int night = light_is_night();
    uint32_t t = tank_ticks();

    if (night != was_night) {
        was_night = night;
        for (int i = 0; i < count; i++)
            if (motes[i].live)
                mark(&motes[i]);
    }
    for (int i = 0; i < count; i++) {
        Mote *m = &motes[i];
        int xi, yi;

        if (!m->live)
            continue;
        xi = (int)(m->x >> 8);
        yi = (int)(m->y >> 8);
        m->x = wrap_x256(m->x + tank_current_at(xi, yi) / 2);
        m->y += m->vy;
        xi = (int)(m->x >> 8);
        yi = (int)(m->y >> 8);

        if (iabs(wrap_dx(view_x + rd_view_w() / 2, xi)) > rd_view_w() / 2 + MOTE_MARGIN ||
            yi < view_y - MOTE_MARGIN || yi > view_y + rd_view_h() + MOTE_MARGIN ||
            yi >= tank_sand_top(xi) - 1) {
            mark(m);
            place(m, view_x, view_y, yi > view_y);
            xi = m->kx;
            yi = m->ky;
            mark(m);
            continue;
        }
        int twinkle = glows(m, yi, night) && detail >= 2 && ((t + m->ph) & 15) == 0;
        if (xi != m->kx || yi != m->ky || twinkle) {
            mark(m);
            m->kx = (int16_t)xi;
            m->ky = (int16_t)yi;
            mark(m);
        }
    }
}

void motes_compose(Canvas *c, int shift, int glow_pass)
{
    int night = light_is_night();
    uint32_t t = tank_ticks();

    if (detail < 2)
        night = 0;
    if (!cv_overlaps(c, c->x, c->y, c->x + c->w, c->y + c->h))
        return;
    for (int i = 0; i < count; i++) {
        const Mote *m = &motes[i];
        int x = m->kx + shift, y = m->ky;
        int glowing = detail >= 2 && glows(m, y, night);

        if (!m->live || glowing != glow_pass)
            continue;
        if (!cv_overlaps(c, x - 1, y - 1, x + 1, y + 1))
            continue;
        if (glowing) {
            int lit = (int)((t / 4 + m->ph) & 31);
            uint16_t col = lit < 16 ? COL_MOTE_GLOW : COL_MOTE_GLOW2;

            cv_pixel(c, x, y, col);
            if (m->big || lit < 4) {
                cv_pixel(c, x - 1, y, COL_MOTE_GLOW2);
                cv_pixel(c, x + 1, y, COL_MOTE_GLOW2);
            }
        } else {
            cv_pixel(c, x, y, m->big ? COL_MOTE : COL_MOTE_DIM);
            if (m->big && detail >= 2)
                cv_pixel(c, x + 1, y, COL_MOTE_DIM);
        }
    }
}
