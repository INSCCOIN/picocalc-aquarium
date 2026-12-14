/*
 * tank.c - the ocean: background (sky, surface, water, sand), the water
 * current, the vents and their bubbles, the view and following, and the
 * order everything is drawn in. See tank.h.
 *
 * The world is WORLD_W x WORLD_H pixels and wraps round sideways. A canvas
 * is in world coordinates (render.h); near the seam, things are drawn at
 * their place and a world's width to the side (shift), so they come into
 * view from either side.
 *
 * All arithmetic is integer. Positions of moving things are in 1/256 pixel.
 *
 * Author: Thomas Dzubin (the aquarium); the ocean rework builds on it.
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "critters.h"
#include "decor.h"
#include "dwellers.h"
#include "fish.h"
#include "fixmath.h"
#include "food.h"
#include "jellies.h"
#include "light.h"
#include "motes.h"
#include "sand.h"
#include "theme.h"
#include "visitors.h"
#include "weather.h"
#include "platform.h"
#include "plants.h"
#include "render.h"
#include "settings.h"
#include "sound.h"
#include "seasons.h"
#include "tank.h"
#include "world.h"

typedef struct {
    int32_t x, y;       /* world position, 1/256 pixel                  */
    int16_t vy;         /* rise speed, 1/256 pixel per tick             */
    uint8_t r;          /* radius in pixels                             */
    uint8_t ph;         /* wobble phase                                 */
    uint8_t live;
} Bubble;

typedef struct {
    int16_t x;          /* world x of the middle                        */
    uint8_t age;        /* ticks since it began; RIPPLE_LIFE: gone      */
} Ripple;

static Bubble   bubbles[BUBBLES_MAX];
static int      bubble_count;
static Ripple   ripples[RIPPLES_MAX];
static int      view_x = VIEW_START_X, view_y = VIEW_START_Y;
static int      follow = -1;            /* what the view follows, -1: none */

static int      bubble_target;          /* wanted in the water at a time   */
static int      bubble_detail = -1;
static int      current_scale;          /* 256 is the tuned current        */
static int      spawn_acc;              /* 1/256 of a bubble owed          */
static int      next_vent;              /* the vent that blows next        */
static int      waves_on = -1, waves_detail;
static uint32_t wave_t;                 /* the waves' clock                */
static uint32_t tick_count;
static uint32_t rng_state = 1;

static uint16_t water_row[WORLD_H];     /* water colour of each world row   */
static int16_t  sand_y[WORLD_W];        /* the sand's top in each column    */

/* ===================================================================== */
/*  Small helpers                                                         */
/* ===================================================================== */
static uint32_t rnd(void)
{
    return rng_next(&rng_state);
}

static int sand_top(int wx)
{
    return sand_y[wrap_x(wx)];
}

/* sideways push of the water at a world point, 1/256 pixel per tick; the
 * phases come round whole along the world, so it joins at the seam */
static int current_at(int wx, int wy)
{
    wx = wrap_x(wx);
    int p1 = (int)(tick_count / CUR_TIME_DIV1) + wx * CUR_K1 * 256 / WORLD_W;
    int p2 = (int)(tick_count / CUR_TIME_DIV2) + wx * CUR_K2 * 256 / WORLD_W -
             wy / CUR_Y_DIV2;
    int c = (sin_q8(p1) * CUR_AMP1 + sin_q8(p2) * CUR_AMP2) >> 8;

    return (c * current_scale * weather_current_gain()) >> 16;
}

int tank_current_at(int wx, int wy)
{
    return current_at(wx, wy);
}

int tank_sand_top(int wx)
{
    return sand_top(wx);
}

uint32_t tank_ticks(void)
{
    return tick_count;
}

/* ===================================================================== */
/*  The surface: two rolling sines and the rings of ripples               */
/* ===================================================================== */
static int surface_at(int wx)
{
    int y = SURFACE_Y;

    if (waves_on <= 0)
        return y;
    wx = wrap_x(wx);
    y += ((sin_q8(wx * WAVE_K1 * 256 / WORLD_W + (int)(wave_t * WAVE_T1)) * WAVE_AMP1 +
           sin_q8(wx * WAVE_K2 * 256 / WORLD_W - (int)(wave_t * WAVE_T2)) * WAVE_AMP2) >> 8)
         * weather_wave_gain() / 256;
    if (waves_detail >= 2)
        y += weather_surface_dy(wx);
    if (waves_detail >= 2) {
        for (int i = 0; i < RIPPLES_MAX; i++) {
            const Ripple *r = &ripples[i];
            if (r->age >= RIPPLE_LIFE)
                continue;
            int d = iabs(wrap_dx(r->x, wx));
            int rad = r->age * RIPPLE_SPEED;
            if (iabs(d - rad) <= 1)
                y -= RIPPLE_AMP * (RIPPLE_LIFE - r->age) / RIPPLE_LIFE;
        }
    }
    return y;
}

int tank_surface_y(int wx)
{
    return surface_at(wx);
}

void tank_ripple(int wx)
{
    if (waves_on <= 0 || waves_detail < 2)
        return;
    for (int i = 0; i < RIPPLES_MAX; i++)
        if (ripples[i].age >= RIPPLE_LIFE) {
            ripples[i].x = (int16_t)wrap_x(wx);
            ripples[i].age = 0;
            return;
        }
}

static void mark_surface(void)
{
    rd_dirty_world(view_x, SURF_BAND_TOP, rd_view_w(), SURF_BAND_BOT - SURF_BAND_TOP + 1);
}

static void update_surface(void)
{
    if (waves_on <= 0)
        return;
    if (tick_count % WAVE_RATE == 0) {
        wave_t += (uint32_t)weather_wave_steps();
        for (int i = 0; i < RIPPLES_MAX; i++)
            if (ripples[i].age < RIPPLE_LIFE)
                ripples[i].age = (uint8_t)(ripples[i].age + WAVE_RATE);
        if (view_y < SURF_BAND_BOT)
            mark_surface();
    }
}

/* ===================================================================== */
/*  The view and following                                                */
/* ===================================================================== */
static void place_view(int x, int y)
{
    view_x = wrap_x(x);
    view_y = clamp(y, 0, WORLD_H - rd_view_h());
    rd_set_origin(view_x, view_y);
    motes_view_moved(view_x, view_y);
}

void tank_view(int *x, int *y)
{
    *x = view_x;
    *y = view_y;
}

void tank_set_view(int x, int y)
{
    place_view(x, y);
}

/* a new zoom about the middle of the view */
void tank_set_zoom(int level)
{
    int cx = view_x + rd_view_w() / 2, cy = view_y + rd_view_h() / 2;

    rd_set_zoom(level);
    place_view(cx - rd_view_w() / 2, cy - rd_view_h() / 2);
    rd_dirty_all();
}

/* where the thing being followed is; 0 if it is gone */
static int follow_pos(int id, int *x, int *y)
{
    if (id < 0)
        return 0;
    if (id < FISH_MAX)
        return fish_pos(id, x, y);
    return critters_turtle_pos(id - FISH_MAX, x, y);
}

int tank_follow_next(void)
{
    int start = follow;

    for (int k = 0; k < FISH_MAX + TURTLE_MAX; k++) {
        int id = (start + 1 + k) % (FISH_MAX + TURTLE_MAX);
        int x, y;

        if (follow_pos(id, &x, &y)) {
            follow = id;
            return 1;
        }
    }
    follow = -1;
    return 0;
}

void tank_follow_stop(void)
{
    follow = -1;
}

int tank_following(void)
{
    return follow >= 0;
}

const char *tank_follow_name(void)
{
    if (follow < 0)
        return "";
    if (follow < FISH_MAX)
        return fish_name(follow);
    return "SEA TURTLE";
}

/* keep the followed one inside the middle box of the view */
static void follow_step(void)
{
    int fx, fy;

    if (!follow_pos(follow, &fx, &fy)) {
        follow = -1;
        return;
    }
    int dx = wrap_dx(view_x + rd_view_w() / 2, fx);
    int dy = fy - (view_y + rd_view_h() / 2);
    int bx = rd_to_world(FOLLOW_BOX_X), by = rd_to_world(FOLLOW_BOX_Y);
    int mx = 0, my = 0;

    if (dx > bx)
        mx = clamp(dx - bx, 0, FOLLOW_STEP);
    else if (dx < -bx)
        mx = clamp(dx + bx, -FOLLOW_STEP, 0);
    if (dy > by)
        my = clamp(dy - by, 0, FOLLOW_STEP);
    else if (dy < -by)
        my = clamp(dy + by, -FOLLOW_STEP, 0);
    if (mx || my)
        place_view(view_x + mx, view_y + my);
}

/* ===================================================================== */
/*  Set up                                                                */
/* ===================================================================== */
static int lerp_channel(int a, int b, int t)    /* t is 0..255 */
{
    return a + (b - a) * t / 255;
}

/* the water's colour row by row, from the theme */
static void make_water(void)
{
    int tr, tg, tb, br, bg, bb, dr, dg, db;

    theme_water(0, &tr, &tg, &tb);
    theme_water(1, &br, &bg, &bb);
    theme_water(2, &dr, &dg, &db);
    for (int y = 0; y < WORLD_H; y++) {
        if (y <= SAND_BASE_Y) {
            int t = clamp((y - SURFACE_Y) * 255 / (SAND_BASE_Y - SURFACE_Y), 0, 255);

            water_row[y] = PIX(lerp_channel(tr, br, t), lerp_channel(tg, bg, t),
                               lerp_channel(tb, bb, t));
        } else {
            int t = clamp((y - SAND_BASE_Y) * 255 / (TRENCH_FLOOR_Y - SAND_BASE_Y), 0, 255);

            water_row[y] = PIX(lerp_channel(br, dr, t), lerp_channel(bg, dg, t),
                               lerp_channel(bb, db, t));
        }
    }
}

void tank_init(uint32_t seed)
{
    tank_reseed(seed);
    make_water();

    for (int x = 0; x < WORLD_W; x++) {
        int dune   = sin_q8(x * SAND_K1 * 256 / WORLD_W) * SAND_A1;
        int ripple = sin_q8(x * SAND_K2 * 256 / WORLD_W) * SAND_A2;
        int y = SAND_BASE_Y + ((dune + ripple) >> 8);
        int u = x - TRENCH_X0;

        if (u > 0 && u < TRENCH_W) {    /* the trench: slopes and a floor */
            int f;                       /* 0 on the shelf, 256 on the floor */

            if (u < TRENCH_SLOPE)
                f = (sin_q8(u * 128 / TRENCH_SLOPE - 64) + 256) / 2;
            else if (u >= TRENCH_W - TRENCH_SLOPE)
                f = (sin_q8((TRENCH_W - u) * 128 / TRENCH_SLOPE - 64) + 256) / 2;
            else
                f = 256;
            int bumps = (sin_q8(x * 3) * 3 + sin_q8(x * 11 + 40) * 2) >> 8;

            y += (TRENCH_FLOOR_Y - SAND_BASE_Y) * f / 256 + bumps * f / 256;
        }
        sand_y[x] = (int16_t)clamp(y, SAND_MIN_Y, WORLD_H - 4);
    }
    for (int i = 0; i < RIPPLES_MAX; i++)
        ripples[i].age = RIPPLE_LIFE;
    sand_reset();

    place_view(VIEW_START_X, VIEW_START_Y);
    tank_apply_settings();
}

void tank_reseed(uint32_t seed)
{
    rng_state = seed ? seed : 1;
    fish_reseed(seed);
    dwellers_reseed(seed);
    jellies_reseed(seed);
    critters_reseed(seed);
    motes_reseed(seed);
    visitors_reseed(seed);
}

/* ===================================================================== */
/*  Settings the user can change                                          */
/* ===================================================================== */
static void mark_bubble(const Bubble *b)
{
    int bx = (int)(b->x >> 8);
    int by = (int)(b->y >> 8);
    int r1 = b->r + 1;

    rd_dirty_world(bx - r1, by - r1, 2 * r1 + 1, 2 * r1 + 1);
}

void tank_apply_settings(void)
{
    if (theme_apply()) {                /* new colours: everything anew    */
        make_water();
        sand_set_colour(theme_sand(0));
        light_theme_changed();
        rd_dirty_all();
    }
    int bd = settings_detail(ROW_BUBBLES);
    int cs = settings_count(ROW_CURRENT);
    int won = settings_count(ROW_WAVES), wd = settings_detail(ROW_WAVES);

    if (bd != bubble_detail) {
        bubble_detail = bd;
        for (int i = 0; i < BUBBLES_MAX; i++)
            if (bubbles[i].live)
                mark_bubble(&bubbles[i]);
    }
    if (won != waves_on || wd != waves_detail) {
        waves_on = won;
        waves_detail = wd;
        mark_surface();
    }
    bubble_target = settings_count(ROW_BUBBLES);
    current_scale = CURRENT_SCALE[clamp(cs, 0, CURRENT_LEVELS - 1)];

    rd_set_tile(settings_count(ROW_TILE) ? TILE_LARGE : TILE_SMALL);
    rd_set_async(settings_count(ROW_CORE2) && plat_core2_start());

    decor_apply_settings();
    plants_apply_settings();
    fish_apply_settings();
    dwellers_apply_settings();
    jellies_apply_settings();
    critters_apply_settings();
    motes_apply_settings();
    weather_apply_settings();
    seasons_apply_settings();
    visitors_apply_settings();
    light_apply_settings();
}

void tank_layout_changed(void)
{
    decor_rebuild();
    plants_rebuild();
    critters_layout_changed();
    if (next_vent >= decor_vent_count())
        next_vent = 0;
    rd_dirty_all();
}

int tank_bubble_count(void)
{
    return bubble_count;
}

/* ===================================================================== */
/*  Things the user does                                                  */
/* ===================================================================== */
void tank_feed(void)
{
    int x = view_x + rd_view_w() / 2;
    int y = view_y + 4;

    if (view_y <= SURFACE_Y + 4) {
        y = surface_at(x) + 2;
        for (int k = -1; k <= 1; k++)
            tank_ripple(x + k * FOOD_SPREAD / 2);
        sound_event(SOUND_FEED, 0);
    }
    food_drop(x, y);
    fish_food_dropped();
}

void tank_tap(void)
{
    int cx = view_x + rd_view_w() / 2, cy = view_y + rd_view_h() / 2;

    fish_startle(cx, cy, FISH_STARTLE_R);
    critters_startle(cx, cy, FISH_STARTLE_R);
    dwellers_startle(cx, cy, FISH_STARTLE_R);
}

/* ===================================================================== */
/*  One tick of the world                                                 */
/* ===================================================================== */
/* start one bubble at the next vent in turn */
static void spawn_bubble(void)
{
    int vents = decor_vent_count();
    int vx, vy;

    if (vents <= 0)
        return;
    next_vent = (next_vent + 1) % vents;
    decor_vent(next_vent, &vx, &vy);

    for (int i = 0; i < BUBBLES_MAX; i++) {
        Bubble *b = &bubbles[i];
        if (b->live)
            continue;

        int r = BUBBLE_R_TABLE[rnd() & (BUBBLE_R_COUNT - 1)];
        int x = vx + (int)(rnd() % (2 * BUBBLER_JITTER + 1)) - BUBBLER_JITTER;

        b->x = (int32_t)wrap_x(x) * 256;
        b->y = (int32_t)(vy - r - 1) * 256;
        b->r = (uint8_t)r;
        b->vy = (int16_t)(BUBBLE_VY_BASE + BUBBLE_VY_PER_R * r);
        b->ph = (uint8_t)rnd();
        b->live = 1;
        bubble_count++;
        mark_bubble(b);
        if (iabs(wrap_dx(view_x + rd_view_w() / 2, x)) < rd_view_w() &&
            iabs(vy - (view_y + rd_view_h() / 2)) < rd_view_h())
            sound_event(SOUND_BLOOP, r);        /* heard near the view   */
        return;
    }
}

static void move_bubble(Bubble *b)
{
    int bx = (int)(b->x >> 8);
    int by = (int)(b->y >> 8);

    mark_bubble(b);

    b->x = wrap_x256(b->x + current_at(bx, by) + (sin_q8(b->ph) >> BUBBLE_WOB_SHIFT));
    b->ph = (uint8_t)(b->ph + BUBBLE_WOB_PH_STEP);
    b->y -= b->vy;

    bx = (int)(b->x >> 8);
    by = (int)(b->y >> 8);
    if (by < surface_at(bx) + b->r) {
        b->live = 0;                    /* popped at the surface         */
        bubble_count--;
        tank_ripple(bx);
        if (view_y < SURF_BAND_BOT && iabs(wrap_dx(view_x + rd_view_w() / 2, bx)) < rd_view_w())
            sound_event(SOUND_PIP, b->r);
        return;
    }
    mark_bubble(b);
}

void tank_update(int pan_x, int pan_y)
{
    tick_count++;

    if (pan_x || pan_y) {
        follow = -1;
        int step = rd_to_world(PAN_PX_PER_TICK) > 0 ? rd_to_world(PAN_PX_PER_TICK) : 1;

        place_view(view_x + pan_x * step, view_y + pan_y * step);
    } else if (follow >= 0) {
        follow_step();
    }

    if (light_update(tick_count))
        rd_dirty_all();                 /* the light changed everywhere  */
    update_surface();

    sound_set_current(clamp(iabs(current_at(view_x + rd_view_w() / 2, SWISH_PROBE_Y)) *
                            CURRENT_LEVEL_SCALE, 0, 255));
    food_update();
    fish_update(tick_count);
    plants_update(tick_count);
    dwellers_update();
    jellies_update();
    critters_update(tick_count);
    motes_update(view_x, view_y);
    weather_update(tick_count, view_x, view_y);
    seasons_update(tick_count, view_x, view_y);
    visitors_update(tick_count, view_x, view_y);
    sand_update();

    for (int i = 0; i < BUBBLES_MAX; i++)
        if (bubbles[i].live)
            move_bubble(&bubbles[i]);

    if (decor_vent_count() > 0) {
        spawn_acc += bubble_target * 256 / BUBBLE_LIFE_TICKS;
        while (spawn_acc >= 256) {
            spawn_acc -= 256;
            spawn_bubble();
        }
    } else {
        spawn_acc = 0;
    }
}

/* ===================================================================== */
/*  Drawing                                                               */
/* ===================================================================== */
static uint16_t sand_colour(int wx, int y)
{
    uint32_t h = (uint32_t)wx * 0x9E3779B1u + (uint32_t)y * 0x85EBCA6Bu;

    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    return theme_sand((int)(h >> 8));
}

static uint32_t hash2(int a, int b)
{
    uint32_t h = (uint32_t)a * 0x27D4EB2Fu ^ (uint32_t)b * 0x165667B1u;

    h ^= h >> 15;
    h *= 0x85EBCA77u;
    h ^= h >> 13;
    return h;
}

static void draw_background(Canvas *c)
{
    uint16_t sky = light_sky_col();
    int glints = waves_on > 0 && waves_detail >= 2;
    static int16_t surf[SURF_CACHE_W];  /* the surface of each column     */
    int surf_made = 0;

    for (int y = c->y; y < c->y + c->h; y++) {
        uint16_t *row = c->px + (y - c->y) * c->w;

        if (y < SURF_BAND_TOP) {
            cv_hline(c, c->x, y, c->w, sky);
            continue;
        }
        if (y <= SURF_BAND_BOT) {           /* the waves: column by column */
            if (!surf_made) {
                for (int i = 0; i < c->w && i < SURF_CACHE_W; i++)
                    surf[i] = (int16_t)surface_at(c->x + i);
                surf_made = 1;
            }
            for (int i = 0; i < c->w; i++) {
                int wx = c->x + i;
                int s = i < SURF_CACHE_W ? surf[i] : surface_at(wx);
                uint16_t col;

                if (y < s)
                    col = sky;
                else if (y == s)
                    col = (glints && (hash2(wrap_x(wx) >> 2, (int)(wave_t >> 3)) & 15) == 0)
                          ? SURFACE_GLINT : SURFACE_COL;
                else if (y <= s + SURFACE_SHADE_ROWS)
                    col = SURFACE_SHADE;
                else
                    col = water_row[y];
                row[i] = col;
            }
            continue;
        }
        uint16_t water = water_row[y];
        if (y < SAND_MIN_Y) {
            cv_hline(c, c->x, y, c->w, water);
            continue;
        }
        for (int i = 0; i < c->w; i++) {
            int wx = wrap_x(c->x + i);
            int d = y - sand_y[wx];

            if (d < 0)
                row[i] = water;
            else if (d < SAND_SKIN)
                row[i] = sand_colour(wx, y);
            else                        /* rock under the sand, in layers */
                row[i] = theme_rock((y + (sin_q8(wx * 2) >> 6)) / 6 +
                                    (hash2(wx >> 1, y) & 7 ? 0 : 1));
        }
    }
}

/* the moon in its phase: the lit disc, then the dark part of it as a disc
 * of sky colour slid across (from the left as it waxes, to the right as it
 * wanes); a new moon is only a faint ring */
static void draw_moon(Canvas *c, int x, int y, int ph)
{
    int r = MOON_R, half = MOON_PHASES / 2;
    uint16_t sky = light_sky_col();

    if (!cv_overlaps(c, x - r - 1, y - r - 1, x + r + 1, y + r + 1))
        return;
    if (ph == 0) {
        for (int a = 0; a < 256; a += 16)
            cv_pixel(c, x + sin_q8(a + 64) * r / 256, y + sin_q8(a) * r / 256, COL_MOON_DIM);
        return;
    }
    cv_ellipse(c, x, y, r, r, COL_MOON);
    if (ph == half)
        return;
    int off = 2 * r * (ph < half ? ph : MOON_PHASES - ph) / half + 1;

    for (int dy = -r; dy <= r; dy++) {      /* the shadow, row by row      */
        int w = 0;

        while ((w + 1) * (w + 1) + dy * dy <= r * r + r)
            w++;
        int sx = ph < half ? x - off : x + off;

        for (int dx = -w; dx <= w; dx++) {
            int px = sx + dx;

            if (iabs(px - x) <= w)          /* only over the moon's disc   */
                cv_pixel(c, px, y + dy, sky);
        }
    }
    if (ph != half)                         /* the moon's dark edge, faint */
        for (int a = 0; a < 256; a += 32)
            if ((ph < half) == (sin_q8(a + 64) < 0))
                cv_pixel(c, x + sin_q8(a + 64) * r / 256, y + sin_q8(a) * r / 256, COL_MOON_DIM);
}

/* the sun by day, the moon and stars by night, in the strip of sky */
static void draw_sky(Canvas *c, int shift)
{
    if (c->y >= SURF_BAND_TOP)
        return;
    if (light_level() < NIGHT_LIGHT) {
        for (int k = 0; k < 40; k++) {
            uint32_t h = hash2(k, 77);
            int sx = (int)(h % WORLD_W) + shift;
            int sy = 2 + (int)((h >> 16) % (SURFACE_Y - 8));

            cv_pixel(c, sx, sy, COL_STAR);
        }
        draw_moon(c, MOON_X + shift, MOON_Y, light_moon_phase());
    } else {
        cv_ellipse(c, 420 + shift, 10, 6, 6, COL_YELLOW);
    }
}

static void draw_bubble(Canvas *c, const Bubble *b, int shift)
{
    int cx = (int)(b->x >> 8) + shift;
    int cy = (int)(b->y >> 8);
    int r = b->r;

    if (!cv_overlaps(c, cx - r, cy - r, cx + r, cy + r))
        return;

    int outer = r * r + r / 2;
    int inner = (r - 1) * (r - 1) + (r - 1) / 2;

    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            int d2 = dx * dx + dy * dy;
            if (d2 > outer)
                continue;
            if (bubble_detail == 1)
                cv_pixel(c, cx + dx, cy + dy, COL_BUBBLE_FILL);
            else if (d2 > inner)
                cv_pixel(c, cx + dx, cy + dy, COL_BUBBLE_RING);
        }
    }
    if (bubble_detail >= 3 && r >= 2)
        cv_pixel(c, cx - r / 2, cy - r / 2, COL_BUBBLE_GLINT);
}

static void draw_bubbles(Canvas *c, int shift)
{
    for (int i = 0; i < BUBBLES_MAX; i++)
        if (bubbles[i].live)
            draw_bubble(c, &bubbles[i], shift);
}

void tank_compose(Canvas *c)
{
    int shifts[3], n = 0;

    shifts[n++] = 0;
    if (c->x < OBJ_REACH)
        shifts[n++] = -WORLD_W;
    if (c->x + c->w > WORLD_W - OBJ_REACH)
        shifts[n++] = WORLD_W;

    draw_background(c);
    for (int k = 0; k < n; k++) sand_compose_tracks(c, shifts[k]);
    for (int k = 0; k < n; k++) draw_sky(c, shifts[k]);
    for (int k = 0; k < n; k++) weather_compose_sky(c, shifts[k]);
    for (int k = 0; k < n; k++) visitors_compose(c, shifts[k], VIS_DISTANT);
    for (int k = 0; k < n; k++) plants_compose(c, shifts[k], LAYER_BACK);
    for (int k = 0; k < n; k++) decor_compose(c, shifts[k]);
    for (int k = 0; k < n; k++) food_compose(c, shifts[k], 1);
    for (int k = 0; k < n; k++) dwellers_compose(c, shifts[k]);
    for (int k = 0; k < n; k++) critters_compose(c, shifts[k], LAYER_BACK);
    for (int k = 0; k < n; k++) visitors_compose(c, shifts[k], VIS_MIDDLE);
    for (int k = 0; k < n; k++) jellies_compose(c, shifts[k], 0);
    for (int k = 0; k < n; k++) fish_compose(c, shifts[k]);
    for (int k = 0; k < n; k++) sand_compose_puffs(c, shifts[k]);
    for (int k = 0; k < n; k++) critters_compose(c, shifts[k], LAYER_FRONT);
    for (int k = 0; k < n; k++) food_compose(c, shifts[k], 0);
    for (int k = 0; k < n; k++) draw_bubbles(c, shifts[k]);
    for (int k = 0; k < n; k++) plants_compose(c, shifts[k], LAYER_FRONT);
    for (int k = 0; k < n; k++) motes_compose(c, shifts[k], 0);

    light_tint(c);                      /* depth and the time of day      */

    for (int k = 0; k < n; k++) jellies_compose(c, shifts[k], 1);
    for (int k = 0; k < n; k++) motes_compose(c, shifts[k], 1);
    for (int k = 0; k < n; k++) fish_compose_glow(c, shifts[k]);
    for (int k = 0; k < n; k++) visitors_compose(c, shifts[k], VIS_GLOW);
    for (int k = 0; k < n; k++) seasons_compose(c, shifts[k]);
}
